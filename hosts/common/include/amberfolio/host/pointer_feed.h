// SPDX-License-Identifier: AGPL-3.0-only
//
// What a host's pointer becomes on its way to the machine's mouse
// (machine/mouse.h, #683): the pixel of the frame it is over, and each
// button edge, handed over once a slice.
//
// A window hears about a pointer far more often than the machine runs:
// a mouse reports hundreds of times a second and a slice is a sixtieth
// of one. The machine can only be told between slices, so everything
// that arrives in between is one position, the last, and the edges in
// the order they came.
//
// **A press lasts a slice.** A program reads the buttons by asking, not
// by being told, so a button that went down and came up between two
// slices is a click it never sees, and a tap on a touch surface is
// exactly that. The release of a button whose press went out in this
// handover waits for the next one.
//
// Both hosts keep this bookkeeping; the page keeps its twin in JS
// (`PointerFeed` in host.mjs), for the reason `held_keys.h` gives.

#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "amberfolio/machine/mouse.h"

namespace amberfolio::host {

/// One thing to post to the machine: where the pointer is, or a button.
struct pointer_post {
  bool is_button{false};
  /// A position: the pixel of the frame.
  unsigned x{};
  unsigned y{};
  /// A button: which, and which way.
  machine::mouse_button button{machine::mouse_button::left};
  bool down{false};

  friend constexpr bool operator==(const pointer_post&,
                                   const pointer_post&) = default;
};

/// Which of `pixels` is under `at`, along one axis of a surface `extent`
/// long that shows them all. Outside the surface is its nearest edge.
[[nodiscard]] unsigned pixel_under(float at, float extent,
                                   unsigned pixels) noexcept;

class pointer_feed {
 public:
  /// The pointer is at `x`, `y` of a surface `width` by `height` that
  /// shows the whole frame. Outside the surface is its nearest edge.
  void moved(float x, float y, float width, float height) noexcept;

  /// The pointer is over this pixel of the frame: for a host that shows
  /// another picture than the frame and has asked that picture which pixel
  /// it is (`machine::presentation::machine_pixel()`, #719).
  void at(unsigned x, unsigned y) noexcept;

  /// A button went down or came up.
  void button(machine::mouse_button which, bool down);

  /// Every button this feed has pressed and not released comes up: the
  /// window stopped hearing the pointer.
  void release_all();

  /// What to post before the next slice, in order: the position if it
  /// moved, then the edges. Nothing when nothing happened.
  [[nodiscard]] std::vector<pointer_post> take();

 private:
  struct edge {
    machine::mouse_button button{};
    bool down{false};
  };

  bool have_position_{false};
  unsigned x_{};
  unsigned y_{};
  bool posted_position_{false};
  unsigned posted_x_{};
  unsigned posted_y_{};

  std::vector<edge> edges_;
  /// As the machine has been told: what `take()` has handed over.
  std::array<bool, 2> down_{};
  /// As the host has been told: what `button()` has heard.
  std::array<bool, 2> heard_{};
};

}  // namespace amberfolio::host
