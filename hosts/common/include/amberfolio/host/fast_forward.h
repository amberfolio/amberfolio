// SPDX-License-Identifier: AGPL-3.0-only
//
// Fast-forward (#695): how fast a host runs virtual time against the wall
// clock while a key is held, and when it lets go by itself.
//
// Only the pace changes. The machine is stepped through the same ticks and
// is told nothing, so a run made with the key held is the run it would have
// been, and its recording replays.
//
// **Held, not toggled**, and a key can not be left stuck down: the pace is
// normal again on the break, when the host loses the keyboard (`release()`,
// beside `held_keys::release_all()`), and when the option is switched off.
// After any of those only a fresh press starts it again; the repeats of a
// key that never came up do not.
//
// **The program never sees the key** while the option is on. While it is
// off the key is the machine's like any other. Which of the two a key
// belongs to is decided at its make and holds to its break, whatever is
// switched in between.
//
// **What stops it by itself** (`machine/attention.h`):
//   * a fight that starts while the key is held ends the hold, so nobody is
//     carried into one they meant to steer. Pressed inside a fight it holds
//     for all of it;
//   * a line `message-pause` is holding up, outside a fight, stands for the
//     time it was set to: the pace is normal until it goes, and the hold
//     goes on after it.
//
// Both hosts keep this bookkeeping; the page keeps its twin in JS
// (`FastForward` in host.mjs), for the reason `held_keys.h` gives.

#pragma once

#include <cstdint>

#include "amberfolio/machine/attention.h"
#include "amberfolio/machine/machine.h"

namespace amberfolio::host {

class fast_forward {
 public:
  /// Times the wall clock. The most is what a page can keep: it runs at
  /// most a tenth of a second of virtual time a frame, and at sixty frames
  /// a second that is six.
  static constexpr unsigned minimum_factor = 2;
  static constexpr unsigned maximum_factor = 6;
  static constexpr unsigned default_factor = 4;

  /// Off by default.
  void set_on(bool on) noexcept;
  [[nodiscard]] bool on() const noexcept { return on_; }

  /// A factor outside the bounds is brought to the nearer one.
  void set_factor(unsigned factor) noexcept;
  [[nodiscard]] unsigned factor() const noexcept { return factor_; }

  /// The key went down, came up, or repeated. True when it is this option's
  /// and the machine is not to have it.
  [[nodiscard]] bool key(bool down, bool repeat) noexcept;

  /// The host has lost the keyboard.
  void release() noexcept;

  /// Asked once a slice, before it is run: the pace for it, 1 or the
  /// factor. The machine is asked what it is doing only while the key is
  /// held.
  [[nodiscard]] unsigned rate(const machine::machine& box) noexcept;
  [[nodiscard]] unsigned rate(machine::attention now) noexcept;

  /// How many times it has been held.
  [[nodiscard]] std::uint32_t holds() const noexcept { return holds_; }

 private:
  enum class owner : std::uint8_t { nobody, host, machine };

  unsigned factor_{default_factor};
  std::uint32_t holds_{0};
  bool on_{false};
  owner key_{owner::nobody};
  bool held_{false};
  /// The hold has not been asked about yet, and what it was last told.
  bool fresh_{false};
  bool fighting_{false};
};

}  // namespace amberfolio::host
