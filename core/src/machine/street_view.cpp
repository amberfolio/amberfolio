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

/// A column of blocks out of a picture kept column by column: what is
/// between `left` and `right` of its columns, each by how much of it.
void gather(std::span<const std::uint8_t> upright, std::size_t rows,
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
  for (unsigned color = 0; color < planar_colors; ++color) {
    lights_[color] = light_of(place_.colors[color]);
  }
  for (unsigned kind = 0; kind < street_kinds; ++kind) {
    const auto& pixels = place_.walls[kind].pixels;
    solid_[kind] = std::ranges::all_of(
        std::span{pixels}.subspan(above_pixels),
        [](std::uint8_t pixel) { return pixel < planar_colors; });
    for (std::size_t row = 0; row < wall_art_rows; ++row) {
      for (std::size_t column = 0; column < wall_art_side; ++column) {
        const std::uint8_t pixel = pixels[(row * wall_art_side) + column];
        upright_[kind][(column * wall_art_rows) + row] =
            std::min<std::uint8_t>(pixel, planar_colors);
      }
    }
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

void street_painter::fill(const view& from, const line& left, const line& right,
                          double left_column, double right_column,
                          unsigned halvings, std::span<light> to) noexcept {
  // The same walls at both sides are the same walls between them, and a
  // column of blocks will do for them where their upper edge runs no
  // steeper than a pixel in it.
  bool same = left.count == right.count;
  bool steep = false;
  for (std::size_t i = 0; same && i < left.count; ++i) {
    const hit& one = left.walls[i];
    const hit& other = right.walls[i];
    same = one.side == other.side;
    steep |= std::abs(one.near - other.near) * from.tall / 2.0 > 1.0;
  }
  if ((!same || steep) && halvings < most_halvings) {
    const double half = (left_column + right_column) / 2.0;
    const line between = look(from, half);
    fill(from, left, between, left_column, half, halvings + 1, to);
    fill(from, between, right, half, right_column, halvings + 1, to);
    return;
  }
  // Too small a part of a pixel to look at any closer: one line does for it.
  const line& end = same ? right : left;
  if (halvings == 0) {
    std::ranges::copy(std::span{open_}.first(from.rows), to.begin());
    put_walls(from, left, end, to);
    return;
  }
  const std::span<light> part = std::span{part_}.first(from.rows);
  std::ranges::copy(std::span{open_}.first(from.rows), part.begin());
  put_walls(from, left, end, part);
  const auto much = static_cast<float>(right_column - left_column);
  for (unsigned row = 0; row < from.rows; ++row) {
    add(to[row], part[row], much);
  }
}

void street_painter::draw(const street_eye& eye, const street_sight& sight,
                          std::span<const std::uint8_t> figure,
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
    backdrop[row] = lights_[std::min<std::uint8_t>(
        place_.backdrop[static_cast<std::size_t>(at)], planar_colors - 1)];
  }
  const std::span<light> open = std::span{open_}.first(to.rows);
  std::ranges::fill(open, light{});
  lay(backdrop, 0.0, fine_down, 1.0F, open);

  // Somebody in the street, column by column like a wall.
  constexpr std::size_t side = street_figure_side;
  std::array<std::uint8_t, side * side> body{};
  const bool somebody = figure.size() >= body.size();
  for (std::size_t at = 0; somebody && at < body.size(); ++at) {
    body[((at % side) * side) + (at / side)] =
        std::min<std::uint8_t>(figure[at], planar_colors);
  }
  const double body_wide = street_view_height * fine_across;
  const double body_left = (to.columns - body_wide) / 2.0;

  const byte_table& table = bytes();
  const std::span<light> column = std::span{column_}.first(to.rows);
  line left = look(from, 0.0);
  for (unsigned first = 0; first < to.columns; first += abreast) {
    const unsigned count = std::min(abreast, to.columns - first);
    for (unsigned i = 0; i < count; ++i) {
      const unsigned at = first + i;
      const line right = look(from, at + 1.0);
      std::ranges::fill(column, light{});
      fill(from, left, right, at, at + 1.0, 0, column);
      left = right;
      const double in_body = (at - body_left) * side / body_wide;
      const double out_body = (at + 1.0 - body_left) * side / body_wide;
      if (somebody && out_body > 0.0 && in_body < side) {
        std::array<light, side> blocks{};
        gather(body, side, in_body, out_body, lights_, blocks);
        lay(blocks, 0.0, static_cast<double>(to.rows) / side, 1.0F, column);
      }
      // Most pixels are the colour of the one above them.
      light last{.red = -1.0F};
      fine_pixel pixel = 0;
      for (unsigned row = 0; row < to.rows; ++row) {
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
