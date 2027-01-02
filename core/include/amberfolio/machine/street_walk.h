// SPDX-License-Identifier: AGPL-3.0-only
//
// How the party is taken from one place to the next on the picture, and
// what the program's window shows meanwhile (#718).
//
// The program knows two things about a party in a street: the square it is
// on, and which of four ways it looks. It changes one of them in one go and
// then draws the whole view again, which takes it anything from a few
// hundredths of a second to a second and a half. `street_walk` is the way
// between: a step is walked and a turn is turned, from the moment the
// program's numbers change.
//
// `street_window` answers the other question, whether there is a street to
// show at all. The same window shows the camp, a shop's keeper, a figure
// standing in the street and a picture drawn over it, and what it shows is
// read off its own pixels: the view the program's numbers describe is drawn
// the program's own way and compared. A window that has all of it is a
// street. A window that has all but a patch in the middle is a street with
// somebody standing in it.
//
// Neither reads the machine. What they are told comes from
// `street_reader.h`.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/street_view.h"

namespace amberfolio::machine {

/// Where a party stands, on a street's grid: facing 0, 2, 4 or 6 for
/// north, east, south and west.
struct street_place {
  std::uint8_t x{};
  std::uint8_t y{};
  std::uint8_t facing{};

  friend bool operator==(const street_place&, const street_place&) = default;
};

/// How long a step and a quarter turn take, in seconds.
inline constexpr double street_step_time = 44.0 / 120.0;
inline constexpr double street_turn_time = 34.0 / 120.0;
/// How many squares are in sight each way, the party's own among them: the
/// program's three, and two more.
inline constexpr unsigned street_ahead = 5;

class street_walk {
 public:
  /// Be there, at once.
  void stand(const street_place& at) noexcept;

  /// Go there from wherever the last `go` or `stand` led. False, and
  /// nothing done, when it is not a turn and a square's step at most: a
  /// party that far away did not walk.
  bool go(const street_place& to) noexcept;

  /// Time passes. A party with more than one move to catch up on goes
  /// faster, so that the picture is never more than a move or so behind a
  /// key that is held down.
  void pass(double seconds) noexcept;

  [[nodiscard]] bool moving() const noexcept { return count_ != 0; }
  /// Where it is going, or is.
  [[nodiscard]] const street_place& there() const noexcept { return there_; }

  [[nodiscard]] street_eye eye() const noexcept;
  [[nodiscard]] street_sight sight() const noexcept;
  /// How far the painter may hold a colour just now: let go over the last
  /// tenth of a second, so that what is left is the plain still picture.
  [[nodiscard]] double hold() const noexcept;

 private:
  /// One quarter turn, or one square.
  struct move {
    street_place from{};
    street_place to{};
    bool turn{false};
    /// 1 to the right, -1 to the left.
    int way{0};
  };
  static constexpr std::size_t most_moves = 8;

  [[nodiscard]] double length_of(const move& m) const noexcept;
  [[nodiscard]] double along() const noexcept;

  std::array<move, most_moves> moves_{};
  std::size_t count_{0};
  /// How much of the first move is behind it, 0 to 1.
  double done_{0};
  /// How fast a turn begins and ends, of its own average: 0 from and to a
  /// standstill, 1 where another turn goes before or after.
  double begins_{0};
  double ends_{0};
  street_place there_{};
};

/// The window the program keeps for its view: 88 pixels by 88.
inline constexpr unsigned street_window_side = 88;
inline constexpr std::size_t street_window_pixels =
    std::size_t{street_window_side} * street_window_side;

class street_window {
 public:
  enum class shows : std::uint8_t {
    /// Anything that is not the street, in the program's own frame.
    picture,
    street,
    /// The street, and the pixels of `figure()` in front of it.
    figure,
  };

  /// What the program says of its window.
  struct look {
    /// The program is where it has a street to draw and its numbers hold.
    bool on_street{false};
    /// A script has put a figure in the view, or opened a picture over it.
    bool figure{false};
    bool picture{false};
    /// The party is where the street was last seen from.
    bool known{false};
  };

  /// One frame: what is in the window, and the view the program's numbers
  /// describe. Both colour numbers, row-major.
  shows judge(const look& now, std::span<const std::uint8_t> window,
              std::span<const std::uint8_t> view) noexcept;

  [[nodiscard]] shows showing() const noexcept { return showing_; }
  /// The last frame's window was the view its numbers describe, but for a
  /// figure: the numbers are the street's, whole.
  [[nodiscard]] bool sure() const noexcept { return sure_; }

  /// A pixel of `figure()` nobody stands on.
  static constexpr std::uint8_t nobody = 0xFF;
  [[nodiscard]] std::span<const std::uint8_t> figure() const noexcept {
    return figure_;
  }

  void forget() noexcept;

 private:
  bool take_figure(std::span<const std::uint8_t> window,
                   std::span<const std::uint8_t> view) noexcept;

  shows showing_{shows::picture};
  bool sure_{false};
  /// The window when it last was the street and nothing else, and the
  /// window one frame ago.
  std::array<std::uint8_t, street_window_pixels> clear_{};
  std::array<std::uint8_t, street_window_pixels> before_{};
  std::array<std::uint8_t, street_window_pixels> figure_{};
  /// For how many frames it has been something else, and how many of them
  /// it stood still.
  unsigned other_{0};
  unsigned still_{0};
  /// For how many frames it has been empty.
  unsigned empty_{0};
};

}  // namespace amberfolio::machine
