// SPDX-License-Identifier: AGPL-3.0-only
//
// pointer_feed.h (#683): what a window's pointer hands the machine once
// a slice.
//
// The claims: a position is the frame pixel under the pointer whatever
// the surface's size, many moves between two slices are one position, a
// position that did not change is not said again, and a click that went
// down and came up between two slices is still a press for one slice.

#include "amberfolio/host/pointer_feed.h"

#include <vector>

#include "amberfolio/machine/mouse.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

using machine::mouse_button;

constexpr pointer_post at(unsigned x, unsigned y) {
  return pointer_post{.x = x, .y = y};
}

constexpr pointer_post edge(mouse_button which, bool down) {
  return pointer_post{.is_button = true, .button = which, .down = down};
}

TEST(PointerFeed, NothingHappenedIsNothingToPost) {
  pointer_feed feed;
  EXPECT_TRUE(feed.take().empty());
}

TEST(PointerFeed, APositionIsTheFramePixelWhateverTheSurfaceSize) {
  pointer_feed feed;
  // A window at six times the frame: 1920 by 1200.
  feed.moved(960.0F, 600.0F, 1920.0F, 1200.0F);
  EXPECT_EQ(feed.take(), std::vector{at(160, 100)});
  feed.moved(1919.9F, 1199.9F, 1920.0F, 1200.0F);
  EXPECT_EQ(feed.take(), std::vector{at(319, 199)});
  // And at the frame's own size, a pixel is a pixel.
  feed.moved(7.0F, 3.0F, 320.0F, 200.0F);
  EXPECT_EQ(feed.take(), std::vector{at(7, 3)});
}

TEST(PointerFeed, OutsideTheSurfaceIsItsNearestEdge) {
  pointer_feed feed;
  feed.moved(-5.0F, 900.0F, 640.0F, 400.0F);
  EXPECT_EQ(feed.take(), std::vector{at(0, 199)});
  feed.moved(5000.0F, -1.0F, 640.0F, 400.0F);
  EXPECT_EQ(feed.take(), std::vector{at(319, 0)});
}

TEST(PointerFeed, APixelHandedOverIsThatPixel) {
  // For a host that shows another picture than the frame, and asked it.
  pointer_feed feed;
  feed.at(12, 34);
  EXPECT_EQ(feed.take(), std::vector{at(12, 34)});
  feed.at(12, 34);
  EXPECT_TRUE(feed.take().empty());
  feed.at(320, 200);
  EXPECT_EQ(feed.take(), std::vector{at(319, 199)});
}

TEST(PixelUnder, IsOneOfAsManyPixelsAsThePictureHas) {
  // The 424 across of the wide picture, in a window three times that.
  EXPECT_EQ(pixel_under(0.0F, 1272.0F, 424), 0U);
  EXPECT_EQ(pixel_under(636.0F, 1272.0F, 424), 212U);
  EXPECT_EQ(pixel_under(1271.9F, 1272.0F, 424), 423U);
  EXPECT_EQ(pixel_under(5000.0F, 1272.0F, 424), 423U);
  EXPECT_EQ(pixel_under(-1.0F, 1272.0F, 424), 0U);
}

TEST(PointerFeed, ASurfaceWithNoSizePutsThePointerNowhereButTheCorner) {
  pointer_feed feed;
  feed.moved(10.0F, 10.0F, 0.0F, 0.0F);
  EXPECT_EQ(feed.take(), std::vector{at(0, 0)});
}

TEST(PointerFeed, ManyMovesBetweenTwoSlicesAreTheLastOne) {
  pointer_feed feed;
  feed.moved(1.0F, 1.0F, 320.0F, 200.0F);
  feed.moved(50.0F, 60.0F, 320.0F, 200.0F);
  feed.moved(20.0F, 30.0F, 320.0F, 200.0F);
  EXPECT_EQ(feed.take(), std::vector{at(20, 30)});
}

TEST(PointerFeed, APositionThatDidNotChangeIsNotSaidAgain) {
  pointer_feed feed;
  feed.moved(20.0F, 30.0F, 320.0F, 200.0F);
  EXPECT_EQ(feed.take().size(), 1u);
  // Within the same frame pixel at a window twice the size.
  feed.moved(41.0F, 61.0F, 640.0F, 400.0F);
  EXPECT_TRUE(feed.take().empty());
}

TEST(PointerFeed, ThePositionGoesBeforeTheButton) {
  pointer_feed feed;
  feed.moved(20.0F, 30.0F, 320.0F, 200.0F);
  feed.button(mouse_button::left, true);
  EXPECT_EQ(feed.take(),
            (std::vector{at(20, 30), edge(mouse_button::left, true)}));
}

TEST(PointerFeed, AClickBetweenTwoSlicesIsAPressForOneSlice) {
  pointer_feed feed;
  feed.button(mouse_button::left, true);
  feed.button(mouse_button::left, false);
  EXPECT_EQ(feed.take(), std::vector{edge(mouse_button::left, true)});
  EXPECT_EQ(feed.take(), std::vector{edge(mouse_button::left, false)});
  EXPECT_TRUE(feed.take().empty());
}

TEST(PointerFeed, WhatFollowsAHeldBackReleaseWaitsBehindIt) {
  pointer_feed feed;
  feed.button(mouse_button::left, true);
  feed.button(mouse_button::left, false);
  feed.button(mouse_button::right, true);
  EXPECT_EQ(feed.take(), std::vector{edge(mouse_button::left, true)});
  EXPECT_EQ(feed.take(), (std::vector{edge(mouse_button::left, false),
                                      edge(mouse_button::right, true)}));
}

TEST(PointerFeed, AReleaseOfAPressAlreadyHandedOverGoesAtOnce) {
  pointer_feed feed;
  feed.button(mouse_button::right, true);
  EXPECT_EQ(feed.take(), std::vector{edge(mouse_button::right, true)});
  feed.button(mouse_button::right, false);
  EXPECT_EQ(feed.take(), std::vector{edge(mouse_button::right, false)});
}

TEST(PointerFeed, AButtonSaidTwiceIsSaidOnce) {
  pointer_feed feed;
  feed.button(mouse_button::left, true);
  feed.button(mouse_button::left, true);
  EXPECT_EQ(feed.take().size(), 1u);
  // And a release of a button that never went down is nothing.
  feed.button(mouse_button::right, false);
  EXPECT_TRUE(feed.take().empty());
}

TEST(PointerFeed, LosingThePointerLetsGoOfWhatIsHeld) {
  pointer_feed feed;
  feed.button(mouse_button::left, true);
  feed.button(mouse_button::right, true);
  EXPECT_EQ(feed.take().size(), 2u);
  feed.release_all();
  EXPECT_EQ(feed.take(), (std::vector{edge(mouse_button::left, false),
                                      edge(mouse_button::right, false)}));
  feed.release_all();
  EXPECT_TRUE(feed.take().empty());
}

}  // namespace
}  // namespace amberfolio::host
