// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of the three Krynn games' journals, a unit a game. Private to
// hosts/common; journal_facts.h is the interface.
//
// Steam and GOG sell each booklet as a document of their own. The scans,
// and the text layer on every page an item is on, are the same streams at
// other offsets, so a game has one table of boxes, fixes, digests and
// picture rectangles, and each store its offsets. docs/journal.md §3b has
// how they were measured.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/host/journal_facts.h"

namespace amberfolio::host::journal_rows {

/// The one font a scanner's text layer is set in, on every page of the
/// three booklets.
inline constexpr std::array<journal_text_font, 1> krynn_font{
    {{.resource = "OPSUFont0", .ascii = true}}};

/// A drawing on one entry: which page's scan, and which part of it.
struct krynn_drawing {
  std::uint16_t entry{};
  std::uint16_t page{};
  journal_region region{};
};

/// Where one store's document has a page's scan.
struct krynn_stream {
  std::uint16_t page{};
  std::uint64_t offset{};
  std::uint32_t length{};
};

/// `drawings` as pictures of one store's document. Every scan of the
/// three booklets is the one shape. `shaded` is for a booklet whose spine
/// is in the drawings' own paper.
template <std::size_t Drawings, std::size_t Scans>
[[nodiscard]] consteval std::array<journal_fragment, Drawings> on_scans(
    const std::array<krynn_drawing, Drawings>& drawings,
    const std::array<krynn_stream, Scans>& scans, bool shaded = false) {
  std::array<journal_fragment, Drawings> out{};
  for (std::size_t i = 0; i < Drawings; ++i) {
    std::size_t scan = 0;
    while (scans.at(scan).page != drawings.at(i).page) {
      ++scan;
    }
    out.at(i) = {.page = drawings.at(i).page,
                 .offset = scans.at(scan).offset,
                 .length = scans.at(scan).length,
                 .image = {.width = 1650,
                           .height = 1275,
                           .bits_per_component = 8,
                           .components = 3,
                           .filter = journal_filter::dct},
                 .region = drawings.at(i).region,
                 .shaded = shaded};
  }
  return out;
}

/// `items` with each entry's pictures: the run of `art` whose drawings
/// name it.
template <std::size_t Items, std::size_t Drawings>
[[nodiscard]] consteval std::array<journal_entry_fact, Items> with_drawings(
    std::array<journal_entry_fact, Items> items,
    const std::array<krynn_drawing, Drawings>& drawings,
    const std::array<journal_fragment, Drawings>& art) {
  for (journal_entry_fact& item : items) {
    std::size_t first = 0;
    while (first < Drawings && (item.kind != journal_kind::entry ||
                                drawings.at(first).entry != item.number)) {
      ++first;
    }
    std::size_t end = first;
    while (end < Drawings && drawings.at(end).entry == item.number) {
      ++end;
    }
    item.art =
        std::span<const journal_fragment>(art).subspan(first, end - first);
  }
  return items;
}

/// Champions of Krynn's journal: eighty-eight entries and fifty-seven
/// tavern tales.
extern const std::array<journal_entry_fact, 145> champions_steam_entries;
extern const std::array<journal_entry_fact, 145> champions_gog_entries;
extern const std::array<journal_text_page, 12> champions_steam_pages;
extern const std::array<journal_text_page, 12> champions_gog_pages;

/// Death Knights of Krynn's journal: sixty-five entries, 1 to 66 with no
/// thirteenth.
extern const std::array<journal_entry_fact, 65> knights_steam_entries;
extern const std::array<journal_entry_fact, 65> knights_gog_entries;
extern const std::array<journal_text_page, 10> knights_steam_pages;
extern const std::array<journal_text_page, 10> knights_gog_pages;

/// The Dark Queen of Krynn's journal: sixty-seven entries, 1 to 68 with
/// no thirteenth.
extern const std::array<journal_entry_fact, 67> queen_steam_entries;
extern const std::array<journal_entry_fact, 67> queen_gog_entries;
extern const std::array<journal_text_page, 9> queen_steam_pages;
extern const std::array<journal_text_page, 9> queen_gog_pages;

}  // namespace amberfolio::host::journal_rows
