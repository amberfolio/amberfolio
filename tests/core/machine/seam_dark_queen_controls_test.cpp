// SPDX-License-Identifier: AGPL-3.0-only
//
// The modern controls on The Dark Queen of Krynn
// (seam_dark_queen_controls.cpp, seam_dark_queen_blocks.cpp): the test puts
// a table of items where the program keeps its own, stands at a point of
// the loop that waits for a choice, and reads the flags, the registers and
// the screen after one step (seam_dark_queen_rig.h).

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_entry.h"
#include "gtest/gtest.h"
#include "seam_dark_queen_rig.h"

namespace amberfolio::machine {
namespace {

using namespace dark_queen_rig;  // NOLINT(google-build-using-namespace)

constexpr std::uint16_t items_paragraph = 0x1AA6;
constexpr std::uint16_t poll = 0x15E3;
constexpr std::uint16_t poll_has_a_key = 0x1714;
constexpr std::uint16_t poll_chose_nothing = 0x17B0;
constexpr std::uint16_t back_in_bar_loop = 0x10BF;
constexpr std::uint16_t back_in_page_loop = 0x15C3;
constexpr std::uint16_t back_in_bar_input = 0x1214;
constexpr std::uint16_t button_handler = 0x008E;
constexpr std::uint16_t button_text = 0x01A5;
constexpr std::uint16_t partys_bar_entry = 0x1AEF;
constexpr std::uint16_t partys_bar_answer = 0x1BE1;
constexpr std::uint16_t partys_bar_returns = 0x1BEA;
constexpr std::uint16_t text_paragraph = 0x0A62;
constexpr std::uint16_t set_text = 0x0046;
constexpr std::uint16_t lists_paragraph = 0x0B05;
constexpr std::uint16_t line_paragraph = 0x255D;

constexpr std::uint16_t data_items = 0xDAC7;
constexpr std::uint16_t data_item_count = 0xDAC0;
constexpr std::uint16_t data_words = 0xAF15;
constexpr std::uint16_t data_just_exit = 0x3EE6;
constexpr std::uint16_t data_aim_words = 0x3EF2;
constexpr std::uint16_t data_answer_is_a_key = 0xC2F5;
constexpr std::uint16_t data_overhead_view = 0xCA07;
constexpr std::uint16_t data_party_head = 0xC6E5;

constexpr std::uint16_t kind_party = 1;
constexpr std::uint16_t kind_other = 2;
constexpr std::uint16_t kind_fight = 4;
constexpr std::uint16_t kind_party_menu = 9;

constexpr std::uint8_t unlit = 0x01;
constexpr std::uint8_t hidden = 0x02;
constexpr std::uint8_t whole = 0x40;
constexpr std::uint8_t drawn = 0x80;

constexpr std::uint16_t up = 0x108;
constexpr std::uint16_t down = 0x104;
constexpr std::uint16_t left = 0x106;
constexpr std::uint16_t right = 0x102;
constexpr std::uint16_t home = 0x107;
constexpr std::uint16_t end = 0x105;
constexpr std::uint16_t enter = 0x0D;
constexpr std::uint16_t escape = 0x1B;

constexpr std::uint16_t item_segment = 0x7800;
constexpr std::uint16_t item_bytes = 32;
/// The caller's frame, which the poll's own points to.
constexpr std::uint16_t caller_frame = 0xF100;

/// A machine with a table of items, at one of the program's two loops.
struct at_a_choice : rig {
  at_a_choice() : rig("modern-controls"), video(std::make_unique<ega>(*box)) {
    box->attach(*video);
    section_is(section_interpreter, true);
    put_word(data_segment, data_mode, 4);
    put_word(data_segment, data_bar_kind, kind_other);
    put_word(data_segment, data_items, 0);
    put_word(data_segment, data_items + 2, item_segment);
    put(data_segment, data_no_roster, 1);
    constexpr std::uint8_t halt = 0xF4;
    put(live(items_paragraph), poll_chose_nothing, halt);
    put(live(bar_paragraph), partys_bar_returns, halt);
    arm();
  }

  void add(char letter, std::uint16_t row = 192, std::uint16_t column = 4,
           std::uint8_t flags = drawn, bool button = true) {
    const std::uint16_t at = item(count);
    put_word(item_segment, at, button ? button_handler : 0x1183);
    put_word(item_segment, at + 2,
             live(button ? bar_paragraph : items_paragraph));
    put_word(item_segment, at + 0x10, row);
    put_word(item_segment, at + 0x12, column);
    put(item_segment, at + 0x1C, flags);
    put(item_segment, at + 0x1D, static_cast<std::uint8_t>(letter));
    put_word(data_segment, data_item_count, ++count);
  }
  /// A bar: what takes the keys no word has, and a button a letter.
  void bar(std::string_view letters) {
    count = 0;
    add('\0', 0x8000, 0x8000, drawn, false);
    for (const char letter : letters) {
      add(letter);
    }
  }
  /// The party menu's twelve, its catcher and its region.
  void party_menu() {
    put_word(data_segment, data_mode, 0);
    put_word(data_segment, data_bar_kind, kind_party_menu);
    page = true;
    constexpr std::string_view letters = "CDMTKVARLSBE";
    constexpr std::array<std::uint16_t, 12> rows{59, 66, 73, 80, 87, 94,
                                                 59, 66, 73, 80, 87, 94};
    for (unsigned i = 0; i < letters.size(); ++i) {
      const bool on_the_right = i < 2 || i > 7;
      const bool greyed = letters[i] == 'T' || letters[i] == 'K';
      add(letters[i], rows[i], on_the_right ? 84 : 4,
          static_cast<std::uint8_t>(drawn | (greyed ? unlit : 0)));
    }
    add('\0', 0x8000, 0x8000, drawn, false);
    add('\0', 16, 4, drawn, false);
  }

  void turn() const {
    push(returns());
    step_at(items_paragraph, poll);
  }
  void press(std::uint16_t key) const {
    const auto [offset, segment] = returns();
    push(std::array<std::uint16_t, 3>{caller_frame, offset, segment});
    stand_on(items_paragraph, poll_has_a_key);
    regs()[cpu::reg16::ax] = key;
    box->step();
  }
  /// Whether the key was the seam's own: the poll answers with nothing.
  [[nodiscard]] bool kept() const {
    return regs().ip == poll_chose_nothing + 1;
  }
  [[nodiscard]] std::uint16_t key() const { return regs()[cpu::reg16::ax]; }

  /// The letters lit, which are one or none.
  [[nodiscard]] std::string lit() const {
    std::string found;
    for (unsigned i = 0; i < count; ++i) {
      if ((flags(i) & whole) != 0) {
        found += static_cast<char>(byte(item_segment, item(i) + 0x1D));
      }
    }
    return found;
  }
  [[nodiscard]] std::uint8_t flags(unsigned i) const {
    return byte(item_segment, static_cast<std::uint16_t>(item(i) + 0x1C));
  }
  [[nodiscard]] static std::uint16_t item(unsigned i) {
    return static_cast<std::uint16_t>(i * item_bytes);
  }

  [[nodiscard]] std::array<std::uint16_t, 2> returns() const {
    return page ? std::array<std::uint16_t, 2>{back_in_page_loop,
                                               live(items_paragraph)}
                : std::array<std::uint16_t, 2>{back_in_bar_loop,
                                               live(bar_paragraph)};
  }

  std::unique_ptr<ega> video;
  std::uint16_t count = 0;
  bool page = false;
};

// ---------------------------------------------------------------------------
// The lit word
// ---------------------------------------------------------------------------

TEST(DarkQueenControls, ABarsFirstWordIsLitAndIsDrawnAgain) {
  at_a_choice r;
  r.bar("VMRE");
  r.turn();
  EXPECT_EQ(r.lit(), "V");
  EXPECT_EQ(r.flags(1), whole);
  EXPECT_EQ(r.flags(2), drawn);
}

TEST(DarkQueenControls, AWordThatIsGreyedOrHiddenIsNeverLit) {
  at_a_choice r;
  r.add('\0', 0x8000, 0x8000, drawn, false);
  r.add('A', 192, 4, drawn | unlit);
  r.add('B', 192, 40, drawn | hidden);
  r.add('C');
  r.add('D');
  r.turn();
  EXPECT_EQ(r.lit(), "C");
  r.press(left);
  EXPECT_EQ(r.lit(), "D");
  r.press(right);
  EXPECT_EQ(r.lit(), "C");
}

TEST(DarkQueenControls, LeftAndRightStepABarAroundItsEnds) {
  at_a_choice r;
  r.bar("VMRE");
  r.turn();
  for (const char next : {'M', 'R', 'E', 'V'}) {
    r.press(right);
    EXPECT_EQ(r.lit(), std::string(1, next));
    EXPECT_TRUE(r.kept());
  }
  r.press(left);
  EXPECT_EQ(r.lit(), "E");
  r.press(',');
  EXPECT_EQ(r.lit(), "R");
  r.press('.');
  EXPECT_EQ(r.lit(), "E");
}

TEST(DarkQueenControls, ReturnIsTheLitWordsLetter) {
  at_a_choice r;
  r.bar("VMRE");
  r.turn();
  r.press(right);
  r.press(enter);
  EXPECT_FALSE(r.kept());
  EXPECT_EQ(r.key(), 'M');
}

TEST(DarkQueenControls, EveryOtherKeyIsTheProgramsOwn) {
  at_a_choice r;
  r.bar("VMRE");
  r.turn();
  for (const std::uint16_t key :
       {up, down, home, end, escape, std::uint16_t{'R'}, std::uint16_t{'3'}}) {
    r.press(key);
    EXPECT_FALSE(r.kept()) << key;
    EXPECT_EQ(r.key(), key);
    EXPECT_EQ(r.lit(), "V");
  }
}

TEST(DarkQueenControls, AWaitForReturnIsLeftAlone) {
  at_a_choice r;
  r.add('\0', 0x8000, 0x8000, drawn, false);
  r.add('@', 192, 4, drawn | whole);
  r.turn();
  EXPECT_EQ(r.flags(1), drawn | whole);
  r.press(enter);
  EXPECT_FALSE(r.kept());
  EXPECT_EQ(r.key(), enter);
}

TEST(DarkQueenControls, APageWithKeysOfItsOwnIsLeftAlone) {
  at_a_choice r;
  r.page = true;
  r.add('D');
  r.add('E');
  r.add('\0', 16, 4, drawn, false);
  r.turn();
  EXPECT_EQ(r.lit(), "");
  r.press(right);
  EXPECT_FALSE(r.kept());
  EXPECT_EQ(r.key(), right);
}

TEST(DarkQueenControls, ATableThatIsNoTableIsLeftAlone) {
  at_a_choice r;
  r.bar("VM");
  r.put_word(data_segment, data_item_count, 5000);
  r.turn();
  EXPECT_EQ(r.lit(), "");
}

// ---------------------------------------------------------------------------
// Where the arrows are a move
// ---------------------------------------------------------------------------

TEST(DarkQueenControls, InAFightTheArrowsMoveAndTheCommaAndFullStopStep) {
  at_a_choice r;
  r.put_word(data_segment, data_mode, 5);
  r.put_word(data_segment, data_bar_kind, kind_fight);
  r.bar("AUGQ");
  r.turn();
  EXPECT_EQ(r.lit(), "A");
  for (const std::uint16_t arrow : {left, right, up, down}) {
    r.press(arrow);
    EXPECT_FALSE(r.kept());
    EXPECT_EQ(r.key(), arrow);
  }
  r.press('.');
  EXPECT_TRUE(r.kept());
  EXPECT_EQ(r.lit(), "U");
}

TEST(DarkQueenControls, AnAimBeginsOnTheBlowAndAMoveOnDone) {
  struct begins {
    std::string_view letters;
    std::string_view on;
  };
  for (const begins& each : {begins{.letters = "NPMTCE", .on = "T"},
                             begins{.letters = "NPMCE", .on = "N"},
                             begins{.letters = "TCE", .on = "T"},
                             begins{.letters = "UD", .on = "D"}}) {
    at_a_choice r;
    r.put_word(data_segment, data_mode, 5);
    r.put_word(data_segment, data_bar_kind, kind_fight);
    r.bar(each.letters);
    r.turn();
    EXPECT_EQ(r.lit(), each.on);
  }
}

TEST(DarkQueenControls, AnAimsBarIsKnownByItsWords) {
  at_a_choice r;
  constexpr std::uint16_t input_frame = 0xF200;
  constexpr std::uint16_t bar_frame = 0xF300;
  r.put_word(data_segment, data_mode, 5);
  r.bar("NPMTCE");
  r.put_word(data_segment, data_aim_words, 0x1234);
  r.put_word(data_segment, data_aim_words + 2, 0x7900);
  r.put_word(data_segment, caller_frame, input_frame);
  r.put_word(data_segment, caller_frame + 2, back_in_bar_input);
  r.put_word(data_segment, input_frame, bar_frame);
  r.put_word(data_segment, bar_frame + 0x0C, 0x7900);
  for (const bool the_aims : {true, false}) {
    r.put_word(data_segment, bar_frame + 0x0A, the_aims ? 0x1234 : 0x1235);
    r.push(r.returns());
    r.stand_on(items_paragraph, poll);
    r.regs()[cpu::reg16::bp] = caller_frame;
    r.box->step();
    r.press(right);
    EXPECT_EQ(r.kept(), !the_aims);
  }
}

// ---------------------------------------------------------------------------
// The party's bar
// ---------------------------------------------------------------------------

struct at_the_partys_bar : at_a_choice {
  at_the_partys_bar() {
    put_word(data_segment, data_bar_kind, kind_party);
    put_word(data_segment, data_just_exit, 0x0444);
    put_word(data_segment, data_just_exit + 2, 0x7900);
  }
  /// The program fills the table, `Area` first, and calls its bar.
  void make() const {
    for (std::uint16_t i = 0; i < 7; ++i) {
      put(data_segment, static_cast<std::uint16_t>(data_words + (2 * i)),
          static_cast<std::uint8_t>(i + 1));
      put(data_segment, static_cast<std::uint16_t>(data_words + (2 * i) + 1),
          0);
    }
    push(std::array<std::uint16_t, 6>{0x1111, 0x2222, 0x0100, 0x7900, 0x0200,
                                      0x7900});
    step_at(bar_paragraph, partys_bar_entry);
  }
  void answer(std::uint8_t al, bool a_key) const {
    put(data_segment, data_answer_is_a_key, a_key ? 1 : 0);
    stand_on(bar_paragraph, partys_bar_answer);
    regs().set(cpu::reg8::al, al);
    box->step();
  }
  [[nodiscard]] std::uint8_t first_word() const {
    return byte(data_segment, data_words);
  }
  [[nodiscard]] bool walks() const { return stacked(8) == 0x0444; }
};

TEST(DarkQueenControls, ThePartysBarHasMoveInAreasPlace) {
  const at_the_partys_bar r;
  r.make();
  EXPECT_EQ(r.first_word(), 0);
  EXPECT_EQ(r.byte(data_segment, data_words + 2), 2);
  EXPECT_FALSE(r.walks());
}

TEST(DarkQueenControls, MoveLeavesABarOfExitAloneUntilItIsTaken) {
  for (const bool by_escape : {false, true}) {
    const at_the_partys_bar r;
    r.make();
    r.answer(0, false);
    r.make();
    EXPECT_TRUE(r.walks());
    EXPECT_EQ(r.stacked(10), 0x7900);
    EXPECT_EQ(r.first_word(), 0);
    EXPECT_EQ(r.byte(data_segment, data_words + 1), 0xFF);
    EXPECT_EQ(r.byte(data_segment, data_words + 2), 0xFF);
    // A step is a key, and goes on walking.
    r.answer(0x48, true);
    r.make();
    EXPECT_TRUE(r.walks());
    r.answer(by_escape ? 0x1B : 0, by_escape);
    r.make();
    EXPECT_FALSE(r.walks());
  }
}

TEST(DarkQueenControls, WalkingLeavesTheArrowsToTheProgram) {
  at_the_partys_bar r;
  r.make();
  r.answer(0, false);
  r.bar("E");
  r.turn();
  EXPECT_EQ(r.lit(), "E");
  for (const std::uint16_t arrow : {left, right, up, down}) {
    r.press(arrow);
    EXPECT_FALSE(r.kept());
    EXPECT_EQ(r.key(), arrow);
  }
}

TEST(DarkQueenControls, AtTheBarUpAndDownStepTheParty) {
  at_the_partys_bar r;
  r.make();
  r.bar("MCVESLI");
  r.turn();
  EXPECT_EQ(r.lit(), "M");
  r.press(up);
  EXPECT_EQ(r.key(), home);
  r.press(down);
  EXPECT_EQ(r.key(), end);
  r.press(right);
  EXPECT_EQ(r.lit(), "C");
}

TEST(DarkQueenControls, AnotherChoiceEndsAWalkAndOneCommandAloneDoesNot) {
  for (const bool a_choice : {false, true}) {
    at_the_partys_bar r;
    r.make();
    r.answer(0, false);
    r.put_word(data_segment, data_bar_kind, kind_other);
    r.bar(a_choice ? "YN" : "E");
    r.turn();
    r.put_word(data_segment, data_bar_kind, kind_party);
    r.make();
    EXPECT_EQ(r.walks(), !a_choice);
  }
}

TEST(DarkQueenControls, AnOverheadViewThatWasOnIsAskedToGoOnce) {
  const at_the_partys_bar r;
  r.put(data_segment, data_overhead_view, 1);
  r.make();
  EXPECT_EQ(r.regs().ip, partys_bar_returns + 1);
  EXPECT_EQ(r.regs().get(cpu::reg8::al), 1);
  EXPECT_EQ(r.byte(data_segment, data_answer_is_a_key), 0);
  // Where it cannot go, the bar is made with it there.
  r.make();
  EXPECT_EQ(r.regs().ip, partys_bar_entry + 1);
}

// ---------------------------------------------------------------------------
// The party menu
// ---------------------------------------------------------------------------

TEST(DarkQueenControls, ThePartyMenuBeginsOnWhatComesNext) {
  at_a_choice r;
  r.party_menu();
  r.turn();
  EXPECT_EQ(r.lit(), "B");
}

TEST(DarkQueenControls, ThePartyMenusArrowsGoAboutItsColumns) {
  at_a_choice r;
  r.party_menu();
  r.turn();
  struct moves {
    std::uint16_t key;
    std::string_view to;
  };
  // `Train` and `Knight` are greyed, and stepped over.
  for (const moves& each :
       {moves{.key = down, .to = "E"}, moves{.key = down, .to = "C"},
        moves{.key = up, .to = "E"}, moves{.key = left, .to = "V"},
        moves{.key = up, .to = "M"}, moves{.key = right, .to = "L"}}) {
    r.press(each.key);
    EXPECT_TRUE(r.kept());
    EXPECT_EQ(r.lit(), each.to);
  }
}

TEST(DarkQueenControls, ThePartyMenuMadeAgainKeepsItsPlace) {
  at_a_choice r;
  r.party_menu();
  r.turn();
  r.press(left);
  r.press(enter);
  const std::string was(1, static_cast<char>(r.key()));
  r.count = 0;
  r.party_menu();
  r.turn();
  EXPECT_EQ(r.lit(), was);
}

TEST(DarkQueenControls, ADigitPicksTheMemberOfThatNumber) {
  constexpr std::uint16_t member_paragraph = 0x1F4E;
  constexpr std::uint16_t member_stepped_to = 0x0755;
  constexpr std::uint16_t party = 3;
  at_a_choice r;
  r.party_menu();
  r.put_word(data_segment, data_party_head, 0x10);
  r.put_word(data_segment, data_party_head + 2, record_segment);
  for (std::uint16_t i = 0; i < party; ++i) {
    const auto at = static_cast<std::uint16_t>(0x10 + (i * record_bytes));
    const bool last = i + 1 == party;
    r.put_word(record_segment, at,
               last ? 0 : static_cast<std::uint16_t>(at + record_bytes));
    r.put_word(record_segment, at + 2, last ? 0 : record_segment);
  }
  r.turn();
  r.press('3');
  EXPECT_FALSE(r.kept());
  EXPECT_EQ(r.key(), end);
  r.step_at(member_paragraph, member_stepped_to);
  EXPECT_EQ(r.word(data_segment, stack_top - 4), 0x10 + (2 * record_bytes));
  EXPECT_EQ(r.word(data_segment, stack_top - 2), record_segment);

  // Nobody has the number, and nobody is picked.
  r.press('4');
  EXPECT_TRUE(r.kept());
}

// ---------------------------------------------------------------------------
// Blocks
// ---------------------------------------------------------------------------

TEST(DarkQueenControls, ALitButtonsTextIsBlackOnWhite) {
  constexpr std::uint16_t its_own = 0x0027;
  at_a_choice r;
  r.bar("VM");
  r.turn();
  for (const unsigned which : {1U, 2U}) {
    r.push(std::array<std::uint16_t, 5>{0, 0, 0, r.item(which), item_segment});
    r.stand_on(bar_paragraph, button_text);
    r.regs()[cpu::reg16::di] = its_own;
    r.box->step();
    EXPECT_EQ(r.regs()[cpu::reg16::di], which == 1 ? 0x00F0 : its_own);
  }
}

TEST(DarkQueenControls, AListsSelectedRowIsBlackOnWhiteAndNoOther) {
  struct sets {
    std::uint16_t caller;
    std::uint16_t ink;
    std::uint16_t paper;
    bool block;
  };
  const at_a_choice r;
  for (const sets& each :
       {sets{.caller = lists_paragraph, .ink = 0x0B, .paper = 8, .block = true},
        sets{.caller = lists_paragraph, .ink = 7, .paper = 8, .block = false},
        sets{.caller = bar_paragraph, .ink = 0x0B, .paper = 8, .block = false},
        sets{.caller = 0x1F4E, .ink = 0x0B, .paper = 0, .block = true},
        sets{.caller = 0x1F4E, .ink = 0x0E, .paper = 0, .block = false}}) {
    r.push(std::array<std::uint16_t, 10>{0x1111, live(each.caller), 1, 5,
                                         each.ink, each.paper, 0, 0, 0, 0});
    r.step_at(text_paragraph, set_text);
    EXPECT_EQ(r.stacked(8), each.block ? 0 : each.ink);
    EXPECT_EQ(r.stacked(10), each.block ? 0x0F : each.paper);
  }
}

TEST(DarkQueenControls, ABlockOnAScreenNotShownYetIsOnThatScreenAlone) {
  constexpr std::uint16_t data_drawn_page = 0xCA33;
  constexpr std::uint16_t shown = 0xA000;
  constexpr std::uint16_t hidden_page = 0xA400;
  constexpr unsigned column = 2 * 8;
  constexpr unsigned over_the_row = (5 * 8) - 1;
  const adventuring r(20, 6, north, "modern-controls");
  r.arm();
  r.put(data_segment, 0x0100, 'A');
  for (const std::uint16_t drawn_on : {hidden_page, shown}) {
    r.put_word(data_segment, data_drawn_page, drawn_on);
    r.push(std::array<std::uint16_t, 10>{0, live(lists_paragraph), 2, 5, 0x0B,
                                         8, 0, 0, 0x0100, data_segment});
    r.step_at(text_paragraph, set_text);
    EXPECT_EQ(r.pixel(column, over_the_row, hidden_page), 0x0F);
    EXPECT_EQ(r.pixel(column, over_the_row, shown),
              drawn_on == shown ? 0x0F : 0);
  }
}

TEST(DarkQueenControls, TheOverlandsPictureKeepsNothingOfThePartysBlock) {
  constexpr std::uint16_t roster_paragraph = 0x1F4E;
  constexpr std::uint16_t draw_roster = 0x023B;
  constexpr unsigned column = 0x11 * 8;
  constexpr unsigned over_the_row = (4 * 8) - 1;
  constexpr std::uint8_t paper = 0x17;
  constexpr std::uint8_t picture = 0x1D;
  const adventuring r(20, 6, north, "modern-controls");
  r.arm();
  r.put(data_segment, 0x0100, 'A');
  for (const bool on_the_overland : {false, true}) {
    r.put_word(data_segment, data_mode, 4);
    r.put(state_segment, 0x24, 0);
    r.push(std::array<std::uint16_t, 10>{0, live(roster_paragraph), 0x11, 4,
                                         0x0B, 0, 0, 0, 0x0100, data_segment});
    r.step_at(text_paragraph, set_text);
    ASSERT_EQ(r.pixel(column, over_the_row), 0x0F);
    if (on_the_overland) {
      r.put_word(data_segment, data_mode, 3);
      r.put(state_segment, 0x24, 1);
      r.put_pixel(column, over_the_row, picture, 0xA000);
    }
    r.step_at(roster_paragraph, draw_roster);
    EXPECT_EQ(r.pixel(column, over_the_row), on_the_overland ? picture : paper);
  }
}

TEST(DarkQueenControls, AMarginGoesWithItsRowWhenTheListScrolls) {
  constexpr std::uint16_t scroll_paragraph = 0x15A7;
  constexpr std::uint16_t scroll = 0x0006;
  constexpr std::uint16_t rows_to_draw = 0x0397;
  constexpr std::uint16_t zero = 0x1F40;
  constexpr unsigned column = 2 * 8;
  const auto over = [](unsigned row) { return (row * 8) - 1; };
  const adventuring r(20, 6, north, "modern-controls");
  r.arm();
  r.put(data_segment, 0x0100, 'A');
  // Rows 5 to 14 of the screen, row 9 selected; two rows up, and then so far
  // that the row is out of the list.
  r.push(std::array<std::uint16_t, 10>{0, live(lists_paragraph), 2, 9, 0x0B, 8,
                                       0, 0, 0x0100, data_segment});
  r.step_at(text_paragraph, set_text);
  ASSERT_EQ(r.pixel(column, over(9)), 0x0F);
  const auto move_up = [&r](std::uint16_t rows) {
    r.push(std::array<std::uint16_t, 9>{
        0, live(lists_paragraph), zero + (5 * 4), zero + 4, zero + (15 * 4),
        zero + (37 * 4), static_cast<std::uint16_t>(zero + (rows * 4)), zero,
        8});
    r.step_at(scroll_paragraph, scroll);
  };
  move_up(2);
  EXPECT_NE(r.pixel(column, over(9)), 0x0F);
  EXPECT_NE(r.pixel(column, over(7)), 0x0F);
  r.step_at(lists_paragraph, rows_to_draw);
  EXPECT_EQ(r.pixel(column, over(7)), 0x0F);

  move_up(3);
  r.step_at(lists_paragraph, rows_to_draw);
  EXPECT_NE(r.pixel(column, over(7)), 0x0F);
  EXPECT_NE(r.pixel(column, over(4)), 0x0F);
}

TEST(DarkQueenControls, AMarginGoesWithTheCellsOfAListThatIsOver) {
  constexpr std::uint16_t clear_cells = 0x09A1;
  constexpr unsigned column = 2 * 8;
  constexpr unsigned over_the_row = (17 * 8) - 1;
  const adventuring r(20, 6, north, "modern-controls");
  r.arm();
  r.put(data_segment, 0x0100, 'A');
  // Row 17, the first of the text box: the line is over what is cleared.
  r.push(std::array<std::uint16_t, 10>{0, live(lists_paragraph), 2, 17, 0x0B, 8,
                                       0, 0, 0x0100, data_segment});
  r.step_at(text_paragraph, set_text);
  const auto after_clearing = [&](std::uint16_t caller, std::uint16_t top) {
    r.push(std::array<std::uint16_t, 6>{0, caller, 1, top, 38, 22});
    r.step_at(text_paragraph, clear_cells);
    return r.pixel(column, over_the_row);
  };
  EXPECT_EQ(after_clearing(live(lists_paragraph), 17), 0x0F);
  EXPECT_EQ(after_clearing(live(0x0396), 18), 0x0F);
  EXPECT_NE(after_clearing(live(0x0396), 17), 0x0F);
}

TEST(DarkQueenControls, TheFrameOverAListsFirstRowIsPutBack) {
  constexpr unsigned column = 2 * 8;
  constexpr std::uint8_t paper = 0x17;
  const adventuring r(20, 6, north, "modern-controls");
  r.arm();
  r.put(data_segment, 0x0100, 'A');
  for (const std::uint16_t row : {std::uint16_t{1}, std::uint16_t{2}}) {
    for (const std::uint16_t ink : {std::uint16_t{0x0B}, std::uint16_t{0x07}}) {
      r.push(std::array<std::uint16_t, 10>{0, live(lists_paragraph), 2, row,
                                           ink, 8, 0, 0, 0x0100, data_segment});
      r.step_at(text_paragraph, set_text);
    }
    EXPECT_EQ(r.pixel(column, (row * 8U) - 1), row == 1 ? 0 : paper);
    EXPECT_EQ(r.pixel(column + 8, row * 8U), paper);
  }
}

// ---------------------------------------------------------------------------
// Switched off, and a line of text
// ---------------------------------------------------------------------------

TEST(DarkQueenControls, SwitchedOffAtABarNothingStaysLit) {
  at_a_choice r;
  r.bar("VM");
  r.turn();
  ASSERT_EQ(r.lit(), "V");
  ASSERT_EQ(r.box->seams().disable("modern-controls"), seam_reason::none);
  r.turn();
  EXPECT_EQ(r.lit(), "");
  EXPECT_EQ(r.flags(1), 0);
  r.press(enter);
  EXPECT_EQ(r.key(), enter);
}

TEST(DarkQueenControls, ALineOfTextIsAskedForFromItsFirstLookToItsLast) {
  const at_a_choice r;
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
  r.step_at(line_paragraph, 0x0001);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::reading);
  r.step_at(line_paragraph, 0x03B1);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
}

TEST(DarkQueenControls, ANumberIsALineOfTextToo) {
  // The sheet's own reader of how much to drop, in another section.
  constexpr std::uint16_t number_paragraph = 0x2B3A;
  const at_a_choice r;
  r.step_at(number_paragraph, 0x2586);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
  r.section_is(section_sheet, true);
  r.step_at(number_paragraph, 0x2586);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::reading);
  r.step_at(number_paragraph, 0x2768);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
}

}  // namespace
}  // namespace amberfolio::machine
