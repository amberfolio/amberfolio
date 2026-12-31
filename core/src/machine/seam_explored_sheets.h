// SPDX-License-Identifier: AGPL-3.0-only
//
// The explored overlay's points on an overland drawn a sheet at a time
// (seam_explored_sheets.cpp), for its definition (seam_explored.cpp) to
// list.

#pragma once

#include <array>

#include "amberfolio/machine/seam.h"

namespace amberfolio::machine::explored_sheets {

/// Gateway to the Savage Frontier.
extern const std::array<seam_point, 2> gateway_points;

}  // namespace amberfolio::machine::explored_sheets
