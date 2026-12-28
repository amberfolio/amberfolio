// SPDX-License-Identifier: AGPL-3.0-only
//
// The debug cheats (seam_cheats.cpp) on The Dark Queen of Krynn, whose
// records and fight are its own (dark_queen.h).
//
// **Hit points are taken off in one routine**, image `077E:17A0`, with the
// member's far pointer and the points, a word, as its arguments: blows and
// missiles, spells, and what a script does all come through it. For a
// member of the party's side the points become none, and the routine writes
// back the hit points it read.
//
// **The program has a win of its own**, behind a word on its command line:
// every combatant of the other side is made unable to act and dead, and
// its size on the field set to none, and the count of who stands, taken
// after every turn from those same bytes, ends the fight. The kill-all
// writes what that writes, and the count as well.

#include <array>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "seam_dark_queen.h"

namespace amberfolio::machine::dark_queen {
namespace {

/// The damage routine's arguments at its first instruction.
constexpr std::uint16_t argument_member = 4;
constexpr std::uint16_t argument_points = 8;

void spare_the_party(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const far_pointer member{.segment = stacked(cpu, argument_member + 2),
                           .offset = stacked(cpu, argument_member)};
  if (!in_dgroup(cpu, ctx) || !member.sound()) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (cpu.read_word(member.segment, member.plus(record_side)) != side_party) {
    return;
  }
  const cpu::registers& regs = cpu.regs();
  cpu.write_word(
      regs[cpu::sreg::ss],
      static_cast<std::uint16_t>(regs[cpu::reg16::sp] + argument_points), 0);
}

/// Whether the list of records is one that ends, every link of it a pointer
/// that can be followed. Read only.
[[nodiscard]] bool list_ends(cpu::processor& cpu, std::uint16_t ds) {
  far_pointer record = pointer_at(cpu, ds, data_party_head);
  if (record.null()) {
    return false;
  }
  for (unsigned walked = 0; walked <= longest_list; ++walked) {
    if (record.null()) {
      return true;
    }
    if (!record.sound()) {
      return false;
    }
    record = pointer_at(cpu, record.segment, record.plus(record_next));
  }
  return false;
}

[[nodiscard]] bool standing(cpu::processor& cpu, const far_pointer& record) {
  const std::uint16_t status =
      cpu.read_word(record.segment, record.plus(record_status));
  return status == status_okay || status == status_animated;
}

/// In a fight that still has somebody on either side, every combatant of the
/// other side falls. The point has no address (docs/seams.md §3a), so the
/// guard is the evidence: the mode, a list that ends, and both counts.
void fell_the_enemies(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = dgroup(ctx);
  if (!in_dgroup(cpu, ctx) || cpu.read_word(ds, data_mode) != mode_combat ||
      cpu.read_byte(ds, data_party_standing) == 0 ||
      cpu.read_byte(ds, data_enemies_standing) == 0 || !list_ends(cpu, ds)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t combatants = cpu.read_word(ds, data_combatants);
  for (std::uint16_t nth = 1; nth <= combatants && nth <= longest_list; ++nth) {
    const far_pointer record = pointer_at(
        cpu, ds,
        static_cast<std::uint16_t>(data_combatant_records + (nth * 4U)));
    if (!record.sound() ||
        cpu.read_word(record.segment, record.plus(record_side)) != side_enemy) {
      continue;
    }
    cpu.write_byte(record.segment, record.plus(record_able), 0);
    cpu.write_word(record.segment, record.plus(record_status), status_dead);
    cpu.write_byte(ds,
                   static_cast<std::uint16_t>(data_combatant_places +
                                              (nth * place_bytes) + place_size),
                   0);
  }
  cpu.write_byte(ds, data_enemies_standing, 0);
}

/// At camp, every member who can be hurt is left on one hit point.
void wound_the_party(machine& box, seam_context& ctx) {
  constexpr std::uint8_t wounded_to = 1;
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = dgroup(ctx);
  if (!in_dgroup(cpu, ctx) || cpu.read_word(ds, data_mode) != mode_camp ||
      !list_ends(cpu, ds)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  for (far_pointer record = pointer_at(cpu, ds, data_party_head);
       !record.null();
       record = pointer_at(cpu, record.segment, record.plus(record_next))) {
    if (standing(cpu, record) &&
        cpu.read_byte(record.segment, record.plus(record_hit_points)) >
            wounded_to) {
      cpu.write_byte(record.segment, record.plus(record_hit_points),
                     wounded_to);
    }
  }
}

}  // namespace

const std::array<seam_point, 1> invulnerable_points{
    {{.module = resident_image,
      .offset = at(0x077E, 0x17A0),
      .run = &spare_the_party}}};

const std::array<seam_point, 1> kill_all_points{
    {{.module = combat, .run = &fell_the_enemies, .at_every_step = true}}};

const std::array<seam_point, 1> wound_party_points{{{.module = resident_image,
                                                     .run = &wound_the_party,
                                                     .at_every_step = true}}};

}  // namespace amberfolio::machine::dark_queen
