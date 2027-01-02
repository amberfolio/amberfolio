// SPDX-License-Identifier: AGPL-3.0-only
//
// The fields of squares a program keeps whole, as their two readers share
// them: the scene read (scene.cpp), which says what is on them, and the
// picture beside their windows (wide_field.cpp), which draws it. The
// overland's facts are `docs/explored-overlay.md` §2's and a fight's are
// `docs/hosts.md` §13's.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "amberfolio/machine/scene.h"

namespace amberfolio::machine {

// --- The tactical grid -----------------------------------------------------
//
// The setup writes these and the drawing reads them, which is each one's
// second route; the round loop and the move step are the others named. Their
// shapes are the same in every program that is this engine.

/// The figures (a program's `data_slot_records` and `data_slot_squares`): a
/// table of far pointers to their records, one-based, at a stride of four,
/// and beside it a table of their squares at the same stride: column, row,
/// the slot's own number, and its shape (zero: not on the grid). Slot 0's
/// shape byte is the number of slots.
inline constexpr std::uint16_t slot_stride = 4;
inline constexpr std::uint16_t square_column = 0;
inline constexpr std::uint16_t square_row = 1;
inline constexpr std::uint16_t square_shape = 3;

/// The four shapes: one square, the square and the one below it, the
/// square and the one east of it, and two by two.
struct shape_size {
  std::uint8_t width;
  std::uint8_t height;
};
inline constexpr std::array<shape_size, 5> shapes{{{.width = 0, .height = 0},
                                                   {.width = 1, .height = 1},
                                                   {.width = 1, .height = 2},
                                                   {.width = 2, .height = 1},
                                                   {.width = 2, .height = 2}}};

/// The fight's block (a program's `data_combat_block`): a far pointer to it;
/// the window's top-left square at `+2` and `+3`; the ground, a byte a
/// square, fifty to a row, from `+7`. The scroll keeps the window's
/// top-left where the whole window is on the grid.
inline constexpr std::uint16_t block_window_x = 2;
inline constexpr std::uint16_t block_window_y = 3;
inline constexpr std::uint16_t block_ground = 7;
inline constexpr std::uint32_t block_bytes =
    block_ground + (scene_combat_columns * scene_combat_rows);
inline constexpr int window_x_max = scene_combat_columns - scene_combat_side;
inline constexpr int window_y_max = scene_combat_rows - scene_combat_side;

/// The ground numbers' table (a program's `data_ground_cost`), four bytes a
/// number: the first is what it costs to step onto, the last the picture it
/// is drawn as. Ground 0 is off the grid.
inline constexpr std::uint16_t ground_cost_stride = 4;
inline constexpr std::uint16_t ground_picture = 3;
inline constexpr std::uint8_t ground_off_grid = 0;

// --- Where the programs keep them --------------------------------------------

/// The tactical grid's tables in one program, and how long a figure's record
/// is.
struct grid_facts {
  std::uint16_t data_slot_records;
  std::uint16_t data_slot_squares;
  std::uint16_t data_combat_block;
  std::uint16_t data_ground_cost;
  std::uint16_t record_bytes;
};

inline constexpr grid_facts pool_of_radiance_grid{.data_slot_records = 0x65B9,
                                                  .data_slot_squares = 0x5F27,
                                                  .data_combat_block = 0x6716,
                                                  .data_ground_cost = 0x2744,
                                                  .record_bytes = 0x11D};
inline constexpr grid_facts curse_of_the_azure_bonds_grid{
    .data_slot_records = 0x6D4F,
    .data_slot_squares = 0x66BD,
    .data_combat_block = 0x6EAC,
    .data_ground_cost = 0x26A4,
    .record_bytes = 0x1A6};
inline constexpr grid_facts secret_of_the_silver_blades_grid{
    .data_slot_records = 0x8571,
    .data_slot_squares = 0x7EDF,
    .data_combat_block = 0x86CE,
    .data_ground_cost = 0x1A9E,
    .record_bytes = 0x1B7};
inline constexpr grid_facts pools_of_darkness_grid{.data_slot_records = 0xA583,
                                                   .data_slot_squares = 0x9EF1,
                                                   .data_combat_block = 0xA6E0,
                                                   .data_ground_cost = 0x3EBA,
                                                   .record_bytes = 0x1FE};

namespace pool_of_radiance_fields {

/// The overland terrain table: 36 rows at a stride of 44, three sixteen-
/// column bands, one per wilderness area, at the per-view-kind column bias
/// in the profile's byte table.
inline constexpr std::uint16_t data_terrain = 0x3648;
inline constexpr std::uint16_t terrain_stride = 0x2C;

}  // namespace pool_of_radiance_fields

}  // namespace amberfolio::machine
