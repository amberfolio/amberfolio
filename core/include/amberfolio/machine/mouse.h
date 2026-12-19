// SPDX-License-Identifier: AGPL-3.0-only
//
// The mouse: a pointer a host moves, and the driver a program asks about
// it through INT 33h (#683).
//
//
// A machine may have one, and has none unless asked
// --------------------------------------------------
//
// Whether a mouse is plugged in is an initial condition, like the
// machine's speed: set before the first instruction, named in a
// recording's preamble, and not state. Without one this class answers
// nothing and writes nothing: the vector has DOS's own `IRET` behind it
// (`service::mouse_vector`), the state serialization has no byte of
// this, and the machine is the one it was before this file existed. So
// every recording made without a mouse is still the run it describes.
//
//
// A pointer, not mickeys
// ----------------------
//
// A real mouse reports motion, and its driver adds the motion up. A host
// here says where the pointer *is*, in the frame's own 320x200 pixels,
// and which buttons are down. Nothing has to be captured for that, a
// touch is a position, and what a recording carries is where the pointer
// was rather than a sum that has to be replayed from the start to mean
// anything.
//
// The driver's own position is a separate thing, because a program may
// set it (function 4): it is where the pointer last was, or where the
// program last put it, whichever came later. A button changes no
// position, so a click lands where the cursor is drawn.
//
//
// The driver
// ----------
//
// What the vector answers is in `service_floor.cpp`, and it is the
// functions a program has been seen to call and a stop for every other.
// This class keeps what they read and write:
//
//   * **The virtual screen.** A driver reports a 640x200 screen over
//     this 320x200 mode, so X is twice the pixel and always even. A
//     program written for a mouse halves it.
//   * **The show count.** Hidden at reset. Each hide takes one from it
//     and each show gives one back, never past shown, so a routine that
//     hides and shows around its own drawing nests.
//   * **The graphics cursor.** Two 16x16 masks and a hot spot. A pixel
//     is ANDed with the screen mask's bit and XORed with the cursor
//     mask's, every plane alike: 0/0 is colour 0, 0/1 colour 15, 1/0
//     the picture, 1/1 the picture inverted.
//
//
// The cursor is on the frame, not in the planes
// ---------------------------------------------
//
// A driver on a PC draws its cursor into video memory and keeps what
// was under it, which is why a program hides the cursor around its own
// drawing. This one is composed over the frame by the renderer and is
// never in the planes. To the eye it is the same cursor at the same
// moments. To everything that reads the screen there is no arrow to
// find: a seam's handler and the scene read the planes and the program's
// memory, and the screen text reads the frame with the picture's own
// pixels where the cursor is (`frame_cover`, platform.h). That is the only
// save-under there is, made again with every frame, so none goes stale
// when something other than the program draws.

#pragma once

#include <array>
#include <cstdint>
#include <span>

#include "amberfolio/machine/platform.h"

namespace amberfolio::machine {

class state_sink;

/// The buttons a host reports, and their bits in what function 3 answers.
enum class mouse_button : std::uint8_t {
  left = 0,
  right = 1,
};

class mouse {
 public:
  /// The buttons this mouse has, which is what a reset answers in BX.
  static constexpr std::uint16_t button_count = 2;

  /// The virtual screen a driver reports over this mode.
  static constexpr std::uint16_t virtual_width = frame_width * 2u;
  static constexpr std::uint16_t virtual_height = frame_height;

  /// One side of a cursor, in pixels and in mask rows.
  static constexpr unsigned cursor_size = 16;

  /// The screen mask's rows, then the cursor mask's: function 9's block.
  using masks = std::array<std::uint16_t, std::size_t{cursor_size} * 2>;

  mouse() noexcept { power_on(); }

  /// Plug one in, or take it out. Configuration: `machine::reset()`
  /// leaves it. A host sets it before the first instruction.
  void plug(bool present) noexcept;
  [[nodiscard]] bool present() const noexcept { return present_; }

  // --- The pointer: the host's side -------------------------------------

  /// The pointer is at this pixel of the frame. Clamped to it.
  void point(unsigned x, unsigned y) noexcept;

  /// A button went down or came up. The position stays where it is.
  void press(mouse_button button, bool down) noexcept;

  // --- The driver: the program's side -----------------------------------

  /// Functions 0 and 21h: hidden, centred, the arrow. The buttons are
  /// the hand's and stay as they are.
  void driver_reset() noexcept;

  void show() noexcept;
  void hide() noexcept;
  [[nodiscard]] bool shown() const noexcept { return hidden_ == 0; }

  /// Function 3. X on the virtual screen.
  [[nodiscard]] std::uint16_t x() const noexcept { return x_; }
  [[nodiscard]] std::uint16_t y() const noexcept { return y_; }
  /// Bit 0 the left button, bit 1 the right.
  [[nodiscard]] std::uint16_t buttons() const noexcept { return buttons_; }

  /// Function 4, in the virtual screen's units. Clamped.
  void set_position(std::uint16_t x, std::uint16_t y) noexcept;

  /// Function 9.
  void set_cursor(std::int16_t hot_x, std::int16_t hot_y,
                  const masks& shape) noexcept;

  // --- The frame --------------------------------------------------------

  /// Draw the cursor over `pixels`, a frame of palette indices, when
  /// there is a mouse and its cursor is shown. Nothing otherwise.
  /// `covered` is left saying which pixels it took and what the picture
  /// has there, or that it took none.
  void compose(std::span<std::uint8_t> pixels,
               frame_cover& covered) const noexcept;

  /// The machine's reset: a driver as it is before a program has called
  /// it, and no button down. `present()` is untouched.
  void power_on() noexcept;

  /// Everything above but `present()`, and only when there is a mouse:
  /// a machine without one writes nothing (this file's header).
  void save_state(state_sink& out) const;

 private:
  bool present_{false};
  std::uint16_t x_{};
  std::uint16_t y_{};
  std::uint16_t buttons_{};
  /// How many hides are outstanding. The cursor is shown at zero.
  std::uint32_t hidden_{1};
  std::int16_t hot_x_{};
  std::int16_t hot_y_{};
  masks shape_{};
};

}  // namespace amberfolio::machine
