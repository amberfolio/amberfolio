// SPDX-License-Identifier: AGPL-3.0-only
//
// Every seam and read on Champions of Krynn, over one rig: the points each
// has, and what its handler leaves at the ones this program's facts decide.
// Each test stands the processor on a point (a HLT there, so the step is the
// arrival and nothing else). The lettering and the message pause are in
// their own suites, which take a program's facts as a row.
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
#include "amberfolio/machine/text_entry.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::string_view champions_fingerprint =
    "e51d88ecef07cffe4a14036de3dbdc6ce7e7ff0db7482f3771d6f99eb7bbb956";

/// An overlay's load-segment word, and where this test puts the overlay.
struct module_at {
  std::uint16_t word;
  std::uint16_t segment;
};
constexpr module_at temple{.word = 0x450, .segment = 0x5C00};
constexpr module_at treasure{.word = 0x480, .segment = 0x5C40};
constexpr module_at shop{.word = 0x4B0, .segment = 0x5C80};
constexpr module_at script{.word = 0x4F0, .segment = 0x5D00};
constexpr module_at fight{.word = 0x590, .segment = 0x5E00};
constexpr module_at aim{.word = 0x890, .segment = 0x5F00};
constexpr module_at adventure{.word = 0x930, .segment = 0x6400};
constexpr module_at camp{.word = 0x9B0, .segment = 0x6500};
constexpr module_at slots{.word = 0x9F0, .segment = 0x6800};
constexpr module_at view{.word = 0xA90, .segment = 0x6B00};
constexpr module_at summary{.word = 0xE70, .segment = 0x6F00};
constexpr module_at menu{.word = 0xFE0, .segment = 0x7300};

/// Calls of the menu-bar routine, each by the far return it leaves.
struct bar_call_site {
  module_at module;
  std::uint16_t offset;
};
constexpr bar_call_site list_bar{.module = menu, .offset = 0x15D2};
constexpr bar_call_site yes_no{.module = menu, .offset = 0x17CC};
constexpr bar_call_site script_bar{.module = script, .offset = 0x18EC};
constexpr bar_call_site party_bar{.module = adventure, .offset = 0x0A51};
constexpr bar_call_site walking_bar{.module = adventure, .offset = 0x0BC4};
constexpr bar_call_site overland_bar{.module = adventure, .offset = 0x0DAA};
constexpr bar_call_site camp_bar{.module = camp, .offset = 0x2D03};
constexpr bar_call_site slot_bar{.module = slots, .offset = 0x2327};
constexpr bar_call_site picker_bar{.module = view, .offset = 0x3714};
constexpr bar_call_site temple_bar{.module = temple, .offset = 0x0F54};
constexpr bar_call_site take_bar{.module = treasure, .offset = 0x1050};
constexpr bar_call_site shop_bar{.module = shop, .offset = 0x08C5};
constexpr bar_call_site fight_bar{.module = fight, .offset = 0x0100};

/// The resident image's points.
constexpr std::uint16_t key_pending = 0x991D;
constexpr std::uint16_t key_read = 0x992F;
constexpr std::uint16_t region_clear = 0x1A66;
constexpr std::uint16_t text_clear = 0x5D70;
constexpr std::uint16_t screen_clear = 0x5C44;
constexpr std::uint16_t message_box = 0x56BC;
constexpr std::uint16_t editor_entry = 0x5949;
constexpr std::uint16_t editor_return = 0x5AE6;
constexpr std::uint16_t row_write = 0x5FFF;
constexpr std::uint16_t string_glyph_return = 0x55DA;
constexpr std::uint16_t damage_entry = 0x0F07;

/// Overlays' points.
constexpr std::uint16_t bar_entry = 0x03E2;
constexpr std::uint16_t bar_cut = 0x043F;
constexpr std::uint16_t bar_read = 0x05B8;
constexpr std::uint16_t bar_group_call = 0x028A;
constexpr std::uint16_t bar_rest_call = 0x0322;
constexpr std::uint16_t list_row_call = 0x0FC5;
constexpr std::uint16_t roster_drawn = 0x097F;
constexpr std::uint16_t roster_row_cleared = 0x087E;
constexpr std::uint16_t roster_heading = 0x0845;
constexpr std::uint16_t roster_selected_call = 0x08A1;
constexpr std::uint16_t end_check = 0x0B6D;

/// The data segment.
constexpr std::uint16_t dgroup_paragraphs = 0xBC6;
constexpr std::uint16_t data_mode = 0x4B49;
constexpr std::uint16_t data_in_transition = 0x43B9;
constexpr std::uint16_t data_disk = 0x5782;
constexpr std::uint16_t data_area = 0x8846;
constexpr std::uint16_t data_x = 0x6D85;
constexpr std::uint16_t data_y = 0x6D86;
constexpr std::uint16_t data_facing = 0x6D87;
constexpr std::uint16_t data_wall_set = 0x6D86;
constexpr std::uint16_t data_map = 0x6D7C;
constexpr std::uint16_t data_record = 0x4B28;
constexpr std::uint16_t data_current = 0x6096;
constexpr std::uint16_t data_head = 0x609A;
constexpr std::uint16_t data_overhead_view = 0x6D84;
constexpr std::uint16_t data_side_counts = 0x6B2C;
constexpr std::uint16_t area_column = 0x186;
constexpr std::uint16_t area_row = 0x188;
constexpr std::uint16_t area_geo = 0x18A;
constexpr std::uint16_t area_3d = 0x1CC;
constexpr std::uint16_t area_overland = 0x3EE;
constexpr std::uint16_t area_turn = 0x3FE;

/// A record.
constexpr std::uint16_t record_next = 0x17F;
constexpr std::uint16_t record_scratch = 0x183;
constexpr std::uint16_t record_status = 0x188;
constexpr std::uint16_t record_held = 0x189;
constexpr std::uint16_t record_side = 0x18A;
constexpr std::uint16_t record_computer = 0x18B;
constexpr std::uint16_t record_ac = 0x18D;
constexpr std::uint16_t record_hp = 0x197;

/// The fight's grid.
constexpr std::uint16_t data_slot_records = 0x68D1;
constexpr std::uint16_t data_slot_squares = 0x623F;
constexpr std::uint16_t data_combat_block = 0x6A2E;
constexpr std::uint16_t data_ground_cost = 0x1EE4;
constexpr std::uint8_t ground_open = 0x17;

/// The aim's two routines (overlay 14).
constexpr std::uint16_t target_decided = 0x3185;
constexpr std::uint16_t target_returned = 0x320D;
constexpr std::uint16_t manual_line_ends = 0x356A;
constexpr std::uint16_t manual_decided = 0x370F;
constexpr std::uint16_t manual_returned = 0x376D;
constexpr std::uint16_t data_manual_column = 0x71A3;
constexpr std::uint16_t data_manual_row = 0x71A4;

constexpr std::uint16_t record_segment = 0x4000;
constexpr std::uint16_t map_segment = 0x4100;
constexpr std::uint16_t combat_segment = 0x4200;
constexpr std::uint16_t string_segment = 0x4400;
constexpr std::uint16_t scratch_segment = 0x4600;
constexpr std::uint16_t party_segment = 0x4800;
constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t frame_base = 0x0600;
constexpr std::uint16_t stack_top = 0x0300;

constexpr std::uint16_t ring_first = 0x1E;
constexpr std::uint16_t ring_home = 0x4700;
constexpr std::uint16_t ring_end = 0x4F00;
constexpr std::uint16_t ring_up = 0x4800;
constexpr std::uint16_t ring_down = 0x5000;
constexpr std::uint16_t ring_escape = 0x011B;
constexpr std::uint16_t ring_no = 0x1C4E;
constexpr std::uint16_t ring_exit = 0x1C45;
constexpr std::uint16_t ring_3 = 0x0433;
constexpr std::uint16_t ring_tab = 0x0F09;

[[nodiscard]] sha256_digest champions_digest() {
  sha256_digest digest;
  EXPECT_TRUE(parse_digest(champions_fingerprint, digest));
  return digest;
}

[[nodiscard]] constexpr std::uint16_t up(std::uint16_t offset, unsigned by) {
  return static_cast<std::uint16_t>(offset + by);
}

struct champions_rig {
  champions_rig() : box(std::make_unique<machine>(memory_layout::pc)) {
    video = std::make_unique<ega>(*box);
    box->attach(*video);
    box->write_port8(ega::sequencer_index_port, 2);
    box->write_port8(ega::sequencer_data_port, 0x0F);
    put_byte(bda::segment, bda::video_mode, 0x0D);
    box->seams().loaded(champions_digest(), image_load_segment);
    for (const module_at& m : {temple, treasure, shop, script, fight, aim,
                               adventure, camp, slots, view, summary, menu}) {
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
    return points_on(*found, champions_digest());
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

  /// `key` at the head of the ring as the menu-bar routine is about to read
  /// it for `from`: what the head holds after the step.
  [[nodiscard]] std::uint16_t press(std::uint16_t key,
                                    const bar_call_site& from) const {
    put_word(stack_segment, frame_base + 2, from.offset);
    put_word(stack_segment, frame_base + 4, from.module.segment);
    put_word(bda::segment, bda::keyboard_buffer_head, ring_first);
    put_word(bda::segment, bda::keyboard_buffer_tail, ring_first + 2);
    put_word(bda::segment, ring_first, key);
    step_on(menu.segment, bar_read);
    return word(bda::segment, word(bda::segment, bda::keyboard_buffer_head));
  }

  /// A party on (x, y) in `area` of disk `disk`, on geometry block `geo`.
  void grid(std::uint8_t disk, std::uint8_t area, std::uint8_t geo,
            std::uint8_t x, std::uint8_t y, std::uint8_t facing) const {
    data(data_mode, 4);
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
    std::string text(scene_json(now, {}) + 1, '\0');
    text.resize(scene_json(now, text));
    return text;
  }

  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
  mutable scene_trouble trouble{scene_trouble::none};
};

// --- What is available -------------------------------------------------------

TEST(ChampionsSeams, AreTheOnesWithPointsOfTheirOwn) {
  const champions_rig r;
  for (const auto& [id, count] :
       {std::pair<std::string_view, std::size_t>{"automap", 7},
        {"journal", 8},
        // Home and End 1, Escape 1, hero keys 5, the selection block 12,
        // text entry 2, aim watch 5.
        {"modern-controls", 26},
        {"font-sans", 1},
        {"font-chisel", 1},
        {"message-pause", 6},
        {"story-mode", 5},
        {"code-wheel", 2}}) {
    const seam_definition* found = r.box->seams().find(id);
    ASSERT_NE(found, nullptr) << id;
    const std::span<const seam_point> mine =
        points_on(*found, champions_digest());
    EXPECT_EQ(mine.size(), count) << id;
    EXPECT_NE(mine.data(), found->points.data()) << id;
    for (const seam_point& p : mine) {
      EXPECT_NE(p.run, nullptr) << id;
    }
    EXPECT_EQ(r.box->seams().enable(id), seam_reason::none) << id;
    EXPECT_EQ(r.box->seams().disable(id), seam_reason::none) << id;
  }
}

TEST(ChampionsSeams, WhatTheProgramDoesItselfIsNotOffered) {
  const champions_rig r;
  for (const std::string_view id :
       {"quick-steps", "encamp-fix", "explored", "fanfare"}) {
    EXPECT_NE(r.box->seams().enable(id), seam_reason::none) << id;
  }
}

// --- The question at the tenth save ------------------------------------------

TEST(ChampionsCodeWheel, TheSavesQuestionIsAskedOnceAndSteppedOverAfter) {
  constexpr std::uint16_t verdict = 0x05EA;
  constexpr std::uint16_t asks = 0x2D41;
  constexpr std::uint16_t answered = 0x2D4E;
  constexpr std::uint16_t to_the_question = 0xD631;  // 0x2D45 to 0x0376

  const champions_rig r;
  r.enable("code-wheel");
  const cpu::registers& regs = r.box->processor().regs();
  r.put_byte(camp.segment, answered, 0xF4);

  // Unanswered, the camp's call is the program's.
  r.put_word(camp.segment, asks + 2, to_the_question);
  r.step_on(camp.segment, asks);
  EXPECT_LT(regs.ip, answered);

  // A wrong word is not an answer.
  r.stand_on(camp.segment, verdict);
  r.box->processor().regs().set_flag(cpu::flag::zf, false);
  r.box->step();
  EXPECT_FALSE(r.box->seams().code_wheel_answered());
  r.stand_on(camp.segment, verdict);
  r.box->processor().regs().set_flag(cpu::flag::zf, true);
  r.box->step();
  EXPECT_TRUE(r.box->seams().code_wheel_answered());

  // From then on the camp goes on as after a right one.
  r.step_on(camp.segment, asks);
  EXPECT_EQ(regs[cpu::sreg::cs], camp.segment);
  EXPECT_GE(regs.ip, answered);

  // A call to anywhere else is left alone.
  r.put_word(camp.segment, asks + 2, to_the_question + 2);
  r.step_on(camp.segment, asks);
  EXPECT_LT(regs.ip, answered);
}

// --- modern-controls ---------------------------------------------------------

TEST(ChampionsControls, HomeAndEndAreUpAndDownAtAListAndAPartysBar) {
  const champions_rig r;
  r.enable("modern-controls");
  for (const bar_call_site& from : {list_bar, party_bar, camp_bar, script_bar,
                                    temple_bar, take_bar, shop_bar}) {
    EXPECT_EQ(r.press(ring_home, from), ring_up) << from.offset;
    EXPECT_EQ(r.press(ring_end, from), ring_down) << from.offset;
    EXPECT_EQ(r.press(ring_up, from), ring_up) << from.offset;
  }
  EXPECT_EQ(r.press(ring_home, fight_bar), ring_home);
  EXPECT_EQ(r.press(ring_home, overland_bar), ring_home) << "a walk northwest";
}

TEST(ChampionsControls, HomeAndEndSelectAMemberOnTheWalk) {
  const champions_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 3);
  EXPECT_NE(r.press(ring_end, walking_bar), ring_end);
  EXPECT_EQ(r.selected(), 0U);
  EXPECT_EQ(r.press(ring_up, walking_bar), ring_up) << "a step, not a member";
  EXPECT_EQ(r.selected(), 0U);
}

TEST(ChampionsControls, TheSaveSlotsBarSelectsAMemberOnlyFromCamp) {
  const champions_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 1);
  r.data(data_mode, 0);
  EXPECT_EQ(r.press(ring_down, slot_bar), ring_down);
  EXPECT_EQ(r.selected(), 1U);
  r.data(data_mode, 2);
  EXPECT_NE(r.press(ring_down, slot_bar), ring_down);
  EXPECT_EQ(r.selected(), 2U);
}

TEST(ChampionsControls, EscapeIsNoAtAQuestionAndExitOnAWalk) {
  const champions_rig r;
  EXPECT_EQ(r.press(ring_escape, walking_bar), ring_escape) << "off";
  r.enable("modern-controls");
  EXPECT_EQ(r.press(ring_escape, yes_no), ring_no);
  EXPECT_EQ(r.press(ring_escape, walking_bar), ring_exit);
  EXPECT_EQ(r.press(ring_escape, overland_bar), ring_exit);
  EXPECT_EQ(r.press(ring_escape, party_bar), ring_escape);
  EXPECT_EQ(r.press(ring_escape, camp_bar), ring_escape)
      << "the program's own Exit";
}

TEST(ChampionsControls, ADigitAtThePickerSelectsThatMember) {
  const champions_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 1);
  EXPECT_EQ(r.press(ring_3, party_bar), ring_3);
  EXPECT_EQ(r.press(ring_3, picker_bar), ring_up);
  EXPECT_EQ(r.selected(), 3U) << "the Up it reads steps back to the third";
}

TEST(ChampionsControls, ThePartyMenusRosterDrawsTheNumbers) {
  constexpr std::uint16_t glyph_paragraph = 0x521;
  constexpr std::uint16_t glyph_offset = 0x01DF;
  const champions_rig r;
  r.enable("modern-controls");
  r.lay_party(4, 0);
  // The drawer's column at BP-5, row at BP-6, the heading's copy at BP-0Eh.
  r.put_byte(stack_segment, frame_base - 5, 0x01);
  r.put_byte(stack_segment, frame_base - 6, 2);
  const std::array<std::uint8_t, 7> heading{6, 'Q', 'R', ' ', ' ', 'S', 'T'};
  for (std::size_t i = 0; i < heading.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(frame_base - 0x0E + i),
               heading[i]);
  }
  r.step_on(summary.segment, roster_heading);
  r.put_byte(stack_segment, frame_base - 5, 0x01);
  r.put_byte(stack_segment, frame_base - 6, 6);
  r.put_word(stack_segment, frame_base - 4, 0x0400);
  r.put_word(stack_segment, frame_base - 2, party_segment);
  r.put_byte(static_cast<std::uint16_t>(image_load_segment + glyph_paragraph),
             glyph_offset, 0x90);
  r.step_on(summary.segment, roster_row_cleared);
  EXPECT_EQ(r.byte(stack_segment, frame_base - 5), 0x03)
      << "the name moves two columns right";
  const cpu::registers& regs = r.box->processor().regs();
  EXPECT_EQ(regs[cpu::sreg::cs], image_load_segment + glyph_paragraph);
  EXPECT_EQ(r.word(stack_segment, up(regs[cpu::reg16::sp], 6)), '3');
}

/// The bar leaf's frame for one character of `Save View`, its first word
/// lit, and the glyph call the leaf makes for it.
void lay_bar_call(const champions_rig& r, std::uint8_t index, std::uint8_t ink,
                  std::uint8_t paper) {
  constexpr std::uint16_t caller = 0x0C00;
  constexpr std::string_view bar = "Save View";
  r.put_word(stack_segment, frame_base + 6, caller);
  r.put_byte(stack_segment, frame_base + 8, 1);
  r.put_byte(stack_segment, frame_base - 1, index);
  r.put_word(stack_segment, caller + 2, 0x0100);
  r.put_word(stack_segment, caller + 4, menu.segment);
  r.put_byte(stack_segment, caller + 0x0E, 0x0F);
  r.put_byte(stack_segment, caller + 0x10, 0x0A);
  r.put_byte(stack_segment, caller - 0x68,
             static_cast<std::uint8_t>(bar.size()));
  for (std::size_t i = 0; i < bar.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(caller - 0x52 + i),
               static_cast<std::uint8_t>(bar[i]));
  }
  constexpr std::array<std::uint8_t, 4> groups{1, 4, 6, 9};
  for (std::size_t i = 0; i < groups.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(caller - 0x91 + i),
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

TEST(ChampionsControls, TheLitWordIsDrawnWhiteForTheBlock) {
  const champions_rig r;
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

/// The blitter's row of a string's glyph, drawn in `colour` for a caller
/// that returns to `from`: AH after the row write's point.
[[nodiscard]] std::uint8_t string_row(const champions_rig& r,
                                      std::uint16_t colour,
                                      std::uint16_t segment,
                                      std::uint16_t from) {
  constexpr std::uint16_t blitter = frame_base + 0x40;
  constexpr std::uint16_t drawer = frame_base + 0x80;
  r.put_word(stack_segment, frame_base, blitter);
  r.put_word(stack_segment, blitter, drawer);
  r.put_word(stack_segment, blitter + 2, string_glyph_return);
  r.put_word(stack_segment, blitter + 4, image_load_segment);
  r.put_word(stack_segment, drawer, 0);
  r.put_word(stack_segment, drawer + 2, from);
  r.put_word(stack_segment, drawer + 4, segment);
  r.put_word(stack_segment, drawer + 0x0C, colour);
  r.stand_on(image_load_segment, row_write);
  r.box->processor().regs().set(cpu::reg8::ah, 0x3C);
  r.box->step();
  return r.box->processor().regs().get(cpu::reg8::ah);
}

TEST(ChampionsControls, ASelectedRowAndMemberAreBlocks) {
  const champions_rig r;
  r.enable("modern-controls");
  for (const auto& [segment, call] :
       {std::pair<std::uint16_t, std::uint16_t>{menu.segment, list_row_call},
        {summary.segment, roster_selected_call}}) {
    EXPECT_EQ(string_row(r, 0x0F, segment, up(call, 5)), 0xC3) << call;
    EXPECT_EQ(string_row(r, 0x0B, segment, up(call, 5)), 0x3C) << call;
  }
  EXPECT_EQ(string_row(r, 0x0F, menu.segment, 0x0100), 0x3C)
      << "white from a call nobody named";
}

TEST(ChampionsControls, NotesTheLineEditorFromEntryToReturn) {
  const champions_rig r;
  EXPECT_EQ(text_entry_now(*r.box), text_entry::unknown);
  r.enable("modern-controls");
  r.step_on(image_load_segment, editor_entry);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::reading);
  r.step_on(image_load_segment, editor_return);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
}

// --- The cheats --------------------------------------------------------------

void lay_fighter(const champions_rig& r, std::uint16_t at, std::uint8_t side,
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

TEST(ChampionsCheats, InvulnerableZeroesAPartyMembersDamageAndNoEnemys) {
  const champions_rig r;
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

TEST(ChampionsCheats, KillAllDownsTheEnemiesAtTheEndCheck) {
  const champions_rig r;
  r.enable("cheat-kill-all");
  ASSERT_EQ(r.box->seams().pull("cheat-kill-all", r.box->time()),
            seam_reason::none);
  r.data(data_mode, 5);
  r.put_far(data_head, party_segment, 0x0200);
  r.data(data_side_counts, 1);
  r.data(data_side_counts + 1, 1);
  lay_fighter(r, 0x0200, 0, 20, 0x0400);
  lay_fighter(r, 0x0400, 1, 9, 0);
  r.step_on(fight.segment, end_check);
  EXPECT_EQ(r.byte(party_segment, 0x0400 + record_status), 6U);
  EXPECT_EQ(r.byte(party_segment, 0x0400 + record_held), 0U);
  EXPECT_EQ(r.byte(party_segment, 0x0400 + record_hp), 0U);
  EXPECT_EQ(r.byte(champions_rig::dgroup(), data_side_counts + 1), 0U);
  EXPECT_EQ(r.byte(party_segment, 0x0200 + record_hp), 20U);
}

TEST(ChampionsCheats, WoundPartyLeavesThePartyOnOneAtCamp) {
  const champions_rig r;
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

// --- The journal -------------------------------------------------------------

/// A line printed into the message box: `begins` is the flag's low byte,
/// and the high byte is what the caller's AH held.
void print(const champions_rig& r, std::string_view what, bool begins) {
  constexpr std::uint16_t where = 0x0100;
  r.put_word(stack_segment, stack_top + 4, where);
  r.put_word(stack_segment, stack_top + 6, string_segment);
  r.put_word(stack_segment, stack_top + 8, begins ? 0xFF01 : 0xFF00);
  r.put_byte(string_segment, where, static_cast<std::uint8_t>(what.size()));
  for (std::size_t i = 0; i < what.size(); ++i) {
    r.put_byte(string_segment, static_cast<std::uint16_t>(where + 1 + i),
               static_cast<std::uint8_t>(what[i]));
  }
  r.step_on(image_load_segment, message_box);
}

TEST(ChampionsJournal, EntriesAndTavernTalesAreLoggedWhereTheyArePrinted) {
  const champions_rig r;
  r.enable("journal");
  // The number in a piece of its own, the word and the number in one, and
  // the two words of the section apart.
  print(r, "YOU HAVE HEARD TAVERN TALE NUMBER ", true);
  print(r, "8", false);
  print(r, "A PAGE, KEPT AS JOURNAL ENTRY 72.", true);
  print(r, "PAPERS, KEPT AS JOURNAL", true);
  print(r, " ENTRY 37.", false);
  const auto seen = r.box->journal().seen();
  ASSERT_EQ(seen.size(), 3U) << "the newest first";
  EXPECT_EQ(seen[2].what.kind, journal_kind::tale);
  EXPECT_EQ(seen[2].what.number, 8U);
  EXPECT_EQ(seen[1].what.kind, journal_kind::entry);
  EXPECT_EQ(seen[1].what.number, 72U);
  EXPECT_EQ(seen[0].what.number, 37U);
}

/// The party's bar cut into groups in the routine's frame.
void cut_the_partys_bar(const champions_rig& r) {
  constexpr std::string_view bar = "Move Area Cast View Encamp Search Look";
  constexpr std::array<std::uint8_t, 14> ends{1,  4,  6,  9,  11, 14, 16,
                                              19, 21, 26, 28, 33, 35, 38};
  constexpr std::uint16_t copy = frame_base - 0x53;
  constexpr std::uint16_t table = frame_base - 0x93;
  r.put_byte(stack_segment, copy, static_cast<std::uint8_t>(bar.size()));
  for (std::size_t i = 0; i < bar.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(copy + 1 + i),
               static_cast<std::uint8_t>(bar[i]));
  }
  r.put_byte(stack_segment, table + 1, 7);
  for (std::size_t i = 0; i < ends.size(); ++i) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(table + 2 + i),
               ends[i]);
  }
  r.put_word(stack_segment, frame_base + 2, party_bar.offset);
  r.put_word(stack_segment, frame_base + 4, party_bar.module.segment);
  r.step_on(menu.segment, bar_cut);
}

[[nodiscard]] std::string bar_copy(const champions_rig& r) {
  constexpr std::uint16_t copy = frame_base - 0x53;
  std::string out;
  for (unsigned i = 1; i <= r.byte(stack_segment, copy); ++i) {
    out += static_cast<char>(r.byte(stack_segment, up(copy, i)));
  }
  return out;
}

TEST(ChampionsJournal, NotesTakesAreasPlaceAndOpensTheLog) {
  const champions_rig r;
  r.enable("journal");
  cut_the_partys_bar(r);
  EXPECT_EQ(bar_copy(r), "Move Notes Cast View Encamp Search Look");
  EXPECT_EQ(r.byte(stack_segment, frame_base - 0x92), 7U);
  r.stand_on(adventure.segment, party_bar.offset);
  r.put_byte(stack_segment, frame_base - 4, 0);
  r.box->processor().regs().set(cpu::reg8::al, 'N');
  r.box->step();
  EXPECT_EQ(r.box->journal().reader(), journal_reader_mode::listing);
}

TEST(ChampionsJournal, WithTheOverheadViewUpTheBarIsThePrograms) {
  const champions_rig r;
  r.enable("journal");
  r.data(data_overhead_view, 1);
  cut_the_partys_bar(r);
  EXPECT_EQ(bar_copy(r), "Move Area Cast View Encamp Search Look");
}

// --- The automap -------------------------------------------------------------

/// The bar routine's entry, called from `from`.
void put_up_the_bar(const champions_rig& r, const bar_call_site& from) {
  r.put_word(stack_segment, stack_top, from.offset);
  r.put_word(stack_segment, stack_top + 2, from.module.segment);
  r.step_on(menu.segment, bar_entry);
}

void poll(const champions_rig& r, unsigned times) {
  for (unsigned i = 0; i < times; ++i) {
    r.step_on(image_load_segment, key_pending);
  }
}

TEST(ChampionsAutomap, ItsPointsAreCursesWithTheBarRoutinesOwnEntry) {
  const champions_rig r;
  const std::span<const seam_point> mine = r.points("automap");
  const std::array<std::uint16_t, 7> offsets{
      key_pending,  key_read,     region_clear, text_clear,
      screen_clear, roster_drawn, bar_entry};
  ASSERT_EQ(mine.size(), offsets.size());
  for (std::size_t i = 0; i < offsets.size(); ++i) {
    EXPECT_EQ(mine[i].offset, offsets[i]) << i;
    EXPECT_EQ(mine[i].module.is_resident_image(), i < 5) << i;
  }
}

TEST(ChampionsAutomap, TabPutsUpThePanelAtThePartysBar) {
  const champions_rig r;
  r.enable("automap");
  r.grid(1, 32, 32, 7, 15, 0);
  put_up_the_bar(r, party_bar);
  EXPECT_TRUE(r.box->automap().at_command_bar());
  r.put_word(bda::segment, ring_first, ring_tab);
  r.put_word(bda::segment, bda::keyboard_buffer_tail, ring_first + 2);
  poll(r, 6);
  EXPECT_TRUE(r.box->automap().panel_on_screen());
  const automap_record* map = r.box->automap().find(1, 32, 32);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 7, 15));
}

TEST(ChampionsAutomap, TheCitysKeepIsOnTheCitysMap) {
  // Two scripts run on one grid, the city's and its keep's.
  const champions_rig r;
  r.enable("automap");
  for (const std::uint8_t area : std::array<std::uint8_t, 2>{97, 98}) {
    r.grid(3, area, 97, 5, 5, 0);
    put_up_the_bar(r, party_bar);
    poll(r, 8);
  }
  EXPECT_NE(r.box->automap().find(3, 97, 97), nullptr);
  EXPECT_EQ(r.box->automap().find(3, 98, 97), nullptr);
}

TEST(ChampionsAutomap, ABlockOfTwoSetsServesTheNextSlotsDoorsToo) {
  // Block 19 fills two slots and names only the first: its fourth face is a
  // door, and so is the first of its second set. The seventh is not.
  const champions_rig r;
  constexpr unsigned cell = (3U * 16U) + 3U;
  for (const auto& [face, said] :
       {std::pair<std::uint8_t, std::string_view>{4, "door"},
        {6, "door"},
        {7, "opening"}}) {
    r.grid(2, 64, 64, 3, 3, 0);
    r.put_word(champions_rig::dgroup(), data_wall_set + 4, 19);
    r.put_byte(map_segment, cell, static_cast<std::uint8_t>(face << 4U));
    r.put_byte(map_segment, 0x300 + cell, 1);
    const std::string json = r.json();
    EXPECT_NE(json.find(R"("ahead":")" + std::string(said) + '"'),
              std::string::npos)
        << unsigned{face} << ' ' << json;
  }
}

// --- The scene ---------------------------------------------------------------

TEST(ChampionsScene, SaysWhereThePartyIsAndNamesThePlace) {
  const champions_rig r;
  r.grid(1, 32, 32, 7, 15, 0);
  const scene s = r.read();
  ASSERT_EQ(r.trouble, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.x, 7U);
  EXPECT_EQ(s.y, 15U);
  EXPECT_FALSE(s.numbered);
  EXPECT_NE(r.json().find(R"("zone":"THROTL")"), std::string::npos);

  // The outpost is a menu: the grid and the square are the last place's.
  r.grid(1, 17, 32, 7, 13, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  r.grid(1, 32, 32, 7, 15, 0);
  r.data(data_in_transition, 1);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

TEST(ChampionsScene, WhereTheScriptTurnsTheGridTheLinesFacingIsTurned) {
  // Two quarter turns, and the square is still the stored one.
  const champions_rig r;
  r.grid(2, 49, 49, 4, 9, 0);
  r.put_word(record_segment, area_turn, 2);
  const scene s = r.read();
  ASSERT_EQ(r.trouble, scene_trouble::none);
  EXPECT_EQ(s.facing, 4U);
  EXPECT_EQ(s.stored_facing, 0U);
  EXPECT_FALSE(s.numbered);
  EXPECT_EQ(s.x, 4U);
  EXPECT_EQ(s.y, 9U);
}

TEST(ChampionsScene, TheOverlandIsASquareOfThePicture) {
  const champions_rig r;
  r.grid(1, 16, 32, 7, 15, 1);
  r.data(data_mode, 3);
  r.put_word(record_segment, area_overland, 1);
  r.put_word(record_segment, area_column, 37);
  r.put_word(record_segment, area_row, 14);
  scene s = r.read();
  ASSERT_EQ(r.trouble, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::travel);
  EXPECT_EQ(s.x, 37U);
  EXPECT_EQ(s.y, 14U);
  EXPECT_NE(r.json().find(R"("facing":"northeast")"), std::string::npos);
  r.put_word(record_segment, area_column, 38);
  EXPECT_EQ(r.read().screen, scene_screen::none);
  r.put_word(record_segment, area_column, 37);
  r.put_word(record_segment, area_overland, 0);
  EXPECT_EQ(r.read().screen, scene_screen::none);
}

/// A fight with one member (slot 1) and one enemy (slot 2), the window's
/// top-left at (20, 8), the member's turn.
void lay_fight(const champions_rig& r) {
  r.data(data_mode, 5);
  r.put_far(data_record, record_segment);
  r.put_far(data_combat_block, combat_segment);
  r.put_byte(combat_segment, 2, 20);
  r.put_byte(combat_segment, 3, 8);
  for (std::uint16_t i = 0; i < 50U * 25U; ++i) {
    r.put_byte(combat_segment, up(7, i), ground_open);
  }
  r.data(data_ground_cost + (ground_open * 4U), 1);
  r.data(data_slot_squares + 3, 2);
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

TEST(ChampionsScene, AFightReads) {
  const champions_rig r;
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

TEST(ChampionsScene, TheAimIsReadOutOfItsTwoFrames) {
  constexpr std::uint16_t line = 0x0900;
  const champions_rig r;
  lay_fight(r);
  r.enable("modern-controls");
  // From target to target: attacks allowed, the enemy, its range and the
  // bar's word.
  r.put_word(stack_segment, frame_base + 0x10, 1);
  r.put_word(stack_segment, frame_base + 0x14, 0x0400);
  r.put_word(stack_segment, frame_base + 0x16, party_segment);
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

  // Manual: the cursor in the data segment, the line's far pointer.
  r.put_word(stack_segment, frame_base + 0x1A, 1);
  r.put_word(stack_segment, frame_base + 0x12, line);
  r.put_word(stack_segment, frame_base + 0x14, stack_segment);
  r.put_byte(stack_segment, line, 1);
  r.put_word(stack_segment, frame_base + 0x1E, 0x0400);
  r.put_word(stack_segment, frame_base + 0x20, party_segment);
  r.put_byte(stack_segment, frame_base - 0x38, 1);
  r.data(data_manual_column, 24);
  r.data(data_manual_row, 11);
  r.step_on(aim.segment, manual_line_ends);
  r.step_on(aim.segment, manual_decided);
  s = r.read();
  EXPECT_EQ(s.aim.mode, scene_aim_mode::manual);
  EXPECT_EQ(s.aim.x, 24U);
  EXPECT_EQ(s.aim.y, 11U);
  EXPECT_TRUE(s.aim.target);
  r.step_on(aim.segment, manual_returned);
  EXPECT_EQ(r.read().aim.mode, scene_aim_mode::none);
}

}  // namespace
}  // namespace amberfolio::machine
