// SPDX-License-Identifier: AGPL-3.0-only
//
// The interior map's format, its door rule, its sight rule and its names
// (automap_faces.h), shared by the automap panel and the scene read.

#include "automap_faces.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/automap.h"

namespace amberfolio::machine::map_format {
namespace {

/// One WALLDEF block known to hold door graphics, and which of its five
/// rows they are on.
///
/// Facts about the shipped data — a disk number, a block number and a
/// bitmap of row indices — derived by sweeping every shut face in the
/// area files and asking which wall set was loaded for it. No byte of
/// anything is here and neither is any picture: this says *where* the
/// doors are, and the player's own copy says what they look like.
///
/// The durable identity of a wall graphic is (disk, WALLDEF block, row):
/// the same block reused in another slot or another area is the same
/// pictures. That is what the table is keyed on, and it is why it is a
/// fact table rather than a list of areas. It is consulted because the
/// evidence is scattered: five sub-maps of one castle share a wall set and
/// the shut instances are on three of them, so without it the other two
/// would call their doors archways.
///
/// `rows` is a bit for each of the block's five rows, and, for a block of
/// two sets, bits 5 to 9 for its second set's: the slot that set fills has
/// no block number of its own.
struct door_graphics {
  std::uint8_t disk;
  std::uint16_t block;
  std::uint16_t rows;
};

constexpr std::array<door_graphics, 19> door_table{
    {{.disk = 1, .block = 1, .rows = 0x10},
     {.disk = 1, .block = 3, .rows = 0x10},
     {.disk = 2, .block = 1, .rows = 0x10},
     {.disk = 2, .block = 2, .rows = 0x10},
     {.disk = 2, .block = 4, .rows = 0x10},
     {.disk = 2, .block = 9, .rows = 0x01},
     {.disk = 2, .block = 19, .rows = 0x11},
     {.disk = 3, .block = 1, .rows = 0x10},
     {.disk = 3, .block = 3, .rows = 0x02},
     {.disk = 4, .block = 1, .rows = 0x10},
     {.disk = 4, .block = 3, .rows = 0x10},
     {.disk = 4, .block = 20, .rows = 0x10},
     {.disk = 4, .block = 22, .rows = 0x10},
     {.disk = 5, .block = 1, .rows = 0x10},
     {.disk = 5, .block = 24, .rows = 0x09},
     {.disk = 6, .block = 2, .rows = 0x10},
     {.disk = 6, .block = 6, .rows = 0x08},
     {.disk = 7, .block = 1, .rows = 0x10},
     {.disk = 8, .block = 18, .rows = 0x08}}};

/// Curse of the Azure Bonds' door graphics (#555), derived the same way
/// from that program's own data: every shut face on its sixteen grids,
/// and the wall set each grid's script loads with it. Two refinements,
/// both facts about that data rather than choices about a picture:
///
///   * A block whose WALLDEF rows and tiles are the same bytes on several
///     disks is the same pictures there (block 3 on disks 2, 3, 4 and 6;
///     block 8 on disks 4 and 5), so a row seen shut on one of them is a
///     door on each. Block 3's first row is Tilverton's arched doors,
///     passable there and never shut, and shut on disks 3 and 4.
///   * A row whose faces are mostly solid walls, with one or a few of
///     them shut, is a wall standing in for a hidden door, not a door
///     graphic: four rows (block 7's fourth, block 9's first two and block
///     10's third), and the last of them is passable sixty times.
constexpr std::array<door_graphics, 17> curse_door_table{
    {{.disk = 2, .block = 1, .rows = 0x10},
     {.disk = 2, .block = 2, .rows = 0x02},
     {.disk = 2, .block = 3, .rows = 0x01},
     {.disk = 2, .block = 4, .rows = 0x10},
     {.disk = 3, .block = 3, .rows = 0x01},
     {.disk = 3, .block = 5, .rows = 0x14},
     {.disk = 3, .block = 6, .rows = 0x10},
     {.disk = 3, .block = 7, .rows = 0x12},
     {.disk = 4, .block = 3, .rows = 0x01},
     {.disk = 4, .block = 8, .rows = 0x18},
     {.disk = 4, .block = 9, .rows = 0x10},
     {.disk = 4, .block = 10, .rows = 0x10},
     {.disk = 4, .block = 11, .rows = 0x14},
     {.disk = 5, .block = 8, .rows = 0x18},
     {.disk = 5, .block = 12, .rows = 0x18},
     {.disk = 6, .block = 3, .rows = 0x01},
     {.disk = 6, .block = 13, .rows = 0x10}}};

/// Champions of Krynn's door graphics, derived as Curse's are: every shut
/// face on its sixteen grids, and the wall sets each grid's script loads.
constexpr std::array<door_graphics, 11> champions_door_table{
    {{.disk = 1, .block = 1, .rows = 0x0C0},
     {.disk = 1, .block = 3, .rows = 0x048},
     {.disk = 2, .block = 5, .rows = 0x048},
     {.disk = 2, .block = 7, .rows = 0x008},
     {.disk = 2, .block = 8, .rows = 0x001},
     {.disk = 2, .block = 19, .rows = 0x038},
     {.disk = 2, .block = 21, .rows = 0x018},
     {.disk = 3, .block = 10, .rows = 0x010},
     {.disk = 3, .block = 11, .rows = 0x008},
     {.disk = 3, .block = 13, .rows = 0x018},
     {.disk = 3, .block = 17, .rows = 0x004}}};

/// Gateway to the Savage Frontier's door graphics, by (disk, block, row) as
/// Curse's are. Every row of a wall set that is a door in the picture is one,
/// whether a map has it shut anywhere or not: a set is the same picture on
/// every disk it is on, and the rows left out are walls, hedges, windows,
/// water and open archways.
constexpr std::array<door_graphics, 22> gateway_door_table{
    {{.disk = 2, .block = 3, .rows = 0x01},
     {.disk = 2, .block = 5, .rows = 0x14},
     {.disk = 2, .block = 12, .rows = 0x0A},
     {.disk = 2, .block = 31, .rows = 0x01},
     {.disk = 2, .block = 36, .rows = 0x17},
     {.disk = 3, .block = 2, .rows = 0x12},
     {.disk = 3, .block = 3, .rows = 0x01},
     {.disk = 3, .block = 4, .rows = 0x14},
     {.disk = 3, .block = 9, .rows = 0x12},
     {.disk = 3, .block = 12, .rows = 0x0A},
     {.disk = 3, .block = 30, .rows = 0x06},
     {.disk = 3, .block = 36, .rows = 0x17},
     {.disk = 4, .block = 4, .rows = 0x14},
     {.disk = 4, .block = 8, .rows = 0x10},
     {.disk = 4, .block = 9, .rows = 0x12},
     {.disk = 4, .block = 31, .rows = 0x01},
     {.disk = 5, .block = 4, .rows = 0x14},
     {.disk = 5, .block = 7, .rows = 0x12},
     {.disk = 5, .block = 9, .rows = 0x12},
     {.disk = 5, .block = 30, .rows = 0x06},
     {.disk = 6, .block = 5, .rows = 0x14},
     {.disk = 6, .block = 30, .rows = 0x06}}};

/// Treasures of the Savage Frontier's door graphics. No face on its grids is
/// shut, so the rows are the ones whose head-on picture is a door leaf, as
/// `whole_set_doors` has them for its elder; but its scripts hang up to
/// three wall sets at a time, five faces from each. A set whose next slot is
/// empty goes on into it, which blocks 1 and 2 are drawn for.
constexpr std::array<door_graphics, 11> treasures_door_table{
    {{.disk = 1, .block = 1, .rows = 0x2CCC},     // 3, 4, 7, 8, 11, 12, 14
     {.disk = 1, .block = 2, .rows = 0x0F08},     // 4, 9, 10, 11, 12
     {.disk = 1, .block = 7, .rows = 0x0012},     // 2, 5
     {.disk = 1, .block = 8, .rows = 0x0014},     // 3, 5
     {.disk = 1, .block = 9, .rows = 0x0012},     // 2, 5
     {.disk = 1, .block = 10, .rows = 0x0012},    // 2, 5
     {.disk = 1, .block = 12, .rows = 0x0014},    // 3, 5
     {.disk = 1, .block = 13, .rows = 0x0017},    // 1, 2, 3, 5
     {.disk = 1, .block = 14, .rows = 0x0001},    // 1
     {.disk = 1, .block = 15, .rows = 0x0010},    // 5
     {.disk = 1, .block = 16, .rows = 0x0010}}};  // 5

/// Is this face a door?
///
/// A shut one always is. A passable one is a door when its nibble is a
/// door graphic — and when *nothing at all* is known about this map's
/// wall sets, every passable face is a door, which is the pre-nibble rule
/// and is better than calling none.
[[nodiscard]] bool is_door(std::uint8_t face, std::uint8_t style,
                           std::uint16_t doors) noexcept {
  if (face == 0 || style == face_solid) {
    return false;
  }
  if (style >= face_shut_door) {
    return true;
  }
  if (doors == 0) {
    return true;
  }
  return ((doors >> face) & 1U) != 0;
}

/// Which of the four rules made this face a door (#268). Called only where
/// `is_door` has already said yes, so it is a classification and not a
/// second decision.
[[nodiscard]] automap_door_evidence evidence_for(std::uint8_t face,
                                                 std::uint8_t style,
                                                 std::uint16_t doors,
                                                 std::uint16_t seen) noexcept {
  if (style >= face_shut_door) {
    return automap_door_evidence::shut;
  }
  if (doors == 0) {
    return automap_door_evidence::no_evidence;
  }
  return ((seen >> face) & 1U) != 0 ? automap_door_evidence::seen_kind
                                    : automap_door_evidence::table_kind;
}

/// Whether sight crosses a border: both faces absent (`sight_from`).
[[nodiscard]] bool sight_crosses(const grid& map, unsigned x, unsigned y,
                                 unsigned lane, unsigned nx,
                                 unsigned ny) noexcept {
  return face_of(map, x, y, lane) == 0 &&
         face_of(map, nx, ny, opposite(lane)) == 0;
}

/// A friendly name for a map, by the two bytes the program tells one from
/// another with: the disk its files come from and the area's script id.
///
/// **A name is a fact** (CONTRIBUTING.md: "a SHA-256, a name, and the
/// offsets a fact table needs"). This is a table of short labels for
/// places, of the same kind as the addresses and the door table beside
/// it, and not a line of anybody's prose. It has to be a table because
/// the program holds no such string anywhere to read: the names live in
/// its scripts as narration, and each of these was derived from one.
/// Carried from the proven design, which is what PLAN.md §5 means by
/// re-expressing it as-is.
///
/// The id is the *script* id, and a sub-map that a script swaps in under
/// a fixed area keeps its parent's — so most of those need no row of their
/// own. The third byte of the map identity is what tells them apart for
/// the fog (`automap.h`), and usually to a player they are the same place.
/// Where they are not, `sub_map_names` names the sub-map by that byte.
///
/// A `|` is a soft break (`soft_break`): a point inside a word where the
/// panel may split the label across two lines of its band with a hyphen.
/// Six of these have a word longer than the band is wide, and each
/// carries one at a syllable.
struct zone_name {
  std::uint8_t disk;
  std::uint8_t area;
  std::string_view name;
};

constexpr std::array<zone_name, 29> zone_names{
    {{.disk = 1, .area = 18, .name = "PODOL PLAZA"},
     {.disk = 1, .area = 24, .name = "TEMPLE OF BANE"},
     {.disk = 2, .area = 9, .name = "STOJANOW GATE"},
     {.disk = 2, .area = 15, .name = "MENDOR'S LIBRARY"},
     {.disk = 2, .area = 20, .name = "SLUMS"},
     {.disk = 3, .area = 0, .name = "NEW PHLAN"},
     {.disk = 3, .area = 8, .name = "CITY HALL"},
     {.disk = 3, .area = 11, .name = "TRAINING HALL"},
     {.disk = 3, .area = 14, .name = "KOVEL MANSION"},
     {.disk = 4, .area = 2, .name = "TEXTILE HOUSE"},
     {.disk = 4, .area = 10, .name = "VALHIN|GEN GRAVE|YARD"},
     {.disk = 4, .area = 21, .name = "SOKAL KEEP"},
     {.disk = 5, .area = 3, .name = "VALJEVO CASTLE"},
     {.disk = 5, .area = 4, .name = "VALJEVO CASTLE"},
     {.disk = 5, .area = 5, .name = "VALJEVO CASTLE"},
     {.disk = 5, .area = 6, .name = "VALJEVO CASTLE"},
     {.disk = 5, .area = 7, .name = "VALJEVO CASTLE"},
     {.disk = 6, .area = 1, .name = "BUCCA|NEER BASE"},
     {.disk = 6, .area = 19, .name = "DRAGON'S CAVE"},
     {.disk = 6, .area = 25, .name = "WILDER|NESS"},
     {.disk = 6, .area = 28, .name = "ZHENTIL OUTPOST"},
     {.disk = 7, .area = 17, .name = "NOMAD CAMP"},
     {.disk = 7, .area = 22, .name = "SORCER|ER'S ISLAND"},
     {.disk = 7, .area = 23, .name = "YARASH'S PYRAMID"},
     {.disk = 7, .area = 26, .name = "WILDER|NESS"},
     {.disk = 8, .area = 13, .name = "KOBOLD CAVES"},
     {.disk = 8, .area = 16, .name = "LIZARD|MAN KEEP"},
     {.disk = 8, .area = 27, .name = "WILDER|NESS"},
     {.disk = 8, .area = 29, .name = "KUTO'S WELL"}}};

/// Curse of the Azure Bonds' maps (#555), by (disk, area) as above. The
/// names are the area names of a public walkthrough's index
/// (gamebanshee.com's, docs/seams.md §10 has the pages), nominative facts
/// as the wilderness lairs' names are, and each is matched to its area by
/// the walkthrough's own numbered places against what that area's script
/// does there, and by which areas its exits lead to. Two areas share
/// Tilverton's grid, the town and the guild east of it, and two the pit's;
/// the Temple of Bane and the court are scripts over Zhentil Keep's grid.
/// The three grids a search beside a town reaches are each shared by more
/// than one town's search, so they have no row and are `AREA <n>`.
constexpr std::array<zone_name, 18> curse_zone_names{
    {{.disk = 2, .area = 1, .name = "TILVER|TON"},
     {.disk = 2, .area = 2, .name = "THIEVES' GUILD"},
     {.disk = 2, .area = 3, .name = "TILVER|TON SEWERS"},
     {.disk = 2, .area = 4, .name = "FIRE KNIVES HIDEOUT"},
     {.disk = 3, .area = 16, .name = "YULASH"},
     {.disk = 3, .area = 17, .name = "PIT OF MOANDER"},
     {.disk = 3, .area = 18, .name = "PIT OF MOANDER"},
     {.disk = 4, .area = 32, .name = "ZHENTIL KEEP"},
     {.disk = 4, .area = 33, .name = "TEMPLE OF BANE"},
     {.disk = 4, .area = 34, .name = "BEHOLDER CAVE"},
     {.disk = 4, .area = 35, .name = "ZHENTIL KEEP"},
     {.disk = 4, .area = 37, .name = "OXAM'S TOWER"},
     {.disk = 5, .area = 49, .name = "HAP"},
     {.disk = 5, .area = 50, .name = "DRACO|LICH CAVE"},
     {.disk = 5, .area = 51, .name = "WIZARD'S TOWER"},
     {.disk = 6, .area = 64, .name = "BURIAL GLEN"},
     {.disk = 6, .area = 66, .name = "RUINS OF MYTH DRANNOR"},
     {.disk = 6, .area = 67, .name = "GRAND RUINED TEMPLE"}}};

/// Secret of the Silver Blades' maps (#609), by (disk, area) as above: the
/// disk is the number in the script file's name (`ECL<n>.DAX`). The names
/// are the area names of the same site's walkthrough of that game
/// (docs/seams.md §10 has the pages), each matched as Curse's are. A
/// script may hold several of the walkthrough's levels: the mine's wheel
/// lift sends levels 1 to 4 to area 49 and 5 to 8 to area 50, and the
/// dungeon's three pages are three scripts. Area 51 is the mine's temple
/// level, level 9 and level B, which no one page covers, so it is the
/// mine's. Areas 98 and 99 are the castle's last level, one grid. The
/// opening (17), the title's demonstration (3) and the wheel lift (48),
/// where no party stands at its bar, have no row.
constexpr std::array<zone_name, 19> secret_zone_names{
    {{.disk = 1, .area = 16, .name = "NEW VERDI|GRIS"},
     {.disk = 1, .area = 32, .name = "RUINS"},
     {.disk = 1, .area = 33, .name = "WELL OF KNOWL|EDGE"},
     {.disk = 1, .area = 34, .name = "BLACK CIRCLE HQ"},
     {.disk = 2, .area = 49, .name = "MINE LEVELS 1-4"},
     {.disk = 2, .area = 50, .name = "MINE LEVELS 5-8"},
     {.disk = 2, .area = 51, .name = "MINES"},
     {.disk = 2, .area = 52, .name = "TEMPLE OF TYR"},
     {.disk = 2, .area = 64, .name = "DUNGEON LEVELS 10-7"},
     {.disk = 2, .area = 65, .name = "DUNGEON LEVELS 6-3"},
     {.disk = 2, .area = 66, .name = "DUNGEON LEVELS 2-1"},
     {.disk = 2, .area = 68, .name = "DRIDER BASE"},
     {.disk = 3, .area = 80, .name = "WESTERN CRE|VASSES"},
     {.disk = 3, .area = 81, .name = "FROST GIANT VILLAGE"},
     {.disk = 3, .area = 82, .name = "EASTERN CRE|VASSES"},
     {.disk = 3, .area = 96, .name = "CASTLE LEVEL 1"},
     {.disk = 3, .area = 97, .name = "CASTLE LEVEL 2"},
     {.disk = 3, .area = 98, .name = "CASTLE LEVEL 3"},
     {.disk = 3, .area = 99, .name = "CASTLE LEVEL 3"}}};

/// One level of an area whose script runs several on its one grid (#652):
/// looked up before `zone_names`, by the level the program keeps
/// (`program_profile::area_level`). Every area with a row here keeps a
/// level (`area_keeps_levels`).
///
/// Secret of the Silver Blades' mine: the wheel lift's script puts levels
/// 1 to 4 in area 49 and 5 to 8 in area 50, both on geometry block 48, and
/// the temple level (0), 9 and B (10) in area 51 on block 49. Each level's
/// script numbers its squares from the lift's `50,50`.
struct level_name {
  std::uint8_t disk;
  std::uint8_t area;
  std::uint8_t level;
  std::string_view name;
};

constexpr std::array<level_name, 11> secret_level_names{
    {{.disk = 2, .area = 49, .level = 1, .name = "MINE LEVEL 1"},
     {.disk = 2, .area = 49, .level = 2, .name = "MINE LEVEL 2"},
     {.disk = 2, .area = 49, .level = 3, .name = "MINE LEVEL 3"},
     {.disk = 2, .area = 49, .level = 4, .name = "MINE LEVEL 4"},
     {.disk = 2, .area = 50, .level = 5, .name = "MINE LEVEL 5"},
     {.disk = 2, .area = 50, .level = 6, .name = "MINE LEVEL 6"},
     {.disk = 2, .area = 50, .level = 7, .name = "MINE LEVEL 7"},
     {.disk = 2, .area = 50, .level = 8, .name = "MINE LEVEL 8"},
     {.disk = 2, .area = 51, .level = 0, .name = "MINE TEMPLE LEVEL"},
     {.disk = 2, .area = 51, .level = 9, .name = "MINE LEVEL 9"},
     {.disk = 2, .area = 51, .level = 10, .name = "MINE LEVEL B"}}};

/// Pools of Darkness' maps, by its script block: the program keeps no disk
/// number, and one disk holds them all. The names are the area names of the
/// same site's walkthrough of that game (docs/seams.md §10 has what each was
/// matched by). Many places run under two or three scripts on one grid, and
/// have a row for each. The last four are the maps the party travels on, a
/// picture with no grid: the overland before the story's end and after it,
/// and the ones of the two lands beyond it, named for the land. Without a
/// row: 20, whose one grid is the overland's eight small places
/// (`pools_lair_grids`), and pages of story.
constexpr std::array<zone_name, 49> pools_zone_names{
    {{.disk = 1, .area = 16, .name = "PHLAN"},
     {.disk = 1, .area = 18, .name = "LIMBO"},
     {.disk = 1, .area = 19, .name = "ZHENTIL KEEP"},
     {.disk = 1, .area = 21, .name = "HILL GIANT STEAD|ING"},
     {.disk = 1, .area = 22, .name = "TAY|DOME'S KEEP"},
     {.disk = 1, .area = 23, .name = "PHLAN"},
     {.disk = 1, .area = 24, .name = "PHLAN"},
     {.disk = 1, .area = 26, .name = "MUL|MASTER"},
     {.disk = 1, .area = 32, .name = "FIRE GIANT CAVE"},
     {.disk = 1, .area = 33, .name = "DRAGON AERIE"},
     {.disk = 1, .area = 34, .name = "THORNE'S CAVE"},
     {.disk = 1, .area = 35, .name = "DROW STRONG|HOLD"},
     {.disk = 1, .area = 36, .name = "BEHOLDER CAVES"},
     {.disk = 1, .area = 37, .name = "CAVE SYSTEM"},
     {.disk = 1, .area = 38, .name = "BEHOLDER CAVES"},
     {.disk = 1, .area = 39, .name = "DAVE'S CHAL|LENGE"},
     {.disk = 1, .area = 40, .name = "DAVE'S CHAL|LENGE"},
     {.disk = 1, .area = 41, .name = "DROW STRONG|HOLD"},
     {.disk = 1, .area = 42, .name = "BEHOLDER CAVES"},
     {.disk = 1, .area = 48, .name = "MAN|SHOON'S TOWER"},
     {.disk = 1, .area = 49, .name = "MAN|SHOON'S TOWER"},
     {.disk = 1, .area = 50, .name = "TEMPLE OF TYR"},
     {.disk = 1, .area = 52, .name = "MOANDER"},
     {.disk = 1, .area = 53, .name = "HEART OF MOANDER"},
     {.disk = 1, .area = 54, .name = "TEMPLE OF TYR"},
     {.disk = 1, .area = 55, .name = "HEART OF MOANDER"},
     {.disk = 1, .area = 64, .name = "DARK PHLAN"},
     {.disk = 1, .area = 65, .name = "GOTH|MENES' PALACE"},
     {.disk = 1, .area = 66, .name = "MYTH DRANNOR"},
     {.disk = 1, .area = 67, .name = "RED TOWER"},
     {.disk = 1, .area = 68, .name = "DROW SLAVE PITS"},
     {.disk = 1, .area = 69, .name = "KALIS|TES' TEMPLE"},
     {.disk = 1, .area = 70, .name = "RED TOWER"},
     {.disk = 1, .area = 71, .name = "DROW SLAVE PITS"},
     {.disk = 1, .area = 72, .name = "KALIS|TES' TEMPLE"},
     {.disk = 1, .area = 73, .name = "GOTH|MENES' PALACE"},
     {.disk = 1, .area = 74, .name = "GOTH|MENES' PALACE"},
     {.disk = 1, .area = 76, .name = "RED TOWER"},
     {.disk = 1, .area = 77, .name = "RED TOWER"},
     {.disk = 1, .area = 81, .name = "TESTING GROUNDS"},
     {.disk = 1, .area = 82, .name = "KALIS|TES' PARLOR"},
     {.disk = 1, .area = 83, .name = "KALIS|TES' DIMEN|SION"},
     {.disk = 1, .area = 84, .name = "KALIS|TES' PARLOR"},
     {.disk = 1, .area = 85, .name = "KALIS|TES' DIMEN|SION"},
     {.disk = 1, .area = 86, .name = "TESTING GROUNDS"},
     {.disk = 1, .area = 17, .name = "MOONSEA"},
     {.disk = 1, .area = 25, .name = "MOONSEA"},
     {.disk = 1, .area = 51, .name = "MOANDER"},
     {.disk = 1, .area = 80, .name = "KALIS|TES' DIMEN|SION"}}};

/// Champions of Krynn's maps, by (disk, area) as Secret's are: the names
/// are the ones the game's own lines use for each place. Areas 97 and 98
/// are one city on one grid (`champions_shared_places`), and areas 32 and
/// 33 two places on one grid, with a map each. Area 16 is the overland, a
/// picture with no grid.
constexpr std::array<zone_name, 18> champions_zone_names{
    {{.disk = 1, .area = 16, .name = "ANSALON"},
     {.disk = 1, .area = 32, .name = "THROTL"},
     {.disk = 1, .area = 33, .name = "THROTL TEMPLE"},
     {.disk = 1, .area = 34, .name = "THROTL CATA|COMBS"},
     {.disk = 2, .area = 48, .name = "GARGATH"},
     {.disk = 2, .area = 49, .name = "GARGATH KEEP"},
     {.disk = 2, .area = 50, .name = "JELEK"},
     {.disk = 2, .area = 64, .name = "NERAKA"},
     {.disk = 2, .area = 66, .name = "NERAKA PRISON"},
     {.disk = 2, .area = 67, .name = "TOMB OF SIR DARGAARD"},
     {.disk = 2, .area = 68, .name = "SOUTHERN OUTPOST"},
     {.disk = 3, .area = 80, .name = "SANCTION"},
     {.disk = 3, .area = 81, .name = "TEMPLE OF HUERZYD"},
     {.disk = 3, .area = 82, .name = "TEMPLE OF DUER|GHAST"},
     {.disk = 3, .area = 96, .name = "FLYING CITADEL"},
     {.disk = 3, .area = 97, .name = "KERNEN"},
     {.disk = 3, .area = 98, .name = "KERNEN"},
     {.disk = 3, .area = 99, .name = "OGRE BASE"}}};

/// Gateway to the Savage Frontier's maps, by (disk, area) as Champions of
/// Krynn's are: the names are the ones the game's own lines use for each
/// place, and the journal's for the two islands. Area 27 is a maze of four
/// grids under one name. Without a row: 21, the overland, whose sheets are
/// named below (`gateway_sub_map_names`); 28 and 82, the story's last pages;
/// and 98 and 99, the makers' own.
constexpr std::array<zone_name, 21> gateway_zone_names{
    {{.disk = 2, .area = 1, .name = "YARTAR"},
     {.disk = 2, .area = 2, .name = "KRAKEN HIDEOUT"},
     {.disk = 2, .area = 3, .name = "NESME"},
     {.disk = 2, .area = 4, .name = "SILVERY|MOON"},
     {.disk = 3, .area = 5, .name = "EVERLUND"},
     {.disk = 3, .area = 6, .name = "NEVER|WINTER"},
     {.disk = 3, .area = 7, .name = "PORT LLAST"},
     {.disk = 3, .area = 9, .name = "HOST|TOWER"},
     {.disk = 3, .area = 14, .name = "SECOMBER"},
     {.disk = 3, .area = 15, .name = "LOUD|WATER"},
     {.disk = 4, .area = 8, .name = "LUSKAN"},
     {.disk = 4, .area = 10, .name = "TUERN"},
     {.disk = 4, .area = 11, .name = "GUNDAR|LUN"},
     {.disk = 4, .area = 12, .name = "UTHERAAL"},
     {.disk = 4, .area = 13, .name = "TRISK"},
     {.disk = 5, .area = 16, .name = "LLORKH"},
     {.disk = 5, .area = 17, .name = "LLORKH DUNGEON"},
     {.disk = 5, .area = 18, .name = "STAR MOUNTS"},
     {.disk = 5, .area = 19, .name = "SUNDABAR"},
     {.disk = 6, .area = 20, .name = "ASCORE"},
     {.disk = 6, .area = 27, .name = "ASCORE MAZE"}}};

/// Death Knights of Krynn's maps, by (disk, area): the disk is the number in
/// the script file's name. The names are the ones the overland's script asks
/// about each place by, and the crypts', the ship's and the keep's floors
/// what their own scripts say. The first is the map the party travels on, a
/// picture with no grid. Without a row: 83, whose one grid is four small
/// places (`knights_lair_grids`), 35, the outpost's vault (a menu), and
/// pages of story.
constexpr std::array<zone_name, 21> knights_zone_names{
    {{.disk = 1, .area = 17, .name = "WILDER|NESS"},
     {.disk = 1, .area = 32, .name = "KALAMAN"},
     {.disk = 1, .area = 33, .name = "VINGAARD KEEP"},
     {.disk = 1, .area = 34, .name = "CEKOS"},
     {.disk = 1, .area = 36, .name = "GARGATH OUTPOST"},
     {.disk = 2, .area = 48, .name = "HIGH CLER|IST'S TOWER"},
     {.disk = 2, .area = 49, .name = "TOWER CRYPTS"},
     {.disk = 2, .area = 50, .name = "MOUNTAIN CAVE"},
     {.disk = 2, .area = 51, .name = "THROTL KEEP"},
     {.disk = 2, .area = 64, .name = "CERBERUS GRAVE|YARD"},
     {.disk = 2, .area = 65, .name = "KUO-TOA SHIP"},
     {.disk = 2, .area = 66, .name = "QUAZLE"},
     {.disk = 2, .area = 67, .name = "TUREF"},
     {.disk = 3, .area = 80, .name = "CERBERUS"},
     {.disk = 3, .area = 81, .name = "DULCIMER"},
     {.disk = 3, .area = 82, .name = "VOICE WOOD"},
     {.disk = 3, .area = 84, .name = "CERBERUS"},
     {.disk = 3, .area = 96, .name = "DARGAARD KEEP"},
     {.disk = 3, .area = 97, .name = "DARGAARD KEEP"},
     {.disk = 3, .area = 98, .name = "DARGAARD KEEP"},
     {.disk = 3, .area = 99, .name = "DAVE'S CHAL|LENGE"}}};

/// Treasures of the Savage Frontier's maps, by script block as Pools of
/// Darkness' are: one disk holds them all. The names are the ones the game's
/// own lines use for each place. Area 21 is the harbour south of Waterdeep;
/// the city itself is only its gate and a scene. Area 51 is the overland, a
/// picture in sheets, one geometry block to a sheet.
constexpr std::array<zone_name, 29> treasures_zone_names{
    {{.disk = 1, .area = 16, .name = "LLORKH"},
     {.disk = 1, .area = 17, .name = "GEIL|DARR'S KEEP"},
     {.disk = 1, .area = 18, .name = "LOUD|WATER"},
     {.disk = 1, .area = 19, .name = "SECOMBER"},
     {.disk = 1, .area = 20, .name = "LEILON"},
     {.disk = 1, .area = 21, .name = "SMUG|GLER'S DOCK"},
     {.disk = 1, .area = 22, .name = "WATER|DEEP CAVERNS"},
     {.disk = 1, .area = 23, .name = "YARTAR"},
     {.disk = 1, .area = 24, .name = "TRIBOAR"},
     {.disk = 1, .area = 25, .name = "LONG|SADDLE"},
     {.disk = 1, .area = 26, .name = "MINTARN"},
     {.disk = 1, .area = 27, .name = "ORLUMBOR"},
     {.disk = 1, .area = 28, .name = "NEVER|WINTER"},
     {.disk = 1, .area = 29, .name = "PORT LLAST"},
     {.disk = 1, .area = 30, .name = "MIRABAR"},
     {.disk = 1, .area = 31, .name = "LUSKAN"},
     {.disk = 1, .area = 32, .name = "RUATHYM"},
     {.disk = 1, .area = 33, .name = "FIRE|SHEAR"},
     {.disk = 1, .area = 34, .name = "FIRE|MINES"},
     {.disk = 1, .area = 35, .name = "AURILSS|BAARG"},
     {.disk = 1, .area = 36, .name = "BJORN'S HOLD"},
     {.disk = 1, .area = 37, .name = "ICEWOLF"},
     {.disk = 1, .area = 38, .name = "FREEZE|FIRE'S LAIR"},
     {.disk = 1, .area = 39, .name = "DAGGER|FORD"},
     {.disk = 1, .area = 40, .name = "WAY INN"},
     {.disk = 1, .area = 47, .name = "FARR WIND|WARD"},
     {.disk = 1, .area = 49, .name = "TOWER OF TWILIGHT"},
     {.disk = 1, .area = 50, .name = "WANDER|ING DWARVES"},
     {.disk = 1, .area = 51, .name = "SAVAGE FRONTIER"}}};

/// A script that carries on in another script's place: the same grid, the
/// same squares, entered by walking on. Its map is the other's.
///
/// Pools of Darkness splits a place's script where it is too long for one
/// block: Phlan's town hall is block 23 on the town's grid, and the town
/// after its return is 24. Mulmaster and Zhentil Keep, two cities on one
/// grid, are not such a pair. One script, 75, ends two places, the Red
/// Tower and Gothmenes' palace, each on the grid the party is on when it
/// starts: its rows are told apart by the geometry block.
struct shared_place {
  std::uint8_t disk;
  std::uint8_t area;
  std::uint8_t place;
  /// The geometry block the row is for, zero for any.
  std::uint8_t geo{};
};

constexpr std::array<shared_place, 20> pools_shared_places{
    {{.disk = 1, .area = 23, .place = 16},
     {.disk = 1, .area = 24, .place = 16},
     {.disk = 1, .area = 38, .place = 36},
     {.disk = 1, .area = 40, .place = 39},
     {.disk = 1, .area = 41, .place = 35},
     {.disk = 1, .area = 42, .place = 36},
     {.disk = 1, .area = 49, .place = 48},
     {.disk = 1, .area = 54, .place = 50},
     {.disk = 1, .area = 55, .place = 53},
     {.disk = 1, .area = 71, .place = 68},
     {.disk = 1, .area = 72, .place = 69},
     {.disk = 1, .area = 73, .place = 65},
     {.disk = 1, .area = 74, .place = 65},
     {.disk = 1, .area = 75, .place = 65, .geo = 65},
     {.disk = 1, .area = 75, .place = 67, .geo = 67},
     {.disk = 1, .area = 76, .place = 70},
     {.disk = 1, .area = 77, .place = 67},
     {.disk = 1, .area = 84, .place = 82},
     {.disk = 1, .area = 85, .place = 83},
     {.disk = 1, .area = 86, .place = 81}}};

/// Champions of Krynn's Kernen is a city's script and its keep's, the
/// second entered by walking on.
constexpr std::array<shared_place, 1> champions_shared_places{
    {{.disk = 3, .area = 98, .place = 97}}};

/// Death Knights of Krynn has the town of Cerberus twice, the script before
/// its trouble and the one after it. Dulcimer, on the same grid, is a town
/// of its own. The outpost's vault is a script of its own under the bank's
/// picture, with the outpost's grid and the party's square on it: a visit
/// is not a way out of the outpost.
constexpr std::array<shared_place, 2> knights_shared_places{
    {{.disk = 1, .area = 35, .place = 36},
     {.disk = 3, .area = 84, .place = 80}}};

/// A script that is a menu under a picture, in the adventuring mode with
/// the last place's grid still loaded and the party's square on it.
///
/// Pools of Darkness' script 27 is one: after the story's end most of the
/// overland's towns are its menu.
struct menu_place {
  std::uint8_t disk;
  std::uint8_t area;
};

constexpr std::array<menu_place, 1> pools_menu_places{
    {{.disk = 1, .area = 27}}};

/// Champions of Krynn's: the overland, the outpost, a script that only
/// sends the party on, and the opening's pages.
constexpr std::array<menu_place, 4> champions_menu_places{
    {{.disk = 1, .area = 16},
     {.disk = 1, .area = 17},
     {.disk = 1, .area = 18},
     {.disk = 1, .area = 36}}};

/// Death Knights of Krynn's is the outpost's vault.
constexpr std::array<menu_place, 1> knights_menu_places{
    {{.disk = 1, .area = 35}}};

/// The door graphics of a WALLDEF block that fills every slot (Pools of
/// Darkness, Death Knights of Krynn), one bit per wall face, bit 1 the
/// first. No face of those programs' maps is shut, so the rows are the ones
/// whose head-on picture is a door leaf; a face that is a way through and
/// not one of them is an opening. Bit 0 is no face: it says the block was
/// measured, for the one that has no door in it.
struct whole_set_doors {
  std::uint16_t block;
  std::uint16_t faces;
};

constexpr std::array<whole_set_doors, 6> pools_door_table{
    {{.block = 1, .faces = 0x5999},    // 3, 4, 7, 8, 11, 12, 14
     {.block = 2, .faces = 0x3A11},    // 4, 9, 11, 12, 13
     {.block = 3, .faces = 0x0619},    // 3, 4, 9, 10
     {.block = 4, .faces = 0x0189},    // 3, 7, 8
     {.block = 5, .faces = 0xC831},    // 4, 5, 11, 14, 15
     {.block = 6, .faces = 0x0001}}};  // none

constexpr std::array<whole_set_doors, 7> knights_door_table{
    {{.block = 1, .faces = 0x6AB1},    // 4, 5, 7, 9, 11, 13, 14
     {.block = 2, .faces = 0x0039},    // 3, 4, 5
     {.block = 3, .faces = 0x0211},    // 4, 9
     {.block = 4, .faces = 0x0015},    // 2, 4
     {.block = 5, .faces = 0x6AB1},    // the first's, in ruins
     {.block = 6, .faces = 0x0101},    // 8
     {.block = 7, .faces = 0x01C9}}};  // 3, 6, 7, 8

/// An area whose faces its wall set alone does not settle.
struct area_faces {
  std::uint8_t disk;
  std::uint8_t area;
  /// Its doors, in place of its wall set's.
  std::uint16_t doors;
  /// Faces that are a way through and look like a wall all the same.
  std::uint16_t walls;
};

/// Death Knights of Krynn has two. Kalaman's bazaar is hung with cloth, face
/// 6: a way through to the grid, a wall to the eye, and to the script a
/// question. The mountain cave is half the hill's own and half built, and
/// its script loads one wall set or the other as the party crosses between;
/// the doors of both, but for face 3, which is a door in the one and the
/// other's arch.
constexpr std::array<area_faces, 2> knights_area_faces{
    {{.disk = 1, .area = 32, .doors = 0x0039, .walls = 0x0040},
     {.disk = 2, .area = 50, .doors = 0x03D1, .walls = 0}}};

/// A grid that is two places to the eye: its script hangs one group of wall
/// sets on this side of a threshold and another on the far side, so the
/// sets loaded now say only what the near side's faces are.
struct two_sided_grid {
  std::uint8_t disk;
  std::uint8_t area;
  /// The squares inside the threshold: a word a row, column 0 the low bit.
  std::array<std::uint16_t, automap_map_side> inside;
  /// The faces that are doors on either side of it.
  std::uint16_t doors_inside;
  std::uint16_t doors_outside;
};

/// Treasures of the Savage Frontier has two, the ends of one tunnel:
/// Orlumbor (the thresholds are the south side of 4,9 and the west side of
/// 7,15) and Farr Windward (the north and the east side of 11,7). Inside is
/// the tunnel, wall set 2; outside the town, sets 10, 11 and 7.
constexpr std::uint16_t tunnel_doors = 0x1E10;  // 4, 9, 10, 11, 12
constexpr std::uint16_t island_doors = 0x9024;  // 2, 5, 12, 15
constexpr std::array<two_sided_grid, 2> treasures_two_sided_grids{
    {{.disk = 1,
      .area = 27,
      .inside = {0x001F, 0x001F, 0x0007, 0x0007, 0x0007, 0x0006, 0x0006, 0x0004,
                 0x000C, 0x000C, 0x007C, 0x007E, 0x00FE, 0x00FC, 0x007C,
                 0x0078},
      .doors_inside = tunnel_doors,
      .doors_outside = island_doors},
     {.disk = 1,
      .area = 47,
      .inside = {0xF000, 0xF000, 0xF000, 0x7000, 0x3800, 0x3800, 0x1800,
                 0x1000},
      .doors_inside = tunnel_doors,
      .doors_outside = island_doors}}};

/// A sub-map that is a district of its own, by the geometry block its
/// parent's script loads. Looked up before `zone_names`.
///
/// The Temple of Bane's script (disk 1, area 24) loads either its own
/// block 24 or block 31, the Wealthy Area beside it, and the two are
/// separate districts of the city. The other swaps keep their parent's
/// name because they are its grounds or its cellar: block 30 is around
/// the Lizardman Keep and block 32 is under Kuto's Well.
struct sub_map_name {
  std::uint8_t disk;
  std::uint8_t area;
  std::uint8_t geo;
  std::string_view name;
};

constexpr std::array<sub_map_name, 1> sub_map_names{
    {{.disk = 1, .area = 24, .geo = 31, .name = "WEALTHY AREA"}}};

/// Gateway to the Savage Frontier's overland: one script over six grids of
/// sixteen by sixteen squares, four in a row from west to east and two south
/// of the middle ones, four squares further east than the grid above.
constexpr std::array<sub_map_name, 6> gateway_sub_map_names{
    {{.disk = 6, .area = 21, .geo = 21, .name = "FRONTIER, FAR WEST"},
     {.disk = 6, .area = 21, .geo = 22, .name = "FRONTIER, WEST"},
     {.disk = 6, .area = 21, .geo = 23, .name = "FRONTIER, EAST"},
     {.disk = 6, .area = 21, .geo = 24, .name = "FRONTIER, FAR EAST"},
     {.disk = 6, .area = 21, .geo = 25, .name = "FRONTIER, SOUTH-WEST"},
     {.disk = 6, .area = 21, .geo = 26, .name = "FRONTIER, SOUTH-EAST"}}};

/// Treasures of the Savage Frontier has one: the ship Port Llast's script
/// puts the party on.
constexpr std::array<sub_map_name, 1> treasures_sub_map_names{
    {{.disk = 1, .area = 29, .geo = 48, .name = "SINKING SHIP"}}};

/// The lairs inside a wilderness area's grid, each by the square the
/// area's script puts the party on when it enters it. Looked up before
/// both tables above, and only on the grid.
///
/// Each wilderness area's script (disks 6 to 8, areas 25 to 27) loads its
/// own geometry block, and that one grid holds every lair the area has:
/// four, three and four separate places walled off from one another,
/// which the script enters at one of its entrance squares at random. The
/// squares are the script's own (its entrance-picking table), and each is
/// also the lair's exit square in the published walkthrough the names are
/// taken from. A lair is the squares a party can walk to from its
/// entrance (`region_of`), and on the shipped grids those regions are
/// disjoint and cover every square anybody can stand on; two of them wrap
/// round the grid's west edge, as the program's own coordinates do.
struct lair {
  std::uint8_t x;
  std::uint8_t y;
  std::string_view name;
};

struct lair_grid {
  std::uint8_t disk;
  std::uint8_t area;
  std::uint8_t geo;
  /// An empty name is no lair. A place in several parts has a row for each,
  /// all of one name.
  std::array<lair, 12> lairs;
};

constexpr std::array<lair_grid, 3> lair_grids{
    {{.disk = 6,
      .area = 25,
      .geo = 25,
      .lairs = {{{.x = 15, .y = 3, .name = "WILD BOAR LAIR"},
                 {.x = 0, .y = 2, .name = "ANKHEG LAIR"},
                 {.x = 0, .y = 9, .name = "THRI-KREEN LAIR"},
                 {.x = 11, .y = 15, .name = "GIANT SNAKE LAIR"}}}},
     {.disk = 7,
      .area = 26,
      .geo = 26,
      .lairs = {{{.x = 2, .y = 3, .name = "GROVE WITH POOL"},
                 {.x = 10, .y = 13, .name = "RUINED HUTS"},
                 {.x = 13, .y = 6, .name = "STIRGE GROVE"}}}},
     {.disk = 8,
      .area = 27,
      .geo = 27,
      .lairs = {{{.x = 0, .y = 3, .name = "WYVERN LAIR"},
                 {.x = 6, .y = 15, .name = "GIANT LIZARD LAIR"},
                 {.x = 12, .y = 15, .name = "GNOLL LAIR"},
                 {.x = 11, .y = 0, .name = "KOBOLD LAIR"}}}}}};

/// Pools of Darkness keeps the overland's small places on one grid too, all
/// of them entered by script 20, each at a square of its own. Walked from
/// those squares the grid is eight parts with nothing left over. The names
/// say what the overland does as the party comes up to each.
constexpr std::array<lair_grid, 1> pools_lair_grids{
    {{.disk = 1,
      .area = 20,
      .geo = 20,
      .lairs = {{{.x = 0, .y = 14, .name = "FARMYARD"},
                 {.x = 0, .y = 9, .name = "VALLEY HUTS"},
                 {.x = 3, .y = 7, .name = "SMALL KEEP"},
                 {.x = 5, .y = 10, .name = "WAYHOUSE"},
                 {.x = 10, .y = 0, .name = "FARM|HOUSE"},
                 {.x = 6, .y = 15, .name = "STOCKADE"},
                 {.x = 5, .y = 7, .name = "SMALL VILLAGE"},
                 {.x = 15, .y = 11, .name = "CROSS|ROADS"}}}}}};

/// Death Knights of Krynn's overland has four of its places on one grid,
/// script 83's: the ship on two decks, the maze in eight parts joined by
/// what its script does, and two of one part each.
constexpr std::array<lair_grid, 1> knights_lair_grids{
    {{.disk = 3,
      .area = 83,
      .geo = 83,
      .lairs = {{{.x = 7, .y = 5, .name = "BEACHED SHIP"},
                 {.x = 0, .y = 0, .name = "BEACHED SHIP"},
                 {.x = 12, .y = 7, .name = "FATHER OF TREES"},
                 {.x = 15, .y = 15, .name = "FARMING VILLAGE"},
                 {.x = 6, .y = 15, .name = "GLUTEN'S MAZE"},
                 {.x = 1, .y = 8, .name = "GLUTEN'S MAZE"},
                 {.x = 3, .y = 8, .name = "GLUTEN'S MAZE"},
                 {.x = 6, .y = 8, .name = "GLUTEN'S MAZE"},
                 {.x = 0, .y = 12, .name = "GLUTEN'S MAZE"},
                 {.x = 1, .y = 9, .name = "GLUTEN'S MAZE"},
                 {.x = 4, .y = 12, .name = "GLUTEN'S MAZE"},
                 {.x = 4, .y = 14, .name = "GLUTEN'S MAZE"}}}}}};

/// Whether a face stops a party: one that exists and is solid. A way
/// through and a door, shut or not, do not.
[[nodiscard]] bool blocks(const grid& map, unsigned x, unsigned y,
                          unsigned lane) noexcept {
  return face_of(map, x, y, lane) != 0 &&
         style_of(map, x, y, lane) == face_solid;
}

using region = place_squares;

/// The squares reachable from (x, y) across borders neither side of which
/// blocks, on the grid as the program treats it: a torus. Unlike sight
/// this has to wrap, because a lair that straddles the edge is one place.
[[nodiscard]] region region_of(const grid& map, unsigned x,
                               unsigned y) noexcept {
  region in{};
  std::array<std::uint8_t, std::tuple_size_v<region>> queue{};
  std::size_t head = 0;
  std::size_t tail = 0;
  const unsigned start = cell_of(x, y);
  in[start] = true;
  queue[tail++] = static_cast<std::uint8_t>(start);
  while (head < tail) {
    const unsigned cell = queue[head++];
    const unsigned cx = cell % automap_map_side;
    const unsigned cy = cell / automap_map_side;
    for (const unsigned lane : lanes) {
      const step to = step_of(lane);
      const auto nx = static_cast<unsigned>(static_cast<int>(cx) + to.dx);
      const auto ny = static_cast<unsigned>(static_cast<int>(cy) + to.dy);
      const unsigned next = cell_of(nx, ny);
      if (in[next] || blocks(map, cx, cy, lane) ||
          blocks(map, nx, ny, opposite(lane))) {
        continue;
      }
      in[next] = true;
      queue[tail++] = static_cast<std::uint8_t>(next);
    }
  }
  return in;
}

/// The lair the party is in, and its squares.
struct lair_found {
  std::string_view name;
  region in{};
};

/// The lair the party is in, or no name: off the grid, on a map with no
/// lairs, or in a region holding no entrance or more than one, which is
/// a map this table was not measured on.
[[nodiscard]] lair_found find_lair(const place_tables& places,
                                   std::uint8_t disk, std::uint8_t area,
                                   std::uint8_t geo,
                                   const zone_place& where) noexcept;

}  // namespace

struct place_tables {
  std::span<const door_graphics> doors;
  std::span<const zone_name> zones;
  std::span<const sub_map_name> sub_maps;
  std::span<const lair_grid> lairs;
  std::span<const level_name> levels;
  /// Only on a program whose WALLDEF block fills every slot, named in the
  /// first.
  std::span<const whole_set_doors> whole_sets{};
  std::span<const area_faces> by_area{};
  std::span<const two_sided_grid> two_sided{};
  std::span<const shared_place> shared{};
  std::span<const menu_place> menus{};
  /// A wall-set slot that holds nothing is zero, and the set before it goes
  /// on into it (Treasures of the Savage Frontier).
  bool empty_slot_is_zero{false};
};

namespace {

constexpr place_tables pool_of_radiance_tables{.doors = door_table,
                                               .zones = zone_names,
                                               .sub_maps = sub_map_names,
                                               .lairs = lair_grids,
                                               .levels = {}};
constexpr place_tables curse_of_the_azure_bonds_tables{
    .doors = curse_door_table,
    .zones = curse_zone_names,
    .sub_maps = {},
    .lairs = {},
    .levels = {}};
constexpr place_tables secret_of_the_silver_blades_tables{
    .doors = {},
    .zones = secret_zone_names,
    .sub_maps = {},
    .lairs = {},
    .levels = secret_level_names};
constexpr place_tables pools_of_darkness_tables{.doors = {},
                                                .zones = pools_zone_names,
                                                .sub_maps = {},
                                                .lairs = pools_lair_grids,
                                                .levels = {},
                                                .whole_sets = pools_door_table,
                                                .shared = pools_shared_places,
                                                .menus = pools_menu_places};
constexpr place_tables champions_of_krynn_tables{
    .doors = champions_door_table,
    .zones = champions_zone_names,
    .sub_maps = {},
    .lairs = {},
    .levels = {},
    .shared = champions_shared_places,
    .menus = champions_menu_places};
constexpr place_tables death_knights_of_krynn_tables{
    .doors = {},
    .zones = knights_zone_names,
    .sub_maps = {},
    .lairs = knights_lair_grids,
    .levels = {},
    .whole_sets = knights_door_table,
    .by_area = knights_area_faces,
    .shared = knights_shared_places,
    .menus = knights_menu_places};
constexpr place_tables gateway_to_the_savage_frontier_tables{
    .doors = gateway_door_table,
    .zones = gateway_zone_names,
    .sub_maps = gateway_sub_map_names,
    .lairs = {},
    .levels = {}};
constexpr place_tables treasures_of_the_savage_frontier_tables{
    .doors = treasures_door_table,
    .zones = treasures_zone_names,
    .sub_maps = treasures_sub_map_names,
    .lairs = {},
    .levels = {},
    .two_sided = treasures_two_sided_grids,
    .empty_slot_is_zero = true};

lair_found find_lair(const place_tables& places, std::uint8_t disk,
                     std::uint8_t area, std::uint8_t geo,
                     const zone_place& where) noexcept {
  if (where.map == nullptr) {
    return {};
  }
  for (const lair_grid& grid : places.lairs) {
    if (grid.disk != disk || grid.area != area || grid.geo != geo) {
      continue;
    }
    lair_found found{.name = {}, .in = region_of(*where.map, where.x, where.y)};
    for (const lair& entrance : grid.lairs) {
      if (entrance.name.empty() || !found.in[cell_of(entrance.x, entrance.y)]) {
        continue;
      }
      if (!found.name.empty()) {
        return {};
      }
      found.name = entrance.name;
    }
    return found;
  }
  return {};
}

}  // namespace

const place_tables& pool_of_radiance_places() noexcept {
  return pool_of_radiance_tables;
}

const place_tables& curse_of_the_azure_bonds_places() noexcept {
  return curse_of_the_azure_bonds_tables;
}

const place_tables& secret_of_the_silver_blades_places() noexcept {
  return secret_of_the_silver_blades_tables;
}

const place_tables& pools_of_darkness_places() noexcept {
  return pools_of_darkness_tables;
}

const place_tables& champions_of_krynn_places() noexcept {
  return champions_of_krynn_tables;
}

const place_tables& gateway_to_the_savage_frontier_places() noexcept {
  return gateway_to_the_savage_frontier_tables;
}

const place_tables& death_knights_of_krynn_places() noexcept {
  return death_knights_of_krynn_tables;
}

const place_tables& treasures_of_the_savage_frontier_places() noexcept {
  return treasures_of_the_savage_frontier_tables;
}

unsigned cell_of(unsigned x, unsigned y) noexcept {
  return ((y & 0x0FU) * automap_map_side) + (x & 0x0FU);
}

std::uint8_t face_of(const grid& map, unsigned x, unsigned y,
                     unsigned lane) noexcept {
  const unsigned cell = cell_of(x, y);
  switch (lane & 7U) {
    case lane_north:
      return static_cast<std::uint8_t>(map[faces_ns + cell] >> 4U);
    case lane_east:
      return static_cast<std::uint8_t>(map[faces_ns + cell] & 0x0FU);
    case lane_south:
      return static_cast<std::uint8_t>(map[faces_sw + cell] >> 4U);
    default:
      return static_cast<std::uint8_t>(map[faces_sw + cell] & 0x0FU);
  }
}

std::uint8_t style_of(const grid& map, unsigned x, unsigned y,
                      unsigned lane) noexcept {
  const std::uint8_t byte = map[face_styles + cell_of(x, y)];
  return static_cast<std::uint8_t>((byte >> (lane & 6U)) & 0x03U);
}

std::uint16_t block_serving(const wall_set_blocks& blocks,
                            std::uint8_t nibble) noexcept {
  if (nibble < 1 || nibble > 15) {
    return wall_set_unknown;
  }
  const std::uint16_t block = blocks[(nibble - 1U) / wall_faces_per_slot];
  return block > 0xFF ? wall_set_unknown : block;
}

door_evidence door_kinds(const place_tables& places, const grid& map,
                         std::uint8_t disk, std::uint8_t area,
                         const wall_set_blocks& blocks) noexcept {
  door_evidence evidence;
  for (unsigned y = 0; y < automap_map_side; ++y) {
    for (unsigned x = 0; x < automap_map_side; ++x) {
      for (const unsigned lane : lanes) {
        const std::uint8_t face = face_of(map, x, y, lane);
        if (face != 0 && style_of(map, x, y, lane) >= face_shut_door) {
          evidence.seen =
              static_cast<std::uint16_t>(evidence.seen | (1U << face));
        }
      }
    }
  }
  for (std::uint8_t nibble = 1; nibble <= 15; ++nibble) {
    std::uint16_t block = block_serving(blocks, nibble);
    auto row = static_cast<unsigned>((nibble - 1U) % wall_faces_per_slot);
    if (places.empty_slot_is_zero) {
      unsigned back = nibble;
      while (block == 0 && back > wall_faces_per_slot) {
        back -= wall_faces_per_slot;
        block = block_serving(blocks, static_cast<std::uint8_t>(back));
        row += wall_faces_per_slot;
      }
    } else if (block == wall_set_unknown && nibble > wall_faces_per_slot) {
      // The slot before may hold a block of two sets, this slot its second.
      block = block_serving(
          blocks, static_cast<std::uint8_t>(nibble - wall_faces_per_slot));
      row += wall_faces_per_slot;
    }
    if (block == wall_set_unknown) {
      continue;
    }
    for (const door_graphics& known : places.doors) {
      if (known.disk == disk && known.block == block &&
          ((known.rows >> row) & 1U) != 0) {
        evidence.from_table =
            static_cast<std::uint16_t>(evidence.from_table | (1U << nibble));
      }
    }
  }
  for (const area_faces& known : places.by_area) {
    if (known.disk == disk && known.area == area) {
      evidence.from_table = known.doors;
      return evidence;
    }
  }
  for (const whole_set_doors& known : places.whole_sets) {
    if (known.block == blocks[0]) {
      evidence.from_table =
          static_cast<std::uint16_t>(evidence.from_table | known.faces);
    }
  }
  return evidence;
}

std::uint16_t doors_at(const place_tables& places, std::uint8_t disk,
                       std::uint8_t area, unsigned x, unsigned y,
                       std::uint16_t loaded) noexcept {
  for (const two_sided_grid& known : places.two_sided) {
    if (known.disk == disk && known.area == area && y < known.inside.size()) {
      return ((known.inside[y] >> x) & 1U) != 0 ? known.doors_inside
                                                : known.doors_outside;
    }
  }
  return loaded;
}

void hang_walls(const place_tables& places, std::uint8_t disk,
                std::uint8_t area, grid& map) noexcept {
  for (const area_faces& known : places.by_area) {
    if (known.disk != disk || known.area != area || known.walls == 0) {
      continue;
    }
    for (unsigned y = 0; y < automap_map_side; ++y) {
      for (unsigned x = 0; x < automap_map_side; ++x) {
        for (const unsigned lane : lanes) {
          if (((known.walls >> face_of(map, x, y, lane)) & 1U) != 0 &&
              style_of(map, x, y, lane) == face_passable) {
            std::uint8_t& styles = map[face_styles + cell_of(x, y)];
            styles = static_cast<std::uint8_t>(styles & ~(3U << (lane & 6U)));
          }
        }
      }
    }
  }
}

border border_of(const grid& map, unsigned x, unsigned y, unsigned lane,
                 std::uint16_t doors, std::uint16_t seen) noexcept {
  const std::uint8_t near_face = face_of(map, x, y, lane);
  const std::uint8_t near_style = style_of(map, x, y, lane);

  const step to = step_of(lane);
  const int nx = static_cast<int>(x & 0x0FU) + to.dx;
  const int ny = static_cast<int>(y & 0x0FU) + to.dy;
  std::uint8_t far_face = 0;
  std::uint8_t far_style = 0;
  if (on_map(nx, ny)) {
    const auto ux = static_cast<unsigned>(nx);
    const auto uy = static_cast<unsigned>(ny);
    far_face = face_of(map, ux, uy, opposite(lane));
    far_style = style_of(map, ux, uy, opposite(lane));
  }
  if (near_face == 0 && far_face == 0) {
    return {};
  }

  border found;
  found.face = near_face != 0 ? near_face : far_face;
  const bool far_shut = far_face != 0 && far_style >= face_shut_door;
  if (near_face != 0) {
    if (is_door(near_face, near_style, doors)) {
      found.kind = border_kind::door;
      found.why = evidence_for(near_face, near_style, doors, seen);
    } else if (far_shut) {
      // A solid or archway face against a shut door recorded only on the
      // far side: still a shut door, because shut belongs to the border.
      found.kind = border_kind::door;
      found.why = automap_door_evidence::shut;
    }
  } else if (is_door(far_face, far_style, doors)) {
    found.kind = border_kind::door;
    found.why = evidence_for(far_face, far_style, doors, seen);
  }
  if (found.kind == border_kind::door) {
    found.shut = found.why == automap_door_evidence::shut;
    return found;
  }
  const std::uint8_t style = near_face != 0 ? near_style : far_style;
  found.kind =
      style == face_passable ? border_kind::passage : border_kind::wall;
  return found;
}

border numbered_border_of(const grid& map, const automap_record& page,
                          unsigned x, unsigned y, unsigned lane,
                          std::uint16_t doors, std::uint16_t seen) noexcept {
  const unsigned turns = automap_state::numbered_turns(page, x, y);
  border found = border_of(map, automap_state::numbered_stored_x(page, x, y),
                           automap_state::numbered_stored_y(page, x, y),
                           stored_lane(lane, turns), doors, seen);
  if (found.kind == border_kind::wall &&
      automap_state::numbered_crossed(page, x, y, lane)) {
    found.kind = border_kind::door;
    found.shut = false;
    found.why = automap_door_evidence::walked;
  }
  return found;
}

std::size_t sight_from(const grid& map, unsigned x, unsigned y, unsigned facing,
                       std::span<sight_cell, sight_cells_max> out) noexcept {
  const unsigned ahead = facing & 7U;
  const unsigned left = (facing + 6U) & 7U;
  const unsigned right = (facing + 2U) & 7U;

  std::size_t count = 0;
  const auto see = [&out, &count](int cx, int cy) {
    out[count++] = {.x = static_cast<std::uint8_t>(cx),
                    .y = static_cast<std::uint8_t>(cy)};
  };

  auto cx = static_cast<int>(x & 0x0FU);
  auto cy = static_cast<int>(y & 0x0FU);
  for (unsigned depth = 0; depth < sight_depth; ++depth) {
    const auto ux = static_cast<unsigned>(cx);
    const auto uy = static_cast<unsigned>(cy);
    see(cx, cy);

    for (const unsigned side : {left, right}) {
      const step to = step_of(side);
      const int nx = cx + to.dx;
      const int ny = cy + to.dy;
      if (on_map(nx, ny) &&
          sight_crosses(map, ux, uy, side, static_cast<unsigned>(nx),
                        static_cast<unsigned>(ny))) {
        see(nx, ny);
      }
    }

    const step forward = step_of(ahead);
    const int nx = cx + forward.dx;
    const int ny = cy + forward.dy;
    if (!on_map(nx, ny) ||
        !sight_crosses(map, ux, uy, ahead, static_cast<unsigned>(nx),
                       static_cast<unsigned>(ny))) {
      break;
    }
    cx = nx;
    cy = ny;
  }
  return count;
}

std::string_view area_label(std::uint8_t area,
                            zone_fallback& fallback) noexcept {
  std::size_t used = 0;
  for (const char ch : std::string_view{"AREA "}) {
    fallback[used++] = ch;
  }
  std::array<char, 3> digits{};
  std::size_t count = 0;
  auto value = static_cast<unsigned>(area);
  do {
    digits[count++] = static_cast<char>('0' + (value % 10U));
    value /= 10U;
  } while (value != 0);
  while (count > 0) {
    fallback[used++] = digits[--count];
  }
  return std::string_view{fallback.data(), used};
}

std::string_view zone_label(const place_tables& places, std::uint8_t disk,
                            std::uint8_t area, std::uint8_t geo,
                            const zone_place& where,
                            zone_fallback& fallback) noexcept {
  const std::string_view lair = find_lair(places, disk, area, geo, where).name;
  if (!lair.empty()) {
    return lair;
  }
  for (const level_name& level : places.levels) {
    if (level.disk == disk && level.area == area &&
        level.level == where.level) {
      return level.name;
    }
  }
  for (const sub_map_name& sub : places.sub_maps) {
    if (sub.disk == disk && sub.area == area && sub.geo == geo) {
      return sub.name;
    }
  }
  for (const zone_name& zone : places.zones) {
    if (zone.disk == disk && zone.area == area) {
      return zone.name;
    }
  }

  return area_label(area, fallback);
}

std::uint8_t place_area(const place_tables& places, std::uint8_t disk,
                        std::uint8_t area, std::uint8_t geo) noexcept {
  for (const shared_place& known : places.shared) {
    if (known.disk == disk && known.area == area &&
        (known.geo == 0 || known.geo == geo)) {
      return known.place;
    }
  }
  return area;
}

bool area_is_a_menu(const place_tables& places, std::uint8_t disk,
                    std::uint8_t area) noexcept {
  return std::ranges::any_of(places.menus, [=](const menu_place& known) {
    return known.disk == disk && known.area == area;
  });
}

bool area_keeps_levels(const place_tables& places, std::uint8_t disk,
                       std::uint8_t area) noexcept {
  for (const level_name& level : places.levels) {
    if (level.disk == disk && level.area == area) {
      return true;
    }
  }
  return false;
}

place_squares place_of(const place_tables& places, std::uint8_t disk,
                       std::uint8_t area, std::uint8_t geo,
                       const zone_place& where) noexcept {
  const lair_found lair = find_lair(places, disk, area, geo, where);
  if (lair.name.empty()) {
    place_squares all{};
    all.fill(true);
    return all;
  }
  return lair.in;
}

}  // namespace amberfolio::machine::map_format
