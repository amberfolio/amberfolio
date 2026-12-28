// SPDX-License-Identifier: AGPL-3.0-only
//
// The scene (machine/scene.h) on The Dark Queen of Krynn: the same shapes,
// read out of another program's records.

#pragma once

#include <cstdint>
#include <span>

#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/scene.h"
#include "dark_queen.h"

namespace amberfolio::machine::dark_queen {

/// What `machine::read_scene_in` does for the other programs. `stack` is
/// SS:SP: the aim bar's call is found on the stack while it waits, so it
/// needs no seam to say where, and `aim_kept` is always true.
[[nodiscard]] scene_trouble read_scene(std::span<const std::uint8_t> ram,
                                       std::uint32_t image_base,
                                       far_pointer stack,
                                       const automap_state* kept,
                                       scene& out) noexcept;

}  // namespace amberfolio::machine::dark_queen
