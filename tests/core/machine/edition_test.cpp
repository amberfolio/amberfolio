// SPDX-License-Identifier: AGPL-3.0-only
//
// The edition table (edition.h, M4-F1 #95): a fingerprint the build
// knows answers a name, one it does not answers "unrecognized", and the
// two hex helpers every fact table compares through refuse anything that
// is not exactly sixty-four hex characters.

#include "amberfolio/machine/edition.h"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

/// The baseline's own fingerprint, read out of the table rather than
/// pasted: what is under test is the lookup, not the value.
[[nodiscard]] const edition& baseline() {
  const std::span<const edition> table = known_editions();
  EXPECT_FALSE(table.empty());
  return table.front();
}

TEST(EditionTable, KnowsTheBaselineByItsFingerprint) {
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(baseline().fingerprint, digest));

  const edition* found = find_edition(digest);
  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->name, baseline().name);
  EXPECT_FALSE(found->name.empty());
}

TEST(EditionTable, AnswersUnrecognizedForAnythingElse) {
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(baseline().fingerprint, digest));
  digest.bytes[31] = static_cast<std::uint8_t>(digest.bytes[31] ^ 0x01U);

  EXPECT_EQ(find_edition(digest), nullptr);
  EXPECT_EQ(find_edition(sha256_digest{}), nullptr);
}

TEST(EditionTable, EveryEntryHasAWellFormedFingerprintAndAName) {
  for (const edition& known : known_editions()) {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(known.fingerprint, digest))
        << "not sixty-four hex characters: " << known.fingerprint;
    EXPECT_FALSE(known.name.empty());
  }
}

TEST(EditionTable, KnowsCurseByItsFingerprint) {
  // The Steam release's START.EXE, v1.3 (PLAN.md §7, M9).
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(
      "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd",
      digest));
  const edition* found = find_edition(digest);
  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->name, "Curse of the Azure Bonds (START.EXE)");
  EXPECT_EQ(found->configuration.file, "CURSE.CFG");
  EXPECT_EQ(found->configuration.sound_line, 2U);
  EXPECT_EQ(found->configuration.save_line, 3U);
}

TEST(EditionTable, KnowsSecretOfTheSilverBladesByItsFingerprint) {
  // The Steam release's START.EXE, version 1.30 (PLAN.md §7, M10). Its
  // file has a line the other two do not, the alternate input on the
  // third, so the save directory is on the fourth again.
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(
      "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e",
      digest));
  const edition* found = find_edition(digest);
  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->name, "Secret of the Silver Blades (START.EXE)");
  EXPECT_EQ(found->configuration.file, "BLADES.CFG");
  EXPECT_EQ(found->configuration.sound_line, 2U);
  EXPECT_EQ(found->configuration.save_line, 4U);
}

TEST(EditionTable, EachProgramSaysWhichSoundDevicesItsSetupOffers) {
  // The speaker, the Tandy chip and silence for the first two, and an
  // AdLib card as well for the third (#616). Tandy is among those of
  // every program this machine chooses for, which is what it chooses. The
  // fourth's setup numbers its devices and names a driver beside the
  // program for each, so it starts on what its own file says.
  const std::span<const edition> table = known_editions();
  ASSERT_EQ(table.size(), 10U);
  EXPECT_EQ(table[0].configuration.sounds, "PTS");
  EXPECT_EQ(table[1].configuration.sounds, "PTS");
  EXPECT_EQ(table[2].configuration.sounds, "ATPS");
  EXPECT_EQ(table[3].configuration.sounds, "123456");
  EXPECT_EQ(table[3].configuration.sound_line, 0U);
  // The first two Krynn games' setups offer what the third's does. The
  // last keeps its choice in a file that is not lines.
  EXPECT_EQ(table[4].configuration.sounds, "ATPS");
  EXPECT_EQ(table[5].configuration.sounds, "ATPS");
  EXPECT_EQ(table[6].configuration.sounds, "");
  EXPECT_EQ(table[6].configuration.sound_line, 0U);
  // Gateway to the Savage Frontier's is in the batch file that starts it,
  // and Treasures of the Savage Frontier's is Pools of Darkness'.
  EXPECT_EQ(table[7].configuration.sounds, "");
  EXPECT_EQ(table[7].configuration.sound_line, 0U);
  EXPECT_EQ(table[8].configuration.sounds, "123456");
  EXPECT_EQ(table[8].configuration.sound_line, 0U);
  // And one keeps no choice anywhere: it reads no file.
  EXPECT_FALSE(table[9].configured());
  EXPECT_EQ(table[9].configuration.sound_line, 0U);
  for (const edition& known : table) {
    if (known.configuration.sound_line == 0) {
      continue;
    }
    EXPECT_NE(known.configuration.sounds.find('T'), std::string_view::npos)
        << known.name;
  }
}

TEST(EditionTable, EveryProgramStartsOnAMachineItIsAtEaseOn) {
  for (const edition& known : known_editions()) {
    const bool later = known.word == "pools" || known.word == "champions" ||
                       known.word == "knights" || known.word == "queen" ||
                       known.word == "gateway" || known.word == "treasures" ||
                       known.word == "tithe";
    EXPECT_EQ(known.speed, later ? speed_preset::pc_386 : speed_preset::pc_xt)
        << known.name;
  }
}

TEST(EditionTable, EachProgramReadsAConfigurationFileOfItsOwn) {
  // The baseline's layout, unchanged: sound on line 2, saves on line 4.
  EXPECT_EQ(baseline().configuration.file, "POOL.CFG");
  EXPECT_EQ(baseline().configuration.sound_line, 2U);
  EXPECT_EQ(baseline().configuration.save_line, 4U);

  // No two programs read one name, so a file's name says whose it is.
  const std::span<const edition> table = known_editions();
  for (std::size_t i = 0; i < table.size(); ++i) {
    const launcher_configuration& mine = table[i].configuration;
    EXPECT_FALSE(table[i].word.empty()) << table[i].name;
    if (!table[i].configured()) {
      continue;  // below
    }
    EXPECT_EQ(mine.sound_line == 0, !table[i].launcher.empty())
        << table[i].name;
    // Where it saves is on a line, or at an offset with a directory under
    // it, and never both.
    EXPECT_NE(mine.save_line == 0, mine.save_at == 0) << table[i].name;
    EXPECT_EQ(mine.save_at == 0, mine.save_under.empty()) << table[i].name;
    if (mine.save_line != 0) {
      EXPECT_NE(mine.sound_line, mine.save_line) << table[i].name;
    }
    EXPECT_EQ(find_configuration(mine.file), &mine) << table[i].name;
    for (std::size_t j = i + 1; j < table.size(); ++j) {
      EXPECT_NE(mine.file, table[j].configuration.file);
      EXPECT_NE(table[i].word, table[j].word);
    }
  }
  EXPECT_EQ(find_configuration("OTHER.CFG"), nullptr);
  EXPECT_EQ(find_configuration("pool.cfg"), nullptr) << "names are upper case";
}

TEST(EditionTable, AProgramMayReadNoConfigurationFileAndHaveNoLauncher) {
  const edition* const tithe = find_edition_by_word("tithe");
  ASSERT_NE(tithe, nullptr);
  EXPECT_EQ(tithe->name, "The Candle Tithe");
  EXPECT_FALSE(tithe->configured());
  EXPECT_TRUE(tithe->launcher.empty());
  EXPECT_TRUE(tithe->sound_blaster);
  EXPECT_EQ(tithe->speed, speed_preset::pc_386);
  // So there is no line and no offset to look at, and a file with no name
  // is nobody's.
  EXPECT_EQ(tithe->configuration.save_line, 0U);
  EXPECT_EQ(tithe->configuration.save_at, 0U);
  EXPECT_EQ(find_configuration(""), nullptr);
}

TEST(EditionTable, OnlyAProgramKnownToHaveNoUseForTheRightButtonLosesIt) {
  for (const edition& known : known_editions()) {
    EXPECT_EQ(known.right_button, known.word != "tithe") << known.name;
  }
}

TEST(EditionTable, AWordNamesItsEditionAndNothingElseDoes) {
  for (const edition& known : known_editions()) {
    EXPECT_EQ(find_edition_by_word(known.word), &known) << known.word;
  }
  EXPECT_EQ(find_edition_by_word(""), nullptr);
  EXPECT_EQ(find_edition_by_word("POOL"), nullptr);
  EXPECT_EQ(find_edition_by_word("poo"), nullptr);
  EXPECT_EQ(find_edition_by_word(baseline().name), nullptr);
}

// --- The hex helpers -----------------------------------------------------

TEST(DigestText, RoundTripsThroughFormatHex) {
  sha256_digest digest;
  for (std::size_t i = 0; i < sha256_digest::byte_length; ++i) {
    digest.bytes[i] = static_cast<std::uint8_t>(i * 7 + 3);
  }
  std::array<char, sha256_digest::text_length + 1> text{};
  ASSERT_EQ(format_hex(digest, text), sha256_digest::text_length);

  EXPECT_TRUE(digest_is(digest, std::string_view(text.data())));
  sha256_digest parsed;
  ASSERT_TRUE(parse_digest(std::string_view(text.data()), parsed));
  EXPECT_EQ(parsed, digest);

  for (const std::size_t at :
       {std::size_t{0}, sha256_digest::text_length - 1}) {
    std::string other(text.data());
    other[at] = other[at] == '0' ? '1' : '0';
    EXPECT_FALSE(digest_is(digest, other)) << "one digit away, at " << at;
  }
  EXPECT_FALSE(digest_is(digest, std::string_view(text.data(), 63)));
}

TEST(DigestText, AcceptsEitherCaseAndNothingElse) {
  const std::string lower(64, 'a');
  std::string upper(64, 'A');
  sha256_digest from_lower;
  sha256_digest from_upper;
  ASSERT_TRUE(parse_digest(lower, from_lower));
  ASSERT_TRUE(parse_digest(upper, from_upper));
  EXPECT_EQ(from_lower, from_upper);

  sha256_digest scratch;
  EXPECT_FALSE(parse_digest(std::string(63, 'a'), scratch))
      << "one short is not a fingerprint";
  EXPECT_FALSE(parse_digest(std::string(65, 'a'), scratch))
      << "one long is not one either";
  std::string with_g(64, 'a');
  with_g[10] = 'g';
  EXPECT_FALSE(parse_digest(with_g, scratch)) << "g is not hex";
  EXPECT_FALSE(digest_is(from_lower, with_g));
}

}  // namespace
}  // namespace amberfolio::machine
