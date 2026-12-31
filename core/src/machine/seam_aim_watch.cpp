// SPDX-License-Identifier: AGPL-3.0-only
//
// The aim-watch piece of `modern-controls` (seam_modern_controls.cpp): it
// notes where the combat aim bar's routine keeps its frame while the bar
// waits for a key, so the scene can say where the cursor is, who is under
// it and how far away (#523, machine/scene.h).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// All of it addresses and offsets. Not one byte of the program is
// reproduced here.
//
// **The aim command is overlay 13** (the module below; the overlay
// manager keeps its load segment in the word at image `0x690`, the word
// `bar-keys` names the aim bar's caller by). It aims two ways, each a
// routine of its own that waits for a key through the program's menu-bar
// routine, each with a `push bp; mov bp,sp` frame:
//
//   * **From target to target**, the routine at `0x2AA0`. Its caller
//     hands it the target's record as a far pointer at `[BP+0x0C]`, the
//     acting figure's at `[BP+0x10]`, the weapon's reach at `[BP+0x0A]`
//     and whether this is an attack at `[BP+8]` (a spell's aim passes 0,
//     and then no range is printed). It measures the range into the
//     byte at `[BP-0x30]` and prints it, then builds the word Target into
//     its bar string at `[BP-0x2A]` (a length byte, then the letters)
//     only where the target may be aimed at. All of that is decided at
//     `0x2BB6`, where the branches meet; from there the bar string is
//     rebuilt as the whole bar, and the call into the menu-bar routine
//     returns at `0x2C31`.
//   * **Manual**, the routine at `0x2DFA`, a cursor the arrows move. Its
//     column is the byte at `[BP-0x33]` and its row the byte at
//     `[BP-0x34]`. Each pass runs a line from the acting figure to the
//     cursor and sets the byte at `[BP-0x39]` where the line arrives,
//     printing the range only then and only for an attack (`[BP+0x10]`).
//     At `0x2F84`, where both branches meet, the range word at `[BP-0x38]`
//     is halved; from there the record the panel shows, the figure on the
//     cursor's square or a body lying there, is put in the far pointer at
//     `[BP+0x14]`, zero for none. The line's byte is then cleared wherever
//     Target is not to be offered, and the branches meet again at `0x310A`,
//     where the bar is built from it; the call into the menu-bar routine
//     returns at `0x3178`.
//
// The two returns are the ones `bar-keys` names those two bars' calls by,
// found there through the menu-bar routine's frame, which is their second
// route. The offsets, by two routes: overlay 13's disassembly (the frame
// built at each entry; the target pointer handed to the sheet drawer and
// compared with the acting figure's; the range byte printed and compared
// with the reach; the cursor's two bytes clamped to the grid's 50 by 25
// and compared with a body's column and row) and the module's own bytes at
// each point.
//
//
// What the seam does
// ------------------
//
// **Five points, in overlay 13**: the two meeting points just before each
// wait, which note the mode, the stack segment and BP, and the decisions
// the frame will not hold by the time anyone reads it (the bar string has
// been rebuilt by then, and the manual line's byte cleared); the halving in
// manual, which notes whether the line arrived; and each call's return,
// which notes the wait over.
//
// **Why the frame and not a copy.** While the bar waits, the routine's
// frame is the program's own record of the cursor, the panel's record and
// the range, and it stays put until the call returns. A seam that copied
// them would hold a second set to go stale; the scene reads the one the
// program keeps. What the seam keeps is what the machine has stopped
// holding where anyone can find it: where that frame is (BP has moved on
// by the time a host asks), and the two decisions above.
//
// **Observation, like `text-entry`'s.** Its words are dropped by
// `enable()`, `reset()` and `clear()`, so a machine reset mid-aim, or the
// seam switched off and on again, starts from "not aiming" rather than
// from a frame nobody saw the end of. A replay reaches the same points
// and notes them again.
//
// **Only between the meeting point and the return.** The bar is up for
// longer than that, but between the keys the routine is drawing, and the
// frame is being rewritten under a reader. The span noted is the one in
// which the program is waiting for the player, which is the one in which
// a host asks.
//
//
// The fidelity claim (docs/seams.md §8.5)
// ---------------------------------------
//
// The handlers read the routine's frame and write nothing of the
// machine's: every recording with `modern-controls` on verifies as it did.
//
//
// What it is not yet
// ------------------
//
// Nothing outstanding.

#include <array>
#include <cstdint>
#include <span>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/scene.h"
#include "amberfolio/machine/seam.h"
#include "seam_builtin.h"

namespace amberfolio::machine {
namespace {

/// One program's facts: in its aim overlay (the profile's), target to
/// target's meeting point and its wait's return; manual's halving, meeting
/// point and its wait's return. Then the frames, from BP: target to target's
/// attack flag and bar string; manual's attack flag and line byte, which is
/// in the frame itself, or in a byte of its caller's that the frame holds a
/// far pointer to (`manual_line_is_far`). A program whose bar is not built
/// in the frame has no bar string there (`target_bar` zero) and lists the
/// bar's words in a table of its data segment instead: `data_bar_words`, and
/// Target's number in it.
struct aim_watch_facts {
  const program_profile& profile;
  std::uint32_t target_decided;
  std::uint32_t target_returned;
  std::uint32_t manual_line_ends;
  std::uint32_t manual_decided;
  std::uint32_t manual_returned;
  int target_attack;
  int target_bar;
  int manual_attack;
  int manual_line;
  bool manual_line_is_far{};
  std::uint16_t data_bar_words{};
  std::uint8_t target_word{};

  /// A byte of the data segment without which manual does not offer Target,
  /// whatever the line's says; zero on a program that has none.
  std::uint16_t data_target_allowed{};
};

/// The table of a bar's words: twenty pairs, a word's number and its
/// letter, 0xFF for none.
constexpr std::uint16_t bar_word_count = 20;
constexpr std::uint16_t bar_word_stride = 2;

/// Pool of Radiance: overlay 13.
constexpr aim_watch_facts pool_of_radiance_aim_watch{
    .profile = pool_of_radiance,
    .target_decided = 0x2BB6,
    .target_returned = 0x2C31,
    .manual_line_ends = 0x2F84,
    .manual_decided = 0x310A,
    .manual_returned = 0x3178,
    .target_attack = 0x08,
    .target_bar = -0x2A,
    .manual_attack = 0x10,
    .manual_line = -0x39};

/// Curse of the Azure Bonds (#555): overlay 14. Target to target is the
/// routine at `0x3027`, manual the one at `0x3395`; both frames' arguments
/// sit two bytes further up than Pool of Radiance's, and the locals are
/// where Pool of Radiance keeps them.
constexpr aim_watch_facts curse_aim_watch{.profile = curse_of_the_azure_bonds,
                                          .target_decided = 0x314C,
                                          .target_returned = 0x31CC,
                                          .manual_line_ends = 0x3522,
                                          .manual_decided = 0x36B3,
                                          .manual_returned = 0x3721,
                                          .target_attack = 0x0A,
                                          .target_bar = -0x2A,
                                          .manual_attack = 0x12,
                                          .manual_line = -0x39};

/// Secret of the Silver Blades (#609): overlay 16, and both routines
/// rewritten.
///
///   * **From target to target**, the routine at `0x2C85`. It is handed the
///     acting figure's record at `[BP+0x18]`, the target's at `[BP+0x14]`
///     (zero for none: the target is then only the square at `[BP+8]` and
///     `[BP+6]`), the weapon's reach at `[BP+0x12]` and whether this is an
///     attack at `[BP+0x10]`. The range is the line routine's from the
///     acting figure to that square, a word at `[BP-0x31]`, halved and then
///     printed for an attack. The word Target is built into the bar string
///     at `[BP-0x2A]` as on the first two programs; the branches meet at
///     `0x2DE8`, and the call into the menu-bar routine returns at
///     `0x2E70`.
///   * **Manual**, the routine at `0x302D`. The cursor is two bytes of the
///     data segment (`scene.cpp`). The line's byte is its caller's: the
///     frame holds a far pointer to it at `[BP+0x12]`. The routine sets it
///     where the line arrives and prints the range for an attack
///     (`[BP+0x1A]`); at `0x31CB`, where both branches meet, the range word
///     at `[BP-0x38]` is halved, and from there the record the panel shows
///     is put in the far pointer at `[BP+0x1E]`. The byte is cleared
///     wherever Target is not to be offered, the branches meet again at
///     `0x337C`, and the call into the menu-bar routine returns at
///     `0x33DA`.
///
/// By two routes: the two routines read beside Curse of the Azure Bonds'
/// (the same order of steps, with the frames above), and a driven fight
/// with the scene read beside each still (`docs/hosts.md` §13).
constexpr aim_watch_facts secret_aim_watch{
    .profile = secret_of_the_silver_blades,
    .target_decided = 0x2DE8,
    .target_returned = 0x2E70,
    .manual_line_ends = 0x31CB,
    .manual_decided = 0x337C,
    .manual_returned = 0x33DA,
    .target_attack = 0x10,
    .target_bar = -0x2A,
    .manual_attack = 0x1A,
    .manual_line = 0x12,
    .manual_line_is_far = true};

/// Pools of Darkness: overlay 19, Secret of the Silver Blades' two routines
/// with their locals moved and a new way to a bar.
///
///   * **From target to target**, the routine at `0x2ABB`, with that
///     program's arguments where it has them. The range is the word at
///     `[BP-9]`, halved before the reach is tested. The bar's words are the
///     table at DGROUP `0xAB0E`, and Target is word 3 of its bar: it is in
///     the table only where the target may be aimed at. The branches meet at
///     `0x2C5B` and the bar call returns at `0x2C99`.
///   * **Manual**, the routine at `0x2DE8`: the cursor two bytes of the data
///     segment (`scene.cpp`), the line's byte its caller's through the far
///     pointer at `[BP+0x12]`, the range word at `[BP-0x10]`, halved from
///     `0x2F6F` where both branches meet, the record at `[BP+0x1E]`. The
///     branches meet again at `0x311A`, before the table is filled from the
///     line's byte, and the bar call returns at `0x3169`.
constexpr aim_watch_facts pools_aim_watch{.profile = pools_of_darkness,
                                          .target_decided = 0x2C5B,
                                          .target_returned = 0x2C99,
                                          .manual_line_ends = 0x2F6F,
                                          .manual_decided = 0x311A,
                                          .manual_returned = 0x3169,
                                          .target_attack = 0x10,
                                          .target_bar = 0,
                                          .manual_attack = 0x1A,
                                          .manual_line = 0x12,
                                          .manual_line_is_far = true,
                                          .data_bar_words = 0xAB0E,
                                          .target_word = 3};

/// Champions of Krynn: overlay 14, Secret of the Silver Blades' two routines
/// with their frames, from target to target at `0x3026` and manual at
/// `0x33CE`. The cursor is two bytes of the data segment (`scene.cpp`).
constexpr aim_watch_facts champions_aim_watch{.profile = champions_of_krynn,
                                              .target_decided = 0x3185,
                                              .target_returned = 0x320D,
                                              .manual_line_ends = 0x356A,
                                              .manual_decided = 0x370F,
                                              .manual_returned = 0x376D,
                                              .target_attack = 0x10,
                                              .target_bar = -0x2A,
                                              .manual_attack = 0x1A,
                                              .manual_line = 0x12,
                                              .manual_line_is_far = true};

/// Death Knights of Krynn: overlay 19, Pools of Darkness' two routines with
/// the same frames, target to target at `0x2BEE` and manual at `0x2F3D`.
constexpr aim_watch_facts knights_aim_watch{.profile = death_knights_of_krynn,
                                            .target_decided = 0x2D80,
                                            .target_returned = 0x2DBE,
                                            .manual_line_ends = 0x30D5,
                                            .manual_decided = 0x3283,
                                            .manual_returned = 0x32D2,
                                            .target_attack = 0x10,
                                            .target_bar = 0,
                                            .manual_attack = 0x1A,
                                            .manual_line = 0x12,
                                            .manual_line_is_far = true,
                                            .data_bar_words = 0xC120,
                                            .target_word = 3};

/// Gateway to the Savage Frontier: overlay 16, Curse of the Azure Bonds' two
/// routines with their arguments two bytes further up again and their locals
/// a byte or two further down, target to target at `0x3366` and manual at
/// `0x36E6`. Two things are this program's own. While manual's bar is up the
/// cursor is two bytes of the data segment, which a mouse moves
/// (`scene.cpp`); and Target is in the bar only while the byte at DGROUP
/// `0x8256` is set as well as the line's. A click on the map takes manual
/// round its loop without a bar, so it is decided past that branch.
constexpr aim_watch_facts gateway_aim_watch{
    .profile = gateway_to_the_savage_frontier,
    .target_decided = 0x3493,
    .target_returned = 0x3518,
    .manual_line_ends = 0x3880,
    .manual_decided = 0x3A72,
    .manual_returned = 0x3AAB,
    .target_attack = 0x0A,
    .target_bar = -0x2A,
    .manual_attack = 0x12,
    .manual_line = -0x3B,
    .data_target_allowed = 0x8256};

constexpr aim_watch_facts treasures_aim_watch{
    .profile = treasures_of_the_savage_frontier,
    .target_decided = 0x2EAE,
    .target_returned = 0x2EEC,
    .manual_line_ends = 0x31D2,
    .manual_decided = 0x337D,
    .manual_returned = 0x33CC,
    .target_attack = 0x10,
    .target_bar = 0,
    .manual_attack = 0x1A,
    .manual_line = 0x12,
    .manual_line_is_far = true,
    .data_bar_words = 0xA1F8,
    .target_word = 3};

struct frame {
  std::uint16_t segment;
  std::uint16_t bp;
};

[[nodiscard]] frame frame_now(machine& box) noexcept {
  const cpu::registers& r = box.processor().regs();
  return {.segment = r[cpu::sreg::ss], .bp = r[cpu::reg16::bp]};
}

[[nodiscard]] std::uint8_t byte_at(machine& box, frame at, int offset) {
  return box.processor().read_byte(at.segment,
                                   static_cast<std::uint16_t>(at.bp + offset));
}

[[nodiscard]] std::uint16_t word_at(machine& box, frame at, int offset) {
  return box.processor().read_word(at.segment,
                                   static_cast<std::uint16_t>(at.bp + offset));
}

/// Manual's line byte: in the frame, or where the frame's far pointer says.
template <const aim_watch_facts& F>
[[nodiscard]] std::uint8_t manual_line_byte(machine& box, frame at) {
  if (!F.manual_line_is_far) {
    return byte_at(box, at, F.manual_line);
  }
  return box.processor().read_byte(word_at(box, at, F.manual_line + 2),
                                   word_at(box, at, F.manual_line));
}

/// Whether the bar about to go up from target to target has Target in it.
template <const aim_watch_facts& F>
[[nodiscard]] bool target_in_bar(machine& box, frame at) {
  if (F.data_bar_words == 0) {
    return byte_at(box, at, F.target_bar) != 0;
  }
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  for (std::uint16_t i = 0; i < bar_word_count; ++i) {
    if (cpu.read_byte(ds, static_cast<std::uint16_t>(F.data_bar_words +
                                                     (i * bar_word_stride))) ==
        F.target_word) {
      return true;
    }
  }
  return false;
}

void note(seam_context& ctx, scene_aim_mode mode, frame at,
          std::uint16_t flags) {
  ctx.set_scratch(aim_segment_scratch, at.segment);
  ctx.set_scratch(aim_frame_scratch, at.bp);
  ctx.set_scratch(aim_flags_scratch, flags);
  ctx.set_scratch(aim_mode_scratch, static_cast<std::uint16_t>(mode));
}

template <const aim_watch_facts& F>
void target_bar_up(machine& box, seam_context& ctx) {
  const frame at = frame_now(box);
  std::uint16_t flags = 0;
  if (target_in_bar<F>(box, at)) {
    flags |= aim_offered;
  }
  if (byte_at(box, at, F.target_attack) != 0) {
    flags |= aim_range_shown;
  }
  note(ctx, scene_aim_mode::target, at, flags);
}

template <const aim_watch_facts& F>
void manual_line_noted(machine& box, seam_context& ctx) {
  const frame at = frame_now(box);
  const bool shown = manual_line_byte<F>(box, at) != 0 &&
                     byte_at(box, at, F.manual_attack) != 0;
  ctx.set_scratch(aim_flags_scratch, shown ? aim_range_shown : 0);
}

template <const aim_watch_facts& F>
void manual_bar_up(machine& box, seam_context& ctx) {
  const frame at = frame_now(box);
  auto flags = static_cast<std::uint16_t>(ctx.scratch(aim_flags_scratch) &
                                          aim_range_shown);
  cpu::processor& cpu = box.processor();
  if (manual_line_byte<F>(box, at) != 0 &&
      (F.data_target_allowed == 0 ||
       cpu.read_byte(cpu.regs()[cpu::sreg::ds], F.data_target_allowed) != 0)) {
    flags |= aim_offered;
  }
  note(ctx, scene_aim_mode::manual, at, flags);
}

void bar_down(machine& /*box*/, seam_context& ctx) {
  ctx.set_scratch(aim_mode_scratch,
                  static_cast<std::uint16_t>(scene_aim_mode::none));
}

template <const aim_watch_facts& F>
constexpr std::array<seam_point, 5> aim_watch_points_of() {
  return {{
      {.module = F.profile.aim_overlay,
       .offset = F.target_decided,
       .run = &target_bar_up<F>},
      {.module = F.profile.aim_overlay,
       .offset = F.target_returned,
       .run = &bar_down},
      {.module = F.profile.aim_overlay,
       .offset = F.manual_line_ends,
       .run = &manual_line_noted<F>},
      {.module = F.profile.aim_overlay,
       .offset = F.manual_decided,
       .run = &manual_bar_up<F>},
      {.module = F.profile.aim_overlay,
       .offset = F.manual_returned,
       .run = &bar_down},
  }};
}

constexpr std::array<seam_point, 5> aim_watch_point_table =
    aim_watch_points_of<pool_of_radiance_aim_watch>();
static_assert(aim_watch_point_table.size() == aim_watch_point_count);

constexpr std::array<seam_point, 5> curse_aim_watch_point_table =
    aim_watch_points_of<curse_aim_watch>();

constexpr std::array<seam_point, 5> secret_aim_watch_point_table =
    aim_watch_points_of<secret_aim_watch>();

constexpr std::array<seam_point, 5> pools_aim_watch_point_table =
    aim_watch_points_of<pools_aim_watch>();

constexpr std::array<seam_point, 5> champions_aim_watch_point_table =
    aim_watch_points_of<champions_aim_watch>();

constexpr std::array<seam_point, 5> knights_aim_watch_point_table =
    aim_watch_points_of<knights_aim_watch>();

constexpr std::array<seam_point, 5> gateway_aim_watch_point_table =
    aim_watch_points_of<gateway_aim_watch>();

constexpr std::array<seam_point, 5> treasures_aim_watch_point_table =
    aim_watch_points_of<treasures_aim_watch>();

}  // namespace

std::span<const seam_point> aim_watch_points() noexcept {
  return aim_watch_point_table;
}

std::span<const seam_point> curse_aim_watch_points() noexcept {
  return curse_aim_watch_point_table;
}

std::span<const seam_point> secret_aim_watch_points() noexcept {
  return secret_aim_watch_point_table;
}

std::span<const seam_point> pools_aim_watch_points() noexcept {
  return pools_aim_watch_point_table;
}

std::span<const seam_point> champions_aim_watch_points() noexcept {
  return champions_aim_watch_point_table;
}

std::span<const seam_point> knights_aim_watch_points() noexcept {
  return knights_aim_watch_point_table;
}

std::span<const seam_point> gateway_aim_watch_points() noexcept {
  return gateway_aim_watch_point_table;
}

std::span<const seam_point> treasures_aim_watch_points() noexcept {
  return treasures_aim_watch_point_table;
}

bool aim_watch_now(const machine& box, scene_aim_frame& out) noexcept {
  if (!modern_controls_on(box)) {
    return false;
  }
  const seam_engine& seams = box.seams();
  const std::uint16_t mode =
      seams.scratch(modern_controls_id, aim_mode_scratch);
  const std::uint16_t flags =
      seams.scratch(modern_controls_id, aim_flags_scratch);
  out = {};
  if (mode == static_cast<std::uint16_t>(scene_aim_mode::target) ||
      mode == static_cast<std::uint16_t>(scene_aim_mode::manual)) {
    out.mode = static_cast<scene_aim_mode>(mode);
    out.stack_segment = seams.scratch(modern_controls_id, aim_segment_scratch);
    out.frame = seams.scratch(modern_controls_id, aim_frame_scratch);
    out.offered = (flags & aim_offered) != 0;
    out.range_shown = (flags & aim_range_shown) != 0;
  }
  return true;
}

}  // namespace amberfolio::machine
