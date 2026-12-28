// SPDX-License-Identifier: AGPL-3.0-only
//
// The scene on The Dark Queen of Krynn (dark_queen_scene.h).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **What is on the screen** is the word `data_mode`: 3 the overland, 4 the
// adventuring screen, 5 a fight. A script can put the party on that screen
// with nothing to look out at, a town that is a list of doors, and then the
// state block's byte `state_first_person` is zero.
//
// **The overland** is the continent of Taladas on two pictures, one south
// of the other, each 38 squares by 15 and walked in eight directions. The
// state block has the party's square on the one that is up, and that
// picture's number.
//
// **A fight** is on a field of 50 squares by 25 (`data_field`: the window's
// top left square, two words, and a byte a square from +9). A figure's
// number, from one, is its row in the table of records and in that of
// places. A square's number is its row in `data_ground_cost`, whose first
// byte is what a step onto it costs, 0xFF for never; past the field's edge
// is a zero. The seven squares by seven the window shows are drawn from it.
//
// **The fallen of the party** are in a table of their own, nine bytes each
// from one on: the record, then the column and the row, a word each.
//
// **The aim bar** is two routines, `21E4:2B60` from target to target and
// `21E4:2E9C` with a cursor. Each waits in one call, returning at the
// offsets below, and each has everything it is asked here in its frame, a
// known way up the stack from that return address.

#include "dark_queen_scene.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/scene.h"
#include "automap_faces.h"
#include "dark_queen.h"
#include "dark_queen_map.h"
#include "scene_parts.h"

namespace amberfolio::machine::dark_queen {
namespace {

// The state block's bytes, beyond the ones dark_queen_map.h has.
constexpr std::uint16_t state_script = 0x16;
constexpr std::uint16_t state_overland = 0x24;
constexpr std::uint16_t state_overland_column = 0x25;
constexpr std::uint16_t state_overland_row = 0x26;
constexpr std::uint16_t state_large_picture = 0x3E;
constexpr std::uint8_t picture_of_the_north = 240;
constexpr std::uint32_t state_reach = 0x40;

constexpr unsigned overland_columns = 38;
constexpr unsigned overland_rows = 15;

/// It comes on one disk and has no number for it.
constexpr std::uint8_t only_disk = 1;

// A record's, beyond dark_queen.h's.
constexpr std::uint16_t record_computer = 0x18C;
constexpr std::uint16_t record_armour_class = 0x18E;
constexpr std::uint32_t record_bytes = 0x19E;

/// What the sheet takes the record's armour class from.
constexpr int armour_class_base = 0x3C;

// A combatant's place: column and row, a word each, and its size.
constexpr std::uint16_t place_row = 2;

/// The sizes, in squares.
struct shape_size {
  std::uint8_t width;
  std::uint8_t height;
};
constexpr std::array<shape_size, 6> shapes{{{.width = 0, .height = 0},
                                            {.width = 1, .height = 1},
                                            {.width = 1, .height = 2},
                                            {.width = 2, .height = 1},
                                            {.width = 2, .height = 2},
                                            {.width = 3, .height = 2}}};

constexpr std::uint16_t data_field = 0xBEDB;
constexpr std::uint16_t field_window_x = 2;
constexpr std::uint16_t field_window_y = 4;
constexpr std::uint16_t field_ground = 9;
constexpr std::uint32_t field_bytes =
    field_ground + (scene_combat_columns * scene_combat_rows);

constexpr std::uint16_t data_ground_cost = 0x6197;
constexpr std::uint16_t ground_cost_stride = 4;
constexpr std::uint8_t ground_off_field = 0;
constexpr std::uint8_t cost_blocked = 0xFF;

constexpr std::uint16_t data_fallen = 0xC526;
constexpr std::uint16_t data_fallen_count = 0xC5D3;
constexpr std::uint16_t fallen_bytes = 9;
constexpr std::uint16_t fallen_column = 4;
constexpr std::uint16_t fallen_row = 6;
/// The count is the byte after the table.
constexpr std::uint8_t most_fallen = 18;

// The aim bar's two waits: where each call returns, and how far above that
// address on the stack the routine's own frame is.
constexpr std::uint16_t aim_paragraph = 0x21E4;
constexpr std::uint16_t target_returns = 0x2D39;
constexpr std::uint16_t target_frame = 0x1C;
constexpr std::uint16_t manual_returns = 0x329B;
constexpr std::uint16_t manual_frame = 0x20;
/// Farther up than the bar's own routines ever put it.
constexpr std::uint16_t deepest_wait = 0x400;

// Both frames, from BP.
constexpr int aim_range_shown = 0x10;  // a byte: an attack and not a spell
// From target to target: the record aimed at, its square and its range.
constexpr int target_record = 0x0A;
constexpr int target_column = 0x18;
constexpr int target_row = 0x1A;
constexpr int target_range = -0x06;
// With the cursor: the same, and the square the line to it ended on.
constexpr int manual_record = 0x0A;
constexpr int manual_column = 0x22;
constexpr int manual_row = 0x24;
constexpr int manual_range = -0x0A;
constexpr int manual_line_column = -0x07;
constexpr int manual_line_row = -0x06;

/// The words of the bar that is up, twenty pairs of a word's number and its
/// letter, 0xFF for none.
constexpr std::uint16_t data_bar_words = 0xAF15;
constexpr unsigned most_bar_words = 20;
constexpr std::uint8_t letter_target = 'T';

[[nodiscard]] scene_square square_at(const map& on, unsigned x, unsigned y,
                                     const automap_record* page) {
  scene_square square{.x = static_cast<std::uint8_t>(x),
                      .y = static_cast<std::uint8_t>(y)};
  for (std::size_t i = 0; i < map_format::lanes.size(); ++i) {
    const auto lane = map_format::lanes[i];
    square.faces[i] = face_word(border_of(
        on, x, y, lane,
        page != nullptr && automap_state::numbered_crossed(*page, x, y, lane)));
  }
  return square;
}

/// Which place it is: the map by its number, or the overland by its
/// script's, which has no map.
void name_place(const scene_memory& ram, std::uint32_t state, scene& out) {
  out.disk = only_disk;
  if (ram.at(state + state_overland) == 1) {
    out.area = ram.at(state + state_script);
    say_zone(ram.at(state + state_large_picture) == picture_of_the_north
                 ? "NORTHERN TALADAS"
                 : "SOUTHERN TALADAS",
             out);
    return;
  }
  out.area = ram.at(state + state_map_number);
  map_format::zone_fallback fallback{};
  say_zone(name_of(out.area, fallback), out);
}

[[nodiscard]] bool read_explore(const scene_memory& ram, std::uint32_t state,
                                const automap_state* kept, scene& out) {
  const std::uint32_t block = ram.follow(data_map, map_block_bytes);
  map on;
  if (ram.at(state + state_first_person) == 0 || block == 0 ||
      !read_map([&](std::uint16_t offset) { return ram.at(block + offset); },
                on)) {
    return false;
  }
  const std::uint8_t x = ram.data(data_party_x);
  const std::uint8_t y = ram.data(data_party_y);
  const std::uint8_t facing = ram.data(data_party_facing);
  if (!on.has(x, y) || (facing & 1U) != 0 || facing > scene_west) {
    return false;
  }
  out.screen = scene_screen::explore;
  name_place(ram, state, out);
  out.x = x;
  out.y = y;
  out.facing = facing;
  out.stored_x = x;
  out.stored_y = y;
  out.stored_facing = facing;

  const auto page_of = [&](unsigned column, unsigned row) {
    return kept == nullptr
               ? nullptr
               : kept->find_paged(only_disk, 0, out.area, column, row);
  };
  std::array<map_format::sight_cell, map_format::sight_cells_max> seen{};
  const std::size_t count = sight_from(on, x, y, facing, seen);
  for (std::size_t i = 0; i < count; ++i) {
    out.view[i] =
        square_at(on, seen[i].x, seen[i].y, page_of(seen[i].x, seen[i].y));
  }
  out.view_count = static_cast<std::uint8_t>(count);

  out.map_kept = kept != nullptr;
  for (unsigned row = 0; kept != nullptr && row < on.height; ++row) {
    for (unsigned column = 0; column < on.width; ++column) {
      const automap_record* page = page_of(column, row);
      if (page != nullptr && automap_state::seen(*page, column, row)) {
        out.map[out.map_count++] = square_at(on, column, row, page);
      }
    }
  }
  return true;
}

[[nodiscard]] bool read_overland(const scene_memory& ram, std::uint32_t state,
                                 scene& out) {
  const std::uint8_t column = ram.at(state + state_overland_column);
  const std::uint8_t row = ram.at(state + state_overland_row);
  const std::uint8_t facing = ram.data(data_party_facing);
  if (ram.at(state + state_overland) != 1 || column >= overland_columns ||
      row >= overland_rows || facing > scene_north_west) {
    return false;
  }
  out.screen = scene_screen::travel;
  name_place(ram, state, out);
  out.x = column;
  out.y = row;
  out.facing = facing;
  return true;
}

[[nodiscard]] scene_combatant combatant_at(const scene_memory& ram,
                                           std::uint32_t record) {
  scene_combatant who{};
  while (who.name_length < scene_name_max) {
    const std::uint8_t ch = ram.at(record + record_name + who.name_length);
    if (ch == 0) {
      break;
    }
    who.name[who.name_length++] = static_cast<char>(ch);
  }
  who.side = ram.word_at(record + record_side) == side_party
                 ? scene_side::party
                 : scene_side::enemy;
  who.player = ram.at(record + record_computer) == 0;
  who.standing = ram.at(record + record_able) != 0;
  const std::uint16_t status = ram.word_at(record + record_status);
  who.status = status <= static_cast<std::uint16_t>(scene_status::gone)
                   ? static_cast<scene_status>(status)
                   : scene_status::okay;
  who.hp = ram.at(record + record_hit_points);
  who.ac = armour_class_base -
           static_cast<int>(ram.at(record + record_armour_class));
  return who;
}

/// Where a member who is off the field fell.
void place_fallen(const scene_memory& ram, std::uint32_t record,
                  scene_combatant& who) {
  const std::uint8_t count = std::min(ram.data(data_fallen_count), most_fallen);
  for (unsigned i = 1; i <= count; ++i) {
    const auto body =
        static_cast<std::uint16_t>(data_fallen + (i * fallen_bytes));
    if (ram.follow(body, record_bytes) == record) {
      who.placed = true;
      who.x = ram.data(static_cast<std::uint16_t>(body + fallen_column));
      who.y = ram.data(static_cast<std::uint16_t>(body + fallen_row));
      who.width = 1;
      who.height = 1;
    }
  }
}

[[nodiscard]] scene_cell ground_at(const scene_memory& ram, std::uint32_t field,
                                   unsigned x, unsigned y) {
  const std::uint8_t ground =
      ram.at(field + field_ground + (y * scene_combat_columns) + x);
  scene_cell cell{.terrain = ground};
  if (ground == ground_off_field) {
    cell.move = scene_move::edge;
    return cell;
  }
  const std::uint8_t cost = ram.data(static_cast<std::uint16_t>(
      data_ground_cost + (ground * ground_cost_stride)));
  if (cost == cost_blocked) {
    cell.move = scene_move::blocked;
  } else {
    cell.cost = cost;
  }
  return cell;
}

/// Where on the stack the call that returns to `21E4:returns` is, zero for
/// nowhere: the program is not in it.
[[nodiscard]] std::uint32_t call_on_the_stack(const scene_memory& ram,
                                              std::uint32_t image_base,
                                              far_pointer stack,
                                              std::uint16_t returns) {
  const auto segment =
      static_cast<std::uint16_t>((image_base >> 4U) + aim_paragraph);
  const std::uint32_t base = std::uint32_t{stack.segment} * 16U;
  const std::uint32_t top = stack.offset;
  for (std::uint32_t at = top; at < top + deepest_wait; at += 2) {
    if (ram.word_at(base + at) == returns &&
        ram.word_at(base + at + 2) == segment) {
      return base + at;
    }
  }
  return 0;
}

[[nodiscard]] bool target_offered(const scene_memory& ram) {
  for (unsigned i = 0; i < most_bar_words; ++i) {
    if (ram.data(static_cast<std::uint16_t>(data_bar_words + (2 * i) + 1)) ==
        letter_target) {
      return true;
    }
  }
  return false;
}

/// The aim bar, while it waits. Its figures are the ones `listed`.
void read_aim(const scene_memory& ram, std::uint32_t image_base,
              far_pointer stack, std::span<const std::uint32_t> listed,
              scene& out) {
  const auto listed_as = [&](std::uint32_t record) {
    for (std::size_t i = 0; i < listed.size(); ++i) {
      if (record != 0 && listed[i] == record) {
        return static_cast<int>(i);
      }
    }
    return -1;
  };
  scene_aim aim{};
  if (const std::uint32_t call =
          call_on_the_stack(ram, image_base, stack, target_returns);
      call != 0) {
    const auto in_frame = [frame = call + target_frame](int offset) {
      return frame + static_cast<std::uint32_t>(offset);
    };
    aim.mode = scene_aim_mode::target;
    aim.x = ram.at(in_frame(target_column));
    aim.y = ram.at(in_frame(target_row));
    aim.under = listed_as(ram.far_at(in_frame(target_record), record_bytes));
    if (ram.at(in_frame(aim_range_shown)) != 0) {
      aim.range = ram.word_at(in_frame(target_range));
    }
  } else if (const std::uint32_t manual =
                 call_on_the_stack(ram, image_base, stack, manual_returns);
             manual != 0) {
    const auto in_frame = [frame = manual + manual_frame](int offset) {
      return frame + static_cast<std::uint32_t>(offset);
    };
    aim.mode = scene_aim_mode::manual;
    aim.x = ram.at(in_frame(manual_column));
    aim.y = ram.at(in_frame(manual_row));
    aim.under = listed_as(ram.far_at(in_frame(manual_record), record_bytes));
    const bool line_arrived = ram.at(in_frame(manual_line_column)) == aim.x &&
                              ram.at(in_frame(manual_line_row)) == aim.y;
    if (ram.at(in_frame(aim_range_shown)) != 0 && line_arrived) {
      aim.range = ram.word_at(in_frame(manual_range));
    }
  } else {
    return;
  }
  if (aim.x >= scene_combat_columns || aim.y >= scene_combat_rows) {
    return;
  }
  aim.target = target_offered(ram);
  out.aim = aim;
}

[[nodiscard]] bool read_combat(const scene_memory& ram, std::uint32_t state,
                               std::uint32_t image_base, far_pointer stack,
                               scene& out) {
  const std::uint32_t field = ram.follow(data_field, field_bytes);
  const std::uint8_t figures = ram.data(data_combatants);
  if (field == 0 || figures == 0 || figures > scene_combatants_max) {
    return false;
  }
  const unsigned window_x = ram.word_at(field + field_window_x);
  const unsigned window_y = ram.word_at(field + field_window_y);
  if (window_x + scene_combat_side > scene_combat_columns ||
      window_y + scene_combat_side > scene_combat_rows) {
    return false;
  }
  out.screen = scene_screen::combat;
  name_place(ram, state, out);
  out.window_x = static_cast<int>(window_x);
  out.window_y = static_cast<int>(window_y);

  const std::uint32_t actor = ram.follow(data_current_member, record_bytes);
  std::array<std::uint32_t, scene_combatants_max> listed{};
  for (unsigned i = 1; i <= figures; ++i) {
    const std::uint32_t record = ram.follow(
        static_cast<std::uint16_t>(data_combatant_records + (i * 4U)),
        record_bytes);
    if (record == 0) {
      continue;
    }
    scene_combatant who = combatant_at(ram, record);
    const auto place =
        static_cast<std::uint16_t>(data_combatant_places + (i * place_bytes));
    const std::uint8_t size =
        ram.data(static_cast<std::uint16_t>(place + place_size));
    if (size != 0 && size < shapes.size()) {
      who.placed = true;
      who.x = ram.data(place);
      who.y = ram.data(static_cast<std::uint16_t>(place + place_row));
      who.width = shapes[size].width;
      who.height = shapes[size].height;
    } else if (who.side == scene_side::party) {
      place_fallen(ram, record, who);
    }
    if (who.x >= scene_combat_columns || who.y >= scene_combat_rows) {
      who.placed = false;
    }
    // The party's own wherever they are; an enemy only where the screen
    // shows one, which a fallen enemy never is.
    if (who.side == scene_side::enemy &&
        !(who.placed && who.standing && in_window(out, who))) {
      continue;
    }
    const bool acting = record == actor;
    who.health_shown = who.side == scene_side::party || acting;
    if (!who.health_shown) {
      who.hp = 0;
      who.ac = 0;
    }
    if (acting) {
      out.turn = out.combatant_count;
      out.waiting = who.player && who.standing;
    }
    listed[out.combatant_count] = record;
    out.combatants[out.combatant_count++] = who;
  }

  for (unsigned i = 0; i < scene_combat_side; ++i) {
    for (unsigned j = 0; j < scene_combat_side; ++j) {
      out.ground[(i * scene_combat_side) + j] =
          ground_at(ram, field, window_x + j, window_y + i);
    }
  }
  measure_from_actor(out);
  out.aim_kept = true;
  read_aim(ram, image_base, stack, std::span(listed).first(out.combatant_count),
           out);
  return true;
}

}  // namespace

scene_trouble read_scene(std::span<const std::uint8_t> ram,
                         std::uint32_t image_base, far_pointer stack,
                         const automap_state* kept, scene& out) noexcept {
  out = {};
  const scene_memory now(ram, image_base + at(dgroup_paragraph, 0));
  const std::uint32_t state = now.follow(data_state, state_reach);
  bool found = false;
  if (state != 0) {
    switch (now.data_word(data_mode)) {
      case mode_adventure:
        found = read_explore(now, state, kept, out);
        break;
      case mode_overland:
        found = read_overland(now, state, out);
        break;
      case mode_combat:
        found = read_combat(now, state, image_base, stack, out);
        break;
      default:
        break;
    }
  }
  if (!found) {
    out = {};
    return scene_trouble::elsewhere;
  }
  return scene_trouble::none;
}

}  // namespace amberfolio::machine::dark_queen
