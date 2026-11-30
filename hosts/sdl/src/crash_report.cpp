// SPDX-License-Identifier: AGPL-3.0-only

#include "crash_report.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string_view>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace amberfolio::sdl {

namespace {

/// What `std::snprintf` put in `out`, as the text that is really there:
/// it returns what it *would* have written, which is more than the
/// buffer when the buffer was too small.
[[nodiscard]] std::string_view written(std::span<char> out, int said) noexcept {
  if (out.empty() || said <= 0) {
    return {};
  }
  const std::size_t room = out.size() - 1;
  return {out.data(), std::min(static_cast<std::size_t>(said), room)};
}

}  // namespace

std::string_view fault_name(std::uint32_t code) noexcept {
  switch (code) {
    case 0xC0000005U:
      return "access violation";
    case 0xC0000006U:
      return "page could not be read in";
    case 0xC000001DU:
      return "illegal instruction";
    case 0xC000008CU:
      return "array bounds exceeded";
    case 0xC0000094U:
      return "integer division by zero";
    case 0xC0000096U:
      return "privileged instruction";
    case 0xC00000FDU:
      return "stack overflow";
    case 0x80000002U:
      return "misaligned access";
    case 0x80000003U:
      return "breakpoint";
    default:
      return {};
  }
}

std::string_view describe_fault(std::span<char> out,
                                const crash_fault& fault) noexcept {
  const std::string_view name = fault_name(fault.code);
  const auto code = static_cast<unsigned long>(fault.code);
  if (fault.has_access) {
    const char* const doing = fault.access == 1   ? "writing"
                              : fault.access == 8 ? "executing"
                                                  : "reading";
    return written(
        out,
        std::snprintf(out.data(), out.size(), "%.*s %s 0x%016llX (0x%08lX)",
                      static_cast<int>(name.size()), name.data(), doing,
                      static_cast<unsigned long long>(fault.address), code));
  }
  if (name.empty()) {
    return written(
        out, std::snprintf(out.data(), out.size(), "exception 0x%08lX", code));
  }
  return written(
      out, std::snprintf(out.data(), out.size(), "%.*s (0x%08lX)",
                         static_cast<int>(name.size()), name.data(), code));
}

std::string_view describe_frame(std::span<char> out, std::string_view module,
                                std::uint64_t offset) noexcept {
  if (module.empty()) {
    return written(out, std::snprintf(out.data(), out.size(), "0x%016llX",
                                      static_cast<unsigned long long>(offset)));
  }
  return written(out,
                 std::snprintf(out.data(), out.size(), "%.*s+0x%llX",
                               static_cast<int>(module.size()), module.data(),
                               static_cast<unsigned long long>(offset)));
}

#ifdef _WIN32

namespace {

/// How far down the stack the report goes. Enough to reach `main` from
/// anything the machine calls; a report is read by a person.
constexpr int max_frames = 32;

LPTOP_LEVEL_EXCEPTION_FILTER previous_filter = nullptr;

/// Straight to the handle. The C runtime's streams take a lock and may
/// allocate, and either can be what this process died holding.
void say(std::string_view text) noexcept {
  const HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
  if (err == nullptr || err == INVALID_HANDLE_VALUE) {
    return;
  }
  DWORD done = 0;
  WriteFile(err, text.data(), static_cast<DWORD>(text.size()), &done, nullptr);
}

/// One line of the report: `amberfolio: crashed: ` and what follows.
void say_line(std::string_view lead, std::string_view what) noexcept {
  say("amberfolio: crashed: ");
  say(lead);
  say(what);
  say("\r\n");
}

/// The frame at `address`, said.
void say_frame(int depth, std::uint64_t address) noexcept {
  std::array<char, MAX_PATH> path{};
  std::string_view module;
  std::uint64_t offset = address;
  HMODULE owner = nullptr;
  // NOLINTNEXTLINE(performance-no-int-to-ptr): an address is what is asked about.
  const auto* const where = reinterpret_cast<const char*>(address);
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                             GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         where, &owner) != 0 &&
      owner != nullptr) {
    const DWORD length =
        GetModuleFileNameA(owner, path.data(), static_cast<DWORD>(path.size()));
    module = std::string_view(path.data(), length);
    const std::size_t slash = module.find_last_of("\\/");
    if (slash != std::string_view::npos) {
      module.remove_prefix(slash + 1);
    }
    offset = address - reinterpret_cast<std::uintptr_t>(owner);
  }

  std::array<char, 32> lead{};
  std::array<char, MAX_PATH + 32> text{};
  const int said = std::snprintf(lead.data(), lead.size(), "  #%d ", depth);
  say_line(std::string_view(lead.data(),
                            said > 0 ? static_cast<std::size_t>(said) : 0U),
           describe_frame(text, module, offset));
}

/// Whether eight bytes at `address` can be read: a stack pointer out of a
/// process that has just faulted is not to be believed without asking.
[[nodiscard]] bool readable(std::uint64_t address) noexcept {
  MEMORY_BASIC_INFORMATION page{};
  // NOLINTNEXTLINE(performance-no-int-to-ptr): as above.
  const auto* const where = reinterpret_cast<const void*>(address);
  if (VirtualQuery(where, &page, sizeof(page)) == 0) {
    return false;
  }
  const DWORD open = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                     PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE |
                     PAGE_EXECUTE_WRITECOPY;
  return page.State == MEM_COMMIT && (page.Protect & open) != 0 &&
         (page.Protect & PAGE_GUARD) == 0;
}

/// The stack that faulted, from the registers the fault was taken with.
void say_stack(const EXCEPTION_POINTERS* info) noexcept {
#ifdef _M_X64
  CONTEXT context = *info->ContextRecord;
  for (int depth = 0; depth < max_frames && context.Rip != 0; ++depth) {
    say_frame(depth, context.Rip);
    DWORD64 base = 0;
    const PRUNTIME_FUNCTION entry =
        RtlLookupFunctionEntry(context.Rip, &base, nullptr);
    if (entry == nullptr) {
      // A leaf, or code no table describes: its caller's address is what
      // the stack pointer is at.
      if (!readable(context.Rsp)) {
        return;
      }
      // NOLINTNEXTLINE(performance-no-int-to-ptr): the stack is memory.
      context.Rip = *reinterpret_cast<const DWORD64*>(context.Rsp);
      context.Rsp += sizeof(DWORD64);
    } else {
      void* handler_data = nullptr;
      DWORD64 establisher = 0;
      RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, context.Rip, entry, &context,
                       &handler_data, &establisher, nullptr);
    }
  }
#else
  // Without an unwinder of this machine's own, the stack as it stands
  // now: the frames that faulted are under the ones that got here.
  static_cast<void>(info);
  std::array<void*, max_frames> frames{};
  const USHORT count = CaptureStackBackTrace(
      0, static_cast<DWORD>(frames.size()), frames.data(), nullptr);
  for (USHORT i = 0; i < count; ++i) {
    say_frame(i, reinterpret_cast<std::uintptr_t>(frames[i]));
  }
#endif
}

LONG WINAPI report_fault(EXCEPTION_POINTERS* info) noexcept {
  if (info != nullptr && info->ExceptionRecord != nullptr) {
    const EXCEPTION_RECORD& record = *info->ExceptionRecord;
    crash_fault fault{.code = static_cast<std::uint32_t>(record.ExceptionCode)};
    const bool touches = record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION ||
                         record.ExceptionCode == EXCEPTION_IN_PAGE_ERROR;
    if (touches && record.NumberParameters >= 2) {
      fault.has_access = true;
      fault.access = record.ExceptionInformation[0];
      fault.address = record.ExceptionInformation[1];
    }
    std::array<char, 128> text{};
    say_line("", describe_fault(text, fault));
    if (info->ContextRecord != nullptr &&
        record.ExceptionCode != EXCEPTION_STACK_OVERFLOW) {
      // Not for a stack overflow: there is no stack left to walk it on.
      say_stack(info);
    }
  }
  return previous_filter != nullptr ? previous_filter(info)
                                    : EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

void install_crash_report() noexcept {
  previous_filter = SetUnhandledExceptionFilter(report_fault);
}

#else

void install_crash_report() noexcept {}

#endif

}  // namespace amberfolio::sdl
