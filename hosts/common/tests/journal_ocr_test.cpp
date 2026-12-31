// SPDX-License-Identifier: AGPL-3.0-only
//
// The whitespace an engine's reading answers, as a test (journal_ocr.h).
//
// The interface half of an OCR engine that nobody can check by running an
// engine: no real one runs in CI, and both hosts' own engines need a
// program or a library that is not there. What *is* checkable is the join
// — the one piece of an entry's shape that neither engine decides — and
// this is it, because the rule reads as an arbitrary count of newlines
// until you know what the reader does with each of them.
//
// One newline is a space (#316), so it is what two pieces of one flowing
// entry get; a blank line is a paragraph, so it is what a boundary the
// fact table measured as a break gets (#361). Getting the second wrong
// runs the sentence before the break into the sentence after it, on one
// line, which is what #361 was.
//
// And what becomes of a piece's own reading before it is joined
// (`journal_correct_piece`), which both hosts' engines go through.

#include "amberfolio/host/journal_ocr.h"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "amberfolio/host/journal_extract.h"
#include "amberfolio/host/journal_facts.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

TEST(JournalJoin, TheFirstPieceIsNotJoinedToAnything) {
  std::string out;
  journal_join_piece(out, "one", false);
  EXPECT_EQ(out, "one");
}

TEST(JournalJoin, AFirstPieceThatOpensAParagraphStillOpensNothing) {
  // The fact table forbids it (`journal_facts_test.cpp`), but a caller
  // that got it wrong should not be able to open a reading with a blank
  // line: there is nothing before it to break from.
  std::string out;
  journal_join_piece(out, "one", true);
  EXPECT_EQ(out, "one");
}

TEST(JournalJoin, TwoPiecesOfOneFlowingEntryAreOneNewlineApart) {
  // A boundary is a continuation, so the reader reads the join as a
  // space: an entry is in pieces from running out of column, not from
  // the writer stopping (#331).
  std::string out;
  journal_join_piece(out, "the sentence runs", false);
  journal_join_piece(out, "on to here", false);
  EXPECT_EQ(out, "the sentence runs\non to here");
}

TEST(JournalJoin, APieceTheTableCallsAParagraphGetsABlankLine) {
  std::string out;
  journal_join_piece(out, "one thought ends.", false);
  journal_join_piece(out, "Another begins.", true);
  EXPECT_EQ(out, "one thought ends.\n\nAnother begins.");
}

TEST(JournalJoin, AThreePieceEntryCanBeBothAtOnce) {
  // Which is exactly the one entry that made this necessary: its prose
  // resumes under its own drawing as a new paragraph, and then flows
  // into the next column mid-sentence (#357, #361).
  std::string out;
  journal_join_piece(out, "over the drawing.", false);
  journal_join_piece(out, "Under the drawing, and", true);
  journal_join_piece(out, "on into the next column.", false);
  EXPECT_EQ(out,
            "over the drawing.\n\nUnder the drawing, and\n"
            "on into the next column.");
}

/// A scan of one piece with `fixes` for its edition's lines.
[[nodiscard]] journal_scan ScanWith(std::span<const journal_line_fix> fixes,
                                    journal_part part) {
  journal_scan scan;
  scan.parts.push_back(std::move(part));
  scan.line_fixes = fixes;
  return scan;
}

[[nodiscard]] std::string Corrected(const journal_scan& scan,
                                    std::string_view read) {
  return journal_correct_piece(scan, scan.parts.front(), read);
}

TEST(JournalCorrect, APieceMeasuredWithoutEitherComesBackAsItWas) {
  const journal_scan scan = ScanWith({}, {});
  EXPECT_EQ(Corrected(scan, "One line\n\nand Another\n"),
            "One line\n\nand Another\n");
}

TEST(JournalCorrect, AOneParagraphPieceHasNoBlankLineInIt) {
  journal_part part;
  part.one_paragraph = true;
  const journal_scan scan = ScanWith({}, part);
  EXPECT_EQ(Corrected(scan, "one line\n\n\nand another\nand a third"),
            "one line\nand another\nand a third");
}

TEST(JournalCorrect, SmallCapitalsArePutInCapitals) {
  journal_part part;
  part.capitals = true;
  const journal_scan scan = ScanWith({}, part);
  EXPECT_EQ(Corrected(scan, "A SmaLL Title: 4\xE2\x80\x99s"),
            "A SMALL TITLE: 4\xE2\x80\x99S");
}

TEST(JournalCorrect, ALineIsPutRightByWhatItReadsAsAndNoOtherIs) {
  const std::uint32_t line = journal_reading_check("a qreat dooi, open");
  const std::array<journal_line_fix, 3> fixes{{
      {.line = line, .at = 2, .read = "q", .printed = "g"},
      {.line = line, .at = 11, .read = "i", .printed = "r"},
      {.line = line, .at = 12, .read = ",", .printed = ""},
  }};
  const journal_scan scan = ScanWith(fixes, {});
  EXPECT_EQ(Corrected(scan, "it was\na qreat dooi, open\na qreat dooi, shut"),
            "it was\na great door open\na qreat dooi, shut");
}

TEST(JournalCorrect, ALineEndIsTheLinesOwnAndCanGo) {
  // A compound broken at its hyphen. Left on its line's end the hyphen is
  // the column's, and the reader drops it.
  const std::array<journal_line_fix, 1> fixes{{
      {.line = journal_reading_check("a well-"),
       .at = 7,
       .read = "\n",
       .printed = ""},
  }};
  const journal_scan scan = ScanWith(fixes, {});
  EXPECT_EQ(Corrected(scan, "a well-\nmade door"), "a well-made door");
  EXPECT_EQ(Corrected(scan, "a well-"), "a well-")
      << "the last line of a piece has no line end to take away";
}

TEST(JournalCorrect, ARowThatIsNotOverWhatItSaysLeavesTheLineAlone) {
  const std::uint32_t line = journal_reading_check("a qreat door");
  const std::array<journal_line_fix, 2> fixes{{
      {.line = line, .at = 2, .read = "q", .printed = "g"},
      {.line = line, .at = 8, .read = "b", .printed = "d"},
  }};
  const journal_scan scan = ScanWith(fixes, {});
  EXPECT_EQ(Corrected(scan, "a qreat door"), "a qreat door");
}

TEST(JournalCorrect, ACheckIsTheFirstFourBytesOfTheLinesDigest) {
  // SHA-256 of "abc" (FIPS 180-4's own example).
  EXPECT_EQ(journal_reading_check("abc"), 0xBA7816BFU);
}

}  // namespace
}  // namespace amberfolio::host
