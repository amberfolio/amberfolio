// SPDX-License-Identifier: AGPL-3.0-only
//
// renderer.h has the design; this is straight composition of 320x200 from
// where the CRTC says the picture starts — no panning, no split screen.

#include "amberfolio/machine/renderer.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "dark_queen_pointer.h"

namespace amberfolio::machine {
namespace {

/// Bytes per plane per scanline: 320 pixels at 8 per byte, one bit per
/// plane per pixel.
constexpr std::size_t bytes_per_row = frame_width / 8u;

}  // namespace

void renderer::reset() {
  box_->deadlines().arm(*this, box_->time() + frame_period);
}

void renderer::on_deadline(ticks due) {
  compose();
  box_->display().complete(due);
  box_->deadlines().arm(*this, due + frame_period);
}

void renderer::compose() const {
  framebuffer& target = box_->display();
  const std::span<std::uint8_t> pixels = target.writable_pixels();
  if (video_->shows_256_colors()) {
    compose_chunky(target, pixels);
  } else {
    compose_planar(target, pixels);
  }

  // The mouse cursor, over the finished picture and never into the planes
  // (mouse.h, #683). Nothing is drawn unless a mouse is plugged in and the
  // program has it showing.
  box_->pointer().compose(pixels, target.writable_cover());

  // One program's pointer is in the planes, and so in the picture already.
  // What it lies over is covered all the same (#698).
  dark_queen::cover_the_pointer(*box_, target);
}

void renderer::compose_chunky(framebuffer& target,
                              std::span<std::uint8_t> pixels) const {
  target.set_colors(palette_entries);
  for (unsigned i = 0; i < palette_entries; ++i) {
    target.set_palette_entry(i,
                             video_->dac_color(static_cast<std::uint8_t>(i)));
  }
  for (std::size_t at = 0; at < pixels.size(); ++at) {
    pixels[at] = video_->color_byte(static_cast<std::uint32_t>(at));
  }
}

void renderer::compose_planar(framebuffer& target,
                              std::span<std::uint8_t> pixels) const {
  target.set_colors(planar_colors);
  for (unsigned i = 0; i < planar_colors; ++i) {
    target.set_palette_entry(i, video_->palette_color(i));
  }

  for (std::size_t row = 0; row < frame_height; ++row) {
    for (std::size_t byte_col = 0; byte_col < bytes_per_row; ++byte_col) {
      const std::size_t offset =
          video_->start_address() + row * bytes_per_row + byte_col;
      const std::array<std::uint8_t, ega::plane_count> plane_bytes{
          video_->plane_byte(0, static_cast<std::uint16_t>(offset)),
          video_->plane_byte(1, static_cast<std::uint16_t>(offset)),
          video_->plane_byte(2, static_cast<std::uint16_t>(offset)),
          video_->plane_byte(3, static_cast<std::uint16_t>(offset)),
      };

      for (std::size_t bit = 0; bit < 8; ++bit) {
        const unsigned shift = 7u - static_cast<unsigned>(bit);
        std::uint8_t index = 0;
        for (unsigned plane = 0; plane < ega::plane_count; ++plane) {
          const unsigned pixel_bit = (plane_bytes[plane] >> shift) & 1u;
          index = static_cast<std::uint8_t>(index | (pixel_bit << plane));
        }

        const std::size_t col = byte_col * 8 + bit;
        pixels[row * std::size_t{frame_width} + col] = index;
      }
    }
  }
}

}  // namespace amberfolio::machine
