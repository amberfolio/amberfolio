// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/machine/story.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace amberfolio::machine {
namespace {

constexpr std::size_t field_version = 3;
constexpr std::size_t field_on = 4;

}  // namespace

std::array<std::uint8_t, story_sidecar_bytes> story_state::sidecar()
    const noexcept {
  std::array<std::uint8_t, story_sidecar_bytes> out{};
  std::ranges::transform(story_sidecar_magic, out.begin(), [](char letter) {
    return static_cast<std::uint8_t>(letter);
  });
  out[field_version] = story_sidecar_version;
  out[field_on] = on_ ? 1 : 0;
  return out;
}

bool story_state::read_sidecar(std::span<const std::uint8_t> in) noexcept {
  if (in.size() != story_sidecar_bytes) {
    return false;
  }
  story_state read;
  read.on_ = in[field_on] == 1;
  if (!std::ranges::equal(read.sidecar(), in)) {
    return false;
  }
  on_ = read.on_;
  return true;
}

}  // namespace amberfolio::machine
