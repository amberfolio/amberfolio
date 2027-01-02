// SPDX-License-Identifier: AGPL-3.0-only
//
// The picture a host shows (presentation.h, #718, #719), over frames this
// test draws itself: a border of three made-up cells, and a street of one
// made-up wall laid out in memory where the program keeps its own.

#include "amberfolio/machine/presentation.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include "amberfolio/machine/clock.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/log.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/mouse.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/street_reader.h"
#include "amberfolio/machine/street_view.h"
#include "amberfolio/machine/street_walk.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr unsigned cell = 8;

/// A frame of the program's, by cells.
struct screen {
  std::array<std::uint8_t, frame_pixels> pixels{};

  /// The three cells of the border: none a single colour, no two alike.
  void corner(unsigned column, unsigned row) { put(column, row, 9, 1, 0); }
  void along(unsigned column, unsigned row) { put(column, row, 7, 0, 1); }
  void down(unsigned column, unsigned row) { put(column, row, 7, 1, 0); }

  void blank(unsigned column, unsigned row) { put(column, row, 15, 0, 0); }

  void put(unsigned column, unsigned row, std::uint8_t colour, unsigned by_x,
           unsigned by_y) {
    for (unsigned y = 0; y < cell; ++y) {
      for (unsigned x = 0; x < cell; ++x) {
        at((column * cell) + x, (row * cell) + y) =
            ((x * by_x) + (y * by_y)) % 4 == 1 ? 15 : colour;
      }
    }
  }
  [[nodiscard]] std::uint8_t& at(unsigned x, unsigned y) {
    return pixels[(std::size_t{y} * frame_width) + x];
  }

  /// Everything that is not border, each pixel its own business.
  void fill_with_content() {
    for (unsigned y = 0; y < frame_height; ++y) {
      for (unsigned x = 0; x < frame_width; ++x) {
        at(x, y) = static_cast<std::uint8_t>(((x * 7) + (y * 13)) % 16);
      }
    }
  }
  void border(unsigned foot) {
    for (unsigned column = 1; column < 39; ++column) {
      along(column, 0);
      along(column, foot);
    }
    for (unsigned row = 1; row < foot; ++row) {
      down(0, row);
      down(39, row);
    }
    for (const unsigned row : {0U, foot}) {
      corner(0, row);
      corner(39, row);
    }
  }
  /// A panel's side from the top edge down to `foot`, and the edge under it.
  void divider(unsigned column, unsigned foot, unsigned under_from,
               unsigned under_to) {
    corner(column, 0);
    for (unsigned row = 1; row < foot; ++row) {
      down(column, row);
    }
    for (unsigned x = under_from; x < under_to; ++x) {
      along(x, foot);
    }
    corner(column, foot);
  }
};

/// How a border that is not the same all along is put together, as some of the
/// games after the first have them: two pictures of a length along in turn,
/// two of a length down, a picture of its own for each corner and each place
/// a divider meets the edge.
struct fancy_screen : screen {
  void along_in_turn(unsigned row) {
    for (unsigned column = 1; column < 39; ++column) {
      if (column % 5 == 2) {
        put(column, row, 6, 2, 1);
      } else {
        along(column, row);
      }
    }
  }
  void down_in_turn(unsigned column, unsigned from, unsigned to) {
    for (unsigned row = from; row < to; ++row) {
      if (row % 3 == 0) {
        put(column, row, 6, 1, 2);
      } else {
        down(column, row);
      }
    }
  }
  void adventure() {
    fill_with_content();
    for (const unsigned row : {0U, 16U, 23U}) {
      along_in_turn(row);
    }
    for (const unsigned column : {0U, 39U}) {
      down_in_turn(column, 1, 16);
      down_in_turn(column, 17, 23);
    }
    down_in_turn(16, 1, 16);
    put(0, 0, 1, 1, 1);
    put(39, 0, 2, 1, 1);
    put(0, 16, 3, 1, 1);
    put(39, 16, 4, 1, 1);
    put(0, 23, 5, 1, 1);
    put(39, 23, 8, 1, 1);
    put(16, 0, 10, 1, 1);
    put(16, 16, 11, 1, 1);
  }
};

using wide =
    std::array<std::uint8_t, std::size_t{wide_picture_width} * frame_height>;

[[nodiscard]] std::uint8_t at(const wide& picture, unsigned x, unsigned y) {
  return picture[(std::size_t{y} * wide_picture_width) + x];
}

// --- The border --------------------------------------------------------------

TEST(Presentation, AFrameWithoutABorderGoesInTheMiddle) {
  screen title;
  title.fill_with_content();
  const picture_border border = find_border(title.pixels);
  EXPECT_FALSE(border.present);
  wide out{};
  widen_frame(title.pixels, border, 16, out);
  EXPECT_EQ(at(out, 51, 100), 16);
  EXPECT_EQ(at(out, 52, 100), title.at(0, 100));
  EXPECT_EQ(at(out, 371, 100), title.at(319, 100));
  EXPECT_EQ(at(out, 372, 100), 16);
}

TEST(Presentation, ABlankScreenHasNoBorder) {
  const screen blank;
  EXPECT_FALSE(find_border(blank.pixels).present);
}

TEST(Presentation, AScreenInOneBoxGrowsToTheRight) {
  screen menu;
  menu.fill_with_content();
  menu.border(23);
  const picture_border border = find_border(menu.pixels);
  ASSERT_TRUE(border.present);
  EXPECT_EQ(border.foot, 23);
  EXPECT_EQ(border.divider, 0);
  wide out{};
  widen_frame(menu.pixels, border, 16, out);
  // The content where it was, paper beside it, the side at the edge, and
  // the top edge all the way along.
  EXPECT_EQ(at(out, 100, 60), menu.at(100, 60));
  EXPECT_EQ(at(out, 320, 60), 0);
  EXPECT_EQ(at(out, 417, 60), menu.at(313, 60));
  for (unsigned x = cell; x < wide_picture_width - cell; ++x) {
    EXPECT_EQ(at(out, x, 1), menu.at(cell, 1)) << x;
  }
  // The row under the box stays at the left.
  EXPECT_EQ(at(out, 300, 196), menu.at(300, 196));
  EXPECT_EQ(at(out, 330, 196), 0);
}

TEST(Presentation, APanelAtTheRightStaysAtTheRight) {
  screen party;
  party.fill_with_content();
  party.border(23);
  party.divider(16, 16, 1, 39);
  const picture_border border = find_border(party.pixels);
  ASSERT_TRUE(border.present);
  EXPECT_EQ(border.divider, 16);
  EXPECT_EQ(border.divider_foot, 16);
  wide out{};
  widen_frame(party.pixels, border, 16, out);
  EXPECT_EQ(at(out, 128 + wide_picture_extra + 30, 60), party.at(158, 60));
  EXPECT_EQ(at(out, 60, 160), party.at(60, 160));
  EXPECT_EQ(at(out, 250, 160), party.at(250, 160));
}

TEST(Presentation, ABorderOfManyPicturesIsFoundToo) {
  fancy_screen party;
  party.adventure();
  const picture_border border = find_border(party.pixels);
  ASSERT_TRUE(border.present);
  EXPECT_EQ(border.foot, 23);
  EXPECT_EQ(border.divider, 16);
  EXPECT_EQ(border.divider_foot, 16);
  EXPECT_EQ(border.shelf, 0);
  wide out{};
  widen_frame(party.pixels, border, 16, out);
  // Where the panel grew the edge goes on as it did before, and the corner
  // and the joint are each in one place.
  for (unsigned column = 16; column < 29; ++column) {
    for (unsigned x = 0; x < cell; ++x) {
      ASSERT_EQ(at(out, (column * cell) + x, 3),
                party.at(((column - 13) * cell) + x, 3))
          << column;
    }
  }
  EXPECT_EQ(at(out, (29 * cell) + 2, 3), party.at((16 * cell) + 2, 3));
  EXPECT_EQ(at(out, (52 * cell) + 2, 3), party.at((39 * cell) + 2, 3));
  // Under the box's foot there is no divider, and the cut is at its side.
  EXPECT_EQ(at(out, (20 * cell) + 2, (23 * cell) + 3),
            party.at((20 * cell) + 2, (23 * cell) + 3));
  EXPECT_EQ(at(out, (52 * cell) + 2, 150), party.at((39 * cell) + 2, 150));
}

TEST(Presentation, AnEdgeNeverGoesOnWithACorner) {
  // The joint of the divider above is among what comes before the cut, and
  // is a picture of the corner in this border.
  screen sheet;
  sheet.fill_with_content();
  sheet.border(23);
  sheet.corner(30, 0);
  const picture_border border = find_border(sheet.pixels);
  ASSERT_TRUE(border.present);
  EXPECT_EQ(border.divider, 0);
  wide out{};
  widen_frame(sheet.pixels, border, 16, out);
  for (unsigned x = 39 * cell; x < 52 * cell; ++x) {
    ASSERT_EQ(at(out, x, 1), sheet.at(cell, 1)) << x;
  }
}

TEST(Presentation, APatternAllOverAPictureIsNoBorder) {
  screen title;
  for (unsigned row = 0; row < 25; ++row) {
    for (unsigned column = 0; column < 40; ++column) {
      title.along(column, row);
    }
  }
  EXPECT_FALSE(find_border(title.pixels).present);
}

TEST(Presentation, APictureAsWideAsTheBoxIsInTheMiddleOfIt) {
  screen journey;
  journey.fill_with_content();
  journey.border(23);
  for (unsigned column = 1; column < 39; ++column) {
    journey.along(column, 16);
  }
  const picture_border border = find_border(journey.pixels);
  ASSERT_TRUE(border.present);
  EXPECT_EQ(border.divider, 0);
  EXPECT_EQ(border.shelf, 16);
  wide out{};
  widen_frame(journey.pixels, border, 17, out);
  for (unsigned x = cell; x < 312; ++x) {
    ASSERT_EQ(at(out, x + 52, 60), journey.at(x, 60)) << x;
  }
  EXPECT_EQ(at(out, 59, 60), 17);
  EXPECT_EQ(at(out, 364, 60), 17);
  EXPECT_EQ(at(out, 3, 60), journey.at(3, 60));
  EXPECT_EQ(at(out, 417, 60), journey.at(313, 60));
  // What is written under it is where it was.
  EXPECT_EQ(at(out, 60, 150), journey.at(60, 150));

  // And words in the same place are no picture: there is paper beside them.
  for (unsigned row = 1; row < 16; ++row) {
    for (const unsigned column : {1U, 38U}) {
      journey.put(column, row, 0, 0, 0);
    }
  }
  EXPECT_EQ(find_border(journey.pixels).shelf, 0);
}

TEST(Presentation, ASelectionsMarginOnTheBorderDoesNotBreakIt) {
  screen party;
  party.fill_with_content();
  party.border(23);
  party.divider(16, 16, 1, 39);
  const picture_border whole = find_border(party.pixels);
  for (unsigned x = 0; x < 40; ++x) {
    party.at(x, (23 * cell) + 7) = 14;
  }
  for (unsigned y = 30; y < 40; ++y) {
    party.at((16 * cell) + 7, y) = 14;
  }
  EXPECT_EQ(find_border(party.pixels), whole);
}

TEST(Presentation, ALineWrittenOverTheSideStaysWhole) {
  screen menu;
  menu.fill_with_content();
  menu.border(23);
  for (unsigned x = 300; x < frame_width; ++x) {
    for (unsigned y = 80; y < 88; ++y) {
      menu.at(x, y) = static_cast<std::uint8_t>((x * y) % 16);
    }
  }
  const picture_border border = find_border(menu.pixels);
  ASSERT_TRUE(border.present);
  wide out{};
  widen_frame(menu.pixels, border, 16, out);
  for (unsigned x = 300; x < frame_width; ++x) {
    EXPECT_EQ(at(out, x, 83), menu.at(x, 83));
  }
  for (unsigned x = 0; x < cell; ++x) {
    EXPECT_EQ(at(out, wide_picture_width - cell + x, 83), menu.at(x, cell + 3));
  }
}

// --- Every width there is -----------------------------------------------------

/// The widths a host may ask for (#724).
[[nodiscard]] std::vector<unsigned> widths() {
  std::vector<unsigned> out;
  for (unsigned across = frame_width; across <= wide_picture_width;
       across += cell) {
    out.push_back(across);
  }
  return out;
}

TEST(Presentation, AWidthIsAnyNumberOfCellsFromTheFramesToTheWidest) {
  for (unsigned across = 0; across < 1000; ++across) {
    const std::vector<unsigned> all = widths();
    EXPECT_EQ(is_picture_width(across),
              std::ranges::find(all, across) != all.end())
        << across;
  }
}

TEST(Presentation, AScreenIsLaidOutTheSameWayAtEveryWidth) {
  screen title;
  title.fill_with_content();
  fancy_screen party;
  party.adventure();
  screen journey;
  journey.fill_with_content();
  journey.border(23);
  for (unsigned column = 1; column < 39; ++column) {
    journey.along(column, 16);
  }
  for (const unsigned across : widths()) {
    SCOPED_TRACE(across);
    const unsigned extra = across - frame_width;
    std::vector<std::uint8_t> out(std::size_t{across} * frame_height);
    const auto now = [&out, across](unsigned x, unsigned y) {
      return out[(std::size_t{y} * across) + x];
    };

    widen_frame(title.pixels, find_border(title.pixels), 16, out);
    EXPECT_EQ(now(extra / 2, 100), title.at(0, 100));
    EXPECT_EQ(now((extra / 2) + 319, 100), title.at(319, 100));
    if (extra != 0) {
      EXPECT_EQ(now((extra / 2) - 1, 100), 16);
      EXPECT_EQ(now((extra / 2) + 320, 100), 16);
    }

    // What is left of the divider, what is right of it, and the edge between
    // them going on as it did before.
    widen_frame(party.pixels, find_border(party.pixels), 16, out);
    for (unsigned x = 0; x < frame_width; ++x) {
      const unsigned to = x < 16 * cell ? x : x + extra;
      ASSERT_EQ(now(to, 3), party.at(x, 3)) << x;
      ASSERT_EQ(now(to, 60), party.at(x, 60)) << x;
    }
    for (unsigned x = 0; x < extra; ++x) {
      ASSERT_EQ(now((16 * cell) + x, 60), 0) << x;
      ASSERT_EQ(now((16 * cell) + x, 3), party.at((16 * cell) + x - extra, 3))
          << x;
    }

    widen_frame(journey.pixels, find_border(journey.pixels), 17, out);
    for (unsigned x = cell; x < 312; ++x) {
      ASSERT_EQ(now(x + (extra / 2), 60), journey.at(x, 60)) << x;
    }
    EXPECT_EQ(now(3, 60), journey.at(3, 60));
    EXPECT_EQ(now(across - 3, 60), journey.at(317, 60));
  }
}

TEST(Presentation, AtTheFramesOwnWidthItIsTheFrame) {
  // One that has something written over its side, which a wider picture puts
  // the side back beside.
  screen menu;
  menu.fill_with_content();
  menu.border(23);
  for (unsigned x = 300; x < frame_width; ++x) {
    menu.at(x, 83) = static_cast<std::uint8_t>(x % 16);
  }
  std::vector<std::uint8_t> out(frame_pixels);
  widen_frame(menu.pixels, find_border(menu.pixels), 16, out);
  EXPECT_TRUE(std::ranges::equal(out, menu.pixels));
}

TEST(Presentation, NothingIsLaidOutAtAnyOtherWidth) {
  screen title;
  title.fill_with_content();
  const picture_border border = find_border(title.pixels);
  for (const std::size_t size :
       {std::size_t{0}, std::size_t{312} * 200, std::size_t{384} * 199,
        std::size_t{385} * 200, std::size_t{432} * 200}) {
    std::vector<std::uint8_t> out(size, 99);
    widen_frame(title.pixels, border, 16, out);
    EXPECT_TRUE(std::ranges::all_of(out, [](auto p) { return p == 99; }))
        << size;
  }
}

// --- The two switches ----------------------------------------------------------

constexpr std::uint16_t image_segment = 0x1000;
constexpr std::uint32_t data_base =
    (std::uint32_t{image_segment} * 16U) + 0xC7C0;
constexpr std::uint16_t data_game_mode = 0x49F3;
constexpr std::uint16_t data_view_kind = 0x49FA;
constexpr std::uint16_t data_area = 0x84DC;
constexpr std::uint16_t data_x = 0x6AAD;
constexpr std::uint16_t data_y = 0x6AAE;
constexpr std::uint16_t data_facing = 0x6AAF;
constexpr std::uint16_t data_walls = 0x6A58;
constexpr std::uint16_t data_map = 0x6A5C;
constexpr std::uint16_t data_backdrop = 0x6A60;
constexpr std::uint16_t data_banks = 0x5E3A;
constexpr std::uint32_t map_at = 0x51000;
constexpr std::uint32_t walls_at = 0x52000;
constexpr std::uint32_t bank_at = 0x53000;
constexpr std::uint32_t masks_at = 0x54000;
constexpr std::uint8_t sky = 11;
constexpr std::uint8_t ground = 6;
constexpr std::uint8_t brick = 4;

class PictureTest : public ::testing::Test {
 protected:
  PictureTest()
      : box_(std::make_unique<machine>(memory_layout::pc, &log_)),
        picture_(std::make_unique<presentation>(*box_)) {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(known_editions().front().fingerprint, digest));
    box_->seams().loaded(digest, image_segment);
    for (unsigned i = 0; i < planar_colors; ++i) {
      box_->display().set_palette_entry(
          i, {.red = static_cast<std::uint8_t>(i * 16),
              .green = static_cast<std::uint8_t>(255 - (i * 16)),
              .blue = static_cast<std::uint8_t>(i * 5)});
    }
  }

  void data(std::uint16_t offset, std::uint8_t value) {
    box_->memory().ram()[data_base + offset] = value;
  }
  void pointer(std::uint32_t at, std::uint32_t to) {
    const auto ram = box_->memory().ram();
    ram[at] = static_cast<std::uint8_t>(to & 0x0FU);
    ram[at + 1] = 0;
    ram[at + 2] = static_cast<std::uint8_t>((to >> 4U) & 0xFFU);
    ram[at + 3] = static_cast<std::uint8_t>(to >> 12U);
  }

  /// A street with one wall of brick across the way, three squares north of
  /// the party, and the tables to draw it with: one picture of it, seven
  /// tiles by seven, near and ahead.
  void street_ahead_of(std::uint8_t x, std::uint8_t y) {
    data(data_game_mode, 4);
    data(data_view_kind, 1);
    data(data_area, 3);
    data(data_x, x);
    data(data_y, y);
    data(data_facing, 0);
    for (std::uint16_t i = 0; i < 4; ++i) {
      data(static_cast<std::uint16_t>(data_backdrop + i),
           i == 0 ? sky : ground);
      pointer(data_base + data_banks + (4U * i), bank_at);
    }
    pointer(data_base + data_map, map_at);
    pointer(data_base + data_walls, walls_at);
    pointer(bank_at + 0x13, masks_at);
    const auto ram = box_->memory().ram();
    std::fill_n(ram.begin() + map_at, 0x400, std::uint8_t{0});
    ram[map_at + ((y - 2U) * 16U) + x] = 0x10;
    // Tile one is brick and every picture of the wall is made of it.
    std::fill_n(ram.begin() + walls_at, 0x9C * 15, std::uint8_t{1});
    for (std::uint32_t row = 0; row < 8; ++row) {
      ram[bank_at + 0x17 + (row * 4) + 2] = 0xFF;
      ram[masks_at + row] = 0;
    }
    // The ten shapes: the far one ahead is a tile, in the middle.
    for (std::uint16_t i = 0; i < 10; ++i) {
      data(static_cast<std::uint16_t>(0xC8C + i), 0);
      data(static_cast<std::uint16_t>(0xC96 + i), 1);
      data(static_cast<std::uint16_t>(0xCA0 + i), 1);
      data(static_cast<std::uint16_t>(0xCAA + (2 * i)), 5);
      data(static_cast<std::uint16_t>(0xCBE + (2 * i)), 5);
    }
  }

  /// The adventuring screen, its window showing the view from where the
  /// party stands.
  screen adventure() {
    screen out;
    out.fill_with_content();
    out.border(23);
    out.divider(16, 16, 1, 39);
    for (unsigned column = 3; column < 14; ++column) {
      out.along(column, 2);
      out.along(column, 14);
    }
    for (unsigned row = 3; row < 14; ++row) {
      out.down(2, row);
      out.down(14, row);
    }
    const street_reading now = read_party(*box_);
    if (now.up) {
      std::array<std::uint8_t, street_window_pixels> view{};
      draw_street_window(*box_, now.party, view);
      for (unsigned y = 0; y < street_window_side; ++y) {
        for (unsigned x = 0; x < street_window_side; ++x) {
          out.at(street_window_left + x, street_window_top + y) =
              view[(std::size_t{y} * street_window_side) + x];
        }
      }
    }
    return out;
  }

  void show(const screen& frame, unsigned pictures = 1) {
    for (unsigned i = 0; i < pictures; ++i) {
      std::ranges::copy(frame.pixels,
                        box_->display().writable_pixels().begin());
      box_->pointer().compose(box_->display().writable_pixels(),
                              box_->display().writable_cover());
      now_ += pit_input_hz / 60;
      box_->display().complete(now_);
      (void)picture_->compose();
    }
  }
  [[nodiscard]] std::uint8_t shown(unsigned x, unsigned y) const {
    return picture_->pixels()[(std::size_t{y} * picture_->width()) + x];
  }
  /// The fine part of the picture in a window of four pixels to each of
  /// its own, and which of the colours it shows over one of the picture's.
  std::vector<fine_pixel> fine() {
    const fine_part part = picture_->fine_in(4 * picture_->width(), 800);
    std::vector<fine_pixel> out(std::size_t{part.across} * part.down);
    picture_->draw_fine(4 * picture_->width(), 800, out);
    return out;
  }
  [[nodiscard]] fine_pixel color(unsigned number) const {
    return pixel_of(light_of(box_->display().palette()[number]));
  }

  diagnostic_log log_;
  std::unique_ptr<machine> box_;
  std::unique_ptr<presentation> picture_;
  ticks now_{1000};
};

TEST_F(PictureTest, WithNeitherSwitchItIsTheMachinesFrame) {
  street_ahead_of(5, 9);
  show(adventure());
  EXPECT_EQ(picture_->width(), frame_width);
  EXPECT_TRUE(std::ranges::equal(picture_->pixels(), box_->display().pixels()));
  EXPECT_TRUE(
      std::ranges::equal(picture_->palette(), box_->display().palette()));
  EXPECT_FALSE(picture_->compose());
}

TEST_F(PictureTest, TheSmoothViewFillsItsPanel) {
  ASSERT_EQ(box_->seams().enable("smooth-view"), seam_reason::none);
  street_ahead_of(5, 9);
  show(adventure());
  // What it is laid over is the program's own picture, for a host that does
  // not lay it.
  EXPECT_TRUE(std::ranges::equal(picture_->pixels(), box_->display().pixels()));
  const fine_part part = picture_->fine_in(4 * frame_width, 4 * frame_height);
  EXPECT_EQ(part,
            (fine_part{.left = 32, .top = 32, .across = 480, .down = 480}));
  // Sky to the panel's corner, where the program's inner frame is.
  const std::vector<fine_pixel> view = fine();
  EXPECT_EQ(view.front(), color(sky));
  EXPECT_EQ(view.back(), color(ground));
  EXPECT_EQ(view[(std::size_t{240} * 480) + 240], color(brick));
}

TEST_F(PictureTest, TheFinePartIsEveryPixelWhoseMiddleIsOverThePanel) {
  ASSERT_EQ(box_->seams().enable("smooth-view"), seam_reason::none);
  ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
  street_ahead_of(5, 9);
  show(adventure());
  // The page's box, whole scales, and a zoom that is neither.
  for (const auto& [across, down] : std::vector<std::array<unsigned, 2>>{
           {848, 480}, {2120, 1200}, {424, 200}, {1061, 601}, {3833, 2171}}) {
    const fine_part part = picture_->fine_in(across, down);
    for (unsigned x = 0; x < across; ++x) {
      const unsigned over = ((2 * x) + 1) * wide_picture_width / (2 * across);
      ASSERT_EQ(x - part.left < part.across, over >= 8 && over < 8 + 224)
          << x << " of " << across;
    }
    for (unsigned y = 0; y < down; ++y) {
      const unsigned over = ((2 * y) + 1) * frame_height / (2 * down);
      ASSERT_EQ(y - part.top < part.down, over >= 8 && over < 8 + 120)
          << y << " of " << down;
    }
  }
  EXPECT_EQ(picture_->fine_in(423, 200), fine_part{});
  EXPECT_EQ(picture_->fine_in(0, 0), fine_part{});
}

TEST_F(PictureTest, WithoutTheSmoothViewTheWindowIsInTheMiddle) {
  ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
  street_ahead_of(5, 9);
  screen frame = adventure();
  show(frame);
  EXPECT_EQ(picture_->width(), wide_picture_width);
  for (unsigned y = 8; y < 128; ++y) {
    for (unsigned x = 8; x < 128; ++x) {
      ASSERT_EQ(shown(x + (wide_picture_extra / 2), y), frame.at(x, y));
    }
  }
  EXPECT_EQ(shown(20, 60), 0);
  EXPECT_EQ(shown(220, 60), 0);
}

TEST_F(PictureTest, AHostSaysHowWideTheWidePictureIs) {
  const screen title = [] {
    screen out;
    out.fill_with_content();
    return out;
  }();
  // Asked for with the seam off it waits for it.
  EXPECT_TRUE(picture_->set_wide_width(384));
  show(title);
  EXPECT_EQ(picture_->width(), frame_width);
  ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
  EXPECT_TRUE(picture_->compose());
  EXPECT_EQ(picture_->width(), 384U);
  EXPECT_EQ(picture_->pixels().size(), std::size_t{384} * frame_height);
  EXPECT_EQ(shown(32, 100), title.pixels[std::size_t{100} * frame_width]);

  // Another one is there from the next picture on, and is a new picture of
  // the same frame, once.
  EXPECT_TRUE(picture_->set_wide_width(360));
  EXPECT_EQ(picture_->width(), 384U);
  EXPECT_TRUE(picture_->compose());
  EXPECT_EQ(picture_->width(), 360U);
  EXPECT_TRUE(picture_->set_wide_width(360));
  EXPECT_FALSE(picture_->compose());

  // What it cannot draw it does not take.
  for (const unsigned none : {0U, 312U, 361U, 364U, 432U, 0xFFFFFFF8U}) {
    EXPECT_FALSE(picture_->set_wide_width(none)) << none;
  }
  EXPECT_FALSE(picture_->compose());
  EXPECT_EQ(picture_->width(), 360U);

  // At the frame's own it is the picture with the seam off.
  EXPECT_TRUE(picture_->set_wide_width(frame_width));
  EXPECT_TRUE(picture_->compose());
  EXPECT_EQ(picture_->pixels().data(), box_->display().pixels().data());
  EXPECT_EQ(picture_->palette().data(), box_->display().palette().data());
}

TEST_F(PictureTest, ANarrowerStreetIsTheMiddleOfAWiderOne) {
  ASSERT_EQ(box_->seams().enable("smooth-view"), seam_reason::none);
  ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
  street_ahead_of(5, 9);
  show(adventure());
  const std::vector<fine_pixel> widest = fine();
  constexpr std::size_t stride = std::size_t{4} * street_view_wide;
  ASSERT_EQ(widest.size(), stride * 480);
  for (const unsigned across : widths()) {
    const std::uint64_t before = picture_->fine_changes();
    ASSERT_TRUE(picture_->set_wide_width(across));
    ASSERT_TRUE(picture_->compose());
    EXPECT_NE(picture_->fine_changes(), before);
    const fine_part part = picture_->fine_in(4 * across, 800);
    ASSERT_EQ(
        part,
        (fine_part{
            .left = 32, .top = 32, .across = 4 * (across - 200), .down = 480}));
    const std::vector<fine_pixel> now = fine();
    const std::size_t cut = (stride - part.across) / 2;
    for (std::size_t i = 0; i < now.size(); ++i) {
      ASSERT_EQ(now[i],
                widest[((i / part.across) * stride) + cut + (i % part.across)])
          << i << " at " << across;
    }
  }
}

TEST_F(PictureTest, SaysWhetherWidescreenIsOnAtTheWidthOfTheFrameToo) {
  ASSERT_TRUE(picture_->set_wide_width(frame_width));
  show(adventure());
  EXPECT_FALSE(picture_->widescreen());
  ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
  // The same pixels, and another picture: a host gives them another shape.
  EXPECT_TRUE(picture_->compose());
  EXPECT_TRUE(picture_->widescreen());
  EXPECT_EQ(picture_->width(), frame_width);
  EXPECT_FALSE(picture_->compose());
  ASSERT_EQ(box_->seams().disable("widescreen"), seam_reason::none);
  EXPECT_TRUE(picture_->compose());
  EXPECT_FALSE(picture_->widescreen());
}

TEST_F(PictureTest, AStepGoesOnWhileTheWindowChanges) {
  ASSERT_EQ(box_->seams().enable("smooth-view"), seam_reason::none);
  ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
  street_ahead_of(5, 9);
  const screen before = adventure();
  show(before, 3);
  data(data_y, 8);
  show(before, 3);
  const std::vector<fine_pixel> on_the_way = fine();
  // Back and forth, and no time has passed.
  for (const unsigned across : {384U, 320U, 424U}) {
    ASSERT_TRUE(picture_->set_wide_width(across));
    ASSERT_TRUE(picture_->compose());
  }
  EXPECT_EQ(fine(), on_the_way);
  show(before);
  EXPECT_NE(fine(), on_the_way);
  show(before, 30);
  const std::vector<fine_pixel> arrived = fine();
  show(adventure());
  EXPECT_EQ(fine(), arrived);
}

TEST_F(PictureTest, AStepIsSetOffOnBeforeTheProgramHasDrawnIt) {
  ASSERT_EQ(box_->seams().enable("smooth-view"), seam_reason::none);
  street_ahead_of(5, 9);
  const screen before = adventure();
  show(before, 3);
  const std::vector<fine_pixel> standing = fine();
  const std::uint64_t still = picture_->fine_changes();
  show(before);
  EXPECT_EQ(fine(), standing);
  EXPECT_EQ(picture_->fine_changes(), still);
  data(data_y, 8);
  show(before);
  EXPECT_NE(fine(), standing);
  EXPECT_NE(picture_->fine_changes(), still);
  show(before, 30);
  const std::vector<fine_pixel> arrived = fine();
  const std::uint64_t there = picture_->fine_changes();
  EXPECT_NE(arrived, standing);
  show(adventure());
  EXPECT_EQ(fine(), arrived);
  EXPECT_EQ(picture_->fine_changes(), there);
}

TEST_F(PictureTest, WhatTheProgramPutsInItsWindowIsShownInItsFrame) {
  ASSERT_EQ(box_->seams().enable("smooth-view"), seam_reason::none);
  street_ahead_of(5, 9);
  show(adventure());
  screen camp = adventure();
  for (unsigned y = 24; y < 112; ++y) {
    for (unsigned x = 24; x < 112; ++x) {
      camp.at(x, y) = static_cast<std::uint8_t>((x ^ y) % 16);
    }
  }
  // In the street, with the street behind it.
  show(camp, 60);
  const std::vector<fine_pixel> view = fine();
  ASSERT_EQ(view.size(), 480U * 480U);
  EXPECT_EQ(view.front(), color(sky));
  for (unsigned y = 0; y < 120; ++y) {
    for (unsigned x = 0; x < 120; ++x) {
      if (x >= 8 && x < 112 && y >= 8 && y < 112) {
        ASSERT_EQ(
            view[(((std::size_t{4} * y) + 3) * 480) + (std::size_t{4} * x)],
            color(camp.at(x + 8, y + 8)))
            << x << ", " << y;
      }
    }
  }
  // And at camp, where there is none.
  data(data_game_mode, 2);
  show(camp);
  EXPECT_EQ(picture_->fine_in(1280, 800), fine_part{});
  EXPECT_TRUE(std::ranges::equal(picture_->pixels(), camp.pixels));
}

// --- The program's cursor -------------------------------------------------

/// A cursor of one white pixel, the one at the pointer.
constexpr std::uint8_t cursor_white = 0x0F;
[[nodiscard]] mouse::masks a_dot() {
  mouse::masks out{};
  out.fill(0);
  std::fill_n(out.begin(), mouse::cursor_size, std::uint16_t{0xFFFF});
  constexpr unsigned hot = 4;
  out[hot] = static_cast<std::uint16_t>(~(0x8000U >> hot));
  out[mouse::cursor_size + hot] = static_cast<std::uint16_t>(0x8000U >> hot);
  return out;
}

class PointerTest : public PictureTest {
 protected:
  PointerTest() {
    EXPECT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
    street_ahead_of(5, 9);
  }
  void plug() {
    box_->pointer().plug(true);
    box_->pointer().set_cursor(4, 4, a_dot());
    box_->pointer().show();
  }
  /// The host's pointer is here in the picture.
  void point(unsigned x, unsigned y) {
    const presentation::place under = picture_->machine_pixel(x, y);
    box_->pointer().point(under.x, under.y);
  }
  [[nodiscard]] std::vector<std::uint8_t> picture() const {
    const auto now = picture_->pixels();
    return {now.begin(), now.end()};
  }
};

TEST_F(PointerTest, TheCursorIsUnderTheHandWhereverThatIs) {
  // The adventuring screen, a journey's picture in a box, a box alone, and no
  // border at all.
  screen journey;
  journey.fill_with_content();
  journey.border(23);
  for (unsigned column = 0; column < 40; ++column) {
    journey.along(column, 16);
  }
  screen boxed;
  boxed.fill_with_content();
  boxed.border(23);
  screen bare;
  bare.fill_with_content();
  for (const unsigned across : {424U, 360U}) {
    ASSERT_TRUE(picture_->set_wide_width(across));
    for (const screen& frame : {adventure(), journey, boxed, bare}) {
      box_->pointer().plug(false);
      show(frame, 50);
      const std::vector<std::uint8_t> without = picture();
      plug();
      for (unsigned y = 2; y < 200; y += 28) {
        for (unsigned x = 0; x < across; x += 3) {
          point(x, y);
          show(frame);
          std::vector<std::uint8_t> expected = without;
          expected[(std::size_t{y} * across) + x] = cursor_white;
          ASSERT_EQ(picture(), expected) << x << ", " << y << " of " << across;
        }
      }
    }
  }
}

TEST_F(PointerTest, AHandInAPictureOfAnotherWidthIsForgotten) {
  plug();
  screen bare;
  show(bare, 50);
  // Beside the frame, where the program is told its edge.
  point(420, 100);
  show(bare);
  EXPECT_EQ(shown(420, 100), cursor_white);
  ASSERT_TRUE(picture_->set_wide_width(360));
  ASSERT_TRUE(picture_->compose());
  EXPECT_EQ(shown(20 + 319, 100), cursor_white);
}

TEST_F(PointerTest, WhereNobodySaidAHandIsItIsWhereTheFrameHasIt) {
  plug();
  for (const screen& frame : {adventure(), screen{}}) {
    show(frame, 50);
    for (const unsigned x : {2U, 30U, 126U, 200U, 318U}) {
      box_->pointer().point(x, 100);
      show(frame);
      const presentation::place at = picture_->picture_pixel(x, 100);
      EXPECT_EQ(shown(at.x, at.y), cursor_white) << x;
      EXPECT_EQ(picture_->machine_pixel(at.x, at.y).x, x);
      // That was asked of a hand.
      (void)picture_->machine_pixel(0, 0);
    }
  }
}

TEST_F(PointerTest, TheStreetGoesOnUnderIt) {
  ASSERT_EQ(box_->seams().enable("smooth-view"), seam_reason::none);
  const screen street = adventure();
  show(street, 3);
  const unsigned across = 4 * 424;
  const std::vector<fine_pixel> without = fine();
  const fine_part part = picture_->fine_in(across, 800);
  ASSERT_NE(part, fine_part{});
  plug();
  for (const unsigned x : {20U, 110U, 216U}) {
    const std::uint64_t before = picture_->fine_changes();
    point(x, 60);
    show(street, 60);
    ASSERT_EQ(picture_->fine_in(across, 800), part);
    // Drawn again because it moved, and then no more.
    EXPECT_EQ(picture_->fine_changes(), before + 1);
    const std::vector<fine_pixel> now = fine();
    for (std::size_t i = 0; i < now.size(); ++i) {
      const bool in = ((i % part.across) + part.left) / 4 == x &&
                      ((i / part.across) + part.top) / 4 == 60;
      ASSERT_EQ(now[i], in ? color(cursor_white) : without[i])
          << x << ", " << i;
    }
  }
}

TEST_F(PictureTest, AStreetStaysUntilTheProgramDrawsOverIt) {
  ASSERT_EQ(box_->seams().enable("smooth-view"), seam_reason::none);
  street_ahead_of(5, 9);
  screen street = adventure();
  show(street, 3);
  const fine_part whole = picture_->fine_in(1280, 800);
  ASSERT_NE(whole, fine_part{});
  const std::vector<fine_pixel> view = fine();
  // The fight is on, and the screen still to be drawn.
  data(data_game_mode, 5);
  show(street, 30);
  EXPECT_EQ(picture_->fine_in(1280, 800), whole);
  EXPECT_EQ(fine(), view);
  street.at(60, 60) ^= 1U;
  show(street);
  EXPECT_EQ(picture_->fine_in(1280, 800), fine_part{});
  // And what was there once is not what is there now.
  street.at(60, 60) ^= 1U;
  show(street);
  EXPECT_EQ(picture_->fine_in(1280, 800), fine_part{});
}

TEST_F(PictureTest, EveryPixelOfTheFrameIsFoundWhereItIsShown) {
  ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
  street_ahead_of(5, 9);
  screen menu;
  menu.fill_with_content();
  menu.border(23);
  screen title;
  title.fill_with_content();
  screen journey = menu;
  for (unsigned column = 1; column < 39; ++column) {
    journey.along(column, 16);
  }
  for (const screen& frame : {adventure(), menu, journey, title}) {
    show(frame, 50);
    for (const unsigned across : widths()) {
      ASSERT_TRUE(picture_->set_wide_width(across));
      (void)picture_->compose();
      ASSERT_EQ(picture_->width(), across);
      std::array<bool, frame_pixels> found{};
      for (unsigned y = 0; y < frame_height; ++y) {
        for (unsigned x = 0; x < across; ++x) {
          const presentation::place p = picture_->machine_pixel(x, y);
          ASSERT_LT(p.x, frame_width);
          ASSERT_EQ(p.y, y);
          const std::size_t i = (std::size_t{p.y} * frame_width) + p.x;
          found[i] = found[i] || shown(x, y) == frame.pixels[i];
        }
      }
      EXPECT_TRUE(std::ranges::all_of(found, [](bool b) { return b; }))
          << across;
    }
  }
}

TEST_F(PictureTest, AScreenHalfDrawnLeavesTheLastOneStanding) {
  ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
  street_ahead_of(5, 9);
  show(adventure());
  const std::uint8_t edge = shown(417, 60);
  screen half;
  half.fill_with_content();
  half.border(23);
  half.blank(20, 0);
  show(half);
  EXPECT_EQ(shown(417, 60), edge);
  EXPECT_EQ(shown(60, 160), adventure().at(60, 160));
  // One that stays like that is a screen without a border.
  show(half, 5);
  EXPECT_EQ(shown(52 + 160, 100), half.at(160, 100));
}

// --- The reader ----------------------------------------------------------------

TEST_F(PictureTest, ThePartyIsReadOntoTheLargerGrid) {
  street_ahead_of(5, 9);
  const street_reading now = read_party(*box_);
  ASSERT_TRUE(now.up);
  EXPECT_EQ(now.party.x, 5 + street_margin);
  EXPECT_EQ(now.party.y, 9 + street_margin);
  auto place = std::make_unique<street>();
  read_street(*box_, *place);
  EXPECT_EQ(place->sides[7 + street_margin][5 + street_margin][0], 1);
  EXPECT_EQ(place->walls[1].pixels.front(), brick);
  EXPECT_EQ(place->backdrop.pixels.front(), sky);
  EXPECT_EQ(place->backdrop.pixels.back(), ground);
}

TEST_F(PictureTest, BeyondTheEdgeIsTheOppositeEdgeButInTheClosedAreas) {
  street_ahead_of(5, 2);
  auto place = std::make_unique<street>();
  read_street(*box_, *place);
  // The wall on row 0 stands again on every row past row 15.
  EXPECT_EQ(place->sides[16 + street_margin][5 + street_margin][0], 1);
  EXPECT_EQ(place->sides[18 + street_margin][5 + street_margin][0], 1);
  data(data_area, 0);
  read_street(*box_, *place);
  EXPECT_EQ(place->sides[16 + street_margin][5 + street_margin][0], 0);
}

TEST_F(PictureTest, NumbersThatPointNowhereAreNoStreet) {
  street_ahead_of(5, 9);
  pointer(data_base + data_map, 0xFFFF0);
  EXPECT_FALSE(read_party(*box_).up);
  street_ahead_of(5, 9);
  data(data_x, 200);
  EXPECT_FALSE(read_party(*box_).up);
  street_ahead_of(5, 9);
  data(data_view_kind, 2);
  EXPECT_FALSE(read_party(*box_).up);
}

}  // namespace
}  // namespace amberfolio::machine
