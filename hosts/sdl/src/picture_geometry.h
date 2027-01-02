// SPDX-License-Identifier: AGPL-3.0-only
//
// How big a window the picture is shown in (#718, #719), and which pixel of
// the picture each pixel of that window is. Arithmetic and nothing else, so
// that `tests/picture_geometry_test.cpp` can hold it down without a window.
//
// The picture is 320 pixels across, or 424 with `widescreen` on
// (machine/presentation.h). The first is shown as this host has always shown
// it, a square of `--scale` pixels for each of its own. The second is made
// for the pixel of the display the program was drawn for, a fifth taller than
// it is wide, and is 16:9 only then: `--scale` is then how wide one of its
// pixels is, and 424 by 200 of them make a window 424 by 240 times that.
//
// A wide window is kept on the display. `--scale 6` makes one of 2544 by
// 1440, which is a whole common display and leaves no room for a title bar
// or a taskbar; the largest whole scale that fits is then used, since at any
// other some of the picture's pixels would be wider than the ones beside
// them. A window of the first kind is the size it was asked to be, whatever
// the display, which is what somebody who turns `widescreen` off had before.
//
// That is the window this host opens. From then on it is whatever size
// somebody drags it to (#724), and the picture takes the width that fills it:
// `width_to_fill()` while `widescreen` is on, and `box_in()` where there is
// none that does.

#pragma once

#include <cstddef>

namespace amberfolio::sdl {

/// The inside of a window, in SDL's units for one.
struct window_size {
  int width{};
  int height{};

  friend bool operator==(const window_size&, const window_size&) = default;
};

/// A window's place on the desktop: the top left of its inside, or of the
/// part of a display a window may use.
struct window_place {
  int x{};
  int y{};

  friend bool operator==(const window_place&, const window_place&) = default;
};

/// The frame a system puts round a window, and the title bar above it.
struct window_borders {
  int top{};
  int left{};
  int bottom{};
  int right{};
};

/// Whether a picture this many pixels across is the wide one, whose pixels
/// are not square.
[[nodiscard]] bool is_wide(unsigned picture_width) noexcept;

/// The window `--scale` asks for.
[[nodiscard]] window_size asked_window(unsigned picture_width,
                                       unsigned scale) noexcept;

/// The window to open for a picture on a display with `room` for the inside
/// of one: `asked_window()`, or for a wide picture that does not fit, the one
/// of the largest scale that does. A `room` of nothing is a display that did
/// not say, and is no reason to change anything.
[[nodiscard]] window_size fitted_window(unsigned picture_width, unsigned scale,
                                        window_size room) noexcept;

/// How many pixels across the picture is, with `widescreen` on, in a window
/// with `inside` pixels: the multiple of eight nearest to the window's own
/// shape, from 320, which is 4:3, to 424, which is 16:9. 424 for a window
/// that has no size.
[[nodiscard]] unsigned width_to_fill(window_size inside) noexcept;

/// The part of a window the picture is in.
struct picture_box {
  int left{};
  int top{};
  int width{};
  int height{};

  friend bool operator==(const picture_box&, const picture_box&) = default;
};

/// Where a picture goes in a window with `inside` pixels: all of it when the
/// two are the same shape to within half a step of `width_to_fill()`, which
/// makes a pixel an eightieth wider or narrower at most, and otherwise the
/// largest box of the picture's shape, in the middle. `tall` is whether its
/// pixels are a fifth taller than they are wide.
[[nodiscard]] picture_box box_in(unsigned picture_width, bool tall,
                                 window_size inside) noexcept;

/// Where the inside of a window goes so that it and its borders are inside
/// `usable` of a display: `wanted`, moved no further than it has to be. The
/// top left corner wins where both sides cannot, since that is where a title
/// bar is taken hold of.
[[nodiscard]] window_place kept_on_display(window_place wanted,
                                           window_size inside,
                                           window_borders borders,
                                           window_place usable_at,
                                           window_size usable) noexcept;

/// The pixels of a picture that the pixel `at` of a window may show, along
/// one axis: `target` window pixels over `source` of the picture, nearest
/// neighbour.
///
/// Where the window is a whole number of pixels to each of the picture's
/// there is one answer, `at / (target / source)`. Where it is not, a window
/// pixel shows the picture's pixel under its middle, and a middle that falls
/// on the line between two, to within what a renderer's fixed-point steps
/// add up to, may be either.
struct sampled {
  std::size_t first{};
  std::size_t second{};

  friend bool operator==(const sampled&, const sampled&) = default;
};
[[nodiscard]] sampled sampled_pixel(unsigned at, unsigned target,
                                    unsigned source) noexcept;

}  // namespace amberfolio::sdl
