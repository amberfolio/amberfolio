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
#include "amberfolio/sha256.h"
#include "gmock/gmock.h"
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
constexpr module_at vault{.word = 0x450, .segment = 0x5C00};
constexpr module_at temple{.word = 0x4B0, .segment = 0x5C80};
constexpr module_at treasure{.word = 0x4E0, .segment = 0x5D00};
constexpr module_at shop{.word = 0x510, .segment = 0x5D80};
constexpr module_at script{.word = 0x540, .segment = 0x5E00};
constexpr module_at fight{.word = 0x5F0, .segment = 0x5F00};
constexpr module_at aim{.word = 0x980, .segment = 0x6000};
constexpr module_at adventure{.word = 0xA40, .segment = 0x6400};
constexpr module_at camp{.word = 0xAD0, .segment = 0x6500};
constexpr module_at slots{.word = 0xB10, .segment = 0x6800};
constexpr module_at roster{.word = 0xB70, .segment = 0x6C00};
constexpr module_at summary{.word = 0xFF0, .segment = 0x6F00};
constexpr module_at menu{.word = 0x1170, .segment = 0x7300};
constexpr module_at geometry{.word = 0x1240, .segment = 0x7400};
constexpr module_at frames{.word = 0x1410, .segment = 0x7600};
constexpr module_at pictures{.word = 0x14A0, .segment = 0x7680};
constexpr module_at text{.word = 0x1580, .segment = 0x7700};
constexpr module_at keys{.word = 0x16E0, .segment = 0x7900};

/// Calls of the menu-bar routine, each by the far return it leaves.
struct bar_call_site {
  module_at module;
  std::uint16_t offset;
};
constexpr bar_call_site party_bar{.module = adventure, .offset = 0x0984};
constexpr bar_call_site overland_bar{.module = adventure, .offset = 0x09C6};
constexpr bar_call_site walking_bar{.module = adventure, .offset = 0x09F8};
constexpr bar_call_site list_bar{.module = menu, .offset = 0x2152};
constexpr bar_call_site yes_no{.module = menu, .offset = 0x23C5};
constexpr bar_call_site no_yes{.module = menu, .offset = 0x245B};
constexpr bar_call_site script_bar{.module = script, .offset = 0x191F};
constexpr bar_call_site camp_bar{.module = camp, .offset = 0x2D69};
constexpr bar_call_site slot_bar{.module = slots, .offset = 0x3E62};
constexpr bar_call_site picker_bar{.module = roster, .offset = 0x0193};
constexpr bar_call_site temple_bar{.module = temple, .offset = 0x100F};
constexpr bar_call_site take_bar{.module = treasure, .offset = 0x1112};
constexpr bar_call_site shop_bar{.module = shop, .offset = 0x08FF};
constexpr bar_call_site vault_bar{.module = vault, .offset = 0x0381};
constexpr bar_call_site fight_bar{.module = fight, .offset = 0x0AE1};

/// The points in overlays that other games have in the resident image.
constexpr std::uint16_t key_pending = 0x05B4;
constexpr std::uint16_t key_bios_read = 0x05AB;
constexpr std::uint16_t region_clear = 0x0BD4;
constexpr std::uint16_t text_clear = 0x100A;
constexpr std::uint16_t screen_clear = 0x0C06;
constexpr std::uint16_t message_box = 0x0717;
constexpr std::uint16_t wide_picture = 0x2EFD;

/// Overlays' points.
constexpr std::uint16_t bar_entry = 0x1206;
constexpr std::uint16_t bar_cut = 0x12AD;
constexpr std::uint16_t bar_read = 0x145B;
constexpr std::uint16_t roster_drawn = 0x0A1F;
constexpr std::uint16_t roster_row_drawn = 0x0D74;
constexpr std::uint16_t roster_heading = 0x0945;

/// The stub of the module that draws the roster, in paragraphs.
constexpr std::uint16_t summary_stub = 0xFE;

/// The aim's two routines (overlay 16).
constexpr std::uint16_t target_decided = 0x3493;
constexpr std::uint16_t target_returned = 0x3518;
constexpr std::uint16_t manual_line_ends = 0x3880;
constexpr std::uint16_t manual_decided = 0x3A72;
constexpr std::uint16_t manual_returned = 0x3AAB;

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
constexpr std::uint16_t data_bank_first_tile = 0x3188;
constexpr std::uint16_t data_sky = 0x84FA;
constexpr std::uint16_t data_large_sets = 0x84F2;
constexpr std::uint16_t data_current = 0x77C0;
constexpr std::uint16_t data_head = 0x77C4;
constexpr std::uint16_t data_keys_held = 0x178C;
constexpr std::uint16_t data_held_key = 0x5B7E;
constexpr std::uint16_t data_adapter = 0x5DB6;
constexpr std::uint16_t data_bar_lo = 0x85B8;
constexpr std::uint16_t data_bar_hi = 0x85B9;
constexpr std::uint16_t data_slot_records = 0x7FF0;
constexpr std::uint16_t data_slot_squares = 0x795E;
constexpr std::uint16_t data_combat_block = 0x814E;
constexpr std::uint16_t data_ground_cost = 0x31AC;
constexpr std::uint16_t data_manual_column = 0xA1C7;
constexpr std::uint16_t data_manual_row = 0xA1C8;
constexpr std::uint16_t data_target_allowed = 0x8256;
constexpr std::uint16_t area_geo = 0x18A;
constexpr std::uint16_t area_3d = 0x1CC;

/// A record.
constexpr std::uint16_t record_next = 0x189;
constexpr std::uint16_t record_scratch = 0x18D;
constexpr std::uint16_t record_status = 0x195;
constexpr std::uint16_t record_held = 0x196;
constexpr std::uint16_t record_side = 0x197;
constexpr std::uint16_t record_computer = 0x198;
constexpr std::uint16_t record_ac = 0x19A;
constexpr std::uint16_t record_hp = 0x1A4;

constexpr std::uint16_t record_segment = 0x4000;
constexpr std::uint16_t map_segment = 0x4100;
constexpr std::uint16_t tile_segment = 0x4200;
constexpr std::uint16_t shape_segment = 0x4300;
constexpr std::uint16_t string_segment = 0x4400;
constexpr std::uint16_t combat_segment = 0x4500;
constexpr std::uint16_t scratch_segment = 0x4600;
constexpr std::uint16_t party_segment = 0x4800;
constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t frame_base = 0x0600;
constexpr std::uint16_t stack_top = 0x0300;

constexpr std::uint16_t ring_first = 0x1E;
constexpr std::uint16_t ring_tab = 0x0F09;
constexpr std::uint16_t ring_home = 0x4700;
constexpr std::uint16_t ring_end = 0x4F00;
constexpr std::uint16_t ring_up = 0x4800;
constexpr std::uint16_t ring_down = 0x5000;
constexpr std::uint16_t ring_escape = 0x011B;
constexpr std::uint16_t ring_no = 0x1C4E;
constexpr std::uint16_t ring_3 = 0x0433;
constexpr std::uint16_t ring_keypad_3 = 0x5133;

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
    for (const module_at& m : {vault, temple, treasure, shop, script, fight,
                               aim, adventure, camp, slots, roster, summary,
                               menu, geometry, frames, pictures, text, keys}) {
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

  void lay_party(unsigned size, unsigned selected) const {
    for (unsigned i = 0; i < size; ++i) {
      const auto at = static_cast<std::uint16_t>(i * 0x200U);
      const bool tail = i + 1U == size;
      put_byte(party_segment, at, 3);
      put_word(party_segment, up(at, record_next), tail ? 0 : up(at, 0x200U));
      put_word(party_segment, up(at, record_next + 2U),
               tail ? 0 : party_segment);
    }
    put_far(data_head, party_segment);
    put_far(data_current, party_segment,
            static_cast<std::uint16_t>(selected * 0x200U));
  }
  [[nodiscard]] unsigned selected() const {
    return word(dgroup(), data_current) / 0x200U;
  }

  void lay_bar_frame(const bar_call_site& from) const {
    put_word(stack_segment, frame_base + 2, from.offset);
    put_word(stack_segment, frame_base + 4, from.module.segment);
  }

  /// `key` as the program holds it while the menu-bar routine is about to
  /// read it for `from`, off the ring and where it was in it: the key it is
  /// left with.
  [[nodiscard]] std::uint16_t press(std::uint16_t key,
                                    const bar_call_site& from) const {
    lay_bar_frame(from);
    put_word(bda::segment, bda::keyboard_buffer_head, ring_first + 2);
    put_word(bda::segment, bda::keyboard_buffer_tail, ring_first + 2);
    put_word(bda::segment, ring_first, key);
    const auto character = static_cast<std::uint8_t>(key);
    const auto scan = static_cast<std::uint8_t>(key >> 8U);
    data(data_keys_held, character == 0 ? 2 : 1);
    data(data_held_key, character == 0 ? scan : character);
    data(data_held_key + 1, character == 0 ? 0 : 0xFF);
    step_on(menu.segment, bar_read);
    const std::uint8_t held = byte(dgroup(), data_held_key);
    if (byte(dgroup(), data_keys_held) == 2) {
      return static_cast<std::uint16_t>(held << 8U);
    }
    const std::uint16_t read = word(bda::segment, ring_first);
    EXPECT_EQ(read & 0xFFU, held);
    return read;
  }

  /// The roster drawer's frame as it draws the heading, its column at BP-5,
  /// its row at BP-6 and its copy of the heading at BP-0Eh, so that the
  /// numbers are up.
  void lay_roster_heading() const {
    put_byte(stack_segment, frame_base - 5, 0x01);
    put_byte(stack_segment, frame_base - 6, 2);
    constexpr std::array<std::uint8_t, 7> heading{6,   'Q', 'R', ' ',
                                                  ' ', 'S', 'T'};
    for (std::size_t i = 0; i < heading.size(); ++i) {
      put_byte(stack_segment, static_cast<std::uint16_t>(frame_base - 0x0E + i),
               heading[i]);
    }
    step_on(summary.segment, roster_heading);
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
       {std::pair<std::string_view, std::size_t>{"automap", 9},
        {"journal", 11},
        // Home and End 1, Escape 1, hero keys 8, the menu's letters 4, the
        // selection block 13, text entry 2, aim watch 5.
        {"modern-controls", 34},
        {"font-sans", 1},
        {"font-chisel", 1},
        {"message-pause", 7},
        {"story-mode", 5},
        {"cheat-invulnerable", 1},
        {"cheat-kill-all", 2},
        {"cheat-wound-party", 1},
        {"code-wheel", 2},
        {"explored", 2}}) {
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

TEST(GatewaySeams, WhatTheProgramDoesItselfIsNotOffered) {
  const gateway_rig r;
  for (const std::string_view id : {"quick-steps", "encamp-fix", "fanfare"}) {
    const seam_definition* found = r.box->seams().find(id);
    ASSERT_NE(found, nullptr) << id;
    EXPECT_NE(r.box->seams().enable(id), seam_reason::none) << id;
  }
}

// --- modern-controls ---------------------------------------------------------

TEST(GatewayControls, HomeAndEndAreUpAndDownAtAListAndAPartysBar) {
  const gateway_rig r;
  r.enable("modern-controls");
  for (const bar_call_site& from :
       {list_bar, party_bar, overland_bar, camp_bar, script_bar, temple_bar,
        take_bar, shop_bar, vault_bar}) {
    EXPECT_EQ(r.press(ring_home, from), ring_up) << from.offset;
    EXPECT_EQ(r.press(ring_end, from), ring_down) << from.offset;
    EXPECT_EQ(r.press(ring_up, from), ring_up) << from.offset;
  }
  EXPECT_EQ(r.press(ring_home, fight_bar), ring_home);
}

TEST(GatewayControls, HomeAndEndSelectAMemberOnTheWalk) {
  const gateway_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 3);
  EXPECT_NE(r.press(ring_end, walking_bar), ring_end);
  EXPECT_EQ(r.selected(), 0U);
  EXPECT_EQ(r.press(ring_up, walking_bar), ring_up) << "a step, not a member";
  EXPECT_EQ(r.selected(), 0U);
}

TEST(GatewayControls, TheSaveSlotsBarSelectsAMemberOnlyFromCamp) {
  const gateway_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 1);
  r.data(data_mode, 0);
  EXPECT_EQ(r.press(ring_down, slot_bar), ring_down);
  EXPECT_EQ(r.selected(), 1U);
  r.data(data_mode, 2);
  EXPECT_NE(r.press(ring_down, slot_bar), ring_down);
  EXPECT_EQ(r.selected(), 2U);
}

TEST(GatewayControls, EscapeIsNoAtEitherQuestionAndTheProgramsElsewhere) {
  const gateway_rig r;
  EXPECT_EQ(r.press(ring_escape, yes_no), ring_escape) << "off";
  r.enable("modern-controls");
  EXPECT_EQ(r.press(ring_escape, yes_no), ring_no);
  EXPECT_EQ(r.press(ring_escape, no_yes), ring_no);
  EXPECT_EQ(r.press(ring_escape, walking_bar), ring_escape)
      << "the program ends the walk itself";
  EXPECT_EQ(r.press(ring_escape, party_bar), ring_escape);
  EXPECT_EQ(r.press(ring_escape, camp_bar), ring_escape);
}

TEST(GatewayControls, ADigitAtThePickerSelectsAMemberAndDrawsTheOldRowPlain) {
  const gateway_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 1);
  EXPECT_EQ(r.press(ring_3, party_bar), ring_3);
  // The one-row drawer's stand-in: a NOP, which the step that makes the call
  // takes too, and the drawer's far return.
  constexpr std::uint16_t row_drawer = 0x0101;
  const auto stub =
      static_cast<std::uint16_t>(image_load_segment + summary_stub);
  r.put_byte(stub, row_drawer, 0x90);
  r.put_byte(stub, row_drawer + 1, 0xCA);
  r.put_word(stub, row_drawer + 2, 6);
  EXPECT_EQ(r.press(ring_3, picker_bar), ring_up);
  EXPECT_EQ(r.selected(), 3U) << "the Up it reads steps back to the third";
  const cpu::registers& regs = r.box->processor().regs();
  EXPECT_NE(regs[cpu::sreg::cs], menu.segment) << "a call is under way";
  const std::uint16_t sp = regs[cpu::reg16::sp];
  EXPECT_EQ(r.word(stack_segment, up(sp, 4)), 0U) << "not the selected one";
  EXPECT_EQ(r.word(stack_segment, up(sp, 6)), 0x0200U);
  EXPECT_EQ(r.word(stack_segment, up(sp, 8)), party_segment);
}

TEST(GatewayControls, TheKeypadsDigitIsNotTheNumberRows) {
  const gateway_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 1);
  EXPECT_EQ(r.press(ring_keypad_3, picker_bar), ring_keypad_3);
  EXPECT_EQ(r.selected(), 1U);
}

TEST(GatewayControls, TheSecondHalfOfAnExtendedKeyIsNotAKey) {
  const gateway_rig r;
  r.enable("modern-controls");
  // One character to come after a zero: Home's scan code, which is `G`.
  r.lay_bar_frame(party_bar);
  r.put_word(bda::segment, bda::keyboard_buffer_head, ring_first + 2);
  r.put_word(bda::segment, ring_first, ring_home);
  r.data(data_keys_held, 1);
  r.data(data_held_key, 0x47);
  r.data(data_held_key + 1, 0);
  r.step_on(menu.segment, bar_read);
  EXPECT_EQ(r.byte(gateway_rig::dgroup(), data_held_key), 0x47U);
  EXPECT_EQ(r.byte(gateway_rig::dgroup(), data_keys_held), 1U);
}

TEST(GatewayControls, TheArmourClassMovesByTheByteItIsHandedIn) {
  // What is above the column in AX is what the last thing left there.
  constexpr std::uint16_t column_pushed = 0x09C5;
  const gateway_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 0);
  r.lay_roster_heading();
  r.put_byte(stack_segment, frame_base - 6, 6);
  r.put_word(stack_segment, frame_base - 4, 0x0400);
  r.put_word(stack_segment, frame_base - 2, party_segment);
  r.stand_on(summary.segment, column_pushed);
  r.box->processor().regs()[cpu::reg16::ax] = 0x4F20;
  r.box->step();
  EXPECT_EQ(r.box->processor().regs()[cpu::reg16::ax], 0x4F21U);
}

/// The bar leaf's frame for one character of `Save View`, its first word
/// lit, and the glyph call the leaf makes for it.
void lay_bar_call(const gateway_rig& r, std::uint8_t index, std::uint8_t ink,
                  std::uint8_t paper) {
  constexpr std::uint16_t caller = 0x0C00;
  constexpr std::string_view bar = "Save View";
  r.put_word(stack_segment, frame_base + 6, caller);
  r.put_byte(stack_segment, frame_base + 8, 1);
  r.put_byte(stack_segment, frame_base - 1, index);
  r.put_word(stack_segment, caller + 2, 0x0100);
  r.put_word(stack_segment, caller + 4, menu.segment);
  r.data(data_bar_lo, 0x0A);
  r.data(data_bar_hi, 0x0F);
  r.put_byte(stack_segment, caller - 0x87,
             static_cast<std::uint8_t>(bar.size()));
  for (std::size_t i = 0; i < bar.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(caller - 0x7B + i),
               static_cast<std::uint8_t>(bar[i]));
  }
  constexpr std::array<std::uint8_t, 4> groups{1, 4, 6, 9};
  for (std::size_t i = 0; i < groups.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(caller - 0xB0 + i),
               groups[i]);
  }
  const std::array<std::uint16_t, 7> words{
      1,    static_cast<std::uint16_t>(bar[index - 1U]), 1, paper, ink, 0x18,
      index};
  for (std::size_t i = 0; i < words.size(); ++i) {
    r.put_word(stack_segment, static_cast<std::uint16_t>(stack_top + (2 * i)),
               words[i]);
  }
}

TEST(GatewayControls, TheLitWordIsDrawnWhiteForTheBlock) {
  constexpr std::uint16_t bar_group_call = 0x0557;
  constexpr std::uint16_t bar_rest_call = 0x05EB;
  const gateway_rig r;
  r.data(data_adapter, 3);
  r.enable("modern-controls");
  lay_bar_call(r, 2, 0, 0x0F);
  r.step_on(menu.segment, bar_group_call);
  EXPECT_EQ(r.byte(stack_segment, stack_top + 8), 0x0F);
  EXPECT_EQ(r.byte(stack_segment, stack_top + 6), 0x00);
  lay_bar_call(r, 7, 0x0A, 0);
  r.step_on(menu.segment, bar_rest_call);
  EXPECT_EQ(r.byte(stack_segment, stack_top + 8), 0x0A);
  EXPECT_EQ(r.box->seams().status("modern-controls").declined, 0U);
}

/// A string's cell, drawn in `colour` for a caller that returns to `from`:
/// the ink and the paper the byte-a-pixel path is left with.
[[nodiscard]] std::pair<std::uint8_t, std::uint8_t> string_cell(
    const gateway_rig& r, std::uint16_t colour, std::uint16_t segment,
    std::uint16_t from) {
  constexpr std::uint16_t cell_begun = 0x138C;
  constexpr std::uint16_t string_glyph_return = 0x048C;
  constexpr std::uint16_t blitter = frame_base + 0x40;
  constexpr std::uint16_t drawer = frame_base + 0x80;
  r.put_word(stack_segment, frame_base, blitter);
  r.put_byte(stack_segment, frame_base + 8, static_cast<std::uint8_t>(colour));
  r.put_byte(stack_segment, frame_base + 6, 0);
  r.put_word(stack_segment, blitter, drawer);
  r.put_word(stack_segment, blitter + 2, string_glyph_return);
  r.put_word(stack_segment, blitter + 4, text.segment);
  r.put_word(stack_segment, drawer, 0);
  r.put_word(stack_segment, drawer + 2, from);
  r.put_word(stack_segment, drawer + 4, segment);
  r.put_word(stack_segment, drawer + 0x0C, colour);
  r.step_on(text.segment, cell_begun);
  return {r.byte(stack_segment, frame_base + 8),
          r.byte(stack_segment, frame_base + 6)};
}

TEST(GatewayControls, ASelectedRowAndMemberAreBlocks) {
  constexpr std::uint16_t list_row_call = 0x1AE4;
  constexpr std::uint16_t roster_selected_call = 0x09A1;
  constexpr std::uint16_t row_selected_call = 0x0CF6;
  using cell = std::pair<std::uint8_t, std::uint8_t>;
  const gateway_rig r;
  r.data(data_adapter, 3);
  r.enable("modern-controls");
  for (const auto& [segment, call] :
       {std::pair<std::uint16_t, std::uint16_t>{menu.segment, list_row_call},
        {summary.segment, roster_selected_call},
        {summary.segment, row_selected_call}}) {
    EXPECT_EQ(string_cell(r, 0x0F, segment, up(call, 5)), (cell{0x00, 0x0F}))
        << call;
    EXPECT_EQ(string_cell(r, 0x0B, segment, up(call, 5)), (cell{0x0B, 0x00}))
        << call;
  }
  EXPECT_EQ(string_cell(r, 0x0F, menu.segment, 0x0100), (cell{0x0F, 0x00}))
      << "white from a call nobody named";
}

TEST(GatewayControls, NotesTheLineEditorFromEntryToReturn) {
  constexpr std::uint16_t editor_entry = 0x092A;
  constexpr std::uint16_t editor_return = 0x0B16;
  const gateway_rig r;
  EXPECT_EQ(text_entry_now(*r.box), text_entry::unknown);
  r.enable("modern-controls");
  r.step_on(text.segment, editor_entry);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::reading);
  r.step_on(text.segment, editor_return);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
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
  const std::array<std::uint16_t, 9> offsets{
      key_pending,  key_bios_read, region_clear,     text_clear, screen_clear,
      wide_picture, roster_drawn,  roster_row_drawn, bar_entry};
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

TEST(GatewayAutomap, ATabAfterThePollsPointIsTakenWhereTheKeyIsRead) {
  // The poll's point has gone by and the BIOS then says a key is waiting:
  // the program reads it at once, and is answered with a key no bar knows.
  const gateway_rig r;
  r.enable("automap");
  r.grid(2, 1, 1, 1, 10, 0);
  put_up_the_bar(r, party_bar);
  press_tab(r);
  r.step_on(keys.segment, key_bios_read);
  const std::uint16_t head = r.word(bda::segment, bda::keyboard_buffer_head);
  EXPECT_NE(head, r.word(bda::segment, bda::keyboard_buffer_tail));
  EXPECT_EQ(r.word(bda::segment, head) & 0xFFU, '-');
  poll(r, 6);
  EXPECT_TRUE(r.box->automap().panel_on_screen());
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

TEST(GatewayAutomap, OntoTheOverlandNothingOfThePanelIsLeft) {
  // Out of a gate with the map up the program draws its roster row by row,
  // and the bar that comes up is the party's own: between the rows and
  // above them the map would stay, where there is no panel to replace it.
  const gateway_rig r;
  r.enable("automap");
  r.grid(2, 3, 2, 15, 7, 2);
  put_up_the_bar(r, party_bar);
  press_tab(r);
  poll(r, 6);
  const automap_state& state = r.box->automap();
  ASSERT_TRUE(state.panel_on_screen());

  r.grid(6, 21, 22, 10, 4, 2);
  r.put_word(record_segment, area_3d, 0);
  // Row 4 of the roster: bottom, right, top and left on the stack.
  r.put_word(stack_segment, stack_top + 4, 4);
  r.put_word(stack_segment, stack_top + 6, 0x26);
  r.put_word(stack_segment, stack_top + 8, 4);
  r.put_word(stack_segment, stack_top + 10, 0x11);
  r.step_on(text.segment, text_clear);
  ASSERT_TRUE(state.stranded());
  r.step_on(summary.segment, roster_drawn);
  ASSERT_TRUE(state.roster_over_stranded());

  put_up_the_bar(r, party_bar);
  ASSERT_TRUE(state.at_command_bar());
  poll(r, 1);
  EXPECT_FALSE(state.stranded());
  EXPECT_FALSE(state.roster_over_stranded());
  EXPECT_TRUE(state.panel_open()) << "off the screen, not closed";
}

TEST(GatewayAutomap, AWidePictureTakesThePanelsCells) {
  // A script's wide picture goes over the window and the roster both, and
  // nothing is cleared before it. The page under it is no longer behind the
  // map, so nothing is given back over the picture.
  const gateway_rig r;
  r.enable("automap");
  r.grid(2, 1, 1, 2, 2, 6);
  put_up_the_bar(r, party_bar);
  press_tab(r);
  poll(r, 6);
  const automap_state& state = r.box->automap();
  ASSERT_TRUE(state.panel_on_screen());
  r.step_on(pictures.segment, wide_picture);
  EXPECT_FALSE(state.panel_on_screen());
  EXPECT_FALSE(state.stranded());
  put_up_the_bar(r, script_bar);
  poll(r, 1);
  EXPECT_EQ(r.box->processor().regs()[cpu::sreg::cs], keys.segment)
      << "the program is not called to draw its roster";
  EXPECT_TRUE(state.panel_open());

  r.step_on(summary.segment, roster_drawn);
  put_up_the_bar(r, party_bar);
  poll(r, 6);
  EXPECT_TRUE(state.panel_on_screen());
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

TEST(GatewayAutomap, AWallOfAnOrdinarySetIsTheColourOfItsTiles) {
  // A set of the shared numbering: a word a bank says which code is the
  // bank's first, and the set's tiles are drawn in the lettering's sixteen
  // colours. The sky's colour, which changes with the hour, is no part of it.
  const gateway_rig r;
  r.enable("automap");
  r.grid(2, 1, 1, 5, 5, 0);
  r.data(data_sky, 11);
  r.put_far(data_shape_tiles, shape_segment);
  r.data(data_first_slots, 0);
  r.data(data_shape_columns, 1);
  r.data(data_shape_rows, 1);
  r.put_byte(shape_segment, 0, 0x2F);
  r.data(data_large_sets + 0, 0);
  r.data(data_bank_first_tile + 0, 0x01);
  r.data(data_bank_first_tile + 2, 0x2E);
  r.data(data_bank_first_tile + 4, 0x74);
  r.put_far(data_tile_banks + 4, tile_segment);
  r.put_word(tile_segment, 0x21, 64);
  for (std::uint16_t pixel = 0; pixel < 64; ++pixel) {
    r.put_byte(tile_segment, up(0x2C + 64, pixel), 6);
  }
  r.put_byte(map_segment, (5U * 16U) + 5U, 0x10);
  put_up_the_bar(r, party_bar);
  press_tab(r);
  poll(r, 6);
  ASSERT_TRUE(r.box->automap().panel_on_screen());
  constexpr std::size_t top = std::size_t{5U} * automap_cell_pixels;
  EXPECT_EQ(r.box->automap().pixels()[(top * automap_panel_width) + top + 3U],
            6U);
}

// --- The explored overlay ----------------------------------------------------

/// The overland's window: eleven squares by eleven of a sheet, eight pixels
/// a square, in the 256-colour mode.
struct overland_rig : gateway_rig {
  static constexpr unsigned window = 24;
  static constexpr unsigned squares = 11;
  static constexpr unsigned side = 8;
  static constexpr std::uint8_t ground = 0x57;
  static constexpr std::uint16_t sheet_shown = 0x018E;
  static constexpr std::uint16_t bar_waits = 0x144F;
  static constexpr std::uint16_t data_sheet_in_window = 0xA1E6;

  overland_rig() {
    box->write_port8(ega::sequencer_index_port, 2);
    box->write_port8(ega::sequencer_data_port, 0x0F);
    box->write_port8(ega::sequencer_index_port, 4);
    box->write_port8(ega::sequencer_data_port, 0x0E);
    box->write_port8(ega::graphics_index_port, 5);
    box->write_port8(ega::graphics_data_port, 0x40);
    enable("explored");
  }

  void ground_everywhere() const {
    for (unsigned at = 0; at < 320U * 200U; ++at) {
      box->processor().write_byte(0xA000, static_cast<std::uint16_t>(at),
                                  ground);
    }
  }
  void stand(std::uint8_t sheet, std::uint8_t x, std::uint8_t y) const {
    grid(6, 21, sheet, x, y, 6);
    put_word(record_segment, area_3d, 0);
  }
  /// The program puts the window up with the party on (x, y) of `sheet`.
  void show(std::uint8_t sheet, std::uint8_t x, std::uint8_t y) const {
    stand(sheet, x, y);
    ground_everywhere();
    put_byte(stack_segment, frame_base + 0x0A, x);
    put_byte(stack_segment, frame_base + 0x08, y);
    step_on(geometry.segment, sheet_shown);
    data(data_sheet_in_window, 1);
  }
  void wait_at(const bar_call_site& from) const {
    lay_bar_frame(from);
    step_on(menu.segment, bar_waits);
  }

  [[nodiscard]] std::uint8_t pixel(unsigned x, unsigned y) const {
    return video->chained_byte(static_cast<std::uint16_t>((y * 320U) + x));
  }
  /// Which squares of the window are covered, as `row * 11 + column`; a
  /// square is one thing or the other, and a covered one a checker.
  [[nodiscard]] std::vector<unsigned> clear() const {
    std::vector<unsigned> out;
    for (unsigned at = 0; at < squares * squares; ++at) {
      const unsigned left = window + ((at % squares) * side);
      const unsigned top = window + ((at / squares) * side);
      const bool covered = pixel(left + 1, top + 1) == 0;
      for (unsigned y = top; y < top + side; ++y) {
        for (unsigned x = left; x < left + side; ++x) {
          const bool black = covered && (x + y) % 2 == 0;
          EXPECT_EQ(pixel(x, y), black ? 0U : ground) << x << ',' << y;
        }
      }
      if (!covered) {
        out.push_back(at);
      }
    }
    return out;
  }
};

TEST(GatewayExplored, WhatNobodyHasStoodOnIsCovered) {
  const overland_rig r;
  r.show(22, 4, 12);
  // The window stops at the sheet's edge: its top left is (0, 5).
  EXPECT_THAT(r.clear(), testing::ElementsAre((7U * 11U) + 4U));
  r.show(22, 4, 13);
  EXPECT_THAT(r.clear(),
              testing::ElementsAre((7U * 11U) + 4U, (8U * 11U) + 4U));
  // In the middle it follows the party: its top left is (3, 3).
  r.show(22, 8, 8);
  EXPECT_THAT(r.clear(), testing::ElementsAre((5U * 11U) + 5U, (9U * 11U) + 1U,
                                              (10U * 11U) + 1U));
}

TEST(GatewayExplored, NothingOutsideTheWindowIsTouched) {
  const overland_rig r;
  r.show(22, 4, 12);
  for (unsigned y = 0; y < 200; ++y) {
    for (unsigned x = 0; x < 320; ++x) {
      if (x < 24 || x >= 112 || y < 24 || y >= 112) {
        ASSERT_EQ(r.pixel(x, y), overland_rig::ground) << x << ',' << y;
      }
    }
  }
}

TEST(GatewayExplored, EachSheetIsAMapOfItsOwn) {
  const overland_rig r;
  r.show(22, 4, 12);
  r.show(23, 4, 12);
  r.show(23, 5, 12);
  const automap_record* first = r.box->automap().find_overland(6, 22);
  const automap_record* second = r.box->automap().find_overland(6, 23);
  ASSERT_NE(first, nullptr);
  ASSERT_NE(second, nullptr);
  EXPECT_FALSE(automap_state::seen(*first, 5, 12));
  EXPECT_TRUE(automap_state::seen(*second, 5, 12));
}

TEST(GatewayExplored, IndoorsNothingIsDrawnOrRecorded) {
  const overland_rig r;
  r.show(22, 4, 12);
  r.ground_everywhere();
  r.put_word(record_segment, area_3d, 1);
  r.step_on(geometry.segment, overland_rig::sheet_shown);
  EXPECT_EQ(r.clear().size(), 121U);
}

TEST(GatewayExplored, SwitchedOnAtThePartysBarItIsThere) {
  const overland_rig r;
  r.stand(22, 4, 12);
  r.ground_everywhere();
  r.data(overland_rig::data_sheet_in_window, 1);
  for (const bar_call_site& from : {overland_bar, walking_bar}) {
    r.ground_everywhere();
    r.box->automap().set_explored_signature(0);
    r.wait_at(from);
    EXPECT_EQ(r.clear().size(), 1U) << from.offset;
  }
  // Nothing has changed since, and the program is asked thousands of times.
  r.ground_everywhere();
  r.wait_at(overland_bar);
  EXPECT_EQ(r.clear().size(), 121U);
}

TEST(GatewayExplored, TheJournalsReaderClosedOverTheMapIsNoticed) {
  // The reader covers the window and has the program draw it again, through
  // calls that pass no point: the first look for a key after it covers what
  // nobody has stood on. While the reader is up nothing is drawn over it.
  const overland_rig r;
  r.show(22, 4, 12);
  r.box->journal().set_reader(journal_reader_mode::listing);
  r.ground_everywhere();
  r.wait_at(overland_bar);
  EXPECT_EQ(r.clear().size(), 121U);
  r.box->journal().set_reader(journal_reader_mode::closed);
  r.wait_at(overland_bar);
  EXPECT_EQ(r.clear().size(), 1U);
}

TEST(GatewayExplored, APictureAndAnotherBarAreLeftAlone) {
  const overland_rig r;
  r.stand(22, 4, 12);
  r.ground_everywhere();
  r.data(overland_rig::data_sheet_in_window, 1);
  r.wait_at(script_bar);
  EXPECT_EQ(r.clear().size(), 121U);
  r.data(overland_rig::data_sheet_in_window, 0);
  r.wait_at(overland_bar);
  EXPECT_EQ(r.clear().size(), 121U);
}

TEST(GatewayExplored, SetUpForAnEgaTheScreenIsThePrograms) {
  const overland_rig r;
  r.put_byte(bda::segment, bda::video_mode, 0x0D);
  r.show(22, 4, 12);
  EXPECT_EQ(r.clear().size(), 121U);
  EXPECT_EQ(r.box->automap().find_overland(6, 22), nullptr);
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

/// A record in the party's segment: its side, what it stands on and what is
/// left of it.
void lay_fighter(const gateway_rig& r, std::uint16_t at, std::uint8_t side,
                 std::uint8_t hp, std::uint16_t next) {
  r.put_byte(party_segment, up(at, record_side), side);
  r.put_byte(party_segment, up(at, record_held), 1);
  r.put_byte(party_segment, up(at, record_status), 0);
  r.put_byte(party_segment, up(at, record_hp), hp);
  r.put_word(party_segment, up(at, record_scratch), side == 0 ? 0 : 0x0040);
  r.put_word(party_segment, up(at, record_scratch + 2U),
             side == 0 ? 0 : scratch_segment);
  r.put_word(party_segment, up(at, record_next), next);
  r.put_word(party_segment, up(at, record_next + 2U),
             next == 0 ? 0 : party_segment);
}

/// A fight with one member (slot 1) and one enemy (slot 2), the window's
/// top-left at (20, 8), the member's turn.
void lay_fight(const gateway_rig& r) {
  constexpr std::uint8_t ground_open = 0x17;
  r.data(data_mode, 4);
  r.put_far(data_record, record_segment);
  r.put_far(data_combat_block, combat_segment);
  r.put_byte(combat_segment, 2, 20);
  r.put_byte(combat_segment, 3, 8);
  for (std::uint16_t i = 0; i < 50U * 25U; ++i) {
    r.put_byte(combat_segment, up(7, i), ground_open);
  }
  r.data(data_ground_cost + (ground_open * 4U), 1);
  // The count is the third byte of the entry no slot has.
  r.data(data_slot_squares + 2, 2);
  for (std::uint16_t slot = 1; slot <= 2; ++slot) {
    const auto at = static_cast<std::uint16_t>(slot * 0x200U);
    lay_fighter(r, at, static_cast<std::uint8_t>(slot - 1), 20, 0);
    r.put_byte(party_segment, at, 1);
    r.put_byte(party_segment, up(at, 1), static_cast<std::uint8_t>('@' + slot));
    r.put_byte(party_segment, up(at, record_computer),
               static_cast<std::uint8_t>(slot - 1));
    r.put_byte(party_segment, up(at, record_ac), 0x3C - 4);
    r.put_far(up(data_slot_records, slot * 4U), party_segment, at);
    const std::uint16_t square = up(data_slot_squares, slot * 4U);
    r.data(square, static_cast<std::uint8_t>(22 + slot));
    r.data(up(square, 1), 11);
    r.data(up(square, 2), static_cast<std::uint8_t>(slot));
    r.data(up(square, 3), 1);
  }
  r.put_far(data_current, party_segment, 0x0200);
}

TEST(GatewayScene, AFightReads) {
  const gateway_rig r;
  lay_fight(r);
  const scene s = r.read();
  ASSERT_EQ(r.trouble, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::combat);
  EXPECT_EQ(s.window_x, 20);
  EXPECT_EQ(s.window_y, 8);
  ASSERT_EQ(s.combatant_count, 2U);
  EXPECT_EQ(s.combatants[0].side, scene_side::party);
  EXPECT_TRUE(s.combatants[0].player);
  EXPECT_EQ(s.combatants[0].x, 23);
  EXPECT_EQ(s.combatants[0].hp, 20);
  EXPECT_EQ(s.combatants[0].ac, 4);
  EXPECT_EQ(s.combatants[1].side, scene_side::enemy);
  EXPECT_EQ(s.nearest, 1);
  EXPECT_TRUE(s.waiting);
}

TEST(GatewayScene, TheAimIsReadOutOfItsTwoFrames) {
  const gateway_rig r;
  lay_fight(r);
  r.enable("modern-controls");
  // From target to target: attacks allowed, the enemy, its range and the
  // bar's word.
  r.put_word(stack_segment, frame_base + 0x0A, 1);
  r.put_word(stack_segment, frame_base + 0x0E, 0x0400);
  r.put_word(stack_segment, frame_base + 0x10, party_segment);
  r.put_byte(stack_segment, frame_base - 0x31, 1);
  constexpr std::string_view bar = "Next Prev Manual Target Center Exit";
  r.put_byte(stack_segment, frame_base - 0x2A,
             static_cast<std::uint8_t>(bar.size()));
  for (std::size_t i = 0; i < bar.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(frame_base - 0x29 + i),
               static_cast<std::uint8_t>(bar[i]));
  }
  r.step_on(aim.segment, target_decided);
  scene s = r.read();
  ASSERT_TRUE(s.aim_kept);
  EXPECT_EQ(s.aim.mode, scene_aim_mode::target);
  EXPECT_EQ(s.aim.x, 24U);
  EXPECT_EQ(s.aim.y, 11U);
  EXPECT_EQ(s.aim.under, 1);
  EXPECT_EQ(s.aim.range, 1);
  EXPECT_TRUE(s.aim.target);
  r.step_on(aim.segment, target_returned);
  EXPECT_EQ(r.read().aim.mode, scene_aim_mode::none);

  // Manual: the cursor in the data segment, and Target only where the data
  // segment allows it as well as the line.
  r.put_word(stack_segment, frame_base + 0x12, 1);
  r.put_word(stack_segment, frame_base + 0x16, 0x0400);
  r.put_word(stack_segment, frame_base + 0x18, party_segment);
  r.put_byte(stack_segment, frame_base - 0x3B, 1);
  r.put_byte(stack_segment, frame_base - 0x3A, 1);
  r.data(data_manual_column, 24);
  r.data(data_manual_row, 11);
  for (const bool allowed : {false, true}) {
    r.data(data_target_allowed, allowed ? 1 : 0);
    r.step_on(aim.segment, manual_line_ends);
    r.step_on(aim.segment, manual_decided);
    s = r.read();
    EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
    EXPECT_EQ(s.aim.x, 24U);
    EXPECT_EQ(s.aim.y, 11U);
    EXPECT_EQ(s.aim.target, allowed);
    r.step_on(aim.segment, manual_returned);
    EXPECT_EQ(r.read().aim.mode, scene_aim_mode::none);
  }
}

// --- The cheats --------------------------------------------------------------

constexpr std::uint16_t damage_entry = 0x1087;
constexpr std::uint16_t end_check = 0x0BBC;
constexpr std::uint16_t data_side_counts = 0x824C;

TEST(GatewayCheats, InvulnerableZeroesAPartyMembersDamageAndNoEnemys) {
  const gateway_rig r;
  r.enable("cheat-invulnerable");
  for (const auto& [side, left] :
       {std::pair<std::uint8_t, std::uint16_t>{0, 0}, {1, 7}}) {
    lay_fighter(r, 0x0200, side, 20, 0);
    r.put_word(stack_segment, stack_top + 4, 7);
    r.put_word(stack_segment, stack_top + 6, 0x0200);
    r.put_word(stack_segment, stack_top + 8, party_segment);
    r.step_on(image_load_segment, damage_entry);
    EXPECT_EQ(r.word(stack_segment, stack_top + 4), left);
  }
}

TEST(GatewayCheats, KillAllDownsTheEnemiesAtTheEndCheck) {
  const gateway_rig r;
  r.enable("cheat-kill-all");
  ASSERT_EQ(r.box->seams().pull("cheat-kill-all", r.box->time()),
            seam_reason::none);
  r.data(data_mode, 4);
  r.put_far(data_head, party_segment, 0x0200);
  r.data(data_side_counts, 1);
  r.data(data_side_counts + 1, 1);
  lay_fighter(r, 0x0200, 0, 20, 0x0400);
  lay_fighter(r, 0x0400, 1, 9, 0);
  r.step_on(fight.segment, end_check);
  EXPECT_EQ(r.byte(party_segment, 0x0400 + record_status), 6U);
  EXPECT_EQ(r.byte(party_segment, 0x0400 + record_held), 0U);
  EXPECT_EQ(r.byte(party_segment, 0x0400 + record_hp), 0U);
  EXPECT_EQ(r.byte(gateway_rig::dgroup(), data_side_counts + 1), 0U);
  EXPECT_EQ(r.byte(party_segment, 0x0200 + record_hp), 20U);
}

TEST(GatewayCheats, KillAllClearsTheMapOfAFightThatGoesOn) {
  constexpr std::uint16_t slot_records = 0x7FF0;
  constexpr std::uint16_t slot_squares = 0x795E;
  constexpr std::uint16_t square_slots = 0x7B12;
  constexpr std::uint16_t walk_off = 0x402;
  constexpr std::uint16_t area_segment = 0x6400;
  for (const std::uint16_t goes_on : std::array<std::uint16_t, 2>{0, 1}) {
    const gateway_rig r;
    r.enable("cheat-kill-all");
    ASSERT_EQ(r.box->seams().pull("cheat-kill-all", r.box->time()),
              seam_reason::none);
    r.data(data_mode, 4);
    r.put_far(data_record, area_segment, 0);
    r.put_word(area_segment, walk_off, goes_on);
    r.put_far(data_head, party_segment, 0x0200);
    r.data(data_side_counts, 1);
    r.data(data_side_counts + 1, 1);
    lay_fighter(r, 0x0200, 0, 20, 0x0400);
    lay_fighter(r, 0x0400, 1, 9, 0);
    r.data(slot_squares + 2, 2);
    for (const std::uint16_t slot : std::array<std::uint16_t, 2>{1, 2}) {
      r.put_far(static_cast<std::uint16_t>(slot_records + (slot * 4)),
                party_segment, static_cast<std::uint16_t>(slot * 0x0200));
      r.data(static_cast<std::uint16_t>(slot_squares + (slot * 4) + 3), 1);
      r.data(static_cast<std::uint16_t>(square_slots + (slot * 51)),
             static_cast<std::uint8_t>(slot));
    }
    r.step_on(fight.segment, end_check);
    const std::uint16_t ds = gateway_rig::dgroup();
    EXPECT_EQ(r.byte(ds, slot_squares + 4 + 3), 1U);
    EXPECT_EQ(r.byte(ds, square_slots + 51), 1U);
    EXPECT_EQ(r.byte(ds, slot_squares + 8 + 3), goes_on == 1 ? 0U : 1U);
    EXPECT_EQ(r.byte(ds, square_slots + 102), goes_on == 1 ? 0U : 2U);
  }
}

TEST(GatewayCheats, WoundPartyLeavesThePartyOnOneAtCamp) {
  const gateway_rig r;
  r.enable("cheat-wound-party");
  ASSERT_EQ(r.box->seams().pull("cheat-wound-party", r.box->time()),
            seam_reason::none);
  r.data(data_mode, 2);
  r.put_far(data_head, party_segment, 0x0200);
  lay_fighter(r, 0x0200, 0, 30, 0x0400);
  lay_fighter(r, 0x0400, 0, 12, 0);
  r.step_on(0x2000, 0);
  EXPECT_EQ(r.byte(party_segment, 0x0200 + record_hp), 1U);
  EXPECT_EQ(r.byte(party_segment, 0x0400 + record_hp), 1U);
}

// --- The question after the demonstration ------------------------------------

TEST(GatewayCodeWheel, TheQuestionIsAskedOnceAndSteppedOverAfter) {
  constexpr module_at question{.word = 0x480, .segment = 0x5C40};
  constexpr std::uint16_t verdict = 0x0354;
  constexpr std::uint16_t asks = 0x034D;
  constexpr std::uint16_t asked = 0x0352;
  constexpr std::uint16_t stub_paragraph = 0x0047;
  constexpr std::uint16_t stub_entry = 0x0025;

  const gateway_rig r;
  r.enable("code-wheel");
  r.put_word(image_load_segment, question.word, question.segment);
  const cpu::registers& regs = r.box->processor().regs();
  r.put_word(image_load_segment, asks + 1, stub_entry);
  r.put_word(image_load_segment, asks + 3,
             static_cast<std::uint16_t>(image_load_segment + stub_paragraph));
  r.put_byte(image_load_segment, asked, 0xF4);

  // Unanswered, the call is the program's; and a wrong word is no answer.
  r.step_on(image_load_segment, asks);
  EXPECT_LT(regs.ip, asked);
  for (const bool right : {false, true}) {
    r.stand_on(question.segment, verdict);
    r.box->processor().regs().set_flag(cpu::flag::zf, right);
    r.box->step();
    EXPECT_EQ(r.box->seams().code_wheel_answered(), right);
  }

  // From then on the program goes on as after a right one.
  r.step_on(image_load_segment, asks);
  EXPECT_EQ(regs[cpu::sreg::cs], image_load_segment);
  EXPECT_GE(regs.ip, asked);

  // A call to anywhere else is left alone.
  r.put_word(image_load_segment, asks + 1, stub_entry + 5);
  r.step_on(image_load_segment, asks);
  EXPECT_LT(regs.ip, asked);
}

}  // namespace
}  // namespace amberfolio::machine
