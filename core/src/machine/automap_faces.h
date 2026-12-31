// SPDX-License-Identifier: AGPL-3.0-only
//
// What the automap panel and the scene read share about an interior map:
// the format of the program's four map planes, which faces are doors, what
// the party can see from where it stands, and what a map is called.
//
// **Why it is here and not in `seam_automap.cpp`.** The panel draws these
// answers and the scene read (`machine/scene.h`, #520) says them in words.
// A player who hears "door ahead" and a player who sees a yellow leaf ahead
// must be looking at the same answer, so the rule is one function both of
// them call rather than two that agree today.
//
// None of it reads the machine. The seam reads the map through the bus and
// the scene read reads it out of RAM; both hand the 1,024 bytes over here,
// with the three wall-set block numbers the door table is keyed on, and
// everything below is arithmetic on what it was handed.
//
// The facts are `docs/seams.md` §10's (the automap panel): addresses,
// offsets and a format description. No byte of the program is here.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/automap.h"

namespace amberfolio::machine::map_format {

// --- The map's format ------------------------------------------------------

/// The map is four 256-byte planes. Plane 0's high and low nibbles are the
/// north and east wall faces of cell `y * 16 + x`; plane 1's are south and
/// west; plane 3 holds two bits per face saying what kind of face it is.
inline constexpr std::uint16_t plane_bytes = 0x100;
inline constexpr std::uint16_t map_bytes = 4 * plane_bytes;
inline constexpr std::uint16_t faces_ns = 0;
inline constexpr std::uint16_t faces_sw = plane_bytes;
inline constexpr std::uint16_t face_styles = 3 * plane_bytes;

using grid = std::array<std::uint8_t, map_bytes>;

/// The four wall faces of a cell, in the order the format numbers them.
/// The same numbers the party's facing byte uses, which is what makes
/// "the face ahead of the party" a lookup rather than a conversion.
inline constexpr unsigned lane_north = 0;
inline constexpr unsigned lane_east = 2;
inline constexpr unsigned lane_south = 4;
inline constexpr unsigned lane_west = 6;
inline constexpr std::array<unsigned, 4> lanes{lane_north, lane_east,
                                               lane_south, lane_west};

/// One step in each lane's direction. A property of the format's own
/// numbering, above, and confirmed against the facing values recorded in
/// `docs/playable.md`: y grows southward.
struct step {
  int dx;
  int dy;
};
[[nodiscard]] constexpr step step_of(unsigned lane) noexcept {
  switch (lane & 7U) {
    case lane_north:
      return {.dx = 0, .dy = -1};
    case lane_east:
      return {.dx = 1, .dy = 0};
    case lane_south:
      return {.dx = 0, .dy = 1};
    default:
      return {.dx = -1, .dy = 0};
  }
}

/// The lane on the other side of a border.
[[nodiscard]] constexpr unsigned opposite(unsigned lane) noexcept {
  return (lane + 4U) & 7U;
}

/// What plane 3's two bits say about a face that exists at all: solid, a
/// way through, or a door that is shut (2 and 3 both). Which *passable*
/// faces are doors is not in this grid at all — see `door_kinds()`.
inline constexpr std::uint8_t face_solid = 0;
inline constexpr std::uint8_t face_passable = 1;
inline constexpr std::uint8_t face_shut_door = 2;

/// The grid's side as a signed number, because every coordinate that has
/// to be bounds-checked is one a step could have taken off the edge.
inline constexpr int map_side = static_cast<int>(automap_map_side);

[[nodiscard]] constexpr bool on_map(int x, int y) noexcept {
  return x >= 0 && x < map_side && y >= 0 && y < map_side;
}

[[nodiscard]] unsigned cell_of(unsigned x, unsigned y) noexcept;

/// The wall-face nibble of one lane of one cell. Zero is "no face here".
[[nodiscard]] std::uint8_t face_of(const grid& map, unsigned x, unsigned y,
                                   unsigned lane) noexcept;

/// The two style bits of one lane of one cell. Only meaningful where the
/// face nibble above is non-zero.
[[nodiscard]] std::uint8_t style_of(const grid& map, unsigned x, unsigned y,
                                    unsigned lane) noexcept;

// --- Which wall faces are doors (M5-E2a) -----------------------------------

/// What `wall_set_block` answers when the loader filled a slot from a
/// multi-block load and cannot say which block a row came from — the same
/// value the loader itself stamps.
inline constexpr std::uint16_t wall_set_unknown = 0xFFFF;

/// The wall-set descriptor in the data segment (the profile's
/// `data_wall_set`): which WALLDEF block is loaded in each of the three
/// slots, a word per slot at a stride of four from it (slot 1 at `+4`).
/// Slot 1 serves wall faces 1 to 5, slot 2 serves 6 to 10, slot 3 serves
/// 11 to 15.
inline constexpr std::uint16_t wall_set_stride = 4;
inline constexpr unsigned wall_set_slots = 3;
inline constexpr unsigned wall_faces_per_slot = 5;

/// The three slots' block numbers as the program keeps them, slot 1 first.
using wall_set_blocks = std::array<std::uint16_t, wall_set_slots>;

/// The block serving wall face `nibble`, or `wall_set_unknown` — for a
/// nibble that is not a wall face, and for a slot whose word is not a
/// block number.
[[nodiscard]] std::uint16_t block_serving(const wall_set_blocks& blocks,
                                          std::uint8_t nibble) noexcept;

/// The two sources' answers, kept apart (#268): kinds seen shut on this
/// map, and kinds the shipped table names for the wall sets it has
/// loaded. A door is a door whichever named it; what wants them apart is
/// a person asking why a leaf is there.
struct door_evidence {
  std::uint16_t seen{};
  std::uint16_t from_table{};

  [[nodiscard]] std::uint16_t either() const noexcept {
    return static_cast<std::uint16_t>(seen | from_table);
  }
};

// --- Whose places (#555) ---------------------------------------------------

/// One program's tables of places: which WALLDEF blocks hold door
/// graphics, what its maps are called, and the lairs its wilderness grids
/// are divided into. They are keyed by the disk and area numbers the
/// program uses, which another program numbers its own maps with too, so a
/// table is only ever consulted for the program it was measured on.
struct place_tables;

/// Pool of Radiance's: measured (`docs/seams.md` §10, the automap).
[[nodiscard]] const place_tables& pool_of_radiance_places() noexcept;

/// Curse of the Azure Bonds': its door graphics, measured the same way,
/// and its maps' names, a public walkthrough's (`docs/seams.md` §10, the
/// automap). No sub-maps and no lairs; a grid with no name is `AREA <n>`.
[[nodiscard]] const place_tables& curse_of_the_azure_bonds_places() noexcept;

/// Secret of the Silver Blades': its maps' names, a public walkthrough's
/// (`docs/seams.md` §10, the automap), and no door graphics measured, so a
/// door is what the map itself says: the kinds it has shut somewhere, or,
/// on a map with none shut, every way through. No sub-maps and no lairs.
[[nodiscard]] const place_tables& secret_of_the_silver_blades_places() noexcept;

/// Pools of Darkness': its maps' names, by the script block that is its
/// area id, and its door graphics by whole WALLDEF block, since a block
/// fills every slot there (`docs/seams.md` §10, the automap). The program
/// keeps no disk number; its disk is 1.
[[nodiscard]] const place_tables& pools_of_darkness_places() noexcept;

/// Champions of Krynn's: its maps' names, its door graphics by (disk,
/// block, row) as Curse's are, and the areas that are pictures or pages.
[[nodiscard]] const place_tables& champions_of_krynn_places() noexcept;

/// Death Knights of Krynn's: its maps' names, by disk and script block.
[[nodiscard]] const place_tables& death_knights_of_krynn_places() noexcept;

/// Gateway to the Savage Frontier's: its maps' names, by disk and script
/// block, and its door graphics by (disk, block, row) as Curse's are.
[[nodiscard]] const place_tables&
gateway_to_the_savage_frontier_places() noexcept;

/// Treasures of the Savage Frontier's: its maps by script block, its wall
/// sets three to a map.
[[nodiscard]] const place_tables&
treasures_of_the_savage_frontier_places() noexcept;

/// Which wall faces of this map are doors: its own shut faces, and the
/// table's answer for the wall sets loaded with it, or for the area.
[[nodiscard]] door_evidence door_kinds(const place_tables& places,
                                       const grid& map, std::uint8_t disk,
                                       std::uint8_t area,
                                       const wall_set_blocks& blocks) noexcept;

/// Which wall faces are doors where square (x, y) is. `loaded`, what
/// `door_kinds` says of the wall sets loaded now, but on a grid whose script
/// hangs other sets on the far side of a threshold: there a square's doors
/// are its own side's, wherever the party stands.
[[nodiscard]] std::uint16_t doors_at(const place_tables& places,
                                     std::uint8_t disk, std::uint8_t area,
                                     unsigned x, unsigned y,
                                     std::uint16_t loaded) noexcept;

/// Make solid, in a copy of the map, the ways through that a player sees as
/// a wall and that the area's script asks about (`area_faces::walls`).
void hang_walls(const place_tables& places, std::uint8_t disk,
                std::uint8_t area, grid& map) noexcept;

/// What one border between two cells is, as the panel draws it and the
/// scene read says it.
enum class border_kind : std::uint8_t {
  /// No face on either side: nothing there.
  open,
  /// A face that is solid.
  wall,
  /// A face that is a way through and that no rule calls a door.
  passage,
  /// A door, shut or not.
  door,
};

struct border {
  border_kind kind{border_kind::open};
  /// Whether a door is shut. Only ever true for a door.
  bool shut{false};
  /// The wall-face nibble that decides the border's look: the near face
  /// when there is one, else the far one. Zero for an open border.
  std::uint8_t face{};
  /// Which of the four rules made it a door (#268). Only meaningful for
  /// a door.
  automap_door_evidence why{automap_door_evidence::shut};
};

/// The border on `lane` of cell (x, y), from both sides of it.
///
/// A border's wall is often recorded on one side only, so a cell with no
/// face of its own borrows the far cell's. The near face decides when
/// there is one, exactly as the program's own movement and 3D view
/// decide, with one exception: a **shut** door on the far side is a shut
/// door, because being shut is a property of the border rather than of a
/// side. An off-map neighbour contributes nothing — the coordinates do
/// not wrap here, because a map whose edge borrowed the opposite edge's
/// walls would describe a border nobody can stand at.
///
/// `doors` is `door_kinds().either()` and `seen` its `seen` half.
[[nodiscard]] border border_of(const grid& map, unsigned x, unsigned y,
                               unsigned lane, std::uint16_t doors,
                               std::uint16_t seen) noexcept;

/// The border on `lane` of square (x, y) of a numbered page (#609,
/// `automap_map_kind::numbered`), x and y within the page: the border of
/// the stored square the party stood on there, on the stored lane the
/// script's turns bring round to `lane`, by `border_of`. A face the map has
/// solid that the party was seen to cross there is a door
/// (`automap_door_evidence::walked`): the script carried the party through
/// it. Meaningful only for a square the page has seen.
[[nodiscard]] border numbered_border_of(const grid& map,
                                        const automap_record& page, unsigned x,
                                        unsigned y, unsigned lane,
                                        std::uint16_t doors,
                                        std::uint16_t seen) noexcept;

/// The lane a stored lane is on once a script's numbering has turned it
/// `turns` quarter turns, and back.
[[nodiscard]] constexpr unsigned numbered_lane(unsigned stored_lane,
                                               unsigned turns) noexcept {
  return (stored_lane + (2U * turns)) & 7U;
}
[[nodiscard]] constexpr unsigned stored_lane(unsigned numbered,
                                             unsigned turns) noexcept {
  return (numbered + 8U - ((2U * turns) & 7U)) & 7U;
}

// --- What the party can see ------------------------------------------------

/// How far ahead sight carries: the cell the party is on and two more,
/// which is what the 3D view in front of it shows.
inline constexpr unsigned sight_depth = 3;

/// The most cells one look can see: at each depth the cell ahead and the
/// two beside it.
inline constexpr std::size_t sight_cells_max = std::size_t{sight_depth} * 3;

struct sight_cell {
  std::uint8_t x{};
  std::uint8_t y{};
};

/// The cells the party sees from (x, y) facing `facing` (a lane): its own
/// cell, the cells beside it that nothing blocks, and the same again for
/// as far ahead as sight carries. Into `out`, nearest first, the cells at
/// each depth in the order ahead, left, right; answers how many.
///
/// Sight crosses a border only where **both** faces are absent. Absent,
/// not passable: a doorway that is permanently open in the data is still
/// something the party has to walk through before it can say what is on
/// the other side, and seeing through them revealed the insides of
/// buildings from the street. Both faces, not the near one: the data
/// often records a border's wall on one side only.
///
/// Sight does not wrap. The program's coordinates do — the grid is a
/// torus — but a view that wrapped would name disconnected cells on the
/// opposite edge.
std::size_t sight_from(const grid& map, unsigned x, unsigned y, unsigned facing,
                       std::span<sight_cell, sight_cells_max> out) noexcept;

// --- What a map is called (M5-E2b) -----------------------------------------

/// Where `zone_label` puts the name of a map the table has no row for.
inline constexpr std::size_t zone_fallback_bytes = 8;
using zone_fallback = std::array<char, zone_fallback_bytes>;

/// `|` in a label is a soft break: where the panel's eight-column band may
/// break a word too wide for it. It is not a character of the name.
inline constexpr char soft_break = '|';

/// `AREA <n>`, the label of a map with no name, written into `fallback` so
/// the view always names storage that outlives it.
[[nodiscard]] std::string_view area_label(std::uint8_t area,
                                          zone_fallback& fallback) noexcept;

/// Where the party stands on the loaded map, for a map that holds more
/// than one place: the wilderness areas' grids are each several lairs,
/// told apart by the walls between them. No map (the overland) is a
/// place nowhere on a grid.
struct zone_place {
  const grid* map{};
  std::uint8_t x{};
  std::uint8_t y{};
  /// The level, in an area that keeps one (`area_keeps_levels`): each of
  /// its levels is named on its own. Zero elsewhere.
  std::uint8_t level{};
};

/// The area a map is kept under: the area itself, but for a script that
/// carries on in another's place on the same grid (Pools of Darkness),
/// whose map is that place's. `geo` is the loaded geometry block.
[[nodiscard]] std::uint8_t place_area(const place_tables& places,
                                      std::uint8_t disk, std::uint8_t area,
                                      std::uint8_t geo) noexcept;

/// Whether an area is a menu under a picture: the grid and the square in
/// memory are the last place's, and the party is on neither.
[[nodiscard]] bool area_is_a_menu(const place_tables& places, std::uint8_t disk,
                                  std::uint8_t area) noexcept;

/// Whether an area's script runs several levels on its one grid and numbers
/// each from the same square, so that the level the program keeps
/// (`program_profile::area_level`) is part of a map's identity there (#652,
/// the mine's areas on Secret of the Silver Blades).
[[nodiscard]] bool area_keeps_levels(const place_tables& places,
                                     std::uint8_t disk,
                                     std::uint8_t area) noexcept;

/// The label for a map, or `area_label` where the table has no row. `geo` is
/// the loaded geometry block, which names the few sub-maps that
/// are a place of their own; pass zero where there is none (the overland).
[[nodiscard]] std::string_view zone_label(const place_tables& places,
                                          std::uint8_t disk, std::uint8_t area,
                                          std::uint8_t geo,
                                          const zone_place& where,
                                          zone_fallback& fallback) noexcept;

/// One flag per square of a map, by `cell_of`.
using place_squares =
    std::array<bool, std::size_t{automap_map_side} * automap_map_side>;

/// The squares of the loaded map that are the place the party is in: on a
/// wilderness area's grid, the lair it is standing in, and everywhere
/// else, every square. What has been explored of the other lairs is kept
/// but not shown, because it is somewhere else that happens to share a
/// grid; a region `zone_label` cannot name is shown whole, as before.
[[nodiscard]] place_squares place_of(const place_tables& places,
                                     std::uint8_t disk, std::uint8_t area,
                                     std::uint8_t geo,
                                     const zone_place& where) noexcept;

}  // namespace amberfolio::machine::map_format
