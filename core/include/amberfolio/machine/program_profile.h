// SPDX-License-Identifier: AGPL-3.0-only
//
// The program profile: one table per program image of the facts that more
// than one seam, or a seam and a reader, act on (PLAN.md §7, M9; #552).
//
// A fact about a program is an address, an offset, a size or a value the
// program gives a byte (CONTRIBUTING.md). Most of them belong to the one
// seam that acts on them, and stay in that seam's own table. The ones
// here are the ones that would otherwise be written down in several
// files: the game mode byte, the party's records, the bar highlight, the
// routines a seam watches or calls, the overlay modules and the words the
// program keeps their load segments in. Each is stated once, here, for
// each program that has it, and every file reads it from here.
//
// **A profile is about one program image**, named by its SHA-256 the way
// a seam's fingerprints are (seam.h). A seam is available on the programs
// whose facts it has, which is PLAN.md §5's per-binary rule: a file that
// acts on these facts names the profiles it was checked against, and its
// `fingerprints` are theirs. A program without a profile has no seam, but
// for the one that is another engine and has facts of its own shape
// (core/src/machine/dark_queen.h).
//
// **Which programs have a profile** is `program_profiles()`: the baseline
// edition (edition.h) in full, and each other in the part its seams and
// reads use. Another program is another
// instance of this struct, filled in from its own image, with every fact
// checked twice and confirmed by a driven run; nothing here is ever
// assumed to carry over.
//
// The members are named for what the program does with a fact, not for
// where it is, so that a second program's profile answers the same
// question with its own address. The doc comment on each says what the
// fact means; where it was found and how it was checked is in
// `docs/seams.md` §10 and the file that first needed it.
//
// All of it addresses and offsets. Not one byte of a program is
// reproduced here.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/overlay.h"
#include "amberfolio/sha256.h"

namespace amberfolio::machine {

struct program_profile {
  /// For a person reading a listing: the game, nominatively (TRADEMARK.md).
  std::string_view name;

  /// The SHA-256 of the program image every fact below is about, as 64
  /// lowercase hex characters.
  std::string_view fingerprint;

  // --- The image -----------------------------------------------------------

  /// Where the data segment begins, as paragraphs from the image base.
  /// Every `data_` offset below is in that segment, which is the one DS
  /// addresses throughout the program. A seam reads DS at its points and
  /// checks it against this rather than trusting it: the two-route rule,
  /// applied to the one fact every other is relative to.
  std::uint16_t dgroup_paragraphs;

  /// The data segment's start as a byte offset from the image base.
  [[nodiscard]] constexpr std::uint32_t dgroup_offset() const noexcept {
    return std::uint32_t{dgroup_paragraphs} << 4U;
  }

  /// The paragraph the roster drawer and the screen composer were linked
  /// at. **A paragraph and an offset, not a flat image offset**: both
  /// reach their own literals as `CS:<constant>` and their siblings as
  /// `push cs` plus a near call, so they work only when CS is the segment
  /// they were linked at. Called as a flat offset from the image base, the
  /// same bytes run and read their literals out of the wrong memory
  /// (docs/seams.md §8.4).
  std::uint16_t screen_paragraph;
  /// The roster drawer, in that paragraph: far, one argument (a far
  /// pointer to the current party member, segment first), and it cleans
  /// its own four bytes. All it does with the pointer is decide which row
  /// is drawn white; the list itself it walks from the party's head.
  std::uint16_t roster_draw_offset;
  /// The screen composer, in that paragraph: the routine the program calls
  /// on the way out of every full-screen view. It draws the scaffold (the
  /// outer frame, the bottom panel, the viewport box and its inset) and
  /// then, for whichever mode the program is in, the view, the party
  /// roster and the status line. It takes nothing and cleans nothing.
  std::uint16_t screen_composer_offset;

  // --- Resident routines, as offsets from the image base -------------------

  /// The keyboard: "is a key waiting" (the program's poll, which is where
  /// it is between commands) and the blocking read (`seam_key_read.h`).
  std::uint16_t key_pending_entry;
  std::uint16_t key_read_entry;

  /// The region clear and the whole-screen clear.
  std::uint16_t clear_region_entry;
  std::uint16_t clear_screen_entry;

  /// The framed box, and the string drawer: the two routines a seam's
  /// own box is made of (#188, `docs/seams.md` §3).
  std::uint16_t draw_frame_entry;
  std::uint16_t draw_string_entry;

  /// The resident thunk of the program's **one** menu-bar input routine
  /// (M5-E2d): every bar the game puts on the screen and every key it
  /// reads through one goes past here, with the bar itself as an argument.
  /// A far jump into the overlay that holds the routine, so at its entry
  /// the stack is still the caller's frame. The adventuring screen's own
  /// bar is a pointer into the data segment and everybody else's is a
  /// string built on the stack, which is how a seam knows whose screen it
  /// is on.
  std::uint16_t command_bar_entry;

  /// The far return of the roster drawer: its `retf`, not its entry. The
  /// drawer clears each of its own rows through the box-region clear, so
  /// at its entry the roster is about to go; at the return the list is on
  /// the screen and every clear it made is behind it.
  std::uint16_t roster_drawn_return;

  // --- The overlays ----------------------------------------------------------
  //
  // A module is the read that loads it (file, offset, length, digest) and
  // the word in the resident image the overlay manager keeps its load
  // segment in (overlay.h, `seam_module::load_segment_at`, #131). The
  // read's facts say *which* module it is, and are what a person checks
  // against the overlay file's own table; the word says *where it is now*,
  // which the read cannot, because the manager moves a module inside its
  // arena without going near DOS.
  //
  // **How a word is found and checked.** The word sits inside the
  // manager's own record for the module, which begins sixteen bytes
  // earlier and carries, in order, the module's file offset and length.
  // Search the resident image for the record with the module's two
  // numbers, one match, and take the word sixteen bytes past its start.
  // The search returns every word below that a driven run has confirmed,
  // which is its second route.

  /// The title screens'.
  seam_module titles_overlay;
  /// The event-script interpreter's.
  seam_module interpreter_overlay;
  /// Tactical combat's: the round loop and the end check.
  seam_module combat_overlay;
  /// A fight's aim: the target bar and the manual aim.
  seam_module aim_overlay;
  /// The adventuring screen's loop and its two command bars.
  seam_module adventure_overlay;
  /// The camp screen and the rest command.
  seam_module camp_overlay;
  /// The main menu's loop and the party roster's.
  seam_module roster_overlay;
  /// The saved-game slots and the roster's character list.
  seam_module slots_overlay;
  /// The character view and its sheet.
  seam_module view_overlay;
  /// The menu-bar routine and the pick-list routine.
  seam_module menu_overlay;
  /// The party summary: the roster drawer, the hit points' draw and the
  /// party-member picker. The resident image on a program that keeps
  /// them there.
  seam_module summary_overlay;

  /// The routines most programs link into the resident image, on the one
  /// that overlays them too (Gateway to the Savage Frontier): the string
  /// drawer, the screen clear and the glyph blitter; the frames and the
  /// region clear; and the program's own reading of the keyboard. The
  /// resident image on every other program.
  seam_module text_overlay{};
  seam_module frames_overlay{};
  seam_module keys_overlay{};
  /// **Those routines' entries above are then their stub entries'**, still
  /// as offsets from the image base, and these are the paragraphs of the
  /// two stubs: a call goes through the stub with CS on it, which is how the
  /// overlay manager knows the module (`program_call.h`). Zero on a program
  /// whose routines are resident.
  std::uint16_t text_paragraph{0};
  std::uint16_t frames_paragraph{0};

  /// The load-segment words of modules no seam has a point in, which a
  /// seam names only as the module a call came from (`seam_menu_bar.h`).
  std::uint16_t temple_load_segment_at;
  std::uint16_t post_combat_load_segment_at;
  std::uint16_t shop_load_segment_at;
  std::uint16_t script_runner_load_segment_at;
  std::uint16_t rest_load_segment_at;
  std::uint16_t appraise_load_segment_at;
  std::uint16_t death_load_segment_at;

  // --- In the menu overlay ---------------------------------------------------

  /// In the menu-bar routine: the call into the key-read routine, reached
  /// only when the key-pending routine has said a key is waiting.
  std::uint16_t menu_key_read_call;
  /// Below the routine's BP: the bar it was handed, copied as a Pascal
  /// string whose characters are numbered from one, and that copy's bound.
  std::uint16_t menu_local_bar;
  std::uint8_t menu_bar_capacity;
  /// In the pick-list routine: the instruction after its call into the
  /// menu-bar routine.
  std::uint16_t pick_list_bar_return;
  /// The colour `modern-controls` draws a selection's block in: every lit
  /// word, list row, selected member and cursor row, its own and a seam's
  /// (#453, #483). Yellow on the baseline, whose own highlight is letters in
  /// the bar's bright, the colour of every key letter; on a program that
  /// draws its highlight as a block itself, that block's colour, white
  /// (#555).
  std::uint8_t selection_colour;

  // --- In the adventure overlay ----------------------------------------------

  /// The loop's two calls into the menu-bar routine, with the overhead
  /// view's bar and with the 3D view's: each call, and the instruction
  /// after it, which stores what the routine answered. A point there runs
  /// before that store, so the letter is still in AL.
  std::uint16_t area_bar_call;
  std::uint16_t area_bar_return;
  std::uint16_t view_bar_call;
  std::uint16_t view_bar_return;
  /// On a program whose loop has a move mode of its own, with a bar of its
  /// own (`MOVE` on the party's bar): the instruction after the loop's call
  /// into the menu-bar routine with that bar. Zero on a program with none.
  std::uint16_t move_bar_return;

  // --- The data segment ------------------------------------------------------

  /// The game mode byte, and the values a seam or a reader tells apart:
  /// the camp screen, the travel view (the wilderness, and an area drawn
  /// flat), the adventuring screen, and tactical combat.
  std::uint16_t data_game_mode;
  std::uint8_t mode_camp;
  std::uint8_t mode_travel;
  std::uint8_t mode_adventure;
  std::uint8_t mode_combat;

  /// Which view is up: the sixteen-by-sixteen interior grid, or one of the
  /// wilderness areas, which are numbered from the first to the last.
  std::uint16_t data_view_kind;
  std::uint8_t view_kind_grid;
  std::uint8_t view_kind_first_overland;
  std::uint8_t view_kind_last_overland;

  /// Non-zero while the program is running a scripted move between areas;
  /// the position is not to be believed while it is.
  std::uint16_t data_in_transition;

  /// The disk the area's files come from, and the area's own id.
  std::uint16_t data_disk_number;
  std::uint16_t data_area_id;

  /// The party's square and facing everywhere but the overland; facing 0
  /// is north, 2 east, 4 south and 6 west.
  std::uint16_t data_party_x;
  std::uint16_t data_party_y;
  std::uint16_t data_party_facing;

  /// The wall-set descriptor: which WALLDEF block each of the three slots
  /// holds, a word per slot at a stride of four from here, slot 1 at `+4`
  /// (`automap_faces.h`).
  std::uint16_t data_wall_set;

  /// The loaded map: a far pointer, offset then segment. A zero segment is
  /// "no map", which is the state every screen that is not the adventure
  /// screen leaves it in.
  std::uint16_t data_map_pointer;

  /// The current area record, as a far pointer; inside it, the party's
  /// overland column and row (words), the loaded geometry block (the
  /// third byte of a map's identity), and the word that says the program
  /// draws the wilderness in 3D instead.
  std::uint16_t data_area_record;
  /// Whether the record's fields are bytes rather than words, so that the
  /// one after a field is another fact and not its high half.
  bool area_fields_are_bytes{false};
  std::uint16_t area_overland_column;
  std::uint16_t area_overland_row;
  std::uint16_t area_geometry_block;
  std::uint16_t area_shown_in_3d;

  /// The square the status line prints, on a program whose area scripts
  /// may number the squares themselves (#609): three words of the area
  /// record, the column, the row, and the quarter turns from the stored
  /// grid to the script's numbering, with `0xFF` in the column where the
  /// line prints the party's stored square. The line's routine (Secret of
  /// the Silver Blades' overlay 27 `+0x316A`) prints the facing byte plus
  /// twice the turns while `area_shown_in_3d` is non-zero. Zero on a
  /// program whose line always prints the stored square; a program may have
  /// the turns alone (Champions of Krynn).
  std::uint16_t area_shown_column;
  std::uint16_t area_shown_row;
  std::uint16_t area_shown_turn;

  /// The level a wheel lift chose, on a program where one area's script
  /// runs several levels on one grid and numbers each from the same square
  /// (#652): a word of the area record, which the lift's script sets before
  /// it moves the party and a trapdoor's sets as it drops it. Which areas
  /// keep a level is the automap's place tables' (`automap_faces.h`). Zero
  /// on a program with no such area.
  std::uint16_t area_level;

  /// The adventuring screen's own two command bars, as Pascal strings the
  /// program keeps: the overhead view's and the 3D view's. Every other
  /// bar in the game is a copy built on the stack (M5-E2d).
  std::uint16_t data_area_bar;
  std::uint16_t data_view_bar;

  /// The selected party member, and the party's head: far pointers,
  /// offset then segment.
  std::uint16_t data_current_member;
  std::uint16_t data_roster_head;

  /// The menu bar's highlight: **one byte that every bar in the program
  /// shares** (M5-E1g, #304). The menu-bar routine reads it on entry as a
  /// one-based group index and resets it to the first group when it names
  /// a group the bar it was handed does not have; the two cursor keys step
  /// it, with a wrap at either end; and choosing a command sets it to that
  /// command's group. A group is one command letter (the routine's class
  /// is `0-9A-Z`, upper case only, #221) and the characters after it up to
  /// the next, which is why one capital per word makes one group per word.
  std::uint16_t data_bar_highlight;

  /// The program's one-byte pushback slot for an extended key's second
  /// half. While it is armed the head of the BIOS ring is not the key
  /// about to be read.
  std::uint16_t data_key_pushback;

  /// **A program that takes a key off the BIOS ring when it asks whether
  /// one is waiting** (Gateway to the Savage Frontier) keeps it here until it
  /// is read: how many characters of it are left, a byte, and two bytes read
  /// from the last to the first. A plain key is one character with `0xFF`
  /// after it; an extended one is its scan code with a zero after it, two
  /// characters. Zero on a program that leaves the key on the ring, whose
  /// pushback slot is the member above.
  std::uint16_t data_keys_held{0};
  std::uint16_t data_held_key{0};

  /// The far pointer to the 8x8 font the program draws every menu and
  /// message with. Both words zero is "the font has not been loaded yet".
  std::uint16_t data_font_pointer;

  /// The overland terrain table's per-view-kind column bias, a byte table.
  std::uint16_t data_view_column_bias;

  /// The sound driver's busy word: set, the driver hooks the timer for
  /// each sound and unhooks it after its wait (`seam_timer_fix.cpp`).
  std::uint16_t data_sound_busy;

  // --- A character record ----------------------------------------------------

  /// Offsets into a record: the next record's far pointer, the wound
  /// status, the held byte (whether the record is in its side's body
  /// count, and what the program's own screens gate acting on), the
  /// combat side (signed, 0 the party's), and the current hit points, a
  /// byte.
  std::uint16_t record_next;
  std::uint16_t record_status;
  std::uint16_t record_held;
  std::uint16_t record_side;
  std::uint16_t record_hit_points;

  // --- Lettering that is pictures --------------------------------------------

  /// On a program whose lettering is a picture a character, drawn over a
  /// picture of its paper, the far pointers to the two (`glyph_pictures.h`
  /// has their shape); zero on every other, whose font is
  /// `data_font_pointer`'s.
  std::uint16_t data_glyph_images{0};
  std::uint16_t data_paper_image{0};
};

/// Pool of Radiance's overlay modules, which its profile below names.
namespace pool_of_radiance_modules {

/// Overlay 1.
inline constexpr seam_module titles{
    .file = "GAME.OVR",
    .file_offset = 212,
    .length = 2062,
    .digest =
        "b6ca55979d60ca53a0e0063c4929a61ca8c5f21843f77fd390598ee29fc4967a",
    .load_segment_at = 0x1A0};

/// Overlay 3.
inline constexpr seam_module interpreter{
    .file = "GAME.OVR",
    .file_offset = 3398,
    .length = 13581,
    .digest =
        "56c6135af78c125823c0d8066fcfeefc7cfd1121d752ca398fed5c37fa17182a",
    .load_segment_at = 0x200};

/// Overlay 8.
inline constexpr seam_module combat{
    .file = "GAME.OVR",
    .file_offset = 38919,
    .length = 4735,
    .digest =
        "5d07a6b3fedb56509214f24bdbdbc3b8625ddf6b2ce4d6274e6e89b26c563930",
    .load_segment_at = 0x360};

/// Overlay 13.
inline constexpr seam_module aim{
    .file = "GAME.OVR",
    .file_offset = 75771,
    .length = 15474,
    .digest =
        "19eb3541795a718bf02cc1db08ef2802c286b620c440269f36793e0829464578",
    .load_segment_at = 0x690};

/// Overlay 14.
inline constexpr seam_module adventure{
    .file = "GAME.OVR",
    .file_offset = 91851,
    .length = 4268,
    .digest =
        "ce2018e8e9d51d422d12e2a8e60837322af70639bcbca2b9fe34ccfd333e2d3a",
    .load_segment_at = 0x730};

/// Overlay 15.
inline constexpr seam_module camp{
    .file = "GAME.OVR",
    .file_offset = 96305,
    .length = 8158,
    .digest =
        "9b9153998d07b8e16d2466d95670cdd683e4dc587281e162d05d15c3458d362b",
    .load_segment_at = 0x760};

/// Overlay 16.
inline constexpr seam_module roster{
    .file = "GAME.OVR",
    .file_offset = 104831,
    .length = 17497,
    .digest =
        "232c6aa60fda1a475d7933aabc97b598fba93d8e4af4026e3551bb0ef06045a0",
    .load_segment_at = 0x790};

/// Overlay 17.
inline constexpr seam_module slots{
    .file = "GAME.OVR",
    .file_offset = 122854,
    .length = 9189,
    .digest =
        "30da2d2a28149942431395bf59511b55a9eab4d8f728bff625c5a22d81638882",
    .load_segment_at = 0x7D0};

/// Overlay 19.
inline constexpr seam_module view{
    .file = "GAME.OVR",
    .file_offset = 135226,
    .length = 11026,
    .digest =
        "3011cde3c5b83ac154a7c9f735c4c95d5449154cf250a655992c1fcbb04911e1",
    .load_segment_at = 0x860};

/// Overlay 25.
inline constexpr seam_module menu{
    .file = "GAME.OVR",
    .file_offset = 182479,
    .length = 4682,
    .digest =
        "175454bc2f527dd6757c89eaa50a6cdd27a9cf5d3aaa197b33a140f5b09a3901",
    .load_segment_at = 0x3C60};

}  // namespace pool_of_radiance_modules

/// The baseline edition (edition.h): the program image every fact in this
/// build's seam tables was gathered on.
///
/// Second routes, where `docs/seams.md` §10 does not carry them: the two
/// keyboard entries by a driven run's own stop line, which names the far
/// address of the instruction after the read's INT 16h; the box-region
/// clear by two seams that found it independently, with the frame border
/// beside it at `0x3F10` putting the segment where both agree; the party's
/// square and facing by `docs/playable.md`'s watch list; the bar highlight
/// by watching the byte through a driven camp; and the load-segment words
/// by the search above, which returns the combat overlay's `0x360` that a
/// driven fight confirmed and the camp's `0x760` that a driven camp did.
inline constexpr program_profile pool_of_radiance{
    .name = "Pool of Radiance",
    .fingerprint =
        "d825df2b174675c9088ba1489488bdeebe66ad2a22943f17d3a198e60b6a07bd",

    .dgroup_paragraphs = 0xC7C,
    .screen_paragraph = 0x0BA,
    .roster_draw_offset = 0x0767,
    .screen_composer_offset = 0x27D9,

    .key_pending_entry = 0xA6FD,
    .key_read_entry = 0xA70F,
    .clear_region_entry = 0x4047,
    .clear_screen_entry = 0x7D3B,
    .draw_frame_entry = 0x41F8,
    .draw_string_entry = 0x76B6,
    .command_bar_entry = 0x3C7A,
    .roster_drawn_return = 0x148A,

    .titles_overlay = pool_of_radiance_modules::titles,
    .interpreter_overlay = pool_of_radiance_modules::interpreter,
    .combat_overlay = pool_of_radiance_modules::combat,
    .aim_overlay = pool_of_radiance_modules::aim,
    .adventure_overlay = pool_of_radiance_modules::adventure,
    .camp_overlay = pool_of_radiance_modules::camp,
    .roster_overlay = pool_of_radiance_modules::roster,
    .slots_overlay = pool_of_radiance_modules::slots,
    .view_overlay = pool_of_radiance_modules::view,
    .menu_overlay = pool_of_radiance_modules::menu,
    .summary_overlay = resident_image,

    .temple_load_segment_at = 0x230,         // overlay 4
    .post_combat_load_segment_at = 0x260,    // overlay 5
    .shop_load_segment_at = 0x290,           // overlay 6
    .script_runner_load_segment_at = 0x2C0,  // overlay 7
    .rest_load_segment_at = 0x8D0,           // overlay 20
    .appraise_load_segment_at = 0x900,       // overlay 21
    .death_load_segment_at = 0x3E10,         // overlay 31

    .menu_key_read_call = 0x0572,
    .menu_local_bar = 0x53,
    .menu_bar_capacity = 40,
    .pick_list_bar_return = 0x0FE0,
    .selection_colour = 0x0E,

    .area_bar_call = 0x09D0,
    .area_bar_return = 0x09D5,
    .view_bar_call = 0x0C40,
    .view_bar_return = 0x0C45,
    .move_bar_return = {},

    .data_game_mode = 0x49F3,
    .mode_camp = 2,
    .mode_travel = 3,
    .mode_adventure = 4,
    .mode_combat = 5,

    .data_view_kind = 0x49FA,
    .view_kind_grid = 1,
    .view_kind_first_overland = 2,
    .view_kind_last_overland = 4,

    .data_in_transition = 0x442F,
    .data_disk_number = 0x5376,
    .data_area_id = 0x84DC,

    .data_party_x = 0x6AAD,
    .data_party_y = 0x6AAE,
    .data_party_facing = 0x6AAF,
    .data_wall_set = 0x6AAE,
    .data_map_pointer = 0x6A5C,

    .data_area_record = 0x49D2,
    .area_overland_column = 0x186,
    .area_overland_row = 0x188,
    .area_geometry_block = 0x18A,
    .area_shown_in_3d = 0x1CC,
    .area_shown_column = {},
    .area_shown_row = {},
    .area_shown_turn = {},
    .area_level = {},

    .data_area_bar = 0x04B6,
    .data_view_bar = 0x04DF,

    .data_current_member = 0x5D92,
    .data_roster_head = 0x5D96,
    .data_bar_highlight = 0x6B2B,
    .data_key_pushback = 0x8501,
    .data_font_pointer = 0x5E20,
    .data_view_column_bias = 0x3C76,
    .data_sound_busy = 0x5374,

    .record_next = 0x104,
    .record_status = 0x10C,
    .record_held = 0x10D,
    .record_side = 0x10E,
    .record_hit_points = 0x11B,
};

/// Curse of the Azure Bonds' overlay modules, which its profile below
/// names. Numbered, like Pool of Radiance's, by their place in the
/// program's own stub table.
namespace curse_of_the_azure_bonds_modules {

/// Overlay 2: the title screens (`seam_fanfare.cpp`). The stub's record is
/// at image `0x0390`.
inline constexpr seam_module titles{
    .file = "GAME.OVR",
    .file_offset = 218,
    .length = 1911,
    .digest =
        "57cbe5d27ae928ee6d9939b59169546c454ffd75d5c2a34c82a0d36e0e0ac32a",
    .load_segment_at = 0x3A0};

/// Overlay 3: the event-script interpreter, which carries a script's own
/// protection command (`seam_code_wheel.cpp`). The stub's record is at
/// image `0x03C0`.
inline constexpr seam_module interpreter{
    .file = "GAME.OVR",
    .file_offset = 2313,
    .length = 14858,
    .digest =
        "323a088764862961e792f70af6091e8d72dddd748c0f46a78a9469000a80888c",
    .load_segment_at = 0x3D0};

/// Overlay 9: tactical combat's round loop and its end check. The stub's
/// record is at image `0x0570`: the module's file offset and length, and
/// the load-segment word sixteen bytes in.
inline constexpr seam_module combat{
    .file = "GAME.OVR",
    .file_offset = 42328,
    .length = 4995,
    .digest =
        "312497d5638d2a35c91d4b0878ff00b73e5b9220249e866378b83e4125e55110",
    .load_segment_at = 0x580};

/// Overlay 14: a fight's aim, the target bar and the manual aim. The
/// stub's record is at image `0x08D0`.
inline constexpr seam_module aim{
    .file = "GAME.OVR",
    .file_offset = 78696,
    .length = 18872,
    .digest =
        "0b4a75f00ede803ba4c79d199b57fe26cbc8fa7f5c50c956a367203387cce874",
    .load_segment_at = 0x8E0};

/// Overlay 15: the adventuring screen's loop and its command bar. The
/// stub's record is at image `0x0990`.
inline constexpr seam_module adventure{
    .file = "GAME.OVR",
    .file_offset = 98348,
    .length = 3724,
    .digest =
        "680af9ef042b5c0080bbee04a98ae7ff92572b36f3fa0083654e9bbfcb52d22f",
    .load_segment_at = 0x9A0};

/// Overlay 16: the camp screen. The stub's record is at image `0x09D0`.
inline constexpr seam_module camp{
    .file = "GAME.OVR",
    .file_offset = 102254,
    .length = 9749,
    .digest =
        "8dfb1afafc265996e3978a03582804dac10cdbae075f2b1300c6e3ba6af8ef79",
    .load_segment_at = 0x9E0};

/// Overlay 17: the saved-game slots and the roster's character list. The
/// stub's record is at image `0x0A10`.
inline constexpr seam_module slots{
    .file = "GAME.OVR",
    .file_offset = 112433,
    .length = 17552,
    .digest =
        "4b261fffad834f3e75c1512f81f7ed197b8bcb44d23d22bc60395697bd120704",
    .load_segment_at = 0xA20};

/// Overlay 18: the main menu's loop and the character editor. The stub's
/// record is at image `0x0A70`.
inline constexpr seam_module roster{
    .file = "GAME.OVR",
    .file_offset = 131047,
    .length = 22202,
    .digest =
        "5cc199bf1e98c46dec6df1423f6037650de72e5334f1dedac4dae38c8d6a6373",
    .load_segment_at = 0xA80};

/// Overlay 20: the character view and its sheet. The stub's record is at
/// image `0x0AF0`.
inline constexpr seam_module view{
    .file = "GAME.OVR",
    .file_offset = 159837,
    .length = 14697,
    .digest =
        "b1c2646b030ba73eb1752fcc2b8d00635ac437f24048d447b63fc10f49b6d739",
    .load_segment_at = 0xB00};

/// Overlay 25: the party summary, the roster drawer, the hit points' draw
/// and the party-member picker among others. The stub's record is at image
/// `0x0ED0`, and its entries follow it in paragraph `0xED`: the roster
/// drawer's is the third, at offset `0x2A`.
inline constexpr seam_module summary{
    .file = "GAME.OVR",
    .file_offset = 226981,
    .length = 13331,
    .digest =
        "58601d3692c12e68081787f36ae1fccb5d24eb8488da8ce588a4318e03d2a6a6",
    .load_segment_at = 0xEE0};

/// Overlay 27: the menu-bar routine, the pick-list routine and the Yes/No
/// prompt. The stub's record is at image `0x1040`.
inline constexpr seam_module menu{
    .file = "GAME.OVR",
    .file_offset = 245901,
    .length = 4957,
    .digest =
        "2447cf5dd78b6ff16bf9ad6aecef8504dc934d2a39624d0e6350333842351d57",
    .load_segment_at = 0x1050};

}  // namespace curse_of_the_azure_bonds_modules

/// Curse of the Azure Bonds, the program Steam and GOG sell (v1.3;
/// edition.h), **in part** (#554, #555). Only the members the seams and
/// reads ported to it use are filled in, each checked against the
/// program's own image and by a driven run (`docs/seams.md` §10,
/// `docs/hosts.md` §13). Every other member is zero, which is not a fact
/// about this program but the absence of one, and nothing available on
/// this program reads it.
///
/// **No view kind.** The program has one view in the adventuring mode,
/// the grid, and its mode 3 is the overland journey, a list of places
/// rather than a map walked square by square, so `data_view_kind` is zero
/// and a read takes the grid as given. The scene reads that mode as a
/// journey, with the place the party is at (`scene.cpp`, #586).
///
/// **One adventuring bar.** The overhead view is toggled inside the same
/// loop as the 3D view and keeps its bar, so the 3D view's bar, its call
/// and the call's return are filled and the overhead view's are zero
/// (M5-E2d, `seam_automap.cpp`, `seam_journal.cpp`).
///
/// **The roster drawer is overlaid** (`summary_overlay`), so the paragraph
/// and offset it is called at are its stub entry's in the resident image,
/// the overlay manager's to resolve; the drawer's own return is in the
/// module and not a resident offset.
///
/// **The screen composer is overlaid** with the roster drawer (overlay 25,
/// the stub's record at image `0x0ED0`), so `screen_paragraph` is that
/// stub's paragraph and the composer's offset is its stub entry there,
/// the way the automap calls the roster drawer (docs/seams.md §8.4,
/// #526). **No frame drawer takes a box and a title**, so
/// `draw_frame_entry` is zero; the program has one fixed outer frame
/// (`seam_journal.cpp`). Its **string drawer** takes the profile's
/// column, row and colour and then a background colour, a word pushed
/// between the colour and the string, which Pool of Radiance's does not.
///
/// The record is the 422-byte one the program also saves, so its offsets
/// are the save file's: the same fields as Pool of Radiance's in the
/// same order, further in.
inline constexpr program_profile curse_of_the_azure_bonds{
    .name = "Curse of the Azure Bonds",
    .fingerprint =
        "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd",
    .dgroup_paragraphs = 0xABE,
    .screen_paragraph = 0x00ED,
    .roster_draw_offset = 0x002A,
    .screen_composer_offset = 0x00CF,
    .key_pending_entry = 0x86EB,
    .key_read_entry = 0x86FD,
    .clear_region_entry = 0x17FD,
    .clear_screen_entry = 0x56E2,
    .draw_frame_entry = {},
    .draw_string_entry = 0x5029,
    .command_bar_entry = 0x106A,
    .roster_drawn_return = {},
    .titles_overlay = curse_of_the_azure_bonds_modules::titles,
    .interpreter_overlay = curse_of_the_azure_bonds_modules::interpreter,
    .combat_overlay = curse_of_the_azure_bonds_modules::combat,
    .aim_overlay = curse_of_the_azure_bonds_modules::aim,
    .adventure_overlay = curse_of_the_azure_bonds_modules::adventure,
    .camp_overlay = curse_of_the_azure_bonds_modules::camp,
    .roster_overlay = curse_of_the_azure_bonds_modules::roster,
    .slots_overlay = curse_of_the_azure_bonds_modules::slots,
    .view_overlay = curse_of_the_azure_bonds_modules::view,
    .menu_overlay = curse_of_the_azure_bonds_modules::menu,
    .summary_overlay = curse_of_the_azure_bonds_modules::summary,
    .temple_load_segment_at = 0x430,         // overlay 5
    .post_combat_load_segment_at = 0x460,    // overlay 6
    .shop_load_segment_at = 0x490,           // overlay 7
    .script_runner_load_segment_at = 0x4D0,  // overlay 8
    .rest_load_segment_at = {},
    .appraise_load_segment_at = {},
    .death_load_segment_at = 0x1220,  // overlay 33
    .menu_key_read_call = 0x05F1,
    .menu_local_bar = 0x53,
    .menu_bar_capacity = 40,
    .pick_list_bar_return = 0x10F3,
    .selection_colour = 0x0F,
    .area_bar_call = {},
    .area_bar_return = {},
    .view_bar_call = 0x0927,
    .view_bar_return = 0x092C,
    .move_bar_return = {},
    .data_game_mode = 0x4FD3,
    .mode_camp = 2,
    .mode_travel = 3,
    .mode_adventure = 4,
    .mode_combat = 5,
    .data_view_kind = {},
    .view_kind_grid = {},
    .view_kind_first_overland = {},
    .view_kind_last_overland = {},
    .data_in_transition = 0x47F9,
    .data_disk_number = 0x5C08,
    .data_area_id = 0x8B78,
    .data_party_x = 0x7229,
    .data_party_y = 0x722A,
    .data_party_facing = 0x722B,
    .data_wall_set = 0x722A,
    .data_map_pointer = 0x7220,
    .data_area_record = 0x4FB2,
    .area_overland_column = 0x186,
    .area_overland_row = 0x188,
    .area_geometry_block = 0x18A,
    .area_shown_in_3d = 0x1CC,
    .area_shown_column = {},
    .area_shown_row = {},
    .area_shown_turn = {},
    .area_level = {},
    .data_area_bar = {},
    .data_view_bar = 0x03D8,
    .data_current_member = 0x6520,
    .data_roster_head = 0x6524,
    .data_bar_highlight = 0x72AE,
    .data_key_pushback = 0x8CBF,
    .data_font_pointer = 0x65AE,
    .data_view_column_bias = {},
    .data_sound_busy = {},
    .record_next = 0x189,
    .record_status = 0x195,
    .record_held = 0x196,
    .record_side = 0x197,
    .record_hit_points = 0x1A4,
};

/// Secret of the Silver Blades' overlay modules, which its profile below
/// names. Numbered, like the other two programs', by their place in the
/// program's own stub table, which has thirty-seven records.
///
/// **A later overlay manager, the same record.** The overlay file begins
/// `TPOV` where the first two programs' begins `FBOV`, and its modules
/// follow that word with no length between. The record a stub begins with
/// is unchanged: the module's file offset and length four bytes in, and
/// the load-segment word sixteen bytes in, zero while the module is out.
/// A driven run confirmed the word for every one of the thirty-seven that
/// was in memory at eight moments between the titles and a fight: each
/// names a segment where that module's bytes are, all but the words its
/// fix-ups relocate (`docs/seams.md` §4).
namespace secret_of_the_silver_blades_modules {

/// Overlay 4: the event-script interpreter (`seam_message_pause.cpp`). The
/// stub's record is at image `0x0500`.
inline constexpr seam_module interpreter{
    .file = "GAME.OVR",
    .file_offset = 3083,
    .length = 16637,
    .digest =
        "323091fdc3954c6f9a4e8fb70eb337b69e7ff9211679c52bfab225414f8dfc34",
    .load_segment_at = 0x510};

/// Overlay 11: tactical combat's round loop and its end check. The stub's
/// record is at image `0x0890`.
inline constexpr seam_module combat{
    .file = "GAME.OVR",
    .file_offset = 46059,
    .length = 6681,
    .digest =
        "43295e82b663b4690b5aac90cf7b3a1592dd2ee2fdcf6adf3b26358c013eec86",
    .load_segment_at = 0x8A0};

/// Overlay 16: a fight's aim, the target bar and the manual aim. The
/// stub's record is at image `0x0C90`.
inline constexpr seam_module aim{
    .file = "GAME.OVR",
    .file_offset = 85738,
    .length = 16138,
    .digest =
        "c0bb9c76500ad2cbcfe242ecb4e48a348c904325f266747dd40a1ef305874eb8",
    .load_segment_at = 0xCA0};

/// Overlay 17: the adventuring screen's loop and its two calls into the
/// menu-bar routine, the party's bar and the program's own move mode's
/// (`seam_automap.cpp`). The stub's record is at image `0x0D60`.
inline constexpr seam_module adventure{
    .file = "GAME.OVR",
    .file_offset = 102484,
    .length = 3913,
    .digest =
        "ed031f8d04921f25f716d5bbf6fe318f3f3fd1d6b042befb6e11eb748dc3b8ff",
    .load_segment_at = 0xD70};

/// Overlay 20: the party menu's loop and the character editor, whose name
/// field the selection block draws as a block (`seam_select_yellow.cpp`).
/// The stub's record is at image `0x0EF0`.
inline constexpr seam_module roster{
    .file = "GAME.OVR",
    .file_offset = 120220,
    .length = 24595,
    .digest =
        "137eb22a8076dc67ecdaea4506590cd6eee527b6948292de6606d59d939c9fbd",
    .load_segment_at = 0xF00};

/// Overlay 22: the character view and its sheet, and the party menu's own
/// member picker (`seam_hero_keys.cpp`). The stub's record is at image
/// `0x1000`.
inline constexpr seam_module view{
    .file = "GAME.OVR",
    .file_offset = 160097,
    .length = 16843,
    .digest =
        "8f0c705f86a9694145fceb945151cd315c240059dcd29071bfef2de9b97de643",
    .load_segment_at = 0x1010};

/// Overlay 27: the party summary, the roster drawer, the roster's one-row
/// redraw, the screen composer and the status line among others. The
/// stub's record is at image `0x1510`, and its entries follow it in
/// paragraph `0x151`: the roster drawer's is the third, at offset `0x2A`.
inline constexpr seam_module summary{
    .file = "GAME.OVR",
    .file_offset = 229713,
    .length = 15132,
    .digest =
        "91be9289b184f1447cd89845902d92097c1e1f94623db95f961ca29c16899276",
    .load_segment_at = 0x1520};

/// Overlay 29: the menu-bar routine, and the list routine that calls it
/// (`pick_list_bar_return`). The stub's record is at image `0x16B0`.
inline constexpr seam_module menu{
    .file = "GAME.OVR",
    .file_offset = 250323,
    .length = 6648,
    .digest =
        "0bc319c3f01da7de302c09c691d0ffba9b9663bf30f59371e39562b73d013705",
    .load_segment_at = 0x16C0};

}  // namespace secret_of_the_silver_blades_modules

/// Secret of the Silver Blades, the program Steam sells (v1.30;
/// edition.h), **in part** (#608). Only the members the seams and reads
/// available on it use are filled in, each found in the program's own
/// image and confirmed by a driven run (`docs/seams.md` §10,
/// `docs/playable-secret.md`). Every other member is zero, which is not a
/// fact about this program but the absence of one, and nothing available
/// on this program reads it.
///
/// The record is the one the first two programs keep, longer again: the
/// same fields in the same order, further in.
///
/// **The menu-bar routine reads its keys through a routine of its own**,
/// image `0x7133`, which reads the mouse and the joystick and then the
/// program's key read (`key_read_entry`); `menu_key_read_call` is the
/// routine's far call to it. The read keeps an extended key's second half
/// in `data_key_pushback`, as on the first two programs.
///
/// **No view kind**, as on Curse of the Azure Bonds: the adventuring mode
/// has one view, the grid, and the program is in that mode from its first
/// instruction. The area record keeps the geometry block and the 3D word
/// where the first two programs keep them (`docs/hosts.md` §13).
///
/// **No bar in the data segment.** The adventuring loop copies its bar out
/// of its own code onto the stack, as every other caller does, so
/// `data_view_bar` is zero and the party's bar is told by the loop's call
/// alone: `view_bar_call` and its return (`seam_automap.cpp`). Its move
/// mode has a bar of its own, `EXIT`, and a call of its own
/// (`move_bar_return`).
///
/// **The roster drawer is overlaid** (`summary_overlay`), as on Curse of
/// the Azure Bonds: it is called through its stub entry at the stub's own
/// paragraph, and its return is in the module (docs/seams.md §8.4, #526).
/// **So is the screen composer**, in the same module (`+0x3031`), called
/// through its stub entry `0151:00E3`.
///
/// **The menu-bar routine** (`menu_overlay`, `+0x03C9`) copies the bar it
/// is handed into its own frame, forty characters at most, below `BP` as
/// on the first two programs; the highlight it keeps is `data_bar_highlight`,
/// and it draws a lit word as black on a white block (`selection_colour`).
/// The string drawer takes a background colour, as Curse's does.
///
/// **The mine keeps a level** (`area_level`, #652): three of its areas run
/// several levels each on one grid, and the word is the one the wheel
/// lift's script sets (`docs/seams.md` §10, the automap).
inline constexpr program_profile secret_of_the_silver_blades{
    .name = "Secret of the Silver Blades",
    .fingerprint =
        "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e",
    .dgroup_paragraphs = 0xDE2,
    .screen_paragraph = 0x0151,
    .roster_draw_offset = 0x002A,
    .screen_composer_offset = 0x00E3,
    .key_pending_entry = 0xBA8A,
    .key_read_entry = 0xBA9C,
    .clear_region_entry = 0x1EE9,
    .clear_screen_entry = 0x5EE4,
    .draw_frame_entry = {},
    .draw_string_entry = 0x575D,
    .command_bar_entry = 0x16DF,
    .roster_drawn_return = {},
    .titles_overlay = {},
    .interpreter_overlay = secret_of_the_silver_blades_modules::interpreter,
    .combat_overlay = secret_of_the_silver_blades_modules::combat,
    .aim_overlay = secret_of_the_silver_blades_modules::aim,
    .adventure_overlay = secret_of_the_silver_blades_modules::adventure,
    .camp_overlay = {},
    .roster_overlay = secret_of_the_silver_blades_modules::roster,
    .slots_overlay = {},
    .view_overlay = secret_of_the_silver_blades_modules::view,
    .menu_overlay = secret_of_the_silver_blades_modules::menu,
    .summary_overlay = secret_of_the_silver_blades_modules::summary,
    .temple_load_segment_at = {},
    .post_combat_load_segment_at = {},
    .shop_load_segment_at = {},
    .script_runner_load_segment_at = {},
    .rest_load_segment_at = {},
    .appraise_load_segment_at = {},
    .death_load_segment_at = 0x18C0,  // overlay 34
    .menu_key_read_call = 0x05A0,
    .menu_local_bar = 0x53,
    .menu_bar_capacity = 40,
    .pick_list_bar_return = 0x1651,
    .selection_colour = 0x0F,
    .area_bar_call = {},
    .area_bar_return = {},
    .view_bar_call = 0x0928,
    .view_bar_return = 0x092D,
    .move_bar_return = 0x0AD1,
    .data_game_mode = 0x67E7,
    .mode_camp = 2,
    .mode_travel = {},
    .mode_adventure = 4,
    .mode_combat = 5,
    .data_view_kind = {},
    .view_kind_grid = {},
    .view_kind_first_overland = {},
    .view_kind_last_overland = {},
    .data_in_transition = 0x59B5,
    .data_disk_number = 0x7420,
    .data_area_id = 0xA4C2,
    .data_party_x = 0x89D7,
    .data_party_y = 0x89D8,
    .data_party_facing = 0x89D9,
    .data_wall_set = 0x89D8,
    .data_map_pointer = 0x89CE,
    .data_area_record = 0x67C6,
    .area_overland_column = {},
    .area_overland_row = {},
    .area_geometry_block = 0x18A,
    .area_shown_in_3d = 0x1CC,
    .area_shown_column = 0x3FA,
    .area_shown_row = 0x3FC,
    .area_shown_turn = 0x3FE,
    .area_level = 0x2D2,
    .data_area_bar = {},
    .data_view_bar = {},
    .data_current_member = 0x7D38,
    .data_roster_head = 0x7D3C,
    .data_bar_highlight = 0x8A61,
    .data_key_pushback = 0xA6E9,
    .data_font_pointer = 0x7DC8,
    .data_view_column_bias = {},
    .data_sound_busy = {},
    .record_next = 0x19D,
    .record_status = 0x1A6,
    .record_held = 0x1A7,
    .record_side = 0x1A8,
    .record_hit_points = 0x1B5,
};

/// The overlay modules of Pools of Darkness (PC release, version 1.10).
/// Numbers count its stub records from one.
namespace pools_of_darkness_modules {

/// Overlay 1: the title pictures.
inline constexpr seam_module titles{
    .file = "GAME.OVR",
    .file_offset = 8,
    .length = 518,
    .digest =
        "c091fbccfe8e499c903659c8eefc2c0a46faf7644252dd9744fe003de30d2d82",
    .load_segment_at = 0x3E0};

/// Overlay 2: the script interpreter.
inline constexpr seam_module interpreter{
    .file = "GAME.OVR",
    .file_offset = 582,
    .length = 11518,
    .digest =
        "5cd77362d091c6c878e0743273202eb30b4827fc64963221ae928da7209646ee",
    .load_segment_at = 0x410};

/// Overlay 10: the fight's round loop and its end check.
inline constexpr seam_module combat{
    .file = "GAME.OVR",
    .file_offset = 33386,
    .length = 5905,
    .digest =
        "2a83b178d5c4f4eeb8b08bfe02744e55503adf89b9366200986002b53504b804",
    .load_segment_at = 0x600};

/// Overlay 19: aiming, attacking and moving in a fight.
inline constexpr seam_module aim{
    .file = "GAME.OVR",
    .file_offset = 124482,
    .length = 20297,
    .digest =
        "85e46c54bd27072f86d886835d24bacb7a04b271cb33db4d87f93b7e959d28fc",
    .load_segment_at = 0xA20};

/// Overlay 13: the adventure screen's loop and its bars.
inline constexpr seam_module adventure{
    .file = "GAME.OVR",
    .file_offset = 54647,
    .length = 1765,
    .digest =
        "cf9b6e38c5b750304b792ab335dfd049b01694819b21282e14208322db98ec27",
    .load_segment_at = 0x690};

/// Overlay 14: the camp and its menus, Fix among them.
inline constexpr seam_module camp{
    .file = "GAME.OVR",
    .file_offset = 56520,
    .length = 10769,
    .digest =
        "28b91de76708f3dded37b427c296c19fef55579034adac862dfd4b7e1c08bd4d",
    .load_segment_at = 0x6C0};

/// Overlay 16: the party menu and the character editor.
inline constexpr seam_module roster{
    .file = "GAME.OVR",
    .file_offset = 82144,
    .length = 23355,
    .digest =
        "9f98cc076e24572701e6f72158da3b5b2a08e3867fc1caf90fe304e6cff301ae",
    .load_segment_at = 0x760};

/// Overlay 15: saving and loading.
inline constexpr seam_module slots{
    .file = "GAME.OVR",
    .file_offset = 67657,
    .length = 13449,
    .digest =
        "aa871722e007b6a1fb9ece1f69dca20a0b7dfe2f74ecfc4318fcc4f93f0b8826",
    .load_segment_at = 0x6F0};

/// Overlay 20: the character sheet, the item list and the picker.
inline constexpr seam_module view{
    .file = "GAME.OVR",
    .file_offset = 145553,
    .length = 15472,
    .digest =
        "c09e38b9a936ae91b932e89a3fe09d383343b688ae2639565f358b1ea38a201f",
    .load_segment_at = 0xAB0};

/// Overlay 25: the roster panel, the screen composer, the status
/// line and damage.
inline constexpr seam_module summary{
    .file = "GAME.OVR",
    .file_offset = 212638,
    .length = 16121,
    .digest =
        "483b89368543e17d981d16b1a0214161191256b3d54662ed2f9df13dfccad8ea",
    .load_segment_at = 0xED0};

/// Overlay 28: the bar, the option table and the lists.
inline constexpr seam_module menu{
    .file = "GAME.OVR",
    .file_offset = 234521,
    .length = 9146,
    .digest =
        "ab51391580b8eeb748f3a3232756566ccc46f46240f4ba253d2fd84e1fc2e053",
    .load_segment_at = 0x1090};

}  // namespace pools_of_darkness_modules

/// Pools of Darkness. Its area record is one block of byte fields
/// (`area_fields_are_bytes`) and its overland is a walked map whose square
/// is two of them; the bar routine answers with a word's number and takes
/// its words from a table, so the facts of a bar's frame that are zero
/// here have no counterpart.
inline constexpr program_profile pools_of_darkness{
    .name = "Pools of Darkness",
    .fingerprint =
        "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69",
    .dgroup_paragraphs = 0x9E7,
    .screen_paragraph = 0x00EC,
    .roster_draw_offset = 0x002F,
    .screen_composer_offset = 0x00DE,
    .key_pending_entry = 0x770B,
    .key_read_entry = 0x771D,
    .clear_region_entry = 0x1637,
    .clear_screen_entry = 0x5417,
    .draw_frame_entry = {},
    .draw_string_entry = 0x4B44,
    .command_bar_entry = 0x10B4,
    .roster_drawn_return = {},
    .titles_overlay = pools_of_darkness_modules::titles,
    .interpreter_overlay = pools_of_darkness_modules::interpreter,
    .combat_overlay = pools_of_darkness_modules::combat,
    .aim_overlay = pools_of_darkness_modules::aim,
    .adventure_overlay = pools_of_darkness_modules::adventure,
    .camp_overlay = pools_of_darkness_modules::camp,
    .roster_overlay = pools_of_darkness_modules::roster,
    .slots_overlay = pools_of_darkness_modules::slots,
    .view_overlay = pools_of_darkness_modules::view,
    .menu_overlay = pools_of_darkness_modules::menu,
    .summary_overlay = pools_of_darkness_modules::summary,
    .temple_load_segment_at = 0x4D0,         // overlay 6
    .post_combat_load_segment_at = 0x500,    // overlay 7
    .shop_load_segment_at = 0x530,           // overlay 8
    .script_runner_load_segment_at = 0x560,  // overlay 9
    .rest_load_segment_at = 0xB30,           // overlay 21
    .appraise_load_segment_at = 0xB60,       // overlay 22
    .death_load_segment_at = 0x1360,         // overlay 33
    .menu_key_read_call = 0x137D,
    .menu_local_bar = 0x288,
    .menu_bar_capacity = 0xFF,
    .pick_list_bar_return = 0x2053,
    .selection_colour = 0x0F,
    .area_bar_call = {},
    .area_bar_return = {},
    .view_bar_call = 0x0264,
    .view_bar_return = 0x0269,
    .move_bar_return = 0x03D0,
    .data_game_mode = 0x880C,
    .mode_camp = 2,
    .mode_travel = 3,
    .mode_adventure = 4,
    .mode_combat = 5,
    .data_view_kind = {},
    .view_kind_grid = {},
    .view_kind_first_overland = {},
    .view_kind_last_overland = {},
    .data_in_transition = 0x7DE7,
    .data_disk_number = {},
    .data_area_id = 0xC580,
    .data_party_x = 0xA9F3,
    .data_party_y = 0xA9F4,
    .data_party_facing = 0xA9F5,
    .data_wall_set = 0xA9F4,
    .data_map_pointer = 0xA9EA,
    .data_area_record = 0x87F8,
    .area_fields_are_bytes = true,
    .area_overland_column = 0x24,
    .area_overland_row = 0x25,
    .area_geometry_block = 0x12,
    .area_shown_in_3d = 0x21,
    .area_shown_column = {},
    .area_shown_row = {},
    .area_shown_turn = {},
    .area_level = {},
    .data_area_bar = {},
    .data_view_bar = 0x2F3A,
    .data_current_member = 0x9CEE,
    .data_roster_head = 0x9CF2,
    .data_bar_highlight = 0xAAE5,
    .data_key_pushback = 0xFB87,
    .data_font_pointer = 0x9D86,
    .data_view_column_bias = {},
    .data_sound_busy = {},
    .record_next = 0x1E3,
    .record_status = 0x1ED,
    .record_held = 0x1EE,
    .record_side = 0x1EF,
    .record_hit_points = 0x1FC,
};

/// The overlay modules of Champions of Krynn (PC release, version 1.2).
/// Numbers count its stub records from one.
namespace champions_of_krynn_modules {

/// Overlay 2: the title pictures.
inline constexpr seam_module titles{
    .file = "GAME.OVR",
    .file_offset = 218,
    .length = 2006,
    .digest =
        "ba59afbba2bc92e8f64830ce9fa3935cd5ab67369ffd89c02a64709cdecf9882",
    .load_segment_at = 0x3C0};

/// Overlay 3: the script interpreter.
inline constexpr seam_module interpreter{
    .file = "GAME.OVR",
    .file_offset = 2412,
    .length = 16181,
    .digest =
        "74ee68ba40cc4d5bbe002f08a0126f6b32b16d8cd4822ba8ab6875d942d5ff80",
    .load_segment_at = 0x3F0};

/// Overlay 9: the fight's round loop and its end check.
inline constexpr seam_module combat{
    .file = "GAME.OVR",
    .file_offset = 44375,
    .length = 5720,
    .digest =
        "821b816231c76cca31261e2173b868b7bf9baf87a22dd4daec55a1b450bc340d",
    .load_segment_at = 0x590};

/// Overlay 14: aiming, attacking and moving in a fight.
inline constexpr seam_module aim{
    .file = "GAME.OVR",
    .file_offset = 85354,
    .length = 17089,
    .digest =
        "398d6c579eb68e82df4bf3d4c84b98837da2d06f6cd2e5f5e6080417384699e3",
    .load_segment_at = 0x890};

/// Overlay 15: the adventure screen's loop, its bars and the overland's.
inline constexpr seam_module adventure{
    .file = "GAME.OVR",
    .file_offset = 103109,
    .length = 4524,
    .digest =
        "dd0eb48d571c36375878576b2ff793886d487b1830d3d844229cfad11aa06417",
    .load_segment_at = 0x930};

/// Overlay 17: the camp and its menus, Fix among them.
inline constexpr seam_module camp{
    .file = "GAME.OVR",
    .file_offset = 108142,
    .length = 11853,
    .digest =
        "b3ae54ab822ffe9c594d5dfebcc84a9250e8f58b9be37c59253d4edf44f7427c",
    .load_segment_at = 0x9B0};

/// Overlay 18: saving and loading.
inline constexpr seam_module slots{
    .file = "GAME.OVR",
    .file_offset = 120539,
    .length = 10268,
    .digest =
        "f23ebf876b0550e463bdebcf19bbb9a44a705ccb64d71426e39fa5bd8ced6ec5",
    .load_segment_at = 0x9F0};

/// Overlay 19: the party menu and the character editor.
inline constexpr seam_module roster{
    .file = "GAME.OVR",
    .file_offset = 131593,
    .length = 26568,
    .digest =
        "d006a9c6f3f10d6e3beb68e67e6c06558f19d4e970e225036dde2b00fe583bd8",
    .load_segment_at = 0xA50};

/// Overlay 20: the character sheet, the item list and the picker.
inline constexpr seam_module view{
    .file = "GAME.OVR",
    .file_offset = 159083,
    .length = 14195,
    .digest =
        "35d65322b62b80af8a6037500e7b14d8fbddee19591b3bdaa79df2db61a01c0a",
    .load_segment_at = 0xA90};

/// Overlay 25: the roster panel, the screen composer, the status
/// line and damage.
inline constexpr seam_module summary{
    .file = "GAME.OVR",
    .file_offset = 222630,
    .length = 14260,
    .digest =
        "3e18ebcc61b610374045f77e1d8662fcc29e7faab3987bbc6d4adacf1fa4c94f",
    .load_segment_at = 0xE70};

/// Overlay 27: the bar, the lists and the yes-or-no question.
inline constexpr seam_module menu{
    .file = "GAME.OVR",
    .file_offset = 241215,
    .length = 6392,
    .digest =
        "da3e5575cc5a1b5b49f8ac7af003728104dc9c2c1830b55d83e9b7c879b8f973",
    .load_segment_at = 0xFE0};

}  // namespace champions_of_krynn_modules

/// Champions of Krynn. Its engine is between Curse of the Azure Bonds' and
/// Secret of the Silver Blades': the bars, the lists, the picker and the
/// move mode are Secret's, the roster is drawn whole for every step of its
/// cursor as Curse's is, and the overlays are Curse's, one number on from
/// the sixteenth, which draws the overland's marker.
///
/// **The overland** is a walked map of 38 squares by 15 (mode 3 with the
/// area record's word at `+0x3EE` set, `scene.cpp`), whose square is two
/// words of the area record. The status line prints the stored square; a
/// script may turn the facing it prints (`area_shown_turn`).
inline constexpr program_profile champions_of_krynn{
    .name = "Champions of Krynn",
    .fingerprint =
        "e51d88ecef07cffe4a14036de3dbdc6ce7e7ff0db7482f3771d6f99eb7bbb956",
    .dgroup_paragraphs = 0xBC6,
    .screen_paragraph = 0x00E6,
    .roster_draw_offset = 0x002A,
    .screen_composer_offset = 0x00D9,
    .key_pending_entry = 0x991D,
    .key_read_entry = 0x992F,
    .clear_region_entry = 0x1A66,
    .clear_screen_entry = 0x5C44,
    .draw_frame_entry = {},
    .draw_string_entry = 0x5563,
    .command_bar_entry = 0x0FFA,
    .roster_drawn_return = {},
    .titles_overlay = champions_of_krynn_modules::titles,
    .interpreter_overlay = champions_of_krynn_modules::interpreter,
    .combat_overlay = champions_of_krynn_modules::combat,
    .aim_overlay = champions_of_krynn_modules::aim,
    .adventure_overlay = champions_of_krynn_modules::adventure,
    .camp_overlay = champions_of_krynn_modules::camp,
    .roster_overlay = champions_of_krynn_modules::roster,
    .slots_overlay = champions_of_krynn_modules::slots,
    .view_overlay = champions_of_krynn_modules::view,
    .menu_overlay = champions_of_krynn_modules::menu,
    .summary_overlay = champions_of_krynn_modules::summary,
    .temple_load_segment_at = 0x450,         // overlay 5
    .post_combat_load_segment_at = 0x480,    // overlay 6
    .shop_load_segment_at = 0x4B0,           // overlay 7
    .script_runner_load_segment_at = 0x4F0,  // overlay 8
    .rest_load_segment_at = 0xB00,           // overlay 21
    .appraise_load_segment_at = 0xB40,       // overlay 22
    .death_load_segment_at = 0x1170,         // overlay 32
    .menu_key_read_call = 0x05B8,
    .menu_local_bar = 0x53,
    .menu_bar_capacity = 40,
    .pick_list_bar_return = 0x15D2,
    .selection_colour = 0x0F,
    .area_bar_call = {},
    .area_bar_return = {},
    .view_bar_call = 0x0A4C,
    .view_bar_return = 0x0A51,
    .move_bar_return = 0x0BC4,
    .data_game_mode = 0x4B49,
    .mode_camp = 2,
    .mode_travel = 3,
    .mode_adventure = 4,
    .mode_combat = 5,
    .data_view_kind = {},
    .view_kind_grid = {},
    .view_kind_first_overland = {},
    .view_kind_last_overland = {},
    .data_in_transition = 0x43B9,
    .data_disk_number = 0x5782,
    .data_area_id = 0x8846,
    .data_party_x = 0x6D85,
    .data_party_y = 0x6D86,
    .data_party_facing = 0x6D87,
    .data_wall_set = 0x6D86,
    .data_map_pointer = 0x6D7C,
    .data_area_record = 0x4B28,
    .area_overland_column = 0x186,
    .area_overland_row = 0x188,
    .area_geometry_block = 0x18A,
    .area_shown_in_3d = 0x1CC,
    .area_shown_column = {},
    .area_shown_row = {},
    .area_shown_turn = 0x3FE,
    .area_level = {},
    .data_area_bar = {},
    .data_view_bar = {},
    .data_current_member = 0x6096,
    .data_roster_head = 0x609A,
    .data_bar_highlight = 0x6E0F,
    .data_key_pushback = 0x8A55,
    .data_font_pointer = 0x6128,
    .data_view_column_bias = {},
    .data_sound_busy = {},
    .record_next = 0x17F,
    .record_status = 0x188,
    .record_held = 0x189,
    .record_side = 0x18A,
    .record_hit_points = 0x197,
};

namespace death_knights_of_krynn_modules {

/// Overlay 2: the title pictures.
inline constexpr seam_module titles{
    .file = "GAME.OVR",
    .file_offset = 218,
    .length = 1715,
    .digest =
        "0139d580759985233737289411400dfd6e322b3eced3068de35d52cc15e6f8c0",
    .load_segment_at = 0x2D0};

/// Overlay 3: the script interpreter.
inline constexpr seam_module interpreter{
    .file = "GAME.OVR",
    .file_offset = 2077,
    .length = 12635,
    .digest =
        "31a70434f7db3069aaeaa91fc9bfc02e6e6bdcf90a0cb72fb7f8b20ab6ea786f",
    .load_segment_at = 0x300};

/// Overlay 10: the fight's round loop and its end check.
inline constexpr seam_module combat{
    .file = "GAME.OVR",
    .file_offset = 35593,
    .length = 5590,
    .digest =
        "5afd9d82b5792e8af1de24087b8cbaf457f6056a1450b14fbb6c29af3b58f590",
    .load_segment_at = 0x4C0};

/// Overlay 19: aiming, attacking and moving in a fight.
inline constexpr seam_module aim{
    .file = "GAME.OVR",
    .file_offset = 126223,
    .length = 19653,
    .digest =
        "33c0b573fe72107193980bcc08583abeab918f8dfe751093905fef64aa5acb33",
    .load_segment_at = 0x8A0};

/// Overlay 13: the adventure screen's loop and its bars.
inline constexpr seam_module adventure{
    .file = "GAME.OVR",
    .file_offset = 56722,
    .length = 1942,
    .digest =
        "ab2894aef7329cb228556ef6630bc62dcb4c16f042def4389b3eac72fd8242c0",
    .load_segment_at = 0x550};

/// Overlay 14: the camp and its menus, Fix among them.
inline constexpr seam_module camp{
    .file = "GAME.OVR",
    .file_offset = 58776,
    .length = 13069,
    .digest =
        "41243ff76dd42aa4bb1efca7aba907c00cce50bbe5b97fc867723aeb2fd0c2b4",
    .load_segment_at = 0x580};

/// Overlay 16: the party menu and the character editor.
inline constexpr seam_module roster{
    .file = "GAME.OVR",
    .file_offset = 86020,
    .length = 23785,
    .digest =
        "2a0b85739ef96c2a9f1d8cf38885594aa1b3716875ee84745eecf77399f95c6b",
    .load_segment_at = 0x620};

/// Overlay 15: saving and loading.
inline constexpr seam_module slots{
    .file = "GAME.OVR",
    .file_offset = 72349,
    .length = 12679,
    .digest =
        "84260d863a4a04daa424bbf7110862de9c01ef2b6a6248e1d135c81237f7e376",
    .load_segment_at = 0x5B0};

/// Overlay 20: the character sheet, the item list and the picker.
inline constexpr seam_module view{
    .file = "GAME.OVR",
    .file_offset = 146592,
    .length = 14070,
    .digest =
        "fdb85af1cac9d50153a700c8d339bd04902eedc28282e8c2c76ebbfbf76656b7",
    .load_segment_at = 0x930};

/// Overlay 25: the roster panel, the screen composer, the status
/// line and damage.
inline constexpr seam_module summary{
    .file = "GAME.OVR",
    .file_offset = 205207,
    .length = 15506,
    .digest =
        "f3c1a0c3009021acf168becff874dd95030282961ab95ad63a4050d4fe299377",
    .load_segment_at = 0xD00};

/// Overlay 28: the bar, the option table and the lists.
inline constexpr seam_module menu{
    .file = "GAME.OVR",
    .file_offset = 224509,
    .length = 8621,
    .digest =
        "c0bdede850f4edf2620dfad709995eb043e63e3b086302e2f489034c74592190",
    .load_segment_at = 0xEA0};

}  // namespace death_knights_of_krynn_modules

/// Death Knights of Krynn: built as Pools of Darkness is, with an area
/// record of byte fields, an overland walked on two of them, and a bar
/// routine that answers with a word's number.
inline constexpr program_profile death_knights_of_krynn{
    .name = "Death Knights of Krynn",
    .fingerprint =
        "91b672327e7a950bcf8f044990156bbe254103c79820a4b07433aee86d3dde40",
    .dgroup_paragraphs = 0xBCE,
    .screen_paragraph = 0x00CF,
    .roster_draw_offset = 0x002F,
    .screen_composer_offset = 0x00E3,
    .key_pending_entry = 0x952D,
    .key_read_entry = 0x953F,
    .clear_region_entry = 0x1674,
    .clear_screen_entry = 0x5877,
    .draw_frame_entry = {},
    .draw_string_entry = 0x51AA,
    .command_bar_entry = 0x0EC4,
    .roster_drawn_return = {},
    .titles_overlay = death_knights_of_krynn_modules::titles,
    .interpreter_overlay = death_knights_of_krynn_modules::interpreter,
    .combat_overlay = death_knights_of_krynn_modules::combat,
    .aim_overlay = death_knights_of_krynn_modules::aim,
    .adventure_overlay = death_knights_of_krynn_modules::adventure,
    .camp_overlay = death_knights_of_krynn_modules::camp,
    .roster_overlay = death_knights_of_krynn_modules::roster,
    .slots_overlay = death_knights_of_krynn_modules::slots,
    .view_overlay = death_knights_of_krynn_modules::view,
    .menu_overlay = death_knights_of_krynn_modules::menu,
    .summary_overlay = death_knights_of_krynn_modules::summary,
    .temple_load_segment_at = 0x390,         // overlay 6
    .post_combat_load_segment_at = 0x3C0,    // overlay 7
    .shop_load_segment_at = 0x3F0,           // overlay 8
    .script_runner_load_segment_at = 0x420,  // overlay 9
    .rest_load_segment_at = 0x9B0,           // overlay 21
    .appraise_load_segment_at = 0x9E0,       // overlay 22
    .death_load_segment_at = 0x1030,         // overlay 33
    .menu_key_read_call = 0x115D,
    .menu_local_bar = 0x277,
    .menu_bar_capacity = 0xFF,
    .pick_list_bar_return = 0x1E4A,
    .selection_colour = 0x0F,
    .area_bar_call = {},
    .area_bar_return = {},
    .view_bar_call = 0x02B0,
    .view_bar_return = 0x02B5,
    .move_bar_return = 0x0445,
    .data_game_mode = 0x8C4E,
    .mode_camp = 2,
    .mode_travel = 3,
    .mode_adventure = 4,
    .mode_combat = 5,
    .data_view_kind = {},
    .view_kind_grid = {},
    .view_kind_first_overland = {},
    .view_kind_last_overland = {},
    .data_in_transition = 0x84B5,
    .data_disk_number = 0x98A2,
    .data_area_id = 0xDB6C,
    .data_party_x = 0xC073,
    .data_party_y = 0xC074,
    .data_party_facing = 0xC075,
    .data_wall_set = 0xC074,
    .data_map_pointer = 0xC06A,
    .data_area_record = 0x8C2D,
    .area_fields_are_bytes = true,
    .area_overland_column = 0xC3,
    .area_overland_row = 0xC4,
    .area_geometry_block = 0xC5,
    .area_shown_in_3d = 0xE6,
    .area_shown_column = {},
    .area_shown_row = {},
    .area_shown_turn = {},
    .area_level = {},
    .data_area_bar = {},
    .data_view_bar = 0x341F,
    .data_current_member = 0xA2C2,
    .data_roster_head = 0xA2C6,
    .data_bar_highlight = 0xC0F7,
    .data_key_pushback = 0xFB8F,
    .data_font_pointer = 0xB42E,
    .data_view_column_bias = {},
    .data_sound_busy = {},
    .record_next = 0xB9,
    .record_status = 0xC7,
    .record_held = 0xC8,
    .record_side = 0xC9,
    .record_hit_points = 0xD6,
};

/// Gateway to the Savage Frontier's overlay modules, which its profile below
/// names, numbered by their place in the program's own stub table, which has
/// fifty-one records: **most of what the earlier games link into the resident
/// image is overlaid here too**, the text, the frames, the pictures, the
/// keyboard and the sound among them.
namespace gateway_to_the_savage_frontier_modules {

/// Overlay 3: the title pictures.
inline constexpr seam_module titles{
    .file = "GAME.OVR",
    .file_offset = 2055,
    .length = 611,
    .digest =
        "69ebcf54e035b6b77777df6cf16b15a34677988a552bb37333d85d4c796e9765",
    .load_segment_at = 0x3E0};

/// Overlay 4: the script interpreter.
inline constexpr seam_module interpreter{
    .file = "GAME.OVR",
    .file_offset = 2744,
    .length = 16269,
    .digest =
        "0ddadecc98a6b42f3b76f82ed7d5baab5347b22640cf7407d33542c862dd410f",
    .load_segment_at = 0x410};

/// Overlay 11: the fight's round loop and its end check.
inline constexpr seam_module combat{
    .file = "GAME.OVR",
    .file_offset = 47734,
    .length = 5108,
    .digest =
        "86e6ac92de94a0f97f25a066e8bf84de3305a0b73df7957d481ab5b401ffc8e0",
    .load_segment_at = 0x5F0};

/// Overlay 16: aiming, attacking and moving in a fight.
inline constexpr seam_module aim{
    .file = "GAME.OVR",
    .file_offset = 90101,
    .length = 20780,
    .digest =
        "a625a134a8f118bf3c998051ae121c82c5e3d35f0ee0dd4517fbc5c005aea17b",
    .load_segment_at = 0x980};

/// Overlay 17: the adventure screen's loop and its bars.
inline constexpr seam_module adventure{
    .file = "GAME.OVR",
    .file_offset = 111797,
    .length = 4046,
    .digest =
        "6593823c40257cf2db77ac1c2fa012f0991be97bdecb1935a8b712610442477b",
    .load_segment_at = 0xA40};

/// Overlay 20: the camp bar and what is under it.
inline constexpr seam_module camp{
    .file = "GAME.OVR",
    .file_offset = 126096,
    .length = 11949,
    .digest =
        "2b517c266962f37ba5fec0bd8b5f834c1a56a2214bde25bb0abed4a62c8be168",
    .load_segment_at = 0xAD0};

/// Overlay 22: the party menu and the character editor.
inline constexpr seam_module roster{
    .file = "GAME.OVR",
    .file_offset = 156942,
    .length = 23394,
    .digest =
        "55f67dc7b6250ffa63c7bd95054601318d9b8daec8f1e6c7fdaed85d88c863f4",
    .load_segment_at = 0xB70};

/// Overlay 21: the saved games.
inline constexpr seam_module slots{
    .file = "GAME.OVR",
    .file_offset = 138583,
    .length = 17311,
    .digest =
        "4e3338327bc9741192d455e6a138bf7ca6aea544a8d8e20976af894ee0125400",
    .load_segment_at = 0xB10};

/// Overlay 25: the character sheet and the item list.
inline constexpr seam_module view{
    .file = "GAME.OVR",
    .file_offset = 186587,
    .length = 14472,
    .digest =
        "b263db06c2d58eaa052185c5ae29e32d568bc660830d5580f0453b6b4dd98108",
    .load_segment_at = 0xC10};

/// Overlay 30: the roster panel, the screen composer, the status
/// line and damage.
inline constexpr seam_module summary{
    .file = "GAME.OVR",
    .file_offset = 256784,
    .length = 15170,
    .digest =
        "3c9c10ee4f2f3452f61e6d1fb46d8403e56731741dd4c2a34dd58c02cd3ef80b",
    .load_segment_at = 0xFF0};

/// Overlay 32: the bar, the lists and the yes-or-no question.
inline constexpr seam_module menu{
    .file = "GAME.OVR",
    .file_offset = 278162,
    .length = 9687,
    .digest =
        "9fb656464c65f8aaddccbc712176aaf22625e91ddac9da51f207a7dff5ee9221",
    .load_segment_at = 0x1170};

/// Overlay 44: the glyph blitter, the string drawer, the message
/// box, the line editor and the screen clear.
inline constexpr seam_module text{
    .file = "GAME.OVR",
    .file_offset = 333742,
    .length = 5088,
    .digest =
        "2be80ad6b52723dd19bfc197ffa8dfa9b0412e8012d92eaa85ad473c5ada6f8a",
    .load_segment_at = 0x1580};

/// Overlay 40: the frames and the region clear.
inline constexpr seam_module frames{
    .file = "GAME.OVR",
    .file_offset = 310395,
    .length = 3077,
    .digest =
        "e29cd4677e07ff602a49840bd753c2d47ace842245738075015b298b17f38d40",
    .load_segment_at = 0x1410};

/// Overlay 42: the picture files and the picture drawers.
inline constexpr seam_module pictures{
    .file = "GAME.OVR",
    .file_offset = 314496,
    .length = 12257,
    .digest =
        "862907f8674aa688b77302999007709ed9ec41f3de1d718937ace6ed5559089e",
    .load_segment_at = 0x14A0};

/// Overlay 48: the keyboard, the mouse and the joystick as one.
inline constexpr seam_module keys{
    .file = "GAME.OVR",
    .file_offset = 343437,
    .length = 1477,
    .digest =
        "7f3a002b43dbeec8304dbd402883967226896609709303a18d0f0d935092e729",
    .load_segment_at = 0x16E0};

}  // namespace gateway_to_the_savage_frontier_modules

/// Gateway to the Savage Frontier. The bars, the lists, the picker and the
/// move mode are Champions of Krynn's; the record is Curse of the Azure
/// Bonds' 422 bytes.
///
/// **One mode for the walls and the overland.** The game mode is 3 on both,
/// and the area record's word at `+0x1CC` says which (`scene.cpp`), so there
/// is no travel mode; a fight is mode 4.
///
/// **The text, the frames and the keyboard are overlaid**: the entries of
/// their routines are stub entries, and a call goes through the stub's own
/// paragraph (`program_call.h`). The keyboard's own entries are in the module:
/// where it asks the BIOS whether a key is waiting, which every poll and every
/// wait of the program comes to with no key held, and where a held key's
/// character is handed out.
///
/// **A key is off the BIOS ring once the program has asked** whether one is
/// waiting (`data_keys_held`), so there is no pushback slot.
inline constexpr program_profile gateway_to_the_savage_frontier{
    .name = "Gateway to the Savage Frontier",
    .fingerprint =
        "0222834b801d9bae16b50ede0b1e738be5aa4803440980915081a1e5cfca5c00",
    .dgroup_paragraphs = 0x4C7,
    .screen_paragraph = 0x00FE,
    .roster_draw_offset = 0x002A,
    .screen_composer_offset = 0x00CF,
    .key_pending_entry = 0x05B4,  // in the keys' overlay
    .key_read_entry = 0x010E,     // in the keys' overlay
    .clear_region_entry = 0x1425,
    .clear_screen_entry = 0x15D1,
    .draw_frame_entry = {},
    .draw_string_entry = 0x15A9,
    .command_bar_entry = 0x118A,
    .roster_drawn_return = {},
    .titles_overlay = gateway_to_the_savage_frontier_modules::titles,
    .interpreter_overlay = gateway_to_the_savage_frontier_modules::interpreter,
    .combat_overlay = gateway_to_the_savage_frontier_modules::combat,
    .aim_overlay = gateway_to_the_savage_frontier_modules::aim,
    .adventure_overlay = gateway_to_the_savage_frontier_modules::adventure,
    .camp_overlay = gateway_to_the_savage_frontier_modules::camp,
    .roster_overlay = gateway_to_the_savage_frontier_modules::roster,
    .slots_overlay = gateway_to_the_savage_frontier_modules::slots,
    .view_overlay = gateway_to_the_savage_frontier_modules::view,
    .menu_overlay = gateway_to_the_savage_frontier_modules::menu,
    .summary_overlay = gateway_to_the_savage_frontier_modules::summary,
    .text_overlay = gateway_to_the_savage_frontier_modules::text,
    .frames_overlay = gateway_to_the_savage_frontier_modules::frames,
    .keys_overlay = gateway_to_the_savage_frontier_modules::keys,
    .text_paragraph = 0x0157,
    .frames_paragraph = 0x0140,
    .temple_load_segment_at = 0x4B0,         // overlay 7
    .post_combat_load_segment_at = 0x4E0,    // overlay 8
    .shop_load_segment_at = 0x510,           // overlay 9
    .script_runner_load_segment_at = 0x540,  // overlay 10
    .rest_load_segment_at = 0xC80,           // overlay 26
    .appraise_load_segment_at = 0xCC0,       // overlay 27
    .death_load_segment_at = 0x1300,         // overlay 37
    .menu_key_read_call = 0x145B,
    .menu_local_bar = 0x7C,
    .menu_bar_capacity = 80,
    .pick_list_bar_return = 0x2152,
    .selection_colour = 0x0F,
    .area_bar_call = {},
    .area_bar_return = {},
    .view_bar_call = 0x097F,
    .view_bar_return = 0x0984,
    .move_bar_return = 0x09F8,
    .data_game_mode = 0x5D8A,
    .mode_camp = 2,
    .mode_travel = {},
    .mode_adventure = 3,
    .mode_combat = 4,
    .data_view_kind = {},
    .view_kind_grid = {},
    .view_kind_first_overland = {},
    .view_kind_last_overland = {},
    .data_in_transition = 0xA246,
    .data_disk_number = 0x6B4E,
    .data_area_id = 0x9E86,
    .data_party_x = 0x8500,
    .data_party_y = 0x8501,
    .data_party_facing = 0x8502,
    .data_wall_set = 0x8502,
    .data_map_pointer = 0x84F6,
    .data_area_record = 0x5D68,
    .area_overland_column = {},
    .area_overland_row = {},
    .area_geometry_block = 0x18A,
    .area_shown_in_3d = 0x1CC,
    .area_shown_column = {},
    .area_shown_row = {},
    .area_shown_turn = {},
    .area_level = {},
    .data_area_bar = {},
    .data_view_bar = 0x04B0,
    .data_current_member = 0x77C0,
    .data_roster_head = 0x77C4,
    .data_bar_highlight = 0x858E,
    .data_key_pushback = {},
    .data_keys_held = 0x178C,
    .data_held_key = 0x5B7E,
    .data_font_pointer = 0x784E,
    .data_view_column_bias = {},
    .data_sound_busy = {},
    .record_next = 0x189,
    .record_status = 0x195,
    .record_held = 0x196,
    .record_side = 0x197,
    .record_hit_points = 0x1A4,
};

/// The overlay modules of Treasures of the Savage Frontier (PC release).
/// Numbers count its stub records from one.
namespace treasures_modules {

/// Overlay 1: the title pictures.
inline constexpr seam_module titles{
    .file = "GAME.OVR",
    .file_offset = 8,
    .length = 781,
    .digest =
        "757f2331a07b09f68ba60eedd94216fa8c3fc190e0e209b66fe0b5d8c826b523",
    .load_segment_at = 0x410};

/// Overlay 2: the script interpreter.
inline constexpr seam_module interpreter{
    .file = "GAME.OVR",
    .file_offset = 889,
    .length = 13711,
    .digest =
        "5f985a3a56c37d8f8a8e3e6f4252cbf69790a2080d492c1522fecb4392dfa191",
    .load_segment_at = 0x440};

/// Overlay 10: the fight's round loop and its end check.
inline constexpr seam_module combat{
    .file = "GAME.OVR",
    .file_offset = 36558,
    .length = 6269,
    .digest =
        "862f1caa0111636d1f51c6938b7dde2272fa3eb3be7c3d46708d21a64e4e8821",
    .load_segment_at = 0x630};

/// Overlay 22: aiming, attacking and moving in a fight.
inline constexpr seam_module aim{
    .file = "GAME.OVR",
    .file_offset = 157250,
    .length = 21107,
    .digest =
        "79507e283b051c9bf3e1b8884075e5f17278c76f14a6d1d3f82c25ed43d0cf7e",
    .load_segment_at = 0xBB0};

/// Overlay 13: the adventure screen's loop and its bars.
inline constexpr seam_module adventure{
    .file = "GAME.OVR",
    .file_offset = 59455,
    .length = 2052,
    .digest =
        "a7956e33114d7afba26993ec925a79bf789fee4864fb2a65fcd0ec146e7e0bf3",
    .load_segment_at = 0x6C0};

/// Overlay 16: the camp and its menus, Fix among them.
inline constexpr seam_module camp{
    .file = "GAME.OVR",
    .file_offset = 72031,
    .length = 12315,
    .digest =
        "8d7803666e50d4c1fa63d9af77db2ef1491269473a9d52747bff440df5d5f8a0",
    .load_segment_at = 0x750};

/// Overlay 19: the party menu and the character editor.
inline constexpr seam_module roster{
    .file = "GAME.OVR",
    .file_offset = 104308,
    .length = 23972,
    .digest =
        "c9fc1d1e706d408d44b0306b7c7105476488f8d3cb255e7b4f04134c724562c5",
    .load_segment_at = 0x840};

/// Overlay 18: saving and loading.
inline constexpr seam_module slots{
    .file = "GAME.OVR",
    .file_offset = 88462,
    .length = 14716,
    .digest =
        "bf3429168f01361af1f08bf99f72733bfb4d6dc893a758df1a34e34b98f2df9c",
    .load_segment_at = 0x7D0};

/// Overlay 23: the character sheet, the item list and the picker.
inline constexpr seam_module view{
    .file = "GAME.OVR",
    .file_offset = 179233,
    .length = 17712,
    .digest =
        "3fcbb38c73913353236cc6e9c0ba59b5608b8f123de7876a014d22b98874709f",
    .load_segment_at = 0xC40};

/// Overlay 28: the roster panel, the screen composer, the status
/// line and damage.
inline constexpr seam_module summary{
    .file = "GAME.OVR",
    .file_offset = 253149,
    .length = 17863,
    .digest =
        "40ce44e0a1450a6ab3b734e61040febe7ac9936475f87bf36b700a2afc26d358",
    .load_segment_at = 0x1060};

/// Overlay 31: the bar, the option table and the lists.
inline constexpr seam_module menu{
    .file = "GAME.OVR",
    .file_offset = 277134,
    .length = 10202,
    .digest =
        "9cb6003bfb25d618a8c13698c2fba068551b291cce1e8fdd9352ce9aef80a65c",
    .load_segment_at = 0x1220};

}  // namespace treasures_modules

/// Treasures of the Savage Frontier. Pools of Darkness' engine a version
/// on: the same area record of byte fields and the same bars. Its overland
/// is maps like any other, in the adventuring mode. Its lettering is a
/// picture a character, drawn over a picture of its paper
/// (`data_glyph_images`), so the facts of a font of bits are zero.
inline constexpr program_profile treasures_of_the_savage_frontier{
    .name = "Treasures of the Savage Frontier",
    .fingerprint =
        "50bc5fa7f04b611eb5446d02c2b4d5bfe76d35b34f2fb5c57a8cfce8f6a3e86f",
    .dgroup_paragraphs = 0xC3E,
    .screen_paragraph = 0x0105,
    .roster_draw_offset = 0x002F,
    .screen_composer_offset = 0x00DE,
    .key_pending_entry = 0x9A4B,
    .key_read_entry = 0x9A5D,
    .clear_region_entry = 0x187B,
    .clear_screen_entry = 0x71FD,
    .draw_frame_entry = {},
    .draw_string_entry = 0x6569,
    .command_bar_entry = 0x1244,
    .roster_drawn_return = {},
    .titles_overlay = treasures_modules::titles,
    .interpreter_overlay = treasures_modules::interpreter,
    .combat_overlay = treasures_modules::combat,
    .aim_overlay = treasures_modules::aim,
    .adventure_overlay = treasures_modules::adventure,
    .camp_overlay = treasures_modules::camp,
    .roster_overlay = treasures_modules::roster,
    .slots_overlay = treasures_modules::slots,
    .view_overlay = treasures_modules::view,
    .menu_overlay = treasures_modules::menu,
    .summary_overlay = treasures_modules::summary,
    .temple_load_segment_at = 0x500,         // overlay 6
    .post_combat_load_segment_at = 0x530,    // overlay 7
    .shop_load_segment_at = 0x560,           // overlay 8
    .script_runner_load_segment_at = 0x590,  // overlay 9
    .rest_load_segment_at = 0xCC0,           // overlay 24
    .appraise_load_segment_at = 0xCF0,       // overlay 25
    .death_load_segment_at = 0x1510,         // overlay 36
    .menu_key_read_call = 0x152D,
    .menu_local_bar = 0x26E,
    .menu_bar_capacity = 0xFF,
    .pick_list_bar_return = 0x234D,
    .selection_colour = 0x0E,
    .area_bar_call = {},
    .area_bar_return = {},
    .view_bar_call = 0x0323,
    .view_bar_return = 0x0328,
    .move_bar_return = 0x04D5,
    .data_game_mode = 0x7E24,
    .mode_camp = 2,
    .mode_travel = 3,
    .mode_adventure = 4,
    .mode_combat = 5,
    .data_view_kind = {},
    .view_kind_grid = {},
    .view_kind_first_overland = {},
    .view_kind_last_overland = {},
    .data_in_transition = 0x709D,
    .data_disk_number = {},
    .data_area_id = 0xBC76,
    .data_party_x = 0xA0C2,
    .data_party_y = 0xA0C3,
    .data_party_facing = 0xA0C4,
    .data_wall_set = 0xA0C4,
    .data_map_pointer = 0xA0B8,
    .data_area_record = 0x7E10,
    .area_fields_are_bytes = true,
    .area_overland_column = {},  // the party's own square (scene.cpp)
    .area_overland_row = {},
    .area_geometry_block = 0x12,
    .area_shown_in_3d = 0x21,
    .area_shown_column = {},
    .area_shown_row = {},
    .area_shown_turn = {},
    .area_level = {},
    .data_area_bar = {},
    .data_view_bar = 0x301C,
    .data_current_member = 0x9308,
    .data_roster_head = 0x930C,
    .data_bar_highlight = 0xA1CC,
    .data_key_pushback = 0xF2D1,
    .data_font_pointer = {},
    .data_view_column_bias = {},
    .data_sound_busy = {},
    .record_next = 0x1E3,
    .record_status = 0x1ED,
    .record_held = 0x1EE,
    .record_side = 0x1EF,
    .record_hit_points = 0x1FC,
    .data_glyph_images = 0x7032,
    .data_paper_image = 0x702E,
};

/// Every program with a profile.
[[nodiscard]] std::span<const program_profile* const>
program_profiles() noexcept;

/// The profile of the program image whose SHA-256 is `digest`, or null:
/// a program this build has no facts about.
[[nodiscard]] const program_profile* find_program_profile(
    const sha256_digest& digest) noexcept;

/// The fingerprints of the programs in `programs`, for a seam's
/// `fingerprints` (seam.h): a seam is available on the programs whose
/// facts it has, and on no other.
template <std::size_t N>
[[nodiscard]] constexpr std::array<std::string_view, N> fingerprints_of(
    const std::array<const program_profile*, N>& programs) noexcept {
  std::array<std::string_view, N> out{};
  for (std::size_t i = 0; i < N; ++i) {
    out[i] = programs[i]->fingerprint;
  }
  return out;
}

}  // namespace amberfolio::machine
