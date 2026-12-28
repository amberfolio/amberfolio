// SPDX-License-Identifier: AGPL-3.0-only
//
// What the scene's two reads share: scene.cpp's, of the programs that are
// one engine, and dark_queen_scene.cpp's.

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/scene.h"
#include "automap_faces.h"

namespace amberfolio::machine {

/// Conventional memory, read as storage and not as bus cycles, so nothing
/// the program can see moves. Every read is bounded; a read past the end
/// answers zero, which every guard below treats as "not set up".
class scene_memory {
 public:
  scene_memory(std::span<const std::uint8_t> ram,
               std::uint32_t data_base) noexcept
      : ram_(ram.first(
            std::min<std::size_t>(ram.size(), conventional_ram_size))),
        data_(data_base) {}

  [[nodiscard]] std::uint8_t at(std::uint32_t address) const noexcept {
    return address < ram_.size() ? ram_[address] : 0;
  }
  [[nodiscard]] std::uint16_t word_at(std::uint32_t address) const noexcept {
    return static_cast<std::uint16_t>(at(address) | (at(address + 1) << 8U));
  }
  [[nodiscard]] std::uint8_t data(std::uint16_t offset) const noexcept {
    return at(data_ + offset);
  }
  [[nodiscard]] std::uint16_t data_word(std::uint16_t offset) const noexcept {
    return word_at(data_ + offset);
  }
  /// Where a data-segment offset is in conventional memory.
  [[nodiscard]] std::uint32_t linear(std::uint16_t offset) const noexcept {
    return data_ + offset;
  }

  /// Where the far pointer stored at `address` points, if `reach` bytes
  /// from there fit in its segment and in conventional memory; zero if not.
  [[nodiscard]] std::uint32_t far_at(std::uint32_t address,
                                     std::uint32_t reach) const noexcept {
    const std::uint16_t off = word_at(address);
    const std::uint16_t segment = word_at(address + 2);
    const std::uint32_t base = (std::uint32_t{segment} * 16U) + off;
    if (segment == 0 || off + reach > 0x10000U || base + reach > ram_.size()) {
      return 0;
    }
    return base;
  }

  /// Where a far pointer in the data segment points, if `reach` bytes
  /// from there are inside conventional memory and inside its segment;
  /// zero, which is never such a place, when they are not. A pointer the
  /// program has not set up points anywhere.
  [[nodiscard]] std::uint32_t follow(std::uint16_t offset,
                                     std::uint32_t reach) const noexcept {
    return far_at(linear(offset), reach);
  }

 private:
  std::span<const std::uint8_t> ram_;
  std::uint32_t data_;
};

[[nodiscard]] inline scene_face face_word(
    const map_format::border& edge) noexcept {
  switch (edge.kind) {
    case map_format::border_kind::open:
      return scene_face::open;
    case map_format::border_kind::wall:
      return scene_face::wall;
    case map_format::border_kind::passage:
      return scene_face::opening;
    case map_format::border_kind::door:
      break;
  }
  return edge.shut ? scene_face::shut : scene_face::door;
}

/// Whether any square of a figure is in the window: a large figure half in
/// it is drawn half in it.
[[nodiscard]] inline bool in_window(const scene& at,
                                    const scene_combatant& who) noexcept {
  constexpr int side = scene_combat_side;
  return who.x + who.width > at.window_x && who.x < at.window_x + side &&
         who.y + who.height > at.window_y && who.y < at.window_y + side;
}

/// The nearest of `who`'s squares to the nearest of `from`'s, by the aim
/// bar's measure.
[[nodiscard]] inline int range_between(const scene_combatant& from,
                                       const scene_combatant& who) noexcept {
  int best = -1;
  for (unsigned i = 0; i < from.width; ++i) {
    for (unsigned j = 0; j < from.height; ++j) {
      for (unsigned k = 0; k < who.width; ++k) {
        for (unsigned l = 0; l < who.height; ++l) {
          const int r = scene_range(
              static_cast<int>(from.x + i), static_cast<int>(from.y + j),
              static_cast<int>(who.x + k), static_cast<int>(who.y + l));
          best = best < 0 ? r : std::min(best, r);
        }
      }
    }
  }
  return best;
}

/// Each figure's range from the acting one, and the nearest standing
/// figure on the other side from it.
inline void measure_from_actor(scene& out) noexcept {
  if (out.turn < 0) {
    return;
  }
  const scene_combatant& actor =
      out.combatants[static_cast<std::size_t>(out.turn)];
  if (!actor.placed) {
    return;
  }
  const auto turn = static_cast<std::size_t>(out.turn);
  for (std::size_t i = 0; i < out.combatant_count; ++i) {
    scene_combatant& who = out.combatants[i];
    if (i == turn || !who.placed) {
      continue;
    }
    who.range = range_between(actor, who);
    if (who.side != actor.side && who.standing &&
        (out.nearest < 0 ||
         who.range <
             out.combatants[static_cast<std::size_t>(out.nearest)].range)) {
      out.nearest = static_cast<int>(i);
    }
  }
}

/// `label` as the scene's zone, without the places a narrow panel may break
/// it at.
inline void say_zone(std::string_view label, scene& out) noexcept {
  std::size_t used = 0;
  for (const char ch : label) {
    if (ch != map_format::soft_break && used < out.zone.size()) {
      out.zone[used++] = ch;
    }
  }
  out.zone_length = static_cast<std::uint8_t>(used);
}

}  // namespace amberfolio::machine
