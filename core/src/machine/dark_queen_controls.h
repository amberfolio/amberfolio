// SPDX-License-Identifier: AGPL-3.0-only
//
// What the two sources of the modern controls on The Dark Queen of Krynn
// share: the item table's facts, which seam_dark_queen_controls.cpp states,
// the seam's own words, and the handlers that draw
// (seam_dark_queen_blocks.cpp), for the one table of points.

#pragma once

#include <cstdint>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"

namespace amberfolio::machine::dark_queen {

// ---- An item --------------------------------------------------------------

inline constexpr std::uint16_t item_text = 0x0C;  // a far pointer
inline constexpr std::uint16_t item_row = 0x10;
inline constexpr std::uint16_t item_column = 0x12;
inline constexpr std::uint16_t item_flags = 0x1C;
inline constexpr std::uint16_t item_key = 0x1D;
inline constexpr std::uint8_t item_unlit = 0x01;
inline constexpr std::uint8_t item_hidden = 0x02;
inline constexpr std::uint8_t item_whole = 0x40;
inline constexpr std::uint8_t item_drawn = 0x80;

/// Whether an item's key is a word's letter: the wait for Return's button
/// has a key that is none.
[[nodiscard]] constexpr bool is_a_words_letter(std::uint8_t key) noexcept {
  return (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9');
}

// ---- The routines the two watch -------------------------------------------

inline constexpr std::uint16_t bars_paragraph = 0x0BDB;
inline constexpr std::uint16_t lists_paragraph = 0x0B05;
inline constexpr std::uint16_t text_paragraph = 0x0A62;
inline constexpr std::uint16_t roster_paragraph = 0x1F4E;

/// The party list, whole, for a selected member.
inline constexpr std::uint16_t draw_roster = 0x023B;

/// Not zero while the party list's place is somebody else's.
inline constexpr std::uint16_t data_no_roster = 0xB256;

/// The party menu's list begins at one column and everybody else's at
/// another. The seam moves the menu's names to make room for a number.
inline constexpr std::uint8_t menu_name_column = 1;
inline constexpr std::uint8_t numbered_name_column = 3;
inline constexpr std::uint8_t panel_name_column = 0x11;

/// The colour the program's own paper 8 is on its screen: its lettering
/// has a palette of sixteen, and that one is not the screen's eighth.
inline constexpr std::uint8_t panel_colour = 0x17;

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

// ---- What draws (seam_dark_queen_blocks.cpp) ------------------------------

void at_button_text(machine& box, seam_context& ctx);
void at_text(machine& box, seam_context& ctx);
void at_list(machine& box, seam_context& ctx);
void at_roster_drawn(machine& box, seam_context& ctx);

/// The program's party list, drawn again by its own routine, if it is on the
/// screen. The points above do the rest.
void draw_the_party_again(machine& box, seam_context& ctx);

/// The seam is stopping, at a wait: what its blocks left on the screen that
/// the program would not draw over goes. `list` says a list is waiting.
void take_the_blocks_back(machine& box, seam_context& ctx, bool list);

}  // namespace amberfolio::machine::dark_queen
