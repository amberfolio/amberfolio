// SPDX-License-Identifier: AGPL-3.0-only

#include "pacing.h"

#include <chrono>
#include <cstdint>
#include <thread>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/pit.h"

namespace amberfolio::sdl {

[[nodiscard]] machine::ticks slice_end(const machine::machine& box,
                                       machine::ticks frame_ticks,
                                       std::uint64_t step_budget,
                                       machine::ticks tick_budget,
                                       machine::ticks next_event) {
  machine::ticks target = box.time() + frame_ticks;

  if (tick_budget != 0 && tick_budget < target) {
    target = tick_budget;
  }

  if (next_event < target) {
    target = next_event;
  }

  if (step_budget != 0 && box.steps() < step_budget) {
    // Saturating, so a budget too big for the clock leaves the frame
    // boundary alone — which is right, because a run cannot reach it.
    const machine::ticks by_steps =
        box.time_after_steps(step_budget - box.steps());
    if (by_steps < target) {
      target = by_steps;
    }
  }

  return target;
}

void run_slice(machine::machine& box, machine::ticks frame_ticks,
               std::uint64_t step_budget, machine::ticks tick_budget,
               machine::ticks next_event) {
  box.run(slice_end(box, frame_ticks, step_budget, tick_budget, next_event));
  while (!box.stopped() && box.steps() < step_budget &&
         box.time_after_steps(step_budget - box.steps()) <= box.time()) {
    box.step();
  }
}

frame_schedule::clock::time_point frame_schedule::due(
    machine::ticks frame_ticks, double rate, clock::time_point now) noexcept {
  if (rate != rate_) {
    if (rate_ != 0.0) {
      origin_ = now;
    }
    rate_ = rate;
    frames_ = 0;
  }
  ++frames_;
  // The rate divides the budget and nothing else. The machine has already
  // been run to the same tick it would have been run to anyway; all that
  // changes is how long this thread waits before going round again, which
  // is the one place wall time is allowed to appear at all.
  const auto frame_budget = std::chrono::duration<double>(
      static_cast<double>(frame_ticks) / machine::pit_input_hz / rate);
  return origin_ + std::chrono::duration_cast<clock::duration>(
                       frame_budget * static_cast<double>(frames_));
}

void wait_until(frame_schedule::clock::time_point deadline) {
  // Never a negative wait: a host that fell behind simply does not sleep.
  // It does not then run the machine faster to compensate.
  const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
      deadline - frame_schedule::clock::now());
  if (left.count() > 0) {
    std::this_thread::sleep_for(left);
  }
}

}  // namespace amberfolio::sdl
