// SPDX-License-Identifier: AGPL-3.0-only
//
// The quick-steps seam: walking does not wait for the footstep's click
// where the wait is only a wait.
//
// **What a player meets.** With it off, every turn and every step forward
// stops the program for a tenth of a second while the click plays: a turn
// waits *before* the view is redrawn, and a step forward waits twice, once
// before the redraw and once after it. At the 386 governor that is about
// six frames of the eleven between the key and the new view on a turn,
// and five or six more on each side of a step's redraw, the second of
// which keeps the next key waiting. With it on, the click still plays,
// and plays to its end, but a turn does not wait for it (answered in six
// frames) and neither does a step's second click, so the next key is
// taken a tenth of a second sooner.
//
// **A step's first wait stays.** It is what spaces a step's two clicks:
// the first, a tenth of a second of nothing, the redraw, the second.
// Skipped, the two run together, which a player heard as not the game's
// own sound (rejected on the first build).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// All of this is addresses and offsets (CONTRIBUTING.md). Nothing of the
// program is reproduced here.
//
// **One routine starts every sound.** The music and effects driver's
// dispatch entry, at image offset `0x8BBC`, takes one word, a request
// number, at `[BP+6]`, and the far return at `[BP+2]` (`push bp; mov
// bp,sp` and a `retf 2`). Five calls in the program pass it the word it
// keeps at DGROUP `0x2628`, the footstep, each pushed from that word just
// before the call. As the far returns they leave:
//
//   * overlay 14 (load-segment word `0x730`), `0x0B19` and `0x0B5E`: a turn
//     left and a turn right, before the view is redrawn;
//   * overlay 14, `0x0747`: a step's commit, before the redraw;
//   * overlay 3 (load-segment word `0x200`), `0x34D8`: the adventuring loop,
//     after the redraw, when the party's square changed;
//   * overlay 3, `0x2D91`: an event script's own click.
//
// **It ends with a bracket.** After it has started what was asked for, it
// tests the driver's busy word, DGROUP `0x5374`, and when that is set it
// spins in the driver's own calibrated wait for ten hundredths of a second
// on the DOS clock, then silences both voice banks and stops the driver.
// `bracket_offset` is that test, a `cmp word [0x5374],0` whose operand is
// at `+2`; `epilogue_offset` is the routine's `pop bp; retf 2`, where the
// test's own branch goes when the word is clear. The wait is what costs
// the frames: it is a spin on the clock, not on anything the effect does.
//
// **The effect ends by itself.** The driver's timer service plays the
// click from the voice bank on its own ticks and runs it out to silence
// with nobody waiting. So a click whose bracket is skipped sounds as long
// as it always did, unless the next one starts first: the next request
// loads its own effect into the bank, and a step taken the moment the last
// one's second click starts cuts that click short.
//
// **The timer stays hooked until the next sound.** The entry hooks the
// timer interrupt at its top (its own `0x5374` test there) and unhooks it
// in the bracket, so a skipped bracket leaves it hooked, and the next
// request would hook it again over its own hook. That the driver never
// does is the timer fix's (seam_timer_fix.cpp), a built-in fix and not a
// point of this seam, because it has to hold after this seam is turned
// off with the hook still in place.
//
//
// What the seam does
// ------------------
//
// At the bracket, when the request in the frame is the footstep's and the
// far return is one of the three call sites above that it skips (the two
// turns and the loop's), it moves IP to the epilogue: the dispatch returns
// as it does when nothing is playing. The step's commit, the event
// script's click and every other request (a door, a spell, the music) go
// through the bracket exactly as they always did. A call site's segment is
// its overlay's, read from the word the program's overlay manager keeps it
// in at the moment of the call. It checks that the
// instruction is the test (its operand word is the busy word's address),
// that DS is the program's data segment, and that BP is the routine's own
// frame, and declines otherwise.
//
// **What it costs.** The driver is left running between clicks, its timer
// hooked and fast, until the next request's bracket unhooks it. A run with
// it on differs from the run with it off from the first click: the timer
// service writes the sound chip on more ticks, the program reaches its
// next key sooner, and so everything that reads the clock afterwards reads
// another time. Before the first click, it touches nothing.
//
//
// On Pools of Darkness
// --------------------
//
// A turn makes no sound and a step makes one, a sample of a fifth of a
// second whose thud is over in its first twentieth. Nothing waits after it;
// the wait is at the *next* sound, whose routine spins on the resident
// driver (INT 66h, AX=0689h) until the last has ended, so a held key walks
// at the sample's length, twelve frames a step at the 386 governor. With
// the seam on, a step that finds the last step's sound still going has the
// driver stop it (AX=068Fh, through the routine's own INT 66h) and starts
// its own: five frames, and every step still heard. The step's own
// `Delay(50)` stays, and so does the wait of every other sound.
//
//
// What it is not yet (docs/seams.md §8.5)
// ---------------------------------------
//
// It removes waits, not the drawing. A step's new view still comes after
// its first click's wait, as the program has it; and of what is left
// between a key and a turned view, some four frames at the 386 governor
// are the program composing the view and copying it out.

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "seam_builtin.h"

namespace amberfolio::machine {
namespace {

/// The baseline edition, which the facts below are about unless they say
/// otherwise. Curse of the Azure Bonds and Secret of the Silver Blades have
/// no such wait (docs/seams.md §10).
constexpr const program_profile& profile = pool_of_radiance;
constexpr auto quick_steps_binaries =
    fingerprints_of(std::array{&pool_of_radiance, &pools_of_darkness});

/// The dispatch entry's busy-word test, and its `pop bp; retf 2`, both from
/// the image segment.
constexpr std::uint32_t bracket_offset = 0x8C36;
constexpr std::uint32_t epilogue_offset = 0x8C57;

/// The word the walk's clicks are requested with. The driver's busy word,
/// which the test's operand names, is the profile's.
constexpr std::uint16_t data_footstep = 0x2628;

/// The far return and the request, in the dispatch entry's frame.
constexpr std::uint16_t frame_return = 2;
constexpr std::uint16_t frame_request = 6;

/// A call site whose wait is skipped: the word its overlay's segment is
/// kept in, from the image segment, and the offset the call returns to.
struct call_site {
  std::uint32_t load_segment_at;
  std::uint16_t return_offset;
};

constexpr std::array<call_site, 3> skipped_sites{{
    {.load_segment_at = profile.adventure_overlay.load_segment_at,
     .return_offset = 0x0B19},  // turn left
    {.load_segment_at = profile.adventure_overlay.load_segment_at,
     .return_offset = 0x0B5E},  // turn right
    {.load_segment_at = profile.interpreter_overlay.load_segment_at,
     .return_offset = 0x34D8},  // after the step's redraw
}};

[[nodiscard]] bool is_a_skipped_site(cpu::processor& cpu,
                                     const seam_context& ctx,
                                     std::uint16_t segment,
                                     std::uint16_t offset) {
  const auto image = static_cast<std::uint16_t>(ctx.image_base() >> 4U);
  for (const call_site& site : skipped_sites) {
    if (offset != site.return_offset) {
      continue;
    }
    const std::uint16_t loaded =
        cpu.read_word(image, static_cast<std::uint16_t>(site.load_segment_at));
    if (loaded != 0 && loaded == segment) {
      return true;
    }
  }
  return false;
}

void skip_the_wait(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  const std::uint16_t cs = regs[cpu::sreg::cs];
  const std::uint16_t ip = regs.ip;
  const std::uint16_t ds = regs[cpu::sreg::ds];
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];

  // DS first: every read below goes through it.
  const auto dgroup = static_cast<std::uint16_t>((ctx.image_base() >> 4U) +
                                                 profile.dgroup_paragraphs);
  if (ds != dgroup ||
      cpu.read_word(cs, static_cast<std::uint16_t>(ip + 2)) !=
          profile.data_sound_busy ||
      bp != regs[cpu::reg16::sp]) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  const std::uint16_t request =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_request));
  if (request != cpu.read_word(ds, data_footstep)) {
    // Some other sound, which waits as it always did.
    return;
  }
  const std::uint16_t return_offset =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_return));
  const std::uint16_t return_segment =
      cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_return + 2));
  if (!is_a_skipped_site(cpu, ctx, return_segment, return_offset)) {
    // A step's first click, or a script's: the wait is what spaces them.
    return;
  }

  ctx.redirect(
      cs, static_cast<std::uint16_t>(ip + (epilogue_offset - bracket_offset)));
}

constexpr std::array<seam_point, 1> quick_steps_points{
    {{.module = resident_image,
      .offset = bracket_offset,
      .run = &skip_the_wait}}};

// ---- Pools of Darkness ----------------------------------------------------

/// The sample routine's wait, from the image segment: the jump back to the
/// top of its poll, reached only while a sound is going, and the
/// instruction after the loop.
constexpr std::uint32_t poll_again_offset = 0x6CBB;
constexpr std::uint32_t poll_over_offset = 0x6CBD;

/// The poll's own `INT 66h`, with a `pop bp; retf` after it.
constexpr std::uint32_t driver_call_offset = 0x6D8B;
constexpr std::uint16_t driver_stop = 0x068F;

/// The footstep's number, and where the adventure overlay's step asks for
/// it: the far return its call leaves.
constexpr std::uint16_t data_step_sound = 0x3DFE;
constexpr std::uint16_t step_return_offset = 0x00B0;

/// A step's sound, waiting for the last one's to end: have the driver stop
/// that one, and go on.
void stop_the_last_step(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  const std::uint16_t cs = regs[cpu::sreg::cs];
  const std::uint16_t ip = regs.ip;
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const auto image = static_cast<std::uint16_t>(ctx.image_base() >> 4U);
  const auto dgroup =
      static_cast<std::uint16_t>(image + pools_of_darkness.dgroup_paragraphs);
  const auto driver_call =
      static_cast<std::uint16_t>(ip + (driver_call_offset - poll_again_offset));
  constexpr std::uint16_t int_66h = 0x66CD;
  if (regs[cpu::sreg::ds] != dgroup ||
      cpu.read_word(cs, driver_call) != int_66h) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }

  // The routine's request, then its caller's frame: the program's one
  // door to every sample, whose own far return says who asked.
  if (cpu.read_word(ss, static_cast<std::uint16_t>(bp + frame_request)) !=
      cpu.read_word(dgroup, data_step_sound)) {
    return;
  }
  const std::uint16_t door = cpu.read_word(ss, bp);
  const std::uint16_t adventure = cpu.read_word(
      image, static_cast<std::uint16_t>(
                 pools_of_darkness.adventure_overlay.load_segment_at));
  if (adventure == 0 ||
      cpu.read_word(ss, static_cast<std::uint16_t>(door + frame_return)) !=
          step_return_offset ||
      cpu.read_word(ss, static_cast<std::uint16_t>(door + frame_return + 2)) !=
          adventure) {
    return;
  }

  // The poll routine's own frame, with the end of the loop to return to.
  std::uint16_t sp = regs[cpu::reg16::sp];
  for (const std::uint16_t word :
       {cs,
        static_cast<std::uint16_t>(ip + (poll_over_offset - poll_again_offset)),
        bp}) {
    sp = static_cast<std::uint16_t>(sp - 2);
    cpu.write_word(ss, sp, word);
  }
  regs[cpu::reg16::sp] = sp;
  regs[cpu::reg16::ax] = driver_stop;
  ctx.redirect(cs, driver_call);
}

constexpr std::array<seam_point, 1> pools_quick_steps_points{
    {{.module = resident_image,
      .offset = poll_again_offset,
      .run = &stop_the_last_step}}};

constexpr std::array<seam_program_points, 1> quick_steps_programs{
    {{.fingerprint = pools_of_darkness.fingerprint,
      .points = pools_quick_steps_points}}};

constexpr seam_definition quick_steps_definition{
    .id = "quick-steps",
    .about = "turn, and take the next step, without waiting for the click",
    .fingerprints = quick_steps_binaries,
    .points = quick_steps_points,
    .programs = quick_steps_programs,
    .schema = seam_schema_version};

}  // namespace

const seam_definition& quick_steps_seam() noexcept {
  return quick_steps_definition;
}

}  // namespace amberfolio::machine
