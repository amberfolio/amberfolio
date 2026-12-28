// SPDX-License-Identifier: AGPL-3.0-only
//
// What the two sources of the modern controls on The Dark Queen of Krynn
// share: the seam's own words and the handlers that draw
// (seam_dark_queen_blocks.cpp), for the one table of points.

#pragma once

#include <cstdint>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen_menus.h"  // IWYU pragma: export

namespace amberfolio::machine::dark_queen {

// ---- The routines the two watch -------------------------------------------

inline constexpr std::uint16_t lists_paragraph = 0x0B05;
inline constexpr std::uint16_t text_paragraph = 0x0A62;
/// Cells from a column and a row to a column and a row, made empty.
inline constexpr std::uint16_t clear_cells = 0x09A1;
/// The pixels of a list, moved by some rows, and where the list goes on with
/// the rows that have come into it.
inline constexpr std::uint16_t scroll_paragraph = 0x15A7;
inline constexpr std::uint16_t scroll = 0x0006;
inline constexpr std::uint16_t rows_to_draw = 0x0397;
inline constexpr std::uint16_t roster_paragraph = 0x1F4E;

/// The party list, whole, for a selected member.
inline constexpr std::uint16_t draw_roster = 0x023B;

/// The party menu's list begins at one column and everybody else's at
/// another. The seam moves the menu's names to make room for a number.
inline constexpr std::uint8_t menu_name_column = 1;
inline constexpr std::uint8_t numbered_name_column = 3;
inline constexpr std::uint8_t panel_name_column = 0x11;

/// The colour the program's own paper 8 is on its screen: its lettering
/// has a palette of sixteen, and that one is not the screen's eighth.
inline constexpr std::uint8_t panel_colour = 0x17;
/// The innermost line of the frame round the screen.
inline constexpr std::uint8_t frame_colour = 0x00;

// ---- The seam's own words -------------------------------------------------

/// Whether the party is walking; the member a digit asked for; whether the
/// party menu's list is numbered; the letter the party menu's cursor was
/// last put on; and whether the overhead view was asked to go.
/// `text_entry_scratch` is every program's.
inline constexpr unsigned walking = 0;
inline constexpr unsigned wanted_member = 1;
inline constexpr unsigned numbered = 2;
inline constexpr unsigned menu_letter = 3;
inline constexpr unsigned asked_for_area = 4;
/// A block's margin on the screen, a list's and the party list's: the cell
/// its text begins at, and the text's length, none when it is zero.
inline constexpr unsigned list_margin_cell = 6;
inline constexpr unsigned list_margin_length = 7;
inline constexpr unsigned roster_margin_cell = 8;
inline constexpr unsigned roster_margin_length = 9;
/// The length of a list's margin that a scroll took off, at the cell its row
/// is scrolled to; none when it is zero.
inline constexpr unsigned list_margin_owed = 10;

// ---- What draws (seam_dark_queen_blocks.cpp) ------------------------------

void at_button_text(machine& box, seam_context& ctx);
void at_text(machine& box, seam_context& ctx);
void at_list(machine& box, seam_context& ctx);
void at_clear(machine& box, seam_context& ctx);
void at_scroll(machine& box, seam_context& ctx);
void at_scrolled(machine& box, seam_context& ctx);
void at_roster_drawn(machine& box, seam_context& ctx);

/// The program's party list, drawn again by its own routine, if it is on the
/// screen. The points above do the rest.
void draw_the_party_again(machine& box, seam_context& ctx);

/// The seam is stopping, at a wait: what its blocks left on the screen that
/// the program would not draw over goes. `list` says a list is waiting.
void take_the_blocks_back(machine& box, seam_context& ctx, bool list);

}  // namespace amberfolio::machine::dark_queen
