// SPDX-License-Identifier: AGPL-3.0-only
//
// What the program is doing that a person would want to be there for
// (#695): showing a line it will move on from by itself, or fighting.
//
// A host that runs virtual time faster than the wall while a key is held
// asks this, so that holding the key neither runs a player past a message
// nor carries them into a fight they meant to steer. What it does with the
// answer is the host's (`amberfolio/host/fast_forward.h`).
//
// **The fight** is the program's own mode, the byte the scene reads
// (machine/scene.h), and is known for every program this build recognizes,
// whatever seams are on.
//
// **The message** is `message-pause`'s: the seam knows which of the
// program's waits stand under a line and how long each is to last, and
// notes the moment it ends (seam_message_pause.cpp,
// seam_dark_queen_messages.cpp). With that seam off nothing says so, and a
// message passes at whatever pace the host is running at.
//
// It is **observation**: not machine state, not serialized, in no hash.

#pragma once

#include <cstdint>

namespace amberfolio::machine {

class machine;

enum class attention : std::uint8_t {
  /// Neither of the two below, or nothing known about the program.
  none,
  /// A line is being held up to be read, outside a fight.
  message,
  /// The program is in a fight. A line held up in one is part of it.
  fight,
};

/// The answer as of the last step boundary.
[[nodiscard]] attention attention_now(const machine& box) noexcept;

}  // namespace amberfolio::machine
