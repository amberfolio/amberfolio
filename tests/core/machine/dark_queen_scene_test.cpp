// SPDX-License-Identifier: AGPL-3.0-only
//
// The scene on The Dark Queen of Krynn (dark_queen_scene.h), over a map, a
// field and figures of this file's own.

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/scene.h"
#include "amberfolio/machine/seam.h"
#include "gtest/gtest.h"
#include "seam_dark_queen_rig.h"

namespace amberfolio::machine {
namespace {

using namespace dark_queen_rig;  // NOLINT(google-build-using-namespace)

[[nodiscard]] scene scene_of(const rig& r) {
  scene out{};
  static_cast<void>(read_scene(*r.box, out));
  return out;
}

[[nodiscard]] std::string json_of(const rig& r) {
  const scene now = scene_of(r);
  std::string text(scene_json(now, {}) + 1, '\0');
  text.resize(scene_json(now, text));
  return text;
}

[[nodiscard]] std::string_view zone_of(const scene& s) {
  return {s.zone.data(), s.zone_length};
}

// --- Exploring --------------------------------------------------------------

TEST(DarkQueenScene, SaysTheSquareItsFacesAndWhatIsInSight) {
  const adventuring r(20, 6, north);
  r.wall(20, 6, east, 1);         // cobbles
  r.wall(20, 6, south, 4, true);  // a door in them
  const scene s = scene_of(r);
  ASSERT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.area, 38);
  EXPECT_EQ(zone_of(s), "KRISTOPHAN");
  EXPECT_EQ(s.x, 20);
  EXPECT_EQ(s.y, 6);
  EXPECT_EQ(s.facing, scene_north);
  EXPECT_FALSE(s.numbered);
  ASSERT_GE(s.view_count, 1U);
  EXPECT_EQ(s.view[0].face(scene_north), scene_face::open);
  EXPECT_EQ(s.view[0].face(scene_east), scene_face::wall);
  EXPECT_EQ(s.view[0].face(scene_south), scene_face::door);
  EXPECT_FALSE(s.map_kept);
}

TEST(DarkQueenScene, HasEveryPageOfTheExploredMap) {
  const adventuring r(15, 6, east);
  r.arm();
  r.wait_at_the_bar();
  r.stand(33, 6, east);
  r.wait_at_the_bar();
  const scene s = scene_of(r);
  ASSERT_TRUE(s.map_kept);
  const auto has = [&s](unsigned x, unsigned y) {
    for (unsigned i = 0; i < s.map_count; ++i) {
      if (s.map[i].x == x && s.map[i].y == y) {
        return true;
      }
    }
    return false;
  };
  EXPECT_TRUE(has(15, 6));
  EXPECT_TRUE(has(16, 6));
  EXPECT_TRUE(has(33, 6));
  EXPECT_FALSE(has(25, 6));
}

TEST(DarkQueenScene, ATownThatIsAListOfDoorsIsNoScene) {
  const adventuring r;
  r.put(state_segment, 0x22, 0);
  EXPECT_EQ(json_of(r), "null");
}

// --- The overland -----------------------------------------------------------

TEST(DarkQueenScene, TheOverlandIsASquareOnOneOfTwoPictures) {
  const adventuring r(20, 6, 3);
  r.put_word(data_segment, data_mode, 3);
  r.put(state_segment, 0x16, 5);
  r.put(state_segment, 0x24, 1);
  r.put(state_segment, 0x25, 37);
  r.put(state_segment, 0x26, 14);
  r.put(state_segment, 0x3E, 240);
  EXPECT_EQ(json_of(r),
            R"({"screen":"travel","disk":1,"area":5,"zone":"NORTHERN TALADAS",)"
            R"("x":37,"y":14,"facing":"southeast","window":null})");
  r.put(state_segment, 0x3E, 241);
  EXPECT_EQ(zone_of(scene_of(r)), "SOUTHERN TALADAS");
  r.put(state_segment, 0x25, 38);
  EXPECT_EQ(json_of(r), "null") << "off the picture";
}

// --- A fight ----------------------------------------------------------------

constexpr std::uint16_t field_segment = 0x7800;
constexpr std::uint16_t data_field = 0xBEDB;
constexpr std::uint16_t data_ground_cost = 0x6197;
constexpr std::uint16_t data_combatants = 0xC3EF;
constexpr std::uint16_t data_records = 0xB2F8;
constexpr std::uint16_t data_places = 0xC3F1;
constexpr std::uint16_t data_fallen = 0xC526;
constexpr std::uint16_t data_fallen_count = 0xC5D3;
constexpr std::uint16_t data_bar_words = 0xAF15;
constexpr std::uint8_t open_ground = 0x17;

/// A fight whose window's top left square is 24, 9.
struct fighting : adventuring {
  fighting() {
    put_word(data_segment, data_mode, 5);
    put_word(data_segment, data_field, 0);
    put_word(data_segment, data_field + 2, field_segment);
    put_word(field_segment, 2, 24);
    put_word(field_segment, 4, 9);
    for (std::uint16_t i = 0; i < 50 * 25; ++i) {
      put(field_segment, static_cast<std::uint16_t>(9 + i), open_ground);
    }
    put(data_segment, data_ground_cost + (open_ground * 4), 1);
    put(data_segment, data_combatants, 0);
    for (std::uint16_t i = 0; i < 40; ++i) {
      put(data_segment, static_cast<std::uint16_t>(data_bar_words + i), 0xFF);
    }
  }

  /// The next figure; its number.
  [[nodiscard]] unsigned figure(std::string_view name, bool enemy,
                                std::uint8_t x, std::uint8_t y,
                                std::uint8_t size = 1) const {
    const auto number =
        static_cast<std::uint8_t>(byte(data_segment, data_combatants) + 1U);
    put(data_segment, data_combatants, number);
    const std::uint16_t at = record_at(number);
    for (std::uint16_t i = 0; i < 16; ++i) {
      put(record_segment, static_cast<std::uint16_t>(at + 0x68 + i),
          i < name.size() ? static_cast<std::uint8_t>(name[i]) : 0);
    }
    put_word(record_segment, at + 0x64, 0);
    put_word(record_segment, at + 0x66, enemy ? 1 : 0);
    put(record_segment, at + 0x18B, 1);
    put(record_segment, at + 0x18C, enemy ? 1 : 0);
    put(record_segment, at + 0x18E, 0x3C + 5);
    put(record_segment, at + 0x198, 78);
    far_pointer(static_cast<std::uint16_t>(data_records + (number * 4)), at);
    const auto place = static_cast<std::uint16_t>(data_places + (number * 6));
    put_word(data_segment, place, x);
    put_word(data_segment, place + 2, y);
    put(data_segment, place + 5, size);
    return number;
  }
  [[nodiscard]] static std::uint16_t record_at(unsigned number) {
    return static_cast<std::uint16_t>(number * record_bytes);
  }
  void far_pointer(std::uint16_t offset, std::uint16_t record,
                   std::uint16_t segment = data_segment) const {
    put_word(segment, offset, record);
    put_word(segment, static_cast<std::uint16_t>(offset + 2), record_segment);
  }
  void acting(unsigned number) const {
    far_pointer(data_current_member, record_at(number));
  }

  /// The program waiting in a call that returns to `21E4:returns`, some
  /// way down the stack from it; the calling routine's BP.
  [[nodiscard]] std::uint16_t waiting_in(std::uint16_t returns,
                                         std::uint16_t frame) const {
    constexpr std::uint16_t call = stack_top + 0x80;
    regs()[cpu::sreg::ss] = data_segment;
    regs()[cpu::reg16::sp] = stack_top;
    put_word(data_segment, call, returns);
    put_word(data_segment, call + 2, live(0x21E4));
    return static_cast<std::uint16_t>(call + frame);
  }
};

TEST(DarkQueenScene, AFightIsItsFiguresTheGroundAndWhoseTurnItIs) {
  const fighting r;
  const unsigned cinder = r.figure("CINDER", false, 28, 12);
  static_cast<void>(r.figure("ROLAND", false, 45, 20));
  static_cast<void>(r.figure("BLUE DRAGON", true, 26, 13, 4));
  static_cast<void>(r.figure("RED DRAGON", true, 10, 13, 4));
  r.acting(cinder);
  r.put(field_segment, 9 + (9 * 50) + 25, 0);
  r.put(field_segment, 9 + (9 * 50) + 26, 1);
  r.put(data_segment, data_ground_cost + 4, 0xFF);

  const scene s = scene_of(r);
  ASSERT_EQ(s.screen, scene_screen::combat);
  EXPECT_EQ(s.window_x, 24);
  EXPECT_EQ(s.window_y, 9);
  ASSERT_EQ(s.combatant_count, 3U) << "not the enemy out of the window";
  EXPECT_EQ(s.turn, 0);
  EXPECT_TRUE(s.waiting);
  EXPECT_EQ(s.nearest, 2);

  const scene_combatant& dragon = s.combatants[2];
  EXPECT_EQ((std::string_view{dragon.name.data(), dragon.name_length}),
            "BLUE DRAGON");
  EXPECT_EQ(dragon.side, scene_side::enemy);
  EXPECT_FALSE(dragon.player);
  EXPECT_EQ(dragon.width, 2);
  EXPECT_EQ(dragon.height, 2);
  EXPECT_EQ(dragon.range, 1) << "from the nearer of its columns";
  EXPECT_FALSE(dragon.health_shown);
  EXPECT_EQ(s.combatants[0].hp, 78);
  EXPECT_EQ(s.combatants[0].ac, -5);

  EXPECT_EQ(s.ground[0].move, scene_move::open);
  EXPECT_EQ(s.ground[0].cost, 1);
  EXPECT_EQ(s.ground[1].move, scene_move::edge);
  EXPECT_EQ(s.ground[2].move, scene_move::blocked);
  EXPECT_TRUE(s.aim_kept);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::none);
}

TEST(DarkQueenScene, AFallenMemberLiesWhereTheyFell) {
  const fighting r;
  const unsigned cinder = r.figure("CINDER", false, 28, 12, 0);
  r.put(record_segment, fighting::record_at(cinder) + 0x18B, 0);
  r.put_word(record_segment, fighting::record_at(cinder) + 0x64, 5);
  r.put(data_segment, data_fallen_count, 1);
  r.far_pointer(data_fallen + 9, fighting::record_at(cinder));
  r.put_word(data_segment, data_fallen + 9 + 4, 27);
  r.put_word(data_segment, data_fallen + 9 + 6, 11);
  const scene s = scene_of(r);
  ASSERT_EQ(s.combatant_count, 1U);
  EXPECT_FALSE(s.combatants[0].standing);
  EXPECT_EQ(s.combatants[0].status, scene_status::dying);
  EXPECT_TRUE(s.combatants[0].placed);
  EXPECT_EQ(s.combatants[0].x, 27);
  EXPECT_EQ(s.combatants[0].y, 11);
}

TEST(DarkQueenScene, TheAimBarFromTargetToTargetIsFoundOnTheStack) {
  const fighting r;
  const unsigned cinder = r.figure("CINDER", false, 28, 12);
  const unsigned dragon = r.figure("BLUE DRAGON", true, 27, 13, 4);
  r.acting(cinder);
  const std::uint16_t bp = r.waiting_in(0x2D39, 0x1C);
  r.far_pointer(static_cast<std::uint16_t>(bp + 0x0A),
                fighting::record_at(dragon));
  r.put_word(data_segment, static_cast<std::uint16_t>(bp + 0x18), 27);
  r.put_word(data_segment, static_cast<std::uint16_t>(bp + 0x1A), 13);
  r.put_word(data_segment, static_cast<std::uint16_t>(bp + 0x10), 1);
  r.put_word(data_segment, static_cast<std::uint16_t>(bp - 0x06), 3);
  scene s = scene_of(r);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::target);
  EXPECT_EQ(s.aim.x, 27);
  EXPECT_EQ(s.aim.y, 13);
  EXPECT_EQ(s.aim.under, 1);
  EXPECT_EQ(s.aim.range, 3);
  EXPECT_FALSE(s.aim.target);

  r.put(data_segment, data_bar_words + 6, 3);
  r.put(data_segment, data_bar_words + 7, 'T');
  r.put_word(data_segment, static_cast<std::uint16_t>(bp + 0x10), 0);
  s = scene_of(r);
  EXPECT_TRUE(s.aim.target);
  EXPECT_EQ(s.aim.range, -1) << "a spell's aim prints none";

  // Back out of the call, what it left below the stack's top is nothing.
  r.regs()[cpu::reg16::sp] = stack_top + 0x90;
  EXPECT_EQ(scene_of(r).aim.mode, scene_aim_mode::none);
}

TEST(DarkQueenScene, TheAimBarsCursorHasARangeOnlyWhereItsLineArrives) {
  const fighting r;
  r.acting(r.figure("CINDER", false, 28, 12));
  const std::uint16_t bp = r.waiting_in(0x329B, 0x20);
  const auto from_bp = [bp](int offset) {
    return static_cast<std::uint16_t>(bp + offset);
  };
  r.put_word(data_segment, from_bp(0x0A), 0);
  r.put_word(data_segment, from_bp(0x0C), 0);
  r.put(data_segment, from_bp(0x22), 25);
  r.put(data_segment, from_bp(0x24), 10);
  r.put_word(data_segment, from_bp(0x10), 1);
  r.put_word(data_segment, from_bp(-0x0A), 4);
  r.put(data_segment, from_bp(-0x07), 25);
  r.put(data_segment, from_bp(-0x06), 10);
  scene s = scene_of(r);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.x, 25);
  EXPECT_EQ(s.aim.y, 10);
  EXPECT_EQ(s.aim.under, -1);
  EXPECT_EQ(s.aim.range, 4);
  r.put(data_segment, from_bp(-0x07), 27);
  s = scene_of(r);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.range, -1);
}

}  // namespace
}  // namespace amberfolio::machine
