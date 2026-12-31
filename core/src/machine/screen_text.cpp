// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/machine/screen_text.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/glyph_pictures.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_face.h"
#include "dark_queen.h"
#include "scene_parts.h"
#include "tithe.h"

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
/// sixty-four; Treasures of the Savage Frontier's are pictures.
[[nodiscard]] const program_profile* font_profile(
    const sha256_digest& program) noexcept {
  const program_profile* profile = find_program_profile(program);
  return profile != nullptr && (profile->data_font_pointer != 0 ||
                                profile->data_glyph_images != 0)
             ? profile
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

/// The frame being read, and what lies over its picture: a pixel under a
/// cursor is the picture's (platform.h).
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

/// One cell, its top left pixel at `x0`, `y0`, reading only the pixels `mask`
/// has: the rest are blanked out of the cell and of every glyph it is held
/// against.
[[nodiscard]] text_cell read_masked(const picture& pixels,
                                    std::span<const std::uint8_t> program,
                                    std::span<const std::uint8_t> drawn,
                                    std::size_t x0, std::size_t y0,
                                    const glyph& mask) noexcept {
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
  const std::size_t x0 = std::size_t{column} * text_cell_pixels;
  const std::size_t y0 = std::size_t{row} * text_cell_pixels;
  const text_cell exact =
      read_masked(pixels, program, drawn, x0, y0, whole_cell);
  if (exact.code != cell_not_text) {
    return exact;
  }
  // A cell that does not read may carry a selection block's margin in its
  // column 0 or its row 7, which are paper in every text glyph but a
  // descender or two. Read again with those blanked out, and keep the
  // answer only if it is one character or a blank: an ambiguous reading
  // without the edges is no better than the cell being not text.
  const text_cell edged =
      read_masked(pixels, program, drawn, x0, y0, without_edges);
  return edged.code == cell_ambiguous ? exact : edged;
}

// ---------------------------------------------------------------------------
// Off the grid
// ---------------------------------------------------------------------------

/// How far apart across the frame a line may begin: half a cell.
constexpr unsigned loose_step = text_cell_pixels / 2;

[[nodiscard]] constexpr bool letter_or_digit(std::uint8_t code) noexcept {
  return (code >= 'A' && code <= 'Z') || (code >= '0' && code <= '9');
}

/// What a line off the grid says, and the grid's cells it lies across.
struct loose_text {
  text_grid text{};
  std::array<bool, text_cells> crossed{};

  /// `found` is at `x`, `y`: in the nearest cell, and over up to four.
  void put(const text_cell& found, unsigned x, unsigned y) noexcept {
    const auto cell = [](unsigned px, unsigned py) {
      return (std::size_t{py / text_cell_pixels} * text_columns) +
             (px / text_cell_pixels);
    };
    text[cell(x + loose_step, y + loose_step)] = found;
    constexpr unsigned last = text_cell_pixels - 1;
    crossed[cell(x, y)] = true;
    crossed[cell(x + last, y)] = true;
    crossed[cell(x, y + last)] = true;
    crossed[cell(x + last, y + last)] = true;
  }
};

/// One line of cells whose first begins at `x0` and which are at `y`: every
/// letter and digit in it, and whatever else is text between two of them or
/// beside one. A mark on its own is not taken: a stroke of a picture is a
/// dash or an underline often enough.
///
/// `read(x, y)` is the cell whose top left pixel is there.
template <typename ReadAt>
void read_loose_line(ReadAt read_at, unsigned x0, unsigned y,
                     loose_text& out) noexcept {
  std::array<text_cell, text_columns> line{};
  unsigned count = 0;
  bool any = false;
  for (unsigned x = x0; x + text_cell_pixels <= frame_width;
       x += text_cell_pixels) {
    line[count] = read_at(x, y);
    any = any || letter_or_digit(line[count].code);
    ++count;
  }
  if (!any) {
    return;
  }
  for (unsigned from = 0; from < count;) {
    // A stretch of cells that are all text or blank, less the blanks at its
    // ends, if there is a letter or a digit in it.
    unsigned to = from;
    unsigned first = count;
    unsigned last = 0;
    bool read = false;
    for (; to < count && line[to].code > cell_ambiguous; ++to) {
      if (line[to].code != ' ') {
        first = std::min(first, to);
        last = to;
        read = read || letter_or_digit(line[to].code);
      }
    }
    if (read) {
      for (unsigned i = first; i <= last; ++i) {
        out.put(line[i], x0 + (i * text_cell_pixels), y);
      }
    }
    from = to + 1;
  }
}

/// `out` with the lines found off the grid in it, and nothing of the cells
/// they lie across.
void lay_over(const loose_text& loose, text_grid& out) noexcept {
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (loose.text[i].code != cell_not_text || loose.crossed[i]) {
      out[i] = loose.text[i];
    }
  }
}

/// The Dark Queen of Krynn's font as every other program's is laid out
/// (dark_queen.h). False where it would run off the machine's memory.
[[nodiscard]] bool dark_queen_font(
    std::span<const std::uint8_t> ram, std::uint32_t image_base,
    std::array<std::uint8_t, program_font_bytes>& out) noexcept {
  const std::uint32_t data =
      image_base + dark_queen::at(dark_queen::dgroup_paragraph, 0);
  if (std::size_t{data} + dark_queen::data_font +
          (std::size_t{dark_queen::font_glyphs} * dark_queen::font_glyph_rows) >
      ram.size()) {
    return false;
  }
  out = dark_queen::usual_font(
      [&](std::uint16_t offset) { return ram[data + offset]; });
  return true;
}

/// The glyphs of The Candle Tithe's font that are pictures and no
/// character: a flame, the parts of a bar, a triangle, a rule, a shield. It writes no text with one, and what it paints can have the shape
/// of one: the spent part of a health bar is the middle of a bar but for its
/// bottom row.
constexpr std::string_view tithe_pictures = "@[\\]^_$";

void drop_tithe_pictures(text_grid& text) noexcept {
  for (text_cell& at : text) {
    if (tithe_pictures.contains(static_cast<char>(at.code))) {
      at = {};
    }
  }
}

/// `out` is the text on `box`'s screen in `program`'s glyphs, and in the
/// face a font seam is drawing them in when one is (text_face.h): the
/// program's table with the face's glyphs written over it, so the glyphs a
/// face leaves alone are still found.
void read_in_the_face(const machine& box, std::span<const std::uint8_t> program,
                      bool off_the_grid_too, text_grid& out) noexcept {
  const text_face::face face = text_face::drawing(box.seams());
  std::array<std::uint8_t, program_font_bytes> drawn{};
  std::span<const std::uint8_t> in_the_face;
  if (face != text_face::face::program) {
    std::ranges::copy(program, drawn.begin());
    text_face::apply(face, drawn);
    in_the_face = drawn;
  }
  const std::span<const std::uint8_t> pixels = box.display().pixels();
  const frame_cover* covered = &box.display().covered();
  read_text_cells(pixels, program, out, in_the_face, covered);
  if (off_the_grid_too) {
    read_text_off_the_grid(pixels, program, out, in_the_face, covered);
  }
}

// ---------------------------------------------------------------------------
// Lettering that is pictures (glyph_pictures.h)
// ---------------------------------------------------------------------------

/// The screen, its paper, and the two sets of glyphs a character on it may
/// be: the ones the program is drawing in now, and its own.
struct pictured_screen {
  picture pixels;
  std::span<const std::uint8_t> ram;
  glyph_pictures::location at;
  const glyph_pictures::glyph_set& drawn;
  const glyph_pictures::glyph_set& own;

  [[nodiscard]] std::uint8_t paper(unsigned x, unsigned y) const noexcept {
    return glyph_pictures::paper_at(ram, at, x, y);
  }
};

/// The colour glyph `picture` is drawn in at `x0`, `y0`: every pixel of its
/// ink one colour, of its shadow black, and every other the paper's. The
/// clear colour where it is not there: no text is drawn in it.
[[nodiscard]] std::uint8_t drawn_in(const pictured_screen& screen,
                                    const glyph_pictures::glyph& picture,
                                    unsigned x0, unsigned y0,
                                    const glyph& mask) noexcept {
  constexpr std::uint8_t nothing = 0xFF;
  std::uint8_t colour = nothing;
  for (unsigned y = 0; y < text_cell_pixels; ++y) {
    for (unsigned x = 0; x < text_cell_pixels; ++x) {
      if ((mask[y] & (0x80U >> x)) == 0) {
        continue;
      }
      const std::uint8_t pixel =
          screen.pixels[(std::size_t{y0 + y} * frame_width) + x0 + x];
      const std::uint8_t part = picture[(std::size_t{y} * 8U) + x];
      if (part == glyph_pictures::ink) {
        if (colour == nothing) {
          colour = pixel;
        } else if (pixel != colour) {
          return nothing;
        }
      } else if (pixel != (part == glyph_pictures::shadow
                               ? std::uint8_t{0}
                               : screen.paper(x0 + x, y0 + y))) {
        return nothing;
      }
    }
  }
  return colour;
}

/// One cell of a screen whose lettering is pictures, over the paper: a glyph,
/// a blank where the paper is bare, or not text. The paper has no one colour,
/// so what a cell says it is is the shadow's, black, everywhere.
[[nodiscard]] text_cell read_pictured(const pictured_screen& screen,
                                      unsigned x0, unsigned y0,
                                      const glyph& mask) noexcept {
  constexpr std::uint8_t nothing = 0xFF;
  constexpr std::uint8_t paper = 0;
  bool blank = true;
  for (unsigned y = 0; y < text_cell_pixels && blank; ++y) {
    for (unsigned x = 0; x < text_cell_pixels && blank; ++x) {
      blank = (mask[y] & (0x80U >> x)) == 0 ||
              screen.pixels[(std::size_t{y0 + y} * frame_width) + x0 + x] ==
                  screen.paper(x0 + x, y0 + y);
    }
  }
  if (blank) {
    return {.code = ' ', .ink = paper, .paper = paper};
  }
  for (const glyph_pictures::glyph_set* set : {&screen.drawn, &screen.own}) {
    text_cell found;
    for (unsigned index = 0; index < set->size(); ++index) {
      const std::uint8_t colour = drawn_in(screen, (*set)[index], x0, y0, mask);
      if (colour == nothing) {
        continue;
      }
      if (found.code != cell_not_text) {
        return {.code = cell_ambiguous, .ink = colour, .paper = paper};
      }
      found = {.code = program_code(index), .ink = colour, .paper = paper};
    }
    if (found.code != cell_not_text) {
      return found;
    }
  }
  return {};
}

/// Every pixel but the sides' and the bottom row's: where a block's margin
/// lies in the cells around it.
constexpr glyph without_margins{0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0x00};

/// The text on the screen of a program whose lettering is pictures. What is
/// drawn on black or as a block is two colours and is read as any other
/// program's; what lies on the paper is read against it, on the grid and on
/// the message window's lines.
[[nodiscard]] bool read_pictured_screen(const machine& box,
                                        const program_profile& profile,
                                        text_grid& out) noexcept {
  const std::span<const std::uint8_t> ram = box.memory().ram();
  const glyph_pictures::location at =
      glyph_pictures::find(ram, box.seams().image_base(), profile);
  if (at.glyphs == 0) {
    return false;
  }
  const glyph_pictures::glyph_set own = glyph_pictures::own(ram, at);
  glyph_pictures::glyph_set drawn = own;
  glyph_pictures::apply(text_face::drawing(box.seams()), drawn);

  const std::span<const std::uint8_t> pixels = box.display().pixels();
  const frame_cover* covered = &box.display().covered();
  if (pixels.size() < frame_pixels) {
    return true;
  }
  read_text_cells(pixels, glyph_pictures::bits_of(own), out,
                  glyph_pictures::bits_of(drawn), covered);

  const pictured_screen screen{
      .pixels = {.frame = pixels,
                 .covered = covered->width != 0 ? covered : nullptr},
      .ram = ram,
      .at = at,
      .drawn = drawn,
      .own = own};
  for (unsigned i = 0; i < out.size(); ++i) {
    if (out[i].code != cell_not_text) {
      continue;
    }
    const unsigned x = (i % text_columns) * text_cell_pixels;
    const unsigned y = (i / text_columns) * text_cell_pixels;
    out[i] = read_pictured(screen, x, y, whole_cell);
    if (out[i].code == cell_not_text) {
      const text_cell edged = read_pictured(screen, x, y, without_margins);
      out[i] = edged.code == cell_ambiguous ? text_cell{} : edged;
    }
  }
  loose_text loose;
  for (unsigned line = 0; line < glyph_pictures::message_lines; ++line) {
    read_loose_line(
        [&](unsigned x, unsigned y) {
          return read_pictured(screen, x, y, whole_cell);
        },
        0,
        glyph_pictures::message_line_top +
            (line * glyph_pictures::message_line_pitch),
        loose);
  }
  lay_over(loose, out);
  return true;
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

void read_text_off_the_grid(std::span<const std::uint8_t> pixels,
                            std::span<const std::uint8_t> program_font,
                            text_grid& out,
                            std::span<const std::uint8_t> drawn_font,
                            const frame_cover* covered) noexcept {
  if (pixels.size() < frame_pixels) {
    return;
  }
  const picture drawn{
      .frame = pixels,
      .covered = covered != nullptr && covered->width != 0 ? covered : nullptr};
  loose_text loose;
  for (unsigned y = 0; y + text_cell_pixels <= frame_height; ++y) {
    for (unsigned x0 = 0; x0 < text_cell_pixels; x0 += loose_step) {
      if (x0 != 0 || y % text_cell_pixels != 0) {
        read_loose_line(
            [&](unsigned x, unsigned line) {
              return read_masked(drawn, program_font, drawn_font, x, line,
                                 whole_cell);
            },
            x0, y, loose);
      }
    }
  }
  lay_over(loose, out);
}

screen_text_trouble read_screen_text(const machine& box,
                                     text_grid& out) noexcept {
  out = {};
  const seam_engine& seams = box.seams();
  if (!seams.have_program() || !seams.image_resident()) {
    return screen_text_trouble::no_program;
  }
  if (digest_is(seams.program(), dark_queen::fingerprint)) {
    std::array<std::uint8_t, program_font_bytes> glyphs{};
    if (!dark_queen_font(box.memory().ram(), seams.image_base(), glyphs)) {
      return screen_text_trouble::no_font;
    }
    read_in_the_face(box, glyphs, true, out);
    return screen_text_trouble::none;
  }
  if (digest_is(seams.program(), tithe::fingerprint)) {
    const std::span<const std::uint8_t> ram = box.memory().ram();
    const std::uint32_t glyphs =
        scene_memory(ram, seams.image_base())
            .follow(tithe::block_font, program_font_bytes);
    if (glyphs == 0) {
      return screen_text_trouble::no_font;
    }
    // The party's names and numbers are a pixel below their cells.
    read_in_the_face(box, ram.subspan(glyphs, program_font_bytes), true, out);
    drop_tithe_pictures(out);
    return screen_text_trouble::none;
  }
  const program_profile* found = font_profile(seams.program());
  if (found == nullptr) {
    return screen_text_trouble::wrong_binary;
  }
  const program_profile& profile = *found;
  if (profile.data_glyph_images != 0) {
    return read_pictured_screen(box, profile, out)
               ? screen_text_trouble::none
               : screen_text_trouble::no_font;
  }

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

  read_in_the_face(box, ram.subspan(glyphs, program_font_bytes), false, out);
  return screen_text_trouble::none;
}

}  // namespace amberfolio::machine
