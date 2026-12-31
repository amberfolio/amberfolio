// SPDX-License-Identifier: AGPL-3.0-only
//
// The scene on The Candle Tithe (tithe_scene.h), over a map of this file's
// own.

#include <cstdint>
#include <string>
#include <string_view>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/scene.h"
#include "amberfolio/machine/seam.h"
#include "gtest/gtest.h"
#include "seam_tithe_rig.h"

namespace amberfolio::machine {
namespace {

using namespace tithe_rig;  // NOLINT(google-build-using-namespace)

[[nodiscard]] scene scene_of(const rig& r) {
  scene out{};
  static_cast<void>(read_scene(*r.box, out));
  return out;
}

TEST(TitheScene, SaysTheSquareItsSidesAndThePlace) {
  const rig r;
  r.stand(5, 6, east);
  r.string_is(name_segment, 0, "THE FORECOURT");
  r.between(5, 6, north, wall);
  r.between(5, 6, east, door | passes);
  r.between(5, 6, south, opening | passes);
  r.between(5, 6, west, door);
  const scene s = scene_of(r);
  ASSERT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(std::string_view(s.zone.data(), s.zone_length), "THE FORECOURT");
  EXPECT_EQ(s.area, 1);
  EXPECT_EQ(s.x, 5);
  EXPECT_EQ(s.y, 6);
  EXPECT_EQ(s.facing, scene_east);
  ASSERT_GE(s.view_count, 1U);
  EXPECT_EQ(s.view[0].face(scene_north), scene_face::wall);
  EXPECT_EQ(s.view[0].face(scene_east), scene_face::door);
  EXPECT_EQ(s.view[0].face(scene_south), scene_face::opening);
  EXPECT_EQ(s.view[0].face(scene_west), scene_face::shut);
  EXPECT_FALSE(s.map_kept);
}

TEST(TitheScene, ASecretDoorIsAWallTillThePartyHasGoneThrough) {
  const rig r;
  r.arm();
  r.between(8, 8, north, wall | passes);
  r.wait();
  EXPECT_EQ(scene_of(r).view[0].face(scene_north), scene_face::wall);
  r.stand(8, 7, north);
  r.wait();
  r.stand(8, 8, north);
  r.wait();
  const scene s = scene_of(r);
  EXPECT_EQ(s.view[0].face(scene_north), scene_face::door);
  EXPECT_TRUE(s.map_kept);
  EXPECT_GT(s.map_count, 0U);
}

TEST(TitheScene, EveryOtherScreenIsElsewhere) {
  const rig r;
  for (const std::uint8_t mode : {title, meeting, fighting, sheet}) {
    r.now(mode, no_bar);
    scene out{};
    EXPECT_EQ(read_scene(*r.box, out), scene_trouble::elsewhere) << int{mode};
    // Not the last square the party stood on.
    EXPECT_EQ(out.screen, scene_screen::none) << int{mode};
  }
}

TEST(TitheScene, ABlockOfAnotherVersionIsNotBelieved) {
  const rig r;
  r.put_word(block_segment, at_version, 2);
  scene out{};
  EXPECT_EQ(read_scene(*r.box, out), scene_trouble::wrong_binary);
}

}  // namespace
}  // namespace amberfolio::machine
