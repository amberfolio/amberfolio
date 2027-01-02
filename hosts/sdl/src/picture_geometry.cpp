// SPDX-License-Identifier: AGPL-3.0-only
//
// picture_geometry.h's body (#718, #719).

#include "picture_geometry.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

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

/// What the width of the wide picture goes up by, and the most a picture may
/// be wider or narrower than its window and still be given all of it.
constexpr unsigned width_step = 8;
constexpr unsigned width_slack = width_step / 2;
static_assert(machine::is_picture_width(machine::frame_width + width_step));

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
  window_size out = asked_window(picture_width, scale);
  if (!is_wide(picture_width) || room.width <= 0 || room.height <= 0) {
    return out;
  }
  // Never below one window pixel to a pixel, which a display with no room
  // for it would show a part of rather than nothing anybody could read.
  while (scale > 1 && (out.width > room.width || out.height > room.height)) {
    out = asked_window(picture_width, --scale);
  }
  return out;
}

unsigned width_to_fill(window_size inside) noexcept {
  if (inside.width <= 0 || inside.height <= 0) {
    return machine::wide_picture_width;
  }
  const auto across = static_cast<std::uint64_t>(inside.width) * wide_lines;
  const auto down = static_cast<std::uint64_t>(inside.height);
  const std::uint64_t steps =
      (across + (down * width_slack)) / (down * width_step);
  return static_cast<unsigned>(std::clamp<std::uint64_t>(
      steps * width_step, machine::frame_width, machine::wide_picture_width));
}

picture_box box_in(unsigned picture_width, bool tall,
                   window_size inside) noexcept {
  const picture_box all{.width = inside.width, .height = inside.height};
  if (picture_width == 0 || inside.width <= 0 || inside.height <= 0) {
    return all;
  }
  const std::int64_t lines = tall ? wide_lines : machine::frame_height;
  const std::int64_t pixels = picture_width;
  // How much wider the window is than the picture's shape, in the picture's
  // pixels, times the window's height.
  const std::int64_t over = (inside.width * lines) - (inside.height * pixels);
  if (std::abs(over) <= std::int64_t{width_slack} * inside.height) {
    return all;
  }
  picture_box out = all;
  if (over > 0) {
    out.width =
        static_cast<int>(((inside.height * pixels) + (lines / 2)) / lines);
    out.left = (inside.width - out.width) / 2;
  } else {
    out.height =
        static_cast<int>(((inside.width * lines) + (pixels / 2)) / pixels);
    out.top = (inside.height - out.height) / 2;
  }
  return out;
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
