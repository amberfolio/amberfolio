// SPDX-License-Identifier: AGPL-3.0-only

#include "window_watch.h"

#include <SDL3/SDL.h>

#include <exception>
#include <functional>
#include <utility>

namespace amberfolio::sdl {

window_watch::window_watch(std::function<void()> heard)
    : heard_(std::move(heard)) {
  // One that cannot be added is a window that stands still while it is held,
  // and is right again once it is let go of.
  static_cast<void>(SDL_AddEventWatch(&window_watch::hear, this));
}

window_watch::~window_watch() {
  SDL_RemoveEventWatch(&window_watch::hear, this);
}

bool window_watch::poll(SDL_Event& event) {
  polling_ = true;
  const bool some = SDL_PollEvent(&event);
  polling_ = false;
  if (thrown_ != nullptr) {
    std::rethrow_exception(std::exchange(thrown_, nullptr));
  }
  return some;
}

bool SDLCALL window_watch::hear(void* self, SDL_Event* event) noexcept {
  auto& watch = *static_cast<window_watch*>(self);
  // Not SDL_EVENT_WINDOW_RESIZED, which comes first: the renderer's own
  // target is the old size until it has heard the other.
  const bool about_it = event->type == SDL_EVENT_WINDOW_EXPOSED ||
                        event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED;
  // Window events are the polling thread's own, so `polling_` is read on it.
  if (about_it && watch.polling_ && watch.thrown_ == nullptr) {
    watch.polling_ = false;
    try {
      watch.heard_();
    } catch (...) {
      watch.thrown_ = std::current_exception();
    }
    watch.polling_ = true;
  }
  return true;
}

}  // namespace amberfolio::sdl
