// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/host/fast_forward.h"

#include <algorithm>

namespace amberfolio::host {

void fast_forward::set_on(bool on) noexcept {
  on_ = on;
  if (!on) {
    running_ = false;
  }
}

void fast_forward::set_factor(unsigned factor) noexcept {
  factor_ = std::clamp(factor, minimum_factor, maximum_factor);
}

bool fast_forward::key(bool down, bool repeat) noexcept {
  if (down && !repeat) {
    key_ = on_ ? owner::host : owner::machine;
    running_ = on_ && !running_;
    fresh_ = running_;
    starts_ += running_ ? 1U : 0U;
    return on_;
  }
  // A repeat or a break whose make was seen goes where the make went. One
  // whose make was not is the option's while it is on, and changes nothing.
  const bool ours = key_ == owner::nobody ? on_ : key_ == owner::host;
  if (!down) {
    key_ = owner::nobody;
  }
  return ours;
}

void fast_forward::release() noexcept { key_ = owner::nobody; }

unsigned fast_forward::rate(const machine::machine& box) noexcept {
  return running_ ? rate(machine::attention_now(box)) : 1U;
}

unsigned fast_forward::rate(machine::attention now) noexcept {
  if (!running_) {
    return 1;
  }
  const bool fighting = now == machine::attention::fight;
  if (fighting && !fighting_ && !fresh_) {
    running_ = false;
    return 1;
  }
  fresh_ = false;
  fighting_ = fighting;
  return now == machine::attention::message ? 1U : factor_;
}

}  // namespace amberfolio::host
