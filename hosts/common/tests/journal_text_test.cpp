// SPDX-License-Identifier: AGPL-3.0-only
//
// The text route (journal_text.h, #398), over the text probe: a document
// this project writes, whose words are text in an encoding of its own
// invention. Nothing real is anywhere in it — CI has never seen a real
// journal and never will — so what this suite can prove is that the
// route reads what the generator meant, by every step it takes, and that
// it refuses by name what it does not read.

#include "amberfolio/host/journal_text.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/host/journal_extract.h"
#include "amberfolio/host/journal_facts.h"
#include "amberfolio/host/journal_ingest.h"
#include "amberfolio/host/journal_probe.h"
#include "amberfolio/host/journal_store.h"
#include "amberfolio/host/journal_text_probe.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

[[nodiscard]] std::span<const std::uint8_t> bytes(std::string_view text) {
  return {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()};
}

/// The probe edition, with one row swapped for `fragments`: how a test
/// points a box at something the probe's own table never does.
struct one_row {
  journal_entry_fact fact;
  journal_edition edition;

  explicit one_row(std::span<const journal_text_fragment> fragments,
                   std::string_view digest = {})
      : fact{.number = 1, .text = fragments, .text_sha256 = digest},
        edition(journal_text_probe_edition()) {
    edition.entries = std::span<const journal_entry_fact>(&fact, 1);
  }
};

TEST(JournalText, EveryProbeItemReadsAsTheGeneratorMeantIt) {
  const journal_edition& edition = journal_text_probe_edition();
  ASSERT_TRUE(edition.reads_own_text());
  ASSERT_EQ(edition.entries.size(), journal_text_probe_items);
  for (std::size_t i = 0; i < journal_text_probe_items; ++i) {
    std::string text;
    EXPECT_EQ(read_item_text(journal_text_probe_pdf(), edition,
                             edition.entries[i], text),
              journal_trouble::none)
        << i;
    EXPECT_EQ(text, journal_text_probe_text(i)) << i;
  }
}

TEST(JournalText, TheFlowingItemKeepsItsShape) {
  // Said out loud rather than left to the comparison above, because each
  // is a rule a real edition leans on (journal_text.h's six steps).
  const std::string_view entry = journal_text_probe_text(0);
  // The heading, and the indent after it, are a paragraph each...
  EXPECT_EQ(entry.substr(0, 10), "Entry 1:\n\n");
  // ...the discretionary hyphen is gone and the word whole...
  EXPECT_NE(entry.find("folio,"), std::string_view::npos);
  // ...the writer's hyphen stays, two spaces are one, the second column
  // continues the first with a space, and a look-alike is folded.
  EXPECT_NE(entry.find("self-taught scribe, she"), std::string_view::npos);
  EXPECT_NE(entry.find("by night."), std::string_view::npos);
  EXPECT_NE(entry.find("\n\n\u201CTwo"), std::string_view::npos);
  EXPECT_EQ(entry.find('\n', 10), entry.find("\n\n\u201C"));
}

TEST(JournalText, TheIngesterReadsATextEditionWithNoEngine) {
  journal_ingester ingester(journal_probe_table());
  ASSERT_EQ(ingester.begin(journal_text_probe_pdf()), journal_trouble::none);
  EXPECT_TRUE(ingester.reads_own_text());

  journal_store store;
  const journal_ingest_report report = ingester.run(nullptr, store);
  EXPECT_EQ(report.trouble, journal_trouble::none);
  EXPECT_EQ(report.entries, journal_text_probe_items);
  EXPECT_EQ(report.extracted, journal_text_probe_items);
  EXPECT_EQ(report.recognized, journal_text_probe_items);
  EXPECT_EQ(report.first_trouble, journal_trouble::none);
  EXPECT_EQ(report.art, 1U);
  EXPECT_EQ(report.pictures, 1U);

  EXPECT_EQ(store.engine(), journal_text_engine);
  EXPECT_EQ(store.text({.kind = journal_kind::entry, .number = 1}),
            journal_text_probe_text(0));
  EXPECT_EQ(store.text({.kind = journal_kind::tale, .number = 1}),
            journal_text_probe_text(1));
  EXPECT_EQ(store.picture_count(), 1U);

  // The same store shape as a scanned edition's, so it round-trips as
  // one: nothing about a text edition moved the format.
  journal_store again;
  ASSERT_EQ(again.parse(store.serialize()), journal_trouble::none);
  EXPECT_EQ(again.text({.kind = journal_kind::entry, .number = 1}),
            journal_text_probe_text(0));
}

TEST(JournalText, AnEngineHandedToATextEditionIsNeverAsked) {
  journal_ingester ingester(journal_probe_table());
  ASSERT_EQ(ingester.begin(journal_text_probe_pdf()), journal_trouble::none);
  // The probe's fixture engine answers only for the scanned probe's
  // images; asked about anything here it would refuse, and the count
  // below would drop.
  journal_probe_ocr engine;
  journal_store store;
  const journal_ingest_report report = ingester.run(&engine, store);
  EXPECT_EQ(report.recognized, journal_text_probe_items);
  EXPECT_EQ(store.engine(), journal_text_engine);
}

TEST(JournalText, TheScannedProbeIsNotATextEdition) {
  journal_ingester ingester(journal_probe_table());
  ASSERT_EQ(ingester.begin(journal_probe_pdf()), journal_trouble::none);
  EXPECT_FALSE(ingester.reads_own_text());
  std::string text;
  EXPECT_EQ(ingester.read_text(0, text), journal_trouble::no_such_entry);
}

TEST(JournalText, AFontTheFactsDoNotNameIsRefusedInsideABox) {
  const std::array<journal_text_fragment, 1> box{
      {{.page = 1, .box = journal_text_probe_unnamed_font}}};
  const one_row row(box);
  std::string text;
  EXPECT_EQ(
      read_text_fragments(journal_text_probe_pdf(), row.edition, box, text),
      journal_trouble::text_unreadable);
}

TEST(JournalText, AFontTheFactsCallAnOrnamentIsDroppedInsideABox) {
  // A typesetter's dingbat before each heading (#555): its map reads it as
  // a letter, and it is not the item's text. The same box as the refusal
  // above, with the font it holds named an ornament, reads as nothing.
  journal_edition edition = journal_text_probe_edition();
  const journal_text_page& first = edition.pages[0];
  ASSERT_FALSE(first.fonts.empty());
  const std::array<journal_text_font, 2> fonts{
      first.fonts[0], journal_text_font{.resource = "F2",
                                        .offset = first.fonts[0].offset,
                                        .length = first.fonts[0].length,
                                        .decoded = first.fonts[0].decoded,
                                        .filter = first.fonts[0].filter,
                                        .ornament = true}};
  std::array<journal_text_page, 2> pages{edition.pages[0], edition.pages[1]};
  pages[0].fonts = fonts;
  edition.pages = pages;
  const std::array<journal_text_fragment, 1> box{
      {{.page = 1, .box = journal_text_probe_unnamed_font}}};
  std::string text = "left over";
  EXPECT_EQ(read_text_fragments(journal_text_probe_pdf(), edition, box, text),
            journal_trouble::none);
  EXPECT_TRUE(text.empty());
}

/// The probe edition with `F3`, the composite font of its second page,
/// named on that page: read through the simple font's own map, and two
/// bytes to a code or not as `two_byte` says.
struct with_third_font {
  journal_edition edition{journal_text_probe_edition()};
  std::array<journal_text_font, 2> fonts;
  std::array<journal_text_page, 2> pages;

  explicit with_third_font(bool two_byte)
      : fonts{edition.pages[1].fonts[0],
              journal_text_font{.resource = "F3",
                                .offset = edition.pages[1].fonts[0].offset,
                                .length = edition.pages[1].fonts[0].length,
                                .decoded = edition.pages[1].fonts[0].decoded,
                                .filter = edition.pages[1].fonts[0].filter,
                                .two_byte = two_byte}},
        pages{edition.pages[0], edition.pages[1]} {
    pages[1].fonts = fonts;
    edition.pages = pages;
  }
};

TEST(JournalText, ACompositeFontIsReadTwoBytesToACode) {
  // Secret of the Silver Blades' journal is set in one face under two
  // resources, a simple font and a composite one, line by line (#609). A
  // composite font's codes are two bytes each, and the facts say which
  // font is one.
  const with_third_font named(true);
  const std::array<journal_text_fragment, 1> box{
      {{.page = 2, .box = journal_text_probe_two_byte}}};
  std::string text;
  EXPECT_EQ(
      read_text_fragments(journal_text_probe_pdf(), named.edition, box, text),
      journal_trouble::none);
  EXPECT_EQ(text, journal_text_probe_two_byte_text);

  // Read a byte to a code, the same run is codes the map does not name.
  const with_third_font simple(false);
  EXPECT_EQ(
      read_text_fragments(journal_text_probe_pdf(), simple.edition, box, text),
      journal_trouble::text_unreadable);
}

TEST(JournalText, ACompositeFontsCodeTheMapDoesNotKeepIsRefused) {
  // A font's map keeps codes below 256, so a code of 256 or more is one
  // it does not name; and a run that is not pairs is not codes at all.
  const with_third_font named(true);
  for (const journal_text_box& where :
       {journal_text_probe_two_byte_high, journal_text_probe_two_byte_odd}) {
    const std::array<journal_text_fragment, 1> box{{{.page = 2, .box = where}}};
    std::string text;
    EXPECT_EQ(
        read_text_fragments(journal_text_probe_pdf(), named.edition, box, text),
        journal_trouble::text_unreadable);
  }
}

/// The probe's three lines in a column of their own, as one paragraph
/// and as two.
[[nodiscard]] std::string close_and_apart(std::string_view between) {
  std::string text(journal_text_probe_close_text);
  text += between;
  text += journal_text_probe_apart_text;
  return text;
}

TEST(JournalText, ALineSetApartOpensAParagraphWhereTheEditionSaysSo) {
  // An edition that sets its paragraphs apart rather than indenting them
  // (#609) says how far apart: more than that between two baselines of a
  // box is a paragraph break. The probe's three lines are ten points and
  // then sixteen apart, and none is indented.
  const journal_text_box whole{.left = journal_text_probe_close_lines.left,
                               .bottom = journal_text_probe_line_apart.bottom,
                               .right = journal_text_probe_close_lines.right,
                               .top = journal_text_probe_close_lines.top};
  const std::array<journal_text_fragment, 1> box{{{.page = 2, .box = whole}}};
  journal_edition edition = journal_text_probe_edition();
  std::string text;

  // No gap: paragraphs are indents and nothing else, so it is one.
  ASSERT_EQ(edition.paragraph_gap, 0U);
  EXPECT_EQ(read_text_fragments(journal_text_probe_pdf(), edition, box, text),
            journal_trouble::none);
  EXPECT_EQ(text, close_and_apart(" "));

  edition.paragraph_gap = 13;
  EXPECT_EQ(read_text_fragments(journal_text_probe_pdf(), edition, box, text),
            journal_trouble::none);
  EXPECT_EQ(text, close_and_apart("\n\n"));

  // Exactly the gap is not more than it.
  edition.paragraph_gap = 16;
  EXPECT_EQ(read_text_fragments(journal_text_probe_pdf(), edition, box, text),
            journal_trouble::none);
  EXPECT_EQ(text, close_and_apart(" "));

  // And a gap under the leading makes every line a paragraph.
  edition.paragraph_gap = 9;
  EXPECT_EQ(read_text_fragments(journal_text_probe_pdf(), edition, box, text),
            journal_trouble::none);
  EXPECT_EQ(std::ranges::count(text, '\n'), 4);
}

TEST(JournalText, APieceTheTableSaysOpensAParagraphDoes) {
  // The head of a box has no line before it, so where paragraphs are set
  // apart a boundary between two pieces is tabled (#609): a continuation
  // unless the row says the piece opens a paragraph.
  const journal_edition& edition = journal_text_probe_edition();
  std::array<journal_text_fragment, 2> pieces{
      {{.page = 2, .box = journal_text_probe_close_lines},
       {.page = 2, .box = journal_text_probe_line_apart}}};
  std::string text;
  EXPECT_EQ(
      read_text_fragments(journal_text_probe_pdf(), edition, pieces, text),
      journal_trouble::none);
  EXPECT_EQ(text, close_and_apart(" "));

  pieces[1].begins_paragraph = true;
  EXPECT_EQ(
      read_text_fragments(journal_text_probe_pdf(), edition, pieces, text),
      journal_trouble::none);
  EXPECT_EQ(text, close_and_apart("\n\n"));

  // On an item's first piece it says nothing: that line opens the item.
  pieces[0].begins_paragraph = true;
  pieces[1].begins_paragraph = false;
  EXPECT_EQ(
      read_text_fragments(journal_text_probe_pdf(), edition, pieces, text),
      journal_trouble::none);
  EXPECT_EQ(text, close_and_apart(" "));
}

TEST(JournalText, ACodeTheMapDoesNotNameIsRefusedInsideABox) {
  const std::array<journal_text_fragment, 1> box{
      {{.page = 1, .box = journal_text_probe_unmapped_code}}};
  const one_row row(box);
  std::string text;
  EXPECT_EQ(
      read_text_fragments(journal_text_probe_pdf(), row.edition, box, text),
      journal_trouble::text_unreadable);
}

TEST(JournalText, TextTheDigestDoesNotNameIsNotKept) {
  const journal_edition& probe = journal_text_probe_edition();
  // Tale one's pieces under entry one's digest: a real read, of the
  // wrong thing.
  const one_row row(probe.entries[1].text, probe.entries[0].text_sha256);
  std::string text = "left over";
  EXPECT_EQ(
      read_item_text(journal_text_probe_pdf(), row.edition, row.fact, text),
      journal_trouble::text_mismatch);
  EXPECT_TRUE(text.empty());
}

TEST(JournalText, APageTheEditionDoesNotHaveIsNoSuchEntry) {
  const std::array<journal_text_fragment, 1> box{
      {{.page = 9, .box = {.left = 0, .bottom = 0, .right = 400, .top = 300}}}};
  const one_row row(box);
  std::string text;
  EXPECT_EQ(
      read_text_fragments(journal_text_probe_pdf(), row.edition, box, text),
      journal_trouble::no_such_entry);
}

TEST(JournalText, AStreamThatIsNotWhereTheTableSaysIsRefused) {
  journal_edition edition = journal_text_probe_edition();
  std::array<journal_text_page, 2> pages{edition.pages[0], edition.pages[1]};
  edition.pages = pages;

  std::string text;
  pages[0].decoded += 1U;
  EXPECT_EQ(read_item_text(journal_text_probe_pdf(), edition,
                           edition.entries[0], text),
            journal_trouble::stream_size_wrong);
  pages[0] = journal_text_probe_edition().pages[0];
  pages[1].offset = journal_text_probe_pdf().size();
  EXPECT_EQ(read_item_text(journal_text_probe_pdf(), edition,
                           edition.entries[1], text),
            journal_trouble::stream_out_of_bounds);
}

TEST(JournalText, ACMapReadsInBothOfItsFormsAndFoldsLookAlikes) {
  const std::string_view cmap =
      "begincmap 3 beginbfchar <41> <0422> <42> <D83DDE00> <0043> <0063>\n"
      "endbfchar 2 beginbfrange <61> <62> <0078> <70> <71> [<0031> <0032>]\n"
      "endbfrange <0100> <0041> endcmap";
  journal_font_map map;
  ASSERT_EQ(read_to_unicode(bytes(cmap), map), journal_trouble::none);
  EXPECT_EQ(map.text['A'], "T");                 // a Cyrillic twin, folded
  EXPECT_EQ(map.text['B'], "\xF0\x9F\x98\x80");  // a surrogate pair
  EXPECT_EQ(map.text['C'], "c");                 // a two-byte source below 256
  EXPECT_EQ(map.text['a'], "x");
  EXPECT_EQ(map.text['b'], "y");
  EXPECT_EQ(map.text['p'], "1");
  EXPECT_EQ(map.text['q'], "2");
  EXPECT_FALSE(map.mapped['D']);

  journal_font_map broken;
  EXPECT_EQ(
      read_to_unicode(bytes("1 beginbfchar <41> <D83D> endbfchar"), broken),
      journal_trouble::text_unreadable);
  EXPECT_EQ(read_to_unicode(bytes("no map in here"), broken),
            journal_trouble::text_unreadable);
}

TEST(JournalText, TwoCursiveLookAlikesAreFoldedToo) {
  // Curse of the Azure Bonds' journal is set in an italic face whose map
  // reads a `u` and an `n` as the two Cyrillic letters drawn the same way
  // in a cursive hand (#555).
  const std::string_view cmap =
      "begincmap 2 beginbfchar <75> <0438> <6E> <043F> endbfchar endcmap";
  journal_font_map map;
  ASSERT_EQ(read_to_unicode(bytes(cmap), map), journal_trouble::none);
  EXPECT_EQ(map.text['u'], "u");
  EXPECT_EQ(map.text['n'], "n");
}

TEST(JournalText, TheGlyphAFontDoesNotHaveIsTheSpaceItDraws) {
  // Gateway to the Savage Frontier's map gives a space no page can see as
  // the white square a font shows for a character it lacks.
  const std::string_view cmap =
      "begincmap 1 beginbfchar <20> <25A1> endbfchar endcmap";
  journal_font_map map;
  ASSERT_EQ(read_to_unicode(bytes(cmap), map), journal_trouble::none);
  EXPECT_EQ(map.text[' '], " ");
}

TEST(JournalText, RunsArePlacedByTheirOrigin) {
  // The text matrix is scaled here, so `Td` moves by eleven times its
  // operand; `cm` moves the whole text object; `Ts` lifts a run.
  const std::string_view content =
      "q 1 0 0 1 100 0 cm BT /A 1 Tf 11 0 0 11 10 200 Tm (x) Tj"
      " 0 -1 Td <4142 4> Tj 2 Ts (\\(\\)\\101) Tj ET Q"
      " BT /B 9 Tf [(p) -300 (q)] TJ ET";
  std::vector<journal_text_run> runs;
  ASSERT_EQ(read_text_runs(bytes(content), runs), journal_trouble::none);
  ASSERT_EQ(runs.size(), 4U);
  EXPECT_DOUBLE_EQ(runs[0].x, 110.0);
  EXPECT_DOUBLE_EQ(runs[0].y, 200.0);
  EXPECT_EQ(runs[0].font, "A");
  EXPECT_DOUBLE_EQ(runs[1].y, 189.0);
  EXPECT_EQ(runs[1].codes, (std::vector<std::uint8_t>{0x41, 0x42, 0x40}));
  EXPECT_DOUBLE_EQ(runs[2].y, 189.0 + 22.0);
  EXPECT_EQ(runs[2].codes, (std::vector<std::uint8_t>{'(', ')', 'A'}));
  EXPECT_EQ(runs[3].font, "B");
  EXPECT_EQ(runs[3].codes, (std::vector<std::uint8_t>{'p', 'q'}));

  std::vector<journal_text_run> none;
  EXPECT_EQ(read_text_runs(bytes("BT (never closed Tj ET"), none),
            journal_trouble::text_unreadable);
  EXPECT_TRUE(none.empty());
}

/// An edition that is one page of a scanner's text layer: an unfiltered
/// content stream the size of the document, in one font whose codes are
/// ASCII. The words are this file's own.
struct layer_page {
  std::array<journal_text_font, 1> font{{{.resource = "L", .ascii = true}}};
  std::array<journal_text_page, 1> page{};
  std::array<journal_text_fragment, 1> box{
      {{.page = 1,
        .box = {.left = 50, .bottom = 0, .right = 250, .top = 800}}}};
  journal_edition edition{};
  std::string_view content;

  explicit layer_page(std::string_view of) : content(of) {
    const auto size = static_cast<std::uint32_t>(of.size());
    page[0] = {.page = 1,
               .offset = 0,
               .length = size,
               .decoded = size,
               .filter = journal_filter::none,
               .fonts = font};
    edition.pages = page;
    edition.paragraph_gap = 13;
    edition.scanned_layer = true;
  }

  [[nodiscard]] std::string read() const {
    std::string text;
    EXPECT_EQ(read_text_fragments(bytes(content), edition, box, text),
              journal_trouble::none);
    return text;
  }
};

TEST(JournalTextLayer, ALineIsItsRunsHoweverTheBaselineWanders) {
  // Runs up to seven points under a line's highest are on it, left to
  // right; the next line is ten under.
  const layer_page page(
      "BT /L 9 Tf 1 0 0 1 50 700 Tm (amber) Tj"
      " 1 0 0 1 120 696.5 Tm (leaves) Tj 1 0 0 1 90 703 Tm (folio) Tj"
      " 1 0 0 1 51 690 Tm (turn) Tj ET");
  EXPECT_EQ(page.read(), "amber folio leaves turn");
  // The same page read as a typeset one: a baseline is a line there.
  layer_page typeset = page;
  typeset.edition.pages = typeset.page;
  typeset.page[0].fonts = typeset.font;
  typeset.edition.scanned_layer = false;
  EXPECT_NE(typeset.read(), page.read());
}

TEST(JournalTextLayer, ARunBoundaryBetweenWordsIsASpace) {
  // Between two letters or digits, and after a comma or a double quote;
  // nowhere else, because there the layer wrote the space or meant none.
  const layer_page page(
      "BT /L 9 Tf 1 0 0 1 50 700 Tm (one,) Tj 1 0 0 1 70 700 Tm (2) Tj"
      " 1 0 0 1 80 700 Tm (th) Tj 1 0 0 1 90 700 Tm (') Tj"
      " 1 0 0 1 95 700 Tm (s ) Tj 1 0 0 1 99 700 Tm (end) Tj"
      " 1 0 0 1 120 700 Tm (.) Tj ET");
  EXPECT_EQ(page.read(), "one, 2 th's end.");
}

TEST(JournalTextLayer, ALayerThatWritesItsSpacesHasNoneAdded) {
  // It starts runs inside a word, so a boundary says nothing there.
  layer_page page(
      "BT /L 9 Tf 1 0 0 1 50 700 Tm (am) Tj 1 0 0 1 60 700 Tm (ber ) Tj"
      " 1 0 0 1 80 700 Tm (1) Tj 1 0 0 1 85 700 Tm (2 leaves) Tj ET");
  EXPECT_EQ(page.read(), "am ber 1 2 leaves");
  layer_page written = page;
  written.edition.pages = written.page;
  written.page[0].fonts = written.font;
  written.edition.layer_spaces = true;
  EXPECT_EQ(written.read(), "amber 12 leaves");
}

TEST(JournalTextLayer, ASoftHyphenIsTheHyphenALineEndsIn) {
  const layer_page page(
      "BT /L 9 Tf 1 0 0 1 50 700 Tm (parch\255) Tj"
      " 1 0 0 1 50 690 Tm (ment) Tj ET");
  EXPECT_EQ(page.read(), "parchment");
}

TEST(JournalTextLayer, AWordBrokenAtALinesEndIsJoined) {
  // A letter, the hyphen, and a small letter under it: broken there. A
  // hyphen before a capital, or alone after a space, was printed.
  const layer_page page(
      "BT /L 9 Tf 1 0 0 1 50 700 Tm (parch-) Tj 1 0 0 1 50 690 Tm (ment of"
      " the half-) Tj 1 0 0 1 50 680 Tm (Amber folk -) Tj"
      " 1 0 0 1 50 670 Tm (all) Tj ET");
  EXPECT_EQ(page.read(), "parchment of the half-Amber folk -all");
}

TEST(JournalTextLayer, AMarkTheScannerHadNoLetterForReadsAsNothing) {
  const layer_page page(
      "BT /L 9 Tf 1 0 0 1 50 700 Tm (a\200b\tc) Tj"
      " 1 0 0 1 50 660 Tm (\t) Tj 1 0 0 1 50 655 Tm (d) Tj ET");
  // And a run that is nothing is no part of a line, though it may be where
  // the line is.
  EXPECT_EQ(page.read(), "abc\n\nd");
}

TEST(JournalTextLayer, AFixIsAppliedWhereItsReadingStands) {
  using fixes = std::vector<journal_text_fix>;
  std::string text = "arnber  leaf\n\nturns";
  EXPECT_EQ(apply_text_fixes(fixes{{.at = 1, .read = "rn", .printed = "m"},
                                   {.at = 7, .read = " "},
                                   {.at = 12, .read = "\n\n", .printed = " "},
                                   {.at = 19, .printed = "."}},
                             text),
            journal_trouble::none);
  EXPECT_EQ(text, "amber leaf turns.");

  for (const fixes& wrong : {fixes{{.at = 0, .read = "x", .printed = "y"}},
                             fixes{{.at = 40, .printed = "y"}},
                             fixes{{.at = 2, .read = "be", .printed = "y"},
                                   {.at = 3, .read = "e", .printed = "z"}}}) {
    text = "amber";
    EXPECT_EQ(apply_text_fixes(wrong, text), journal_trouble::text_mismatch);
    EXPECT_TRUE(text.empty());
  }
}

TEST(JournalTextLayer, AnItemsDigestIsOfItsCorrectedText) {
  const layer_page page("BT /L 9 Tf 1 0 0 1 50 700 Tm (arnber) Tj ET");
  const std::vector<journal_text_fix> fixes{
      {.at = 1, .read = "rn", .printed = "m"}};
  std::array<char, sha256_digest::text_length + 1U> digest{};
  ASSERT_EQ(format_hex(sha256(bytes("amber")), digest),
            sha256_digest::text_length);
  journal_entry_fact fact{
      .number = 1, .text = page.box, .text_sha256 = digest.data()};
  std::string text;
  EXPECT_EQ(read_item_text(bytes(page.content), page.edition, fact, text),
            journal_trouble::text_mismatch);
  EXPECT_TRUE(text.empty());
  fact.fixes = fixes;
  EXPECT_EQ(read_item_text(bytes(page.content), page.edition, fact, text),
            journal_trouble::none);
  EXPECT_EQ(text, "amber");
}

}  // namespace
}  // namespace amberfolio::host
