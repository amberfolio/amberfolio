// SPDX-License-Identifier: AGPL-3.0-only
//
// The message-pause seam (seam_message_pause.cpp) on The Candle Tithe: the
// same thing for a player, on a program that says when it is about to wait.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **A line of a fight that is moved on from by itself** passes one place
// first, `moment`, with two words in the block: how long the line has stood
// already, and how much longer the program will leave it, both in turns of
// its own clock, 120 a second. It reads the second one back when it returns,
// and waits that long. A key ends what was added to it and nothing else, and
// is taken off the ring, unless the party fights by itself: there a key has
// a meaning of its own.
//
// Every other message of the program's waits for a player.
//
//
// What the seam does
// ------------------
//
// It makes the second word long enough for the two together to be the
// setting. A line that stands as long already is left alone. The waiting is
// the program's own, so the field goes on moving behind it.
//
// Nothing is noted for the reads of what wants a player's attention
// (attention.h): the program is in a fight whenever this place is passed.

#include <array>
#include <cstdint>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "seam_tithe.h"
#include "tithe.h"

namespace amberfolio::machine::tithe {
namespace {

constexpr std::uint32_t milliseconds_a_second = 1000;

void lengthen_the_line(machine& box, seam_context& ctx) {
  const block fixed(box, ctx);
  if (!fixed.is_known()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint32_t wanted =
      std::uint32_t{ctx.setting()} * clock_rate / milliseconds_a_second;
  const std::uint32_t stood = fixed.word(block_line_stood);
  if (stood + fixed.word(block_line_stays) < wanted) {
    fixed.put_word(block_line_stays,
                   static_cast<std::uint16_t>(wanted - stood));
  }
}

}  // namespace

const std::array<seam_point, 1> message_pause_points{{
    {.module = resident_image, .offset = moment, .run = &lengthen_the_line},
}};

}  // namespace amberfolio::machine::tithe
