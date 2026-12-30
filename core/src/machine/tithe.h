// SPDX-License-Identifier: AGPL-3.0-only
//
// The Candle Tithe, an original demo program, for the seams and the reads
// that work on it: where it keeps what they ask about, and what of its
// routines they call or watch.
//
// Everything is in one block at the first byte of the loaded image, made to
// be read from outside and at offsets that never move from one build to the
// next, behind a signature and a version (`recognized()`). A block that says
// anything else is not the one below, and nothing here is believed.
//
// The screen is mode 13h, chained, one page: a byte a pixel at
// A000:y*320+x. The program never touches the sequencer, the graphics
// controller or the CRTC, so a pixel is a write and nothing else. The first
// sixteen colours have the parts the usual sixteen have. The mouse's cursor
// is the driver's own, which is never in video memory here (mouse.h).

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"

namespace amberfolio::machine::tithe {

/// TITHE.EXE.
inline constexpr std::string_view fingerprint =
    "ca5723d4170119f1ca64d55a11bafeeaafb96d204005d608b7fd7acd70bf6f14";

/// `others` and this program, for a seam's `fingerprints` (seam.h).
template <std::size_t N>
[[nodiscard]] constexpr std::array<std::string_view, N + 1> and_this_program(
    const std::array<std::string_view, N>& others) noexcept {
  std::array<std::string_view, N + 1> out{};
  for (std::size_t i = 0; i < N; ++i) {
    out[i] = others[i];
  }
  out[N] = fingerprint;
  return out;
}

// ---- The block's data -----------------------------------------------------

inline constexpr std::array<std::uint8_t, 8> signature{'A', 'F', 'T', 'I',
                                                       'T', 'H', 'E', 0};
inline constexpr std::uint16_t block_version = 0x0008;  // a word
inline constexpr std::uint16_t known_version = 1;

/// What the program is doing.
inline constexpr std::uint16_t block_mode = 0x0010;
inline constexpr std::uint8_t mode_title = 0;
inline constexpr std::uint8_t mode_exploring = 1;
inline constexpr std::uint8_t mode_meeting = 2;
inline constexpr std::uint8_t mode_fighting = 3;

/// Which command line is up.
inline constexpr std::uint16_t block_bar = 0x0011;
inline constexpr std::uint8_t bar_party = 1;

/// The party's place: column, row and facing (0 north, 2 east, 4 south, 6
/// west), in map order.
inline constexpr std::uint16_t block_column = 0x0012;
inline constexpr std::uint16_t block_row = 0x0013;
inline constexpr std::uint16_t block_facing = 0x0014;

/// Written from outside: what the program is to keep off. While a page has
/// the whole screen it draws nothing, acts on no key and no click, and goes
/// on asking for them.
inline constexpr std::uint16_t block_covered = 0x0015;
inline constexpr std::uint8_t covered_screen = 0x01;
inline constexpr std::uint8_t covered_roster = 0x02;

inline constexpr std::uint16_t block_map_number = 0x0016;
/// One when the message being printed wipes the text window first.
inline constexpr std::uint16_t block_message_wipes = 0x0017;
inline constexpr std::uint16_t block_map = 0x0018;   // far (tithe_map.h)
inline constexpr std::uint16_t block_font = 0x001C;  // far
/// The name of the place the party is in, far: capitals, ended by a zero.
inline constexpr std::uint16_t block_place = 0x0020;
inline constexpr std::uint16_t block_bar_length = 0x0026;  // a word
/// The letter the command line was left by.
inline constexpr std::uint16_t block_answer = 0x0028;
/// The glyph about to be drawn, and its eight rows.
inline constexpr std::uint16_t block_glyph = 0x0029;
inline constexpr std::uint16_t block_glyph_rows = 0x0030;
/// A click on a page that has the whole screen: one, until whoever put the
/// page there takes it; and the cell it was on.
inline constexpr std::uint16_t block_clicked = 0x0038;
inline constexpr std::uint16_t block_click_column = 0x0039;
inline constexpr std::uint16_t block_click_row = 0x003A;
/// At `moment`: how long the line of a fight has stood, and how much longer
/// it will be left, which may be made more. Words, in turns of the clock.
inline constexpr std::uint16_t block_line_stood = 0x003C;
inline constexpr std::uint16_t block_line_stays = 0x003E;
inline constexpr std::uint32_t clock_rate = 120;  // a second
/// The command line's words, ended by a zero, a space between them; each is
/// chosen by its first letter.
inline constexpr std::uint16_t block_bar_words = 0x0040;
inline constexpr unsigned bar_words_room = 48;

// ---- Its routines ---------------------------------------------------------

// Far, in C's order: at the first instruction the far return is at SS:SP
// and the first argument four bytes above it.
inline constexpr std::uint16_t key_waiting = 0x0400;
inline constexpr std::uint16_t draw_frame = 0x0440;  // left, top, right, bottom
inline constexpr std::uint16_t print_message = 0x0450;  // a far string
inline constexpr std::uint16_t draw_roster = 0x0460;
inline constexpr std::uint16_t redraw_screen = 0x0470;
inline constexpr std::uint16_t first_argument = 4;

// The places it only passes, there to be watched.

/// A glyph's rows are at `block_glyph_rows` and are drawn from there next.
inline constexpr std::uint16_t glyph_ready = 0x0490;
/// A command line's words are made and not drawn; what is added is drawn,
/// and can be chosen, as the program's own.
inline constexpr std::uint16_t bar_ready = 0x04A0;
/// A word has been chosen and not acted on. A zero for its letter, and it
/// has not been.
inline constexpr std::uint16_t bar_answered = 0x04B0;
/// A turn of any wait: for a key, a word or a click.
inline constexpr std::uint16_t waiting = 0x04C0;
/// A line of a fight is up that the program will move on from by itself.
inline constexpr std::uint16_t moment = 0x04D0;

// ---- The screen -----------------------------------------------------------

inline constexpr std::uint8_t video_mode = 0x13;
inline constexpr std::uint16_t video_segment = 0xA000;
inline constexpr unsigned screen_width = 320;
inline constexpr unsigned cell = 8;
inline constexpr unsigned screen_columns = 40;

/// Its text is one table of sixty-four glyphs, by the character modulo
/// sixty-four.
inline constexpr unsigned font_bytes = 512;

// ---- What it is reached through -------------------------------------------

/// Whether the block is the one this file describes. `byte_at` is a byte of
/// it.
template <typename ByteAt>
[[nodiscard]] bool recognized(ByteAt byte_at) {
  for (std::size_t i = 0; i < signature.size(); ++i) {
    if (byte_at(static_cast<std::uint16_t>(i)) != signature[i]) {
      return false;
    }
  }
  return byte_at(block_version) == known_version &&
         byte_at(block_version + 1) == 0;
}

/// A far pointer, or one that points nowhere.
struct far_pointer {
  std::uint16_t segment{};
  std::uint16_t offset{};

  /// Whether `reach` bytes from it are in its segment, past the vectors and
  /// short of the video window.
  [[nodiscard]] constexpr bool sound(std::uint32_t reach) const noexcept {
    return segment != 0 && offset + reach <= 0x10000U &&
           (std::uint32_t{segment} << 4U) + offset + reach <=
               video_window.first;
  }
  [[nodiscard]] constexpr std::uint16_t plus(unsigned by) const noexcept {
    return static_cast<std::uint16_t>(offset + by);
  }
};

/// The block, for a handler of a seam's.
class block {
 public:
  block(machine& box, const seam_context& ctx) noexcept
      : cpu_(box.processor()),
        segment_(static_cast<std::uint16_t>(ctx.image_base() >> 4U)) {}

  [[nodiscard]] std::uint16_t segment() const noexcept { return segment_; }

  [[nodiscard]] std::uint8_t byte(std::uint16_t at) const {
    return cpu_.read_byte(segment_, at);
  }
  [[nodiscard]] std::uint16_t word(std::uint16_t at) const {
    return cpu_.read_word(segment_, at);
  }
  [[nodiscard]] far_pointer pointer(std::uint16_t at) const {
    return {.segment = word(static_cast<std::uint16_t>(at + 2U)),
            .offset = word(at)};
  }
  void put(std::uint16_t at, std::uint8_t value) const {
    cpu_.write_byte(segment_, at, value);
  }
  void put_word(std::uint16_t at, std::uint16_t value) const {
    cpu_.write_word(segment_, at, value);
  }

  [[nodiscard]] bool is_known() const {
    return recognized([this](std::uint16_t at) { return byte(at); });
  }

  [[nodiscard]] bool covers(std::uint8_t what) const {
    return (byte(block_covered) & what) != 0;
  }
  void cover(std::uint8_t what, bool on) const {
    const std::uint8_t was = byte(block_covered);
    put(block_covered,
        static_cast<std::uint8_t>(on ? was | what : was & ~unsigned{what}));
  }

  /// The party's own command line, while the party is exploring.
  [[nodiscard]] bool at_the_partys_bar() const {
    return byte(block_mode) == mode_exploring && byte(block_bar) == bar_party;
  }

 private:
  cpu::processor& cpu_;
  std::uint16_t segment_;
};

/// The key at the head of the BIOS's ring, or zero; and it off the ring. The
/// program asks the BIOS and takes no keyboard interrupt of its own.
[[nodiscard]] inline std::uint16_t key_at_hand(cpu::processor& cpu) {
  const std::uint16_t head =
      cpu.read_word(bda::segment, bda::keyboard_buffer_head);
  return head == cpu.read_word(bda::segment, bda::keyboard_buffer_tail)
             ? std::uint16_t{0}
             : cpu.read_word(bda::segment, head);
}
inline void drop_the_key(cpu::processor& cpu) {
  auto next = static_cast<std::uint16_t>(
      cpu.read_word(bda::segment, bda::keyboard_buffer_head) + 2U);
  if (next >= bda::keyboard_buffer_end) {
    next = bda::keyboard_buffer;
  }
  cpu.write_word(bda::segment, bda::keyboard_buffer_head, next);
}

/// A key put on an empty ring, for the program to read next.
inline void give_a_key(cpu::processor& cpu, std::uint16_t key) {
  const std::uint16_t tail =
      cpu.read_word(bda::segment, bda::keyboard_buffer_tail);
  auto next = static_cast<std::uint16_t>(tail + 2U);
  if (next >= bda::keyboard_buffer_end) {
    next = bda::keyboard_buffer;
  }
  cpu.write_word(bda::segment, tail, key);
  cpu.write_word(bda::segment, bda::keyboard_buffer_tail, next);
}

[[nodiscard]] inline bool draws_a_byte_a_pixel(cpu::processor& cpu) {
  return cpu.read_byte(bda::segment, bda::video_mode) == video_mode;
}

/// Where a pixel is in the video segment.
[[nodiscard]] constexpr std::uint16_t pixel_at(unsigned x,
                                               unsigned y) noexcept {
  return static_cast<std::uint16_t>((y * screen_width) + x);
}

struct rect {
  unsigned x;
  unsigned y;
  unsigned width;
  unsigned height;
};

/// `colour_at` of each pixel of `where`, by its place in it.
template <typename ColourAt>
void put_pixels(cpu::processor& cpu, const rect& where, ColourAt colour_at) {
  for (unsigned y = 0; y < where.height; ++y) {
    for (unsigned x = 0; x < where.width; ++x) {
      cpu.write_byte(video_segment, pixel_at(where.x + x, where.y + y),
                     colour_at(x, y));
    }
  }
}

/// The program's font as it is now, or false before it has one.
[[nodiscard]] inline bool read_font(cpu::processor& cpu, const block& fixed,
                                    std::array<std::uint8_t, font_bytes>& out) {
  const far_pointer font = fixed.pointer(block_font);
  if (!font.sound(font_bytes)) {
    return false;
  }
  for (unsigned i = 0; i < font_bytes; ++i) {
    out[i] = cpu.read_byte(font.segment, font.plus(i));
  }
  return true;
}

}  // namespace amberfolio::machine::tithe
