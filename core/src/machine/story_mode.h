// SPDX-License-Identifier: AGPL-3.0-only
//
// What the story-mode seam does to a blow, for the two files that find one
// (seam_story_mode.cpp, seam_dark_queen_story.cpp).

#pragma once

#include <algorithm>
#include <cstdint>
#include <string_view>

namespace amberfolio::machine {

inline constexpr std::string_view story_mode_id = "story-mode";

/// The byte of a record that says whose orders a figure takes, the same
/// values in all seven programs: under 0x80 is a player's character, and
/// 0xB3 is one a spell has turned on its friends for now. Anything else is
/// a monster or a companion.
inline constexpr std::uint8_t control_not_a_players = 0x80;
inline constexpr std::uint8_t control_players_turned = 0xB3;

/// Whether a figure takes a party's damage: it fights on the party's side,
/// or it is a player's character whichever side it fights on. A charmed
/// member is on the enemy's until the charm ends.
[[nodiscard]] constexpr bool story_spares(bool on_the_partys_side,
                                          std::uint8_t control) noexcept {
  return on_the_partys_side || control < control_not_a_players ||
         control == control_players_turned;
}

/// The most a doubled blow comes to. Most of the programs keep a blow in a
/// byte, and all of them a figure's hit points, so this fells anything.
inline constexpr std::uint16_t story_most_damage = 0xFF;

/// The points a blow of `points` takes: half, rounded up, off a figure that
/// is spared, so that a hit is never nothing, and twice off any other.
/// Nothing, or less than nothing, is left as it is.
[[nodiscard]] constexpr std::uint16_t story_damage(std::uint16_t points,
                                                   bool spared) noexcept {
  constexpr std::uint16_t negative = 0x8000;
  if (points == 0 || points >= negative) {
    return points;
  }
  if (spared) {
    return static_cast<std::uint16_t>((points + 1U) / 2U);
  }
  const auto doubled = static_cast<std::uint16_t>(points * 2U);
  return std::max(points, std::min(doubled, story_most_damage));
}

}  // namespace amberfolio::machine
