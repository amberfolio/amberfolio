// SPDX-License-Identifier: AGPL-3.0-only
//
// Lettering that is pictures: Treasures of the Savage Frontier's.
//
// Its screen is mode 13h, and each of its sixty-four characters is a picture
// of eight by eight bytes, in the order every other program's font is in
// (the character upper-cased modulo sixty-four). A byte is one of three:
// `ink`, drawn in the colour the caller asks for; `shadow`, drawn in black;
// or `clear`, not drawn at all, so what was there shows through.
//
// What was there is the **paper**, a second picture, a screen wide and
// twenty-four rows of text high: the program's region clear copies the same
// region of it, and black below it. A text on the paper is so not of two
// colours, and a cleared cell is not of one.
//
// The glyphs of a face (text_face.h) are bits. `pictured()` makes the
// picture of one: its bits the ink, and the shadow the way the program's own
// glyphs have theirs, a pixel to the right, below, and below to the right.
// The program's letters are in columns 0 to 6 of a cell and a face's in 1 to
// 7, so a face's are drawn a column to the left: they line up with the
// program's, and their shadow is inside the cell.
//
// The message window's lines are nine pixels apart and off the grid of
// cells: `message_line_top`, and `message_lines` of them.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/screen_text.h"
#include "amberfolio/machine/text_face.h"

namespace amberfolio::machine::glyph_pictures {

/// A glyph's three bytes.
inline constexpr std::uint8_t clear = 0x0D;
inline constexpr std::uint8_t ink = 0x0F;
inline constexpr std::uint8_t shadow = 0x00;

inline constexpr std::size_t cell_bytes =
    std::size_t{text_cell_pixels} * text_cell_pixels;

/// A picture in memory: this much header, then its bytes, a line after a
/// line.
inline constexpr std::uint32_t picture_header = 0x1B;
inline constexpr std::uint32_t glyphs_bytes =
    std::uint32_t{program_font_glyphs} * cell_bytes;

/// The paper: a screen across, and this many lines of it.
inline constexpr unsigned paper_lines = 192;
inline constexpr std::uint32_t paper_bytes = paper_lines * frame_width;

/// The message window's lines.
inline constexpr unsigned message_line_top = 138;
inline constexpr unsigned message_line_pitch = 9;
inline constexpr unsigned message_lines = 5;

using glyph = std::array<std::uint8_t, cell_bytes>;
using glyph_set = std::array<glyph, program_font_glyphs>;

/// Where a program's two pictures are in conventional memory.
struct location {
  /// The first glyph's first byte, or zero: no lettering yet.
  std::uint32_t glyphs{0};
  /// The paper's first byte, or zero: the program clears to black.
  std::uint32_t paper{0};
};

[[nodiscard]] location find(std::span<const std::uint8_t> ram,
                            std::uint32_t image_base,
                            const program_profile& profile) noexcept;

/// The colour of the paper at a pixel of the screen.
[[nodiscard]] std::uint8_t paper_at(std::span<const std::uint8_t> ram,
                                    const location& at, unsigned x,
                                    unsigned y) noexcept;

/// The program's own glyphs.
[[nodiscard]] glyph_set own(std::span<const std::uint8_t> ram,
                            const location& at) noexcept;

/// The picture of eight rows of bits.
[[nodiscard]] glyph pictured(
    std::span<const std::uint8_t, text_cell_pixels> bits) noexcept;

/// The picture of the glyph a face has at `index`.
[[nodiscard]] glyph faced(text_face::face face, unsigned index) noexcept;

/// `glyphs` with every one `face` replaces replaced.
void apply(text_face::face face, glyph_set& glyphs) noexcept;

/// The ink of every glyph as a font of bits, the shape the programs whose
/// font is one keep theirs in.
[[nodiscard]] std::array<std::uint8_t, program_font_bytes> bits_of(
    const glyph_set& glyphs) noexcept;

}  // namespace amberfolio::machine::glyph_pictures
