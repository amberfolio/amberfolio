// SPDX-License-Identifier: AGPL-3.0-only
//
// The handlers dos.h's top comment describes. Read that first — this file
// is the AH dispatch and the register plumbing it promises, and every
// design decision (where the state lives, the size-0 truncate, the
// validation that never reaches vfs.h, Ctrl-Break) is argued there rather
// than repeated here.

#include "amberfolio/machine/dos.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/interrupts.h"
#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/keyboard.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/process.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/state.h"
#include "amberfolio/machine/vfs.h"
#include "amberfolio/sha256.h"

namespace amberfolio::machine {

void dos_services::reset() noexcept {
  handles_ = {};

  // The five standard handles, always open, so the next create()/open()
  // is always handle 5 (dos.h's top comment).
  handles_[0] = {.in_use = true, .kind = handle_kind::null_sink};
  handles_[1] = {.in_use = true, .kind = handle_kind::console};
  handles_[2] = {.in_use = true, .kind = handle_kind::console};
  handles_[3] = {.in_use = true, .kind = handle_kind::null_sink};
  handles_[4] = {.in_use = true, .kind = handle_kind::null_sink};

  exit_code_ = 0;
  exited_ = false;

  dta_ = default_dta;
  searched_ = {};
  searched_count_ = 0;

  waiting_count_ = 0;
  current_directory_ = home_directory_;
  pending_scancode_ = 0;
}

void dos_services::close_files(filesystem& fs) {
  while (waiting_count_ != 0) {
    end_program(fs);
  }
  for (std::uint16_t i = 0; i < max_handles; ++i) {
    if (handles_[i].in_use && handles_[i].kind == handle_kind::file) {
      fs.close(handles_[i].backing);
      close(i);
    }
  }
}

void dos_services::begin_program() noexcept {
  waiting_table& parent = waiting_[waiting_count_++];
  parent.handles = handles_;
  parent.read_through = read_through_;
}

void dos_services::end_program(filesystem& fs) {
  for (std::uint16_t i = 0; i < max_handles; ++i) {
    if (handles_[i].in_use && handles_[i].kind == handle_kind::file &&
        !held_by_a_waiting_program(handles_[i].backing)) {
      fs.close(handles_[i].backing);
    }
  }
  const waiting_table& parent = waiting_[--waiting_count_];
  handles_ = parent.handles;
  read_through_ = parent.read_through;
}

bool dos_services::held_by_a_waiting_program(file_handle file) const noexcept {
  for (std::size_t i = 0; i < waiting_count_; ++i) {
    for (const handle_state& slot : waiting_[i].handles) {
      if (slot.in_use && slot.kind == handle_kind::file &&
          slot.backing.slot == file.slot) {
        return true;
      }
    }
  }
  return false;
}

std::uint16_t dos_services::open_file(file_handle file,
                                      const dos_path& path) noexcept {
  for (std::uint16_t i = 0; i < max_handles; ++i) {
    if (!handles_[i].in_use) {
      handles_[i] = {.in_use = true,
                     .kind = handle_kind::file,
                     .backing = file,
                     .path = path};
      read_through_[i] = false;
      return i;
    }
  }
  return no_handle;
}

bool dos_services::close(std::uint16_t handle) noexcept {
  if (handle >= max_handles || !handles_[handle].in_use) {
    return false;
  }
  handles_[handle] = handle_state{};
  read_through_[handle] = false;
  return true;
}

bool dos_services::read_through(std::uint16_t handle) const noexcept {
  return handle < max_handles && read_through_[handle];
}

void dos_services::note_read(std::uint16_t handle) noexcept {
  if (handle < max_handles && handles_[handle].in_use) {
    read_through_[handle] = true;
  }
}

void dos_services::note_written(std::uint16_t handle) noexcept {
  if (handle >= max_handles || !handles_[handle].in_use) {
    return;
  }
  handles_[handle].written = true;
  // One open file, whoever else holds it: the bit is the file's.
  for (std::size_t i = 0; i < waiting_count_; ++i) {
    for (handle_state& slot : waiting_[i].handles) {
      if (slot.in_use && slot.kind == handle_kind::file &&
          slot.backing.slot == handles_[handle].backing.slot &&
          handles_[handle].kind == handle_kind::file) {
        slot.written = true;
      }
    }
  }
}

const dos_services::handle_state* dos_services::find(
    std::uint16_t handle) const noexcept {
  if (handle >= max_handles || !handles_[handle].in_use) {
    return nullptr;
  }
  return &handles_[handle];
}

vfs_error dos_services::set_current_directory(const filesystem& fs,
                                              const dos_path& directory) {
  const vfs_error err = change_directory(fs, directory);
  if (err == vfs_error::none) {
    home_directory_ = directory;
  }
  return err;
}

vfs_error dos_services::change_directory(const filesystem& fs,
                                         const dos_path& directory) {
  if (!directory.is_root()) {
    const vfs_result<file_stat> found = fs.stat(directory);
    if (!found.ok() || !found.value.is_directory) {
      return vfs_error::path_not_found;
    }
  }
  current_directory_ = directory;
  return vfs_error::none;
}

namespace {

/// A path, component by component, each its length and then its text.
void save_path(state_sink& out, const dos_path& path) {
  out.u8(static_cast<std::uint8_t>(path.depth()));
  for (std::size_t i = 0; i < path.depth(); ++i) {
    const std::span<const char> text = path.component(i).text();
    out.u8(static_cast<std::uint8_t>(text.size()));
    for (const char c : text) {
      out.u8(static_cast<std::uint8_t>(c));
    }
  }
}

void save_handle(state_sink& out, const dos_services::handle_state& slot) {
  out.flag(slot.in_use);
  out.u8(static_cast<std::uint8_t>(slot.kind));
  out.u32(slot.backing.slot);
  out.flag(slot.written);
  // The path, component by component: a file's identity to the
  // program is its name, and a handle reopened on a different file is
  // a different state.
  save_path(out, slot.path);
}

/// Whether handle `h` is as DOS starts a program with it: the five standard
/// ones open and nothing else.
[[nodiscard]] bool as_started(std::uint16_t h,
                              const dos_services::handle_state& slot) {
  constexpr std::uint16_t standard_handles = 5;
  if (h >= standard_handles) {
    return !slot.in_use;
  }
  const bool output = h == 1 || h == 2;
  return slot.in_use &&
         slot.kind == (output ? dos_services::handle_kind::console
                              : dos_services::handle_kind::null_sink);
}

}  // namespace

void dos_services::save_state(state_sink& out) const {
  for (const handle_state& slot : handles_) {
    save_handle(out, slot);
  }
  out.u8(exit_code_);
  out.flag(exited_);
}

std::uint16_t dos_services::search_directory(
    const dos_path& directory) noexcept {
  for (std::size_t i = 0; i < searched_count_; ++i) {
    if (searched_[i] == directory) {
      return static_cast<std::uint16_t>(i);
    }
  }
  if (searched_count_ == max_search_directories) {
    return no_search_directory;
  }
  searched_[searched_count_] = directory;
  return static_cast<std::uint16_t>(searched_count_++);
}

void dos_services::save_run_state(state_sink& out, filesystem* fs) const {
  // Each kind of thing is led by a byte of its own, so that no two states
  // write the same bytes.
  constexpr std::uint8_t a_directory = 1;
  constexpr std::uint8_t a_waiting_handle = 2;
  if (!(current_directory_ == home_directory_)) {
    out.u8(a_directory);
    save_path(out, current_directory_);
  }
  for (std::size_t i = 0; i < waiting_count_; ++i) {
    for (std::uint16_t h = 0; h < max_handles; ++h) {
      const handle_state& slot = waiting_[i].handles[h];
      if (as_started(h, slot)) {
        continue;
      }
      out.u8(a_waiting_handle);
      out.u8(static_cast<std::uint8_t>(i));
      out.u8(static_cast<std::uint8_t>(h));
      save_handle(out, slot);
      if (slot.in_use && slot.kind == handle_kind::file && fs != nullptr) {
        const vfs_result<std::uint32_t> at =
            fs->seek(slot.backing, seek_origin::current, 0);
        out.u32(at.ok() ? at.value : 0xFFFFFFFFU);
      }
    }
  }
}

const dos_path* dos_services::searched_directory(
    std::uint16_t index) const noexcept {
  return index < searched_count_ ? &searched_[index] : nullptr;
}

void dos_services::save_search_state(state_sink& out) const {
  if (pending_scancode_ != 0) {
    out.u8(pending_scancode_);
  }
  if (dta_ == default_dta && searched_count_ == 0) {
    return;  // Power-on: the bytes a run that never searched always wrote.
  }
  out.u16(dta_.segment);
  out.u16(dta_.offset);
  out.u8(static_cast<std::uint8_t>(searched_count_));
  for (std::size_t i = 0; i < searched_count_; ++i) {
    save_path(out, searched_[i]);
  }
}

namespace {

using cpu::reg16;
using cpu::reg8;
using cpu::sreg;

/// DOS's own Ctrl-Break handler vector. Not `cpu::interrupt_vector` —
/// that namespace is the processor's self-raised vectors (0-4); this one
/// belongs to DOS, the way 0x21 and 0x20 do.
constexpr std::uint8_t ctrl_break_vector = 0x23;

/// The continuation slot INT 23h's detour resumes at — see dos.h's top
/// comment for why it needs one at all. Slot 0 is the timer's
/// (service_floor.h); this is the next one, not shared with it.
constexpr unsigned break_continuation_slot = 1;

/// How many bytes an ASCIZ pathname read from the emulated machine may
/// run to before this layer gives up looking for the terminating NUL.
/// `dos_path` can hold at most `max_depth` (8) components of at most
/// `dos_name::max_length` (12) chars each plus separators — comfortably
/// under 128 even before `canonicalize()`'s own per-component validation
/// gets a chance to refuse anything that does not fit; there is no
/// legitimate path this ever truncates.
constexpr std::size_t max_raw_path = 128;

/// One I/O chunk: a classic DOS sector, and the size of the stack buffer
/// every file read/write/console-write below moves through. core/ has no
/// heap (PLAN.md §4), so a 64 KiB CX cannot be staged in one buffer; a
/// bounded chunk moved in a loop is the fixed-capacity house pattern
/// applied to a transfer instead of a table.
constexpr std::size_t io_chunk_size = 512;

[[nodiscard]] std::uint16_t low_half(std::uint32_t value) noexcept {
  return static_cast<std::uint16_t>(value & 0xFFFFu);
}

[[nodiscard]] std::uint16_t high_half(std::uint32_t value) noexcept {
  return static_cast<std::uint16_t>(value >> 16u);
}

[[nodiscard]] std::uint32_t pack32(std::uint16_t high,
                                   std::uint16_t low) noexcept {
  return (static_cast<std::uint32_t>(high) << 16u) | low;
}

[[nodiscard]] std::size_t chunk_len(std::uint16_t remaining) noexcept {
  return remaining < io_chunk_size ? std::size_t{remaining} : io_chunk_size;
}

// --- The DOS/AX error convention (service_floor.h, dos.h) --------------

void fail(service_floor& floor, std::uint16_t code) {
  floor.box().processor().regs()[reg16::ax] = code;
  floor.set_caller_carry(true);
}

void fail(service_floor& floor, vfs_error err) {
  fail(floor, dos_error_code(err));
}

void succeed(service_floor& floor) { floor.set_caller_carry(false); }

void succeed_with(service_floor& floor, std::uint16_t ax) {
  floor.box().processor().regs()[reg16::ax] = ax;
  floor.set_caller_carry(false);
}

/// The filesystem file functions need, or null with the machine already
/// stopped. See dos.h's top comment: a machine with no filesystem
/// attached at all is a wiring precondition, not a DOS-observable
/// condition, so it is refused the same loud way an unbacked function is
/// rather than forced through a `vfs_error` that does not describe it.
[[nodiscard]] filesystem* require_vfs(service_floor& floor) {
  filesystem* fs = floor.box().vfs();
  if (fs == nullptr) {
    floor.box().stop_unimplemented_function(
        cpu::physical_address(floor.caller_cs(), floor.caller_ip()));
  }
  return fs;
}

/// Read an ASCIZ pathname from DS:DX and canonicalize it against the
/// current directory (dos.h's top comment, #397).
///
/// `what` is the naming call this is being read for, and it is here
/// because a name that does not canonicalize at all — a drive letter that
/// is not C, a component no legal DOS short name can equal — fails before
/// the filesystem is ever consulted. Until #121 that was the one naming
/// failure this machine reported nowhere: the program asked for something
/// on `A:`, got a refusal indistinguishable from a missing file, and put
/// a "please insert the disk" message on the screen with nothing in the
/// log to say why. There is no canonical path to name, so the event
/// carries the root and `error` is what says what happened. (The root,
/// and not the current directory: the name resolved to nothing, and
/// naming the directory it was relative to would read as a path.)
/// The ASCIZ name at DS:DX, as the program wrote it.
struct raw_name {
  std::array<char, max_raw_path> text{};
  std::size_t length{};

  [[nodiscard]] std::span<const char> view() const noexcept {
    return {text.data(), length};
  }
};

[[nodiscard]] raw_name read_raw_name(service_floor& floor,
                                     std::uint16_t segment,
                                     std::uint16_t offset) {
  cpu::processor& cpu = floor.box().processor();

  raw_name raw;
  while (raw.length < max_raw_path) {
    const std::uint8_t byte =
        cpu.read_byte(segment, static_cast<std::uint16_t>(offset + raw.length));
    if (byte == 0) {
      break;
    }
    raw.text[raw.length] = static_cast<char>(byte);
    ++raw.length;
  }
  return raw;
}

[[nodiscard]] raw_name read_raw_name(service_floor& floor) {
  const cpu::registers& regs = floor.box().processor().regs();
  return read_raw_name(floor, regs[sreg::ds], regs[reg16::dx]);
}

[[nodiscard]] vfs_result<dos_path> read_path(service_floor& floor,
                                             file_action what) {
  const raw_name raw = read_raw_name(floor);
  const vfs_result<dos_path> resolved =
      canonicalize(floor.box().dos().current_directory(), raw.view());
  if (!resolved.ok()) {
    floor.report_file(what, dos_path{}, 0, resolved.error);
  }
  return resolved;
}

// --- Ctrl-Break, the DOS half (dos.h's top comment) ---------------------

/// What runs when a console-affecting call's INT 23h detour returns.
/// Nothing: the detour's whole purpose is served by resuming *here*
/// rather than back on the INT 21h stub (dos.h's top comment), and this
/// stub's own IRET — the next thing `machine::step()` executes once this
/// returns "handled" — is what actually unwinds the original call. There
/// is no second half the way the timer's continuation has one.
void break_continuation_done(service_floor& /*floor*/,
                             std::uint8_t /*vector*/) {}

[[nodiscard]] bool break_intercepted(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint8_t flag = cpu.read_byte(bda::segment, bda::break_flag);
  if ((flag & bda::break_flag_bit) == 0) {
    return false;
  }

  cpu.write_byte(bda::segment, bda::break_flag,
                 static_cast<std::uint8_t>(flag & ~bda::break_flag_bit));

  // Resume at the continuation once INT 23h returns, not at this stub's
  // own address (dos.h's top comment: the step boundary cannot otherwise
  // tell a fresh call from a nested interrupt returning, and would
  // dispatch AH all over again).
  cpu.regs().ip = service::continuation_offset(break_continuation_slot);
  cpu.deliver_interrupt(ctrl_break_vector);
  return true;
}

// --- Console output: AH=02h, AH=09h, AH=40h on handles 1/2 -------------

void console_char_out(service_floor& floor) {
  if (break_intercepted(floor)) {
    return;
  }
  const std::uint8_t dl = floor.box().processor().regs().get(reg8::dl);
  floor.box().console().put(dl);
  succeed(floor);
}

void print_string(service_floor& floor) {
  if (break_intercepted(floor)) {
    return;
  }
  cpu::processor& cpu = floor.box().processor();
  const std::uint16_t segment = cpu.regs()[sreg::ds];
  std::uint16_t offset = cpu.regs()[reg16::dx];

  // One full segment's worth of bytes is the bound: real DOS has none and
  // will walk memory until it finds a '$', but a test or a malformed
  // program with no terminator must not hang the machine.
  for (unsigned i = 0; i < 0x10000u; ++i) {
    const std::uint8_t byte = cpu.read_byte(segment, offset);
    if (byte == '$') {
      break;
    }
    floor.box().console().put(byte);
    ++offset;
  }
  succeed(floor);
}

void write_console(service_floor& floor, std::uint16_t count) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint16_t segment = cpu.regs()[sreg::ds];
  const std::uint16_t offset = cpu.regs()[reg16::dx];

  std::array<std::uint8_t, io_chunk_size> chunk{};
  std::uint16_t total = 0;
  while (total < count) {
    const std::size_t want =
        chunk_len(static_cast<std::uint16_t>(count - total));
    for (std::size_t i = 0; i < want; ++i) {
      chunk[i] = cpu.read_byte(segment,
                               static_cast<std::uint16_t>(offset + total + i));
    }
    floor.box().console().write(
        std::span<const std::uint8_t>(chunk.data(), want));
    total = static_cast<std::uint16_t>(total + want);
  }
}

// --- File I/O: AH=39h, 3Ch, 3Dh, 3Eh, 3Fh, 40h, 41h, 42h ----------------

void read_file(service_floor& floor, filesystem& fs, std::uint16_t handle,
               const dos_services::handle_state& state, std::uint16_t count) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint16_t segment = cpu.regs()[sreg::ds];
  const std::uint16_t offset = cpu.regs()[reg16::dx];
  const file_handle backing = state.backing;

  // Where in the file this read begins — one of the facts the overlay
  // tracker records about it (overlay.h, #97). Asked of the backend
  // rather than tracked here, so the DOS layer keeps no second copy of a
  // position the backend already owns. A backend that cannot say is a
  // backend whose reads are not recorded, which is the honest answer.
  const vfs_result<std::uint32_t> position =
      fs.seek(backing, seek_origin::current, 0);

  std::array<std::uint8_t, io_chunk_size> chunk{};
  std::uint16_t total = 0;
  sha256_hasher hasher;
  while (total < count) {
    const std::size_t want =
        chunk_len(static_cast<std::uint16_t>(count - total));
    const vfs_result<std::size_t> got =
        fs.read(backing, std::span<std::uint8_t>(chunk.data(), want));
    if (!got.ok()) {
      if (total == 0) {
        fail(floor, got.error);
        return;
      }
      break;
    }
    for (std::size_t i = 0; i < got.value; ++i) {
      cpu.write_byte(segment, static_cast<std::uint16_t>(offset + total + i),
                     chunk[i]);
    }
    hasher.update(std::span<const std::uint8_t>(chunk.data(), got.value));
    total = static_cast<std::uint16_t>(total + got.value);
    if (got.value < want) {
      break;  // Short read: end of file, still success (vfs.h).
    }
  }

  // Recorded after the bytes are in memory and before the program is
  // answered, which is the moment the module became resident. The
  // tracker is bookkeeping below the fidelity boundary (overlay.h): it
  // reads nothing back and changes nothing about this call.
  if (position.ok() && total != 0) {
    floor.box().note_file_read(state.path, position.value, segment, offset,
                               total, hasher.finish());
  }
  if (total != 0) {
    // Bytes moved, so this handle has been read *through* and its close
    // can say so (dos.h's `read_through`). Nothing above it changed.
    floor.box().dos().note_read(handle);
  }
  succeed_with(floor, total);
}

void write_file(service_floor& floor, filesystem& fs, file_handle backing,
                std::uint16_t count) {
  if (count == 0) {
    // DOS's own write-with-CX=0 convention: dos.h's top comment.
    const vfs_error err = fs.truncate(backing);
    if (err != vfs_error::none) {
      fail(floor, err);
      return;
    }
    succeed_with(floor, 0);
    return;
  }

  cpu::processor& cpu = floor.box().processor();
  const std::uint16_t segment = cpu.regs()[sreg::ds];
  const std::uint16_t offset = cpu.regs()[reg16::dx];

  std::array<std::uint8_t, io_chunk_size> chunk{};
  std::uint16_t total = 0;
  while (total < count) {
    const std::size_t want =
        chunk_len(static_cast<std::uint16_t>(count - total));
    for (std::size_t i = 0; i < want; ++i) {
      chunk[i] = cpu.read_byte(segment,
                               static_cast<std::uint16_t>(offset + total + i));
    }
    const vfs_result<std::size_t> put =
        fs.write(backing, std::span<const std::uint8_t>(chunk.data(), want));
    if (!put.ok()) {
      if (total == 0) {
        fail(floor, put.error);
        return;
      }
      break;
    }
    total = static_cast<std::uint16_t>(total + put.value);
    if (put.value < want) {
      break;  // Short write: the backend has no more room (vfs.h).
    }
  }
  succeed_with(floor, total);
}

void mkdir_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  const vfs_result<dos_path> path = read_path(floor, file_action::mkdir);
  if (!path.ok()) {
    fail(floor, path.error);
    return;
  }
  const vfs_error err = fs->mkdir(path.value);
  floor.report_file(file_action::mkdir, path.value, 0, err);
  if (err != vfs_error::none) {
    fail(floor, err);
    return;
  }
  succeed(floor);
}

void create_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  const vfs_result<dos_path> path = read_path(floor, file_action::create);
  if (!path.ok()) {
    fail(floor, path.error);
    return;
  }
  const vfs_result<file_handle> opened = fs->create(path.value);
  if (!opened.ok()) {
    floor.report_file(file_action::create, path.value, 0, opened.error);
    fail(floor, opened.error);
    return;
  }
  const std::uint16_t handle =
      floor.box().dos().open_file(opened.value, path.value);
  if (handle == dos_services::no_handle) {
    fs->close(opened.value);
    floor.report_file(file_action::create, path.value, 0,
                      vfs_error::too_many_open_files);
    fail(floor, vfs_error::too_many_open_files);
    return;
  }
  floor.report_file(file_action::create, path.value, handle, vfs_error::none);
  succeed_with(floor, handle);
}

void open_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }

  // Bits 0-2 only — bits 3-7 are the reserved bit, the sharing mode and
  // the inheritance flag, none of which this subset models (dos.h's top
  // comment).
  const std::uint8_t mode_bits =
      floor.box().processor().regs().get(reg8::al) & 0x07u;
  if (mode_bits > 2) {
    fail(floor, invalid_access_code);
    return;
  }

  const vfs_result<dos_path> path = read_path(floor, file_action::open);
  if (!path.ok()) {
    fail(floor, path.error);
    return;
  }
  const vfs_result<file_handle> opened =
      fs->open(path.value, static_cast<open_mode>(mode_bits));
  if (!opened.ok()) {
    // Reported, not stopped: "does this save slot exist" is a question a
    // program asks by opening the file, and no is an answer (dos.h).
    floor.report_file(file_action::open, path.value, 0, opened.error);
    fail(floor, opened.error);
    return;
  }
  const std::uint16_t handle =
      floor.box().dos().open_file(opened.value, path.value);
  if (handle == dos_services::no_handle) {
    fs->close(opened.value);
    floor.report_file(file_action::open, path.value, 0,
                      vfs_error::too_many_open_files);
    fail(floor, vfs_error::too_many_open_files);
    return;
  }
  floor.report_file(file_action::open, path.value, handle, vfs_error::none);
  succeed_with(floor, handle);
}

void close_fn(service_floor& floor) {
  const std::uint16_t handle = floor.box().processor().regs()[reg16::bx];
  const dos_services::handle_state* state = floor.box().dos().find(handle);
  if (state == nullptr) {
    floor.report_file(file_action::close, dos_path{}, handle,
                      vfs_error::invalid_handle);
    fail(floor, vfs_error::invalid_handle);
    return;
  }

  const bool is_file = state->kind == dos_services::handle_kind::file;
  const file_handle backing = state->backing;
  // Read before `close()` frees the slot: the path is the whole reason a
  // close is in this channel at all (diagnostics.h), and the two traffic
  // flags beside it are the whole reason a close can say whether the file
  // was used or only looked at.
  const dos_path named = state->path;
  const bool was_written = state->written;
  const bool was_read = floor.box().dos().read_through(handle);

  floor.box().dos().close(handle);

  if (is_file) {
    // A handle this table holds as `file` can only exist because
    // create()/open() got a real `file_handle` from `vfs()` earlier, so
    // it cannot have gone null since — the check is defensive, not a
    // path this machine can actually reach.
    if (filesystem* fs = floor.box().vfs();
        fs != nullptr &&
        !floor.box().dos().held_by_a_waiting_program(backing)) {
      fs->close(backing);
    }
  }
  floor.report_file(file_action::close, named, handle, vfs_error::none,
                    was_read, was_written);
  succeed(floor);
}

void read_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint16_t handle = cpu.regs()[reg16::bx];
  const std::uint16_t count = cpu.regs()[reg16::cx];
  const dos_services::handle_state* state = floor.box().dos().find(handle);
  if (state == nullptr) {
    fail(floor, vfs_error::invalid_handle);
    return;
  }

  if (state->kind != dos_services::handle_kind::file) {
    // Console and the documented sink have no input path yet (#53); the
    // honest answer is "no data", the same one end of file gives.
    succeed_with(floor, 0);
    return;
  }

  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  read_file(floor, *fs, handle, *state, count);
}

void write_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint16_t handle = cpu.regs()[reg16::bx];
  const std::uint16_t count = cpu.regs()[reg16::cx];
  const dos_services::handle_state* state = floor.box().dos().find(handle);
  if (state == nullptr) {
    fail(floor, vfs_error::invalid_handle);
    return;
  }

  switch (state->kind) {
    case dos_services::handle_kind::console:
      if (break_intercepted(floor)) {
        return;
      }
      write_console(floor, count);
      succeed_with(floor, count);
      return;
    case dos_services::handle_kind::null_sink:
      // Every byte accepted and discarded — dos.h's top comment.
      succeed_with(floor, count);
      return;
    case dos_services::handle_kind::file: {
      filesystem* fs = require_vfs(floor);
      if (fs == nullptr) {
        return;
      }
      // Before the transfer, not after: DOS's bit 6 records that the
      // handle has been written *through*, and a write that fails
      // part-way still touched the file.
      floor.box().dos().note_written(handle);
      write_file(floor, *fs, state->backing, count);
      return;
    }
  }
}

void unlink_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  const vfs_result<dos_path> path = read_path(floor, file_action::unlink);
  if (!path.ok()) {
    fail(floor, path.error);
    return;
  }
  const vfs_error err = fs->unlink(path.value);
  floor.report_file(file_action::unlink, path.value, 0, err);
  if (err != vfs_error::none) {
    fail(floor, err);
    return;
  }
  succeed(floor);
}

void seek_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint8_t al = cpu.regs().get(reg8::al);
  if (al > 2) {
    fail(floor, invalid_function_code);
    return;
  }

  const std::uint16_t handle = cpu.regs()[reg16::bx];
  const dos_services::handle_state* state = floor.box().dos().find(handle);
  if (state == nullptr || state->kind != dos_services::handle_kind::file) {
    // Only real files are seekable in this subset — the console and the
    // documented sink are streams, not files with a position to move.
    fail(floor, vfs_error::invalid_handle);
    return;
  }

  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }

  const auto origin = static_cast<seek_origin>(al);
  const std::uint16_t cx = cpu.regs()[reg16::cx];
  const std::uint16_t dx = cpu.regs()[reg16::dx];
  const auto offset = static_cast<std::int32_t>(pack32(cx, dx));

  const vfs_result<std::uint32_t> result =
      fs->seek(state->backing, origin, offset);
  if (!result.ok()) {
    fail(floor, result.error);
    return;
  }

  cpu.regs()[reg16::dx] = high_half(result.value);
  cpu.regs()[reg16::ax] = low_half(result.value);
  floor.set_caller_carry(false);
}

// --- The drive: AH=19h --------------------------------------------------
//
// The current drive, zero-based. There is one, C (vfs.h, `only_drive`),
// so it is the answer, and not a choice: no function this layer has can
// select another, and a name on any other drive does not resolve.

void current_drive_fn(service_floor& floor) {
  floor.box().processor().regs().set(reg8::al, only_drive);
  succeed(floor);
}

/// DL as AH=36h and AH=47h number drives: zero for the current one, then
/// one-based.
constexpr std::uint8_t default_drive_number = 0;
constexpr std::uint8_t one_based_only_drive = only_drive + 1;

// --- Free space: AH=36h ---------------------------------------------------
//
// DL names a drive (0 the current one, 3 C); DOS answers its geometry and
// how much of it is free: AX sectors per cluster, BX free clusters, CX
// bytes per sector, DX clusters in all — or AX=FFFFh for a drive that is
// not there. Curse of the Azure Bonds asks before it writes a save.
//
// The machine's drive is the VFS, which has no size of its own, so the
// size is this machine's to state, the way it states one drive: 8,192
// clusters of eight 512-byte sectors, 32 MiB. What is free is then not a
// guess but a count: the clusters the files on the drive take, each
// rounded up to a whole cluster as FAT rounds it, taken from the total.
// The host's own disk is never consulted, so the answer is the same on
// every host and in every replay.

constexpr std::uint16_t drive_bytes_per_sector = 512;
constexpr std::uint16_t drive_sectors_per_cluster = 8;
constexpr std::uint16_t drive_clusters = 8192;
constexpr std::uint32_t drive_cluster_bytes =
    std::uint32_t{drive_bytes_per_sector} * drive_sectors_per_cluster;

/// The clusters the files under `dir` take, depth-first; bounded the way
/// `tree_files()` is, by how deep a path can be spelled.
std::uint32_t clusters_under(const filesystem& fs, dos_path& dir) {
  const vfs_result<std::size_t> entries = fs.entry_count(dir);
  if (!entries.ok()) {
    return 0;
  }
  std::uint32_t used = 0;
  for (std::size_t i = 0; i < entries.value; ++i) {
    const vfs_result<directory_entry> entry = fs.entry_at(dir, i);
    if (!entry.ok()) {
      break;
    }
    if (!dir.push(entry.value.name)) {
      continue;
    }
    if (entry.value.is_directory) {
      used += clusters_under(fs, dir);
    } else {
      used +=
          (entry.value.size + drive_cluster_bytes - 1) / drive_cluster_bytes;
    }
    dir.pop();
  }
  return used;
}

void free_space_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint8_t drive = cpu.regs().get(reg8::dl);
  if (drive != default_drive_number && drive != one_based_only_drive) {
    // Not an error with the carry flag: DOS says so in AX alone.
    cpu.regs()[reg16::ax] = 0xFFFF;
    succeed(floor);
    return;
  }
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  dos_path root;
  const std::uint32_t used = clusters_under(*fs, root);
  const std::uint16_t free =
      used >= drive_clusters
          ? std::uint16_t{0}
          : static_cast<std::uint16_t>(drive_clusters - used);
  cpu.regs()[reg16::ax] = drive_sectors_per_cluster;
  cpu.regs()[reg16::bx] = free;
  cpu.regs()[reg16::cx] = drive_bytes_per_sector;
  cpu.regs()[reg16::dx] = drive_clusters;
  succeed(floor);
}

// --- The current directory: AH=47h --------------------------------------
//
// DS:SI is a 64-byte buffer; DOS fills it with the current directory of
// drive DL (0 the current drive, 1 A, 2 B, ...) without the drive and
// without the leading `\`, so the root is an empty string. The directory
// is the one the host set before the load (dos.h's top comment). Any
// drive but C is DOS's invalid-drive error, as a name on one is.

/// The buffer AH=47h fills: 64 bytes, the terminator included, which is
/// the longest current directory DOS keeps.
constexpr std::size_t current_directory_buffer = 64;

void get_current_directory_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint8_t drive = cpu.regs().get(reg8::dl);
  if (drive != default_drive_number && drive != one_based_only_drive) {
    fail(floor, vfs_error::invalid_drive);
    return;
  }

  std::array<char, current_directory_buffer> text{};
  std::size_t length = 0;
  const dos_path& directory = floor.box().dos().current_directory();
  for (std::size_t i = 0; i < directory.depth(); ++i) {
    const std::span<const char> name = directory.component(i).text();
    const std::size_t separator = i == 0 ? 0 : 1;
    if (length + separator + name.size() >= text.size()) {
      // Deeper than DOS could hold. Only a host can set such a directory,
      // and cutting it short would answer a different one.
      floor.box().stop_unsupported_request(
          cpu::physical_address(floor.caller_cs(), floor.caller_ip()));
      return;
    }
    if (separator != 0) {
      text[length++] = '\\';
    }
    for (const char c : name) {
      text[length++] = c;
    }
  }

  const std::uint16_t segment = cpu.regs()[sreg::ds];
  const std::uint16_t offset = cpu.regs()[reg16::si];
  for (std::size_t i = 0; i <= length; ++i) {
    cpu.write_byte(segment, static_cast<std::uint16_t>(offset + i),
                   static_cast<std::uint8_t>(text[i]));
  }
  // MS-DOS leaves 0100h in AX on success; CF clear is the contract.
  succeed_with(floor, 0x0100);
}

// --- Date/time: AH=2Ah, AH=2Ch ------------------------------------------

void get_date_fn(service_floor& floor) {
  machine& box = floor.box();
  const wall_time now = box.wall().at(box.time());
  cpu::registers& regs = box.processor().regs();
  regs[reg16::cx] = now.year;
  regs.set(reg8::dh, now.month);
  regs.set(reg8::dl, now.day);
  regs.set(reg8::al, now.weekday);
  floor.set_caller_carry(false);
}

void get_time_fn(service_floor& floor) {
  machine& box = floor.box();
  const wall_time now = box.wall().at(box.time());
  cpu::registers& regs = box.processor().regs();
  regs.set(reg8::ch, now.hour);
  regs.set(reg8::cl, now.minute);
  regs.set(reg8::dh, now.second);
  regs.set(reg8::dl, now.centisecond);
  floor.set_caller_carry(false);
}

// --- IOCTL: AH=44h AL=00h -----------------------------------------------
//
// "What is behind this handle?" — the question a C runtime asks about
// each of the standard handles on its way up, to decide whether to line
// buffer. DOS answers with the device-information word, and every bit of
// it below is a documented DOS bit reporting something this machine
// actually knows, not a value picked because a program liked it:
//
//   * A **console** handle (1, 2) is a character device that this
//     machine's console sink backs: bit 7 (character device) and bit 1
//     (the console output device).
//   * A **documented-sink** handle (0, 3, 4) is a character device with
//     nothing behind it, which is precisely DOS's own NUL: bit 7 and
//     bit 2.
//   * Neither reports bit 6. For a character device bit 6 clear means
//     "at end of file on input", and a read of either kind answers zero
//     bytes today (dos.h's top comment) — which is what end of file is.
//     When #53's keyboard grows a console input path, the handle that
//     gains it is where this stops being true, and it will be visible
//     here rather than hidden.
//   * A **file** handle reports bit 7 clear, the drive in bits 0-5
//     (`only_drive`; there is one), and bit 6 set until something has
//     been written through it — DOS's own "0 if the file has been
//     written to", which is why `handle_state::written` exists.
//   * Bit 14, "the device accepts IOCTL control strings" (AL=02h-05h),
//     stays clear because this layer has none of those functions.
//
// AL other than 00h is refused the way any other unimplemented function
// is. AL=01h (set device information) is the near neighbour and it is
// deliberately absent: this machine has no line discipline to switch
// between cooked and raw, so accepting the write would be storing a bit
// that changes nothing and reporting it back as if it had — the exact
// shape of the silent accommodation PLAN.md §3 forbids. If a boot asks
// for it, #86 is where that gets decided with the log line as evidence.

/// Bits of the device-information word this layer reports. Named
/// individually because the alternative is a magic constant that hides
/// which facts about the handle went into it.
constexpr std::uint16_t devinfo_console_output = 0x0002;
constexpr std::uint16_t devinfo_nul_device = 0x0004;
constexpr std::uint16_t devinfo_character_device = 0x0080;

/// Bit 6, under the name it has when the handle is a file. DOS overloads
/// it — on a character device the same bit means "not at end of file on
/// input", which is why nothing here sets it for one.
constexpr std::uint16_t devinfo_file_unwritten = 0x0040;

[[nodiscard]] std::uint16_t device_info_word(
    const dos_services::handle_state& state) noexcept {
  switch (state.kind) {
    case dos_services::handle_kind::console:
      return devinfo_character_device | devinfo_console_output;
    case dos_services::handle_kind::null_sink:
      return devinfo_character_device | devinfo_nul_device;
    case dos_services::handle_kind::file:
      return static_cast<std::uint16_t>(
          only_drive | (state.written ? 0u : devinfo_file_unwritten));
  }
  return 0;
}

void ioctl_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  if (cpu.regs().get(reg8::al) != 0x00) {
    floor.box().stop_unimplemented_function(
        cpu::physical_address(floor.caller_cs(), floor.caller_ip()));
    return;
  }

  const std::uint16_t handle = cpu.regs()[reg16::bx];
  const dos_services::handle_state* state = floor.box().dos().find(handle);
  if (state == nullptr) {
    fail(floor, vfs_error::invalid_handle);
    return;
  }

  const std::uint16_t info = device_info_word(*state);
  cpu.regs()[reg16::dx] = info;
  // DOS 3's answer, which also leaves the word in AX; DOS 2 documented AX
  // as destroyed, so a program written against either sees something it
  // is entitled to see.
  succeed_with(floor, info);
}

// --- Interrupt vectors: AH=25h, AH=35h ----------------------------------
//
// Over the real vector table, because that is where a hook actually
// lives (service_floor.h's top comment): a program that calls AH=25h and
// a program that stores four bytes at 0000:0084 itself have done the
// same thing, and these two functions exist to keep that true rather
// than to keep a table of their own beside it. Nothing here knows or
// cares whether the vector being read still points at one of our stubs.
//
// Neither function has a documented failure, and neither validates the
// vector number: every value of AL names a real four-byte entry inside
// the 1 KiB table, so there is nothing to refuse. CF is cleared the way
// every other function in this file reports success — DOS's own
// documentation says nothing about CF for either, and the one convention
// a caller here can rely on is the one the rest of this dispatcher uses.

void set_vector_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint16_t at = cpu::vector_table_offset(cpu.regs().get(reg8::al));
  cpu.write_word(cpu::vector_table_segment, at, cpu.regs()[reg16::dx]);
  cpu.write_word(cpu::vector_table_segment, static_cast<std::uint16_t>(at + 2),
                 cpu.regs()[sreg::ds]);
  succeed(floor);
}

void get_vector_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const std::uint16_t at = cpu::vector_table_offset(cpu.regs().get(reg8::al));
  cpu.regs()[reg16::bx] = cpu.read_word(cpu::vector_table_segment, at);
  cpu.regs()[sreg::es] = cpu.read_word(cpu::vector_table_segment,
                                       static_cast<std::uint16_t>(at + 2));
  succeed(floor);
}

// --- Directory searches: AH=1Ah, 4Eh, 4Fh (dos.h's top comment) --------

/// Where each field of a search record sits in the DTA: DOS 3's layout,
/// which every later DOS keeps. The first 21 bytes are DOS's own, for
/// FindNext to resume from; the rest is the answer a program reads.
namespace dta_field {
constexpr std::uint16_t drive = 0x00;
constexpr std::uint16_t pattern = 0x01;  // Eleven bytes, fcb_name.
constexpr std::uint16_t search_attributes = 0x0C;
constexpr std::uint16_t next_entry = 0x0D;  // Word.
constexpr std::uint16_t directory = 0x0F;   // Word: a cluster on a disk.
constexpr std::uint16_t reserved = 0x11;    // Four bytes.
constexpr std::uint16_t reserved_length = 4;
constexpr std::uint16_t attribute = 0x15;
constexpr std::uint16_t time = 0x16;  // Word.
constexpr std::uint16_t date = 0x18;  // Word.
constexpr std::uint16_t size = 0x1A;  // Doubleword.
constexpr std::uint16_t name = 0x1E;  // ASCIZ, at most 13 bytes.
}  // namespace dta_field

/// The attribute bits a search reports or asks for. Hidden (02h) and
/// system (04h) never occur here, because nothing in this machine can
/// set them; they are named because the mask rule is about them.
constexpr std::uint8_t attribute_hidden = 0x02;
constexpr std::uint8_t attribute_system = 0x04;
constexpr std::uint8_t attribute_volume_label = 0x08;
constexpr std::uint8_t attribute_directory = 0x10;

/// DOS's rule for the mask in CX: a plain file (no bits, read-only or
/// archive) is always found, and a hidden, system or directory entry
/// only when the mask asks for that kind. A mask of exactly 08h asks for
/// the volume label alone, and this machine's one drive has none.
[[nodiscard]] bool attribute_admits(std::uint8_t mask,
                                    std::uint8_t attribute) noexcept {
  if (mask == attribute_volume_label) {
    return false;
  }
  constexpr std::uint8_t must_ask =
      attribute_hidden | attribute_system | attribute_directory;
  return (attribute & must_ask & ~mask) == 0;
}

/// One entry a search looks at, in the form the DTA reports it.
struct search_entry {
  fcb_name fcb{};
  std::array<char, dos_name::max_length> text{};
  std::size_t length{};
  std::uint32_t size{};
  std::uint8_t attribute{};
};

[[nodiscard]] search_entry dot_entry(std::size_t dots) noexcept {
  search_entry entry;
  entry.fcb.fill(' ');
  for (std::size_t i = 0; i < dots; ++i) {
    entry.fcb[i] = '.';
    entry.text[i] = '.';
  }
  entry.length = dots;
  entry.attribute = attribute_directory;
  return entry;
}

/// The `index`-th entry a search of `directory` looks at. Below the root
/// that is `.` and `..` and then the VFS's entries in its pinned order;
/// at the root, the VFS's entries alone, as on DOS. `no_more_files` past
/// the end, and for a directory that has gone since the search began.
[[nodiscard]] vfs_result<search_entry> entry_for_search(
    const filesystem& fs, const dos_path& directory, std::size_t index) {
  const std::size_t dots = directory.is_root() ? 0 : 2;
  if (index < dots) {
    return {.value = dot_entry(index + 1), .error = vfs_error::none};
  }
  const vfs_result<directory_entry> found =
      fs.entry_at(directory, index - dots);
  if (!found.ok()) {
    return {.error = vfs_error::no_more_files};
  }
  search_entry entry;
  entry.fcb = fcb_form(found.value.name);
  const std::span<const char> text = found.value.name.text();
  for (std::size_t i = 0; i < text.size(); ++i) {
    entry.text[i] = text[i];
  }
  entry.length = text.size();
  entry.size = found.value.is_directory ? 0 : found.value.size;
  entry.attribute = found.value.is_directory ? attribute_directory : 0;
  return {.value = entry, .error = vfs_error::none};
}

/// The DTA as a place to read and write, through the bus like any other
/// guest memory.
class dta_view {
 public:
  explicit dta_view(service_floor& floor)
      : cpu_(&floor.box().processor()), at_(floor.box().dos().dta()) {}

  [[nodiscard]] std::uint8_t byte(std::uint16_t field) const {
    return cpu_->read_byte(at_.segment, offset(field));
  }
  [[nodiscard]] std::uint16_t word(std::uint16_t field) const {
    return cpu_->read_word(at_.segment, offset(field));
  }
  void put_byte(std::uint16_t field, std::uint8_t value) const {
    cpu_->write_byte(at_.segment, offset(field), value);
  }
  void put_word(std::uint16_t field, std::uint16_t value) const {
    cpu_->write_word(at_.segment, offset(field), value);
  }

 private:
  [[nodiscard]] std::uint16_t offset(std::uint16_t field) const noexcept {
    return static_cast<std::uint16_t>(at_.offset + field);
  }

  cpu::processor* cpu_;
  dos_services::far_address at_;
};

/// Look at entries from `index` on, and report the first that matches in
/// the DTA, with the index after it stored for FindNext. `no_more_files`
/// when none does; the record's own fields are left as they were.
[[nodiscard]] vfs_error continue_search(
    service_floor& floor, const filesystem& fs, const dos_path& directory,
    const search_pattern& pattern, std::uint8_t mask, std::uint16_t index) {
  for (std::size_t at = index; at < 0xFFFFU; ++at) {
    const vfs_result<search_entry> entry = entry_for_search(fs, directory, at);
    if (!entry.ok()) {
      return vfs_error::no_more_files;
    }
    if (!pattern.matches(entry.value.fcb) ||
        !attribute_admits(mask, entry.value.attribute)) {
      continue;
    }
    const dta_view dta(floor);
    dta.put_word(dta_field::next_entry, static_cast<std::uint16_t>(at + 1));
    dta.put_byte(dta_field::attribute, entry.value.attribute);
    // No timestamps in this machine (vfs.h): zero, and not a made-up day.
    dta.put_word(dta_field::time, 0);
    dta.put_word(dta_field::date, 0);
    dta.put_word(dta_field::size, low_half(entry.value.size));
    dta.put_word(static_cast<std::uint16_t>(dta_field::size + 2),
                 high_half(entry.value.size));
    for (std::size_t i = 0; i < entry.value.length; ++i) {
      dta.put_byte(static_cast<std::uint16_t>(dta_field::name + i),
                   static_cast<std::uint8_t>(entry.value.text[i]));
    }
    dta.put_byte(
        static_cast<std::uint16_t>(dta_field::name + entry.value.length), 0);
    return vfs_error::none;
  }
  return vfs_error::no_more_files;
}

void set_dta_fn(service_floor& floor) {
  const cpu::registers& regs = floor.box().processor().regs();
  floor.box().dos().set_dta(
      {.segment = regs[sreg::ds], .offset = regs[reg16::dx]});
  succeed(floor);
}

void find_first_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  dos_services& dos = floor.box().dos();
  const auto mask = static_cast<std::uint8_t>(
      floor.box().processor().regs()[reg16::cx] & 0xFFU);

  // The directory is everything up to the last separator (or a drive's `:`),
  // resolved like any other path; the pattern is what follows it.
  const raw_name raw = read_raw_name(floor);
  std::size_t split = 0;
  for (std::size_t i = 0; i < raw.length; ++i) {
    if (raw.text[i] == '\\' || raw.text[i] == '/' ||
        (i == 1 && raw.text[i] == ':')) {
      split = i + 1;
    }
  }
  const std::span<const char> whole = raw.view();
  const vfs_result<dos_path> directory =
      canonicalize(dos.current_directory(), whole.first(split));
  if (!directory.ok()) {
    // Nothing resolved, so the root and the error (read_path's rule).
    floor.report_file(file_action::find, dos_path{}, 0, directory.error);
    fail(floor, directory.error);
    return;
  }
  if (!directory.value.is_root()) {
    const vfs_result<file_stat> found = fs->stat(directory.value);
    if (!found.ok() || !found.value.is_directory) {
      floor.report_file(file_action::find, directory.value, 0,
                        vfs_error::path_not_found);
      fail(floor, vfs_error::path_not_found);
      return;
    }
  }
  const vfs_result<search_pattern> pattern =
      search_pattern::parse(whole.subspan(split));
  if (!pattern.ok()) {
    floor.report_file(file_action::find, directory.value, 0, pattern.error);
    fail(floor, pattern.error);
    return;
  }

  const std::uint16_t slot = dos.search_directory(directory.value);
  if (slot == dos_services::no_search_directory) {
    // dos.h: a full table is a stop, never a reused slot.
    floor.box().stop_unsupported_request(
        cpu::physical_address(floor.caller_cs(), floor.caller_ip()));
    return;
  }

  // The record FindNext resumes from, in DOS's own shape. The drive is
  // the one-based number the FCB functions use: C is 3.
  const dta_view dta(floor);
  dta.put_byte(dta_field::drive, static_cast<std::uint8_t>(only_drive + 1));
  for (std::size_t i = 0; i < pattern.value.fcb().size(); ++i) {
    dta.put_byte(static_cast<std::uint16_t>(dta_field::pattern + i),
                 static_cast<std::uint8_t>(pattern.value.fcb()[i]));
  }
  dta.put_byte(dta_field::search_attributes, mask);
  dta.put_word(dta_field::next_entry, 0);
  dta.put_word(dta_field::directory, slot);
  for (std::uint16_t i = 0; i < dta_field::reserved_length; ++i) {
    dta.put_byte(static_cast<std::uint16_t>(dta_field::reserved + i), 0);
  }

  const vfs_error found =
      continue_search(floor, *fs, directory.value, pattern.value, mask, 0);
  floor.report_file(file_action::find, directory.value, 0, found);
  if (found != vfs_error::none) {
    fail(floor, found);
    return;
  }
  succeed(floor);
}

void find_next_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  const dta_view dta(floor);
  // A record whose directory word names nothing this machine searched is
  // one FindFirst did not write, and DOS's answer to that is the same as
  // to a search that has run out.
  const dos_path* directory =
      floor.box().dos().searched_directory(dta.word(dta_field::directory));
  if (directory == nullptr) {
    fail(floor, vfs_error::no_more_files);
    return;
  }
  fcb_name bytes{};
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    bytes[i] = static_cast<char>(
        dta.byte(static_cast<std::uint16_t>(dta_field::pattern + i)));
  }
  const vfs_error found = continue_search(
      floor, *fs, *directory, search_pattern::from_fcb(bytes),
      dta.byte(dta_field::search_attributes), dta.word(dta_field::next_entry));
  if (found != vfs_error::none) {
    fail(floor, found);
    return;
  }
  succeed(floor);
}

// --- Exit: AH=4Ch, INT 20h -----------------------------------------------

// --- Console input -------------------------------------------------------
//
// The keystroke ring INT 16h reads (keyboard.h), a character at a time:
// a key with no character is a zero and then its scancode.

/// The next character, without waiting for one.
struct typed {
  bool any{};
  std::uint8_t character{};
};

[[nodiscard]] typed take_character(service_floor& floor) {
  dos_services& dos = floor.box().dos();
  if (const std::uint8_t second = dos.pending_scancode(); second != 0) {
    dos.set_pending_scancode(0);
    return {.any = true, .character = second};
  }
  std::uint16_t key = 0;
  if (!take_keystroke(floor.box().processor(), key)) {
    return {};
  }
  if ((key & 0xFFU) == 0) {
    dos.set_pending_scancode(static_cast<std::uint8_t>(key >> 8U));
  }
  return {.any = true, .character = static_cast<std::uint8_t>(key)};
}

/// AH=06h: a character out, or with DL=FFh one in if there is one.
void direct_console_fn(service_floor& floor) {
  cpu::registers& regs = floor.box().processor().regs();
  const std::uint8_t dl = regs.get(reg8::dl);
  if (dl != 0xFF) {
    floor.box().console().put(dl);
    regs.set(reg8::al, dl);
    return;
  }
  const typed key = take_character(floor);
  regs.set(reg8::al, key.character);
  floor.set_caller_flags(
      cpu::flag::with(floor.caller_flags(), cpu::flag::zf, !key.any));
}

/// AH=07h and 08h: the next character, waited for as INT 16h waits
/// (keyboard.cpp's `keyboard_read()`): halted at this stub, and asked
/// again at the next interrupt.
void wait_character_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  const typed key = take_character(floor);
  if (!key.any) {
    cpu.regs().set_flag(cpu::flag::if_, true);
    cpu.halt();
    return;
  }
  cpu.resume();
  cpu.regs().set(reg8::al, key.character);
}

/// AH=0Bh: FFh when a character is waiting.
void input_status_fn(service_floor& floor) {
  const bool waiting = floor.box().dos().pending_scancode() != 0 ||
                       keystroke_waiting(floor.box().processor());
  floor.box().processor().regs().set(reg8::al, waiting ? 0xFF : 0x00);
}

// --- Asking DOS about itself -----------------------------------------------

/// AH=30h: 5.00, the version the storefronts' own copies run under.
constexpr std::uint16_t dos_version = 0x0005;

void version_fn(service_floor& floor) {
  cpu::registers& regs = floor.box().processor().regs();
  regs[reg16::ax] = dos_version;
  regs[reg16::bx] = 0xFF00;
  regs[reg16::cx] = 0;
}

/// AH=0Eh. One drive, whatever is asked for; the answer is how many
/// letters DOS keeps, five unless a CONFIG.SYS says more.
constexpr std::uint8_t drive_letters = 5;

void select_drive_fn(service_floor& floor) {
  floor.box().processor().regs().set(reg8::al, drive_letters);
}

/// AH=2Fh.
void get_dta_fn(service_floor& floor) {
  const dos_services::far_address at = floor.box().dos().dta();
  cpu::registers& regs = floor.box().processor().regs();
  regs[sreg::es] = at.segment;
  regs[reg16::bx] = at.offset;
}

/// AH=54h: writes are not read back to be checked.
void get_verify_fn(service_floor& floor) {
  floor.box().processor().regs().set(reg8::al, 0);
}

/// AH=3Bh.
void change_directory_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  const vfs_result<dos_path> path = read_path(floor, file_action::find);
  if (!path.ok()) {
    fail(floor, path.error);
    return;
  }
  const vfs_error err = floor.box().dos().change_directory(*fs, path.value);
  if (err != vfs_error::none) {
    fail(floor, err);
    return;
  }
  succeed(floor);
}

/// AH=43h. This filesystem keeps no attributes: a directory is one and a
/// file has none, which is what a search says too. Setting any that would
/// show is a request it cannot honour.
void file_attributes_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  const vfs_result<dos_path> path = read_path(floor, file_action::find);
  if (!path.ok()) {
    fail(floor, path.error);
    return;
  }
  const vfs_result<file_stat> found = fs->stat(path.value);
  if (!found.ok()) {
    fail(floor, vfs_error::file_not_found);
    return;
  }
  cpu::registers& regs = floor.box().processor().regs();
  constexpr std::uint16_t attribute_archive = 0x20;
  switch (regs.get(reg8::al)) {
    case 0x00:
      regs[reg16::cx] = found.value.is_directory ? attribute_directory : 0;
      succeed(floor);
      return;
    case 0x01:
      if ((regs[reg16::cx] & ~attribute_archive) == 0) {
        succeed(floor);
        return;
      }
      break;
    default:
      break;
  }
  floor.box().stop_unsupported_request(
      cpu::physical_address(floor.caller_cs(), floor.caller_ip()));
}

/// AH=56h: DS:DX is the old name and ES:DI the new one.
void rename_fn(service_floor& floor) {
  filesystem* fs = require_vfs(floor);
  if (fs == nullptr) {
    return;
  }
  const vfs_result<dos_path> from = read_path(floor, file_action::unlink);
  if (!from.ok()) {
    fail(floor, from.error);
    return;
  }
  const cpu::registers& regs = floor.box().processor().regs();
  const raw_name raw = read_raw_name(floor, regs[sreg::es], regs[reg16::di]);
  const vfs_result<dos_path> to =
      canonicalize(floor.box().dos().current_directory(), raw.view());
  if (!to.ok()) {
    fail(floor, to.error);
    return;
  }
  const vfs_error err = rename_file(*fs, from.value, to.value);
  floor.report_file(file_action::unlink, from.value, 0, err);
  floor.report_file(file_action::create, to.value, 0, err);
  if (err != vfs_error::none) {
    fail(floor, err);
    return;
  }
  succeed(floor);
}

/// AH=29h: a name out of a command line, into a file control block.
/// DS:SI is the text and comes back past the name; ES:DI is the block.
void parse_name_fn(service_floor& floor) {
  cpu::processor& cpu = floor.box().processor();
  cpu::registers& regs = cpu.regs();
  const std::uint8_t options = regs.get(reg8::al);
  const std::uint16_t segment = regs[sreg::ds];
  const std::uint16_t start = regs[reg16::si];
  std::uint16_t at = start;
  // Text that goes on for a whole segment has no end to find, and is
  // taken to end there.
  constexpr std::uint16_t longest = 0xFFF0;
  const auto peek = [&](std::uint16_t ahead = 0) {
    if (static_cast<std::uint16_t>(at - start) >= longest) {
      return '\0';
    }
    return static_cast<char>(
        cpu.read_byte(segment, static_cast<std::uint16_t>(at + ahead)));
  };
  const auto is_blank = [](char c) { return c == ' ' || c == '\t'; };
  const auto is_separator = [](char c) {
    constexpr std::string_view separators{":.;,=+"};
    return separators.find(c) != std::string_view::npos;
  };
  const auto ends_name = [&](char c) {
    constexpr std::string_view enders{"/\"[]<>|"};
    return static_cast<unsigned char>(c) <= ' ' || is_separator(c) ||
           enders.find(c) != std::string_view::npos;
  };

  while (is_blank(peek())) {
    ++at;
  }
  if ((options & 0x01U) != 0 && is_separator(peek())) {
    ++at;
    while (is_blank(peek())) {
      ++at;
    }
  }

  const std::uint16_t block_segment = regs[sreg::es];
  const std::uint16_t block = regs[reg16::di];
  std::uint8_t answer = 0;
  const auto put = [&](std::uint16_t field, std::uint8_t value) {
    cpu.write_byte(block_segment, static_cast<std::uint16_t>(block + field),
                   value);
  };
  const auto upper = [](char c) {
    return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
  };

  if (peek(1) == ':' && !ends_name(peek())) {
    const char letter = upper(peek());
    const auto drive = static_cast<std::uint8_t>(letter - 'A' + 1);
    put(0, drive);
    if (drive != only_drive + 1) {
      answer = 0xFF;
    }
    at = static_cast<std::uint16_t>(at + 2);
  } else if ((options & 0x02U) == 0) {
    put(0, 0);
  }

  // Eight characters of name, then three of extension; `*` is question
  // marks to the end of its field.
  const auto field = [&](std::uint16_t from, std::uint16_t width,
                         std::uint8_t keep) {
    std::uint16_t filled = 0;
    char fill = ' ';
    const bool present = !ends_name(peek());
    while (!ends_name(peek())) {
      const char c = upper(peek());
      ++at;
      if (c == '*') {
        fill = '?';
        answer = answer == 0 ? 1 : answer;
      } else if (filled < width && fill != '?') {
        if (c == '?') {
          answer = answer == 0 ? 1 : answer;
        }
        put(static_cast<std::uint16_t>(from + filled++),
            static_cast<std::uint8_t>(c));
      }
    }
    if (!present && (options & keep) != 0) {
      return;
    }
    for (; filled < width; ++filled) {
      put(static_cast<std::uint16_t>(from + filled),
          static_cast<std::uint8_t>(fill));
    }
  };
  field(1, 8, 0x04);
  if (peek() == '.') {
    ++at;
    field(9, 3, 0x08);
  } else if ((options & 0x08U) == 0) {
    for (std::uint16_t i = 9; i < 12; ++i) {
      put(i, ' ');
    }
  }

  regs[reg16::si] = at;
  regs.set(reg8::al, answer);
}

// --- Memory and processes (process.h) -----------------------------------
//
// Only in a run a batch file started. A run of one program has no memory
// blocks and no parent, and a program that asks for them there is asking
// for something this machine has not built.

[[nodiscard]] process_table* require_processes(service_floor& floor) {
  process_table& processes = floor.box().processes();
  if (!processes.active()) {
    floor.box().stop_unimplemented_function(
        cpu::physical_address(floor.caller_cs(), floor.caller_ip()));
    return nullptr;
  }
  return &processes;
}

/// AH=48h.
void allocate_fn(service_floor& floor) {
  const process_table* processes = require_processes(floor);
  if (processes == nullptr) {
    return;
  }
  cpu::registers& regs = floor.box().processor().regs();
  const memory_grant got = process_table::allocate(
      floor.box(), processes->current(), regs[reg16::bx]);
  if (!got.ok()) {
    regs[reg16::bx] = got.largest;
    fail(floor, got.error);
    return;
  }
  succeed_with(floor, got.segment);
}

/// AH=49h.
void release_fn(service_floor& floor) {
  if (require_processes(floor) == nullptr) {
    return;
  }
  const std::uint16_t error = process_table::release(
      floor.box(), floor.box().processor().regs()[sreg::es]);
  if (error != 0) {
    fail(floor, error);
    return;
  }
  succeed(floor);
}

/// AH=4Ah.
void resize_fn(service_floor& floor) {
  if (require_processes(floor) == nullptr) {
    return;
  }
  cpu::registers& regs = floor.box().processor().regs();
  const memory_grant got =
      process_table::resize(floor.box(), regs[sreg::es], regs[reg16::bx]);
  if (!got.ok()) {
    regs[reg16::bx] = got.largest;
    fail(floor, got.error);
    return;
  }
  succeed_with(floor, got.segment);
}

/// AX=4B00h: load and run, DS:DX the name and ES:BX the block that says
/// with what. The other subfunctions load without running.
void exec_fn(service_floor& floor) {
  process_table* processes = require_processes(floor);
  if (processes == nullptr) {
    return;
  }
  cpu::processor& cpu = floor.box().processor();
  if (cpu.regs().get(reg8::al) != 0x00) {
    floor.box().stop_unsupported_request(
        cpu::physical_address(floor.caller_cs(), floor.caller_ip()));
    return;
  }
  if (require_vfs(floor) == nullptr) {
    return;
  }
  const vfs_result<dos_path> path = read_path(floor, file_action::exec);
  if (!path.ok()) {
    fail(floor, path.error);
    return;
  }

  const std::uint16_t segment = cpu.regs()[sreg::es];
  const std::uint16_t block = cpu.regs()[reg16::bx];
  const auto word = [&](std::uint16_t field) {
    return cpu.read_word(segment, static_cast<std::uint16_t>(block + field));
  };

  std::array<char, psp::command_tail_max_length> tail{};
  const std::uint16_t tail_at = word(2);
  const std::uint16_t tail_segment = word(4);
  const std::size_t tail_length =
      std::min<std::size_t>(cpu.read_byte(tail_segment, tail_at), tail.size());
  for (std::size_t i = 0; i < tail_length; ++i) {
    tail[i] = static_cast<char>(cpu.read_byte(
        tail_segment, static_cast<std::uint16_t>(tail_at + 1 + i)));
  }

  constexpr std::size_t fcb_length = 16;
  std::array<std::array<std::uint8_t, fcb_length>, 2> fcbs{};
  for (std::size_t n = 0; n < fcbs.size(); ++n) {
    const std::uint16_t at = word(static_cast<std::uint16_t>(6 + n * 4));
    const std::uint16_t from = word(static_cast<std::uint16_t>(8 + n * 4));
    for (std::size_t i = 0; i < fcb_length; ++i) {
      fcbs[n][i] = cpu.read_byte(from, static_cast<std::uint16_t>(at + i));
    }
  }

  const std::uint16_t error = processes->exec(
      floor.box(), {.program = path.value,
                    .tail = std::span<const char>(tail).first(tail_length),
                    .environment = word(0),
                    .first_fcb = fcbs[0],
                    .second_fcb = fcbs[1]});
  if (error != 0) {
    floor.report_file(file_action::exec, path.value, 0,
                      vfs_error::file_not_found);
    fail(floor, error);
  }
  // On success the registers are the new program's, and its stack is not
  // one to write a carry flag into.
}

/// AH=4Dh.
void exit_status_fn(service_floor& floor) {
  process_table* processes = require_processes(floor);
  if (processes == nullptr) {
    return;
  }
  succeed_with(floor, processes->take_exit_status());
}

/// AH=33h: whether DOS looks for Ctrl-Break at every call or only at the
/// console's. This one looks at the console's, which is what a program
/// that turns the wider check off is asking for; one that turns it on is
/// refused.
void break_check_fn(service_floor& floor) {
  cpu::registers& regs = floor.box().processor().regs();
  switch (regs.get(reg8::al)) {
    case 0x00:
      regs.set(reg8::dl, 0);
      return;
    case 0x01:
      if (regs.get(reg8::dl) == 0) {
        return;
      }
      break;
    default:
      break;
  }
  floor.box().stop_unsupported_request(regs[reg16::ax]);
}

/// AH=51h and 62h.
void current_process_fn(service_floor& floor) {
  const process_table* processes = require_processes(floor);
  if (processes == nullptr) {
    return;
  }
  floor.box().processor().regs()[reg16::bx] = processes->current();
}

/// AH=31h and INT 27h: end, and leave `paragraphs` behind.
void stay_resident(service_floor& floor, std::uint8_t code,
                   std::uint16_t paragraphs) {
  process_table* processes = require_processes(floor);
  if (processes == nullptr) {
    return;
  }
  processes->exit(floor.box(), code, exit_kind::resident, paragraphs);
}

void int27_resident(service_floor& floor, std::uint8_t /*vector*/) {
  const std::uint32_t bytes = floor.box().processor().regs()[reg16::dx];
  stay_resident(floor, 0,
                static_cast<std::uint16_t>((bytes + paragraph_size - 1U) /
                                           paragraph_size));
}

/// INT 2Fh, the multiplex: nobody else is resident, so nobody answers and
/// the registers come back as they went in.
void int2f_multiplex(service_floor& floor, std::uint8_t vector) {
  floor.box().notice_absent_driver(
      vector, floor.box().processor().regs().get(reg8::al));
}

/// INT 11h: the equipment word the BIOS keeps at 40:10, which is written
/// only for a run a batch file starts.
void int11_equipment(service_floor& floor, std::uint8_t /*vector*/) {
  if (require_processes(floor) == nullptr) {
    return;
  }
  cpu::processor& cpu = floor.box().processor();
  cpu.regs()[reg16::ax] = cpu.read_word(bda::segment, bda::equipment);
}

void terminate(service_floor& floor, std::uint8_t code) {
  if (process_table& processes = floor.box().processes(); processes.active()) {
    processes.exit(floor.box(), code, exit_kind::normal);
    return;
  }
  // DOS closes what an ending program left open (dos.h, `close_files()`).
  if (filesystem* fs = floor.box().vfs(); fs != nullptr) {
    floor.box().dos().close_files(*fs);
  }
  floor.box().dos().record_exit(code);
  floor.box().exit_program(code);
}

// --- The dispatcher itself -----------------------------------------------

void int21_dispatch(service_floor& floor, std::uint8_t /*vector*/) {
  const std::uint8_t ah = floor.box().processor().regs().get(reg8::ah);
  switch (ah) {
    case 0x02:
      console_char_out(floor);
      return;
    case 0x06:
      direct_console_fn(floor);
      return;
    case 0x07:
    case 0x08:
      wait_character_fn(floor);
      return;
    case 0x09:
      print_string(floor);
      return;
    case 0x0B:
      input_status_fn(floor);
      return;
    case 0x0E:
      select_drive_fn(floor);
      return;
    case 0x19:
      current_drive_fn(floor);
      return;
    case 0x1A:
      set_dta_fn(floor);
      return;
    case 0x25:
      set_vector_fn(floor);
      return;
    case 0x29:
      parse_name_fn(floor);
      return;
    case 0x2A:
      get_date_fn(floor);
      return;
    case 0x2C:
      get_time_fn(floor);
      return;
    case 0x2F:
      get_dta_fn(floor);
      return;
    case 0x30:
      version_fn(floor);
      return;
    case 0x31:
      stay_resident(floor, floor.box().processor().regs().get(reg8::al),
                    floor.box().processor().regs()[reg16::dx]);
      return;
    case 0x33:
      break_check_fn(floor);
      return;
    case 0x35:
      get_vector_fn(floor);
      return;
    case 0x36:
      free_space_fn(floor);
      return;
    case 0x39:
      mkdir_fn(floor);
      return;
    case 0x3B:
      change_directory_fn(floor);
      return;
    case 0x3C:
      create_fn(floor);
      return;
    case 0x3D:
      open_fn(floor);
      return;
    case 0x3E:
      close_fn(floor);
      return;
    case 0x3F:
      read_fn(floor);
      return;
    case 0x40:
      write_fn(floor);
      return;
    case 0x41:
      unlink_fn(floor);
      return;
    case 0x42:
      seek_fn(floor);
      return;
    case 0x43:
      file_attributes_fn(floor);
      return;
    case 0x44:
      ioctl_fn(floor);
      return;
    case 0x47:
      get_current_directory_fn(floor);
      return;
    case 0x48:
      allocate_fn(floor);
      return;
    case 0x49:
      release_fn(floor);
      return;
    case 0x4A:
      resize_fn(floor);
      return;
    case 0x4B:
      exec_fn(floor);
      return;
    case 0x4C:
      terminate(floor, floor.box().processor().regs().get(reg8::al));
      return;
    case 0x4D:
      exit_status_fn(floor);
      return;
    case 0x4E:
      find_first_fn(floor);
      return;
    case 0x4F:
      find_next_fn(floor);
      return;
    case 0x51:
    case 0x62:
      current_process_fn(floor);
      return;
    case 0x54:
      get_verify_fn(floor);
      return;
    case 0x56:
      rename_fn(floor);
      return;
    default:
      // Every other AH — 2Bh/2Dh (date/time setters) included, deferred
      // on purpose (dos.h's top comment) — refuses exactly as an
      // unbacked vector would (PLAN.md §3). The vector-level trace
      // service_floor::call() already logged AX and the caller's CS:IP
      // before this dispatcher ever ran; this is the stop that goes with
      // it.
      floor.box().stop_unimplemented_function(
          cpu::physical_address(floor.caller_cs(), floor.caller_ip()));
  }
}

void int20_terminate(service_floor& floor, std::uint8_t /*vector*/) {
  terminate(floor, 0);  // INT 20h has no exit code of its own.
}

}  // namespace

void install_dos_services(service_floor& floor) {
  floor.provide(0x20, &int20_terminate);
  floor.provide(0x21, &int21_dispatch);
  floor.provide(0x11, &int11_equipment);
  floor.provide(0x27, &int27_resident);
  floor.provide(0x2F, &int2f_multiplex);
  // The vector named here is 0x21, not 0x23: this continuation belongs to
  // the INT 21h call it finishes closing out, the same way the timer's
  // continuation is filed under the timer vector rather than under 1Ch,
  // the vector that actually returns into it (service_floor.h).
  floor.provide_continuation(break_continuation_slot, 0x21,
                             &break_continuation_done);
}

}  // namespace amberfolio::machine
