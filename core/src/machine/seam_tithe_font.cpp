// SPDX-License-Identifier: AGPL-3.0-only
//
// The lettering seams (seam_font.cpp) on The Candle Tithe: the same two
// faces, over a font of the program's own.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **Every glyph passes one place** with its number and its eight rows in the
// block, the rows copied there from the font to be drawn from there next.
// They are held out to be changed, and are written for the next glyph
// whatever became of them.
//
// **The font is sixty-four glyphs by the character modulo sixty-four**, the
// order the faces are in, and what is not a letter in it is in the places a
// face leaves alone (`text_face::replaces`).
//
// **The whole screen is drawn again** by one routine, for whatever the
// program is doing, and can be asked for in any wait. On a screen that is a
// picture it does nothing.
//
//
// What the seams do
// -----------------
//
// Put the face's rows where the font's were. A face switched on or off with
// words on the screen has the screen drawn again at the next turn of a wait,
// unless the journal's page is over it: that page sees the change for itself,
// and the program's screen is drawn after it.

#include <array>
#include <cstdint>

#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_face.h"
#include "seam_tithe.h"
#include "tithe.h"

namespace amberfolio::machine::tithe {
namespace {

/// The seam's own words: the face has been drawn in, and the screen has been
/// drawn again since it was switched on.
constexpr unsigned letters_are_out = 0;
constexpr unsigned screen_is_current = 1;

/// Eight rows are in the block, about to be drawn.
template <text_face::face Which>
void swap_glyph(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  if (!fixed.is_known()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const unsigned glyph = fixed.byte(block_glyph);
  if (ctx.stopping() || glyph >= text_face::glyph_count ||
      !text_face::replaces(glyph)) {
    return;
  }
  for (unsigned row = 0; row < text_face::glyph_bytes; ++row) {
    fixed.put(static_cast<std::uint16_t>(block_glyph_rows + row),
              text_face::row(Which, glyph, row));
  }
  ctx.set_scratch(letters_are_out, 1);
  ctx.hold_for_points(true);
}

/// A turn of a wait: the screen in the lettering that is on now.
void at_wait(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  if (!fixed.is_known()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const bool current = ctx.stopping() ? ctx.scratch(letters_are_out) == 0
                                      : ctx.scratch(screen_is_current) != 0;
  if (current) {
    return;
  }
  ctx.set_scratch(screen_is_current, 1);
  if (ctx.stopping()) {
    ctx.set_scratch(letters_are_out, 0);
    ctx.hold_for_points(false);
  }
  if (!fixed.covers(covered_screen)) {
    static_cast<void>(ctx.call_program(fixed.segment(), redraw_screen, {}));
    box.automap().note_panel_painted_over();
  }
}

constexpr seam_point wait_point{
    .module = resident_image, .offset = waiting, .run = &at_wait};

}  // namespace

const std::array<seam_point, 2> sans_points{
    {{.module = resident_image,
      .offset = glyph_ready,
      .run = &swap_glyph<text_face::face::sans>,
      .inside_calls = true},
     wait_point}};
const std::array<seam_point, 2> chisel_points{
    {{.module = resident_image,
      .offset = glyph_ready,
      .run = &swap_glyph<text_face::face::chisel>,
      .inside_calls = true},
     wait_point}};

}  // namespace amberfolio::machine::tithe
