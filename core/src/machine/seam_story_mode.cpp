// SPDX-License-Identifier: AGPL-3.0-only
//
// The story-mode seam: in a fight the party takes half the damage and its
// enemies take twice it, for a player who is there for the story.
//
//
// What the programs do, stated as facts
// -------------------------------------
//
// Six of the seven share this, at addresses of their own; The Dark Queen of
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
//
// What the seam does
// ------------------
//
// It writes the variable, once a blow, where the points are final and
// nothing has read them: at the instruction after the roll, and in the
// effect routine where its ways through the saving throw meet. The line,
// the hit points and whatever a blow brings with it then all go by the
// same number, and the program does the rest itself. It keeps nothing, and
// writes to no character.
//
// Nothing outside a fight is touched, and nothing that is not points: a
// hold, a charm, a poison, a gaze that turns to stone and a drained level
// are what they were. Nor is the blow that slays a helpless figure.

#include <array>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "seam_builtin.h"
#include "seam_dark_queen.h"
#include "story_mode.h"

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
};

/// Where in the effect routine's frame its target is, in all six.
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
    .record_control = 0x84};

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
    .record_control = 0xF7};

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
    .record_control = 0xFF};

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
    .record_control = 0x147};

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
    .record_control = 0xE7};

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
    .record_control = 0x3E};

constexpr auto story_mode_binaries = dark_queen::and_this_program(
    fingerprints_of(std::array{&pool_of_radiance, &curse_of_the_azure_bonds,
                               &secret_of_the_silver_blades, &pools_of_darkness,
                               &champions_of_krynn, &death_knights_of_krynn}));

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

template <const story_mode_facts& F>
constexpr std::array<seam_point, 2> story_mode_points{
    {{.module = F.profile.aim_overlay,
      .offset = F.rolled_offset,
      .run = &temper_the_blow<F, F.rolled_target>},
     {.module = F.effects,
      .offset = F.saved_offset,
      .run = &temper_the_blow<F, saved_target>}}};

constexpr std::array<seam_program_points, 6> story_mode_programs{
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
     {.fingerprint = dark_queen::fingerprint,
      .points = dark_queen::story_mode_points}}};

constexpr seam_definition story_mode_definition{
    .id = story_mode_id,
    .about = "in a fight the party takes half damage and deals double",
    .fingerprints = story_mode_binaries,
    .points = story_mode_points<pool_of_radiance_story>,
    .programs = story_mode_programs,
    .schema = seam_schema_version};

}  // namespace

const seam_definition& story_mode_seam() noexcept {
  return story_mode_definition;
}

}  // namespace amberfolio::machine
