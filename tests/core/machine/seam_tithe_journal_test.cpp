// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal on The Candle Tithe (seam_tithe_journal.cpp): what goes on the
// list, the word on the party's command line, and the reader's own screen.
//
// Every line below is this file's own.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/screen_text.h"
#include "amberfolio/machine/seam.h"
#include "gtest/gtest.h"
#include "seam_tithe_rig.h"

namespace amberfolio::machine {
namespace {

using namespace tithe_rig;  // NOLINT(google-build-using-namespace)

constexpr std::string_view the_line = "MOVE LOOK CAMP";
constexpr std::string_view with_notes = "MOVE LOOK CAMP NOTES";

/// A host with a text for entry 1 and nothing else.
class one_entry final : public seam_host_services {
 public:
  void serve(machine& box, seam_host_service which,
             std::uint32_t argument) override {
    if (which == seam_host_service::journal_art) {
      box.journal().refuse_art(0);
    } else if (which == seam_host_service::journal_open) {
      if (journal_open_citation(argument).number == 1) {
        box.journal().deliver(text);
      } else {
        box.journal().refuse(journal_delivery::no_entry);
      }
    }
  }
  std::string text{"A TITLE\n\nThe first line of it."};
};

struct at_the_line : rig {
  at_the_line() : rig("journal") {
    box->seams().set_host(&host);
    arm();
  }

  [[nodiscard]] const journal_state& journal() const { return box->journal(); }

  void print(std::string_view message, bool wipes = true) const {
    string_is(message_segment, 0x20, message);
    put(block_segment, at_message_wipes, wipes ? 1 : 0);
    put_word(stack_segment, stack_top + 4, 0x20);
    put_word(stack_segment, stack_top + 6, message_segment);
    step_at(print_message);
  }
  [[nodiscard]] std::vector<unsigned> cited() const {
    std::vector<unsigned> out;
    for (const journal_seen_row& row : journal().seen()) {
      out.push_back(row.what.number);
    }
    return out;
  }

  /// The program makes a command line of `words`.
  void make(std::string_view words) const {
    string_is(block_segment, at_bar_words, words);
    put_word(block_segment, at_bar_length,
             static_cast<std::uint16_t>(words.size()));
    step_at(bar_ready);
  }
  [[nodiscard]] std::string words() const {
    std::string out;
    const unsigned length = word(block_segment, at_bar_length);
    for (unsigned i = 0; i < length; ++i) {
      out += static_cast<char>(
          byte(block_segment, static_cast<std::uint16_t>(at_bar_words + i)));
    }
    EXPECT_EQ(
        byte(block_segment, static_cast<std::uint16_t>(at_bar_words + length)),
        0U)
        << "the zero after them";
    return out;
  }
  /// A word is chosen: the letter as the program then has it.
  [[nodiscard]] std::uint8_t answer(char letter) const {
    put(block_segment, at_answer, static_cast<std::uint8_t>(letter));
    step_at(bar_answered);
    return byte(block_segment, at_answer);
  }

  void open_the_list() const {
    make(the_line);
    ASSERT_EQ(answer('N'), 0U);
    wait(2);
  }
  void press(std::uint16_t key) const {
    type(key);
    wait(2);
  }
  void click(std::uint8_t column, std::uint8_t row) const {
    put(block_segment, at_clicked + 1, column);
    put(block_segment, at_clicked + 2, row);
    put(block_segment, at_clicked, 1);
    wait(2);
    EXPECT_EQ(byte(block_segment, at_clicked), 0U) << "it is taken";
  }

  [[nodiscard]] std::string read(unsigned column, unsigned row,
                                 unsigned count) const {
    show();
    text_grid grid{};
    EXPECT_EQ(read_screen_text(*box, grid), screen_text_trouble::none);
    std::string out;
    for (unsigned i = 0; i < count; ++i) {
      const std::uint8_t code = grid[(row * 40) + column + i].code;
      out += code < 0x80 && code != 0 ? static_cast<char>(code) : '?';
    }
    return out;
  }

  one_entry host;
};

// --- The list ---------------------------------------------------------------

TEST(TitheJournal, AMessageThatNamesAnEntryPutsItOnTheList) {
  const at_the_line r;
  r.print("NOTHING IS WRITTEN HERE.");
  EXPECT_TRUE(r.cited().empty());
  r.print("YOU COPY IT OUT AS JOURNAL ENTRY 1.");
  EXPECT_EQ(r.cited(), (std::vector<unsigned>{1}));
}

TEST(TitheJournal, AMessageThatGoesOnIsReadWithWhatItGoesOnFrom) {
  const at_the_line r;
  r.print("SEE JOURNAL ENTRY ");
  r.print("2.", false);
  EXPECT_EQ(r.cited(), (std::vector<unsigned>{2}));
  r.print("SEE JOURNAL ENTRY ");
  r.print("3 OF THEM.");
  EXPECT_EQ(r.cited(), (std::vector<unsigned>{2})) << "the window was wiped";
}

TEST(TitheJournal, AnotherGameBeginsWithNothingOnTheList) {
  const at_the_line r;
  r.make(the_line);
  r.print("JOURNAL ENTRY 1.");
  r.now(title, no_bar);
  r.wait();
  EXPECT_TRUE(r.cited().empty());
}

// --- The word ---------------------------------------------------------------

TEST(TitheJournal, NotesIsTheLastWordOfThePartysLine) {
  const at_the_line r;
  r.make(the_line);
  EXPECT_EQ(r.words(), with_notes);
}

TEST(TitheJournal, NotesIsOnNoOtherLine) {
  const at_the_line r;
  r.now(exploring, choice_bar);
  r.make("YES NO");
  EXPECT_EQ(r.words(), "YES NO");
  r.now(fighting, partys_bar);
  r.make(the_line);
  EXPECT_EQ(r.words(), the_line);
}

TEST(TitheJournal, NotesIsNotThereWithoutRoomOrWithItsLetterTaken) {
  const at_the_line r;
  // The line begins a cell in, and NOTES and its space are six.
  constexpr std::string_view fits = "MOVE VIEW LOOK SEARCH CAMP LEAVE Q";
  static_assert(fits.size() == 34);
  constexpr std::string_view just = fits.substr(0, 33);
  r.make(just);
  EXPECT_EQ(r.words(), std::string(just) + " NOTES");
  r.make(fits);
  EXPECT_EQ(r.words(), fits);
  r.make("MOVE NAP CAMP");
  EXPECT_EQ(r.words(), "MOVE NAP CAMP");
  r.make("MAN PLAN");
  EXPECT_EQ(r.words(), "MAN PLAN NOTES") << "an N inside a word is no letter";
}

TEST(TitheJournal, AnyOtherWordIsTheProgramsOwn) {
  const at_the_line r;
  r.make(the_line);
  EXPECT_EQ(r.answer('C'), 'C');
  EXPECT_EQ(r.covered(), 0U);
  // And an N on a line that has no NOTES.
  r.now(exploring, choice_bar);
  r.make("YES NO");
  EXPECT_EQ(r.answer('N'), 'N');
  EXPECT_EQ(r.covered(), 0U);
}

TEST(TitheJournal, SwitchedOnAtALineThatWaitsItHasItMadeAgainOnce) {
  const at_the_line r;
  r.step_at(wait_turn);
  EXPECT_EQ(r.key(), key_escape);
  r.no_keys();
  r.wait(2);
  EXPECT_EQ(r.key(), 0U);
}

TEST(TitheJournal, SwitchedOnAtALineWithAKeyWaitingItWaitsForThatKey) {
  const at_the_line r;
  r.type(key_down);
  r.step_at(wait_turn);
  EXPECT_EQ(r.key(), key_down);
  r.no_keys();
  r.step_at(wait_turn);
  EXPECT_EQ(r.key(), key_escape);
}

// --- The reader -------------------------------------------------------------

TEST(TitheJournal, ChoosingItPutsTheListOverTheScreen) {
  const at_the_line r;
  r.print("JOURNAL ENTRY 1.");
  r.put_pixel(20, 100, 9);
  r.open_the_list();
  EXPECT_EQ(r.covered(), page_over_all);
  // The frame's four arguments, in C's order: left, top, right, bottom.
  EXPECT_EQ(r.word(block_segment, frame_arguments), 1U);
  EXPECT_EQ(r.word(block_segment, frame_arguments + 2), 1U);
  EXPECT_EQ(r.word(block_segment, frame_arguments + 4), 0x26U);
  EXPECT_EQ(r.word(block_segment, frame_arguments + 6), 0x16U);
  EXPECT_EQ(r.pixel(20, 100), 0U);
  EXPECT_EQ(r.read(1, 1, 7), "JOURNAL");
  EXPECT_NE(r.read(1, 3, 38).find("ENTRY 1"), std::string::npos);
  EXPECT_EQ(r.read(1, 24, 4), "EXIT");
}

TEST(TitheJournal, AnEmptyListSaysSo) {
  const at_the_line r;
  r.open_the_list();
  EXPECT_EQ(r.read(1, 3, 13), "THE GAME HAS ");
}

TEST(TitheJournal, AnEntryIsTheHostsText) {
  const at_the_line r;
  r.print("JOURNAL ENTRY 1.");
  r.open_the_list();
  r.press(key_return);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::showing);
  EXPECT_EQ(r.read(1, 3, 7), "A TITLE");
  EXPECT_EQ(r.read(1, 5, 15), "THE FIRST LINE ");
}

TEST(TitheJournal, APictureInTheFontIsNoLetterOnThePage) {
  at_the_line r;
  r.host.text = "A@B %5";
  r.print("JOURNAL ENTRY 1.");
  r.open_the_list();
  r.press(key_return);
  EXPECT_EQ(r.read(1, 3, 6), "A B  5");
}

TEST(TitheJournal, EveryKeyIsTheReadersWhileItIsUp) {
  const at_the_line r;
  r.open_the_list();
  for (const std::uint16_t key : {std::uint16_t{0x1E61}, key_tab, key_down}) {
    r.press(key);
    EXPECT_EQ(r.key(), 0U);
    EXPECT_EQ(r.covered(), page_over_all);
  }
}

TEST(TitheJournal, EscapeGivesTheScreenBack) {
  const at_the_line r;
  r.print("JOURNAL ENTRY 1.");
  r.open_the_list();
  r.press(key_return);
  r.press(key_escape);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.covered(), page_over_all);
  EXPECT_EQ(r.calls_of(redraw_screen), 0U);
  r.press(key_escape);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.covered(), 0U);
  EXPECT_EQ(r.calls_of(redraw_screen), 1U);
  r.wait(2);
  EXPECT_EQ(r.calls_of(redraw_screen), 1U);
}

TEST(TitheJournal, LeavesThePanelOverTheRosterAsItWas) {
  const at_the_line r;
  r.put(block_segment, at_covered, panel_over_roster);
  r.open_the_list();
  EXPECT_EQ(r.covered(), page_over_all | panel_over_roster);
  r.press(key_escape);
  EXPECT_EQ(r.covered(), panel_over_roster);
}

TEST(TitheJournal, AClickOpensALineAndPressesAWord) {
  const at_the_line r;
  r.print("JOURNAL ENTRY 1.");
  r.print("JOURNAL ENTRY 2.");
  r.open_the_list();
  r.click(5, 10);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::listing)
      << "nothing is there";
  r.click(5, 4);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::showing);
  EXPECT_EQ(r.read(1, 3, 7), "A TITLE") << "the second line is entry 1";
  r.click(5, 24);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::showing)
      << "the blank after EXIT";
  r.click(4, 24);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::listing);
  r.click(1, 24);
  EXPECT_EQ(r.journal().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.covered(), 0U);
}

TEST(TitheJournal, SwitchedOffWithThePageUpItGivesTheScreenBackFirst) {
  const at_the_line r;
  r.open_the_list();
  ASSERT_EQ(r.box->seams().disable(r.id), seam_reason::none);
  EXPECT_TRUE(r.box->seams().armed(r.id));
  r.wait();
  EXPECT_EQ(r.covered(), 0U);
  EXPECT_EQ(r.calls_of(redraw_screen), 1U);
  EXPECT_EQ(r.words(), std::string(the_line) + "      ");
  EXPECT_FALSE(r.box->seams().armed(r.id));
}

TEST(TitheJournal, SwitchedOffWithTheWordUpItIsBlankedFirst) {
  const at_the_line r;
  r.make(the_line);
  ASSERT_EQ(r.box->seams().disable(r.id), seam_reason::none);
  r.wait();
  EXPECT_EQ(r.words(), std::string(the_line) + "      ");
  EXPECT_EQ(r.calls_of(redraw_screen), 1U);
  EXPECT_FALSE(r.box->seams().armed(r.id));
}

TEST(TitheJournal, ABlockOfAnotherVersionIsNotTouched) {
  const at_the_line r;
  r.put_word(block_segment, at_version, 2);
  r.make(the_line);
  EXPECT_EQ(r.words(), the_line);
  r.print("JOURNAL ENTRY 1.");
  EXPECT_TRUE(r.cited().empty());
}

}  // namespace
}  // namespace amberfolio::machine
