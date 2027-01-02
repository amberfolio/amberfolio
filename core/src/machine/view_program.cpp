// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows. view_program.h says what each fact is; `docs/seams.md` §10 has
// them by program, with how each was measured.

#include "view_program.h"

#include <array>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "field_facts.h"
#include "scene_parts.h"
#include "stored_picture.h"

namespace amberfolio::machine {
namespace {

/// The first number in each bank of tiles, on the programs that have four.
constexpr std::array<std::uint8_t, 4> four_tile_banks{0x01, 0x2E, 0x74, 0xBA};

constexpr view_program pool_of_radiance_view{
    .street = {.profile = pool_of_radiance,
               .data_walls = 0x6A58,
               .tiles = thin_mask_format,
               .data_tile_banks = 0x5E3A,
               .tile_banks = 4,
               .tile_begins = four_tile_banks,
               .data_shapes = 0x0C8C,
               .closed_areas = {0, 10},
               .data_figure_up = 0x84C8,
               .data_picture_up = 0x84C9,
               .backdrop = backdrop_kind::colours,
               .data_backdrop = 0x6A60},
    .fight = {.grid = pool_of_radiance_grid,
              .pictures = thin_mask_format,
              .data_square_banks = 0x5E52,
              .two_square_banks = true,
              .data_figure_pictures = 0x5E5A,
              .record_picture_slot = 0xBF,
              .record_action = 0x108,
              .action_facing = 9},
    .overland_field = true};

constexpr view_program curse_of_the_azure_bonds_view{
    .street = {.profile = curse_of_the_azure_bonds,
               .data_walls = 0x721C,
               .tiles = full_mask_format,
               .data_tile_banks = 0x65D0,
               .tile_banks = 4,
               .tile_begins = four_tile_banks,
               .data_shapes = 0x0ADA,
               .closed_areas = {0, 10},
               .data_figure_up = 0x8B62,
               .data_picture_up = 0x8B63,
               .backdrop = backdrop_kind::scenery,
               .data_backdrop = 0x7224,
               .data_scenery = 0x5000,
               .data_mountains = 0x723A,
               .data_sun = 0x723E,
               .data_ground = 0x7242,
               .area_hour = 0x192},
    .fight = {.grid = curse_of_the_azure_bonds_grid,
              .pictures = full_mask_format,
              .data_square_banks = 0x65E8,
              .two_square_banks = true,
              .data_figure_pictures = 0x65F0,
              .record_picture_slot = 0x143,
              .record_action = 0x18D,
              .action_facing = 9}};

constexpr view_program secret_of_the_silver_blades_view{
    .street = {.profile = secret_of_the_silver_blades,
               .data_walls = 0x89CA,
               .tiles = full_mask_format,
               .data_tile_banks = 0x7DEA,
               .tile_banks = 4,
               .tile_begins = four_tile_banks,
               .data_shapes = 0x0AD8,
               .closed_areas = {0, 80},
               .data_figure_up = 0xA4AC,
               .data_picture_up = 0xA4AD,
               .backdrop = backdrop_kind::scenery,
               .data_backdrop = 0x89D2,
               .data_scenery = 0x6816,
               .data_mountains = 0x89E8,
               .data_sun = 0x89EC,
               .data_ground = 0x89F0,
               .area_hour = 0x192},
    .fight = {.grid = secret_of_the_silver_blades_grid,
              .pictures = full_mask_format,
              .data_square_banks = 0x7E0A,
              .two_square_banks = true,
              .data_figure_pictures = 0x7E12,
              .record_picture_slot = 0x155,
              .record_action = 0x1A1,
              .action_facing = 9}};

constexpr view_program pools_of_darkness_view{
    .street = {.profile = pools_of_darkness,
               .data_walls = 0xA9E6,
               .tiles = byte_pixel_format,
               .data_tile_banks = 0x9DA8,
               .tile_banks = 1,
               .data_shapes = 0x0D64,
               .closed_areas = {0, 80},
               .data_figure_up = 0xC56E,
               .data_picture_up = 0xC56F,
               .backdrop = backdrop_kind::pictures,
               .data_roofed = 0xC616,
               .data_open = 0xC61A},
    .fight = {.grid = pools_of_darkness_grid,
              .pictures = byte_pixel_format,
              .data_square_banks = 0x9DC0,
              .ground_nowhere = 0x15,
              .last_ground = 0x45,
              .data_figure_pictures = 0x9DC4,
              .record_picture_slot = 0x19C,
              .record_action = 0x1E7,
              .action_facing = 8}};

constexpr std::array<const view_program*, 4> programs{
    &pool_of_radiance_view, &curse_of_the_azure_bonds_view,
    &secret_of_the_silver_blades_view, &pools_of_darkness_view};
static_assert(programs.size() == view_fingerprints.size());

}  // namespace

const view_program* view_program_of(const machine& box) noexcept {
  for (const view_program* one : programs) {
    if (digest_is(box.seams().program(), one->street.profile.fingerprint)) {
      return one;
    }
  }
  return nullptr;
}

scene_memory view_memory_of(const machine& box,
                            const view_program& program) noexcept {
  return {box.memory().ram(),
          box.seams().image_base() + program.street.profile.dgroup_offset()};
}

}  // namespace amberfolio::machine
