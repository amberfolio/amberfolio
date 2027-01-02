// SPDX-License-Identifier: AGPL-3.0-only
//
// street_view.h has the design.

#include "amberfolio/machine/street_view.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>
#include <utility>

namespace amberfolio::machine {
namespace {

/// The part of a wall's picture above the wall.
constexpr std::size_t above_pixels =
    std::size_t{wall_art_above} * wall_art_side;

/// Nearer than this is as near as anything gets.
constexpr double nearest = 1e-3;

/// How often a column is halved to find an edge in it.
constexpr unsigned most_halvings = 4;

/// The whole number nearest to one that is not below nought.
[[nodiscard]] constexpr unsigned rounded(double value) noexcept {
  return (static_cast<unsigned>(value * 2.0) + 1U) / 2U;
}
/// From light to a byte of a pixel: the curve displays are made for, in
/// steps small enough that no byte is left out, each the byte of its middle.
constexpr std::size_t light_steps = 8192;
[[nodiscard]] float light_from_byte(std::uint8_t value) noexcept {
  const float part = static_cast<float>(value) / 255.0F;
  return part <= 0.04045F ? part / 12.92F
                          : std::pow((part + 0.055F) / 1.055F, 2.4F);
}
[[nodiscard]] std::uint8_t byte_from_light(float value) noexcept {
  const float part = value <= 0.0031308F
                         ? value * 12.92F
                         : (1.055F * std::pow(value, 1.0F / 2.4F)) - 0.055F;
  return static_cast<std::uint8_t>(std::lround(part * 255.0F));
}
using byte_table = std::array<std::uint8_t, light_steps + 1>;
[[nodiscard]] const byte_table& bytes() noexcept {
  static const byte_table table = [] {
    byte_table out{};
    for (std::size_t i = 0; i < out.size(); ++i) {
      out[i] = byte_from_light(
          std::min((static_cast<float>(i) + 0.5F) / light_steps, 1.0F));
    }
    return out;
  }();
  return table;
}
[[nodiscard]] fine_pixel pixel_from(const light& of,
                                    const byte_table& table) noexcept {
  const auto byte = [&table](float value) noexcept {
    return table[static_cast<std::size_t>(std::clamp(value, 0.0F, 1.0F) *
                                          light_steps)];
  };
  return std::bit_cast<fine_pixel>(std::array<std::uint8_t, 4>{
      byte(of.red), byte(of.green), byte(of.blue), 0xFF});
}

void add(light& to, const light& what, float much) noexcept {
  to.red += what.red * much;
  to.green += what.green * much;
  to.blue += what.blue * much;
  to.there += what.there * much;
}

/// Put something in front of what is there.
void cover(light& to, const light& with, float shown) noexcept {
  const float left = 1.0F - (with.there * shown);
  to.red = (to.red * left) + (with.red * shown);
  to.green = (to.green * left) + (with.green * shown);
  to.blue = (to.blue * left) + (with.blue * shown);
  to.there = (to.there * left) + (with.there * shown);
}

/// Lay a column of blocks over a column of pixels, the first block's upper
/// edge at `top` and each `tall` high, every pixel by what covers it.
void lay(std::span<const light> blocks, double top, double tall, float shown,
         std::span<light> to) noexcept {
  const auto end = static_cast<double>(to.size());
  const double foot = top + (tall * static_cast<double>(blocks.size()));
  if (foot <= 0.0 || top >= end || !(tall > 0.0)) {
    return;
  }
  std::size_t block =
      top < 0.0
          ? std::min(blocks.size() - 1, static_cast<std::size_t>(-top / tall))
          : 0;
  double from = std::max(top, 0.0);
  auto row = static_cast<std::size_t>(from);
  // The pixel an edge runs through, as far as it has been filled.
  light mixed{};
  for (; block < blocks.size() && row < to.size(); ++block) {
    const light& color = blocks[block];
    const double until =
        std::min(top + (tall * static_cast<double>(block + 1)), end);
    if (until <= from) {
      continue;
    }
    const auto last = static_cast<std::size_t>(until);
    if (last == row) {
      add(mixed, color, static_cast<float>(until - from));
      from = until;
      continue;
    }
    add(mixed, color, static_cast<float>(static_cast<double>(row + 1) - from));
    cover(to[row], mixed, shown);
    if (color.there > 0.0F) {
      if (color.there * shown >= 1.0F) {
        std::ranges::fill(to.subspan(row + 1, last - row - 1), color);
      } else {
        for (light& under : to.subspan(row + 1, last - row - 1)) {
          cover(under, color, shown);
        }
      }
    }
    row = last;
    mixed = {};
    add(mixed, color, static_cast<float>(until - static_cast<double>(last)));
    from = until;
  }
  if (row < to.size()) {
    cover(to[row], mixed, shown);
  }
}

/// Counted light: three colors in one word, each 21 bits of it, as sums of
/// `full` counts for all the light there is, times `weight` in all. Changes
/// of it may be less than nothing and still add up, whatever they borrow of
/// one another on the way.
constexpr unsigned lane = 21;
constexpr std::uint64_t full = light_steps - 1;
constexpr unsigned weight = 256;
constexpr unsigned weight_bits = 8;
static_assert(full * weight < (std::uint64_t{1} << lane));
constexpr std::uint64_t lanes(std::uint64_t each) noexcept {
  return each | (each << lane) | (each << (2 * lane));
}
[[nodiscard]] std::uint64_t counted(const light& of) noexcept {
  const auto count = [](float value) {
    return static_cast<std::uint64_t>(
        std::lround(value * static_cast<float>(full)));
  };
  return count(of.red) | (count(of.green) << lane) |
         (count(of.blue) << (2 * lane));
}
/// A weighted sum, without its weight.
[[nodiscard]] std::uint64_t mean_of(std::uint64_t sum, unsigned bits) noexcept {
  return (sum >> bits) & lanes(light_steps - 1);
}
[[nodiscard]] fine_pixel pixel_from(std::uint64_t sum,
                                    const byte_table& table) noexcept {
  const auto byte = [&](unsigned which) noexcept {
    return table[(sum >> ((which * lane) + weight_bits)) & (light_steps - 1)];
  };
  return std::bit_cast<fine_pixel>(
      std::array<std::uint8_t, 4>{byte(0), byte(1), byte(2), 0xFF});
}
[[nodiscard]] light light_from(std::uint64_t sum) noexcept {
  constexpr float all = 1.0F / static_cast<float>(full * weight);
  const auto part = [&](unsigned which) noexcept {
    constexpr std::uint64_t one = (std::uint64_t{1} << lane) - 1;
    return static_cast<float>(
               static_cast<std::int32_t>((sum >> (which * lane)) & one)) *
           all;
  };
  return {.red = part(0), .green = part(1), .blue = part(2), .there = 1.0F};
}

/// A column of blocks out of a picture kept column by column: what is
/// between `left` and `right` of its columns, each by how much of it.
void gather(std::span<const street_color> upright, std::size_t rows,
            double left, double right, std::span<const light> lights,
            std::span<light> out) noexcept {
  const std::size_t columns = upright.size() / rows;
  const auto most = static_cast<double>(columns);
  const double low = std::clamp(std::min(left, right), 0.0, most);
  const double high = std::clamp(std::max(left, right), 0.0, most);
  const std::size_t first =
      std::min(static_cast<std::size_t>(low), columns - 1);
  const std::size_t last =
      std::max(first + 1, static_cast<std::size_t>(std::ceil(high)));
  if (last == first + 1) {
    for (std::size_t row = 0; row < rows; ++row) {
      out[row] = lights[upright[(first * rows) + row]];
    }
    return;
  }
  std::ranges::fill(out.first(rows), light{});
  for (std::size_t column = first; column < last; ++column) {
    const auto at = static_cast<double>(column);
    const auto much = static_cast<float>(
        (std::min(high, at + 1.0) - std::max(low, at)) / (high - low));
    for (std::size_t row = 0; row < rows; ++row) {
      add(out[row], lights[upright[(column * rows) + row]], much);
    }
  }
}

}  // namespace

light light_of(rgb color) noexcept {
  return {.red = light_from_byte(color.red),
          .green = light_from_byte(color.green),
          .blue = light_from_byte(color.blue),
          .there = 1.0F};
}

fine_pixel pixel_of(const light& of) noexcept {
  return pixel_from(of, bytes());
}

street_eye street_eye_at(unsigned x, unsigned y, unsigned facing) noexcept {
  const double angle = (facing & 7U) * (std::numbers::pi / 4.0);
  return {.x = x + 0.5 - (street_eye_back * std::sin(angle)),
          .y = y + 0.5 + (street_eye_back * std::cos(angle)),
          .angle = angle};
}

street_sight street_sight_at(unsigned x, unsigned y, unsigned ahead) noexcept {
  street_sight out{};
  for (unsigned row = 0; row < out.size(); ++row) {
    for (unsigned column = 0; column < out[row].size(); ++column) {
      const int dx = static_cast<int>(column) - 1 - static_cast<int>(x);
      const int dy = static_cast<int>(row) - 1 - static_cast<int>(y);
      const int away = std::max(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy);
      out[row][column] = std::cmp_less(away, ahead) ? 1.0F : 0.0F;
    }
  }
  return out;
}

street_sight street_sight_between(const street_sight& from,
                                  const street_sight& to, double t) noexcept {
  street_sight out{};
  const auto part = static_cast<float>(std::clamp(t, 0.0, 1.0));
  for (std::size_t row = 0; row < out.size(); ++row) {
    for (std::size_t column = 0; column < out[row].size(); ++column) {
      out[row][column] =
          ((1.0F - part) * from[row][column]) + (part * to[row][column]);
    }
  }
  return out;
}

street_painter::street_painter() noexcept { set_street(place_); }

void street_painter::set_street(const street& place) noexcept {
  place_ = place;
  for (unsigned color = 0; color < palette_entries; ++color) {
    lights_[color] = light_of(place_.colors[color]);
    counts_[color] = counted(lights_[color]);
  }
  set_backdrop();
  for (unsigned kind = 0; kind < street_kinds; ++kind) {
    const auto& pixels = place_.walls[kind].pixels;
    solid_[kind] = std::ranges::all_of(
        std::span{pixels}.subspan(above_pixels),
        [](street_color pixel) { return pixel < wall_see_through; });
    for (std::size_t row = 0; row < wall_art_rows; ++row) {
      for (std::size_t column = 0; column < wall_art_side; ++column) {
        const street_color pixel = pixels[(row * wall_art_side) + column];
        upright_[kind][(column * wall_art_rows) + row] =
            std::min(pixel, wall_see_through);
      }
    }
  }
}

void street_painter::set_plane(bool ceiling, plane& out) noexcept {
  lay_paving(place_.backdrop, ceiling, place_.colors, out.blocks);
  const auto mean_of_four = [](std::uint64_t sum) {
    return mean_of(sum + lanes(2), 2);
  };
  std::size_t from = 0;
  std::size_t to = 0;
  for (unsigned side = paving_side / 2; side >= paving_side >> 3U; side /= 2) {
    const std::size_t under = std::size_t{2} * side;
    for (std::size_t at = 0; at < std::size_t{side} * side; ++at) {
      const std::size_t corner = ((at / side) * 2 * under) + ((at % side) * 2);
      std::uint64_t sum = 0;
      for (const std::size_t block :
           {corner, corner + 1, corner + under, corner + under + 1}) {
        sum += to == 0 ? counts_[out.blocks[block]] : out.coarse[from + block];
      }
      out.coarse[to + at] = mean_of_four(sum);
    }
    from = to;
    to += std::size_t{side} * side;
  }
  // Few enough to add up in one word.
  constexpr std::size_t last = std::size_t{11} * 11;
  static_assert(last < weight);
  std::uint64_t sum = 0;
  for (const std::uint64_t some : std::span(out.coarse).last<last>()) {
    sum += some;
  }
  constexpr std::uint64_t one = (std::uint64_t{1} << lane) - 1;
  out.all = 0;
  for (const unsigned at : {0U, lane, 2 * lane}) {
    out.all |= (((sum >> at) & one) / last) << at;
  }
}

void street_painter::set_backdrop() noexcept {
  const street_backdrop& all = place_.backdrop;
  const auto plain = [&](unsigned from, unsigned end) {
    for (unsigned row = from; row < end; ++row) {
      if (!backdrop_row_is_plain(all, row)) {
        return false;
      }
    }
    return true;
  };
  const bool marked = std::ranges::any_of(
      all.marks, [](const sky_mark& mark) { return mark.columns != 0; });
  above_ = !marked && plain(0, backdrop_horizon) ? backing::lines
           : all.roofed                          ? backing::plane
                                                 : backing::sky;
  below_ =
      plain(backdrop_horizon, backdrop_rows) ? backing::lines : backing::plane;
  // The horizon's own rows, or all there are on a side that is nothing but
  // lines. What is above them may be plain too, and is the sky then.
  constexpr unsigned most_lines = 6;
  horizon_top_ = backdrop_horizon;
  while (horizon_top_ > backdrop_horizon - most_lines &&
         backdrop_row_is_plain(all, horizon_top_ - 1)) {
    --horizon_top_;
  }
  const auto color = [&](unsigned row) {
    return all.pixels[std::size_t{row} * backdrop_rows];
  };
  while (horizon_top_ < backdrop_horizon &&
         backdrop_row_is_plain(all, horizon_top_ - 1) &&
         color(horizon_top_) == color(horizon_top_ - 1)) {
    ++horizon_top_;
  }
  horizon_foot_ = backdrop_horizon;
  while (horizon_foot_ < backdrop_horizon + most_lines &&
         backdrop_row_is_plain(all, horizon_foot_)) {
    ++horizon_foot_;
  }
  if (above_ == backing::lines) {
    horizon_top_ = 0;
  }
  if (below_ == backing::lines) {
    horizon_foot_ = backdrop_rows;
  }
  if (above_ == backing::sky) {
    lay_sky(all, place_.colors, sky_);
  }
  if (above_ == backing::plane) {
    set_plane(true, ceiling_);
  }
  if (below_ == backing::plane) {
    set_plane(false, ground_);
  }
}

void street_painter::add_edge(double at, std::uint64_t change,
                              unsigned much) noexcept {
  const int row = static_cast<int>(at);
  const unsigned below = rounded((row + 1 - at) * much);
  edges_[static_cast<unsigned>(row)] += change * below;
  edges_[static_cast<unsigned>(row) + 1U] += change * (much - below);
}

void street_painter::lay_plane(const view& from, double column, const plane& of,
                               bool above, double until) noexcept {
  constexpr double unreached = 1e30;
  constexpr double one_square = 0x1p40;
  const street_eye& eye = from.eye;
  const double aside = (column - from.middle_column) / from.wide;
  const double toward_x = from.ahead_x - (from.ahead_y * aside);
  const double toward_y = from.ahead_y + (from.ahead_x * aside);
  const double half = from.tall / 2.0;
  const double each_x = toward_x == 0.0 ? unreached : std::abs(1.0 / toward_x);
  const double each_y = toward_y == 0.0 ? unreached : std::abs(1.0 / toward_y);

  // From the nearest block on, every edge the line crosses is a change from
  // one color to another, so many rows from the middle.
  std::uint64_t here = 0;
  const auto change = [&](double rows, std::uint64_t next) {
    add_edge(above ? from.middle_row - rows : from.middle_row + rows,
             above ? next - here : here - next, weight / 2);
    here = next;
  };

  double away = half / (from.rows - from.middle_row);
  const double end = until > 0.0 ? half / until : unreached;
  if (away >= end) {
    return;
  }
  std::size_t means = 0;
  for (unsigned level = 0; level < plane::levels && away < end; ++level) {
    const int side = static_cast<int>(paving_side >> level);
    // As far as a block is this much of a pixel high.
    constexpr double least = 0.4;
    const double reach = std::min(std::sqrt(half / (side * least)), end);
    if (away < reach) {
      const double x = (eye.x + (away * toward_x)) * side;
      const double y = (eye.y + (away * toward_y)) * side;
      const double floor_x = std::floor(x);
      const double floor_y = std::floor(y);
      const auto within = [side](double at) {
        return static_cast<int>(at - (std::floor(at / side) * side));
      };
      // Across and down the square, the one in blocks and the other in rows
      // of them.
      const int all = side * side;
      int across = within(floor_x);
      int down = within(floor_y) * side;
      const int step_x = toward_x < 0.0 ? -1 : 1;
      const int step_y = toward_y < 0.0 ? -side : side;
      // How far it is to the next edge each way, in whole numbers, which
      // are quicker to tell apart.
      const auto steps = [](double squares) {
        constexpr double most = 1e6;
        return static_cast<std::int64_t>(std::min(squares, most) * one_square);
      };
      const std::int64_t block_x = steps(each_x / side);
      const std::int64_t block_y = steps(each_y / side);
      std::int64_t next_x =
          steps(away + ((step_x < 0 ? x - floor_x : floor_x + 1.0 - x) *
                        each_x / side));
      std::int64_t next_y =
          steps(away + ((step_y < 0 ? y - floor_y : floor_y + 1.0 - y) *
                        each_y / side));
      const std::int64_t last = steps(reach);
      const auto color = [&] {
        const std::size_t block =
            static_cast<std::size_t>(down) + static_cast<std::size_t>(across);
        return level == 0 ? counts_[of.blocks[block]]
                          : of.coarse[means + block];
      };
      change(half / away, color());
      while (true) {
        // Which way the next edge is is anybody's guess, so there is no
        // branch on it: all ones, or nothing.
        const std::int64_t sideways = -std::int64_t{next_x < next_y};
        const std::int64_t at = std::min(next_x, next_y);
        if (at >= last) {
          break;
        }
        next_x += block_x & sideways;
        next_y += block_y & ~sideways;
        across += step_x & static_cast<int>(sideways);
        down += step_y & static_cast<int>(~sideways);
        across += across < 0 ? side : 0;
        across -= across >= side ? side : 0;
        down += down < 0 ? all : 0;
        down -= down >= all ? all : 0;
        change(half * one_square / static_cast<double>(at), color());
      }
      away = reach;
    }
    means += level == 0 ? 0 : static_cast<std::size_t>(side) * side;
  }
  if (away < end) {
    change(half / away, of.all);
  }
  change(until, 0);
}

void street_painter::lay_sky_to(const view& from, unsigned column,
                                double foot) noexcept {
  constexpr double turn = 2.0 * std::numbers::pi;
  const auto around = [&](double at) {
    const double aside = (at - from.middle_column) / from.wide;
    return ((from.eye.angle + std::atan(aside)) / turn * sky_columns) +
           sky_north;
  };
  double left = around(column);
  const double before = std::floor(left / sky_columns) * sky_columns;
  left -= before;
  const double right = around(column + 1.0) - before;

  // The sky's columns there are in this one, and how much of each.
  std::array<std::uint64_t, backdrop_horizon> blocks{};
  unsigned given = 0;
  for (auto one = static_cast<std::size_t>(left); given < weight; ++one) {
    const double part = (static_cast<double>(one + 1) - left) / (right - left);
    const unsigned now = part >= 1.0 ? weight : rounded(part * weight);
    for (unsigned row = 0; row < backdrop_horizon; ++row) {
      blocks[row] +=
          counts_[sky_[((one % sky_columns) * backdrop_horizon) + row]] *
          (now - given);
    }
    given = now;
  }
  // The rows above the horizon's own are all the way up from there.
  const double tall =
      from.middle_row *
      (1.0 - (2.0 * (backdrop_horizon - horizon_top_) / street_view_height)) /
      horizon_top_;
  std::uint64_t here = 0;
  for (unsigned row = 0; row < horizon_top_ && tall * row < foot; ++row) {
    const std::uint64_t next = mean_of(blocks[row], weight_bits);
    if (next != here) {
      add_edge(tall * row, next - here, weight);
      here = next;
    }
  }
  add_edge(foot, 0 - here, weight);
}

void street_painter::open_up(const view& from, unsigned column,
                             double behind) noexcept {
  // Nothing is to be seen behind a wall, give or take a pixel.
  const double hidden =
      std::clamp((from.tall * behind / 2.0) - 1.0, 0.0, from.middle_row);
  const double tall = from.middle_row * 2.0 / street_view_height;
  const double top = above_ == backing::lines
                         ? from.middle_row
                         : tall * (backdrop_horizon - horizon_top_);
  const double foot = below_ == backing::lines
                          ? from.rows - from.middle_row
                          : tall * (horizon_foot_ - backdrop_horizon);
  const auto planes = [&](const plane& of, bool above, double until) {
    constexpr double quarter = 0.25;
    lay_plane(from, column + quarter, of, above, until);
    lay_plane(from, column + 1.0 - quarter, of, above, until);
  };
  if (above_ == backing::sky) {
    lay_sky_to(from, column, from.middle_row - std::max(top, hidden));
  } else if (above_ == backing::plane) {
    planes(ceiling_, true, std::max(top, hidden));
  }
  if (below_ == backing::plane) {
    planes(ground_, false, std::max(foot, hidden));
  }
  if (hidden < std::max(top, foot)) {
    // The first line and the last go on as far as there is anything.
    std::uint64_t here = 0;
    for (unsigned row = horizon_top_; row < horizon_foot_; ++row) {
      const std::uint64_t next =
          counts_[place_.backdrop.pixels[std::size_t{row} * backdrop_rows]];
      if (next != here) {
        add_edge(row == horizon_top_
                     ? from.middle_row - top
                     : from.middle_row + (tall * (static_cast<double>(row) -
                                                  backdrop_horizon)),
                 next - here, weight);
        here = next;
      }
    }
    add_edge(from.middle_row + foot, 0 - here, weight);
  }

  const byte_table& table = bytes();
  std::uint64_t sum = 0;
  std::uint64_t last = 0;
  fine_pixel pixel = pixel_from(sum, table);
  for (unsigned row = 0; row < from.rows; ++row) {
    sum += edges_[row];
    edges_[row] = 0;
    if (sum != last) {
      last = sum;
      pixel = pixel_from(sum, table);
    }
    open_counts_[row] = sum;
    open_pixels_[row] = pixel;
  }
  edges_[from.rows] = 0;
  edges_[from.rows + std::size_t{1}] = 0;
}

void street_painter::read_open(const extent& in) noexcept {
  std::uint64_t sum = 0;
  light color = light_from(sum);
  for (unsigned row = in.first; row < in.last; ++row) {
    if (open_counts_[row] != sum) {
      sum = open_counts_[row];
      color = light_from(sum);
    }
    open_[row] = color;
  }
}

street_painter::line street_painter::look(const view& from,
                                          double column) const noexcept {
  constexpr int side = street_side;
  constexpr double unreached = 1e30;
  const street_eye& eye = from.eye;
  const double aside = (column - from.middle_column) / from.wide;
  const double toward_x = from.ahead_x - (from.ahead_y * aside);
  const double toward_y = from.ahead_y + (from.ahead_x * aside);
  int x = static_cast<int>(std::floor(eye.x));
  int y = static_cast<int>(std::floor(eye.y));
  const int step_x = toward_x < 0.0 ? -1 : 1;
  const int step_y = toward_y < 0.0 ? -1 : 1;
  const double each_x = toward_x == 0.0 ? unreached : std::abs(1.0 / toward_x);
  const double each_y = toward_y == 0.0 ? unreached : std::abs(1.0 / toward_y);
  double next_x = toward_x == 0.0
                      ? unreached
                      : (step_x < 0 ? eye.x - x : x + 1 - eye.x) * each_x;
  double next_y = toward_y == 0.0
                      ? unreached
                      : (step_y < 0 ? eye.y - y : y + 1 - eye.y) * each_y;
  line out{};
  // From outside the grid as well: a line that misses it is soon past it.
  for (unsigned steps = 0; steps < 4U * street_side; ++steps) {
    if ((step_x < 0 ? x < 0 : x >= side) || (step_y < 0 ? y < 0 : y >= side)) {
      break;
    }
    const bool sideways = next_x < next_y;
    const double away = sideways ? next_x : next_y;
    if (x >= 0 && x < side && y >= 0 && y < side) {
      const unsigned facing =
          sideways ? (step_x < 0 ? 3 : 1) : (step_y < 0 ? 0 : 2);
      const unsigned kind = place_.sides[static_cast<unsigned>(y)]
                                        [static_cast<unsigned>(x)][facing];
      const float shown = (*from.sight)[static_cast<unsigned>(y + 1)]
                                       [static_cast<unsigned>(x + 1)];
      if (kind != 0 && kind < street_kinds && shown > 0.0F) {
        const double along =
            std::clamp(sideways ? eye.y + (away * toward_y) - y
                                : eye.x + (away * toward_x) - x,
                       0.0, 1.0);
        out.walls[out.count++] = {
            .near = 1.0 / std::max(away, nearest),
            // A wall's left end is at the left of whoever faces it.
            .along = facing >= 2 ? 1.0 - along : along,
            .shown = shown,
            .kind = static_cast<std::uint8_t>(kind),
            .side = static_cast<std::uint16_t>(
                (static_cast<unsigned>((y * side) + x) * 4U) + facing)};
        if (solid_[kind] && shown >= 1.0F) {
          break;
        }
      }
    }
    if (sideways) {
      x += step_x;
      next_x += each_x;
    } else {
      y += step_y;
      next_y += each_y;
    }
  }
  return out;
}

void street_painter::put_walls(const view& from, const line& left,
                               const line& right,
                               std::span<light> to) noexcept {
  std::array<light, wall_art_rows> blocks{};
  // From the furthest to the nearest: a wall can have holes in it.
  for (std::size_t i = left.count; i-- > 0;) {
    const hit& one = left.walls[i];
    const hit& other = right.walls[i];
    gather(upright_[one.kind], wall_art_rows, one.along * wall_art_side,
           other.along * wall_art_side, lights_, blocks);
    const double height = from.tall * (one.near + other.near) / 2.0;
    const double block = height / wall_art_side;
    lay(blocks, from.middle_row - (height / 2.0) - (block * wall_art_above),
        block, one.shown, to);
  }
}

street_painter::likeness street_painter::compare(const view& from,
                                                 const line& left,
                                                 const line& right) noexcept {
  // The same walls at both sides are the same walls between them, and a
  // column of blocks will do for them where their upper edge runs no
  // steeper than a pixel in it.
  likeness out{.same = left.count == right.count, .steep = false};
  for (std::size_t i = 0; out.same && i < left.count; ++i) {
    const hit& one = left.walls[i];
    const hit& other = right.walls[i];
    out.same = one.side == other.side;
    // An edge out of sight may run as it likes: one in sight is no steeper
    // than it, by as much as it is nearer to the middle.
    const double much = std::abs(one.near - other.near);
    const double high = from.tall * std::max(one.near, other.near) / 2.0;
    out.steep |=
        much * from.tall / 2.0 * std::min(1.0, from.middle_row / high) > 1.0;
  }
  return out;
}

void street_painter::fill(const view& from, const line& left, const line& right,
                          double left_column, double right_column,
                          unsigned halvings, const extent& in,
                          std::span<light> to) noexcept {
  const auto [same, steep] = compare(from, left, right);
  if ((!same || steep) && halvings < most_halvings) {
    if (halvings == 0) {
      std::ranges::fill(to.subspan(in.first, in.last - in.first), light{});
    }
    const double half = (left_column + right_column) / 2.0;
    const line between = look(from, half);
    fill(from, left, between, left_column, half, halvings + 1, in, to);
    fill(from, between, right, half, right_column, halvings + 1, in, to);
    return;
  }
  // Too small a part of a pixel to look at any closer: one line does for it.
  const line& end = same ? right : left;
  const std::span<light> part =
      halvings == 0 ? to : std::span{part_}.first(from.rows);
  std::ranges::copy(std::span{open_}.subspan(in.first, in.last - in.first),
                    part.begin() + in.first);
  put_walls(from, left, end, part);
  if (halvings == 0) {
    return;
  }
  const auto much = static_cast<float>(right_column - left_column);
  for (unsigned row = in.first; row < in.last; ++row) {
    add(to[row], part[row], much);
  }
}

void street_painter::draw(const street_eye& eye, const street_sight& sight,
                          std::span<const street_color> figure,
                          const street_target& to) noexcept {
  if (to.across == 0 || to.columns == 0 || to.rows == 0 ||
      to.rows > street_most_rows ||
      to.pixels.size() < std::size_t{to.columns} * to.rows) {
    return;
  }
  const double fine_across = static_cast<double>(to.columns) / to.across;
  const double fine_down = static_cast<double>(to.rows) / street_view_height;
  const view from{.eye = eye,
                  .sight = &sight,
                  .ahead_x = std::sin(eye.angle),
                  .ahead_y = -std::cos(eye.angle),
                  .wide = street_focal * fine_across,
                  .tall = street_focal * fine_down,
                  .middle_column = to.columns / 2.0,
                  .middle_row = to.rows / 2.0,
                  .rows = to.rows};

  // What is there where no wall is.
  std::array<light, street_view_height> backdrop{};
  for (unsigned row = 0; row < street_view_height; ++row) {
    constexpr int shift =
        (static_cast<int>(street_view_height) - int{backdrop_rows}) / 2;
    const int at = std::clamp(static_cast<int>(row) - shift, 0,
                              static_cast<int>(backdrop_rows) - 1);
    backdrop[row] =
        lights_[place_.backdrop
                    .pixels[static_cast<std::size_t>(at) * backdrop_rows]];
  }
  const byte_table& table = bytes();
  const bool only_lines = above_ == backing::lines && below_ == backing::lines;
  if (only_lines) {
    const std::span<light> open = std::span{open_}.first(to.rows);
    std::ranges::fill(open, light{});
    lay(backdrop, 0.0, fine_down, 1.0F, open);
    std::ranges::transform(
        open, open_pixels_.begin(),
        [&table](const light& of) { return pixel_from(of, table); });
  }

  // Somebody in the street, column by column like a wall.
  constexpr std::size_t side = street_figure_side;
  std::array<street_color, side * side> body{};
  const bool somebody = figure.size() >= body.size();
  for (std::size_t at = 0; somebody && at < body.size(); ++at) {
    body[((at % side) * side) + (at / side)] =
        std::min(figure[at], wall_see_through);
  }
  const double body_wide = street_view_height * fine_across;
  const double body_left = (to.columns - body_wide) / 2.0;

  // How near the wall is that hides everything behind it, if one does.
  const auto hides = [this](const line& sight_line) {
    if (sight_line.count == 0) {
      return 0.0;
    }
    const hit& last = sight_line.walls[sight_line.count - 1];
    return solid_[last.kind] && last.shown >= 1.0F ? last.near : 0.0;
  };

  const std::span<light> column = std::span{column_}.first(to.rows);
  line left = look(from, 0.0);
  for (unsigned first = 0; first < to.columns; first += abreast) {
    const unsigned count = std::min(abreast, to.columns - first);
    for (unsigned i = 0; i < count; ++i) {
      const unsigned at = first + i;
      const line right = look(from, at + 1.0);
      const double in_body = (at - body_left) * side / body_wide;
      const double out_body = (at + 1.0 - body_left) * side / body_wide;
      const bool in_front = somebody && out_body > 0.0 && in_body < side;
      // The rows something is in front of what is open. Where that is not
      // simple they are all of them.
      extent in{.first = 0, .last = to.rows};
      if (const auto [same, steep] = compare(from, left, right);
          same && !steep && !in_front) {
        double near = 0.0;
        for (std::size_t wall = 0; wall < left.count; ++wall) {
          near = std::max({near, left.walls[wall].near,  //
                           right.walls[wall].near});
        }
        const double high = from.tall * near / 2.0;
        constexpr double above = 1.0 + (2.0 * wall_art_above / wall_art_side);
        in.first = static_cast<unsigned>(
            std::max(from.middle_row - (high * above), 0.0));
        in.last = std::max(in.first, static_cast<unsigned>(std::min(
                                         std::ceil(from.middle_row + high),
                                         static_cast<double>(to.rows))));
      }
      if (!only_lines) {
        open_up(from, at, std::min(hides(left), hides(right)));
        read_open(in);
      }
      for (unsigned row = 0; row < in.first; ++row) {
        strip_[(std::size_t{row} * abreast) + i] = open_pixels_[row];
      }
      for (unsigned row = in.last; row < to.rows; ++row) {
        strip_[(std::size_t{row} * abreast) + i] = open_pixels_[row];
      }
      fill(from, left, right, at, at + 1.0, 0, in, column);
      left = right;
      if (in_front) {
        std::array<light, side> blocks{};
        gather(body, side, in_body, out_body, lights_, blocks);
        lay(blocks, 0.0, static_cast<double>(to.rows) / side, 1.0F, column);
      }
      // Most pixels are the colour of the one above them.
      light last{.red = -1.0F};
      fine_pixel pixel = 0;
      for (unsigned row = in.first; row < in.last; ++row) {
        const light& now = column[row];
        if (now.red != last.red || now.green != last.green ||
            now.blue != last.blue) {
          last = now;
          pixel = pixel_from(now, table);
        }
        strip_[(std::size_t{row} * abreast) + i] = pixel;
      }
    }
    for (unsigned row = 0; row < to.rows; ++row) {
      std::ranges::copy(
          std::span{strip_}.subspan(std::size_t{row} * abreast, count),
          to.pixels.begin() + static_cast<std::ptrdiff_t>(
                                  (std::size_t{row} * to.columns) + first));
    }
  }
}

}  // namespace amberfolio::machine
