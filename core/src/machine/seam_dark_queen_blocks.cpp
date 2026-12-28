// SPDX-License-Identifier: AGPL-3.0-only
//
// A selection as a block, on The Dark Queen of Krynn: the half of its modern
// controls that draws (seam_dark_queen_controls.cpp has the keys, and the
// facts about the program's menus).
//
// What the program marks a selection with is a colour: a list's row and the
// selected member are set in ink 0Bh among rows of 7. Here it is black on
// white, with a margin of one pixel over the letters and one after them; the
// font leaves one before them and one under them of its own.
//
// **A button is drawn whole each time**, its face and then its text, so a
// block's margin on one goes with the block. **A row is not**: a list draws
// the row it leaves again in the plain ink and nothing around it, and the
// line over a row's letters is the last of the row above. So what a margin
// covered is put back here, from the two words that say where it is: when
// the row is drawn plain, when another is drawn selected, when the cells of
// a list that is over are cleared, which leaves the line over them, and when
// the party list is drawn from its top. A list that is drawn whole for the first time
// begins on a screen of its own, and forgets.
//
// **A list scrolls by moving its pixels**, and a margin would move with
// them, but for the line over the first row. So it is put back before that,
// and drawn after it where the row has gone, if the row is still selected
// and in the list.

#include <algorithm>
#include <array>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "dark_queen_controls.h"
#include "dark_queen_screen.h"

namespace amberfolio::machine::dark_queen {
namespace {

constexpr std::uint8_t selected_ink = 0x0B;
constexpr std::uint8_t list_paper = 0x08;
constexpr std::uint8_t roster_paper = 0x00;

constexpr std::uint8_t block_ink = 0x00;
constexpr std::uint8_t block_paper = 0x0F;
constexpr std::uint16_t block_colours = (block_paper << 4U) | block_ink;

constexpr unsigned cell = 8;
constexpr unsigned columns_on_screen = 40;

/// How long a string is, as far as a row of the screen goes.
[[nodiscard]] unsigned length_of(cpu::processor& cpu, far_pointer string) {
  unsigned length = 0;
  while (string.sound() && length < columns_on_screen &&
         cpu.read_byte(string.segment,
                       string.plus(static_cast<std::uint16_t>(length))) != 0) {
    ++length;
  }
  return length;
}

/// The margin of the text at a cell: the line over it, and the column after
/// it down to its last line.
void paint_margin(machine& box, std::uint16_t ds, std::uint16_t at,
                  unsigned length, std::uint8_t over, std::uint8_t after) {
  const unsigned x = (at >> 8U) * cell;
  const unsigned y = (at & 0xFFU) * cell;
  const unsigned width = length * cell;
  constexpr unsigned screen_width = columns_on_screen * cell;
  if (length == 0 || y == 0 || x + width >= screen_width ||
      !draws_in_mode_x(box.processor(), ds)) {
    return;
  }
  const auto all = [](std::uint8_t colour) {
    return [colour](unsigned /*x*/, unsigned /*y*/) { return colour; };
  };
  put_pixels(box, ds, {.x = x, .y = y - 1U, .width = width + 1U, .height = 1},
             all(over));
  put_pixels(box, ds, {.x = x + width, .y = y, .width = 1, .height = cell},
             all(after));
}

struct margin_words {
  unsigned where;
  unsigned length;
};
constexpr margin_words list_margin{.where = list_margin_cell,
                                   .length = list_margin_length};
constexpr margin_words roster_margin{.where = roster_margin_cell,
                                     .length = roster_margin_length};

void forget(seam_context& ctx, const margin_words& words) {
  ctx.set_scratch(words.length, 0);
}
void take_back(machine& box, seam_context& ctx, const margin_words& words) {
  // Over the first row of the screen's own window is its frame.
  constexpr unsigned first_row = 1;
  const std::uint16_t where = ctx.scratch(words.where);
  paint_margin(box, dgroup(ctx), where, ctx.scratch(words.length),
               (where & 0xFFU) == first_row ? frame_colour : panel_colour,
               panel_colour);
  forget(ctx, words);
}

/// Whether the party list the margin is on is the one this screen has.
[[nodiscard]] bool on_this_roster(cpu::processor& cpu,
                                  const seam_context& ctx) {
  const std::uint16_t ds = dgroup(ctx);
  const bool on_the_menus =
      (ctx.scratch(roster_margin_cell) >> 8U) < panel_name_column;
  return ctx.scratch(roster_margin_length) != 0 && draws_the_party(cpu, ds) &&
         on_the_menus == (cpu.read_word(ds, data_mode) == mode_party_menu);
}

}  // namespace

/// A button is about to set its text, the colours in DI and the place of it
/// in two locals, in pixels.
void at_button_text(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  if (ctx.stopping() || !in_dgroup(cpu, ctx)) {
    return;
  }
  constexpr std::uint16_t argument_item = 6;
  constexpr std::uint16_t local_y = 8;
  constexpr std::uint16_t local_x = 6;
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const far_pointer item =
      pointer_at(cpu, ds, static_cast<std::uint16_t>(bp + argument_item));
  if (!item.sound() ||
      !is_a_words_letter(cpu.read_byte(item.segment, item.plus(item_key))) ||
      (cpu.read_byte(item.segment, item.plus(item_flags)) &
       (item_whole | item_unlit)) != item_whole) {
    return;
  }
  regs[cpu::reg16::di] = block_colours;

  // The text goes one line below the place, and the button has a line over
  // that and a column before it to spare.
  const unsigned x =
      cpu.read_word(ds, static_cast<std::uint16_t>(bp - local_x));
  const unsigned y =
      cpu.read_word(ds, static_cast<std::uint16_t>(bp - local_y));
  const unsigned width =
      length_of(cpu, pointer_at(cpu, item.segment, item.plus(item_text))) *
      cell;
  constexpr unsigned screen_width = 320;
  constexpr unsigned screen_height = 200;
  if (x == 0 || x + width > screen_width || y + 1U + cell > screen_height ||
      !draws_in_mode_x(cpu, ds)) {
    return;
  }
  put_pixels(box, ds,
             {.x = x - 1U,
              .y = y,
              .width = std::min(width + 2U, screen_width + 1U - x),
              .height = cell + 1U},
             [](unsigned /*x*/, unsigned /*y*/) { return block_paper; });
}

/// A line of text is about to be set, its arguments at the top of the stack:
/// a column, a row, an ink, a paper, a format, and for a row of a list or a
/// member's name the string the format is all of.
void at_text(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (ctx.stopping() || !in_dgroup(cpu, ctx)) {
    return;
  }
  constexpr std::uint16_t argument_column = 4;
  constexpr std::uint16_t argument_row = 6;
  constexpr std::uint16_t argument_ink = 8;
  constexpr std::uint16_t argument_paper = 10;
  constexpr std::uint16_t argument_string = 16;
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t caller = stacked(cpu, 2);
  const auto ink = static_cast<std::uint8_t>(stacked(cpu, argument_ink));
  const auto paper = static_cast<std::uint8_t>(stacked(cpu, argument_paper));
  // A fight's section is linked at the party list's own paragraph.
  const bool a_list = caller == live(ctx, lists_paragraph);
  const bool a_member = caller == live(ctx, roster_paragraph) &&
                        cpu.read_word(ds, data_mode) != mode_combat;
  if (!a_list && !a_member) {
    return;
  }
  const margin_words& words = a_list ? list_margin : roster_margin;
  const auto where = static_cast<std::uint16_t>(
      ((stacked(cpu, argument_column) & 0xFFU) << 8U) |
      (stacked(cpu, argument_row) & 0xFFU));
  if (ink != selected_ink || paper != (a_list ? list_paper : roster_paper)) {
    if (a_list && ctx.scratch(words.length) != 0 &&
        ctx.scratch(words.where) == where) {
      take_back(box, ctx, words);
    }
    return;
  }

  if (ctx.scratch(words.length) != 0 && ctx.scratch(words.where) != where) {
    take_back(box, ctx, words);
  }
  const std::uint16_t sp = cpu.regs()[cpu::reg16::sp];
  cpu.write_word(ds, static_cast<std::uint16_t>(sp + argument_ink), block_ink);
  cpu.write_word(ds, static_cast<std::uint16_t>(sp + argument_paper),
                 block_paper);
  const unsigned length = length_of(
      cpu,
      pointer_at(cpu, ds, static_cast<std::uint16_t>(sp + argument_string)));
  paint_margin(box, ds, where, length, block_paper, block_paper);
  ctx.set_scratch(words.where, where);
  ctx.set_scratch(words.length, static_cast<std::uint16_t>(length));
}

/// A list is about to be shown: a far pointer to it, and whether it is to be
/// drawn whole.
void at_list(machine& box, seam_context& ctx) {
  constexpr std::uint16_t argument_whole = 8;
  if (in_dgroup(box.processor(), ctx) &&
      (stacked(box.processor(), argument_whole) & 0xFFU) != 0) {
    forget(ctx, list_margin);
  }
}

/// Cells are about to be cleared: the first column and row and the last ones
/// are arguments. A list clears its own only to draw them.
void at_clear(machine& box, seam_context& ctx) {
  constexpr std::uint16_t argument_left = 4;
  constexpr std::uint16_t argument_top = 6;
  constexpr std::uint16_t argument_right = 8;
  constexpr std::uint16_t argument_bottom = 10;
  cpu::processor& cpu = box.processor();
  if (ctx.stopping() || !in_dgroup(cpu, ctx) ||
      ctx.scratch(list_margin.length) == 0 ||
      stacked(cpu, 2) == live(ctx, lists_paragraph)) {
    return;
  }
  const auto side = [&cpu](std::uint16_t argument) {
    return stacked(cpu, argument) & 0xFFU;
  };
  const std::uint16_t where = ctx.scratch(list_margin.where);
  const unsigned column = where >> 8U;
  const unsigned row = where & 0xFFU;
  if (column >= side(argument_left) && column <= side(argument_right) &&
      row >= side(argument_top) && row <= side(argument_bottom)) {
    take_back(box, ctx, list_margin);
  }
}

/// Part of the screen is about to be moved up or down: its top, its left,
/// its bottom, its right and the distance are arguments, four to a cell from
/// a zero of `scroll_zero`.
void at_scroll(machine& box, seam_context& ctx) {
  constexpr std::uint16_t argument_top = 4;
  constexpr std::uint16_t argument_bottom = 8;
  constexpr std::uint16_t argument_up = 12;
  constexpr int scroll_zero = 0x1F40;
  cpu::processor& cpu = box.processor();
  const std::uint16_t length = ctx.scratch(list_margin.length);
  if (ctx.stopping() || !in_dgroup(cpu, ctx) || length == 0 ||
      stacked(cpu, 2) != live(ctx, lists_paragraph)) {
    return;
  }
  const auto rows = [&cpu](std::uint16_t argument) {
    return (int{stacked(cpu, argument)} - scroll_zero) / 4;
  };
  const std::uint16_t where = ctx.scratch(list_margin.where);
  const int row = (where & 0xFF) - rows(argument_up);
  take_back(box, ctx, list_margin);
  if (row >= rows(argument_top) && row < rows(argument_bottom)) {
    ctx.set_scratch(list_margin.where,
                    static_cast<std::uint16_t>((where & 0xFF00U) |
                                               static_cast<unsigned>(row)));
    ctx.set_scratch(list_margin_owed, length);
  }
}

/// A list is about to draw rows of it, after a scroll or without one.
void at_scrolled(machine& box, seam_context& ctx) {
  const std::uint16_t length = ctx.scratch(list_margin_owed);
  if (length == 0) {
    return;
  }
  ctx.set_scratch(list_margin_owed, 0);
  if (ctx.stopping() || !in_dgroup(box.processor(), ctx)) {
    return;
  }
  paint_margin(box, dgroup(ctx), ctx.scratch(list_margin.where), length,
               block_paper, block_paper);
  ctx.set_scratch(list_margin.length, length);
}

/// The party list is about to be drawn from its top.
void at_roster_drawn(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    return;
  }
  if (on_this_roster(cpu, ctx)) {
    take_back(box, ctx, roster_margin);
  } else {
    forget(ctx, roster_margin);
  }
}

void draw_the_party_again(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = dgroup(ctx);
  const far_pointer member = pointer_at(cpu, ds, data_current_member);
  if (!member.sound() || cpu.read_byte(ds, data_no_roster) != 0 ||
      box.automap().panel_on_screen()) {
    return;
  }
  const std::array<std::uint16_t, 2> current{member.segment, member.offset};
  static_cast<void>(
      ctx.call_program(live(ctx, roster_paragraph), draw_roster, current));
}

void take_the_blocks_back(machine& box, seam_context& ctx, bool list) {
  if (list) {
    take_back(box, ctx, list_margin);
  }
  // The point this is done at is offered again after the call, and finds no
  // margin then.
  if (on_this_roster(box.processor(), ctx)) {
    take_back(box, ctx, roster_margin);
    draw_the_party_again(box, ctx);
  }
}

}  // namespace amberfolio::machine::dark_queen
