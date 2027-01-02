// SPDX-License-Identifier: AGPL-3.0-only
//
// The window, its renderer and the audio device (#472, split from main.cpp):
// opened once before the loop, presented to once a frame, and taken down
// before the run's closing reports so that nothing SDL writes on its way
// out can land in the middle of them.

#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <vector>

#include "amberfolio/host/pointer_feed.h"
#include "amberfolio/machine/presentation.h"
#include "audio_device.h"
#include "options.h"
#include "overlays.h"
#include "picture_geometry.h"
#include "window_checks.h"

namespace amberfolio::sdl {

class desktop_window {
 public:
  desktop_window() = default;
  desktop_window(const desktop_window&) = delete;
  desktop_window& operator=(const desktop_window&) = delete;

  /// Create the window, the texture the picture is uploaded to and the audio
  /// stream, and resolve each scripted press's key name to an SDL scancode.
  /// The window is the shape of `picture`, which has been composed by now:
  /// the seams are on before there is a window, so that it opens the size it
  /// will be. False, with a sentence said and SDL shut down, when any of it
  /// fails. A device that will not open is not a failure: the run goes on
  /// without sound, and `has_audio_device()` says so.
  [[nodiscard]] bool open(const options& opts,
                          const machine::presentation& picture,
                          std::vector<scripted_press>& presses,
                          audio_bridge& bridge);

  /// Ask `picture` for the width that fills the window, from its next
  /// `compose()` on: 424 in a window the size this host made it, and in one
  /// somebody has dragged, `width_to_fill()`. True when the window is not the
  /// size it was last presented at, and has to be again.
  [[nodiscard]] bool follow(machine::presentation& picture);

  /// Upload the picture and present it with the furniture over it, in the
  /// middle of the window. `widescreen` switched in the panel changes the
  /// shape of the window here, unless somebody has chosen its size. The part of the picture that is as fine as the window is
  /// drawn here too, and only when it is another than it was. `--verify`'s
  /// readback is taken between the picture and the furniture.
  void present(machine::presentation& picture, overlays& furniture, bool verify,
               verify_report& report);

  /// The pixels of the window the picture had when it was last presented, or
  /// the window opened.
  [[nodiscard]] window_size pixels() const noexcept {
    return {.width = box_.width, .height = box_.height};
  }

  /// The audio stream first, and before the counters are read: it is what
  /// stops the callback thread, and until it has returned the tallies are
  /// still being written to. Then SDL itself.
  void close();

  [[nodiscard]] bool has_audio_device() const noexcept {
    return audio_ != nullptr;
  }
  [[nodiscard]] SDL_Window* window() const noexcept { return window_; }

  /// The pointer is at `x`, `y` of the window, which shows `picture` in its
  /// middle: tell `into` which pixel of the machine's frame that is
  /// (#683), which the picture knows (#719).
  void point_at(float x, float y, const machine::presentation& picture,
                host::pointer_feed& into) const;

  /// Show the system's pointer over the window, or hide it for a
  /// program's own cursor. Asked every frame, and says so to SDL only
  /// when the answer changed.
  void show_system_pointer(bool show);
  [[nodiscard]] SDL_Renderer* renderer() const noexcept { return renderer_; }

 private:
  /// A texture a picture `width` pixels across is uploaded to. False when
  /// SDL has none to give.
  [[nodiscard]] bool make_texture(unsigned width);

  /// How much of this window's display the inside of a window may take, and
  /// where. Nothing where the display will not say.
  struct display_room {
    window_place at{};
    window_size usable{};
    window_borders borders{};

    [[nodiscard]] window_size inside() const noexcept {
      return {.width = usable.width - borders.left - borders.right,
              .height = usable.height - borders.top - borders.bottom};
    }
  };
  [[nodiscard]] display_room room() const;

  /// Give the window the shape of a picture `width` pixels across, about
  /// the middle it has, and on its display. Says so when that is not the
  /// size `--scale` asked for, once.
  void shape_window(unsigned width);

  /// The window is another size than this host last gave it: somebody dragged
  /// an edge or filled the screen with it, or the system had its own idea.
  [[nodiscard]] bool sized_by_hand() const;

  /// How many pixels the window has to draw on now.
  [[nodiscard]] window_size target() const;

  /// Settle on them, and on where the picture goes in them.
  void lay_out();

  /// Draw the fine part of the picture and lay it over the rest.
  void lay_fine(machine::presentation& picture);

  SDL_Window* window_{nullptr};
  SDL_Renderer* renderer_{nullptr};
  SDL_Texture* texture_{nullptr};
  SDL_AudioStream* audio_{nullptr};
  bool pointer_shown_{true};
  unsigned scale_{1};
  /// The width of the picture the texture is for, and whether it was the wide
  /// one.
  unsigned picture_width_{0};
  bool widescreen_{false};
  /// The size this host last gave the window.
  window_size given_{};
  bool said_fitted_{false};
  std::vector<std::uint32_t> argb_;
  /// The window's pixels, and the part of them the picture is in.
  window_size pixels_{};
  picture_box box_{};
  /// The fine part, where it goes in the box, its texture and which one it
  /// is.
  SDL_Texture* fine_texture_{nullptr};
  machine::fine_part fine_{};
  std::vector<machine::fine_pixel> fine_pixels_;
  std::uint64_t fine_changes_{0};
};

}  // namespace amberfolio::sdl
