// SPDX-License-Identifier: AGPL-3.0-only
//
// street_reader.h has the design; the facts below are `docs/seams.md` §10's.

#include "amberfolio/machine/street_reader.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "automap_faces.h"
#include "scene_parts.h"

namespace amberfolio::machine {
namespace {

constexpr const program_profile& profile = pool_of_radiance;

// --- The facts ---------------------------------------------------------------

/// The walls' descriptions, a far pointer. One is 156 bytes: the tiles of
/// each of the ten pictures of a wall, one after another. Wall kinds count
/// from one.
constexpr std::uint16_t data_walls = 0x6A58;
constexpr std::uint16_t wall_stride = 0x9C;
/// The four colours of the sky and the ground, and the row each begins at.
constexpr std::uint16_t data_backdrop = 0x6A60;
constexpr std::array<unsigned, 4> backdrop_begins{0, 43, 44, 46};
/// The tiles: four banks, a far pointer each, by the first number in each.
constexpr std::uint16_t data_tile_banks = 0x5E3A;
constexpr std::array<unsigned, 4> tile_begins{0x01, 0x2E, 0x74, 0xBA};
/// A bank: a far pointer to its masks, a byte a row, set where the tile is
/// not there; then the tiles, eight rows of four planes of a byte.
constexpr std::uint32_t bank_masks = 0x13;
constexpr std::uint32_t bank_tiles = 0x17;
constexpr std::uint32_t tile_bytes = 32;
constexpr unsigned tile_side = 8;
/// The ten pictures a wall has, as tables of ten: where in a wall's
/// description each begins, how many tiles wide and high it is, and where
/// in the window it goes, in tiles; the last two are words, signed.
constexpr std::uint16_t data_shape_first = 0xC8C;
constexpr std::uint16_t data_shape_width = 0xC96;
constexpr std::uint16_t data_shape_height = 0xCA0;
constexpr std::uint16_t data_shape_column = 0xCAA;
constexpr std::uint16_t data_shape_row = 0xCBE;
/// Which of them is which: ahead, and on the left and the right hand, at
/// three distances; and the piece that closes the corner between two far
/// walls.
constexpr unsigned far_ahead = 0;
constexpr unsigned far_left = 1;
constexpr unsigned far_right = 2;
constexpr unsigned mid_ahead = 3;
constexpr unsigned mid_left = 4;
constexpr unsigned mid_right = 5;
constexpr unsigned near_ahead = 6;
constexpr unsigned near_left = 7;
constexpr unsigned near_right = 8;
constexpr unsigned far_corner = 9;
/// The large picture of a wall ahead: seven tiles wide and eight high.
constexpr std::uint16_t near_ahead_first = 54;
static_assert(wall_art_side == 7 * tile_side);
static_assert(wall_art_above + wall_art_side == 8 * tile_side);
/// The two areas beyond whose edge there is nothing. In every other the
/// program repeats the opposite edge there.
constexpr std::array<std::uint8_t, 2> closed_areas{0, 10};
/// What a script has put in the view (`docs/explored-overlay.md` §2): a
/// figure, and a picture over the whole of it.
constexpr std::uint16_t data_figure_up = 0x84C8;
constexpr std::uint16_t data_picture_up = 0x84C9;

constexpr unsigned map_side = automap_map_side;
static_assert(street_side == map_side + (2 * street_margin));
constexpr unsigned window_tiles = street_window_side / tile_side;

// --- Reading -----------------------------------------------------------------

[[nodiscard]] scene_memory memory_of(const machine& box) noexcept {
  return {box.memory().ram(),
          box.seams().image_base() + profile.dgroup_offset()};
}

using tile = std::array<std::uint8_t, std::size_t{tile_side} * tile_side>;

/// The tables a view is made of, each pointer checked once.
class street_tables {
 public:
  explicit street_tables(const scene_memory& ram) noexcept
      : ram_(ram),
        map_(ram.follow(profile.data_map_pointer, map_format::map_bytes)),
        walls_(ram.follow(data_walls, wall_stride * (street_kinds - 1))),
        open_(std::ranges::find(closed_areas, ram.data(profile.data_area_id)) ==
              closed_areas.end()) {
    for (unsigned i = 0; i < banks_.size(); ++i) {
      banks_[i] = ram.follow(
          static_cast<std::uint16_t>(data_tile_banks + (4 * i)), bank_tiles);
      masks_[i] =
          banks_[i] == 0 ? 0 : ram.far_at(banks_[i] + bank_masks, tile_side);
    }
  }

  [[nodiscard]] bool there() const noexcept { return map_ != 0 && walls_ != 0; }

  /// The kind of wall on one side of a square of the program's map, which
  /// may be off it.
  [[nodiscard]] std::uint8_t wall(unsigned lane, int x, int y) const noexcept {
    if (!map_format::on_map(x, y)) {
      if (!open_) {
        return 0;
      }
      const auto inside = [](int v) {
        return v < 0 ? map_format::map_side - 1
                     : (v >= map_format::map_side ? 0 : v);
      };
      x = inside(x);
      y = inside(y);
    }
    const auto cell =
        static_cast<std::uint32_t>((y * map_format::map_side) + x);
    const std::uint8_t both = ram_.at(
        map_ + cell + (lane < 4 ? map_format::faces_ns : map_format::faces_sw));
    return (lane & 2U) == 0 ? both >> 4U : both & 0x0FU;
  }

  /// A tile of a wall's description, `wall_see_through` where it is not
  /// there. False when there is no such tile.
  bool read_tile(unsigned kind, std::uint8_t slot, tile& out) const noexcept {
    const std::uint8_t number =
        ram_.at(walls_ + ((kind - 1) * wall_stride) + slot);
    if (number == 0) {
      return false;
    }
    unsigned bank = 0;
    while (bank + 1 < tile_begins.size() && number >= tile_begins[bank + 1]) {
      ++bank;
    }
    if (banks_[bank] == 0 || masks_[bank] == 0) {
      return false;
    }
    const std::uint32_t index = number - tile_begins[bank];
    const std::uint32_t at = banks_[bank] + bank_tiles + (index * tile_bytes);
    for (unsigned y = 0; y < tile_side; ++y) {
      const std::uint8_t gone = ram_.at(masks_[bank] + (index * tile_side) + y);
      for (unsigned x = 0; x < tile_side; ++x) {
        const unsigned bit = tile_side - 1U - x;
        unsigned colour = 0;
        for (unsigned plane = 0; plane < 4; ++plane) {
          colour |= ((ram_.at(at + (y * 4) + plane) >> bit) & 1U) << plane;
        }
        out[(std::size_t{y} * tile_side) + x] =
            ((gone >> bit) & 1U) != 0 ? wall_see_through
                                      : static_cast<std::uint8_t>(colour);
      }
    }
    return true;
  }

  /// One of a wall's ten pictures laid into the window, `shift` tiles from
  /// where it goes.
  void lay(unsigned shape, unsigned kind, int shift,
           std::span<std::uint8_t> out) const noexcept {
    const auto entry = [&](std::uint16_t table) {
      return ram_.data(static_cast<std::uint16_t>(table + shape));
    };
    auto slot = entry(data_shape_first);
    const int wide = entry(data_shape_width);
    const int high = entry(data_shape_height);
    const int left =
        static_cast<std::int16_t>(ram_.data_word(
            static_cast<std::uint16_t>(data_shape_column + (2 * shape)))) +
        shift;
    const int top =
        ram_.data(static_cast<std::uint16_t>(data_shape_row + (2 * shape)));
    constexpr int tiles = static_cast<int>(window_tiles);
    tile one{};
    for (int row = top; row < top + high; ++row) {
      for (int column = left; column < left + wide; ++column, ++slot) {
        if (row < 0 || row >= tiles || column < 0 || column >= tiles ||
            !read_tile(kind, slot, one)) {
          continue;
        }
        const std::size_t at =
            (static_cast<std::size_t>(row) * tile_side * street_window_side) +
            (static_cast<std::size_t>(column) * tile_side);
        for (std::size_t i = 0; i < one.size(); ++i) {
          if (one[i] != wall_see_through) {
            out[at + ((i / tile_side) * street_window_side) + (i % tile_side)] =
                one[i];
          }
        }
      }
    }
  }

 private:
  const scene_memory& ram_;
  std::uint32_t map_;
  std::uint32_t walls_;
  bool open_;
  std::array<std::uint32_t, 4> banks_{};
  std::array<std::uint32_t, 4> masks_{};
};

[[nodiscard]] std::array<std::uint8_t, backdrop_rows> read_backdrop(
    const scene_memory& ram) noexcept {
  std::array<std::uint8_t, backdrop_rows> out{};
  for (unsigned i = 0; i < backdrop_begins.size(); ++i) {
    const auto colour = static_cast<std::uint8_t>(
        ram.data(static_cast<std::uint16_t>(data_backdrop + i)) & 0x0FU);
    std::fill(out.begin() + backdrop_begins[i], out.end(), colour);
  }
  return out;
}

/// The view, drawn the program's way: three ranks of squares, the far one
/// first, each from its two ends towards the middle.
struct view_maker {
  const street_tables& from;
  std::span<std::uint8_t> out;
  unsigned ahead;

  struct spot {
    int x;
    int y;
  };
  [[nodiscard]] static spot moved(spot at, unsigned lane, int by) noexcept {
    const map_format::step d = map_format::step_of(lane);
    return {.x = at.x + (d.dx * by), .y = at.y + (d.dy * by)};
  }

  void far_rank(spot middle) const noexcept {
    const unsigned left = (ahead + 6U) & 7U;
    const unsigned right = (ahead + 2U) & 7U;
    for (const unsigned hand : {left, right}) {
      const int sign = hand == left ? -1 : 1;
      spot at = middle;
      int shift = 0;
      std::uint8_t last = 0;
      for (unsigned i = 0; i < 4; ++i) {
        const std::uint8_t kind = from.wall(ahead, at.x, at.y);
        if (!map_format::on_map(at.x, at.y) &&
            from.wall(map_format::opposite(hand), at.x, at.y) == 0) {
          last = 0;
        }
        const spot before = moved(at, hand, -1);
        if (last != 0 &&
            (kind != 0 || from.wall(hand, before.x, before.y) != 0)) {
          from.lay(far_corner, last, shift - sign, out);
        }
        if (kind != 0) {
          from.lay(far_ahead, kind, shift, out);
        }
        last = kind;
        shift += 2 * sign;
        at = moved(at, hand, 1);
      }
    }
    for (const unsigned hand : {left, right}) {
      const int sign = hand == left ? -1 : 1;
      spot at = middle;
      for (int i = 0; i < 3; ++i) {
        if (const std::uint8_t kind = from.wall(hand, at.x, at.y); kind != 0) {
          from.lay(hand == left ? far_left : far_right, kind,
                   (2 * sign * i) + (i == 0 ? 0 : sign), out);
        }
        at = moved(at, hand, 1);
      }
    }
  }

  void rank(spot middle, int reach, int wide, unsigned front, unsigned on_left,
            unsigned on_right) const noexcept {
    const unsigned left = (ahead + 6U) & 7U;
    const unsigned right = (ahead + 2U) & 7U;
    for (const unsigned hand : {left, right}) {
      const int sign = hand == left ? -1 : 1;
      for (int i = reach; i >= 0; --i) {
        const spot at = moved(middle, hand, i);
        const int shift = sign * wide * i;
        if (const std::uint8_t kind = from.wall(ahead, at.x, at.y); kind != 0) {
          from.lay(front, kind, shift, out);
        }
        if (const std::uint8_t kind = from.wall(hand, at.x, at.y); kind != 0) {
          from.lay(hand == left ? on_left : on_right, kind, shift, out);
        }
      }
    }
  }
};

}  // namespace

street_reading read_party(const machine& box) noexcept {
  street_reading out{};
  const scene_memory ram = memory_of(box);
  const std::uint8_t mode = ram.data(profile.data_game_mode);
  if (mode != profile.mode_adventure && mode != profile.mode_travel) {
    return out;
  }
  // The overland's own view is another screen, unless its area says to draw
  // it as a street.
  if (ram.data(profile.data_view_kind) != profile.view_kind_grid) {
    const std::uint32_t record = ram.follow(
        profile.data_area_record, std::uint32_t{profile.area_shown_in_3d} + 2U);
    if (record == 0 || ram.word_at(record + profile.area_shown_in_3d) == 0) {
      return out;
    }
  }
  const std::uint8_t x = ram.data(profile.data_party_x);
  const std::uint8_t y = ram.data(profile.data_party_y);
  const std::uint8_t facing = ram.data(profile.data_party_facing);
  if (x >= map_side || y >= map_side || facing > 6 || (facing & 1U) != 0 ||
      !street_tables(ram).there()) {
    return out;
  }
  out.up = true;
  out.party = {.x = static_cast<std::uint8_t>(x + street_margin),
               .y = static_cast<std::uint8_t>(y + street_margin),
               .facing = facing};
  out.figure = ram.data(data_figure_up) != 0;
  out.picture = ram.data(data_picture_up) != 0;
  return out;
}

void read_street(const machine& box, street& out) noexcept {
  const scene_memory ram = memory_of(box);
  const street_tables tables(ram);
  out.backdrop = read_backdrop(ram);
  std::ranges::copy(box.display().palette().first(out.colors.size()),
                    out.colors.begin());
  const bool there = tables.there();
  for (unsigned y = 0; y < street_side; ++y) {
    for (unsigned x = 0; x < street_side; ++x) {
      for (unsigned side = 0; side < 4; ++side) {
        out.sides[y][x][side] =
            there ? tables.wall(map_format::lanes[side],
                                static_cast<int>(x) - int{street_margin},
                                static_cast<int>(y) - int{street_margin})
                  : std::uint8_t{0};
      }
    }
  }
  constexpr unsigned across = wall_art_side / tile_side;
  constexpr unsigned down = (wall_art_above + wall_art_side) / tile_side;
  for (unsigned kind = 0; kind < street_kinds; ++kind) {
    std::ranges::fill(out.walls[kind].pixels, wall_see_through);
    if (kind == 0 || !there) {
      continue;
    }
    for (unsigned i = 0; i < across * down; ++i) {
      tile one{};
      if (!tables.read_tile(
              kind, static_cast<std::uint8_t>(near_ahead_first + i), one)) {
        continue;
      }
      const std::size_t at =
          (std::size_t{i / across} * tile_side * wall_art_side) +
          (std::size_t{i % across} * tile_side);
      for (unsigned row = 0; row < tile_side; ++row) {
        std::ranges::copy(
            std::span(one).subspan(std::size_t{row} * tile_side, tile_side),
            out.walls[kind].pixels.begin() +
                static_cast<std::ptrdiff_t>(
                    at + (std::size_t{row} * wall_art_side)));
      }
    }
  }
}

void draw_street_window(const machine& box, const street_place& at,
                        std::span<std::uint8_t> out) noexcept {
  if (out.size() < street_window_pixels) {
    return;
  }
  const scene_memory ram = memory_of(box);
  const auto backdrop = read_backdrop(ram);
  for (unsigned y = 0; y < street_window_side; ++y) {
    std::ranges::fill(
        out.subspan(std::size_t{y} * street_window_side, street_window_side),
        backdrop[y]);
  }
  const street_tables tables(ram);
  if (!tables.there()) {
    return;
  }
  const view_maker make{.from = tables, .out = out, .ahead = at.facing};
  const view_maker::spot here{.x = at.x - int{street_margin},
                              .y = at.y - int{street_margin}};
  make.far_rank(view_maker::moved(here, at.facing, 2));
  make.rank(view_maker::moved(here, at.facing, 1), 2, 3, mid_ahead, mid_left,
            mid_right);
  make.rank(here, 1, 7, near_ahead, near_left, near_right);
}

}  // namespace amberfolio::machine
