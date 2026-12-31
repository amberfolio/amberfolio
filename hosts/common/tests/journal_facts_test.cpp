// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal edition fact table (journal_facts.h, M5-E3 #174): what it
// knows, what it says about a document it does not, and the shape every
// row has to have.
//
// `tests/core/machine/document_test.cpp` is this suite one level out, and
// the two are checked alike on purpose — a fingerprint has to mean the
// same thing in all three of this project's tables.
//
// **No journal is here.** Every fingerprint below is this file's own
// invention or the probe's, which is a fact about a document this project
// generates. Nothing from a real edition is in this tree
// (CONTRIBUTING.md), and a test that needed one would be a test nobody
// without the document could run.

#include "amberfolio/host/journal_facts.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "amberfolio/host/journal_picture.h"
#include "amberfolio/host/journal_probe.h"
#include "amberfolio/machine/document.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

TEST(JournalTable, HasTheEighteenEditionsSomebodySatDownWith) {
  // It was empty until M5-E3b (#214), and the header said why at length:
  // these are facts about a document somebody has to sit down with. The
  // archive edition is first and the tests about scans below read it as
  // `front()`; the Steam edition, typeset as text, is second (#398);
  // Curse of the Azure Bonds' Steam edition, typeset as text, is third
  // (#555); its GOG edition, scans again, is fourth (#585); Secret of the
  // Silver Blades' Steam edition, typeset as text, is fifth (#609);
  // its GOG edition, scans, is sixth (#633); Pools of Darkness' Steam
  // edition, typeset as text, is seventh; and its GOG edition, scans, is
  // eighth (#692). The three Krynn games' follow, Steam's and then GOG's
  // of each, all six scans whose words are a scanner's text layer. The two
  // Savage Frontier games' are last, Steam's and then GOG's of each
  // (`journal_facts_savage_test.cpp`).
  ASSERT_EQ(known_journals().size(), 18U)
      << "an edition came or went; the rules below are what a row has to"
         " satisfy, and #214, #398, #555, #585, #609, #633 and #692 are where"
         " these came from";
  EXPECT_FALSE(known_journals().front().reads_own_text());
  EXPECT_TRUE(known_journals()[1].reads_own_text());
  EXPECT_TRUE(known_journals()[2].reads_own_text());
  EXPECT_FALSE(known_journals()[3].reads_own_text());
  EXPECT_TRUE(known_journals()[4].reads_own_text());
  EXPECT_FALSE(known_journals()[5].reads_own_text());
  EXPECT_TRUE(known_journals()[6].reads_own_text());
  EXPECT_FALSE(known_journals()[7].reads_own_text());
  for (std::size_t which = 0; which < 14U; ++which) {
    EXPECT_EQ(known_journals()[which].scanned_layer, which >= 8U) << which;
    EXPECT_TRUE(which < 8U || known_journals()[which].reads_own_text());
  }
  EXPECT_EQ(known_journals().front().entries.size(), 99U)
      << "the archive release's journal has fifty-eight entries,"
         " twenty-three tales and eighteen proclamations";

  std::map<journal_kind, std::size_t> counted;
  for (const journal_entry_fact& fact : known_journals().front().entries) {
    ++counted[fact.kind];
  }
  EXPECT_EQ(counted[journal_kind::entry], 58U);
  EXPECT_EQ(counted[journal_kind::tale], 23U);
  EXPECT_EQ(counted[journal_kind::proclamation], 18U);
}

TEST(JournalTable, TheEntriesAndTheTalesAreNumberedWithoutAGap) {
  // Sequential and complete: the numbering of these two sections is a
  // chain that was read off the printed headings, and a gap or a repeat
  // in it is the one way that reading could have gone wrong quietly.
  //
  // The proclamations are **not** here, and that is the point of keeping
  // them apart: they are printed in Roman numerals, they start at 59 and
  // they skip. A run of them proves nothing, so they get the check they
  // can pass instead — the one below.
  for (const auto& [kind, last] : {std::pair{journal_kind::entry, 58U},
                                   std::pair{journal_kind::tale, 23U}}) {
    std::uint16_t expected = 1;
    for (const journal_entry_fact& fact : known_journals().front().entries) {
      if (fact.kind != kind) {
        continue;
      }
      EXPECT_EQ(fact.number, expected)
          << journal_kind_name(kind) << " rows are not in order";
      ++expected;
    }
    EXPECT_EQ(expected, last + 1U)
        << journal_kind_name(kind) << " does not run to the end";
  }
}

TEST(JournalTable, TheProclamationsAscendWithoutRepeating) {
  // What can be checked about a section whose numbering has gaps in it,
  // and it is not nothing: the order was what caught a misread numeral
  // while the table was being gathered (`journal_facts.cpp`).
  std::uint16_t previous = 0;
  std::size_t seen = 0;
  for (const journal_entry_fact& fact : known_journals().front().entries) {
    if (fact.kind != journal_kind::proclamation) {
      continue;
    }
    EXPECT_GT(fact.number, previous) << "the proclamations are out of order";
    previous = fact.number;
    ++seen;
  }
  EXPECT_EQ(seen, 18U);
  EXPECT_EQ(previous, 214U) << "the last proclamation is CCXIV";
}

TEST(JournalTable, TheArchiveEditionsPagesAreAllCarriedNotDecoded) {
  // Every page of it is `/DCTDecode` (#212), which is the whole reason
  // that passthrough exists. A row that said otherwise would be a row
  // whose stream this build would try to inflate.
  for (const journal_entry_fact& fact : known_journals().front().entries) {
    for (const journal_fragment& piece : fact.fragments) {
      EXPECT_EQ(piece.image.filter, journal_filter::dct);
      EXPECT_FALSE(journal_filter_decoded(piece.image.filter));
      EXPECT_EQ(piece.image.components, 3U) << "the scans are RGB";
    }
  }
}

TEST(JournalTable, TheArchiveEditionsPiecesAreInReadingOrder) {
  // What an engine reads out of the pieces is joined in table order
  // (`journal_facts.h`), so the pieces of one entry have to be in the
  // order a person reads them: down a column, then the next column, then
  // the next scan. Anything else is an entry whose sentences are shuffled.
  for (const journal_entry_fact& fact : known_journals().front().entries) {
    for (std::size_t i = 1; i < fact.fragments.size(); ++i) {
      const journal_fragment& before = fact.fragments[i - 1];
      const journal_fragment& after = fact.fragments[i];
      const bool later_scan = after.page > before.page;
      const bool later_column =
          after.page == before.page && after.region.left > before.region.left;
      // Two pieces of one entry can share a column, since a drawing set
      // in it is cut out and the prose resumes underneath (#357).
      const bool further_down = after.page == before.page &&
                                after.region.left == before.region.left &&
                                after.region.top > before.region.top;
      EXPECT_TRUE(later_scan || later_column || further_down)
          << "entry " << fact.number << " has a piece that does not follow"
          << " the one before it";
    }
  }
}

/// Which of a two-page scan's four column bands a rectangle begins in,
/// off the column geometry this edition is set on. Two bands to a
/// printed page, so `band ^ 1` is the other column of the same page.
[[nodiscard]] std::size_t column_band(std::uint32_t left) {
  if (left < 170U) {
    return 0U;
  }
  if (left < 500U) {
    return 1U;
  }
  if (left < 830U) {
    return 2U;
  }
  return 3U;
}

TEST(JournalTable, NoPieceIsMeasuredLevelWithWhatASectionOpensWith) {
  // The one rectangle in this table that was wrong (#344). A section
  // opens with a display heading and a paragraph set the width of the
  // printed page, above its two columns and over a printed rule, and none
  // of that is a numbered item. The walk that measured the table runs an
  // item from its heading to the next one down the columns, which on that
  // one page steps straight over the matter above the grid and hands it
  // to the item before it -- and a reader shows it as that item's tail.
  //
  // The shape it can be caught in without the document: a printed page
  // whose two columns do not begin together. Either the page carries
  // matter above the grid, and then *neither* column begins at the head
  // of the scan, or it carries none, and then both do -- within a
  // heading's own leading of each other, which is twenty rows here.
  constexpr std::uint32_t at_the_head = 40;
  constexpr std::uint32_t together = 40;

  std::map<std::pair<std::uint16_t, std::size_t>, std::uint32_t> begins;
  for (const journal_entry_fact& fact : known_journals().front().entries) {
    // The text pieces only: a picture is measured to its ink and sits
    // wherever the drawing does, so it says nothing about where a column
    // starts.
    for (const journal_fragment& piece : fact.fragments) {
      const std::pair key{piece.page, column_band(piece.region.left)};
      const auto at = begins.find(key);
      if (at == begins.end()) {
        begins.emplace(key, piece.region.top);
      } else {
        at->second = std::min(at->second, piece.region.top);
      }
    }
  }

  for (const auto& [where, top] : begins) {
    const auto& [page, band] = where;
    const auto beside = begins.find({page, band ^ 1U});
    if (beside == begins.end()) {
      continue;  // a printed page only one of whose columns is in the table
    }
    const std::uint32_t head = std::min(top, beside->second);
    if (head > at_the_head) {
      continue;  // matter above the grid, and both columns begin under it
    }
    EXPECT_LE(top - head, together)
        << "scan " << page << " column band " << band << " begins at row "
        << top << " while the column beside it begins at row " << head
        << ", so one of them is measured level with what is printed above"
           " the columns";
  }
}

TEST(JournalTable, TheArchiveEditionIsMostlyButNotAlwaysOnePiece) {
  // The finding that shaped the schema, as a number: an entry is usually
  // one rectangle and often is not, so a table of one region per entry
  // could not have described this document (#214).
  std::size_t one = 0;
  std::size_t many = 0;
  std::size_t pieces = 0;
  for (const journal_entry_fact& fact : known_journals().front().entries) {
    if (fact.kind != journal_kind::entry) {
      continue;
    }
    (fact.fragments.size() == 1U ? one : many) += 1U;
    pieces += fact.fragments.size();
  }
  EXPECT_GT(one, 0U);
  EXPECT_GT(many, 0U) << "if every entry fits one rectangle, the fragment"
                         " list has stopped earning its keep";
  // The counts the prose quotes -- `journal_facts.cpp`'s own header,
  // `journal_ocr.h`, `journal.mjs` and `docs/journal.md` all say them.
  // Pinned because they drifted once already: #344 took a piece off
  // entry one and four sentences went on claiming seventeen entries in
  // seventy-six pieces.
  EXPECT_EQ(one + many, 58U);
  EXPECT_EQ(many, 16U);
  EXPECT_EQ(pieces, 75U);
}

/// The rules a scanner's layer's corrections have to satisfy: in order and
/// apart, each a change, and each a letter or a mark. The length is what
/// keeps a word of the document out of the table.
void CheckFixes(const journal_edition& edition,
                const journal_entry_fact& fact) {
  EXPECT_TRUE(edition.scanned_layer || fact.fixes.empty())
      << edition.name << ' ' << fact.number << " corrects typeset text";
  std::size_t done = 0;
  for (const journal_text_fix& fix : fact.fixes) {
    EXPECT_GE(fix.at, done) << edition.name << ' ' << fact.number;
    EXPECT_NE(fix.read, fix.printed) << edition.name << ' ' << fact.number;
    EXPECT_LE(fix.read.size(), journal_text_fix_max) << fact.number;
    EXPECT_LE(fix.printed.size(), journal_text_fix_max) << fact.number;
    done = fix.at + fix.read.size();
  }
}

/// The rules a text edition's own facts have to satisfy (#398): pages
/// whose streams this build can decode and whose fonts are named, and
/// rows that point at those pages with boxes that are boxes and a digest
/// that is one.
void CheckTextRows(const journal_edition& edition) {
  std::set<std::uint16_t> pages;
  for (const journal_text_page& page : edition.pages) {
    EXPECT_TRUE(pages.insert(page.page).second)
        << edition.name << " has two rows for page " << page.page;
    EXPECT_NE(page.length, 0U);
    EXPECT_NE(page.decoded, 0U);
    EXPECT_TRUE(journal_filter_decoded(page.filter))
        << edition.name << " page " << page.page << " is under a filter"
        << " this build does not decode, and a content stream is read";
    EXPECT_FALSE(page.fonts.empty())
        << edition.name << " page " << page.page << " names no font";
    std::set<std::string_view> resources;
    for (const journal_text_font& font : page.fonts) {
      EXPECT_FALSE(font.resource.empty());
      EXPECT_TRUE(resources.insert(font.resource).second)
          << edition.name << " page " << page.page << " names " << font.resource
          << " twice, and only the first would be read";
      // An ASCII font has no map to follow, and only a scanner's layer
      // is set in one.
      EXPECT_EQ(font.ascii, edition.scanned_layer);
      EXPECT_EQ(font.length == 0U, font.ascii);
      EXPECT_EQ(font.decoded == 0U, font.ascii);
      EXPECT_TRUE(journal_filter_decoded(font.filter));
    }
  }
  for (const journal_entry_fact& fact : edition.entries) {
    // One route or the other, never both: an item read out of the
    // document and off a picture as well would be two answers to one
    // question.
    EXPECT_TRUE(fact.fragments.empty())
        << edition.name << ' ' << journal_kind_name(fact.kind) << ' '
        << fact.number << " is text and a scan at once";
    EXPECT_FALSE(fact.text.empty())
        << journal_kind_name(fact.kind) << ' ' << fact.number << " is nowhere";
    sha256_digest digest;
    EXPECT_TRUE(machine::parse_digest(fact.text_sha256, digest))
        << journal_kind_name(fact.kind) << ' ' << fact.number
        << " has no digest, so nothing would check its text";
    for (const char c : fact.text_sha256) {
      EXPECT_TRUE((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
    }
    // A boundary is what carries a paragraph break (#609), as it is for a
    // scan (#361): the first piece has nothing before it to break from.
    if (!fact.text.empty()) {
      EXPECT_FALSE(fact.text.front().begins_paragraph)
          << journal_kind_name(fact.kind) << ' ' << fact.number
          << " opens on a paragraph break";
    }
    CheckFixes(edition, fact);
    for (const journal_text_fragment& piece : fact.text) {
      EXPECT_TRUE(pages.contains(piece.page))
          << journal_kind_name(fact.kind) << ' ' << fact.number
          << " is on page " << piece.page << ", which the edition names no"
          << " stream for";
      EXPECT_LT(piece.box.left, piece.box.right);
      EXPECT_LT(piece.box.bottom, piece.box.top);
    }
  }
}

/// Every rule a row has to satisfy, applied to whatever table is handed
/// in — the shipped one and the probe's.
void CheckRows(std::span<const journal_edition> table) {
  for (const journal_edition& edition : table) {
    sha256_digest parsed;
    EXPECT_TRUE(machine::parse_digest(edition.fingerprint, parsed))
        << edition.name << " has a fingerprint that is not 64 hex characters";
    EXPECT_FALSE(edition.name.empty());
    EXPECT_EQ(find_journal(table, parsed), &edition);

    for (const char c : edition.fingerprint) {
      const bool digit = c >= '0' && c <= '9';
      const bool lower = c >= 'a' && c <= 'f';
      EXPECT_TRUE(digit || lower) << edition.name << " has '" << c << "' in it";
    }

    EXPECT_FALSE(edition.entries.empty())
        << edition.name << " knows the insides of nothing";
    EXPECT_LE(edition.entries.size(), journal_max_entries);

    // The *pair*, since #218: two rows may share a number as long as they
    // are in different sections, and two rows that share both are the
    // ambiguity the kind was added to remove.
    std::set<std::pair<journal_kind, std::uint16_t>> numbers;
    for (const journal_entry_fact& fact : edition.entries) {
      EXPECT_TRUE(numbers.insert({fact.kind, fact.number}).second)
          << edition.name << " has two rows for "
          << journal_kind_name(fact.kind) << ' ' << fact.number;
      if (edition.reads_own_text()) {
        continue;  // CheckTextRows' business, below
      }
      EXPECT_TRUE(fact.text.empty() && fact.text_sha256.empty())
          << "entry " << fact.number << " of a scanned edition has text rows";
      EXPECT_FALSE(fact.fragments.empty())
          << "entry " << fact.number << " is nowhere";
      // A boundary is what carries a paragraph break (#361), so the
      // first piece cannot be one: there is nothing before it to break
      // from, and a row that said so would be a row somebody edited by
      // hand and shifted.
      if (!fact.fragments.empty()) {
        EXPECT_FALSE(fact.fragments.front().begins_paragraph)
            << "entry " << fact.number << " opens on a paragraph break";
      }
      for (const journal_fragment& piece : fact.fragments) {
        EXPECT_NE(piece.length, 0U)
            << "entry " << fact.number << " has a piece of no bytes";
        EXPECT_NE(piece.image.width, 0U);
        EXPECT_NE(piece.image.height, 0U);
        EXPECT_NE(piece.region.width, 0U);
        EXPECT_NE(piece.region.height, 0U);
        // A region has to be inside its image, and this is the one rule a
        // hand-edited row gets wrong quietly: the extractor would refuse
        // it, but it would refuse it on a player's machine rather than
        // here.
        EXPECT_LE(piece.region.left + piece.region.width, piece.image.width)
            << "entry " << fact.number << " has a piece off the right of it";
        EXPECT_LE(piece.region.top + piece.region.height, piece.image.height)
            << "entry " << fact.number << " has a piece off the bottom of it";
        EXPECT_TRUE(journal_filter_supported(piece.image.filter))
            << "entry " << fact.number << " is under a filter this build"
            << " cannot carry (" << journal_filter_name(piece.image.filter)
            << "), so shipping the row would ship a promise it cannot keep";
        // Every piece of one entry is read by one engine call, so an
        // entry whose pieces disagreed about how they are encoded is one
        // no engine could be handed (`journal_extract.h`).
        EXPECT_EQ(journal_filter_decoded(piece.image.filter),
                  journal_filter_decoded(fact.fragments.front().image.filter))
            << "entry " << fact.number << " mixes decoded and carried pieces";
      }
      // The pictures (#328). Every rule a text fragment has, and one
      // more: an entry may not have more of them than the reader can
      // page through.
      EXPECT_LE(fact.art.size(), machine::journal_art_per_entry)
          << "entry " << fact.number << " has more pictures than one entry"
          << " may have";
      for (const journal_fragment& picture : fact.art) {
        EXPECT_NE(picture.length, 0U)
            << "entry " << fact.number << " has a picture of no bytes";
        EXPECT_NE(picture.region.width, 0U);
        EXPECT_NE(picture.region.height, 0U);
        EXPECT_LE(picture.region.left + picture.region.width,
                  picture.image.width)
            << "entry " << fact.number << " has a picture off the right";
        EXPECT_LE(picture.region.top + picture.region.height,
                  picture.image.height)
            << "entry " << fact.number << " has a picture off the bottom";
        EXPECT_TRUE(journal_filter_supported(picture.image.filter))
            << "entry " << fact.number << " has a picture under a filter"
            << " this build cannot carry";
        // A picture is not prose, so the one field that is about prose
        // means nothing on it (#361).
        EXPECT_FALSE(picture.begins_paragraph)
            << "entry " << fact.number << " has a picture that claims to"
            << " open a paragraph";
        // And it has to reduce to something the reader has room for,
        // which is the one rule that is about the *screen* rather than
        // about the document. A rectangle a thousand samples tall is
        // still a rectangle; a picture that fitted nowhere would be a
        // row nobody could draw.
        const journal_picture_shape shape =
            fit_picture(picture.region.width, picture.region.height);
        EXPECT_GT(shape.width, 0U);
        EXPECT_GT(shape.height, 0U);
        EXPECT_LE(shape.width, machine::journal_art_width);
        EXPECT_LE(shape.height, machine::journal_art_height);
      }
    }
  }
}

/// A picture row's rules, which are the same whichever route an
/// edition's words take (#328, #398).
void CheckPictures(const journal_entry_fact& fact) {
  EXPECT_LE(fact.art.size(), machine::journal_art_per_entry);
  for (const journal_fragment& picture : fact.art) {
    EXPECT_NE(picture.length, 0U);
    EXPECT_NE(picture.region.width, 0U);
    EXPECT_NE(picture.region.height, 0U);
    EXPECT_LE(picture.region.left + picture.region.width, picture.image.width);
    EXPECT_LE(picture.region.top + picture.region.height, picture.image.height);
    EXPECT_TRUE(journal_filter_supported(picture.image.filter));
    EXPECT_FALSE(picture.begins_paragraph);
    const journal_picture_shape shape =
        fit_picture(picture.region.width, picture.region.height);
    EXPECT_GT(shape.width, 0U);
    EXPECT_GT(shape.height, 0U);
  }
}

void CheckTextEditions(std::span<const journal_edition> table) {
  for (const journal_edition& edition : table) {
    if (!edition.reads_own_text()) {
      continue;
    }
    CheckTextRows(edition);
    for (const journal_entry_fact& fact : edition.entries) {
      CheckPictures(fact);
    }
  }
}

TEST(JournalTable, TheSteamEditionHasTheArchiveEditionsItems) {
  // The same ninety-nine items by the same numbers (#398): the game cites
  // an item by section and number, and an edition whose numbering
  // differed from the one the game was written against would open the
  // wrong page for every citation.
  const journal_edition& archive = known_journals()[0];
  const journal_edition& steam = known_journals()[1];
  std::set<std::pair<journal_kind, std::uint16_t>> archive_items;
  std::set<std::pair<journal_kind, std::uint16_t>> steam_items;
  std::set<std::pair<journal_kind, std::uint16_t>> archive_art;
  std::set<std::pair<journal_kind, std::uint16_t>> steam_art;
  std::size_t archive_pictures = 0;
  std::size_t steam_pictures = 0;
  for (const journal_entry_fact& fact : archive.entries) {
    archive_items.insert({fact.kind, fact.number});
    if (!fact.art.empty()) {
      archive_art.insert({fact.kind, fact.number});
    }
    archive_pictures += fact.art.size();
  }
  for (const journal_entry_fact& fact : steam.entries) {
    steam_items.insert({fact.kind, fact.number});
    if (!fact.art.empty()) {
      steam_art.insert({fact.kind, fact.number});
    }
    steam_pictures += fact.art.size();
  }
  EXPECT_EQ(steam.entries.size(), 99U);
  EXPECT_EQ(steam_items, archive_items);
  // And the drawings are on the same entries, the atlas three maps in
  // both.
  EXPECT_EQ(steam_art, archive_art);
  EXPECT_EQ(steam_pictures, archive_pictures);
}

TEST(JournalTable, TheSteamEditionsPiecesAreInReadingOrder) {
  // Down a column, then the next column, then the next sheet: a box's
  // top is the one coordinate that runs *up* the page.
  for (const journal_entry_fact& fact : known_journals()[1].entries) {
    for (std::size_t i = 1; i < fact.text.size(); ++i) {
      const journal_text_fragment& before = fact.text[i - 1];
      const journal_text_fragment& after = fact.text[i];
      const bool later_sheet = after.page > before.page;
      const bool later_column =
          after.page == before.page && after.box.left > before.box.left;
      EXPECT_TRUE(later_sheet || later_column)
          << journal_kind_name(fact.kind) << ' ' << fact.number
          << " has a piece that does not follow the one before it";
    }
  }
}

TEST(JournalTable, CursesEditionHasItsEntriesAndItsTalesWithoutAGap) {
  // Curse's journal has two numbered sections, fifty-nine entries and
  // sixty-two tavern tales, each a chain read off the printed headings
  // (#555): a gap or a repeat is the one way that reading could have gone
  // wrong quietly.
  const journal_edition& curse = known_journals()[2];
  EXPECT_EQ(curse.entries.size(), 121U);
  for (const auto& [kind, last] : {std::pair{journal_kind::entry, 59U},
                                   std::pair{journal_kind::tale, 62U}}) {
    std::uint16_t expected = 1;
    for (const journal_entry_fact& fact : curse.entries) {
      if (fact.kind != kind) {
        continue;
      }
      EXPECT_EQ(fact.number, expected)
          << journal_kind_name(kind) << " rows are not in order";
      ++expected;
    }
    EXPECT_EQ(expected, last + 1U)
        << journal_kind_name(kind) << " does not run to the end";
  }
  std::size_t entries_with_art = 0;
  std::size_t pictures = 0;
  for (const journal_entry_fact& fact : curse.entries) {
    EXPECT_FALSE(fact.text.empty());
    EXPECT_TRUE(fact.fragments.empty()) << "a text edition has no scans";
    if (!fact.art.empty()) {
      EXPECT_EQ(fact.kind, journal_kind::entry) << "no tale has a picture";
      ++entries_with_art;
    }
    pictures += fact.art.size();
  }
  EXPECT_EQ(entries_with_art, 9U);
  EXPECT_EQ(pictures, 9U);
}

TEST(JournalTable, CursesEditionsPiecesAreInReadingOrder) {
  // Down a column, then the next column, then the next sheet - and, in
  // this edition, further down the same column, where three tales are set
  // narrower beside a drawing and a tale is cut where its margin moves.
  // Four columns to a sheet, whose margins are under 205, 400, 595 and
  // 790 points.
  const auto band = [](std::int32_t left) {
    return left < 205 ? 0 : left < 400 ? 1 : left < 595 ? 2 : 3;
  };
  for (const journal_entry_fact& fact : known_journals()[2].entries) {
    for (std::size_t i = 1; i < fact.text.size(); ++i) {
      const journal_text_fragment& before = fact.text[i - 1];
      const journal_text_fragment& after = fact.text[i];
      const bool later_sheet = after.page > before.page;
      const bool later_column = after.page == before.page &&
                                band(after.box.left) > band(before.box.left);
      const bool further_down = after.page == before.page &&
                                band(after.box.left) == band(before.box.left) &&
                                after.box.top <= before.box.bottom + 1;
      EXPECT_TRUE(later_sheet || later_column || further_down)
          << journal_kind_name(fact.kind) << ' ' << fact.number
          << " has a piece that does not follow the one before it";
    }
  }
}

TEST(JournalTable, TheEditionsBeforeSecretsAreReadByIndentsAlone) {
  // The three facts #609 added are Secret of the Silver Blades' edition's
  // and nobody else's: Pool of Radiance's and Curse of the Azure Bonds'
  // text editions indent their paragraphs, so they state no gap, table
  // no break and name no composite font. Each item's digest was measured
  // that way, and a row that gained one of these would read as something
  // its digest does not name.
  for (const std::size_t which : {std::size_t{1}, std::size_t{2}}) {
    const journal_edition& edition = known_journals()[which];
    EXPECT_EQ(edition.paragraph_gap, 0U) << edition.name;
    for (const journal_text_page& page : edition.pages) {
      for (const journal_text_font& font : page.fonts) {
        EXPECT_FALSE(font.two_byte) << edition.name << ' ' << font.resource;
      }
    }
    for (const journal_entry_fact& fact : edition.entries) {
      for (const journal_text_fragment& piece : fact.text) {
        EXPECT_FALSE(piece.begins_paragraph)
            << edition.name << ' ' << journal_kind_name(fact.kind) << ' '
            << fact.number;
      }
    }
  }
}

TEST(JournalTable, SecretsEditionHasItsSeventyTwoEntriesWithoutAGap) {
  // Secret of the Silver Blades' journal has one numbered section,
  // seventy-two entries, a chain read off the printed headings (#609): a
  // gap or a repeat is the one way that reading could have gone wrong
  // quietly.
  const journal_edition& secret = known_journals()[4];
  EXPECT_EQ(secret.program, machine::secret_of_the_silver_blades.fingerprint);
  ASSERT_EQ(secret.entries.size(), 72U);
  std::uint16_t expected = 1;
  std::size_t pieces = 0;
  std::size_t in_pieces = 0;
  std::size_t breaks = 0;
  std::size_t entries_with_art = 0;
  std::size_t pictures = 0;
  for (const journal_entry_fact& fact : secret.entries) {
    EXPECT_EQ(fact.kind, journal_kind::entry) << "it has no other section";
    EXPECT_EQ(fact.number, expected) << "the entries are not in order";
    ++expected;
    EXPECT_FALSE(fact.text.empty());
    EXPECT_TRUE(fact.fragments.empty()) << "a text edition has no scans";
    pieces += fact.text.size();
    in_pieces += fact.text.size() > 1U ? 1U : 0U;
    for (const journal_text_fragment& piece : fact.text) {
      breaks += piece.begins_paragraph ? 1U : 0U;
    }
    entries_with_art += fact.art.empty() ? 0U : 1U;
    pictures += fact.art.size();
  }
  // The counts the prose quotes: `journal_facts.cpp`'s own header and
  // `docs/journal.md` both say them.
  EXPECT_EQ(pieces, 86U);
  EXPECT_EQ(in_pieces, 13U);
  EXPECT_EQ(breaks, 4U) << "four of its fourteen boundaries open a paragraph";
  EXPECT_EQ(entries_with_art, 19U);
  EXPECT_EQ(pictures, 19U);
}

TEST(JournalTable, SecretsEditionSetsItsParagraphsApartInOneFaceUnderTwoFonts) {
  // What its row asks of the route that no other row does (#609): a gap
  // that opens a paragraph, and on every page a composite font beside the
  // simple one, with the heading's dingbat an ornament as in Curse's.
  const journal_edition& secret = known_journals()[4];
  EXPECT_EQ(secret.paragraph_gap, 13U);
  EXPECT_EQ(secret.pages.size(), 9U);
  for (const journal_text_page& page : secret.pages) {
    std::size_t composite = 0;
    std::size_t ornaments = 0;
    std::size_t plain = 0;
    for (const journal_text_font& font : page.fonts) {
      EXPECT_FALSE(font.two_byte && font.ornament) << font.resource;
      composite += font.two_byte ? 1U : 0U;
      ornaments += font.ornament ? 1U : 0U;
      plain += !font.two_byte && !font.ornament ? 1U : 0U;
    }
    EXPECT_EQ(composite, 1U) << "page " << page.page;
    EXPECT_EQ(ornaments, 1U) << "page " << page.page;
    EXPECT_EQ(plain, 2U) << "page " << page.page << ": the body's face and"
                         << " the headings'";
  }
}

TEST(JournalTable, SecretsEditionsPiecesAreInReadingOrder) {
  // Down a column, then the next column, then the next sheet. Four
  // columns to a sheet, whose margins are under 205, 400, 595 and 790
  // points; a frame set at a margin of its own is still in one of them.
  const auto band = [](std::int32_t left) {
    return left < 205 ? 0 : left < 400 ? 1 : left < 595 ? 2 : 3;
  };
  for (const journal_entry_fact& fact : known_journals()[4].entries) {
    for (std::size_t i = 1; i < fact.text.size(); ++i) {
      const journal_text_fragment& before = fact.text[i - 1];
      const journal_text_fragment& after = fact.text[i];
      const bool later_sheet = after.page > before.page;
      const bool later_column = after.page == before.page &&
                                band(after.box.left) > band(before.box.left);
      EXPECT_TRUE(later_sheet || later_column)
          << "entry " << fact.number
          << " has a piece that does not follow the one before it";
    }
  }
}

TEST(JournalTable, NoTwoBoxesOfSecretsEditionOverlap) {
  // A run belongs to a box when its origin is inside, so two boxes of one
  // page that overlapped would give one line to two items.
  struct placed {
    std::uint16_t entry;
    journal_text_fragment piece;
  };
  std::vector<placed> all;
  for (const journal_entry_fact& fact : known_journals()[4].entries) {
    for (const journal_text_fragment& piece : fact.text) {
      all.push_back({.entry = fact.number, .piece = piece});
    }
  }
  for (std::size_t i = 0; i < all.size(); ++i) {
    for (std::size_t j = i + 1; j < all.size(); ++j) {
      const journal_text_box& a = all[i].piece.box;
      const journal_text_box& b = all[j].piece.box;
      const bool apart = all[i].piece.page != all[j].piece.page ||
                         a.right <= b.left || b.right <= a.left ||
                         a.top <= b.bottom || b.top <= a.bottom;
      EXPECT_TRUE(apart) << "entries " << all[i].entry << " and "
                         << all[j].entry << " share a part of page "
                         << all[i].piece.page;
    }
  }
}

TEST(JournalTable, PoolsEditionHasItsNinetyNineEntriesAndNoThirteenth) {
  // One numbered section, 1 to 100, and the document prints no entry 13.
  const journal_edition& pools = known_journals()[6];
  EXPECT_EQ(pools.program,
            "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69");
  EXPECT_EQ(pools.paragraph_gap, 13U);
  EXPECT_EQ(pools.pages.size(), 11U);
  ASSERT_EQ(pools.entries.size(), 99U);
  std::uint16_t expected = 1;
  std::size_t pieces = 0;
  std::size_t in_pieces = 0;
  std::size_t breaks = 0;
  std::vector<std::uint16_t> pictured;
  for (const journal_entry_fact& fact : pools.entries) {
    EXPECT_EQ(fact.kind, journal_kind::entry) << "it has no other section";
    EXPECT_EQ(fact.number, expected) << "the entries are not in order";
    expected = fact.number == 12U ? std::uint16_t{14}
                                  : static_cast<std::uint16_t>(expected + 1U);
    pieces += fact.text.size();
    in_pieces += fact.text.size() > 1U ? 1U : 0U;
    for (const journal_text_fragment& piece : fact.text) {
      breaks += piece.begins_paragraph ? 1U : 0U;
    }
    if (!fact.art.empty()) {
      EXPECT_EQ(fact.art.size(), 1U);
      pictured.push_back(fact.number);
    }
  }
  EXPECT_EQ(expected, 101U);
  // The counts docs/journal.md gives.
  EXPECT_EQ(pieces, 117U);
  EXPECT_EQ(in_pieces, 17U);
  EXPECT_EQ(breaks, 11U);
  EXPECT_EQ(pictured, (std::vector<std::uint16_t>{5, 23, 36, 45, 64, 98}));
}

TEST(JournalTable, PoolsEditionsBoxesReadInOrderAndNoTwoOverlap) {
  const auto band = [](std::int32_t left) {
    return left < 205 ? 0 : left < 400 ? 1 : left < 595 ? 2 : 3;
  };
  // Every piece in table order: down a column, the next column, the next
  // sheet, and never above the foot of the piece before it. An entry never
  // steps over another here, so the whole table is one such walk.
  const journal_text_fragment* before = nullptr;
  for (const journal_entry_fact& fact : known_journals()[6].entries) {
    for (const journal_text_fragment& piece : fact.text) {
      if (before != nullptr) {
        const bool same_sheet = piece.page == before->page;
        const int moved = band(piece.box.left) - band(before->box.left);
        EXPECT_TRUE(
            piece.page > before->page || (same_sheet && moved > 0) ||
            (same_sheet && moved == 0 && piece.box.top <= before->box.bottom))
            << "entry " << fact.number;
      }
      before = &piece;
    }
  }
}

/// What one Krynn game's journal is, in both of its editions.
struct krynn_shape {
  std::size_t steam{};
  std::uint16_t entries{};
  std::uint16_t missing{};
  std::uint16_t tales{};
  std::size_t pages{};
  std::size_t pieces{};
  std::vector<std::pair<std::uint16_t, std::size_t>> pictured{};
};

TEST(JournalTable, TheKrynnEditionsHaveEveryItemTheirBookletsNumber) {
  const std::vector<krynn_shape> games{
      {.steam = 8,
       .entries = 88,
       .tales = 57,
       .pages = 12,
       .pieces = 295,
       .pictured = {{13, 1},
                    {18, 1},
                    {23, 1},
                    {45, 1},
                    {62, 1},
                    {63, 1},
                    {72, 4},
                    {81, 1},
                    {86, 1}}},
      {.steam = 10,
       .entries = 66,
       .missing = 13,
       .pages = 10,
       .pieces = 213,
       .pictured = {{37, 1}, {44, 1}}},
      {.steam = 12,
       .entries = 68,
       .missing = 13,
       .pages = 9,
       .pieces = 210,
       .pictured = {{12, 1}, {25, 1}, {52, 1}, {64, 1}}}};
  for (const krynn_shape& game : games) {
    std::vector<std::pair<journal_kind, std::uint16_t>> numbered;
    for (std::uint16_t n = 1; n <= game.entries; ++n) {
      if (n != game.missing) {
        numbered.emplace_back(journal_kind::entry, n);
      }
    }
    for (std::uint16_t n = 1; n <= game.tales; ++n) {
      numbered.emplace_back(journal_kind::tale, n);
    }
    for (const std::size_t which : {game.steam, game.steam + 1U}) {
      const journal_edition& edition = known_journals()[which];
      EXPECT_EQ(edition.pages.size(), game.pages) << edition.name;
      std::vector<std::pair<journal_kind, std::uint16_t>> found;
      std::vector<std::pair<std::uint16_t, std::size_t>> pictured;
      std::size_t pieces = 0;
      for (const journal_entry_fact& fact : edition.entries) {
        found.emplace_back(fact.kind, fact.number);
        pieces += fact.text.size();
        if (!fact.art.empty()) {
          EXPECT_EQ(fact.kind, journal_kind::entry);
          pictured.emplace_back(fact.number, fact.art.size());
        }
      }
      EXPECT_EQ(found, numbered) << edition.name;
      EXPECT_EQ(pieces, game.pieces) << edition.name;
      EXPECT_EQ(pictured, game.pictured) << edition.name;
    }
  }
}

TEST(JournalTable, TheKrynnEditionsAreOneBookletInTwoFiles) {
  // Steam's and GOG's documents hold the same streams at other offsets, so
  // what differs between two editions of a game is where a stream is.
  for (const std::size_t which :
       {std::size_t{8}, std::size_t{10}, std::size_t{12}}) {
    const journal_edition& steam = known_journals()[which];
    const journal_edition& gog = known_journals()[which + 1U];
    EXPECT_EQ(steam.program, gog.program);
    EXPECT_EQ(steam.paragraph_gap, gog.paragraph_gap);
    ASSERT_EQ(steam.pages.size(), gog.pages.size());
    for (std::size_t i = 0; i < steam.pages.size(); ++i) {
      EXPECT_EQ(steam.pages[i].page, gog.pages[i].page);
      EXPECT_EQ(steam.pages[i].length, gog.pages[i].length);
      EXPECT_EQ(steam.pages[i].decoded, gog.pages[i].decoded);
      EXPECT_NE(steam.pages[i].offset, gog.pages[i].offset);
    }
    ASSERT_EQ(steam.entries.size(), gog.entries.size());
    for (std::size_t i = 0; i < steam.entries.size(); ++i) {
      const journal_entry_fact& one = steam.entries[i];
      const journal_entry_fact& other = gog.entries[i];
      EXPECT_EQ(one.text.data(), other.text.data()) << i;
      EXPECT_EQ(one.fixes.data(), other.fixes.data()) << i;
      EXPECT_EQ(one.text_sha256, other.text_sha256) << i;
      ASSERT_EQ(one.art.size(), other.art.size()) << i;
      for (std::size_t a = 0; a < one.art.size(); ++a) {
        EXPECT_EQ(one.art[a].page, other.art[a].page);
        EXPECT_EQ(one.art[a].length, other.art[a].length);
        EXPECT_NE(one.art[a].offset, other.art[a].offset);
        EXPECT_EQ(one.art[a].region.left, other.art[a].region.left);
        EXPECT_EQ(one.art[a].region.top, other.art[a].region.top);
      }
    }
  }
}

TEST(JournalTable, NoTwoBoxesOfAKrynnEditionOverlap) {
  // A run is in the one box its origin is in, so two that overlap would
  // give one line to two items.
  for (const std::size_t which :
       {std::size_t{8}, std::size_t{10}, std::size_t{12}}) {
    std::vector<const journal_text_fragment*> pieces;
    for (const journal_entry_fact& fact : known_journals()[which].entries) {
      for (const journal_text_fragment& piece : fact.text) {
        pieces.push_back(&piece);
      }
    }
    for (std::size_t i = 0; i < pieces.size(); ++i) {
      for (std::size_t j = i + 1U; j < pieces.size(); ++j) {
        const journal_text_fragment& a = *pieces[i];
        const journal_text_fragment& b = *pieces[j];
        EXPECT_TRUE(a.page != b.page || a.box.right <= b.box.left ||
                    b.box.right <= a.box.left || a.box.top <= b.box.bottom ||
                    b.box.top <= a.box.bottom)
            << known_journals()[which].name << " page " << a.page << ' '
            << a.box.left << ',' << a.box.bottom << " and " << b.box.left << ','
            << b.box.bottom;
      }
    }
  }
}

/// Which of a spread's four column bands a rectangle of Curse's GOG
/// edition begins in: the bands are cut at samples 438 and 1258, with the
/// spine at 845 (`journal_facts.cpp`).
[[nodiscard]] std::size_t curse_gog_band(std::uint32_t left) {
  if (left < 438U) {
    return 0U;
  }
  if (left < 845U) {
    return 1U;
  }
  if (left < 1258U) {
    return 2U;
  }
  return 3U;
}

TEST(JournalTable, CursesGogEditionHasItsSteamEditionsItems) {
  // The same journal scanned (#585): fifty-nine entries and sixty-two
  // tales by the same numbers, because the game cites an item by section
  // and number, and the nine pictures on the same nine entries.
  const journal_edition& steam = known_journals()[2];
  const journal_edition& gog = known_journals()[3];
  EXPECT_EQ(gog.program, steam.program);
  ASSERT_EQ(gog.entries.size(), steam.entries.size());
  std::size_t pictures = 0;
  for (std::size_t i = 0; i < gog.entries.size(); ++i) {
    const journal_entry_fact& scanned = gog.entries[i];
    const journal_entry_fact& typeset = steam.entries[i];
    // Row for row, so each section is the chain the Steam edition's is.
    EXPECT_EQ(scanned.kind, typeset.kind) << "row " << i;
    EXPECT_EQ(scanned.number, typeset.number) << "row " << i;
    EXPECT_EQ(scanned.art.size(), typeset.art.size())
        << journal_kind_name(scanned.kind) << ' ' << scanned.number;
    pictures += scanned.art.size();
  }
  EXPECT_EQ(pictures, 9U);
}

TEST(JournalTable, CursesGogEditionsPagesAreAllCarriedNotDecoded) {
  // Fifteen spreads of one shape, every one `/DCTDecode` (#212): the
  // items are on twelve of them.
  std::set<std::uint16_t> pages;
  std::map<std::uint16_t, std::uint64_t> offsets;
  for (const journal_entry_fact& fact : known_journals()[3].entries) {
    for (const std::span<const journal_fragment> pieces :
         {fact.fragments, fact.art}) {
      for (const journal_fragment& piece : pieces) {
        EXPECT_EQ(piece.image.filter, journal_filter::dct);
        EXPECT_EQ(piece.image.components, 3U) << "the scans are RGB";
        EXPECT_EQ(piece.image.width, 1650U);
        EXPECT_EQ(piece.image.height, 1275U);
        pages.insert(piece.page);
        // One page, one stream.
        const auto [at, fresh] = offsets.emplace(piece.page, piece.offset);
        EXPECT_EQ(at->second, piece.offset) << "page " << piece.page;
      }
    }
  }
  EXPECT_EQ(pages.size(), 12U);
  EXPECT_EQ(*pages.begin(), 2U);
  EXPECT_EQ(*pages.rbegin(), 16U);
}

TEST(JournalTable, CursesGogEditionOpensEveryItemWithItsHeadingAlone) {
  // An item's first piece is its heading's line, measured from right of
  // the checkbox printed before it, and the body under it opens a
  // paragraph. The counts are the ones the prose quotes
  // (`journal_facts.cpp`, `docs/journal.md` section 3).
  std::size_t pieces = 0;
  std::size_t heading_only = 0;
  std::size_t carried_on = 0;
  std::size_t breaks = 0;
  for (const journal_entry_fact& fact : known_journals()[3].entries) {
    ASSERT_FALSE(fact.fragments.empty());
    pieces += fact.fragments.size();
    const journal_fragment& heading = fact.fragments.front();
    EXPECT_LE(heading.region.height, 48U)
        << journal_kind_name(fact.kind) << ' ' << fact.number
        << " opens with more than a line of its heading's type";
    EXPECT_LE(heading.region.width, 220U);
    if (fact.fragments.size() == 1U) {
      ++heading_only;
      EXPECT_FALSE(fact.art.empty())
          << journal_kind_name(fact.kind) << ' ' << fact.number
          << " is a heading and nothing else";
      continue;
    }
    EXPECT_TRUE(fact.fragments[1].begins_paragraph)
        << journal_kind_name(fact.kind) << ' ' << fact.number
        << " runs its heading into its first sentence";
    for (std::size_t i = 2; i < fact.fragments.size(); ++i) {
      ++carried_on;
      if (fact.fragments[i].begins_paragraph) {
        ++breaks;
      }
    }
  }
  EXPECT_EQ(pieces, 255U);
  EXPECT_EQ(heading_only, 6U);
  // Where a body carries on in another piece, a boundary is usually a
  // continuation and three times it is not (#361).
  EXPECT_EQ(carried_on, 19U);
  EXPECT_EQ(breaks, 3U);
}

TEST(JournalTable, CursesGogEditionsPiecesAreInReadingOrder) {
  // Down a column, then the next column, then the next scan; and further
  // down the same column, where a body follows its heading, resumes under
  // its entry's picture, or is cut where its margin moves.
  for (const journal_entry_fact& fact : known_journals()[3].entries) {
    for (std::size_t i = 1; i < fact.fragments.size(); ++i) {
      const journal_fragment& before = fact.fragments[i - 1];
      const journal_fragment& after = fact.fragments[i];
      const std::size_t band_before = curse_gog_band(before.region.left);
      const std::size_t band_after = curse_gog_band(after.region.left);
      const bool later_scan = after.page > before.page;
      const bool later_column =
          after.page == before.page && band_after > band_before;
      const bool further_down =
          after.page == before.page && band_after == band_before &&
          after.region.top >= before.region.top + before.region.height;
      EXPECT_TRUE(later_scan || later_column || further_down)
          << journal_kind_name(fact.kind) << ' ' << fact.number
          << " has a piece that does not follow the one before it";
    }
  }
}

TEST(JournalTable, NoRectangleOfCursesGogEditionOverlapsAnother) {
  // Every piece hugs its own ink, so on one scan no two rectangles of
  // the edition share a sample: not two items' text, and not a text
  // piece and a picture (#357).
  std::vector<const journal_fragment*> all;
  for (const journal_entry_fact& fact : known_journals()[3].entries) {
    for (const journal_fragment& piece : fact.fragments) {
      all.push_back(&piece);
    }
    for (const journal_fragment& picture : fact.art) {
      all.push_back(&picture);
    }
  }
  for (std::size_t i = 0; i < all.size(); ++i) {
    for (std::size_t j = i + 1; j < all.size(); ++j) {
      const journal_fragment& a = *all[i];
      const journal_fragment& b = *all[j];
      if (a.page != b.page) {
        continue;
      }
      const bool apart = a.region.left + a.region.width <= b.region.left ||
                         b.region.left + b.region.width <= a.region.left ||
                         a.region.top + a.region.height <= b.region.top ||
                         b.region.top + b.region.height <= a.region.top;
      EXPECT_TRUE(apart) << "scan " << a.page << ": the rectangle at "
                         << a.region.left << ',' << a.region.top
                         << " overlaps the one at " << b.region.left << ','
                         << b.region.top;
    }
  }
}

/// Which of a spread's four column bands a rectangle of Secret of the
/// Silver Blades' GOG edition begins in: the bands are cut between samples
/// 420 and 429 on a left page and 1235 and 1247 on a right one, with the
/// spine at 832 (`journal_facts_secret_gog.cpp`); a frame set beside a
/// picture is still in one of them.
[[nodiscard]] std::size_t secret_gog_band(std::uint32_t left) {
  if (left < 430U) {
    return 0U;
  }
  if (left < 832U) {
    return 1U;
  }
  if (left < 1240U) {
    return 2U;
  }
  return 3U;
}

TEST(JournalTable, SecretsGogEditionHasItsSteamEditionsEntries) {
  // The same booklet scanned (#633): seventy-two entries by the same
  // numbers, because the game cites an entry by its number, and the
  // nineteen pictures on the same nineteen entries.
  const journal_edition& steam = known_journals()[4];
  const journal_edition& gog = known_journals()[5];
  EXPECT_EQ(gog.program, steam.program);
  EXPECT_EQ(gog.program, machine::secret_of_the_silver_blades.fingerprint);
  ASSERT_EQ(gog.entries.size(), steam.entries.size());
  std::size_t pictures = 0;
  for (std::size_t i = 0; i < gog.entries.size(); ++i) {
    const journal_entry_fact& scanned = gog.entries[i];
    const journal_entry_fact& typeset = steam.entries[i];
    // Row for row, so the chain is the one the Steam edition's is.
    EXPECT_EQ(scanned.kind, typeset.kind) << "row " << i;
    EXPECT_EQ(scanned.number, typeset.number) << "row " << i;
    EXPECT_EQ(scanned.art.size(), typeset.art.size())
        << "entry " << scanned.number;
    EXPECT_TRUE(scanned.text.empty()) << "a scanned edition has no text";
    pictures += scanned.art.size();
  }
  EXPECT_EQ(pictures, 19U);
  EXPECT_EQ(gog.paragraph_gap, 0U)
      << "the gap is a fact the text route reads; an engine reads scans";
}

TEST(JournalTable, SecretsGogEditionsPagesAreAllCarriedNotDecoded) {
  // Thirty-one spreads of one shape, every one `/DCTDecode` (#212): the
  // entries are on nine of them, pages 16 to 24.
  std::set<std::uint16_t> pages;
  std::map<std::uint16_t, std::uint64_t> offsets;
  for (const journal_entry_fact& fact : known_journals()[5].entries) {
    for (const std::span<const journal_fragment> pieces :
         {fact.fragments, fact.art}) {
      for (const journal_fragment& piece : pieces) {
        EXPECT_EQ(piece.image.filter, journal_filter::dct);
        EXPECT_EQ(piece.image.components, 3U) << "the scans are RGB";
        EXPECT_EQ(piece.image.width, 1650U);
        EXPECT_EQ(piece.image.height, 1275U);
        pages.insert(piece.page);
        // One page, one stream.
        const auto [at, fresh] = offsets.emplace(piece.page, piece.offset);
        EXPECT_EQ(at->second, piece.offset) << "page " << piece.page;
      }
    }
  }
  EXPECT_EQ(pages.size(), 9U);
  EXPECT_EQ(*pages.begin(), 16U);
  EXPECT_EQ(*pages.rbegin(), 24U);
}

TEST(JournalTable, SecretsGogEditionOpensEveryEntryWithItsHeadingAlone) {
  // An entry's first piece is its heading's line, measured from right of
  // the checkbox printed before it; the title under it, where there is
  // one, and the body each open a paragraph. The counts are the ones the
  // prose quotes (`journal_facts_secret_gog.cpp`, `docs/journal.md`
  // section 3): seventy-two headings, sixty-eight titles and eighty
  // pieces of body, of which sixty open their entry's body, three carry
  // it on across a paragraph break and seventeen carry a paragraph on.
  std::size_t pieces = 0;
  std::size_t opening = 0;
  std::size_t carrying_on = 0;
  std::size_t two_pieces_and_a_picture = 0;
  for (const journal_entry_fact& fact : known_journals()[5].entries) {
    ASSERT_GE(fact.fragments.size(), 2U)
        << "entry " << fact.number << " is a heading and nothing else";
    pieces += fact.fragments.size();
    const journal_fragment& heading = fact.fragments.front();
    EXPECT_LE(heading.region.height, 40U)
        << "entry " << fact.number
        << " opens with more than a line of its heading's type";
    EXPECT_LE(heading.region.width, 200U);
    EXPECT_FALSE(heading.begins_paragraph);
    EXPECT_TRUE(fact.fragments[1].begins_paragraph)
        << "entry " << fact.number << " runs its heading into what is under it";
    for (std::size_t i = 1; i < fact.fragments.size(); ++i) {
      if (fact.fragments[i].begins_paragraph) {
        ++opening;
      } else {
        ++carrying_on;
      }
    }
    if (fact.fragments.size() == 2U && !fact.art.empty()) {
      ++two_pieces_and_a_picture;
    }
  }
  EXPECT_EQ(pieces, 220U);
  EXPECT_EQ(opening, 68U + 60U + 3U);
  EXPECT_EQ(carrying_on, 17U);
  // The twelve maps under their heading and title, with no body.
  EXPECT_EQ(two_pieces_and_a_picture, 12U);
}

TEST(JournalTable, SecretsGogEditionsPiecesAreInReadingOrder) {
  // Down a column, then the next column, then the next scan; and further
  // down the same column, where a title follows its heading, a body its
  // title, or a body comes level with a drawing or leaves it.
  for (const journal_entry_fact& fact : known_journals()[5].entries) {
    for (std::size_t i = 1; i < fact.fragments.size(); ++i) {
      const journal_fragment& before = fact.fragments[i - 1];
      const journal_fragment& after = fact.fragments[i];
      const std::size_t band_before = secret_gog_band(before.region.left);
      const std::size_t band_after = secret_gog_band(after.region.left);
      const bool later_scan = after.page > before.page;
      const bool later_column =
          after.page == before.page && band_after > band_before;
      const bool further_down =
          after.page == before.page && band_after == band_before &&
          after.region.top >= before.region.top + before.region.height;
      EXPECT_TRUE(later_scan || later_column || further_down)
          << "entry " << fact.number
          << " has a piece that does not follow the one before it";
    }
  }
}

TEST(JournalTable, SecretsGogEditionsTextIsOverAPictureOnlyInTwoNotches) {
  // Every piece hugs its own ink, so on one scan no two text rectangles
  // share a sample. A picture is the bounding box of its ink (#357), and
  // two maps are not rectangles: a heading and its title are set in the
  // notch of each, entry 38's own and entry 40's in entry 38's map, and
  // entry 45's own and entry 47's in entry 45's. Those eight rectangles
  // hold no sample of the map's ink (`journal_facts_secret_gog.cpp`); no
  // other text rectangle overlaps a picture.
  struct placed {
    std::uint16_t entry;
    const journal_fragment* piece;
  };
  std::vector<placed> text;
  std::vector<placed> pictures;
  for (const journal_entry_fact& fact : known_journals()[5].entries) {
    for (const journal_fragment& piece : fact.fragments) {
      text.push_back({.entry = fact.number, .piece = &piece});
    }
    for (const journal_fragment& picture : fact.art) {
      pictures.push_back({.entry = fact.number, .piece = &picture});
    }
  }
  const auto apart = [](const journal_fragment& a, const journal_fragment& b) {
    return a.page != b.page ||
           a.region.left + a.region.width <= b.region.left ||
           b.region.left + b.region.width <= a.region.left ||
           a.region.top + a.region.height <= b.region.top ||
           b.region.top + b.region.height <= a.region.top;
  };
  for (std::size_t i = 0; i < text.size(); ++i) {
    for (std::size_t j = i + 1; j < text.size(); ++j) {
      EXPECT_TRUE(apart(*text[i].piece, *text[j].piece))
          << "entries " << text[i].entry << " and " << text[j].entry
          << " share a part of scan " << text[i].piece->page;
    }
  }
  std::map<std::uint16_t, std::set<std::uint16_t>> under;
  for (const placed& words : text) {
    for (const placed& picture : pictures) {
      if (!apart(*words.piece, *picture.piece)) {
        under[picture.entry].insert(words.entry);
      }
    }
  }
  const std::map<std::uint16_t, std::set<std::uint16_t>> notches{
      {38, {38, 40}}, {45, {45, 47}}};
  EXPECT_EQ(under, notches);
  std::size_t rectangles = 0;
  for (const placed& words : text) {
    for (const placed& picture : pictures) {
      rectangles += apart(*words.piece, *picture.piece) ? 0U : 1U;
    }
  }
  EXPECT_EQ(rectangles, 8U) << "a heading and a title in each of two notches";
}

/// Which of a spread's four column bands a rectangle of Pools of Darkness'
/// GOG edition begins in: no column's left margin is right of the cut
/// after it on any of the eleven spreads, and a frame of entry 38, set
/// beside a map, is still in the second.
[[nodiscard]] std::size_t pools_gog_band(std::uint32_t left) {
  if (left < 400U) {
    return 0U;
  }
  if (left < 832U) {
    return 1U;
  }
  if (left < 1230U) {
    return 2U;
  }
  return 3U;
}

TEST(JournalTable, PoolsGogEditionHasItsSteamEditionsEntries) {
  // The same booklet scanned (#692): the same ninety-nine numbers, no
  // thirteenth among them, and the same six pictures.
  const journal_edition& steam = known_journals()[6];
  const journal_edition& gog = known_journals()[7];
  EXPECT_EQ(gog.program, steam.program);
  ASSERT_EQ(gog.entries.size(), steam.entries.size());
  std::vector<std::uint16_t> pictured;
  for (std::size_t i = 0; i < gog.entries.size(); ++i) {
    const journal_entry_fact& scanned = gog.entries[i];
    const journal_entry_fact& typeset = steam.entries[i];
    EXPECT_EQ(scanned.kind, typeset.kind) << "row " << i;
    EXPECT_EQ(scanned.number, typeset.number) << "row " << i;
    EXPECT_EQ(scanned.art.size(), typeset.art.size())
        << "entry " << scanned.number;
    EXPECT_TRUE(scanned.text.empty()) << "a scanned edition has no text";
    if (!scanned.art.empty()) {
      pictured.push_back(scanned.number);
    }
  }
  EXPECT_EQ(pictured, (std::vector<std::uint16_t>{5, 23, 36, 45, 64, 98}));
  EXPECT_EQ(gog.paragraph_gap, 0U)
      << "the gap is a fact the text route reads; an engine reads scans";
}

TEST(JournalTable, PoolsGogEditionsPagesAreAllCarriedNotDecoded) {
  // The entries are on eleven spreads of one shape, pages 15 to 25, every
  // one `/DCTDecode` (#212).
  std::map<std::uint16_t, std::uint64_t> offsets;
  for (const journal_entry_fact& fact : known_journals()[7].entries) {
    for (const std::span<const journal_fragment> pieces :
         {fact.fragments, fact.art}) {
      for (const journal_fragment& piece : pieces) {
        EXPECT_EQ(piece.image.filter, journal_filter::dct);
        EXPECT_EQ(piece.image.components, 3U) << "the scans are RGB";
        EXPECT_EQ(piece.image.width, 1650U);
        EXPECT_EQ(piece.image.height, 1275U);
        // One page, one stream.
        const auto [at, fresh] = offsets.emplace(piece.page, piece.offset);
        EXPECT_EQ(at->second, piece.offset) << "page " << piece.page;
      }
    }
  }
  EXPECT_EQ(offsets.size(), 11U);
  EXPECT_EQ(offsets.begin()->first, 15U);
  EXPECT_EQ(offsets.rbegin()->first, 25U);
}

TEST(JournalTable, PoolsGogEditionOpensEveryEntryWithItsHeadingAndItsTitle) {
  // Every entry is a heading, a title and a body, each a piece that opens
  // a paragraph, and four are a heading, a title and a map. The counts are
  // the ones the prose quotes (`journal_facts_pools_gog.cpp`,
  // `docs/journal.md` section 3).
  std::size_t bodies = 0;
  std::size_t breaks = 0;
  std::size_t carrying_on = 0;
  std::vector<std::uint16_t> only_a_map;
  for (const journal_entry_fact& fact : known_journals()[7].entries) {
    ASSERT_GE(fact.fragments.size(), 2U) << "entry " << fact.number;
    const journal_fragment& heading = fact.fragments[0];
    const journal_fragment& title = fact.fragments[1];
    // Entry 38's heading is set on two lines, beside entry 36's map.
    EXPECT_LE(heading.region.height, fact.number == 38U ? 60U : 36U)
        << "entry " << fact.number;
    EXPECT_FALSE(heading.begins_paragraph);
    EXPECT_LE(title.region.height, 60U) << "entry " << fact.number;
    EXPECT_TRUE(title.begins_paragraph) << "entry " << fact.number;
    if (fact.fragments.size() == 2U) {
      EXPECT_EQ(fact.art.size(), 1U) << "entry " << fact.number;
      only_a_map.push_back(fact.number);
      continue;
    }
    ++bodies;
    EXPECT_TRUE(fact.fragments[2].begins_paragraph) << "entry " << fact.number;
    for (std::size_t i = 3; i < fact.fragments.size(); ++i) {
      ++(fact.fragments[i].begins_paragraph ? breaks : carrying_on);
    }
  }
  EXPECT_EQ(only_a_map, (std::vector<std::uint16_t>{5, 23, 45, 98}));
  EXPECT_EQ(bodies, 95U);
  EXPECT_EQ(breaks, 10U);
  EXPECT_EQ(carrying_on, 18U);
}

TEST(JournalTable, PoolsGogEditionsPiecesAreInReadingOrder) {
  // Down a column, then the next column, then the next scan. An entry
  // never steps over another here, so the whole table is one such walk.
  const journal_fragment* before = nullptr;
  for (const journal_entry_fact& fact : known_journals()[7].entries) {
    for (const journal_fragment& piece : fact.fragments) {
      if (before != nullptr) {
        const std::size_t was = pools_gog_band(before->region.left);
        const std::size_t is = pools_gog_band(piece.region.left);
        const bool same_scan = piece.page == before->page;
        EXPECT_TRUE(
            piece.page > before->page || (same_scan && is > was) ||
            (same_scan && is == was &&
             piece.region.top >= before->region.top + before->region.height))
            << "entry " << fact.number;
      }
      before = &piece;
    }
  }
}

TEST(JournalTable, PoolsGogEditionsTextIsOverAPictureOnlyBesideOneMap) {
  // No two text rectangles share a sample, and only one picture shares any
  // with text: entry 36's map runs across the gutter under entry 37's last
  // lines and around entry 38, so the rectangle that holds the whole map
  // holds some of both (`journal_facts_pools_gog.cpp`).
  struct placed {
    std::uint16_t entry;
    const journal_fragment* piece;
  };
  std::vector<placed> text;
  std::vector<placed> pictures;
  for (const journal_entry_fact& fact : known_journals()[7].entries) {
    for (const journal_fragment& piece : fact.fragments) {
      text.push_back({.entry = fact.number, .piece = &piece});
    }
    for (const journal_fragment& picture : fact.art) {
      pictures.push_back({.entry = fact.number, .piece = &picture});
    }
  }
  const auto apart = [](const journal_fragment& a, const journal_fragment& b) {
    return a.page != b.page ||
           a.region.left + a.region.width <= b.region.left ||
           b.region.left + b.region.width <= a.region.left ||
           a.region.top + a.region.height <= b.region.top ||
           b.region.top + b.region.height <= a.region.top;
  };
  for (std::size_t i = 0; i < text.size(); ++i) {
    for (std::size_t j = i + 1; j < text.size(); ++j) {
      EXPECT_TRUE(apart(*text[i].piece, *text[j].piece))
          << "entries " << text[i].entry << " and " << text[j].entry
          << " share a part of scan " << text[i].piece->page;
    }
  }
  std::map<std::uint16_t, std::set<std::uint16_t>> under;
  for (const placed& words : text) {
    for (const placed& picture : pictures) {
      if (!apart(*words.piece, *picture.piece)) {
        under[picture.entry].insert(words.entry);
      }
    }
  }
  const std::map<std::uint16_t, std::set<std::uint16_t>> beside{{36, {37, 38}}};
  EXPECT_EQ(under, beside);
}

TEST(JournalTable, EveryTextRowIsAWellFormedFact) {
  CheckTextEditions(known_journals());
  CheckTextEditions(journal_probe_table());
}

TEST(JournalTable, TheArchiveEditionsPicturesAreOnItsOwnScans) {
  // Twelve entries carry fourteen pictures, and the two numbers differ
  // because one entry is an atlas printed as three maps (#328). A table
  // that lost the difference would be a table where an entry may have
  // one picture, which is the shape this deliberately does not have.
  std::size_t entries_with_art = 0;
  std::size_t pictures = 0;
  std::size_t most = 0;
  for (const journal_entry_fact& fact : known_journals().front().entries) {
    if (fact.art.empty()) {
      continue;
    }
    ++entries_with_art;
    pictures += fact.art.size();
    most = std::max(most, fact.art.size());
  }
  EXPECT_EQ(entries_with_art, 12U);
  EXPECT_EQ(pictures, 14U);
  EXPECT_EQ(most, 3U);
}

TEST(JournalTable, NoPieceOfTextIsMeasuredOverAPicture) {
  // The rule that keeps a drawing's own lettering out of an entry's
  // prose (#357), and the one that made art a field of its own rather
  // than a flag on a fragment (#328). A text piece is measured to the
  // column; a picture is measured to its ink; and where a drawing is set
  // in the column its caption is in, the column is cut around it. So no
  // text rectangle of this table overlaps any picture of it -- not
  // another entry's, and not the entry's own, which is the case a flag
  // could never have described.
  //
  // Without it the engine reads the drawing too, and everything it makes
  // of hand lettering arrives as the entry's words: the label beside a
  // maze's door, its two guesses at two runes, the place names of an
  // atlas, and half of one page-wide sketch's labels ahead of the heading
  // of the entry that owns it.
  const auto& edition = known_journals().front();
  for (const journal_entry_fact& fact : edition.entries) {
    for (const journal_fragment& piece : fact.fragments) {
      for (const journal_entry_fact& other : edition.entries) {
        for (const journal_fragment& picture : other.art) {
          if (picture.offset != piece.offset) {
            continue;  // a different scan
          }
          const bool apart =
              piece.region.left + piece.region.width <= picture.region.left ||
              picture.region.left + picture.region.width <= piece.region.left ||
              piece.region.top + piece.region.height <= picture.region.top ||
              picture.region.top + picture.region.height <= piece.region.top;
          EXPECT_TRUE(apart)
              << "the text of entry " << fact.number << " is measured over the"
              << " picture of entry " << other.number << " on scan "
              << piece.page << ", so an engine reads that drawing as prose";
        }
      }
    }
  }
}

TEST(JournalTable, SixOfTheArchiveEditionsBoundariesAreParagraphBreaks) {
  // The finding #361 is (see `journal_facts.cpp`): a fragment boundary
  // is usually a continuation and a third of the time it is not. Both
  // numbers are pinned because both are the claim -- a table where every
  // boundary continued would be the reading that ran two sentences
  // together, and one where every boundary broke would be the paragraph
  // the printed page does not have.
  std::size_t boundaries = 0;
  std::size_t breaks = 0;
  for (const journal_entry_fact& fact : known_journals().front().entries) {
    for (std::size_t i = 1; i < fact.fragments.size(); ++i) {
      ++boundaries;
      if (fact.fragments[i].begins_paragraph) {
        ++breaks;
      }
    }
  }
  EXPECT_EQ(boundaries, 18U);
  EXPECT_EQ(breaks, 6U);
}

TEST(JournalTable, EveryShippedRowIsAWellFormedFact) {
  CheckRows(known_journals());
}

TEST(JournalTable, TheProbeSatisfiesTheSameRules) {
  // The probe is the only edition this build has, so it is the only thing
  // that can demonstrate the rules are checkable at all rather than
  // vacuously true over an empty table.
  ASSERT_EQ(journal_probe_table().size(), 2U);
  CheckRows(journal_probe_table());
}

TEST(JournalTable, EveryEditionIsAJournalInTheDocumentTable) {
  // The two tables are one artifact seen twice: the document table gates
  // a seam on a file, this one says what is inside that same file. An
  // edition here that the gate does not know would be a journal that
  // could be ingested and never read.
  for (const journal_edition& edition : known_journals()) {
    sha256_digest digest;
    ASSERT_TRUE(machine::parse_digest(edition.fingerprint, digest));
    const machine::document_edition* document = machine::find_document(digest);
    ASSERT_NE(document, nullptr)
        << edition.name << " is not in the document table";
    EXPECT_EQ(document->kind, machine::document_kind::journal)
        << edition.name << " is in the document table as something else";
  }
}

TEST(JournalTable, EveryEditionIsTheJournalOfAProgramThisBuildKnows) {
  // A store is read for the program its edition names and for no other
  // (#584), so an edition that named none, or one nobody recognizes,
  // would be a journal every game opens.
  for (const journal_edition& edition : known_journals()) {
    sha256_digest program;
    ASSERT_TRUE(machine::parse_digest(edition.program, program))
        << edition.name;
    EXPECT_NE(machine::find_edition(program), nullptr) << edition.name;
  }
}

/// The digest `hex` spells.
[[nodiscard]] sha256_digest program_of(std::string_view hex) {
  sha256_digest digest;
  EXPECT_TRUE(machine::parse_digest(hex, digest));
  return digest;
}

/// The first shipped edition that is `program`'s journal.
[[nodiscard]] const journal_edition& journal_of(std::string_view program) {
  for (const journal_edition& edition : known_journals()) {
    if (edition.program == program) {
      return edition;
    }
  }
  ADD_FAILURE() << "no journal of that program";
  return known_journals().front();
}

TEST(JournalOwner, AnEditionIsItsOwnProgramsAndNoOthers) {
  const std::string_view pool = machine::pool_of_radiance.fingerprint;
  const std::string_view curse = machine::curse_of_the_azure_bonds.fingerprint;
  const std::string_view secret =
      machine::secret_of_the_silver_blades.fingerprint;

  for (const journal_edition& edition : known_journals()) {
    const std::string_view other = edition.program == pool ? curse : pool;
    EXPECT_EQ(journal_program_of(edition.fingerprint), edition.program)
        << edition.name;
    EXPECT_EQ(
        journal_owner_of(edition.fingerprint, program_of(edition.program)),
        journal_owner::this_program)
        << edition.name;
    EXPECT_EQ(journal_owner_of(edition.fingerprint, program_of(other)),
              journal_owner::another_program)
        << edition.name;
  }
  // All three games have a journal in the table, or the loop above
  // proved less than it says.
  EXPECT_EQ(journal_of(pool).program, pool);
  EXPECT_EQ(journal_of(curse).program, curse);
  EXPECT_EQ(journal_of(secret).program, secret);
}

TEST(JournalOwner, AStoreOfNoKnownEditionIsNobodys) {
  const sha256_digest pool = program_of(machine::pool_of_radiance.fingerprint);
  // What the session library's stores say, a store with nothing recorded,
  // and a line that is not a fingerprint at all.
  EXPECT_EQ(journal_owner_of(std::string(64, '0'), pool),
            journal_owner::unknown);
  EXPECT_EQ(journal_owner_of("", pool), journal_owner::unknown);
  EXPECT_EQ(journal_owner_of("not a fingerprint", pool),
            journal_owner::unknown);
  EXPECT_TRUE(journal_program_of(std::string(64, '0')).empty());
  EXPECT_TRUE(journal_program_of("").empty());
}

TEST(JournalOwner, TheProbesEditionIsOfNoProgram) {
  // A synthetic edition of a synthetic document: read by whichever
  // program a test runs it under.
  const std::span<const journal_edition> probe = journal_probe_table();
  ASSERT_FALSE(probe.empty());
  EXPECT_TRUE(probe.front().program.empty());
  EXPECT_EQ(journal_owner_of(probe, probe.front().fingerprint,
                             program_of(machine::pool_of_radiance.fingerprint)),
            journal_owner::unknown);
}

TEST(JournalTable, TheProbeIsNotAThingAPlayersBuildKnows) {
  // A document this project made up has no business in a player's
  // listing, in the gate, or in the shipped table — the same rule the web
  // host's probe seam is held to.
  for (const journal_edition& probe : journal_probe_table()) {
    sha256_digest digest;
    ASSERT_TRUE(machine::parse_digest(probe.fingerprint, digest));
    EXPECT_EQ(find_journal(digest), nullptr) << probe.name;
    EXPECT_EQ(machine::find_document(digest), nullptr) << probe.name;
    EXPECT_EQ(machine::find_edition(digest), nullptr) << probe.name;
  }
}

TEST(JournalTable, AnUnknownDocumentIsNull) {
  sha256_digest stranger;
  ASSERT_TRUE(machine::parse_digest(
      "0000000000000000000000000000000000000000000000000000000000000000",
      stranger));
  EXPECT_EQ(find_journal(stranger), nullptr);
  EXPECT_EQ(find_journal(journal_probe_table(), stranger), nullptr);
}

TEST(JournalFilter, IsNamedAsThePdfSpellsItAndSaysWhatItCanDecode) {
  EXPECT_STREQ(journal_filter_name(journal_filter::none), "none");
  EXPECT_STREQ(journal_filter_name(journal_filter::flate), "FlateDecode");
  EXPECT_STREQ(journal_filter_name(journal_filter::dct), "DCTDecode");
  EXPECT_STREQ(journal_filter_name(journal_filter::ccitt), "CCITTFaxDecode");
  EXPECT_STREQ(journal_filter_name(journal_filter::jbig2), "JBIG2Decode");

  // Two decoded here, one carried to the engine undecoded (#212), two
  // named and refused. "Log, don't fake", one level up from a service: an
  // edition that needs one of the last two learns which one rather than
  // getting noise.
  EXPECT_TRUE(journal_filter_decoded(journal_filter::none));
  EXPECT_TRUE(journal_filter_decoded(journal_filter::flate));
  EXPECT_FALSE(journal_filter_decoded(journal_filter::dct));

  EXPECT_TRUE(journal_filter_supported(journal_filter::none));
  EXPECT_TRUE(journal_filter_supported(journal_filter::flate));
  EXPECT_TRUE(journal_filter_supported(journal_filter::dct));
  EXPECT_FALSE(journal_filter_supported(journal_filter::ccitt));
  EXPECT_FALSE(journal_filter_supported(journal_filter::jbig2));

  // And every filter this build carries is one an edition may name, which
  // is the invariant the two questions have to keep between them: a
  // supported filter is decoded here or handed over whole, never neither.
  for (const journal_filter filter :
       {journal_filter::none, journal_filter::flate, journal_filter::dct,
        journal_filter::ccitt, journal_filter::jbig2}) {
    if (journal_filter_decoded(filter)) {
      EXPECT_TRUE(journal_filter_supported(filter))
          << journal_filter_name(filter);
    }
  }
}

TEST(JournalTrouble, EveryReasonHasWordsAPersonReads) {
  for (const journal_trouble what :
       {journal_trouble::none, journal_trouble::unrecognized_edition,
        journal_trouble::no_such_entry, journal_trouble::stream_out_of_bounds,
        journal_trouble::filter_unsupported, journal_trouble::image_unsupported,
        journal_trouble::stream_corrupt, journal_trouble::stream_size_wrong,
        journal_trouble::region_outside, journal_trouble::no_engine,
        journal_trouble::engine_failed, journal_trouble::not_a_store,
        journal_trouble::too_large, journal_trouble::text_unreadable,
        journal_trouble::text_mismatch}) {
    const char* name = journal_trouble_name(what);
    ASSERT_NE(name, nullptr);
    EXPECT_NE(std::string_view(name), "something unnamed went wrong")
        << "a reason reached the fallback, which means one was added"
           " without its words";
  }
}

}  // namespace
}  // namespace amberfolio::host
