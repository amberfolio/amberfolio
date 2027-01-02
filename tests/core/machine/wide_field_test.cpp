// SPDX-License-Identifier: AGPL-3.0-only
//
// What is beside the overland's window and a fight's (wide_field.h, #719).
//
// Every field here is this test's own: squares of one colour each, a few
// figures of two, and the tables that say where they are, in the layout the
// program keeps its own in. The screen is drawn by hand from the same
// numbers, so a test can have it agree with memory or not.

#include "amberfolio/machine/wide_field.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/log.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/presentation.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::uint16_t image_segment = 0x1000;
constexpr const program_profile& program = pool_of_radiance;

// --- Where the program keeps what the sides are drawn from ------------------

constexpr std::uint16_t data_terrain = 0x3648;
constexpr std::uint16_t data_special_squares = 0x0C30;
constexpr std::uint8_t marker_slot = 0x19;

/// A fight's tables in one program, and how its pictures are kept: in four
/// planes with so many bytes of mask to eight pixels, or for none a byte a
/// pixel.
struct layout {
  const program_profile* profile;
  const char* name;
  std::uint16_t data_square_banks;
  std::uint16_t data_figure_pictures;
  std::uint16_t data_ground;
  std::uint16_t data_slot_squares;
  std::uint16_t data_slot_records;
  std::uint16_t data_block;
  std::uint16_t record_picture_slot;
  std::uint16_t record_action;
  std::uint16_t action_facing;
  unsigned mask_bytes;
  /// The ground number whose picture is drawn off the grid.
  unsigned off_grid;
};
constexpr layout pool{.profile = &pool_of_radiance,
                      .name = "PoolOfRadiance",
                      .data_square_banks = 0x5E52,
                      .data_figure_pictures = 0x5E5A,
                      .data_ground = 0x2744,
                      .data_slot_squares = 0x5F27,
                      .data_slot_records = 0x65B9,
                      .data_block = 0x6716,
                      .record_picture_slot = 0xBF,
                      .record_action = 0x108,
                      .action_facing = 9,
                      .mask_bytes = 1,
                      .off_grid = 0};
constexpr layout curse{.profile = &curse_of_the_azure_bonds,
                       .name = "CurseOfTheAzureBonds",
                       .data_square_banks = 0x65E8,
                       .data_figure_pictures = 0x65F0,
                       .data_ground = 0x26A4,
                       .data_slot_squares = 0x66BD,
                       .data_slot_records = 0x6D4F,
                       .data_block = 0x6EAC,
                       .record_picture_slot = 0x143,
                       .record_action = 0x18D,
                       .action_facing = 9,
                       .mask_bytes = 4,
                       .off_grid = 0};
constexpr layout secret{.profile = &secret_of_the_silver_blades,
                        .name = "SecretOfTheSilverBlades",
                        .data_square_banks = 0x7E0A,
                        .data_figure_pictures = 0x7E12,
                        .data_ground = 0x1A9E,
                        .data_slot_squares = 0x7EDF,
                        .data_slot_records = 0x8571,
                        .data_block = 0x86CE,
                        .record_picture_slot = 0x155,
                        .record_action = 0x1A1,
                        .action_facing = 9,
                        .mask_bytes = 4,
                        .off_grid = 0};
constexpr layout darkness{.profile = &pools_of_darkness,
                          .name = "PoolsOfDarkness",
                          .data_square_banks = 0x9DC0,
                          .data_figure_pictures = 0x9DC4,
                          .data_ground = 0x3EBA,
                          .data_slot_squares = 0x9EF1,
                          .data_slot_records = 0xA583,
                          .data_block = 0xA6E0,
                          .record_picture_slot = 0x19C,
                          .record_action = 0x1E7,
                          .action_facing = 8,
                          .mask_bytes = 0,
                          .off_grid = 0x15};

// --- Where this test puts them ----------------------------------------------

constexpr std::uint16_t area_segment = 0x4000;
constexpr std::uint16_t first_bank_segment = 0x4100;
constexpr std::uint16_t second_bank_segment = 0x5000;
constexpr std::uint16_t block_segment = 0x5A00;
constexpr std::uint16_t records_segment = 0x5B00;
constexpr std::uint16_t actions_segment = 0x6000;
constexpr std::uint16_t pictures_segment = 0x6100;
/// A picture of 48 by 48 and its mask fit in this many paragraphs.
constexpr unsigned picture_paragraphs = 0x100;
/// The colour that is not there, where a picture is a byte a pixel.
constexpr std::uint8_t gone_colour = 13;

constexpr unsigned square = field_square;
constexpr unsigned overland_side = 5;
constexpr unsigned fight_side = 7;

/// The colour of a square of each field: no two beside one another alike.
std::uint8_t overland_colour(int column, int row) {
  return static_cast<std::uint8_t>(1 + (((column * 3) + (row * 5)) % 13));
}
std::uint8_t ground_colour(int x, int y) {
  return static_cast<std::uint8_t>(1 + (((x * 3) + (y * 5)) % 7));
}
constexpr std::uint8_t off_grid_colour = 8;
constexpr std::uint8_t marker_colour = 9;

/// A figure of this test's: on each square it is on, the left half is drawn
/// and the right half is the ground. Its second column of squares is a
/// colour of its own, and facing the other way it is the other way about.
struct fighter {
  int x{};
  int y{};
  std::uint8_t shape{1};
  std::uint8_t facing{};
  std::uint8_t slot{};
  bool in_fight{true};
};
std::uint8_t figure_colour(std::uint8_t slot) {
  return static_cast<std::uint8_t>(10 + (2 * slot));
}

class WideFieldTest : public ::testing::Test {
 protected:
  explicit WideFieldTest(const layout& where = pool) : where_(where) {
    load(*where_.profile);
    const bool planes = where_.mask_bytes != 0;
    far_word(where_.data_square_banks, first_bank_segment);
    if (planes) {
      far_word(where_.data_square_banks + 4U, second_bank_segment);
    }
    for (const std::uint16_t bank : {first_bank_segment, second_bank_segment}) {
      const std::uint32_t first = std::uint32_t{bank} * 16U;
      for (unsigned tile = 0; tile < 16; ++tile) {
        const auto colour = static_cast<std::uint8_t>(tile);
        if (planes) {
          fill_planes(first + 0x17U + (tile * 288U), 72, colour);
        } else {
          std::fill_n(
              ram().begin() + first + 0x1B + (std::ptrdiff_t{tile} * 576), 576,
              colour);
        }
      }
    }
  }

  void load(const program_profile& which) {
    sha256_digest digest;
    ASSERT_TRUE(parse_digest(which.fingerprint, digest));
    box_->seams().loaded(digest, image_segment);
  }

  // --- Memory ---------------------------------------------------------------

  [[nodiscard]] std::span<std::uint8_t> ram() { return box_->memory().ram(); }
  void data(unsigned offset, std::uint8_t value) {
    ram()[(std::uint32_t{image_segment} * 16U) +
          where_.profile->dgroup_offset() + offset] = value;
  }
  void data_word(unsigned offset, std::uint16_t value) {
    data(offset, static_cast<std::uint8_t>(value & 0xFFU));
    data(offset + 1, static_cast<std::uint8_t>(value >> 8U));
  }
  /// A far pointer to the start of a segment.
  void far_word(unsigned offset, std::uint16_t segment) {
    data_word(offset, 0);
    data_word(offset + 2, segment);
  }
  void word_at(std::uint32_t address, std::uint16_t value) {
    ram()[address] = static_cast<std::uint8_t>(value & 0xFFU);
    ram()[address + 1] = static_cast<std::uint8_t>(value >> 8U);
  }
  void area_word(std::uint16_t offset, std::uint16_t value) {
    word_at((std::uint32_t{area_segment} * 16U) + offset, value);
  }
  /// `count` blocks of eight pixels of one colour.
  void fill_planes(std::uint32_t address, unsigned count, std::uint8_t colour) {
    for (unsigned i = 0; i < count * 4; ++i) {
      ram()[address + i] = ((colour >> (i % 4)) & 1U) != 0 ? 0xFF : 0x00;
    }
  }

  // --- The screen -----------------------------------------------------------

  /// Fill part of the window, in its own pixels; what is outside it is cut.
  void fill(int left, int top, int width, int height, std::uint8_t colour,
            int side) {
    for (int y = top; y < top + height; ++y) {
      for (int x = left; x < left + width; ++x) {
        if (x >= 0 && y >= 0 && x < side && y < side) {
          frame_[((8U + static_cast<std::size_t>(y)) * frame_width) + 8U +
                 static_cast<std::size_t>(x)] = colour;
        }
      }
    }
  }

  // --- The overland ---------------------------------------------------------

  /// The travel view, with the party on this cell of this band.
  void travel(std::uint8_t band, std::uint8_t column, std::uint8_t row) {
    data(program.data_game_mode, program.mode_travel);
    data(program.data_view_kind,
         static_cast<std::uint8_t>(program.view_kind_first_overland + band));
    data(program.data_disk_number, static_cast<std::uint8_t>(6 + band));
    data(program.data_area_id, static_cast<std::uint8_t>(25 + band));
    far_word(program.data_area_record, area_segment);
    area_word(program.area_overland_column, column);
    area_word(program.area_overland_row, row);
    for (unsigned i = 0; i < 3; ++i) {
      data(program.data_view_column_bias + program.view_kind_first_overland + i,
           static_cast<std::uint8_t>(13 * i));
    }
    for (int y = 0; y < 36; ++y) {
      for (int x = 0; x < 44; ++x) {
        // The number is one more than the picture's, whose colour is its own
        // number.
        data(static_cast<unsigned>(data_terrain + (y * 44) + x),
             static_cast<std::uint8_t>(overland_colour(x, y) + 1));
      }
    }
  }
  /// The window with its corner on this square of the table, `rows` of its
  /// pixel rows of it.
  void draw_overland(int column, int row, int rows = overland_window) {
    for (int y = 0; y < rows; ++y) {
      for (int i = 0; i < int{overland_side}; ++i) {
        fill(i * int{square}, y, square, 1,
             overland_colour(column + i, row + (y / int{square})),
             overland_window);
      }
    }
  }
  [[nodiscard]] bool overland() {
    left_.assign(std::size_t{field_side_width} * overland_window, 0xEE);
    right_ = left_;
    return painter_->overland(*box_, frame_, {.left = left_, .right = right_});
  }

  // --- A fight --------------------------------------------------------------

  /// The picture in a slot, this many squares each way: the left half of
  /// each square, or with `whole` all of it.
  void picture(std::uint8_t slot, unsigned squares, std::uint8_t colour,
               bool whole) {
    const unsigned rows = squares * square;
    const unsigned columns = squares * 3;
    const auto segment = static_cast<std::uint16_t>(
        pictures_segment + (slot * picture_paragraphs));
    const std::uint32_t at = std::uint32_t{segment} * 16U;
    far_word(where_.data_figure_pictures + (slot * 8U), segment);
    word_at(at, static_cast<std::uint16_t>(rows));
    word_at(at + 2, static_cast<std::uint16_t>(columns));
    if (where_.mask_bytes == 0) {
      word_at(at + 0x12, static_cast<std::uint16_t>(rows * columns * 8));
      ram()[at + 0x16] = gone_colour;
      for (unsigned i = 0; i < rows * columns * 8; ++i) {
        const unsigned x = i % (columns * 8);
        ram()[at + 0x1B + i] =
            whole || x % square < square / 2
                ? static_cast<std::uint8_t>(colour + (x / square))
                : gone_colour;
      }
      return;
    }
    word_at(at + 0x11, static_cast<std::uint16_t>(rows * columns * 4));
    const auto mask = static_cast<std::uint16_t>(0x17 + (rows * columns * 4));
    word_at(at + 0x13, mask);
    word_at(at + 0x15, segment);
    for (unsigned i = 0; i < rows * columns; ++i) {
      // The left half of a square is a block and a half.
      const unsigned third = (i % columns) % 3;
      const std::uint8_t drawn = whole || third == 0 ? 0xFF
                                 : third == 1        ? 0xF0
                                                     : 0x00;
      const unsigned shown = colour + ((i % columns) / 3);
      for (unsigned plane = 0; plane < 4; ++plane) {
        ram()[at + 0x17 + (i * 4) + plane] =
            ((shown >> plane) & 1U) != 0 ? drawn : 0x00;
      }
      std::fill_n(
          ram().begin() + at + mask + (std::ptrdiff_t{i} * where_.mask_bytes),
          where_.mask_bytes, static_cast<std::uint8_t>(~drawn));
    }
  }

  void battle(int x, int y, const std::vector<fighter>& who) {
    data(where_.profile->data_game_mode, where_.profile->mode_combat);
    far_word(where_.data_block, block_segment);
    const std::uint32_t block = std::uint32_t{block_segment} * 16U;
    ram()[block + 2] = static_cast<std::uint8_t>(x);
    ram()[block + 3] = static_cast<std::uint8_t>(y);
    for (int row = 0; row < 25; ++row) {
      for (int column = 0; column < 50; ++column) {
        ram()[block + 7 + static_cast<unsigned>((row * 50) + column)] =
            ground_colour(column, row);
      }
    }
    // Ground number n is the picture of colour n, and off the grid's is its
    // own, from the second bank where there is one.
    for (unsigned ground = 1; ground < 8; ++ground) {
      data(where_.data_ground + (ground * 4) + 3,
           static_cast<std::uint8_t>(ground));
    }
    data(where_.data_ground + (where_.off_grid * 4) + 3,
         static_cast<std::uint8_t>((where_.mask_bytes != 0 ? 0x80 : 0) +
                                   off_grid_colour));
    picture(marker_slot, 1, marker_colour, true);
    data(where_.data_slot_squares + 3U, static_cast<std::uint8_t>(who.size()));
    for (unsigned i = 0; i < who.size(); ++i) {
      place(i + 1, who[i]);
    }
  }
  void place(unsigned slot, const fighter& who) {
    const unsigned at = where_.data_slot_squares + (slot * 4);
    data(at, static_cast<std::uint8_t>(who.x));
    data(at + 1, static_cast<std::uint8_t>(who.y));
    data(at + 2, static_cast<std::uint8_t>(slot));
    data(at + 3, who.shape);
    const auto record =
        static_cast<std::uint16_t>(records_segment + (slot * 0x20));
    far_word(where_.data_slot_records + (slot * 4), record);
    const std::uint32_t base = std::uint32_t{record} * 16U;
    ram()[base + where_.record_picture_slot] = who.slot;
    ram()[base + where_.profile->record_held] = who.in_fight ? 1 : 0;
    const auto action = static_cast<std::uint16_t>(actions_segment + slot);
    word_at(base + where_.record_action, 0);
    word_at(base + where_.record_action + 2, action);
    ram()[(std::uint32_t{action} * 16U) + where_.action_facing] = who.facing;
    picture(who.slot, who.shape == 4 ? 2 : 1, figure_colour(who.slot), false);
  }
  void draw_ground(int x, int y) {
    for (int i = 0; i < int{fight_side * fight_side}; ++i) {
      const int column = i % int{fight_side};
      const int row = i / int{fight_side};
      fill(column * int{square}, row * int{square}, square, square,
           ground_colour(x + column, y + row), fight_window);
    }
  }
  /// A figure as the program draws it in a window with this corner.
  void draw_figure(const fighter& who, int x, int y, bool marked = false) {
    const int size = who.shape == 4 ? 2 * int{square} : int{square};
    const int left = (who.x - x) * int{square};
    const int top = (who.y - y) * int{square};
    if (marked) {
      fill(left, top, size, size, marker_colour, fight_window);
    }
    const int across = size / int{square};
    const bool mirrored = who.facing >= 4;
    for (int i = 0; i < across; ++i) {
      const int column = mirrored ? across - 1 - i : i;
      fill(left + (i * int{square}) + (mirrored ? 12 : 0), top, 12, size,
           static_cast<std::uint8_t>(figure_colour(who.slot) + column),
           fight_window);
    }
  }
  [[nodiscard]] bool fight() {
    left_.assign(std::size_t{field_side_width} * fight_window, 0xEE);
    right_ = left_;
    return painter_->fight(*box_, frame_, {.left = left_, .right = right_});
  }

  // --- A picture of it ------------------------------------------------------

  /// The program's border round the window and the rest of the screen: a
  /// length along and one down, each a cell of two colours.
  void border(unsigned divider, unsigned divider_foot) {
    const auto cell = [this](unsigned column, unsigned row, unsigned by_x) {
      for (unsigned i = 0; i < 64; ++i) {
        const unsigned x = i % 8;
        const unsigned y = i / 8;
        frame_[(((row * 8U) + y) * frame_width) + (column * 8U) + x] =
            (by_x != 0 ? x : y) % 4 == 1 ? 15 : 7;
      }
    };
    for (unsigned row = 1; row < 23; ++row) {
      cell(0, row, 1);
      cell(39, row, 1);
      if (row < divider_foot) {
        cell(divider, row, 1);
      }
    }
    for (unsigned column = 0; column < 40; ++column) {
      cell(column, 0, 0);
      cell(column, divider_foot, 0);
      cell(column, 23, 0);
    }
  }
  /// What a picture this wide has where the window is, the sides with it:
  /// `window` rows of as many pixels and what the picture has more.
  std::vector<std::uint8_t> panel(unsigned across, unsigned window) {
    EXPECT_TRUE(picture_->set_wide_width(across));
    EXPECT_TRUE(picture_->compose());
    EXPECT_EQ(picture_->width(), across);
    std::vector<std::uint8_t> out;
    for (unsigned y = 0; y < window; ++y) {
      const auto row = picture_->pixels().subspan(
          (std::size_t{8 + y} * across) + 8U, window + across - frame_width);
      out.insert(out.end(), row.begin(), row.end());
    }
    return out;
  }
  /// Every picture narrower than the widest has the middle of its window.
  void expect_the_middle_at_every_width(unsigned window) {
    ASSERT_EQ(box_->seams().enable("widescreen"), seam_reason::none);
    std::ranges::copy(frame_, box_->display().writable_pixels().begin());
    box_->display().complete(1000);
    const std::vector<std::uint8_t> widest = panel(wide_picture_width, window);
    const std::size_t stride = window + wide_picture_extra;
    for (std::size_t y = 0; y < window; ++y) {
      ASSERT_NE(widest[y * stride], 0) << "no sides to compare";
      ASSERT_NE(widest[(y * stride) + stride - 1], 0);
    }
    for (unsigned across = wide_picture_width - 8; across > frame_width;
         across -= 8) {
      const std::vector<std::uint8_t> now = panel(across, window);
      const std::size_t shown = window + across - frame_width;
      const std::size_t cut = (stride - shown) / 2;
      for (std::size_t i = 0; i < now.size(); ++i) {
        ASSERT_EQ(now[i], widest[((i / shown) * stride) + cut + (i % shown)])
            << i % shown << ", " << i / shown << " of " << across;
      }
    }
  }

  // --- The sides ------------------------------------------------------------

  /// A pixel of the sides, by the square of the field it is of and the
  /// column of that square: `beside` counts from the window's edge outwards,
  /// so -1 is the square left of it and 0 the one right of it.
  [[nodiscard]] std::uint8_t side(int beside, int row, unsigned in = 12,
                                  unsigned down = 12) const {
    const bool right = beside >= 0;
    const int from = right ? beside * int{square}
                           : int{field_side_width} + (beside * int{square});
    const int x = from + static_cast<int>(in);
    EXPECT_GE(x, 0);
    EXPECT_LT(x, int{field_side_width});
    return (right ? right_
                  : left_)[(((static_cast<std::size_t>(row) * square) + down) *
                            field_side_width) +
                           static_cast<std::size_t>(x)];
  }

  const layout& where_;
  diagnostic_log log_;
  std::unique_ptr<machine> box_ =
      std::make_unique<machine>(memory_layout::pc, &log_);
  std::unique_ptr<field_painter> painter_ = std::make_unique<field_painter>();
  std::unique_ptr<presentation> picture_ =
      std::make_unique<presentation>(*box_);
  std::vector<std::uint8_t> frame_ = std::vector<std::uint8_t>(frame_pixels);
  std::vector<std::uint8_t> left_;
  std::vector<std::uint8_t> right_;
};

// --- The overland -----------------------------------------------------------

TEST_F(WideFieldTest, TheOverlandsSidesAreTheNextSquaresOver) {
  travel(0, 10, 12);
  draw_overland(8, 10);

  ASSERT_TRUE(overland());

  for (int row = 0; row < int{overland_side}; ++row) {
    EXPECT_EQ(side(-3, row, 20), overland_colour(5, 10 + row));
    EXPECT_EQ(side(-2, row), overland_colour(6, 10 + row));
    EXPECT_EQ(side(-1, row), overland_colour(7, 10 + row));
    EXPECT_EQ(side(0, row), overland_colour(13, 10 + row));
    EXPECT_EQ(side(1, row), overland_colour(14, 10 + row));
    EXPECT_EQ(side(2, row, 3), overland_colour(15, 10 + row));
  }
}

TEST_F(WideFieldTest, ANarrowerPictureHasTheOverlandNextToItsWindow) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  border(16, 16);
  expect_the_middle_at_every_width(overland_window);
}

TEST_F(WideFieldTest, PastTheTerrainTablesEndsThereIsNothing) {
  travel(0, 1, 12);
  draw_overland(0, 10);
  ASSERT_TRUE(overland());
  EXPECT_EQ(side(-1, 2), 0);
  EXPECT_EQ(side(0, 2), overland_colour(5, 12));

  travel(2, 15, 12);
  draw_overland(39, 10);
  ASSERT_TRUE(overland());
  EXPECT_EQ(side(-1, 2), overland_colour(38, 12));
  EXPECT_EQ(side(0, 2), 0);
}

TEST_F(WideFieldTest, ASpecialSquareBesideTheWindowIsDrawnAsOne) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  const auto special = [this](unsigned which, std::uint16_t row) {
    data_word(data_special_squares + (which * 6), 13);
    data_word(data_special_squares + (which * 6) + 2, row);
    data_word(data_special_squares + (which * 6) + 4, 15);
  };
  special(1, 10);
  special(6, 11);
  special(7, 12);
  constexpr std::uint8_t special_colour = 14;

  ASSERT_TRUE(overland());
  EXPECT_EQ(side(0, 0), overland_colour(13, 10)) << "the first never is";
  EXPECT_EQ(side(0, 1), special_colour) << "the sixth always is";
  EXPECT_EQ(side(0, 2), special_colour) << "the seventh, until its bit is set";

  area_word(0x340, 1);
  ASSERT_TRUE(overland());
  EXPECT_EQ(side(0, 2), overland_colour(13, 12));
}

TEST_F(WideFieldTest, FogCoversTheSidesAsItCoversTheWindow) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  box_->seams().enable("explored");
  ASSERT_TRUE(box_->seams().armed("explored"));
  ASSERT_TRUE(box_->automap().reveal(box_->automap().record_for_overland(6, 25),
                                     7, 12));

  ASSERT_TRUE(overland());

  // The cell the party has been on is plain, and the others are a checker
  // that goes on from the window's: a pixel whose column and row on the
  // screen add up to an even number is covered.
  const std::uint8_t walked = overland_colour(7, 12);
  EXPECT_EQ(side(-1, 2, 0, 0), walked);
  EXPECT_EQ(side(-1, 2, 1, 0), walked);
  const std::uint8_t unknown = overland_colour(13, 12);
  EXPECT_EQ(side(0, 2, 0, 0), 0);
  EXPECT_EQ(side(0, 2, 1, 0), unknown);
  EXPECT_EQ(side(0, 2, 0, 1), unknown);
  EXPECT_EQ(side(0, 2, 1, 1), 0);
  EXPECT_EQ(side(-3, 2, 20, 0), 0);
  EXPECT_EQ(side(-3, 2, 21, 0), overland_colour(5, 12));
}

TEST_F(WideFieldTest, FogCoversANeighbouringBandWhateverIsKnownOfIt) {
  travel(1, 3, 12);
  draw_overland(14, 10);
  box_->seams().enable("explored");
  // Column 13 of the table is the first of this band and 12 is the one
  // before it, which the record of the band before has been walked on.
  ASSERT_TRUE(box_->automap().reveal(box_->automap().record_for_overland(7, 26),
                                     0, 12));
  ASSERT_TRUE(box_->automap().reveal(box_->automap().record_for_overland(6, 25),
                                     12, 12));

  ASSERT_TRUE(overland());
  EXPECT_EQ(side(-1, 2, 0, 0), overland_colour(13, 12));
  EXPECT_EQ(side(-2, 2, 0, 0), 0);
}

TEST_F(WideFieldTest, AFoggedWindowIsStillTheOverland) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  box_->seams().enable("explored");
  for (unsigned y = 8; y < 8 + overland_window; ++y) {
    for (unsigned x = 8; x < 8 + overland_window; ++x) {
      if (((x + y) & 1U) == 0) {
        frame_[(y * frame_width) + x] = 0;
      }
    }
  }
  EXPECT_TRUE(overland());
  box_->seams().disable("explored");
  painter_->forget();
  EXPECT_FALSE(overland());
}

TEST_F(WideFieldTest, APictureInTheWindowIsNoOverland) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  ASSERT_TRUE(overland());

  // The program's pictures are 88 by 88, in the middle of the window.
  fill(16, 16, 88, 88, 15, overland_window);
  EXPECT_FALSE(overland());
}

TEST_F(WideFieldTest, AFigureStoodOverTheMapLeavesTheSides) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  ASSERT_TRUE(overland());

  fill(40, 30, 40, 74, 15, overland_window);
  ASSERT_TRUE(overland());
  EXPECT_EQ(side(0, 0), overland_colour(13, 10));
  // But it is no window to begin from.
  painter_->forget();
  EXPECT_FALSE(overland());
}

TEST_F(WideFieldTest, ThePartysOwnSquareMayShowAnything) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  fill(2 * int{square}, 2 * int{square}, square, square, 15, overland_window);
  EXPECT_TRUE(overland());
}

TEST_F(WideFieldTest, TheSidesGoWithTheWindowOnTheScreenAndNotWithMemory) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  ASSERT_TRUE(overland());

  // The party has moved in memory and nothing is drawn yet.
  travel(0, 11, 12);
  ASSERT_TRUE(overland());
  EXPECT_EQ(side(0, 0), overland_colour(13, 10));

  // The frame comes while the window is being put up, part way along a row.
  draw_overland(9, 10, 39);
  fill(0, 39, 16, 1, overland_colour(9, 11), overland_window);
  ASSERT_TRUE(overland());
  EXPECT_EQ(side(0, 0), overland_colour(13, 10));

  draw_overland(9, 10);
  ASSERT_TRUE(overland());
  EXPECT_EQ(side(0, 0), overland_colour(14, 10));
}

TEST_F(WideFieldTest, ForgottenSidesAreNotPutBesideAWindowMemoryHasLeft) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  ASSERT_TRUE(overland());

  travel(0, 11, 12);
  painter_->forget();
  EXPECT_FALSE(overland());
}

TEST_F(WideFieldTest, AChangedModeLeavesTheSidesWhileTheWindowStands) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  ASSERT_TRUE(overland());

  data(program.data_game_mode, program.mode_camp);
  ASSERT_TRUE(overland());
  EXPECT_EQ(side(0, 0), overland_colour(13, 10));

  fill(0, 0, overland_window, overland_window, 0, overland_window);
  EXPECT_FALSE(overland());
}

TEST_F(WideFieldTest, SquaresWhosePicturesAreOutsideMemoryAreRefused) {
  travel(0, 10, 12);
  draw_overland(8, 10);
  far_word(where_.data_square_banks, 0xFFF0);
  EXPECT_FALSE(overland());

  battle(20, 9, {});
  draw_ground(20, 9);
  EXPECT_FALSE(fight());
}

TEST_F(WideFieldTest, AProgramWithoutARowHasNoSides) {
  load(champions_of_krynn);
  travel(0, 10, 12);
  draw_overland(8, 10);
  EXPECT_FALSE(overland());

  battle(20, 9, {{.x = 22, .y = 10}});
  draw_ground(20, 9);
  EXPECT_FALSE(fight());
}

TEST_F(WideFieldTest, AnOverlandThatIsNoFieldHasNoSides) {
  // Only the first game's is squares the party walks about on.
  load(curse_of_the_azure_bonds);
  travel(0, 10, 12);
  draw_overland(8, 10);
  EXPECT_FALSE(overland());
}

// --- A fight ----------------------------------------------------------------

/// A fight in each program there is a row for.
class FightFieldTest : public WideFieldTest,
                       public ::testing::WithParamInterface<layout> {
 protected:
  FightFieldTest() : WideFieldTest(GetParam()) {}
};
INSTANTIATE_TEST_SUITE_P(Programs, FightFieldTest,
                         ::testing::Values(pool, curse, secret, darkness),
                         [](const ::testing::TestParamInfo<layout>& which) {
                           return std::string{which.param.name};
                         });

TEST_P(FightFieldTest, AFightsSidesAreTheNextSquaresOverAndWhoIsOnThem) {
  const fighter inside{.x = 22, .y = 10};
  const fighter left{.x = 19, .y = 11, .slot = 1};
  const fighter right{.x = 28, .y = 12, .facing = 6, .slot = 2};
  battle(20, 9, {inside, left, right});
  draw_ground(20, 9);
  draw_figure(inside, 20, 9);

  ASSERT_TRUE(fight());

  EXPECT_EQ(side(-3, 0, 20), ground_colour(17, 9));
  EXPECT_EQ(side(-2, 0), ground_colour(18, 9));
  EXPECT_EQ(side(-1, 0), ground_colour(19, 9));
  EXPECT_EQ(side(0, 0), ground_colour(27, 9));
  EXPECT_EQ(side(1, 0), ground_colour(28, 9));
  EXPECT_EQ(side(2, 0, 3), ground_colour(29, 9));
  // Each is half a figure and half the ground it stands on, and the one
  // that faces west is the other way about.
  EXPECT_EQ(side(-1, 2, 4), figure_colour(1));
  EXPECT_EQ(side(-1, 2, 20), ground_colour(19, 11));
  EXPECT_EQ(side(1, 3, 4), ground_colour(28, 12));
  EXPECT_EQ(side(1, 3, 20), figure_colour(2));
}

TEST_P(FightFieldTest, ANarrowerPictureHasTheFightNextToItsWindow) {
  const fighter inside{.x = 22, .y = 10};
  const fighter left{.x = 19, .y = 11, .slot = 1};
  const fighter right{.x = 28, .y = 12, .facing = 6, .slot = 2};
  battle(20, 9, {inside, left, right});
  draw_ground(20, 9);
  draw_figure(inside, 20, 9);
  border(22, 22);
  expect_the_middle_at_every_width(fight_window);
}

TEST_P(FightFieldTest, OffTheGridIsTheGroundTheProgramDrawsThere) {
  const fighter inside{.x = 2, .y = 10};
  battle(1, 9, {inside});
  draw_ground(1, 9);
  draw_figure(inside, 1, 9);

  ASSERT_TRUE(fight());
  EXPECT_EQ(side(-1, 0), ground_colour(0, 9));
  EXPECT_EQ(side(-2, 0), off_grid_colour);
}

TEST_P(FightFieldTest, ALargeFigureHalfInTheWindowHasItsOtherHalfBesideIt) {
  fighter giant{.x = 26, .y = 10, .shape = 4};
  battle(20, 9, {giant});
  draw_ground(20, 9);
  draw_figure(giant, 20, 9);
  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 1, 4), figure_colour(0) + 1);
  EXPECT_EQ(side(0, 2, 4), figure_colour(0) + 1);
  EXPECT_EQ(side(0, 2, 20), ground_colour(27, 11));
  EXPECT_EQ(side(0, 3, 4), ground_colour(27, 12));

  giant.facing = 6;
  battle(20, 9, {giant});
  draw_ground(20, 9);
  draw_figure(giant, 20, 9);
  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 1, 4), ground_colour(27, 10));
  EXPECT_EQ(side(0, 1, 20), figure_colour(0));
}

TEST_P(FightFieldTest, TheMarkerIsUnderBothHalvesOfALargeFigure) {
  const fighter giant{.x = 26, .y = 10, .shape = 4};
  battle(20, 9, {giant});
  draw_ground(20, 9);
  draw_figure(giant, 20, 9, true);

  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 1, 4), figure_colour(0) + 1);
  EXPECT_EQ(side(0, 1, 20), marker_colour);
  EXPECT_EQ(side(0, 2, 20), marker_colour);
  EXPECT_EQ(side(0, 3, 20), ground_colour(27, 12));
}

TEST_P(FightFieldTest, WhoIsOffTheGridOrOutOfTheFightIsNotDrawn) {
  const fighter inside{.x = 22, .y = 10};
  const fighter fallen{.x = 27, .y = 11, .shape = 0, .slot = 1};
  const fighter held{.x = 27, .y = 12, .slot = 2, .in_fight = false};
  battle(20, 9, {inside, fallen, held});
  draw_ground(20, 9);
  draw_figure(inside, 20, 9);

  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 2, 4), ground_colour(27, 11));
  EXPECT_EQ(side(0, 3, 4), ground_colour(27, 12));
}

TEST_P(FightFieldTest, AFightsSidesStayUntilItsWindowHasScrolled) {
  const fighter inside{.x = 24, .y = 10};
  battle(20, 9, {inside});
  draw_ground(20, 9);
  draw_figure(inside, 20, 9);
  ASSERT_TRUE(fight());

  battle(23, 9, {inside});
  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 0), ground_colour(27, 9));

  draw_ground(23, 9);
  draw_figure(inside, 23, 9);
  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 0), ground_colour(30, 9));
}

TEST_P(FightFieldTest, AScrolledWindowIsFollowedWithAFigureStillToBeDrawn) {
  const fighter inside{.x = 24, .y = 10};
  battle(20, 9, {inside});
  draw_ground(20, 9);
  draw_figure(inside, 20, 9);
  ASSERT_TRUE(fight());

  // The figure has gone to a square the screen shows bare, and the ground
  // there is what the window had at that place before it scrolled: the one
  // square of it that could be the old window.
  const fighter moved{.x = 26, .y = 10};
  battle(23, 9, {moved});
  ram()[(std::uint32_t{block_segment} * 16U) + 7 + (10 * 50) + 26] =
      ground_colour(23, 10);
  draw_ground(23, 9);
  fill(3 * int{square}, int{square}, square, square, ground_colour(23, 10),
       fight_window);
  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 0), ground_colour(30, 9));
}

TEST_P(FightFieldTest, AFigureStaysBesideTheWindowUntilTheWindowHasIt) {
  const fighter inside{.x = 22, .y = 10};
  fighter walker{.x = 27, .y = 12, .slot = 1};
  battle(20, 9, {inside, walker});
  draw_ground(20, 9);
  draw_figure(inside, 20, 9);
  ASSERT_TRUE(fight());
  ASSERT_EQ(side(0, 3, 4), figure_colour(1));

  walker.x = 26;
  battle(20, 9, {inside, walker});
  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 3, 4), figure_colour(1));

  draw_figure(walker, 20, 9);
  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 3, 4), ground_colour(27, 12));
}

TEST_P(FightFieldTest, WhatFliesThroughAFightLeavesTheSidesBeside) {
  const fighter inside{.x = 22, .y = 10};
  battle(20, 9, {inside});
  draw_ground(20, 9);
  draw_figure(inside, 20, 9);
  fill(100, 100, 24, 24, 15, fight_window);
  ASSERT_TRUE(fight());
  EXPECT_EQ(side(0, 0), ground_colour(27, 9));
}

TEST_P(FightFieldTest, AFightWhoseWindowIsNotUpHasNoSides) {
  battle(20, 9, {{.x = 22, .y = 10}});
  EXPECT_FALSE(fight());
}

TEST_P(FightFieldTest, AWindowThatIsNoLongerAFightsIsGivenUp) {
  const fighter inside{.x = 22, .y = 10};
  battle(20, 9, {inside});
  draw_ground(20, 9);
  draw_figure(inside, 20, 9);
  ASSERT_TRUE(fight());

  fill(0, 0, fight_window, fight_window, 0, fight_window);
  EXPECT_TRUE(fight()) << "for a moment it may only be being drawn";
  int frames = 0;
  while (fight() && frames < 600) {
    ++frames;
  }
  EXPECT_LT(frames, 60);
}

}  // namespace
}  // namespace amberfolio::machine
