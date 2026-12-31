// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal (seam_journal.cpp) on The Candle Tithe: the same list and the
// same reader (journal_reader.h), on a screen of another kind.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **A message** is printed by one routine, whose argument is the whole of
// it, and the block says whether it wipes the window first or goes on below
// what is there.
//
// **A command line's words** are in the block before anything has looked at
// them, and a word more is a word like the others: drawn, lit, clicked, and
// answered by its first letter. An answer made zero is no answer, and the
// line goes on waiting.
//
// **While a page has the whole screen** (`covered_screen`) the program stays
// in the wait it is in. It draws nothing and takes no key, asks for one as
// ever, and says where the mouse was pressed. It draws its own screen again
// when it is asked to, once the page is gone.
//
// **A game cannot be saved**: it is played from the title to its end.
//
//
// What the seam does
// ------------------
//
// What a message cites goes on the list. `NOTES` is a word more on the
// party's command line, if there is room, and opens the list over the whole
// screen; the frame around it is the program's own. Everything in it is
// drawn a byte a pixel in the program's font, or the face over it, and in
// the colours of the program's own text and its own command line. Another
// game's citations are not this one's: at a title that follows a game the
// list is emptied.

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
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/text_face.h"
#include "journal_reader.h"
#include "seam_tithe.h"
#include "tithe.h"

namespace amberfolio::machine::tithe {
namespace {

using journal_reader::act_on;
using journal_reader::bar_word_set;
using journal_reader::bar_words_now;
using journal_reader::claimable;
using journal_reader::key_result;
using journal_reader::list_line;

constexpr std::string_view notes_word = "NOTES";
constexpr char notes_letter = notes_word.front();
constexpr unsigned longest_message = 255;

/// The seam's own words. The ones below them are the other programs'
/// (`switched_off()` in seam_journal.cpp reads them on every program).
constexpr unsigned notes_on_the_line = 3;
/// The screen is the reader's, and owed.
constexpr unsigned page_is_up = 4;
constexpr unsigned frame_is_drawn = 5;
/// A command line of the party's has been seen being made, or one that was
/// waiting when the seam was switched on has been left once to be made again.
constexpr unsigned line_was_made = 6;
/// The party has been out exploring since the last title.
constexpr unsigned a_game_was_played = 7;

/// The program's own bars take Left, Right and Return, so the reader's does.
constexpr bool bar_keys = true;

constexpr std::uint8_t colour_paper = 0;
constexpr std::uint8_t colour_text = 7;
constexpr std::uint8_t colour_title = 14;
constexpr std::uint8_t colour_initial = 15;
constexpr std::uint8_t colour_lit_ink = 0;
constexpr std::uint8_t colour_lit_paper = 14;

// ---- The page -------------------------------------------------------------

constexpr unsigned page_left = journal_reader::list_frame_left;
constexpr unsigned page_top = journal_reader::list_frame_top;
constexpr unsigned page_right = journal_reader::list_frame_right;
constexpr unsigned page_bottom = journal_reader::list_frame_bottom;
constexpr unsigned page_body = journal_reader::list_first_row;
constexpr unsigned bar_row = journal_reader::list_exit_row;
/// The program's command lines begin a cell in.
constexpr unsigned bar_column = 1;

/// The reader's screen, a character a cell. The cells of the frame are not
/// on it.
class sheet {
 public:
  void write(unsigned row, unsigned column, std::string_view text,
             std::uint8_t ink, std::uint8_t paper = colour_paper) {
    for (const char character : text) {
      if (column < screen_columns) {
        cells_[row][column++] = {
            .character = character, .ink = ink, .paper = paper};
      }
    }
  }

  void put(cpu::processor& cpu,
           const std::array<std::uint8_t, font_bytes>& font) const {
    put_cells(cpu, font, page_left, page_top, page_right, page_bottom);
    put_cells(cpu, font, 0, bar_row, screen_columns - 1, bar_row);
  }

 private:
  struct cell_text {
    char character{' '};
    std::uint8_t ink{colour_text};
    std::uint8_t paper{colour_paper};
  };

  void put_cells(cpu::processor& cpu,
                 const std::array<std::uint8_t, font_bytes>& font,
                 unsigned left, unsigned top, unsigned right,
                 unsigned bottom) const {
    put_pixels(
        cpu,
        {.x = left * cell,
         .y = top * cell,
         .width = (right - left + 1) * cell,
         .height = (bottom - top + 1) * cell},
        [&](unsigned x, unsigned y) {
          const cell_text& what = cells_[top + (y / cell)][left + (x / cell)];
          return is_ink(font, what.character, x % cell, y % cell) ? what.ink
                                                                  : what.paper;
        });
  }

  /// A letter, a digit or a mark: the font's pictures are not text, and are
  /// blank here.
  [[nodiscard]] static bool is_ink(
      const std::array<std::uint8_t, font_bytes>& font, char character,
      unsigned x, unsigned y) {
    const bool small = character >= 'a' && character <= 'z';
    const auto code = static_cast<unsigned>(static_cast<unsigned char>(
        small ? character - ('a' - 'A') : character));
    const unsigned glyph = code % text_face::glyph_count;
    return code >= ' ' && code < 0x60 && text_face::replaces(glyph) &&
           ((unsigned{font[(glyph * cell) + y]} << x) & 0x80U) != 0;
  }

  std::array<std::array<cell_text, screen_columns>, bar_row + 1U> cells_{};
};

[[nodiscard]] std::string_view text_of(
    const list_line& line, std::array<char, screen_columns + 1>& out) {
  list_line copy = line;
  const std::span<const std::uint8_t> bytes = copy.bytes().subspan(1);
  const std::size_t length = std::min(bytes.size(), out.size());
  for (std::size_t i = 0; i < length; ++i) {
    out[i] = static_cast<char>(bytes[i]);
  }
  return {out.data(), length};
}

void write_line(sheet& out, unsigned row, unsigned column,
                const list_line& line, std::uint8_t ink,
                std::uint8_t paper = colour_paper) {
  std::array<char, screen_columns + 1> text{};
  out.write(row, column, text_of(line, text), ink, paper);
}

/// The reader's bar in the look of the program's own: a white first letter,
/// and the word Return would take in black on yellow.
void write_the_bar(sheet& out, const journal_state& state, unsigned page,
                   unsigned pages, bool truncated) {
  const bar_word_set words = bar_words_now(state);
  write_line(out, bar_row, bar_column,
             journal_reader::screen_bar(words, page, pages, truncated),
             colour_text);
  const std::size_t lit =
      journal_reader::bar_is_taken_up(state)
          ? journal_reader::lit_word(words, state.bar_word())
          : words.count;
  unsigned column = bar_column;
  for (std::size_t i = 0; i < words.count; ++i) {
    if (i == lit) {
      out.write(bar_row, column, words.word[i], colour_lit_ink,
                colour_lit_paper);
    } else {
      out.write(bar_row, column, words.word[i].substr(0, 1), colour_initial);
    }
    column += static_cast<unsigned>(words.word[i].size()) + 1U;
  }
}

void write_in_the_middle(sheet& out, const journal_reader::refusal& what) {
  unsigned row = page_body + 8U;
  for (const std::string_view line : {what.first, what.second}) {
    out.write(row++, journal_reader::page_centred_column(line.size()), line,
              colour_text);
  }
}

void write_the_list(sheet& out, const journal_state& state) {
  out.write(page_top, page_left, "JOURNAL", colour_title);
  const std::span<const journal_seen_row> rows = state.seen();
  const std::size_t page =
      state.list_cursor() / journal_reader::list_rows_visible;
  write_the_bar(out, state, static_cast<unsigned>(page),
                static_cast<unsigned>(journal_reader::list_pages(rows.size())),
                false);
  if (rows.empty()) {
    out.write(page_body, page_left, "THE GAME HAS NOT SENT YOU HERE YET.",
              colour_text);
    return;
  }
  const std::size_t top = page * journal_reader::list_rows_visible;
  const std::size_t shown = std::min<std::size_t>(
      rows.size() - top, journal_reader::list_rows_visible);
  for (std::size_t i = 0; i < shown; ++i) {
    list_line line = journal_reader::list_row_text(rows[top + i]);
    line.pad_to(journal_reader::list_when_column -
                journal_reader::list_name_column);
    journal_reader::list_row_when(rows[top + i], line);
    const bool selected = top + i == state.list_cursor();
    write_line(out, page_body + static_cast<unsigned>(i), page_left, line,
               selected ? colour_lit_ink : colour_text,
               selected ? colour_lit_paper : colour_paper);
  }
}

/// A page of an entry. `picture` is set when it is one the buffer holds.
void write_the_page(sheet& out, journal_state& state, bool& picture) {
  const bool ready = state.delivery() == journal_delivery::ready;
  const journal_reader::reader_pages pages = journal_reader::count_pages(state);
  const unsigned total = pages.total();
  const unsigned page = std::min<unsigned>(state.page(), total - 1U);
  state.set_page_count(static_cast<std::uint16_t>(total));

  write_line(out, page_top, page_left, journal_reader::page_title(state),
             colour_title);
  write_the_bar(out, state, page, total,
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
    out.write(page_body + i, page_left, laid.line[i], colour_text);
  }
}

void draw_the_reader(machine& box, seam_context& ctx, const block& fixed) {
  cpu::processor& cpu = box.processor();
  journal_state& state = box.journal();
  journal_reader::fetch_art_if_wanted(box, ctx);
  const text_face::face face = text_face::drawing(box.seams());
  const std::uint32_t reader = journal_reader::drawing_signature(state);
  const std::uint32_t drawn = std::max<std::uint32_t>(
      (reader * 4U) ^ (reader >> 30U) ^ static_cast<std::uint32_t>(face), 1U);
  std::array<std::uint8_t, font_bytes> font{};
  if ((state.on_screen() && drawn == state.drawn_signature()) ||
      !read_font(cpu, fixed, font)) {
    return;
  }
  text_face::apply(face, font);
  sheet page;
  bool picture = false;
  if (state.reader() == journal_reader_mode::listing) {
    write_the_list(page, state);
  } else {
    write_the_page(page, state, picture);
  }
  page.put(cpu, font);
  if (picture) {
    put_pixels(cpu,
               {.x = static_cast<unsigned>(journal_reader::art_screen_x),
                .y = static_cast<unsigned>(journal_reader::art_screen_y),
                .width = journal_art_width,
                .height = journal_art_height},
               [&state](unsigned x, unsigned y) {
                 return journal_reader::art_colour(state, x, y);
               });
  }
  state.set_on_screen(true);
  state.set_drawn_signature(drawn);
}

/// The screen cleared and the program's own frame around the page. True when
/// that is under way, and this point is offered again after it.
[[nodiscard]] bool begin_the_page(machine& box, seam_context& ctx,
                                  const block& fixed) {
  if (ctx.scratch(frame_is_drawn) != 0) {
    return false;
  }
  constexpr unsigned screen_height = 200;
  ctx.set_scratch(frame_is_drawn, 1);
  put_pixels(box.processor(),
             {.x = 0, .y = 0, .width = screen_width, .height = screen_height},
             [](unsigned /*x*/, unsigned /*y*/) { return colour_paper; });
  // C's order: the first word pushed is the last argument.
  const std::array<std::uint16_t, 4> inside{page_bottom, page_right, page_top,
                                            page_left};
  return ctx.call_program(fixed.segment(), draw_frame, inside);
}

// ---- The list -------------------------------------------------------------

void put_on_the_list(machine& box, seam_context& ctx) {
  journal_state& state = box.journal();
  const wall_time when = box.wall().at(box.time());
  const std::span<const journal_citation> all = state.cited_all();
  // The first one named ends up on top.
  for (std::size_t i = all.size(); i > 0; --i) {
    state.note_seen(all[i - 1], when.month, when.day, when.hour, when.minute);
  }
  journal_reader::tell_the_host_the_log_moved(box, ctx);
}

/// A message is about to be printed.
void at_message(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const block fixed(box, ctx);
  if (!fixed.is_known()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t ss = cpu.regs()[cpu::sreg::ss];
  const auto argument =
      static_cast<std::uint16_t>(cpu.regs()[cpu::reg16::sp] + first_argument);
  const far_pointer from{
      .segment = cpu.read_word(ss, static_cast<std::uint16_t>(argument + 2U)),
      .offset = cpu.read_word(ss, argument)};
  journal_state& state = box.journal();
  if (fixed.byte(block_message_wipes) != 0) {
    state.forget_citation();
  }
  std::array<char, longest_message> text{};
  unsigned length = 0;
  while (length < text.size() && from.sound(length + 1U)) {
    const std::uint8_t character =
        cpu.read_byte(from.segment, from.plus(length));
    if (character == 0) {
      break;
    }
    text[length++] = static_cast<char>(character);
  }
  if (state.note_drawn_text({text.data(), length})) {
    put_on_the_list(box, ctx);
  }
}

// ---- The command line -----------------------------------------------------

[[nodiscard]] unsigned length_of_the_line(const block& fixed) {
  return std::min<unsigned>(fixed.word(block_bar_length), bar_words_room - 1U);
}
[[nodiscard]] std::uint8_t character_of_the_line(const block& fixed,
                                                 unsigned at) {
  return fixed.byte(static_cast<std::uint16_t>(block_bar_words + at));
}

/// Whether a word of the command line is chosen by `letter`.
[[nodiscard]] bool has_a_word_for(const block& fixed, char letter) {
  bool begins = true;
  for (unsigned i = 0; i < length_of_the_line(fixed); ++i) {
    const std::uint8_t character = character_of_the_line(fixed, i);
    if (begins && character == static_cast<std::uint8_t>(letter)) {
      return true;
    }
    begins = character == ' ';
  }
  return false;
}

/// A command line's words are in the block, and nothing has looked at them.
void at_line_ready(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  if (!fixed.is_known()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  ctx.set_scratch(notes_on_the_line, 0);
  if (!fixed.at_the_partys_bar() || ctx.stopping()) {
    return;
  }
  ctx.set_scratch(line_was_made, 1);
  ctx.set_scratch(a_game_was_played, 1);
  unsigned at = length_of_the_line(fixed);
  const unsigned end = at + 1U + static_cast<unsigned>(notes_word.size());
  if (at == 0 || bar_column + end > screen_columns || end >= bar_words_room ||
      has_a_word_for(fixed, notes_letter)) {
    return;
  }
  const auto add = [&](char character) {
    fixed.put(static_cast<std::uint16_t>(block_bar_words + at++),
              static_cast<std::uint8_t>(character));
  };
  add(' ');
  for (const char character : notes_word) {
    add(character);
  }
  add('\0');
  fixed.put_word(block_bar_length, static_cast<std::uint16_t>(end));
  ctx.set_scratch(notes_on_the_line, 1);
}

/// `NOTES` off the command line that is waiting: blanks in its place, for
/// when it is drawn again. The program has looked at the words by now, so
/// its letter still leaves the line, and is one the program does nothing
/// for.
void blank_the_word(const block& fixed) {
  const unsigned length = length_of_the_line(fixed);
  const auto letters = static_cast<unsigned>(notes_word.size());
  for (unsigned i = letters < length ? length - letters : length; i < length;
       ++i) {
    fixed.put(static_cast<std::uint16_t>(block_bar_words + i), ' ');
  }
}

/// A word has been chosen, and nothing has been done about it.
void at_line_answered(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  if (!fixed.is_known() || !fixed.at_the_partys_bar() ||
      ctx.scratch(notes_on_the_line) == 0) {
    return;
  }
  if (fixed.byte(block_answer) != static_cast<std::uint8_t>(notes_letter)) {
    ctx.set_scratch(notes_on_the_line, 0);
    return;
  }
  fixed.put(block_answer, 0);
  journal_state& state = box.journal();
  if (ctx.stopping() || state.reader_open() ||
      !draws_a_byte_a_pixel(box.processor())) {
    return;
  }
  state.set_lists_items(false);
  state.set_page_from_list(false);
  state.set_reader(journal_reader_mode::listing);
  fixed.cover(covered_screen, true);
  fixed.put(block_clicked, 0);
  ctx.set_scratch(page_is_up, 1);
  ctx.set_scratch(frame_is_drawn, 0);
}

// ---- The reader's keys and clicks -----------------------------------------

void do_with_the_reader(machine& box, seam_context& ctx, claimable what) {
  if (act_on(box, ctx, what, bar_keys) == key_result::close) {
    // The program is owed its screen, on it or not: `page_is_up` says so.
    static_cast<void>(journal_reader::put_away(box.journal()));
  }
}

/// The program is about to ask the BIOS whether a key is waiting. Every key
/// is the reader's while it is up.
void at_key_waiting(machine& box, seam_context& ctx) {
  if (ctx.scratch(page_is_up) == 0 || ctx.stopping()) {
    return;
  }
  cpu::processor& cpu = box.processor();
  const std::uint16_t key = key_at_hand(cpu);
  if (key == 0) {
    return;
  }
  drop_the_key(cpu);
  do_with_the_reader(
      box, ctx,
      journal_reader::claimable_of(key, box.journal().reader(), bar_keys));
}

/// What the word of the reader's bar at `column` does.
[[nodiscard]] claimable word_at(const journal_state& state, unsigned column) {
  constexpr std::array<claimable, 3> doing{
      claimable::page_next, claimable::page_prev, claimable::close};
  const bar_word_set words = bar_words_now(state);
  unsigned from = bar_column;
  for (std::size_t i = 0; i < words.count; ++i) {
    const auto width = static_cast<unsigned>(words.word[i].size());
    if (column >= from && column < from + width && words.id[i] < doing.size()) {
      return doing[words.id[i]];
    }
    from += width + 1U;
  }
  return claimable::none;
}

/// A press of the button, if the block has one: a word of the bar, or a
/// line of the list.
void take_the_click(machine& box, seam_context& ctx, const block& fixed) {
  if (fixed.byte(block_clicked) == 0) {
    return;
  }
  fixed.put(block_clicked, 0);
  const unsigned column = fixed.byte(block_click_column);
  const unsigned row = fixed.byte(block_click_row);
  journal_state& state = box.journal();
  if (row == bar_row) {
    do_with_the_reader(box, ctx, word_at(state, column));
    return;
  }
  const std::size_t cursor = state.list_cursor();
  const std::size_t top = cursor - (cursor % journal_reader::list_rows_visible);
  if (state.reader() != journal_reader_mode::listing || row < page_body ||
      row > page_bottom || column < page_left || column > page_right ||
      top + (row - page_body) >= state.seen().size()) {
    return;
  }
  state.move_list_cursor(static_cast<int>(top + (row - page_body)) -
                         static_cast<int>(cursor));
  state.set_bar_focus(false);
  do_with_the_reader(box, ctx, claimable::accept);
}

// ---- A wait ---------------------------------------------------------------

/// The reader is down: the program's screen again.
void give_the_screen_back(machine& box, seam_context& ctx, const block& fixed) {
  ctx.set_scratch(page_is_up, 0);
  ctx.set_scratch(frame_is_drawn, 0);
  fixed.cover(covered_screen, false);
  fixed.put(block_clicked, 0);
  static_cast<void>(ctx.call_program(fixed.segment(), redraw_screen, {}));
  box.automap().note_panel_painted_over();
}

/// Switched off: nothing of the seam's is left on the screen.
void leave(machine& box, seam_context& ctx, const block& fixed) {
  const bool word_is_up =
      ctx.scratch(notes_on_the_line) != 0 && fixed.at_the_partys_bar();
  const bool page_was_up = ctx.scratch(page_is_up) != 0;
  if (word_is_up) {
    blank_the_word(fixed);
  }
  ctx.set_scratch(notes_on_the_line, 0);
  if (page_was_up) {
    box.journal().set_page_from_list(false);
    static_cast<void>(journal_reader::put_away(box.journal()));
  }
  if (page_was_up || (word_is_up && !fixed.covers(covered_screen))) {
    give_the_screen_back(box, ctx, fixed);
  }
}

/// A turn of a wait.
void at_wait(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  if (!fixed.is_known()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  journal_state& state = box.journal();
  if (ctx.stopping()) {
    leave(box, ctx, fixed);
    return;
  }
  if (fixed.byte(block_mode) == mode_title &&
      ctx.scratch(a_game_was_played) != 0) {
    ctx.set_scratch(a_game_was_played, 0);
    state.clear_seen();
    state.forget_citation();
  }
  if (ctx.scratch(page_is_up) != 0) {
    take_the_click(box, ctx, fixed);
    if (!state.reader_open()) {
      give_the_screen_back(box, ctx, fixed);
    } else if (!begin_the_page(box, ctx, fixed)) {
      draw_the_reader(box, ctx, fixed);
    }
    return;
  }
  if (fixed.at_the_partys_bar() && ctx.scratch(line_was_made) == 0 &&
      key_at_hand(box.processor()) == 0) {
    // The line was up before the seam was on. A key no word of it has leaves
    // it, and the program makes it again with the word on it.
    constexpr std::uint16_t key_escape = 0x011B;
    ctx.set_scratch(line_was_made, 1);
    give_a_key(box.processor(), key_escape);
  }
}

/// What each point does, and what the seam then has of the program's: a
/// switch-off waits for the turn that gives it back.
template <seam_handler H>
void and_say_what_it_holds(machine& box, seam_context& ctx) {
  H(box, ctx);
  ctx.hold_for_points(ctx.scratch(page_is_up) != 0 ||
                      ctx.scratch(notes_on_the_line) != 0);
}

}  // namespace

const std::array<seam_point, 5> journal_points{
    {{.module = resident_image,
      .offset = print_message,
      .run = &and_say_what_it_holds<&at_message>},
     {.module = resident_image,
      .offset = bar_ready,
      .run = &and_say_what_it_holds<&at_line_ready>},
     {.module = resident_image,
      .offset = bar_answered,
      .run = &and_say_what_it_holds<&at_line_answered>},
     {.module = resident_image,
      .offset = key_waiting,
      .run = &and_say_what_it_holds<&at_key_waiting>},
     {.module = resident_image,
      .offset = waiting,
      .run = &and_say_what_it_holds<&at_wait>}}};

}  // namespace amberfolio::machine::tithe
