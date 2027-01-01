// SPDX-License-Identifier: AGPL-3.0-only
//
// Programs that start programs (docs/machine.md §8).
//
// The first three games are one program each, and loader.h gives that
// program the whole machine. Pools of Darkness is a batch file: it runs a
// configuration program, leaves a sound driver resident, and hands over to
// a control program that EXECs an animation player and the game in turn.
// This is the part of DOS that takes: memory blocks, environments, program
// segment prefixes with parents, EXEC, terminate-and-stay-resident, exit
// codes, and the few lines of command interpreter a `START.BAT` needs.
//
// **Only a run started from a batch file uses any of it.** `active()` is
// false in a run `load_program()` started, every service here is then as
// unimplemented as it was, and `save_state()` writes nothing.
//
// The memory blocks are the real thing: DOS memory control blocks, in the
// machine's own RAM, from `resident_floor_segment` up. What is kept beside
// them is what DOS keeps in its own data: who is running, what each parent
// was doing, and where in the batch file the interpreter is.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/vfs.h"
#include "amberfolio/sha256.h"

namespace amberfolio::machine {

class machine;
class state_sink;

/// DOS's answers for the memory and process calls (INT 21h's AX).
inline constexpr std::uint16_t memory_blocks_destroyed_code = 0x07;
inline constexpr std::uint16_t insufficient_memory_code = 0x08;
inline constexpr std::uint16_t invalid_memory_block_code = 0x09;
inline constexpr std::uint16_t invalid_format_code = 0x0B;

/// How a program ended, as INT 21h AH=4Dh says it in AH.
enum class exit_kind : std::uint8_t {
  normal = 0,
  control_break = 1,
  critical_error = 2,
  resident = 3,
};

/// What an allocation or a resize answered.
struct memory_grant {
  /// Zero, or a DOS error code.
  std::uint16_t error{};
  /// The block's first paragraph, when it worked.
  std::uint16_t segment{};
  /// The largest block there was, when it did not.
  std::uint16_t largest{};

  [[nodiscard]] constexpr bool ok() const noexcept { return error == 0; }
};

/// What EXEC is given (INT 21h AX=4B00h).
struct exec_request {
  dos_path program{};
  /// The command tail as it goes to PSP:80h, without its count or its
  /// carriage return.
  std::span<const char> tail{};
  /// The environment to copy; zero for the caller's own.
  std::uint16_t environment{};
  /// The two file control blocks, sixteen bytes each, or empty.
  std::span<const std::uint8_t> first_fcb{};
  std::span<const std::uint8_t> second_fcb{};
};

/// The programs of a run that has more than one.
class process_table {
 public:
  /// Programs waiting on a program they started. The deepest the game
  /// goes is two: its control program, and what that runs.
  static constexpr std::size_t max_depth = 6;

  /// The longest line of a batch file. COMMAND.COM's own limit.
  static constexpr std::size_t max_line = 128;

  /// Nothing running.
  static constexpr std::uint16_t no_process = 0;

  /// Whether this run was started from a batch file.
  [[nodiscard]] bool active() const noexcept { return active_; }

  /// The PSP of the program running now.
  [[nodiscard]] std::uint16_t current() const noexcept { return current_; }

  /// The command interpreter's own PSP: the parent of every program the
  /// batch file names.
  [[nodiscard]] std::uint16_t shell() const noexcept { return shell_; }

  void reset() noexcept;

  /// Start running `batch`, as COMMAND.COM would: up to the first program
  /// in it, which is loaded and about to execute when this returns.
  loader_error start_batch(machine& box, const dos_path& batch,
                           std::span<const char> tail);

  /// Load a program as a child of the one running and switch to it. On an
  /// error nothing has been switched, and the answer is the DOS code.
  std::uint16_t exec(machine& box, const exec_request& what);

  /// The program running now has ended. Its memory and its files go, its
  /// parent carries on from its EXEC, and when the parent is the command
  /// interpreter the batch file's next line runs. `keep` is the size in
  /// paragraphs of a program staying resident.
  void exit(machine& box, std::uint8_t code, exit_kind kind,
            std::uint16_t keep = 0);

  /// INT 21h AH=4Dh: the last child's exit code and how it ended, once.
  [[nodiscard]] std::uint16_t take_exit_status() noexcept;

  // --- Memory blocks ----------------------------------------------------

  [[nodiscard]] static memory_grant allocate(machine& box, std::uint16_t owner,
                                             std::uint16_t paragraphs);
  [[nodiscard]] static memory_grant resize(machine& box, std::uint16_t segment,
                                           std::uint16_t paragraphs);
  [[nodiscard]] static std::uint16_t release(machine& box,
                                             std::uint16_t segment);

  void save_state(state_sink& out) const;

 private:
  /// A parent, stopped inside its EXEC.
  struct waiting_parent {
    std::uint16_t psp{};
    cpu::registers regs{};
  };

  /// Run the batch file on from where it is, to its next program or to
  /// its end, which ends the run.
  loader_error run_batch(machine& box);

  /// What a line of the batch file came to.
  enum class line_outcome : std::uint8_t {
    next,     ///< nothing to wait for: the next line, or `why` says why not
    started,  ///< a program is running
    ended,    ///< EXIT: no line after it is read
  };

  /// One line of it, already expanded.
  line_outcome run_line(machine& box, std::span<const char> line,
                        loader_error& why);

  [[nodiscard]] bool read_line(machine& box, std::array<char, max_line>& line,
                               std::size_t& length);

  bool active_{};
  std::uint16_t shell_{no_process};
  std::uint16_t current_{no_process};
  std::uint16_t shell_environment_{};

  std::array<waiting_parent, max_depth> parents_{};
  std::size_t depth_{};

  std::uint16_t exit_status_{};
  std::uint8_t last_code_{};
  /// How the program the host named last ended, once it has: what the run
  /// ends with, whatever the batch file tidies up with after it (#712).
  std::uint8_t named_code_{};
  bool named_ended_{};

  dos_path batch_{};
  std::uint32_t batch_at_{};
  std::array<char, psp::command_tail_max_length> tail_{};
  std::size_t tail_length_{};
};

}  // namespace amberfolio::machine
