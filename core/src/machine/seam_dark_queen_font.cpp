// SPDX-License-Identifier: AGPL-3.0-only
//
// The text faces (seam_font.cpp) on The Dark Queen of Krynn.
//
// Its font is its own: a table of ninety-six glyphs in the data segment,
// from the space on, twelve rows each, of which a screen of two hundred
// lines draws eight. Its glyph routine, image `12B7:0C96`, picks those
// eight into a buffer on its stack and hands that to the routine that
// draws them, `00D7:2171`, a row at a time: at `row_loaded` AL holds the
// row, SI is one past it, and the buffer's first byte is the far pointer
// argument at BP+0Ah. The glyph is the caller's own, a byte at its BP+0Ah,
// the character less a space by then; one below a space comes out of
// another table, and is a picture.
//
// The table is ASCII from the space to the last lower-case letter, so the
// capitals, the digits and the punctuation are the glyphs a face draws,
// one for one, and a small letter is drawn as the face's one shape for it.

#include <array>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/text_face.h"
#include "dark_queen.h"
#include "dark_queen_lettering.h"
#include "seam_dark_queen.h"

namespace amberfolio::machine::dark_queen {
namespace {

constexpr std::uint32_t row_loaded = at(0x00D7, 0x218F);

/// In the drawing routine's frame: its caller's BP, and the buffer.
constexpr std::uint16_t frame_buffer = 0x0A;
/// In the caller's: the glyph, a character less a space, signed.
constexpr std::uint16_t caller_glyph = 0x0A;

template <text_face::face Which>
void swap_row(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const std::uint16_t caller = cpu.read_word(ss, bp);
  const std::uint16_t buffer =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_buffer));
  const auto row =
      static_cast<std::uint16_t>(regs[cpu::reg16::si] - buffer - 1U);
  if (ss != dgroup(ctx) || regs[cpu::sreg::ds] != ss || caller <= bp ||
      row >= text_face::glyph_bytes) {
    // Not the frame these facts describe. Touch nothing.
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const unsigned glyph = face_glyph(
      cpu.read_byte(ss, static_cast<std::uint16_t>(caller + caller_glyph)));
  if (!text_face::replaces(glyph)) {
    return;
  }
  regs.set(cpu::reg8::al, text_face::row(Which, glyph, row));
}

}  // namespace

const std::array<seam_point, 1> sans_points{
    {{.module = resident_image,
      .offset = row_loaded,
      .run = &swap_row<text_face::face::sans>,
      .inside_calls = true}}};

const std::array<seam_point, 1> chisel_points{
    {{.module = resident_image,
      .offset = row_loaded,
      .run = &swap_row<text_face::face::chisel>,
      .inside_calls = true}}};

}  // namespace amberfolio::machine::dark_queen
