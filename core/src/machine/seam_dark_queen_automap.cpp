// SPDX-License-Identifier: AGPL-3.0-only
//
// The automap panel (seam_automap.cpp) on The Dark Queen of Krynn: the same
// thing for a player, over a screen and a map of another kind.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **Its maps are any size**, up to forty squares a side (dark_queen_map.h),
// and the program keeps the party's place on one as a column, a row and a
// facing in map order.
//
// **The party list** is inside the frame at the upper right, columns 11h to
// 26h of rows 1 to 0Bh. `1F4E:023B` draws it whole for the selected member
// and `1F4E:0065` a row of it, both only where the byte `data_no_roster` is
// zero. What takes those cells for anything else clears them first through
// `0A62:09A1`, whose four arguments are cells: left, top, right, bottom.
//
// **Every bar waits in one loop**, `0BDB:10B2` its top, with a word that says
// what kind of bar it is: 1 is the party's own on the adventuring screen.
// Each turn of the loop asks the BIOS for a key several times over, and
// every one of them is the INT 16h at `00D7:0070`. At the party's bar Home
// and End step the party list's selection, and Page Up and Page Down draw it
// again for nothing; every other key is a move or a command.
//
//
// What the seam does
// ------------------
//
// At the party's bar, on a map the party is inside: what it sees is
// remembered, a page of sixteen squares by sixteen at a time
// (`automap_map_kind::paged`), and with the panel open a window of the map
// sixteen squares by twelve, the party in the middle of it as far as the
// map's edges let it be, is drawn over the party list. The window is what
// fits at the size of square every other game's panel has.
//
// Tab opens and closes it. While it is up the keys that only repaint the
// list are taken, as on the other games. A key is looked for at the
// interrupt itself: one that came between two turns of the loop would be
// the program's by the time the next began. Under anybody else's bar the list
// comes back, by the program's own two routines, and the panel after it.
// The wait for Return has a loop of its own and is not a question, so the
// panel stays up under it.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/text_face.h"
#include "automap_draw.h"
#include "automap_faces.h"
#include "dark_queen.h"
#include "dark_queen_map.h"
#include "dark_queen_menus.h"
#include "dark_queen_screen.h"
#include "seam_dark_queen.h"

namespace amberfolio::machine::dark_queen {
namespace {

using map_format::border;
using map_format::border_kind;
using map_format::lanes;

constexpr std::uint32_t bar_loop = at(bars_paragraph, 0x10B2);
constexpr std::uint32_t key_poll = at(0x00D7, 0x0070);

constexpr std::uint16_t text_paragraph = 0x0A62;
constexpr std::uint16_t clear_cells = 0x09A1;
constexpr std::uint16_t roster_paragraph = 0x1F4E;
constexpr std::uint16_t draw_roster = 0x023B;
constexpr std::uint16_t draw_roster_row = 0x0065;

/// The party list's cells, inside its frame.
constexpr std::uint16_t first_column = 0x11;
constexpr std::uint16_t last_column = 0x26;
constexpr std::uint16_t first_row = 0x01;
constexpr std::uint16_t last_row = 0x0B;
constexpr unsigned cell_pixels = 8;
constexpr rect panel_place{.x = first_column * cell_pixels,
                           .y = first_row * cell_pixels,
                           .width = automap_panel_width,
                           .height = (last_row - first_row + 1U) * cell_pixels};
static_assert(panel_place.x == automap_panel_x &&
              panel_place.x + panel_place.width ==
                  (last_column + 1U) * cell_pixels &&
              panel_place.height <= automap_panel_height);

/// The window of the map: how many squares of it, and the rows left over
/// above it.
constexpr unsigned window_columns = automap_map_side;
constexpr unsigned window_rows = panel_place.height / automap_cell_pixels;
constexpr int window_top =
    static_cast<int>(panel_place.height - (window_rows * automap_cell_pixels)) /
    2;

/// The floor under a square the party has seen: darker than any wall.
constexpr std::uint8_t colour_floor = 8;

/// The seam's own word (`without_the_pointer()`).
constexpr unsigned pointer_is_off = 0;

/// This program keeps no disk number, and one map is under several scripts,
/// so the map's own number is the whole of its identity.
constexpr std::uint8_t only_disk = 1;
constexpr std::uint8_t any_area = 0;

constexpr std::uint16_t key_tab = 0x0F09;
constexpr std::uint8_t scan_home = 0x47;
constexpr std::uint8_t scan_page_up = 0x49;
constexpr std::uint8_t scan_end = 0x4F;
constexpr std::uint8_t scan_page_down = 0x51;

/// Where the party is, and on which map.
struct sample {
  std::uint8_t number{};
  std::uint8_t x{};
  std::uint8_t y{};
  std::uint8_t facing{};
};

/// The party's own bar, on the adventuring screen, on a map it is inside,
/// with the party list beside it.
[[nodiscard]] bool at_the_partys_bar(cpu::processor& cpu, std::uint16_t ds) {
  return cpu.read_word(ds, data_mode) == mode_adventure &&
         cpu.read_word(ds, data_bar_kind) == kind_party &&
         cpu.read_byte(ds, data_no_roster) == 0 &&
         state_byte(cpu, ds, state_first_person) != 0;
}

/// Whether the program would draw the party list where the panel is.
[[nodiscard]] bool has_a_roster(cpu::processor& cpu, std::uint16_t ds) {
  const std::uint16_t mode = cpu.read_word(ds, data_mode);
  return mode != mode_party_menu && mode != mode_combat &&
         draws_the_party(cpu, ds);
}

[[nodiscard]] bool loaded(cpu::processor& cpu, const seam_context& ctx,
                          const seam_module& module) {
  const std::uint32_t at_byte = ctx.image_base() + module.loaded_flag_at;
  return (cpu.read_byte(static_cast<std::uint16_t>(at_byte >> 4U),
                        static_cast<std::uint16_t>(at_byte & 0x0FU)) &
          module.loaded_flag_bits) != 0;
}

/// The panel's cells cleared, by the program's own routine.
[[nodiscard]] bool clear_the_panel(seam_context& ctx) {
  // C's order: the first word pushed is the last argument.
  const std::array<std::uint16_t, 4> cells{last_row, last_column, first_row,
                                           first_column};
  return ctx.call_program(live(ctx, text_paragraph), clear_cells, cells);
}

/// The party list back over the panel: its cells cleared and the list drawn,
/// by the program's own routines. False when there is no list to draw here,
/// and nothing is done.
bool give_the_roster_back(machine& box, seam_context& ctx, std::uint16_t ds) {
  cpu::processor& cpu = box.processor();
  if (!has_a_roster(cpu, ds) || !loaded(cpu, ctx, interpreter)) {
    return false;
  }
  const far_pointer member = pointer_at(cpu, ds, data_current_member);
  const std::array<std::uint16_t, 2> current{member.segment, member.offset};
  if (!clear_the_panel(ctx) ||
      !ctx.call_program(live(ctx, roster_paragraph), draw_roster, current)) {
    return false;
  }
  box.automap().note_panel_painted_over();
  return true;
}

enum class claimed : std::uint8_t { nothing, panel, roster_step };

/// Take the next key off the BIOS's ring if it is the panel's.
[[nodiscard]] claimed claim_key(cpu::processor& cpu, bool panel_up) {
  const std::uint16_t head =
      cpu.read_word(bda::segment, bda::keyboard_buffer_head);
  if (head == cpu.read_word(bda::segment, bda::keyboard_buffer_tail)) {
    return claimed::nothing;
  }
  const std::uint16_t key = cpu.read_word(bda::segment, head);
  const auto scan = static_cast<std::uint8_t>(key >> 8U);
  claimed which = claimed::nothing;
  if (key == key_tab) {
    which = claimed::panel;
  } else if (panel_up && (key & 0xFFU) == 0 &&
             (scan == scan_home || scan == scan_end || scan == scan_page_up ||
              scan == scan_page_down)) {
    which = claimed::roster_step;
  }
  if (which != claimed::nothing) {
    auto next = static_cast<std::uint16_t>(head + 2U);
    if (next >= bda::keyboard_buffer_end) {
      next = bda::keyboard_buffer;
    }
    cpu.write_word(bda::segment, bda::keyboard_buffer_head, next);
  }
  return which;
}

[[nodiscard]] std::uint32_t mix(std::uint32_t seed, std::uint32_t value) {
  std::uint32_t hash = seed ^ value;
  hash *= 16777619U;
  return hash ^ (hash >> 13U);
}

/// Where a window of `span` squares over a map of `size` begins, the party
/// at `party`: in the middle of the window where the map lets it be, and a map
/// smaller than the window in the middle of that.
[[nodiscard]] constexpr int window_start(int party, int size,
                                         int span) noexcept {
  if (size <= span) {
    return -((span - size) / 2);
  }
  return std::clamp(party - (span / 2), 0, size - span);
}

void draw_square(automap_draw::panel_pixels& panel, const map& on, unsigned x,
                 unsigned y, int x0, int y0, const automap_record& page) {
  const auto cell = static_cast<int>(automap_cell_pixels);
  for (int row = 0; row < cell; ++row) {
    for (int column = 0; column < cell; ++column) {
      automap_draw::put(panel, x0 + column, y0 + row, colour_floor);
    }
  }
  for (const unsigned lane : lanes) {
    const border edge = border_of(
        on, x, y, lane, automap_state::numbered_crossed(page, x, y, lane));
    if (edge.kind == border_kind::open) {
      continue;
    }
    const std::uint8_t wall = colour_of(on, edge.face);
    if (edge.kind == border_kind::passage) {
      automap_draw::stroke(panel, x0, y0, lane, 1, 0, cell - 2, wall);
      continue;
    }
    automap_draw::stroke(panel, x0, y0, lane, 1, 0, 0, wall);
    if (edge.kind == border_kind::door) {
      automap_draw::stroke(panel, x0, y0, lane, 2, 1, 0,
                           automap_draw::colour_door);
    }
  }
}

void render(automap_state& state, const map& on, const sample& now,
            const automap_draw::font_table& font) {
  automap_draw::panel_pixels& panel = state.pixels();
  panel.fill(automap_draw::colour_black);
  map_format::zone_fallback fallback{};
  automap_draw::draw_label(panel, name_of(now.number, fallback), font,
                           static_cast<int>(panel_place.height));

  const auto cell = static_cast<int>(automap_cell_pixels);
  const int left = window_start(now.x, on.width, window_columns);
  const int top = window_start(now.y, on.height, window_rows);
  for (int row = 0; std::cmp_less(row, window_rows); ++row) {
    for (int column = 0; std::cmp_less(column, window_columns); ++column) {
      const int mx = left + column;
      const int my = top + row;
      if (!on.has(mx, my)) {
        continue;
      }
      const auto x = static_cast<unsigned>(mx);
      const auto y = static_cast<unsigned>(my);
      const automap_record* page =
          state.find_paged(only_disk, any_area, now.number, x, y);
      const bool party = x == now.x && y == now.y;
      if (page == nullptr || (!party && !automap_state::seen(*page, x, y))) {
        continue;
      }
      const int x0 = column * cell;
      const int y0 = window_top + (row * cell);
      draw_square(panel, on, x, y, x0, y0, *page);
      const automap_marker marker = automap_state::marker_at(*page, x, y);
      if (party) {
        automap_draw::draw_mark(panel, x0, y0,
                                automap_draw::arrow_for(now.facing),
                                automap_draw::colour_white);
        for (const unsigned lane : lanes) {
          if (border_of(on, x, y, lane,
                        automap_state::numbered_crossed(*page, x, y, lane))
                  .kind == border_kind::door) {
            automap_draw::leaf_beside_mark(panel, x0, y0, lane);
          }
        }
      } else if (marker == automap_marker::entrance) {
        automap_draw::draw_mark(panel, x0, y0, automap_draw::mark_entrance,
                                automap_draw::colour_green);
      } else if (marker == automap_marker::exit) {
        automap_draw::draw_mark(panel, x0, y0, automap_draw::mark_exit,
                                automap_draw::colour_cyan);
      }
    }
  }
}

/// The party has come to `now` from square (`was_x`, `was_y`) of the same
/// map: the border it went through, if the two are beside each other.
void note_the_step(automap_state& state, const sample& now, std::uint8_t was_x,
                   std::uint8_t was_y) {
  for (const unsigned lane : lanes) {
    const map_format::step to = map_format::step_of(lane);
    if (int{was_x} + to.dx == int{now.x} && int{was_y} + to.dy == int{now.y}) {
      state.cross_numbered(
          state.record_for_paged(only_disk, any_area, now.number, was_x, was_y),
          was_x, was_y,
          state.record_for_paged(only_disk, any_area, now.number, now.x, now.y),
          lane);
    }
  }
}

void reveal(automap_state& state, const map& on, const sample& now) {
  std::array<map_format::sight_cell, map_format::sight_cells_max> cells{};
  const std::size_t count = sight_from(on, now.x, now.y, now.facing, cells);
  for (std::size_t i = 0; i < count; ++i) {
    state.reveal(state.record_for_paged(only_disk, any_area, now.number,
                                        cells[i].x, cells[i].y),
                 cells[i].x, cells[i].y);
  }
}

/// A turn of a bar's loop, before it looks for a key.
void at_bar(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  automap_state& state = box.automap();
  if (ctx.stopping() && put_the_pointer_back(ctx, pointer_is_off)) {
    return;
  }
  if (!at_the_partys_bar(cpu, ds) || ctx.stopping()) {
    if (state.panel_on_screen()) {
      static_cast<void>(give_the_roster_back(box, ctx, ds));
    }
    return;
  }

  if (!state.panel_open() && state.panel_on_screen()) {
    static_cast<void>(give_the_roster_back(box, ctx, ds));
    return;
  }

  const sample now{.number = state_byte(cpu, ds, state_map_number),
                   .x = cpu.read_byte(ds, data_party_x),
                   .y = cpu.read_byte(ds, data_party_y),
                   .facing = cpu.read_byte(ds, data_party_facing)};
  const bool was_settled = state.settled() &&
                           state.settled_kind() == automap_map_kind::paged &&
                           state.settled_geo() == now.number;
  const std::uint8_t was_x = state.settled_x();
  const std::uint8_t was_y = state.settled_y();
  if (!state.observe(automap_map_kind::paged, only_disk, any_area, now.number,
                     now.x, now.y)) {
    return;
  }

  std::uint32_t where = mix(2166136261U, now.number);
  where = mix(where, now.x);
  where = mix(where, now.y);
  where = mix(where, now.facing);
  const text_face::face face = text_face::drawing(box.seams());
  std::uint32_t drawn = mix(where, static_cast<std::uint32_t>(face));
  // Zero is "nothing has been drawn" (automap.h).
  drawn = drawn == 0 ? 1 : drawn;

  // The journal's reader is on the same cells, over the map.
  const bool shown = state.panel_open() && !box.journal().reader_open() &&
                     draws_in_mode_x(cpu, ds);
  const bool want_reveal = where != state.revealed_signature();
  const bool want_draw =
      shown && (drawn != state.drawn_signature() || !state.panel_on_screen());
  if (!want_reveal && !want_draw) {
    return;
  }

  map on;
  const far_pointer block = pointer_at(cpu, ds, data_map);
  if (!block.sound() ||
      !read_map(
          [&](std::uint16_t offset) {
            return cpu.read_byte(block.segment, block.plus(offset));
          },
          on) ||
      !on.has(now.x, now.y) || (now.facing & 1U) != 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  if (want_reveal) {
    const std::uint32_t was = state.serial();
    if (was_settled) {
      note_the_step(state, now, was_x, was_y);
    }
    reveal(state, on, now);
    state.set_revealed_signature(where);
    if (state.serial() != was) {
      static_cast<void>(
          ctx.call_host(seam_host_service::automap_update, state.serial()));
    }
  }
  if (!want_draw) {
    return;
  }
  without_the_pointer(ctx, pointer_is_off, [&] {
    automap_draw::font_table font = usual_font(
        [&](std::uint16_t offset) { return cpu.read_byte(ds, offset); });
    text_face::apply(face, font);
    render(state, on, now, font);
    put_pixels(box, ds, panel_place, [&state](unsigned x, unsigned y) {
      return state.pixels()[(std::size_t{y} * automap_panel_width) + x];
    });
    state.set_panel_on_screen(true);
    state.set_drawn_signature(drawn);
  });
}

/// The program is about to ask the BIOS whether a key is waiting. What a key
/// taken here does is done at the bar's next turn.
void at_key_poll(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  // The journal's reader takes the same keys while it is up.
  if (ctx.stopping() || !in_dgroup(cpu, ctx) ||
      !at_the_partys_bar(cpu, dgroup(ctx)) || box.journal().reader_open()) {
    return;
  }
  automap_state& state = box.automap();
  if (claim_key(cpu, state.panel_on_screen()) == claimed::panel) {
    state.set_panel_open(!state.panel_open());
  }
}

/// The program is about to clear a block of cells. One that covers the panel
/// takes it off the screen; one that meets it leaves it to be drawn again.
void at_clear(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  automap_state& state = box.automap();
  if (!in_dgroup(cpu, ctx) || !state.panel_on_screen()) {
    return;
  }
  const auto cell = [&cpu](unsigned argument) {
    return static_cast<std::uint8_t>(
        stacked(cpu, static_cast<std::uint16_t>(4U + (2U * argument))));
  };
  const std::uint8_t left = cell(0);
  const std::uint8_t top = cell(1);
  const std::uint8_t right = cell(2);
  const std::uint8_t bottom = cell(3);
  if (left <= first_column && top <= first_row && right >= last_column &&
      bottom >= last_row) {
    state.note_panel_painted_over();
  } else if (left <= last_column && top <= last_row && right >= first_column &&
             bottom >= first_row) {
    state.set_drawn_signature(0);
  }
}

/// The program is about to draw the party list where the panel is. It clears
/// the rows it writes on and no others, so the panel's are cleared for it.
void at_roster(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  automap_state& state = box.automap();
  state.set_drawn_signature(0);
  if (in_dgroup(cpu, ctx) && state.panel_on_screen() &&
      has_a_roster(cpu, dgroup(ctx)) && clear_the_panel(ctx)) {
    state.note_panel_painted_over();
  }
}

/// Or a row of it, which needs the others.
void at_roster_row(machine& box, seam_context& ctx) {
  automap_state& state = box.automap();
  state.set_drawn_signature(0);
  if (in_dgroup(box.processor(), ctx) && state.panel_on_screen()) {
    static_cast<void>(give_the_roster_back(box, ctx, dgroup(ctx)));
  }
}

/// What each point does, and what the seam then has on the screen: a
/// switch-off waits for the bar that gives the list back.
template <seam_handler H>
void and_say_what_it_holds(machine& box, seam_context& ctx) {
  H(box, ctx);
  ctx.hold_for_points(box.automap().panel_on_screen() ||
                      ctx.scratch(pointer_is_off) != 0);
}

}  // namespace

const std::array<seam_point, 5> automap_points{
    {{.module = resident_image,
      .offset = bar_loop,
      .run = &and_say_what_it_holds<&at_bar>},
     {.module = resident_image,
      .offset = key_poll,
      .run = &and_say_what_it_holds<&at_key_poll>},
     {.module = resident_image,
      .offset = at(text_paragraph, clear_cells),
      .run = &and_say_what_it_holds<&at_clear>},
     {.module = interpreter,
      .offset = at(interpreter, roster_paragraph, draw_roster),
      .run = &and_say_what_it_holds<&at_roster>},
     {.module = interpreter,
      .offset = at(interpreter, roster_paragraph, draw_roster_row),
      .run = &and_say_what_it_holds<&at_roster_row>}}};

}  // namespace amberfolio::machine::dark_queen
