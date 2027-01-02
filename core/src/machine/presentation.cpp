// SPDX-License-Identifier: AGPL-3.0-only
//
// presentation.h has the design. Here: where the program's border runs, the
// one rule every bordered screen is widened by, and the order a picture is
// put together in.

#include "amberfolio/machine/presentation.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/wide_field.h"
#include "seam_builtin.h"

namespace amberfolio::machine {
namespace {

constexpr unsigned cell = 8;
constexpr unsigned columns = picture_border::columns;
constexpr unsigned rows = picture_border::rows;
constexpr unsigned extra_cells = wide_picture_extra / cell;
static_assert(extra_cells * cell == wide_picture_extra);

/// The program's background, and past its sixteen colours the ones this
/// picture adds: a black that is always black.
constexpr std::uint8_t paper = 0;
constexpr std::uint8_t always_black = planar_colors;

/// The two screens whose left panel is a window on a place, by the column
/// their divider stands in: the adventuring screen and a fight.
constexpr unsigned adventure_divider = 16;
constexpr unsigned adventure_foot = 16;
constexpr unsigned fight_divider = 22;
constexpr unsigned fight_foot = 22;
constexpr unsigned panel_left = cell;
constexpr unsigned panel_top = cell;

/// A cell of a frame: where its first pixel is.
[[nodiscard]] constexpr std::size_t cell_at(unsigned column,
                                            unsigned row) noexcept {
  return (std::size_t{row} * cell * frame_width) + (std::size_t{column} * cell);
}

[[nodiscard]] bool same_cell(std::span<const std::uint8_t> frame, std::size_t a,
                             std::size_t b) noexcept {
  for (unsigned y = 0; y < cell; ++y) {
    for (unsigned x = 0; x < cell; ++x) {
      if (frame[a + (std::size_t{y} * frame_width) + x] !=
          frame[b + (std::size_t{y} * frame_width) + x]) {
        return false;
      }
    }
  }
  return true;
}

[[nodiscard]] bool one_colour(std::span<const std::uint8_t> frame,
                              std::size_t a) noexcept {
  for (unsigned y = 0; y < cell; ++y) {
    for (unsigned x = 0; x < cell; ++x) {
      if (frame[a + (std::size_t{y} * frame_width) + x] != frame[a]) {
        return false;
      }
    }
  }
  return true;
}

/// The three pictures the border is made of, where the top left corner of
/// the screen shows them.
constexpr std::size_t corner_cell = cell_at(0, 0);
constexpr std::size_t along_cell = cell_at(1, 0);
constexpr std::size_t down_cell = cell_at(0, 1);

[[nodiscard]] bool runs_along(std::span<const std::uint8_t> frame,
                              unsigned row) noexcept {
  if (!same_cell(frame, cell_at(0, row), corner_cell) ||
      !same_cell(frame, cell_at(columns - 1, row), corner_cell)) {
    return false;
  }
  for (unsigned x = 1; x + 1 < columns; ++x) {
    const std::size_t at = cell_at(x, row);
    if (!same_cell(frame, at, along_cell) &&
        !same_cell(frame, at, corner_cell)) {
      return false;
    }
  }
  return true;
}

[[nodiscard]] bool runs_down(std::span<const std::uint8_t> frame,
                             unsigned column, unsigned row) noexcept {
  const std::size_t at = cell_at(column, row);
  return same_cell(frame, at, down_cell) || same_cell(frame, at, corner_cell);
}

[[nodiscard]] bool is_adventure(const picture_border& border) noexcept {
  return border.present && border.divider == adventure_divider &&
         border.divider_foot == adventure_foot;
}

[[nodiscard]] bool is_fight(const picture_border& border) noexcept {
  return border.present && border.divider == fight_divider &&
         border.divider_foot == fight_foot;
}

}  // namespace

picture_border find_border(std::span<const std::uint8_t> frame) noexcept {
  picture_border out{};
  if (frame.size() < frame_pixels || one_colour(frame, corner_cell) ||
      one_colour(frame, along_cell) || one_colour(frame, down_cell) ||
      same_cell(frame, corner_cell, along_cell) ||
      same_cell(frame, corner_cell, down_cell) ||
      same_cell(frame, along_cell, down_cell) || !runs_along(frame, 0)) {
    return out;
  }
  unsigned foot = rows - 1;
  while (foot > 1 && !runs_along(frame, foot)) {
    --foot;
  }
  if (foot <= 1) {
    return out;
  }
  for (unsigned y = 1; y < foot; ++y) {
    if (!runs_down(frame, 0, y) || !runs_down(frame, columns - 1, y)) {
      return out;
    }
  }
  out.present = true;
  out.foot = static_cast<std::uint8_t>(foot);
  for (unsigned x = 2; x + 2 < columns; ++x) {
    if (!same_cell(frame, cell_at(x, 0), corner_cell) ||
        !same_cell(frame, cell_at(x, 1), down_cell)) {
      continue;
    }
    unsigned y = 1;
    while (y < foot && same_cell(frame, cell_at(x, y), down_cell)) {
      ++y;
    }
    out.divider = static_cast<std::uint8_t>(x);
    out.divider_foot = static_cast<std::uint8_t>(y);
    break;
  }
  return out;
}

void widen_frame(std::span<const std::uint8_t> frame,
                 const picture_border& border, std::uint8_t surround,
                 std::span<std::uint8_t> out) noexcept {
  if (frame.size() < frame_pixels ||
      out.size() < std::size_t{wide_picture_width} * frame_height) {
    return;
  }
  if (!border.present) {
    constexpr unsigned side = wide_picture_extra / 2;
    for (unsigned y = 0; y < frame_height; ++y) {
      const auto from =
          frame.subspan(std::size_t{y} * frame_width, frame_width);
      const auto to =
          out.subspan(std::size_t{y} * wide_picture_width, wide_picture_width);
      std::ranges::fill(to, surround);
      std::ranges::copy(from, to.begin() + side);
    }
    return;
  }

  // Each row of cells is cut once, and what is right of the cut moves to
  // the right: at the divider where there is one, before the border's right
  // side below that, and not at all under the box. The gap carries the
  // border on where the border runs along to it, and is paper elsewhere.
  for (unsigned row = 0; row < rows; ++row) {
    unsigned cut = columns;
    if (border.divider != 0 && row <= border.divider_foot) {
      cut = border.divider;
    } else if (row <= border.foot) {
      cut = columns - 1;
    }
    const bool carried =
        cut < columns && same_cell(frame, cell_at(cut - 1, row), along_cell);
    for (unsigned line = 0; line < cell; ++line) {
      const unsigned y = (row * cell) + line;
      const auto from =
          frame.subspan(std::size_t{y} * frame_width, frame_width);
      const auto to =
          out.subspan(std::size_t{y} * wide_picture_width, wide_picture_width);
      const std::size_t kept = std::size_t{cut} * cell;
      std::ranges::copy(from.first(kept), to.begin());
      std::ranges::copy(
          from.subspan(kept),
          to.begin() + static_cast<std::ptrdiff_t>(kept + wide_picture_extra));
      for (unsigned x = 0; x < wide_picture_extra; ++x) {
        to[kept + x] =
            carried ? frame[along_cell + (std::size_t{line} * frame_width) +
                            (x % cell)]
                    : paper;
      }
    }
  }
}

presentation::switches presentation::read_switches() const noexcept {
  const seam_engine& seams = box_->seams();
  return {.smooth = seams.armed(smooth_view_id),
          .wide = seams.armed(widescreen_id)};
}

void presentation::read_palette() noexcept {
  const std::span<const rgb> from = box_->display().palette();
  std::ranges::copy(from, palette_.begin());
  palette_[always_black] = {};
}

void presentation::settle_border(std::span<const std::uint8_t> frame) noexcept {
  // A screen is drawn over the one before it, border first or border last,
  // and for a frame or a few the border is in pieces. Laying those frames
  // out by themselves would throw the whole picture sideways and back, so
  // one that is not whole counts only once it stands still, or has gone on
  // for longer than any screen takes.
  constexpr unsigned still_frames = 3;
  constexpr unsigned longest_draw = 45;
  const picture_border found = find_border(frame);
  const bool still = std::ranges::equal(frame.first(frame_pixels), before_);
  std::ranges::copy(frame.first(frame_pixels), before_.begin());
  if (found.present || found == border_ || !border_.present) {
    border_ = found;
    unsettled_ = 0;
    return;
  }
  unsettled_ += still ? longest_draw / still_frames : 1U;
  if (unsettled_ >= longest_draw) {
    border_ = found;
    unsettled_ = 0;
  }
}

bool presentation::compose() {
  const switches now = read_switches();
  const std::uint64_t generation = box_->display().generation();
  if (composed_ && generation == generation_ && now == shown_) {
    return false;
  }
  composed_ = true;
  generation_ = generation;
  shown_ = now;
  if (plain()) {
    border_ = {};
    unsettled_ = 0;
    field_.forget();
    painter_.forget();
    return true;
  }

  const std::span<const std::uint8_t> frame = box_->display().pixels();
  read_palette();
  settle_border(frame);
  if (!shown_.wide) {
    std::ranges::copy(frame, pixels_.begin());
    return true;
  }
  widen_frame(frame, border_, always_black, pixels_);

  // The window on a place, in its wider panel: in the middle of it, with
  // what is beside it where that is known.
  const bool adventure = is_adventure(border_);
  const bool fight = is_fight(border_);
  if (!adventure && !fight) {
    field_.forget();
    return true;
  }
  const unsigned window = adventure ? overland_window : fight_window;
  std::array<std::uint8_t, std::size_t{field_side_width} * fight_window> left{};
  std::array<std::uint8_t, std::size_t{field_side_width} * fight_window>
      right{};
  const field_sides sides{
      .left = std::span(left).first(std::size_t{field_side_width} * window),
      .right = std::span(right).first(std::size_t{field_side_width} * window)};
  const bool painted = adventure ? field_.overland(*box_, frame, sides)
                                 : field_.fight(*box_, frame, sides);
  for (unsigned y = 0; y < window; ++y) {
    const auto to = std::span(pixels_).subspan(
        (std::size_t{panel_top + y} * wide_picture_width) + panel_left,
        std::size_t{window} + wide_picture_extra);
    std::ranges::fill(to, paper);
    const auto from = frame.subspan(
        (std::size_t{panel_top + y} * frame_width) + panel_left, window);
    std::ranges::copy(from, to.begin() + field_side_width);
    if (painted) {
      const std::size_t at = std::size_t{y} * field_side_width;
      std::ranges::copy(sides.left.subspan(at, field_side_width), to.begin());
      std::ranges::copy(sides.right.subspan(at, field_side_width),
                        to.end() - field_side_width);
    }
  }
  return true;
}

unsigned presentation::width() const noexcept {
  return shown_.wide ? wide_picture_width : frame_width;
}

std::span<const std::uint8_t> presentation::pixels() const noexcept {
  if (plain()) {
    return box_->display().pixels();
  }
  return std::span(pixels_).first(std::size_t{width()} * height());
}

std::span<const rgb> presentation::palette() const noexcept {
  return plain() ? box_->display().palette() : std::span<const rgb>(palette_);
}

presentation::place presentation::machine_pixel(unsigned x,
                                                unsigned y) const noexcept {
  const unsigned down = std::min(y, frame_height - 1U);
  if (!shown_.wide) {
    return {.x = std::min(x, frame_width - 1U), .y = down};
  }
  constexpr unsigned side = wide_picture_extra / 2;
  if (!border_.present) {
    return {.x = std::clamp(x, side, side + frame_width - 1U) - side,
            .y = down};
  }
  const bool panel = is_adventure(border_) || is_fight(border_);
  const unsigned row = down / cell;
  const bool divided = border_.divider != 0 && row <= border_.divider_foot;
  const unsigned cut = divided               ? border_.divider * cell
                       : row <= border_.foot ? (columns - 1) * cell
                                             : frame_width;
  if (x >= cut + wide_picture_extra) {
    return {.x = std::min(x - wide_picture_extra, frame_width - 1U), .y = down};
  }
  if (panel && divided && x >= panel_left) {
    return {.x = std::clamp(x, panel_left + side, cut + side - 1U) - side,
            .y = down};
  }
  return {.x = std::min(x, cut - 1U), .y = down};
}

}  // namespace amberfolio::machine
