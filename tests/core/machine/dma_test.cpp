// SPDX-License-Identifier: AGPL-3.0-only
//
// dma.h: channel 1 of the 8237, through its ports: how an address and a
// count are written, where the bytes come from, what the end of a block
// leaves behind, and what is refused.

#include "amberfolio/machine/dma.h"

#include <array>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "amberfolio/machine/diagnostics.h"
#include "amberfolio/machine/machine.h"
#include "gtest/gtest.h"
#include "machine/test_device.h"

namespace amberfolio::machine {
namespace {

using test::recording_diagnostics;

struct rig {
  rig() : box(std::make_unique<machine>(memory_layout::pc, &log)), dma(*box) {
    box->attach(dma);
    box->reset();
  }

  void out(std::uint16_t port, unsigned value) const {
    box->write_port8(port, static_cast<std::uint8_t>(value));
  }

  /// The order a sound driver programs the channel in.
  void program(std::uint32_t address, unsigned length) const {
    const unsigned less_one = length - 1;
    out(dma_mask_port, dma_mask_bit | dma_channel);
    out(dma_flip_flop_port, 0);
    out(dma_mode_port, dma_mode_play);
    out(dma_address_port, address & 0xFFU);
    out(dma_address_port, (address >> 8U) & 0xFFU);
    out(dma_count_port, less_one & 0xFFU);
    out(dma_count_port, less_one >> 8U);
    out(dma_page_port, address >> 16U);
    out(dma_mask_port, dma_channel);
  }

  /// Every byte the channel will give, up to `most`.
  std::vector<unsigned> drain(unsigned most) {
    std::vector<unsigned> got;
    std::uint8_t byte = 0;
    while (got.size() < most && dma.take(byte)) {
      got.push_back(byte);
    }
    return got;
  }

  recording_diagnostics log;
  std::unique_ptr<machine> box;
  dma_controller dma;
};

TEST(Dma, GivesTheBytesOfTheBlockAndMasksItselfAfterTheLast) {
  rig r;
  for (unsigned i = 0; i < 4; ++i) {
    r.box->memory().ram()[0x34567 + i] = static_cast<std::uint8_t>(0x10 + i);
  }
  r.program(0x34567, 3);
  EXPECT_EQ(r.dma.next_address(), 0x34567u);

  EXPECT_EQ(r.drain(10), (std::vector<unsigned>{0x10, 0x11, 0x12}));
  EXPECT_TRUE(r.dma.masked());
  EXPECT_EQ(r.dma.count(), 0xFFFF);
}

TEST(Dma, TheAddressWrapsInsideItsPage) {
  rig r;
  r.box->memory().ram()[0x3FFFF] = 0x11;
  r.box->memory().ram()[0x30000] = 0x22;
  r.box->memory().ram()[0x40000] = 0x33;
  r.program(0x3FFFF, 2);
  EXPECT_EQ(r.drain(10), (std::vector<unsigned>{0x11, 0x22}));
}

TEST(Dma, GivesNothingWhileMaskedOrWithNoMode) {
  rig r;
  EXPECT_TRUE(r.drain(1).empty());
  r.out(dma_mask_port, dma_channel);
  EXPECT_TRUE(r.drain(1).empty());
  r.out(dma_mode_port, dma_mode_play);
  EXPECT_EQ(r.drain(1).size(), 1u);
  r.out(dma_mask_port, dma_mask_bit | dma_channel);
  EXPECT_TRUE(r.drain(1).empty());
}

TEST(Dma, TheFlipFlopIsSharedAndAWriteOf0ChClearsIt) {
  rig r;
  r.program(0x01234, 0x5679);
  EXPECT_EQ(r.box->read_port8(dma_address_port), 0x34);
  EXPECT_EQ(r.box->read_port8(dma_address_port), 0x12);
  EXPECT_EQ(r.box->read_port8(dma_count_port), 0x78);
  r.out(dma_flip_flop_port, 0xFF);
  EXPECT_EQ(r.box->read_port8(dma_count_port), 0x78);
  EXPECT_EQ(r.box->read_port8(dma_count_port), 0x56);
}

TEST(Dma, RefusesWhatItDoesNotDo) {
  using refusal = std::pair<std::uint16_t, std::uint8_t>;
  for (const auto& [port, value] : {
           refusal{dma_command_port, 0x04},
           refusal{0x09, 0x05},
           refusal{dma_mask_port, 0x02},  // Another channel.
           refusal{dma_mode_port, 0x59},  // Starting again by itself.
           refusal{dma_mode_port, 0x45},  // From the device to memory.
           refusal{0x0D, 0x00},
           refusal{dma_all_mask_port, 0x0F},
           refusal{dma_page_port, 0x10},
       }) {
    const rig r;
    r.out(port, value);
    ASSERT_TRUE(r.box->stopped()) << port;
    EXPECT_EQ(r.box->stop().reason, stop_reason::unimplemented_device);
    ASSERT_EQ(r.log.device_stops.size(), 1u);
    EXPECT_EQ(r.log.device_stops[0].at, port);
    EXPECT_EQ(r.log.device_stops[0].detail, value);
  }
}

TEST(Dma, LeavesTheOtherChannelsPortsToTheOpenBus) {
  const rig r;
  for (const std::uint16_t port :
       std::to_array<std::uint16_t>({0x00, 0x01, 0x04, 0x07, 0x81, 0x87})) {
    r.out(port, 0x00);
    EXPECT_EQ(r.box->read_port8(port), open_bus_value);
  }
  EXPECT_FALSE(r.box->stopped());
}

}  // namespace
}  // namespace amberfolio::machine
