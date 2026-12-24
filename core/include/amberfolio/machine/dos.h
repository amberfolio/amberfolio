// SPDX-License-Identifier: AGPL-3.0-only
//
// The INT 21h subset (M2-D7, #52): PLAN.md §3's DOS surface, exactly and
// only — file open/create/read/write/seek/close/unlink/mkdir, directory
// search, date/time, console output, exit — as native handlers on the M2-F3
// callout (service_floor.h) over the M2-D5 filesystem (vfs.h).
//
// This file is composition, not new machinery: the mechanism that lets a
// native function answer an interrupt is service_floor.h's, the
// filesystem semantics and error codes are vfs.h's, the console byte sink
// and the wall clock are platform.h's. What is new here is the DOS
// handle table and the AH dispatch that ties them together.
//
//
// Where the state lives
// ----------------------
//
// A `service_handler` is a plain function pointer — `void(*)(service_floor&,
// std::uint8_t)`, nothing captured, nothing allocated (service_floor.h) —
// so the handle table cannot live in a closure. It lives on `machine`
// instead, as `dos_services`, reached from a handler body through
// `floor.box().dos()` exactly the way the timer handler reaches the BDA
// through `floor.box().processor()`. That makes `dos_services` a sibling
// of `console_output`/`wall_clock`/`input_queue`: state the machine owns
// for the whole of a run, present whether or not a program ever calls
// INT 21h, for the same reason those are.
//
// `install_dos_services()` is a separate call, not something the machine
// constructor makes — machine.h's own top comment says why: "INT 21h is
// M2-D7... a handler installed into the floor rather than a change to
// [machine.h]." A caller (a test today; M3's boot sequence later) calls
// it once the machine has a filesystem attached.
//
// The filesystem itself is `machine::vfs()` — a host- or test-attached
// pointer, nullable, the same shape `machine`'s `diagnostics*` already
// is. platform.h reserved the VFS as "the fifth thing" the platform
// interface lists and left where the pointer lives to whoever needed it
// first (M2-D6 the loader, or M2-D7 here); this is that decision, made
// once so the loader does not have to make a second one.
//
//
// The handle table
// -----------------
//
// DOS's own per-program table of small integers, distinct from
// `vfs.h`'s `file_handle` (a backend's own bookkeeping) and from
// `memory_filesystem::max_open_handles` (that backend's concurrency
// bound) — see vfs.h's top comment for why those two are deliberately
// not this one. Twenty slots, the classic DOS `CONFIG.SYS FILES=`
// default (`memory_vfs.h` cites the same fact for its own, lower-level
// bound), pre-loaded with the five standard handles DOS boots with:
//
//   * **0, 3, 4** (STDIN, STDAUX, STDPRN) are the **documented sink**
//     the issue's scope calls for. Nothing backs any of them in M2 — no
//     keyboard service (#53), no serial or parallel device — so a write
//     reports every byte accepted and drops them, and a read answers
//     zero bytes, the same "nothing here" answer end-of-file already
//     gives. That is the honest M2 answer (PLAN.md §3's "log, don't
//     fake" applied to a device that plain does not exist yet), not a
//     guess at what #53 or a printer device will eventually do.
//   * **1, 2** (STDOUT, STDERR) are the **console sink**: a write goes
//     to `console_output`. There is no console input path at all (no
//     byte stream exists for it — platform.h's console section is
//     output only), so a read from either answers zero bytes exactly
//     like the documented sink does.
//
// Because 0-4 are always open, the first `create()`/`open()` a program
// makes allocates slot 5 — "exactly as programs written against DOS
// expect," the issue's own words, and worth stating because it is a
// program-observable fact, not an implementation detail: code of the
// era hard-codes handle 5 for its first data file often enough that
// getting this wrong would be a silent compatibility bug.
//
//
// The size-0 write and why it needed a new VFS primitive
// ---------------------------------------------------------
//
// DOS's own convention: AH=40h with CX=0000h writes nothing and instead
// sets the file's length to the handle's current position — shrinking it
// if the position is behind the old end, extending it with zero fill if
// the position is ahead (documented DOS behaviour, e.g. Ralf Brown's
// Interrupt List at AH=40h; a fact about the API, not an artifact).
// `filesystem::write()` cannot produce a shrink — every path through it
// only grows `length` — so this is the one place #52 widens vfs.h's
// interface rather than only composing over it: `filesystem::truncate()`
// is the missing primitive, implemented in `memory_vfs.cpp` by the same
// gap-fill rule `write()` already documents for a seek past the old end
// of file.
//
//
// Access-mode and origin validation that VFS never sees
// ---------------------------------------------------------
//
// AH=3Dh's AL and AH=42h's AL are validated here, before anything reaches
// `filesystem`: an access mode outside 0-2 or a seek origin outside 0-2
// is not a filesystem condition at all (canonicalize()'d nothing, opened
// nothing), so it is reported with DOS's own raw error numbers
// (`invalid_function_code`, `invalid_access_code` below) rather than
// forced through `vfs_error`, which has no entries for either — inventing
// one to reuse `dos_error_code()` would be pretending a VFS-level cause
// for a DOS-level mistake.
//
//
// Ctrl-Break, the DOS half
// -------------------------
//
// `break_intercepted()` is the whole of it: read `bda::break_flag`, and
// if it is set, clear it and deliver INT 23h — the same real interrupt
// delivery the timer handler uses for the user tick (service_floor.cpp)
// — through a **continuation stub** (service_floor.h), exactly the
// mechanism the timer's own second half uses and for the same reason: a
// handler that has to let the emulated machine run (the program's INT
// 23h routine) and then carry on needs somewhere of its own to resume,
// because `machine::dispatch_services()` cannot otherwise tell "a fresh
// call reached the INT 21h stub" from "a nested interrupt just returned
// to it" — both look like "CS is the stub segment" at the next boundary,
// and the former re-dispatches AH all over again.
//
// So the detour resumes at a claimed continuation, not at the INT 21h
// stub's own address: `deliver_interrupt` pushes that continuation as
// the return address, the program's INT 23h handler (or, unhooked, this
// machine's honest refusal of a vector nothing backs — see below)
// eventually IRETs onto it, the continuation's own body does nothing at
// all, and *its* stub's IRET is what actually executes next — popping
// not the continuation's frame but the frame still underneath it, the
// **original** INT 21h call's, because delivering INT 23h never touched
// that one. The console-affecting function that was about to run simply
// never does; control lands back with the program exactly where the
// original INT 21h calls always return to. That is what real DOS's break
// check does before performing the I/O, achieved here with no state of
// its own to keep straight — the continuation's body is empty, the same
// "the trace shows the call, there is nothing else to do" reasoning
// `nothing_to_do()` already uses for the unhooked user tick vector.
//
// Vector 0x23 is deliberately left unbacked by #52: if the flag is ever
// set (nothing sets it until #53 lands) and the program has not hooked
// its own handler, the machine stops exactly as any other unbacked
// vector does. Inventing a default "abort to the command line" would be
// inventing what a DOS-less machine's command line even is; the honest
// answer is the same loud refusal PLAN.md §3 asks for everywhere else.
//
// Checked on the three console-affecting functions the scope lists
// (AH=02h, AH=09h, and AH=40h when the handle is console-backed) and
// nowhere else — "keep it minimal," the issue's own words.
//
//
// The current directory (#397)
// ----------------------------
//
// Every path a program hands INT 21h is canonicalized against
// `dos_services::current_directory()`, and a relative name — `GAME.OVR`,
// `POOL.CFG` — resolves inside it. It is the directory a person would
// have typed `cd` into before starting the program: the releases sold
// today mount their copy so it sits at `C:\POOLRAD` and run `START` from
// there, and a relative open at the root would find nothing.
//
// **Set by the host before the load.** That one is how the machine was
// set up, exactly as the program it was told to load is: `reset()` goes
// back to it, `save_state()` does not write it, and a recording names it
// in its preamble instead (`docs/replay.md`). AH=47h reads the directory
// back (Curse of the Azure Bonds asks, #553) and AH=3Bh changes it, which
// is the running program's doing and so is state: hashed for as long as
// it is not the host's (`save_run_state()`).
//
// Nothing else DOS keeps sees it. The loader builds no environment block
// and fills no parent PSP (loader.h), so a program's own path is nowhere
// in memory; the directory is observable only through what a relative
// name opens and what AH=47h answers.
//
// The root is the default, and a machine whose directory is the root
// canonicalizes every path exactly as it did before there was one.
//
//
// Directory searches (#553)
// --------------------------
//
// AH=1Ah sets the disk transfer address, AH=4Eh finds the first entry
// matching a specification and AH=4Fh the next. DOS keeps a search's
// progress in the first 21 bytes of the DTA itself, in guest memory,
// and this layer keeps it in the same place and the same shape: the
// drive, the eleven-byte pattern, the attribute mask, the index of the
// next entry to look at, and a word naming the directory. On a disk that
// word is the directory's first cluster. Here it is an index into a
// small table of the directories searched since reset, because a VFS
// directory has a path and no cluster; the table only grows, a FindNext
// on a record whose word names nothing answers no-more-files exactly as
// DOS does for a record it did not write, and a table that is full is a
// loud stop rather than a reused slot that would list some other
// directory.
//
// Entries come in the VFS's own name order (`entry_at()`, pinned), and a
// directory below the root lists `.` and `..` first, as every DOS
// directory but the root does. The machine keeps no attributes or
// timestamps (vfs.h): a file is reported with no attribute bits, a
// directory with 10h, and the time and date words are zero.
//
// The DTA's address and the directory table are machine state (state.h)
// and are hashed after the open files' positions, in the `dos` section,
// **only once they differ from power-on** — the DTA moved or a search
// made. A run that never touched either serializes exactly the bytes it
// did before this existed, so every golden recorded before stays valid,
// and the two encodings cannot collide because the longer one is the
// shorter one with bytes appended.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/vfs.h"

namespace amberfolio::machine {

class machine;
class service_floor;
class state_sink;

/// DOS's own function-number-invalid error (0x01) and invalid-access-code
/// error (0x0C) — the DOS 2.x extended error table's entries for the two
/// validation failures this layer must report without ever reaching
/// `filesystem` (see this file's top comment). Named and placed beside
/// `vfs.h::dos_error_code()` in spirit, not merged into it: these are not
/// `vfs_error` values, because nothing about them is the VFS's to decide.
inline constexpr std::uint16_t invalid_function_code = 0x01;
inline constexpr std::uint16_t invalid_access_code = 0x0C;

/// The one drive this machine has, as DOS's own zero-based drive number:
/// C is 2. vfs.h's top comment is where "there is one drive, C:" is
/// decided (PLAN.md §3); this is that decision expressed in the units
/// AH=19h and AH=44h answer in.
inline constexpr std::uint8_t only_drive = 2;

/// The DOS-level per-program handle table and exit state — everything an
/// INT 21h handler needs beyond the filesystem and the platform interface
/// `machine` already carries. See this file's top comment for why it
/// lives here rather than in a closure.
class dos_services {
 public:
  /// Slots in the table, standard handles included. The classic DOS
  /// `CONFIG.SYS FILES=` default — `memory_vfs.h` cites the same fact for
  /// its own, lower-level open-handle bound.
  static constexpr std::uint16_t max_handles = 20;

  /// `open_file()`'s answer when the table has no room — DOS's own
  /// too-many-open-files condition, one level above the backend's.
  static constexpr std::uint16_t no_handle = 0xFFFF;

  /// What a DOS handle is backed by. See this file's top comment for what
  /// each answers to read and write.
  enum class handle_kind : std::uint8_t {
    /// A real, VFS-backed open file — `handle_state::backing` names it.
    file,
    /// Handles 1 and 2: writes reach `console_output`; there is no
    /// console input path (platform.h's console section is output only),
    /// so reads answer zero bytes.
    console,
    /// Handles 0, 3 and 4: the documented sink. Writes report every byte
    /// accepted and discard them; reads answer zero bytes.
    null_sink,
  };

  struct handle_state {
    bool in_use{};
    handle_kind kind{};
    /// Meaningful only when `kind == handle_kind::file`.
    file_handle backing{};
    /// The canonical path the handle was opened on, for `file` handles.
    /// Kept so a read can be recorded by name (overlay.h, M4-F3 #97):
    /// the overlay tracker identifies a module by the file it came from,
    /// and the backend's `file_handle` says nothing about that.
    dos_path path{};
    /// Whether anything has been written through this handle since it
    /// was opened — AH=44h AL=00h's bit 6 for a file handle, which DOS
    /// reports *clear* once a write has happened. Tracked rather than
    /// guessed: it is one bool per slot and the alternative is picking a
    /// value and hoping no program reads it.
    bool written{};
  };

  /// Whether any bytes have been **read** through a handle since it was
  /// opened.
  ///
  /// **Not machine state**, on `overlay.h`'s own terms and for its own
  /// reason: no DOS call reports it, so no program can observe it; a
  /// `reset()` drops it; `save_state()` below never writes it; and a
  /// replay reconstructs it, because the same run makes the same reads.
  /// It is deliberately *not* a field of `handle_state`, every one of
  /// which is serialized — a flag that is not machine state must not sit
  /// where the next person to add a field will serialize it.
  ///
  /// It is here because a **close** is the only moment at which "this
  /// file was actually read" can be said, and the difference between a
  /// program reading a save game and a program merely asking whether one
  /// exists is invisible without it. The automap's exploration sidecar
  /// (#173) is what has to tell those apart; the proven design's own file
  /// layer told them apart the same way, by whether bytes moved.
  [[nodiscard]] bool read_through(std::uint16_t handle) const noexcept;

  dos_services() noexcept { reset(); }

  /// Back to power-on: every handle closed, then the five standard ones
  /// reopened, and the exit state cleared. `machine::reset()` calls this
  /// so a warm boot starts the next program with the same table a cold
  /// one gives the first — the handle table is a running program's state,
  /// not wiring, unlike the handlers `install_dos_services()` installs
  /// (service_floor.h makes the same distinction for its own handlers).
  void reset() noexcept;

  /// Close every open file on `fs`, the backend that opened it, and free
  /// its slot here, in the tables of the programs waiting too. A
  /// program's exit and a machine reset both end with nothing open, as on
  /// a real machine; without this, every file open at
  /// either stays open on the backend for the life of the filesystem,
  /// and `memory_filesystem::max_open_handles` of them leave it unable to
  /// open anything at all (#514). Nothing is reported: no program asked.
  /// The standard handles stay as they are.
  void close_files(filesystem& fs);

  /// Claim a slot for an already-open VFS `file`, opened on `path`.
  /// `no_handle` if the table is full — the caller (AH=3Ch/3Dh) must
  /// close `file` on the backend in that case, or a file the program can
  /// never reach stays open until the run ends.
  [[nodiscard]] std::uint16_t open_file(file_handle file,
                                        const dos_path& path) noexcept;

  /// Release `handle`. False if it was not open — the caller reports
  /// `vfs_error::invalid_handle`.
  bool close(std::uint16_t handle) noexcept;

  /// Whether a program waiting on this one holds `file` too, so that
  /// closing it here must leave it open on the backend.
  [[nodiscard]] bool held_by_a_waiting_program(file_handle file) const noexcept;

  /// Record that a write went through `handle` — see `handle_state`'s
  /// `written`. Silently ignores a handle that names nothing open,
  /// because the caller has already reported that.
  void note_written(std::uint16_t handle) noexcept;

  /// The same, for bytes read. See `read_through()` for what it is and
  /// what it deliberately is not.
  void note_read(std::uint16_t handle) noexcept;

  /// The state behind `handle`, or null if it names nothing open.
  [[nodiscard]] const handle_state* find(std::uint16_t handle) const noexcept;

  /// The directory relative names resolve in. See this file's top
  /// comment: set by a host before the load, the root until then.
  [[nodiscard]] const dos_path& current_directory() const noexcept {
    return current_directory_;
  }

  /// Make `directory` current, after checking that `fs` holds it as a
  /// directory. `vfs_error::none` on success; `path_not_found` for a path
  /// that names nothing, or a file, and nothing changed. The root is
  /// always a directory.
  ///
  /// A host calls this once, before the program is loaded, and it is
  /// what `reset()` goes back to.
  vfs_error set_current_directory(const filesystem& fs,
                                  const dos_path& directory);

  /// The same for a running program (AH=3Bh): until the next reset.
  vfs_error change_directory(const filesystem& fs, const dos_path& directory);

  /// The handle table and the exit state (state.h). The position of each
  /// open file is the backend's and is asked of it by `machine`, which
  /// has the filesystem; this writes what the table itself holds.
  void save_state(state_sink& out) const;

  // --- Directory searches (this file's top comment) ---------------------

  /// A segment:offset pair, as AH=1Ah is given one and AH=2Fh answers.
  struct far_address {
    std::uint16_t segment{};
    std::uint16_t offset{};

    friend constexpr bool operator==(const far_address&,
                                     const far_address&) = default;
  };

  /// Where DOS points the DTA when it starts a program: the second half
  /// of its PSP, offset 80h, which the loader always puts at
  /// `psp_load_segment`.
  static constexpr far_address default_dta{.segment = psp_load_segment,
                                           .offset = 0x0080};

  /// How many distinct directories a run may search. A Gold Box program
  /// searches its own directory, its save directory and a directory a
  /// player names for an import; sixteen is room for all of them and
  /// more, and the seventeenth is a stop, not a reused slot.
  static constexpr std::size_t max_search_directories = 16;

  /// `search_directory()`'s answer when the table is full.
  static constexpr std::uint16_t no_search_directory = 0xFFFF;

  [[nodiscard]] far_address dta() const noexcept { return dta_; }
  void set_dta(far_address at) noexcept { dta_ = at; }

  /// The table index naming `directory` — the one it already has, or the
  /// next free one. `no_search_directory` when it is new and the table is
  /// full.
  [[nodiscard]] std::uint16_t search_directory(
      const dos_path& directory) noexcept;

  /// The directory `index` names, or null if it names none.
  [[nodiscard]] const dos_path* searched_directory(
      std::uint16_t index) const noexcept;

  /// The DTA's address and the directory table, once either differs from
  /// power-on, and nothing before that (this file's top comment). Written
  /// by `machine` last in the `dos` section.
  void save_search_state(state_sink& out) const;

  // --- Exit state -------------------------------------------------------
  //
  // AH=4Ch and INT 20h both end here (this file's top comment); #51's
  // loader is what a host or a test reads the code back through, via
  // `machine::stop().exit_code` under `stop_reason::program_exited`
  // (#51 owns that seam; this issue calls into it).

  // --- Runs with more than one program (process.h) ----------------------

  /// How many programs may wait on one they started.
  static constexpr std::size_t max_waiting_programs = 6;

  /// A program is starting another: the new one has a table of its own,
  /// with everything open in the old one open in it too, as DOS hands
  /// handles down. What it closes stays open for its parent. The caller
  /// has checked there is room.
  void begin_program() noexcept;

  /// The program running has ended: close what it holds and its parent
  /// does not, and go back to the parent's table.
  void end_program(filesystem& fs);

  /// What a program that starts others, or changes directory, adds to the
  /// state: nothing until one has, so a run of one program that stays
  /// where it was put hashes as it always did.
  void save_run_state(state_sink& out, filesystem* fs) const;

  /// The second half of a key with no character, which the console input
  /// calls hand over as two reads. Zero when there is none.
  [[nodiscard]] std::uint8_t pending_scancode() const noexcept {
    return pending_scancode_;
  }
  void set_pending_scancode(std::uint8_t code) noexcept {
    pending_scancode_ = code;
  }

  void record_exit(std::uint8_t code) noexcept {
    exit_code_ = code;
    exited_ = true;
  }

  [[nodiscard]] bool exited() const noexcept { return exited_; }
  [[nodiscard]] std::uint8_t exit_code() const noexcept { return exit_code_; }

 private:
  std::array<handle_state, max_handles> handles_{};

  /// `read_through()`'s flags — a parallel array rather than a field of
  /// `handle_state`, because that struct is serialized in full and this
  /// is not machine state. See `read_through()` above.
  std::array<bool, max_handles> read_through_{};
  /// The host's, which `reset()` keeps, and the one in force.
  dos_path home_directory_{};
  dos_path current_directory_{};
  std::uint8_t exit_code_{};
  bool exited_{};

  /// The tables of the programs waiting, the outermost first.
  struct waiting_table {
    std::array<handle_state, max_handles> handles{};
    std::array<bool, max_handles> read_through{};
  };
  std::array<waiting_table, max_waiting_programs> waiting_{};
  std::size_t waiting_count_{};
  std::uint8_t pending_scancode_{};

  far_address dta_{default_dta};
  std::array<dos_path, max_search_directories> searched_{};
  std::size_t searched_count_{};
};

/// Install the INT 21h dispatcher and the INT 20h terminator onto
/// `floor`. Call once a machine has a filesystem attached
/// (`machine::set_filesystem()`) — every file function reads it through
/// `floor.box().vfs()` at call time, not at install time, so the order
/// only matters by the time a program actually opens a file.
void install_dos_services(service_floor& floor);

}  // namespace amberfolio::machine
