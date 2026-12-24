// SPDX-License-Identifier: AGPL-3.0-only
//
// The one channel of the 8237 DMA controller a Sound Blaster uses:
// channel 1, which moves bytes from memory to the card.
//
//   02h  the channel's address, low byte then high
//   03h  its count, less one, low byte then high
//   0Ah  the single mask: channel in bits 0 and 1, bit 2 masks it
//   0Bh  the mode
//   0Ch  a write makes the next byte of 02h or 03h the low one
//   83h  the channel's page: address bits 16 to 19
//
// The one mode is 49h: single transfers, address going up, no automatic
// restart, memory to device, channel 1. The address is sixteen bits and
// wraps inside its page, so a block that crosses a 64 KiB line is the
// program's to split. After the last byte (the count passing zero) the
// channel masks itself.
//
// The controller does not run the clock. The device on the channel asks
// for a byte at the tick it wants one (`take()`), and memory is read
// then, through the machine's own bus.
//
// Refused, by `report_fault()`: another mode, another channel in 0Ah or
// 0Bh, a page past the first megabyte, and the rest of 08h to 0Fh
// (command and status, software request, master clear, the whole mask).
// The other channels' own ports (00h, 01h, 04h to 07h) and pages are not
// claimed: they are open bus, as on a machine with no controller.
//
// Fitted together with the card and only then.

#pragma once

#include <array>
#include <cstdint>
#include <span>

#include "amberfolio/machine/device.h"

namespace amberfolio::machine {

class machine;

inline constexpr std::uint16_t dma_address_port = 0x02;
inline constexpr std::uint16_t dma_count_port = 0x03;
inline constexpr std::uint16_t dma_command_port = 0x08;
inline constexpr std::uint16_t dma_mask_port = 0x0A;
inline constexpr std::uint16_t dma_mode_port = 0x0B;
inline constexpr std::uint16_t dma_flip_flop_port = 0x0C;
inline constexpr std::uint16_t dma_all_mask_port = 0x0F;
inline constexpr std::uint16_t dma_page_port = 0x83;

/// The channel, and the byte 0Ah takes to mask it: without bit 2, the
/// one that opens it.
inline constexpr std::uint8_t dma_channel = 1;
inline constexpr std::uint8_t dma_mask_bit = 0x04;

/// The one mode byte.
inline constexpr std::uint8_t dma_mode_play = 0x49;

class dma_controller final : public device {
 public:
  /// `box` must outlive this; its memory is what is read.
  explicit dma_controller(machine& box) noexcept : box_(&box) {}

  static constexpr std::array<port_range, 3> port_windows{{
      {.first = dma_address_port, .last = dma_count_port},
      {.first = dma_command_port, .last = dma_all_mask_port},
      {.first = dma_page_port, .last = dma_page_port},
  }};

  [[nodiscard]] claims claimed() const noexcept override {
    return {.ports = port_windows};
  }

  void reset() override;
  void save_state(state_sink& out) const override;
  [[nodiscard]] std::uint8_t read_port(std::uint16_t port) override;
  void write_port(std::uint16_t port, std::uint8_t value) override;

  /// The device on the channel asks for its next byte. False, and nothing
  /// moved, while the channel is masked or no mode has been set.
  [[nodiscard]] bool take(std::uint8_t& out);

  /// The physical address of the byte `take()` would read next.
  [[nodiscard]] std::uint32_t next_address() const noexcept {
    return (std::uint32_t{page_} << 16U) | address_;
  }
  [[nodiscard]] std::uint16_t count() const noexcept { return count_; }
  [[nodiscard]] bool masked() const noexcept { return masked_; }

 private:
  /// Put `value` in the half of `word` the flip-flop points at.
  void write_half(std::uint16_t& word, std::uint8_t value) noexcept;
  [[nodiscard]] std::uint8_t read_half(std::uint16_t word) noexcept;

  machine* box_;
  std::uint16_t address_{};
  std::uint16_t count_{};
  std::uint8_t page_{};
  bool high_half_{false};
  bool mode_set_{false};
  bool masked_{true};
};

}  // namespace amberfolio::machine
