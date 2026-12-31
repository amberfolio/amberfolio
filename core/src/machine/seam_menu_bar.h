// SPDX-License-Identifier: AGPL-3.0-only
//
// The menu-bar routine's read point, and who called the routine: what
// `bar-keys` (seam_bar_keys.cpp) and `list-arrows` (seam_list_arrows.cpp)
// both need to act on a keystroke before the routine reads it.
//
// **Why this is shared.** Both seams put a point at the same instruction
// (overlay 25, `0x0572`, the call into the program's key-read routine
// inside the menu-bar routine), both rewrite the head of the BIOS ring
// there, and both decide by *who called the routine*. The identification
// is one fact, stated once: a caller is named by the instruction after its
// call, and by the word the program's overlay manager keeps its module's
// load segment in. What each seam does with the answer, and which callers
// it names, is its own (docs/seams.md §10 has both tables).
//
// All of it addresses and offsets. Not one byte of the program is
// reproduced here.

#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"

namespace amberfolio::machine::menu_bar {

// The facts about the routine itself (the read point, the pushback slot,
// the bar's copy) are each program's profile's (program_profile.h); the
// frame's shape below is the same on every program this build knows.

// --- The routine's frame ---------------------------------------------------

/// Above BP: the caller's return address, offset then segment.
constexpr std::uint16_t frame_return_ip = 2;
constexpr std::uint16_t frame_return_cs = 4;

// --- The callers -----------------------------------------------------------

/// A caller of the routine, named by the word the program keeps its module's
/// load segment in and the offset of the instruction after its call.
struct caller {
  std::uint32_t load_segment_at;
  std::uint16_t return_offset;
};

/// The segment the program says `at` is loaded at now; zero while it is
/// not loaded.
[[nodiscard]] inline std::uint16_t loaded_at(cpu::processor& cpu,
                                             const seam_context& ctx,
                                             std::uint32_t at) {
  return cpu.read_word(static_cast<std::uint16_t>(ctx.image_base() >> 4U),
                       static_cast<std::uint16_t>(at));
}

/// Whether the far call whose frame is at SS:`frame` came from a caller in
/// `table`: the return offset is the caller's and the return segment is the
/// one the manager says that caller's module is at now.
[[nodiscard]] inline bool frame_called_from(cpu::processor& cpu,
                                            const seam_context& ctx,
                                            std::uint16_t frame,
                                            std::span<const caller> table) {
  const std::uint16_t ss = cpu.regs()[cpu::sreg::ss];
  const std::uint16_t ip =
      cpu.read_word(ss, static_cast<std::uint16_t>(frame + frame_return_ip));
  const std::uint16_t cs =
      cpu.read_word(ss, static_cast<std::uint16_t>(frame + frame_return_cs));

  for (const caller& c : table) {
    if (ip != c.return_offset) {
      continue;
    }
    const std::uint16_t segment = loaded_at(cpu, ctx, c.load_segment_at);
    if (segment != 0 && segment == cs) {
      return true;
    }
  }
  return false;
}

/// Whether this call of the routine, whose frame is at SS:BP, came from a
/// caller in `table`.
[[nodiscard]] inline bool called_from(cpu::processor& cpu,
                                      const seam_context& ctx,
                                      std::span<const caller> table) {
  return frame_called_from(cpu, ctx, cpu.regs()[cpu::reg16::bp], table);
}

/// Pool of Radiance's party-member picker's call into the routine, the one
/// caller in the resident image: the instruction after it, as an offset
/// from the image's start. The call is a five-byte far call through overlay
/// 25's stub, made from the image's paragraph `0xBA`, so the frame holds
/// that paragraph and `0x2D0A`; a caller here is named by the address the
/// two make. (Curse of the Azure Bonds' picker is in an overlay, and is a
/// `caller` like any other.)
constexpr std::uint32_t pool_of_radiance_picker_return = 0x38AA;

/// Whether this call of the routine, whose frame is at SS:BP, came from
/// Pool of Radiance's party-member picker.
[[nodiscard]] inline bool called_from_picker(cpu::processor& cpu,
                                             const seam_context& ctx) {
  const std::uint16_t ss = cpu.regs()[cpu::sreg::ss];
  const std::uint16_t bp = cpu.regs()[cpu::reg16::bp];
  const std::uint16_t ip =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_return_ip));
  const std::uint16_t cs =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_return_cs));
  return cpu::physical_address(cs, ip) ==
         ctx.image_base() + pool_of_radiance_picker_return;
}

// --- The keystroke about to be read ----------------------------------------

/// The keystroke at the head of the BIOS ring as the BIOS keeps it (scan
/// code high, character low), and where in the ring it is. On a program that
/// holds the key itself (`data_keys_held`), where it was: the ring's last
/// word taken, or zero when that is some other key.
struct pending_key {
  std::uint16_t at;
  std::uint16_t key;
};

/// The scan code the BIOS gives the character `c`, for the few keys a seam
/// tells apart by the whole word, where the ring no longer says it. Zero for
/// any other.
[[nodiscard]] constexpr std::uint8_t scan_of(std::uint8_t c) noexcept {
  if (c >= '1' && c <= '9') {
    return static_cast<std::uint8_t>(c - '1' + 0x02);
  }
  switch (c) {
    case 0x0D:
      return 0x1C;
    case 0x1B:
      return 0x01;
    case ',':
      return 0x33;
    case '.':
      return 0x34;
    default:
      return 0;
  }
}

/// Where in the BIOS ring the last keystroke taken off it was.
[[nodiscard]] inline std::uint16_t last_taken(cpu::processor& cpu) {
  const std::uint16_t head =
      cpu.read_word(bda::segment, bda::keyboard_buffer_head);
  return static_cast<std::uint16_t>(
      (head <= bda::keyboard_buffer ? bda::keyboard_buffer_end : head) - 2U);
}

/// The keystroke the program is about to read, wherever it keeps it, or
/// nothing when it keeps none.
[[nodiscard]] inline std::optional<pending_key> next_key(
    cpu::processor& cpu, const program_profile& profile) {
  if (profile.data_keys_held != 0) {
    const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
    const std::uint8_t characters = cpu.read_byte(ds, profile.data_keys_held);
    const std::uint8_t held = cpu.read_byte(ds, profile.data_held_key);
    if (characters != 1 && characters != 2) {
      return std::nullopt;
    }
    // The ring still has the whole word where the program took it from, which
    // is what tells the keypad's digits from the number row's.
    const std::uint16_t at = last_taken(cpu);
    const std::uint16_t taken = cpu.read_word(bda::segment, at);
    const bool is_it = characters == 2
                           ? taken == static_cast<std::uint16_t>(held << 8U)
                           : held != 0 && (taken & 0xFFU) == held;
    if (is_it) {
      return pending_key{.at = at, .key = taken};
    }
    return pending_key{
        .at = 0,
        .key = static_cast<std::uint16_t>(
            characters == 2 ? held << 8U : (scan_of(held) << 8U) | held)};
  }
  const std::uint16_t head =
      cpu.read_word(bda::segment, bda::keyboard_buffer_head);
  if (head == cpu.read_word(bda::segment, bda::keyboard_buffer_tail)) {
    return std::nullopt;
  }
  return pending_key{.at = head, .key = cpu.read_word(bda::segment, head)};
}

/// Whether what the program reads next is the second half of an extended
/// key it has read the first of, so that `next_key()` is not a key.
[[nodiscard]] inline bool second_half_is_next(cpu::processor& cpu,
                                              const program_profile& profile,
                                              std::uint16_t ds) {
  if (profile.data_keys_held != 0) {
    return cpu.read_byte(ds, profile.data_keys_held) == 1 &&
           cpu.read_byte(
               ds, static_cast<std::uint16_t>(profile.data_held_key + 1U)) == 0;
  }
  return cpu.read_byte(ds, profile.data_key_pushback) != 0;
}

/// Have the program read `key` for the keystroke `next_key()` found at `at`.
inline void answer_key(cpu::processor& cpu, const program_profile& profile,
                       std::uint16_t at, std::uint16_t key) {
  if (at != 0) {
    cpu.write_word(bda::segment, at, key);
  }
  if (profile.data_keys_held == 0) {
    return;
  }
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  const auto character = static_cast<std::uint8_t>(key & 0xFFU);
  const bool extended = character == 0;
  cpu.write_byte(ds, profile.data_held_key,
                 extended ? static_cast<std::uint8_t>(key >> 8U) : character);
  cpu.write_byte(ds, static_cast<std::uint16_t>(profile.data_held_key + 1U),
                 extended ? 0x00 : 0xFF);
  cpu.write_byte(ds, profile.data_keys_held, extended ? 2 : 1);
}

/// The keystroke the program is about to read, if it is one of `wanted` and
/// the handler may treat the head of the ring as that keystroke. Not when
/// the ring is empty (the poll was answered from the pushback slot), not
/// while the journal reader is open (it takes every key at the poll, so one
/// that got past is the reader's), and not while the pushback slot is armed
/// (the head of the ring is then not the key about to be read; the slot is
/// `profile`'s). A key that is not one of `wanted` costs two reads and
/// nothing else.
[[nodiscard]] inline std::optional<pending_key> key_about_to_be_read(
    machine& box, const program_profile& profile,
    std::span<const std::uint16_t> wanted) {
  cpu::processor& cpu = box.processor();
  const std::optional<pending_key> pending = next_key(cpu, profile);
  if (!pending) {
    return std::nullopt;
  }
  bool is_wanted = false;
  for (const std::uint16_t w : wanted) {
    is_wanted = is_wanted || pending->key == w;
  }
  if (!is_wanted) {
    return std::nullopt;
  }
  if (box.journal().reader_open()) {
    return std::nullopt;
  }
  if (second_half_is_next(cpu, profile, cpu.regs()[cpu::sreg::ds])) {
    return std::nullopt;
  }
  return pending;
}

}  // namespace amberfolio::machine::menu_bar
