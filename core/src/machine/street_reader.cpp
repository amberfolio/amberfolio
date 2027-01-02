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
#include "stored_picture.h"
#include "view_program.h"

namespace amberfolio::machine {
namespace {

// --- The facts they all share --------------------------------------------------

/// A wall's description, and where in it its tiles are: one byte a tile.
constexpr std::uint16_t wall_stride = 0x9C;
/// The rows the four colours of the sky and the ground begin at, where they
/// are all there is, and the same under a picture of the ground.
constexpr std::array<unsigned, 4> colours_begin{0, 43, 44, 46};
constexpr std::array<unsigned, 4> scenery_begins{0, 44, 44, 46};
constexpr unsigned tile_side = 8;
/// The tables of a wall's ten pictures, from the first of them on.
constexpr std::uint16_t shape_first = 0;
constexpr std::uint16_t shape_width = 10;
constexpr std::uint16_t shape_height = 20;
constexpr std::uint16_t shape_column = 30;
constexpr std::uint16_t shape_row = 50;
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

/// The byte the map has of each square beside its walls. This bit of it is
/// set where there is a roof over the square.
constexpr std::uint16_t map_squares = 2 * map_format::plane_bytes;
constexpr std::uint8_t square_roofed = 0x80;

/// A sky of this colour is an open one by day, and has the mountains and the
/// sun in it.
constexpr std::uint8_t open_sky = 11;
/// Where the picture of the ground goes in the view: its first row.
constexpr unsigned ground_top = 40;
constexpr int ground_rows = 48;
constexpr int mountain_rows = 16;
constexpr int sun_side = 24;
constexpr int view_columns = static_cast<int>(street_window_side / tile_side);

constexpr unsigned map_side = automap_map_side;
static_assert(street_side == map_side + (2 * street_margin));
constexpr unsigned window_tiles = street_window_side / tile_side;
static_assert(backdrop_rows == street_window_side);

// --- Reading -----------------------------------------------------------------

using tile = std::array<street_color, std::size_t{tile_side} * tile_side>;

/// A field of the area record, as wide as the program keeps it.
[[nodiscard]] std::uint16_t area_field(const scene_memory& ram,
                                       const program_profile& profile,
                                       std::uint16_t field) noexcept {
  const std::uint32_t record =
      ram.follow(profile.data_area_record, std::uint32_t{field} + 2U);
  return record == 0                     ? std::uint16_t{0}
         : profile.area_fields_are_bytes ? std::uint16_t{ram.at(record + field)}
                                         : ram.word_at(record + field);
}

/// The tables a view is made of, each pointer checked once.
class street_tables {
 public:
  street_tables(const scene_memory& ram, const street_facts& facts) noexcept
      : ram_(ram),
        facts_(facts),
        map_(ram.follow(facts.profile.data_map_pointer, map_format::map_bytes)),
        walls_(ram.follow(facts.data_walls, wall_stride * (street_kinds - 1))),
        open_(std::ranges::find(facts.closed_areas,
                                ram.data(facts.profile.data_area_id)) ==
              facts.closed_areas.end()) {}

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

  /// Whether there is a roof over a square of the map.
  [[nodiscard]] bool roofed(int x, int y) const noexcept {
    return map_ != 0 && map_format::on_map(x, y) &&
           (ram_.at(
                map_ + map_squares +
                static_cast<std::uint32_t>((y * map_format::map_side) + x)) &
            square_roofed) != 0;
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
    while (bank + 1U < facts_.tile_banks &&
           number >= facts_.tile_begins[bank + 1]) {
      ++bank;
    }
    const stored_picture picture = picture_in_bank(
        ram_, facts_.tiles,
        static_cast<std::uint16_t>(facts_.data_tile_banks + (4 * bank)),
        static_cast<std::uint32_t>(number - facts_.tile_begins[bank]),
        static_cast<int>(tile_side), 1, true);
    if (picture.rows == 0) {
      return false;
    }
    for (unsigned y = 0; y < tile_side; ++y) {
      const picture_pixels eight =
          block_of(ram_, picture, 0, static_cast<int>(y), false);
      const auto colours = pixels_of(eight.colours);
      const auto gone = pixels_of(eight.gone);
      for (unsigned x = 0; x < tile_side; ++x) {
        out[(std::size_t{y} * tile_side) + x] =
            gone[x] != 0 ? wall_see_through : street_color{colours[x]};
      }
    }
    return true;
  }

  /// One of a wall's ten pictures laid into the window, `shift` tiles from
  /// where it goes.
  void lay(unsigned shape, unsigned kind, int shift,
           std::span<std::uint8_t> out) const noexcept {
    const auto entry = [&](std::uint16_t table, unsigned each) {
      return static_cast<std::uint16_t>(facts_.data_shapes + table +
                                        (each * shape));
    };
    auto slot = ram_.data(entry(shape_first, 1));
    const int wide = ram_.data(entry(shape_width, 1));
    const int high = ram_.data(entry(shape_height, 1));
    const int left =
        static_cast<std::int16_t>(ram_.data_word(entry(shape_column, 2))) +
        shift;
    const int top = ram_.data(entry(shape_row, 2));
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
                static_cast<std::uint8_t>(one[i]);
          }
        }
      }
    }
  }

 private:
  const scene_memory& ram_;
  const street_facts& facts_;
  std::uint32_t map_;
  std::uint32_t walls_;
  bool open_;
};

// --- What is behind the walls ------------------------------------------------

/// Draw a picture into a backdrop with its upper left corner here, `see` its
/// pixels one by one.
template <typename See>
void each_pixel(const scene_memory& ram, const stored_picture& of, See see) {
  for (int row = 0; row < of.rows; ++row) {
    for (int column = 0; column < of.columns; ++column) {
      const picture_pixels eight = block_of(ram, of, column, row, false);
      const auto colours = pixels_of(eight.colours);
      const auto gone = pixels_of(eight.gone);
      for (unsigned i = 0; i < picture_block; ++i) {
        see((static_cast<unsigned>(column) * picture_block) + i,
            static_cast<unsigned>(row),
            gone[i] != 0 ? wall_see_through : street_color{colours[i]});
      }
    }
  }
}

/// Where the sun is, in tiles of the view one way: nowhere when the column
/// is less than nothing.
struct sun_place {
  int column{-1};
  int row{};
};

/// The program's rule, by the hour and the way it looks. The sun is up in
/// the east from one to five and comes down in the west from thirteen to
/// eighteen, and looking south it is seen on its way at the hours nearest
/// noon.
[[nodiscard]] sun_place sun_at(unsigned hour, unsigned facing) noexcept {
  const int h = static_cast<int>(hour);
  const bool morning = h >= 1 && h <= 5;
  const bool afternoon = h >= 13 && h <= 18;
  const int row = morning ? 5 - h : h - 13;
  switch (facing) {
    case map_format::lane_east:
      return {.column = morning ? 7 : -1, .row = row};
    case map_format::lane_south:
      return {.column = morning && h > 2      ? h - 3
                        : afternoon && h < 16 ? h - 8
                                              : -1,
              .row = row};
    case map_format::lane_west:
      return {.column = afternoon ? 0 : -1, .row = row};
    default:
      return {};
  }
}

/// What the program paints behind the walls.
class backdrop_maker {
 public:
  backdrop_maker(const scene_memory& ram, const street_facts& facts,
                 const street_tables& tables) noexcept
      : ram_(ram), facts_(facts), tables_(tables) {}

  /// All of it but what is in the sky only some ways. Answers whether there
  /// is a ceiling above the horizon.
  [[nodiscard]] bool paint(int x, int y,
                           std::span<std::uint8_t> out) const noexcept {
    if (facts_.backdrop == backdrop_kind::pictures) {
      const bool roofed = tables_.roofed(x, y);
      const stored_picture whole = picture_in_bank(
          ram_, facts_.tiles, roofed ? facts_.data_roofed : facts_.data_open, 0,
          static_cast<int>(backdrop_rows), view_columns, false);
      std::ranges::fill(out, std::uint8_t{0});
      put(whole, 0, 0, out);
      return roofed;
    }
    const bool scenery = has_scenery();
    const auto& begins = scenery ? scenery_begins : colours_begin;
    for (unsigned i = 0; i < begins.size(); ++i) {
      std::ranges::fill(out.subspan(std::size_t{begins[i]} * backdrop_rows),
                        colour(i));
    }
    if (scenery) {
      put(ground(), 0, ground_top, out);
    }
    return false;
  }

  /// And that, looking one way.
  void paint_ahead(int x, int y, unsigned facing,
                   std::span<std::uint8_t> out) const noexcept {
    if (!open(x, y)) {
      return;
    }
    if (facing == map_format::lane_north) {
      put(mountains(), 0, 0, out);
    }
    if (const sun_place at = sun_at(hour(), facing); at.column >= 0) {
      put(sun(), static_cast<unsigned>(at.column) * tile_side,
          static_cast<unsigned>(at.row) * tile_side, out);
    }
    put(ground(), 0, ground_top, out);
  }

  /// The same as things in the sky, each in its one place.
  void mark_sky(int x, int y, street_backdrop& out) const noexcept {
    out.marks = {};
    if (!open(x, y)) {
      return;
    }
    mark(mountains(), 0, 0, out.marks[0]);
    // Looking two ways the program may have it in either view, and puts it
    // where that one has room. It is between the two.
    unsigned places = 0;
    unsigned middle = 0;
    unsigned row = 0;
    for (const unsigned facing : map_format::lanes) {
      const sun_place at = sun_at(hour(), facing);
      if (at.column >= 0) {
        ++places;
        row = static_cast<unsigned>(at.row);
        middle += ((facing / 2U) * sky_quarter) +
                  (static_cast<unsigned>(at.column) * tile_side) +
                  (sun_side / 2U) - (backdrop_rows / 2U);
      }
    }
    if (places != 0) {
      mark(sun(), middle / places, row * tile_side, out.marks[1]);
    }
  }

 private:
  [[nodiscard]] bool has_scenery() const noexcept {
    return facts_.backdrop == backdrop_kind::scenery &&
           ram_.data(facts_.data_scenery) != 0;
  }
  /// Whether this square has an open sky over it, and it is day.
  [[nodiscard]] bool open(int x, int y) const noexcept {
    return has_scenery() && !tables_.roofed(x, y) && colour(0) == open_sky;
  }
  [[nodiscard]] std::uint8_t colour(unsigned which) const noexcept {
    return ram_.data(static_cast<std::uint16_t>(facts_.data_backdrop + which)) &
           0x0FU;
  }
  [[nodiscard]] unsigned hour() const noexcept {
    return area_field(ram_, facts_.profile, facts_.area_hour);
  }
  [[nodiscard]] stored_picture picture(std::uint16_t pointer, int rows,
                                       int columns) const noexcept {
    return picture_behind(ram_, facts_.tiles, pointer, rows, columns);
  }
  [[nodiscard]] stored_picture ground() const noexcept {
    return picture(facts_.data_ground, ground_rows, view_columns);
  }
  [[nodiscard]] stored_picture mountains() const noexcept {
    return picture(facts_.data_mountains, mountain_rows, view_columns);
  }
  [[nodiscard]] stored_picture sun() const noexcept {
    return picture(facts_.data_sun, sun_side,
                   sun_side / static_cast<int>(tile_side));
  }
  void put(const stored_picture& what, unsigned left, unsigned top,
           std::span<std::uint8_t> out) const noexcept {
    each_pixel(ram_, what, [&](unsigned x, unsigned y, street_color pixel) {
      if (pixel < wall_see_through && left + x < backdrop_rows &&
          top + y < backdrop_rows) {
        out[(std::size_t{top + y} * backdrop_rows) + left + x] =
            static_cast<std::uint8_t>(pixel);
      }
    });
  }
  void mark(const stored_picture& what, unsigned middle, unsigned top,
            sky_mark& out) const noexcept {
    if (what.rows == 0) {
      return;
    }
    out.middle = static_cast<std::uint16_t>(middle);
    out.top = static_cast<std::uint8_t>(top);
    out.rows = static_cast<std::uint8_t>(what.rows);
    out.columns =
        static_cast<std::uint8_t>(what.columns * static_cast<int>(tile_side));
    each_pixel(ram_, what, [&](unsigned x, unsigned y, street_color pixel) {
      out.pixels[(std::size_t{y} * out.columns) + x] = pixel;
    });
  }

  const scene_memory& ram_;
  const street_facts& facts_;
  const street_tables& tables_;
};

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
  const view_program* program = view_program_of(box);
  if (program == nullptr) {
    return out;
  }
  const street_facts& facts = program->street;
  const program_profile& profile = facts.profile;
  const scene_memory ram = view_memory_of(box, *program);
  const std::uint8_t mode = ram.data(profile.data_game_mode);
  if (mode != profile.mode_adventure && mode != profile.mode_travel) {
    return out;
  }
  // A program with more than one kind of view says which it has up; and the
  // overland's own is another screen, unless its area says to draw it as a
  // street. The others have that word for every area, and no area while the
  // titles are up.
  const bool grid = profile.data_view_kind != 0 &&
                    ram.data(profile.data_view_kind) == profile.view_kind_grid;
  if (!grid &&
      (area_field(ram, profile, profile.area_shown_in_3d) == 0 ||
       (profile.data_view_kind == 0 && ram.data(profile.data_area_id) == 0))) {
    return out;
  }
  const std::uint8_t x = ram.data(profile.data_party_x);
  const std::uint8_t y = ram.data(profile.data_party_y);
  const std::uint8_t facing = ram.data(profile.data_party_facing);
  if (x >= map_side || y >= map_side || facing > 6 || (facing & 1U) != 0 ||
      !street_tables(ram, facts).there()) {
    return out;
  }
  out.up = true;
  out.party = {.x = static_cast<std::uint8_t>(x + street_margin),
               .y = static_cast<std::uint8_t>(y + street_margin),
               .facing = facing};
  out.figure = ram.data(facts.data_figure_up) != 0;
  out.picture = ram.data(facts.data_picture_up) != 0;
  return out;
}

void read_street(const machine& box, street& out) noexcept {
  const view_program* program = view_program_of(box);
  if (program == nullptr) {
    return;
  }
  const street_facts& facts = program->street;
  const scene_memory ram = view_memory_of(box, *program);
  const street_tables tables(ram, facts);
  const backdrop_maker behind(ram, facts, tables);
  const int party_x = ram.data(facts.profile.data_party_x);
  const int party_y = ram.data(facts.profile.data_party_y);
  out.backdrop.roofed = behind.paint(party_x, party_y, out.backdrop.pixels);
  behind.mark_sky(party_x, party_y, out.backdrop);
  const framebuffer& display = box.display();
  out.colors.fill({});
  std::ranges::copy(display.palette().first(display.colors()),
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
  const view_program* program = view_program_of(box);
  if (program == nullptr) {
    std::ranges::fill(out.first(street_window_pixels), std::uint8_t{0});
    return;
  }
  const scene_memory ram = view_memory_of(box, *program);
  const street_tables tables(ram, program->street);
  const backdrop_maker behind(ram, program->street, tables);
  const int party_x = at.x - int{street_margin};
  const int party_y = at.y - int{street_margin};
  out = out.first(street_window_pixels);
  (void)behind.paint(party_x, party_y, out);
  behind.paint_ahead(party_x, party_y, at.facing, out);
  if (!tables.there()) {
    return;
  }
  const view_maker make{.from = tables, .out = out, .ahead = at.facing};
  const view_maker::spot here{.x = party_x, .y = party_y};
  make.far_rank(view_maker::moved(here, at.facing, 2));
  make.rank(view_maker::moved(here, at.facing, 1), 2, 3, mid_ahead, mid_left,
            mid_right);
  make.rank(here, 1, 7, near_ahead, near_left, near_right);
}

}  // namespace amberfolio::machine
