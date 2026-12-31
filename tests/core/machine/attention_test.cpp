// SPDX-License-Identifier: AGPL-3.0-only
//
// What a fast-forwarding host asks (machine/attention.h, #695): the fight,
// by each program's own mode and whatever seams are on, and that asking
// changes nothing. The held line is `message-pause`'s to note, so its two
// suites hold that half (SeamMessagePause.*, DarkQueenMessagePause.*).

#include "amberfolio/machine/attention.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/state.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

/// Where each program keeps its mode: the data segment, as paragraphs from
/// the image, and the byte in it. Restated and not read out of the profiles.
struct mode_at {
  std::string_view fingerprint;
  std::uint16_t paragraph;
  std::uint16_t offset;
};

/// In the edition table's order.
constexpr std::uint8_t mode_adventure = 4;
constexpr std::uint8_t mode_combat = 5;

/// The two modes of the program at `where`: one lower on the Savage Frontier
/// games, which have no mode for travelling.
std::uint8_t adventure_of(const mode_at& where) {
  return where.fingerprint == gateway_to_the_savage_frontier.fingerprint
             ? mode_adventure - 1
             : mode_adventure;
}
std::uint8_t combat_of(const mode_at& where) {
  return where.fingerprint == gateway_to_the_savage_frontier.fingerprint
             ? mode_combat - 1
             : mode_combat;
}

struct loaded {
  explicit loaded(std::string_view fingerprint)
      : box(std::make_unique<machine>(memory_layout::pc)) {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(fingerprint, digest));
    box->seams().loaded(digest, image_load_segment);
  }
  void put(const mode_at& where, std::uint8_t mode) const {
    box->memory().ram()[cpu::physical_address(
        static_cast<std::uint16_t>(image_load_segment + where.paragraph),
        where.offset)] = mode;
  }
  std::unique_ptr<machine> box;
};

constexpr std::array places{
    mode_at{.fingerprint = pool_of_radiance.fingerprint,
            .paragraph = 0xC7C,
            .offset = 0x49F3},
    mode_at{.fingerprint = curse_of_the_azure_bonds.fingerprint,
            .paragraph = curse_of_the_azure_bonds.dgroup_paragraphs,
            .offset = 0x4FD3},
    mode_at{.fingerprint = secret_of_the_silver_blades.fingerprint,
            .paragraph = secret_of_the_silver_blades.dgroup_paragraphs,
            .offset = 0x67E7},
    mode_at{.fingerprint = pools_of_darkness.fingerprint,
            .paragraph = pools_of_darkness.dgroup_paragraphs,
            .offset = 0x880C},
    mode_at{.fingerprint = champions_of_krynn.fingerprint,
            .paragraph = champions_of_krynn.dgroup_paragraphs,
            .offset = champions_of_krynn.data_game_mode},
    mode_at{.fingerprint = death_knights_of_krynn.fingerprint,
            .paragraph = 0xBCE,
            .offset = 0x8C4E},
    mode_at{.fingerprint = gateway_to_the_savage_frontier.fingerprint,
            .paragraph = 0x4C7,
            .offset = 0x5D8A},
    mode_at{.fingerprint = treasures_of_the_savage_frontier.fingerprint,
            .paragraph = 0xC3E,
            .offset = 0x7E24},
};

TEST(Attention, AFightIsKnownWithEverySeamOff) {
  for (const mode_at& where : places) {
    const loaded r(where.fingerprint);
    r.put(where, adventure_of(where));
    EXPECT_EQ(attention_now(*r.box), attention::none) << where.fingerprint;
    r.put(where, combat_of(where));
    EXPECT_EQ(attention_now(*r.box), attention::fight) << where.fingerprint;
  }
}

TEST(Attention, EveryProgramThisBuildKnowsHasAnAnswer) {
  // The Dark Queen of Krynn's mode is a word of its own, and The Candle
  // Tithe's is in a block that says what it is.
  EXPECT_EQ(known_editions().size(), places.size() + 2);
  const edition* const last_krynn = find_edition_by_word("queen");
  ASSERT_NE(last_krynn, nullptr);
  const mode_at queen{.fingerprint = last_krynn->fingerprint,
                      .paragraph = 0x322E,
                      .offset = 0xAE57};
  const loaded r(queen.fingerprint);
  r.put(queen, mode_combat);
  EXPECT_EQ(attention_now(*r.box), attention::fight);
  const edition* const tithe = find_edition_by_word("tithe");
  ASSERT_NE(tithe, nullptr);
  constexpr std::string_view signature = "AFTITHE";
  constexpr std::uint8_t tithe_fighting = 3;
  const loaded demo(tithe->fingerprint);
  const auto block = [&demo, tithe](std::uint16_t offset, std::uint8_t value) {
    demo.put(
        {.fingerprint = tithe->fingerprint, .paragraph = 0, .offset = offset},
        value);
  };
  block(0x10, tithe_fighting);
  EXPECT_EQ(attention_now(*demo.box), attention::none) << "no signature";
  std::uint16_t at = 0;
  for (const char letter : signature) {
    block(at++, static_cast<std::uint8_t>(letter));
  }
  block(0x08, 1);
  EXPECT_EQ(attention_now(*demo.box), attention::fight);
  block(0x10, 1);
  EXPECT_EQ(attention_now(*demo.box), attention::none);
}

TEST(Attention, NothingIsSaidOfAProgramNobodyKnows) {
  const auto empty = std::make_unique<machine>(memory_layout::pc);
  EXPECT_EQ(attention_now(*empty), attention::none);
  const loaded stranger(
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
  stranger.put(places[0], mode_combat);
  EXPECT_EQ(attention_now(*stranger.box), attention::none);
}

TEST(Attention, AskingIsNotDoing) {
  const loaded r(places[0].fingerprint);
  r.put(places[0], mode_combat);
  const state_hashes before = hash_state(*r.box);
  static_cast<void>(attention_now(*r.box));
  EXPECT_EQ(hash_state(*r.box), before);
}

}  // namespace
}  // namespace amberfolio::machine
