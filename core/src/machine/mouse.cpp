// SPDX-License-Identifier: AGPL-3.0-only
//
// mouse.h has the design.

#include "amberfolio/machine/mouse.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

#include "amberfolio/machine/pic.h"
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

/// What a cursor-mask bit flips: all four planes of a pixel, and the same
/// four bits of a byte in the mode of a byte a pixel, whose upper four stay
/// the picture's.
constexpr std::uint8_t flipped_bits = 0x0F;

// A frame keeps what one cursor covers (platform.h).
static_assert(frame_cover::side == mouse::cursor_size);

[[nodiscard]] constexpr std::uint16_t bit_of(mouse_button button) noexcept {
  return static_cast<std::uint16_t>(1u << static_cast<unsigned>(button));
}

/// Where `extent` pixels from `from` fall on a frame `limit` wide or
/// high: the first one on it, and how many.
struct clipped {
  unsigned first{};
  unsigned count{};
};

[[nodiscard]] constexpr clipped clip(int from, unsigned extent,
                                     unsigned limit) noexcept {
  const int end = from + static_cast<int>(extent);
  const int lo = from < 0 ? 0 : from;
  const int hi = std::cmp_less(end, limit) ? end : static_cast<int>(limit);
  if (hi <= lo) {
    return {};
  }
  return {.first = static_cast<unsigned>(lo),
          .count = static_cast<unsigned>(hi - lo)};
}

}  // namespace

void mouse::plug(bool present) noexcept {
  present_ = present;
  power_on();
}

void mouse::point(unsigned x, unsigned y) noexcept {
  const unsigned px = x < frame_width ? x : frame_width - 1u;
  const unsigned py = y < frame_height ? y : frame_height - 1u;
  const auto across = [](unsigned at, unsigned pixels, const span_of& range) {
    const unsigned extent = range.to - range.from + 1u;
    return static_cast<std::uint16_t>(range.from + at * extent / pixels);
  };
  const std::uint16_t to_x = across(px, frame_width, range_x_);
  const std::uint16_t to_y = across(py, frame_height, range_y_);
  if (to_x == x_ && to_y == y_) {
    return;
  }
  x_ = to_x;
  y_ = to_y;
  happened(moved);
}

void mouse::press(mouse_button button, bool down) noexcept {
  const std::uint16_t bit = bit_of(button);
  if (((buttons_ & bit) != 0) == down) {
    return;
  }
  buttons_ = static_cast<std::uint16_t>(buttons_ ^ bit);
  if (down && claimed_) {
    withheld_ = static_cast<std::uint16_t>(withheld_ | bit);
    // The pixel `point()` was given, back out of the program's range.
    const auto pixel = [](std::uint16_t at, unsigned pixels,
                          const span_of& range) {
      const unsigned extent = range.to - range.from + 1u;
      return std::min(((at - range.from) * pixels + extent - 1u) / extent,
                      pixels - 1u);
    };
    press_ = mouse_press{.button = button,
                         .x = pixel(x_, frame_width, range_x_),
                         .y = pixel(y_, frame_height, range_y_)};
    return;
  }
  if (!down && (withheld_ & bit) != 0) {
    withheld_ = static_cast<std::uint16_t>(withheld_ & ~bit);
    return;
  }
  if (button == mouse_button::left) {
    happened(down ? left_down : left_up);
  } else {
    happened(down ? right_down : right_up);
  }
}

void mouse::claim(bool taken) noexcept {
  if (taken == claimed_) {
    return;
  }
  claimed_ = taken;
  press_.reset();
  if (!taken) {
    return;
  }
  const std::uint16_t seen = buttons();
  withheld_ = buttons_;
  if ((seen & bit_of(mouse_button::left)) != 0) {
    happened(left_up);
  }
  if ((seen & bit_of(mouse_button::right)) != 0) {
    happened(right_up);
  }
}

std::optional<mouse_press> mouse::take_press() noexcept {
  const std::optional<mouse_press> taken = press_;
  press_.reset();
  return taken;
}

void mouse::happened(std::uint16_t event) noexcept {
  if ((mask_ & event) == 0) {
    return;
  }
  // One request a call: what happens before the program is called joins
  // what it is about to be told.
  const bool asked = events_ != 0;
  events_ = static_cast<std::uint16_t>(events_ | event);
  if (!asked && lines_ != nullptr) {
    lines_->raise(irq);
  }
}

void mouse::set_handler(std::uint16_t mask, std::uint16_t segment,
                        std::uint16_t offset) noexcept {
  mask_ = mask;
  handler_segment_ = segment;
  handler_offset_ = offset;
  events_ = 0;
}

std::uint16_t mouse::take_events() noexcept {
  const std::uint16_t taken = events_;
  events_ = 0;
  return taken;
}

void mouse::set_range_x(std::uint16_t from, std::uint16_t to) noexcept {
  range_x_ = {.from = std::min(from, to), .to = std::max(from, to)};
  x_ = std::clamp(x_, range_x_.from, range_x_.to);
}

void mouse::set_range_y(std::uint16_t from, std::uint16_t to) noexcept {
  range_y_ = {.from = std::min(from, to), .to = std::max(from, to)};
  y_ = std::clamp(y_, range_y_.from, range_y_.to);
}

void mouse::driver_reset() noexcept {
  x_ = virtual_width / 2u;
  y_ = virtual_height / 2u;
  hidden_ = 1;
  hot_x_ = 0;
  hot_y_ = 0;
  shape_ = arrow_masks;
  range_x_ = whole_x;
  range_y_ = whole_y;
  set_handler(0, 0, 0);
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
  x_ = std::clamp(x, range_x_.from, range_x_.to);
  y_ = std::clamp(y, range_y_.from, range_y_.to);
  if (range_x_ == whole_x) {
    // Even, because a pixel of this mode is two of the virtual screen's.
    x_ = static_cast<std::uint16_t>(x_ & ~1u);
  }
}

void mouse::set_cursor(std::int16_t hot_x, std::int16_t hot_y,
                       const masks& shape) noexcept {
  hot_x_ = hot_x;
  hot_y_ = hot_y;
  shape_ = shape;
}

void mouse::compose(std::span<std::uint8_t> pixels,
                    frame_cover& covered) const noexcept {
  covered.width = 0;
  covered.height = 0;
  if (!present_ || !shown() || pixels.size() < frame_pixels) {
    return;
  }
  const int left = static_cast<int>(x_ / 2u) - hot_x_;
  const int top = static_cast<int>(y_) - hot_y_;

  // The picture under it first, for whoever reads the screen and not
  // the frame (platform.h): the cursor's square, as much as is on the
  // frame.
  const clipped across = clip(left, cursor_size, frame_width);
  const clipped down = clip(top, cursor_size, frame_height);
  if (across.count == 0 || down.count == 0) {
    return;
  }
  covered.left = across.first;
  covered.top = down.first;
  covered.width = across.count;
  covered.height = down.count;
  for (unsigned row = 0; row < down.count; ++row) {
    for (unsigned col = 0; col < across.count; ++col) {
      covered.under[(std::size_t{row} * across.count) + col] =
          pixels[(std::size_t{down.first + row} * frame_width) + across.first +
                 col];
    }
  }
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
          (flip & bit) != 0 ? flipped_bits : std::uint8_t{0};
      pixel = static_cast<std::uint8_t>(kept ^ flipped);
    }
  }
}

void mouse::power_on() noexcept {
  buttons_ = 0;
  claimed_ = false;
  withheld_ = 0;
  press_.reset();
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
  if (withheld_ != 0) {
    out.u16(withheld_);
  }
  // A program that gave the driver neither a range nor a handler has a
  // driver with neither, and nothing more to write.
  if (range_x_ == whole_x && range_y_ == whole_y && !has_handler()) {
    return;
  }
  for (const span_of& range : {range_x_, range_y_}) {
    out.u16(range.from);
    out.u16(range.to);
  }
  out.u16(mask_);
  out.u16(handler_segment_);
  out.u16(handler_offset_);
  out.u16(events_);
}

}  // namespace amberfolio::machine
