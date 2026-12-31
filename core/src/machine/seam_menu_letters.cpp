// SPDX-License-Identifier: AGPL-3.0-only
//
// The menu-letters piece of `modern-controls` (seam_modern_controls.cpp): on
// the party menu of Secret of the Silver Blades, Pools of Darkness, Champions
// of Krynn and Death Knights of Krynn, a letter takes its row, and each row's
// letter is drawn as a command bar's key letter is (#706).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// All of it addresses, offsets and key codes. Not one byte of the program
// is reproduced here.
//
// **The party menu is a pick-list.** Thirteen records in the data segment, a
// string and an enable byte each as on the first two programs, and the loop
// copies the enabled ones into a list: a node is a Pascal string, a flag at
// `+0x29` (a heading, which no row of this menu is) and a far pointer to the
// next at `+0x2A`. It hands the list to the program's one list routine, from
// one call, which a training hall reaches too. Whatever the row taken does,
// the loop comes back by drawing the whole screen again.
//
// **The list routine** draws every row, then goes round: the selected row
// drawn lit, a key asked of the menu-bar routine in raw mode over a bar of
// one command, `SELECT`, and the selected row drawn unlit again whatever the
// key was; then it acts on the key. Up and Down step the selection. Return
// comes back as the bar's `S`, and takes the row the selection is on; so does
// a typed `S`. **Any other letter the menu-bar routine drops.** The selection
// is a word behind a far pointer the caller passed.
//
// The rows' first letters do not clash in any state of the menu on any of the
// four: Create, Drop, Modify, Train, Human or Knight, View, Add, Remove,
// Load, Save, Begin, Initialize and Exit.
//
// **A command bar's key letter** is drawn in the bar's bright colour and the
// rest of the word in its plain one. The list has the same two: words of its
// own frame on Secret and Champions, bytes of the data segment on Pools of
// Darkness and Death Knights. It draws a row in the plain and lights one in
// the bright.
//
//
// What the seam does
// ------------------
//
// **Four points**, all in the menu overlay, and each acts only when the list
// was called by the party menu's loop.
//
//   * **The menu-bar routine's key-read call**, where the other pieces read:
//     a letter that begins a row becomes Return in the BIOS ring, and the
//     row is noted. A letter that begins none is the program's.
//   * **The selected row is unlit again, and the key not yet acted on**: the
//     row noted becomes the selection. So the list goes on as if Down had
//     reached the row and Return been pressed there.
//   * **Every row is drawn**: each row's first letter is drawn over in the
//     bright colour, by the program's own string routine.
//   * **One row is drawn unlit**: the same for that row's.
//
// The lit row is one block, key letter and all, as a bar's lit word is on
// these programs.
//
// **If two rows began alike** the letter would be the first one's, and only
// the first is marked, so what is marked is what the letter takes.
//
// **Switched on with the menu up**, a letter works at once and the marks come
// with the menu's next draw: no row is marked while the others are not.
//
// **Switched off with the marks up** (#665), the piece holds the switch-off
// for its own points until the menu is drawn again, a key arrives at it (the
// letters are drawn back in the plain colour first, and the key is the
// program's), or a bar outside the menu reads a key. The menu keeps the game
// mode at zero, on the screens it opens too, and they all lead back to it.
//
//
// The fidelity claim (docs/seams.md §8.5)
// ---------------------------------------
//
// On, the marks are seen as soon as the menu is drawn, so the pair is a
// `contrast` (tests/sessions/README.md).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "program_call.h"
#include "seam_builtin.h"
#include "seam_menu_bar.h"
#include "seam_party_select.h"

namespace amberfolio::machine {
namespace {

using menu_bar::caller;

// --- One program's facts ---------------------------------------------------

/// Where the list routine keeps what the piece reads, above its BP: the list,
/// a far pointer; the first and the last screen row it draws on, and its
/// column, a byte each.
struct list_frame {
  std::uint16_t head;
  std::uint16_t last_row;
  std::uint16_t first_row;
  std::uint16_t column;
};

/// Secret of the Silver Blades', Champions of Krynn's and Gateway to the
/// Savage Frontier's, whose list is handed its colours: the bright, a byte above BP, and the plain.
constexpr list_frame frame_with_colours{
    .head = 0x14, .last_row = 0x18, .first_row = 0x1C, .column = 0x1E};
constexpr std::uint16_t frame_bright = 0x20;
constexpr std::uint16_t frame_plain = 0x22;

/// Pools of Darkness' and Death Knights of Krynn's.
constexpr list_frame frame_without_colours{
    .head = 0x16, .last_row = 0x1A, .first_row = 0x1E, .column = 0x20};

/// The far pointer to the selection, the same on all four.
constexpr std::uint16_t frame_selection = 0x0A;

struct menu_letters_facts {
  const program_profile& profile;

  /// In the profile's `roster_overlay`: the instruction after the party
  /// menu's call into the list routine.
  std::uint16_t menu_return;

  /// In the profile's `menu_overlay`: after the list routine's rows are all
  /// drawn, in the routine that draws them; after one row is drawn unlit, in
  /// the routine that does; and in the list routine, after its call to that
  /// one, before the key is acted on.
  std::uint32_t rows_drawn;
  std::uint32_t row_unlit;
  std::uint32_t key_next;

  list_frame frame;

  /// In the data segment: the row of the list at the top of the screen, a
  /// word; and the plain and the bright colour, a byte each, zero where the
  /// list's frame has them.
  std::uint16_t data_top;
  std::uint16_t data_plain;
  std::uint16_t data_bright;
};

constexpr menu_letters_facts secret_menu_letters{
    .profile = secret_of_the_silver_blades,
    .menu_return = 0x0379,
    .rows_drawn = 0x0F17,
    .row_unlit = 0x1151,
    .key_next = 0x165F,
    .frame = frame_with_colours,
    .data_top = 0x8A5F,
    .data_plain = 0,
    .data_bright = 0};

constexpr menu_letters_facts pools_menu_letters{.profile = pools_of_darkness,
                                                .menu_return = 0x02B5,
                                                .rows_drawn = 0x1890,
                                                .row_unlit = 0x1ABE,
                                                .key_next = 0x20CF,
                                                .frame = frame_without_colours,
                                                .data_top = 0xAAE3,
                                                .data_plain = 0xAB36,
                                                .data_bright = 0xAB38};

constexpr menu_letters_facts champions_menu_letters{
    .profile = champions_of_krynn,
    .menu_return = 0x0369,
    .rows_drawn = 0x0E91,
    .row_unlit = 0x10CB,
    .key_next = 0x15E0,
    .frame = frame_with_colours,
    .data_top = 0x6E0D,
    .data_plain = 0,
    .data_bright = 0};

constexpr menu_letters_facts knights_menu_letters{
    .profile = death_knights_of_krynn,
    .menu_return = 0x02B9,
    .rows_drawn = 0x1670,
    .row_unlit = 0x189E,
    .key_next = 0x1EC3,
    .frame = frame_without_colours,
    .data_top = 0xC0F5,
    .data_plain = 0xC148,
    .data_bright = 0xC14A};

constexpr menu_letters_facts gateway_menu_letters{
    .profile = gateway_to_the_savage_frontier,
    .menu_return = 0x05D0,
    .rows_drawn = 0x199C,
    .row_unlit = 0x1BEA,
    .key_next = 0x2165,
    .frame = frame_with_colours,
    .data_top = 0x858C,
    .data_plain = 0,
    .data_bright = 0};

constexpr menu_letters_facts treasures_menu_letters{
    .profile = treasures_of_the_savage_frontier,
    .menu_return = 0x02C5,
    .rows_drawn = 0x1A4E,
    .row_unlit = 0x1D91,
    .key_next = 0x23C9,
    .frame = frame_without_colours,
    .data_top = 0xA1CA,
    .data_plain = 0xA220,
    .data_bright = 0xA222};

/// The list routine's call into the menu-bar routine, and the party menu's
/// into the list routine.
template <const menu_letters_facts& F>
constexpr std::array<caller, 1> the_list{
    {{.load_segment_at = F.profile.menu_overlay.load_segment_at,
      .return_offset = F.profile.pick_list_bar_return}}};
template <const menu_letters_facts& F>
constexpr std::array<caller, 1> the_party_menu{
    {{.load_segment_at = F.profile.roster_overlay.load_segment_at,
      .return_offset = F.menu_return}}};

// --- The frames ------------------------------------------------------------

/// In the two row routines: the list routine's BP, which each is handed, and
/// the row the second is to draw.
constexpr std::uint16_t row_routine_list = 6;
constexpr std::uint16_t row_routine_row = 8;

// --- The list --------------------------------------------------------------

constexpr std::uint16_t node_heading = 0x29;
constexpr std::uint16_t node_next = 0x2A;

/// The records the longest of these menus has, and so the most rows it can
/// show.
constexpr std::uint8_t max_rows = 14;

/// The game mode while the party menu is up, and the screens it opens.
constexpr std::uint8_t mode_party_menu = 0;

constexpr std::uint16_t key_enter = 0x1C0D;
constexpr std::uint16_t colour_paper = 0;

/// What the piece's guard word holds while a draw of its own is under way:
/// the point comes round again when the draw is done.
constexpr std::uint16_t drawing_every_row = 1;
constexpr std::uint16_t drawing_one_row = 2;

/// The party menu's list, as the routine's frame has it.
struct menu_reading {
  /// Each row's key letter, a capital, or zero for a row without one.
  std::array<std::uint8_t, max_rows> letter{};
  std::uint8_t rows{0};
  std::uint16_t top{0};
  std::uint8_t first_row{0};
  std::uint8_t last_row{0};
  std::uint8_t column{0};
  std::uint8_t plain{0};
  std::uint8_t bright{0};
};

[[nodiscard]] constexpr std::uint8_t upper(std::uint8_t c) noexcept {
  return (c >= 'a' && c <= 'z') ? static_cast<std::uint8_t>(c - 'a' + 'A') : c;
}

[[nodiscard]] constexpr bool is_letter(std::uint8_t c) noexcept {
  return upper(c) >= 'A' && upper(c) <= 'Z';
}

/// Read the list whose routine's frame is at SS:`list`. False when it is not
/// one these facts describe.
template <const menu_letters_facts& F>
[[nodiscard]] bool read_menu(cpu::processor& cpu, std::uint16_t list,
                             menu_reading& out) {
  out = {};
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t ds = regs[cpu::sreg::ds];
  const auto above = [list](std::uint16_t distance) {
    return static_cast<std::uint16_t>(list + distance);
  };
  out.top = cpu.read_word(ds, F.data_top);
  out.first_row = cpu.read_byte(ss, above(F.frame.first_row));
  out.last_row = cpu.read_byte(ss, above(F.frame.last_row));
  out.column = cpu.read_byte(ss, above(F.frame.column));
  if constexpr (F.data_bright != 0) {
    out.plain = cpu.read_byte(ds, F.data_plain);
    out.bright = cpu.read_byte(ds, F.data_bright);
  } else {
    out.plain = cpu.read_byte(ss, above(frame_plain));
    out.bright = cpu.read_byte(ss, above(frame_bright));
  }

  std::uint16_t offset = cpu.read_word(ss, above(F.frame.head));
  std::uint16_t segment = cpu.read_word(ss, above(F.frame.head + 2U));
  while (offset != 0 || segment != 0) {
    if (out.rows == max_rows) {
      return false;
    }
    const auto in_node = [offset](std::uint16_t distance) {
      return static_cast<std::uint16_t>(offset + distance);
    };
    const std::uint8_t letter = upper(cpu.read_byte(segment, in_node(1)));
    const bool has_one =
        cpu.read_byte(segment, offset) != 0 &&
        cpu.read_byte(segment, in_node(node_heading)) == 0 &&
        is_letter(letter) &&
        std::ranges::find(out.letter, letter) == out.letter.end();
    out.letter[out.rows++] = has_one ? letter : std::uint8_t{0};
    const std::uint16_t next = cpu.read_word(segment, in_node(node_next));
    segment = cpu.read_word(segment, in_node(node_next + 2U));
    offset = next;
  }
  return out.rows != 0 && out.top < out.rows && out.first_row <= out.last_row;
}

// --- Drawing ---------------------------------------------------------------

/// Queue the draw of one row's letter in `colour`, through the program's own
/// string routine. True, and nothing queued, for a row without one or off
/// the screen.
template <const menu_letters_facts& F>
[[nodiscard]] bool draw_letter(seam_context& ctx, const menu_reading& menu,
                               std::uint16_t row, std::uint8_t colour) {
  if (row >= menu.rows || menu.letter[row] == 0 || row < menu.top ||
      menu.first_row + (row - menu.top) > menu.last_row) {
    return true;
  }
  const std::array<std::uint8_t, 2> text{1, menu.letter[row]};
  std::uint16_t segment = 0;
  std::uint16_t offset = 0;
  if (!ctx.place_bytes(text, segment, offset)) {
    return false;
  }
  const std::array<std::uint16_t, 6> words{
      menu.column,
      static_cast<std::uint16_t>(menu.first_row + (row - menu.top)),
      colour,
      colour_paper,
      segment,
      offset};
  return call_entry(ctx, F.profile.text_paragraph, F.profile.draw_string_entry,
                    words);
}

/// The same for every row but `lit`, which is `max_rows` for none.
template <const menu_letters_facts& F>
[[nodiscard]] bool draw_letters(seam_context& ctx, const menu_reading& menu,
                                std::uint16_t lit, std::uint8_t colour) {
  for (std::uint16_t row = 0; row < menu.rows; ++row) {
    if (row != lit && !draw_letter<F>(ctx, menu, row, colour)) {
      return false;
    }
  }
  return true;
}

/// Whether the marks are on the screen.
[[nodiscard]] bool marked(const seam_context& ctx) noexcept {
  return (ctx.scratch(modern_controls_held_scratch) & held_by_menu_letters) !=
         0;
}

void set_word(seam_context& ctx, unsigned word, std::uint16_t value) {
  if (ctx.scratch(word) != value) {
    ctx.set_scratch(word, value);
  }
}

/// Whether this is the arrival after the piece's own draw at this point.
[[nodiscard]] bool came_round(seam_context& ctx, std::uint16_t drawing) {
  const bool again = ctx.scratch(menu_letters_drawing_scratch) == drawing;
  set_word(ctx, menu_letters_drawing_scratch, 0);
  return again;
}

// --- The handlers ----------------------------------------------------------

/// The word the selection is in, by the list routine's frame at SS:`list`.
struct selection_word {
  std::uint16_t segment;
  std::uint16_t offset;
};

[[nodiscard]] selection_word selection_of(cpu::processor& cpu,
                                          std::uint16_t list) {
  const std::uint16_t ss = cpu.regs()[cpu::sreg::ss];
  const auto at = static_cast<std::uint16_t>(list + frame_selection);
  return {.segment = cpu.read_word(ss, static_cast<std::uint16_t>(at + 2U)),
          .offset = cpu.read_word(ss, at)};
}

/// The menu-bar routine is about to read the key at the head of the ring.
template <const menu_letters_facts& F>
void at_key_read(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  const std::optional<menu_bar::pending_key> pending =
      menu_bar::next_key(cpu, F.profile);
  if (!pending || box.journal().reader_open()) {
    return;
  }
  const std::uint16_t ds = regs[cpu::sreg::ds];
  const std::uint8_t letter =
      upper(static_cast<std::uint8_t>(pending->key & 0xFFU));
  if (!is_letter(letter) && !marked(ctx)) {
    return;
  }
  if (!party_select::is_the_data_segment(F.profile, ctx, ds) ||
      menu_bar::second_half_is_next(cpu, F.profile, ds)) {
    // The head of the ring is not the key about to be read.
    return;
  }

  // The routine saved its caller's BP first: the list routine's.
  const std::uint16_t list =
      cpu.read_word(regs[cpu::sreg::ss], regs[cpu::reg16::bp]);
  if (!menu_bar::called_from(cpu, ctx, the_list<F>) ||
      !menu_bar::frame_called_from(cpu, ctx, list, the_party_menu<F>)) {
    if (cpu.read_byte(ds, F.profile.data_game_mode) != mode_party_menu) {
      // The party menu, and the marks with it, is gone.
      hold_for_piece(ctx, held_by_menu_letters, false);
    }
    return;
  }

  menu_reading menu;
  if (!read_menu<F>(cpu, list, menu)) {
    hold_for_piece(ctx, held_by_menu_letters, false);
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (ctx.stopping()) {
    if (marked(ctx)) {
      const selection_word selection = selection_of(cpu, list);
      hold_for_piece(ctx, held_by_menu_letters, false);
      if (!draw_letters<F>(ctx, menu,
                           cpu.read_word(selection.segment, selection.offset),
                           menu.plain)) {
        ctx.decline(seam_reason::point_not_recognized);
      }
    }
    return;
  }

  set_word(ctx, menu_letters_row_scratch, 0);
  if (!is_letter(letter)) {
    return;
  }
  for (std::uint8_t row = 0; row < menu.rows; ++row) {
    if (menu.letter[row] == letter) {
      set_word(ctx, menu_letters_row_scratch,
               static_cast<std::uint16_t>(row + 1U));
      menu_bar::answer_key(cpu, F.profile, pending->at, key_enter);
      return;
    }
  }
}

/// The list routine has its key and has drawn the selected row unlit: the
/// row a letter named becomes the selection.
template <const menu_letters_facts& F>
void at_key_next(machine& box, seam_context& ctx) {
  const std::uint16_t noted = ctx.scratch(menu_letters_row_scratch);
  if (noted == 0) {
    return;
  }
  ctx.set_scratch(menu_letters_row_scratch, 0);
  cpu::processor& cpu = box.processor();
  const std::uint16_t list = cpu.regs()[cpu::reg16::bp];
  if (!menu_bar::frame_called_from(cpu, ctx, list, the_party_menu<F>)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const selection_word selection = selection_of(cpu, list);
  cpu.write_word(selection.segment, selection.offset,
                 static_cast<std::uint16_t>(noted - 1U));
}

/// Every row is drawn, none of them lit yet.
template <const menu_letters_facts& F>
void at_rows_drawn(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  if (came_round(ctx, drawing_every_row)) {
    return;
  }
  const std::uint16_t list = cpu.read_word(
      regs[cpu::sreg::ss],
      static_cast<std::uint16_t>(regs[cpu::reg16::bp] + row_routine_list));
  if (!menu_bar::frame_called_from(cpu, ctx, list, the_party_menu<F>)) {
    return;
  }
  // The rows are the program's as they stand.
  hold_for_piece(ctx, held_by_menu_letters, false);
  if (ctx.stopping()) {
    return;
  }
  menu_reading menu;
  if (!read_menu<F>(cpu, list, menu) ||
      !draw_letters<F>(ctx, menu, max_rows, menu.bright)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  set_word(ctx, menu_letters_drawing_scratch, drawing_every_row);
  hold_for_piece(ctx, held_by_menu_letters, true);
}

/// One row is drawn unlit.
template <const menu_letters_facts& F>
void at_row_unlit(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  if (came_round(ctx, drawing_one_row) || !marked(ctx) || ctx.stopping()) {
    return;
  }
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const std::uint16_t list =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + row_routine_list));
  if (!menu_bar::frame_called_from(cpu, ctx, list, the_party_menu<F>)) {
    return;
  }
  const std::uint16_t row =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + row_routine_row));
  menu_reading menu;
  if (!read_menu<F>(cpu, list, menu) || row >= menu.rows ||
      !draw_letter<F>(ctx, menu, row, menu.bright)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (menu.letter[row] != 0) {
    set_word(ctx, menu_letters_drawing_scratch, drawing_one_row);
  }
}

template <const menu_letters_facts& F>
constexpr std::array<seam_point, menu_letters_point_count>
    menu_letters_point_table{{{.module = F.profile.menu_overlay,
                               .offset = F.profile.menu_key_read_call,
                               .run = &at_key_read<F>},
                              {.module = F.profile.menu_overlay,
                               .offset = F.key_next,
                               .run = &at_key_next<F>},
                              {.module = F.profile.menu_overlay,
                               .offset = F.rows_drawn,
                               .run = &at_rows_drawn<F>},
                              {.module = F.profile.menu_overlay,
                               .offset = F.row_unlit,
                               .run = &at_row_unlit<F>}}};

}  // namespace

std::span<const seam_point> secret_menu_letters_points() noexcept {
  return menu_letters_point_table<secret_menu_letters>;
}

std::span<const seam_point> pools_menu_letters_points() noexcept {
  return menu_letters_point_table<pools_menu_letters>;
}

std::span<const seam_point> champions_menu_letters_points() noexcept {
  return menu_letters_point_table<champions_menu_letters>;
}

std::span<const seam_point> knights_menu_letters_points() noexcept {
  return menu_letters_point_table<knights_menu_letters>;
}

std::span<const seam_point> gateway_menu_letters_points() noexcept {
  return menu_letters_point_table<gateway_menu_letters>;
}

std::span<const seam_point> treasures_menu_letters_points() noexcept {
  return menu_letters_point_table<treasures_menu_letters>;
}

}  // namespace amberfolio::machine
