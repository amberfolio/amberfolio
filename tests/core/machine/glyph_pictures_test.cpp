// SPDX-License-Identifier: AGPL-3.0-only
//
// Lettering that is pictures (glyph_pictures.h): Treasures of the Savage
// Frontier's glyphs and the paper under them, and the screen read back from
// the two. The glyphs and the paper here are this project's own.

#include "amberfolio/machine/glyph_pictures.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/font.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/screen_text.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

using glyph_pictures::glyph;

constexpr std::uint16_t dgroup = 0xC3E;
constexpr std::uint16_t glyphs_pointer = 0x7032;
constexpr std::uint16_t paper_pointer = 0x702E;
constexpr std::uint16_t glyphs_segment = 0x4000;
constexpr std::uint16_t paper_segment = 0x5000;

/// This project's own font as the program keeps a glyph: its rows, one byte
/// a pixel.
[[nodiscard]] glyph letter(unsigned index) {
  std::array<std::uint8_t, text_cell_pixels> rows{};
  const std::size_t code = index < 32 ? index + 0x40 : index;
  for (std::size_t row = 0; row < rows.size() - 1; ++row) {
    rows[row] = static_cast<std::uint8_t>(
        font::glyphs()[(code * font::glyph_height) + row] & 0xFEU);
  }
  return glyph_pictures::pictured(rows);
}

/// A paper of many colours, none of them a text's.
[[nodiscard]] constexpr std::uint8_t texture(unsigned x, unsigned y) {
  return static_cast<std::uint8_t>(0x60U + (((x * 7U) + (y * 13U)) % 23U));
}

class treasures_screen {
 public:
  treasures_screen() : box_(std::make_unique<machine>(memory_layout::pc)) {
    sha256_digest digest;
    EXPECT_TRUE(
        parse_digest(treasures_of_the_savage_frontier.fingerprint, digest));
    box_->seams().loaded(digest, image_load_segment);
  }

  void install(bool with_paper = true) {
    for (unsigned index = 0; index < program_font_glyphs; ++index) {
      const glyph picture = letter(index);
      for (unsigned i = 0; i < picture.size(); ++i) {
        ram()[linear(glyphs_segment, 0x1BU + (index * 64U) + i)] = picture[i];
      }
    }
    point_at(glyphs_pointer, glyphs_segment);
    if (!with_paper) {
      return;
    }
    for (unsigned y = 0; y < glyph_pictures::paper_lines; ++y) {
      for (unsigned x = 0; x < frame_width; ++x) {
        ram()[linear(paper_segment, 0x1BU + (y * frame_width) + x)] =
            texture(x, y);
      }
    }
    point_at(paper_pointer, paper_segment);
  }

  /// What the program's region clear leaves: the paper, and black below it.
  void clear() {
    for (unsigned y = 0; y < frame_height; ++y) {
      for (unsigned x = 0; x < frame_width; ++x) {
        put(x, y, y < glyph_pictures::paper_lines ? texture(x, y) : 0);
      }
    }
  }

  /// `words` at pixel `x`, `y`, as the program draws them.
  void draw(unsigned x, unsigned y, std::string_view words,
            std::uint8_t colour) {
    for (const char ch : words) {
      const glyph picture = letter(static_cast<unsigned char>(ch) % 64U);
      for (unsigned i = 0; i < picture.size(); ++i) {
        if (picture[i] != glyph_pictures::clear) {
          put(x + (i % 8U), y + (i / 8U),
              picture[i] == glyph_pictures::ink ? colour : std::uint8_t{0});
        }
      }
      x += text_cell_pixels;
    }
  }

  void put(unsigned x, unsigned y, std::uint8_t colour) {
    box_->display().writable_pixels()[(std::size_t{y} * frame_width) + x] =
        colour;
  }

  [[nodiscard]] screen_text_trouble read(text_grid& out) const {
    return read_screen_text(*box_, out);
  }

 private:
  [[nodiscard]] std::span<std::uint8_t> ram() { return box_->memory().ram(); }
  [[nodiscard]] static std::size_t linear(std::uint16_t segment,
                                          std::uint32_t offset) {
    return (std::size_t{segment} * 16U) + offset;
  }
  void point_at(std::uint16_t pointer, std::uint16_t segment) {
    const std::size_t at = linear(
        static_cast<std::uint16_t>(image_load_segment + dgroup), pointer);
    ram()[at] = 0;
    ram()[at + 1] = 0;
    ram()[at + 2] = static_cast<std::uint8_t>(segment & 0xFFU);
    ram()[at + 3] = static_cast<std::uint8_t>(segment >> 8U);
  }

  std::unique_ptr<machine> box_;
};

[[nodiscard]] std::string words(const text_grid& grid, unsigned column,
                                unsigned row, unsigned count) {
  std::string out;
  for (unsigned i = 0; i < count; ++i) {
    out += static_cast<char>(
        grid[(std::size_t{row} * text_columns) + column + i].code);
  }
  return out;
}

TEST(GlyphPictures, AShadowIsBelowAndToTheRightOfTheInk) {
  // One bit, and the three pixels it shades.
  const std::array<std::uint8_t, text_cell_pixels> bits{0x40, 0, 0, 0,
                                                        0,    0, 0, 0};
  const glyph picture = glyph_pictures::pictured(bits);
  EXPECT_EQ(picture[1], glyph_pictures::ink);
  EXPECT_EQ(picture[2], glyph_pictures::shadow);
  EXPECT_EQ(picture[9], glyph_pictures::shadow);
  EXPECT_EQ(picture[10], glyph_pictures::shadow);
  EXPECT_EQ(picture[0], glyph_pictures::clear);
  EXPECT_EQ(picture[3], glyph_pictures::clear);
  EXPECT_EQ(picture[17], glyph_pictures::clear);
}

TEST(GlyphPictures, AFaceReplacesItsLettersAndNoOther) {
  glyph_pictures::glyph_set glyphs{};
  for (glyph& each : glyphs) {
    each.fill(0x55);
  }
  glyph_pictures::apply(text_face::face::sans, glyphs);
  for (unsigned index = 0; index < glyphs.size(); ++index) {
    EXPECT_EQ(glyphs[index][0] == 0x55, !text_face::replaces(index)) << index;
  }
  glyph_pictures::glyph_set same{};
  glyph_pictures::apply(text_face::face::program, same);
  EXPECT_EQ(same, glyph_pictures::glyph_set{});
}

TEST(GlyphPictures, NothingIsReadBeforeTheGlyphsAreThere) {
  const treasures_screen r;
  text_grid grid{};
  EXPECT_EQ(r.read(grid), screen_text_trouble::no_font);
}

TEST(GlyphPictures, TextOnThePaperIsRead) {
  treasures_screen r;
  r.install();
  r.clear();
  r.draw(8, 40, "THE PARTY IS 12", 0x0A);

  text_grid grid{};
  ASSERT_EQ(r.read(grid), screen_text_trouble::none);
  EXPECT_EQ(words(grid, 0, 5, 17), " THE PARTY IS 12 ");
  // The paper is of many colours, and is said to be black; a run is one run.
  const text_cell& t = grid[(5U * text_columns) + 1];
  EXPECT_EQ(t.ink, 0x0A);
  EXPECT_EQ(t.paper, 0);
  EXPECT_EQ(grid[(5U * text_columns) + 4].paper, 0);
}

TEST(GlyphPictures, TextOnBlackAndABlockAreRead) {
  treasures_screen r;
  r.install();
  r.clear();
  r.draw(0, 192, "SELECT", 0x0F);
  // A block: the cell one colour, the letter in black with no shadow.
  for (unsigned y = 48; y < 56; ++y) {
    for (unsigned x = 80; x < 96; ++x) {
      const glyph picture = letter(static_cast<unsigned>("OK"[(x - 80) / 8]) %
                                   program_font_glyphs);
      r.put(x, y,
            picture[((y % 8U) * 8U) + (x % 8U)] == glyph_pictures::ink ? 0
                                                                       : 0x0E);
    }
  }
  text_grid grid{};
  ASSERT_EQ(r.read(grid), screen_text_trouble::none);
  EXPECT_EQ(words(grid, 0, 24, 6), "SELECT");
  EXPECT_EQ(words(grid, 10, 6, 2), "OK");
  EXPECT_EQ(grid[(6U * text_columns) + 10].paper, 0x0E);
}

TEST(GlyphPictures, ALineOfTheMessageWindowIsOffTheGrid) {
  treasures_screen r;
  r.install();
  r.clear();
  r.draw(8, 138, "A FIRST LINE.", 0x0A);
  r.draw(8, 147, "A SECOND", 0x0A);
  r.draw(8, 174, "THE FIFTH", 0x0A);
  text_grid grid{};
  ASSERT_EQ(r.read(grid), screen_text_trouble::none);
  EXPECT_EQ(words(grid, 1, 17, 13), "A FIRST LINE.");
  EXPECT_EQ(words(grid, 1, 18, 8), "A SECOND");
  EXPECT_EQ(words(grid, 1, 22, 9), "THE FIFTH");
}

TEST(GlyphPictures, WithoutAPaperTheProgramClearsToBlack) {
  treasures_screen r;
  r.install(false);
  r.draw(8, 40, "A FIGHT", 0x0F);
  text_grid grid{};
  ASSERT_EQ(r.read(grid), screen_text_trouble::none);
  EXPECT_EQ(words(grid, 1, 5, 7), "A FIGHT");
}

TEST(GlyphPictures, APictureIsNoText) {
  treasures_screen r;
  r.install();
  r.clear();
  // The shape of a letter with no shadow, on something not the paper.
  for (unsigned y = 80; y < 88; ++y) {
    for (unsigned x = 80; x < 88; ++x) {
      const glyph picture = letter(1);
      r.put(x, y,
            picture[((y % 8U) * 8U) + (x % 8U)] == glyph_pictures::ink
                ? 0x33
                : static_cast<std::uint8_t>(0x40U + x));
    }
  }
  text_grid grid{};
  ASSERT_EQ(r.read(grid), screen_text_trouble::none);
  EXPECT_EQ(grid[(10U * text_columns) + 10].code, cell_not_text);
}

}  // namespace
}  // namespace amberfolio::machine
