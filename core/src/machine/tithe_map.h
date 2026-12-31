// SPDX-License-Identifier: AGPL-3.0-only
//
// The Candle Tithe's map, as its automap panel draws it and the scene read
// says it: what automap_faces.h is for the four programs with one map
// format and dark_queen_map.h for The Dark Queen of Krynn.
//
// Sixteen squares by sixteen, behind the block's far pointer `block_map`.
// Two bytes are its width and height and six are unused. Then four bytes a
// square, its sides north, east, south and west, in rows from the
// north-west corner; then a byte a square, the number of the place it is
// in, zero for rock the party can never stand on.
//
// A side is zero where nothing is. Bit 7 says the party can go through it,
// bits 6 to 4 what it is, and the rest which picture is on it, which nobody
// here needs. **A wall the party can go through is a secret door**, and is a
// wall to anyone who asks until the party has gone through it.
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

#include "amberfolio/machine/automap.h"
#include "automap_faces.h"

namespace amberfolio::machine::tithe {

inline constexpr unsigned map_side = 16;
inline constexpr unsigned map_squares = map_side * map_side;
inline constexpr unsigned sides = 4;
inline constexpr std::uint16_t map_width_at = 0;
inline constexpr std::uint16_t map_height_at = 1;
inline constexpr std::uint16_t map_sides_at = 8;
inline constexpr std::uint16_t map_places_at =
    map_sides_at + (sides * map_squares);
inline constexpr std::uint16_t map_bytes = map_places_at + map_squares;

/// The automap's record of it (`automap_map_kind::paged`): there is no disk
/// to number and one area.
inline constexpr std::uint8_t only_disk = 1;
inline constexpr std::uint8_t any_area = 0;

struct map {
  std::array<std::uint8_t, std::size_t{sides} * map_squares> side{};
  std::array<std::uint8_t, map_squares> place{};

  [[nodiscard]] static bool has(int x, int y) noexcept {
    return x >= 0 && y >= 0 && std::cmp_less(x, map_side) &&
           std::cmp_less(y, map_side);
  }
  /// The side of a square on `lane` (automap_faces.h).
  [[nodiscard]] std::uint8_t on(unsigned x, unsigned y,
                                unsigned lane) const noexcept {
    return side[(((y * map_side) + x) * sides) + ((lane & 6U) / 2U)];
  }
  /// Whether it is a square the party can be on.
  [[nodiscard]] bool is_ground(unsigned x, unsigned y) const noexcept {
    return place[(y * map_side) + x] != 0;
  }
};

/// The map into `out`, a byte at a time through `byte_at`, called with the
/// offset into it. False for one of another size.
template <typename ByteAt>
[[nodiscard]] bool read_map(ByteAt byte_at, map& out) {
  if (byte_at(map_width_at) != map_side || byte_at(map_height_at) != map_side) {
    return false;
  }
  for (std::size_t i = 0; i < out.side.size(); ++i) {
    out.side[i] = byte_at(static_cast<std::uint16_t>(map_sides_at + i));
  }
  for (std::size_t i = 0; i < out.place.size(); ++i) {
    out.place[i] = byte_at(static_cast<std::uint16_t>(map_places_at + i));
  }
  return true;
}

/// What is between a square and the one beside it.
enum class edge : std::uint8_t {
  open,
  wall,
  /// An opening the party can walk through.
  passage,
  door,
  /// A door that does not let the party through.
  shut,
  /// Bars, or an arcade with a sill: to be looked through and no more.
  barrier,
};

/// `crossed` says the party has gone through it, which is what makes a wall
/// that lets it through a door.
[[nodiscard]] edge edge_of(const map& of, unsigned x, unsigned y, unsigned lane,
                           bool crossed) noexcept;

/// The squares seen from (`x`, `y`) looking along `facing`, by the rule every
/// panel has (`map_format::sight_from`).
[[nodiscard]] std::size_t sight_from(
    const map& of, unsigned x, unsigned y, unsigned facing,
    std::span<map_format::sight_cell, map_format::sight_cells_max>
        out) noexcept;

/// A place's name with `soft_break`s (automap_faces.h) in the words too long
/// for the panel's label, and no more of it than fits.
class place_label {
 public:
  explicit place_label(std::string_view name) noexcept;
  [[nodiscard]] std::string_view view() const noexcept {
    return {text_.data(), length_};
  }

 private:
  std::array<char, 40> text_{};
  std::size_t length_{};
};

/// The longest name read out of the program.
inline constexpr unsigned longest_name = 24;

/// The name that `byte_at` has the characters of, ended by a zero.
template <typename ByteAt>
[[nodiscard]] place_label read_label(ByteAt byte_at) {
  std::array<char, longest_name> text{};
  unsigned length = 0;
  while (length < text.size()) {
    const auto character = static_cast<char>(byte_at(length));
    if (character < ' ' || character > '~') {
      break;
    }
    text[length++] = character;
  }
  return place_label({text.data(), length});
}

}  // namespace amberfolio::machine::tithe
