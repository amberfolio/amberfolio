// SPDX-License-Identifier: AGPL-3.0-only
//
// The points The Dark Queen of Krynn's own handlers are run at, one table a
// seam, for the seams' definitions to list beside the other programs'
// (seam.h, `seam_program_points`).

#pragma once

#include <array>
#include <cstddef>

#include "amberfolio/machine/seam.h"

namespace amberfolio::machine::dark_queen {

/// seam_dark_queen_automap.cpp.
extern const std::array<seam_point, 5> automap_points;

/// seam_dark_queen_controls.cpp.
inline constexpr std::size_t controls_point_count = 18;
extern const std::array<seam_point, controls_point_count> controls_points;

/// seam_dark_queen_journal.cpp.
inline constexpr std::size_t journal_point_count = 12;
extern const std::array<seam_point, journal_point_count> journal_points;

/// seam_dark_queen_messages.cpp.
inline constexpr std::size_t message_pause_point_count = 12;
extern const std::array<seam_point, message_pause_point_count>
    message_pause_points;

/// seam_dark_queen_cheats.cpp.
extern const std::array<seam_point, 1> invulnerable_points;
extern const std::array<seam_point, 1> kill_all_points;
extern const std::array<seam_point, 1> wound_party_points;

/// seam_dark_queen_story.cpp.
extern const std::array<seam_point, 2> story_mode_points;

/// seam_dark_queen_question.cpp.
extern const std::array<seam_point, 2> code_wheel_points;

/// seam_dark_queen_font.cpp.
extern const std::array<seam_point, 1> sans_points;
extern const std::array<seam_point, 1> chisel_points;

}  // namespace amberfolio::machine::dark_queen
