// SPDX-License-Identifier: AGPL-3.0-only
//
// What a launch settles on once the command line and the config file have
// both been read (launch_config.h, #382, #472). desktop_config_test.cpp holds
// the format and the `prefer()` rule on their own; this is the same rule
// through the host's own plumbing -- the file path, the replay exemption, the
// first run -- which is where a quiet overruling of a flag would live.
//
// Every case is headless, or has a config that already answers the sidecar
// question: this host asks that question on stdin, and a test must never be
// the thing it waits for.

#include "launch_config.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "desktop_config.h"
#include "options.h"

namespace amberfolio::sdl {
namespace {

using ::testing::ElementsAre;
using ::testing::HasSubstr;

/// A scratch directory of this test's own, gone when it is.
class LaunchConfig : public ::testing::Test {
 protected:
  void SetUp() override {
    dir_ =
        std::filesystem::temp_directory_path() /
        ("amberfolio-launch-config-" +
         std::string(
             ::testing::UnitTest::GetInstance()->current_test_info()->name()));
    std::filesystem::remove_all(dir_);
    std::filesystem::create_directories(dir_);
  }

  void TearDown() override {
    std::error_code why;
    std::filesystem::remove_all(dir_, why);
  }

  /// A config file with this text, and its path.
  [[nodiscard]] std::string config_with(std::string_view text) const {
    const std::filesystem::path path = dir_ / "config.txt";
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << text;
    return path.string();
  }

  [[nodiscard]] std::string path_of(std::string_view name) const {
    return (dir_ / name).string();
  }

 private:
  std::filesystem::path dir_;
};

TEST(VolumePercent, RoundTripsEveryPercentageTheFlagTakes) {
  for (unsigned percent = 0; percent <= 100; ++percent) {
    EXPECT_EQ(volume_percent(static_cast<float>(percent) / 100.0F), percent);
  }
  EXPECT_EQ(volume_percent(0.333F), 33U);
}

TEST(NobodyIsAtTheKeyboard, IsTheShapeOfTheRunAndNotATerminal) {
  options person;
  EXPECT_FALSE(nobody_is_at_the_keyboard(person));

  for (int shape = 0; shape < 6; ++shape) {
    options driven;
    switch (shape) {
      case 0:
        driven.headless = true;
        break;
      case 1:
        driven.presses.emplace_back();
        break;
      case 2:
        driven.pulls.emplace_back();
        break;
      case 3:
        driven.record_path = "a.rec";
        break;
      case 4:
        driven.dump_prefix = "out";
        break;
      default:
        driven.verify = true;
        break;
    }
    EXPECT_TRUE(nobody_is_at_the_keyboard(driven)) << shape;
  }
}

TEST(ConfigOf, WritesWhatTheRunSettledOn) {
  options opts;
  opts.root = "games/por";
  opts.program = "START.EXE";
  opts.seams = {"automap"};
  opts.volume = 0.5F;
  opts.muted = true;
  opts.speed = machine::speed_preset::turbo_xt;
  opts.speed_chosen = true;
  opts.scale = 2;
  opts.save_sidecars = true;

  const desktop_config config = config_of(opts);
  EXPECT_EQ(config.game_directory, "games/por");
  EXPECT_EQ(config.program, "START.EXE");
  EXPECT_THAT(config.seams.value_or(std::vector<std::string>{}),
              ElementsAre("automap"));
  EXPECT_EQ(config.volume_percent, 50U);
  EXPECT_EQ(config.muted, true);
  EXPECT_EQ(config.speed, "turbo");
  EXPECT_EQ(config.scale, 2U);
  EXPECT_EQ(config.save_sidecars, true);
  EXPECT_FALSE(config.journal_ocr.has_value())
      << "a discovered engine is never frozen into the file";
  EXPECT_FALSE(config.mouse.has_value())
      << "a machine with no mouse writes no line about one";

  opts.mouse = true;
  EXPECT_EQ(config_of(opts).mouse, true);

  EXPECT_FALSE(config.fast_forward.has_value());
  EXPECT_FALSE(config.fast_forward_factor.has_value());
  opts.fast_forward = true;
  opts.fast_forward_factor = 3;
  EXPECT_EQ(config_of(opts).fast_forward, true);
  EXPECT_EQ(config_of(opts).fast_forward_factor, 3U);
}

TEST(ConfigOf, LeavesOutWhatNobodyNamed) {
  const desktop_config config = config_of(options{});
  EXPECT_FALSE(config.game_directory.has_value());
  EXPECT_FALSE(config.program.has_value());
  EXPECT_FALSE(config.seams.has_value());
  EXPECT_FALSE(config.settings.has_value());
  EXPECT_FALSE(config.speed.has_value())
      << "a speed the edition chose is not the player's to remember";
}

TEST(SettledSettings, TheCommandLineWinsSeamBySeam) {
  // Per seam rather than the seams' whole-list rule: a `--setting` for one
  // seam says nothing about another's remembered number.
  options opts;
  opts.remembered_settings = {{.seam = "message-pause", .value = 2000},
                              {.seam = "other", .value = 3}};
  opts.settings = {{.seam = "message-pause", .value = 500},
                   {.seam = "third", .value = 9}};
  EXPECT_THAT(
      settled_settings(opts),
      ElementsAre(seam_setting_choice{.seam = "message-pause", .value = 500},
                  seam_setting_choice{.seam = "other", .value = 3},
                  seam_setting_choice{.seam = "third", .value = 9}));
  EXPECT_EQ(config_of(opts).settings, settled_settings(opts));
}

TEST(ConfigOf, WritesASeamThatStartsOnOnlyWhenItIsOff) {
  options opts;
  opts.seams = {"automap", "widescreen"};
  opts.seams_off = {"smooth-view", "journal"};
  opts.remembered_seams_off = {"smooth-view", "a-later-builds-seam"};
  const desktop_config config = config_of(opts);
  EXPECT_THAT(config.seams.value_or(std::vector<std::string>{}),
              ElementsAre("automap"))
      << "`widescreen` is on for somebody who never said";
  EXPECT_THAT(config.seams_off.value_or(std::vector<std::string>{}),
              ElementsAre("smooth-view", "a-later-builds-seam"))
      << "`journal` is off for that person, and no line says so twice";
}

TEST_F(LaunchConfig, AFlagForOneSeamLeavesTheFilesWordOnAnother) {
  const std::string file = config_with(
      "amberfolio-config 5\n"
      "game-directory /games/por\n"
      "program START.EXE\n"
      "seam automap\n"
      "seam journal\n"
      "seam-off smooth-view\n"
      "seam-off widescreen\n");
  const auto settled = [&file](const auto& say) {
    options opts;
    opts.headless = true;
    opts.config_path = file;
    say(opts);
    testing::internal::CaptureStderr();
    EXPECT_TRUE(settle_config(opts));
    static_cast<void>(testing::internal::GetCapturedStderr());
    return opts;
  };

  const options silent = settled([](options&) {});
  EXPECT_THAT(silent.seams, ElementsAre("automap", "journal"));
  EXPECT_THAT(silent.remembered_seams_off,
              ElementsAre("smooth-view", "widescreen"));

  // `--seam` replaces the file's `seam` lines, and of its `seam-off` lines
  // only the one for the seam it names.
  const options on = settled([](options& opts) {
    opts.seams = {"widescreen"};
    opts.given.seams = true;
  });
  EXPECT_THAT(on.seams, ElementsAre("widescreen"));
  EXPECT_THAT(on.remembered_seams_off, ElementsAre("smooth-view"));

  const options off =
      settled([](options& opts) { opts.seams_off = {"journal"}; });
  EXPECT_THAT(off.seams, ElementsAre("automap"));
  EXPECT_THAT(off.remembered_seams_off,
              ElementsAre("smooth-view", "widescreen"));
}

TEST_F(LaunchConfig, TheConfigFillsWhatTheCommandLineLeftOut) {
  options opts;
  opts.headless = true;
  opts.config_path = config_with(
      "amberfolio-config 1\n"
      "game-directory /games/por\n"
      "program START.EXE\n"
      "seam automap\n"
      "setting message-pause 2000\n"
      "volume 40\n"
      "speed turbo\n"
      "scale 2\n"
      "save-sidecars off\n");

  testing::internal::CaptureStderr();
  ASSERT_TRUE(settle_config(opts));
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              HasSubstr("amberfolio: config read "));

  EXPECT_EQ(opts.root.generic_string(), "/games/por");
  EXPECT_EQ(opts.program, "START.EXE");
  EXPECT_THAT(opts.seams, ElementsAre("automap"));
  EXPECT_TRUE(opts.seams_from_config);
  EXPECT_THAT(
      opts.remembered_settings,
      ElementsAre(seam_setting_choice{.seam = "message-pause", .value = 2000}));
  EXPECT_THAT(opts.settings, ::testing::IsEmpty());
  EXPECT_FLOAT_EQ(opts.volume, 0.4F);
  EXPECT_EQ(opts.speed, machine::speed_preset::turbo_xt);
  EXPECT_EQ(opts.scale, 2U);
  EXPECT_FALSE(opts.save_sidecars);
}

TEST_F(LaunchConfig, AFlagIsNeverOverruledEvenOneThatNamesTheDefault) {
  options opts;
  opts.headless = true;
  opts.config_path = config_with(
      "amberfolio-config 1\n"
      "game-directory /games/por\n"
      "program START.EXE\n"
      "seam automap\n"
      "speed turbo\n"
      "save-sidecars off\n");
  opts.speed = machine::speed_preset::pc_xt;
  opts.given.speed = true;
  opts.seams = {"journal"};
  opts.given.seams = true;

  testing::internal::CaptureStderr();
  ASSERT_TRUE(settle_config(opts));
  static_cast<void>(testing::internal::GetCapturedStderr());

  EXPECT_EQ(opts.speed, machine::speed_preset::pc_xt);
  EXPECT_THAT(opts.seams, ElementsAre("journal"));
  EXPECT_FALSE(opts.seams_from_config);
}

TEST_F(LaunchConfig, TheDefaultSpeedInAFileIsNobodysChoice) {
  // Every config `--remember` wrote before the editions had speeds of
  // their own says `speed xt`, whoever wrote it and whatever they thought.
  const auto chosen = [this](std::string_view speed, bool given) {
    options opts;
    opts.headless = true;
    opts.config_path = config_with(
        "amberfolio-config 1\n"
        "game-directory /games/pools\n"
        "program GAME.EXE\n"
        "speed " +
        std::string(speed) + "\n");
    opts.given.speed = given;
    testing::internal::CaptureStderr();
    EXPECT_TRUE(settle_config(opts));
    static_cast<void>(testing::internal::GetCapturedStderr());
    return opts.speed_chosen;
  };
  EXPECT_FALSE(chosen("xt", false));
  EXPECT_TRUE(chosen("at", false));
  EXPECT_TRUE(chosen("xt", true)) << "a flag that names it is a choice";
}

TEST_F(LaunchConfig, ANoConfigRunReadsNothing) {
  options opts;
  opts.headless = true;
  opts.no_config = true;
  opts.root = "games/por";
  opts.program = "START.EXE";

  testing::internal::CaptureStderr();
  ASSERT_TRUE(settle_config(opts));
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              ::testing::Not(HasSubstr("config read")));
}

TEST_F(LaunchConfig, AReplayReadsNoConfigAtAll) {
  options opts;
  opts.replay_path = "a.rec";
  opts.root = "games/por";
  opts.program = "START.EXE";
  opts.config_path = config_with(
      "amberfolio-config 1\n"
      "speed 386\n"
      "seam automap\n");

  testing::internal::CaptureStderr();
  ASSERT_TRUE(settle_config(opts));
  const std::string said = testing::internal::GetCapturedStderr();

  EXPECT_THAT(said, HasSubstr("config not read for --replay"));
  EXPECT_EQ(opts.speed, machine::default_speed);
  EXPECT_TRUE(opts.seams.empty());
}

TEST_F(LaunchConfig, AReplayWithoutItsDiskIsACommandLineToFix) {
  options opts;
  opts.replay_path = "a.rec";
  opts.config_path = config_with(
      "amberfolio-config 1\n"
      "game-directory /games/por\n"
      "program START.EXE\n");

  testing::internal::CaptureStderr();
  EXPECT_FALSE(settle_config(opts));
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              HasSubstr("a replay needs the directory and the program"));
  EXPECT_FALSE(opts.first_run) << "an error, not an invitation";
}

TEST_F(LaunchConfig, NothingToRunAndNoConfigIsAFirstRun) {
  options opts;
  opts.headless = true;
  opts.config_path = path_of("not-there.txt");

  testing::internal::CaptureStderr();
  EXPECT_FALSE(settle_config(opts));
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              HasSubstr("no game directory yet, which is not a problem"));
  EXPECT_TRUE(opts.first_run);
}

TEST_F(LaunchConfig, AConfigThisBuildCannotReadIsLeftAndTheDefaultsStand) {
  options opts;
  opts.headless = true;
  opts.root = "games/por";
  opts.program = "START.EXE";
  const std::string text =
      "amberfolio-config 1\n"
      "volume loud\n";
  opts.config_path = config_with(text);

  testing::internal::CaptureStderr();
  ASSERT_TRUE(settle_config(opts));
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              HasSubstr("config starting on the defaults"));
  EXPECT_FLOAT_EQ(opts.volume, 1.0F);

  std::ifstream still(opts.config_path, std::ios::binary);
  const std::string kept((std::istreambuf_iterator<char>(still)),
                         std::istreambuf_iterator<char>());
  EXPECT_EQ(kept, text) << "never repaired";
}

TEST_F(LaunchConfig, RememberWritesTheSettledRunAndForgetEmptiesIt) {
  options opts;
  opts.headless = true;
  opts.root = "games/por";
  opts.program = "START.EXE";
  opts.speed = machine::speed_preset::at;
  opts.given.speed = true;
  opts.settings = {{.seam = "message-pause", .value = 750}};
  opts.save_sidecars = false;
  opts.given.save_sidecars = true;
  opts.remember = true;
  opts.config_path = path_of("remembered.txt");

  testing::internal::CaptureStderr();
  ASSERT_TRUE(settle_config(opts));
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              HasSubstr("config remembered "));

  desktop_config back;
  std::ifstream file(opts.config_path, std::ios::binary);
  const std::string text((std::istreambuf_iterator<char>(file)),
                         std::istreambuf_iterator<char>());
  ASSERT_TRUE(back.parse(text).ok());
  EXPECT_EQ(back.program, "START.EXE");
  EXPECT_EQ(back.speed, "at");
  EXPECT_EQ(back.settings, (std::optional<std::vector<seam_setting_choice>>{
                               {{.seam = "message-pause", .value = 750}}}));

  options forget;
  forget.headless = true;
  forget.forget_config = true;
  forget.config_path = opts.config_path;
  testing::internal::CaptureStderr();
  EXPECT_FALSE(settle_config(forget));
  static_cast<void>(testing::internal::GetCapturedStderr());

  std::ifstream emptied(opts.config_path, std::ios::binary);
  const std::string after((std::istreambuf_iterator<char>(emptied)),
                          std::istreambuf_iterator<char>());
  desktop_config nothing;
  ASSERT_TRUE(nothing.parse(after).ok());
  EXPECT_TRUE(nothing.empty());
}

TEST_F(LaunchConfig, ThePanelRemembersOneNumberOverWhatTheFileHeld) {
  options opts;
  opts.config_path = config_with(
      "amberfolio-config 4\n"
      "program START.EXE\n"
      "seam automap\n"
      "setting other 3\n"
      "setting message-pause 2000\n");
  // A driving script's number for another seam is not the player's.
  opts.settings = {{.seam = "other", .value = 9}};

  testing::internal::CaptureStderr();
  remember_panel_setting(opts, "message-pause", 1750);
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              HasSubstr("config setting remembered in "));

  desktop_config back;
  std::ifstream file(opts.config_path, std::ios::binary);
  const std::string text((std::istreambuf_iterator<char>(file)),
                         std::istreambuf_iterator<char>());
  ASSERT_TRUE(back.parse(text).ok());
  EXPECT_EQ(back.program, "START.EXE");
  EXPECT_EQ(back.seams, (std::optional<std::vector<std::string>>{{"automap"}}));
  EXPECT_EQ(back.settings, (std::optional<std::vector<seam_setting_choice>>{
                               {{.seam = "other", .value = 3},
                                {.seam = "message-pause", .value = 1750}}}));
}

/// A seam that holds something only its own point can give back, and
/// never gives it back: switched off, it stays on and stopping (#657).
void hold_for_good(machine::machine& /*box*/, machine::seam_context& ctx) {
  ctx.hold_for_points(true);
}
constexpr std::string_view held_hex =
    "6565656565656565656565656565656565656565656565656565656565656565";
constexpr std::array<std::string_view, 1> held_binaries{held_hex};
constexpr std::array<machine::seam_point, 1> held_points{
    {{.module = machine::resident_image, .offset = 0, .run = &hold_for_good}}};
constexpr machine::seam_definition held_seam{.id = "test-held-panel",
                                             .about = "holds for good",
                                             .fingerprints = held_binaries,
                                             .points = held_points};

TEST_F(LaunchConfig, ASeamOnItsWayOffIsRememberedOff) {
  // On the heap: a machine is a megabyte of memory.
  const auto owned =
      std::make_unique<machine::machine>(machine::memory_layout::pc);
  machine::machine& box = *owned;
  ASSERT_TRUE(box.seams().add(held_seam));
  sha256_digest digest;
  ASSERT_TRUE(machine::parse_digest(held_hex, digest));
  box.seams().loaded(digest, machine::image_load_segment);
  const std::uint32_t at =
      cpu::physical_address(machine::image_load_segment, 0);
  box.memory().ram()[at] = 0xF4;  // HLT on the point
  box.processor().reset();
  box.processor().regs()[cpu::sreg::cs] = machine::image_load_segment;
  box.processor().regs().ip = 0;
  ASSERT_EQ(box.seams().enable("test-held-panel"), machine::seam_reason::none);
  box.step();
  ASSERT_EQ(box.seams().disable("test-held-panel"), machine::seam_reason::none);
  ASSERT_EQ(box.seams().status("test-held-panel").state,
            machine::seam_state::on);
  ASSERT_TRUE(box.seams().status("test-held-panel").stopping);

  options opts;
  opts.config_path = config_with(
      "amberfolio-config 4\n"
      "program START.EXE\n"
      "seam test-held-panel\n");
  testing::internal::CaptureStderr();
  remember_panel_seams(opts, box.seams());
  static_cast<void>(testing::internal::GetCapturedStderr());

  desktop_config back;
  std::ifstream file(opts.config_path, std::ios::binary);
  const std::string text((std::istreambuf_iterator<char>(file)),
                         std::istreambuf_iterator<char>());
  ASSERT_TRUE(back.parse(text).ok());
  EXPECT_FALSE(back.seams.has_value())
      << "the player switched it off, whatever the engine is finishing";
}

TEST_F(LaunchConfig, ThePanelRemembersASeamThatStartsOnOnlyWhenItIsOff) {
  const auto owned =
      std::make_unique<machine::machine>(machine::memory_layout::pc);
  machine::seam_engine& seams = owned->seams();
  options opts;
  opts.config_path = config_with(
      "amberfolio-config 4\n"
      "program START.EXE\n");
  const auto written = [&opts, &seams] {
    testing::internal::CaptureStderr();
    remember_panel_seams(opts, seams);
    static_cast<void>(testing::internal::GetCapturedStderr());
    desktop_config back;
    std::ifstream file(opts.config_path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
    EXPECT_TRUE(back.parse(text).ok());
    return back;
  };
  const machine::seam_definition* wide = seams.find("widescreen");
  ASSERT_NE(wide, nullptr);
  sha256_digest digest;
  ASSERT_TRUE(machine::parse_digest(wide->fingerprints.front(), digest));
  seams.loaded(digest, machine::image_load_segment);
  ASSERT_EQ(seams.enable("widescreen"), machine::seam_reason::none);
  ASSERT_EQ(seams.enable("automap"), machine::seam_reason::none);

  // `smooth-view` is off on this machine, and that is what is written.
  EXPECT_THAT(written().seams.value_or(std::vector<std::string>{}),
              ElementsAre("automap"));
  EXPECT_THAT(written().seams_off.value_or(std::vector<std::string>{}),
              ElementsAre("smooth-view"));

  // On again is the file that never said.
  ASSERT_EQ(seams.enable("smooth-view"), machine::seam_reason::none);
  EXPECT_FALSE(written().seams_off.has_value());

  // And with a program that has neither, what was said of them stays.
  ASSERT_EQ(seams.disable("widescreen"), machine::seam_reason::none);
  EXPECT_THAT(written().seams_off.value_or(std::vector<std::string>{}),
              ElementsAre("widescreen"));
  ASSERT_TRUE(machine::parse_digest(held_hex, digest));
  seams.loaded(digest, machine::image_load_segment);
  ASSERT_EQ(seams.status("widescreen").state, machine::seam_state::unavailable);
  EXPECT_THAT(written().seams_off.value_or(std::vector<std::string>{}),
              ElementsAre("widescreen"));
}

TEST_F(LaunchConfig, ThePanelRemembersFastForwardOverWhatTheFileHeld) {
  options opts;
  opts.config_path = config_with(
      "amberfolio-config 4\n"
      "program START.EXE\n"
      "fast-forward on\n");
  const auto written = [&opts] {
    desktop_config back;
    std::ifstream file(opts.config_path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
    EXPECT_TRUE(back.parse(text).ok());
    EXPECT_EQ(back.program, "START.EXE");
    return back;
  };
  testing::internal::CaptureStderr();
  host::fast_forward ahead;
  ahead.set_factor(5);
  remember_fast_forward(opts, ahead);
  EXPECT_FALSE(written().fast_forward.has_value());
  EXPECT_EQ(written().fast_forward_factor, 5U) << "off keeps the number";
  ahead.set_on(true);
  remember_fast_forward(opts, ahead);
  EXPECT_EQ(written().fast_forward, true);
  static_cast<void>(testing::internal::GetCapturedStderr());
}

TEST_F(LaunchConfig, SwitchingFastForwardOffHereKeepsTheFilesNumber) {
  options opts;
  opts.given.root = opts.given.program = true;
  opts.root = "games/por";
  opts.program = "START.EXE";
  opts.headless = true;
  opts.given.fast_forward = true;
  opts.config_path = config_with(
      "amberfolio-config 4\n"
      "fast-forward on\n"
      "fast-forward-factor 6\n");
  testing::internal::CaptureStderr();
  ASSERT_TRUE(settle_config(opts));
  static_cast<void>(testing::internal::GetCapturedStderr());
  EXPECT_FALSE(opts.fast_forward);
  EXPECT_EQ(opts.fast_forward_factor, 6U);
}

TEST_F(LaunchConfig, ThePanelWritesNothingUnderNoConfig) {
  options opts;
  opts.no_config = true;
  testing::internal::CaptureStderr();
  remember_panel_setting(opts, "message-pause", 1750);
  EXPECT_THAT(testing::internal::GetCapturedStderr(),
              HasSubstr("this choice is not remembered"));
}

}  // namespace
}  // namespace amberfolio::sdl
