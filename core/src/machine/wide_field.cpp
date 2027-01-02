// SPDX-License-Identifier: AGPL-3.0-only
//
// wide_field.h has the design.

#include "amberfolio/machine/wide_field.h"

#include <cstdint>
#include <span>

namespace amberfolio::machine {

bool field_painter::overland(const machine& /*box*/,
                             std::span<const std::uint8_t> /*frame*/,
                             const field_sides& /*out*/) noexcept {
  return false;
}

bool field_painter::fight(const machine& /*box*/,
                          std::span<const std::uint8_t> /*frame*/,
                          const field_sides& /*out*/) noexcept {
  return false;
}

}  // namespace amberfolio::machine
