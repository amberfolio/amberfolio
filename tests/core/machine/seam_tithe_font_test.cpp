// SPDX-License-Identifier: AGPL-3.0-only
//
// The lettering seams on The Candle Tithe (seam_tithe_font.cpp), and the read
// of the text on its screen (screen_text.h), which knows the program's font
// and the face over it.

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/screen_text.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_face.h"
#include "gtest/gtest.h"
#include "seam_tithe_rig.h"

namespace amberfolio::machine {
namespace {

using namespace tithe_rig;  // NOLINT(google-build-using-namespace)
using rows = std::array<std::uint8_t, 8>;

constexpr rows untouched{0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};

struct lettering : rig {
  explicit lettering(std::string_view seam = "font-sans") : rig(seam) {}

  /// The rows the program goes on to draw for `glyph`.
  [[nodiscard]] rows drawn(std::uint8_t glyph) const {
    put(block_segment, at_glyph, glyph);
    for (unsigned i = 0; i < untouched.size(); ++i) {
      put(block_segment, static_cast<std::uint16_t>(at_glyph_rows + i),
          untouched[i]);
    }
    step_at(glyph_ready);
    rows out{};
    for (unsigned i = 0; i < out.size(); ++i) {
      out[i] =
          byte(block_segment, static_cast<std::uint16_t>(at_glyph_rows + i));
    }
    return out;
  }
  [[nodiscard]] static rows of(text_face::face which, unsigned glyph) {
    rows out{};
    for (unsigned i = 0; i < out.size(); ++i) {
      out[i] = text_face::row(which, glyph, i);
    }
    return out;
  }
};

TEST(TitheFont, EachFaceHasItsRowsDrawn) {
  const lettering sans;
  sans.arm();
  EXPECT_EQ(sans.drawn('A' % 64), lettering::of(text_face::face::sans, 1));
  EXPECT_EQ(sans.drawn('7'), lettering::of(text_face::face::sans, '7'));
  const lettering chisel("font-chisel");
  chisel.arm();
  EXPECT_EQ(chisel.drawn('A' % 64), lettering::of(text_face::face::chisel, 1));
}

TEST(TitheFont, ThePicturesInTheFontAreLeftAlone) {
  const lettering r;
  r.arm();
  for (const std::uint8_t glyph : std::array<std::uint8_t, 10>{
           0x00, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x24, 0x25, 0x40, 0xFF}) {
    EXPECT_EQ(r.drawn(glyph), untouched) << int{glyph};
  }
}

TEST(TitheFont, OffAndAnUnknownBlockAreTheProgramsRows) {
  const lettering r;
  EXPECT_EQ(r.drawn(1), untouched);
  r.arm();
  r.put(block_segment, 0, 'X');
  EXPECT_EQ(r.drawn(1), untouched);
}

TEST(TitheFont, TheScreenIsDrawnAgainOnceWhenItIsSwitchedOnAndWhenOff) {
  const lettering r;
  r.wait(2);
  EXPECT_EQ(r.calls_of(redraw_screen), 0U);
  r.arm();
  r.wait(3);
  EXPECT_EQ(r.calls_of(redraw_screen), 1U);

  static_cast<void>(r.drawn(1));
  ASSERT_EQ(r.box->seams().disable(r.id), seam_reason::none);
  EXPECT_TRUE(r.box->seams().armed(r.id)) << "its letters are on the screen";
  EXPECT_EQ(r.drawn(1), untouched);
  r.wait(3);
  EXPECT_EQ(r.calls_of(redraw_screen), 2U);
  EXPECT_FALSE(r.box->seams().armed(r.id));
}

TEST(TitheFont, TheScreenItHasDrawnAgainIsInTheFace) {
  // The redraw is the seam's own call, and the glyphs of it pass the same
  // place: a jump there, and a return from it.
  const lettering r;
  r.put(block_segment, redraw_screen, 0xEB);
  r.put(block_segment, redraw_screen + 1,
        static_cast<std::uint8_t>(glyph_ready - (redraw_screen + 2)));
  r.put(block_segment, glyph_ready, far_return);
  r.put(block_segment, at_glyph, 1);
  r.arm();
  r.wait();
  EXPECT_EQ(r.byte(block_segment, at_glyph_rows + 1),
            text_face::row(text_face::face::sans, 1, 1));
  EXPECT_EQ(r.byte(block_segment, at_glyph_rows + 3),
            text_face::row(text_face::face::sans, 1, 3));
}

TEST(TitheFont, APageOverTheScreenIsNotDrawnOver) {
  const lettering r;
  r.put(block_segment, at_covered, page_over_all);
  r.arm();
  r.wait(2);
  EXPECT_EQ(r.calls_of(redraw_screen), 0U);
}

// --- The text on the screen -------------------------------------------------

struct reading : lettering {
  using lettering::lettering;

  /// `text` in cells from (`column`, `row`), out of `table`.
  template <typename RowOf>
  void draw(unsigned column, unsigned row, std::string_view text,
            std::uint8_t ink, RowOf row_of) const {
    for (const char character : text) {
      const unsigned glyph = static_cast<unsigned char>(character) % 64U;
      for (unsigned y = 0; y < 8; ++y) {
        const unsigned bits = row_of(glyph, y);
        for (unsigned x = 0; x < 8; ++x) {
          put_pixel((column * 8) + x, (row * 8) + y,
                    ((bits << x) & 0x80U) != 0 ? ink : std::uint8_t{0});
        }
      }
      ++column;
    }
  }
  [[nodiscard]] std::string read(unsigned column, unsigned row,
                                 unsigned count) const {
    show();
    text_grid grid{};
    EXPECT_EQ(read_screen_text(*box, grid), screen_text_trouble::none);
    std::string out;
    for (unsigned i = 0; i < count; ++i) {
      const std::uint8_t code = grid[(row * 40) + column + i].code;
      out += code < 0x80 ? static_cast<char>(code) : '?';
    }
    return out;
  }
};

TEST(TitheScreenText, IsReadInTheProgramsFontAndInTheFace) {
  const reading r;
  r.draw(1, 24, "MOVE LOOK CAMP", 7, [&r](unsigned glyph, unsigned y) {
    return unsigned{
        r.byte(font_segment, static_cast<std::uint16_t>((glyph * 8) + y))};
  });
  EXPECT_EQ(r.read(1, 24, 14), "MOVE LOOK CAMP");
  r.arm();
  r.draw(3, 4, "EDDA", 14, [](unsigned glyph, unsigned y) {
    return unsigned{text_face::row(text_face::face::sans, glyph, y)};
  });
  EXPECT_EQ(r.read(3, 4, 4), "EDDA");
  EXPECT_EQ(r.read(1, 24, 14), "MOVE LOOK CAMP") << "and what was there";
}

TEST(TitheScreenText, APictureInTheFontIsNotText) {
  // The spent part of a health bar: five rows of one colour on another,
  // which is the font's backslash with its bottom row blanked out.
  constexpr unsigned backslash = 0x1C;
  const reading r;
  for (unsigned y = 0; y < 7; ++y) {
    r.put(font_segment, static_cast<std::uint16_t>((backslash * 8) + y),
          y == 0 || y == 6 ? 0xFF : 0x00);
  }
  const auto own = [&r](unsigned glyph, unsigned y) {
    return unsigned{
        r.byte(font_segment, static_cast<std::uint16_t>((glyph * 8) + y))};
  };
  r.draw(26, 10, "ABBOT", 12, own);
  for (unsigned y = 0; y < 8; ++y) {
    for (unsigned x = 0; x < 24; ++x) {
      r.put_pixel((30 * 8) + x, (11 * 8) + y, y >= 1 && y <= 5 ? 17 : 0);
    }
  }
  EXPECT_EQ(r.read(26, 10, 5), "ABBOT");
  EXPECT_EQ(r.read(30, 11, 3), std::string(3, '\0'));
}

TEST(TitheScreenText, BeforeTheProgramHasAFontThereIsNone) {
  const reading r;
  r.put_word(block_segment, at_font + 2, 0);
  text_grid grid{};
  EXPECT_EQ(read_screen_text(*r.box, grid), screen_text_trouble::no_font);
}

}  // namespace
}  // namespace amberfolio::machine
