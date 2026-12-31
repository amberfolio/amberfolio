// SPDX-License-Identifier: AGPL-3.0-only
//
// The message-pause seam (seam_message_pause.cpp), exercised through its
// mechanism and not through any program: the test stands the processor
// on the pause's `push ax` with the routine's frame on the stack and on
// `Delay`'s countdown with a far return on it, puts keys in the BIOS
// buffer and the approach's count in a game-state block, and reads what
// the step left in AX, DX and the buffer. And the setting the seam takes
// (`seam_setting`, #531), through the engine that keeps it and the
// recording line that carries it.
//
// The offsets are restated rather than read out of the seam, which is the
// seam suites' rule: a test that took its layout from the code it is
// checking would be agreeing with itself. **Every byte here is this file's
// own** (PLAN.md §6): the instruction at each point is a HLT.

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/attention.h"
#include "amberfolio/machine/clock.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/replay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/state.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::string_view seam_id = "message-pause";

/// The pause's `push ax`, its call's far return, and `Delay`'s countdown,
/// from the image segment.
constexpr std::uint16_t push_point = 0x7E5B;
constexpr std::uint16_t pause_return = 0x7E61;
constexpr std::uint16_t countdown = 0xA6B7;

constexpr std::uint16_t data_segment =
    static_cast<std::uint16_t>(image_load_segment + 0xC7C);

/// Overlay 3's load-segment word, the segment the test puts there, and
/// the script opcode's far return.
constexpr std::uint16_t script_word = 0x200;
constexpr std::uint16_t script_segment = 0x2D00;
constexpr std::uint16_t script_return = 0x272B;

/// The runtime's `ReadKey` and `Delay`, from the image segment.
constexpr std::uint16_t read_key = 0xA70F;
constexpr std::uint16_t delay_entry = 0xA69C;

/// In overlay 3: the print opcode's two calls to the box printer, the
/// encounter menu's, and the line the print opcode prints.
constexpr std::uint16_t print_append = 0x0A69;
constexpr std::uint16_t print_clear = 0x0A91;
constexpr std::uint16_t encounter_print = 0x2176;
constexpr std::uint16_t data_print_line = 0x70C8;

/// Overlay 31's load-segment word, the segment the test puts there, and
/// the death routine's two far returns.
constexpr std::uint16_t death_word = 0x3E10;
constexpr std::uint16_t death_segment = 0x2E00;
constexpr std::uint16_t death_in_a_fight = 0x1018;
constexpr std::uint16_t death_elsewhere = 0x0E34;

/// The game-state block's far pointer, a block, and the approach's count.
constexpr std::uint16_t data_state_block = 0x49D6;
constexpr std::uint16_t block_segment = 0x4000;
constexpr std::uint16_t block_offset = 0x0010;
constexpr std::uint16_t approach_frames = 0x582;

constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t frame = 0x0400;

/// A combat line's caller, somewhere in an overlay the seam knows nothing
/// of.
constexpr std::uint16_t other_segment = 0x3300;
constexpr std::uint16_t other_return = 0x0123;

/// The game's pause at speed 1, and at speed 9.
constexpr std::uint16_t speed_one = 225;
constexpr std::uint16_t speed_nine = 2025;

struct rig {
  rig() : box(std::make_unique<machine>(memory_layout::pc)) {
    sha256_digest baseline;
    EXPECT_TRUE(parse_digest(known_editions().front().fingerprint, baseline));
    box->seams().loaded(baseline, image_load_segment);
    put_word(image_load_segment, script_word, script_segment);
    put_word(image_load_segment, death_word, death_segment);
    put_word(data_segment, data_state_block, block_offset);
    put_word(data_segment, static_cast<std::uint16_t>(data_state_block + 2),
             block_segment);
    put_word(bda::segment, bda::keyboard_buffer_head, bda::keyboard_buffer);
    put_word(bda::segment, bda::keyboard_buffer_tail, bda::keyboard_buffer);
  }

  void arm() const {
    ASSERT_EQ(box->seams().enable(seam_id), seam_reason::none);
  }

  void put_word(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t value) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] =
        static_cast<std::uint8_t>(value);
    box->memory().ram()[cpu::physical_address(
        segment, static_cast<std::uint16_t>(offset + 1))] =
        static_cast<std::uint8_t>(value >> 8U);
  }

  [[nodiscard]] std::uint16_t word(std::uint16_t segment,
                                   std::uint16_t offset) const {
    return static_cast<std::uint16_t>(
        box->memory().ram()[cpu::physical_address(segment, offset)] |
        (box->memory().ram()[cpu::physical_address(
             segment, static_cast<std::uint16_t>(offset + 1))]
         << 8U));
  }

  void set_approach(std::uint16_t frames) const {
    put_word(block_segment,
             static_cast<std::uint16_t>(block_offset + approach_frames),
             frames);
  }

  void type(std::uint16_t key) const {
    const std::uint16_t tail = word(bda::segment, bda::keyboard_buffer_tail);
    put_word(bda::segment, tail, key);
    put_word(bda::segment, bda::keyboard_buffer_tail,
             static_cast<std::uint16_t>(tail + 2));
  }

  [[nodiscard]] unsigned keys_waiting() const {
    return static_cast<unsigned>(
               word(bda::segment, bda::keyboard_buffer_tail) -
               word(bda::segment, bda::keyboard_buffer_head)) /
           2U;
  }

  /// Stand on the `push ax` with `ax` in it and the far return of the
  /// pause's caller in its frame, and take one step; answer AX.
  [[nodiscard]] std::uint16_t pause(std::uint16_t ax,
                                    std::uint16_t from_segment = other_segment,
                                    std::uint16_t from_offset = other_return,
                                    std::uint16_t ds = data_segment,
                                    std::uint16_t bp = frame) const {
    box->memory().ram()[cpu::physical_address(image_load_segment, push_point)] =
        0xF4;
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 2), from_offset);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 4),
             from_segment);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = push_point;
    r[cpu::sreg::ds] = ds;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    r[cpu::reg16::bp] = bp;
    r[cpu::reg16::ax] = ax;
    box->step();
    return box->processor().regs()[cpu::reg16::ax];
  }

  /// Stand on `Delay`'s countdown with `dx` milliseconds left,
  /// `returns_to` (from the image segment) as its far return, and the
  /// pause's own frame six bytes up with its caller's far return in it;
  /// answer DX.
  [[nodiscard]] std::uint16_t count_down(
      std::uint16_t dx, std::uint16_t returns_to = pause_return,
      std::uint16_t ds = data_segment,
      std::uint16_t from_segment = other_segment,
      std::uint16_t from_offset = other_return) const {
    box->memory().ram()[cpu::physical_address(image_load_segment, countdown)] =
        0xF4;
    put_word(stack_segment, frame, returns_to);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 2),
             image_load_segment);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 8), from_offset);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 10),
             from_segment);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = countdown;
    r[cpu::sreg::ds] = ds;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    r[cpu::reg16::bp] = static_cast<std::uint16_t>(frame + 6);
    r[cpu::reg16::dx] = dx;
    box->step();
    return box->processor().regs()[cpu::reg16::dx];
  }

  [[nodiscard]] seam_status status() const {
    return box->seams().status(seam_id);
  }

  /// Arrive at one of the script interpreter's points, or the image's,
  /// at a HLT, with DS the data segment, and take one step.
  void arrive_at(std::uint16_t segment, std::uint16_t offset) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] = 0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = data_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    box->step();
  }

  /// The print opcode printing `line` through its clearing call.
  void print(std::string_view line) const {
    box->memory().ram()[cpu::physical_address(data_segment, data_print_line)] =
        static_cast<std::uint8_t>(line.size());
    for (std::size_t i = 0; i < line.size(); ++i) {
      box->memory().ram()[cpu::physical_address(
          data_segment, static_cast<std::uint16_t>(data_print_line + 1 + i))] =
          static_cast<std::uint8_t>(line[i]);
    }
    arrive_at(script_segment, print_clear);
  }

  [[nodiscard]] std::uint16_t unread() const {
    return box->seams().scratch(seam_id, 0);
  }

  /// The encounter menu's call with `clears` as its clear flag, and a
  /// `Delay` that returns at once; run until the HLT at the call has run,
  /// and answer how many calls `Delay` took and what each was asked for.
  struct waited {
    unsigned calls{};
    unsigned milliseconds{};
  };
  [[nodiscard]] waited open_the_menu(std::uint8_t clears,
                                     unsigned key_after = 0) const {
    // `Delay` here is a `nop; retf 2`, so each slice comes straight back;
    // the call's first step runs the `nop`, and the loop sees the `retf`.
    const std::uint32_t delay =
        cpu::physical_address(image_load_segment, delay_entry);
    box->memory().ram()[delay] = 0x90;
    box->memory().ram()[delay + 1] = 0xCA;
    box->memory().ram()[delay + 2] = 0x02;
    box->memory().ram()[delay + 3] = 0x00;
    box->memory()
        .ram()[cpu::physical_address(script_segment, encounter_print)] = 0xF4;
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 4), clears);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = script_segment;
    r.ip = encounter_print;
    r[cpu::sreg::ds] = data_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    waited out{};
    for (int step = 0; step < 10000; ++step) {
      const cpu::registers& now = box->processor().regs();
      if (now[cpu::sreg::cs] == script_segment &&
          now.ip == static_cast<std::uint16_t>(encounter_print + 1)) {
        break;
      }
      if (cpu::physical_address(now[cpu::sreg::cs], now.ip) == delay + 1) {
        ++out.calls;
        out.milliseconds +=
            word(now[cpu::sreg::ss],
                 static_cast<std::uint16_t>(now[cpu::reg16::sp] + 4));
        if (out.calls == key_after) {
          type(0x1C0D);
        }
      }
      box->step();
    }
    return out;
  }

  std::unique_ptr<machine> box;
};

TEST(SeamMessagePause, IsSixPointsAndANumber) {
  const rig r;
  const seam_definition* s = r.box->seams().find(seam_id);
  ASSERT_NE(s, nullptr);
  ASSERT_EQ(s->points.size(), 6U);
  EXPECT_TRUE(s->points[0].module.is_resident_image());
  EXPECT_EQ(s->points[0].offset, push_point);
  EXPECT_TRUE(s->points[1].module.is_resident_image());
  EXPECT_EQ(s->points[1].offset, countdown);
  EXPECT_TRUE(s->points[2].module.is_resident_image());
  EXPECT_EQ(s->points[2].offset, read_key);
  for (std::size_t i = 3; i < 6; ++i) {
    EXPECT_FALSE(s->points[i].module.is_resident_image());
    EXPECT_EQ(s->points[i].module.load_segment_at, script_word);
    EXPECT_EQ(s->points[i].module.file_offset, 3398U);
    EXPECT_EQ(s->points[i].module.length, 13581U);
  }
  EXPECT_EQ(s->points[3].offset, print_append);
  EXPECT_EQ(s->points[4].offset, print_clear);
  EXPECT_EQ(s->points[5].offset, encounter_print);
  EXPECT_FALSE(s->trigger);
  EXPECT_TRUE(s->group.empty());
  ASSERT_TRUE(s->setting.present());
  EXPECT_EQ(s->setting.name, "pause");
  EXPECT_EQ(s->setting.unit, "ms");
  EXPECT_EQ(s->setting.minimum, 0U);
  EXPECT_EQ(s->setting.maximum, 10000U);
  EXPECT_EQ(s->setting.step, 250U);
  EXPECT_EQ(s->setting.initial, 1500U);
}

TEST(SeamMessagePause, IsOffByDefault) {
  const rig r;
  EXPECT_EQ(r.pause(speed_one), speed_one);
  r.type(0x1C0D);
  EXPECT_EQ(r.count_down(900), 900U);
  EXPECT_EQ(r.keys_waiting(), 1U);
}

TEST(SeamMessagePause, RaisesTheGamesPauseToTheSetting) {
  const rig r;
  r.arm();
  EXPECT_EQ(r.pause(speed_one), 1500U);
  EXPECT_EQ(r.pause(0), 1500U) << "game speed 0 pauses for nothing";
}

TEST(SeamMessagePause, LeavesALongerGameSpeedAsThePlayerChoseIt) {
  const rig r;
  r.arm();
  EXPECT_EQ(r.pause(speed_nine), speed_nine);
}

TEST(SeamMessagePause, FollowsTheSetting) {
  const rig r;
  r.arm();
  ASSERT_EQ(r.box->seams().set_setting(seam_id, 3000), seam_reason::none);
  EXPECT_EQ(r.pause(speed_one), 3000U);
  ASSERT_EQ(r.box->seams().set_setting(seam_id, 0), seam_reason::none);
  EXPECT_EQ(r.pause(speed_one), speed_one)
      << "zero keeps the game's own length, and only adds the key";
}

TEST(SeamMessagePause, LeavesTheBeatsOfAnApproach) {
  const rig r;
  r.arm();
  r.set_approach(2);
  EXPECT_EQ(r.pause(speed_one, script_segment, script_return), speed_one);
  r.set_approach(0);
  EXPECT_EQ(r.pause(speed_one, script_segment, script_return), 1500U)
      << "the script's pause after the approach is a message's";
  r.set_approach(2);
  EXPECT_EQ(r.pause(speed_one), 1500U)
      << "a count left over from a script does not reach a combat line";
}

TEST(SeamMessagePause, FollowsTheOverlayManagersWord) {
  const rig r;
  r.arm();
  r.set_approach(2);
  r.put_word(image_load_segment, script_word, 0x3100);
  EXPECT_EQ(r.pause(speed_one, script_segment, script_return), 1500U)
      << "overlay 3 is somewhere else, so this is not its code";
  EXPECT_EQ(r.pause(speed_one, 0x3100, script_return), speed_one);
  r.put_word(image_load_segment, script_word, 0);
  EXPECT_EQ(r.pause(speed_one, 0, script_return), 1500U)
      << "a module that is not loaded has no call sites";
}

TEST(SeamMessagePause, LeavesADeathsSoundItsLength) {
  const rig r;
  r.arm();
  EXPECT_EQ(r.pause(speed_one, death_segment, death_in_a_fight), speed_one)
      << "the gate goes back on after it, and that ends the sound";
  EXPECT_EQ(r.pause(speed_one, death_segment, death_elsewhere), speed_one);
  r.type(0x1C0D);
  EXPECT_EQ(r.count_down(900, pause_return, data_segment, death_segment,
                         death_in_a_fight),
            900U)
      << "and a key does not cut it shorter than the game does";
  EXPECT_EQ(r.keys_waiting(), 1U);
}

TEST(SeamMessagePause, FindsTheDeathRoutineWhereTheManagerPutIt) {
  const rig r;
  r.arm();
  r.put_word(image_load_segment, death_word, 0x3100);
  EXPECT_EQ(r.pause(speed_one, death_segment, death_in_a_fight), 1500U)
      << "overlay 31 is somewhere else, so this is not its code";
  EXPECT_EQ(r.pause(speed_one, 0x3100, death_in_a_fight), speed_one);
}

TEST(SeamMessagePause, AKeyDoesNotCutAnApproachBeat) {
  const rig r;
  r.arm();
  r.set_approach(2);
  r.type(0x1C0D);
  EXPECT_EQ(r.count_down(900, pause_return, data_segment, script_segment,
                         script_return),
            900U);
  EXPECT_EQ(r.keys_waiting(), 1U);
}

TEST(SeamMessagePause, DeclinesAnotherDataSegment) {
  const rig r;
  r.arm();
  EXPECT_EQ(r.pause(speed_one, other_segment, other_return, data_segment + 1),
            speed_one);
  EXPECT_EQ(r.status().fired, 0U);
}

TEST(SeamMessagePause, DeclinesAFrameThatIsNotTheRoutines) {
  const rig r;
  r.arm();
  EXPECT_EQ(
      r.pause(speed_one, other_segment, other_return, data_segment, frame - 2),
      speed_one);
  EXPECT_EQ(r.status().fired, 0U);
}

TEST(SeamMessagePause, AKeyEndsThePauseAndIsTaken) {
  const rig r;
  r.arm();
  r.type(0x1C0D);
  r.type(0x1E61);
  EXPECT_EQ(r.count_down(900), 1U) << "the next `dec dx` ends the loop";
  EXPECT_EQ(r.keys_waiting(), 1U) << "one key taken, the next one left";
  EXPECT_EQ(
      r.word(bda::segment, r.word(bda::segment, bda::keyboard_buffer_head)),
      0x1E61);
}

TEST(SeamMessagePause, SaysALineIsHeldUpUntilItsTimeOrAKey) {
  const rig r;
  EXPECT_EQ(r.pause(speed_one), speed_one);
  EXPECT_EQ(attention_now(*r.box), attention::none) << "off, nobody says";
  r.arm();
  EXPECT_EQ(attention_now(*r.box), attention::none);
  EXPECT_EQ(r.pause(speed_one), 1500U);
  EXPECT_EQ(attention_now(*r.box), attention::message);
  r.type(0x1C0D);
  EXPECT_EQ(r.count_down(900), 1U);
  EXPECT_EQ(attention_now(*r.box), attention::none) << "a key ended it";

  EXPECT_EQ(r.pause(speed_nine), speed_nine);
  EXPECT_EQ(attention_now(*r.box), attention::message)
      << "the game's own longer pause is one too";
  ASSERT_EQ(r.box->seams().disable(seam_id), seam_reason::none);
  EXPECT_EQ(attention_now(*r.box), attention::none);
}

TEST(SeamMessagePause, AnApproachsBeatIsNoLine) {
  const rig r;
  r.arm();
  r.set_approach(3);
  static_cast<void>(r.pause(speed_one, script_segment, script_return));
  EXPECT_EQ(attention_now(*r.box), attention::none);
}

TEST(SeamMessagePause, SaysSoBeforeTheMenuToo) {
  const rig r;
  r.arm();
  r.print("YOU SPOT A GROUP OF ORCS.");
  static_cast<void>(r.open_the_menu(1));
  EXPECT_EQ(attention_now(*r.box), attention::message)
      << "the test's Delay takes no time, so the moment is still ahead";
  r.print("YOU SPOT A GROUP OF ORCS.");
  static_cast<void>(r.open_the_menu(1, 3));
  EXPECT_EQ(attention_now(*r.box), attention::none);
}

TEST(SeamMessagePause, NoKeyNoChange) {
  const rig r;
  r.arm();
  EXPECT_EQ(r.count_down(900), 900U);
}

TEST(SeamMessagePause, LeavesEveryOtherDelayAlone) {
  const rig r;
  r.arm();
  r.type(0x1C0D);
  EXPECT_EQ(r.count_down(900, 0x1234), 900U)
      << "the typing, the music and every other wait run as they did";
  EXPECT_EQ(r.keys_waiting(), 1U);
}

TEST(SeamMessagePause, TakesTheKeyAcrossTheBuffersEnd) {
  const rig r;
  r.arm();
  const auto last = static_cast<std::uint16_t>(bda::keyboard_buffer_end - 2U);
  r.put_word(bda::segment, bda::keyboard_buffer_head, last);
  r.put_word(bda::segment, last, 0x1C0D);
  r.put_word(bda::segment, bda::keyboard_buffer_tail, bda::keyboard_buffer);
  EXPECT_EQ(r.count_down(900), 1U);
  EXPECT_EQ(r.word(bda::segment, bda::keyboard_buffer_head),
            bda::keyboard_buffer);
}

TEST(SeamMessagePause, DeclinesAnotherDataSegmentAtTheCountdown) {
  const rig r;
  r.arm();
  r.type(0x1C0D);
  EXPECT_EQ(r.count_down(900, pause_return, data_segment + 1), 900U);
  EXPECT_EQ(r.keys_waiting(), 1U);
}

// --- The wait before the encounter menu --------------------------------------

TEST(SeamMessagePause, WaitsBeforeTheMenuWipesAPrintedLine) {
  const rig r;
  r.arm();
  r.print("YOU SPOT A GROUP OF ORCS.");
  EXPECT_EQ(r.unread(), 1U);
  const rig::waited w = r.open_the_menu(1);
  EXPECT_EQ(w.milliseconds, 1500U) << "the setting, in the runtime's Delay";
  EXPECT_EQ(w.calls, 30U) << "fifty milliseconds at a time";
  EXPECT_EQ(r.unread(), 0U);
  EXPECT_EQ(r.open_the_menu(1).calls, 0U) << "once per line";
}

TEST(SeamMessagePause, AKeyEndsTheWaitBeforeTheMenu) {
  const rig r;
  r.arm();
  r.print("YOU SPOT A GROUP OF ORCS.");
  const rig::waited w = r.open_the_menu(1, 3);
  EXPECT_EQ(w.calls, 3U);
  EXPECT_EQ(r.keys_waiting(), 0U) << "the key that ended it is used up";
}

TEST(SeamMessagePause, DoesNotWaitWhenTheMenuWipesNothing) {
  const rig r;
  r.arm();
  r.print("YOU SPOT A GROUP OF ORCS.");
  EXPECT_EQ(r.open_the_menu(0).calls, 0U)
      << "the menu's own line is empty and prints beneath";
}

TEST(SeamMessagePause, DoesNotWaitOverABlankLine) {
  const rig r;
  r.arm();
  r.print("  ");
  EXPECT_EQ(r.unread(), 0U);
  r.print("");
  EXPECT_EQ(r.open_the_menu(1).calls, 0U);
}

TEST(SeamMessagePause, AKeyReadOrAPauseIsTimeTheLineHad) {
  const rig r;
  r.arm();
  r.print("YOU SPOT A GROUP OF ORCS.");
  r.arrive_at(image_load_segment, read_key);
  EXPECT_EQ(r.unread(), 0U) << "the program took a key after it";
  r.print("YOU SPOT A GROUP OF ORCS.");
  EXPECT_EQ(r.pause(speed_one), 1500U);
  EXPECT_EQ(r.unread(), 0U) << "the line had its pause";
  EXPECT_EQ(r.open_the_menu(1).calls, 0U);
}

TEST(SeamMessagePause, ASettingOfZeroAddsNoWait) {
  const rig r;
  r.arm();
  ASSERT_EQ(r.box->seams().set_setting(seam_id, 0), seam_reason::none);
  r.print("YOU SPOT A GROUP OF ORCS.");
  EXPECT_EQ(r.open_the_menu(1).calls, 0U);
}

TEST(SeamMessagePause, IsUnavailableOnAnyOtherBinary) {
  const auto box = std::make_unique<machine>(memory_layout::pc);
  sha256_digest other{};
  other.bytes[0] = 1;
  box->seams().loaded(other, image_load_segment);
  EXPECT_NE(box->seams().enable(seam_id), seam_reason::none);
}

// --- On Curse of the Azure Bonds (#555) --------------------------------------
//
// The same mechanism on a second program with its own facts, and one
// difference: the runtime's millisecond there is short at a fast
// governor, so a lengthened pause is held to a moment of virtual time,
// one more of `Delay`'s milliseconds at a time.

/// What the rig of such a program stands the machine on: that program's
/// facts, restated in its own namespace below.
struct held_facts {
  std::string_view fingerprint;
  std::uint16_t push_point;
  std::uint16_t pause_return;
  std::uint16_t countdown;
  std::uint16_t delay_entry;
  std::uint16_t data_segment;
  std::uint16_t script_word;
  std::uint16_t death_word;
  std::uint16_t data_state_block;
  std::uint16_t print_clear;
  std::uint16_t encounter_print;
  std::uint16_t data_print_line;
  /// The word the segment of the module with the pause in it is kept in, or
  /// zero where the pause is in the image.
  std::uint16_t pause_word{0};
};

/// Where this test puts that module.
constexpr std::uint16_t pause_segment = 0x3400;

/// Somewhere to let virtual time go by: a `jmp $`.
constexpr std::uint16_t idle_segment = 0x6000;

namespace curse {
constexpr std::string_view fingerprint =
    "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd";
constexpr std::uint16_t push_point = 0x5806;
constexpr std::uint16_t pause_return = 0x580C;
constexpr std::uint16_t countdown = 0x86A9;
constexpr std::uint16_t read_key = 0x86FD;
constexpr std::uint16_t delay_entry = 0x868C;
constexpr std::uint16_t data_segment =
    static_cast<std::uint16_t>(image_load_segment + 0xABE);
constexpr std::uint16_t script_word = 0x3D0;
constexpr std::uint16_t script_return = 0x2917;
constexpr std::uint16_t animation_return = 0x3090;
constexpr std::uint16_t print_append = 0x0A7F;
constexpr std::uint16_t print_clear = 0x0AAA;
constexpr std::uint16_t encounter_print = 0x235F;
constexpr std::uint16_t data_print_line = 0x7762;
constexpr std::uint16_t death_word = 0x1220;
constexpr std::uint16_t death_in_a_fight = 0x10D4;
constexpr std::uint16_t death_elsewhere = 0x0E8A;
constexpr std::uint16_t data_state_block = 0x4FB6;
/// The game's pause at the game speed the shipped saves hold, 4.
constexpr std::uint16_t speed_four = 400;
constexpr held_facts facts{.fingerprint = fingerprint,
                           .push_point = push_point,
                           .pause_return = pause_return,
                           .countdown = countdown,
                           .delay_entry = delay_entry,
                           .data_segment = data_segment,
                           .script_word = script_word,
                           .death_word = death_word,
                           .data_state_block = data_state_block,
                           .print_clear = print_clear,
                           .encounter_print = encounter_print,
                           .data_print_line = data_print_line};
}  // namespace curse

struct held_rig : rig {
  explicit held_rig(const held_facts& facts) : p(facts) {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(p.fingerprint, digest));
    box->seams().loaded(digest, image_load_segment);
    put_word(image_load_segment, p.script_word, script_segment);
    put_word(image_load_segment, p.death_word, death_segment);
    if (p.pause_word != 0) {
      put_word(image_load_segment, p.pause_word, pause_segment);
    }
    put_word(p.data_segment, p.data_state_block, block_offset);
    put_word(p.data_segment, static_cast<std::uint16_t>(p.data_state_block + 2),
             block_segment);
  }

  [[nodiscard]] std::uint16_t paused_in() const {
    return p.pause_word == 0 ? image_load_segment : pause_segment;
  }

  [[nodiscard]] std::uint16_t hold(
      std::uint16_t ax, std::uint16_t from_segment = other_segment,
      std::uint16_t from_offset = other_return) const {
    box->memory().ram()[cpu::physical_address(paused_in(), p.push_point)] =
        0xF4;
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 2), from_offset);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 4),
             from_segment);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = paused_in();
    r.ip = p.push_point;
    r[cpu::sreg::ds] = p.data_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    r[cpu::reg16::bp] = frame;
    r[cpu::reg16::ax] = ax;
    box->step();
    return box->processor().regs()[cpu::reg16::ax];
  }

  [[nodiscard]] std::uint16_t tick_down(
      std::uint16_t dx, std::uint16_t from_segment = other_segment,
      std::uint16_t from_offset = other_return) const {
    box->memory()
        .ram()[cpu::physical_address(image_load_segment, p.countdown)] = 0xF4;
    put_word(stack_segment, frame, p.pause_return);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 2), paused_in());
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 8), from_offset);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 10),
             from_segment);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = p.countdown;
    r[cpu::sreg::ds] = p.data_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    r[cpu::reg16::bp] = static_cast<std::uint16_t>(frame + 6);
    r[cpu::reg16::dx] = dx;
    box->step();
    return box->processor().regs()[cpu::reg16::dx];
  }

  /// Let `milliseconds` of virtual time go by somewhere no point is.
  void elapse(unsigned milliseconds) const {
    box->memory().ram()[cpu::physical_address(idle_segment, 0)] = 0xEB;
    box->memory().ram()[cpu::physical_address(idle_segment, 1)] = 0xFE;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = idle_segment;
    r.ip = 0;
    static_cast<void>(box->run(
        box->time() + (ticks{milliseconds} * pit_input_hz) / 1000U + 1U));
  }

  void script_prints(std::string_view line) const {
    box->memory()
        .ram()[cpu::physical_address(p.data_segment, p.data_print_line)] =
        static_cast<std::uint8_t>(line.size());
    for (std::size_t i = 0; i < line.size(); ++i) {
      box->memory().ram()[cpu::physical_address(
          p.data_segment,
          static_cast<std::uint16_t>(p.data_print_line + 1 + i))] =
          static_cast<std::uint8_t>(line[i]);
    }
    box->memory().ram()[cpu::physical_address(script_segment, p.print_clear)] =
        0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = script_segment;
    r.ip = p.print_clear;
    r[cpu::sreg::ds] = p.data_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    box->step();
  }

  /// The encounter menu's call, clearing, with a `Delay` that spends
  /// `each` milliseconds of virtual time before it returns; run until the
  /// call has gone, and answer how many slices it took.
  [[nodiscard]] unsigned menu_waits(unsigned each,
                                    unsigned key_after = 0) const {
    const std::uint32_t delay =
        cpu::physical_address(image_load_segment, p.delay_entry);
    box->memory().ram()[delay] = 0x90;
    box->memory().ram()[delay + 1] = 0xCA;
    box->memory().ram()[delay + 2] = 0x02;
    box->memory().ram()[delay + 3] = 0x00;
    box->memory()
        .ram()[cpu::physical_address(script_segment, p.encounter_print)] = 0xF4;
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 4), 1);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = script_segment;
    r.ip = p.encounter_print;
    r[cpu::sreg::ds] = p.data_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    unsigned calls = 0;
    for (int step = 0; step < 10000; ++step) {
      const cpu::registers& now = box->processor().regs();
      if (now[cpu::sreg::cs] == script_segment &&
          now.ip == static_cast<std::uint16_t>(p.encounter_print + 1)) {
        break;
      }
      if (cpu::physical_address(now[cpu::sreg::cs], now.ip) == delay + 1) {
        ++calls;
        if (calls == key_after) {
          type(0x1C0D);
        }
        // The time a slice of the runtime's `Delay` takes: the machine is
        // on the `retf`, and the clock moves while it stands there.
        const cpu::registers saved = box->processor().regs();
        elapse(each);
        box->processor().regs() = saved;
      }
      box->step();
    }
    return calls;
  }

  held_facts p;
};

struct curse_rig : held_rig {
  curse_rig() : held_rig(curse::facts) {}
};

TEST(SeamMessagePauseCurse, HasItsOwnSixPoints) {
  const curse_rig r;
  const seam_definition* s = r.box->seams().find(seam_id);
  ASSERT_NE(s, nullptr);
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(curse::fingerprint, digest));
  const std::span<const seam_point> points = points_on(*s, digest);
  ASSERT_EQ(points.size(), 6U);
  EXPECT_TRUE(points[0].module.is_resident_image());
  EXPECT_EQ(points[0].offset, curse::push_point);
  EXPECT_EQ(points[1].offset, curse::countdown);
  EXPECT_EQ(points[2].offset, curse::read_key);
  for (std::size_t i = 3; i < 6; ++i) {
    EXPECT_EQ(points[i].module.load_segment_at, curse::script_word);
    EXPECT_EQ(points[i].module.file_offset, 2313U);
    EXPECT_EQ(points[i].module.length, 14858U);
  }
  EXPECT_EQ(points[3].offset, curse::print_append);
  EXPECT_EQ(points[4].offset, curse::print_clear);
  EXPECT_EQ(points[5].offset, curse::encounter_print);
  EXPECT_EQ(r.box->seams().enable(seam_id), seam_reason::none);
}

TEST(SeamMessagePauseCurse, IsOffByDefault) {
  const curse_rig r;
  EXPECT_EQ(r.hold(curse::speed_four), curse::speed_four);
  EXPECT_EQ(r.tick_down(1), 1U);
}

TEST(SeamMessagePauseCurse, HoldsThePauseToTheSettingInVirtualTime) {
  const curse_rig r;
  r.arm();
  EXPECT_EQ(r.hold(curse::speed_four), 1500U) << "the count, raised";
  EXPECT_EQ(attention_now(*r.box), attention::message);
  EXPECT_EQ(r.tick_down(900), 900U) << "not the count's last millisecond";
  EXPECT_EQ(r.tick_down(1), 2U)
      << "the count ran out before the moment: one millisecond more";
  r.elapse(1500);
  EXPECT_EQ(attention_now(*r.box), attention::none);
  EXPECT_EQ(r.tick_down(1), 1U) << "the moment has come: the count ends it";
}

TEST(SeamMessagePauseCurse, HoldsALongerGameSpeedToTheSettingToo) {
  const curse_rig r;
  r.arm();
  EXPECT_EQ(r.hold(2000), 2000U) << "the game speed's count is left";
  EXPECT_EQ(r.tick_down(1), 2U)
      << "but a short millisecond is no answer to how long it was";
}

TEST(SeamMessagePauseCurse, ASettingOfZeroAddsNothing) {
  const curse_rig r;
  r.arm();
  ASSERT_EQ(r.box->seams().set_setting(seam_id, 0), seam_reason::none);
  EXPECT_EQ(r.hold(curse::speed_four), curse::speed_four);
  EXPECT_EQ(r.tick_down(1), 1U);
}

TEST(SeamMessagePauseCurse, AKeyEndsThePauseAndIsTaken) {
  const curse_rig r;
  r.arm();
  EXPECT_EQ(r.hold(curse::speed_four), 1500U);
  r.type(0x1C0D);
  EXPECT_EQ(r.tick_down(900), 1U);
  EXPECT_EQ(r.keys_waiting(), 0U);
  EXPECT_EQ(r.tick_down(1), 1U) << "and the moment is gone with it";
}

TEST(SeamMessagePauseCurse, LeavesTheBeatsItKeeps) {
  const curse_rig r;
  r.arm();
  EXPECT_EQ(r.hold(curse::speed_four, death_segment, curse::death_in_a_fight),
            curse::speed_four)
      << "the death's sound runs on through it";
  EXPECT_EQ(r.tick_down(1, death_segment, curse::death_in_a_fight), 1U);
  EXPECT_EQ(r.hold(curse::speed_four, death_segment, curse::death_elsewhere),
            curse::speed_four);
  EXPECT_EQ(r.hold(curse::speed_four, script_segment, curse::animation_return),
            curse::speed_four)
      << "a frame of a script's animation";
  r.set_approach(2);
  EXPECT_EQ(r.hold(curse::speed_four, script_segment, curse::script_return),
            curse::speed_four)
      << "a beat of an approach";
  r.set_approach(0);
  EXPECT_EQ(r.hold(curse::speed_four, script_segment, curse::script_return),
            1500U)
      << "the script's pause after the approach is a message's";
}

TEST(SeamMessagePauseCurse, PoolOfRadiancesPointsAreNotItsPoints) {
  const curse_rig r;
  r.arm();
  EXPECT_EQ(r.hold(speed_one, death_segment, death_in_a_fight), 1500U)
      << "Pool of Radiance's death routine is not where Curse's is";
}

TEST(SeamMessagePauseCurse, WaitsBeforeTheMenuInVirtualTime) {
  const curse_rig r;
  r.arm();
  r.script_prints("A LINE THE MENU WOULD WIPE");
  EXPECT_EQ(r.unread(), 1U);
  EXPECT_EQ(r.menu_waits(30), 50U)
      << "thirty milliseconds a slice, as the runtime's fifty are at 386";
  EXPECT_EQ(r.unread(), 0U);
}

TEST(SeamMessagePauseCurse, AKeyEndsTheWaitBeforeTheMenu) {
  const curse_rig r;
  r.arm();
  r.script_prints("A LINE THE MENU WOULD WIPE");
  EXPECT_EQ(r.menu_waits(30, 3), 3U);
  EXPECT_EQ(r.keys_waiting(), 0U);
}

// --- On Secret of the Silver Blades (#609) -----------------------------------
//
// Curse of the Azure Bonds' mechanism on a third program's facts: the
// same short millisecond, the same animation step, and a compiler that
// puts a `mov sp,bp` between a routine's last call and its `pop bp`.

namespace secret {
constexpr std::string_view fingerprint =
    "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e";
constexpr std::uint16_t push_point = 0x6004;
constexpr std::uint16_t pause_return = 0x600A;
constexpr std::uint16_t countdown = 0xBA48;
constexpr std::uint16_t read_key = 0xBA9C;
constexpr std::uint16_t delay_entry = 0xBA2E;
constexpr std::uint16_t data_segment =
    static_cast<std::uint16_t>(image_load_segment + 0xDE2);
constexpr std::uint16_t script_word = 0x510;
constexpr std::uint16_t script_return = 0x2D62;
constexpr std::uint16_t animation_return = 0x3527;
constexpr std::uint16_t print_append = 0x0AC6;
constexpr std::uint16_t print_clear = 0x0AF1;
constexpr std::uint16_t encounter_print = 0x27B6;
constexpr std::uint16_t data_print_line = 0x90AC;
constexpr std::uint16_t death_word = 0x18C0;
constexpr std::uint16_t death_in_a_fight = 0x1074;
constexpr std::uint16_t death_elsewhere = 0x0E06;
constexpr std::uint16_t data_state_block = 0x67CA;
/// The game's pause at the game speed the program starts with, 4.
constexpr std::uint16_t speed_four = 400;
constexpr held_facts facts{.fingerprint = fingerprint,
                           .push_point = push_point,
                           .pause_return = pause_return,
                           .countdown = countdown,
                           .delay_entry = delay_entry,
                           .data_segment = data_segment,
                           .script_word = script_word,
                           .death_word = death_word,
                           .data_state_block = data_state_block,
                           .print_clear = print_clear,
                           .encounter_print = encounter_print,
                           .data_print_line = data_print_line};
}  // namespace secret

struct secret_rig : held_rig {
  secret_rig() : held_rig(secret::facts) {}
};

TEST(SeamMessagePauseSecret, HasItsOwnSixPoints) {
  const secret_rig r;
  const seam_definition* s = r.box->seams().find(seam_id);
  ASSERT_NE(s, nullptr);
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(secret::fingerprint, digest));
  const std::span<const seam_point> points = points_on(*s, digest);
  ASSERT_EQ(points.size(), 6U);
  EXPECT_TRUE(points[0].module.is_resident_image());
  EXPECT_EQ(points[0].offset, secret::push_point);
  EXPECT_TRUE(points[1].module.is_resident_image());
  EXPECT_EQ(points[1].offset, secret::countdown);
  EXPECT_TRUE(points[2].module.is_resident_image());
  EXPECT_EQ(points[2].offset, secret::read_key);
  for (std::size_t i = 3; i < 6; ++i) {
    EXPECT_EQ(points[i].module.load_segment_at, secret::script_word);
    EXPECT_EQ(points[i].module.file_offset, 3083U);
    EXPECT_EQ(points[i].module.length, 16637U);
  }
  EXPECT_EQ(points[3].offset, secret::print_append);
  EXPECT_EQ(points[4].offset, secret::print_clear);
  EXPECT_EQ(points[5].offset, secret::encounter_print);
  EXPECT_EQ(r.box->seams().enable(seam_id), seam_reason::none);
}

TEST(SeamMessagePauseSecret, IsOffByDefault) {
  const secret_rig r;
  EXPECT_EQ(r.hold(secret::speed_four), secret::speed_four);
  EXPECT_EQ(r.tick_down(1), 1U);
  r.type(0x1C0D);
  EXPECT_EQ(r.tick_down(900), 900U);
  EXPECT_EQ(r.keys_waiting(), 1U);
}

TEST(SeamMessagePauseSecret, HoldsThePauseToTheSettingInVirtualTime) {
  const secret_rig r;
  r.arm();
  EXPECT_EQ(r.hold(secret::speed_four), 1500U) << "the count, raised";
  EXPECT_EQ(r.tick_down(900), 900U) << "not the count's last millisecond";
  EXPECT_EQ(r.tick_down(1), 2U)
      << "the count ran out before the moment: one millisecond more";
  r.elapse(1500);
  EXPECT_EQ(r.tick_down(1), 1U) << "the moment has come: the count ends it";
}

TEST(SeamMessagePauseSecret, HoldsALongerGameSpeedToTheSettingToo) {
  const secret_rig r;
  r.arm();
  EXPECT_EQ(r.hold(2000), 2000U) << "the game speed's count is left";
  EXPECT_EQ(r.tick_down(1), 2U);
}

TEST(SeamMessagePauseSecret, ASettingOfZeroAddsNothing) {
  const secret_rig r;
  r.arm();
  ASSERT_EQ(r.box->seams().set_setting(seam_id, 0), seam_reason::none);
  EXPECT_EQ(r.hold(secret::speed_four), secret::speed_four);
  EXPECT_EQ(r.tick_down(1), 1U);
}

TEST(SeamMessagePauseSecret, AKeyEndsThePauseAndIsTaken) {
  const secret_rig r;
  r.arm();
  EXPECT_EQ(r.hold(secret::speed_four), 1500U);
  r.type(0x1C0D);
  EXPECT_EQ(r.tick_down(900), 1U);
  EXPECT_EQ(r.keys_waiting(), 0U);
  EXPECT_EQ(r.tick_down(1), 1U) << "and the moment is gone with it";
}

TEST(SeamMessagePauseSecret, LeavesTheBeatsItKeeps) {
  const secret_rig r;
  r.arm();
  EXPECT_EQ(r.hold(secret::speed_four, death_segment, secret::death_in_a_fight),
            secret::speed_four)
      << "a death's pause is the program's";
  EXPECT_EQ(r.tick_down(1, death_segment, secret::death_in_a_fight), 1U);
  r.type(0x1C0D);
  EXPECT_EQ(r.tick_down(300, death_segment, secret::death_in_a_fight), 300U)
      << "and a key does not cut it";
  EXPECT_EQ(r.keys_waiting(), 1U);
  EXPECT_EQ(r.hold(secret::speed_four, death_segment, secret::death_elsewhere),
            secret::speed_four);
  EXPECT_EQ(
      r.hold(secret::speed_four, script_segment, secret::animation_return),
      secret::speed_four)
      << "a frame of a script's animation";
  r.set_approach(2);
  EXPECT_EQ(r.hold(secret::speed_four, script_segment, secret::script_return),
            secret::speed_four)
      << "a beat of an approach";
  r.set_approach(0);
  EXPECT_EQ(r.hold(secret::speed_four, script_segment, secret::script_return),
            1500U)
      << "the script's pause after the approach is a message's";
}

TEST(SeamMessagePauseSecret, TheScriptsPauseReturnsToTheFramesRestore) {
  const secret_rig r;
  r.arm();
  r.set_approach(2);
  EXPECT_EQ(r.hold(secret::speed_four, script_segment,
                   static_cast<std::uint16_t>(secret::script_return + 2)),
            1500U)
      << "the `pop bp` two bytes on is where Curse's call returns, not this";
}

TEST(SeamMessagePauseSecret, CursesPointsAreNotItsPoints) {
  const secret_rig r;
  r.arm();
  EXPECT_EQ(r.hold(secret::speed_four, death_segment, curse::death_in_a_fight),
            1500U)
      << "Curse's death routine is not where this program's is";
  EXPECT_EQ(r.hold(secret::speed_four, script_segment, curse::animation_return),
            1500U);
  r.put_word(image_load_segment, curse::death_word, death_segment);
  r.put_word(image_load_segment, secret::death_word, 0x3100);
  EXPECT_EQ(r.hold(secret::speed_four, death_segment, secret::death_in_a_fight),
            1500U)
      << "nor is its load-segment word Curse's";
}

TEST(SeamMessagePauseSecret, WaitsBeforeTheMenuInVirtualTime) {
  const secret_rig r;
  r.arm();
  r.script_prints("A LINE THE MENU WOULD WIPE");
  EXPECT_EQ(r.unread(), 1U);
  EXPECT_EQ(r.menu_waits(30), 50U)
      << "thirty milliseconds a slice, as the runtime's fifty are at 386";
  EXPECT_EQ(r.unread(), 0U);
  EXPECT_EQ(r.menu_waits(30), 0U) << "once per line";
}

TEST(SeamMessagePauseSecret, AKeyEndsTheWaitBeforeTheMenu) {
  const secret_rig r;
  r.arm();
  r.script_prints("A LINE THE MENU WOULD WIPE");
  EXPECT_EQ(r.menu_waits(30, 3), 3U);
  EXPECT_EQ(r.keys_waiting(), 0U);
}

TEST(SeamMessagePauseSecret, AKeyReadIsTimeTheLineHad) {
  const secret_rig r;
  r.arm();
  r.script_prints("A LINE THE MENU WOULD WIPE");
  r.box->memory()
      .ram()[cpu::physical_address(image_load_segment, secret::read_key)] =
      0xF4;
  r.box->processor().reset();
  cpu::registers& regs = r.box->processor().regs();
  regs[cpu::sreg::cs] = image_load_segment;
  regs.ip = secret::read_key;
  regs[cpu::sreg::ds] = secret::data_segment;
  regs[cpu::sreg::ss] = stack_segment;
  regs[cpu::reg16::sp] = frame;
  r.box->step();
  EXPECT_EQ(r.unread(), 0U) << "the program took a key after it";
  EXPECT_EQ(r.menu_waits(30), 0U);
}

// --- On Pools of Darkness ----------------------------------------------------
//
// Secret's pause and animation step at this program's addresses. Its script
// opcode waits through `Delay` itself, at a `push ax` of its own, and a
// death's pause is a message's.

namespace pools {
constexpr std::uint16_t script_delay_push = 0x1774;
constexpr std::uint16_t script_return = 0x177A;
constexpr std::uint16_t animation_return = 0x1EBE;
constexpr std::uint16_t death_in_a_fight = 0x11B1;
constexpr std::uint16_t state_approach = 0x36;
/// The pause at the game speed the shipped saves hold, and the script
/// opcode's own wait.
constexpr std::uint16_t speed_four = 400;
constexpr std::uint16_t script_delay = 600;
constexpr held_facts facts{
    .fingerprint =
        "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69",
    .push_point = 0x551C,
    .pause_return = 0x5522,
    .countdown = 0x76C9,
    .delay_entry = 0x76AC,
    .data_segment = static_cast<std::uint16_t>(image_load_segment + 0x9E7),
    .script_word = 0x410,
    .death_word = 0x1360,
    .data_state_block = 0x87F8,
    .print_clear = 0x0A94,
    .encounter_print = 0x0EE1,
    .data_print_line = 0xB16E};
}  // namespace pools

struct pools_rig : held_rig {
  pools_rig() : held_rig(pools::facts) {}

  /// The script opcode's `push ax`: AX after one step.
  [[nodiscard]] std::uint16_t script_waits(std::uint16_t ax) const {
    box->memory().ram()[cpu::physical_address(script_segment,
                                              pools::script_delay_push)] = 0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = script_segment;
    r.ip = pools::script_delay_push;
    r[cpu::sreg::ds] = p.data_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    r[cpu::reg16::bp] = frame;
    r[cpu::reg16::ax] = ax;
    box->step();
    return box->processor().regs()[cpu::reg16::ax];
  }

  /// A millisecond of the script opcode's own `Delay`, whose far return is
  /// the interpreter's.
  [[nodiscard]] std::uint16_t script_tick(std::uint16_t dx) const {
    box->memory()
        .ram()[cpu::physical_address(image_load_segment, p.countdown)] = 0xF4;
    put_word(stack_segment, frame, pools::script_return);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + 2),
             script_segment);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = p.countdown;
    r[cpu::sreg::ds] = p.data_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = frame;
    r[cpu::reg16::bp] = static_cast<std::uint16_t>(frame + 6);
    r[cpu::reg16::dx] = dx;
    box->step();
    return box->processor().regs()[cpu::reg16::dx];
  }
};

TEST(SeamMessagePauseOnPools, HasSevenPointsAndIsOffByDefault) {
  const pools_rig r;
  EXPECT_EQ(r.hold(pools::speed_four), pools::speed_four);
  EXPECT_EQ(r.script_waits(pools::script_delay), pools::script_delay);
  const seam_definition* s = r.box->seams().find(seam_id);
  ASSERT_NE(s, nullptr);
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(pools::facts.fingerprint, digest));
  EXPECT_EQ(points_on(*s, digest).size(), 7U);
}

TEST(SeamMessagePauseOnPools, HoldsThePauseUntilItsMomentOrAKey) {
  const pools_rig r;
  r.arm();
  EXPECT_EQ(r.hold(pools::speed_four), 1500U);
  EXPECT_EQ(r.tick_down(1), 2U) << "a short millisecond: one more";
  r.type(0x1C0D);
  EXPECT_EQ(r.tick_down(900), 1U);
  EXPECT_EQ(r.keys_waiting(), 0U);
}

TEST(SeamMessagePauseOnPools, ADeathsPauseIsAMessagesAndAnAnimationsIsNot) {
  const pools_rig r;
  r.arm();
  EXPECT_EQ(r.hold(pools::speed_four, death_segment, pools::death_in_a_fight),
            1500U)
      << "the line saying who goes down has no other pause";
  EXPECT_EQ(r.hold(pools::speed_four, script_segment, pools::animation_return),
            pools::speed_four);
}

TEST(SeamMessagePauseOnPools, TheScriptsWaitIsRaisedOnceForAPrintedLine) {
  const pools_rig r;
  r.arm();
  EXPECT_EQ(r.script_waits(pools::script_delay), pools::script_delay)
      << "a step of a walk, with nothing said";
  r.script_prints("A LINE");
  EXPECT_EQ(r.script_waits(pools::script_delay), 1500U);
  EXPECT_EQ(r.script_tick(1), 2U) << "held to its moment";
  r.elapse(1500);
  EXPECT_EQ(r.script_tick(1), 1U);
  EXPECT_EQ(r.script_waits(pools::script_delay), pools::script_delay)
      << "the next is a step again";
}

TEST(SeamMessagePauseOnPools, AnApproachsBeatIsLeftToItsByteCount) {
  const pools_rig r;
  r.arm();
  const auto count =
      static_cast<std::uint16_t>(block_offset + pools::state_approach);
  r.script_prints("A LINE");
  r.put_word(block_segment, count, 0x0002);
  EXPECT_EQ(r.script_waits(pools::script_delay), pools::script_delay);
  r.script_prints("A LINE");
  r.put_word(block_segment, count, 0x0200);
  EXPECT_EQ(r.script_waits(pools::script_delay), 1500U)
      << "the byte after the count is not the count";
}

TEST(SeamMessagePauseOnPools, WaitsBeforeTheMenuThatWipesAPrintedLine) {
  const pools_rig r;
  r.arm();
  r.script_prints("A LINE THE MENU WOULD WIPE");
  EXPECT_EQ(r.menu_waits(30), 50U);
  EXPECT_EQ(r.menu_waits(30), 0U);
}

// --- On Champions of Krynn --------------------------------------------------
//
// Curse of the Azure Bonds' routines at this program's addresses.

namespace champions {
constexpr std::uint16_t script_return = 0x2C3F;
constexpr std::uint16_t animation_return = 0x33FF;
constexpr std::uint16_t death_in_a_fight = 0x106D;
constexpr std::uint16_t death_elsewhere = 0x0E23;
constexpr std::uint16_t speed_four = 400;
constexpr held_facts facts{
    .fingerprint =
        "e51d88ecef07cffe4a14036de3dbdc6ce7e7ff0db7482f3771d6f99eb7bbb956",
    .push_point = 0x5D68,
    .pause_return = 0x5D6E,
    .countdown = 0x98D7,
    .delay_entry = 0x98BC,
    .data_segment = static_cast<std::uint16_t>(image_load_segment + 0xBC6),
    .script_word = 0x3F0,
    .death_word = 0x1170,
    .data_state_block = 0x4B2C,
    .print_clear = 0x0B5D,
    .encounter_print = 0x2687,
    .data_print_line = 0x7430};
}  // namespace champions

struct champions_rig : held_rig {
  champions_rig() : held_rig(champions::facts) {}
};

TEST(SeamMessagePauseChampions, HoldsThePauseUntilItsMomentOrAKey) {
  const champions_rig r;
  EXPECT_EQ(r.hold(champions::speed_four), champions::speed_four) << "off";
  r.arm();
  EXPECT_EQ(r.hold(champions::speed_four), 1500U) << "the count, raised";
  EXPECT_EQ(r.tick_down(1), 2U) << "held past its count";
  r.elapse(1500);
  EXPECT_EQ(r.tick_down(1), 1U) << "the moment has come";
  EXPECT_EQ(r.hold(champions::speed_four), 1500U);
  r.type(0x1C0D);
  EXPECT_EQ(r.tick_down(900), 1U);
  EXPECT_EQ(r.keys_waiting(), 0U);
}

TEST(SeamMessagePauseChampions, LeavesTheBeatsItKeeps) {
  const champions_rig r;
  r.arm();
  for (const std::uint16_t from :
       {champions::death_in_a_fight, champions::death_elsewhere}) {
    EXPECT_EQ(r.hold(champions::speed_four, death_segment, from),
              champions::speed_four);
  }
  EXPECT_EQ(r.hold(champions::speed_four, script_segment,
                   champions::animation_return),
            champions::speed_four);
  r.set_approach(2);
  EXPECT_EQ(
      r.hold(champions::speed_four, script_segment, champions::script_return),
      champions::speed_four)
      << "a beat of an approach";
  r.set_approach(0);
  EXPECT_EQ(
      r.hold(champions::speed_four, script_segment, champions::script_return),
      1500U);
}

TEST(SeamMessagePauseChampions, WaitsBeforeTheMenuThatWipesAPrintedLine) {
  const champions_rig r;
  r.arm();
  EXPECT_EQ(r.menu_waits(30), 0U) << "nothing printed, nothing to read";
  r.script_prints("A LINE THE MENU WOULD WIPE");
  EXPECT_EQ(r.menu_waits(30), 50U);
}

// --- On Gateway to the Savage Frontier ---------------------------------------
//
// Curse of the Azure Bonds' interpreter, and a pause in the text's overlay
// with two lengths: one in a fight and one elsewhere.

namespace gateway {
constexpr std::uint16_t script_return = 0x2AC2;
constexpr std::uint16_t animation_return = 0x33AB;
constexpr std::uint16_t death_in_a_fight = 0x1267;
constexpr std::uint16_t speed_four = 400;
constexpr std::uint16_t speed_four_elsewhere = 620;
constexpr std::uint16_t data_keys_held = 0x178C;
constexpr held_facts in_a_fight{
    .fingerprint =
        "0222834b801d9bae16b50ede0b1e738be5aa4803440980915081a1e5cfca5c00",
    .push_point = 0x0D61,
    .pause_return = 0x0D67,
    .countdown = 0x2699,
    .delay_entry = 0x267C,
    .data_segment = static_cast<std::uint16_t>(image_load_segment + 0x4C7),
    .script_word = 0x410,
    .death_word = 0x1300,
    .data_state_block = 0x5D6C,
    .print_clear = 0x0BD6,
    .encounter_print = 0x2450,
    .data_print_line = 0x8A70,
    .pause_word = 0x1580};
constexpr held_facts elsewhere = [] {
  held_facts f = in_a_fight;
  f.push_point = 0x0D76;
  f.pause_return = 0x0D7C;
  return f;
}();
}  // namespace gateway

struct gateway_rig : held_rig {
  explicit gateway_rig(const held_facts& facts = gateway::elsewhere)
      : held_rig(facts) {}
};

TEST(SeamMessagePauseOnGateway, HoldsEitherLengthUntilItsMomentOrAKey) {
  for (const auto& [facts, count] :
       {std::pair<held_facts, std::uint16_t>{gateway::in_a_fight,
                                             gateway::speed_four},
        {gateway::elsewhere, gateway::speed_four_elsewhere}}) {
    const gateway_rig r(facts);
    EXPECT_EQ(r.hold(count), count) << "off";
    r.arm();
    EXPECT_EQ(r.hold(count), 1500U) << "the count, raised";
    EXPECT_EQ(r.tick_down(1), 2U) << "held past its count";
    r.elapse(1500);
    EXPECT_EQ(r.tick_down(1), 1U) << "the moment has come";
    EXPECT_EQ(r.hold(count), 1500U);
    r.type(0x1C0D);
    EXPECT_EQ(r.tick_down(900), 1U);
    EXPECT_EQ(r.keys_waiting(), 0U);
  }
}

TEST(SeamMessagePauseOnGateway, AKeyTheProgramHoldsEndsThePauseFirst) {
  const gateway_rig r;
  r.arm();
  EXPECT_EQ(r.hold(gateway::speed_four_elsewhere), 1500U);
  r.type(0x1C0D);
  r.put_word(r.p.data_segment, gateway::data_keys_held, 1);
  EXPECT_EQ(r.tick_down(900), 1U);
  EXPECT_EQ(r.word(r.p.data_segment, gateway::data_keys_held), 0U);
  EXPECT_EQ(r.keys_waiting(), 1U) << "the one behind it is the next prompt's";
}

TEST(SeamMessagePauseOnGateway, ADeathsPauseIsAMessagesAndABeatIsNot) {
  const gateway_rig r;
  r.arm();
  EXPECT_EQ(r.hold(gateway::speed_four_elsewhere, death_segment,
                   gateway::death_in_a_fight),
            1500U);
  EXPECT_EQ(r.hold(gateway::speed_four_elsewhere, script_segment,
                   gateway::animation_return),
            gateway::speed_four_elsewhere);
  r.set_approach(2);
  EXPECT_EQ(r.hold(gateway::speed_four_elsewhere, script_segment,
                   gateway::script_return),
            gateway::speed_four_elsewhere)
      << "a beat of an approach";
}

TEST(SeamMessagePauseOnGateway, AScriptsPauseIsAMessagesOnlyAfterALine) {
  const gateway_rig r;
  r.arm();
  EXPECT_EQ(r.hold(gateway::speed_four_elsewhere, script_segment,
                   gateway::script_return),
            gateway::speed_four_elsewhere)
      << "a step of a walk";
  r.type(0x1C0D);
  EXPECT_EQ(r.tick_down(300, script_segment, gateway::script_return), 300U);
  EXPECT_EQ(r.keys_waiting(), 1U);
  r.script_prints("A LINE");
  EXPECT_EQ(r.hold(gateway::speed_four_elsewhere, script_segment,
                   gateway::script_return),
            1500U);
  EXPECT_EQ(r.tick_down(300, script_segment, gateway::script_return), 1U);
  EXPECT_EQ(r.hold(gateway::speed_four_elsewhere, script_segment,
                   gateway::script_return),
            gateway::speed_four_elsewhere)
      << "the next is a step again";
}

TEST(SeamMessagePauseOnGateway, WaitsBeforeTheMenuThatWipesAPrintedLine) {
  const gateway_rig r;
  r.arm();
  EXPECT_EQ(r.menu_waits(30), 0U) << "nothing printed, nothing to read";
  r.script_prints("A LINE THE MENU WOULD WIPE");
  EXPECT_EQ(r.menu_waits(30), 50U);
}

// --- The setting, through the engine (#531) --------------------------------

TEST(SeamSetting, StartsAtTheDefinitionsInitial) {
  const rig r;
  EXPECT_EQ(r.box->seams().setting(seam_id), 1500U);
  EXPECT_EQ(r.box->seams().setting("code-wheel"), 0U)
      << "a seam that takes no number answers zero";
  EXPECT_EQ(r.box->seams().setting("no-such-seam"), 0U);
}

TEST(SeamSetting, RefusesWhatItCannotTakeAndChangesNothing) {
  const rig r;
  EXPECT_EQ(r.box->seams().set_setting("no-such-seam", 1),
            seam_reason::unknown_seam);
  EXPECT_EQ(r.box->seams().set_setting("code-wheel", 1),
            seam_reason::no_setting);
  EXPECT_EQ(r.box->seams().set_setting(seam_id, 10001),
            seam_reason::setting_out_of_range);
  EXPECT_EQ(r.box->seams().setting(seam_id), 1500U);
  EXPECT_EQ(r.box->seams().set_setting(seam_id, 10000), seam_reason::none);
  EXPECT_EQ(r.box->seams().setting(seam_id), 10000U);
}

TEST(SeamSetting, IsSetWhetherTheSeamIsOnOrOff) {
  const rig r;
  EXPECT_EQ(r.box->seams().set_setting(seam_id, 2000), seam_reason::none);
  r.arm();
  EXPECT_EQ(r.pause(speed_one), 2000U);
  ASSERT_EQ(r.box->seams().disable(seam_id), seam_reason::none);
  r.arm();
  EXPECT_EQ(r.box->seams().setting(seam_id), 2000U)
      << "an enable does not start the number over";
}

TEST(SeamSetting, OutlivesAReset) {
  const rig r;
  ASSERT_EQ(r.box->seams().set_setting(seam_id, 2000), seam_reason::none);
  r.box->reset();
  EXPECT_EQ(r.box->seams().setting(seam_id), 2000U)
      << "a person's choice outlasts the run it was made in";
}

TEST(SeamSetting, IsNotMachineState) {
  const rig a;
  const rig b;
  ASSERT_EQ(b.box->seams().set_setting(seam_id, 2000), seam_reason::none);
  EXPECT_EQ(hash_state(*a.box).whole, hash_state(*b.box).whole);
}

// --- The setting, in a recording (#531) ------------------------------------

TEST(SeamSetting, ASeamLineCarriesItsNumber) {
  replay_event event{};
  constexpr std::string_view line = "seam message-pause 2750";
  ASSERT_TRUE(parse_replay_line(std::span<const char>(line), event));
  EXPECT_EQ(event.kind, replay_line::seam);
  EXPECT_EQ(event.id_text(), seam_id);
  EXPECT_TRUE(event.have_setting);
  EXPECT_EQ(event.setting, 2750U);

  std::array<char, 64> out{};
  const std::size_t length = format_replay_line(event, out);
  EXPECT_EQ(std::string_view(out.data(), length), "seam message-pause 2750\n");
}

TEST(SeamSetting, ASeamLineWithoutANumberIsTheOldLine) {
  replay_event event{};
  constexpr std::string_view line = "seam quick-steps";
  ASSERT_TRUE(parse_replay_line(std::span<const char>(line), event));
  EXPECT_FALSE(event.have_setting);
  std::array<char, 64> out{};
  const std::size_t length = format_replay_line(event, out);
  EXPECT_EQ(std::string_view(out.data(), length), "seam quick-steps\n");
}

TEST(SeamSetting, ASeamLineRefusesWhatIsNotANumber) {
  replay_event event{};
  for (const std::string_view line :
       {"seam message-pause x", "seam message-pause 65536",
        "seam message-pause 1 2"}) {
    EXPECT_FALSE(parse_replay_line(std::span<const char>(line), event)) << line;
  }
}

}  // namespace
}  // namespace amberfolio::machine
