// SPDX-License-Identifier: AGPL-3.0-only
//
// The automap panel (seam_automap.cpp) on The Candle Tithe: the same thing
// for a player, over a screen and a map of another kind.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **The roster** has all the cells of columns 11h to 26h and rows 1 to 0Eh,
// which are the panel's to the pixel, and one routine draws it. While the
// block says a panel is over them (`covered_roster`) the program writes on
// none of them as long as the party is exploring or meeting somebody. A
// picture of the whole screen goes over them first when one of those screens
// is put up, and the roster's routine is called after it.
//
// **The party's place** changes when a step is over, and its command line
// comes up after that and after whatever the step has set off. **While a
// step is taken the map is not to be read**: what the party goes through is
// an opening for as long as that lasts.
//
// **A map cannot be saved**: a game is played from the title to its end.
//
//
// What the seam does
// ------------------
//
// At the party's command line what the party sees is remembered, and with
// the panel open the map is drawn over the roster. It stays there under a
// step, a question and a meeting, and comes down for anything else.

#include <array>
#include <cstddef>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_face.h"
#include "automap_draw.h"
#include "automap_faces.h"
#include "seam_tithe.h"
#include "tithe.h"
#include "tithe_map.h"

namespace amberfolio::machine::tithe {
namespace {

using map_format::lanes;

constexpr rect panel_place{.x = automap_panel_x,
                           .y = automap_panel_y,
                           .width = automap_panel_width,
                           .height = automap_panel_height};
static_assert(map_side == automap_map_side);

/// The floor under a square the party has seen, and every wall there is: a
/// wall's picture is no matter, so that none can say what is behind it.
constexpr std::uint8_t colour_floor = 8;
constexpr std::uint8_t colour_wall = automap_draw::colour_grey;

constexpr std::uint16_t key_tab = 0x0F09;

/// Where the party is, and on which map.
struct sample {
  std::uint8_t number{};
  std::uint8_t x{};
  std::uint8_t y{};
  std::uint8_t facing{};
};

[[nodiscard]] std::uint32_t mix(std::uint32_t seed, std::uint32_t value) {
  std::uint32_t hash = seed ^ value;
  hash *= 16777619U;
  return hash ^ (hash >> 13U);
}

/// The screens the panel can be on.
[[nodiscard]] bool has_a_place_for_it(const block& fixed) {
  const std::uint8_t mode = fixed.byte(block_mode);
  return mode == mode_exploring || mode == mode_meeting;
}

void put_the_panel(cpu::processor& cpu, automap_state& state) {
  put_pixels(cpu, panel_place, [&state](unsigned x, unsigned y) {
    return state.pixels()[(std::size_t{y} * automap_panel_width) + x];
  });
  state.set_panel_on_screen(true);
}

/// Whether the panel's cells still have it on them.
[[nodiscard]] bool is_the_panel_there(cpu::processor& cpu,
                                      const automap_state& state) {
  for (unsigned y = 0; y < automap_panel_height; ++y) {
    for (unsigned x = 0; x < automap_panel_width; ++x) {
      if (cpu.read_byte(video_segment,
                        pixel_at(panel_place.x + x, panel_place.y + y)) !=
          state.pixels()[(std::size_t{y} * automap_panel_width) + x]) {
        return false;
      }
    }
  }
  return true;
}

/// The roster's cells given back to the program, and the roster drawn in
/// them if nothing else has been.
void take_the_panel_down(machine& box, seam_context& ctx, const block& fixed) {
  automap_state& state = box.automap();
  fixed.cover(covered_roster, false);
  if (is_the_panel_there(box.processor(), state)) {
    static_cast<void>(ctx.call_program(fixed.segment(), draw_roster, {}));
  }
  state.note_panel_painted_over();
}

[[nodiscard]] bool is_a_door(edge there) {
  return there == edge::door || there == edge::shut;
}

void draw_square(automap_draw::panel_pixels& panel, const map& on, unsigned x,
                 unsigned y, const automap_record& page) {
  const auto cell_size = static_cast<int>(automap_cell_pixels);
  const int x0 = static_cast<int>(x) * cell_size;
  const int y0 = static_cast<int>(y) * cell_size;
  for (int row = 0; row < cell_size; ++row) {
    for (int column = 0; column < cell_size; ++column) {
      automap_draw::put(panel, x0 + column, y0 + row, colour_floor);
    }
  }
  for (const unsigned lane : lanes) {
    const edge there = edge_of(
        on, x, y, lane, automap_state::numbered_crossed(page, x, y, lane));
    switch (there) {
      case edge::open:
        break;
      case edge::passage:
        automap_draw::stroke(panel, x0, y0, lane, 1, 0, cell_size - 2,
                             colour_wall);
        break;
      case edge::barrier:
        // Three posts of it, with daylight between them.
        automap_draw::stroke(panel, x0, y0, lane, 1, 0, cell_size - 2,
                             colour_wall);
        automap_draw::stroke(panel, x0, y0, lane, 1, cell_size / 2, 0,
                             colour_wall);
        break;
      case edge::wall:
      case edge::door:
      case edge::shut:
        automap_draw::stroke(panel, x0, y0, lane, 1, 0, 0, colour_wall);
        break;
    }
    if (is_a_door(there)) {
      automap_draw::stroke(panel, x0, y0, lane, 2, 1, 0,
                           automap_draw::colour_door);
    }
  }
}

/// The party on its square, over what `draw_square` drew there.
void draw_the_party(automap_draw::panel_pixels& panel, const map& on,
                    const sample& now, const automap_record& page) {
  const auto cell_size = static_cast<int>(automap_cell_pixels);
  const int x0 = int{now.x} * cell_size;
  const int y0 = int{now.y} * cell_size;
  automap_draw::draw_mark(panel, x0, y0, automap_draw::arrow_for(now.facing),
                          automap_draw::colour_white);
  for (const unsigned lane : lanes) {
    if (is_a_door(edge_of(
            on, now.x, now.y, lane,
            automap_state::numbered_crossed(page, now.x, now.y, lane)))) {
      automap_draw::leaf_beside_mark(panel, x0, y0, lane);
    }
  }
}

void render(automap_state& state, const map& on, const sample& now,
            const place_label& name, const automap_draw::font_table& font) {
  automap_draw::panel_pixels& panel = state.pixels();
  panel.fill(automap_draw::colour_black);
  automap_draw::draw_label(panel, name.view(), font);
  const automap_record* page =
      state.find_paged(only_disk, any_area, now.number, now.x, now.y);
  if (page == nullptr) {
    return;
  }
  for (unsigned y = 0; y < map_side; ++y) {
    for (unsigned x = 0; x < map_side; ++x) {
      if (automap_state::seen(*page, x, y)) {
        draw_square(panel, on, x, y, *page);
      }
    }
  }
  draw_the_party(panel, on, now, *page);
}

/// The party has come to `now` from square (`was_x`, `was_y`): the border it
/// went through, if the two are beside each other.
void note_the_step(automap_state& state, const sample& now, std::uint8_t was_x,
                   std::uint8_t was_y) {
  automap_record& page =
      state.record_for_paged(only_disk, any_area, now.number, now.x, now.y);
  for (const unsigned lane : lanes) {
    const map_format::step to = map_format::step_of(lane);
    if (int{was_x} + to.dx == int{now.x} && int{was_y} + to.dy == int{now.y}) {
      state.cross_numbered(page, was_x, was_y, page, lane);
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

/// What the party sees from where it stands, and the map drawn if it is to
/// be. At the party's command line, when the map can be read.
void look_around(machine& box, seam_context& ctx, const block& fixed) {
  cpu::processor& cpu = box.processor();
  automap_state& state = box.automap();
  const sample now{.number = fixed.byte(block_map_number),
                   .x = fixed.byte(block_column),
                   .y = fixed.byte(block_row),
                   .facing = fixed.byte(block_facing)};
  const bool was_settled = state.settled() &&
                           state.settled_kind() == automap_map_kind::paged &&
                           state.settled_geo() == now.number;
  const std::uint8_t was_x = state.settled_x();
  const std::uint8_t was_y = state.settled_y();
  // The party is where the block says as soon as its command line is up, and
  // a key that is waiting already ends that at its first turn: every look
  // that settles it is taken at once.
  for (unsigned look = 0; look < automap_state::settle_looks; ++look) {
    static_cast<void>(state.observe(automap_map_kind::paged, only_disk,
                                    any_area, now.number, now.x, now.y));
  }

  std::uint32_t where = mix(2166136261U, now.number);
  where = mix(where, now.x);
  where = mix(where, now.y);
  where = mix(where, now.facing);
  const text_face::face face = text_face::drawing(box.seams());
  std::uint32_t drawn = mix(where, static_cast<std::uint32_t>(face));
  // Zero is "nothing has been drawn" (automap.h).
  drawn = drawn == 0 ? 1 : drawn;

  const bool want_reveal = where != state.revealed_signature();
  const bool want_draw =
      state.panel_open() && draws_a_byte_a_pixel(cpu) &&
      (drawn != state.drawn_signature() || !state.panel_on_screen());
  if (!want_reveal && !want_draw) {
    return;
  }

  map on;
  const far_pointer at = fixed.pointer(block_map);
  if (!at.sound(map_bytes) ||
      !read_map(
          [&](std::uint16_t offset) {
            return cpu.read_byte(at.segment, at.plus(offset));
          },
          on) ||
      !map::has(now.x, now.y) || (now.facing & 1U) != 0 ||
      now.facing > map_format::lane_west) {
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
  automap_draw::font_table font{};
  if (!want_draw || !read_font(cpu, fixed, font)) {
    return;
  }
  text_face::apply(face, font);
  const far_pointer name = fixed.pointer(block_place);
  render(state, on, now,
         name.sound(longest_name) ? read_label([&](unsigned i) {
           return cpu.read_byte(name.segment, name.plus(i));
         })
                                  : place_label({}),
         font);
  fixed.cover(covered_roster, true);
  put_the_panel(cpu, state);
  state.set_drawn_signature(drawn);
}

/// A turn of a wait.
void at_wait(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  if (!fixed.is_known()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  automap_state& state = box.automap();
  if (fixed.covers(covered_screen)) {
    return;
  }
  if (fixed.byte(block_mode) == mode_title && state.records_used() != 0) {
    // Another game begins here, and what the last one saw went with it.
    state.forget_records();
    state.unsettle();
    state.set_revealed_signature(0);
  }
  if (fixed.covers(covered_roster) &&
      (ctx.stopping() || !state.panel_open() || !has_a_place_for_it(fixed))) {
    take_the_panel_down(box, ctx, fixed);
    return;
  }
  if (ctx.stopping()) {
    return;
  }
  if (fixed.at_the_partys_bar()) {
    look_around(box, ctx, fixed);
  } else if (fixed.covers(covered_roster) && !state.panel_on_screen()) {
    put_the_panel(box.processor(), state);
  }
}

/// The program is about to ask the BIOS whether a key is waiting. What a key
/// taken here does is done at the wait's next turn.
void at_key_waiting(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  cpu::processor& cpu = box.processor();
  if (!ctx.stopping() && fixed.is_known() && fixed.at_the_partys_bar() &&
      !fixed.covers(covered_screen) && key_at_hand(cpu) == key_tab) {
    drop_the_key(cpu);
    box.automap().set_panel_open(!box.automap().panel_open());
  }
}

/// The program is about to draw the roster, or to leave it at the block's
/// word. A picture of the whole screen may have gone over the panel first.
void at_roster(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  if (!fixed.is_known() || !fixed.covers(covered_roster)) {
    return;
  }
  if (has_a_place_for_it(fixed)) {
    put_the_panel(box.processor(), box.automap());
    return;
  }
  fixed.cover(covered_roster, false);
  box.automap().note_panel_painted_over();
}

/// The program is about to draw its whole screen again.
void at_redraw(machine& box, seam_context& /*ctx*/) {
  box.automap().note_panel_painted_over();
}

/// What each point does, and what the seam then has of the program's: a
/// switch-off waits for the turn that gives the roster back.
template <seam_handler H>
void and_say_what_it_holds(machine& box, seam_context& ctx) {
  H(box, ctx);
  const block fixed(box, ctx);
  ctx.hold_for_points(fixed.is_known() && fixed.covers(covered_roster));
}

}  // namespace

const std::array<seam_point, 4> automap_points{
    {{.module = resident_image,
      .offset = waiting,
      .run = &and_say_what_it_holds<&at_wait>},
     {.module = resident_image,
      .offset = key_waiting,
      .run = &and_say_what_it_holds<&at_key_waiting>},
     {.module = resident_image,
      .offset = draw_roster,
      .run = &and_say_what_it_holds<&at_roster>},
     {.module = resident_image,
      .offset = redraw_screen,
      .run = &and_say_what_it_holds<&at_redraw>}}};

}  // namespace amberfolio::machine::tithe
