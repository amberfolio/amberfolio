// SPDX-License-Identifier: AGPL-3.0-only
//
// How a player chooses the story mode in the game (seam_story_mode.cpp):
// the question when a party sets out, and the word on camp's Alter bar. What
// the choice does in a fight is in seam_story_mode_test.cpp, and The Dark
// Queen of Krynn's is in seam_dark_queen_test.cpp.
//
// Through the mechanism and not through any program: the routines the seam
// calls are a return and nothing else here, and the test plays the menu-bar
// routine, reading what it was handed and answering it.

#include <array>
#include <cstdint>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"
#include "machine/test_device.h"

namespace amberfolio::machine {
namespace {

/// Restated here on purpose: these are the facts the test lays memory out by.
struct program_facts {
  std::string_view name;
  const program_profile& profile;
  std::uint16_t party_sets_out;
  std::uint16_t area_begun;
  /// Zero where the profile has it.
  std::uint16_t camp_load_word;
  std::uint16_t alter_return;
  std::uint16_t bar_copied;
  std::uint16_t copied_bar;
  /// The program's own drawing: its page's frame where it has only the one,
  /// and its adventuring screen's where the seam draws that again.
  std::uint16_t outer_frame{};
  std::uint16_t screen_frame{};
  /// Zero where a bar's answer is a letter, and not a number.
  std::uint16_t data_answers{};
  std::uint16_t data_answer_is_a_key{};
  /// Zero where the program does not play by itself.
  std::uint16_t data_demonstration{};
  /// Zero where a bar's light stays whatever the bar before it was.
  std::uint16_t data_bar_sum{};
};

void PrintTo(const program_facts& p, std::ostream* os) { *os << p.name; }

constexpr std::array<program_facts, 8> programs{{
    {.name = "pool",
     .profile = pool_of_radiance,
     .party_sets_out = 0x012C,
     .area_begun = 0x1FA,
     .camp_load_word = 0,
     .alter_return = 0x1CA4,
     .bar_copied = 0x03EA,
     .copied_bar = 0x53},
    {.name = "curse",
     .profile = curse_of_the_azure_bonds,
     .party_sets_out = 0x023B,
     .area_begun = 0x1E4,
     .camp_load_word = 0,
     .alter_return = 0x1D83,
     .bar_copied = 0x0405,
     .copied_bar = 0x53,
     .outer_frame = 0x1330,
     .screen_frame = 0x1466},
    {.name = "secret",
     .profile = secret_of_the_silver_blades,
     .party_sets_out = 0x02AE,
     .area_begun = 0x1E4,
     .camp_load_word = 0xE20,
     .alter_return = 0x20A8,
     .bar_copied = 0x03F6,
     .copied_bar = 0x53,
     .outer_frame = 0x19D0},
    {.name = "pools",
     .profile = pools_of_darkness,
     .party_sets_out = 0x0254,
     .area_begun = 0x15,
     .camp_load_word = 0,
     .alter_return = 0x176E,
     .bar_copied = 0x1037,
     .copied_bar = 0x12A,
     .outer_frame = 0x14F4,
     .screen_frame = 0x153B,
     .data_answers = 0xAB0E,
     .data_answer_is_a_key = 0xAAE6},
    {.name = "champions",
     .profile = champions_of_krynn,
     .party_sets_out = 0x01FD,
     .area_begun = 0x1E4,
     .camp_load_word = 0,
     .alter_return = 0x2584,
     .bar_copied = 0x040F,
     .copied_bar = 0x53,
     .outer_frame = 0x1280},
    {.name = "knights",
     .profile = death_knights_of_krynn,
     .party_sets_out = 0x017F,
     .area_begun = 0xF2,
     .camp_load_word = 0,
     .alter_return = 0x2222,
     .bar_copied = 0x0F49,
     .copied_bar = 0x12A,
     .outer_frame = 0x10F0,
     .data_answers = 0xC120,
     .data_answer_is_a_key = 0xC0F8},
    {.name = "gateway",
     .profile = gateway_to_the_savage_frontier,
     .party_sets_out = 0x024E,
     .area_begun = 0x1E4,
     .camp_load_word = 0,
     .alter_return = 0x2025,
     .bar_copied = 0x123B,
     .copied_bar = 0x7C,
     .outer_frame = 0x142A,
     .screen_frame = 0x142F,
     .data_demonstration = 0x5D8C,
     .data_bar_sum = 0x85BA},
    {.name = "treasures",
     .profile = treasures_of_the_savage_frontier,
     .party_sets_out = 0x0272,
     .area_begun = 0x15,
     .camp_load_word = 0,
     .alter_return = 0x1901,
     .bar_copied = 0x13E0,
     .copied_bar = 0x12A,
     .outer_frame = 0x1BD4,
     .screen_frame = 0x1B38,
     .data_answers = 0xA1F8,
     .data_answer_is_a_key = 0xA1CD},
}};

constexpr std::uint16_t record_segment = 0x4000;
constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t stack_top = 0x0800;
constexpr std::uint16_t frame = 0x0900;
constexpr std::uint16_t camp_segment = 0x6000;
constexpr std::uint16_t menu_segment = 0x7000;

constexpr std::uint8_t far_return = 0xCB;
constexpr std::uint8_t no_operation = 0x90;

constexpr std::uint8_t escape = 0x1B;
constexpr std::string_view exit_and_mode =
    "One Two Three Four Mode Exit";  // of a bar without `Mode`, below
constexpr std::string_view five_words = "One Two Three Four Exit";

class SeamStoryChoice : public testing::TestWithParam<program_facts> {
 protected:
  SeamStoryChoice() : box(std::make_unique<machine>(memory_layout::pc, &log)) {
    const program_profile& profile = GetParam().profile;
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(profile.fingerprint, digest));
    box->seams().loaded(digest, image_load_segment);
    const std::uint16_t camp_word =
        GetParam().camp_load_word != 0
            ? GetParam().camp_load_word
            : static_cast<std::uint16_t>(profile.camp_overlay.load_segment_at);
    put_word(image_load_segment, camp_word, camp_segment);
    put_word(image_load_segment,
             static_cast<std::uint16_t>(profile.menu_overlay.load_segment_at),
             menu_segment);
    for (const std::uint16_t drawing :
         {profile.draw_string_entry, profile.draw_frame_entry,
          profile.clear_region_entry, GetParam().outer_frame,
          GetParam().screen_frame}) {
      // Nothing first: a call's first instruction is run in the step that
      // makes it, and what the routine was handed is read after that.
      if (drawing != 0) {
        put(image_load_segment, drawing, no_operation);
        put(image_load_segment, static_cast<std::uint16_t>(drawing + 1U),
            far_return);
      }
    }
    put(image_load_segment, profile.command_bar_entry, no_operation);
    put_word(dgroup(), profile.data_area_record, 0x0010);
    put_word(dgroup(), static_cast<std::uint16_t>(profile.data_area_record + 2),
             record_segment);
    EXPECT_EQ(box->seams().enable("story-mode"), seam_reason::none);
  }

  [[nodiscard]] static bool numbers() { return GetParam().data_answers != 0; }
  [[nodiscard]] static std::uint16_t dgroup() {
    return static_cast<std::uint16_t>(image_load_segment +
                                      GetParam().profile.dgroup_paragraphs);
  }
  void put(std::uint16_t segment, std::uint16_t offset,
           std::uint8_t value) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] = value;
  }
  void put_word(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t value) const {
    put(segment, offset, static_cast<std::uint8_t>(value));
    put(segment, static_cast<std::uint16_t>(offset + 1U),
        static_cast<std::uint8_t>(value >> 8U));
  }
  [[nodiscard]] std::uint8_t byte(std::uint16_t segment,
                                  std::uint16_t offset) const {
    return box->memory().ram()[cpu::physical_address(segment, offset)];
  }
  [[nodiscard]] std::uint16_t word(std::uint16_t segment,
                                   std::uint16_t offset) const {
    return static_cast<std::uint16_t>(
        byte(segment, offset) |
        (byte(segment, static_cast<std::uint16_t>(offset + 1U)) << 8U));
  }
  void put_counted(std::uint16_t offset, std::string_view text) const {
    put(stack_segment, offset++, static_cast<std::uint8_t>(text.size()));
    for (const char letter : text) {
      put(stack_segment, offset++, static_cast<std::uint8_t>(letter));
    }
  }
  [[nodiscard]] std::string counted(std::uint16_t segment,
                                    std::uint16_t offset) const {
    std::string out;
    for (unsigned i = 1; i <= byte(segment, offset); ++i) {
      out += static_cast<char>(
          byte(segment, static_cast<std::uint16_t>(offset + i)));
    }
    return out;
  }
  [[nodiscard]] cpu::registers& regs() const { return box->processor().regs(); }
  [[nodiscard]] std::uint8_t lit() const {
    return byte(dgroup(), GetParam().profile.data_bar_highlight);
  }
  void light(std::uint8_t number) const {
    put(dgroup(), GetParam().profile.data_bar_highlight, number);
  }

  void stand_on(std::uint16_t segment, std::uint16_t offset) {
    put(segment, offset, no_operation);
    at_segment = segment;
    at_offset = offset;
    box->processor().reset();
    cpu::registers& r = regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = dgroup();
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = stack_top;
    r[cpu::reg16::bp] = frame;
  }

  /// What the machine comes to from the point it stands on: past it, or
  /// into the menu-bar routine with a question. Whatever is written on the
  /// way there is in `written`.
  enum class came_to : std::uint8_t { past_it, a_question, nothing };
  [[nodiscard]] came_to run() {
    const program_profile& profile = GetParam().profile;
    const auto linear = [](std::uint32_t offset) {
      return (std::uint32_t{image_load_segment} << 4U) + offset;
    };
    constexpr unsigned enough = 400;
    for (unsigned i = 0; i < enough; ++i) {
      box->step();
      const std::uint16_t sp = regs()[cpu::reg16::sp];
      const std::uint32_t here =
          cpu::physical_address(regs()[cpu::sreg::cs], regs().ip);
      if (here == linear(profile.command_bar_entry + 1U)) {
        return came_to::a_question;
      }
      if (here == linear(profile.draw_string_entry + 1U)) {
        written.push_back(
            counted(word(stack_segment, static_cast<std::uint16_t>(sp + 6U)),
                    word(stack_segment, static_cast<std::uint16_t>(sp + 4U))));
      }
      frames_drawn += GetParam().screen_frame != 0 &&
                              here == linear(GetParam().screen_frame + 1U)
                          ? 1U
                          : 0U;
      if (regs()[cpu::sreg::cs] == at_segment && regs().ip == at_offset + 1U) {
        return came_to::past_it;
      }
    }
    return came_to::nothing;
  }

  /// The arguments of a question's call: eight words and a pointer, or two
  /// pointers and two words.
  [[nodiscard]] static std::uint16_t arguments() { return numbers() ? 12 : 22; }
  /// The two strings it was handed.
  [[nodiscard]] std::string handed(unsigned which) const {
    const auto end = static_cast<std::uint16_t>(regs()[cpu::reg16::sp] + 4U +
                                                arguments() - (4U * which));
    return counted(word(stack_segment, static_cast<std::uint16_t>(end - 2U)),
                   word(stack_segment, static_cast<std::uint16_t>(end - 4U)));
  }
  [[nodiscard]] std::string prompt() const { return handed(0); }
  [[nodiscard]] std::string words() const { return handed(1); }

  /// Answer the question as the routine does, and go on from there. A key
  /// is an answer of its own kind.
  [[nodiscard]] came_to answer(char letter, bool a_key = false) {
    cpu::registers& r = regs();
    const std::uint16_t sp = r[cpu::reg16::sp];
    const auto at = [sp](std::uint16_t by) {
      return static_cast<std::uint16_t>(sp + by);
    };
    if (numbers()) {
      put(dgroup(), GetParam().data_answer_is_a_key, a_key ? 1 : 0);
    } else {
      put(word(stack_segment, at(6)), word(stack_segment, at(4)),
          a_key ? 1 : 0);
    }
    r.set(cpu::reg8::al, numbers() && !a_key
                             ? static_cast<std::uint8_t>(letter == 'Y' ? 0 : 1)
                             : static_cast<std::uint8_t>(letter));
    r.ip = word(stack_segment, sp);
    r[cpu::sreg::cs] = word(stack_segment, at(2));
    r[cpu::reg16::sp] = at(static_cast<std::uint16_t>(4U + arguments()));
    return run();
  }

  void set_out() { stand_on(image_load_segment, GetParam().party_sets_out); }

  /// Camp's Alter bar is handed to the routine with `lit` lit: what the
  /// bar is then.
  std::string alter_bar(std::string_view bar, std::uint8_t lit_word = 1,
                        std::string_view asked = "Which? ") {
    light(lit_word);
    stand_on(menu_segment, GetParam().bar_copied);
    put_word(stack_segment, frame + 2, GetParam().alter_return);
    put_word(stack_segment, frame + 4, camp_segment);
    put_counted(static_cast<std::uint16_t>(frame - GetParam().copied_bar), bar);
    put_counted(copied_prompt, asked);
    EXPECT_EQ(run(), came_to::past_it);
    return counted(stack_segment,
                   static_cast<std::uint16_t>(frame - GetParam().copied_bar));
  }
  /// And the Alter loop has the answer `letter`, the word's `number`th.
  [[nodiscard]] came_to altered(char letter, std::uint8_t number,
                                bool a_key = false) {
    light(static_cast<std::uint8_t>(number + 1U));
    stand_on(camp_segment, GetParam().alter_return);
    if (numbers()) {
      put(dgroup(), GetParam().data_answer_is_a_key, a_key ? 1 : 0);
    } else {
      put(stack_segment, frame - 3, a_key ? 1 : 0);
    }
    regs().set(cpu::reg8::al, numbers() && !a_key
                                  ? number
                                  : static_cast<std::uint8_t>(letter));
    return run();
  }
  [[nodiscard]] std::uint8_t al() const { return regs().get(cpu::reg8::al); }

  static constexpr std::uint16_t copied_prompt = frame - 0x2A;

  test::recording_diagnostics log;
  std::unique_ptr<machine> box;
  std::uint16_t at_segment{};
  std::uint16_t at_offset{};
  std::vector<std::string> written;
  unsigned frames_drawn{};
};

TEST_P(SeamStoryChoice, ANewPartyIsAskedAndToldItCanChangeItsMind) {
  light(3);
  set_out();
  ASSERT_EQ(run(), came_to::a_question);
  std::string page;
  for (const std::string& line : written) {
    page += line + "\n";
  }
  EXPECT_NE(page.find("You can change this at any time"), std::string::npos)
      << page;
  EXPECT_NE(page.find("Encamp, then Alter, then Mode"), std::string::npos)
      << page;
  EXPECT_EQ(prompt(), "Play in story mode? ");
  EXPECT_EQ(words(), "Yes No");
  EXPECT_EQ(lit(), 2U) << "No, which is what Return takes";
  EXPECT_FALSE(box->story().on());

  ASSERT_EQ(answer('Y'), came_to::past_it);
  EXPECT_TRUE(box->story().on());
  EXPECT_EQ(regs()[cpu::reg16::sp], stack_top);
  EXPECT_EQ(regs()[cpu::reg16::bp], frame);
  EXPECT_EQ(lit(), 3U) << "the highlight is as it was";
  EXPECT_EQ(frames_drawn, GetParam().screen_frame != 0 ? 1U : 0U);
}

TEST_P(SeamStoryChoice, TheLightOfAQuestionIsItsOwnAndTheBarsComesBack) {
  if (GetParam().data_bar_sum == 0) {
    return;  // the program lights a bar as it finds it
  }
  constexpr std::uint8_t any_bar = 0xFF;
  constexpr std::uint8_t the_alter_bars = 0x5A;
  put(dgroup(), GetParam().data_bar_sum, the_alter_bars);
  set_out();
  ASSERT_EQ(run(), came_to::a_question);
  EXPECT_EQ(byte(dgroup(), GetParam().data_bar_sum), any_bar);
  put(dgroup(), GetParam().data_bar_sum, 0x11);  // as the routine leaves it
  ASSERT_EQ(answer('Y'), came_to::past_it);
  EXPECT_EQ(byte(dgroup(), GetParam().data_bar_sum), the_alter_bars);
}

TEST_P(SeamStoryChoice, TheSumOfABarIsOnTheStackWhereThereIsOneAndNowhereElse) {
  // The stack a question was asked on is the machine's memory after it too,
  // and a recording's hash has it.
  constexpr std::uint8_t the_programs = 0x77;
  constexpr std::uint8_t a_sum = 0x5A;
  constexpr auto last_byte = static_cast<std::uint16_t>(stack_top - 1U);
  if (GetParam().data_bar_sum != 0) {
    put(dgroup(), GetParam().data_bar_sum, a_sum);
  }
  set_out();
  put(stack_segment, last_byte, the_programs);
  ASSERT_EQ(run(), came_to::a_question);
  EXPECT_EQ(byte(stack_segment, last_byte),
            GetParam().data_bar_sum != 0 ? a_sum : the_programs);
}

TEST_P(SeamStoryChoice, NoAndEscapeAreTheRegularGame) {
  for (const bool escaped : {false, true}) {
    box->story().set_on(true);
    set_out();
    ASSERT_EQ(run(), came_to::a_question);
    ASSERT_EQ(answer(escaped ? static_cast<char>(escape) : 'N', escaped),
              came_to::past_it);
    EXPECT_FALSE(box->story().on());
  }
}

TEST_P(SeamStoryChoice, AKeyThatIsNoAnswerIsAskedAgain) {
  set_out();
  ASSERT_EQ(run(), came_to::a_question);
  ASSERT_EQ(answer('H', true), came_to::a_question);
  EXPECT_EQ(prompt(), "Play in story mode? ");
  ASSERT_EQ(answer('Y'), came_to::past_it);
  EXPECT_TRUE(box->story().on());
  EXPECT_EQ(regs()[cpu::reg16::sp], stack_top);
}

TEST_P(SeamStoryChoice, APartyWhoseStoryHasBegunIsNotAsked) {
  put(record_segment,
      static_cast<std::uint16_t>(0x0010 + GetParam().area_begun), 1);
  box->story().set_on(true);
  set_out();
  EXPECT_EQ(run(), came_to::past_it);
  EXPECT_TRUE(written.empty());
  EXPECT_TRUE(box->story().on());
}

TEST_P(SeamStoryChoice, ADemonstrationIsNotAsked) {
  if (GetParam().data_demonstration == 0) {
    return;  // the program has none
  }
  put(dgroup(), GetParam().data_demonstration, 1);
  set_out();
  EXPECT_EQ(run(), came_to::past_it);
  EXPECT_TRUE(written.empty());
}

TEST_P(SeamStoryChoice, OffNothingIsAskedAndNoWordIsAdded) {
  ASSERT_EQ(box->seams().disable("story-mode"), seam_reason::none);
  set_out();
  EXPECT_EQ(run(), came_to::past_it);
  EXPECT_TRUE(written.empty());
  EXPECT_EQ(alter_bar(five_words), five_words);
}

TEST_P(SeamStoryChoice, SwitchedOffAtTheQuestionItLeavesTheRegularGame) {
  set_out();
  ASSERT_EQ(run(), came_to::a_question);
  static_cast<void>(box->seams().disable("story-mode"));
  ASSERT_EQ(answer('Y'), came_to::past_it);
  EXPECT_FALSE(box->story().on());
  EXPECT_EQ(regs()[cpu::reg16::sp], stack_top);
  EXPECT_EQ(box->seams().disable("story-mode"), seam_reason::none);
}

TEST_P(SeamStoryChoice, TheAlterBarHasTheWordBeforeTheWayOut) {
  EXPECT_EQ(alter_bar(five_words), exit_and_mode);
  EXPECT_EQ(counted(stack_segment, copied_prompt), "Which? ");
  // No room for the prompt as well.
  EXPECT_EQ(alter_bar("First Second Third Fourth Exit"),
            "First Second Third Fourth Mode Exit");
  EXPECT_EQ(counted(stack_segment, copied_prompt), "");
  // Nor for the whole of the word before.
  EXPECT_EQ(alter_bar("Alph Bravo Delta Echo Golf Level Exit"),
            "Alph Bravo Delta Echo Golf Lvl Mode Exit");
}

TEST_P(SeamStoryChoice, TheQuestionsOwnBarIsNoFailure) {
  log.seam_events.clear();
  EXPECT_EQ(alter_bar("Yes No"), "Yes No");
  for (const seam_event& each : log.seam_events) {
    EXPECT_NE(each.reason, seam_reason::point_not_recognized);
  }
}

TEST_P(SeamStoryChoice, AnotherBarIsLeftAlone) {
  stand_on(menu_segment, GetParam().bar_copied);
  put_word(stack_segment, frame + 2, GetParam().alter_return + 5);
  put_word(stack_segment, frame + 4, camp_segment);
  const auto bar = static_cast<std::uint16_t>(frame - GetParam().copied_bar);
  put_counted(bar, five_words);
  ASSERT_EQ(run(), came_to::past_it);
  EXPECT_EQ(counted(stack_segment, bar), five_words);
}

TEST_P(SeamStoryChoice, ModeAsksAndTurnsItOnAndOff) {
  for (const bool was_on : {false, true}) {
    ASSERT_EQ(box->story().on(), was_on);
    alter_bar(five_words);
    ASSERT_EQ(altered('M', 4), came_to::a_question);
    EXPECT_EQ(prompt(), was_on ? "Story mode is on. Turn it off? "
                               : "Story mode is off. Turn it on? ");
    EXPECT_EQ(lit(), 1U);
    ASSERT_EQ(answer('Y'), came_to::past_it);
    EXPECT_EQ(box->story().on(), !was_on);
    EXPECT_EQ(al(), numbers() ? 7 : 'M') << "which the loop does nothing at";
    EXPECT_EQ(regs()[cpu::reg16::sp], stack_top);
  }
}

TEST_P(SeamStoryChoice, NoAndEscapeInCampChangeNothing) {
  for (const bool on : {false, true}) {
    box->story().set_on(on);
    for (const bool escaped : {false, true}) {
      alter_bar(five_words);
      ASSERT_EQ(altered('M', 4), came_to::a_question);
      ASSERT_EQ(answer(escaped ? static_cast<char>(escape) : 'N', escaped),
                came_to::past_it);
      EXPECT_EQ(box->story().on(), on);
      EXPECT_EQ(numbers() ? byte(dgroup(), GetParam().data_answer_is_a_key)
                          : byte(stack_segment, frame - 3),
                0U)
          << "a key would be the party's, and Escape the way out";
    }
  }
}

TEST_P(SeamStoryChoice, TheProgramsOwnWordsAnswerAsTheyDo) {
  // The way out: the last number, whatever stands before it.
  alter_bar(five_words, 5);
  EXPECT_EQ(lit(), 6U) << "Exit is still the lit word";
  ASSERT_EQ(altered('E', 5), came_to::past_it);
  EXPECT_EQ(al(), numbers() ? 4 : 'E');
  EXPECT_EQ(lit(), 5U);
  // Another.
  alter_bar(five_words, 2);
  EXPECT_EQ(lit(), 2U);
  ASSERT_EQ(altered('T', 1), came_to::past_it);
  EXPECT_EQ(al(), numbers() ? 1 : 'T');
  EXPECT_EQ(lit(), 2U);
  // A key.
  alter_bar(five_words);
  ASSERT_EQ(altered('G', 0, true), came_to::past_it);
  EXPECT_EQ(al(), 'G');
}

TEST_P(SeamStoryChoice, ModeIsStillTheLitWordWhenTheBarIsBack) {
  alter_bar(five_words);
  ASSERT_EQ(altered('M', 4), came_to::a_question);
  ASSERT_EQ(answer('N'), came_to::past_it);
  alter_bar(five_words, lit());
  EXPECT_EQ(lit(), 5U);
}

INSTANTIATE_TEST_SUITE_P(Programs, SeamStoryChoice, testing::ValuesIn(programs),
                         [](const auto& at) {
                           return std::string(at.param.name);
                         });

}  // namespace
}  // namespace amberfolio::machine
