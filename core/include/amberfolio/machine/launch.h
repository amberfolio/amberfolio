// SPDX-License-Identifier: AGPL-3.0-only
//
// Starting a game, however its copy starts it.
//
// The first three games are a program: loader.h places it and it runs.
// Pools of Darkness is a batch file that gets to its program by way of
// four others (process.h). A host names the *program* either way, because
// the program is what the seams, the recordings and the edition table know
// a copy by, and this decides which of the two starts it.

#pragma once

#include <span>

#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/vfs.h"
#include "amberfolio/sha256.h"

namespace amberfolio::machine {

class machine;
struct edition;

struct launched_program {
  /// Where the program is and how it was entered. All zero when a batch
  /// file is what started: the program has no place yet, and
  /// `seam_engine::image_segment()` says it when it does.
  loaded_program image{};
  /// The batch file that was started instead, or the root.
  dos_path batch{};
  /// The program's fingerprint: its file's own, whatever it was treated as.
  sha256_digest digest{};

  [[nodiscard]] bool by_batch() const noexcept { return !batch.is_root(); }
};

/// Start `program` off `fs`, the way its edition is started (edition.h's
/// `launcher`): by the batch file beside it when the copy is one of those
/// and has it, and by itself otherwise. `box` reads the same disk through
/// its own filesystem, which has to be set.
///
/// The seam engine is told what the program is, so every seam can be
/// chosen when this returns. On a failure nothing has been started.
///
/// `treat_as` is for a program still being written, whose fingerprint is
/// another at every build and so names no edition. With it the program is
/// started as that edition is, and everything that is looked up by
/// fingerprint (the seams, the fixes, the speed, the sound card, the save
/// layer) is that edition's. The addresses in those tables are facts about a
/// binary, and nothing here checks that this is one they are true of: a host
/// offers it to a developer and says loudly that it was asked for, and no
/// recording is made of such a run (`seam_engine::stands_in()`, replay.h).
/// Null, the default, is the rule without exception: a program is what its
/// own bytes hash to.
[[nodiscard]] loader_result<launched_program> launch_program(
    machine& box, filesystem& fs, const dos_path& program,
    std::span<const char> command_tail = {}, const edition* treat_as = nullptr);

}  // namespace amberfolio::machine
