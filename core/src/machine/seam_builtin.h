// SPDX-License-Identifier: AGPL-3.0-only
//
// The seams this build carries, one accessor each, for seam_table.cpp to
// assemble into `all_seams()`.
//
// A source-local header rather than a public one: nothing outside
// core/src/machine has any business naming a built-in seam individually.
// A host sees the table through `all_seams()` and the registry through
// `seam_engine`, and a seam is reached by its id — which is the whole of
// what PLAN.md §5's "individually toggleable" means. Each accessor
// answers a reference to a static with the definition's whole life, so
// the table may hold copies of the definitions (they are spans and views
// over static arrays) without anything dangling.

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/scene.h"
#include "amberfolio/machine/seam.h"

namespace amberfolio::machine {

class machine;

/// PLAN.md §5 item 1, in the form M3 needed (seam_code_wheel.cpp).
[[nodiscard]] const seam_definition& code_wheel_seam() noexcept;

/// PLAN.md §5 item 4, the Encamp (F)ix (seam_encamp_fix.cpp).
[[nodiscard]] const seam_definition& encamp_fix_seam() noexcept;

/// PLAN.md §5 item 3, the automap panel (seam_automap.cpp).
[[nodiscard]] const seam_definition& automap_seam() noexcept;

/// PLAN.md §5 item 2's in-game half, the journal reader (seam_journal.cpp).
[[nodiscard]] const seam_definition& journal_seam() noexcept;

/// PLAN.md §5 item 5, the explored overlay (seam_explored.cpp).
[[nodiscard]] const seam_definition& explored_seam() noexcept;

/// The controls, six pieces in one seam (seam_modern_controls.cpp, #473):
/// the up and down arrows in the pick-lists, Left, Right, Return and Esc at
/// a command bar, a cursor on the main menu, the number row's heroes, a
/// selection as a block, and the line editor's extended keys. Each piece
/// keeps its logic and its facts in a source of its own and hands the
/// registration the points it owns.
[[nodiscard]] const seam_definition& modern_controls_seam() noexcept;

/// `modern-controls`' id, and the one question another seam asks about it:
/// is it on. The journal's reader draws and answers bars of its own, which
/// the program's menu-bar routine never sees, and takes the same keys and
/// colours when this is on (seam_journal.cpp, #471).
inline constexpr std::string_view modern_controls_id = "modern-controls";
[[nodiscard]] bool modern_controls_on(const machine& box) noexcept;

/// Walking that does not wait for the footstep's click
/// (seam_quick_steps.cpp).
[[nodiscard]] const seam_definition& quick_steps_seam() noexcept;

/// A message the program moves on from by itself stays up long enough to
/// read (seam_message_pause.cpp, #531).
[[nodiscard]] const seam_definition& message_pause_seam() noexcept;

/// In a fight the party takes half the damage and its enemies twice it
/// (seam_story_mode.cpp).
[[nodiscard]] const seam_definition& story_mode_seam() noexcept;

/// A fanfare on the Tandy chip when the title comes up (seam_fanfare.cpp,
/// #538).
[[nodiscard]] const seam_definition& fanfare_seam() noexcept;

/// The pieces' points, in the order the registration offers them at an
/// address two of them share: the pick-lists' arrows, the bars' keys, the
/// main menu's cursor, the heroes' numbers, the line editor, the
/// selection's colours (the order the six seams were registered in), and
/// the party bar's move mode last.
/// The counts are what the registration sizes its table from; each source
/// holds a `static_assert` that its own table is that long.
inline constexpr std::size_t list_arrows_point_count = 3;
inline constexpr std::size_t bar_keys_point_count = 1;
inline constexpr std::size_t menu_cursor_point_count = 2;
inline constexpr std::size_t hero_keys_point_count = 5;
inline constexpr std::size_t edit_keys_point_count = 1;
inline constexpr std::size_t select_yellow_point_count = 12;
inline constexpr std::size_t move_mode_point_count = 5;
inline constexpr std::size_t text_entry_point_count = 2;
inline constexpr std::size_t aim_watch_point_count = 5;

/// The party menu's letters (seam_menu_letters.cpp, #706), on the six
/// programs whose party menu is a pick-list: Secret of the Silver Blades,
/// Pools of Darkness, Champions of Krynn, Death Knights of Krynn and the two
/// Savage Frontier games. After the hero keys on each.
inline constexpr std::size_t menu_letters_point_count = 4;
[[nodiscard]] std::span<const seam_point> secret_menu_letters_points() noexcept;
[[nodiscard]] std::span<const seam_point> pools_menu_letters_points() noexcept;
[[nodiscard]] std::span<const seam_point>
champions_menu_letters_points() noexcept;
[[nodiscard]] std::span<const seam_point>
knights_menu_letters_points() noexcept;
[[nodiscard]] std::span<const seam_point>
gateway_menu_letters_points() noexcept;
[[nodiscard]] std::span<const seam_point>
treasures_menu_letters_points() noexcept;

/// Curse of the Azure Bonds' points (#555), for the pieces ported to it:
/// the list arrows, the bar keys, the menu cursor, the hero keys, the edit
/// keys, the selection block, the move mode, text entry and the aim watch,
/// in the order the baseline's are offered in. The list arrows and the
/// selection block have a point each for the character editor's name field,
/// which the baseline's editor has not; the selection block has one row
/// write where the baseline has two: Curse's blitter draws one page. The
/// move mode has one party bar where the baseline has two.
inline constexpr std::size_t curse_list_arrows_point_count = 4;
inline constexpr std::size_t curse_select_yellow_point_count = 12;
inline constexpr std::size_t curse_move_mode_point_count = 3;
inline constexpr std::size_t curse_modern_controls_point_count =
    curse_list_arrows_point_count + bar_keys_point_count +
    menu_cursor_point_count + hero_keys_point_count + edit_keys_point_count +
    curse_select_yellow_point_count + curse_move_mode_point_count +
    text_entry_point_count + aim_watch_point_count;
[[nodiscard]] std::span<const seam_point> curse_list_arrows_points() noexcept;
[[nodiscard]] std::span<const seam_point> curse_bar_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> curse_menu_cursor_points() noexcept;
[[nodiscard]] std::span<const seam_point> curse_hero_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> curse_edit_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> curse_select_yellow_points() noexcept;
[[nodiscard]] std::span<const seam_point> curse_move_mode_points() noexcept;
[[nodiscard]] std::span<const seam_point> curse_text_entry_points() noexcept;
[[nodiscard]] std::span<const seam_point> curse_aim_watch_points() noexcept;

/// Secret of the Silver Blades' (#609): the hero keys, at the party menu's
/// member picker, with three points more than the baseline's in the routine
/// that draws one member's row again; the selection block, with Curse's
/// twelve and the selected member's arm in that same routine; and the two
/// pieces that only observe, which the host reads rest on.
inline constexpr std::size_t secret_hero_keys_point_count = 8;
inline constexpr std::size_t secret_select_yellow_point_count = 13;
inline constexpr std::size_t secret_modern_controls_point_count =
    secret_hero_keys_point_count + menu_letters_point_count +
    secret_select_yellow_point_count + text_entry_point_count +
    aim_watch_point_count;
[[nodiscard]] std::span<const seam_point> secret_hero_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point>
secret_select_yellow_points() noexcept;
[[nodiscard]] std::span<const seam_point> secret_text_entry_points() noexcept;
[[nodiscard]] std::span<const seam_point> secret_aim_watch_points() noexcept;

/// Pools of Darkness': Home and End at its lists and party bars, Escape at a
/// Yes/No question, the hero keys at the party menu's member picker as on
/// Secret, the line editor, and the selection block, whose points are
/// Secret's with one a cell for the row write's and the second fill's; and
/// the two pieces that only observe.
inline constexpr std::size_t pools_list_arrows_point_count = 1;
inline constexpr std::size_t pools_hero_keys_point_count = 6;
inline constexpr std::size_t pools_select_yellow_point_count = 14;
inline constexpr std::size_t pools_modern_controls_point_count =
    pools_list_arrows_point_count + bar_keys_point_count +
    pools_hero_keys_point_count + menu_letters_point_count +
    edit_keys_point_count + pools_select_yellow_point_count +
    text_entry_point_count + aim_watch_point_count;
[[nodiscard]] std::span<const seam_point> pools_list_arrows_points() noexcept;
[[nodiscard]] std::span<const seam_point> pools_bar_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> pools_hero_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> pools_edit_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> pools_select_yellow_points() noexcept;
[[nodiscard]] std::span<const seam_point> pools_text_entry_points() noexcept;
[[nodiscard]] std::span<const seam_point> pools_aim_watch_points() noexcept;

/// Champions of Krynn's: Home and End and Escape as on Pools of Darkness,
/// then Secret's four pieces, the hero keys with the baseline's five points
/// and the selection block with Curse's twelve, since the program has no
/// routine that draws one member's row again.
inline constexpr std::size_t champions_list_arrows_point_count = 1;
inline constexpr std::size_t champions_select_yellow_point_count = 12;
inline constexpr std::size_t champions_modern_controls_point_count =
    champions_list_arrows_point_count + bar_keys_point_count +
    hero_keys_point_count + menu_letters_point_count +
    champions_select_yellow_point_count + text_entry_point_count +
    aim_watch_point_count;
[[nodiscard]] std::span<const seam_point>
champions_list_arrows_points() noexcept;
[[nodiscard]] std::span<const seam_point> champions_bar_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> champions_hero_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point>
champions_select_yellow_points() noexcept;
[[nodiscard]] std::span<const seam_point>
champions_text_entry_points() noexcept;
[[nodiscard]] std::span<const seam_point> champions_aim_watch_points() noexcept;

/// Death Knights of Krynn's: Pools of Darkness' without the line editor,
/// whose arrows type nothing here, and with Secret of the Silver Blades'
/// selection block.
inline constexpr std::size_t knights_select_yellow_point_count = 13;
inline constexpr std::size_t knights_modern_controls_point_count =
    pools_list_arrows_point_count + bar_keys_point_count +
    pools_hero_keys_point_count + menu_letters_point_count +
    knights_select_yellow_point_count + text_entry_point_count +
    aim_watch_point_count;
[[nodiscard]] std::span<const seam_point> knights_list_arrows_points() noexcept;
[[nodiscard]] std::span<const seam_point> knights_bar_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> knights_hero_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point>
knights_select_yellow_points() noexcept;
[[nodiscard]] std::span<const seam_point> knights_text_entry_points() noexcept;
[[nodiscard]] std::span<const seam_point> knights_aim_watch_points() noexcept;

/// Gateway to the Savage Frontier's: Champions of Krynn's pieces, the hero
/// keys with Secret of the Silver Blades' eight points and the selection
/// block with Pools of Darkness' without its second fill.
inline constexpr std::size_t gateway_select_yellow_point_count = 13;
inline constexpr std::size_t gateway_modern_controls_point_count =
    pools_list_arrows_point_count + bar_keys_point_count +
    secret_hero_keys_point_count + menu_letters_point_count +
    gateway_select_yellow_point_count + text_entry_point_count +
    aim_watch_point_count;
[[nodiscard]] std::span<const seam_point> gateway_list_arrows_points() noexcept;
[[nodiscard]] std::span<const seam_point> gateway_bar_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> gateway_hero_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point>
gateway_select_yellow_points() noexcept;
[[nodiscard]] std::span<const seam_point> gateway_text_entry_points() noexcept;
[[nodiscard]] std::span<const seam_point> gateway_aim_watch_points() noexcept;

/// Treasures of the Savage Frontier's: Pools of Darkness', with a selection
/// block of its own kind: its letters are pictures.
inline constexpr std::size_t treasures_select_yellow_point_count = 16;
inline constexpr std::size_t treasures_modern_controls_point_count =
    pools_list_arrows_point_count + bar_keys_point_count +
    pools_hero_keys_point_count + menu_letters_point_count +
    edit_keys_point_count + treasures_select_yellow_point_count +
    text_entry_point_count + aim_watch_point_count;
[[nodiscard]] std::span<const seam_point>
treasures_list_arrows_points() noexcept;
[[nodiscard]] std::span<const seam_point> treasures_bar_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> treasures_hero_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point> treasures_edit_keys_points() noexcept;
[[nodiscard]] std::span<const seam_point>
treasures_select_yellow_points() noexcept;
[[nodiscard]] std::span<const seam_point>
treasures_text_entry_points() noexcept;
[[nodiscard]] std::span<const seam_point> treasures_aim_watch_points() noexcept;

/// The seam's own word `text-entry` notes the line editor in: one while the
/// program is inside it. `move-mode` holds words 0 to 4.
inline constexpr unsigned text_entry_scratch = 5;

/// The seam's own words `aim-watch` notes the aim bar in: which way it is
/// aiming (a `scene_aim_mode`, none while it is not waiting for a key), the
/// stack segment and BP of the routine that waits, and two flags it
/// decided before the wait (`aim_offered`, `aim_range_shown`).
inline constexpr unsigned aim_mode_scratch = 6;
inline constexpr unsigned aim_segment_scratch = 7;
inline constexpr unsigned aim_frame_scratch = 8;
inline constexpr unsigned aim_flags_scratch = 9;
inline constexpr std::uint16_t aim_offered = 1;
inline constexpr std::uint16_t aim_range_shown = 2;

/// The seam's own word `hero-keys` notes in that the roster has been drawn
/// whole, heading first, at the main menu's column since the seam came on:
/// one from then, and the rows are numbered only while it is (#656). A
/// fresh enable starts it at zero, as it does every word.
inline constexpr unsigned hero_keys_numbered_scratch = 10;

/// The seam's own word in which the pieces say what they hold that only a
/// point of theirs can give back (`seam_context::hold_for_points`, #665),
/// one bit a piece: `menu-cursor` its cursor's row on the main menu,
/// `hero-keys` the numbered roster on Secret of the Silver Blades' party
/// menu, `menu-letters` the party menu's marked letters. Switched off while any bit is set, the seam stays on, stopping,
/// until the pieces holding have given back and cleared theirs.
inline constexpr unsigned modern_controls_held_scratch = 11;
inline constexpr std::uint16_t held_by_menu_cursor = 1;
inline constexpr std::uint16_t held_by_hero_keys = 2;
inline constexpr std::uint16_t held_by_menu_letters = 4;

/// The seam's own words `menu-letters` keeps: the row a letter named, plus
/// one, from the key's read until the list acts on it; and which of its two
/// draws is under way, so the point it was made at knows it has come round.
inline constexpr unsigned menu_letters_row_scratch = 12;
inline constexpr unsigned menu_letters_drawing_scratch = 13;

/// `message-pause`, and its own two words in which it notes the moment the
/// line it is holding up may go, low word first (machine/attention.h,
/// #695). A moment and not a flag, so that a wait the program leaves some
/// other way ends in time all the same; zero once a key has ended one. The
/// words before these are each of the seam's two files' own.
inline constexpr std::string_view message_pause_id = "message-pause";
inline constexpr unsigned message_hold_scratch = 10;

/// A moment as those words keep it: a unit of 256 ticks, a fifth of a
/// millisecond, which two words hold ten days of.
[[nodiscard]] constexpr std::uint32_t message_hold_stamp(ticks at) noexcept {
  return static_cast<std::uint32_t>(at >> 8U);
}

/// A line is held up for `milliseconds` from now; none is.
void note_message_hold(const machine& box, seam_context& ctx,
                       std::uint16_t milliseconds);
void message_hold_ends(seam_context& ctx);

/// Set or clear one piece's bit in that word and tell the engine whether
/// the seam holds anything now (seam_modern_controls.cpp).
void hold_for_piece(seam_context& ctx, std::uint16_t piece, bool holding);

/// The up and down arrows in the pick-lists, and the selected party member
/// at the bars where Home and End step it (seam_list_arrows.cpp, #423).
[[nodiscard]] std::span<const seam_point> list_arrows_points() noexcept;

/// Left and Right step a command bar's highlight, Enter takes it, and Esc
/// answers No at a Yes/No question (seam_bar_keys.cpp, #425, #438).
[[nodiscard]] std::span<const seam_point> bar_keys_points() noexcept;

/// Up and Down move a cursor over the main menu, and Return takes it
/// (seam_menu_cursor.cpp, #434).
[[nodiscard]] std::span<const seam_point> menu_cursor_points() noexcept;

/// The number row's 1 to 8 select a party member, and the party list shows
/// each member's number (seam_hero_keys.cpp, #439).
[[nodiscard]] std::span<const seam_point> hero_keys_points() noexcept;

/// An extended key never types a letter in the line editor
/// (seam_edit_keys.cpp, #455).
[[nodiscard]] std::span<const seam_point> edit_keys_points() noexcept;

/// Every selection the player can move as a block in the program's
/// selection colour (yellow on the baseline, white on Curse), a command's
/// key letter as a white one (seam_select_yellow.cpp, #453, #483).
[[nodiscard]] std::span<const seam_point> select_yellow_points() noexcept;

/// Every margin pixel `select-yellow` painted beside a block and still holds,
/// on both pages, put back to black, and the margins' bookkeeping dropped:
/// what `modern-controls` owes when it is switched off with a block on the
/// screen (seam_select_yellow.cpp, #655).
void take_back_selection_margins(machine& box);

/// The mark a seam sets in the high half of the colour word it hands the
/// program's string routine when what it draws is a selection: the main
/// menu's cursor row, the journal's listing row and its bar's lit word. The
/// routine reads the low byte, and `select-yellow` draws a marked string
/// as a block (#483).
inline constexpr std::uint16_t selection_mark = 0x8000;

/// On the party's own bar, walking is a mode: `Move` starts it, `Exit` ends
/// it, and between the two Left and Right step the bar (seam_move_mode.cpp,
/// #479). Last at the key read, so every other piece has passed first.
[[nodiscard]] std::span<const seam_point> move_mode_points() noexcept;

/// The line editor's entry and return, noted so a host can tell when the
/// program is reading a line of text (seam_text_entry.cpp, #504). Its
/// points are at addresses no other piece has.
[[nodiscard]] std::span<const seam_point> text_entry_points() noexcept;

/// The combat aim bar's two key waits, noted so the scene can say where the
/// cursor is (seam_aim_watch.cpp, #523). After `text-entry`: its points are
/// at addresses no other piece has.
[[nodiscard]] std::span<const seam_point> aim_watch_points() noexcept;

/// The aim bar as `aim-watch` last noted it, into `out`; false, and `out`
/// untouched, while `modern-controls` is off, which is "nothing is
/// watching" and not "not aiming".
[[nodiscard]] bool aim_watch_now(const machine& box,
                                 scene_aim_frame& out) noexcept;

/// The two seams about the picture (seam_view.cpp, presentation.h): the 3D
/// view drawn smoothly into the whole of its panel (#718), and the 16:9
/// picture (#719). They have no points.
inline constexpr std::string_view smooth_view_id = "smooth-view";
inline constexpr std::string_view widescreen_id = "widescreen";
[[nodiscard]] const seam_definition& smooth_view_seam() noexcept;
[[nodiscard]] const seam_definition& widescreen_seam() noexcept;

/// A character the roster names and the save directory does not hold is
/// left off the Add list (seam_roster_fix.cpp). A built-in fix, not a
/// listed seam: `built_in_fixes()`, not `all_seams()`.
[[nodiscard]] const seam_definition& roster_fix_seam() noexcept;

/// The sound driver never hooks the timer over its own hook, which a click
/// quick steps did not wait for leaves it about to do (seam_timer_fix.cpp).
/// A built-in fix, like the roster's.
[[nodiscard]] const seam_definition& timer_fix_seam() noexcept;

/// PLAN.md §5 item 6, the debug cheats (seam_cheats.cpp).
[[nodiscard]] const seam_definition& cheat_invulnerable_seam() noexcept;
[[nodiscard]] const seam_definition& cheat_kill_all_seam() noexcept;
[[nodiscard]] const seam_definition& cheat_wound_party_seam() noexcept;

/// The text faces, alternatives in one group (seam_font.cpp, text_face.h).
[[nodiscard]] const seam_definition& font_sans_seam() noexcept;
[[nodiscard]] const seam_definition& font_chisel_seam() noexcept;

}  // namespace amberfolio::machine
