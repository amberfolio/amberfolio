// SPDX-License-Identifier: AGPL-3.0-only

#include "dump.h"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <span>
#include <string>
#include <vector>

#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/presentation.h"
#include "picture_geometry.h"

namespace amberfolio::sdl {
namespace {

void write_u32(std::ofstream& out, std::uint32_t v) {
  const std::array<std::uint8_t, 4> b = {
      static_cast<std::uint8_t>(v), static_cast<std::uint8_t>(v >> 8u),
      static_cast<std::uint8_t>(v >> 16u), static_cast<std::uint8_t>(v >> 24u)};
  out.write(reinterpret_cast<const char*>(b.data()), 4);
}

void write_u16(std::ofstream& out, std::uint16_t v) {
  const std::array<std::uint8_t, 2> b = {static_cast<std::uint8_t>(v),
                                         static_cast<std::uint8_t>(v >> 8u)};
  out.write(reinterpret_cast<const char*>(b.data()), 2);
}

}  // namespace

bool write_ppm(const std::filesystem::path& where,
               std::span<const std::uint8_t> pixels,
               std::span<const machine::rgb> palette) {
  if (pixels.size() < machine::frame_pixels ||
      palette.size() < machine::palette_entries) {
    return false;
  }
  std::ofstream out(where, std::ios::binary | std::ios::trunc);
  out << "P6\n"
      << machine::frame_width << ' ' << machine::frame_height << "\n255\n";
  for (std::size_t i = 0; i < machine::frame_pixels; ++i) {
    const machine::rgb c = palette[pixels[i]];
    const std::array<std::uint8_t, 3> rgb = {c.red, c.green, c.blue};
    out.write(reinterpret_cast<const char*>(rgb.data()), 3);
  }
  return static_cast<bool>(out);
}

bool write_shown(const std::filesystem::path& where,
                 machine::presentation& picture, window_size window) {
  const auto across = static_cast<unsigned>(window.width);
  const auto down = static_cast<unsigned>(window.height);
  const unsigned width = picture.width();
  const unsigned height = picture.height();
  if (window.width <= 0 || window.height <= 0 || across < width ||
      down < height) {
    return false;
  }
  const machine::fine_part part = picture.fine_in(across, down);
  std::vector<machine::fine_pixel> fine(std::size_t{part.across} * part.down);
  picture.draw_fine(across, down, fine);

  const std::span<const std::uint8_t> pixels = picture.pixels();
  const std::span<const machine::rgb> palette = picture.palette();
  const auto under = [](unsigned at, unsigned in, unsigned of) {
    return ((std::size_t{at} * 2U) + 1U) * of / (std::size_t{in} * 2U);
  };
  std::ofstream out(where, std::ios::binary | std::ios::trunc);
  out << "P6\n" << across << ' ' << down << "\n255\n";
  std::string row(std::size_t{across} * 3, '\0');
  for (unsigned y = 0; y < down; ++y) {
    const auto from = pixels.subspan(under(y, down, height) * width, width);
    for (unsigned x = 0; x < across; ++x) {
      // Unsigned, so that what is before the part is past its end.
      const unsigned in_x = x - part.left;
      const unsigned in_y = y - part.top;
      std::array<std::uint8_t, 4> color{};
      if (in_x < part.across && in_y < part.down) {
        color = std::bit_cast<std::array<std::uint8_t, 4>>(
            fine[(std::size_t{in_y} * part.across) + in_x]);
      } else {
        const machine::rgb c = palette[from[under(x, across, width)]];
        color = {c.red, c.green, c.blue, 0xFF};
      }
      for (std::size_t i = 0; i < 3; ++i) {
        row[(std::size_t{x} * 3) + i] = static_cast<char>(color[i]);
      }
    }
    out.write(row.data(), static_cast<std::streamsize>(row.size()));
  }
  return static_cast<bool>(out);
}

bool write_wav(const std::filesystem::path& where,
               std::span<const float> samples, unsigned sample_rate) {
  if (samples.empty() || sample_rate == 0) {
    return false;
  }
  std::ofstream out(where, std::ios::binary | std::ios::trunc);
  const auto data_bytes = static_cast<std::uint32_t>(samples.size() * 2);

  out.write("RIFF", 4);
  write_u32(out, 36 + data_bytes);
  out.write("WAVEfmt ", 8);
  write_u32(out, 16);  // PCM header size
  write_u16(out, 1);   // PCM
  write_u16(out, 1);   // mono
  write_u32(out, sample_rate);
  write_u32(out, sample_rate * 2);  // byte rate
  write_u16(out, 2);                // block align
  write_u16(out, 16);               // bits
  out.write("data", 4);
  write_u32(out, data_bytes);

  for (const float s : samples) {
    const float clamped = s < -1.0F ? -1.0F : (s > 1.0F ? 1.0F : s);
    write_u16(out, static_cast<std::uint16_t>(
                       static_cast<std::int16_t>(clamped * 32767.0F)));
  }
  return static_cast<bool>(out);
}

}  // namespace amberfolio::sdl
