// SPDX-License-Identifier: AGPL-3.0-only
//
// pointer_feed.h's body (#683).

#include "amberfolio/host/pointer_feed.h"

#include <array>
#include <cstddef>
#include <vector>

#include "amberfolio/machine/mouse.h"
#include "amberfolio/machine/platform.h"

namespace amberfolio::host {
namespace {

[[nodiscard]] std::size_t index_of(machine::mouse_button which) noexcept {
  return static_cast<std::size_t>(which);
}

}  // namespace

unsigned pixel_under(float at, float extent, unsigned pixels) noexcept {
  if (!(extent > 0.0F) || !(at > 0.0F)) {
    return 0;
  }
  const float scaled = at * static_cast<float>(pixels) / extent;
  const auto pixel = static_cast<unsigned>(scaled);
  return pixel < pixels ? pixel : pixels - 1u;
}

void pointer_feed::moved(float x, float y, float width, float height) noexcept {
  at(pixel_under(x, width, machine::frame_width),
     pixel_under(y, height, machine::frame_height));
}

void pointer_feed::at(unsigned x, unsigned y) noexcept {
  x_ = x < machine::frame_width ? x : machine::frame_width - 1u;
  y_ = y < machine::frame_height ? y : machine::frame_height - 1u;
  have_position_ = true;
}

void pointer_feed::button(machine::mouse_button which, bool down) {
  if (heard_[index_of(which)] == down) {
    return;
  }
  heard_[index_of(which)] = down;
  edges_.push_back(edge{.button = which, .down = down});
}

void pointer_feed::release_all() {
  button(machine::mouse_button::left, false);
  button(machine::mouse_button::right, false);
}

std::vector<pointer_post> pointer_feed::take() {
  std::vector<pointer_post> out;
  if (have_position_ &&
      (!posted_position_ || x_ != posted_x_ || y_ != posted_y_)) {
    out.push_back(pointer_post{.x = x_, .y = y_});
    posted_position_ = true;
    posted_x_ = x_;
    posted_y_ = y_;
  }

  // The edges in order, up to the release of a press that is going out
  // now: that one and everything behind it wait a slice.
  std::array<bool, 2> pressed_now{};
  std::size_t taken = 0;
  for (; taken < edges_.size(); ++taken) {
    const edge& next = edges_[taken];
    const std::size_t i = index_of(next.button);
    if (!next.down && pressed_now[i]) {
      break;
    }
    if (down_[i] == next.down) {
      continue;
    }
    down_[i] = next.down;
    pressed_now[i] = next.down;
    out.push_back(pointer_post{
        .is_button = true, .button = next.button, .down = next.down});
  }
  edges_.erase(edges_.begin(),
               edges_.begin() + static_cast<std::ptrdiff_t>(taken));
  return out;
}

}  // namespace amberfolio::host
