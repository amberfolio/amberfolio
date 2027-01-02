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
#include "amberfolio/machine/street_reader.h"
#include "amberfolio/machine/street_view.h"
#include "amberfolio/machine/street_walk.h"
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

/// Whether two cells are the same picture, by their insides: what stands
/// beside the border may reach a pixel into it, as a selection's block does
/// with its margin (`modern-controls`).
[[nodiscard]] bool same_cell(std::span<const std::uint8_t> frame, std::size_t a,
                             std::size_t b) noexcept {
  for (unsigned y = 1; y + 1 < cell; ++y) {
    for (unsigned x = 1; x + 1 < cell; ++x) {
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
  // The program writes over its own border where a line of a list is a
  // letter too long for the box.
  constexpr unsigned most_broken = 4;
  unsigned broken = 0;
  for (unsigned y = 1; y < foot; ++y) {
    broken += runs_down(frame, 0, y) ? 0U : 1U;
    broken += runs_down(frame, columns - 1, y) ? 0U : 1U;
  }
  if (broken > most_broken) {
    return out;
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
    } else if (row <= border.foot && runs_down(frame, columns - 1, row)) {
      cut = columns - 1;
    }
    // A line that is written over the side stays whole, and the side is
    // where it belongs.
    const bool side_gone = cut == columns && row <= border.foot;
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
      if (side_gone) {
        std::ranges::copy(
            frame.subspan(down_cell + (std::size_t{line} * frame_width), cell),
            to.end() - cell);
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

bool presentation::settle_border(std::span<const std::uint8_t> frame) noexcept {
  // A screen is drawn over the one before it, border first or border last,
  // and for a frame or a few the border is in pieces. Laid out by what is
  // there, those pieces would fly about the picture. So a frame that has no
  // whole border counts only once it stands still, or has gone on for
  // longer than any screen takes.
  constexpr unsigned still_frames = 3;
  constexpr unsigned longest_draw = 45;
  const picture_border found = find_border(frame);
  const bool still = std::ranges::equal(frame.first(frame_pixels), before_);
  std::ranges::copy(frame.first(frame_pixels), before_.begin());
  if (!found.present && border_.present) {
    unsettled_ += still ? longest_draw / still_frames : 1U;
    if (unsettled_ < longest_draw) {
      return false;
    }
  }
  border_ = found;
  unsettled_ = 0;
  return true;
}

void presentation::forget_street() noexcept {
  window_.forget();
  walk_.stand({});
  painter_.forget();
  street_known_ = false;
  view_stands_ = false;
}

presentation::panel presentation::follow_street(
    std::span<const std::uint8_t> frame, double seconds) noexcept {
  const street_reading now = read_party(*box_);
  for (unsigned y = 0; y < street_window_side; ++y) {
    std::ranges::copy(
        frame.subspan((std::size_t{street_window_top + y} * frame_width) +
                          street_window_left,
                      street_window_side),
        in_window_.begin() +
            static_cast<std::ptrdiff_t>(std::size_t{y} * street_window_side));
  }
  if (now.up) {
    draw_street_window(*box_, now.party, described_);
  }
  const street_window::shows showing =
      window_.judge({.on_street = now.up,
                     .figure = now.figure,
                     .picture = now.picture,
                     .known = street_known_ && now.party == walk_.there()},
                    in_window_, described_);

  if (window_.sure()) {
    // The window is the street the numbers describe, so this is the time to
    // believe them: between two places there is half of each in memory.
    read_street(*box_, read_);
    if (!street_known_ || read_ != street_) {
      street_ = read_;
      painter_.set_street(street_);
      view_stands_ = false;
    }
    if (!street_known_ || !walk_.go(now.party)) {
      walk_.stand(now.party);
      painter_.forget();
      view_stands_ = false;
    }
    street_known_ = true;
  } else if (showing != street_window::shows::picture && street_known_) {
    // It set off. It is taken along before the program has drawn anything,
    // and a party that is suddenly somewhere else waits for the program.
    (void)walk_.go(now.party);
  }

  if (!now.up) {
    walk_.stand(walk_.there());
    return panel::picture;
  }
  if (walk_.moving()) {
    // A walk is finished before what was met at its end is shown.
    walk_.pass(seconds);
    view_stands_ = false;
    return panel::street;
  }
  switch (showing) {
    case street_window::shows::street:
      return panel::street;
    case street_window::shows::figure:
      return panel::figure;
    case street_window::shows::picture:
      break;
  }
  return street_known_ ? panel::picture_in_street : panel::picture;
}

void presentation::draw_street(unsigned across) noexcept {
  // Pixels of small drawings to make in one picture: what there is time for
  // while nothing moves, and beside drawing a street.
  constexpr std::size_t at_rest = 2048;
  constexpr std::size_t on_the_way = 1000;
  if (view_stands_ && view_width_ == across) {
    (void)painter_.prepare(at_rest);
    return;
  }
  const bool finished = painter_.draw(walk_.eye(), walk_.sight(), across,
                                      walk_.hold(), view_, on_the_way);
  (void)painter_.prepare(on_the_way);
  view_width_ = across;
  view_stands_ = finished && !walk_.moving();
}

void presentation::draw_figure(unsigned across) noexcept {
  // The window over the whole height of the view: everything in it was
  // drawn about its middle row, which is the height the eye is at, so that
  // is the same figure a little nearer.
  constexpr unsigned high = street_view_height;
  const std::span<const std::uint8_t> figure = window_.figure();
  const unsigned left = (across - high) / 2U;
  for (unsigned y = 0; y < high; ++y) {
    const unsigned row = ((2U * y) + 1U) * street_window_side / (2U * high);
    for (unsigned x = 0; x < high; ++x) {
      const unsigned column =
          ((2U * x) + 1U) * street_window_side / (2U * high);
      const std::uint8_t colour =
          figure[(std::size_t{row} * street_window_side) + column];
      if (colour != street_window::nobody) {
        pixels_[(std::size_t{panel_top + y} * width()) + panel_left + left +
                x] = colour;
      }
    }
  }
}

void presentation::fill_street_panel(std::span<const std::uint8_t> frame,
                                     panel what) noexcept {
  const unsigned across = shown_.wide ? street_view_wide : street_view_narrow;
  if (what != panel::picture) {
    draw_street(across);
    for (unsigned y = 0; y < street_view_height; ++y) {
      std::ranges::copy(
          std::span(view_).subspan(std::size_t{y} * across, across),
          pixels_.begin() +
              static_cast<std::ptrdiff_t>(
                  (std::size_t{panel_top + y} * width()) + panel_left));
    }
  }
  if (what == panel::figure) {
    draw_figure(across);
  }
  if (what != panel::picture_in_street) {
    return;
  }
  // The program's own frame round its window, and what is in it.
  constexpr unsigned framed = street_window_side + (2U * cell);
  constexpr unsigned framed_left = street_window_left - cell;
  constexpr unsigned framed_top = street_window_top - cell;
  const unsigned at = panel_left + ((across - framed) / 2U);
  for (unsigned y = framed_top; y < framed_top + framed; ++y) {
    std::ranges::copy(
        frame.subspan((std::size_t{y} * frame_width) + framed_left, framed),
        pixels_.begin() +
            static_cast<std::ptrdiff_t>((std::size_t{y} * width()) + at));
  }
}

void presentation::fill_field_panel(std::span<const std::uint8_t> frame,
                                    unsigned window) noexcept {
  const std::size_t size = std::size_t{field_side_width} * window;
  const field_sides sides{.left = std::span(left_).first(size),
                          .right = std::span(right_).first(size)};
  const bool painted = window == overland_window
                           ? field_.overland(*box_, frame, sides)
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
}

bool presentation::compose() {
  const switches now = read_switches();
  const framebuffer& display = box_->display();
  const std::uint64_t generation = display.generation();
  if (composed_ && generation == generation_ && now == shown_) {
    return false;
  }
  const ticks completed = display.completed_at();
  const bool follows = composed_ && completed >= completed_at_;
  const double seconds = follows
                             ? static_cast<double>(completed - completed_at_) /
                                   static_cast<double>(pit_input_hz)
                             : 0.0;
  const bool was_smooth = shown_.smooth;
  const bool switched = now != shown_;
  composed_ = true;
  generation_ = generation;
  completed_at_ = completed;
  shown_ = now;
  if (!follows || plain()) {
    // Another run, or nobody looking: nothing that was true still is.
    border_ = {};
    unsettled_ = 0;
    field_.forget();
    forget_street();
  }
  if (plain()) {
    return true;
  }
  if (!shown_.smooth && was_smooth) {
    forget_street();
  }

  const std::span<const std::uint8_t> frame = display.pixels();
  if (shown_.wide && !settle_border(frame) && !switched) {
    // Half a screen: the last whole one stands a moment longer.
    return false;
  }
  read_palette();
  if (!shown_.wide) {
    border_ = find_border(frame);
  }
  if (shown_.wide) {
    widen_frame(frame, border_, always_black, pixels_);
  } else {
    std::ranges::copy(frame, pixels_.begin());
  }

  const bool adventure = is_adventure(border_);
  const bool fight = is_fight(border_);
  panel what = panel::picture;
  if (adventure && shown_.smooth) {
    what = follow_street(frame, seconds);
  } else if (shown_.smooth) {
    window_.forget();
    walk_.stand(walk_.there());
  }
  if (shown_.wide && (adventure || fight)) {
    fill_field_panel(frame, adventure ? overland_window : fight_window);
  } else {
    field_.forget();
  }
  if (what != panel::picture) {
    fill_street_panel(frame, what);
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
  const bool windowed = is_adventure(border_) || is_fight(border_);
  const unsigned row = down / cell;
  const bool divided = border_.divider != 0 && row <= border_.divider_foot;
  const unsigned cut = divided               ? border_.divider * cell
                       : row <= border_.foot ? (columns - 1) * cell
                                             : frame_width;
  if (x >= cut + wide_picture_extra) {
    return {.x = std::min(x - wide_picture_extra, frame_width - 1U), .y = down};
  }
  if (windowed && divided && x >= panel_left) {
    return {.x = std::clamp(x, panel_left + side, cut + side - 1U) - side,
            .y = down};
  }
  return {.x = std::min(x, cut - 1U), .y = down};
}

}  // namespace amberfolio::machine
