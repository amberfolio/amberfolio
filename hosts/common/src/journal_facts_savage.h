// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of the two Savage Frontier games' journals, a unit a game.
// Private to hosts/common; journal_facts.h is the interface.

#pragma once

#include <array>

#include "amberfolio/host/journal_facts.h"

namespace amberfolio::host::journal_rows {

/// Gateway to the Savage Frontier's journal: sixty-two entries. The Steam
/// release typesets the booklet as text, and the GOG release's is the
/// booklet scanned.
extern const std::array<journal_entry_fact, 62> gateway_steam_entries;
extern const std::array<journal_text_page, 10> gateway_steam_pages;
extern const std::array<journal_entry_fact, 62> gateway_gog_entries;
extern const std::array<journal_line_fix, 201> gateway_gog_line_fixes;

/// Treasures of the Savage Frontier's journal: eighty-three entries. The
/// Steam release is scans with a scanner's text layer, and the GOG release's
/// is the same booklet scanned small, with none.
extern const std::array<journal_entry_fact, 83> treasures_steam_entries;
extern const std::array<journal_text_page, 13> treasures_steam_pages;
extern const std::array<journal_entry_fact, 83> treasures_gog_entries;
extern const std::array<journal_line_fix, 2606> treasures_gog_line_fixes;

}  // namespace amberfolio::host::journal_rows
