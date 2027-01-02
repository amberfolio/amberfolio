// SPDX-License-Identifier: AGPL-3.0-only
//
// street_backdrop.h has the design.

#include "amberfolio/machine/street_backdrop.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>

#include "amberfolio/machine/platform.h"

namespace amberfolio::machine {
namespace {

/// The widest and the highest a woven picture gets.
constexpr unsigned most_overlap = 16;
constexpr unsigned most_rows = backdrop_rows;

/// How much of the ends of a picture is laid over itself: about a seventh.
constexpr unsigned paving_overlap = 12;
constexpr unsigned sky_overlap = 14;
/// How often the picture of the sky is there on the way round. Five of it
/// are as wide, for how high they are, as it was painted.
constexpr unsigned sky_repeats = 5;
static_assert(sky_columns == sky_repeats * (backdrop_rows - sky_overlap));

/// How far ahead of the eye the lowest row of the backdrop is taken to be,
/// in squares: where a wall 88 pixels wide and high stands, as high as the
/// view. Half a square of paving is from there on, and the other half is the
/// same once more: the rows used are the nearest, which have the most in them.
constexpr double nearest = 80.0 / 88.0;

[[nodiscard]] int difference(const rgb& a, const rgb& b) noexcept {
  const auto part = [](int one, int other) {
    return (one - other) * (one - other);
  };
  return part(a.red, b.red) + part(a.green, b.green) + part(a.blue, b.blue);
}

}  // namespace

bool backdrop_row_is_plain(const street_backdrop& of, unsigned row) noexcept {
  const auto pixels = std::span(of.pixels).subspan(
      std::size_t{row} * backdrop_rows, backdrop_rows);
  return std::ranges::all_of(
      pixels, [&](std::uint8_t pixel) { return pixel == pixels.front(); });
}

void weave(std::span<const std::uint8_t> picture, unsigned columns,
           unsigned overlap, std::span<const rgb> colors,
           std::span<std::uint8_t> out, unsigned turn) noexcept {
  const auto rows = static_cast<unsigned>(picture.size() / columns);
  const unsigned kept = columns - overlap;
  if (overlap == 0 || overlap > most_overlap || overlap > kept || rows == 0 ||
      rows > most_rows || out.size() < std::size_t{rows} * kept ||
      colors.size() < palette_entries) {
    return;
  }
  const auto left = [&](unsigned row, unsigned column) -> std::uint8_t {
    return picture[(std::size_t{row} * columns) + column];
  };
  const auto right = [&](unsigned row, unsigned column) -> std::uint8_t {
    return left((row + turn) % rows, kept + column);
  };
  // How much a cut that ends here costs, from the top row down; it moves a
  // column a row at the most. One that goes round is looked for from each of
  // the columns it may begin in, which it has to come back to.
  constexpr int unreachable = std::numeric_limits<int>::max() / 2;
  std::array<std::array<int, most_overlap>, most_rows> cost{};
  const auto best = [&](unsigned row, unsigned column) {
    unsigned from = column;
    for (const unsigned other : {column - 1U, column + 1U}) {
      if (other < overlap && cost[row][other] < cost[row][from]) {
        from = other;
      }
    }
    return from;
  };
  std::array<unsigned, most_rows> cuts{};
  int least = unreachable;
  for (unsigned begin = 0; begin < (turn == 0 ? 1U : overlap); ++begin) {
    for (unsigned row = 0; row < rows; ++row) {
      for (unsigned column = 0; column < overlap; ++column) {
        const int before =
            row != 0 ? cost[row - 1][best(row - 1, column)]
                     : (turn == 0 || column == begin ? 0 : unreachable);
        cost[row][column] = std::min(
            unreachable, before + difference(colors[left(row, column)],
                                             colors[right(row, column)]));
      }
    }
    unsigned cut = begin;
    if (turn != 0) {
      cut = best(rows - 1, begin);
    } else {
      const auto ends = std::span(cost[rows - 1]).first(overlap);
      cut =
          static_cast<unsigned>(std::ranges::min_element(ends) - ends.begin());
    }
    if (cost[rows - 1][cut] >= least) {
      continue;
    }
    least = cost[rows - 1][cut];
    for (unsigned row = rows; row-- > 0;) {
      cuts[row] = cut;
      cut = row == 0 ? cut : best(row - 1, cut);
    }
  }
  for (unsigned row = 0; row < rows; ++row) {
    for (unsigned column = 0; column < kept; ++column) {
      out[(std::size_t{row} * kept) + column] =
          column < cuts[row] ? right(row, column) : left(row, column);
    }
  }
}

void lay_paving(const street_backdrop& of, bool ceiling,
                std::span<const rgb> colors, paving& out) noexcept {
  constexpr unsigned wide = paving_side + paving_overlap;
  constexpr unsigned half_side = paving_side / 2;
  constexpr unsigned deep = half_side + paving_overlap;
  constexpr int last = backdrop_horizon - 1;
  constexpr double half = backdrop_horizon;
  // The nearest half a square, and as much again as is laid over itself.
  std::array<std::uint8_t, std::size_t{wide} * deep> flat{};
  for (unsigned y = 0; y < deep; ++y) {
    const double away = nearest + ((y + 0.5) / paving_side);
    // What is this far away is as many rows from the horizon as it is
    // columns to the side of the middle, half a square off.
    const double off = half * nearest / away;
    const int down = std::min(static_cast<int>(off), last);
    const auto row = static_cast<std::size_t>(
        ceiling ? last - down : int{backdrop_horizon} + down);
    for (unsigned x = 0; x < wide; ++x) {
      const double aside = ((2.0 * (x + 0.5)) / wide) - 1.0;
      const int column = std::clamp(static_cast<int>(half + (aside * off)), 0,
                                    int{backdrop_rows} - 1);
      flat[(std::size_t{y} * wide) + x] =
          of.pixels[(row * backdrop_rows) + static_cast<std::size_t>(column)];
    }
  }
  std::array<std::uint8_t, std::size_t{paving_side} * deep> across{};
  weave(flat, wide, paving_overlap, colors, across);
  // A column of it to a row, and then the next half behind it, which is half
  // a square to the side.
  std::array<std::uint8_t, std::size_t{paving_side} * deep> turned{};
  for (std::size_t x = 0; x < paving_side; ++x) {
    for (std::size_t y = 0; y < deep; ++y) {
      turned[(x * deep) + y] = across[(y * paving_side) + x];
    }
  }
  std::array<std::uint8_t, std::size_t{paving_side} * half_side> course{};
  weave(turned, deep, paving_overlap, colors, course, half_side);
  for (std::size_t y = 0; y < paving_side; ++y) {
    // Away from the party is north, as the picture was painted.
    const std::size_t along = paving_side - 1 - y;
    const std::size_t aside = along < half_side ? 0 : half_side;
    for (std::size_t x = 0; x < paving_side; ++x) {
      out[(y * paving_side) + x] =
          course[(((x + aside) % paving_side) * half_side) +
                 (along % half_side)];
    }
  }
}

void lay_sky(const street_backdrop& of, std::span<const rgb> colors,
             std::span<street_color, sky_pixels> out) noexcept {
  constexpr unsigned kept = backdrop_rows - sky_overlap;
  std::array<std::uint8_t, std::size_t{kept} * backdrop_horizon> one{};
  weave(
      std::span(of.pixels).first(std::size_t{backdrop_horizon} * backdrop_rows),
      backdrop_rows, sky_overlap, colors, one);
  for (std::size_t column = 0; column < sky_columns; ++column) {
    for (std::size_t row = 0; row < backdrop_horizon; ++row) {
      out[(column * backdrop_horizon) + row] =
          one[(row * kept) + (column % kept)];
    }
  }
  for (const sky_mark& mark : of.marks) {
    if (std::size_t{mark.columns} * mark.rows > mark.pixels.size()) {
      continue;
    }
    constexpr unsigned around = 4 * sky_quarter;
    const unsigned middle =
        static_cast<unsigned>(sky_north) +
        ((((2U * mark.middle * sky_columns) / around) + 1U) / 2U);
    const unsigned left = middle + sky_columns - (mark.columns / 2U);
    for (unsigned row = 0; row < mark.rows && mark.top + row < backdrop_horizon;
         ++row) {
      for (unsigned column = 0; column < mark.columns; ++column) {
        const street_color pixel =
            mark.pixels[(std::size_t{row} * mark.columns) + column];
        if (pixel < wall_see_through) {
          out[(std::size_t{(left + column) % sky_columns} * backdrop_horizon) +
              mark.top + row] = pixel;
        }
      }
    }
  }
}

}  // namespace amberfolio::machine
