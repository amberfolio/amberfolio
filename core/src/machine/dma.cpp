// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/machine/dma.h"

#include <cstdint>

#include "amberfolio/machine/device.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/state.h"

namespace amberfolio::machine {
namespace {

/// The channel's number in a byte written to 0Ah or 0Bh.
constexpr std::uint8_t channel_bits = 0x03;

/// The page register's bits that reach a one-megabyte bus.
constexpr std::uint8_t page_bits = 0x0F;

}  // namespace

void dma_controller::reset() {
  address_ = 0;
  count_ = 0;
  page_ = 0;
  high_half_ = false;
  mode_set_ = false;
  masked_ = true;
}

void dma_controller::save_state(state_sink& out) const {
  out.u16(address_);
  out.u16(count_);
  out.u8(page_);
  out.flag(high_half_);
  out.flag(mode_set_);
  out.flag(masked_);
}

void dma_controller::write_half(std::uint16_t& word,
                                std::uint8_t value) noexcept {
  const unsigned shift = high_half_ ? 8U : 0U;
  word = static_cast<std::uint16_t>((word & ~(0xFFU << shift)) |
                                    (unsigned{value} << shift));
  high_half_ = !high_half_;
}

std::uint8_t dma_controller::read_half(std::uint16_t word) noexcept {
  const auto half = static_cast<std::uint8_t>(word >> (high_half_ ? 8U : 0U));
  high_half_ = !high_half_;
  return half;
}

std::uint8_t dma_controller::read_port(std::uint16_t port) {
  switch (port) {
    case dma_address_port:
      return read_half(address_);
    case dma_count_port:
      return read_half(count_);
    case dma_page_port:
      return page_;
    default:
      report_fault(port);
      return open_bus_value;
  }
}

void dma_controller::write_port(std::uint16_t port, std::uint8_t value) {
  switch (port) {
    case dma_address_port:
      write_half(address_, value);
      return;
    case dma_count_port:
      write_half(count_, value);
      return;
    case dma_page_port:
      if ((value & ~page_bits) != 0) {
        break;
      }
      page_ = value;
      return;
    case dma_mask_port:
      if ((value & channel_bits) != dma_channel) {
        break;
      }
      masked_ = (value & dma_mask_bit) != 0;
      return;
    case dma_mode_port:
      if (value != dma_mode_play) {
        break;
      }
      mode_set_ = true;
      return;
    case dma_flip_flop_port:
      high_half_ = false;
      return;
    default:
      break;
  }
  report_fault(port, value);
}

bool dma_controller::take(std::uint8_t& out) {
  if (masked_ || !mode_set_) {
    return false;
  }
  out = box_->read_memory(next_address());
  ++address_;
  if (count_-- == 0) {
    masked_ = true;
  }
  return true;
}

}  // namespace amberfolio::machine
