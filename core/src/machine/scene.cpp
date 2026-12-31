// SPDX-License-Identifier: AGPL-3.0-only
//
// The scene read (machine/scene.h, #520): the guards, the two screens, and
// the JSON a host is handed.

#include "amberfolio/machine/scene.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "automap_faces.h"
#include "dark_queen.h"
#include "dark_queen_scene.h"
#include "scene_parts.h"
#include "seam_builtin.h"
#include "tithe.h"
#include "tithe_scene.h"

namespace amberfolio::machine {
namespace {

// ---------------------------------------------------------------------------
// The facts
// ---------------------------------------------------------------------------
//
// The ones the automap and the explored overlay read too are the
// profile's (program_profile.h); the rest are this read's own. Each has
// its second route where it was first written down: `docs/seams.md` §10
// and `docs/explored-overlay.md` §2.

static_assert(scene_view_max == map_format::sight_cells_max);
static_assert(scene_map_max >= automap_map_cells);

/// How far into the current area record a read of the profile's members
/// reaches: the last byte of the word that says the wilderness is drawn in
/// 3D.
[[nodiscard]] constexpr std::uint16_t record_reach(
    const program_profile& profile) noexcept {
  return static_cast<std::uint16_t>(profile.area_shown_in_3d + 2);
}

/// **What the travel view's move step does with a terrain number**
/// (overlay 14 rel `0x0818`): a set it never steps onto, a set it steps
/// onto only when the party can cross a river, and everything else. The
/// numbers are the step's own; the second route is a party on water that
/// does not walk (`docs/explored-overlay.md` §4).
struct terrain_range {
  std::uint8_t first;
  std::uint8_t last;
};

constexpr std::array<terrain_range, 9> blocked_terrain{
    {{.first = 0x4E, .last = 0x4E},
     {.first = 0x7E, .last = 0x80},
     {.first = 0x82, .last = 0x84},
     {.first = 0xA8, .last = 0xAC},
     {.first = 0xAE, .last = 0xB3},
     {.first = 0xBC, .last = 0xBC},
     {.first = 0xDD, .last = 0xDE},
     {.first = 0xE1, .last = 0xE9},
     {.first = 0xF5, .last = 0xF5}}};
constexpr std::array<terrain_range, 2> river_terrain{
    {{.first = 0x66, .last = 0x6C}, {.first = 0x72, .last = 0x72}}};

[[nodiscard]] bool in(std::span<const terrain_range> ranges,
                      std::uint8_t terrain) noexcept {
  return std::ranges::any_of(ranges, [terrain](const terrain_range& range) {
    return terrain >= range.first && terrain <= range.last;
  });
}

[[nodiscard]] scene_move move_onto(std::uint8_t terrain) noexcept {
  if (in(blocked_terrain, terrain)) {
    return scene_move::blocked;
  }
  return in(river_terrain, terrain) ? scene_move::river : scene_move::open;
}

// --- The tactical grid -----------------------------------------------------
//
// The setup writes these and the drawing reads them, which is each one's
// second route; the round loop and the move step are the others named.

/// The figures (the row's `data_slot_records` and `data_slot_squares`): a
/// table of far pointers to their records, one-based, at a stride of four,
/// and beside it a table of their squares at the same stride: column, row,
/// the slot's own number, and its shape (zero: not on the grid). Slot 0's
/// shape byte is the number of slots.
constexpr std::uint16_t slot_stride = 4;
constexpr std::uint16_t square_column = 0;
constexpr std::uint16_t square_row = 1;
constexpr std::uint16_t square_shape = 3;

/// The four shapes: one square, the square and the one below it, the
/// square and the one east of it, and two by two.
struct shape_size {
  std::uint8_t width;
  std::uint8_t height;
};
constexpr std::array<shape_size, 5> shapes{{{.width = 0, .height = 0},
                                            {.width = 1, .height = 1},
                                            {.width = 1, .height = 2},
                                            {.width = 2, .height = 1},
                                            {.width = 2, .height = 2}}};

// In a fight the current member (the profile's) is whose turn it is: the
// round loop writes it and the spell aim reads it.

/// A figure's record: a Pascal name of up to fifteen letters at its start,
/// and (the row's, beside the profile's status, held, side and hit
/// points) whether the computer gives its orders and the armour class as
/// the program keeps it, sixty less the AC the sheet prints.
constexpr std::uint16_t record_name = 0x00;
constexpr int ac_base = 0x3C;

/// The fallen (the row's `data_bodies` and `data_body_count`): a count, and
/// seven bytes each in the table before it — the record's far pointer, the
/// column and row the body lies on, and the ground it covers. The program
/// adds one where a party member falls.
constexpr std::uint16_t body_stride = 7;
constexpr std::uint16_t body_column = 4;
constexpr std::uint16_t body_row = 5;
constexpr std::uint8_t bodies_max = 8;

/// The fight's block (the row's `data_combat_block`): a far pointer to it;
/// the window's top-left square at `+2` and `+3`; the ground, a byte a
/// square, fifty to a row, from `+7`. The scroll keeps the window's
/// top-left where the whole window is on the grid.
constexpr std::uint16_t block_window_x = 2;
constexpr std::uint16_t block_window_y = 3;
constexpr std::uint16_t block_ground = 7;
constexpr std::uint32_t block_bytes =
    block_ground + (scene_combat_columns * scene_combat_rows);
constexpr int window_x_max = scene_combat_columns - scene_combat_side;
constexpr int window_y_max = scene_combat_rows - scene_combat_side;

/// What a ground number costs to step onto (the row's `data_ground_cost`),
/// the first byte of four per number: the move step refuses a square that
/// costs more than the figure has left, and 0xFF is more than any figure
/// ever has. Ground 0 is off the grid, where the move step asks whether to
/// flee instead.
constexpr std::uint16_t ground_cost_stride = 4;
constexpr std::uint8_t cost_blocked = 0xFF;
constexpr std::uint8_t ground_off_grid = 0;

/// This read's facts about one program (#555): the shared ones through its
/// profile (program_profile.h) and the place tables (automap_faces.h), and
/// the ones only this read has. One row per program it reads.
struct scene_facts {
  const program_profile& profile;
  const map_format::place_tables& (*places)() noexcept;

  /// The overland terrain table: 36 rows at a stride of 44, three sixteen-
  /// column bands, one per wilderness area, at the per-view-kind column
  /// bias in the profile's byte table. Zero on a program whose travel
  /// view this read does not read.
  std::uint16_t data_terrain;
  std::uint16_t terrain_stride;

  /// The tactical grid's tables, the fallen and the fight's block.
  std::uint16_t data_slot_records;
  std::uint16_t data_slot_squares;
  std::uint16_t data_bodies;
  std::uint16_t data_body_count;
  std::uint16_t data_combat_block;
  std::uint16_t data_ground_cost;

  /// A record's length, and its two bytes this read has alone.
  std::uint16_t record_bytes;
  std::uint16_t record_computer;
  std::uint16_t record_ac;

  /// The aim bar's two frames while it waits for a key, from BP
  /// (seam_aim_watch.cpp has both routes). From target to target: the
  /// target's record, a far pointer, and the range it prints, a byte.
  /// Manual: the cursor's column and row (unless the data segment holds
  /// them, below), the range word, and the record the panel shows, a far
  /// pointer, zero for none.
  int target_record;
  int target_range;
  int manual_column;
  int manual_row;
  int manual_range;
  int manual_record;

  /// The overland journey, on a program whose travel mode is one: the
  /// word of the current area record that numbers the place the party is
  /// at, and the places by that number. Zero and empty on a program whose
  /// overland is the travel view above.
  std::uint16_t area_journey_place{};
  std::span<const std::string_view> journey_places{};

  /// The manual aim's cursor, on a program that keeps it in the data
  /// segment and not in the routine's frame: its column and its row. Zero
  /// where the frame holds it (`manual_column`, `manual_row`).
  std::uint16_t data_manual_column{};
  std::uint16_t data_manual_row{};

  /// From target to target, on a program whose routine is handed a square
  /// beside the record and may be handed no record at all: the square's
  /// column and row in the frame, from BP. Zero on a program whose target
  /// is always a figure.
  int target_column{};
  int target_row{};

  /// Whether a script that has no grid leaves the area record's geometry
  /// block zero: blocks are numbered from one, and a program that is in
  /// its adventuring mode while such a script runs has no square to say.
  bool geometry_says_a_grid_is_up{};

  /// The overland walked square by square on a picture, on a program whose
  /// overland is one: the area record's field that is 1 while it is up, and
  /// how many squares it is each way. The square is the profile's
  /// `area_overland_column` and `area_overland_row`, or where those are zero
  /// the party's own. Zero elsewhere.
  std::uint16_t area_overland_up{};
  std::uint8_t overland_columns{};
  std::uint8_t overland_rows{};
  /// Whether that overland is up in the adventuring mode, over a grid of
  /// its own (Treasures of the Savage Frontier).
  bool overland_is_adventuring{};

  /// The number of slots, where it is not slot 0's shape byte.
  std::uint16_t data_slots_used{};

  /// The overland walked on the map's own grid, in the adventuring mode: the
  /// area record's 3D word is zero while it is up, the planes are the
  /// ground's pictures and not walls, and the square is the party's.
  bool overland_on_the_grid{};

  /// Which byte of the square table's unused first entry counts the slots.
  std::uint16_t square_count{square_shape};

  [[nodiscard]] constexpr std::uint16_t data_slot_count() const noexcept {
    return data_slots_used != 0
               ? data_slots_used
               : static_cast<std::uint16_t>(data_slot_squares + square_count);
  }
  [[nodiscard]] constexpr int max_column_bias() const noexcept {
    return terrain_stride - 1;
  }
};

constexpr scene_facts pool_of_radiance_scene{
    .profile = pool_of_radiance,
    .places = &map_format::pool_of_radiance_places,
    .data_terrain = 0x3648,
    .terrain_stride = 0x2C,
    .data_slot_records = 0x65B9,
    .data_slot_squares = 0x5F27,
    .data_bodies = 0x66DD,
    .data_body_count = 0x6715,
    .data_combat_block = 0x6716,
    .data_ground_cost = 0x2744,
    .record_bytes = 0x11D,
    .record_computer = 0x10F,
    .record_ac = 0x111,
    .target_record = 0x0C,
    .target_range = -0x30,
    .manual_column = -0x33,
    .manual_row = -0x34,
    .manual_range = -0x38,
    .manual_record = 0x14};

/// Curse of the Azure Bonds (#555). The tactical grid's tables are Pool
/// of Radiance's in the same order and at the same distances from each
/// other, further into the data segment; the record is the 422-byte one
/// the program saves, with the computer's byte and the armour class beside
/// its side byte as in Pool of Radiance. The aim bar's routines are in
/// overlay 14 and keep their locals where Pool of Radiance's do, their
/// arguments two bytes further up. No travel view: the overland is a
/// journey from place to place (#586). Its place tables are a door table
/// and the maps' names.
///
/// **The journey's place** is a word of the area record, `+0x338`, the
/// overland script's own number for where the party is: it picks the
/// name the edge line prints (`YOU ARE AT THE EDGE OF ...`) through a
/// table of fourteen. The script sets it when the party comes onto the
/// overland and when a place is taken off the list of where to go, so
/// from then until the journey ends it is where the party is going;
/// backing out of that choice puts it back. Three towns have two numbers
/// each, one for each side they are reached from. The names are the
/// towns', as that line spells them.
constexpr std::array<std::string_view, 14> curse_journey_places{
    "TILVERTON",       "SHADOWDALE",  "ASHABENFORD", "DAGGER FALLS",
    "STANDING STONES", "VOONLAR",     "TESHWAVE",    "TESHWAVE",
    "ESSEMBRA",        "HAP",         "HILLSFAR",    "HILLSFAR",
    "MYTH DRANNOR",    "MYTH DRANNOR"};

constexpr scene_facts curse_scene{
    .profile = curse_of_the_azure_bonds,
    .places = &map_format::curse_of_the_azure_bonds_places,
    .data_terrain = 0,
    .terrain_stride = 0,
    .data_slot_records = 0x6D4F,
    .data_slot_squares = 0x66BD,
    .data_bodies = 0x6E73,
    .data_body_count = 0x6EAB,
    .data_combat_block = 0x6EAC,
    .data_ground_cost = 0x26A4,
    .record_bytes = 0x1A6,
    .record_computer = 0x198,
    .record_ac = 0x19A,
    .target_record = 0x0E,
    .target_range = -0x30,
    .manual_column = -0x33,
    .manual_row = -0x34,
    .manual_range = -0x38,
    .manual_record = 0x16,
    .area_journey_place = 0x338,
    .journey_places = curse_journey_places};

/// What the first word of the shown square holds where the status line
/// prints the party's stored one.
constexpr std::uint16_t shown_none = 0xFF;

/// Secret of the Silver Blades (#609). The tactical grid's tables are the
/// first two programs' in the same order, the fallen and the fight's block
/// at the same distances from each other; the record is 439 bytes, with
/// the computer's byte and the armour class beside its side byte as
/// before. No travel view and no journey this read knows of. Its place
/// tables are empty: no door graphic is measured and no grid is named.
///
/// **The aim** is overlay 16's, and both routines are rewritten. From
/// target to target the target's record is the far pointer at `[BP+0x14]`
/// and the range the word at `[BP-0x31]`, measured by the line routine and
/// halved before it is printed; the read takes its low byte. The routine
/// is handed the target's square too, column at `[BP+8]` and row at
/// `[BP+6]`, and after manual's Exit it is handed that and no record: the
/// bar is then on a square, with nobody's sheet drawn for it. In manual the
/// cursor is not in the frame at all: its column and row are two bytes of
/// the data segment, `0x8E1F` and `0x8E20`, which the arrows step and the
/// routine clamps to the grid's 50 by 25; the range word is at `[BP-0x38]`
/// and the record the panel shows the far pointer at `[BP+0x1E]`
/// (`seam_aim_watch.cpp` has the points and the rest of both frames).
///
/// **The status line's square is the script's, where it has one** (the
/// profile's `area_shown_column`, `area_shown_row` and `area_shown_turn`).
/// The line's routine (overlay 27 `+0x316A`) prints the bytes at `+0x3FA`
/// and `+0x3FC` of the area record unless the word at `+0x3FA` is `0xFF`,
/// and then the party's stored column and row; and the facing byte plus
/// twice the word at `+0x3FE`. No routine of the program writes the three:
/// an area's script does, and the town's leaves `0xFF`. The ruins east of
/// it are wider than a grid: their script keeps the party on one
/// sixteen-by-sixteen grid, moves it from one piece of the grid to another
/// at a door, turned as well as moved, and numbers the squares for the
/// line itself by counting the party's steps. **This read says both**: the
/// line's square and facing as `x`, `y` and `facing`, and the stored ones,
/// which the walls and the view belong to, as `stored` (`docs/hosts.md`
/// §13).
///
/// **A grid is up once a geometry block is.** The program is in its
/// adventuring mode from its first instruction, and through the opening's
/// pages, whose script (block 17) loads no geometry: the area record's
/// geometry word is zero until a script loads a block, and they are
/// numbered from one.
constexpr scene_facts secret_scene{
    .profile = secret_of_the_silver_blades,
    .places = &map_format::secret_of_the_silver_blades_places,
    .data_terrain = 0,
    .terrain_stride = 0,
    .data_slot_records = 0x8571,
    .data_slot_squares = 0x7EDF,
    .data_bodies = 0x8695,
    .data_body_count = 0x86CD,
    .data_combat_block = 0x86CE,
    .data_ground_cost = 0x1A9E,
    .record_bytes = 0x1B7,
    .record_computer = 0x1A9,
    .record_ac = 0x1AB,
    .target_record = 0x14,
    .target_range = -0x31,
    .manual_column = 0,
    .manual_row = 0,
    .manual_range = -0x38,
    .manual_record = 0x1E,
    .data_manual_column = 0x8E1F,
    .data_manual_row = 0x8E20,
    .target_column = 0x08,
    .target_row = 0x06,
    .geometry_says_a_grid_is_up = true};

/// Pools of Darkness. The tactical grid's tables are Secret of the Silver
/// Blades' in the same order, and the record is 510 bytes with the same
/// fields; the first body is the second seven bytes of its table, which the
/// program counts from one. The aim is overlay 19's (`seam_aim_watch.cpp`).
///
/// **The area record's fields are bytes** (`area_field`), and the program
/// has no number for a disk: every file is of disk 1 (`disk_now`).
///
/// **The overland is walked** square by square, 38 by 15, on a picture that
/// fills the screen, in eight directions. The step (overlay 13 `+0x0153`)
/// asks no table whether a square can be stepped onto: the area's script
/// is run on the square and puts the party back, so this read has the
/// square and the facing and no window to give.
constexpr scene_facts pools_scene{
    .profile = pools_of_darkness,
    .places = &map_format::pools_of_darkness_places,
    .data_terrain = 0,
    .terrain_stride = 0,
    .data_slot_records = 0xA583,
    .data_slot_squares = 0x9EF1,
    .data_bodies = 0xA6A7,
    .data_body_count = 0xA6DF,
    .data_combat_block = 0xA6E0,
    .data_ground_cost = 0x3EBA,
    .record_bytes = 0x1FE,
    .record_computer = 0x1F0,
    .record_ac = 0x1F2,
    .target_record = 0x14,
    .target_range = -0x09,
    .manual_column = 0,
    .manual_row = 0,
    .manual_range = -0x10,
    .manual_record = 0x1E,
    .data_manual_column = 0xAEE5,
    .data_manual_row = 0xAEE6,
    .target_column = 0x08,
    .target_row = 0x06,
    .geometry_says_a_grid_is_up = true,
    .area_overland_up = 0x23,
    .overland_columns = 38,
    .overland_rows = 15};

/// Champions of Krynn. The tactical grid's tables and the aim's two frames
/// (overlay 14's) are Secret of the Silver Blades' in the same order; the
/// record is the 409 bytes the program saves.
///
/// **The overland is walked** as Pools of Darkness' is, 38 by 15 in eight
/// directions on a picture, and is up while the area record's word at
/// `+0x3EE` is 1.
///
/// **The status line's square is the stored one**, but two scripts turn
/// the facing it prints: the word at `+0x3FE` in quarter turns.
constexpr scene_facts champions_scene{
    .profile = champions_of_krynn,
    .places = &map_format::champions_of_krynn_places,
    .data_terrain = 0,
    .terrain_stride = 0,
    .data_slot_records = 0x68D1,
    .data_slot_squares = 0x623F,
    .data_bodies = 0x69F5,
    .data_body_count = 0x6A2D,
    .data_combat_block = 0x6A2E,
    .data_ground_cost = 0x1EE4,
    .record_bytes = 0x199,
    .record_computer = 0x18B,
    .record_ac = 0x18D,
    .target_record = 0x14,
    .target_range = -0x31,
    .manual_column = 0,
    .manual_row = 0,
    .manual_range = -0x38,
    .manual_record = 0x1E,
    .data_manual_column = 0x71A3,
    .data_manual_row = 0x71A4,
    .target_column = 0x08,
    .target_row = 0x06,
    .geometry_says_a_grid_is_up = true,
    .area_overland_up = 0x3EE,
    .overland_columns = 38,
    .overland_rows = 15};

/// Death Knights of Krynn: Pools of Darkness' tables at their own offsets,
/// with a 216-byte record, and the same overland, 38 by 15. It keeps the
/// disk an area's files come from.
constexpr scene_facts knights_scene{
    .profile = death_knights_of_krynn,
    .places = &map_format::death_knights_of_krynn_places,
    .data_terrain = 0,
    .terrain_stride = 0,
    .data_slot_records = 0xBC1D,
    .data_slot_squares = 0xB58B,
    .data_bodies = 0xBD41,
    .data_body_count = 0xBD79,
    .data_combat_block = 0xBD7A,
    .data_ground_cost = 0x4420,
    .record_bytes = 0xD8,
    .record_computer = 0xCA,
    .record_ac = 0xCC,
    .target_record = 0x14,
    .target_range = -0x09,
    .manual_column = 0,
    .manual_row = 0,
    .manual_range = -0x10,
    .manual_record = 0x1E,
    .data_manual_column = 0xC4C9,
    .data_manual_row = 0xC4CA,
    .target_column = 0x08,
    .target_row = 0x06,
    .geometry_says_a_grid_is_up = true,
    .area_overland_up = 0x1F7,
    .overland_columns = 38,
    .overland_rows = 15};

/// Gateway to the Savage Frontier. The tactical grid's tables are Curse of the
/// Azure Bonds' in the same order and at the same distances, but for the count
/// a byte sooner: a square's third byte is its slot here. The record is
/// Curse's 422 bytes. The aim is overlay 16's, Curse's two frames a little
/// further apart, with the manual cursor in the data segment while its bar is
/// up (`seam_aim_watch.cpp`).
constexpr scene_facts gateway_scene{
    .profile = gateway_to_the_savage_frontier,
    .places = &map_format::gateway_to_the_savage_frontier_places,
    .data_terrain = 0,
    .terrain_stride = 0,
    .data_slot_records = 0x7FF0,
    .data_slot_squares = 0x795E,
    .data_bodies = 0x8114,
    .data_body_count = 0x814C,
    .data_combat_block = 0x814E,
    .data_ground_cost = 0x31AC,
    .record_bytes = 0x1A6,
    .record_computer = 0x198,
    .record_ac = 0x19A,
    .target_record = 0x0E,
    .target_range = -0x31,
    .manual_column = 0,
    .manual_row = 0,
    .manual_range = -0x3A,
    .manual_record = 0x16,
    .data_manual_column = 0xA1C7,
    .data_manual_row = 0xA1C8,
    .geometry_says_a_grid_is_up = true,
    .overland_on_the_grid = true,
    .square_count = 2};

/// Treasures of the Savage Frontier: Pools of Darkness' tables at their own
/// offsets, the same record and aim frames. The number of figures is slot
/// 0's third byte.
///
/// **The overland is a picture in the 3D window**, a sheet of 16 by 16
/// squares with the party's arrow on it, and is up while the area record's
/// byte at `+0x3F` is 1. The party walks it as it walks a map: the square
/// and the facing are the grid's own, and the grid's faces are the edges of
/// what the script lets it into and no walls.
constexpr scene_facts treasures_scene{
    .profile = treasures_of_the_savage_frontier,
    .places = &map_format::treasures_of_the_savage_frontier_places,
    .data_terrain = 0,
    .terrain_stride = 0,
    .data_slot_records = 0x9BC6,
    .data_slot_squares = 0x9534,
    .data_bodies = 0x9CEA,
    .data_body_count = 0x9D22,
    .data_combat_block = 0x9D24,
    .data_ground_cost = 0x43F8,
    .record_bytes = 0x1FE,
    .record_computer = 0x1F0,
    .record_ac = 0x1F2,
    .target_record = 0x14,
    .target_range = -0x09,
    .manual_column = 0,
    .manual_row = 0,
    .manual_range = -0x10,
    .manual_record = 0x1E,
    .data_manual_column = 0xA5D7,
    .data_manual_row = 0xA5D8,
    .target_column = 0x08,
    .target_row = 0x06,
    .geometry_says_a_grid_is_up = true,
    .area_overland_up = 0x3F,
    .overland_columns = 16,
    .overland_rows = 16,
    .overland_is_adventuring = true,
    .data_slots_used = 0x9536};

/// The row for the program `digest` names, or null: a program this read
/// has no facts about.
[[nodiscard]] const scene_facts* scene_facts_for(
    const sha256_digest& digest) noexcept {
  for (const scene_facts* facts :
       {&pool_of_radiance_scene, &curse_scene, &secret_scene, &pools_scene,
        &champions_scene, &knights_scene, &gateway_scene, &treasures_scene}) {
    if (digest_is(digest, facts->profile.fingerprint)) {
      return facts;
    }
  }
  return nullptr;
}

/// A field of the area record at `record`, as wide as the program keeps it.
[[nodiscard]] std::uint16_t area_field(const program_profile& profile,
                                       const scene_memory& ram,
                                       std::uint32_t record,
                                       std::uint16_t field) noexcept {
  return profile.area_fields_are_bytes ? ram.at(record + field)
                                       : ram.word_at(record + field);
}

/// The disk the area's files come from: 1 on a program that has one disk
/// and no number for it.
[[nodiscard]] std::uint8_t disk_now(const program_profile& profile,
                                    const scene_memory& ram) noexcept {
  return profile.data_disk_number == 0 ? std::uint8_t{1}
                                       : ram.data(profile.data_disk_number);
}

/// The loaded map, out of the program's buffer at `map_at`.
[[nodiscard]] map_format::grid read_grid(const scene_memory& ram,
                                         std::uint32_t map_at) noexcept {
  map_format::grid grid{};
  for (std::size_t i = 0; i < grid.size(); ++i) {
    grid[i] = ram.at(map_at + static_cast<std::uint32_t>(i));
  }
  return grid;
}

/// The area the automap keeps this map under, which is the area the program
/// says but for a script that carries on in another's place.
[[nodiscard]] std::uint8_t map_area(const scene_facts& f, const scene& out,
                                    std::uint8_t geo) noexcept {
  return map_format::place_area(f.places(), out.disk, out.area, geo);
}

/// The zone name, by the map's identity. `geo` is the loaded geometry
/// block, zero where there is none to read, and `where` the party's
/// square on the grid, none on the overland (`zone_label`).
void name_zone(const scene_facts& f, scene& out, std::uint8_t geo,
               const map_format::zone_place& where) noexcept {
  map_format::zone_fallback fallback{};
  const std::string_view label = map_format::zone_label(
      f.places(), out.disk, map_area(f, out, geo), geo, where, fallback);
  say_zone(label, out);
}

[[nodiscard]] scene_square square_at(const scene_facts& f, const scene& out,
                                     const map_format::grid& grid, unsigned x,
                                     unsigned y,
                                     const map_format::door_evidence& doors) {
  const std::uint16_t kinds = map_format::doors_at(
      f.places(), out.disk, out.area, x, y, doors.either());
  scene_square square{.x = static_cast<std::uint8_t>(x),
                      .y = static_cast<std::uint8_t>(y)};
  for (std::size_t i = 0; i < map_format::lanes.size(); ++i) {
    square.faces[i] = face_word(map_format::border_of(
        grid, x, y, map_format::lanes[i], kinds, doors.seen));
  }
  return square;
}

// ---------------------------------------------------------------------------
// The two screens
// ---------------------------------------------------------------------------

/// The overland walked on the map's own grid (`overland_on_the_grid`): the
/// square on the sheet the party is on, as the status line prints it, and the
/// sheet's name.
void read_sheet(const scene_facts& f, const scene_memory& ram,
                std::uint32_t record, scene& out) {
  const program_profile& profile = f.profile;
  out.screen = scene_screen::travel;
  out.disk = disk_now(profile, ram);
  out.area = ram.data(profile.data_area_id);
  out.x = static_cast<std::uint8_t>(ram.data(profile.data_party_x) & 0x0FU);
  out.y = static_cast<std::uint8_t>(ram.data(profile.data_party_y) & 0x0FU);
  out.facing = ram.data(profile.data_party_facing);
  name_zone(f, out, ram.at(record + profile.area_geometry_block), {});
}

[[nodiscard]] bool read_explore(const scene_facts& f, const scene_memory& ram,
                                const automap_state* kept, scene& out) {
  const program_profile& profile = f.profile;
  if (profile.data_view_kind != 0 &&
      ram.data(profile.data_view_kind) != profile.view_kind_grid) {
    // A program with no view kind byte has the grid as its only view in
    // this mode.
    return false;
  }
  if (profile.data_view_kind == 0 && ram.data(profile.data_area_id) == 0) {
    // Such a program (Curse) is in this mode from its first instruction,
    // titles and all; what says an area is up is its script's block, which
    // is numbered from one and is zero until the first area is read.
    return false;
  }
  const std::uint32_t record =
      ram.follow(profile.data_area_record,
                 std::max<std::uint32_t>(record_reach(profile),
                                         profile.area_shown_turn + 2U));
  const std::uint32_t map_at =
      ram.follow(profile.data_map_pointer, map_format::map_bytes);
  if (record == 0 || map_at == 0) {
    return false;
  }
  if (f.geometry_says_a_grid_is_up &&
      area_field(profile, ram, record, profile.area_geometry_block) == 0) {
    // A script with no grid of its own: pages of story over the mode.
    return false;
  }
  if (map_format::area_is_a_menu(f.places(), disk_now(profile, ram),
                                 ram.data(profile.data_area_id))) {
    // A picture and a menu: the grid and the square are the last place's.
    return false;
  }
  const std::uint8_t facing = ram.data(profile.data_party_facing);
  if ((facing & 1U) != 0 || facing > scene_west) {
    // Only the four cardinals are a party facing.
    return false;
  }

  if (f.overland_on_the_grid &&
      area_field(profile, ram, record, profile.area_shown_in_3d) == 0) {
    read_sheet(f, ram, record, out);
    return true;
  }

  out.screen = scene_screen::explore;
  out.disk = disk_now(profile, ram);
  out.area = ram.data(profile.data_area_id);
  out.stored_x =
      static_cast<std::uint8_t>(ram.data(profile.data_party_x) & 0x0FU);
  out.stored_y =
      static_cast<std::uint8_t>(ram.data(profile.data_party_y) & 0x0FU);
  out.stored_facing = facing;
  out.x = out.stored_x;
  out.y = out.stored_y;
  out.facing = facing;
  const bool numbered =
      profile.area_shown_column != 0 &&
      area_field(profile, ram, record, profile.area_shown_column) != shown_none;
  if (numbered ||
      (profile.area_shown_column == 0 && profile.area_shown_turn != 0)) {
    // The status line prints the facing byte turned as the area's script
    // turns its grid (`secret_scene`, `champions_scene`): twice the turns
    // while the 3D word is set, as the line's routine adds them. A turn that
    // lands between two lanes names no facing.
    const unsigned turn =
        area_field(profile, ram, record, profile.area_shown_turn);
    const unsigned lanes_turned =
        area_field(profile, ram, record, profile.area_shown_in_3d) != 0
            ? 2U * turn
            : turn;
    if ((lanes_turned & 1U) != 0) {
      return false;
    }
    out.facing = static_cast<std::uint8_t>(
        map_format::numbered_lane(facing, (lanes_turned / 2U) & 3U));
  }
  if (numbered) {
    // And a square the script gave it.
    out.numbered = true;
    out.x = ram.at(record + profile.area_shown_column);
    out.y = ram.at(record + profile.area_shown_row);
  }
  const std::uint8_t geo = ram.at(record + profile.area_geometry_block);
  // The level, in an area whose script runs several on its grid (#652): part
  // of the map's identity and of its name.
  const std::uint8_t level =
      profile.area_level != 0 &&
              map_format::area_keeps_levels(f.places(), out.disk, out.area)
          ? ram.at(record + profile.area_level)
          : std::uint8_t{0};

  map_format::grid grid = read_grid(ram, map_at);
  map_format::hang_walls(f.places(), out.disk, out.area, grid);
  const map_format::zone_place where{
      .map = &grid, .x = out.stored_x, .y = out.stored_y, .level = level};
  name_zone(f, out, geo, where);
  map_format::wall_set_blocks blocks{};
  for (unsigned slot = 0; slot < map_format::wall_set_slots; ++slot) {
    blocks[slot] = ram.data_word(static_cast<std::uint16_t>(
        profile.data_wall_set + ((slot + 1U) * map_format::wall_set_stride)));
  }
  const map_format::door_evidence doors =
      map_format::door_kinds(f.places(), grid, out.disk, out.area, blocks);

  std::array<map_format::sight_cell, map_format::sight_cells_max> seen{};
  const std::size_t count = map_format::sight_from(
      grid, out.stored_x, out.stored_y, out.stored_facing, seen);
  for (std::size_t i = 0; i < count; ++i) {
    out.view[i] = square_at(f, out, grid, seen[i].x, seen[i].y, doors);
  }
  out.view_count = static_cast<std::uint8_t>(count);

  out.map_kept = kept != nullptr;
  if (kept != nullptr && out.numbered) {
    // The automap's page of the script's numbering the party is on, in its
    // numbers, each square drawn from the stored square stood on there.
    const automap_record* page =
        kept->find_numbered(out.disk, out.area, geo, out.x, out.y, level);
    if (page != nullptr) {
      const unsigned left = out.x & 0xF0U;
      const unsigned top = out.y & 0xF0U;
      for (unsigned y = 0; y < automap_map_side; ++y) {
        for (unsigned x = 0; x < automap_map_side; ++x) {
          if (!automap_state::seen(*page, x, y)) {
            continue;
          }
          scene_square square{.x = static_cast<std::uint8_t>(left + x),
                              .y = static_cast<std::uint8_t>(top + y)};
          for (std::size_t i = 0; i < map_format::lanes.size(); ++i) {
            square.faces[i] = face_word(map_format::numbered_border_of(
                grid, *page, x, y, map_format::lanes[i], doors.either(),
                doors.seen));
          }
          out.map[out.map_count++] = square;
        }
      }
    }
  } else if (kept != nullptr) {
    const automap_record* explored = kept->find(
        automap_map_kind::grid, out.disk, map_area(f, out, geo), geo, 0, level);
    if (explored != nullptr) {
      // The panel's squares: only the lair the party is in.
      const map_format::place_squares here = map_format::place_of(
          f.places(), out.disk, map_area(f, out, geo), geo, where);
      for (unsigned y = 0; y < automap_map_side; ++y) {
        for (unsigned x = 0; x < automap_map_side; ++x) {
          if (here[map_format::cell_of(x, y)] &&
              automap_state::seen(*explored, x, y)) {
            out.map[out.map_count++] = square_at(f, out, grid, x, y, doors);
          }
        }
      }
    }
  }
  return true;
}

[[nodiscard]] bool read_travel(const scene_facts& f, const scene_memory& ram,
                               scene& out) {
  const program_profile& profile = f.profile;
  if (f.data_terrain == 0 || profile.data_view_kind == 0) {
    // Not a travel view this read has the facts for.
    return false;
  }
  const std::uint8_t kind = ram.data(profile.data_view_kind);
  if (kind < profile.view_kind_first_overland ||
      kind > profile.view_kind_last_overland) {
    return false;
  }
  const std::uint32_t record =
      ram.follow(profile.data_area_record, record_reach(profile));
  if (record == 0 ||
      area_field(profile, ram, record, profile.area_shown_in_3d) != 0) {
    // With that word set the program draws these areas in the interior
    // view, with the view kind still saying wilderness.
    return false;
  }
  const std::uint16_t column =
      area_field(profile, ram, record, profile.area_overland_column);
  const std::uint16_t row =
      area_field(profile, ram, record, profile.area_overland_row);
  const int bias = ram.data(profile.data_view_column_bias + kind);
  const std::uint8_t facing = ram.data(profile.data_party_facing);
  if (column >= automap_overland_columns || row >= automap_overland_rows ||
      bias > f.max_column_bias() || (facing & 1U) != 0 || facing > scene_west) {
    // The program clamps the position in its own move step, so one past
    // it means this record is not the one these offsets describe.
    return false;
  }

  out.screen = scene_screen::travel;
  out.disk = disk_now(profile, ram);
  out.area = ram.data(profile.data_area_id);
  out.x = static_cast<std::uint8_t>(column);
  out.y = static_cast<std::uint8_t>(row);
  out.facing = facing;
  name_zone(f, out, 0, {});

  const explored_window origin = explored_window_top_left(
      bias, static_cast<int>(column), static_cast<int>(row));
  out.window_known = true;
  out.window_x = origin.col - bias;
  out.window_y = origin.row;
  for (unsigned i = 0; i < scene_window_side; ++i) {
    for (unsigned j = 0; j < scene_window_side; ++j) {
      const auto offset = static_cast<std::uint16_t>(
          f.data_terrain +
          ((static_cast<unsigned>(origin.row) + i) * f.terrain_stride) +
          static_cast<unsigned>(origin.col) + j);
      const std::uint8_t terrain = ram.data(offset);
      out.window[(i * scene_window_side) + j] = {.terrain = terrain,
                                                 .move = move_onto(terrain)};
    }
  }
  return true;
}

/// The overland walked on a picture: the square the party's mark is on and
/// the way it last went. A program with no such overland answers nothing,
/// and so does a picture that is not one.
[[nodiscard]] bool read_overland(const scene_facts& f, const scene_memory& ram,
                                 scene& out) {
  const program_profile& profile = f.profile;
  if (f.area_overland_up == 0) {
    return false;
  }
  const std::uint32_t record =
      ram.follow(profile.data_area_record,
                 std::max({f.area_overland_up, profile.area_overland_column,
                           profile.area_overland_row}) +
                     2U);
  if (record == 0 ||
      area_field(profile, ram, record, f.area_overland_up) != 1) {
    return false;
  }
  const bool in_record = profile.area_overland_column != 0;
  const std::uint16_t column =
      in_record ? area_field(profile, ram, record, profile.area_overland_column)
                : ram.data(profile.data_party_x);
  const std::uint16_t row =
      in_record ? area_field(profile, ram, record, profile.area_overland_row)
                : ram.data(profile.data_party_y);
  const std::uint8_t facing = ram.data(profile.data_party_facing);
  if (column >= f.overland_columns || row >= f.overland_rows ||
      facing > scene_north_west) {
    return false;
  }
  out.screen = scene_screen::travel;
  out.disk = disk_now(profile, ram);
  out.area = ram.data(profile.data_area_id);
  out.x = static_cast<std::uint8_t>(column);
  out.y = static_cast<std::uint8_t>(row);
  out.facing = facing;
  name_zone(f, out, 0, {});
  return true;
}

/// The overland as a journey: which place the party is at. A program
/// with no such overland has no places, and answers nothing.
[[nodiscard]] bool read_journey(const scene_facts& f, const scene_memory& ram,
                                scene& out) {
  const program_profile& profile = f.profile;
  if (f.journey_places.empty()) {
    return false;
  }
  const std::uint32_t record =
      ram.follow(profile.data_area_record,
                 static_cast<std::uint32_t>(f.area_journey_place) + 2U);
  if (record == 0) {
    return false;
  }
  out.screen = scene_screen::journey;
  out.disk = disk_now(profile, ram);
  out.area = ram.data(profile.data_area_id);
  const std::uint16_t number =
      area_field(profile, ram, record, f.area_journey_place);
  if (number < f.journey_places.size()) {
    const std::string_view name = f.journey_places[number];
    std::size_t used = 0;
    for (const char ch : name) {
      if (used < out.place.size()) {
        out.place[used++] = ch;
      }
    }
    out.place_length = static_cast<std::uint8_t>(used);
  }
  return true;
}

void read_combatant(const scene_facts& f, const scene_memory& ram,
                    std::uint32_t record, scene_combatant& out) noexcept {
  const program_profile& profile = f.profile;
  const std::uint8_t length = std::min<std::uint8_t>(
      ram.at(record + record_name), static_cast<std::uint8_t>(scene_name_max));
  for (std::uint8_t i = 0; i < length; ++i) {
    out.name[i] = static_cast<char>(ram.at(record + record_name + 1U + i));
  }
  out.name_length = length;
  out.side = ram.at(record + profile.record_side) == 0 ? scene_side::party
                                                       : scene_side::enemy;
  out.player = ram.at(record + f.record_computer) == 0;
  out.standing = ram.at(record + profile.record_held) != 0;
  const std::uint8_t status = ram.at(record + profile.record_status);
  out.status = status <= static_cast<std::uint8_t>(scene_status::gone)
                   ? static_cast<scene_status>(status)
                   : scene_status::okay;
  out.hp = ram.at(record + profile.record_hit_points);
  out.ac = ac_base - static_cast<int>(ram.at(record + f.record_ac));
}

/// Where a figure not on the grid lies: a fallen party member's body,
/// which the screen draws where it fell.
void place_body(const scene_facts& f, const scene_memory& ram,
                std::uint32_t record, scene_combatant& out) noexcept {
  const std::uint8_t bodies = std::min(ram.data(f.data_body_count), bodies_max);
  for (std::uint8_t i = 0; i < bodies; ++i) {
    const auto body =
        static_cast<std::uint16_t>(f.data_bodies + (i * body_stride));
    if (ram.far_at(ram.linear(body), f.record_bytes) == record) {
      out.placed = true;
      out.x = ram.data(body + body_column);
      out.y = ram.data(body + body_row);
      out.width = 1;
      out.height = 1;
    }
  }
}

[[nodiscard]] scene_cell ground_at(const scene_facts& f,
                                   const scene_memory& ram, std::uint32_t block,
                                   unsigned x, unsigned y) noexcept {
  const std::uint8_t ground =
      ram.at(block + block_ground + (y * scene_combat_columns) + x);
  scene_cell cell{.terrain = ground};
  if (ground == ground_off_grid) {
    cell.move = scene_move::edge;
    return cell;
  }
  const std::uint8_t cost = ram.data(static_cast<std::uint16_t>(
      f.data_ground_cost + (ground * ground_cost_stride)));
  if (cost == cost_blocked) {
    cell.move = scene_move::blocked;
  } else {
    cell.cost = cost;
  }
  return cell;
}

/// A figure's record and its square on the grid, by slot.
struct slot_seen {
  std::uint32_t record;
  bool on_grid;
  std::uint8_t x;
  std::uint8_t y;
};

/// Where the aim bar is, out of the frame `at` names. Nothing is said
/// unless the frame holds what its facts describe: a cursor on the grid,
/// and from target to target, a target that is one of the figures.
void read_aim(const scene_facts& f, const scene_memory& ram,
              const scene_aim_frame& at, std::span<const slot_seen> slots,
              std::span<const std::uint32_t> listed, scene& out) {
  const std::uint32_t base = std::uint32_t{at.stack_segment} * 16U;
  const auto in_frame = [&](int offset) {
    return base + static_cast<std::uint16_t>(at.frame + offset);
  };
  const auto listed_as = [&](std::uint32_t record) {
    for (std::size_t i = 0; i < listed.size(); ++i) {
      if (record != 0 && listed[i] == record) {
        return static_cast<int>(i);
      }
    }
    return -1;
  };

  scene_aim aim{.mode = at.mode, .target = at.offered};
  if (at.mode == scene_aim_mode::target) {
    const std::uint32_t target =
        ram.far_at(in_frame(f.target_record), f.record_bytes);
    const slot_seen* seen = nullptr;
    for (const slot_seen& slot : slots) {
      if (target != 0 && slot.record == target && slot.on_grid) {
        seen = &slot;
      }
    }
    const bool no_record = ram.word_at(in_frame(f.target_record)) == 0 &&
                           ram.word_at(in_frame(f.target_record + 2)) == 0;
    if (seen != nullptr) {
      aim.x = seen->x;
      aim.y = seen->y;
      aim.under = listed_as(target);
    } else if (no_record && f.target_column != 0) {
      // A square and nobody: the panel is drawn for no one.
      aim.x = ram.at(in_frame(f.target_column));
      aim.y = ram.at(in_frame(f.target_row));
      if (aim.x >= scene_combat_columns || aim.y >= scene_combat_rows) {
        return;
      }
    } else {
      return;
    }
    if (at.range_shown) {
      aim.range = ram.at(in_frame(f.target_range));
    }
  } else if (at.mode == scene_aim_mode::manual) {
    if (f.data_manual_column != 0) {
      aim.x = ram.data(f.data_manual_column);
      aim.y = ram.data(f.data_manual_row);
    } else {
      aim.x = ram.at(in_frame(f.manual_column));
      aim.y = ram.at(in_frame(f.manual_row));
    }
    if (aim.x >= scene_combat_columns || aim.y >= scene_combat_rows) {
      return;
    }
    aim.under =
        listed_as(ram.far_at(in_frame(f.manual_record), f.record_bytes));
    if (at.range_shown) {
      aim.range = ram.word_at(in_frame(f.manual_range));
    }
  } else {
    return;
  }
  out.aim = aim;
}

[[nodiscard]] bool read_combat(const scene_facts& f, const scene_memory& ram,
                               const scene_aim_frame* aim, scene& out) {
  const program_profile& profile = f.profile;
  const std::uint32_t block = ram.follow(f.data_combat_block, block_bytes);
  const std::uint8_t slots = ram.data(f.data_slot_count());
  if (block == 0 || slots == 0 || slots > scene_combatants_max) {
    return false;
  }
  // The program keeps them as signed bytes; a negative one reads as more
  // than either limit, and is refused with the rest.
  const int window_x = ram.at(block + block_window_x);
  const int window_y = ram.at(block + block_window_y);
  if (window_x > window_x_max || window_y > window_y_max) {
    return false;
  }

  out.screen = scene_screen::combat;
  out.disk = disk_now(profile, ram);
  out.area = ram.data(profile.data_area_id);
  const std::uint32_t area_record = ram.follow(
      profile.data_area_record,
      std::max<std::uint32_t>(profile.area_geometry_block, profile.area_level) +
          1U);
  // A fight on the grid leaves the party's square and the map where they
  // were (the program builds the field from both), so a lair is named in
  // one; a fight on the overland has no square on a grid.
  const std::uint32_t map_at =
      ram.follow(profile.data_map_pointer, map_format::map_bytes);
  map_format::grid grid{};
  map_format::zone_place where{};
  if ((profile.data_view_kind == 0 ||
       ram.data(profile.data_view_kind) == profile.view_kind_grid) &&
      map_at != 0) {
    grid = read_grid(ram, map_at);
    where = {
        .map = &grid,
        .x = static_cast<std::uint8_t>(ram.data(profile.data_party_x) & 0x0FU),
        .y = static_cast<std::uint8_t>(ram.data(profile.data_party_y) & 0x0FU)};
  }
  if (area_record != 0 && profile.area_level != 0 &&
      map_format::area_keeps_levels(f.places(), out.disk, out.area)) {
    // A fight on a level of the mine is named for the level (#652).
    where.level = ram.at(area_record + profile.area_level);
  }
  name_zone(
      f, out,
      area_record == 0 ? 0 : ram.at(area_record + profile.area_geometry_block),
      where);
  out.window_x = window_x;
  out.window_y = window_y;

  const std::uint32_t actor =
      ram.follow(profile.data_current_member, f.record_bytes);
  std::array<slot_seen, scene_combatants_max> seen{};
  std::array<std::uint32_t, scene_combatants_max> listed{};
  for (unsigned slot = 1; slot <= slots; ++slot) {
    const std::uint32_t record = ram.follow(
        static_cast<std::uint16_t>(f.data_slot_records + (slot * slot_stride)),
        f.record_bytes);
    if (record == 0) {
      continue;
    }
    scene_combatant who{};
    read_combatant(f, ram, record, who);
    const auto squares =
        static_cast<std::uint16_t>(f.data_slot_squares + (slot * slot_stride));
    const std::uint8_t shape = ram.data(squares + square_shape);
    if (shape != 0 && shape < shapes.size()) {
      who.placed = true;
      who.x = ram.data(squares + square_column);
      who.y = ram.data(squares + square_row);
      who.width = shapes[shape].width;
      who.height = shapes[shape].height;
      seen[slot - 1] = {
          .record = record, .on_grid = true, .x = who.x, .y = who.y};
    } else if (who.side == scene_side::party) {
      place_body(f, ram, record, who);
    }
    if (who.x >= scene_combat_columns || who.y >= scene_combat_rows) {
      who.placed = false;
    }
    // The party's own wherever they are; an enemy only where the screen
    // shows one, which a fallen enemy never is.
    if (who.side == scene_side::enemy &&
        !(who.placed && who.standing && in_window(out, who))) {
      continue;
    }
    const bool acting = record == actor;
    who.health_shown = who.side == scene_side::party || acting;
    if (!who.health_shown) {
      who.hp = 0;
      who.ac = 0;
    }
    if (acting) {
      out.turn = out.combatant_count;
      out.waiting = who.player && who.standing;
    }
    listed[out.combatant_count] = record;
    out.combatants[out.combatant_count++] = who;
  }

  for (unsigned i = 0; i < scene_combat_side; ++i) {
    for (unsigned j = 0; j < scene_combat_side; ++j) {
      out.ground[(i * scene_combat_side) + j] =
          ground_at(f, ram, block, static_cast<unsigned>(window_x) + j,
                    static_cast<unsigned>(window_y) + i);
    }
  }
  measure_from_actor(out);
  out.aim_kept = aim != nullptr;
  if (aim != nullptr) {
    read_aim(f, ram, *aim, std::span(seen).first(slots),
             std::span(listed).first(out.combatant_count), out);
  }
  return true;
}

// ---------------------------------------------------------------------------
// JSON
// ---------------------------------------------------------------------------

/// Text into a caller's buffer, counted whether it fits or not.
class json_out {
 public:
  explicit json_out(std::span<char> out) noexcept : out_(out) {}

  void put(std::string_view text) noexcept {
    for (const char ch : text) {
      if (used_ < out_.size()) {
        out_[used_] = ch;
      }
      ++used_;
    }
  }
  void put(char ch) noexcept { put(std::string_view{&ch, 1}); }

  void number(int value) noexcept {
    if (value < 0) {
      put('-');
      value = -value;
    }
    std::array<char, 12> digits{};
    std::size_t count = 0;
    auto rest = static_cast<unsigned>(value);
    do {
      digits[count++] = static_cast<char>('0' + (rest % 10U));
      rest /= 10U;
    } while (rest != 0);
    while (count > 0) {
      put(digits[--count]);
    }
  }

  /// A string the scene made: letters, digits, spaces and apostrophes,
  /// so nothing in it needs escaping. Anything else is dropped rather
  /// than escaped, which none of the zone table's names exercises.
  void string(std::string_view text) noexcept {
    put('"');
    for (const char ch : text) {
      if (ch >= 0x20 && ch < 0x7F && ch != '"' && ch != '\\') {
        put(ch);
      }
    }
    put('"');
  }

  void key(std::string_view name) noexcept {
    string(name);
    put(':');
  }

  /// The length without the NUL, and the NUL when there is room for it.
  [[nodiscard]] std::size_t finish() noexcept {
    if (used_ < out_.size()) {
      out_[used_] = '\0';
    }
    return used_;
  }

 private:
  std::span<char> out_;
  std::size_t used_{0};
};

constexpr std::array<std::string_view, 4> face_keys{"north", "east", "south",
                                                    "west"};

void write_square(json_out& json, const scene_square& square) {
  json.put('{');
  json.key("x");
  json.number(square.x);
  json.put(',');
  json.key("y");
  json.number(square.y);
  for (std::size_t i = 0; i < square.faces.size(); ++i) {
    json.put(',');
    json.key(face_keys[i]);
    json.string(scene_face_name(square.faces[i]));
  }
  json.put('}');
}

void write_squares(json_out& json, std::span<const scene_square> squares) {
  json.put('[');
  for (std::size_t i = 0; i < squares.size(); ++i) {
    if (i != 0) {
      json.put(',');
    }
    write_square(json, squares[i]);
  }
  json.put(']');
}

void write_explore(json_out& json, const scene& from) {
  // The party's own square's faces again, turned to the party: what is
  // ahead, to the right, behind and to the left.
  const scene_square& here = from.view[0];
  json.put(',');
  json.key("around");
  json.put('{');
  constexpr std::array<std::string_view, 4> turns{"ahead", "right", "behind",
                                                  "left"};
  for (unsigned turn = 0; turn < turns.size(); ++turn) {
    if (turn != 0) {
      json.put(',');
    }
    json.key(turns[turn]);
    json.string(scene_face_name(here.face(
        static_cast<std::uint8_t>(from.stored_facing + (turn * 2U)))));
  }
  json.put('}');

  json.put(',');
  json.key("view");
  write_squares(json, std::span(from.view).first(from.view_count));
  json.put(',');
  json.key("map");
  if (from.map_kept) {
    write_squares(json, std::span(from.map).first(from.map_count));
  } else {
    json.put("null");
  }
}

/// A window of cells, rows from the top, west to east; `cost` only where a
/// fight gives one.
void write_cells(json_out& json, std::span<const scene_cell> cells,
                 unsigned side) {
  json.put('[');
  for (unsigned i = 0; i < side; ++i) {
    if (i != 0) {
      json.put(',');
    }
    json.put('[');
    for (unsigned j = 0; j < side; ++j) {
      if (j != 0) {
        json.put(',');
      }
      const scene_cell& cell = cells[(i * side) + j];
      json.put('{');
      json.key("terrain");
      json.number(cell.terrain);
      json.put(',');
      json.key("move");
      json.string(scene_move_name(cell.move));
      if (cell.cost != 0) {
        json.put(',');
        json.key("cost");
        json.number(cell.cost);
      }
      json.put('}');
    }
    json.put(']');
  }
  json.put(']');
}

void write_travel(json_out& json, const scene& from) {
  json.put(',');
  json.key("window");
  if (!from.window_known) {
    json.put("null");
    return;
  }
  json.put('{');
  json.key("x");
  json.number(from.window_x);
  json.put(',');
  json.key("y");
  json.number(from.window_y);
  json.put(',');
  json.key("rows");
  write_cells(json, from.window, scene_window_side);
  json.put('}');
}

void write_combatant(json_out& json, const scene_combatant& who) {
  json.put('{');
  json.key("name");
  json.string(std::string_view{who.name.data(), who.name_length});
  json.put(',');
  json.key("side");
  json.string(scene_side_name(who.side));
  json.put(',');
  json.key("player");
  json.put(who.player ? "true" : "false");
  json.put(',');
  json.key("standing");
  json.put(who.standing ? "true" : "false");
  json.put(',');
  json.key("status");
  json.string(scene_status_name(who.status));
  if (who.placed) {
    json.put(',');
    json.key("x");
    json.number(who.x);
    json.put(',');
    json.key("y");
    json.number(who.y);
    json.put(',');
    json.key("width");
    json.number(who.width);
    json.put(',');
    json.key("height");
    json.number(who.height);
  }
  if (who.range >= 0) {
    json.put(',');
    json.key("range");
    json.number(who.range);
  }
  if (who.health_shown) {
    json.put(',');
    json.key("hp");
    json.number(who.hp);
    json.put(',');
    json.key("ac");
    json.number(who.ac);
  }
  json.put('}');
}

/// An index into the combatants, or null for none.
void write_index(json_out& json, int index) {
  if (index < 0) {
    json.put("null");
  } else {
    json.number(index);
  }
}

/// The aim bar: absent while nothing watches it, null while it is not
/// waiting for a key.
void write_aim(json_out& json, const scene& from) {
  if (!from.aim_kept) {
    return;
  }
  json.put(',');
  json.key("aim");
  const scene_aim& aim = from.aim;
  if (aim.mode == scene_aim_mode::none) {
    json.put("null");
    return;
  }
  json.put('{');
  json.key("mode");
  json.string(scene_aim_mode_name(aim.mode));
  json.put(',');
  json.key("x");
  json.number(aim.x);
  json.put(',');
  json.key("y");
  json.number(aim.y);
  json.put(',');
  json.key("under");
  write_index(json, aim.under);
  json.put(',');
  json.key("range");
  if (aim.range < 0) {
    json.put("null");
  } else {
    json.number(aim.range);
  }
  json.put(',');
  json.key("target");
  json.put(aim.target ? "true" : "false");
  json.put('}');
}

void write_combat(json_out& json, const scene& from) {
  json.put(',');
  json.key("turn");
  write_index(json, from.turn);
  json.put(',');
  json.key("waiting");
  json.put(from.waiting ? "true" : "false");
  json.put(',');
  json.key("nearest");
  write_index(json, from.nearest);
  write_aim(json, from);
  json.put(',');
  json.key("combatants");
  json.put('[');
  for (std::size_t i = 0; i < from.combatant_count; ++i) {
    if (i != 0) {
      json.put(',');
    }
    write_combatant(json, from.combatants[i]);
  }
  json.put(']');
  json.put(',');
  json.key("window");
  json.put('{');
  json.key("x");
  json.number(from.window_x);
  json.put(',');
  json.key("y");
  json.number(from.window_y);
  json.put(',');
  json.key("rows");
  write_cells(json, from.ground, scene_combat_side);
  json.put('}');
}

}  // namespace

const char* scene_trouble_name(scene_trouble trouble) noexcept {
  switch (trouble) {
    case scene_trouble::none:
      return "none";
    case scene_trouble::no_program:
      return "no_program";
    case scene_trouble::wrong_binary:
      return "wrong_binary";
    case scene_trouble::elsewhere:
      return "elsewhere";
  }
  return "unknown";
}

const char* scene_face_name(scene_face face) noexcept {
  switch (face) {
    case scene_face::open:
      return "open";
    case scene_face::wall:
      return "wall";
    case scene_face::opening:
      return "opening";
    case scene_face::door:
      return "door";
    case scene_face::shut:
      return "shut";
  }
  return "unknown";
}

const char* scene_facing_name(std::uint8_t facing) noexcept {
  switch (facing) {
    case scene_north:
      return "north";
    case scene_east:
      return "east";
    case scene_south:
      return "south";
    case scene_west:
      return "west";
    case scene_north_east:
      return "northeast";
    case scene_south_east:
      return "southeast";
    case scene_south_west:
      return "southwest";
    case scene_north_west:
      return "northwest";
    default:
      return "unknown";
  }
}

const char* scene_move_name(scene_move move) noexcept {
  switch (move) {
    case scene_move::open:
      return "open";
    case scene_move::blocked:
      return "blocked";
    case scene_move::river:
      return "river";
    case scene_move::edge:
      return "edge";
  }
  return "unknown";
}

const char* scene_aim_mode_name(scene_aim_mode mode) noexcept {
  switch (mode) {
    case scene_aim_mode::none:
      return "none";
    case scene_aim_mode::target:
      return "target";
    case scene_aim_mode::manual:
      return "manual";
  }
  return "unknown";
}

const char* scene_side_name(scene_side side) noexcept {
  switch (side) {
    case scene_side::party:
      return "party";
    case scene_side::enemy:
      return "enemy";
  }
  return "unknown";
}

const char* scene_status_name(scene_status status) noexcept {
  switch (status) {
    case scene_status::okay:
      return "okay";
    case scene_status::animated:
      return "animated";
    case scene_status::temporarily_gone:
      return "temporarily_gone";
    case scene_status::running:
      return "running";
    case scene_status::unconscious:
      return "unconscious";
    case scene_status::dying:
      return "dying";
    case scene_status::dead:
      return "dead";
    case scene_status::stoned:
      return "stoned";
    case scene_status::gone:
      return "gone";
  }
  return "unknown";
}

scene_trouble read_scene_in(const program_profile& program,
                            std::span<const std::uint8_t> ram,
                            std::uint32_t data_base, const automap_state* kept,
                            const scene_aim_frame* aim, scene& out) noexcept {
  out = {};
  sha256_digest digest{};
  const scene_facts* facts = parse_digest(program.fingerprint, digest)
                                 ? scene_facts_for(digest)
                                 : nullptr;
  if (facts == nullptr) {
    return scene_trouble::wrong_binary;
  }
  const scene_facts& f = *facts;
  const program_profile& profile = f.profile;
  const scene_memory memory_now(ram, data_base);
  if (memory_now.data(profile.data_in_transition) != 0) {
    return scene_trouble::elsewhere;
  }
  bool found = false;
  const std::uint8_t mode = memory_now.data(profile.data_game_mode);
  if (mode == profile.mode_adventure) {
    found = (f.overland_is_adventuring && read_overland(f, memory_now, out)) ||
            read_explore(f, memory_now, kept, out);
  } else if (mode == profile.mode_travel) {
    found = read_travel(f, memory_now, out) ||
            read_overland(f, memory_now, out) ||
            read_journey(f, memory_now, out);
  } else if (mode == profile.mode_combat) {
    found = read_combat(f, memory_now, aim, out);
  }
  if (!found) {
    out = {};
    return scene_trouble::elsewhere;
  }
  return scene_trouble::none;
}

scene_trouble read_scene(const machine& box, scene& out) noexcept {
  out = {};
  const seam_engine& seams = box.seams();
  if (!seams.have_program() || !seams.image_resident()) {
    return scene_trouble::no_program;
  }
  // The explored map is the automap's, and only while it is on is it
  // being kept: with it off, no cell is "explored" because nothing looked.
  const automap_state* kept = seams.status("automap").state == seam_state::on
                                  ? &box.automap()
                                  : nullptr;
  if (digest_is(seams.program(), dark_queen::fingerprint)) {
    const cpu::registers& regs = box.processor().regs();
    return dark_queen::read_scene(
        box.memory().ram(), seams.image_base(),
        {.segment = regs[cpu::sreg::ss], .offset = regs[cpu::reg16::sp]}, kept,
        out);
  }
  if (digest_is(seams.program(), tithe::fingerprint)) {
    return tithe::read_scene(box.memory().ram(), seams.image_base(), kept, out);
  }
  const scene_facts* facts = scene_facts_for(seams.program());
  if (facts == nullptr) {
    return scene_trouble::wrong_binary;
  }
  const program_profile& profile = facts->profile;
  // The aim bar's frame is noted by `modern-controls`, and only while it is
  // on is anything watching the bar.
  scene_aim_frame aim{};
  const bool aim_kept = aim_watch_now(box, aim);
  return read_scene_in(profile, box.memory().ram(),
                       seams.image_base() + profile.dgroup_offset(), kept,
                       aim_kept ? &aim : nullptr, out);
}

std::size_t scene_json(const scene& from, std::span<char> out) noexcept {
  json_out json(out);
  if (from.screen == scene_screen::none) {
    json.put("null");
    return json.finish();
  }
  json.put('{');
  json.key("screen");
  json.string(from.screen == scene_screen::explore   ? "explore"
              : from.screen == scene_screen::travel  ? "travel"
              : from.screen == scene_screen::journey ? "journey"
                                                     : "combat");
  json.put(',');
  json.key("disk");
  json.number(from.disk);
  json.put(',');
  json.key("area");
  json.number(from.area);
  json.put(',');
  if (from.screen == scene_screen::journey) {
    // A journey has no map with a name, no square and no facing: a place.
    json.key("place");
    if (from.place_length == 0) {
      json.put("null");
    } else {
      json.string(std::string_view{from.place.data(), from.place_length});
    }
    json.put('}');
    return json.finish();
  }
  json.key("zone");
  json.string(std::string_view{from.zone.data(), from.zone_length});
  if (from.screen == scene_screen::combat) {
    // A fight has no one square for the party: each figure has its own.
    write_combat(json, from);
    json.put('}');
    return json.finish();
  }
  json.put(',');
  json.key("x");
  json.number(from.x);
  json.put(',');
  json.key("y");
  json.number(from.y);
  json.put(',');
  json.key("facing");
  json.string(scene_facing_name(from.facing));
  if (from.numbered || (from.screen == scene_screen::explore &&
                        from.facing != from.stored_facing)) {
    // The square on the loaded grid the line's is drawn from, and the
    // party's facing there: what `around` and `view` are of.
    json.put(',');
    json.key("stored");
    json.put('{');
    json.key("x");
    json.number(from.stored_x);
    json.put(',');
    json.key("y");
    json.number(from.stored_y);
    json.put(',');
    json.key("facing");
    json.string(scene_facing_name(from.stored_facing));
    json.put('}');
  }
  if (from.screen == scene_screen::explore) {
    write_explore(json, from);
  } else {
    write_travel(json, from);
  }
  json.put('}');
  return json.finish();
}

}  // namespace amberfolio::machine
