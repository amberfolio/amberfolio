// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of Pools of Darkness' GOG journal, in a unit of their own for
// the content guard's 256 KiB cap, as journal_facts_secret_gog.h's are.
// Private to hosts/common; journal_facts.h is the interface.

#pragma once

#include <array>

#include "amberfolio/host/journal_facts.h"

namespace amberfolio::host::journal_rows {

/// Pools of Darkness' GOG journal, its ninety-nine entries (#692):
/// journal_facts_pools_gog.cpp has how they were measured.
extern const std::array<journal_entry_fact, 99> pools_gog_entries;

}  // namespace amberfolio::host::journal_rows
