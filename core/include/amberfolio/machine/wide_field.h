// SPDX-License-Identifier: AGPL-3.0-only
//
// What is beside the window a program draws of a field it keeps whole: the
// overland's squares and a fight's (#719).
//
// Both are fields of 24-pixel squares of which the screen has room for a
// few, and both are in memory entire: the numbers of the squares, the
// pictures of them, and in a fight the figures and theirs. So the squares
// to the left and right of the window can be drawn as the program would
// draw them, from the same numbers and the same pictures. What is inside
// the window stays the program's own pixels.
//
// Everything is read out of memory as storage, as scene.h's read is, and
// nothing is written.
//
// The facts are `docs/explored-overlay.md` §2's, `docs/hosts.md` §13's and
// this file's own (wide_field.cpp).

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace amberfolio::machine {

class machine;

/// How much is added at each side of a window: two squares, and four
/// pixels of a third.
inline constexpr unsigned field_side_width = 52;
inline constexpr unsigned field_square = 24;
/// The overland's window is five squares by five at (8, 8), a fight's seven
/// by seven.
inline constexpr unsigned overland_window = 5 * field_square;
inline constexpr unsigned fight_window = 7 * field_square;

/// The two strips, `field_side_width` by the window's height each, colour
/// numbers, row-major.
struct field_sides {
  std::span<std::uint8_t> left;
  std::span<std::uint8_t> right;
};

/// Paints the sides of the two windows, and remembers between frames which
/// part of the field the window on the screen shows: the program moves its
/// own numbers before it draws them.
class field_painter {
 public:
  /// The overland's sides. `frame` is the machine's frame, colour numbers,
  /// 320 to a row. False, and nothing painted, when the program is not
  /// showing the travel view or what is in its window is not the squares
  /// its memory says: a picture a script put there, or nothing yet.
  [[nodiscard]] bool overland(const machine& box,
                              std::span<const std::uint8_t> frame,
                              const field_sides& out) noexcept;

  /// A fight's sides, figures and all. False when the program is not in a
  /// fight or its window is not up.
  [[nodiscard]] bool fight(const machine& box,
                           std::span<const std::uint8_t> frame,
                           const field_sides& out) noexcept;

  /// The screen has been something else since.
  void forget() noexcept {}
};

}  // namespace amberfolio::machine
