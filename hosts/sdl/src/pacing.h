// SPDX-License-Identifier: AGPL-3.0-only
//
// Where a run slice ends and how long the host waits after it (#472, split
// from main.cpp). Virtual time first and wall time second, never the other
// way round: PLAN.md §4, and main.cpp's account of the loop.

#pragma once

#include <chrono>
#include <cstdint>

#include "amberfolio/machine/machine.h"

namespace amberfolio::sdl {

/// Where this run slice has to stop: the next frame boundary, or a
/// budget, whichever comes first.
///
/// Clamping the slice rather than checking after it is what makes
/// `--steps N` end on step N rather than somewhere inside frame N+1. A
/// step budget becomes a tick budget through
/// `machine::time_after_steps()`, which is the machine's own arithmetic
/// because it is the only thing that knows the fraction of a tick
/// carried over from the last step — on a machine faster than one
/// instruction per tick, doing the multiplication out here would land a
/// tick away from the step actually asked for.
///
/// A replay's next event is one more thing that may bring it closer, and
/// the reason it is a clamp and not a check: an event the machine
/// consumes has to arrive on the exact tick it was recorded at, and a
/// loop that noticed the tick after running through it would already
/// have run the wrong machine. The one thing the player does not answer
/// here is a checkpoint of a stopped machine, which this loop has to be
/// allowed to run past in order to arrive at (machine/replay.h).
[[nodiscard]] machine::ticks slice_end(const machine::machine& box,
                                       machine::ticks frame_ticks,
                                       std::uint64_t step_budget,
                                       machine::ticks tick_budget,
                                       machine::ticks next_event);

/// Run one slice, to `slice_end()`, and then whatever of a step budget is
/// left inside the tick it ended on. A machine that takes several steps to
/// a tick (`--speed 386`) can owe a few with no tick left to run to, and a
/// loop that only ran to ticks would go round for ever owing them.
void run_slice(machine::machine& box, machine::ticks frame_ticks,
               std::uint64_t step_budget, machine::ticks tick_budget,
               machine::ticks next_event);

/// When each frame of the run is due to end, on the wall clock.
///
/// Every deadline is counted from one fixed instant and not from the end of
/// the frame before: main.cpp's `schedule` says why. The instant moves only
/// when the rate does (#695), and then to now: time a host could not keep up
/// with at one rate is not owed at the next, so letting go of fast-forward
/// is the normal pace from that frame on.
class frame_schedule {
 public:
  using clock = std::chrono::steady_clock;

  explicit frame_schedule(clock::time_point start) noexcept : origin_(start) {}

  /// The deadline of the frame just run. `rate` is virtual seconds a wall
  /// second, and never zero here (`--fast max` does not wait at all).
  [[nodiscard]] clock::time_point due(machine::ticks frame_ticks, double rate,
                                      clock::time_point now) noexcept;

 private:
  clock::time_point origin_;
  double rate_{0.0};
  std::uint64_t frames_{0};
};

/// Sleep until `deadline`, or not at all when it has passed.
void wait_until(frame_schedule::clock::time_point deadline);

}  // namespace amberfolio::sdl
