// SPDX-License-Identifier: AGPL-3.0-only
//
// wide_field.h has the design, and what each rule was measured on is in
// `docs/hosts.md` §13 and `docs/explored-overlay.md` §2.
//
// A frame is taken in three steps: draw the field from memory, the window
// and what is beside it in one piece; compare the window of it with the
// window on the screen, square by square; and paint the sides, leave them
// as they were, or answer that this is no field.

#include "amberfolio/machine/wide_field.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/scene.h"
#include "amberfolio/machine/seam.h"
#include "automap_overland.h"
#include "field_facts.h"
#include "scene_parts.h"
#include "seam_builtin.h"

namespace amberfolio::machine {
namespace {

/// The program this file's facts are about (program_profile.h), and only
/// it.
constexpr const program_profile& profile = pool_of_radiance;
namespace facts = pool_of_radiance_fields;

// ---------------------------------------------------------------------------
// The facts, those field_facts.h does not share
// ---------------------------------------------------------------------------

/// **The squares' pictures**: two banks of up to 128, each behind a far
/// pointer, and bit 7 of a picture's number says which. A picture is 24 rows
/// of three columns of eight pixels, each column a byte a plane, plane 0
/// first. The window painter takes the overland's from the terrain number
/// less one, and a fight's from the ground table as it is.
constexpr std::uint16_t data_square_banks = 0x5E52;
constexpr std::uint8_t second_bank = 0x80;
constexpr std::uint32_t bank_header = 0x17;
constexpr std::uint8_t planes = 4;
constexpr unsigned square_bytes = 3 * planes * field_square;

/// **The special squares**: nine places on the overland whose terrain the
/// window painter replaces, a later one over an earlier. Six bytes each,
/// counted from one: the column of the terrain table, the row, and the
/// terrain number there instead. Which are in force is `special_in_force`'s.
constexpr std::uint16_t data_special_squares = 0x0C30;
constexpr std::uint16_t special_stride = 6;
constexpr std::uint16_t special_row = 2;
constexpr std::uint16_t special_terrain = 4;
constexpr unsigned special_last = 9;
constexpr std::uint32_t area_record_reach = 0x3A6;

/// **The figures' pictures**: a far pointer a picture, eight bytes a slot,
/// the standing pose first and the striking one after it. Behind it a
/// header — rows, columns of eight pixels, the bytes of it, a far pointer
/// to its mask — and the pixels, laid out as a square's are. The mask is a
/// byte a column, and its set bits are where the ground stays.
constexpr std::uint16_t data_figure_pictures = 0x5E5A;
constexpr std::uint16_t figure_slot_stride = 8;
constexpr std::uint32_t picture_columns = 2;
constexpr std::uint32_t picture_bytes = 0x11;
constexpr std::uint32_t picture_mask = 0x13;
constexpr std::uint32_t picture_pixels = 0x17;
constexpr int picture_rows_max = 3 * field_square;
constexpr int picture_columns_max = 9;

/// The marker under the figure whose turn it is, or that is aimed at.
constexpr std::uint8_t marker_slot = 0x19;

/// In a figure's record: its picture's slot, and a far pointer to what it
/// is doing in this fight, where the way it faces is. The pictures face one
/// way, and the four facings from `facing_mirrored` on are drawn mirrored.
constexpr std::uint16_t record_picture_slot = 0xBF;
constexpr std::uint16_t record_action = 0x108;
constexpr std::uint16_t action_facing = 9;
constexpr std::uint8_t facing_mirrored = 4;

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------
//
// Everything here is eight pixels at a time: a byte of every plane. Squares
// are three such blocks across, the windows begin on a whole one, and the
// program's own drawing and the fog's put them there whole.

constexpr unsigned block = 8;
constexpr int square_blocks = static_cast<int>(field_square / block);
constexpr int square_rows = static_cast<int>(field_square);

/// The squares drawn each side of a window: two and the edge of a third
/// are shown.
constexpr int squares_beside = 3;
constexpr unsigned field_edge = squares_beside * field_square;

/// Eight pixels, leftmost first, as one word. What it is used for does not
/// depend on which end of the word the first is.
using pixels8 = std::uint64_t;
/// Times this, eight pixels of 0 or 1 are eight of no plane or of all.
constexpr pixels8 every_plane = 0x0F;

[[nodiscard]] pixels8 load(std::span<const std::uint8_t, block> from) noexcept {
  std::array<std::uint8_t, block> bytes{};
  std::ranges::copy(from, bytes.begin());
  return std::bit_cast<pixels8>(bytes);
}

/// A byte of a plane as eight pixels of 0 or 1, and the same mirrored.
struct bit_pixels {
  std::array<pixels8, 256> plain{};
  std::array<pixels8, 256> mirrored{};
};
constexpr bit_pixels spread = [] {
  bit_pixels out{};
  for (unsigned byte = 0; byte < 256; ++byte) {
    std::array<std::uint8_t, block> pixels{};
    std::array<std::uint8_t, block> back{};
    for (unsigned i = 0; i < block; ++i) {
      const auto bit =
          static_cast<std::uint8_t>((byte >> (block - 1 - i)) & 1U);
      pixels.at(i) = bit;
      back.at(block - 1 - i) = bit;
    }
    out.plain.at(byte) = std::bit_cast<pixels8>(pixels);
    out.mirrored.at(byte) = std::bit_cast<pixels8>(back);
  }
  return out;
}();

/// The field round a window, `stride` pixels to a row, with the window's
/// own first square `squares_beside` in.
struct surface {
  std::span<std::uint8_t> pixels;
  unsigned stride{};
  /// Of the window, in squares; there are as many rows of them.
  int side{};

  /// The eight pixels at a block and a pixel row counted from the window's
  /// corner; none when that is off the surface.
  [[nodiscard]] std::span<std::uint8_t> at(int column, int row) const noexcept {
    const int across = column + (squares_beside * square_blocks);
    const int blocks = (side + (2 * squares_beside)) * square_blocks;
    if (across < 0 || across >= blocks || row < 0 ||
        row >= side * square_rows) {
      return {};
    }
    return pixels.subspan((static_cast<std::size_t>(row) * stride) +
                              (static_cast<std::size_t>(across) * block),
                          block);
  }

  void put(int column, int row, pixels8 kept, pixels8 colour) const noexcept {
    const std::span<std::uint8_t> to = at(column, row);
    if (!to.empty()) {
      std::ranges::copy(std::bit_cast<std::array<std::uint8_t, block>>(
                            (load(to.first<block>()) & kept) | colour),
                        to.begin());
    }
  }
};

/// The eight pixels of a fogged square that the fog leaves, by the parity
/// of the row. A window is at an even place on the screen and every block
/// at an even one in it.
[[nodiscard]] constexpr pixels8 fog_leaves(int row) noexcept {
  static_assert(overland_fog_colour == 0);
  std::array<std::uint8_t, block> left{};
  for (unsigned i = 0; i < block; ++i) {
    left.at(i) =
        overland_fog_covers(i, static_cast<unsigned>(row)) ? 0x00 : 0xFF;
  }
  return std::bit_cast<pixels8>(left);
}

/// A picture in memory, checked: every byte of it is there.
struct picture {
  std::uint32_t pixels{};
  /// Zero: it covers whatever it is drawn on.
  std::uint32_t mask{};
  int rows{};
  /// Blocks across.
  int columns{};
};

/// Draw `what` with its top left at this square of the window.
void draw(const scene_memory& m, const picture& what, bool mirrored, int x,
          int y, const surface& to) noexcept {
  const std::array<pixels8, 256>& bits =
      mirrored ? spread.mirrored : spread.plain;
  std::uint32_t pixels = what.pixels;
  std::uint32_t mask = what.mask;
  for (int row = 0; row < what.rows; ++row) {
    for (int i = 0; i < what.columns; ++i) {
      pixels8 colour = 0;
      for (unsigned plane = 0; plane < planes; ++plane) {
        colour |= bits.at(m.at(pixels++)) << plane;
      }
      const pixels8 kept =
          what.mask == 0 ? 0 : bits.at(m.at(mask++)) * every_plane;
      to.put((x * square_blocks) + (mirrored ? what.columns - 1 - i : i),
             (y * square_rows) + row, kept, colour);
    }
  }
}

/// Copy the square at (x, y) of the window.
void copy_square(int x, int y, const surface& from,
                 const surface& to) noexcept {
  for (int row = 0; row < square_rows; ++row) {
    for (int i = 0; i < square_blocks; ++i) {
      const int column = (x * square_blocks) + i;
      const int line = (y * square_rows) + row;
      const std::span<std::uint8_t> pixels = from.at(column, line);
      if (!pixels.empty()) {
        to.put(column, line, 0, load(pixels.first<block>()));
      }
    }
  }
}

/// Draw the square at (x, y) of the window as the picture of this number.
/// False when its bank is not where it can be read.
[[nodiscard]] bool draw_square(const scene_memory& m, std::uint8_t number,
                               int x, int y, const surface& to) noexcept {
  const bool second = (number & second_bank) != 0;
  const std::uint32_t at =
      bank_header +
      ((number & static_cast<std::uint32_t>(~second_bank)) * square_bytes);
  const std::uint32_t bank =
      m.follow(static_cast<std::uint16_t>(data_square_banks + (second ? 4 : 0)),
               at + square_bytes);
  if (bank == 0) {
    return false;
  }
  draw(m,
       {.pixels = bank + at,
        .mask = 0,
        .rows = square_rows,
        .columns = square_blocks},
       false, x, y, to);
  return true;
}

/// The standing picture in a slot; no rows when it is not one.
[[nodiscard]] picture figure_picture(const scene_memory& m,
                                     std::uint8_t slot) noexcept {
  const auto entry = static_cast<std::uint16_t>(data_figure_pictures +
                                                (slot * figure_slot_stride));
  std::uint32_t at = m.follow(entry, picture_pixels);
  if (at == 0) {
    return {};
  }
  const int rows = m.word_at(at);
  const int columns = m.word_at(at + picture_columns);
  const int blocks = rows * columns;
  const std::uint16_t bytes = m.word_at(at + picture_bytes);
  if (rows == 0 || rows > picture_rows_max || columns == 0 ||
      columns > picture_columns_max || bytes != blocks * int{planes}) {
    return {};
  }
  at = m.follow(entry, picture_pixels + bytes);
  const std::uint32_t mask =
      m.far_at(at + picture_mask, static_cast<std::uint32_t>(blocks));
  if (at == 0 || mask == 0) {
    return {};
  }
  return {.pixels = at + picture_pixels,
          .mask = mask,
          .rows = rows,
          .columns = columns};
}

// ---------------------------------------------------------------------------
// The overland
// ---------------------------------------------------------------------------

/// The travel view as the program's numbers have it.
struct overland_numbers {
  std::uint8_t disk{};
  std::uint8_t area{};
  std::uint32_t record{};
  int bias{};
  explored_window origin{};
  /// The party's square in the window, `row * 5 + column`.
  int party{};
};

[[nodiscard]] bool read_overland(const scene_memory& m,
                                 overland_numbers& out) noexcept {
  const std::uint8_t kind = m.data(profile.data_view_kind);
  if (m.data(profile.data_game_mode) != profile.mode_travel ||
      kind < profile.view_kind_first_overland ||
      kind > profile.view_kind_last_overland ||
      m.data(profile.data_in_transition) != 0) {
    return false;
  }
  out.disk = m.data(profile.data_disk_number);
  out.area = m.data(profile.data_area_id);
  out.record = m.follow(profile.data_area_record, area_record_reach);
  if (out.record == 0 || !overland_area_settled(kind, out.disk, out.area) ||
      m.word_at(out.record + profile.area_shown_in_3d) != 0) {
    return false;
  }
  const std::uint16_t column =
      m.word_at(out.record + profile.area_overland_column);
  const std::uint16_t row = m.word_at(out.record + profile.area_overland_row);
  if (column >= automap_overland_columns || row >= automap_overland_rows) {
    return false;
  }
  out.bias =
      m.data(static_cast<std::uint16_t>(profile.data_view_column_bias + kind));
  out.origin = explored_window_top_left(out.bias, column, row);
  const int across = out.bias + column - out.origin.col;
  const int down = row - out.origin.row;
  constexpr int side = static_cast<int>(explored_window_cells);
  if (across < 0 || across >= side || down < 0 || down >= side) {
    return false;
  }
  out.party = (down * side) + across;
  return true;
}

/// Whether the window painter puts this special square's terrain in. It asks
/// the area record, a word or a bit of one for each: what the party has done
/// there. The first two never are, and the sixth always.
[[nodiscard]] bool special_in_force(const scene_memory& m, std::uint32_t record,
                                    unsigned which) noexcept {
  switch (which) {
    case 3:
      return m.word_at(record + 0x318) != 0xFF;
    case 4:
      return m.word_at(record + 0x3A4) != 0 ||
             (m.word_at(record + 0x2F8) & 8U) != 0 ||
             m.word_at(record + 0x33E) == 0;
    case 5:
      return (m.word_at(record + 0x340) & 2U) == 0;
    case 6:
      return true;
    case 7:
      return (m.word_at(record + 0x340) & 1U) == 0;
    case 8:
    case 9:
      return m.word_at(record + 0x366) > 0xFD;
    default:
      return false;
  }
}

/// The terrain number the window painter draws at a square of the table.
[[nodiscard]] std::uint8_t terrain_at(const scene_memory& m,
                                      std::uint32_t record, int column,
                                      int row) noexcept {
  std::uint8_t terrain = m.data(static_cast<std::uint16_t>(
      facts::data_terrain + (row * facts::terrain_stride) + column));
  for (unsigned i = 1; i <= special_last; ++i) {
    const auto at =
        static_cast<std::uint16_t>(data_special_squares + (i * special_stride));
    if (int{m.data_word(at)} == column &&
        int{m.data_word(static_cast<std::uint16_t>(at + special_row))} == row &&
        special_in_force(m, record, i)) {
      terrain = m.data(static_cast<std::uint16_t>(at + special_terrain));
    }
  }
  return terrain;
}

/// Lay the fog over the square at (x, y) of the window.
void cover_square(int x, int y, const surface& to) noexcept {
  for (int row = 0; row < square_rows; ++row) {
    for (int i = 0; i < square_blocks; ++i) {
      to.put((x * square_blocks) + i, row + (y * square_rows), fog_leaves(row),
             0);
    }
  }
}

/// Draw the overland round the window. Columns the terrain table does not
/// have stay as they are: the program's window stops at its ends, and there
/// is nothing past them.
[[nodiscard]] bool draw_overland(const scene_memory& m,
                                 const overland_numbers& at, bool fogged,
                                 const automap_record* walked,
                                 const surface& to) noexcept {
  constexpr int side = static_cast<int>(explored_window_cells);
  for (int row = 0; row < side; ++row) {
    for (int column = -squares_beside; column < side + squares_beside;
         ++column) {
      const int table_column = at.origin.col + column;
      const int table_row = at.origin.row + row;
      if (table_column < 0 || table_column >= int{facts::terrain_stride}) {
        continue;
      }
      const auto number = static_cast<std::uint8_t>(
          terrain_at(m, at.record, table_column, table_row) - 1U);
      if (!draw_square(m, number, column, row, to)) {
        return false;
      }
      const bool beside = column < 0 || column >= side;
      if (fogged && beside &&
          (walked == nullptr ||
           overland_fogged(*walked, table_column - at.bias, table_row))) {
        cover_square(column, row, to);
      }
    }
  }
  return true;
}

// ---------------------------------------------------------------------------
// A fight
// ---------------------------------------------------------------------------

/// A figure the program draws: on the grid, and in the fight.
struct figure {
  int x{};
  int y{};
  shape_size size{};
  bool mirrored{};
  picture shown{};

  /// The squares it is on, and where each of them is.
  [[nodiscard]] int squares() const noexcept {
    return size.width * size.height;
  }
  [[nodiscard]] int x_of(int i) const noexcept { return x + (i % size.width); }
  [[nodiscard]] int y_of(int i) const noexcept { return y + (i / size.width); }
};

struct fight_numbers {
  std::uint32_t ground{};
  int x{};
  int y{};
  std::array<figure, scene_combatants_max> figures{};
  std::size_t count{};
};

/// The figure in a slot, if the program would draw it. Its drawing asks for
/// a shape, which the fallen and the fled have none of, and for the
/// record's in-the-fight byte, and for nothing else: a figure nobody can
/// see it draws like any other.
[[nodiscard]] bool read_figure(const scene_memory& m, unsigned slot,
                               figure& out) noexcept {
  const auto at = static_cast<std::uint16_t>(facts::data_slot_squares +
                                             (slot * slot_stride));
  const std::uint8_t shape =
      m.data(static_cast<std::uint16_t>(at + square_shape));
  if (shape == 0 || shape >= shapes.size()) {
    return false;
  }
  const std::uint32_t record =
      m.follow(static_cast<std::uint16_t>(facts::data_slot_records +
                                          (slot * slot_stride)),
               facts::record_bytes);
  if (record == 0 || m.at(record + profile.record_held) == 0) {
    return false;
  }
  const std::uint32_t action =
      m.far_at(record + record_action, action_facing + 1U);
  out.x = m.data(static_cast<std::uint16_t>(at + square_column));
  out.y = m.data(static_cast<std::uint16_t>(at + square_row));
  out.size = shapes.at(shape);
  out.mirrored = action != 0 && m.at(action + action_facing) >= facing_mirrored;
  out.shown = figure_picture(m, m.at(record + record_picture_slot));
  return out.shown.rows != 0;
}

[[nodiscard]] bool read_fight(const scene_memory& m,
                              fight_numbers& out) noexcept {
  if (m.data(profile.data_game_mode) != profile.mode_combat) {
    return false;
  }
  const std::uint32_t grid = m.follow(facts::data_combat_block, block_bytes);
  const unsigned slots = m.data(
      static_cast<std::uint16_t>(facts::data_slot_squares + square_shape));
  if (grid == 0 || slots == 0) {
    return false;
  }
  out.ground = grid + block_ground;
  out.x = m.at(grid + block_window_x);
  out.y = m.at(grid + block_window_y);
  if (out.x > window_x_max || out.y > window_y_max) {
    return false;
  }
  for (unsigned slot = 1; slot <= slots && out.count < out.figures.size();
       ++slot) {
    if (read_figure(m, slot, out.figures.at(out.count))) {
      ++out.count;
    }
  }
  return true;
}

/// Draw a fight's squares and figures round the window, as the program
/// draws the window's: every square's ground, and then the figures in the
/// order of their slots. `marked` has the marker between the two on every
/// square a figure is on.
[[nodiscard]] bool draw_fight(const scene_memory& m, const fight_numbers& at,
                              bool marked, const surface& to) noexcept {
  constexpr int side = scene_combat_side;
  constexpr int columns = scene_combat_columns;
  for (int row = 0; row < side; ++row) {
    for (int column = -squares_beside; column < side + squares_beside;
         ++column) {
      const int x = at.x + column;
      const std::uint8_t ground =
          x < 0 || x >= columns
              ? ground_off_grid
              : m.at(at.ground +
                     static_cast<std::uint32_t>(((at.y + row) * columns) + x));
      const std::uint8_t number = m.data(static_cast<std::uint16_t>(
          facts::data_ground_cost + (ground * ground_cost_stride) +
          ground_picture));
      if (!draw_square(m, number, column, row, to)) {
        return false;
      }
    }
  }
  const std::span<const figure> figures = std::span(at.figures).first(at.count);
  if (marked) {
    const picture marker = figure_picture(m, marker_slot);
    for (const figure& who : figures) {
      for (int i = 0; i < who.squares(); ++i) {
        draw(m, marker, false, who.x_of(i) - at.x, who.y_of(i) - at.y, to);
      }
    }
  }
  for (const figure& who : figures) {
    draw(m, who.shown, who.mirrored, who.x - at.x, who.y - at.y, to);
  }
  return true;
}

/// A figure half in the window has the marker under both halves of it: where
/// a square of one has it in the window, `lit`, take its others from the
/// field drawn with it everywhere.
void carry_marker(const fight_numbers& at, std::span<const bool> lit,
                  const surface& marked, const surface& drawn) noexcept {
  constexpr int side = scene_combat_side;
  const auto in_window = [](int x, int y) {
    return x >= 0 && x < side && y >= 0 && y < side;
  };
  for (const figure& who : std::span(at.figures).first(at.count)) {
    bool any = false;
    for (int i = 0; i < who.squares(); ++i) {
      const int x = who.x_of(i) - at.x;
      const int y = who.y_of(i) - at.y;
      const int index = (y * side) + x;
      any = any || (in_window(x, y) && lit[static_cast<std::size_t>(index)]);
    }
    for (int i = 0; any && i < who.squares(); ++i) {
      const int x = who.x_of(i) - at.x;
      const int y = who.y_of(i) - at.y;
      if (!in_window(x, y)) {
        copy_square(x, y, marked, drawn);
      }
    }
  }
}

// ---------------------------------------------------------------------------
// The window on the screen
// ---------------------------------------------------------------------------

/// Both windows are at (8, 8).
constexpr std::size_t window_corner = (std::size_t{8} * frame_width) + 8U;

/// How one square of the window on the screen stands to memory.
enum class standing : std::uint8_t {
  /// It is what memory says is there.
  current,
  /// It is that, with the marker.
  marked,
  /// Each block of it is either that or what was there when the sides were
  /// painted: the program has not drawn it again, or is at it. A frame can
  /// come anywhere in that, between two blocks of one row too.
  earlier,
  /// It is something else.
  foreign,
};

struct comparison {
  std::span<const std::uint8_t> frame;
  surface drawn;
  /// The same with the marker everywhere, or nothing.
  surface marked{};
  /// The window when the sides were painted, or nothing.
  std::span<const std::uint8_t> kept;
  /// Whether fog may be over what is drawn.
  bool fogged{};

  [[nodiscard]] pixels8 seen(int column, int row) const noexcept {
    return load(frame
                    .subspan(window_corner +
                             (static_cast<std::size_t>(row) * frame_width) +
                             (static_cast<std::size_t>(column) * block))
                    .first<block>());
  }
  /// Whether it is as it was when the sides were painted.
  [[nodiscard]] bool was(int column, int row, pixels8 now) const noexcept {
    return !kept.empty() &&
           now == load(kept.subspan(
                               (static_cast<std::size_t>(row) * fight_window) +
                               (static_cast<std::size_t>(column) * block))
                           .first<block>());
  }

  [[nodiscard]] standing of(int x, int y) const noexcept {
    bool is = true;
    bool lit = !marked.pixels.empty();
    bool known = true;
    for (int i = 0; known && i < square_rows * square_blocks; ++i) {
      const int column = (x * square_blocks) + (i % square_blocks);
      const int row = (y * square_rows) + (i / square_blocks);
      const pixels8 now = seen(column, row);
      const pixels8 said = load(drawn.at(column, row).first<block>());
      const bool plain =
          now == said || (fogged && now == (said & fog_leaves(row)));
      const bool with = !marked.pixels.empty() &&
                        now == load(marked.at(column, row).first<block>());
      is = is && plain;
      lit = lit && with;
      known = plain || with || was(column, row, now);
    }
    return !known ? standing::foreign
           : is   ? standing::current
           : lit  ? standing::marked
                  : standing::earlier;
  }

  /// Whether the whole square is as it was.
  [[nodiscard]] bool unmoved(int x, int y) const noexcept {
    for (int i = 0; i < square_rows * square_blocks; ++i) {
      const int column = (x * square_blocks) + (i % square_blocks);
      const int row = (y * square_rows) + (i / square_blocks);
      if (!was(column, row, seen(column, row))) {
        return false;
      }
    }
    return true;
  }
};

/// How many squares of a fight's window may be something else with the
/// window still a fight's: what flies through it, a figure in the middle of
/// a blow, a figure going down.
constexpr int effect_squares = 6;

/// How many of the overland's twenty-five may be something else with the
/// sides staying: an encounter stands its figure over the map, a few squares
/// of it, where a picture takes some of every square there is.
constexpr int figure_squares = 12;

/// How long a fight's sides are repeated beside a window that is neither
/// what memory says nor what it was: three quarters of a second.
constexpr unsigned longest_wait = 45;

[[nodiscard]] bool is_the_program(const machine& box) noexcept {
  return digest_is(box.seams().program(), profile.fingerprint);
}

[[nodiscard]] scene_memory memory_of(const machine& box) noexcept {
  return {box.memory().ram(),
          box.seams().image_base() + profile.dgroup_offset()};
}

/// Whether the two strips and the frame are as long as a window needs.
[[nodiscard]] bool fits(std::span<const std::uint8_t> frame,
                        const field_sides& out, unsigned window) noexcept {
  const std::size_t strip = std::size_t{field_side_width} * window;
  return frame.size() >= frame_pixels && out.left.size() == strip &&
         out.right.size() == strip;
}

}  // namespace

// ---------------------------------------------------------------------------
// The painter
// ---------------------------------------------------------------------------

void field_painter::forget() noexcept {
  kept_ = screen::none;
  waited_ = 0;
}

void field_painter::paint(screen which, std::span<const std::uint8_t> frame,
                          const field_sides& out) noexcept {
  static_assert(canvas_width == fight_window + (2 * field_edge));
  constexpr std::size_t unseen = field_edge - field_side_width;
  const std::size_t window =
      which == screen::overland ? overland_window : fight_window;
  for (std::size_t y = 0; y < window; ++y) {
    const auto row =
        std::span<const std::uint8_t>(drawn_).subspan(y * canvas_width);
    const auto side = static_cast<std::ptrdiff_t>(y * field_side_width);
    std::ranges::copy(row.subspan(unseen, field_side_width),
                      left_.begin() + side);
    std::ranges::copy(row.subspan(field_edge + window, field_side_width),
                      right_.begin() + side);
    std::ranges::copy(
        frame.subspan(window_corner + (y * frame_width), window),
        window_.begin() + static_cast<std::ptrdiff_t>(y * fight_window));
  }
  kept_ = which;
  waited_ = 0;
  repeat(out);
}

void field_painter::repeat(const field_sides& out) const noexcept {
  std::ranges::copy(std::span(left_).first(out.left.size()), out.left.begin());
  std::ranges::copy(std::span(right_).first(out.right.size()),
                    out.right.begin());
}

bool field_painter::repeat_if_unmoved(screen which,
                                      std::span<const std::uint8_t> frame,
                                      const field_sides& out) noexcept {
  const bool overland = which == screen::overland;
  const int side = overland ? int{explored_window_cells} : scene_combat_side;
  const comparison seen{.frame = frame, .drawn = {}, .kept = window_};
  int moved = 0;
  for (int i = 0; kept_ == which && i < side * side; ++i) {
    if (!(overland && i == party_) && !seen.unmoved(i % side, i / side)) {
      ++moved;
    }
  }
  if (kept_ != which || moved > (overland ? figure_squares : effect_squares)) {
    forget();
    return false;
  }
  repeat(out);
  return true;
}

bool field_painter::overland(const machine& box,
                             std::span<const std::uint8_t> frame,
                             const field_sides& out) noexcept {
  if (!is_the_program(box) || !fits(frame, out, overland_window)) {
    forget();
    return false;
  }
  constexpr int side = explored_window_cells;
  const scene_memory m = memory_of(box);
  const bool fogged = box.seams().armed(explored_seam().id);
  const surface drawn{.pixels = drawn_, .stride = canvas_width, .side = side};
  overland_numbers at;
  std::ranges::fill(drawn_, std::uint8_t{0});
  if (!read_overland(m, at) ||
      !draw_overland(m, at, fogged,
                     box.automap().find_overland(at.disk, at.area), drawn)) {
    return repeat_if_unmoved(screen::overland, frame, out);
  }

  const bool kept = kept_ == screen::overland;
  const comparison seen{.frame = frame,
                        .drawn = drawn,
                        .kept = kept ? std::span<const std::uint8_t>(window_)
                                     : std::span<const std::uint8_t>{},
                        .fogged = fogged};
  bool drawn_again = true;
  int foreign = 0;
  for (int i = 0; i < side * side; ++i) {
    // The party's icon is over its own square, and where the window does
    // not scroll, still over the one it left.
    if (i == at.party || (kept && i == party_)) {
      continue;
    }
    const standing square = seen.of(i % side, i / side);
    foreign += square == standing::foreign ? 1 : 0;
    drawn_again = drawn_again && square == standing::current;
  }
  if (foreign > (kept ? figure_squares : 0)) {
    forget();
    return false;
  }
  if (drawn_again) {
    party_ = at.party;
    paint(screen::overland, frame, out);
  } else {
    repeat(out);
  }
  return true;
}

bool field_painter::fight(const machine& box,
                          std::span<const std::uint8_t> frame,
                          const field_sides& out) noexcept {
  if (!is_the_program(box) || !fits(frame, out, fight_window)) {
    forget();
    return false;
  }
  constexpr int side = scene_combat_side;
  const scene_memory m = memory_of(box);
  const surface drawn{.pixels = drawn_, .stride = canvas_width, .side = side};
  const surface marked{.pixels = marked_, .stride = canvas_width, .side = side};
  fight_numbers at;
  if (!read_fight(m, at) || !draw_fight(m, at, false, drawn) ||
      !draw_fight(m, at, true, marked)) {
    return repeat_if_unmoved(screen::fight, frame, out);
  }

  const bool kept = kept_ == screen::fight;
  const comparison seen{.frame = frame,
                        .drawn = drawn,
                        .marked = marked,
                        .kept = kept ? std::span<const std::uint8_t>(window_)
                                     : std::span<const std::uint8_t>{}};
  std::array<bool, std::size_t{side} * side> lit{};
  int redrawn = 0;
  int earlier = 0;
  int foreign = 0;
  for (int i = 0; i < side * side; ++i) {
    const int x = i % side;
    const int y = i / side;
    const standing square = seen.of(x, y);
    lit.at(static_cast<std::size_t>(i)) = square == standing::marked;
    if (square == standing::earlier) {
      ++earlier;
    } else if (square == standing::foreign) {
      ++foreign;
    } else if (kept && !seen.unmoved(x, y)) {
      ++redrawn;
    }
  }
  // After a scroll the window goes up with the acting figure still where it
  // was, or in the middle of its step. A few squares that could be either
  // are not the old window then, when more could only be the new one.
  const bool scrolled = kept && (at.x != x_ || at.y != y_);
  if (earlier + foreign <= effect_squares &&
      (earlier == 0 || (scrolled && redrawn > earlier))) {
    carry_marker(at, lit, marked, drawn);
    x_ = at.x;
    y_ = at.y;
    paint(screen::fight, frame, out);
    return true;
  }
  // The window is being drawn, or what has moved in memory has not moved on
  // the screen: the sides belong to the window, and stay with it.
  if (foreign > effect_squares) {
    ++waited_;
  }
  if (!kept || waited_ > longest_wait) {
    forget();
    return false;
  }
  repeat(out);
  return true;
}

}  // namespace amberfolio::machine
