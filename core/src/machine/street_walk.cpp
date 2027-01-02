// SPDX-License-Identifier: AGPL-3.0-only
//
// street_walk.h has the design.

#include "amberfolio/machine/street_walk.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>

#include "automap_faces.h"

namespace amberfolio::machine {
namespace {

constexpr double quarter = std::numbers::pi / 2;
/// The picture is made sixty times a second, and the last six of a move
/// let the held colours go.
constexpr double settle_time = 6.0 / 60.0;

[[nodiscard]] std::uint8_t turned(std::uint8_t facing, int way) noexcept {
  return static_cast<std::uint8_t>((facing + (way > 0 ? 2U : 6U)) & 7U);
}

}  // namespace

void street_walk::stand(const street_place& at) noexcept {
  there_ = at;
  count_ = 0;
  done_ = 0;
  begins_ = 0;
  ends_ = 0;
}

bool street_walk::go(const street_place& to) noexcept {
  if (to == there_) {
    return true;
  }
  const int dx = static_cast<int>(to.x) - static_cast<int>(there_.x);
  const int dy = static_cast<int>(to.y) - static_cast<int>(there_.y);
  const int squares = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
  const unsigned right = ((to.facing - there_.facing) & 7U) / 2U;
  const unsigned turns = right == 3 ? 1U : right;
  const std::size_t wanted = turns + (squares != 0 ? 1U : 0U);
  if (squares > 1 || count_ + wanted > most_moves) {
    return false;
  }

  const auto add = [this](const street_place& next, bool turn, int way) {
    moves_[count_] = {.from = there_, .to = next, .turn = turn, .way = way};
    ++count_;
    there_ = next;
  };
  const auto step = [&] {
    if (squares != 0) {
      add({.x = to.x, .y = to.y, .facing = there_.facing}, false, 0);
    }
  };
  // A step is taken forwards, so one that is straight ahead of where the
  // party looked was taken before it turned.
  const map_format::step ahead = map_format::step_of(there_.facing);
  const bool step_first = ahead.dx == dx && ahead.dy == dy;
  if (step_first) {
    step();
  }
  const int way = right == 3 ? -1 : 1;
  for (unsigned i = 0; i < turns; ++i) {
    add({.x = there_.x, .y = there_.y, .facing = turned(there_.facing, way)},
        true, way);
  }
  if (!step_first) {
    step();
  }
  return true;
}

double street_walk::length_of(const move& m) const noexcept {
  return m.turn ? street_turn_time : street_step_time;
}

void street_walk::pass(double seconds) noexcept {
  double left = std::max(seconds, 0.0);
  while (count_ != 0 && left > 0) {
    const double behind = static_cast<double>(count_) - done_;
    // By the square of it: a key held down at twice a step's speed is
    // followed a step and a half behind, and not two.
    const double rate = std::max(1.0, behind * behind) / length_of(moves_[0]);
    // A turn that another follows runs on into it. What follows may only be
    // known half way through, so this changes over a few pictures too.
    const bool runs_on = count_ > 1 && moves_[1].turn && moves_[0].turn &&
                         moves_[1].way == moves_[0].way;
    const double most = left * 8.0;
    ends_ += std::clamp((runs_on ? 1.0 : 0.0) - ends_, -most, most);
    const double here = std::min(left, (1.0 - done_) / rate);
    done_ += here * rate;
    left -= here;
    if (done_ < 1.0 - 1e-9) {
      return;
    }
    begins_ = runs_on ? ends_ : 0.0;
    ends_ = 0;
    done_ = 0;
    --count_;
    for (std::size_t i = 0; i < count_; ++i) {
      moves_[i] = moves_[i + 1];
    }
  }
}

double street_walk::along() const noexcept {
  if (!moves_[0].turn) {
    return done_;
  }
  const double t = done_;
  return (t * t * (3 - (2 * t))) + (begins_ * t * (1 - t) * (1 - t)) -
         (ends_ * t * t * (1 - t));
}

street_eye street_walk::eye() const noexcept {
  if (count_ == 0) {
    return street_eye_at(there_.x, there_.y, there_.facing);
  }
  const move& m = moves_[0];
  const double t = along();
  const double angle =
      (m.from.facing * (quarter / 2)) + (m.turn ? m.way * quarter * t : 0.0);
  const double x = m.from.x + ((m.to.x - m.from.x) * t) + 0.5;
  const double y = m.from.y + ((m.to.y - m.from.y) * t) + 0.5;
  return {.x = x - (street_eye_back * std::sin(angle)),
          .y = y + (street_eye_back * std::cos(angle)),
          .angle = angle};
}

street_sight street_walk::sight() const noexcept {
  if (count_ == 0 || moves_[0].turn) {
    const street_place& at = count_ == 0 ? there_ : moves_[0].from;
    return street_sight_at(at.x, at.y, street_ahead);
  }
  const move& m = moves_[0];
  return street_sight_between(street_sight_at(m.from.x, m.from.y, street_ahead),
                              street_sight_at(m.to.x, m.to.y, street_ahead),
                              done_);
}

double street_walk::hold() const noexcept {
  if (count_ == 0) {
    return 0;
  }
  if (count_ > 1) {
    return street_hold;
  }
  const double left = (1.0 - done_) * length_of(moves_[0]);
  return street_hold * std::min(1.0, left / settle_time);
}

void street_window::forget() noexcept {
  showing_ = shows::picture;
  sure_ = false;
  other_ = 0;
  still_ = 0;
  empty_ = 0;
  clear_.fill(nobody);
  before_.fill(nobody);
}

bool street_window::take_figure(std::span<const std::uint8_t> window,
                                std::span<const std::uint8_t> view) noexcept {
  constexpr unsigned side = street_window_side;
  // Somebody in the street stands clear of the window's edges, all but the
  // lower one. What reaches the others is a picture on its way in.
  for (unsigned i = 0; i < side; ++i) {
    const std::size_t row = std::size_t{i} * side;
    if (window[i] != view[i] || window[row] != view[row] ||
        window[row + side - 1] != view[row + side - 1]) {
      return false;
    }
  }
  // The pixels that are not the view's are theirs. So are those inside them
  // that happen to have the view's colour: everything the outside does not
  // reach.
  constexpr std::uint8_t outside = 0xFE;
  for (std::size_t i = 0; i < street_window_pixels; ++i) {
    figure_[i] = window[i] == view[i] ? nobody : window[i];
  }
  for (unsigned i = 0; i < side; ++i) {
    const std::size_t row = std::size_t{i} * side;
    for (const std::size_t at : {std::size_t{i}, row, row + side - 1,
                                 (std::size_t{side - 1} * side) + i}) {
      if (figure_[at] == nobody) {
        figure_[at] = outside;
      }
    }
  }
  for (bool more = true; more;) {
    more = false;
    const auto reach = [&](std::size_t at, std::size_t from) {
      if (figure_[at] == nobody && figure_[from] == outside) {
        figure_[at] = outside;
        more = true;
      }
    };
    for (std::size_t at = side; at < street_window_pixels - side; ++at) {
      reach(at, at - 1);
      reach(at, at - side);
    }
    for (std::size_t at = street_window_pixels - side - 1; at >= side; --at) {
      reach(at, at + 1);
      reach(at, at + side);
    }
  }
  for (std::size_t i = 0; i < street_window_pixels; ++i) {
    figure_[i] = figure_[i] == outside  ? nobody
                 : figure_[i] == nobody ? window[i]
                                        : figure_[i];
  }
  return true;
}

street_window::shows street_window::judge(
    const look& now, std::span<const std::uint8_t> window,
    std::span<const std::uint8_t> view) noexcept {
  // A window on its way from one street to another is in pieces for a few
  // frames. It is a picture when it stands still like that, or when it has
  // been something else for longer than the program takes to draw a view.
  constexpr unsigned still_frames = 3;
  constexpr unsigned longest_draw = 20;
  // Coming back from a screen of another kind the program wipes its window
  // and draws the party, the clock and the bar before the view. That is the
  // street still to be drawn, and a picture only when it stays.
  constexpr unsigned longest_empty = 120;

  sure_ = false;
  if (window.size() < street_window_pixels ||
      view.size() < street_window_pixels || !now.on_street) {
    forget();
    return showing_;
  }
  window = window.first(street_window_pixels);
  view = view.first(street_window_pixels);
  const bool same = std::ranges::equal(window, before_);
  std::ranges::copy(window, before_.begin());

  if (std::ranges::equal(window, view)) {
    std::ranges::copy(window, clear_.begin());
    sure_ = true;
    other_ = 0;
    still_ = 0;
    return showing_ = shows::street;
  }
  const bool empty = std::ranges::all_of(window, [window](std::uint8_t colour) {
    return colour == window.front();
  });
  empty_ = empty ? empty_ + 1 : 0;
  if (empty && empty_ < longest_empty && now.known && !now.picture) {
    other_ = 0;
    still_ = 0;
    return showing_ = shows::street;
  }
  if (showing_ != shows::picture && std::ranges::equal(window, clear_)) {
    // The numbers have moved on and the program has not drawn yet.
    other_ = 0;
    still_ = 0;
    return showing_ = shows::street;
  }
  if (now.figure && take_figure(window, view)) {
    sure_ = true;
    other_ = 0;
    still_ = 0;
    return showing_ = shows::figure;
  }
  if (showing_ == shows::picture) {
    return showing_;
  }
  ++other_;
  still_ = same ? still_ + 1 : 0;
  if (now.picture || still_ >= still_frames || other_ >= longest_draw) {
    showing_ = shows::picture;
  }
  return showing_;
}

}  // namespace amberfolio::machine
