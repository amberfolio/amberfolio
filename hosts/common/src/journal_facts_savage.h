// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of the two Savage Frontier games' journals, a unit a game.
// Private to hosts/common; journal_facts.h is the interface.

#pragma once

#include <array>

#include "amberfolio/host/journal_facts.h"

namespace amberfolio::host::journal_rows {

/// Gateway to the Savage Frontier's journal: sixty-two entries. The Steam
/// release typesets the booklet as text.
extern const std::array<journal_entry_fact, 62> gateway_steam_entries;
extern const std::array<journal_text_page, 10> gateway_steam_pages;

/// Treasures of the Savage Frontier's journal: eighty-three entries. The
/// Steam release is scans with a scanner's text layer.
extern const std::array<journal_entry_fact, 83> treasures_steam_entries;
extern const std::array<journal_text_page, 13> treasures_steam_pages;

}  // namespace amberfolio::host::journal_rows
