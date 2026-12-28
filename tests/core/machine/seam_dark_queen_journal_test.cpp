// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal reader on The Dark Queen of Krynn
// (seam_dark_queen_journal.cpp): what a script cites, the word on the
// party's bar, and the page that takes the bar's place. The test stands at a
// point with what the program has there, and reads what one step leaves
// (seam_dark_queen_rig.h). What a page says is seam_journal_test.cpp's.

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "gtest/gtest.h"
#include "seam_dark_queen_rig.h"

namespace amberfolio::machine {
namespace {

using namespace dark_queen_rig;  // NOLINT(google-build-using-namespace)

constexpr std::uint16_t script_paragraph = 0x25A4;
constexpr std::uint16_t entry_cited = 0x32CA;
constexpr std::uint16_t line_ready = 0x1D2D;
constexpr std::uint16_t data_line = 0xB487;
constexpr std::uint16_t data_command = 0xB1C7;
constexpr std::uint8_t print_on = 0x11;
constexpr std::uint8_t print_anew = 0x12;

constexpr std::uint16_t partys_bar_entry = 0x1AEF;
constexpr std::uint16_t partys_bar_made = 0x1B2D;
constexpr std::uint16_t partys_bar_answer = 0x1BE1;
constexpr std::uint16_t overland_bar_answer = 0x1E1F;
constexpr std::uint16_t words_chosen = 0x0D36;
constexpr std::uint16_t button_drawn = 0x020E;
constexpr std::uint16_t back_in_bar_loop = 0x10BF;

constexpr std::uint16_t items_paragraph = 0x1AA6;
constexpr std::uint16_t poll = 0x15E3;
constexpr std::uint16_t poll_has_a_key = 0x1714;
constexpr std::uint16_t poll_chose_nothing = 0x17B0;
constexpr std::uint16_t poll_chose = 0x17B3;
constexpr std::uint16_t poll_returns = 0x17B8;

constexpr std::uint16_t frame_paragraph = 0x10B2;
constexpr std::uint16_t draw_frame = 0x03B5;
constexpr std::uint16_t screen_paragraph = 0x077E;
constexpr std::uint16_t draw_screen = 0x1AD1;

constexpr std::uint16_t data_bar_text = 0xA763;
constexpr std::uint16_t data_bar_is_new = 0xA6B5;
constexpr std::uint16_t data_bar_key = 0xA6B2;
constexpr std::uint16_t data_words = 0xAF15;
constexpr std::uint16_t data_party_words = 0x3EE2;
constexpr std::uint16_t data_aim_words = 0x3EF2;
constexpr std::uint16_t data_answer_is_a_key = 0xC2F5;

constexpr std::uint16_t kind_directions = 4;
constexpr std::uint8_t word_encamp = 4;
constexpr std::uint8_t word_inventory = 7;
constexpr std::uint8_t word_next = 0;
constexpr std::uint8_t word_exit = 5;
constexpr std::uint8_t no_word = 0xFF;

constexpr std::uint16_t down = 0x104;
constexpr std::uint16_t escape = 0x1B;

constexpr std::uint16_t party_list_offset = 0x0100;
constexpr std::uint16_t aim_list_offset = 0x0200;
constexpr std::uint16_t caller_frame = 0xF100;
constexpr std::uint8_t halt = 0xF4;

constexpr std::string_view partys_words =
    "Area Cast View Encamp Search Look Inv";
constexpr std::string_view partys_words_with_notes =
    "Area Cast View Encamp Search Look Notes";

struct at_the_bar : adventuring {
  at_the_bar() : adventuring(20, 6, north, "journal") {
    section_is(section_adventure, true);
    put_word(data_segment, data_party_words, party_list_offset);
    put_word(data_segment, data_party_words + 2, data_segment);
    put_word(data_segment, data_aim_words, aim_list_offset);
    put_word(data_segment, data_aim_words + 2, data_segment);
    for (const std::uint16_t ends :
         std::array{poll_chose_nothing, poll_chose, poll_returns}) {
      put(live(items_paragraph), ends, halt);
    }
    put(live(frame_paragraph), draw_frame, far_return);
    put(live(screen_paragraph), draw_screen, far_return);
    arm();
  }

  [[nodiscard]] const journal_state& journal() const { return box->journal(); }

  void cite(std::uint16_t number) const {
    stand_on(script_paragraph, entry_cited);
    regs()[cpu::reg16::ax] = number;
    step();
  }

  /// A script prints `line`, with the command that wipes the box or not.
  void print(std::string_view line, std::uint8_t command = print_anew) const {
    string_is(data_line, line);
    put(data_segment, data_command, command);
    step_at(script_paragraph, line_ready);
  }
  [[nodiscard]] std::vector<std::uint16_t> cited() const {
    std::vector<std::uint16_t> out;
    for (const journal_seen_row& row : journal().seen()) {
      out.push_back(row.what.number);
    }
    return out;
  }

  void text_is(std::string_view text) const { string_is(data_bar_text, text); }
  void string_is(std::uint16_t at, std::string_view text) const {
    for (const char character : text) {
      put(data_segment, at++, static_cast<std::uint8_t>(character));
    }
    put(data_segment, at, 0);
  }
  [[nodiscard]] std::string text() const {
    std::string out;
    for (std::uint16_t at = data_bar_text; byte(data_segment, at) != 0; ++at) {
      out += static_cast<char>(byte(data_segment, at));
    }
    return out;
  }
  void pair_is(unsigned pair, std::uint8_t word, std::uint8_t letter) const {
    const auto at = static_cast<std::uint16_t>(data_words + (2 * pair));
    put(data_segment, at, word);
    put(data_segment, static_cast<std::uint16_t>(at + 1), letter);
  }
  [[nodiscard]] std::array<std::uint8_t, 2> pair(unsigned which) const {
    const auto at = static_cast<std::uint16_t>(data_words + (2 * which));
    return {byte(data_segment, at),
            byte(data_segment, static_cast<std::uint16_t>(at + 1))};
  }
  void no_pairs() const {
    for (unsigned i = 0; i < 20; ++i) {
      pair_is(i, no_word, no_word);
    }
  }

  /// A bar's words are in the buffer: `list` is where its whole list is.
  void words_of(std::uint16_t list) const {
    push(std::array<std::uint16_t, 5>{0, 0, 0, list, data_segment});
    step_at(bar_paragraph, words_chosen);
  }
  /// The party's bar, as far as its words.
  void partys_bar() const {
    no_pairs();
    pair_is(0, word_encamp, 'E');
    pair_is(1, word_inventory, 'I');
    text_is(partys_words);
    words_of(party_list_offset);
  }

  void wait() const {
    push(std::array<std::uint16_t, 2>{back_in_bar_loop, live(bar_paragraph)});
    step_at(items_paragraph, poll);
  }
  /// The key as the poll then has it.
  [[nodiscard]] std::uint16_t press(std::uint16_t key) const {
    push(std::array<std::uint16_t, 3>{caller_frame, back_in_bar_loop,
                                      live(bar_paragraph)});
    stand_on(items_paragraph, poll_has_a_key);
    regs()[cpu::reg16::ax] = key;
    step();
    return regs()[cpu::reg16::ax];
  }
  void answer(std::uint8_t what, bool a_key,
              std::uint16_t at = partys_bar_answer) const {
    put(data_segment, data_answer_is_a_key, a_key ? 1 : 0);
    stand_on(bar_paragraph, at);
    regs().set(cpu::reg8::al, what);
    step();
  }
  [[nodiscard]] std::uint8_t answered() const {
    return regs().get(cpu::reg8::al);
  }
  [[nodiscard]] bool answered_with_a_key() const {
    return byte(data_segment, data_answer_is_a_key) != 0;
  }

  /// The bar is asked for: the list of words it is given.
  [[nodiscard]] std::uint16_t bar_begins() const {
    push(std::array<std::uint16_t, 6>{0, 0, 0, 0, party_list_offset,
                                      data_segment});
    step_at(bar_paragraph, partys_bar_entry);
    return stacked(8);
  }

  void open_the_list() const {
    partys_bar();
    ASSERT_EQ(press('N'), 'N');
    answer(word_inventory, false);
    ASSERT_EQ(journal().reader(), journal_reader_mode::listing);
    static_cast<void>(bar_begins());
    wait();
  }
};

TEST(DarkQueenJournal, AScriptsCommandPutsItsEntryOnTheList) {
  const at_the_bar r;
  r.cite(54);
  ASSERT_EQ(r.journal().seen().size(), 1U);
  EXPECT_EQ(r.journal().seen()[0].what.number, 54U);
  EXPECT_EQ(r.journal().seen()[0].what.kind, journal_kind::entry);
  r.cite(0);
  r.cite(0x100);
  EXPECT_EQ(r.journal().seen().size(), 1U) << "no numbers of an entry";
}

TEST(DarkQueenJournal, ALineAScriptPrintsPutsItsEntryOnTheList) {
  const at_the_bar r;
  r.print("The day is written down as journal entry 12.");
  r.print("You keep it as journal entry # 5.");
  EXPECT_EQ(r.cited(), (std::vector<std::uint16_t>{5, 12}));
}

TEST(DarkQueenJournal, ALineIsReadAcrossTwoCommandsAndNotAcrossAWipe) {
  const at_the_bar r;
  r.print("What she says is journal entry");
  r.print(" 21.", print_on);
  EXPECT_EQ(r.cited(), (std::vector<std::uint16_t>{21}));
  r.print("There is no entry");
  r.print("9 of them stand here.");
  EXPECT_EQ(r.cited(), (std::vector<std::uint16_t>{21}));
}

TEST(DarkQueenJournal, ALineThatEndsInANumberOfTheJournalNamesIt) {
  const at_the_bar r;
  r.print("You copy it into your JOURNAL and number the page 33.");
  EXPECT_EQ(r.cited(), (std::vector<std::uint16_t>{33}));
  r.print("There are 40 more.");
  r.print("The JOURNAL has 40 leaves and a clasp.");
  r.print("The JOURNAL weighs 4000.");
  EXPECT_EQ(r.cited(), (std::vector<std::uint16_t>{33}));
}

TEST(DarkQueenJournal, NotesIsInThePlaceOfInvOnThePartysBar) {
  const at_the_bar r;
  r.partys_bar();
  EXPECT_EQ(r.text(), partys_words_with_notes);
  EXPECT_EQ(r.pair(1), (std::array<std::uint8_t, 2>{word_inventory, 'N'}));
}

TEST(DarkQueenJournal, NotesIsAfterEncampOnTheOverlands) {
  const at_the_bar r;
  r.put_word(data_segment, data_mode, 3);
  r.put_word(data_segment, data_bar_kind, kind_directions);
  r.no_pairs();
  r.pair_is(0, word_encamp, 'E');
  r.text_is("Encamp");
  r.words_of(party_list_offset);
  EXPECT_EQ(r.text(), "Encamp Notes");
  EXPECT_EQ(r.pair(1), (std::array<std::uint8_t, 2>{word_inventory, 'N'}));
}

TEST(DarkQueenJournal, AnotherListsBarIsLeftAlone) {
  const at_the_bar r;
  r.no_pairs();
  r.pair_is(0, word_inventory, 'E');
  r.text_is("Exit");
  r.words_of(aim_list_offset);
  EXPECT_EQ(r.text(), "Exit");
}

TEST(DarkQueenJournal, AWordThatEndsAtTheEdgeGetsTheSideOfItsButton) {
  const at_the_bar r;
  r.partys_bar();
  constexpr std::uint16_t item = 0x0300;
  constexpr std::uint16_t item_key = 0x1D;
  constexpr std::uint16_t to_draw = 1;
  r.put(data_segment, item + item_key, 'N');
  for (const unsigned y : {187U, 188U, 197U, 198U}) {
    for (const std::uint16_t page :
         std::array<std::uint16_t, 2>{0xA000, 0xA400}) {
      r.put_pixel(319, y, 0x33, page);
    }
  }
  r.push(std::array<std::uint16_t, 6>{0, 0, 0, item, data_segment, to_draw});
  r.step_at(bar_paragraph, button_drawn);
  for (const std::uint16_t page :
       std::array<std::uint16_t, 2>{0xA000, 0xA400}) {
    EXPECT_EQ(r.pixel(319, 187, page), 0x33U);
    EXPECT_EQ(r.pixel(319, 188, page), 0U);
    EXPECT_EQ(r.pixel(319, 197, page), 0U);
    EXPECT_EQ(r.pixel(319, 198, page), 0x33U);
  }
}

TEST(DarkQueenJournal, ChoosingItOpensTheListAndTheProgramDoesNothing) {
  const at_the_bar r;
  r.partys_bar();
  EXPECT_EQ(r.press('N'), 'N');
  r.answer(word_inventory, false);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.answered(), escape);
  EXPECT_TRUE(r.answered_with_a_key());
}

TEST(DarkQueenJournal, ItsAnswerOnTheOverlandIsNoWord) {
  const at_the_bar r;
  r.partys_bar();
  r.put_word(data_segment, data_mode, 3);
  r.put_word(data_segment, data_bar_kind, kind_directions);
  r.answer(word_inventory, false, overland_bar_answer);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.answered(), 0U);
  EXPECT_FALSE(r.answered_with_a_key());
}

TEST(DarkQueenJournal, IGoesOnOpeningTheItems) {
  const at_the_bar r;
  r.partys_bar();
  EXPECT_EQ(r.press('i'), 'N') << "the letter the bar has a word for";
  r.answer(word_inventory, false);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.answered(), word_inventory);
  EXPECT_FALSE(r.answered_with_a_key());
}

TEST(DarkQueenJournal, WhileItIsUpTheBarIsMadeOfTheReadersWords) {
  const at_the_bar r;
  r.partys_bar();
  r.answer(word_inventory, false);
  EXPECT_EQ(r.bar_begins(), aim_list_offset);
  EXPECT_EQ(r.pair(0)[0], word_exit) << "nothing to page through";
  EXPECT_EQ(r.pair(1)[0], no_word);

  for (std::uint16_t number = 1; number <= 30; ++number) {
    r.cite(number);
  }
  static_cast<void>(r.bar_begins());
  EXPECT_EQ(r.pair(0)[0], word_next);
  EXPECT_EQ(r.pair(1)[0], word_exit);
}

TEST(DarkQueenJournal, TheListsBarHasInvWhenThePartyHasAnything) {
  const at_the_bar r;
  constexpr std::uint16_t first_thing = 0x6F;
  r.put(state_segment, first_thing, 1);
  r.partys_bar();
  r.answer(word_inventory, false);
  static_cast<void>(r.bar_begins());
  r.pair_is(0, word_exit, 'E');
  r.text_is("Exit");
  r.words_of(aim_list_offset);
  EXPECT_EQ(r.text(), "Inv Exit");
  EXPECT_EQ(r.pair(1), (std::array<std::uint8_t, 2>{word_inventory, 'I'}));

  EXPECT_EQ(r.press('I'), 0U);
  EXPECT_EQ(r.regs().ip, poll_chose + 1);
  r.answer(0, true);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.answered(), word_inventory);
  EXPECT_FALSE(r.answered_with_a_key());
}

TEST(DarkQueenJournal, ThePageIsDrawnOnBothPagesOfTheScreen) {
  const at_the_bar r;
  r.open_the_list();
  constexpr std::uint8_t panel = 0x17;
  for (const std::uint16_t page :
       std::array<std::uint16_t, 2>{0xA000, 0xA400}) {
    EXPECT_EQ(r.pixel(8, 8, page), panel) << "its title's row";
    EXPECT_EQ(r.pixel(311, 183, page), panel) << "its last row";
    EXPECT_EQ(r.pixel(7, 8, page), 0U) << "the frame";
    EXPECT_EQ(r.pixel(312, 183, page), 0U) << "the frame";
  }
}

TEST(DarkQueenJournal, AClickOnThePageWalksNobody) {
  const at_the_bar r;
  r.put(data_segment, data_bar_is_new, 1);
  r.step_at(bar_paragraph, partys_bar_made);
  EXPECT_EQ(r.byte(data_segment, data_bar_is_new), 1U);
  r.open_the_list();
  r.step_at(bar_paragraph, partys_bar_made);
  EXPECT_EQ(r.byte(data_segment, data_bar_is_new), 0U);
}

TEST(DarkQueenJournal, AKeyOnTheListIsTheReadersAndNoItems) {
  const at_the_bar r;
  r.cite(5);
  r.cite(6);
  r.open_the_list();
  static_cast<void>(r.press(down));
  EXPECT_EQ(r.regs().ip, poll_chose_nothing + 1);
  EXPECT_EQ(r.journal().list_cursor(), 1U);
}

TEST(DarkQueenJournal, EscapeLeavesTheBarAndTheScreenIsDrawnAgain) {
  const at_the_bar r;
  r.open_the_list();
  static_cast<void>(r.press(escape));
  EXPECT_EQ(r.regs().ip, poll_chose + 1);
  EXPECT_EQ(r.word(data_segment, data_bar_key), escape);

  r.put(live(screen_paragraph), draw_screen, 0xEB);
  r.put(live(screen_paragraph), draw_screen + 1, 0xFE);
  r.answer(escape, true);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.regs()[cpu::sreg::cs], live(screen_paragraph));
  EXPECT_EQ(r.regs().ip, draw_screen);
  r.put(live(screen_paragraph), draw_screen, far_return);
  r.step();
  EXPECT_EQ(r.answered(), escape);
  EXPECT_TRUE(r.answered_with_a_key());
}

TEST(DarkQueenJournal, SwitchedOffWithThePageUpItGivesTheScreenBackFirst) {
  const at_the_bar r;
  r.open_the_list();
  ASSERT_EQ(r.box->seams().disable(r.id), seam_reason::none);
  EXPECT_TRUE(r.box->seams().armed(r.id));
  r.wait();
  EXPECT_EQ(r.regs().ip, poll_returns + 1);
  r.answer(escape, true);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::closed);
  EXPECT_FALSE(r.box->seams().armed(r.id));
}

TEST(DarkQueenJournal, SwitchedOnAtABarThatWaitsItHasItMadeAgainOnce) {
  const at_the_bar r;
  r.no_pairs();
  r.pair_is(0, word_encamp, 'E');
  r.wait();
  EXPECT_EQ(r.regs().ip, poll_returns + 1);
  r.answer(escape, true);
  EXPECT_EQ(r.answered(), escape);
  EXPECT_TRUE(r.answered_with_a_key());
  r.wait();
  EXPECT_EQ(r.regs().ip, poll + 1);
}

TEST(DarkQueenJournal, SwitchedOnAtTheOverlandsBarNoKeyIsAnswered) {
  // The overland's loop goes on over an unknown word, as `Notes` there is.
  const at_the_bar r;
  r.put_word(data_segment, data_mode, 3);
  r.put_word(data_segment, data_bar_kind, kind_directions);
  r.no_pairs();
  r.pair_is(0, word_encamp, 'E');
  r.wait();
  ASSERT_EQ(r.regs().ip, poll_returns + 1);
  r.answer(escape, true, overland_bar_answer);
  EXPECT_EQ(r.answered(), 0U);
  EXPECT_FALSE(r.answered_with_a_key());
}

}  // namespace
}  // namespace amberfolio::machine
