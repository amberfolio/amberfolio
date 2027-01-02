// SPDX-License-Identifier: AGPL-3.0-only
//
// Smaller drawings of a drawing, for the 3D view (street_view.h, #718).
//
// A small drawing is made once out of a large one and kept as colour
// numbers, so no colour is ever mixed: each small pixel takes one of the
// colours that are really there under it. Which one is settled by three
// wishes at once:
//
//   * be close to what is there, where what stands out against the run of
//     the drawing (a door's arch among upright planks, one straight line on
//     a plain wall) counts for more than its area;
//   * keep the tone of the neighbourhood right, looked at through two
//     blurs, a narrow and a wide one: this is what spreads a texture's
//     colours out instead of letting the commonest take everything;
//   * keep lines whole along the way they run, so that a wall of planks
//     loses some of its lines and never breaks one.
//
// Each wish is a number, and the drawing with the smallest sum is looked
// for by changing one pixel, or one whole line, at a time while that makes
// the sum smaller. It is a search of a small place from a good start: a few
// rounds, and a few milliseconds for the largest drawing.
//
// Tones are compared as the eye compares them, more or less: light raised
// to a power, and green worth more than red and red more than blue. Whether
// a pixel is there at all is a fourth number beside the three: an edge
// against nothing is a line too.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/platform.h"

namespace amberfolio::machine {

/// The sizes a wall is drawn at, each way: of the sizes it can be seen at,
/// the largest of these that is no larger is the one it is drawn from. 85,
/// 41, 27, 20, 16 and 13 are what a wall ahead measures while the party
/// stands still. Up to the program's own 56 `wall_levels` makes them; 224 is
/// the program's picture enlarged four times, and 85 is made from that.
inline constexpr std::array<unsigned, 14> wall_sizes{
    1, 2, 3, 4, 6, 8, 13, 16, 20, 27, 41, 56, 85, 224};
/// The place of 56 among them.
inline constexpr unsigned wall_size_own = 11;

/// The rows above a wall at a size: a seventh of it, as in the program's
/// picture, which has eight.
[[nodiscard]] constexpr unsigned wall_rows_above(unsigned size) noexcept {
  return (size + 6) / 7;
}

/// Where in a sheet of drawings (below) those of a width, or of a height,
/// begin. A height's first row is that of the wall; the rows above the wall
/// come before it.
[[nodiscard]] constexpr unsigned wall_sheet_left(unsigned first,
                                                 unsigned width) noexcept {
  unsigned sum = 0;
  for (unsigned i = first; i < width; ++i) {
    sum += wall_sizes[i];
  }
  return sum;
}
[[nodiscard]] constexpr unsigned wall_sheet_top(unsigned first,
                                                unsigned height) noexcept {
  unsigned sum = wall_rows_above(wall_sizes[height]);
  for (unsigned i = first; i < height; ++i) {
    sum += wall_sizes[i] + wall_rows_above(wall_sizes[i]);
  }
  return sum;
}

/// The drawings of one wall, every height by every width of the sizes from
/// `First` up to `End`: a row of them to a height, a column to a width.
template <unsigned First, unsigned End>
struct wall_sheet {
  static constexpr unsigned first = First;
  static constexpr unsigned stride = wall_sheet_left(First, End);
  static constexpr unsigned rows =
      wall_sheet_top(First, End - 1) + wall_sizes[End - 1];
  std::array<std::uint8_t, std::size_t{rows} * stride> pixels{};
};

/// A rectangle of colour numbers inside a larger one.
struct drawing_in {
  const std::uint8_t* pixels{};
  unsigned rows{};
  unsigned columns{};
  /// From one row to the next.
  unsigned stride{};
};
struct drawing_out {
  std::uint8_t* pixels{};
  unsigned rows{};
  unsigned columns{};
  unsigned stride{};
};

/// `from` twice as large each way, its edges followed rather than blown up
/// into blocks (EPX). `to` is exactly that size.
void enlarge_twice(const drawing_in& from, const drawing_out& to) noexcept;

/// `to`, no larger than `from` either way, with each pixel the colour that
/// covers most of what is under it; of two that cover the same, the lower
/// number.
void commonest_colors(const drawing_in& from, const drawing_out& to) noexcept;

/// Makes the small drawings. It is mostly the working room for one, so it
/// belongs where it is not on a stack.
class wall_levels {
 public:
  /// The largest drawing it takes, each way.
  static constexpr unsigned largest = 56;
  /// A pixel that is not there, in a large drawing and a small one.
  static constexpr std::uint8_t see_through = 0xFF;

  /// Draw `from` in `to`, which is no larger either way. Colour numbers of
  /// `from` past the sixteen are see-through.
  void make(const drawing_in& from, const std::array<rgb, planar_colors>& look,
            const drawing_out& to) noexcept;

 private:
  static constexpr std::size_t cells = std::size_t{largest} * largest;
  /// The sixteen colours and nothing at all.
  static constexpr unsigned inks = planar_colors + 1;
  /// Of the blurs over the large drawing, the widest's reach either way.
  static constexpr unsigned longest_reach = 16;

  /// A colour as a tone: red, green, blue, and whether it is there.
  using tone = std::array<double, 4>;
  using field = std::array<double, cells>;
  using tone_field = std::array<tone, cells>;

  /// Which pixels of the large drawing are under each of the small one's,
  /// one way, and how much of it each of them is.
  struct footing {
    std::array<std::uint8_t, largest> first{};
    std::array<std::uint8_t, largest> count{};
    std::array<std::uint8_t, largest> offset{};
    std::array<double, std::size_t{2} * largest> weight{};

    void lay(unsigned from, unsigned to) noexcept;
  };

  /// How much a change of tone at one place of a line is felt at another,
  /// through one of the two blurs and back.
  struct pull {
    std::array<double, cells> at{};
    unsigned reach{};

    void lay(unsigned length, double spread) noexcept;
    [[nodiscard]] double operator()(unsigned a, unsigned b) const noexcept {
      return at[(std::size_t{a} * largest) + b];
    }
  };
  /// One blur: what it is worth, and its pull along columns and rows.
  struct blur {
    double worth{};
    pull down{};
    pull across{};
  };

  /// A stretch of a line that is one thing in the drawing, to be one colour
  /// or to change as one.
  struct run {
    std::uint8_t line{};
    std::uint8_t first{};
    std::uint8_t end{};
    bool down{};
  };

  struct change {
    std::uint16_t cell{};
    std::uint8_t ink{};
  };

  void read_inks(const drawing_in& from,
                 const std::array<rgb, planar_colors>& look) noexcept;
  void find_grain() noexcept;
  void gather() noexcept;
  void restore_contrast() noexcept;
  void find_runs(bool down) noexcept;
  void begin() noexcept;
  void measure_tone() noexcept;
  bool settle_run(const run& which) noexcept;
  unsigned settle_pixels(unsigned round) noexcept;
  void feel(std::size_t cell, const tone& by) noexcept;

  void soften(const field& from, field& to, unsigned rows, unsigned columns,
              double spread_down, double spread_across) noexcept;

  /// The largest and the smallest tone within two pixels, apart.
  void find_swing() noexcept;

  /// How far from what is there this ink is, at this small pixel.
  [[nodiscard]] double distance(std::size_t cell, unsigned ink) const noexcept;
  [[nodiscard]] bool allowed(std::size_t cell, unsigned ink) const noexcept {
    return ((allowed_[cell] >> ink) & 1U) != 0;
  }

  // The large drawing: its size, which inks it has, and at each pixel the
  // ink, how far the drawing runs down and across there, how much that
  // pixel stands out, and whether it is on a lone straight line.
  unsigned rows_{};
  unsigned columns_{};
  unsigned ink_count_{};
  std::array<std::uint8_t, inks> ink_color_{};
  std::array<tone, inks> ink_tone_{};
  std::array<std::uint8_t, cells> ink_{};
  std::array<std::uint8_t, cells> straight_down_{};
  std::array<std::uint8_t, cells> straight_across_{};
  std::array<bool, cells> lone_down_{};
  std::array<bool, cells> lone_across_{};
  field changes_down_{};
  field changes_across_{};
  field runs_down_{};
  field runs_across_{};
  field stands_out_{};

  // The small drawing: the tone to keep and the tone to be close to, the
  // inks it may use, and the same facts as above for what is under it.
  unsigned tall_{};
  unsigned wide_{};
  footing under_rows_{};
  footing under_columns_{};
  tone_field keep_{};
  tone_field close_{};
  std::array<std::uint32_t, cells> allowed_{};
  field line_down_{};
  field line_across_{};
  field odd_{};
  field spread_{};

  // The search: the drawing as it stands, how wrong its tone is as the
  // neighbourhood feels it, and the runs.
  std::array<blur, 2> blurs_{};
  std::array<std::uint8_t, cells> now_{};
  std::array<bool, cells> free_{};
  tone_field wrong_{};
  tone_field room_{};
  std::array<run, std::size_t{2} * largest*(largest / 3)> runs_{};
  std::size_t run_count_{};
  std::array<change, cells> changes_{};

  // Along the run being settled: how far each ink is from what is there.
  std::array<std::array<double, largest>, inks> run_distance_{};

  // Working room for the contrast and for blurring.
  field swing_{};
  field lost_{};
  field part_{};
  field soft_{};
  field halfway_{};
  std::array<double, largest + (std::size_t{2} * longest_reach)> padded_{};
};

}  // namespace amberfolio::machine
