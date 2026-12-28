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
//     program written for a mouse halves it, or gives the driver a range
//     of its own: the frame then spans that range, because a hand that
//     points at the right of the picture means the right of it.
//   * **The program's handler.** A program may ask to be called when the
//     pointer moves or a button changes, instead of asking. The call is
//     an interrupt (`irq`), made at the first boundary the program would
//     take one, and what happened since the last call is in it.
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

namespace pic {
class controller;
}  // namespace pic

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

  /// The request line a mouse interrupts on, and the vector that is.
  static constexpr unsigned irq = 4;
  static constexpr std::uint8_t irq_vector = 0x0C;

  /// What function 0Ch's mask names, a bit an event.
  static constexpr std::uint16_t moved = 0x01;
  static constexpr std::uint16_t left_down = 0x02;
  static constexpr std::uint16_t left_up = 0x04;
  static constexpr std::uint16_t right_down = 0x08;
  static constexpr std::uint16_t right_up = 0x10;

  mouse() noexcept { power_on(); }

  /// The interrupt controller this mouse is on. A machine put together
  /// without saying has a mouse that can only be asked.
  void wire(pic::controller& lines) noexcept { lines_ = &lines; }
  [[nodiscard]] bool wired() const noexcept { return lines_ != nullptr; }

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

  /// Functions 7 and 8: the least and the most the position may be. The
  /// two are put in order, as a driver does, and the position brought in.
  void set_range_x(std::uint16_t from, std::uint16_t to) noexcept;
  void set_range_y(std::uint16_t from, std::uint16_t to) noexcept;

  /// Function 0Ch: call `segment:offset` when anything in `mask` happens.
  /// Nothing in it, and nobody is called.
  void set_handler(std::uint16_t mask, std::uint16_t segment,
                   std::uint16_t offset) noexcept;
  [[nodiscard]] bool has_handler() const noexcept { return mask_ != 0; }
  [[nodiscard]] std::uint16_t handler_segment() const noexcept {
    return handler_segment_;
  }
  [[nodiscard]] std::uint16_t handler_offset() const noexcept {
    return handler_offset_;
  }

  /// What has happened that the handler asked for and has not been told,
  /// and nothing left untold.
  [[nodiscard]] std::uint16_t take_events() noexcept;

  /// Whether the pointer on the screen is the machine's to show: the
  /// driver's cursor, or one the program draws where its handler is told
  /// the pointer is.
  [[nodiscard]] bool drawn() const noexcept { return shown() || has_handler(); }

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
  struct span_of {
    std::uint16_t from{};
    std::uint16_t to{};
    friend bool operator==(const span_of&, const span_of&) = default;
  };
  static constexpr span_of whole_x{.from = 0, .to = virtual_width - 1u};
  static constexpr span_of whole_y{.from = 0, .to = virtual_height - 1u};

  /// Something the mask may ask about happened.
  void happened(std::uint16_t event) noexcept;

  pic::controller* lines_{nullptr};
  bool present_{false};
  std::uint16_t x_{};
  std::uint16_t y_{};
  std::uint16_t buttons_{};
  /// How many hides are outstanding. The cursor is shown at zero.
  std::uint32_t hidden_{1};
  std::int16_t hot_x_{};
  std::int16_t hot_y_{};
  masks shape_{};
  span_of range_x_{whole_x};
  span_of range_y_{whole_y};
  std::uint16_t mask_{};
  std::uint16_t handler_segment_{};
  std::uint16_t handler_offset_{};
  std::uint16_t events_{};
};

}  // namespace amberfolio::machine
