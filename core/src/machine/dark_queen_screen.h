// SPDX-License-Identifier: AGPL-3.0-only
//
// A block of pixels onto The Dark Queen of Krynn's screen: what
// seam_pixels.h is for the other programs'.
//
// It goes on both of the program's pages (dark_queen.h), but while the
// program is drawing a screen it has not shown yet, it goes on that page
// alone: a player would see the block first and what it belongs to after.
//
// **The mouse's pointer is on the shown one**, drawn by the program over
// what it has kept of the screen there and puts back when the pointer moves.
// So where nothing else is being drawn, the pointer is taken off the screen
// before a block goes on and put back after it (`without_the_pointer()`).

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_face.h"
#include "dark_queen.h"
#include "dark_queen_lettering.h"
#include "seam_pixels.h"

namespace amberfolio::machine::dark_queen {

/// Whether the program's screen is the one the rest of this file draws on.
[[nodiscard]] inline bool draws_in_mode_x(cpu::processor& cpu,
                                          std::uint16_t ds) {
  const auto in_the_window = [](std::uint16_t page) {
    constexpr std::uint16_t first = 0xA000;
    constexpr std::uint16_t past_the_last = 0xB000;
    return page >= first && page < past_the_last;
  };
  return cpu.read_byte(ds, data_video_kind) == video_mode_x &&
         in_the_window(cpu.read_word(ds, data_shown_page)) &&
         in_the_window(cpu.read_word(ds, data_hidden_page));
}

/// The registers a write depends on, as the program left them and put back
/// by the time the program runs again.
class kept_registers {
 public:
  explicit kept_registers(machine& box)
      : box_(box),
        sequencer_index_(box.read_port8(ega::sequencer_index_port)),
        graphics_index_(box.read_port8(ega::graphics_index_port)),
        map_mask_(read(ega::sequencer_index_port, ega::sequencer_data_port,
                       seam_pixels::sequencer_map_mask_index)) {
    for (std::size_t i = 0; i < graphics_.size(); ++i) {
      graphics_[i] = read(ega::graphics_index_port, ega::graphics_data_port,
                          graphics_used[i]);
    }
  }
  ~kept_registers() {
    for (std::size_t i = 0; i < graphics_.size(); ++i) {
      seam_pixels::write_register(box_, ega::graphics_index_port,
                                  ega::graphics_data_port, graphics_used[i],
                                  graphics_[i]);
    }
    seam_pixels::write_register(
        box_, ega::sequencer_index_port, ega::sequencer_data_port,
        seam_pixels::sequencer_map_mask_index, map_mask_);
    box_.write_port8(ega::graphics_index_port, graphics_index_);
    box_.write_port8(ega::sequencer_index_port, sequencer_index_);
  }
  kept_registers(const kept_registers&) = delete;
  kept_registers& operator=(const kept_registers&) = delete;
  kept_registers(kept_registers&&) = delete;
  kept_registers& operator=(kept_registers&&) = delete;

 private:
  static constexpr std::array<std::uint8_t, 4> graphics_used{
      seam_pixels::gc_enable_set_reset_index, seam_pixels::gc_data_rotate_index,
      seam_pixels::gc_write_mode_index, seam_pixels::gc_bit_mask_index};

  [[nodiscard]] std::uint8_t read(std::uint16_t index_port,
                                  std::uint16_t data_port, std::uint8_t index) {
    box_.write_port8(index_port, index);
    return box_.read_port8(data_port);
  }

  machine& box_;
  std::uint8_t sequencer_index_;
  std::uint8_t graphics_index_;
  std::uint8_t map_mask_;
  std::array<std::uint8_t, 4> graphics_{};
};

/// A rect of the screen, in pixels.
struct rect {
  unsigned x;
  unsigned y;
  unsigned width;
  unsigned height;
};

/// Every pixel of `where`, whole. `colour_at(x, y)` is the palette's entry
/// for the block's own column and row.
template <typename ColourAt>
void put_pixels(machine& box, std::uint16_t ds, const rect& where,
                ColourAt colour_at) {
  constexpr unsigned planes = 4;
  cpu::processor& cpu = box.processor();
  const kept_registers kept(box);
  const auto graphics = [&box](std::uint8_t index, std::uint8_t value) {
    seam_pixels::write_register(box, ega::graphics_index_port,
                                ega::graphics_data_port, index, value);
  };
  graphics(seam_pixels::gc_enable_set_reset_index, 0);
  graphics(seam_pixels::gc_data_rotate_index, 0);
  graphics(seam_pixels::gc_write_mode_index, 0);
  graphics(seam_pixels::gc_bit_mask_index, seam_pixels::all_bits);

  const std::uint16_t hidden = cpu.read_word(ds, data_hidden_page);
  const bool not_shown_yet = cpu.read_word(ds, data_drawn_page) == hidden;
  const std::array<std::uint16_t, 2> pages{
      not_shown_yet ? hidden : cpu.read_word(ds, data_shown_page), hidden};
  for (unsigned plane = 0; plane < planes; ++plane) {
    seam_pixels::write_register(box, ega::sequencer_index_port,
                                ega::sequencer_data_port,
                                seam_pixels::sequencer_map_mask_index,
                                static_cast<std::uint8_t>(1U << plane));
    const unsigned first = (plane + planes - (where.x % planes)) % planes;
    for (unsigned y = 0; y < where.height; ++y) {
      const unsigned line = (where.y + y) * page_bytes_a_row;
      for (unsigned x = first; x < where.width; x += planes) {
        const auto offset =
            static_cast<std::uint16_t>(line + ((where.x + x) / planes));
        const std::uint8_t colour = colour_at(x, y);
        for (const std::uint16_t page : pages) {
          cpu.write_byte(page, offset, colour);
        }
      }
    }
  }
}

/// Put back the pointer `without_the_pointer()` took off, if it is off.
/// Whether it was.
inline bool put_the_pointer_back(seam_context& ctx, unsigned slot) {
  constexpr std::uint16_t show_paragraph = 0x12B7;
  constexpr std::uint16_t show = 0x2122;
  if (ctx.scratch(slot) == 0) {
    return false;
  }
  ctx.set_scratch(slot, 0);
  return ctx.call_program(live(ctx, show_paragraph), show, {});
}

/// `draw()` with the pointer off the screen, at a point that is offered again
/// after a call into the program (`seam_context::call_program`): the first
/// time the pointer is taken off, by the program's own routine, and the
/// second it is drawn and the pointer put back. `slot` is a word of the
/// seam's own that says which it is, and while it is not zero the seam holds
/// something (`seam_context::hold_for_points`): one that is switched off
/// between the two puts the pointer back and draws nothing.
template <typename Draw>
void without_the_pointer(seam_context& ctx, unsigned slot, Draw draw) {
  constexpr std::uint16_t hide_paragraph = 0x00D7;
  constexpr std::uint16_t hide = 0x0141;
  if (ctx.scratch(slot) == 0 &&
      ctx.call_program(live(ctx, hide_paragraph), hide, {})) {
    ctx.set_scratch(slot, 1);
    return;
  }
  draw();
  static_cast<void>(put_the_pointer_back(ctx, slot));
}

/// One character at a cell, in the lettering in use: the program's own font,
/// or a text face over it (text_face.h).
inline void put_character(machine& box, std::uint16_t ds, text_face::face face,
                          char character, unsigned column, unsigned row,
                          std::uint8_t ink, std::uint8_t paper) {
  constexpr unsigned cell = lettering::cell;
  const lettering letters(box.processor(), ds, face);
  put_pixels(
      box, ds,
      {.x = column * cell, .y = row * cell, .width = cell, .height = cell},
      [&](unsigned x, unsigned y) {
        return letters.ink(character, x, y) ? ink : paper;
      });
}

}  // namespace amberfolio::machine::dark_queen
