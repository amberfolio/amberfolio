// SPDX-License-Identifier: AGPL-3.0-only
//
// process.h has what this is for; docs/machine.md §8 has the memory a run
// started from a batch file looks like.

#include "amberfolio/machine/process.h"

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
#include "amberfolio/machine/diagnostics.h"
#include "amberfolio/machine/dos.h"
#include "amberfolio/machine/fingerprint.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/state.h"

namespace amberfolio::machine {
namespace {

using cpu::reg16;
using cpu::sreg;

// --- RAM, a word at a time ----------------------------------------------

[[nodiscard]] std::uint8_t peek_byte(machine& box, std::uint16_t segment,
                                     std::uint16_t offset) {
  return box.memory().ram()[cpu::physical_address(segment, offset)];
}

[[nodiscard]] std::uint16_t peek(machine& box, std::uint16_t segment,
                                 std::uint16_t offset) {
  return static_cast<std::uint16_t>(
      peek_byte(box, segment, offset) |
      (peek_byte(box, segment, static_cast<std::uint16_t>(offset + 1)) << 8U));
}

void poke_byte(machine& box, std::uint16_t segment, std::uint16_t offset,
               std::uint8_t value) {
  box.memory().ram()[cpu::physical_address(segment, offset)] = value;
}

void poke(machine& box, std::uint16_t segment, std::uint16_t offset,
          std::uint16_t value) {
  poke_byte(box, segment, offset, static_cast<std::uint8_t>(value));
  poke_byte(box, segment, static_cast<std::uint16_t>(offset + 1),
            static_cast<std::uint8_t>(value >> 8U));
}

// --- Memory control blocks ----------------------------------------------

/// One paragraph in front of the block it describes.
namespace mcb {
constexpr std::uint16_t type = 0x00;
constexpr std::uint16_t owner = 0x01;
constexpr std::uint16_t size = 0x03;
constexpr std::uint16_t name = 0x08;
constexpr std::uint16_t name_length = 8;

constexpr std::uint8_t more = 'M';
constexpr std::uint8_t last = 'Z';
constexpr std::uint16_t nobody = 0;
}  // namespace mcb

constexpr std::uint16_t first_mcb = resident_floor_segment;
constexpr auto top_paragraph =
    static_cast<std::uint16_t>(conventional_ram_size / paragraph_size);

/// Whether a block that ends inside conventional memory is described at
/// `at`. The size is the program's to spoil, and a walk that took one on
/// trust could come back round to where it was and never end; with this,
/// every step of a walk goes up.
[[nodiscard]] bool is_mcb(machine& box, std::uint16_t at) {
  if (at >= top_paragraph) {
    return false;
  }
  const std::uint8_t type = peek_byte(box, at, mcb::type);
  const std::uint32_t end = std::uint32_t{at} + 1U + peek(box, at, mcb::size);
  return (type == mcb::more && end < top_paragraph) ||
         (type == mcb::last && end <= top_paragraph);
}

void write_mcb(machine& box, std::uint16_t at, std::uint8_t type,
               std::uint16_t owner, std::uint16_t size) {
  for (std::uint16_t i = 0; i < paragraph_size; ++i) {
    poke_byte(box, at, i, 0);
  }
  poke_byte(box, at, mcb::type, type);
  poke(box, at, mcb::owner, owner);
  poke(box, at, mcb::size, size);
}

/// Fold every free block that follows `at` into it, when it is free too.
[[nodiscard]] bool join_free(machine& box, std::uint16_t at) {
  while (peek(box, at, mcb::owner) == mcb::nobody &&
         peek_byte(box, at, mcb::type) == mcb::more) {
    const std::uint16_t size = peek(box, at, mcb::size);
    const auto next = static_cast<std::uint16_t>(at + size + 1);
    if (!is_mcb(box, next)) {
      return false;
    }
    if (peek(box, next, mcb::owner) != mcb::nobody) {
      break;
    }
    write_mcb(
        box, at, peek_byte(box, next, mcb::type), mcb::nobody,
        static_cast<std::uint16_t>(size + 1 + peek(box, next, mcb::size)));
  }
  return true;
}

/// Cut the block at `at` down to `paragraphs`, the rest a free block.
void split(machine& box, std::uint16_t at, std::uint16_t paragraphs) {
  const std::uint16_t size = peek(box, at, mcb::size);
  if (size == paragraphs) {
    return;
  }
  const auto rest = static_cast<std::uint16_t>(at + paragraphs + 1);
  write_mcb(box, rest, peek_byte(box, at, mcb::type), mcb::nobody,
            static_cast<std::uint16_t>(size - paragraphs - 1));
  poke_byte(box, at, mcb::type, mcb::more);
  poke(box, at, mcb::size, paragraphs);
}

/// DOS 4 and later write a program's name in its block. Nothing here reads
/// it; a memory dump does.
void name_block(machine& box, std::uint16_t segment, const dos_name& name) {
  const auto at = static_cast<std::uint16_t>(segment - 1);
  const std::span<const char> text = name.text();
  for (std::uint16_t i = 0; i < mcb::name_length; ++i) {
    if (i >= text.size() || text[i] == '.') {
      poke_byte(box, at, static_cast<std::uint16_t>(mcb::name + i), 0);
      break;
    }
    poke_byte(box, at, static_cast<std::uint16_t>(mcb::name + i),
              static_cast<std::uint8_t>(text[i]));
  }
}

void free_owned(machine& box, std::uint16_t owner) {
  for (std::uint16_t at = first_mcb; is_mcb(box, at);) {
    if (peek(box, at, mcb::owner) == owner) {
      poke(box, at, mcb::owner, mcb::nobody);
    }
    if (peek_byte(box, at, mcb::type) == mcb::last) {
      return;
    }
    at = static_cast<std::uint16_t>(at + peek(box, at, mcb::size) + 1);
  }
}

// --- The program segment prefix -----------------------------------------

namespace prefix {
/// INT 22h, 23h and 24h as they were, twelve bytes.
constexpr std::uint16_t saved_vectors = 0x0A;
constexpr std::uint8_t first_saved_vector = 0x22;
constexpr std::uint8_t saved_vector_count = 3;
constexpr std::uint16_t handle_table = 0x18;
constexpr std::uint16_t handle_count = 20;
constexpr std::uint8_t handle_free = 0xFF;
constexpr std::uint16_t stack_pointer = 0x2E;
constexpr std::uint16_t handle_table_size = 0x32;
constexpr std::uint16_t handle_table_pointer = 0x34;
constexpr std::uint16_t dispatcher = 0x50;
constexpr std::uint16_t first_fcb = 0x5C;
constexpr std::uint16_t second_fcb = 0x6C;
constexpr std::uint16_t fcb_length = 16;
}  // namespace prefix

void write_prefix(machine& box, std::uint16_t segment, std::uint16_t parent,
                  std::uint16_t end, std::uint16_t environment,
                  std::span<const char> tail) {
  for (std::uint16_t i = 0; i < psp::size; ++i) {
    poke_byte(box, segment, i, 0);
  }
  poke_byte(box, segment, psp::int20_offset, 0xCD);
  poke_byte(box, segment, psp::int20_offset + 1, 0x20);
  poke(box, segment, psp::top_of_memory_offset, end);
  for (std::uint8_t v = 0; v < prefix::saved_vector_count; ++v) {
    const std::uint16_t from = cpu::vector_table_offset(
        static_cast<std::uint8_t>(prefix::first_saved_vector + v));
    const auto to = static_cast<std::uint16_t>(prefix::saved_vectors + v * 4U);
    poke(box, segment, to, peek(box, cpu::vector_table_segment, from));
    poke(box, segment, static_cast<std::uint16_t>(to + 2),
         peek(box, cpu::vector_table_segment,
              static_cast<std::uint16_t>(from + 2)));
  }
  poke(box, segment, psp::parent_offset, parent);
  for (std::uint16_t i = 0; i < prefix::handle_count; ++i) {
    const bool standard = i < 5;
    poke_byte(box, segment,
              static_cast<std::uint16_t>(prefix::handle_table + i),
              standard ? static_cast<std::uint8_t>(i) : prefix::handle_free);
  }
  poke(box, segment, psp::environment_offset, environment);
  poke(box, segment, prefix::handle_table_size, prefix::handle_count);
  poke(box, segment, prefix::handle_table_pointer, prefix::handle_table);
  poke(box, segment, prefix::handle_table_pointer + 2, segment);
  // INT 21h, RETF: the call at PSP:50h.
  poke_byte(box, segment, prefix::dispatcher, 0xCD);
  poke_byte(box, segment, prefix::dispatcher + 1, 0x21);
  poke_byte(box, segment, prefix::dispatcher + 2, 0xCB);

  const std::size_t count = std::min(tail.size(), psp::command_tail_max_length);
  poke_byte(box, segment, psp::command_tail_count_offset,
            static_cast<std::uint8_t>(count));
  for (std::size_t i = 0; i < count; ++i) {
    poke_byte(box, segment,
              static_cast<std::uint16_t>(psp::command_tail_bytes_offset + i),
              static_cast<std::uint8_t>(tail[i]));
  }
  poke_byte(box, segment,
            static_cast<std::uint16_t>(psp::command_tail_bytes_offset + count),
            0x0D);
}

void write_fcb(machine& box, std::uint16_t segment, std::uint16_t at,
               std::span<const std::uint8_t> from) {
  // Drive zero and eleven blanks: what DOS leaves for a command line that
  // named no file.
  for (std::uint16_t i = 0; i < prefix::fcb_length; ++i) {
    std::uint8_t value = i >= 1 && i < 12 ? ' ' : 0;
    if (i < from.size()) {
      value = from[i];
    }
    poke_byte(box, segment, static_cast<std::uint16_t>(at + i), value);
  }
}

// --- The environment ------------------------------------------------------

/// The interpreter's own settings, each closed by a zero.
constexpr std::array master_environment{
    std::string_view("COMSPEC=C:\\COMMAND.COM"),
    std::string_view("PATH=C:\\"),
};
constexpr std::uint16_t master_environment_paragraphs = 3;

/// The longest environment copied: DOS's own limit.
constexpr std::uint16_t max_environment = 0x7FFF;

/// Where an environment's settings end: past the empty string that closes
/// them.
[[nodiscard]] std::uint16_t environment_length(machine& box,
                                               std::uint16_t segment) {
  for (std::uint16_t i = 0; i < max_environment; ++i) {
    if (peek(box, segment, i) == 0) {
      return static_cast<std::uint16_t>(i + 2);
    }
  }
  return 0;
}

/// `C:\DIR\NAME.EXT`, the way DOS 3 and later write a program's own name
/// after its environment.
[[nodiscard]] std::size_t spell(const dos_path& path,
                                std::array<char, max_host_path_text + 2>& out) {
  std::size_t length = 0;
  out[length++] = 'C';
  out[length++] = ':';
  for (std::size_t i = 0; i < path.depth(); ++i) {
    out[length++] = '\\';
    for (const char c : path.component(i).text()) {
      out[length++] = c;
    }
  }
  return length;
}

// --- The batch file's words ---------------------------------------------

[[nodiscard]] char upper(char c) noexcept {
  return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
}

[[nodiscard]] bool same_word(std::span<const char> a,
                             std::string_view b) noexcept {
  return std::ranges::equal(
      a, b, [](char x, char y) { return upper(x) == upper(y); });
}

[[nodiscard]] bool blank(char c) noexcept { return c == ' ' || c == '\t'; }

[[nodiscard]] std::span<const char> without_blanks(
    std::span<const char> line) noexcept {
  while (!line.empty() && blank(line.front())) {
    line = line.subspan(1);
  }
  return line;
}

/// The first word, and what follows it with its leading blank still on.
struct split_line {
  std::span<const char> word;
  std::span<const char> rest;
};

[[nodiscard]] split_line first_word(std::span<const char> line) noexcept {
  line = without_blanks(line);
  std::size_t end = 0;
  while (end < line.size() && !blank(line[end])) {
    ++end;
  }
  return {.word = line.first(end), .rest = line.subspan(end)};
}

void say(machine& box, std::string_view text) {
  for (const char c : text) {
    box.console().put(static_cast<std::uint8_t>(c));
  }
}

/// The file a command names: as written when it has an extension, and
/// `.COM` before `.EXE` when it has none, in the current directory.
[[nodiscard]] vfs_result<dos_path> find_command(machine& box,
                                                std::span<const char> word) {
  constexpr std::array<std::string_view, 2> kinds{".COM", ".EXE"};
  const bool has_extension = std::ranges::find(word, '.') != word.end();
  if (has_extension) {
    const vfs_result<dos_path> named =
        canonicalize(box.dos().current_directory(), word);
    if (named.ok() && !named.value.is_root() &&
        box.vfs()->exists(named.value)) {
      return named;
    }
    return {.error = vfs_error::file_not_found};
  }
  std::array<char, process_table::max_line + 4> text{};
  if (word.size() > process_table::max_line) {
    return {.error = vfs_error::file_not_found};
  }
  std::ranges::copy(word, text.begin());
  for (const std::string_view kind : kinds) {
    std::ranges::copy(kind,
                      text.begin() + static_cast<std::ptrdiff_t>(word.size()));
    const vfs_result<dos_path> named =
        canonicalize(box.dos().current_directory(),
                     std::span<const char>(text).first(word.size() + 4));
    if (named.ok() && !named.value.is_root() &&
        box.vfs()->exists(named.value)) {
      return named;
    }
  }
  return {.error = vfs_error::file_not_found};
}

[[nodiscard]] bool has_leaf_extension(const dos_path& path,
                                      std::string_view extension) noexcept {
  const std::span<const char> text = path.leaf().text();
  return text.size() > extension.size() &&
         same_word(text.last(extension.size()), extension);
}

[[nodiscard]] std::uint16_t code_for(loader_error error) noexcept {
  switch (error) {
    case loader_error::insufficient_memory:
    case loader_error::image_too_large:
      return insufficient_memory_code;
    case loader_error::file_error:
      return dos_error_code(vfs_error::file_not_found);
    default:
      return invalid_format_code;
  }
}

}  // namespace

static_assert(process_table::max_depth == dos_services::max_waiting_programs,
              "a program that waits on another keeps its file table");

void process_table::reset() noexcept { *this = process_table{}; }

// --- Memory blocks --------------------------------------------------------

memory_grant process_table::allocate(machine& box, std::uint16_t owner,
                                     std::uint16_t paragraphs) {
  std::uint16_t largest = 0;
  for (std::uint16_t at = first_mcb;;) {
    if (!is_mcb(box, at) || !join_free(box, at)) {
      return {.error = memory_blocks_destroyed_code};
    }
    const std::uint16_t size = peek(box, at, mcb::size);
    if (peek(box, at, mcb::owner) == mcb::nobody) {
      if (size >= paragraphs) {
        split(box, at, paragraphs);
        poke(box, at, mcb::owner, owner);
        return {.segment = static_cast<std::uint16_t>(at + 1)};
      }
      largest = std::max(largest, size);
    }
    if (peek_byte(box, at, mcb::type) == mcb::last) {
      return {.error = insufficient_memory_code, .largest = largest};
    }
    at = static_cast<std::uint16_t>(at + size + 1);
  }
}

memory_grant process_table::resize(machine& box, std::uint16_t segment,
                                   std::uint16_t paragraphs) {
  const auto at = static_cast<std::uint16_t>(segment - 1);
  if (segment <= first_mcb || segment >= top_paragraph || !is_mcb(box, at) ||
      peek(box, at, mcb::owner) == mcb::nobody) {
    return {.error = invalid_memory_block_code};
  }
  const std::uint16_t size = peek(box, at, mcb::size);
  if (paragraphs > size && peek_byte(box, at, mcb::type) == mcb::more) {
    const auto next = static_cast<std::uint16_t>(at + size + 1);
    if (!is_mcb(box, next) || !join_free(box, next)) {
      return {.error = memory_blocks_destroyed_code};
    }
    if (peek(box, next, mcb::owner) == mcb::nobody) {
      // The whole of the free neighbour, and the split below gives back
      // what was not asked for. DOS keeps what it could get when it was
      // not enough; the caller asks again for `largest` and has it.
      poke_byte(box, at, mcb::type, peek_byte(box, next, mcb::type));
      poke(box, at, mcb::size,
           static_cast<std::uint16_t>(size + 1 + peek(box, next, mcb::size)));
    }
  }
  const std::uint16_t have = peek(box, at, mcb::size);
  if (paragraphs > have) {
    return {.error = insufficient_memory_code, .largest = have};
  }
  split(box, at, paragraphs);
  const auto after = static_cast<std::uint16_t>(at + paragraphs + 1);
  if (peek_byte(box, at, mcb::type) == mcb::more && is_mcb(box, after)) {
    static_cast<void>(join_free(box, after));
  }
  return {.segment = segment};
}

std::uint16_t process_table::release(machine& box, std::uint16_t segment) {
  const auto at = static_cast<std::uint16_t>(segment - 1);
  if (segment <= first_mcb || segment >= top_paragraph || !is_mcb(box, at)) {
    return invalid_memory_block_code;
  }
  poke(box, at, mcb::owner, mcb::nobody);
  return 0;
}

// --- Starting and ending programs ----------------------------------------

std::uint16_t process_table::exec(machine& box, const exec_request& what) {
  filesystem& fs = *box.vfs();
  if (depth_ == max_depth) {
    return insufficient_memory_code;
  }

  // What kind of file it is, before anything is allocated for it.
  const vfs_result<file_stat> stat = fs.stat(what.program);
  if (!stat.ok() || stat.value.is_directory) {
    return dos_error_code(vfs_error::file_not_found);
  }
  const loader_result<program_shape> shape =
      read_program_shape(fs, what.program);
  const bool is_com = !shape.ok() && has_leaf_extension(what.program, ".COM");
  if (!shape.ok() && !is_com) {
    return code_for(shape.error);
  }

  // The environment: a copy of the caller's, and the program's name.
  const std::uint16_t source =
      what.environment != 0 ? what.environment
                            : peek(box, current_, psp::environment_offset);
  std::array<char, max_host_path_text + 2> name{};
  const std::size_t name_length = spell(what.program, name);
  const std::uint16_t settings =
      source == 0 ? std::uint16_t{0} : environment_length(box, source);
  const auto environment_bytes =
      static_cast<std::uint32_t>(settings + 2U + name_length + 1U);
  const memory_grant environment = allocate(
      box, mcb::nobody + 1,
      static_cast<std::uint16_t>((environment_bytes + 15U) / paragraph_size));
  if (!environment.ok()) {
    return environment.error;
  }

  // Its memory: as much as it says it could use, and as little as it says
  // it needs (the MZ header's two numbers). A .COM file gets it all.
  const auto needed = [&]() -> std::uint32_t {
    if (is_com) {
      return psp_paragraphs +
             (stat.value.size + 0x100U + paragraph_size - 1U) / paragraph_size;
    }
    return psp_paragraphs +
           (shape.value.module_size + paragraph_size - 1U) / paragraph_size +
           shape.value.header.min_alloc;
  }();
  const std::uint32_t wanted =
      is_com
          ? 0xFFFFU
          : std::min<std::uint32_t>(needed - shape.value.header.min_alloc +
                                        std::max(shape.value.header.min_alloc,
                                                 shape.value.header.max_alloc),
                                    0xFFFFU);
  memory_grant block =
      allocate(box, mcb::nobody + 1, static_cast<std::uint16_t>(wanted));
  if (block.error == insufficient_memory_code && block.largest >= needed) {
    block = allocate(box, mcb::nobody + 1, block.largest);
  }
  if (!block.ok()) {
    static_cast<void>(release(box, environment.segment));
    return block.error;
  }
  const std::uint16_t psp_segment = block.segment;
  const auto size =
      peek(box, static_cast<std::uint16_t>(psp_segment - 1), mcb::size);
  const auto load_segment =
      static_cast<std::uint16_t>(psp_segment + psp_paragraphs);

  loader_error placed = loader_error::none;
  if (is_com) {
    const std::span<std::uint8_t> dest = box.memory().ram().subspan(
        cpu::physical_address(load_segment, 0), stat.value.size);
    const vfs_result<std::uint32_t> got = read_file(fs, what.program, dest);
    if (!got.ok() || got.value != stat.value.size) {
      placed = loader_error::file_error;
    }
  } else {
    placed = place_program(box, fs, what.program, shape.value, load_segment);
  }
  if (placed != loader_error::none) {
    static_cast<void>(release(box, environment.segment));
    static_cast<void>(release(box, psp_segment));
    return code_for(placed);
  }

  // Nothing fails past here.
  poke(box, static_cast<std::uint16_t>(environment.segment - 1), mcb::owner,
       psp_segment);
  poke(box, static_cast<std::uint16_t>(psp_segment - 1), mcb::owner,
       psp_segment);
  name_block(box, psp_segment, what.program.leaf());

  std::uint16_t at = 0;
  for (; at < settings; ++at) {
    poke_byte(box, environment.segment, at, peek_byte(box, source, at));
  }
  poke(box, environment.segment, at, 1);
  at = static_cast<std::uint16_t>(at + 2);
  for (std::size_t i = 0; i < name_length; ++i) {
    poke_byte(box, environment.segment, at++,
              static_cast<std::uint8_t>(name[i]));
  }
  poke_byte(box, environment.segment, at, 0);

  write_prefix(box, psp_segment, current_,
               static_cast<std::uint16_t>(psp_segment + size),
               environment.segment, what.tail);
  write_fcb(box, psp_segment, prefix::first_fcb, what.first_fcb);
  write_fcb(box, psp_segment, prefix::second_fcb, what.second_fcb);

  cpu::registers& regs = box.processor().regs();
  poke(box, current_, prefix::stack_pointer, regs[reg16::sp]);
  poke(box, current_, prefix::stack_pointer + 2, regs[sreg::ss]);
  parents_[depth_] = {.psp = current_, .regs = regs};
  ++depth_;
  current_ = psp_segment;

  cpu::registers entry{};
  entry.load_flags(
      static_cast<std::uint16_t>(cpu::flag::reset_value | cpu::flag::if_));
  entry[sreg::ds] = psp_segment;
  entry[sreg::es] = psp_segment;
  if (is_com) {
    // The whole of its segment, or what there is of it, with the zero on
    // the stack that makes a near return end the program at PSP:0.
    const std::uint32_t bytes = std::uint32_t{size} * paragraph_size;
    const auto sp = static_cast<std::uint16_t>(
        std::min<std::uint32_t>(bytes, 0x10000U) - 2U);
    poke(box, psp_segment, sp, 0);
    entry[sreg::cs] = psp_segment;
    entry[sreg::ss] = psp_segment;
    entry.ip = psp::size;
    entry[reg16::sp] = sp;
  } else {
    const mz_header& header = shape.value.header;
    entry[sreg::cs] =
        static_cast<std::uint16_t>(header.initial_cs + load_segment);
    entry[sreg::ss] =
        static_cast<std::uint16_t>(header.initial_ss + load_segment);
    entry.ip = header.initial_ip;
    entry[reg16::sp] = header.initial_sp;
  }
  regs = entry;

  dos_services& dos = box.dos();
  dos.begin_program();
  dos.set_dta({.segment = psp_segment, .offset = 0x0080});

  box.services().report_file(file_action::exec, what.program, psp_segment,
                             vfs_error::none);
  box.program_started(what.program, load_segment);
  return 0;
}

void process_table::exit(machine& box, std::uint8_t code, exit_kind kind,
                         std::uint16_t keep) {
  const std::uint16_t ending = current_;
  // The stub this was called from. The parent's own INT 21h returns
  // through it: every stub is the same IRET, and coming back to the one
  // being dispatched is what says the call is finished (machine.cpp).
  const std::uint16_t stub = box.processor().regs().ip;

  // Its open files close either way: a resident program's handles are in
  // its own table, and no service here makes that one the current again.
  box.dos().end_program(*box.vfs());
  if (kind == exit_kind::resident) {
    static_cast<void>(resize(box, ending, keep));
  } else {
    free_owned(box, ending);
  }
  for (std::uint8_t v = 0; v < prefix::saved_vector_count; ++v) {
    const std::uint16_t to = cpu::vector_table_offset(
        static_cast<std::uint8_t>(prefix::first_saved_vector + v));
    const auto from =
        static_cast<std::uint16_t>(prefix::saved_vectors + v * 4U);
    poke(box, cpu::vector_table_segment, to, peek(box, ending, from));
    poke(box, cpu::vector_table_segment, static_cast<std::uint16_t>(to + 2),
         peek(box, ending, static_cast<std::uint16_t>(from + 2)));
  }

  last_code_ = code;
  exit_status_ =
      static_cast<std::uint16_t>((static_cast<unsigned>(kind) << 8U) | code);
  const auto image = static_cast<std::uint16_t>(ending + psp_paragraphs);
  if (box.seams().image_resident() && box.seams().image_segment() == image) {
    named_code_ = code;
    named_ended_ = true;
  }
  box.program_ended(image);

  --depth_;
  const waiting_parent& parent = parents_[depth_];
  current_ = parent.psp;
  box.processor().regs() = parent.regs;

  if (current_ == shell_) {
    // The interpreter has no code of its own to go back to: what it does
    // next is the batch file's next line.
    if (const loader_error why = run_batch(box); why != loader_error::none) {
      box.stop_unsupported_request(batch_at_);
    }
    return;
  }

  box.processor().regs().ip = stub;
  box.services().set_caller_carry(false);
}

std::uint16_t process_table::take_exit_status() noexcept {
  const std::uint16_t status = exit_status_;
  exit_status_ = 0;
  return status;
}

// --- The batch file ---------------------------------------------------------

loader_error process_table::start_batch(machine& box, const dos_path& batch,
                                        std::span<const char> tail) {
  if (tail.size() > tail_.size()) {
    return loader_error::command_tail_too_long;
  }
  if (box.vfs() == nullptr || !box.vfs()->exists(batch)) {
    return loader_error::file_error;
  }

  reset();
  active_ = true;
  batch_ = batch;
  std::ranges::copy(tail, tail_.begin());
  tail_length_ = tail.size();

  // The interpreter's own memory: its prefix, its environment, and all the
  // rest free.
  write_mcb(box, first_mcb, mcb::last, mcb::nobody,
            static_cast<std::uint16_t>(top_paragraph - first_mcb - 1));
  shell_ = allocate(box, mcb::nobody + 1, psp_paragraphs).segment;
  poke(box, static_cast<std::uint16_t>(shell_ - 1), mcb::owner, shell_);
  shell_environment_ =
      allocate(box, shell_, master_environment_paragraphs).segment;
  std::uint16_t at = 0;
  for (const std::string_view setting : master_environment) {
    for (const char c : setting) {
      poke_byte(box, shell_environment_, at++, static_cast<std::uint8_t>(c));
    }
    poke_byte(box, shell_environment_, at++, 0);
  }
  poke_byte(box, shell_environment_, at, 0);
  write_prefix(box, shell_, shell_,
               static_cast<std::uint16_t>(shell_ + psp_paragraphs),
               shell_environment_, {});
  current_ = shell_;

  // What the BIOS of the machine this runs on left behind (service_floor.h).
  poke(box, bda::segment, bda::equipment, bda::equipment_word);
  poke(box, bda::segment, bda::crt_controller_port, bda::color_crt_controller);

  box.processor().reset();
  // A stack for the interpreter: its own prefix's command tail, which
  // nothing it starts can reach. No program returns through it.
  box.processor().regs()[sreg::ss] = shell_;
  box.processor().regs()[reg16::sp] = psp::size;

  const loader_error why = run_batch(box);
  if (why != loader_error::none) {
    reset();
  }
  return why;
}

bool process_table::read_line(machine& box, std::array<char, max_line>& line,
                              std::size_t& length) {
  // Opened again for every line, as COMMAND.COM does.
  constexpr char end_of_file = 0x1A;
  length = 0;
  filesystem& fs = *box.vfs();
  const vfs_result<file_handle> opened = fs.open(batch_, open_mode::read_only);
  if (!opened.ok()) {
    return false;
  }
  bool any = false;
  if (fs.seek(opened.value, seek_origin::begin,
              static_cast<std::int32_t>(batch_at_))
          .ok()) {
    std::array<std::uint8_t, 1> byte{};
    while (true) {
      const vfs_result<std::size_t> got = fs.read(opened.value, byte);
      const char c = static_cast<char>(byte[0]);
      if (!got.ok() || got.value == 0 || c == end_of_file) {
        break;
      }
      any = true;
      ++batch_at_;
      if (c == '\n') {
        break;
      }
      if (c != '\r' && length < line.size()) {
        line[length++] = c;
      }
    }
  }
  fs.close(opened.value);
  return any;
}

loader_error process_table::run_batch(machine& box) {
  std::array<char, max_line> raw{};
  std::size_t raw_length = 0;
  while (read_line(box, raw, raw_length)) {
    // `%1` to `%9`: the words the batch file was started with.
    std::array<char, max_line> line{};
    std::size_t length = 0;
    const auto put = [&line, &length](char c) {
      if (length < line.size()) {
        line[length++] = c;
      }
    };
    for (std::size_t i = 0; i < raw_length; ++i) {
      if (raw[i] == '%' && i + 1 < raw_length && raw[i + 1] >= '1' &&
          raw[i + 1] <= '9') {
        std::span<const char> words(tail_.data(), tail_length_);
        split_line next = first_word(words);
        for (char n = '1'; n < raw[i + 1]; ++n) {
          next = first_word(next.rest);
        }
        for (const char c : next.word) {
          put(c);
        }
        ++i;
      } else {
        put(raw[i]);
      }
    }

    loader_error why = loader_error::none;
    const line_outcome came_to =
        run_line(box, std::span<const char>(line.data(), length), why);
    if (came_to == line_outcome::started) {
      return loader_error::none;
    }
    if (why != loader_error::none) {
      return why;
    }
    if (came_to == line_outcome::ended) {
      break;
    }
  }
  const std::uint8_t code = named_ended_ ? named_code_ : last_code_;
  box.dos().record_exit(code);
  box.exit_program(code);
  return loader_error::none;
}

process_table::line_outcome process_table::run_line(machine& box,
                                                    std::span<const char> line,
                                                    loader_error& why) {
  line = without_blanks(line);
  if (!line.empty() && line.front() == '@') {
    line = line.subspan(1);
  }
  split_line command = first_word(line);

  while (same_word(command.word, "IF")) {
    split_line next = first_word(command.rest);
    const bool negated = same_word(next.word, "NOT");
    if (negated) {
      next = first_word(next.rest);
    }
    if (!same_word(next.word, "EXIST")) {
      why = loader_error::file_error;
      return line_outcome::next;
    }
    next = first_word(next.rest);
    const vfs_result<dos_path> named =
        canonicalize(box.dos().current_directory(), next.word);
    const bool there = named.ok() && box.vfs()->exists(named.value);
    if (there == negated) {
      return line_outcome::next;
    }
    command = first_word(next.rest);
  }

  if (command.word.empty() || same_word(command.word, "REM")) {
    return line_outcome::next;
  }
  if (same_word(command.word, "EXIT")) {
    return line_outcome::ended;
  }
  if (same_word(command.word, "ECHO")) {
    const std::span<const char> text = without_blanks(command.rest);
    if (!same_word(text, "OFF") && !same_word(text, "ON")) {
      say(box, {text.data(), text.size()});
      say(box, "\r\n");
    }
    return line_outcome::next;
  }

  const vfs_result<dos_path> program = find_command(box, command.word);
  if (!program.ok()) {
    say(box, "Bad command or file name\r\n");
    return line_outcome::next;
  }
  const std::uint16_t error =
      exec(box, {.program = program.value, .tail = command.rest});
  if (error != 0) {
    box.services().report_file(file_action::exec, program.value, 0,
                               vfs_error::access_denied);
    why = error == insufficient_memory_code ? loader_error::insufficient_memory
                                            : loader_error::file_error;
    return line_outcome::next;
  }
  return line_outcome::started;
}

void process_table::save_state(state_sink& out) const {
  if (!active_) {
    return;  // The bytes a run of one program always wrote.
  }
  out.u16(shell_);
  out.u16(current_);
  out.u8(static_cast<std::uint8_t>(depth_));
  for (std::size_t i = 0; i < depth_; ++i) {
    out.u16(parents_[i].psp);
    for (const std::uint16_t word : parents_[i].regs.word) {
      out.u16(word);
    }
    for (const std::uint16_t segment : parents_[i].regs.segment) {
      out.u16(segment);
    }
    out.u16(parents_[i].regs.ip);
    out.u16(parents_[i].regs.flags);
  }
  out.u16(exit_status_);
  out.u8(last_code_);
  out.u32(batch_at_);
  if (named_ended_) {
    out.u8(named_code_);
  }
}

}  // namespace amberfolio::machine
