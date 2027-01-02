// SPDX-License-Identifier: AGPL-3.0-only
//
// street_view.h has the design.

#include "amberfolio/machine/street_view.h"

#include <algorithm>
#include <array>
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

/// The widths of the walls straight ahead of a party standing still.
constexpr std::array<unsigned, 6> rest_sizes = [] {
  std::array<unsigned, 6> out{};
  for (unsigned i = 0; i < out.size(); ++i) {
    out[i] = static_cast<unsigned>(street_focal / (0.5 + street_eye_back + i));
  }
  return out;
}();

/// Along the picture's edge a wall is this much wider than it is tall, and
/// never more: the eye's furthest look to the side.
constexpr double widest = 1.7206;
static_assert(widest * widest * street_focal * street_focal >=
              (street_focal * street_focal) +
                  (street_view_wide / 2.0 * street_view_wide / 2.0));

/// The least a drawing counts for in `prepare`, in pixels: looking at the
/// large one is most of the work of making a very small one.
constexpr std::size_t smallest_work = 256;

/// Nearer than this is as near as anything gets.
constexpr double nearest = 1e-3;

/// A square partly in sight shows a pixel where it is more in sight than
/// the pixel's place in this pattern.
constexpr std::array<std::array<float, 4>, 4> dissolve = [] {
  constexpr std::array<std::array<unsigned, 4>, 4> order{
      {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}}};
  std::array<std::array<float, 4>, 4> out{};
  for (std::size_t row = 0; row < out.size(); ++row) {
    for (std::size_t column = 0; column < out[row].size(); ++column) {
      out[row][column] =
          (static_cast<float>(order[row][column]) + 0.5F) / 16.0F;
    }
  }
  return out;
}();

/// Which of `count` pixels a part of the way along them is, the first or the
/// last for what is past either end: how far past may be any number at all
/// where a wall is seen exactly along its length.
[[nodiscard]] int place_of(double part, int count) noexcept {
  return static_cast<int>(std::clamp(part * count, 0.0, count - 1.0));
}

/// The largest size that is no more than `most`, or a hair more.
[[nodiscard]] unsigned pick(double most) noexcept {
  auto at = static_cast<unsigned>(wall_sizes.size() - 1);
  while (at > 0 && wall_sizes[at] > most * 1.0005) {
    --at;
  }
  return at;
}

}  // namespace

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

void street_painter::set_street(const street& place) noexcept {
  if (place == place_) {
    return;
  }
  std::uint32_t recolored = 0;
  for (unsigned color = 0; color < planar_colors; ++color) {
    if (place.colors[color] != place_.colors[color]) {
      recolored |= std::uint32_t{1} << color;
    }
  }
  for (unsigned kind = 0; kind < street_kinds; ++kind) {
    const auto& pixels = place.walls[kind].pixels;
    std::uint32_t colors = 0;
    for (const std::uint8_t pixel : pixels) {
      colors |= pixel < planar_colors ? std::uint32_t{1} << pixel : 0U;
    }
    if ((colors & recolored) != 0 || place.walls[kind] != place_.walls[kind]) {
      drawings_[kind].made = {};
    }
    solid_[kind] = std::ranges::all_of(
        std::span{pixels}.subspan(above_pixels),
        [](std::uint8_t pixel) { return pixel < planar_colors; });
    used_[kind] = false;
  }
  for (const auto& row : place.sides) {
    for (const auto& square : row) {
      for (const std::uint8_t kind : square) {
        if (kind < street_kinds) {
          used_[kind] = true;
        }
      }
    }
  }
  used_[0] = false;
  place_ = place;
  forget();
}

street_painter::drawing street_painter::find(unsigned kind, unsigned height,
                                             unsigned width) noexcept {
  drawings& of = drawings_[kind];
  const auto in = [height, width](auto& sheet) noexcept {
    return drawing{.pixels = sheet.pixels.data() +
                             (std::size_t{wall_sheet_top(sheet.first, height)} *
                              sheet.stride) +
                             wall_sheet_left(sheet.first, width),
                   .stride = sheet.stride};
  };
  return height <= wall_size_own ? in(of.small) : in(of.large);
}

void street_painter::make(unsigned kind, unsigned height,
                          unsigned width) noexcept {
  const drawing to = find(kind, height, width);
  const unsigned rows = wall_sizes[height];
  const unsigned above = wall_rows_above(rows);
  const unsigned columns = wall_sizes[width];
  const drawing_out wall{.pixels = to.pixels,
                         .rows = rows,
                         .columns = columns,
                         .stride = to.stride};
  const drawing_out strip{
      .pixels = to.pixels - (std::size_t{above} * to.stride),
      .rows = above,
      .columns = columns,
      .stride = to.stride};

  const auto& art = place_.walls[kind].pixels;
  const drawing_in art_wall{.pixels = art.data() + above_pixels,
                            .rows = wall_art_side,
                            .columns = wall_art_side,
                            .stride = wall_art_side};
  const drawing_in art_strip{.pixels = art.data(),
                             .rows = wall_art_above,
                             .columns = wall_art_side,
                             .stride = wall_art_side};
  constexpr auto whole = static_cast<unsigned>(wall_sizes.size() - 1);
  if (height <= wall_size_own) {
    levels_.make(art_wall, place_.colors, wall);
    levels_.make(art_strip, place_.colors, strip);
  } else if (height == whole && width == whole) {
    const auto enlarge = [this](const drawing_in& from,
                                const drawing_out& enlarged) noexcept {
      const unsigned half_rows = from.rows * 2;
      const unsigned half_columns = from.columns * 2;
      enlarge_twice(from, {.pixels = halfway_.data(),
                           .rows = half_rows,
                           .columns = half_columns,
                           .stride = half_columns});
      enlarge_twice({.pixels = halfway_.data(),
                     .rows = half_rows,
                     .columns = half_columns,
                     .stride = half_columns},
                    enlarged);
    };
    enlarge(art_wall, wall);
    enlarge(art_strip, strip);
  } else {
    const drawing from = drawing_of(kind, whole, whole);
    constexpr unsigned whole_above = wall_rows_above(wall_sizes[whole]);
    commonest_colors({.pixels = from.pixels,
                      .rows = wall_sizes[whole],
                      .columns = wall_sizes[whole],
                      .stride = from.stride},
                     wall);
    commonest_colors(
        {.pixels = from.pixels - (std::size_t{whole_above} * from.stride),
         .rows = whole_above,
         .columns = wall_sizes[whole],
         .stride = from.stride},
        strip);
  }
  drawings_[kind].made[height][width] = true;
  ++made_;
}

street_painter::drawing street_painter::drawing_of(unsigned kind,
                                                   unsigned height,
                                                   unsigned width) noexcept {
  if (height > wall_size_own && width <= wall_size_own) {
    height = wall_size_own;
  }
  if (!drawings_[kind].made[height][width]) {
    make(kind, height, width);
  }
  return find(kind, height, width);
}

bool street_painter::prepare(std::size_t pixels) noexcept {
  std::size_t done = 0;
  // False when there is one still to make and no more may be made now.
  const auto every_kind = [&](unsigned height, unsigned width) noexcept {
    for (unsigned kind = 1; kind < street_kinds; ++kind) {
      if (!used_[kind] || drawings_[kind].made[height][width]) {
        continue;
      }
      if (done >= pixels) {
        return false;
      }
      make(kind, height, width);
      const unsigned rows =
          wall_sizes[height] + wall_rows_above(wall_sizes[height]);
      done += std::max<std::size_t>(std::size_t{rows} * wall_sizes[width],
                                    smallest_work);
    }
    return true;
  };

  // The walls straight ahead of a party standing still.
  constexpr auto every = static_cast<unsigned>(wall_sizes.size());
  for (unsigned size = every; size-- > 0;) {
    const bool ahead =
        std::ranges::find(rest_sizes, wall_sizes[size]) != rest_sizes.end();
    if (ahead && !every_kind(size, size)) {
      return true;
    }
  }
  for (unsigned height = every; height-- > 0;) {
    const bool enlarged = height > wall_size_own;
    const unsigned next =
        height + 1 < every ? wall_sizes[height + 1] : wall_sizes[height];
    for (unsigned width = enlarged ? every : wall_size_own + 1;
         width-- > (enlarged ? wall_size_own + 1 : 0);) {
      if (wall_sizes[width] <= next * widest && !every_kind(height, width)) {
        return true;
      }
    }
  }
  return false;
}

/// The walls a line from the eye meets, near to far, as far as the first
/// that hides the rest.
std::size_t street_painter::look(const street_eye& eye, double toward_x,
                                 double toward_y, const street_sight& sight,
                                 hits& out) const noexcept {
  constexpr int side = street_side;
  constexpr double unreached = 1e30;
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
  std::size_t count = 0;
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
      const float shown =
          sight[static_cast<unsigned>(y + 1)][static_cast<unsigned>(x + 1)];
      if (kind != 0 && kind < street_kinds && shown > 0.0F) {
        double along =
            sideways ? eye.y + (away * toward_y) : eye.x + (away * toward_x);
        along -= std::floor(along);
        // A wall's left end is at the left of whoever faces it.
        if (facing >= 2) {
          along = 1.0 - along;
        }
        out[count++] = {.away = away,
                        .along = along,
                        .across = street_focal *
                                  std::abs(sideways ? toward_x : toward_y) /
                                  std::max(away, nearest),
                        .shown = shown,
                        .kind = static_cast<std::uint8_t>(kind)};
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
  return count;
}

void street_painter::paint(const hit& wall, double was_x, double was_y,
                           unsigned column, const picture* before, double hold,
                           picture& now) noexcept {
  const unsigned height = pick(street_focal / std::max(wall.away, nearest));
  unsigned width = pick(wall.across);
  if (height <= wall_size_own) {
    width = std::min(width, wall_size_own);
  }
  const drawing from = drawing_of(wall.kind, height, width);

  const int rows = static_cast<int>(wall_sizes[height]);
  const int above = static_cast<int>(wall_rows_above(wall_sizes[height]));
  const bool stretched = height > wall_size_own && width <= wall_size_own;
  const int columns = static_cast<int>(wall_sizes[width]);
  // The rows a wall taller than the drawing it is drawn from has.
  const auto row_at = [&](int row) noexcept {
    return stretched
               ? ((2 * row) + 1) * static_cast<int>(wall_art_side) / (2 * rows)
               : row;
  };
  const auto row_above_at = [&](int row) noexcept {
    return stretched ? (((2 * row) + 1) * static_cast<int>(wall_art_above) /
                        (2 * above)) -
                           static_cast<int>(wall_art_above)
                     : row - above;
  };
  // A row above the wall is one before its first.
  const auto texel = [&, stride = static_cast<std::ptrdiff_t>(from.stride)](
                         int row, int at) noexcept {
    return from.pixels[(row * stride) + at];
  };
  const auto column_at = [&](double along) noexcept {
    return place_of(along, columns);
  };
  const auto wall_row = [&](double down) noexcept {
    return row_at(place_of(down, rows));
  };

  const int here = column_at(wall.along);
  std::array<int, 3> round{here, here, here};
  const std::uint8_t* colors_before = nullptr;
  const float* away_before = nullptr;
  double was_away = 0.0;
  if (before != nullptr) {
    // Where the same upright line on the wall was in the picture before.
    was_away = std::max((was_x * before->ahead_x) + (was_y * before->ahead_y),
                        nearest);
    const double sideways =
        (was_y * before->ahead_x) - (was_x * before->ahead_y);
    const double was_column =
        std::floor((street_focal * sideways / was_away) + (width_ / 2.0));
    if (was_column >= 0.0 && was_column < width_) {
      const std::size_t start =
          static_cast<std::size_t>(was_column) * street_view_height;
      colors_before = before->colors.data() + start;
      away_before = before->away.data() + start;
      round[0] = column_at(wall.along - (hold / wall.across));
      round[2] = column_at(wall.along + (hold / wall.across));
    }
  }

  const std::size_t start = std::size_t{column} * street_view_height;
  std::uint8_t* const colors = now.colors.data() + start;
  float* const aways = now.away.data() + start;
  const double wall_height = street_focal / std::max(wall.away, nearest);
  constexpr double middle = street_view_height / 2.0;
  const auto first = static_cast<unsigned>(
      std::max(0.0, std::floor(middle - (wall_height * 0.65)) - 1.0));
  const auto end = static_cast<unsigned>(
      std::min(static_cast<double>(street_view_height),
               std::ceil(middle + (wall_height * 0.5)) + 1.0));
  for (unsigned row = first; row < end; ++row) {
    const double drop = (row + 0.5 - middle) * wall.away / street_focal;
    const double down = drop + 0.5;
    std::uint8_t color = wall_see_through;
    if (down >= 0.0 && down < 1.0) {
      color = texel(wall_row(down), here);
    } else if (down < 0.0 && down >= -1.0 / 7.0) {
      color = texel(row_above_at(place_of((down * 7.0) + 1.0, above)), here);
    }
    if (color >= planar_colors) {
      continue;
    }
    if (colors_before != nullptr && down >= 0.0) {
      const double was_row =
          std::floor((street_focal * drop / was_away) + middle);
      if (was_row >= 0.0 && was_row < street_view_height) {
        const auto at = static_cast<std::size_t>(was_row);
        const std::uint8_t was = colors_before[at];
        const auto was_there = static_cast<double>(away_before[at]);
        if (was != color &&
            std::abs(was_there - was_away) < (0.05 * was_away) + 0.01) {
          const double reach = hold * wall.away / street_focal;
          for (const double to : {-reach, 0.0, reach}) {
            const int near_row = wall_row(down + to);
            if (texel(near_row, round[0]) == was ||
                texel(near_row, round[1]) == was ||
                texel(near_row, round[2]) == was) {
              color = was;
              break;
            }
          }
        }
      }
    }
    aways[row] = static_cast<float>(wall.away);
    if (wall.shown > dissolve[row % 4][column % 4]) {
      colors[row] = color;
    }
  }
}

void street_painter::draw(const street_eye& eye, const street_sight& sight,
                          unsigned width, double hold,
                          std::span<std::uint8_t> out) noexcept {
  const std::size_t pixels = std::size_t{width} * street_view_height;
  if (width == 0 || width > street_view_wide || out.size() < pixels) {
    return;
  }
  const picture* const before =
      follows_ && width == width_ && hold > 0.0 ? &pictures_[latest_] : nullptr;
  latest_ = 1 - latest_;
  picture& now = pictures_[latest_];
  width_ = width;
  follows_ = true;
  now.eye = eye;
  now.ahead_x = std::sin(eye.angle);
  now.ahead_y = -std::cos(eye.angle);

  // What is there where no wall is.
  constexpr int rows = street_view_height;
  constexpr int middle = rows / 2;
  constexpr int backdrop_middle = backdrop_rows / 2;
  std::array<std::uint8_t, street_view_height> open{};
  std::array<float, street_view_height> open_away{};
  for (int row = 0; row < rows; ++row) {
    const auto at = static_cast<std::size_t>(row);
    open[at] = place_.backdrop[static_cast<std::size_t>(
        std::clamp(row - middle + backdrop_middle, 0,
                   static_cast<int>(backdrop_rows) - 1))];
    open_away[at] =
        row < middle
            ? 1e9F
            : static_cast<float>(street_focal * 0.5 / (row + 0.5 - middle));
  }

  hits walls{};
  for (unsigned column = 0; column < width; ++column) {
    const std::size_t start = std::size_t{column} * street_view_height;
    std::ranges::copy(open,
                      now.colors.begin() + static_cast<std::ptrdiff_t>(start));
    std::ranges::copy(open_away,
                      now.away.begin() + static_cast<std::ptrdiff_t>(start));
    const double aside = (column + 0.5 - (width / 2.0)) / street_focal;
    const double toward_x = now.ahead_x - (now.ahead_y * aside);
    const double toward_y = now.ahead_y + (now.ahead_x * aside);
    // From the furthest to the nearest: a wall can have holes in it.
    for (std::size_t i = look(eye, toward_x, toward_y, sight, walls);
         i-- > 0;) {
      const hit& wall = walls[i];
      double was_x = 0.0;
      double was_y = 0.0;
      if (before != nullptr) {
        was_x = eye.x + (wall.away * toward_x) - before->eye.x;
        was_y = eye.y + (wall.away * toward_y) - before->eye.y;
      }
      paint(wall, was_x, was_y, column, before, hold, now);
    }
  }
  for (unsigned row = 0; row < street_view_height; ++row) {
    std::uint8_t* const line = out.data() + (std::size_t{row} * width);
    for (unsigned column = 0; column < width; ++column) {
      line[column] =
          now.colors[(std::size_t{column} * street_view_height) + row];
    }
  }
}

}  // namespace amberfolio::machine
