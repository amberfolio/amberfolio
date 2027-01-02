// SPDX-License-Identifier: AGPL-3.0-only
//
// picture_geometry.h's body (#718, #719).

#include "picture_geometry.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>

#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/presentation.h"

namespace amberfolio::sdl {
namespace {

/// The height of the wide window for each unit of `--scale`: the picture's
/// 200 lines, each a fifth taller than a pixel is wide.
constexpr unsigned wide_lines =
    machine::frame_height * machine::pixel_tall / machine::pixel_wide;
static_assert(wide_lines * machine::pixel_wide ==
              machine::frame_height * machine::pixel_tall);

/// The smallest window of exactly that shape, and so the step one grows by.
constexpr unsigned common = std::gcd(machine::wide_picture_width, wide_lines);
constexpr int step_across =
    static_cast<int>(machine::wide_picture_width / common);
constexpr int step_down = static_cast<int>(wide_lines / common);

/// Along one axis: as far towards `wanted` as keeps `extent` inside, and the
/// near side where it cannot be.
[[nodiscard]] int kept(int wanted, int extent, int low, int room) noexcept {
  return std::max(low, std::min(wanted, low + room - extent));
}

}  // namespace

bool is_wide(unsigned picture_width) noexcept {
  return picture_width != machine::frame_width;
}

window_size asked_window(unsigned picture_width, unsigned scale) noexcept {
  const unsigned lines =
      is_wide(picture_width) ? wide_lines : machine::frame_height;
  return {.width = static_cast<int>(picture_width * scale),
          .height = static_cast<int>(lines * scale)};
}

window_size fitted_window(unsigned picture_width, unsigned scale,
                          window_size room) noexcept {
  const window_size asked = asked_window(picture_width, scale);
  if (!is_wide(picture_width) || room.width <= 0 || room.height <= 0 ||
      (asked.width <= room.width && asked.height <= room.height)) {
    return asked;
  }
  // Never below one window pixel to a pixel, which a display with no room
  // for it would show a part of rather than nothing anybody could read.
  const int steps =
      std::max(static_cast<int>(common),
               std::min(room.width / step_across, room.height / step_down));
  return {.width = steps * step_across, .height = steps * step_down};
}

window_place kept_on_display(window_place wanted, window_size inside,
                             window_borders borders, window_place usable_at,
                             window_size usable) noexcept {
  return {.x = kept(wanted.x, inside.width + borders.right,
                    usable_at.x + borders.left, usable.width - borders.left),
          .y = kept(wanted.y, inside.height + borders.bottom,
                    usable_at.y + borders.top, usable.height - borders.top)};
}

sampled sampled_pixel(unsigned at, unsigned target, unsigned source) noexcept {
  if (source == 0 || target < source) {
    return {};
  }
  if (target % source == 0) {
    const std::size_t one = at / (target / source);
    return {.first = one, .second = one};
  }
  const double middle = (static_cast<double>(at) + 0.5) *
                        static_cast<double>(source) /
                        static_cast<double>(target);
  // A step of sixteen fraction bits, cut short, is out by less than one of
  // them for each window pixel it has been taken; a sixty-fourth is for a
  // renderer that samples on a grid of its own.
  const double slack = (static_cast<double>(target) / 65536.0) + (1.0 / 64.0);
  const auto pixel = [source](double where) {
    return static_cast<std::size_t>(
        std::clamp(std::floor(where), 0.0, static_cast<double>(source - 1)));
  };
  return {.first = pixel(middle - slack), .second = pixel(middle + slack)};
}

}  // namespace amberfolio::sdl
