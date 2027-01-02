// SPDX-License-Identifier: AGPL-3.0-only
//
// What the picture a host shows (presentation.h) has to know of a program
// to draw its streets and its fights itself: one row per program the two
// seams about the picture are available on (seam_view.cpp).
//
// The programs are one engine, so these are the same things in other
// places, and what differs beyond that is how pictures are kept
// (stored_picture.h) and what is painted behind the walls. The facts and
// how each was measured are `docs/seams.md` §10's.

#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "amberfolio/machine/program_profile.h"
#include "field_facts.h"
#include "stored_picture.h"

namespace amberfolio::machine {

class machine;

/// What the program paints behind the walls of its view, 88 pixels by 88.
enum class backdrop_kind : std::uint8_t {
  /// Four colours, each from a row of its own on (`data_backdrop`).
  colours,
  /// The colours, a picture of the ground over them, and a mountain range
  /// or the sun in the sky.
  scenery,
  /// One of two pictures of the whole: under a roof, and under the sky.
  pictures,
};

/// Where a program keeps what a street is made of.
struct street_facts {
  const program_profile& profile;

  /// The walls' descriptions, a far pointer. One is 156 bytes: the tiles of
  /// each of the ten pictures of a wall, one after another. Wall kinds
  /// count from one.
  std::uint16_t data_walls{};
  /// The tiles, eight pixels by eight, in banks with a far pointer each, by
  /// the first number in each; `tile_banks` of them.
  const picture_format& tiles;
  std::uint16_t data_tile_banks{};
  std::uint8_t tile_banks{};
  std::array<std::uint8_t, 4> tile_begins{};
  /// The ten pictures a wall has, as tables of ten one after another: where
  /// in a wall's description each begins, how many tiles wide and high it
  /// is, and where in the window it goes, in tiles; the last two are words,
  /// signed.
  std::uint16_t data_shapes{};

  /// The two areas beyond whose edge there is nothing. In every other the
  /// program repeats the opposite edge there.
  std::array<std::uint8_t, 2> closed_areas{};

  /// What a script has put in the view: a figure, and a picture over the
  /// whole of it.
  std::uint16_t data_figure_up{};
  std::uint16_t data_picture_up{};

  backdrop_kind backdrop{backdrop_kind::colours};
  /// `colours` and `scenery`: the four colours.
  std::uint16_t data_backdrop{};
  /// `scenery`: whether the display has the colours for it; without, there
  /// are only the four. Then the pictures, a far pointer each, and the word
  /// of the area record that is the hour.
  std::uint16_t data_scenery{};
  std::uint16_t data_mountains{};
  std::uint16_t data_sun{};
  std::uint16_t data_ground{};
  std::uint16_t area_hour{};
  /// `pictures`: the two, a far pointer each.
  std::uint16_t data_roofed{};
  std::uint16_t data_open{};
};

/// Where a program keeps the pictures of a fight's squares and figures. What
/// is on the squares is its `grid_facts` (field_facts.h).
struct fight_facts {
  const grid_facts& grid;
  const picture_format& pictures;
  /// The squares' pictures, a far pointer to them; and where there are two
  /// banks of them, a second one after it, for the numbers with bit 7 set.
  std::uint16_t data_square_banks{};
  bool two_square_banks{};
  /// What a ground number is drawn as that is off the grid, or has no
  /// picture: those past `last_ground`.
  std::uint8_t ground_nowhere{};
  std::uint8_t last_ground{0xFF};
  /// The figures' pictures: a far pointer a picture, eight bytes a slot, the
  /// standing pose first and the striking one after it.
  std::uint16_t data_figure_pictures{};
  /// In a figure's record: its picture's slot, and a far pointer to what it
  /// is doing in this fight, where the way it faces is.
  std::uint16_t record_picture_slot{};
  std::uint16_t record_action{};
  std::uint16_t action_facing{};
};

struct view_program {
  street_facts street;
  fight_facts fight;
  /// Its overland is squares of a field too (wide_field.cpp).
  bool overland_field{};
};

/// The programs there is a row for, for a seam's `fingerprints`.
inline constexpr std::array<std::string_view, 4> view_fingerprints =
    fingerprints_of(std::array{&pool_of_radiance, &curse_of_the_azure_bonds,
                               &secret_of_the_silver_blades,
                               &pools_of_darkness});

/// The row of the program this machine runs, or nothing.
[[nodiscard]] const view_program* view_program_of(const machine& box) noexcept;

/// The program's memory, by its data segment.
[[nodiscard]] scene_memory view_memory_of(const machine& box,
                                          const view_program& program) noexcept;

}  // namespace amberfolio::machine
