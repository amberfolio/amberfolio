// SPDX-License-Identifier: AGPL-3.0-only
//
// Calling one of the program's own routines by its entry in the profile
// (program_profile.h), on a program that keeps it in the resident image and
// on one that keeps it in an overlay.

#pragma once

#include <cstdint>
#include <span>

#include "amberfolio/machine/seam.h"

namespace amberfolio::machine {

/// Queue a call of the routine at `entry`, an offset from the image base.
/// `stub_paragraph` is zero for a resident routine, which is called with the
/// image's segment in CS. For an overlaid one, `entry` is its stub entry and
/// `stub_paragraph` the stub's: the call goes through the stub with CS on
/// the stub's record, which is where the overlay manager looks for the
/// module (docs/seams.md §8.4). False when the batch is full.
[[nodiscard]] inline bool call_entry(seam_context& ctx,
                                     std::uint16_t stub_paragraph,
                                     std::uint16_t entry,
                                     std::span<const std::uint16_t> words) {
  return ctx.call_program(
      static_cast<std::uint16_t>((ctx.image_base() >> 4U) + stub_paragraph),
      static_cast<std::uint16_t>(entry - (stub_paragraph << 4U)), words);
}

}  // namespace amberfolio::machine
