// SPDX-License-Identifier: AGPL-3.0-only
//
// The story-mode seam (seam_story_mode.cpp) on The Dark Queen of Krynn: the
// same thing for a player, in another program of the same shape.
//
// The points of a blow stand in one word of the data segment. The attack
// loop, `21E4:1417`, calls the roll and hands the word twice to the
// routine that writes the line and takes them off; the effect routine,
// `048F:2214`, puts into it what the saving throw leaves, and writes and
// takes off from there. The points are after the roll's call, once the
// stack is put right, and where the ways through the saving throw meet.

#include <array>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "seam_dark_queen.h"
#include "story_mode.h"

namespace amberfolio::machine::dark_queen {
namespace {

/// The points of the blow.
constexpr std::uint16_t data_points = 0xAE55;

/// In a record, whose orders the figure takes (story_mode.h).
constexpr std::uint16_t record_control = 0x9B;

/// Where the target is in the two frames, a far pointer.
constexpr std::uint16_t rolled_target = 0x0A;
constexpr std::uint16_t saved_target = 0x06;

template <std::uint16_t Target>
void temper_the_blow(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = dgroup(ctx);
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (cpu.read_word(ds, data_mode) != mode_combat) {
    return;
  }
  const cpu::registers& regs = cpu.regs();
  const far_pointer target =
      pointer_at(cpu, regs[cpu::sreg::ss],
                 static_cast<std::uint16_t>(regs[cpu::reg16::bp] + Target));
  if (!target.sound()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const bool spared = story_spares(
      cpu.read_word(target.segment, target.plus(record_side)) == side_party,
      cpu.read_byte(target.segment, target.plus(record_control)));
  cpu.write_word(ds, data_points,
                 story_damage(cpu.read_word(ds, data_points), spared));
}

}  // namespace

const std::array<seam_point, 2> story_mode_points{
    {{.module = combat,
      .offset = at(combat, 0x21E4, 0x16F6),
      .run = &temper_the_blow<rolled_target>},
     {.module = resident_image,
      .offset = at(0x048F, 0x226B),
      .run = &temper_the_blow<saved_target>}}};

}  // namespace amberfolio::machine::dark_queen
