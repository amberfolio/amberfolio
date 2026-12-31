// SPDX-License-Identifier: AGPL-3.0-only
//
// The Candle Tithe's interception points, one table for each switch that
// works on it. Each is the `programs` half of a seam the other programs
// have too (seam.h): the switch, its id and its trigger are there, in
// `seam_automap.cpp`, `seam_journal.cpp`, `seam_font.cpp` and
// `seam_message_pause.cpp`.

#pragma once

#include <array>

#include "amberfolio/machine/seam.h"

namespace amberfolio::machine::tithe {

extern const std::array<seam_point, 4> automap_points;
extern const std::array<seam_point, 5> journal_points;
extern const std::array<seam_point, 2> sans_points;
extern const std::array<seam_point, 2> chisel_points;
extern const std::array<seam_point, 1> message_pause_points;

}  // namespace amberfolio::machine::tithe
