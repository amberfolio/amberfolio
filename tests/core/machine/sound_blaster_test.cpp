// SPDX-License-Identifier: AGPL-3.0-only
//
// sound_blaster.h and the DMA channel under it, through the ports a
// driver uses: how the card is found, a block played to its interrupt at
// the exact tick, a block that crosses a 64 KiB line, one that is
// stopped, what is refused, and what a machine without the card shows.

#include "amberfolio/machine/sound_blaster.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/adlib.h"
#include "amberfolio/machine/clock.h"
#include "amberfolio/machine/diagnostics.h"
#include "amberfolio/machine/dma.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/pic.h"
#include "amberfolio/machine/state.h"
#include "gtest/gtest.h"
#include "machine/test_device.h"

namespace amberfolio::machine {
namespace {

using test::recording_diagnostics;

constexpr std::uint16_t code_segment = 0x2000;
constexpr std::uint32_t code_base = 0x20000;
constexpr std::uint16_t handler_offset = 0x0100;
constexpr std::uint16_t counter_offset = 0x0200;

/// The driver's rate, and the time constant it makes of it: 111
/// microseconds a sample.
constexpr unsigned driver_rate = 9000;
constexpr unsigned driver_constant = 256 - 1'000'000 / driver_rate;

/// How long `samples` of `microseconds` each are, rounded down.
constexpr ticks length_of(std::uint64_t samples, std::uint64_t microseconds) {
  return samples * microseconds * 596'591 / 500'000;
}

/// A machine with the card in it and a processor turning in a loop with
/// interrupts on, one tick a step so that a tick can be named. What a
/// driver does with `in` and `out` the tests do through the bus, and
/// time passes for them a step at a time.
struct rig {
  rig()
      : box(std::make_unique<machine>(memory_layout::pc, &log)),
        irq(*box),
        dma(*box),
        card(*box, irq, dma) {
    box->attach(irq);
    box->attach(dma);
    box->attach(card);
    box->schedule(card);
    box->reset();
    box->set_step_cost(1);

    // sti; jmp $
    put(0, std::to_array<std::uint8_t>({0xFB, 0xEB, 0xFE}));
    // A handler: read the card's status, count, end the interrupt.
    put(handler_offset,
        std::to_array<std::uint8_t>({0x50, 0x52, 0xBA, 0x2E, 0x02, 0xEC, 0x2E,
                                     0xFF, 0x06, 0x00, 0x02, 0xB0, 0x20, 0xE6,
                                     0x20, 0x5A, 0x58, 0xCF}));
    cpu::registers& regs = box->processor().regs();
    regs[cpu::sreg::cs] = code_segment;
    regs[cpu::sreg::ss] = 0x3000;
    regs[cpu::reg16::sp] = 0x1000;
    regs.ip = 0;
  }

  void put(std::uint16_t offset, std::span<const std::uint8_t> bytes) const {
    for (std::size_t i = 0; i < bytes.size(); ++i) {
      box->memory().ram()[code_base + offset + i] = bytes[i];
    }
  }

  void out(std::uint16_t port, unsigned value) const {
    box->write_port8(port, static_cast<std::uint8_t>(value));
  }
  [[nodiscard]] unsigned in(std::uint16_t port) const {
    return box->read_port8(port);
  }

  /// Run to `at` and take the step that begins there.
  void reach(ticks at) const {
    box->run(at);
    box->step();
  }

  /// Wait for the DSP to be ready, and write it a byte.
  void say(unsigned byte) const {
    for (unsigned tries = 0; tries < 0x200; ++tries) {
      if ((in(sound_blaster_write_port) & 0x80U) == 0) {
        out(sound_blaster_write_port, byte);
        return;
      }
      box->step();
    }
    FAIL() << "the DSP never got ready";
  }

  /// Wait for a byte and read it, or -1.
  [[nodiscard]] int hear() const {
    for (unsigned tries = 0; tries < 0x200; ++tries) {
      if ((in(sound_blaster_status_port) & 0x80U) != 0) {
        return static_cast<int>(in(sound_blaster_read_port));
      }
      box->step();
    }
    return -1;
  }

  void reset_dsp() const {
    out(sound_blaster_reset_port, 1);
    out(sound_blaster_reset_port, 0);
    ASSERT_EQ(hear(), 0xAA);
  }

  /// Point the interrupt's vector at the handler and open the line.
  void hook(unsigned line) const {
    const std::size_t entry = std::size_t{8 + line} * 4;
    box->memory().ram()[entry] = handler_offset & 0xFF;
    box->memory().ram()[entry + 1] = handler_offset >> 8;
    box->memory().ram()[entry + 2] = code_segment & 0xFF;
    box->memory().ram()[entry + 3] = code_segment >> 8;
    out(pic::data_port, in(pic::data_port) & ~(1U << line));
  }

  [[nodiscard]] unsigned interrupts() const {
    return box->memory().ram()[code_base + counter_offset];
  }

  void program_dma(std::uint32_t address, unsigned length) const {
    const unsigned less_one = length - 1;
    out(dma_mask_port, 0x05);
    out(dma_flip_flop_port, 0);
    out(dma_mode_port, 0x49);
    out(dma_address_port, address & 0xFFU);
    out(dma_address_port, (address >> 8U) & 0xFFU);
    out(dma_count_port, less_one & 0xFFU);
    out(dma_count_port, less_one >> 8U);
    out(dma_page_port, address >> 16U);
    out(dma_mask_port, 0x01);
  }

  /// The channel, and then the card: what starts a block. Answers the
  /// tick it started at.
  [[nodiscard]] ticks play(std::uint32_t address, unsigned length) const {
    program_dma(address, length);
    say(dsp::play_8_bit);
    say((length - 1) & 0xFFU);
    say((length - 1) >> 8U);
    return box->time();
  }

  [[nodiscard]] audio_timeline& audio() const { return box->audio(); }

  recording_diagnostics log;
  std::unique_ptr<machine> box;
  pic::controller irq;
  dma_controller dma;
  sound_blaster card;
};

// --- Finding it -----------------------------------------------------------

TEST(SoundBlaster, SaysAAAHundredMicrosecondsAfterAReset) {
  const rig r;
  EXPECT_EQ(r.in(sound_blaster_status_port), 0x7Fu);
  r.out(sound_blaster_reset_port, 1);
  r.box->run(r.box->time() + 1000);
  EXPECT_EQ(r.in(sound_blaster_status_port), 0x7Fu) << "held in reset";
  r.out(sound_blaster_reset_port, 0);
  const ticks down = r.box->time();

  r.box->run(down + sound_blaster_reset_time - 1);
  EXPECT_EQ(r.in(sound_blaster_status_port), 0x7Fu);
  EXPECT_EQ(r.in(sound_blaster_write_port), 0xFFu) << "busy until then";
  r.box->run(down + sound_blaster_reset_time);
  EXPECT_EQ(r.in(sound_blaster_status_port), 0xFFu);
  EXPECT_EQ(r.in(sound_blaster_read_port), 0xAAu);
  EXPECT_EQ(r.in(sound_blaster_status_port), 0x7Fu);
  EXPECT_EQ(r.in(sound_blaster_write_port), 0x7Fu);
}

// The way the resident driver looks for the card, in its order.
TEST(SoundBlaster, IsFoundTheWayADriverLooksForIt) {
  const rig r;
  // Not one of the cards that echo 226h at 22Ah.
  r.out(sound_blaster_reset_port, 0xC6);
  r.out(sound_blaster_read_port, 0x00);
  EXPECT_NE(r.in(sound_blaster_read_port), 0xC6u);

  r.reset_dsp();
  r.say(dsp::identify);
  r.say(0xC6);
  EXPECT_EQ(r.hear(), 0x39);

  r.reset_dsp();
  r.say(dsp::identify);
  r.say(0xAA);
  EXPECT_EQ(r.hear(), 0x55);
  r.say(dsp::version);
  EXPECT_EQ(r.hear(), 1);
  EXPECT_EQ(r.hear(), 5);

  // Which line is it on? Hook every one it could be, and ask for it.
  for (const unsigned line : {2U, 3U, 5U, 7U}) {
    r.hook(line);
  }
  r.say(dsp::raise_interrupt);
  r.box->run(r.box->time() + 100);
  EXPECT_EQ(r.interrupts(), 1u);
  EXPECT_FALSE(r.card.interrupting());
  EXPECT_FALSE(r.box->stopped());
}

TEST(SoundBlaster, ItsInterruptIsLineSeven) {
  const rig r;
  r.out(pic::data_port, 0xFF & ~(1U << 7U));
  r.say(dsp::raise_interrupt);
  ASSERT_TRUE(r.box->processor().intr_pending());
  EXPECT_EQ(r.box->processor().intr_vector(), 0x0F);
}

// --- A block --------------------------------------------------------------

TEST(SoundBlaster, ABlockEndsAfterExactlyItsSamples) {
  const rig r;
  r.reset_dsp();
  r.say(dsp::speaker_on);
  r.hook(sound_blaster_irq);
  r.say(dsp::set_time_constant);
  r.say(driver_constant);

  constexpr unsigned length = 1000;
  const std::uint64_t before = r.audio().pcm_published();
  const ticks start = r.play(0x41000, length);
  const ticks end = start + length_of(length, 111);

  r.box->run(end);
  EXPECT_TRUE(r.card.playing());
  EXPECT_FALSE(r.card.interrupting());
  r.box->step();
  EXPECT_FALSE(r.card.playing());
  EXPECT_TRUE(r.card.interrupting());

  r.box->run(end + 100);
  EXPECT_EQ(r.interrupts(), 1u);
  EXPECT_FALSE(r.card.interrupting()) << "the handler read 22Eh";
  EXPECT_EQ(r.audio().pcm_published() - before, length);
  EXPECT_TRUE(r.dma.masked());
}

TEST(SoundBlaster, EachByteIsReadAtItsOwnTick) {
  const rig r;
  r.reset_dsp();
  r.say(dsp::set_time_constant);
  r.say(driver_constant);
  const ticks start = r.play(0x41000, 8);
  EXPECT_EQ(r.dma.next_address(), 0x41001u) << "the first at once";
  for (std::uint32_t k = 1; k < 8; ++k) {
    r.box->run(start + length_of(k, 111));
    EXPECT_EQ(r.dma.next_address(), 0x41000 + k);
    r.box->step();
    EXPECT_EQ(r.dma.next_address(), 0x41001 + k);
  }
}

TEST(SoundBlaster, ABlockAcrossA64KLineIsTwoPrograms) {
  // The driver's own arithmetic: the first piece to the end of the page,
  // the second from the start of the next.
  const rig r;
  r.reset_dsp();
  r.hook(sound_blaster_irq);
  r.say(dsp::set_time_constant);
  r.say(driver_constant);
  const ticks first = r.play(0x4FFF0, 0x10);
  r.box->run(first + length_of(0x10, 111) + 100);
  EXPECT_EQ(r.interrupts(), 1u);
  const ticks second = r.play(0x50000, 0x20);
  r.box->run(second + length_of(0x20, 111) + 100);
  EXPECT_EQ(r.interrupts(), 2u);
  EXPECT_EQ(r.dma.next_address(), 0x50020u);
}

TEST(SoundBlaster, WaitsForAChannelThatIsNotOpenYet) {
  const rig r;
  r.reset_dsp();
  r.say(dsp::set_time_constant);
  r.say(driver_constant);
  r.program_dma(0x41000, 4);
  r.out(dma_mask_port, 0x05);
  const ticks start = r.box->time();
  r.say(dsp::play_8_bit);
  r.say(3);
  r.say(0);
  r.box->run(start + length_of(100, 111));
  EXPECT_TRUE(r.card.playing());
  EXPECT_EQ(r.dma.next_address(), 0x41000u);
  r.out(dma_mask_port, 0x01);
  r.box->run(r.box->time() + length_of(6, 111));
  EXPECT_FALSE(r.card.playing());
}

// --- A packed block --------------------------------------------------------

/// What the output holds in the middle of each of `count` samples.
[[nodiscard]] std::vector<int> levels(const rig& r, ticks start,
                                      unsigned count) {
  std::vector<int> heard;
  for (unsigned k = 0; k < count; ++k) {
    r.box->run(start + length_of(k, 111) + 60);
    heard.push_back(r.card.level());
  }
  return heard;
}

TEST(SoundBlaster, APackedBlockIsALevelAndThenTwoSamplesAByte) {
  const rig r;
  r.reset_dsp();
  r.say(dsp::speaker_on);
  r.hook(sound_blaster_irq);
  r.say(dsp::set_time_constant);
  r.say(driver_constant);
  // 80h, then: +3, -1; +5 and the step doubles, +2; -7 and it doubles
  // again, 0 and it halves; +1, -0.
  constexpr auto block =
      std::to_array<std::uint8_t>({0x80, 0x39, 0x52, 0xF0, 0x18});
  for (std::size_t i = 0; i < block.size(); ++i) {
    r.box->memory().ram()[0x41000 + i] = block[i];
  }
  constexpr auto length = static_cast<unsigned>(block.size());
  r.program_dma(0x41000, length);
  r.say(dsp::play_4_bit);
  r.say(length - 1);
  r.say(0);
  const ticks start = r.box->time();

  EXPECT_EQ(levels(r, start, 8),
            (std::vector<int>{0x83, 0x82, 0x87, 0x8C, 0x7D, 0x7F, 0x82, 0x81}));
  EXPECT_TRUE(r.card.playing());
  r.box->run(start + length_of(8, 111) + 100);
  EXPECT_FALSE(r.card.playing());
  EXPECT_EQ(r.interrupts(), 1u);
}

TEST(SoundBlaster, APackedLevelStopsAtTheEndsOfItsByte) {
  const rig r;
  r.reset_dsp();
  r.say(dsp::set_time_constant);
  r.say(driver_constant);
  constexpr auto block =
      std::to_array<std::uint8_t>({0xF8, 0x77, 0x77, 0xFF, 0xFF, 0xFF, 0xFF});
  for (std::size_t i = 0; i < block.size(); ++i) {
    r.box->memory().ram()[0x41000 + i] = block[i];
  }
  constexpr auto length = static_cast<unsigned>(block.size());
  r.program_dma(0x41000, length);
  r.say(dsp::play_4_bit);
  r.say(length - 1);
  r.say(0);
  const std::vector<int> heard = levels(r, r.box->time(), 12);
  EXPECT_EQ(heard[1], 0xFF);
  EXPECT_EQ(heard[3], 0xFF);
  EXPECT_EQ(heard.back(), 0);
}

// --- Stopping one ---------------------------------------------------------

TEST(SoundBlaster, StopsABlockWhereTheDspGoesBusyAndReady) {
  const rig r;
  r.reset_dsp();
  r.hook(sound_blaster_irq);
  r.say(dsp::set_time_constant);
  r.say(driver_constant);
  const ticks start = r.play(0x41000, 1000);

  // Busy, then ready, inside two samples; and then D0h.
  const auto wait_for = [&r](unsigned bit) {
    unsigned steps = 0;
    while ((r.in(sound_blaster_write_port) & 0x80U) != bit && steps < 1000) {
      r.box->step();
      ++steps;
    }
    return steps;
  };
  EXPECT_LT(wait_for(0x80), 140u);
  EXPECT_LT(wait_for(0x00), 140u);
  r.out(sound_blaster_write_port, dsp::pause);
  const std::uint32_t reached = r.dma.next_address();

  r.box->run(start + length_of(2000, 111));
  EXPECT_EQ(r.dma.next_address(), reached);
  EXPECT_EQ(r.interrupts(), 0u);

  // The next block starts from nothing and ends in its own time.
  const ticks next = r.play(0x42000, 10);
  r.reach(next + length_of(10, 111));
  EXPECT_TRUE(r.card.interrupting());
}

TEST(SoundBlaster, APausedBlockGoesOnToItsEnd) {
  const rig r;
  r.reset_dsp();
  r.say(dsp::set_time_constant);
  r.say(driver_constant);
  static_cast<void>(r.play(0x41000, 10));
  r.box->run(r.box->time() + length_of(4, 111) + 10);
  r.out(sound_blaster_write_port, dsp::pause);
  r.box->run(r.box->time() + 10'000);
  EXPECT_EQ(r.dma.next_address(), 0x41005u);
  r.out(sound_blaster_write_port, dsp::resume);
  r.box->run(r.box->time() + length_of(6, 111) + 10);
  EXPECT_EQ(r.dma.next_address(), 0x4100Au);
  EXPECT_TRUE(r.card.interrupting());
}

TEST(SoundBlaster, AResetEndsABlockWithoutAnInterrupt) {
  const rig r;
  r.reset_dsp();
  static_cast<void>(r.play(0x41000, 100));
  r.reset_dsp();
  EXPECT_FALSE(r.card.playing());
  r.box->run(r.box->time() + 100'000);
  EXPECT_FALSE(r.card.interrupting());
}

TEST(SoundBlaster, AnInterruptAcknowledgedBeforeItIsTakenIsNotDelivered) {
  const rig r;
  r.out(sound_blaster_write_port, dsp::raise_interrupt);  // Line 7 is masked.
  EXPECT_TRUE(r.card.interrupting());
  static_cast<void>(r.in(sound_blaster_status_port));
  r.hook(sound_blaster_irq);
  r.box->run(r.box->time() + 100);
  EXPECT_EQ(r.interrupts(), 0u);
}

// --- What is heard --------------------------------------------------------

TEST(SoundBlaster, IsHeardOnlyWithTheSpeakerOn) {
  for (const bool on : {true, false}) {
    const rig r;
    std::array<float, 64> out{};
    // The first pull is where a host takes up the timeline.
    static_cast<void>(r.audio().render(std::span(out).first(1), 48000));
    r.reset_dsp();
    r.say(on ? dsp::speaker_on : dsp::speaker_off);
    r.box->memory().ram()[0x41000] = 0xFF;
    r.say(dsp::set_time_constant);
    r.say(driver_constant);
    static_cast<void>(r.play(0x41000, 1));
    r.box->run(r.box->time() + 2000);

    ASSERT_EQ(r.audio().render(out, 48000), out.size());
    // A byte of FFh is 127 of the 128 steps above rest.
    EXPECT_NEAR(out.back(), on ? pcm_amplitude * 127.0F / 128.0F : 0.0F,
                0.0001F);
  }
}

// --- What is refused ------------------------------------------------------

TEST(SoundBlaster, RefusesTheCommandsItDoesNotHave) {
  for (const unsigned command : {0x10U, 0x1CU, 0x20U, 0x24U, 0x48U, 0x74U,
                                 0x80U, 0x91U, 0xD8U, 0xDAU, 0x00U}) {
    const rig r;
    r.out(sound_blaster_write_port, command);
    ASSERT_TRUE(r.box->stopped()) << command;
    ASSERT_EQ(r.log.device_stops.size(), 1u);
    EXPECT_EQ(r.log.device_stops[0].at, sound_blaster_write_port);
    EXPECT_EQ(r.log.device_stops[0].detail, command);
  }
}

TEST(SoundBlaster, RefusesARateThePartCannotReach) {
  const rig r;
  r.out(sound_blaster_write_port, dsp::set_time_constant);
  r.out(sound_blaster_write_port, sound_blaster_fastest);
  EXPECT_FALSE(r.box->stopped());
  r.out(sound_blaster_write_port, dsp::set_time_constant);
  r.out(sound_blaster_write_port, sound_blaster_fastest + 1);
  EXPECT_TRUE(r.box->stopped());
}

// --- The machine around it ------------------------------------------------

TEST(SoundBlaster, AResetForgetsEverything) {
  const rig r;
  const auto state = [&r](state_section which) {
    return hash_state(*r.box).sections[static_cast<std::size_t>(which)];
  };
  const auto devices = state(state_section::devices);
  const auto sound = state(state_section::audio);
  r.reset_dsp();
  r.say(dsp::speaker_on);
  static_cast<void>(r.play(0x41000, 100));
  EXPECT_NE(state(state_section::devices), devices);
  EXPECT_NE(state(state_section::audio), sound);
  r.box->reset();
  EXPECT_FALSE(r.card.playing());
  EXPECT_FALSE(r.card.speaker());
  EXPECT_EQ(state(state_section::devices), devices);
  EXPECT_EQ(state(state_section::audio), sound);
}

TEST(SoundBlaster, FitsBesideEverythingAHostWires) {
  // Its ports overlap none of the AdLib card's, which stays the only
  // place the FM chip answers.
  const rig r;
  adlib_card fm(*r.box);
  EXPECT_TRUE(r.box->attach(fm));
  EXPECT_EQ(r.in(0x228), open_bus_value);
  EXPECT_EQ(r.in(adlib_address_port), adlib_status_mark);
  EXPECT_FALSE(r.box->stopped());
}

}  // namespace
}  // namespace amberfolio::machine
