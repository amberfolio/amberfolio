// SPDX-License-Identifier: AGPL-3.0-only
//
// A block of the sixteen colours onto the program's screen, for the seams
// that draw with their own hands: the automap's panel (`seam_automap.cpp`)
// and the journal's pictures (`seam_journal.cpp`).
//
// **Two kinds of screen.** Three of the programs run mode 0Dh, four planes
// of a bit a pixel, and a colour reaches them one plane at a time through
// the sequencer's map mask (docs/seams.md §3, the eighth primitive). Pools
// of Darkness runs mode 13h, a byte a pixel, whose first sixteen DAC
// entries are the same sixteen colours; there the byte is the colour, and
// no register is written: chain-4 has the map mask, and the graphics
// controller's mode register holds the shift that makes the picture.
//
// Which kind it is, is the mode the BIOS last set (`screen_of()`): Pools of
// Darkness can be set up for an EGA, and then runs mode 0Dh as the others do.

#pragma once

#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/service_floor.h"

namespace amberfolio::machine::seam_pixels {

/// How the program's screen keeps a pixel.
enum class screen_format : std::uint8_t {
  planes,
  byte_a_pixel,
};

/// The graphics-controller registers a plane-select write needs, and the
/// values a write mode 0 byte-for-byte copy wants: no set/reset
/// substitution, no rotate and no logical function, and every bit of the
/// byte taken from the CPU rather than from the latches.
inline constexpr std::uint8_t gc_enable_set_reset_index = 1;
inline constexpr std::uint8_t gc_data_rotate_index = 3;
inline constexpr std::uint8_t gc_write_mode_index = 5;
inline constexpr std::uint8_t gc_bit_mask_index = 8;
inline constexpr std::uint8_t sequencer_map_mask_index = 2;
inline constexpr std::uint8_t all_planes = 0x0F;
inline constexpr std::uint8_t all_bits = 0xFF;

/// The screen: page zero, the one displayed, 320 pixels across.
inline constexpr std::uint16_t video_window_segment = 0xA000;
inline constexpr std::uint16_t plane_bytes_per_row = 40;
inline constexpr std::uint16_t pixels_per_row = 320;

/// A rect of the screen in the planes' units: byte columns of eight
/// pixels, both ends inclusive, and pixel rows.
struct block {
  std::uint16_t first_column;
  std::uint16_t last_column;
  std::uint16_t top;
  std::uint16_t rows;
};

/// The screen the program is showing, off the BIOS's own record of its
/// mode. Only mode 13h is a byte a pixel.
[[nodiscard]] inline screen_format screen_of(machine& box) {
  constexpr std::uint8_t mode_256_colours = 0x13;
  return box.processor().read_byte(bda::segment, bda::video_mode) ==
                 mode_256_colours
             ? screen_format::byte_a_pixel
             : screen_format::planes;
}

inline void write_register(machine& box, std::uint16_t index_port,
                           std::uint16_t data_port, std::uint8_t index,
                           std::uint8_t value) {
  box.write_port8(index_port, index);
  box.write_port8(data_port, value);
}

/// Every pixel of `where`, whole. `colour_at(x, row)` is the colour, 0 to
/// 15, at screen column `x` of the block's row `row`.
///
/// On planes the registers a write mode 0 copy depends on are set rather
/// than assumed, since they cannot be read back, and left as the program's
/// own drawing primitives leave them.
template <typename ColourAt>
void put(machine& box, const block& where, ColourAt colour_at) {
  cpu::processor& cpu = box.processor();

  if (screen_of(box) == screen_format::byte_a_pixel) {
    for (std::uint16_t row = 0; row < where.rows; ++row) {
      const auto line =
          static_cast<std::uint16_t>((where.top + row) * pixels_per_row);
      const unsigned end = (where.last_column + 1U) * 8U;
      for (unsigned x = where.first_column * 8U; x < end; ++x) {
        cpu.write_byte(video_window_segment,
                       static_cast<std::uint16_t>(line + x), colour_at(x, row));
      }
    }
    return;
  }

  write_register(box, ega::graphics_index_port, ega::graphics_data_port,
                 gc_enable_set_reset_index, 0);
  write_register(box, ega::graphics_index_port, ega::graphics_data_port,
                 gc_data_rotate_index, 0);
  write_register(box, ega::graphics_index_port, ega::graphics_data_port,
                 gc_write_mode_index, 0);
  write_register(box, ega::graphics_index_port, ega::graphics_data_port,
                 gc_bit_mask_index, all_bits);

  for (std::uint8_t plane = 0; plane < ega::plane_count; ++plane) {
    write_register(box, ega::sequencer_index_port, ega::sequencer_data_port,
                   sequencer_map_mask_index,
                   static_cast<std::uint8_t>(1U << plane));
    for (std::uint16_t row = 0; row < where.rows; ++row) {
      const auto line =
          static_cast<std::uint16_t>((where.top + row) * plane_bytes_per_row);
      for (unsigned column = where.first_column; column <= where.last_column;
           ++column) {
        std::uint8_t bits = 0;
        for (unsigned bit = 0; bit < 8; ++bit) {
          const std::uint8_t colour = colour_at((column * 8U) + bit, row);
          if (((colour >> plane) & 1U) != 0) {
            bits = static_cast<std::uint8_t>(bits | (0x80U >> bit));
          }
        }
        cpu.write_byte(video_window_segment,
                       static_cast<std::uint16_t>(line + column), bits);
      }
    }
  }

  write_register(box, ega::sequencer_index_port, ega::sequencer_data_port,
                 sequencer_map_mask_index, all_planes);
}

}  // namespace amberfolio::machine::seam_pixels
