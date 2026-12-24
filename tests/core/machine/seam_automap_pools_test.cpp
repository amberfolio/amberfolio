// SPDX-License-Identifier: AGPL-3.0-only
//
// The automap on Pools of Darkness: its points, the area record of byte
// fields, the panel written a byte a pixel, a wall's colour out of tiles
// that are a byte a pixel, the doors of a WALLDEF block that fills every
// slot, a place whose script goes on in another, and the keys the panel
// leaves the journal's reader. The mechanism, not any program.
//
// The offsets are restated rather than read out of the seam, as in the
// other automap suites. **Every byte here is this file's own**
// (PLAN.md §6).

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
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
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::string_view pools_fingerprint =
    "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69";
constexpr std::uint16_t dgroup_paragraphs = 0x9E7;

/// The points: the keyboard, the two region clears and the screen clear in
/// the resident image; the roster's two returns in overlay 25; the bar
/// routine's own entry in overlay 28.
constexpr std::uint16_t key_pending = 0x770B;
constexpr std::uint16_t key_read = 0x771D;
constexpr std::uint16_t region_clear = 0x1637;
constexpr std::uint16_t text_clear = 0x56F7;
constexpr std::uint16_t screen_clear = 0x5417;
constexpr std::uint16_t roster_drawn = 0x0984;
constexpr std::uint16_t roster_row_drawn = 0x0B1C;
constexpr std::uint16_t bar_entry = 0x1009;

constexpr std::uint16_t word_adventure = 0x690;
constexpr std::uint16_t word_summary = 0xED0;
constexpr std::uint16_t adventure_segment = 0x6E00;
constexpr std::uint16_t summary_segment = 0x7400;
constexpr std::uint16_t menu_segment = 0x7900;
constexpr std::uint16_t party_bar_return = 0x0269;
constexpr std::uint16_t move_bar_return = 0x03D0;
constexpr std::uint16_t yes_no_return = 0x2292;

/// The data segment.
constexpr std::uint16_t data_game_mode = 0x880C;
constexpr std::uint16_t data_in_transition = 0x7DE7;
constexpr std::uint16_t data_area_record = 0x87F8;
constexpr std::uint16_t record_geometry_block = 0x12;
constexpr std::uint16_t data_area_id = 0xC580;
constexpr std::uint16_t data_party_x = 0xA9F3;
constexpr std::uint16_t data_party_y = 0xA9F4;
constexpr std::uint16_t data_party_facing = 0xA9F5;
constexpr std::uint16_t data_wall_block = 0xA9F8;
constexpr std::uint16_t data_map_pointer = 0xA9EA;
constexpr std::uint16_t data_ground_colour = 0xA9F1;
constexpr std::uint16_t data_key_pushback = 0xFB87;
constexpr std::uint16_t data_current_member = 0x9CEE;
constexpr std::uint16_t data_shape_tiles = 0xA9E6;
constexpr std::uint16_t data_shape_first_slot = 0x0D64;
constexpr std::uint16_t data_shape_columns = 0x0D6E;
constexpr std::uint16_t data_shape_rows = 0x0D78;
constexpr std::uint16_t data_tiles = 0x9DA8;
constexpr std::uint16_t data_colours = 0xD21E;
constexpr std::uint8_t mode_overland = 3;
constexpr std::uint8_t mode_adventure = 4;

constexpr std::uint16_t record_segment = 0x4000;
constexpr std::uint16_t map_segment = 0x5000;
constexpr std::uint16_t tile_segment = 0x5800;
constexpr std::uint16_t shape_segment = 0x6400;
constexpr std::uint16_t member_segment = 0x9000;

constexpr std::uint16_t key_tab = 0x0F09;
constexpr std::uint16_t key_down = 0x5000;

[[nodiscard]] sha256_digest pools_digest() {
  sha256_digest digest;
  EXPECT_TRUE(parse_digest(pools_fingerprint, digest));
  return digest;
}

[[nodiscard]] constexpr std::uint16_t up(std::uint16_t offset, unsigned by) {
  return static_cast<std::uint16_t>(offset + by);
}

/// What the game's setup chose: how it is sold, or the older card.
enum class adapter : std::uint8_t { vga, ega };

struct pools_rig {
  explicit pools_rig(adapter card = adapter::vga)
      : box(std::make_unique<machine>(memory_layout::pc)) {
    video = std::make_unique<ega>(*box);
    box->attach(*video);
    box->write_port8(ega::sequencer_index_port, 2);
    box->write_port8(ega::sequencer_data_port, 0x0F);
    if (card == adapter::vga) {
      // The 256-colour mode's screen: a byte an address, every plane
      // written.
      box->write_port8(ega::sequencer_index_port, 4);
      box->write_port8(ega::sequencer_data_port, 0x0E);
      box->write_port8(ega::graphics_index_port, 5);
      box->write_port8(ega::graphics_data_port, 0x40);
    }
    put_byte(bda::segment, bda::video_mode, card == adapter::vga ? 0x13 : 0x0D);
    box->seams().loaded(pools_digest(), image_load_segment);
    put_word(image_load_segment, word_adventure, adventure_segment);
    put_word(image_load_segment, word_summary, summary_segment);
    put_word(image_load_segment, menu_word(), menu_segment);
  }

  /// The word the bar's module says it is loaded at.
  [[nodiscard]] static std::uint16_t menu_word() {
    const std::span<const seam_point> mine = points();
    return static_cast<std::uint16_t>(mine.back().module.load_segment_at);
  }
  [[nodiscard]] static std::span<const seam_point> points() {
    for (const seam_definition& s : all_seams()) {
      if (s.id == "automap") {
        return points_on(s, pools_digest());
      }
    }
    ADD_FAILURE() << "no automap";
    return {};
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
  void put_far(std::uint16_t offset, std::uint16_t segment) const {
    put_word(dgroup(), offset, 0);
    put_word(dgroup(), up(offset, 2), segment);
  }
  [[nodiscard]] std::uint16_t word(std::uint16_t segment,
                                   std::uint16_t offset) const {
    const std::span<const std::uint8_t> ram = box->memory().ram();
    return static_cast<std::uint16_t>(
        ram[cpu::physical_address(segment, offset)] |
        (ram[cpu::physical_address(segment, up(offset, 1))] << 8U));
  }
  [[nodiscard]] automap_state& map_state() const noexcept {
    return box->automap();
  }

  void stand_on(std::uint16_t segment, std::uint16_t offset) const {
    put_byte(segment, offset, 0xF4);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = dgroup();
    r[cpu::sreg::ss] = dgroup();
    r[cpu::reg16::sp] = 0x0400;
  }

  /// The bar routine's entry, called from `return_cs:return_ip`.
  void put_up_the_bar(std::uint16_t return_cs, std::uint16_t return_ip) const {
    stand_on(menu_segment, bar_entry);
    put_word(dgroup(), 0x0400, return_ip);
    put_word(dgroup(), 0x0402, return_cs);
    box->step();
  }

  /// The adventuring screen in script `area` on geometry block `geo`, the
  /// party on 3,3 facing south, at its own bar.
  void adventuring(std::uint8_t area = 16, std::uint8_t geo = 17) const {
    const std::uint16_t ds = dgroup();
    put_byte(ds, data_game_mode, mode_adventure);
    put_byte(ds, data_in_transition, 0);
    put_far(data_area_record, record_segment);
    put_byte(record_segment, record_geometry_block, geo);
    put_byte(ds, data_area_id, area);
    put_byte(ds, data_party_x, 3);
    put_byte(ds, data_party_y, 3);
    put_byte(ds, data_party_facing, 4);
    put_far(data_map_pointer, map_segment);
    put_byte(ds, data_ground_colour, 0);
    put_byte(ds, data_key_pushback, 0);
    put_far(data_current_member, member_segment);
    put_up_the_bar(adventure_segment, party_bar_return);
  }

  /// The north face of the party's square: wall kind `kind`, a way through
  /// where `through`.
  void north_face(std::uint8_t kind, bool through) const {
    constexpr std::uint16_t cell = (3 * 16) + 3;
    put_byte(map_segment, cell, static_cast<std::uint8_t>(kind << 4U));
    put_byte(map_segment, 0x300 + cell, through ? 1 : 0);
  }

  void type(std::uint16_t keystroke) const {
    const std::uint16_t tail = word(bda::segment, bda::keyboard_buffer_tail);
    put_word(bda::segment, tail, keystroke);
    std::uint16_t next = up(tail, 2);
    if (next >= bda::keyboard_buffer_end) {
      next = bda::keyboard_buffer;
    }
    put_word(bda::segment, bda::keyboard_buffer_tail, next);
  }
  [[nodiscard]] bool ring_empty() const {
    return word(bda::segment, bda::keyboard_buffer_head) ==
           word(bda::segment, bda::keyboard_buffer_tail);
  }
  void poll(unsigned times) const {
    for (unsigned i = 0; i < times; ++i) {
      stand_on(image_load_segment, key_pending);
      box->step();
    }
  }
  void enable() const {
    ASSERT_EQ(box->seams().enable("automap"), seam_reason::none);
  }
  void open_the_panel() const {
    type(key_tab);
    poll(6);
    ASSERT_TRUE(map_state().panel_on_screen());
  }

  /// A pixel of the panel's picture, and the same one on the screen.
  [[nodiscard]] std::uint8_t pixel(unsigned x, unsigned y) const {
    return map_state()
        .pixels()[(static_cast<std::size_t>(y) * automap_panel_width) + x];
  }
  [[nodiscard]] std::uint8_t shown(unsigned x, unsigned y) const {
    return video->chained_byte(static_cast<std::uint16_t>(
        ((automap_panel_y + y) * 320U) + automap_panel_x + x));
  }
  /// The same pixel on a screen of planes.
  [[nodiscard]] std::uint8_t shown_on_planes(unsigned x, unsigned y) const {
    const unsigned across = automap_panel_x + x;
    const auto offset = static_cast<std::uint16_t>(
        ((automap_panel_y + y) * 40U) + (across / 8U));
    unsigned colour = 0;
    for (unsigned plane = 0; plane < ega::plane_count; ++plane) {
      const unsigned bits = video->plane_byte(plane, offset);
      colour |= ((bits >> (7U - (across % 8U))) & 1U) << plane;
    }
    return static_cast<std::uint8_t>(colour);
  }

  /// One shape, head on, every tile of it tile 2.
  void a_wall_of_tile_two() const {
    const std::uint16_t ds = dgroup();
    put_byte(ds, data_shape_columns + 6, 7);
    put_byte(ds, data_shape_rows + 6, 8);
    put_byte(ds, data_shape_first_slot + 6, 0x26);
    put_far(data_shape_tiles, shape_segment);
    for (std::uint16_t i = 0; i < 15 * 0x9C; ++i) {
      put_byte(shape_segment, i, 2);
    }
    put_far(data_tiles, tile_segment);
  }

  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
};

TEST(SeamAutomapOnPools, IsAvailableWithItsEightPoints) {
  const std::span<const seam_point> mine = pools_rig::points();
  ASSERT_EQ(mine.size(), 8U);
  const std::array<std::uint16_t, 8> offsets{
      key_pending,  key_read,     region_clear,     text_clear,
      screen_clear, roster_drawn, roster_row_drawn, bar_entry};
  for (std::size_t i = 0; i < offsets.size(); ++i) {
    EXPECT_EQ(mine[i].offset, offsets[i]) << i;
    EXPECT_EQ(mine[i].module.is_resident_image(), i < 5) << i;
  }
  EXPECT_EQ(mine[5].module.load_segment_at, word_summary);
  const pools_rig r;
  EXPECT_EQ(r.box->seams().enable("automap"), seam_reason::none);
}

TEST(SeamAutomapOnPools, OnAndTabNeverTypedTouchesNoMemory) {
  const pools_rig r;
  r.enable();
  r.adventuring();
  r.poll(4);
  const std::vector<std::uint8_t> before(r.box->memory().ram().begin(),
                                         r.box->memory().ram().end());
  r.poll(8);
  const std::vector<std::uint8_t> after(r.box->memory().ram().begin(),
                                        r.box->memory().ram().end());
  EXPECT_EQ(before, after);
  EXPECT_EQ(r.shown(0, 0), 0U);
}

TEST(SeamAutomapOnPools, ThePanelIsWrittenAByteAPixel) {
  const pools_rig r;
  r.enable();
  r.adventuring();
  r.open_the_panel();
  bool drew = false;
  for (unsigned y = 0; y < automap_panel_height; ++y) {
    for (unsigned x = 0; x < automap_panel_width; ++x) {
      ASSERT_EQ(r.shown(x, y), r.pixel(x, y)) << x << "," << y;
      drew = drew || r.pixel(x, y) != 0;
    }
  }
  EXPECT_TRUE(drew);
  // And nothing beside it.
  EXPECT_EQ(r.video->chained_byte((automap_panel_y * 320) + 135), 0U);
}

TEST(SeamAutomapOnPools, AWallTakesTheNearestColourOfItsTiles) {
  const pools_rig r;
  const std::uint16_t ds = pools_rig::dgroup();
  // The tile is colour 40, a light red of the wall set's own, with the
  // see-through colour in it.
  r.a_wall_of_tile_two();
  r.put_word(tile_segment, 0x12, 64);
  for (std::uint16_t i = 0; i < 64; ++i) {
    r.put_byte(tile_segment, up(0x1B + (2 * 64), i), i < 40 ? 13 : 40);
  }
  constexpr std::array<std::uint8_t, 3> light_red{60, 24, 20};
  for (std::uint16_t part = 0; part < 3; ++part) {
    r.put_byte(ds, up(data_colours + (40 * 3), part), light_red[part]);
  }
  r.north_face(5, false);
  r.enable();
  r.adventuring();
  r.open_the_panel();
  EXPECT_EQ(r.pixel((3 * automap_cell_pixels) + 3, 3 * automap_cell_pixels),
            12U);
}

TEST(SeamAutomapOnPools, SetUpForAnEgaThePanelIsWrittenToThePlanes) {
  const pools_rig r(adapter::ega);
  // The tile's eight rows are a byte a plane: colour 12.
  r.a_wall_of_tile_two();
  r.put_word(tile_segment, 0x12, 32);
  for (std::uint16_t i = 0; i < 32; ++i) {
    r.put_byte(tile_segment, up(0x1B + (2 * 32), i), i % 4 >= 2 ? 0xFF : 0);
  }
  r.north_face(5, false);
  r.enable();
  r.adventuring();
  r.open_the_panel();
  EXPECT_EQ(r.pixel((3 * automap_cell_pixels) + 3, 3 * automap_cell_pixels),
            12U);
  for (unsigned y = 0; y < automap_panel_height; ++y) {
    for (unsigned x = 0; x < automap_panel_width; ++x) {
      ASSERT_EQ(r.shown_on_planes(x, y), r.pixel(x, y)) << x << "," << y;
    }
  }
}

TEST(SeamAutomapOnPools, AWallSetsBlockSaysWhichFacesAreDoors) {
  // Block 1 fills every slot, and its number is in the first slot's word.
  constexpr std::uint8_t yellow = 14;
  constexpr unsigned x = (3 * automap_cell_pixels) + 3;
  constexpr unsigned y = 3 * automap_cell_pixels;
  for (const auto& [kind, door] :
       {std::pair<std::uint8_t, bool>{3, true}, {5, false}}) {
    const pools_rig r;
    r.put_word(pools_rig::dgroup(), data_wall_block, 1);
    r.north_face(kind, true);
    r.enable();
    r.adventuring();
    r.open_the_panel();
    EXPECT_EQ(r.pixel(x, y) == yellow || r.pixel(x, y + 1) == yellow, door)
        << unsigned{kind};
  }
}

TEST(SeamAutomapOnPools, TheGeometryBlockIsAByte) {
  // The byte after it is another field.
  const pools_rig r;
  r.enable();
  r.put_byte(record_segment, record_geometry_block + 1, 9);
  r.adventuring(16, 0);
  r.poll(8);
  EXPECT_EQ(r.map_state().find(1, 16, 0), nullptr) << "no grid is up";
  r.adventuring(16, 17);
  r.poll(8);
  EXPECT_NE(r.map_state().find(1, 16, 17), nullptr);
}

TEST(SeamAutomapOnPools, AScriptThatGoesOnInAnothersPlaceKeepsItsMap) {
  // The town hall is script 23 on the town's grid, and the town after it
  // is 24; the two cities of blocks 19 and 26 are places of their own.
  const pools_rig r;
  r.enable();
  for (const std::uint8_t area : std::array<std::uint8_t, 3>{16, 23, 24}) {
    r.adventuring(area, 17);
    r.poll(8);
  }
  EXPECT_NE(r.map_state().find(1, 16, 17), nullptr);
  EXPECT_EQ(r.map_state().find(1, 23, 17), nullptr);
  EXPECT_EQ(r.map_state().find(1, 24, 17), nullptr);
  for (const std::uint8_t area : std::array<std::uint8_t, 2>{19, 26}) {
    r.adventuring(area, 18);
    r.poll(8);
    EXPECT_NE(r.map_state().find(1, area, 18), nullptr) << unsigned{area};
  }
}

TEST(SeamAutomapOnPools, ThePartysBarsAreTheLoopsTwoCallsAndNoOther) {
  const pools_rig r;
  r.enable();
  r.adventuring();
  EXPECT_TRUE(r.map_state().at_command_bar());
  r.put_up_the_bar(menu_segment, yes_no_return);
  EXPECT_FALSE(r.map_state().at_command_bar())
      << "the overlay's own yes or no, called near from beside the routine";
  r.put_up_the_bar(adventure_segment, move_bar_return);
  EXPECT_TRUE(r.map_state().at_command_bar());
}

TEST(SeamAutomapOnPools, OnTheOverlandTabDrawsNothing) {
  const pools_rig r;
  r.enable();
  r.adventuring();
  r.put_byte(pools_rig::dgroup(), data_game_mode, mode_overland);
  r.type(key_tab);
  r.poll(6);
  EXPECT_FALSE(r.map_state().panel_on_screen());
  EXPECT_EQ(r.shown(3, 3), 0U);
}

TEST(SeamAutomapOnPools, OffTheOverlandTheSquareLeftIsNotTheNewMaps) {
  // A game loaded on the overland: the first map's script prints and waits
  // with the party still on the square the last map left.
  const pools_rig r;
  r.adventuring();
  r.enable();
  r.put_byte(pools_rig::dgroup(), data_game_mode, mode_overland);
  r.put_up_the_bar(0x2000, 0x0100);
  r.poll(4);
  r.put_byte(pools_rig::dgroup(), data_game_mode, mode_adventure);
  r.poll(8);
  EXPECT_EQ(r.map_state().find(1, 16, 17), nullptr);
  r.put_byte(pools_rig::dgroup(), data_party_x, 7);
  r.put_byte(pools_rig::dgroup(), data_party_y, 15);
  r.poll(8);
  const automap_record* map = r.map_state().find(1, 16, 17);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 7, 15));
  EXPECT_FALSE(automap_state::seen(*map, 3, 3));
}

TEST(SeamAutomapOnPools, TheOverlandsDiagonalIsWaitedOutAndNotRefused) {
  // The party comes off the overland facing the way it last went, one of
  // eight, and the place's script turns it some frames later.
  const pools_rig r;
  r.enable();
  r.adventuring();
  r.put_byte(pools_rig::dgroup(), data_party_facing, 3);
  r.poll(4);
  EXPECT_EQ(r.box->seams().status("automap").reason, seam_reason::none);
  EXPECT_EQ(r.map_state().find(1, 16, 17), nullptr);
  r.put_byte(pools_rig::dgroup(), data_party_facing, 2);
  r.poll(4);
  EXPECT_NE(r.map_state().find(1, 16, 17), nullptr);
}

TEST(SeamAutomapOnPools, TheImagesOwnSquareIsNotTheFirstMaps) {
  // Loading a game puts the map up with the square the program's image has,
  // and the opening script places the party some frames later.
  const pools_rig r;
  r.enable();
  r.adventuring(0, 0);
  r.put_up_the_bar(0x2000, 0x0100);
  r.put_byte(pools_rig::dgroup(), data_party_x, 7);
  r.put_byte(pools_rig::dgroup(), data_party_y, 13);
  r.poll(4);
  r.put_byte(record_segment, record_geometry_block, 17);
  r.put_byte(pools_rig::dgroup(), data_area_id, 16);
  r.poll(8);
  EXPECT_EQ(r.map_state().find(1, 16, 17), nullptr);
  r.put_byte(pools_rig::dgroup(), data_party_x, 15);
  r.put_byte(pools_rig::dgroup(), data_party_y, 0);
  r.poll(8);
  const automap_record* map = r.map_state().find(1, 16, 17);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 15, 0));
  EXPECT_FALSE(automap_state::seen(*map, 7, 13));
  EXPECT_EQ(map->marker_count, 0) << "a game's start is not an arrival";
}

TEST(SeamAutomapOnPools, UnderTheReaderNoKeyIsThePanels) {
  // Down is a roster step at the bar and a row in the reader's list.
  const pools_rig r;
  r.enable();
  r.adventuring();
  r.open_the_panel();
  r.type(key_down);
  r.poll(1);
  ASSERT_TRUE(r.ring_empty()) << "the panel's, with nothing over it";
  r.box->journal().set_reader(journal_reader_mode::listing);
  for (const std::uint16_t key : {key_down, key_tab}) {
    r.type(key);
    r.poll(1);
    EXPECT_FALSE(r.ring_empty()) << key;
  }
}

}  // namespace
}  // namespace amberfolio::machine
