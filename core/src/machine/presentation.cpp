// SPDX-License-Identifier: AGPL-3.0-only
//
// presentation.h has the design. Here: where the program's border runs, the
// one rule every bordered screen is widened by, and the order a picture is
// put together in.

#include "amberfolio/machine/presentation.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/mouse.h"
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
constexpr unsigned most_extra_cells = wide_picture_extra / cell;
static_assert(is_picture_width(wide_picture_width));
static_assert(field_side_width == wide_picture_extra / 2);
static_assert(street_view_wide == street_view_narrow + wide_picture_extra);

/// The program's background.
constexpr std::uint8_t paper = 0;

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

/// Some of a frame's cells, and whether another is the same picture as one
/// of them.
class cell_pictures {
 public:
  [[nodiscard]] bool has(std::span<const std::uint8_t> frame,
                         std::size_t cell_there) const noexcept {
    return std::any_of(
        cells_.begin(), cells_.begin() + count_,
        [&](std::size_t one) { return same_cell(frame, one, cell_there); });
  }
  /// False when there are as many already as a border is made of.
  bool add(std::span<const std::uint8_t> frame,
           std::size_t cell_there) noexcept {
    if (has(frame, cell_there)) {
      return true;
    }
    if (count_ == most) {
      return false;
    }
    cells_[count_++] = cell_there;
    return true;
  }

 private:
  static constexpr std::ptrdiff_t most = 8;
  std::array<std::size_t, most> cells_{};
  std::ptrdiff_t count_{};
};

/// What a frame's border is made of, if it has one.
struct border_pictures {
  cell_pictures along;
  cell_pictures down;
  /// The rows of cells it runs along.
  std::array<bool, rows> runs_along{};

  /// Whether the box has its right side in this row.
  [[nodiscard]] bool side_at(std::span<const std::uint8_t> frame,
                             unsigned row) const noexcept {
    return runs_along[row] || down.has(frame, cell_at(columns - 1, row));
  }
};

/// Whether this is a picture of one of the box's upper corners, and not the
/// same as what runs between them.
[[nodiscard]] bool is_corner(std::span<const std::uint8_t> frame,
                             std::size_t one) noexcept {
  return !same_cell(frame, one, cell_at(1, 0)) &&
         (same_cell(frame, one, cell_at(0, 0)) ||
          same_cell(frame, one, cell_at(columns - 1, 0)));
}

/// Look at the top edge and the two sides. False when the top edge is no
/// border.
[[nodiscard]] bool look_for_border(std::span<const std::uint8_t> frame,
                                   border_pictures& out) noexcept {
  for (unsigned x = 0; x < columns; ++x) {
    if (one_colour(frame, cell_at(x, 0)) ||
        !out.along.add(frame, cell_at(x, 0))) {
      return false;
    }
  }
  // Where a divider meets a row there may be a picture that is nowhere else.
  constexpr unsigned most_joints = 2;
  for (unsigned y = 0; y < rows; ++y) {
    unsigned others = 0;
    for (unsigned x = 1; x + 1 < columns && others <= most_joints; ++x) {
      others += out.along.has(frame, cell_at(x, y)) ? 0U : 1U;
    }
    out.runs_along[y] = others <= most_joints;
  }
  // It is one cell thick: a picture can have a pattern all over it.
  if (out.runs_along[1]) {
    return false;
  }
  const auto side_cell = [](unsigned i) {
    return cell_at(i % 2U == 0 ? 0 : columns - 1, i / 2U);
  };
  for (unsigned i = 0; i < 2 * rows; ++i) {
    const std::size_t one = side_cell(i);
    if (out.runs_along[i / 2U] || one_colour(frame, one)) {
      continue;
    }
    for (unsigned j = i + 1; j < 2 * rows; ++j) {
      if (!out.runs_along[j / 2U] && same_cell(frame, one, side_cell(j))) {
        // One picture too many is a side with something written over it.
        (void)out.down.add(frame, one);
        break;
      }
    }
  }
  return true;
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
  border_pictures made_of;
  if (frame.size() < frame_pixels || !look_for_border(frame, made_of)) {
    return out;
  }
  unsigned foot = rows - 1;
  while (foot > 1 && !made_of.runs_along[foot]) {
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
    if (!made_of.runs_along[y]) {
      broken += made_of.down.has(frame, cell_at(0, y)) ? 0U : 1U;
      broken += made_of.down.has(frame, cell_at(columns - 1, y)) ? 0U : 1U;
    }
  }
  if (broken > most_broken) {
    return out;
  }
  out.present = true;
  out.foot = static_cast<std::uint8_t>(foot);
  for (unsigned x = 2; x + 2 < columns; ++x) {
    unsigned y = 1;
    while (y < foot && made_of.down.has(frame, cell_at(x, y))) {
      ++y;
    }
    if (y > 1) {
      out.divider = static_cast<std::uint8_t>(x);
      out.divider_foot = static_cast<std::uint8_t>(y);
      return out;
    }
  }
  // A picture across the whole of the box goes up to both sides of it, and
  // is paper there in few places or none.
  unsigned shelf = 1;
  unsigned blank = 0;
  while (shelf < foot && !made_of.runs_along[shelf]) {
    for (const unsigned x : {1U, columns - 2}) {
      const std::size_t one = cell_at(x, shelf);
      blank += frame[one] == paper && one_colour(frame, one) ? 1U : 0U;
    }
    ++shelf;
  }
  if (shelf > 1 && shelf < foot && blank * 4 < shelf) {
    out.shelf = static_cast<std::uint8_t>(shelf);
  }
  return out;
}

void widen_frame(std::span<const std::uint8_t> frame,
                 const picture_border& border, std::uint8_t surround,
                 std::span<std::uint8_t> out) noexcept {
  const auto across = static_cast<unsigned>(out.size() / frame_height);
  if (frame.size() < frame_pixels || out.size() % frame_height != 0 ||
      !is_picture_width(across)) {
    return;
  }
  const unsigned extra = across - frame_width;
  const unsigned extra_cells = extra / cell;
  const unsigned half = extra / 2;
  border_pictures made_of;
  if (extra == 0 || !border.present || !look_for_border(frame, made_of)) {
    for (unsigned y = 0; y < frame_height; ++y) {
      const auto from =
          frame.subspan(std::size_t{y} * frame_width, frame_width);
      const auto to = out.subspan(std::size_t{y} * across, across);
      std::ranges::fill(to, surround);
      std::ranges::copy(from, to.begin() + half);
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
    } else if (row <= border.foot && made_of.side_at(frame, row)) {
      cut = columns - 1;
    }
    // A line that is written over the side stays whole, and the side is
    // where it belongs.
    const bool side_gone = cut == columns && row <= border.foot;
    const std::size_t side = made_of.down.has(frame, cell_at(0, row))
                                 ? cell_at(0, row)
                                 : cell_at(0, 1);
    // What the border is made of along the gap is what it is before it, for
    // a border that is not the same all along: as much of that again, with
    // no corner in it.
    std::array<std::size_t, most_extra_cells> gap{};
    unsigned again = 0;
    while (again < extra_cells && again < cut && cut < columns &&
           made_of.along.has(frame, cell_at(cut - 1 - again, row)) &&
           (again != 0 || !is_corner(frame, cell_at(cut - 1, row)))) {
      ++again;
    }
    for (unsigned i = 0; i < extra_cells && again != 0; ++i) {
      const std::size_t one =
          cell_at(again == extra_cells ? cut - extra_cells + i : cut - 1, row);
      gap[i] = is_corner(frame, one) ? cell_at(cut - 1, row) : one;
    }
    const bool pictured = row > 0 && row < border.shelf;
    for (unsigned line = 0; line < cell; ++line) {
      const unsigned y = (row * cell) + line;
      const auto from =
          frame.subspan(std::size_t{y} * frame_width, frame_width);
      const auto to = out.subspan(std::size_t{y} * across, across);
      const std::size_t kept = std::size_t{cut} * cell;
      std::ranges::copy(from.first(kept), to.begin());
      std::ranges::copy(from.subspan(kept),
                        to.begin() + static_cast<std::ptrdiff_t>(kept + extra));
      for (unsigned x = 0; x < extra; ++x) {
        to[kept + x] =
            again != 0 ? frame[gap[x / cell] +
                               (std::size_t{line} * frame_width) + (x % cell)]
                       : paper;
      }
      if (side_gone) {
        std::ranges::copy(
            frame.subspan(side + (std::size_t{line} * frame_width), cell),
            to.end() - cell);
      }
      if (pictured) {
        const auto inside =
            to.subspan(cell, to.size() - (std::size_t{2} * cell));
        std::ranges::fill(inside, surround);
        std::ranges::copy(from.subspan(cell, frame_width - (2U * cell)),
                          inside.begin() + half);
      }
    }
  }
}

presentation::switches presentation::read_switches() const noexcept {
  const seam_engine& seams = box_->seams();
  const bool widescreen = seams.armed(widescreen_id);
  return {.smooth = seams.armed(smooth_view_id),
          .widescreen = widescreen,
          .across = widescreen ? wide_width_ : frame_width};
}

bool presentation::set_wide_width(unsigned width) noexcept {
  if (!is_picture_width(width)) {
    return false;
  }
  wide_width_ = width;
  return true;
}

void presentation::read_palette(std::span<const std::uint8_t> frame) noexcept {
  const framebuffer& display = box_->display();
  std::array<rgb, palette_entries> now{};
  std::ranges::copy(display.palette(), now.begin());
  // The first entry past the frame's own, or one of its own that is black
  // now or that no pixel has.
  std::size_t black = display.colors();
  if (black == palette_entries) {
    std::array<bool, palette_entries> used{};
    for (const std::uint8_t pixel : frame) {
      used[pixel] = true;
    }
    black = 0;
    while (black < palette_entries && now[black] != rgb{}) {
      ++black;
    }
    if (black == palette_entries) {
      black = static_cast<std::size_t>(std::ranges::find(used, false) -
                                       used.begin()) %
              palette_entries;
    }
  }
  now[black] = {};
  black_ = static_cast<std::uint8_t>(black);
  if (now != palette_) {
    palette_ = now;
    ++fine_changes_;
  }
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
  street_known_ = false;
}

presentation::panel presentation::follow_street(
    std::span<const std::uint8_t> frame, double seconds) noexcept {
  const street_reading now = read_party(*box_);
  bool redrawn = false;
  for (unsigned y = 0; y < street_window_side; ++y) {
    const auto from = frame.subspan(
        (std::size_t{street_window_top + y} * frame_width) + street_window_left,
        street_window_side);
    const auto to =
        std::span(in_window_)
            .subspan(std::size_t{y} * street_window_side, street_window_side);
    redrawn |= !std::ranges::equal(from, to);
    std::ranges::copy(from, to.begin());
  }
  if (now.up) {
    draw_street_window(*box_, now.party, described_);
  } else if (!redrawn && street_known_ &&
             (showing_ == panel::street || showing_ == panel::figure)) {
    // A fight or a camp is in memory a moment before it is on the screen, and
    // until the program draws in its window the street is what is there.
    if (walk_.moving()) {
      walk_.pass(seconds);
      ++fine_changes_;
    }
    return showing_;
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
      ++fine_changes_;
    }
    if (!street_known_ || !walk_.go(now.party)) {
      walk_.stand(now.party);
      ++fine_changes_;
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
    ++fine_changes_;
    return panel::street;
  }
  if (showing == street_window::shows::street) {
    return panel::street;
  }
  // What stands in front of the street is the program's, and may move.
  fine_changes_ += redrawn ? 1U : 0U;
  if (showing == street_window::shows::figure) {
    return panel::figure;
  }
  return street_known_ ? panel::picture_in_street : panel::picture;
}

fine_part presentation::fine_in(unsigned across, unsigned down) const noexcept {
  if (showing_ == panel::picture || across < width() || down < height()) {
    return {};
  }
  // The window's pixels whose middle is over the picture's pixels from `at`
  // on begin at this one.
  const auto first = [](unsigned at, unsigned of, unsigned in) noexcept {
    return static_cast<unsigned>(((std::uint64_t{2} * at * in) + of - 1U) /
                                 (std::uint64_t{2} * of));
  };
  fine_part out{.left = first(panel_left, width(), across),
                .top = first(panel_top, height(), down)};
  out.across = first(panel_left + street_width(), width(), across) - out.left;
  out.down = first(panel_top + street_view_height, height(), down) - out.top;
  return out.down <= street_most_rows ? out : fine_part{};
}

void presentation::draw_fine(unsigned across, unsigned down,
                             std::span<fine_pixel> out) noexcept {
  const fine_part part = fine_in(across, down);
  if (part.across == 0 || out.size() < std::size_t{part.across} * part.down) {
    return;
  }
  painter_.draw(walk_.eye(), walk_.sight(),
                showing_ == panel::figure ? window_.figure()
                                          : std::span<const street_color>{},
                {.across = street_width(),
                 .columns = part.across,
                 .rows = part.down,
                 .pixels = out});
  // What is over the street, as the picture has it: the program's own frame
  // round its window with what is in it, and its cursor.
  constexpr unsigned framed = street_window_side + (2U * cell);
  const unsigned left = panel_left + ((street_width() - framed) / 2U);
  constexpr unsigned top = street_window_top - cell;
  const bool pictured = showing_ == panel::picture_in_street;
  const auto under = [](unsigned at, unsigned in, unsigned of) noexcept {
    return static_cast<unsigned>(((std::uint64_t{2} * at) + 1U) * of /
                                 (std::uint64_t{2} * in));
  };
  const auto shown = [this](unsigned number) noexcept {
    const rgb color = palette_[number];
    return std::bit_cast<fine_pixel>(
        std::array<std::uint8_t, 4>{color.red, color.green, color.blue, 0xFF});
  };
  for (unsigned y = 0; y < part.down; ++y) {
    const unsigned row = under(part.top + y, down, height());
    const bool in_frame = pictured && row - top < framed;
    const unsigned in_cursor = row - static_cast<unsigned>(cursor_.top);
    const bool pointed = cursor_.shown && in_cursor < mouse::cursor_size;
    if (!in_frame && !pointed) {
      continue;
    }
    for (unsigned x = 0; x < part.across; ++x) {
      fine_pixel& to = out[(std::size_t{y} * part.across) + x];
      const unsigned column = under(part.left + x, across, width());
      if (in_frame && column - left < framed) {
        to = shown(pixels_[(std::size_t{row} * width()) + column]);
        continue;
      }
      const unsigned at = column - static_cast<unsigned>(cursor_.left);
      if (!pointed || at >= mouse::cursor_size) {
        continue;
      }
      const mouse::ink ink = mouse::ink_at(cursor_.shape, at, in_cursor);
      if (!ink.keeps) {
        to = shown(ink.flips);
      } else if (ink.flips != 0) {
        // There is no number here to turn the bits of.
        constexpr std::array<std::uint8_t, 4> light{0xFF, 0xFF, 0xFF, 0};
        to ^= std::bit_cast<fine_pixel>(light);
      }
    }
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
  // The sides are painted for the widest picture there is. A narrower one has
  // the part of them that is next to the window.
  const unsigned side = extra() / 2;
  for (unsigned y = 0; y < window; ++y) {
    const auto to = std::span(pixels_).subspan(
        (std::size_t{panel_top + y} * width()) + panel_left,
        std::size_t{window} + extra());
    std::ranges::fill(to, paper);
    const auto from = frame.subspan(
        (std::size_t{panel_top + y} * frame_width) + panel_left, window);
    std::ranges::copy(from, to.begin() + side);
    if (painted) {
      const std::size_t at = std::size_t{y} * field_side_width;
      std::ranges::copy(sides.left.subspan(at, field_side_width).last(side),
                        to.begin());
      std::ranges::copy(sides.right.subspan(at, side), to.end() - side);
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
  const panel was_showing = showing_;
  const bool switched = now != shown_;
  if (now.across != shown_.across) {
    // Where the hand was is a place in a picture of another width.
    hand_ = {};
  }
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
    showing_ = panel::picture;
    return true;
  }
  if (!shown_.smooth && was_smooth) {
    forget_street();
  }

  // The program's own picture, without the cursor the machine drew over it.
  std::ranges::copy(display.pixels(), frame_.begin());
  const frame_cover& covered = display.covered();
  for (unsigned y = 0; y < covered.height; ++y) {
    std::ranges::copy(
        std::span(covered.under)
            .subspan(std::size_t{y} * covered.width, covered.width),
        frame_.begin() +
            static_cast<std::ptrdiff_t>(
                ((std::size_t{covered.top} + y) * frame_width) + covered.left));
  }
  const std::span<const std::uint8_t> frame = frame_;
  if (wide() && !settle_border(frame) && !switched) {
    // Half a screen: the last whole one stands a moment longer.
    return false;
  }
  read_palette(display.pixels());
  if (!wide()) {
    border_ = find_border(frame);
  }
  widen_frame(frame, border_, black_,
              std::span(pixels_).first(std::size_t{width()} * height()));

  const bool adventure = is_adventure(border_);
  const bool fight = is_fight(border_);
  if (adventure && shown_.smooth) {
    showing_ = follow_street(frame, seconds);
  } else {
    showing_ = panel::picture;
    if (shown_.smooth) {
      window_.forget();
      walk_.stand(walk_.there());
    }
  }
  if (showing_ != was_showing || switched) {
    ++fine_changes_;
  }
  if (wide() && (adventure || fight)) {
    fill_field_panel(frame, adventure ? overland_window : fight_window);
  } else {
    field_.forget();
  }
  const cursor now_at = find_cursor();
  fine_changes_ += now_at != cursor_ ? 1U : 0U;
  cursor_ = now_at;
  if (cursor_.shown) {
    draw_cursor();
  }
  return true;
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

presentation::row_of_cells presentation::row_at(unsigned y) const noexcept {
  const unsigned row = y / cell;
  if (row > 0 && row < border_.shelf) {
    return {.pictured = true, .cut = frame_width};
  }
  const bool divided = border_.divider != 0 && row <= border_.divider_foot;
  return {.windowed = divided && (is_adventure(border_) || is_fight(border_)),
          .cut = divided               ? border_.divider * cell
                 : row <= border_.foot ? (columns - 1) * cell
                                       : frame_width};
}

presentation::place presentation::machine_pixel(unsigned x,
                                                unsigned y) const noexcept {
  const auto told = [this, x](unsigned column, unsigned row) noexcept {
    hand_ = {.shown = x, .told = column};
    return place{.x = column, .y = row};
  };
  const unsigned down = std::min(y, frame_height - 1U);
  if (!wide()) {
    return told(std::min(x, frame_width - 1U), down);
  }
  const unsigned side = extra() / 2;
  if (!border_.present) {
    return told(std::clamp(x, side, side + frame_width - 1U) - side, down);
  }
  const row_of_cells row = row_at(down);
  if (row.pictured && x >= cell && x < width() - cell) {
    constexpr unsigned last = frame_width - cell - 1U;
    return told(std::clamp(x, cell + side, last + side) - side, down);
  }
  if (row.pictured || x >= row.cut + extra()) {
    // The sides of the box a picture is in are where they were.
    return told(x < cell ? x : std::min(x - extra(), frame_width - 1U), down);
  }
  if (row.windowed && x >= panel_left) {
    return told(std::clamp(x, panel_left + side, row.cut + side - 1U) - side,
                down);
  }
  return told(std::min(x, row.cut - 1U), down);
}

presentation::place presentation::picture_pixel(unsigned x,
                                                unsigned y) const noexcept {
  if (!wide()) {
    return {.x = x, .y = y};
  }
  const unsigned side = extra() / 2;
  if (!border_.present) {
    return {.x = x + side, .y = y};
  }
  const row_of_cells row = row_at(y);
  if (row.pictured && x >= cell) {
    return {.x = x + (x < frame_width - cell ? side : extra()), .y = y};
  }
  if (x >= row.cut) {
    return {.x = x + extra(), .y = y};
  }
  return {.x = x + (row.windowed && x >= panel_left ? side : 0U), .y = y};
}

presentation::cursor presentation::find_cursor() const noexcept {
  if (box_->display().covered().width == 0 || !box_->pointer().present()) {
    return {};
  }
  const mouse& pointer = box_->pointer();
  // The driver's screen is twice as wide as the frame.
  const unsigned x = pointer.x() / 2U;
  place at = picture_pixel(x, pointer.y());
  if (hand_.told == x) {
    at.x = hand_.shown;
  }
  return {.shown = true,
          .left = static_cast<int>(at.x) - pointer.hot_x(),
          .top = static_cast<int>(at.y) - pointer.hot_y(),
          .shape = pointer.cursor()};
}

void presentation::draw_cursor() noexcept {
  for (unsigned row = 0; row < mouse::cursor_size; ++row) {
    const int y = cursor_.top + static_cast<int>(row);
    for (unsigned column = 0; column < mouse::cursor_size; ++column) {
      const int x = cursor_.left + static_cast<int>(column);
      if (x < 0 || y < 0 || std::cmp_greater_equal(x, width()) ||
          std::cmp_greater_equal(y, height())) {
        continue;
      }
      std::uint8_t& pixel = pixels_[(static_cast<std::size_t>(y) * width()) +
                                    static_cast<std::size_t>(x)];
      pixel = mouse::ink_at(cursor_.shape, column, row).over(pixel);
    }
  }
}

}  // namespace amberfolio::machine
