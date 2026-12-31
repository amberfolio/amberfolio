// SPDX-License-Identifier: AGPL-3.0-only
//
// The automap panel: PLAN.md §5 item 3, M5-E2 (#173).
//
// A map of the squares the party has walked, drawn into the emulated EGA
// planes — so it is on the game's own screen, in captures, in dumps and
// in replays, and no host has to know the feature exists. It is reached
// the way the game's own views are reached: a key. Tab, because the
// program's 1988 input alphabet has no Tab in it, so a key that is this
// seam's cannot also be one of the program's.
//
// The design is settled (PLAN.md §5: "re-express proven designs as-is").
// What this file decides is how the engine carries it.
//
//
// Where it goes, and why there
// ----------------------------
//
// Over the party roster, at the whole interior of the adventuring
// screen's right-hand frame less the program's own status row —
// `automap.h` has the derivation and the numbers. That is the region the
// program's own AREA view uses, and it is why the panel reads as one of
// the game's screens rather than as a thing on top of one: it is inside
// the frame the game drew, on the game's pixel grid, in the game's
// palette.
//
//
// The three decisions (docs/seams.md §8)
// --------------------------------------
//
// **Its surface is a command**, not a setting and not a pull. A player
// presses a key and a view appears; they press it again and the party
// list comes back. So the definition is not a `trigger`, the panel starts
// **closed**, and the key is claimed inside the program's own keyboard
// path rather than taken from a host.
//
// **Its points are addresses** — six of them, all in the resident image,
// none in an overlay. Four are keyboard and drawing routines the program
// reaches constantly; one is the return of the routine that draws the
// roster; and one is the thunk of the routine every menu bar in the game
// is put up through, which is how the panel knows whose screen it is on.
//
// **What it refuses** is more of it than what it does. It declines when
// the data segment is not where the fact table says it is, when the
// program's map pointer does not point inside conventional memory, when
// the party's facing is not one of the four the map format has, and it
// simply does nothing at all unless the program is on the 3D adventuring
// screen with a map loaded and the position settled. It also gives the
// screen back the moment anything other than the party's own command bar
// starts asking the player questions, which is the paragraph after next.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// Addresses, offsets and a format description, which is the direction
// CONTRIBUTING.md allows. Not a byte of the program is reproduced here.
//
// **The program funnels every key through two routines.** One answers "is
// a key waiting" (it consults its own one-byte pushback slot, and
// otherwise asks the BIOS with AH=01h); the other answers "give me the
// next key" (the same pushback slot, otherwise the BIOS with AH=00h). The
// adventuring screen's command loop calls the first one on every pass, so
// it is reached thousands of times a second while a player can act — it
// is both the place to claim a key and the place to notice that the party
// has moved. That is the same seam the proven design ticks on, and for
// the same reason: it is where the program is between commands.
//
// **The program says when something else has taken the screen.** It
// cannot be worked out from the mode byte — a character sheet, an item
// list and a message all take the whole screen with the mode still
// "adventuring" — but every one of them clears the cells first, through
// one of two routines (a box-region clear, and the full-screen clear),
// and the program repaints the roster afterwards through a third. Three
// points, and the panel knows who owns its pixels without knowing what
// took them.
//
// **The program can draw its party roster on demand.** One routine, one
// argument — a far pointer to the current member, which is all it needs
// to know which row is white — and it paints the list from live state.
// That is what the panel calls when the player closes it, because the
// panel wrote over the roster and something has to redraw it, and a
// snapshot of the pixels could not: the program redraws single roster
// rows while the panel is up, so a snapshot is stale the moment a
// character takes damage.
//
// It is deliberately *not* the program's per-mode screen composer, which
// is the wider routine that would also repaint the viewport and the
// status line. A vendor's portrait lives in the viewport, and closing the
// panel through the composer painted the 3D view over the person the
// player was talking to. The panel covers the roster; the roster is what
// it owes back. What the drawer does not do is clear the row above the
// list or the rows below the party, so the panel's own rect is cleared
// through the program's region clear first — the same routine this seam's
// third point is the entry of.
//
// **Every bar in the game goes up through one routine**, and it is
// handed the bar as an argument. The adventuring screen hands it one of
// two strings it keeps in its data segment; a vendor's yes/no, a script's
// menu, a shop and the camp bar all hand it a copy built on the stack. So
// a far pointer into the data segment at one of two known offsets is the
// party's own command bar, and anything else in the world is not.
//
// That is how the panel knows a vendor is mid-question, which nothing
// else can tell it: such a question leaves the game mode at
// "adventuring", draws its portrait in the viewport and its text on the
// message row, and touches not one cell of the panel, so neither the mode
// byte nor the three drawing points above ever hear about it.
//
// The obvious cheaper answer was measured and thrown away. The program
// keeps a byte for "a script has the message area", zeroed by its PRINT
// opcodes and set back by the adventuring loop when it clears that area
// on the way out of a command — and driven against the real program in
// New Phlan it turned out to oscillate on *every step*, and to be down
// far more often than up at the very moment a player is standing at the
// bar. A gate on it would have taken the panel away for most of a walk.
// `--watch 84E4` is what said so, and it is why this seam has a sixth
// point rather than a fifth fact.
//
// **The map is four planes of 256 bytes**, at a far pointer in the data
// segment. Plane 0's high and low nibbles are the north and east wall
// faces of cell `y * 16 + x`; plane 1's are south and west. Plane 3 holds
// two bits per face saying what kind of face it is — 0 solid, 1 a way
// through, 2 and 3 a closed door. A face with nibble 0 is no face at all.
// (Which passable faces are *doors* rather than archways is a question
// about the wall graphics rather than about this grid, and is M5-E2a's;
// this build draws a way through as a way through.)
//
//
// How the key is claimed, and why it is not register surgery
// -----------------------------------------------------------
//
// #173 proposed a point inside the INT 16h service with register surgery
// on the way out, so that the program sees "no key" or the next key
// exactly as often as it polled. What is here is one step earlier and one
// claim stronger: at the entry of the program's own key routines, **the
// keystroke is taken out of the BIOS buffer** — the ring at 40:1Eh that
// `seam_context::inject_keystroke()` puts keys into and that INT 16h
// answers out of.
//
// The program then polls, and the BIOS answers about the buffer as it now
// stands. Nothing about the number of polls changes, because nothing was
// waited for and no register was edited: the program observes exactly what
// it would have observed had the key never been typed. That is the same
// sentence #173 wanted, one layer down, where it needs no arithmetic to
// defend.
//
// Three things it is careful about:
//
//   * **Only the head of the ring**, never the middle. Keys keep their
//     order and their count; one leaves the queue, and nothing is
//     rearranged. A Tab behind another key is claimed on the pass after
//     that key is read, which is the pass on which it would have been
//     delivered.
//   * **Never while the program's own pushback slot is armed.** That
//     byte carries the second half of an extended key, and the two halves
//     have to stay adjacent.
//   * **The whole keystroke word, not the character.** Tab is scan code
//     0x0F with character 0x09; Ctrl-I is the same character under a
//     different scan code, and it is the program's.
//
// Tab is not the only key claimed, though it is the only one claimed
// unconditionally. **While the panel is up it also takes every key that
// steps the program's roster cursor** — Home and End (the next and
// previous party member), and every other extended key and keypad digit
// that is not a move. The adventuring screen answers each of them by
// redrawing the party list, which is the block of cells the panel is
// drawn on: the map is painted over, the seam puts it back on the next
// pass, and what the player sees is a flash. A command whose whole
// visible effect is behind the panel is one the panel may decline while
// it is the thing on the screen. They are given straight back the moment
// it comes down.
//
// The claim at the *read* routine cannot turn a poll that said "a key is
// waiting" into a wait that never ends, and the argument is worth having
// written down. The pending routine ran first and left no Tab at the head
// of the ring; keys are only ever added at the tail; so a Tab at the head
// when the read routine is entered means the read was not preceded by a
// successful poll — an unconditional wait, which is exactly the case that
// wants the key taken.
//
// **A key taken there is put back** (#266) — not that key, a character
// the program throws away. The argument does not depend on anything
// above: a read is the program already committed to being handed a key,
// so a read this seam empties is a program asleep inside the BIOS, where
// no point of this engine is reached at all and the next key the player
// types is delivered unseen. What a player saw was Tab needing a second
// press, and the first press eating whatever they typed after it.
// `seam_key_read.h` has the character and why it is that one; the journal
// reader claims at the same address and answers with the same one, which
// is why it is spelled once and not twice.
//
//
// The eighth primitive: port surgery (docs/seams.md §3)
// -----------------------------------------------------
//
// The panel is drawn straight into the planes, which is how every other
// pixel of the game gets on the screen. A byte written into the video
// window with the map mask the program leaves behind reaches all four
// planes at once, and a panel drawn that way could be black and white and
// nothing else. Sixteen colours means selecting one plane at a time,
// which is a write to the sequencer's map mask — a **port** cycle.
//
// `machine::write_port8()` is the bus, the same bus
// `processor().write_byte()` is, and a seam writing it is the program's
// own OUT moved from outside: the device answers it exactly as it answers
// the program's, and a port nothing claims is noticed rather than
// invented. It is the sibling of "memory surgery, as the program" and it
// is documented as the eighth action primitive.
//
// What makes it safe *here* is a fact about the program: every one of its
// drawing primitives opens by resetting the graphics controller and the
// map mask and closes by putting the write mode back, so at the point
// this seam draws from — a keyboard poll, between commands — the
// registers are at that resting state, and the seam hands back exactly
// the resting state it found. It sets the four graphics-controller
// registers a plane-select write needs rather than assuming them, because
// assuming a register you cannot read back is not a check.
//
//
// The fidelity claim, stated for this seam (docs/seams.md §8.5)
// -------------------------------------------------------------
//
// The plain one holds, and it is the strongest of the five seams in this
// tree because the panel starts closed:
//
//   **On, and Tab never pressed, a run is byte for byte the run with the
//   seam off.** Every point reads and none of them writes: no keystroke
//   is claimed because none is there to claim, no port is written, no
//   pixel is drawn, and everything the seam learns goes into
//   `machine::automap()`, which is not machine state (`automap.h`).
//
// And the second one, which is what the funnel is for:
//
//   **Pressed, the program's input is what it would have been had the key
//   never been typed.** The count of polls and the sequence of keys the
//   program observes are unchanged; one keystroke that was never in its
//   alphabet is gone from the queue before it is asked for.
//
// That second sentence is exact at the *poll*, which is where a key is
// meant to be taken, and it is one character wide of exact at the
// blocking read: a program that has committed to being handed a key is
// handed a `-` rather than nothing, because nothing is a program asleep
// in the BIOS (#266). The `-` is on none of its bars and its menu-bar
// routine does not even return on one, so what it does with the
// difference is go back to waiting.
//
// The roster-cursor keys are the one place that second sentence is
// narrower, and it is narrower on purpose: those keys *are* in the
// program's alphabet, and while the panel is up one of them is taken
// instead of delivered. The claim there is the one a modal view makes —
// with the panel down, which is every run in which Tab was never pressed,
// not a key of the program's is touched.
//
// Both are tests (`tests/core/machine/seam_automap_test.cpp`), and the
// second is a `tests/programs` stand-in so it runs on all four targets.
//
//
// What it is not yet, at the point of definition (docs/seams.md §8.5)
// -------------------------------------------------------------------
//
//   * **The door rule has only ever been driven through its fallback**
//     (#268). A leaf is drawn where a wall face's *kind* has been seen
//     shut — on this map, or in the table of every shut face in the
//     shipped data, below. New Phlan has no shut face anywhere on it, so
//     leg 8 and every still taken off it exercise the table and not the
//     rule. Kovel Mansion has forty-five, and is where a routed leg
//     would close it.
//   * **Learning across maps is deliberately not carried** (#268, and
//     #199 before it). The proven design learns at runtime across maps;
//     this one does not, and that is a decision rather than a debt.
//     It is written down here so that the next person to ask why the
//     panel does not do it finds the answer at the panel, and PLAN.md
//     §5's "designs are settled, not reopened" is what an argument to
//     carry it would have to get past.
//   * **Nobody has watched this panel move.** Its colours, its zone
//     label and its door leaves were each chosen and checked off dumped
//     frames, and every leg that has driven it ran headless; the
//     browser's checkbox that turns it on has not been ticked by a
//     person either (#274). #263 is the standing lesson there:
//     "measurably different" is not "legible", and only somebody looking
//     can say which one this is.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/document.h"
#include "amberfolio/machine/glyph_pictures.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/text_face.h"
#include "automap_draw.h"
#include "automap_faces.h"
#include "automap_overland.h"
#include "dark_queen.h"
#include "program_call.h"
#include "seam_builtin.h"
#include "seam_dark_queen.h"
#include "seam_key_read.h"
#include "seam_menu_bar.h"
#include "seam_pixels.h"
#include "seam_tithe.h"
#include "tithe.h"

namespace amberfolio::machine {
namespace {

// ---------------------------------------------------------------------------
// The facts
// ---------------------------------------------------------------------------

// **The points**, on Pool of Radiance, are all in the resident image, and
// all are the profile's: the keyboard's two entries, the box-region clear
// and the screen clear, the command-bar thunk and the roster drawer's far
// return. The keyboard, framing and roster routines are that program's
// own substrate and are never overlaid. On Curse of the Azure Bonds the
// roster drawer is overlaid and a second region clear stands beside the
// first (`curse_automap`, below). This seam calls two of them as well:
// the box-region clear, to clear the panel's own rect before the roster is
// drawn back over it, and the roster drawer (see
// `give_the_roster_back()`).
//
// The command-bar thunk is how the panel knows whose screen it is on.
// Three points tell it when something has taken its *cells*, which is
// enough for anything that takes the screen — a character sheet, a shop,
// a fight. It is not enough for a vendor's question, which leaves the
// game mode at "adventuring", draws its portrait in the viewport and its
// question on the message row, and touches not one cell of the panel.
// The bar does say. Where the bar is in the thunk's frame, and whether it
// is the party's own, is `automap_overland.h`'s: the explored overlay
// (#179) has the same point for the same reason, and one reader is what
// stops the two seams coming to different conclusions about whose screen
// this is.

// --- Offsets in the data segment -------------------------------------------
//
// The game mode, the view kind, the transition flag, the current member,
// the area record and its geometry block, the disk and area ids, the
// party's cell and facing, the loaded map, the keyboard pushback slot and
// the font are the profile's; the rest are the automap's own, one row per
// program (`automap_facts`, below).

/// Bytes in one row of the shape-tile table: the tile codes of every
/// shape the renderer draws one kind of wall face as.
constexpr std::uint16_t shape_row_bytes = 0x9C;
/// How many tile-block shapes the renderer knows.
constexpr unsigned shape_count = 10;

/// What this seam knows about one program: the profile it reads, and the
/// facts only the automap reads.
struct automap_facts {
  /// The program (program_profile.h), whose fingerprint the row is for.
  const program_profile& profile;

  /// Its tables of places: door table, zone names and lairs
  /// (`automap_faces.h`).
  const map_format::place_tables& (*places)() noexcept;

  /// The **shape-tile table**: a far pointer to the buffer the wall sets
  /// are loaded into. Row `n - 1` of it, stride `shape_row_bytes`, is the
  /// list of 8x8 tile codes the 3D renderer blits for a wall face of kind
  /// `n`. That is where a wall's colour comes from — the very tiles the
  /// player is looking at.
  std::uint16_t data_shape_tiles;

  /// The **shape geometry**: for each of the `shape_count` tile-block
  /// shapes the renderer knows, where in a row its tiles start and how
  /// many columns and rows it covers. Three byte tables, indexed by shape.
  std::uint16_t data_shape_first_slot;
  std::uint16_t data_shape_columns;
  std::uint16_t data_shape_rows;

  /// The **tile banks**: far pointers to decoded tile sets, and the table
  /// of the first tile code each bank answers for. A tile code is mapped
  /// to a bank by range and then to a frame inside it by subtracting that
  /// bank's first code.
  std::uint16_t data_tile_banks;
  std::uint16_t data_bank_first_tile;
  /// The last tile code each bank answers for, the renderer's own range
  /// map. A code past the last of these belongs to a bank that holds
  /// something other than wall tiles, and is refused rather than
  /// histogramming the wrong picture. Death Knights of Krynn's first bank
  /// answers for every code: a wall set there is one tile set.
  std::array<std::uint16_t, 4> bank_last_tile{0x2D, 0x73, 0xB9, 0xFF};

  /// The area's frame colour and the colour of the ground band in the 3D
  /// view, both EGA palette indices the program computes for itself. The
  /// second is what the panel's floor is drawn in, so the map's ground is
  /// the colour of the ground the player is looking at — read from the
  /// program's own byte rather than sampled off the screen, which cannot
  /// be fooled by a portrait covering the viewport.
  std::uint16_t data_frame_colour;
  std::uint16_t data_ground_colour;

  /// Where the give-back calls the roster drawer: a paragraph from the
  /// image base and an offset in it (`give_the_roster_back()`).
  std::uint16_t roster_call_paragraph;
  std::uint16_t roster_call_offset;

  /// Who reads the menu-bar routine's frame and says whether the bar going
  /// up is the party's own (`at_command_bar()`).
  void (*note_bar)(machine& box, const seam_context& ctx, std::uint16_t ds);

  /// Whether the overland is recorded from this seam's poll as well
  /// (`observe_overland()`, M5-E5b).
  bool records_overland;

  /// Whether a door on the party's own square is drawn over the party's
  /// mark (`render()`). The mark's black square covers the inner row of
  /// the two-pixel leaf, so a door beside the party showed as one yellow
  /// pixel row against the wall (#555). Off on Pool of Radiance, whose
  /// panel keeps the pixels its sessions pin.
  bool doors_over_party;

  /// The keys the party's bar answers with a roster-cursor step and a
  /// roster redraw (`claimable_of()`): every extended key but the scan
  /// codes the bar keeps for itself, and these characters, which its raw
  /// mode translates through the keypad table.
  std::span<const std::uint8_t> bar_kept_scans;
  std::span<const std::uint8_t> roster_chars;

  /// On a program with a move mode of its own (Secret of the Silver
  /// Blades): the byte that is non-zero while it is on, and the adventure
  /// loop's call into the menu-bar routine that puts its bar up, by the
  /// instruction after it. Its bar is the party's too, and none of its
  /// keys is a roster step. Zero elsewhere.
  std::uint16_t data_move_mode{};
  std::uint16_t move_bar_return{};

  /// Whether a script with no grid of its own leaves the area record's
  /// geometry block zero (scene.cpp's rule): the program is in its
  /// adventuring mode through pages of story that have none.
  bool geometry_says_a_grid_is_up{};

  /// Whether the program's own key reader polls before it reads, and reads
  /// unconditionally when that poll says no (Secret of the Silver Blades:
  /// a bar polls through one wrapper and, told yes, reads through another
  /// that polls again). A key that reaches the ring between the bar's poll
  /// and the wrapper's is taken at the second, and the read after it would
  /// wait inside the BIOS for the player's next key, unseen
  /// (`at_key_read()`).
  bool polls_before_its_read{};

  /// Whether the first map of a run comes up with a square that is not that
  /// map's (`automap_state::hold_square`): the overland is a screen of its
  /// own that keeps the last map's, and the program's own image has one that
  /// stands from a game's loading until its opening script has placed the
  /// party.
  bool overland_keeps_the_square{};

  /// On a program whose overland is a picture in the adventuring mode, with
  /// a grid of its own that says where the party may go (Treasures of the
  /// Savage Frontier): the area record's byte that is 1 while it is up. That
  /// grid is no map of a place, and the panel stays off it. Zero elsewhere.
  std::uint16_t area_overland_up{};

  /// The floor's colour while the program's ground byte is zero: brown,
  /// Pool of Radiance's own default terrain, where the byte is only zero
  /// before the program sets it. Secret of the Silver Blades draws its
  /// ground from tiles and never sets the byte, and its floor is Curse's
  /// dark grey, the colour of its streets' cobbles.
  std::uint8_t floor_when_unset{6};

  /// How the program's wall tiles keep a pixel, on its shipped setup.
  seam_pixels::screen_format screen{seam_pixels::screen_format::planes};

  /// On a program whose tiles are a byte a pixel (Pools of Darkness): its
  /// table of the 256 colours, three bytes each, where the tiles' own
  /// colours are six bits a component (`histogram_tile_of_bytes()`).
  std::uint16_t data_colours{};

  /// On a program whose wall sets are each a bank of a byte a pixel with
  /// sixteen colours of its own (Gateway to the Savage Frontier): a byte a
  /// slot, slot 1's first, non-zero where the slot's set is a large one,
  /// whose codes all start at one place whatever the slot
  /// (`histogram_tile_of_a_set()`). Zero elsewhere.
  std::uint16_t data_large_sets{};

  /// Whether the overland is walked on the map's own grid in the adventuring
  /// mode (scene.cpp's rule): the area record's 3D word is zero on it, and
  /// the grid holds the ground's pictures and no walls.
  bool overland_on_the_grid{};
};

/// The four moves: scan codes the bar hands the adventuring loop as
/// steps and turns, which are never roster steps.
constexpr std::array<std::uint8_t, 4> keeps_the_moves{0x48, 0x4B, 0x4D, 0x50};
/// The keypad's characters that are roster steps where 2, 4, 6 and 8 are
/// moves: End, PgDn, a space, Home, PgUp, and `\` (`7`).
constexpr std::array<std::uint8_t, 6> roster_chars_beside_moves{'1', '3', '5',
                                                                '7', '9', '\\'};

/// What the area record's shown column (the profile's `area_shown_column`)
/// holds where the status line prints the stored square.
constexpr std::uint16_t shown_none = 0xFF;

/// Pool of Radiance: the baseline edition (program_profile.h). The
/// roster drawer is resident, called at the paragraph it was linked at.
constexpr automap_facts pool_of_radiance_automap{
    .profile = pool_of_radiance,
    .places = &map_format::pool_of_radiance_places,
    .data_shape_tiles = 0x6A58,
    .data_shape_first_slot = 0x0C8C,
    .data_shape_columns = 0x0C96,
    .data_shape_rows = 0x0CA0,
    .data_tile_banks = 0x5E3A,
    .data_bank_first_tile = 0x2722,
    .data_frame_colour = 0x6A60,
    .data_ground_colour = 0x6A63,
    .roster_call_paragraph = pool_of_radiance.screen_paragraph,
    .roster_call_offset = pool_of_radiance.roster_draw_offset,
    .note_bar = &note_command_bar,
    .records_overland = true,
    .doors_over_party = false,
    .bar_kept_scans = keeps_the_moves,
    .roster_chars = roster_chars_beside_moves};

/// Where the bar is in the menu-bar routine's frame at the thunk's entry:
/// the far return on top, then eleven words of arguments, the bar's far
/// pointer the fourth from the far end. The same on both programs.
constexpr std::uint16_t bar_frame_menu_offset = 18;
constexpr std::uint16_t bar_frame_menu_segment = 20;

/// Whose bar is going up, on a program with **one** adventuring bar
/// (Curse of the Azure Bonds): the reading `note_command_bar()` makes on
/// Pool of Radiance, with the one bar the profile names and the one call
/// that puts it up. The overhead view is toggled inside the same loop and
/// keeps the same bar.
///
/// The bar is a far pointer into the data segment at that bar's offset,
/// or the call is the adventuring loop's own, by the far return on top of
/// the stack and the segment the overlay manager's word says the
/// adventure overlay is at now.
template <const program_profile& P>
void note_one_bar(machine& box, const seam_context& ctx, std::uint16_t ds) {
  cpu::processor& cpu = box.processor();
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t sp = regs[cpu::reg16::sp];
  const std::uint16_t segment = cpu.read_word(
      ss, static_cast<std::uint16_t>(sp + bar_frame_menu_segment));
  const std::uint16_t offset =
      cpu.read_word(ss, static_cast<std::uint16_t>(sp + bar_frame_menu_offset));
  const bool program_bar = segment == ds && offset == P.data_view_bar;

  const std::uint16_t return_ip = cpu.read_word(ss, sp);
  const std::uint16_t return_cs =
      cpu.read_word(ss, static_cast<std::uint16_t>(sp + 2));
  const std::uint16_t adventure = cpu.read_word(
      static_cast<std::uint16_t>(ctx.image_base() >> 4U),
      static_cast<std::uint16_t>(P.adventure_overlay.load_segment_at));
  const bool party_call = adventure != 0 && return_cs == adventure &&
                          return_ip == P.view_bar_return;

  box.automap().set_at_command_bar(program_bar || party_call);
}

/// Curse of the Azure Bonds (#555). The renderer's tables are Pool of
/// Radiance's, at their own offsets, and the ground is a byte the program
/// sets to dark grey on this adapter. Its place tables are a door table
/// and the maps' names (`curse_of_the_azure_bonds_places()`). A door on
/// the party's own square is drawn over its mark
/// (`render()`). The roster drawer is overlaid (the profile's `summary_overlay`), so the
/// give-back calls its resident stub entry at the stub's own paragraph, the
/// profile's `screen_paragraph` and `roster_draw_offset` (docs/seams.md
/// §8.4, #526). Its overland is a journey menu, recorded by nobody here.
constexpr automap_facts curse_automap{
    .profile = curse_of_the_azure_bonds,
    .places = &map_format::curse_of_the_azure_bonds_places,
    .data_shape_tiles = 0x721C,
    .data_shape_first_slot = 0x0ADA,
    .data_shape_columns = 0x0AE4,
    .data_shape_rows = 0x0AEE,
    .data_tile_banks = 0x65D0,
    .data_bank_first_tile = 0x2682,
    .data_frame_colour = 0x7224,
    .data_ground_colour = 0x7227,
    .roster_call_paragraph = curse_of_the_azure_bonds.screen_paragraph,
    .roster_call_offset = curse_of_the_azure_bonds.roster_draw_offset,
    .note_bar = &note_one_bar<curse_of_the_azure_bonds>,
    .records_overland = false,
    .doors_over_party = true,
    .bar_kept_scans = keeps_the_moves,
    .roster_chars = roster_chars_beside_moves};

/// Curse's roster drawer's `retf 4`, in the profile's `summary_overlay`.
constexpr std::uint16_t curse_roster_drawn_return = 0x092E;

/// Curse's second region clear: the same four arguments in the same
/// frame as the profile's, and a clear of the same rect on both pages.
/// Text boxes clear through it.
constexpr std::uint16_t curse_text_clear_entry = 0x580E;

// --- Secret of the Silver Blades (#609) --------------------------------------

/// The roster drawer's `retf 4`, in the profile's `summary_overlay` (Curse's
/// `+0x092E`, instruction for instruction).
constexpr std::uint16_t secret_roster_drawn_return = 0x0984;

/// The roster's one-row redraw, beside the drawer in the same module: it
/// draws the row of one member, lit or not, and clears the row after the
/// party through the region clear. The party's bar calls it twice for a
/// roster-cursor step where the first two programs redraw the roster whole,
/// so its `retf 6` is a roster on the screen as the drawer's return is: the
/// rows it did not draw are the ones that were there.
constexpr std::uint16_t secret_roster_row_return = 0x0B17;

/// The second region clear, as on Curse: the same frame, both pages.
constexpr std::uint16_t secret_text_clear_entry = 0x600E;

/// The program's own move mode (`MOVE` on the party's bar): the byte that
/// says it is on. The adventure loop's call into the menu-bar routine with
/// its one-word bar is the profile's `move_bar_return`.
constexpr std::uint16_t secret_data_move_mode = 0xA4D4;

/// The party's bar keeps Left and Right for itself, which move its lit
/// word; every other extended key, Up and Down among them, steps the
/// roster's cursor. The keypad's 4 and 6 move the lit word too.
constexpr std::array<std::uint8_t, 2> secret_bar_kept_scans{0x4B, 0x4D};
constexpr std::array<std::uint8_t, 8> secret_roster_chars{'1', '2', '3', '5',
                                                          '7', '8', '9', '\\'};

/// Whose bar is going up, on a program with a move mode of its own (Secret
/// of the Silver Blades, Pools of Darkness): the adventure loop copies its bars onto the stack as every other caller does, so the
/// call is all that says so, by the far return on top of the stack and the
/// segment the overlay manager's word says the adventure overlay is at
/// now. Two calls are the party's: the bar's, and its move mode's.
template <const program_profile& P>
void note_moded_bar(machine& box, const seam_context& ctx, std::uint16_t ds) {
  (void)ds;
  const program_profile& p = P;
  cpu::processor& cpu = box.processor();
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t sp = regs[cpu::reg16::sp];
  const std::uint16_t return_ip = cpu.read_word(ss, sp);
  const std::uint16_t return_cs =
      cpu.read_word(ss, static_cast<std::uint16_t>(sp + 2));
  const std::uint16_t adventure = cpu.read_word(
      static_cast<std::uint16_t>(ctx.image_base() >> 4U),
      static_cast<std::uint16_t>(p.adventure_overlay.load_segment_at));
  box.automap().set_at_command_bar(
      adventure != 0 && return_cs == adventure &&
      (return_ip == p.view_bar_return || return_ip == p.move_bar_return));
}

/// Secret of the Silver Blades (#609). The renderer's tables are Curse's,
/// at their own offsets; the frame and ground colours are set through the
/// same routine. Its maps are named and no wall set has a measured door
/// row (`secret_of_the_silver_blades_places()`). The roster drawer is overlaid
/// as Curse's is. Its move mode is the program's own, with a bar of its
/// own; the status line's square is the area script's where it keeps one,
/// and such an area is mapped in the script's squares (`sample::numbered`).
constexpr automap_facts secret_automap{
    .profile = secret_of_the_silver_blades,
    .places = &map_format::secret_of_the_silver_blades_places,
    .data_shape_tiles = 0x89CA,
    .data_shape_first_slot = 0x0AD8,
    .data_shape_columns = 0x0AE2,
    .data_shape_rows = 0x0AEC,
    .data_tile_banks = 0x7DEA,
    .data_bank_first_tile = 0x1A7C,
    .data_frame_colour = 0x89D2,
    .data_ground_colour = 0x89D5,
    .roster_call_paragraph = secret_of_the_silver_blades.screen_paragraph,
    .roster_call_offset = secret_of_the_silver_blades.roster_draw_offset,
    .note_bar = &note_moded_bar<secret_of_the_silver_blades>,
    .records_overland = false,
    .doors_over_party = true,
    .bar_kept_scans = secret_bar_kept_scans,
    .roster_chars = secret_roster_chars,
    .data_move_mode = secret_data_move_mode,
    .move_bar_return = secret_of_the_silver_blades.move_bar_return,
    .geometry_says_a_grid_is_up = true,
    .polls_before_its_read = true,
    .floor_when_unset = 8};

// --- Pools of Darkness ------------------------------------------------------

/// Secret's two roster returns, in the profile's `summary_overlay`: the
/// drawer's, and its one-row redraw's, which clears the row after the
/// party through the region clear.
constexpr std::uint16_t pools_roster_drawn_return = 0x0984;
constexpr std::uint16_t pools_roster_row_return = 0x0B1C;

/// The second region clear: the same frame, and a fill of the same rect.
constexpr std::uint16_t pools_text_clear_entry = 0x56F7;

/// The menu-bar routine's own entry, in the profile's `menu_overlay`, with
/// the thunk's frame. The point is here and not at the thunk because the
/// overlay's yes-or-no question and its lists call the routine near, and
/// a script's question put up that way is somebody else's bar.
constexpr std::uint16_t pools_bar_entry = 0x1009;

/// The byte that says the program's own move mode is on.
constexpr std::uint16_t pools_data_move_mode = 0xC591;

/// Pools of Darkness. The renderer's tables are Secret's at their own
/// offsets, but the screen and the wall tiles are a byte a pixel, and every
/// wall tile is in the first bank. The keys, the bars and the move mode are
/// Secret's; the overhead view is refused in many areas (the area record's
/// `+0x19`), where the panel still draws what the party has walked. No
/// ground byte is set: the view's ground is a picture.
constexpr automap_facts pools_automap{
    .profile = pools_of_darkness,
    .places = &map_format::pools_of_darkness_places,
    .data_shape_tiles = 0xA9E6,
    .data_shape_first_slot = 0x0D64,
    .data_shape_columns = 0x0D6E,
    .data_shape_rows = 0x0D78,
    .data_tile_banks = 0x9DA8,
    .data_bank_first_tile = 0x3EA0,
    .data_frame_colour = 0xA9EE,
    .data_ground_colour = 0xA9F1,
    .roster_call_paragraph = pools_of_darkness.screen_paragraph,
    .roster_call_offset = pools_of_darkness.roster_draw_offset,
    .note_bar = &note_moded_bar<pools_of_darkness>,
    .records_overland = false,
    .doors_over_party = true,
    .bar_kept_scans = secret_bar_kept_scans,
    .roster_chars = secret_roster_chars,
    .data_move_mode = pools_data_move_mode,
    .move_bar_return = pools_of_darkness.move_bar_return,
    .geometry_says_a_grid_is_up = true,
    .polls_before_its_read = true,
    .overland_keeps_the_square = true,
    .floor_when_unset = 8,
    .screen = seam_pixels::screen_format::byte_a_pixel,
    .data_colours = 0xD21E};

// --- Champions of Krynn -----------------------------------------------------

/// The roster drawer's `retf 4`, in the profile's `summary_overlay`. The
/// roster is drawn whole for every step, so there is no second return.
constexpr std::uint16_t champions_roster_drawn_return = 0x097F;

/// The second region clear, as on Curse: the same frame, both pages.
constexpr std::uint16_t champions_text_clear_entry = 0x5D70;

/// The menu-bar routine's own entry, in the profile's `menu_overlay`, as on
/// Pools of Darkness: the lists and the yes-or-no question call it near.
constexpr std::uint16_t champions_bar_entry = 0x03E2;

/// The byte that says the program's own move mode is on.
constexpr std::uint16_t champions_data_move_mode = 0x8858;

/// Champions of Krynn. The renderer's tables are Curse's, at their own
/// offsets; the keys, the bars and the move mode are Secret's. The overland
/// is a walked picture that keeps the last map's square, as on Pools of
/// Darkness.
constexpr automap_facts champions_automap{
    .profile = champions_of_krynn,
    .places = &map_format::champions_of_krynn_places,
    .data_shape_tiles = 0x6D78,
    .data_shape_first_slot = 0x0DF4,
    .data_shape_columns = 0x0DFE,
    .data_shape_rows = 0x0E08,
    .data_tile_banks = 0x614A,
    .data_bank_first_tile = 0x1EC2,
    .data_frame_colour = 0x6D80,
    .data_ground_colour = 0x6D83,
    .roster_call_paragraph = champions_of_krynn.screen_paragraph,
    .roster_call_offset = champions_of_krynn.roster_draw_offset,
    .note_bar = &note_moded_bar<champions_of_krynn>,
    .records_overland = false,
    .doors_over_party = true,
    .bar_kept_scans = secret_bar_kept_scans,
    .roster_chars = secret_roster_chars,
    .data_move_mode = champions_data_move_mode,
    .move_bar_return = champions_of_krynn.move_bar_return,
    .geometry_says_a_grid_is_up = true,
    .polls_before_its_read = true,
    .overland_keeps_the_square = true,
    .floor_when_unset = 8};

// --- Death Knights of Krynn --------------------------------------------------

/// The roster's two returns, the second region clear, the menu-bar
/// routine's own entry and the move mode's byte, as on Pools of Darkness.
constexpr std::uint16_t knights_roster_drawn_return = 0x0956;
constexpr std::uint16_t knights_roster_row_return = 0x0AEF;
constexpr std::uint16_t knights_text_clear_entry = 0x59AB;
constexpr std::uint16_t knights_bar_entry = 0x0F1B;
constexpr std::uint16_t knights_data_move_mode = 0xDB7C;

/// Death Knights of Krynn: Secret of the Silver Blades' renderer tables and
/// planes, with Pools of Darkness' bars, move mode and overland.
constexpr automap_facts knights_automap{
    .profile = death_knights_of_krynn,
    .places = &map_format::death_knights_of_krynn_places,
    .data_shape_tiles = 0xC066,
    .data_shape_first_slot = 0x06C6,
    .data_shape_columns = 0x06D0,
    .data_shape_rows = 0x06DA,
    .data_tile_banks = 0xB450,
    .data_bank_first_tile = 0x43FA,
    .bank_last_tile = {0xFF, 0x73, 0xB9, 0xFF},
    .data_frame_colour = 0xC06E,
    .data_ground_colour = 0xC071,
    .roster_call_paragraph = death_knights_of_krynn.screen_paragraph,
    .roster_call_offset = death_knights_of_krynn.roster_draw_offset,
    .note_bar = &note_moded_bar<death_knights_of_krynn>,
    .records_overland = false,
    .doors_over_party = true,
    .bar_kept_scans = secret_bar_kept_scans,
    .roster_chars = secret_roster_chars,
    .data_move_mode = knights_data_move_mode,
    .move_bar_return = death_knights_of_krynn.move_bar_return,
    .geometry_says_a_grid_is_up = true,
    .polls_before_its_read = true,
    .overland_keeps_the_square = true,
    .floor_when_unset = 8};

// --- Gateway to the Savage Frontier ------------------------------------------

/// The roster's two returns, in the profile's `summary_overlay`: the whole
/// drawer's and the one row's.
constexpr std::uint16_t gateway_roster_drawn_return = 0x0A1F;
constexpr std::uint16_t gateway_roster_row_return = 0x0D74;

/// Where the program reads a key from the BIOS, in the keys' overlay: straight
/// after the poll that said one was waiting, and nowhere else. A key that
/// comes between the poll's point and its answer is met here.
constexpr std::uint16_t gateway_bios_key_read = 0x05AB;

/// The entries of the two region clears and the screen clear, in the frames'
/// overlay and the text's: every call comes through a stub or near.
constexpr std::uint16_t gateway_region_clear = 0x0BD4;
constexpr std::uint16_t gateway_text_clear = 0x100A;
constexpr std::uint16_t gateway_screen_clear = 0x0C06;

/// Where a picture is given the place its own file names, in the pictures'
/// overlay: the wide ones a script draws over the window and the roster
/// both, with nothing cleared first. Any other goes in the window.
constexpr std::uint16_t gateway_wide_picture = 0x2EFD;

/// The menu-bar routine's own entry, as on Champions of Krynn, and the byte
/// that says the move mode is on.
constexpr std::uint16_t gateway_bar_entry = 0x1206;
constexpr std::uint16_t gateway_data_move_mode = 0xA1C0;

/// Gateway to the Savage Frontier. The keys, the bars and the move mode are
/// Champions of Krynn's. The screen and the wall tiles are a byte a pixel,
/// but a wall set is its own bank with its own colours, and the keyboard is
/// only ever asked, so a key taken at the asking leaves no read waiting
/// (`second_half_is_next`). The overland is the map's own grid.
constexpr automap_facts gateway_automap{
    .profile = gateway_to_the_savage_frontier,
    .places = &map_format::gateway_to_the_savage_frontier_places,
    .data_shape_tiles = 0x84EE,
    .data_shape_first_slot = 0x1500,
    .data_shape_columns = 0x150A,
    .data_shape_rows = 0x1514,
    .data_tile_banks = 0x7870,
    .data_bank_first_tile = 0x3188,
    .data_frame_colour = 0x84FA,
    .data_ground_colour = 0x84FD,
    .roster_call_paragraph = gateway_to_the_savage_frontier.screen_paragraph,
    .roster_call_offset = gateway_to_the_savage_frontier.roster_draw_offset,
    .note_bar = &note_moded_bar<gateway_to_the_savage_frontier>,
    .records_overland = false,
    .doors_over_party = true,
    .bar_kept_scans = secret_bar_kept_scans,
    .roster_chars = secret_roster_chars,
    .data_move_mode = gateway_data_move_mode,
    .move_bar_return = gateway_to_the_savage_frontier.move_bar_return,
    .geometry_says_a_grid_is_up = true,
    .overland_keeps_the_square = true,
    .floor_when_unset = 8,
    .screen = seam_pixels::screen_format::byte_a_pixel,
    .data_large_sets = 0x84F2,
    .overland_on_the_grid = true};

// --- Treasures of the Savage Frontier --------------------------------------

/// The roster's two returns, the menu-bar routine's own entry and the move
/// mode's byte, as on Pools of Darkness.
constexpr std::uint16_t treasures_roster_drawn_return = 0x0A20;
constexpr std::uint16_t treasures_roster_row_return = 0x0BD4;
constexpr std::uint16_t treasures_bar_entry = 0x134B;
constexpr std::uint16_t treasures_data_move_mode = 0xBC87;

/// The keys that move the lit word, and F10: a key the party's loop does
/// not know and answers by drawing the bar again, which is what the
/// journal's reader brings it back with (`bar_return_scan`).
constexpr std::array<std::uint8_t, 3> treasures_bar_kept_scans{0x4B, 0x4D,
                                                               0x44};

/// The region clear every other clear goes through: the profile's calls it
/// near with its own frame, and so do the text routines. One point sees
/// them all.
constexpr std::uint16_t treasures_text_clear_entry = 0x17A3;

/// Treasures of the Savage Frontier: Pools of Darkness' tables, bars and
/// move mode at their own offsets. The overland is in the 3D window, in the
/// adventuring mode.
constexpr automap_facts treasures_automap{
    .profile = treasures_of_the_savage_frontier,
    .places = &map_format::treasures_of_the_savage_frontier_places,
    .data_shape_tiles = 0xA0B4,
    .data_shape_first_slot = 0x0DF8,
    .data_shape_columns = 0x0E02,
    .data_shape_rows = 0x0E0C,
    .data_tile_banks = 0x93C2,
    .data_bank_first_tile = 0x43D4,
    .data_frame_colour = 0xA0BC,
    .data_ground_colour = 0xA0BF,
    .roster_call_paragraph = treasures_of_the_savage_frontier.screen_paragraph,
    .roster_call_offset = treasures_of_the_savage_frontier.roster_draw_offset,
    .note_bar = &note_moded_bar<treasures_of_the_savage_frontier>,
    .records_overland = false,
    .doors_over_party = true,
    .bar_kept_scans = treasures_bar_kept_scans,
    .roster_chars = secret_roster_chars,
    .data_move_mode = treasures_data_move_mode,
    .move_bar_return = treasures_of_the_savage_frontier.move_bar_return,
    .geometry_says_a_grid_is_up = true,
    .polls_before_its_read = true,
    .overland_keeps_the_square = true,
    .area_overland_up = 0x3F,
    .floor_when_unset = 8,
    .screen = seam_pixels::screen_format::byte_a_pixel,
    .data_colours = 0xC914};

constexpr auto automap_binaries = tithe::and_this_program(
    dark_queen::and_this_program(fingerprints_of(std::array{
        &pool_of_radiance, &curse_of_the_azure_bonds,
        &secret_of_the_silver_blades, &pools_of_darkness, &champions_of_krynn,
        &death_knights_of_krynn, &gateway_to_the_savage_frontier,
        &treasures_of_the_savage_frontier})));

/// The 8x8 font the program draws every menu and message with, behind the
/// profile's `data_font_pointer` (M5-E2b): sixty-four glyphs of eight
/// bytes, one byte to a scanline, bit 0x80 the leftmost pixel, indexed by
/// the character upper-cased and taken modulo sixty-four.
///
/// The program's own text primitive treats the two words being zero as
/// "the font has not been loaded yet" and draws nothing at all. So does
/// this: a label rasterized out of an empty buffer would be a black
/// rectangle, and the panel's black already means something.
using automap_draw::font_bytes;
using automap_draw::font_table;

// --- The map's format ------------------------------------------------------
//
// Shared with the scene read (`automap_faces.h`), so that what the panel
// draws and what a host is told are one answer.

using map_format::face_of;
using map_format::lane_east;
using map_format::lane_north;
using map_format::lane_south;
using map_format::lane_west;
using map_format::lanes;
using map_format::map_bytes;

// --- The tile a wall face is drawn with ------------------------------------
//
// A decoded tile set is a header and a run of frames. The header gives the
// frame's height in scanlines and its width in *bytes*, and the number of
// bytes one whole frame takes; the frames start at a fixed offset. Inside
// a frame the four EGA planes are interleaved a byte-column at a time, so
// a pixel's palette index is one bit out of each of four consecutive
// bytes — which is the same arrangement the adapter itself holds and the
// reason the loader can `rep movs` a frame straight at it.
constexpr std::uint16_t tile_header_height = 0x00;
constexpr std::uint16_t tile_header_width = 0x02;
constexpr std::uint16_t tile_header_frame_bytes = 0x11;
constexpr std::uint16_t tile_first_frame = 0x17;
constexpr unsigned tile_planes = 4;

/// A tile set of a byte a pixel (Pools of Darkness): how many bytes one
/// tile takes, a word in its header, and where its first tile starts. A
/// tile code is the tile's number in the first bank.
constexpr std::uint16_t byte_tile_bytes = 0x12;
constexpr std::uint16_t byte_tile_first = 0x1B;
constexpr std::uint16_t tile_pixels = 64;
/// A wall set that is a bank of its own (Gateway to the Savage Frontier): its
/// tile's bytes, a word in its header; its sixteen colours, four bits a
/// component, two colours to three bytes, the eighth on in the high halves;
/// and where its first tile starts. A set's codes count from the wall sets'
/// first, past the tiles every set shares, which are the first bank's.
constexpr std::uint16_t set_tile_bytes = 0x21;
constexpr std::uint16_t set_colours = 0x09;
constexpr std::uint16_t set_first_tile = 0x2C;
constexpr std::uint8_t set_first_code = 0x2E;
constexpr std::uint8_t set_colours_first = 16;

/// What that word says on a copy set up for an EGA.
constexpr std::uint16_t plane_tile_bytes = 32;

/// The colour such a tile is seen through at, and where the wall sets' own
/// colours are in the 256.
constexpr std::uint8_t byte_tile_clear = 13;
constexpr unsigned wall_colours_first = 32;
constexpr unsigned wall_colours = 112;

// --- What it is drawn with --------------------------------------------------

using automap_draw::arrow_for;
using automap_draw::colour_black;
using automap_draw::colour_brown;
using automap_draw::colour_cyan;
using automap_draw::colour_door;
using automap_draw::colour_green;
using automap_draw::colour_grey;
using automap_draw::colour_white;
using automap_draw::draw_mark;
using automap_draw::leaf_beside_mark;
using automap_draw::mark_entrance;
using automap_draw::mark_exit;
using automap_draw::panel_pixels;
using automap_draw::put;
using automap_draw::stroke;

// ---------------------------------------------------------------------------
// Reading the machine
// ---------------------------------------------------------------------------

/// The data segment, if DS is where the fact table says it should be.
/// Zero — which is never a data segment, because that is the interrupt
/// vector table — when it is not, and every handler treats that as a
/// decline.
[[nodiscard]] std::uint16_t data_segment(const automap_facts& f,
                                         cpu::processor& cpu,
                                         const seam_context& ctx) noexcept {
  const auto expected = static_cast<std::uint16_t>(
      (ctx.image_base() + f.profile.dgroup_offset()) / 16U);
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  return ds == expected ? ds : 0;
}

[[nodiscard]] std::uint16_t at(std::uint16_t base, std::uint16_t by) noexcept {
  return static_cast<std::uint16_t>(base + by);
}

// ---------------------------------------------------------------------------
// The map, decoded
// ---------------------------------------------------------------------------

using map_grid = map_format::grid;

/// Reveal what the party can see from where it stands
/// (`map_format::sight_from`).
void reveal_from(automap_state& state, automap_record& map,
                 const map_grid& grid, unsigned px, unsigned py,
                 unsigned facing) {
  std::array<map_format::sight_cell, map_format::sight_cells_max> cells{};
  const std::size_t count = map_format::sight_from(grid, px, py, facing, cells);
  for (std::size_t i = 0; i < count; ++i) {
    state.reveal(map, cells[i].x, cells[i].y);
  }
}

/// Everything one pass of the tick reads off the data segment, which is
/// also everything the panel is drawn from. Gathered once, so that the
/// several things that want it are not several reads of the same byte.
///
/// **Where the status line prints a square of the area script's own**
/// (`numbered`, #609), `x`, `y` and `facing` are the line's: the square of
/// the script's numbering and the facing it prints, which are what the
/// panel is drawn in. `stored_x`, `stored_y` and `stored_facing` are the
/// party's square on the loaded grid, whose faces that square is drawn
/// with, and `turns` how many quarter turns the script has the grid turned
/// by. Elsewhere the two are the same square and `turns` is zero.
///
/// **In an area whose script runs several levels on its grid** (#652,
/// `map_format::area_keeps_levels`), `level` is the level the program keeps
/// (`program_profile::area_level`), and part of the map's identity: each
/// level numbers its squares from the same one. Zero everywhere else.
struct sample {
  std::uint8_t disk;
  std::uint8_t area;
  std::uint8_t geo;
  std::uint8_t level;
  std::uint8_t x;
  std::uint8_t y;
  std::uint8_t facing;
  std::uint8_t floor_colour;
  std::uint8_t frame_colour;
  std::uint16_t map_offset;
  std::uint16_t map_segment;
  bool numbered;
  std::uint8_t stored_x;
  std::uint8_t stored_y;
  std::uint8_t stored_facing;
  std::uint8_t turns;
};

// ---------------------------------------------------------------------------
// What colour a wall is (M5-E2a)
// ---------------------------------------------------------------------------
//
// **Derived from the game's data, never sampled off the screen.** The
// colour is histogrammed out of the 8x8 tiles the 3D renderer actually
// blits for that kind of wall, so water reads blue because its tiles are
// blue, and nothing changes as the party walks. An earlier cut of the
// proven design sampled the rendered ground band off the planes once and
// latched whatever happened to be covering the viewport at the time — on
// a fresh game, a tour guide's blue apron became the colour of the ground
// for the whole session.
//
// Which tiles: a wall face of kind `n` indexes row `n - 1` of the
// shape-tile table, and that row lists the tile codes for every *shape*
// the renderer draws that wall as — the near head-on face, the side
// slivers, the distant variants. Only the largest shape is histogrammed.
// The slivers are mostly post and edge and they outvote the face: water
// came out grey, off its pilings.

/// A far pointer out of the data segment, as the program's own `les`
/// would read it: offset first, segment second.
struct far_pointer {
  std::uint16_t offset;
  std::uint16_t segment;
};

[[nodiscard]] far_pointer far_at(cpu::processor& cpu, std::uint16_t segment,
                                 std::uint16_t offset) {
  return {.offset = cpu.read_word(segment, offset),
          .segment = cpu.read_word(segment, at(offset, 2))};
}

/// Whether a far pointer names conventional memory and can be followed
/// for `length` bytes. The rule every read in this file obeys: a pointer
/// the program has not set up yet points anywhere, and a read above
/// conventional memory is a read of the video window, which loads the
/// adapter's latches.
[[nodiscard]] bool followable(const far_pointer& pointer,
                              std::uint32_t length) {
  if (pointer.segment == 0 || length == 0) {
    return false;
  }
  if (static_cast<std::uint32_t>(pointer.offset) + length > 0x10000U) {
    return false;
  }
  return cpu::physical_address(pointer.segment, pointer.offset) + length <=
         conventional_ram_size;
}

/// One number that changes whenever the loaded tile sets do. Not a hash
/// of anything and not compared with anything outside this file: it is
/// what tells a cached wall colour that the tiles it was worked out from
/// have been swapped underneath it.
[[nodiscard]] std::uint16_t tile_bank_generation(const automap_facts& f,
                                                 cpu::processor& cpu,
                                                 std::uint16_t ds) {
  std::uint16_t generation = 0;
  for (std::size_t bank = 0; bank < f.bank_last_tile.size(); ++bank) {
    const std::uint16_t segment = cpu.read_word(
        ds, at(f.data_tile_banks, static_cast<std::uint16_t>((bank * 4) + 2)));
    generation = static_cast<std::uint16_t>((generation * 31U) + segment);
  }
  return generation;
}

/// Add eight pixels to a histogram of the sixteen colours: four bytes, one
/// a plane.
void histogram_planes(cpu::processor& cpu, std::uint16_t segment,
                      std::uint16_t offset,
                      std::array<std::uint32_t, 16>& counts) {
  std::array<std::uint8_t, tile_planes> planes{};
  for (unsigned plane = 0; plane < tile_planes; ++plane) {
    planes[plane] =
        cpu.read_byte(segment, at(offset, static_cast<std::uint16_t>(plane)));
  }
  for (unsigned bit = 0; bit < 8; ++bit) {
    const unsigned shift = 7U - bit;
    unsigned colour = 0;
    for (unsigned plane = 0; plane < tile_planes; ++plane) {
      colour |= ((planes[plane] >> shift) & 1U) << plane;
    }
    ++counts[colour];
  }
}

/// Add every pixel of one tile to a histogram of palette indices.
void histogram_tile(const automap_facts& f, cpu::processor& cpu,
                    std::uint16_t ds, std::uint16_t code,
                    std::array<std::uint32_t, 16>& counts) {
  std::size_t bank = f.bank_last_tile.size();
  for (std::size_t i = 0; i < f.bank_last_tile.size(); ++i) {
    if (code <= f.bank_last_tile[i]) {
      bank = i;
      break;
    }
  }
  if (bank == f.bank_last_tile.size()) {
    // Past the last bank that holds wall tiles. The renderer would send
    // it to the border tile set, which is not this wall's picture.
    return;
  }

  const far_pointer tiles = far_at(
      cpu, ds, at(f.data_tile_banks, static_cast<std::uint16_t>(bank * 4)));
  if (!followable(tiles, tile_first_frame)) {
    return;
  }
  const std::uint16_t first_code = cpu.read_word(
      ds, at(f.data_bank_first_tile, static_cast<std::uint16_t>(bank * 2)));
  if (code < first_code) {
    return;
  }
  const auto frame = static_cast<std::uint16_t>(code - first_code);

  const std::uint16_t height =
      cpu.read_word(tiles.segment, at(tiles.offset, tile_header_height));
  const std::uint16_t width =
      cpu.read_word(tiles.segment, at(tiles.offset, tile_header_width));
  const std::uint16_t frame_bytes =
      cpu.read_word(tiles.segment, at(tiles.offset, tile_header_frame_bytes));
  if (height == 0 || width == 0 || frame_bytes == 0) {
    return;
  }
  // The header has to agree with itself before a byte of it is followed:
  // a frame is its scanlines times its byte columns times the four
  // planes, and anything else is not a tile set.
  if (static_cast<std::uint32_t>(height) * width * tile_planes > frame_bytes) {
    return;
  }
  const std::uint32_t span =
      static_cast<std::uint32_t>(tile_first_frame) +
      ((static_cast<std::uint32_t>(frame) + 1U) * frame_bytes);
  if (!followable(tiles, span)) {
    return;
  }

  const auto base = static_cast<std::uint16_t>(
      tiles.offset + tile_first_frame +
      static_cast<std::uint16_t>(frame * frame_bytes));
  for (std::uint16_t row = 0; row < height; ++row) {
    for (std::uint16_t column = 0; column < width; ++column) {
      histogram_planes(cpu, tiles.segment,
                       static_cast<std::uint16_t>(
                           base + (((row * width) + column) * tile_planes)),
                       counts);
    }
  }
}

/// Which of the sixteen colours a colour of six bits a component is
/// nearest to.
[[nodiscard]] std::uint8_t nearest_of_sixteen(
    const std::array<std::uint8_t, 3>& colour) noexcept {
  std::uint8_t best = 0;
  int best_away = 0;
  for (std::uint8_t index = 0; index < 16; ++index) {
    // The sixteen as an adapter shows them: bits 2, 1 and 0 are red, green
    // and blue at two thirds, bit 3 a third on all three, and 6 is brown.
    const int bright = (index & 8U) != 0 ? 21 : 0;
    const std::array<int, 3> shown{
        ((index & 4U) != 0 ? 42 : 0) + bright,
        index == colour_brown ? 21 : ((index & 2U) != 0 ? 42 : 0) + bright,
        ((index & 1U) != 0 ? 42 : 0) + bright};
    int away = 0;
    for (std::size_t part = 0; part < shown.size(); ++part) {
      const int apart = shown[part] - static_cast<int>(colour[part]);
      away += apart * apart;
    }
    if (index == 0 || away < best_away) {
      best = index;
      best_away = away;
    }
  }
  return best;
}

/// Add every pixel of one tile of a byte a pixel to a histogram of the
/// sixteen colours, a wall set's own colours at the nearest of them. The
/// colour a tile is seen through at is no colour of the wall's.
void histogram_tile_of_bytes(const automap_facts& f, cpu::processor& cpu,
                             std::uint16_t ds, std::uint8_t code,
                             std::array<std::uint32_t, 16>& counts) {
  const far_pointer tiles = far_at(cpu, ds, f.data_tile_banks);
  if (!followable(tiles, byte_tile_first)) {
    return;
  }
  const std::uint16_t bytes =
      cpu.read_word(tiles.segment, at(tiles.offset, byte_tile_bytes));
  if (bytes == plane_tile_bytes) {
    // Set up for an EGA: the same bank, eight rows of a byte a plane.
    if (!followable(tiles, byte_tile_first + ((code + 1U) * bytes))) {
      return;
    }
    const auto from = static_cast<std::uint16_t>(
        tiles.offset + byte_tile_first + (code * bytes));
    for (std::uint16_t row = 0; row < bytes; row += tile_planes) {
      histogram_planes(cpu, tiles.segment, at(from, row), counts);
    }
    return;
  }
  if (bytes != tile_pixels ||
      !followable(tiles, byte_tile_first + ((code + 1U) * tile_pixels))) {
    return;
  }
  const auto first = static_cast<std::uint16_t>(tiles.offset + byte_tile_first +
                                                (code * tile_pixels));
  for (std::uint16_t pixel = 0; pixel < tile_pixels; ++pixel) {
    const std::uint8_t index = cpu.read_byte(tiles.segment, at(first, pixel));
    if (index == byte_tile_clear) {
      continue;
    }
    if (index < counts.size()) {
      ++counts[index];
    } else if (index >= wall_colours_first &&
               index < wall_colours_first + wall_colours) {
      std::array<std::uint8_t, 3> colour{};
      for (std::size_t part = 0; part < colour.size(); ++part) {
        colour[part] = cpu.read_byte(
            ds, at(f.data_colours, static_cast<std::uint16_t>(
                                       (std::size_t{index} * 3U) + part)));
      }
      ++counts[nearest_of_sixteen(colour)];
    }
  }
}

/// Colour `index`, 0 to 15, of a wall set's own, in six bits a component.
[[nodiscard]] std::array<std::uint8_t, 3> colour_of_a_set(
    cpu::processor& cpu, const far_pointer& tiles, unsigned index) {
  const unsigned shift = index < 8U ? 0U : 4U;
  const unsigned first = set_colours + ((index & 7U) * 3U);
  std::array<std::uint8_t, 3> colour{};
  for (unsigned part = 0; part < colour.size(); ++part) {
    const unsigned both = cpu.read_byte(
        tiles.segment,
        at(tiles.offset, static_cast<std::uint16_t>(first + part)));
    colour[part] = static_cast<std::uint8_t>(((both >> shift) & 0x0FU) * 4U);
  }
  return colour;
}

/// Add every pixel of one tile of the wall set wall face `nibble` is drawn
/// from, the set a bank of its own (`data_large_sets`), at the nearest of the
/// sixteen colours.
void histogram_tile_of_a_set(const automap_facts& f, cpu::processor& cpu,
                             std::uint16_t ds, std::uint8_t nibble,
                             std::uint8_t code,
                             std::array<std::uint32_t, 16>& counts) {
  std::size_t bank = 0;
  std::uint16_t first_code = 1;
  const auto slot = static_cast<std::uint16_t>((nibble - 1U) / 5U);
  if (cpu.read_byte(ds, at(f.data_large_sets, slot)) != 0) {
    if (code >= set_first_code) {
      bank = slot + 1U;
      first_code = set_first_code;
    }
  } else {
    while (bank < f.bank_last_tile.size() && code > f.bank_last_tile[bank]) {
      ++bank;
    }
    if (bank == f.bank_last_tile.size()) {
      return;
    }
    first_code = cpu.read_word(
        ds, at(f.data_bank_first_tile, static_cast<std::uint16_t>(bank * 2)));
  }
  if (code < first_code) {
    return;
  }
  const far_pointer tiles = far_at(
      cpu, ds, at(f.data_tile_banks, static_cast<std::uint16_t>(bank * 4)));
  if (!followable(tiles, set_first_tile) ||
      cpu.read_word(tiles.segment, at(tiles.offset, set_tile_bytes)) !=
          tile_pixels) {
    // Not loaded, or a copy set up for another adapter: no colour is read.
    return;
  }
  const std::uint32_t from =
      set_first_tile +
      (static_cast<std::uint32_t>(code - first_code) * tile_pixels);
  if (!followable(tiles, from + tile_pixels)) {
    return;
  }
  for (std::uint16_t pixel = 0; pixel < tile_pixels; ++pixel) {
    const std::uint8_t index = cpu.read_byte(
        tiles.segment, static_cast<std::uint16_t>(tiles.offset + from + pixel));
    if (index == byte_tile_clear) {
      continue;
    }
    if (index < counts.size()) {
      ++counts[index];
    } else if (index < set_colours_first + counts.size()) {
      ++counts[nearest_of_sixteen(
          colour_of_a_set(cpu, tiles, index - set_colours_first))];
    }
  }
}

/// The colour of a wall face of kind `nibble`, or -1 when the program is
/// not holding what this would need to work it out.
[[nodiscard]] int texture_colour(const automap_facts& f, cpu::processor& cpu,
                                 std::uint16_t ds, std::uint8_t nibble) {
  if (nibble < 1 || nibble > 15) {
    return -1;
  }
  const far_pointer table = far_at(cpu, ds, f.data_shape_tiles);
  const auto row_at = static_cast<std::uint32_t>(nibble - 1) * shape_row_bytes;
  if (!followable(table, row_at + shape_row_bytes)) {
    return -1;
  }

  // The largest shape the renderer has: the one whose rectangle of tiles
  // covers the most of the view, which is the head-on face.
  unsigned widest = 0;
  unsigned widest_extent = 0;
  for (unsigned shape = 0; shape < shape_count; ++shape) {
    const unsigned extent =
        static_cast<unsigned>(cpu.read_byte(
            ds, at(f.data_shape_columns, static_cast<std::uint16_t>(shape)))) *
        cpu.read_byte(ds,
                      at(f.data_shape_rows, static_cast<std::uint16_t>(shape)));
    if (extent > widest_extent) {
      widest_extent = extent;
      widest = shape;
    }
  }
  if (widest_extent == 0 || widest_extent > shape_row_bytes) {
    return -1;
  }
  const std::uint8_t first_slot = cpu.read_byte(
      ds, at(f.data_shape_first_slot, static_cast<std::uint16_t>(widest)));

  std::array<std::uint32_t, 16> counts{};
  const auto row = static_cast<std::uint16_t>(table.offset + row_at);
  for (unsigned i = 0; i < widest_extent; ++i) {
    // The slot is a byte and the renderer lets it wrap, so this does too;
    // a slot past the end of a row is not part of this shape.
    const auto slot = static_cast<std::uint8_t>(first_slot + i);
    if (slot >= shape_row_bytes) {
      continue;
    }
    const std::uint8_t code = cpu.read_byte(table.segment, at(row, slot));
    if (code == 0) {
      continue;
    }
    if (f.data_large_sets != 0) {
      histogram_tile_of_a_set(f, cpu, ds, nibble, code, counts);
    } else if (f.screen == seam_pixels::screen_format::byte_a_pixel) {
      histogram_tile_of_bytes(f, cpu, ds, code, counts);
    } else {
      histogram_tile(f, cpu, ds, code, counts);
    }
  }

  // The modal colour that is not black: black is the gap between things
  // in almost every one of these tiles, and it is also the panel's own
  // "nobody has been here".
  unsigned best = 0;
  std::uint32_t best_count = 0;
  for (unsigned colour = 1; colour < counts.size(); ++colour) {
    if (counts[colour] > best_count) {
      best_count = counts[colour];
      best = colour;
    }
  }
  return best_count > 0 ? static_cast<int>(best) : -1;
}

// ---------------------------------------------------------------------------
// Which wall faces are doors (M5-E2a)
// ---------------------------------------------------------------------------
//
// **The renderer picks a wall's graphic from its face nibble alone.** It
// never consults the style bits — those govern movement and the prompt
// that asks whether to force a door, and are invisible in the view. So a
// door *leaf* is drawn exactly when the nibble indexes a door graphic,
// and neither "style is not solid" (which paints every archway as a door)
// nor "style is shut" (which drops every open one) can ever match what
// the player is looking at. Both test the wrong plane.
//
// There is no boolean anywhere that says "this graphic is a door". What
// there is, is evidence: a face that is *shut* is unarguably a door, and
// it names its nibble. Two sources of that evidence are combined
// (`map_format::door_kinds`, shared with the scene read):
//
//   * **this map's own shut faces**, scanned when the party arrives;
//   * **a table of every shut face in the shipped data**, because
//     the evidence is scattered. Five sub-maps of one castle share a wall
//     set and the shut instances are on three of them; without the table
//     the other two draw their doors as archways.
//
// All four rules that can end in a leaf — a shut face, a kind seen shut
// on this map, a kind only the table names, and a map nothing is known
// about — draw the same two yellow pixels, so the panel **counts** the
// leaves it draws by which rule drew each (`automap_door_evidence`). It
// is a counter and not a decision: the pixels are what they were before
// it was kept, nothing in the machine reads it, and it exists because
// every driven run up to #268 was over New Phlan, where the last of the
// four is the only one that ever ran, and a still could not say so.
//
// The durable identity of a wall graphic is (disk, WALLDEF block, row):
// the same block reused in another slot or another area is the same
// pictures. That is what the table is keyed on, and it is why it is a
// fact table rather than a list of areas.
//
// **What this deliberately does not carry** is the proven design's
// runtime *learning* across maps — a table that remembers a shut face
// seen on one map and applies it to another. It is there to be robust
// against other revisions of the data. This seam is unavailable for any
// binary its fingerprint does not name (`seam.h`), and the table was
// derived from that binary's own data, so learning could only ever
// matter for data this seam refuses to run against.

/// The three wall-set slots' block numbers, read through the bus: what
/// the door table is keyed on.
[[nodiscard]] map_format::wall_set_blocks wall_set_of(const automap_facts& f,
                                                      cpu::processor& cpu,
                                                      std::uint16_t ds) {
  map_format::wall_set_blocks blocks{};
  for (unsigned slot = 0; slot < map_format::wall_set_slots; ++slot) {
    blocks[slot] =
        cpu.read_word(ds, at(f.profile.data_wall_set,
                             static_cast<std::uint16_t>(
                                 (slot + 1U) * map_format::wall_set_stride)));
  }
  return blocks;
}

// ---------------------------------------------------------------------------
// Drawing the panel, into its own buffer
// ---------------------------------------------------------------------------

// With what `automap_draw.h` has: the strokes, the marks and the label.

// ---------------------------------------------------------------------------
// The zone label (M5-E2b)
// ---------------------------------------------------------------------------
//
// The band the panel's geometry leaves — `automap.h`'s eight text columns
// to the right of the map — says where the party is, because nothing else
// on this screen does: the program's own status row under the panel shows
// coordinates, a compass and the clock, and never a place.

/// Where the program keeps the far pointer to its font: of bits, or of
/// pictures (glyph_pictures.h).
[[nodiscard]] constexpr std::uint16_t font_pointer_of(
    const program_profile& profile) noexcept {
  return profile.data_glyph_images != 0 ? profile.data_glyph_images
                                        : profile.data_font_pointer;
}

/// The ink of the program's pictures of its glyphs, as bits: `read_font()`
/// for a program whose font is pictures. On the panel's black their shadow
/// is not seen.
[[nodiscard]] bool read_pictured_font(const automap_facts& f,
                                      cpu::processor& cpu, std::uint16_t ds,
                                      font_table& font) {
  const far_pointer pointer = far_at(cpu, ds, font_pointer_of(f.profile));
  if (!followable(pointer, glyph_pictures::picture_header +
                               glyph_pictures::glyphs_bytes)) {
    return false;
  }
  auto from = static_cast<std::uint16_t>(pointer.offset +
                                         glyph_pictures::picture_header);
  for (std::uint8_t& row : font) {
    row = 0;
    for (unsigned x = 0; x < 8; ++x) {
      if (cpu.read_byte(pointer.segment, from) == glyph_pictures::ink) {
        row = static_cast<std::uint8_t>(row | (0x80U >> x));
      }
      from = at(from, 1);
    }
  }
  return true;
}

/// The program's own glyphs, copied out of its memory through the bus.
///
/// False when the far pointer is not one that can be followed, which
/// covers the program's own "the font is not installed yet" and every way
/// a pointer it has not set up can point somewhere a seam must not read.
[[nodiscard]] bool read_font(const automap_facts& f, cpu::processor& cpu,
                             std::uint16_t ds, font_table& font) {
  if (f.profile.data_glyph_images != 0) {
    return read_pictured_font(f, cpu, ds, font);
  }
  const far_pointer pointer = far_at(cpu, ds, f.profile.data_font_pointer);
  if (!followable(pointer, font_bytes)) {
    return false;
  }
  for (std::uint16_t i = 0; i < font_bytes; ++i) {
    font[i] = cpu.read_byte(pointer.segment, at(pointer.offset, i));
  }
  return true;
}

using map_format::zone_fallback;
using map_format::zone_label;

/// The colour a wall face of kind `nibble` is drawn in.
///
/// Its texture's own colour where one has been worked out (M5-E2a), and
/// otherwise the area's frame colour — the colour the program frames that
/// area's screens in — and brown when the program has not set even that.
/// The fallback matters: a wall set that has not finished loading, or a
/// nibble whose tiles are entirely black, has to draw as *something*.
///
/// The one rule on top: a wall the same colour as the floor is not a wall
/// a player can see, so it is shifted to its bright twin — away from
/// black if that is where it lands, and away from the door yellow, which
/// means something else on this panel.
[[nodiscard]] std::uint8_t wall_colour(const automap_state& state,
                                       std::uint8_t nibble,
                                       std::uint8_t frame_colour,
                                       std::uint8_t floor_colour) noexcept {
  std::uint8_t colour = state.wall_colour_known(nibble)
                            ? state.wall_colour(nibble)
                            : (frame_colour != 0 ? frame_colour : colour_brown);
  if (colour == floor_colour) {
    colour = static_cast<std::uint8_t>(colour ^ 8U);
    if (colour == colour_door) {
      colour = colour_white;
    }
    if (colour == colour_black) {
      colour = colour_grey;
    }
  }
  return colour;
}

/// Work out, once for this map, what colour each kind of wall face on it
/// is and which kinds are doors.
///
/// Only the faces the map actually uses are histogrammed — there are
/// fifteen possible and a map uses a handful, and each one costs a walk
/// over every pixel of a tile.
void learn_appearance(const automap_facts& f, machine& box, std::uint16_t ds,
                      const sample& now, const map_grid& grid,
                      std::uint16_t banks) {
  automap_state& state = box.automap();
  state.begin_appearance(now.area, now.geo, banks);
  const map_format::door_evidence doors =
      map_format::door_kinds(f.places(), grid, now.disk, now.area,
                             wall_set_of(f, box.processor(), ds));
  state.set_door_nibbles(doors.seen, doors.from_table);

  std::uint16_t wanted = 0;
  for (unsigned y = 0; y < automap_map_side; ++y) {
    for (unsigned x = 0; x < automap_map_side; ++x) {
      for (const unsigned lane : lanes) {
        const std::uint8_t face = face_of(grid, x, y, lane);
        if (face != 0) {
          wanted = static_cast<std::uint16_t>(wanted | (1U << face));
        }
      }
    }
  }
  for (std::uint8_t nibble = 1; nibble <= 15; ++nibble) {
    if (((wanted >> nibble) & 1U) == 0) {
      continue;
    }
    const int colour = texture_colour(f, box.processor(), ds, nibble);
    if (colour > 0) {
      state.set_wall_colour(nibble, static_cast<std::uint8_t>(colour));
    }
  }
}

/// The whole panel into its own buffer. `font` is null when the program
/// has not installed its glyphs yet, which is the one thing that can
/// leave the band empty.
void render(const automap_facts& f, automap_state& state,
            const automap_record& map, const map_grid& grid, const sample& now,
            const font_table* font) {
  panel_pixels& panel = state.pixels();
  panel.fill(colour_black);

  const unsigned px = now.x;
  const unsigned py = now.y;
  const unsigned facing = now.facing;
  const std::uint8_t floor_colour = now.floor_colour;
  const std::uint8_t frame_colour = now.frame_colour;

  // The band first. It is disjoint from the map's sixteen cells by
  // construction (`automap.h`), so nothing below can reach it and nothing
  // here can reach the map.
  if (font != nullptr) {
    zone_fallback fallback{};
    // The place is where the party stands on the loaded grid, which is the
    // square itself except where a script numbers its own (`sample`).
    automap_draw::draw_label(panel,
                             zone_label(f.places(), now.disk, now.area, now.geo,
                                        {.map = &grid,
                                         .x = now.stored_x,
                                         .y = now.stored_y,
                                         .level = now.level},
                                        fallback),
                             *font);
  }

  const std::uint16_t doors = state.door_nibbles();
  const std::uint16_t seen_kinds = state.door_nibbles_seen();
  state.begin_doors_drawn();
  const auto cell = static_cast<int>(automap_cell_pixels);
  // Only the place the party is in: a wilderness lair shares its grid
  // with the area's other lairs, and what was explored of those is
  // somewhere else (`map_format::place_of`). A page of a script's
  // numbering is the place it is in, whole.
  const map_format::place_squares here = map_format::place_of(
      f.places(), now.disk, now.area, now.geo,
      {.map = &grid, .x = now.stored_x, .y = now.stored_y, .level = now.level});
  const auto shown = [&](unsigned cx, unsigned cy) {
    return (now.numbered || here[map_format::cell_of(cx, cy)]) &&
           automap_state::seen(map, cx, cy);
  };
  // A border as the panel draws it: on a page of a script's numbering, the
  // stored square's it was stood on, turned (`numbered_border_of`).
  const auto border_at = [&](unsigned cx, unsigned cy, unsigned lane) {
    return now.numbered ? map_format::numbered_border_of(
                              grid, map, cx, cy, lane, doors, seen_kinds)
                        : map_format::border_of(
                              grid, cx, cy, lane,
                              map_format::doors_at(f.places(), now.disk,
                                                   now.area, cx, cy, doors),
                              seen_kinds);
  };

  for (unsigned cy = 0; cy < automap_map_side; ++cy) {
    for (unsigned cx = 0; cx < automap_map_side; ++cx) {
      if (!shown(cx, cy)) {
        continue;
      }
      const int x0 = static_cast<int>(cx) * cell;
      const int y0 = static_cast<int>(cy) * cell;
      for (int y = 0; y < cell; ++y) {
        for (int x = 0; x < cell; ++x) {
          put(panel, x0 + x, y0 + y, floor_colour);
        }
      }

      for (const unsigned lane : lanes) {
        // Both sides of the border, by the rule the scene read says in
        // words (`map_format::border_of`).
        const map_format::border edge = border_at(cx, cy, lane);
        if (edge.kind == map_format::border_kind::open) {
          continue;
        }
        const bool door = edge.kind == map_format::border_kind::door;
        const automap_door_evidence why = edge.why;
        const std::uint8_t wall =
            wall_colour(state, edge.face, frame_colour, floor_colour);

        if (door) {
          // Which of the four rules put it there (#268). A counter and
          // nothing else: the pixels below are what they were before it
          // was kept, and a host prints it so a still of a leaf is
          // evidence for a rule rather than an inference about one.
          state.count_door_drawn(why);

          // The wall-colour flanks first, at the ordinary one-pixel
          // thickness, so the leaf stays joined to the wall on either
          // side of it rather than floating in a gap; then the leaf over
          // them, inset by one at each end and two pixels thick.
          stroke(panel, x0, y0, lane, 1, 0, 0, wall);
          stroke(panel, x0, y0, lane, 2, 1, 0, colour_door);
        } else if (edge.kind == map_format::border_kind::passage) {
          stroke(panel, x0, y0, lane, 1, 0,
                 static_cast<int>(automap_cell_pixels) - 2, wall);
        } else {
          stroke(panel, x0, y0, lane, 1, 0, 0, wall);
        }
      }
    }
  }

  for (std::size_t i = 0; i < map.marker_count; ++i) {
    const unsigned mx = map.marker_x[i];
    const unsigned my = map.marker_y[i];
    if (!shown(mx, my) || (mx == (px & 0x0FU) && my == (py & 0x0FU))) {
      continue;
    }
    const int x0 = static_cast<int>(mx) * cell;
    const int y0 = static_cast<int>(my) * cell;
    if (map.marker_kind[i] == automap_marker::entrance) {
      draw_mark(panel, x0, y0, mark_entrance, colour_green);
    } else if (map.marker_kind[i] == automap_marker::exit) {
      draw_mark(panel, x0, y0, mark_exit, colour_cyan);
    }
  }

  // The party last, so nothing is ever drawn over it but its own
  // square's doors, where the program's row says so.
  const int party_x0 = static_cast<int>(px & 0x0FU) * cell;
  const int party_y0 = static_cast<int>(py & 0x0FU) * cell;
  draw_mark(panel, party_x0, party_y0, arrow_for(facing), colour_white);
  if (f.doors_over_party) {
    for (const unsigned lane : lanes) {
      if (border_at(px & 0x0FU, py & 0x0FU, lane).kind ==
          map_format::border_kind::door) {
        leaf_beside_mark(panel, party_x0, party_y0, lane);
      }
    }
  }
}

// ---------------------------------------------------------------------------
// Putting it on the screen
// ---------------------------------------------------------------------------

/// The panel onto the screen, page zero: the program keeps a second page
/// for its own composition, but page zero is the one being displayed while
/// the party is on the adventure screen.
///
/// A row of the panel is twenty-two whole bytes of a plane, so nothing is
/// shifted and nothing is read back to be merged (`automap.h` has why the
/// rect is the rect).
void blit(machine& box, const automap_state& state) {
  const panel_pixels& panel = state.pixels();
  constexpr seam_pixels::block where{
      .first_column = automap_panel_x / 8,
      .last_column = ((automap_panel_x + automap_panel_width) / 8) - 1,
      .top = automap_panel_y,
      .rows = automap_panel_height};
  seam_pixels::put(box, where, [&panel](unsigned x, unsigned row) {
    return panel[(static_cast<std::size_t>(row) * automap_panel_width) +
                 (x - automap_panel_x)];
  });
}

// ---------------------------------------------------------------------------
// The hotkey
// ---------------------------------------------------------------------------

/// Tab, as the BIOS hands it over: scan code in the high byte, character
/// in the low one. Matched whole — the character alone would also catch
/// Ctrl-I, which is the program's key and not this seam's.
constexpr std::uint16_t key_tab = 0x0F09;

/// The keystrokes the party's bar answers by stepping the program's
/// roster cursor and redrawing the party list, which the panel takes for
/// as long as it is up (M5-E2d).
///
/// **Why it takes them at all.** The redraw is of the block of cells the
/// panel is drawn on: the map is painted over, this seam puts it back on
/// the next pass, and what the player sees is the roster flashing up in
/// its place. Two of these keys are a command a player means, the next
/// and the previous party member; the rest step the cursor back to the
/// party's first member. Every one of them has its whole visible effect
/// behind the panel, and a command like that is one the panel may decline
/// while it is the thing on the screen.
///
/// **Which keys, exactly.** The bar's input routine is called in its raw
/// mode, and in that mode it hands the adventuring screen two kinds of
/// key the menu does not name:
///
///   * **every extended keystroke**, at its scan code. Four of those are
///     the moves (up, left, right, down); every other one — Home, End,
///     PgUp, PgDn, the keypad's 5 with Num Lock off, the function keys,
///     Insert, Delete, an Alt chord — goes to the roster cursor.
///   * **a keypad digit or `\`**, translated through a table in the data
///     segment. The even digits are the moves; 1, 3, 7 and 9 become the
///     scan codes of End, PgDn, Home and PgUp, 5 becomes a space, and `\`
///     becomes the character `7` — all of them roster-cursor steps.
///
/// Anything else it either answers from the menu or throws away, so the
/// rule is the program's own, and nothing outside it is taken. The
/// character is enough for the second kind, unlike Tab: nothing else on
/// this machine makes a digit.
///
/// Which scan codes are the moves, and so which digits, is the program's:
/// a row of the fact table (`bar_kept_scans`, `roster_chars`). On Secret
/// of the Silver Blades the party's bar does not move the party at all —
/// its move mode does, with a bar of its own — so Up and Down and the
/// keypad's 2 and 8 are roster steps there, and Left and Right, which move
/// the bar's lit word, are the bar's.

/// What the keystroke at the head of the buffer is, to this seam.
enum class claimable : std::uint8_t {
  /// Somebody else's key. Every key is this one, nearly always.
  none,
  /// Tab: show the panel, or take it away.
  panel,
  /// A roster-cursor step, which is only this seam's while the panel is
  /// the thing on those cells.
  roster_cursor,
};

[[nodiscard]] claimable claimable_of(const automap_facts& f,
                                     std::uint16_t key) noexcept {
  if (key == key_tab) {
    return claimable::panel;
  }
  const auto character = static_cast<std::uint8_t>(key & 0xFFU);
  const auto scan = static_cast<std::uint8_t>(key >> 8U);
  if (character == 0) {
    const bool kept =
        std::ranges::find(f.bar_kept_scans, scan) != f.bar_kept_scans.end();
    return scan == 0 || kept ? claimable::none : claimable::roster_cursor;
  }
  return std::ranges::find(f.roster_chars, character) != f.roster_chars.end()
             ? claimable::roster_cursor
             : claimable::none;
}

/// Take the next keystroke out of the BIOS buffer if it is one this seam
/// wants **right now** — which is the whole of the fidelity argument: a
/// key the seam is not going to act on is left exactly where the program
/// would have found it.
[[nodiscard]] claimable claim_key(const automap_facts& f, cpu::processor& cpu,
                                  std::uint16_t ds, bool want_panel,
                                  bool want_cursor) {
  if (menu_bar::second_half_is_next(cpu, f.profile, ds)) {
    // The second half of an extended key is waiting. The two halves have
    // to stay adjacent, so nothing is touched on this pass.
    return claimable::none;
  }

  const std::uint16_t head =
      cpu.read_word(bda::segment, bda::keyboard_buffer_head);
  const std::uint16_t tail =
      cpu.read_word(bda::segment, bda::keyboard_buffer_tail);
  if (head == tail) {
    return claimable::none;
  }
  const claimable which = claimable_of(f, cpu.read_word(bda::segment, head));
  if (which == claimable::none || (which == claimable::panel && !want_panel) ||
      (which == claimable::roster_cursor && !want_cursor)) {
    return claimable::none;
  }

  auto next = static_cast<std::uint16_t>(head + 2U);
  if (next >= bda::keyboard_buffer_end) {
    next = bda::keyboard_buffer;
  }
  cpu.write_word(bda::segment, bda::keyboard_buffer_head, next);
  return which;
}

// ---------------------------------------------------------------------------
// The tick
// ---------------------------------------------------------------------------

/// A cheap mixed hash of the few bytes a decision depends on. Not a
/// digest of anything and not compared against anything outside this
/// file — it exists so that a screen nothing has changed about costs a
/// comparison instead of ten thousand bus cycles.
[[nodiscard]] std::uint32_t mix(std::uint32_t seed, std::uint32_t value) {
  std::uint32_t hash = seed ^ value;
  hash *= 16777619U;
  return hash ^ (hash >> 13U);
}

/// Whether the overland is up in the adventuring mode (`area_overland_up`).
[[nodiscard]] bool overland_in_the_window(const automap_facts& f,
                                          cpu::processor& cpu,
                                          std::uint16_t ds) {
  if (f.area_overland_up == 0) {
    return false;
  }
  const far_pointer record = far_at(cpu, ds, f.profile.data_area_record);
  return record.segment != 0 &&
         cpu.read_byte(record.segment, at(record.offset, f.area_overland_up)) ==
             1;
}

/// Whether the program is on the screen this panel is a map of, with a
/// map loaded and nothing scripted in flight.
[[nodiscard]] bool adventuring(const automap_facts& f, cpu::processor& cpu,
                               std::uint16_t ds) {
  const program_profile& profile = f.profile;
  if (cpu.read_byte(ds, profile.data_game_mode) != profile.mode_adventure) {
    return false;
  }
  if (profile.data_view_kind != 0) {
    if (cpu.read_byte(ds, profile.data_view_kind) != profile.view_kind_grid) {
      return false;
    }
  } else if (cpu.read_byte(ds, profile.data_area_id) == 0) {
    // A program with no view kind (Curse) is in this mode from its first
    // instruction, titles and all; an area is up once its id is non-zero,
    // which is the scene read's rule too (scene.cpp).
    return false;
  }
  if (cpu.read_byte(ds, profile.data_in_transition) != 0 ||
      cpu.read_word(ds, at(profile.data_map_pointer, 2)) == 0 ||
      overland_in_the_window(f, cpu, ds)) {
    return false;
  }
  if (!f.geometry_says_a_grid_is_up) {
    return true;
  }
  const std::uint16_t record_offset =
      cpu.read_word(ds, profile.data_area_record);
  const std::uint16_t record_segment =
      cpu.read_word(ds, at(profile.data_area_record, 2));
  if (record_segment == 0) {
    return false;
  }
  if (f.overland_on_the_grid &&
      cpu.read_word(record_segment,
                    at(record_offset, profile.area_shown_in_3d)) == 0) {
    return false;
  }
  // Pages of story whose script has no grid: the map pointer is the last
  // area's, or nobody's.
  const std::uint16_t block = at(record_offset, profile.area_geometry_block);
  return profile.area_fields_are_bytes
             ? cpu.read_byte(record_segment, block) != 0
             : cpu.read_word(record_segment, block) != 0;
}

/// Whether the party is on an overland the program walks it over in the
/// adventuring mode, or in a mode of its own.
[[nodiscard]] bool on_the_overland(const automap_facts& f, cpu::processor& cpu,
                                   std::uint16_t ds) {
  const program_profile& profile = f.profile;
  const std::uint8_t mode = cpu.read_byte(ds, profile.data_game_mode);
  if (!f.overland_on_the_grid) {
    return mode == profile.mode_travel;
  }
  const std::uint16_t offset = cpu.read_word(ds, profile.data_area_record);
  const std::uint16_t segment =
      cpu.read_word(ds, at(profile.data_area_record, 2));
  return mode == profile.mode_adventure && segment != 0 &&
         cpu.read_byte(ds, profile.data_area_id) != 0 &&
         cpu.read_word(segment, at(offset, profile.area_shown_in_3d)) == 0;
}

/// Everything one pass needs off the data segment. The geometry block
/// comes through the area record's far pointer, which is checked before
/// it is followed: nothing lives in segment zero.
[[nodiscard]] bool take_sample(const automap_facts& f, cpu::processor& cpu,
                               std::uint16_t ds, sample& out) {
  const program_profile& profile = f.profile;
  const std::uint16_t record_offset =
      cpu.read_word(ds, profile.data_area_record);
  const std::uint16_t record_segment =
      cpu.read_word(ds, at(profile.data_area_record, 2));
  if (record_segment == 0) {
    return false;
  }

  // A program with one disk keeps no number for it (Pools of Darkness).
  out.disk = profile.data_disk_number == 0
                 ? std::uint8_t{1}
                 : cpu.read_byte(ds, profile.data_disk_number);
  out.geo = cpu.read_byte(record_segment,
                          at(record_offset, profile.area_geometry_block));
  out.area = map_format::place_area(
      f.places(), out.disk, cpu.read_byte(ds, profile.data_area_id), out.geo);
  out.level = 0;
  if (profile.area_level != 0 &&
      map_format::area_keeps_levels(f.places(), out.disk, out.area)) {
    out.level =
        cpu.read_byte(record_segment, at(record_offset, profile.area_level));
  }
  out.x = cpu.read_byte(ds, profile.data_party_x);
  out.y = cpu.read_byte(ds, profile.data_party_y);
  out.facing = cpu.read_byte(ds, profile.data_party_facing);
  out.floor_colour = cpu.read_byte(ds, f.data_ground_colour);
  out.frame_colour = cpu.read_byte(ds, f.data_frame_colour);
  out.map_offset = cpu.read_word(ds, profile.data_map_pointer);
  out.map_segment = cpu.read_word(ds, at(profile.data_map_pointer, 2));
  out.numbered = false;
  out.stored_x = out.x;
  out.stored_y = out.y;
  out.stored_facing = out.facing;
  out.turns = 0;

  // The facing byte indexes the map's own lane numbering, and only the
  // four cardinals are in it. Anything else is not a party facing.
  if ((out.facing & 1U) != 0 || out.facing > lane_west) {
    return false;
  }

  if (profile.area_shown_column != 0 &&
      cpu.read_word(record_segment,
                    at(record_offset, profile.area_shown_column)) !=
          shown_none) {
    // The status line prints the script's square (#609): the line's
    // routine prints the two words' low bytes, and the facing byte plus the
    // script's turns, twice them while the 3D word is set, as a lane. A
    // turn that lands between two lanes is not a facing the line names.
    const std::uint16_t turn = cpu.read_word(
        record_segment, at(record_offset, profile.area_shown_turn));
    const bool in_3d =
        cpu.read_word(record_segment,
                      at(record_offset, profile.area_shown_in_3d)) != 0;
    const unsigned lanes_turned = in_3d ? 2U * turn : turn;
    if ((lanes_turned & 1U) != 0) {
      return false;
    }
    out.numbered = true;
    out.turns = static_cast<std::uint8_t>((lanes_turned / 2U) & 3U);
    out.x = cpu.read_byte(record_segment,
                          at(record_offset, profile.area_shown_column));
    out.y = cpu.read_byte(record_segment,
                          at(record_offset, profile.area_shown_row));
    out.facing = static_cast<std::uint8_t>(
        map_format::numbered_lane(out.stored_facing, out.turns));
  }
  // A floor that is fog-black would draw an explored cell as an
  // unexplored one. The program has not set the byte (`floor_when_unset`).
  if (out.floor_colour == 0) {
    out.floor_colour = f.floor_when_unset;
  }
  return true;
}

/// Copy the program's map out of its memory, through the bus, as the
/// program's own reads would.
///
/// The pointer is bounds-checked first, because a handler at a keyboard
/// poll runs whenever the program feels like polling and a far pointer
/// that has not been set up yet points anywhere. A read above
/// conventional memory is a read of the video window, which loads the
/// adapter's latches — a seam that wandered there would be changing the
/// machine to look at it.
[[nodiscard]] bool copy_map(cpu::processor& cpu, const sample& state,
                            map_grid& grid) {
  const std::uint32_t base =
      cpu::physical_address(state.map_segment, state.map_offset);
  if (base + map_bytes > conventional_ram_size) {
    return false;
  }
  if (state.map_offset > static_cast<std::uint16_t>(0x10000U - map_bytes)) {
    return false;
  }
  for (std::uint16_t i = 0; i < map_bytes; ++i) {
    grid[i] = cpu.read_byte(state.map_segment, at(state.map_offset, i));
  }
  return true;
}

/// Put the party roster back, because the panel wrote over it and only
/// the program can redraw it from live state.
///
/// **The roster and nothing else** (M5-E2d). Until this, the panel closed
/// by calling the program's per-mode screen composer, which repaints the
/// viewport and the status line as well. A vendor's portrait lives in the
/// viewport: closing the panel in the middle of a conversation painted
/// the 3D view over the person the player was talking to and left the
/// question on the screen with nothing asking it. The panel covers the
/// roster, so the roster is what it owes back, and the property the
/// composer was chosen for survives — the drawer paints from live state,
/// which a snapshot of the pixels could never do, since the program
/// redraws single roster rows while the panel is up.
///
/// **Two calls, because the drawer alone is not enough.** It puts the
/// header on the roster's own row and one row per member below it, and
/// clears exactly one row after the last — so the panel's first row,
/// which is above that header, and every row below the party would keep
/// their pixels. The clear ahead of it is the panel's rect exactly, which
/// is the same rect the covered-cells test is made in.
///
/// A batch (`seam_context::call_program`, #188). The panel is marked down
/// *before* it is queued: when the batch finishes the engine offers this
/// point again, and a handler that had not already recorded what it was
/// doing would queue the same calls a second time.
///
/// `roster_just_drawn` is the program having drawn the roster on this
/// very screen (`automap_state::roster_over_stranded()`), which answers
/// the mode test below by itself: a temple's or a shop's screen is the
/// program's shop mode, and it draws the roster there with this drawer.
bool give_the_roster_back(const automap_facts& f, machine& box,
                          seam_context& ctx, std::uint16_t ds,
                          bool roster_just_drawn = false) {
  const program_profile& profile = f.profile;
  automap_state& state = box.automap();
  state.set_panel_on_screen(false);
  state.set_drawn_signature(0);
  state.set_stranded(false);
  state.set_roster_over_stranded(false);

  cpu::processor& cpu = box.processor();
  const std::uint8_t mode = cpu.read_byte(ds, profile.data_game_mode);
  // A zero travel mode is a program without one (Secret of the Silver
  // Blades), not the party menu's mode 0.
  const bool travel = profile.mode_travel != 0 && mode == profile.mode_travel;
  if (!roster_just_drawn && mode != profile.mode_camp && !travel &&
      mode != profile.mode_adventure) {
    // Belt and braces, and the program's own rule: the roster is only
    // there to be redrawn on the modes that have one. A repaint the
    // program cannot perform would leave a corrupted screen, which is a
    // worse answer than a missing one.
    return false;
  }

  const auto image = static_cast<std::uint16_t>(ctx.image_base() / 16U);
  const std::array<std::uint16_t, 4> clear{
      automap_panel_left_col, automap_panel_top_row, automap_panel_right_col,
      automap_panel_bottom_row};
  const std::array<std::uint16_t, 2> current{
      cpu.read_word(ds, at(profile.data_current_member, 2)),
      cpu.read_word(ds, profile.data_current_member)};
  return call_entry(ctx, profile.frames_paragraph, profile.clear_region_entry,
                    clear) &&
         ctx.call_program(
             static_cast<std::uint16_t>(image + f.roster_call_paragraph),
             f.roster_call_offset, current);
}

/// Take the panel off the screen because somebody other than the
/// adventuring screen is asking the player something, and the panel is
/// sitting on the party roster while they answer (M5-E2d).
///
/// **Off the screen, not closed.** The player asked for the panel and has
/// not un-asked: an encounter's `COMBAT WAIT FLEE PARLAY`, a vendor's
/// yes/no or a script's menu is the program's question and not the
/// player's Tab, so `panel_open()` is left alone and the map comes back
/// at the first poll under the party's own bar — after a successful
/// flee the party is back on its bar with the map it had.
///
/// **Only when it is really on the screen**, or when some of it is still
/// there around a roster the program drew over it
/// (`automap_state::stranded()`), and that is the whole of the
/// distinction. Everything that takes the panel's *cells* cleared them
/// first and is drawing there: the panel has already stopped claiming
/// them, the program will repaint the roster when it is done, and the map
/// comes back the way it always has. What is left over is the case this
/// is for — a question that takes neither the screen nor the cells, and
/// would otherwise be answered from behind a map.
///
/// True when it acted, and then the handler is finished for this pass: a
/// batch may be outstanding, and there is nothing to draw while the panel
/// is coming down anyway.
[[nodiscard]] bool yield_to_the_program(const automap_facts& f, machine& box,
                                        seam_context& ctx, std::uint16_t ds) {
  const automap_state& state = box.automap();
  if (!state.panel_open()) {
    return false;
  }
  if (state.panel_on_screen()) {
    (void)give_the_roster_back(f, box, ctx, ds);
    return true;
  }
  if (state.roster_over_stranded()) {
    (void)give_the_roster_back(f, box, ctx, ds, true);
    return true;
  }
  return false;
}

/// What the panel does with a Tab it has decided is its own. True when
/// the roster is coming back through a batch, which is the caller's cue
/// that it is finished for this pass.
[[nodiscard]] bool toggle_panel(const automap_facts& f, machine& box,
                                seam_context& ctx, std::uint16_t ds) {
  automap_state& state = box.automap();
  const bool open = !state.panel_open();
  state.set_panel_open(open);
  if (!open && state.panel_on_screen()) {
    (void)give_the_roster_back(f, box, ctx, ds);
    return true;
  }
  state.set_drawn_signature(0);
  return false;
}

/// Whether a roster-cursor step is this seam's key on this pass: only
/// while the panel is the thing on the cells that step would repaint, and
/// not in a move mode of the program's own, whose bar steps and turns the
/// party on those keys and touches no roster row.
[[nodiscard]] bool cursor_keys_are_the_panels(const automap_facts& f,
                                              cpu::processor& cpu,
                                              std::uint16_t ds,
                                              const automap_state& state) {
  if (f.data_move_mode != 0 && cpu.read_byte(ds, f.data_move_mode) != 0) {
    return false;
  }
  if (overland_in_the_window(f, cpu, ds)) {
    return false;
  }
  return state.panel_open() && !state.panel_covered();
}

/// Whether the panel may take a key at all: not while the journal's reader
/// is up over it. Up and Down, Home and End are the reader's rows, and on a
/// bar that hands them to the roster the panel would take them first.
[[nodiscard]] bool takes_keys(const machine& box) {
  return !box.journal().reader_open();
}

/// This seam's own word that says whose bar is up has been read since it
/// was switched on (#628): zero, the value `enable()` gives every word,
/// until then.
constexpr unsigned word_bar_read = 0;

/// On a program whose reader polls before it reads (`polls_before_its_read`):
/// a key was taken at the last poll and the program has been handed
/// nothing since, and this seam's batch is behind the arrival about to be
/// offered again. Zero until then, as every word starts.
constexpr unsigned word_poll_took = 1;
constexpr unsigned word_batch_back = 2;

/// Whether the BIOS ring is empty.
[[nodiscard]] bool ring_empty(cpu::processor& cpu) {
  return cpu.read_word(bda::segment, bda::keyboard_buffer_head) ==
         cpu.read_word(bda::segment, bda::keyboard_buffer_tail);
}

/// What one poll did, to the words above: a key taken sets the first; any
/// other poll clears it, but the one this seam's own batch is behind,
/// which is the same poll offered again.
void note_poll(const automap_facts& f, seam_context& ctx, bool took) {
  if (!f.polls_before_its_read) {
    return;
  }
  const bool again = ctx.scratch(word_batch_back) != 0;
  ctx.set_scratch(word_batch_back, 0);
  if (took) {
    ctx.set_scratch(word_poll_took, 1);
  } else if (!again) {
    ctx.set_scratch(word_poll_took, 0);
  }
}

/// A batch of this seam's is on its way, and the poll it is behind will be
/// offered again.
void note_batch(const automap_facts& f, seam_context& ctx) {
  if (f.polls_before_its_read) {
    ctx.set_scratch(word_batch_back, 1);
  }
}

/// How many of the program's frames `inside_the_party_bar()` looks up.
/// The key routines are called from the menu-bar routine itself, whose
/// frame is the first; the rest is margin.
constexpr unsigned bar_frames_walked = 8;

/// Whether the program is inside the adventuring loop's own call into the
/// menu-bar routine, read off the program's frames (#628).
///
/// **For a seam switched on while the bar is already up.** The bar's
/// entry is where `at_command_bar()` learns whose bar it is, and a player
/// sitting at the party's bar is inside that call, past its entry: the
/// seam would not know the bar was the party's until the next call, after
/// a step or a turn. So the first key point after the seam is switched on
/// reads it here instead.
///
/// **The frames are the program's own chain**: each routine keeps its
/// caller's `BP` at `[BP]` and its far return above it, the chain the
/// overlay manager walks itself. The menu-bar routine has one; a key
/// routine's point is its entry, before it makes its own, so `BP` is the
/// caller's. A frame whose far return is the adventuring loop's, in the
/// segment the overlay manager's word says that module is at now, just
/// past one of its bar calls, is the call `note_command_bar()` would have
/// said was the party's at its entry (the same return it compares). A
/// chain that does not climb, or runs out, says no: the next bar's entry
/// says yes as it always has.
template <const automap_facts& F>
[[nodiscard]] bool inside_the_party_bar(machine& box, const seam_context& ctx) {
  const program_profile& p = F.profile;
  cpu::processor& cpu = box.processor();
  const std::uint16_t adventure = cpu.read_word(
      static_cast<std::uint16_t>(ctx.image_base() >> 4U),
      static_cast<std::uint16_t>(p.adventure_overlay.load_segment_at));
  if (adventure == 0) {
    return false;
  }
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  std::uint16_t bp = regs[cpu::reg16::bp];
  for (unsigned frame = 0; frame < bar_frames_walked && bp != 0; ++frame) {
    const std::uint16_t return_ip = cpu.read_word(ss, at(bp, 2));
    const std::uint16_t return_cs = cpu.read_word(ss, at(bp, 4));
    if (return_cs == adventure &&
        ((p.area_bar_return != 0 && return_ip == p.area_bar_return) ||
         (p.view_bar_return != 0 && return_ip == p.view_bar_return) ||
         (F.move_bar_return != 0 && return_ip == F.move_bar_return))) {
      return true;
    }
    const std::uint16_t caller = cpu.read_word(ss, bp);
    if (caller <= bp) {
      return false;
    }
    bp = caller;
  }
  return false;
}

/// Note which map the party's own bar is up on: the map the party has
/// arrived on (`automap_state::set_arrived_map`), and on a program whose
/// area scripts may number their squares the map their squares are believed
/// on (`automap_state::set_bar_map`), which is forgotten under anybody
/// else's bar.
template <const automap_facts& F>
void note_bar_map(machine& box, std::uint16_t ds) {
  automap_state& state = box.automap();
  sample now{};
  const bool partys = state.at_command_bar() &&
                      adventuring(F, box.processor(), ds) &&
                      take_sample(F, box.processor(), ds, now);
  if (partys) {
    state.set_arrived_map(now.disk, now.area, now.geo, now.level);
  }
  if (F.profile.area_shown_column == 0) {
    return;
  }
  if (partys) {
    state.set_bar_map(now.disk, now.area, now.geo, now.level);
  } else {
    state.forget_bar_map();
  }
}

/// The first key point since the seam was switched on: say whose bar is up
/// from the program's frames, once (#628). Every bar's entry after it says
/// so itself.
template <const automap_facts& F>
void read_the_bar_once(machine& box, seam_context& ctx, std::uint16_t ds) {
  if (ctx.scratch(word_bar_read) != 0) {
    return;
  }
  ctx.set_scratch(word_bar_read, 1);
  box.automap().set_at_command_bar(inside_the_party_bar<F>(box, ctx));
  note_bar_map<F>(box, ds);
}

// ---------------------------------------------------------------------------
// Being switched off with the panel up (#657)
// ---------------------------------------------------------------------------

/// Whether something this seam drew is on the program's screen, or a key
/// it took is still owed an answer: what only one of its own points can
/// put right, so a switch-off waits for one (`seam_context::hold_for_points`).
/// The whole panel, or what is left of it beside a clear
/// (`automap_state::stranded()`); and, on a program whose reader polls
/// before it reads, a key taken at a poll and not yet answered at the read.
template <const automap_facts& F>
[[nodiscard]] bool holds_the_screen(const automap_state& state,
                                    const seam_context& ctx) {
  return state.panel_on_screen() || state.stranded() ||
         (F.polls_before_its_read && ctx.scratch(word_poll_took) != 0);
}

/// Every point says what it holds when it is done, so a switch-off asked
/// for between two of them knows whether it has to wait.
template <const automap_facts& F, seam_handler H>
void and_say_what_it_holds(machine& box, seam_context& ctx) {
  H(box, ctx);
  ctx.hold_for_points(holds_the_screen<F>(box.automap(), ctx));
}

/// At a key point while the seam is on its way off: the roster back over
/// the panel, through the same two calls `Tab` and a question make, and
/// nothing else. The panel stays open, as under somebody else's question,
/// so a seam switched on again draws it at the party's bar; nothing is
/// claimed, drawn or explored. True when a batch is on its way.
template <const automap_facts& F>
bool give_back_to_stop(machine& box, seam_context& ctx, std::uint16_t ds) {
  const automap_state& state = box.automap();
  if (state.panel_on_screen()) {
    return give_the_roster_back(F, box, ctx, ds);
  }
  if (state.roster_over_stranded()) {
    return give_the_roster_back(F, box, ctx, ds, true);
  }
  // Nothing on the screen, or what is left of the panel is beside
  // somebody else's drawing, which puts the roster back itself: a roster
  // drawn over it says when (`at_roster_drawn`).
  return false;
}

// ---------------------------------------------------------------------------
// The handlers
// ---------------------------------------------------------------------------

/// The workhorse: the program is asking whether a key is waiting, which
/// is where it is between commands.
template <const automap_facts& F>
void at_key_pending(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(F, cpu, ctx);
  if (ds == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  read_the_bar_once<F>(box, ctx, ds);
  automap_state& state = box.automap();

  if (ctx.stopping()) {
    // Switched off with the panel up (#657): the roster back, and the
    // switch-off finished once that is done. Polled, and this poll took
    // nothing.
    note_poll(F, ctx, false);
    if (give_back_to_stop<F>(box, ctx, ds)) {
      note_batch(F, ctx);
    }
    return;
  }

  if (!state.at_command_bar()) {
    // Somebody other than the adventuring screen is asking the player
    // something. The panel comes off the screen if it is sitting on the
    // roster while they answer, and it is not drawn and its key is
    // nobody's until the party's own bar is back — when it is drawn again
    // if the player still has it open. Exploration is deliberately *not* gated on this — the
    // party can be standing where a script has something to say about,
    // and a map that skipped that square would stay wrong for the rest of
    // the session. Only the presentation and the key yield, which is the
    // line the covered-cells rule draws too.
    note_poll(F, ctx, false);
    if (yield_to_the_program(F, box, ctx, ds)) {
      return;
    }
  } else {
    const claimable which = claim_key(
        F, cpu, ds, takes_keys(box),
        takes_keys(box) && cursor_keys_are_the_panels(F, cpu, ds, state));
    note_poll(F, ctx, which != claimable::none);
    switch (which) {
      case claimable::panel:
        if (toggle_panel(F, box, ctx, ds)) {
          // The roster is on its way back through a batch. Nothing else
          // this pass.
          note_batch(F, ctx);
          return;
        }
        break;
      case claimable::roster_cursor:
      case claimable::none:
        // A cursor step taken and nothing done with it — its whole
        // visible effect is a repaint of the cells the panel is sitting
        // on — or nobody's key at all. Neither has anything more to do.
        break;
    }
  }

  // **The overland is recorded here too** (M5-E5b, #254). It is not this
  // panel's screen and never will be — the panel stays gated on the
  // interior view below — but it is the same *store*, so a player who has
  // only the automap switched on still has a wilderness trail when they
  // switch the explored overlay on. One recorder, two callers
  // (`automap_overland.h`); this caller draws nothing with what it
  // returns, and on any screen but the travel view it costs three bytes
  // of the data segment and returns.
  if constexpr (F.records_overland) {
    (void)observe_overland(box, ctx, ds);
  }

  if (!adventuring(F, cpu, ds)) {
    const bool overland =
        on_the_overland(F, cpu, ds) || overland_in_the_window(F, cpu, ds);
    if (overland && state.at_command_bar() &&
        yield_to_the_program(F, box, ctx, ds)) {
      // Out of a place with its map up, and the party's own bar is the
      // overland's, where there is no panel: the program put up the roster's
      // rows over the panel and nothing round them, and what is left goes.
      note_batch(F, ctx);
      return;
    }
    if (F.overland_keeps_the_square) {
      const std::uint8_t kept_x = cpu.read_byte(ds, F.profile.data_party_x);
      const std::uint8_t kept_y = cpu.read_byte(ds, F.profile.data_party_y);
      if (overland) {
        state.leave_for_overland(kept_x, kept_y);
      } else {
        state.hold_square(kept_x, kept_y, false);
      }
    }
    return;
  }
  if (F.overland_keeps_the_square &&
      (cpu.read_byte(ds, F.profile.data_party_facing) & 1U) != 0) {
    // The overland is walked in eight directions, and the party comes into
    // a place on the one it had there: a diagonal until the place's script
    // has turned it, and no square to read before that.
    return;
  }
  sample now{};
  if (!take_sample(F, cpu, ds, now)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  // Whether the party's bar has come up on this map since the party came to
  // it, which says a script has placed the party (#651,
  // `automap_state::set_arrived_map`). A map the party is not on is
  // forgotten: a script may bring the party back to it as it took it away.
  const bool placed = state.arrived_on(now.disk, now.area, now.geo, now.level);
  if (!placed) {
    state.forget_arrived_map();
  }
  if (now.numbered &&
      !state.bar_map_is(now.disk, now.area, now.geo, now.level)) {
    // A square of a script's numbering, and the party's bar has not come
    // up on this map since it changed: the numbering may be the last
    // script's, and the square the one the party left
    // (`automap_state::set_bar_map`). Nothing is believed until it has.
    return;
  }

  // Where the party is, as one number: what the fog was last brought up
  // to date from, and most of what the panel was last drawn from.
  std::uint32_t where = mix(2166136261U, now.disk);
  where = mix(where, now.area);
  where = mix(where, now.geo);
  where = mix(where, now.x);
  where = mix(where, now.y);
  where = mix(where, now.facing);
  if (now.numbered) {
    // And the stored square and the turns the script's square is drawn
    // from. Mixed only there, so every other map signs as it always has.
    where = mix(where, now.stored_x);
    where = mix(where, now.stored_y);
    where = mix(where, now.turns);
  }
  if (now.level != 0) {
    // And the level, in an area that keeps one (#652). Mixed only where it
    // is not zero, so every other map signs as it always has.
    where = mix(where, now.level);
  }

  const automap_map_kind kind =
      now.numbered ? automap_map_kind::numbered : automap_map_kind::grid;
  const bool was_settled =
      state.settled() && state.settled_kind() == kind &&
      state.settled_disk() == now.disk && state.settled_area() == now.area &&
      state.settled_geo() == now.geo && state.settled_level() == now.level;
  const std::uint8_t was_x = state.settled_x();
  const std::uint8_t was_y = state.settled_y();
  const bool settled = state.observe(kind, now.disk, now.area, now.geo, now.x,
                                     now.y, placed, now.level);
  if (!settled) {
    // The party's position is not to be believed yet — the program's own
    // arrival script has not placed it: it is still on the square the
    // party left, or still moving. Nothing is revealed and nothing is drawn
    // from it.
    return;
  }

  // The whole picture, as one number. Everything the panel is drawn from
  // is in it: where the party is (which is also everything the fog and
  // the marks can depend on), the two colours the program computed for
  // this area, and which tile sets are loaded — because that last is what
  // the wall colours were histogrammed out of, and a wall set swapped
  // under a fixed map identity has to redraw them.
  //
  // What is deliberately *not* in it is the exploration store's serial.
  // It only ever moves when the party's cell does, which is already here,
  // and having it would mean deciding whether to draw before or after the
  // fog was brought up to date.
  const std::uint16_t banks = tile_bank_generation(F, cpu, ds);
  std::uint32_t drawn = mix(where, now.floor_colour);
  drawn = mix(drawn, now.frame_colour);
  drawn = mix(drawn, banks);
  // And whether the glyphs are there, so a panel first drawn with an empty
  // band gets its label the moment the program installs its font.
  drawn = mix(drawn, cpu.read_word(ds, at(font_pointer_of(F.profile), 2)));
  // And the face the label is lettered in (text_face.h), so a switch
  // re-letters it. Mixed only when there is one, so a panel with no face
  // on signs exactly as it always has.
  const text_face::face face = text_face::drawing(box.seams());
  if (face != text_face::face::program) {
    drawn = mix(drawn, static_cast<std::uint32_t>(face));
  }
  if (drawn == 0) {
    // Zero is this seam's "nothing has been drawn" (automap.h), so it is
    // not allowed to be a real answer.
    drawn = 1;
  }

  // The journal reader is the same cells (M5-E4, #175), and it is modal
  // over the map: while an entry is up the map does not draw, and it
  // comes back when the entry is put away — the reader's give-back says
  // the panel was painted over
  // (`automap_state::note_panel_painted_over()`), and the next arrival
  // here draws it again. **That call is the one thing the two seams say
  // to each other, and it had to be said** (#332): the reader puts the
  // screen back through the program's own routines, and a seam's calls
  // into the program run with no points offered at all, so this seam's
  // clear and roster points never saw a pixel of it. Either seam still
  // works with the other switched off.
  //
  // And it is drawn only under the party's own bar: under anybody else's
  // it stays open and waits (`yield_to_the_program()`).
  const bool shown = state.panel_open() && !state.panel_covered() &&
                     state.at_command_bar() && !box.journal().reader_open();
  const bool want_reveal = where != state.revealed_signature();
  const bool want_appearance =
      shown && !state.appearance_is_for(now.area, now.geo, banks);
  const bool want_draw =
      shown && (drawn != state.drawn_signature() || !state.panel_on_screen());
  if (!want_reveal && !want_appearance && !want_draw) {
    // The common case by a wide margin: the program is polling and
    // nothing about the party or the screen has moved since the last
    // pass. Six bytes and four words of the data segment were read to
    // decide it, and the map itself was not touched.
    return;
  }

  map_grid grid{};
  if (!copy_map(cpu, now, grid)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  map_format::hang_walls(F.places(), now.disk, now.area, grid);

  if (want_appearance) {
    learn_appearance(F, box, ds, now, grid, banks);
  }
  const std::uint32_t was = state.serial();
  if (now.numbered && was_settled) {
    // A step from one square of the script's numbering to the next: the
    // border between them is one the party crossed, whatever the stored
    // grid has there (`automap_door_evidence::walked`).
    for (const unsigned lane : lanes) {
      const map_format::step to = map_format::step_of(lane);
      if (static_cast<int>(was_x) + to.dx == static_cast<int>(now.x) &&
          static_cast<int>(was_y) + to.dy == static_cast<int>(now.y)) {
        state.cross_numbered(
            state.record_for_numbered(now.disk, now.area, now.geo, was_x, was_y,
                                      now.level),
            was_x, was_y,
            state.record_for_numbered(now.disk, now.area, now.geo, now.x, now.y,
                                      now.level),
            lane);
      }
    }
  }
  if (want_reveal) {
    if (now.numbered) {
      // The square the party stands on, drawn from the stored square under
      // it. Only that one: what sight reaches on the stored grid may be
      // across a door the script carries the party through, which is
      // somewhere else in its numbering.
      (void)state.stand_on_numbered(
          state.record_for_numbered(now.disk, now.area, now.geo, now.x, now.y,
                                    now.level),
          now.x, now.y, now.stored_x, now.stored_y, now.turns);
    } else {
      reveal_from(state,
                  state.record_for(automap_map_kind::grid, now.disk, now.area,
                                   now.geo, 0, now.level),
                  grid, now.x, now.y, now.facing);
    }
    state.set_revealed_signature(where);
    if (state.serial() != was) {
      // Something is explored that was not (M5-E2c). The host is told so
      // it can persist beside the save, and the serial is the argument
      // because it is the one number that says *which* version was
      // handed over. Nothing is done with the answer: a host that has
      // attached nothing, or has not been asked to store anything, is
      // the ordinary case and not a failure.
      (void)ctx.call_host(seam_host_service::automap_update, state.serial());
    }
  }
  if (!want_draw) {
    return;
  }

  const automap_record* map =
      now.numbered ? state.find_numbered(now.disk, now.area, now.geo, now.x,
                                         now.y, now.level)
                   : state.find(automap_map_kind::grid, now.disk, now.area,
                                now.geo, 0, now.level);
  if (map == nullptr) {
    return;
  }
  font_table font{};
  const bool have_font = read_font(F, cpu, ds, font);
  // In the face the rest of the screen is lettered in, when a font seam
  // is drawing one: the label is the program's text and has to match it.
  text_face::apply(face, font);
  render(F, state, *map, grid, now, have_font ? &font : nullptr);
  blit(box, state);
  state.set_panel_on_screen(true);
  state.set_drawn_signature(drawn);
  state.set_stranded(false);
  state.set_roster_over_stranded(false);
}

/// The program is about to wait for a key. The claim happens here too,
/// and so does the yield to a script: the program is not between commands
/// here so the panel has nothing to *draw*, but a key it wants may arrive
/// at an unconditional wait that no poll preceded, and a script may be
/// what is doing the waiting.
///
/// **And a key taken here is answered** (#266), which is the one thing
/// this point does that the poll may not: the program has already
/// committed to being handed a key, so a read this seam empties puts it
/// to sleep inside the BIOS where no point of this engine is reached, and
/// the *next* key the player types reaches it unseen.
/// `seam_key_read.h` is the whole of that argument. Every claim is
/// answered and not just Tab's: the roster-cursor keys are taken off the
/// ring by the same call, and a key taken is a key the read is short.
template <const automap_facts& F>
void at_key_read(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(F, cpu, ctx);
  if (ds == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  read_the_bar_once<F>(box, ctx, ds);
  // A read straight after a poll that took the key it was going to read
  // (`polls_before_its_read`): the ring is empty and the program is about
  // to sleep in the BIOS, so it is answered as a claim here is.
  if (F.polls_before_its_read) {
    const bool owed = ctx.scratch(word_poll_took) != 0;
    ctx.set_scratch(word_poll_took, 0);
    if (owed && ring_empty(cpu)) {
      static_cast<void>(
          ctx.inject_keystroke(key_ignored_scan, key_ignored_ascii));
      return;
    }
  }
  automap_state& state = box.automap();
  if (ctx.stopping()) {
    // On its way off (#657): a read with the panel up gives the roster
    // back as a poll does, and no key is claimed.
    (void)give_back_to_stop<F>(box, ctx, ds);
    return;
  }
  if (!state.at_command_bar()) {
    (void)yield_to_the_program(F, box, ctx, ds);
    return;
  }
  const claimable which = claim_key(
      F, cpu, ds, takes_keys(box),
      takes_keys(box) && cursor_keys_are_the_panels(F, cpu, ds, state));
  if (which == claimable::none) {
    return;
  }
  if (which == claimable::panel) {
    (void)toggle_panel(F, box, ctx, ds);
  }
  static_cast<void>(ctx.inject_keystroke(key_ignored_scan, key_ignored_ascii));
}

/// The program is putting a command bar up. Which bar it is says whose
/// screen this is (M5-E2d), and that is the only thing this point does.
///
/// The adventuring screen hands its input routine one of two strings it
/// keeps in its data segment; every other caller — a vendor's yes/no, a
/// script's menu, a shop, the camp bar — hands it a copy built on the
/// stack. So a far pointer into the data segment at one of two known
/// offsets is the party's own command bar, and anything else is not.
template <const automap_facts& F>
void at_command_bar(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(F, cpu, ctx);
  if (ds == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  // The reading itself is shared with the explored overlay (#179), which
  // has the same point for the same reason: one reader, so the two seams
  // cannot come to different conclusions about whose screen this is
  // (`automap_overland.h`).
  F.note_bar(box, ctx, ds);
  note_bar_map<F>(box, ds);
  ctx.set_scratch(word_bar_read, 1);
}

/// A box region is about to be cleared. If it meets the panel's cells,
/// something else is taking the screen there.
void at_clear_region(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t sp = regs[cpu::reg16::sp];

  // At the routine's entry the stack holds its far return address and
  // then its four arguments, each a word whose low byte is the value:
  // bottom, right, top, left, in the order the program's own callers
  // push them.
  constexpr std::uint16_t frame_bottom = 4;
  constexpr std::uint16_t frame_right = 6;
  constexpr std::uint16_t frame_top = 8;
  constexpr std::uint16_t frame_left = 10;

  const auto bottom = cpu.read_byte(ss, at(sp, frame_bottom));
  const auto right = cpu.read_byte(ss, at(sp, frame_right));
  const auto top = cpu.read_byte(ss, at(sp, frame_top));
  const auto left = cpu.read_byte(ss, at(sp, frame_left));
  if (bottom < top || right < left) {
    // Not a rect. Nothing is concluded from it.
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (automap_state::rect_meets_panel(bottom, right, top, left)) {
    automap_state& state = box.automap();
    // Part of a panel that is on the screen is about to go, and the rest
    // of it stays (`automap_state::stranded()`); a clear of the whole of
    // it leaves nothing. Either way the roster is not what is on those
    // cells now.
    if (automap_state::rect_covers_panel(bottom, right, top, left)) {
      state.set_stranded(false);
    } else if (state.panel_on_screen()) {
      state.set_stranded(true);
    }
    state.set_roster_over_stranded(false);
    state.set_panel_covered(true);
  }
}

/// The whole screen is about to be cleared, which certainly includes the
/// panel's cells.
void at_clear_screen(machine& box, seam_context& ctx) {
  (void)ctx;
  automap_state& state = box.automap();
  state.set_stranded(false);
  state.set_roster_over_stranded(false);
  state.set_panel_covered(true);
}

/// The party roster is on the screen again: those cells are the panel's
/// to claim once more, and the program has just painted over whatever was
/// there.
void at_roster_drawn(machine& box, seam_context& ctx) {
  (void)ctx;
  automap_state& state = box.automap();
  // The roster is on cells some of the panel is still beside: if the bar
  // that comes up is not the party's, the give-back is owed.
  if (state.stranded()) {
    state.set_roster_over_stranded(true);
  }
  state.set_panel_covered(false);
}

// ---------------------------------------------------------------------------
// The definition
// ---------------------------------------------------------------------------

/// Pool of Radiance's: all six in the resident image, the profile's.
constexpr std::array<seam_point, 6> pool_of_radiance_automap_points{
    {{.module = resident_image,
      .offset = pool_of_radiance.key_pending_entry,
      .run = &and_say_what_it_holds<pool_of_radiance_automap,
                                    &at_key_pending<pool_of_radiance_automap>>},
     {.module = resident_image,
      .offset = pool_of_radiance.key_read_entry,
      .run = &and_say_what_it_holds<pool_of_radiance_automap,
                                    &at_key_read<pool_of_radiance_automap>>},
     {.module = resident_image,
      .offset = pool_of_radiance.clear_region_entry,
      .run =
          &and_say_what_it_holds<pool_of_radiance_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = pool_of_radiance.clear_screen_entry,
      .run =
          &and_say_what_it_holds<pool_of_radiance_automap, &at_clear_screen>},
     {.module = resident_image,
      .offset = pool_of_radiance.roster_drawn_return,
      .run =
          &and_say_what_it_holds<pool_of_radiance_automap, &at_roster_drawn>},
     {.module = resident_image,
      .offset = pool_of_radiance.command_bar_entry,
      .run =
          &and_say_what_it_holds<pool_of_radiance_automap,
                                 &at_command_bar<pool_of_radiance_automap>>}}};

/// Curse's: the keyboard, the two region clears and the full-screen
/// clear, and the menu-bar thunk in the resident image; the roster
/// drawer's return in its overlay.
constexpr std::array<seam_point, 7> curse_automap_points{
    {{.module = resident_image,
      .offset = curse_of_the_azure_bonds.key_pending_entry,
      .run = &and_say_what_it_holds<curse_automap,
                                    &at_key_pending<curse_automap>>},
     {.module = resident_image,
      .offset = curse_of_the_azure_bonds.key_read_entry,
      .run =
          &and_say_what_it_holds<curse_automap, &at_key_read<curse_automap>>},
     {.module = resident_image,
      .offset = curse_of_the_azure_bonds.clear_region_entry,
      .run = &and_say_what_it_holds<curse_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = curse_text_clear_entry,
      .run = &and_say_what_it_holds<curse_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = curse_of_the_azure_bonds.clear_screen_entry,
      .run = &and_say_what_it_holds<curse_automap, &at_clear_screen>},
     {.module = curse_of_the_azure_bonds.summary_overlay,
      .offset = curse_roster_drawn_return,
      .run = &and_say_what_it_holds<curse_automap, &at_roster_drawn>},
     {.module = resident_image,
      .offset = curse_of_the_azure_bonds.command_bar_entry,
      .run = &and_say_what_it_holds<curse_automap,
                                    &at_command_bar<curse_automap>>}}};

/// Secret of the Silver Blades': Curse's seven, and the roster's one-row
/// redraw's return beside the drawer's in its overlay.
constexpr std::array<seam_point, 8> secret_automap_points{
    {{.module = resident_image,
      .offset = secret_of_the_silver_blades.key_pending_entry,
      .run = &and_say_what_it_holds<secret_automap,
                                    &at_key_pending<secret_automap>>},
     {.module = resident_image,
      .offset = secret_of_the_silver_blades.key_read_entry,
      .run =
          &and_say_what_it_holds<secret_automap, &at_key_read<secret_automap>>},
     {.module = resident_image,
      .offset = secret_of_the_silver_blades.clear_region_entry,
      .run = &and_say_what_it_holds<secret_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = secret_text_clear_entry,
      .run = &and_say_what_it_holds<secret_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = secret_of_the_silver_blades.clear_screen_entry,
      .run = &and_say_what_it_holds<secret_automap, &at_clear_screen>},
     {.module = secret_of_the_silver_blades.summary_overlay,
      .offset = secret_roster_drawn_return,
      .run = &and_say_what_it_holds<secret_automap, &at_roster_drawn>},
     {.module = secret_of_the_silver_blades.summary_overlay,
      .offset = secret_roster_row_return,
      .run = &and_say_what_it_holds<secret_automap, &at_roster_drawn>},
     {.module = resident_image,
      .offset = secret_of_the_silver_blades.command_bar_entry,
      .run = &and_say_what_it_holds<secret_automap,
                                    &at_command_bar<secret_automap>>}}};

/// Pools of Darkness': Secret's eight, at its own addresses, the bar's at
/// the routine rather than its thunk.
constexpr std::array<seam_point, 8> pools_automap_points{
    {{.module = resident_image,
      .offset = pools_of_darkness.key_pending_entry,
      .run = &and_say_what_it_holds<pools_automap,
                                    &at_key_pending<pools_automap>>},
     {.module = resident_image,
      .offset = pools_of_darkness.key_read_entry,
      .run =
          &and_say_what_it_holds<pools_automap, &at_key_read<pools_automap>>},
     {.module = resident_image,
      .offset = pools_of_darkness.clear_region_entry,
      .run = &and_say_what_it_holds<pools_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = pools_text_clear_entry,
      .run = &and_say_what_it_holds<pools_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = pools_of_darkness.clear_screen_entry,
      .run = &and_say_what_it_holds<pools_automap, &at_clear_screen>},
     {.module = pools_of_darkness.summary_overlay,
      .offset = pools_roster_drawn_return,
      .run = &and_say_what_it_holds<pools_automap, &at_roster_drawn>},
     {.module = pools_of_darkness.summary_overlay,
      .offset = pools_roster_row_return,
      .run = &and_say_what_it_holds<pools_automap, &at_roster_drawn>},
     {.module = pools_of_darkness.menu_overlay,
      .offset = pools_bar_entry,
      .run = &and_say_what_it_holds<pools_automap,
                                    &at_command_bar<pools_automap>>}}};

/// Champions of Krynn's: Curse's seven, at its own addresses, the bar's at
/// the routine rather than its thunk.
constexpr std::array<seam_point, 7> champions_automap_points{
    {{.module = resident_image,
      .offset = champions_of_krynn.key_pending_entry,
      .run = &and_say_what_it_holds<champions_automap,
                                    &at_key_pending<champions_automap>>},
     {.module = resident_image,
      .offset = champions_of_krynn.key_read_entry,
      .run = &and_say_what_it_holds<champions_automap,
                                    &at_key_read<champions_automap>>},
     {.module = resident_image,
      .offset = champions_of_krynn.clear_region_entry,
      .run = &and_say_what_it_holds<champions_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = champions_text_clear_entry,
      .run = &and_say_what_it_holds<champions_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = champions_of_krynn.clear_screen_entry,
      .run = &and_say_what_it_holds<champions_automap, &at_clear_screen>},
     {.module = champions_of_krynn.summary_overlay,
      .offset = champions_roster_drawn_return,
      .run = &and_say_what_it_holds<champions_automap, &at_roster_drawn>},
     {.module = champions_of_krynn.menu_overlay,
      .offset = champions_bar_entry,
      .run = &and_say_what_it_holds<champions_automap,
                                    &at_command_bar<champions_automap>>}}};

/// Death Knights of Krynn's: the same eight.
constexpr std::array<seam_point, 8> knights_automap_points{
    {{.module = resident_image,
      .offset = death_knights_of_krynn.key_pending_entry,
      .run = &and_say_what_it_holds<knights_automap,
                                    &at_key_pending<knights_automap>>},
     {.module = resident_image,
      .offset = death_knights_of_krynn.key_read_entry,
      .run = &and_say_what_it_holds<knights_automap,
                                    &at_key_read<knights_automap>>},
     {.module = resident_image,
      .offset = death_knights_of_krynn.clear_region_entry,
      .run = &and_say_what_it_holds<knights_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = knights_text_clear_entry,
      .run = &and_say_what_it_holds<knights_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = death_knights_of_krynn.clear_screen_entry,
      .run = &and_say_what_it_holds<knights_automap, &at_clear_screen>},
     {.module = death_knights_of_krynn.summary_overlay,
      .offset = knights_roster_drawn_return,
      .run = &and_say_what_it_holds<knights_automap, &at_roster_drawn>},
     {.module = death_knights_of_krynn.summary_overlay,
      .offset = knights_roster_row_return,
      .run = &and_say_what_it_holds<knights_automap, &at_roster_drawn>},
     {.module = death_knights_of_krynn.menu_overlay,
      .offset = knights_bar_entry,
      .run = &and_say_what_it_holds<knights_automap,
                                    &at_command_bar<knights_automap>>}}};

/// Gateway to the Savage Frontier's: all of them in overlays.
constexpr std::array<seam_point, 9> gateway_automap_points{
    {{.module = gateway_to_the_savage_frontier.keys_overlay,
      .offset = gateway_to_the_savage_frontier.key_pending_entry,
      .run = &and_say_what_it_holds<gateway_automap,
                                    &at_key_pending<gateway_automap>>},
     {.module = gateway_to_the_savage_frontier.keys_overlay,
      .offset = gateway_bios_key_read,
      .run = &and_say_what_it_holds<gateway_automap,
                                    &at_key_read<gateway_automap>>},
     {.module = gateway_to_the_savage_frontier.frames_overlay,
      .offset = gateway_region_clear,
      .run = &and_say_what_it_holds<gateway_automap, &at_clear_region>},
     {.module = gateway_to_the_savage_frontier.text_overlay,
      .offset = gateway_text_clear,
      .run = &and_say_what_it_holds<gateway_automap, &at_clear_region>},
     {.module = gateway_to_the_savage_frontier.text_overlay,
      .offset = gateway_screen_clear,
      .run = &and_say_what_it_holds<gateway_automap, &at_clear_screen>},
     {.module = gateway_to_the_savage_frontier_modules::pictures,
      .offset = gateway_wide_picture,
      .run = &and_say_what_it_holds<gateway_automap, &at_clear_screen>},
     {.module = gateway_to_the_savage_frontier.summary_overlay,
      .offset = gateway_roster_drawn_return,
      .run = &and_say_what_it_holds<gateway_automap, &at_roster_drawn>},
     {.module = gateway_to_the_savage_frontier.summary_overlay,
      .offset = gateway_roster_row_return,
      .run = &and_say_what_it_holds<gateway_automap, &at_roster_drawn>},
     {.module = gateway_to_the_savage_frontier.menu_overlay,
      .offset = gateway_bar_entry,
      .run = &and_say_what_it_holds<gateway_automap,
                                    &at_command_bar<gateway_automap>>}}};

/// Treasures': one region clear, which sees both of the other programs'.
constexpr std::array<seam_point, 7> treasures_automap_points{
    {{.module = resident_image,
      .offset = treasures_of_the_savage_frontier.key_pending_entry,
      .run = &and_say_what_it_holds<treasures_automap,
                                    &at_key_pending<treasures_automap>>},
     {.module = resident_image,
      .offset = treasures_of_the_savage_frontier.key_read_entry,
      .run = &and_say_what_it_holds<treasures_automap,
                                    &at_key_read<treasures_automap>>},
     {.module = resident_image,
      .offset = treasures_text_clear_entry,
      .run = &and_say_what_it_holds<treasures_automap, &at_clear_region>},
     {.module = resident_image,
      .offset = treasures_of_the_savage_frontier.clear_screen_entry,
      .run = &and_say_what_it_holds<treasures_automap, &at_clear_screen>},
     {.module = treasures_of_the_savage_frontier.summary_overlay,
      .offset = treasures_roster_drawn_return,
      .run = &and_say_what_it_holds<treasures_automap, &at_roster_drawn>},
     {.module = treasures_of_the_savage_frontier.summary_overlay,
      .offset = treasures_roster_row_return,
      .run = &and_say_what_it_holds<treasures_automap, &at_roster_drawn>},
     {.module = treasures_of_the_savage_frontier.menu_overlay,
      .offset = treasures_bar_entry,
      .run = &and_say_what_it_holds<treasures_automap,
                                    &at_command_bar<treasures_automap>>}}};

/// The points on every program but the baseline, whose points are the
/// definition's own (seam.h, schema 9).
constexpr std::array<seam_program_points, 9> automap_programs{
    {{.fingerprint = curse_of_the_azure_bonds.fingerprint,
      .points = curse_automap_points},
     {.fingerprint = secret_of_the_silver_blades.fingerprint,
      .points = secret_automap_points},
     {.fingerprint = pools_of_darkness.fingerprint,
      .points = pools_automap_points},
     {.fingerprint = champions_of_krynn.fingerprint,
      .points = champions_automap_points},
     {.fingerprint = death_knights_of_krynn.fingerprint,
      .points = knights_automap_points},
     {.fingerprint = gateway_to_the_savage_frontier.fingerprint,
      .points = gateway_automap_points},
     {.fingerprint = treasures_of_the_savage_frontier.fingerprint,
      .points = treasures_automap_points},
     {.fingerprint = dark_queen::fingerprint,
      .points = dark_queen::automap_points},
     {.fingerprint = tithe::fingerprint, .points = tithe::automap_points}}};

constexpr seam_definition automap_definition{
    .id = "automap",
    .about =
        "a map of where the party has been, on Tab, in the game's own "
        "screen",
    .fingerprints = automap_binaries,
    .points = pool_of_radiance_automap_points,
    .programs = automap_programs,
    .trigger = false,
    .gate = document_kind::none,
    .schema = seam_schema_version};

}  // namespace

const seam_definition& automap_seam() noexcept { return automap_definition; }

}  // namespace amberfolio::machine
