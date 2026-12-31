// SPDX-License-Identifier: AGPL-3.0-only

#include "tithe_map.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "automap_faces.h"

namespace amberfolio::machine::tithe {
namespace {

using map_format::opposite;
using map_format::step;
using map_format::step_of;

constexpr std::uint8_t side_passes = 0x80;
constexpr std::uint8_t side_kind = 0x70;
constexpr std::uint8_t kind_wall = 0x00;
constexpr std::uint8_t kind_door = 0x10;
constexpr std::uint8_t kind_opening = 0x20;

/// What is on the border on `lane` of a square: its own side, or the other
/// square's where it has none.
[[nodiscard]] std::uint8_t between(const map& of, unsigned x, unsigned y,
                                   unsigned lane) noexcept {
  const std::uint8_t own = of.on(x, y, lane);
  const step to = step_of(lane);
  const int nx = static_cast<int>(x) + to.dx;
  const int ny = static_cast<int>(y) + to.dy;
  return own != 0 || !map::has(nx, ny)
             ? own
             : of.on(static_cast<unsigned>(nx), static_cast<unsigned>(ny),
                     opposite(lane));
}

/// The words of its places' names that are wider than the label's band.
struct broken_word {
  std::string_view word;
  std::size_t at;
};
constexpr std::array<broken_word, 4> broken_words{{
    {.word = "FORECOURT", .at = 4},
    {.word = "SCRIPTORIUM", .at = 5},
    {.word = "DORMITORY", .at = 4},
    {.word = "INFIRMARY", .at = 5},
}};

}  // namespace

edge edge_of(const map& of, unsigned x, unsigned y, unsigned lane,
             bool crossed) noexcept {
  const std::uint8_t side = between(of, x, y, lane);
  if (side == 0) {
    return edge::open;
  }
  const bool passes = (side & side_passes) != 0;
  switch (side & side_kind) {
    case kind_wall:
      return passes && crossed ? edge::door : edge::wall;
    case kind_door:
      return passes ? edge::door : edge::shut;
    case kind_opening:
      return passes ? edge::passage : edge::barrier;
    default:
      return passes ? edge::door : edge::barrier;
  }
}

std::size_t sight_from(
    const map& of, unsigned x, unsigned y, unsigned facing,
    std::span<map_format::sight_cell, map_format::sight_cells_max>
        out) noexcept {
  if (!map::has(static_cast<int>(x), static_cast<int>(y))) {
    return 0;
  }
  std::size_t count = 0;
  const auto see = [&out, &count](int cx, int cy) {
    out[count++] = {.x = static_cast<std::uint8_t>(cx),
                    .y = static_cast<std::uint8_t>(cy)};
  };
  const auto sees_past = [&of](int cx, int cy, unsigned lane) {
    const int nx = cx + step_of(lane).dx;
    const int ny = cy + step_of(lane).dy;
    return map::has(nx, ny) &&
           of.is_ground(static_cast<unsigned>(nx), static_cast<unsigned>(ny)) &&
           between(of, static_cast<unsigned>(cx), static_cast<unsigned>(cy),
                   lane) == 0;
  };
  auto cx = static_cast<int>(x);
  auto cy = static_cast<int>(y);
  for (unsigned depth = 0; depth < map_format::sight_depth; ++depth) {
    see(cx, cy);
    for (const unsigned side : {(facing + 6U) & 7U, (facing + 2U) & 7U}) {
      if (sees_past(cx, cy, side)) {
        see(cx + step_of(side).dx, cy + step_of(side).dy);
      }
    }
    if (!sees_past(cx, cy, facing)) {
      break;
    }
    cx += step_of(facing).dx;
    cy += step_of(facing).dy;
  }
  return count;
}

place_label::place_label(std::string_view name) noexcept {
  std::size_t from = 0;
  while (from < name.size()) {
    std::size_t to = name.find(' ', from);
    to = to == std::string_view::npos ? name.size() : to;
    const std::string_view word = name.substr(from, to - from);
    std::size_t cut = word.size();
    for (const broken_word& broken : broken_words) {
      cut = broken.word == word ? broken.at : cut;
    }
    if (length_ + word.size() + 2U > text_.size()) {
      break;
    }
    if (from != 0) {
      text_[length_++] = ' ';
    }
    for (std::size_t i = 0; i < word.size(); ++i) {
      if (i == cut) {
        text_[length_++] = map_format::soft_break;
      }
      text_[length_++] = word[i];
    }
    from = to + 1;
  }
}

}  // namespace amberfolio::machine::tithe
