// SPDX-License-Identifier: AGPL-3.0-only
//
// The debug cheats: invulnerability, kill-all-enemies and wound-the-party
// (PLAN.md §5 item 6; M4-F5, #99, and M5-E1d, #196). The first seams
// keyed to a real fingerprint, qualified by a real overlay, toggled from
// both hosts — and the ones the playthrough sweep (#101) turns on to
// finish a combat without luck.
//
// Three seams, not one with three switches. PLAN.md §5's first
// requirement is "every seam has its own config key and UI toggle", and
// they are wanted separately: a sweep that wants combats *won* does not
// want the party unable to lose hit points in the saved game it then
// writes, and a playtest of the damage messages wants the party standing
// without combats ending themselves. Three ids, three switches, recorded
// in docs/seams.md.
//
// **PLAN.md §5 names two of them and this file carries three**, which is
// worth saying out loud rather than hoping nobody notices. The entry
// reads "invulnerability and kill-all-enemies, built early because they
// double as test tooling for the playthrough sweeps" — the *reason* is
// the test tooling, and #196 needed a piece of it that did not exist: a
// party hurt badly enough to make the Encamp Fix's own arithmetic do
// something. No shipped save slot holds one, `docs/playable.md` leg 2's
// fight destroys the party rather than wounding it, and a save file this
// project wrote would be a save file no other machine has. So the third
// cheat is the same enhancement's third switch, built for the same
// stated reason, and it is off by default like every other seam.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// Everything below is addresses, offsets and a digest — facts about a
// binary, which the clean-content rule allows and CONTRIBUTING.md names
// explicitly. Not a byte of the program is reproduced here.
//
// A character is a record, and the record carries — at the offsets named
// below — its current hit points, a wound status (6 is slain), a flag
// that is non-zero while the combatant is up and counted, a combat-side
// index (0 for the party, otherwise the enemies), a far pointer to a
// per-combat scratch block, and a far pointer to the next record in the
// roster list. The list's head is a far pointer in the program's data
// segment, which DS addresses throughout; the game mode byte there reads
// 5 during tactical combat; and a byte per combat side counts the bodies
// still standing, indexed by the side.
//
// **Damage lands in one resident routine.** Whatever deals it — a melee
// result, a spell, a monster's special attack — arrives at one procedure
// in the resident image, reached by a far call, with two arguments: the
// record as a far pointer and the damage as a word. At its entry the
// stack holds the far return address, then **the damage word, then the
// record's offset and segment** — the far pointer pushed first, segment
// then offset, and the damage pushed last. The routine subtracts, sets
// the wound status by how far below zero the record went, writes the
// remaining hit points back if the character is still standing, and
// otherwise downs them: clears the flag, zeroes the hit points,
// decrements the side's body count, and clears a byte in the scratch
// block.
//
// That order is the one thing here that was written down backwards and
// stayed that way through #99, because nothing had ever run it against
// the program (#103). It was found by observation and not by reading the
// program: watch the byte a party member's hit points live at, take the
// address of whatever writes it, and walk the trace ring back to where
// control entered that code. `docs/playable.md` has the method.
//
// **Combat ends in one overlaid routine.** Once a round, the tactical
// loop calls an end check that lives in an overlaid code module; it
// consults each side's body count and answers "over" when one of them has
// reached zero. The overlay manager loads that module with one read —
// the profile's `combat_overlay` is the file, the offset and the length of
// that read, and the SHA-256 of the bytes it delivers, as the tracker records
// it (overlay.h).
//
// Which module that is comes from the overlay file's **own table**, and
// not from a trace. #129 asked instead "which recorded load last covered
// the address the end check ran at", got a different overlay entirely,
// and put its numbers here; #130 put the original ones back. Overlays
// share an arena and their landing ranges overlap over a run, so "which
// read covered this address" is not the same question as "which module
// owns this code" and does not have the same answer.
//
// **And where it is comes from the program, not from the read.** The
// manager moves a resident module inside its arena without reading it
// again, so the address the read landed at is not the address the
// routine runs from; that is #131, and the module's `load_segment_at`
// is the answer to it — the word the manager itself keeps the module's
// current segment in.
//
//
// What the seams do, and what they are careful not to do
// -----------------------------------------------------
//
// **Invulnerability** intercepts the damage routine's entry and, when the
// record on the stack is a party member's, writes a zero over the damage
// word. The program's own routine then runs on zero damage and reaches
// its own conclusion — the remaining hit points are the hit points, the
// status stays what it was — through its own code. Nothing about the
// record is touched directly, and an enemy's damage is left entirely
// alone: the qualifier is the side index, read from the record the
// program itself is about to read.
//
// **Kill-all-enemies is pulled** (#161). It is a `trigger` seam: while
// it is on, nothing happens, and it acts once for each time a person
// asks — a key on the desktop host, a button on the page, a `pull` line
// in a recording. Before that it fired at every end check, so switching
// it on once decided every subsequent fight, which is a setting rather
// than a cheat.
//
// **And it acts at the moment of the pull** (#163), which #161 did not.
// Its only point used to be the once-a-round end check, so a pull made
// mid-round was served when the round ended; the complaint that made it
// a trigger asked for both halves and got one. It now has two points:
//
//   * a point with **no address** (`seam_point::at_every_step`), offered
//     at every step boundary while the pull is outstanding, which acts
//     at the first step where its guard holds; and
//   * the end check, kept exactly as it was.
//
// The second is not redundant, and keeping it is the reason this change
// is safe to make from a tree with no copy of the program in it. The
// end check is the one address here that has ever been driven against
// the real thing and seen to end a real fight; the guard below is
// reasoning about structures nobody has watched at an arbitrary step.
// If that reasoning is wrong the guard declines, says so once, and the
// pull is served at the end of the round exactly as it was — a slower
// answer rather than a wrong one.
//
// **What the address bought, and what the guard has to buy back.** A
// seam acts at a CS:IP breakpoint because a known instruction in known
// code is a place where the structures the handler edits are known not
// to be half-way through being edited by the program (PLAN.md §5). The
// end check has that argument in the strongest form available here: the
// program's very next act there is to rebuild both sides' counts from
// the roster. A point with no address has no such argument and must
// build one out of what the machine says, which is weaker evidence and
// is written down as such at `combat_roster_ready()` below — including
// the thing it cannot rule out.
//
// **Both points do the same thing**: deal `debug_damage` to every
// standing non-party combatant, exactly as the program's own damage
// routine deals damage to one. A combatant it does not finish keeps its
// remaining hit points and stays standing, in its side's count, with no
// status change; one it does finish is downed the way the routine downs
// one — slain, held flag cleared, hit points zero, the side's body count
// decremented, the scratch byte cleared. Damage rather than a written
// corpse is what makes the mid-round point defensible at all: what this
// leaves behind is a machine state the program produces for itself
// several times a round.
//
// The end check then rebuilds both counts from the held flags — which is
// why the cleared flag and not the decrement is what ends the combat —
// finds the enemies' side at zero, and ends it through its own logic,
// with its own post-combat code running unmodified. Outside combat both
// points decline, and a roster walk is bounded so a record whose next
// pointer is not what the facts say cannot spin the host.
//
// Driven through a wilderness encounter against seven soldiers, one
// firing ends it: `THE PARTY HAS WON. EACH CHARACTER RECEIVES 107
// EXPERIENCE POINTS.` The same script with the seam off is still in the
// fight when the run's tick budget expires. That run predates the
// trigger and was driven by the flag alone; the same script now needs a
// pull as well, which is a line in `docs/playable.md` rather than a
// change to anything committed — no recording in `tests/sessions/`
// enables this seam.
//
// The immediate point *has* been driven against the program since, on a
// player's copy, from `fight.rec`'s own key script: pulled during the
// round it reports `fired=1 reached=1 waited=0`, and pulled before the
// round begins it reports `fired=1 reached=0 waited=8327644` — the
// guard declining for 6.98 virtual seconds and then serving. Pulled
// after the combat ended it reports `fired=0 reached=1 waiting` and one
// `inert point_not_recognized`, which is the guard refusing and keeping
// the pull. The same script before this change waited 22110288 ticks,
// because the end check is arrived at exactly once per encounter.
// `docs/seams.md` §10 has the table.
//
// **`debug_damage` has now been measured** (#271), on 2026-09-02, on a
// player's copy, driving the wilderness from the shipped slot J — three
// characters, `HULK`, `MULE` and `THIEF`. Two encounters, both pulled
// with the tactical map already up, and the instrument is `--watch
// 6814:2`, the program's own body counts for the two sides:
//
//   * a group of **seven soldiers** at 9,2 N — `6814=0703` before the
//     pull, `6814=0003` at the frame of it (`fired=1 reached=1
//     waited=0`), and the fight ended `THE PARTY HAS WON. EACH
//     CHARACTER RECEIVES 107 EXPERIENCE POINTS.`;
//   * a group of **two centaurs** at 10,2 N, which the program's own
//     combat roster panel puts at `CENTAUR HITPOINTS 20 AC 5` — the one
//     encounter reached whose hit points the game states. `6814=0203`
//     before the pull, `6814=0003` at the frame of it, and the party
//     won again.
//
// So one pull finished every combatant in both, and 120 is enough for
// what a routed walk from the committed slots reaches. What it does
// *not* do is find the ceiling: nothing met had more than twenty stated
// hit points, and the field is a byte, so a combatant between 121 and
// 255 is possible and has not been seen. A pull that leaves an enemy
// standing is still `debug_damage` being wrong rather than the seam.
//
// Both are fail-closed by construction (#99): unavailable on any binary
// but the two whose facts are below (the fingerprints), inert while the end check's
// module is not loaded — which the program's own record answers at the
// step it is asked, for both of kill-all's points (#97, #131, #163) —
// and nothing on the hot path when off (#96). With kill-all on and
// nobody having pulled it, the address-free point costs one bool and
// the machine is the machine it would have been.

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "seam_builtin.h"
#include "seam_dark_queen.h"

namespace amberfolio::machine {
namespace {

/// This seam's facts about one program: the shared ones through its
/// profile (program_profile.h), and four only the cheats read. One row
/// per program the cheats are available on (`cheat_rows` below, #554);
/// every handler is instantiated on one row, so a handler never asks
/// which program it is on.
struct cheat_facts {
  const program_profile& profile;
  /// The combat scratch block's far pointer, in a character record.
  std::uint16_t rec_scratch_offset;
  /// One byte per combat side, in the data segment: how many are still
  /// standing, indexed by the signed side byte.
  std::uint16_t data_side_counts;
  /// Where damage lands: an offset from the image segment, in the
  /// resident image, so the point is qualified by `resident_image`.
  std::uint32_t damage_routine_offset;
  /// The end check's entry, in the profile's combat overlay, as an
  /// offset from the start of the module — which is to say from the
  /// segment the module's load-segment word holds, wherever the manager
  /// has most recently put it.
  std::uint32_t end_check_offset;
  /// The fight that does not end with its enemies, on the one program that
  /// has it; zeros elsewhere.
  struct standing_field {
    /// In the area record: a word that is 1 while the party has to walk off
    /// the fight's map whoever is left on it.
    std::uint16_t area_walk_off;
    /// The figures by slot, from one: far pointers to their records, and at
    /// the same stride their column, row and, in the fourth byte, their
    /// shape, which is zero for one that is not on the map. Slot 0's third
    /// byte is the number of slots.
    std::uint16_t data_slot_records;
    std::uint16_t data_slot_squares;
    /// The slot on each square, a byte each and zero for nobody.
    std::uint16_t data_square_slots;
  } field{};
};

// --- The character record ----------------------------------------------
//
// The record's offsets are the profile's (program_profile.h). Two of them
// carry this file's own reasoning.
//
// **The held byte** (`record_held`) is whether this record is in its
// side's body count. **Not** a liveness flag, whatever it looks like: the
// routine that downs a combatant clears it, but a combatant is not up
// because it is set — `still_standing()` below is that test. What it *is*
// is the program's own ledger entry for the count: each side's count is
// **rebuilt** from these bytes, by a walk of this same roster, at the top
// of every round *and* inside the end check itself, immediately before the
// count is read. Between those rebuilds the program keeps the count by
// hand, decrementing as bodies drop. So clearing this is what actually
// ends a combat, and the decrement that goes with it is faithfulness
// rather than mechanism (#99).
//
// **The current hit points** (`record_hit_points`) are **a byte** — which
// is a claim worth stating out loud, because until #163 nothing in this
// tree depended on it. The only write this file ever made there was a
// zero, and a zero written as a byte is indistinguishable from a zero
// written as a word whenever the byte above it is already zero, so a field
// that was really wider would have gone unnoticed. Dealing damage writes a
// non-zero remainder and does depend on it. What is known: the record is
// one of single-byte fields — status, held, side — and this one is read
// and written as a byte here and has been since #99. What is *not* known
// is that a record whose hit points exceed 255 could not exist; nobody has
// watched one. The failure that would follow is bounded in the one
// direction that matters, and `debug_damage` says how.

/// The wound status that means slain.
constexpr std::uint8_t status_slain = 6;

/// Whether a combatant is still up, by its wound status: the program's
/// own test, which is membership of a two-element set — unhurt, or an
/// animated body. Everything else is out of the fight.
///
/// This is the fact that matters most in this file and the one easiest
/// to get wrong, because the record has a *held* byte right next to the
/// status that reads like a liveness flag and is not. Testing that byte
/// instead would let this seam down a combatant that is already down —
/// and downing decrements a side's body count, so doing it twice
/// corrupts the count the program ends the combat on.
[[nodiscard]] constexpr bool still_standing(std::uint8_t status) noexcept {
  return status == 0 /* unhurt */ || status == 1 /* animated */;
}

/// What a wounded party is left on: **one hit point each**, and nobody
/// is ever downed.
///
/// A rule rather than a number, which is the difference between this and
/// `debug_damage` below. There is no damage figure to justify: the most
/// a cheat can take off a character without changing anything else about
/// them is everything down to one, and the program's own damage routine
/// agrees — hand it `hit points - 1` and it takes the branch that writes
/// the remainder back, leaves the wound status where it found it, and
/// touches nothing else. So this seam writes what that routine would
/// have written, on records it would have accepted, and there is nothing
/// left over for it to be wrong about (below).
constexpr std::uint8_t wounded_to = 1;

/// The side index that is the party's. Signed, because the record's byte
/// is the signed index the program uses into the body counts.
constexpr std::int8_t side_party = 0;

/// The byte of the combat scratch block the program clears when a
/// combatant is downed.
constexpr std::uint16_t scratch_downed = 3;

/// How much damage a pull deals to each standing enemy.
///
/// **A chosen debug value, not a fact about the program.** Nothing in
/// this file's fact table says what anything in this game hits for; 120
/// is a number somebody picked for a debug cheat, high enough to finish
/// anything a party is likely to meet in one pull and low enough that a
/// combatant who is genuinely tougher survives and is *seen* to survive,
/// which is the difference between a cheat and a corpse-writer.
///
/// Subtracted saturating: 0 is the floor and it never wraps. That is
/// what makes the byte question above survivable rather than dangerous.
/// A saturating subtraction of the low byte can only *lower* the value
/// it is part of — if the field were secretly wider, the byte above it
/// is left alone and the number it holds goes down, never up. The worst
/// this can do to a record is deal less damage than it meant to, or
/// finish a combatant it should not have; it cannot heal one, and it is
/// never applied to the party.
constexpr std::uint8_t debug_damage = 120;

/// How many records a roster walk will follow before giving up: every
/// figure one fight holds, eight of the party and the 63 the program will
/// add (`scene.h`), and what keeps a record whose next pointer is not what
/// the facts say from spinning the host. The last fight of Treasures of
/// the Savage Frontier has all 71.
constexpr unsigned max_roster_walk = 71;

// --- Where damage lands ----------------------------------------------------

/// The stack at the damage routine's entry, as offsets from SP: the far return address
/// (four bytes, because the call is a far one), then the damage word,
/// then the record's far pointer — its offset, then its segment.
///
/// Observed, not assumed. One firing of the point, mid-encounter, with a
/// party member on eight hit points and one enemy on four:
///
///     +0=0489 +2=256A   the far return address
///     +4=0004           the damage: the party member went 8 -> 4
///     +6=0000 +8=3E0A   the record, and the roster says 3E0A:0000 is
///                       the party member
///
/// and the next firing carried `+4=0002 +8=3DF8`, which is the enemy
/// going 4 -> 2. Two arguments, both identified twice, in a frame that
/// reads as itself.
constexpr std::uint16_t frame_damage = 4;
constexpr std::uint16_t frame_record_offset = 6;
constexpr std::uint16_t frame_record_segment = 8;

// --- The rows ----------------------------------------------------------------

/// Pool of Radiance's: the baseline, every fact above driven on it.
constexpr cheat_facts pool_of_radiance_cheats{.profile = pool_of_radiance,
                                              .rec_scratch_offset = 0x108,
                                              .data_side_counts = 0x6814,
                                              .damage_routine_offset = 0x2DC8,
                                              .end_check_offset = 0x0880};

/// Curse of the Azure Bonds' (#554). The same mechanism, and the same
/// shape at every point: the damage routine takes the same two arguments
/// in the same frame, rounds them the same way, downs a combatant by the
/// same five writes (the scratch block's byte 3 among them), and keeps
/// one count per side in two adjacent bytes indexed by the side; the end
/// check is the once-a-round routine that rebuilds those counts and asks
/// whether either is zero.
///
/// **The damage routine is overlaid on this program**, where Pool of
/// Radiance's is resident: every caller reaches it through its overlay's
/// stub entry, which is resident, at image `0x0F72` (the stub's record is
/// at `0x0ED0`). A point there sees the caller's frame exactly as a point
/// at the routine's own entry would, because the stub only jumps.
///
/// The end check is in overlay 9 (the profile's `combat_overlay`). One
/// difference from Pool of Radiance is the program's and not this seam's:
/// with more than one of the party standing and every enemy down, the end
/// check asks whether to continue the battle and waits for Y or N before the fight
/// ends, so a pull that leaves no enemy standing is answered with that
/// question.
constexpr cheat_facts curse_cheats{.profile = curse_of_the_azure_bonds,
                                   .rec_scratch_offset = 0x18D,
                                   .data_side_counts = 0x6FAA,
                                   .damage_routine_offset = 0x0F72,
                                   .end_check_offset = 0x09B3};

/// Secret of the Silver Blades' (#608). The same mechanism again, at the
/// same shape: the damage routine is the one Curse of the Azure Bonds has,
/// instruction for instruction, with this program's offsets in it, and so
/// is the end check, the continue-the-battle question included.
///
/// **The damage routine is overlaid** here too (overlay 27, `+0x2953`),
/// and every caller reaches it through its stub's entry in the resident
/// image, at `0x15C1` (the stub's record is at `0x1510`, and this is its
/// thirtieth entry). The end check is in overlay 11 (the profile's
/// `combat_overlay`).
constexpr cheat_facts secret_cheats{.profile = secret_of_the_silver_blades,
                                    .rec_scratch_offset = 0x1A1,
                                    .data_side_counts = 0x87CC,
                                    .damage_routine_offset = 0x15C1,
                                    .end_check_offset = 0x0F61};

/// Pools of Darkness'. The same mechanism with this program's offsets: the
/// damage routine (overlay 25, `+0x2851`) takes the same two arguments,
/// downs a combatant by the same five writes, and is reached through its
/// stub's entry in the resident image, `0x0F6C`; the end check is in
/// overlay 10 (the profile's `combat_overlay`), with the
/// continue-the-battle question.
constexpr cheat_facts pools_cheats{.profile = pools_of_darkness,
                                   .rec_scratch_offset = 0x1E7,
                                   .data_side_counts = 0xA7CE,
                                   .damage_routine_offset = 0x0F6C,
                                   .end_check_offset = 0x0FDC};

/// Champions of Krynn's. Curse of the Azure Bonds' mechanism with this
/// program's offsets: the damage routine (overlay 25, `+0x24D7`) is reached
/// through its stub's entry in the resident image, `0x0F07`; the end check
/// is in overlay 9 (the profile's `combat_overlay`), with the
/// continue-the-battle question.
constexpr cheat_facts champions_cheats{.profile = champions_of_krynn,
                                       .rec_scratch_offset = 0x183,
                                       .data_side_counts = 0x6B2C,
                                       .damage_routine_offset = 0x0F07,
                                       .end_check_offset = 0x0B6D};

/// Death Knights of Krynn's: Pools of Darkness' routine and end check, the
/// routine (overlay 25, `+0x2715`) reached through its stub's entry at
/// `0x0DA1`.
constexpr cheat_facts knights_cheats{.profile = death_knights_of_krynn,
                                     .rec_scratch_offset = 0xBD,
                                     .data_side_counts = 0xBE68,
                                     .damage_routine_offset = 0x0DA1,
                                     .end_check_offset = 0x0ED0};

/// Gateway to the Savage Frontier's. The same mechanism at the same shape:
/// the damage routine (overlay 30, `+0x2938`) is reached through its stub's
/// entry in the resident image, `0x1087`, and the end check is in overlay 11
/// (the profile's `combat_overlay`), with the continue-the-battle question.
///
/// The fights on the way into the plaza of its last city go on when the
/// enemies are down, until somebody walks off the map, so there the downed
/// are taken off it (`clear_the_field`).
constexpr cheat_facts gateway_cheats{.profile = gateway_to_the_savage_frontier,
                                     .rec_scratch_offset = 0x18D,
                                     .data_side_counts = 0x824C,
                                     .damage_routine_offset = 0x1087,
                                     .end_check_offset = 0x0BBC,
                                     .field = {.area_walk_off = 0x402,
                                               .data_slot_records = 0x7FF0,
                                               .data_slot_squares = 0x795E,
                                               .data_square_slots = 0x7B12}};

/// Treasures of the Savage Frontier's: Pools of Darkness' routine and end
/// check again, the routine (overlay 28, `+0x2A5D`) reached through its
/// stub's entry at `0x10FC`.
constexpr cheat_facts treasures_cheats{
    .profile = treasures_of_the_savage_frontier,
    .rec_scratch_offset = 0x1E7,
    .data_side_counts = 0x9E12,
    .damage_routine_offset = 0x10FC,
    .end_check_offset = 0x10FA};

constexpr auto cheat_binaries =
    dark_queen::and_this_program(fingerprints_of(std::array{
        &pool_of_radiance, &curse_of_the_azure_bonds,
        &secret_of_the_silver_blades, &pools_of_darkness, &champions_of_krynn,
        &death_knights_of_krynn, &gateway_to_the_savage_frontier,
        &treasures_of_the_savage_frontier}));

// --- The handlers ------------------------------------------------------------

[[nodiscard]] std::uint16_t word_after(std::uint16_t at,
                                       std::uint16_t by) noexcept {
  return static_cast<std::uint16_t>(at + by);
}

/// Whether `segment:offset` can be read as a structure of the program's at
/// all: inside conventional RAM, and not in segment 0.
///
/// The address-free points are offered at any step boundary, and there DS
/// may be the overlay manager's or the display's. A read through such a
/// segment is a bus cycle at an address nobody answers for, or one that
/// loads the adapter's latches under a copy the program is making.
[[nodiscard]] bool in_program_memory(std::uint16_t segment,
                                     std::uint16_t offset) noexcept {
  /// Further than any byte of a combatant's record these seams read.
  constexpr std::uint32_t reach = 0x200;
  return segment != 0 && cpu::physical_address(segment, offset) + reach <=
                             conventional_ram_size;
}

/// At the damage routine's entry: zero the damage word when the target is
/// a party member. The program's own routine then runs on zero.
///
/// The frame is checked before it is edited, and the seam declines rather
/// than writing when the check fails (`seam_context::decline`, #96's
/// fail-closed rule). What is checked is the one thing that cannot be
/// argued with: a character record is a far pointer into the program's
/// own memory, and **nothing lives in segment 0** — that is the interrupt
/// vector table and the BDA (`machine/memory_map.h`). A frame whose
/// record argument reads `0000:0004` is not the frame these facts
/// describe, and a zero written into the word eight bytes up from SP is
/// then a zero written into whatever happens to be there.
///
/// That is not hypothetical. Driven against the real program (#103,
/// `docs/playable.md`), this point fires four times in a whole encounter
/// with exactly such frames, and the party's hit points come out
/// *different* from a run with the seam off — neither invulnerable nor
/// untouched, which is the worst of the three. The check makes the seam
/// say so once instead: one `inert point_not_recognized` line, and the
/// program left alone. Finding the routine this offset was meant to name
/// is #99's to finish.
template <const cheat_facts& F>
void spare_the_party(machine& box, seam_context& ctx) {
  const cheat_facts& f = F;
  cpu::processor& cpu = box.processor();
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t sp = regs[cpu::reg16::sp];

  const std::uint16_t record_offset =
      cpu.read_word(ss, word_after(sp, frame_record_offset));
  const std::uint16_t record_segment =
      cpu.read_word(ss, word_after(sp, frame_record_segment));
  if (record_segment == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const auto side = static_cast<std::int8_t>(cpu.read_byte(
      record_segment, word_after(record_offset, f.profile.record_side)));
  if (side != side_party) {
    // An enemy's damage is the program's business.
    return;
  }
  cpu.write_word(ss, word_after(sp, frame_damage), 0);
}

/// Take the downed enemies off the map of a fight that goes on without
/// them, as the program's own routine for a figure that goes down does: its
/// shape zeroed, and no square naming its slot. A record that is down and
/// still on the map is struck at, and strikes whoever steps away from it.
///
/// Nothing is done in a fight that ends with its enemies: the map is given
/// up with it.
void clear_the_field(const cheat_facts& f, cpu::processor& cpu,
                     std::uint16_t ds) {
  constexpr std::uint16_t stride = 4;
  constexpr std::uint16_t shape = 3;
  constexpr std::uint16_t count = 2;
  constexpr std::uint16_t squares = 50 * 25;
  constexpr unsigned most_slots = 72;

  const cheat_facts::standing_field& field = f.field;
  if (field.data_slot_records == 0) {
    return;
  }
  const std::uint16_t area = cpu.read_word(ds, f.profile.data_area_record);
  const std::uint16_t area_segment =
      cpu.read_word(ds, word_after(f.profile.data_area_record, 2));
  if (area_segment == 0 ||
      cpu.read_word(area_segment, word_after(area, field.area_walk_off)) != 1) {
    return;
  }
  const unsigned slots =
      cpu.read_byte(ds, word_after(field.data_slot_squares, count));
  if (slots > most_slots) {
    return;
  }
  std::array<bool, most_slots + 1> gone{};
  for (unsigned slot = 1; slot <= slots; ++slot) {
    const auto at = static_cast<std::uint16_t>(slot * stride);
    const std::uint16_t record =
        cpu.read_word(ds, word_after(field.data_slot_records, at));
    const std::uint16_t segment =
        cpu.read_word(ds, word_after(field.data_slot_records, at + 2));
    if (segment == 0 ||
        cpu.read_byte(segment, word_after(record, f.profile.record_side)) ==
            static_cast<std::uint8_t>(side_party) ||
        still_standing(cpu.read_byte(
            segment, word_after(record, f.profile.record_status)))) {
      continue;
    }
    gone[slot] = true;
    cpu.write_byte(ds, word_after(field.data_slot_squares, at + shape), 0);
  }
  for (std::uint16_t square = 0; square < squares; ++square) {
    const std::uint16_t at = word_after(field.data_square_slots, square);
    const std::uint8_t slot = cpu.read_byte(ds, at);
    if (slot <= slots && gone[slot]) {
      cpu.write_byte(ds, at, 0);
    }
  }
}

/// Deal `debug_damage` to every standing non-party combatant on the
/// roster, exactly as the program's own damage routine deals damage to
/// one — and down the ones it finishes, exactly as the routine downs
/// one.
///
/// Both of this seam's points do this and nothing else; what differs
/// between them is what each is willing to believe before calling it.
void strike_the_enemies(const cheat_facts& f, cpu::processor& cpu,
                        std::uint16_t ds) {
  std::uint16_t offset = cpu.read_word(ds, f.profile.data_roster_head);
  std::uint16_t segment =
      cpu.read_word(ds, word_after(f.profile.data_roster_head, 2));
  for (unsigned walked = 0;
       walked < max_roster_walk && (offset != 0 || segment != 0); ++walked) {
    if (segment == 0) {
      // A link that is not a pointer: nothing lives in segment 0, which
      // is the interrupt vector table and the BDA
      // (`machine/memory_map.h`). The walk stops rather than writing a
      // wound status into somebody's interrupt vector — the same
      // argument `spare_the_party` makes about a record on the stack,
      // which this walk had never made about a record in the list.
      return;
    }
    const auto side = static_cast<std::int8_t>(
        cpu.read_byte(segment, word_after(offset, f.profile.record_side)));
    const bool standing = still_standing(
        cpu.read_byte(segment, word_after(offset, f.profile.record_status)));

    if (side != side_party && standing) {
      const std::uint8_t hit_points = cpu.read_byte(
          segment, word_after(offset, f.profile.record_hit_points));
      if (hit_points > debug_damage) {
        // Still in the fight, and therefore still in its side's count:
        // the remainder goes back and **nothing else changes**. That is
        // what the program's own routine does with a character who
        // survives, and it is the branch that makes a body count kept by
        // hand stay right — the program decrements when a body drops, so
        // a seam that decremented for a survivor would put the count
        // below the number of bodies.
        cpu.write_byte(segment, word_after(offset, f.profile.record_hit_points),
                       static_cast<std::uint8_t>(hit_points - debug_damage));
      } else {
        // Down, the way the routine downs one. Cleared **held** is what
        // ends the combat: the end check re-tallies both sides' counts
        // from the held bytes, by walking this same roster, immediately
        // before it reads them, so a body left held would come back into
        // the count however many times it had been decremented for.
        //
        // The decrement was faithfulness rather than mechanism while
        // this seam only ever fired *at* that re-tally (#99). It is not
        // any more (#163). Firing mid-round leaves the program running
        // on a count it keeps by hand until the next rebuild, and
        // anything that reads the count before then — a turn's targeting,
        // a "is anybody left" test — reads what this leaves. So the
        // decrement is load-bearing now, and the survivor branch above
        // not decrementing is half of the same rule.
        cpu.write_byte(segment, word_after(offset, f.profile.record_status),
                       status_slain);
        cpu.write_byte(segment, word_after(offset, f.profile.record_held), 0);
        cpu.write_byte(segment, word_after(offset, f.profile.record_hit_points),
                       0);

        // The side's body count, indexed by the signed side byte exactly
        // as the program indexes it.
        const auto count_at = static_cast<std::uint16_t>(
            static_cast<std::int32_t>(f.data_side_counts) + side);
        cpu.write_byte(
            ds, count_at,
            static_cast<std::uint8_t>(cpu.read_byte(ds, count_at) - 1));

        const std::uint16_t scratch_offset =
            cpu.read_word(segment, word_after(offset, f.rec_scratch_offset));
        const std::uint16_t scratch_segment = cpu.read_word(
            segment, word_after(offset, f.rec_scratch_offset + 2));
        if (scratch_offset != 0 || scratch_segment != 0) {
          cpu.write_byte(scratch_segment,
                         word_after(scratch_offset, scratch_downed), 0);
        }
      }
    }

    const std::uint16_t next_offset =
        cpu.read_word(segment, word_after(offset, f.profile.record_next));
    const std::uint16_t next_segment =
        cpu.read_word(segment, word_after(offset, f.profile.record_next + 2));
    offset = next_offset;
    segment = next_segment;
  }
  clear_the_field(f, cpu, ds);
}

/// Whether the machine, at this arbitrary step boundary, is one this seam
/// is willing to write to — the guard the address-free point has instead
/// of an address (#163).
///
/// Read-only, and every one of these is a fact this file already knew:
///
///   1. the game mode byte reads `mode_combat`;
///   2. the roster head is a far pointer, and **nothing lives in
///      segment 0** — that is the interrupt vector table and the BDA
///      (`machine/memory_map.h`), the same argument `spare_the_party`
///      makes about a record on the stack;
///   3. every link in the list is a far pointer too, by the same
///      argument, and the list **ends** within `max_roster_walk` rather
///      than being cut off by it;
///   4. somebody on the party's side is standing, and somebody who is
///      not is standing — a combat roster with a fight still in it;
///   5. and for each of those, the program's own body count for that
///      side is non-zero, so the two structures this seam writes agree
///      with each other before it writes either.
///
/// One byte is not a guard: 5 is a plausible value for an uninitialized
/// byte, and a data segment that has not been set up yet holds plenty of
/// them. Five conditions across three structures is a different claim,
/// and the ones that carry it are 3 and 5 — garbage is very unlikely to
/// be a null-terminated list of far pointers whose side bytes index
/// non-zero counters.
///
/// **What it cannot rule out**, and this is the honest limit: that the
/// program is itself part-way through walking this roster — its own
/// re-tally at the top of a round, or a targeting pass — with a record
/// pointer or a running count in a register. This guard reads the same
/// structures that code reads and cannot see its registers. Two things
/// make that survivable rather than fatal. The state left behind is the
/// state the program's own damage routine leaves several times a round,
/// mid-walk or not; and any count this puts wrong is rebuilt from the
/// held bytes at the end check, before it is read to decide the combat.
/// A stale count *within* the round is the real exposure, and it is the
/// reason the decrement in `strike_the_enemies` is not optional.
///
/// **What it assumed**, and what settled it: that the party is on this
/// roster, and that side 0 is the party's. The fact table said so and
/// nobody had watched it. **Watched, on 2026-09-02, in the wilderness
/// leg of `docs/playable.md` §"A fight the pull ends"** (#271):
/// `--watch 6814:2` through two driven fights on the shipped slot J,
/// whose party is three characters. The byte at the side counts
/// itself held **3** — the party's own size — from the moment the
/// counts were set to the end of both combats, while the byte beside it
/// held the enemies' count (7 soldiers, then 2 centaurs) and was the one
/// a pull took to zero. If it had been the other way round, condition 4
/// would never have held, this point would have declined and said so
/// once, and the end check would have served the pull as it did before.
[[nodiscard]] bool combat_roster_ready(const cheat_facts& f,
                                       cpu::processor& cpu, std::uint16_t ds) {
  if (!in_program_memory(ds, f.profile.data_game_mode) ||
      !in_program_memory(ds, f.profile.data_roster_head) ||
      cpu.read_byte(ds, f.profile.data_game_mode) != f.profile.mode_combat) {
    return false;
  }
  std::uint16_t offset = cpu.read_word(ds, f.profile.data_roster_head);
  std::uint16_t segment =
      cpu.read_word(ds, word_after(f.profile.data_roster_head, 2));

  bool party_standing = false;
  bool enemy_standing = false;
  // One more turn than the walk that writes takes, so that a list of
  // exactly `max_roster_walk` records is seen to *end* rather than to
  // run out.
  for (unsigned walked = 0; walked <= max_roster_walk; ++walked) {
    if (offset == 0 && segment == 0) {
      return party_standing && enemy_standing;
    }
    if (!in_program_memory(segment, offset)) {
      return false;  // a link that is not a pointer
    }
    const auto side = static_cast<std::int8_t>(
        cpu.read_byte(segment, word_after(offset, f.profile.record_side)));
    if (still_standing(cpu.read_byte(
            segment, word_after(offset, f.profile.record_status)))) {
      const auto count_at = static_cast<std::uint16_t>(
          static_cast<std::int32_t>(f.data_side_counts) + side);
      if (cpu.read_byte(ds, count_at) == 0) {
        // A body is up and its side's count says nobody is. The two
        // structures disagree, which is what being part-way through
        // something looks like from out here.
        return false;
      }
      if (side == side_party) {
        party_standing = true;
      } else {
        enemy_standing = true;
      }
    }
    const std::uint16_t next_offset =
        cpu.read_word(segment, word_after(offset, f.profile.record_next));
    const std::uint16_t next_segment =
        cpu.read_word(segment, word_after(offset, f.profile.record_next + 2));
    offset = next_offset;
    segment = next_segment;
  }
  return false;  // it did not end
}

/// The address-free point (#163): offered at every step boundary while
/// the pull is outstanding, acting at the first one where the guard
/// holds and declining — which keeps the latch — at every one before it.
template <const cheat_facts& F>
void fell_the_enemies_now(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  if (!combat_roster_ready(F, cpu, ds)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  strike_the_enemies(F, cpu, ds);
}

/// At the end check's entry, in combat: the same damage, and let the
/// check find the enemies' side count at zero.
///
/// The guard here is the old one — the mode byte, and a roster head that
/// is a pointer — because the address is most of the evidence and has
/// been driven against the real program. Outside combat it **declines**
/// rather than returning: doing nothing and calling the pull served
/// would answer a person's request with nothing at all, and since #163
/// the pull has somewhere better to be served anyway.
template <const cheat_facts& F>
void fell_the_enemies(machine& box, seam_context& ctx) {
  const cheat_facts& f = F;
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  if (cpu.read_byte(ds, f.profile.data_game_mode) != f.profile.mode_combat ||
      cpu.read_word(ds, word_after(f.profile.data_roster_head, 2)) == 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  strike_the_enemies(F, cpu, ds);
}

// --- Wounding the party (M5-E1d, #196) -------------------------------------

/// Whether the machine is at the camp screen with a roster this seam is
/// willing to write to: the mode byte says camp, and the roster is a
/// list that **ends** rather than one that runs out.
///
/// **The guard is the whole of the address**, because this point has
/// none (`fell_the_enemies_now` above has the same shape and the same
/// caveat). What it has to establish is that DS is the program's data
/// segment — a read through a segment that is not is a bus cycle at an
/// address nobody answers for, which is exactly what the Encamp Fix's
/// first cut did and what `docs/playable.md` leg 7 caught it doing.
///
/// Camp is the tightest honest answer available. The mode byte reads 2
/// there and nowhere else; the camp screen is a menu loop waiting on a
/// key, so nothing is part-way through editing a character record; and
/// it is where a person asking to be hurt is asking, because it is where
/// the thing that heals them lives. A pull made anywhere else is not
/// refused — it is **kept**, because a declined trigger keeps its latch
/// (§3a), so pulling this and then pressing ENCAMP serves it.
[[nodiscard]] bool party_is_at_camp(const cheat_facts& f, cpu::processor& cpu,
                                    std::uint16_t ds) {
  if (!in_program_memory(ds, f.profile.data_game_mode) ||
      !in_program_memory(ds, f.profile.data_roster_head) ||
      cpu.read_byte(ds, f.profile.data_game_mode) != f.profile.mode_camp) {
    return false;
  }
  std::uint16_t offset = cpu.read_word(ds, f.profile.data_roster_head);
  std::uint16_t segment =
      cpu.read_word(ds, word_after(f.profile.data_roster_head, 2));
  if (offset == 0 && segment == 0) {
    return false;  // nobody to hurt
  }
  // One more turn than the walk that writes takes, so a list of exactly
  // `max_roster_walk` records is seen to end rather than to run out.
  for (unsigned walked = 0; walked <= max_roster_walk; ++walked) {
    if (offset == 0 && segment == 0) {
      return true;
    }
    if (!in_program_memory(segment, offset)) {
      return false;  // a link that is not a pointer
    }
    const std::uint16_t next_offset =
        cpu.read_word(segment, word_after(offset, f.profile.record_next));
    const std::uint16_t next_segment =
        cpu.read_word(segment, word_after(offset, f.profile.record_next + 2));
    offset = next_offset;
    segment = next_segment;
  }
  return false;  // it did not end
}

/// Leave every member of the party on one hit point, and **down nobody**.
///
/// The write is one byte per record and it is the byte the program's own
/// damage routine writes for `hit points - 1` on a record it accepts —
/// so what this leaves behind is a machine state the program produces
/// for itself every time somebody is hit and survives. Nothing else in
/// the record is touched: not the wound status, not the held flag, not a
/// side's body count, none of which that branch of the routine touches
/// either.
///
/// **It only ever writes to a record the routine would have written to**,
/// and that is what makes the sentence above true rather than nearly
/// true. `still_standing()` is the routine's own gate — unhurt or an
/// animated body — and for anything else the routine *downs* the
/// character instead of writing hit points back. A cheat that wounded
/// those would be writing something the program would not have written,
/// and one that downed them would be kill-all pointed at the party.
///
/// A member already on one hit point or fewer is left alone: the damage
/// would be zero, and zero damage on a record whose hit points are zero
/// is the one input that makes the routine's own arithmetic decide the
/// character is unconscious.
void wound_the_party(const cheat_facts& f, cpu::processor& cpu,
                     std::uint16_t ds) {
  std::uint16_t offset = cpu.read_word(ds, f.profile.data_roster_head);
  std::uint16_t segment =
      cpu.read_word(ds, word_after(f.profile.data_roster_head, 2));
  for (unsigned walked = 0;
       walked < max_roster_walk && (offset != 0 || segment != 0); ++walked) {
    if (segment == 0) {
      return;  // a link that is not a pointer
    }
    const std::uint8_t status =
        cpu.read_byte(segment, word_after(offset, f.profile.record_status));
    const std::uint8_t hit_points =
        cpu.read_byte(segment, word_after(offset, f.profile.record_hit_points));
    if (still_standing(status) && hit_points > wounded_to) {
      cpu.write_byte(segment, word_after(offset, f.profile.record_hit_points),
                     wounded_to);
    }
    const std::uint16_t next_offset =
        cpu.read_word(segment, word_after(offset, f.profile.record_next));
    const std::uint16_t next_segment =
        cpu.read_word(segment, word_after(offset, f.profile.record_next + 2));
    offset = next_offset;
    segment = next_segment;
  }
}

/// The point, which has no address and is offered at every step boundary
/// while the pull is outstanding (§3a, #163).
template <const cheat_facts& F>
void wound_the_party_now(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  if (!party_is_at_camp(F, cpu, ds)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  wound_the_party(F, cpu, ds);
}

template <const cheat_facts& F>
constexpr std::array<seam_point, 1> invulnerable_points{
    {{.module = resident_image,
      .offset = F.damage_routine_offset,
      .run = &spare_the_party<F>}}};

/// Two points, both in the module the end check lives in, and the module
/// is what they have in common rather than an accident: the address-free
/// one is address-free, not qualifier-free, and the engine will not offer
/// it while the program's own record says that module is not loaded. So
/// "the tactical combat code is in memory" is a precondition of the
/// immediate point too, and this seam's `armed` row goes on meaning
/// exactly what it meant.
///
/// The immediate one first, so that a step which is both — the end
/// check, with a pull outstanding — is served by the point that answers
/// what the person asked for.
template <const cheat_facts& F>
constexpr std::array<seam_point, 2> kill_all_points{
    {{.module = F.profile.combat_overlay,
      .run = &fell_the_enemies_now<F>,
      .at_every_step = true},
     {.module = F.profile.combat_overlay,
      .offset = F.end_check_offset,
      .run = &fell_the_enemies<F>}}};

/// One point, in the resident image — which is always resident, so this
/// seam's `armed` row means "the program is the program" and nothing
/// more. The camp screen's own module would be the tighter qualifier and
/// is deliberately not used: this seam's guard reads the mode byte the
/// camp screen writes, which says the same thing about the *machine*
/// rather than about which overlay happens to be in memory, and a second
/// copy of that module's facts in this file would be a second copy to
/// keep in step.
template <const cheat_facts& F>
constexpr std::array<seam_point, 1> wound_party_points{
    {{.module = resident_image,
      .run = &wound_the_party_now<F>,
      .at_every_step = true}}};

/// Each seam's points on every program but the baseline, whose points are
/// the definition's own `points` (seam.h, schema 9).
constexpr std::array<seam_program_points, 8> invulnerable_programs{
    {{.fingerprint = curse_of_the_azure_bonds.fingerprint,
      .points = invulnerable_points<curse_cheats>},
     {.fingerprint = secret_of_the_silver_blades.fingerprint,
      .points = invulnerable_points<secret_cheats>},
     {.fingerprint = pools_of_darkness.fingerprint,
      .points = invulnerable_points<pools_cheats>},
     {.fingerprint = champions_of_krynn.fingerprint,
      .points = invulnerable_points<champions_cheats>},
     {.fingerprint = death_knights_of_krynn.fingerprint,
      .points = invulnerable_points<knights_cheats>},
     {.fingerprint = gateway_to_the_savage_frontier.fingerprint,
      .points = invulnerable_points<gateway_cheats>},
     {.fingerprint = treasures_of_the_savage_frontier.fingerprint,
      .points = invulnerable_points<treasures_cheats>},
     {.fingerprint = dark_queen::fingerprint,
      .points = dark_queen::invulnerable_points}}};
constexpr std::array<seam_program_points, 8> kill_all_programs{
    {{.fingerprint = curse_of_the_azure_bonds.fingerprint,
      .points = kill_all_points<curse_cheats>},
     {.fingerprint = secret_of_the_silver_blades.fingerprint,
      .points = kill_all_points<secret_cheats>},
     {.fingerprint = pools_of_darkness.fingerprint,
      .points = kill_all_points<pools_cheats>},
     {.fingerprint = champions_of_krynn.fingerprint,
      .points = kill_all_points<champions_cheats>},
     {.fingerprint = death_knights_of_krynn.fingerprint,
      .points = kill_all_points<knights_cheats>},
     {.fingerprint = gateway_to_the_savage_frontier.fingerprint,
      .points = kill_all_points<gateway_cheats>},
     {.fingerprint = treasures_of_the_savage_frontier.fingerprint,
      .points = kill_all_points<treasures_cheats>},
     {.fingerprint = dark_queen::fingerprint,
      .points = dark_queen::kill_all_points}}};
constexpr std::array<seam_program_points, 8> wound_party_programs{
    {{.fingerprint = curse_of_the_azure_bonds.fingerprint,
      .points = wound_party_points<curse_cheats>},
     {.fingerprint = secret_of_the_silver_blades.fingerprint,
      .points = wound_party_points<secret_cheats>},
     {.fingerprint = pools_of_darkness.fingerprint,
      .points = wound_party_points<pools_cheats>},
     {.fingerprint = champions_of_krynn.fingerprint,
      .points = wound_party_points<champions_cheats>},
     {.fingerprint = death_knights_of_krynn.fingerprint,
      .points = wound_party_points<knights_cheats>},
     {.fingerprint = gateway_to_the_savage_frontier.fingerprint,
      .points = wound_party_points<gateway_cheats>},
     {.fingerprint = treasures_of_the_savage_frontier.fingerprint,
      .points = wound_party_points<treasures_cheats>},
     {.fingerprint = dark_queen::fingerprint,
      .points = dark_queen::wound_party_points}}};

constexpr seam_definition invulnerable_definition{
    .id = "cheat-invulnerable",
    .about = "the party takes no damage (debug cheat)",
    .fingerprints = cheat_binaries,
    .points = invulnerable_points<pool_of_radiance_cheats>,
    .programs = invulnerable_programs,
    .schema = seam_schema_version};

constexpr seam_definition kill_all_definition{
    .id = "cheat-kill-all",
    .about =
        "when you pull it, every enemy takes 120 damage at once (debug "
        "cheat)",
    .fingerprints = cheat_binaries,
    .points = kill_all_points<pool_of_radiance_cheats>,
    .programs = kill_all_programs,
    // Pulled, not left on (#161), and served where the person is rather
    // than at the end of the round (#163). The `about` says *when* as
    // well as that it is asked for, because both halves of the original
    // complaint were about when: "it should not decide every fight" and
    // "it should be immediate". "At once" is the claim the address-free
    // point makes and the end check is the fallback underneath it, which
    // is a sentence for the docs rather than for a listing row.
    .trigger = true,
    .schema = seam_schema_version};

constexpr seam_definition wound_party_definition{
    .id = "cheat-wound-party",
    .about =
        "when you pull it at camp, the whole party drops to one hit point "
        "(debug cheat)",
    .fingerprints = cheat_binaries,
    .points = wound_party_points<pool_of_radiance_cheats>,
    .programs = wound_party_programs,
    // Pulled, for the reason #161 made kill-all one: a wounding left
    // switched on would wound the party at every camp for ever, which is
    // a curse rather than a cheat. The `about` says *where* as well as
    // that it is asked for, because the guard is a place and a pull made
    // anywhere else waits until the party camps.
    .trigger = true,
    .schema = seam_schema_version};

}  // namespace

const seam_definition& cheat_invulnerable_seam() noexcept {
  return invulnerable_definition;
}

const seam_definition& cheat_kill_all_seam() noexcept {
  return kill_all_definition;
}

const seam_definition& cheat_wound_party_seam() noexcept {
  return wound_party_definition;
}

}  // namespace amberfolio::machine
