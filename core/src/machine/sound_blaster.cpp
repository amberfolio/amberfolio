// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/machine/sound_blaster.h"

#include <algorithm>
#include <cstdint>
#include <initializer_list>

#include "amberfolio/machine/clock.h"
#include "amberfolio/machine/device.h"
#include "amberfolio/machine/dma.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/pic.h"
#include "amberfolio/machine/state.h"

namespace amberfolio::machine {
namespace {

/// A microsecond in ticks is 1,193,182 / 1,000,000, as a fraction in its
/// lowest terms.
constexpr std::uint32_t ticks_per_microsecond_top = 596'591;
constexpr std::uint32_t ticks_per_microsecond_bottom = 500'000;
static_assert(ticks_per_microsecond_top * std::uint64_t{1'000'000} ==
              pit_input_hz * ticks_per_microsecond_bottom);

/// How many parameters a command takes, or -1 for one that is refused.
constexpr int parameters_of(std::uint8_t command) noexcept {
  switch (command) {
    case dsp::play_8_bit:
    case dsp::play_4_bit:
      return 2;
    case dsp::set_time_constant:
    case dsp::identify:
      return 1;
    case dsp::pause:
    case dsp::resume:
    case dsp::speaker_on:
    case dsp::speaker_off:
    case dsp::version:
    case dsp::raise_interrupt:
      return 0;
    default:
      return -1;
  }
}

}  // namespace

void sound_blaster::reset() {
  clear();
  reset_held_ = false;
  reset_pending_ = false;
  reset_done_ = 0;
  last_read_ = open_bus_value;
}

void sound_blaster::clear() noexcept {
  box_->deadlines().disarm(*this);
  lower_line();
  command_ = 0;
  parameters_ = {};
  wanted_ = 0;
  collected_ = 0;
  answers_ = 0;
  answered_ = 0;
  answer_ = {};
  time_constant_ = 0;
  speaker_ = false;
  level_ = pcm_rest;
  playing_ = false;
  paused_ = false;
  remaining_ = 0;
  fraction_ = 0;
  packed_ = false;
  leveled_ = false;
  half_waits_ = false;
  packed_byte_ = 0;
  step_ = 0;
}

void sound_blaster::save_state(state_sink& out) const {
  out.flag(reset_held_);
  out.flag(reset_pending_);
  out.u64(reset_pending_ ? reset_done_ : 0);
  out.u8(command_);
  out.bytes(parameters_);
  out.u8(wanted_);
  out.u8(collected_);
  out.bytes(answer_);
  out.u8(answers_);
  out.u8(answered_);
  out.u8(last_read_);
  out.u8(time_constant_);
  out.flag(speaker_);
  out.u8(level_);
  out.flag(playing_);
  out.flag(paused_);
  out.u32(remaining_);
  out.u32(fraction_);
  out.flag(interrupting_);
  if (packed_) {
    out.flag(leveled_);
    out.flag(half_waits_);
    out.u8(packed_byte_);
    out.u8(step_);
  }
}

void sound_blaster::settle() noexcept {
  if (reset_pending_ && box_->time() >= reset_done_) {
    reset_pending_ = false;
    say({sound_blaster_reset_done});
  }
}

bool sound_blaster::busy() noexcept {
  if (resetting()) {
    return true;
  }
  if (!playing_ || paused_) {
    return false;
  }
  // The next deadline is the end of the sample being played.
  const ticks end = box_->deadlines().deadline(*this);
  const ticks now = box_->time();
  const std::uint64_t microseconds = 256U - time_constant_;
  const ticks half = microseconds * ticks_per_microsecond_top /
                     (std::uint64_t{2} * ticks_per_microsecond_bottom);
  return end > now && end - now > half;
}

std::uint8_t sound_blaster::read_port(std::uint16_t port) {
  settle();
  switch (port) {
    case sound_blaster_read_port:
      if (answered_ < answers_) {
        last_read_ = answer_[answered_];
        ++answered_;
      }
      return last_read_;
    case sound_blaster_write_port:
      return static_cast<std::uint8_t>(sound_blaster_undriven |
                                       (busy() ? sound_blaster_ready_bit : 0U));
    case sound_blaster_status_port:
      lower_line();
      return static_cast<std::uint8_t>(
          sound_blaster_undriven |
          (answered_ < answers_ ? sound_blaster_ready_bit : 0U));
    default:
      // 226h is written and not read.
      return open_bus_value;
  }
}

void sound_blaster::write_port(std::uint16_t port, std::uint8_t value) {
  settle();
  if (port == sound_blaster_reset_port) {
    const bool up = (value & 1U) != 0;
    if (up && !reset_held_) {
      clear();
      publish(box_->time());
      reset_pending_ = false;
    } else if (!up && reset_held_) {
      reset_pending_ = true;
      reset_done_ = box_->time() + sound_blaster_reset_time;
    }
    reset_held_ = up;
    return;
  }
  if (port == sound_blaster_write_port && !resetting()) {
    take_byte(value);
  }
  // 22Ah and 22Eh are read and not written.
}

void sound_blaster::take_byte(std::uint8_t value) {
  if (wanted_ == 0) {
    const int parameters = parameters_of(value);
    if (parameters < 0) {
      report_fault(sound_blaster_write_port, value);
      return;
    }
    command_ = value;
    wanted_ = static_cast<std::uint8_t>(parameters);
    collected_ = 0;
  } else {
    parameters_[collected_] = value;
    ++collected_;
  }
  if (collected_ == wanted_) {
    wanted_ = 0;
    collected_ = 0;
    if (!execute()) {
      report_fault(sound_blaster_write_port, value);
    }
  }
}

bool sound_blaster::execute() {
  switch (command_) {
    case dsp::play_8_bit:
    case dsp::play_4_bit:
      start_block(
          static_cast<std::uint16_t>(parameters_[0] | (parameters_[1] << 8U)),
          command_ == dsp::play_4_bit);
      return true;
    case dsp::set_time_constant:
      if (parameters_[0] > sound_blaster_fastest) {
        return false;
      }
      time_constant_ = parameters_[0];
      return true;
    case dsp::pause:
      if (playing_ && !paused_) {
        paused_ = true;
        box_->deadlines().disarm(*this);
      }
      return true;
    case dsp::resume:
      if (playing_ && paused_) {
        paused_ = false;
        box_->deadlines().arm(*this, a_sample_after(box_->time()));
      }
      return true;
    case dsp::speaker_on:
    case dsp::speaker_off:
      speaker_ = command_ == dsp::speaker_on;
      publish(box_->time());
      return true;
    case dsp::identify:
      say({static_cast<std::uint8_t>(~parameters_[0])});
      return true;
    case dsp::version:
      say({sound_blaster_version[0], sound_blaster_version[1]});
      return true;
    case dsp::raise_interrupt:
      raise_line();
      return true;
    default:
      return false;
  }
}

void sound_blaster::say(std::initializer_list<std::uint8_t> bytes) noexcept {
  answers_ = 0;
  answered_ = 0;
  for (const std::uint8_t byte : bytes) {
    answer_[answers_] = byte;
    ++answers_;
  }
}

void sound_blaster::start_block(std::uint16_t less_one, bool packed) {
  playing_ = true;
  paused_ = false;
  remaining_ = std::uint32_t{less_one} + 1U;
  fraction_ = 0;
  packed_ = packed;
  leveled_ = false;
  half_waits_ = false;
  packed_byte_ = 0;
  step_ = 0;
  fetch(box_->time());
}

ticks sound_blaster::a_sample_after(ticks at) noexcept {
  const std::uint32_t microseconds = 256U - time_constant_;
  fraction_ += microseconds * ticks_per_microsecond_top;
  at += fraction_ / ticks_per_microsecond_bottom;
  fraction_ %= ticks_per_microsecond_bottom;
  return at;
}

void sound_blaster::unpack(std::uint8_t half) noexcept {
  constexpr std::uint8_t sign = 0x08;
  constexpr std::uint8_t size_bits = 0x07;
  constexpr std::uint8_t grows_from = 5;
  constexpr std::uint8_t largest_step = 3;
  constexpr int highest = 0xFF;

  const auto size = static_cast<std::uint8_t>(half & size_bits);
  const int difference = (size << step_) + ((1 << step_) >> 1);
  const int level =
      (half & sign) != 0 ? level_ - difference : level_ + difference;
  level_ = static_cast<std::uint8_t>(std::clamp(level, 0, highest));
  if (size >= grows_from && step_ < largest_step) {
    ++step_;
  } else if (size == 0 && step_ > 0) {
    --step_;
  }
}

void sound_blaster::fetch_packed(ticks at) {
  if (!leveled_ && dma_->take(level_)) {
    --remaining_;
    leveled_ = true;
  }
  if (half_waits_) {
    half_waits_ = false;
    unpack(packed_byte_ & 0x0FU);
  } else if (leveled_ && remaining_ != 0 && dma_->take(packed_byte_)) {
    --remaining_;
    half_waits_ = true;
    unpack(packed_byte_ >> 4U);
  }
  publish(at);
  box_->deadlines().arm(*this, a_sample_after(at));
}

void sound_blaster::fetch(ticks at) {
  if (packed_) {
    fetch_packed(at);
    return;
  }
  std::uint8_t byte = 0;
  if (dma_->take(byte)) {
    --remaining_;
    level_ = byte;
    publish(at);
  }
  box_->deadlines().arm(*this, a_sample_after(at));
}

void sound_blaster::on_deadline(ticks due) {
  if (!spent()) {
    fetch(due);
    return;
  }
  playing_ = false;
  packed_ = false;
  raise_line();
}

void sound_blaster::raise_line() noexcept {
  if (!interrupting_) {
    interrupting_ = true;
    irq_->raise(sound_blaster_irq);
  }
}

void sound_blaster::lower_line() noexcept {
  if (interrupting_) {
    interrupting_ = false;
    irq_->lower(sound_blaster_irq);
  }
}

void sound_blaster::publish(ticks at) noexcept {
  box_->audio().publish_pcm(at, speaker_ ? level_ : pcm_rest);
}

}  // namespace amberfolio::machine
