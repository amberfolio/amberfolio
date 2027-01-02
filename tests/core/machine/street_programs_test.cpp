// SPDX-License-Identifier: AGPL-3.0-only
//
// Reading the street out of each program there is a row for after the first
// (street_reader.h, #722). presentation_test.cpp has Pool of Radiance's.
//
// The memory is this test's own: one wall of tiles it makes up, and a sky, a
// ground and a mountain of one colour each, laid out as each program keeps
// its own.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/log.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/street_backdrop.h"
#include "amberfolio/machine/street_reader.h"
#include "amberfolio/machine/street_view.h"
#include "amberfolio/machine/street_walk.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

/// Where one program keeps it. Four planes with four bytes of mask to eight
/// pixels, or a byte a pixel.
struct layout {
  const program_profile* profile;
  const char* name;
  bool bytes;
  std::uint16_t data_walls;
  std::uint16_t data_tile_banks;
  std::uint16_t data_shapes;
  std::uint16_t data_figure_up;
  std::uint16_t data_picture_up;
  /// The four colours, whether there are pictures as well, and those.
  std::uint16_t data_backdrop;
  std::uint16_t data_scenery;
  std::uint16_t data_mountains;
  std::uint16_t data_sun;
  std::uint16_t data_ground;
  /// Or the two whole ones.
  std::uint16_t data_roofed;
  std::uint16_t data_open;
};
constexpr layout curse{.profile = &curse_of_the_azure_bonds,
                       .name = "CurseOfTheAzureBonds",
                       .bytes = false,
                       .data_walls = 0x721C,
                       .data_tile_banks = 0x65D0,
                       .data_shapes = 0x0ADA,
                       .data_figure_up = 0x8B62,
                       .data_picture_up = 0x8B63,
                       .data_backdrop = 0x7224,
                       .data_scenery = 0x5000,
                       .data_mountains = 0x723A,
                       .data_sun = 0x723E,
                       .data_ground = 0x7242,
                       .data_roofed = 0,
                       .data_open = 0};
constexpr layout secret{.profile = &secret_of_the_silver_blades,
                        .name = "SecretOfTheSilverBlades",
                        .bytes = false,
                        .data_walls = 0x89CA,
                        .data_tile_banks = 0x7DEA,
                        .data_shapes = 0x0AD8,
                        .data_figure_up = 0xA4AC,
                        .data_picture_up = 0xA4AD,
                        .data_backdrop = 0x89D2,
                        .data_scenery = 0x6816,
                        .data_mountains = 0x89E8,
                        .data_sun = 0x89EC,
                        .data_ground = 0x89F0,
                        .data_roofed = 0,
                        .data_open = 0};
constexpr layout pools{.profile = &pools_of_darkness,
                       .name = "PoolsOfDarkness",
                       .bytes = true,
                       .data_walls = 0xA9E6,
                       .data_tile_banks = 0x9DA8,
                       .data_shapes = 0x0D64,
                       .data_figure_up = 0xC56E,
                       .data_picture_up = 0xC56F,
                       .data_backdrop = 0,
                       .data_scenery = 0,
                       .data_mountains = 0,
                       .data_sun = 0,
                       .data_ground = 0,
                       .data_roofed = 0xC616,
                       .data_open = 0xC61A};

constexpr std::uint16_t image_segment = 0x1000;
constexpr std::uint32_t area_at = 0x50000;
constexpr std::uint32_t map_at = 0x51000;
constexpr std::uint32_t walls_at = 0x52000;
constexpr std::uint32_t tiles_at = 0x53000;
constexpr std::uint32_t mountains_at = 0x58000;
constexpr std::uint32_t sun_at = 0x5A000;
constexpr std::uint32_t ground_at = 0x5C000;
constexpr std::uint32_t roofed_at = 0x60000;
constexpr std::uint32_t open_at = 0x64000;

constexpr std::uint8_t sky = 11;
constexpr std::uint8_t brick = 4;
constexpr std::uint8_t mountain = 7;
constexpr std::uint8_t sun = 14;
constexpr std::uint8_t grass = 2;
/// What is not there in a picture that is a byte a pixel.
constexpr std::uint8_t gone = 13;
constexpr std::uint16_t area_hour = 0x192;

class ProgramStreetTest : public ::testing::TestWithParam<layout> {
 protected:
  ProgramStreetTest()
      : where_(GetParam()),
        box_(std::make_unique<machine>(memory_layout::pc, &log_)) {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(where_.profile->fingerprint, digest));
    box_->seams().loaded(digest, image_segment);
    const program_profile& profile = *where_.profile;
    data(profile.data_game_mode, profile.mode_adventure);
    data(profile.data_area_id, 3);
    far_word(profile.data_area_record, area_at);
    area(profile.area_shown_in_3d, 1);
    far_word(profile.data_map_pointer, map_at);
    far_word(where_.data_walls, walls_at);
    stand(5, 9, 0);

    // A wall two squares ahead, of the first kind: tiles of brick, and its
    // first is one whose left half is not there.
    ram()[map_at + (7 * 16) + 5] = 0x10;
    std::fill_n(ram().begin() + walls_at, 0x9C * 15, std::uint8_t{2});
    ram()[walls_at + 54] = 1;
    tile(0, 4);
    tile(1, 0);
    for (unsigned bank = 0; bank < 4; ++bank) {
      far_word(where_.data_tile_banks + (4 * bank), tiles_at);
    }
    for (unsigned i = 0; i < 10; ++i) {
      // The picture of a wall just there is the large one, the rest of them
      // a tile in the middle of the window.
      data(where_.data_shapes + i, 54);
      data(where_.data_shapes + 10 + i, 1);
      data(where_.data_shapes + 20 + i, 1);
      data(where_.data_shapes + 30 + (2 * i), 5);
      data(where_.data_shapes + 50 + (2 * i), 5);
    }
    if (where_.bytes) {
      whole(where_.data_roofed, roofed_at, 21);
      whole(where_.data_open, open_at, 22);
    } else {
      data(where_.data_scenery, 1);
      for (unsigned i = 0; i < 4; ++i) {
        data(where_.data_backdrop + i, static_cast<std::uint8_t>(sky + i));
      }
      planes(where_.data_mountains, mountains_at, 16, 11, mountain);
      planes(where_.data_sun, sun_at, 24, 3, sun);
      planes(where_.data_ground, ground_at, 48, 11, grass);
    }
  }

  [[nodiscard]] std::span<std::uint8_t> ram() { return box_->memory().ram(); }
  void data(unsigned offset, std::uint8_t value) {
    ram()[(std::uint32_t{image_segment} * 16U) +
          where_.profile->dgroup_offset() + offset] = value;
  }
  void word_at(std::uint32_t at, unsigned value) {
    ram()[at] = static_cast<std::uint8_t>(value & 0xFFU);
    ram()[at + 1] = static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
  }
  void far_word(unsigned offset, std::uint32_t to) {
    data(offset, 0);
    data(offset + 1, 0);
    data(offset + 2, static_cast<std::uint8_t>((to >> 4U) & 0xFFU));
    data(offset + 3, static_cast<std::uint8_t>(to >> 12U));
  }
  void area(std::uint16_t field, std::uint8_t value) {
    ram()[area_at + field] = value;
  }
  void stand(std::uint8_t x, std::uint8_t y, std::uint8_t facing) {
    data(where_.profile->data_party_x, x);
    data(where_.profile->data_party_y, y);
    data(where_.profile->data_party_facing, facing);
  }
  /// A roof over the square the party is on.
  void roof(bool there) {
    ram()[map_at + 0x200 + (9 * 16) + 5] = there ? 0x80 : 0;
  }

  /// A tile of brick, the leftmost pixels of it not there.
  void tile(unsigned which, unsigned without) {
    if (where_.bytes) {
      // Counted from nought here, and a tile of the number nought is none.
      ram()[tiles_at + 0x16] = gone;
      for (unsigned i = 0; i < 64; ++i) {
        ram()[tiles_at + 0x1B + ((which + 1) * 64) + i] =
            i % 8 < without ? gone : brick;
      }
      return;
    }
    constexpr std::uint32_t masks = 0x800;
    word_at(tiles_at + 0x13, masks);
    word_at(tiles_at + 0x15, tiles_at >> 4U);
    const auto there = static_cast<std::uint8_t>(0xFFU >> without);
    for (unsigned row = 0; row < 8; ++row) {
      const std::uint32_t at = (which * 32) + (row * 4);
      ram()[tiles_at + 0x17 + at + 2] = there;
      std::fill_n(ram().begin() + tiles_at + masks + at, 4,
                  static_cast<std::uint8_t>(~there));
    }
  }
  /// A picture of one colour in four planes, all of it there.
  void planes(unsigned pointer, std::uint32_t at, unsigned rows,
              unsigned columns, std::uint8_t color) {
    far_word(pointer, at);
    word_at(at, rows);
    word_at(at + 2, columns);
    const unsigned bytes = rows * columns * 4;
    word_at(at + 0x11, bytes);
    word_at(at + 0x13, 0x17 + bytes);
    word_at(at + 0x15, at >> 4U);
    for (unsigned i = 0; i < bytes; ++i) {
      ram()[at + 0x17 + i] = ((color >> (i % 4)) & 1U) != 0 ? 0xFF : 0x00;
      ram()[at + 0x17 + bytes + i] = 0;
    }
  }
  /// The whole view as one picture: a colour above the horizon, and the
  /// next below it.
  void whole(unsigned pointer, std::uint32_t at, std::uint8_t color) {
    far_word(pointer, at);
    for (unsigned i = 0; i < street_window_pixels; ++i) {
      ram()[at + 0x1B + i] = static_cast<std::uint8_t>(
          color + (i < street_window_pixels / 2 ? 0 : 10));
    }
  }

  [[nodiscard]] std::unique_ptr<street> read() {
    auto out = std::make_unique<street>();
    read_street(*box_, *out);
    return out;
  }
  /// A pixel of the program's own view from where the party stands.
  [[nodiscard]] std::uint8_t drawn(unsigned x, unsigned y) {
    std::array<std::uint8_t, street_window_pixels> view{};
    draw_street_window(*box_, read_party(*box_).party, view);
    return view[(std::size_t{y} * street_window_side) + x];
  }

  const layout& where_;
  diagnostic_log log_;
  std::unique_ptr<machine> box_;
};
[[nodiscard]] std::string name_of(
    const ::testing::TestParamInfo<layout>& which) {
  return which.param.name;
}

TEST_P(ProgramStreetTest, TheStreetIsTheMapsAndTheWallsTheProgramsOwn) {
  const street_reading now = read_party(*box_);
  ASSERT_TRUE(now.up);
  EXPECT_EQ(now.party.x, 5 + street_margin);
  EXPECT_EQ(now.party.y, 9 + street_margin);
  EXPECT_FALSE(now.figure);
  EXPECT_FALSE(now.picture);

  const auto place = read();
  EXPECT_EQ(place->sides[7 + street_margin][5 + street_margin][0], 1);
  const auto& wall = place->walls[1].pixels;
  EXPECT_EQ(wall[0], wall_see_through);
  EXPECT_EQ(wall[3], wall_see_through);
  EXPECT_EQ(wall[4], brick);
  EXPECT_EQ(wall[8], brick);
  // And the program's own picture of it, over what is behind.
  EXPECT_EQ(drawn(40, 40), drawn(39, 40));
  EXPECT_EQ(drawn(44, 40), brick);
  EXPECT_EQ(drawn(47, 47), brick);
  EXPECT_NE(drawn(48, 40), brick);
}

TEST_P(ProgramStreetTest, NoStreetIsReadWhereTheProgramShowsNone) {
  const program_profile& profile = *where_.profile;
  area(profile.area_shown_in_3d, 0);
  EXPECT_FALSE(read_party(*box_).up) << "a map that is walked on";
  area(profile.area_shown_in_3d, 1);
  ASSERT_TRUE(read_party(*box_).up);
  data(profile.data_area_id, 0);
  EXPECT_FALSE(read_party(*box_).up) << "the titles";
  data(profile.data_area_id, 3);
  data(profile.data_game_mode, profile.mode_camp);
  EXPECT_FALSE(read_party(*box_).up) << "a camp";
}

TEST_P(ProgramStreetTest, AScriptsFigureAndItsPictureAreToldOf) {
  data(where_.data_figure_up, 1);
  EXPECT_TRUE(read_party(*box_).figure);
  EXPECT_FALSE(read_party(*box_).picture);
  data(where_.data_figure_up, 0);
  data(where_.data_picture_up, 1);
  EXPECT_FALSE(read_party(*box_).figure);
  EXPECT_TRUE(read_party(*box_).picture);
}
INSTANTIATE_TEST_SUITE_P(Programs, ProgramStreetTest,
                         ::testing::Values(curse, secret, pools), name_of);

// --- Four colours, and a ground, mountains and the sun --------------------

class SceneryTest : public ProgramStreetTest {
 protected:
  void at_hour(std::uint8_t hour) { area(area_hour, hour); }
  [[nodiscard]] std::uint8_t looking(std::uint8_t facing, unsigned x,
                                     unsigned y) {
    stand(5, 9, facing);
    return drawn(x, y);
  }
};

TEST_P(SceneryTest, WithoutTheColoursForItThereAreOnlyFour) {
  data(where_.data_scenery, 0);
  const auto place = read();
  const auto row = [&](unsigned y) {
    return place->backdrop.pixels[std::size_t{y} * backdrop_rows];
  };
  EXPECT_EQ(row(42), sky);
  EXPECT_EQ(row(43), sky + 1);
  EXPECT_EQ(row(44), sky + 2);
  EXPECT_EQ(row(45), sky + 2);
  EXPECT_EQ(row(46), sky + 3);
  EXPECT_EQ(place->backdrop.marks[0].columns, 0);
}

TEST_P(SceneryTest, TheGroundIsOverTheLowerHalfAndTheMountainsAreNorth) {
  const auto place = read();
  EXPECT_EQ(place->backdrop.pixels[std::size_t{39} * backdrop_rows], sky);
  EXPECT_EQ(place->backdrop.pixels[std::size_t{40} * backdrop_rows], grass);
  EXPECT_EQ(place->backdrop.pixels.back(), grass);
  EXPECT_FALSE(place->backdrop.roofed);
  const sky_mark& range = place->backdrop.marks[0];
  EXPECT_EQ(range.middle, 0);
  EXPECT_EQ(range.columns, 88);
  EXPECT_EQ(range.rows, 16);
  EXPECT_EQ(range.pixels[0], mountain);
  EXPECT_EQ(looking(0, 20, 10), mountain);
  EXPECT_EQ(looking(2, 20, 10), sky);
}

TEST_P(SceneryTest, TheSunIsWhereTheProgramHasItBetweenItsTwoPlaces) {
  // At three it is in the seventh column of eight pixels looking east, and
  // nowhere else.
  at_hour(3);
  EXPECT_EQ(looking(2, 7 * 8, 2 * 8), sun);
  EXPECT_EQ(looking(4, 0, 2 * 8), sun);
  EXPECT_EQ(looking(6, 0, 2 * 8), sky);
  const sky_mark early = read()->backdrop.marks[1];
  EXPECT_EQ(early.columns, 24);
  EXPECT_EQ(early.top, 2 * 8);
  // Looking east its middle is 24 right of the view's, and looking south 32
  // left of it.
  EXPECT_EQ(early.middle, (88 + 24 + 176 - 32) / 2);

  at_hour(17);
  EXPECT_EQ(looking(6, 0, 4 * 8), sun);
  EXPECT_EQ(looking(4, 60, 4 * 8), sky);
  EXPECT_EQ(read()->backdrop.marks[1].middle, 264 - 32);

  at_hour(9);
  EXPECT_EQ(read()->backdrop.marks[1].columns, 0);
}

TEST_P(SceneryTest, UnderARoofOrANightSkyThereIsNothingInIt) {
  at_hour(3);
  roof(true);
  EXPECT_EQ(read()->backdrop.marks[0].columns, 0);
  EXPECT_EQ(looking(0, 20, 10), sky);
  roof(false);
  EXPECT_NE(read()->backdrop.marks[0].columns, 0);
  data(where_.data_backdrop, 1);
  EXPECT_EQ(read()->backdrop.marks[0].columns, 0);
  EXPECT_EQ(read()->backdrop.marks[1].columns, 0);
}
INSTANTIATE_TEST_SUITE_P(Programs, SceneryTest,
                         ::testing::Values(curse, secret), name_of);

// --- Two pictures of the whole ----------------------------------------------

class PicturedTest : public ProgramStreetTest {};

TEST_P(PicturedTest, TheSquareSaysWhetherThereIsACeiling) {
  auto place = read();
  EXPECT_FALSE(place->backdrop.roofed);
  EXPECT_EQ(place->backdrop.pixels.front(), 22);
  EXPECT_EQ(place->backdrop.pixels.back(), 32);
  roof(true);
  place = read();
  EXPECT_TRUE(place->backdrop.roofed);
  EXPECT_EQ(place->backdrop.pixels.front(), 21);
  EXPECT_EQ(place->backdrop.pixels.back(), 31);
  EXPECT_EQ(drawn(0, 0), 21);
}

TEST_P(PicturedTest, APictureThatIsNotLoadedYetIsBlack) {
  far_word(where_.data_open, 0);
  const auto place = read();
  EXPECT_EQ(place->backdrop.pixels.front(), 0);
  EXPECT_EQ(drawn(44, 40), brick);
}
INSTANTIATE_TEST_SUITE_P(Programs, PicturedTest, ::testing::Values(pools),
                         name_of);

}  // namespace
}  // namespace amberfolio::machine
