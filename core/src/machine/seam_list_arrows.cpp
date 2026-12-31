// SPDX-License-Identifier: AGPL-3.0-only
//
// The list-arrows piece of `modern-controls` (seam_modern_controls.cpp): the up
// and down arrows step the highlight in the program's pick-lists, as Home and
// End already do (#423), and step the selected party member at the bars where
// Home and End do (#435).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// All of it addresses, offsets and scan codes. Not one byte of the
// program is reproduced here.
//
// **There is one vertical pick-list routine**, in overlay 25, and every
// list in the game goes through it: race, gender, class and alignment at
// character creation, the shops, training, coin selection, adding to the
// party, the encounter lists, the camp's Display. It draws the rows,
// keeps a highlight, and reads its keys through the program's menu-bar
// routine, in the same overlay, **in raw mode**.
//
// In raw mode the menu-bar routine hands a key it has no command for
// back as itself, and says so through an out-parameter, a byte in the
// caller's frame whose address the caller passed: one when the key is
// raw, zero when it is a bar command or a confirmation. An extended key
// (an arrow, Home, End, a page key) comes back as its scan code with the
// byte set. The list acts on four of them and ignores the rest:
//
//   * `0x47` (Home) steps up one row, `0x4F` (End) steps down one;
//   * `0x49` (PgUp) and `0x51` (PgDn) page, when a page is there.
//
// Up (`0x48`) and Down (`0x50`) come back the same way and are dropped.
// With the byte *clear*, `0x50` is the bar's own `P`, the Prev command,
// which is why the byte is read before anything is rewritten.
//
// The same routine translates the digits, on the number row and the keypad
// alike: 8 and 2 come back as `0x48` and `0x50` with the byte set, and 7 and
// 1 as `0x47` and `0x4F`. The program cannot tell the number row from the
// keypad (both deliver the same character), so the digits 7 and 1 already
// step a list and, with this seam, 8 and 2 do too.
//
// **The party-member picker** (Trade's receiver, "Cast Spell on whom",
// a script's party pick) lives in the resident image. It reads through
// the same menu-bar routine, in raw mode, and steps on `0x4F` to the
// next member and `0x47` to the previous one, dropping the arrows in the
// same way. Its out-parameter is a byte in its own frame.
//
//
// **The party cursor and the command bars** (#435). Many command bars
// are raw-mode callers of the menu-bar routine too, and hand every raw key
// to one resident routine, the party cursor's, through its thunk. It steps
// the selected member back on `G` (Home) and forward on `O` (End), and **on
// any other key moves the selection to the head of the party**. So at the
// camp bar, its Magic and Alter sub-bars, the post-combat bars, the shops,
// the temples and the script prompts, Up and Down are not dropped: they
// throw away the player's selection. Home and End are the only keys that
// step the member there.
//
// **The party-order screen** is one of them, and Home and End do more
// there: with a member picked up, `G` moves it up the order and `O` moves it
// down. Up and Down do the same with the seam on.
//
// Most of these callers compare the key with letters and not with the
// out-parameter, and a raw scan code is a letter: Up is `H` and Down is `P`.
// Each caller that could act on one was read, and acts on it only with the
// out-parameter clear (docs/seams.md §10 lists each).
//
//
// What the seam does
// ------------------
//
// **Three points.** Two are where the menu-bar routine returns to its
// caller, with AL the key. The handler runs before the instruction that
// stores AL, so a rewrite is what the caller sees:
//
//   * the byte is set and AL is `0x48`: AL becomes `0x47`;
//   * the byte is set and AL is `0x50`: AL becomes `0x4F`;
//   * anything else: nothing is touched.
//
// The third is **inside the menu-bar routine**, at the call into its
// key-read routine (overlay 25, `0x0572`, the point `bar-keys` has too).
// The keystroke it is about to read is the head of the BIOS ring at 40:1Eh.
// If it is an extended Up or Down (character zero, so not a keypad digit),
// and the routine was called from a caller in the table below, the handler
// writes Home or End over it before the program reads it. The program's
// party cursor then steps the member as it does for a typed Home or End.
//
// The program's own steppers do the rest, so the arrows wrap, skip titles
// and scroll exactly as Home and End do.
//
// **The keypad's 8 and 2** (#447). With Num Lock on, the keypad delivers
// the character: ring word `0x4838` and `0x5032`, the arrows' scan codes
// with a digit for a character. The menu-bar routine translates a digit
// in raw mode **after** its read, through the table in the data segment
// (`0x288C`): `1` to `9` become `O P Q K` (a space) `M G H I`, the letters
// the keypad's layout implies, and the out-parameter is set. So `8` comes
// back as `H` and `2` as `P`, which the party cursor does not know, and
// the selection goes to the head. The routine looks at the character and
// never at the scan code, so a rewrite at the same point turns a keypad 8
// into a keypad 7 (`0x4737`, which the table turns into `G`) and a keypad 2
// into a keypad 1 (`0x4F31`, `O`): the cursor steps back and forward, as
// Home and End. The number row's digits (scan codes `0x02` to `0x0B`)
// are not touched: with `hero-keys` they select a member, and without it
// they are the program's own.
//
// **The scope is positive rather than inferred.** The arrows move the
// party in 3D, in the wilderness and in combat, and a host cannot tell
// from outside when one is free. The first two points are reached only from
// inside a pick-list and a picker, so no other screen's arrow is ever
// offered to the handler. **The third is a table of callers**, an
// allowlist: a caller is in it when raw Home and End reach the party cursor
// there and Up and Down do nothing else. A caller the table does not name
// is never touched, and a frame it does not know is not one.
//
// **The callers are identified by the routine's far return address**,
// overlay-qualified, exactly as `bar-keys` does it (seam_menu_bar.h): the
// frame holds the caller's offset and segment, and a caller is in the table
// when its segment is the one the program's overlay manager says that
// module is at now and its offset is the instruction after the call.
//
//   | caller | module | return offset | what Up and Down do there today |
//   |---|---|---|---|
//   | the camp bar | overlay 15 | `0x1F24` | the party cursor: the selection goes to the head |
//   | camp's Magic bar | overlay 15 | `0x1447` | the same |
//   | camp's Alter bar | overlay 15 | `0x1CA4` | the same |
//   | the party-order screen | overlay 15 | `0x17DA` | the same; with a member picked up, nothing |
//   | the post-combat Take bar | overlay 5 | `0x0D91` | nothing: it calls the cursor on `G` and `O` only |
//   | the post-combat treasure bar | overlay 5 | `0x1024` | nothing: the same |
//   | the shop's bar | overlay 6 | `0x061F` | nothing: the same |
//   | the temple's bar | overlay 4 | `0x0DAA` | nothing: the same |
//   | the script prompts | overlay 7 | `0x16EB` | the party cursor: the selection goes to the head |
//
// **Left out, and why**, with the whole audit in docs/seams.md §10: the
// adventuring bars (Up and Down move the party), the combat move loop and
// aim cursor (they move the fighter and the cursor), the stat editor
// (Up and Down are its rows), the rest-time menu (Up and Down are Inc and
// Dec), the game-speed screen (they are its two commands), the main menu
// (its own seam, #434), and every caller that is not raw and does not show
// the party list, which throws an arrow away.
//
// **At a bar that is not raw** (#469). A caller with raw mode off throws
// Up and Down away, so there is no caller to hand a Home or an End to. At
// the door bars, camp's Portraits and Monsters bar and the save slot bar,
// which show the party list, the seam steps the selection itself by the
// party cursor's rule (Up is `G`: the member before, from the head the
// tail; Down is `O`: the member after, the tail stays), writes it to the
// selected-member pointer and calls the program's own roster drawer, and
// answers the key with the one the program throws away. The step and the
// table of those callers are shared with `hero-keys` (seam_party_select.h).
//
// **Checks the byte is a byte the routine writes.** The menu-bar routine
// sets it to zero or one and nothing else. Any other value is not the
// frame these facts describe, and the handler declines and touches
// nothing.
//
// **Qualified as overlay 25.** The list's point is in the overlay and is
// resolved through the program's own word for where it is (seam.h,
// `seam_module::load_segment_at`). The module is identified by its bytes
// as read. The store release's GAME.OVR differs from the repack's only
// inside overlay 2 (docs/seams.md §5), so this module's digest is the
// same on both. The callers' modules are identified by the manager's word
// and the return offset and not by digest: a point in each would make the
// seam inert while that overlay is out of memory, which is most of the time.
//
//
// The fidelity claim (docs/seams.md §8.5)
// ---------------------------------------
//
// On and no arrow pressed at a list or a bar, the run is byte for byte the
// run with the seam off: the handlers read nothing and write nothing unless
// AL, or the ring's head word, is an arrow or the keypad's 8 or 2. The pair
// is an `identical` and a `contrast` (tests/sessions/README.md).
//
//
// What it is not yet, at the point of definition (docs/seams.md §8.5)
// -------------------------------------------------------------------
//
// Nothing outstanding. Out of scope, filed apart: the main menu's Up,
// Down and Enter (#434).

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "seam_builtin.h"
#include "seam_menu_bar.h"
#include "seam_party_select.h"

namespace amberfolio::machine {
namespace {

// --- The keys --------------------------------------------------------------
//
// The mechanism's constants: the same on every program, because they are
// the keyboard's and the routine's, not a place in a program.

constexpr std::uint8_t scan_home = 0x47;
constexpr std::uint8_t scan_up = 0x48;
constexpr std::uint8_t scan_end = 0x4F;
constexpr std::uint8_t scan_down = 0x50;

/// The same keys as the BIOS ring holds them: scan code high, character
/// low. An extended key's character is zero, which is what tells it from a
/// keypad digit that shares its scan code.
constexpr std::uint16_t ring_home = 0x4700;
constexpr std::uint16_t ring_up = 0x4800;
constexpr std::uint16_t ring_end = 0x4F00;
constexpr std::uint16_t ring_down = 0x5000;

/// The keypad's digits with Num Lock on: the scan code is the one the arrow
/// or navigation key has, and the character is the digit, which is what
/// tells them from the extended keys. 8 and 2 are what the seam reads; 7 and
/// 1 are what it writes.
constexpr std::uint16_t ring_pad_8 = 0x4838;
constexpr std::uint16_t ring_pad_2 = 0x5032;
constexpr std::uint16_t ring_pad_7 = 0x4737;
constexpr std::uint16_t ring_pad_1 = 0x4F31;

using menu_bar::caller;

// --- One program's facts ---------------------------------------------------

/// What this piece needs to know about one program: where its pick-list and
/// its party-member picker come back from the menu-bar routine and keep the
/// routine's out-parameter, and which of the routine's callers hand Home
/// and End to the party cursor. The module the list lives in, the read
/// point and the pushback slot are the profile's, because other pieces have
/// points in the same places.
struct list_arrows_facts {
  const program_profile& profile;

  /// The out-parameter's address in the pick-list's frame, below BP. The
  /// list's point is the profile's `pick_list_bar_return`, in its menu
  /// overlay.
  std::uint16_t list_flag_below_bp;

  /// The party-member picker: the module it is in, the instruction after
  /// its call into the menu-bar routine (which stores the key), and the
  /// out-parameter's address in its frame, below BP.
  seam_module picker_module;
  std::uint32_t picker_after_input;
  std::uint16_t picker_flag_below_bp;

  /// The callers whose Home and End step the selected party member and
  /// whose Up and Down do nothing else (docs/seams.md §10 has each by two
  /// routes).
  std::span<const caller> roster_callers;

  /// Where Up and Down step the selection at the bars that are not raw and
  /// show the party list (#469, `seam_party_select.h`); null where they do
  /// not.
  const party_select::facts* bars_that_are_not_raw;

  /// In the profile's `roster_overlay`: the instruction after the character
  /// editor's second key read in its name field, which stores the scan code
  /// of an extended key; zero where the editor has no name field.
  std::uint32_t name_field_after_read;
};

// --- Pool of Radiance ------------------------------------------------------

/// The callers, by the instruction after the call into the menu-bar
/// routine; the words are the overlay manager's, from the profile.
constexpr std::array<caller, 9> pool_of_radiance_roster_callers{{
    {.load_segment_at = pool_of_radiance.camp_overlay.load_segment_at,
     .return_offset = 0x1F24},  // the camp bar
    {.load_segment_at = pool_of_radiance.camp_overlay.load_segment_at,
     .return_offset = 0x1447},  // camp's Magic bar
    {.load_segment_at = pool_of_radiance.camp_overlay.load_segment_at,
     .return_offset = 0x1CA4},  // camp's Alter bar
    {.load_segment_at = pool_of_radiance.camp_overlay.load_segment_at,
     .return_offset = 0x17DA},  // the party-order screen
    {.load_segment_at = pool_of_radiance.post_combat_load_segment_at,
     .return_offset = 0x0D91},  // the post-combat Take bar
    {.load_segment_at = pool_of_radiance.post_combat_load_segment_at,
     .return_offset = 0x1024},  // the post-combat treasure bar
    {.load_segment_at = pool_of_radiance.shop_load_segment_at,
     .return_offset = 0x061F},  // the shop's bar
    {.load_segment_at = pool_of_radiance.temple_load_segment_at,
     .return_offset = 0x0DAA},  // the temple's bar
    {.load_segment_at = pool_of_radiance.script_runner_load_segment_at,
     .return_offset = 0x16EB},  // the script prompts
}};

/// Pool of Radiance: the list's out-parameter at `BP-0x57`; the picker in
/// the resident image, its out-parameter at `BP-0x2B`; nine callers; and
/// the four bars that are not raw.
constexpr list_arrows_facts pool_of_radiance_list_arrows{
    .profile = pool_of_radiance,
    .list_flag_below_bp = 0x57,
    .picker_module = resident_image,
    .picker_after_input = menu_bar::pool_of_radiance_picker_return,
    .picker_flag_below_bp = 0x2B,
    .roster_callers = pool_of_radiance_roster_callers,
    .bars_that_are_not_raw = &party_select::pool_of_radiance_facts,
    .name_field_after_read = 0};

// --- Curse of the Azure Bonds ---------------------------------------------

constexpr const program_profile& curse = curse_of_the_azure_bonds;

/// Curse's callers whose raw keys go to the party cursor and whose Up and
/// Down do nothing else, by the instruction after the call into the
/// menu-bar routine (docs/seams.md §10). And the character editor's, where
/// Home and End step the field (`G` the one before, `O` the one after) and
/// Up and Down do nothing: Pool of Radiance's editor steps its rows on Up
/// and Down itself.
constexpr std::array<caller, 10> curse_roster_callers{{
    {.load_segment_at = curse.camp_overlay.load_segment_at,
     .return_offset = 0x24FD},  // the camp bar
    {.load_segment_at = curse.camp_overlay.load_segment_at,
     .return_offset = 0x152B},  // camp's Magic bar
    {.load_segment_at = curse.camp_overlay.load_segment_at,
     .return_offset = 0x1D83},  // camp's Alter bar
    {.load_segment_at = curse.camp_overlay.load_segment_at,
     .return_offset = 0x18BE},  // the party-order screen
    {.load_segment_at = curse.post_combat_load_segment_at,
     .return_offset = 0x0F87},  // the post-combat Take bar
    {.load_segment_at = curse.post_combat_load_segment_at,
     .return_offset = 0x1239},  // the post-combat treasure bar
    {.load_segment_at = curse.shop_load_segment_at,
     .return_offset = 0x07DF},  // the shop's bar
    {.load_segment_at = curse.temple_load_segment_at,
     .return_offset = 0x0E91},  // the temple's bar
    {.load_segment_at = curse.script_runner_load_segment_at,
     .return_offset = 0x1811},  // the script prompts
    {.load_segment_at = curse.roster_overlay.load_segment_at,
     .return_offset = 0x29AA},  // the character editor, Modify
}};

/// Curse's callers with raw mode off whose screen shows the party list
/// (docs/modern-controls.md): the two door bars of the adventuring loop and
/// the save slot bar. Curse's camp has no Portraits and Monsters bar.
constexpr std::array<caller, 3> curse_bars_that_are_not_raw{{
    {.load_segment_at = curse.adventure_overlay.load_segment_at,
     .return_offset = 0x0CD7},  // a locked door's bar
    {.load_segment_at = curse.adventure_overlay.load_segment_at,
     .return_offset = 0x0E16},  // a stuck door's bar
    {.load_segment_at = curse.slots_overlay.load_segment_at,
     .return_offset = 0x3FA7},  // the save slot bar
}};

constexpr party_select::facts curse_party_select{
    .profile = curse_of_the_azure_bonds,
    .callers = curse_bars_that_are_not_raw};

/// Curse of the Azure Bonds (#555): the list's out-parameter at `BP-0x57`,
/// as on Pool of Radiance; the picker in the profile's `summary_overlay`,
/// its out-parameter at `BP-0x2B`; ten callers; three bars that are not
/// raw; and the editor's name field, which reads its keys itself.
constexpr list_arrows_facts curse_list_arrows{
    .profile = curse_of_the_azure_bonds,
    .list_flag_below_bp = 0x57,
    .picker_module = curse.summary_overlay,
    .picker_after_input = 0x2EE5,
    .picker_flag_below_bp = 0x2B,
    .roster_callers = curse_roster_callers,
    .bars_that_are_not_raw = &curse_party_select,
    .name_field_after_read = 0x295A};

// --- The handlers ----------------------------------------------------------

/// The menu-bar routine has just returned AL, with its out-parameter at
/// SS:BP-`flag_below_bp`. If the byte says the key is a raw one and the
/// key is an arrow, hand back Home or End instead.
void step_like_home_and_end(machine& box, seam_context& ctx,
                            std::uint16_t flag_below_bp) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();

  const std::uint8_t key = regs.get(cpu::reg8::al);
  if (key != scan_up && key != scan_down) {
    return;
  }

  const std::uint8_t raw = cpu.read_byte(
      regs[cpu::sreg::ss],
      static_cast<std::uint16_t>(regs[cpu::reg16::bp] - flag_below_bp));
  if (raw == 0) {
    // A bar command, not a raw key: 0x50 here is the bar's own Prev.
    return;
  }
  if (raw != 1) {
    // The routine writes zero or one. Not the frame these facts describe.
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  regs.set(cpu::reg8::al, key == scan_up ? scan_home : scan_end);
}

template <const list_arrows_facts& F>
void step_the_list(machine& box, seam_context& ctx) {
  step_like_home_and_end(box, ctx, F.list_flag_below_bp);
}

template <const list_arrows_facts& F>
void step_the_picker(machine& box, seam_context& ctx) {
  step_like_home_and_end(box, ctx, F.picker_flag_below_bp);
}

/// The character editor's name field has read an extended key's scan code
/// into AL, outside the menu-bar routine: Up and Down become Home and End,
/// which step the field there as at its scores.
void step_the_field(machine& box, seam_context& /*ctx*/) {
  cpu::registers& regs = box.processor().regs();
  const std::uint8_t key = regs.get(cpu::reg8::al);
  if (key == scan_up || key == scan_down) {
    regs.set(cpu::reg8::al, key == scan_up ? scan_home : scan_end);
  }
}

/// What each key the handler acts on becomes. The arrows become Home and
/// End. The keypad's 8 and 2 with Num Lock on (a character, so not the
/// arrows) become its 7 and 1, which the menu-bar routine's own table turns
/// into `G` and `O`; the scan code is Home's and End's, so the keys are
/// told apart from the number row's, whose scan codes are `0x02` to `0x0B`.
struct rewrite {
  std::uint16_t from;
  std::uint16_t to;
};

constexpr std::array<rewrite, 4> rewrites{
    {{.from = ring_up, .to = ring_home},
     {.from = ring_down, .to = ring_end},
     {.from = ring_pad_8, .to = ring_pad_7},
     {.from = ring_pad_2, .to = ring_pad_1}}};

/// Up and Down at a bar that is **not raw** (#469), where the menu-bar
/// routine throws every extended key away and there is no caller to hand a
/// Home or an End to. The target is what the party cursor would have
/// chosen (`step::back` for Up, `step::forward` for Down), and the step is
/// the one `hero-keys` takes for a digit there (seam_party_select.h): the
/// selection written, the program's own roster drawer called, the key
/// answered with the one the program throws away.
void select_at_a_bar_that_is_not_raw(const party_select::facts& f, machine& box,
                                     seam_context& ctx,
                                     const menu_bar::pending_key& pending) {
  if (pending.key != ring_up && pending.key != ring_down) {
    return;
  }
  cpu::processor& cpu = box.processor();
  switch (party_select::at_a_party_bar(f, cpu, ctx, 0)) {
    case party_select::where::not_here:
      return;
    case party_select::where::frame_unknown:
      ctx.decline(seam_reason::point_not_recognized);
      return;
    case party_select::where::here:
      break;
  }
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  if (!party_select::is_the_data_segment(f.profile, ctx, ds)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const party_select::party members =
      party_select::read_party(f.profile, cpu, ds);
  if (!members.readable) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (party_select::map_over_the_roster(box)) {
    return;
  }

  const unsigned current = party_select::member_index(
      members,
      party_select::read_pointer(cpu, ds, f.profile.data_current_member));
  const unsigned target = party_select::stepped_index(
      members, current,
      pending.key == ring_up ? party_select::step::back
                             : party_select::step::forward);
  if (target >= members.size || target == current) {
    // Nobody to step to (the tail stays, a party of one, a selection that
    // is no member): the routine goes back to waiting, as it would have
    // for a key it threw away.
    party_select::answer_with_the_ignored_key(cpu, f.profile, pending.at);
    return;
  }
  if (!party_select::select_and_redraw(f.profile, box, ctx, ds,
                                       members.member[target], pending.at)) {
    ctx.decline(seam_reason::point_not_recognized);
  }
}

/// The program is about to read the keystroke at the head of the ring. If
/// it is an extended Up or Down, or the keypad's 8 or 2, and the caller is
/// one that steps the party cursor on Home and End, make it Home or End (or
/// the keypad's 7 or 1).
template <const list_arrows_facts& F>
void step_the_party(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();

  const std::array<std::uint16_t, 4> wanted{ring_up, ring_down, ring_pad_8,
                                            ring_pad_2};
  const std::optional<menu_bar::pending_key> pending =
      menu_bar::key_about_to_be_read(box, F.profile, wanted);
  if (!pending) {
    return;
  }
  if (!menu_bar::called_from(cpu, ctx, F.roster_callers)) {
    if constexpr (F.bars_that_are_not_raw != nullptr) {
      select_at_a_bar_that_is_not_raw(*F.bars_that_are_not_raw, box, ctx,
                                      *pending);
    }
    return;
  }
  for (const rewrite& r : rewrites) {
    if (r.from == pending->key) {
      menu_bar::answer_key(cpu, F.profile, pending->at, r.to);
      return;
    }
  }
}

/// A program's points: the list's, the picker's and the read's, and the
/// editor's name field where it has one.
// --- Pools of Darkness: Home and End ---------------------------------------
//
// The other way round from the first two games. Every list and party bar of
// this program takes Up and Down itself and throws Home and End away, the
// keys that pick a party member and step a list everywhere else. So Home and
// End become Up and Down there; and where the program throws those away too,
// or walks with them, but shows the party (walking, the save slot bar from
// camp), the piece selects the member itself, by this program's own cursor
// rule: it wraps at both ends.

/// One such program's callers of the menu-bar routine, by what its Up and
/// Down do there.
struct home_and_end_facts {
  const program_profile& profile;

  /// Lists and party bars, whose Up and Down step the row or the member,
  /// and the party-member pickers, whose do too.
  std::span<const caller> stepping_callers;
  std::span<const caller> pickers;

  /// Walking, whose Up and Down walk; and the save slot bar, whose are
  /// thrown away.
  std::span<const caller> walking;
  std::span<const caller> save_slots;

  /// Below BP in the menu-bar routine's frame: whether its bar has two
  /// rows, which Up and Down then move between. Zero where no bar has.
  std::uint16_t two_rows_below_bp;
};

constexpr const program_profile& pools = pools_of_darkness;

constexpr std::array<caller, 12> pools_stepping_callers{{
    {.load_segment_at = pools.menu_overlay.load_segment_at,
     .return_offset = pools.pick_list_bar_return},  // every list
    {.load_segment_at = pools.adventure_overlay.load_segment_at,
     .return_offset = pools.view_bar_return},  // the party's bar
    {.load_segment_at = pools.camp_overlay.load_segment_at,
     .return_offset = 0x292E},  // the camp bar
    {.load_segment_at = pools.camp_overlay.load_segment_at,
     .return_offset = 0x1152},  // camp's Magic bar
    {.load_segment_at = pools.camp_overlay.load_segment_at,
     .return_offset = 0x176E},  // camp's Alter bar
    {.load_segment_at = pools.camp_overlay.load_segment_at,
     .return_offset = 0x14B3},  // the party-order screen
    {.load_segment_at = pools.temple_load_segment_at,
     .return_offset = 0x0B97},  // the temple's bar
    {.load_segment_at = pools.post_combat_load_segment_at,
     .return_offset = 0x0FCF},  // the post-combat Take bar
    {.load_segment_at = pools.post_combat_load_segment_at,
     .return_offset = 0x11BA},  // the post-combat treasure bar
    {.load_segment_at = pools.shop_load_segment_at,
     .return_offset = 0x0812},  // the shop's bar
    {.load_segment_at = pools.script_runner_load_segment_at,
     .return_offset = 0x0FB1},                            // the script prompts
    {.load_segment_at = 0x470, .return_offset = 0x0174},  // the vault's bar
}};

/// The two party-member pickers: the party menu's, and the one that asks
/// whom a spell or an item is for.
constexpr std::array<caller, 2> pools_pickers{{
    {.load_segment_at = pools.view_overlay.load_segment_at,
     .return_offset = 0x35C2},
    {.load_segment_at = pools.summary_overlay.load_segment_at,
     .return_offset = 0x3561},
}};

constexpr std::array<caller, 1> pools_walking{
    {{.load_segment_at = pools.adventure_overlay.load_segment_at,
      .return_offset = pools.move_bar_return}}};
constexpr std::array<caller, 1> pools_save_slots{
    {{.load_segment_at = pools.slots_overlay.load_segment_at,
      .return_offset = 0x2A87}}};

constexpr home_and_end_facts pools_home_and_end{
    .profile = pools_of_darkness,
    .stepping_callers = pools_stepping_callers,
    .pickers = pools_pickers,
    .walking = pools_walking,
    .save_slots = pools_save_slots,
    .two_rows_below_bp = 0x186};

// --- Champions of Krynn ----------------------------------------------------
//
// Pools of Darkness' case on Secret of the Silver Blades' bars: Up and Down
// step every list and party bar, and Home and End do nothing at a list and
// select the first member at a bar.

constexpr const program_profile& champions = champions_of_krynn;

constexpr std::array<caller, 11> champions_stepping_callers{{
    {.load_segment_at = champions.menu_overlay.load_segment_at,
     .return_offset = champions.pick_list_bar_return},  // every list
    {.load_segment_at = champions.adventure_overlay.load_segment_at,
     .return_offset = champions.view_bar_return},  // the party's bar
    {.load_segment_at = champions.camp_overlay.load_segment_at,
     .return_offset = 0x2D03},  // the camp bar
    {.load_segment_at = champions.camp_overlay.load_segment_at,
     .return_offset = 0x1C88},  // camp's Magic bar
    {.load_segment_at = champions.camp_overlay.load_segment_at,
     .return_offset = 0x2584},  // camp's Alter bar
    {.load_segment_at = champions.camp_overlay.load_segment_at,
     .return_offset = 0x201B},  // the party-order screen
    {.load_segment_at = champions.temple_load_segment_at,
     .return_offset = 0x0F54},  // the temple's bar
    {.load_segment_at = champions.post_combat_load_segment_at,
     .return_offset = 0x1050},  // the post-combat Take bar
    {.load_segment_at = champions.post_combat_load_segment_at,
     .return_offset = 0x131C},  // the post-combat treasure bar
    {.load_segment_at = champions.shop_load_segment_at,
     .return_offset = 0x08C5},  // the shop's bar
    {.load_segment_at = champions.script_runner_load_segment_at,
     .return_offset = 0x18EC},  // the script prompts
}};
constexpr std::array<caller, 2> champions_pickers{{
    {.load_segment_at = champions.view_overlay.load_segment_at,
     .return_offset = 0x3714},
    {.load_segment_at = champions.summary_overlay.load_segment_at,
     .return_offset = 0x33AF},
}};
constexpr std::array<caller, 1> champions_walking{
    {{.load_segment_at = champions.adventure_overlay.load_segment_at,
      .return_offset = champions.move_bar_return}}};
constexpr std::array<caller, 1> champions_save_slots{
    {{.load_segment_at = champions.slots_overlay.load_segment_at,
      .return_offset = 0x2327}}};

constexpr home_and_end_facts champions_home_and_end{
    .profile = champions_of_krynn,
    .stepping_callers = champions_stepping_callers,
    .pickers = champions_pickers,
    .walking = champions_walking,
    .save_slots = champions_save_slots,
    .two_rows_below_bp = 0};

// --- Death Knights of Krynn: Home and End -----------------------------------
//
// Pools of Darkness' callers and its cursor's rule, at their own addresses.

constexpr const program_profile& knights = death_knights_of_krynn;

constexpr std::array<caller, 12> knights_stepping_callers{{
    {.load_segment_at = knights.menu_overlay.load_segment_at,
     .return_offset = knights.pick_list_bar_return},  // every list
    {.load_segment_at = knights.adventure_overlay.load_segment_at,
     .return_offset = knights.view_bar_return},  // the party's bar
    {.load_segment_at = knights.camp_overlay.load_segment_at,
     .return_offset = 0x31BE},  // the camp bar
    {.load_segment_at = knights.camp_overlay.load_segment_at,
     .return_offset = 0x1AA5},  // camp's Magic bar
    {.load_segment_at = knights.camp_overlay.load_segment_at,
     .return_offset = 0x2222},  // camp's Alter bar
    {.load_segment_at = knights.camp_overlay.load_segment_at,
     .return_offset = 0x1E06},  // the party-order screen
    {.load_segment_at = knights.temple_load_segment_at,
     .return_offset = 0x088C},  // the temple's bar
    {.load_segment_at = knights.post_combat_load_segment_at,
     .return_offset = 0x0E40},  // the post-combat Take bar
    {.load_segment_at = knights.post_combat_load_segment_at,
     .return_offset = 0x106E},  // the post-combat treasure bar
    {.load_segment_at = knights.shop_load_segment_at,
     .return_offset = 0x07EA},  // the shop's bar
    {.load_segment_at = knights.script_runner_load_segment_at,
     .return_offset = 0x1699},                            // the script prompts
    {.load_segment_at = 0x330, .return_offset = 0x0172},  // the vault's bar
}};

constexpr std::array<caller, 2> knights_pickers{{
    {.load_segment_at = knights.view_overlay.load_segment_at,
     .return_offset = 0x3095},
    {.load_segment_at = knights.summary_overlay.load_segment_at,
     .return_offset = 0x3493},
}};

constexpr std::array<caller, 1> knights_walking{
    {{.load_segment_at = knights.adventure_overlay.load_segment_at,
      .return_offset = knights.move_bar_return}}};
constexpr std::array<caller, 1> knights_save_slots{
    {{.load_segment_at = knights.slots_overlay.load_segment_at,
      .return_offset = 0x2834}}};

constexpr home_and_end_facts knights_home_and_end{
    .profile = death_knights_of_krynn,
    .stepping_callers = knights_stepping_callers,
    .pickers = knights_pickers,
    .walking = knights_walking,
    .save_slots = knights_save_slots,
    .two_rows_below_bp = 0x175};

// --- Gateway to the Savage Frontier: Home and End --------------------------
//
// Champions of Krynn's callers and Pools of Darkness' cursor, which wraps at
// both ends. The party has a bar on the overland too, and a journey's vault
// one of its own; walking is the same bar in both places, turning included.

constexpr const program_profile& gateway = gateway_to_the_savage_frontier;

constexpr std::array<caller, 13> gateway_stepping_callers{{
    {.load_segment_at = gateway.menu_overlay.load_segment_at,
     .return_offset = gateway.pick_list_bar_return},  // every list
    {.load_segment_at = gateway.adventure_overlay.load_segment_at,
     .return_offset = gateway.view_bar_return},  // the party's bar
    {.load_segment_at = gateway.adventure_overlay.load_segment_at,
     .return_offset = 0x09C6},  // the party's bar on the overland
    {.load_segment_at = gateway.camp_overlay.load_segment_at,
     .return_offset = 0x2D69},  // the camp bar
    {.load_segment_at = gateway.camp_overlay.load_segment_at,
     .return_offset = 0x15AB},  // camp's Magic bar
    {.load_segment_at = gateway.camp_overlay.load_segment_at,
     .return_offset = 0x2025},  // camp's Alter bar
    {.load_segment_at = gateway.camp_overlay.load_segment_at,
     .return_offset = 0x1A41},  // the party-order screen
    {.load_segment_at = gateway.temple_load_segment_at,
     .return_offset = 0x100F},  // the temple's bar
    {.load_segment_at = gateway.post_combat_load_segment_at,
     .return_offset = 0x1112},  // the post-combat Take bar
    {.load_segment_at = gateway.post_combat_load_segment_at,
     .return_offset = 0x1424},  // the post-combat treasure bar
    {.load_segment_at = gateway.shop_load_segment_at,
     .return_offset = 0x08FF},  // the shop's bar
    {.load_segment_at = gateway.script_runner_load_segment_at,
     .return_offset = 0x191F},                            // the script prompts
    {.load_segment_at = 0x450, .return_offset = 0x0381},  // the vault's bar
}};
constexpr std::array<caller, 2> gateway_pickers{{
    {.load_segment_at = gateway.roster_overlay.load_segment_at,
     .return_offset = 0x0193},
    {.load_segment_at = gateway.summary_overlay.load_segment_at,
     .return_offset = 0x34D2},
}};
constexpr std::array<caller, 1> gateway_walking{
    {{.load_segment_at = gateway.adventure_overlay.load_segment_at,
      .return_offset = gateway.move_bar_return}}};
constexpr std::array<caller, 1> gateway_save_slots{
    {{.load_segment_at = gateway.slots_overlay.load_segment_at,
      .return_offset = 0x3E62}}};

constexpr home_and_end_facts gateway_home_and_end{
    .profile = gateway_to_the_savage_frontier,
    .stepping_callers = gateway_stepping_callers,
    .pickers = gateway_pickers,
    .walking = gateway_walking,
    .save_slots = gateway_save_slots,
    .two_rows_below_bp = 0xBD};

// --- Treasures of the Savage Frontier: Home and End --------------------------
//
// Pools of Darkness' callers and its cursor's rule, at their own addresses.

constexpr const program_profile& treasures = treasures_of_the_savage_frontier;

constexpr std::array<caller, 12> treasures_stepping_callers{{
    {.load_segment_at = treasures.menu_overlay.load_segment_at,
     .return_offset = treasures.pick_list_bar_return},  // every list
    {.load_segment_at = treasures.adventure_overlay.load_segment_at,
     .return_offset = treasures.view_bar_return},  // the party's bar
    {.load_segment_at = treasures.camp_overlay.load_segment_at,
     .return_offset = 0x2F19},  // the camp bar
    {.load_segment_at = treasures.camp_overlay.load_segment_at,
     .return_offset = 0x127A},  // camp's Magic bar
    {.load_segment_at = treasures.camp_overlay.load_segment_at,
     .return_offset = 0x1901},  // camp's Alter bar
    {.load_segment_at = treasures.camp_overlay.load_segment_at,
     .return_offset = 0x15F3},  // the party-order screen
    {.load_segment_at = treasures.temple_load_segment_at,
     .return_offset = 0x0C02},  // the temple's bar
    {.load_segment_at = treasures.post_combat_load_segment_at,
     .return_offset = 0x1093},  // the post-combat Take bar
    {.load_segment_at = treasures.post_combat_load_segment_at,
     .return_offset = 0x1286},  // the post-combat treasure bar
    {.load_segment_at = treasures.shop_load_segment_at,
     .return_offset = 0x0859},  // the shop's bar
    {.load_segment_at = treasures.script_runner_load_segment_at,
     .return_offset = 0x11B8},                            // the script prompts
    {.load_segment_at = 0x4A0, .return_offset = 0x0186},  // the vault's bar
}};

constexpr std::array<caller, 2> treasures_pickers{{
    {.load_segment_at = treasures.view_overlay.load_segment_at,
     .return_offset = 0x3E52},
    {.load_segment_at = treasures.summary_overlay.load_segment_at,
     .return_offset = 0x38F7},
}};

constexpr std::array<caller, 1> treasures_walking{
    {{.load_segment_at = treasures.adventure_overlay.load_segment_at,
      .return_offset = treasures.move_bar_return}}};
constexpr std::array<caller, 1> treasures_save_slots{
    {{.load_segment_at = treasures.slots_overlay.load_segment_at,
      .return_offset = 0x2F2F}}};

constexpr home_and_end_facts treasures_home_and_end{
    .profile = treasures_of_the_savage_frontier,
    .stepping_callers = treasures_stepping_callers,
    .pickers = treasures_pickers,
    .walking = treasures_walking,
    .save_slots = treasures_save_slots,
    .two_rows_below_bp = 0x16B};

void select_the_member(const program_profile& profile, machine& box,
                       seam_context& ctx, bool back, std::uint16_t key_at) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  const party_select::party members =
      party_select::read_party(profile, cpu, ds);
  const unsigned current = party_select::member_index(
      members,
      party_select::read_pointer(cpu, ds, profile.data_current_member));
  if (!members.readable || current >= members.size) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const unsigned target =
      (current + (back ? members.size - 1U : 1U)) % members.size;
  if (target == current) {
    return;  // a party of one: the program throws the key away.
  }
  if (!party_select::select_and_redraw(profile, box, ctx, ds,
                                       members.member[target], key_at)) {
    ctx.decline(seam_reason::point_not_recognized);
  }
}

template <const home_and_end_facts& F>
void home_and_end(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::array<std::uint16_t, 8> wanted{ring_home,  ring_end,  ring_pad_7,
                                            ring_pad_1, ring_up,   ring_down,
                                            ring_pad_8, ring_pad_2};
  const std::optional<menu_bar::pending_key> pending =
      menu_bar::key_about_to_be_read(box, F.profile, wanted);
  if (!pending) {
    return;
  }
  const std::uint16_t key = pending->key;
  const bool home_or_end = key == ring_home || key == ring_end ||
                           key == ring_pad_7 || key == ring_pad_1;
  const bool stepping =
      home_or_end && (menu_bar::called_from(cpu, ctx, F.stepping_callers) ||
                      menu_bar::called_from(cpu, ctx, F.pickers));
  const bool walking =
      home_or_end && menu_bar::called_from(cpu, ctx, F.walking);
  const bool saving = menu_bar::called_from(cpu, ctx, F.save_slots);
  if (!stepping && !walking && !saving) {
    return;
  }
  cpu::registers& regs = cpu.regs();
  const std::uint16_t ds = regs[cpu::sreg::ds];
  if (!party_select::is_the_data_segment(F.profile, ctx, ds)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (party_select::map_over_the_roster(box)) {
    return;
  }
  if (stepping) {
    if (F.two_rows_below_bp == 0 ||
        cpu.read_byte(regs[cpu::sreg::ss],
                      static_cast<std::uint16_t>(regs[cpu::reg16::bp] -
                                                 F.two_rows_below_bp)) == 0) {
      for (const rewrite& r : rewrites) {
        if (r.to == key) {
          menu_bar::answer_key(cpu, F.profile, pending->at, r.from);
          return;
        }
      }
    }
    return;
  }
  if (saving &&
      cpu.read_byte(ds, F.profile.data_game_mode) != F.profile.mode_camp) {
    return;  // from the party menu, whose own roster is another layout.
  }
  const bool back = key == ring_home || key == ring_pad_7 || key == ring_up ||
                    key == ring_pad_8;
  select_the_member(F.profile, box, ctx, back, pending->at);
}

template <const list_arrows_facts& F>
constexpr auto list_arrows_points_of() {
  constexpr std::size_t name_points = F.name_field_after_read != 0 ? 1 : 0;
  std::array<seam_point, 3 + name_points> out{
      {{.module = F.profile.menu_overlay,
        .offset = F.profile.pick_list_bar_return,
        .run = &step_the_list<F>},
       {.module = F.picker_module,
        .offset = F.picker_after_input,
        .run = &step_the_picker<F>},
       {.module = F.profile.menu_overlay,
        .offset = F.profile.menu_key_read_call,
        .run = &step_the_party<F>}}};
  if constexpr (name_points != 0) {
    out[3] = {.module = F.profile.roster_overlay,
              .offset = F.name_field_after_read,
              .run = &step_the_field};
  }
  return out;
}

constexpr auto list_arrows_point_table =
    list_arrows_points_of<pool_of_radiance_list_arrows>();
static_assert(list_arrows_point_table.size() == list_arrows_point_count);

constexpr auto curse_list_arrows_point_table =
    list_arrows_points_of<curse_list_arrows>();
static_assert(curse_list_arrows_point_table.size() ==
              curse_list_arrows_point_count);

template <const home_and_end_facts& F>
constexpr std::array<seam_point, 1> home_and_end_points_of() {
  return {{{.module = F.profile.menu_overlay,
            .offset = F.profile.menu_key_read_call,
            .run = &home_and_end<F>}}};
}

constexpr std::array<seam_point, 1> pools_list_arrows_point_table =
    home_and_end_points_of<pools_home_and_end>();
static_assert(pools_list_arrows_point_table.size() ==
              pools_list_arrows_point_count);

constexpr std::array<seam_point, 1> champions_list_arrows_point_table{
    {{.module = champions.menu_overlay,
      .offset = champions.menu_key_read_call,
      .run = &home_and_end<champions_home_and_end>}}};

constexpr std::array<seam_point, 1> knights_list_arrows_point_table =
    home_and_end_points_of<knights_home_and_end>();

constexpr std::array<seam_point, 1> gateway_list_arrows_point_table =
    home_and_end_points_of<gateway_home_and_end>();

constexpr std::array<seam_point, 1> treasures_list_arrows_point_table =
    home_and_end_points_of<treasures_home_and_end>();

}  // namespace

std::span<const seam_point> list_arrows_points() noexcept {
  return list_arrows_point_table;
}

std::span<const seam_point> curse_list_arrows_points() noexcept {
  return curse_list_arrows_point_table;
}

std::span<const seam_point> pools_list_arrows_points() noexcept {
  return pools_list_arrows_point_table;
}

std::span<const seam_point> champions_list_arrows_points() noexcept {
  return champions_list_arrows_point_table;
}

std::span<const seam_point> knights_list_arrows_points() noexcept {
  return knights_list_arrows_point_table;
}

std::span<const seam_point> gateway_list_arrows_points() noexcept {
  return gateway_list_arrows_point_table;
}

std::span<const seam_point> treasures_list_arrows_points() noexcept {
  return treasures_list_arrows_point_table;
}

}  // namespace amberfolio::machine
