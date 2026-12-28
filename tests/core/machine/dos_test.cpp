// SPDX-License-Identifier: AGPL-3.0-only
//
// The INT 21h subset (M2-D7, #52): the issue's own exit criterion — a
// program creates, writes, reopens, seeks, reads back and unlinks a file,
// verifying contents and every error path — plus the standard handles,
// date/time, console output, exit and the Ctrl-Break detour.
//
// Every test drives a real `INT 21h` (or `INT 20h`) through the machine,
// the way service_floor_test.cpp drives its own vector: a program cannot
// tell the difference between a native handler and a hooked one, so a
// test that called a handler function directly would not be testing what
// a program actually observes.
//
// Every byte of every program below is written here, from the encoding —
// the clean-content rule applies to test data exactly as it does to
// everything else (PLAN.md §6).

#include "amberfolio/machine/dos.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/interrupts.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_vfs.h"
#include "amberfolio/machine/report.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/state.h"
#include "amberfolio/machine/vfs.h"
#include "gtest/gtest.h"
#include "machine/test_device.h"

namespace amberfolio::machine {
namespace {

using test::recording_diagnostics;

constexpr std::uint16_t code_segment = 0x2000;
constexpr std::uint16_t stack_top = 0x1000;

/// Where a test pokes an ASCIZ pathname before pointing DS:DX at it.
constexpr std::uint16_t path_area = 0x0080;

/// Where a test pokes or reads back file/console data. Comfortably past
/// `path_area` and comfortably below the stack, with room for more than
/// one `io_chunk_size` (512, dos.cpp) so the chunking loop itself is
/// exercised, not just the single-chunk case.
constexpr std::uint16_t data_area = 0x0200;

/// A machine wired up exactly as `install_dos_services()` expects: a
/// filesystem attached before the vectors are installed, and a sink that
/// keeps what it is told instead of printing it.
struct rig {
  rig()
      : fs(std::make_unique<memory_filesystem>()),
        box(std::make_unique<machine>(memory_layout::pc, &log)) {
    box->set_filesystem(*fs);
    install_dos_services(box->services());
  }

  [[nodiscard]] machine& pc() const noexcept { return *box; }
  [[nodiscard]] cpu::registers& regs() const noexcept {
    return box->processor().regs();
  }

  void poke(std::uint16_t at, std::initializer_list<std::uint8_t> bytes) const {
    std::uint32_t p = cpu::physical_address(code_segment, at);
    for (const std::uint8_t byte : bytes) {
      box->memory().ram()[p] = byte;
      ++p;
    }
  }

  /// Write `text` at `code_segment:at`, NUL-terminated — an ASCIZ
  /// pathname (or, without the terminator mattering, an AH=09h string)
  /// the way a program would have it in its own data segment.
  void write_asciz(std::uint16_t at, std::string_view text) const {
    std::uint32_t p = cpu::physical_address(code_segment, at);
    for (const char c : text) {
      box->memory().ram()[p] = static_cast<std::uint8_t>(c);
      ++p;
    }
    box->memory().ram()[p] = 0;
  }

  [[nodiscard]] std::uint8_t byte_at(std::uint16_t at) const {
    return box->memory().ram()[cpu::physical_address(code_segment, at)];
  }

  /// Load `INT 21h ; HLT` at offset 0 and point the processor at it, with
  /// a stack — every call here takes an interrupt.
  void program() const {
    poke(0, {0xCD, 0x21, 0xF4});
    box->processor().reset();
    cpu::registers& r = regs();
    r[cpu::sreg::cs] = code_segment;
    r[cpu::sreg::ss] = code_segment;
    r[cpu::reg16::sp] = stack_top;
    r.ip = 0;
  }

  /// Same, but `INT 20h ; HLT` — the PSP-style terminator.
  void program20() const {
    poke(0, {0xCD, 0x20, 0xF4});
    box->processor().reset();
    cpu::registers& r = regs();
    r[cpu::sreg::cs] = code_segment;
    r[cpu::sreg::ss] = code_segment;
    r[cpu::reg16::sp] = stack_top;
    r.ip = 0;
  }

  void run(unsigned cap = 4000) const {
    unsigned steps = 0;
    while (!box->processor().halted() && !box->stopped() && steps < cap) {
      box->step();
      ++steps;
    }
  }

  /// Set up AX/BX/CX/DX/DS, run `INT 21h` to the HLT (or a stop) and
  /// answer whether the machine halted rather than stopped — the shape
  /// every test below wants, since most of them care about AX and CF
  /// afterward and nothing else.
  void call(std::uint16_t ax, std::uint16_t bx = 0, std::uint16_t cx = 0,
            std::uint16_t dx = 0, std::uint16_t ds = code_segment) const {
    program();
    cpu::registers& r = regs();
    r[cpu::reg16::ax] = ax;
    r[cpu::reg16::bx] = bx;
    r[cpu::reg16::cx] = cx;
    r[cpu::reg16::dx] = dx;
    r[cpu::sreg::ds] = ds;
    run();
  }

  [[nodiscard]] bool carry() const { return regs().flag_set(cpu::flag::cf); }

  recording_diagnostics log;
  std::unique_ptr<memory_filesystem> fs;
  std::unique_ptr<machine> box;
};

[[nodiscard]] std::uint16_t ah(std::uint8_t function) {
  return static_cast<std::uint16_t>(function) << 8u;
}

// --- The file-activity channel (M4-G3/#104, M4-G4/#105) ----------------
//
// A service call says AH=3Dh and where it came from; only the DOS layer
// knows which file, and it does not know that until the handler has
// resolved the path (diagnostics.h). These are the tests that the answer
// reaches the sink - the path canonical, the handle the one the program
// got back, and the refusals reported rather than swallowed, because "is
// there a save in slot A" is a question a program asks by opening a file
// and no is an answer.

/// The events the last call produced, in order.
[[nodiscard]] std::vector<file_event> events(const rig& r) {
  return r.log.files;
}

TEST(dos_file_events, a_create_names_the_path_and_the_handle_it_answered) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  const std::vector<file_event> got = events(r);
  ASSERT_EQ(got.size(), 1U);
  EXPECT_EQ(got[0].what, file_action::create);
  EXPECT_EQ(got[0].handle, r.regs()[cpu::reg16::ax]);
  EXPECT_EQ(got[0].error, vfs_error::none);
  EXPECT_TRUE(got[0].ok());

  std::array<char, dos_path_capacity> text{};
  format_dos_path(got[0].path, text);
  EXPECT_STREQ(text.data(), "\\GAME.DAT");
}

TEST(dos_file_events, an_open_that_fails_is_reported_with_its_reason) {
  rig r;
  r.write_asciz(path_area, "MISSING.DAT");
  r.call(ah(0x3D), 0, 0, path_area);
  ASSERT_TRUE(r.carry());

  const std::vector<file_event> got = events(r);
  ASSERT_EQ(got.size(), 1U);
  EXPECT_EQ(got[0].what, file_action::open);
  EXPECT_EQ(got[0].error, vfs_error::file_not_found);
  EXPECT_FALSE(got[0].ok());
  // No handle to name, and the field says so rather than carrying the
  // last one that happened to be there.
  EXPECT_EQ(got[0].handle, 0U);
}

TEST(dos_file_events, a_close_carries_the_path_the_handle_was_opened_on) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];

  r.log.files.clear();
  r.call(ah(0x3E), handle);
  ASSERT_FALSE(r.carry());

  const std::vector<file_event> got = events(r);
  ASSERT_EQ(got.size(), 1U);
  EXPECT_EQ(got[0].what, file_action::close);
  EXPECT_EQ(got[0].handle, handle);
  std::array<char, dos_path_capacity> text{};
  format_dos_path(got[0].path, text);
  EXPECT_STREQ(text.data(), "\\GAME.DAT");
}

TEST(dos_file_events, a_close_says_whether_anything_moved_through_it) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  std::uint16_t handle = r.regs()[cpu::reg16::ax];

  // Written through: four bytes out of the caller's buffer.
  r.write_asciz(static_cast<std::uint16_t>(path_area + 0x40), "abcd");
  r.call(ah(0x40), handle, 4, static_cast<std::uint16_t>(path_area + 0x40));
  ASSERT_FALSE(r.carry());
  r.log.files.clear();
  r.call(ah(0x3E), handle);
  ASSERT_FALSE(r.carry());
  {
    const std::vector<file_event> got = events(r);
    ASSERT_EQ(got.size(), 1U);
    EXPECT_TRUE(got[0].written_through);
    EXPECT_FALSE(got[0].read_through);
  }

  // Opened and given straight back — which is what the program does to
  // every save slot in turn when it lists them, and is not a read.
  r.call(ah(0x3D), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  handle = r.regs()[cpu::reg16::ax];
  r.log.files.clear();
  r.call(ah(0x3E), handle);
  ASSERT_FALSE(r.carry());
  {
    const std::vector<file_event> got = events(r);
    ASSERT_EQ(got.size(), 1U);
    EXPECT_FALSE(got[0].read_through) << "nothing was read out of it";
    EXPECT_FALSE(got[0].written_through);
  }

  // And now one that is read.
  r.call(ah(0x3D), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  handle = r.regs()[cpu::reg16::ax];
  r.call(ah(0x3F), handle, 4, static_cast<std::uint16_t>(path_area + 0x40));
  ASSERT_FALSE(r.carry());
  ASSERT_EQ(r.regs()[cpu::reg16::ax], 4U);
  r.log.files.clear();
  r.call(ah(0x3E), handle);
  ASSERT_FALSE(r.carry());
  {
    const std::vector<file_event> got = events(r);
    ASSERT_EQ(got.size(), 1U);
    EXPECT_TRUE(got[0].read_through);
  }
}

TEST(dos_file_events, mkdir_and_unlink_are_named_too) {
  rig r;
  r.write_asciz(path_area, "SAVE");
  r.call(ah(0x39), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  r.write_asciz(path_area, "SAVE\\SLOT.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  r.call(ah(0x3E), r.regs()[cpu::reg16::ax]);
  ASSERT_FALSE(r.carry());
  r.write_asciz(path_area, "SAVE\\SLOT.DAT");
  r.call(ah(0x41), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  const std::vector<file_event> got = events(r);
  ASSERT_EQ(got.size(), 4U);
  EXPECT_EQ(got[0].what, file_action::mkdir);
  EXPECT_EQ(got[1].what, file_action::create);
  EXPECT_EQ(got[2].what, file_action::close);
  EXPECT_EQ(got[3].what, file_action::unlink);

  std::array<char, dos_path_capacity> text{};
  format_dos_path(got[3].path, text);
  EXPECT_STREQ(text.data(), "\\SAVE\\SLOT.DAT");
}

TEST(dos_file_events, a_second_mkdir_of_the_same_name_reports_the_refusal) {
  // What a Gold Box save does on every visit to the camp screen: make the
  // save directory, ignore the answer, and write into it. The refusal is
  // ordinary, and the point of reporting it is that a reader of a log can
  // tell it from a refusal that mattered.
  rig r;
  r.write_asciz(path_area, "SAVE");
  r.call(ah(0x39), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  r.log.files.clear();

  r.write_asciz(path_area, "SAVE");
  r.call(ah(0x39), 0, 0, path_area);
  EXPECT_TRUE(r.carry());

  const std::vector<file_event> got = events(r);
  ASSERT_EQ(got.size(), 1U);
  EXPECT_EQ(got[0].what, file_action::mkdir);
  EXPECT_EQ(got[0].error, vfs_error::access_denied);
}

TEST(dos_file_events, the_reads_and_writes_in_between_say_nothing_here) {
  // The channel is the naming calls and nothing else: a run's file
  // activity is which files it touched, and a line per 512-byte chunk
  // would bury that under the thing the service trace already shows.
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];
  r.write_asciz(data_area, "DATA");
  r.log.files.clear();

  r.call(ah(0x40), handle, 4, data_area);
  ASSERT_FALSE(r.carry());
  r.call(ah(0x42), handle, 0, 0);
  ASSERT_FALSE(r.carry());
  r.call(ah(0x3F), handle, 4, data_area);
  ASSERT_FALSE(r.carry());

  EXPECT_TRUE(events(r).empty());
}

// --- The same thing in the trace report (#121) -------------------------
//
// The live stream above is what a host prints as a run happens. The trace
// report is what a reader reads afterwards, and until #121 it had the
// service calls and not the file events - so `INT21 ax=3D00 handled` was
// the whole of what a report said about a program that had spent its
// startup asking for a file that is not there. These are the tests that
// the tail carries the path and the answer, and that a run which opened
// what it meant to does not read like one that did not.

[[nodiscard]] std::string trace_text(const rig& r) {
  std::vector<char> buffer(trace_report_capacity);
  const std::size_t n = format_trace_report(r.pc(), buffer);
  return {buffer.data(), n};
}

[[nodiscard]] bool has(std::string_view haystack, std::string_view needle) {
  return haystack.find(needle) != std::string_view::npos;
}

TEST(dos_file_trace, a_failed_open_names_the_path_and_what_dos_answered) {
  rig r;
  r.pc().trace().enable(true);
  r.write_asciz(path_area, "POR\\POOL.CFG");
  r.call(ah(0x3D), 0, 0, path_area);
  ASSERT_TRUE(r.carry());

  const std::string text = trace_text(r);
  EXPECT_TRUE(has(text,
                  "trace file=open \\POR\\POOL.CFG handle=0000 "
                  "path_not_found from="))
      << text;
  EXPECT_TRUE(has(text, "files_seen=1 kept=1")) << text;
}

TEST(dos_file_trace, tells_not_there_from_no_handles_left) {
  // The three answers the report has to keep apart, named rather than
  // numbered: `vfs_error_name` spells each one as its own enumerator, so
  // a line in a log and a case in vfs.h are searchable with one string.
  rig r;
  r.pc().trace().enable(true);
  r.write_asciz(path_area, "SAVE");
  r.call(ah(0x39), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  r.call(ah(0x39), 0, 0, path_area);
  ASSERT_TRUE(r.carry());
  r.write_asciz(path_area, "MISSING.DAT");
  r.call(ah(0x3D), 0, 0, path_area);
  ASSERT_TRUE(r.carry());

  const std::string text = trace_text(r);
  EXPECT_TRUE(has(text, "trace file=mkdir \\SAVE handle=0000 none from="))
      << text;
  EXPECT_TRUE(
      has(text, "trace file=mkdir \\SAVE handle=0000 access_denied from="))
      << text;
  EXPECT_TRUE(has(text,
                  "trace file=open \\MISSING.DAT handle=0000 "
                  "file_not_found from="))
      << text;
}

TEST(dos_file_trace, an_open_that_worked_is_not_read_as_one_that_did_not) {
  rig r;
  r.pc().trace().enable(true);
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  const std::string text = trace_text(r);
  // The handle it actually answered with, and `none` where a failure
  // would carry its reason.
  EXPECT_TRUE(has(text, "trace file=create \\GAME.DAT handle=0005 none from="))
      << text;
  EXPECT_FALSE(has(text, "file_not_found")) << text;
  EXPECT_FALSE(has(text, "path_not_found")) << text;
}

TEST(dos_file_trace, a_name_that_does_not_resolve_at_all_is_reported_too) {
  // The one naming failure this machine used to report nowhere: the name
  // is refused by `canonicalize()` before the filesystem is consulted, so
  // no path exists to name and the event carries the root. A program
  // asking for a file on a drive this machine does not have is exactly
  // how "please insert the disk" happens with nothing in the log.
  rig r;
  r.pc().trace().enable(true);
  r.write_asciz(path_area, "A:\\POOL.CFG");
  r.call(ah(0x3D), 0, 0, path_area);
  ASSERT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], dos_error_code(vfs_error::invalid_drive));

  const std::vector<file_event> got = events(r);
  ASSERT_EQ(got.size(), 1U);
  EXPECT_EQ(got[0].what, file_action::open);
  EXPECT_EQ(got[0].error, vfs_error::invalid_drive);
  EXPECT_TRUE(got[0].path.is_root());

  EXPECT_TRUE(
      has(trace_text(r), "trace file=open \\ handle=0000 invalid_drive from="))
      << trace_text(r);
}

TEST(dos_file_trace, keeps_nothing_when_nobody_asked_for_a_trace) {
  // The rule the whole facility rests on: off unless asked for, and a run
  // with it off is the same run. The sink still hears the event - that
  // channel is the host's to filter - but the ring is empty and the
  // report says so.
  rig r;
  r.write_asciz(path_area, "MISSING.DAT");
  r.call(ah(0x3D), 0, 0, path_area);
  ASSERT_TRUE(r.carry());

  EXPECT_EQ(events(r).size(), 1U) << "the sink is a separate channel";
  EXPECT_EQ(r.pc().trace().files_seen(), 0U);
  EXPECT_EQ(trace_text(r), "amberfolio: stop trace=off\n");
}

// --- The exit criterion: create, write, reopen, seek, read, unlink -----

TEST(dos_file_io, creates_writes_reopens_seeks_reads_back_and_unlinks) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  constexpr std::string_view payload = "AMBER FOLIO TEST DATA";
  r.write_asciz(data_area, payload);

  // AH=3Ch create: the standard handles fill 0-4, so this is handle 5,
  // exactly as programs written against DOS expect.
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];
  EXPECT_EQ(handle, 5u);

  // AH=40h write.
  r.call(ah(0x40), handle, static_cast<std::uint16_t>(payload.size()),
         data_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], payload.size());

  // AH=3Eh close.
  r.call(ah(0x3E), handle);
  ASSERT_FALSE(r.carry());

  // AH=3Dh reopen, read-only: the slot close() freed is handle 5 again.
  r.call(ah(0x3D), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], handle);

  // AH=42h seek to the start (a program cannot assume a fresh open()
  // already sits at 0 in this subset's own tests, even though it does).
  r.call(ah(0x42) | 0, handle, 0, 0);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0u);
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 0u);

  // AH=3Fh read the whole thing back.
  r.call(ah(0x3F), handle, static_cast<std::uint16_t>(payload.size()),
         data_area + 0x0100);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], payload.size());
  for (std::size_t i = 0; i < payload.size(); ++i) {
    EXPECT_EQ(r.byte_at(static_cast<std::uint16_t>(data_area + 0x0100 + i)),
              static_cast<std::uint8_t>(payload[i]))
        << "byte " << i;
  }

  r.call(ah(0x3E), handle);
  ASSERT_FALSE(r.carry());

  // AH=41h unlink.
  r.call(ah(0x41), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  // And it is really gone: reopening it fails.
  r.call(ah(0x3D), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax],
            dos_error_code(vfs_error::file_not_found));
}

TEST(dos_file_io, moves_more_than_one_io_chunk_on_read_and_write) {
  rig r;
  r.write_asciz(path_area, "BIG.DAT");

  // io_chunk_size (dos.cpp) is 512; 700 bytes forces the loop around
  // twice on both sides.
  constexpr std::uint16_t length = 700;
  for (std::uint16_t i = 0; i < length; ++i) {
    r.poke(static_cast<std::uint16_t>(data_area + i),
           {static_cast<std::uint8_t>(i)});
  }

  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];

  r.call(ah(0x40), handle, length, data_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], length);

  r.call(ah(0x42) | 0, handle, 0, 0);
  ASSERT_FALSE(r.carry());

  r.call(ah(0x3F), handle, length, data_area + 0x0400);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], length);
  for (std::uint16_t i = 0; i < length; ++i) {
    EXPECT_EQ(r.byte_at(static_cast<std::uint16_t>(data_area + 0x0400 + i)),
              static_cast<std::uint8_t>(i))
        << "byte " << i;
  }
}

TEST(dos_file_io, size_zero_write_truncates_at_the_current_position) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.write_asciz(data_area, "0123456789");

  r.call(ah(0x3C), 0, 0, path_area);
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];
  r.call(ah(0x40), handle, 10, data_area);
  ASSERT_FALSE(r.carry());

  // Seek to the middle, then write zero bytes: the file shrinks to five.
  r.call(ah(0x42) | 0, handle, 0, 5);
  ASSERT_FALSE(r.carry());
  r.call(ah(0x40), handle, 0, data_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0u);

  r.call(ah(0x42) | 2, handle, 0, 0);  // seek from end, offset 0
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 5u);
}

// --- Open/create error paths --------------------------------------------

TEST(dos_open, fails_on_a_file_that_does_not_exist) {
  rig r;
  r.write_asciz(path_area, "NOPE.DAT");
  r.call(ah(0x3D), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax],
            dos_error_code(vfs_error::file_not_found));
}

TEST(dos_open, fails_when_the_directory_does_not_exist) {
  rig r;
  r.write_asciz(path_area, "NODIR\\GAME.DAT");
  r.call(ah(0x3D), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax],
            dos_error_code(vfs_error::path_not_found));
}

TEST(dos_open, validates_the_access_mode) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  r.call(ah(0x3E), r.regs()[cpu::reg16::ax]);

  // AL=3 is outside 0-2 (read/write/read-write).
  r.call(ah(0x3D) | 3, 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], invalid_access_code);
}

TEST(dos_read, refuses_a_write_only_handle) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];
  r.call(ah(0x3E), handle);

  r.call(ah(0x3D) | 1, 0, 0, path_area);  // write-only
  ASSERT_FALSE(r.carry());
  const std::uint16_t wo = r.regs()[cpu::reg16::ax];

  r.call(ah(0x3F), wo, 1, data_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], dos_error_code(vfs_error::access_denied));
}

TEST(dos_write, refuses_a_read_only_handle) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];
  r.call(ah(0x3E), handle);

  r.call(ah(0x3D) | 0, 0, 0, path_area);  // read-only
  ASSERT_FALSE(r.carry());
  const std::uint16_t ro = r.regs()[cpu::reg16::ax];

  r.call(ah(0x40), ro, 1, data_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], dos_error_code(vfs_error::access_denied));
}

// --- Close/unlink/mkdir error paths -------------------------------------

TEST(dos_close, fails_on_a_handle_that_is_not_open) {
  rig r;
  r.call(ah(0x3E), 5);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax],
            dos_error_code(vfs_error::invalid_handle));
}

TEST(dos_unlink, fails_on_a_file_that_does_not_exist) {
  rig r;
  r.write_asciz(path_area, "NOPE.DAT");
  r.call(ah(0x41), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax],
            dos_error_code(vfs_error::file_not_found));
}

TEST(dos_mkdir, fails_when_the_name_is_already_taken) {
  rig r;
  r.write_asciz(path_area, "SAVE");
  r.call(ah(0x39), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  r.call(ah(0x39), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], dos_error_code(vfs_error::access_denied));
}

// --- Seek -----------------------------------------------------------------

TEST(dos_seek, returns_the_32_bit_position_in_dx_ax) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];

  // Past 64K, so DX has to carry the high half or the test is trivial.
  constexpr std::uint32_t target = 0x00010203;
  r.program();
  cpu::registers& regs = r.regs();
  regs[cpu::reg16::ax] = ah(0x42);  // AL = 0, seek from start
  regs[cpu::reg16::bx] = handle;
  regs[cpu::reg16::cx] = static_cast<std::uint16_t>(target >> 16u);
  regs[cpu::reg16::dx] = static_cast<std::uint16_t>(target);
  r.run();

  ASSERT_FALSE(r.carry());
  const auto got =
      (static_cast<std::uint32_t>(r.regs()[cpu::reg16::dx]) << 16u) |
      r.regs()[cpu::reg16::ax];
  EXPECT_EQ(got, target);
}

TEST(dos_seek, rejects_an_origin_outside_0_2) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];

  r.call(static_cast<std::uint16_t>(ah(0x42) | 3), handle);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], invalid_function_code);
}

TEST(dos_seek, refuses_a_non_file_handle) {
  rig r;
  r.call(ah(0x42), 1);  // handle 1: STDOUT, a console handle
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax],
            dos_error_code(vfs_error::invalid_handle));
}

// --- The DOS handle table -------------------------------------------------

TEST(dos_handles, reports_too_many_open_files_when_the_table_is_full) {
  rig r;

  // Five standard handles are already open; twenty is the table's whole
  // capacity (dos.h), so fifteen more creates fill it exactly.
  for (unsigned i = 0; i < 15; ++i) {
    char name[13];
    std::snprintf(name, sizeof name, "F%u.DAT", i);
    r.write_asciz(path_area, name);
    r.call(ah(0x3C), 0, 0, path_area);
    ASSERT_FALSE(r.carry()) << "file " << i;
    ASSERT_EQ(r.regs()[cpu::reg16::ax], 5u + i) << "file " << i;
  }

  r.write_asciz(path_area, "ONEMORE.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax],
            dos_error_code(vfs_error::too_many_open_files));
}

TEST(dos_handles, a_reset_closes_the_files_a_program_left_open) {
  rig r;

  // Each round leaves one file open and resets the machine. The
  // filesystem outlives every reset, so a reset that only forgot the
  // handle would run it out of slots within `max_open_handles` rounds
  // and refuse every open after that (#514).
  r.write_asciz(path_area, "HELD.DAT");
  for (std::size_t i = 0; i < 3 * memory_filesystem::max_open_handles; ++i) {
    r.call(ah(0x3C), 0, 0, path_area);
    ASSERT_FALSE(r.carry()) << "round " << i;
    ASSERT_EQ(r.regs()[cpu::reg16::ax], 5u) << "round " << i;
    r.pc().reset();
    ASSERT_EQ(r.pc().dos().find(5), nullptr) << "round " << i;
  }
}

// --- The standard handles ---------------------------------------------

TEST(dos_standard_handles,
     the_documented_sink_reads_nothing_and_discards_writes) {
  rig r;

  // Handle 0: STDIN, one of the documented-sink handles — no keyboard
  // service exists yet (#53), so the honest answer is "no data".
  r.call(ah(0x3F), 0, 10, data_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0u);

  // Handle 3 (STDAUX): a write reports every byte accepted, and nothing
  // reaches the console — dos.h's top comment.
  r.write_asciz(data_area, "IGNORED");
  r.call(ah(0x40), 3, 7, data_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 7u);

  std::array<std::uint8_t, 16> drained{};
  EXPECT_EQ(r.pc().console().read(drained), 0u);
}

TEST(dos_standard_handles, ah40_on_handle_two_reaches_the_console_sink) {
  rig r;
  r.write_asciz(data_area, "STDERR LINE");
  r.call(ah(0x40), 2, 11, data_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 11u);

  std::array<std::uint8_t, 16> drained{};
  const std::size_t got = r.pc().console().read(drained);
  ASSERT_EQ(got, 11u);
  EXPECT_EQ(drained[0], 'S');
}

// --- Console output: AH=02h, AH=09h --------------------------------------

TEST(dos_console, ah02_writes_one_character) {
  rig r;
  r.call(ah(0x02), 0, 0, static_cast<std::uint8_t>('X'));
  ASSERT_FALSE(r.carry());

  std::array<std::uint8_t, 4> drained{};
  ASSERT_EQ(r.pc().console().read(drained), 1u);
  EXPECT_EQ(drained[0], 'X');
}

TEST(dos_console, ah09_writes_until_the_dollar_sign) {
  rig r;
  r.write_asciz(data_area, "HELLO$UNSEEN");
  r.call(ah(0x09), 0, 0, data_area);
  ASSERT_FALSE(r.carry());

  std::array<std::uint8_t, 16> drained{};
  const std::size_t got = r.pc().console().read(drained);
  ASSERT_EQ(got, 5u);
  EXPECT_EQ(drained[0], 'H');
  EXPECT_EQ(drained[4], 'O');
}

// --- Date/time: AH=2Ah, AH=2Ch ---------------------------------------------

TEST(dos_datetime, ah2a_reads_the_seeded_wall_clock) {
  rig r;
  ASSERT_TRUE(r.pc().set_wall_time(
      {.year = 1999, .month = 3, .day = 4, .hour = 0, .minute = 0}));

  r.call(ah(0x2A));
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::cx], 1999u);
  EXPECT_EQ(r.regs().get(cpu::reg8::dh), 3u);
  EXPECT_EQ(r.regs().get(cpu::reg8::dl), 4u);
}

TEST(dos_datetime, ah2c_reads_the_seeded_wall_clock) {
  rig r;
  ASSERT_TRUE(r.pc().set_wall_time({.year = 1999,
                                    .month = 3,
                                    .day = 4,
                                    .hour = 13,
                                    .minute = 45,
                                    .second = 6}));

  r.call(ah(0x2C));
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs().get(cpu::reg8::ch), 13u);
  EXPECT_EQ(r.regs().get(cpu::reg8::cl), 45u);
  EXPECT_EQ(r.regs().get(cpu::reg8::dh), 6u);
}

// --- Exit: AH=4Ch, INT 20h -------------------------------------------------

TEST(dos_exit, ah4c_stores_the_code_and_stops_the_machine) {
  rig r;
  r.call(ah(0x4C) | 0x07);

  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::program_exited);
  EXPECT_EQ(r.pc().stop().exit_code, 7u);
  EXPECT_TRUE(r.pc().dos().exited());
  EXPECT_EQ(r.pc().dos().exit_code(), 7u);
}

TEST(dos_exit, int20h_stops_with_code_zero) {
  rig r;
  r.program20();
  r.run();

  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::program_exited);
  EXPECT_EQ(r.pc().stop().exit_code, 0u);
}

// --- Everything else logs and stops ----------------------------------

// --- AH=33h: the Ctrl-Break check ------------------------------------------

TEST(dos_break_check, is_off_and_may_be_asked_to_stay_off) {
  const rig r;
  r.call(ah(0x33), 0, 0, 0x00FF);
  EXPECT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.regs().get(cpu::reg8::dl), 0);

  r.call(ah(0x33) | 0x01, 0, 0, 0x0000);
  EXPECT_FALSE(r.pc().stopped());
}

TEST(dos_break_check, at_every_call_is_refused) {
  const rig r;
  r.call(ah(0x33) | 0x01, 0, 0, 0x0001);
  EXPECT_TRUE(r.pc().stopped());
}

// --- AH=25h / AH=35h: the interrupt vectors -------------------------------

TEST(dos_vectors, ah25_writes_the_real_vector_table_entry) {
  rig r;
  r.call(ah(0x25) | 0x60, 0, 0, 0xBEEF, 0x1234);

  ASSERT_TRUE(r.pc().processor().halted());
  EXPECT_FALSE(r.carry());

  cpu::processor& cpu = r.pc().processor();
  const std::uint16_t at = cpu::vector_table_offset(0x60);
  EXPECT_EQ(cpu.read_word(cpu::vector_table_segment, at), 0xBEEFu);
  EXPECT_EQ(cpu.read_word(cpu::vector_table_segment,
                          static_cast<std::uint16_t>(at + 2)),
            0x1234u);
}

TEST(dos_vectors, ah35_reads_it_back_into_es_bx) {
  rig r;
  r.call(ah(0x25) | 0x60, 0, 0, 0xBEEF, 0x1234);
  ASSERT_FALSE(r.carry());

  r.call(ah(0x35) | 0x60);
  ASSERT_TRUE(r.pc().processor().halted());
  EXPECT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::bx], 0xBEEFu);
  EXPECT_EQ(r.regs()[cpu::sreg::es], 0x1234u);
}

TEST(dos_vectors, ah35_sees_a_vector_the_program_stored_by_hand) {
  rig r;

  // Four bytes at 0000:0084 *is* hooking INT 21h's neighbour, and this
  // layer has no table of its own that could disagree (service_floor.h).
  cpu::processor& cpu = r.pc().processor();
  const std::uint16_t at = cpu::vector_table_offset(0x21);
  cpu.write_word(cpu::vector_table_segment, at, 0x0042);
  cpu.write_word(cpu::vector_table_segment, static_cast<std::uint16_t>(at + 2),
                 0x9000);

  // Reached through INT 20h, since INT 21h no longer points at us.
  r.program20();
  r.run();
  EXPECT_TRUE(r.pc().stopped());
}

TEST(dos_vectors, ah35_of_an_unhooked_vector_answers_this_machines_stub) {
  rig r;
  r.call(ah(0x35) | 0x10);

  ASSERT_TRUE(r.pc().processor().halted());
  EXPECT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::sreg::es], service::stub_segment);
  EXPECT_EQ(r.regs()[cpu::reg16::bx], service::stub_offset(0x10));
}

// --- AH=44h AL=00h: what is behind a handle -------------------------------

TEST(dos_ioctl, the_console_handles_are_character_devices) {
  rig r;
  r.call(ah(0x44) | 0x00, 1);

  ASSERT_TRUE(r.pc().processor().halted());
  EXPECT_FALSE(r.carry());
  // Bit 7 (character device) and bit 1 (the console output device), and
  // nothing else — bit 6 stays clear because a read of this handle
  // answers zero bytes, which is end of file (dos.cpp).
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 0x0082u);
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0082u);
}

TEST(dos_ioctl, the_documented_sink_handles_are_the_nul_device) {
  rig r;
  for (const std::uint16_t handle :
       {std::uint16_t{0}, std::uint16_t{3}, std::uint16_t{4}}) {
    r.call(ah(0x44) | 0x00, handle);
    ASSERT_FALSE(r.carry()) << "handle " << handle;
    EXPECT_EQ(r.regs()[cpu::reg16::dx], 0x0084u) << "handle " << handle;
  }
}

TEST(dos_ioctl, a_file_reports_the_drive_and_whether_it_has_been_written) {
  rig r;
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  const std::uint16_t handle = r.regs()[cpu::reg16::ax];

  // Freshly created: bit 7 clear (a file), the drive in bits 0-5, and
  // bit 6 set because nothing has gone through it yet.
  r.call(ah(0x44) | 0x00, handle);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::dx],
            static_cast<std::uint16_t>(only_drive | 0x40u));

  r.write_asciz(data_area, "X");
  r.call(ah(0x40), handle, 1, data_area);
  ASSERT_FALSE(r.carry());

  r.call(ah(0x44) | 0x00, handle);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::dx], std::uint16_t{only_drive});
}

TEST(dos_ioctl, a_handle_that_names_nothing_open_fails) {
  rig r;
  r.call(ah(0x44) | 0x00, 19);

  ASSERT_TRUE(r.pc().processor().halted());
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax],
            dos_error_code(vfs_error::invalid_handle));
}

TEST(dos_ioctl, setting_device_information_is_deferred) {
  rig r;
  r.call(ah(0x44) | 0x01, 1);

  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::unimplemented_service);
}

TEST(dos_dispatch, an_unknown_function_logs_and_stops) {
  rig r;
  r.call(ah(0x60));  // Never a DOS function this machine will implement.

  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::unimplemented_service);
  ASSERT_FALSE(r.log.calls.empty());
  EXPECT_EQ(r.log.calls.back().function(), 0x60);
  EXPECT_EQ(r.log.calls.back().vector, 0x21);
}

TEST(dos_dispatch, the_date_time_setters_are_deferred) {
  rig r;
  r.call(ah(0x2B));
  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::unimplemented_service);
}

TEST(dos_drive, ah19_answers_the_one_drive) {
  const rig r;
  r.call(ah(0x19) | 0x2A);
  EXPECT_FALSE(r.pc().stopped());
  EXPECT_FALSE(r.carry());
  EXPECT_EQ(r.regs().get(cpu::reg8::al), 2);  // Zero-based: C.
  EXPECT_EQ(r.regs().get(cpu::reg8::ah), 0x19);
}

// --- Ctrl-Break, the DOS half -------------------------------------------

TEST(dos_break, a_console_call_detours_through_a_hooked_int23h) {
  rig r;

  //   0000  CD 21              INT 21h                  ; AH=02h DL='X'
  //   0002  F4                 HLT
  //   0003  45                 INC BP                   ; the hook
  //   0004  CF                 IRET
  r.poke(0, {0xCD, 0x21, 0xF4, 0x45, 0xCF});

  // Hook INT 23h at code_segment:0003, the way a program's own Ctrl-Break
  // handler would.
  const std::uint32_t entry = cpu::physical_address(
      cpu::vector_table_segment, cpu::vector_table_offset(0x23));
  const std::span<std::uint8_t> ram = r.pc().memory().ram();
  ram[entry] = 0x03;
  ram[entry + 1] = 0x00;
  ram[entry + 2] = static_cast<std::uint8_t>(code_segment);
  ram[entry + 3] = static_cast<std::uint8_t>(code_segment >> 8u);

  // The BIOS break flag, set as if #53 had just seen Ctrl-Break.
  r.pc().memory().ram()[cpu::physical_address(bda::segment, bda::break_flag)] =
      bda::break_flag_bit;

  r.box->processor().reset();
  cpu::registers& regs = r.regs();
  regs[cpu::sreg::cs] = code_segment;
  regs[cpu::sreg::ss] = code_segment;
  regs[cpu::reg16::sp] = stack_top;
  regs.ip = 0;
  regs[cpu::reg16::ax] = ah(0x02);
  regs[cpu::reg16::dx] = static_cast<std::uint8_t>('X');
  r.run();

  ASSERT_TRUE(r.pc().processor().halted());

  // The hook ran...
  EXPECT_EQ(r.regs()[cpu::reg16::bp], 1u);
  // ...the flag is clear again...
  EXPECT_EQ(r.pc().memory().ram()[cpu::physical_address(bda::segment,
                                                        bda::break_flag)],
            0);
  // ...and the console call it detoured never ran: no byte reached the
  // sink, and the machine halted on the HLT right after the original
  // INT 21h rather than stopping or looping — the original call's own
  // return address, not the hook's.
  std::array<std::uint8_t, 4> drained{};
  EXPECT_EQ(r.pc().console().read(drained), 0u);
  EXPECT_FALSE(r.pc().stopped());
}

// --- The current directory (#397) ----------------------------------------
//
// Set by a host before the load, and what every relative name a program
// hands INT 21h resolves against. The root is the default, and a machine
// left there resolves every name exactly as it did before there was one.

[[nodiscard]] dos_path path_named(std::string_view text) {
  const vfs_result<dos_path> where =
      canonicalize(dos_path{}, std::span<const char>(text.data(), text.size()));
  EXPECT_TRUE(where.ok()) << text;
  return where.value;
}

[[nodiscard]] std::string opened_path(const rig& r) {
  const std::vector<file_event> got = events(r);
  EXPECT_FALSE(got.empty());
  std::array<char, dos_path_capacity> text{};
  if (!got.empty()) {
    format_dos_path(got.back().path, text);
  }
  return {text.data()};
}

TEST(dos_current_directory, is_the_root_until_a_host_says_otherwise) {
  const rig r;
  EXPECT_TRUE(r.pc().dos().current_directory().is_root());
  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(opened_path(r), "\\GAME.DAT");
}

TEST(dos_current_directory, a_relative_name_resolves_inside_it) {
  const rig r;
  ASSERT_EQ(r.fs->mkdir(path_named("\\POOLRAD")), vfs_error::none);
  ASSERT_EQ(r.pc().dos().set_current_directory(*r.fs, path_named("\\POOLRAD")),
            vfs_error::none);

  r.write_asciz(path_area, "GAME.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(opened_path(r), "\\POOLRAD\\GAME.DAT");
  EXPECT_TRUE(r.fs->exists(path_named("\\POOLRAD\\GAME.DAT")));
  EXPECT_FALSE(r.fs->exists(path_named("\\GAME.DAT")));
}

TEST(dos_current_directory, an_absolute_name_and_a_drive_ignore_it) {
  const rig r;
  ASSERT_EQ(r.fs->mkdir(path_named("\\POOLRAD")), vfs_error::none);
  ASSERT_EQ(r.fs->mkdir(path_named("\\SAVE")), vfs_error::none);
  ASSERT_EQ(r.pc().dos().set_current_directory(*r.fs, path_named("\\POOLRAD")),
            vfs_error::none);

  r.write_asciz(path_area, "C:\\SAVE\\SAVGAMA.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(opened_path(r), "\\SAVE\\SAVGAMA.DAT");

  r.write_asciz(path_area, "\\SAVE\\SAVGAMB.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(opened_path(r), "\\SAVE\\SAVGAMB.DAT");

  // And `..` climbs out of it, as it does in DOS.
  r.write_asciz(path_area, "..\\TOP.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(opened_path(r), "\\TOP.DAT");
}

TEST(dos_current_directory, refuses_a_directory_that_is_not_there) {
  const rig r;
  ASSERT_EQ(r.fs->mkdir(path_named("\\POOLRAD")), vfs_error::none);
  ASSERT_EQ(r.pc().dos().set_current_directory(*r.fs, path_named("\\POOLRAD")),
            vfs_error::none);

  // Not there, and a file: both refused, and the directory stays put.
  EXPECT_EQ(r.pc().dos().set_current_directory(*r.fs, path_named("\\NOPE")),
            vfs_error::path_not_found);
  ASSERT_TRUE(r.fs->create(path_named("\\FILE.DAT")).ok());
  EXPECT_EQ(r.pc().dos().set_current_directory(*r.fs, path_named("\\FILE.DAT")),
            vfs_error::path_not_found);
  EXPECT_EQ(r.pc().dos().current_directory(), path_named("\\POOLRAD"));

  // The root always is one.
  EXPECT_EQ(r.pc().dos().set_current_directory(*r.fs, dos_path{}),
            vfs_error::none);
  EXPECT_TRUE(r.pc().dos().current_directory().is_root());
}

/// AH=47h for drive `dl`, into `data_area`, and the string it left there.
[[nodiscard]] std::string current_directory_text(const rig& r,
                                                 std::uint8_t dl) {
  r.poke(data_area, {0xEE, 0xEE});  // Not a terminator, so one must be put.
  r.program();
  r.regs()[cpu::reg16::ax] = ah(0x47);
  r.regs().set(cpu::reg8::dl, dl);
  r.regs()[cpu::reg16::si] = data_area;
  r.regs()[cpu::sreg::ds] = code_segment;
  r.run();
  std::string text;
  for (std::uint16_t i = 0; i < 64 && r.byte_at(data_area + i) != 0; ++i) {
    text.push_back(static_cast<char>(r.byte_at(data_area + i)));
  }
  return text;
}

TEST(dos_current_directory, ah47_answers_the_root_as_an_empty_string) {
  const rig r;
  EXPECT_EQ(current_directory_text(r, 0), "");
  EXPECT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0100);
  EXPECT_FALSE(r.pc().stopped());
}

TEST(dos_current_directory, ah47_answers_it_without_drive_or_leading_slash) {
  const rig r;
  ASSERT_EQ(r.fs->mkdir(path_named("\\GAMES")), vfs_error::none);
  ASSERT_EQ(r.fs->mkdir(path_named("\\GAMES\\CURSE")), vfs_error::none);
  ASSERT_EQ(
      r.pc().dos().set_current_directory(*r.fs, path_named("\\GAMES\\CURSE")),
      vfs_error::none);
  EXPECT_EQ(current_directory_text(r, 0), "GAMES\\CURSE");
  EXPECT_FALSE(r.carry());
  EXPECT_EQ(current_directory_text(r, 3), "GAMES\\CURSE");  // C, by number.
  EXPECT_FALSE(r.carry());
}

TEST(dos_current_directory, ah47_refuses_a_drive_that_is_not_c) {
  const rig r;
  for (const std::uint8_t dl : std::array<std::uint8_t, 4>{1, 2, 4, 26}) {
    static_cast<void>(current_directory_text(r, dl));
    EXPECT_TRUE(r.carry()) << int{dl};
    EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0F) << int{dl};
  }
}

TEST(dos_current_directory, survives_a_reset_and_is_not_in_the_state) {
  // How the machine was set up, like the program it was told to load: a
  // warm reset keeps it, and the state a checkpoint hashes does not carry
  // it — the recording's preamble does (docs/replay.md).
  const rig r;
  const state_hashes before = hash_state(r.pc());
  ASSERT_EQ(r.fs->mkdir(path_named("\\POOLRAD")), vfs_error::none);
  ASSERT_EQ(r.pc().dos().set_current_directory(*r.fs, path_named("\\POOLRAD")),
            vfs_error::none);
  EXPECT_EQ(hash_state(r.pc()).whole, before.whole);

  r.pc().reset();
  EXPECT_EQ(r.pc().dos().current_directory(), path_named("\\POOLRAD"));
}

TEST(dos_exit, closes_the_files_the_program_left_open) {
  rig r;
  r.write_asciz(path_area, "HELD.DAT");
  r.call(ah(0x3C), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  r.call(ah(0x4C));
  ASSERT_EQ(r.pc().stop().reason, stop_reason::program_exited);
  EXPECT_EQ(r.pc().dos().find(5), nullptr);
  EXPECT_NE(r.pc().dos().find(1), nullptr);  // The standard handles stay.

  // Every one of the backend's slots is free again.
  for (std::size_t i = 0; i < memory_filesystem::max_open_handles; ++i) {
    EXPECT_TRUE(r.fs->open(path_named("\\HELD.DAT"), open_mode::read_only).ok())
        << "slot " << i;
  }
}

// --- Directory searches: AH=1Ah, 4Eh, 4Fh (#553) ------------------------
//
// A synthetic disk, a DTA the test chose, and every answer read back out
// of guest memory where a program would read it.

/// Where these tests point the DTA: past the path and data areas.
constexpr std::uint16_t dta_area = 0x0600;

/// A file of `size` bytes, each the low byte of its offset.
void put_file(const rig& r, std::string_view path, std::size_t size) {
  const vfs_result<file_handle> made = r.fs->create(path_named(path));
  ASSERT_TRUE(made.ok()) << path;
  std::vector<std::uint8_t> bytes(size);
  for (std::size_t i = 0; i < size; ++i) {
    bytes[i] = static_cast<std::uint8_t>(i);
  }
  ASSERT_TRUE(r.fs->write(made.value, bytes).ok());
  ASSERT_EQ(r.fs->close(made.value), vfs_error::none);
}

/// The save directory of a made-up game, and two files beside it.
void search_disk(const rig& r) {
  ASSERT_EQ(r.fs->mkdir(path_named("\\SAVE")), vfs_error::none);
  ASSERT_EQ(r.fs->mkdir(path_named("\\SAVE\\OLD")), vfs_error::none);
  put_file(r, "\\SAVE\\HERO2.SAV", 300);
  put_file(r, "\\SAVE\\HERO1.SAV", 422);
  put_file(r, "\\SAVE\\HERO1.FX", 9);
  put_file(r, "\\SAVE\\NOTES", 70000);
  put_file(r, "\\GAME.OVR", 12);
  put_file(r, "\\START.EXE", 34);
}

/// The ASCIZ name a search left at DTA+1Eh.
[[nodiscard]] std::string found_name(const rig& r) {
  std::string name;
  for (std::uint16_t i = 0; i < 13; ++i) {
    const std::uint8_t c =
        r.byte_at(static_cast<std::uint16_t>(dta_area + 0x1E + i));
    if (c == 0) {
      break;
    }
    name.push_back(static_cast<char>(c));
  }
  return name;
}

[[nodiscard]] std::uint32_t found_size(const rig& r) {
  std::uint32_t size = 0;
  for (std::uint16_t i = 0; i < 4; ++i) {
    size |= std::uint32_t{r.byte_at(
                static_cast<std::uint16_t>(dta_area + 0x1A + i))}
            << (8U * i);
  }
  return size;
}

/// Set the DTA, then FindFirst `spec` with `mask` and FindNext until DOS
/// says there are no more, and answer every name found, in order. The
/// last call's AX must be 12h.
[[nodiscard]] std::vector<std::string> search_all(const rig& r,
                                                  std::string_view spec,
                                                  std::uint16_t mask = 0) {
  r.call(ah(0x1A), 0, 0, dta_area);
  r.write_asciz(path_area, spec);
  r.call(ah(0x4E), 0, mask, path_area);
  std::vector<std::string> names;
  while (!r.carry()) {
    names.push_back(found_name(r));
    r.call(ah(0x4F));
  }
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x12);
  return names;
}

TEST(dos_search, set_dta_points_the_record_where_the_program_asked) {
  const rig r;
  EXPECT_EQ(r.pc().dos().dta(), dos_services::default_dta);
  r.call(ah(0x1A), 0, 0, dta_area, 0x3000);
  EXPECT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.pc().dos().dta(),
            (dos_services::far_address{.segment = 0x3000, .offset = dta_area}));
}

TEST(dos_search, finds_files_in_the_vfs_order) {
  const rig r;
  search_disk(r);
  EXPECT_EQ(search_all(r, "\\SAVE\\*.SAV"),
            (std::vector<std::string>{"HERO1.SAV", "HERO2.SAV"}));
  EXPECT_EQ(search_all(r, "C:\\SAVE\\HERO1.*"),
            (std::vector<std::string>{"HERO1.FX", "HERO1.SAV"}));
  EXPECT_EQ(search_all(r, "\\save\\hero?.sav"),
            (std::vector<std::string>{"HERO1.SAV", "HERO2.SAV"}));
  EXPECT_EQ(search_all(r, "/save/hero?.sav"),
            (std::vector<std::string>{"HERO1.SAV", "HERO2.SAV"}));
}

TEST(dos_search, reports_size_attribute_and_no_timestamp) {
  const rig r;
  search_disk(r);
  r.call(ah(0x1A), 0, 0, dta_area);
  r.write_asciz(path_area, "\\SAVE\\NOTES");
  r.call(ah(0x4E), 0, 0, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(found_name(r), "NOTES");
  EXPECT_EQ(found_size(r), 70000U);  // Both halves of the doubleword.
  EXPECT_EQ(r.byte_at(dta_area + 0x15), 0x00);
  for (std::uint16_t i = 0x16; i < 0x1A; ++i) {
    EXPECT_EQ(r.byte_at(i + dta_area), 0x00) << i;
  }
}

TEST(dos_search, writes_the_record_findnext_resumes_from) {
  const rig r;
  search_disk(r);
  r.call(ah(0x1A), 0, 0, dta_area);
  r.write_asciz(path_area, "\\SAVE\\HERO2.SAV");
  r.call(ah(0x4E), 0, 0x16, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.byte_at(dta_area + 0x00), 3);  // C, one-based.
  std::string pattern;
  for (std::uint16_t i = 1; i <= 11; ++i) {
    pattern.push_back(static_cast<char>(r.byte_at(dta_area + i)));
  }
  EXPECT_EQ(pattern, "HERO2   SAV");
  EXPECT_EQ(r.byte_at(dta_area + 0x0C), 0x16);
  // `.`, `..`, HERO1.FX, HERO1.SAV, HERO2.SAV: the next to look at is 5.
  EXPECT_EQ(r.byte_at(dta_area + 0x0D), 5);
  EXPECT_EQ(r.byte_at(dta_area + 0x0E), 0);
}

TEST(dos_search, the_root_holds_no_dot_entries) {
  const rig r;
  search_disk(r);
  EXPECT_EQ(search_all(r, "\\*.*"),
            (std::vector<std::string>{"GAME.OVR", "START.EXE"}));
  EXPECT_EQ(search_all(r, "\\*.*", 0x10),
            (std::vector<std::string>{"GAME.OVR", "SAVE", "START.EXE"}));
}

TEST(dos_search, a_directory_is_found_only_when_asked_for) {
  const rig r;
  search_disk(r);
  EXPECT_EQ(search_all(r, "\\SAVE\\*"), (std::vector<std::string>{"NOTES"}));
  EXPECT_EQ(search_all(r, "\\SAVE\\*", 0x10),
            (std::vector<std::string>{".", "..", "NOTES", "OLD"}));
  EXPECT_EQ(search_all(r, "\\SAVE\\*.*", 0x10),
            (std::vector<std::string>{".", "..", "HERO1.FX", "HERO1.SAV",
                                      "HERO2.SAV", "NOTES", "OLD"}));
  r.call(ah(0x1A), 0, 0, dta_area);
  r.write_asciz(path_area, "\\SAVE\\OLD");
  r.call(ah(0x4E), 0, 0x10, path_area);
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(r.byte_at(dta_area + 0x15), 0x10);
}

TEST(dos_search, a_volume_label_search_finds_nothing) {
  const rig r;
  search_disk(r);
  EXPECT_TRUE(search_all(r, "\\*.*", 0x08).empty());
}

TEST(dos_search, a_relative_spec_searches_the_current_directory) {
  const rig r;
  search_disk(r);
  ASSERT_EQ(r.pc().dos().set_current_directory(*r.fs, path_named("\\SAVE")),
            vfs_error::none);
  EXPECT_EQ(search_all(r, "*.SAV"),
            (std::vector<std::string>{"HERO1.SAV", "HERO2.SAV"}));
  EXPECT_EQ(search_all(r, "C:HERO2.*"),
            (std::vector<std::string>{"HERO2.SAV"}));
  EXPECT_EQ(search_all(r, "..\\GAME.OVR"),
            (std::vector<std::string>{"GAME.OVR"}));
}

TEST(dos_search, answers_dos_error_codes) {
  const rig r;
  search_disk(r);
  r.call(ah(0x1A), 0, 0, dta_area);

  r.write_asciz(path_area, "\\SAVE\\*.DAT");  // Nothing matches.
  r.call(ah(0x4E), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x12);

  r.write_asciz(path_area, "\\NOWHERE\\*.*");  // No such directory.
  r.call(ah(0x4E), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x03);

  r.write_asciz(path_area, "\\GAME.OVR\\*.*");  // A file, not a directory.
  r.call(ah(0x4E), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x03);

  r.write_asciz(path_area, "A:\\*.*");  // The one drive is C.
  r.call(ah(0x4E), 0, 0, path_area);
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x0F);

  EXPECT_FALSE(r.pc().stopped());
}

TEST(dos_search, findnext_on_a_record_no_search_wrote_runs_out) {
  const rig r;
  search_disk(r);
  r.call(ah(0x1A), 0, 0, dta_area);
  r.poke(dta_area + 0x0F, {0x07, 0x00});  // A directory nothing searched.
  r.call(ah(0x4F));
  EXPECT_TRUE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0x12);
}

TEST(dos_search, two_records_search_two_directories_at_once) {
  const rig r;
  search_disk(r);
  constexpr std::uint16_t second = dta_area + 0x80;

  r.call(ah(0x1A), 0, 0, dta_area);
  r.write_asciz(path_area, "\\SAVE\\*.SAV");
  r.call(ah(0x4E), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  r.call(ah(0x1A), 0, 0, second);
  r.write_asciz(path_area, "\\*.EXE");
  r.call(ah(0x4E), 0, 0, path_area);
  ASSERT_FALSE(r.carry());

  r.call(ah(0x1A), 0, 0, dta_area);
  r.call(ah(0x4F));
  ASSERT_FALSE(r.carry());
  EXPECT_EQ(found_name(r), "HERO2.SAV");
}

TEST(dos_search, the_find_is_reported_by_directory) {
  const rig r;
  search_disk(r);
  r.call(ah(0x1A), 0, 0, dta_area);
  r.write_asciz(path_area, "\\SAVE\\*.DAT");
  r.call(ah(0x4E), 0, 0, path_area);
  const std::vector<file_event> got = events(r);
  ASSERT_EQ(got.size(), 1U);
  EXPECT_EQ(got[0].what, file_action::find);
  EXPECT_EQ(got[0].error, vfs_error::no_more_files);
  EXPECT_EQ(opened_path(r), "\\SAVE");
}

TEST(dos_search, a_full_directory_table_is_a_stop) {
  const rig r;
  r.call(ah(0x1A), 0, 0, dta_area);
  for (std::size_t i = 0; i <= dos_services::max_search_directories; ++i) {
    const std::string dir = "\\D" + std::to_string(i);
    ASSERT_EQ(r.fs->mkdir(path_named(dir)), vfs_error::none);
    r.write_asciz(path_area, dir + "\\*.*");
    r.call(ah(0x4E), 0, 0, path_area);
    if (i < dos_services::max_search_directories) {
      ASSERT_FALSE(r.pc().stopped()) << i;
    }
  }
  EXPECT_TRUE(r.pc().stopped());
  EXPECT_EQ(r.pc().stop().reason, stop_reason::unsupported_request);
}

/// The bytes of the `dos` section, for a test that wants to look.
class dos_section_sink final : public state_sink {
 public:
  void begin(state_section which) override { current_ = which; }
  void bytes(std::span<const std::uint8_t> data) override {
    if (current_ == state_section::dos) {
      kept.insert(kept.end(), data.begin(), data.end());
    }
  }
  std::vector<std::uint8_t> kept;

 private:
  state_section current_{};
};

[[nodiscard]] std::vector<std::uint8_t> dos_section(const machine& box) {
  dos_section_sink sink;
  box.save_state(sink);
  return sink.kept;
}

TEST(dos_search, the_state_moves_only_once_a_program_has_searched) {
  const rig r;
  search_disk(r);
  const std::vector<std::uint8_t> untouched = dos_section(r.pc());

  // The DTA where the load put it, and nothing searched: the bytes every
  // recording before this was hashed over.
  r.call(ah(0x1A), dos_services::default_dta.offset, 0,
         dos_services::default_dta.offset, dos_services::default_dta.segment);
  EXPECT_EQ(dos_section(r.pc()), untouched);

  r.call(ah(0x1A), 0, 0, dta_area);
  const std::vector<std::uint8_t> moved = dos_section(r.pc());
  ASSERT_GT(moved.size(), untouched.size());
  EXPECT_TRUE(std::equal(untouched.begin(), untouched.end(), moved.begin()));

  r.write_asciz(path_area, "\\SAVE\\*.*");
  r.call(ah(0x4E), 0, 0, path_area);
  EXPECT_NE(dos_section(r.pc()), moved);

  // A reset is power-on again.
  r.pc().reset();
  EXPECT_EQ(r.pc().dos().dta(), dos_services::default_dta);
  EXPECT_EQ(r.pc().dos().searched_directory(0), nullptr);
}

// --- Free space: AH=36h ----------------------------------------------------

TEST(dos_free_space, ah36_states_the_drive_and_counts_what_is_on_it) {
  const rig r;
  r.call(ah(0x36), 0, 0, 0x0003);  // DL=3: C.
  EXPECT_FALSE(r.pc().stopped());
  EXPECT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 8U);     // sectors per cluster
  EXPECT_EQ(r.regs()[cpu::reg16::bx], 8192U);  // free clusters: all of them
  EXPECT_EQ(r.regs()[cpu::reg16::cx], 512U);   // bytes per sector
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 8192U);  // clusters in all

  // A file takes whole clusters, in any directory: 1 + 2 + 1.
  ASSERT_EQ(r.fs->mkdir(path_named("\\SAVE")), vfs_error::none);
  put_file(r, "\\GAME.DAT", 1);
  put_file(r, "\\SAVE\\SLOT.DAT", 4097);
  put_file(r, "\\SAVE\\HERO.SAV", 4096);
  put_file(r, "\\SAVE\\EMPTY", 0);
  r.call(ah(0x36), 0, 0, 0x0000);  // DL=0: the current drive.
  EXPECT_FALSE(r.carry());
  EXPECT_EQ(r.regs()[cpu::reg16::bx], 8192U - 4U);
  EXPECT_EQ(r.regs()[cpu::reg16::dx], 8192U);
}

TEST(dos_free_space, ah36_answers_ffff_for_a_drive_that_is_not_there) {
  const rig r;
  r.call(ah(0x36), 0x1234, 0, 0x0001);  // DL=1: A.
  EXPECT_FALSE(r.pc().stopped());
  EXPECT_EQ(r.regs()[cpu::reg16::ax], 0xFFFFU);
  EXPECT_EQ(r.regs()[cpu::reg16::bx], 0x1234U) << "nothing else is answered";
}

}  // namespace
}  // namespace amberfolio::machine
