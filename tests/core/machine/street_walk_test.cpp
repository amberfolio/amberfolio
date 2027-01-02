// SPDX-License-Identifier: AGPL-3.0-only
//
// The party's way from one place to the next on the picture, and what the
// program's window is taken to show (street_walk.h, #718). The windows here
// are this test's own.

#include "amberfolio/machine/street_walk.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>

#include "amberfolio/machine/street_view.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr double picture_time = 1.0 / 60.0;
constexpr street_place start{.x = 8, .y = 9, .facing = 0};

[[nodiscard]] street_walk walker(const street_place& at = start) {
  street_walk out;
  out.stand(at);
  return out;
}

void expect_at(const street_walk& walk, const street_place& at) {
  const street_eye is = walk.eye();
  const street_eye want = street_eye_at(at.x, at.y, at.facing);
  EXPECT_NEAR(is.x, want.x, 1e-6);
  EXPECT_NEAR(is.y, want.y, 1e-6);
  EXPECT_NEAR(std::sin(is.angle), std::sin(want.angle), 1e-6);
  EXPECT_NEAR(std::cos(is.angle), std::cos(want.angle), 1e-6);
}

// --- The walk ----------------------------------------------------------------

TEST(StreetWalk, AStepIsWalkedInItsTimeAndEndsOnTheSquare) {
  street_walk walk = walker();
  const street_place next{.x = 8, .y = 8, .facing = 0};
  ASSERT_TRUE(walk.go(next));
  walk.pass(street_step_time / 2);
  EXPECT_TRUE(walk.moving());
  EXPECT_NEAR(walk.eye().y, street_eye_at(8, 9, 0).y - 0.5, 1e-6);
  walk.pass((street_step_time / 2) + 1e-6);
  EXPECT_FALSE(walk.moving());
  expect_at(walk, next);
}

TEST(StreetWalk, ATurnGoesTheShortWayRound) {
  for (const auto& [facing, way] : {std::pair{2, 1.0}, std::pair{6, -1.0}}) {
    street_walk walk = walker();
    ASSERT_TRUE(
        walk.go({.x = 8, .y = 9, .facing = static_cast<std::uint8_t>(facing)}));
    walk.pass(street_turn_time / 2);
    EXPECT_NEAR(walk.eye().angle, way * std::numbers::pi / 4, 1e-6);
    walk.pass(street_turn_time);
    EXPECT_FALSE(walk.moving());
  }
}

TEST(StreetWalk, TurningAboutIsTwoTurnsThatRunTogether) {
  street_walk walk = walker();
  ASSERT_TRUE(walk.go({.x = 8, .y = 9, .facing = 4}));
  double slowest = 1;
  double last = walk.eye().angle;
  while (walk.moving()) {
    walk.pass(picture_time);
    const double now = walk.moving() ? walk.eye().angle : std::numbers::pi;
    if (now > 0.8 && now < 2.3) {
      slowest = std::min(slowest, now - last);
    }
    last = now;
  }
  // A quarter turn's own average, over one picture.
  const double average =
      (std::numbers::pi / 2) * picture_time / street_turn_time;
  EXPECT_GT(slowest, 0.7 * average);
}

TEST(StreetWalk, NobodyWalksAcrossTheTown) {
  street_walk walk = walker();
  EXPECT_FALSE(walk.go({.x = 11, .y = 9, .facing = 0}));
  EXPECT_FALSE(walk.go({.x = 9, .y = 8, .facing = 0}));
  EXPECT_FALSE(walk.moving());
  EXPECT_EQ(walk.there(), start);
}

TEST(StreetWalk, AStepAheadIsTakenBeforeTheTurn) {
  street_walk walk = walker();
  ASSERT_TRUE(walk.go({.x = 8, .y = 8, .facing = 2}));
  walk.pass(picture_time);
  EXPECT_NEAR(walk.eye().angle, 0, 1e-6);
  street_walk other = walker();
  ASSERT_TRUE(other.go({.x = 9, .y = 9, .facing = 2}));
  other.pass(picture_time);
  EXPECT_GT(other.eye().angle, 0);
}

TEST(StreetWalk, AHeldKeyNeverLeavesThePictureFarBehind) {
  street_walk walk = walker({.x = 8, .y = 20, .facing = 0});
  double until_next = 0;
  for (std::uint8_t y = 19; y > 4;) {
    if (until_next <= 0) {
      ASSERT_TRUE(walk.go({.x = 8, .y = y, .facing = 0}));
      --y;
      until_next = street_step_time / 2;
    }
    walk.pass(picture_time);
    until_next -= picture_time;
    EXPECT_LT(walk.eye().y - street_eye_back - (walk.there().y + 0.5), 2.1);
  }
}

TEST(StreetWalk, HeldColoursAreLetGoByTheEnd) {
  street_walk walk = walker();
  ASSERT_TRUE(walk.go({.x = 8, .y = 8, .facing = 0}));
  walk.pass(picture_time);
  EXPECT_DOUBLE_EQ(walk.hold(), street_hold);
  walk.pass(street_step_time - (3 * picture_time));
  EXPECT_LT(walk.hold(), street_hold / 2);
  walk.pass(street_step_time);
  EXPECT_EQ(walk.hold(), 0);
}

TEST(StreetWalk, SightGoesAlongWithAStep) {
  street_walk walk = walker();
  ASSERT_TRUE(walk.go({.x = 8, .y = 8, .facing = 0}));
  walk.pass(street_step_time / 4);
  const street_sight sight = walk.sight();
  const unsigned entering = 9 - street_ahead;
  EXPECT_NEAR(sight[entering + 1][8 + 1], 0.25, 1e-3);
  EXPECT_NEAR(sight[9 + street_ahead - 1 + 1][8 + 1], 0.75, 1e-3);
  EXPECT_EQ(sight[9 + 1][8 + 1], 1.0F);
}

// --- The window --------------------------------------------------------------

using shot = std::array<std::uint8_t, street_window_pixels>;
using shows = street_window::shows;

constexpr street_window::look in_street{.on_street = true};
constexpr street_window::look with_figure{.on_street = true, .figure = true};

[[nodiscard]] shot wall_of(std::uint8_t colour) {
  shot out{};
  out.fill(colour);
  return out;
}

void box(shot& out, unsigned x0, unsigned y0, unsigned x1, unsigned y1,
         std::uint8_t colour) {
  for (unsigned y = y0; y < y1; ++y) {
    for (unsigned x = x0; x < x1; ++x) {
      out[(std::size_t{y} * street_window_side) + x] = colour;
    }
  }
}

TEST(StreetWindow, TheViewTheNumbersDescribeIsTheStreet) {
  street_window window;
  const shot view = wall_of(7);
  EXPECT_EQ(window.judge(in_street, view, view), shows::street);
  EXPECT_TRUE(window.sure());
}

TEST(StreetWindow, NumbersThatMovedOnAreStillTheStreetUntilItIsDrawn) {
  street_window window;
  const shot old = wall_of(7);
  const shot next = wall_of(6);
  (void)window.judge(in_street, old, old);
  for (int i = 0; i < 200; ++i) {
    EXPECT_EQ(window.judge(in_street, old, next), shows::street);
    EXPECT_FALSE(window.sure());
  }
}

TEST(StreetWindow, AViewHalfDrawnIsNotAPicture) {
  street_window window;
  const shot old = wall_of(7);
  const shot next = wall_of(6);
  (void)window.judge(in_street, old, old);
  shot half = old;
  for (unsigned i = 1; i < 5; ++i) {
    box(half, 0, 0, street_window_side, i * 16, 6);
    EXPECT_EQ(window.judge(in_street, half, next), shows::street);
  }
  EXPECT_EQ(window.judge(in_street, next, next), shows::street);
}

TEST(StreetWindow, AnythingElseThatStandsStillIsAPicture) {
  street_window window;
  const shot view = wall_of(7);
  const shot map = wall_of(2);
  (void)window.judge(in_street, view, view);
  EXPECT_EQ(window.judge(in_street, map, view), shows::street);
  for (int i = 0; i < 4; ++i) {
    (void)window.judge(in_street, map, view);
  }
  EXPECT_EQ(window.showing(), shows::picture);
}

TEST(StreetWindow, AnEmptyWindowIsTheStreetStillToBeDrawn) {
  street_window window;
  shot view = wall_of(7);
  box(view, 20, 20, 60, 60, 6);
  const shot empty = wall_of(0);
  constexpr street_window::look back{.on_street = true, .known = true};
  for (int i = 0; i < 100; ++i) {
    EXPECT_EQ(window.judge(back, empty, view), shows::street);
    EXPECT_FALSE(window.sure());
  }
  EXPECT_EQ(window.judge(back, view, view), shows::street);
  // One that stays, one a script opened, and one seen from a place nobody
  // has drawn yet are what they look like.
  for (int i = 0; i < 200; ++i) {
    (void)window.judge(back, empty, view);
  }
  EXPECT_EQ(window.judge(back, empty, view), shows::picture);
  window.forget();
  EXPECT_EQ(window.judge({.on_street = true, .picture = true, .known = true},
                         empty, view),
            shows::picture);
  EXPECT_EQ(window.judge(in_street, empty, view), shows::picture);
}

TEST(StreetWindow, APictureAScriptOpenedShowsAtOnce) {
  street_window window;
  const shot view = wall_of(7);
  (void)window.judge(in_street, view, view);
  EXPECT_EQ(window.judge({.on_street = true, .figure = true, .picture = true},
                         wall_of(2), view),
            shows::picture);
}

TEST(StreetWindow, AFigureIsWhatIsNotTheViewAndWhatIsInsideIt) {
  street_window window;
  const shot view = wall_of(7);
  shot with = view;
  box(with, 30, 40, 50, 80, 4);
  // A part of them has the wall's own colour.
  box(with, 35, 50, 40, 55, 7);
  EXPECT_EQ(window.judge(with_figure, with, view), shows::figure);
  EXPECT_TRUE(window.sure());
  const auto at = [&](unsigned x, unsigned y) {
    return window.figure()[(std::size_t{y} * street_window_side) + x];
  };
  EXPECT_EQ(at(31, 41), 4);
  EXPECT_EQ(at(37, 52), 7);
  EXPECT_EQ(at(29, 41), street_window::nobody);
  EXPECT_EQ(at(0, 0), street_window::nobody);
}

TEST(StreetWindow, WhatReachesTheWindowsEdgeIsNoFigure) {
  street_window window;
  const shot view = wall_of(7);
  (void)window.judge(in_street, view, view);
  shot coming = view;
  box(coming, 0, 0, street_window_side, 20, 2);
  EXPECT_EQ(window.judge(with_figure, coming, view), shows::street);
  EXPECT_FALSE(window.sure());
}

TEST(StreetWindow, OffTheStreetEverythingIsAPicture) {
  street_window window;
  const shot view = wall_of(7);
  (void)window.judge(in_street, view, view);
  EXPECT_EQ(window.judge({}, view, view), shows::picture);
}

}  // namespace
}  // namespace amberfolio::machine
