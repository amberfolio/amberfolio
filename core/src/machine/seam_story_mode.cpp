// SPDX-License-Identifier: AGPL-3.0-only
//
// The story-mode seam: a player who is there for the story can choose, in
// the game, to take half the damage in a fight and deal twice it.
//
//
// What the programs do, stated as facts
// -------------------------------------
//
// Seven programs share this, at addresses of their own; The Dark Queen of
// Krynn has the same shape in another program (seam_dark_queen_story.cpp).
//
// **The points of a blow stand in one variable** of the data segment, a
// byte (a word in Pools of Darkness), from the roll until they are taken
// off. Three routines take points off, and two of them are a fight's:
//
//   * **an attack**, in the aim overlay. Its loop calls the roll, which
//     leaves the points in the variable with every bonus and resistance in
//     them, and then hands them twice to the routine that writes "hitting
//     for so many points" and takes them off;
//   * **an effect**: a spell, a breath, a gaze, a fire shield. One routine
//     is given the points and whether a saving throw halves them or spares
//     the target, puts what is left into the variable, and then writes the
//     line and takes them off, both from there.
//
// The third is a script's, a trap or a fall, and says its line itself.
//
// A helpless figure slain with one blow does not come from the roll: the
// loop hands over the figure's hit points and five more.
//
// **Every program's main routine calls the party menu** and goes on when a
// party sets out: to its question out of the manual where it has one, and
// then to its adventuring screen, which it draws whole. A training hall's
// menu is the same routine, called by a script. The area record keeps the
// number of the script the party is in, zero until its story begins.
//
// **Camp's Alter bar is one call of the menu-bar routine**, in a loop that
// ends at `Exit`, Escape or a space and does nothing at an answer it does
// not know. The routine copies the prompt and the bar it is handed into its
// own frame before it looks at them. On five of the seven it answers with the
// word's letter, and with a byte of the caller's that is not zero when the
// answer is a key instead. On Pools of Darkness and Death Knights of Krynn
// it answers with the word's number, out of a table the caller fills, and
// the byte is in the data segment. The bar's highlight is one byte every bar
// shares, the number of a word counted from one.
//
// Gateway to the Savage Frontier has a demonstration, in which the program
// plays by itself: the main routine leaves out the party menu and nothing
// else, and a byte says so.
//
//
// What the seam does
// ------------------
//
// **It gives a player the choice, and the regular game until they take it.**
//
//   * When a party sets out whose story has not begun, a page says what story
//     mode is and that it can be changed at any time, over a question with
//     `No` lit.
//   * `Mode` is on the Alter bar, before `Exit`, and asks whether to turn it
//     on or off.
//
// The page is drawn by the program (program_page.h), where its next screen
// covers it. The question is the program's too: the seam makes a call of the
// menu-bar routine as the program's own code would, on its stack, that
// returns to the instruction the seam is at. The word goes into the
// routine's own copy of the bar, so there is nothing to take out again; the
// answer and the highlight are put back to what they are without it.
//
// What was chosen is `machine::story()` (story.h), and a slot's sidecar.
//
// **In story mode it writes the variable**, once a blow, where the points
// are final and nothing has read them: at the instruction after the roll, and in the
// effect routine where its ways through the saving throw meet. The line,
// the hit points and whatever a blow brings with it then all go by the
// same number, and the program does the rest itself. It keeps nothing, and
// writes to no character.
//
// Nothing outside a fight is touched, and nothing that is not points: a
// hold, a charm, a poison, a gaze that turns to stone and a drained level
// are what they were. Nor is the blow that slays a helpless figure.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "journal_reader.h"
#include "program_page.h"
#include "seam_builtin.h"
#include "seam_dark_queen.h"
#include "seam_menu_bar.h"
#include "story_mode.h"
#include "story_question.h"

namespace amberfolio::machine {
namespace {

/// This seam's facts about one program: the shared ones through its
/// profile, and these.
struct story_mode_facts {
  const program_profile& profile;
  /// The overlay the effect routine is in.
  seam_module effects;
  /// In the aim overlay, the instruction after the attack loop's call of
  /// the roll, and where in the loop's frame its target is, a far pointer.
  std::uint16_t rolled_offset;
  std::uint16_t rolled_target;
  /// In the effects overlay, where the ways through the saving throw meet.
  std::uint16_t saved_offset;
  /// The points of the blow, and whether they are a word.
  std::uint16_t data_points;
  bool points_are_a_word{false};
  /// In a record, whose orders the figure takes (story_mode.h).
  std::uint16_t record_control;

  const page_facts& page;
  /// In the main routine, from the image base: where the party menu is
  /// behind and little of the game is on the screen that is not drawn
  /// again. The instruction after the menu's call; but on Pools of Darkness
  /// that one is the call of its question out of the manual, which the code
  /// wheel's seam may leave out from there (seam_code_wheel.cpp), and this
  /// is after the question and the frame drawn next.
  std::uint16_t party_sets_out;
  /// The routine that draws the frame of the adventuring screen, from the
  /// image base, or its stub entry where the profile has a
  /// `frames_paragraph`, on the programs that have drawn it by then and do not
  /// draw it again. Zero elsewhere.
  std::uint16_t screen_frame{};
  /// In the area record, what is zero until the party's story has begun: the
  /// number of the script it is in, which the programs test themselves to
  /// know where to begin. Pool of Radiance does not, and begins in script
  /// zero, so there it is a word its first script sets.
  std::uint16_t area_begun{0x1E4};
  /// The camp screen's overlay, and in it the instruction after the call
  /// with the Alter bar.
  seam_module camp;
  std::uint16_t alter_return;
  /// In the menu overlay, where the routine has made its two copies, and
  /// where below its BP the bar's is.
  std::uint16_t bar_copied;
  std::uint16_t copied_bar{0x53};
  /// On a program whose routine answers with a word's number: the table of
  /// them, pairs of a number and a letter, and the byte that is not zero
  /// when the answer is a key. Zero elsewhere.
  std::uint16_t data_answers{};
  std::uint16_t data_answer_is_a_key{};
  /// On a program with a demonstration, the byte that is not zero while it
  /// runs. Zero elsewhere.
  std::uint16_t data_demonstration{};
  /// On a program that lights a bar's first word unless the bar is the one
  /// before it, the sum of that one's letters, which `0xFF` stands in for:
  /// whichever bar comes next keeps its light. Zero on a program that leaves
  /// the light where it is.
  std::uint16_t data_bar_sum{};
};

/// Where in the effect routine's frame its target is, in every program.
constexpr std::uint16_t saved_target = 0x0C;

constexpr story_mode_facts pool_of_radiance_story{
    .profile = pool_of_radiance,
    // Overlay 24.
    .effects =
        {.file = "GAME.OVR",
         .file_offset = 175850,
         .length = 6455,
         .digest = "7d67ab14c345da0b0336e0f40c332237ac3286d558e273d7ec140b78f0d"
                   "76818",
         .load_segment_at = 0xB10},
    .rolled_offset = 0x1717,
    .rolled_target = 0x0C,
    .saved_offset = 0x1380,
    .data_points = 0x6818,
    .record_control = 0x84,
    .page = pool_of_radiance_page,
    .party_sets_out = 0x012C,
    .area_begun = 0x1FA,
    .camp = pool_of_radiance.camp_overlay,
    .alter_return = 0x1CA4,
    .bar_copied = 0x03EA};

constexpr story_mode_facts curse_story{
    .profile = curse_of_the_azure_bonds,
    // Overlay 24.
    .effects =
        {.file = "GAME.OVR",
         .file_offset = 217122,
         .length = 9621,
         .digest = "860c3ffd8821e29dce27bb692ca801a4d3cd7a08e53764ecdac6b00c86a"
                   "26b4a",
         .load_segment_at = 0xE40},
    .rolled_offset = 0x1802,
    .rolled_target = 0x10,
    .saved_offset = 0x2005,
    .data_points = 0x6FAE,
    .record_control = 0xF7,
    .page = curse_page,
    .party_sets_out = 0x023B,
    .screen_frame = 0x1466,
    .camp = curse_of_the_azure_bonds.camp_overlay,
    .alter_return = 0x1D83,
    .bar_copied = 0x0405};

constexpr story_mode_facts secret_story{
    .profile = secret_of_the_silver_blades,
    // Overlay 26.
    .effects =
        {.file = "GAME.OVR",
         .file_offset = 220648,
         .length = 8851,
         .digest = "f6a58d03d2f044d1516edf43e9e148de7f1f6f791421d70769311977590"
                   "dcfdf",
         .load_segment_at = 0x1460},
    .rolled_offset = 0x14F4,
    .rolled_target = 0x10,
    .saved_offset = 0x1DD1,
    .data_points = 0x87D4,
    .record_control = 0xFF,
    .page = secret_page,
    .party_sets_out = 0x02AE,
    // Overlay 19.
    .camp = {.file = "GAME.OVR",
             .file_offset = 106597,
             .length = 13089,
             .digest =
                 "bf4bf71083625a779df0e0cf2d38082c6b3f4bd82a02c38b6ecbd5b8ec9"
                 "4b225",
             .load_segment_at = 0xE20},
    .alter_return = 0x20A8,
    .bar_copied = 0x03F6};

constexpr story_mode_facts pools_story{
    .profile = pools_of_darkness,
    // Overlay 24.
    .effects =
        {.file = "GAME.OVR",
         .file_offset = 202768,
         .length = 9628,
         .digest = "1a69a22226c6b0b171b338f681496e21871e23bf367a687a9f6a2af52e8"
                   "a8e16",
         .load_segment_at = 0xE30},
    .rolled_offset = 0x170E,
    .rolled_target = 0x10,
    .saved_offset = 0x1D64,
    .data_points = 0xA7D8,
    .points_are_a_word = true,
    .record_control = 0x147,
    .page = pools_page,
    .party_sets_out = 0x0254,
    .screen_frame = 0x153B,
    .area_begun = 0x15,
    .camp = pools_of_darkness.camp_overlay,
    .alter_return = 0x176E,
    .bar_copied = 0x1037,
    .copied_bar = 0x12A,
    .data_answers = 0xAB0E,
    .data_answer_is_a_key = 0xAAE6};

constexpr story_mode_facts champions_story{
    .profile = champions_of_krynn,
    // Overlay 24.
    .effects =
        {.file = "GAME.OVR",
         .file_offset = 212907,
         .length = 9493,
         .digest = "6d6e5db52065444a8f84334653eb3b383642b8a79e822a6065ae660d5cc"
                   "52fc3",
         .load_segment_at = 0xDC0},
    .rolled_offset = 0x1890,
    .rolled_target = 0x10,
    .saved_offset = 0x1E00,
    .data_points = 0x6B30,
    .record_control = 0xE7,
    .page = champions_page,
    .party_sets_out = 0x01FD,
    .camp = champions_of_krynn.camp_overlay,
    .alter_return = 0x2584,
    .bar_copied = 0x040F};

constexpr story_mode_facts knights_story{
    .profile = death_knights_of_krynn,
    // Overlay 24.
    .effects =
        {.file = "GAME.OVR",
         .file_offset = 195780,
         .length = 9219,
         .digest = "2d8bca48227dd845ab2cb44de38cd4edaf2aeeb95e12ed511cebe316eb8"
                   "7985c",
         .load_segment_at = 0xC60},
    .rolled_offset = 0x17A4,
    .rolled_target = 0x10,
    .saved_offset = 0x1C9B,
    .data_points = 0xBE6C,
    .record_control = 0x3E,
    .page = knights_page,
    .party_sets_out = 0x017F,
    .area_begun = 0xF2,
    .camp = death_knights_of_krynn.camp_overlay,
    .alter_return = 0x2222,
    .bar_copied = 0x0F49,
    .copied_bar = 0x12A,
    .data_answers = 0xC120,
    .data_answer_is_a_key = 0xC0F8};

constexpr story_mode_facts gateway_story{
    .profile = gateway_to_the_savage_frontier,
    // Overlay 29.
    .effects =
        {.file = "GAME.OVR",
         .file_offset = 245811,
         .length = 10669,
         .digest = "4bf195242839be68500bb24d16bac2b0776c0662886d8daadfc7d8c6db7"
                   "fc07a",
         .load_segment_at = 0xF50},
    .rolled_offset = 0x1A64,
    .rolled_target = 0x10,
    .saved_offset = 0x23B8,
    .data_points = 0x8254,
    .record_control = 0xF7,
    .page = gateway_page,
    .party_sets_out = 0x024E,
    .screen_frame = 0x142F,
    .camp = gateway_to_the_savage_frontier.camp_overlay,
    .alter_return = 0x2025,
    .bar_copied = 0x123B,
    .copied_bar = 0x7C,
    .data_demonstration = 0x5D8C,
    .data_bar_sum = 0x85BA};

constexpr story_mode_facts treasures_story{
    .profile = treasures_of_the_savage_frontier,
    // Overlay 27.
    .effects =
        {.file = "GAME.OVR",
         .file_offset = 241884,
         .length = 10959,
         .digest = "6721f346110a56fe067e2dd6c7ba34ac97d6071355b93de9323e6434ada"
                   "82bf5",
         .load_segment_at = 0xFC0},
    .rolled_offset = 0x17C5,
    .rolled_target = 0x10,
    .saved_offset = 0x2234,
    .data_points = 0x9E20,
    .points_are_a_word = true,
    .record_control = 0x147,
    .page = treasures_page,
    .party_sets_out = 0x0272,
    .screen_frame = 0x1B38,
    .area_begun = 0x15,
    .camp = treasures_of_the_savage_frontier.camp_overlay,
    .alter_return = 0x1901,
    .bar_copied = 0x13E0,
    .copied_bar = 0x12A,
    .data_answers = 0xA1F8,
    .data_answer_is_a_key = 0xA1CD};

constexpr auto story_mode_binaries =
    dark_queen::and_this_program(fingerprints_of(std::array{
        &pool_of_radiance, &curse_of_the_azure_bonds,
        &secret_of_the_silver_blades, &pools_of_darkness, &champions_of_krynn,
        &death_knights_of_krynn, &gateway_to_the_savage_frontier,
        &treasures_of_the_savage_frontier}));

/// Whether a record at `segment:offset` can be read: not in the vectors,
/// and never through the video window, where a read is not free
/// (docs/seams.md §8.4).
[[nodiscard]] constexpr bool readable(std::uint16_t segment,
                                      std::uint16_t offset) noexcept {
  constexpr std::uint32_t longest_record = 0x400;
  return segment != 0 && (std::uint32_t{segment} << 4U) + offset <
                             video_window.first - longest_record;
}

/// The points in the variable, about to be written about and taken off the
/// figure `target` bytes up the frame: a story's instead.
template <const story_mode_facts& F, std::uint16_t Target>
void temper_the_blow(machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const cpu::registers& regs = cpu.regs();
  const std::uint16_t ds = regs[cpu::sreg::ds];
  if (ds != static_cast<std::uint16_t>((ctx.image_base() >> 4U) +
                                       F.profile.dgroup_paragraphs)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (cpu.read_byte(ds, F.profile.data_game_mode) != F.profile.mode_combat) {
    return;  // a poison on the road, a spell in camp
  }
  if (!box.story().on()) {
    return;
  }
  const std::uint16_t ss = regs[cpu::sreg::ss];
  const auto at = static_cast<std::uint16_t>(regs[cpu::reg16::bp] + Target);
  const std::uint16_t offset = cpu.read_word(ss, at);
  const std::uint16_t segment =
      cpu.read_word(ss, static_cast<std::uint16_t>(at + 2U));
  if (!readable(segment, offset)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const auto field = [&](std::uint16_t by) {
    return cpu.read_byte(segment, static_cast<std::uint16_t>(offset + by));
  };
  const bool spared =
      story_spares(field(F.profile.record_side) == 0, field(F.record_control));
  if constexpr (F.points_are_a_word) {
    cpu.write_word(ds, F.data_points,
                   story_damage(cpu.read_word(ds, F.data_points), spared));
  } else {
    cpu.write_byte(ds, F.data_points,
                   static_cast<std::uint8_t>(
                       story_damage(cpu.read_byte(ds, F.data_points), spared)));
  }
}

// ---- The choice -----------------------------------------------------------

namespace asks = story_question;

/// The seam's own words: how many of the page's lines are drawn, its frame
/// the first; how many words the Alter bar that is up had before `Mode` was
/// put on it, zero for none; whether `Mode` is the lit one, which the
/// program's highlight has no number for; and whether the frame the page was
/// drawn over is back.
constexpr unsigned page_drawn = 0;
constexpr unsigned words_before = 1;
constexpr unsigned mode_is_lit = 2;
constexpr unsigned frame_drawn = 3;

/// A bar of so many words is the Alter bar.
constexpr unsigned fewest_words = 4;
constexpr unsigned most_words = 9;
constexpr unsigned screen_columns = 40;

/// Where below its BP the menu-bar routine has the prompt, on every program.
constexpr std::uint16_t copied_prompt = 0x2A;

/// Where the five programs' Alter loop has its byte, below its BP.
constexpr std::uint16_t caller_answer_is_a_key = 3;

/// An answer no Alter loop knows, a letter or a number.
constexpr std::uint8_t no_such_letter = 'M';
constexpr std::uint8_t no_such_number = 7;

[[nodiscard]] std::uint16_t image_paragraph(const seam_context& ctx) noexcept {
  return static_cast<std::uint16_t>(ctx.image_base() >> 4U);
}

/// Whether DS is the program's own.
[[nodiscard]] bool in_data_segment(const program_profile& profile,
                                   cpu::processor& cpu,
                                   const seam_context& ctx) {
  return cpu.regs()[cpu::sreg::ds] ==
         static_cast<std::uint16_t>(image_paragraph(ctx) +
                                    profile.dgroup_paragraphs);
}

/// The word of a bar that is lit, and the sum of the bar it is lit on where
/// the program keeps one.
struct bar_light {
  std::uint8_t word;
  std::uint8_t sum;
};
constexpr std::uint8_t any_bar = 0xFF;

[[nodiscard]] bar_light read_light(const story_mode_facts& f,
                                   cpu::processor& cpu) {
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  return {
      .word = cpu.read_byte(ds, f.profile.data_bar_highlight),
      .sum = f.data_bar_sum != 0 ? cpu.read_byte(ds, f.data_bar_sum) : any_bar};
}
void set_light(const story_mode_facts& f, cpu::processor& cpu,
               const bar_light& light) {
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  cpu.write_byte(ds, f.profile.data_bar_highlight, light.word);
  if (f.data_bar_sum != 0) {
    cpu.write_byte(ds, f.data_bar_sum, light.sum);
  }
}

/// Call the menu-bar routine with `prompt` and `Yes No`, the word `lit` of
/// it lit, to come back to the instruction the machine is at. `was` is the
/// light to put back.
void ask(const story_mode_facts& f, machine& box, seam_context& ctx,
         std::string_view prompt, std::uint8_t lit, const bar_light& was) {
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  asks::stack onto(cpu);
  const auto base = static_cast<std::uint16_t>(onto.top() - asks::room);
  const auto at = [base](std::uint16_t by) {
    return static_cast<std::uint16_t>(base + by);
  };
  cpu.write_word(onto.segment(), at(asks::at_mark), asks::mark);
  onto.write(at(asks::at_highlight), was.word);
  if (f.data_bar_sum != 0) {
    // On the others this byte of the stack stays what the program left.
    onto.write(at(asks::at_bar_sum), was.sum);
  }
  onto.write(at(asks::at_kind), 0);
  onto.write_counted(at(asks::at_bar), asks::yes_or_no);
  onto.write_counted(at(asks::at_prompt), prompt);
  set_light(f, cpu, {.word = lit, .sum = any_bar});

  onto.set_top(base);
  const auto push_pointer = [&](std::uint16_t by) {
    onto.push(onto.segment());
    onto.push(at(by));
  };
  push_pointer(asks::at_prompt);
  push_pointer(asks::at_bar);
  if (f.data_answers == 0) {
    // The colours every caller has: the prompt's, a word's, its letter's.
    onto.push(0x0D);
    onto.push(0x0A);
    onto.push(0x0F);
    onto.push(0);  // a key that is not on the bar is no answer
    onto.push(0);  // no picture to move
    push_pointer(asks::at_kind);
  } else {
    constexpr unsigned pairs = 20;
    constexpr std::uint8_t unused = 0xFF;
    for (unsigned i = 0; i < pairs; ++i) {
      const auto pair = static_cast<std::uint16_t>(f.data_answers + (2U * i));
      cpu.write_byte(ds, pair, i < 2 ? static_cast<std::uint8_t>(i) : unused);
      cpu.write_byte(ds, static_cast<std::uint16_t>(pair + 1U), unused);
    }
    onto.push(0);
    onto.push(0);
  }
  onto.push(cpu.regs()[cpu::sreg::cs]);
  onto.push(cpu.regs().ip);

  // Through the module's stub, in the stub's own segment: the overlay
  // manager finds the module by it. The stub's record begins sixteen bytes
  // before the word it keeps the load segment in.
  const auto stub = static_cast<std::uint16_t>(
      (f.profile.menu_overlay.load_segment_at >> 4U) - 1U);
  ctx.hold_for_points(true);
  ctx.redirect(
      static_cast<std::uint16_t>(image_paragraph(ctx) + stub),
      static_cast<std::uint16_t>(f.profile.command_bar_entry - (stub << 4U)));
}

/// What was answered, if the instruction the machine is at is where a
/// question has just come back to; and the stack and the highlight as they
/// were before it. For `again` the highlight is left where it is and is
/// `lit`, for the next question.
struct answered {
  asks::answer what;
  std::uint8_t lit;
  bar_light was;
};
[[nodiscard]] std::optional<answered> take_the_answer(const story_mode_facts& f,
                                                      machine& box) {
  cpu::processor& cpu = box.processor();
  asks::stack onto(cpu);
  const std::uint16_t base = onto.top();
  if (!onto.marked(base)) {
    return std::nullopt;
  }
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  const auto at = [base](std::uint16_t by) {
    return static_cast<std::uint16_t>(base + by);
  };
  answered out{.what = asks::answer::neither,
               .lit = cpu.read_byte(ds, f.profile.data_bar_highlight),
               .was = {.word = onto.byte(at(asks::at_highlight)),
                       .sum = onto.byte(at(asks::at_bar_sum))}};
  const std::uint8_t al = cpu.regs().get(cpu::reg8::al);
  const bool numbers = f.data_answers != 0;
  const bool a_key = (numbers ? cpu.read_byte(ds, f.data_answer_is_a_key)
                              : onto.byte(at(asks::at_kind))) != 0;
  constexpr std::uint8_t escape = 0x1B;
  if (a_key) {
    out.what = al == escape ? asks::answer::neither : asks::answer::again;
  } else if (al == (numbers ? 0 : 'Y')) {
    out.what = asks::answer::yes;
  } else if (al == (numbers ? 1 : 'N')) {
    out.what = asks::answer::no;
  }
  cpu.write_word(onto.segment(), base, 0);
  onto.set_top(at(asks::room));
  if (out.what != asks::answer::again) {
    set_light(f, cpu, out.was);
  }
  return out;
}

/// Queue what is left of the page. False once all of it is drawn.
[[nodiscard]] bool draw_the_page(const page_facts& f, seam_context& ctx) {
  constexpr std::uint16_t title_colour = 0x0F;
  constexpr std::uint16_t text_colour = 0x0A;
  return asks::draw_page(
      ctx, page_drawn,
      [&] {
        journal_reader::list_line title;
        title.add(asks::title);
        return draw_page_frame(f, ctx, title, title_colour);
      },
      [&](const asks::page_line& what) {
        journal_reader::list_line line;
        line.add(what.text);
        return draw_page_line(f, ctx, line, text_colour, what.row,
                              asks::text_column);
      });
}

/// Whether the party's story has begun. A slot sold with the game may hold a
/// party whose story has not.
[[nodiscard]] bool under_way(const story_mode_facts& f, cpu::processor& cpu) {
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  const std::uint16_t offset = cpu.read_word(ds, f.profile.data_area_record);
  const std::uint16_t segment = cpu.read_word(
      ds, static_cast<std::uint16_t>(f.profile.data_area_record + 2U));
  return cpu.read_byte(segment,
                       static_cast<std::uint16_t>(offset + f.area_begun)) != 0;
}

/// The party menu is behind, and a party sets out.
void at_the_start(const story_mode_facts& f, machine& box, seam_context& ctx) {
  constexpr std::uint8_t lit_no = 2;
  cpu::processor& cpu = box.processor();
  story_state& story = box.story();
  if (!in_data_segment(f.profile, cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (const std::optional<answered> said = take_the_answer(f, box)) {
    if (said->what == asks::answer::again && !ctx.stopping()) {
      ask(f, box, ctx, asks::asked_at_the_start, said->lit, said->was);
      return;
    }
    story.set_on(said->what == asks::answer::yes && !ctx.stopping());
    ctx.hold_for_points(false);
    // The point is offered again after the call.
    if (f.screen_frame != 0 &&
        call_entry(ctx, f.profile.frames_paragraph, f.screen_frame, {})) {
      ctx.set_scratch(frame_drawn, 1);
    }
    return;
  }
  if (ctx.scratch(frame_drawn) != 0) {
    ctx.set_scratch(frame_drawn, 0);
    return;
  }
  if (ctx.stopping() || under_way(f, cpu) ||
      (f.data_demonstration != 0 &&
       cpu.read_byte(cpu.regs()[cpu::sreg::ds], f.data_demonstration) != 0)) {
    return;
  }
  if (draw_the_page(f.page, ctx)) {
    return;
  }
  ask(f, box, ctx, asks::asked_at_the_start, lit_no, read_light(f, cpu));
}

/// One of the two strings the menu-bar routine has copied into its frame.
class copied_text {
 public:
  copied_text(cpu::processor& cpu, std::uint16_t below_bp)
      : cpu_(cpu),
        segment_(cpu.regs()[cpu::sreg::ss]),
        at_(static_cast<std::uint16_t>(cpu.regs()[cpu::reg16::bp] - below_bp)) {
  }

  [[nodiscard]] unsigned size() const { return byte(0); }
  [[nodiscard]] char operator[](unsigned i) const {
    return static_cast<char>(byte(i + 1U));
  }
  [[nodiscard]] unsigned words() const {
    unsigned count = size() == 0 ? 0 : 1;
    for (unsigned i = 0; i < size(); ++i) {
      count += (*this)[i] == ' ' ? 1U : 0U;
    }
    return count;
  }
  /// The last space before `end`, or zero.
  [[nodiscard]] unsigned space_before(unsigned end) const {
    while (end > 0) {
      --end;
      if ((*this)[end] == ' ') {
        break;
      }
    }
    return end;
  }
  void clear() { write(0, 0); }
  void erase(unsigned i) {
    for (; i + 1U < size(); ++i) {
      write(i + 1U, byte(i + 2U));
    }
    write(0, static_cast<std::uint8_t>(size() - 1U));
  }
  void insert(unsigned i, char letter) {
    for (unsigned last = size(); last > i; --last) {
      write(last + 1U, byte(last));
    }
    write(i + 1U, static_cast<std::uint8_t>(letter));
    write(0, static_cast<std::uint8_t>(size() + 1U));
  }

 private:
  [[nodiscard]] std::uint8_t byte(unsigned by) const {
    return cpu_.read_byte(segment_, static_cast<std::uint16_t>(at_ + by));
  }
  void write(unsigned by, std::uint8_t value) {
    cpu_.write_byte(segment_, static_cast<std::uint16_t>(at_ + by), value);
  }

  cpu::processor& cpu_;
  std::uint16_t segment_;
  std::uint16_t at_;
};

/// Put `Mode` before the last word of the bar, which is the way out. Where
/// the screen has no room for it, the prompt goes, which says only what the
/// player has just chosen; and where that is not enough the word before gives
/// up its vowels, which is Champions of Krynn's `Level`, `Lvl` with `Mode`
/// beside it.
[[nodiscard]] bool put_the_word_on(copied_text& prompt, copied_text& bar) {
  constexpr auto longer = static_cast<unsigned>(asks::alter_word.size() + 1U);
  constexpr std::string_view vowels = "aeiou";
  const unsigned words = bar.words();
  if (words > most_words || bar.size() > screen_columns) {
    return false;
  }
  if (prompt.size() + bar.size() + longer > screen_columns) {
    prompt.clear();
  }
  unsigned at = bar.space_before(bar.size());
  for (unsigned i = at;
       i > 0 && bar[i - 1U] != ' ' && bar.size() + longer > screen_columns;
       --i) {
    if (vowels.find(bar[i - 1U]) != std::string_view::npos) {
      bar.erase(i - 1U);
      --at;
    }
  }
  if (bar.size() + longer > screen_columns) {
    return false;
  }
  bar.insert(at++, ' ');
  for (const char letter : asks::alter_word) {
    bar.insert(at++, letter);
  }
  return true;
}

/// The menu-bar routine has copied what it was handed.
void at_a_bar(const story_mode_facts& f, machine& box, seam_context& ctx) {
  cpu::processor& cpu = box.processor();
  const std::array<menu_bar::caller, 1> alter{
      {{.load_segment_at = f.camp.load_segment_at,
        .return_offset = f.alter_return}}};
  if (ctx.stopping() || !menu_bar::called_from(cpu, ctx, alter)) {
    return;
  }
  copied_text prompt(cpu, copied_prompt);
  copied_text bar(cpu, f.copied_bar);
  const unsigned words = bar.words();
  if (words < fewest_words) {
    return;  // the question's own, which comes back to the same place
  }
  if (!in_data_segment(f.profile, cpu, ctx) || !put_the_word_on(prompt, bar)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  if (f.data_answers != 0) {
    // One number more, the way out's.
    cpu.write_byte(ds,
                   static_cast<std::uint16_t>(f.data_answers + (2U * words)),
                   static_cast<std::uint8_t>(words));
  }
  // The way out's number is `Mode`'s now, and its own is one more.
  const std::uint8_t lit = cpu.read_byte(ds, f.profile.data_bar_highlight);
  if (ctx.scratch(mode_is_lit) == 0 && lit >= words) {
    cpu.write_byte(ds, f.profile.data_bar_highlight,
                   static_cast<std::uint8_t>(lit + 1U));
  }
  ctx.set_scratch(words_before, static_cast<std::uint16_t>(words));
  ctx.hold_for_points(true);
}

/// The Alter loop has an answer: the bar's, or a question's.
void at_alters_answer(const story_mode_facts& f, machine& box,
                      seam_context& ctx) {
  constexpr std::uint8_t lit_yes = 1;
  const bool numbers = f.data_answers != 0;
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  story_state& story = box.story();
  if (!in_data_segment(f.profile, cpu, ctx)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t ds = regs[cpu::sreg::ds];
  const std::uint16_t kind_segment = numbers ? ds : regs[cpu::sreg::ss];
  const auto kind_at = numbers
                           ? f.data_answer_is_a_key
                           : static_cast<std::uint16_t>(regs[cpu::reg16::bp] -
                                                        caller_answer_is_a_key);
  const auto answer_nothing = [&] {
    cpu.write_byte(kind_segment, kind_at, 0);
    regs.set(cpu::reg8::al, numbers ? no_such_number : no_such_letter);
    ctx.hold_for_points(false);
  };

  if (const std::optional<answered> said = take_the_answer(f, box)) {
    if (said->what == asks::answer::again && !ctx.stopping()) {
      ask(f, box, ctx, asks::asked_in_camp(story.on()), said->lit, said->was);
      return;
    }
    if (said->what == asks::answer::yes && !ctx.stopping()) {
      story.set_on(!story.on());
    }
    answer_nothing();
    return;
  }

  const std::uint16_t words = ctx.scratch(words_before);
  if (words == 0) {
    return;
  }
  ctx.set_scratch(words_before, 0);
  const std::uint8_t lit = cpu.read_byte(ds, f.profile.data_bar_highlight);
  ctx.set_scratch(mode_is_lit, lit == words ? 1 : 0);
  if (lit > words) {
    cpu.write_byte(ds, f.profile.data_bar_highlight,
                   static_cast<std::uint8_t>(lit - 1U));
  }
  ctx.hold_for_points(false);
  if (cpu.read_byte(kind_segment, kind_at) != 0) {
    return;  // a key, which the loop gives to the party
  }
  const std::uint8_t al = regs.get(cpu::reg8::al);
  if (numbers && al == words) {
    regs.set(cpu::reg8::al, static_cast<std::uint8_t>(al - 1U));
    return;
  }
  if (al != (numbers ? words - 1U : unsigned{no_such_letter})) {
    return;
  }
  if (ctx.stopping()) {
    answer_nothing();
    return;
  }
  ask(f, box, ctx, asks::asked_in_camp(story.on()), lit_yes,
      read_light(f, cpu));
}

/// One of the above on one program.
template <const story_mode_facts& F,
          void (*Do)(const story_mode_facts&, machine&, seam_context&)>
void on(machine& box, seam_context& ctx) {
  Do(F, box, ctx);
}

template <const story_mode_facts& F>
constexpr std::array<seam_point, 5> story_mode_points{
    {{.module = F.profile.aim_overlay,
      .offset = F.rolled_offset,
      .run = &temper_the_blow<F, F.rolled_target>},
     {.module = F.effects,
      .offset = F.saved_offset,
      .run = &temper_the_blow<F, saved_target>},
     {.module = resident_image,
      .offset = F.party_sets_out,
      .run = &on<F, &at_the_start>},
     {.module = F.profile.menu_overlay,
      .offset = F.bar_copied,
      .run = &on<F, &at_a_bar>},
     {.module = F.camp,
      .offset = F.alter_return,
      .run = &on<F, &at_alters_answer>}}};

constexpr std::array<seam_program_points, 8> story_mode_programs{
    {{.fingerprint = curse_of_the_azure_bonds.fingerprint,
      .points = story_mode_points<curse_story>},
     {.fingerprint = secret_of_the_silver_blades.fingerprint,
      .points = story_mode_points<secret_story>},
     {.fingerprint = pools_of_darkness.fingerprint,
      .points = story_mode_points<pools_story>},
     {.fingerprint = champions_of_krynn.fingerprint,
      .points = story_mode_points<champions_story>},
     {.fingerprint = death_knights_of_krynn.fingerprint,
      .points = story_mode_points<knights_story>},
     {.fingerprint = gateway_to_the_savage_frontier.fingerprint,
      .points = story_mode_points<gateway_story>},
     {.fingerprint = treasures_of_the_savage_frontier.fingerprint,
      .points = story_mode_points<treasures_story>},
     {.fingerprint = dark_queen::fingerprint,
      .points = dark_queen::story_mode_points}}};

constexpr seam_definition story_mode_definition{
    .id = story_mode_id,
    .about =
        "the game asks whether to halve the damage the party takes in a "
        "fight and double what it deals, and camp's Alter changes it",
    .fingerprints = story_mode_binaries,
    .points = story_mode_points<pool_of_radiance_story>,
    .programs = story_mode_programs,
    .schema = seam_schema_version};

}  // namespace

const seam_definition& story_mode_seam() noexcept {
  return story_mode_definition;
}

}  // namespace amberfolio::machine
