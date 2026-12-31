// SPDX-License-Identifier: AGPL-3.0-only
//
// modern-controls on Pools of Darkness: Home and End at its lists and its
// party's bars, Escape at a Yes/No question, the hero keys at the party
// menu's member picker, the line editor, and the selection block with its
// margin on a screen of a byte a pixel. Each test stands the processor on
// one of the program's points (a HLT there, so the step is the arrival and
// nothing else) and reads what the handler left. The two pieces that only
// observe are in seam_text_entry_test.cpp and scene_test.cpp.
//
// The offsets below are restated rather than read out of the seam, which
// is the seam suites' rule: a test that took its layout from the code it
// is checking would be agreeing with itself. **Every byte here is this
// file's own** (PLAN.md §6).

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <utility>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/int10.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::string_view seam_id = "modern-controls";
constexpr std::string_view pools_fingerprint =
    "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69";

// --- Pools' facts, restated --------------------------------------------------

/// An overlay's load-segment word, and where this test puts the overlay.
struct module_at {
  std::uint16_t word;
  std::uint16_t segment;
};
constexpr module_at vault{.word = 0x470, .segment = 0x5B00};
constexpr module_at fight{.word = 0x600, .segment = 0x5C00};
constexpr module_at script{.word = 0x560, .segment = 0x5D00};
constexpr module_at adventure{.word = 0x690, .segment = 0x5E00};
constexpr module_at camp{.word = 0x6C0, .segment = 0x5F00};
constexpr module_at slots{.word = 0x6F0, .segment = 0x6200};
constexpr module_at view{.word = 0xAB0, .segment = 0x6500};
constexpr module_at summary{.word = 0xED0, .segment = 0x6900};
constexpr module_at menu{.word = 0x1090, .segment = 0x6D00};

/// The menu-bar routine's read, and the calls into it, each by the far
/// return it leaves.
constexpr std::uint16_t read_point = 0x137D;
struct bar_call_site {
  module_at module;
  std::uint16_t offset;
};
constexpr bar_call_site list_bar{.module = menu, .offset = 0x2053};
constexpr bar_call_site yes_no{.module = menu, .offset = 0x2292};
constexpr bar_call_site script_bar{.module = script, .offset = 0x0FB1};
constexpr bar_call_site vault_bar{.module = vault, .offset = 0x0174};
constexpr bar_call_site party_bar{.module = adventure, .offset = 0x0269};
constexpr bar_call_site walking_bar{.module = adventure, .offset = 0x03D0};
constexpr bar_call_site camp_bar{.module = camp, .offset = 0x292E};
constexpr bar_call_site slot_bar{.module = slots, .offset = 0x2A87};
constexpr bar_call_site picker_bar{.module = view, .offset = 0x35C2};
constexpr bar_call_site fight_bar{.module = fight, .offset = 0x0F64};

/// Below BP in the routine's frame: whether the bar has two rows, the bar
/// (a Pascal string) and its group table.
constexpr std::uint16_t two_rows_below = 0x186;
constexpr std::uint16_t bar_below = 0x288;
constexpr std::uint16_t groups_below = 0x17B;

/// The data segment, its selected member, the roster's head, the game mode
/// and the bar's two colours; the adapter the program draws for.
constexpr std::uint16_t dgroup_paragraphs = 0x9E7;
constexpr std::uint16_t data_current = 0x9CEE;
constexpr std::uint16_t data_head = 0x9CF2;
constexpr std::uint16_t data_mode = 0x880C;
constexpr std::uint16_t data_plain = 0xAB36;
constexpr std::uint16_t data_bright = 0xAB38;
constexpr std::uint16_t data_adapter = 0x8834;
constexpr std::uint16_t record_next = 0x1E3;

/// The line editor after its second read; the blitter's path before it
/// draws, the blitter's end, and the clear's; where a string's glyph call
/// returns; the bar leaf's lit word and the list's row, by their calls.
constexpr std::uint16_t editor_second_half = 0x4F79;
constexpr std::uint16_t cell_begun = 0x59C2;
constexpr std::uint16_t cell_drawn = 0x4AEA;
constexpr std::uint16_t rectangle_cleared = 0x17CA;
constexpr std::uint16_t string_glyph_return = 0x4BBB;
constexpr std::uint16_t bar_group_call = 0x0349;
constexpr std::uint16_t list_row_call = 0x19C0;

constexpr std::uint16_t party_segment = 0x5800;
constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t frame_base = 0x0600;
constexpr std::uint16_t screen = 0xA000;

/// Keys as the BIOS ring holds them.
constexpr std::uint16_t ring_first = 0x1E;
constexpr std::uint16_t ring_home = 0x4700;
constexpr std::uint16_t ring_end = 0x4F00;
constexpr std::uint16_t ring_up = 0x4800;
constexpr std::uint16_t ring_down = 0x5000;
constexpr std::uint16_t ring_escape = 0x011B;
constexpr std::uint16_t ring_no = 0x1C4E;
constexpr std::uint16_t ring_3 = 0x0433;

struct pools_rig {
  pools_rig() : box(std::make_unique<machine>(memory_layout::pc)) {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(pools_fingerprint, digest));
    box->seams().loaded(digest, image_load_segment);
    for (const module_at& m :
         {vault, fight, script, adventure, camp, slots, view, summary, menu}) {
      put_word(image_load_segment, m.word, m.segment);
    }
    put_byte(data_segment(), data_adapter, 2);
    put_byte(data_segment(), data_plain, 0x0A);
    put_byte(data_segment(), data_bright, 0x0F);
  }

  void arm() const {
    ASSERT_EQ(box->seams().enable(seam_id), seam_reason::none);
  }

  [[nodiscard]] static std::uint16_t data_segment() {
    return static_cast<std::uint16_t>(image_load_segment + dgroup_paragraphs);
  }

  void put_byte(std::uint16_t segment, std::uint16_t offset,
                std::uint8_t value) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] = value;
  }

  void put_word(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t value) const {
    put_byte(segment, offset, static_cast<std::uint8_t>(value));
    put_byte(segment, static_cast<std::uint16_t>(offset + 1),
             static_cast<std::uint8_t>(value >> 8U));
  }

  [[nodiscard]] std::uint8_t byte(std::uint16_t segment,
                                  std::uint16_t offset) const {
    return box->memory().ram()[cpu::physical_address(segment, offset)];
  }

  [[nodiscard]] std::uint16_t word(std::uint16_t segment,
                                   std::uint16_t offset) const {
    return static_cast<std::uint16_t>(
        byte(segment, offset) |
        (byte(segment, static_cast<std::uint16_t>(offset + 1)) << 8U));
  }

  /// A party of `size` with `selected` the selected member.
  void lay_party(unsigned size, unsigned selected) const {
    for (unsigned i = 0; i < size; ++i) {
      const auto at = static_cast<std::uint16_t>(i * 0x200U);
      const bool last = i + 1U == size;
      put_byte(party_segment, at, 3);
      put_word(party_segment, static_cast<std::uint16_t>(at + record_next),
               last ? 0 : static_cast<std::uint16_t>(at + 0x200U));
      put_word(party_segment, static_cast<std::uint16_t>(at + record_next + 2),
               last ? 0 : party_segment);
    }
    put_word(data_segment(), data_head, 0);
    put_word(data_segment(), data_head + 2, party_segment);
    put_word(data_segment(), data_current,
             static_cast<std::uint16_t>(selected * 0x200U));
    put_word(data_segment(), data_current + 2, party_segment);
  }

  [[nodiscard]] unsigned selected() const {
    return word(data_segment(), data_current) / 0x200U;
  }

  /// One step on a HLT at `segment:offset`.
  void step_on(std::uint16_t segment, std::uint16_t offset,
               std::uint16_t bp = frame_base, std::uint8_t al = 0) const {
    put_byte(segment, offset, 0xF4);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = data_segment();
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = 0x0300;
    r[cpu::reg16::bp] = bp;
    r.set(cpu::reg8::al, al);
    box->step();
  }

  /// `key` at the head of the ring as the menu-bar routine is about to read
  /// it for `from`: what the head holds after the step.
  [[nodiscard]] std::uint16_t press(std::uint16_t key,
                                    const bar_call_site& from) const {
    put_word(stack_segment, frame_base + 2, from.offset);
    put_word(stack_segment, frame_base + 4, from.module.segment);
    put_word(0x40, 0x1A, ring_first);
    put_word(0x40, 0x1C, ring_first + 2);
    put_word(0x40, ring_first, key);
    step_on(menu.segment, read_point);
    return word(0x40, word(0x40, 0x1A));
  }

  /// The routine's own copy of its bar.
  void lay_bar(std::uint16_t caller, std::string_view bar) const {
    const auto at = static_cast<std::uint16_t>(caller - bar_below);
    put_byte(stack_segment, at, static_cast<std::uint8_t>(bar.size()));
    for (std::size_t i = 0; i < bar.size(); ++i) {
      put_byte(stack_segment, static_cast<std::uint16_t>(at + 1 + i),
               static_cast<std::uint8_t>(bar[i]));
    }
  }

  void attach_mode_13h() {
    video = std::make_unique<ega>(*box);
    box->attach(*video);
    install_int10(box->services());
    constexpr std::uint16_t code = 0x2000;
    put_word(code, 0, 0x10CD);
    put_byte(code, 2, 0xF4);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = code;
    r.ip = 0;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = 0x0300;
    r[cpu::reg16::ax] = 0x0013;
    for (unsigned i = 0; i < 2000 && !box->processor().halted(); ++i) {
      box->step();
    }
    ASSERT_TRUE(video->shows_256_colors());
  }

  [[nodiscard]] std::uint8_t pixel(unsigned x, unsigned y) const {
    return box->processor().read_byte(
        screen, static_cast<std::uint16_t>((y * 320U) + x));
  }

  void put_pixel(unsigned x, unsigned y, std::uint8_t colour) const {
    box->processor().write_byte(
        screen, static_cast<std::uint16_t>((y * 320U) + x), colour);
  }

  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
};

TEST(SeamModernControlsOnPools, HasPointsOfItsOwn) {
  const pools_rig r;
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(pools_fingerprint, digest));
  const seam_definition* s = r.box->seams().find(seam_id);
  ASSERT_NE(s, nullptr);
  const std::span<const seam_point> mine = points_on(*s, digest);
  // Home and End 1, Escape 1, hero keys 6, the menu letters 4, the editor
  // 1, the selection block 14, text entry 2, aim watch 5.
  EXPECT_EQ(mine.size(), 34U);
  EXPECT_NE(mine.data(), s->points.data());
  for (const seam_point& p : mine) {
    EXPECT_NE(p.run, nullptr);
  }
}

// --- Home and End ------------------------------------------------------------

TEST(SeamModernControlsOnPools, HomeAndEndAreUpAndDownAtAListAndAPartysBar) {
  const pools_rig r;
  r.arm();
  for (const bar_call_site& from :
       {list_bar, party_bar, camp_bar, script_bar, vault_bar, picker_bar}) {
    EXPECT_EQ(r.press(ring_home, from), ring_up) << from.offset;
    EXPECT_EQ(r.press(ring_end, from), ring_down) << from.offset;
    EXPECT_EQ(r.press(ring_up, from), ring_up) << from.offset;
  }
}

TEST(SeamModernControlsOnPools, AFightsBarAndATwoRowBarKeepHomeAndEnd) {
  const pools_rig r;
  r.arm();
  EXPECT_EQ(r.press(ring_home, fight_bar), ring_home);
  r.put_byte(stack_segment, frame_base - two_rows_below, 1);
  EXPECT_EQ(r.press(ring_home, script_bar), ring_home)
      << "Up there is the row above, not a member";
}

TEST(SeamModernControlsOnPools, HomeAndEndSelectAMemberOnTheWalkAndWrap) {
  const pools_rig r;
  r.arm();
  r.lay_party(4, 3);
  EXPECT_NE(r.press(ring_end, walking_bar), ring_end);
  EXPECT_EQ(r.selected(), 0U);
  r.lay_party(4, 0);
  EXPECT_EQ(r.press(ring_up, walking_bar), ring_up) << "a step, not a member";
  EXPECT_EQ(r.selected(), 0U);
  EXPECT_EQ(r.box->seams().status(seam_id).declined, 0U);
}

TEST(SeamModernControlsOnPools, TheSaveSlotsBarSelectsAMemberOnlyFromCamp) {
  const pools_rig r;
  r.arm();
  r.lay_party(4, 1);
  r.put_byte(r.data_segment(), data_mode, 0);
  EXPECT_EQ(r.press(ring_down, slot_bar), ring_down);
  EXPECT_EQ(r.selected(), 1U);
  r.put_byte(r.data_segment(), data_mode, 2);
  EXPECT_NE(r.press(ring_down, slot_bar), ring_down);
  EXPECT_EQ(r.selected(), 2U);
}

TEST(SeamModernControlsOnPools, ADigitAtThePickerSelectsThatMember) {
  const pools_rig r;
  r.arm();
  r.lay_party(4, 1);
  EXPECT_EQ(r.press(ring_3, party_bar), ring_3);
  EXPECT_EQ(r.press(ring_3, picker_bar), ring_up);
  EXPECT_EQ(r.selected(), 3U) << "the Up it reads steps back to the third";
}

// --- Escape, and the line editor ---------------------------------------------

TEST(SeamModernControlsOnPools, EscapeIsNoAtAYesNoQuestionAndNowhereElse) {
  const pools_rig r;
  r.arm();
  EXPECT_EQ(r.press(ring_escape, yes_no), ring_no);
  EXPECT_EQ(r.press(ring_escape, camp_bar), ring_escape);
  r.lay_bar(frame_base, "Yes No");
  EXPECT_EQ(r.press(ring_escape, script_bar), ring_no);
  r.lay_bar(frame_base, "Enter Leave");
  EXPECT_EQ(r.press(ring_escape, script_bar), ring_escape);
}

TEST(SeamModernControlsOnPools, AnArrowTypesNoDigitIntoALine) {
  const pools_rig r;
  constexpr std::uint8_t left = 0x4B;
  r.step_on(image_load_segment, editor_second_half, frame_base, left);
  EXPECT_EQ(r.box->processor().regs().get(cpu::reg8::al), left) << "off";
  r.arm();
  r.step_on(image_load_segment, editor_second_half, frame_base, left);
  EXPECT_EQ(r.box->processor().regs().get(cpu::reg8::al), 0);
}

// --- The selection block -----------------------------------------------------

/// The bar leaf's frame and its glyph call for the character at `index` of
/// a bar whose first word is lit, black on the bright.
void lay_lit_character(const pools_rig& r, std::uint8_t index) {
  constexpr std::uint16_t caller = 0x0C00;
  constexpr std::string_view bar = "Save@View";
  r.lay_bar(caller, bar);
  r.put_word(stack_segment, frame_base + 6, caller);
  r.put_byte(stack_segment, frame_base + 8, 1);
  r.put_byte(stack_segment, frame_base - 3, index);
  const auto groups = static_cast<std::uint16_t>(caller - groups_below);
  for (const auto& [at, value] :
       {std::pair<unsigned, std::uint8_t>{2, 1}, {3, 4}, {4, 6}, {5, 9}}) {
    r.put_byte(stack_segment, static_cast<std::uint16_t>(groups + at), value);
  }
  const std::array<std::uint16_t, 7> words{
      1, static_cast<std::uint16_t>(bar[index - 1U]), 1, 0x0F, 0, 0x18, index};
  for (std::size_t i = 0; i < words.size(); ++i) {
    r.put_word(stack_segment, static_cast<std::uint16_t>(0x0300 + (2 * i)),
               words[i]);
  }
}

TEST(SeamModernControlsOnPools, TheLitWordIsDrawnBrightForTheBlock) {
  const pools_rig r;
  r.arm();
  lay_lit_character(r, 2);
  r.step_on(menu.segment, bar_group_call);
  EXPECT_EQ(r.byte(stack_segment, 0x0308), 0x0F);
  EXPECT_EQ(r.byte(stack_segment, 0x0306), 0x00);
  EXPECT_EQ(r.box->seams().status(seam_id).declined, 0U);
}

TEST(SeamModernControlsOnPools, SetUpForAnotherAdapterItLeavesTheHighlight) {
  const pools_rig r;
  r.arm();
  r.put_byte(r.data_segment(), data_adapter, 1);
  lay_lit_character(r, 2);
  r.step_on(menu.segment, bar_group_call);
  EXPECT_EQ(r.byte(stack_segment, 0x0308), 0x00);
  EXPECT_EQ(r.byte(stack_segment, 0x0306), 0x0F);
}

/// The blitter's frame at `blitter` for a glyph of a list row the string
/// routine draws in `colour`, at a text cell.
constexpr std::uint16_t blitter = 0x0700;
void lay_row_glyph(const pools_rig& r, std::uint8_t colour, std::uint8_t row,
                   std::uint8_t column) {
  constexpr std::uint16_t drawer = 0x0780;
  r.put_word(stack_segment, blitter, drawer);
  r.put_word(stack_segment, blitter + 2, string_glyph_return);
  r.put_word(stack_segment, blitter + 4, image_load_segment);
  r.put_byte(stack_segment, blitter + 6 + 8, colour);
  r.put_byte(stack_segment, blitter + 6 + 6, 0);
  r.put_byte(stack_segment, blitter + 6 + 0x0A, row);
  r.put_byte(stack_segment, blitter + 6 + 0x0C, column);
  r.put_word(stack_segment, drawer + 2, list_row_call + 5U);
  r.put_word(stack_segment, drawer + 4, menu.segment);
  r.put_byte(stack_segment, drawer + 0x0C, colour);
}

TEST(SeamModernControlsOnPools, ASelectedCellChangesItsInkAndPaperOver) {
  const pools_rig r;
  r.arm();
  for (const auto& [colour, block] :
       {std::pair<std::uint8_t, bool>{0x0F, true}, {0x0A, false}}) {
    lay_row_glyph(r, colour, 5, 10);
    r.put_word(stack_segment, frame_base, blitter);
    r.put_byte(stack_segment, frame_base + 0x0A, colour);
    r.put_byte(stack_segment, frame_base + 8, 0);
    r.step_on(image_load_segment, cell_begun);
    EXPECT_EQ(r.byte(stack_segment, frame_base + 0x0A), block ? 0 : colour);
    EXPECT_EQ(r.byte(stack_segment, frame_base + 8), block ? colour : 0);
  }
}

/// A selected cell drawn at row 5, column 10: its block, then the arrival
/// at the blitter's end.
void draw_a_block(const pools_rig& r) {
  for (unsigned y = 40; y < 48; ++y) {
    for (unsigned x = 80; x < 88; ++x) {
      r.put_pixel(x, y, 0x0F);
    }
  }
  lay_row_glyph(r, 0x0F, 5, 10);
  r.step_on(image_load_segment, cell_drawn, blitter);
}

TEST(SeamModernControlsOnPools, TheMarginIsPaintedAByteAPixel) {
  pools_rig r;
  r.attach_mode_13h();
  r.arm();
  r.put_pixel(83, 39, 0x0A);
  draw_a_block(r);
  EXPECT_EQ(r.pixel(80, 39), 0x0F) << "above";
  EXPECT_EQ(r.pixel(83, 39), 0x0A) << "a descender of the row above";
  EXPECT_EQ(r.pixel(87, 39), 0x0F);
  EXPECT_EQ(r.pixel(88, 44), 0x0F) << "right";
  EXPECT_EQ(r.pixel(80, 38), 0x00);
  EXPECT_EQ(r.pixel(89, 44), 0x00);
}

TEST(SeamModernControlsOnPools, TheMarginGoesWhenTheProgramClearsTheRow) {
  pools_rig r;
  r.attach_mode_13h();
  r.arm();
  draw_a_block(r);
  // The clear's cells from BP+6: bottom, right, top, left.
  const std::array<std::uint16_t, 4> cells{5, 20, 5, 1};
  for (std::size_t i = 0; i < cells.size(); ++i) {
    r.put_word(stack_segment,
               static_cast<std::uint16_t>(frame_base + 6 + (2 * i)), cells[i]);
  }
  for (unsigned y = 40; y < 48; ++y) {
    for (unsigned x = 8; x < 168; ++x) {
      r.put_pixel(x, y, 0);
    }
  }
  r.step_on(image_load_segment, rectangle_cleared);
  EXPECT_EQ(r.pixel(80, 39), 0x00);
  EXPECT_EQ(r.pixel(88, 44), 0x00);
  EXPECT_FALSE(r.box->margins().any(0));
}

TEST(SeamModernControlsOnPools, SwitchedOffTheMarginGoesBeforeTheNextStep) {
  pools_rig r;
  r.attach_mode_13h();
  r.arm();
  draw_a_block(r);
  r.put_pixel(84, 39, 0x0C);
  ASSERT_EQ(r.box->seams().disable(seam_id), seam_reason::none);
  r.step_on(0x2000, 2);
  EXPECT_EQ(r.pixel(80, 39), 0x00);
  EXPECT_EQ(r.pixel(84, 39), 0x0C) << "drawn over by the program since";
  EXPECT_EQ(r.pixel(88, 44), 0x00);
  EXPECT_EQ(r.pixel(80, 40), 0x0F) << "the block's own cell is the program's";
}

}  // namespace
}  // namespace amberfolio::machine
