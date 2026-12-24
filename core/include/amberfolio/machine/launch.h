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

struct launched_program {
  /// Where the program is and how it was entered. All zero when a batch
  /// file is what started: the program has no place yet, and
  /// `seam_engine::image_segment()` says it when it does.
  loaded_program image{};
  /// The batch file that was started instead, or the root.
  dos_path batch{};
  /// The program's fingerprint.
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
[[nodiscard]] loader_result<launched_program> launch_program(
    machine& box, filesystem& fs, const dos_path& program,
    std::span<const char> command_tail = {});

}  // namespace amberfolio::machine
