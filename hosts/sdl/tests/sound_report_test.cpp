// SPDX-License-Identifier: AGPL-3.0-only
//
// sound_report.h: what the desktop says about the Tandy chip (#404). A
// copy whose file names another device says so before the load; one that
// already says Tandy, or says nothing, is quiet; and a run that never
// touched the chip adds no line to its end.

#include "sound_report.h"

#include <cstdint>
#include <optional>

#include "amberfolio/machine/launcher_view.h"
#include "gtest/gtest.h"

namespace amberfolio::sdl {
namespace {

/// What each program's configuration file says, as the reader answers it.
machine::configured_sound pool(char letter) {
  return {.file = "POOL.CFG", .letter = static_cast<std::uint8_t>(letter)};
}
machine::configured_sound curse(char letter) {
  return {.file = "CURSE.CFG", .letter = static_cast<std::uint8_t>(letter)};
}

TEST(SoundReport, AFileThatNamesTheSpeakerIsSaid) {
  EXPECT_EQ(started_sound_line(pool('P')),
            "amberfolio: POOL.CFG sound P, started as T (Tandy sound)\n");
  EXPECT_EQ(started_sound_line(pool('S')),
            "amberfolio: POOL.CFG sound S, started as T (Tandy sound)\n");
  EXPECT_EQ(started_sound_line(curse('P')),
            "amberfolio: CURSE.CFG sound P, started as T (Tandy sound)\n");
}

TEST(SoundReport, ACopyStartedAsAnotherDeviceSaysWhich) {
  // `--sound` (#616): the device asked for is named, and a file that
  // already says it is quiet.
  machine::configured_sound said = pool('T');
  said.started = 'P';
  EXPECT_EQ(started_sound_line(said),
            "amberfolio: POOL.CFG sound T, started as P (PC speaker)\n");
  said.started = 'S';
  EXPECT_EQ(started_sound_line(said),
            "amberfolio: POOL.CFG sound T, started as S (silent)\n");
  said.file = "BLADES.CFG";
  said.started = 'A';
  EXPECT_EQ(started_sound_line(said),
            "amberfolio: BLADES.CFG sound T, started as A (AdLib)\n");
  said.letter = 'A';
  EXPECT_EQ(started_sound_line(said), "");
}

TEST(SoundReport, ACopyStartedBehindAnotherDriverSaysWhich) {
  EXPECT_EQ(started_sound_line(machine::configured_sound{
                .file = "TREASURE.CFG", .letter = '3', .started = '1'}),
            "amberfolio: TREASURE.CFG sound 3, started as 1 (Sound Blaster)\n");
}

TEST(SoundReport, AFileThatAlreadySaysTandyOrNothingIsQuiet) {
  EXPECT_EQ(started_sound_line(pool('T')), "");
  EXPECT_EQ(started_sound_line(curse('T')), "");
  EXPECT_EQ(started_sound_line(std::nullopt), "");
}

TEST(SoundReport, TheChipsTrafficOnlyWhenThereWasSome) {
  EXPECT_EQ(chip_traffic_line(0, 0), "");
  EXPECT_EQ(chip_traffic_line(1907, 0),
            "amberfolio: tandy writes=1907 dropped=0\n");
  EXPECT_EQ(chip_traffic_line(0, 3), "amberfolio: tandy writes=0 dropped=3\n");
}

TEST(SoundReport, TheCardsTrafficOnlyWhenThereWasSome) {
  EXPECT_EQ(card_traffic_line(0, 0), "");
  EXPECT_EQ(card_traffic_line(3609, 0),
            "amberfolio: adlib writes=3609 dropped=0\n");
  EXPECT_EQ(card_traffic_line(0, 2), "amberfolio: adlib writes=0 dropped=2\n");
}

TEST(SoundReport, TheSoundBlastersSamplesOnlyWhenThereWereSome) {
  EXPECT_EQ(blaster_traffic_line(0, 0), "");
  EXPECT_EQ(blaster_traffic_line(9000, 0),
            "amberfolio: sound blaster samples=9000 dropped=0\n");
}

}  // namespace
}  // namespace amberfolio::sdl
