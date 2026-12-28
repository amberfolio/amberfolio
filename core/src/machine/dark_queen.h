// SPDX-License-Identifier: AGPL-3.0-only
//
// The Dark Queen of Krynn, as its seams and the reads of its screen see it.
//
// The other programs of this tree are one engine and share a
// `program_profile` (program_profile.h). This one is another program: C and
// not Pascal, linked with overlays that never move, drawn on a page of a
// VGA in Mode X and then shown. So its facts are a namespace of constants
// and not a row of that table, and its handlers are files of their own,
// `seam_dark_queen_*.cpp`.
//
//
// How the program is laid out (addresses are paragraphs and offsets from
// the image segment)
// ---------------------------------------------------------------------
//
// **DS is `dgroup_paragraph`, and SS is the same segment**, throughout.
// Every routine is far and cleans nothing: at its first instruction SS:SP
// is the far return and SS:SP+4 the first argument, the last having been
// pushed first. A string ends in a zero.
//
// **Twelve overlay sections**, each with one place, read whole in one read
// into it and written over by any other section that overlaps it. The
// manager's table (`section_table`, a row of eighteen bytes each) keeps a
// byte of flags seven bytes into the row, whose bit 1 says the section is
// loaded, so a point in one is qualified by that (`seam_module::
// loaded_flag_at`). The section that fights and the one that runs scripts
// share their place: no script code is in memory in a fight.
//
// **A call into a section from outside goes through a stub that swaps the
// caller's return address for one of its own**, so a frame in a section
// may not name its caller. Calls into the resident image do.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"

namespace amberfolio::machine::dark_queen {

/// DQK.EXE of version 1.1, the one both stores sell.
inline constexpr std::string_view fingerprint =
    "6b0a9ac5c873997087f1f3f626334a71092fe7c8d1e92ce7f72869a59931f837";

/// `others` and this program, for a seam's `fingerprints` (seam.h).
template <std::size_t N>
[[nodiscard]] constexpr std::array<std::string_view, N + 1> and_this_program(
    const std::array<std::string_view, N>& others) noexcept {
  std::array<std::string_view, N + 1> out{};
  for (std::size_t i = 0; i < N; ++i) {
    out[i] = others[i];
  }
  out[N] = fingerprint;
  return out;
}

inline constexpr std::uint16_t dgroup_paragraph = 0x322E;

// ---- The sections ---------------------------------------------------------

inline constexpr std::uint32_t section_table = 0x1E5AF;
inline constexpr std::uint32_t section_row_bytes = 18;
inline constexpr std::uint32_t section_flags_at = 7;
inline constexpr std::uint8_t section_loaded = 0x02;

[[nodiscard]] constexpr seam_module section(unsigned number,
                                            std::uint16_t paragraph,
                                            std::uint32_t file_offset,
                                            std::uint32_t length,
                                            std::string_view digest) noexcept {
  return {.file = "DQK.EXE",
          .file_offset = file_offset,
          .length = length,
          .digest = digest,
          .loaded_flag_at =
              section_table + (number * section_row_bytes) + section_flags_at,
          .loaded_flag_bits = section_loaded,
          .linked_paragraph = paragraph};
}

/// A fight: its loop, its bars, blows, aiming and the field.
inline constexpr seam_module combat =
    section(0, 0x1F4E, 0x22400, 0x9820,
            "518b4b3be2c841f3b17b7a6ff476d7329231f1182c60b5d6da3d26a8ed642a6f");
/// The program's main loop, the roster's panel, the script interpreter, the
/// saved games, the small pictures and the line editor.
inline constexpr seam_module interpreter =
    section(3, 0x1F4E, 0x30ED0, 0x6560,
            "1f873e4d80cef3787b8f96d976d2681a2a529f69323afb0a07e95cc55a72d8ef");
/// The titles and the question the program starts with.
inline constexpr seam_module start =
    section(4, 0x25A4, 0x37910, 0x26D0,
            "48b9aac1e23f5f80a861dd80181950858e3c6be6f196de3a32d1687d8935fb54");
/// Making a character.
inline constexpr seam_module creation =
    section(5, 0x25A4, 0x3A4C0, 0x58B0,
            "8a087b2fce2d05beb7118a88e1df3975a2b5a389ce4c39ba6e0615508c54c5b0");
/// The script's larger commands, the party's bar, and a step.
inline constexpr seam_module adventure =
    section(6, 0x25A4, 0x402C0, 0x4000,
            "c4702cc36eb3b5a6ef5b5f39231b977f4570c5c7f7cc232c7f3d46bd28c4f6b8");
/// The camp and the party menu.
inline constexpr seam_module camp =
    section(7, 0x25A4, 0x447B0, 0x4490,
            "5c2a2fbdfc2b736ba9dee3e43dbb4e0329cd8d1fbd8075183310aef02d0a2414");
/// After a fight, shops, temples and vaults.
inline constexpr seam_module town =
    section(8, 0x25A4, 0x491F0, 0x42B0,
            "29ab9b9d176899d89a62baa61e92541cd2f2b5621829465ae5bedbf2a86ba932");
/// The character sheet and its items, the first-person view, the area view.
inline constexpr seam_module sheet =
    section(11, 0x2B3A, 0x5CBB0, 0x6080,
            "12a555b421ade260a181242127b4be05091105dd45a45b96d98ecd1154160989");

/// The offset of `paragraph`:`offset` from the first paragraph of `module`,
/// for a point: this tree's listing of the program is by paragraph.
[[nodiscard]] constexpr std::uint32_t at(const seam_module& module,
                                         std::uint16_t paragraph,
                                         std::uint16_t offset) noexcept {
  return ((std::uint32_t{paragraph} - module.linked_paragraph) << 4U) + offset;
}

/// The same in the resident image.
[[nodiscard]] constexpr std::uint32_t at(std::uint16_t paragraph,
                                         std::uint16_t offset) noexcept {
  return (std::uint32_t{paragraph} << 4U) + offset;
}

// ---- The data segment -----------------------------------------------------

/// What the program is doing, a word.
inline constexpr std::uint16_t data_mode = 0xAE57;
inline constexpr std::uint16_t mode_party_menu = 0;
inline constexpr std::uint16_t mode_town = 1;
inline constexpr std::uint16_t mode_camp = 2;
inline constexpr std::uint16_t mode_overland = 3;
inline constexpr std::uint16_t mode_adventure = 4;
inline constexpr std::uint16_t mode_combat = 5;
inline constexpr std::uint16_t mode_after_combat = 6;

/// The party's records: the first and the selected one, far pointers.
inline constexpr std::uint16_t data_party_head = 0xC6E5;
inline constexpr std::uint16_t data_current_member = 0xAD67;

/// Where a record keeps what is asked of it.
inline constexpr std::uint16_t record_next = 0x00;
inline constexpr std::uint16_t record_status = 0x64;  // a word
inline constexpr std::uint16_t record_side = 0x66;    // a word
inline constexpr std::uint16_t record_name = 0x68;
inline constexpr std::uint16_t record_full_hit_points = 0x89;
inline constexpr std::uint16_t record_able = 0x18B;
inline constexpr std::uint16_t record_hit_points = 0x198;

inline constexpr std::uint16_t status_okay = 0;
inline constexpr std::uint16_t status_animated = 1;
inline constexpr std::uint16_t status_dead = 6;
inline constexpr std::uint16_t side_party = 0;
inline constexpr std::uint16_t side_enemy = 1;

/// More records than a list of them ever holds.
inline constexpr unsigned longest_list = 80;

/// The combatants: how many, their records' far pointers and their places
/// on the field, both numbered from one, and how many of each side stand.
inline constexpr std::uint16_t data_combatants = 0xC3EF;
inline constexpr std::uint16_t data_combatant_records = 0xB2F8;
inline constexpr std::uint16_t data_combatant_places = 0xC3F1;
inline constexpr std::uint16_t place_bytes = 6;
inline constexpr std::uint16_t place_size = 5;
inline constexpr std::uint16_t data_party_standing = 0xB7F2;
inline constexpr std::uint16_t data_enemies_standing = 0xB7F3;

/// The font: a glyph of twelve rows for each character from the space on,
/// and the eight rows of them that a screen of two hundred lines draws.
inline constexpr std::uint16_t data_font = 0x93DE;
inline constexpr unsigned font_glyphs = 96;
inline constexpr unsigned font_glyph_rows = 12;
inline constexpr std::array<std::uint8_t, 8> font_rows_drawn{0, 1, 3, 4,
                                                             6, 8, 9, 10};

/// The game-state block, a far pointer: a script's variable N is byte N.
inline constexpr std::uint16_t data_state = 0xB20F;
/// In it: one while the overland's picture is the screen.
inline constexpr std::uint16_t state_overland = 0x24;

/// Not zero while the party list's place is somebody else's.
inline constexpr std::uint16_t data_no_roster = 0xB256;

/// The screen, in the mode this program runs: 320 by 200, a byte a pixel,
/// four pixels to an address (Mode X), on two pages of which one is shown.
/// Anything the program draws, it draws on the hidden one, a copy of the
/// shown one by then, and then shows that; `data_drawn_page` is the hidden
/// one from the first of it until then, and the shown one at any other time.
inline constexpr std::uint16_t data_video_kind = 0xCA41;
inline constexpr std::uint8_t video_mode_x = 0x0F;
inline constexpr std::uint16_t data_shown_page = 0xCB45;
inline constexpr std::uint16_t data_hidden_page = 0xCB47;
inline constexpr std::uint16_t data_drawn_page = 0xCA33;
inline constexpr unsigned page_bytes_a_row = 80;

// ---- What the program is reached through ------------------------------------

/// The segment `paragraph` is at in this run.
[[nodiscard]] inline std::uint16_t live(const seam_context& ctx,
                                        std::uint16_t paragraph) noexcept {
  return static_cast<std::uint16_t>((ctx.image_base() >> 4U) + paragraph);
}

[[nodiscard]] inline std::uint16_t dgroup(const seam_context& ctx) noexcept {
  return live(ctx, dgroup_paragraph);
}

/// A far pointer, or one that points nowhere.
struct far_pointer {
  std::uint16_t segment{};
  std::uint16_t offset{};

  [[nodiscard]] constexpr bool null() const noexcept {
    return segment == 0 && offset == 0;
  }
  /// Whether it can be followed: into conventional memory, past the
  /// vectors, and never into the video window, where a read is not free
  /// (docs/seams.md §8.4).
  [[nodiscard]] constexpr bool sound() const noexcept {
    constexpr std::uint32_t longest_record = 0x400;
    return segment != 0 && (std::uint32_t{segment} << 4U) + offset <
                               video_window.first - longest_record;
  }
  [[nodiscard]] constexpr std::uint16_t plus(std::uint16_t by) const noexcept {
    return static_cast<std::uint16_t>(offset + by);
  }
};

[[nodiscard]] inline far_pointer pointer_at(cpu::processor& cpu,
                                            std::uint16_t segment,
                                            std::uint16_t offset) {
  return {.segment =
              cpu.read_word(segment, static_cast<std::uint16_t>(offset + 2U)),
          .offset = cpu.read_word(segment, offset)};
}

/// A byte of the game-state block.
[[nodiscard]] inline std::uint8_t state_byte(cpu::processor& cpu,
                                             std::uint16_t ds,
                                             std::uint16_t offset) {
  const far_pointer state = pointer_at(cpu, ds, data_state);
  return state.sound() ? cpu.read_byte(state.segment, state.plus(offset)) : 0;
}

/// Whether the program's own routine for the party list draws it. The
/// overland's picture is where the list would be.
[[nodiscard]] inline bool draws_the_party(cpu::processor& cpu,
                                          std::uint16_t ds) {
  return cpu.read_byte(ds, data_no_roster) == 0 &&
         (cpu.read_word(ds, data_mode) != mode_overland ||
          state_byte(cpu, ds, state_overland) != 1);
}

/// The word `by` bytes above SS:SP.
[[nodiscard]] inline std::uint16_t stacked(cpu::processor& cpu,
                                           std::uint16_t by) {
  const cpu::registers& regs = cpu.regs();
  return cpu.read_word(regs[cpu::sreg::ss],
                       static_cast<std::uint16_t>(regs[cpu::reg16::sp] + by));
}

/// The font laid out as every other program's is: sixty-four glyphs of eight
/// rows, by the character in upper case modulo sixty-four. `byte_at` is a
/// byte of the data segment.
template <typename ByteAt>
[[nodiscard]] std::array<std::uint8_t, 512> usual_font(ByteAt byte_at) {
  std::array<std::uint8_t, 512> out{};
  for (unsigned index = 0; index < out.size() / font_rows_drawn.size();
       ++index) {
    // The usual table begins with the at sign, and has the space and what
    // follows it in its second half.
    const unsigned character = index < unsigned{' '} ? index + '@' : index;
    for (unsigned row = 0; row < font_rows_drawn.size(); ++row) {
      out[(index * font_rows_drawn.size()) + row] =
          byte_at(static_cast<std::uint16_t>(
              data_font + ((character - ' ') * font_glyph_rows) +
              font_rows_drawn[row]));
    }
  }
  return out;
}

/// Whether DS is the program's own, which every point of this program's can
/// ask before it believes anything else.
[[nodiscard]] inline bool in_dgroup(cpu::processor& cpu,
                                    const seam_context& ctx) {
  return cpu.regs()[cpu::sreg::ds] == dgroup(ctx);
}

}  // namespace amberfolio::machine::dark_queen
