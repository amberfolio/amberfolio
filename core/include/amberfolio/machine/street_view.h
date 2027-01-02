// SPDX-License-Identifier: AGPL-3.0-only
//
// The 3D view, drawn by this build: one true perspective of a grid of
// squares whose sides may carry a wall, from any place and at any angle, in
// the program's own pictures of its walls and its own colours (#718).
//
// This is the drawing alone. What the walls, the colours and the party's
// place are is read out of the machine elsewhere (presentation.h) and
// handed over in a `street`; nothing here knows what a machine is, which is
// what lets every rule below be tested on a street a test made up.
//
//
// What a picture is made of
// -------------------------
//
// **One sample a pixel, every colour the program's own.** Nothing is
// blended, and no pixel is smaller than the screen's others. The eye stands
// a little behind the middle of the party's square (`eye_back`), at half a
// wall's height, and looks level; a wall is a square a square wide.
//
// **Small walls are drawn from small drawings.** A wall further off covers
// fewer pixels than its picture has, and picking some of them would shimmer
// as the party moves. So each wall has a ladder of smaller drawings of
// itself, made once out of its large one: `wall_levels` makes them, by
// choosing for each small pixel one of the colours really under it so that
// the area keeps its tone and a line in the drawing stays a whole line. The
// width and the height are picked apart, because a wall seen along its
// length is narrow and still tall. At the sizes a wall has while the party
// stands still there is a drawing of exactly that size.
//
// **A pixel keeps its colour while that colour is still there.** In a move
// each pixel looks up what the same spot of the same wall showed in the
// picture before, and keeps it if that colour is still within `hold` of a
// pixel of where it is now. That is most of what stops small detail from
// boiling; any further and lines are eaten. Over the last pictures of a
// move the hold is let go, so that it ends on the plain still picture.
//
// **Sight ends where it is told to.** `sight` is how much of each square
// is shown, none of it to all of it, and a square in between is shown
// through a fixed four-by-four pattern of pixels. Past the last square is
// the program's own sky and ground.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/wall_levels.h"

namespace amberfolio::machine {

/// The grid a street is on, squares a side: the program's sixteen squares a
/// side, and the four round them that can be in sight from its edge.
inline constexpr unsigned street_side = 24;
/// How many kinds of wall a side of a square can carry; 0 is none.
inline constexpr unsigned street_kinds = 16;

/// The program's large picture of a wall seen face on: 56 pixels by 56,
/// and the eight rows above it that something on the wall may reach into.
inline constexpr unsigned wall_art_side = 56;
inline constexpr unsigned wall_art_above = 8;
/// A pixel of it that is not there.
inline constexpr std::uint8_t wall_see_through = 0xFF;

struct wall_art {
  /// Row-major, the rows above first.
  std::array<std::uint8_t,
             std::size_t{wall_art_above + wall_art_side} * wall_art_side>
      pixels{};

  friend bool operator==(const wall_art&, const wall_art&) = default;
};

/// The program's own view is 88 pixels high, and its sky and ground are
/// whole rows of one colour each.
inline constexpr unsigned backdrop_rows = 88;

struct street {
  /// `sides[y][x]`: the kind of wall on the square's north, east, south and
  /// west side.
  std::array<std::array<std::array<std::uint8_t, 4>, street_side>, street_side>
      sides{};
  std::array<wall_art, street_kinds> walls{};
  std::array<std::uint8_t, backdrop_rows> backdrop{};
  /// What the sixteen colour numbers look like: which colours are close to
  /// one another is a question about these.
  std::array<rgb, planar_colors> colors{};

  friend bool operator==(const street&, const street&) = default;
};

/// How much of each square is shown, 0 to 1, with a square's margin round
/// the grid: `[y + 1][x + 1]`.
using street_sight =
    std::array<std::array<float, street_side + 2>, street_side + 2>;

/// Where the eye is, in squares from the grid's north-west corner, x east
/// and y south, and which way it looks: radians, 0 north, growing eastward.
struct street_eye {
  double x{};
  double y{};
  double angle{};
};

/// How far behind the middle of its square the party's eye stands.
inline constexpr double street_eye_back = 1800.0 / 4096.0;
/// A wall one square in front of the eye is this many pixels wide.
inline constexpr unsigned street_focal = 80;
/// The view is this high, and as wide as either of these.
inline constexpr unsigned street_view_height = 120;
inline constexpr unsigned street_view_narrow = 120;
inline constexpr unsigned street_view_wide = 224;
/// How far from its place a colour may have gone and still be held, in
/// pixels.
inline constexpr double street_hold = 0.3;

/// The eye of a party standing on a square, facing 0, 2, 4 or 6 as the
/// program numbers them.
[[nodiscard]] street_eye street_eye_at(unsigned x, unsigned y,
                                       unsigned facing) noexcept;

/// The squares in sight of a party at (x, y): those fewer than `ahead`
/// squares from its own each way, wherever it faces, so that turning shows
/// and hides nothing.
[[nodiscard]] street_sight street_sight_at(unsigned x, unsigned y,
                                           unsigned ahead) noexcept;

/// `t` of the way from one to the other.
[[nodiscard]] street_sight street_sight_between(const street_sight& from,
                                                const street_sight& to,
                                                double t) noexcept;

/// Draws streets. Large (the small drawings, and the picture before): one
/// to a host's picture, on the heap with it.
class street_painter {
 public:
  /// Draw from `place` from now on. The small drawings of a wall whose
  /// picture and colours have not changed are kept.
  void set_street(const street& place) noexcept;

  /// Make small drawings nobody has asked for yet, so that a move does not
  /// wait for them: at most about `pixels` pixels of them, the ones a party
  /// standing still sees and the near ones first. A very small drawing
  /// counts for more than its pixels, as it is more work than they are; with
  /// anything allowed at all, at least one is made. False when there are
  /// none left to make: then `draw` makes none, whatever it is asked for.
  bool prepare(std::size_t pixels) noexcept;

  /// Draw the street seen from `eye` into `out`, `width` (one of the two)
  /// by `street_view_height` colour numbers, row-major.
  ///
  /// `hold` is how far a colour is held, in pixels; 0 draws a picture on
  /// its own, and so does the first picture after `forget()`, a
  /// `set_street()` that changed anything, or another `width`.
  void draw(const street_eye& eye, const street_sight& sight, unsigned width,
            double hold, std::span<std::uint8_t> out) noexcept;

  /// The picture before is not one this next picture follows from.
  void forget() noexcept { follows_ = false; }

  /// How many small drawings it has made, ever.
  [[nodiscard]] std::size_t drawings_made() const noexcept { return made_; }

 private:
  // -- the small drawings ------------------------------------------------

  struct drawings {
    wall_sheet<0, wall_size_own + 1> small{};
    wall_sheet<wall_size_own + 1, wall_sizes.size()> large{};
    /// By height and width.
    std::array<std::array<bool, wall_sizes.size()>, wall_sizes.size()> made{};
  };
  /// One drawing: its first pixel, the rows above it lying before that.
  struct drawing {
    std::uint8_t* pixels{};
    unsigned stride{};
  };

  /// The drawing of a wall for a height and a width (their places among
  /// `wall_sizes`), which is made if it is not there. A wall taller than the
  /// program's picture and no wider has none of its own: it is drawn from
  /// the one 56 high.
  [[nodiscard]] drawing drawing_of(unsigned kind, unsigned height,
                                   unsigned width) noexcept;
  void make(unsigned kind, unsigned height, unsigned width) noexcept;
  /// Where in the sheets a drawing is.
  [[nodiscard]] drawing find(unsigned kind, unsigned height,
                             unsigned width) noexcept;

  std::array<drawings, street_kinds> drawings_{};
  wall_levels levels_{};
  std::array<std::uint8_t, std::size_t{2} * wall_art_side * 2 * wall_art_side>
      halfway_{};
  std::size_t made_{};

  // -- the street --------------------------------------------------------

  street place_{};
  /// Whether a side of some square carries it, and whether nothing can be
  /// seen through it.
  std::array<bool, street_kinds> used_{};
  std::array<bool, street_kinds> solid_{};

  // -- the pictures ------------------------------------------------------

  /// A picture as it is kept for the next one: column by column, with how
  /// far away what each pixel shows is, and where it was seen from.
  struct picture {
    std::array<std::uint8_t, std::size_t{street_view_wide} * street_view_height>
        colors{};
    std::array<float, std::size_t{street_view_wide} * street_view_height>
        away{};
    street_eye eye{};
    double ahead_x{};
    double ahead_y{};
  };
  /// A wall on one column of the picture.
  struct hit {
    /// How far ahead, and where along the wall, 0 to 1.
    double away{};
    double along{};
    /// Pixels to a wall's width here.
    double across{};
    float shown{};
    std::uint8_t kind{};
  };
  using hits = std::array<hit, std::size_t{2} * street_side>;

  [[nodiscard]] std::size_t look(const street_eye& eye, double toward_x,
                                 double toward_y, const street_sight& sight,
                                 hits& out) const noexcept;
  /// Draw a wall on one column. `was_x`, `was_y` is where it is from the
  /// eye of the picture before, if there is one to hold colours from.
  void paint(const hit& wall, double was_x, double was_y, unsigned column,
             const picture* before, double hold, picture& now) noexcept;

  std::array<picture, 2> pictures_{};
  unsigned latest_{};
  unsigned width_{};
  bool follows_{false};
};

}  // namespace amberfolio::machine
