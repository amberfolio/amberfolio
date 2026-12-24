// SPDX-License-Identifier: AGPL-3.0-only
//
// Pools of Darkness' Steam journal's rows, in a unit of their own for the
// content guard's 256 KiB cap, as journal_facts_secret_gog.h's are. Private
// to hosts/common; journal_facts.h is the interface.

#pragma once

#include <array>

#include "amberfolio/host/journal_facts.h"

namespace amberfolio::host::journal_rows {

/// The pages its entries are on, and the fonts they are set in.
extern const std::array<journal_text_page, 11> pools_steam_pages;

/// Its ninety-nine entries: 1 to 100, without 13.
extern const std::array<journal_entry_fact, 99> pools_steam_entries;

}  // namespace amberfolio::host::journal_rows
