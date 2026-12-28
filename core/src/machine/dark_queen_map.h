// SPDX-License-Identifier: AGPL-3.0-only
//
// The Dark Queen of Krynn's interior maps, as its automap panel draws them
// and the scene read says them: what automap_faces.h is for the four
// programs whose maps are sixteen squares a side.
//
// Its maps are of any size up to `most_squares`, the largest side forty,
// each with the number of its wall sets and four planes of a byte a square.
// Coordinates are in map order, y growing southward, and the faces of a
// square are numbered as the party's facing is: north 0, east 2, south 4,
// west 6.
//
// **What a wall is** is not in the map. It holds a wall's number, one to
// fifteen, five to each of three wall sets, and whether the party can go
// through it; the pictures say the rest. So `kind_of` is a table by wall
// set, made by looking at each: a door, an opening, a window, or a wall.
//
// Nothing here reads the machine: the panel reads the map through the bus
// and the scene read out of the machine's memory, both by `read_map`.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

#include "automap_faces.h"

namespace amberfolio::machine::dark_queen {

/// The map block, behind the far pointer `data_map`: a height, a width and
/// the three wall sets, then the four planes, a fixed distance apart
/// whatever the size of the map.
inline constexpr std::uint16_t data_map = 0xCA08;
inline constexpr std::uint16_t map_height_at = 0;
inline constexpr std::uint16_t map_width_at = 1;
inline constexpr std::uint16_t map_wall_sets_at = 2;
inline constexpr std::uint16_t map_planes_at = 8;
inline constexpr std::uint16_t map_plane_bytes = 0x310;
inline constexpr std::uint16_t map_block_bytes =
    map_planes_at + (4 * map_plane_bytes);

/// The party's place, three bytes: column, row, facing.
inline constexpr std::uint16_t data_party_x = 0xC9F0;
inline constexpr std::uint16_t data_party_y = 0xC9F1;
inline constexpr std::uint16_t data_party_facing = 0xC9F2;

/// In the game-state block (`data_state`): the map's number, and whether
/// the party is looking at it from inside rather than at a picture.
inline constexpr std::uint16_t state_map_number = 0x13;
inline constexpr std::uint16_t state_first_person = 0x22;

inline constexpr unsigned most_squares = map_plane_bytes;
inline constexpr unsigned longest_side = 40;
inline constexpr std::uint8_t no_wall_set = 0xFF;

struct map {
  std::uint8_t width{};
  std::uint8_t height{};
  std::array<std::uint8_t, 3> wall_sets{};
  /// North and east faces, a nibble each; south and west; and a bit a face,
  /// by its lane, for one the party can go through.
  std::array<std::uint8_t, most_squares> north_east{};
  std::array<std::uint8_t, most_squares> south_west{};
  std::array<std::uint8_t, most_squares> passable{};

  [[nodiscard]] bool has(int x, int y) const noexcept {
    return x >= 0 && y >= 0 && std::cmp_less(x, width) &&
           std::cmp_less(y, height);
  }
  [[nodiscard]] std::size_t square(unsigned x, unsigned y) const noexcept {
    return (std::size_t{y} * width) + x;
  }
  /// The number of the wall on `lane` of a square, zero for none.
  [[nodiscard]] std::uint8_t face(unsigned x, unsigned y,
                                  unsigned lane) const noexcept;
  [[nodiscard]] bool can_pass(unsigned x, unsigned y,
                              unsigned lane) const noexcept;
};

/// The map block into `out`, a byte at a time through `byte_at`, called with
/// the offset into the block. False for a size no map has.
template <typename ByteAt>
[[nodiscard]] bool read_map(ByteAt byte_at, map& out) {
  out.height = byte_at(map_height_at);
  out.width = byte_at(map_width_at);
  const unsigned squares = unsigned{out.height} * out.width;
  if (out.height == 0 || out.width == 0 || out.height > longest_side ||
      out.width > longest_side || squares > most_squares) {
    return false;
  }
  for (std::size_t i = 0; i < out.wall_sets.size(); ++i) {
    out.wall_sets[i] =
        byte_at(static_cast<std::uint16_t>(map_wall_sets_at + i));
  }
  const auto plane = [&](unsigned which, std::size_t i) {
    return byte_at(static_cast<std::uint16_t>(map_planes_at +
                                              (which * map_plane_bytes) + i));
  };
  for (std::size_t i = 0; i < squares; ++i) {
    out.north_east[i] = plane(0, i);
    out.south_west[i] = plane(1, i);
    out.passable[i] = plane(3, i);
  }
  return true;
}

/// What a wall's picture shows.
enum class wall_kind : std::uint8_t {
  wall,
  door,
  /// An arch, a gap, a stair, a stand of trees thin enough to see through.
  opening,
  /// A window: a way through on the maps that let the party step out of one,
  /// and part of the wall on the others.
  window,
};

/// What wall `number` of `on` is, and the palette's colour for it.
[[nodiscard]] wall_kind kind_of(const map& on, std::uint8_t number) noexcept;
[[nodiscard]] std::uint8_t colour_of(const map& on,
                                     std::uint8_t number) noexcept;

/// What is between a square and the one beside it on `lane`, both sides of
/// it asked as `map_format::border_of` asks them. `crossed` says the party
/// has gone through it: a wall that lets the party through is a wall to look
/// at, and is a way through only once it is known to be one.
[[nodiscard]] map_format::border border_of(const map& on, unsigned x,
                                           unsigned y, unsigned lane,
                                           bool crossed) noexcept;

/// The squares seen from (`x`, `y`) looking along `facing`, by the rule of
/// `map_format::sight_from`: as far ahead as nothing stands between, and to
/// both sides of each square of that.
[[nodiscard]] std::size_t sight_from(
    const map& on, unsigned x, unsigned y, unsigned facing,
    std::span<map_format::sight_cell, map_format::sight_cells_max>
        out) noexcept;

/// What a map is called, `soft_break`s in it (automap_faces.h), and
/// `AREA <n>` in `fallback` for one with no name.
[[nodiscard]] std::string_view name_of(
    std::uint8_t number, map_format::zone_fallback& fallback) noexcept;

}  // namespace amberfolio::machine::dark_queen
