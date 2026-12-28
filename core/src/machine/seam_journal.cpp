// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal reader: PLAN.md §5 item 2's in-game half, M5-E4 (#175).
//
// A page of the player's own Adventurer's Journal, on the game's own
// screen, in the game's own glyphs — logged by the game when it cites an
// entry, and opened by the player when they want to read one.
//
// #174 built everything under this: a player's document located entry by
// entry, inflated, read once by an OCR engine and kept as text on their
// own machine (`docs/journal.md`). This is the one consumer that store
// was written for, and the entire distance between the two is one host
// service and one buffer (`journal.h`).
//
//
// The three decisions (docs/seams.md §8)
// --------------------------------------
//
// **Its surface is one command**, and half of what it does is not a key
// at all. When the game says to read an entry, the entry goes on the
// player's list with the moment it was named: that is the half nobody has
// to ask for, and it is why the citation watch is a point rather than a
// convenience. **What it does not do is open the entry** (M5-E4h, #346):
// the game's own narration is the signal that a note arrived, and the
// player reads it afterwards off `Notes` like any other entry.
//
// The other half is `Notes` itself, spliced onto the party's own command
// bar (#221) — **and it is the whole of the way in**. There was a key as
// well, F1, which opened a number prompt for an entry the game had not
// cited; it is gone, and the prompt with it. One screen, one way to
// reach it, and every key this seam takes is taken only while that screen
// is the thing on the glass.
//
// **Its points are addresses** — six, all in the resident image, and
// **not one of them is new to this tree**. Five are the automap's, for
// the same five reasons, and the sixth is the program's word-wrapping
// message box, which #232 is the run that found. That is worth saying out
// loud: an enhancement that adds no address is an enhancement that cannot
// be wrong about one.
//
// **What it refuses**: it declines when the data segment is not where the
// fact table says, and when the string a draw point was handed is not a
// Pascal string in memory it may read. It draws nothing at all unless the
// program is on a screen that has a party roster, and it opens nothing
// anywhere but off the party's own command bar: **"nothing" is the answer
// to "you have not ingested a journal", not a blank page** (#175).
//
//
// Where a page goes, and where the reader may open (M5-E4d #305, #346)
// ---------------------------------------------------------------------
//
// **A page has one size: the whole screen**, in the box the journal's own
// listing is drawn in — thirty-eight columns by twenty rows. There used
// to be a second, the roster-sized panel, because a citation opened an
// entry inside a script's own narration where a vendor or an event's NPC
// can be in the viewport and the program's screen composer is not a
// give-back that may be used. A citation no longer opens anything (#346),
// so the panel has no page to hold, and the reasoning that kept a poorer
// reader beside a better one has gone with it.
//
// A full screen needs the screen composer to put back what it covered,
// and the composer is safe on **one** precondition — that the party's own
// command-bar routine is the thing running, since that is the one place
// in the game where a vendor cannot be on the screen. `journal_state`'s
// `bar_live()` is that precondition, set and cleared at the two points
// this seam already has at that routine's call sites.
//
// So **the reader opens only where its screen can be given back**, and
// that needs no rule of its own: `Notes` is a command on the party's own
// bar, so a player can only choose it while that routine is the live one.
// The rule and the way in are the same fact.
//
// **The panel is gone with the page that used it**, and so is everything
// that drew into it: this seam rasterizes nothing any more, reads no
// font, and touches the EGA's own registers for one thing only — the
// picture on a page (`blit_art()`). Every word it shows is drawn by the
// program's own frame drawer and string drawer, out of the program's own
// glyphs, which is what "in the game's own font" has to mean to be worth
// claiming.
//
// **Both of the things this seam draws take the whole screen** — the
// listing and a page — so the reader is modal over the automap: while it
// is open the map does not draw (one condition in `seam_automap.cpp`),
// and the map is drawn again when the entry is put away. That last part
// is one call and not a coincidence (M5-E4g, #332):
// a give-back paints through the program's own routines, and a batch of
// calls into the program is offered no points at all, so the two points
// the automap watches its cells with cannot see it happen. Both
// the give-back below tells it (`automap_state::note_panel_painted_over()`),
// and that is the whole of what the two seams say to each other; either
// still works with the other switched off.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// Addresses and a format description, which is the direction
// CONTRIBUTING.md allows. Not a byte of the program is reproduced here,
// and — this is the part that matters for a *reader* — not a word of the
// program's text either. The citation watch matches a shape, not a
// sentence: the word a numbered section of the document is called by —
// entry, tale, proclamation, each with its plural — and a number after it
// in the notation that section is numbered in (`journal_citations_in()`,
// journal.h).
//
// **Every word of the program's narration goes through one routine**, and
// it is not the one that draws a string at a cell. The message panel is
// drawn by a word-wrapping *box*: one far pointer to a Pascal string, a
// flag saying whether to home the cursor and clear the box first, a
// colour, and the box's four cells. The script's every PRINT ends there,
// the number form and the string form alike, so watching it is watching
// the narration itself rather than a routine that happens to be nearby.
//
// That is #232's finding, and it cost a driven run to learn: the watch
// used to be on the string drawer — a column, a row, a colour and a far
// Pascal string, the routine the Encamp Fix calls to write its report —
// and on the real program that routine draws the credits, the menus and
// the position line at the top of the viewport, and **not one word of the
// story**. A tour of the city that ends at the city hall with four
// proclamations named in one sentence produced no citation at all, and
// the reason was the address rather than the pattern.
//
// **A citation may arrive in two pieces**, and the box says so itself.
// The script prints a sentence as one operand and the number it cites as
// the next, appended with no space at all, so the box is called twice:
// once with the flag set, which is the message beginning, and once
// without, which is the rest of it. The watch keeps a rolling window of
// what has been drawn and empties it when the flag says a new message has
// begun (journal.h), which is the program's own message boundary rather
// than a guess about one.
//
// Everything else — the two keyboard entries, the two clears, the roster
// drawer and its return — is the profile's (program_profile.h), where the
// automap reads them too.
//
//
// The keys, and the fact that none of them is a key of its own
// -------------------------------------------------------------
//
// **With the reader down this seam claims nothing.** Not one keystroke,
// on any screen, ever. That is new (#346) and it is worth stating as the
// first fact about the keys rather than the last: there used to be F1,
// taken out of the BIOS buffer at 40:1Eh on every screen with a party
// roster, and defended at length on the grounds that a function key has
// no character and so cannot be a command on any of this program's bars.
// The defence was sound and the key is still gone, because the reader is
// opened by a **word on the program's own bar** and a second way in is a
// second thing to learn, a second thing to document and a second thing to
// be wrong about.
//
// Everything below is claimed **only while the reader is the thing on the
// screen**, which is the modal claim the automap's roster-cursor keys
// already make: Escape closes, Backspace goes a screenful back, Return
// opens the row the listing's cursor is on.
//
// **Anything that covers the whole screen takes every key there is**, and
// that is the listing and a page (#305). The program's own command bar
// goes on running underneath either — that is the very reason either may
// be full-screen — so a key this seam left alone chose a command, or
// walked the party, on a screen nobody could see, and the program then
// painted its own bar and status line back over the journal to prove it.
// Nothing reaches the program while one is up.
//
// **So a full screen has a bar of its own** (M5-E4f, #317), and it is the
// same bar on both of them: `NEXT`, `PREV`, `EXIT`, on row `0x18`, which
// is the screen's last and the row this game draws every bar it has on.
// Three words and their first letters, because that is the only way this
// program is driven — `EXIT`, `LOOK`, `ENCAMP`, `AREA` — and because the
// two commands this enhancement had already added were spliced onto the
// program's own bars in order to look like the rest of them. The reader
// named the keys it wanted pressed before that, which is not something
// this program has ever asked anybody to read.
//
// **And it is laid out and painted the way the program's own bars are**
// (#329, #330), which took two goes and a person looking at it. It was
// indented by one and spaced by three, where every bar this game draws
// starts at column zero and puts one space between its commands; and it
// was drawn in one call in the bright, where every bar this game draws
// paints the **initial white and the tail green** - which is how a player
// is told which key picks which command, and why the program's own bars
// are stored mixed case, `Look`, `Encamp`, `Search`. A seam cannot borrow
// that rule, because it lives in the program's drawer and one call is one
// colour, so the bar is four calls now: the whole row in the green, then
// the three initials over it in the bright (`draw_the_bar()`).
//
// Escape closes from anywhere, whatever the bar says, because it costs
// nothing and somebody will press it. A page opened from a row of the
// listing goes back to the listing rather than out, so a person reading
// several entries stays in the journal.
//
// **The bar answers the bar keys when `modern-controls` is on** (#471,
// #473). The program's menu-bar routine never sees a key pressed at this
// bar, so the seam's point there cannot step it; the reader keeps a
// highlight of its own in `journal_state` (`bar_word()`, `bar_focus()`) and
// takes Left and Right to step it and Return to take the lit command,
// asking the engine whether `modern-controls` is on. A page's bar is lit
// from its first draw; the listing's is lit by the first Left or Right,
// because Return there already opens a row. The lit word is a block in the
// program's selection colour (yellow on the baseline, white on Curse) with
// its key letter a white one (#483), a bar of one word included: its word
// is what Return takes. With the seam off none of it exists.
//
// **The listing is twenty rows and pages rather than scrolls** (M5-E4e,
// #318 and #319). It filled ten rows of a twenty-row box on a reason that
// belonged to a version of it that painted in one batch; and it slid its
// window one row at a time, which is the one thing on this screen that
// could not have been in a 1988 program — every long list this game draws
// itself is replaced, never scrolled. So the screenful on the screen is
// the cursor's own page, `NEXT` and `PREV` replace it whole, and nothing
// slides. The cursor stays, because it is what `Return` opens.
//
//
// The entries that are pictures (#328)
// ------------------------------------
//
// Several of a journal's entries are drawings, and an OCR engine reads
// every word on such a page — which is the heading and a one-line
// caption. So the reader showed two lines and nineteen blank rows.
//
// A picture is reduced once, at ingestion, on the player's own machine
// (`hosts/common/.../journal_picture.h`), and kept in their own store; it
// crosses into this seam through a host service of its own,
// `journal_art`, into a buffer in `journal.h` on the same terms the
// entry's text crosses on. What arrives is **levels and not colours** —
// four tones — because tone is the whole of what one hue of ink on paper
// carries, and because the palette this program has installed is a fact
// about a running machine that an ingestion cannot know. `art_ramp`
// below is where a level becomes an index, and it is the knob.
//
// **A picture is a page of the entry**, after its text pages, in printed
// order: the caption is the text and the drawing follows it on the
// printed page, so `NEXT` walks from one into the other and `PREV` walks
// back. No new key, no new mode, and the paging #319 built already says
// which page a reader is on.
//
// It is drawn once, whole, because a page has one size (#346). The screen
// is the program's own box and there is no buffer of this seam's behind
// it, so a picture is plane surgery straight into the box's interior, in
// the arrival *after* the one that had the program draw the frame,
// because a handler's own writes land before a batch does. It used to be
// drawn twice over, halved into the panel as well, and one stored picture
// served both shapes; there is one shape now and the reduction has gone.
//
//
// The fidelity claim, stated for this seam (docs/seams.md §8.5)
// -------------------------------------------------------------
//
//   **On, with the reader never opened, a run is byte for byte the run
//   with the seam off, up to the party's own bar being drawn.** Every
//   point reads and none of them writes: no keystroke is claimed because
//   none is there to claim, no port is written, no pixel is drawn, and
//   everything the seam learns — a citation included — goes into
//   `machine::journal()`, which is not machine state (`journal.h`).
//
// The second sentence used to be narrower than the automap's, because a
// citation opened the reader with nobody having asked and from that
// moment the run was a run with a panel on its screen. It is not narrower
// any more (#346): a citation writes a line into `machine::journal()`,
// which is not machine state, and draws nothing. **Nothing this seam does
// reaches the machine until the player picks `Notes` off the bar or
// presses F1 at it.** The bar splice is what keeps this seam a `contrast`
// rather than an `identical` (`docs/seams.md` §7), and it is the whole of
// what is left.
//
// Both are tests (`tests/core/machine/seam_journal_test.cpp`).
//
//
// What it is not yet, at the point of definition (docs/seams.md §8.5)
// -------------------------------------------------------------------
//
//   * **Of the three citation shapes this watch answers, one is a
//     measured sentence and two are the pattern's own word** (#270).
//     What has been opened at a real citation is the city hall's four
//     proclamations — a Roman numeral after the section's own word. The
//     **entry** and **tale** forms have never been read off the program,
//     and that is exactly the state #232 caught wrong once already: the
//     shape wanted a decimal number where the game writes numerals, and
//     it took a driven run rather than a test to find out.
//     `docs/journal.md` §7 carries the same sentence.
//   * **The rows the test plan's phases 1, 3 and 4 left owed** are #270
//     as well, each named there by its matrix ID: NOT-9, because the
//     give-back is checked in one of the three screen modes; RDR-11's
//     two-store comparison; RDR-12 and NOT-11's cross-host `cmp`; and
//     CIT-6, where it is the plan that wants correcting rather than a
//     run.
//   * **The half of this on the other side of `docs/journal.md` §9's
//     door has never been run by a person** (#236, on the list #274 keeps). The text this
//     reader draws is handed to it by a host, and the two paths that
//     produce it for a player — the dev page's journal panel in a real
//     browser, and the desktop's shipping OCR path, which runs the
//     player's *own* installed engine as a program — are exercised by
//     nothing but a fixture engine in CI. This seam cannot be wrong
//     about them, and cannot vouch for them either.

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
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "seam_builtin.h"
#include "seam_key_read.h"
#include "seam_pixels.h"

namespace amberfolio::machine {
namespace {

// ---------------------------------------------------------------------------
// The facts
// ---------------------------------------------------------------------------

/// A space, the keystroke that makes the menu-bar routine return without
/// choosing anything on the first three programs: the routine answers a
/// space by ending, and the loop above it answers a letter it does not
/// recognise by going round again.
constexpr std::uint8_t key_space_scan = 0x39;
constexpr std::uint8_t key_space_ascii = 0x20;

/// One program's facts, the ones this seam alone acts on; the ones other
/// files act on too are its `profile` (program_profile.h). Every handler
/// below is handed the row of the program it is running on, and the
/// definition names each program's points (#555).
struct journal_facts {
  const program_profile& profile;

  /// **The message box**, as an offset from the image segment, in the
  /// resident image: the routine every word of a script's narration goes
  /// through (#232).
  std::uint16_t message_box_entry;

  /// The message box's frame at its entry: the far return address on top,
  /// then the arguments with the first of them nearest SP — the string,
  /// then the flag that says to home the cursor and clear the box, then
  /// the colour, then the box's own four cells. Only the first three are
  /// wanted here; the colour and the cells were read on the run that found
  /// the address and are what identified it as the message panel's own
  /// box, which is why they are named and not taken.
  std::uint16_t box_frame_string_offset;
  std::uint16_t box_frame_string_segment;
  std::uint16_t box_frame_clear;

  /// Whether the flag is read as a byte rather than a word. A caller that
  /// pushes the flag as `mov al, n` and `push ax` hands the routine a word
  /// whose high byte is whatever AH held, and a routine that reads the
  /// flag as a byte never looks at it; so a seam that read the word would
  /// see a boundary the program did not.
  bool box_clear_is_byte;

  /// Where the adventuring loop keeps the menu-bar routine's out-parameter,
  /// below its own frame pointer. Zero means "a letter was selected off
  /// the bar", which is the only case this seam has any business in:
  /// anything else is a movement key or a key the routine handled itself.
  std::uint16_t frame_out_flag;

  /// **The frame the reader's screen is drawn in**, on a program that has
  /// no frame drawer taking a box and a title: its one fixed outer frame,
  /// as an offset from the image base, a routine that takes nothing,
  /// clears the box's interior and draws the border around it. The title
  /// is then one more line through the string drawer, centred on the
  /// box's top row the way a titled frame centres it. Zero on a program
  /// whose frame drawer is the profile's `draw_frame_entry`, which is
  /// handed the box and the title and clears nothing.
  std::uint16_t outer_frame_entry;

  /// Whether the string drawer takes a **background colour** as well, a
  /// word pushed between the colour and the string. A program whose
  /// drawer takes one is handed black, the ground every line this reader
  /// draws sits on.
  bool string_takes_background;

  /// Whether the outer frame takes **one word** its callers push, which it
  /// never reads and cleans up itself. Handed `1`, as nearly every one of
  /// the program's own callers hands it.
  bool outer_frame_takes_word;

  /// **`Notes` in another command's place on the party's bar** (#609), on
  /// a program whose bar has no room for a word more and is not a string
  /// in the data segment: written into the menu-bar routine's own copy of
  /// the bar once the routine has cut that copy into its groups, over the
  /// group whose command letter is `bar_word_replaced`.
  /// `menu_groups_parsed` is the instruction after that cut, in the menu
  /// overlay; `menu_group_table` is how far below the routine's `BP` the
  /// table of groups begins: the group count at
  /// `BP - menu_group_table + 1`, and group `n`'s first and last character
  /// at `BP - menu_group_table + 2n` and the byte after. Zero on a program
  /// whose bar has room, where `Notes` goes into the loop's own string
  /// before the call.
  std::uint16_t menu_groups_parsed;
  std::uint16_t menu_group_table;
  std::uint8_t bar_word_replaced;

  /// The byte that says the program's overhead view is up, which the
  /// replaced command toggles: while it is set the bar is left the
  /// program's, so a seam switched on with the view up leaves the player
  /// the command that takes it down.
  std::uint16_t data_overhead_view;

  /// On a program whose key read first polls itself and then reads
  /// whatever the poll said (#609): the instruction after that poll's call,
  /// as an offset from the image base. A key this seam takes at that poll
  /// leaves the read about to wait inside the BIOS, so the read is handed
  /// the ignorable key at once (`seam_key_read.h`). Zero elsewhere.
  std::uint16_t read_poll_return;

  /// **A script command that is a citation** (Pools of Darkness): its call
  /// that prints the sentence, in the interpreter's module, and how far
  /// below the command's `BP` the entry number it was given is. The number
  /// is the entry, so nothing is read off the text, and the message box is
  /// not a point there. Zero on a program that cites in its narration.
  std::uint16_t citation_call{};
  std::uint16_t citation_number{};

  /// On a program whose bar routine answers a letter with a **word's
  /// number** (Pools of Darkness): the table it looks the letter up in,
  /// `menu_answer_entries` pairs of a number and a letter that the loop
  /// fills before every call; the byte that is non-zero when the answer is
  /// a key and not a word, in the data segment rather than the loop's
  /// frame; and the number `Notes` is given, one the loop has no command
  /// for. Zero where the routine answers with the letter.
  std::uint16_t data_menu_answers{};
  std::uint16_t data_menu_out_flag{};
  std::uint8_t notes_answer{};

  /// The key that makes the menu-bar routine return without choosing
  /// anything, for the give-back (`give_the_screen_back()`).
  std::uint8_t bar_return_scan{key_space_scan};
  std::uint8_t bar_return_ascii{key_space_ascii};

  /// The word the outer frame is handed. Death Knights of Krynn's reads
  /// it, one of three shapes, and the reader's box is the first.
  std::uint16_t outer_frame_word{1};
};

/// The largest entry number a citation command is given, a byte's.
constexpr std::uint16_t largest_entry = 0xFF;

/// The pairs in `journal_facts::data_menu_answers`.
constexpr unsigned menu_answer_entries = 20;

/// Pool of Radiance, the baseline edition. Five of the resident points are
/// the profile's, and the automap's points too, so those have been reached
/// on a driven run of the real program since before this file existed;
/// the sixth is the message box, and #232 is the run that reached it.
constexpr journal_facts pool_of_radiance_journal{
    .profile = pool_of_radiance,
    .message_box_entry = 0x77F8,
    .box_frame_string_offset = 4,
    .box_frame_string_segment = 6,
    .box_frame_clear = 8,
    .box_clear_is_byte = false,
    .frame_out_flag = 0x04,
    .outer_frame_entry = 0,
    .string_takes_background = false,
    .outer_frame_takes_word = false,
    .menu_groups_parsed = 0,
    .menu_group_table = 0,
    .bar_word_replaced = 0,
    .data_overhead_view = 0,
    .read_poll_return = 0};

/// Curse of the Azure Bonds (#555). Its narration goes through a message
/// box of the same shape: the far pointer to a Pascal string at SP+4 and
/// SP+6, and the flag that homes the cursor and clears the box at SP+8.
/// **The flag is a byte here**: the routine compares the byte, and the
/// script's print command pushes it as `mov al, n` and `push ax` with AH
/// left over from whatever came before. A number the script prints is
/// turned into its digits and handed to the same routine with the flag
/// clear, so a citation can arrive in two pieces exactly as it does on
/// Pool of Radiance.
///
/// **`Notes` and the reader** are the same mechanism with this program's
/// facts. The party's bar is one call in the adventuring loop's module
/// (the profile's), whose out-parameter is at `BP-4`. **There is no frame
/// drawer that takes a box and a title**: the reader's box is the
/// program's fixed outer frame at image `0x1330` (`0133:0000`, the routine
/// every screen the composer draws begins with), which takes nothing,
/// clears rows 1 to `0x16` and columns 1 to `0x26` — the reader's own box —
/// and draws the border around them, and the title is a line through the
/// string drawer. The string drawer takes a background colour between the
/// colour and the string. The composer and the roster drawer are in an
/// overlay, so the give-back calls the composer through its stub entry
/// (the profile's paragraph and offset), and the roster's return is a
/// point in that overlay.
constexpr journal_facts curse_journal{.profile = curse_of_the_azure_bonds,
                                      .message_box_entry = 0x5178,
                                      .box_frame_string_offset = 4,
                                      .box_frame_string_segment = 6,
                                      .box_frame_clear = 8,
                                      .box_clear_is_byte = true,
                                      .frame_out_flag = 0x04,
                                      .outer_frame_entry = 0x1330,
                                      .string_takes_background = true,
                                      .outer_frame_takes_word = false,
                                      .menu_groups_parsed = 0,
                                      .menu_group_table = 0,
                                      .bar_word_replaced = 0,
                                      .data_overhead_view = 0,
                                      .read_poll_return = 0};

/// Curse's overlay 25, the party summary drawer and the screen composer
/// among others, and the drawer's `retf 4` in it: the automap's point at
/// the same place (`seam_automap.cpp`), where the roster is back on the
/// screen.
constexpr seam_module curse_summary_overlay{
    .file = "GAME.OVR",
    .file_offset = 226981,
    .length = 13331,
    .digest =
        "58601d3692c12e68081787f36ae1fccb5d24eb8488da8ce588a4318e03d2a6a6",
    .load_segment_at = 0x0EE0};
constexpr std::uint16_t curse_roster_drawn_return = 0x092E;

/// Secret of the Silver Blades (#609). The message box is the same routine
/// with the same frame, the flag a byte pushed as `mov al, n` and `push ax`
/// by the script's print command, so a citation goes on the log as it does
/// on Curse, and from there into the slot's sidecar.
///
/// **`Notes` does not fit on the party's bar beside the program's seven**:
/// thirty-eight characters, a constant of the adventuring loop's own
/// module copied to a stack temporary of exactly its length before every
/// call, and the menu-bar routine keeps forty. So **`Notes` takes `Area`'s
/// place**, decided by the maintainer (#609): in the menu-bar routine's
/// own forty-character copy of that bar, once the routine has cut it into
/// groups (`menu_groups_parsed`), the second group's word becomes `Notes`
/// and every group after it begins and ends one character on. The count
/// of groups and their numbering are the program's, so the highlight
/// means the same word on both bars but for that one. `A` is then none of
/// the bar's commands, and the overhead view it toggled is not reachable
/// with this seam on, as it is not under the first two programs' move
/// mode (`seam_move_mode.cpp`); the automap is the overhead view. With
/// that view already up (`data_overhead_view`, the byte `A` toggles) the
/// bar is left the program's. The move mode's bar, `Exit`, is the
/// program's.
///
/// The outer frame is Curse's, at image `0x19D0` (`019D:0000`), clearing
/// rows 1 to `0x16` and columns 1 to `0x26`, and takes one word it never
/// reads. The key read polls before it reads (`read_poll_return`).
constexpr journal_facts secret_journal{.profile = secret_of_the_silver_blades,
                                       .message_box_entry = 0x58B9,
                                       .box_frame_string_offset = 4,
                                       .box_frame_string_segment = 6,
                                       .box_frame_clear = 8,
                                       .box_clear_is_byte = true,
                                       .frame_out_flag = 0x04,
                                       .outer_frame_entry = 0x19D0,
                                       .string_takes_background = true,
                                       .outer_frame_takes_word = true,
                                       .menu_groups_parsed = 0x0426,
                                       .menu_group_table = 0x93,
                                       .bar_word_replaced = 'A',
                                       .data_overhead_view = 0x89D6,
                                       .read_poll_return = 0x7144};

/// Secret's overlay 27 (the profile's `summary_overlay`): the roster
/// drawer's `retf 4` and the `retf 6` of its one-row redraw, which the
/// party's bar calls for a roster step and which clears the row after the
/// party through the region clear (the automap's two points there).
constexpr std::uint16_t secret_roster_drawn_return = 0x0984;
constexpr std::uint16_t secret_roster_row_return = 0x0B17;

/// Pools of Darkness. **A citation is a script command of its own**
/// (opcode `0x1F`, `citation_call`): it is given the entry's number, prints
/// a sentence it builds from it, and waits for a key. No script cites an
/// entry in its narration, so the message box is no point.
///
/// **`Notes` takes `Area`'s place** as on Secret of the Silver Blades, on
/// a bar of the same seven words. The routine keeps the visible bar in a
/// string of its own that is not bounded at forty, the screen's width, and
/// answers a letter with a word's number out of a table in the data
/// segment, so `Area`'s entry there becomes `Notes`' as well
/// (`data_menu_answers`): the loop's own numbers are 0 to 6. The table is
/// filled again before every call, so nothing is owed for it.
///
/// **A space does not end this bar**: Escape does, and the loop answers it
/// by drawing the current member's row, the status line and the bar again.
constexpr journal_facts pools_journal{.profile = pools_of_darkness,
                                      .message_box_entry = 0,
                                      .box_frame_string_offset = 0,
                                      .box_frame_string_segment = 0,
                                      .box_frame_clear = 0,
                                      .box_clear_is_byte = false,
                                      .frame_out_flag = 0,
                                      .outer_frame_entry = 0x14F4,
                                      .string_takes_background = true,
                                      .outer_frame_takes_word = true,
                                      .menu_groups_parsed = 0x1099,
                                      .menu_group_table = 0x17B,
                                      .bar_word_replaced = 'A',
                                      .data_overhead_view = 0xA9F2,
                                      .read_poll_return = 0x6897,
                                      .citation_call = 0x247B,
                                      .citation_number = 0x103,
                                      .data_menu_answers = 0xAB0E,
                                      .data_menu_out_flag = 0xAAE6,
                                      .notes_answer = 7,
                                      .bar_return_scan = 0x01,
                                      .bar_return_ascii = 0x1B};

/// Pools' overlay 25 (the profile's `summary_overlay`): the roster
/// drawer's return and its one-row redraw's, the automap's two points
/// there.
constexpr std::uint16_t pools_roster_drawn_return = 0x0984;
constexpr std::uint16_t pools_roster_row_return = 0x0B1C;

/// Death Knights of Krynn. Pools of Darkness' citation command, bar and
/// table of answers at its own addresses. Its outer frame draws one of three
/// shapes by the word it is handed; zero is the reader's box, the border
/// round rows 1 to `0x16`.
constexpr journal_facts knights_journal{.profile = death_knights_of_krynn,
                                        .message_box_entry = 0,
                                        .box_frame_string_offset = 0,
                                        .box_frame_string_segment = 0,
                                        .box_frame_clear = 0,
                                        .box_clear_is_byte = false,
                                        .frame_out_flag = 0,
                                        .outer_frame_entry = 0x10F0,
                                        .string_takes_background = true,
                                        .outer_frame_takes_word = true,
                                        .menu_groups_parsed = 0x0FAB,
                                        .menu_group_table = 0x16A,
                                        .bar_word_replaced = 'A',
                                        .data_overhead_view = 0xC072,
                                        .read_poll_return = 0x6C94,
                                        .citation_call = 0x281D,
                                        .citation_number = 0x103,
                                        .data_menu_answers = 0xC120,
                                        .data_menu_out_flag = 0xC0F8,
                                        .notes_answer = 7,
                                        .bar_return_scan = 0x01,
                                        .bar_return_ascii = 0x1B,
                                        .outer_frame_word = 0};

/// Knights' overlay 25 (the profile's `summary_overlay`): the same two.
constexpr std::uint16_t knights_roster_drawn_return = 0x0956;
constexpr std::uint16_t knights_roster_row_return = 0x0AEF;

constexpr auto journal_binaries = fingerprints_of(std::array{
    &pool_of_radiance, &curse_of_the_azure_bonds, &secret_of_the_silver_blades,
    &pools_of_darkness, &death_knights_of_krynn});

/// The longest Pascal string there can be, which is what the box takes.
constexpr std::size_t longest_message = 255;

// The box-region clear is called as well as watched: the box is cleared
// before the frame goes over it, because the frame drawer draws only its
// own border and title. The game mode, the keyboard pushback slot, the bar
// highlight and the adventuring screen's two bars are the profile's.

// ---------------------------------------------------------------------------
// The page
// ---------------------------------------------------------------------------

/// The program's own character cell, which is what every number below is
/// counted in. **This seam rasterizes nothing any more** (#346, #347):
/// the program draws every word the reader shows, out of its own frame
/// drawer and its own string drawer, so the font is the program's affair
/// and this file never reads it.
constexpr int glyph_rows = 8;
constexpr int glyph_columns = 8;

/// How many pages of one entry the reader will count to.
///
/// **Not derived from a full page**, which is why it did not move when a
/// page grew from 264 characters to 760 (#305) or when the smaller shape
/// went (#346). What it bounds is the *walk* over a four-kilobyte buffer,
/// and the fewest characters a page can hold is one to a line — twenty of
/// them — so the walk's real worst case is 205 pages, which is not a
/// number a reader would ever count to. Sixty-four is past any entry a
/// printed journal holds and stops a pathological buffer from being
/// walked for ever.
constexpr unsigned reader_max_pages = 64;

/// The colours, which are the program's own: the title in the yellow it
/// highlights with and the body in the green it writes messages in.
constexpr std::uint8_t colour_black = 0;
constexpr std::uint8_t colour_body = 10;
constexpr std::uint8_t colour_title = 14;

/// **The ramp**: which palette index each of a stored picture's four
/// levels is drawn in (#328).
///
/// A picture crosses as *tone* and never as colour, for the reason
/// `machine/journal.h` gives at length: the drawings are one hue of ink
/// on paper, and the palette the program has installed is a fact about a
/// running machine that an ingestion cannot know. So the choice of index
/// is made here, where the rest of this reader's colours are chosen, and
/// **it is a knob**: changing it re-draws every player's pictures and
/// invalidates nobody's ingestion, which is the same arrangement
/// `explored_reveal_radius` has with the automap's sidecar.
///
/// Ink first, because level zero is the darkest sample and a page is
/// drawn on a *black* ground — so the most ink becomes the brightest
/// index and the paper becomes the ground itself. Four greys of the
/// sixteen: the program's own bright, its grey, its dark grey, and
/// black.
///
/// **Nobody has looked at one of these on a display** (`docs/journal.md`
/// §11.2), and #263 and #299 are two recorded instances of exactly that
/// gap producing the wrong answer twice. This is the first thing to
/// change when somebody does.
constexpr std::array<std::uint8_t, journal_art_levels> art_ramp{15, 7, 8,
                                                                colour_black};
static_assert(art_ramp[journal_art_paper] == colour_black,
              "paper is the page's own ground and is drawn as nothing");

// ---------------------------------------------------------------------------
// The command on the adventuring bar (M5-E4a, #221)
// ---------------------------------------------------------------------------
//
// **The one way into this reader**, and since #346 the only one. A key
// opened it before, and what a key is not is *discoverable*: a player
// looking at the adventuring screen sees six commands on a bar and no
// reason to believe a seventh exists. The game's own answer to "how do I
// do a thing" is a word on the bar, so the journal has one, and now it
// has nothing else.
//
// This is `docs/seams.md` §3's mechanism and `seam_encamp_fix.cpp` is the
// worked example: the bars are Pascal strings in the data segment, handed
// to the program's own menu-bar input routine, and a seam that splices
// characters in before the bar goes out - and takes them back out when
// the routine returns - has added a command **the program draws**, in its
// own font and highlighting, and hands back like any other.
//
// Three rules go with it, and all three are facts here rather than hopes:
//
//  * **check the room.** The slot is a Pascal `string[40]`. The two bars
//    are thirty-three and twenty-seven characters, so six more fit on
//    either; the splice refuses rather than overruns when handed anything
//    else.
//  * **add a letter the program does not use.** The routine's command
//    letters are an *upper case only* class, and both bars are mixed
//    case - which is why each word draws with a large initial and a small
//    remainder. So the letters that select are the six initials, and the
//    `n` in the fourth word is lower case and selects nothing. `N` is
//    unreachable on both authentic bars.
//  * **splice, never compose.** Nothing below reads a word of the
//    program's bar or reproduces one. The item is this file's own six
//    characters, appended after the string's last, and the leading space
//    is its own separator - which is less than the Fix has to know, since
//    appending does not even have to find one.
//
// **The casing is not a preference.** One capital and a lower-case tail,
// exactly as `Fix` is. An all-caps item would make `O T E S` command
// letters too, and the routine's key scan does not stop at its first
// match - the *last* one wins - so a spliced capital `E` would quietly
// steal the fourth command.

// The adventuring loop's module, its two calls into the menu-bar routine
// and the party's own two command bars are the profile's. The bars are why
// a `Notes` command appears on the party's screen and on nobody's shop:
// every other bar in the game is a copy built on the stack (M5-E2d).

/// The capacity of the slot either bar sits in: a Pascal `string[40]`, a
/// length byte and forty characters, which is also the width of the
/// screen in characters.
constexpr std::uint8_t menu_bar_capacity = 40;

// Where the loop keeps the routine's out-parameter is each program's
// (`journal_facts::frame_out_flag`).

// --- The journal's own screen (M5-E4b, #222) -------------------------------
//
// **Drawn by the program, not by this seam.** The game has a
// bordered-window drawer that every Gold Box screen is made of, and a
// string drawer, and calling those two is how this screen gets the game's
// own border art, the game's own colours and the game's own lettering
// without this file knowing what any of them look like. Since #305 a page
// of an entry is made of the same two, in the same box, and since #346
// they are the only two: the plane surgery this seam used to do for a
// panel it could draw twelve rows of text in has gone with the panel.
//
// **And it is given back by the program too.** A screen this size needs a
// way to restore everything it covered, and there is exactly one: the
// routine the program itself calls to compose the adventuring screen. It
// takes no arguments
// and repaints the viewport, the status line and the roster.
//
// M5-E2d is why that is safe *here* and was not before. Closing a panel
// through the program's screen composer painted the 3D view over a vendor
// the player was talking to. The listing has one way in — the party's own
// command bar (#221) — and the general rule that way in is an instance of
// is `bar_live()`: the composer may be used exactly while the party's own
// menu-bar routine is the thing running.
//
// The composer, its paragraph and the frame and string drawers are the
// profile's. **The composer is not the routine that *enters* the
// adventuring screen**, which is what this seam called first and what
// #175's teardown got wrong. That one sets the mode byte to the alternate
// adventuring screen whether or not the player was on it, and it draws the
// bottom panel alone - so the outer frame, the viewport box and its
// ornaments never came back, and whatever this screen had drawn above the
// panel stayed on the glass. The composer is the routine the program
// itself calls on the way out of every full-screen view it has, and it
// repaints all of them.

/// The screen, in the character cells the frame drawer counts in: the
/// interior, because **the drawer's border falls outside the rectangle
/// on all four sides**. A box of (left, top, right, bottom) puts its
/// horizontal runs on rows `top - 1` and `bottom + 1` and its two
/// vertical runs in columns `left - 1` and `right + 1`, and the cells
/// named are what is left for a title and for text.
///
/// So the widest a full screen can be is one in and one up from the
/// edges, which is the camp panel's own rectangle in
/// `seam_encamp_fix.cpp` and is where these numbers now come from. The
/// first version of this screen asked for the whole of it — column zero
/// to column `0x27`, and a bottom of `0x17` — and got both of the
/// defects a person looking at it reported:
///
///   * **The corners were busted.** A vertical run in column `-1` or
///     column `0x28` is not clipped: the video window is row-major and
///     eight pixels to a byte, so the byte before a scanline's first is
///     the *previous* scanline's last. The left border came out at the
///     right-hand edge one pixel row high and the right border at the
///     left-hand edge one pixel row low — which is why the two chains
///     were two pixel rows out of phase with each other, and why each
///     showed only one of its two end caps.
///   * **The way out sat on the border.** A bottom of `0x17` puts the
///     lower run on row `0x18`, and row `0x18` is the screen's last —
///     the row every bar in this game is drawn on and the row this
///     screen puts `EXIT` on. One row up is `0x16`, which leaves the
///     border on `0x17` and the whole of the bottom row to the way out.
///
/// The top is row one and not row zero, and that one is not new. The
/// frame puts its title on the box top row itself rather than on the
/// border, so a box that started at zero would have its border above
/// the screen and its title clipped by the edge - which is exactly what
/// the first driven attempt looked like.
constexpr std::uint16_t list_frame_left = 1;
constexpr std::uint16_t list_frame_top = 1;
constexpr std::uint16_t list_frame_right = 0x26;
constexpr std::uint16_t list_frame_bottom = 0x16;
constexpr std::uint16_t list_frame_style = 0;

/// The colours: the game's own bright for a title and a highlighted line,
/// its own green for the rest. The same pair the reader's panel uses, so
/// the two halves of this enhancement look like one thing.
constexpr std::uint16_t list_title_colour = 0x0F;
constexpr std::uint16_t list_row_colour = 0x0A;

/// The row the cursor is on is a selection the player moves, and is a
/// block in the program's selection colour while `modern-controls` is on
/// (#453, #483: the profile's `selection_colour`, yellow on the baseline and
/// white on Curse, and `selection_mark` for the block), the program's
/// bright otherwise.
[[nodiscard]] std::uint16_t selected_colour(const journal_facts& f) {
  return static_cast<std::uint16_t>(f.profile.selection_colour |
                                    selection_mark);
}

[[nodiscard]] std::uint16_t list_cursor_colour(const journal_facts& f,
                                               const machine& box) {
  return modern_controls_on(box) ? selected_colour(f) : list_title_colour;
}

/// Where the rows go. The frame puts its title on the box's first interior
/// row, so the list starts below it.
constexpr std::uint16_t list_first_row = 3;
/// How many of them there are: the box's whole body, every row of it
/// (M5-E4e, #318).
///
/// It was ten, and the reason given was a batch's - twelve calls
/// (`seam.h`), one for the frame and one for the way out, so ten is what
/// is left. That was true of the version that painted this screen in one
/// go and of no version since: `list_rows_per_pass` below is what one
/// batch draws, and `screen_drawn()` is how the next one carries on. So
/// the budget bounds a **pass** and the number of passes is free, which
/// leaves the *box* as the only thing bounding the screen - and the box's
/// body is twenty rows, the same twenty a full-screen page lays its text
/// into (`screen_page.rows`, below, whose expression this is). Ten of
/// them filled and ten empty was a fossil of the old reason.
constexpr unsigned list_rows_visible = list_frame_bottom - list_first_row + 1;
static_assert(list_rows_visible == 20,
              "the listing fills the box it is drawn in");

/// How many of them one pass paints. Five rows of forty characters is
/// under both of a batch's budgets with the frame beside them - four
/// passes for a full screen of rows where it used to be two, and the
/// program is sitting in its own key loop drawing nothing for all four.
///
/// The tightest pass this leaves is a log of five rows or fewer, where
/// the clear, the frame, five rows and the bar's four calls (#330) are
/// all one arrival: 11 of a batch's 12 calls and 253 of its 256 bytes.
/// **Going over is not a defect**, and that is why the number was left at
/// five: `draw_the_bar()` returns false, the pass returns false with
/// `screen_drawn()` already at the last row, and the next arrival draws
/// the bar and nothing else. A pass that does not fit costs one more
/// arrival of a program that is drawing nothing.
constexpr std::size_t list_rows_per_pass = 5;

/// How many screenfuls a log of `rows` lines comes to (M5-E4e, #319).
///
/// **At least one**, because an empty log is still a screen: it says so
/// in a line of its own, and a listing of no pages would have nothing to
/// draw that line on.
[[nodiscard]] constexpr std::size_t list_pages(std::size_t rows) noexcept {
  return rows == 0 ? 1U : ((rows + list_rows_visible - 1U) / list_rows_visible);
}
constexpr std::uint16_t list_name_column = 1;

/// The way out, on the screen's own last row - below the frame, where
/// this game draws every bar it has. It starts at column zero and spans
/// the row, because clearing the bar it covers is its second job.
constexpr std::uint16_t list_exit_row = 0x18;
constexpr std::uint16_t list_exit_column = 0;
constexpr std::size_t list_row_cells = 40;

/// The three words on it, in order, and the whole of its geometry
/// (M5-E4f, #317; #329).
///
/// The bar is built from this table rather than from a literal, so the
/// column each initial is drawn at is derived from the words in front of
/// it instead of counted by hand - `NEXT PREV EXIT`, flush from column
/// zero with **one** space between, which is what every bar this program
/// draws does.
constexpr std::array<std::string_view, 3> bar_words{"NEXT", "PREV", "EXIT"};

/// Which of `bar_words` are on the bar for a given screenful, in the
/// order the table lists them - a fixed capacity of three because that
/// is the most a bar here has ever carried, and this program is
/// freestanding: nothing under `core/` reaches for a heap.
///
/// **`id` is each word's place in `bar_words`**, which is what the
/// highlight is kept as (`journal_state::bar_word()`, #471): a word
/// dropped from a screenful's bar does not renumber the ones after it.
struct bar_word_set {
  std::array<std::string_view, bar_words.size()> word{};
  std::array<std::uint8_t, bar_words.size()> id{};
  std::size_t count = 0;
};

/// The rule #341 and #342 asked for, read off the same two numbers the
/// `n/m` label already reads: `NEXT` when there is a screenful after this
/// one, `PREV` when there is one before it, and `EXIT` always, because
/// there is always a way out. Dropping a word here is not dropping a
/// slice of `bar_words` - a first page of several has `NEXT` and `EXIT`
/// but not `PREV`, which sits between them in the table - so this builds
/// its own short list rather than slicing the long one.
///
/// **Called once a screenful, and the result handed to both
/// `screen_bar()` and `draw_the_bar()`.** They used to walk `bar_words`
/// each on its own account; two tellings of the same rule is exactly how
/// the words on the row and the white initials painted over it could end
/// up disagreeing about what the row holds. One telling, read twice,
/// cannot drift from itself.
[[nodiscard]] constexpr bar_word_set active_bar_words(unsigned page,
                                                      unsigned pages) noexcept {
  bar_word_set words;
  const auto add = [&words](std::uint8_t which) noexcept {
    words.id[words.count] = which;
    words.word[words.count++] = bar_words[which];
  };
  if (page + 1U < pages) {
    add(0);  // NEXT
  }
  if (page > 0) {
    add(1);  // PREV
  }
  add(2);  // EXIT: always a way out
  return words;
}

/// Its two colours (#330): the game's own green for the words and its own
/// bright for the letter each one is picked by. The pair every command bar
/// in this game is painted in, and the reason its own bars are stored
/// mixed case - the program's drawer colours by case, and a seam handing
/// that drawer a string of its own gets one colour a call.
constexpr std::uint16_t bar_word_colour = list_row_colour;
constexpr std::uint16_t bar_key_colour = list_title_colour;

/// Where the right-hand column starts: far enough over that the
/// longest caption and number cannot reach it.
constexpr std::uint16_t list_when_column = 0x19;

/// The command, as it appears on the bar: a separator and the word, six
/// characters, **written here and nowhere read from the program**.
constexpr std::array<std::uint8_t, 6> notes_item{' ', 'N', 'o', 't', 'e', 's'};
constexpr unsigned notes_item_length = 6;

/// The letter the routine answers with when it is chosen.
constexpr std::uint8_t notes_key_ascii = 'N';

/// The seam's own words that say which string carries the command while
/// the bar routine runs (#627): the data segment and the bar's offset in
/// it, zero while nothing is spliced. What the stop takes it out of.
constexpr unsigned word_spliced_segment = 0;
constexpr unsigned word_spliced_bar = 1;

/// On a program that writes `Notes` into the menu-bar routine's own copy
/// of the party's bar (`menu_groups_parsed`): non-zero from the write to
/// that call's return, which is what says the `N` it answers is this
/// seam's. Nothing of the program's is held: the copy is the routine's own
/// and goes with its frame.
constexpr unsigned word_copy_spliced = 2;

/// The most groups the menu-bar routine's table has room for: forty bytes,
/// two to a group.
constexpr std::uint8_t menu_most_groups = 20;

// ---------------------------------------------------------------------------
// Reading the machine
// ---------------------------------------------------------------------------

/// The data segment, if DS is where the fact table says it should be.
/// Zero — which is never a data segment, because that is the interrupt
/// vector table — when it is not, and every handler treats that as a
/// decline.
[[nodiscard]] std::uint16_t data_segment(const journal_facts& f,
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

struct far_pointer {
  std::uint16_t offset;
  std::uint16_t segment;
};

/// Whether a far pointer names conventional memory and can be followed for
/// `length` bytes. A pointer the program has not set up yet points
/// anywhere, and a read above conventional memory is a read of the video
/// window — which loads the adapter's latches, so a seam that wandered
/// there would be changing the machine to look at it.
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

/// Whether the screen the program is showing has a party roster on it,
/// which is the only screen whose right-hand panel is this seam's to take
/// and — the part that matters — to give back.
[[nodiscard]] bool has_roster(const journal_facts& f, cpu::processor& cpu,
                              std::uint16_t ds) {
  const std::uint8_t mode = cpu.read_byte(ds, f.profile.data_game_mode);
  return mode == f.profile.mode_camp || mode == f.profile.mode_travel ||
         mode == f.profile.mode_adventure;
}

// ---------------------------------------------------------------------------
// Laying a page out
// ---------------------------------------------------------------------------

/// How wide a page is, and how many lines of it there are.
///
/// **One shape** (#346). There were two — the roster-sized panel a
/// citation opened in and the full screen the `Notes` listing takes —
/// and a citation opens nothing now, so the wrap has one width and one
/// depth to work to and nothing below has a shape handed to it.
struct page_shape {
  int columns;
  int rows;
};

/// **Derived from the listing's frame rather than restated**: the
/// interior is what the frame drawer leaves, and the body begins below
/// the row the frame writes its title on. A page and the listing are the
/// same box with different things in it, so a number that moved for one
/// and not the other would be a defect nobody would see until a person
/// looked at the screen.
constexpr page_shape screen_page{
    .columns = list_frame_right - list_frame_left + 1,
    .rows = list_frame_bottom - list_first_row + 1};

static_assert(screen_page.columns == 38,
              "the screen's interior is thirty-eight glyphs wide");
static_assert(screen_page.rows == 20, "and twenty rows of it are the body");

/// **And the same box in pixels, which is what a picture is reduced to**
/// (#328). `journal_art_width`/`_height` are declared in `journal.h`
/// because a host reduces to them at ingestion, long before there is a
/// machine; they are held against the frame *here*, because this file is
/// the only thing that knows what the frame does. A host that reduced to
/// a shape this screen had no room for would produce a store nobody
/// could draw, and the store outlives the build that wrote it.
static_assert(journal_art_width ==
                  static_cast<unsigned>(screen_page.columns * glyph_columns),
              "a picture is as wide as the page's interior");
static_assert(journal_art_height ==
                  static_cast<unsigned>(screen_page.rows * glyph_rows),
              "and as deep");

/// Where that box begins on the 320x200 screen, in pixels: the interior
/// of the frame, which starts one cell in and below the row the frame
/// writes its title on. The same two numbers the rows are drawn at, in
/// pixels rather than character cells, because a picture is not on the
/// character grid and everything else here is.
constexpr int art_screen_x = list_frame_left * glyph_columns;
constexpr int art_screen_y = list_first_row * glyph_rows;
static_assert(art_screen_x == 8 && art_screen_y == 24,
              "the page's interior begins at (8, 24)");

/// How many rows one laid-out page is sized to hold.
constexpr int reader_max_body_rows = screen_page.rows;

/// The widest a laid-out row can be.
constexpr std::size_t page_line_max =
    static_cast<std::size_t>(screen_page.columns);

/// One laid-out row.
///
/// **Owned, rather than a view into the entry's own text** — which is
/// what it was until the reflow below (#316). A row is now assembled out
/// of pieces that are not side by side in the store: two of the scan's
/// own lines joined by a space, and the two halves of a word the
/// typesetter hyphenated across a line break joined by nothing at all.
/// Neither of those is a substring of anything, so neither can be a view
/// of one.
///
/// It converts to a `std::string_view` implicitly because every consumer
/// of a row wants one and not one of them cares where the bytes live.
struct page_line {
  std::array<char, page_line_max> ch{};
  unsigned length{};

  [[nodiscard]] std::size_t size() const noexcept { return length; }
  [[nodiscard]] bool empty() const noexcept { return length == 0; }
  void clear() noexcept { length = 0; }
  void add(char one) noexcept {
    if (length < ch.size()) {
      ch[length++] = one;
    }
  }
  void add(std::string_view more) noexcept {
    for (const char one : more) {
      add(one);
    }
  }
  [[nodiscard]] operator std::string_view() const noexcept {
    return {ch.data(), length};
  }
};

/// One page of wrapped text: up to the shape's rows of lines, where the
/// text after them begins, and whether there is any.
struct page_layout {
  std::array<page_line, reader_max_body_rows> line{};
  unsigned lines{};
  std::size_t next{};
  bool more{false};
};

[[nodiscard]] constexpr bool is_space(char ch) noexcept {
  return ch == ' ' || ch == '\t' || ch == '\r';
}

/// The most characters one word of the reflowed text runs to.
///
/// Twice the widest row, and both bounds on it are real. It has to be at
/// least a row wide or a word could never fill one; and it has to be
/// small enough that a word always fits on a page that *starts* empty,
/// because a word that can never be placed is a walk that stands still.
/// Twice thirty-eight is two rows of a page twenty rows deep. A run
/// longer than this is cut here and what is left of it is the next word —
/// which is what the wrap already did at the right-hand edge.
constexpr std::size_t page_word_max = 2 * page_line_max;
static_assert(page_word_max <= static_cast<std::size_t>(screen_page.columns) *
                                   static_cast<std::size_t>(screen_page.rows),
              "a word has to fit on an empty page");

/// What the stored text reads as once its line breaks are read the way an
/// OCR engine meant them (#316).
enum class token_kind : std::uint8_t {
  end,        ///< nothing but whitespace between here and the end
  paragraph,  ///< a blank line, which is the one break the wrap honours
  word,       ///< a run of characters, perhaps rejoined across a hyphen
};

struct token {
  token_kind kind{token_kind::end};
  std::size_t next{};  ///< where the scan for the token after it begins
  unsigned length{};   ///< how much of `into` a word filled
};

/// Whether a character is one a typesetter's break hyphen may sit between.
///
/// Checked on **both** sides before two fragments are joined, because the
/// join is a guess and this is the cheap half of narrowing it. What it
/// cannot tell apart is `WITH-` (a word broken across a column) from
/// `WELL-` (a compound that happened to break there); nothing short of a
/// dictionary can. What it does rule out is the dash on a line of its
/// own, and the `-` an engine reads off a rule or a fold — either of
/// which would otherwise swallow the word after it.
[[nodiscard]] constexpr bool hyphen_may_join(char ch) noexcept {
  return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
         (ch >= '0' && ch <= '9');
}

/// The next token at or after `from`, with a word's characters written
/// into `into`.
[[nodiscard]] token next_token(std::string_view text, std::size_t from,
                               std::span<char> into) noexcept {
  token out;

  // The whitespace first, counting the line breaks in it: **one** is the
  // end of a printed line and reads as a space, **two or more** is a
  // blank line and reads as a paragraph break.
  std::size_t p = from;
  unsigned breaks = 0;
  while (p < text.size() && (is_space(text[p]) || text[p] == '\n')) {
    breaks += static_cast<unsigned>(text[p] == '\n');
    ++p;
  }
  if (p >= text.size()) {
    out.next = text.size();
    return out;
  }
  if (breaks >= 2) {
    out.kind = token_kind::paragraph;
    out.next = p;
    return out;
  }

  out.kind = token_kind::word;
  std::size_t len = 0;
  for (;;) {
    while (p < text.size() && !is_space(text[p]) && text[p] != '\n' &&
           len < into.size()) {
      into[len++] = text[p++];
    }
    out.next = p;
    if (len >= into.size()) {
      break;  // cut at the buffer; the rest of the run is the next word
    }

    // Hyphenated across the scan's own line break? Only when the run ends
    // on a hyphen with a letter before it, exactly one newline follows,
    // and a letter follows that.
    if (len < 2 || into[len - 1] != '-' || !hyphen_may_join(into[len - 2])) {
      break;
    }
    std::size_t look = p;
    unsigned over = 0;
    while (look < text.size() && (is_space(text[look]) || text[look] == '\n')) {
      over += static_cast<unsigned>(text[look] == '\n');
      ++look;
    }
    if (over != 1 || look >= text.size() || !hyphen_may_join(text[look])) {
      break;
    }
    --len;  // the hyphen belonged to the printed column, not to the word
    p = look;
  }
  out.length = static_cast<unsigned>(len);
  return out;
}

/// Greedy word wrap from `start`, at most one page of it.
///
/// **The scan's line breaks are not the page's** (#316), and the comment
/// that used to stand here said the opposite: it read a single newline as
/// the end of a line. An OCR engine emits one newline per *printed* line,
/// so honouring one drew the sixty-odd character column of a player's own
/// journal into a page twenty-two or thirty-eight wide and threw a third
/// of every row away — and re-hyphenated `WITH-` / `IN` in the middle of
/// a row that had room for the whole word.
///
/// So the rule is the one an engine's output actually carries: a single
/// newline is a **space**; a blank line — two or more newlines in a row —
/// is a **paragraph break** and gets one blank row, however many blank
/// lines there were; and a line ending in a hyphen **joins** to the word
/// after it with the hyphen dropped.
///
/// The de-hyphenation is a guess, and it is made *here* rather than at
/// ingestion for that reason: the store keeps what the engine read, so a
/// player proof-reading their own transcription still sees the lines the
/// engine saw, a correction is written against those lines, and a better
/// rule later needs no re-ingestion. `next_token()` holds the guess and
/// `hyphen_may_join()` is what narrows it.
///
/// What has not changed: it breaks at spaces, and a word longer than the
/// shape is wide is broken where it runs out of columns, because a word
/// that cannot fit has to go somewhere and dropping it would be losing
/// the player's own text.
[[nodiscard]] page_layout lay_out(std::string_view text, std::size_t start) {
  page_layout page;
  constexpr auto rows = static_cast<unsigned>(screen_page.rows);
  constexpr auto columns = static_cast<std::size_t>(screen_page.columns);
  std::array<char, page_word_max> word{};

  // Three positions, and the distance between them is what keeps a page
  // resumable now that a row is assembled rather than pointed at: `scan`
  // is where the reading is, `current` is a row being filled that no page
  // holds yet, and `committed` is the end of the last word that reached a
  // row — the only offset the *next* page may be started from.
  std::size_t scan = std::min(start, text.size());
  std::size_t committed = scan;
  std::size_t current_end = scan;
  page_line current;

  const auto flush = [&]() {
    page.line[page.lines++] = current;
    committed = current_end;
    current.clear();
  };

  while (page.lines < rows) {
    const token piece = next_token(text, scan, word);
    if (piece.kind == token_kind::end) {
      break;
    }

    if (piece.kind == token_kind::paragraph) {
      if (current.empty() && page.lines == 0) {
        // A page never opens on a blank row: the break between two pages
        // is already a break, and a row spent saying so is a row of the
        // player's own text not shown.
        scan = piece.next;
        committed = piece.next;
        current_end = piece.next;
        continue;
      }
      if (!current.empty()) {
        flush();
      }
      if (page.lines >= rows) {
        break;
      }
      page.line[page.lines++] = page_line{};
      committed = piece.next;
      current_end = piece.next;
      scan = piece.next;
      continue;
    }

    const std::string_view one{word.data(), piece.length};
    if (one.size() > columns) {
      // Longer than a row. It takes rows of its own, and it takes all of
      // them on one page: the offset a page resumes from can name the
      // start of a word but never the middle of one this file assembled
      // rather than found.
      if (!current.empty()) {
        flush();
      }
      const auto needs =
          static_cast<unsigned>((one.size() + columns - 1) / columns);
      if (page.lines + needs > rows) {
        break;  // it goes on the next page, which starts empty and holds it
      }
      for (std::size_t at = 0; at < one.size(); at += columns) {
        page_line row;
        row.add(one.substr(at, columns));
        page.line[page.lines++] = row;
      }
      committed = piece.next;
      current_end = piece.next;
      scan = piece.next;
      continue;
    }

    if (current.empty()) {
      current.add(one);
    } else if (current.size() + 1 + one.size() <= columns) {
      current.add(' ');
      current.add(one);
    } else {
      flush();
      if (page.lines >= rows) {
        break;  // the word is unplaced, and `committed` is behind it
      }
      current.add(one);
    }
    current_end = piece.next;
    scan = piece.next;
  }

  if (!current.empty() && page.lines < rows) {
    flush();
  }

  std::size_t p = committed;
  while (p < text.size() && (is_space(text[p]) || text[p] == '\n')) {
    ++p;
  }
  page.next = p;
  page.more = p < text.size();
  return page;
}

/// Where page `wanted` begins, and how many pages there turn out to be.
struct page_walk {
  std::size_t start{};
  unsigned count{1};
};

[[nodiscard]] page_walk walk_pages(std::string_view text, unsigned wanted) {
  page_walk walk;
  std::size_t at_byte = 0;
  std::size_t last_start = 0;
  unsigned page = 0;
  bool found = false;
  for (;;) {
    if (page == wanted) {
      walk.start = at_byte;
      found = true;
    }
    last_start = at_byte;
    const page_layout laid = lay_out(text, at_byte);
    if (!laid.more || page + 1 >= reader_max_pages) {
      walk.count = page + 1;
      break;
    }
    at_byte = laid.next;
    ++page;
  }
  if (!found) {
    // Asked for a page past the end — which the reader does not do, but a
    // shorter entry delivered under an older page number would. The last
    // page is the honest answer.
    walk.start = last_start;
  }
  return walk;
}

/// How many pages an entry has, and where its pictures start (#328).
///
/// **A picture is a page of the entry, after its text pages, in printed
/// order.** The caption is the text and the drawing follows it on the
/// printed page, so `NEXT` walks from the caption into the picture and
/// `PREV` walks back — no new key, no new mode, and the paging #319 built
/// already says which page a reader is on.
///
/// A refusal is one page too. It has to be, because an entry can be a
/// drawing with pictures and *no* text — a picture is reduced whether or
/// not an OCR engine was installed, since a drawing has no words in it
/// (`docs/journal.md` §11.4) — and a reader that made the refusal the
/// whole entry would show `NOTHING WAS READ` over a picture it was
/// holding.
struct reader_pages {
  /// Pages of the entry's own text, or the one page a refusal is.
  unsigned text{1};
  /// Pictures after them, as the last callout said the entry has.
  unsigned art{0};

  [[nodiscard]] unsigned total() const noexcept { return text + art; }
};

[[nodiscard]] reader_pages count_pages(const journal_state& state) {
  reader_pages pages;
  pages.text = state.delivery() == journal_delivery::ready
                   ? walk_pages(state.text(), 0).count
                   : 1;
  pages.art = state.art_count();
  return pages;
}

/// What the reader calls each of the journal's sections.
///
/// Separate from `machine::journal_kind_name()`, which is the lower-case
/// token a store file and a log line use. This is a *caption*: upper case
/// because that is the case the program's font is legible in, and short
/// enough that it and its section's own numbering fit the prompt's
/// twenty-two columns — the longest this edition can print is
/// `PROCLAMATION CCXIV`, which does, with four to spare
/// (`machine::journal_number_as_printed`).
[[nodiscard]] constexpr std::string_view reader_word(
    journal_kind which) noexcept {
  switch (which) {
    case journal_kind::entry:
      return "ENTRY";
    case journal_kind::tale:
      return "TALE";
    case journal_kind::proclamation:
      return "PROCLAMATION";
  }
  return "ENTRY";
}

/// A line for the journal's own screen, as a Pascal string.
///
/// Wider than `label` because a full screen is wider than the prompt's
/// panel, and length-prefixed because that is what the program's own
/// string drawer takes. Every character in it is this file's own: the section's caption,
/// a number, and a date this project computed. Never a word of the
/// program's.
class list_line {
 public:
  void add(std::string_view what) noexcept {
    for (const char ch : what) {
      if (length_ + 1 < text_.size()) {
        text_[++length_] = static_cast<std::uint8_t>(ch);
      }
    }
  }

  /// A number, optionally padded with leading zeroes - which is what a
  /// clock wants and a section number does not.
  void add(unsigned value, unsigned width = 0) noexcept {
    std::array<char, 5> digits{};
    std::size_t count = 0;
    do {
      digits[count++] = static_cast<char>('0' + (value % 10U));
      value /= 10U;
    } while (value != 0 && count < digits.size());
    while (count < width) {
      digits[count++] = '0';
    }
    while (count > 0) {
      if (length_ + 1 < text_.size()) {
        text_[++length_] = static_cast<std::uint8_t>(digits[--count]);
      } else {
        --count;
      }
    }
  }

  /// Spaces out to `column`, so a line can carry its own right-hand
  /// column instead of costing a second call. A batch may queue twelve
  /// (`seam.h`), and a list that spent two on every row would run out
  /// halfway down itself - which is exactly what it did before this.
  void pad_to(std::size_t column) noexcept {
    while (length_ < column && length_ + 1 < text_.size()) {
      text_[++length_] = ' ';
    }
  }

  [[nodiscard]] std::size_t size() const noexcept { return length_; }

  [[nodiscard]] std::span<const std::uint8_t> bytes() noexcept {
    text_[0] = static_cast<std::uint8_t>(length_);
    return {text_.data(), length_ + 1};
  }

 private:
  std::array<std::uint8_t, 41> text_{};
  std::size_t length_{};
};

/// One line of the log, as the screen shows it.
[[nodiscard]] list_line list_row_text(const journal_seen_row& row) {
  list_line line;
  // The unread mark, and a space where it is not - so the words line up
  // whether or not a line has one. Which line the cursor is on is said in
  // colour instead, the way the program says it on its own menus.
  line.add(row.read ? "  " : "* ");
  line.add(reader_word(row.what.kind));
  line.add(" ");
  line.add(journal_number_as_printed(row.what.kind, row.what.number).view());
  return line;
}

/// The moment it was cited, onto the end of the line it belongs to.
void list_row_when(const journal_seen_row& row, list_line& line) {
  line.add(row.month, 2);
  line.add("-");
  line.add(row.day, 2);
  line.add("  ");
  line.add(row.hour, 2);
  line.add(":");
  line.add(row.minute, 2);
}

/// What the reader says instead of a page when the host had nothing.
/// Two short lines, this file's own words, and the second is what a
/// player would do about it.
struct refusal {
  std::string_view first;
  std::string_view second;
};

[[nodiscard]] refusal refusal_for(journal_delivery why) noexcept {
  switch (why) {
    case journal_delivery::no_host:
    case journal_delivery::no_journal:
      return {.first = "NO JOURNAL", .second = "HAS BEEN READ"};
    case journal_delivery::no_entry:
      return {.first = "NO SUCH ENTRY", .second = "IN THIS JOURNAL"};
    case journal_delivery::no_text:
      return {.first = "NOTHING WAS READ", .second = "FROM THAT ENTRY"};
    case journal_delivery::none:
    case journal_delivery::ready:
      break;
  }
  return {.first = {}, .second = {}};
}

/// Which picture a callout is about, as the two questions the reader
/// asks of the buffer (#328).
///
/// The pair as well as the number, because tale 4 and entry 4 are two
/// documents and both may have art: a reader that checked only which
/// picture would draw the tale's map on the entry's page for as long as
/// it took the callout to come back.
[[nodiscard]] bool art_names(const journal_state& state,
                             unsigned nth) noexcept {
  return state.art_of() == state.entry() && state.art_nth() == nth;
}

/// Whether the buffer is holding that picture — what the drawing asks.
[[nodiscard]] bool art_is_here(const journal_state& state,
                               unsigned nth) noexcept {
  return state.art_ready() && art_names(state, nth);
}

/// Whether a callout for it has already come back, with or without a
/// picture — what the *fetch* asks, and the difference matters: a host
/// that has the count and not the record would otherwise be asked again
/// on every arrival, for as long as the page was up.
[[nodiscard]] bool art_was_asked(const journal_state& state,
                                 unsigned nth) noexcept {
  return state.art_answered() && art_names(state, nth);
}

/// What a page says instead of a picture when the host had the count and
/// not the picture — a store with a record missing, or one written by a
/// build that could not make one.
constexpr refusal art_refusal{.first = "THE PICTURE", .second = "IS NOT HERE"};

// ---------------------------------------------------------------------------
// Putting it on the screen
// ---------------------------------------------------------------------------
//
// `docs/seams.md` §3's eighth primitive, port surgery, exactly as
// `seam_automap.cpp` uses it and for the same reason: a byte written into
// the video window with the map mask the program leaves behind lands in
// all four planes at once, so a picture drawn that way could be black and
// white and nothing else. The registers a write mode 0 copy depends on are
// set rather than assumed — they cannot be read back — and the resting
// state the program's own drawing primitives leave is the state this hands
// back.
//
// **One caller** (#346): the picture on a page. Everything else this seam
// shows is drawn by the program.

/// A picture onto the planes, whole, in the box the program has just
/// drawn (#328).
///
/// A page has no buffer behind it — the program draws that screen, out of
/// its own frame drawer and its own string drawer, and a byte-per-pixel
/// copy of its interior would be forty-eight kilobytes of core for
/// something that is on the glass for one page. So the packed levels are
/// walked **in place**: a byte of a plane is eight pixels looked up
/// through the ramp, and nothing the size of the box is materialized.
///
/// **Only the picture's own byte columns are written**, and the rows
/// outside it are left alone: the caller has just had the program clear
/// this box, so the margin is already the ground. Pixels that fall
/// inside a byte the picture only partly covers are written as that same
/// ground, which is what makes a picture whose width is not a multiple of
/// eight land without a fringe.
///
/// It is called **after** the batch that drew the frame, and that
/// ordering is the whole of why it is a second pass: a handler's own
/// writes land the instant it runs and a call into the program lands
/// when the batch does, so a picture drawn beside the frame in one pass
/// would be painted over by the frame it was drawn beside. It is #303's
/// ordering, one screen up.
void blit_art(machine& box, const journal_state& state) {
  const auto width = static_cast<int>(state.art_width());
  const auto height = static_cast<int>(state.art_height());
  const int left =
      art_screen_x + ((static_cast<int>(journal_art_width) - width) / 2);
  const int top =
      art_screen_y + ((static_cast<int>(journal_art_height) - height) / 2);
  const seam_pixels::block where{
      .first_column = static_cast<std::uint16_t>(left / 8),
      .last_column = static_cast<std::uint16_t>((left + width - 1) / 8),
      .top = static_cast<std::uint16_t>(top),
      .rows = static_cast<std::uint16_t>(height)};
  seam_pixels::put(box, where, [&](unsigned column, unsigned row) {
    const int x = static_cast<int>(column) - left;
    return x >= 0 && x < width
               ? art_ramp[state.art_level_at(static_cast<unsigned>(x), row)]
               : colour_black;
  });
}

// ---------------------------------------------------------------------------
// The keys
// ---------------------------------------------------------------------------

/// Up and down the list: the numpad's own eight and two, and the cursor
/// pad's arrows at the scan codes the same keys send with NumLock off.
/// Both spellings, because a player has both keys and the program reads
/// whichever the BIOS gave it.
constexpr std::uint8_t key_step_back_char = '8';
constexpr std::uint8_t key_step_forward_char = '2';
constexpr std::uint8_t key_step_back_scan = 0x48;
constexpr std::uint8_t key_step_forward_scan = 0x50;

/// The letters the two screenful-sized things this seam draws are paged
/// by (M5-E4e, #319): `N` for the next page and `P` for the one before
/// it, in both the cases a player's keyboard sends.
///
/// **They cost this seam no new claim.** The listing and a full-screen
/// page already take every keystroke there is while they are up, for the
/// reason `claimable::swallow` gives, so `N` and `P` were being taken and
/// dropped before this and are taken and acted on after it. Nothing else
/// on this machine sees a key it would have seen, which is why paging
/// needed no argument about which letters were free - the argument the
/// `Notes` splice had to make (#221) is about a bar the *program* is
/// reading, and neither of these screens is one.
constexpr std::uint8_t key_next_upper = 'N';
constexpr std::uint8_t key_next_lower = 'n';
constexpr std::uint8_t key_prev_upper = 'P';
constexpr std::uint8_t key_prev_lower = 'p';

/// What a key claimed at the program's own **blocking read** is answered
/// with: `key_ignored_scan` and `key_ignored_ascii`, which the automap
/// claims at the same address and so shares (`seam_key_read.h`, where the
/// argument is kept).

/// The letter the way out is named after, in both the cases a player's
/// keyboard sends. The screen says `EXIT`, and the letter of a word on a
/// bar is how every way out of every screen in this game is taken - so it
/// has to be one here too, and a player who reads the screen must not
/// have to guess at Escape. Since #317 it is the third word on both of
/// the full-screen shapes' bars rather than the only one on the
/// listing's.
constexpr std::uint8_t key_exit_upper = 'E';
constexpr std::uint8_t key_exit_lower = 'e';
constexpr std::uint16_t key_escape = 0x011B;
constexpr std::uint16_t key_backspace = 0x0E08;
constexpr std::uint16_t key_return = 0x1C0D;
/// Left and Right, as INT 16h hands them over, and the keys `modern-controls`
/// gives them to (#471).
constexpr std::uint16_t key_left = 0x4B00;
constexpr std::uint16_t key_right = 0x4D00;

/// What the keystroke at the head of the buffer is, to this seam.
enum class claimable : std::uint8_t {
  /// Somebody else's key. Every key is this one, nearly always.
  none,
  /// Escape: put it away, from wherever it is.
  close,
  /// Backspace: a screenful back.
  back,
  /// Return: open the entry the listing's cursor is on.
  accept,
  /// A step up or down the list (M5-E4b, #222). The numpad keys the game
  /// moves the party with, taken only while the list is the thing on the
  /// screen - the same modal claim the reader's other keys make.
  step_back,
  step_forward,
  /// Left and Right, and Return on a page, with `modern-controls` on
  /// (#471): step the highlight of the reader's own bar, and take the
  /// highlighted command. The bar is the reader's and not the program's, so
  /// the program's menu-bar routine never sees these keys and the seam's
  /// point there cannot answer them.
  bar_left,
  bar_right,
  bar_take,
  /// A screenful forward or back (M5-E4e, #319), on whichever of the two
  /// paged things is up: the log's own listing, or an entry drawn on the
  /// whole screen. `NEXT` and `PREV` on the bar both of them carry, and
  /// they stop at the ends rather than wrapping.
  page_next,
  page_prev,
  /// Anything else, while the list has the whole screen: taken and
  /// dropped.
  ///
  /// The list is the only thing this seam draws that covers the program's
  /// own screen, and the program's own command bar goes on being live
  /// underneath it - the menu-bar routine is sitting in its key loop the
  /// whole time. Every key this seam did not want therefore *acted*, on a
  /// screen the player could not see: a letter picked a command off the
  /// bar the list was drawn over, and an arrow walked the party. Worse, it
  /// showed: the loop repaints its status line every time round and the
  /// bar routine repaints its bar, so the program drew its own screen back
  /// over the list a piece at a time and left something that looked like a
  /// corrupted game rather than a journal.
  ///
  /// So while the list is up, no keystroke reaches the program at all.
  /// That is a wider claim than any other this seam makes, and it is
  /// earned by every screen that covers the bar: opened deliberately from
  /// the party's own bar, covering everything, with its own way out. The
  /// prompt's panel makes no such claim, and the file's header says why.
  swallow,
};

/// The three words a screenful-sized reader carries on its bar, as
/// keystrokes (#317, #319). `none` for anything else, so a caller can go
/// on to whatever it does with a key it did not recognise.
///
/// Shared by the listing and a full-screen page because the two bars say
/// the same three words and mean the same three things by them - the only
/// difference is what a page *is* on each screen.
[[nodiscard]] claimable paging_key(std::uint16_t key) noexcept {
  const auto character = static_cast<std::uint8_t>(key & 0xFFU);
  if (character == key_next_upper || character == key_next_lower) {
    return claimable::page_next;
  }
  if (character == key_prev_upper || character == key_prev_lower) {
    return claimable::page_prev;
  }
  if (character == key_exit_upper || character == key_exit_lower) {
    return claimable::close;
  }
  return claimable::none;
}

[[nodiscard]] claimable claimable_of(std::uint16_t key,
                                     journal_reader_mode mode,
                                     bool bar_keys) noexcept {
  if (mode == journal_reader_mode::closed) {
    // **With the reader down this seam claims nothing at all** (#346).
    // There was a key here, F1, and it was this seam's on every screen
    // that had a party roster; the reader is opened by the `Notes`
    // command on the party's own bar now and by nothing else, so the
    // whole of what is claimed is the modal claim below, and it lasts
    // exactly as long as the reader is the thing on the screen.
    return claimable::none;
  }
  if (key == key_escape) {
    return claimable::close;
  }
  if (key == key_backspace) {
    return claimable::back;
  }
  if (bar_keys && (key == key_left || key == key_right)) {
    return key == key_left ? claimable::bar_left : claimable::bar_right;
  }
  if (mode == journal_reader_mode::listing) {
    if (key == key_return) {
      // The listing's Return is the row's, and `handle_keys()` hands it to
      // the bar instead when the bar has been taken up (#471).
      return claimable::accept;
    }
    // The keys the game itself moves the party with, on the numpad and on
    // the cursor pad, taken only while the list is up. A player who is
    // looking at a list expects up and down to move in it - and since
    // #319 they move it a row at a time *within* a screenful, which is
    // what stops them being a scroll.
    const auto character = static_cast<std::uint8_t>(key & 0xFFU);
    const auto scan = static_cast<std::uint8_t>(key >> 8U);
    if (character == key_step_back_char ||
        (character == 0 && scan == key_step_back_scan)) {
      return claimable::step_back;
    }
    if (character == key_step_forward_char ||
        (character == 0 && scan == key_step_forward_scan)) {
      return claimable::step_forward;
    }
    // The three words on its own bar, by their first letters, which is
    // how every screen in this game is driven (#317).
    if (const claimable paged = paging_key(key); paged != claimable::none) {
      return paged;
    }
    // And nothing else gets past. See `claimable::swallow`.
    return claimable::swallow;
  }
  if (mode == journal_reader_mode::showing) {
    // **A page swallows everything else**, for the listing's own reason
    // and not for a new one: the party's own command-bar routine is live
    // underneath it — that is *why* it may be a full screen (`journal.h`'s
    // `bar_live()`) — so a key this seam left alone would pick a command,
    // or walk the party, on a screen nobody can see, and the loop would
    // paint its bar and its status line back over the page to prove it.
    // That is #230, exactly.
    //
    if (bar_keys && key == key_return) {
      return claimable::bar_take;
    }
    if (const claimable paged = paging_key(key); paged != claimable::none) {
      return paged;
    }
    return claimable::swallow;
  }
  return claimable::none;
}

/// Take the next keystroke out of the BIOS buffer if it is one this seam
/// wants **right now** — which is the whole of the fidelity argument: a
/// key the seam is not going to act on is left exactly where the program
/// would have found it.
///
/// The three things it is careful about are the automap's three, for the
/// same reasons: only the head of the ring so keys keep their order and
/// their count, never while the program's own pushback slot is armed
/// because the two halves of an extended key have to stay adjacent, and
/// the whole keystroke word rather than the character.
[[nodiscard]] claimable claim_key(const journal_facts& f, cpu::processor& cpu,
                                  std::uint16_t ds, journal_reader_mode mode,
                                  bool bar_keys, std::uint16_t& taken) {
  if (cpu.read_byte(ds, f.profile.data_key_pushback) != 0) {
    return claimable::none;
  }
  const std::uint16_t head =
      cpu.read_word(bda::segment, bda::keyboard_buffer_head);
  const std::uint16_t tail =
      cpu.read_word(bda::segment, bda::keyboard_buffer_tail);
  if (head == tail) {
    return claimable::none;
  }
  const std::uint16_t key = cpu.read_word(bda::segment, head);
  const claimable which = claimable_of(key, mode, bar_keys);
  if (which == claimable::none) {
    return claimable::none;
  }

  auto next = static_cast<std::uint16_t>(head + 2U);
  if (next >= bda::keyboard_buffer_end) {
    next = bda::keyboard_buffer;
  }
  cpu.write_word(bda::segment, bda::keyboard_buffer_head, next);
  taken = key;
  return which;
}

/// Is the BIOS keystroke buffer empty right now?
[[nodiscard]] bool no_key_waiting(cpu::processor& cpu) {
  return cpu.read_word(bda::segment, bda::keyboard_buffer_head) ==
         cpu.read_word(bda::segment, bda::keyboard_buffer_tail);
}

/// The segment the overlay manager has the adventuring loop's module at
/// now, or zero while it is not loaded.
[[nodiscard]] std::uint16_t adventure_segment(const journal_facts& f,
                                              cpu::processor& cpu,
                                              const seam_context& ctx) {
  return cpu.read_word(
      static_cast<std::uint16_t>(ctx.image_base() >> 4U),
      static_cast<std::uint16_t>(f.profile.adventure_overlay.load_segment_at));
}

/// A key taken at the poll a key read makes before it reads
/// (`read_poll_return`, #609): that read is about to wait inside the BIOS
/// for a key the ring no longer has, so it is handed the ignorable one now,
/// the answer a key taken at the read itself gets (`seam_key_read.h`).
void answer_the_read_behind(const journal_facts& f, machine& box,
                            seam_context& ctx) {
  if (f.read_poll_return == 0) {
    return;
  }
  cpu::processor& cpu = box.processor();
  if (!no_key_waiting(cpu)) {
    return;
  }
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t sp = regs[cpu::reg16::sp];
  const std::uint32_t returns_to = cpu::physical_address(
      cpu.read_word(ss, at(sp, 2)), cpu.read_word(ss, sp));
  if (returns_to != ctx.image_base() + f.read_poll_return) {
    return;
  }
  static_cast<void>(ctx.inject_keystroke(key_ignored_scan, key_ignored_ascii));
}

// ---------------------------------------------------------------------------
// Opening, paging and closing
// ---------------------------------------------------------------------------

/// Draw one string with the program's own string drawer.
[[nodiscard]] bool draw_line(const journal_facts& f, seam_context& ctx,
                             std::uint16_t image, list_line& line,
                             std::uint16_t colour, std::uint16_t row,
                             std::uint16_t column) {
  std::uint16_t segment = 0;
  std::uint16_t offset = 0;
  if (!ctx.place_bytes(line.bytes(), segment, offset)) {
    return false;
  }
  if (f.string_takes_background) {
    const std::array<std::uint16_t, 6> where{column,       row,     colour,
                                             colour_black, segment, offset};
    return ctx.call_program(image, f.profile.draw_string_entry, where);
  }
  const std::array<std::uint16_t, 5> where{column, row, colour, segment,
                                           offset};
  return ctx.call_program(image, f.profile.draw_string_entry, where);
}

/// The box the log and every page are drawn in, with `title` on its
/// top row in `colour`: its interior cleared, its border drawn and its
/// title on it. The first thing each screen's first pass does.
///
/// **Two calls on either program**, so the budget the passes are sized to
/// is the same. Where the program has a frame drawer that takes a box and
/// a title, the region clear first, because that drawer draws only its
/// border and its title; where it has only its fixed outer frame, which
/// clears the box itself and is the same box (`outer_frame_entry`), that
/// frame and then the title through the string drawer, centred where a
/// titled frame centres it: `(left + right - length) / 2`.
[[nodiscard]] bool draw_the_frame(const journal_facts& f, seam_context& ctx,
                                  std::uint16_t image, list_line& title,
                                  std::uint16_t colour) {
  if (f.outer_frame_entry != 0) {
    const std::array<std::uint16_t, 0> nothing{};
    const std::array<std::uint16_t, 1> one{f.outer_frame_word};
    if (!(f.outer_frame_takes_word
              ? ctx.call_program(image, f.outer_frame_entry, one)
              : ctx.call_program(image, f.outer_frame_entry, nothing))) {
      return false;
    }
    const std::size_t width =
        std::min<std::size_t>(title.size(), list_frame_right - list_frame_left);
    return draw_line(f, ctx, image, title, colour, list_frame_top,
                     static_cast<std::uint16_t>(
                         (list_frame_left + list_frame_right - width) / 2U));
  }
  const std::array<std::uint16_t, 4> clear{list_frame_left, list_frame_top,
                                           list_frame_right, list_frame_bottom};
  if (!ctx.call_program(image, f.profile.clear_region_entry, clear)) {
    return false;
  }
  std::uint16_t title_segment = 0;
  std::uint16_t title_offset = 0;
  if (!ctx.place_bytes(title.bytes(), title_segment, title_offset)) {
    return false;
  }
  const std::array<std::uint16_t, 8> frame{
      list_frame_left,  list_frame_top, list_frame_right, list_frame_bottom,
      list_frame_style, colour,         title_segment,    title_offset};
  return ctx.call_program(image, f.profile.draw_frame_entry, frame);
}

/// The reader's own command bar (M5-E4f, #317).
///
/// **Three words and their first letters**, which is the only way this
/// game is driven: every screen it has puts words on a row and takes the
/// word's initial - `EXIT`, `LOOK`, `ENCAMP`, `AREA` - and the two
/// commands this enhancement had already added were spliced onto the
/// program's own bars precisely so that they would look like the rest
/// (`Notes`, #221; `FIX`, `seam_encamp_fix.cpp`). The reader was the one
/// place that did not follow: it named the keys it wanted pressed, which
/// is not something this program has ever asked anybody to read.
///
/// **The same bar on both screens**, the log's listing and a page of an
/// entry, because on both of them the three words mean the same three
/// things - the next screenful, the one before it, and the way out. Where
/// they differ is only what a screenful *is*.
///
/// The prompt's panel spells no keys at all (`render_prompt()`), and that
/// is a fact about the screen rather than an oversight: a panel is drawn
/// beside the program's own live command bar, so `E`, `N` and `P` there
/// are the *program's* letters and taking them would pick commands off a
/// bar the player can still see. Only a screen that covers that bar may
/// spell its keys as words.
///
/// **Padded across all forty cells and drawn from column zero**, which is
/// not decoration. The frame's lower border stops at row `0x17` (above),
/// so row `0x18` is not painted by the box - and what is on it is the
/// adventuring screen's own command bar, which this screen is opened
/// from. The program's string drawer paints a cell rather than only its
/// lit pixels, so a line of spaces is the clear, and it costs no extra
/// call.
///
/// **Flush left and spaced one** (#329), which is what the program's own
/// bars are and what this one was not: it was indented by one and spaced
/// by three, so it did not line up with the bar it covers and did not
/// read as a bar this game drew. `ITEMS: BUY NEXT PREV EXIT` is the
/// program's own shop bar (`docs/playable.md`), and single spaces are its
/// rule as much as they are the party bar's.
///
/// **A dead command is not on the bar at all** (#341, #342): `NEXT` on
/// the last screenful and `PREV` on the first are keys that do nothing,
/// and a bar that named them anyway would be lying about what a player
/// can do next. `active_bar_words()` decides which of `bar_words` this
/// screenful gets; this only ever draws what it is handed.
///
/// **The words close up rather than holding their columns.** A `PREV`
/// dropped from the front leaves `EXIT` sitting where `PREV` was, not
/// where `EXIT` always sits - which is what the program's own bars do
/// (the shop bar above loses `BUY` once the pack is empty, and `ITEMS:`
/// closes up to meet `NEXT`), and a bar with a gap in the middle of it
/// would be the one bar in the game that did not look like the rest.
///
/// The `n/m` after the words is a label and not a command, so it goes
/// after them and only when there is more than one page - six spaces
/// clear of whichever word this screenful drew last, so that nobody reads
/// it as a fourth one. `+` after it is the delivery buffer's own honesty:
/// the entry was longer than the four kilobytes that crossed the host
/// boundary (journal.h), said rather than silently stopped.
[[nodiscard]] list_line screen_bar(const bar_word_set& words, unsigned page,
                                   unsigned pages, bool truncated) {
  list_line line;
  for (std::size_t nth = 0; nth < words.count; ++nth) {
    if (nth != 0) {
      line.add(" ");
    }
    line.add(words.word[nth]);
  }
  if (pages > 1) {
    line.add("      ");
    line.add(page + 1U);
    line.add("/");
    line.add(pages);
  }
  if (truncated) {
    line.add(" +");
  }
  line.pad_to(list_row_cells);
  return line;
}

/// How the bar is drawn this pass (#471): which of its words is the
/// highlighted command, if any.
///
/// **A highlight is only ever drawn with `modern-controls` on**, because it
/// is the keys that move it and take it; with the seam off no word is lit
/// and the bar is the one it always was. The seam is asked at every draw, as
/// the listing's cursor row is (`list_cursor_colour()`).
struct bar_look {
  static constexpr std::size_t none = static_cast<std::size_t>(-1);
  std::size_t lit = none;
};

/// The highlighted word is drawn in the selection's colour under
/// `modern-controls` (`selected_colour()`); its key letter is the bright.
/// Both are drawn as blocks (`selection_mark`, #483).
constexpr auto bar_selected_key_colour =
    static_cast<std::uint16_t>(bar_key_colour | selection_mark);

/// Whether the bar's highlight is the thing Return takes right now.
///
/// Every screen's bar is lit from the moment it is drawn, except the
/// listing's when it has rows: Return there opens the row the cursor is
/// on, as it always did, until Left or Right takes the bar up.
[[nodiscard]] bool bar_is_taken_up(const journal_state& state) {
  return state.reader() != journal_reader_mode::listing ||
         state.seen().empty() || state.bar_focus();
}

/// Which word of `words` the highlight is on: the one it was left on, or
/// the first when this screenful's bar has dropped that one.
[[nodiscard]] std::size_t lit_word(const bar_word_set& words,
                                   std::uint8_t kept) noexcept {
  for (std::size_t nth = 0; nth < words.count; ++nth) {
    if (words.id[nth] == kept) {
      return nth;
    }
  }
  return 0;
}

[[nodiscard]] bar_look look_of_the_bar(const machine& box,
                                       const bar_word_set& words) {
  const journal_state& state = box.journal();
  if (!modern_controls_on(box) || !bar_is_taken_up(state)) {
    return {};
  }
  return {.lit = lit_word(words, state.bar_word())};
}

/// The reader's own bar, onto the screen: **up to four calls and two
/// colours** (#330; #341, #342).
///
/// Every command bar this game draws paints the **initial white and the
/// tail green**, which is how a player is told which key picks the
/// command - and it is why the program's own bars are stored mixed case,
/// `Look`, `Encamp`, `Search`, with its drawer colouring by case. This
/// one was drawn in one call in the bright, so all three words were white
/// end to end and it was the one bar on the screen that did not follow.
///
/// **A seam cannot borrow that rule**, because the rule lives in the
/// program's drawer and this bar goes through the same drawer with a
/// colour argument: one call is one colour. So the line is drawn whole in
/// the green first - which is also the forty-cell clear the row needs -
/// and then each word this screenful carries has its own initial drawn
/// over its own cell in the bright. One call for the line and one more
/// for every word `words` holds - four calls where there was one, on a
/// bar with all three of them, and fewer on any bar that has dropped one.
///
/// **The same `words` `screen_bar()` was handed**, not a second look at
/// `bar_words` on this call's own account (#341, #342). The line already
/// has exactly these words on it in exactly this order; walking anything
/// else here is how the white initials would end up over the wrong
/// cells.
///
/// **The green line goes first and covers the whole row**, so a batch
/// that fills up half way through is not a half-white bar left standing:
/// the caller returns false, the next arrival starts this again from the
/// green, and every call here is an overdraw of the same cells. Nothing
/// here is idempotent by luck.
///
/// A batch queues twelve calls and places 256 bytes (`seam.h`), so the
/// extra calls are extra bytes of string each and are budgeted where the
/// rows are: `list_rows_per_pass` and `page_rows_per_pass`.
[[nodiscard]] bool draw_the_bar(const journal_facts& f, seam_context& ctx,
                                std::uint16_t image, list_line& line,
                                const bar_word_set& words,
                                const bar_look& look) {
  if (!draw_line(f, ctx, image, line, bar_word_colour, list_exit_row,
                 list_exit_column)) {
    return false;
  }
  std::size_t column = list_exit_column;
  for (std::size_t nth = 0; nth < words.count; ++nth) {
    const std::string_view word = words.word[nth];
    const auto at_column = static_cast<std::uint16_t>(column);
    column += word.size() + 1U;  // the word, and the space after it
    if (nth == look.lit) {
      // **The highlighted command** (#471), drawn the way the program's
      // own highlight is: the word in the bright end to end, and, over
      // that, its tail in the selection's colour so that the key letter
      // stays white, both as blocks (#483). A bar of one command has nothing to select
      // among, but its word is what Return takes, so it is lit the same
      // way, as the program's own bars of one are.
      list_line lit;
      lit.add(word);
      if (!draw_line(f, ctx, image, lit, bar_selected_key_colour, list_exit_row,
                     at_column)) {
        return false;
      }
      list_line tail;
      tail.add(word.substr(1));
      if (!draw_line(f, ctx, image, tail, selected_colour(f), list_exit_row,
                     static_cast<std::uint16_t>(at_column + 1U))) {
        return false;
      }
      continue;
    }
    list_line initial;
    initial.add(word.substr(0, 1));
    if (!draw_line(f, ctx, image, initial, bar_key_colour, list_exit_row,
                   at_column)) {
      return false;
    }
  }
  return true;
}

/// One pass of the journal's own screen. True when the screen is finished.
///
/// **Painted over several arrivals**, because one batch cannot hold it: a
/// batch queues twelve calls and places 256 bytes (`seam.h`), and a frame,
/// twenty rows of forty characters and a way out are far more than either.
/// So a
/// pass draws the frame if it has not been drawn, then as many rows as
/// fit, and says whether there is more to do. The program is sitting in
/// its own key loop while this happens and draws nothing itself, so a
/// screen that arrives in two pieces arrives in two pieces of one frame.
[[nodiscard]] bool draw_the_list(const journal_facts& f, machine& box,
                                 seam_context& ctx) {
  journal_state& state = box.journal();
  const auto image = static_cast<std::uint16_t>(ctx.image_base() / 16U);
  const std::span<const journal_seen_row> rows = state.seen();
  std::size_t done = state.screen_drawn();

  if (done == 0) {
    // **The box's whole interior, cleared before the frame goes on it.**
    // This screen is also what a full-screen page of an entry comes back
    // to (#305), and the two carry titles of their own lengths and fill
    // as many of the twenty rows as they have - so without this the tail
    // of a longer title, and every row the shorter screen does not reach,
    // stay under the one that follows it.
    // Clearing and letting the program's own frame drawer put the
    // border and the title back leaves nothing of what was there, which
    // is the shape M5-E1e's residue (#298) taught.
    list_line title;
    title.add("ADVENTURER'S JOURNAL");
    if (!draw_the_frame(f, ctx, image, title, list_title_colour)) {
      return false;
    }
    if (rows.empty()) {
      // A log of nothing is one page of nothing (`list_pages()`), so the
      // rule below already gives it `EXIT` alone: there is no screenful
      // either side of the one that says so (#341).
      list_line nothing;
      nothing.add("THE GAME HAS NOT SENT YOU HERE YET.");
      static_cast<void>(draw_line(f, ctx, image, nothing, list_row_colour,
                                  list_first_row + 1, list_name_column));
      const bar_word_set words = active_bar_words(0, 1);
      list_line bar = screen_bar(words, 0, 1, false);
      return draw_the_bar(f, ctx, image, bar, words,
                          look_of_the_bar(box, words));
    }
  }

  // **A page of the log, and the whole of it** (M5-E4e, #319). It was a
  // window slid one row at a time to keep the cursor inside it, and it is
  // a screenful now, replaced whole: this program has no scrolling list
  // anywhere in it, and the entry pages this same reader draws in this
  // same box already step whole pages.
  //
  // **The page is derived and not kept**, which is one fewer thing that
  // can be wrong. It is the cursor's own page: the row the player is
  // pointing at decides which screenful is on the screen, so the
  // highlight can never be off it, and the page a player left is the page
  // they come back to without a second number that has to be kept
  // agreeing with the first. `list_cursor()` is clamped to the log
  // (journal.h), so this is too.
  const std::size_t cursor = state.list_cursor();
  const std::size_t top = (cursor / list_rows_visible) * list_rows_visible;
  const std::size_t shown = rows.size() - top < list_rows_visible
                                ? rows.size() - top
                                : list_rows_visible;

  for (std::size_t drawn = 0; drawn < list_rows_per_pass && done < shown;
       ++drawn, ++done) {
    const journal_seen_row& row = rows[top + done];
    const std::uint16_t colour =
        top + done == cursor ? list_cursor_colour(f, box) : list_row_colour;
    const auto at_row = static_cast<std::uint16_t>(list_first_row + done);
    list_line line = list_row_text(row);
    line.pad_to(list_when_column - list_name_column);
    list_row_when(row, line);
    if (!draw_line(f, ctx, image, line, colour, at_row, list_name_column)) {
      break;  // the batch is full; the next arrival carries on from here
    }
  }
  state.set_screen_drawn(done);
  if (done < shown) {
    return false;
  }

  const auto list_page = static_cast<unsigned>(cursor / list_rows_visible);
  const auto list_page_count = static_cast<unsigned>(list_pages(rows.size()));
  const bar_word_set words = active_bar_words(list_page, list_page_count);
  list_line bar = screen_bar(words, list_page, list_page_count, false);
  return draw_the_bar(f, ctx, image, bar, words, look_of_the_bar(box, words));
}

/// A page's own numbers, beside the listing's.
///
/// The title and the body are the reader's own colours rather than the
/// listing's, which is #305's rule: everything this enhancement draws
/// should look like one thing.
///
/// **The bottom row is not**, since #317. It is no longer a footer of grey
/// small print under a page: it is a bar of three words on the screen's
/// last row, which is where this game draws every bar it has - so it is
/// the listing's own bar, in the listing's own two colours, through
/// `draw_the_bar()`, and it has no colour of its own to name here any
/// more (#330). The prompt's own footer stays grey (`colour_footer`,
/// `render_prompt()`), because there it really is a label under a
/// caption.
constexpr std::uint16_t page_title_colour = colour_title;
constexpr std::uint16_t page_body_colour = colour_body;

/// Where the body starts: below the row the frame writes its title on,
/// which is the row the listing starts its own rows at.
constexpr std::uint16_t page_first_row = list_first_row;

/// How many of its rows one pass paints.
///
/// Four rather than the listing's five, and the difference is the budget
/// rather than a preference: a page's last pass carries the bar as well,
/// and a title, four rows of thirty-eight characters and a forty-cell bar
/// is 222 of a batch's 256 bytes where five rows would have been 261. It
/// was 216 and 255 before the bar became four calls and two colours
/// (#330), which cost it the three initials' three strings of one
/// character: six bytes, and the second of those numbers went over.
constexpr std::size_t page_rows_per_pass = 4;

/// The title of a page: the section's own caption and its number, this
/// file's own characters, as the frame drawer takes them.
[[nodiscard]] list_line page_title(const journal_state& state) {
  list_line title;
  title.add(reader_word(state.entry().kind));
  title.add(" ");
  title.add(journal_number_as_printed(state.entry().kind, state.entry().number)
                .view());
  return title;
}

/// Where a short line goes to be centred in the box's interior, on a
/// **character cell**: the grid the program sets all of its own text on.
[[nodiscard]] std::uint16_t page_centred_column(std::size_t width) {
  constexpr auto columns = static_cast<std::size_t>(screen_page.columns);
  const std::size_t take = width < columns ? width : columns;
  return static_cast<std::uint16_t>(list_frame_left + ((columns - take) / 2U));
}

/// A page's footer as `screen_bar()` drew it, and the words it drew it
/// with - the pair `draw_the_bar()` needs so that it paints the initials
/// over the same words the line carries rather than asking `bar_words`
/// the question a second time (#341, #342).
struct page_footer_bar {
  bar_word_set words;
  list_line line;
};

/// The bottom row of a page: `screen_bar()`, which is the listing's own
/// bar and the whole of #317 (M5-E4f).
///
/// `NEXT PREV EXIT` on the screen's own last row - or as many of those
/// three as this page has a use for (#342). `PREV` is new to a *reader*
/// as well as conditional, where F1 used to only walk forward and close
/// on the last page, so a person who overshot had to leave the entry and
/// open it again.
[[nodiscard]] page_footer_bar page_footer(unsigned page, unsigned pages,
                                          bool more, bool truncated) {
  const bar_word_set words = active_bar_words(page, pages);
  return {.words = words,
          .line = screen_bar(words, page, pages, !more && truncated)};
}

/// One pass of a page of an entry, on the whole screen (M5-E4d, #305).
///
/// The listing's shape, for the listing's reasons: a batch queues twelve
/// calls and places 256 bytes (`seam.h`), a page is a frame and twenty
/// rows, so it is painted over successive arrivals while the program sits
/// in its own key loop drawing nothing. True when the page is finished.
///
/// **The interior is cleared and the frame redrawn on every page**, not
/// once per open. A page turn puts fewer lines on the screen than the one
/// before could have, and the box it is drawn in is the same box the
/// listing uses with a title of a different length - so anything left
/// standing would be read as part of the next page. Doing it per page
/// costs one call and needs no state to say what is already there, and
/// what it buys is that no arrangement of pages can leave a residue.
[[nodiscard]] bool draw_the_page(const journal_facts& f, machine& box,
                                 seam_context& ctx) {
  journal_state& state = box.journal();
  const auto image = static_cast<std::uint16_t>(ctx.image_base() / 16U);
  std::size_t done = state.screen_drawn();

  // What this page holds, worked out on every pass rather than kept: it
  // is a walk over at most four kilobytes, and it is also the answer F1
  // needs when it decides whether there is another page or a way out.
  const bool ready = state.delivery() == journal_delivery::ready;
  const std::string_view text = state.text();
  // Text pages and pictures together (#328), and the page clamped to
  // them: a page number can outlive the entry it was right for — a
  // shorter text, or a host that answered a count and then answered
  // nothing.
  const reader_pages pages = count_pages(state);
  const unsigned total = pages.total();
  const unsigned page = state.page() < total ? state.page() : total - 1U;
  const bool picture = page >= pages.text;
  const bool more = page + 1U < total;
  const page_walk walk =
      ready && !picture ? walk_pages(text, page) : page_walk{};
  const page_layout laid =
      ready && !picture ? lay_out(text, walk.start) : page_layout{};
  state.set_page_count(static_cast<std::uint16_t>(total));

  if (done == 0) {
    list_line title = page_title(state);
    if (!draw_the_frame(f, ctx, image, title, page_title_colour)) {
      return false;
    }
    if (picture) {
      // **The picture goes on the next arrival, not this one** (#328).
      // Everything above is a call *into* the program and lands when the
      // batch does; a picture is this handler's own writes and lands the
      // instant it runs. Drawn here it would go under the frame it was
      // drawn beside. So the bar goes on now, the box is left cleared,
      // and the arrival after this one paints into it — which is #303's
      // ordering with the program first and the seam after.
      page_footer_bar bar = page_footer(page, total, more, false);
      if (!draw_the_bar(f, ctx, image, bar.line, bar.words,
                        look_of_the_bar(box, bar.words))) {
        return false;
      }
      state.set_screen_drawn(1);
      return false;
    }
    if (!ready) {
      // The host had nothing, so the page says which nothing it was: two
      // short lines of this file's own words, centred on the character
      // grid, and the same footer.
      const refusal what = refusal_for(state.delivery());
      unsigned nth = 0;
      for (const std::string_view line : {what.first, what.second}) {
        list_line said;
        said.add(line);
        static_cast<void>(
            draw_line(f, ctx, image, said, page_body_colour,
                      static_cast<std::uint16_t>(page_first_row + 8U + nth),
                      page_centred_column(line.size())));
        ++nth;
      }
      page_footer_bar footer = page_footer(page, total, more, false);
      return draw_the_bar(f, ctx, image, footer.line, footer.words,
                          look_of_the_bar(box, footer.words));
    }
  }

  if (picture) {
    // The second pass: the box is on the screen and this is what goes in
    // it. A picture the host had the count of and not the record is two
    // lines instead, the way a refusal is.
    const unsigned nth = page - pages.text;
    if (art_is_here(state, nth)) {
      blit_art(box, state);
      return true;
    }
    unsigned line_nth = 0;
    for (const std::string_view line :
         {art_refusal.first, art_refusal.second}) {
      list_line said;
      said.add(line);
      static_cast<void>(
          draw_line(f, ctx, image, said, page_body_colour,
                    static_cast<std::uint16_t>(page_first_row + 8U + line_nth),
                    page_centred_column(line.size())));
      ++line_nth;
    }
    return true;
  }

  for (std::size_t drawn = 0; drawn < page_rows_per_pass && done < laid.lines;
       ++drawn, ++done) {
    const std::string_view line = laid.line[done];
    if (line.empty()) {
      continue;  // a paragraph break, on a row that was cleared
    }
    list_line row;
    row.add(line);
    if (!draw_line(f, ctx, image, row, page_body_colour,
                   static_cast<std::uint16_t>(page_first_row + done),
                   list_frame_left)) {
      break;  // the batch is full; the next arrival carries on from here
    }
  }
  state.set_screen_drawn(done);
  if (done < laid.lines) {
    return false;
  }

  page_footer_bar footer = page_footer(page, total, more, state.truncated());
  return draw_the_bar(f, ctx, image, footer.line, footer.words,
                      look_of_the_bar(box, footer.words));
}

/// Put the whole screen back, through the routine the program itself
/// leaves a full-screen view by.
///
/// The counterpart of `give_the_roster_back()` for a screen that took
/// more than the roster. Safe here for the reason the file's own header
/// gives: this seam opens nothing except from the party's own command
/// bar, so there is no vendor under it to paint over.
///
/// It repaints for whatever mode the program is in rather than putting it
/// on one, and it starts from the scaffold - so every cell this screen
/// covered is drawn again, which is what makes it a teardown rather than a
/// partial one.
void give_the_screen_back(const journal_facts& f, machine& box,
                          seam_context& ctx) {
  journal_state& state = box.journal();
  state.set_on_screen(false);
  state.set_drawn_signature(0);
  // The map, again, and this is the give-back that was found on a
  // display (M5-E4g, #332): the composer repaints the roster, which is
  // where the panel is drawn, and the automap's own points cannot see a
  // batch. Its panel stays *open* — the player asked for it and never
  // un-asked — so what it owes is the pixels, and its next arrival draws
  // them over the screen the program has just composed.
  box.automap().note_panel_painted_over();
  const auto image = static_cast<std::uint16_t>(ctx.image_base() / 16U);
  const std::array<std::uint16_t, 0> nothing{};
  static_cast<void>(ctx.call_program(
      static_cast<std::uint16_t>(image + f.profile.screen_paragraph),
      f.profile.screen_composer_offset, nothing));

  // **And one keystroke, so the program redraws its own command bar.**
  // Composing the screen is everything but the bar: the bar belongs to the
  // menu-bar routine, which is sitting in its key loop while all of this
  // happens and will not draw again until it returns. Without this the
  // screen comes back correctly with this seam's own `EXIT` still on the
  // bottom row, which is what the first driven attempt looked like.
  //
  // A space, because the routine answers a space by returning and the
  // adventuring loop answers a letter it does not know by going round
  // again - so the whole visible effect is the bar being drawn. Escape on
  // a program whose routine keeps a space to itself (`bar_return_scan`).
  static_cast<void>(
      ctx.inject_keystroke(f.bar_return_scan, f.bar_return_ascii));
}

/// The log has changed; a host may want to write it down.
///
/// Called only when something actually moved, which is what the flag on
/// the log is for: a seam that called out on every citation would have a
/// host rewriting its file for a line that was already at the top.
void tell_the_host_the_log_moved(machine& box, seam_context& ctx) {
  if (!box.journal().seen_changed()) {
    return;
  }
  (void)ctx.call_host(seam_host_service::journal_seen, 0);
}

/// Ask the host for an entry. What it answered is in `journal_state`
/// afterwards, whichever way it went — a callout nothing served leaves
/// `no_host`, which `ask()` put there before the call (journal.h).
void request(machine& box, seam_context& ctx, journal_citation what) {
  box.journal().ask(what);
  (void)ctx.call_host(seam_host_service::journal_open,
                      journal_open_argument(what));
  // And the entry's first picture, which is also how many it has (#328).
  //
  // **Asked here rather than at the first draw**, because the count is
  // half of how many pages the entry has and the reader needs that
  // before it draws anything — the footer says `1/3` on the page a
  // citation opens. Every answer carries the count, so an entry that is
  // prose costs one callout that answers zero and holds nothing.
  box.journal().ask_art(what, 0);
  (void)ctx.call_host(seam_host_service::journal_art,
                      journal_art_argument(what, 0));
  // Opening it is what takes the `*` off its line (#222). Only a line the
  // log already has: an entry the player asked for at the prompt was
  // never cited, so there is nothing to mark and nothing to write down.
  if (box.journal().mark_seen_read(what)) {
    tell_the_host_the_log_moved(box, ctx);
  }
}

/// Put the reader away. True when a give-back is on its way through a
/// batch, which is the caller's cue that nothing else happens this pass.
[[nodiscard]] bool close_reader(const journal_facts& f, machine& box,
                                seam_context& ctx, std::uint16_t ds) {
  journal_state& state = box.journal();
  // **Anything of this seam's on the glass has to be given back, whether
  // or not the paint finished.** `on_screen()` says the *last* pass of a
  // screen ran; `screen_drawn()` says the first one did. A full screen is
  // painted over successive arrivals and a driven run measured a
  // twenty-row page taking about 230 frames to settle (#305), so a player
  // pressing Escape while it goes up is not an edge case — and until this
  // read both, that Escape closed the reader and left a half-drawn page
  // standing with nothing coming to repaint it. The listing has had the
  // same hole since #222, over a shorter window, and this closes it too.
  const bool was_up = state.on_screen() || state.screen_drawn() != 0;
  const journal_reader_mode mode = state.reader();

  // **A page opened from the listing goes back to the listing** (#305),
  // which is what a person paging through several entries needs. Nothing
  // is given back:
  // the same screen is still taken, the cursor is where it was - and so
  // therefore is the page of the log, since #319 derives the one from the
  // other - and the listing's own first pass clears the box before it
  // draws.
  if (mode == journal_reader_mode::showing && state.page_from_list()) {
    state.set_reader(journal_reader_mode::listing);
    return false;
  }

  // **And there is one give-back left** (#346). It used to depend on what
  // had been taken - the roster's cells for a panel, the whole screen for
  // the listing and for a page - and asking the program to repaint more
  // than was covered is the M5-E2d bug. Everything this seam opens covers
  // the screen now, so the question has one answer and the composer is
  // the whole of it.
  state.set_reader(journal_reader_mode::closed);
  state.set_page_from_list(false);
  if (!was_up) {
    return false;
  }
  give_the_screen_back(f, box, ctx);
  static_cast<void>(ds);
  return true;
}

// ---------------------------------------------------------------------------
// The bar splice
// ---------------------------------------------------------------------------

/// Where the command sits in `bar` right now: the one-based index of its
/// separator, or zero if it is not there.
///
/// Both the test for "is it already spliced in" and the answer to "where
/// do I take it out from", which is why it is one function.
[[nodiscard]] unsigned find_notes(cpu::processor& cpu, std::uint16_t ds,
                                  std::uint16_t bar, std::uint8_t length) {
  if (length < notes_item_length) {
    return 0;
  }
  for (unsigned index = 1; index + notes_item_length - 1 <= length; ++index) {
    bool all = true;
    for (unsigned nth = 0; nth < notes_item_length && all; ++nth) {
      all =
          cpu.read_byte(ds, at(bar, static_cast<std::uint16_t>(index + nth))) ==
          notes_item[nth];
    }
    if (all) {
      return index;
    }
  }
  return 0;
}

/// Put the command on `bar`, after its last. False and nothing written if
/// the string is not the shape the facts say - empty, longer than the slot
/// it sits in, too long to take six more characters, or already carrying
/// this command.
///
/// **Appended rather than inserted**, which is the one place this departs
/// from `seam_encamp_fix.cpp`. The Fix inserts before its bar's last
/// command because that bar ends with the way out of the screen and a
/// command after it would read oddly; this bar has no such item, the
/// mock-up this was designed from puts the new word at the end, and
/// appending has to know even less about the program's string than
/// inserting does - it never looks for a separator, because the item
/// carries its own.
[[nodiscard]] bool splice_in(cpu::processor& cpu, std::uint16_t ds,
                             std::uint16_t bar) {
  const std::uint8_t length = cpu.read_byte(ds, bar);
  if (length == 0 || length > menu_bar_capacity ||
      length + notes_item_length > menu_bar_capacity) {
    return false;
  }
  if (find_notes(cpu, ds, bar, length) != 0) {
    return false;  // already there: this pass is not the first.
  }
  for (unsigned nth = 0; nth < notes_item_length; ++nth) {
    cpu.write_byte(ds, at(bar, static_cast<std::uint16_t>(length + 1U + nth)),
                   notes_item[nth]);
  }
  cpu.write_byte(ds, bar,
                 static_cast<std::uint8_t>(length + notes_item_length));
  return true;
}

/// Take it back out, leaving the program's own string exactly as it was.
/// False if it was not there, which is not an error: the pass that could
/// not splice it in is the pass that has nothing to take out.
[[nodiscard]] bool splice_out(cpu::processor& cpu, std::uint16_t ds,
                              std::uint16_t bar) {
  const std::uint8_t length = cpu.read_byte(ds, bar);
  if (length > menu_bar_capacity) {
    return false;
  }
  const unsigned index = find_notes(cpu, ds, bar, length);
  if (index == 0) {
    return false;
  }
  // Everything after the item moves down over it. Appending means there is
  // normally nothing to move, but taking it out from wherever it is found
  // costs one loop and does not care how it got there.
  for (unsigned nth = index + notes_item_length; nth <= length; ++nth) {
    const std::uint8_t byte =
        cpu.read_byte(ds, at(bar, static_cast<std::uint16_t>(nth)));
    cpu.write_byte(
        ds, at(bar, static_cast<std::uint16_t>(nth - notes_item_length)), byte);
  }
  cpu.write_byte(ds, bar,
                 static_cast<std::uint8_t>(length - notes_item_length));
  return true;
}

/// A screenful forward or back, on whichever of the two paged things is
/// up (M5-E4e, #319).
///
/// **They stop at the ends rather than wrapping**, which is the rule the
/// cursor this replaced followed and for the same reason: a list with a
/// top and a bottom that jumped from one to the other would lose a player
/// who was holding a key down.
///
/// **The listing's page is a jump of its cursor**, which is why turning
/// one needs no state of its own: the screenful on the screen is the
/// cursor's own page (`draw_the_list()`), so putting the cursor on the
/// first row of the next one *is* replacing the screenful. The move
/// clamps to the log, so `NEXT` onto a short last page lands on its last
/// row rather than past it - and that row is still on the page it was
/// asked for.
///
/// The page count is worked out here rather than kept, off the log as it
/// stands this instant: the log grows underneath a reader that is looking
/// at it, and a count remembered from the pass that drew the screen would
/// be a page short of the truth.
void turn_the_page(journal_state& state, int by) {
  if (state.reader() == journal_reader_mode::listing) {
    const std::size_t pages = list_pages(state.seen().size());
    const std::size_t at = state.list_cursor() / list_rows_visible;
    if (by > 0 ? at + 1U >= pages : at == 0) {
      return;  // stops at the ends rather than wrapping
    }
    const std::size_t want = by > 0 ? at + 1U : at - 1U;
    const auto here = static_cast<std::ptrdiff_t>(state.list_cursor());
    const auto there = static_cast<std::ptrdiff_t>(want * list_rows_visible);
    state.move_list_cursor(static_cast<int>(there - here));
    return;
  }
  if (by > 0) {
    if (state.page() + 1U < state.page_count()) {
      state.set_page(static_cast<std::uint16_t>(state.page() + 1U));
    }
    return;
  }
  if (state.page() != 0) {
    state.set_page(static_cast<std::uint16_t>(state.page() - 1U));
  }
}

/// The bar's words as they stand this instant, for a key to act on: the
/// listing's by the cursor's own page, an entry's by the page it is on.
/// Worked out and never kept, for `turn_the_page()`'s reason: the log
/// grows under a reader that is looking at it.
[[nodiscard]] bar_word_set bar_words_now(const journal_state& state) {
  if (state.reader() == journal_reader_mode::listing) {
    return active_bar_words(
        static_cast<unsigned>(state.list_cursor() / list_rows_visible),
        static_cast<unsigned>(list_pages(state.seen().size())));
  }
  const unsigned total = count_pages(state).total();
  const unsigned page = state.page() < total ? state.page() : total - 1U;
  return active_bar_words(page, total);
}

/// The bar has changed what it draws, and nothing else on the screen has:
/// the signature is the whole of it, so the next arrival draws the bar and
/// the rows it already has stay as they are. A picture is the exception,
/// because its second pass is the picture and not the bar.
void redraw_the_bar(journal_state& state) {
  state.set_drawn_signature(0);
  if (state.reader() == journal_reader_mode::showing &&
      state.page() >= count_pages(state).text) {
    state.set_screen_drawn(0);
  }
}

/// Settle the highlight on a word the screenful has, and say so if that
/// moved it. A word a page turn dropped from the bar is the first one.
void keep_the_bar_word(journal_state& state, const bar_word_set& words,
                       std::uint8_t kept) {
  const std::uint8_t now = words.id[lit_word(words, kept)];
  if (now != state.bar_word()) {
    state.set_bar_word(now);
    redraw_the_bar(state);
  }
}

/// Left and Right with `modern-controls` on (#471): the highlight steps through
/// the words this screenful's bar has, **wrapping at both ends** as the
/// program's own bar does. The listing's has no highlight until the first
/// of these, which lights its first word and leaves Return the row's until
/// then; Up and Down give it back (`give_the_rows_the_bar()`).
void step_the_bar(journal_state& state, int by) {
  const bar_word_set words = bar_words_now(state);
  if (state.reader() == journal_reader_mode::listing &&
      !bar_is_taken_up(state)) {
    state.set_bar_focus(true);
    state.set_bar_word(words.id[0]);
    redraw_the_bar(state);
    return;
  }
  const std::size_t at = lit_word(words, state.bar_word());
  const std::size_t to =
      (at + words.count + (by < 0 ? words.count - 1U : 1U)) % words.count;
  keep_the_bar_word(state, words, words.id[to]);
}

/// Up and Down with `modern-controls` on: the listing's rows are the thing
/// being moved again, so Return opens one.
void give_the_rows_the_bar(journal_state& state) {
  if (state.bar_focus()) {
    state.set_bar_focus(false);
    redraw_the_bar(state);
  }
}

/// Return with `modern-controls` on, on whichever bar is up (#471): take the
/// highlighted command, by the route its letter takes. True when the
/// screen is on its way back through a batch.
[[nodiscard]] bool take_the_bar(const journal_facts& f, machine& box,
                                seam_context& ctx, std::uint16_t ds) {
  journal_state& state = box.journal();
  const bar_word_set before = bar_words_now(state);
  const std::uint8_t word = before.id[lit_word(before, state.bar_word())];
  if (word == 2) {  // EXIT
    return close_reader(f, box, ctx, ds);
  }
  turn_the_page(state, word == 0 ? 1 : -1);
  // The bar the new screenful has may not have the word that was
  // highlighted: `NEXT` is gone on the last one.
  keep_the_bar_word(state, bar_words_now(state), word);
  return false;
}

/// Everything one arrival does with the keyboard. True when the screen is
/// on its way back through a batch, which is the caller's cue that it is
/// finished for this pass.
///
/// `claimed` says whether a keystroke was taken off the buffer at all,
/// which the poll point does not care about and the blocking read must
/// (`key_ignored_ascii`).
[[nodiscard]] bool handle_keys(const journal_facts& f, machine& box,
                               seam_context& ctx, std::uint16_t ds,
                               bool& claimed) {
  journal_state& state = box.journal();
  if (state.reader() == journal_reader_mode::closed) {
    // With the reader down no key is this seam's: `Notes` is a command on
    // the party's own bar, and the routine answers its letter.
    claimed = false;
    return false;
  }
  std::uint16_t key = 0;
  const bool bar_keys = modern_controls_on(box);
  const claimable which =
      claim_key(f, box.processor(), ds, state.reader(), bar_keys, key);
  claimed = which != claimable::none;
  switch (which) {
    case claimable::none:
      return false;
    case claimable::close:
      return close_reader(f, box, ctx, ds);
    case claimable::back:
      // Backspace: a screenful back, which is the listing as well as an
      // entry (#319). It used to step `page()` on the listing too, where
      // `page()` is the *entry's* page number and nothing on that screen
      // reads it: the key did nothing a player could see.
      turn_the_page(state, -1);
      return false;
    case claimable::page_next:
      turn_the_page(state, 1);
      return false;
    case claimable::page_prev:
      turn_the_page(state, -1);
      return false;
    case claimable::step_back:
      state.move_list_cursor(-1);
      give_the_rows_the_bar(state);
      return false;
    case claimable::step_forward:
      state.move_list_cursor(1);
      give_the_rows_the_bar(state);
      return false;
    case claimable::bar_left:
      step_the_bar(state, -1);
      return false;
    case claimable::bar_right:
      step_the_bar(state, 1);
      return false;
    case claimable::bar_take:
      return take_the_bar(f, box, ctx, ds);
    case claimable::swallow:
      // Taken off the buffer and dropped. Nothing on the screen changes,
      // so nothing is drawn: the signature the next arrival computes is
      // the one already on the glass.
      return false;
    case claimable::accept: {
      // Return on the list opens the line it is pointing at, and that is
      // the only thing Return does: since #346 the listing is the only
      // screen this seam opens from, so there is no prompt for it to
      // answer either.
      const std::span<const journal_seen_row> rows = state.seen();
      if (bar_keys && bar_is_taken_up(state)) {
        // The highlight is up, or there are no rows for Return to open
        // (#471): it takes the highlighted command, which is the way out
        // when the log is empty.
        return take_the_bar(f, box, ctx, ds);
      }
      if (rows.empty()) {
        return false;
      }
      const journal_citation wanted = rows[state.list_cursor()].what;
      // **The screen is not given back** (#305). The page is drawn in the
      // box the listing is drawn in, out of the same two routines, so it
      // takes that screen over rather than handing it back and taking it
      // again - and nothing is batched here, so the page is painted on
      // this same pass.
      //
      // What the old shape did is worth keeping in view, because it is
      // what this replaces: it composed the adventuring screen back and
      // then opened the entry in the roster panel, which meant the page
      // had to wait for the composer's batch to finish or be painted over
      // by it (#233).
      request(box, ctx, wanted);
      state.set_page_from_list(true);
      state.set_reader(journal_reader_mode::showing);
      state.set_page(0);
      return false;
    }
  }
  return false;
}

/// Make sure the buffer holds the picture the page that is up wants
/// (#328).
///
/// One picture at a time, because the buffer is the page's whole box
/// packed and a page shows one; and a callout only when what is held is
/// not what is wanted, because a callout on every arrival would copy
/// twelve kilobytes at the program's own polling rate.
///
/// It also **clamps a page that has run past the end**, which is the one
/// place that can happen: the count comes from a host, and a host that
/// answered a count and then stopped answering — no store, a store
/// swapped under a running game — would leave the reader on a page
/// number nothing can draw. The last page is the honest answer, and it is
/// the same one `walk_pages()` gives for a text page past the end. It is
/// clamped against what the last render worked out rather than against a
/// fresh count, so the clamp costs nothing and lands one arrival later.
///
/// **The two early outs are the cost of this**, and they are why it may
/// run on every arrival at all: this point fires tens of times a frame,
/// and counting the pages means walking the whole delivered text. An
/// entry with no pictures — which is most of a journal — never gets that
/// far.
void fetch_art_if_wanted(machine& box, seam_context& ctx) {
  journal_state& state = box.journal();
  if (state.reader() != journal_reader_mode::showing) {
    return;
  }
  if (state.page_count() != 0 && state.page() >= state.page_count()) {
    state.set_page(static_cast<std::uint16_t>(state.page_count() - 1U));
    return;
  }
  if (state.art_count() == 0) {
    return;  // an entry that is prose: nothing to fetch and nothing to page to
  }
  const reader_pages pages = count_pages(state);
  if (state.page() < pages.text) {
    return;  // a page of the entry's own text: no picture is wanted
  }
  if (state.page() >= pages.total()) {
    return;  // past the end; the clamp above catches it once a render says so
  }
  const unsigned nth = state.page() - pages.text;
  if (art_was_asked(state, nth)) {
    return;  // held, or asked for and not given: either way, asked
  }
  state.ask_art(state.entry(), static_cast<std::uint8_t>(nth));
  (void)ctx.call_host(
      seam_host_service::journal_art,
      journal_art_argument(state.entry(), static_cast<std::uint8_t>(nth)));
}

/// Draw the reader if it is up, is not covered, and what would be drawn is
/// not already there.
void draw_if_wanted(const journal_facts& f, machine& box, seam_context& ctx,
                    std::uint16_t ds) {
  journal_state& state = box.journal();
  cpu::processor& cpu = box.processor();
  if (state.reader() == journal_reader_mode::closed || state.covered() ||
      !has_roster(f, cpu, ds)) {
    return;
  }

  // Before anything is measured against the last frame, because it can
  // change what would be drawn (#328).
  fetch_art_if_wanted(box, ctx);

  // Everything the screen is drawn from, as one number.
  std::uint32_t drawn = 2166136261U;
  const auto mix = [&drawn](std::uint32_t value) noexcept {
    drawn = (drawn ^ value) * 16777619U;
    drawn ^= drawn >> 13U;
  };
  mix(static_cast<std::uint32_t>(state.reader()));
  // The list is drawn from the log and the cursor, so both are in the
  // signature: a line arriving at the top while the screen is up is a
  // screen that has to be drawn again, and the cursor is also what says
  // which page of the log is on it (#319).
  mix(static_cast<std::uint32_t>(state.seen().size()));
  mix(static_cast<std::uint32_t>(state.list_cursor()));
  mix(journal_open_argument(state.entry()));
  mix(state.page());
  mix(static_cast<std::uint32_t>(state.delivery()));
  // And the picture the buffer is holding (#328): a page that is a
  // picture is drawn from these three and from nothing else the mix
  // above already carries, so a picture arriving after the page it
  // belongs to went up is a screen that has to be drawn again.
  mix(static_cast<std::uint32_t>(state.art_count()));
  mix(static_cast<std::uint32_t>(state.art_nth()));
  mix(static_cast<std::uint32_t>(state.art_ready() ? 1U : 0U));
  if (drawn == 0) {
    // Zero is this seam's "nothing has been drawn" (journal.h), so it is
    // not allowed to be a real answer.
    drawn = 1;
  }
  if (drawn == state.drawn_signature() && state.on_screen()) {
    return;
  }

  // **Neither of these is this seam's pixels** (#222, #305, #346): the
  // program draws both, out of the same two routines every Gold Box
  // screen is made of, so there is no buffer to rasterize and no font to
  // read. A pass at a time — until the last one the signature is left
  // alone, so the next arrival comes back here and carries on rather than
  // deciding the screen is already right.
  const bool finished = state.reader() == journal_reader_mode::listing
                            ? draw_the_list(f, box, ctx)
                            : draw_the_page(f, box, ctx);
  if (finished) {
    state.set_on_screen(true);
    state.set_drawn_signature(drawn);
  }
}

// ---------------------------------------------------------------------------
// The handlers
// ---------------------------------------------------------------------------

/// The workhorse: the program is asking whether a key is waiting, which is
/// where it is between commands.
template <const journal_facts& F>
void at_key_pending(machine& box, seam_context& ctx) {
  const journal_facts& f = F;
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(f, cpu, ctx);
  if (ds == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (!has_roster(f, cpu, ds)) {
    // Not a screen this reader can be on, so **its keys are nobody's
    // here**: a key claimed where nothing can be drawn is a key the
    // player pressed and saw no answer to. A screen that is open and not
    // drawable is not closed, only unrendered — it comes up when a screen
    // with a roster does, which is the same rule the covered-cells test
    // follows one step in.
    return;
  }
  bool claimed = false;
  const bool batched = handle_keys(f, box, ctx, ds, claimed);
  if (claimed) {
    answer_the_read_behind(f, box, ctx);
  }
  if (batched) {
    // The screen is on its way back through a batch. Nothing else this
    // pass.
    return;
  }
  draw_if_wanted(f, box, ctx, ds);
}

/// The program is about to wait for a key.
///
/// This one **draws too**, unlike the automap's point at the same address.
/// The automap has nothing to draw at a blocking wait because the party
/// cannot have moved; this seam paints a screen over several arrivals, and
/// the program can go to a blocking read part-way through one — inside
/// the BIOS, where the poll point is not reached again until a key
/// arrives. A reader that only drew at the poll would stop half-painted
/// until the player pressed something.
///
/// **And a key taken here is answered**, because the program is already
/// committed to being handed one. `key_ignored_ascii` is the whole of
/// that argument; without it this point takes one key and the program
/// sleeps through the next.
///
/// **Answered only if nothing else already has** (#325). A give-back
/// posts the space that makes the menu-bar routine return, and that
/// space is an answer to this read. Put the ignorable key behind it and
/// the program's read routine, which drains its buffer after the key it
/// takes and acts on the last one, threw the space away: the screen came
/// back and the bar never did, on exactly the presses that landed here
/// rather than at the poll. One keystroke answers a read, whichever it is.
template <const journal_facts& F>
void at_key_read(machine& box, seam_context& ctx) {
  const journal_facts& f = F;
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(f, cpu, ctx);
  if (ds == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (!has_roster(f, cpu, ds)) {
    return;
  }
  bool claimed = false;
  const bool batched = handle_keys(f, box, ctx, ds, claimed);
  if (claimed && no_key_waiting(cpu)) {
    static_cast<void>(
        ctx.inject_keystroke(key_ignored_scan, key_ignored_ascii));
  }
  if (batched) {
    return;
  }
  draw_if_wanted(f, box, ctx, ds);
}

/// The program is about to put a message in its message box. Is it citing
/// an entry?
template <const journal_facts& F>
void at_message_box(machine& box, seam_context& ctx) {
  const journal_facts& f = F;
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(f, cpu, ctx);
  if (ds == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t sp = regs[cpu::reg16::sp];
  const far_pointer where{
      .offset = cpu.read_word(ss, at(sp, f.box_frame_string_offset)),
      .segment = cpu.read_word(ss, at(sp, f.box_frame_string_segment))};
  if (!followable(where, 1)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  journal_state& state = box.journal();

  // The program's own message boundary, taken rather than guessed: the
  // flag the box is asked to home and clear itself with is the script's
  // "this is a new message", and everything after it without the flag is
  // the same message continuing. Emptying the window here is what stops
  // a number appended to one sentence from being read against the one
  // before it.
  const std::uint16_t clear =
      f.box_clear_is_byte ? cpu.read_byte(ss, at(sp, f.box_frame_clear))
                          : cpu.read_word(ss, at(sp, f.box_frame_clear));
  if (clear != 0) {
    state.forget_citation();
  }

  const std::uint8_t length = cpu.read_byte(where.segment, where.offset);
  if (length == 0) {
    return;
  }
  const auto take =
      static_cast<std::uint8_t>(std::min<std::size_t>(length, longest_message));
  if (!followable(where, static_cast<std::uint32_t>(take) + 1U)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  std::array<char, longest_message> drawn{};
  for (std::uint8_t i = 0; i < take; ++i) {
    drawn[i] = static_cast<char>(cpu.read_byte(
        where.segment, at(where.offset, static_cast<std::uint16_t>(i + 1))));
  }

  const journal_citation cited =
      state.note_drawn_text(std::string_view{drawn.data(), take});
  if (!cited) {
    return;
  }

  // Into the log first, with the moment the game said it: the machine's
  // own seeded wall clock, which is the host's instant plus the virtual
  // time since (`machine/platform.h`). Derived rather than read, so
  // nothing here goes near the host's clock and a replay gets the same
  // answer twice.
  // Every one the drawing named, not only the first: the city hall
  // names four proclamations in one sentence (#232), and a player who
  // reads the first wants the other three on the list with their `*`.
  // Last-named first, because the log puts each new line on top and the
  // list should read in the order the game said them.
  const wall_time when = box.wall().at(box.time());
  const std::span<const journal_citation> all = state.cited_all();
  for (std::size_t i = all.size(); i > 0; --i) {
    state.note_seen(all[i - 1], when.month, when.day, when.hour, when.minute);
  }
  tell_the_host_the_log_moved(box, ctx);

  // **And that is the whole of it** (M5-E4h, #346). A citation used to
  // open the entry as well: it asked the host for the text and the first
  // picture and put a page on the screen with nobody having pressed
  // anything. It does not any more.
  //
  // The reason is the player's rather than the machine's. Beside the full
  // screen the `Notes` listing opens, the roster-sized panel a citation
  // had to use read as a second, poorer reader — and a citation fires
  // inside a script's own narration, where an NPC can be in the viewport
  // and the program's screen composer is not a give-back that may be used
  // (M5-E2d), so it could never have had the better one. The game's own
  // narration is what tells a player a note arrived; the line above is
  // what lets them find it afterwards, with its `*` still on it because
  // nothing has been read.
  //
  // So this seam draws nothing a player did not ask for, which is why the
  // fidelity claim at the top of this file is no longer narrower than the
  // automap's. Nothing is asked of a host either: the text and the
  // pictures are fetched when an entry is opened, and a citation of an
  // entry nobody opens costs one `journal_seen` callout and no more.
}

/// A script's citation command is about to print its sentence
/// (`citation_call`): the entry it names goes on the log, and nothing else
/// happens, as at a citation in the narration (`at_message_box`).
template <const journal_facts& F>
void at_citation_command(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (data_segment(F, cpu, ctx) == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t number = cpu.read_word(
      regs[cpu::sreg::ss],
      static_cast<std::uint16_t>(regs[cpu::reg16::bp] - F.citation_number));
  if (number == 0 || number > largest_entry) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const wall_time when = box.wall().at(box.time());
  box.journal().note_seen({.kind = journal_kind::entry, .number = number},
                          when.month, when.day, when.hour, when.minute);
  tell_the_host_the_log_moved(box, ctx);
}

/// A box region is about to be cleared. If it meets the panel's cells,
/// something else is taking the screen there.
void at_clear_region(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t sp = regs[cpu::reg16::sp];

  // At the routine's entry the stack holds its far return address and then
  // its four arguments, each a word whose low byte is the value: bottom,
  // right, top, left, in the order the program's own callers push them.
  constexpr std::uint16_t frame_bottom = 4;
  constexpr std::uint16_t frame_right = 6;
  constexpr std::uint16_t frame_top = 8;
  constexpr std::uint16_t frame_left = 10;

  const auto bottom = cpu.read_byte(ss, at(sp, frame_bottom));
  const auto right = cpu.read_byte(ss, at(sp, frame_right));
  const auto top = cpu.read_byte(ss, at(sp, frame_top));
  const auto left = cpu.read_byte(ss, at(sp, frame_left));
  if (bottom < top || right < left) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (automap_state::rect_meets_panel(bottom, right, top, left)) {
    box.journal().set_covered(true);
  }
}

/// The whole screen is about to be cleared, which certainly includes these
/// cells.
void at_clear_screen(machine& box, seam_context& ctx) {
  (void)ctx;
  box.journal().set_covered(true);
}

/// The party roster is on the screen again: these cells are the reader's
/// to claim once more.
void at_roster_drawn(machine& box, seam_context& ctx) {
  (void)ctx;
  box.journal().set_covered(false);
}

// ---------------------------------------------------------------------------
// The definition
// ---------------------------------------------------------------------------

/// A command bar is about to go out: put the command on it.
///
/// Declines quietly on anything unexpected - a data segment that is not
/// where the fact table says, a string that is not the shape the facts
/// say - and the player sees the game's own bar, which is the failure
/// this mechanism is supposed to have (`docs/seams.md` §2).
void bar_before(const journal_facts& f, machine& box, seam_context& ctx,
                std::uint16_t bar) {
  // **The party's own bar routine is live from here**, which is what
  // says a seam may take the whole screen and give it back (#305,
  // `journal.h`'s `bar_live()`). Recorded before anything is checked,
  // because it is a fact about where the machine is rather than about
  // whether the splice worked - and cleared at the return below, which
  // the routine always comes back through.
  box.journal().set_bar_live(true);
  box.journal().forget_bar_highlight();
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(f, cpu, ctx);
  if (ds == 0) {
    return;
  }
  // **Where the highlight was before this call** (#330). The routine is
  // about to be handed a bar with one group more than the program's own,
  // and the only way it can move this byte is by matching a command - so
  // the value here is the value the seam-off run leaves when the command
  // matched is this seam's. Read before the splice, because after it the
  // bar is not the program's.
  box.journal().note_bar_highlight(
      cpu.read_byte(ds, f.profile.data_bar_highlight));
  if (splice_in(cpu, ds, bar)) {
    // Held until the return takes it out, which is where a player sitting
    // at the bar switches the seam off (#627): the stop is owed then.
    ctx.set_scratch(word_spliced_segment, ds);
    ctx.set_scratch(word_spliced_bar, bar);
    ctx.hold(true);
  }
}

/// The bar has come back with a letter. Take the command off it, and if
/// the letter is this seam's, open the reader.
///
/// The splice comes out **unconditionally and first**: outside the one
/// call that drew it, the program's string is the program's string, byte
/// for byte. Everything after that is allowed to decline.
///
/// A letter this seam does not own is left entirely alone. So is this
/// seam's own letter when the reader is already up - the player can see
/// the reader, and the way out of it is the way out of it. And the
/// program is *never* stopped from seeing the `N`: it compares what came
/// back against its own commands, matches none of them, and goes round
/// the loop again, which is what makes adding a letter safe at all.
///
/// **And the highlight comes off this seam's own command** (#330), which
/// is the second thing a spliced bar owes back. The routine sets the
/// shared highlight byte to the group of whatever command it matched, and
/// the group it is sitting on is the one drawn white end to end - so
/// choosing `Notes` left the byte on a group only this seam had put
/// there, and the bar came back with `Notes` in the highlight's white
/// while every word beside it wore the initial-white-and-green tail.
/// Measured with `--watch 6B2B` on a real run: `01` on the adventuring
/// bar after a load, `07` from the frame `N` was pressed, and `07` still
/// after the give-back, which is the maintainer's frame exactly.
///
/// **What it is put back to is what the routine was entered with**, and
/// that is #304's rule reduced to the case this bar has rather than a
/// different rule. The Fix is *inserted*, so every group after it is
/// renumbered and the way back is to step down by one; `Notes` is
/// *appended*, so groups one to six mean the same thing on both bars and
/// the only value that is not the program's is the last. What the program
/// would have left there is measurable: the byte moves only when the
/// routine matches a command, `N` matches none of the program's, and a
/// run with the seam off leaves it exactly as the routine found it. So
/// this reproduces the seam-off byte rather than approximating it.
///
/// **Only where the bar was spliced, and only for this seam's letter.**
/// `splice_out()` says whether the string that came back was the one this
/// seam wrote, `bar_highlight_known()` says whether the pass in was this
/// seam's, and nothing is written unless both hold and the command chosen
/// was `Notes` - so a run that never opens the journal never writes here.
void bar_after(const journal_facts& f, machine& box, seam_context& ctx,
               std::uint16_t bar) {
  box.journal().set_bar_live(false);
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(f, cpu, ctx);
  if (ds == 0) {
    return;
  }
  const bool was_spliced = splice_out(cpu, ds, bar);
  ctx.set_scratch(word_spliced_segment, 0);
  ctx.set_scratch(word_spliced_bar, 0);
  ctx.hold(false);

  const cpu::registers& regs = cpu.regs();
  const std::uint8_t out_flag = cpu.read_byte(
      regs[cpu::sreg::ss],
      static_cast<std::uint16_t>(regs[cpu::reg16::bp] - f.frame_out_flag));
  if (out_flag != 0 || regs.get(cpu::reg8::al) != notes_key_ascii) {
    return;
  }
  journal_state& state = box.journal();
  if (was_spliced && state.bar_highlight_known()) {
    cpu.write_byte(ds, f.profile.data_bar_highlight, state.bar_highlight());
  }
  if (state.reader() != journal_reader_mode::closed) {
    return;
  }
  state.set_reader(journal_reader_mode::listing);
}

/// Switched off between a bar's call and its return (#627): the command
/// comes off the program's string here, since the return that would have
/// taken it off is a point of a seam that is off now.
///
/// **Safe at whatever instruction this lands on**, because the menu-bar
/// routine copies the bar it is handed into its own frame at its entry,
/// on both programs, and draws and matches from that copy. So the call
/// that is running keeps the word it was handed until it returns, and the
/// next call is handed the program's own string: the bar is the program's
/// from its next draw. And `Notes` is appended, so taking it out writes
/// the length byte alone (`splice_out()`).
///
/// The highlight is left where it is: the call still running has the
/// word, so a highlight on it is a highlight on its own bar, and a value
/// past the next bar's last group is one the routine puts back to the
/// first itself.
void switched_off(machine& box, seam_context& ctx) {
  journal_state& state = box.journal();
  state.set_bar_live(false);
  state.forget_bar_highlight();
  const std::uint16_t ds = ctx.scratch(word_spliced_segment);
  if (ds == 0) {
    return;
  }
  static_cast<void>(
      splice_out(box.processor(), ds, ctx.scratch(word_spliced_bar)));
  ctx.set_scratch(word_spliced_segment, 0);
  ctx.set_scratch(word_spliced_bar, 0);
}

/// On a program whose bar answers with a word's number, make the replaced
/// command's entry in its table `Notes`' (`data_menu_answers`). False, and
/// nothing written, when the table has no such entry; true at once where
/// the routine answers with the letter.
[[nodiscard]] bool answer_for_notes(const journal_facts& f, cpu::processor& cpu,
                                    std::uint16_t ds) {
  if (f.data_menu_answers == 0) {
    return true;
  }
  for (unsigned nth = 0; nth < menu_answer_entries; ++nth) {
    const auto entry =
        at(f.data_menu_answers, static_cast<std::uint16_t>(2U * nth));
    if (cpu.read_byte(ds, at(entry, 1)) == f.bar_word_replaced) {
      cpu.write_byte(ds, entry, f.notes_answer);
      cpu.write_byte(ds, at(entry, 1), notes_key_ascii);
      return true;
    }
  }
  return false;
}

/// Whether the bar routine's answer, at its return, is `Notes`: the letter,
/// with the loop's out-parameter saying a word was chosen, or the word's
/// number, with the program's flag saying so (`data_menu_out_flag`).
[[nodiscard]] bool answered_notes(const journal_facts& f, cpu::processor& cpu,
                                  std::uint16_t ds) {
  const cpu::registers& regs = cpu.regs();
  if (f.data_menu_answers != 0) {
    return cpu.read_byte(ds, f.data_menu_out_flag) == 0 &&
           regs.get(cpu::reg8::al) == f.notes_answer;
  }
  const std::uint8_t out_flag = cpu.read_byte(
      regs[cpu::sreg::ss],
      static_cast<std::uint16_t>(regs[cpu::reg16::bp] - f.frame_out_flag));
  return out_flag == 0 && regs.get(cpu::reg8::al) == notes_key_ascii;
}

/// The menu-bar routine has cut its own copy of the bar it was handed into
/// groups (`menu_groups_parsed`, #609): on the party's bar, write `Notes`
/// over the word of the group whose command letter is `bar_word_replaced`,
/// move what follows it along, and tell the routine's table where each
/// group now begins and ends. The count of groups is the program's.
///
/// **Whose bar it is** is the routine's far return, two words above its
/// `BP`: the loop's call with the party's bar (`view_bar_return`) in the
/// segment the manager's word says the loop is at. Anybody else's bar is
/// left alone, quietly, because this point is reached for every bar there
/// is, the move mode's among them.
///
/// **Into the routine's copy, not the loop's string**: the loop's is a
/// stack temporary of exactly its own length, and the routine's has room
/// for forty. The copy is the routine's own and goes when it returns, so
/// nothing of the program's is held, and a seam switched off while it is
/// up leaves the running call its word and the next one the program's.
///
/// **The same count, the same numbering**: the word goes where a word
/// was, so the highlight's value means the same group on this bar and on
/// the program's, and nothing has to be put back when the call returns.
/// The routine matches a key against the bar's capitals, so `N` is
/// answered and the replaced command's letter is none of the bar's.
///
/// **Not while the overhead view is up** (`data_overhead_view`): the
/// replaced command is the one that takes it down, and with this seam on
/// from the start nothing puts it up.
template <const journal_facts& F>
void at_menu_groups_parsed(machine& box, seam_context& ctx) {
  const journal_facts& f = F;
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(f, cpu, ctx);
  if (ds == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const std::uint16_t adventure = adventure_segment(f, cpu, ctx);
  if (adventure == 0 || cpu.read_word(ss, at(bp, 4)) != adventure ||
      cpu.read_word(ss, at(bp, 2)) != f.profile.view_bar_return) {
    return;
  }
  box.journal().set_bar_live(true);
  if (cpu.read_byte(ds, f.data_overhead_view) != 0) {
    return;
  }
  const auto bar = static_cast<std::uint16_t>(bp - f.profile.menu_local_bar);
  const auto table = static_cast<std::uint16_t>(bp - f.menu_group_table);
  const std::uint8_t length = cpu.read_byte(ss, bar);
  const std::uint8_t groups = cpu.read_byte(ss, at(table, 1));
  if (find_notes(cpu, ss, bar, length) != 0) {
    return;  // offered again: already there
  }
  if (length == 0 || length > f.profile.menu_bar_capacity || groups == 0 ||
      groups > menu_most_groups) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  // The group the word goes over: the one that begins with the replaced
  // command's letter. A bar without it is not the bar the facts describe.
  unsigned nth = 0;
  std::uint8_t first = 0;
  std::uint8_t last = 0;
  for (unsigned group = 1; group <= groups && nth == 0; ++group) {
    first =
        cpu.read_byte(ss, at(table, static_cast<std::uint16_t>(2U * group)));
    last = cpu.read_byte(
        ss, at(table, static_cast<std::uint16_t>((2U * group) + 1U)));
    if (first != 0 && first <= last && last <= length &&
        cpu.read_byte(ss, at(bar, first)) == f.bar_word_replaced) {
      nth = group;
    }
  }
  const unsigned word = notes_item_length - 1U;  // without its separator
  const unsigned was = nth == 0 ? 0U : (last - first) + 1U;
  // The routine's string may be longer than the screen is wide.
  const unsigned room =
      std::min(f.profile.menu_bar_capacity, menu_bar_capacity);
  if (nth == 0 || was > word || length + (word - was) > room ||
      !answer_for_notes(f, cpu, ds)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const unsigned grown = word - was;

  // What follows the word moves along, last character first; then the
  // word, the length, this group's end and every later group's two ends.
  for (unsigned from = length; from > last; --from) {
    cpu.write_byte(
        ss, at(bar, static_cast<std::uint16_t>(from + grown)),
        cpu.read_byte(ss, at(bar, static_cast<std::uint16_t>(from))));
  }
  for (unsigned put = 0; put < word; ++put) {
    cpu.write_byte(ss, at(bar, static_cast<std::uint16_t>(first + put)),
                   notes_item[put + 1U]);
  }
  cpu.write_byte(ss, bar, static_cast<std::uint8_t>(length + grown));
  cpu.write_byte(ss, at(table, static_cast<std::uint16_t>((2U * nth) + 1U)),
                 static_cast<std::uint8_t>(last + grown));
  for (unsigned group = nth + 1U; group <= groups; ++group) {
    for (const unsigned end : {2U * group, (2U * group) + 1U}) {
      const auto where = at(table, static_cast<std::uint16_t>(end));
      cpu.write_byte(
          ss, where,
          static_cast<std::uint8_t>(cpu.read_byte(ss, where) + grown));
    }
  }
  ctx.set_scratch(word_copy_spliced, 1);
}

/// The party's bar has come back (`view_bar_return`, #609): if the routine
/// answered this seam's `N`, open the log. Any other answer is the loop's,
/// and so is this one once the log is open: the loop compares the letter
/// with its own commands, matches none and goes round. Nothing is written
/// to the machine here; the highlight stays on the word chosen, as the
/// program leaves it on a command that keeps the party at the bar.
template <const journal_facts& F>
void at_copy_bar_after(machine& box, seam_context& ctx) {
  const journal_facts& f = F;
  journal_state& state = box.journal();
  state.set_bar_live(false);
  const bool was_spliced = ctx.scratch(word_copy_spliced) != 0;
  ctx.set_scratch(word_copy_spliced, 0);
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = data_segment(f, cpu, ctx);
  if (ds == 0 || !was_spliced || !answered_notes(f, cpu, ds)) {
    return;
  }
  if (state.reader() != journal_reader_mode::closed) {
    return;
  }
  state.set_page_from_list(false);
  state.set_reader(journal_reader_mode::listing);
}

template <const journal_facts& F>
void at_area_bar_before(machine& box, seam_context& ctx) {
  bar_before(F, box, ctx, F.profile.data_area_bar);
}

template <const journal_facts& F>
void at_area_bar_after(machine& box, seam_context& ctx) {
  bar_after(F, box, ctx, F.profile.data_area_bar);
}

template <const journal_facts& F>
void at_view_bar_before(machine& box, seam_context& ctx) {
  bar_before(F, box, ctx, F.profile.data_view_bar);
}

template <const journal_facts& F>
void at_view_bar_after(machine& box, seam_context& ctx) {
  bar_after(F, box, ctx, F.profile.data_view_bar);
}

constexpr std::array<seam_point, 10> journal_points{
    {{.module = resident_image,
      .offset = pool_of_radiance.key_pending_entry,
      .run = &at_key_pending<pool_of_radiance_journal>},
     {.module = resident_image,
      .offset = pool_of_radiance.key_read_entry,
      .run = &at_key_read<pool_of_radiance_journal>},
     {.module = resident_image,
      .offset = pool_of_radiance_journal.message_box_entry,
      .run = &at_message_box<pool_of_radiance_journal>},
     {.module = resident_image,
      .offset = pool_of_radiance.clear_region_entry,
      .run = &at_clear_region},
     {.module = resident_image,
      .offset = pool_of_radiance.clear_screen_entry,
      .run = &at_clear_screen},
     {.module = resident_image,
      .offset = pool_of_radiance.roster_drawn_return,
      .run = &at_roster_drawn},
     // The four that put `Notes` on the party's own bar (#221). A pair per
     // view mode, and both pairs are in the adventuring loop's own module
     // rather than the resident image - which is what makes the splice
     // come out in the same call that drew it.
     {.module = pool_of_radiance.adventure_overlay,
      .offset = pool_of_radiance.area_bar_call,
      .run = &at_area_bar_before<pool_of_radiance_journal>},
     {.module = pool_of_radiance.adventure_overlay,
      .offset = pool_of_radiance.area_bar_return,
      .run = &at_area_bar_after<pool_of_radiance_journal>},
     {.module = pool_of_radiance.adventure_overlay,
      .offset = pool_of_radiance.view_bar_call,
      .run = &at_view_bar_before<pool_of_radiance_journal>},
     {.module = pool_of_radiance.adventure_overlay,
      .offset = pool_of_radiance.view_bar_return,
      .run = &at_view_bar_after<pool_of_radiance_journal>}}};

/// On Curse, the same eight in the baseline's order but with one bar call
/// and its return, where Pool of Radiance has two of each: the overhead
/// view is toggled inside the same loop and keeps the bar. The roster's
/// return is in the overlay the drawer is in.
constexpr std::array<seam_point, 8> curse_journal_points{
    {{.module = resident_image,
      .offset = curse_of_the_azure_bonds.key_pending_entry,
      .run = &at_key_pending<curse_journal>},
     {.module = resident_image,
      .offset = curse_of_the_azure_bonds.key_read_entry,
      .run = &at_key_read<curse_journal>},
     {.module = resident_image,
      .offset = curse_journal.message_box_entry,
      .run = &at_message_box<curse_journal>},
     {.module = resident_image,
      .offset = curse_of_the_azure_bonds.clear_region_entry,
      .run = &at_clear_region},
     {.module = resident_image,
      .offset = curse_of_the_azure_bonds.clear_screen_entry,
      .run = &at_clear_screen},
     {.module = curse_summary_overlay,
      .offset = curse_roster_drawn_return,
      .run = &at_roster_drawn},
     {.module = curse_of_the_azure_bonds.adventure_overlay,
      .offset = curse_of_the_azure_bonds.view_bar_call,
      .run = &at_view_bar_before<curse_journal>},
     {.module = curse_of_the_azure_bonds.adventure_overlay,
      .offset = curse_of_the_azure_bonds.view_bar_return,
      .run = &at_view_bar_after<curse_journal>}}};

/// On Secret of the Silver Blades, Curse's first six with the roster's
/// one-row redraw beside its drawer, and two for `Notes` on the party's
/// bar: the menu-bar routine once it has cut its copy of the bar into
/// groups, and the loop's call's return. There is no point at that call
/// itself: the bar it hands over has no room, and the routine's copy has
/// (`secret_journal`).
constexpr std::array<seam_point, 9> secret_journal_points{
    {{.module = resident_image,
      .offset = secret_of_the_silver_blades.key_pending_entry,
      .run = &at_key_pending<secret_journal>},
     {.module = resident_image,
      .offset = secret_of_the_silver_blades.key_read_entry,
      .run = &at_key_read<secret_journal>},
     {.module = resident_image,
      .offset = secret_journal.message_box_entry,
      .run = &at_message_box<secret_journal>},
     {.module = resident_image,
      .offset = secret_of_the_silver_blades.clear_region_entry,
      .run = &at_clear_region},
     {.module = resident_image,
      .offset = secret_of_the_silver_blades.clear_screen_entry,
      .run = &at_clear_screen},
     {.module = secret_of_the_silver_blades.summary_overlay,
      .offset = secret_roster_drawn_return,
      .run = &at_roster_drawn},
     {.module = secret_of_the_silver_blades.summary_overlay,
      .offset = secret_roster_row_return,
      .run = &at_roster_drawn},
     {.module = secret_of_the_silver_blades.menu_overlay,
      .offset = secret_journal.menu_groups_parsed,
      .run = &at_menu_groups_parsed<secret_journal>},
     {.module = secret_of_the_silver_blades.adventure_overlay,
      .offset = secret_of_the_silver_blades.view_bar_return,
      .run = &at_copy_bar_after<secret_journal>}}};

/// On Pools of Darkness, Secret's nine with the script's citation command
/// where the message box was.
constexpr std::array<seam_point, 9> pools_journal_points{
    {{.module = resident_image,
      .offset = pools_of_darkness.key_pending_entry,
      .run = &at_key_pending<pools_journal>},
     {.module = resident_image,
      .offset = pools_of_darkness.key_read_entry,
      .run = &at_key_read<pools_journal>},
     {.module = pools_of_darkness.interpreter_overlay,
      .offset = pools_journal.citation_call,
      .run = &at_citation_command<pools_journal>},
     {.module = resident_image,
      .offset = pools_of_darkness.clear_region_entry,
      .run = &at_clear_region},
     {.module = resident_image,
      .offset = pools_of_darkness.clear_screen_entry,
      .run = &at_clear_screen},
     {.module = pools_of_darkness.summary_overlay,
      .offset = pools_roster_drawn_return,
      .run = &at_roster_drawn},
     {.module = pools_of_darkness.summary_overlay,
      .offset = pools_roster_row_return,
      .run = &at_roster_drawn},
     {.module = pools_of_darkness.menu_overlay,
      .offset = pools_journal.menu_groups_parsed,
      .run = &at_menu_groups_parsed<pools_journal>},
     {.module = pools_of_darkness.adventure_overlay,
      .offset = pools_of_darkness.view_bar_return,
      .run = &at_copy_bar_after<pools_journal>}}};

/// On Death Knights of Krynn, the same nine.
constexpr std::array<seam_point, 9> knights_journal_points{
    {{.module = resident_image,
      .offset = death_knights_of_krynn.key_pending_entry,
      .run = &at_key_pending<knights_journal>},
     {.module = resident_image,
      .offset = death_knights_of_krynn.key_read_entry,
      .run = &at_key_read<knights_journal>},
     {.module = death_knights_of_krynn.interpreter_overlay,
      .offset = knights_journal.citation_call,
      .run = &at_citation_command<knights_journal>},
     {.module = resident_image,
      .offset = death_knights_of_krynn.clear_region_entry,
      .run = &at_clear_region},
     {.module = resident_image,
      .offset = death_knights_of_krynn.clear_screen_entry,
      .run = &at_clear_screen},
     {.module = death_knights_of_krynn.summary_overlay,
      .offset = knights_roster_drawn_return,
      .run = &at_roster_drawn},
     {.module = death_knights_of_krynn.summary_overlay,
      .offset = knights_roster_row_return,
      .run = &at_roster_drawn},
     {.module = death_knights_of_krynn.menu_overlay,
      .offset = knights_journal.menu_groups_parsed,
      .run = &at_menu_groups_parsed<knights_journal>},
     {.module = death_knights_of_krynn.adventure_overlay,
      .offset = death_knights_of_krynn.view_bar_return,
      .run = &at_copy_bar_after<knights_journal>}}};

/// The points on every program but the baseline, whose points are the
/// definition's own (seam.h, schema 9).
constexpr std::array<seam_program_points, 4> journal_programs{
    {{.fingerprint = curse_of_the_azure_bonds.fingerprint,
      .points = curse_journal_points},
     {.fingerprint = secret_of_the_silver_blades.fingerprint,
      .points = secret_journal_points},
     {.fingerprint = pools_of_darkness.fingerprint,
      .points = pools_journal_points},
     {.fingerprint = death_knights_of_krynn.fingerprint,
      .points = knights_journal_points}}};

/// **Ungated**, and that is a decision rather than an omission.
///
/// A journal-gated seam would be inert for every player alive: a gate is
/// satisfied by a document whose fingerprint is in `known_documents()`,
/// and there is no journal row in that table because nobody here has
/// hashed one (`docs/journal.md` §3, `machine/document.cpp`). What this
/// reader is really gated on is stronger and is answered where it can be:
/// the host has text for the entry, or it has not, and the reader says
/// which. The day an edition is added, `document_kind::journal` is one
/// field here — and the seam will already have been refusing to open
/// anything for the players it would then start refusing to arm for.
constexpr seam_definition journal_definition{
    .id = "journal",
    .about =
        "what the game cites goes on a list, and the Notes command on the "
        "party's own bar opens it on the game's own screen",
    .fingerprints = journal_binaries,
    .points = journal_points,
    .programs = journal_programs,
    .trigger = false,
    .gate = document_kind::none,
    .stop = &switched_off,
    .schema = seam_schema_version};

}  // namespace

const seam_definition& journal_seam() noexcept { return journal_definition; }

}  // namespace amberfolio::machine
