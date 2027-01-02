// SPDX-License-Identifier: AGPL-3.0-only
//
// The street in the program's memory (#718): where the party stands, what
// walls the squares have, what the walls look like, and the view the
// program itself draws of all that.
//
// Everything is read as storage, the way the scene is (scene.h), and
// nothing is written. Every pointer is checked before it is followed: a
// program between two places has half of each in memory.
//
// The program's own view is drawn here too, by its own rule and from the
// same tables, because that is how one tells what is in its window
// (street_walk.h). It is a set of pictures of walls at four fixed
// distances, laid over one another from far to near, and not a perspective
// (`docs/seams.md` §10).

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/street_view.h"
#include "amberfolio/machine/street_walk.h"

namespace amberfolio::machine {

class machine;

/// The squares round the program's map that a street's grid has besides.
inline constexpr unsigned street_margin = 4;
static_assert(street_margin + 1 >= street_ahead);

/// Where the program's window is on the frame.
inline constexpr unsigned street_window_left = 24;
inline constexpr unsigned street_window_top = 24;

struct street_reading {
  /// The program is on the adventuring screen with a street to draw, and
  /// its numbers are all there.
  bool up{false};
  /// On the street's grid.
  street_place party{};
  /// What a script has put in the view.
  bool figure{false};
  bool picture{false};
};

/// Where things are, now.
[[nodiscard]] street_reading read_party(const machine& box) noexcept;

/// The squares, the walls and the colours. Only to be believed while the
/// window shows what they say.
void read_street(const machine& box, street& out) noexcept;

/// The program's own view from `at`, `street_window_pixels` colour numbers.
void draw_street_window(const machine& box, const street_place& at,
                        std::span<std::uint8_t> out) noexcept;

}  // namespace amberfolio::machine
