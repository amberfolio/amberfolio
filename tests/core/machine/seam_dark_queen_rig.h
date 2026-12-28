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
#include "amberfolio/machine/edition.h"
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

/// Where the test keeps its stack, in the program's one data segment, and
/// its records.
inline constexpr std::uint16_t stack_top = 0xF000;
inline constexpr std::uint16_t record_segment = 0x7000;
inline constexpr std::uint16_t record_bytes = 0x200;

[[nodiscard]] inline constexpr std::uint16_t live(
    std::uint16_t paragraph) noexcept {
  return static_cast<std::uint16_t>(image_load_segment + paragraph);
}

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

  /// Stand on `paragraph`:`offset`; `step()` runs what is there.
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
    box->step();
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

}  // namespace amberfolio::machine::dark_queen_rig
