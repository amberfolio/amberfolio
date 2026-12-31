// SPDX-License-Identifier: AGPL-3.0-only

#include "tithe_scene.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/scene.h"
#include "automap_faces.h"
#include "scene_parts.h"
#include "tithe.h"
#include "tithe_map.h"

namespace amberfolio::machine::tithe {
namespace {

[[nodiscard]] scene_face face_of(edge there) noexcept {
  switch (there) {
    case edge::open:
      return scene_face::open;
    case edge::passage:
      return scene_face::opening;
    case edge::door:
      return scene_face::door;
    case edge::shut:
      return scene_face::shut;
    case edge::wall:
    case edge::barrier:
      break;
  }
  return scene_face::wall;
}

[[nodiscard]] scene_square square_at(const map& on, unsigned x, unsigned y,
                                     const automap_record* page) {
  scene_square square{.x = static_cast<std::uint8_t>(x),
                      .y = static_cast<std::uint8_t>(y)};
  for (std::size_t i = 0; i < map_format::lanes.size(); ++i) {
    const auto lane = map_format::lanes[i];
    square.faces[i] = face_of(edge_of(
        on, x, y, lane,
        page != nullptr && automap_state::numbered_crossed(*page, x, y, lane)));
  }
  return square;
}

}  // namespace

scene_trouble read_scene(std::span<const std::uint8_t> ram, std::uint32_t image,
                         const automap_state* kept, scene& out) noexcept {
  out = {};
  const scene_memory now(ram, image);
  if (!recognized([&now](std::uint16_t at) { return now.data(at); })) {
    return scene_trouble::wrong_binary;
  }
  const std::uint8_t x = now.data(block_column);
  const std::uint8_t y = now.data(block_row);
  const std::uint8_t facing = now.data(block_facing);
  const std::uint32_t at = now.follow(block_map, map_bytes);
  map on;
  if (now.data(block_mode) != mode_exploring || at == 0 ||
      !read_map([&](std::uint16_t offset) { return now.at(at + offset); },
                on) ||
      !map::has(x, y) || (facing & 1U) != 0 || facing > scene_west) {
    return scene_trouble::elsewhere;
  }
  out.screen = scene_screen::explore;
  out.disk = only_disk;
  out.area = now.data(block_map_number);
  if (const std::uint32_t name = now.follow(block_place, longest_name);
      name != 0) {
    say_zone(read_label([&](unsigned i) { return now.at(name + i); }).view(),
             out);
  }
  out.x = x;
  out.y = y;
  out.facing = facing;
  out.stored_x = x;
  out.stored_y = y;
  out.stored_facing = facing;

  const automap_record* page =
      kept == nullptr ? nullptr
                      : kept->find_paged(only_disk, any_area, out.area, x, y);
  std::array<map_format::sight_cell, map_format::sight_cells_max> seen{};
  const std::size_t count = sight_from(on, x, y, facing, seen);
  for (std::size_t i = 0; i < count; ++i) {
    out.view[i] = square_at(on, seen[i].x, seen[i].y, page);
  }
  out.view_count = static_cast<std::uint8_t>(count);

  out.map_kept = kept != nullptr;
  for (unsigned row = 0; page != nullptr && row < map_side; ++row) {
    for (unsigned column = 0; column < map_side; ++column) {
      if (automap_state::seen(*page, column, row)) {
        out.map[out.map_count++] = square_at(on, column, row, page);
      }
    }
  }
  return scene_trouble::none;
}

bool is_fighting(std::span<const std::uint8_t> ram,
                 std::uint32_t image) noexcept {
  const scene_memory now(ram, image);
  return recognized([&now](std::uint16_t at) { return now.data(at); }) &&
         now.data(block_mode) == mode_fighting;
}

}  // namespace amberfolio::machine::tithe
