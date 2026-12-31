// SPDX-License-Identifier: AGPL-3.0-only
//
// The hero-keys piece of `modern-controls` (seam_modern_controls.cpp): the
// number row's 1 to 8 select a party member, and the party list shows each
// member's number (#439).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// All of it addresses, offsets and key codes. Not one byte of the program
// is reproduced here.
//
// **The party is a linked list of records, and one far pointer names the
// selected member.** The head is a far pointer in the data segment
// (`data_roster_head`), each record holds the next member's far pointer at
// `record_next`, and the selected member is another far pointer
// (`data_current_member`), all three the profile's. The program changes the selection through one resident
// routine, the party cursor: **on `G` it steps back** (from the head it
// wraps to the tail, from anyone else it goes to the member whose next is
// the current one), **on `O` it steps forward** (the tail stays where it
// is), and **on any other key it goes to the head**. The callers then
// redraw the party list from the selected member.
//
// **A caller reaches the cursor with a raw key.** The menu-bar routine
// (overlay 25, `0x03BD`) has a raw mode, and in it the extended keys come
// back as their scan codes, `0x47` (Home) as `G` and `0x4F` (End) as `O`,
// and the characters `1` to `9` come back translated through a table in
// the data segment into the movement letters the keypad's layout implies
// (`7` as `G`, `1` as `O`, `8` as `H`, and so on). The callers named
// below hand `G` and `O` to the cursor and redraw. The program cannot
// tell the number row from the keypad, because it reads the character;
// the BIOS ring carries the scan code as well, which is the whole of how
// this seam can: the number row is scan `0x02` to `0x09` for `1` to `8`,
// the keypad's digits with NumLock on are scan `0x47` to `0x51`.
//
// **The party list is drawn by one resident routine** (the roster
// drawer), whose frame is a fact the seam leans on: the column the names
// start at (a byte, one for the main menu and `0x11` beside the viewport),
// the row it is on (a byte, four for the first member and one more each),
// and the far pointer to the record being drawn. For each member it clears
// the row from that column to `0x26`, draws the name there, and then draws
// the armour class and the hit points in columns of their own (from `0x20`
// and `0x24`, right-aligned). A name is at most fifteen characters, so in
// the column beside the viewport it fills `0x11` to `0x1F`. Above the list
// the drawer draws a heading, `Name` at the names' column and `AC  HP` at
// column `0x21` (one string: the armour class heading is its first two
// characters and the hit points' its last two), from a copy it makes in its
// own frame, on row two.
//
//
// What the seam does
// ------------------
//
// **Keys: one point, at the call into the key-read routine inside the
// menu-bar routine** (overlay 25 `0x0572`, the point `bar-keys` is at
// too; the two do not meet, since each looks at its own keys). A
// number-row digit `1` to `8` at the head of the BIOS ring, from a caller
// in the table below, selects that member by **driving the program's own
// cursor**: the handler puts the selection on the target's successor (or
// on the head, for the last member and for a party of one) and rewrites
// the keystroke to Home. The caller reads Home as `G`, hands it to the
// cursor, and the cursor steps back onto the target, and the caller
// redraws the party list. Nothing is drawn here, and the selection is
// written only to a place the program would have put it itself.
//
// A digit with no member behind it is rewritten to the key the program
// throws away (`seam_key_read.h`): the routine goes back to waiting where
// it was. `9` and `0`, the keypad's digits, and every caller not in the
// table are left alone. The caller is identified by the routine's far
// return address, overlay-qualified, as `bar-keys` identifies its own.
//
// **At a bar that is not raw** (#469). The door bars, camp's Portraits and
// Monsters bar and the save slot bar are callers of the same routine with
// raw mode off, and their screen shows the party list. The routine throws
// Home away for them, so there is no caller to drive. The seam does what
// the caller would have done: it puts the target in the selected-member
// pointer and calls the roster drawer itself, through the engine's call
// batch, and answers the key with the one the program throws away. That
// step, the party list it reads the target out of and the table of those
// callers are shared with `list-arrows` (seam_party_select.h). A digit that
// is one of the bar's own command letters stays the bar's: the bar string
// in the routine's frame is read for it.
//
// **Display: two points in the roster drawer**, both `inside_calls`, since
// the automap and the journal give the roster back through a batch of the
// program's own calls. They share one state, the column byte of the
// drawer's frame, which the program reads for nothing between the two:
//
//   * after the row has been cleared and before the name is drawn, the
//     column goes up by two, and the member's number is drawn at the old
//     column in white by the program's own glyph routine, called by hand
//     with its far return aimed at this very point (the point is reached
//     again, finds the column already moved, and lets the program go on).
//     The name is then drawn two columns to the right by the program's
//     own routines, in the status colour it would have had;
//   * after the name and before the armour class, a name that now ends
//     past column `0x20` has its tail cleared, columns `0x21` up to its
//     end, by the program's own clear routine, called the same way; then
//     the column goes back.
//     **The column is left as the program had it** at every other arrival.
//
// **From the whole list on** (#656). The numbers start at the first draw of
// the whole list after the seam comes on, which the heading's point notes
// in the seam's own word: until then the row and armour class points leave
// a row the program's, so a seam switched on with the list up never lays a
// numbered row over unnumbered ones (Secret of the Silver Blades' picker
// draws one row again, over the old, without clearing it).
//
// **Switched off with the numbered list up** (#665), the other way round.
// On Secret of the Silver Blades the piece holds the switch-off for its own
// points (`hold_for_piece`) from a numbered whole draw until the roster is
// drawn whole beside the viewport; on the first two programs the list is
// the main menu's, whose cursor holds it. While the seam is stopping the
// key point at the caller has the program's roster drawer draw the whole
// list again from the member selected now, with the numbers already off,
// before the key is read, and lets go; a whole draw the program makes
// itself meanwhile is the same give-back. A row drawn again before then
// keeps the numbered layout of the list under it.
//
// **What a long name keeps.** Beside the viewport the name field is
// columns `0x13` to `0x20` now, fourteen, so a name of fifteen characters
// shows its first fourteen. The armour class is right-aligned in `0x21` to
// `0x23` now, so a name that ends at `0x20` has no neighbour on its right.
// On the main menu, where the names start at column one, there is room for
// every name in full.
//
// Everything drawn is drawn by the program's own routines, so the faces
// (`font-sans`, `font-chisel`) letter the numbers as they letter the names.
//
// **Checks the frames are the frames.** The key handler refuses a party
// list it cannot read (a pointer outside conventional memory, a ninth
// member, no data segment where the facts put it). The roster handlers
// refuse a column or row the facts do not allow. A handler that refuses
// declines and touches nothing.
//
//
// The fidelity claim (docs/seams.md §8.5)
// ---------------------------------------
//
// On, the roster is changed from the first time it is drawn with a member
// in it: the seam is seen as soon as there is a party list to see, so its
// pair is a `contrast`, not an `identical`. With no digit pressed the
// machine differs from the seam-off run only by what the roster drawer
// does (the display, and the drawer's own frame while it runs).
//
//
// What it is not yet, at the point of definition (docs/seams.md §8.5)
// -------------------------------------------------------------------
//
// **On Curse of the Azure Bonds** (#555) the piece is the same: the main
// menu hands `G` and `O` to the party cursor, and the roster drawer is the
// same routine with the same frame, overlaid (the profile's
// `summary_overlay`), so its four points are in a module the program
// moves. Its blitter takes a paper colour after the colour, which the
// number is drawn on black. `docs/modern-controls.md` has both rows.
//
// **On Secret of the Silver Blades** (#609) the party menu selects no
// member itself: each of its commands that acts on one asks with a picker
// of its own, and that picker is the one caller. It hands the party
// cursor Up (`H`) where the first two hand it Home (`G`), and it draws the
// old member's row and the new one's again rather than the whole list, by
// a routine of its own with three more points. The number row there is
// the program's keypad layout as everywhere in this game: 2 and 8 step the
// member, 4 and 6 the bar's lit word, and the other digits put the
// selection on the first member. The piece takes 1 to 8 from it at that
// one prompt, as it does at the first two games' main menu; the arrows
// and the keypad keep every one of those.
//
// The party-order screen is not a caller: with a member picked up, Home
// and End move the member instead of the selection, and the seam cannot
// tell which state it is in. Left out, too, are the combat screens and the
// pick-lists, whose digits are real, the Yes/No prompt (one routine for
// every screen, with and without a party list) and the load slot bar, the
// icon editor and the View bar (docs/seams.md §10 has each).

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "seam_builtin.h"
#include "seam_key_read.h"
#include "seam_menu_bar.h"
#include "seam_party_select.h"

namespace amberfolio::machine {
namespace {

// --- One program's facts ---------------------------------------------------

/// Where a routine that draws a member's row keeps, below BP, the column
/// its names start at (a byte), the row it is on (a byte) and the far
/// pointer to the record it is drawing.
struct frame_layout {
  std::uint16_t column;
  std::uint16_t row;
  std::uint16_t member;
};

/// The roster drawer's, on every program this build knows (the drawers are
/// one routine, built three times).
constexpr frame_layout drawer_frame{.column = 5, .row = 6, .member = 4};

/// What this piece needs to know about one program, apart from its profile
/// (the party list, the pushback slot, the menu overlay's read call, the
/// modules): who the one caller is and what it hands the party cursor, and
/// where in the roster drawer the numbers are drawn, with the two routines
/// they are drawn and cut with.
struct hero_keys_facts {
  const program_profile& profile;

  /// The one caller whose screen a digit selects at: the load-segment word
  /// of its module and the instruction after its call into the menu-bar
  /// routine. On the first two programs the main menu's call (the title
  /// screen's and every other screen the same loop serves are this one
  /// caller), on Secret of the Silver Blades the party menu's member picker.
  std::uint32_t caller_load_segment_at;
  std::uint16_t caller_return;

  /// The key the caller hands the party cursor as "the member before", as
  /// the BIOS ring holds it: Home, which the routine returns as `G`, on the
  /// first two programs; Up, returned as its scan code `H`, on Secret.
  std::uint16_t step_back_key;

  /// Where the program keeps the member whose row is to be drawn again
  /// unselected (a far pointer in the data segment), or zero where its
  /// caller redraws the whole list instead. On Secret the picker draws the
  /// old member's row and then the new one's, and the routine that draws a
  /// row takes the old member from here when it is set, which is where the
  /// program's own pick by the mouse puts it.
  std::uint16_t data_previous_member;

  /// In the roster drawer, in the profile's `summary_overlay`: the
  /// instruction after the call that clears a member's row (the name is
  /// drawn next, down one of two paths); where the two paths meet, before
  /// the armour class; the push of the armour class's column, with the
  /// column (`0x20` to `0x22`) in AL; and the instruction after the
  /// heading's `AC  HP` has been copied into the drawer's frame, or, where
  /// `heading_in_the_frame` is false, the call that prints it from the
  /// data segment, with nothing in the frame to look at.
  std::uint32_t row_cleared;
  std::uint32_t name_drawn;
  std::uint32_t ac_column_pushed;
  std::uint32_t heading_copied;
  bool heading_in_the_frame{true};

  /// Whether the armour class and its heading move a column right with the
  /// names. Not on Pools of Darkness, whose parties have three-digit hit
  /// points: the one column between the two is all there is.
  bool moves_the_armour_class;

  /// The routine that draws one member's row again, in the same module,
  /// where a program has one (zero where it has none): before the name is
  /// drawn (the row is not cleared), where its two name paths meet, and the
  /// push of the armour class's column, as in the drawer; and its frame.
  std::uint32_t row_name_next;
  std::uint32_t row_name_drawn;
  std::uint32_t row_ac_column_pushed;
  frame_layout row_frame;

  /// The routines the seam asks the program to run, as the paragraph they
  /// were linked at (a routine reaches its own literals through CS, so it
  /// works only there: docs/seams.md §8.4) and the offset in it. Both are
  /// far, and clean their own arguments.
  ///
  /// The glyph blitter takes, pushed first to last: column, row, colour,
  /// the paper's colour where `glyph_takes_paper` (black, zero), a count of
  /// one, the character, and a one that folds the character to upper case.
  /// The clear takes four, left, top, right and bottom, the order the
  /// roster drawer pushes them in.
  std::uint16_t glyph_paragraph;
  std::uint16_t glyph_offset;
  bool glyph_takes_paper;
  std::uint16_t clear_paragraph;
  std::uint16_t clear_offset;

  /// The routine that draws one member's row again, as its entry in the
  /// profile's `screen_paragraph`, on a program whose picker cannot be told
  /// the row to draw unselected: the piece has it drawn itself. The routine
  /// takes the member's far pointer and whether it is the selected one.
  std::uint16_t row_draw_offset{};
};

/// Pool of Radiance: the baseline edition (program_profile.h). The roster
/// drawer is resident, at image `0x1307` (paragraph `0xBA`, offset
/// `0x0767`): the drawer's own `0x086F` is `0x140F` here, its `0x07BA`
/// `0x135A`.
constexpr hero_keys_facts pool_of_radiance_hero_keys{
    .profile = pool_of_radiance,
    .caller_load_segment_at = pool_of_radiance.roster_overlay.load_segment_at,
    .caller_return = 0x02FD,
    .step_back_key = 0x4700,
    .data_previous_member = 0,
    .row_cleared = 0x138F,
    .name_drawn = 0x13CB,
    .ac_column_pushed = 0x140F,
    .heading_copied = 0x135A,
    .moves_the_armour_class = true,
    .row_name_next = 0,
    .row_name_drawn = 0,
    .row_ac_column_pushed = 0,
    .row_frame = {},
    .glyph_paragraph = 0x709,
    .glyph_offset = 0x01DF,
    .glyph_takes_paper = false,
    .clear_paragraph = 0x3F1,
    .clear_offset = 0x0137};

/// Curse of the Azure Bonds (#555). The roster drawer is overlay 25's
/// (the profile's `summary_overlay`, at `0x0798`), the same routine as Pool
/// of Radiance's; its glyph blitter (paragraph `0x4CE`, `0x01DF`) takes the
/// paper's colour after the colour, and its region clear is the profile's
/// (image `0x17FD`, paragraph `0x133`, offset `0x04CD`).
constexpr hero_keys_facts curse_hero_keys{
    .profile = curse_of_the_azure_bonds,
    .caller_load_segment_at =
        curse_of_the_azure_bonds.roster_overlay.load_segment_at,
    .caller_return = 0x0393,
    .step_back_key = 0x4700,
    .data_previous_member = 0,
    .row_cleared = 0x0830,
    .name_drawn = 0x086F,
    .ac_column_pushed = 0x08B3,
    .heading_copied = 0x07FB,
    .moves_the_armour_class = true,
    .row_name_next = 0,
    .row_name_drawn = 0,
    .row_ac_column_pushed = 0,
    .row_frame = {},
    .glyph_paragraph = 0x4CE,
    .glyph_offset = 0x01DF,
    .glyph_takes_paper = true,
    .clear_paragraph = 0x133,
    .clear_offset = 0x04CD};

/// Secret of the Silver Blades (#609). **The party menu has no member of
/// its own to select**: its commands that act on a member ask for one with
/// a picker of their own (overlay 22, `0x40C8`, called from the party
/// menu's loop and nowhere else), whose call into the menu-bar routine is
/// raw and returns at `0x4120`. The picker hands a raw key to the party
/// cursor (overlay 22, `0x39AE`: `H` the member before, from the head the
/// tail; `P` the member after, the tail staying; any other key the head),
/// with the old member's row drawn again unselected before and the new
/// one's selected after, by the routine at overlay 27 `0x0987`, which takes
/// the old member from DGROUP `0x7D34` when it is set. So the picker is
/// where a digit selects, and Up is the key that steps back.
///
/// The roster drawer is overlay 27's (the profile's `summary_overlay`, at
/// `0x07C4`), the same routine as the first two programs' with the mouse's
/// region noted beside it; its glyph blitter (paragraph `0x540`, `0x01E7`)
/// takes the paper's colour after the colour, as Curse's does, and the
/// region clear it clears a row with is the profile's (image `0x1EE9`,
/// paragraph `0x19D`, offset `0x0519`), whose arrival the automap watches.
/// The routine that draws one row again (`0x0987`) keeps its column at
/// `BP-9`, its row at `BP-0x0A` and the member at `BP-4`.
constexpr hero_keys_facts secret_hero_keys{
    .profile = secret_of_the_silver_blades,
    .caller_load_segment_at =
        secret_of_the_silver_blades.view_overlay.load_segment_at,
    .caller_return = 0x4120,
    .step_back_key = 0x4800,
    .data_previous_member = 0x7D34,
    .row_cleared = 0x0887,
    .name_drawn = 0x08C5,
    .ac_column_pushed = 0x0909,
    .heading_copied = 0x084F,
    .moves_the_armour_class = true,
    .row_name_next = 0x0A1B,
    .row_name_drawn = 0x0A50,
    .row_ac_column_pushed = 0x0A94,
    .row_frame = {.column = 9, .row = 0x0A, .member = 4},
    .glyph_paragraph = 0x540,
    .glyph_offset = 0x01E7,
    .glyph_takes_paper = true,
    .clear_paragraph = 0x19D,
    .clear_offset = 0x0519};

/// Pools of Darkness. Secret of the Silver Blades' picker and roster at this
/// program's addresses. Its party cursor steps back on Up to the member
/// whose next is the current one, from the head to the tail, as there; a
/// step on from the tail goes to the head, which the piece never asks for.
constexpr hero_keys_facts pools_hero_keys{
    .profile = pools_of_darkness,
    .caller_load_segment_at = pools_of_darkness.view_overlay.load_segment_at,
    .caller_return = 0x35C2,
    .step_back_key = 0x4800,
    .data_previous_member = 0x9CEA,
    .row_cleared = 0x0883,
    .name_drawn = 0x08C2,
    .ac_column_pushed = 0x0906,
    .heading_copied = 0x084A,
    .moves_the_armour_class = false,
    .row_name_next = 0x0A1D,
    .row_name_drawn = 0x0A52,
    .row_ac_column_pushed = 0x0A96,
    .row_frame = {.column = 9, .row = 0x0A, .member = 4},
    .glyph_paragraph = 0x47F,
    .glyph_offset = 0x01DF,
    .glyph_takes_paper = true,
    .clear_paragraph = 0x142,
    .clear_offset = 0x0217};

/// Champions of Krynn. Secret of the Silver Blades' picker (overlay 20,
/// `0x36CC`) and party cursor (`0x3334`: Up steps back, from the head to the
/// tail; Down on, the tail staying; any other key goes to the head) over
/// Curse of the Azure Bonds' roster: the picker draws the whole list again
/// for every step, so there is no routine that draws one row.
constexpr hero_keys_facts champions_hero_keys{
    .profile = champions_of_krynn,
    .caller_load_segment_at = champions_of_krynn.view_overlay.load_segment_at,
    .caller_return = 0x3714,
    .step_back_key = 0x4800,
    .data_previous_member = 0,
    .row_cleared = 0x087E,
    .name_drawn = 0x08BD,
    .ac_column_pushed = 0x0901,
    .heading_copied = 0x0845,
    .moves_the_armour_class = true,
    .row_name_next = 0,
    .row_name_drawn = 0,
    .row_ac_column_pushed = 0,
    .row_frame = {},
    .glyph_paragraph = 0x521,
    .glyph_offset = 0x01DF,
    .glyph_takes_paper = true,
    .clear_paragraph = 0x128,
    .clear_offset = 0x07E6};

/// Death Knights of Krynn. Pools of Darkness' picker, cursor and roster at
/// this program's addresses, with the heading printed out of the data
/// segment rather than a copy.
constexpr hero_keys_facts knights_hero_keys{
    .profile = death_knights_of_krynn,
    .caller_load_segment_at =
        death_knights_of_krynn.view_overlay.load_segment_at,
    .caller_return = 0x3095,
    .step_back_key = 0x4800,
    .data_previous_member = 0xA2BA,
    .row_cleared = 0x0855,
    .name_drawn = 0x0894,
    .ac_column_pushed = 0x08D8,
    .heading_copied = 0x081C,
    .heading_in_the_frame = false,
    .moves_the_armour_class = false,
    .row_name_next = 0x09F0,
    .row_name_drawn = 0x0A25,
    .row_ac_column_pushed = 0x0A69,
    .row_frame = {.column = 9, .row = 0x0A, .member = 4},
    .glyph_paragraph = 0x4E4,
    .glyph_offset = 0x01F5,
    .glyph_takes_paper = true,
    .clear_paragraph = 0x10F,
    .clear_offset = 0x0584};

/// Gateway to the Savage Frontier. Secret of the Silver Blades' picker
/// (overlay 22, `0x0122`) and Pools of Darkness' party cursor (overlay 25,
/// `0x317D`), over its roster. The far pointer Secret's piece writes is where
/// this picker finds the member a mouse clicked, who is chosen at once, so
/// the row that was selected is drawn by the piece. The roster drawer hands
/// the armour class's column on as a byte: what is above it in AX is left
/// over. The glyph blitter and the clear are entries of the text's and the
/// frames' stubs.
constexpr hero_keys_facts gateway_hero_keys{
    .profile = gateway_to_the_savage_frontier,
    .caller_load_segment_at =
        gateway_to_the_savage_frontier.roster_overlay.load_segment_at,
    .caller_return = 0x0193,
    .step_back_key = 0x4800,
    .data_previous_member = 0,
    .row_cleared = 0x097E,
    .name_drawn = 0x09BD,
    .ac_column_pushed = 0x09C5,
    .heading_copied = 0x0945,
    .moves_the_armour_class = true,
    .row_name_next = 0x0CDD,
    .row_name_drawn = 0x0D12,
    .row_ac_column_pushed = 0x0D1A,
    .row_frame = {.column = 9, .row = 0x0A, .member = 4},
    .glyph_paragraph = 0x157,
    .glyph_offset = 0x003E,
    .glyph_takes_paper = true,
    .clear_paragraph = 0x140,
    .clear_offset = 0x0025,
    .row_draw_offset = 0x0101};

constexpr hero_keys_facts treasures_hero_keys{
    .profile = treasures_of_the_savage_frontier,
    .caller_load_segment_at =
        treasures_of_the_savage_frontier.view_overlay.load_segment_at,
    .caller_return = 0x3E52,
    .step_back_key = 0x4800,
    .data_previous_member = 0x9304,
    .row_cleared = 0x091F,
    .name_drawn = 0x095E,
    .ac_column_pushed = 0x09A2,
    .heading_copied = 0x08E6,
    .moves_the_armour_class = false,
    .row_name_next = 0x0AD5,
    .row_name_drawn = 0x0B0A,
    .row_ac_column_pushed = 0x0B4E,
    .row_frame = {.column = 9, .row = 0x0A, .member = 4},
    .glyph_paragraph = 0x624,
    .glyph_offset = 0x0222,
    .glyph_takes_paper = true,
    .clear_paragraph = 0x15D,
    .clear_offset = 0x02AB};

// --- The menu-bar routine, in the menu overlay (the profile's) -----------

/// Above BP in the routine's frame: the caller's return address.
constexpr std::uint16_t frame_return_ip = 2;
constexpr std::uint16_t frame_return_cs = 4;

// --- The data segment and the party ----------------------------------------

// The party list, the selected-member pointer and the cursor's rule are
// shared with `list-arrows`, which selects at the same bars (#469).
using party_select::far_pointer;
using party_select::is_record;
using party_select::max_party;
using party_select::party;
using party_select::read_party;
using party_select::read_pointer;
using party_select::write_pointer;

// --- The keys, as the BIOS ring holds them: scan code high, character low --

/// The scan code of the number row's `1`; the digits count up from it.
constexpr std::uint8_t number_row_scan_of_one = 0x02;

/// The member the number-row key `key` names, one to eight, or zero when
/// it is not one: the character and the scan code both have to be the
/// number row's, so the keypad's digits with NumLock on (scan `0x47` to
/// `0x51`) are not.
[[nodiscard]] constexpr unsigned hero_of(std::uint16_t key) noexcept {
  const auto character = static_cast<std::uint8_t>(key & 0xFFU);
  const auto scan = static_cast<std::uint8_t>(key >> 8U);
  if (character < '1' || character > '1' + max_party - 1U) {
    return 0;
  }
  const unsigned digit = character - '1' + 1U;
  return scan == number_row_scan_of_one + digit - 1U ? digit : 0U;
}

// --- The callers -----------------------------------------------------------

/// The segment the program says `at` is loaded at now; zero while it is
/// not loaded.
[[nodiscard]] std::uint16_t loaded_at(cpu::processor& cpu,
                                      const seam_context& ctx,
                                      std::uint32_t at) {
  return cpu.read_word(static_cast<std::uint16_t>(ctx.image_base() >> 4U),
                       static_cast<std::uint16_t>(at));
}

/// Whether this call of the menu-bar routine came from the one caller a
/// digit selects at: the main menu, or Secret of the Silver Blades' party
/// menu's picker. At every other bar with a party list, Up and Down select
/// (`list-arrows`, and on the party's own bar `move-mode`, or the program's
/// own), so the number row is the program's keypad layout there (#479).
[[nodiscard]] bool called_from_the_caller(const hero_keys_facts& f,
                                          cpu::processor& cpu,
                                          const seam_context& ctx) {
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const std::uint16_t ip =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_return_ip));
  const std::uint16_t cs =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_return_cs));
  if (ip != f.caller_return) {
    return false;
  }
  const std::uint16_t segment = loaded_at(cpu, ctx, f.caller_load_segment_at);
  return segment != 0 && segment == cs;
}

// --- Keys ------------------------------------------------------------------

/// Whether the rows are numbered yet: from the first whole draw of the
/// roster, heading first, after the seam came on (#656). A seam switched on
/// with the roster up leaves it the program's until then, so a routine that
/// draws one row again (Secret of the Silver Blades' member picker) does not
/// lay a numbered row over an unnumbered list.
[[nodiscard]] bool numbered(const seam_context& ctx) noexcept {
  return ctx.scratch(hero_keys_numbered_scratch) != 0;
}

/// Whether the numbered roster on this program is one only a point of the
/// seam's can give back (#665): on Secret of the Silver Blades, whose picker
/// draws one row again over the list without clearing it. On the first two
/// programs the numbered list is only ever the main menu's, which the menu
/// cursor holds the switch-off at, and whose drawer clears every row.
template <const hero_keys_facts& F>
constexpr bool holds_the_roster = F.row_name_next != 0;

/// Switched off with the numbered roster up, at the one caller (#665): the
/// program's own drawer draws the whole list again, heading and every row,
/// from the member selected now, and with the numbers already off it draws
/// it as the program does. Then the piece lets go. Nothing is drawn when
/// the roster on the screen is not numbered, or for any other caller.
template <const hero_keys_facts& F>
void give_back_the_roster(machine& box, seam_context& ctx) {
  constexpr const program_profile& profile = F.profile;
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  if (box.journal().reader_open() || !called_from_the_caller(F, cpu, ctx)) {
    return;
  }
  if (!numbered(ctx)) {
    hold_for_piece(ctx, held_by_hero_keys, false);
    return;
  }
  // Whatever happens below the piece lets go: a roster it cannot draw again
  // is left as it is, and the switch-off is not held for ever over it.
  hold_for_piece(ctx, held_by_hero_keys, false);
  if (!party_select::is_the_data_segment(profile, ctx, ds)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const party members = read_party(profile, cpu, ds);
  const far_pointer current =
      read_pointer(cpu, ds, profile.data_current_member);
  if (!members.readable || members.size == 0 || !is_record(profile, current)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::array<std::uint16_t, 2> selected{current.segment, current.offset};
  const auto image = static_cast<std::uint16_t>(ctx.image_base() >> 4U);
  if (!ctx.call_program(
          static_cast<std::uint16_t>(image + profile.screen_paragraph),
          profile.roster_draw_offset, selected)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  // The drawer's points draw the list as the program does from here.
  ctx.set_scratch(hero_keys_numbered_scratch, 0);
}

/// The program is about to read the key at the head of the ring.
template <const hero_keys_facts& F>
void at_key_read(machine& box, seam_context& ctx) {
  constexpr const program_profile& profile = F.profile;
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();

  const std::optional<menu_bar::pending_key> pending =
      menu_bar::next_key(cpu, profile);
  if (!pending) {
    // Empty: the poll was answered from the pushback slot.
    return;
  }
  if (ctx.stopping()) {
    // On its way off (#665): no digit is taken, and a numbered roster at
    // the caller goes back to the program's before the key is read.
    give_back_the_roster<F>(box, ctx);
    return;
  }
  const unsigned hero = hero_of(pending->key);
  if (hero == 0) {
    return;
  }
  if (box.journal().reader_open()) {
    // The reader takes every key at the poll; one that got past it is the
    // reader's, not the bar's.
    return;
  }
  const std::uint16_t ds = regs[cpu::sreg::ds];
  if (menu_bar::second_half_is_next(cpu, profile, ds)) {
    // The head of the ring is not the key about to be read.
    return;
  }
  if (!called_from_the_caller(F, cpu, ctx)) {
    return;
  }
  if (!party_select::is_the_data_segment(profile, ctx, ds)) {
    // Not the data segment the facts put the party in.
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  const party members = read_party(profile, cpu, ds);
  if (!members.readable) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t key_at = pending->at;
  if (hero > members.size) {
    // Nobody is there: the routine goes back to waiting.
    party_select::answer_with_the_ignored_key(cpu, profile, key_at);
    return;
  }

  // The cursor's step back goes to the member whose next is the current
  // one, and from the head it wraps to the tail. So: the target's
  // successor, or the head when the target is the last (or the only)
  // member. The cursor then lands on the target by its own rule and the
  // caller redraws.
  const far_pointer from =
      hero == members.size ? members.member[0] : members.member[hero];
  if constexpr (F.row_draw_offset != 0) {
    // The same row, drawn unselected before the key is read.
    const far_pointer now = read_pointer(cpu, ds, profile.data_current_member);
    const std::array<std::uint16_t, 3> row{now.segment, now.offset, 0};
    const auto image = static_cast<std::uint16_t>(ctx.image_base() >> 4U);
    if (!is_record(profile, now) ||
        !ctx.call_program(
            static_cast<std::uint16_t>(image + profile.screen_paragraph),
            F.row_draw_offset, row)) {
      ctx.decline(seam_reason::point_not_recognized);
      return;
    }
  }
  if constexpr (F.data_previous_member != 0) {
    // The row the caller draws unselected first is the one on the screen
    // as selected now, not the successor's.
    write_pointer(cpu, ds, F.data_previous_member,
                  read_pointer(cpu, ds, profile.data_current_member));
  }
  write_pointer(cpu, ds, profile.data_current_member, from);
  menu_bar::answer_key(cpu, profile, key_at, F.step_back_key);
}

// --- The roster drawer ------------------------------------------------------
//
// The drawer's frame is the same on every program this build knows (the
// drawers are one routine, built three times): `drawer_frame` and the
// constants below are its shape, and the addresses in it are each program's
// row's. Secret of the Silver Blades' routine that draws one row again has
// a frame of its own (`row_frame`), with the same three things in it.

/// The drawer's own locals, below BP, that only the drawer has: the column
/// and row bytes, read by the heading's point.
constexpr std::uint16_t local_column = drawer_frame.column;
constexpr std::uint16_t local_row = drawer_frame.row;

/// The columns the names start at: beside the viewport, and on the main
/// menu.
constexpr std::uint8_t column_beside_viewport = 0x11;
constexpr std::uint8_t column_main_menu = 0x01;

/// The first member's row, and how many rows the drawer can be on.
constexpr std::uint8_t first_row = 4;

/// How far the name moves right: the number and one blank column.
constexpr std::uint8_t name_shift = 2;

/// The last column a name may reach: the armour class's first column,
/// which only an armour class of -10 or lower draws in, after the name.
constexpr unsigned last_name_column = 0x20;
/// The first column a name is cut from, and the rightmost of the row.
constexpr std::uint8_t first_cut_column = 0x21;
constexpr std::uint8_t last_row_column = 0x26;

/// White, in the program's palette: the colour the program draws the
/// selected member's name in.
constexpr std::uint16_t colour_white = 0x000F;

/// The heading's copy in the drawer's frame: below BP, a length-prefixed
/// string. The heading is drawn on row two.
constexpr std::uint16_t local_heading = 0x0E;
constexpr std::uint8_t heading_row = 2;
/// The heading's shape, checked rather than its text (which stays the
/// program's): six characters, two of them, a gap of two spaces, two more.
/// The armour class's heading is the first two, the hit points' the last.
constexpr std::uint8_t heading_length = 6;

/// The armour class's column as the drawer computes it, and the one it is
/// given: one to the right.
constexpr std::uint8_t first_ac_column = 0x20;
constexpr std::uint8_t last_ac_column = 0x22;

/// What a row drawer's frame says at one of the points.
struct roster_frame {
  std::uint16_t ss{};
  std::uint16_t bp{};
  std::uint8_t column{};
  std::uint8_t row{};
  far_pointer member{};
  /// Where the column byte is, below BP.
  std::uint16_t column_at{};
};

[[nodiscard]] std::uint16_t below(const roster_frame& frame,
                                  std::uint16_t distance) noexcept {
  return static_cast<std::uint16_t>(frame.bp - distance);
}

/// The frame laid out as `layout` says, or false if it is not one these
/// facts describe.
[[nodiscard]] bool read_roster_frame(const program_profile& profile,
                                     const frame_layout& layout,
                                     cpu::processor& cpu, roster_frame& frame) {
  cpu::registers& regs = cpu.regs();
  frame.ss = regs[cpu::sreg::ss];
  frame.bp = regs[cpu::reg16::bp];
  frame.column_at = layout.column;
  frame.column = cpu.read_byte(frame.ss, below(frame, layout.column));
  frame.row = cpu.read_byte(frame.ss, below(frame, layout.row));
  frame.member = read_pointer(cpu, frame.ss, below(frame, layout.member));
  return frame.row >= first_row && frame.row < first_row + max_party &&
         is_record(profile, frame.member);
}

/// Whether `column` is the one the drawer starts the main menu's names at:
/// the only list the numbers are drawn on (#479).
[[nodiscard]] constexpr bool is_original(std::uint8_t column) noexcept {
  return column == column_main_menu;
}

void push_word(cpu::processor& cpu, std::uint16_t value) {
  cpu::registers& regs = cpu.regs();
  regs[cpu::reg16::sp] = static_cast<std::uint16_t>(regs[cpu::reg16::sp] - 2U);
  cpu.write_word(regs[cpu::sreg::ss], regs[cpu::reg16::sp], value);
}

/// Run the program's own routine at `paragraph:offset` with `words` as its
/// arguments, first the deepest, **and come back to the instruction the
/// machine is on**: the far return pushed is this point itself, which is
/// reached again when the routine has gone, with its arguments cleaned up
/// by the routine and everything it clobbered dead (both points are at a
/// call's arguments, and the program loads what it needs afterwards).
///
/// This is what the engine's own batch does for a handler that is not
/// inside another batch, and it is done by hand here because the roster is
/// drawn inside the automap's and the journal's batches, which a handler
/// may not start one in (seam.h, `seam_point::inside_calls`).
void call_and_return_here(machine& box, seam_context& ctx,
                          std::span<const std::uint16_t> words,
                          std::uint16_t paragraph, std::uint16_t offset) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  const std::uint16_t return_cs = regs[cpu::sreg::cs];
  const std::uint16_t return_ip = regs.ip;
  for (const std::uint16_t word : words) {
    push_word(cpu, word);
  }
  push_word(cpu, return_cs);
  push_word(cpu, return_ip);
  ctx.redirect(static_cast<std::uint16_t>((ctx.image_base() >> 4U) + paragraph),
               offset);
}

/// The frame of the drawer, or of the routine that draws one row again.
template <const hero_keys_facts& F, bool Row>
[[nodiscard]] constexpr const frame_layout& layout_of() noexcept {
  if constexpr (Row) {
    return F.row_frame;
  } else {
    return drawer_frame;
  }
}

/// The roster drawer has cleared a member's row, and the name is next; or
/// the routine that draws one row again is about to draw the name, over
/// the row as it is. The number is drawn either way: it is the same glyph
/// in the same cell.
template <const hero_keys_facts& F, bool Row>
void at_row_cleared(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  roster_frame frame;
  if (!read_roster_frame(F.profile, layout_of<F, Row>(), cpu, frame)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (frame.column == column_beside_viewport) {
    return;  // the party list beside the viewport is the program's own.
  }
  if (!is_original(frame.column)) {
    if (is_original(static_cast<std::uint8_t>(frame.column - name_shift))) {
      // Reached again: the number has been drawn, and the program goes on
      // with the name two columns over.
      return;
    }
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (!numbered(ctx)) {
    return;  // the roster on the screen is still the program's layout.
  }

  // The name moves right, which the program does for both of its paths
  // because both read this byte; it is put back at the next point.
  cpu.write_byte(frame.ss, below(frame, frame.column_at),
                 static_cast<std::uint8_t>(frame.column + name_shift));

  const unsigned hero = frame.row - first_row + 1U;
  const auto character = static_cast<std::uint16_t>('0' + hero);
  if constexpr (F.glyph_takes_paper) {
    const std::array<std::uint16_t, 7> glyph{
        frame.column, frame.row, colour_white, 0, 1, character, 1};
    call_and_return_here(box, ctx, glyph, F.glyph_paragraph, F.glyph_offset);
  } else {
    const std::array<std::uint16_t, 6> glyph{
        frame.column, frame.row, colour_white, 1, character, 1};
    call_and_return_here(box, ctx, glyph, F.glyph_paragraph, F.glyph_offset);
  }
}

/// The name is drawn, and the armour class is next.
template <const hero_keys_facts& F, bool Row>
void at_name_drawn(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  roster_frame frame;
  if (!read_roster_frame(F.profile, layout_of<F, Row>(), cpu, frame)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const auto put_column = [&](unsigned column) {
    cpu.write_byte(frame.ss, below(frame, frame.column_at),
                   static_cast<std::uint8_t>(column));
  };

  if (frame.column == column_beside_viewport || is_original(frame.column)) {
    // Nothing moved the name: nothing to put back.
    return;
  }
  if (is_original(static_cast<std::uint8_t>(frame.column + 1U - name_shift))) {
    // Reached again after the cut: put the column back as it was.
    put_column(frame.column - 1U);
    return;
  }
  if (!is_original(static_cast<std::uint8_t>(frame.column - name_shift))) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  // The name has been drawn from `frame.column`. If it ends past the column
  // it ended at before, its tail is cleared; the cut is the program's own
  // clear, and this point is reached again after it.
  const unsigned length =
      cpu.read_byte(frame.member.segment, frame.member.offset);
  const unsigned end = frame.column + length - 1U;
  if (length != 0 && end > last_name_column) {
    put_column(frame.column - 1U);
    const std::array<std::uint16_t, 4> clear{
        first_cut_column, frame.row,
        static_cast<std::uint16_t>(std::min<unsigned>(end, last_row_column)),
        frame.row};
    call_and_return_here(box, ctx, clear, F.clear_paragraph, F.clear_offset);
    return;
  }
  put_column(frame.column - name_shift);
}

/// The drawer is about to push the armour class value's column.
template <const hero_keys_facts& F, bool Row>
void at_ac_column(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  roster_frame frame;
  if (!read_roster_frame(F.profile, layout_of<F, Row>(), cpu, frame)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (frame.column == column_beside_viewport) {
    return;
  }
  if (!is_original(frame.column)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (!numbered(ctx)) {
    return;
  }
  cpu::registers& regs = cpu.regs();
  const std::uint8_t column = regs.get(cpu::reg8::al);
  if (column < first_ac_column || column > last_ac_column) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  regs.set(cpu::reg8::al, static_cast<std::uint8_t>(column + 1U));
}

/// The drawer has made its copy of the heading and is about to draw it.
template <const hero_keys_facts& F>
void at_heading_copied(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const auto at = [&](std::uint16_t distance) {
    return static_cast<std::uint16_t>(bp - distance);
  };
  const std::uint8_t column = cpu.read_byte(ss, at(local_column));
  if (cpu.read_byte(ss, at(local_row)) == heading_row &&
      column == column_beside_viewport) {
    // The roster beside the viewport, drawn whole: no numbered list is on
    // the screen any more (#665).
    hold_for_piece(ctx, held_by_hero_keys, false);
    return;
  }
  if (cpu.read_byte(ss, at(local_row)) != heading_row || !is_original(column)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (ctx.stopping()) {
    // On its way off (#665): the whole list is drawn from here, heading
    // first, as the program draws it, over whatever was numbered; that is
    // the give-back, and the piece lets go.
    ctx.set_scratch(hero_keys_numbered_scratch, 0);
    hold_for_piece(ctx, held_by_hero_keys, false);
    return;
  }
  const auto heading_at = [&](std::uint16_t i) {
    return static_cast<std::uint16_t>(at(local_heading) + i);
  };
  const auto read = [&](std::uint16_t i) {
    return cpu.read_byte(ss, heading_at(i));
  };
  // Characters 1-2 and 5-6 printed, 3-4 the gap. A copy already moved has a
  // space first, and is not this shape.
  if (F.heading_in_the_frame &&
      (read(0) != heading_length || read(1) == ' ' || read(2) == ' ' ||
       read(3) != ' ' || read(4) != ' ' || read(5) == ' ' || read(6) == ' ')) {
    // Not the heading these facts describe, or already moved.
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  // The whole roster is drawn from here, heading first: its rows are
  // numbered from this draw on (#656).
  ctx.set_scratch(hero_keys_numbered_scratch, 1);
  if constexpr (holds_the_roster<F>) {
    // The numbered list is on the screen from this draw until the roster
    // is drawn whole again (#665).
    hold_for_piece(ctx, held_by_hero_keys, true);
  }
  static_assert(F.heading_in_the_frame || !F.moves_the_armour_class);
  if constexpr (F.moves_the_armour_class) {
    // The armour class's two characters one column right, into the gap's
    // first space; the hit points' stay where they are.
    const std::uint8_t first = read(1);
    const std::uint8_t second = read(2);
    cpu.write_byte(ss, heading_at(1), ' ');
    cpu.write_byte(ss, heading_at(2), first);
    cpu.write_byte(ss, heading_at(3), second);
  }
}

// --- The definition --------------------------------------------------------

/// A program's five points: the key read, and the four in the roster drawer.
template <const hero_keys_facts& F>
constexpr std::array<seam_point, 5> hero_keys_points_of() {
  return {{{.module = F.profile.menu_overlay,
            .offset = F.profile.menu_key_read_call,
            .run = &at_key_read<F>},
           {.module = F.profile.summary_overlay,
            .offset = F.row_cleared,
            .run = &at_row_cleared<F, false>,
            .inside_calls = true},
           {.module = F.profile.summary_overlay,
            .offset = F.name_drawn,
            .run = &at_name_drawn<F, false>,
            .inside_calls = true},
           {.module = F.profile.summary_overlay,
            .offset = F.ac_column_pushed,
            .run = &at_ac_column<F, false>,
            .inside_calls = true},
           {.module = F.profile.summary_overlay,
            .offset = F.heading_copied,
            .run = &at_heading_copied<F>,
            .inside_calls = true}}};
}

/// A program's eight, where it has a routine that draws one row again: the
/// five above, then the same three in that routine.
template <const hero_keys_facts& F>
constexpr std::array<seam_point, 8> hero_keys_points_with_row_of() {
  static_assert(F.row_name_next != 0);
  const std::array<seam_point, 5> five = hero_keys_points_of<F>();
  return {{five[0],
           five[1],
           five[2],
           five[3],
           five[4],
           {.module = F.profile.summary_overlay,
            .offset = F.row_name_next,
            .run = &at_row_cleared<F, true>,
            .inside_calls = true},
           {.module = F.profile.summary_overlay,
            .offset = F.row_name_drawn,
            .run = &at_name_drawn<F, true>,
            .inside_calls = true},
           {.module = F.profile.summary_overlay,
            .offset = F.row_ac_column_pushed,
            .run = &at_ac_column<F, true>,
            .inside_calls = true}}};
}

constexpr std::array<seam_point, 5> hero_keys_point_table =
    hero_keys_points_of<pool_of_radiance_hero_keys>();
static_assert(hero_keys_point_table.size() == hero_keys_point_count);

constexpr std::array<seam_point, 5> curse_hero_keys_point_table =
    hero_keys_points_of<curse_hero_keys>();

constexpr std::array<seam_point, 8> secret_hero_keys_point_table =
    hero_keys_points_with_row_of<secret_hero_keys>();
static_assert(secret_hero_keys_point_table.size() ==
              secret_hero_keys_point_count);

/// The same without the two points that move the armour class.
template <const hero_keys_facts& F>
constexpr std::array<seam_point, 6> hero_keys_points_with_row_in_place() {
  static_assert(!F.moves_the_armour_class);
  const std::array<seam_point, 8> all = hero_keys_points_with_row_of<F>();
  return {{all[0], all[1], all[2], all[4], all[5], all[6]}};
}

constexpr std::array<seam_point, 6> pools_hero_keys_point_table =
    hero_keys_points_with_row_in_place<pools_hero_keys>();
static_assert(pools_hero_keys_point_table.size() ==
              pools_hero_keys_point_count);

constexpr std::array<seam_point, 5> champions_hero_keys_point_table =
    hero_keys_points_of<champions_hero_keys>();

constexpr std::array<seam_point, 6> knights_hero_keys_point_table =
    hero_keys_points_with_row_in_place<knights_hero_keys>();

constexpr std::array<seam_point, 8> gateway_hero_keys_point_table =
    hero_keys_points_with_row_of<gateway_hero_keys>();

constexpr std::array<seam_point, 6> treasures_hero_keys_point_table =
    hero_keys_points_with_row_in_place<treasures_hero_keys>();

}  // namespace

std::span<const seam_point> hero_keys_points() noexcept {
  return hero_keys_point_table;
}

std::span<const seam_point> curse_hero_keys_points() noexcept {
  return curse_hero_keys_point_table;
}

std::span<const seam_point> secret_hero_keys_points() noexcept {
  return secret_hero_keys_point_table;
}

std::span<const seam_point> pools_hero_keys_points() noexcept {
  return pools_hero_keys_point_table;
}

std::span<const seam_point> champions_hero_keys_points() noexcept {
  return champions_hero_keys_point_table;
}

std::span<const seam_point> knights_hero_keys_points() noexcept {
  return knights_hero_keys_point_table;
}

std::span<const seam_point> gateway_hero_keys_points() noexcept {
  return gateway_hero_keys_point_table;
}

std::span<const seam_point> treasures_hero_keys_points() noexcept {
  return treasures_hero_keys_point_table;
}

}  // namespace amberfolio::machine
