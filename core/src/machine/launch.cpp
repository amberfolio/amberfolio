// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/machine/launch.h"

#include <span>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/fingerprint.h"
#include "amberfolio/machine/machine.h"

namespace amberfolio::machine {

loader_result<launched_program> launch_program(
    machine& box, filesystem& fs, const dos_path& program,
    std::span<const char> command_tail) {
  launched_program out;
  const vfs_result<sha256_digest> digest = fingerprint_file(fs, program);
  const edition* known = digest.ok() ? find_edition(digest.value) : nullptr;

  if (known != nullptr && !known->launcher.empty()) {
    const vfs_result<dos_path> batch = canonicalize(
        program.parent(),
        std::span<const char>(known->launcher.data(), known->launcher.size()));
    if (batch.ok() && fs.exists(batch.value)) {
      // First, so that the program is known when the batch file gets to it.
      box.seams().expected(digest.value);
      const loader_error why =
          box.processes().start_batch(box, batch.value, command_tail);
      if (why != loader_error::none) {
        box.seams().clear();
        return {.error = why};
      }
      out.batch = batch.value;
      out.digest = digest.value;
      return {.value = out};
    }
  }

  const loader_result<loaded_program> loaded =
      load_program(box, fs, program, command_tail);
  if (!loaded.ok()) {
    return {.error = loaded.error};
  }
  out.image = loaded.value;
  if (digest.ok()) {
    out.digest = digest.value;
    box.seams().loaded(digest.value, loaded.value.load_segment);
  }
  return {.value = out};
}

}  // namespace amberfolio::machine
