// SPDX-License-Identifier: AGPL-3.0-only
//
// The 3D view's drawing (street_view.h) and the smaller drawings of a wall
// it is made from (wall_levels.h), on streets and walls of this project's
// own. A picture is never compared with a stored one: where a pixel falls on
// the line between two it may go either way with the compiler.

#include "amberfolio/machine/street_view.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <numbers>
#include <set>
#include <span>
#include <vector>

#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/wall_levels.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr double pi = std::numbers::pi;
constexpr std::uint8_t sky = 1;
constexpr std::uint8_t ground = 2;
constexpr unsigned middle = street_view_height / 2;
/// What a wall one square wide and high measures at this distance.
[[nodiscard]] double size_at(double away) { return street_focal / away; }
/// How far away the wall at the far side of the nth square ahead is, the
/// party's own being the first.
[[nodiscard]] double away_of(unsigned square) {
  return square - 0.5 + street_eye_back;
}

enum side : std::uint8_t { north, east, south, west };

/// Sixteen colours that are well apart.
[[nodiscard]] std::array<rgb, planar_colors> some_colors() {
  std::array<rgb, planar_colors> out{};
  for (unsigned i = 0; i < out.size(); ++i) {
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
          static_cast<std::uint8_t>(color(x, y));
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

using drawing = std::vector<std::uint8_t>;

/// `wall`'s small drawing, without the rows above it.
[[nodiscard]] drawing small_drawing(const wall_art& wall, unsigned rows,
                                    unsigned columns) {
  static const auto levels = std::make_unique<wall_levels>();
  drawing out(std::size_t{rows} * columns);
  levels->make({.pixels = wall.pixels.data() +
                          (std::size_t{wall_art_above} * wall_art_side),
                .rows = wall_art_side,
                .columns = wall_art_side,
                .stride = wall_art_side},
               some_colors(),
               {.pixels = out.data(),
                .rows = rows,
                .columns = columns,
                .stride = columns});
  return out;
}

[[nodiscard]] std::unique_ptr<street> open_air() {
  auto out = std::make_unique<street>();
  out->colors = some_colors();
  for (unsigned row = 0; row < backdrop_rows; ++row) {
    out->backdrop[row] = row < backdrop_rows / 2 ? sky : ground;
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

/// A painter and its picture, with what a test asks of them.
class view {
 public:
  explicit view(const street& place, unsigned width = street_view_wide)
      : painter_(std::make_unique<street_painter>()),
        width_(width),
        pixels_(std::size_t{width} * street_view_height) {
    painter_->set_street(place);
  }

  street_painter& painter() { return *painter_; }
  [[nodiscard]] unsigned width() const { return width_; }

  const std::vector<std::uint8_t>& draw(
      const street_eye& eye, double hold = 0.0,
      const street_sight& sight = everything()) {
    painter_->draw(eye, sight, width_, hold, pixels_);
    return pixels_;
  }
  [[nodiscard]] unsigned at(unsigned x, unsigned y) const {
    return pixels_[(std::size_t{y} * width_) + x];
  }
  [[nodiscard]] std::size_t count(unsigned color) const {
    return static_cast<std::size_t>(std::ranges::count(pixels_, color));
  }
  /// Make every drawing there is to make.
  void prepare() {
    while (painter_->prepare(4000)) {
    }
  }

 private:
  std::unique_ptr<street_painter> painter_;
  unsigned width_;
  std::vector<std::uint8_t> pixels_;
};

/// How many pixel centres in a row of `all` are within `half` of its middle.
[[nodiscard]] std::size_t centres_within(double half, unsigned all) {
  std::size_t count = 0;
  for (unsigned i = 0; i < all; ++i) {
    count += std::abs(i + 0.5 - (all / 2.0)) < half ? 1 : 0;
  }
  return count;
}

// -- the picture -----------------------------------------------------------

TEST(StreetView, OpenAirIsTheBackdropsRowsAboutTheMiddle) {
  auto place = open_air();
  place->backdrop[0] = 3;
  place->backdrop[43] = 4;
  place->backdrop[44] = 5;
  place->backdrop[87] = 6;
  for (const unsigned width : {street_view_narrow, street_view_wide}) {
    view seen{*place, width};
    seen.draw(street_eye_at(10, 10, 2));
    for (unsigned y = 0; y < street_view_height; ++y) {
      const int row = std::clamp(static_cast<int>(y) - 16, 0, 87);
      for (unsigned x = 0; x < width; ++x) {
        ASSERT_EQ(seen.at(x, y), place->backdrop[static_cast<unsigned>(row)]);
      }
    }
  }
}

TEST(StreetView, AWallAheadOfAPartyAtRestIsTheSizePerspectiveSays) {
  constexpr unsigned wall = 9;
  for (unsigned square = 1; square <= 5; ++square) {
    for (unsigned facing = 0; facing < 8; facing += 2) {
      auto place = open_air();
      place->walls[3] = plain_wall(wall);
      const int ahead = static_cast<int>(square) - 1;
      const int x = 12 + (facing == 2 ? ahead : facing == 6 ? -ahead : 0);
      const int y = 12 + (facing == 4 ? ahead : facing == 0 ? -ahead : 0);
      place->sides[static_cast<unsigned>(y)][static_cast<unsigned>(x)]
                  [facing / 2] = 3;
      for (const unsigned width : {street_view_narrow, street_view_wide}) {
        view seen{*place, width};
        seen.draw(street_eye_at(12, 12, facing));
        const double half = size_at(away_of(square)) / 2;
        EXPECT_EQ(seen.count(wall),
                  centres_within(half, width) *
                      centres_within(half, street_view_height))
            << square << " squares ahead, facing " << facing;
        EXPECT_EQ(seen.at(width / 2, middle), wall);
      }
    }
  }
}

TEST(StreetView, AWallAheadOfAPartyAtRestIsDrawnPixelForPixel) {
  // A wall two squares ahead is a little over 41 pixels wide, and has a
  // drawing of 41: from its corner on, one pixel of it to one of the
  // picture's.
  auto place = open_air();
  place->walls[1] = rough_wall(9, 12);
  place->sides[11][12][north] = 1;
  ASSERT_EQ(static_cast<unsigned>(size_at(away_of(2))), 41U);
  view seen{*place};
  seen.draw(street_eye_at(12, 12, 0));
  const drawing small = small_drawing(place->walls[1], 41, 41);
  constexpr unsigned left = (street_view_wide / 2) - 21;
  constexpr unsigned top = middle - 21;
  for (unsigned y = 0; y < 20; ++y) {
    for (unsigned x = 0; x < 20; ++x) {
      ASSERT_EQ(seen.at(left + x, top + y), small[(std::size_t{y} * 41) + x])
          << x << ", " << y;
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

TEST(StreetView, TheProjectionAgreesWithOneWorkedOutAnotherWay) {
  auto place = open_air();
  // A room of six squares by five with a pillar in it, each wall its own.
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

  for (const unsigned width : {street_view_narrow, street_view_wide}) {
    view seen{*place, width};
    for (unsigned pose = 0; pose < 24; ++pose) {
      const street_eye eye{.x = 9.3 + (0.61 * (pose % 4)),
                           .y = 10.21 + (0.77 * (pose % 6)),
                           .angle = pose * 0.823};
      seen.draw(eye);
      for (unsigned x = 0; x < width; ++x) {
        const crossing wall =
            nearest_wall(*place, eye, (x + 0.5 - (width / 2.0)) / 80.0);
        if (wall.doubt < 1e-6) {
          continue;
        }
        for (unsigned y = 0; y < street_view_height; ++y) {
          const double off = std::abs(y + 0.5 - middle) - (40.0 / wall.away);
          if (std::abs(off) > 1e-6) {
            const unsigned open = y < middle ? sky : ground;
            ASSERT_EQ(seen.at(x, y), off < 0 ? wall.color : open)
                << "pose " << pose << " at " << x << ", " << y;
          }
        }
      }
    }
  }
}

TEST(StreetView, EveryColorDrawnIsAWallsTheSkysOrTheGrounds) {
  auto place = open_air();
  place->walls[1] = rough_wall(5, 9);
  place->walls[2] = rough_wall(12, 9);
  for (unsigned i = 4; i < 20; ++i) {
    place->sides[i][11][west] = 1;
    place->sides[i][13][east] = 2;
  }
  view seen{*place};
  const std::set<unsigned> may{sky, ground, 5, 9, 12};
  for (unsigned i = 0; i < 20; ++i) {
    const auto& pixels = seen.draw(
        {.x = 11.2 + (0.13 * i), .y = 12.0 - (0.1 * i), .angle = 0.2 * i}, 0.3);
    for (const std::uint8_t pixel : pixels) {
      ASSERT_TRUE(may.contains(pixel)) << unsigned{pixel};
    }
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
  EXPECT_EQ(seen.at(112 - 10, middle), 9U);
  EXPECT_EQ(seen.at(112 + 10, middle), ground);
  EXPECT_EQ(seen.at(112 + 10, middle - 1), sky);

  place->sides[11][12][north] = 2;
  seen.painter().set_street(*place);
  seen.draw(street_eye_at(12, 12, 0));
  EXPECT_EQ(seen.at(112 - 10, middle), 9U);
  EXPECT_EQ(seen.at(112 + 10, middle), 12U);
  EXPECT_EQ(seen.at(112 + 30, middle), ground);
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
    const double size = size_at(away_of(square));
    for (unsigned y = 0; y < street_view_height; ++y) {
      const double from_top = (y + 0.5 - middle + (size / 2)) / size;
      const unsigned wanted = from_top < -1.0 / 7 || from_top >= 1
                                  ? (y < middle ? sky : ground)
                              : from_top < 0 ? 12
                                             : 9;
      EXPECT_EQ(seen.at(112, y), wanted) << square << " ahead, row " << y;
    }
  }
}

// -- sight -----------------------------------------------------------------

TEST(StreetView, ASquareIsShownAsFarAsItIsInSight) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  place->sides[12][12][north] = 1;
  view seen{*place};
  const street_eye eye = street_eye_at(12, 12, 0);

  // Sixteen rows and columns of it, all of them wall when all of it shows.
  const auto shown = [&seen] {
    unsigned count = 0;
    for (unsigned y = 52; y < 68; ++y) {
      for (unsigned x = 104; x < 120; ++x) {
        count += seen.at(x, y) == 9 ? 1 : 0;
      }
    }
    return count;
  };
  street_sight sight{};
  for (unsigned sixteenths = 0; sixteenths <= 16; ++sixteenths) {
    sight[13][13] = static_cast<float>(sixteenths) / 16.0F;
    seen.draw(eye, 0.0, sight);
    EXPECT_EQ(shown(), sixteenths * 16) << sixteenths;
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
  seen.draw(street_eye_at(12, 12, 0), 0.0, sight);
  unsigned front = 0;
  unsigned behind = 0;
  for (unsigned y = 52; y < 68; ++y) {
    for (unsigned x = 104; x < 120; ++x) {
      front += seen.at(x, y) == 9 ? 1 : 0;
      behind += seen.at(x, y) == 12 ? 1 : 0;
    }
  }
  EXPECT_EQ(front, 128U);
  EXPECT_EQ(behind, 128U);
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
  seen.draw(street_eye_at(12, 12, 0));
  for (const double gap : {0.3, 1e-3, 1e-9, 1e-17, 0.0}) {
    seen.draw({.x = 12.5, .y = 12.0 + gap, .angle = 0.0}, 0.3);
    EXPECT_EQ(seen.count(sky) + seen.count(ground), 0U) << gap;
  }
  seen.draw({.x = 12.5, .y = 12.0 - 1e-9, .angle = 0.0}, 0.3);
  EXPECT_EQ(seen.count(9) + seen.count(12), 0U);
}

TEST(StreetView, TheEyeMayLookExactlyAlongAWallItIsIn) {
  auto place = open_air();
  place->walls[1] = rough_wall(9, 12);
  for (unsigned y = 0; y < street_side; ++y) {
    place->sides[y][12][west] = 1;
    place->sides[y][11][east] = 1;
  }
  view seen{*place};
  for (const double aside : {0.0, 1e-17, -1e-17, 1e-12, -1e-12}) {
    for (unsigned i = 0; i < 5; ++i) {
      const auto& pixels =
          seen.draw({.x = 12.0, .y = 12.0 - (0.25 * i), .angle = aside}, 0.3);
      EXPECT_TRUE(std::ranges::all_of(pixels, [](std::uint8_t pixel) {
        return pixel == sky || pixel == ground || pixel == 9 || pixel == 12;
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
  EXPECT_EQ(seen.at(112, middle), 9U);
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
    seen.draw(street_eye_at(x, y, facing), 0.0, street_sight_at(x, y, 5));
    EXPECT_EQ(seen.at(112, middle), 9U) << x << ", " << y << " " << facing;
  }
}

// -- holding a colour ------------------------------------------------------

/// A lane between rough walls, and an eye going up it by this many steps of
/// a hundredth of a square.
[[nodiscard]] std::unique_ptr<street> rough_lane() {
  auto place = open_air();
  place->walls[1] = rough_wall(9, 12);
  for (unsigned y = 0; y < street_side; ++y) {
    place->sides[y][12][west] = 1;
    place->sides[y][12][east] = 1;
  }
  place->sides[9][12][north] = 1;
  return place;
}
[[nodiscard]] street_eye up_the_lane(unsigned steps) {
  return {.x = 12.5, .y = 13.0 - (0.01 * steps), .angle = 0.0};
}

TEST(StreetView, HeldColorsChangeLessFromPictureToPicture) {
  // Going up to a wall a hundredth of a square at a time, so that most of
  // what changes is which of its pixels are drawn and not where it is.
  auto place = open_air();
  place->walls[1] = rough_wall(9, 12);
  place->sides[9][12][north] = 1;
  const auto changes = [&place](double hold) {
    view seen{*place};
    std::size_t count = 0;
    std::vector<std::uint8_t> before;
    for (unsigned step = 0; step < 12; ++step) {
      const auto& now =
          seen.draw({.x = 12.5, .y = 10.2 - (0.01 * step), .angle = 0.0}, hold);
      for (std::size_t i = 0; i < before.size(); ++i) {
        count += now[i] != before[i] ? 1 : 0;
      }
      before = now;
    }
    return count;
  };
  EXPECT_LT(changes(street_hold), changes(0.0) * 3 / 4);
}

TEST(StreetView, LettingGoEndsOnThePlainPicture) {
  const auto place = rough_lane();
  view plain{*place};
  const auto wanted = plain.draw(up_the_lane(10));
  view seen{*place};
  for (unsigned step = 0; step < 10; ++step) {
    seen.draw(up_the_lane(step), street_hold);
  }
  EXPECT_NE(seen.draw(up_the_lane(10), street_hold), wanted);
  EXPECT_EQ(seen.draw(up_the_lane(10), 0.0), wanted);
}

TEST(StreetView, NothingIsHeldFromAPictureThisOneDoesNotFollow) {
  const auto place = rough_lane();
  view plain{*place};
  const auto wanted = plain.draw(up_the_lane(10));
  view seen{*place};
  const auto before = [&seen] { seen.draw(up_the_lane(9), street_hold); };

  EXPECT_EQ(seen.draw(up_the_lane(10), street_hold), wanted) << "the first";
  before();
  seen.painter().forget();
  EXPECT_EQ(seen.draw(up_the_lane(10), street_hold), wanted) << "forgotten";
  before();
  auto other = std::make_unique<street>(*place);
  other->sides[20][20][north] = 1;
  seen.painter().set_street(*other);
  EXPECT_EQ(seen.draw(up_the_lane(10), street_hold), wanted) << "changed";
  std::vector<std::uint8_t> narrow(std::size_t{street_view_narrow} *
                                   street_view_height);
  seen.painter().draw(up_the_lane(9), everything(), street_view_narrow,
                      street_hold, narrow);
  EXPECT_EQ(seen.draw(up_the_lane(10), street_hold), wanted) << "another width";
}

TEST(StreetView, ASpotThatWasHiddenInThePictureBeforeHoldsNothing) {
  auto place = open_air();
  // The wall in front has one of the two colours of the one behind it.
  place->walls[1] = plain_wall(9);
  place->walls[2] = rough_wall(9, 12);
  place->sides[12][12][north] = 1;
  place->sides[11][12][north] = 2;
  const street_eye eye = street_eye_at(12, 12, 0);
  street_sight without = everything();
  without[13][13] = 0.0F;
  view plain{*place};
  const auto wanted = plain.draw(eye, 0.0, without);
  view seen{*place};
  seen.draw(eye, street_hold);
  EXPECT_EQ(seen.draw(eye, street_hold, without), wanted);
}

TEST(StreetView, TheSameStreetAgainIsNoChange) {
  const auto place = rough_lane();
  view kept{*place};
  view told{*place};
  kept.draw(up_the_lane(0), street_hold);
  told.draw(up_the_lane(0), street_hold);
  told.painter().set_street(*std::make_unique<street>(*place));
  EXPECT_EQ(kept.draw(up_the_lane(5), street_hold),
            told.draw(up_the_lane(5), street_hold));
}

// -- making drawings ahead of need -----------------------------------------

TEST(StreetView, WhatIsPreparedIsNotMadeWhileDrawing) {
  auto place = rough_lane();
  place->walls[2] = plain_wall(5);
  place->sides[11][11][north] = 2;
  for (const unsigned width : {street_view_narrow, street_view_wide}) {
    view seen{*place, width};
    seen.prepare();
    const std::size_t made = seen.painter().drawings_made();
    EXPECT_GT(made, 0U);
    for (unsigned i = 0; i < 60; ++i) {
      seen.draw(
          {.x = 12.5 - (0.02 * i), .y = 13.0 - (0.09 * i), .angle = 0.37 * i},
          street_hold);
    }
    EXPECT_EQ(seen.painter().drawings_made(), made);
    EXPECT_FALSE(seen.painter().prepare(1));
  }
}

TEST(StreetView, PreparingStopsAtWhatItWasAllowed) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  place->sides[12][12][north] = 1;
  view seen{*place};
  EXPECT_TRUE(seen.painter().prepare(0));
  EXPECT_EQ(seen.painter().drawings_made(), 0U);
  // However little it is allowed, it gets somewhere.
  std::size_t made = 0;
  while (seen.painter().prepare(1)) {
    ASSERT_GT(seen.painter().drawings_made(), made);
    made = seen.painter().drawings_made();
  }
}

TEST(StreetView, APictureWithNoTimeForDrawingsIsMadeOfWhatThereIs) {
  const auto place = rough_lane();
  view plain{*place};
  const auto wanted = plain.draw(up_the_lane(0));
  view seen{*place};
  std::vector<std::uint8_t> out(wanted.size());
  const auto draw = [&](std::size_t pixels) {
    return seen.painter().draw(up_the_lane(0), everything(), street_view_wide,
                               0.0, out, pixels);
  };

  // With none at all there is the program's own picture of the wall, in the
  // right place and its own colours.
  EXPECT_FALSE(draw(0));
  EXPECT_EQ(seen.painter().drawings_made(), 1U);
  for (std::size_t i = 0; i < out.size(); ++i) {
    const bool wall = wanted[i] == 9 || wanted[i] == 12;
    ASSERT_EQ(out[i] == 9 || out[i] == 12, wall) << i;
  }

  // Drawn again it comes right, a drawing at a time, or two where one is
  // made from the other.
  unsigned times = 0;
  for (std::size_t made = 1; !draw(1); ++times) {
    const std::size_t now = seen.painter().drawings_made();
    ASSERT_GT(now, made);
    ASSERT_LE(now, made + 2);
    made = now;
  }
  EXPECT_GT(times, 2U);
  EXPECT_EQ(out, wanted);
}

TEST(StreetView, TheSameCallsDrawTheSamePicturesHoweverLittleIsAllowed) {
  const auto place = rough_lane();
  const auto walk = [&place] {
    view seen{*place};
    std::vector<std::uint8_t> all;
    std::vector<std::uint8_t> out(std::size_t{street_view_wide} *
                                  street_view_height);
    for (unsigned step = 0; step < 8; ++step) {
      seen.painter().draw(up_the_lane(step * 9), everything(), street_view_wide,
                          street_hold, out, 600);
      seen.painter().prepare(600);
      all.insert(all.end(), out.begin(), out.end());
    }
    return all;
  };
  EXPECT_EQ(walk(), walk());
}

TEST(StreetView, WhatTheNextMoveWantsIsPreparedBeforeTheRest) {
  // A lane of one wall, and a dozen others where nobody is going.
  auto place = rough_lane();
  for (unsigned i = 2; i < 14; ++i) {
    place->walls[i] = plain_wall(i);
    place->sides[1][i][south] = static_cast<std::uint8_t>(i);
  }
  const street_sight sight = street_sight_at(12, 13, 5);
  view seen{*place};
  const street_eye from = street_eye_at(12, 13, 0);
  seen.draw(from, 0.0, sight);
  EXPECT_TRUE(seen.painter().prepare(40000));
  const std::size_t made = seen.painter().drawings_made();
  for (unsigned i = 1; i <= 12; ++i) {
    const double part = i / 12.0;
    seen.draw({.x = from.x, .y = from.y - part, .angle = 0.0}, 0.0, sight);
    seen.draw({.x = from.x, .y = from.y, .angle = part * pi / 2}, 0.0, sight);
    seen.draw({.x = from.x, .y = from.y, .angle = -part * pi / 2}, 0.0, sight);
  }
  EXPECT_EQ(seen.painter().drawings_made(), made);
}

TEST(StreetView, AWallThatChangedIsTheOnlyOneDrawnAgain) {
  auto place = open_air();
  place->walls[1] = plain_wall(9);
  place->walls[2] = plain_wall(12);
  place->sides[12][12][north] = 1;
  place->sides[12][12][east] = 2;
  view seen{*place};
  seen.prepare();
  const std::size_t both = seen.painter().drawings_made();
  ASSERT_EQ(both % 2, 0U);

  const auto made_by = [&seen, &place](auto change) {
    const std::size_t before = seen.painter().drawings_made();
    change(*place);
    seen.painter().set_street(*place);
    seen.prepare();
    return seen.painter().drawings_made() - before;
  };
  EXPECT_EQ(made_by([](street& s) { s.walls[2] = plain_wall(13); }), both / 2);
  EXPECT_EQ(made_by([](street& s) { s.colors[9].red = 7; }), both / 2)
      << "a colour of the first wall alone";
  EXPECT_EQ(made_by([](street& s) { s.colors[7].red = 7; }), 0U)
      << "a colour of neither";
  EXPECT_EQ(made_by([](street& s) {
              s.sides[3][3][north] = 2;
              s.backdrop.fill(0);
            }),
            0U);
}

// -- the small drawings ----------------------------------------------------

constexpr std::array<unsigned, 11> small_sizes{1,  2,  3,  4,  6, 8,
                                               13, 16, 20, 27, 41};

TEST(WallLevels, ASmallDrawingTakesOnlyColorsThatAreUnderIt) {
  // Every eight columns another kind of thing, and every seven rows a line.
  const wall_art wall = wall_of([](unsigned x, unsigned y) -> unsigned {
    if (y % 7 == 0) {
      return 8;
    }
    switch (x / 8) {
      case 0:
        return 9 + ((x + y) % 2);
      case 1:
        return y / 14;
      case 2:
        return (x * y) % 5 == 0 ? 15 : 4;
      case 3:
        return wall_see_through;
      case 4:
        return x % 3 == 0 ? 11 : wall_see_through;
      default:
        return 12 + ((x / 3) % 3);
    }
  });
  for (const unsigned rows : small_sizes) {
    for (const unsigned columns : small_sizes) {
      const drawing small = small_drawing(wall, rows, columns);
      for (unsigned y = 0; y < rows; ++y) {
        for (unsigned x = 0; x < columns; ++x) {
          std::set<unsigned> under;
          for (unsigned row = y * 56 / rows; row * rows < (y + 1) * 56; ++row) {
            for (unsigned column = x * 56 / columns;
                 column * columns < (x + 1) * 56; ++column) {
              under.insert(
                  wall.pixels[(std::size_t{wall_art_above + row} * 56) +
                              column]);
            }
          }
          ASSERT_TRUE(under.contains(small[(std::size_t{y} * columns) + x]))
              << rows << " by " << columns << " at " << x << ", " << y;
        }
      }
    }
  }
}

/// Whether every column of a drawing is one colour from top to bottom.
[[nodiscard]] bool no_column_is_broken(const drawing& small, unsigned columns) {
  for (std::size_t i = columns; i < small.size(); ++i) {
    if (small[i] != small[i - columns]) {
      return false;
    }
  }
  return true;
}

TEST(WallLevels, ALineIsWholeOrGoneAndNeverBroken) {
  // Lines down a plain wall, one of them or a plank's width apart. A drawing
  // of one or two rows has nothing to break.
  const std::array<wall_art, 4> walls{
      wall_of([](unsigned x, unsigned) { return x == 31 ? 15U : 4U; }),
      wall_of([](unsigned x, unsigned) { return x / 2 == 15 ? 15U : 4U; }),
      wall_of([](unsigned x, unsigned) { return x % 7 == 3 ? 8U : 14U; }),
      wall_of([](unsigned x, unsigned) { return x % 8 == 7 ? 8U : 14U; })};
  for (std::size_t wall = 0; wall < walls.size(); ++wall) {
    for (const unsigned rows : small_sizes) {
      for (const unsigned columns : small_sizes) {
        if (rows >= 3) {
          EXPECT_TRUE(no_column_is_broken(
              small_drawing(walls[wall], rows, columns), columns))
              << "wall " << wall << ", " << rows << " by " << columns;
        }
      }
    }
  }
}

TEST(WallLevels, ALoneLineIsThereInEveryDrawingWideEnoughForIt) {
  // Two pixels wide it is there from twenty columns on, and one pixel wide
  // in the largest: down a wall and across one alike.
  constexpr std::array<std::array<unsigned, 2>, 2> lines{{{2, 20}, {1, 41}}};
  for (const auto& [thick, enough] : lines) {
    const auto on_it = [thick](unsigned place) {
      return place >= 30 && place < 30 + thick ? 15U : 4U;
    };
    const wall_art down =
        wall_of([&](unsigned x, unsigned) { return on_it(x); });
    const wall_art over =
        wall_of([&](unsigned, unsigned y) { return on_it(y); });
    for (const unsigned along : small_sizes) {
      for (const unsigned across : small_sizes) {
        if (along >= 3 && across >= enough) {
          EXPECT_EQ(std::ranges::count(small_drawing(down, along, across), 15),
                    along)
              << thick << " thick, " << across << " across";
          EXPECT_EQ(std::ranges::count(small_drawing(over, across, along), 15),
                    along)
              << thick << " thick, " << across << " down";
        }
      }
    }
  }
}

TEST(WallLevels, AFineMixtureKeepsItsTone) {
  const wall_art wall = rough_wall(9, 12);
  const auto share = [](std::span<const std::uint8_t> pixels) {
    return static_cast<double>(std::ranges::count(pixels, 9)) /
           static_cast<double>(pixels.size());
  };
  const double wanted = share(std::span{wall.pixels}.subspan(
      std::size_t{wall_art_above} * wall_art_side));
  for (const unsigned size : {13U, 16U, 20U, 27U, 41U}) {
    EXPECT_NEAR(share(small_drawing(wall, size, size)), wanted, 0.06) << size;
  }
}

TEST(WallLevels, TheCommonestColorUnderAPixelIsTakenAndOfTwoTheLower) {
  constexpr std::array<std::uint8_t, 16> from{5,    5,    7, 3,  //
                                              5,    2,    3, 7,  //
                                              4,    0xFF, 1, 1,  //
                                              0xFF, 0xFF, 1, 1};
  std::array<std::uint8_t, 4> to{};
  commonest_colors(
      {.pixels = from.data(), .rows = 4, .columns = 4, .stride = 4},
      {.pixels = to.data(), .rows = 2, .columns = 2, .stride = 2});
  EXPECT_EQ(to, (std::array<std::uint8_t, 4>{5, 3, 0xFF, 1}));
}

TEST(WallLevels, EnlargingFollowsASlopingEdge) {
  // A corner cut off at a slant comes out as a slope of half the step.
  constexpr std::array<std::uint8_t, 9> from{1, 1, 2,  //
                                             1, 2, 2,  //
                                             2, 2, 2};
  std::array<std::uint8_t, 36> to{};
  enlarge_twice({.pixels = from.data(), .rows = 3, .columns = 3, .stride = 3},
                {.pixels = to.data(), .rows = 6, .columns = 6, .stride = 6});
  constexpr std::array<std::uint8_t, 36> wanted{1, 1, 1, 1, 2, 2,  //
                                                1, 1, 1, 2, 2, 2,  //
                                                1, 1, 1, 2, 2, 2,  //
                                                1, 2, 2, 2, 2, 2,  //
                                                2, 2, 2, 2, 2, 2,  //
                                                2, 2, 2, 2, 2, 2};
  EXPECT_EQ(to, wanted);
}

}  // namespace
}  // namespace amberfolio::machine
