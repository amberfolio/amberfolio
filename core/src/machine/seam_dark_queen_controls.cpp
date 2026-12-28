// SPDX-License-Identifier: AGPL-3.0-only
//
// The modern controls (seam_modern_controls.cpp) on The Dark Queen of
// Krynn: the same keys for a player, over menus of another kind.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **Everything a player can choose is an item in one table**, thirty-two
// bytes each: a far pointer to the table at `data_items`, how many at
// `data_item_count`. An item begins with its handler, and keeps where it is,
// its text, a byte of flags and up to two keys. A word of a bar and a row of
// the party menu are buttons, whose handler is `0BDB:008E`; the first item
// of a bar is a catcher, which takes the keys no word has.
//
// **Two loops wait for a choice**, and both do it by calling `1AA6:15E3`,
// which draws every item whose `item_drawn` flag is clear, looks at the
// mouse, asks for a key and offers it to the items in turn: `0BDB:1008`
// waits at a bar, `1AA6:1586` at a page of buttons, the party menu's among
// them. A word at `data_bar_kind` says what kind of bar it is.
//
// A key is a character, or 100h and a direction, clockwise from 1: 108h is
// Up.
//
// **What the keys do.** A letter takes the button that begins with it. At a
// bar no button is lit and Return takes none, but for a list's first word;
// Up and Down step a list, or the party's selection; in a fight the arrows
// are a move. At the party's own bar they walk and Home and End step the
// party. The bar's first command, `Move`, is there and never shown, and
// answering with it does nothing. The party menu's keys are letters, and Up
// and Down step the party.
//
// **A button has a look for a lit word**, flag `item_whole`: all of it in
// the first letter's colour. Only the button at a wait for Return has it.
//
// **Text is set by one routine**, `0A62:0046`, whose arguments are a column,
// a row, an ink, a paper and a format. A list's selected row and the
// selected member's name are ink 0Bh and nothing else.
//
//
// What the seam does
// ------------------
//
//   * Lights one word of every bar, and one button of the party menu, with
//     the program's own flag, drawn as a block. Left and Right step it, and
//     so do the comma and the full stop; Return takes it, by the letter.
//     Where the arrows are a move of the program's they stay that: in a
//     fight, at an aim, at the four fields of Modify.
//   * At the party menu the arrows go about its two columns, and the number
//     row picks a member, whose number stands before the name.
//   * Makes walking a mode (`docs/modern-controls.md`, "The move mode"):
//     the party's bar has `Move` in `Area`'s place, and Up and Down step the
//     party; `Move` leaves a bar of `Exit` alone, and the arrows walk. The
//     overhead view, if it was on, goes.
//   * Draws a list's row and the selected member as a block.
//   * Notes when the program is reading a line of text.
//
// What it asks of the program is in the program's own tables, which it
// fills again for every bar, so switched off the next bar is its own. What
// is on the screen then goes at the loop's next turn (`stopping()`).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_face.h"
#include "dark_queen.h"
#include "dark_queen_controls.h"
#include "dark_queen_screen.h"
#include "journal_reader.h"
#include "seam_builtin.h"
#include "seam_dark_queen.h"

namespace amberfolio::machine::dark_queen {
namespace {

// ---- Where it is done -----------------------------------------------------

constexpr std::uint16_t line_editor = 0x255D;

/// What the poll returns to, in the loop that waits at a page of buttons.
constexpr std::uint16_t back_in_page_loop = 0x15C3;
/// What the bar's loop returns to, where the caller was given the words.
constexpr std::uint16_t back_in_bar_input = 0x1214;
constexpr std::uint16_t back_in_list = 0x20E8;

/// A button's handler, and the instruction in it before the text is set,
/// the colours in DI.
constexpr std::uint16_t button_handler = 0x008E;
constexpr std::uint16_t button_text = 0x01A5;

constexpr std::uint16_t partys_bar_returns = 0x1BEA;

constexpr std::uint16_t set_text = 0x0046;
constexpr std::uint16_t show_list = 0x08B3;

/// The party list's routine, in the loop over the party: before a name, and
/// after it, the column at BP-4 and the row at BP-3 both times.
constexpr std::uint16_t before_a_name = 0x02E5;
constexpr std::uint16_t after_a_name = 0x0332;
/// The routine that steps the party's selection, about to store the member
/// it came to, a far pointer at BP-4.
constexpr std::uint16_t member_stepped_to = 0x0755;

constexpr std::uint16_t line_begins = 0x0001;
constexpr std::uint16_t line_ends = 0x03B1;

/// The reader of a number, which a sheet, a vault and a shop's pool ask how
/// much with: its first instruction and its one return.
constexpr std::uint16_t number_reader = 0x2B3A;
constexpr std::uint16_t number_begins = 0x2586;
constexpr std::uint16_t number_ends = 0x2768;

// ---- What it is done with -------------------------------------------------

/// The party's words, by number.
constexpr std::uint8_t word_move = 0;
constexpr std::uint8_t word_area = 1;
/// A list of one word, `Exit`, which nothing in the program asks for. Its
/// number is `Move`'s, and an answer that does nothing.
constexpr std::uint16_t data_just_exit = 0x3EE6;
constexpr std::uint8_t word_exit = 0;
/// Not zero while the map is where the view should be.
constexpr std::uint16_t data_overhead_view = 0xCA07;

/// The party menu: its buttons, which are the table's first items.
constexpr unsigned party_menu_buttons = 12;

constexpr std::uint8_t first_member_row = 4;
constexpr std::uint8_t plain_ink = 7;
constexpr unsigned most_members = 8;

// ---- The items ------------------------------------------------------------

struct item_table {
  far_pointer base;
  unsigned count{};

  [[nodiscard]] std::uint16_t field(unsigned item,
                                    std::uint16_t at) const noexcept {
    return base.plus(static_cast<std::uint16_t>((item * item_bytes) + at));
  }
};

class choices {
 public:
  choices(cpu::processor& cpu, const seam_context& ctx)
      : cpu_(cpu),
        button_{.segment = live(ctx, bars_paragraph),
                .offset = button_handler} {
    const std::uint16_t ds = dgroup(ctx);
    table_ = {.base = pointer_at(cpu, ds, data_items),
              .count = cpu.read_word(ds, data_item_count)};
    if (!table_.base.sound() || table_.count > most_items) {
      table_.count = 0;
    }
  }

  [[nodiscard]] unsigned count() const noexcept { return table_.count; }

  [[nodiscard]] bool is_button(unsigned item) {
    const far_pointer handler =
        pointer_at(cpu_, table_.base.segment, table_.field(item, 0));
    return handler.segment == button_.segment &&
           handler.offset == button_.offset;
  }
  [[nodiscard]] std::uint8_t letter(unsigned item) {
    return byte(item, item_key);
  }
  /// A button with a letter, shown and not greyed: one a player may take.
  [[nodiscard]] bool can_take(unsigned item) {
    return has_a_word(item) &&
           (byte(item, item_flags) & (item_unlit | item_hidden)) == 0;
  }
  [[nodiscard]] bool has_a_word(unsigned item) {
    return is_button(item) && is_a_words_letter(letter(item));
  }
  [[nodiscard]] unsigned how_many() {
    unsigned found = 0;
    for (unsigned item = 0; item < count(); ++item) {
      found += can_take(item) ? 1U : 0U;
    }
    return found;
  }

  [[nodiscard]] std::optional<unsigned> lit() {
    for (unsigned item = 0; item < count(); ++item) {
      if (can_take(item) && (byte(item, item_flags) & item_whole) != 0) {
        return item;
      }
    }
    return std::nullopt;
  }
  void light(unsigned item) {
    put_out();
    write_flags(item,
                static_cast<std::uint8_t>(byte(item, item_flags) | item_whole));
  }
  void put_out() {
    for (unsigned item = 0; item < count(); ++item) {
      if (has_a_word(item) && (byte(item, item_flags) & item_whole) != 0) {
        write_flags(item, static_cast<std::uint8_t>(byte(item, item_flags) &
                                                    ~item_whole));
      }
    }
  }

  [[nodiscard]] std::optional<unsigned> with_letter(std::uint8_t wanted) {
    for (unsigned item = 0; item < count(); ++item) {
      if (can_take(item) && letter(item) == wanted) {
        return item;
      }
    }
    return std::nullopt;
  }
  [[nodiscard]] std::optional<unsigned> first() {
    for (unsigned item = 0; item < count(); ++item) {
      if (can_take(item)) {
        return item;
      }
    }
    return std::nullopt;
  }
  /// The next one after `from`, or before it, around the end.
  [[nodiscard]] unsigned beside(unsigned from, bool after) {
    for (unsigned step = 1; step < count(); ++step) {
      const unsigned item = (from + (after ? step : count() - step)) % count();
      if (can_take(item)) {
        return item;
      }
    }
    return from;
  }
  /// The one above or below `from` in its column, around the end.
  [[nodiscard]] unsigned in_column(unsigned from, bool down) {
    const std::uint16_t column = word(from, item_column);
    const std::uint16_t row = word(from, item_row);
    std::optional<unsigned> next;
    std::optional<unsigned> far_end;
    // `ahead` is how far on an item is, the way the key goes.
    const auto ahead = [&](unsigned item, std::uint16_t of) {
      const int by = int{word(item, item_row)} - int{of};
      return down ? by : -by;
    };
    for (unsigned item = 0; item < count(); ++item) {
      if (!can_take(item) || word(item, item_column) != column) {
        continue;
      }
      if (ahead(item, row) > 0 &&
          (!next || ahead(item, word(*next, item_row)) < 0)) {
        next = item;
      }
      if (!far_end || ahead(item, word(*far_end, item_row)) < 0) {
        far_end = item;
      }
    }
    return next.value_or(far_end.value_or(from));
  }
  /// The one nearest `from` in another column.
  [[nodiscard]] unsigned across(unsigned from) {
    const std::uint16_t column = word(from, item_column);
    const int row = word(from, item_row);
    const auto off = [&](unsigned item) {
      const int by = int{word(item, item_row)} - row;
      return by < 0 ? -by : by;
    };
    std::optional<unsigned> nearest;
    for (unsigned item = 0; item < count(); ++item) {
      if (can_take(item) && word(item, item_column) != column &&
          (!nearest || off(item) < off(*nearest))) {
        nearest = item;
      }
    }
    return nearest.value_or(from);
  }

 private:
  [[nodiscard]] std::uint8_t byte(unsigned item, std::uint16_t at) {
    return cpu_.read_byte(table_.base.segment, table_.field(item, at));
  }
  [[nodiscard]] std::uint16_t word(unsigned item, std::uint16_t at) {
    return cpu_.read_word(table_.base.segment, table_.field(item, at));
  }
  /// `flags`, and drawn again at the poll's next look.
  void write_flags(unsigned item, std::uint8_t flags) {
    cpu_.write_byte(table_.base.segment, table_.field(item, item_flags),
                    static_cast<std::uint8_t>(flags & ~item_drawn));
  }

  cpu::processor& cpu_;
  far_pointer button_;
  item_table table_;
};

// ---- What is being waited at ----------------------------------------------

enum class waiting_at : std::uint8_t {
  nothing,       // a page of buttons with keys of its own, or no words
  bar,           // Left and Right step it
  bar_of_moves,  // the arrows are the program's: a fight, an aim, Modify
  party_choosing,
  party_walking,
  buttons,  // a page of nothing but buttons, in a row
  party_menu,
};

/// `returns_to` is what the poll returns to and `frame` its caller's BP.
[[nodiscard]] waiting_at where(cpu::processor& cpu, const seam_context& ctx,
                               choices& of, far_pointer returns_to,
                               std::uint16_t frame) {
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t kind = cpu.read_word(ds, data_bar_kind);
  if (of.count() == 0) {
    return waiting_at::nothing;
  }
  if (returns_to.segment == live(ctx, items_paragraph) &&
      returns_to.offset == back_in_page_loop) {
    unsigned buttons = 0;
    while (buttons < of.count() && of.is_button(buttons)) {
      ++buttons;
    }
    if (buttons == of.count()) {
      return waiting_at::buttons;
    }
    return kind == kind_party_menu && buttons == party_menu_buttons &&
                   cpu.read_word(ds, data_mode) == mode_party_menu
               ? waiting_at::party_menu
               : waiting_at::nothing;
  }
  if (returns_to.segment != live(ctx, bars_paragraph) ||
      returns_to.offset != back_in_bar_loop) {
    return waiting_at::nothing;
  }
  switch (kind) {
    case kind_party:
      return ctx.scratch(walking) != 0 ? waiting_at::party_walking
                                       : waiting_at::party_choosing;
    case kind_directions:
    case kind_manual_aim:
    case kind_modify:
    case kind_fight_move:
      return waiting_at::bar_of_moves;
    default:
      break;
  }
  // The aim's is a bar like any other but for its words, which are an
  // argument of the routine two calls up.
  if (cpu.read_word(ds, data_mode) == mode_combat &&
      cpu.read_word(ds, static_cast<std::uint16_t>(frame + 2U)) ==
          back_in_bar_input) {
    constexpr std::uint16_t frame_words = 0x0A;
    const std::uint16_t input = cpu.read_word(ds, frame);
    const std::uint16_t bar = cpu.read_word(ds, input);
    const far_pointer words =
        pointer_at(cpu, ds, static_cast<std::uint16_t>(bar + frame_words));
    const far_pointer aim = pointer_at(cpu, ds, data_aim_words);
    if (words.segment == aim.segment && words.offset == aim.offset) {
      return waiting_at::bar_of_moves;
    }
  }
  return waiting_at::bar;
}

/// The word lit when a bar comes up: its first, which is what Return takes
/// at the program's own lists and questions; at an aim the blow, `Target`,
/// and at a move `Done`, not `Undo`. At the party menu, which the program
/// makes again after every choice, the one the cursor was on, `last`, or
/// what comes next: playing on, or a saved game.
[[nodiscard]] std::optional<unsigned> first_lit(choices& of, waiting_at at,
                                                std::uint8_t last) {
  const std::optional<unsigned> first = of.first();
  std::optional<unsigned> better;
  if (at == waiting_at::party_menu) {
    better = of.with_letter(last);
    if (!better) {
      better = of.with_letter('B');
    }
    if (!better) {
      better = of.with_letter('L');
    }
  } else if (at == waiting_at::bar_of_moves && first) {
    const std::uint8_t letter = of.letter(*first);
    if (letter == 'N') {
      better = of.with_letter('T');
    } else if (letter == 'U') {
      better = of.with_letter('D');
    }
  }
  return better ? better : first;
}

/// The journal's reader is on the party's bar, with words and a highlight of
/// its own (journal_reader.h): the word it says is lit, or none.
void light_the_readers(choices& of, const journal_state& reader) {
  std::optional<unsigned> wanted;
  if (journal_reader::bar_is_taken_up(reader)) {
    const journal_reader::bar_word_set words =
        journal_reader::bar_words_now(reader);
    const std::string_view word =
        words.word[journal_reader::lit_word(words, reader.bar_word())];
    wanted = of.with_letter(static_cast<std::uint8_t>(word.front()));
  }
  if (of.lit() == wanted) {
    return;
  }
  if (wanted) {
    of.light(*wanted);
  } else {
    of.put_out();
  }
}

// ---- The points -----------------------------------------------------------

/// The poll begins: nothing of this turn is drawn yet.
void at_poll(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  choices of(cpu, ctx);
  const waiting_at at = where(
      cpu, ctx, of, {.segment = stacked(cpu, 2), .offset = stacked(cpu, 0)},
      cpu.regs()[cpu::reg16::bp]);
  if (ctx.stopping()) {
    of.put_out();
    ctx.set_scratch(numbered, 0);
    const std::uint16_t loop_returns_to = cpu.read_word(
        dgroup(ctx),
        static_cast<std::uint16_t>(cpu.regs()[cpu::reg16::bp] + 2U));
    take_the_blocks_back(
        box, ctx, at == waiting_at::bar && loop_returns_to == back_in_list);
    ctx.hold_for_points(false);
    return;
  }

  if (box.journal().reader_open()) {
    light_the_readers(of, box.journal());
    ctx.hold_for_points(true);
    return;
  }

  // Any other choice ends a walk; one command alone is no choice.
  if (at != waiting_at::party_walking && at != waiting_at::party_choosing &&
      of.how_many() > 1) {
    ctx.set_scratch(walking, 0);
  }
  if (at == waiting_at::nothing) {
    return;
  }
  if (!of.lit()) {
    const auto last = static_cast<std::uint8_t>(ctx.scratch(menu_letter));
    if (const std::optional<unsigned> word = first_lit(of, at, last)) {
      of.light(*word);
    }
  }
  if (at == waiting_at::party_menu && ctx.scratch(numbered) == 0) {
    ctx.set_scratch(numbered, 1);
    draw_the_party_again(box, ctx);
  }
  ctx.hold_for_points(true);
}

/// The poll has read a key and has shown it to no item yet.
void at_key(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  // The journal's reader does its own keys (seam_dark_queen_journal.cpp).
  if (ctx.stopping() || !in_dgroup(cpu, ctx) || box.journal().reader_open()) {
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t frame = regs[cpu::reg16::bp];
  const auto at_frame = [&](std::uint16_t by) {
    return cpu.read_word(ds, static_cast<std::uint16_t>(frame + by));
  };
  choices of(cpu, ctx);
  const waiting_at at =
      where(cpu, ctx, of, {.segment = at_frame(4), .offset = at_frame(2)},
            at_frame(0));
  const std::optional<unsigned> lit = of.lit();
  if (at == waiting_at::nothing) {
    return;
  }

  std::uint16_t key = regs[cpu::reg16::ax];
  const auto nothing_was_chosen = [&] {
    ctx.redirect(live(ctx, items_paragraph), poll_chose_nothing);
  };
  const auto step_to = [&](unsigned item) {
    of.light(item);
    if (at == waiting_at::party_menu) {
      ctx.set_scratch(menu_letter, of.letter(item));
    }
    nothing_was_chosen();
  };

  if (key == key_return) {
    if (lit) {
      const std::uint8_t letter = of.letter(*lit);
      regs[cpu::reg16::ax] = letter;
      // With a saved game loaded, what comes next is to play it.
      if (at == waiting_at::party_menu) {
        ctx.set_scratch(menu_letter, letter == 'L' ? 0 : letter);
      }
    }
    return;
  }

  if (at == waiting_at::party_menu) {
    if (key > '0' && key <= '0' + most_members) {
      far_pointer member = pointer_at(cpu, ds, data_party_head);
      const unsigned wanted = key - '0';
      for (unsigned n = 1; n < wanted && member.sound(); ++n) {
        member = pointer_at(cpu, member.segment, member.plus(record_next));
      }
      if (!member.sound()) {
        nothing_was_chosen();
        return;
      }
      ctx.set_scratch(wanted_member, static_cast<std::uint16_t>(wanted));
      regs[cpu::reg16::ax] = key_end;
      return;
    }
    if (lit && (key == key_up || key == key_down)) {
      step_to(of.in_column(*lit, key == key_down));
    } else if (lit && (key == key_left || key == key_right)) {
      step_to(of.across(*lit));
    }
    return;
  }

  const bool steps_on_arrows = at == waiting_at::bar ||
                               at == waiting_at::party_choosing ||
                               at == waiting_at::buttons;
  if (lit && of.how_many() > 1 &&
      (key == ',' || key == '.' ||
       (steps_on_arrows && (key == key_left || key == key_right)))) {
    step_to(of.beside(*lit, key == '.' || key == key_right));
    return;
  }
  if (at == waiting_at::party_choosing && (key == key_up || key == key_down)) {
    // The map is over the list, and a selection nobody sees moves nothing.
    if (box.automap().panel_on_screen()) {
      nothing_was_chosen();
      return;
    }
    regs[cpu::reg16::ax] = key == key_up ? key_home : key_end;
  }
}

/// The party's own bar is about to be made, its prompt and its words at the
/// top of the stack and the words' numbers in the table.
void at_partys_bar(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (ctx.stopping() || !in_dgroup(cpu, ctx) || box.journal().reader_open()) {
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  // Nothing on this bar turns the overhead view off any more, so one that
  // was on is turned off by the command that is gone: its answer, once, and
  // the bar comes round again.
  if (cpu.read_byte(ds, data_overhead_view) == 0) {
    ctx.set_scratch(asked_for_area, 0);
  } else if (ctx.scratch(asked_for_area) == 0) {
    ctx.set_scratch(asked_for_area, 1);
    cpu.write_byte(ds, data_answer_is_a_key, 0);
    cpu.regs().set(cpu::reg8::al, word_area);
    ctx.redirect(live(ctx, bars_paragraph), partys_bar_returns);
    return;
  }
  if (ctx.scratch(walking) == 0) {
    if (cpu.read_byte(ds, data_words) == word_area) {
      cpu.write_byte(ds, data_words, word_move);
    }
    return;
  }
  const auto argument =
      static_cast<std::uint16_t>(cpu.regs()[cpu::reg16::sp] + argument_words);
  const far_pointer words = pointer_at(cpu, ds, data_just_exit);
  cpu.write_word(ds, argument, words.offset);
  cpu.write_word(ds, static_cast<std::uint16_t>(argument + 2U), words.segment);
  for (unsigned i = 0; i < 2 * word_pairs; ++i) {
    cpu.write_byte(ds, static_cast<std::uint16_t>(data_words + i), no_word);
  }
  cpu.write_byte(ds, data_words, word_exit);
}

/// The party's own bar has its answer, in AL: a word's number, or a key.
void at_partys_answer(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (ctx.stopping() || !in_dgroup(cpu, ctx) || box.journal().reader_open()) {
    return;
  }
  const bool a_key = cpu.read_byte(dgroup(ctx), data_answer_is_a_key) != 0;
  const std::uint8_t answer = cpu.regs().get(cpu::reg8::al);
  if (ctx.scratch(walking) == 0) {
    if (!a_key && answer == word_move) {
      ctx.set_scratch(walking, 1);
    }
    return;
  }
  if (answer == (a_key ? key_escape : word_exit)) {
    ctx.set_scratch(walking, 0);
  }
}

[[nodiscard]] bool numbers_the_party(cpu::processor& cpu,
                                     const seam_context& ctx) {
  return !ctx.stopping() && ctx.scratch(numbered) != 0 && in_dgroup(cpu, ctx) &&
         cpu.read_word(dgroup(ctx), data_mode) == mode_party_menu;
}

/// The party list's locals.
constexpr std::uint16_t local_column = 4;
constexpr std::uint16_t local_row = 3;

[[nodiscard]] std::uint16_t local(cpu::processor& cpu, std::uint16_t below) {
  return static_cast<std::uint16_t>(cpu.regs()[cpu::reg16::bp] - below);
}

/// The party menu's list is about to draw a name.
void at_name(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t column = local(cpu, local_column);
  if (numbers_the_party(cpu, ctx) &&
      cpu.read_byte(dgroup(ctx), column) == menu_name_column) {
    cpu.write_byte(dgroup(ctx), column, numbered_name_column);
  }
}

/// And has: its number before it, and the column as it was.
void at_name_drawn(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t column = local(cpu, local_column);
  if (!numbers_the_party(cpu, ctx) ||
      cpu.read_byte(ds, column) != numbered_name_column) {
    return;
  }
  cpu.write_byte(ds, column, menu_name_column);
  const std::uint8_t row = cpu.read_byte(ds, local(cpu, local_row));
  if (row < first_member_row || row >= first_member_row + most_members ||
      !draws_in_mode_x(cpu, ds)) {
    return;
  }
  const auto digit = static_cast<char>('1' + (row - first_member_row));
  put_character(box, ds, text_face::drawing(box.seams()), digit,
                menu_name_column, row, plain_ink, panel_colour);
}

/// The party's selection has been stepped: to the member a digit asked for,
/// if one did.
void at_member_stepped(machine& box, seam_context& ctx) {
  const std::uint16_t wanted = ctx.scratch(wanted_member);
  if (wanted == 0) {
    return;
  }
  ctx.set_scratch(wanted_member, 0);
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  far_pointer member = pointer_at(cpu, ds, data_party_head);
  for (unsigned n = 1; n < wanted && member.sound(); ++n) {
    member = pointer_at(cpu, member.segment, member.plus(record_next));
  }
  if (member.sound()) {
    constexpr std::uint16_t local_member = 4;
    const std::uint16_t at = local(cpu, local_member);
    cpu.write_word(ds, at, member.offset);
    cpu.write_word(ds, static_cast<std::uint16_t>(at + 2U), member.segment);
  }
}

void at_line_begins(machine& /*box*/, seam_context& ctx) {
  ctx.set_scratch(text_entry_scratch, 1);
}

void at_line_ends(machine& /*box*/, seam_context& ctx) {
  ctx.set_scratch(text_entry_scratch, 0);
}

}  // namespace

const std::array<seam_point, controls_point_count> controls_points{
    {{.module = resident_image,
      .offset = at(items_paragraph, poll),
      .run = &at_poll},
     {.module = resident_image,
      .offset = at(items_paragraph, poll_has_a_key),
      .run = &at_key},
     {.module = resident_image,
      .offset = at(bars_paragraph, button_text),
      .run = &at_button_text},
     {.module = resident_image,
      .offset = at(bars_paragraph, partys_bar_entry),
      .run = &at_partys_bar},
     {.module = resident_image,
      .offset = at(bars_paragraph, partys_bar_answer),
      .run = &at_partys_answer},
     {.module = resident_image,
      .offset = at(text_paragraph, set_text),
      .run = &at_text,
      .inside_calls = true},
     {.module = resident_image,
      .offset = at(lists_paragraph, show_list),
      .run = &at_list},
     {.module = resident_image,
      .offset = at(text_paragraph, clear_cells),
      .run = &at_clear},
     {.module = resident_image,
      .offset = at(scroll_paragraph, scroll),
      .run = &at_scroll},
     {.module = resident_image,
      .offset = at(lists_paragraph, rows_to_draw),
      .run = &at_scrolled},
     {.module = interpreter,
      .offset = at(interpreter, roster_paragraph, draw_roster),
      .run = &at_roster_drawn,
      .inside_calls = true},
     {.module = interpreter,
      .offset = at(interpreter, roster_paragraph, before_a_name),
      .run = &at_name,
      .inside_calls = true},
     {.module = interpreter,
      .offset = at(interpreter, roster_paragraph, after_a_name),
      .run = &at_name_drawn,
      .inside_calls = true},
     {.module = interpreter,
      .offset = at(interpreter, roster_paragraph, member_stepped_to),
      .run = &at_member_stepped},
     {.module = interpreter,
      .offset = at(interpreter, line_editor, line_begins),
      .run = &at_line_begins},
     {.module = interpreter,
      .offset = at(interpreter, line_editor, line_ends),
      .run = &at_line_ends},
     {.module = sheet,
      .offset = at(sheet, number_reader, number_begins),
      .run = &at_line_begins},
     {.module = sheet,
      .offset = at(sheet, number_reader, number_ends),
      .run = &at_line_ends}}};

}  // namespace amberfolio::machine::dark_queen
