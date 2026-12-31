// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal a program brings with it.
//
// Every other journal is a printed one: a document the player holds, read
// once and kept by the host (`journal_store.h`). A program whose author
// wrote its journal too has nothing to ask a player for, and puts the text
// on its own disk: one file, in the directory the program is run from, in
// the format the kept store has (`docs/journal.md`,
// `scripts/journal-store.py` writes one).
//
// The host that has read a journal for the program answers out of that. One
// that has not looks here, through the machine's own filesystem, at each
// question the reader asks. Nothing is kept of it between two questions,
// nothing writes it, and it is no part of what a host keeps for the player:
// it is the program's, and a replay finds it on the disk it ran from.

#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

#include "amberfolio/host/journal_store.h"
#include "amberfolio/machine/machine.h"

namespace amberfolio::host {

/// What the file is called. `AF` is how this project's files on a program's
/// disk begin (`slot_store.h`).
inline constexpr std::string_view carried_journal_filename = "AFJOURN.TXT";

/// The most of it that is read: many times any journal's text, and an end to
/// a file that is something else.
inline constexpr std::size_t carried_journal_max = std::size_t{1} << 20U;

/// The running program's own journal into `store`, replacing what is there.
///
/// Nothing when the disk has no such file, with `store` empty. Otherwise
/// what came of reading it, and `store` empty unless that is
/// `journal_trouble::none`.
[[nodiscard]] std::optional<journal_trouble> read_carried_journal(
    machine::machine& box, journal_store& store);

}  // namespace amberfolio::host
