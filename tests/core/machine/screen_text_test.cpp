// SPDX-License-Identifier: AGPL-3.0-only
//
// Screen text (screen_text.h): a frame read back as characters by
// matching it against the program's own glyphs.
//
// The glyphs here are this project's own (font.h), laid out the way the
// program lays its font out — sixty-four of them, indexed by the
// character upper-cased modulo sixty-four — because the program's are
// never in this tree. What is under test is the matcher and where it
// finds the font, not any particular bitmap.

#include "amberfolio/machine/screen_text.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/font.h"
#include "amberfolio/machine/log.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/mouse.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/state.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

using program_font = std::array<std::uint8_t, program_font_bytes>;

/// The program's index for a character: upper-cased, modulo sixty-four.
[[nodiscard]] std::size_t index_of(char ch) {
  auto code = static_cast<unsigned char>(ch);
  if (code >= 'a' && code <= 'z') {
    code = static_cast<unsigned char>(code - 0x20);
  }
  return code % program_font_glyphs;
}

/// A sixty-four glyph font in the program's layout, drawn from font.h:
/// index 0-31 is `@` to `_`, 32-63 is space to `?`.
[[nodiscard]] program_font make_font() {
  program_font out{};
  const std::span<const std::uint8_t> ours = font::glyphs();
  for (std::size_t index = 0; index < program_font_glyphs; ++index) {
    const std::size_t code = index < 32 ? index + 0x40 : index;
    for (std::size_t row = 0; row < text_cell_pixels; ++row) {
      out[(index * text_cell_pixels) + row] =
          ours[(code * font::glyph_height) + row];
    }
  }
  return out;
}

using frame = std::array<std::uint8_t, frame_pixels>;

/// `text` into `pixels` at a cell, in `font`'s glyphs, as the program
/// draws it: every pixel of every cell is the ink or the paper.
void draw(std::span<std::uint8_t> pixels, const program_font& font,
          unsigned column, unsigned row, std::string_view text,
          std::uint8_t ink, std::uint8_t paper) {
  for (const char ch : text) {
    const std::size_t glyph = index_of(ch) * text_cell_pixels;
    for (std::size_t y = 0; y < text_cell_pixels; ++y) {
      const std::uint8_t bits = font[glyph + y];
      for (std::size_t x = 0; x < text_cell_pixels; ++x) {
        const std::size_t at =
            ((std::size_t{row} * text_cell_pixels + y) * frame_width) +
            (std::size_t{column} * text_cell_pixels) + x;
        pixels[at] = ((bits >> (7 - x)) & 1U) != 0 ? ink : paper;
      }
    }
    ++column;
  }
}

[[nodiscard]] const text_cell& cell(const text_grid& grid, unsigned column,
                                    unsigned row) {
  return grid[(std::size_t{row} * text_columns) + column];
}

/// The characters of a row from `column`, `count` of them.
[[nodiscard]] std::string read(const text_grid& grid, unsigned column,
                               unsigned row, unsigned count) {
  std::string out;
  for (unsigned i = 0; i < count; ++i) {
    out += static_cast<char>(cell(grid, column + i, row).code);
  }
  return out;
}

TEST(ScreenText, TheGridIsTheFrameInEightPixelCells) {
  EXPECT_EQ(text_columns, 40U);
  EXPECT_EQ(text_rows, 25U);
}

TEST(ScreenText, ReadsTextWithItsInkAndPaper) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 3, 5, "STR 18(42)", 15, 1);

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(read(grid, 3, 5, 10), "STR 18(42)");
  EXPECT_EQ(cell(grid, 3, 5).ink, 15);
  EXPECT_EQ(cell(grid, 3, 5).paper, 1);
  // The blank inside the run is a blank in the paper's colour.
  EXPECT_EQ(cell(grid, 6, 5).ink, 1);
  EXPECT_EQ(cell(grid, 6, 5).paper, 1);
}

TEST(ScreenText, ReadsLowerCaseAsTheUpperCaseTheProgramDraws) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 0, 0, "exit", 10, 0);

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(read(grid, 0, 0, 4), "EXIT");
}

TEST(ScreenText, TellsAShortcutLetterByItsInk) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 1, 12, "C", 15, 0);
  draw(*pixels, font, 2, 12, "REATE", 10, 0);

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(read(grid, 1, 12, 6), "CREATE");
  EXPECT_EQ(cell(grid, 1, 12).ink, 15);
  EXPECT_EQ(cell(grid, 2, 12).ink, 10);
}

TEST(ScreenText, EitherColourMayBeTheInk) {
  // Dark letters on a light bar read the same as light on dark: which of
  // the two colours is the ink is the one that draws a glyph.
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 0, 24, "YES", 0, 14);

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(read(grid, 0, 24, 3), "YES");
  EXPECT_EQ(cell(grid, 0, 24).ink, 0);
  EXPECT_EQ(cell(grid, 0, 24).paper, 14);
}

TEST(ScreenText, ACellOfThreeColoursIsNotText) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 0, 0, "A", 15, 0);
  // A third colour inside the cell, off its column 0 and row 7.
  (*pixels)[(std::size_t{3} * frame_width) + 3] = 4;

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(cell(grid, 0, 0).code, cell_not_text);
}

TEST(ScreenText, ACellIsReadAgainWithoutTheEdgesASelectionsMarginTakes) {
  // A selection block draws its top in row 7 of the cell above and its
  // right in column 0 of the cell after (#483): a third colour there, or a
  // line on a blank cell, is read past.
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 0, 0, "A", 10, 0);
  draw(*pixels, font, 1, 0, " ", 10, 0);
  for (std::size_t x = 0; x < text_cell_pixels; ++x) {
    (*pixels)[(std::size_t{7} * frame_width) + x] = 14;  // under `A`
  }
  for (std::size_t y = 0; y < text_cell_pixels; ++y) {
    (*pixels)[(y * frame_width) + text_cell_pixels] = 14;  // the blank's left
  }

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(cell(grid, 0, 0).code, 'A');
  EXPECT_EQ(cell(grid, 0, 0).ink, 10);
  EXPECT_EQ(cell(grid, 0, 0).paper, 0);
  EXPECT_EQ(cell(grid, 1, 0).code, ' ');
  EXPECT_EQ(cell(grid, 1, 0).paper, 0);
}

TEST(ScreenText, ACellThatReadsTheFirstTimeIsNotReadAgain) {
  // A glyph with a pixel of its own in row 7 reads exactly, edges and all.
  program_font font = make_font();
  const std::size_t at = index_of('Q') * text_cell_pixels;
  font[at + 7] = 0x04;  // a tail
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 0, 0, "Q", 15, 0);

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(cell(grid, 0, 0).code, 'Q');
}

TEST(ScreenText, TwoColoursThatDrawNoGlyphAreNotText) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  // A checkerboard: two colours, and no character's bitmap.
  for (std::size_t y = 0; y < text_cell_pixels; ++y) {
    for (std::size_t x = 0; x < text_cell_pixels; ++x) {
      (*pixels)[(y * frame_width) + x] = ((x + y) % 2 == 0) ? 7 : 8;
    }
  }

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(cell(grid, 0, 0).code, cell_not_text);
}

TEST(ScreenText, AnEmptyScreenIsBlanksNotText) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(cell(grid, 20, 12).code, ' ');
}

TEST(ScreenText, TwoCharactersWithOneBitmapAreAmbiguousNotAGuess) {
  // Give `O` the bitmap of `0`: a cell with that bitmap is either, so it
  // is read as neither.
  program_font font = make_font();
  for (std::size_t row = 0; row < text_cell_pixels; ++row) {
    font[(index_of('O') * text_cell_pixels) + row] =
        font[(index_of('0') * text_cell_pixels) + row];
  }
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 0, 0, "0K", 15, 0);

  text_grid grid{};
  read_text_cells(*pixels, font, grid);

  EXPECT_EQ(cell(grid, 0, 0).code, cell_ambiguous);
  EXPECT_EQ(cell(grid, 1, 0).code, 'K');
}

// --- Off the grid ------------------------------------------------------------

/// `text` at a pixel and not at a cell.
void draw_at(std::span<std::uint8_t> pixels, const program_font& font,
             unsigned x0, unsigned y0, std::string_view text, std::uint8_t ink,
             std::uint8_t paper) {
  for (const char ch : text) {
    for (std::size_t y = 0; y < text_cell_pixels; ++y) {
      const std::uint8_t bits = font[(index_of(ch) * text_cell_pixels) + y];
      for (std::size_t x = 0; x < text_cell_pixels; ++x) {
        pixels[((y0 + y) * frame_width) + x0 + x] =
            ((bits >> (7 - x)) & 1U) != 0 ? ink : paper;
      }
    }
    x0 += text_cell_pixels;
  }
}

[[nodiscard]] text_grid read_everywhere(const frame& pixels,
                                        const program_font& font) {
  text_grid grid{};
  read_text_cells(pixels, font, grid);
  read_text_off_the_grid(pixels, font, grid);
  return grid;
}

TEST(ScreenTextOffTheGrid, ALineIsReadIntoTheNearestCells) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw_at(*pixels, font, 8, 189, "SAVE GAME (4)", 15, 7);
  draw_at(*pixels, font, 12, 100, "PICK", 12, 7);

  const text_grid grid = read_everywhere(*pixels, font);
  EXPECT_EQ(read(grid, 1, 24, 13), "SAVE GAME (4)");
  EXPECT_EQ(cell(grid, 1, 24).ink, 15);
  EXPECT_EQ(cell(grid, 1, 24).paper, 7);
  EXPECT_EQ(read(grid, 2, 13, 4), "PICK");
}

TEST(ScreenTextOffTheGrid, ThePiecesOfItInTheRowsItCrossesAreNotText) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw_at(*pixels, font, 8, 189, "-H-", 15, 7);

  const text_grid grid = read_everywhere(*pixels, font);
  EXPECT_EQ(read(grid, 1, 24, 3), "-H-");
  for (unsigned column = 1; column < 4; ++column) {
    EXPECT_EQ(cell(grid, column, 23).code, cell_not_text) << column;
  }
}

TEST(ScreenTextOffTheGrid, TwoLinesACellApartAreTwoLines) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw_at(*pixels, font, 24, 100, "LAWFUL", 7, 1);
  draw_at(*pixels, font, 24, 108, "NEUTRAL", 7, 1);

  const text_grid grid = read_everywhere(*pixels, font);
  EXPECT_EQ(read(grid, 3, 13, 6), "LAWFUL");
  EXPECT_EQ(read(grid, 3, 14, 7), "NEUTRAL");
}

TEST(ScreenTextOffTheGrid, AMarkOnItsOwnIsAPicture) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw_at(*pixels, font, 40, 51, "--", 7, 1);

  text_grid on_the_grid{};
  read_text_cells(*pixels, font, on_the_grid);
  const text_grid grid = read_everywhere(*pixels, font);
  for (std::size_t i = 0; i < grid.size(); ++i) {
    EXPECT_EQ(grid[i].code, on_the_grid[i].code) << i;
  }
}

TEST(ScreenTextOffTheGrid, TextOnTheGridReadsAsItDoesWithout) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 3, 5, "STR 18(42)", 15, 1);
  draw(*pixels, font, 0, 24, "AREA  CAST", 15, 1);

  text_grid on_the_grid{};
  read_text_cells(*pixels, font, on_the_grid);
  const text_grid grid = read_everywhere(*pixels, font);
  for (std::size_t i = 0; i < grid.size(); ++i) {
    EXPECT_EQ(grid[i].code, on_the_grid[i].code) << i;
  }
}

// --- On a machine ----------------------------------------------------------

/// Where the baseline keeps its font: the data segment as an offset in
/// the image, and the far pointer in it (seams.md §10, the zone label).
constexpr std::uint32_t dgroup_offset = 0xC7C0;
constexpr std::uint16_t font_pointer = 0x5E20;
constexpr std::uint16_t image_segment = 0x1000;
/// Anywhere in conventional memory the test's glyphs can sit.
constexpr std::uint16_t glyph_segment = 0x3000;

struct rig {
  rig() : box(std::make_unique<machine>(memory_layout::pc, &log)) {}

  void load(const sha256_digest& digest) {
    box->seams().loaded(digest, image_segment);
  }

  void load_baseline() {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(known_editions().front().fingerprint, digest));
    load(digest);
  }

  /// The glyphs into RAM and the program's far pointer at them.
  void install(const program_font& font) {
    const std::span<std::uint8_t> ram = box->memory().ram();
    const std::uint32_t glyphs = std::uint32_t{glyph_segment} * 16U;
    for (std::size_t i = 0; i < font.size(); ++i) {
      ram[glyphs + i] = font[i];
    }
    const std::uint32_t at =
        (std::uint32_t{image_segment} * 16U) + dgroup_offset + font_pointer;
    ram[at] = 0;
    ram[at + 1] = 0;
    ram[at + 2] = static_cast<std::uint8_t>(glyph_segment & 0xFFU);
    ram[at + 3] = static_cast<std::uint8_t>(glyph_segment >> 8U);
  }

  diagnostic_log log;
  std::unique_ptr<machine> box;
};

TEST(ScreenTextOnAMachine, NoProgramIsNoText) {
  rig r;
  text_grid grid{};
  EXPECT_EQ(read_screen_text(*r.box, grid), screen_text_trouble::no_program);
  EXPECT_EQ(cell(grid, 0, 0).code, cell_not_text);
}

TEST(ScreenTextOnAMachine, AProgramWithNoFontLocationIsNoText) {
  rig r;
  sha256_digest other{};
  other.bytes[0] = 0x5A;
  r.load(other);
  r.install(make_font());

  text_grid grid{};
  EXPECT_EQ(read_screen_text(*r.box, grid), screen_text_trouble::wrong_binary);
  EXPECT_STREQ(screen_text_trouble_name(screen_text_trouble::wrong_binary),
               "wrong_binary");
}

TEST(ScreenTextOnAMachine, AFontNotYetInstalledIsNoText) {
  rig r;
  r.load_baseline();

  text_grid grid{};
  EXPECT_EQ(read_screen_text(*r.box, grid), screen_text_trouble::no_font);
  EXPECT_EQ(cell(grid, 0, 0).code, cell_not_text);
}

/// The Dark Queen of Krynn's font is its own shape: by ASCII from the
/// space on, twelve rows a glyph, of which these eight are drawn.
TEST(ScreenTextOnAMachine, ReadsTheDarkQueensFontAndItsButtons) {
  constexpr std::uint32_t table = 0x322E0 + 0x93DE;
  constexpr std::array<unsigned, text_cell_pixels> rows_drawn{0, 1, 3, 4,
                                                              6, 8, 9, 10};
  rig r;
  for (const edition& known : known_editions()) {
    if (known.name == "The Dark Queen of Krynn (DQK.EXE)") {
      sha256_digest digest;
      ASSERT_TRUE(parse_digest(known.fingerprint, digest));
      r.load(digest);
    }
  }
  const program_font font = make_font();
  const std::span<std::uint8_t> ram = r.box->memory().ram();
  for (unsigned glyph = 0; glyph < 96; ++glyph) {
    for (unsigned row = 0; row < text_cell_pixels; ++row) {
      ram[(std::uint32_t{image_segment} * 16U) + table + (glyph * 12) +
          rows_drawn[row]] =
          font[(index_of(static_cast<char>(glyph + ' ')) * text_cell_pixels) +
               row];
    }
  }
  draw(r.box->display().writable_pixels(), font, 0, 3, "The party", 13, 0);
  draw_at(r.box->display().writable_pixels(), font, 8, 189, "ENCAMP", 15, 7);

  text_grid grid{};
  ASSERT_EQ(read_screen_text(*r.box, grid), screen_text_trouble::none);
  EXPECT_EQ(read(grid, 0, 3, 9), "THE PARTY");
  EXPECT_EQ(read(grid, 1, 24, 6), "ENCAMP");
}

TEST(ScreenTextOnAMachine, ReadsTheScreenInTheFontTheProgramInstalled) {
  rig r;
  r.load_baseline();
  const program_font font = make_font();
  r.install(font);
  draw(r.box->display().writable_pixels(), font, 0, 24, "CHOOSE A FUNCTION", 13,
       0);

  text_grid grid{};
  ASSERT_EQ(read_screen_text(*r.box, grid), screen_text_trouble::none);
  EXPECT_EQ(read(grid, 0, 24, 17), "CHOOSE A FUNCTION");
  EXPECT_EQ(cell(grid, 0, 24).ink, 13);
}

// A host's frame has the mouse's cursor on it and the program's picture
// does not (mouse.h). The read is of the picture.

TEST(ScreenTextOnAMachine, AWordUnderTheMouseCursorReadsAsItDoesWithout) {
  rig r;
  r.load_baseline();
  const program_font font = make_font();
  r.install(font);
  framebuffer& screen = r.box->display();
  draw(screen.writable_pixels(), font, 10, 12, "LOAD SAVED GAME", 10, 0);

  text_grid without{};
  ASSERT_EQ(read_screen_text(*r.box, without), screen_text_trouble::none);
  ASSERT_EQ(read(without, 10, 12, 15), "LOAD SAVED GAME");

  // The arrow, its point at the top of the blank after `LOAD`: it widens
  // down and to the right, across the start of `SAVED` and the row below.
  mouse& hand = r.box->pointer();
  hand.plug(true);
  hand.show();
  hand.point(116, 96);
  const auto before = std::make_unique<frame>();
  std::ranges::copy(screen.pixels(), before->begin());
  hand.compose(screen.writable_pixels(), screen.writable_cover());
  ASSERT_FALSE(std::ranges::equal(screen.pixels(), *before));

  // The frame alone is the misreading: cells the arrow crosses are no
  // longer one glyph in two colours.
  text_grid frame_only{};
  read_text_cells(screen.pixels(), font, frame_only);
  EXPECT_NE(read(frame_only, 10, 12, 15), "LOAD SAVED GAME");

  // The machine's read is of what the program drew, cell for cell.
  text_grid with{};
  ASSERT_EQ(read_screen_text(*r.box, with), screen_text_trouble::none);
  EXPECT_EQ(read(with, 10, 12, 15), "LOAD SAVED GAME");
  for (std::size_t i = 0; i < with.size(); ++i) {
    ASSERT_EQ(with[i].code, without[i].code) << "cell " << i;
    ASSERT_EQ(with[i].ink, without[i].ink) << "cell " << i;
    ASSERT_EQ(with[i].paper, without[i].paper) << "cell " << i;
  }

  // Hidden again, nothing is over the frame and the read is the frame's.
  hand.hide();
  std::ranges::copy(*before, screen.writable_pixels().begin());
  hand.compose(screen.writable_pixels(), screen.writable_cover());
  text_grid after{};
  ASSERT_EQ(read_screen_text(*r.box, after), screen_text_trouble::none);
  EXPECT_EQ(read(after, 10, 12, 15), "LOAD SAVED GAME");
}

TEST(ScreenText, ACoverWithNothingInItIsTheFrame) {
  const program_font font = make_font();
  auto pixels = std::make_unique<frame>();
  draw(*pixels, font, 3, 5, "STR 18(42)", 15, 1);

  const frame_cover nothing{};
  text_grid grid{};
  read_text_cells(*pixels, font, grid, {}, &nothing);
  EXPECT_EQ(read(grid, 3, 5, 10), "STR 18(42)");
}

TEST(ScreenTextOnAMachine, ReadingChangesNothing) {
  rig r;
  r.load_baseline();
  r.install(make_font());
  const state_hashes before = hash_state(*r.box);

  text_grid grid{};
  (void)read_screen_text(*r.box, grid);

  EXPECT_TRUE(hash_state(*r.box) == before);
}

// --- On Curse of the Azure Bonds (#555) -------------------------------------
//
// The same table of sixty-four 8x8 glyphs, through Curse's own far pointer.

TEST(ScreenTextOnCurse, ReadsTheScreenThroughItsOwnFontPointer) {
  rig r;
  sha256_digest curse;
  ASSERT_TRUE(parse_digest(
      "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd",
      curse));
  r.load(curse);
  const program_font font = make_font();
  // Curse's data segment, and the far pointer in it.
  constexpr std::uint32_t curse_dgroup = 0xABE0;
  constexpr std::uint16_t curse_font_pointer = 0x65AE;
  const std::span<std::uint8_t> ram = r.box->memory().ram();
  const std::uint32_t glyphs = std::uint32_t{glyph_segment} * 16U;
  for (std::size_t i = 0; i < font.size(); ++i) {
    ram[glyphs + i] = font[i];
  }
  const std::uint32_t at =
      (std::uint32_t{image_segment} * 16U) + curse_dgroup + curse_font_pointer;
  ram[at + 2] = static_cast<std::uint8_t>(glyph_segment & 0xFFU);
  ram[at + 3] = static_cast<std::uint8_t>(glyph_segment >> 8U);
  draw(r.box->display().writable_pixels(), font, 0, 24, "CHOOSE A FUNCTION", 13,
       0);

  text_grid grid{};
  ASSERT_EQ(read_screen_text(*r.box, grid), screen_text_trouble::none);
  EXPECT_EQ(read(grid, 0, 24, 17), "CHOOSE A FUNCTION");
}

}  // namespace
}  // namespace amberfolio::machine
