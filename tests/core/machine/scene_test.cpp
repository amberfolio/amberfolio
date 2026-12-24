// SPDX-License-Identifier: AGPL-3.0-only
//
// The scene read (scene.h, #520): where the party is and what is around
// it, read out of RAM.
//
// Every map here is this test's own: a few faces set by hand in the four
// planes the program's map format has, which is what the read is a reader
// of. What is under test is that format, the door rule the panel draws
// with, the sight rule, the guards, and the JSON a host is handed.

#include "amberfolio/machine/scene.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <tuple>

#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/log.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

// --- The facts the read is a reader of (docs/seams.md §10,
// docs/explored-overlay.md §2) ---------------------------------------------

constexpr std::uint16_t image_segment = 0x1000;
constexpr std::uint32_t dgroup_offset = 0xC7C0;

constexpr std::uint16_t data_game_mode = 0x49F3;
constexpr std::uint16_t data_view_kind = 0x49FA;
constexpr std::uint16_t data_in_transition = 0x442F;
constexpr std::uint16_t data_disk = 0x5376;
constexpr std::uint16_t data_area = 0x84DC;
constexpr std::uint16_t data_x = 0x6AAD;
constexpr std::uint16_t data_y = 0x6AAE;
constexpr std::uint16_t data_facing = 0x6AAF;
constexpr std::uint16_t data_map = 0x6A5C;
constexpr std::uint16_t data_record = 0x49D2;
constexpr std::uint16_t data_wall_set = 0x6AAE;
constexpr std::uint16_t data_terrain = 0x3648;
constexpr std::uint16_t data_bias = 0x3C76;

constexpr std::uint16_t record_geo = 0x18A;
constexpr std::uint16_t record_column = 0x186;
constexpr std::uint16_t record_row = 0x188;
constexpr std::uint16_t record_3d = 0x1CC;

/// Anywhere in conventional memory the record and the map can sit.
constexpr std::uint16_t record_segment = 0x5000;
constexpr std::uint16_t map_segment = 0x5100;

// The tactical grid's (docs/hosts.md §13).
constexpr std::uint16_t data_slot_records = 0x65B9;
constexpr std::uint16_t data_slot_squares = 0x5F27;
constexpr std::uint16_t data_actor = 0x5D92;
constexpr std::uint16_t data_body_count = 0x6715;
constexpr std::uint16_t data_bodies = 0x66DD;
constexpr std::uint16_t data_combat_block = 0x6716;
constexpr std::uint16_t data_ground_cost = 0x2744;
constexpr std::uint16_t record_status = 0x10C;
constexpr std::uint16_t record_in_fight = 0x10D;
constexpr std::uint16_t record_side = 0x10E;
constexpr std::uint16_t record_computer = 0x10F;
constexpr std::uint16_t record_ac = 0x111;
constexpr std::uint16_t record_hp = 0x11B;
constexpr std::uint16_t combat_record_bytes = 0x120;
constexpr std::uint8_t ground_open = 0x17;
constexpr std::uint16_t combat_block_segment = 0x5200;
constexpr std::uint16_t combat_records_segment = 0x5400;

constexpr unsigned north = 0;
constexpr unsigned east = 2;
constexpr unsigned south = 4;
constexpr unsigned west = 6;

struct rig {
  rig() : box(std::make_unique<machine>(memory_layout::pc, &log)) {}

  void load_baseline() const {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(known_editions().front().fingerprint, digest));
    box->seams().loaded(digest, image_segment);
  }

  [[nodiscard]] std::span<std::uint8_t> ram() const {
    return box->memory().ram();
  }
  [[nodiscard]] static std::uint32_t data_base() {
    return (std::uint32_t{image_segment} * 16U) + dgroup_offset;
  }

  void data(std::uint16_t offset, std::uint8_t value) const {
    ram()[data_base() + offset] = value;
  }
  void data_word(std::uint16_t offset, std::uint16_t value) const {
    data(offset, static_cast<std::uint8_t>(value & 0xFFU));
    data(static_cast<std::uint16_t>(offset + 1),
         static_cast<std::uint8_t>(value >> 8U));
  }
  void record_word(std::uint16_t offset, std::uint16_t value) const {
    const std::uint32_t at = (std::uint32_t{record_segment} * 16U) + offset;
    ram()[at] = static_cast<std::uint8_t>(value & 0xFFU);
    ram()[at + 1] = static_cast<std::uint8_t>(value >> 8U);
  }

  /// One face of one square: its wall-face nibble and its two style bits
  /// (0 solid, 1 a way through, 2 shut).
  void face(unsigned x, unsigned y, unsigned lane, std::uint8_t nibble,
            std::uint8_t style) const {
    const std::uint32_t base = std::uint32_t{map_segment} * 16U;
    const unsigned cell = (y * 16U) + x;
    std::uint8_t& faces = ram()[base + (lane < 4 ? 0U : 0x100U) + cell];
    const bool high = lane == north || lane == south;
    faces = high ? static_cast<std::uint8_t>((faces & 0x0FU) | (nibble << 4U))
                 : static_cast<std::uint8_t>((faces & 0xF0U) | nibble);
    std::uint8_t& styles = ram()[base + 0x300U + cell];
    styles = static_cast<std::uint8_t>((styles & ~(3U << lane)) |
                                       (unsigned{style} << lane));
  }

  /// The interior screen, with the party at (x, y) facing `facing` on
  /// disk 3, area 0.
  void interior(std::uint8_t x, std::uint8_t y, std::uint8_t facing) const {
    data(data_game_mode, 4);
    data(data_view_kind, 1);
    data(data_disk, 3);
    data(data_area, 0);
    data(data_x, x);
    data(data_y, y);
    data(data_facing, facing);
    data_word(data_record, 0);
    data_word(data_record + 2, record_segment);
    data_word(data_map, 0);
    data_word(data_map + 2, map_segment);
    // No wall set loaded that the door table names.
    for (std::uint16_t slot = 1; slot <= 3; ++slot) {
      data_word(static_cast<std::uint16_t>(data_wall_set + (slot * 4U)),
                0xFFFF);
    }
  }

  /// The travel view on the first wilderness area, the party at (column,
  /// row) facing south, and every terrain byte of the table its own index
  /// in a row so a cell says where it was read from.
  void travel(std::uint16_t column, std::uint16_t row) const {
    data(data_game_mode, 3);
    data(data_view_kind, 2);
    data(data_disk, 6);
    data(data_area, 25);
    data(data_facing, 4);
    data(data_bias + 2, 0);
    data_word(data_record, 0);
    data_word(data_record + 2, record_segment);
    record_word(record_column, column);
    record_word(record_row, row);
    record_word(record_3d, 0);
    for (std::uint16_t r = 0; r < 36; ++r) {
      for (std::uint16_t c = 0; c < 44; ++c) {
        data(static_cast<std::uint16_t>(data_terrain + (r * 44U) + c),
             static_cast<std::uint8_t>(c));
      }
    }
  }

  [[nodiscard]] static std::uint32_t record_at(unsigned slot) {
    return (std::uint32_t{combat_records_segment} * 16U) +
           (slot * combat_record_bytes);
  }
  void combat_record_byte(unsigned slot, std::uint16_t offset,
                          std::uint8_t value) const {
    ram()[record_at(slot) + offset] = value;
  }
  void far_pointer(std::uint16_t offset, std::uint32_t linear) const {
    data_word(offset, static_cast<std::uint16_t>(linear & 0x0FU));
    data_word(static_cast<std::uint16_t>(offset + 2),
              static_cast<std::uint16_t>(linear >> 4U));
  }

  /// A fight with no one in it yet: the window's top-left at (x, y), every
  /// square open ground that costs one, and that ground's cost set.
  void combat(std::uint8_t x, std::uint8_t y) const {
    data(data_game_mode, 5);
    data(data_disk, 6);
    data(data_area, 25);
    data_word(data_combat_block, 0);
    data_word(data_combat_block + 2, combat_block_segment);
    const std::uint32_t block = std::uint32_t{combat_block_segment} * 16U;
    ram()[block + 2] = x;
    ram()[block + 3] = y;
    for (unsigned i = 0; i < 50U * 25U; ++i) {
      ram()[block + 7 + i] = ground_open;
    }
    data(static_cast<std::uint16_t>(data_ground_cost + (ground_open * 4U)), 1);
    data(data_slot_squares + 3, 0);
  }

  /// One figure in the next slot: its name, side, square and shape, in the
  /// fight and okay, commanded by the player if on the party's side.
  unsigned figure(std::string_view name, bool enemy, std::uint8_t x,
                  std::uint8_t y, std::uint8_t shape = 1) const {
    const unsigned slot =
        static_cast<unsigned>(ram()[data_base() + data_slot_squares + 3]) + 1U;
    data(data_slot_squares + 3, static_cast<std::uint8_t>(slot));
    combat_record_byte(slot, 0, static_cast<std::uint8_t>(name.size()));
    for (std::size_t i = 0; i < name.size(); ++i) {
      combat_record_byte(slot, static_cast<std::uint16_t>(1 + i),
                         static_cast<std::uint8_t>(name[i]));
    }
    combat_record_byte(slot, record_in_fight, 1);
    combat_record_byte(slot, record_side, enemy ? 1 : 0);
    combat_record_byte(slot, record_computer, enemy ? 1 : 0);
    combat_record_byte(slot, record_ac, 0x3C - 4);
    combat_record_byte(slot, record_hp, 20);
    far_pointer(static_cast<std::uint16_t>(data_slot_records + (slot * 4U)),
                record_at(slot));
    const auto squares =
        static_cast<std::uint16_t>(data_slot_squares + (slot * 4U));
    data(squares, x);
    data(static_cast<std::uint16_t>(squares + 1), y);
    data(static_cast<std::uint16_t>(squares + 2),
         static_cast<std::uint8_t>(slot));
    data(static_cast<std::uint16_t>(squares + 3), shape);
    return slot;
  }

  void acting(unsigned slot) const { far_pointer(data_actor, record_at(slot)); }

  [[nodiscard]] scene read() const {
    scene out{};
    last = read_scene(*box, out);
    return out;
  }

  [[nodiscard]] std::string json() const {
    scene now{};
    (void)read_scene(*box, now);
    std::string text(scene_json(now, {}) + 1, '\0');
    text.resize(scene_json(now, text));
    return text;
  }

  diagnostic_log log;
  std::unique_ptr<machine> box;
  mutable scene_trouble last{scene_trouble::none};
};

/// The square at (x, y) among the first `count` of `in`, or null.
[[nodiscard]] const scene_square* square(std::span<const scene_square> in,
                                         std::size_t count, unsigned x,
                                         unsigned y) {
  for (std::size_t i = 0; i < count; ++i) {
    if (in[i].x == x && in[i].y == y) {
      return &in[i];
    }
  }
  return nullptr;
}

// --- Nothing known ----------------------------------------------------------

TEST(Scene, NoProgramIsNoScene) {
  const rig r;
  const scene s = r.read();
  EXPECT_EQ(r.last, scene_trouble::no_program);
  EXPECT_EQ(s.screen, scene_screen::none);
  EXPECT_EQ(r.json(), "null");
}

TEST(Scene, AProgramThisBuildHasNoFactsForIsNoScene) {
  const rig r;
  sha256_digest other{};
  other.bytes[0] = 0x5A;
  r.box->seams().loaded(other, image_segment);
  r.interior(5, 5, north);
  (void)r.read();
  EXPECT_EQ(r.last, scene_trouble::wrong_binary);
  EXPECT_STREQ(scene_trouble_name(scene_trouble::wrong_binary), "wrong_binary");
}

TEST(Scene, AScreenNoShapeCoversIsNoScene) {
  const rig r;
  r.load_baseline();
  r.data(data_game_mode, 2);  // the camp
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
  EXPECT_EQ(r.json(), "null");
}

TEST(Scene, AScriptedMoveIsNoScene) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, north);
  r.data(data_in_transition, 1);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(Scene, AMapNotLoadedIsNoScene) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, north);
  r.data_word(data_map + 2, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(Scene, AFacingThatIsNotACardinalIsNoScene) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, 3);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

// --- The interior screen ----------------------------------------------------

TEST(SceneExplore, SaysWhereThePartyIsAndWhatTheMapIsCalled) {
  const rig r;
  r.load_baseline();
  r.interior(7, 5, east);
  const scene s = r.read();
  ASSERT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.x, 7);
  EXPECT_EQ(s.y, 5);
  EXPECT_EQ(s.facing, east);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "NEW PHLAN");
}

TEST(SceneExplore, AZoneNameLosesItsSoftBreaks) {
  const rig r;
  r.load_baseline();
  r.interior(7, 5, east);
  r.data(data_disk, 6);
  r.data(data_area, 1);
  const scene s = r.read();
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "BUCCANEER BASE");
}

TEST(SceneExplore, ASubMapThatIsADistrictOfItsOwnHasItsOwnName) {
  const rig r;
  r.load_baseline();
  r.interior(7, 5, east);
  r.data(data_disk, 1);
  r.data(data_area, 24);
  // The Temple of Bane's script loads its own grid or the Wealthy Area's.
  r.record_word(record_geo, 24);
  const scene temple = r.read();
  EXPECT_EQ(std::string_view(temple.zone.data(), temple.zone_length),
            "TEMPLE OF BANE");
  r.record_word(record_geo, 31);
  const scene wealthy = r.read();
  EXPECT_EQ(std::string_view(wealthy.zone.data(), wealthy.zone_length),
            "WEALTHY AREA");
}

/// The western wilderness's grid, the party at (x, y) on it, with one lair
/// walled off: the squares 14 to 1 by 1 to 2, which wrap round the west
/// edge, around the ankheg lair's entrance at (0, 2). Everything else on
/// this test's grid is one open region holding the other three entrances.
void in_a_wilderness_lair(const rig& r, std::uint8_t x, std::uint8_t y) {
  r.interior(x, y, east);
  r.data(data_disk, 6);
  r.data(data_area, 25);
  r.record_word(record_geo, 25);
  for (const unsigned column : {14U, 15U, 0U, 1U}) {
    r.face(column, 1, north, 1, 0);
    r.face(column, 2, south, 1, 0);
  }
  for (const unsigned row : {1U, 2U}) {
    r.face(14, row, west, 1, 0);
    r.face(1, row, east, 1, 0);
  }
}

TEST(SceneExplore, AWildernessLairIsNamedByTheSquaresAroundItsEntrance) {
  const rig r;
  r.load_baseline();
  // Across the west edge from the entrance, and still the same lair.
  in_a_wilderness_lair(r, 14, 1);
  const scene lair = r.read();
  EXPECT_EQ(std::string_view(lair.zone.data(), lair.zone_length),
            "ANKHEG LAIR");
  // Outside its walls: a region with three entrances in it is no one lair.
  r.data(data_x, 5);
  r.data(data_y, 5);
  const scene outside = r.read();
  EXPECT_EQ(std::string_view(outside.zone.data(), outside.zone_length),
            "WILDERNESS");
}

TEST(SceneExplore, AWayThroughIsNotAWallBetweenLairs) {
  const rig r;
  r.load_baseline();
  in_a_wilderness_lair(r, 0, 2);
  r.face(1, 2, east, 1, 1);
  const scene s = r.read();
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "WILDERNESS");
}

TEST(SceneExplore, AMapWithNoNameIsItsNumber) {
  const rig r;
  r.load_baseline();
  r.interior(7, 5, east);
  r.data(data_area, 99);
  const scene s = r.read();
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "AREA 99");
}

TEST(SceneExplore, TellsTheFiveKindsOfFaceApart) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, north);
  // A shut face of kind 3 elsewhere on the map is the evidence that kind 3
  // is a door; kind 5, passable and never seen shut, is then an opening.
  r.face(0, 0, north, 3, 2);
  r.face(5, 5, north, 1, 0);  // a wall
  r.face(5, 5, east, 3, 1);   // a door, open
  r.face(5, 5, south, 5, 1);  // an opening
  r.face(5, 5, west, 3, 2);   // a shut door
  const scene s = r.read();
  ASSERT_GE(s.view_count, 1);
  const scene_square& here = s.view[0];
  EXPECT_EQ(here.x, 5);
  EXPECT_EQ(here.y, 5);
  EXPECT_EQ(here.face(north), scene_face::wall);
  EXPECT_EQ(here.face(east), scene_face::door);
  EXPECT_EQ(here.face(south), scene_face::opening);
  EXPECT_EQ(here.face(west), scene_face::shut);
}

TEST(SceneExplore, AMapNothingIsKnownAboutCallsEveryWayThroughADoor) {
  // The panel's pre-nibble rule: no shut face anywhere and no wall set the
  // table names, so a passable face is a door rather than an arch.
  const rig r;
  r.load_baseline();
  r.interior(5, 5, north);
  r.face(5, 5, east, 5, 1);
  EXPECT_EQ(r.read().view[0].face(east), scene_face::door);
}

TEST(SceneExplore, AWallRecordedOnTheFarSideIsAWall) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, north);
  r.face(6, 5, west, 1, 0);   // only the neighbour records the border
  r.face(5, 6, north, 3, 2);  // a shut door, only on the far side
  const scene s = r.read();
  EXPECT_EQ(s.view[0].face(east), scene_face::wall);
  EXPECT_EQ(s.view[0].face(south), scene_face::shut);
}

TEST(SceneExplore, TheEdgeOfTheMapBorrowsNothingFromTheOtherEdge) {
  const rig r;
  r.load_baseline();
  r.interior(0, 5, north);
  r.face(15, 5, east, 1, 0);
  EXPECT_EQ(r.read().view[0].face(west), scene_face::open);
}

TEST(SceneExplore, AroundIsThePartysOwnSquareTurnedToItsFacing) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, east);
  r.face(5, 5, east, 1, 0);
  r.face(5, 5, north, 3, 2);
  const std::string json = r.json();
  EXPECT_NE(json.find(R"("facing":"east")"), std::string::npos) << json;
  EXPECT_NE(json.find(R"("around":{"ahead":"wall","right":"open",)"
                      R"("behind":"open","left":"shut"})"),
            std::string::npos)
      << json;
}

TEST(SceneExplore, TheViewIsWhatSightReaches) {
  const rig r;
  r.load_baseline();
  r.interior(5, 10, north);
  // Open ahead for two squares and then a wall; a wall on the left of the
  // first square ahead, so sight does not reach past it.
  r.face(5, 8, north, 1, 0);
  r.face(5, 9, west, 1, 0);
  const scene s = r.read();
  const std::span<const scene_square> view(s.view);
  // Depth 0: (5,10) and both sides; depth 1: (5,9) and its right only;
  // depth 2: (5,8) and both sides; the wall ahead of it ends sight.
  EXPECT_EQ(s.view_count, 8);
  EXPECT_EQ(s.view[0].x, 5);
  EXPECT_EQ(s.view[0].y, 10);
  EXPECT_NE(square(view, s.view_count, 4, 10), nullptr);
  EXPECT_NE(square(view, s.view_count, 6, 9), nullptr);
  EXPECT_EQ(square(view, s.view_count, 4, 9), nullptr);
  EXPECT_NE(square(view, s.view_count, 5, 8), nullptr);
  EXPECT_EQ(square(view, s.view_count, 5, 7), nullptr);
}

TEST(SceneExplore, SightDoesNotGoThroughADoorway) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, north);
  r.face(5, 5, north, 3, 1);
  const scene s = r.read();
  const std::span<const scene_square> view(s.view);
  EXPECT_EQ(square(view, s.view_count, 5, 4), nullptr);
  EXPECT_EQ(s.view[0].face(north), scene_face::door);
}

TEST(SceneExplore, TheMapIsNullWhileTheAutomapIsOff) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, north);
  // Explored in the store, but nobody is keeping it.
  automap_state& store = r.box->automap();
  (void)store.reveal(store.record_for(3, 0, 0), 5, 5);
  const scene s = r.read();
  EXPECT_FALSE(s.map_kept);
  EXPECT_EQ(s.map_count, 0);
  EXPECT_NE(r.json().find(R"("map":null)"), std::string::npos);
}

TEST(SceneExplore, TheMapIsEveryRevealedSquareWhileTheAutomapIsOn) {
  const rig r;
  r.load_baseline();
  ASSERT_EQ(r.box->seams().enable("automap"), seam_reason::none);
  r.interior(5, 5, north);
  r.face(5, 4, east, 1, 0);
  // The loaded geometry block is the third byte of the map's identity.
  r.record_word(record_geo, 2);
  automap_state& store = r.box->automap();
  automap_record& map = store.record_for(3, 0, 2);
  (void)store.reveal(map, 5, 5);
  (void)store.reveal(map, 5, 4);
  // Another grid under the same area is not this one.
  (void)store.reveal(store.record_for(3, 0, 0), 9, 9);

  const scene s = r.read();
  EXPECT_TRUE(s.map_kept);
  ASSERT_EQ(s.map_count, 2);
  // Row by row: (5,4) before (5,5).
  EXPECT_EQ(s.map[0].y, 4);
  EXPECT_EQ(s.map[0].face(east), scene_face::wall);
  EXPECT_EQ(s.map[1].y, 5);
  EXPECT_NE(r.json().find(R"("map":[{"x":5,"y":4,"north":"open",)"
                          R"("east":"wall","south":"open","west":"open"},)"),
            std::string::npos)
      << r.json();
}

TEST(SceneExplore, InALairTheMapIsThatLairsSquaresAlone) {
  const rig r;
  r.load_baseline();
  ASSERT_EQ(r.box->seams().enable("automap"), seam_reason::none);
  in_a_wilderness_lair(r, 0, 2);
  automap_state& store = r.box->automap();
  automap_record& map = store.record_for(6, 25, 25);
  (void)store.reveal(map, 0, 2);
  (void)store.reveal(map, 15, 1);
  // Another lair on the same grid, explored on an earlier visit.
  (void)store.reveal(map, 5, 5);

  const scene in = r.read();
  ASSERT_EQ(in.map_count, 2);
  EXPECT_EQ(in.map[0].x, 15);
  EXPECT_EQ(in.map[1].x, 0);

  // Where no one lair can be named, the whole map, as before.
  r.data(data_x, 5);
  r.data(data_y, 5);
  EXPECT_EQ(r.read().map_count, 3);
}

TEST(SceneExplore, AnUnexploredMapIsAnEmptyListWhileTheAutomapIsOn) {
  const rig r;
  r.load_baseline();
  ASSERT_EQ(r.box->seams().enable("automap"), seam_reason::none);
  r.interior(5, 5, north);
  EXPECT_NE(r.json().find(R"("map":[])"), std::string::npos) << r.json();
}

// --- The overland -----------------------------------------------------------

TEST(SceneTravel, SaysTheColumnRowAndWindow) {
  const rig r;
  r.load_baseline();
  r.travel(3, 32);
  const scene s = r.read();
  ASSERT_EQ(s.screen, scene_screen::travel);
  EXPECT_EQ(s.x, 3);
  EXPECT_EQ(s.y, 32);
  EXPECT_EQ(s.facing, south);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "WILDERNESS");
  // The program's own clamps: the party in the middle cell.
  EXPECT_EQ(s.window_x, 1);
  EXPECT_EQ(s.window_y, 30);
  // Each terrain byte is its column in the table.
  EXPECT_EQ(s.window[0].terrain, 1);
  EXPECT_EQ(s.window[4].terrain, 5);
}

TEST(SceneTravel, AgainstTheEdgeTheWindowStopsWhereTheProgramStopsIt) {
  const rig r;
  r.load_baseline();
  r.travel(0, 35);
  const scene s = r.read();
  EXPECT_EQ(s.window_x, 0);
  EXPECT_EQ(s.window_y, 31);
}

TEST(SceneTravel, SaysWhatTheMoveStepDoesWithEachCell) {
  const rig r;
  r.load_baseline();
  r.travel(3, 32);
  r.data(static_cast<std::uint16_t>(data_terrain + (30U * 44U) + 1U), 0x4E);
  r.data(static_cast<std::uint16_t>(data_terrain + (30U * 44U) + 2U), 0x66);
  r.data(static_cast<std::uint16_t>(data_terrain + (30U * 44U) + 3U), 0x65);
  const scene s = r.read();
  EXPECT_EQ(s.window[0].move, scene_move::blocked);
  EXPECT_EQ(s.window[1].move, scene_move::river);
  EXPECT_EQ(s.window[2].move, scene_move::open);
  EXPECT_NE(r.json().find(R"("rows":[[{"terrain":78,"move":"blocked"},)"
                          R"({"terrain":102,"move":"river"},)"),
            std::string::npos)
      << r.json();
}

TEST(SceneTravel, TheWildernessDrawnIn3DIsNoScene) {
  const rig r;
  r.load_baseline();
  r.travel(3, 32);
  r.record_word(record_3d, 1);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(SceneTravel, APositionPastTheProgramsClampIsNoScene) {
  const rig r;
  r.load_baseline();
  r.travel(3, 36);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

// --- A fight ----------------------------------------------------------------

TEST(SceneCombat, ListsWhoIsInTheFightAndWhere) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.figure("HULK", false, 12, 8);
  r.figure("ORC", true, 14, 6);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  ASSERT_EQ(s.screen, scene_screen::combat);
  EXPECT_EQ(s.window_x, 10);
  EXPECT_EQ(s.window_y, 5);
  ASSERT_EQ(s.combatant_count, 2U);
  const scene_combatant& hulk = s.combatants[0];
  EXPECT_EQ(std::string_view(hulk.name.data(), hulk.name_length), "HULK");
  EXPECT_EQ(hulk.side, scene_side::party);
  EXPECT_TRUE(hulk.player);
  EXPECT_TRUE(hulk.standing);
  EXPECT_TRUE(hulk.placed);
  EXPECT_EQ(hulk.x, 12U);
  EXPECT_EQ(hulk.y, 8U);
  const scene_combatant& orc = s.combatants[1];
  EXPECT_EQ(orc.side, scene_side::enemy);
  EXPECT_FALSE(orc.player);
  EXPECT_EQ(orc.x, 14U);
  EXPECT_EQ(orc.y, 6U);
}

TEST(SceneCombat, AFightInALairIsInTheLairAndOneOnTheOverlandIsNot) {
  const rig r;
  r.load_baseline();
  in_a_wilderness_lair(r, 0, 2);
  r.combat(0, 0);
  r.figure("HULK", false, 2, 2);
  const scene lair = r.read();
  ASSERT_EQ(lair.screen, scene_screen::combat);
  EXPECT_EQ(std::string_view(lair.zone.data(), lair.zone_length),
            "ANKHEG LAIR");
  // The same square and map left behind, but the view is the overland's.
  r.data(data_view_kind, 2);
  const scene overland = r.read();
  EXPECT_EQ(std::string_view(overland.zone.data(), overland.zone_length),
            "WILDERNESS");
}

TEST(SceneCombat, AnEnemyOutsideTheWindowIsNotListedAndAPartyMemberIs) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.figure("HULK", false, 30, 20);
  r.figure("ORC", true, 17, 5);
  r.figure("GOBLIN", true, 16, 11);
  const scene s = r.read();
  ASSERT_EQ(s.combatant_count, 2U);
  EXPECT_EQ(s.combatants[0].x, 30U);
  EXPECT_EQ(std::string_view(s.combatants[1].name.data(),
                             s.combatants[1].name_length),
            "GOBLIN");
}

TEST(SceneCombat, AFigureHalfInTheWindowIsInIt) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  // Two by two, its top-left one square west of the window.
  r.figure("DRAGON", true, 9, 6, 4);
  const scene s = r.read();
  ASSERT_EQ(s.combatant_count, 1U);
  EXPECT_EQ(s.combatants[0].width, 2U);
  EXPECT_EQ(s.combatants[0].height, 2U);
}

TEST(SceneCombat, TheShapesSayHowManySquaresAFigureCovers) {
  const rig r;
  r.load_baseline();
  r.combat(0, 0);
  r.figure("TALL", true, 1, 1, 2);
  r.figure("WIDE", true, 3, 1, 3);
  const scene s = r.read();
  ASSERT_EQ(s.combatant_count, 2U);
  EXPECT_EQ(s.combatants[0].width, 1U);
  EXPECT_EQ(s.combatants[0].height, 2U);
  EXPECT_EQ(s.combatants[1].width, 2U);
  EXPECT_EQ(s.combatants[1].height, 1U);
}

TEST(SceneCombat, AFallenEnemyHasLeftTheList) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  const unsigned orc = r.figure("ORC", true, 12, 6);
  r.combat_record_byte(orc, record_in_fight, 0);
  r.data(static_cast<std::uint16_t>(data_slot_squares + (orc * 4U) + 3U), 0);
  EXPECT_EQ(r.read().combatant_count, 0U);
}

TEST(SceneCombat, AFallenPartyMemberLiesWhereItFell) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  const unsigned thief = r.figure("THIEF", false, 12, 6);
  r.combat_record_byte(thief, record_in_fight, 0);
  r.combat_record_byte(thief, record_status, 4);
  r.data(static_cast<std::uint16_t>(data_slot_squares + (thief * 4U) + 3U), 0);
  r.data(data_body_count, 1);
  r.far_pointer(data_bodies, rig::record_at(thief));
  r.data(data_bodies + 4, 13);
  r.data(data_bodies + 5, 7);
  const scene s = r.read();
  ASSERT_EQ(s.combatant_count, 1U);
  EXPECT_FALSE(s.combatants[0].standing);
  EXPECT_EQ(s.combatants[0].status, scene_status::unconscious);
  EXPECT_TRUE(s.combatants[0].placed);
  EXPECT_EQ(s.combatants[0].x, 13U);
  EXPECT_EQ(s.combatants[0].y, 7U);
}

TEST(SceneCombat, SaysWhoseTurnItIsAndWhetherThePlayerIsAsked) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  const unsigned hulk = r.figure("HULK", false, 12, 8);
  const unsigned orc = r.figure("ORC", true, 14, 6);
  EXPECT_EQ(r.read().turn, -1);

  r.acting(hulk);
  scene s = r.read();
  EXPECT_EQ(s.turn, 0);
  EXPECT_TRUE(s.waiting);

  // Handed to the computer (QUICK): its turn, and nobody asked.
  r.combat_record_byte(hulk, record_computer, 1);
  s = r.read();
  EXPECT_EQ(s.turn, 0);
  EXPECT_FALSE(s.waiting);

  r.acting(orc);
  s = r.read();
  EXPECT_EQ(s.turn, 1);
  EXPECT_FALSE(s.waiting);
}

TEST(SceneCombat, HealthIsCarriedWhereTheScreenPrintsIt) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.figure("HULK", false, 12, 8);
  const unsigned orc = r.figure("ORC", true, 14, 6);
  r.combat_record_byte(orc, record_ac, 0x3C + 2);
  scene s = r.read();
  EXPECT_TRUE(s.combatants[0].health_shown);
  EXPECT_EQ(s.combatants[0].hp, 20U);
  EXPECT_EQ(s.combatants[0].ac, 4);
  // An enemy's only while it is the one acting, whose sheet the screen
  // shows.
  EXPECT_FALSE(s.combatants[1].health_shown);
  EXPECT_EQ(r.json().find(R"("name":"ORC","side":"enemy","player":false,)"
                          R"("standing":true,"status":"okay","x":14,"y":6,)"
                          R"("width":1,"height":1})"),
            r.json().find(R"("name":"ORC")"))
      << r.json();

  r.acting(orc);
  s = r.read();
  EXPECT_TRUE(s.combatants[1].health_shown);
  EXPECT_EQ(s.combatants[1].ac, -2);
}

TEST(SceneCombat, TheGroundSaysWhatEachSquareCosts) {
  const rig r;
  r.load_baseline();
  r.combat(0, 0);
  r.figure("HULK", false, 20, 20);
  const std::uint32_t block = std::uint32_t{combat_block_segment} * 16U;
  r.ram()[block + 7 + 1] = 0;      // off the grid
  r.ram()[block + 7 + 2] = 0x38;   // a bush
  r.ram()[block + 7 + 50] = 0x30;  // rough ground
  r.data(static_cast<std::uint16_t>(data_ground_cost + (0x38 * 4U)), 0xFF);
  r.data(static_cast<std::uint16_t>(data_ground_cost + (0x30 * 4U)), 2);
  const scene s = r.read();
  EXPECT_EQ(s.ground[0].move, scene_move::open);
  EXPECT_EQ(s.ground[0].cost, 1U);
  EXPECT_EQ(s.ground[1].move, scene_move::edge);
  EXPECT_EQ(s.ground[2].move, scene_move::blocked);
  EXPECT_EQ(s.ground[7].terrain, 0x30U);
  EXPECT_EQ(s.ground[7].cost, 2U);
  EXPECT_NE(r.json().find(R"("rows":[[{"terrain":23,"move":"open","cost":1},)"
                          R"({"terrain":0,"move":"edge"},)"
                          R"({"terrain":56,"move":"blocked"},)"),
            std::string::npos)
      << r.json();
}

TEST(SceneCombat, AWindowOffTheGridIsNoScene) {
  const rig r;
  r.load_baseline();
  r.combat(44, 0);
  r.figure("HULK", false, 1, 1);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  r.combat(0, 19);
  r.figure("HULK", false, 1, 1);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  r.combat(43, 18);
  r.figure("HULK", false, 1, 1);
  EXPECT_EQ(r.read().screen, scene_screen::combat);
}

TEST(SceneCombat, NoBlockOrNoSlotsIsNoScene) {
  const rig r;
  r.load_baseline();
  r.combat(0, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);  // no slots yet
  r.figure("HULK", false, 1, 1);
  EXPECT_EQ(r.read().screen, scene_screen::combat);
  r.data(data_slot_squares + 3, 72);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  r.data(data_slot_squares + 3, 1);
  r.data_word(data_combat_block + 2, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(SceneCombat, TheJsonHasNoSquareForTheParty) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.acting(r.figure("HULK", false, 12, 8));
  EXPECT_EQ(r.json().rfind(R"({"screen":"combat","disk":6,"area":25,)"
                           R"("zone":"WILDERNESS","turn":0,"waiting":true,)"
                           R"("nearest":null,)"
                           R"("combatants":[{"name":"HULK","side":"party",)"
                           R"("player":true,"standing":true,"status":"okay",)"
                           R"("x":12,"y":8,"width":1,"height":1,"hp":20,)"
                           R"("ac":4}],"window":{"x":10,"y":5,"rows":[[)",
                           0),
            0U)
      << r.json();
}

TEST(SceneCombat, TheRangeIsTheLongerDistanceAndHalfTheShorter) {
  EXPECT_EQ(scene_range(10, 10, 10, 10), 0);
  EXPECT_EQ(scene_range(10, 10, 13, 10), 3);
  EXPECT_EQ(scene_range(10, 10, 10, 6), 4);
  EXPECT_EQ(scene_range(10, 10, 13, 13), 4);
  EXPECT_EQ(scene_range(10, 10, 6, 13), 5);
  EXPECT_EQ(scene_range(13, 12, 10, 10), 4);
}

TEST(SceneCombat, EachFigureHasItsRangeFromTheActingOne) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  const unsigned hulk = r.figure("HULK", false, 12, 8);
  r.figure("MULE", false, 13, 8);
  r.figure("ORC", true, 14, 5);
  scene s = r.read();
  EXPECT_EQ(s.combatants[1].range, -1) << "no one's turn";
  EXPECT_EQ(s.nearest, -1);

  r.acting(hulk);
  s = r.read();
  EXPECT_EQ(s.combatants[0].range, -1) << "the acting figure itself";
  EXPECT_EQ(s.combatants[1].range, 1);
  EXPECT_EQ(s.combatants[2].range, 4);
  EXPECT_NE(r.json().find(R"("x":14,"y":5,"width":1,"height":1,"range":4})"),
            std::string::npos)
      << r.json();
}

TEST(SceneCombat, ALargeFigureIsMeasuredToItsNearestSquare) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.acting(r.figure("HULK", false, 12, 8));
  r.figure("DRAGON", true, 14, 8, 4);  // two by two, from (14, 8)
  r.figure("OGRE", true, 10, 9, 2);    // one wide, two tall, from (10, 9)
  const scene s = r.read();
  EXPECT_EQ(s.combatants[1].range, 2);
  EXPECT_EQ(s.combatants[2].range, 2);
}

TEST(SceneCombat, NearestIsTheClosestStandingEnemy) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.acting(r.figure("HULK", false, 12, 8));
  r.figure("MULE", false, 12, 9);
  r.figure("ORC", true, 16, 8);
  r.figure("GOBLIN", true, 14, 10);
  r.figure("KOBOLD", true, 12, 11);
  const scene s = r.read();
  // The goblin and the kobold are both three away; the first listed wins.
  EXPECT_EQ(s.combatants[3].range, 3);
  EXPECT_EQ(s.combatants[4].range, 3);
  EXPECT_EQ(s.nearest, 3);
  EXPECT_NE(r.json().find(R"("waiting":true,"nearest":3,)"), std::string::npos)
      << r.json();
}

TEST(SceneCombat, OnAMonstersTurnTheNearestIsAPartyMember) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.figure("HULK", false, 12, 8);
  r.figure("MULE", false, 15, 8);
  const unsigned orc = r.figure("ORC", true, 16, 7);
  r.figure("GOBLIN", true, 16, 8);
  r.acting(orc);
  const scene s = r.read();
  EXPECT_EQ(s.combatants[3].range, 1) << "its ally is nearer";
  EXPECT_EQ(s.nearest, 1);
}

TEST(SceneCombat, NoEnemyListedIsNoNearest) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.acting(r.figure("HULK", false, 12, 8));
  r.figure("ORC", true, 40, 20);  // outside the window
  EXPECT_EQ(r.read().nearest, -1);
}

TEST(SceneCombat, TheAimIsAbsentWhileNothingWatchesIt) {
  const rig r;
  r.load_baseline();
  r.combat(10, 5);
  r.figure("HULK", false, 12, 8);
  EXPECT_FALSE(r.read().aim_kept);
  EXPECT_EQ(r.json().find("aim"), std::string::npos) << r.json();
}

// --- The JSON ---------------------------------------------------------------

TEST(SceneJson, IsAskedForWithAnEmptyBufferThenFilled) {
  const rig r;
  r.load_baseline();
  r.interior(5, 5, north);
  scene now{};
  ASSERT_EQ(read_scene(*r.box, now), scene_trouble::none);
  const std::size_t length = scene_json(now, {});
  ASSERT_GT(length, 0U);

  std::string exact(length + 1, '#');
  EXPECT_EQ(scene_json(now, exact), length);
  EXPECT_EQ(exact[length], '\0');
  EXPECT_EQ(exact.front(), '{');
  EXPECT_EQ(exact[length - 1], '}');

  // A buffer one short is filled as far as it goes and gets no NUL.
  std::string short_by_one(length, '#');
  EXPECT_EQ(scene_json(now, short_by_one), length);
  EXPECT_EQ(short_by_one.find('\0'), std::string::npos);
}

TEST(SceneJson, StartsWithTheFieldsBothScreensHave) {
  const rig r;
  r.load_baseline();
  r.interior(7, 5, east);
  EXPECT_EQ(r.json().rfind(R"({"screen":"explore","disk":3,"area":0,)"
                           R"("zone":"NEW PHLAN","x":7,"y":5,)"
                           R"("facing":"east",)",
                           0),
            0U)
      << r.json();
}

// --- On Curse of the Azure Bonds (#555) -------------------------------------
//
// The same reads with Curse's facts: no view kind, its own place tables, the
// tactical grid's tables further into the data segment, the 422-byte record.

namespace curse {
constexpr std::uint32_t dgroup_offset = 0xABE0;
constexpr std::uint16_t data_game_mode = 0x4FD3;
constexpr std::uint16_t data_disk = 0x5C08;
constexpr std::uint16_t data_area = 0x8B78;
constexpr std::uint16_t data_x = 0x7229;
constexpr std::uint16_t data_y = 0x722A;
constexpr std::uint16_t data_facing = 0x722B;
constexpr std::uint16_t data_map = 0x7220;
constexpr std::uint16_t data_record = 0x4FB2;
constexpr std::uint16_t data_wall_set = 0x722A;
constexpr std::uint16_t data_slot_records = 0x6D4F;
constexpr std::uint16_t data_slot_squares = 0x66BD;
constexpr std::uint16_t data_combat_block = 0x6EAC;
constexpr std::uint16_t data_ground_cost = 0x26A4;
constexpr std::uint16_t record_in_fight = 0x196;
constexpr std::uint16_t record_side = 0x197;
constexpr std::uint16_t record_computer = 0x198;
constexpr std::uint16_t record_ac = 0x19A;
constexpr std::uint16_t record_hp = 0x1A4;
constexpr std::uint16_t record_bytes = 0x1A6;
constexpr std::uint16_t data_actor = 0x6520;
/// In the area record: the overland script's number for the place the
/// party is at (#586).
constexpr std::uint16_t area_journey_place = 0x338;

// The aim bar's (seam_aim_watch.cpp), restated: the word the overlay
// manager keeps overlay 14's segment in, the two meeting points and their
// waits' returns, manual's halving, and both frames from BP. The arguments
// sit two bytes further up than Pool of Radiance's; the locals are where
// Pool of Radiance keeps them.
constexpr std::uint32_t word_aim = 0x8E0;
constexpr std::uint16_t target_decided = 0x314C;
constexpr std::uint16_t target_returned = 0x31CC;
constexpr std::uint16_t manual_line_ends = 0x3522;
constexpr std::uint16_t manual_decided = 0x36B3;
constexpr std::uint16_t manual_returned = 0x3721;
constexpr int target_attack = 0x0A;
constexpr int target_reach = 0x0C;
constexpr int target_record = 0x0E;
constexpr int target_actor = 0x12;
constexpr int target_range = -0x30;
constexpr int target_bar = -0x2A;
constexpr int manual_attack = 0x12;
constexpr int manual_record = 0x16;
constexpr int manual_column = -0x33;
constexpr int manual_row = -0x34;
constexpr int manual_range = -0x38;
constexpr int manual_line = -0x39;

/// Where this test puts the overlay and the aim routine's frame.
constexpr std::uint16_t aim_segment = 0x7000;
constexpr std::uint16_t stack_segment = 0x5800;
constexpr std::uint16_t frame_base = 0x0600;
/// What every byte of the frame holds until a test says otherwise: no
/// column or row on the grid, no range a bar prints, no figure's record.
constexpr std::uint8_t frame_filler = 0xEE;
}  // namespace curse

struct curse_rig : rig {
  curse_rig() {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(
        "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd",
        digest));
    box->seams().loaded(digest, image_segment);
  }
  [[nodiscard]] static std::uint32_t curse_base() {
    return (std::uint32_t{image_segment} * 16U) + curse::dgroup_offset;
  }
  void cdata(std::uint16_t offset, std::uint8_t value) const {
    ram()[curse_base() + offset] = value;
  }
  void cword(std::uint16_t offset, std::uint16_t value) const {
    cdata(offset, static_cast<std::uint8_t>(value & 0xFFU));
    cdata(static_cast<std::uint16_t>(offset + 1),
          static_cast<std::uint8_t>(value >> 8U));
  }
  void cfar(std::uint16_t offset, std::uint32_t linear) const {
    cword(offset, static_cast<std::uint16_t>(linear & 0x0FU));
    cword(static_cast<std::uint16_t>(offset + 2),
          static_cast<std::uint16_t>(linear >> 4U));
  }
  /// The grid with the party at (x, y) facing `facing`, on disk `disk` and
  /// in area `area`.
  void grid(std::uint8_t x, std::uint8_t y, std::uint8_t facing,
            std::uint8_t disk, std::uint8_t area) const {
    cdata(curse::data_game_mode, 4);
    cdata(curse::data_disk, disk);
    cdata(curse::data_area, area);
    cdata(curse::data_x, x);
    cdata(curse::data_y, y);
    cdata(curse::data_facing, facing);
    cword(curse::data_record, 0);
    cword(curse::data_record + 2, record_segment);
    cword(curse::data_map, 0);
    cword(curse::data_map + 2, map_segment);
    for (std::uint16_t slot = 1; slot <= 3; ++slot) {
      cword(static_cast<std::uint16_t>(curse::data_wall_set + (slot * 4U)),
            0xFFFF);
    }
  }

  /// A fight with no one in it yet: the window's top-left at (x, y) and
  /// every square open ground that costs one.
  void fight(std::uint8_t x, std::uint8_t y) const {
    cdata(curse::data_game_mode, 5);
    cdata(curse::data_disk, 2);
    cdata(curse::data_area, 1);
    cword(curse::data_combat_block, 0);
    cword(curse::data_combat_block + 2, combat_block_segment);
    const std::uint32_t block = std::uint32_t{combat_block_segment} * 16U;
    ram()[block + 2] = x;
    ram()[block + 3] = y;
    for (unsigned i = 0; i < 50U * 25U; ++i) {
      ram()[block + 7 + i] = ground_open;
    }
    cdata(static_cast<std::uint16_t>(curse::data_ground_cost +
                                     (ground_open * 4U)),
          1);
    cdata(curse::data_slot_squares + 3, 0);
  }

  [[nodiscard]] static std::uint32_t fighter_record(unsigned slot) {
    return (std::uint32_t{combat_records_segment} * 16U) +
           (slot * curse::record_bytes);
  }

  /// One figure in the next slot, one square, in the fight; its slot.
  [[nodiscard]] unsigned fighter(std::string_view name, bool enemy,
                                 std::uint8_t x, std::uint8_t y) const {
    const unsigned slot =
        static_cast<unsigned>(
            ram()[curse_base() + curse::data_slot_squares + 3]) +
        1U;
    cdata(curse::data_slot_squares + 3, static_cast<std::uint8_t>(slot));
    const std::uint32_t record = fighter_record(slot);
    ram()[record] = static_cast<std::uint8_t>(name.size());
    for (std::size_t i = 0; i < name.size(); ++i) {
      ram()[record + 1 + i] = static_cast<std::uint8_t>(name[i]);
    }
    ram()[record + curse::record_in_fight] = 1;
    ram()[record + curse::record_side] = enemy ? 1 : 0;
    ram()[record + curse::record_computer] = enemy ? 1 : 0;
    ram()[record + curse::record_ac] = 0x3C - 4;
    ram()[record + curse::record_hp] = 20;
    cfar(static_cast<std::uint16_t>(curse::data_slot_records + (slot * 4U)),
         record);
    const auto squares =
        static_cast<std::uint16_t>(curse::data_slot_squares + (slot * 4U));
    cdata(squares, x);
    cdata(static_cast<std::uint16_t>(squares + 1), y);
    cdata(static_cast<std::uint16_t>(squares + 2),
          static_cast<std::uint8_t>(slot));
    cdata(static_cast<std::uint16_t>(squares + 3), 1);
    return slot;
  }

  void turn_of(unsigned slot) const {
    cfar(curse::data_actor, fighter_record(slot));
  }

  /// `modern-controls` on, overlay 14 where the manager says it is, and
  /// the frame nothing but filler.
  void watch_the_aim() const {
    ASSERT_EQ(box->seams().enable("modern-controls"), seam_reason::none);
    const std::uint32_t word =
        (std::uint32_t{image_segment} * 16U) + curse::word_aim;
    ram()[word] = static_cast<std::uint8_t>(curse::aim_segment & 0xFFU);
    ram()[word + 1] = static_cast<std::uint8_t>(curse::aim_segment >> 8U);
    for (int offset = -0x40; offset < 0x20; ++offset) {
      frame_byte(offset, curse::frame_filler);
    }
  }

  void frame_byte(int offset, std::uint8_t value) const {
    ram()[(std::uint32_t{curse::stack_segment} * 16U) +
          static_cast<std::uint16_t>(curse::frame_base + offset)] = value;
  }
  void frame_word(int offset, std::uint16_t value) const {
    frame_byte(offset, static_cast<std::uint8_t>(value & 0xFFU));
    frame_byte(offset + 1, static_cast<std::uint8_t>(value >> 8U));
  }
  /// A far pointer in the frame to `slot`'s record, or to nothing.
  void frame_record(int offset, unsigned slot) const {
    const std::uint32_t linear = slot == 0 ? 0 : fighter_record(slot);
    frame_word(offset, static_cast<std::uint16_t>(linear & 0x0FU));
    frame_word(offset + 2, static_cast<std::uint16_t>(linear >> 4U));
  }

  /// Stand on `offset` in overlay 14 with BP on the frame, and take one
  /// step; the instruction there is a NOP.
  void arrive(std::uint16_t offset) const {
    ram()[(std::uint32_t{curse::aim_segment} * 16U) + offset] = 0x90;
    cpu::registers& regs = box->processor().regs();
    regs[cpu::sreg::cs] = curse::aim_segment;
    regs.ip = offset;
    regs[cpu::sreg::ss] = curse::stack_segment;
    regs[cpu::reg16::bp] = curse::frame_base;
    regs[cpu::reg16::sp] =
        static_cast<std::uint16_t>(curse::frame_base - 0x300);
    box->step();
  }
};

TEST(SceneOnCurse, SaysWhereThePartyIsAndNamesTheArea) {
  const curse_rig r;
  r.grid(7, 13, east, 2, 1);
  r.face(7, 13, north, 1, 0);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.x, 7);
  EXPECT_EQ(s.y, 13);
  EXPECT_EQ(s.facing, east);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "TILVERTON")
      << "the soft break the panel's band may split it at is not said";
  ASSERT_GT(s.view_count, 0U);
  EXPECT_EQ(s.view[0].faces[0], scene_face::wall);
}

TEST(SceneOnCurse, AGridSeveralPlacesShareIsNamedByItsNumber) {
  // Disk 3 area 21 is what a search beside two towns reaches.
  const curse_rig r;
  r.grid(3, 3, north, 3, 21);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "AREA 21");
}

TEST(SceneOnCurse, NeverUsesPoolOfRadiancesNameForTheSameNumbers) {
  // Pool of Radiance calls disk 1 area 18 a plaza; on Curse the same two
  // numbers are no map anybody has named.
  const curse_rig r;
  r.grid(3, 3, north, 1, 18);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "AREA 18");
}

TEST(SceneOnCurse, TheTitlesInTheAdventuringModeAreNoScene) {
  // Curse is in its adventuring mode from start-up; no area is loaded
  // until its script's block, numbered from one, is.
  const curse_rig r;
  r.grid(7, 13, north, 1, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
}

// The overland as a journey (#586): a picture travelled from place to
// place, with no grid. What the read has is the area record's word that
// numbers the place, and the places by that number.

/// The overland, with the party at the place numbered `number`.
void journey(const curse_rig& r, std::uint16_t number) {
  r.cdata(curse::data_game_mode, 3);
  r.cdata(curse::data_disk, 1);
  r.cdata(curse::data_area, 80);
  r.cword(curse::data_record, 0);
  r.cword(curse::data_record + 2, record_segment);
  r.record_word(curse::area_journey_place, number);
}

[[nodiscard]] std::string_view place_of(const scene& now) {
  return {now.place.data(), now.place_length};
}

TEST(SceneOnCurse, TheOverlandIsAJourneyAndSaysThePlace) {
  const curse_rig r;
  journey(r, 0);
  scene now = r.read();
  ASSERT_EQ(now.screen, scene_screen::journey);
  EXPECT_EQ(now.disk, 1U);
  EXPECT_EQ(now.area, 80U);
  EXPECT_EQ(place_of(now), "TILVERTON");

  journey(r, 1);
  now = r.read();
  ASSERT_EQ(now.screen, scene_screen::journey);
  EXPECT_EQ(place_of(now), "SHADOWDALE");
  // A place and nothing else: no map with a name, no square, no facing.
  EXPECT_EQ(r.json(),
            R"({"screen":"journey","disk":1,"area":80,"place":"SHADOWDALE"})");
}

TEST(SceneOnCurse, ATownReachedFromTwoSidesHasTwoNumbersAndOneName) {
  const curse_rig r;
  for (const auto& [first, second, name] :
       {std::tuple{6, 7, "TESHWAVE"}, std::tuple{10, 11, "HILLSFAR"},
        std::tuple{12, 13, "MYTH DRANNOR"}}) {
    journey(r, static_cast<std::uint16_t>(first));
    EXPECT_EQ(place_of(r.read()), name);
    journey(r, static_cast<std::uint16_t>(second));
    EXPECT_EQ(place_of(r.read()), name);
  }
}

TEST(SceneOnCurse, ANumberThatNamesNoPlaceIsAJourneyWithNoPlace) {
  // Still the overland, which is what a host most needs to be told; the
  // place is what this read does not know, and says so.
  const curse_rig r;
  journey(r, 14);
  const scene now = r.read();
  ASSERT_EQ(now.screen, scene_screen::journey);
  EXPECT_EQ(now.place_length, 0U);
  EXPECT_EQ(r.json(),
            R"({"screen":"journey","disk":1,"area":80,"place":null})");
}

TEST(SceneOnCurse, AJourneyWithNoAreaRecordIsNoScene) {
  const curse_rig r;
  journey(r, 1);
  r.cword(curse::data_record, 0);
  r.cword(curse::data_record + 2, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
}

TEST(SceneOnCurse, ReadsAFigureOnTheGridOutOfItsOwnRecord) {
  const curse_rig r;
  r.cdata(curse::data_game_mode, 5);
  r.cdata(curse::data_disk, 2);
  r.cdata(curse::data_area, 1);
  r.cword(curse::data_combat_block, 0);
  r.cword(curse::data_combat_block + 2, combat_block_segment);
  const std::uint32_t block = std::uint32_t{combat_block_segment} * 16U;
  r.ram()[block + 2] = 22;
  r.ram()[block + 3] = 10;
  for (unsigned i = 0; i < 50U * 25U; ++i) {
    r.ram()[block + 7 + i] = ground_open;
  }
  r.cdata(
      static_cast<std::uint16_t>(curse::data_ground_cost + (ground_open * 4U)),
      1);
  // One figure, slot 1: a party member at (25, 13).
  const std::uint32_t record = std::uint32_t{combat_records_segment} * 16U;
  const std::string_view name = "SHARA";
  r.ram()[record] = static_cast<std::uint8_t>(name.size());
  for (std::size_t i = 0; i < name.size(); ++i) {
    r.ram()[record + 1 + i] = static_cast<std::uint8_t>(name[i]);
  }
  r.ram()[record + curse::record_in_fight] = 1;
  r.ram()[record + curse::record_side] = 0;
  r.ram()[record + curse::record_computer] = 0;
  r.ram()[record + curse::record_ac] = 0x3C - 7;
  r.ram()[record + curse::record_hp] = 29;
  r.cfar(curse::data_slot_records + 4, record);
  r.cdata(curse::data_slot_squares + 3, 1);
  r.cdata(curse::data_slot_squares + 4, 25);
  r.cdata(curse::data_slot_squares + 5, 13);
  r.cdata(curse::data_slot_squares + 6, 1);
  r.cdata(curse::data_slot_squares + 7, 1);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.screen, scene_screen::combat);
  ASSERT_EQ(s.combatant_count, 1U);
  const scene_combatant& who = s.combatants[0];
  EXPECT_EQ(std::string_view(who.name.data(), who.name_length), "SHARA");
  EXPECT_EQ(who.x, 25);
  EXPECT_EQ(who.y, 13);
  EXPECT_EQ(who.hp, 29);
  EXPECT_EQ(who.ac, 7);
  EXPECT_TRUE(who.player);
  EXPECT_EQ(s.window_x, 22);
  EXPECT_EQ(s.window_y, 10);
}

// The aim bar's frames are Curse's own: the target's record and the panel's
// are arguments, two bytes further up than Pool of Radiance's. Each frame
// below is laid out whole over filler, so a read at Pool of Radiance's
// offset, or a byte off any local, finds something else.

TEST(SceneOnCurse, FromTargetToTargetTheAimIsReadOutOfCursesFrame) {
  const curse_rig r;
  r.watch_the_aim();
  r.fight(22, 10);
  const unsigned mathew = r.fighter("MATHEW", false, 25, 13);
  const unsigned patron = r.fighter("PATRON", true, 27, 12);
  r.turn_of(mathew);
  r.frame_word(curse::target_attack, 1);
  r.frame_word(curse::target_reach, 1);
  r.frame_record(curse::target_record, patron);
  r.frame_record(curse::target_actor, mathew);
  r.frame_byte(curse::target_range, 2);
  r.frame_byte(curse::target_bar, 6);
  r.arrive(curse::target_decided);

  scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  ASSERT_EQ(s.screen, scene_screen::combat);
  ASSERT_TRUE(s.aim_kept);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::target);
  EXPECT_EQ(s.aim.x, 27U);
  EXPECT_EQ(s.aim.y, 12U);
  EXPECT_EQ(s.aim.under, 1);
  EXPECT_EQ(s.aim.range, 2);
  EXPECT_TRUE(s.aim.target);
  EXPECT_NE(r.json().find(R"("aim":{"mode":"target","x":27,"y":12,"under":1,)"
                          R"("range":2,"target":true})"),
            std::string::npos)
      << r.json();

  r.arrive(curse::target_returned);
  s = r.read();
  EXPECT_TRUE(s.aim_kept);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::none);
}

TEST(SceneOnCurse, InManualTheAimIsTheCursorOutOfCursesFrame) {
  const curse_rig r;
  r.watch_the_aim();
  r.fight(22, 10);
  const unsigned mathew = r.fighter("MATHEW", false, 25, 13);
  const unsigned patron = r.fighter("PATRON", true, 27, 12);
  r.turn_of(mathew);
  r.frame_word(curse::manual_attack, 1);
  r.frame_byte(curse::manual_column, 27);
  r.frame_byte(curse::manual_row, 12);
  r.frame_word(curse::manual_range, 2);
  r.frame_byte(curse::manual_line, 1);
  r.frame_record(curse::manual_record, 0);
  r.arrive(curse::manual_line_ends);
  // The panel's record is put in the frame after the halving.
  r.frame_record(curse::manual_record, patron);
  r.arrive(curse::manual_decided);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  ASSERT_EQ(s.screen, scene_screen::combat);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.x, 27U);
  EXPECT_EQ(s.aim.y, 12U);
  EXPECT_EQ(s.aim.under, 1);
  EXPECT_EQ(s.aim.range, 2);
  EXPECT_TRUE(s.aim.target);
  EXPECT_NE(r.json().find(R"("aim":{"mode":"manual","x":27,"y":12,"under":1,)"
                          R"("range":2,"target":true})"),
            std::string::npos)
      << r.json();

  r.arrive(curse::manual_returned);
  EXPECT_EQ(r.read().aim.mode, scene_aim_mode::none);
}

TEST(SceneOnCurse, InManualAnEmptySquareInSightHasARangeAndNoOne) {
  const curse_rig r;
  r.watch_the_aim();
  r.fight(22, 10);
  r.turn_of(r.fighter("MATHEW", false, 25, 13));
  r.frame_word(curse::manual_attack, 1);
  r.frame_byte(curse::manual_column, 24);
  r.frame_byte(curse::manual_row, 15);
  r.frame_word(curse::manual_range, 2);
  r.frame_byte(curse::manual_line, 1);
  r.frame_record(curse::manual_record, 0);
  r.arrive(curse::manual_line_ends);
  // Nothing to aim at: the line's byte is cleared before the bar is built.
  r.frame_byte(curse::manual_line, 0);
  r.arrive(curse::manual_decided);

  const scene s = r.read();
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.x, 24U);
  EXPECT_EQ(s.aim.y, 15U);
  EXPECT_EQ(s.aim.under, -1);
  EXPECT_EQ(s.aim.range, 2);
  EXPECT_FALSE(s.aim.target);
}

// --- Secret of the Silver Blades (#609) --------------------------------------
//
// The third row of the read's facts, restated: the program's own data
// segment, its area record's shown square and its aim bar's frames, none of
// them where either earlier program keeps them.

namespace secret {
constexpr std::uint32_t dgroup_offset = 0xDE20;
constexpr std::uint16_t data_game_mode = 0x67E7;
constexpr std::uint16_t data_in_transition = 0x59B5;
constexpr std::uint16_t data_disk = 0x7420;
constexpr std::uint16_t data_area = 0xA4C2;
constexpr std::uint16_t data_x = 0x89D7;
constexpr std::uint16_t data_y = 0x89D8;
constexpr std::uint16_t data_facing = 0x89D9;
constexpr std::uint16_t data_wall_set = 0x89D8;
constexpr std::uint16_t data_map = 0x89CE;
constexpr std::uint16_t data_record = 0x67C6;
constexpr std::uint16_t record_geo = 0x18A;
/// In the area record: the square the status line prints, where a script
/// gives it one; `0xFF` in the column's word says it prints the stored one.
constexpr std::uint16_t area_shown_column = 0x3FA;
constexpr std::uint16_t area_shown_row = 0x3FC;
constexpr std::uint16_t shown_none = 0xFF;
/// And the quarter turns from the stored grid to the script's numbering,
/// which the line adds twice to the facing byte while the 3D word is set.
constexpr std::uint16_t area_shown_turn = 0x3FE;
/// And the level the mine's wheel lift chose (#652).
constexpr std::uint16_t area_level = 0x2D2;

constexpr std::uint16_t data_slot_records = 0x8571;
constexpr std::uint16_t data_slot_squares = 0x7EDF;
constexpr std::uint16_t data_bodies = 0x8695;
constexpr std::uint16_t data_body_count = 0x86CD;
constexpr std::uint16_t data_combat_block = 0x86CE;
constexpr std::uint16_t data_ground_cost = 0x1A9E;
constexpr std::uint16_t data_actor = 0x7D38;
constexpr std::uint16_t record_status = 0x1A6;
constexpr std::uint16_t record_in_fight = 0x1A7;
constexpr std::uint16_t record_side = 0x1A8;
constexpr std::uint16_t record_computer = 0x1A9;
constexpr std::uint16_t record_ac = 0x1AB;
constexpr std::uint16_t record_hp = 0x1B5;
constexpr std::uint16_t record_bytes = 0x1B7;

// The aim bar's (seam_aim_watch.cpp), restated: the word the overlay
// manager keeps overlay 16's segment in, the two meeting points and their
// waits' returns, manual's halving, and both frames from BP. The manual
// cursor is two bytes of the data segment, and the line's byte is the
// caller's, through a far pointer in the frame.
constexpr std::uint32_t word_aim = 0xCA0;
constexpr std::uint16_t target_decided = 0x2DE8;
constexpr std::uint16_t target_returned = 0x2E70;
constexpr std::uint16_t manual_line_ends = 0x31CB;
constexpr std::uint16_t manual_decided = 0x337C;
constexpr std::uint16_t manual_returned = 0x33DA;
constexpr int target_row = 0x06;
constexpr int target_column = 0x08;
constexpr int target_attack = 0x10;
constexpr int target_reach = 0x12;
constexpr int target_record = 0x14;
constexpr int target_actor = 0x18;
constexpr int target_range = -0x31;
constexpr int target_bar = -0x2A;
constexpr int manual_attack = 0x1A;
constexpr int manual_record = 0x1E;
constexpr int manual_line_pointer = 0x12;
constexpr int manual_range = -0x38;
constexpr std::uint16_t data_manual_column = 0x8E1F;
constexpr std::uint16_t data_manual_row = 0x8E20;

/// Where this test puts the overlay, the aim routine's frame and the byte
/// of its caller's the frame points at.
constexpr std::uint16_t aim_segment = 0x7000;
constexpr std::uint16_t stack_segment = 0x5800;
constexpr std::uint16_t frame_base = 0x0600;
constexpr std::uint16_t caller_line = 0x0700;
constexpr std::uint8_t frame_filler = 0xEE;
}  // namespace secret

struct secret_rig : rig {
  secret_rig() {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(
        "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e",
        digest));
    box->seams().loaded(digest, image_segment);
  }
  [[nodiscard]] static std::uint32_t secret_base() {
    return (std::uint32_t{image_segment} * 16U) + secret::dgroup_offset;
  }
  void sdata(std::uint16_t offset, std::uint8_t value) const {
    ram()[secret_base() + offset] = value;
  }
  void sword(std::uint16_t offset, std::uint16_t value) const {
    sdata(offset, static_cast<std::uint8_t>(value & 0xFFU));
    sdata(static_cast<std::uint16_t>(offset + 1),
          static_cast<std::uint8_t>(value >> 8U));
  }
  void sfar(std::uint16_t offset, std::uint32_t linear) const {
    sword(offset, static_cast<std::uint16_t>(linear & 0x0FU));
    sword(static_cast<std::uint16_t>(offset + 2),
          static_cast<std::uint16_t>(linear >> 4U));
  }
  /// The grid with the party at (x, y) facing `facing`, in area `area`
  /// with geometry block `geo` loaded and the status line printing the
  /// stored square.
  void grid(std::uint8_t x, std::uint8_t y, std::uint8_t facing,
            std::uint8_t area, std::uint8_t geo) const {
    sdata(secret::data_game_mode, 4);
    sdata(secret::data_disk, 1);
    sdata(secret::data_area, area);
    sdata(secret::data_x, x);
    sdata(secret::data_y, y);
    sdata(secret::data_facing, facing);
    sword(secret::data_record, 0);
    sword(secret::data_record + 2, record_segment);
    record_word(secret::record_geo, geo);
    record_word(secret::area_shown_column, secret::shown_none);
    record_word(secret::area_shown_row, 0);
    sword(secret::data_map, 0);
    sword(secret::data_map + 2, map_segment);
    for (std::uint16_t slot = 1; slot <= 3; ++slot) {
      sword(static_cast<std::uint16_t>(secret::data_wall_set + (slot * 4U)),
            0xFFFF);
    }
  }

  /// A fight with no one in it yet: the window's top-left at (x, y) and
  /// every square open ground that costs one.
  void fight(std::uint8_t x, std::uint8_t y) const {
    sdata(secret::data_game_mode, 5);
    sdata(secret::data_disk, 1);
    sdata(secret::data_area, 0x20);
    sword(secret::data_combat_block, 0);
    sword(secret::data_combat_block + 2, combat_block_segment);
    const std::uint32_t block = std::uint32_t{combat_block_segment} * 16U;
    ram()[block + 2] = x;
    ram()[block + 3] = y;
    for (unsigned i = 0; i < 50U * 25U; ++i) {
      ram()[block + 7 + i] = ground_open;
    }
    sdata(static_cast<std::uint16_t>(secret::data_ground_cost +
                                     (ground_open * 4U)),
          1);
    sdata(secret::data_slot_squares + 3, 0);
  }

  [[nodiscard]] static std::uint32_t fighter_record(unsigned slot) {
    return (std::uint32_t{combat_records_segment} * 16U) +
           (slot * secret::record_bytes);
  }

  /// One figure in the next slot, of `shape`, in the fight; its slot.
  [[nodiscard]] unsigned fighter(std::string_view name, bool enemy,
                                 std::uint8_t x, std::uint8_t y,
                                 std::uint8_t shape = 1) const {
    const unsigned slot =
        static_cast<unsigned>(
            ram()[secret_base() + secret::data_slot_squares + 3]) +
        1U;
    sdata(secret::data_slot_squares + 3, static_cast<std::uint8_t>(slot));
    const std::uint32_t record = fighter_record(slot);
    ram()[record] = static_cast<std::uint8_t>(name.size());
    for (std::size_t i = 0; i < name.size(); ++i) {
      ram()[record + 1 + i] = static_cast<std::uint8_t>(name[i]);
    }
    ram()[record + secret::record_in_fight] = 1;
    ram()[record + secret::record_side] = enemy ? 1 : 0;
    ram()[record + secret::record_computer] = enemy ? 1 : 0;
    ram()[record + secret::record_ac] = 0x3C - 6;
    ram()[record + secret::record_hp] = 78;
    sfar(static_cast<std::uint16_t>(secret::data_slot_records + (slot * 4U)),
         record);
    const auto squares =
        static_cast<std::uint16_t>(secret::data_slot_squares + (slot * 4U));
    sdata(squares, x);
    sdata(static_cast<std::uint16_t>(squares + 1), y);
    sdata(static_cast<std::uint16_t>(squares + 2),
          static_cast<std::uint8_t>(slot));
    sdata(static_cast<std::uint16_t>(squares + 3), shape);
    return slot;
  }

  void turn_of(unsigned slot) const {
    sfar(secret::data_actor, fighter_record(slot));
  }

  /// `modern-controls` on, overlay 16 where the manager says it is, the
  /// frame nothing but filler, and no cursor on the grid.
  void watch_the_aim() const {
    ASSERT_EQ(box->seams().enable("modern-controls"), seam_reason::none);
    const std::uint32_t word =
        (std::uint32_t{image_segment} * 16U) + secret::word_aim;
    ram()[word] = static_cast<std::uint8_t>(secret::aim_segment & 0xFFU);
    ram()[word + 1] = static_cast<std::uint8_t>(secret::aim_segment >> 8U);
    for (int offset = -0x40; offset < 0x28; ++offset) {
      frame_byte(offset, secret::frame_filler);
    }
    sdata(secret::data_manual_column, secret::frame_filler);
    sdata(secret::data_manual_row, secret::frame_filler);
  }

  void frame_byte(int offset, std::uint8_t value) const {
    ram()[(std::uint32_t{secret::stack_segment} * 16U) +
          static_cast<std::uint16_t>(secret::frame_base + offset)] = value;
  }
  void frame_word(int offset, std::uint16_t value) const {
    frame_byte(offset, static_cast<std::uint8_t>(value & 0xFFU));
    frame_byte(offset + 1, static_cast<std::uint8_t>(value >> 8U));
  }
  /// A far pointer in the frame to `slot`'s record, or to nothing.
  void frame_record(int offset, unsigned slot) const {
    const std::uint32_t linear = slot == 0 ? 0 : fighter_record(slot);
    frame_word(offset, static_cast<std::uint16_t>(linear & 0x0FU));
    frame_word(offset + 2, static_cast<std::uint16_t>(linear >> 4U));
  }
  /// Manual's line byte: its caller's, which the frame points at.
  void line_byte(std::uint8_t value) const {
    frame_word(secret::manual_line_pointer, secret::caller_line);
    frame_word(secret::manual_line_pointer + 2, secret::stack_segment);
    ram()[(std::uint32_t{secret::stack_segment} * 16U) + secret::caller_line] =
        value;
  }

  /// Stand on `offset` in overlay 16 with BP on the frame, and take one
  /// step; the instruction there is a NOP.
  void arrive(std::uint16_t offset) const {
    ram()[(std::uint32_t{secret::aim_segment} * 16U) + offset] = 0x90;
    cpu::registers& regs = box->processor().regs();
    regs[cpu::sreg::cs] = secret::aim_segment;
    regs.ip = offset;
    regs[cpu::sreg::ss] = secret::stack_segment;
    regs[cpu::reg16::bp] = secret::frame_base;
    regs[cpu::reg16::sp] =
        static_cast<std::uint16_t>(secret::frame_base - 0x300);
    box->step();
  }
};

TEST(SceneOnSecret, SaysWhereThePartyIsAndNamesTheArea) {
  const secret_rig r;
  r.grid(3, 8, east, 0x10, 0x10);
  r.face(3, 8, north, 1, 0);
  r.face(3, 8, south, 2, 1);
  r.face(3, 8, west, 3, 2);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.disk, 1U);
  EXPECT_EQ(s.area, 0x10U);
  EXPECT_EQ(s.x, 3);
  EXPECT_EQ(s.y, 8);
  EXPECT_EQ(s.facing, east);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "NEW VERDIGRIS")
      << "the soft break the panel's band may split it at is not said";
  ASSERT_GT(s.view_count, 0U);
  EXPECT_EQ(s.view[0].face(north), scene_face::wall);
  EXPECT_EQ(s.view[0].face(east), scene_face::open);
  // No table names a door graphic: the kind this map has shut is a door,
  // and another way through is an opening.
  EXPECT_EQ(s.view[0].face(south), scene_face::opening);
  EXPECT_EQ(s.view[0].face(west), scene_face::shut);
  EXPECT_FALSE(s.map_kept) << "the automap is off";
  // On, it is keeping this program's map (#609).
  ASSERT_EQ(r.box->seams().enable("automap"), seam_reason::none);
  EXPECT_TRUE(r.read().map_kept);
}

TEST(SceneOnSecret, NeverUsesAnotherProgramsNameForTheSameNumbers) {
  // Curse of the Azure Bonds calls disk 2 area 1 a town.
  const secret_rig r;
  r.grid(3, 3, north, 1, 1);
  r.sdata(secret::data_disk, 2);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "AREA 1");
}

TEST(SceneOnSecret, EachDisksMapsAreNamedByTheDiskAndTheArea) {
  // The disk is the number in the script file's name: the Well of
  // Knowledge is disk 1's area 33, and the same area on another disk is no
  // map anybody has named.
  const secret_rig r;
  r.grid(1, 1, east, 33, 33);
  scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length),
            "WELL OF KNOWLEDGE");
  r.sdata(secret::data_disk, 2);
  s = r.read();
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "AREA 33");

  for (const auto& [disk, area, geo, name] :
       {std::tuple{1, 34, 34, "BLACK CIRCLE HQ"},
        std::tuple{2, 49, 48, "MINE LEVELS 1-4"},
        std::tuple{2, 51, 49, "MINE TEMPLE LEVEL"},
        std::tuple{2, 52, 50, "TEMPLE OF TYR"},
        std::tuple{2, 64, 64, "DUNGEON LEVELS 10-7"},
        std::tuple{2, 68, 68, "DRIDER BASE"},
        std::tuple{3, 80, 80, "WESTERN CREVASSES"},
        std::tuple{3, 81, 81, "FROST GIANT VILLAGE"},
        std::tuple{3, 99, 98, "CASTLE LEVEL 3"}}) {
    r.grid(3, 3, north, static_cast<std::uint8_t>(area),
           static_cast<std::uint8_t>(geo));
    r.sdata(secret::data_disk, static_cast<std::uint8_t>(disk));
    s = r.read();
    ASSERT_EQ(r.last, scene_trouble::none) << name;
    EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), name);
  }
}

TEST(SceneOnSecret, TheWheelLiftIsNamedByItsNumber) {
  // Area 48 is the mine's wheel lift: its script asks where to go and goes
  // there, and no party stands at its bar.
  const secret_rig r;
  r.grid(3, 3, north, 48, 48);
  r.sdata(secret::data_disk, 2);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "AREA 48");
}

TEST(SceneOnSecret, EachOfTheMinesLevelsIsNamedByTheLevelTheLiftChose) {
  // #652: areas 49 to 51 run several levels each, and the level is a word of
  // the area record. Level 0 is the temple level, in area 51.
  const secret_rig r;
  for (const auto& [area, geo, level, name] :
       {std::tuple{49, 48, 1, "MINE LEVEL 1"},
        std::tuple{49, 48, 4, "MINE LEVEL 4"},
        std::tuple{50, 48, 5, "MINE LEVEL 5"},
        std::tuple{51, 49, 0, "MINE TEMPLE LEVEL"},
        std::tuple{51, 49, 9, "MINE LEVEL 9"},
        std::tuple{51, 49, 10, "MINE LEVEL B"},
        std::tuple{49, 48, 7, "MINE LEVELS 1-4"}}) {
    r.grid(3, 3, north, static_cast<std::uint8_t>(area),
           static_cast<std::uint8_t>(geo));
    r.sdata(secret::data_disk, 2);
    r.record_word(secret::area_level, static_cast<std::uint16_t>(level));
    const scene s = r.read();
    ASSERT_EQ(r.last, scene_trouble::none) << name;
    EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), name);
  }

  // Elsewhere the word names nothing: the ruins are the ruins.
  r.grid(11, 2, east, 32, 32);
  r.record_word(secret::area_level, 255);
  const scene ruins = r.read();
  EXPECT_EQ(std::string_view(ruins.zone.data(), ruins.zone_length), "RUINS");
}

void numbered(const secret_rig& r, std::uint16_t x, std::uint16_t y,
              std::uint16_t turns);

TEST(SceneOnSecret, TheMapOnAMineLevelIsThatLevelsPage) {
  // Levels 1 and 2 both number from the lift's 50,50 and deal the one grid
  // out differently: driven, the line's 47,50 is stored 4,12 on level 1 and
  // stored 15,0 on level 2 (#652).
  const secret_rig r;
  r.grid(15, 0, west, 49, 48);
  r.sdata(secret::data_disk, 2);
  numbered(r, 47, 50, 0);
  r.record_word(secret::area_level, 2);
  ASSERT_EQ(r.box->seams().enable("automap"), seam_reason::none);
  automap_state& kept = r.box->automap();
  automap_record& one = kept.record_for_numbered(2, 49, 48, 47, 50, 1);
  kept.stand_on_numbered(one, 47, 50, 4, 12, 0);
  kept.stand_on_numbered(one, 46, 50, 3, 12, 0);
  automap_record& two = kept.record_for_numbered(2, 49, 48, 47, 50, 2);
  kept.stand_on_numbered(two, 47, 50, 15, 0, 0);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "MINE LEVEL 2");
  ASSERT_EQ(s.map_count, 1U) << "level 2's page, not level 1's";
  EXPECT_EQ(s.map[0].x, 47);
  EXPECT_EQ(s.map[0].y, 50);

  r.record_word(secret::area_level, 1);
  EXPECT_EQ(r.read().map_count, 2U) << "and level 1's on level 1";
}

TEST(SceneOnSecret, TheTitlesInTheAdventuringModeAreNoScene) {
  // In its adventuring mode from start-up, with no area's script loaded.
  const secret_rig r;
  r.grid(7, 13, north, 0, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
}

TEST(SceneOnSecret, AScriptWithNoGeometryLoadedIsNoScene) {
  // The opening's pages: a script's block is up and no grid is.
  const secret_rig r;
  r.grid(7, 13, north, 0x11, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
}

TEST(SceneOnSecret, AScriptedMoveIsNoScene) {
  const secret_rig r;
  r.grid(3, 8, east, 0x10, 0x10);
  r.sdata(secret::data_in_transition, 1);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

/// The status line printing the script's square (`x`, `y`) with the grid
/// turned `turns` quarter turns, the 3D word set as it is in the ruins.
void numbered(const secret_rig& r, std::uint16_t x, std::uint16_t y,
              std::uint16_t turns) {
  r.record_word(secret::area_shown_column, x);
  r.record_word(secret::area_shown_row, y);
  r.record_word(secret::area_shown_turn, turns);
  r.record_word(record_3d, 1);
}

TEST(SceneOnSecret, WhereTheStatusLinePrintsAScriptsSquareTheSceneSaysBoth) {
  // The ruins' arrival: the line prints 0,15 where the party stands on
  // stored 11,2, whose walls and view the read gives beside it.
  const secret_rig r;
  r.grid(11, 2, east, 0x20, 0x20);
  r.face(11, 2, north, 3, 0);
  r.face(11, 2, west, 7, 0);
  ASSERT_EQ(r.read().screen, scene_screen::explore);
  EXPECT_FALSE(r.read().numbered);
  EXPECT_EQ(r.json().find("stored"), std::string::npos)
      << "where the line prints the stored square there is one square";

  numbered(r, 0, 15, 0);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.screen, scene_screen::explore);
  EXPECT_TRUE(s.numbered);
  EXPECT_EQ(s.x, 0);
  EXPECT_EQ(s.y, 15);
  EXPECT_EQ(s.facing, east);
  EXPECT_EQ(s.stored_x, 11);
  EXPECT_EQ(s.stored_y, 2);
  EXPECT_EQ(s.stored_facing, east);
  ASSERT_GT(s.view_count, 0U);
  EXPECT_EQ(s.view[0].x, 11) << "the view is the stored grid's";
  EXPECT_EQ(s.view[0].y, 2);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "RUINS");
  const std::string text = r.json();
  EXPECT_NE(text.find(R"("x":0,"y":15,"facing":"east",)"
                      R"("stored":{"x":11,"y":2,"facing":"east"},)"
                      R"("around":{"ahead":"open","right":"open",)"
                      R"("behind":"wall","left":"wall"})"),
            std::string::npos)
      << text;
}

TEST(SceneOnSecret, WhereTheScriptTurnsTheGridTheLinesFacingIsTurned) {
  // Stored 11,4 facing south, turned half round: the line prints 13,19
  // north. `around` is the party's own, whichever way the grid is turned.
  const secret_rig r;
  r.grid(11, 4, south, 0x20, 0x20);
  r.face(11, 4, north, 7, 0);
  r.face(11, 4, south, 3, 0);
  numbered(r, 13, 19, 2);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.facing, north);
  EXPECT_EQ(s.stored_facing, south);
  const std::string text = r.json();
  EXPECT_NE(text.find(R"("x":13,"y":19,"facing":"north",)"
                      R"("stored":{"x":11,"y":4,"facing":"south"},)"
                      R"("around":{"ahead":"wall","right":"open",)"
                      R"("behind":"wall","left":"open"})"),
            std::string::npos)
      << text;

  // A quarter turn each way.
  numbered(r, 13, 19, 1);
  EXPECT_EQ(r.read().facing, west);
  numbered(r, 13, 19, 3);
  EXPECT_EQ(r.read().facing, east);
}

TEST(SceneOnSecret, ATurnBetweenTwoFacingsIsNoScene) {
  // With the 3D word clear the line adds the turns once, and an odd sum
  // is no facing it names.
  const secret_rig r;
  r.grid(11, 4, south, 0x20, 0x20);
  numbered(r, 13, 19, 1);
  r.record_word(record_3d, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
}

TEST(SceneOnSecret, TheMapThereIsTheAutomapsPageInTheScriptsNumbers) {
  // Stored 14,2's east face is solid; the script carried the party through
  // it to stored 10,3, one square east in its numbering. The automap's page
  // says what its panel draws: the squares as numbered, each with its
  // stored square's faces, and the face walked through a door.
  const secret_rig r;
  r.grid(10, 3, east, 0x20, 0x20);
  r.face(14, 2, east, 8, 0);
  r.face(14, 2, north, 3, 0);
  r.face(10, 3, west, 7, 0);
  r.face(12, 4, east, 4, 0);
  numbered(r, 4, 15, 0);
  ASSERT_EQ(r.box->seams().enable("automap"), seam_reason::none);
  automap_state& kept = r.box->automap();
  automap_record& page = kept.record_for_numbered(1, 0x20, 0x20, 4, 15);
  kept.stand_on_numbered(page, 3, 15, 14, 2, 0);
  kept.stand_on_numbered(page, 4, 15, 10, 3, 0);
  kept.cross_numbered(page, 3, 15, page, east);
  // A turned square, on the page below.
  automap_record& below = kept.record_for_numbered(1, 0x20, 0x20, 12, 19);
  kept.stand_on_numbered(below, 12, 19, 12, 4, 2);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  ASSERT_TRUE(s.map_kept);
  EXPECT_EQ(s.map_count, 2U) << "the page the party is on, and no other";
  const scene_square* before = square(s.map, s.map_count, 3, 15);
  const scene_square* after = square(s.map, s.map_count, 4, 15);
  ASSERT_NE(before, nullptr);
  ASSERT_NE(after, nullptr);
  EXPECT_EQ(before->face(east), scene_face::door) << "walked through";
  EXPECT_EQ(before->face(north), scene_face::wall);
  EXPECT_EQ(after->face(west), scene_face::door);
  EXPECT_EQ(after->face(north), scene_face::open);

  // On the page below, the turned square: its stored east face is its
  // west in the script's numbering.
  r.sdata(secret::data_x, 12);
  r.sdata(secret::data_y, 4);
  numbered(r, 12, 19, 2);
  const scene turned = r.read();
  ASSERT_EQ(turned.map_count, 1U);
  EXPECT_EQ(turned.map[0].x, 12);
  EXPECT_EQ(turned.map[0].y, 19);
  EXPECT_EQ(turned.map[0].face(west), scene_face::wall);
  EXPECT_EQ(turned.map[0].face(east), scene_face::open);
}

TEST(SceneOnSecret, AFightThereStillReads) {
  const secret_rig r;
  r.grid(11, 0, north, 0x20, 0x20);
  r.record_word(secret::area_shown_column, 0);
  r.record_word(secret::area_shown_row, 13);
  r.fight(24, 10);
  const unsigned dominic = r.fighter("DOMINIC", false, 29, 14);
  std::ignore = r.fighter("HIPPOGRIFF", true, 27, 12, 3);
  r.turn_of(dominic);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.screen, scene_screen::combat);
  EXPECT_EQ(s.area, 0x20U);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "RUINS");
  EXPECT_EQ(s.window_x, 24);
  EXPECT_EQ(s.window_y, 10);
  ASSERT_EQ(s.combatant_count, 2U);
  const scene_combatant& who = s.combatants[0];
  EXPECT_EQ(std::string_view(who.name.data(), who.name_length), "DOMINIC");
  EXPECT_EQ(who.side, scene_side::party);
  EXPECT_TRUE(who.player);
  EXPECT_TRUE(who.standing);
  EXPECT_EQ(who.x, 29);
  EXPECT_EQ(who.y, 14);
  EXPECT_EQ(who.hp, 78);
  EXPECT_EQ(who.ac, 6);
  EXPECT_EQ(s.turn, 0);
  EXPECT_TRUE(s.waiting);
  const scene_combatant& beast = s.combatants[1];
  EXPECT_EQ(beast.side, scene_side::enemy);
  EXPECT_FALSE(beast.player);
  EXPECT_EQ(beast.width, 2U);
  EXPECT_EQ(beast.height, 1U);
  EXPECT_EQ(beast.range, 2);
  EXPECT_FALSE(beast.health_shown);
  EXPECT_EQ(s.nearest, 1);
  EXPECT_EQ(s.ground[0].terrain, ground_open);
  EXPECT_EQ(s.ground[0].cost, 1U);
  EXPECT_FALSE(s.aim_kept) << "nothing watches the aim while the seam is off";
}

TEST(SceneOnSecret, AFigureGivenToTheComputerIsNotThePlayers) {
  const secret_rig r;
  r.fight(24, 10);
  const unsigned guy = r.fighter("GUY", false, 27, 13);
  r.turn_of(guy);
  r.ram()[secret_rig::fighter_record(guy) + secret::record_computer] = 1;
  const scene s = r.read();
  ASSERT_EQ(s.combatant_count, 1U);
  EXPECT_FALSE(s.combatants[0].player);
  EXPECT_FALSE(s.waiting);
}

TEST(SceneOnSecret, AFallenEnemyLeavesTheListAndAFallenMemberLiesWhereItFell) {
  const secret_rig r;
  r.fight(24, 10);
  const unsigned paine = r.fighter("PAINE", false, 28, 13);
  const unsigned bugbear = r.fighter("BUGBEAR", true, 26, 12);
  r.turn_of(r.fighter("EPONA", false, 26, 13));
  // The bugbear is dying: out of the fight, and off the grid.
  r.ram()[secret_rig::fighter_record(bugbear) + secret::record_in_fight] = 0;
  r.ram()[secret_rig::fighter_record(bugbear) + secret::record_status] = 5;
  // Paine is down: off the grid, with a body where he stood.
  r.ram()[secret_rig::fighter_record(paine) + secret::record_in_fight] = 0;
  r.ram()[secret_rig::fighter_record(paine) + secret::record_status] = 4;
  r.sdata(
      static_cast<std::uint16_t>(secret::data_slot_squares + (paine * 4U) + 3U),
      0);
  r.sdata(secret::data_body_count, 1);
  r.sfar(secret::data_bodies, secret_rig::fighter_record(paine));
  r.sdata(secret::data_bodies + 4, 28);
  r.sdata(secret::data_bodies + 5, 13);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  ASSERT_EQ(s.combatant_count, 2U);
  const scene_combatant& down = s.combatants[0];
  EXPECT_EQ(std::string_view(down.name.data(), down.name_length), "PAINE");
  EXPECT_FALSE(down.standing);
  EXPECT_EQ(down.status, scene_status::unconscious);
  EXPECT_TRUE(down.placed);
  EXPECT_EQ(down.x, 28);
  EXPECT_EQ(down.y, 13);
  EXPECT_EQ(std::string_view(s.combatants[1].name.data(),
                             s.combatants[1].name_length),
            "EPONA");
}

// The aim bar's frames are this program's own. Each is laid out whole over
// filler, so a read at another program's offset, or out of the frame where
// this program keeps a thing in its data segment, finds something else.

TEST(SceneOnSecret, FromTargetToTargetTheAimIsReadOutOfItsFrame) {
  const secret_rig r;
  r.watch_the_aim();
  r.fight(24, 10);
  const unsigned dominic = r.fighter("DOMINIC", false, 29, 14);
  const unsigned bugbear = r.fighter("BUGBEAR", true, 26, 12);
  r.turn_of(dominic);
  r.frame_word(secret::target_attack, 1);
  r.frame_word(secret::target_reach, 1);
  r.frame_record(secret::target_record, bugbear);
  r.frame_record(secret::target_actor, dominic);
  r.frame_word(secret::target_range, 3);
  r.frame_byte(secret::target_bar, 6);
  r.arrive(secret::target_decided);

  scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  ASSERT_EQ(s.screen, scene_screen::combat);
  ASSERT_TRUE(s.aim_kept);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::target);
  EXPECT_EQ(s.aim.x, 26U);
  EXPECT_EQ(s.aim.y, 12U);
  EXPECT_EQ(s.aim.under, 1);
  EXPECT_EQ(s.aim.range, 3);
  EXPECT_TRUE(s.aim.target);
  EXPECT_NE(r.json().find(R"("aim":{"mode":"target","x":26,"y":12,"under":1,)"
                          R"("range":3,"target":true})"),
            std::string::npos)
      << r.json();

  r.arrive(secret::target_returned);
  s = r.read();
  EXPECT_TRUE(s.aim_kept);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::none);
}

TEST(SceneOnSecret, ASpellsAimFromTargetToTargetPrintsNoRange) {
  const secret_rig r;
  r.watch_the_aim();
  r.fight(24, 10);
  const unsigned morgaine = r.fighter("MORGAINE", false, 27, 14);
  r.turn_of(morgaine);
  r.frame_word(secret::target_attack, 0);
  r.frame_record(secret::target_record, morgaine);
  r.frame_record(secret::target_actor, morgaine);
  r.frame_word(secret::target_range, 0);
  r.frame_byte(secret::target_bar, 0);
  r.arrive(secret::target_decided);

  const scene s = r.read();
  EXPECT_EQ(s.aim.mode, scene_aim_mode::target);
  EXPECT_EQ(s.aim.under, 0);
  EXPECT_EQ(s.aim.range, -1);
  EXPECT_FALSE(s.aim.target);
}

TEST(SceneOnSecret, AfterManualsExitTheTargetIsASquareAndNobody) {
  // The routine is handed the square it was on and no record: the bar
  // prints that square's range, offers no Target and draws no sheet.
  const secret_rig r;
  r.watch_the_aim();
  r.fight(24, 10);
  const unsigned dominic = r.fighter("DOMINIC", false, 29, 14);
  std::ignore = r.fighter("PAINE", false, 28, 13);
  r.turn_of(dominic);
  r.frame_word(secret::target_row, 13);
  r.frame_word(secret::target_column, 28);
  r.frame_word(secret::target_attack, 1);
  r.frame_word(secret::target_reach, 1);
  r.frame_record(secret::target_record, 0);
  r.frame_record(secret::target_actor, dominic);
  r.frame_word(secret::target_range, 1);
  r.frame_byte(secret::target_bar, 0);
  r.arrive(secret::target_decided);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.aim.mode, scene_aim_mode::target);
  EXPECT_EQ(s.aim.x, 28U);
  EXPECT_EQ(s.aim.y, 13U);
  EXPECT_EQ(s.aim.under, -1)
      << "a figure stands there, and the panel is not its";
  EXPECT_EQ(s.aim.range, 1);
  EXPECT_FALSE(s.aim.target);
}

TEST(SceneOnSecret, ATargetThatIsNoFigureOnTheGridSaysNothing) {
  const secret_rig r;
  r.watch_the_aim();
  r.fight(24, 10);
  const unsigned dominic = r.fighter("DOMINIC", false, 29, 14);
  r.turn_of(dominic);
  r.frame_word(secret::target_row, 13);
  r.frame_word(secret::target_column, 28);
  // A far pointer to somewhere that is nobody's record.
  r.frame_word(secret::target_record, 0x0010);
  r.frame_word(secret::target_record + 2, 0x6000);
  r.arrive(secret::target_decided);
  const scene s = r.read();
  EXPECT_TRUE(s.aim_kept);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::none);
}

TEST(SceneOnSecret, InManualTheCursorIsReadOutOfTheDataSegment) {
  const secret_rig r;
  r.watch_the_aim();
  r.fight(24, 10);
  const unsigned dominic = r.fighter("DOMINIC", false, 29, 14);
  const unsigned bugbear = r.fighter("BUGBEAR", true, 26, 12);
  r.turn_of(dominic);
  r.frame_word(secret::manual_attack, 1);
  r.sdata(secret::data_manual_column, 26);
  r.sdata(secret::data_manual_row, 12);
  r.frame_word(secret::manual_range, 3);
  r.line_byte(1);
  r.frame_record(secret::manual_record, 0);
  r.arrive(secret::manual_line_ends);
  // The panel's record is put in the frame after the halving.
  r.frame_record(secret::manual_record, bugbear);
  r.arrive(secret::manual_decided);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  ASSERT_EQ(s.screen, scene_screen::combat);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.x, 26U);
  EXPECT_EQ(s.aim.y, 12U);
  EXPECT_EQ(s.aim.under, 1);
  EXPECT_EQ(s.aim.range, 3);
  EXPECT_TRUE(s.aim.target);
  EXPECT_NE(r.json().find(R"("aim":{"mode":"manual","x":26,"y":12,"under":1,)"
                          R"("range":3,"target":true})"),
            std::string::npos)
      << r.json();

  r.arrive(secret::manual_returned);
  EXPECT_EQ(r.read().aim.mode, scene_aim_mode::none);
}

TEST(SceneOnSecret, InManualAnEmptySquareInSightHasARangeAndNoOne) {
  const secret_rig r;
  r.watch_the_aim();
  r.fight(24, 10);
  r.turn_of(r.fighter("DOMINIC", false, 29, 14));
  r.frame_word(secret::manual_attack, 1);
  r.sdata(secret::data_manual_column, 28);
  r.sdata(secret::data_manual_row, 16);
  r.frame_word(secret::manual_range, 2);
  r.line_byte(1);
  r.frame_record(secret::manual_record, 0);
  r.arrive(secret::manual_line_ends);
  // Nothing to aim at: the line's byte is cleared before the bar is built.
  r.line_byte(0);
  r.arrive(secret::manual_decided);

  const scene s = r.read();
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.x, 28U);
  EXPECT_EQ(s.aim.y, 16U);
  EXPECT_EQ(s.aim.under, -1);
  EXPECT_EQ(s.aim.range, 2);
  EXPECT_FALSE(s.aim.target);
}

TEST(SceneOnSecret, InManualOutOfSightTheBarPrintsNoRange) {
  const secret_rig r;
  r.watch_the_aim();
  r.fight(24, 10);
  r.turn_of(r.fighter("DOMINIC", false, 29, 14));
  r.frame_word(secret::manual_attack, 1);
  r.sdata(secret::data_manual_column, 24);
  r.sdata(secret::data_manual_row, 10);
  r.frame_word(secret::manual_range, 0x7F);
  r.line_byte(0);
  r.frame_record(secret::manual_record, 0);
  r.arrive(secret::manual_line_ends);
  r.arrive(secret::manual_decided);

  const scene s = r.read();
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.x, 24U);
  EXPECT_EQ(s.aim.y, 10U);
  EXPECT_EQ(s.aim.range, -1);
  EXPECT_FALSE(s.aim.target);
}

// --- Pools of Darkness ------------------------------------------------------
//
// The fourth row, restated: an area record of bytes, no number for a disk,
// an overland that is a picture walked in eight directions, and an aim bar
// whose words are a table of the data segment.

namespace pools {
constexpr std::uint32_t dgroup_offset = 0x9E70;
constexpr std::uint16_t data_game_mode = 0x880C;
constexpr std::uint16_t data_in_transition = 0x7DE7;
constexpr std::uint16_t data_area = 0xC580;
constexpr std::uint16_t data_x = 0xA9F3;
constexpr std::uint16_t data_y = 0xA9F4;
constexpr std::uint16_t data_facing = 0xA9F5;
constexpr std::uint16_t data_wall_set = 0xA9F4;
constexpr std::uint16_t data_map = 0xA9EA;
constexpr std::uint16_t data_record = 0x87F8;
constexpr std::uint16_t area_geo = 0x12;
constexpr std::uint16_t area_3d = 0x21;
constexpr std::uint16_t area_overland = 0x23;
constexpr std::uint16_t area_column = 0x24;
constexpr std::uint16_t area_row = 0x25;

constexpr std::uint16_t data_slot_records = 0xA583;
constexpr std::uint16_t data_slot_squares = 0x9EF1;
constexpr std::uint16_t data_first_body = 0xA6A7;
constexpr std::uint16_t data_body_count = 0xA6DF;
constexpr std::uint16_t data_combat_block = 0xA6E0;
constexpr std::uint16_t data_ground_cost = 0x3EBA;
constexpr std::uint16_t data_actor = 0x9CEE;
constexpr std::uint16_t record_status = 0x1ED;
constexpr std::uint16_t record_in_fight = 0x1EE;
constexpr std::uint16_t record_side = 0x1EF;
constexpr std::uint16_t record_computer = 0x1F0;
constexpr std::uint16_t record_ac = 0x1F2;
constexpr std::uint16_t record_hp = 0x1FC;
constexpr std::uint16_t record_bytes = 0x1FE;

// The aim bar's (seam_aim_watch.cpp): the word the overlay manager keeps
// overlay 19's segment in, the points, and both frames from BP.
constexpr std::uint32_t word_aim = 0xA20;
constexpr std::uint16_t target_decided = 0x2C5B;
constexpr std::uint16_t target_returned = 0x2C99;
constexpr std::uint16_t manual_line_ends = 0x2F6F;
constexpr std::uint16_t manual_decided = 0x311A;
constexpr std::uint16_t manual_returned = 0x3169;
constexpr int target_row = 0x06;
constexpr int target_column = 0x08;
constexpr int target_attack = 0x10;
constexpr int target_record = 0x14;
constexpr int target_range = -0x09;
constexpr int manual_line_pointer = 0x12;
constexpr int manual_attack = 0x1A;
constexpr int manual_record = 0x1E;
constexpr int manual_range = -0x10;
constexpr std::uint16_t data_manual_column = 0xAEE5;
constexpr std::uint16_t data_manual_row = 0xAEE6;
constexpr std::uint16_t data_bar_words = 0xAB0E;
constexpr std::uint16_t bar_words = 20;
constexpr std::uint8_t word_target = 3;

constexpr std::uint16_t aim_segment = 0x7000;
constexpr std::uint16_t stack_segment = 0x5800;
constexpr std::uint16_t frame_base = 0x0600;
constexpr std::uint16_t caller_line = 0x0700;
constexpr std::uint8_t frame_filler = 0xEE;
}  // namespace pools

struct pools_rig : rig {
  pools_rig() {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(
        "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69",
        digest));
    box->seams().loaded(digest, image_segment);
  }
  [[nodiscard]] static std::uint32_t pools_base() {
    return (std::uint32_t{image_segment} * 16U) + pools::dgroup_offset;
  }
  void pdata(std::uint16_t offset, std::uint8_t value) const {
    ram()[pools_base() + offset] = value;
  }
  void pword(std::uint16_t offset, std::uint16_t value) const {
    pdata(offset, static_cast<std::uint8_t>(value & 0xFFU));
    pdata(static_cast<std::uint16_t>(offset + 1),
          static_cast<std::uint8_t>(value >> 8U));
  }
  void pfar(std::uint16_t offset, std::uint32_t linear) const {
    pword(offset, static_cast<std::uint16_t>(linear & 0x0FU));
    pword(static_cast<std::uint16_t>(offset + 2),
          static_cast<std::uint16_t>(linear >> 4U));
  }
  /// One byte of the area record, and no more: its neighbours are fields
  /// of their own.
  void area_byte(std::uint16_t field, std::uint8_t value) const {
    ram()[(std::uint32_t{record_segment} * 16U) + field] = value;
  }

  /// The grid with the party at (x, y) facing `facing`, in area `area`
  /// with geometry block `geo` loaded.
  void grid(std::uint8_t x, std::uint8_t y, std::uint8_t facing,
            std::uint8_t area, std::uint8_t geo) const {
    pdata(pools::data_game_mode, 4);
    pdata(pools::data_area, area);
    pdata(pools::data_x, x);
    pdata(pools::data_y, y);
    pdata(pools::data_facing, facing);
    pword(pools::data_record, 0);
    pword(pools::data_record + 2, record_segment);
    area_byte(pools::area_geo, geo);
    area_byte(pools::area_geo + 1, 0xA5);
    area_byte(pools::area_3d, 1);
    pword(pools::data_map, 0);
    pword(pools::data_map + 2, map_segment);
    for (std::uint16_t slot = 1; slot <= 3; ++slot) {
      pword(static_cast<std::uint16_t>(pools::data_wall_set + (slot * 4U)),
            0xFFFF);
    }
  }

  /// The overland, with the party's mark at (column, row).
  void overland(std::uint8_t column, std::uint8_t row,
                std::uint8_t facing) const {
    grid(0, 4, facing, 17, 17);
    pdata(pools::data_game_mode, 3);
    area_byte(pools::area_3d, 0);
    area_byte(pools::area_overland, 1);
    area_byte(pools::area_column, column);
    area_byte(pools::area_row, row);
    area_byte(pools::area_row + 1, 0xA5);
  }

  /// A fight with no one in it yet: the window's top-left at (x, y) and
  /// every square open ground that costs one.
  void fight(std::uint8_t x, std::uint8_t y) const {
    pdata(pools::data_game_mode, 5);
    pdata(pools::data_area, 23);
    pword(pools::data_combat_block, 0);
    pword(pools::data_combat_block + 2, combat_block_segment);
    const std::uint32_t block = std::uint32_t{combat_block_segment} * 16U;
    ram()[block + 2] = x;
    ram()[block + 3] = y;
    for (unsigned i = 0; i < 50U * 25U; ++i) {
      ram()[block + 7 + i] = ground_open;
    }
    pdata(static_cast<std::uint16_t>(pools::data_ground_cost +
                                     (ground_open * 4U)),
          1);
    pdata(pools::data_slot_squares + 3, 0);
  }

  [[nodiscard]] static std::uint32_t fighter_record(unsigned slot) {
    return (std::uint32_t{combat_records_segment} * 16U) +
           (slot * pools::record_bytes);
  }

  /// One figure in the next slot, of `shape`, in the fight; its slot.
  [[nodiscard]] unsigned fighter(std::string_view name, bool enemy,
                                 std::uint8_t x, std::uint8_t y,
                                 std::uint8_t shape = 1) const {
    const unsigned slot =
        static_cast<unsigned>(
            ram()[pools_base() + pools::data_slot_squares + 3]) +
        1U;
    pdata(pools::data_slot_squares + 3, static_cast<std::uint8_t>(slot));
    const std::uint32_t record = fighter_record(slot);
    ram()[record] = static_cast<std::uint8_t>(name.size());
    for (std::size_t i = 0; i < name.size(); ++i) {
      ram()[record + 1 + i] = static_cast<std::uint8_t>(name[i]);
    }
    ram()[record + pools::record_in_fight] = 1;
    ram()[record + pools::record_side] = enemy ? 1 : 0;
    ram()[record + pools::record_computer] = enemy ? 1 : 0;
    ram()[record + pools::record_ac] = 0x3C + 7;
    ram()[record + pools::record_hp] = 98;
    pfar(static_cast<std::uint16_t>(pools::data_slot_records + (slot * 4U)),
         record);
    const auto squares =
        static_cast<std::uint16_t>(pools::data_slot_squares + (slot * 4U));
    pdata(squares, x);
    pdata(static_cast<std::uint16_t>(squares + 1), y);
    pdata(static_cast<std::uint16_t>(squares + 2),
          static_cast<std::uint8_t>(slot));
    pdata(static_cast<std::uint16_t>(squares + 3), shape);
    return slot;
  }

  void turn_of(unsigned slot) const {
    pfar(pools::data_actor, fighter_record(slot));
  }

  /// `modern-controls` on, overlay 19 where the manager says it is, the
  /// frame nothing but filler, no cursor on the grid and no word in the
  /// bar. False where this build's controls have no points on the program:
  /// the aim is theirs to watch, and there is nothing to read.
  [[nodiscard]] bool watch_the_aim() const {
    if (box->seams().enable("modern-controls") != seam_reason::none) {
      return false;
    }
    const std::uint32_t word =
        (std::uint32_t{image_segment} * 16U) + pools::word_aim;
    ram()[word] = static_cast<std::uint8_t>(pools::aim_segment & 0xFFU);
    ram()[word + 1] = static_cast<std::uint8_t>(pools::aim_segment >> 8U);
    for (int offset = -0x40; offset < 0x28; ++offset) {
      frame_byte(offset, pools::frame_filler);
    }
    pdata(pools::data_manual_column, pools::frame_filler);
    pdata(pools::data_manual_row, pools::frame_filler);
    for (std::uint16_t i = 0; i < pools::bar_words; ++i) {
      bar_word(i, 0xFF);
      // The word's letter, which is not its number.
      pdata(static_cast<std::uint16_t>(pools::data_bar_words + (i * 2U) + 1U),
            pools::word_target);
    }
    return true;
  }
  void bar_word(std::uint16_t at, std::uint8_t number) const {
    pdata(static_cast<std::uint16_t>(pools::data_bar_words + (at * 2U)),
          number);
  }

  void frame_byte(int offset, std::uint8_t value) const {
    ram()[(std::uint32_t{pools::stack_segment} * 16U) +
          static_cast<std::uint16_t>(pools::frame_base + offset)] = value;
  }
  void frame_word(int offset, std::uint16_t value) const {
    frame_byte(offset, static_cast<std::uint8_t>(value & 0xFFU));
    frame_byte(offset + 1, static_cast<std::uint8_t>(value >> 8U));
  }
  void frame_record(int offset, unsigned slot) const {
    const std::uint32_t linear = slot == 0 ? 0 : fighter_record(slot);
    frame_word(offset, static_cast<std::uint16_t>(linear & 0x0FU));
    frame_word(offset + 2, static_cast<std::uint16_t>(linear >> 4U));
  }
  void line_byte(std::uint8_t value) const {
    frame_word(pools::manual_line_pointer, pools::caller_line);
    frame_word(pools::manual_line_pointer + 2, pools::stack_segment);
    ram()[(std::uint32_t{pools::stack_segment} * 16U) + pools::caller_line] =
        value;
  }

  /// Stand on `offset` in overlay 19 with BP on the frame and DS on the
  /// program's data, and take one step; the instruction there is a NOP.
  void arrive(std::uint16_t offset) const {
    ram()[(std::uint32_t{pools::aim_segment} * 16U) + offset] = 0x90;
    cpu::registers& regs = box->processor().regs();
    regs[cpu::sreg::cs] = pools::aim_segment;
    regs.ip = offset;
    regs[cpu::sreg::ds] = static_cast<std::uint16_t>(pools_base() >> 4U);
    regs[cpu::sreg::ss] = pools::stack_segment;
    regs[cpu::reg16::bp] = pools::frame_base;
    regs[cpu::reg16::sp] =
        static_cast<std::uint16_t>(pools::frame_base - 0x300);
    box->step();
  }
};

TEST(SceneOnPools, SaysWhereThePartyIsOnTheProgramsOneDisk) {
  const pools_rig r;
  r.grid(11, 2, south, 16, 16);
  r.face(11, 2, north, 1, 0);
  r.face(11, 2, west, 2, 1);
  r.face(11, 2, east, 3, 2);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.disk, 1U) << "it has no number for a disk";
  EXPECT_EQ(s.area, 16U);
  EXPECT_EQ(s.x, 11);
  EXPECT_EQ(s.y, 2);
  EXPECT_EQ(s.facing, south);
  EXPECT_FALSE(s.numbered) << "no script gives the line another square";
  EXPECT_NE(r.json().find(R"("around":{"ahead":"open")"), std::string::npos)
      << r.json();
}

TEST(SceneOnPools, AScriptCarryingOnInAPlaceHasThatPlacesMapAndName) {
  // Script 23 is the town hall, on the town's own grid; the automap keeps
  // the two as one map, and the program's area is still what it says.
  const pools_rig r;
  ASSERT_EQ(r.box->seams().enable("automap"), seam_reason::none);
  r.grid(11, 7, west, 23, 16);
  automap_state& store = r.box->automap();
  (void)store.reveal(store.record_for(1, 16, 16), 11, 7);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.area, 23U);
  EXPECT_NE(r.json().find(R"("zone":"PHLAN")"), std::string::npos) << r.json();
  EXPECT_EQ(s.map_count, 1);
}

TEST(SceneOnPools, TheScriptThatEndsTwoPlacesIsNamedByItsGrid) {
  // Script 75 runs on the Red Tower's grid and on the palace's.
  const pools_rig r;
  r.grid(13, 9, north, 75, 67);
  (void)r.read();
  EXPECT_NE(r.json().find(R"("zone":"RED TOWER")"), std::string::npos)
      << r.json();
  r.grid(8, 8, north, 75, 65);
  (void)r.read();
  EXPECT_NE(r.json().find(R"("zone":"GOTHMENES' PALACE")"), std::string::npos)
      << r.json();
}

TEST(SceneOnPools, APlaceOfTheSharedGridIsNamedByItsWalls) {
  // Script 20's grid is eight small places, told apart by which of their
  // entrances the party can walk to.
  const pools_rig r;
  r.grid(5, 10, west, 20, 20);
  (void)r.read();
  EXPECT_NE(r.json().find(R"("zone":"AREA 20")"), std::string::npos)
      << "no walls, so all eight entrances: " << r.json();
  for (unsigned lane = north; lane <= west; lane += 2) {
    r.face(5, 10, lane, 1, 0);
  }
  (void)r.read();
  EXPECT_NE(r.json().find(R"("zone":"WAYHOUSE")"), std::string::npos)
      << r.json();
}

TEST(SceneOnPools, ATownThatIsAMenuIsNoScene) {
  // Script 27: the grid in memory and the square are the last place's.
  const pools_rig r;
  r.grid(0, 4, north, 27, 18);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
}

TEST(SceneOnPools, AnAreasFieldIsOneByte) {
  // The byte after the geometry's is another field: a word there would say
  // a grid is up when none is.
  const pools_rig r;
  r.grid(11, 2, south, 16, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
}

TEST(SceneOnPools, AScriptedMoveIsNoScene) {
  const pools_rig r;
  r.grid(11, 2, south, 16, 16);
  r.pdata(pools::data_in_transition, 1);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(SceneOnPools, TheOverlandIsASquareOfThePictureAndNoWindow) {
  const pools_rig r;
  r.overland(26, 6, west);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.screen, scene_screen::travel);
  EXPECT_EQ(s.disk, 1U);
  EXPECT_EQ(s.area, 17U);
  EXPECT_EQ(s.x, 26);
  EXPECT_EQ(s.y, 6);
  EXPECT_FALSE(s.window_known);
  EXPECT_NE(r.json().find(R"("zone":"MOONSEA")"), std::string::npos)
      << r.json();
  EXPECT_NE(r.json().find(R"("x":26,"y":6,"facing":"west","window":null})"),
            std::string::npos)
      << r.json();
}

TEST(SceneOnPools, TheOverlandIsWalkedInEightDirections) {
  const pools_rig r;
  constexpr std::array<std::string_view, 8> names{
      "north", "northeast", "east", "southeast",
      "south", "southwest", "west", "northwest"};
  for (std::uint8_t facing = 0; facing < 8; ++facing) {
    r.overland(37, 14, facing);
    EXPECT_EQ(r.read().facing, facing);
    EXPECT_NE(r.json().find("\"facing\":\"" + std::string(names[facing]) + '"'),
              std::string::npos)
        << r.json();
  }
}

TEST(SceneOnPools, ASquareOffThePictureIsNoScene) {
  const pools_rig r;
  r.overland(38, 14, north);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  r.overland(37, 15, north);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  r.overland(37, 14, 8);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(SceneOnPools, APictureThatIsNoOverlandIsNoScene) {
  // The travel mode with the overland's byte clear: a story's picture.
  const pools_rig r;
  r.overland(26, 6, west);
  r.area_byte(pools::area_overland, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  EXPECT_EQ(r.last, scene_trouble::elsewhere);
}

TEST(SceneOnPools, AFightReads) {
  const pools_rig r;
  r.grid(1, 13, south, 23, 17);
  r.fight(24, 9);
  const unsigned dominic = r.fighter("DOMINIC", false, 26, 11);
  std::ignore = r.fighter("ETTIN", true, 26, 13, 2);
  r.turn_of(dominic);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.screen, scene_screen::combat);
  EXPECT_EQ(s.disk, 1U);
  EXPECT_EQ(s.window_x, 24);
  EXPECT_EQ(s.window_y, 9);
  ASSERT_EQ(s.combatant_count, 2U);
  const scene_combatant& who = s.combatants[0];
  EXPECT_EQ(std::string_view(who.name.data(), who.name_length), "DOMINIC");
  EXPECT_EQ(who.side, scene_side::party);
  EXPECT_TRUE(who.player);
  EXPECT_EQ(who.x, 26);
  EXPECT_EQ(who.y, 11);
  EXPECT_EQ(who.hp, 98);
  EXPECT_EQ(who.ac, -7);
  EXPECT_TRUE(s.waiting);
  const scene_combatant& ettin = s.combatants[1];
  EXPECT_EQ(ettin.side, scene_side::enemy);
  EXPECT_EQ(ettin.width, 1U);
  EXPECT_EQ(ettin.height, 2U);
  EXPECT_EQ(s.nearest, 1);
  EXPECT_EQ(s.ground[0].terrain, ground_open);
  EXPECT_EQ(s.ground[0].cost, 1U);
}

TEST(SceneOnPools, AFallenMemberLiesWhereTheFirstBodyIs) {
  const pools_rig r;
  r.fight(23, 8);
  const unsigned binky = r.fighter("BINKY", false, 27, 12);
  r.turn_of(r.fighter("PAINE", false, 27, 11));
  r.ram()[pools_rig::fighter_record(binky) + pools::record_in_fight] = 0;
  r.ram()[pools_rig::fighter_record(binky) + pools::record_status] = 5;
  r.pdata(
      static_cast<std::uint16_t>(pools::data_slot_squares + (binky * 4U) + 3U),
      0);
  r.pdata(pools::data_body_count, 1);
  r.pfar(pools::data_first_body, pools_rig::fighter_record(binky));
  r.pdata(pools::data_first_body + 4, 27);
  r.pdata(pools::data_first_body + 5, 12);

  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  ASSERT_EQ(s.combatant_count, 2U);
  const scene_combatant& down = s.combatants[0];
  EXPECT_FALSE(down.standing);
  EXPECT_EQ(down.status, scene_status::dying);
  EXPECT_TRUE(down.placed);
  EXPECT_EQ(down.x, 27);
  EXPECT_EQ(down.y, 12);
}

/// The aim is `modern-controls`' to watch.
constexpr const char* no_controls = "modern-controls has no points here yet";

TEST(SceneOnPools, FromTargetToTargetTargetIsAWordOfTheBarsTable) {
  const pools_rig r;
  if (!r.watch_the_aim()) {
    GTEST_SKIP() << no_controls;
  }
  r.fight(24, 9);
  const unsigned dominic = r.fighter("DOMINIC", false, 26, 11);
  const unsigned ettin = r.fighter("ETTIN", true, 26, 13, 2);
  r.turn_of(dominic);
  r.frame_word(pools::target_attack, 1);
  r.frame_record(pools::target_record, ettin);
  r.frame_word(pools::target_range, 2);
  r.arrive(pools::target_decided);

  scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  ASSERT_TRUE(s.aim_kept);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::target);
  EXPECT_EQ(s.aim.x, 26U);
  EXPECT_EQ(s.aim.y, 13U);
  EXPECT_EQ(s.aim.under, 1);
  EXPECT_EQ(s.aim.range, 2);
  EXPECT_FALSE(s.aim.target) << "no word 3 in the table";

  r.bar_word(pools::bar_words - 1, pools::word_target);
  r.arrive(pools::target_decided);
  EXPECT_TRUE(r.read().aim.target);

  r.arrive(pools::target_returned);
  EXPECT_EQ(r.read().aim.mode, scene_aim_mode::none);
}

TEST(SceneOnPools, AfterManualsExitTheTargetIsASquareAndNobody) {
  const pools_rig r;
  if (!r.watch_the_aim()) {
    GTEST_SKIP() << no_controls;
  }
  r.fight(24, 9);
  const unsigned dominic = r.fighter("DOMINIC", false, 26, 11);
  std::ignore = r.fighter("ETTIN", true, 27, 13, 2);
  r.turn_of(dominic);
  r.frame_word(pools::target_row, 13);
  r.frame_word(pools::target_column, 27);
  r.frame_word(pools::target_attack, 1);
  r.frame_record(pools::target_record, 0);
  r.frame_word(pools::target_range, 2);
  r.arrive(pools::target_decided);

  const scene s = r.read();
  EXPECT_EQ(s.aim.mode, scene_aim_mode::target);
  EXPECT_EQ(s.aim.x, 27U);
  EXPECT_EQ(s.aim.y, 13U);
  EXPECT_EQ(s.aim.under, -1);
  EXPECT_EQ(s.aim.range, 2);
}

TEST(SceneOnPools, InManualTheCursorIsReadOutOfTheDataSegment) {
  const pools_rig r;
  if (!r.watch_the_aim()) {
    GTEST_SKIP() << no_controls;
  }
  r.fight(24, 9);
  const unsigned dominic = r.fighter("DOMINIC", false, 26, 11);
  const unsigned binky = r.fighter("BINKY", false, 27, 12);
  r.turn_of(dominic);
  r.frame_word(pools::manual_attack, 1);
  r.pdata(pools::data_manual_column, 27);
  r.pdata(pools::data_manual_row, 12);
  r.frame_word(pools::manual_range, 1);
  r.line_byte(1);
  r.frame_record(pools::manual_record, 0);
  r.arrive(pools::manual_line_ends);
  // The panel's record is put in the frame after the halving.
  r.frame_record(pools::manual_record, binky);
  r.arrive(pools::manual_decided);

  scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none) << r.json();
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.x, 27U);
  EXPECT_EQ(s.aim.y, 12U);
  EXPECT_EQ(s.aim.under, 1);
  EXPECT_EQ(s.aim.range, 1);
  EXPECT_TRUE(s.aim.target);

  // Out of sight: the line's byte is clear at both points.
  r.line_byte(0);
  r.arrive(pools::manual_line_ends);
  r.arrive(pools::manual_decided);
  s = r.read();
  EXPECT_EQ(s.aim.range, -1);
  EXPECT_FALSE(s.aim.target);

  r.arrive(pools::manual_returned);
  EXPECT_EQ(r.read().aim.mode, scene_aim_mode::none);
}

}  // namespace
}  // namespace amberfolio::machine
