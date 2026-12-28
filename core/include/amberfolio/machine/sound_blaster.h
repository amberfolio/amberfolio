// SPDX-License-Identifier: AGPL-3.0-only
//
// The digitised-sound half of a Sound Blaster: the DSP of a 1.5 card
// (version 1.05) at base 220h, on IRQ 7 and DMA channel 1, which is how
// the card was shipped.
//
//   226h  write: bit 0 up, then down, resets the DSP
//   22Ah  read: the next byte the DSP has said
//   22Ch  write: a command or its parameter.  read: bit 7, busy
//   22Eh  read: bit 7, a byte waits at 22Ah.  Reading it also lowers the
//         interrupt line
//
// A reset is over 100 microseconds after bit 0 goes down, and says AAh.
// The commands, by the parameters they take:
//
//   14h  low, high       play a block over DMA: its length, less one
//   75h  low, high       the same of a compressed block ("Two samples a
//                        byte", below)
//   40h  time constant   a sample lasts (256 - it) microseconds
//   D0h, D4h             pause and continue a block
//   D1h, D3h             connect the output, and disconnect it
//   E0h  a byte          says the byte's complement
//   E1h                  says the version, major then minor
//   F2h                  raises the interrupt
//
//
// A block
// -------
//
// The first byte is taken from the DMA channel (dma.h) when the last
// parameter of 14h is written, and each one after it a sample later. Each
// is read from memory at its own tick, so a program may still be writing
// the end of a buffer while its start plays. The interrupt is raised one
// sample after the last byte: a block of N bytes lasts N samples from the
// command. A sample is rarely a whole number of ticks, and the fraction
// is carried, so byte k is due at floor(k * period) however long the
// block is. When the channel has nothing to give, the card asks again a
// sample later, and the block ends that much later.
//
// The output is a level the card holds until the next byte, as a DAC
// does, and holds after a block. Every change goes onto
// `machine::audio()` at its tick (`publish_pcm`).
//
//
// Two samples a byte
// ------------------
//
// 75h plays a block Creative's 4-bit packing made: its first byte is a
// level, and each one after it is two samples, the high half first. A
// half is a sign and a size, the difference from the sample before it,
// in steps that double when the size is five or more and halve when it is
// none, between one and eight. The difference is of the middle of the
// step, and a level that would leave the byte stops at its end. The first
// byte takes no time of its own, so a block of N bytes lasts 2(N - 1)
// samples.
//
//
// Busy
// ----
//
// While a block plays the card is busy for the first half of each sample,
// and ready for the second. A program that stops a block may wait to see
// the DSP go busy and then ready before it writes D0h, so the bit has to
// move; when exactly the real part moves it is not modelled.
//
//
// What is refused, and what is not here
// -------------------------------------
//
// Any other command is `report_fault()`: the direct DAC, recording, the
// other packings and the silent blocks, MIDI, and all the later cards added. So
// is a time constant above 213, faster than the part's 23 kHz.
//
// A command takes no time, and one written while the bit says busy is
// taken all the same; one written during a reset is lost, as it is on
// the card. The FM chip a card has at 228h and 229h as well as at 388h is
// adlib.h's, and answers at 388h and 389h only. The two C/MS chips at
// 220h to 223h were an option, and are not fitted. All of those ports are
// open bus.
//
// Not on a machine unless a host fits it, with the DMA controller it
// needs, before the machine starts.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>

#include "amberfolio/machine/clock.h"
#include "amberfolio/machine/device.h"
#include "amberfolio/machine/scheduler.h"

namespace amberfolio::machine {

class machine;
class dma_controller;

namespace pic {
class controller;
}  // namespace pic

inline constexpr std::uint16_t sound_blaster_base = 0x220;
inline constexpr std::uint16_t sound_blaster_reset_port = 0x226;
inline constexpr std::uint16_t sound_blaster_read_port = 0x22A;
inline constexpr std::uint16_t sound_blaster_write_port = 0x22C;
inline constexpr std::uint16_t sound_blaster_status_port = 0x22E;

/// The interrupt request line.
inline constexpr unsigned sound_blaster_irq = 7;

/// Bit 7 of 22Ch and of 22Eh, and what the seven below it read as.
inline constexpr std::uint8_t sound_blaster_ready_bit = 0x80;
inline constexpr std::uint8_t sound_blaster_undriven = 0x7F;

/// What the DSP says when a reset is over, and when it is over.
inline constexpr std::uint8_t sound_blaster_reset_done = 0xAA;
inline constexpr ticks sound_blaster_reset_time = pit_input_hz / 10'000;

/// The version E1h says: 1.05.
inline constexpr std::array<std::uint8_t, 2> sound_blaster_version{1, 5};

/// The largest time constant: 43 microseconds a sample.
inline constexpr std::uint8_t sound_blaster_fastest = 213;

/// The level of an output at rest, or not connected.
inline constexpr std::uint8_t pcm_rest = 0x80;

namespace dsp {
inline constexpr std::uint8_t play_8_bit = 0x14;
inline constexpr std::uint8_t set_time_constant = 0x40;
inline constexpr std::uint8_t play_4_bit = 0x75;
inline constexpr std::uint8_t pause = 0xD0;
inline constexpr std::uint8_t speaker_on = 0xD1;
inline constexpr std::uint8_t speaker_off = 0xD3;
inline constexpr std::uint8_t resume = 0xD4;
inline constexpr std::uint8_t identify = 0xE0;
inline constexpr std::uint8_t version = 0xE1;
inline constexpr std::uint8_t raise_interrupt = 0xF2;
}  // namespace dsp

class sound_blaster final : public device, public scheduled {
 public:
  /// All three must outlive this: the machine it publishes on and is
  /// scheduled by, the controller its interrupt goes to, and the DMA
  /// controller its samples come from.
  sound_blaster(machine& box, pic::controller& irq,
                dma_controller& dma) noexcept
      : box_(&box), irq_(&irq), dma_(&dma) {}

  static constexpr std::array<port_range, 4> port_windows{{
      {.first = sound_blaster_reset_port, .last = sound_blaster_reset_port},
      {.first = sound_blaster_read_port, .last = sound_blaster_read_port},
      {.first = sound_blaster_write_port, .last = sound_blaster_write_port},
      {.first = sound_blaster_status_port, .last = sound_blaster_status_port},
  }};

  [[nodiscard]] claims claimed() const noexcept override {
    return {.ports = port_windows};
  }

  void reset() override;
  void save_state(state_sink& out) const override;
  [[nodiscard]] std::uint8_t read_port(std::uint16_t port) override;
  void write_port(std::uint16_t port, std::uint8_t value) override;

  /// A sample of the block is due, or its end is.
  void on_deadline(ticks due) override;

  /// A block has been started and has not ended, paused or not.
  [[nodiscard]] bool playing() const noexcept { return playing_; }
  [[nodiscard]] bool speaker() const noexcept { return speaker_; }
  /// The byte the DAC holds, heard or not.
  [[nodiscard]] std::uint8_t level() const noexcept { return level_; }

  /// The interrupt line, up from the end of a block until 22Eh is read.
  [[nodiscard]] bool interrupting() const noexcept { return interrupting_; }

 private:
  /// The DSP back to its power-on state, output and line included.
  void clear() noexcept;

  /// A reset whose time is up says AAh. Asked before anything looks.
  void settle() noexcept;

  [[nodiscard]] bool resetting() const noexcept {
    return reset_held_ || reset_pending_;
  }
  [[nodiscard]] bool busy() noexcept;

  /// A byte written to 22Ch: a command, or the next parameter of one.
  void take_byte(std::uint8_t value);
  /// The command, its parameters all in. False if it is refused.
  [[nodiscard]] bool execute();

  /// Replace what waits to be read.
  void say(std::initializer_list<std::uint8_t> bytes) noexcept;

  void start_block(std::uint16_t less_one, bool packed);
  /// Take a byte from the channel and play it at `at`.
  void fetch(ticks at);
  /// The same of a packed block, whose byte may still have a half to play.
  void fetch_packed(ticks at);
  /// Move the level by one half of a packed byte.
  void unpack(std::uint8_t half) noexcept;
  /// Nothing of the block is left to play.
  [[nodiscard]] bool spent() const noexcept {
    return remaining_ == 0 && !half_waits_;
  }
  /// The tick a sample after `at`, carrying the fraction.
  [[nodiscard]] ticks a_sample_after(ticks at) noexcept;

  void raise_line() noexcept;
  void lower_line() noexcept;
  void publish(ticks at) noexcept;

  machine* box_;
  pic::controller* irq_;
  dma_controller* dma_;

  /// Bit 0 of 226h is up; it is down and the reset runs until
  /// `reset_done_`.
  bool reset_held_{false};
  bool reset_pending_{false};
  ticks reset_done_{};

  /// The command being collected, and its parameters.
  std::uint8_t command_{};
  std::array<std::uint8_t, 2> parameters_{};
  std::uint8_t wanted_{};
  std::uint8_t collected_{};

  /// What waits at 22Ah, and the byte it reads as when nothing does.
  std::array<std::uint8_t, 2> answer_{};
  std::uint8_t answers_{};
  std::uint8_t answered_{};
  std::uint8_t last_read_{open_bus_value};

  std::uint8_t time_constant_{};
  bool speaker_{false};
  /// The byte the DAC holds.
  std::uint8_t level_{pcm_rest};

  bool playing_{false};
  bool paused_{false};
  /// Bytes of the block still to take. Zero while the last one sounds.
  std::uint32_t remaining_{};
  /// The part of a tick carried from sample to sample
  /// (`a_sample_after`).
  std::uint32_t fraction_{};

  /// The block is a packed one, and this is where in it the card is. In
  /// `save_state()` while it is.
  bool packed_{false};
  bool leveled_{false};
  bool half_waits_{false};
  std::uint8_t packed_byte_{};
  std::uint8_t step_{};

  bool interrupting_{false};
};

}  // namespace amberfolio::machine
