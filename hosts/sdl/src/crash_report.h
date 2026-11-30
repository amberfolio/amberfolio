// SPDX-License-Identifier: AGPL-3.0-only
//
// What this host says when the processor ends it (#654).
//
// A replay is deterministic in the core, so a host that dies on one run
// of a recording and verifies on the next fifteen has died of something
// of its own, and the only witness is the process that is going away. A
// host that says nothing then leaves an exit status and a guess.
//
// So an unhandled fault is reported on stderr before the process ends:
// what it was, and where, as module and offset down the stack that was
// running. Offsets, because that is what is still true of a build with no
// symbols beside it, and a linker's map turns one into a function.
//
// Nothing here changes how the process ends. The fault goes on to
// whatever would have had it, and the exit status is the one it always
// was; this only gets a few lines out first.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace amberfolio::sdl {

/// A fault as the system reports one.
struct crash_fault {
  /// The exception's code: `0xC0000005` is an access violation.
  std::uint32_t code{};
  /// Whether the two fields below say anything. They do for an access
  /// violation and for a page that could not be brought in.
  bool has_access{};
  /// What was being done at `address`: 0 a read, 1 a write, 8 an
  /// execution.
  std::uint64_t access{};
  std::uint64_t address{};
};

/// The name of a fault's code, or nothing for one this host has no word
/// for. A reader gets the number either way.
[[nodiscard]] std::string_view fault_name(std::uint32_t code) noexcept;

/// The fault in words, into `out`: `access violation reading
/// 0x0000000000000010 (0xC0000005)`. Returns what it wrote, which never
/// includes a terminator and never exceeds `out`.
///
/// Into a caller's buffer, here and below, because the caller is a
/// process whose heap may be the thing that is broken.
[[nodiscard]] std::string_view describe_fault(
    std::span<char> out, const crash_fault& fault) noexcept;

/// A code address as the module it is in and its offset there:
/// `amberfolio.exe+0x1A2B3C`. An address in no module is the address.
[[nodiscard]] std::string_view describe_frame(std::span<char> out,
                                              std::string_view module,
                                              std::uint64_t offset) noexcept;

/// From here on, an unhandled fault is reported before the process ends.
///
/// On Windows. Elsewhere this does nothing, because there the system
/// already says which signal it was and keeps a core file where it is
/// asked to.
void install_crash_report() noexcept;

}  // namespace amberfolio::sdl
