// SPDX-License-Identifier: AGPL-3.0-only
//
// A picture as the programs keep one in memory, read eight pixels at a time.
//
// There are two ways of keeping one. The programs of a sixteen-colour screen
// have a byte of each of four planes to eight pixels, and a mask beside the
// picture whose set bits are where it is not; the ones of a 256-colour
// screen have a byte a pixel, and one of the colours stands for nothing.
// Either way a picture is rows of blocks of eight pixels, top row first.

#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

#include "scene_parts.h"

namespace amberfolio::machine {

/// How many pixels a block is across.
inline constexpr unsigned picture_block = 8;

/// Eight pixels, leftmost first, as one word, a byte each. What it is used
/// for does not depend on which end of the word the first is.
using pixels8 = std::uint64_t;

/// What is where in front of a picture. Every one begins with its rows and
/// its blocks across, a word each.
struct picture_format {
  /// A byte a pixel, and not four planes.
  bool bytes{};
  /// The word that counts the bytes of one picture.
  std::uint8_t size{};
  /// What is not there: a far pointer to the mask, or the colour.
  std::uint8_t gone{};
  /// How many bytes of mask there are to a block. All of them are the same.
  std::uint8_t mask_bytes{};
  /// The first of the pixels.
  std::uint8_t pixels{};

  [[nodiscard]] constexpr std::uint32_t block_bytes() const noexcept {
    return bytes ? 8U : 4U;
  }
};

/// Pool of Radiance's.
inline constexpr picture_format thin_mask_format{.bytes = false,
                                                 .size = 0x11,
                                                 .gone = 0x13,
                                                 .mask_bytes = 1,
                                                 .pixels = 0x17};
/// Curse of the Azure Bonds' and Secret of the Silver Blades': the mask is
/// as long as the picture, a byte of it for each plane.
inline constexpr picture_format full_mask_format{.bytes = false,
                                                 .size = 0x11,
                                                 .gone = 0x13,
                                                 .mask_bytes = 4,
                                                 .pixels = 0x17};
/// Pools of Darkness'.
inline constexpr picture_format byte_pixel_format{
    .bytes = true, .size = 0x12, .gone = 0x16, .mask_bytes = 0, .pixels = 0x1B};

/// A picture, checked: every byte of it is there.
struct stored_picture {
  const picture_format* format{};
  std::uint32_t pixels{};
  /// Four planes: the mask. Zero, and it covers whatever it is drawn on.
  std::uint32_t mask{};
  /// A byte a pixel: the colour that is not there, where one is.
  bool has_gone{};
  std::uint8_t gone{};
  int rows{};
  /// Blocks across.
  int columns{};
};

/// Eight pixels of a picture, and bytes of 0xFF where they are not there.
/// A program of four planes leaves what is under it there and sets the bits
/// of the picture's colours besides, which are almost always none.
struct picture_pixels {
  pixels8 colours{};
  pixels8 gone{};
};

/// The picture a far pointer in the data segment points at; no rows when
/// what is there is not one, or is larger than this.
[[nodiscard]] stored_picture picture_behind(const scene_memory& m,
                                            const picture_format& format,
                                            std::uint16_t pointer, int rows_max,
                                            int columns_max) noexcept;

/// One of the pictures, all of one size, that follow one another behind a
/// far pointer in the data segment. `see_through` is whether what is not
/// there shows what is under it.
[[nodiscard]] stored_picture picture_in_bank(
    const scene_memory& m, const picture_format& format, std::uint16_t pointer,
    std::uint32_t index, int rows, int columns, bool see_through) noexcept;

/// The block at `column` of `row`. Mirrored, its pixels are right to left.
[[nodiscard]] picture_pixels block_of(const scene_memory& m,
                                      const stored_picture& from, int column,
                                      int row, bool mirrored) noexcept;

/// The same, pixel by pixel.
[[nodiscard]] inline std::array<std::uint8_t, picture_block> pixels_of(
    pixels8 eight) noexcept {
  return std::bit_cast<std::array<std::uint8_t, picture_block>>(eight);
}

}  // namespace amberfolio::machine
