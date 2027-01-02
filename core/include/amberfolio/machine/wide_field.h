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
// The window is also the check: the same squares are drawn for it as for
// what is beside it, and the sides are only as good as that drawing agrees
// with what is on the screen.
//
// Everything is read out of memory as storage, as scene.h's read is, and
// nothing is written.
//
// The facts are `docs/explored-overlay.md` §2's, `docs/hosts.md` §13's and
// this file's own (wide_field.cpp).

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace amberfolio::machine {

class machine;

/// How much is added at each side of a window: two squares, and four
/// pixels of a third. That is the widest picture's (presentation.h), and what
/// is painted whatever the width of the one it is for.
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
  void forget() noexcept;

 private:
  enum class screen : std::uint8_t { none, overland, fight };

  /// The wider window and the three squares each side of it that the strips
  /// are cut from.
  static constexpr unsigned canvas_width =
      fight_window + (2 * 3 * field_square);
  using canvas =
      std::array<std::uint8_t, std::size_t{canvas_width} * fight_window>;
  using strip =
      std::array<std::uint8_t, std::size_t{field_side_width} * fight_window>;

  /// Keep what `drawn_` has beside the window, and the window it is beside,
  /// and hand it out.
  void paint(screen which, std::span<const std::uint8_t> frame,
             const field_sides& out) noexcept;
  /// The sides as they were last painted.
  void repeat(const field_sides& out) const noexcept;
  /// The program's numbers are not those of a field: the sides stay while
  /// the window is still the one they were painted beside.
  [[nodiscard]] bool repeat_if_unmoved(screen which,
                                       std::span<const std::uint8_t> frame,
                                       const field_sides& out) noexcept;

  /// The field as memory has it now, and in a fight the same again with the
  /// marker on every figure's squares. They are here and not on the stack,
  /// which a wasm build has little of.
  canvas drawn_{};
  canvas marked_{};

  /// The sides last painted, and the window of the screen they were
  /// painted beside, `fight_window` to a row.
  screen kept_{screen::none};
  std::array<std::uint8_t, std::size_t{fight_window} * fight_window> window_{};
  strip left_{};
  strip right_{};
  /// The overland party's square in that window, whose icon is animated.
  int party_{};
  /// A fight's square at that window's corner.
  int x_{};
  int y_{};
  /// How many frames the sides have been repeated over a window that
  /// disagrees.
  unsigned waited_{};
};

}  // namespace amberfolio::machine
