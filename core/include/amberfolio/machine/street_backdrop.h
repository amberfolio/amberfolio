// SPDX-License-Identifier: AGPL-3.0-only
//
// What is behind the walls of a street (street_view.h): the sky, or a
// ceiling, and the ground.
//
// The program paints them as one picture of 88 pixels by 88, the same one
// whichever way the party looks, with a mountain range or the sun in it
// where there is one that way. That is a picture of a place from one spot.
// A view that turns and steps needs the place itself, so it is taken apart:
//
//   * **The ground is laid on the ground.** A picture of it in perspective
//     has the nearest square in its lowest rows, large; those are turned
//     back into what one square looks like from straight above, and every
//     square is paved with it. A ceiling is the same, the other way up.
//   * **The sky goes round.** It is as far away as anything gets, so it
//     turns with the party and does not come nearer.
//
// A picture ends at its edges and a place does not. Where a picture meets
// itself the two ends are laid over one another a little way, and cut along
// the line where they differ least (`weave`), so that no edge and no mirror
// image shows.
//
// Rows that are one colour from side to side just above and below the
// horizon are the program's drawing of the horizon itself, and stay lines
// there, as rows of plain sky and ground do everywhere.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/platform.h"

namespace amberfolio::machine {

/// One of the program's colour numbers, or nothing at all.
using street_color = std::uint16_t;
inline constexpr street_color wall_see_through = palette_entries;

/// The program's own view is this many pixels a side, and the horizon is
/// above this row of it.
inline constexpr unsigned backdrop_rows = 88;
inline constexpr unsigned backdrop_horizon = 44;

/// Something in the sky that is in one place there.
struct sky_mark {
  /// Where its middle is, going round eastward from north: 88 to a quarter
  /// turn, which is how the program's pixels count it.
  std::uint16_t middle{};
  /// Its upper edge, as a row of the backdrop.
  std::uint8_t top{};
  /// Nothing when there are none.
  std::uint8_t columns{};
  std::uint8_t rows{};
  /// Row-major, `columns` to a row.
  std::array<street_color, std::size_t{backdrop_rows} * 24> pixels{};

  friend bool operator==(const sky_mark&, const sky_mark&) = default;
};
inline constexpr unsigned sky_quarter = 88;

struct street_backdrop {
  /// Row-major, without what is in the sky only some ways.
  std::array<std::uint8_t, std::size_t{backdrop_rows} * backdrop_rows> pixels{};
  /// Whether there is a ceiling above the horizon, and not the sky.
  bool roofed{false};
  std::array<sky_mark, 2> marks{};

  friend bool operator==(const street_backdrop&,
                         const street_backdrop&) = default;
};

/// Where one row of a picture is a line from side to side.
[[nodiscard]] bool backdrop_row_is_plain(const street_backdrop& of,
                                         unsigned row) noexcept;

/// Lay a picture's right end over its left end, `overlap` of its columns, and
/// cut between the two where they differ least. `out` is the picture less
/// those columns, and goes on into itself. Both row-major. With a `turn` it
/// goes on into itself that many rows further on, and the last row's cut is
/// beside the first's, for a picture whose rows go round.
void weave(std::span<const std::uint8_t> picture, unsigned columns,
           unsigned overlap, std::span<const rgb> colors,
           std::span<std::uint8_t> out, unsigned turn = 0) noexcept;

/// A square of the ground from straight above, north at the top.
inline constexpr unsigned paving_side = 88;
using paving = std::array<std::uint8_t, std::size_t{paving_side} * paving_side>;

/// The ground in the backdrop as a square of paving, or what is above the
/// horizon as a square of ceiling. It is two courses of the nearest half a
/// square, the second half a square to the side of the first.
void lay_paving(const street_backdrop& of, bool ceiling,
                std::span<const rgb> colors, paving& out) noexcept;

/// The sky, all the way round: columns from north eastward, each
/// `backdrop_horizon` colours from the top down. North is the middle of the
/// `sky_north`th of them.
inline constexpr unsigned sky_columns = 370;
inline constexpr double sky_north = 44.0;
inline constexpr std::size_t sky_pixels =
    std::size_t{sky_columns} * backdrop_horizon;
void lay_sky(const street_backdrop& of, std::span<const rgb> colors,
             std::span<street_color, sky_pixels> out) noexcept;

}  // namespace amberfolio::machine
