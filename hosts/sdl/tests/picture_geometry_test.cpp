// SPDX-License-Identifier: AGPL-3.0-only
//
// The window a picture is shown in and the picture under each of its pixels
// (picture_geometry.h, #718, #719).

#include "picture_geometry.h"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>

#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/presentation.h"

namespace amberfolio::sdl {
namespace {

constexpr unsigned plain = machine::frame_width;
constexpr unsigned wide = machine::wide_picture_width;

TEST(AskedWindow, IsWhatItAlwaysWasWithWidescreenOff) {
  for (unsigned scale = 1; scale <= 8; ++scale) {
    const int by = static_cast<int>(scale);
    EXPECT_EQ(asked_window(plain, scale),
              (window_size{.width = 320 * by, .height = 200 * by}));
  }
}

TEST(AskedWindow, IsSixteenToNineWithItOn) {
  EXPECT_EQ(asked_window(wide, 3), (window_size{.width = 1272, .height = 720}));
  EXPECT_EQ(asked_window(wide, 6),
            (window_size{.width = 2544, .height = 1440}));
  const window_size one = asked_window(wide, 1);
  EXPECT_NEAR(static_cast<double>(one.width) / one.height, 16.0 / 9.0, 0.02);
}

TEST(FittedWindow, LeavesAlonePictureThatFits) {
  const window_size display{.width = 2560, .height = 1369};
  EXPECT_EQ(fitted_window(wide, 3, display), asked_window(wide, 3));
  EXPECT_EQ(fitted_window(wide, 5, display), asked_window(wide, 5));
}

TEST(FittedWindow, IsTheLargestWholeScaleThatFits) {
  // A common display less its taskbar and a title bar.
  EXPECT_EQ(fitted_window(wide, 6, {.width = 2560, .height = 1361}),
            asked_window(wide, 5));
  // A tall, narrow one is bound by the other side.
  EXPECT_EQ(fitted_window(wide, 6, {.width = 1080, .height = 1900}),
            asked_window(wide, 2));
}

TEST(FittedWindow, NeverTouchesTheWindowThatIsNotWide) {
  EXPECT_EQ(fitted_window(plain, 12, {.width = 1024, .height = 768}),
            asked_window(plain, 12));
}

TEST(FittedWindow, AsksNothingOfADisplayThatDidNotSay) {
  EXPECT_EQ(fitted_window(wide, 6, {}), asked_window(wide, 6));
  EXPECT_EQ(fitted_window(wide, 2, {.width = 200, .height = 100}),
            asked_window(wide, 1))
      << "and never goes below a pixel to a pixel";
}

TEST(WidthToFill, IsTheWholePictureInTheWindowThisHostOpens) {
  for (unsigned scale = 1; scale <= 8; ++scale) {
    EXPECT_EQ(width_to_fill(asked_window(wide, scale)), wide);
  }
  EXPECT_EQ(width_to_fill({.width = 1920, .height = 1080}), wide);
  EXPECT_EQ(width_to_fill({}), wide) << "and where there is no window";
}

TEST(WidthToFill, GoesFromFourToThreeToSixteenToNine) {
  EXPECT_EQ(width_to_fill({.width = 1600, .height = 1200}), plain);
  EXPECT_EQ(width_to_fill({.width = 1920, .height = 1200}), 384U);
  // Past either end it is the end.
  EXPECT_EQ(width_to_fill({.width = 400, .height = 1400}), plain);
  EXPECT_EQ(width_to_fill({.width = 3440, .height = 1000}), wide);

  unsigned last = plain;
  for (int across = 900; across <= 2000; ++across) {
    const unsigned now = width_to_fill({.width = across, .height = 1000});
    ASSERT_TRUE(machine::is_picture_width(now)) << across;
    ASSERT_GE(now, last) << across;
    ASSERT_LE(now - last, 8U) << across;
    last = now;
  }
  EXPECT_EQ(last, wide);
}

TEST(BoxIn, IsTheWholeWindowAtEveryShapeThePictureCanFill) {
  for (const int down : std::array<int, 4>{240, 777, 1200, 1369}) {
    for (int across = (down * 4 / 3) + 1; across <= down * 424 / 240;
         ++across) {
      const window_size window{.width = across, .height = down};
      ASSERT_EQ(box_in(width_to_fill(window), true, window),
                (picture_box{.width = across, .height = down}))
          << across << " by " << down;
    }
  }
  const window_size square = asked_window(plain, 3);
  EXPECT_EQ(box_in(plain, false, square),
            (picture_box{.width = 960, .height = 600}));
}

TEST(BoxIn, KeepsThePicturesShapeInTheMiddleOfAnyOther) {
  // Wider than 16:9: black at the sides.
  EXPECT_EQ(box_in(wide, true, {.width = 3440, .height = 1200}),
            (picture_box{.left = 660, .width = 2120, .height = 1200}));
  // Taller than 4:3: black above and below.
  EXPECT_EQ(box_in(plain, true, {.width = 800, .height = 1000}),
            (picture_box{.top = 200, .width = 800, .height = 600}));
  // With `widescreen` off the same pixels are square.
  EXPECT_EQ(box_in(plain, false, {.width = 800, .height = 1000}),
            (picture_box{.top = 250, .width = 800, .height = 500}));
  EXPECT_EQ(box_in(wide, true, {}), picture_box{}) << "and no window is none";
}

TEST(KeptOnDisplay, MovesAWindowNoFurtherThanItHasTo) {
  const window_place corner{.x = 100, .y = 50};
  const window_size usable{.width = 1000, .height = 800};
  const window_borders frame{.top = 30, .left = 8, .bottom = 8, .right = 8};
  const window_size inside{.width = 500, .height = 400};

  const window_place fine{.x = 300, .y = 200};
  EXPECT_EQ(kept_on_display(fine, inside, frame, corner, usable), fine);

  // Over the right and the bottom: back until the borders are inside.
  EXPECT_EQ(
      kept_on_display({.x = 900, .y = 700}, inside, frame, corner, usable),
      (window_place{.x = 1100 - 8 - 500, .y = 850 - 8 - 400}));
  // Over the left and the top: the title bar is on the display.
  EXPECT_EQ(kept_on_display({.x = 0, .y = -200}, inside, frame, corner, usable),
            (window_place{.x = 108, .y = 80}));
  // Too big to be inside at all: the title bar still is.
  EXPECT_EQ(
      kept_on_display({.x = -400, .y = -400}, {.width = 2000, .height = 2000},
                      frame, corner, usable),
      (window_place{.x = 108, .y = 80}));
}

TEST(SampledPixel, IsExactAtAWholeNumberOfPixels) {
  for (const unsigned scale : std::array<unsigned, 4>{1, 2, 3, 16}) {
    for (unsigned at = 0; at < 320 * scale; ++at) {
      const sampled one = sampled_pixel(at, 320 * scale, 320);
      ASSERT_EQ(one.first, at / scale);
      ASSERT_EQ(one.second, one.first);
    }
  }
}

TEST(SampledPixel, IsTheOneUnderTheMiddleAtAnyOther) {
  // 200 lines over 720, which is the wide window at `--scale 3`.
  unsigned either = 0;
  std::size_t last = 0;
  for (unsigned at = 0; at < 720; ++at) {
    const sampled one = sampled_pixel(at, 720, 200);
    const auto middle =
        static_cast<std::size_t>((static_cast<double>(at) + 0.5) / 3.6);
    EXPECT_TRUE(one.first == middle || one.second == middle) << at;
    EXPECT_LE(one.second - one.first, 1U) << at;
    EXPECT_GE(one.first, last) << at;
    last = one.first;
    either += one.first != one.second ? 1U : 0U;
  }
  EXPECT_EQ(last, 199U);
  EXPECT_LT(either, 720U / 10U) << "a check that took either answer is none";
}

}  // namespace
}  // namespace amberfolio::sdl
