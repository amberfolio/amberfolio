// SPDX-License-Identifier: AGPL-3.0-only

#include "stored_picture.h"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

#include "scene_parts.h"

namespace amberfolio::machine {
namespace {

constexpr unsigned planes = 4;

/// A byte of a plane as eight pixels of 0 or 1, and the same mirrored.
struct bit_pixels {
  std::array<pixels8, 256> plain{};
  std::array<pixels8, 256> mirrored{};
};
constexpr bit_pixels spread = [] {
  bit_pixels out{};
  for (unsigned byte = 0; byte < 256; ++byte) {
    std::array<std::uint8_t, picture_block> pixels{};
    std::array<std::uint8_t, picture_block> back{};
    for (unsigned i = 0; i < picture_block; ++i) {
      const auto bit =
          static_cast<std::uint8_t>((byte >> (picture_block - 1 - i)) & 1U);
      pixels.at(i) = bit;
      back.at(picture_block - 1 - i) = bit;
    }
    out.plain.at(byte) = std::bit_cast<pixels8>(pixels);
    out.mirrored.at(byte) = std::bit_cast<pixels8>(back);
  }
  return out;
}();
/// Times this, eight pixels of 0 or 1 are eight of no bit or of all.
constexpr pixels8 every_bit = 0xFF;

}  // namespace

stored_picture picture_behind(const scene_memory& m,
                              const picture_format& format,
                              std::uint16_t pointer, int rows_max,
                              int columns_max) noexcept {
  constexpr std::uint32_t columns_at = 2;
  std::uint32_t at = m.follow(pointer, format.pixels);
  if (at == 0) {
    return {};
  }
  const int rows = m.word_at(at);
  const int columns = m.word_at(at + columns_at);
  if (rows == 0 || rows > rows_max || columns == 0 || columns > columns_max) {
    return {};
  }
  const auto blocks = static_cast<std::uint32_t>(rows * columns);
  const std::uint32_t bytes = blocks * format.block_bytes();
  if (m.word_at(at + format.size) != bytes) {
    return {};
  }
  at = m.follow(pointer, format.pixels + bytes);
  const std::uint32_t mask =
      format.bytes ? 0 : m.far_at(at + format.gone, blocks * format.mask_bytes);
  if (at == 0 || (!format.bytes && mask == 0)) {
    return {};
  }
  return {.format = &format,
          .pixels = at + format.pixels,
          .mask = mask,
          .has_gone = format.bytes,
          .gone = format.bytes ? m.at(at + format.gone) : std::uint8_t{0},
          .rows = rows,
          .columns = columns};
}

stored_picture picture_in_bank(const scene_memory& m,
                               const picture_format& format,
                               std::uint16_t pointer, std::uint32_t index,
                               int rows, int columns,
                               bool see_through) noexcept {
  const auto blocks = static_cast<std::uint32_t>(rows * columns);
  const std::uint32_t first = index * blocks * format.block_bytes();
  const std::uint32_t at = m.follow(
      pointer, format.pixels + first + (blocks * format.block_bytes()));
  if (at == 0) {
    return {};
  }
  stored_picture out{.format = &format,
                     .pixels = at + format.pixels + first,
                     .mask = 0,
                     .has_gone = false,
                     .gone = 0,
                     .rows = rows,
                     .columns = columns};
  if (!see_through) {
    return out;
  }
  if (format.bytes) {
    out.has_gone = true;
    out.gone = m.at(at + format.gone);
    return out;
  }
  const std::uint32_t before = index * blocks * format.mask_bytes;
  const std::uint32_t mask =
      m.far_at(at + format.gone, before + (blocks * format.mask_bytes));
  if (mask == 0) {
    return {};
  }
  out.mask = mask + before;
  return out;
}

picture_pixels block_of(const scene_memory& m, const stored_picture& from,
                        int column, int row, bool mirrored) noexcept {
  const picture_format& format = *from.format;
  const auto block = static_cast<std::uint32_t>((row * from.columns) + column);
  const std::uint32_t at = from.pixels + (block * format.block_bytes());
  if (!format.bytes) {
    const std::array<pixels8, 256>& bits =
        mirrored ? spread.mirrored : spread.plain;
    picture_pixels out{};
    for (unsigned plane = 0; plane < planes; ++plane) {
      out.colours |= bits.at(m.at(at + plane)) << plane;
    }
    if (from.mask != 0) {
      out.gone =
          bits.at(m.at(from.mask + (block * format.mask_bytes))) * every_bit;
    }
    return out;
  }
  std::array<std::uint8_t, picture_block> colours{};
  std::array<std::uint8_t, picture_block> gone{};
  for (unsigned i = 0; i < picture_block; ++i) {
    const std::uint8_t colour = m.at(at + i);
    const unsigned to = mirrored ? picture_block - 1 - i : i;
    if (from.has_gone && colour == from.gone) {
      gone.at(to) = 0xFF;
    } else {
      colours.at(to) = colour;
    }
  }
  return {.colours = std::bit_cast<pixels8>(colours),
          .gone = std::bit_cast<pixels8>(gone)};
}

}  // namespace amberfolio::machine
