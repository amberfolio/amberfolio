// SPDX-License-Identifier: AGPL-3.0-only
//
// A machine standing at a point of The Candle Tithe's, for the tests of its
// seams and its reads (seam_tithe*_test.cpp, tithe_scene_test.cpp): the
// program is one the machine is told it is running, and everything else
// about it is put there by the test.
//
// The addresses are restated rather than read out of the seams, which is the
// seam suites' rule: a test that took its layout from the code it is
// checking would be agreeing with itself. **Every byte here is this file's
// own** (PLAN.md §6): the instruction at each point is a HLT, and a routine
// the seams call counts its calls and returns.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/font.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine::tithe_rig {

// The block, at the image's first byte.
inline constexpr std::uint16_t block_segment = image_load_segment;
inline constexpr std::uint16_t at_version = 0x08;
inline constexpr std::uint16_t at_mode = 0x10;
inline constexpr std::uint16_t at_bar = 0x11;
inline constexpr std::uint16_t at_column = 0x12;
inline constexpr std::uint16_t at_row = 0x13;
inline constexpr std::uint16_t at_facing = 0x14;
inline constexpr std::uint16_t at_covered = 0x15;
inline constexpr std::uint16_t at_map_number = 0x16;
inline constexpr std::uint16_t at_message_wipes = 0x17;
inline constexpr std::uint16_t at_map = 0x18;
inline constexpr std::uint16_t at_font = 0x1C;
inline constexpr std::uint16_t at_place = 0x20;
inline constexpr std::uint16_t at_bar_length = 0x26;
inline constexpr std::uint16_t at_answer = 0x28;
inline constexpr std::uint16_t at_glyph = 0x29;
inline constexpr std::uint16_t at_glyph_rows = 0x30;
inline constexpr std::uint16_t at_clicked = 0x38;
inline constexpr std::uint16_t at_bar_words = 0x40;

inline constexpr std::uint8_t title = 0;
inline constexpr std::uint8_t exploring = 1;
inline constexpr std::uint8_t meeting = 2;
inline constexpr std::uint8_t fighting = 3;
inline constexpr std::uint8_t sheet = 6;

inline constexpr std::uint8_t no_bar = 0;
inline constexpr std::uint8_t partys_bar = 1;
inline constexpr std::uint8_t choice_bar = 2;

inline constexpr std::uint8_t page_over_all = 1;
inline constexpr std::uint8_t panel_over_roster = 2;

// Its routines, and the places it only passes.
inline constexpr std::uint16_t key_waiting = 0x0400;
inline constexpr std::uint16_t draw_frame = 0x0440;
inline constexpr std::uint16_t print_message = 0x0450;
inline constexpr std::uint16_t draw_roster = 0x0460;
inline constexpr std::uint16_t redraw_screen = 0x0470;
inline constexpr std::uint16_t glyph_ready = 0x0490;
inline constexpr std::uint16_t bar_ready = 0x04A0;
inline constexpr std::uint16_t bar_answered = 0x04B0;
inline constexpr std::uint16_t wait_turn = 0x04C0;

/// Where the test's routines count their calls, in the image and past the
/// block; and where it keeps what the block's far pointers point at.
inline constexpr std::uint16_t counts = 0x0F00;
inline constexpr std::uint16_t frame_arguments = 0x0F20;
inline constexpr std::uint16_t frame_body = 0x0F40;
inline constexpr std::uint16_t map_segment = 0x7500;
inline constexpr std::uint16_t font_segment = 0x7600;
inline constexpr std::uint16_t name_segment = 0x7700;
inline constexpr std::uint16_t message_segment = 0x7800;
inline constexpr std::uint16_t stack_segment = 0x7000;
inline constexpr std::uint16_t stack_top = 0xF000;

inline constexpr std::uint8_t halt = 0xF4;
inline constexpr std::uint8_t far_return = 0xCB;

inline constexpr std::uint16_t key_tab = 0x0F09;
inline constexpr std::uint16_t key_escape = 0x011B;
inline constexpr std::uint16_t key_return = 0x1C0D;
inline constexpr std::uint16_t key_down = 0x5000;

inline constexpr std::uint8_t north = 0;
inline constexpr std::uint8_t east = 2;
inline constexpr std::uint8_t south = 4;
inline constexpr std::uint8_t west = 6;

/// What a square's side can be, and whether the party can go through it.
inline constexpr std::uint8_t passes = 0x80;
inline constexpr std::uint8_t wall = 0x01;
inline constexpr std::uint8_t door = 0x12;
inline constexpr std::uint8_t opening = 0x23;

struct rig {
  explicit rig(std::string_view seam = "automap")
      : box(std::make_unique<machine>(memory_layout::pc)),
        video(std::make_unique<ega>(*box)),
        id(seam) {
    box->attach(*video);
    byte_a_pixel();
    const edition* const known = find_edition_by_word("tithe");
    EXPECT_NE(known, nullptr);
    sha256_digest program;
    EXPECT_TRUE(parse_digest(known->fingerprint, program));
    box->seams().loaded(program, image_load_segment);

    constexpr std::string_view signature = "AFTITHE";
    string_is(block_segment, 0, signature);
    put_word(block_segment, at_version, 1);
    put(block_segment, at_mode, exploring);
    put(block_segment, at_bar, partys_bar);
    put(block_segment, at_map_number, 1);
    far_is(at_map, map_segment);
    far_is(at_font, font_segment);
    far_is(at_place, name_segment);
    put(map_segment, 0, 16);
    put(map_segment, 1, 16);
    for (unsigned y = 0; y < 16; ++y) {
      for (unsigned x = 0; x < 16; ++x) {
        place(x, y, 1);
      }
    }
    put_the_font();
    string_is(name_segment, 0, "CELLARS");
    stand(8, 8, north);

    put_word(bda::segment, bda::keyboard_buffer_head, bda::keyboard_buffer);
    put_word(bda::segment, bda::keyboard_buffer_tail, bda::keyboard_buffer);
    counts_its_calls(draw_roster);
    counts_its_calls(redraw_screen);
    keeps_its_arguments();
  }

  void arm() const { ASSERT_EQ(box->seams().enable(id), seam_reason::none); }

  void put(std::uint16_t segment, std::uint16_t offset,
           std::uint8_t value) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] = value;
  }
  void put_word(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t value) const {
    put(segment, offset, static_cast<std::uint8_t>(value));
    put(segment, static_cast<std::uint16_t>(offset + 1),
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
  void string_is(std::uint16_t segment, std::uint16_t offset,
                 std::string_view text) const {
    for (const char character : text) {
      put(segment, offset++, static_cast<std::uint8_t>(character));
    }
    put(segment, offset, 0);
  }

  // The block's own.
  void now(std::uint8_t mode, std::uint8_t bar) const {
    put(block_segment, at_mode, mode);
    put(block_segment, at_bar, bar);
  }
  void stand(std::uint8_t x, std::uint8_t y, std::uint8_t facing) const {
    put(block_segment, at_column, x);
    put(block_segment, at_row, y);
    put(block_segment, at_facing, facing);
  }
  [[nodiscard]] std::uint8_t covered() const {
    return byte(block_segment, at_covered);
  }

  // The map.
  void side(unsigned x, unsigned y, std::uint8_t lane,
            std::uint8_t what) const {
    put(map_segment,
        static_cast<std::uint16_t>(8 + (((y * 16) + x) * 4) + (lane / 2)),
        what);
  }
  /// The same on both sides of a border.
  void between(unsigned x, unsigned y, std::uint8_t lane,
               std::uint8_t what) const {
    side(x, y, lane, what);
    const unsigned nx = lane == east ? x + 1 : lane == west ? x - 1 : x;
    const unsigned ny = lane == north ? y - 1 : lane == south ? y + 1 : y;
    side(nx, ny, static_cast<std::uint8_t>((lane + 4) & 7), what);
  }
  void place(unsigned x, unsigned y, std::uint8_t number) const {
    put(map_segment, static_cast<std::uint16_t>(8 + 1024 + (y * 16) + x),
        number);
  }

  /// Runs the machine from `offset` of the image until it has halted there,
  /// with the calls a seam makes there. What was there is put back.
  void step_at(std::uint16_t offset) const {
    const std::uint8_t was = byte(block_segment, offset);
    put(block_segment, offset, halt);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = block_segment;
    r.ip = offset;
    r[cpu::sreg::ds] = stack_segment;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = stack_top;
    constexpr unsigned plenty = 4000;
    unsigned steps = 0;
    do {
      box->step();
      ++steps;
    } while ((r[cpu::sreg::cs] != block_segment || r.ip != offset + 1) &&
             steps < plenty);
    EXPECT_LT(steps, plenty) << "it never came back to " << offset;
    put(block_segment, offset, was);
  }
  /// A turn of a wait: it looks for a key each time round.
  void wait(unsigned turns = 1) const {
    for (unsigned i = 0; i < turns; ++i) {
      step_at(wait_turn);
      step_at(key_waiting);
    }
  }

  void type(std::uint16_t key) const {
    const std::uint16_t tail = word(bda::segment, bda::keyboard_buffer_tail);
    put_word(bda::segment, tail, key);
    auto next = static_cast<std::uint16_t>(tail + 2);
    if (next >= bda::keyboard_buffer_end) {
      next = bda::keyboard_buffer;
    }
    put_word(bda::segment, bda::keyboard_buffer_tail, next);
  }
  /// The key at the head of the ring, or zero.
  [[nodiscard]] std::uint16_t key() const {
    const std::uint16_t head = word(bda::segment, bda::keyboard_buffer_head);
    return head == word(bda::segment, bda::keyboard_buffer_tail)
               ? std::uint16_t{0}
               : word(bda::segment, head);
  }
  void no_keys() const {
    put_word(bda::segment, bda::keyboard_buffer_head,
             word(bda::segment, bda::keyboard_buffer_tail));
  }

  /// How often the routine at `offset` has been called.
  [[nodiscard]] unsigned calls_of(std::uint16_t offset) const {
    return word(block_segment, count_of(offset));
  }

  [[nodiscard]] std::uint8_t pixel(unsigned x, unsigned y) const {
    return video->chained_byte(static_cast<std::uint16_t>((y * 320) + x));
  }
  void put_pixel(unsigned x, unsigned y, std::uint8_t colour) const {
    box->processor().write_byte(
        0xA000, static_cast<std::uint16_t>((y * 320) + x), colour);
  }
  /// The screen as a host's frame, for the read of its text.
  void show() const {
    const std::span<std::uint8_t> frame = box->display().writable_pixels();
    for (std::size_t i = 0; i < frame.size(); ++i) {
      frame[i] = video->chained_byte(static_cast<std::uint16_t>(i));
    }
  }

  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
  std::string_view id;

 private:
  void byte_a_pixel() const {
    put(bda::segment, bda::video_mode, 0x13);
    box->write_port8(ega::sequencer_index_port, 2);
    box->write_port8(ega::sequencer_data_port, 0x0F);
    box->write_port8(ega::sequencer_index_port, 4);
    box->write_port8(ega::sequencer_data_port, 0x0E);
    box->write_port8(ega::graphics_index_port, 5);
    box->write_port8(ega::graphics_data_port, 0x40);
    box->write_port8(ega::graphics_index_port, 8);
    box->write_port8(ega::graphics_data_port, 0xFF);
  }
  void far_is(std::uint16_t at, std::uint16_t segment) const {
    put_word(block_segment, at, 0);
    put_word(block_segment, static_cast<std::uint16_t>(at + 2), segment);
  }
  /// Sixty-four glyphs by the character modulo sixty-four, out of this
  /// project's own font (font.h). Those that are no letters in it are made
  /// of one row each, so that no two are alike.
  void put_the_font() const {
    const std::span<const std::uint8_t> ours = font::glyphs();
    for (unsigned glyph = 0; glyph < 64; ++glyph) {
      const std::size_t code = glyph < 32 ? glyph + 0x40U : glyph;
      for (unsigned row = 0; row < 8; ++row) {
        put(font_segment, static_cast<std::uint16_t>((glyph * 8) + row),
            ours[(code * font::glyph_height) + row]);
      }
    }
  }

  [[nodiscard]] static std::uint16_t count_of(std::uint16_t offset) {
    return static_cast<std::uint16_t>(counts + (((offset >> 4U) & 7U) * 2U));
  }
  void bytes_are(std::uint16_t offset,
                 std::span<const std::uint8_t> bytes) const {
    for (const std::uint8_t value : bytes) {
      put(block_segment, offset++, value);
    }
  }
  /// inc word cs:[count]; retf
  void counts_its_calls(std::uint16_t offset) const {
    const std::uint16_t count = count_of(offset);
    bytes_are(offset, std::array<std::uint8_t, 6>{
                          0x2E, 0xFF, 0x06, static_cast<std::uint8_t>(count),
                          static_cast<std::uint8_t>(count >> 8U), far_return});
  }
  /// The frame's routine: its four arguments to `frame_arguments`.
  void keeps_its_arguments() const {
    constexpr std::uint16_t by = frame_body - (draw_frame + 3);
    bytes_are(draw_frame, std::array<std::uint8_t, 3>{
                              0xE9, static_cast<std::uint8_t>(by & 0xFFU),
                              static_cast<std::uint8_t>(by >> 8U)});
    // push bp; mov bp,sp
    bytes_are(frame_body, std::array<std::uint8_t, 3>{0x55, 0x8B, 0xEC});
    std::uint16_t at = frame_body + 3;
    for (unsigned i = 0; i < 4; ++i) {
      const auto to = static_cast<std::uint16_t>(frame_arguments + (i * 2));
      // mov ax,[bp+6+2i]; mov cs:[to],ax
      bytes_are(at, std::array<std::uint8_t, 7>{
                        0x8B, 0x46, static_cast<std::uint8_t>(6 + (i * 2)),
                        0x2E, 0xA3, static_cast<std::uint8_t>(to),
                        static_cast<std::uint8_t>(to >> 8U)});
      at = static_cast<std::uint16_t>(at + 7);
    }
    // pop bp; retf
    bytes_are(at, std::array<std::uint8_t, 2>{0x5D, far_return});
  }
};

}  // namespace amberfolio::machine::tithe_rig
