// SPDX-License-Identifier: AGPL-3.0-only
//
// mouse.h has the design.

#include "amberfolio/machine/mouse.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string_view>
#include <utility>

#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/state.h"

namespace amberfolio::machine {
namespace {

/// The cursor a driver has until a program gives it another: an arrow,
/// drawn here. `#` is colour 0, `o` colour 15, and `.` the picture.
constexpr std::array<std::string_view, mouse::cursor_size> arrow{
    "#...............",  //
    "##..............",  //
    "#o#.............",  //
    "#oo#............",  //
    "#ooo#...........",  //
    "#oooo#..........",  //
    "#ooooo#.........",  //
    "#oooooo#........",  //
    "#ooooooo#.......",  //
    "#oooooooo#......",  //
    "#ooooo#####.....",  //
    "#oo#oo#.........",  //
    "#o#.#oo#........",  //
    "##..#oo#........",  //
    "#....#oo#.......",  //
    ".....####.......",  //
};

/// The two masks that picture is: a screen-mask bit where the picture
/// shows through, a cursor-mask bit where the pixel is colour 15.
[[nodiscard]] constexpr mouse::masks masks_of(
    const std::array<std::string_view, mouse::cursor_size>& picture) {
  mouse::masks out{};
  for (std::size_t row = 0; row < mouse::cursor_size; ++row) {
    for (std::size_t col = 0; col < mouse::cursor_size; ++col) {
      const auto bit = static_cast<std::uint16_t>(0x8000u >> col);
      const char c = picture[row][col];
      if (c == '.') {
        out[row] = static_cast<std::uint16_t>(out[row] | bit);
      } else if (c == 'o') {
        out[mouse::cursor_size + row] =
            static_cast<std::uint16_t>(out[mouse::cursor_size + row] | bit);
      }
    }
  }
  return out;
}

constexpr mouse::masks arrow_masks = masks_of(arrow);

/// Every plane alike: a mask bit is all four of a pixel's.
constexpr std::uint8_t every_plane = 0x0F;

}  // namespace

void mouse::plug(bool present) noexcept {
  present_ = present;
  power_on();
}

void mouse::point(unsigned x, unsigned y) noexcept {
  const unsigned px = x < frame_width ? x : frame_width - 1u;
  const unsigned py = y < frame_height ? y : frame_height - 1u;
  x_ = static_cast<std::uint16_t>(px * 2u);
  y_ = static_cast<std::uint16_t>(py);
}

void mouse::press(mouse_button button, bool down) noexcept {
  const auto bit =
      static_cast<std::uint16_t>(1u << static_cast<unsigned>(button));
  buttons_ = down ? static_cast<std::uint16_t>(buttons_ | bit)
                  : static_cast<std::uint16_t>(buttons_ & ~bit);
}

void mouse::driver_reset() noexcept {
  x_ = virtual_width / 2u;
  y_ = virtual_height / 2u;
  hidden_ = 1;
  hot_x_ = 0;
  hot_y_ = 0;
  shape_ = arrow_masks;
}

void mouse::show() noexcept {
  if (hidden_ > 0) {
    --hidden_;
  }
}

void mouse::hide() noexcept {
  if (hidden_ < std::numeric_limits<std::uint32_t>::max()) {
    ++hidden_;
  }
}

void mouse::set_position(std::uint16_t x, std::uint16_t y) noexcept {
  const std::uint16_t cx = x < virtual_width ? x : virtual_width - 1u;
  const std::uint16_t cy = y < virtual_height ? y : virtual_height - 1u;
  // Even, because a pixel of this mode is two of the virtual screen's.
  x_ = static_cast<std::uint16_t>(cx & ~1u);
  y_ = cy;
}

void mouse::set_cursor(std::int16_t hot_x, std::int16_t hot_y,
                       const masks& shape) noexcept {
  hot_x_ = hot_x;
  hot_y_ = hot_y;
  shape_ = shape;
}

void mouse::compose(std::span<std::uint8_t> pixels) const noexcept {
  if (!present_ || !shown() || pixels.size() < frame_pixels) {
    return;
  }
  const int left = static_cast<int>(x_ / 2u) - hot_x_;
  const int top = static_cast<int>(y_) - hot_y_;
  for (unsigned row = 0; row < cursor_size; ++row) {
    const int py = top + static_cast<int>(row);
    if (py < 0 || std::cmp_greater_equal(py, frame_height)) {
      continue;
    }
    const std::uint16_t keep = shape_[row];
    const std::uint16_t flip = shape_[cursor_size + row];
    for (unsigned col = 0; col < cursor_size; ++col) {
      const int px = left + static_cast<int>(col);
      if (px < 0 || std::cmp_greater_equal(px, frame_width)) {
        continue;
      }
      const unsigned bit = 0x8000u >> col;
      std::uint8_t& pixel = pixels[static_cast<std::size_t>(py) * frame_width +
                                   static_cast<std::size_t>(px)];
      const std::uint8_t kept = (keep & bit) != 0 ? pixel : std::uint8_t{0};
      const std::uint8_t flipped =
          (flip & bit) != 0 ? every_plane : std::uint8_t{0};
      pixel = static_cast<std::uint8_t>((kept ^ flipped) & every_plane);
    }
  }
}

void mouse::power_on() noexcept {
  buttons_ = 0;
  driver_reset();
}

void mouse::save_state(state_sink& out) const {
  if (!present_) {
    return;
  }
  out.u16(x_);
  out.u16(y_);
  out.u16(buttons_);
  out.u32(hidden_);
  out.u16(static_cast<std::uint16_t>(hot_x_));
  out.u16(static_cast<std::uint16_t>(hot_y_));
  for (const std::uint16_t row : shape_) {
    out.u16(row);
  }
}

}  // namespace amberfolio::machine
