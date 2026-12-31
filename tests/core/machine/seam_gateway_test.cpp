// SPDX-License-Identifier: AGPL-3.0-only
//
// Every seam and read on Gateway to the Savage Frontier, over one rig: the
// points each has, and what its handler leaves at the ones this program's
// facts decide. Each test stands the processor on a point (a HLT there, so
// the step is the arrival and nothing else). The lettering and the message
// pause are in their own suites, which take a program's facts as a row.
//
// The offsets are restated rather than read out of the seams, as in the
// other seam suites. **Every byte here is this file's own** (PLAN.md §6).

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>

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
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::string_view gateway_fingerprint =
    "0222834b801d9bae16b50ede0b1e738be5aa4803440980915081a1e5cfca5c00";

/// An overlay's load-segment word, and where this test puts the overlay.
struct module_at {
  std::uint16_t word;
  std::uint16_t segment;
};
constexpr module_at adventure{.word = 0xA40, .segment = 0x6400};
constexpr module_at summary{.word = 0xFF0, .segment = 0x6F00};
constexpr module_at menu{.word = 0x1170, .segment = 0x7300};
constexpr module_at frames{.word = 0x1410, .segment = 0x7600};
constexpr module_at text{.word = 0x1580, .segment = 0x7700};
constexpr module_at keys{.word = 0x16E0, .segment = 0x7900};

/// Calls of the menu-bar routine, each by the far return it leaves.
struct bar_call_site {
  module_at module;
  std::uint16_t offset;
};
constexpr bar_call_site party_bar{.module = adventure, .offset = 0x0984};
constexpr bar_call_site overland_bar{.module = adventure, .offset = 0x09C6};

/// The points in overlays that other games have in the resident image.
constexpr std::uint16_t key_pending = 0x05B4;
constexpr std::uint16_t region_clear = 0x0BD4;
constexpr std::uint16_t text_clear = 0x100A;
constexpr std::uint16_t screen_clear = 0x0C06;
constexpr std::uint16_t message_box = 0x0717;

/// Overlays' points.
constexpr std::uint16_t bar_entry = 0x1206;
constexpr std::uint16_t bar_cut = 0x12AD;
constexpr std::uint16_t roster_drawn = 0x0A1F;
constexpr std::uint16_t roster_row_drawn = 0x0D74;

/// The data segment.
constexpr std::uint16_t dgroup_paragraphs = 0x4C7;
constexpr std::uint16_t data_mode = 0x5D8A;
constexpr std::uint16_t data_in_transition = 0xA246;
constexpr std::uint16_t data_disk = 0x6B4E;
constexpr std::uint16_t data_area = 0x9E86;
constexpr std::uint16_t data_x = 0x8500;
constexpr std::uint16_t data_y = 0x8501;
constexpr std::uint16_t data_facing = 0x8502;
constexpr std::uint16_t data_wall_set = 0x8502;
constexpr std::uint16_t data_map = 0x84F6;
constexpr std::uint16_t data_record = 0x5D68;
constexpr std::uint16_t data_overhead_view = 0x84FE;
constexpr std::uint16_t data_shape_tiles = 0x84EE;
constexpr std::uint16_t data_first_slots = 0x1500;
constexpr std::uint16_t data_shape_columns = 0x150A;
constexpr std::uint16_t data_shape_rows = 0x1514;
constexpr std::uint16_t data_tile_banks = 0x7870;
constexpr std::uint16_t data_large_sets = 0x84F2;
constexpr std::uint16_t area_geo = 0x18A;
constexpr std::uint16_t area_3d = 0x1CC;

constexpr std::uint16_t record_segment = 0x4000;
constexpr std::uint16_t map_segment = 0x4100;
constexpr std::uint16_t tile_segment = 0x4200;
constexpr std::uint16_t shape_segment = 0x4300;
constexpr std::uint16_t string_segment = 0x4400;
constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t frame_base = 0x0600;
constexpr std::uint16_t stack_top = 0x0300;

constexpr std::uint16_t ring_first = 0x1E;
constexpr std::uint16_t ring_tab = 0x0F09;

[[nodiscard]] sha256_digest gateway_digest() {
  sha256_digest digest;
  EXPECT_TRUE(parse_digest(gateway_fingerprint, digest));
  return digest;
}

[[nodiscard]] constexpr std::uint16_t up(std::uint16_t offset, unsigned by) {
  return static_cast<std::uint16_t>(offset + by);
}

struct gateway_rig {
  gateway_rig() : box(std::make_unique<machine>(memory_layout::pc)) {
    video = std::make_unique<ega>(*box);
    box->attach(*video);
    put_byte(bda::segment, bda::video_mode, 0x13);
    box->seams().loaded(gateway_digest(), image_load_segment);
    for (const module_at& m : {adventure, summary, menu, frames, text, keys}) {
      put_word(image_load_segment, m.word, m.segment);
    }
    put_word(bda::segment, bda::keyboard_buffer_head, ring_first);
    put_word(bda::segment, bda::keyboard_buffer_tail, ring_first);
  }

  void enable(std::string_view id) const {
    ASSERT_EQ(box->seams().enable(id), seam_reason::none) << id;
  }
  [[nodiscard]] std::span<const seam_point> points(std::string_view id) const {
    const seam_definition* found = box->seams().find(id);
    EXPECT_NE(found, nullptr) << id;
    return points_on(*found, gateway_digest());
  }

  [[nodiscard]] static std::uint16_t dgroup() noexcept {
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
  void put_far(std::uint16_t at, std::uint16_t segment,
               std::uint16_t offset = 0) const {
    put_word(dgroup(), at, offset);
    put_word(dgroup(), up(at, 2), segment);
  }
  void data(std::uint16_t offset, std::uint8_t value) const {
    put_byte(dgroup(), offset, value);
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

  /// Stand on a HLT at `segment:offset`, the frame at `bp`.
  void stand_on(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t bp = frame_base) const {
    put_byte(segment, offset, 0xF4);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = dgroup();
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = stack_top;
    r[cpu::reg16::bp] = bp;
  }
  void step_on(std::uint16_t segment, std::uint16_t offset,
               std::uint16_t bp = frame_base) const {
    stand_on(segment, offset, bp);
    box->step();
  }

  /// A party on (x, y) in `area` of disk `disk`, on geometry block `geo`.
  void grid(std::uint8_t disk, std::uint8_t area, std::uint8_t geo,
            std::uint8_t x, std::uint8_t y, std::uint8_t facing) const {
    data(data_mode, 3);
    data(data_disk, disk);
    data(data_area, area);
    data(data_x, x);
    data(data_y, y);
    data(data_facing, facing);
    put_far(data_record, record_segment);
    put_word(record_segment, area_geo, geo);
    put_word(record_segment, area_3d, 1);
    put_far(data_map, map_segment);
    for (std::uint16_t slot = 1; slot <= 3; ++slot) {
      put_word(dgroup(), up(data_wall_set, slot * 4U), 0xFFFF);
    }
  }
  [[nodiscard]] scene read() const {
    scene out{};
    trouble = read_scene(*box, out);
    return out;
  }

  [[nodiscard]] std::string json() const {
    scene now{};
    (void)read_scene(*box, now);
    std::string out(scene_json(now, {}) + 1, '\0');
    out.resize(scene_json(now, out));
    return out;
  }

  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
  mutable scene_trouble trouble{scene_trouble::none};
};

// --- What is available -------------------------------------------------------

TEST(GatewaySeams, AreTheOnesWithPointsOfTheirOwn) {
  const gateway_rig r;
  for (const auto& [id, count] :
       {std::pair<std::string_view, std::size_t>{"automap", 7},
        {"journal", 10}}) {
    const seam_definition* found = r.box->seams().find(id);
    ASSERT_NE(found, nullptr) << id;
    const std::span<const seam_point> mine =
        points_on(*found, gateway_digest());
    EXPECT_EQ(mine.size(), count) << id;
    EXPECT_NE(mine.data(), found->points.data()) << id;
    for (const seam_point& p : mine) {
      EXPECT_NE(p.run, nullptr) << id;
    }
    EXPECT_EQ(r.box->seams().enable(id), seam_reason::none) << id;
    EXPECT_EQ(r.box->seams().disable(id), seam_reason::none) << id;
  }
}

// --- The journal -------------------------------------------------------------

/// A line printed into the message box: `begins` is the flag's low byte,
/// and the high byte is what the caller's AH held.
void print(const gateway_rig& r, std::string_view what, bool begins) {
  constexpr std::uint16_t where = 0x0100;
  r.put_word(stack_segment, stack_top + 4, where);
  r.put_word(stack_segment, stack_top + 6, string_segment);
  r.put_word(stack_segment, stack_top + 8, begins ? 0xFF01 : 0xFF00);
  r.put_byte(string_segment, where, static_cast<std::uint8_t>(what.size()));
  for (std::size_t i = 0; i < what.size(); ++i) {
    r.put_byte(string_segment, static_cast<std::uint16_t>(where + 1 + i),
               static_cast<std::uint8_t>(what[i]));
  }
  r.step_on(text.segment, message_box);
}

TEST(GatewayJournal, AnEntryIsLoggedInEveryShapeItIsPrintedIn) {
  const gateway_rig r;
  r.enable("journal");
  print(r, "WRITTEN DOWN AS JOURNAL ENTRY #5.", true);
  print(r, "PUT AWAY AS ENTRY # 40.", true);
  // The section's name and the number's in two prints, and the number by
  // itself.
  print(r, "PUT AWAY AS JOURNAL ", true);
  print(r, "ENTRY #32.", false);
  print(r, "A DRAWING, AS ENTRY #", true);
  print(r, "58", false);
  const auto seen = r.box->journal().seen();
  ASSERT_EQ(seen.size(), 4U) << "the newest first";
  constexpr std::array<std::uint16_t, 4> numbers{58, 32, 40, 5};
  for (std::size_t i = 0; i < numbers.size(); ++i) {
    EXPECT_EQ(seen[i].what.kind, journal_kind::entry) << i;
    EXPECT_EQ(seen[i].what.number, numbers[i]) << i;
  }
}

/// `bar` cut into groups in the routine's frame, for the call that returns
/// to `from`.
void cut_the_bar(const gateway_rig& r, std::string_view bar,
                 const bar_call_site& from) {
  constexpr std::uint16_t copy = frame_base - 0x7C;
  constexpr std::uint16_t table = frame_base - 0xB2;
  r.put_byte(stack_segment, copy, static_cast<std::uint8_t>(bar.size()));
  std::uint8_t groups = 0;
  for (std::size_t i = 0; i < bar.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(copy + 1 + i),
               static_cast<std::uint8_t>(bar[i]));
    if (i == 0 || bar[i - 1] == ' ') {
      ++groups;
      r.put_byte(stack_segment, up(table, 2U * groups),
                 static_cast<std::uint8_t>(i + 1));
    }
    r.put_byte(stack_segment, up(table, (2U * groups) + 1U),
               static_cast<std::uint8_t>(bar[i] == ' ' ? i : i + 1));
  }
  r.put_byte(stack_segment, table + 1, groups);
  r.put_word(stack_segment, frame_base + 2, from.offset);
  r.put_word(stack_segment, frame_base + 4, from.module.segment);
  r.step_on(menu.segment, bar_cut);
}

/// The routine's bar after the point, its groups parted by a stroke, read
/// off its table.
[[nodiscard]] std::string bar_copy(const gateway_rig& r) {
  constexpr std::uint16_t copy = frame_base - 0x7C;
  constexpr std::uint16_t table = frame_base - 0xB2;
  std::string out;
  for (unsigned group = 1; group <= r.byte(stack_segment, table + 1); ++group) {
    out += group == 1 ? "" : "|";
    for (unsigned i = r.byte(stack_segment, up(table, 2U * group));
         i <= r.byte(stack_segment, up(table, (2U * group) + 1U)); ++i) {
      out += static_cast<char>(r.byte(stack_segment, up(copy, i)));
    }
  }
  return out;
}

TEST(GatewayJournal, NotesTakesAreasPlaceAndOpensTheLog) {
  constexpr std::string_view bar = "Move Area Cast View Encamp Search Look";
  const gateway_rig r;
  r.enable("journal");
  cut_the_bar(r, bar, party_bar);
  EXPECT_EQ(bar_copy(r), "Move|Notes|Cast|View|Encamp|Search|Look");
  EXPECT_EQ(r.byte(stack_segment, frame_base - 0x7C), bar.size() + 1U);
  r.stand_on(adventure.segment, party_bar.offset);
  r.put_byte(stack_segment, frame_base - 4, 0);
  r.box->processor().regs().set(cpu::reg8::al, 'N');
  r.box->step();
  EXPECT_EQ(r.box->journal().reader(), journal_reader_mode::listing);
}

TEST(GatewayJournal, OnTheOverlandNotesIsASeventhWord) {
  // The overland's bar has no overhead view to give up its place.
  const gateway_rig r;
  r.enable("journal");
  cut_the_bar(r, "Move Cast View Encamp Search Look", overland_bar);
  EXPECT_EQ(bar_copy(r), "Move|Cast|View|Encamp|Search|Look|Notes");
  EXPECT_EQ(r.byte(stack_segment, frame_base - 0x7C), 39U);
  r.stand_on(adventure.segment, overland_bar.offset);
  r.put_byte(stack_segment, frame_base - 4, 0);
  r.box->processor().regs().set(cpu::reg8::al, 'N');
  r.box->step();
  EXPECT_EQ(r.box->journal().reader(), journal_reader_mode::listing);
}

TEST(GatewayJournal, WithTheOverheadViewUpTheBarIsThePrograms) {
  const gateway_rig r;
  r.enable("journal");
  r.data(data_overhead_view, 1);
  cut_the_bar(r, "Move Area Cast View Encamp Search Look", party_bar);
  EXPECT_EQ(bar_copy(r), "Move|Area|Cast|View|Encamp|Search|Look");
}

// --- The automap -------------------------------------------------------------

/// The bar routine's entry, called from `from`.
void put_up_the_bar(const gateway_rig& r, const bar_call_site& from) {
  r.put_word(stack_segment, stack_top, from.offset);
  r.put_word(stack_segment, stack_top + 2, from.module.segment);
  r.step_on(menu.segment, bar_entry);
}

void poll(const gateway_rig& r, unsigned times) {
  for (unsigned i = 0; i < times; ++i) {
    r.step_on(keys.segment, key_pending);
  }
}

void press_tab(const gateway_rig& r) {
  r.put_word(bda::segment, bda::keyboard_buffer_head, ring_first);
  r.put_word(bda::segment, ring_first, ring_tab);
  r.put_word(bda::segment, bda::keyboard_buffer_tail, ring_first + 2);
}

TEST(GatewayAutomap, EveryPointIsInAnOverlay) {
  const gateway_rig r;
  const std::span<const seam_point> mine = r.points("automap");
  const std::array<std::uint16_t, 7> offsets{
      key_pending,  region_clear,     text_clear, screen_clear,
      roster_drawn, roster_row_drawn, bar_entry};
  ASSERT_EQ(mine.size(), offsets.size());
  for (std::size_t i = 0; i < offsets.size(); ++i) {
    EXPECT_EQ(mine[i].offset, offsets[i]) << i;
    EXPECT_FALSE(mine[i].module.is_resident_image()) << i;
  }
}

TEST(GatewayAutomap, TabPutsUpThePanelAtThePartysBar) {
  const gateway_rig r;
  r.enable("automap");
  r.grid(2, 1, 1, 1, 10, 0);
  put_up_the_bar(r, party_bar);
  EXPECT_TRUE(r.box->automap().at_command_bar());
  press_tab(r);
  poll(r, 6);
  EXPECT_TRUE(r.box->automap().panel_on_screen());
  const automap_record* map = r.box->automap().find(2, 1, 1);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 1, 10));
}

TEST(GatewayAutomap, TheOverlandHasNoPanelAndEndsTheMap) {
  // The overland is a grid in the same mode: only the area record's 3D word
  // says that its squares are ground.
  const gateway_rig r;
  r.enable("automap");
  r.grid(2, 1, 1, 0, 8, 6);
  put_up_the_bar(r, party_bar);
  poll(r, 6);
  r.grid(6, 21, 22, 4, 12, 6);
  r.put_word(record_segment, area_3d, 0);
  put_up_the_bar(r, party_bar);
  press_tab(r);
  poll(r, 6);
  EXPECT_FALSE(r.box->automap().panel_on_screen());
  EXPECT_EQ(r.box->automap().find(6, 21, 22), nullptr);
  const automap_record* left = r.box->automap().find(2, 1, 1);
  ASSERT_NE(left, nullptr);
  ASSERT_EQ(left->marker_count, 1U);
  EXPECT_EQ(left->marker_kind[0], automap_marker::exit);
}

TEST(GatewayAutomap, AWallIsTheColourOfItsOwnSet) {
  // One shape of one tile. The set is a bank of its own: its codes start
  // where the shared tiles end, sixteen of its colours are its own, and the
  // colour it is seen through at is none.
  const gateway_rig r;
  r.enable("automap");
  r.grid(2, 1, 1, 5, 5, 0);
  r.put_far(data_shape_tiles, shape_segment);
  r.data(data_first_slots, 0);
  r.data(data_shape_columns, 1);
  r.data(data_shape_rows, 1);
  r.put_byte(shape_segment, 0, 0x2F);
  r.data(data_large_sets + 0, 1);
  r.put_far(data_tile_banks + 4, tile_segment);
  r.put_word(tile_segment, 0x21, 64);
  // Colour 9 of the set, the high halves of the second three bytes: green.
  r.put_byte(tile_segment, 0x09 + 4, 0xA0);
  for (std::uint16_t pixel = 0; pixel < 64; ++pixel) {
    const std::uint8_t index = pixel < 40 ? 13 : 16 + 9;
    r.put_byte(tile_segment, up(0x2C + 64, pixel), index);
  }
  // A wall ahead of the party.
  r.put_byte(map_segment, (5U * 16U) + 5U, 0x10);
  put_up_the_bar(r, party_bar);
  press_tab(r);
  poll(r, 6);
  ASSERT_TRUE(r.box->automap().panel_on_screen());
  constexpr std::size_t top = std::size_t{5U} * automap_cell_pixels;
  EXPECT_EQ(r.box->automap().pixels()[(top * automap_panel_width) + top + 3U],
            2U);
}

// --- The scene ---------------------------------------------------------------

TEST(GatewayScene, SaysWhereThePartyIsAndNamesThePlace) {
  const gateway_rig r;
  r.grid(2, 1, 1, 1, 10, 0);
  const scene s = r.read();
  ASSERT_EQ(r.trouble, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.x, 1U);
  EXPECT_EQ(s.y, 10U);
  EXPECT_NE(r.json().find(R"("zone":"YARTAR")"), std::string::npos);
  r.data(data_in_transition, 1);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(GatewayScene, TheOverlandIsASquareOfASheet) {
  const gateway_rig r;
  r.grid(6, 21, 22, 4, 12, 6);
  r.put_word(record_segment, area_3d, 0);
  const scene s = r.read();
  ASSERT_EQ(r.trouble, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::travel);
  EXPECT_EQ(s.x, 4U);
  EXPECT_EQ(s.y, 12U);
  EXPECT_NE(r.json().find(R"("zone":"FRONTIER, WEST")"), std::string::npos);
  EXPECT_NE(r.json().find(R"("facing":"west")"), std::string::npos);
}

TEST(GatewayScene, AWallSetSaysWhichOfItsFacesAreDoors) {
  const gateway_rig r;
  constexpr unsigned cell = (3U * 16U) + 3U;
  for (const auto& [face, said] :
       {std::pair<std::uint8_t, std::string_view>{1, "door"}, {2, "opening"}}) {
    r.grid(2, 1, 1, 3, 3, 0);
    r.put_word(gateway_rig::dgroup(), data_wall_set + 4, 3);
    r.put_byte(map_segment, cell, static_cast<std::uint8_t>(face << 4U));
    r.put_byte(map_segment, 0x300 + cell, 1);
    const std::string json = r.json();
    EXPECT_NE(json.find(R"("ahead":")" + std::string(said) + '"'),
              std::string::npos)
        << json;
  }
}

}  // namespace
}  // namespace amberfolio::machine
