// SPDX-License-Identifier: AGPL-3.0-only
//
// When a frame is due (pacing.h, #343, #695), on a clock the test turns.

#include "pacing.h"

#include <gtest/gtest.h>

#include <chrono>

#include "amberfolio/machine/pit.h"

namespace amberfolio::sdl {
namespace {

using clock = frame_schedule::clock;
using std::chrono::milliseconds;

/// A tenth of a second of virtual time, so that the deadlines are round.
constexpr machine::ticks tenth = machine::pit_input_hz / 10;

[[nodiscard]] long long in_ms(clock::duration from) {
  return std::chrono::round<milliseconds>(from).count();
}

TEST(FrameSchedule, CountsEveryDeadlineFromOneInstant) {
  const clock::time_point start{};
  frame_schedule schedule(start);
  EXPECT_EQ(in_ms(schedule.due(tenth, 1.0, start + milliseconds(5)) - start),
            100);
  // A frame that overran is made up for by a shorter wait, not forgotten.
  EXPECT_EQ(in_ms(schedule.due(tenth, 1.0, start + milliseconds(130)) - start),
            200);
  EXPECT_EQ(in_ms(schedule.due(tenth, 1.0, start + milliseconds(205)) - start),
            300);
}

TEST(FrameSchedule, ARateDividesTheWait) {
  const clock::time_point start{};
  frame_schedule schedule(start);
  EXPECT_EQ(in_ms(schedule.due(tenth, 4.0, start) - start), 25);
  EXPECT_EQ(in_ms(schedule.due(tenth, 4.0, start) - start), 50);
}

TEST(FrameSchedule, ANewRateOwesNothingFromTheOldOne) {
  const clock::time_point start{};
  frame_schedule schedule(start);
  EXPECT_EQ(in_ms(schedule.due(tenth, 1.0, start) - start), 100);
  // Ten frames at four times the pace that this host took ten times too
  // long over: 750 ms late by the end.
  for (int frame = 0; frame < 10; ++frame) {
    static_cast<void>(
        schedule.due(tenth, 4.0, start + milliseconds(100 * (frame + 1))));
  }
  const clock::time_point let_go = start + milliseconds(1100);
  EXPECT_EQ(in_ms(schedule.due(tenth, 1.0, let_go) - let_go), 100);
  EXPECT_EQ(
      in_ms(schedule.due(tenth, 1.0, let_go + milliseconds(100)) - let_go),
      200);
}

}  // namespace
}  // namespace amberfolio::sdl
