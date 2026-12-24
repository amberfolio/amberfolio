// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/machine/screen_text.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_face.h"

namespace amberfolio::machine {

namespace {

// ---------------------------------------------------------------------------
// The facts
// ---------------------------------------------------------------------------

/// The program whose font this read finds (program_profile.h): any program
/// whose profile has the far pointer to it in the data segment, which is
/// where the seams read it from (seams.md §10, the zone label). Every
/// program with a profile draws every menu and message from one table of
/// sixty-four 8x8 glyphs, indexed by the character upper-cased modulo
/// sixty-four.
[[nodiscard]] const program_profile* font_profile(
    const sha256_digest& program) noexcept {
  const program_profile* profile = find_program_profile(program);
  return profile != nullptr && profile->data_font_pointer != 0 ? profile
                                                               : nullptr;
}

// ---------------------------------------------------------------------------
// The matcher
// ---------------------------------------------------------------------------

using glyph = std::array<std::uint8_t, text_cell_pixels>;

/// The character a program glyph is: its index is the character
/// upper-cased modulo sixty-four, so 0-31 are `@` to `_` and 32-63 are
/// themselves.
[[nodiscard]] constexpr std::uint8_t program_code(unsigned index) noexcept {
  return static_cast<std::uint8_t>(index < 32 ? index + 0x40 : index);
}

/// Every pixel of a cell, and every pixel but its column 0 and its row 7:
/// where a selection block's margin lies when it is drawn in the cell above
/// or to the left (selection_margin.h, #483).
constexpr glyph whole_cell{0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
constexpr glyph without_edges{0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x00};

[[nodiscard]] bool same(std::span<const std::uint8_t> table, std::size_t at,
                        const glyph& bits, const glyph& mask) noexcept {
  for (std::size_t row = 0; row < bits.size(); ++row) {
    if ((table[at + row] & mask[row]) != (bits[row] & mask[row])) {
      return false;
    }
  }
  return true;
}

/// Every character `bits` is in the program's font. A second character
/// that answers makes the answer ambiguous.
struct candidates {
  std::uint8_t code{cell_not_text};
  bool ambiguous{false};

  void add(std::uint8_t found) noexcept {
    if (code == cell_not_text) {
      code = found;
    } else if (code != found) {
      ambiguous = true;
    }
  }
};

[[nodiscard]] candidates lookup(std::span<const std::uint8_t> font,
                                const glyph& bits, const glyph& mask) noexcept {
  candidates found;
  for (unsigned index = 0; index < program_font_glyphs; ++index) {
    const std::size_t at = std::size_t{index} * text_cell_pixels;
    if (at + text_cell_pixels <= font.size() && same(font, at, bits, mask)) {
      found.add(program_code(index));
    }
  }
  return found;
}

/// One cell against one table: the character, the cell not text, or
/// ambiguous. `bits` is the cell with its first colour as the ink.
[[nodiscard]] text_cell match(std::span<const std::uint8_t> font,
                              const glyph& bits, const glyph& inverse,
                              const glyph& mask, std::uint8_t first,
                              std::uint8_t second) noexcept {
  const candidates as_first = lookup(font, bits, mask);
  const candidates as_second = lookup(font, inverse, mask);
  if (as_first.ambiguous || as_second.ambiguous ||
      (as_first.code != cell_not_text && as_second.code != cell_not_text)) {
    return {.code = cell_ambiguous, .ink = first, .paper = second};
  }
  if (as_first.code != cell_not_text) {
    return {.code = as_first.code, .ink = first, .paper = second};
  }
  if (as_second.code != cell_not_text) {
    return {.code = as_second.code, .ink = second, .paper = first};
  }
  return {};
}

/// The frame being read, and what was drawn over its picture after the
/// program drew it: a pixel under a cursor is the picture's (platform.h).
struct picture {
  std::span<const std::uint8_t> frame;
  const frame_cover* covered{nullptr};

  [[nodiscard]] std::uint8_t operator[](std::size_t at) const noexcept {
    if (covered != nullptr) {
      const auto x = static_cast<unsigned>(at % frame_width);
      const auto y = static_cast<unsigned>(at / frame_width);
      if (covered->has(x, y)) {
        return covered->at(x, y);
      }
    }
    return frame[at];
  }
};

/// One cell, reading only the pixels `mask` has: the rest are blanked out of
/// the cell and of every glyph it is held against.
[[nodiscard]] text_cell read_masked(const picture& pixels,
                                    std::span<const std::uint8_t> program,
                                    std::span<const std::uint8_t> drawn,
                                    unsigned column, unsigned row,
                                    const glyph& mask) noexcept {
  const std::size_t x0 = std::size_t{column} * text_cell_pixels;
  const std::size_t y0 = std::size_t{row} * text_cell_pixels;

  // The two colours, and the bitmap of the first, which is the top left
  // pixel the mask has.
  const std::size_t from = (mask[0] & 0x80U) != 0 ? 0 : 1;
  std::uint8_t first = pixels[(y0 * frame_width) + x0 + from];
  std::uint8_t second = first;
  bool two = false;
  glyph bits{};
  for (std::size_t y = 0; y < text_cell_pixels; ++y) {
    for (std::size_t x = 0; x < text_cell_pixels; ++x) {
      if ((mask[y] & (0x80U >> x)) == 0) {
        continue;
      }
      const std::uint8_t pixel = pixels[((y0 + y) * frame_width) + x0 + x];
      if (pixel == first) {
        bits[y] = static_cast<std::uint8_t>(bits[y] | (0x80U >> x));
      } else if (!two) {
        second = pixel;
        two = true;
      } else if (pixel != second) {
        return {};
      }
    }
  }
  if (!two) {
    return {.code = ' ', .ink = first, .paper = first};
  }

  // Either colour may be the ink.
  glyph inverse{};
  for (std::size_t y = 0; y < text_cell_pixels; ++y) {
    inverse[y] = static_cast<std::uint8_t>(~bits[y] & mask[y]);
  }
  // The face the program is drawing in now, then its own glyphs: text
  // drawn before a face was switched on or off is still on the screen
  // until the program draws over it.
  if (!drawn.empty()) {
    const text_cell found = match(drawn, bits, inverse, mask, first, second);
    if (found.code != cell_not_text) {
      return found;
    }
  }
  return match(program, bits, inverse, mask, first, second);
}

[[nodiscard]] text_cell read_cell(const picture& pixels,
                                  std::span<const std::uint8_t> program,
                                  std::span<const std::uint8_t> drawn,
                                  unsigned column, unsigned row) noexcept {
  const text_cell exact =
      read_masked(pixels, program, drawn, column, row, whole_cell);
  if (exact.code != cell_not_text) {
    return exact;
  }
  // A cell that does not read may carry a selection block's margin in its
  // column 0 or its row 7, which are paper in every text glyph but a
  // descender or two. Read again with those blanked out, and keep the
  // answer only if it is one character or a blank: an ambiguous reading
  // without the edges is no better than the cell being not text.
  const text_cell edged =
      read_masked(pixels, program, drawn, column, row, without_edges);
  return edged.code == cell_ambiguous ? exact : edged;
}

}  // namespace

const char* screen_text_trouble_name(screen_text_trouble trouble) noexcept {
  switch (trouble) {
    case screen_text_trouble::none:
      return "none";
    case screen_text_trouble::no_program:
      return "no_program";
    case screen_text_trouble::wrong_binary:
      return "wrong_binary";
    case screen_text_trouble::no_font:
      return "no_font";
  }
  return "unknown";
}

void read_text_cells(std::span<const std::uint8_t> pixels,
                     std::span<const std::uint8_t> program_font, text_grid& out,
                     std::span<const std::uint8_t> drawn_font,
                     const frame_cover* covered) noexcept {
  out = {};
  if (pixels.size() < frame_pixels) {
    return;
  }
  // Nothing over the picture is the frame itself, with no question asked
  // of every pixel.
  const picture drawn{
      .frame = pixels,
      .covered = covered != nullptr && covered->width != 0 ? covered : nullptr};
  for (unsigned row = 0; row < text_rows; ++row) {
    for (unsigned column = 0; column < text_columns; ++column) {
      out[(std::size_t{row} * text_columns) + column] =
          read_cell(drawn, program_font, drawn_font, column, row);
    }
  }
}

screen_text_trouble read_screen_text(const machine& box,
                                     text_grid& out) noexcept {
  out = {};
  const seam_engine& seams = box.seams();
  if (!seams.have_program() || !seams.image_resident()) {
    return screen_text_trouble::no_program;
  }
  const program_profile* found = font_profile(seams.program());
  if (found == nullptr) {
    return screen_text_trouble::wrong_binary;
  }
  const program_profile& profile = *found;

  // The far pointer, and the glyphs it names, straight out of RAM: a read
  // of the machine's storage and not a bus cycle, so nothing the program
  // can see moves. A pointer the program has not set up — zero, or one
  // that would run off conventional memory — is its own "no font yet".
  const std::span<const std::uint8_t> ram = box.memory().ram();
  const std::uint32_t pointer_at =
      seams.image_base() + profile.dgroup_offset() + profile.data_font_pointer;
  if (pointer_at + 4 > ram.size()) {
    return screen_text_trouble::no_font;
  }
  const auto word = [&ram](std::uint32_t at) {
    return static_cast<std::uint16_t>(ram[at] | (ram[at + 1] << 8U));
  };
  const std::uint16_t offset = word(pointer_at);
  const std::uint16_t segment = word(pointer_at + 2);
  const std::uint32_t glyphs = (std::uint32_t{segment} * 16U) + offset;
  if (segment == 0 || offset + program_font_bytes > 0x10000U ||
      glyphs + program_font_bytes > conventional_ram_size) {
    return screen_text_trouble::no_font;
  }

  // The lettering a font seam is drawing in, when one is (text_face.h):
  // the program's table with the face's glyphs written over it, so the
  // glyphs a face leaves alone are still found.
  const std::span<const std::uint8_t> program =
      ram.subspan(glyphs, program_font_bytes);
  const text_face::face face = text_face::drawing(seams);
  std::array<std::uint8_t, program_font_bytes> drawn{};
  if (face != text_face::face::program) {
    std::ranges::copy(program, drawn.begin());
    text_face::apply(face, drawn);
  }
  read_text_cells(box.display().pixels(), program, out,
                  face != text_face::face::program
                      ? std::span<const std::uint8_t>(drawn)
                      : std::span<const std::uint8_t>{},
                  &box.display().covered());
  return screen_text_trouble::none;
}

}  // namespace amberfolio::machine
