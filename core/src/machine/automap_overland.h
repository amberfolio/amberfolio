// SPDX-License-Identifier: AGPL-3.0-only
//
// What the two map seams share: the overland recorder (M5-E5b, #254) and
// the reading of the menu bar that says whose screen this is (M5-E2d).
// Both belong to the explored overlay (#179) and the automap (#173)
// equally, and neither is either seam's to own.
//
// **Why it is here and not in `automap.cpp`.** That file reads nothing
// from the machine on purpose — the seam does the reading and hands the
// answers over, which is what lets the store be tested against nothing at
// all and what makes "the store is wrong" and "the facts are wrong"
// different failures. This does read the machine, so it sits beside the
// seams that do, in `src/` where `seam_builtin.h` is: a translation unit
// of its own, included by both of them.
//
// **Why one function and not two.** A player with only the automap on
// keeps their overland trail; a player with only the explored overlay on
// keeps it too; with both on the trail is recorded once, because setting
// a bit twice is idempotent and the second call finds nothing to change
// and fires no callout. The automap seam **draws** nothing here — its
// panel stays gated on the interior screen — and only its recording
// widens.
//
// The facts this reads are `docs/explored-overlay.md` §2, each with the
// second route that agreed. The ones the automap and the scene read too
// are the profile's (program_profile.h); the rest are this file's own.

#pragma once

#include <cstdint>

#include "amberfolio/machine/automap.h"

namespace amberfolio::machine {

class machine;
class seam_context;

/// Has the party stood within `explored_reveal_radius` of this cell of an
/// overland map?
///
/// **The dilation, computed rather than stored**: the record holds the
/// cells the party walked and nothing else, so a radius that changes
/// tomorrow changes what a player sees of the map they already have
/// rather than what they have to walk again (`automap.h`). The
/// neighbourhood is clipped to the map, because a cell off the map is a
/// cell nobody stood on.
[[nodiscard]] bool walked_near(const automap_record& map, int column,
                               int row) noexcept;

/// Is this cell under the explored overlay's fog? `column` and `row` are
/// cells of the map's own area, and may be off it: the window overhangs
/// into the neighbouring bands, whose cells this record knows nothing of,
/// so they are covered like any other the party has not been near.
[[nodiscard]] bool overland_fogged(const automap_record& map, int column,
                                   int row) noexcept;

/// The colour the fog is drawn in, and which pixels of a fogged cell it
/// covers: one in two, a checker by the screen's own rows and columns. Why
/// it is these is seam_explored.cpp's.
inline constexpr std::uint8_t overland_fog_colour = 0;
[[nodiscard]] constexpr bool overland_fog_covers(unsigned x,
                                                 unsigned y) noexcept {
  return ((x + y) & 1U) == 0;
}

/// Do the view kind and the disk and area numbers name one wilderness
/// area? Crossing a band edge they do not, for a moment.
[[nodiscard]] bool overland_area_settled(std::uint8_t view_kind,
                                         std::uint8_t disk,
                                         std::uint8_t area) noexcept;

/// What one look at the overland found. `on_screen` false means the
/// program is not showing the travel view and nothing was touched;
/// `settled` false means it is, but the party's position is not to be
/// believed yet (`automap_state::observe`).
struct overland_look {
  bool on_screen{false};
  bool settled{false};
  /// The view kind, 2..4, one per wilderness area. Only meaningful when
  /// `on_screen`.
  std::uint8_t view_kind{};
  std::uint8_t disk{};
  std::uint8_t area{};
  /// The party's cell: column 0..15, row 0..35.
  std::uint8_t x{};
  std::uint8_t y{};
};

/// Look at the overland, record where the party is standing, and tell a
/// host when that changed something.
///
/// `ds` is the program's data segment, already checked by the caller
/// against the one derived from `image_base()` — this does not re-derive
/// it, because the seam that called it has already refused if DS is not
/// where the facts say.
///
/// It reveals the party's own cell and no other. The *program* shows all
/// twenty-five cells of the window whatever the party has done, so
/// "explored" here can only mean *walked*, and this records exactly that
/// and nothing derived from it. How far a party is taken to see around a
/// cell it stood on is the overlay's own knob (`explored_reveal_radius`,
/// `automap.h`), applied when the window is drawn — so a change to it
/// costs nobody the map they walked (`docs/explored-overlay.md` §5). The
/// knob is zero as this ships, which makes the reveal and the record the
/// same set of cells; that is a setting and not an invariant, and this
/// function would record exactly what it records at any other value.
overland_look observe_overland(machine& box, seam_context& ctx,
                               std::uint16_t ds);

/// Note which bar the program is putting up, from the frame of the one
/// routine every menu in the game goes up through (M5-E2d).
///
/// The adventuring screen hands that routine one of two strings it keeps
/// in its data segment; a vendor's yes/no, a script's menu, a shop and
/// the camp bar all hand it a copy built on the stack. So a far pointer
/// into the data segment at one of two known offsets is the party's own
/// command bar and nothing else in the program is, and both map seams
/// know whose screen they are on from one comparison.
///
/// The answer goes into `automap_state::at_command_bar()`, which is
/// presentation state and not machine state (`automap.h`). Either seam
/// alone keeps it current; both together write it twice with the same
/// answer, which is why this is one reader rather than two.
///
/// Or the call is one of the adventuring loop's own two, by the far return
/// address on the stack: `modern-controls`' move mode hands those calls a
/// copy of the bar it makes on the stack (#479), so there the call site is
/// what still says whose bar it is.
///
/// `ds` is the program's data segment, already checked by the caller.
void note_command_bar(machine& box, const seam_context& ctx, std::uint16_t ds);

}  // namespace amberfolio::machine
