// SPDX-License-Identifier: AGPL-3.0-only
//
// What the automap panel is drawn with, into a buffer of its own: the
// strokes of a wall and a door, the marks, and the label's lettering.
// Shared by the panel of the four programs with one map format
// (`seam_automap.cpp`) and The Dark Queen of Krynn's, whose maps are of
// their own (`seam_dark_queen_automap.cpp`), so that a door is the same
// door on both.
//
// Nothing here reads the machine or writes to its screen.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "amberfolio/machine/automap.h"

namespace amberfolio::machine::automap_draw {

using panel_pixels = std::array<std::uint8_t, automap_panel_pixels>;

/// The panel's bounds as signed numbers, because everything that draws
/// works in offsets that can go negative before they are clipped.
inline constexpr int panel_width = static_cast<int>(automap_panel_width);
inline constexpr int panel_height = static_cast<int>(automap_panel_height);

/// EGA palette indices, chosen the way the proven design chose them and
/// for the same reason: the panel has to read on whatever floor colour the
/// area turns out to have.
inline constexpr std::uint8_t colour_black = 0;
inline constexpr std::uint8_t colour_brown = 6;
inline constexpr std::uint8_t colour_grey = 7;
inline constexpr std::uint8_t colour_green = 10;
inline constexpr std::uint8_t colour_cyan = 11;
/// A door leaf. Yellow, and the one colour on this panel a wall may not
/// be.
inline constexpr std::uint8_t colour_door = 14;
inline constexpr std::uint8_t colour_white = 15;

/// The glyphs a label is set in, laid out as the programs lay theirs out:
/// sixty-four of eight bytes, one byte to a scanline, bit 0x80 the leftmost
/// pixel, indexed by the character upper-cased and taken modulo sixty-four.
inline constexpr std::uint16_t font_glyphs = 64;
inline constexpr std::uint16_t font_glyph_bytes = 8;
inline constexpr std::uint16_t font_bytes = font_glyphs * font_glyph_bytes;
using font_table = std::array<std::uint8_t, font_bytes>;

/// One pixel, or nothing outside the panel.
void put(panel_pixels& panel, int x, int y, std::uint8_t colour) noexcept;

/// One cell's wall stroke along one lane.
///
/// `thick` grows the stroke inward from the cell's edge, `inset` shortens
/// it at both ends, and `gap` opens a hole in the middle of it. Between
/// them those three draw all three kinds of border the panel has: a solid
/// wall is one pixel thick and unbroken, a way through is one pixel thick
/// with the middle missing and a stub at each end, and a door is a
/// two-pixel leaf inset by one so it reads as a door *within* the wall
/// rather than as a differently coloured wall.
void stroke(panel_pixels& panel, int x0, int y0, unsigned lane, int thick,
            int inset, int gap, std::uint8_t colour) noexcept;

/// The five-by-five marks the panel draws in a cell, one bit per pixel
/// from bit 4 down.
using mark_rows = std::array<std::uint8_t, 5>;
extern const mark_rows mark_entrance;
extern const mark_rows mark_exit;

/// The party's own, by the way it faces: 0 north, 2 east, 4 south, 6 west.
[[nodiscard]] const mark_rows& arrow_for(unsigned facing) noexcept;

/// A mark in a cell: five pixels of black under it first, so it reads as
/// a mark whatever the floor is, and clear of the one-pixel wall strokes
/// on all four sides.
void draw_mark(panel_pixels& panel, int x0, int y0, const mark_rows& rows,
               std::uint8_t colour) noexcept;

/// A door's leaf on the party's own square, after the party's mark: the
/// same two-pixel leaf `stroke()` draws, but under the mark's white, so
/// the arrow stays whole and the door beside it reads as a door.
void leaf_beside_mark(panel_pixels& panel, int x0, int y0,
                      unsigned lane) noexcept;

/// `name` into the band beside the map, in lines that end above row
/// `bottom`: greedy word wrap to the band's columns, each line centred.
///
/// A word too long for a whole line on its own is broken at the last soft
/// break that still leaves room for the hyphen, and the remainder wraps —
/// so a name marked `WILDER|NESS` sets as `WILDER-` over `NESS`, and one
/// with a hyphen of its own, `THRI-KREEN`, breaks after it. With no
/// marker at all, which is the `AREA <n>` fallback and any name nobody
/// has marked yet, it takes what fits. That is the deliberate answer
/// rather than an oversight: a new name never vanishes, it just breaks in
/// an ugly place until somebody puts a marker in it.
void draw_label(panel_pixels& panel, std::string_view name,
                const font_table& font, int bottom = panel_height) noexcept;

}  // namespace amberfolio::machine::automap_draw
