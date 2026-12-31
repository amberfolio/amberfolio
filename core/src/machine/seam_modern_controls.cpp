// SPDX-License-Identifier: AGPL-3.0-only
//
// The modern-controls seam: the keys and the colours a player of a later
// game expects, in one seam to switch on (#473).
//
// It is ten pieces, each in a source of its own that holds the facts it
// rests on and the handlers that act on them, and each handing this file
// the points it owns:
//
//   * `list-arrows` (seam_list_arrows.cpp): the up and down arrows step the
//     pick-lists and the selected party member, as Home and End do.
//   * `bar-keys` (seam_bar_keys.cpp): Left and Right step a command bar's
//     highlight, Enter takes it, and Esc answers No at a Yes/No question.
//   * `menu-cursor` (seam_menu_cursor.cpp): a cursor on the main menu,
//     moved by Up and Down and taken by Return.
//   * `hero-keys` (seam_hero_keys.cpp): at the main menu, the number row's
//     1 to 8 select a party member, and the party list shows each member's
//     number.
//   * `menu-letters` (seam_menu_letters.cpp): on the later programs, whose
//     party menu is a pick-list, a letter takes its row there and is drawn
//     as a bar's key letter (#706).
//   * `edit-keys` (seam_edit_keys.cpp): an extended key never types a letter
//     in the line editor.
//   * `select-yellow` (seam_select_yellow.cpp): a selection the player can
//     move is a block, yellow on the baseline and white on Curse, the colour
//     of that program's own highlight, and a command's key letter a white
//     one.
//   * `move-mode` (seam_move_mode.cpp): on the party's own bar, walking is
//     a mode that `Move` starts and `Exit` ends, so Left and Right step the
//     bar; `Area` is gone, the automap being the overhead view (#479).
//   * `text-entry` (seam_text_entry.cpp): notes when the program is inside
//     its line editor, so a host can put a keyboard up (#504). It draws
//     and changes nothing.
//   * `aim-watch` (seam_aim_watch.cpp): notes where the combat aim bar
//     keeps its frame while it waits for a key, so the scene can say where
//     the cursor is (#523). It draws and changes nothing either.
//
// They were six seams until #473 and are one definition now, because they
// are one thing to a player: a set of controls that is either the game's
// own or this one. What the merge did and did not change:
//
//   * **The points are the union of the six, in the order the six were
//     registered in** (list-arrows, bar-keys, menu-cursor, hero-keys,
//     edit-keys, select-yellow), and `move-mode`'s after them. Five pieces
//     have a point at the same instruction (the menu-bar routine's key
//     read, overlay 25 `0x0572`), and the engine offers an address's points
//     in table order, so the order is behaviour and is kept: `move-mode`
//     rewrites the party bar's keys after the others have passed on them.
//     `text-entry`'s come next, at two addresses no other piece has, and
//     `aim-watch`'s last, at five more.
//   * **The binary is the one the six already named**, the baseline
//     edition (edition.h), and Curse of the Azure Bonds for the eight
//     pieces ported to it (#555): all of them, with points of their own
//     in the definition's `programs`. On Secret of the Silver Blades it
//     is `hero-keys`, at the party menu's member picker, `menu-letters`,
//     `select-yellow` and the two pieces that observe, `text-entry` and `aim-watch` (#609).
//     Every piece's addresses are facts about the program they name, and a
//     seam is unavailable against any other.
//   * **A piece no longer asks whether another is on.** `menu-cursor` took
//     its colours from `select-yellow` and the journal reader asked about
//     `bar-keys` and `select-yellow`; the first asked a question whose
//     answer is now always yes, and the second asks `modern_controls_on()`.
//   * **Off is the plain machine, and on is every piece.** There is no setting
//     in between, so no piece's handlers are reached with another's off.
//     Switched off with a selection block on the screen, the seam's stop
//     takes back the margin `select-yellow` painted beside it, which the
//     program never draws over (#655); the block's own cells are the
//     program's, and go at its next draw of them. Three things the program
//     never draws over by itself, the main menu's cursor row, the party
//     menu's marked letters and Secret of the Silver Blades' numbered
//     party list, only the program's own
//     routines can put back, so while either is up the pieces that drew it
//     hold the switch-off for their own points (`hold_for_piece`, a bit
//     each in the seam's word 11): the seam stays on, stopping, and its
//     next key at that screen has the program draw it again before the
//     key is read (#665). While stopping no piece starts anything new.
//
// The one thing a merged seam cannot be is *idle*: four of the pieces draw
// as soon as what they draw is on the screen (the menu's cursor, its
// letters, the roster's numbers, a highlight's block), so a run with the seam on differs
// from the run with it off at the first main menu. The session library's
// pair for it is a `contrast`, as the faces' are (tests/sessions/README.md).

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "seam_builtin.h"
#include "seam_dark_queen.h"

namespace amberfolio::machine {
namespace {

/// The programs this seam's facts are about (program_profile.h): the
/// baseline edition, every piece; Curse of the Azure Bonds, the pieces
/// ported to it (#555); Secret of the Silver Blades, the hero keys, the
/// selection block and the two that observe (#609); Pools of Darkness,
/// those and what its own keys leave to do; Champions of Krynn, the same
/// but the edit keys; Death Knights of Krynn, the same; The Dark Queen of
/// Krynn, whose menus are of another kind and are one source of their own
/// (seam_dark_queen_controls.cpp); Gateway to the Savage Frontier, Champions
/// of Krynn's; and Treasures of the Savage Frontier, Pools of Darkness'. The
/// seam is available on these and on no other binary.
constexpr auto modern_controls_binaries =
    dark_queen::and_this_program(fingerprints_of(std::array{
        &pool_of_radiance, &curse_of_the_azure_bonds,
        &secret_of_the_silver_blades, &pools_of_darkness, &champions_of_krynn,
        &death_knights_of_krynn, &gateway_to_the_savage_frontier,
        &treasures_of_the_savage_frontier}));

constexpr std::size_t point_total =
    list_arrows_point_count + bar_keys_point_count + menu_cursor_point_count +
    hero_keys_point_count + edit_keys_point_count + select_yellow_point_count +
    move_mode_point_count + text_entry_point_count + aim_watch_point_count;

/// The pieces' points, one after another in the order seam_builtin.h gives.
struct point_table {
  std::array<seam_point, point_total> point{};

  point_table() {
    std::size_t next = 0;
    for (const std::span<const seam_point> piece :
         {list_arrows_points(), bar_keys_points(), menu_cursor_points(),
          hero_keys_points(), edit_keys_points(), select_yellow_points(),
          move_mode_points(), text_entry_points(), aim_watch_points()}) {
      for (const seam_point& each : piece) {
        point[next++] = each;
      }
    }
  }
};

/// Curse's: the pieces ported to it, in the same order.
struct curse_point_table {
  std::array<seam_point, curse_modern_controls_point_count> point{};

  curse_point_table() {
    std::size_t next = 0;
    for (const std::span<const seam_point> piece :
         {curse_list_arrows_points(), curse_bar_keys_points(),
          curse_menu_cursor_points(), curse_hero_keys_points(),
          curse_edit_keys_points(), curse_select_yellow_points(),
          curse_move_mode_points(), curse_text_entry_points(),
          curse_aim_watch_points()}) {
      for (const seam_point& each : piece) {
        point[next++] = each;
      }
    }
  }
};

/// Secret's: the hero keys, the menu letters, the selection block and the two pieces that
/// observe, in the same order.
struct secret_point_table {
  std::array<seam_point, secret_modern_controls_point_count> point{};

  secret_point_table() {
    std::size_t next = 0;
    for (const std::span<const seam_point> piece :
         {secret_hero_keys_points(), secret_menu_letters_points(),
          secret_select_yellow_points(), secret_text_entry_points(),
          secret_aim_watch_points()}) {
      for (const seam_point& each : piece) {
        point[next++] = each;
      }
    }
  }
};

/// Pools of Darkness', in the same order.
struct pools_point_table {
  std::array<seam_point, pools_modern_controls_point_count> point{};

  pools_point_table() {
    std::size_t next = 0;
    for (const std::span<const seam_point> piece :
         {pools_list_arrows_points(), pools_bar_keys_points(),
          pools_hero_keys_points(), pools_menu_letters_points(),
          pools_edit_keys_points(), pools_select_yellow_points(),
          pools_text_entry_points(), pools_aim_watch_points()}) {
      for (const seam_point& each : piece) {
        point[next++] = each;
      }
    }
  }
};

/// Champions of Krynn's, in the same order.
struct champions_point_table {
  std::array<seam_point, champions_modern_controls_point_count> point{};

  champions_point_table() {
    std::size_t next = 0;
    for (const std::span<const seam_point> piece :
         {champions_list_arrows_points(), champions_bar_keys_points(),
          champions_hero_keys_points(), champions_menu_letters_points(),
          champions_select_yellow_points(), champions_text_entry_points(),
          champions_aim_watch_points()}) {
      for (const seam_point& each : piece) {
        point[next++] = each;
      }
    }
  }
};

/// Death Knights of Krynn's, in the same order.
struct knights_point_table {
  std::array<seam_point, knights_modern_controls_point_count> point{};

  knights_point_table() {
    std::size_t next = 0;
    for (const std::span<const seam_point> piece :
         {knights_list_arrows_points(), knights_bar_keys_points(),
          knights_hero_keys_points(), knights_menu_letters_points(),
          knights_select_yellow_points(), knights_text_entry_points(),
          knights_aim_watch_points()}) {
      for (const seam_point& each : piece) {
        point[next++] = each;
      }
    }
  }
};

/// Gateway to the Savage Frontier's, in the same order.
struct gateway_point_table {
  std::array<seam_point, gateway_modern_controls_point_count> point{};

  gateway_point_table() {
    std::size_t next = 0;
    for (const std::span<const seam_point> piece :
         {gateway_list_arrows_points(), gateway_bar_keys_points(),
          gateway_hero_keys_points(), gateway_menu_letters_points(),
          gateway_select_yellow_points(), gateway_text_entry_points(),
          gateway_aim_watch_points()}) {
      for (const seam_point& each : piece) {
        point[next++] = each;
      }
    }
  }
};

/// Treasures of the Savage Frontier's, in the same order.
struct treasures_point_table {
  std::array<seam_point, treasures_modern_controls_point_count> point{};

  treasures_point_table() {
    std::size_t next = 0;
    for (const std::span<const seam_point> piece :
         {treasures_list_arrows_points(), treasures_bar_keys_points(),
          treasures_hero_keys_points(), treasures_menu_letters_points(),
          treasures_edit_keys_points(), treasures_select_yellow_points(),
          treasures_text_entry_points(), treasures_aim_watch_points()}) {
      for (const seam_point& each : piece) {
        point[next++] = each;
      }
    }
  }
};

/// Switched off with a selection block on the screen (#655): the margin the
/// selection block painted beside it goes, which the program would never
/// draw over (seam.h's "A point at a moment", the stop; `select-yellow`
/// says it holds one through `seam_context::hold`).
void switched_off(machine& box, seam_context& /*ctx*/) {
  take_back_selection_margins(box);
}

}  // namespace

void hold_for_piece(seam_context& ctx, std::uint16_t piece, bool holding) {
  const std::uint16_t was = ctx.scratch(modern_controls_held_scratch);
  const auto now =
      static_cast<std::uint16_t>(holding ? (was | piece) : (was & ~piece));
  if (now != was) {
    ctx.set_scratch(modern_controls_held_scratch, now);
  }
  ctx.hold_for_points(now != 0);
}

const seam_definition& modern_controls_seam() noexcept {
  // Built on first use, as `all_seams()` is: the pieces' arrays are
  // constants of their own files and are not ordered against this one's
  // statics.
  static const point_table points;
  static const curse_point_table curse_points;
  static const secret_point_table secret_points;
  static const pools_point_table pools_points;
  static const champions_point_table champions_points;
  static const knights_point_table knights_points;
  static const gateway_point_table gateway_points;
  static const treasures_point_table treasures_points;
  static const std::array<seam_program_points, 8> programs{
      {{.fingerprint = curse_of_the_azure_bonds.fingerprint,
        .points = curse_points.point},
       {.fingerprint = secret_of_the_silver_blades.fingerprint,
        .points = secret_points.point},
       {.fingerprint = pools_of_darkness.fingerprint,
        .points = pools_points.point},
       {.fingerprint = champions_of_krynn.fingerprint,
        .points = champions_points.point},
       {.fingerprint = death_knights_of_krynn.fingerprint,
        .points = knights_points.point},
       {.fingerprint = gateway_to_the_savage_frontier.fingerprint,
        .points = gateway_points.point},
       {.fingerprint = treasures_of_the_savage_frontier.fingerprint,
        .points = treasures_points.point},
       {.fingerprint = dark_queen::fingerprint,
        .points = dark_queen::controls_points}}};
  static const seam_definition definition{
      .id = modern_controls_id,
      .about =
          "arrows, Enter and Esc work at the game's lists, bars and menus, "
          "walking is a mode the party's bar starts and ends, the main menu "
          "has a cursor, and a selection is a block (yellow; on every game "
          "after Pool of Radiance white, their own highlight)",
      .fingerprints = modern_controls_binaries,
      .points = points.point,
      .programs = programs,
      .stop = &switched_off,
      .schema = seam_schema_version};
  return definition;
}

bool modern_controls_on(const machine& box) noexcept {
  return box.seams().status(modern_controls_id).state == seam_state::on;
}

}  // namespace amberfolio::machine
