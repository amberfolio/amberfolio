// SPDX-License-Identifier: AGPL-3.0-only
//
// The seams on The Dark Queen of Krynn (seam_dark_queen_*.cpp), exercised
// through their mechanism and not through any program: the test stands the
// processor on a point with the registers, the stack and the data the
// program would have there, takes one step, and reads what it left
// (seam_dark_queen_rig.h).

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/attention.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/text_face.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"
#include "seam_dark_queen_rig.h"

namespace amberfolio::machine {
namespace {

using namespace dark_queen_rig;  // NOLINT(google-build-using-namespace)

TEST(DarkQueenSeams, EveryOneIsKnownOnTheProgram) {
  for (const std::string_view id :
       {"cheat-invulnerable", "cheat-kill-all", "cheat-wound-party",
        "message-pause", "story-mode", "font-sans", "font-chisel",
        "code-wheel"}) {
    const rig r(id);
    r.arm();
  }
}

// ---------------------------------------------------------------------------
// The cheats
// ---------------------------------------------------------------------------

/// The damage routine: a far return, the record, the points.
constexpr std::uint16_t damage_paragraph = 0x077E;
constexpr std::uint16_t damage_entry = 0x17A0;

constexpr std::uint16_t data_mode = 0xAE57;
constexpr std::uint16_t mode_camp = 2;
constexpr std::uint16_t mode_combat = 5;
constexpr std::uint16_t data_party_head = 0xC6E5;
constexpr std::uint16_t data_combatants = 0xC3EF;
constexpr std::uint16_t data_combatant_records = 0xB2F8;
constexpr std::uint16_t data_combatant_places = 0xC3F1;
constexpr std::uint16_t data_party_standing = 0xB7F2;
constexpr std::uint16_t data_enemies_standing = 0xB7F3;
constexpr std::uint16_t record_status = 0x64;
constexpr std::uint16_t record_side = 0x66;
constexpr std::uint16_t record_able = 0x18B;
constexpr std::uint16_t record_hit_points = 0x198;
constexpr std::uint16_t status_dead = 6;

/// Records one after another: of the party, then of the other side.
struct people {
  people(const rig& on, unsigned party, unsigned enemies)
      : r(on), all(party + enemies) {
    for (unsigned i = 0; i < all; ++i) {
      const std::uint16_t at = offset(i);
      const bool last = i + 1 == all;
      r.put_word(record_segment, at, last ? std::uint16_t{0} : offset(i + 1));
      r.put_word(record_segment, static_cast<std::uint16_t>(at + 2),
                 last ? std::uint16_t{0} : record_segment);
      set(i, record_side, i < party ? 0 : 1);
      set(i, record_status, 0);
      r.put(record_segment, static_cast<std::uint16_t>(at + record_able), 1);
      r.put(record_segment, static_cast<std::uint16_t>(at + record_hit_points),
            40);
      const auto slot =
          static_cast<std::uint16_t>(data_combatant_records + ((i + 1) * 4));
      r.put_word(data_segment, slot, at);
      r.put_word(data_segment, static_cast<std::uint16_t>(slot + 2),
                 record_segment);
      r.put(data_segment, place(i), 4);
    }
    r.put_word(data_segment, data_party_head, offset(0));
    r.put_word(data_segment, data_party_head + 2, record_segment);
    r.put_word(data_segment, data_combatants, static_cast<std::uint16_t>(all));
    r.put(data_segment, data_party_standing, static_cast<std::uint8_t>(party));
    r.put(data_segment, data_enemies_standing,
          static_cast<std::uint8_t>(enemies));
  }

  [[nodiscard]] static std::uint16_t offset(unsigned i) {
    return static_cast<std::uint16_t>(0x10 + (i * record_bytes));
  }
  [[nodiscard]] static std::uint16_t place(unsigned i) {
    return static_cast<std::uint16_t>(data_combatant_places + ((i + 1) * 6) +
                                      5);
  }
  void set(unsigned i, std::uint16_t field, std::uint16_t value) const {
    r.put_word(record_segment, static_cast<std::uint16_t>(offset(i) + field),
               value);
  }
  [[nodiscard]] std::uint16_t status(unsigned i) const {
    return r.word(record_segment,
                  static_cast<std::uint16_t>(offset(i) + record_status));
  }
  [[nodiscard]] std::uint8_t hit_points(unsigned i) const {
    return r.byte(record_segment,
                  static_cast<std::uint16_t>(offset(i) + record_hit_points));
  }

  const rig& r;
  unsigned all;
};

TEST(DarkQueenInvulnerable, ABlowAtThePartyTakesNothingAndOneAtAnEnemyAll) {
  const rig r("cheat-invulnerable");
  r.arm();
  const people both(r, 1, 1);
  constexpr std::uint16_t points = 17;
  for (const unsigned who : {0U, 1U}) {
    r.push(std::array<std::uint16_t, 5>{0x1111, 0x2222, people::offset(who),
                                        record_segment, points});
    r.step_at(damage_paragraph, damage_entry);
    EXPECT_EQ(r.stacked(8), who == 0 ? 0U : points);
  }
}

TEST(DarkQueenInvulnerable, AFrameThatIsNotThisProgramsIsLeftAlone) {
  const rig r("cheat-invulnerable");
  r.arm();
  const people both(r, 1, 1);
  r.push(std::array<std::uint16_t, 5>{0x1111, 0x2222, people::offset(0),
                                      record_segment, 17});
  r.step_at(damage_paragraph, damage_entry, 0x1234);
  EXPECT_EQ(r.stacked(8), 17U);
}

// ---------------------------------------------------------------------------
// The story mode
// ---------------------------------------------------------------------------

constexpr std::uint16_t data_points = 0xAE55;
constexpr std::uint16_t record_control = 0x9B;

/// A blow of `points` at figure `who`, at one of the two places: what is
/// left of it.
struct blow {
  std::uint16_t paragraph;
  std::uint16_t offset;
  std::uint16_t target;  // in the frame

  [[nodiscard]] std::uint16_t at(const rig& r, unsigned who,
                                 std::uint16_t points) const {
    r.put_word(data_segment, data_points, points);
    r.put_word(data_segment, static_cast<std::uint16_t>(stack_top + target),
               people::offset(who));
    r.put_word(data_segment,
               static_cast<std::uint16_t>(stack_top + target + 2U),
               record_segment);
    r.step_at(paragraph, offset);
    return r.word(data_segment, data_points);
  }
};
constexpr blow rolled{.paragraph = 0x21E4, .offset = 0x16F6, .target = 0x0A};
constexpr blow saved{.paragraph = 0x048F, .offset = 0x226B, .target = 0x06};

TEST(DarkQueenStoryMode, HalvesForThePartyAndDoublesForItsEnemies) {
  const rig r("story-mode");
  r.arm();
  r.box->story().set_on(true);
  r.section_is(section_combat, true);
  r.put_word(data_segment, data_mode, mode_combat);
  const people both(r, 1, 1);
  const auto control = [&](unsigned who, std::uint8_t value) {
    r.put(record_segment,
          static_cast<std::uint16_t>(people::offset(who) + record_control),
          value);
  };
  control(0, 0);
  control(1, 0xA0);
  for (const blow& each : {rolled, saved}) {
    EXPECT_EQ(each.at(r, 0, 13), 7U);
    EXPECT_EQ(each.at(r, 1, 13), 26U);
    EXPECT_EQ(each.at(r, 1, 0), 0U);
  }
  // A member a spell has sent over to the other side.
  control(1, 0xB3);
  for (const blow& each : {rolled, saved}) {
    EXPECT_EQ(each.at(r, 1, 13), 7U);
  }
  // Outside a fight, a poison is what it was.
  r.put_word(data_segment, data_mode, mode_camp);
  EXPECT_EQ(saved.at(r, 0, 13), 13U);
  // And until a player chooses it, a fight is.
  r.put_word(data_segment, data_mode, mode_combat);
  r.box->story().clear();
  for (const blow& each : {rolled, saved}) {
    EXPECT_EQ(each.at(r, 0, 13), 13U);
  }
}

/// The choice: the main loop once a party sets out, the bar of words, and
/// camp's Alter bar, the test playing the routine a question calls.
struct chooser {
  explicit chooser(const rig& on) : r(on) {
    r.arm();
    r.section_is(section_interpreter, true);
    r.section_is(section_camp, true);
    r.put(live(bar_paragraph), ask_words, no_operation);
    for (const auto& [paragraph, offset] : {
             std::array<std::uint16_t, 2>{0x10B2, 0x03B5},
             std::array<std::uint16_t, 2>{0x0A62, set_text},
             std::array<std::uint16_t, 2>{0x09A4, 0x06D3},
         }) {
      r.put(live(paragraph), offset, no_operation);
      r.put(live(paragraph), static_cast<std::uint16_t>(offset + 1U),
            far_return);
    }
    r.put_word(data_segment, data_state, 0x0010);
    r.put_word(data_segment, data_state + 2, state_segment);
    r.put_word(data_segment, data_alter_words, 0x2000);
    r.put_word(data_segment, data_alter_words + 2, state_segment);
  }

  void stand_on(std::uint16_t paragraph, std::uint16_t offset) {
    r.stand_on(paragraph, offset, no_operation);
    segment = live(paragraph);
    past = static_cast<std::uint16_t>(offset + 1U);
  }
  /// Whether the machine comes to a question, and not past the point.
  [[nodiscard]] bool asked() {
    constexpr unsigned enough = 400;
    for (unsigned i = 0; i < enough; ++i) {
      r.box->step();
      const std::uint16_t cs = r.regs()[cpu::sreg::cs];
      const std::uint16_t ip = r.regs().ip;
      if (cs == live(bar_paragraph) && ip == ask_words + 1U) {
        return true;
      }
      if (cs == live(0x0A62) && ip == set_text + 1U) {
        page += ended(8) + "\n";
      }
      if (cs == segment && ip == past) {
        return false;
      }
    }
    ADD_FAILURE() << "it came to neither";
    return false;
  }
  /// The string whose pointer is `by` bytes up a call's arguments.
  [[nodiscard]] std::string ended(std::uint16_t by) const {
    const auto at =
        static_cast<std::uint16_t>(r.regs()[cpu::reg16::sp] + 4U + by);
    return text_at(r.word(data_segment, static_cast<std::uint16_t>(at + 2U)),
                   r.word(data_segment, at));
  }
  [[nodiscard]] std::string text_at(std::uint16_t in,
                                    std::uint16_t offset) const {
    std::string out;
    while (out.size() < 80 && r.byte(in, offset) != 0) {
      out += static_cast<char>(r.byte(in, offset++));
    }
    return out;
  }
  [[nodiscard]] std::string prompt() const { return ended(0); }
  [[nodiscard]] std::string words() const { return ended(4); }

  /// Answer as the routine does, a word's number or a key, whose arguments
  /// the caller takes off.
  void answer(std::uint8_t what, bool a_key = false) const {
    cpu::registers& regs = r.regs();
    const std::uint16_t sp = regs[cpu::reg16::sp];
    r.put(data_segment, data_answer_is_a_key, a_key ? 1 : 0);
    regs.set(cpu::reg8::al, what);
    regs.ip = r.word(data_segment, sp);
    regs[cpu::sreg::cs] =
        r.word(data_segment, static_cast<std::uint16_t>(sp + 2U));
    regs[cpu::reg16::sp] = static_cast<std::uint16_t>(sp + 4U);
  }
  void alter(std::uint8_t number) {
    stand_on(0x25A4, 0x1D19);
    r.put(data_segment, data_answer_is_a_key, 0);
    r.regs().set(cpu::reg8::al, number);
  }

  static constexpr unsigned section_camp = 7;
  static constexpr std::uint8_t no_operation = 0x90;
  static constexpr std::uint16_t ask_words = 0x1E29;
  static constexpr std::uint16_t set_text = 0x0046;
  static constexpr std::uint16_t data_alter_words = 0x3F49;
  static constexpr std::uint16_t data_answer_is_a_key = 0xC2F5;
  static constexpr std::uint8_t escape = 0x1B;
  static constexpr std::uint8_t enter = 0x0D;

  const rig& r;
  std::uint16_t segment{};
  std::uint16_t past{};
  std::string page;
};

TEST(DarkQueenStoryMode, ANewPartyIsAskedAndToldItCanChangeItsMind) {
  const rig r("story-mode");
  chooser at(r);
  at.stand_on(0x1FE9, 0x026C);
  ASSERT_TRUE(at.asked());
  EXPECT_NE(at.page.find("You can change this at any time"), std::string::npos)
      << at.page;
  EXPECT_EQ(at.prompt(), "Play in story mode? ");
  EXPECT_EQ(at.words(), "No Yes") << "Return is the first word's";
  at.answer(1);
  EXPECT_FALSE(at.asked());
  EXPECT_TRUE(r.box->story().on());
  EXPECT_EQ(r.regs()[cpu::reg16::sp], stack_top);

  for (const std::uint8_t key : {chooser::escape, chooser::enter}) {
    r.box->story().set_on(true);
    at.stand_on(0x1FE9, 0x026C);
    ASSERT_TRUE(at.asked());
    at.answer('Z', true);
    ASSERT_TRUE(at.asked()) << "no answer";
    at.answer(key, true);
    EXPECT_FALSE(at.asked());
    EXPECT_FALSE(r.box->story().on());
    EXPECT_EQ(r.regs()[cpu::reg16::sp], stack_top);
  }
}

TEST(DarkQueenStoryMode, APartyWhoseStoryHasBegunIsNotAsked) {
  const rig r("story-mode");
  chooser at(r);
  r.put(state_segment, 0x0010 + 0x16, 4);
  at.stand_on(0x1FE9, 0x026C);
  EXPECT_FALSE(at.asked());
  EXPECT_EQ(at.page, "");
}

TEST(DarkQueenStoryMode, TheAlterBarHasTheWordBeforeTheWayOut) {
  constexpr std::uint16_t bar_text = 0xA763;
  constexpr std::uint16_t words = 0xAF15;
  constexpr std::uint8_t no_word = 0xFF;
  constexpr std::string_view bar = "One Two Three Exit";
  const rig r("story-mode");
  chooser at(r);
  for (const bool alters : {true, false}) {
    std::uint16_t offset = bar_text;
    for (const char letter : bar) {
      r.put(data_segment, offset++, static_cast<std::uint8_t>(letter));
    }
    r.put(data_segment, offset, 0);
    for (std::uint16_t i = 0; i < 40; ++i) {
      r.put(data_segment, static_cast<std::uint16_t>(words + i),
            i < 8 ? static_cast<std::uint8_t>(i / 2U) : no_word);
    }
    at.stand_on(bar_paragraph, 0x0D36);
    r.put_word(data_segment, stack_top + 6, alters ? 0x2000 : 0x2100);
    r.put_word(data_segment, stack_top + 8, state_segment);
    EXPECT_FALSE(at.asked());
    EXPECT_EQ(at.text_at(data_segment, bar_text),
              alters ? "One Two Three Mode Exit" : bar);
    // Its number, and its letter.
    EXPECT_EQ(r.word(data_segment, words + 8), alters ? 0x4D06 : 0xFFFF);
  }
}

TEST(DarkQueenStoryMode, ModeInCampAsksAndTurnsItOnAndOff) {
  constexpr std::uint8_t mode = 6;
  const rig r("story-mode");
  chooser at(r);
  for (const bool was_on : {false, true}) {
    at.alter(mode);
    ASSERT_TRUE(at.asked());
    EXPECT_EQ(at.prompt(), was_on ? "Story mode is on. Turn it off? "
                                  : "Story mode is off. Turn it on? ");
    EXPECT_EQ(at.words(), "Yes No");
    at.answer(1);
    EXPECT_FALSE(at.asked());
    EXPECT_EQ(r.box->story().on(), was_on);

    at.alter(mode);
    ASSERT_TRUE(at.asked());
    at.answer(0);
    EXPECT_FALSE(at.asked());
    EXPECT_EQ(r.box->story().on(), !was_on);
    EXPECT_EQ(r.regs().get(cpu::reg8::al), mode);
    EXPECT_EQ(r.regs()[cpu::reg16::sp], stack_top);
  }
  at.alter(3);
  EXPECT_FALSE(at.asked()) << "another word is the program's";
  EXPECT_EQ(r.regs().get(cpu::reg8::al), 3U);
}

// ---------------------------------------------------------------------------
// The other two cheats
// ---------------------------------------------------------------------------

TEST(DarkQueenKillAll, APullInAFightFellsTheOtherSideAndNobodyElse) {
  const rig r("cheat-kill-all");
  r.arm();
  r.section_is(section_combat, true);
  r.put_word(data_segment, data_mode, mode_combat);
  const people both(r, 2, 3);
  ASSERT_EQ(r.box->seams().pull(r.id, r.box->time()), seam_reason::none);
  r.step_at(0x0100, 0x0000);
  for (unsigned i = 0; i < both.all; ++i) {
    EXPECT_EQ(both.status(i), i < 2 ? 0U : status_dead) << i;
    EXPECT_EQ(r.byte(data_segment, people::place(i)), i < 2 ? 4U : 0U) << i;
  }
  EXPECT_EQ(r.byte(data_segment, data_enemies_standing), 0U);
  EXPECT_EQ(r.byte(data_segment, data_party_standing), 2U);
}

TEST(DarkQueenWoundParty, APullAtCampLeavesEachMemberOnOneHitPoint) {
  const rig r("cheat-wound-party");
  r.arm();
  r.put_word(data_segment, data_mode, mode_camp);
  const people party(r, 3, 0);
  party.set(1, record_status, status_dead);
  ASSERT_EQ(r.box->seams().pull(r.id, r.box->time()), seam_reason::none);
  r.step_at(0x0100, 0x0000);
  EXPECT_EQ(party.hit_points(0), 1U);
  EXPECT_EQ(party.hit_points(1), 40U);
  EXPECT_EQ(party.hit_points(2), 1U);
}

TEST(DarkQueenWoundParty, APullAnywhereElseIsRefused) {
  const rig r("cheat-wound-party");
  r.arm();
  r.put_word(data_segment, data_mode, 4);
  const people party(r, 1, 0);
  ASSERT_EQ(r.box->seams().pull(r.id, r.box->time()), seam_reason::none);
  r.step_at(0x0100, 0x0000);
  EXPECT_EQ(party.hit_points(0), 40U);
  EXPECT_EQ(r.box->seams().status(r.id).fired, 0U);
}

// ---------------------------------------------------------------------------
// The message pause
// ---------------------------------------------------------------------------

constexpr std::uint16_t wait_paragraph = 0x0DF9;
constexpr std::uint16_t wait_top = 0x05C0;
constexpr std::uint16_t wait_end = 0x05D1;
constexpr std::uint16_t pause_paragraph = 0x0A62;
constexpr std::uint16_t speed_call = 0x0972;
constexpr std::uint16_t speed_return = 0x0977;
constexpr std::uint16_t fight_call = 0x0959;
constexpr std::uint16_t fight_return = 0x095E;
constexpr std::uint16_t script_paragraph = 0x2033;
constexpr std::uint16_t script_call = 0x0A2E;
constexpr std::uint16_t script_return = 0x0A33;
constexpr std::uint16_t command_paragraph = 0x25A4;
constexpr std::uint16_t line_printed = 0x1D84;
constexpr std::uint16_t wipe_by_print = 0x1D58;
constexpr std::uint16_t data_line = 0xB487;
constexpr std::uint16_t setting = 1500;
constexpr std::uint16_t a_key = 0x1C0D;

struct talking : rig {
  talking() : rig("message-pause") {
    arm();
    section_is(section_interpreter, true);
    section_is(section_adventure, true);
  }

  void print(char character) const {
    put(data_segment, data_line, static_cast<std::uint8_t>(character));
    put(data_segment, data_line + 1, 0);
    step_at(command_paragraph, line_printed);
  }

  /// A turn of the wait's loop, for a wait called from `from`, itself
  /// called from `by`.
  [[nodiscard]] bool waits_on(std::uint16_t from_paragraph,
                              std::uint16_t from_offset,
                              std::uint16_t by_paragraph = 0,
                              std::uint16_t by_offset = 0) const {
    push(std::array<std::uint16_t, 6>{0, from_offset, live(from_paragraph),
                                      setting, by_offset, live(by_paragraph)});
    put(live(wait_paragraph), wait_end, 0xF4);
    step_at(wait_paragraph, wait_top);
    // The HLT at the top was run, or one at the end was.
    return regs().ip == wait_top + 1;
  }
};

TEST(DarkQueenMessagePause, AMessagesPauseIsRaisedToTheSetting) {
  const talking r;
  for (const std::uint16_t point : {speed_call, fight_call}) {
    r.push(std::array<std::uint16_t, 3>{400, 0x1234, 0x5678});
    r.step_at(pause_paragraph, point);
    EXPECT_EQ(r.stacked(0), setting);
  }
}

TEST(DarkQueenMessagePause, ALongerPauseKeepsItsLength) {
  const talking r;
  r.push(std::array<std::uint16_t, 3>{4000, 0x1234, 0x5678});
  r.step_at(pause_paragraph, speed_call);
  EXPECT_EQ(r.stacked(0), 4000U);
}

TEST(DarkQueenMessagePause, AFallingFigureIsNotAMessage) {
  const talking r;
  r.push(std::array<std::uint16_t, 3>{400, 0x0D71, live(0x2740)});
  r.step_at(pause_paragraph, fight_call);
  EXPECT_EQ(r.stacked(0), 400U);
}

TEST(DarkQueenMessagePause, AKeyEndsAMessagesWaitAndIsTaken) {
  const talking r;
  EXPECT_TRUE(r.waits_on(pause_paragraph, speed_return));
  r.push(std::array<std::uint16_t, 3>{400, 0x1234, 0x5678});
  r.step_at(pause_paragraph, speed_call);
  EXPECT_EQ(attention_now(*r.box), attention::message);
  r.type(a_key);
  EXPECT_FALSE(r.waits_on(pause_paragraph, speed_return));
  EXPECT_EQ(attention_now(*r.box), attention::none);
  EXPECT_FALSE(r.key_waiting());
  r.type(a_key);
  EXPECT_FALSE(r.waits_on(pause_paragraph, fight_return, 0x1234, 0x0100));
}

TEST(DarkQueenMessagePause, AKeyIsLeftToAnyOtherWait) {
  const talking r;
  r.type(a_key);
  EXPECT_TRUE(r.waits_on(0x1111, 0x0222));
  EXPECT_TRUE(r.waits_on(pause_paragraph, fight_return, 0x2740, 0x1041));
  EXPECT_TRUE(r.waits_on(script_paragraph, script_return));
  EXPECT_TRUE(r.key_waiting());
}

TEST(DarkQueenMessagePause, AScriptsWaitIsRaisedAfterALineAndNotWithout) {
  const talking r;
  r.push(std::array<std::uint16_t, 1>{600});
  r.step_at(script_paragraph, script_call);
  EXPECT_EQ(r.stacked(0), 600U);

  r.print('A');
  r.step_at(script_paragraph, script_call);
  EXPECT_EQ(r.stacked(0), setting);
  r.type(a_key);
  EXPECT_FALSE(r.waits_on(script_paragraph, script_return));

  // The line has been waited on, so the next wait is a step of a scene.
  r.push(std::array<std::uint16_t, 1>{600});
  r.step_at(script_paragraph, script_call);
  EXPECT_EQ(r.stacked(0), 600U);
}

TEST(DarkQueenMessagePause, ALineAboutToBeWipedIsWaitedOnFirst) {
  const talking r;
  r.print('A');
  r.stand_on(command_paragraph, wipe_by_print);
  r.box->step();
  EXPECT_EQ(r.regs()[cpu::sreg::cs], live(wait_paragraph));
  EXPECT_EQ(r.regs()[cpu::reg16::sp], stack_top - 6);
  EXPECT_EQ(r.word(data_segment, stack_top - 2), 50U);
}

TEST(DarkQueenMessagePause, ABlankLineAFigureAndAReadOneAreNot) {
  const talking r;
  r.print(' ');
  r.stand_on(command_paragraph, wipe_by_print);
  r.box->step();
  EXPECT_EQ(r.regs()[cpu::sreg::cs], live(command_paragraph));

  // A script's count, a figure at a time.
  r.print('7');
  r.stand_on(command_paragraph, wipe_by_print);
  r.box->step();
  EXPECT_EQ(r.regs()[cpu::sreg::cs], live(command_paragraph));

  // A key read is a player who has had the line in front of them.
  r.print('A');
  r.step_at(0x151E, 0x00E7);
  r.stand_on(command_paragraph, wipe_by_print);
  r.box->step();
  EXPECT_EQ(r.regs()[cpu::sreg::cs], live(command_paragraph));
}

TEST(DarkQueenMessagePause, NothingIsDoneInASectionThatIsNotThere) {
  const talking r;
  r.print('A');
  r.section_is(section_adventure, false);
  r.stand_on(command_paragraph, wipe_by_print);
  r.box->step();
  EXPECT_EQ(r.regs()[cpu::sreg::cs], live(command_paragraph));
}

// ---------------------------------------------------------------------------
// The question
// ---------------------------------------------------------------------------

constexpr std::uint16_t loop_paragraph = 0x1FE9;
constexpr std::uint16_t question_call = 0x0291;
constexpr std::uint16_t question_return = 0x0296;
constexpr std::uint16_t data_answered = 0xBEC0;

TEST(DarkQueenQuestion, IsAskedOnceAndSteppedOverAfter) {
  const rig r("code-wheel");
  r.arm();
  r.section_is(section_interpreter, true);

  // Not asked yet: the call is the program's.
  r.stand_on(loop_paragraph, question_call, 0x9A);
  r.put_word(live(loop_paragraph), question_call + 1, 0x008B);
  r.put_word(live(loop_paragraph), question_call + 3, live(0x26F8));
  r.box->step();
  EXPECT_EQ(r.regs()[cpu::sreg::cs], live(0x26F8));

  // Come back from: it has been asked.
  r.step_at(loop_paragraph, question_return);
  EXPECT_TRUE(r.box->seams().code_wheel_answered());

  // And from then on it is stepped over, with what it would have left.
  r.stand_on(loop_paragraph, question_call, 0x9A);
  r.box->step();
  EXPECT_EQ(r.regs()[cpu::sreg::cs], live(loop_paragraph));
  EXPECT_GE(r.regs().ip, question_return);
  EXPECT_EQ(r.regs().get(cpu::reg8::al), 1U);
  EXPECT_EQ(r.word(data_segment, data_answered), 0x0101U);
  EXPECT_EQ(r.word(data_segment, data_answered + 2), 0x0101U);
}

// ---------------------------------------------------------------------------
// The lettering
// ---------------------------------------------------------------------------

constexpr std::uint16_t glyph_paragraph = 0x00D7;
constexpr std::uint16_t row_loaded = 0x218F;
constexpr std::uint16_t caller_frame = 0xF100;
constexpr std::uint16_t glyph_buffer = 0xF080;

/// The row the program is about to draw of `character`'s, after the step.
[[nodiscard]] std::uint8_t drawn_row(const rig& r, char character, unsigned row,
                                     std::uint8_t own) {
  r.put_word(data_segment, stack_top, caller_frame);
  r.put_word(data_segment, stack_top + 0x0A, glyph_buffer);
  r.put(data_segment, caller_frame + 0x0A,
        static_cast<std::uint8_t>(character - ' '));
  r.stand_on(glyph_paragraph, row_loaded);
  r.regs()[cpu::reg16::si] = static_cast<std::uint16_t>(glyph_buffer + row + 1);
  r.regs().set(cpu::reg8::al, own);
  r.box->step();
  return r.regs().get(cpu::reg8::al);
}

TEST(DarkQueenFont, ACharacterIsDrawnInTheFaceAndASmallLetterAsItsCapital) {
  const rig r("font-sans");
  r.arm();
  constexpr std::uint8_t own = 0x55;
  for (unsigned row = 0; row < text_face::glyph_bytes; ++row) {
    EXPECT_EQ(drawn_row(r, 'A', row, own),
              text_face::row(text_face::face::sans, 'A' % 64, row));
    EXPECT_EQ(drawn_row(r, 'a', row, own), drawn_row(r, 'A', row, own));
    EXPECT_EQ(drawn_row(r, '7', row, own),
              text_face::row(text_face::face::sans, '7', row));
  }
}

TEST(DarkQueenFont, APictureOutOfTheOtherTableIsLeftAlone) {
  const rig r("font-chisel");
  r.arm();
  EXPECT_EQ(drawn_row(r, '\x10', 3, 0x55), 0x55U);
}

}  // namespace
}  // namespace amberfolio::machine
