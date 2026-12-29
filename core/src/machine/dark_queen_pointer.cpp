// SPDX-License-Identifier: AGPL-3.0-only
//
// What The Dark Queen of Krynn's own pointer lies over
// (dark_queen_pointer.h).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **The pointer is sixteen pixels square**, drawn by `12B7:1CEC` and taken
// off by `12B7:2154`. Its place is that of its top left pixel, two signed
// words, and may be off the screen: what is drawn is the part on it. A row
// begins `data_left_out` pixels into the pointer and ends before pixel
// `data_right`, and `data_rows` rows are drawn. No rows is no pointer.
//
// **What it lies over is kept at `data_kept`**, in four strips of 64 bytes.
// Strip N has the drawn part's columns N, N + 4, N + 8 and N + 12, as many
// as there are, one row after another with nothing between them.
//
// **The pointer is two such blocks**, `data_mask` and `data_shape`, whole
// and so four bytes to every row. A pixel of the screen is what was there,
// AND the mask, XOR the shape.
//
// **The three do not always agree with the screen.** The place is written
// before the block is kept, and the block before the pointer is drawn; and
// to show its other page the program draws the pointer on that one, and
// keeps what is under it there, while the old page is still the picture. A
// frame can be composed at any of those moments, so the block is believed
// only when the frame shows it, or the pointer over it, at every pixel.

#include "dark_queen_pointer.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"

namespace amberfolio::machine::dark_queen {
namespace {

constexpr std::uint16_t data_kept = 0xCA45;
constexpr std::uint16_t data_left = 0xCB75;
constexpr std::uint16_t data_right = 0xCB7C;
constexpr std::uint16_t data_mask = 0xCB94;
constexpr std::uint16_t data_shape = 0xCC94;
constexpr std::uint16_t data_top = 0xCD94;
constexpr std::uint16_t data_left_out = 0xCD96;
constexpr std::uint16_t data_rows = 0xCDA2;

constexpr unsigned strips = 4;
constexpr unsigned strip_bytes = 64;
constexpr int side = static_cast<int>(frame_cover::side);

}  // namespace

void cover_the_pointer(const machine& box, framebuffer& frame) noexcept {
  const seam_engine& seams = box.seams();
  if (!seams.have_program() || !seams.image_resident() ||
      !digest_is(seams.program(), fingerprint)) {
    return;
  }
  constexpr std::size_t segment_bytes = 0x10000;
  const std::span<const std::uint8_t> ram = box.memory().ram();
  const std::size_t data = seams.image_base() + at(dgroup_paragraph, 0);
  if (data + segment_bytes > ram.size()) {
    return;
  }
  const auto byte = [&](std::size_t offset) { return ram[data + offset]; };
  const auto word = [&](std::size_t offset) {
    return int{static_cast<std::int16_t>(
        static_cast<std::uint16_t>(byte(offset) | (byte(offset + 1) << 8U)))};
  };
  if (word(data_video_kind) != video_mode_x) {
    return;
  }

  const int left_out = word(data_left_out);
  const int width = word(data_right) - left_out;
  const int height = word(data_rows);
  const int left = word(data_left) + left_out;
  const int top_out = std::max(-word(data_top), 0);
  const int top = word(data_top) + top_out;
  if (left_out < 0 || width <= 0 || left_out + width > side || height <= 0 ||
      top_out + height > side || left < 0 ||
      left + width > static_cast<int>(frame_width) ||
      top + height > static_cast<int>(frame_height)) {
    return;
  }

  frame_cover cover{.left = static_cast<unsigned>(left),
                    .top = static_cast<unsigned>(top),
                    .width = static_cast<unsigned>(width),
                    .height = static_cast<unsigned>(height)};
  const unsigned kept_a_row = (cover.width + strips - 1) / strips;
  constexpr unsigned pointer_a_row = frame_cover::side / strips;
  const std::span<const std::uint8_t> shown = frame.pixels();
  for (unsigned y = 0; y < cover.height; ++y) {
    for (unsigned x = 0; x < cover.width; ++x) {
      const std::uint8_t kept = byte(data_kept + ((x % strips) * strip_bytes) +
                                     (y * kept_a_row) + (x / strips));
      const unsigned column = x + static_cast<unsigned>(left_out);
      const unsigned row = y + static_cast<unsigned>(top_out);
      const std::size_t in_the_pointer = ((column % strips) * strip_bytes) +
                                         (row * pointer_a_row) +
                                         (column / strips);
      const auto drawn =
          static_cast<std::uint8_t>((kept & byte(data_mask + in_the_pointer)) ^
                                    byte(data_shape + in_the_pointer));
      const std::uint8_t pixel =
          shown[(std::size_t{cover.top + y} * frame_width) + cover.left + x];
      if (pixel != kept && pixel != drawn) {
        return;
      }
      cover.under[(std::size_t{y} * cover.width) + x] = kept;
    }
  }
  frame.writable_cover() = cover;
}

}  // namespace amberfolio::machine::dark_queen
