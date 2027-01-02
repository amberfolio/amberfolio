// SPDX-License-Identifier: AGPL-3.0-only
//
// street_view.h has the design.

#include "amberfolio/machine/street_view.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>

namespace amberfolio::machine {

street_eye street_eye_at(unsigned x, unsigned y, unsigned facing) noexcept {
  const double angle = (facing & 7U) * (std::numbers::pi / 4.0);
  return {.x = x + 0.5 - (street_eye_back * std::sin(angle)),
          .y = y + 0.5 + (street_eye_back * std::cos(angle)),
          .angle = angle};
}

street_sight street_sight_at(unsigned x, unsigned y, unsigned ahead) noexcept {
  street_sight out{};
  for (unsigned row = 0; row < out.size(); ++row) {
    for (unsigned column = 0; column < out[row].size(); ++column) {
      const int dx = static_cast<int>(column) - 1 - static_cast<int>(x);
      const int dy = static_cast<int>(row) - 1 - static_cast<int>(y);
      const int away = std::max(dx < 0 ? -dx : dx, dy < 0 ? -dy : dy);
      out[row][column] = away < static_cast<int>(ahead) ? 1.0F : 0.0F;
    }
  }
  return out;
}

street_sight street_sight_between(const street_sight& from,
                                  const street_sight& to, double t) noexcept {
  street_sight out{};
  const auto part = static_cast<float>(std::clamp(t, 0.0, 1.0));
  for (std::size_t row = 0; row < out.size(); ++row) {
    for (std::size_t column = 0; column < out[row].size(); ++column) {
      out[row][column] =
          ((1.0F - part) * from[row][column]) + (part * to[row][column]);
    }
  }
  return out;
}

void street_painter::set_street(const street& place) noexcept {
  place_ = place;
  forget();
}

bool street_painter::prepare(std::size_t /*pixels*/) noexcept { return false; }

void street_painter::draw(const street_eye& /*eye*/,
                          const street_sight& /*sight*/, unsigned width,
                          double /*hold*/,
                          std::span<std::uint8_t> out) noexcept {
  std::ranges::fill(out.first(std::min<std::size_t>(
                        out.size(), std::size_t{width} * street_view_height)),
                    std::uint8_t{0});
}

}  // namespace amberfolio::machine
