// SPDX-License-Identifier: AGPL-3.0-only
//
// Death Knights of Krynn's row of every seam that is available on it, and
// of the scene read. The mechanisms are the ones the other programs' suites
// test; what is tested here is that this program's facts reach them: each
// test stands the processor on one of the program's points (a HLT there, so
// the step is the arrival and nothing else) and reads what the handler
// left.
//
// The offsets below are restated rather than read out of the seams, which
// is the seam suites' rule: a test that took its layout from the code it is
// checking would be agreeing with itself. **Every byte here is this file's
// own** (PLAN.md §6).

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/scene.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/text_entry.h"
#include "amberfolio/machine/text_face.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::string_view knights_fingerprint =
    "91b672327e7a950bcf8f044990156bbe254103c79820a4b07433aee86d3dde40";

// --- The program's facts, restated -------------------------------------------

/// An overlay's load-segment word, and where this test puts the overlay.
struct module_at {
  std::uint16_t word;
  std::uint16_t segment;
};
constexpr module_at script{.word = 0x300, .segment = 0x5400};
constexpr module_at vault{.word = 0x330, .segment = 0x5500};
constexpr module_at runner{.word = 0x420, .segment = 0x5600};
constexpr module_at fight{.word = 0x4C0, .segment = 0x5800};
constexpr module_at adventure{.word = 0x550, .segment = 0x5A00};
constexpr module_at camp{.word = 0x580, .segment = 0x5B00};
constexpr module_at slots{.word = 0x5B0, .segment = 0x6000};
constexpr module_at aim{.word = 0x8A0, .segment = 0x6400};
constexpr module_at view{.word = 0x930, .segment = 0x6A00};
constexpr module_at summary{.word = 0xD00, .segment = 0x6E00};
constexpr module_at menu{.word = 0xEA0, .segment = 0x7300};

constexpr std::uint16_t dgroup_paragraphs = 0xBCE;
constexpr std::uint16_t data_mode = 0x8C4E;
constexpr std::uint16_t data_in_transition = 0x84B5;
constexpr std::uint16_t data_disk = 0x98A2;
constexpr std::uint16_t data_area = 0xDB6C;
constexpr std::uint16_t data_x = 0xC073;
constexpr std::uint16_t data_y = 0xC074;
constexpr std::uint16_t data_facing = 0xC075;
constexpr std::uint16_t data_overhead_view = 0xC072;
constexpr std::uint16_t data_map = 0xC06A;
constexpr std::uint16_t data_record = 0x8C2D;
constexpr std::uint16_t data_state = 0x8C31;
constexpr std::uint16_t data_current = 0xA2C2;
constexpr std::uint16_t data_head = 0xA2C6;
constexpr std::uint16_t data_font = 0xB42E;
constexpr std::uint16_t data_glyph = 0xB432;
constexpr std::uint16_t data_print_line = 0xC756;
constexpr std::uint16_t data_answers = 0xC120;
constexpr std::uint16_t data_out_flag = 0xC0F8;
constexpr std::uint16_t data_side_counts = 0xBE68;

constexpr std::uint16_t area_column = 0xC3;
constexpr std::uint16_t area_row = 0xC4;
constexpr std::uint16_t area_geo = 0xC5;
constexpr std::uint16_t area_3d = 0xE6;
constexpr std::uint16_t area_overland = 0x1F7;

constexpr std::uint16_t record_next = 0xB9;
constexpr std::uint16_t record_scratch = 0xBD;
constexpr std::uint16_t record_status = 0xC7;
constexpr std::uint16_t record_held = 0xC8;
constexpr std::uint16_t record_side = 0xC9;
constexpr std::uint16_t record_hp = 0xD6;
constexpr std::uint16_t record_bytes = 0x100;

/// Below BP in the menu-bar routine's frame: the bar, a Pascal string, its
/// group table and whether it has two rows.
constexpr std::uint16_t bar_below = 0x277;
constexpr std::uint16_t groups_below = 0x16A;
constexpr std::uint16_t two_rows_below = 0x175;

constexpr std::uint16_t area_segment = 0x3C00;
constexpr std::uint16_t state_segment = 0x3D00;
constexpr std::uint16_t map_segment = 0x3E00;
constexpr std::uint16_t party_segment = 0x3F00;
constexpr std::uint16_t font_segment = 0x4400;
constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t stack_top = 0x0800;
constexpr std::uint16_t frame_base = 0x1000;

constexpr std::uint8_t north = 0;
constexpr std::uint8_t east = 2;
constexpr std::uint8_t west = 6;

/// Keys as the BIOS ring holds them.
constexpr std::uint16_t ring_home = 0x4700;
constexpr std::uint16_t ring_end = 0x4F00;
constexpr std::uint16_t ring_up = 0x4800;
constexpr std::uint16_t ring_down = 0x5000;
constexpr std::uint16_t ring_escape = 0x011B;
constexpr std::uint16_t ring_no = 0x1C4E;
constexpr std::uint16_t ring_3 = 0x0433;
constexpr std::uint16_t ring_tab = 0x0F09;

[[nodiscard]] constexpr std::uint16_t up(unsigned offset, unsigned by) {
  return static_cast<std::uint16_t>(offset + by);
}

[[nodiscard]] sha256_digest knights_digest() {
  sha256_digest digest;
  EXPECT_TRUE(parse_digest(knights_fingerprint, digest));
  return digest;
}

/// The offsets of a seam's points on this program, and whether each is in
/// the resident image.
[[nodiscard]] std::span<const seam_point> points_of(std::string_view id) {
  for (const seam_definition& s : all_seams()) {
    if (s.id == id) {
      return points_on(s, knights_digest());
    }
  }
  ADD_FAILURE() << "no " << id;
  return {};
}

struct knights_rig {
  knights_rig() : box(std::make_unique<machine>(memory_layout::pc)) {
    video = std::make_unique<ega>(*box);
    box->attach(*video);
    box->write_port8(ega::sequencer_index_port, 2);
    box->write_port8(ega::sequencer_data_port, 0x0F);
    put_byte(bda::segment, bda::video_mode, 0x0D);
    box->seams().loaded(knights_digest(), image_load_segment);
    for (const module_at& m : {script, vault, runner, fight, adventure, camp,
                               slots, aim, view, summary, menu}) {
      put_word(image_load_segment, m.word, m.segment);
    }
  }

  [[nodiscard]] static std::uint16_t data() {
    return static_cast<std::uint16_t>(image_load_segment + dgroup_paragraphs);
  }

  void put_byte(std::uint16_t segment, std::uint16_t offset,
                std::uint8_t value) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] = value;
  }
  void put_word(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t value) const {
    put_byte(segment, offset, static_cast<std::uint8_t>(value));
    put_byte(segment, up(offset, 1), static_cast<std::uint8_t>(value >> 8U));
  }
  void put_far(std::uint16_t offset, std::uint16_t segment,
               std::uint16_t at = 0) const {
    put_word(data(), offset, at);
    put_word(data(), up(offset, 2), segment);
  }
  [[nodiscard]] std::uint8_t byte(std::uint16_t segment,
                                  std::uint16_t offset) const {
    return box->memory().ram()[cpu::physical_address(segment, offset)];
  }
  [[nodiscard]] std::uint16_t word(std::uint16_t segment,
                                   std::uint16_t offset) const {
    return static_cast<std::uint16_t>(byte(segment, offset) |
                                      (byte(segment, up(offset, 1)) << 8U));
  }

  void on(std::string_view id) const {
    ASSERT_EQ(box->seams().enable(id), seam_reason::none) << id;
  }

  /// The processor on a HLT at `segment:offset`, its data and stack the
  /// program's and its frame at `frame_base`.
  [[nodiscard]] cpu::registers& stand_on(std::uint16_t segment,
                                         std::uint16_t offset) const {
    put_byte(segment, offset, 0xF4);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = data();
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = stack_top;
    r[cpu::reg16::bp] = frame_base;
    return r;
  }
  void arrive(std::uint16_t segment, std::uint16_t offset,
              std::uint8_t al = 0) const {
    stand_on(segment, offset).set(cpu::reg8::al, al);
    box->step();
  }

  void type(std::uint16_t key) const {
    const std::uint16_t tail = word(bda::segment, bda::keyboard_buffer_tail);
    put_word(bda::segment, tail, key);
    std::uint16_t next = up(tail, 2);
    if (next >= bda::keyboard_buffer_end) {
      next = bda::keyboard_buffer;
    }
    put_word(bda::segment, bda::keyboard_buffer_tail, next);
  }

  /// `key` alone in the ring as the menu-bar routine is about to read it
  /// for the caller its frame returns to: what the ring holds after.
  [[nodiscard]] std::uint16_t press(std::uint16_t key, const module_at& from,
                                    std::uint16_t returns_to) const {
    constexpr std::uint16_t read_point = 0x115D;
    put_word(stack_segment, frame_base + 2, returns_to);
    put_word(stack_segment, frame_base + 4, from.segment);
    put_word(bda::segment, bda::keyboard_buffer_head, bda::keyboard_buffer);
    put_word(bda::segment, bda::keyboard_buffer_tail, bda::keyboard_buffer);
    type(key);
    arrive(menu.segment, read_point);
    return word(bda::segment, word(bda::segment, bda::keyboard_buffer_head));
  }

  /// A party of `size` with `selected` the selected member; each has 30 hit
  /// points and is standing.
  void lay_party(unsigned size, unsigned selected) const {
    for (unsigned i = 0; i < size; ++i) {
      const std::uint16_t at = up(0, i * record_bytes);
      const bool tail = i + 1U == size;
      put_byte(party_segment, at, 3);
      put_byte(party_segment, up(at, record_status), 0);
      put_byte(party_segment, up(at, record_held), 1);
      put_byte(party_segment, up(at, record_side), 0);
      put_byte(party_segment, up(at, record_hp), 30);
      put_word(party_segment, up(at, record_next),
               tail ? 0 : up(at, record_bytes));
      put_word(party_segment, up(at, record_next + 2),
               tail ? 0 : party_segment);
    }
    put_far(data_head, party_segment);
    put_far(data_current, party_segment, up(0, selected * record_bytes));
  }
  [[nodiscard]] unsigned selected() const {
    return word(data(), data_current) / record_bytes;
  }
  [[nodiscard]] std::uint8_t member(unsigned i, std::uint16_t field) const {
    return byte(party_segment, up(i * record_bytes, field));
  }

  /// The grid with the party at (x, y), in script `area` with geometry
  /// block `geo` loaded from disk `disk`.
  void grid(std::uint8_t x, std::uint8_t y, std::uint8_t facing,
            std::uint8_t disk, std::uint8_t area, std::uint8_t geo) const {
    put_byte(data(), data_mode, 4);
    put_byte(data(), data_in_transition, 0);
    put_byte(data(), data_disk, disk);
    put_byte(data(), data_area, area);
    put_byte(data(), data_x, x);
    put_byte(data(), data_y, y);
    put_byte(data(), data_facing, facing);
    put_far(data_record, area_segment);
    put_byte(area_segment, area_geo, geo);
    put_byte(area_segment, area_geo + 1, 0xA5);
    put_byte(area_segment, area_3d, 1);
    // Set from the first overland on, and left set in a town.
    put_byte(area_segment, area_overland, 1);
    put_far(data_map, map_segment);
  }

  [[nodiscard]] scene read() const {
    scene s;
    last = read_scene(*box, s);
    return s;
  }

  [[nodiscard]] std::string json() const {
    scene now{};
    (void)read_scene(*box, now);
    std::string text(scene_json(now, {}) + 1, '\0');
    text.resize(scene_json(now, text));
    return text;
  }

  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
  mutable scene_trouble last{scene_trouble::none};
};

// --- What is available -------------------------------------------------------

TEST(Knights, EachSeamHasPointsOfItsOwn) {
  for (const auto& [id, count] : {
           std::pair<std::string_view, std::size_t>{"automap", 8},
           {"journal", 9},
           {"modern-controls", 32},
           {"message-pause", 7},
           {"story-mode", 5},
           {"font-sans", 1},
           {"font-chisel", 1},
           {"cheat-invulnerable", 1},
           {"cheat-kill-all", 2},
           {"cheat-wound-party", 1},
           {"code-wheel", 2},
       }) {
    const std::span<const seam_point> mine = points_of(id);
    EXPECT_EQ(mine.size(), count) << id;
    for (const seam_point& p : mine) {
      EXPECT_NE(p.run, nullptr) << id;
    }
    const knights_rig r;
    EXPECT_EQ(r.box->seams().enable(id), seam_reason::none) << id;
  }
}

TEST(Knights, TheSeamsItHasNoUseForAreNotAvailable) {
  // The overland is drawn whole, Fix is the game's own, no step waits for
  // its sound, and the titles have music.
  const knights_rig r;
  for (const std::string_view id :
       {"explored", "encamp-fix", "quick-steps", "fanfare"}) {
    EXPECT_NE(r.box->seams().enable(id), seam_reason::none) << id;
  }
}

// --- The question at the tenth save ------------------------------------------

TEST(Knights, TheSavesQuestionIsAskedOnceAndSteppedOverAfter) {
  constexpr std::uint16_t verdict = 0x0543;
  constexpr std::uint16_t asks = 0x3222;
  constexpr std::uint16_t answered = 0x322F;
  constexpr std::uint16_t to_the_question = 0xD111;  // 0x3226 to 0x0337

  const knights_rig r;
  r.on("code-wheel");
  const cpu::registers& regs = r.box->processor().regs();

  // Unanswered, the camp's call is the program's.
  r.put_word(camp.segment, asks + 2, to_the_question);
  r.arrive(camp.segment, asks);
  EXPECT_NE(regs.ip, answered);

  // A wrong word is not an answer.
  r.stand_on(camp.segment, verdict).set_flag(cpu::flag::zf, false);
  r.box->step();
  EXPECT_FALSE(r.box->seams().code_wheel_answered());
  r.stand_on(camp.segment, verdict).set_flag(cpu::flag::zf, true);
  r.box->step();
  EXPECT_TRUE(r.box->seams().code_wheel_answered());

  // From then on the camp goes on as after a right one.
  r.put_byte(camp.segment, answered, 0xF4);
  r.arrive(camp.segment, asks);
  EXPECT_EQ(regs[cpu::sreg::cs], camp.segment);
  EXPECT_GE(regs.ip, answered);

  // A call to anywhere else is left alone.
  r.put_word(camp.segment, asks + 2, to_the_question + 2);
  r.arrive(camp.segment, asks);
  EXPECT_LT(regs.ip, answered);
}

// --- The scene ---------------------------------------------------------------

TEST(Knights, TheSceneSaysWhereThePartyIs) {
  const knights_rig r;
  r.grid(7, 9, east, 1, 36, 36);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.disk, 1U);
  EXPECT_EQ(s.area, 36U);
  EXPECT_EQ(s.x, 7);
  EXPECT_EQ(s.y, 9);
  EXPECT_EQ(s.facing, east);
}

TEST(Knights, AScriptWithNoGridIsNoScene) {
  const knights_rig r;
  r.grid(7, 9, east, 1, 36, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  // The outpost's vault: a menu, with the outpost's grid still in memory.
  r.grid(7, 9, east, 1, 35, 36);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(Knights, APlaceIsNamed) {
  const knights_rig r;
  r.grid(7, 9, east, 1, 36, 36);
  EXPECT_NE(r.json().find(R"("zone":"GARGATH OUTPOST")"), std::string::npos)
      << r.json();
  // The town after its trouble is another script, and the one map.
  r.grid(7, 9, east, 3, 84, 80);
  EXPECT_NE(r.json().find(R"("zone":"CERBERUS")"), std::string::npos)
      << r.json();
  r.grid(7, 9, east, 3, 81, 80);
  EXPECT_NE(r.json().find(R"("zone":"DULCIMER")"), std::string::npos)
      << r.json();
}

TEST(Knights, APlaceOfTheSharedGridIsNamedByItsWalls) {
  // Four of the overland's places are script 83's one grid.
  const knights_rig r;
  r.grid(12, 7, north, 3, 83, 83);
  EXPECT_NE(r.json().find(R"("zone":"AREA 83")"), std::string::npos)
      << "no walls, so every entrance: " << r.json();
  // A solid face on each side of the party's square.
  constexpr std::uint16_t cell = (7 * 16) + 12;
  r.put_byte(map_segment, cell, 0x11);
  r.put_byte(map_segment, 0x100 + cell, 0x11);
  EXPECT_NE(r.json().find(R"("zone":"FATHER OF TREES")"), std::string::npos)
      << r.json();
}

TEST(Knights, ClothIsAWallAndTheCavesDoorsAreBothHalves) {
  // The party's square with a way through on each side: north, east, south
  // and west of the given faces.
  constexpr std::uint16_t data_wall_block = 0xC078;
  constexpr std::uint16_t cell = (7 * 16) + 7;
  constexpr std::uint8_t all_passable = 0x55;
  const knights_rig r;
  const auto faces = [&](std::uint8_t disk, std::uint8_t area,
                         std::uint8_t wall_block, std::uint8_t north_east,
                         std::uint8_t south_west) {
    r.grid(7, 7, north, disk, area, area);
    r.put_word(r.data(), data_wall_block, wall_block);
    r.put_byte(map_segment, cell, north_east);
    r.put_byte(map_segment, 0x100 + cell, south_west);
    r.put_byte(map_segment, 0x300 + cell, all_passable);
    return r.read().view[0].faces;
  };
  using enum scene_face;
  // Kalaman's bazaar: a door, the cloth, an arch, the cloth.
  EXPECT_EQ(faces(1, 32, 2, 0x36, 0x16),
            (std::array{door, wall, opening, wall}));
  // The same face of the same walls anywhere else is a way through.
  EXPECT_EQ(faces(1, 33, 2, 0x36, 0x16),
            (std::array{door, opening, opening, opening}));
  // The mountain cave: a built door, the hill's own, the hill's arch, a gate,
  // whichever of the two wall sets its script has loaded.
  for (const std::uint8_t loaded : {std::uint8_t{3}, std::uint8_t{7}}) {
    EXPECT_EQ(faces(2, 50, loaded, 0x79, 0x38),
              (std::array{door, door, opening, door}));
  }
}

TEST(Knights, TheOverlandIsASquareOfThePicture) {
  const knights_rig r;
  r.grid(7, 9, west, 1, 17, 0);
  r.put_byte(r.data(), data_mode, 3);
  r.put_byte(area_segment, area_3d, 0);
  r.put_byte(area_segment, area_column, 33);
  r.put_byte(area_segment, area_row, 13);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::travel);
  EXPECT_EQ(s.x, 33);
  EXPECT_EQ(s.y, 13);
}

// --- The automap -------------------------------------------------------------

TEST(Knights, TabOpensTheMapAtThePartysBar) {
  constexpr std::uint16_t key_pending = 0x952D;
  constexpr std::uint16_t bar_entry = 0x0F1B;
  constexpr std::uint16_t party_bar_return = 0x02B5;
  const knights_rig r;
  r.on("automap");
  r.lay_party(1, 0);
  r.grid(3, 3, north, 1, 36, 36);
  r.put_word(stack_segment, stack_top, party_bar_return);
  r.put_word(stack_segment, stack_top + 2, adventure.segment);
  r.arrive(menu.segment, bar_entry);
  r.put_word(bda::segment, bda::keyboard_buffer_head, bda::keyboard_buffer);
  r.put_word(bda::segment, bda::keyboard_buffer_tail, bda::keyboard_buffer);
  r.type(ring_tab);
  for (unsigned i = 0; i < 6; ++i) {
    r.arrive(image_load_segment, key_pending);
  }
  EXPECT_TRUE(r.box->automap().panel_on_screen());
  EXPECT_NE(r.box->automap().find(1, 36, 36), nullptr);
}

TEST(Knights, AVisitToTheVaultIsNotAWayOutOfTheOutpost) {
  constexpr std::uint16_t key_pending = 0x952D;
  const knights_rig r;
  r.on("automap");
  r.lay_party(1, 0);
  for (const std::uint8_t area : {std::uint8_t{36}, std::uint8_t{35},  //
                                  std::uint8_t{36}}) {
    r.grid(7, 5, north, 1, area, 36);
    for (unsigned i = 0; i < 6; ++i) {
      r.arrive(image_load_segment, key_pending);
    }
  }
  EXPECT_EQ(r.box->automap().find(1, 35, 36), nullptr);
  const automap_record* outpost = r.box->automap().find(1, 36, 36);
  ASSERT_NE(outpost, nullptr);
  EXPECT_NE(automap_state::marker_at(*outpost, 7, 5), automap_marker::exit);
}

// --- The journal -------------------------------------------------------------

/// The menu-bar routine has cut `bar` into groups, one a capital, for the
/// call that returns to `returns_to`, over a fresh answer table.
void routine_has_cut(const knights_rig& r, std::string_view bar,
                     std::uint16_t returns_to) {
  constexpr std::uint16_t groups_parsed = 0x0FAB;
  constexpr std::uint16_t copy = frame_base - bar_below;
  constexpr std::uint16_t table = frame_base - groups_below;
  r.put_byte(stack_segment, copy, static_cast<std::uint8_t>(bar.size()));
  unsigned groups = 0;
  for (unsigned i = 0; i < bar.size(); ++i) {
    const auto character = static_cast<std::uint8_t>(bar[i]);
    r.put_byte(stack_segment, up(copy, 1 + i), character);
    if (character >= 'A' && character <= 'Z') {
      r.put_byte(r.data(), up(data_answers, 2U * groups),
                 static_cast<std::uint8_t>(groups));
      r.put_byte(r.data(), up(data_answers, (2U * groups) + 1U), character);
      ++groups;
      r.put_byte(stack_segment, up(table, 2U * groups),
                 static_cast<std::uint8_t>(i + 1));
    }
    if (i + 1 == bar.size() || bar[i + 1] == ' ') {
      r.put_byte(stack_segment, up(table, (2U * groups) + 1U),
                 static_cast<std::uint8_t>(i + 1));
    }
  }
  r.put_byte(stack_segment, up(table, 1), static_cast<std::uint8_t>(groups));
  r.put_word(stack_segment, frame_base + 2, returns_to);
  r.put_word(stack_segment, frame_base + 4, adventure.segment);
  r.arrive(menu.segment, groups_parsed);
}

[[nodiscard]] std::string routine_copy(const knights_rig& r) {
  std::string out;
  constexpr std::uint16_t copy = frame_base - bar_below;
  for (unsigned i = 1; i <= r.byte(stack_segment, copy); ++i) {
    out += static_cast<char>(r.byte(stack_segment, up(copy, i)));
  }
  return out;
}

TEST(Knights, ACitationIsTheNumberInTheScriptCommandsFrame) {
  constexpr std::uint16_t citation_call = 0x281D;
  constexpr std::uint16_t citation_number = 0x103;
  const knights_rig r;
  r.on("journal");
  r.put_word(stack_segment, frame_base - citation_number, 25);
  r.arrive(script.segment, citation_call);
  ASSERT_EQ(r.box->journal().seen().size(), 1U);
  EXPECT_EQ(r.box->journal().seen().front().what.number, 25);
  EXPECT_EQ(r.box->journal().reader(), journal_reader_mode::closed);
}

TEST(Knights, NotesTakesAreasPlaceOnThePartysBar) {
  constexpr std::string_view party_bar =
      "Move Area Cast View Encamp Search Look";
  constexpr std::uint16_t party_bar_return = 0x02B5;
  constexpr std::uint16_t move_bar_return = 0x0445;
  const knights_rig r;
  r.on("journal");
  routine_has_cut(r, "Exit", move_bar_return);
  EXPECT_EQ(routine_copy(r), "Exit");
  r.put_byte(r.data(), data_overhead_view, 1);
  routine_has_cut(r, party_bar, party_bar_return);
  EXPECT_EQ(routine_copy(r), party_bar) << "Area is what takes the view down";
  r.put_byte(r.data(), data_overhead_view, 0);
  routine_has_cut(r, party_bar, party_bar_return);
  EXPECT_EQ(routine_copy(r), "Move Notes Cast View Encamp Search Look");
  EXPECT_EQ(r.byte(r.data(), data_answers + 2), 7U);
  EXPECT_EQ(r.byte(r.data(), data_answers + 3), 'N');
  r.put_byte(r.data(), data_out_flag, 0);
  r.arrive(adventure.segment, party_bar_return, 7);
  EXPECT_EQ(r.box->journal().reader(), journal_reader_mode::listing);
}

// --- modern-controls ---------------------------------------------------------

TEST(Knights, HomeAndEndAreUpAndDownAtTheListsAndThePartysBars) {
  const knights_rig r;
  r.on("modern-controls");
  for (const auto& [from, returns_to] :
       {std::pair<module_at, std::uint16_t>{menu, 0x1E4A},  // every list
        {adventure, 0x02B5},                                // the party's bar
        {camp, 0x31BE},
        {camp, 0x1AA5},
        {camp, 0x2222},
        {camp, 0x1E06},
        {runner, 0x1699},
        {vault, 0x0172},
        {view, 0x3095},
        {summary, 0x3493}}) {
    EXPECT_EQ(r.press(ring_home, from, returns_to), ring_up) << returns_to;
    EXPECT_EQ(r.press(ring_end, from, returns_to), ring_down) << returns_to;
  }
  EXPECT_EQ(r.press(ring_home, fight, 0x0E6F), ring_home);
  r.put_byte(stack_segment, frame_base - two_rows_below, 1);
  EXPECT_EQ(r.press(ring_home, runner, 0x1699), ring_home)
      << "Up there is the row above, not a member";
}

TEST(Knights, WalkingHomeAndEndSelectAMemberAndWrap) {
  constexpr std::uint16_t move_bar_return = 0x0445;
  const knights_rig r;
  r.on("modern-controls");
  r.lay_party(4, 3);
  EXPECT_NE(r.press(ring_end, adventure, move_bar_return), ring_end);
  EXPECT_EQ(r.selected(), 0U);
  EXPECT_EQ(r.press(ring_up, adventure, move_bar_return), ring_up) << "a step";
  EXPECT_EQ(r.selected(), 0U);
}

TEST(Knights, TheSaveSlotsBarSelectsAMemberOnlyFromCamp) {
  constexpr std::uint16_t slot_bar_return = 0x2834;
  const knights_rig r;
  r.on("modern-controls");
  r.lay_party(4, 1);
  EXPECT_EQ(r.press(ring_down, slots, slot_bar_return), ring_down);
  r.put_byte(r.data(), data_mode, 2);
  EXPECT_NE(r.press(ring_down, slots, slot_bar_return), ring_down);
  EXPECT_EQ(r.selected(), 2U);
}

TEST(Knights, ADigitAtThePickerSelectsThatMember) {
  const knights_rig r;
  r.on("modern-controls");
  r.lay_party(4, 1);
  EXPECT_EQ(r.press(ring_3, view, 0x3095), ring_up);
  EXPECT_EQ(r.selected(), 3U) << "the Up it reads steps back to the third";
}

TEST(Knights, ThePartyMenusListIsNumberedOverAHeadingOfItsOwn) {
  // The drawer prints its heading from the data segment, so its frame has
  // no copy to recognize: the call that prints it is enough.
  constexpr std::uint16_t heading_printed = 0x081C;
  constexpr std::uint16_t row_cleared = 0x0855;
  constexpr std::uint16_t column_below = 5;
  constexpr std::uint16_t row_below = 6;
  constexpr std::uint16_t member_below = 4;
  const knights_rig r;
  r.lay_party(4, 0);
  const auto stand_in_the_drawer = [&](std::uint8_t row) {
    r.put_byte(stack_segment, frame_base - column_below, 1);
    r.put_byte(stack_segment, frame_base - row_below, row);
    r.put_word(stack_segment, frame_base - member_below, 0);
    r.put_word(stack_segment, frame_base - member_below + 2, party_segment);
  };
  r.on("modern-controls");
  stand_in_the_drawer(4);
  r.arrive(summary.segment, row_cleared);
  EXPECT_EQ(r.byte(stack_segment, frame_base - column_below), 1)
      << "a list drawn before the seam came on is the program's";
  stand_in_the_drawer(2);
  r.arrive(summary.segment, heading_printed);
  stand_in_the_drawer(4);
  r.arrive(summary.segment, row_cleared);
  EXPECT_EQ(r.byte(stack_segment, frame_base - column_below), 3)
      << "the name two columns over, for the number";
}

TEST(Knights, EscapeIsNoAtAYesNoQuestionAndNowhereElse) {
  const knights_rig r;
  r.on("modern-controls");
  EXPECT_EQ(r.press(ring_escape, menu, 0x2085), ring_no);
  EXPECT_EQ(r.press(ring_escape, camp, 0x31BE), ring_escape);
}

/// The blitter's EGA row write (`out dx, ax` with the row in AH) inside a
/// glyph of a list row the string routine draws in `colour`.
[[nodiscard]] std::uint8_t row_written(const knights_rig& r,
                                       std::uint8_t colour) {
  constexpr std::uint16_t row_write = 0x5C7E;
  constexpr std::uint16_t string_glyph_return = 0x5222;
  constexpr std::uint16_t list_row_return = 0x17A5;
  constexpr std::uint16_t blitter = 0x1100;
  constexpr std::uint16_t drawer = 0x1180;
  r.put_word(stack_segment, frame_base, blitter);
  r.put_word(stack_segment, blitter, drawer);
  r.put_word(stack_segment, blitter + 2, string_glyph_return);
  r.put_word(stack_segment, blitter + 4, image_load_segment);
  r.put_word(stack_segment, blitter + 6 + 8, colour);
  r.put_word(stack_segment, blitter + 6 + 6, 0);
  r.put_word(stack_segment, blitter + 6 + 0x0A, 5);
  r.put_word(stack_segment, blitter + 6 + 0x0C, 10);
  r.put_word(stack_segment, drawer + 2, list_row_return);
  r.put_word(stack_segment, drawer + 4, menu.segment);
  r.put_word(stack_segment, drawer + 0x0C, colour);
  cpu::registers& regs = r.stand_on(image_load_segment, row_write);
  regs.set(cpu::reg8::ah, 0x3C);
  r.box->step();
  return r.box->processor().regs().get(cpu::reg8::ah);
}

TEST(Knights, AListsSelectedRowIsWrittenAsABlock) {
  const knights_rig r;
  r.put_byte(r.data(), 0xC148, 0x0A);
  r.put_byte(r.data(), 0xC14A, 0x0F);
  EXPECT_EQ(row_written(r, 0x0F), 0x3C) << "off";
  r.on("modern-controls");
  EXPECT_EQ(row_written(r, 0x0F), 0xC3);
  EXPECT_EQ(row_written(r, 0x0A), 0x3C) << "not the selected row";
}

TEST(Knights, ABlockHasItsMarginOnTheEgaPath) {
  // The string routine has a loop for each adapter, each with a step to the
  // next cell of its own; this is the EGA's.
  constexpr std::uint16_t cell_drawn = 0x510E;
  constexpr std::uint16_t blitter = 0x1100;
  constexpr std::uint16_t bytes_per_line = 40;
  constexpr unsigned top_line = 5 * 8;  // the block is the cell at 5, 10
  const knights_rig r;
  for (unsigned line = 0; line < 8; ++line) {
    r.box->processor().write_byte(
        0xA000, up(10, (top_line + line) * bytes_per_line), 0xFF);
  }
  r.put_byte(r.data(), 0xC148, 0x0A);
  r.put_byte(r.data(), 0xC14A, 0x0F);
  r.on("modern-controls");
  static_cast<void>(row_written(r, 0x0F));
  cpu::registers& regs = r.stand_on(image_load_segment, cell_drawn);
  regs[cpu::reg16::bp] = blitter;
  r.box->step();
  EXPECT_EQ(r.box->margins().block(0, 5, 10), 0x0F);
  EXPECT_NE(r.video->plane_byte(0, up(10, (top_line - 1U) * bytes_per_line)), 0)
      << "the line above it";
}

TEST(Knights, TheLineEditorSaysWhenItIsReading) {
  constexpr std::uint16_t editor_entry = 0x556D;
  constexpr std::uint16_t editor_return = 0x5714;
  const knights_rig r;
  EXPECT_EQ(text_entry_now(*r.box), text_entry::unknown);
  r.on("modern-controls");
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
  r.arrive(image_load_segment, editor_entry);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::reading);
  r.arrive(image_load_segment, editor_return);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
}

// --- message-pause -----------------------------------------------------------

/// AX after the `push ax` of a wait at `segment:offset`, called from
/// `return_segment:return_offset`.
[[nodiscard]] std::uint16_t waits(const knights_rig& r, std::uint16_t segment,
                                  std::uint16_t offset, std::uint16_t ax,
                                  std::uint16_t return_offset = 0x0100) {
  r.put_word(stack_segment, stack_top + 2, return_offset);
  r.put_word(stack_segment, stack_top + 4, script.segment);
  cpu::registers& regs = r.stand_on(segment, offset);
  regs[cpu::reg16::bp] = stack_top;
  regs[cpu::reg16::ax] = ax;
  r.box->step();
  return r.box->processor().regs()[cpu::reg16::ax];
}

void prints_a_line(const knights_rig& r) {
  constexpr std::uint16_t print_clear_call = 0x0B8B;
  r.put_byte(r.data(), data_print_line, 1);
  r.put_byte(r.data(), data_print_line + 1, 'A');
  r.arrive(script.segment, print_clear_call);
}

TEST(Knights, AMessagesPauseIsLengthenedAndAnAnimationsIsNot) {
  constexpr std::uint16_t pause_push = 0x59A3;
  constexpr std::uint16_t animation_return = 0x237A;
  constexpr std::uint16_t speed_four = 400;
  const knights_rig r;
  r.put_far(data_state, state_segment);
  EXPECT_EQ(waits(r, image_load_segment, pause_push, speed_four), speed_four);
  r.on("message-pause");
  EXPECT_EQ(waits(r, image_load_segment, pause_push, speed_four), 1500U);
  EXPECT_EQ(
      waits(r, image_load_segment, pause_push, speed_four, animation_return),
      speed_four);
}

TEST(Knights, TheScriptsWaitIsRaisedOnceForAPrintedLineAndNotAnApproach) {
  constexpr std::uint16_t script_push = 0x1C9A;
  constexpr std::uint16_t script_delay = 600;
  constexpr std::uint16_t approach = 0x2C1;
  const knights_rig r;
  r.put_far(data_state, state_segment);
  r.on("message-pause");
  EXPECT_EQ(waits(r, script.segment, script_push, script_delay), script_delay);
  prints_a_line(r);
  EXPECT_EQ(waits(r, script.segment, script_push, script_delay), 1500U);
  EXPECT_EQ(waits(r, script.segment, script_push, script_delay), script_delay);
  prints_a_line(r);
  r.put_byte(state_segment, approach, 2);
  EXPECT_EQ(waits(r, script.segment, script_push, script_delay), script_delay);
}

// --- The faces ---------------------------------------------------------------

TEST(Knights, ALettersRowIsTheFacesOwn) {
  constexpr std::uint16_t row_copied = 0x5C7C;
  constexpr std::uint16_t blitter = 0x1100;
  constexpr unsigned index = 'H' % 64U;
  constexpr unsigned row = 3;
  constexpr std::uint8_t program_row = 0x81;
  const knights_rig r;
  r.on("font-chisel");
  r.put_far(data_font, font_segment);
  r.put_byte(font_segment, (index * 8U) + row, program_row);
  for (unsigned i = 0; i < 8; ++i) {
    r.put_byte(r.data(), up(data_glyph, i),
               r.byte(font_segment, up(index * 8U, i)));
  }
  r.put_word(stack_segment, frame_base, blitter);
  r.put_byte(stack_segment, frame_base + 4, index);
  cpu::registers& regs = r.stand_on(image_load_segment, row_copied);
  regs[cpu::reg16::bx] = row;
  regs.set(cpu::reg8::ah, program_row);
  r.box->step();
  EXPECT_EQ(r.box->processor().regs().get(cpu::reg8::ah),
            text_face::row(text_face::face::chisel, index, row));
}

// --- The cheats --------------------------------------------------------------

TEST(Knights, InvulnerableZeroesAPartyMembersDamage) {
  constexpr std::uint16_t damage_entry = 0x0DA1;
  const knights_rig r;
  r.on("cheat-invulnerable");
  r.lay_party(1, 0);
  for (const auto& [side, left] :
       {std::pair<std::uint8_t, std::uint16_t>{0, 0}, {1, 12}}) {
    r.put_byte(party_segment, record_side, side);
    // The far return, the damage, then the target's far pointer.
    r.put_word(stack_segment, stack_top + 4, 12);
    r.put_word(stack_segment, stack_top + 6, 0);
    r.put_word(stack_segment, stack_top + 8, party_segment);
    r.arrive(image_load_segment, damage_entry);
    EXPECT_EQ(r.word(stack_segment, stack_top + 4), left) << unsigned{side};
  }
}

TEST(Knights, KillAllDownsTheEnemiesAtTheEndCheck) {
  constexpr std::uint16_t end_check = 0x0ED0;
  constexpr std::uint16_t scratch = 0x0F00;
  const knights_rig r;
  r.on("cheat-kill-all");
  ASSERT_EQ(r.box->seams().pull("cheat-kill-all", r.box->time()),
            seam_reason::none);
  r.lay_party(2, 0);
  r.put_byte(r.data(), data_mode, 5);
  r.put_byte(party_segment, record_bytes + record_side, 1);
  r.put_word(party_segment, record_bytes + record_scratch, scratch);
  r.put_word(party_segment, record_bytes + record_scratch + 2, party_segment);
  r.put_byte(r.data(), data_side_counts, 1);
  r.put_byte(r.data(), data_side_counts + 1, 1);
  r.arrive(fight.segment, end_check);
  EXPECT_EQ(r.member(1, record_hp), 0U);
  EXPECT_EQ(r.member(1, record_held), 0U);
  EXPECT_EQ(r.member(0, record_hp), 30U);
  EXPECT_EQ(r.byte(r.data(), data_side_counts + 1), 0U);
}

TEST(Knights, WoundPartyLeavesThePartyOnOneAtCamp) {
  const knights_rig r;
  r.on("cheat-wound-party");
  ASSERT_EQ(r.box->seams().pull("cheat-wound-party", r.box->time()),
            seam_reason::none);
  r.lay_party(2, 0);
  r.put_byte(r.data(), data_mode, 2);
  r.arrive(0x2000, 0);
  EXPECT_EQ(r.member(0, record_hp), 1U);
  EXPECT_EQ(r.member(1, record_hp), 1U);
}

}  // namespace
}  // namespace amberfolio::machine
