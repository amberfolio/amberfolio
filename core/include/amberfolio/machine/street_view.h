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
// **As fine as the window it is shown in.** The rest of the picture is made
// of the program's pixels, each a block of the window's. A wall drawn on
// that grid can only move by whole blocks, and its lines crawl as it does;
// so this is drawn at the window's own pixels, whatever their number. The
// eye stands a little behind the middle of the party's square (`eye_back`),
// at half a wall's height, and looks level; a wall is a square a square
// wide.
//
// **A pixel is what it covers.** Each pixel of a wall's picture is a hard
// block of one of the program's colours, and a pixel of the window shows
// the blocks that are really under it, each by how much of it: all of one
// colour but where an edge runs through it. Nothing is ever taken from
// further away, as a filter that smooths a picture would, so this is as
// sharp as the window is, and still no line jumps. Where a wall is so far
// off or so nearly edge on that several blocks fall into one pixel, they are
// all in it, and it cannot shimmer.
//
// Up and down that is exact, since walls stand upright. Across it is exact
// along a wall, and where one wall ends and another begins the pixel is
// halved until the edge is found to a sixteenth of it.
//
// **Colours are mixed as light is**, not as the numbers they are stored as,
// which would make every edge between a light and a dark colour too dark.
//
// The ground is the same the other way about: down a column it is exact,
// and across one it is two lines of sight, which is enough for a picture
// that lies flat. Where many blocks of it are in a pixel their colours are
// taken four, sixteen or sixty-four at a time.
//
// **Sight ends where it is told to.** `sight` is how much of each square
// is shown, none of it to all of it. Past the last square is the program's
// own sky and ground (street_backdrop.h).

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/street_backdrop.h"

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

struct wall_art {
  /// Row-major, the rows above first, and `wall_see_through` where there is
  /// nothing.
  std::array<street_color,
             std::size_t{wall_art_above + wall_art_side} * wall_art_side>
      pixels{};

  friend bool operator==(const wall_art&, const wall_art&) = default;
};

struct street {
  /// `sides[y][x]`: the kind of wall on the square's north, east, south and
  /// west side.
  std::array<std::array<std::array<std::uint8_t, 4>, street_side>, street_side>
      sides{};
  std::array<wall_art, street_kinds> walls{};
  street_backdrop backdrop{};
  /// What the colour numbers look like: which colours are close to one
  /// another is a question about these.
  std::array<rgb, palette_entries> colors{};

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
/// Sizes are in the program's pixels here and below, as if it were drawn on
/// the grid of the rest of the picture: how many of the window's each of
/// them is comes with each drawing (`street_target`).
///
/// A wall one square in front of the eye is this many pixels wide.
inline constexpr unsigned street_focal = 80;
/// The view is this high, and as wide as the first of these, the second, or
/// anything between them.
inline constexpr unsigned street_view_height = 120;
inline constexpr unsigned street_view_narrow = 120;
inline constexpr unsigned street_view_wide = 224;

/// Somebody standing in the street, as the program drew them: this many
/// pixels a side, shown over the whole height of the view, in the middle.
inline constexpr unsigned street_figure_side = 88;

/// A pixel of a drawing: red, green, blue and 255, a byte each and in that
/// order in memory, whatever the machine.
using fine_pixel = std::uint32_t;

/// What a street is drawn into: `columns` by `rows` of the window's pixels,
/// row-major, for a view `across` of the program's pixels wide.
struct street_target {
  unsigned across{};
  unsigned columns{};
  unsigned rows{};
  std::span<fine_pixel> pixels;
};
/// No view is drawn taller than this: a picture 4320 pixels high has one.
inline constexpr unsigned street_most_rows = 2592;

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

/// A colour number's place among light: red, green and blue, 0 to 1, as
/// much of it as there is of whatever it is the colour of; and how much that
/// is.
struct light {
  float red{};
  float green{};
  float blue{};
  float there{};
};

[[nodiscard]] light light_of(rgb color) noexcept;
/// And back, for something wholly there.
[[nodiscard]] fine_pixel pixel_of(const light& of) noexcept;

/// Draws streets. Large: one to a host's picture, on the heap with it.
/// What it draws depends on what it is given and on nothing it drew before.
class street_painter {
 public:
  street_painter() noexcept;

  /// Draw from `place` from now on.
  void set_street(const street& place) noexcept;

  /// Draw the street seen from `eye`. `figure`, when it is not empty, is
  /// `street_figure_side` squared colour numbers, row-major, and
  /// `wall_see_through` where nobody stands. Nothing is drawn into a target
  /// with too few pixels, or taller than `street_most_rows`.
  void draw(const street_eye& eye, const street_sight& sight,
            std::span<const street_color> figure,
            const street_target& to) noexcept;

 private:
  /// A wall on one line of sight.
  struct hit {
    /// One over how far ahead it is, and where along it, 0 to 1.
    double near{};
    double along{};
    float shown{};
    std::uint8_t kind{};
    /// Which side of which square.
    std::uint16_t side{};
  };
  /// What a line of sight meets, near to far, as far as the first wall that
  /// hides the rest.
  struct line {
    std::array<hit, std::size_t{2} * street_side> walls{};
    std::size_t count{};
  };
  /// Everything that is the same for a whole picture.
  struct view {
    street_eye eye{};
    const street_sight* sight{};
    double ahead_x{};
    double ahead_y{};
    /// The window's columns to a square's width one square ahead, and its
    /// rows to a wall's height there.
    double wide{};
    double tall{};
    double middle_column{};
    double middle_row{};
    unsigned rows{};
  };

  /// Rows, from one and as far as another.
  struct extent {
    unsigned first{};
    unsigned last{};
  };

  [[nodiscard]] line look(const view& from, double column) const noexcept;
  /// Draw what there is between two lines of sight, no more than a column
  /// apart, into these rows of `to`, which are all there is a wall in: what
  /// they agree on in one go, and the rest halved.
  void fill(const view& from, const line& left, const line& right,
            double left_column, double right_column, unsigned halvings,
            const extent& in, std::span<light> to) noexcept;
  void put_walls(const view& from, const line& left, const line& right,
                 std::span<light> to) noexcept;
  /// Whether two lines of sight meet the same walls, and whether one of
  /// those runs steeply from the one to the other.
  struct likeness {
    bool same{};
    bool steep{};
  };
  [[nodiscard]] static likeness compare(const view& from, const line& left,
                                        const line& right) noexcept;

  /// Ground or ceiling, one square of it: as it is, and the mean of every
  /// four of its blocks, of every four of those, and so on, as `counts_`
  /// has colors.
  struct plane {
    static constexpr unsigned levels = 4;
    static constexpr std::size_t means =
        std::size_t{44} * 44 + std::size_t{22} * 22 + std::size_t{11} * 11;
    static_assert(paving_side == 88);
    paving blocks{};
    std::array<std::uint64_t, means> coarse{};
    std::uint64_t all{};
  };
  void set_backdrop() noexcept;
  void set_plane(bool ceiling, plane& out) noexcept;
  /// Find what there is at a column where no wall is, as far as a wall that
  /// is this near (`hit::near`) leaves it to be seen.
  void open_up(const view& from, unsigned column, double behind) noexcept;
  /// Add to `edges_` what changes along one line of sight over a plane, as
  /// far as so many rows from the middle; or in the sky down to a row; or
  /// at one edge, `much` of it.
  void lay_plane(const view& from, double column, const plane& of, bool above,
                 double until) noexcept;
  void lay_sky_to(const view& from, unsigned column, double foot) noexcept;
  void add_edge(double at, std::uint64_t change, unsigned much) noexcept;
  /// Make these rows of `open_` what was found.
  void read_open(const extent& in) noexcept;

  street place_{};
  /// The colours and, past them, nothing at all.
  std::array<light, palette_entries + 1> lights_{};
  /// The same in whole numbers, all three in one word.
  std::array<std::uint64_t, palette_entries> counts_{};
  /// Each wall's picture column by column, as places in `lights_`.
  static constexpr std::size_t wall_art_rows =
      std::size_t{wall_art_above} + wall_art_side;
  std::array<std::array<street_color, wall_art_rows * wall_art_side>,
             street_kinds>
      upright_{};
  /// Whether nothing can be seen through a wall.
  std::array<bool, street_kinds> solid_{};

  /// What the backdrop is, above the horizon and below it: lines from side
  /// to side, or the other things it can be.
  enum class backing : std::uint8_t { lines, sky, plane };
  backing above_{backing::lines};
  backing below_{backing::lines};
  plane ground_{};
  plane ceiling_{};
  std::array<street_color, sky_pixels> sky_{};
  /// The rows that are the horizon, from one and as far as the other.
  unsigned horizon_top_{backdrop_horizon};
  unsigned horizon_foot_{backdrop_horizon};

  /// One column of the picture: where no wall is, as it is put together,
  /// and a part of it.
  /// How each row where no wall is differs from the one above it, and what
  /// that comes to.
  std::array<std::uint64_t, street_most_rows + 2> edges_{};
  std::array<std::uint64_t, street_most_rows> open_counts_{};
  std::array<fine_pixel, street_most_rows> open_pixels_{};
  std::array<light, street_most_rows> open_{};
  std::array<light, street_most_rows> column_{};
  std::array<light, street_most_rows> part_{};
  /// Columns are drawn a few at a time and then laid down together, which
  /// is how memory likes it.
  static constexpr unsigned abreast = 16;
  std::array<fine_pixel, std::size_t{abreast} * street_most_rows> strip_{};
};

}  // namespace amberfolio::machine
