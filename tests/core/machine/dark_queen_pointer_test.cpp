// SPDX-License-Identifier: AGPL-3.0-only
//
// The Dark Queen of Krynn's own pointer (dark_queen_pointer.h, #698): what
// it lies over is in the frame's cover, and the screen's text reads through
// it.
//
// `pointing` does to the machine what the program does: keeps what is under
// the pointer in its data segment, four columns apart to a strip, and draws
// the pointer over it in video memory. The addresses are restated here
// (seam_dark_queen_rig.h says why), and the pointer and the glyphs are this
// project's own.

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/font.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/renderer.h"
#include "amberfolio/machine/screen_text.h"
#include "gtest/gtest.h"
#include "seam_dark_queen_rig.h"

namespace amberfolio::machine {
namespace {

using dark_queen_rig::data_segment;

constexpr std::uint16_t data_font = 0x93DE;
constexpr std::uint16_t data_kept = 0xCA45;
constexpr std::uint16_t data_left = 0xCB75;
constexpr std::uint16_t data_right = 0xCB7C;
constexpr std::uint16_t data_mask = 0xCB94;
constexpr std::uint16_t data_shape = 0xCC94;
constexpr std::uint16_t data_top = 0xCD94;
constexpr std::uint16_t data_left_out = 0xCD96;
constexpr std::uint16_t data_rows = 0xCDA2;

constexpr int side = 16;
constexpr int screen_width = 320;
constexpr int screen_height = 200;
constexpr std::uint8_t paper = 7;
constexpr std::uint8_t ink = 12;
constexpr std::uint8_t pointer_colour = 0x5A;

/// Whether the pointer has a pixel there: an arrow, its point at the top
/// left.
[[nodiscard]] constexpr bool solid(int column, int row) {
  return column <= row && column + row < 20;
}

struct pointing : dark_queen_rig::rig {
  pointing()
      : rig("automap"),
        video(std::make_unique<ega>(*box)),
        render(*box, *video) {
    box->attach(*video);
    mode_x();
    install_the_font();
    for (int row = 0; row < side; ++row) {
      for (int column = 0; column < side; ++column) {
        const int at = ((column % 4) * 64) + (row * 4) + (column / 4);
        put(data_segment, static_cast<std::uint16_t>(data_mask + at),
            solid(column, row) ? 0x00 : 0xFF);
        put(data_segment, static_cast<std::uint16_t>(data_shape + at),
            solid(column, row) ? pointer_colour : 0x00);
      }
    }
    for (int y = 0; y < screen_height; ++y) {
      for (int x = 0; x < screen_width; ++x) {
        plot(x, y, paper);
      }
    }
  }

  void mode_x() const {
    put_word(data_segment, dark_queen_rig::data_video_kind, 0x0F);
    set(ega::graphics_index_port, 5, 0x40);
    set(ega::graphics_index_port, 8, 0xFF);
    set(ega::sequencer_index_port, 4, 0x06);
    set(ega::crtc_index_port, ega::crtc_underline_index, 0x00);
    set(ega::crtc_index_port, ega::crtc_mode_index, 0xE3);
  }

  /// Twelve rows a glyph by its ASCII, of which these eight are drawn.
  void install_the_font() const {
    constexpr std::array<unsigned, 8> rows_drawn{0, 1, 3, 4, 6, 8, 9, 10};
    for (unsigned glyph = 0; glyph < 96; ++glyph) {
      for (unsigned row = 0; row < rows_drawn.size(); ++row) {
        put(data_segment,
            static_cast<std::uint16_t>(data_font + (glyph * 12) +
                                       rows_drawn[row]),
            font::glyphs()[((glyph + ' ') * font::glyph_height) + row]);
      }
    }
  }

  void set(std::uint16_t port, std::uint8_t index, std::uint8_t value) const {
    video->write_port(port, index);
    video->write_port(static_cast<std::uint16_t>(port + 1), value);
  }

  void plot(int x, int y, std::uint8_t colour) const {
    set(ega::sequencer_index_port, 2, static_cast<std::uint8_t>(1 << (x % 4)));
    video->write_memory(static_cast<std::uint32_t>(0xA0000 + (y * 80) + x / 4),
                        colour);
  }
  [[nodiscard]] std::uint8_t pixel(int x, int y) const {
    return video->color_byte(static_cast<std::uint32_t>((y * 320) + x));
  }

  void write(int x0, int y0, std::string_view text) const {
    for (const char each : text) {
      for (int y = 0; y < 8; ++y) {
        const std::uint8_t bits =
            font::glyphs()[(static_cast<std::size_t>(each) *
                            font::glyph_height) +
                           static_cast<std::size_t>(y)];
        for (int x = 0; x < 8; ++x) {
          plot(x0 + x, y0 + y, ((bits >> (7 - x)) & 1) != 0 ? ink : paper);
        }
      }
      x0 += 8;
    }
  }

  void put_signed(std::uint16_t offset, int value) const {
    put_word(data_segment, offset, static_cast<std::uint16_t>(value));
  }

  /// The pointer's top left pixel at `left`, `top`, on or off the screen:
  /// what is on it is kept and then drawn over.
  void show_pointer(int left, int top) const {
    const int left_out = left < 0 ? -left : 0;
    const int top_out = top < 0 ? -top : 0;
    const int right = left + side > screen_width ? screen_width - left : side;
    const int bottom = top + side > screen_height ? screen_height - top : side;
    put_signed(data_left, left);
    put_signed(data_top, top);
    put_signed(data_left_out, left_out);
    put_signed(data_right, right);
    put_signed(data_rows, bottom - top_out);
    const int a_row = (right - left_out + 3) / 4;
    for (int row = top_out; row < bottom; ++row) {
      for (int column = left_out; column < right; ++column) {
        const int x = column - left_out;
        put(data_segment,
            static_cast<std::uint16_t>(data_kept + ((x % 4) * 64) +
                                       ((row - top_out) * a_row) + (x / 4)),
            pixel(left + column, top + row));
      }
    }
    for (int row = top_out; row < bottom; ++row) {
      for (int column = left_out; column < right; ++column) {
        if (solid(column, row)) {
          plot(left + column, top + row, pointer_colour);
        }
      }
    }
  }

  void compose() { render.on_deadline(0); }

  /// The whole screen as text, a line to a row.
  [[nodiscard]] std::string text() const {
    text_grid grid{};
    EXPECT_EQ(read_screen_text(*box, grid), screen_text_trouble::none);
    std::string out;
    for (std::size_t i = 0; i < grid.size(); ++i) {
      const std::uint8_t code = grid[i].code;
      out += code < ' ' ? '#' : static_cast<char>(code);
      if (i % text_columns == text_columns - 1) {
        out += '\n';
      }
    }
    return out;
  }

  std::unique_ptr<ega> video;
  renderer render;
};

[[nodiscard]] std::vector<std::uint8_t> frame_of(const pointing& at) {
  const auto pixels = at.box->display().pixels();
  return {pixels.begin(), pixels.end()};
}

/// Text on the grid and off it, in every corner and in the middle.
void write_a_screen(const pointing& at) {
  at.write(0, 0, "PICK RACE");
  at.write(248, 0, "THE RIGHT");
  at.write(24, 32, "QUALINESTI ELF");
  at.write(24, 43, "HALF-ELF");
  at.write(24, 54, "MOUNTAIN DWARF");
  at.write(0, 192, "DONE");
  at.write(256, 192, "THE LAST");
}

TEST(DarkQueenPointer, TheTextIsTheSameWithThePointerOnAWordAsOffIt) {
  constexpr std::array<std::array<int, 2>, 9> places{{{20, 40},
                                                      {21, 41},
                                                      {22, 50},
                                                      {23, 30},
                                                      {0, 0},
                                                      {-3, -2},
                                                      {-6, 188},
                                                      {309, -5},
                                                      {310, 190}}};
  pointing without;
  write_a_screen(without);
  without.compose();
  const std::string whole = without.text();
  ASSERT_NE(whole.find("QUALINESTI ELF"), std::string::npos);
  ASSERT_NE(whole.find("MOUNTAIN DWARF"), std::string::npos);
  ASSERT_EQ(without.box->display().covered().width, 0U);

  for (const auto& [left, top] : places) {
    SCOPED_TRACE(std::to_string(left) + "," + std::to_string(top));
    pointing with;
    write_a_screen(with);
    with.show_pointer(left, top);
    with.compose();
    EXPECT_EQ(with.text(), whole);

    // The frame a host shows keeps the pointer, and what is said to be
    // under it is the picture, pixel for pixel.
    EXPECT_NE(frame_of(with), frame_of(without));
    const frame_cover& cover = with.box->display().covered();
    ASSERT_NE(cover.width, 0U);
    for (unsigned y = 0; y < frame_height; ++y) {
      for (unsigned x = 0; x < frame_width; ++x) {
        const std::size_t at = (std::size_t{y} * frame_width) + x;
        ASSERT_EQ(
            cover.has(x, y) ? cover.at(x, y) : with.box->display().pixels()[at],
            without.box->display().pixels()[at])
            << x << "," << y;
      }
    }
  }
}

TEST(DarkQueenPointer, WhatIsKeptOfAnotherPictureIsNotBelieved) {
  // The program keeps what is under the pointer on the page it is about to
  // show, and the frame is still of the one before.
  pointing r;
  r.write(24, 32, "QUALINESTI ELF");
  r.show_pointer(24, 32);
  r.write(24, 32, "MOUNTAIN DWARF");
  r.compose();
  EXPECT_EQ(r.box->display().covered().width, 0U);
  EXPECT_NE(r.text().find("MOUNTAIN DWARF"), std::string::npos);
}

TEST(DarkQueenPointer, APointerOffTheScreenCoversNothing) {
  pointing r;
  r.show_pointer(24, 32);
  r.compose();
  ASSERT_NE(r.box->display().covered().width, 0U);

  // Half taken off, the frame is the pointer or what is under it.
  for (int y = 32; y < 40; ++y) {
    for (int x = 24; x < 40; ++x) {
      r.plot(x, y, paper);
    }
  }
  r.compose();
  EXPECT_NE(r.box->display().covered().width, 0U);

  r.put_signed(data_rows, 0);
  r.compose();
  EXPECT_EQ(r.box->display().covered().width, 0U);
}

TEST(DarkQueenPointer, WordsThatAreNoPlaceOnTheScreenCoverNothing) {
  struct change {
    std::uint16_t offset;
    int value;
  };
  for (const auto& [offset, value] :
       {change{.offset = data_rows, .value = 17},
        change{.offset = data_rows, .value = -1},
        change{.offset = data_right, .value = 17},
        change{.offset = data_right, .value = 0},
        change{.offset = data_left_out, .value = -1},
        change{.offset = data_left, .value = 0x7FFF},
        change{.offset = data_left, .value = -0x8000},
        change{.offset = data_top, .value = 0x7FFF},
        change{.offset = data_top, .value = -0x8000},
        change{.offset = dark_queen_rig::data_video_kind, .value = 5}}) {
    SCOPED_TRACE(offset);
    pointing r;
    r.show_pointer(24, 32);
    r.put_signed(offset, value);
    r.compose();
    EXPECT_EQ(r.box->display().covered().width, 0U);
  }
}

TEST(DarkQueenPointer, IsLookedForInNoOtherProgram) {
  pointing r;
  r.show_pointer(24, 32);
  sha256_digest other;
  ASSERT_TRUE(parse_digest(known_editions().front().fingerprint, other));
  r.box->seams().loaded(other, image_load_segment);
  r.compose();
  EXPECT_EQ(r.box->display().covered().width, 0U);
}

}  // namespace
}  // namespace amberfolio::machine
