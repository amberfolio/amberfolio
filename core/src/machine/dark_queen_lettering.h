// SPDX-License-Identifier: AGPL-3.0-only
//
// The Dark Queen of Krynn's lettering, for what a seam sets itself: the
// program's own font, small letters and all, or a text face over it.

#pragma once

#include <array>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/machine/text_face.h"
#include "dark_queen.h"

namespace amberfolio::machine::dark_queen {

/// The face's glyph (text_face.h: a character in upper case, modulo
/// sixty-four) for the program's `glyph`, which is a character less a space,
/// or none.
[[nodiscard]] constexpr unsigned face_glyph(std::uint8_t glyph) noexcept {
  constexpr unsigned capitals_end = 0x40;  // past the last bracket
  constexpr unsigned small_a = 'a' - ' ';
  constexpr unsigned small_z = 'z' - ' ';
  constexpr unsigned small_to_capital = 'a' - 'A';
  if (glyph >= small_a && glyph <= small_z) {
    return (glyph + unsigned{' '} - small_to_capital) % text_face::glyph_count;
  }
  return glyph < capitals_end ? (glyph + unsigned{' '}) % text_face::glyph_count
                              : text_face::glyph_count;
}

class lettering {
 public:
  static constexpr unsigned cell = 8;

  /// `ds` is the data segment, where the font is.
  lettering(cpu::processor& cpu, std::uint16_t ds, text_face::face face) {
    for (unsigned glyph = 0; glyph < font_glyphs; ++glyph) {
      const unsigned index = face_glyph(static_cast<std::uint8_t>(glyph));
      const bool of_the_face =
          face != text_face::face::program && text_face::replaces(index);
      for (unsigned row = 0; row < cell; ++row) {
        rows_[(glyph * cell) + row] =
            of_the_face
                ? text_face::row(face, index, row)
                : cpu.read_byte(ds, static_cast<std::uint16_t>(
                                        data_font + (glyph * font_glyph_rows) +
                                        font_rows_drawn[row]));
      }
    }
  }

  /// Whether `character` has ink at a pixel of its cell. What the font has
  /// no glyph for is a space.
  [[nodiscard]] bool ink(char character, unsigned x,
                         unsigned y) const noexcept {
    const auto glyph =
        static_cast<unsigned>(static_cast<unsigned char>(character)) - ' ';
    return glyph < font_glyphs &&
           ((rows_[(glyph * cell) + y] << x) & 0x80U) != 0;
  }

 private:
  std::array<std::uint8_t, std::size_t{font_glyphs} * cell> rows_{};
};

}  // namespace amberfolio::machine::dark_queen
