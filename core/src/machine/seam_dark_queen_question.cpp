// SPDX-License-Identifier: AGPL-3.0-only
//
// The code-wheel seam (seam_code_wheel.cpp) on The Dark Queen of Krynn,
// which asks for a word out of its journal every time a party sets out.
//
// The question is the start section's `26F8:008B`, called once, from the
// main loop at `1FE9:0291`. It reads one line, compares it with the word,
// sets four bytes of the data segment and answers 1 in AL, **whatever was
// typed**: the copy both stores sell takes any answer. So there is nothing
// to learn from the comparison, and the seam's "once" is once asked: when
// the routine has come back, the question has been answered, and from then
// on the call is stepped over with what it would have left.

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

/// The call and what it returns to.
constexpr std::uint16_t main_loop_paragraph = 0x1FE9;
constexpr std::uint16_t question_call = 0x0291;
constexpr std::uint16_t question_return = 0x0296;
constexpr std::uint8_t far_call = 0x9A;

/// The bytes the routine leaves set, which the main loop looks at next.
constexpr std::uint16_t data_answered = 0xBEC0;
constexpr std::uint16_t answered_bytes = 4;

void note_it_was_asked(machine& box, seam_context& ctx) {
  if (box.seams().code_wheel_answered()) {
    return;
  }
  box.seams().set_code_wheel_answered(true);
  static_cast<void>(ctx.call_host(seam_host_service::code_wheel_answered, 0));
}

void step_over_it(machine& box, seam_context& ctx) {
  if (!box.seams().code_wheel_answered()) {
    return;
  }
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  const std::uint16_t cs = regs[cpu::sreg::cs];
  if (!in_dgroup(cpu, ctx) || cpu.read_byte(cs, regs.ip) != far_call) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  for (std::uint16_t i = 0; i < answered_bytes; ++i) {
    cpu.write_byte(dgroup(ctx), static_cast<std::uint16_t>(data_answered + i),
                   1);
  }
  regs.set(cpu::reg8::al, 1);
  ctx.redirect(cs, static_cast<std::uint16_t>(
                       regs.ip + (question_return - question_call)));
}

}  // namespace

const std::array<seam_point, 2> code_wheel_points{
    {{.module = interpreter,
      .offset = at(interpreter, main_loop_paragraph, question_call),
      .run = &step_over_it},
     {.module = interpreter,
      .offset = at(interpreter, main_loop_paragraph, question_return),
      .run = &note_it_was_asked}}};

}  // namespace amberfolio::machine::dark_queen
