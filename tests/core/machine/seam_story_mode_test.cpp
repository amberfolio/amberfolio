// SPDX-License-Identifier: AGPL-3.0-only
//
// The story-mode seam (seam_story_mode.cpp), exercised through its mechanism
// and not through any program: the test lays down a fight's mode, a figure's
// record, a frame that points at it and the points of a blow, stands the
// processor on a point, takes one step and reads the points again. How a
// player chooses it is in seam_story_choice_test.cpp, and The Dark Queen of
// Krynn's own points are in seam_dark_queen_test.cpp.

#include <array>
#include <cstdint>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>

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
  std::uint16_t rolled_offset;
  std::uint16_t rolled_target;
  std::uint16_t rolled_load_word;
  std::uint16_t saved_offset;
  std::uint16_t saved_load_word;
  std::uint16_t data_points;
  bool word;
  std::uint16_t record_control;
};

void PrintTo(const program_facts& p, std::ostream* os) { *os << p.name; }

constexpr std::array<program_facts, 8> programs{{
    {.name = "pool",
     .profile = pool_of_radiance,
     .rolled_offset = 0x1717,
     .rolled_target = 0x0C,
     .rolled_load_word = 0x690,
     .saved_offset = 0x1380,
     .saved_load_word = 0xB10,
     .data_points = 0x6818,
     .word = false,
     .record_control = 0x84},
    {.name = "curse",
     .profile = curse_of_the_azure_bonds,
     .rolled_offset = 0x1802,
     .rolled_target = 0x10,
     .rolled_load_word = 0x8E0,
     .saved_offset = 0x2005,
     .saved_load_word = 0xE40,
     .data_points = 0x6FAE,
     .word = false,
     .record_control = 0xF7},
    {.name = "secret",
     .profile = secret_of_the_silver_blades,
     .rolled_offset = 0x14F4,
     .rolled_target = 0x10,
     .rolled_load_word = 0xCA0,
     .saved_offset = 0x1DD1,
     .saved_load_word = 0x1460,
     .data_points = 0x87D4,
     .word = false,
     .record_control = 0xFF},
    {.name = "pools",
     .profile = pools_of_darkness,
     .rolled_offset = 0x170E,
     .rolled_target = 0x10,
     .rolled_load_word = 0xA20,
     .saved_offset = 0x1D64,
     .saved_load_word = 0xE30,
     .data_points = 0xA7D8,
     .word = true,
     .record_control = 0x147},
    {.name = "champions",
     .profile = champions_of_krynn,
     .rolled_offset = 0x1890,
     .rolled_target = 0x10,
     .rolled_load_word = 0x890,
     .saved_offset = 0x1E00,
     .saved_load_word = 0xDC0,
     .data_points = 0x6B30,
     .word = false,
     .record_control = 0xE7},
    {.name = "knights",
     .profile = death_knights_of_krynn,
     .rolled_offset = 0x17A4,
     .rolled_target = 0x10,
     .rolled_load_word = 0x8A0,
     .saved_offset = 0x1C9B,
     .saved_load_word = 0xC60,
     .data_points = 0xBE6C,
     .word = false,
     .record_control = 0x3E},
    {.name = "gateway",
     .profile = gateway_to_the_savage_frontier,
     .rolled_offset = 0x1A64,
     .rolled_target = 0x10,
     .rolled_load_word = 0x980,
     .saved_offset = 0x23B8,
     .saved_load_word = 0xF50,
     .data_points = 0x8254,
     .word = false,
     .record_control = 0xF7},
    {.name = "treasures",
     .profile = treasures_of_the_savage_frontier,
     .rolled_offset = 0x17C5,
     .rolled_target = 0x10,
     .rolled_load_word = 0xBB0,
     .saved_offset = 0x2234,
     .saved_load_word = 0xFC0,
     .data_points = 0x9E20,
     .word = true,
     .record_control = 0x147},
}};

constexpr std::uint16_t record_segment = 0x4000;
constexpr std::uint16_t record_at = 0x0120;
constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t frame = 0x0400;
constexpr std::uint16_t overlay_segment = 0x6000;
constexpr std::uint16_t saved_target = 0x0C;

constexpr std::uint8_t a_monster = 0xA0;

class SeamStoryMode : public testing::TestWithParam<program_facts> {
 protected:
  SeamStoryMode() : box(std::make_unique<machine>(memory_layout::pc, &log)) {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(GetParam().profile.fingerprint, digest));
    box->seams().loaded(digest, image_load_segment);
    put_word(image_load_segment, GetParam().rolled_load_word, overlay_segment);
    put_word(image_load_segment, GetParam().saved_load_word, overlay_segment);
    mode(GetParam().profile.mode_combat);
  }

  void on() const {
    ASSERT_EQ(box->seams().enable("story-mode"), seam_reason::none);
    box->story().set_on(true);
  }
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
  void mode(std::uint8_t value) const {
    put(dgroup(), GetParam().profile.data_game_mode, value);
  }
  void figure(std::uint8_t side, std::uint8_t control) const {
    put(record_segment,
        static_cast<std::uint16_t>(record_at + GetParam().profile.record_side),
        side);
    put(record_segment,
        static_cast<std::uint16_t>(record_at + GetParam().record_control),
        control);
  }

  /// One step at `offset` of the overlay, with a blow of `points` in the
  /// variable and the figure `target` bytes up the frame: what is left in
  /// the variable, the byte after it included.
  [[nodiscard]] unsigned struck(std::uint16_t offset, std::uint16_t target,
                                std::uint16_t points,
                                std::uint16_t figures_segment = record_segment,
                                std::uint16_t ds = dgroup()) const {
    put_word(dgroup(), GetParam().data_points, points);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + target),
             record_at);
    put_word(stack_segment, static_cast<std::uint16_t>(frame + target + 2U),
             figures_segment);
    put(overlay_segment, offset, 0xF4);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = overlay_segment;
    r.ip = offset;
    r[cpu::sreg::ds] = ds;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::bp] = frame;
    r[cpu::reg16::sp] = frame - 0x20;
    box->step();
    const std::uint16_t at = GetParam().data_points;
    return byte(dgroup(), at) +
           (256U * byte(dgroup(), static_cast<std::uint16_t>(at + 1U)));
  }
  [[nodiscard]] unsigned rolled(std::uint16_t points) const {
    return struck(GetParam().rolled_offset, GetParam().rolled_target, points);
  }
  [[nodiscard]] unsigned saved(std::uint16_t points) const {
    return struck(GetParam().saved_offset, saved_target, points);
  }

  test::recording_diagnostics log;
  std::unique_ptr<machine> box;
};

TEST_P(SeamStoryMode, ABlowAtThePartyIsHalvedAndNeverToNothing) {
  on();
  figure(0, 0);
  EXPECT_EQ(rolled(13), 7U);
  EXPECT_EQ(saved(13), 7U);
  EXPECT_EQ(rolled(12), 6U);
  EXPECT_EQ(rolled(2), 1U);
  EXPECT_EQ(rolled(1), 1U);
  EXPECT_EQ(rolled(255), 128U);
}

TEST_P(SeamStoryMode, ABlowAtAnEnemyIsDoubledAsFarAsAByteGoes) {
  on();
  figure(1, a_monster);
  EXPECT_EQ(rolled(13), 26U);
  EXPECT_EQ(saved(13), 26U);
  EXPECT_EQ(rolled(127), 254U);
  EXPECT_EQ(rolled(128), 255U);
  EXPECT_EQ(rolled(255), 255U);
}

TEST_P(SeamStoryMode, WhoIsSpared) {
  on();
  struct figure_kind {
    std::string_view what;
    std::uint8_t side;
    std::uint8_t control;
    bool spared;
  };
  for (const figure_kind& each : {
           figure_kind{
               .what = "a member", .side = 0, .control = 0x00, .spared = true},
           figure_kind{.what = "a companion",
                       .side = 0,
                       .control = 0xA0,
                       .spared = true},
           figure_kind{.what = "a monster the party charmed",
                       .side = 0,
                       .control = 0xB2,
                       .spared = true},
           figure_kind{.what = "a member a monster charmed",
                       .side = 1,
                       .control = 0xB3,
                       .spared = true},
           figure_kind{.what = "a member the party fell out with",
                       .side = 1,
                       .control = 0x00,
                       .spared = true},
           figure_kind{.what = "a monster",
                       .side = 1,
                       .control = a_monster,
                       .spared = false},
           figure_kind{.what = "a companion turned",
                       .side = 1,
                       .control = 0xB2,
                       .spared = false},
       }) {
    figure(each.side, each.control);
    EXPECT_EQ(rolled(10), each.spared ? 5U : 20U) << each.what;
    EXPECT_EQ(saved(10), each.spared ? 5U : 20U) << each.what;
  }
}

TEST_P(SeamStoryMode, AWordPastAByteIsNotMadeLess) {
  if (!GetParam().word) {
    return;  // the points are a byte, and there is none past it
  }
  on();
  figure(1, a_monster);
  EXPECT_EQ(rolled(300), 300U);
  EXPECT_EQ(rolled(0xFFFF), 0xFFFFU);
  figure(0, 0);
  EXPECT_EQ(rolled(300), 150U);
  EXPECT_EQ(rolled(0xFFFF), 0xFFFFU);
}

TEST_P(SeamStoryMode, AMissAndASavedBlowStayNothing) {
  on();
  figure(1, a_monster);
  EXPECT_EQ(rolled(0), 0U);
  EXPECT_EQ(saved(0), 0U);
}

TEST_P(SeamStoryMode, OutsideAFightNothingIsTouched) {
  on();
  figure(0, 0);
  mode(GetParam().profile.mode_adventure);
  EXPECT_EQ(saved(13), 13U);
  mode(GetParam().profile.mode_camp);
  EXPECT_EQ(saved(13), 13U);
}

TEST_P(SeamStoryMode, UntilAPlayerChoosesItTheGameIsTheRegularOne) {
  on();
  box->story().clear();
  figure(0, 0);
  EXPECT_EQ(rolled(13), 13U);
  EXPECT_EQ(saved(13), 13U);
}

TEST_P(SeamStoryMode, OffItIsNotThere) {
  box->story().set_on(true);
  figure(0, 0);
  EXPECT_EQ(rolled(13), 13U);
  EXPECT_EQ(saved(13), 13U);
}

TEST_P(SeamStoryMode, SwitchedOffInAFightItIsGoneAtOnce) {
  on();
  figure(0, 0);
  EXPECT_EQ(rolled(13), 7U);
  EXPECT_EQ(box->seams().disable("story-mode"), seam_reason::none);
  EXPECT_EQ(rolled(13), 13U);
}

TEST_P(SeamStoryMode, AFrameThatIsNotTheProgramsIsLeftAlone) {
  on();
  figure(0, 0);
  const auto at = GetParam().rolled_offset;
  const auto target = GetParam().rolled_target;
  EXPECT_EQ(struck(at, target, 13, 0), 13U);
  EXPECT_EQ(struck(at, target, 13, 0xA000), 13U);
  EXPECT_EQ(struck(at, target, 13, record_segment, 0x1234), 13U);
}

TEST_P(SeamStoryMode, WithNoneOfItsCodeLoadedItWaits) {
  on();
  figure(0, 0);
  put_word(image_load_segment, GetParam().rolled_load_word, 0);
  put_word(image_load_segment, GetParam().saved_load_word, 0);
  EXPECT_EQ(rolled(13), 13U);
  EXPECT_EQ(saved(13), 13U);
}

INSTANTIATE_TEST_SUITE_P(Programs, SeamStoryMode, testing::ValuesIn(programs),
                         [](const auto& at) {
                           return std::string(at.param.name);
                         });

}  // namespace
}  // namespace amberfolio::machine
