// SPDX-License-Identifier: AGPL-3.0-only
//
// The two Savage Frontier games' rows of the journal fact table
// (journal_facts.h). The rules every row has to satisfy are in
// journal_facts_test.cpp; here is what these editions are: how many items,
// in how many pieces, with which pictures, and that no two pieces claim one
// line.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "amberfolio/host/journal_facts.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

constexpr std::string_view gateway_program =
    "0222834b801d9bae16b50ede0b1e738be5aa4803440980915081a1e5cfca5c00";
constexpr std::string_view treasures_program =
    "50bc5fa7f04b611eb5446d02c2b4d5bfe76d35b34f2fb5c57a8cfce8f6a3e86f";

/// The editions of `program`, in the table's order: Steam's, then GOG's.
[[nodiscard]] std::vector<const journal_edition*> editions_of(
    std::string_view program) {
  std::vector<const journal_edition*> found;
  for (const journal_edition& edition : known_journals()) {
    if (edition.program == program) {
      found.push_back(&edition);
    }
  }
  return found;
}

using pictures = std::vector<std::pair<std::uint16_t, std::size_t>>;

/// Entries and nothing else, 1 to `last` without a gap, and the pictures.
void CheckItems(const journal_edition& edition, std::uint16_t last,
                const pictures& pictured) {
  std::uint16_t expected = 1;
  pictures found;
  for (const journal_entry_fact& fact : edition.entries) {
    EXPECT_EQ(fact.kind, journal_kind::entry) << edition.name;
    EXPECT_EQ(fact.number, expected) << edition.name;
    ++expected;
    if (!fact.art.empty()) {
      found.emplace_back(fact.number, fact.art.size());
    }
  }
  EXPECT_EQ(expected, last + 1U) << edition.name;
  EXPECT_EQ(found, pictured) << edition.name;
}

/// How many pieces a text edition's items are in, and how many of them open
/// a paragraph.
[[nodiscard]] std::pair<std::size_t, std::size_t> text_pieces(
    const journal_edition& edition) {
  std::size_t pieces = 0;
  std::size_t breaks = 0;
  for (const journal_entry_fact& fact : edition.entries) {
    for (const journal_text_fragment& piece : fact.text) {
      ++pieces;
      breaks += piece.begins_paragraph ? 1U : 0U;
    }
  }
  return {pieces, breaks};
}

/// A run is in the one box its origin is in, so two that overlap would give
/// one line to two items.
void CheckBoxesApart(const journal_edition& edition) {
  std::vector<const journal_text_fragment*> pieces;
  for (const journal_entry_fact& fact : edition.entries) {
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
          << edition.name << " page " << a.page << ' ' << a.box.left << ','
          << a.box.bottom << " and " << b.box.left << ',' << b.box.bottom;
    }
  }
}

TEST(SavageJournals, GatewaysSteamEditionIsTypesetText) {
  const auto editions = editions_of(gateway_program);
  ASSERT_FALSE(editions.empty());
  const journal_edition& steam = *editions[0];
  EXPECT_TRUE(steam.reads_own_text());
  EXPECT_FALSE(steam.scanned_layer);
  EXPECT_EQ(steam.paragraph_gap, 14U);
  EXPECT_EQ(steam.pages.size(), 10U);
  CheckItems(steam, 62,
             {{1, 1}, {7, 1}, {19, 1}, {20, 1}, {39, 1}, {58, 1}, {61, 1}});
  EXPECT_EQ(text_pieces(steam).first, 149U);
  CheckBoxesApart(steam);
}

TEST(SavageJournals, TreasuresSteamEditionIsALayerThatWritesItsSpaces) {
  const auto editions = editions_of(treasures_program);
  ASSERT_FALSE(editions.empty());
  const journal_edition& steam = *editions[0];
  EXPECT_TRUE(steam.reads_own_text());
  EXPECT_TRUE(steam.scanned_layer);
  EXPECT_TRUE(steam.layer_spaces);
  EXPECT_EQ(steam.paragraph_gap, 12U);
  EXPECT_EQ(steam.pages.size(), 13U);
  // Entries 65 and 83 are each a drawing and the writing under it.
  CheckItems(steam, 83, {{1, 1}, {65, 2}, {82, 1}, {83, 2}});
  EXPECT_EQ(text_pieces(steam).first, 282U);
  CheckBoxesApart(steam);
}

/// The rules of an edition an engine reads from samples this build makes, and
/// how many pieces it is in.
[[nodiscard]] std::size_t CheckEnlarged(const journal_edition& edition,
                                        std::uint8_t times) {
  std::size_t pieces = 0;
  EXPECT_FALSE(edition.reads_own_text());
  for (const journal_entry_fact& fact : edition.entries) {
    // The heading and the title, each on its own and each in capitals, and
    // every piece of the body measured to one paragraph.
    EXPECT_GE(fact.fragments.size(), 2U) << edition.name << fact.number;
    std::size_t at = 0;
    for (const journal_fragment& piece : fact.fragments) {
      EXPECT_EQ(piece.image.filter, journal_filter::dct);
      EXPECT_EQ(piece.image.enlarged, times);
      EXPECT_TRUE(piece.one_paragraph);
      EXPECT_EQ(piece.capitals, at < 2U) << edition.name << fact.number;
      EXPECT_TRUE(piece.begins_paragraph || at != 1U);
      ++at;
      ++pieces;
    }
    for (const journal_fragment& picture : fact.art) {
      EXPECT_EQ(picture.image.enlarged, 0U) << "a picture is not enlarged";
    }
  }
  return pieces;
}

/// In order, so that a line's rows can be found; a letter or a mark at a
/// time; and never a row that changes nothing.
void CheckLineFixes(const journal_edition& edition) {
  const journal_line_fix* before = nullptr;
  for (const journal_line_fix& fix : edition.line_fixes) {
    EXPECT_LE(fix.read.size(), journal_text_fix_max);
    EXPECT_LE(fix.printed.size(), journal_text_fix_max);
    EXPECT_NE(fix.read, fix.printed);
    if (before != nullptr) {
      EXPECT_LE(before->line, fix.line);
      if (before->line == fix.line) {
        EXPECT_LE(before->at + before->read.size(), fix.at);
      }
    }
    before = &fix;
  }
}

TEST(SavageJournals, GatewaysGogEditionIsScansReadEnlarged) {
  const auto editions = editions_of(gateway_program);
  ASSERT_EQ(editions.size(), 2U);
  const journal_edition& gog = *editions[1];
  CheckItems(gog, 62,
             {{1, 1}, {7, 1}, {19, 1}, {20, 1}, {39, 1}, {58, 1}, {61, 1}});
  EXPECT_EQ(CheckEnlarged(gog, 2U), 314U);
  EXPECT_EQ(gog.line_fixes.size(), 201U);
  CheckLineFixes(gog);
}

TEST(SavageJournals, TreasuresGogEditionIsSmallScansReadEnlarged) {
  const auto editions = editions_of(treasures_program);
  ASSERT_EQ(editions.size(), 2U);
  const journal_edition& gog = *editions[1];
  CheckItems(gog, 83, {{1, 1}, {65, 2}, {82, 1}, {83, 2}});
  EXPECT_EQ(CheckEnlarged(gog, 3U), 494U);
  EXPECT_EQ(gog.line_fixes.size(), 2606U);
  CheckLineFixes(gog);
}

TEST(SavageJournals, OnlyAnEditionReadEnlargedHasLinesPutRight) {
  for (const journal_edition& edition : known_journals()) {
    bool enlarged = false;
    for (const journal_entry_fact& fact : edition.entries) {
      for (const journal_fragment& piece : fact.fragments) {
        enlarged = enlarged || piece.image.enlarged != 0U;
      }
    }
    EXPECT_EQ(enlarged, !edition.line_fixes.empty()) << edition.name;
  }
}

TEST(SavageJournals, NoOtherEditionsLayerWritesItsSpaces) {
  for (const journal_edition& edition : known_journals()) {
    EXPECT_EQ(edition.layer_spaces,
              &edition == editions_of(treasures_program).front())
        << edition.name;
    EXPECT_TRUE(edition.scanned_layer || !edition.layer_spaces);
  }
}

}  // namespace
}  // namespace amberfolio::host
