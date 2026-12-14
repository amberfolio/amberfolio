// SPDX-License-Identifier: AGPL-3.0-only
//
// press_spec.h's parser.

#include "press_spec.h"

#include <charconv>
#include <cstddef>
#include <string>
#include <string_view>
#include <system_error>

#include "amberfolio/machine/platform.h"

namespace amberfolio::sdl {

bool parse_press(std::string_view spec, scripted_press& out) {
  const std::size_t at = spec.rfind('@');
  if (at == std::string_view::npos || at == 0 || at + 1 == spec.size()) {
    return false;
  }
  std::string_view digits = spec.substr(at + 1);

  press_edges edges = press_edges::both;
  const std::size_t colon = digits.find(':');
  if (colon != std::string_view::npos) {
    const std::string_view suffix = digits.substr(colon + 1);
    if (suffix == "down") {
      edges = press_edges::down;
    } else if (suffix == "up") {
      edges = press_edges::up;
    } else {
      return false;
    }
    digits = digits.substr(0, colon);
  }

  std::uint64_t frame = 0;
  // Both ends named before the call. `from_chars` is given the length —
  // that is what the second pointer is — but clang-tidy reads a bare
  // `.data()` in an argument list as a string handed over without one,
  // and it is right to, often enough that hoisting is cheaper than an
  // exemption.
  const char* const first = digits.data();
  const char* const last = first + digits.size();
  const std::from_chars_result parsed = std::from_chars(first, last, frame);
  if (parsed.ec != std::errc{} || parsed.ptr != last) {
    return false;
  }
  out.key = std::string(spec.substr(0, at));
  out.frame = frame;
  out.edges = edges;
  return true;
}

namespace {

/// All of `text` as a decimal, or false.
[[nodiscard]] bool whole_number(std::string_view text, std::uint64_t& out) {
  const char* const first = text.data();
  const char* const last = first + text.size();
  const std::from_chars_result parsed = std::from_chars(first, last, out);
  return !text.empty() && parsed.ec == std::errc{} && parsed.ptr == last;
}

}  // namespace

bool parse_click(std::string_view spec, scripted_click& out) {
  const std::size_t at = spec.rfind('@');
  const std::size_t comma = spec.find(',');
  if (at == std::string_view::npos || comma == std::string_view::npos ||
      comma > at) {
    return false;
  }
  std::string_view digits = spec.substr(at + 1);
  bool right = false;
  const std::size_t colon = digits.find(':');
  if (colon != std::string_view::npos) {
    const std::string_view suffix = digits.substr(colon + 1);
    if (suffix == "right") {
      right = true;
    } else if (suffix != "left") {
      return false;
    }
    digits = digits.substr(0, colon);
  }

  std::uint64_t x = 0;
  std::uint64_t y = 0;
  std::uint64_t frame = 0;
  if (!whole_number(spec.substr(0, comma), x) ||
      !whole_number(spec.substr(comma + 1, at - comma - 1), y) ||
      !whole_number(digits, frame) || x >= machine::frame_width ||
      y >= machine::frame_height) {
    return false;
  }
  out.x = static_cast<unsigned>(x);
  out.y = static_cast<unsigned>(y);
  out.frame = frame;
  out.right = right;
  return true;
}

}  // namespace amberfolio::sdl
