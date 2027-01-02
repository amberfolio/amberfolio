// SPDX-License-Identifier: AGPL-3.0-only
//
// Hearing about a window while somebody holds its edge (#724).
//
// On Windows and macOS the system keeps the thread for as long as an edge of
// a window is held, and on Windows its title bar too: `SDL_PollEvent` does
// not come back until it is let go of, and the events of the whole drag come
// out of it then. An event watch is called at once, from inside that call,
// and SDL has the window say something every few milliseconds meanwhile. So
// this is how a loop goes on, and the picture follows the edge.

#pragma once

#include <SDL3/SDL.h>

#include <exception>
#include <functional>

namespace amberfolio::sdl {

class window_watch {
 public:
  /// `heard` is called, on the thread that polls, whenever a window has
  /// changed size or is to be drawn again while `poll()` is asking. Never
  /// from inside itself.
  explicit window_watch(std::function<void()> heard);
  ~window_watch();
  window_watch(const window_watch&) = delete;
  window_watch& operator=(const window_watch&) = delete;

  /// `SDL_PollEvent()`, and the only time `heard` is called: a window this
  /// host changes itself says so too, in the middle of drawing it. What
  /// `heard` threw comes out here, since it cannot go through SDL.
  [[nodiscard]] bool poll(SDL_Event& event);

 private:
  static bool SDLCALL hear(void* self, SDL_Event* event) noexcept;

  std::function<void()> heard_;
  std::exception_ptr thrown_;
  bool polling_{false};
};

}  // namespace amberfolio::sdl
