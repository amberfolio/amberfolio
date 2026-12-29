// SPDX-License-Identifier: AGPL-3.0-only
//
// What The Dark Queen of Krynn's own pointer lies over.
//
// The program never shows the mouse driver's cursor. It draws a pointer into
// video memory itself, with a mouse and without one, over what it has kept
// of the screen there. So the picture a frame is composed from has the
// pointer in it, and a read of the screen's text would lose every letter
// under it. What the program keeps is the picture without it, and this hands
// it to the frame as what is covered there (`frame_cover`, platform.h).

#pragma once

#include "amberfolio/machine/platform.h"

namespace amberfolio::machine {

class machine;

namespace dark_queen {

/// Say in `box`'s frame, just composed, what the program's pointer covers
/// of it. The frame's pixels stay as they are, and nothing of the machine's
/// changes. Leaves the cover alone when the program is another one, when the
/// pointer is off the screen, and when the frame does not show it over
/// exactly what is kept: the frame was composed in the middle of the
/// program's own drawing of it.
void cover_the_pointer(const machine& box, framebuffer& frame) noexcept;

}  // namespace dark_queen
}  // namespace amberfolio::machine
