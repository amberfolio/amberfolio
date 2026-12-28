// SPDX-License-Identifier: AGPL-3.0-only
//
// The service floor: what the vector table and the BDA look like once the
// machine has laid them down, what happens when an interrupt reaches one
// of our stubs, and — the two that matter most — what happens when the
// program has hooked the vector, and when nothing implements it.
//
// Almost every test here runs a real instruction stream rather than
// calling the mechanism directly, because almost every claim this layer
// makes is about a program that cannot tell. A test that reached in and
// called a handler would prove nothing about the path a program takes to
// it.
//
// Every byte of every program below is written here, in this file, from
// the encoding — the clean-content rule applies to test data exactly as
// it does to everything else (PLAN.md §6).

#include "amberfolio/machine/service_floor.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <span>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/interrupts.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/diagnostics.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/font.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/mouse.h"
#include "amberfolio/machine/pic.h"
#include "amberfolio/machine/pit.h"
#include "amberfolio/machine/platform.h"
#include "gtest/gtest.h"
#include "machine/test_device.h"

namespace amberfolio::machine {
namespace {

using test::device_access;
using test::recording_device;
using test::recording_diagnostics;

/// Where the programs below are assembled and run, and where their stack
/// is: the same segment, because none of them needs two.
constexpr std::uint16_t code_segment = 0x2000;
constexpr std::uint16_t stack_top = 0x1000;

/// A vector no BIOS or DOS service of the era used, so that a test can
/// install a handler on it without standing on anything M2-D will want.
constexpr std::uint8_t test_vector = 0x80;

/// A vector this machine will never implement.
constexpr std::uint8_t absent_vector = 0x60;

/// What the native handlers below saw.
///
/// A service handler is a plain function pointer with nowhere to keep
/// state — core/ carries no `<functional>` and allocates nothing — so a
/// test's observations live here, and the rig clears them.
struct observation {
  unsigned calls{};
  std::uint8_t vector{};
  cpu::registers regs{};
  std::uint16_t caller_cs{};
  std::uint16_t caller_ip{};
  std::uint16_t caller_flags{};
};

observation seen;

/// Records everything a handler can see about the call that reached it.
void watch(service_floor& floor, std::uint8_t vector) {
  ++seen.calls;
  seen.vector = vector;
  seen.regs = floor.box().processor().regs();
  seen.caller_cs = floor.caller_cs();
  seen.caller_ip = floor.caller_ip();
  seen.caller_flags = floor.caller_flags();
}

/// DOS's failure convention: an error code in AX and CF set — in the
/// flags image on the stack, which is the one the IRET is about to pop.
void report_failure(service_floor& floor, std::uint8_t /*vector*/) {
  ++seen.calls;
  floor.box().processor().regs()[cpu::reg16::ax] = 0x0002;
  floor.set_caller_carry(true);
}

/// The other half of the convention, and the one that proves the edit is
/// an edit and not a set: CF clear on success, over a caller that had it
/// set going in.
void report_success(service_floor& floor, std::uint8_t /*vector*/) {
  ++seen.calls;
  floor.set_caller_carry(false);
}

/// A machine, the sink watching it, and the programs it runs. On the
/// heap: a machine has a megabyte inside it.
struct rig {
  explicit rig(memory_layout layout = memory_layout::pc)
      : box(std::make_unique<machine>(layout, &log)) {
    seen = {};
  }

  [[nodiscard]] machine& pc() const noexcept { return *box; }

  /// Put bytes at `code_segment:at` through memory().ram() — the machine
  /// loading a program, not the program writing memory (memory_map.h).
  void poke(std::uint16_t at, std::initializer_list<std::uint8_t> bytes) const {
    std::uint32_t p = cpu::physical_address(code_segment, at);
    for (const std::uint8_t byte : bytes) {
      box->memory().ram()[p] = byte;
      ++p;
    }
  }

  /// Load an instruction stream at `code_segment:0000` and point the
  /// processor at it, with a stack, because everything here takes an
  /// interrupt.
  void program(std::initializer_list<std::uint8_t> bytes) const {
    poke(0, bytes);

    box->processor().reset();
    cpu::registers& regs = box->processor().regs();
    regs[cpu::sreg::cs] = code_segment;
    regs[cpu::sreg::ss] = code_segment;
    regs[cpu::reg16::sp] = stack_top;
    regs.ip = 0;
  }

  /// Point a vector somewhere, the way a program's own hooking code
  /// would — four bytes in the table, offset first.
  void hook(std::uint8_t vector, std::uint16_t segment,
            std::uint16_t offset) const {
    const std::uint32_t entry = cpu::physical_address(
        cpu::vector_table_segment, cpu::vector_table_offset(vector));
    const std::span<std::uint8_t> ram = box->memory().ram();
    ram[entry] = static_cast<std::uint8_t>(offset);
    ram[entry + 1] = static_cast<std::uint8_t>(offset >> 8u);
    ram[entry + 2] = static_cast<std::uint8_t>(segment);
    ram[entry + 3] = static_cast<std::uint8_t>(segment >> 8u);
  }

  /// Where `vector` points now.
  [[nodiscard]] std::uint32_t vector_at(std::uint8_t vector) const {
    const std::uint32_t entry = cpu::physical_address(
        cpu::vector_table_segment, cpu::vector_table_offset(vector));
    const std::span<const std::uint8_t> ram = box->memory().ram();
    return static_cast<std::uint32_t>(ram[entry]) |
           (static_cast<std::uint32_t>(ram[entry + 1]) << 8u) |
           (static_cast<std::uint32_t>(ram[entry + 2]) << 16u) |
           (static_cast<std::uint32_t>(ram[entry + 3]) << 24u);
  }

  /// The BIOS tick count, read out of the BDA the way a program reads it.
  [[nodiscard]] std::uint32_t ticks() const {
    const std::uint32_t at =
        cpu::physical_address(bda::segment, bda::timer_ticks);
    const std::span<const std::uint8_t> ram = box->memory().ram();
    return static_cast<std::uint32_t>(ram[at]) |
           (static_cast<std::uint32_t>(ram[at + 1]) << 8u) |
           (static_cast<std::uint32_t>(ram[at + 2]) << 16u) |
           (static_cast<std::uint32_t>(ram[at + 3]) << 24u);
  }

  void set_ticks(std::uint32_t value) const {
    const std::uint32_t at =
        cpu::physical_address(bda::segment, bda::timer_ticks);
    const std::span<std::uint8_t> ram = box->memory().ram();
    for (unsigned i = 0; i < 4; ++i) {
      ram[at + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
  }

  /// Step until the program halts or the machine stops. The cap is a
  /// test-failure device, not a scheduling one.
  void run(unsigned cap = 2000) const {
    unsigned steps = 0;
    while (!box->processor().halted() && !box->stopped() && steps < cap) {
      box->step();
      ++steps;
    }
  }

  [[nodiscard]] cpu::registers& regs() const noexcept {
    return box->processor().regs();
  }

  recording_diagnostics log;
  std::unique_ptr<machine> box;
};

// --- What power-on puts in memory --------------------------------------

TEST(service_reset, points_every_vector_at_a_stub_that_is_a_real_iret) {
  const rig r;

  for (unsigned v = 0; v < service::vector_stubs; ++v) {
    const auto vector = static_cast<std::uint8_t>(v);
    const std::uint16_t offset = service::stub_offset(vector);
    const auto entry = static_cast<std::uint32_t>(
        (static_cast<std::uint32_t>(service::stub_segment) << 16u) | offset);

    // Every vector but the two font pointers, which name a table rather
    // than an entry point and are checked on their own below (font.h).
    // The stub still exists for them — a vector's stub is not optional —
    // and only the pointer is aimed elsewhere.
    if (vector != font::generator_vector && vector != font::high_half_vector) {
      ASSERT_EQ(r.vector_at(vector), entry) << "vector " << v;
    }
    ASSERT_EQ(r.pc().memory().ram()[cpu::physical_address(service::stub_segment,
                                                          offset)],
              service::iret_opcode)
        << "vector " << v;
  }

  // And the continuation stubs, which no vector points at and which a
  // handler reaches by setting IP.
  for (unsigned slot = 0; slot < service::continuation_stubs; ++slot) {
    ASSERT_EQ(r.pc().memory().ram()[cpu::physical_address(
                  service::stub_segment, service::continuation_offset(slot))],
              service::iret_opcode);
  }
}

TEST(service_reset, lays_out_the_bios_data_area) {
  const rig r;
  const std::uint32_t area = cpu::physical_address(bda::segment, 0);

  EXPECT_EQ(r.ticks(), 0u);
  EXPECT_EQ(r.pc().memory().ram()[area + bda::timer_rollover], 0);

  // 640, in KiB, from the memory map rather than from a second opinion.
  const std::uint16_t kb =
      static_cast<std::uint16_t>(
          r.pc().memory().ram()[area + bda::memory_size_kb]) |
      static_cast<std::uint16_t>(
          r.pc().memory().ram()[area + bda::memory_size_kb + 1] << 8u);
  EXPECT_EQ(kb, conventional_ram_size / 1024u);
}

TEST(service_reset, lays_out_the_video_block_for_the_one_mode_there_is) {
  const rig r;
  const std::uint32_t area = cpu::physical_address(bda::segment, 0);
  const std::span<const std::uint8_t> ram = r.pc().memory().ram();

  // A real self test always leaves *a* mode recorded here because it
  // always sets one; this machine has one mode to record
  // (service_floor.h's `bda` video block).
  EXPECT_EQ(ram[area + bda::video_mode], bda::power_on_video_mode);
  EXPECT_EQ(ram[area + bda::video_columns], bda::power_on_video_columns);
  EXPECT_EQ(ram[area + bda::video_rows_minus_one],
            bda::power_on_video_rows_minus_one);
  EXPECT_EQ(ram[area + bda::character_points], bda::power_on_character_points);
}

// --- The hardware half of the self test ----------------------------------

TEST(service_post, programs_nothing_on_a_machine_with_no_timer_or_controller) {
  const rig r;
  r.pc().reset();

  // Nothing was written, so nothing was touched, so nothing is reported.
  // A self test that poked ports no card answers would put a line about
  // itself at the top of every boot log (service_floor.cpp).
  EXPECT_TRUE(r.log.notices.empty());
}

TEST(service_post, the_tick_arrives_without_the_program_asking_for_it) {
  recording_diagnostics log;
  auto box = std::make_unique<machine>(memory_layout::pc, &log);
  pic::controller irq(*box);
  pit timer(*box, irq);
  ASSERT_TRUE(box->attach(irq));
  ASSERT_TRUE(box->attach(timer));
  ASSERT_TRUE(box->schedule(timer.channel0_deadline()));
  ASSERT_TRUE(box->schedule(timer.channel2_deadline()));

  // The self test, which is the whole of what this test is about: after
  // it, a program that programs nothing at all still gets 18.2 Hz.
  box->reset();

  box->memory().ram()[cpu::physical_address(code_segment, 0)] = 0xF4;  // HLT
  cpu::registers& regs = box->processor().regs();
  regs[cpu::sreg::cs] = code_segment;
  regs[cpu::sreg::ss] = code_segment;
  regs[cpu::reg16::sp] = stack_top;
  regs.ip = 0;
  regs.set_flag(cpu::flag::if_, true);
  box->set_step_cost(1);

  const std::uint32_t at =
      cpu::physical_address(bda::segment, bda::timer_ticks);
  ASSERT_EQ(box->memory().ram()[at], 0);

  // One channel-0 period: 65536 input ticks, the divisor a self test
  // loads (service_floor.h's `post` namespace).
  box->run(box->time() + 65536 + 16);

  EXPECT_EQ(box->memory().ram()[at], 1);
  EXPECT_FALSE(box->stopped());
  EXPECT_TRUE(log.notices.empty());
}

TEST(service_post, the_last_run_s_picture_does_not_survive_the_reset_line) {
  recording_diagnostics log;
  auto box = std::make_unique<machine>(memory_layout::pc, &log);
  auto card = std::make_unique<ega>(*box);
  ASSERT_TRUE(box->attach(*card));

  // A previous run, drawing the way a program in mode 0Dh draws: the map
  // mask open to all four planes, then bytes into the window. Two of
  // them, at the two ends of it, because "the buffer" is the whole 64 KiB
  // the card answers for and not only the 8,000 bytes a 320x200 frame is
  // composed from — INT 10h AH=05h can page any of it into view.
  box->write_port8(0x3C4, 0x02);
  box->write_port8(0x3C5, 0x0F);
  card->write_memory(0xA0000, 0xFF);
  card->write_memory(0xAFFFF, 0x5A);
  ASSERT_EQ(card->plane_byte(0, 0x0000), 0xFF);
  ASSERT_EQ(card->plane_byte(3, 0xFFFF), 0x5A);

  box->reset();

  // Not one byte of it left. The card did not forget its planes — RESET
  // does not do that on real hardware and ega.h says why this one does
  // not either — the self test wrote over them, which is where a real
  // machine clears them too.
  std::uint32_t nonzero = 0;
  for (unsigned plane = 0; plane < ega::plane_count; ++plane) {
    for (std::uint32_t at = 0; at < ega::plane_size; ++at) {
      if (card->plane_byte(plane, static_cast<std::uint16_t>(at)) != 0) {
        ++nonzero;
      }
    }
  }
  EXPECT_EQ(nonzero, 0u);

  // And the card is where its own reset left it, not where the clear
  // needed it: this self test sets no video mode, so it may not leave the
  // sequencer looking as though one had been set. That is what makes a
  // warm boot's device state a cold boot's exactly (replay.h) — the
  // property this clear had to be added without breaking.
  EXPECT_EQ(card->map_mask(), 0x00);

  // Nothing to report. A self test that clears the buffer through the
  // machine's own bus would trip the video-mode discipline notice on
  // every page of it (machine.h) and put the BIOS in the boot log as a
  // program drawing before it asked for a mode.
  EXPECT_TRUE(log.notices.empty());
}

TEST(service_reset, rebuilds_the_table_but_keeps_what_was_installed) {
  const rig r;
  r.pc().services().provide(test_vector, &watch);

  // A program has hooked the vector and left a tick count behind.
  r.hook(test_vector, 0x1234, 0x5678);
  r.set_ticks(99);

  r.pc().reset();

  // The self test wrote the table and the BDA again...
  EXPECT_EQ(r.vector_at(test_vector),
            (static_cast<std::uint32_t>(service::stub_segment) << 16u) |
                service::stub_offset(test_vector));
  EXPECT_EQ(r.ticks(), 0u);

  // ...and the handler behind it is still there, because what a service
  // layer installed is wiring and not state.
  r.program({0xCD, test_vector, 0xF4});
  r.run();
  EXPECT_EQ(seen.calls, 1u);
}

TEST(service_floor_post, the_character_generator_is_in_the_bios_region) {
  const rig r;

  // The whole table, byte for byte, where font.h says it goes.
  const std::span<const std::uint8_t> glyphs = font::glyphs();
  const std::uint32_t at =
      cpu::physical_address(service::stub_segment, service::font_offset);
  for (std::uint16_t i = 0; i < font::table_bytes; ++i) {
    ASSERT_EQ(r.pc().memory().ram()[at + i], glyphs[i]) << "byte " << i;
  }

  // And it is well clear of the stubs: the last stub is nowhere near it,
  // which is the invariant service_floor.h's `font_offset` claims.
  EXPECT_GT(service::font_offset,
            service::continuation_offset(service::continuation_stubs - 1));
}

TEST(service_floor_post, the_two_font_vectors_point_at_it) {
  const rig r;

  // INT 43h names the whole table; INT 1Fh names its top half. Neither
  // holds an IRET stub, unlike every other vector — they are pointers to
  // data and never were entry points (font.h).
  EXPECT_EQ(r.vector_at(font::generator_vector),
            (static_cast<std::uint32_t>(service::stub_segment) << 16u) |
                service::font_offset);
  EXPECT_EQ(r.vector_at(font::high_half_vector),
            (static_cast<std::uint32_t>(service::stub_segment) << 16u) |
                (service::font_offset +
                 (font::high_half_first * font::glyph_height)));
}

TEST(service_floor_post, a_program_font_survives_until_the_next_reset) {
  const rig r;

  r.hook(font::generator_vector, 0x2000, 0x0100);
  EXPECT_EQ(r.vector_at(font::generator_vector), 0x20000100u);

  // A reset is a power-on, so the machine's own generator comes back —
  // the same rule the rest of the table follows.
  r.pc().reset();
  EXPECT_EQ(r.vector_at(font::generator_vector),
            (static_cast<std::uint32_t>(service::stub_segment) << 16u) |
                service::font_offset);
}

TEST(service_floor_layout, is_absent_from_a_machine_that_is_not_a_pc) {
  const rig r(memory_layout::flat);

  EXPECT_FALSE(r.pc().services().enabled());

  // Nothing was written anywhere: a flat machine is a megabyte of RAM
  // that belongs entirely to the program (memory_map.h).
  EXPECT_EQ(r.vector_at(test_vector), 0u);
  EXPECT_EQ(r.pc().memory().ram()[cpu::physical_address(service::stub_segment,
                                                        service::stub_base)],
            0);
}

// --- Dispatch ----------------------------------------------------------

TEST(service_dispatch, reaches_the_native_handler_with_the_registers_intact) {
  const rig r;
  r.pc().services().provide(test_vector, &watch);

  r.program({0xCD, test_vector, 0xF4});  // INT 80h ; HLT
  r.regs()[cpu::reg16::ax] = 0x3D02;
  r.regs()[cpu::reg16::bx] = 0x1234;
  r.regs()[cpu::reg16::cx] = 0xBEEF;
  r.regs()[cpu::sreg::ds] = 0x4321;

  // The INT instruction. Delivery lands on the stub and nothing native
  // has run yet: the callout is at the *next* step boundary.
  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);
  EXPECT_EQ(seen.calls, 0u);
  EXPECT_EQ(r.regs()[cpu::sreg::cs], service::stub_segment);
  EXPECT_EQ(r.regs().ip, service::stub_offset(test_vector));

  // The service: the handler, then the stub's IRET, in one step.
  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);

  EXPECT_EQ(seen.calls, 1u);
  EXPECT_EQ(seen.vector, test_vector);
  EXPECT_EQ(seen.regs[cpu::reg16::ax], 0x3D02);
  EXPECT_EQ(seen.regs[cpu::reg16::bx], 0x1234);
  EXPECT_EQ(seen.regs[cpu::reg16::cx], 0xBEEF);
  EXPECT_EQ(seen.regs[cpu::sreg::ds], 0x4321);

  // And what the frame said about the caller: the address after the INT,
  // which is what the 8086 pushes.
  EXPECT_EQ(seen.caller_cs, code_segment);
  EXPECT_EQ(seen.caller_ip, 0x0002);
}

TEST(service_dispatch, returns_through_the_stubs_own_iret) {
  const rig r;
  r.pc().services().provide(test_vector, &watch);

  r.program({0xCD, test_vector, 0xF4});
  r.regs().set_flag(cpu::flag::if_ | cpu::flag::sf, true);
  const std::uint16_t sp_before = r.regs()[cpu::reg16::sp];
  const std::uint16_t flags_before = r.regs().flags;

  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);
  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);

  // Back where the INT came from, with the stack unwound and the flag
  // word restored — including IF, which delivery cleared. Nothing here
  // imitates any of that: the IRET at the stub did it.
  EXPECT_EQ(r.regs()[cpu::sreg::cs], code_segment);
  EXPECT_EQ(r.regs().ip, 0x0002);
  EXPECT_EQ(r.regs()[cpu::reg16::sp], sp_before);
  EXPECT_EQ(r.regs().flags, flags_before);

  // The handler saw the caller's flags on the stack, not the ones
  // delivery had already cleared IF in.
  EXPECT_EQ(seen.caller_flags, flags_before);
  EXPECT_FALSE(seen.regs.flag_set(cpu::flag::if_));
}

TEST(service_dispatch, lets_a_handler_report_failure_in_the_callers_carry) {
  const rig r;
  r.pc().services().provide(test_vector, &report_failure);

  r.program({0xCD, test_vector, 0xF4});
  ASSERT_FALSE(r.regs().flag_set(cpu::flag::cf));

  r.run();

  EXPECT_EQ(seen.calls, 1u);
  EXPECT_TRUE(r.regs().flag_set(cpu::flag::cf));
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0002);
}

TEST(service_dispatch, lets_a_handler_clear_a_carry_the_caller_arrived_with) {
  const rig r;
  r.pc().services().provide(test_vector, &report_success);

  r.program({0xCD, test_vector, 0xF4});
  r.regs().set_flag(cpu::flag::cf, true);

  r.run();

  EXPECT_EQ(seen.calls, 1u);
  EXPECT_FALSE(r.regs().flag_set(cpu::flag::cf));
}

TEST(service_dispatch, is_bypassed_entirely_by_a_vector_the_program_hooked) {
  const rig r;
  r.pc().services().provide(test_vector, &watch);

  // The program hooks INT 80h itself and then calls it. Nothing tells the
  // machine it has done so; the entry simply stops pointing at our stub.
  //
  //   0000  31 C0              XOR AX, AX
  //   0002  8E D8              MOV DS, AX
  //   0004  C7 06 00 02 11 00  MOV word [0200], 0011h   ; 80h * 4
  //   000A  8C 0E 02 02        MOV [0202], CS
  //   000E  CD 80              INT 80h
  //   0010  F4                 HLT
  //   0011  45                 INC BP                   ; the hook
  //   0012  CF                 IRET
  r.program({0x31, 0xC0, 0x8E, 0xD8, 0xC7, 0x06, 0x00, 0x02, 0x11, 0x00, 0x8C,
             0x0E, 0x02, 0x02, 0xCD, 0x80, 0xF4, 0x45, 0xCF});

  r.run();

  EXPECT_TRUE(r.pc().processor().halted());
  EXPECT_EQ(r.regs()[cpu::reg16::bp], 1);

  // Not "the handler declined to run" — the handler was never reachable.
  EXPECT_EQ(seen.calls, 0u);
  EXPECT_TRUE(r.log.calls.empty());
}

TEST(service_dispatch, stops_readably_on_a_vector_nothing_implements) {
  const rig r;

  r.program({0xCD, absent_vector, 0xF4});
  r.regs()[cpu::reg16::ax] = 0x4C00;

  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);
  EXPECT_EQ(r.pc().step(), cpu::step_status::stopped);

  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::unimplemented_service);
  EXPECT_EQ(r.pc().stop().at,
            cpu::physical_address(service::stub_segment,
                                  service::stub_offset(absent_vector)));

  // The line a human reads: which interrupt, which function, and who
  // asked for it.
  ASSERT_EQ(r.log.calls.size(), 1u);
  EXPECT_EQ(r.log.calls[0].vector, absent_vector);
  EXPECT_EQ(r.log.calls[0].function(), 0x4C);
  EXPECT_EQ(r.log.calls[0].ax, 0x4C00);
  EXPECT_EQ(r.log.calls[0].caller_cs, code_segment);
  EXPECT_EQ(r.log.calls[0].caller_ip, 0x0002);
  EXPECT_EQ(r.log.calls[0].outcome, service_outcome::unimplemented);

  ASSERT_EQ(r.log.stops.size(), 1u);
  EXPECT_EQ(r.log.stops[0], r.pc().stop());

  // Nothing was invented and nothing ran: the stub's IRET is still the
  // next thing that would execute, so the machine can be inspected right
  // where it gave up.
  EXPECT_EQ(r.regs().ip, service::stub_offset(absent_vector));

  // And a stop stays one line however many steps a caller takes past it.
  EXPECT_EQ(r.pc().step(), cpu::step_status::stopped);
  EXPECT_EQ(r.log.calls.size(), 1u);
  EXPECT_EQ(r.log.stops.size(), 1u);
}

TEST(service_dispatch, traces_a_call_that_was_answered) {
  const rig r;
  r.pc().services().provide(test_vector, &watch);

  r.program({0xCD, test_vector, 0xF4});
  r.regs()[cpu::reg16::ax] = 0x0900;
  r.run();

  ASSERT_EQ(r.log.calls.size(), 1u);
  EXPECT_EQ(r.log.calls[0],
            (service_call{.vector = test_vector,
                          .ax = 0x0900,
                          .caller_cs = code_segment,
                          .caller_ip = 0x0002,
                          .outcome = service_outcome::handled}));
}

TEST(service_dispatch, waits_for_a_boundary_that_owes_no_interrupt) {
  const rig r;
  r.pc().services().provide(test_vector, &watch);

  // A program being single-stepped over an INT. The trap is owed by the
  // INT instruction itself, so it falls due at the stub — between the
  // native handler and the IRET that ends it. The service must still
  // happen exactly once, which it does by not starting until the
  // boundary is clear.
  r.program({0xCD, test_vector, 0xF4});
  r.poke(0x0010, {0xCF});  // the debugger's trap handler: IRET
  r.hook(cpu::interrupt_vector::single_step, code_segment, 0x0010);
  r.regs().set_flag(cpu::flag::tf, true);

  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);  // INT 80h
  EXPECT_EQ(seen.calls, 0u);

  ASSERT_EQ(r.pc().step(), cpu::step_status::serviced);  // the owed trap
  EXPECT_EQ(seen.calls, 0u);
  EXPECT_EQ(r.regs()[cpu::sreg::cs], code_segment);

  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);  // the trap's IRET
  EXPECT_EQ(seen.calls, 0u);
  EXPECT_EQ(r.regs()[cpu::sreg::cs], service::stub_segment);

  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);  // now the service
  EXPECT_EQ(seen.calls, 1u);
  EXPECT_EQ(r.regs()[cpu::sreg::cs], code_segment);
  EXPECT_EQ(r.regs().ip, 0x0002);
}

// --- The default timer service -----------------------------------------

TEST(timer_service, ticks_the_bios_count_and_chains_the_user_vector) {
  const rig r;
  r.pc().services().provide(service::user_tick_vector, &watch);

  r.program({0xF4});  // HLT — the machine waits for the interrupt
  r.regs().set_flag(cpu::flag::if_, true);
  r.pc().processor().raise_intr(service::timer_vector);

  // Four steps, and they are the whole mechanism: the interrupt is
  // delivered onto the stub; the timer handler runs and chains into 1Ch,
  // whose own stub IRETs back; the continuation runs and IRETs back to
  // the program; and the HLT the program never got to execute finally
  // does. Only then is there nothing left to do.
  ASSERT_EQ(r.pc().step(), cpu::step_status::serviced);
  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);
  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);
  ASSERT_EQ(r.pc().step(), cpu::step_status::ran);
  EXPECT_EQ(r.pc().step(), cpu::step_status::halted);

  EXPECT_EQ(r.ticks(), 1u);
  EXPECT_EQ(seen.calls, 1u);
  EXPECT_EQ(seen.vector, service::user_tick_vector);

  // The user tick was a real interrupt push, so it returns to the
  // continuation — the second half of the timer handler — exactly as an
  // `INT 1Ch` instruction in a BIOS would return to the instruction after
  // it.
  EXPECT_EQ(seen.caller_cs, service::stub_segment);
  EXPECT_EQ(seen.caller_ip,
            service::continuation_offset(service::timer_continuation));

  // Back where the program was, with its flags.
  EXPECT_EQ(r.regs()[cpu::sreg::cs], code_segment);
  EXPECT_TRUE(r.regs().flag_set(cpu::flag::if_));
}

TEST(timer_service, rolls_the_count_over_at_midnight) {
  const rig r;
  r.set_ticks(bda::ticks_per_day - 1);

  r.program({0xF4});
  r.regs().set_flag(cpu::flag::if_, true);
  r.pc().processor().raise_intr(service::timer_vector);
  r.run();

  EXPECT_EQ(r.ticks(), 0u);
  EXPECT_EQ(r.pc().memory().ram()[cpu::physical_address(bda::segment,
                                                        bda::timer_rollover)],
            1);
}

TEST(timer_service, acknowledges_the_interrupt_controller) {
  const rig r;
  recording_device controller;
  controller.wants(port_range{.first = 0x20, .last = 0x21});
  ASSERT_TRUE(r.pc().attach(controller));

  r.program({0xF4});
  r.regs().set_flag(cpu::flag::if_, true);
  r.pc().processor().raise_intr(service::timer_vector);
  r.run();

  ASSERT_EQ(controller.accesses.size(), 1u);
  EXPECT_EQ(controller.accesses[0],
            (device_access{.what = device_access::kind::write_port,
                           .at = pic::master_command_port,
                           .value = pic::end_of_interrupt}));
}

TEST(timer_service, says_so_when_there_is_no_controller_to_acknowledge) {
  const rig r;

  r.program({0xF4});
  r.regs().set_flag(cpu::flag::if_, true);
  r.pc().processor().raise_intr(service::timer_vector);
  r.run();

  // There is no 8259 in this machine yet (M2-D1, #46). The EOI is a real
  // write to a real port, so the port map reports that nothing answers
  // for it rather than the handler pretending it did not happen.
  ASSERT_EQ(r.log.notices.size(), 1u);
  EXPECT_EQ(r.log.notices[0].what, notice_kind::unclaimed_port_write);
  EXPECT_EQ(r.log.notices[0].at, pic::master_command_port);
  EXPECT_FALSE(r.pc().stopped());
}

// --- The exit criterion ------------------------------------------------

TEST(timer_service, a_program_hooks_int_1ch_counts_ticks_and_reads_the_bda) {
  const rig r;

  //   0000  31 C0              XOR AX, AX
  //   0002  8E D8              MOV DS, AX
  //   0004  C7 06 70 00 1F 00  MOV word [0070], 001Fh   ; 1Ch * 4
  //   000A  8C 0E 72 00        MOV [0072], CS
  //   000E  31 ED              XOR BP, BP
  //   0010  FB                 STI
  //   0011  83 FD 03           CMP BP, 3                ; wait:
  //   0014  72 FB              JB wait
  //   0016  B8 40 00           MOV AX, 0040h
  //   0019  8E D8              MOV DS, AX
  //   001B  A1 6C 00           MOV AX, [006C]           ; the tick count
  //   001E  F4                 HLT
  //   001F  45                 INC BP                   ; the tick handler
  //   0020  CF                 IRET
  r.program({0x31, 0xC0, 0x8E, 0xD8, 0xC7, 0x06, 0x70, 0x00, 0x1F, 0x00, 0x8C,
             0x0E, 0x72, 0x00, 0x31, 0xED, 0xFB, 0x83, 0xFD, 0x03, 0x72, 0xFB,
             0xB8, 0x40, 0x00, 0x8E, 0xD8, 0xA1, 0x6C, 0x00, 0xF4, 0x45, 0xCF});

  // IRQ0, injected: there is no PIT yet (M2-D1, #46), so the line is
  // driven by hand. Exactly three requests, and the next one is not
  // raised until the tick count says the last one has been counted —
  // the line drops when the processor takes the vector, which is a step
  // before the handler that does the counting runs.
  constexpr std::uint32_t wanted = 3;
  std::uint32_t raised = 0;
  unsigned steps = 0;
  while (!r.pc().processor().halted() && !r.pc().stopped() && steps < 4000) {
    if (raised < wanted && r.ticks() == raised) {
      r.pc().processor().raise_intr(service::timer_vector);
      ++raised;
    }
    r.pc().step();
    ++steps;
  }

  ASSERT_TRUE(r.pc().processor().halted());

  // The program's own hook ran, once per tick...
  EXPECT_EQ(r.regs()[cpu::reg16::bp], wanted);
  // ...the BIOS count agrees...
  EXPECT_EQ(r.ticks(), wanted);
  // ...and the program read the same number out of 40:6C for itself.
  EXPECT_EQ(r.regs()[cpu::reg16::ax], wanted);
}

// --- The BIOS time of day: INT 1Ah --------------------------------------

/// The midnight flag's byte, in the machine's own memory.
[[nodiscard]] std::uint8_t& rollover_byte(const rig& r) {
  return r.pc()
      .memory()
      .ram()[cpu::physical_address(bda::segment, bda::timer_rollover)];
}

TEST(time_of_day_service, reads_the_count_the_timer_keeps) {
  const rig r;
  r.set_ticks(0x0012'3456);

  //     mov ah, 0 / int 1Ah / hlt
  r.program({0xB4, 0x00, 0xCD, service::time_of_day_vector, 0xF4});
  r.regs()[cpu::reg16::ax] = 0xFFFF;
  r.run();

  ASSERT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.regs()[cpu::reg16::cx], 0x0012);
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 0x3456);
  // No day went by: AL is zero, and AH is the zero it was called with.
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0000);
  // A read, and nothing else: the count is where it was.
  EXPECT_EQ(r.ticks(), 0x0012'3456u);
}

TEST(time_of_day_service, reports_midnight_once_and_clears_it) {
  const rig r;
  r.set_ticks(5);
  rollover_byte(r) = 1;

  //     mov ah, 0 / int 1Ah / mov bx, ax / mov ah, 0 / int 1Ah / hlt
  r.program({0xB4, 0x00, 0xCD, service::time_of_day_vector, 0x89, 0xC3, 0xB4,
             0x00, 0xCD, service::time_of_day_vector, 0xF4});
  r.run();

  ASSERT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.regs()[cpu::reg16::bx], 0x0001);  // the first read saw the day
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0000);  // the second did not
  EXPECT_EQ(rollover_byte(r), 0);
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 5);
  EXPECT_EQ(r.regs()[cpu::reg16::cx], 0);
}

TEST(time_of_day_service, sets_the_count_and_forgets_the_midnight) {
  const rig r;
  r.set_ticks(5);
  rollover_byte(r) = 1;

  //     mov ah, 1 / mov cx, 0012h / mov dx, 3456h / int 1Ah / hlt
  r.program({0xB4, 0x01, 0xB9, 0x12, 0x00, 0xBA, 0x56, 0x34, 0xCD,
             service::time_of_day_vector, 0xF4});
  r.run();

  ASSERT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.ticks(), 0x0012'3456u);
  EXPECT_EQ(rollover_byte(r), 0);
}

TEST(time_of_day_service, refuses_every_function_but_those_two) {
  // AH=02h is the real-time clock this machine does not have. A refusal,
  // and the count untouched.
  const rig r;
  r.set_ticks(7);

  //     mov ah, 2 / int 1Ah / hlt
  r.program({0xB4, 0x02, 0xCD, service::time_of_day_vector, 0xF4});
  r.run();

  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::unimplemented_service);
  EXPECT_EQ(r.ticks(), 7u);
}

// --- A vector no driver is behind: INT 33h -------------------------------

TEST(absent_driver, the_mouse_reset_comes_back_as_it_went_and_is_said_once) {
  const rig r;

  //     xor ax, ax / mov bx, 1234h / int 33h / int 33h / hlt
  r.program({0x31, 0xC0, 0xBB, 0x34, 0x12, 0xCD, service::mouse_vector, 0xCD,
             service::mouse_vector, 0xF4});
  r.regs()[cpu::reg16::cx] = 0x5678;
  r.regs()[cpu::reg16::dx] = 0x9ABC;
  r.run();

  // Not a stop: a PC with no mouse driver loaded answers exactly this.
  ASSERT_FALSE(r.pc().stopped());
  ASSERT_TRUE(r.pc().processor().halted());
  // AX is still 0000h, which is how a program reads "no driver", and no
  // other register was written either.
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0000);
  EXPECT_EQ(r.regs()[cpu::reg16::bx], 0x1234);
  EXPECT_EQ(r.regs()[cpu::reg16::cx], 0x5678);
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 0x9ABC);

  // Both calls were answered, and the machine said why once, naming the
  // vector, AL and the first caller.
  ASSERT_EQ(r.log.calls.size(), 2u);
  EXPECT_EQ(r.log.calls[0].vector, service::mouse_vector);
  EXPECT_EQ(r.log.calls[0].outcome, service_outcome::handled);
  EXPECT_EQ(r.log.calls[1].outcome, service_outcome::handled);
  std::vector<notice> said;
  for (const notice& what : r.log.notices) {
    if (what.what == notice_kind::absent_driver_called) {
      said.push_back(what);
    }
  }
  ASSERT_EQ(said.size(), 1u);
  EXPECT_EQ(said[0], (notice{.what = notice_kind::absent_driver_called,
                             .at = service::mouse_vector,
                             .value = 0x00,
                             .cs = code_segment,
                             .ip = 0x0007}));
}

TEST(absent_driver, a_reset_lets_it_be_said_again) {
  const rig r;
  const auto said = [&] {
    return std::ranges::count_if(r.log.notices, [](const notice& what) {
      return what.what == notice_kind::absent_driver_called;
    });
  };

  r.program({0xCD, service::mouse_vector, 0xF4});
  r.run();
  EXPECT_EQ(said(), 1);

  r.pc().reset();
  r.program({0xCD, service::mouse_vector, 0xF4});
  r.run();
  EXPECT_EQ(said(), 2);
}

TEST(absent_driver, a_program_that_installs_a_driver_is_answered_by_it) {
  // The vector is real memory: a mouse driver a program brought with it
  // and hooked is what runs, and the machine says nothing.
  const rig r;
  //     0100: mov ax, FFFFh / iret
  r.poke(0x0100, {0xB8, 0xFF, 0xFF, 0xCF});
  r.hook(service::mouse_vector, code_segment, 0x0100);

  r.program({0x31, 0xC0, 0xCD, service::mouse_vector, 0xF4});
  r.run();

  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0xFFFF);
  for (const notice& what : r.log.notices) {
    EXPECT_NE(what.what, notice_kind::absent_driver_called);
  }
}

// --- The driver, on a machine with a mouse: INT 33h (#683) ---------------
//
// The functions a program has been seen to call, each as a program
// calls it, and the refusal every other gets. What the mouse itself keeps
// is `mouse_test.cpp`'s.

TEST(mouse_driver, a_reset_says_a_driver_is_there_and_how_many_buttons) {
  const rig r;
  r.pc().pointer().plug(true);
  r.pc().pointer().show();

  //     xor ax, ax / mov bx, 1234h / int 33h / hlt
  r.program({0x31, 0xC0, 0xBB, 0x34, 0x12, 0xCD, service::mouse_vector, 0xF4});
  r.run();

  ASSERT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], service::mouse_installed);
  EXPECT_EQ(r.regs()[cpu::reg16::bx], mouse::button_count);
  // And the cursor is hidden again, as a reset leaves it.
  EXPECT_FALSE(r.pc().pointer().shown());
  for (const notice& what : r.log.notices) {
    EXPECT_NE(what.what, notice_kind::absent_driver_called);
  }
}

TEST(mouse_driver, the_software_reset_answers_as_the_reset_does) {
  const rig r;
  r.pc().pointer().plug(true);
  r.pc().pointer().show();

  //     mov ax, 0021h / int 33h / hlt
  r.program({0xB8, 0x21, 0x00, 0xCD, service::mouse_vector, 0xF4});
  r.run();

  ASSERT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], service::mouse_installed);
  EXPECT_EQ(r.regs()[cpu::reg16::bx], mouse::button_count);
  EXPECT_FALSE(r.pc().pointer().shown());
}

TEST(mouse_driver, show_and_hide_are_functions_one_and_two) {
  const rig r;
  r.pc().pointer().plug(true);

  //     mov ax, 1 / int 33h / hlt
  r.program({0xB8, 0x01, 0x00, 0xCD, service::mouse_vector, 0xF4});
  r.run();
  EXPECT_TRUE(r.pc().pointer().shown());

  //     mov ax, 2 / int 33h / hlt
  r.program({0xB8, 0x02, 0x00, 0xCD, service::mouse_vector, 0xF4});
  r.run();
  EXPECT_FALSE(r.pc().pointer().shown());
}

TEST(mouse_driver, function_three_reads_the_buttons_and_the_position) {
  const rig r;
  r.pc().pointer().plug(true);
  ASSERT_TRUE(r.pc().post_pointer(10, 20));
  ASSERT_TRUE(r.pc().post_button(mouse_button::right, true));

  //     mov ax, 3 / int 33h / hlt
  r.program({0xB8, 0x03, 0x00, 0xCD, service::mouse_vector, 0xF4});
  r.run();

  ASSERT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0003);
  EXPECT_EQ(r.regs()[cpu::reg16::bx], 0x0002);
  // The column on the 640-wide screen a driver reports over this mode.
  EXPECT_EQ(r.regs()[cpu::reg16::cx], 20);
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 20);
}

TEST(mouse_driver, function_four_puts_the_cursor_somewhere) {
  const rig r;
  r.pc().pointer().plug(true);

  //     mov ax, 4 / mov cx, 300 / mov dx, 150 / int 33h / hlt
  r.program({0xB8, 0x04, 0x00, 0xB9, 0x2C, 0x01, 0xBA, 0x96, 0x00, 0xCD,
             service::mouse_vector, 0xF4});
  r.run();

  EXPECT_EQ(r.pc().pointer().x(), 300);
  EXPECT_EQ(r.pc().pointer().y(), 150);
}

TEST(mouse_driver, function_nine_takes_the_hot_spot_and_the_masks_at_es_dx) {
  const rig r;
  r.pc().pointer().plug(true);
  r.pc().pointer().show();
  ASSERT_TRUE(r.pc().post_pointer(100, 50));

  // At 0200h: a screen mask of zeroes and a cursor mask whose first row
  // is 8001h, the two end pixels, and nothing below.
  for (std::uint16_t i = 0; i < 64; ++i) {
    r.poke(static_cast<std::uint16_t>(0x0200 + i), {0x00});
  }
  r.poke(0x0220, {0x01, 0x80});

  //     mov ax, 9 / mov bx, 3 / mov cx, 2 / mov dx, 0200h / int 33h / hlt
  r.program({0xB8, 0x09, 0x00, 0xBB, 0x03, 0x00, 0xB9, 0x02, 0x00, 0xBA, 0x00,
             0x02, 0xCD, service::mouse_vector, 0xF4});
  r.regs()[cpu::sreg::es] = code_segment;
  r.run();
  ASSERT_FALSE(r.pc().stopped());

  std::vector<std::uint8_t> frame(frame_pixels, 5);
  frame_cover under;
  r.pc().pointer().compose(frame, under);
  const auto at = [&](unsigned x, unsigned y) {
    return frame[std::size_t{y} * frame_width + x];
  };
  // The shape's corner is the hot spot left and up of the pointer.
  EXPECT_EQ(at(97, 48), 15);
  EXPECT_EQ(at(98, 48), 0);
  EXPECT_EQ(at(112, 48), 15);
  EXPECT_EQ(at(97, 49), 0);
  EXPECT_EQ(at(96, 48), 5);
}

TEST(mouse_driver, functions_seven_and_eight_say_where_it_may_go) {
  const rig r;
  r.pc().pointer().plug(true);

  //     mov ax, 7 / mov cx, 2552 / mov dx, 0 / int 33h
  //     mov ax, 8 / mov cx, 0 / mov dx, 1592 / int 33h / hlt
  r.program({0xB8,
             0x07,
             0x00,
             0xB9,
             0xF8,
             0x09,
             0xBA,
             0x00,
             0x00,
             0xCD,
             service::mouse_vector,
             0xB8,
             0x08,
             0x00,
             0xB9,
             0x00,
             0x00,
             0xBA,
             0x38,
             0x06,
             0xCD,
             service::mouse_vector,
             0xF4});
  r.run();
  ASSERT_FALSE(r.pc().stopped());

  // The frame spans the range, whichever way round it was given.
  ASSERT_TRUE(r.pc().post_pointer(0, 0));
  EXPECT_EQ(r.pc().pointer().x(), 0);
  EXPECT_EQ(r.pc().pointer().y(), 0);
  ASSERT_TRUE(r.pc().post_pointer(160, 100));
  EXPECT_EQ(r.pc().pointer().x(), 1276);
  EXPECT_EQ(r.pc().pointer().y(), 796);
}

TEST(mouse_driver, function_fifteen_has_no_motion_to_scale) {
  const rig r;
  r.pc().pointer().plug(true);
  ASSERT_TRUE(r.pc().post_pointer(10, 20));

  //     mov ax, 0Fh / int 33h / hlt
  r.program({0xB8, 0x0F, 0x00, 0xCD, service::mouse_vector, 0xF4});
  r.run();
  EXPECT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.pc().pointer().x(), 20);
  EXPECT_EQ(r.pc().pointer().y(), 20);
}

/// A machine with an interrupt controller, and a program that gives the
/// driver a handler for `mask` and waits. The handler, at 0100h, adds one
/// to 0200h, keeps its AX, BX, CX and DX behind it, and returns far with
/// every one of them spoiled.
struct called_rig : rig {
  explicit called_rig(std::uint8_t mask) : irq(pc()) {
    pc().attach(irq);
    pc().pointer().wire(irq);
    pc().pointer().plug(true);
    // The self test, and then every line closed, as a program finds the
    // mouse's.
    pc().reset();
    pc().write_port8(pic::data_port, 0xFF);
    poke(0x0100, {0x2E, 0xFF, 0x06, 0x00, 0x02,  // inc word cs:[0200h]
                  0x2E, 0xA3, 0x02, 0x02,        // mov cs:[0202h], ax
                  0x2E, 0x89, 0x1E, 0x04, 0x02,  // mov cs:[0204h], bx
                  0x2E, 0x89, 0x0E, 0x06, 0x02,  // mov cs:[0206h], cx
                  0x2E, 0x89, 0x16, 0x08, 0x02,  // mov cs:[0208h], dx
                  0x31, 0xC0, 0x89, 0xC3, 0x89, 0xC1, 0x89,
                  0xC2, 0x89, 0xC6, 0x89, 0xC5, 0xCB});
    poke(0x0200, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
    //     mov ax, 0Ch / mov cx, mask / mov dx, 0100h / int 33h
    //     mov si, 1234h / mov bp, 5678h / sti
    //  a: cmp word cs:[0200h], 0 / je a / hlt
    program({0xB8,
             0x0C,
             0x00,
             0xB9,
             mask,
             0x00,
             0xBA,
             0x00,
             0x01,
             0xCD,
             service::mouse_vector,
             0xBE,
             0x34,
             0x12,
             0xBD,
             0x78,
             0x56,
             0xFB,
             0x2E,
             0x83,
             0x3E,
             0x00,
             0x02,
             0x00,
             0x74,
             0xF8,
             0xF4});
    regs()[cpu::sreg::es] = code_segment;
  }

  [[nodiscard]] std::uint16_t word(std::uint16_t at) const {
    const std::uint32_t p = cpu::physical_address(code_segment, at);
    const std::span<const std::uint8_t> ram = box->memory().ram();
    return static_cast<std::uint16_t>(ram[p] | (ram[p + 1] << 8u));
  }

  pic::controller irq;
};

TEST(mouse_driver, function_twelve_calls_the_program_when_something_happens) {
  const called_rig r{0x7F};
  r.run(200);
  ASSERT_FALSE(r.pc().stopped());
  ASSERT_FALSE(r.pc().processor().halted()) << "nothing has happened yet";

  ASSERT_TRUE(r.pc().post_pointer(10, 20));
  ASSERT_TRUE(r.pc().post_button(mouse_button::left, true));
  r.run();
  ASSERT_TRUE(r.pc().processor().halted());

  // One call with both in it, and where the hand is.
  EXPECT_EQ(r.word(0x0200), 1);
  EXPECT_EQ(r.word(0x0202), mouse::moved | mouse::left_down);
  EXPECT_EQ(r.word(0x0204), 0x0001);
  EXPECT_EQ(r.word(0x0206), 20);
  EXPECT_EQ(r.word(0x0208), 20);

  // And the program has its registers and its stack back.
  EXPECT_EQ(r.regs()[cpu::reg16::si], 0x1234);
  EXPECT_EQ(r.regs()[cpu::reg16::bp], 0x5678);
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x000C);
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 0x0100);
  EXPECT_EQ(r.regs()[cpu::reg16::sp], stack_top);
  EXPECT_TRUE(r.regs().flag_set(cpu::flag::if_));
}

TEST(mouse_driver, function_twelve_calls_for_nothing_it_was_not_asked_about) {
  // The left button going down, and no more.
  const called_rig r{0x02};
  r.run(200);
  ASSERT_TRUE(r.pc().post_pointer(10, 20));
  ASSERT_TRUE(r.pc().post_button(mouse_button::right, true));
  r.run(200);
  EXPECT_EQ(r.word(0x0200), 0);
  ASSERT_TRUE(r.pc().post_button(mouse_button::left, true));
  r.run();
  EXPECT_EQ(r.word(0x0200), 1);
  EXPECT_EQ(r.word(0x0202), mouse::left_down);
}

TEST(mouse_driver, function_twelve_needs_a_line_to_call_on) {
  const rig r;
  r.pc().pointer().plug(true);

  //     mov ax, 0Ch / mov cx, 1 / int 33h / hlt
  r.program(
      {0xB8, 0x0C, 0x00, 0xB9, 0x01, 0x00, 0xCD, service::mouse_vector, 0xF4});
  r.run();
  EXPECT_TRUE(r.pc().stopped());
}

TEST(mouse_driver, a_function_no_program_has_called_is_refused) {
  // Function 5, the press counts: a real driver has it, and nothing this
  // machine runs asks. A stop, not a guess.
  const rig r;
  r.pc().pointer().plug(true);

  //     mov ax, 5 / int 33h / hlt
  r.program({0xB8, 0x05, 0x00, 0xCD, service::mouse_vector, 0xF4});
  r.run();

  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::unimplemented_service);
}

}  // namespace
}  // namespace amberfolio::machine
