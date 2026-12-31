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
//
// The main loop is back from the party menu at `1FE9:026C`, before its
// question out of the journal and before it draws the screen it plays on.
// The state block keeps the script the party is in, zero until its story
// begins. Camp's Alter bar is a call at `25A4:1D14`, in a loop that does
// nothing at a word's number over the last one's.
//
// A bar of words is `0BDB:1E29`, handed a prompt and the words, whose
// numbers it takes from a table; `Return` takes no word there and comes back
// as a key. Its buffer and its table are as seam_dark_queen_journal.cpp's
// header has them.
//
// What the seam does is what it does on the others, in the same words. A
// question's first word is its answer to `Return`, which the modern controls
// light, so it is `No` when a party sets out.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "dark_queen_menus.h"
#include "seam_dark_queen.h"
#include "story_mode.h"
#include "story_question.h"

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
  if (cpu.read_word(ds, data_mode) != mode_combat || !box.story().on()) {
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

// ---- The choice -----------------------------------------------------------

namespace asks = story_question;

/// The seam's own word: how much of the page is drawn.
constexpr unsigned page_drawn = 0;

/// In the state block: the script the party is in.
constexpr std::uint16_t state_script = 0x16;

/// The Alter bar's words, a far pointer, and the number `Mode` has among
/// them, one more than `Exit`'s.
constexpr std::uint16_t data_alter_words = 0x3F49;
constexpr std::uint8_t word_mode = 6;
constexpr std::string_view exit_word = "Exit";

/// The words of a bar that is being made: a string.
constexpr std::uint16_t data_bar_text = 0xA763;
constexpr unsigned longest_bar = 40;

constexpr std::uint16_t ask_words = 0x1E29;
/// What a call of it is handed, which the caller takes off again.
constexpr std::uint16_t ask_arguments = 12;

/// Call the bar routine with `prompt` and `words`, to come back to the
/// instruction the machine is at.
void ask(machine& box, seam_context& ctx, std::string_view prompt,
         std::string_view words) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = dgroup(ctx);
  asks::stack onto(cpu);
  const auto base = static_cast<std::uint16_t>(onto.top() - asks::room);
  const auto at_room = [base](std::uint16_t by) {
    return static_cast<std::uint16_t>(base + by);
  };
  cpu.write_word(onto.segment(), at_room(asks::at_mark), asks::mark);
  onto.write_ended(at_room(asks::at_bar), words);
  onto.write_ended(at_room(asks::at_prompt), prompt);
  // Two words, whose letters the routine finds.
  for (unsigned i = 0; i < word_pairs; ++i) {
    const auto pair = static_cast<std::uint16_t>(data_words + (2U * i));
    cpu.write_byte(ds, pair, i < 2 ? static_cast<std::uint8_t>(i) : no_word);
    cpu.write_byte(ds, static_cast<std::uint16_t>(pair + 1U), no_word);
  }
  onto.set_top(base);
  onto.push(0);  // no picture to move
  onto.push(1);
  onto.push(onto.segment());
  onto.push(at_room(asks::at_bar));
  onto.push(onto.segment());
  onto.push(at_room(asks::at_prompt));
  onto.push(cpu.regs()[cpu::sreg::cs]);
  onto.push(cpu.regs().ip);
  ctx.hold_for_points(true);
  ctx.redirect(live(ctx, bars_paragraph), ask_words);
}

/// The number of the word that was chosen, if the instruction the machine is
/// at is where a question has just come back to, and the stack as it was:
/// `Return` is the first's, and no other key is any.
constexpr std::uint8_t no_answer = 0xFE;
[[nodiscard]] std::optional<std::uint8_t> take_the_answer(machine& box,
                                                          seam_context& ctx,
                                                          std::uint8_t escape) {
  cpu::processor& cpu = box.processor();
  asks::stack onto(cpu);
  const auto base = static_cast<std::uint16_t>(onto.top() + ask_arguments);
  if (!onto.marked(base)) {
    return std::nullopt;
  }
  cpu.write_word(onto.segment(), base, 0);
  onto.set_top(static_cast<std::uint16_t>(base + asks::room));
  const std::uint8_t al = cpu.regs().get(cpu::reg8::al);
  if (cpu.read_byte(dgroup(ctx), data_answer_is_a_key) == 0) {
    return al;
  }
  cpu.write_byte(dgroup(ctx), data_answer_is_a_key, 0);
  if (al == key_return) {
    return std::uint8_t{0};
  }
  return al == key_escape ? escape : no_answer;
}

/// Queue what is left of the page. False once all of it is drawn.
[[nodiscard]] bool draw_the_page(seam_context& ctx) {
  constexpr std::uint16_t frames = 0x10B2;
  constexpr std::uint16_t draw_frame = 0x03B5;
  constexpr std::uint16_t text_paragraph = 0x0A62;
  constexpr std::uint16_t set_text = 0x0046;
  constexpr std::uint16_t pages = 0x09A4;
  constexpr std::uint16_t show_page = 0x06D3;
  constexpr std::uint16_t ink_title = 0x0B;
  constexpr std::uint16_t ink_text = 0x07;
  constexpr std::uint16_t what_is_there = 0;
  constexpr std::uint16_t title_row = 1;
  constexpr std::uint16_t columns = 40;
  const auto write = [&](std::string_view text, std::uint16_t ink,
                         std::uint16_t row, std::uint16_t column) {
    std::array<std::uint8_t, columns + 1U> ended{};
    for (unsigned i = 0; i < text.size() && i < columns; ++i) {
      ended[i] = static_cast<std::uint8_t>(text[i]);
    }
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    if (!ctx.place_bytes(std::span(ended).first(text.size() + 1U), segment,
                         offset)) {
      return false;
    }
    const std::array<std::uint16_t, 6> words{segment, offset, what_is_there,
                                             ink,     row,    column};
    return ctx.call_program(live(ctx, text_paragraph), set_text, words);
  };
  if (!asks::draw_page(
          ctx, page_drawn,
          [&] {
            return ctx.call_program(live(ctx, frames), draw_frame, {}) &&
                   write(asks::title, ink_title, title_row,
                         static_cast<std::uint16_t>(
                             (columns - asks::title.size()) / 2U));
          },
          [&](const asks::page_line& what) {
            return write(what.text, ink_text, what.row, asks::text_column);
          })) {
    return false;
  }
  static_cast<void>(ctx.call_program(live(ctx, pages), show_page, {}));
  return true;
}

/// The party menu is behind, and a party sets out.
void at_the_start(machine& box, seam_context& ctx) {
  constexpr std::uint8_t no = 0;
  constexpr std::uint8_t yes = 1;
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (const std::optional<std::uint8_t> said = take_the_answer(box, ctx, no)) {
    if (*said == no_answer && !ctx.stopping()) {
      ask(box, ctx, asks::asked_at_the_start, asks::no_or_yes);
      return;
    }
    box.story().set_on(*said == yes && !ctx.stopping());
    ctx.hold_for_points(false);
    return;
  }
  if (ctx.stopping() || state_byte(cpu, dgroup(ctx), state_script) != 0 ||
      draw_the_page(ctx)) {
    return;
  }
  ask(box, ctx, asks::asked_at_the_start, asks::no_or_yes);
}

/// A bar's words are in the buffer, and nothing has looked at them yet.
void at_words(machine& box, seam_context& ctx) {
  constexpr std::uint16_t argument_list = 6;
  cpu::processor& cpu = box.processor();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t ds = dgroup(ctx);
  const far_pointer list = pointer_at(
      cpu, ds,
      static_cast<std::uint16_t>(cpu.regs()[cpu::reg16::bp] + argument_list));
  const far_pointer alter = pointer_at(cpu, ds, data_alter_words);
  if (ctx.stopping() || list.segment != alter.segment ||
      list.offset != alter.offset) {
    return;
  }
  const auto letter_at = [](unsigned i) {
    return static_cast<std::uint16_t>(data_bar_text + i);
  };
  const auto pair_at = [](unsigned i) {
    return static_cast<std::uint16_t>(data_words + (2U * i));
  };
  unsigned length = 0;
  while (length < longest_bar && cpu.read_byte(ds, letter_at(length)) != 0) {
    ++length;
  }
  unsigned pair = 0;
  while (pair < word_pairs && cpu.read_byte(ds, pair_at(pair)) != no_word) {
    ++pair;
  }
  const auto longer = static_cast<unsigned>(asks::alter_word.size() + 1U);
  if (length < exit_word.size() || length + longer > longest_bar ||
      pair == word_pairs) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  unsigned at = length - static_cast<unsigned>(exit_word.size());
  const auto write = [&](std::string_view text) {
    for (const char letter : text) {
      cpu.write_byte(ds, letter_at(at++), static_cast<std::uint8_t>(letter));
    }
  };
  write(asks::alter_word);
  write(" ");
  write(exit_word);
  cpu.write_byte(ds, letter_at(at), 0);
  cpu.write_byte(ds, pair_at(pair), word_mode);
  cpu.write_byte(ds, static_cast<std::uint16_t>(pair_at(pair) + 1U),
                 static_cast<std::uint8_t>(asks::alter_word.front()));
}

/// The Alter loop has an answer: the bar's, or a question's. It does nothing
/// at `Mode`'s number.
void at_alters_answer(machine& box, seam_context& ctx) {
  constexpr std::uint8_t yes = 0;
  constexpr std::uint8_t no = 1;
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  story_state& story = box.story();
  if (!in_dgroup(cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (const std::optional<std::uint8_t> said = take_the_answer(box, ctx, no)) {
    if (*said == yes && !ctx.stopping()) {
      story.set_on(!story.on());
    }
    if (*said != no_answer || ctx.stopping()) {
      regs.set(cpu::reg8::al, word_mode);
      ctx.hold_for_points(false);
      return;
    }
  } else if (ctx.stopping() || regs.get(cpu::reg8::al) != word_mode ||
             cpu.read_byte(dgroup(ctx), data_answer_is_a_key) != 0) {
    return;
  }
  ask(box, ctx, asks::asked_in_camp(story.on()), asks::yes_or_no);
}

}  // namespace

const std::array<seam_point, 5> story_mode_points{
    {{.module = combat,
      .offset = at(combat, 0x21E4, 0x16F6),
      .run = &temper_the_blow<rolled_target>},
     {.module = resident_image,
      .offset = at(0x048F, 0x226B),
      .run = &temper_the_blow<saved_target>},
     {.module = interpreter,
      .offset = at(interpreter, 0x1FE9, 0x026C),
      .run = &at_the_start},
     {.module = resident_image,
      .offset = at(bars_paragraph, 0x0D36),
      .run = &at_words},
     {.module = camp,
      .offset = at(camp, 0x25A4, 0x1D19),
      .run = &at_alters_answer}}};

}  // namespace amberfolio::machine::dark_queen
