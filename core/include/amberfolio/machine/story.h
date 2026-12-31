// SPDX-License-Identifier: AGPL-3.0-only
//
// Whether the party in the machine plays in story mode (seam_story_mode.cpp).
//
// The seam puts the choice inside the game: a question when a new party
// sets out, and a word on camp's Alter bar for changing one's mind. What a
// player chose is here. It is observation on the terms of `automap()` and
// `journal()` (machine.h): no part of the machine, dropped by a reset, made
// again by a replay from the same keys. The seam is its one writer, but for
// a host that keeps sidecars, which gives back what was chosen for a slot
// when it is loaded (host::slot_store).
//
// **The regular game is the default**, for a new party and for a slot with
// no sidecar beside it.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace amberfolio::machine {

/// The sidecar, `AFMODE<S>.DAT`:
///
///     0   3   "AFS"
///     3   1   the version
///     4   1   one in story mode, zero in the regular game
inline constexpr std::array<char, 3> story_sidecar_magic{'A', 'F', 'S'};
inline constexpr std::uint8_t story_sidecar_version = 1;
inline constexpr std::size_t story_sidecar_bytes = 5;

class story_state {
 public:
  /// Whether a fight is a story's: half the damage taken, twice it dealt.
  [[nodiscard]] bool on() const noexcept { return on_; }
  void set_on(bool on) noexcept { on_ = on; }

  void clear() noexcept { *this = {}; }

  /// The sidecar's bytes, and a state read back out of them: false, and
  /// nothing changed, for a file that is not one.
  [[nodiscard]] std::array<std::uint8_t, story_sidecar_bytes> sidecar()
      const noexcept;
  [[nodiscard]] bool read_sidecar(std::span<const std::uint8_t> in) noexcept;

 private:
  bool on_{false};
};

}  // namespace amberfolio::machine
