// SPDX-License-Identifier: AGPL-3.0-only
//
// The message pause on The Candle Tithe (seam_tithe_messages.cpp): how long
// a line of a fight is left up, by the two words in the program's block.

#include <cstdint>

#include "amberfolio/machine/seam.h"
#include "gtest/gtest.h"
#include "seam_tithe_rig.h"

namespace amberfolio::machine {
namespace {

using namespace tithe_rig;  // NOLINT(google-build-using-namespace)

/// In 120ths of a second: how long the line has stood, and will yet.
constexpr std::uint16_t at_line_stood = 0x3C;
constexpr std::uint16_t at_line_stays = 0x3E;
constexpr std::uint16_t moment = 0x04D0;

struct a_line : rig {
  a_line() : rig("message-pause") { now(fighting, no_bar); }

  /// How long the program goes on to leave the line up.
  [[nodiscard]] std::uint16_t left_up(std::uint16_t stood,
                                      std::uint16_t stays) const {
    put_word(block_segment, at_line_stood, stood);
    put_word(block_segment, at_line_stays, stays);
    step_at(moment);
    EXPECT_EQ(word(block_segment, at_line_stood), stood);
    return word(block_segment, at_line_stays);
  }
  void pause_is(std::uint16_t milliseconds) const {
    ASSERT_EQ(box->seams().set_setting("message-pause", milliseconds),
              seam_reason::none);
  }
};

TEST(TitheMessagePause, ALineStandsTheSettingWithWhatItHasStoodCounted) {
  const a_line r;
  r.arm();
  EXPECT_EQ(r.left_up(0, 12), 180) << "a second and a half";
  EXPECT_EQ(r.left_up(70, 12), 110);
  r.pause_is(3000);
  EXPECT_EQ(r.left_up(70, 12), 290);
  r.pause_is(10000);
  EXPECT_EQ(r.left_up(0, 0), 1200);
}

TEST(TitheMessagePause, ALineThatStandsAsLongAlreadyIsLeftAlone) {
  const a_line r;
  r.arm();
  EXPECT_EQ(r.left_up(168, 12), 12);
  EXPECT_EQ(r.left_up(400, 0), 0);
  EXPECT_EQ(r.left_up(0xFFFF, 0xFFFF), 0xFFFF);
  r.pause_is(0);
  EXPECT_EQ(r.left_up(0, 12), 12);
}

TEST(TitheMessagePause, OffAndAnUnknownBlockAreTheProgramsOwnLength) {
  const a_line r;
  EXPECT_EQ(r.left_up(0, 12), 12);
  r.arm();
  r.put_word(block_segment, at_version, 2);
  EXPECT_EQ(r.left_up(0, 12), 12);
}

}  // namespace
}  // namespace amberfolio::machine
