// SPDX-License-Identifier: AGPL-3.0-only
//
// Whether a party plays in story mode, and its sidecar (machine/story.h).

#include "amberfolio/machine/story.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>

#include "amberfolio/machine/machine.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

TEST(StoryState, TheRegularGameIsTheDefaultAndWhatAResetGoesBackTo) {
  const auto box = std::make_unique<machine>(memory_layout::pc);
  EXPECT_FALSE(box->story().on());
  box->story().set_on(true);
  box->reset();
  EXPECT_FALSE(box->story().on());
}

TEST(StoryState, TheSidecarSaysWhichAndComesBack) {
  for (const bool on : {false, true}) {
    story_state written;
    written.set_on(on);
    const auto bytes = written.sidecar();
    EXPECT_EQ(bytes, (std::array<std::uint8_t, story_sidecar_bytes>{
                         'A', 'F', 'S', 1, static_cast<std::uint8_t>(on)}));
    story_state read;
    read.set_on(!on);
    EXPECT_TRUE(read.read_sidecar(bytes));
    EXPECT_EQ(read.on(), on);
  }
}

TEST(StoryState, WhatIsNotOneIsRefusedAndChangesNothing) {
  story_state on;
  on.set_on(true);
  const auto refuses = [&](std::span<const std::uint8_t> bytes) {
    return !on.read_sidecar(bytes) && on.on();
  };
  constexpr std::array<std::uint8_t, 6> good{'A', 'F', 'S', 1, 0, 0};
  EXPECT_TRUE(refuses({}));
  EXPECT_TRUE(refuses(std::span(good).first(4)));
  EXPECT_TRUE(refuses(good)) << "longer than one";
  for (const std::size_t wrong : {0U, 3U, 4U}) {
    std::array<std::uint8_t, story_sidecar_bytes> bytes{'A', 'F', 'S', 1, 0};
    bytes.at(wrong) = 9;
    EXPECT_TRUE(refuses(bytes)) << wrong;
  }
}

}  // namespace
}  // namespace amberfolio::machine
