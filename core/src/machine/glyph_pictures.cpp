// SPDX-License-Identifier: AGPL-3.0-only
//
// Lettering that is pictures (glyph_pictures.h).

#include "amberfolio/machine/glyph_pictures.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/screen_text.h"
#include "amberfolio/machine/text_face.h"
#include "scene_parts.h"

namespace amberfolio::machine::glyph_pictures {

location find(std::span<const std::uint8_t> ram, std::uint32_t image_base,
              const program_profile& profile) noexcept {
  location out;
  if (profile.data_glyph_images == 0) {
    return out;
  }
  const scene_memory now(ram, image_base + profile.dgroup_offset());
  const std::uint32_t glyphs =
      now.follow(profile.data_glyph_images, picture_header + glyphs_bytes);
  if (glyphs == 0) {
    return out;
  }
  out.glyphs = glyphs + picture_header;
  const std::uint32_t paper =
      now.follow(profile.data_paper_image, picture_header + paper_bytes);
  out.paper = paper == 0 ? 0 : paper + picture_header;
  return out;
}

std::uint8_t paper_at(std::span<const std::uint8_t> ram, const location& at,
                      unsigned x, unsigned y) noexcept {
  if (at.paper == 0 || x >= frame_width || y >= paper_lines) {
    return 0;
  }
  const std::size_t where = at.paper + (std::size_t{y} * frame_width) + x;
  return where < ram.size() ? ram[where] : 0;
}

glyph_set own(std::span<const std::uint8_t> ram, const location& at) noexcept {
  glyph_set out{};
  if (at.glyphs == 0 || at.glyphs + glyphs_bytes > ram.size()) {
    return out;
  }
  for (std::size_t index = 0; index < out.size(); ++index) {
    std::ranges::copy(ram.subspan(at.glyphs + (index * cell_bytes), cell_bytes),
                      out[index].begin());
  }
  return out;
}

glyph pictured(std::span<const std::uint8_t, text_cell_pixels> bits) noexcept {
  const auto lit = [&](std::size_t x, std::size_t y) {
    return (bits[y] & (0x80U >> x)) != 0;
  };
  glyph out{};
  for (std::size_t y = 0; y < text_cell_pixels; ++y) {
    for (std::size_t x = 0; x < text_cell_pixels; ++x) {
      const bool under = (x > 0 && lit(x - 1, y)) || (y > 0 && lit(x, y - 1)) ||
                         (x > 0 && y > 0 && lit(x - 1, y - 1));
      out[(y * text_cell_pixels) + x] = lit(x, y) ? ink
                                        : under   ? shadow
                                                  : clear;
    }
  }
  return out;
}

glyph faced(text_face::face face, unsigned index) noexcept {
  std::array<std::uint8_t, text_cell_pixels> rows{};
  for (unsigned row = 0; row < rows.size(); ++row) {
    rows[row] =
        static_cast<std::uint8_t>(text_face::row(face, index, row) << 1U);
  }
  return pictured(rows);
}

void apply(text_face::face face, glyph_set& glyphs) noexcept {
  if (face == text_face::face::program) {
    return;
  }
  for (unsigned index = 0; index < glyphs.size(); ++index) {
    if (!text_face::replaces(index)) {
      continue;
    }
    glyphs[index] = faced(face, index);
  }
}

std::array<std::uint8_t, program_font_bytes> bits_of(
    const glyph_set& glyphs) noexcept {
  std::array<std::uint8_t, program_font_bytes> out{};
  for (std::size_t i = 0; i < out.size() * 8; ++i) {
    if (glyphs[i / cell_bytes][i % cell_bytes] == ink) {
      out[i / 8] = static_cast<std::uint8_t>(out[i / 8] | (0x80U >> (i % 8)));
    }
  }
  return out;
}

}  // namespace amberfolio::machine::glyph_pictures
