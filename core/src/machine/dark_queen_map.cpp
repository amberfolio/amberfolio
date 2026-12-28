// SPDX-License-Identifier: AGPL-3.0-only

#include "dark_queen_map.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "automap_faces.h"

namespace amberfolio::machine::dark_queen {
namespace {

using map_format::border;
using map_format::border_kind;
using map_format::lane_east;
using map_format::lane_north;
using map_format::lane_south;
using map_format::opposite;
using map_format::step;
using map_format::step_of;

constexpr unsigned walls_in_a_set = 5;

/// One wall set: what each of its five walls is, and what they are made of.
struct wall_set {
  std::array<wall_kind, walls_in_a_set> kinds{};
  std::uint8_t colour{};
};

constexpr auto w = wall_kind::wall;
constexpr auto d = wall_kind::door;
constexpr auto o = wall_kind::opening;
constexpr auto n = wall_kind::window;

/// The palette's first sixteen colours are the usual ones on every screen.
constexpr std::uint8_t green = 2;
constexpr std::uint8_t cyan = 3;
constexpr std::uint8_t brown = 6;
constexpr std::uint8_t light_grey = 7;
constexpr std::uint8_t light_blue = 9;
constexpr std::uint8_t light_red = 12;
constexpr std::uint8_t white = 15;

/// By the set's number, less one.
constexpr std::array<wall_set, 17> wall_sets{{
    {.kinds = {w, d, o, d, d}, .colour = light_grey},  // 1 cobbles, a grille
    {.kinds = {w, d, o, d, w}, .colour = light_grey},  // 2 the same, a gate
    {.kinds = {w, o, d, d, w}, .colour = brown},       // 3 sandstone
    {.kinds = {w, w, w, w, w}, .colour = light_grey},  // 4 on no map
    {.kinds = {w, o, w, w, d}, .colour = light_grey},  // 5 brick, broken
    {.kinds = {w, o, o, d, d}, .colour = light_grey},  // 6 brick
    {.kinds = {w, o, w, w, w}, .colour = brown},       // 7 a cave
    {.kinds = {w, n, o, d, d}, .colour = light_grey},  // 8 planks
    {.kinds = {w, w, w, d, w}, .colour = brown},       // 9 timber, water
    {.kinds = {w, o, o, o, o}, .colour = brown},       // 10 the Abyss
    {.kinds = {w, n, d, w, w}, .colour = white},       // 11 marble
    {.kinds = {o, o, w, o, o}, .colour = green},       // 12 a wood
    {.kinds = {w, o, d, d, w}, .colour = cyan},        // 13 coral
    {.kinds = {w, w, d, w, w}, .colour = cyan},        // 14 coral
    {.kinds = {w, o, o, w, w}, .colour = light_red},   // 15 burning rock
    {.kinds = {w, o, o, d, d}, .colour = light_red},   // 16 burning brick
    {.kinds = {w, w, o, o, o}, .colour = green},       // 17 trees
}};

/// The one wall that is not of what its set is of: the timber set's second
/// is water.
constexpr std::uint8_t timber_set = 9;
constexpr unsigned water_in_it = 1;

struct wall {
  const wall_set* set{nullptr};
  std::uint8_t set_number{};
  unsigned which{};
};

/// Which set wall `number` of a map comes out of, and which of its five it
/// is there; no set for a number the map has no set for.
[[nodiscard]] wall wall_of(const map& on, std::uint8_t number) noexcept {
  if (number == 0 || number > on.wall_sets.size() * walls_in_a_set) {
    return {};
  }
  const std::uint8_t set = on.wall_sets[(number - 1U) / walls_in_a_set];
  if (set == 0 || set > wall_sets.size()) {
    return {};
  }
  return {.set = &wall_sets[set - 1U],
          .set_number = set,
          .which = (number - 1U) % walls_in_a_set};
}

struct place_name {
  std::uint8_t map;
  std::string_view name;
};

/// By the map's number, from what the scripts on it call the place.
constexpr std::array<place_name, 18> place_names{{
    {.map = 4, .name = "CAERGOTH"},
    {.map = 10, .name = "CAVERNS"},
    {.map = 14, .name = "NAULIDIS"},
    {.map = 18, .name = "HIZDEN"},
    {.map = 22, .name = "LUMINARI"},
    {.map = 26, .name = "HULDER|FOLK WOOD"},
    {.map = 30, .name = "NEW AURIM"},
    {.map = 34, .name = "AURIM PALACE"},
    {.map = 38, .name = "KRISTO|PHAN"},
    {.map = 42, .name = "KRISTO|PHAN TOMBS"},
    {.map = 46, .name = "HAWK|BLUFF"},
    {.map = 47, .name = "HAWK|BLUFF"},
    {.map = 50, .name = "BLACK|WATER GLADE"},
    {.map = 54, .name = "BAI'OR"},
    {.map = 58, .name = "ALDINA|NACHRU"},
    {.map = 62, .name = "TOWER OF FLAME"},
    {.map = 63, .name = "TOWER OF FLAME"},
    {.map = 66, .name = "THE ABYSS"},
}};

/// Whether nothing stands between a square and the one beside it.
[[nodiscard]] bool sight_crosses(const map& on, unsigned x, unsigned y,
                                 unsigned lane, unsigned nx,
                                 unsigned ny) noexcept {
  return on.face(x, y, lane) == 0 && on.face(nx, ny, opposite(lane)) == 0;
}

}  // namespace

std::uint8_t map::face(unsigned x, unsigned y, unsigned lane) const noexcept {
  const std::size_t at = square(x, y);
  switch (lane & 7U) {
    case lane_north:
      return static_cast<std::uint8_t>(north_east[at] >> 4U);
    case lane_east:
      return static_cast<std::uint8_t>(north_east[at] & 0x0FU);
    case lane_south:
      return static_cast<std::uint8_t>(south_west[at] >> 4U);
    default:
      return static_cast<std::uint8_t>(south_west[at] & 0x0FU);
  }
}

bool map::can_pass(unsigned x, unsigned y, unsigned lane) const noexcept {
  return ((passable[square(x, y)] >> (lane & 6U)) & 1U) != 0;
}

wall_kind kind_of(const map& on, std::uint8_t number) noexcept {
  const wall found = wall_of(on, number);
  return found.set == nullptr ? wall_kind::wall : found.set->kinds[found.which];
}

std::uint8_t colour_of(const map& on, std::uint8_t number) noexcept {
  const wall found = wall_of(on, number);
  if (found.set == nullptr) {
    return light_grey;
  }
  return found.set_number == timber_set && found.which == water_in_it
             ? light_blue
             : found.set->colour;
}

border border_of(const map& on, unsigned x, unsigned y, unsigned lane,
                 bool crossed) noexcept {
  std::uint8_t face = on.face(x, y, lane);
  bool passes = on.can_pass(x, y, lane);
  if (face == 0) {
    const step to = step_of(lane);
    const int nx = static_cast<int>(x) + to.dx;
    const int ny = static_cast<int>(y) + to.dy;
    if (!on.has(nx, ny)) {
      return {};
    }
    const auto ux = static_cast<unsigned>(nx);
    const auto uy = static_cast<unsigned>(ny);
    face = on.face(ux, uy, opposite(lane));
    if (face == 0) {
      return {};
    }
    passes = on.can_pass(ux, uy, opposite(lane));
  }

  border found{.kind = border_kind::wall, .face = face};
  switch (kind_of(on, face)) {
    case wall_kind::door:
      found.kind = border_kind::door;
      found.shut = !passes;
      found.why = passes ? automap_door_evidence::table_kind
                         : automap_door_evidence::shut;
      break;
    case wall_kind::opening:
      found.kind = border_kind::passage;
      break;
    case wall_kind::window:
      if (passes) {
        found.kind = border_kind::door;
        found.why = automap_door_evidence::table_kind;
      }
      break;
    case wall_kind::wall:
      break;
  }
  if (found.kind == border_kind::wall && crossed) {
    found.kind = border_kind::door;
    found.why = automap_door_evidence::walked;
  }
  return found;
}

std::size_t sight_from(
    const map& on, unsigned x, unsigned y, unsigned facing,
    std::span<map_format::sight_cell, map_format::sight_cells_max>
        out) noexcept {
  std::size_t count = 0;
  const auto see = [&out, &count](unsigned cx, unsigned cy) {
    out[count++] = {.x = static_cast<std::uint8_t>(cx),
                    .y = static_cast<std::uint8_t>(cy)};
  };
  const unsigned left = (facing + 6U) & 7U;
  const unsigned right = (facing + 2U) & 7U;

  /// The square beside (x, y) on `lane`, if the party can see into it.
  struct beside {
    bool seen{};
    unsigned x{};
    unsigned y{};
  };
  const auto look = [&on](unsigned cx, unsigned cy, unsigned lane) -> beside {
    const step to = step_of(lane);
    const int nx = static_cast<int>(cx) + to.dx;
    const int ny = static_cast<int>(cy) + to.dy;
    if (!on.has(nx, ny)) {
      return {};
    }
    const auto ux = static_cast<unsigned>(nx);
    const auto uy = static_cast<unsigned>(ny);
    return {.seen = sight_crosses(on, cx, cy, lane, ux, uy), .x = ux, .y = uy};
  };

  if (!on.has(static_cast<int>(x), static_cast<int>(y))) {
    return 0;
  }
  for (unsigned depth = 0; depth < map_format::sight_depth; ++depth) {
    see(x, y);
    for (const unsigned side : {left, right}) {
      if (const beside next = look(x, y, side); next.seen) {
        see(next.x, next.y);
      }
    }
    const beside ahead = look(x, y, facing);
    if (!ahead.seen) {
      break;
    }
    x = ahead.x;
    y = ahead.y;
  }
  return count;
}

std::string_view name_of(std::uint8_t number,
                         map_format::zone_fallback& fallback) noexcept {
  for (const place_name& place : place_names) {
    if (place.map == number) {
      return place.name;
    }
  }
  return map_format::area_label(number, fallback);
}

}  // namespace amberfolio::machine::dark_queen
