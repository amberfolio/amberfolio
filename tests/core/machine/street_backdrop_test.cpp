// SPDX-License-Identifier: AGPL-3.0-only
//
// What is behind the walls of a street (street_backdrop.h, #722): a picture
// taken apart into a sky that goes round and a ground that lies flat. Every
// picture here is this test's own.

#include "amberfolio/machine/street_backdrop.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include "amberfolio/machine/platform.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

/// Every colour number a grey of its own, so that how far apart two are is
/// how far apart their numbers are.
[[nodiscard]] std::array<rgb, palette_entries> greys() {
  std::array<rgb, palette_entries> out{};
  for (unsigned i = 0; i < out.size(); ++i) {
    const auto level = static_cast<std::uint8_t>(i);
    out[i] = {.red = level, .green = level, .blue = level};
  }
  return out;
}

TEST(StreetBackdrop, ARowIsPlainWhenItIsOneColourFromSideToSide) {
  street_backdrop of;
  EXPECT_TRUE(backdrop_row_is_plain(of, 10));
  of.pixels[(std::size_t{10} * backdrop_rows) + 87] = 1;
  EXPECT_FALSE(backdrop_row_is_plain(of, 10));
  EXPECT_TRUE(backdrop_row_is_plain(of, 9));
  EXPECT_TRUE(backdrop_row_is_plain(of, 11));
}

TEST(StreetBackdrop, APictureIsCutWhereItsEndsAgree) {
  // Ten columns and the first four of them once more, but for a column each
  // row that only one of the two ends has as it should be.
  constexpr unsigned rows = 6;
  constexpr unsigned kept = 10;
  constexpr unsigned overlap = 4;
  constexpr unsigned columns = kept + overlap;
  std::array<std::uint8_t, std::size_t{rows} * columns> picture{};
  const auto wanted = [](unsigned row, unsigned column) {
    return static_cast<std::uint8_t>((row * 10) + (column % kept));
  };
  for (unsigned row = 0; row < rows; ++row) {
    for (unsigned column = 0; column < columns; ++column) {
      picture[(row * columns) + column] = wanted(row, column);
    }
    // The left end is wrong left of the second column, and the right end
    // right of it.
    const std::size_t begin = std::size_t{row} * columns;
    picture[begin] = 200;
    picture[begin + kept + 3] = 250;
  }
  std::array<std::uint8_t, std::size_t{rows} * kept> out{};
  weave(picture, columns, overlap, greys(), out);
  for (unsigned row = 0; row < rows; ++row) {
    for (unsigned column = 0; column < kept; ++column) {
      EXPECT_EQ(out[(row * kept) + column], wanted(row, column))
          << row << ", " << column;
    }
  }
}

TEST(StreetBackdrop, NothingIsWovenThatDoesNotFit) {
  const std::array<std::uint8_t, 40> picture{};
  std::array<std::uint8_t, 40> out{};
  out.fill(7);
  weave(picture, 10, 0, greys(), out);
  weave(picture, 10, 6, greys(), out);
  weave(picture, 10, 2, greys(), std::span(out).first(31));
  weave(picture, 10, 2, std::span<const rgb>{}, out);
  for (const std::uint8_t pixel : out) {
    EXPECT_EQ(pixel, 7);
  }
}

/// A floor of four colours in perspective: one on the left of the middle
/// and one on the right, each darker past the middle of a square.
[[nodiscard]] std::unique_ptr<street_backdrop> a_floor() {
  auto out = std::make_unique<street_backdrop>();
  constexpr double nearest = 80.0 / 88.0;
  for (unsigned row = 0; row < backdrop_horizon; ++row) {
    const double away = nearest * backdrop_horizon / (row + 0.5);
    for (unsigned column = 0; column < backdrop_rows; ++column) {
      const unsigned right = column >= backdrop_rows / 2 ? 100 : 0;
      const unsigned far = away > nearest + 0.25 ? 20 : 0;
      const auto color = static_cast<std::uint8_t>(50 + right + far);
      out->pixels[(std::size_t{backdrop_horizon + row} * backdrop_rows) +
                  column] = color;
      // And the same above, for a ceiling.
      out->pixels[(std::size_t{backdrop_horizon - 1 - row} * backdrop_rows) +
                  column] = color;
    }
  }
  return out;
}

TEST(StreetBackdrop, TheGroundIsPavedWithWhatIsNearest) {
  const auto place = a_floor();
  auto floor = std::make_unique<paving>();
  auto ceiling = std::make_unique<paving>();
  lay_paving(*place, false, greys(), *floor);
  lay_paving(*place, true, greys(), *ceiling);
  EXPECT_EQ(*floor, *ceiling);
  const auto at = [&](unsigned x, unsigned y) {
    return (*floor)[(std::size_t{y} * paving_side) + x];
  };
  // From the south end half a square, the near half of it and then the far
  // one, give or take a row; and the same again, half a square to the side.
  // Between two halves it is cut anywhere in the first twelve rows.
  for (const unsigned y : {13U, 17U, 20U}) {
    EXPECT_EQ(at(30, 87 - y), 50) << y;
    EXPECT_EQ(at(70, 87 - y), 150) << y;
    EXPECT_EQ(at(30, 43 - y), 150) << y;
    EXPECT_EQ(at(70, 43 - y), 50) << y;
  }
  for (const unsigned y : {24U, 30U, 43U}) {
    EXPECT_EQ(at(30, 87 - y), 70) << y;
    EXPECT_EQ(at(70, 87 - y), 170) << y;
    EXPECT_EQ(at(30, 43 - y), 170) << y;
    EXPECT_EQ(at(70, 43 - y), 70) << y;
  }
}

TEST(StreetBackdrop, ACutThatGoesRoundEndsWhereItBegan) {
  // Rows that go round, whose two ends agree in one column that wanders, and
  // comes back to where it was; the right end is two rows further on.
  constexpr unsigned rows = 12;
  constexpr unsigned kept = 20;
  constexpr unsigned overlap = 8;
  constexpr unsigned columns = kept + overlap;
  constexpr unsigned turn = 2;
  constexpr std::array<unsigned, rows> agree{3, 4, 5, 6, 6, 6,
                                             5, 5, 4, 3, 2, 3};
  std::array<std::uint8_t, std::size_t{rows} * columns> picture{};
  for (unsigned row = 0; row < rows; ++row) {
    for (unsigned column = 0; column < columns; ++column) {
      picture[(row * columns) + column] = column < kept ? 10 : 200;
    }
  }
  for (unsigned row = 0; row < rows; ++row) {
    const std::size_t across = std::size_t{(row + turn) % rows} * columns;
    picture[across + kept + agree[row]] = 10;
  }
  std::array<std::uint8_t, std::size_t{rows} * kept> out{};
  weave(picture, columns, overlap, greys(), out, turn);
  for (unsigned row = 0; row < rows; ++row) {
    for (unsigned column = 0; column < kept; ++column) {
      EXPECT_EQ(out[(row * kept) + column], column < agree[row] ? 200 : 10)
          << row << ", " << column;
    }
  }
}

TEST(StreetBackdrop, TheSkyGoesRoundAndEndsWhereItBegins) {
  auto place = std::make_unique<street_backdrop>();
  for (unsigned row = 0; row < backdrop_rows; ++row) {
    for (unsigned column = 0; column < backdrop_rows; ++column) {
      place->pixels[(std::size_t{row} * backdrop_rows) + column] =
          static_cast<std::uint8_t>(row < backdrop_horizon ? row + 1 : 99);
    }
  }
  std::vector<street_color> sky(sky_pixels);
  lay_sky(*place, greys(), std::span(sky).first<sky_pixels>());
  for (std::size_t column = 0; column < sky_columns; ++column) {
    for (std::size_t row = 0; row < backdrop_horizon; ++row) {
      ASSERT_EQ(sky[(column * backdrop_horizon) + row], row + 1)
          << column << ", " << row;
    }
  }
}

TEST(StreetBackdrop, WhatIsInTheSkyIsInOnePlace) {
  auto place = std::make_unique<street_backdrop>();
  sky_mark& sun = place->marks[0];
  sun.middle = sky_quarter;
  sun.top = 5;
  sun.columns = 4;
  sun.rows = 2;
  sun.pixels = {7, 7, 7, 7, 7, wall_see_through, 7, 7};
  // One whose middle is north, so that it is on both sides of where the
  // pictures of the sky begin.
  sky_mark& range = place->marks[1];
  range.columns = 88;
  range.rows = 1;
  range.pixels.fill(9);
  std::vector<street_color> sky(sky_pixels);
  lay_sky(*place, greys(), std::span(sky).first<sky_pixels>());

  const auto at = [&](unsigned column, unsigned row) {
    return sky[(std::size_t{column} * backdrop_horizon) + row];
  };
  // A quarter of the way round from north.
  constexpr unsigned east = 44 + ((sky_columns + 2) / 4);
  for (unsigned column = 0; column < sky_columns; ++column) {
    const bool in = column >= east - 2 && column < east + 2;
    ASSERT_EQ(at(column, 5), in ? 7 : 0) << column;
    ASSERT_EQ(at(column, 6), in && column != east - 1 ? 7 : 0) << column;
    ASSERT_EQ(at(column, 7), 0) << column;
    ASSERT_EQ(at(column, 0), column < 88 ? 9 : 0) << column;
  }
}

}  // namespace
}  // namespace amberfolio::machine
