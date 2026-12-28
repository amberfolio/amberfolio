// SPDX-License-Identifier: AGPL-3.0-only

#include "automap_draw.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "amberfolio/machine/automap.h"
#include "automap_faces.h"

namespace amberfolio::machine::automap_draw {
namespace {

using map_format::lane_east;
using map_format::lane_north;
using map_format::lane_south;
using map_format::lane_west;
using map_format::soft_break;

/// The glyph box in the signed numbers everything that draws works in.
constexpr int glyph_rows = static_cast<int>(font_glyph_bytes);
constexpr int glyph_columns = 8;

/// The five-by-five marks the panel draws in a cell, one bit per pixel
/// from bit 4 down. Drawn for this project, like every other glyph in
/// this tree (font.h): nothing here is anybody else's bitmap.
constexpr mark_rows glyph_north{0x04, 0x0E, 0x1F, 0x04, 0x04};
constexpr mark_rows glyph_east{0x04, 0x02, 0x1F, 0x02, 0x04};
constexpr mark_rows glyph_south{0x04, 0x04, 0x1F, 0x0E, 0x04};
constexpr mark_rows glyph_west{0x04, 0x08, 0x1F, 0x08, 0x04};

/// One run of text into the panel, in the program's own glyphs.
///
/// Rasterized here, into a panel's own linear buffer, rather than by
/// calling the program's text primitive: the screen is planar and the
/// program's, the panel is linear and this seam's, and the panel goes
/// onto the planes in one piece. The glyphs are the same bytes the
/// program draws its own menus with, so the label is pixel-identical to
/// the text around it — which is what "in the game's own font" has to
/// mean to be worth claiming.
void draw_text(panel_pixels& panel, int x, int y, std::string_view text,
               std::uint8_t colour, const font_table& font) noexcept {
  for (const char ch : text) {
    auto code = static_cast<std::uint8_t>(ch);
    if (code >= 0x61 && code <= 0x7A) {
      code = static_cast<std::uint8_t>(code - 0x20);
    }
    const auto glyph = static_cast<std::size_t>(code % font_glyphs) *
                       static_cast<std::size_t>(font_glyph_bytes);
    for (int row = 0; row < glyph_rows; ++row) {
      const std::uint8_t bits = font[glyph + static_cast<std::size_t>(row)];
      for (int bit = 0; bit < glyph_columns; ++bit) {
        if (((bits >> (glyph_columns - 1 - bit)) & 1U) != 0) {
          put(panel, x + bit, y + row, colour);
        }
      }
    }
    x += glyph_columns;
  }
}

/// How wide a word prints, up to the next space or the end of the label.
/// Soft-break markers are not characters and cost no column.
[[nodiscard]] std::size_t word_columns(std::string_view text) noexcept {
  std::size_t columns = 0;
  for (const char ch : text) {
    if (ch == ' ') {
      break;
    }
    if (ch != soft_break) {
      ++columns;
    }
  }
  return columns;
}

/// Where the band's first line of text sits, and how far apart the lines
/// are: an eight-pixel glyph with two pixels of leading. The top matches
/// the inset the map's own first row of cells has from the panel's edge.
constexpr int label_top = 8;
constexpr int label_line_pitch = 10;

/// The label's colour: the yellow the program highlights its own text in.
/// The same index the door leaves are drawn in, and deliberately so —
/// this panel has one accent colour and it is the game's.
constexpr std::uint8_t colour_label = 14;

}  // namespace

void put(panel_pixels& panel, int x, int y, std::uint8_t colour) noexcept {
  if (x < 0 || y < 0 || x >= panel_width || y >= panel_height) {
    return;
  }
  panel[(static_cast<std::size_t>(y) * automap_panel_width) +
        static_cast<std::size_t>(x)] = colour;
}

void stroke(panel_pixels& panel, int x0, int y0, unsigned lane, int thick,
            int inset, int gap, std::uint8_t colour) noexcept {
  const auto cell = static_cast<int>(automap_cell_pixels);
  const int first = (cell - gap) / 2;
  const int last = first + gap;
  for (int t = 0; t < thick; ++t) {
    for (int i = inset; i < cell - inset; ++i) {
      if (gap > 0 && i >= first && i < last) {
        continue;
      }
      switch (lane) {
        case lane_north:
          put(panel, x0 + i, y0 + t, colour);
          break;
        case lane_south:
          put(panel, x0 + i, y0 + cell - 1 - t, colour);
          break;
        case lane_west:
          put(panel, x0 + t, y0 + i, colour);
          break;
        default:
          put(panel, x0 + cell - 1 - t, y0 + i, colour);
          break;
      }
    }
  }
}

const mark_rows mark_entrance{0x0E, 0x1F, 0x1B, 0x1B, 0x1B};
const mark_rows mark_exit{0x10, 0x18, 0x1C, 0x1E, 0x1F};

const mark_rows& arrow_for(unsigned facing) noexcept {
  switch (facing & 7U) {
    case lane_north:
      return glyph_north;
    case lane_east:
      return glyph_east;
    case lane_south:
      return glyph_south;
    default:
      return glyph_west;
  }
}

void draw_mark(panel_pixels& panel, int x0, int y0, const mark_rows& rows,
               std::uint8_t colour) noexcept {
  const auto cell = static_cast<int>(automap_cell_pixels);
  for (int y = 1; y < cell - 1; ++y) {
    for (int x = 1; x < cell - 1; ++x) {
      put(panel, x0 + x, y0 + y, colour_black);
    }
  }
  const int inset = (cell - 5) / 2;
  for (int row = 0; row < 5; ++row) {
    for (int bit = 0; bit < 5; ++bit) {
      if (((rows[static_cast<std::size_t>(row)] >> (4 - bit)) & 1U) != 0) {
        put(panel, x0 + inset + bit, y0 + inset + row, colour);
      }
    }
  }
}

void leaf_beside_mark(panel_pixels& panel, int x0, int y0,
                      unsigned lane) noexcept {
  const auto cell = static_cast<int>(automap_cell_pixels);
  constexpr int leaf_thick = 2;
  constexpr int leaf_inset = 1;
  for (int t = 0; t < leaf_thick; ++t) {
    for (int i = leaf_inset; i < cell - leaf_inset; ++i) {
      int x = x0 + i;
      int y = y0 + t;
      switch (lane) {
        case lane_north:
          break;
        case lane_south:
          y = y0 + cell - 1 - t;
          break;
        case lane_west:
          x = x0 + t;
          y = y0 + i;
          break;
        default:
          x = x0 + cell - 1 - t;
          y = y0 + i;
          break;
      }
      if (x < 0 || y < 0 || x >= panel_width || y >= panel_height) {
        continue;
      }
      const std::size_t at_pixel =
          (static_cast<std::size_t>(y) * automap_panel_width) +
          static_cast<std::size_t>(x);
      if (panel[at_pixel] != colour_white) {
        panel[at_pixel] = colour_door;
      }
    }
  }
}

void draw_label(panel_pixels& panel, std::string_view name,
                const font_table& font, int bottom) noexcept {
  constexpr auto columns = static_cast<std::size_t>(automap_text_columns);
  constexpr int band_x = static_cast<int>(automap_band_x);
  constexpr int band_width =
      static_cast<int>(automap_panel_width - automap_band_x);
  std::array<char, columns> line{};
  std::size_t p = 0;
  int y = label_top;
  while (p < name.size() && y + glyph_rows <= bottom) {
    std::size_t filled = 0;
    while (p < name.size() && name[p] == ' ') {
      ++p;
    }
    while (p < name.size()) {
      const std::size_t width = word_columns(name.substr(p));
      const std::size_t separator = filled > 0 ? 1U : 0U;
      if (filled + separator + width <= columns) {
        if (separator != 0) {
          line[filled++] = ' ';
        }
        for (; p < name.size() && name[p] != ' '; ++p) {
          if (name[p] != soft_break) {
            line[filled++] = name[p];
          }
        }
        // Past the space that ended it, so the next pass measures the
        // next word rather than an empty one and pads the line out with
        // separators until it runs out of columns.
        while (p < name.size() && name[p] == ' ') {
          ++p;
        }
        continue;
      }
      if (filled > 0) {
        // It will fit on a line of its own; leave it for the next one.
        break;
      }

      // Alone on the line and still too long: break at the last marker
      // or hyphen that fits, and take what fits where there is none. A
      // marker adds its hyphen; a hyphen of the name's own ends the line
      // as it is.
      std::size_t cut = 0;
      bool marked = false;
      bool hyphen = false;
      std::size_t seen = 0;
      for (std::size_t q = p; q < name.size() && name[q] != ' '; ++q) {
        if (name[q] == soft_break) {
          if (seen + 1 <= columns) {
            cut = q;
            marked = true;
            hyphen = false;
          }
          continue;
        }
        ++seen;
        if (name[q] == '-' && seen <= columns) {
          cut = q + 1;
          marked = true;
          hyphen = true;
        }
      }
      if (marked) {
        for (std::size_t q = p; q < cut; ++q) {
          if (name[q] != soft_break) {
            line[filled++] = name[q];
          }
        }
        if (hyphen) {
          p = cut;
        } else {
          line[filled++] = '-';
          p = cut + 1;
        }
      } else {
        for (; filled < columns && p < name.size() && name[p] != ' '; ++p) {
          if (name[p] != soft_break) {
            line[filled++] = name[p];
          }
        }
      }
      break;
    }

    draw_text(
        panel,
        band_x +
            ((band_width - (static_cast<int>(filled) * glyph_columns)) / 2),
        y, std::string_view{line.data(), filled}, colour_label, font);
    y += label_line_pitch;
  }
}

}  // namespace amberfolio::machine::automap_draw
