// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal reader (seam_journal.cpp) on The Dark Queen of Krynn. What a
// page holds and what a key does to it is every program's
// (journal_reader.h); here is what this one is asked for.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **An entry is cited by a command of a script's**, whose number it has in
// AX at section 6's `25A4:32CA`, and which prints one sentence with it; or
// by a line a script prints as any other, eleven of them, which name the
// entry in their own words. A line is at `data_line`, a string that ends in
// a zero, once `25A4:1D2D` is reached, and the command that prints it is in
// `data_command`: `command_print_anew` wipes the box first.
//
// **A bar is made of two things**: a list of words, one string whose words
// begin with a capital, and a table of which of them are on it
// (dark_queen_menus.h). `0BDB:0E46` writes the words that are to a buffer,
// with one space between them, and gives each its letter in the table. At
// `0BDB:0D36`, after it, the bar's routine compares the buffer with the bar
// that is on the screen, and when they differ makes the buttons of it anew.
// A button that is chosen is looked for in the table by its letter.
//
// A button is as wide as its word and one cell, half of it before the word
// and half after, and the first word of a bar begins at the second cell.
// Where a button does not fit on the screen its picture is cut at the edge.
// Its handler is at `0BDB:020E` when it has drawn it.
//
// **The party's bar and the overland's are two routines**, `0BDB:1AEF` and
// `0BDB:1BEB`, over the same list: the first has every word of it but
// `Move`, the second `Encamp`. After the buttons they put regions of the
// screen in the item table, where a click walks or picks a member, if the
// byte at `data_bar_is_new` says the bar was made anew.
//
// **`Inv` is not a member's items but the party's own**: forty bytes from
// `state_first_item` of the state block on, one for each thing the story
// gives, not zero for those the party has. It shows their names and does
// nothing when there are none. No other command shows them.
//
// An answer is a word's number, or a key. The party's loop does nothing at
// Escape, and the overland's nothing at a word that is not `Encamp`.
//
// **A page of text has a frame of its own**, `10B2:03B5`: the border, a line
// for a title, and twenty rows. **`077E:1AD1` draws the screen again**,
// whole, for what the program is doing, and is what every page the party's
// bar opens is left by.
//
//
// What the seam does
// ------------------
//
//   * Puts what the script cites on the reader's list.
//   * Puts `Notes` on the party's bar, in the place of `Inv`, whose letter
//     goes on opening the items; and on the overland's, after `Encamp`. It
//     is two letters longer than `Inv` and ends at the edge of the screen,
//     where its button is given the side it has no room for.
//   * While the reader is up, makes that bar the reader's: the words of the
//     program's own aim that are `Next`, `Prev` and `Exit`, those of them a
//     page has, and `Inv` on the list when the party has anything on it. So
//     the buttons, the letters and the mouse are the program's.
//   * Draws the page in the program's frame, in the program's lettering or
//     the text face over it.
//   * Leaves by the routine that draws the screen again.
//
// A bar is left and made again to change its words. It is left by the
// answer that does nothing.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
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
#include "dark_queen_lettering.h"
#include "dark_queen_menus.h"
#include "dark_queen_screen.h"
#include "journal_reader.h"
#include "seam_builtin.h"
#include "seam_dark_queen.h"

namespace amberfolio::machine::dark_queen {
namespace {

using journal_reader::act_on;
using journal_reader::bar_word_set;
using journal_reader::bar_words_now;
using journal_reader::claimable;
using journal_reader::key_result;
using journal_reader::list_line;

// ---- Where it is done -----------------------------------------------------

constexpr std::uint16_t script_commands = 0x25A4;
constexpr std::uint16_t entry_cited = 0x32CA;
constexpr std::uint16_t line_ready = 0x1D2D;

constexpr std::uint16_t words_chosen = 0x0D36;
constexpr std::uint16_t button_drawn = 0x020E;
/// The two bars: after the buttons, and before the regions.
constexpr std::uint16_t partys_bar_made = 0x1B2D;
constexpr std::uint16_t overland_bar_entry = 0x1BEB;
constexpr std::uint16_t overland_bar_made = 0x1C35;
constexpr std::uint16_t overland_bar_answer = 0x1E1F;

constexpr std::uint16_t frames = 0x10B2;
constexpr std::uint16_t draw_page_frame = 0x03B5;
constexpr std::uint16_t whole_screen = 0x077E;
constexpr std::uint16_t draw_whole_screen = 0x1AD1;

// ---- What it is done with -------------------------------------------------

/// The words of a bar that is being made: a string, with room to spare.
constexpr std::uint16_t data_bar_text = 0xA763;
constexpr unsigned bar_text_room = 80;
constexpr std::uint16_t data_bar_is_new = 0xA6B5;
/// The key a bar was left with, a word.
constexpr std::uint16_t data_bar_key = 0xA6B2;

/// The line a script prints, and the command it prints it with.
constexpr std::uint16_t data_line = 0xB487;
constexpr unsigned longest_line = 0xFF;
constexpr std::uint16_t data_command = 0xB1C7;
constexpr std::uint8_t command_print_anew = 0x12;

constexpr std::uint8_t word_encamp = 4;
constexpr std::uint8_t word_inventory = 7;
/// In the state block: what the party has of the story's things.
constexpr std::uint16_t state_first_item = 0x6F;
constexpr std::uint16_t state_last_item = 0x96;
/// The aim's words that are the reader's, by `bar_word_set::id`.
constexpr std::array<std::uint8_t, 3> aims_words{0, 1, 5};

constexpr unsigned screen_columns = 40;
constexpr std::uint8_t button_shadow = 0x00;

/// The word itself, this file's own five letters, and the one it is in the
/// place of.
constexpr std::string_view notes_word = "Notes";
constexpr std::string_view inventory_word = "Inv";
constexpr std::string_view exit_word = "Exit";

constexpr std::uint16_t largest_entry = 0xFF;

/// The seam's own words. The ones below them are the other programs'
/// (`switched_off()` in seam_journal.cpp reads them on every program).
constexpr unsigned notes_on_the_bar = 3;
constexpr unsigned frame_up = 4;
/// Why a bar was left with the answer that does nothing.
constexpr unsigned left_to = 5;
constexpr std::uint16_t left_by_the_player = 0;
constexpr std::uint16_t left_to_be_made_again = 1;
constexpr std::uint16_t left_to_close = 2;
constexpr std::uint16_t left_for_the_items = 3;
/// `I` was pressed, and not `Notes` chosen.
constexpr unsigned wants_inventory = 6;
/// The bar that was waiting when the seam was switched on was left, once.
constexpr unsigned asked_for_notes = 7;
/// `without_the_pointer()`.
constexpr unsigned pointer_is_off = 8;

constexpr std::uint8_t ink_title = 0x0B;
constexpr std::uint8_t ink_text = 0x07;
constexpr std::uint8_t ink_selected = 0x0B;
constexpr std::uint8_t block_ink = 0x00;
constexpr std::uint8_t block_paper = 0x0F;
constexpr std::uint8_t panel = 0x17;

/// A picture's four levels, the most ink first: white, two of the greys
/// between, and the page's own ground.
constexpr std::array<std::uint8_t, journal_art_levels> art_colours{0x0F, 0x07,
                                                                   0x15, panel};
static_assert(art_colours[journal_art_paper] == panel);

// ---- The page -------------------------------------------------------------

/// The reader's screen, a character a cell: a row for its title, the line
/// under that, which is the frame's, and its body.
class sheet {
 public:
  static constexpr unsigned columns = 38;
  static constexpr unsigned body_rows = journal_reader::list_rows_visible;
  static constexpr unsigned title = 0;
  static constexpr unsigned body = 1;

  void write(unsigned row, unsigned column, std::string_view text,
             std::uint8_t ink) {
    for (const char character : text) {
      if (column < columns) {
        text_[row][column++] = character;
      }
    }
    ink_[row] = ink;
  }
  /// The row as a block, over the cells it has text in.
  void select(unsigned row, unsigned length) {
    selected_ = row;
    selected_length_ = length;
  }

  void put(machine& box, std::uint16_t ds) const {
    constexpr unsigned cell = lettering::cell;
    const lettering letters(box.processor(), ds,
                            text_face::drawing(box.seams()));
    const auto draw = [&](unsigned first_row, unsigned rows, unsigned at_row) {
      put_pixels(box, ds,
                 {.x = journal_reader::list_frame_left * cell,
                  .y = at_row * cell,
                  .width = columns * cell,
                  .height = rows * cell},
                 [&](unsigned x, unsigned y) {
                   return colour(letters, first_row + (y / cell), x, y % cell);
                 });
    };
    draw(title, 1, journal_reader::list_frame_top);
    draw(body, body_rows, journal_reader::list_first_row);
  }

 private:
  static constexpr unsigned none = ~0U;

  [[nodiscard]] std::uint8_t colour(const lettering& letters, unsigned row,
                                    unsigned x, unsigned y) const {
    constexpr unsigned cell = lettering::cell;
    const bool ink = letters.ink(text_[row][x / cell], x % cell, y);
    // A block has a margin of one pixel over its letters and one after them,
    // as the modern controls' blocks have (seam_dark_queen_blocks.cpp).
    if (row == selected_ && x <= selected_length_ * cell) {
      return ink ? block_ink : block_paper;
    }
    if (selected_ != none && row + 1U == selected_ && y + 1U == cell &&
        x <= selected_length_ * cell) {
      return block_paper;
    }
    return ink ? ink_[row] : panel;
  }

  std::array<std::array<char, columns>, body_rows + 1U> text_{};
  std::array<std::uint8_t, body_rows + 1U> ink_{};
  unsigned selected_{none};
  unsigned selected_length_{};
};

/// The reader's own words are capitals. This program's are not, but for the
/// first of each.
class in_small_letters {
 public:
  explicit in_small_letters(std::string_view text) {
    bool within = false;
    for (const char character : text) {
      if (length_ == text_.size()) {
        break;
      }
      const bool capital = character >= 'A' && character <= 'Z';
      text_[length_++] = capital && within
                             ? static_cast<char>(character + ('a' - 'A'))
                             : character;
      within = capital || (within && character == '\'');
    }
  }
  [[nodiscard]] std::string_view view() const noexcept {
    return {text_.data(), length_};
  }

 private:
  std::array<char, sheet::columns> text_{};
  std::size_t length_{};
};

[[nodiscard]] in_small_letters small(list_line line) {
  std::array<char, sheet::columns> text{};
  const std::span<const std::uint8_t> bytes = line.bytes().subspan(1);
  const std::size_t length = std::min(bytes.size(), text.size());
  std::transform(
      bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(length),
      text.begin(), [](std::uint8_t byte) { return static_cast<char>(byte); });
  return in_small_letters(std::string_view{text.data(), length});
}

/// Which page of how many, at the end of the title's row; `cut` when the
/// entry was longer than what crossed from the host.
void number_the_page(sheet& out, unsigned page, unsigned pages, bool cut) {
  if (pages < 2 && !cut) {
    return;
  }
  list_line line;
  line.add(page + 1U);
  line.add("/");
  line.add(pages);
  if (cut) {
    line.add(" +");
  }
  const in_small_letters text = small(line);
  out.write(sheet::title,
            static_cast<unsigned>(sheet::columns - text.view().size()),
            text.view(), ink_title);
}

void write_in_the_middle(sheet& out, const journal_reader::refusal& what) {
  constexpr unsigned first_row = sheet::body + 8U;
  unsigned row = first_row;
  for (const std::string_view line : {what.first, what.second}) {
    out.write(row++,
              journal_reader::page_centred_column(line.size()) -
                  unsigned{journal_reader::list_frame_left},
              in_small_letters(line).view(), ink_text);
  }
}

void write_the_list(sheet& out, const journal_state& state, bool blocks) {
  out.write(sheet::title, 0, "Adventurer's Journal", ink_title);
  const std::span<const journal_seen_row> rows = state.seen();
  if (rows.empty()) {
    out.write(sheet::body + 1U, 0, "The game has not sent you here yet.",
              ink_text);
    return;
  }
  const std::size_t cursor = state.list_cursor();
  const std::size_t page = cursor / sheet::body_rows;
  const std::size_t top = page * sheet::body_rows;
  const std::size_t shown =
      std::min<std::size_t>(rows.size() - top, sheet::body_rows);
  for (std::size_t i = 0; i < shown; ++i) {
    const auto row = static_cast<unsigned>(sheet::body + i);
    list_line line = journal_reader::list_row_text(rows[top + i]);
    line.pad_to(journal_reader::list_when_column -
                journal_reader::list_name_column);
    journal_reader::list_row_when(rows[top + i], line);
    const in_small_letters text = small(line);
    const bool selected = top + i == cursor;
    out.write(row, 0, text.view(), selected ? ink_selected : ink_text);
    if (selected && blocks) {
      out.select(row, static_cast<unsigned>(text.view().size()));
    }
  }
  number_the_page(
      out, static_cast<unsigned>(page),
      static_cast<unsigned>(journal_reader::list_pages(rows.size())), false);
}

/// A page of an entry. `picture` is set when it is one the buffer holds.
void write_the_page(sheet& out, journal_state& state, bool& picture) {
  const bool ready = state.delivery() == journal_delivery::ready;
  const journal_reader::reader_pages pages = journal_reader::count_pages(state);
  const unsigned total = pages.total();
  const unsigned page = std::min<unsigned>(state.page(), total - 1U);
  state.set_page_count(static_cast<std::uint16_t>(total));

  out.write(sheet::title, 0, small(journal_reader::page_title(state)).view(),
            ink_title);
  number_the_page(out, page, total,
                  ready && page + 1U == total && state.truncated());
  if (page >= pages.text) {
    picture = journal_reader::art_is_here(state, page - pages.text);
    if (!picture) {
      write_in_the_middle(out, journal_reader::art_refusal);
    }
    return;
  }
  if (!ready) {
    write_in_the_middle(out, journal_reader::refusal_for(state.delivery()));
    return;
  }
  const journal_reader::page_layout laid = journal_reader::lay_out(
      state.text(), journal_reader::walk_pages(state.text(), page).start);
  for (unsigned i = 0; i < laid.lines; ++i) {
    out.write(sheet::body + i, 0, laid.line[i], ink_text);
  }
}

/// Everything the page is drawn from, as one number that is not zero.
[[nodiscard]] std::uint32_t drawn_from(const machine& box) {
  const std::uint32_t reader = journal_reader::drawing_signature(box.journal());
  const auto look = static_cast<std::uint32_t>(
      (static_cast<unsigned>(text_face::drawing(box.seams())) << 1U) |
      (modern_controls_on(box) ? 1U : 0U));
  return std::max<std::uint32_t>((reader * 16U) ^ (reader >> 28U) ^ look, 1U);
}

void draw_the_page_that_is_up(machine& box, std::uint16_t ds,
                              std::uint32_t drawn) {
  journal_state& state = box.journal();
  sheet page;
  bool picture = false;
  if (state.reader() == journal_reader_mode::listing) {
    write_the_list(page, state, modern_controls_on(box));
  } else {
    write_the_page(page, state, picture);
  }
  page.put(box, ds);
  if (picture) {
    put_pixels(box, ds,
               {.x = static_cast<unsigned>(journal_reader::art_screen_x),
                .y = static_cast<unsigned>(journal_reader::art_screen_y),
                .width = journal_art_width,
                .height = journal_art_height},
               [&](unsigned x, unsigned y) {
                 return art_colours[state.art_level_at(x, y)];
               });
  }
  state.set_on_screen(true);
  state.set_drawn_signature(drawn);
}

void draw_the_reader(machine& box, seam_context& ctx, std::uint16_t ds) {
  journal_state& state = box.journal();
  journal_reader::fetch_art_if_wanted(box, ctx);
  const std::uint32_t drawn = drawn_from(box);
  if (state.on_screen() && drawn == state.drawn_signature()) {
    return;
  }
  without_the_pointer(ctx, pointer_is_off,
                      [&] { draw_the_page_that_is_up(box, ds, drawn); });
}

// ---- The bars -------------------------------------------------------------

/// The pair of the table that has `word`, or `word_pairs`.
[[nodiscard]] unsigned pair_of(cpu::processor& cpu, std::uint16_t ds,
                               std::uint8_t word) {
  unsigned pair = 0;
  while (pair < word_pairs &&
         cpu.read_byte(ds, static_cast<std::uint16_t>(data_words +
                                                      (2U * pair))) != word) {
    ++pair;
  }
  return pair;
}
void write_pair(cpu::processor& cpu, std::uint16_t ds, unsigned pair,
                std::uint8_t word, std::uint8_t letter) {
  const auto at = static_cast<std::uint16_t>(data_words + (2U * pair));
  cpu.write_byte(ds, at, word);
  cpu.write_byte(ds, static_cast<std::uint16_t>(at + 1U), letter);
}

[[nodiscard]] unsigned length_of_bar(cpu::processor& cpu, std::uint16_t ds) {
  unsigned length = 0;
  while (length < bar_text_room &&
         cpu.read_byte(
             ds, static_cast<std::uint16_t>(data_bar_text + length)) != 0) {
    ++length;
  }
  return length;
}

/// Write `word` over the bar's text at `length`, and end it there.
void end_the_bar_with(cpu::processor& cpu, std::uint16_t ds, unsigned length,
                      std::string_view word) {
  for (const char character : word) {
    cpu.write_byte(ds, static_cast<std::uint16_t>(data_bar_text + length++),
                   static_cast<std::uint8_t>(character));
  }
  cpu.write_byte(ds, static_cast<std::uint16_t>(data_bar_text + length), 0);
}

/// Whether the program's `Inv` has anything to show.
[[nodiscard]] bool party_has_items(cpu::processor& cpu, std::uint16_t ds) {
  const far_pointer block = pointer_at(cpu, ds, data_state);
  bool any = false;
  for (std::uint16_t at = state_first_item;
       block.sound() && at <= state_last_item; ++at) {
    any = any || cpu.read_byte(block.segment, block.plus(at)) != 0;
  }
  return any;
}

/// Leave the bar that is waiting, from `offset` of the poll, which is its
/// last instructions: with the key no bar has a word for.
void leave_the_bar(machine& box, seam_context& ctx, std::uint16_t offset,
                   std::uint16_t why) {
  constexpr std::uint16_t the_catcher = 0;
  box.processor().write_word(dgroup(ctx), data_bar_key, key_escape);
  box.processor().regs()[cpu::reg16::ax] = the_catcher;
  ctx.set_scratch(left_to, why);
  ctx.redirect(live(ctx, items_paragraph), offset);
}

/// Make the bar's answer the one that does nothing.
void answer_nothing(cpu::processor& cpu, std::uint16_t ds) {
  constexpr std::uint8_t no_such_word = 0;
  const bool overland = cpu.read_word(ds, data_bar_kind) == kind_directions;
  cpu.write_byte(ds, data_answer_is_a_key, overland ? 0 : 1);
  cpu.regs().set(cpu::reg8::al, overland
                                    ? no_such_word
                                    : static_cast<std::uint8_t>(key_escape));
}

/// The reader is down: the program's screen again, if it was covered.
void give_the_screen_back(machine& box, seam_context& ctx) {
  if (ctx.scratch(frame_up) == 0) {
    return;
  }
  ctx.set_scratch(frame_up, 0);
  static_cast<void>(
      ctx.call_program(live(ctx, whole_screen), draw_whole_screen, {}));
  box.automap().note_panel_painted_over();
}

/// Whether the poll is the one of a wait at a bar of the party's, `returns_to`
/// what it returns to. A fight's bar is of the overland's kind.
[[nodiscard]] bool at_the_partys_bar(cpu::processor& cpu,
                                     const seam_context& ctx,
                                     far_pointer returns_to) {
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t kind = cpu.read_word(ds, data_bar_kind);
  return returns_to.segment == live(ctx, bars_paragraph) &&
         returns_to.offset == back_in_bar_loop &&
         (kind == kind_party || (kind == kind_directions &&
                                 cpu.read_word(ds, data_mode) != mode_combat));
}

void hold_what_is_out(const machine& box, seam_context& ctx) {
  ctx.hold_for_points(box.journal().reader_open() ||
                      ctx.scratch(frame_up) != 0 ||
                      ctx.scratch(notes_on_the_bar) != 0);
}

// ---- The points -----------------------------------------------------------

void put_on_the_list(machine& box, seam_context& ctx, journal_citation what) {
  const wall_time when = box.wall().at(box.time());
  box.journal().note_seen(what, when.month, when.day, when.hour, when.minute);
  journal_reader::tell_the_host_the_log_moved(box, ctx);
}

/// A script's command is about to print which entry it is, the number in AX.
void at_citation(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t number = cpu.regs()[cpu::reg16::ax];
  if (!in_dgroup(cpu, ctx) || number == 0 || number > largest_entry) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  put_on_the_list(box, ctx, {.kind = journal_kind::entry, .number = number});
}

/// The entry of a line that names the journal and no entry, and ends in a
/// number: zero for any other line.
[[nodiscard]] std::uint16_t number_the_journal_ends_in(std::string_view line) {
  const std::size_t journal = line.find("JOURNAL");
  std::size_t end = line.size();
  const auto digit = [](char character) {
    return character >= '0' && character <= '9';
  };
  while (end > 0 && !digit(line[end - 1])) {
    --end;
  }
  std::size_t first = end;
  unsigned number = 0;
  for (unsigned tens = 1; first > 0 && digit(line[first - 1]) && tens <= 100;
       tens *= 10) {
    number += tens * static_cast<unsigned>(line[--first] - '0');
  }
  constexpr std::size_t only_punctuation = 2;
  return journal == std::string_view::npos || first < journal ||
                 line.size() - end > only_punctuation || number > largest_entry
             ? 0
             : static_cast<std::uint16_t>(number);
}

/// A line is about to be printed in the text box.
void at_line(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  journal_state& state = box.journal();
  if (cpu.read_byte(ds, data_command) == command_print_anew) {
    state.forget_citation();
  }
  std::array<char, longest_line> text{};
  std::size_t length = 0;
  while (length < text.size()) {
    const std::uint8_t character =
        cpu.read_byte(ds, static_cast<std::uint16_t>(data_line + length));
    if (character == 0) {
      break;
    }
    text[length++] = static_cast<char>(character);
  }
  const std::string_view line{text.data(), length};
  journal_citation cited = state.note_drawn_text(line);
  if (!cited) {
    cited = {.kind = journal_kind::entry,
             .number = number_the_journal_ends_in(line)};
  }
  if (cited) {
    put_on_the_list(box, ctx, cited);
  }
}

/// One of the party's two bars is about to be made, its list of words an
/// argument. While the reader is up its words are the reader's, in the
/// reader's frame.
void at_bar(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  journal_state& state = box.journal();
  if (!in_dgroup(cpu, ctx) || !state.reader_open() || ctx.stopping()) {
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  if (ctx.scratch(frame_up) == 0) {
    ctx.set_scratch(frame_up, 1);
    box.automap().note_panel_painted_over();
    // This point is offered again after the call.
    if (ctx.call_program(live(ctx, frames), draw_page_frame, {})) {
      return;
    }
  }
  const auto argument =
      static_cast<std::uint16_t>(cpu.regs()[cpu::reg16::sp] + argument_words);
  const far_pointer words = pointer_at(cpu, ds, data_aim_words);
  cpu.write_word(ds, argument, words.offset);
  cpu.write_word(ds, static_cast<std::uint16_t>(argument + 2U), words.segment);
  for (unsigned pair = 0; pair < word_pairs; ++pair) {
    write_pair(cpu, ds, pair, no_word, no_word);
  }
  // The overland's loop knows no `Inv`.
  state.set_lists_items(cpu.read_word(ds, data_mode) == mode_adventure &&
                        party_has_items(cpu, ds));
  const bar_word_set on_it = bar_words_now(state);
  unsigned pair = 0;
  for (unsigned i = 0; i < on_it.count; ++i) {
    if (on_it.id[i] < aims_words.size()) {
      write_pair(cpu, ds, pair++, aims_words[on_it.id[i]], no_word);
    }
  }
}

/// The reader's bar has its words, but for the one no list of the program's
/// has beside them: before `Exit`, its last.
void put_the_items_on(machine& box, std::uint16_t ds) {
  cpu::processor& cpu = box.processor();
  const bar_word_set words = bar_words_now(box.journal());
  const unsigned length = length_of_bar(cpu, ds);
  const unsigned pair = pair_of(cpu, ds, no_word);
  const auto on_the_bar = std::span(words.id).first(words.count);
  if (std::ranges::find(on_the_bar, journal_reader::bar_word_items) ==
          on_the_bar.end() ||
      length < exit_word.size() || pair == word_pairs) {
    return;
  }
  const auto at = static_cast<unsigned>(length - exit_word.size());
  end_the_bar_with(cpu, ds, at, inventory_word);
  const auto after = static_cast<unsigned>(at + inventory_word.size());
  end_the_bar_with(cpu, ds, after, " ");
  end_the_bar_with(cpu, ds, after + 1U, exit_word);
  write_pair(cpu, ds, pair, word_inventory,
             static_cast<std::uint8_t>(inventory_word.front()));
}

/// A bar's words are in the buffer, and nothing has looked at them yet. Its
/// list of words is an argument of the routine this is in.
void at_words(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  constexpr std::uint16_t argument_list = 6;
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t kind = cpu.read_word(ds, data_bar_kind);
  const far_pointer list = pointer_at(
      cpu, ds,
      static_cast<std::uint16_t>(cpu.regs()[cpu::reg16::bp] + argument_list));
  const far_pointer partys = pointer_at(cpu, ds, data_party_words);
  ctx.set_scratch(notes_on_the_bar, 0);
  hold_what_is_out(box, ctx);
  if (box.journal().reader_open()) {
    put_the_items_on(box, ds);
    return;
  }
  if (ctx.stopping() || list.segment != partys.segment ||
      list.offset != partys.offset ||
      (kind != kind_party && kind != kind_directions) ||
      !draws_in_mode_x(cpu, ds)) {
    return;
  }

  // `Inv` is the last word of the list, and so of the bar that has it.
  constexpr auto length_of_inventory =
      static_cast<unsigned>(inventory_word.size());
  unsigned length = length_of_bar(cpu, ds);
  unsigned pair = pair_of(cpu, ds, word_inventory);
  if (pair != word_pairs) {
    if (length < length_of_inventory) {
      return;
    }
    length -= length_of_inventory;
  } else {
    pair = pair_of(cpu, ds, no_word);
    if (pair == word_pairs || pair_of(cpu, ds, word_encamp) == word_pairs) {
      return;
    }
    cpu.write_byte(ds, static_cast<std::uint16_t>(data_bar_text + length++),
                   ' ');
  }
  if (length + notes_word.size() >= bar_text_room) {
    return;
  }
  end_the_bar_with(cpu, ds, length, notes_word);
  write_pair(cpu, ds, pair, word_inventory,
             static_cast<std::uint8_t>(notes_word.front()));
  ctx.set_scratch(notes_on_the_bar, 1);
  ctx.set_scratch(asked_for_notes, 1);
  hold_what_is_out(box, ctx);
}

/// A button's handler is done, which may have been with drawing it: an item
/// and what was asked of it are its arguments. A word that ends at the edge
/// of the screen gets the side of its button there.
void at_button_drawn(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx) || ctx.scratch(notes_on_the_bar) == 0) {
    return;
  }
  constexpr std::uint16_t argument_item = 6;
  constexpr std::uint16_t argument_asked = 10;
  constexpr std::uint16_t to_draw = 1;
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t frame = cpu.regs()[cpu::reg16::bp];
  const far_pointer item =
      pointer_at(cpu, ds, static_cast<std::uint16_t>(frame + argument_item));
  if (cpu.read_word(ds, static_cast<std::uint16_t>(frame + argument_asked)) !=
          to_draw ||
      !item.sound() ||
      cpu.read_byte(item.segment, item.plus(item_key)) !=
          static_cast<std::uint8_t>(notes_word.front()) ||
      length_of_bar(cpu, ds) != screen_columns - 1U ||
      !draws_in_mode_x(cpu, ds)) {
    return;
  }
  constexpr rect side{.x = 319, .y = 188, .width = 1, .height = 10};
  put_pixels(box, ds, side,
             [](unsigned /*x*/, unsigned /*y*/) { return button_shadow; });
}

/// The buttons are made. A click that would walk or pick a member is no use
/// on a page.
void at_bar_made(machine& box, seam_context& ctx) {
  if (in_dgroup(box.processor(), ctx) && box.journal().reader_open()) {
    box.processor().write_byte(dgroup(ctx), data_bar_is_new, 0);
  }
}

/// A turn of the wait at a bar, or at anything else.
void at_poll(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    return;
  }
  const bool partys = at_the_partys_bar(
      cpu, ctx, {.segment = stacked(cpu, 2), .offset = stacked(cpu, 0)});
  if (ctx.stopping()) {
    if (put_the_pointer_back(ctx, pointer_is_off)) {
      return;
    }
    if (partys) {
      leave_the_bar(box, ctx, poll_returns, left_to_close);
    } else {
      // The next bar is the program's own.
      ctx.set_scratch(notes_on_the_bar, 0);
      hold_what_is_out(box, ctx);
    }
    return;
  }
  if (!partys) {
    return;
  }
  if (ctx.scratch(notes_on_the_bar) == 0 && !box.journal().reader_open() &&
      ctx.scratch(asked_for_notes) == 0 &&
      pair_of(cpu, dgroup(ctx), word_encamp) != word_pairs) {
    ctx.set_scratch(asked_for_notes, 1);
    leave_the_bar(box, ctx, poll_returns, left_to_be_made_again);
    return;
  }
  if (box.journal().reader_open() && ctx.scratch(frame_up) != 0) {
    draw_the_reader(box, ctx, dgroup(ctx));
  }
}

/// The poll's key as the reader's own half knows it (journal_reader.h): a
/// word of the BIOS's.
[[nodiscard]] std::uint16_t as_the_bios_has_it(std::uint16_t key,
                                               bool bar_keys) {
  constexpr std::uint16_t backspace = 0x08;
  struct pair {
    std::uint16_t ours;
    std::uint16_t bios;
  };
  constexpr std::array<pair, 9> same{{{.ours = key_up, .bios = 0x4800},
                                      {.ours = key_down, .bios = 0x5000},
                                      {.ours = key_left, .bios = 0x4B00},
                                      {.ours = key_right, .bios = 0x4D00},
                                      {.ours = key_page_up, .bios = 'P'},
                                      {.ours = key_page_down, .bios = 'N'},
                                      {.ours = key_return, .bios = 0x1C0D},
                                      {.ours = key_escape, .bios = 0x011B},
                                      {.ours = backspace, .bios = 0x0E08}}};
  if (bar_keys && (key == ',' || key == '.')) {
    key = key == ',' ? key_left : key_right;
  }
  for (const pair& one : same) {
    if (one.ours == key) {
      return one.bios;
    }
  }
  return key > 0xFFU ? 0 : key;
}

/// The poll has read a key and has shown it to no item yet.
void at_key(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  journal_state& state = box.journal();
  if (!in_dgroup(cpu, ctx) || ctx.stopping()) {
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  const std::uint16_t frame = cpu.regs()[cpu::reg16::bp];
  std::uint16_t& key = cpu.regs()[cpu::reg16::ax];
  ctx.set_scratch(wants_inventory, 0);
  if (!at_the_partys_bar(
          cpu, ctx,
          pointer_at(cpu, ds, static_cast<std::uint16_t>(frame + 2U)))) {
    return;
  }
  if (!state.reader_open()) {
    if (cpu.read_word(ds, data_bar_kind) == kind_party &&
        ctx.scratch(notes_on_the_bar) != 0 && (key == 'I' || key == 'i')) {
      key = static_cast<std::uint8_t>(notes_word.front());
      ctx.set_scratch(wants_inventory, 1);
    }
    return;
  }
  const bool bar_keys = modern_controls_on(box);
  const bar_word_set before = bar_words_now(state);
  const claimable what = journal_reader::claimable_of(
      as_the_bios_has_it(key, bar_keys), state.reader(), bar_keys);
  const bool items_key = (key == 'I' || key == 'i') && state.lists_items() &&
                         state.reader() == journal_reader_mode::listing;
  const key_result result =
      items_key ? key_result::items : act_on(box, ctx, what, bar_keys);
  if (result != key_result::done) {
    leave_the_bar(
        box, ctx, poll_chose,
        result == key_result::items ? left_for_the_items : left_to_close);
    return;
  }
  const bar_word_set after = bar_words_now(state);
  if (after.count != before.count || after.id != before.id) {
    leave_the_bar(box, ctx, poll_chose, left_to_be_made_again);
    return;
  }
  ctx.redirect(live(ctx, items_paragraph), poll_chose_nothing);
}

/// One of the party's two bars has its answer, in AL.
void at_answer(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  journal_state& state = box.journal();
  if (!in_dgroup(cpu, ctx)) {
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  const std::uint8_t answer = cpu.regs().get(cpu::reg8::al);
  const bool a_word = cpu.read_byte(ds, data_answer_is_a_key) == 0;
  const std::uint16_t why = ctx.scratch(left_to);
  ctx.set_scratch(left_to, left_by_the_player);

  if (!state.reader_open()) {
    if (ctx.stopping()) {
      ctx.set_scratch(notes_on_the_bar, 0);
    } else if (a_word && answer == word_inventory &&
               ctx.scratch(notes_on_the_bar) != 0 &&
               ctx.scratch(wants_inventory) == 0) {
      state.set_reader(journal_reader_mode::listing);
    } else if (why != left_to_be_made_again) {
      return;
    }
    answer_nothing(cpu, ds);
    hold_what_is_out(box, ctx);
    return;
  }

  if (!ctx.stopping() &&
      (why == left_for_the_items || (a_word && answer == word_inventory))) {
    // The program's own command, which covers the screen and draws it again.
    state.set_page_from_list(false);
    state.set_reader(journal_reader_mode::closed);
    ctx.set_scratch(frame_up, 0);
    ctx.set_scratch(notes_on_the_bar, 0);
    cpu.write_byte(ds, data_answer_is_a_key, 0);
    cpu.regs().set(cpu::reg8::al, word_inventory);
    hold_what_is_out(box, ctx);
    return;
  }

  bool close = ctx.stopping() || why == left_to_close;
  if (!close && a_word) {
    // A button, clicked: a letter never gets this far.
    constexpr std::array<claimable, aims_words.size()> doing{
        claimable::page_next, claimable::page_prev, claimable::close};
    for (std::size_t word = 0; word < aims_words.size(); ++word) {
      if (aims_words[word] == answer) {
        close = act_on(box, ctx, doing[word], modern_controls_on(box)) ==
                key_result::close;
      }
    }
  }
  if (ctx.stopping()) {
    state.set_page_from_list(false);
  }
  if (close) {
    // `frame_up` is what says the screen is owed, a page or the list.
    static_cast<void>(journal_reader::put_away(state));
  }
  answer_nothing(cpu, ds);
  if (!state.reader_open()) {
    ctx.set_scratch(notes_on_the_bar, 0);
    give_the_screen_back(box, ctx);
  }
  hold_what_is_out(box, ctx);
}

}  // namespace

const std::array<seam_point, journal_point_count> journal_points{
    {{.module = adventure,
      .offset = at(adventure, script_commands, entry_cited),
      .run = &at_citation},
     {.module = adventure,
      .offset = at(adventure, script_commands, line_ready),
      .run = &at_line},
     {.module = resident_image,
      .offset = at(bars_paragraph, partys_bar_entry),
      .run = &at_bar},
     {.module = resident_image,
      .offset = at(bars_paragraph, overland_bar_entry),
      .run = &at_bar},
     {.module = resident_image,
      .offset = at(bars_paragraph, words_chosen),
      .run = &at_words},
     {.module = resident_image,
      .offset = at(bars_paragraph, button_drawn),
      .run = &at_button_drawn},
     {.module = resident_image,
      .offset = at(bars_paragraph, partys_bar_made),
      .run = &at_bar_made},
     {.module = resident_image,
      .offset = at(bars_paragraph, overland_bar_made),
      .run = &at_bar_made},
     {.module = resident_image,
      .offset = at(items_paragraph, poll),
      .run = &at_poll},
     {.module = resident_image,
      .offset = at(items_paragraph, poll_has_a_key),
      .run = &at_key},
     {.module = resident_image,
      .offset = at(bars_paragraph, partys_bar_answer),
      .run = &at_answer},
     {.module = resident_image,
      .offset = at(bars_paragraph, overland_bar_answer),
      .run = &at_answer}}};

}  // namespace amberfolio::machine::dark_queen
