// SPDX-License-Identifier: AGPL-3.0-only
//
// The bar-keys piece of `modern-controls` (seam_modern_controls.cpp): Left and
// Right step a command bar's highlight, Enter takes the highlighted command,
// and Esc answers No at a Yes/No question (#425, #432, #438).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// All of it addresses, offsets and key codes. Not one byte of the program
// is reproduced here.
//
// **Every command bar in the game goes through one routine**, in overlay
// 25 (`0x03BD`). It is handed the bar as a string, draws it with one
// *group* highlighted, and loops: ask the program's key-pending routine
// whether a key is waiting, and if one is, call the program's key-read
// routine and decide what it was. The call into the key-read routine is at
// `0x0572`, and is reached only when a key is waiting.
//
// What it does with the key it reads:
//
//   * `,` and `.` step the highlight, back and forward, wrapping at both
//     ends, and redraw the bar. The highlight is a one-based group index,
//     one byte in the data segment (`0x6B2B`) that every bar shares.
//   * **A letter** is upper-cased and compared with every character of
//     the bar. A match sets the highlight to that character's group and
//     ends the loop. **The scan does not stop at its first match, so the
//     last one wins.** Only the characters `0-9` and `A-Z` are command
//     letters; a mixed-case bar has one capital to a group.
//   * **Enter** ends the loop with `0x0D` as the answer, but only when the
//     bar's colours are not both zero (a bar that is not drawn does not
//     take Enter). The routine does nothing else with it: the caller is
//     handed a `0x0D`.
//   * **An extended key** (an arrow) is read as a zero and then its scan
//     code. With the caller's **raw-mode** argument set, it ends the loop
//     and is handed back with the out-parameter set, and the caller
//     decides; this is how the party's arrows move it in 3D and in the
//     wilderness. **With raw mode clear, the routine reads it and throws it
//     away.**
//
// **What the callers do with an arrow** (#432). Most raw-mode callers do
// nothing with Left and Right: the camp bar, its Magic and Alter sub-bars
// and the member-order screen hand every raw key to one resident routine,
// the party cursor's, which steps the selected member on `G` and `O` and
// **on any other key moves the selection back to the head of the party**.
// A few callers use the arrows on purpose, to move the party, a fighter or
// an aiming cursor, or to change a value. And a raw caller hands back the
// scan codes `0x4B` and `0x4D`, which are also the letters `K` and `M`, so
// one that compares letters without testing the out-parameter acts on an
// arrow as if it were that letter (docs/seams.md §10 has each).
//
// The routine parses the bar into locals of its own frame before it starts
// asking for keys, and everything this seam reads about the bar it reads
// there, so it sees the bar the routine sees and not a second reading of
// it: a one-byte flag (Enter is allowed), the group count, a table of each
// group's first and last position, and the bar itself as a Pascal string.
// A seam that has spliced a command onto the bar (the Encamp Fix's `Fix`,
// the journal's `Notes`) has done so before the routine copied it, so the
// group of a spliced command is a group like any other here.
//
//
// What the seam does
// ------------------
//
// **One point, at the call into the key-read routine**, and so reached
// only when a key is waiting and the program is about to read it. The
// keystroke it is about to read is the head of the BIOS ring at 40:1Eh,
// and the handler rewrites that word *before the program reads it*:
//
//   * **Left or Right** (scan `0x4B` or `0x4D`, character zero) becomes
//     `,` or `.`, **at every caller except those in the exclusion table
//     below**, raw mode or not. A caller that uses the arrows on purpose is
//     in the table, and gets its arrow.
//   * **Enter** (scan `0x1C`, character `0x0D`) becomes the command letter
//     of the highlighted group, when the call's **caller** is one in the
//     table below and the letter's *last* match in the bar is that same
//     group. The program then takes the command by the route it would
//     have taken for a typed letter: it sets the highlight (to the group
//     it already holds), draws, and returns the letter.
//
// Nothing is drawn, no program routine is called, no key is posted. The
// bar, its highlight and its commands stay the program's own.
//
// **The caller is identified by the routine's far return address**,
// overlay-qualified: the frame holds the caller's offset and segment, and a
// caller is in the table when its segment is the one the program's overlay
// manager says that module is at now and its offset is the instruction
// after the call (the party-member picker, in the resident image, by the
// address its paragraph and offset make). A caller the Enter table does not
// name is never offered Enter, and a caller the exclusion table does not
// name is offered its arrows as `,` and `.`.
//
// **The script prompts** (#438). The event scripts ask their questions
// through one runner in overlay 7 (`0x1684`, reached through a stub), which
// parses the `~`-marked hotkeys out of the script's text and calls the
// menu-bar routine in raw mode until the key is a hotkey letter, or Enter
// when the runner's own **allow-Enter** argument is set. With it clear, the
// runner asks again on Enter. The argument is a word on the runner's frame,
// `BP+8`, and the menu-bar routine's saved BP *is* the runner's BP, so
// Enter at the runner's call (return offset `0x16EB`) is taken only when
// that byte is zero. With it set, Enter is the program's own, which is the
// first choice. The read is refused unless the byte is inside conventional
// RAM.
//
// **The pick-lists** (#496). Every vertical list goes through one routine
// in overlay 25 (`0x0D9A`), which opens with the bar's highlight on its
// first command and calls the menu-bar routine (return offset `0x0FE0`).
// It hands Enter back to its own caller with the lit row as the current
// item, and a letter the same way. With the highlight moved off the first
// command, Enter takes the lit command at every list. On the first, Enter
// is the list's own, because what a `0x0D` means is the list's caller's
// business and fourteen of its fifteen callers pick the row on it. The
// fifteenth, **the Items screen** (overlay 19, its call into the list
// returning at `0x1294`), compares the key with its command letters only,
// so a `0x0D` does nothing and the list opens again; there Enter takes
// the lit command on the first command too, and Enter on `Ready` readies
// the lit item. The list's caller is found as the routine's is, one frame
// up: the menu-bar routine's saved BP is the list's, and the list's frame
// holds its caller's far return address. The saved BP is refused unless
// it is above ours and the address is inside conventional RAM.
//
// **The party-member picker**, the routine's one caller in the resident
// image (image offset `0x38AA`, seam_menu_bar.h). Trade's receiver, "Cast
// Spell on whom" and a script's party pick ask through it, with the bar
// `Select Exit` (a script's has no `Exit`). Its loop ends on Enter, Esc,
// `E` or `S`: Enter and `S` leave the selected member chosen, `E` and Esc
// clear it. It never sets the bar's highlight, so it opens on the shared
// byte as the last bar left it, and that is `Exit` whenever the command
// that opened it was a bar's second group: View's `Trade` is, for a member
// with items and no spells memorized, or spells and no items. The block
// then sits on `Exit` and Enter chose the member. **Enter takes the lit
// command there**: `E` on `Exit`, and on `Select` an `S`, which is what
// Enter already was.
//
// **Why a table and not every bar.** The routine hands Enter back, and
// what a caller does with `0x0D` is the caller's own business. A caller
// is in the table when it **asks again** on a `0x0D` it was handed: its
// compares match nothing, or its loop's exit class does not hold it, and
// nothing happens. A caller that did something with it, a pick-list that
// confirms its row, a prompt that Enter dismisses, a loop that Enter ends,
// would be handed a letter it never asked for, so it is not here (the
// pick-lists, above, are decided by the list's own caller). Each
// caller in the table was read in the disassembly from its return offset
// on, and shown to ignore Enter by a second route (docs/seams.md §10 has
// both routes for each, and a verdict for every caller that is not here).
//
//   | caller | module | return offset | what it does with `0x0D` |
//   |---|---|---|---|
//   | the Yes/No prompt | overlay 25 | `0x111E` | loops until the answer is in {Y, N} |
//   | the adventuring bar, city | overlay 14 | `0x09D5` | none of its compares match; asks again |
//   | the adventuring bar, wilderness | overlay 14 | `0x0C45` | the same |
//   | the camp bar | overlay 15 | `0x1F24` | none of its compares match; asks again |
//   | camp's Magic bar | overlay 15 | `0x1447` | none of its compares match; asks again |
//   | camp's Alter bar | overlay 15 | `0x1CA4` | none of its compares match; asks again |
//   | alter's Portraits and Monsters bar | overlay 15 | `0x1DDF` | compares M and P; loops until {NUL, E} |
//   | camp's game-speed bar | overlay 15 | `0x1B91` | compares F and S; loops until {NUL, E} |
//   | the portrait bar | overlay 16 | `0x3449` | compares H, B and K; loops until K |
//   | the icon editor's bars | overlay 16 | `0x39FE` | states 1, 4, 5 drop it; 2 and 3 take it as a pick of the default, so the highlight is the better pick |
//   | the shop's bar | overlay 6 | `0x061F` | compares nine letters; repaints and loops |
//   | the temple's bar | overlay 4 | `0x0DAA` | compares nine letters; repaints and loops |
//   | the post-combat treasure bar | overlay 5 | `0x1024` | compares V, T, P, S, D, E, G and O; loops |
//   | the post-combat Take bar | overlay 5 | `0x0D91` | compares M, I, E, G and O; loops |
//   | the combat command bar | overlay 8 | `0x0819` | not in the set of commands; asks again |
//   | the combat Done bar | overlay 8 | `0x0F70` | compares G, D, Q, B and S; loops until {NUL, E} |
//   | the combat game-speed bar | overlay 8 | `0x120C` | compares S and F; loops until {NUL, E} |
//   | the View bar | overlay 19 | `0x0C9C` | compares I, S, T and D; loops until {NUL, E} |
//   | the temple's appraise bar | overlay 21 | `0x1C47` | compares G, J and E; loops until E |
//   | the load-game slot bar | overlay 17 | `0x16E2` | loops until the answer is a slot letter |
//   | the rest-time menu | overlay 20 | `0x076E` | **takes it as `R`, Rest**; in the table by decision, so Enter follows the highlight |
//   | the door bars, locked and stuck | overlay 14 | `0x0EBF`, `0x0FFE` | one question, no loop: **anything but B, P or K is no choice**, the same as Exit; in the table by decision (#479), so Enter takes the lit command |
//   | the save-game slot bar | overlay 17 | `0x1DA1` | loops until the answer is a slot letter; **in the table by decision** (#494), so Enter writes the lit slot, as typing its letter would |
//
// **Esc answers No** (#438), at two callers only: the Yes/No prompt (the
// loop in the table above, which ignores Esc and asks again) and the script
// runner, when the bar it handed over has exactly `Y` and `N` for its
// command letters (a script's `~Yes ~No`). Esc becomes the letter `N`,
// posted as Enter's letters are, and the program takes it by the route a
// typed `N` takes. At every other caller, Esc is the program's own.
//
// **The callers that keep their arrows** (#432). Every caller of the
// routine was read (docs/seams.md §10 lists each with its verdict); these
// use Left and Right on purpose:
//
//   | caller | module | return offset | what it does with an arrow |
//   |---|---|---|---|
//   | the adventuring bar, city | overlay 14 | `0x09D5` | turns the party, or steps it |
//   | the adventuring bar, wilderness | overlay 14 | `0x0C45` | the same |
//   | the combat move loop | overlay 8 | `0x0AC8` | steps the fighter |
//   | the combat aim cursor | overlay 13 | `0x3178` | moves the cursor |
//   | the stat editor | overlay 16 | `0x216E` | lowers and raises a score |
//   | the treasure share's press-Enter prompt | overlay 5 | `0x0AF8` | any extended key ends it |
//   | the NPC share's press-Enter prompt | overlay 5 | `0x14C7` | the same |
//
// The last two are not uses of the arrow by purpose, but a prompt that
// told the player to press Enter and let any arrow end it as well; with
// `,` and `.` in its place a Left or a Right would do nothing at all.
//
// Two callers act on an arrow by letter coincidence and are **not** in the
// table, by decision: the post-combat Take bar (Right is its `M`, Money)
// and the temple's keep-or-sell prompt (Left is its `K`, Keep). With the
// seam on the arrows step the highlight there like everywhere else.
//
// The rest-time menu (overlay 20, return `0x076E`) is not in the exclusion
// table either, by decision: the program steps its days/hours/minutes field
// on Left and Right, and with the seam on they step the bar's highlight
// instead, as at any other bar. `Y`, `H` and `M` still pick the field. Its
// Enter is in the Enter table by the same decision: the program maps it to
// `R`, Rest, and with the seam on it takes the highlighted command, which
// is Rest until the highlight is moved.
//
// The combat aim bar (overlay 13, return `0x2C31`) is in the Enter table by
// decision too (#487). The program hands its Enter back to the aim loop,
// where it repeats the last Next or Prev by accident; Left and Right step
// that bar's highlight, so Enter takes the command the player lit.
//
// The save-game slot bar (overlay 17, return `0x1DA1`) is in the Enter table
// by decision (#494). The program drops Enter there, and nothing asks before
// a slot is written; but the selection block shows the lit slot as chosen,
// and the load bar takes Enter, so Enter writes the slot the block is on.
// The slot lit on arrival is the last bar's highlight, not one the player
// picked; Left and Right move it.
//
// **Why the BIOS ring and not AL.** The program reads the key two
// routines deep, through INT 16h, so the first place any seam can see it
// is the ring, which is also where the automap's and the journal's claims
// take theirs (`seam_key_read.h`). Those claims are at the key-pending
// routine, which the loop calls *first*: a key they want is gone before
// this point is reached, and a key they do not want is the program's. This
// point is not a claim, since it takes nothing off the ring. One race is
// guarded: a key can land between the journal's claim and the poll's own
// look at the ring, so the handler does nothing at all while the reader is
// open.
//
// **The pushback slot.** The program keeps the second half of an extended
// key in a one-byte slot (`0x8501`) and answers "a key is waiting" from it.
// While it is armed the head of the ring is not the key about to be read,
// so the handler touches nothing.
//
// **The last-match guard.** The highlighted group's first character is the
// letter, and the routine's scan would give a letter that appears again
// later in the bar to the *later* group. Enter is rewritten only when the
// highlighted group's letter is the last one in the bar; otherwise the
// handler declines and the program drops the Enter as it always did.
//
//
// The fidelity claim (docs/seams.md §8.5)
// ---------------------------------------
//
// On and no Left, Right, Enter or Esc pressed at a bar, the run is byte for
// byte the run with the seam off: the handler reads the ring's head word and
// writes nothing unless it is one of those four. The pair is an
// `identical` and a `contrast` (tests/sessions/README.md).
//
//
// What it is not yet, at the point of definition (docs/seams.md §8.5)
// -------------------------------------------------------------------
//
// Enter at the callers that are not in the table, each with its verdict in
// docs/seams.md §10: most of them do something with it already, and one
// (the stat editor) drops it and is left out on purpose. Out of scope: Up
// and Down, which are `list-arrows`' (#423, #435) at the same point, and a
// held key repeating (#426).

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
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
#include "seam_menu_bar.h"

namespace amberfolio::machine {
namespace {

// The module, the read point, the frame's return address and who called the
// routine are shared with `list-arrows`, which has a point at the same
// instruction (seam_menu_bar.h).

using menu_bar::caller;

/// The table has room for twenty groups, and the bar copy is a
/// `string[40]`: the routine's own bounds, the same on every program.
constexpr std::uint8_t max_groups = 20;

// --- One program's facts ---------------------------------------------------

/// What this piece needs to know about one program. The module, the read
/// point, the bar's copy and the highlight are the profile's.
struct bar_keys_facts {
  const program_profile& profile;

  /// Whether Enter is this piece's to rewrite: on a program whose routine
  /// hands a bare `0x0D` back to callers that ask again on it. The tables
  /// and frame facts below that only Enter reads are empty on a program
  /// whose routine takes Enter as the highlighted command itself.
  bool rewrites_enter;

  /// Whether Left and Right are: not on a program whose bars take them.
  bool rewrites_arrows;

  /// Below the routine's BP: its parse of the bar. `enter_allowed` is a
  /// byte, then the group count, then, from the same base, a pair of bytes
  /// per group (its first position and its last), group one first.
  std::uint16_t local_enter_allowed;
  std::uint16_t local_group_count;

  /// The callers that ignore Enter.
  std::span<const caller> enter_callers;
  /// The Yes/No prompt, and the script runner's call into the routine.
  std::span<const caller> yes_no_caller;
  std::span<const caller> script_caller;
  /// The walk's bars whose one word is `Exit`, where Escape leaves too: on
  /// a program with a move mode of its own that Escape does not end.
  std::span<const caller> walking_callers{};
  /// Above the script runner's BP: its allow-Enter argument, a word of
  /// which the runner reads the low byte.
  std::uint16_t runner_allow_enter;
  /// The pick-list's call into the routine. The list sets the bar's
  /// highlight to its first command each time it opens, so a highlight
  /// anywhere else is one the player moved, and Enter takes that command;
  /// on the first, Enter is the list's own and chooses the row.
  std::span<const caller> pick_list_caller;
  /// The list routine's callers that drop the `0x0D` the list hands back,
  /// each named by the instruction after its call into the list routine:
  /// there Enter takes the lit command on the first command too.
  std::span<const caller> list_callers_dropping_enter;
  /// Whether the party-member picker's Enter is taken (the picker is named
  /// by `menu_bar::called_from_picker`, a fact of Pool of Radiance's).
  bool picker_takes_enter;

  /// The callers that keep Left and Right.
  std::span<const caller> arrow_callers;
};

// --- Pool of Radiance ------------------------------------------------------

constexpr const program_profile& por = pool_of_radiance;

constexpr std::array<caller, 25> pool_of_radiance_enter_callers{{
    {.load_segment_at = por.menu_overlay.load_segment_at,
     .return_offset = 0x111E},
    {.load_segment_at = por.adventure_overlay.load_segment_at,
     .return_offset = 0x09D5},
    {.load_segment_at = por.adventure_overlay.load_segment_at,
     .return_offset = 0x0C45},
    {.load_segment_at = por.camp_overlay.load_segment_at,
     .return_offset = 0x1F24},
    {.load_segment_at = por.camp_overlay.load_segment_at,
     .return_offset = 0x1447},
    {.load_segment_at = por.camp_overlay.load_segment_at,
     .return_offset = 0x1CA4},
    {.load_segment_at = por.camp_overlay.load_segment_at,
     .return_offset = 0x1DDF},
    {.load_segment_at = por.camp_overlay.load_segment_at,
     .return_offset = 0x1B91},
    {.load_segment_at = por.roster_overlay.load_segment_at,
     .return_offset = 0x3449},
    {.load_segment_at = por.roster_overlay.load_segment_at,
     .return_offset = 0x39FE},
    {.load_segment_at = por.shop_load_segment_at, .return_offset = 0x061F},
    {.load_segment_at = por.temple_load_segment_at, .return_offset = 0x0DAA},
    {.load_segment_at = por.post_combat_load_segment_at,
     .return_offset = 0x1024},
    {.load_segment_at = por.post_combat_load_segment_at,
     .return_offset = 0x0D91},
    {.load_segment_at = por.combat_overlay.load_segment_at,
     .return_offset = 0x0819},
    {.load_segment_at = por.combat_overlay.load_segment_at,
     .return_offset = 0x0F70},
    {.load_segment_at = por.combat_overlay.load_segment_at,
     .return_offset = 0x120C},
    {.load_segment_at = por.view_overlay.load_segment_at,
     .return_offset = 0x0C9C},
    {.load_segment_at = por.appraise_load_segment_at, .return_offset = 0x1C47},
    {.load_segment_at = por.slots_overlay.load_segment_at,
     .return_offset = 0x16E2},
    {.load_segment_at = por.rest_load_segment_at, .return_offset = 0x076E},
    {.load_segment_at = por.adventure_overlay.load_segment_at,
     .return_offset = 0x0EBF},
    {.load_segment_at = por.adventure_overlay.load_segment_at,
     .return_offset = 0x0FFE},
    {.load_segment_at = por.aim_overlay.load_segment_at,
     .return_offset = 0x2C31},
    {.load_segment_at = por.slots_overlay.load_segment_at,
     .return_offset = 0x1DA1},
}};

/// The Yes/No prompt (overlay 25), and the script runner's call into the
/// routine (the instruction after it, in overlay 7).
constexpr std::array<caller, 1> pool_of_radiance_yes_no_caller{
    {{.load_segment_at = por.menu_overlay.load_segment_at,
      .return_offset = 0x111E}}};
constexpr std::array<caller, 1> pool_of_radiance_script_caller{
    {{.load_segment_at = por.script_runner_load_segment_at,
      .return_offset = 0x16EB}}};

/// The pick-list's call into the routine (overlay 25).
constexpr std::array<caller, 1> pool_of_radiance_pick_list_caller{
    {{.load_segment_at = por.menu_overlay.load_segment_at,
      .return_offset = 0x0FE0}}};

/// One: the Items screen (overlay 19), whose compares are its command
/// letters only.
constexpr std::array<caller, 1> pool_of_radiance_list_callers_dropping_enter{
    {{.load_segment_at = por.view_overlay.load_segment_at,
      .return_offset = 0x1294}}};

constexpr std::array<caller, 7> pool_of_radiance_arrow_callers{{
    {.load_segment_at = por.adventure_overlay.load_segment_at,
     .return_offset = 0x09D5},
    {.load_segment_at = por.adventure_overlay.load_segment_at,
     .return_offset = 0x0C45},
    {.load_segment_at = por.combat_overlay.load_segment_at,
     .return_offset = 0x0AC8},
    {.load_segment_at = por.aim_overlay.load_segment_at,
     .return_offset = 0x3178},
    {.load_segment_at = por.roster_overlay.load_segment_at,
     .return_offset = 0x216E},
    {.load_segment_at = por.post_combat_load_segment_at,
     .return_offset = 0x0AF8},
    {.load_segment_at = por.post_combat_load_segment_at,
     .return_offset = 0x14C7},
}};

constexpr bar_keys_facts pool_of_radiance_bar_keys{
    .profile = pool_of_radiance,
    .rewrites_enter = true,
    .rewrites_arrows = true,
    .local_enter_allowed = 0x8F,
    .local_group_count = 0x8E,
    .enter_callers = pool_of_radiance_enter_callers,
    .yes_no_caller = pool_of_radiance_yes_no_caller,
    .script_caller = pool_of_radiance_script_caller,
    .runner_allow_enter = 8,
    .pick_list_caller = pool_of_radiance_pick_list_caller,
    .list_callers_dropping_enter = pool_of_radiance_list_callers_dropping_enter,
    .picker_takes_enter = true,
    .arrow_callers = pool_of_radiance_arrow_callers};

// --- Curse of the Azure Bonds ---------------------------------------------

constexpr const program_profile& curse = curse_of_the_azure_bonds;

/// The Yes/No prompt (overlay 27, a near call from inside it, so the frame
/// holds the overlay's own segment), and the script runner's call (overlay
/// 8).
constexpr std::array<caller, 1> curse_yes_no_caller{
    {{.load_segment_at = curse.menu_overlay.load_segment_at,
      .return_offset = 0x1231}}};
constexpr std::array<caller, 1> curse_script_caller{
    {{.load_segment_at = curse.script_runner_load_segment_at,
      .return_offset = 0x1811}}};

/// The callers that keep Left and Right on Curse: the adventuring bar, the
/// combat move loop (an arrow moves the fighter), the target bar and the
/// manual aim (an arrow at the target bar starts the manual aim), the
/// character editor, and the two share prompts. The combat command bar
/// (return `0x0947`) is not one: an arrow there would start a move, and
/// Left and Right step it as they do Pool of Radiance's.
constexpr std::array<caller, 7> curse_arrow_callers{{
    {.load_segment_at = curse.adventure_overlay.load_segment_at,
     .return_offset = 0x092C},
    {.load_segment_at = curse.combat_overlay.load_segment_at,
     .return_offset = 0x0C17},
    {.load_segment_at = curse.aim_overlay.load_segment_at,
     .return_offset = 0x31CC},
    {.load_segment_at = curse.aim_overlay.load_segment_at,
     .return_offset = 0x3721},
    {.load_segment_at = curse.roster_overlay.load_segment_at,
     .return_offset = 0x29AA},
    {.load_segment_at = curse.post_combat_load_segment_at,
     .return_offset = 0x0D14},
    {.load_segment_at = curse.post_combat_load_segment_at,
     .return_offset = 0x174B},
}};

/// Curse of the Azure Bonds (#555). **Its routine takes Enter itself**:
/// with the bar drawn, a Return is handed back as the first letter of the
/// highlighted group, so there is no Enter here to rewrite and none of the
/// Enter facts is needed.
constexpr bar_keys_facts curse_bar_keys{.profile = curse_of_the_azure_bonds,
                                        .rewrites_enter = false,
                                        .rewrites_arrows = true,
                                        .local_enter_allowed = 0,
                                        .local_group_count = 0,
                                        .enter_callers = {},
                                        .yes_no_caller = curse_yes_no_caller,
                                        .script_caller = curse_script_caller,
                                        .runner_allow_enter = 0,
                                        .pick_list_caller = {},
                                        .list_callers_dropping_enter = {},
                                        .picker_takes_enter = false,
                                        .arrow_callers = curse_arrow_callers};

// --- Pools of Darkness -----------------------------------------------------
//
// Its bars take Left, Right and Return themselves, so what is left of this
// piece is Escape for No. Its Yes/No prompt (overlay 28 `0x2254`) and its
// script runner's bar are the first games'.

constexpr const program_profile& pools = pools_of_darkness;

constexpr std::array<caller, 1> pools_yes_no_caller{
    {{.load_segment_at = pools.menu_overlay.load_segment_at,
      .return_offset = 0x2292}}};
constexpr std::array<caller, 1> pools_script_caller{
    {{.load_segment_at = pools.script_runner_load_segment_at,
      .return_offset = 0x0FB1}}};

constexpr bar_keys_facts pools_bar_keys{.profile = pools_of_darkness,
                                        .rewrites_enter = false,
                                        .rewrites_arrows = false,
                                        .local_enter_allowed = 0,
                                        .local_group_count = 0,
                                        .enter_callers = {},
                                        .yes_no_caller = pools_yes_no_caller,
                                        .script_caller = pools_script_caller,
                                        .runner_allow_enter = 0,
                                        .pick_list_caller = {},
                                        .list_callers_dropping_enter = {},
                                        .picker_takes_enter = false,
                                        .arrow_callers = {}};

// --- Champions of Krynn ----------------------------------------------------
//
// Escape for No, as on Pools of Darkness, and Escape for the walk's `Exit`,
// in the town and on the overland.

constexpr const program_profile& champions = champions_of_krynn;

constexpr std::array<caller, 1> champions_yes_no_caller{
    {{.load_segment_at = champions.menu_overlay.load_segment_at,
      .return_offset = 0x17CC}}};
constexpr std::array<caller, 1> champions_script_caller{
    {{.load_segment_at = champions.script_runner_load_segment_at,
      .return_offset = 0x18EC}}};
constexpr std::array<caller, 2> champions_walking_callers{
    {{.load_segment_at = champions.adventure_overlay.load_segment_at,
      .return_offset = champions.move_bar_return},
     {.load_segment_at = champions.adventure_overlay.load_segment_at,
      .return_offset = 0x0DAA}}};

constexpr bar_keys_facts champions_bar_keys{
    .profile = champions_of_krynn,
    .rewrites_enter = false,
    .rewrites_arrows = false,
    .local_enter_allowed = 0,
    .local_group_count = 0,
    .enter_callers = {},
    .yes_no_caller = champions_yes_no_caller,
    .script_caller = champions_script_caller,
    .walking_callers = champions_walking_callers,
    .runner_allow_enter = 0,
    .pick_list_caller = {},
    .list_callers_dropping_enter = {},
    .picker_takes_enter = false,
    .arrow_callers = {}};

// --- Death Knights of Krynn ------------------------------------------------
//
// Pools of Darkness' bars, and Escape for No is what is left here too.

constexpr const program_profile& knights = death_knights_of_krynn;

constexpr std::array<caller, 1> knights_yes_no_caller{
    {{.load_segment_at = knights.menu_overlay.load_segment_at,
      .return_offset = 0x2085}}};
constexpr std::array<caller, 1> knights_script_caller{
    {{.load_segment_at = knights.script_runner_load_segment_at,
      .return_offset = 0x1699}}};

constexpr bar_keys_facts knights_bar_keys{
    .profile = death_knights_of_krynn,
    .rewrites_enter = false,
    .rewrites_arrows = false,
    .local_enter_allowed = 0,
    .local_group_count = 0,
    .enter_callers = {},
    .yes_no_caller = knights_yes_no_caller,
    .script_caller = knights_script_caller,
    .runner_allow_enter = 0,
    .pick_list_caller = {},
    .list_callers_dropping_enter = {},
    .picker_takes_enter = false,
    .arrow_callers = {}};

// --- Gateway to the Savage Frontier ----------------------------------------
//
// Escape for No is what is left: the bars take Left, Right and Return, and
// Escape ends the walk. The program has two Yes/No prompts, one with Yes lit
// and one with No.

constexpr const program_profile& gateway = gateway_to_the_savage_frontier;

constexpr std::array<caller, 2> gateway_yes_no_callers{
    {{.load_segment_at = gateway.menu_overlay.load_segment_at,
      .return_offset = 0x23C5},
     {.load_segment_at = gateway.menu_overlay.load_segment_at,
      .return_offset = 0x245B}}};
constexpr std::array<caller, 1> gateway_script_caller{
    {{.load_segment_at = gateway.script_runner_load_segment_at,
      .return_offset = 0x191F}}};

constexpr bar_keys_facts gateway_bar_keys{
    .profile = gateway_to_the_savage_frontier,
    .rewrites_enter = false,
    .rewrites_arrows = false,
    .local_enter_allowed = 0,
    .local_group_count = 0,
    .enter_callers = {},
    .yes_no_caller = gateway_yes_no_callers,
    .script_caller = gateway_script_caller,
    .runner_allow_enter = 0,
    .pick_list_caller = {},
    .list_callers_dropping_enter = {},
    .picker_takes_enter = false,
    .arrow_callers = {}};

// --- Treasures of the Savage Frontier ---------------------------------------
//
// Pools of Darkness' bars, and Escape for No is what is left here too.

constexpr const program_profile& treasures = treasures_of_the_savage_frontier;

constexpr std::array<caller, 1> treasures_yes_no_caller{
    {{.load_segment_at = treasures.menu_overlay.load_segment_at,
      .return_offset = 0x2594}}};
constexpr std::array<caller, 1> treasures_script_caller{
    {{.load_segment_at = treasures.script_runner_load_segment_at,
      .return_offset = 0x11B8}}};

constexpr bar_keys_facts treasures_bar_keys{
    .profile = treasures_of_the_savage_frontier,
    .rewrites_enter = false,
    .rewrites_arrows = false,
    .local_enter_allowed = 0,
    .local_group_count = 0,
    .enter_callers = {},
    .yes_no_caller = treasures_yes_no_caller,
    .script_caller = treasures_script_caller,
    .runner_allow_enter = 0,
    .pick_list_caller = {},
    .list_callers_dropping_enter = {},
    .picker_takes_enter = false,
    .arrow_callers = {}};

// --- The keys, as the BIOS ring holds them: scan code high, character low --

constexpr std::uint16_t key_left = 0x4B00;
constexpr std::uint16_t key_right = 0x4D00;
constexpr std::uint16_t key_enter = 0x1C0D;
constexpr std::uint16_t key_escape = 0x011B;
constexpr std::uint16_t key_comma = 0x332C;
constexpr std::uint16_t key_period = 0x342E;

/// The scan code a command letter is posted under: Enter's own, because the
/// program reads the character and nothing else. Esc's answer is posted the
/// same way.
constexpr std::uint16_t scan_enter = 0x1C00;

/// Whether `c` is a character the routine takes as a command letter.
[[nodiscard]] constexpr bool is_command_letter(std::uint8_t c) noexcept {
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z');
}

/// Whether the script runner that called the routine takes Enter itself: its
/// allow-Enter argument, read through the routine's saved BP. True as well
/// when the frame cannot be the runner's, or the byte would not be in
/// conventional RAM, and nothing is read in either case: the program's own
/// Enter is the answer to a frame this seam cannot vouch for.
template <const bar_keys_facts& F>
[[nodiscard]] bool runner_takes_enter_itself(cpu::processor& cpu) {
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const std::uint16_t runner_bp = cpu.read_word(ss, bp);
  // The runner's frame is above this routine's, and its argument is the
  // runner's own: refuse a BP that is not above ours, or an address that
  // would reach past the RAM the program owns.
  const std::uint32_t argument_at =
      static_cast<std::uint32_t>(runner_bp) + F.runner_allow_enter;
  if (runner_bp <= bp || argument_at > 0xFFFFU ||
      cpu::physical_address(ss, static_cast<std::uint16_t>(argument_at)) >=
          conventional_ram_size) {
    return true;
  }
  return cpu.read_byte(ss, static_cast<std::uint16_t>(argument_at)) != 0;
}

/// Whether the pick-list that called the routine was itself called from a
/// caller in `table`: the routine's saved BP is the list's, and the list's
/// frame holds its own caller's far return address as the routine's does.
/// False, and nothing read past the saved BP, when that BP is not above ours
/// or the return address would not be in conventional RAM: a frame this
/// seam cannot vouch for keeps the list's own Enter.
[[nodiscard]] bool list_called_from(cpu::processor& cpu,
                                    const seam_context& ctx,
                                    std::span<const caller> table) {
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const std::uint16_t list_bp = cpu.read_word(ss, bp);
  const std::uint32_t return_end =
      static_cast<std::uint32_t>(list_bp) + menu_bar::frame_return_cs + 1U;
  if (list_bp <= bp || return_end > 0xFFFFU ||
      cpu::physical_address(ss, static_cast<std::uint16_t>(return_end)) >=
          conventional_ram_size) {
    return false;
  }
  return menu_bar::frame_called_from(cpu, ctx, list_bp, table);
}

/// Whether the bar the routine was handed has exactly `Y` and `N` for its
/// command letters: the two answers of a Yes/No question.
template <const bar_keys_facts& F>
[[nodiscard]] bool bar_is_yes_no(cpu::processor& cpu) {
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const auto bar = static_cast<std::uint16_t>(bp - F.profile.menu_local_bar);

  const std::uint8_t length = cpu.read_byte(ss, bar);
  if (length == 0 || length > F.profile.menu_bar_capacity) {
    return false;
  }
  bool yes = false;
  bool no = false;
  for (std::uint8_t position = 1; position <= length; ++position) {
    const std::uint8_t c =
        cpu.read_byte(ss, static_cast<std::uint16_t>(bar + position));
    if (!is_command_letter(c)) {
      continue;
    }
    if (c == 'Y') {
      yes = true;
    } else if (c == 'N') {
      no = true;
    } else {
      return false;
    }
  }
  return yes && no;
}

/// The keystroke Enter should become: the letter of the highlighted group,
/// posted under Enter's own scan code. Zero if there is nothing to answer,
/// and declines when the frame is not the one these facts describe or the
/// letter would not be the group's.
template <const bar_keys_facts& F>
[[nodiscard]] std::uint16_t letter_for_enter(cpu::processor& cpu,
                                             seam_context& ctx) {
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const auto below = [&](std::uint16_t distance) {
    return static_cast<std::uint16_t>(bp - distance);
  };

  if (cpu.read_byte(ss, below(F.local_enter_allowed)) == 0) {
    // The routine does not take Enter from a bar it does not draw.
    return 0;
  }

  const std::uint8_t group =
      cpu.read_byte(regs[cpu::sreg::ds], F.profile.data_bar_highlight);
  if (group == 0) {
    // The index is one-based: no bar has been stepped or chosen from yet,
    // so no group is the highlighted one and Enter has no command to take.
    return 0;
  }

  const std::uint8_t groups = cpu.read_byte(ss, below(F.local_group_count));
  const std::uint8_t length =
      cpu.read_byte(ss, below(F.profile.menu_local_bar));
  if (groups == 0 || groups > max_groups || length == 0 ||
      length > F.profile.menu_bar_capacity || group > groups) {
    ctx.decline(seam_reason::point_not_recognized);
    return 0;
  }

  const std::uint8_t first = cpu.read_byte(
      ss,
      static_cast<std::uint16_t>(below(F.local_enter_allowed) + 2U * group));
  if (first == 0 || first > length) {
    ctx.decline(seam_reason::point_not_recognized);
    return 0;
  }
  const auto bar_at = [&](std::uint8_t position) {
    return cpu.read_byte(ss, static_cast<std::uint16_t>(
                                 below(F.profile.menu_local_bar) + position));
  };
  const std::uint8_t letter = bar_at(first);
  if (!is_command_letter(letter)) {
    ctx.decline(seam_reason::point_not_recognized);
    return 0;
  }

  // The routine's scan does not stop at its first match: the last position
  // that holds the letter is the group it would set the highlight to.
  std::uint8_t last = first;
  for (std::uint8_t position = 1; position <= length; ++position) {
    if (bar_at(position) == letter) {
      last = position;
    }
  }
  if (last != first) {
    ctx.decline(seam_reason::point_not_recognized);
    return 0;
  }
  return static_cast<std::uint16_t>(scan_enter | letter);
}

/// The program is about to read the key at the head of the ring.
template <const bar_keys_facts& F>
void at_key_read(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();

  // Enter, and the arrows, only where the program's routine does not take
  // them itself.
  constexpr std::array<std::uint16_t, 4> keys{key_escape, key_left, key_right,
                                              key_enter};
  static_assert(F.rewrites_arrows || !F.rewrites_enter);
  const std::span<const std::uint16_t> wanted{
      keys.data(), F.rewrites_enter    ? std::size_t{4}
                   : F.rewrites_arrows ? std::size_t{3}
                                       : std::size_t{1}};
  const std::optional<menu_bar::pending_key> pending =
      menu_bar::key_about_to_be_read(box, F.profile, wanted);
  if (!pending) {
    return;
  }
  const std::uint16_t head = pending->at;
  const std::uint16_t key = pending->key;

  if (key == key_escape) {
    // No at a Yes/No question, Exit on a walk, and nothing elsewhere.
    if (menu_bar::called_from(cpu, ctx, F.yes_no_caller) ||
        (menu_bar::called_from(cpu, ctx, F.script_caller) &&
         bar_is_yes_no<F>(cpu))) {
      menu_bar::answer_key(cpu, F.profile, head,
                           static_cast<std::uint16_t>(scan_enter | 'N'));
    } else if (menu_bar::called_from(cpu, ctx, F.walking_callers)) {
      menu_bar::answer_key(cpu, F.profile, head,
                           static_cast<std::uint16_t>(scan_enter | 'E'));
    }
    return;
  }

  if (key == key_enter) {
    const bool tabled = menu_bar::called_from(cpu, ctx, F.enter_callers);
    // A script prompt that does not take Enter itself is handed it as its
    // highlighted answer.
    const bool script = menu_bar::called_from(cpu, ctx, F.script_caller) &&
                        !runner_takes_enter_itself<F>(cpu);
    // A pick-list whose bar highlight the player moved off its first
    // command, or one whose own caller drops the row's Enter.
    const bool list_takes_command =
        menu_bar::called_from(cpu, ctx, F.pick_list_caller) &&
        (cpu.read_byte(cpu.regs()[cpu::sreg::ds],
                       F.profile.data_bar_highlight) > 1 ||
         list_called_from(cpu, ctx, F.list_callers_dropping_enter));
    // The party-member picker, whose `Select` is its own Enter and whose
    // `Exit` is lit as often as not when it opens.
    const bool picker =
        F.picker_takes_enter && menu_bar::called_from_picker(cpu, ctx);
    if (!tabled && !script && !list_takes_command && !picker) {
      return;
    }
    const std::uint16_t answer = letter_for_enter<F>(cpu, ctx);
    if (answer != 0) {
      menu_bar::answer_key(cpu, F.profile, head, answer);
    }
    return;
  }

  if (menu_bar::called_from(cpu, ctx, F.arrow_callers)) {
    // A caller that uses the arrows keeps them.
    return;
  }
  menu_bar::answer_key(cpu, F.profile, head,
                       key == key_left ? key_comma : key_period);
}

/// A program's one point: the routine's read.
template <const bar_keys_facts& F>
constexpr std::array<seam_point, 1> bar_keys_points_of() {
  return {{{.module = F.profile.menu_overlay,
            .offset = F.profile.menu_key_read_call,
            .run = &at_key_read<F>}}};
}

constexpr std::array<seam_point, 1> bar_keys_point_table =
    bar_keys_points_of<pool_of_radiance_bar_keys>();
static_assert(bar_keys_point_table.size() == bar_keys_point_count);

constexpr std::array<seam_point, 1> curse_bar_keys_point_table =
    bar_keys_points_of<curse_bar_keys>();

constexpr std::array<seam_point, 1> pools_bar_keys_point_table =
    bar_keys_points_of<pools_bar_keys>();

constexpr std::array<seam_point, 1> champions_bar_keys_point_table =
    bar_keys_points_of<champions_bar_keys>();

constexpr std::array<seam_point, 1> knights_bar_keys_point_table =
    bar_keys_points_of<knights_bar_keys>();

constexpr std::array<seam_point, 1> gateway_bar_keys_point_table =
    bar_keys_points_of<gateway_bar_keys>();

constexpr std::array<seam_point, 1> treasures_bar_keys_point_table =
    bar_keys_points_of<treasures_bar_keys>();

}  // namespace

std::span<const seam_point> bar_keys_points() noexcept {
  return bar_keys_point_table;
}

std::span<const seam_point> curse_bar_keys_points() noexcept {
  return curse_bar_keys_point_table;
}

std::span<const seam_point> pools_bar_keys_points() noexcept {
  return pools_bar_keys_point_table;
}

std::span<const seam_point> champions_bar_keys_points() noexcept {
  return champions_bar_keys_point_table;
}

std::span<const seam_point> knights_bar_keys_points() noexcept {
  return knights_bar_keys_point_table;
}

std::span<const seam_point> gateway_bar_keys_points() noexcept {
  return gateway_bar_keys_point_table;
}

std::span<const seam_point> treasures_bar_keys_points() noexcept {
  return treasures_bar_keys_point_table;
}

}  // namespace amberfolio::machine
