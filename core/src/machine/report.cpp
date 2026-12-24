// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/machine/report.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/cpu/diagnostics.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/trace.h"

namespace amberfolio::machine {
namespace {

/// A bounded writer over the caller's buffer.
///
/// <cstdio> is not used here for the reason the hosts state at their own
/// tops and one more besides: `snprintf` would be one call per field with
/// a running offset the caller has to get right every time, and the
/// truncation rule would then live in four places instead of one. This is
/// a dozen lines and it cannot overrun: every `put` checks, and the
/// terminator is written by `finish()` from a position that is always
/// inside the buffer.
class writer {
 public:
  explicit writer(std::span<char> out) noexcept : out_(out) {}

  void put(char c) noexcept {
    // One short of the size, always: the last byte belongs to the
    // terminator, so that a buffer that filled up is still a C string.
    if (out_.empty() || used_ + 1 >= out_.size()) {
      return;
    }
    out_[used_++] = c;
  }

  void text(const char* s) noexcept {
    for (const char* c = s; *c != '\0'; ++c) {
      put(*c);
    }
  }

  /// `digits` hexadecimal characters, upper case, zero-padded — the
  /// spelling every address and register in this codebase is written in.
  void hex(std::uint32_t value, unsigned digits) noexcept {
    constexpr std::array<char, 16> table = {'0', '1', '2', '3', '4', '5',
                                            '6', '7', '8', '9', 'A', 'B',
                                            'C', 'D', 'E', 'F'};
    for (unsigned i = digits; i > 0; --i) {
      put(table[(value >> ((i - 1) * 4u)) & 0x0Fu]);
    }
  }

  void number(std::uint64_t value) noexcept {
    // Twenty digits is the widest a 64-bit value can be, so the scratch
    // array cannot overflow whatever the caller passes.
    std::array<char, 20> digits{};
    std::size_t count = 0;
    do {
      digits[count++] = static_cast<char>('0' + (value % 10u));
      value /= 10u;
    } while (value != 0);
    while (count > 0) {
      put(digits[--count]);
    }
  }

  /// `SSSS:OOOO`, the way a segmented address is written everywhere else
  /// in the tree.
  void far_address(std::uint16_t segment, std::uint16_t offset) noexcept {
    hex(segment, 4);
    put(':');
    hex(offset, 4);
  }

  void text(std::string_view s) noexcept {
    for (const char c : s) {
      put(c);
    }
  }

  /// `amberfolio: KIND `, the opening of every line this file writes.
  /// The prefix is part of the format and not a host's decoration (see
  /// the top of report.h), and the kind is what a reader greps for.
  void line_start(const char* kind) noexcept {
    text("amberfolio: ");
    text(kind);
    put(' ');
  }

  void line_start() noexcept { line_start("stop"); }

  void end_line() noexcept { put('\n'); }

  [[nodiscard]] std::size_t finish() noexcept {
    if (!out_.empty()) {
      out_[used_] = '\0';
    }
    return used_;
  }

 private:
  std::span<char> out_;
  std::size_t used_{};
};

/// The `next=` line: the one thing to widen, named by the machine.
///
/// Only the stops a program can *cause* get one. A conflicting claim is a
/// mistake in how the machine was wired (diagnostics.h) and a program
/// that exited has asked for nothing; neither belongs on a worklist of
/// services to implement, and printing a line for them would put two
/// non-entries at the top of every M3 boot log.
void write_worklist(writer& out, const machine& box) {
  const stop_record& stop = box.stop();
  const service_call* call = box.last_service_call();

  switch (stop.reason) {
    case stop_reason::unimplemented_service:
    case stop_reason::unsupported_request:
      if (call == nullptr) {
        return;
      }
      out.line_start();
      out.text("next=INT ");
      out.hex(call->vector, 2);
      out.text("h AH=");
      out.hex(call->function(), 2);
      out.text("h AL=");
      out.hex(static_cast<std::uint8_t>(call->ax & 0xFFu), 2);
      out.text("h");
      out.end_line();
      return;

    case stop_reason::unimplemented_device: {
      out.line_start();
      out.text("next=device ");
      // A device's fault names a port or a physical address, and there is
      // nothing in the record that distinguishes them — device.h leaves
      // that to the device. Printed as the number it is, five digits
      // wide, so a port (0000-FFFF) and an address are both legible and
      // neither is dressed up as the other.
      out.hex(stop.at, 5);
      const device_stop* fault = box.last_device_stop();
      if (fault != nullptr) {
        out.text(" detail=");
        out.hex(fault->detail, 2);
      }
      out.end_line();
      return;
    }

    case stop_reason::processor: {
      const cpu::stop_record& refused = box.processor().stop();
      out.line_start();
      out.text("next=opcode ");
      out.hex(refused.opcode, 2);
      if (refused.extension != cpu::no_extension) {
        out.text(" ext=");
        out.hex(refused.extension, 1);
      }
      out.end_line();
      return;
    }

    case stop_reason::none:
    case stop_reason::conflicting_claim:
    case stop_reason::program_exited:
      return;
  }
}

}  // namespace

const char* stop_reason_name(stop_reason reason) noexcept {
  switch (reason) {
    case stop_reason::none:
      return "none";
    case stop_reason::processor:
      return "processor";
    case stop_reason::unimplemented_service:
      return "unimplemented_service";
    case stop_reason::conflicting_claim:
      return "conflicting_claim";
    case stop_reason::unimplemented_device:
      return "unimplemented_device";
    case stop_reason::program_exited:
      return "program_exited";
    case stop_reason::unsupported_request:
      return "unsupported_request";
  }
  return "unknown";
}

const char* run_end_name(run_end how) noexcept {
  switch (how) {
    case run_end::stopped:
      return "stopped";
    case run_end::step_budget:
      return "step_budget";
    case run_end::tick_budget:
      return "tick_budget";
    case run_end::host_quit:
      return "host_quit";
  }
  return "unknown";
}

const char* notice_kind_name(notice_kind what) noexcept {
  switch (what) {
    case notice_kind::unmapped_memory_read:
      return "unmapped_memory_read";
    case notice_kind::unmapped_memory_write:
      return "unmapped_memory_write";
    case notice_kind::rom_write:
      return "rom_write";
    case notice_kind::unclaimed_port_read:
      return "unclaimed_port_read";
    case notice_kind::unclaimed_port_write:
      return "unclaimed_port_write";
    case notice_kind::video_write_before_mode_set:
      return "video_write_before_mode_set";
    case notice_kind::undisplayable_video_mode:
      return "undisplayable_video_mode";
    case notice_kind::absent_driver_called:
      return "absent_driver_called";
  }
  return "unknown";
}

const char* file_action_name(file_action what) noexcept {
  switch (what) {
    case file_action::open:
      return "open";
    case file_action::create:
      return "create";
    case file_action::mkdir:
      return "mkdir";
    case file_action::unlink:
      return "unlink";
    case file_action::close:
      return "close";
    case file_action::find:
      return "find";
    case file_action::exec:
      return "exec";
  }
  return "unknown";
}

const char* vfs_error_name(vfs_error error) noexcept {
  switch (error) {
    case vfs_error::none:
      return "none";
    case vfs_error::file_not_found:
      return "file_not_found";
    case vfs_error::path_not_found:
      return "path_not_found";
    case vfs_error::too_many_open_files:
      return "too_many_open_files";
    case vfs_error::access_denied:
      return "access_denied";
    case vfs_error::invalid_handle:
      return "invalid_handle";
    case vfs_error::invalid_drive:
      return "invalid_drive";
    case vfs_error::no_more_files:
      return "no_more_files";
    case vfs_error::directory_full:
      return "directory_full";
  }
  return "unknown";
}

std::size_t format_dos_path(const dos_path& path, std::span<char> out) {
  // Counted whether or not it fits, and truncated rather than refused:
  // the two report writers above answer the length the caller would have
  // needed, and a path in a log line is worth having in part.
  std::size_t written = 0;
  const auto put = [&](char c) {
    if (written + 1 < out.size()) {
      out[written] = c;
    }
    ++written;
  };
  if (path.is_root()) {
    put('\\');
  }
  for (std::size_t i = 0; i < path.depth(); ++i) {
    put('\\');
    for (const char c : path.component(i).text()) {
      put(c);
    }
  }
  if (!out.empty()) {
    out[written < out.size() ? written : out.size() - 1] = '\0';
  }
  return written;
}

const char* cpu_stop_reason_name(cpu::stop_reason reason) noexcept {
  switch (reason) {
    case cpu::stop_reason::none:
      return "none";
    case cpu::stop_reason::unimplemented_opcode:
      return "unimplemented_opcode";
    case cpu::stop_reason::prefix_chain_too_long:
      return "prefix_chain_too_long";
  }
  return "unknown";
}

// --- The live account -------------------------------------------------
//
// One line per record, each the sentence the SDL host printed before
// M4-W1 (#108) moved it here, character for character — the smoke checks
// and every boot log written down in an issue read the old spellings, and
// a line that changed shape while being centralized would invalidate all
// of them at once for no gain.

std::size_t format_diagnostic(const notice& what, std::span<char> out) {
  // Named rather than numbered, and with the byte and the caller: a
  // number is a thing the reader has to go and look up, on the one line
  // whose whole purpose is to be read.
  writer w(out);
  w.line_start("notice");
  w.text(notice_kind_name(what.what));
  w.text(" at ");
  w.hex(what.at, 5);
  w.text(" value=");
  w.hex(what.value, 2);
  w.text(" from=");
  w.far_address(what.cs, what.ip);
  w.end_line();
  return w.finish();
}

std::size_t format_diagnostic(const service_call& call, std::span<char> out) {
  writer w(out);
  w.line_start("call");
  w.text("INT");
  w.hex(call.vector, 2);
  w.text(" ax=");
  w.hex(call.ax, 4);
  w.text(" from=");
  w.far_address(call.caller_cs, call.caller_ip);
  w.put(' ');
  w.text(call.outcome == service_outcome::handled ? "handled"
                                                  : "unimplemented");
  w.end_line();
  return w.finish();
}

std::size_t format_diagnostic(const file_event& event, std::span<char> out) {
  writer w(out);
  w.line_start("file");
  w.text(file_action_name(event.what));
  w.put(' ');
  std::array<char, dos_path_capacity> path{};
  format_dos_path(event.path, path);
  w.text(path.data());
  w.text(" handle=");
  w.hex(event.handle, 4);
  w.put(' ');
  w.text(vfs_error_name(event.error));
  w.text(" from=");
  w.far_address(event.caller_cs, event.caller_ip);
  w.end_line();
  return w.finish();
}

std::size_t format_diagnostic(const stop_record& stop, std::span<char> out) {
  if (stop.reason == stop_reason::program_exited) {
    // Nothing, and say so with a zero — see report.h. The buffer is still
    // terminated, so a caller that logs unconditionally logs an empty
    // string rather than whatever was in its array.
    if (!out.empty()) {
      out[0] = '\0';
    }
    return 0;
  }
  // Deliberately terse: the full account is the stop report, and the same
  // fact printed twice in two shapes is how a reader comes to trust the
  // wrong one.
  writer w(out);
  w.line_start("machine");
  w.text("stopped, ");
  w.text(stop_reason_name(stop.reason));
  w.text(" at ");
  w.hex(stop.at, 5);
  w.end_line();
  return w.finish();
}

std::size_t format_diagnostic(const cpu::stop_record& stop,
                              std::span<char> out) {
  writer w(out);
  w.line_start("cpu");
  w.text("stopped on opcode ");
  w.hex(stop.opcode, 2);
  w.text(" at ");
  w.far_address(stop.cs, stop.ip);
  w.end_line();
  return w.finish();
}

std::size_t format_diagnostic(const device_stop& stop, std::span<char> out) {
  writer w(out);
  w.line_start("device");
  w.text("declined ");
  w.hex(stop.at, 5);
  w.text(" detail=");
  w.hex(stop.detail, 2);
  w.text(" from=");
  w.far_address(stop.cs, stop.ip);
  w.end_line();
  return w.finish();
}

std::size_t format_diagnostic(const seam_event& event, std::span<char> out) {
  // Every transition, always: a seam going on, arming, or staying inert
  // is the one kind of line a boot log must never lose, because it is the
  // difference between a plain machine and an enhanced one (seam.h).
  // Short, so the reason reads as the line.
  writer w(out);
  w.line_start("seam");
  w.text(event.id);
  w.put(' ');
  w.text(seam_event_kind_name(event.kind));
  if (event.reason != seam_reason::none) {
    w.put(' ');
    w.text(seam_reason_name(event.reason));
  }
  w.end_line();
  return w.finish();
}

std::size_t format_stop_report(const machine& box, run_end how,
                               std::span<char> out) {
  writer w(out);

  const stop_record& stop = box.stop();
  const cpu::registers& regs = box.processor().regs();

  // The headline. `reason=` is the machine's own word when the machine is
  // what ended the run, and the host's when it is not — one field, so a
  // reader (and a grep) has one place to look for "why did this end".
  w.line_start();
  w.text("reason=");
  w.text(how == run_end::stopped ? stop_reason_name(stop.reason)
                                 : run_end_name(how));
  w.text(" steps=");
  w.number(box.steps());
  w.text(" ticks=");
  w.number(box.time());
  w.text(" frames=");
  w.number(box.display().generation());
  w.text(" cs=");
  w.hex(regs[cpu::sreg::cs], 4);
  w.text(" ip=");
  w.hex(regs.ip, 4);
  w.text(" at=");
  w.hex(stop.at, 5);
  w.end_line();

  // The service call, when there has been one. Printed on every report
  // rather than only on a service stop: on a hang it is the last thing
  // the program asked its operating system for, which is very often the
  // whole clue, and it costs one line.
  if (const service_call* call = box.last_service_call(); call != nullptr) {
    w.line_start();
    w.text("call=INT");
    w.hex(call->vector, 2);
    w.text(" ah=");
    w.hex(call->function(), 2);
    w.text(" al=");
    w.hex(static_cast<std::uint8_t>(call->ax & 0xFFu), 2);
    w.text(" ax=");
    w.hex(call->ax, 4);
    w.text(" from=");
    w.far_address(call->caller_cs, call->caller_ip);
    w.text(" outcome=");
    w.text(call->outcome == service_outcome::handled ? "handled"
                                                     : "unimplemented");
    w.end_line();
  }

  if (const device_stop* fault = box.last_device_stop(); fault != nullptr) {
    w.line_start();
    w.text("device=");
    w.hex(fault->at, 5);
    w.text(" detail=");
    w.hex(fault->detail, 2);
    w.text(" from=");
    w.far_address(fault->cs, fault->ip);
    w.end_line();
  }

  if (stop.reason == stop_reason::processor) {
    const cpu::stop_record& refused = box.processor().stop();
    w.line_start();
    w.text("cpu=");
    w.text(cpu_stop_reason_name(refused.reason));
    w.text(" opcode=");
    w.hex(refused.opcode, 2);
    w.text(" ext=");
    w.hex(refused.extension, 2);
    w.text(" from=");
    w.far_address(refused.cs, refused.ip);
    w.end_line();
  }

  if (stop.reason == stop_reason::program_exited) {
    w.line_start();
    w.text("exit=");
    w.number(stop.exit_code);
    w.end_line();
  }

  write_worklist(w, box);

  return w.finish();
}

std::size_t format_trace_report(const machine& box, std::span<char> out) {
  writer w(out);
  const trace_ring& ring = box.trace();

  if (!ring.enabled() && ring.steps_seen() == 0) {
    w.line_start();
    w.text("trace=off\n");
    return w.finish();
  }

  w.line_start();
  w.text("trace=on steps_seen=");
  w.number(ring.steps_seen());
  w.text(" kept=");
  w.number(ring.step_count());
  w.text(" calls_seen=");
  w.number(ring.calls_seen());
  w.text(" kept=");
  w.number(ring.call_count());
  w.text(" files_seen=");
  w.number(ring.files_seen());
  w.text(" kept=");
  w.number(ring.file_count());
  w.end_line();

  // Files first, for the reason the calls come before the steps, one
  // further along: they are the rarest entries and the only ones that
  // name anything (#121). A call line says `INT21 ax=3D00`; these say
  // which file, and what DOS was about to answer with — which is the
  // difference between a run that opened what it meant to and one that
  // has been asking for a file that is not there.
  for (std::size_t i = 0; i < ring.file_count(); ++i) {
    const file_event event = ring.file_at(i);
    w.line_start();
    w.text("trace file=");
    w.text(file_action_name(event.what));
    w.put(' ');
    std::array<char, dos_path_capacity> path{};
    format_dos_path(event.path, path);
    w.text(path.data());
    w.text(" handle=");
    w.hex(event.handle, 4);
    w.put(' ');
    w.text(vfs_error_name(event.error));
    w.text(" from=");
    w.far_address(event.caller_cs, event.caller_ip);
    w.end_line();
  }

  // Calls next. There are fewer of them than steps, they carry the most
  // meaning per line, and a reader who only reads the top of the block
  // should be reading those rather than three hundred addresses.
  for (std::size_t i = 0; i < ring.call_count(); ++i) {
    const service_call call = ring.call_at(i);
    w.line_start();
    w.text("trace call=INT");
    w.hex(call.vector, 2);
    w.text(" ax=");
    w.hex(call.ax, 4);
    w.text(" from=");
    w.far_address(call.caller_cs, call.caller_ip);
    w.text(" outcome=");
    w.text(call.outcome == service_outcome::handled ? "handled"
                                                    : "unimplemented");
    w.end_line();
  }

  // Then the steps, oldest first, numbered by the absolute step they
  // were: a reader comparing two runs wants to know that this is step
  // 8,411,750 and not "the fiftieth line of the block".
  const std::uint64_t oldest = ring.steps_seen() - ring.step_count();
  for (std::size_t i = 0; i < ring.step_count(); ++i) {
    const trace_step where = ring.step_at(i);
    w.line_start();
    w.text("trace step=");
    w.number(oldest + i);
    w.text(" at=");
    w.far_address(where.cs, where.ip);
    w.end_line();
  }

  return w.finish();
}

}  // namespace amberfolio::machine
