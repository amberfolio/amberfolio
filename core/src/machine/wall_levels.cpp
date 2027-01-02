// SPDX-License-Identifier: AGPL-3.0-only
//
// wall_levels.h has the design.

#include "amberfolio/machine/wall_levels.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>

#include "amberfolio/machine/platform.h"

namespace amberfolio::machine {
namespace {

using tone = std::array<double, 4>;

/// A tone is a colour raised to this, a number an even step of which looks
/// like an even step, and then weighted by what the eye makes of red, green
/// and blue. Being there at all weighs as much as a strong green.
constexpr double tone_power = 1.8;
constexpr tone tone_weight{1.1, 1.5, 0.8, 1.5};
/// Nothing at all has the tone of a dark grey, and is not there.
constexpr double nothing_tone = 0.35;

/// From here on a drawing runs one way: how much more it changes across
/// that way than along it, and over how much it goes from not to wholly.
constexpr double grain_from = 0.35;
constexpr double grain_over = 0.45;
/// The blurs a drawing's run is judged under, along it and across.
constexpr double grain_long = 4.0;
constexpr double grain_short = 1.5;
/// A change is one that matters at this much of the average change.
constexpr double change_matters = 0.6;
/// What stands out counts for this many times its area more.
constexpr double stands_out_worth = 2.5;
/// A lone line is this long and no wider than that.
constexpr unsigned lone_length = 30;
constexpr unsigned lone_width = 2;

/// An ink may be used where it is this much of what is under the pixel, or
/// that much of what the most of it is.
constexpr double enough_share = 0.12;
constexpr double enough_of_most = 0.6;

/// Contrast is given back up to this many times, this much of it.
constexpr double most_contrast = 2.5;
constexpr double contrast_back = 0.8;

/// The two blurs the tone is kept through, and what each is worth.
constexpr std::array<double, 2> blur_spread{0.75, 1.6};
constexpr std::array<double, 2> blur_worth{0.6, 1.6};
/// A pull is nothing (a thousand-millionth) this many spreads away.
constexpr double pull_reach = 9.0;

/// What one place where a run changes colour costs, and one neighbour along
/// the line that is another colour.
constexpr double break_cost = 0.15;
/// Pixels next to one another along a run are of one patch of the drawing
/// when their tones, and how odd they are, are no further apart than this.
constexpr double patch_apart = 0.05;
constexpr double patch_odd_apart = 0.4;
constexpr double patch_line = 0.25;
constexpr unsigned shortest_run = 3;

constexpr unsigned rounds = 6;
/// A change has to be worth something, and one choice has to be better than
/// another by something, or rounding would choose: of two that are equal,
/// the first is taken, whatever they were calculated with.
constexpr double something = 1e-9;
/// More changes at once than this, and measuring afresh is less work.
constexpr std::size_t many_changes = 150;

[[nodiscard]] double square(double value) noexcept { return value * value; }

[[nodiscard]] double part(double value) noexcept {
  return std::clamp(value, 0.0, 1.0);
}

[[nodiscard]] double apart(const tone& a, const tone& b) noexcept {
  return square(a[0] - b[0]) + square(a[1] - b[1]) + square(a[2] - b[2]) +
         square(a[3] - b[3]);
}

[[nodiscard]] double dot(const tone& a, const tone& b) noexcept {
  return (a[0] * b[0]) + (a[1] * b[1]) + (a[2] * b[2]) + (a[3] * b[3]);
}

[[nodiscard]] tone less(const tone& a, const tone& b) noexcept {
  return {a[0] - b[0], a[1] - b[1], a[2] - b[2], a[3] - b[3]};
}

/// The first and one past the last of what is within `reach` of `at`.
[[nodiscard]] unsigned from_reach(unsigned at, unsigned reach) noexcept {
  return at > reach ? at - reach : 0;
}
[[nodiscard]] unsigned to_reach(unsigned at, unsigned reach,
                                unsigned length) noexcept {
  return std::min(at + reach + 1, length);
}

/// How much of `[a * parts, (a + 1) * parts)` is in `[b * whole, (b + 1) *
/// whole)`: pixel `a` of `whole` against pixel `b` of `parts`, in numbers
/// without a remainder.
[[nodiscard]] unsigned shared(unsigned a, unsigned whole, unsigned b,
                              unsigned parts) noexcept {
  const unsigned low = std::max(a * parts, b * whole);
  const unsigned high = std::min((a + 1) * parts, (b + 1) * whole);
  return high > low ? high - low : 0;
}

}  // namespace

void enlarge_twice(const drawing_in& from, const drawing_out& to) noexcept {
  for (unsigned y = 0; y < from.rows; ++y) {
    const std::uint8_t* const row =
        from.pixels + (std::size_t{y} * from.stride);
    const std::uint8_t* const above = y == 0 ? row : row - from.stride;
    const std::uint8_t* const below =
        y + 1 == from.rows ? row : row + from.stride;
    std::uint8_t* const upper = to.pixels + (std::size_t{2} * y * to.stride);
    std::uint8_t* const lower = upper + to.stride;
    for (unsigned x = 0; x < from.columns; ++x) {
      const std::uint8_t here = row[x];
      const std::uint8_t up = above[x];
      const std::uint8_t down = below[x];
      const std::uint8_t left = row[x == 0 ? 0 : x - 1];
      const std::uint8_t right = row[x + 1 == from.columns ? x : x + 1];
      const std::size_t at = std::size_t{2} * x;
      upper[at] = left == up && left != down && up != right ? up : here;
      upper[at + 1] = up == right && up != left && right != down ? right : here;
      lower[at] = down == left && down != right && left != up ? left : here;
      lower[at + 1] =
          right == down && right != up && down != left ? right : here;
    }
  }
}

void commonest_colors(const drawing_in& from, const drawing_out& to) noexcept {
  for (unsigned y = 0; y < to.rows; ++y) {
    const unsigned top = y * from.rows / to.rows;
    for (unsigned x = 0; x < to.columns; ++x) {
      std::array<unsigned, planar_colors + 1> cover{};
      for (unsigned row = top; row < from.rows; ++row) {
        const unsigned tall = shared(row, from.rows, y, to.rows);
        if (tall == 0) {
          break;
        }
        const std::uint8_t* const line =
            from.pixels + (std::size_t{row} * from.stride);
        for (unsigned column = x * from.columns / to.columns;
             column < from.columns; ++column) {
          const unsigned wide = shared(column, from.columns, x, to.columns);
          if (wide == 0) {
            break;
          }
          cover[std::min<unsigned>(line[column], planar_colors)] += tall * wide;
        }
      }
      const auto most = static_cast<unsigned>(std::ranges::max_element(cover) -
                                              cover.begin());
      to.pixels[(std::size_t{y} * to.stride) + x] =
          most < planar_colors ? static_cast<std::uint8_t>(most)
                               : wall_levels::see_through;
    }
  }
}

void wall_levels::footing::lay(unsigned from, unsigned to) noexcept {
  unsigned used = 0;
  for (unsigned small = 0; small < to; ++small) {
    unsigned large = small * from / to;
    first[small] = static_cast<std::uint8_t>(large);
    offset[small] = static_cast<std::uint8_t>(used);
    for (; large < from; ++large) {
      const unsigned both = shared(large, from, small, to);
      if (both == 0) {
        break;
      }
      weight[used++] = static_cast<double>(both) / from;
    }
    count[small] = static_cast<std::uint8_t>(large - first[small]);
  }
}

void wall_levels::pull::lay(unsigned length, double spread) noexcept {
  reach = static_cast<unsigned>(std::ceil(pull_reach * spread));
  std::array<double, largest> bell{};
  for (unsigned away = 0; away < length && away <= reach; ++away) {
    bell[away] = std::exp(-square(away) / (2.0 * square(spread)));
  }
  // What a place looks like blurred is the average round it, over what of
  // it there is: near an edge that is less.
  std::array<double, largest> whole{};
  for (unsigned at_place = 0; at_place < length; ++at_place) {
    for (unsigned other = from_reach(at_place, reach);
         other < to_reach(at_place, reach, length); ++other) {
      whole[at_place] +=
          bell[other > at_place ? other - at_place : at_place - other];
    }
  }
  for (unsigned a = 0; a < length; ++a) {
    for (unsigned b = a; b < to_reach(a, reach, length); ++b) {
      double sum = 0.0;
      for (unsigned place = from_reach(b, reach);
           place < to_reach(a, reach, length); ++place) {
        sum += bell[place > a ? place - a : a - place] *
               bell[place > b ? place - b : b - place] / square(whole[place]);
      }
      at[(std::size_t{a} * largest) + b] = sum;
      at[(std::size_t{b} * largest) + a] = sum;
    }
  }
}

double wall_levels::distance(std::size_t cell, unsigned ink) const noexcept {
  return (1.0 + (5.0 * odd_[cell])) * apart(ink_tone_[ink], close_[cell]);
}

void wall_levels::soften(const field& from, field& to, unsigned rows,
                         unsigned columns, double spread_down,
                         double spread_across) noexcept {
  std::array<double, longest_reach + 1> bell{};
  const auto lay = [&bell](double spread) noexcept {
    const unsigned reach = std::min(
        static_cast<unsigned>(std::lround(4.0 * spread)), longest_reach);
    double whole = 0.0;
    for (unsigned away = 0; away <= reach; ++away) {
      bell[away] = std::exp(-0.5 * square(away) / square(spread));
      whole += away == 0 ? bell[away] : 2.0 * bell[away];
    }
    for (unsigned away = 0; away <= reach; ++away) {
      bell[away] /= whole;
    }
    return reach;
  };

  unsigned reach = lay(spread_down);
  for (unsigned y = 0; y < rows; ++y) {
    const double* const row = from.data() + (std::size_t{y} * columns);
    double* const out = halfway_.data() + (std::size_t{y} * columns);
    for (unsigned x = 0; x < columns; ++x) {
      out[x] = row[x] * bell[0];
    }
    for (unsigned away = reach; away > 0; --away) {
      const double* const above =
          from.data() + (std::size_t{from_reach(y, away)} * columns);
      const double* const below =
          from.data() + (std::size_t{std::min(y + away, rows - 1)} * columns);
      const double much = bell[away];
      for (unsigned x = 0; x < columns; ++x) {
        out[x] += (above[x] + below[x]) * much;
      }
    }
  }

  reach = lay(spread_across);
  for (unsigned y = 0; y < rows; ++y) {
    const double* const row = halfway_.data() + (std::size_t{y} * columns);
    double* const middle = padded_.data() + reach;
    std::fill_n(padded_.data(), reach, row[0]);
    std::copy_n(row, columns, middle);
    std::fill_n(middle + columns, reach, row[columns - 1]);
    double* const out = to.data() + (std::size_t{y} * columns);
    for (unsigned x = 0; x < columns; ++x) {
      out[x] = middle[x] * bell[0];
    }
    for (unsigned away = reach; away > 0; --away) {
      const double* const left = middle - away;
      const double* const right = middle + away;
      const double much = bell[away];
      for (unsigned x = 0; x < columns; ++x) {
        out[x] += (left[x] + right[x]) * much;
      }
    }
  }
}

void wall_levels::read_inks(
    const drawing_in& from,
    const std::array<rgb, planar_colors>& look) noexcept {
  rows_ = from.rows;
  columns_ = from.columns;
  std::array<bool, inks> present{};
  for (unsigned y = 0; y < rows_; ++y) {
    for (unsigned x = 0; x < columns_; ++x) {
      present[std::min<unsigned>(
          from.pixels[(std::size_t{y} * from.stride) + x], planar_colors)] =
          true;
    }
  }
  std::array<std::uint8_t, inks> ink_of{};
  ink_count_ = 0;
  for (unsigned color = 0; color < inks; ++color) {
    if (!present[color]) {
      continue;
    }
    ink_of[color] = static_cast<std::uint8_t>(ink_count_);
    tone& made = ink_tone_[ink_count_];
    if (color == planar_colors) {
      ink_color_[ink_count_] = see_through;
      for (unsigned i = 0; i < 3; ++i) {
        made[i] = nothing_tone * tone_weight[i];
      }
      made[3] = 0.0;
    } else {
      ink_color_[ink_count_] = static_cast<std::uint8_t>(color);
      const std::array<std::uint8_t, 3> light{
          look[color].red, look[color].green, look[color].blue};
      for (unsigned i = 0; i < 3; ++i) {
        made[i] = std::pow(light[i] / 255.0, tone_power) * tone_weight[i];
      }
      made[3] = tone_weight[3];
    }
    ++ink_count_;
  }
  for (unsigned y = 0; y < rows_; ++y) {
    for (unsigned x = 0; x < columns_; ++x) {
      ink_[(std::size_t{y} * columns_) + x] = ink_of[std::min<unsigned>(
          from.pixels[(std::size_t{y} * from.stride) + x], planar_colors)];
    }
  }
}

/// Where the drawing runs down, where it runs across, and what stands out
/// against that: a change along the way it runs.
void wall_levels::find_grain() noexcept {
  const std::size_t count = std::size_t{rows_} * columns_;
  double changes = 0.0;
  for (unsigned y = 0; y < rows_; ++y) {
    for (unsigned x = 0; x < columns_; ++x) {
      const std::size_t at = (std::size_t{y} * columns_) + x;
      const auto change_to = [this, at](std::size_t other) noexcept {
        return ink_[at] == ink_[other]
                   ? 0.0
                   : apart(ink_tone_[ink_[at]], ink_tone_[ink_[other]]);
      };
      changes_down_[at] = (y == 0 ? 0.0 : change_to(at - columns_)) +
                          (y + 1 == rows_ ? 0.0 : change_to(at + columns_));
      changes_across_[at] = (x == 0 ? 0.0 : change_to(at - 1)) +
                            (x + 1 == columns_ ? 0.0 : change_to(at + 1));
      changes += changes_down_[at] + changes_across_[at];
    }
  }

  // Changing across it is what a drawing that runs down does.
  const auto runs = [this, count](field& to, const field& across,
                                  const field& along, double down_spread,
                                  double across_spread) noexcept {
    soften(across, part_, rows_, columns_, down_spread, across_spread);
    soften(along, soft_, rows_, columns_, down_spread, across_spread);
    for (std::size_t at = 0; at < count; ++at) {
      const double way =
          (part_[at] - soft_[at]) / (part_[at] + soft_[at] + 0.02);
      to[at] = part((way - grain_from) / grain_over);
    }
  };
  runs(runs_down_, changes_across_, changes_down_, grain_long, grain_short);
  runs(runs_across_, changes_down_, changes_across_, grain_short, grain_long);

  // How long the stretch of one ink through each pixel is, down and across.
  for (unsigned x = 0; x < columns_; ++x) {
    for (unsigned y = 0; y < rows_;) {
      unsigned end = y + 1;
      const auto at = [this, x](unsigned row) noexcept {
        return (std::size_t{row} * columns_) + x;
      };
      while (end < rows_ && ink_[at(end)] == ink_[at(y)]) {
        ++end;
      }
      const auto length = static_cast<std::uint8_t>(end - y);
      for (; y < end; ++y) {
        straight_down_[at(y)] = length;
      }
    }
  }
  for (unsigned y = 0; y < rows_; ++y) {
    const std::size_t row = std::size_t{y} * columns_;
    for (unsigned x = 0; x < columns_;) {
      unsigned end = x + 1;
      while (end < columns_ && ink_[row + end] == ink_[row + x]) {
        ++end;
      }
      const auto length = static_cast<std::uint8_t>(end - x);
      for (; x < end; ++x) {
        straight_across_[row + x] = length;
      }
    }
  }

  const double matters =
      (change_matters * changes / static_cast<double>(count)) + 1e-6;
  for (std::size_t at = 0; at < count; ++at) {
    lone_down_[at] = straight_down_[at] >= lone_length &&
                     straight_across_[at] <= lone_width && runs_down_[at] < 0.5;
    lone_across_[at] = straight_across_[at] >= lone_length &&
                       straight_down_[at] <= lone_width &&
                       runs_across_[at] < 0.5;
    stands_out_[at] =
        part((changes_down_[at] < matters ? 0.0 : runs_down_[at]) +
             (changes_across_[at] < matters ? 0.0 : runs_across_[at])) +
        (lone_down_[at] || lone_across_[at] ? 1.0 : 0.0);
  }
}

/// What is under each small pixel: how much of each ink, counted by area
/// for the tone to keep and with what stands out counting for more for the
/// tone to be close to.
void wall_levels::gather() noexcept {
  under_rows_.lay(rows_, tall_);
  under_columns_.lay(columns_, wide_);
  for (unsigned y = 0; y < tall_; ++y) {
    for (unsigned x = 0; x < wide_; ++x) {
      std::array<double, inks> area{};
      std::array<double, inks> noticed{};
      double noticed_whole = 0.0;
      double down = 0.0;
      double across = 0.0;
      double odd = 0.0;
      for (unsigned i = 0; i < under_rows_.count[y]; ++i) {
        const double tall = under_rows_.weight[under_rows_.offset[y] + i];
        const std::size_t row =
            std::size_t{under_rows_.first[y] + i} * columns_;
        for (unsigned j = 0; j < under_columns_.count[x]; ++j) {
          const double much =
              tall * under_columns_.weight[under_columns_.offset[x] + j];
          const std::size_t at = row + under_columns_.first[x] + j;
          const double more =
              much * (1.0 + (stands_out_worth * stands_out_[at]));
          area[ink_[at]] += much;
          noticed[ink_[at]] += more;
          noticed_whole += more;
          down += much * (runs_down_[at] + (lone_down_[at] ? 3.0 : 0.0));
          across += much * (runs_across_[at] + (lone_across_[at] ? 3.0 : 0.0));
          odd += much * stands_out_[at];
        }
      }
      const std::size_t cell = (std::size_t{y} * wide_) + x;
      tone keep{};
      tone close{};
      tone squares{};
      double most = 0.0;
      for (unsigned ink = 0; ink < ink_count_; ++ink) {
        noticed[ink] /= noticed_whole;
        most = std::max(most, noticed[ink]);
        for (unsigned i = 0; i < keep.size(); ++i) {
          const double value = ink_tone_[ink][i];
          keep[i] += area[ink] * value;
          squares[i] += area[ink] * square(value);
          close[i] += noticed[ink] * value;
        }
      }
      const double enough = std::min(enough_share, most * enough_of_most);
      std::uint32_t may = 0;
      unsigned first = 0;
      double first_much = -1.0;
      for (unsigned ink = 0; ink < ink_count_; ++ink) {
        if (noticed[ink] >= enough - something) {
          may |= std::uint32_t{1} << ink;
          if (noticed[ink] > first_much + something) {
            first_much = noticed[ink];
            first = ink;
          }
        }
      }
      allowed_[cell] = may;
      now_[cell] = static_cast<std::uint8_t>(first);
      keep_[cell] = keep;
      close_[cell] = close;
      line_down_[cell] = part(down);
      line_across_[cell] = part(across);
      odd_[cell] = part(odd * 2.0);
      spread_[cell] =
          (squares[0] - square(keep[0])) + (squares[1] - square(keep[1])) +
          (squares[2] - square(keep[2])) + (squares[3] - square(keep[3]));
    }
  }
}

void wall_levels::find_swing() noexcept {
  const std::size_t count = std::size_t{tall_} * wide_;
  std::ranges::fill_n(swing_.begin(), static_cast<std::ptrdiff_t>(count), 0.0);
  for (unsigned i = 0; i < 4; ++i) {
    for (std::size_t cell = 0; cell < count; ++cell) {
      part_[cell] = keep_[cell][i];
    }
    soften(part_, soft_, tall_, wide_, 1.2, 1.2);
    for (unsigned y = 0; y < tall_; ++y) {
      for (unsigned x = 0; x < wide_; ++x) {
        double high = -std::numeric_limits<double>::infinity();
        double low = std::numeric_limits<double>::infinity();
        for (unsigned row = from_reach(y, 2); row < to_reach(y, 2, tall_);
             ++row) {
          for (unsigned column = from_reach(x, 2);
               column < to_reach(x, 2, wide_); ++column) {
            const double value = soft_[(std::size_t{row} * wide_) + column];
            high = std::max(high, value);
            low = std::min(low, value);
          }
        }
        swing_[(std::size_t{y} * wide_) + x] += square(high - low);
      }
    }
  }
}

/// Averaging flattens speckle to one tone. Give the small drawing back the
/// contrast the large one has here, except beside a large change of tone,
/// which is not speckle, and along lines, which are kept as lines.
void wall_levels::restore_contrast() noexcept {
  const std::size_t count = std::size_t{tall_} * wide_;
  find_swing();

  // The average round each pixel goes in `room_` while it is wanted.
  for (std::size_t cell = 0; cell < count; ++cell) {
    lost_[cell] = 0.0;
  }
  for (unsigned i = 0; i < 4; ++i) {
    for (std::size_t cell = 0; cell < count; ++cell) {
      part_[cell] = keep_[cell][i];
    }
    soften(part_, soft_, tall_, wide_, 2.0, 2.0);
    for (std::size_t cell = 0; cell < count; ++cell) {
      room_[cell][i] = soft_[cell];
      lost_[cell] += square(part_[cell] - soft_[cell]);
    }
  }
  soften(lost_, lost_, tall_, wide_, 2.0, 2.0);
  soften(spread_, spread_, tall_, wide_, 2.0, 2.0);

  for (std::size_t cell = 0; cell < count; ++cell) {
    if (odd_[cell] <= 0.2) {
      const double within = std::max(spread_[cell], 0.0);
      double more =
          std::clamp(std::sqrt((within + lost_[cell]) / (lost_[cell] + 1e-4)),
                     1.0, most_contrast);
      more =
          1.0 + ((more - 1.0) * part(1.6 - (std::sqrt(swing_[cell]) / 0.25)));
      more =
          1.0 +
          ((more - 1.0) * contrast_back *
           (1.0 - part(std::max(line_down_[cell], line_across_[cell]) * 2.0)));
      for (unsigned i = 0; i < 4; ++i) {
        const double mean = room_[cell][i];
        close_[cell][i] = mean + (more * (close_[cell][i] - mean));
      }
    }
    for (unsigned i = 0; i < 4; ++i) {
      keep_[cell][i] = 0.5 * (keep_[cell][i] + close_[cell][i]);
    }
  }
}

void wall_levels::find_runs(bool down) noexcept {
  const field& along = down ? line_down_ : line_across_;
  const unsigned lines = down ? wide_ : tall_;
  const unsigned length = down ? tall_ : wide_;
  const std::size_t step = down ? wide_ : 1;
  for (unsigned line = 0; line < lines; ++line) {
    const std::size_t start = down ? line : std::size_t{line} * wide_;
    unsigned first = 0;
    for (unsigned place = 1; place <= length; ++place) {
      if (place < length) {
        const std::size_t here = start + (place * step);
        const std::size_t before = here - step;
        const bool parted =
            apart(close_[before], close_[here]) > patch_apart ||
            std::min(along[before], along[here]) < patch_line ||
            std::abs(odd_[before] - odd_[here]) > patch_odd_apart;
        if (!parted) {
          continue;
        }
      }
      if (place - first >= shortest_run) {
        runs_[run_count_++] = {.line = static_cast<std::uint8_t>(line),
                               .first = static_cast<std::uint8_t>(first),
                               .end = static_cast<std::uint8_t>(place),
                               .down = down};
        for (unsigned i = first; i < place; ++i) {
          free_[start + (i * step)] = false;
        }
      }
      first = place;
    }
  }
}

/// How wrong the tone is at every pixel, as its neighbourhood feels it:
/// the difference from the tone to keep, through each blur and back.
void wall_levels::measure_tone() noexcept {
  const std::size_t count = std::size_t{tall_} * wide_;
  std::ranges::fill_n(wrong_.begin(), static_cast<std::ptrdiff_t>(count),
                      tone{});
  for (const blur& through : blurs_) {
    const unsigned reach = through.down.reach;
    for (unsigned y = 0; y < tall_; ++y) {
      tone* const out = room_.data() + (std::size_t{y} * wide_);
      std::fill_n(out, wide_, tone{});
      for (unsigned row = from_reach(y, reach); row < to_reach(y, reach, tall_);
           ++row) {
        const double much = through.down(y, row) * through.worth;
        const std::size_t start = std::size_t{row} * wide_;
        for (unsigned x = 0; x < wide_; ++x) {
          const tone& is = ink_tone_[now_[start + x]];
          const tone& wanted = keep_[start + x];
          for (unsigned i = 0; i < 4; ++i) {
            out[x][i] += (is[i] - wanted[i]) * much;
          }
        }
      }
    }
    for (unsigned y = 0; y < tall_; ++y) {
      const std::size_t start = std::size_t{y} * wide_;
      for (unsigned x = 0; x < wide_; ++x) {
        tone sum{};
        for (unsigned column = from_reach(x, reach);
             column < to_reach(x, reach, wide_); ++column) {
          const double much = through.across(x, column);
          const tone& is = room_[start + column];
          for (unsigned i = 0; i < 4; ++i) {
            sum[i] += is[i] * much;
          }
        }
        for (unsigned i = 0; i < 4; ++i) {
          wrong_[start + x][i] += sum[i];
        }
      }
    }
  }
}

/// A pixel's tone has changed: tell its neighbourhood.
void wall_levels::feel(std::size_t cell, const tone& by) noexcept {
  const auto y = static_cast<unsigned>(cell / wide_);
  const auto x = static_cast<unsigned>(cell % wide_);
  for (const blur& through : blurs_) {
    const unsigned reach = through.down.reach;
    const unsigned left = from_reach(x, reach);
    const unsigned right = to_reach(x, reach, wide_);
    std::array<double, std::size_t{4} * largest> across{};
    std::size_t values = 0;
    for (unsigned column = left; column < right; ++column) {
      const double much = through.across(x, column) * through.worth;
      for (const double value : by) {
        across[values++] = value * much;
      }
    }
    for (unsigned row = from_reach(y, reach); row < to_reach(y, reach, tall_);
         ++row) {
      const double much = through.down(y, row);
      double* const out = wrong_[(std::size_t{row} * wide_) + left].data();
      for (std::size_t i = 0; i < values; ++i) {
        out[i] += across[i] * much;
      }
    }
  }
}

void wall_levels::begin() noexcept {
  for (std::size_t i = 0; i < blurs_.size(); ++i) {
    blurs_[i].worth = blur_worth[i];
    blurs_[i].down.lay(tall_, blur_spread[i]);
    blurs_[i].across.lay(wide_, blur_spread[i]);
  }
  std::ranges::fill_n(free_.begin(),
                      static_cast<std::ptrdiff_t>(std::size_t{tall_} * wide_),
                      true);
  run_count_ = 0;
  find_runs(true);
  find_runs(false);
  measure_tone();
}

/// Draw one ink along a whole run where it may be, or take it out and leave
/// what stood beside it: whichever makes the sum smallest, if any does.
bool wall_levels::settle_run(const run& which) noexcept {
  const unsigned length = which.end - which.first;
  const std::size_t step = which.down ? wide_ : 1;
  const std::size_t start =
      which.down ? (std::size_t{which.first} * wide_) + which.line
                 : (std::size_t{which.line} * wide_) + which.first;
  using line = std::array<std::uint8_t, largest>;
  line was{};
  line best{};
  unsigned was_breaks = 0;
  for (unsigned i = 0; i < length; ++i) {
    const std::size_t cell = start + (i * step);
    was[i] = now_[cell];
    was_breaks += i > 0 && was[i] != was[i - 1] ? 1 : 0;
    for (unsigned ink = 0; ink < ink_count_; ++ink) {
      if (allowed(cell, ink)) {
        run_distance_[ink][i] = distance(cell, ink);
      }
    }
  }

  std::array<double, 2> aside{};
  for (std::size_t i = 0; i < blurs_.size(); ++i) {
    const pull& other = which.down ? blurs_[i].across : blurs_[i].down;
    aside[i] = blurs_[i].worth * other(which.line, which.line);
  }

  double best_sum = 0.0;
  bool found = false;
  const auto judge = [&](const line& next) noexcept {
    std::array<std::uint8_t, largest> moved{};
    std::array<tone, largest> by{};
    unsigned moves = 0;
    unsigned breaks = 0;
    double sum = 0.0;
    for (unsigned i = 0; i < length; ++i) {
      breaks += i > 0 && next[i] != next[i - 1] ? 1 : 0;
      if (next[i] == was[i]) {
        continue;
      }
      by[moves] = less(ink_tone_[next[i]], ink_tone_[was[i]]);
      sum += (2.0 * dot(by[moves], wrong_[start + (i * step)])) +
             run_distance_[next[i]][i] - run_distance_[was[i]][i];
      moved[moves++] = static_cast<std::uint8_t>(which.first + i);
    }
    if (moves == 0) {
      return;
    }
    sum += break_cost *
           (static_cast<double>(breaks) - static_cast<double>(was_breaks));
    // What is left to add, the changes felt by one another, is never less
    // than nothing.
    if (sum >= best_sum - something) {
      return;
    }
    for (std::size_t i = 0; i < blurs_.size(); ++i) {
      const pull& along = which.down ? blurs_[i].down : blurs_[i].across;
      double felt = 0.0;
      for (unsigned a = 0; a < moves; ++a) {
        felt += along(moved[a], moved[a]) * dot(by[a], by[a]);
        for (unsigned b = a; b-- > 0;) {
          if (std::cmp_greater(moved[a] - moved[b], along.reach)) {
            break;
          }
          felt += 2.0 * along(moved[a], moved[b]) * dot(by[a], by[b]);
        }
      }
      sum += felt * aside[i];
    }
    if (sum < best_sum - something) {
      best_sum = sum;
      best = next;
      found = true;
    }
  };

  for (unsigned ink = 0; ink < ink_count_; ++ink) {
    unsigned places = 0;
    for (unsigned i = 0; i < length; ++i) {
      places += allowed(start + (i * step), ink) ? 1 : 0;
    }
    if (places * 2 <= length) {
      continue;
    }
    line in = was;
    line out = was;
    for (unsigned i = 0; i < length; ++i) {
      const std::size_t cell = start + (i * step);
      if (allowed(cell, ink)) {
        in[i] = static_cast<std::uint8_t>(ink);
      }
      if (was[i] != ink) {
        continue;
      }
      double nearest = std::numeric_limits<double>::infinity();
      for (unsigned other = 0; other < ink_count_; ++other) {
        if (other != ink && allowed(cell, other) &&
            run_distance_[other][i] < nearest - something) {
          nearest = run_distance_[other][i];
          out[i] = static_cast<std::uint8_t>(other);
        }
      }
    }
    judge(in);
    judge(out);
  }

  if (!found) {
    return false;
  }
  for (unsigned i = 0; i < length; ++i) {
    if (best[i] != was[i]) {
      now_[start + (i * step)] = best[i];
      feel(start + (i * step), less(ink_tone_[best[i]], ink_tone_[was[i]]));
    }
  }
  return true;
}

/// The pixels on no run, one in nine of them at a time: so far apart that
/// they can be settled side by side.
unsigned wall_levels::settle_pixels(unsigned round) noexcept {
  unsigned moved = 0;
  for (unsigned turn = 0; turn < 9; ++turn) {
    const unsigned place = ((turn * 4) + round) % 9;
    std::size_t count = 0;
    for (unsigned y = place / 3; y < tall_; y += 3) {
      const double down = blurs_[0].worth * blurs_[0].down(y, y);
      const double down_wide = blurs_[1].worth * blurs_[1].down(y, y);
      for (unsigned x = place % 3; x < wide_; x += 3) {
        const std::size_t cell = (std::size_t{y} * wide_) + x;
        // One ink alone is settled already.
        if (!free_[cell] || (allowed_[cell] & (allowed_[cell] - 1)) == 0) {
          continue;
        }
        const double alone = (down * blurs_[0].across(x, x)) +
                             (down_wide * blurs_[1].across(x, x));
        const unsigned is = now_[cell];
        // At an edge a pixel is its own neighbour, as it is now.
        const unsigned up = y == 0 ? is : now_[cell - wide_];
        const unsigned below = y + 1 == tall_ ? is : now_[cell + wide_];
        const unsigned left = x == 0 ? is : now_[cell - 1];
        const unsigned right = x + 1 == wide_ ? is : now_[cell + 1];
        const auto links = [&](unsigned ink) noexcept {
          return break_cost *
                 ((line_down_[cell] *
                   ((up != ink ? 1.0 : 0.0) + (below != ink ? 1.0 : 0.0))) +
                  (line_across_[cell] *
                   ((left != ink ? 1.0 : 0.0) + (right != ink ? 1.0 : 0.0))));
        };
        const double from = distance(cell, is) + links(is);
        double best = 0.0;
        unsigned next = is;
        for (unsigned ink = 0; ink < ink_count_; ++ink) {
          if (ink == is || !allowed(cell, ink)) {
            continue;
          }
          const tone by = less(ink_tone_[ink], ink_tone_[is]);
          const double sum = (2.0 * dot(by, wrong_[cell])) +
                             (alone * dot(by, by)) + distance(cell, ink) +
                             links(ink) - from;
          if (sum < best - something) {
            best = sum;
            next = ink;
          }
        }
        if (next != is) {
          changes_[count++] = {.cell = static_cast<std::uint16_t>(cell),
                               .ink = static_cast<std::uint8_t>(next)};
        }
      }
    }
    const bool afresh = count > many_changes;
    for (const change& one : std::span{changes_}.first(count)) {
      const unsigned is = now_[one.cell];
      now_[one.cell] = one.ink;
      if (!afresh) {
        feel(one.cell, less(ink_tone_[one.ink], ink_tone_[is]));
      }
    }
    if (afresh) {
      measure_tone();
    }
    moved += static_cast<unsigned>(count);
  }
  return moved;
}

void wall_levels::make(const drawing_in& from,
                       const std::array<rgb, planar_colors>& look,
                       const drawing_out& to) noexcept {
  read_inks(from, look);
  tall_ = to.rows;
  wide_ = to.columns;
  const bool same = tall_ == rows_ && wide_ == columns_;
  if (same || ink_count_ == 1) {
    for (unsigned y = 0; y < tall_; ++y) {
      for (unsigned x = 0; x < wide_; ++x) {
        to.pixels[(std::size_t{y} * to.stride) + x] =
            ink_color_[same ? ink_[(std::size_t{y} * columns_) + x] : 0];
      }
    }
    return;
  }

  find_grain();
  gather();
  restore_contrast();
  begin();
  for (unsigned round = 0; round < rounds; ++round) {
    bool moved = false;
    for (std::size_t i = 0; i < run_count_; ++i) {
      const bool settled =
          settle_run(runs_[round % 2 == 0 ? i : run_count_ - 1 - i]);
      moved = moved || settled;
    }
    if (settle_pixels(round) == 0 && !moved) {
      break;
    }
  }
  for (unsigned y = 0; y < tall_; ++y) {
    for (unsigned x = 0; x < wide_; ++x) {
      to.pixels[(std::size_t{y} * to.stride) + x] =
          ink_color_[now_[(std::size_t{y} * wide_) + x]];
    }
  }
}

}  // namespace amberfolio::machine
