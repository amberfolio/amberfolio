// SPDX-License-Identifier: AGPL-3.0-only
//
// Programs that start programs (process.h): a batch file's lines, EXEC and
// what a parent gets back, a program that stays, the memory blocks, and
// the seam engine being told when the program its points are in is there.
//
// The programs are .COM files written here byte by byte.

#include "amberfolio/machine/process.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/dos.h"
#include "amberfolio/machine/fingerprint.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_vfs.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/state.h"
#include "gtest/gtest.h"
#include "machine/test_device.h"

namespace amberfolio::machine {
namespace {

using bytes = std::vector<std::uint8_t>;

[[nodiscard]] bytes operator+(bytes a, const bytes& b) {
  a.insert(a.end(), b.begin(), b.end());
  return a;
}

[[nodiscard]] bytes text(std::string_view what) {
  return {what.begin(), what.end()};
}

// --- Pieces of a .COM program ---------------------------------------------

/// Print one character.
[[nodiscard]] bytes say(char c) {
  return {0xB2, static_cast<std::uint8_t>(c), 0xB4, 0x02, 0xCD, 0x21};
}

/// Print AL as one hexadecimal digit's character, for a digit below ten.
[[nodiscard]] bytes say_al_digit() {
  return {0x04, '0', 0x88, 0xC2, 0xB4, 0x02, 0xCD, 0x21};
}

[[nodiscard]] bytes leave(std::uint8_t code) {
  return {0xB8, code, 0x4C, 0xCD, 0x21};
}

/// MOV r16, imm16, by its opcode.
[[nodiscard]] bytes load(std::uint8_t opcode, std::uint16_t value) {
  return {opcode, static_cast<std::uint8_t>(value),
          static_cast<std::uint8_t>(value >> 8U)};
}
constexpr std::uint8_t mov_ax = 0xB8;
constexpr std::uint8_t mov_bx = 0xBB;
constexpr std::uint8_t mov_dx = 0xBA;

/// Counts what a section writes.
class counting_sink final : public state_sink {
 public:
  void begin(state_section /*which*/) override {}
  void bytes(std::span<const std::uint8_t> data) override {
    size += data.size();
  }
  std::size_t size{};
};

struct rig {
  rig()
      : fs(std::make_unique<memory_filesystem>()),
        box(std::make_unique<machine>(memory_layout::pc, &log)) {
    box->set_filesystem(*fs);
    install_dos_services(box->services());
  }

  [[nodiscard]] static dos_path path_of(std::string_view name) {
    const vfs_result<dos_path> where =
        canonicalize(dos_path{}, std::span<const char>(name));
    EXPECT_TRUE(where.ok()) << name;
    return where.value;
  }

  void put(std::string_view name, const bytes& contents) const {
    const vfs_result<file_handle> handle = fs->create(path_of(name));
    ASSERT_TRUE(handle.ok()) << name;
    ASSERT_TRUE(fs->write(handle.value, contents).ok());
    ASSERT_EQ(fs->close(handle.value), vfs_error::none);
  }

  void start(std::string_view batch, std::string_view tail = {}) const {
    ASSERT_EQ(box->processes().start_batch(*box, path_of(batch),
                                           std::span<const char>(tail)),
              loader_error::none);
  }

  void run(unsigned cap = 100000) const {
    for (unsigned i = 0; i < cap && !box->stopped(); ++i) {
      box->step();
    }
    ASSERT_TRUE(box->stopped());
  }

  [[nodiscard]] std::string printed() const {
    std::string out;
    std::array<std::uint8_t, 64> part{};
    for (;;) {
      const std::size_t got = box->console().read(part);
      out.append(part.begin(), part.begin() + static_cast<std::ptrdiff_t>(got));
      if (got < part.size()) {
        return out;
      }
    }
  }

  test::recording_diagnostics log;
  std::unique_ptr<memory_filesystem> fs;
  std::unique_ptr<machine> box;
};

/// A program that runs CHILD.COM with `tail` and says what it came back
/// with, having put a number where the child would have to disturb it.
[[nodiscard]] bytes parent_of_child(std::string_view tail) {
  constexpr std::uint16_t name_at = 0x200;
  constexpr std::uint16_t tail_at = 0x210;
  constexpr std::uint16_t block_at = 0x240;
  bytes code = load(mov_bx, 0x1000) + bytes{0xB4, 0x4A, 0xCD, 0x21};
  // The parameter block's segments are this program's own.
  code = code + bytes{0x8C, 0x0E, 0x44, 0x02};  // mov [244], cs
  code = code + load(0xBD, 0x0007);             // mov bp, 7
  code = code + load(mov_dx, name_at) + load(mov_bx, block_at);
  code = code + load(mov_ax, 0x4B00) + bytes{0xCD, 0x21};
  code = code + bytes{0x72, 0x18};                   // jc: say '!' below
  code = code + bytes{0x89, 0xE8} + say_al_digit();  // bp is still 7
  code = code + bytes{0xB4, 0x4D, 0xCD, 0x21} + say_al_digit();
  code = code + leave(3);
  code.resize(0x100, 0x90);
  bytes out = code + text("CHILD.COM");
  out.resize(tail_at - 0x100, 0);
  out.push_back(static_cast<std::uint8_t>(tail.size()));
  out = out + text(tail) + bytes{0x0D};
  out.resize(block_at - 0x100, 0);
  out = out + bytes{0x00,
                    0x00,
                    static_cast<std::uint8_t>(tail_at),
                    static_cast<std::uint8_t>(tail_at >> 8U),
                    0x00,
                    0x00,
                    0x00,
                    0x00,
                    0x00,
                    0x00,
                    0x00,
                    0x00,
                    0x00,
                    0x00};
  return out;
}

// --- The batch file --------------------------------------------------------

TEST(Processes, ABatchFileRunsItsProgramsInOrderAndEndsWithTheLastsCode) {
  rig r;
  r.put("ONE.COM", say('1') + leave(1));
  r.put("TWO.COM", say('2') + leave(5));
  r.put("GO.BAT", text("@echo off\r\none\r\nREM nothing\r\n\r\ntwo\r\n"));
  r.start("GO.BAT");
  EXPECT_TRUE(r.box->processes().active());
  r.run();
  EXPECT_EQ(r.printed(), "12");
  EXPECT_EQ(r.box->stop().reason, stop_reason::program_exited);
  EXPECT_EQ(r.box->stop().exit_code, 5);
}

TEST(Processes, ALineIsSkippedWhenTheFileItAsksForIsNotThere) {
  rig r;
  r.put("ONE.COM", say('1') + leave(0));
  r.put("GO.BAT", text("if exist gone.com one\r\nif exist one.com one\r\n"
                       "if not exist gone.com one"));
  r.start("GO.BAT");
  r.run();
  EXPECT_EQ(r.printed(), "11");
}

TEST(Processes, ABatchFilesArgumentsReachTheProgramItNames) {
  rig r;
  // Print the third character of the command tail: a space, then `%2`.
  r.put("ONE.COM",
        bytes{0x8A, 0x16, 0x82, 0x00, 0xB4, 0x02, 0xCD, 0x21} + leave(0));
  r.put("GO.BAT", text("one %2\r\n"));
  r.start("GO.BAT", " A B");
  r.run();
  EXPECT_EQ(r.printed(), "B");
}

TEST(Processes, ANameThatIsNoProgramIsSaidAndTheFileGoesOn) {
  rig r;
  r.put("ONE.COM", say('1') + leave(0));
  r.put("GO.BAT", text("nothing\r\none\r\n"));
  r.start("GO.BAT");
  r.run();
  EXPECT_NE(r.printed().find("Bad command"), std::string::npos);
  EXPECT_EQ(r.box->stop().reason, stop_reason::program_exited);
}

TEST(Processes, ExitEndsTheFileAndNothingAfterItRuns) {
  rig r;
  r.put("ONE.COM", say('1') + leave(5));
  r.put("TWO.COM", say('2') + leave(0));
  r.put("GO.BAT", text("one\r\nif exist gone.com exit\r\n"
                       "if exist one.com exit\r\ntwo\r\n"));
  r.start("GO.BAT");
  r.run();
  EXPECT_EQ(r.printed(), "1") << "no message, and no second program";
  EXPECT_EQ(r.box->stop().reason, stop_reason::program_exited);
  EXPECT_EQ(r.box->stop().exit_code, 5) << "the last program's own";
}

TEST(Processes, TheMachineSaysWhatItIsToARunThatAsks) {
  rig r;
  // INT 11h, then the low byte's fifth bit as a digit.
  r.put("ONE.COM", bytes{0xCD, 0x11, 0xB1, 0x05, 0xD2, 0xE8, 0x24, 0x01} +
                       say_al_digit() + leave(0));
  r.put("GO.BAT", text("one\r\n"));
  r.start("GO.BAT");
  r.run();
  EXPECT_EQ(r.printed(), "1") << "eighty columns, in colour";
}

// --- EXEC -------------------------------------------------------------------

TEST(Processes, AParentGetsItsRegistersAndItsChildsCodeBack) {
  rig r;
  // The child prints the first character of its tail and spoils BP.
  r.put("CHILD.COM", bytes{0xBD, 0x05, 0x00, 0x8A, 0x16, 0x81, 0x00, 0xB4, 0x02,
                           0xCD, 0x21} +
                         leave(4));
  r.put("PARENT.COM", parent_of_child("Z"));
  r.put("GO.BAT", text("parent\r\n"));
  r.start("GO.BAT");
  r.run();
  EXPECT_EQ(r.printed(), "Z74");
  EXPECT_EQ(r.box->stop().exit_code, 3);
}

TEST(Processes, AFileAProgramLeftOpenIsClosedWhenItEnds) {
  rig r;
  // Open DATA and leave without closing it; on a carry, say so. The name
  // is past the code, which is why the code's length is wanted first.
  const auto opens = [](std::uint16_t name_at) {
    return load(mov_dx, name_at) +
           bytes{0xB8, 0x00, 0x3D, 0xCD, 0x21, 0x72, 0x05} + leave(0) +
           say('!') + leave(1);
  };
  const auto name_at = static_cast<std::uint16_t>(0x100 + opens(0).size());
  r.put("ONE.COM", opens(name_at) + text("DATA") + bytes{0});
  r.put("DATA", text("x"));
  // More runs than there are handles.
  std::string lines;
  for (int i = 0; i < 40; ++i) {
    lines += "one\r\n";
  }
  r.put("GO.BAT", text(lines));
  r.start("GO.BAT");
  r.run();
  EXPECT_EQ(r.printed(), "");
  EXPECT_EQ(r.box->stop().exit_code, 0);
}

/// A program that gives back what it does not need, does `before`, runs
/// CHILD.COM, does `after` and leaves. `name_at` is where DATA's name is.
constexpr std::uint16_t data_name_at = 0x220;
[[nodiscard]] bytes runs_child(const bytes& before, const bytes& after) {
  constexpr std::uint16_t name_at = 0x200;
  constexpr std::uint16_t tail_at = 0x210;
  constexpr std::uint16_t block_at = 0x240;
  bytes out = load(mov_bx, 0x1000) + bytes{0xB4, 0x4A, 0xCD, 0x21};
  out = out + bytes{0x8C, 0x0E, 0x44, 0x02};  // mov [244], cs
  out = out + before + load(mov_dx, name_at) + load(mov_bx, block_at) +
        load(mov_ax, 0x4B00) + bytes{0xCD, 0x21} + after + leave(0);
  EXPECT_LE(out.size(), name_at - 0x100U);
  out.resize(name_at - 0x100, 0x90);
  out = out + text("CHILD.COM");
  out.resize(tail_at - 0x100, 0);
  out = out + bytes{0x00, 0x0D};
  out.resize(data_name_at - 0x100, 0);
  out = out + text("DATA");
  out.resize(block_at - 0x100, 0);
  out = out + bytes{0x00, 0x00, static_cast<std::uint8_t>(tail_at),
                    static_cast<std::uint8_t>(tail_at >> 8U)};
  out.resize(0x280, 0);
  return out;
}

/// Read a byte through handle 5 and write it through handle 1.
[[nodiscard]] bytes copy_a_byte() {
  constexpr std::uint8_t mov_cx = 0xB9;
  constexpr std::uint16_t buffer = 0x300;
  return load(mov_dx, buffer) + load(mov_cx, 1) + load(mov_bx, 5) +
         bytes{0xB4, 0x3F, 0xCD, 0x21} + load(mov_bx, 1) +
         bytes{0xB4, 0x40, 0xCD, 0x21};
}

[[nodiscard]] bytes close_handle(std::uint16_t handle) {
  return load(mov_bx, handle) + bytes{0xB4, 0x3E, 0xCD, 0x21};
}

TEST(Processes, WhatAChildClosesStaysOpenForItsParent) {
  rig r;
  // The child reads on from where its parent was, then closes the file
  // and the screen, both of which it was handed.
  r.put("CHILD.COM",
        copy_a_byte() + close_handle(5) + close_handle(1) + leave(0));
  const bytes open =
      load(mov_dx, data_name_at) + bytes{0xB8, 0x00, 0x3D, 0xCD, 0x21};
  r.put("PARENT.COM", runs_child(open + copy_a_byte(), copy_a_byte()));
  r.put("DATA", text("abc"));
  r.put("GO.BAT", text("parent\r\n"));
  r.start("GO.BAT");
  r.run();
  EXPECT_EQ(r.printed(), "abc");
}

TEST(Processes, AWaitingProgramsOpenFileIsInTheState) {
  // Two runs the same but for a file the waiting parent holds open.
  const auto state_in_child = [](bool holds) {
    rig r;
    r.put("CHILD.COM", close_handle(5) + say('C') + leave(0));
    bytes open =
        load(mov_dx, data_name_at) + bytes{0xB8, 0x00, 0x3D, 0xCD, 0x21};
    if (!holds) {
      open = open + close_handle(5);
    }
    // The same length of program, and AX the same at the child's start.
    r.put("PARENT.COM", runs_child(open, {}));
    r.put("DATA", text("abc"));
    r.put("GO.BAT", text("parent\r\n"));
    r.start("GO.BAT");
    for (unsigned i = 0; i < 100000 && !r.box->stopped(); ++i) {
      r.box->step();
      if (r.box->console().pending() != 0) {
        break;
      }
    }
    counting_sink out;
    r.box->dos().save_run_state(out, r.fs.get());
    return out.size;
  };
  EXPECT_GT(state_in_child(true), 0U);
  EXPECT_EQ(state_in_child(false), 0U);
}

TEST(Processes, AProgramThatStaysAnswersItsInterruptInTheNext) {
  rig r;
  // Point INT 60h at offset 0x120, which prints, and stay by INT 27h.
  bytes stay = load(mov_dx, 0x0120) + bytes{0xB8, 0x60, 0x25, 0xCD, 0x21};
  stay = stay + load(mov_dx, 0x0140) + bytes{0xCD, 0x27};
  stay.resize(0x20, 0x90);
  stay = stay + say('T') + bytes{0xCF};
  r.put("STAY.COM", stay);
  r.put("ASK.COM", bytes{0xCD, 0x60} + say('A') + leave(0));
  r.put("GO.BAT", text("stay\r\nask\r\nask\r\n"));
  r.start("GO.BAT");
  r.run();
  EXPECT_EQ(r.printed(), "TATA");
}

// --- Memory blocks ----------------------------------------------------------

TEST(Processes, FreedBlocksJoinAndALargerOneFitsWhereTwoWere) {
  rig r;
  r.put("ONE.COM", leave(0));
  r.put("GO.BAT", text("one\r\n"));
  r.start("GO.BAT");
  machine& box = *r.box;
  const std::uint16_t me = box.processes().current();
  ASSERT_TRUE(process_table::resize(box, me, 0x1000).ok());

  const memory_grant a = process_table::allocate(box, me, 0x100);
  const memory_grant b = process_table::allocate(box, me, 0x100);
  const memory_grant c = process_table::allocate(box, me, 0x100);
  ASSERT_TRUE(a.ok() && b.ok() && c.ok());
  EXPECT_EQ(b.segment, a.segment + 0x101) << "a header is a paragraph";

  EXPECT_EQ(process_table::release(box, a.segment), 0);
  EXPECT_EQ(process_table::release(box, b.segment), 0);
  const memory_grant joined = process_table::allocate(box, me, 0x201);
  ASSERT_TRUE(joined.ok());
  EXPECT_EQ(joined.segment, a.segment);

  EXPECT_EQ(process_table::release(box, 0x1234), invalid_memory_block_code);
}

TEST(Processes, AskingForEverythingAnswersHowMuchThereIs) {
  rig r;
  r.put("ONE.COM", leave(0));
  r.put("GO.BAT", text("one\r\n"));
  r.start("GO.BAT");
  machine& box = *r.box;
  const std::uint16_t me = box.processes().current();
  ASSERT_TRUE(process_table::resize(box, me, 0x1000).ok());
  const memory_grant all = process_table::allocate(box, me, 0xFFFF);
  EXPECT_EQ(all.error, insufficient_memory_code);
  ASSERT_GT(all.largest, 0x4000);
  const memory_grant rest = process_table::allocate(box, me, all.largest);
  ASSERT_TRUE(rest.ok());
  EXPECT_EQ(process_table::allocate(box, me, 1).error,
            insufficient_memory_code);
  EXPECT_LE(rest.segment + all.largest, 0xA000);
}

/// Spoil the running program's own memory block: `type`, and all the
/// paragraphs there could be.
[[nodiscard]] bytes spoil_my_block(char type) {
  return bytes{0x8C, 0xC8, 0x48, 0x8E, 0xC0} +  // ax = cs - 1; es = ax
         bytes{0x26, 0xC6, 0x06, 0x00, 0x00, static_cast<std::uint8_t>(type)} +
         bytes{0x26, 0xC7, 0x06, 0x03, 0x00, 0xFF, 0xFF};
}

TEST(Processes, ASpoiledChainOfBlocksIsAnErrorAndNotAWalkWithoutAnEnd) {
  for (const char type : {'M', 'Z'}) {
    rig r;
    r.put("CHILD.COM", say('C') + leave(0));
    // EXEC cannot place the child, and the end of the program that did it
    // comes to an end too.
    r.put("PARENT.COM", runs_child(spoil_my_block(type), say_al_digit()));
    r.put("GO.BAT", text("parent\r\n"));
    r.start("GO.BAT");
    r.run();
    EXPECT_EQ(r.printed(), "7") << type;
  }
}

// --- Names out of a command line --------------------------------------------

TEST(Processes, ANameWithNoEndIsTakenToEndWithTheSegment) {
  rig r;
  // Fill a segment of its own with a letter and parse it.
  const bytes fill{0xB8, 0x00, 0x50, 0x8E, 0xC0, 0x8E, 0xD8, 0x31, 0xFF, 0xB9,
                   0xFF, 0xFF, 0xB0, 'A',  0xF3, 0xAA, 0xAA, 0x31, 0xF6};
  const bytes parse{0x0E, 0x07, 0xBF, 0x00, 0x04, 0xB8, 0x00, 0x29, 0xCD, 0x21};
  r.put("ONE.COM", fill + parse + say('.') + leave(0));
  r.put("GO.BAT", text("one\r\n"));
  r.start("GO.BAT");
  r.run(1000000);
  EXPECT_EQ(r.printed(), ".");
}

// --- The current directory --------------------------------------------------

TEST(Processes, ADirectoryAProgramChangedIsStateAndAResetPutsItBack) {
  rig r;
  ASSERT_EQ(r.fs->mkdir(rig::path_of("HOME")), vfs_error::none);
  ASSERT_EQ(r.fs->mkdir(rig::path_of("AWAY")), vfs_error::none);
  dos_services& dos = r.box->dos();
  ASSERT_EQ(dos.set_current_directory(*r.fs, rig::path_of("HOME")),
            vfs_error::none);
  const state_hashes before = hash_state(*r.box);
  ASSERT_EQ(dos.change_directory(*r.fs, rig::path_of("AWAY")), vfs_error::none);
  EXPECT_NE(hash_state(*r.box).whole, before.whole);
  EXPECT_EQ(dos.current_directory(), rig::path_of("AWAY"));

  r.box->reset();
  EXPECT_EQ(dos.current_directory(), rig::path_of("HOME"));
}

// --- A run that is one program ----------------------------------------------

TEST(Processes, AProgramStartedByItselfHasNoneOfThis) {
  rig r;
  r.put("ONE.COM", leave(0));
  EXPECT_FALSE(r.box->processes().active());
  counting_sink out;
  r.box->processes().save_state(out);
  EXPECT_EQ(out.size, 0u) << "its state is what it was";
}

TEST(Processes, AProgramStartedByItselfIsRefusedTheEquipmentWord) {
  rig r;
  const std::uint32_t at = 0x20000;
  r.box->memory().ram()[at] = 0xCD;
  r.box->memory().ram()[at + 1] = 0x11;
  cpu::registers& regs = r.box->processor().regs();
  regs[cpu::sreg::cs] = 0x2000;
  regs[cpu::sreg::ss] = 0x2000;
  regs[cpu::reg16::sp] = 0x1000;
  regs.ip = 0;
  r.run(100);
  EXPECT_EQ(r.box->stop().reason, stop_reason::unimplemented_service);
}

// --- The seams ---------------------------------------------------------------

TEST(Processes, TheEngineKnowsWhenItsProgramIsInMemory) {
  rig r;
  r.put("CHILD.COM", say('C') + leave(0));
  r.put("PARENT.COM", parent_of_child(""));
  r.put("GO.BAT", text("parent\r\n"));
  const vfs_result<sha256_digest> child =
      fingerprint_file(*r.fs, rig::path_of("CHILD.COM"));
  ASSERT_TRUE(child.ok());
  r.box->seams().expected(child.value);
  r.start("GO.BAT");

  const seam_engine& seams = r.box->seams();
  EXPECT_TRUE(seams.have_program());
  EXPECT_FALSE(seams.image_resident()) << "its parent is what is running";
  bool was_there = false;
  for (unsigned i = 0; i < 1000 && !r.box->stopped(); ++i) {
    r.box->step();
    if (seams.image_resident()) {
      was_there = true;
      EXPECT_EQ(seams.image_segment(), r.box->processes().current() + 0x10)
          << "past its prefix";
    }
  }
  EXPECT_TRUE(r.box->stopped());
  EXPECT_TRUE(was_there);
  EXPECT_FALSE(seams.image_resident()) << "and gone when it ended";
  EXPECT_TRUE(seams.have_program());
}

TEST(Processes, TheRunEndsWithTheNamedProgramsCodeAndNotATidyingOnes) {
  // A batch file that takes its sound driver out of memory last (#712).
  for (const std::uint8_t code : {std::uint8_t{0}, std::uint8_t{9}}) {
    rig r;
    r.put("GAME.COM", say('G') + leave(code));
    r.put("TIDY.COM", say('T') + leave(0x6B));
    r.put("GO.BAT", text("tidy\r\ngame\r\ntidy\r\n"));
    const vfs_result<sha256_digest> game =
        fingerprint_file(*r.fs, rig::path_of("GAME.COM"));
    ASSERT_TRUE(game.ok());
    r.box->seams().expected(game.value);
    r.start("GO.BAT");
    r.run();
    EXPECT_EQ(r.printed(), "TGT");
    EXPECT_EQ(r.box->stop().reason, stop_reason::program_exited);
    EXPECT_EQ(r.box->stop().exit_code, code);
    EXPECT_EQ(r.box->dos().exit_code(), code);
  }
}

TEST(Processes, ARunThatNeverReachesTheNamedProgramEndsWithTheLastsCode) {
  rig r;
  r.put("GAME.COM", say('G') + leave(0));
  r.put("SETUP.COM", say('S') + leave(2));
  r.put("GO.BAT", text("setup\r\nif exist setup.com exit\r\ngame\r\n"));
  const vfs_result<sha256_digest> game =
      fingerprint_file(*r.fs, rig::path_of("GAME.COM"));
  ASSERT_TRUE(game.ok());
  r.box->seams().expected(game.value);
  r.start("GO.BAT");
  r.run();
  EXPECT_EQ(r.printed(), "S");
  EXPECT_EQ(r.box->stop().exit_code, 2);
}

}  // namespace
}  // namespace amberfolio::machine
