// SPDX-License-Identifier: AGPL-3.0-only
//
// What the story mode says to a player, in every program it is in
// (seam_story_mode.cpp, seam_dark_queen_story.cpp): the page a new party
// sets out from, the question on camp's Alter bar, and the word that asks it.

#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/seam.h"

namespace amberfolio::machine::story_question {

/// The page.
struct page_line {
  std::uint16_t row;
  std::string_view text;
};
inline constexpr std::string_view title = "STORY MODE";
inline constexpr std::uint16_t text_column = 2;
inline constexpr std::array<page_line, 8> page{
    {{.row = 4, .text = "Will you play in story mode?"},
     {.row = 6, .text = "In a fight, story mode halves the"},
     {.row = 7, .text = "damage your party takes and doubles"},
     {.row = 8, .text = "the damage it deals. Everything else"},
     {.row = 9, .text = "stays as it is."},
     {.row = 11, .text = "Answer No for the regular game."},
     {.row = 14, .text = "You can change this at any time:"},
     {.row = 15, .text = "Encamp, then Alter, then Mode."}}};

/// Queue what is left of the page: `title()` for its box and title, and
/// `line(what)` for each of its lines, both false when the batch is full.
/// A program's point is offered again after a batch, so the page goes on
/// from where it was, which is in the seam's word `slot`. False, and
/// nothing queued, once all of it is drawn.
template <typename Title, typename Line>
[[nodiscard]] bool draw_page(seam_context& ctx, unsigned slot,
                             Title title_drawn, Line line_drawn) {
  const std::uint16_t before = ctx.scratch(slot);
  std::uint16_t drawn = before;
  if (drawn == 0 && title_drawn()) {
    ++drawn;
  }
  while (drawn > 0 && drawn <= page.size() && line_drawn(page[drawn - 1U])) {
    ++drawn;
  }
  ctx.set_scratch(slot, drawn == before ? 0 : drawn);
  return drawn != before;
}

inline constexpr std::string_view asked_at_the_start = "Play in story mode? ";

/// Camp's question, which says how things stand.
[[nodiscard]] constexpr std::string_view asked_in_camp(bool on) noexcept {
  return on ? "Story mode is on. Turn it off? "
            : "Story mode is off. Turn it on? ";
}

/// The word on the Alter bar. One capital, which is the letter that takes
/// it, and `M` is on none of the seven bars.
inline constexpr std::string_view alter_word = "Mode";

enum class answer : std::uint8_t {
  yes,
  no,
  neither,  // Escape, or a space
  again,    // a key that is no answer
};

/// The word that is lit, or first, when a party sets out is `No`.
inline constexpr std::string_view yes_or_no = "Yes No";
inline constexpr std::string_view no_or_yes = "No Yes";

/// The room the question's own call has on the program's stack, above its
/// arguments: a mark that says the call is this seam's, what the bar's
/// highlight was, the byte the answer's kind comes back in, the strings, and
/// what one program keeps of the bar before.
/// It goes when the call has returned, and nothing else says a question is
/// up.
inline constexpr std::uint16_t room = 64;
inline constexpr std::uint16_t mark = 0x4D53;
inline constexpr std::uint16_t at_mark = 0;
inline constexpr std::uint16_t at_highlight = 2;
inline constexpr std::uint16_t at_kind = 3;
inline constexpr std::uint16_t at_bar = 4;
inline constexpr std::uint16_t at_prompt = 12;
inline constexpr std::uint16_t at_bar_sum = room - 1U;
static_assert(at_bar + 1U + yes_or_no.size() < at_prompt);
static_assert(at_prompt + 1U + asked_in_camp(false).size() < at_bar_sum);
static_assert(asked_in_camp(false).size() + yes_or_no.size() <= 40);

/// The program's stack, written from the top down.
class stack {
 public:
  explicit stack(cpu::processor& cpu)
      : cpu_(cpu), segment_(cpu.regs()[cpu::sreg::ss]) {}

  [[nodiscard]] std::uint16_t segment() const noexcept { return segment_; }
  [[nodiscard]] std::uint16_t top() const {
    return cpu_.regs()[cpu::reg16::sp];
  }
  void set_top(std::uint16_t top) { cpu_.regs()[cpu::reg16::sp] = top; }
  void push(std::uint16_t word) {
    set_top(static_cast<std::uint16_t>(top() - 2U));
    cpu_.write_word(segment_, top(), word);
  }

  /// Whether the word at `offset` is the mark of a question that has been
  /// answered.
  [[nodiscard]] bool marked(std::uint16_t offset) const {
    return cpu_.read_word(segment_, offset) == mark;
  }

  /// Write a string whose first byte is its length, or one that ends in a
  /// zero.
  void write_counted(std::uint16_t offset, std::string_view text) {
    write(offset, static_cast<std::uint8_t>(text.size()));
    write_text(static_cast<std::uint16_t>(offset + 1U), text);
  }
  void write_ended(std::uint16_t offset, std::string_view text) {
    write_text(offset, text);
    write(static_cast<std::uint16_t>(offset + text.size()), 0);
  }

  [[nodiscard]] std::uint8_t byte(std::uint16_t offset) const {
    return cpu_.read_byte(segment_, offset);
  }
  void write(std::uint16_t offset, std::uint8_t value) {
    cpu_.write_byte(segment_, offset, value);
  }

 private:
  void write_text(std::uint16_t offset, std::string_view text) {
    for (const char letter : text) {
      write(offset++, static_cast<std::uint8_t>(letter));
    }
  }

  cpu::processor& cpu_;
  std::uint16_t segment_;
};

}  // namespace amberfolio::machine::story_question
