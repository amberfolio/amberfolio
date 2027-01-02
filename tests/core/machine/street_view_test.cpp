// SPDX-License-Identifier: AGPL-3.0-only
//
// The 3D view's drawing (street_view.h), on streets and walls of this
// project's own. A picture is never compared with a stored one: where an edge
// falls in a pixel may differ in its last digits with the compiler.

#include "amberfolio/machine/street_view.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <span>
#include <vector>

#include "amberfolio/machine/platform.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr double pi = std::numbers::pi;
constexpr std::uint8_t sky = 1;
constexpr std::uint8_t ground = 2;
/// What a wall one square wide and high measures at this distance.
[[nodiscard]] double size_at(double away) { return street_focal / away; }
/// How far away the wall at the far side of the nth square ahead is, the
/// party's own being the first.
[[nodiscard]] double away_of(unsigned square) {
  return square - 0.5 + street_eye_back;
}

enum side : std::uint8_t { north, east, south, west };

/// Sixteen colours that are well apart.
[[nodiscard]] std::array<rgb, palette_entries> some_colors() {
  std::array<rgb, palette_entries> out{};
  for (unsigned i = 0; i < planar_colors; ++i) {
    const auto light = static_cast<std::uint8_t>(i < 8 ? 120 : 250);
    out[i] = {.red = (i & 1U) != 0 ? light : std::uint8_t{0},
              .green = (i & 2U) != 0 ? light : std::uint8_t{0},
              .blue = (i & 4U) != 0 ? light : std::uint8_t{0}};
  }
  out[8] = {.red = 60, .green = 60, .blue = 60};
  return out;
}

/// A wall with nothing above it, each pixel what `color(x, y)` says.
template <typename Color>
[[nodiscard]] wall_art wall_of(Color color) {
  wall_art out;
  out.pixels.fill(wall_see_through);
  for (unsigned y = 0; y < wall_art_side; ++y) {
    for (unsigned x = 0; x < wall_art_side; ++x) {
      out.pixels[(std::size_t{wall_art_above + y} * wall_art_side) + x] =
          static_cast<street_color>(color(x, y));
    }
  }
  return out;
}
[[nodiscard]] wall_art plain_wall(unsigned color) {
  return wall_of([color](unsigned, unsigned) { return color; });
}
/// Stones of two colours, no two places of it alike.
[[nodiscard]] wall_art rough_wall(unsigned one, unsigned other) {
  return wall_of([=](unsigned x, unsigned y) {
    const unsigned mixed = ((x * 2654435761U) ^ (y * 40503U * 65537U)) >> 13U;
    return (mixed % 7U) < 3U ? one : other;
  });
}

/// Make a row of the backdrop all of one colour.
void backdrop_row(street& place, unsigned row, std::uint8_t color) {
  std::fill_n(place.backdrop.pixels.begin() +
                  static_cast<std::ptrdiff_t>(std::size_t{row} * backdrop_rows),
              backdrop_rows, color);
}

[[nodiscard]] std::unique_ptr<street> open_air() {
  auto out = std::make_unique<street>();
  out->colors = some_colors();
  for (unsigned row = 0; row < backdrop_rows; ++row) {
    backdrop_row(*out, row, row < backdrop_rows / 2 ? sky : ground);
  }
  for (wall_art& wall : out->walls) {
    wall.pixels.fill(wall_see_through);
  }
  return out;
}

[[nodiscard]] street_sight everything() {
  street_sight out{};
  for (auto& row : out) {
    row.fill(1.0F);
  }
  return out;
}

/// How many of the window's pixels one of the program's is: a wide picture's
/// at `--scale 5`.
constexpr unsigned fine_across = 5;
constexpr unsigned fine_down = 6;
constexpr unsigned middle = street_view_height * fine_down / 2;

/// A painter and its picture, with what a test asks of them.
class view {
 public:
  explicit view(const street& place, unsigned across = street_view_wide)
      : painter_(std::make_unique<street_painter>()),
        colors_(place.colors),
        across_(across),
        pixels_(std::size_t{across} * fine_across * street_view_height *
                fine_down) {
    painter_->set_street(place);
  }

  street_painter& painter() { return *painter_; }
  [[nodiscard]] unsigned width() const { return across_ * fine_across; }
  [[nodiscard]] static constexpr unsigned height() {
    return street_view_height * fine_down;
  }

  const std::vector<fine_pixel>& draw(
      const street_eye& eye, const street_sight& sight = everything(),
      std::span<const street_color> figure = {}) {
    painter_->draw(eye, sight, figure,
                   {.across = across_,
                    .columns = width(),
                    .rows = height(),
                    .pixels = pixels_});
    return pixels_;
  }
  [[nodiscard]] fine_pixel at(unsigned x, unsigned y) const {
    return pixels_[(std::size_t{y} * width()) + x];
  }
  /// What one of the colours is, unmixed.
  [[nodiscard]] fine_pixel color(unsigned number) const {
    return pixel_of(light_of(colors_[number]));
  }
  [[nodiscard]] std::size_t count(unsigned number) const {
    return static_cast<std::size_t>(std::ranges::count(pixels_, color(number)));
  }

 private:
  std::unique_ptr<street_painter> painter_;
  std::array<rgb, palette_entries> colors_;
  unsigned across_;
  std::vector<fine_pixel> pixels_;
};

[[nodiscard]] std::array<std::uint8_t, 4> bytes_of(fine_pixel pixel) {
  return std::bit_cast<std::array<std::uint8_t, 4>>(pixel);
}
[[nodiscard]] light light_in(fine_pixel pixel) {
  const auto [red, green, blue, opaque] = bytes_of(pixel);
  return light_of({.red = red, .green = green, .blue = blue});
}
/// The furthest apart two pixels are in any of the three.
[[nodiscard]] double apart(const light& a, const light& b) {
  return static_cast<double>(
      std::max({std::abs(a.red - b.red), std::abs(a.green - b.green),
                std::abs(a.blue - b.blue)}));
}

// -- light -----------------------------------------------------------------

TEST(StreetView, AColorThatIsAllThereIsIsThatColor) {
  for (unsigned value = 0; value < 256; ++value) {
    const auto byte = static_cast<std::uint8_t>(value);
    const rgb color{.red = byte,
                    .green = static_cast<std::uint8_t>(255 - byte),
                    .blue = 77};
    EXPECT_EQ(
        bytes_of(pixel_of(light_of(color))),
        (std::array<std::uint8_t, 4>{color.red, color.green, color.blue, 255}));
  }
}

TEST(StreetView, HalfTheLightOfWhiteIsNotHalfItsNumber) {
  light half = light_of({.red = 255, .green = 255, .blue = 255});
  half.red /= 2;
  half.green /= 2;
  half.blue /= 2;
  EXPECT_EQ(bytes_of(pixel_of(half)),
            (std::array<std::uint8_t, 4>{188, 188, 188, 255}));
}

// -- the picture -----------------------------------------------------------

TEST(StreetView, OpenAirIsTheBackdropsRowsAboutTheMiddle) {
  auto place = open_air();
  backdrop_row(*place, 0, 3);
  backdrop_row(*place, 43, 4);
  backdrop_row(*place, 44, 5);
  backdrop_row(*place, 87, 6);
  for (const unsigned across : {street_view_narrow, street_view_wide}) {
    view seen{*place, across};
    seen.draw(street_eye_at(10, 10, 2));
    for (unsigned y = 0; y < seen.height(); ++y) {
      const int row = std::clamp(static_cast<int>(y / fine_down) - 16, 0, 87);
      const unsigned wanted =
          place->backdrop.pixels[static_cast<std::size_t>(row) * backdrop_rows];
      for (unsigned x = 0; x < seen.width(); ++x) {
        ASSERT_EQ(seen.at(x, y), seen.color(wanted)) << x << ", " << y;
      }
    }
  }
}

// -- a sky and a ground that are pictures -----------------------------------

/// Cobbles of two colours on the ground, no two places of them alike, under
/// a plain sky.
[[nodiscard]] std::unique_ptr<street> cobbles() {
  auto out = open_air();
  for (unsigned row = backdrop_horizon; row < backdrop_rows; ++row) {
    for (unsigned column = 0; column < backdrop_rows; ++column) {
      const unsigned mixed =
          ((column * 2654435761U) ^ (row * 40503U * 65537U)) >> 13U;
      out->backdrop.pixels[(std::size_t{row} * backdrop_rows) + column] =
          (mixed % 7U) < 3U ? 9 : 2;
    }
  }
  return out;
}
/// How many pixels of two pictures are not the same, give or take a little,
/// in these rows.
[[nodiscard]] std::size_t unlike(const std::vector<fine_pixel>& a,
                                 const std::vector<fine_pixel>& b,
                                 std::size_t from, std::size_t end) {
  std::size_t out = 0;
  for (std::size_t i = from; i < end; ++i) {
    out += apart(light_in(a[i]), light_in(b[i])) > 0.05 ? 1U : 0U;
  }
  return out;
}

TEST(StreetView, EverySquareOfTheGroundIsPavedAlike) {
  const auto place = cobbles();
  view seen{*place};
  const auto here = seen.draw(street_eye_at(12, 12, 2));
  const std::size_t half = std::size_t{middle} * seen.width();
  const auto next = seen.draw(street_eye_at(13, 12, 2));
  EXPECT_EQ(unlike(here, next, 0, here.size()), 0U);
  // And between the two it goes by.
  street_eye between = street_eye_at(12, 12, 2);
  between.x += 0.5;
  const auto moving = seen.draw(between);
  EXPECT_EQ(unlike(here, moving, 0, half), 0U);
  EXPECT_GT(unlike(here, moving, half, here.size()), here.size() / 10);
}

TEST(StreetView, TheGroundStaysUnderTheWallsThatStandOnIt) {
  // A line across the ground a quarter of a square before a wall: as far
  // below the horizon as a thing there is, from wherever it is seen.
  auto place = open_air();
  backdrop_row(*place, 78, 9);
  // Something for the picture not to be plain rows.
  place->backdrop.pixels[(std::size_t{60} * backdrop_rows) + 44] = 3;
  place->walls[3] = plain_wall(4);
  place->sides[10][12][north] = 3;
  view seen{*place};
  for (const double step : {0.0, 0.3, 0.7, 1.0}) {
    street_eye eye = street_eye_at(12, 12, 0);
    eye.y -= step;
    (void)seen.draw(eye);
    const unsigned column = seen.width() / 2;
    const auto row_of = [&](unsigned from, fine_pixel color, bool is) {
      while (from < seen.height() && (seen.at(column, from) == color) != is) {
        ++from;
      }
      return from;
    };
    // The ground between the two is plain, and the line may be thinner than
    // a pixel.
    const unsigned foot = row_of(middle, seen.color(4), false) + 1;
    const unsigned first = row_of(foot, seen.color(ground), false);
    const unsigned last = row_of(first, seen.color(ground), true);
    ASSERT_LT(last, seen.height());
    const double away = 2.5 + 0.44 - step;
    EXPECT_NEAR(((first + last) / 2.0) - middle,
                (foot - middle) * away / (away - 0.25), 4.0)
        << step;
  }
}

TEST(StreetView, FarOffTheGroundIsTheMeanOfItsColours) {
  const auto place = cobbles();
  view seen{*place};
  const auto& picture = seen.draw(street_eye_at(12, 12, 0));
  const auto mean_of_rows = [&](unsigned from, unsigned end) {
    light sum{};
    for (std::size_t i = std::size_t{from} * seen.width();
         i < std::size_t{end} * seen.width(); ++i) {
      const light one = light_in(picture[i]);
      sum.red += one.red;
      sum.green += one.green;
      sum.blue += one.blue;
    }
    const auto all = static_cast<float>((end - from) * seen.width());
    sum.red /= all;
    sum.green /= all;
    sum.blue /= all;
    return sum;
  };
  const light far = mean_of_rows(middle + 1, middle + 4);
  const light near = mean_of_rows(seen.height() - 150, seen.height());
  EXPECT_LT(apart(far, near), 0.05);
  // And hardly one pixel of it is unlike the next.
  const std::size_t row = std::size_t{middle + 2} * seen.width();
  for (std::size_t x = 1; x < seen.width(); ++x) {
    ASSERT_LT(apart(light_in(picture[row + x]), light_in(picture[row + x - 1])),
              0.05)
        << x;
  }
}

TEST(StreetView, ACeilingIsTheGroundTheOtherWayUp) {
  auto place = cobbles();
  place->backdrop.roofed = true;
  for (unsigned row = 0; row < backdrop_horizon; ++row) {
    for (unsigned column = 0; column < backdrop_rows; ++column) {
      place->backdrop.pixels[(std::size_t{row} * backdrop_rows) + column] =
          place->backdrop
              .pixels[(std::size_t{backdrop_rows - 1 - row} * backdrop_rows) +
                      column];
    }
  }
  view seen{*place};
  street_eye eye = street_eye_at(12, 12, 4);
  eye.angle += 0.3;
  const auto& picture = seen.draw(eye);
  for (unsigned y = 0; y < middle; ++y) {
    for (unsigned x = 0; x < seen.width(); ++x) {
      const light upper = light_in(seen.at(x, y));
      const light lower = light_in(seen.at(x, seen.height() - 1 - y));
      ASSERT_LT(apart(upper, lower), 0.02) << x << ", " << y;
    }
  }
  EXPECT_GT(
      unlike(picture, std::vector<fine_pixel>(picture.size(), seen.color(sky)),
             0, picture.size() / 2),
      picture.size() / 4);
}

TEST(StreetView, TheSkyTurnsWithThePartyAndComesNoNearer) {
  // A tower of a cloud due north, on a sky of one colour.
  auto place = open_air();
  sky_mark& cloud = place->backdrop.marks[0];
  cloud.columns = 8;
  cloud.rows = 40;
  cloud.pixels.fill(7);
  view seen{*place};
  const auto column_of_it = [&](const street_eye& eye) {
    seen.draw(eye);
    for (unsigned x = 0; x < seen.width(); ++x) {
      if (seen.at(x, 30) == seen.color(7)) {
        return static_cast<int>(x);
      }
    }
    return -1;
  };
  street_eye eye = street_eye_at(12, 12, 0);
  const int ahead = column_of_it(eye);
  // Eight columns of it, where a quarter turn is as many as the program's
  // view has and the middle is the middle.
  EXPECT_NEAR(ahead, (seen.width() / 2.0) - (4 * 1.36 * fine_across), 3.0);
  eye.y -= 1.0;
  EXPECT_EQ(column_of_it(eye), ahead);
  eye.angle = 0.4;
  EXPECT_LT(column_of_it(eye), ahead - 100);
  eye.angle = -0.4;
  EXPECT_GT(column_of_it(eye), ahead + 100);
  EXPECT_EQ(column_of_it(street_eye_at(12, 12, 4)), -1);
  // All the rows of it are above the horizon, and it is all in sight.
  EXPECT_EQ(seen.count(7), 0U);
  seen.draw(street_eye_at(12, 12, 0));
  for (unsigned x = 0; x < seen.width(); ++x) {
    EXPECT_EQ(seen.at(x, middle + 1), seen.color(ground));
  }
}

TEST(StreetView, TheHorizonsOwnRowsStayLinesAcrossTheView) {
  auto place = cobbles();
  place->backdrop.pixels[5] = 3;
  backdrop_row(*place, 42, 4);
  backdrop_row(*place, 43, 4);
  backdrop_row(*place, 44, 5);
  backdrop_row(*place, 45, 5);
  view seen{*place};
  for (const double angle : {0.0, 0.5, 2.0}) {
    street_eye eye = street_eye_at(12, 12, 0);
    eye.angle = angle;
    seen.draw(eye);
    for (unsigned x = 0; x < seen.width(); ++x) {
      ASSERT_EQ(seen.at(x, middle - (2 * fine_down) - 1), seen.color(sky));
      for (unsigned y = 0; y < 2 * fine_down; ++y) {
        ASSERT_EQ(seen.at(x, middle - 1 - y), seen.color(4));
        ASSERT_EQ(seen.at(x, middle + y), seen.color(5));
      }
    }
  }
}

TEST(StreetView, AWallIsTheSameInFrontOfWhateverIsBehindIt) {
  auto plain = open_air();
  auto paved = cobbles();
  for (street* place : {plain.get(), paved.get()}) {
    place->walls[3] = rough_wall(4, 12);
    place->sides[12][13][east] = 3;
  }
  view one{*plain};
  view other{*paved};
  one.draw(street_eye_at(12, 12, 2));
  other.draw(street_eye_at(12, 12, 2));
  // All but the rows its edges run through.
  std::size_t of_it = 0;
  for (unsigned y = 0; y < one.height(); ++y) {
    for (unsigned x = 0; x < one.width(); ++x) {
      const fine_pixel pixel = one.at(x, y);
      if (pixel == one.color(4) || pixel == one.color(12)) {
        ++of_it;
        ASSERT_EQ(other.at(x, y), pixel) << x << ", " << y;
      }
    }
  }
  EXPECT_GT(of_it, 10000U);
}

// -- walls ------------------------------------------------------------------

TEST(StreetView, AWallAheadOfAPartyAtRestIsTheSizePerspectiveSays) {
  // White on black, so that the light there is says how much of it is wall,
  // down to the parts of a pixel.
  constexpr unsigned wall = 9;
  for (unsigned square = 1; square <= 5; ++square) {
    for (unsigned facing = 0; facing < 8; facing += 2) {
      auto place = open_air();
      place->backdrop.pixels.fill(0);
      place->colors[wall] = {.red = 255, .green = 255, .blue = 255};
      place->walls[3] = plain_wall(wall);
      const int ahead = static_cast<int>(square) - 1;
      const int x = 12 + (facing == 2 ? ahead : facing == 6 ? -ahead : 0);
      const int y = 12 + (facing == 4 ? ahead : facing == 0 ? -ahead : 0);
      place->sides[static_cast<unsigned>(y)][static_cast<unsigned>(x)]
                  [facing / 2] = 3;
      view seen{*place};
      double area = 0;
      for (const fine_pixel pixel : seen.draw(street_eye_at(12, 12, facing))) {
        area += static_cast<double>(light_in(pixel).red);
      }
      const double size = size_at(away_of(square));
      EXPECT_NEAR(area / (size * size * fine_across * fine_down), 1.0, 0.002)
          << square << " squares ahead, facing " << facing;
      EXPECT_EQ(seen.at(seen.width() / 2, middle), seen.color(wall));
    }
  }
}

TEST(StreetView, APixelInsideOneBlockOfAWallIsThatBlocksColorAndNoOther) {
  // This is what sharp means: a colour is mixed where an edge is, and there
  // only. The wall is as near as one ahead gets, two squares off and five.
  auto place = open_air();
  place->walls[1] = rough_wall(9, 12);
  for (const unsigned square : {1U, 2U, 5U}) {
    place->sides = {};
    place->sides[13 - square][12][north] = 1;
    view seen{*place};
    seen.draw(street_eye_at(12, 12, 0));
    const double size = size_at(away_of(square));
    const auto block = [size](double at, double fine, double all) {
      return (((at / fine) - (all / 2)) / size + 0.5) * wall_art_side;
    };
    std::size_t whole = 0;
    std::size_t on_wall = 0;
    for (unsigned y = 0; y < seen.height(); ++y) {
      const double top = block(y, fine_down, street_view_height);
      const double foot = block(y + 1, fine_down, street_view_height);
      for (unsigned x = 0; x < seen.width(); ++x) {
        const double left = block(x, fine_across, street_view_wide);
        const double right = block(x + 1, fine_across, street_view_wide);
        if (top < 0 || left < 0 || foot > wall_art_side ||
            right > wall_art_side) {
          continue;
        }
        ++on_wall;
        constexpr double hair = 1e-6;
        const auto row = static_cast<std::size_t>(top + hair);
        const auto column = static_cast<std::size_t>(left + hair);
        if (foot - hair > static_cast<double>(row + 1) ||
            right - hair > static_cast<double>(column + 1)) {
          continue;
        }
        ++whole;
        ASSERT_EQ(
            seen.at(x, y),
            seen.color(
                place->walls[1]
                    .pixels[((wall_art_above + row) * wall_art_side) + column]))
            << square << " ahead at " << x << ", " << y;
      }
    }
    // And most of a near wall is such pixels.
    if (square == 1) {
      EXPECT_GT(whole * 4, on_wall * 3);
    }
  }
}

/// The nearest wall on a line from the eye, found the long way round: every
/// wall there is, as a line between two corners, against the line of sight.
struct crossing {
  unsigned color{};
  double away{1e9};
  /// How close the line comes to an end of any wall, in squares.
  double doubt{1e9};
};
[[nodiscard]] crossing nearest_wall(const street& place, const street_eye& eye,
                                    double aside) {
  const double turn = eye.angle + std::atan(aside);
  const double dx = std::sin(turn);
  const double dy = -std::cos(turn);
  // The corners of a square's sides, left to right for who is inside it.
  constexpr std::array<std::array<double, 4>, 4> corners{
      {{0, 0, 1, 0}, {1, 0, 1, 1}, {1, 1, 0, 1}, {0, 1, 0, 0}}};
  crossing out;
  for (unsigned y = 0; y < street_side; ++y) {
    for (unsigned x = 0; x < street_side; ++x) {
      for (unsigned s = 0; s < 4; ++s) {
        const unsigned kind = place.sides[y][x][s];
        if (kind == 0) {
          continue;
        }
        const double ax = x + corners[s][0] - eye.x;
        const double ay = y + corners[s][1] - eye.y;
        const double bx = x + corners[s][2] - eye.x;
        const double by = y + corners[s][3] - eye.y;
        // Which side of the line of sight each corner is on. From inside,
        // the left corner is to the left.
        const double left = (ax * dy) - (ay * dx);
        const double right = (dx * by) - (dy * bx);
        const double far = ((ax * by) - (ay * bx)) / (left + right);
        if (left + right <= 0 || far <= 0) {
          continue;
        }
        out.doubt = std::min({out.doubt, std::abs(left), std::abs(right)});
        const double away = far * std::cos(std::atan(aside));
        if (left > 0 && right > 0 && away < out.away) {
          out.away = away;
          out.color = place.walls[kind].pixels.back();
        }
      }
    }
  }
  return out;
}

/// A room of six squares by five with a pillar in it, each wall its own.
[[nodiscard]] std::unique_ptr<street> room() {
  auto place = open_air();
  unsigned kind = 0;
  const auto next = [&kind] {
    return static_cast<std::uint8_t>(1 + (kind++ % 9));
  };
  for (unsigned i = 1; i < 10; ++i) {
    place->walls[i] = plain_wall(i + 4);
  }
  for (unsigned x = 9; x < 15; ++x) {
    place->sides[10][x][north] = next();
    place->sides[14][x][south] = next();
  }
  for (unsigned y = 10; y < 15; ++y) {
    place->sides[y][9][west] = next();
    place->sides[y][14][east] = next();
  }
  place->sides[11][12][south] = next();
  place->sides[13][12][north] = next();
  place->sides[12][11][east] = next();
  place->sides[12][13][west] = next();
  return place;
}

TEST(StreetView, EveryPixelIsWhatItCoversWorkedOutAnotherWay) {
  // Each pixel cut into columns, and each of those looked along on its own:
  // how much of it is the wall it meets, and how much is open.
  constexpr unsigned cuts = 8;
  const auto place = room();
  for (const unsigned across : {street_view_narrow, street_view_wide}) {
    view seen{*place, across};
    for (unsigned pose = 0; pose < 8; ++pose) {
      const street_eye eye{.x = 9.3 + (0.61 * (pose % 4)),
                           .y = 10.21 + (1.57 * (pose % 3)),
                           .angle = pose * 0.823};
      seen.draw(eye);
      for (unsigned x = 0; x < seen.width(); x += 13) {
        std::array<crossing, cuts> walls{};
        for (unsigned i = 0; i < cuts; ++i) {
          const double column = x + ((i + 0.5) / cuts);
          walls[i] = nearest_wall(
              *place, eye,
              ((column / fine_across) - (across / 2.0)) / street_focal);
        }
        for (unsigned y = 0; y < seen.height(); ++y) {
          light wanted{};
          for (const crossing& wall : walls) {
            const double half = street_focal * fine_down / 2.0 / wall.away;
            const double covered =
                std::clamp(std::min(y + 1.0, middle + half) -
                               std::max(static_cast<double>(y), middle - half),
                           0.0, 1.0);
            const light in = light_of(place->colors[wall.color]);
            const light out =
                light_of(place->colors[y < middle ? sky : ground]);
            const auto mix = [covered](double a, double b) {
              return static_cast<float>(((covered * a) + ((1 - covered) * b)) /
                                        cuts);
            };
            wanted.red +=
                mix(static_cast<double>(in.red), static_cast<double>(out.red));
            wanted.green += mix(static_cast<double>(in.green),
                                static_cast<double>(out.green));
            wanted.blue += mix(static_cast<double>(in.blue),
                               static_cast<double>(out.blue));
          }
          // Two eighths of a pixel are the oracle's own doubt, where an edge
          // runs between two of its cuts.
          ASSERT_LT(apart(light_in(seen.at(x, y)), wanted), 0.26)
              << "pose " << pose << " at " << x << ", " << y;
        }
      }
    }
  }
}

TEST(StreetView, NothingJumps) {
  // A lane between rough walls and the smallest of steps along it: no pixel
  // is suddenly another colour, which is what crawling lines are made of.
  auto place = open_air();
  place->walls[1] = rough_wall(0, 15);
  for (unsigned y = 0; y < street_side; ++y) {
    place->sides[y][12][west] = 1;
    place->sides[y][12][east] = 1;
  }
  place->sides[9][12][north] = 1;
  view seen{*place};
  constexpr double step = 1e-5;
  for (unsigned pose = 0; pose < 3; ++pose) {
    const street_eye eye{
        .x = 12.5, .y = 12.9 - (0.26 * pose), .angle = 0.19 * pose};
    const std::vector<fine_pixel> before = seen.draw(eye);
    const auto& now =
        seen.draw({.x = eye.x, .y = eye.y - step, .angle = eye.angle + step});
    double most = 0;
    for (std::size_t i = 0; i < now.size(); ++i) {
      most = std::max(most, apart(light_in(before[i]), light_in(now[i])));
    }
    EXPECT_LT(most, 0.15) << pose;
  }
}

TEST(StreetView, AWallTooFarOffForItsBlocksIsTheirMixtureAndNotAFewOfThem) {
  // Stripes a block wide, black and white, seen at a slant until dozens of
  // them share a pixel: the light of it is half of white's all the same.
  auto place = open_air();
  place->colors[15] = {.red = 255, .green = 255, .blue = 255};
  place->walls[1] =
      wall_of([](unsigned x, unsigned) { return (x % 2) != 0 ? 15U : 0U; });
  for (unsigned y = 0; y < street_side; ++y) {
    place->sides[y][12][west] = 1;
  }
  view seen{*place};
  seen.draw({.x = 12.03, .y = 23.0, .angle = 0.0});
  for (unsigned x = (seen.width() / 2) - 12; x < (seen.width() / 2) - 2; ++x) {
    EXPECT_NEAR(light_in(seen.at(x, middle)).red, 0.5, 0.1) << x;
  }
}

TEST(StreetView, ASeeThroughPixelShowsWhatIsBehindIt) {
  auto place = open_air();
  // A wall with its right half missing, and a whole one a square behind.
  place->walls[1] = wall_of(
      [](unsigned x, unsigned) { return x < 28 ? 9U : wall_see_through; });
  place->walls[2] = plain_wall(12);
  place->sides[12][12][north] = 1;
  view seen{*place};
  seen.draw(street_eye_at(12, 12, 0));
  const unsigned x = seen.width() / 2;
  EXPECT_EQ(seen.at(x - 50, middle), seen.color(9));
  EXPECT_EQ(seen.at(x + 50, middle), seen.color(ground));
  EXPECT_EQ(seen.at(x + 50, middle - 1), seen.color(sky));

  place->sides[11][12][north] = 2;
  seen.painter().set_street(*place);
  seen.draw(street_eye_at(12, 12, 0));
  EXPECT_EQ(seen.at(x - 50, middle), seen.color(9));
  EXPECT_EQ(seen.at(x + 50, middle), seen.color(12));
  EXPECT_EQ(seen.at(x + 150, middle), seen.color(ground));
}

TEST(StreetView, WhatIsAboveAWallReachesASeventhOfItHigher) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  std::ranges::fill_n(place->walls[1].pixels.begin(),
                      std::ptrdiff_t{wall_art_above} * wall_art_side,
                      std::uint8_t{12});
  for (unsigned square = 1; square <= 5; ++square) {
    place->sides = {};
    place->sides[13 - square][12][north] = 1;
    view seen{*place};
    seen.draw(street_eye_at(12, 12, 0));
    const double size = size_at(away_of(square)) * fine_down;
    const auto part = [size](unsigned y) {
      return (static_cast<double>(y) - middle + (size / 2)) / size;
    };
    const auto of = [](double down, unsigned y) {
      return down < -1.0 / 7 || down >= 1 ? (y < middle ? sky : ground)
             : down < 0                   ? 12U
                                          : 9U;
    };
    for (unsigned y = 0; y < seen.height(); ++y) {
      const unsigned wanted = of(part(y), y);
      if (of(part(y + 1) - 1e-9, y) == wanted) {
        EXPECT_EQ(seen.at(seen.width() / 2, y), seen.color(wanted))
            << square << " ahead, row " << y;
      }
    }
  }
}

// -- sight -----------------------------------------------------------------

TEST(StreetView, ASquareIsShownAsFarAsItIsInSight) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  place->sides[12][12][north] = 1;
  view seen{*place};
  const light wall = light_of(place->colors[9]);
  const light open = light_of(place->colors[ground]);
  street_sight sight{};
  for (unsigned tenths = 0; tenths <= 10; ++tenths) {
    const float shown = static_cast<float>(tenths) / 10.0F;
    sight[13][13] = shown;
    seen.draw(street_eye_at(12, 12, 0), sight);
    const light wanted{
        .red = (wall.red * shown) + (open.red * (1 - shown)),
        .green = (wall.green * shown) + (open.green * (1 - shown)),
        .blue = (wall.blue * shown) + (open.blue * (1 - shown))};
    EXPECT_LT(apart(light_in(seen.at(seen.width() / 2, middle)), wanted), 0.01)
        << tenths;
  }
}

TEST(StreetView, AWallThatIsHalfInSightHidesOnlyHalfOfWhatIsBehindIt) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  place->walls[2] = plain_wall(12);
  place->sides[12][12][north] = 1;
  place->sides[11][12][north] = 2;
  view seen{*place};
  street_sight sight = everything();
  sight[13][13] = 0.5F;
  seen.draw(street_eye_at(12, 12, 0), sight);
  const light front = light_of(place->colors[9]);
  const light behind = light_of(place->colors[12]);
  const light wanted{.red = (front.red + behind.red) / 2,
                     .green = (front.green + behind.green) / 2,
                     .blue = (front.blue + behind.blue) / 2};
  EXPECT_LT(apart(light_in(seen.at(seen.width() / 2, middle)), wanted), 0.01);
}

TEST(StreetView, APartySeesAsManySquaresEachWay) {
  const street_sight sight = street_sight_at(4, 19, 5);
  for (unsigned y = 0; y < street_side; ++y) {
    for (unsigned x = 0; x < street_side; ++x) {
      const bool near = x <= 8 && y >= 15;
      EXPECT_EQ(sight[y + 1][x + 1], near ? 1.0F : 0.0F) << x << ", " << y;
    }
  }
}

// -- where the eye may be --------------------------------------------------

TEST(StreetView, TheEyeMayGoThroughAWall) {
  auto place = open_air();
  place->walls[1] = rough_wall(9, 12);
  place->sides[12][12][north] = 1;
  view seen{*place};
  for (const double gap : {0.3, 1e-3, 1e-9, 1e-17, 0.0}) {
    seen.draw({.x = 12.5, .y = 12.0 + gap, .angle = 0.0});
    EXPECT_EQ(seen.count(sky) + seen.count(ground), 0U) << gap;
  }
  seen.draw({.x = 12.5, .y = 12.0 - 1e-9, .angle = 0.0});
  EXPECT_EQ(seen.count(9) + seen.count(12), 0U);
}

TEST(StreetView, TheEyeMayLookExactlyAlongAWallItIsIn) {
  auto place = open_air();
  place->walls[1] = rough_wall(9, 9);
  for (unsigned y = 0; y < street_side; ++y) {
    place->sides[y][12][west] = 1;
    place->sides[y][11][east] = 1;
  }
  view seen{*place};
  // No light in the sky, in the ground or on the wall is this blue.
  for (const double aside : {0.0, 1e-17, -1e-17, 1e-12, -1e-12}) {
    for (unsigned i = 0; i < 5; ++i) {
      const auto& pixels =
          seen.draw({.x = 12.0, .y = 12.0 - (0.25 * i), .angle = aside});
      EXPECT_TRUE(std::ranges::all_of(pixels, [](fine_pixel pixel) {
        return bytes_of(pixel)[2] == 0 && bytes_of(pixel)[3] == 255;
      }));
    }
  }
}

TEST(StreetView, FromOutsideTheGridItsNearSquaresAreSeenFromWithin) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  place->walls[2] = plain_wall(12);
  place->sides[12][0][east] = 1;
  // The side of it that faces the eye belongs to nobody outside.
  place->sides[12][0][west] = 2;
  view seen{*place};
  seen.draw({.x = -2.0, .y = 12.5, .angle = pi / 2});
  EXPECT_EQ(seen.at(seen.width() / 2, middle), seen.color(9));
  EXPECT_EQ(seen.count(12), 0U);
  for (const double turn : {0.0, 1.0, 3.0, 4.5}) {
    seen.draw({.x = -9.5, .y = 40.0, .angle = turn});
    seen.draw({.x = 1000.0, .y = -1000.0, .angle = turn});
    EXPECT_EQ(seen.count(sky), seen.count(ground)) << turn;
  }
}

TEST(StreetView, APartyInACornerOfTheGridSeesItsWalls) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  constexpr unsigned last = street_side - 1;
  for (unsigned i = 0; i < street_side; ++i) {
    place->sides[0][i][north] = 1;
    place->sides[last][i][south] = 1;
    place->sides[i][0][west] = 1;
    place->sides[i][last][east] = 1;
  }
  view seen{*place};
  for (const auto& [x, y, facing] :
       std::vector<std::array<unsigned, 3>>{{0, 0, 0},
                                            {0, 0, 6},
                                            {last, 0, 0},
                                            {last, 0, 2},
                                            {0, last, 4},
                                            {last, last, 2},
                                            {last, last, 4}}) {
    seen.draw(street_eye_at(x, y, facing), street_sight_at(x, y, 5));
    EXPECT_EQ(seen.at(seen.width() / 2, middle), seen.color(9))
        << x << ", " << y << " " << facing;
  }
}

// -- somebody in the street ------------------------------------------------

TEST(StreetView, AFigureStandsInTheMiddleOverTheWholeHeight) {
  constexpr unsigned side = street_figure_side;
  std::vector<street_color> figure(std::size_t{side} * side, wall_see_through);
  for (unsigned y = 0; y < side; ++y) {
    for (unsigned x = 22; x < 66; ++x) {
      figure[(std::size_t{y} * side) + x] = y < side / 2 ? 9 : 12;
    }
  }
  const auto place = open_air();
  for (const unsigned across : {street_view_narrow, street_view_wide}) {
    view seen{*place, across};
    seen.draw(street_eye_at(12, 12, 0), everything(), figure);
    // Half of it is body: a quarter of its width to each side of the middle.
    const unsigned half = street_view_height * fine_across / 4;
    const unsigned x = seen.width() / 2;
    for (unsigned y = 0; y < seen.height(); ++y) {
      const unsigned body = y < middle ? 9 : 12;
      const unsigned open = y < middle ? sky : ground;
      ASSERT_EQ(seen.at(x - half, y), seen.color(body));
      ASSERT_EQ(seen.at(x + half - 1, y), seen.color(body));
      ASSERT_EQ(seen.at(x - half - 1, y), seen.color(open));
      ASSERT_EQ(seen.at(x + half, y), seen.color(open));
    }
  }
}

// -- what is drawn into ----------------------------------------------------

TEST(StreetView, AnySizeOfWindowWillDoAndNothingIsDrawnPastIt) {
  const auto place = room();
  const auto painter = std::make_unique<street_painter>();
  painter->set_street(*place);
  constexpr fine_pixel untouched = 0x01020304;
  for (const auto& [columns, rows] : std::vector<std::array<unsigned, 2>>{
           {224, 120}, {373, 241}, {17, 300}}) {
    const std::size_t size = std::size_t{columns} * rows;
    std::vector<fine_pixel> out(size + 1, untouched);
    const auto draw = [&](unsigned high, std::span<fine_pixel> into) {
      painter->draw(street_eye_at(11, 13, 2), everything(), {},
                    {.across = street_view_wide,
                     .columns = columns,
                     .rows = high,
                     .pixels = into});
    };
    draw(rows, std::span{out}.first(size - 1));
    EXPECT_EQ(std::ranges::count(out, untouched), size + 1)
        << "too little room";
    draw(street_most_rows + 1, out);
    EXPECT_EQ(std::ranges::count(out, untouched), size + 1) << "too tall";
    draw(rows, out);
    EXPECT_EQ(std::ranges::count(out, untouched), 1);
    EXPECT_EQ(out.back(), untouched);
  }
}

TEST(StreetView, APictureOwesNothingToTheOneBeforeIt) {
  const auto place = room();
  const street_eye eye{.x = 10.4, .y = 11.7, .angle = 1.1};
  view fresh{*place};
  view used{*place};
  for (unsigned i = 0; i < 4; ++i) {
    used.draw({.x = 11.0 + (0.3 * i), .y = 13.1, .angle = 0.4 * i});
  }
  EXPECT_EQ(used.draw(eye), fresh.draw(eye));
}

TEST(StreetView, AWallThatChangedIsDrawnAsItIsNow) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  place->sides[12][12][north] = 1;
  view seen{*place};
  seen.draw(street_eye_at(12, 12, 0));
  EXPECT_EQ(seen.at(seen.width() / 2, middle), seen.color(9));
  place->walls[1] = plain_wall(12);
  seen.painter().set_street(*place);
  seen.draw(street_eye_at(12, 12, 0));
  EXPECT_EQ(seen.at(seen.width() / 2, middle), seen.color(12));
  place->colors[12] = {.red = 12, .green = 34, .blue = 56};
  seen.painter().set_street(*place);
  seen.draw(street_eye_at(12, 12, 0));
  EXPECT_EQ(bytes_of(seen.at(seen.width() / 2, middle)),
            (std::array<std::uint8_t, 4>{12, 34, 56, 255}));
}

}  // namespace
}  // namespace amberfolio::machine
