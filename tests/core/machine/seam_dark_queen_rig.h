// SPDX-License-Identifier: AGPL-3.0-only
//
// A machine standing at a point of The Dark Queen of Krynn's, for the tests
// of its seams (seam_dark_queen*_test.cpp): the program is one the machine is
// told it is running, and everything else about it is put there by the test.
//
// The addresses are restated rather than read out of the seams, which is the
// seam suites' rule: a test that took its layout from the code it is
// checking would be agreeing with itself. **Every byte here is this file's
// own** (PLAN.md §6): the instruction at each point is a HLT, but where a
// seam looks for a call.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine::dark_queen_rig {

inline constexpr std::string_view title = "The Dark Queen of Krynn (DQK.EXE)";

inline constexpr std::uint16_t data_segment =
    static_cast<std::uint16_t>(image_load_segment + 0x322E);

/// The overlay manager's table: a row's length, and its flags.
inline constexpr std::uint32_t section_table = 0x1E5AF;
inline constexpr std::uint32_t section_row = 18;
inline constexpr std::uint32_t section_flags = 7;
inline constexpr unsigned section_combat = 0;
inline constexpr unsigned section_interpreter = 3;
inline constexpr unsigned section_adventure = 6;
inline constexpr unsigned section_sheet = 11;

/// Where the test keeps its stack, in the program's one data segment, and
/// its records.
inline constexpr std::uint16_t stack_top = 0xF000;
inline constexpr std::uint16_t record_segment = 0x7000;
inline constexpr std::uint16_t record_bytes = 0x200;

[[nodiscard]] inline constexpr std::uint16_t live(
    std::uint16_t paragraph) noexcept {
  return static_cast<std::uint16_t>(image_load_segment + paragraph);
}

/// The program's routines that take the mouse's pointer off the screen and
/// put it back, which are nothing here but a return.
inline constexpr std::uint16_t hide_pointer_paragraph = 0x00D7;
inline constexpr std::uint16_t hide_pointer = 0x0141;
inline constexpr std::uint16_t show_pointer_paragraph = 0x12B7;
inline constexpr std::uint16_t show_pointer = 0x2122;
inline constexpr std::uint8_t far_return = 0xCB;

struct rig {
  explicit rig(std::string_view seam)
      : box(std::make_unique<machine>(memory_layout::pc)), id(seam) {
    sha256_digest program;
    for (const edition& known : known_editions()) {
      if (known.name == title) {
        EXPECT_TRUE(parse_digest(known.fingerprint, program));
      }
    }
    box->seams().loaded(program, image_load_segment);
    put_word(bda::segment, bda::keyboard_buffer_head, bda::keyboard_buffer);
    put_word(bda::segment, bda::keyboard_buffer_tail, bda::keyboard_buffer);
    put(live(hide_pointer_paragraph), hide_pointer, far_return);
    put(live(show_pointer_paragraph), show_pointer, far_return);
  }

  void arm() const { ASSERT_EQ(box->seams().enable(id), seam_reason::none); }

  void section_is(unsigned number, bool loaded) const {
    box->memory()
        .ram()[(std::uint32_t{image_load_segment} << 4U) + section_table +
               (number * section_row) + section_flags] = loaded ? 0x02 : 0x00;
  }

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

  /// Words up from the top of the stack.
  template <std::size_t N>
  void push(const std::array<std::uint16_t, N>& words) const {
    std::uint16_t at = stack_top;
    for (const std::uint16_t each : words) {
      put_word(data_segment, at, each);
      at = static_cast<std::uint16_t>(at + 2);
    }
  }
  [[nodiscard]] std::uint16_t stacked(std::uint16_t by) const {
    return word(data_segment, static_cast<std::uint16_t>(stack_top + by));
  }

  /// Stand on `paragraph`:`offset`; `step()` runs what is there, and the
  /// program's calls a seam asks for there that have only a return in them.
  void stand_on(std::uint16_t paragraph, std::uint16_t offset,
                std::uint8_t instruction = 0xF4,
                std::uint16_t ds = data_segment) const {
    const std::uint16_t segment = live(paragraph);
    put(segment, offset, instruction);
    box->processor().reset();
    cpu::registers& r = regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = ds;
    r[cpu::sreg::ss] = data_segment;
    r[cpu::reg16::sp] = stack_top;
    r[cpu::reg16::bp] = stack_top;
  }
  void step_at(std::uint16_t paragraph, std::uint16_t offset,
               std::uint16_t ds = data_segment) const {
    stand_on(paragraph, offset, 0xF4, ds);
    step();
  }
  void step() const {
    do {
      box->step();
    } while (regs()[cpu::sreg::cs] == service::stub_segment &&
             regs().ip == service::call_return_offset);
  }
  [[nodiscard]] cpu::registers& regs() const { return box->processor().regs(); }

  void type(std::uint16_t key) const {
    const std::uint16_t tail = word(bda::segment, bda::keyboard_buffer_tail);
    put_word(bda::segment, tail, key);
    put_word(bda::segment, bda::keyboard_buffer_tail,
             static_cast<std::uint16_t>(tail + 2));
  }
  [[nodiscard]] bool key_waiting() const {
    return word(bda::segment, bda::keyboard_buffer_head) !=
           word(bda::segment, bda::keyboard_buffer_tail);
  }

  std::unique_ptr<machine> box;
  std::string_view id;
};

inline constexpr std::uint16_t bar_paragraph = 0x0BDB;
inline constexpr std::uint16_t bar_loop = 0x10B2;
inline constexpr std::uint16_t poll_paragraph = 0x00D7;
inline constexpr std::uint16_t key_poll = 0x0070;

inline constexpr std::uint16_t data_mode = 0xAE57;
inline constexpr std::uint16_t data_bar_kind = 0x1D0C;
inline constexpr std::uint16_t data_no_roster = 0xB256;
inline constexpr std::uint16_t data_video_kind = 0xCA41;
inline constexpr std::uint16_t data_shown_page = 0xCB45;
inline constexpr std::uint16_t data_hidden_page = 0xCB47;
inline constexpr std::uint16_t data_state = 0xB20F;
inline constexpr std::uint16_t data_map = 0xCA08;
inline constexpr std::uint16_t data_party_x = 0xC9F0;
inline constexpr std::uint16_t data_current_member = 0xAD67;

inline constexpr std::uint16_t state_segment = 0x7400;
inline constexpr std::uint16_t map_segment = 0x7500;
inline constexpr std::uint16_t plane_bytes = 0x310;

inline constexpr std::uint16_t key_tab = 0x0F09;
inline constexpr std::uint16_t key_home = 0x4700;
inline constexpr std::uint16_t key_up = 0x4800;

inline constexpr std::uint8_t north = 0;
inline constexpr std::uint8_t east = 2;
inline constexpr std::uint8_t south = 4;

/// The party on the adventuring screen, at its own bar, on map 38: forty
/// squares by twelve, nothing in it but what the test puts there. Its wall
/// sets are cobbles, brick and trees.
struct adventuring : rig {
  static constexpr unsigned width = 40;
  static constexpr unsigned height = 12;

  explicit adventuring(std::uint8_t x = 20, std::uint8_t y = 6,
                       std::uint8_t facing = north,
                       std::string_view seam = "automap")
      : rig(seam), video(std::make_unique<ega>(*box)) {
    box->attach(*video);
    section_is(section_interpreter, true);
    put_word(data_segment, data_mode, 4);
    put_word(data_segment, data_bar_kind, 1);
    put(data_segment, data_no_roster, 0);
    put_word(data_segment, data_state, 0);
    put_word(data_segment, data_state + 2, state_segment);
    put(state_segment, 0x13, 38);
    put(state_segment, 0x22, 1);
    put_word(data_segment, data_map, 0);
    put_word(data_segment, data_map + 2, map_segment);
    constexpr std::array<std::uint8_t, 5> head{height, width, 1, 6, 17};
    for (std::size_t i = 0; i < head.size(); ++i) {
      put(map_segment, static_cast<std::uint16_t>(i), head[i]);
    }
    put_word(data_segment, data_current_member, 0x0010);
    put_word(data_segment, data_current_member + 2, 0x7000);
    stand(x, y, facing);
    mode_x();
  }

  void mode_x() const {
    put(data_segment, data_video_kind, 0x0F);
    put_word(data_segment, data_shown_page, 0xA000);
    put_word(data_segment, data_hidden_page, 0xA400);
    box->write_port8(ega::sequencer_index_port, 4);
    box->write_port8(ega::sequencer_data_port, 0x06);
    box->write_port8(ega::graphics_index_port, 5);
    box->write_port8(ega::graphics_data_port, 0x40);
    box->write_port8(ega::graphics_index_port, 8);
    box->write_port8(ega::graphics_data_port, 0xFF);
    box->write_port8(ega::sequencer_index_port, 2);
    box->write_port8(ega::sequencer_data_port, 0x0F);
  }

  void stand(std::uint8_t x, std::uint8_t y, std::uint8_t facing) const {
    put(data_segment, data_party_x, x);
    put(data_segment, data_party_x + 1, y);
    put(data_segment, data_party_x + 2, facing);
  }

  /// Wall `number` on one side of a square, and the same behind it.
  void wall(unsigned x, unsigned y, std::uint8_t lane, std::uint8_t number,
            bool passes = false) const {
    side(x, y, lane, number, passes);
    const unsigned nx = lane == east ? x + 1 : x;
    const unsigned ny = lane == north ? y - 1 : lane == south ? y + 1 : y;
    side(nx, ny, static_cast<std::uint8_t>((lane + 4) & 7), number, passes);
  }

  /// Several turns of a bar's loop, each of which looks for a key.
  void wait_at_the_bar(unsigned turns = 4) const {
    for (unsigned i = 0; i < turns; ++i) {
      step_at(bar_paragraph, bar_loop);
      step_at(poll_paragraph, key_poll);
    }
  }

  void open_the_panel() const {
    wait_at_the_bar();
    type(key_tab);
    wait_at_the_bar();
  }

  /// What the page at `segment` has at a pixel.
  [[nodiscard]] std::uint8_t pixel(unsigned x, unsigned y,
                                   std::uint16_t segment = 0xA000) const {
    box->write_port8(ega::graphics_index_port, 4);
    box->write_port8(ega::graphics_data_port, static_cast<std::uint8_t>(x % 4));
    return box->processor().read_byte(
        segment, static_cast<std::uint16_t>((y * 80) + (x / 4)));
  }

  void put_pixel(unsigned x, unsigned y, std::uint8_t colour,
                 std::uint16_t segment) const {
    box->write_port8(ega::sequencer_index_port, 2);
    box->write_port8(ega::sequencer_data_port,
                     static_cast<std::uint8_t>(1U << (x % 4)));
    box->processor().write_byte(
        segment, static_cast<std::uint16_t>((y * 80) + (x / 4)), colour);
    box->write_port8(ega::sequencer_data_port, 0x0F);
  }

  /// The top left pixel of a square of the window, `column` and `row` in it.
  [[nodiscard]] static unsigned left_of(unsigned column) {
    return 136 + (column * 7);
  }
  [[nodiscard]] static unsigned top_of(unsigned row) {
    return 8 + 2 + (row * 7);
  }

  [[nodiscard]] const automap_state& kept() const { return box->automap(); }
  [[nodiscard]] bool seen(unsigned x, unsigned y) const {
    const automap_record* page = kept().find_paged(1, 0, 38, x, y);
    return page != nullptr && automap_state::seen(*page, x, y);
  }

  std::unique_ptr<ega> video;

 private:
  void side(unsigned x, unsigned y, std::uint8_t lane, std::uint8_t number,
            bool passes) const {
    const auto square = static_cast<std::uint16_t>(8 + (y * width) + x);
    const auto at =
        static_cast<std::uint16_t>(square + (lane >= south ? plane_bytes : 0));
    const std::uint8_t was = byte(map_segment, at);
    const bool high = lane == north || lane == south;
    put(map_segment, at,
        static_cast<std::uint8_t>(high ? (was & 0x0FU) | (number << 4U)
                                       : (was & 0xF0U) | number));
    const auto pass = static_cast<std::uint16_t>(square + (3 * plane_bytes));
    const auto bit = static_cast<std::uint8_t>(1U << lane);
    put(map_segment, pass,
        static_cast<std::uint8_t>(passes ? byte(map_segment, pass) | bit
                                         : byte(map_segment, pass) & ~bit));
  }
};

}  // namespace amberfolio::machine::dark_queen_rig
