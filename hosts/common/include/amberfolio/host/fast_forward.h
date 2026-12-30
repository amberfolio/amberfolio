// SPDX-License-Identifier: AGPL-3.0-only
//
// Fast-forward (#695): how fast a host runs virtual time against the wall
// clock, the key that starts and stops it, and when it stops by itself.
//
// Only the pace changes. The machine is stepped through the same ticks and
// is told nothing, so a run made with it going is the run it would have
// been, and its recording replays.
//
// **Toggled, not held**: a press starts it and the next one stops it, so
// that a long walk or a long fight needs no finger kept down. The repeats
// of a key still down and its break change nothing, and neither does losing
// the keyboard (`release()`): nobody asked for the pace to change. Switching
// the option off stops it. Because it goes on with nothing held, a host
// shows that it is going (`running()`).
//
// **The program never sees the key** while the option is on. While it is
// off the key is the machine's like any other. Which of the two a key
// belongs to is decided at its make and holds to its break, whatever is
// switched in between.
//
// **What stops it by itself** (`machine/attention.h`):
//   * a fight that starts stops it, so nobody is carried into one they
//     meant to steer. Started inside a fight it goes on for all of it;
//   * a line `message-pause` is holding up, outside a fight, stands for the
//     time it was set to: the pace is normal until it goes, and then it goes
//     on by itself.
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

  /// The host has lost the keyboard, and the break of a key still down with
  /// it. The pace stays as it is.
  void release() noexcept;

  /// Whether it is going. The pace can still be 1, for a held-up line.
  [[nodiscard]] bool running() const noexcept { return running_; }

  /// Asked once a slice, before it is run: the pace for it, 1 or the
  /// factor. The machine is asked what it is doing only while it is
  /// going.
  [[nodiscard]] unsigned rate(const machine::machine& box) noexcept;
  [[nodiscard]] unsigned rate(machine::attention now) noexcept;

  /// How many times it has been started.
  [[nodiscard]] std::uint32_t starts() const noexcept { return starts_; }

 private:
  enum class owner : std::uint8_t { nobody, host, machine };

  unsigned factor_{default_factor};
  std::uint32_t starts_{0};
  bool on_{false};
  owner key_{owner::nobody};
  bool running_{false};
  /// It has not been asked about since it started, and what it was last told.
  bool fresh_{false};
  bool fighting_{false};
};

}  // namespace amberfolio::host
