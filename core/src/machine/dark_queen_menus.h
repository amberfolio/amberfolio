// SPDX-License-Identifier: AGPL-3.0-only
//
// How The Dark Queen of Krynn asks a player for a choice: its table of
// items, the two loops that wait at it and what a bar is made of. For the
// seams that are at its menus, seam_dark_queen_controls.cpp, whose header
// tells it whole, and seam_dark_queen_journal.cpp.

#pragma once

#include <cstdint>

namespace amberfolio::machine::dark_queen {

// ---- An item --------------------------------------------------------------

inline constexpr std::uint16_t data_items = 0xDAC7;  // a far pointer
inline constexpr std::uint16_t data_item_count = 0xDAC0;
inline constexpr unsigned most_items = 80;
inline constexpr std::uint16_t item_bytes = 32;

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

// ---- The poll the two loops call ------------------------------------------

inline constexpr std::uint16_t items_paragraph = 0x1AA6;
/// Its first instruction, before anything is drawn; the one after it has
/// read a key, in AX; the one that answers that nothing was chosen; the one
/// that answers with the item in AX; and its return.
inline constexpr std::uint16_t poll = 0x15E3;
inline constexpr std::uint16_t poll_has_a_key = 0x1714;
inline constexpr std::uint16_t poll_chose_nothing = 0x17B0;
inline constexpr std::uint16_t poll_chose = 0x17B3;
inline constexpr std::uint16_t poll_returns = 0x17B8;

/// A key, as the poll has read it: a character, or 100h and a direction,
/// clockwise from 1, which is up and to the right.
inline constexpr std::uint16_t key_return = 0x0D;
inline constexpr std::uint16_t key_escape = 0x1B;
inline constexpr std::uint16_t key_page_up = 0x101;
inline constexpr std::uint16_t key_right = 0x102;
inline constexpr std::uint16_t key_page_down = 0x103;
inline constexpr std::uint16_t key_down = 0x104;
inline constexpr std::uint16_t key_end = 0x105;
inline constexpr std::uint16_t key_left = 0x106;
inline constexpr std::uint16_t key_home = 0x107;
inline constexpr std::uint16_t key_up = 0x108;

// ---- A bar ----------------------------------------------------------------

inline constexpr std::uint16_t bars_paragraph = 0x0BDB;
/// What the poll returns to in the loop that waits at one.
inline constexpr std::uint16_t back_in_bar_loop = 0x10BF;

/// What kind of bar is waiting, a word.
inline constexpr std::uint16_t data_bar_kind = 0x1D0C;
inline constexpr std::uint16_t kind_party = 1;
inline constexpr std::uint16_t kind_directions = 4;  // a fight, the overland
inline constexpr std::uint16_t kind_manual_aim = 5;
inline constexpr std::uint16_t kind_party_menu = 9;
inline constexpr std::uint16_t kind_modify = 0x0A;
inline constexpr std::uint16_t kind_fight_move = 0x0B;

/// The words of a bar, by number: twenty pairs of a number and the letter
/// the program finds for it, the unused ones FFh. A word of the list whose
/// number is in no pair is not on the bar.
inline constexpr std::uint16_t data_words = 0xAF15;
inline constexpr unsigned word_pairs = 20;
inline constexpr std::uint8_t no_word = 0xFF;

/// Lists of words, far pointers to a string: the party's, which the
/// overland's bar has one of, and an aim's.
inline constexpr std::uint16_t data_party_words = 0x3EE2;
inline constexpr std::uint16_t data_aim_words = 0x3EF2;

/// The party's own bar: its first instruction, and its answer, in AL. The
/// words' far pointer is `argument_words` above the stack pointer at the
/// first.
inline constexpr std::uint16_t partys_bar_entry = 0x1AEF;
inline constexpr std::uint16_t partys_bar_answer = 0x1BE1;
inline constexpr std::uint16_t argument_words = 8;

/// One when the answer is a key and not a word's number.
inline constexpr std::uint16_t data_answer_is_a_key = 0xC2F5;

}  // namespace amberfolio::machine::dark_queen
