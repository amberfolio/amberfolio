// SPDX-License-Identifier: AGPL-3.0-only
//
// The message-pause seam (seam_message_pause.cpp) on The Dark Queen of
// Krynn: the same thing for a player, over another program's waits.
//
//
// What the program does, stated as facts
// --------------------------------------
//
// **Every wait is one routine**, image `0DF9:052A`, given its length in
// milliseconds, a word, on a timer of the program's own and true to it.
// Its loop comes round to `loop_top` until the time is up, and leaves for
// `loop_end`.
//
// **Two routines are a message's pause.** `0A62:0960` takes its length out
// of a table by the game speed (a second at the shipped speed), and is what
// a line on the bottom row and a line in the message box wait through.
// `0A62:0949` is the game speed times a hundred, and is what a fight's
// lines wait through. Four calls of that one are not a message's: a frame of
// a script's picture, the end of a shot across the field, and the two beats
// of a figure falling, whose line is waited on after them.
//
// **A script waits by itself**, 600 milliseconds (`2033:0A2E`), after a line
// and between the steps of a scene alike.
//
// **A script prints into the text box** with one of two commands: under
// what is there, or on a box wiped first (`25A4:1D58`). Three more wipe it:
// the scripts' list of choices, and the two that draw the adventuring
// screen again. A line with none of the program's waits between it and one
// of those is gone as soon as it is typed; the scripts hold some hundreds.
//
//
// What the seam does
// ------------------
//
// It raises a message's pause, and the wait after a line a script printed,
// to the setting, by the word on the stack that says how long; and at
// `loop_top`, when it is one of those that is waiting and a key is, it takes
// the key and leaves. A wait already as long as the setting is left alone,
// but a key ends it too.
//
// Before a wipe with an unread line in the box it waits the setting, by
// calling the program's own wait fifty milliseconds at a time, so that a
// key can be looked for between two of them. A line is unread from when it
// is printed until the program waits a message's pause or for a player: a
// key read, or a bar. A line with no letter in it says nothing to read: one
// script counts by the ten to over fourteen thousand, a wipe between every
// two figures.

#include <array>
#include <cstdint>
#include <span>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "dark_queen.h"
#include "seam_builtin.h"
#include "seam_dark_queen.h"

namespace amberfolio::machine::dark_queen {
namespace {

/// The wait, and its loop's two ends.
constexpr std::uint16_t wait_paragraph = 0x0DF9;
constexpr std::uint16_t wait_entry = 0x052A;
constexpr std::uint16_t loop_top = 0x05C0;
constexpr std::uint16_t loop_end = 0x05D1;

/// The two pauses' calls of it, each five bytes long.
constexpr std::uint16_t pause_paragraph = 0x0A62;
constexpr std::uint16_t speed_pause_call = 0x0972;
constexpr std::uint16_t fight_pause_call = 0x0959;
constexpr std::uint16_t far_call_bytes = 5;

/// The script's own.
constexpr std::uint16_t script_paragraph = 0x2033;
constexpr std::uint16_t script_wait_call = 0x0A2E;

/// Where the fight's pause returns to when it is not a message's.
struct place {
  std::uint16_t paragraph;
  std::uint16_t offset;
};
constexpr std::array<place, 4> not_a_message{{
    {.paragraph = 0x2033, .offset = 0x0B37},  // a picture's next frame
    {.paragraph = 0x20CB, .offset = 0x08DD},  // a shot that has landed
    {.paragraph = 0x2740, .offset = 0x0D71},  // a figure falling
    {.paragraph = 0x2740, .offset = 0x1041},
}};

/// The print command, once the line is in the box; the line.
constexpr std::uint16_t command_paragraph = 0x25A4;
constexpr std::uint16_t line_printed = 0x1D84;
constexpr std::uint16_t data_line = 0xB487;
constexpr std::uint16_t longest_line = 0x100;

/// What wipes the box: the print command's own, the list of choices, and
/// the two that draw the screen again.
constexpr std::uint16_t wipe_by_print = 0x1D58;
constexpr std::uint16_t wipe_by_list = 0x1E91;
constexpr std::uint16_t wipe_by_redraw = 0x1402;
constexpr std::uint16_t wipe_by_frame = 0x0A8D;

/// What waits for a player: a key read, a bar, a question, a button.
constexpr std::uint32_t key_read = at(0x151E, 0x00E7);
constexpr std::uint32_t bar_wait = at(0x0BDB, 0x1008);
constexpr std::uint32_t button_wait = at(0x0BDB, 0x0511);

/// The seam's own words. The last two are `message_hold_scratch`'s.
constexpr unsigned word_unread = 0;
constexpr unsigned word_script_wait = 1;  // the script's wait is a line's
constexpr unsigned word_waiting = 2;      // before a wipe, now
constexpr unsigned word_remaining = 3;    // of that wait, milliseconds

constexpr std::uint16_t slice = 50;

[[nodiscard]] bool key_waiting(cpu::processor& cpu) {
  return cpu.read_word(bda::segment, bda::keyboard_buffer_head) !=
         cpu.read_word(bda::segment, bda::keyboard_buffer_tail);
}

void take_key(cpu::processor& cpu) {
  auto next = static_cast<std::uint16_t>(
      cpu.read_word(bda::segment, bda::keyboard_buffer_head) + 2U);
  if (next >= bda::keyboard_buffer_end) {
    next = bda::keyboard_buffer;
  }
  cpu.write_word(bda::segment, bda::keyboard_buffer_head, next);
}

[[nodiscard]] bool is_at(const seam_context& ctx, std::uint16_t segment,
                         std::uint16_t offset, const place& where) {
  return (std::uint32_t{segment} << 4U) + offset ==
         (std::uint32_t{live(ctx, where.paragraph)} << 4U) + where.offset;
}

/// Whether the fight's pause, called from `segment`:`offset`, is a line's.
[[nodiscard]] bool is_a_message(const seam_context& ctx, std::uint16_t segment,
                                std::uint16_t offset) {
  for (const place& where : not_a_message) {
    if (is_at(ctx, segment, offset, where)) {
      return false;
    }
  }
  return true;
}

/// Raise the milliseconds on top of the stack to the setting.
void raise(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t wanted = ctx.setting();
  const std::uint16_t own = stacked(cpu, 0);
  if (own < wanted) {
    const cpu::registers& regs = cpu.regs();
    cpu.write_word(regs[cpu::sreg::ss], regs[cpu::reg16::sp], wanted);
  }
  note_message_hold(box, ctx, own < wanted ? wanted : own);
}

void lengthen_the_speed_pause(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  ctx.set_scratch(word_unread, 0);
  raise(box, ctx);
}

void lengthen_the_fight_pause(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (!is_a_message(ctx, stacked(cpu, 4), stacked(cpu, 2))) {
    return;
  }
  ctx.set_scratch(word_unread, 0);
  raise(box, ctx);
}

/// The script's wait: a line's when one is unread, and otherwise a step of a
/// scene, which keeps its length.
void lengthen_the_script_wait(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  ctx.set_scratch(word_script_wait, ctx.scratch(word_unread));
  if (ctx.scratch(word_unread) == 0) {
    return;
  }
  ctx.set_scratch(word_unread, 0);
  raise(box, ctx);
}

/// A turn of the wait's loop: over, if it is a message that is waited on
/// and a key has come.
void end_on_a_key(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!key_waiting(cpu)) {
    return;
  }
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const std::uint16_t bp = regs[cpu::reg16::bp];
  const auto framed = [&cpu, ss, bp](std::uint16_t by) {
    return cpu.read_word(ss, static_cast<std::uint16_t>(bp + by));
  };
  const std::uint16_t offset = framed(2);
  const std::uint16_t segment = framed(4);
  const bool speed = is_at(ctx, segment, offset,
                           {.paragraph = pause_paragraph,
                            .offset = speed_pause_call + far_call_bytes});
  // The fight's pause has no frame: its own return is above the word it
  // pushed.
  const bool fight = is_at(ctx, segment, offset,
                           {.paragraph = pause_paragraph,
                            .offset = fight_pause_call + far_call_bytes}) &&
                     is_a_message(ctx, framed(10), framed(8));
  const bool script = is_at(ctx, segment, offset,
                            {.paragraph = script_paragraph,
                             .offset = script_wait_call + far_call_bytes}) &&
                      ctx.scratch(word_script_wait) != 0;
  if (!speed && !fight && !script) {
    return;
  }
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  take_key(cpu);
  message_hold_ends(ctx);
  ctx.redirect(regs[cpu::sreg::cs],
               static_cast<std::uint16_t>(regs.ip + (loop_end - loop_top)));
}

[[nodiscard]] constexpr bool is_letter(std::uint8_t character) {
  const auto capital = static_cast<std::uint8_t>(character & 0xDFU);
  return capital >= 'A' && capital <= 'Z';
}

void note_a_printed_line(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  for (std::uint16_t i = 0; i < longest_line; ++i) {
    const std::uint8_t character =
        cpu.read_byte(dgroup(ctx), static_cast<std::uint16_t>(data_line + i));
    if (character == 0) {
      return;
    }
    if (is_letter(character)) {
      ctx.set_scratch(word_unread, 1);
      return;
    }
  }
}

void note_the_player(machine& /*box*/, seam_context& ctx) {
  ctx.set_scratch(word_unread, 0);
}

/// At what is about to wipe the box: the setting first, a slice an arrival.
void wait_before_the_wipe(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  std::uint16_t remaining = ctx.scratch(word_remaining);
  if (ctx.scratch(word_waiting) == 0) {
    if (ctx.scratch(word_unread) == 0) {
      return;
    }
    ctx.set_scratch(word_unread, 0);
    remaining = ctx.setting();
    note_message_hold(box, ctx, remaining);
  } else if (key_waiting(cpu)) {
    take_key(cpu);
    message_hold_ends(ctx);
    remaining = 0;
  }
  const std::uint16_t part = remaining < slice ? remaining : slice;
  const std::array<std::uint16_t, 1> milliseconds{part};
  const bool waiting = part != 0 && ctx.call_program(live(ctx, wait_paragraph),
                                                     wait_entry, milliseconds);
  ctx.set_scratch(word_waiting, waiting ? 1 : 0);
  ctx.set_scratch(word_remaining, static_cast<std::uint16_t>(remaining - part));
}

[[nodiscard]] constexpr seam_point in_image(std::uint16_t paragraph,
                                            std::uint16_t offset,
                                            seam_handler run) noexcept {
  return {
      .module = resident_image, .offset = at(paragraph, offset), .run = run};
}

[[nodiscard]] constexpr seam_point in_section(const seam_module& module,
                                              std::uint16_t paragraph,
                                              std::uint16_t offset,
                                              seam_handler run) noexcept {
  return {
      .module = module, .offset = at(module, paragraph, offset), .run = run};
}

}  // namespace

const std::array<seam_point, message_pause_point_count> message_pause_points{{
    in_image(pause_paragraph, speed_pause_call, &lengthen_the_speed_pause),
    in_image(pause_paragraph, fight_pause_call, &lengthen_the_fight_pause),
    in_image(wait_paragraph, loop_top, &end_on_a_key),
    {.module = resident_image, .offset = key_read, .run = &note_the_player},
    {.module = resident_image, .offset = bar_wait, .run = &note_the_player},
    {.module = resident_image, .offset = button_wait, .run = &note_the_player},
    in_section(interpreter, script_paragraph, script_wait_call,
               &lengthen_the_script_wait),
    in_section(adventure, command_paragraph, line_printed,
               &note_a_printed_line),
    in_section(adventure, command_paragraph, wipe_by_print,
               &wait_before_the_wipe),
    in_section(adventure, command_paragraph, wipe_by_list,
               &wait_before_the_wipe),
    in_section(interpreter, script_paragraph, wipe_by_redraw,
               &wait_before_the_wipe),
    in_section(interpreter, script_paragraph, wipe_by_frame,
               &wait_before_the_wipe),
}};

}  // namespace amberfolio::machine::dark_queen
