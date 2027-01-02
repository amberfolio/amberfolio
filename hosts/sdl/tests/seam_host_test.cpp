// SPDX-License-Identifier: AGPL-3.0-only
//
// Which seams a launch has on when nobody named them (`starting_seams()`,
// #718, #719), and what turns one of those off: the rule by itself, over an
// engine told which program it has, since no test here has the program.

#include "seam_host.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <string_view>

#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "options.h"

namespace amberfolio::sdl {
namespace {

using ::testing::ElementsAre;
using ::testing::HasSubstr;
using ::testing::IsEmpty;
using ::testing::UnorderedElementsAre;

/// A machine whose engine has been told its program is the one the two
/// seams about the picture are for. On the heap: it is a megabyte.
[[nodiscard]] std::unique_ptr<machine::machine> with_the_program() {
  auto box = std::make_unique<machine::machine>(machine::memory_layout::pc);
  const machine::seam_definition* wide = box->seams().find("widescreen");
  EXPECT_NE(wide, nullptr);
  sha256_digest digest;
  EXPECT_TRUE(machine::parse_digest(wide->fingerprints.front(), digest));
  box->seams().loaded(digest, machine::image_load_segment);
  return box;
}

[[nodiscard]] bool is_on(const machine::machine& box, std::string_view id) {
  return box.seams().status(id).state == machine::seam_state::on;
}

TEST(StartingSeams, AreTheTwoAboutThePictureForSomebodyWhoSaidNothing) {
  const auto box = with_the_program();
  EXPECT_THAT(starting_seams(box->seams(), options{}),
              UnorderedElementsAre("smooth-view", "widescreen"));
}

TEST(StartingSeams, AreNoneWhereNobodyIsLooking) {
  const auto box = with_the_program();
  options headless;
  headless.headless = true;
  EXPECT_THAT(starting_seams(box->seams(), headless), IsEmpty());
  options replay;
  replay.replay_path = "a.rec";
  EXPECT_THAT(starting_seams(box->seams(), replay), IsEmpty())
      << "a recording's seams are its own";
}

TEST(StartingSeams, AreNoneForAProgramThatHasNone) {
  const auto box =
      std::make_unique<machine::machine>(machine::memory_layout::pc);
  EXPECT_THAT(starting_seams(box->seams(), options{}), IsEmpty());
}

TEST(StartingSeams, LeaveOffWhatTheFlagOrTheFileTurnedOff) {
  const auto box = with_the_program();
  options flag;
  flag.seams_off = {"widescreen"};
  EXPECT_THAT(starting_seams(box->seams(), flag), ElementsAre("smooth-view"));
  options file;
  file.remembered_seams_off = {"smooth-view"};
  EXPECT_THAT(starting_seams(box->seams(), file), ElementsAre("widescreen"));
}

TEST(EnableRequestedSeams, TurnsTheStartingOnesOnBesideThoseNamed) {
  const auto box = with_the_program();
  options opts;
  opts.seams = {"automap"};
  testing::internal::CaptureStderr();
  ASSERT_TRUE(enable_requested_seams(*box, opts));
  static_cast<void>(testing::internal::GetCapturedStderr());
  EXPECT_TRUE(is_on(*box, "automap"));
  EXPECT_TRUE(is_on(*box, "widescreen"));
  EXPECT_TRUE(is_on(*box, "smooth-view"));
  EXPECT_TRUE(shows_another_picture(box->seams()));
}

TEST(EnableRequestedSeams, TurnsANamedOneOnInARunNobodyWatches) {
  const auto box = with_the_program();
  options opts;
  opts.headless = true;
  opts.seams = {"widescreen"};
  ASSERT_TRUE(enable_requested_seams(*box, opts));
  EXPECT_TRUE(is_on(*box, "widescreen"));
  EXPECT_FALSE(is_on(*box, "smooth-view"));
}

TEST(EnableRequestedSeams, AnIdNobodyKnowsStopsAFlagAndNotAFile) {
  const auto box = with_the_program();
  options flag;
  flag.seams_off = {"wide-screen"};
  testing::internal::CaptureStderr();
  EXPECT_FALSE(enable_requested_seams(*box, flag));
  EXPECT_THAT(
      testing::internal::GetCapturedStderr(),
      HasSubstr("--no-seam wide-screen refused (no seam by that name)"));

  options file;
  file.remembered_seams_off = {"wide-screen"};
  testing::internal::CaptureStderr();
  EXPECT_TRUE(enable_requested_seams(*box, file));
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              HasSubstr("seam wide-screen was remembered off"));
  EXPECT_TRUE(is_on(*box, "widescreen"));
}

}  // namespace
}  // namespace amberfolio::sdl
