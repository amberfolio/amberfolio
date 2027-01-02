// SPDX-License-Identifier: AGPL-3.0-only
//
// The two seams about the picture (seam.h, "A seam about the picture"):
// `smooth-view` (#718) and `widescreen` (#719).
//
// Here are only their rows. They have no points, so the engine never acts
// for either: presentation.h asks whether they are on, and makes the
// picture a host shows out of the machine's frame and its memory, which it
// reads and never writes.

#include <array>
#include <string_view>

#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "seam_builtin.h"

namespace amberfolio::machine {
namespace {

/// The programs whose screens this build knows how to widen and whose 3D
/// view it knows how to draw.
constexpr std::array<std::string_view, 1> view_binaries{
    pool_of_radiance.fingerprint};

constexpr seam_definition smooth_view_definition{
    .id = smooth_view_id,
    .about = "the 3D view fills its panel, and turns and steps smoothly",
    .fingerprints = view_binaries,
    .points = {},
    .view = true,
    .starts_on = true,
    .schema = seam_schema_version};

constexpr seam_definition widescreen_definition{
    .id = widescreen_id,
    .about = "a 16:9 picture, with more of a fight and of the overland",
    .fingerprints = view_binaries,
    .points = {},
    .view = true,
    .starts_on = true,
    .schema = seam_schema_version};

}  // namespace

const seam_definition& smooth_view_seam() noexcept {
  return smooth_view_definition;
}

const seam_definition& widescreen_seam() noexcept {
  return widescreen_definition;
}

}  // namespace amberfolio::machine
