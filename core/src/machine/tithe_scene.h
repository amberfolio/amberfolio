// SPDX-License-Identifier: AGPL-3.0-only
//
// Where the party is on The Candle Tithe, for `read_scene` (scene.h):
// scene.cpp's facts are the programs' that are one engine, and this is
// another.
//
// It says the square, the way and what is around it while the party is
// exploring. A fight of this program's is on a small field with a list of
// figures of its own, which is no part of the scene's combat, and every
// screen but exploring is `elsewhere`.

#pragma once

#include <cstdint>
#include <span>

#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/scene.h"

namespace amberfolio::machine::tithe {

/// `ram` is conventional memory and `image` where the program begins in it.
/// `kept` is the explored map, or null.
[[nodiscard]] scene_trouble read_scene(std::span<const std::uint8_t> ram,
                                       std::uint32_t image,
                                       const automap_state* kept,
                                       scene& out) noexcept;

/// Whether the program is in a fight.
[[nodiscard]] bool is_fighting(std::span<const std::uint8_t> ram,
                               std::uint32_t image) noexcept;

}  // namespace amberfolio::machine::tithe
