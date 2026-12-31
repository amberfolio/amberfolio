// SPDX-License-Identifier: AGPL-3.0-only
//
// The save-layer table (save_layer.h, #208): the layer is found by the
// program's fingerprint the way a seam's addresses are, every row is
// well formed, and a path is read against it — the slot letter and the
// member index out of the name, a game file answering no row at all.
//
// What no test here does is claim the table is *right*. That is a fact
// about a program nothing in this repository may run (CLAUDE.md), and it
// was gathered by watching a real copy write its files; `docs/hosts.md`
// §6 has those runs. What is testable here is that the table is
// self-consistent and that the matcher reads it the way the patterns are
// written.

#include "amberfolio/machine/save_layer.h"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/memory_vfs.h"
#include "amberfolio/machine/vfs.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

/// The baseline's digest, read out of the edition table rather than
/// pasted: what is under test is the lookup, not the value.
[[nodiscard]] sha256_digest baseline_digest() {
  const std::span<const edition> editions = known_editions();
  EXPECT_FALSE(editions.empty());
  sha256_digest digest;
  EXPECT_TRUE(parse_digest(editions.front().fingerprint, digest));
  return digest;
}

[[nodiscard]] const save_layer& baseline() {
  const save_layer* layer = save_layer_for(baseline_digest());
  EXPECT_NE(layer, nullptr);
  return *layer;
}

/// A path as a host would hand one over, through the one canonicalizer
/// (#146) so a test cannot spell a name the machine could not.
[[nodiscard]] dos_path path_of(std::string_view text) {
  const vfs_result<dos_path> where =
      canonicalize_host_path({text.data(), text.size()});
  EXPECT_TRUE(where.ok()) << "not a path: " << text;
  return where.ok() ? where.value : dos_path{};
}

/// The archive release's layout: started at the root, saving in `\SAVE`.
[[nodiscard]] save_layer_places at_root() {
  return {.save_directory = path_of("SAVE"), .current_directory = {}};
}

/// A copy started in `\POOLRAD` that saves beside its game files.
[[nodiscard]] save_layer_places beside() {
  return {.save_directory = path_of("POOLRAD"),
          .current_directory = path_of("POOLRAD")};
}

/// A copy started in `\POOLRAD` that saves one directory further down.
[[nodiscard]] save_layer_places below() {
  return {.save_directory = path_of("POOLRAD\\SAVE"),
          .current_directory = path_of("POOLRAD")};
}

[[nodiscard]] save_layer_row match(
    std::string_view text, const save_layer_places& places = at_root()) {
  return match_save_file(baseline(), places, path_of(text));
}

// --- Finding a layer -----------------------------------------------------

TEST(SaveLayer, IsKeyedOnTheProgramTheWayASeamIs) {
  const save_layer* layer = save_layer_for(baseline_digest());
  ASSERT_NE(layer, nullptr);
  EXPECT_EQ(layer->fingerprint, known_editions().front().fingerprint);
  EXPECT_FALSE(layer->files.empty());
  EXPECT_FALSE(layer->slots.empty());
  EXPECT_GT(layer->members, 0);
}

TEST(SaveLayer, AnswersNullForAProgramItHasNoTableFor) {
  sha256_digest digest = baseline_digest();
  digest.bytes[31] = static_cast<std::uint8_t>(digest.bytes[31] ^ 0x01U);

  EXPECT_EQ(save_layer_for(digest), nullptr);
  EXPECT_EQ(save_layer_for(sha256_digest{}), nullptr);
}

TEST(SaveLayer, TheConfigurationRowIsTheFileItsProgramReads) {
  // One fact, two places that must agree: the edition says which file
  // its program reads (edition.h), and the layer names that file as the
  // program's.
  for (const edition& known : known_editions()) {
    sha256_digest digest;
    ASSERT_TRUE(parse_digest(known.fingerprint, digest));
    const save_layer* layer = save_layer_for(digest);
    if (layer == nullptr) {
      continue;
    }
    std::size_t configs = 0;
    for (const save_file& row : layer->files) {
      if (row.kind == save_file_kind::config) {
        ++configs;
        EXPECT_EQ(row.pattern, known.configuration.file) << known.name;
      }
    }
    EXPECT_EQ(configs, 1U) << known.name;
  }
}

TEST(SaveLayer, CursesSlotIsItsRecordsAndTheirEffects) {
  // Watched on the Steam copy (#554): a save to slot C writes these.
  sha256_digest curse;
  ASSERT_TRUE(parse_digest(
      "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd",
      curse));
  const save_layer* layer = save_layer_for(curse);
  ASSERT_NE(layer, nullptr);
  const save_layer_places steam{.save_directory = path_of("CURSE\\SAVE"),
                                .current_directory = path_of("CURSE")};
  const auto row = [&](std::string_view path) {
    return match_save_file(*layer, steam, path_of(path));
  };
  EXPECT_EQ(row("CURSE\\SAVE\\SAVGAMC.DAT").file->kind, save_file_kind::slot);
  EXPECT_EQ(row("CURSE\\SAVE\\SAVGAMC.DAT").slot, 'C');
  const save_layer_row member = row("CURSE\\SAVE\\CHRDATC4.FX");
  ASSERT_NE(member.file, nullptr);
  EXPECT_EQ(member.file->kind, save_file_kind::member);
  EXPECT_EQ(member.member, 4);
  EXPECT_EQ(row("CURSE\\SAVE\\CHRDATC4.SAV").file->kind,
            save_file_kind::member);
  EXPECT_EQ(row("CURSE\\SAVE\\CHRDATC4.SWG").file->kind,
            save_file_kind::member);
  EXPECT_EQ(row("CURSE\\SAVE\\HERO.GUY").file->kind, save_file_kind::character);
  EXPECT_EQ(row("CURSE\\CURSE.CFG").file->kind, save_file_kind::config);
  EXPECT_EQ(row("CURSE\\SAVE\\AFMAPC.DAT").file->kind, save_file_kind::sidecar);
  // Pool of Radiance's names are not Curse's.
  EXPECT_EQ(row("CURSE\\SAVE\\CHRDATC4.ITM").file, nullptr);
  EXPECT_EQ(row("CURSE\\SAVE\\CHARLIST.TXT").file, nullptr);
  EXPECT_EQ(row("CURSE\\GAME.OVR").file, nullptr);
}

TEST(SaveLayer, SecretsSlotIsItsRecordsAndTheirEffects) {
  // Watched on the Steam copy (#606): a save to slot C writes these.
  sha256_digest secret;
  ASSERT_TRUE(parse_digest(
      "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e",
      secret));
  const save_layer* layer = save_layer_for(secret);
  ASSERT_NE(layer, nullptr);
  const save_layer_places steam{.save_directory = path_of("SECRET\\SAVE"),
                                .current_directory = path_of("SECRET")};
  const auto row = [&](std::string_view path) {
    return match_save_file(*layer, steam, path_of(path));
  };
  EXPECT_EQ(row("SECRET\\SAVE\\SAVGAMC.DAT").file->kind, save_file_kind::slot);
  EXPECT_EQ(row("SECRET\\SAVE\\SAVGAMC.DAT").slot, 'C');
  const save_layer_row member = row("SECRET\\SAVE\\CHRDATC4.SFX");
  ASSERT_NE(member.file, nullptr);
  EXPECT_EQ(member.file->kind, save_file_kind::member);
  EXPECT_EQ(member.slot, 'C');
  EXPECT_EQ(member.member, 4);
  EXPECT_EQ(row("SECRET\\SAVE\\CHRDATC4.SAV").file->kind,
            save_file_kind::member);
  EXPECT_EQ(row("SECRET\\BLADES.CFG").file->kind, save_file_kind::config);
  // The automap's sidecar (#609), beside the slot it was written with.
  const save_layer_row map = row("SECRET\\SAVE\\AFMAPC.DAT");
  ASSERT_NE(map.file, nullptr);
  EXPECT_EQ(map.file->kind, save_file_kind::sidecar);
  EXPECT_EQ(map.slot, 'C');
  // The town's vault (#608): one file beside the saves, no slot's own.
  const save_layer_row vault = row("SECRET\\SAVE\\VAULT.DAT");
  ASSERT_NE(vault.file, nullptr);
  EXPECT_EQ(vault.file->kind, save_file_kind::vault);
  EXPECT_EQ(vault.slot, 0);
  // What a member carries, written once the member carries something
  // (#608), and the member's own row and not a kept character's.
  const save_layer_row carried = row("SECRET\\SAVE\\CHRDATC1.STF");
  ASSERT_NE(carried.file, nullptr);
  EXPECT_EQ(carried.file->kind, save_file_kind::member);
  EXPECT_EQ(carried.slot, 'C');
  EXPECT_EQ(carried.member, 1);
  // A member removed from the party is kept under its own name, with
  // what it carries and its effects beside it.
  EXPECT_EQ(row("SECRET\\SAVE\\HERO.WHO").file->kind,
            save_file_kind::character);
  EXPECT_EQ(row("SECRET\\SAVE\\HERO.STF").file->kind,
            save_file_kind::character);
  EXPECT_EQ(row("SECRET\\SAVE\\HERO.SFX").file->kind,
            save_file_kind::character);
  // The journal's read log, slot C's (#609), beside the automap's.
  const save_layer_row seen = row("SECRET\\SAVE\\AFSEENC.DAT");
  ASSERT_NE(seen.file, nullptr);
  EXPECT_EQ(seen.file->kind, save_file_kind::sidecar);
  EXPECT_EQ(seen.slot, 'C');
  // The other two programs' names are not this one's.
  EXPECT_EQ(row("SECRET\\SAVE\\HERO.GUY").file, nullptr);
  EXPECT_EQ(row("SECRET\\SAVE\\CHRDATC4.SWG").file, nullptr);
  EXPECT_EQ(row("SECRET\\SAVE\\CHRDATC4.FX").file, nullptr);
  EXPECT_EQ(row("SECRET\\SAVE\\CHRDATC4.ITM").file, nullptr);
  EXPECT_EQ(row("SECRET\\SAVE\\CHARLIST.TXT").file, nullptr);
  EXPECT_EQ(row("SECRET\\SAVE\\BLADES.CFG").file, nullptr);
  EXPECT_EQ(row("SECRET\\GAME.OVR").file, nullptr);
}

TEST(SaveLayer, TheLaterGamesKeepTheirMembersInFilesOfTheirOwnNames) {
  struct expected {
    std::string_view word;
    std::string_view directory;
    std::string_view slot;
    std::string_view member;
    std::string_view character;
    std::string_view config;
  };
  constexpr std::array<expected, 5> programs{{
      {.word = "champions",
       .directory = "COK",
       .slot = "SAVGAMC.DAT",
       .member = "CHRDATC4.SAV",
       .character = "HERO.WHO",
       .config = "KRYNN.CFG"},
      {.word = "knights",
       .directory = "DKK",
       .slot = "SAVGAMC.PTY",
       .member = "CHRDATC4.GAM",
       .character = "HERO.PC",
       .config = "DKK.CFG"},
      // The party is in the slot's own file, and the settings are one
      // directory down from the program.
      {.word = "queen",
       .directory = "DQK",
       .slot = "SAVGAMC.QSV",
       .member = "",
       .character = "HERO.QCH",
       .config = "DISK1\\DQK.CFG"},
      {.word = "gateway",
       .directory = "GATEWAY",
       .slot = "SAVGAMC.DAT",
       .member = "CHRDATC4.SWG",
       .character = "HERO.GUY",
       .config = "GAME.CFG"},
      {.word = "treasures",
       .directory = "TREASURE",
       .slot = "SAVGAMC.PTY",
       .member = "CHRDATC4.THG",
       .character = "HERO.PC",
       .config = "TREASURE.CFG"},
  }};
  for (const expected& program : programs) {
    const save_layer* layer = nullptr;
    for (const edition& known : known_editions()) {
      sha256_digest digest;
      if (known.word == program.word &&
          parse_digest(known.fingerprint, digest)) {
        layer = save_layer_for(digest);
      }
    }
    ASSERT_NE(layer, nullptr) << program.word;
    const std::string home(program.directory);
    const std::string saves = home + "\\SAVE";
    const save_layer_places places{.save_directory = path_of(saves),
                                   .current_directory = path_of(home)};
    const auto row = [&](const std::string& where, std::string_view leaf) {
      return match_save_file(*layer, places,
                             path_of(where + "\\" + std::string(leaf)));
    };
    const save_layer_row slot = row(saves, program.slot);
    ASSERT_NE(slot.file, nullptr) << program.word;
    EXPECT_EQ(slot.file->kind, save_file_kind::slot) << program.word;
    EXPECT_EQ(slot.slot, 'C') << program.word;
    if (!program.member.empty()) {
      const save_layer_row member = row(saves, program.member);
      ASSERT_NE(member.file, nullptr) << program.word;
      EXPECT_EQ(member.file->kind, save_file_kind::member) << program.word;
      EXPECT_EQ(member.member, 4) << program.word;
    }
    const save_layer_row character = row(saves, program.character);
    ASSERT_NE(character.file, nullptr) << program.word;
    EXPECT_EQ(character.file->kind, save_file_kind::character) << program.word;
    const save_layer_row config = row(home, program.config);
    ASSERT_NE(config.file, nullptr) << program.word;
    EXPECT_EQ(config.file->kind, save_file_kind::config) << program.word;
    // Nowhere else, and nothing of the game's own.
    EXPECT_EQ(row(home, program.slot).file, nullptr) << program.word;
    EXPECT_EQ(row(saves + "\\DEEPER", program.slot).file, nullptr)
        << program.word;
    EXPECT_EQ(row(home, "GAME.OVR").file, nullptr) << program.word;
  }
}

TEST(SaveLayer, GatewayKeepsASlotsVaultUnderTheSlotsLetterAlone) {
  sha256_digest digest;
  ASSERT_TRUE(
      parse_digest(find_edition_by_word("gateway")->fingerprint, digest));
  const save_layer* layer = save_layer_for(digest);
  ASSERT_NE(layer, nullptr);
  const save_layer_places places{.save_directory = path_of("GATEWAY\\SAVE"),
                                 .current_directory = path_of("GATEWAY")};
  const save_layer_row kept =
      match_save_file(*layer, places, path_of("GATEWAY\\SAVE\\VAULT.C"));
  ASSERT_NE(kept.file, nullptr);
  EXPECT_EQ(kept.file->kind, save_file_kind::vault);
  EXPECT_EQ(kept.slot, 'C');
  const save_layer_row playing =
      match_save_file(*layer, places, path_of("GATEWAY\\SAVE\\VAULT.DAT"));
  ASSERT_NE(playing.file, nullptr);
  EXPECT_EQ(playing.file->kind, save_file_kind::vault);
  EXPECT_EQ(playing.slot, 0);
}

// --- The rows ------------------------------------------------------------

TEST(SaveLayer, EveryRowIsWellFormed) {
  for (const save_file& row : baseline().files) {
    EXPECT_FALSE(row.pattern.empty());
    EXPECT_FALSE(row.about.empty());
    EXPECT_NE(save_file_kind_name(row.kind), nullptr);
    // A row that is not part of a slot cannot be required by one.
    if (row.pattern.find("<S>") == std::string_view::npos) {
      EXPECT_FALSE(row.required) << row.pattern;
    }
  }
}

TEST(SaveLayer, EveryPatternIsAPathOnceItsPlaceholdersAreFilledIn) {
  const save_layer& layer = baseline();
  for (const save_file& row : layer.files) {
    std::string spelled(row.pattern);
    for (std::string::size_type at = spelled.find("<S>");
         at != std::string::npos; at = spelled.find("<S>")) {
      spelled.replace(at, 3, 1, layer.slots.front());
    }
    for (std::string::size_type at = spelled.find("<N>");
         at != std::string::npos; at = spelled.find("<N>")) {
      spelled.replace(at, 3, 1, '1');
    }
    for (std::string::size_type at = spelled.find("<NAME>");
         at != std::string::npos; at = spelled.find("<NAME>")) {
      spelled.replace(at, 6, "EVOKER");
    }
    const vfs_result<dos_path> where =
        canonicalize_host_path({spelled.data(), spelled.size()});
    EXPECT_TRUE(where.ok()) << row.pattern << " spells " << spelled;
  }
}

TEST(SaveLayer, KindsHaveTheirOwnSpellings) {
  EXPECT_STREQ(save_file_kind_name(save_file_kind::slot), "slot");
  EXPECT_STREQ(save_file_kind_name(save_file_kind::member), "member");
  EXPECT_STREQ(save_file_kind_name(save_file_kind::roster), "roster");
  EXPECT_STREQ(save_file_kind_name(save_file_kind::character), "character");
  EXPECT_STREQ(save_file_kind_name(save_file_kind::config), "config");
  EXPECT_STREQ(save_file_kind_name(save_file_kind::sidecar), "sidecar");
  EXPECT_STREQ(save_file_kind_name(save_file_kind::vault), "vault");
}

// --- Reading a path against it -------------------------------------------

TEST(SaveLayerMatch, ReadsTheSlotLetterOutOfASlotFile) {
  const save_layer_row found = match("SAVE\\SAVGAMA.DAT");
  ASSERT_NE(found.file, nullptr);
  EXPECT_EQ(found.file->kind, save_file_kind::slot);
  EXPECT_TRUE(found.file->required);
  EXPECT_EQ(found.slot, 'A');
  EXPECT_EQ(found.member, 0);
}

TEST(SaveLayerMatch, ReadsTheSlotAndTheMemberOutOfARecord) {
  const save_layer_row record = match("SAVE\\CHRDATD6.SAV");
  ASSERT_NE(record.file, nullptr);
  EXPECT_EQ(record.file->kind, save_file_kind::member);
  EXPECT_TRUE(record.file->required);
  EXPECT_EQ(record.slot, 'D');
  EXPECT_EQ(record.member, 6);

  // What that member carries and what they have memorized are the same
  // slot and the same member, and neither is required: a member with
  // nothing to write has no such file (save_layer.h).
  for (const std::string_view also :
       {"SAVE\\CHRDATD6.ITM", "SAVE\\CHRDATD6.SPC"}) {
    const save_layer_row row = match(also);
    ASSERT_NE(row.file, nullptr) << also;
    EXPECT_EQ(row.file->kind, save_file_kind::member) << also;
    EXPECT_FALSE(row.file->required) << also;
    EXPECT_EQ(row.slot, 'D') << also;
    EXPECT_EQ(row.member, 6) << also;
  }
}

TEST(SaveLayerMatch, TakesAHostSpellingThroughTheOneCanonicalizer) {
  const save_layer_row slashes = match("save/savgama.dat");
  ASSERT_NE(slashes.file, nullptr);
  EXPECT_EQ(slashes.slot, 'A');
  EXPECT_EQ(slashes.index, match("SAVE\\SAVGAMA.DAT").index);
}

TEST(SaveLayerMatch, RefusesALetterTheProgramNeverAsksAbout) {
  // The slot letters stop where the program's own probe stops. A file
  // one letter past the end is not a slot, and claiming it for one would
  // be the heuristic this table exists to replace.
  ASSERT_EQ(baseline().slots, "ABCDEFGHIJ");
  const save_layer_row past = match("SAVE\\SAVGAMK.DAT");
  EXPECT_EQ(past.file, nullptr);
  EXPECT_EQ(past.slot, 0);
}

TEST(SaveLayerMatch, RefusesAMemberPastTheLargestASlotNames) {
  ASSERT_EQ(baseline().members, 8);
  const save_layer_row eighth = match("SAVE\\CHRDATE8.SAV");
  ASSERT_NE(eighth.file, nullptr);
  EXPECT_EQ(eighth.member, 8);

  // A ninth record, left by nothing this program writes, is not part of
  // the slot — the file may be on the disk, and the program never reads
  // it.
  const save_layer_row ninth = match("SAVE\\CHRDATE9.SAV");
  EXPECT_EQ(ninth.file, nullptr);
  EXPECT_EQ(ninth.member, 0);
}

TEST(SaveLayerMatch, PutsTheRosterAndTheCharactersInNoSlot) {
  const save_layer_row roster = match("SAVE\\CHARLIST.TXT");
  ASSERT_NE(roster.file, nullptr);
  EXPECT_EQ(roster.file->kind, save_file_kind::roster);
  EXPECT_EQ(roster.slot, 0);

  const save_layer_row named = match("SAVE\\EVOKER.CHA");
  ASSERT_NE(named.file, nullptr);
  EXPECT_EQ(named.file->kind, save_file_kind::character);
  EXPECT_EQ(named.slot, 0);
  EXPECT_EQ(named.member, 0);
}

TEST(SaveLayerMatch, PrefersTheMemberRowOverTheCharacterOne) {
  // `<NAME>.ITM` would match a member's own items file. The table runs
  // most specific first and the first match wins, which is the whole
  // reason the three `<NAME>` rows are last (save_layer.h).
  const save_layer_row record = match("SAVE\\CHRDATA1.ITM");
  ASSERT_NE(record.file, nullptr);
  EXPECT_EQ(record.file->kind, save_file_kind::member);
  EXPECT_EQ(record.slot, 'A');
}

TEST(SaveLayerMatch, KnowsThisBuildsOwnSidecars) {
  const save_layer_row snapshot = match("SAVE\\AFMAPB.DAT");
  ASSERT_NE(snapshot.file, nullptr);
  EXPECT_EQ(snapshot.file->kind, save_file_kind::sidecar);
  EXPECT_EQ(snapshot.slot, 'B');

  const save_layer_row log = match("SAVE\\AFSEENC.DAT");
  ASSERT_NE(log.file, nullptr);
  EXPECT_EQ(log.file->kind, save_file_kind::sidecar);
  EXPECT_EQ(log.slot, 'C');
}

TEST(SaveLayerMatch, ClaimsNoSidecarThatFollowsTheMachineRatherThanASlot) {
  const save_layer_row mode = match("SAVE\\AFMODEJ.DAT");
  ASSERT_NE(mode.file, nullptr);
  EXPECT_EQ(mode.file->kind, save_file_kind::sidecar);
  EXPECT_EQ(mode.slot, 'J');

  // An earlier build kept `AFMAP.DAT` and `AFSEEN.DAT` between saves and
  // handed a new party the last one's map. Nothing writes them now, and a
  // table that still claimed them would keep them for a player for ever.
  EXPECT_EQ(match("SAVE\\AFMAP.DAT").file, nullptr);
  EXPECT_EQ(match("SAVE\\AFSEEN.DAT").file, nullptr);
}

TEST(SaveLayerMatch, SaysTheConfigurationFileIsTheProgramsAndNotAPlayers) {
  const save_layer_row config = match("POOL.CFG");
  ASSERT_NE(config.file, nullptr);
  EXPECT_EQ(config.file->kind, save_file_kind::config);
  EXPECT_EQ(config.slot, 0);
}

TEST(SaveLayerMatch, AnswersNoRowForAGameFile) {
  for (const std::string_view outside :
       {"START.EXE", "GAME.OVR", "8X8D1.DAX", "SAVE\\NOTOURS.XYZ"}) {
    const save_layer_row row = match(outside);
    EXPECT_EQ(row.file, nullptr) << outside;
    EXPECT_EQ(row.slot, 0) << outside;
    EXPECT_EQ(row.member, 0) << outside;
  }
}

TEST(SaveLayerMatch, AnswersNoRowForTheRoot) {
  EXPECT_EQ(match_save_file(baseline(), at_root(), dos_path{}).file, nullptr);
}

// --- Where the rows are (#397) -------------------------------------------
//
// One table, three layouts: the archive release at the root saving in
// `\SAVE`, and two copies started in `\POOLRAD` — one saving beside its
// game files, one in `\POOLRAD\SAVE`.

TEST(SaveLayerPlaces, ClaimsASlotWhereverTheCopySavesAndNowhereElse) {
  const save_layer_row gog = match("POOLRAD\\SAVGAMA.DAT", beside());
  ASSERT_NE(gog.file, nullptr);
  EXPECT_EQ(gog.file->kind, save_file_kind::slot);
  EXPECT_EQ(gog.slot, 'A');

  const save_layer_row steam = match("POOLRAD\\SAVE\\CHRDATJ6.SPC", below());
  ASSERT_NE(steam.file, nullptr);
  EXPECT_EQ(steam.file->kind, save_file_kind::member);
  EXPECT_EQ(steam.slot, 'J');
  EXPECT_EQ(steam.member, 6);

  // The same name one directory off is not the copy's save.
  EXPECT_EQ(match("SAVE\\SAVGAMA.DAT", beside()).file, nullptr);
  EXPECT_EQ(match("POOLRAD\\SAVGAMA.DAT", below()).file, nullptr);
  EXPECT_EQ(match("POOLRAD\\SAVGAMA.DAT", at_root()).file, nullptr);
  EXPECT_EQ(match("SAVGAMA.DAT", at_root()).file, nullptr);
}

TEST(SaveLayerPlaces, PutsTheSidecarsBesideTheSaves) {
  for (const save_layer_places& places : {at_root(), beside(), below()}) {
    std::array<char, save_pattern_capacity> directory{};
    const save_file sidecar{.pattern = "AFMAPB.DAT", .about = "a snapshot"};
    ASSERT_GT(spell_save_pattern(sidecar, places, directory), 0U);
    const save_layer_row row = match(directory.data(), places);
    ASSERT_NE(row.file, nullptr) << directory.data();
    EXPECT_EQ(row.file->kind, save_file_kind::sidecar) << directory.data();
    EXPECT_EQ(row.slot, 'B') << directory.data();
  }
}

TEST(SaveLayerPlaces, TheConfigurationFileIsInTheStartingDirectory) {
  EXPECT_EQ(match("POOL.CFG", at_root()).file->kind, save_file_kind::config);
  EXPECT_EQ(match("POOLRAD\\POOL.CFG", below()).file->kind,
            save_file_kind::config);
  EXPECT_EQ(match("POOL.CFG", below()).file, nullptr);
  EXPECT_EQ(match("POOLRAD\\SAVE\\POOL.CFG", below()).file, nullptr);
}

TEST(SaveLayerPlaces, SavingBesideTheGameClaimsNoGameFile) {
  // The ordering trap: with the save directory and the starting directory
  // one and the same, the configuration file is in both, and it is the
  // program's — never a playthrough's `<NAME>` row. The rest of the
  // publisher's files are checked against every edition's file list in
  // `hosts/common/tests/edition_facts_test.cpp`; these are the names a
  // `<NAME>` row would be likeliest to swallow.
  const save_layer_row config = match("POOLRAD\\POOL.CFG", beside());
  ASSERT_NE(config.file, nullptr);
  EXPECT_EQ(config.file->kind, save_file_kind::config);

  for (const std::string_view game :
       {"POOLRAD\\START.EXE", "POOLRAD\\GAME.OVR", "POOLRAD\\ITEMS",
        "POOLRAD\\CFG.EXE", "POOLRAD\\ITEM1.DAX", "POOLRAD\\MON1ITM.DAX",
        "POOLRAD\\MON2SPC.DAX", "POOLRAD\\MON1CHA.DAX"}) {
    EXPECT_EQ(match(game, beside()).file, nullptr) << game;
  }
}

TEST(SaveLayerPlaces, SpellsEachPatternWithItsDirectory) {
  const save_layer& layer = baseline();
  std::array<char, save_pattern_capacity> out{};
  // The archive release spells every row the way the table always did.
  ASSERT_GT(spell_save_pattern(layer.files.front(), at_root(), out), 0U);
  EXPECT_STREQ(out.data(), "SAVE\\SAVGAM<S>.DAT");
  ASSERT_GT(spell_save_pattern(layer.files.front(), below(), out), 0U);
  EXPECT_STREQ(out.data(), "POOLRAD\\SAVE\\SAVGAM<S>.DAT");

  for (const save_file& row : layer.files) {
    if (row.kind != save_file_kind::config) {
      continue;
    }
    ASSERT_GT(spell_save_pattern(row, at_root(), out), 0U);
    EXPECT_STREQ(out.data(), "POOL.CFG");
    ASSERT_GT(spell_save_pattern(row, beside(), out), 0U);
    EXPECT_STREQ(out.data(), "POOLRAD\\POOL.CFG");
  }

  // Too small is nothing, and says so.
  std::array<char, 4> tiny{};
  EXPECT_EQ(spell_save_pattern(layer.files.front(), at_root(), tiny), 0U);
}

// --- Where the program saves: its own configuration file (#397) -----------
//
// Written here, four lines of layout, because the file the program reads
// is not ours to copy: these say where to save and nothing else.

class SaveDirectory : public ::testing::Test {
 protected:
  void put(std::string_view path, std::string_view text) {
    const dos_path where = path_of(path);
    make(where.parent());
    const vfs_result<file_handle> made = fs.create(where);
    ASSERT_TRUE(made.ok());
    const std::span<const std::uint8_t> bytes(
        reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
    ASSERT_TRUE(fs.write(made.value, bytes).ok());
    ASSERT_EQ(fs.close(made.value), vfs_error::none);
  }

  /// `directory` and every one above it.
  void make(const dos_path& directory) {
    if (directory.is_root() || fs.exists(directory)) {
      return;
    }
    make(directory.parent());
    ASSERT_EQ(fs.mkdir(directory), vfs_error::none);
  }

  [[nodiscard]] save_directory_answer read(std::string_view from = "") {
    return read_save_directory(fs, from.empty() ? dos_path{} : path_of(from));
  }

  memory_filesystem fs;
};

TEST_F(SaveDirectory, ReadsTheFourthLineAgainstTheStartingDirectory) {
  put("POOL.CFG", "a\r\nb\r\nC:\\\r\nC:\\SAVE\\\r\ne\r\n");
  const save_directory_answer root = read();
  ASSERT_TRUE(root.ok());
  EXPECT_EQ(root.directory, path_of("SAVE"));

  put("POOLRAD\\POOL.CFG", "a\r\nb\r\nC:\\POOLRAD\\\r\nC:\\POOLRAD\\\r\ne\r\n");
  const save_directory_answer gog = read("POOLRAD");
  ASSERT_TRUE(gog.ok());
  EXPECT_EQ(gog.directory, path_of("POOLRAD"));
}

TEST_F(SaveDirectory, ReadsCursesThirdLine) {
  // Curse of the Azure Bonds' file has four lines, and the save
  // directory is the third (edition.h, #551).
  put("CURSE\\CURSE.CFG", "E\r\nT\r\nC:\\CURSE\\SAVE\\\r\nF\r\n");
  const save_directory_answer answer = read("CURSE");
  ASSERT_TRUE(answer.ok());
  EXPECT_EQ(answer.directory, path_of("CURSE\\SAVE"));
  ASSERT_NE(answer.configuration, nullptr);
  EXPECT_EQ(answer.configuration->file, "CURSE.CFG");

  // With the third line empty it does not say, whatever the fourth holds.
  put("CURSE\\CURSE.CFG", "E\r\nT\r\n\r\nF\r\n");
  EXPECT_EQ(read("CURSE").trouble, save_directory_trouble::too_short);
}

TEST_F(SaveDirectory, ReadsSecretsFourthLinePastItsInputLine) {
  // Secret of the Silver Blades' file has the alternate input on its
  // third line and the save directory on its fourth, with more lines
  // after the fifth (edition.h, #606).
  put("SECRET\\BLADES.CFG",
      "E\r\nT\r\nM\r\nC:\\SECRET\\SAVE\\\r\nF\r\n0\r\n0\r\n");
  const save_directory_answer answer = read("SECRET");
  ASSERT_TRUE(answer.ok());
  EXPECT_EQ(answer.directory, path_of("SECRET\\SAVE"));
  ASSERT_NE(answer.configuration, nullptr);
  EXPECT_EQ(answer.configuration->file, "BLADES.CFG");

  // The input line is not the save directory, whatever it holds.
  put("SECRET\\BLADES.CFG", "E\r\nT\r\nM\r\n\r\nF\r\n");
  EXPECT_EQ(read("SECRET").trouble, save_directory_trouble::too_short);
}

TEST_F(SaveDirectory, ReadsTheDarkQueensPathOutOfARecordOfBytes) {
  // Not lines: where the game is, at an offset and ended by a zero, and
  // it saves in SAVE under that. Stale bytes past the zero are not part
  // of it.
  const auto record = [](std::string_view path) {
    std::string bytes(144, '\0');
    bytes.replace(10, 12, "C:\\DKK\\SAVE");
    bytes.replace(78, path.size(), path);
    bytes.replace(78 + path.size() + 1, 3, "OLD");
    return bytes;
  };
  put("DQK\\DISK1\\DQK.CFG", record("C:\\DQK"));
  const save_directory_answer steam = read("DQK");
  ASSERT_TRUE(steam.ok());
  EXPECT_EQ(steam.directory, path_of("DQK\\SAVE"));
  ASSERT_NE(steam.configuration, nullptr);
  EXPECT_EQ(steam.configuration->file, "DISK1\\DQK.CFG");

  // The other store's copy is at the root, and says the drive alone.
  put("DISK1\\DQK.CFG", record("C:"));
  const save_directory_answer gog = read();
  ASSERT_TRUE(gog.ok());
  EXPECT_EQ(gog.directory, path_of("SAVE"));

  put("DISK1\\DQK.CFG", record(""));
  EXPECT_EQ(read().trouble, save_directory_trouble::too_short);
  put("DISK1\\DQK.CFG", record("C:\\DQK").substr(0, 80));
  EXPECT_EQ(read().trouble, save_directory_trouble::too_short)
      << "a path the file ends in the middle of";
}

TEST_F(SaveDirectory, SaysWhereTheGameBeforeSaved) {
  // Death Knights of Krynn's fifth line, and the path the Dark Queen's
  // record has before its own: whole, with nothing under it.
  put("DKK\\DKK.CFG",
      "E\r\nT\r\nM\r\nC:\\DKK\\SAVE\\\r\nC:\\COK\\SAVE\\\r\nF\r\n");
  const save_directory_answer knights =
      read_earlier_saves_directory(fs, path_of("DKK"));
  ASSERT_TRUE(knights.ok());
  EXPECT_EQ(knights.directory, path_of("COK\\SAVE"));

  std::string record(144, '\0');
  record.replace(12, 11, "C:\\DKK\\SAVE");
  record.replace(78, 6, "C:\\DQK");
  put("DQK\\DISK1\\DQK.CFG", record);
  const save_directory_answer queen =
      read_earlier_saves_directory(fs, path_of("DQK"));
  ASSERT_TRUE(queen.ok());
  EXPECT_EQ(queen.directory, path_of("DKK\\SAVE"));

  // A program whose file has no place for it, and no file at all.
  put("COK\\KRYNN.CFG", "E\r\nT\r\nM\r\nC:\\COK\\SAVE\\\r\nF\r\n0\r\n");
  EXPECT_EQ(read_earlier_saves_directory(fs, path_of("COK")).trouble,
            save_directory_trouble::too_short);
  EXPECT_EQ(read_earlier_saves_directory(fs, dos_path{}).trouble,
            save_directory_trouble::no_config);
}

TEST_F(SaveDirectory, ARelativeLineIsRelativeToTheStartingDirectory) {
  // As the program's own open of it would be: no drive, no leading
  // separator, and the directory it started in is where it lands.
  put("POOLRAD\\POOL.CFG", "a\nb\nc\nSAVE\\\n");
  const save_directory_answer answer = read("POOLRAD");
  ASSERT_TRUE(answer.ok());
  EXPECT_EQ(answer.directory, path_of("POOLRAD\\SAVE"));
}

TEST_F(SaveDirectory, TakesALastLineWithNoEnding) {
  put("POOL.CFG", "a\r\nb\r\nc\r\nC:\\POOLRAD\\SAVE");
  const save_directory_answer answer = read();
  ASSERT_TRUE(answer.ok());
  EXPECT_EQ(answer.directory, path_of("POOLRAD\\SAVE"));
}

TEST_F(SaveDirectory, SaysWhenThereIsNoFile) {
  const save_directory_answer none = read();
  EXPECT_FALSE(none.ok());
  EXPECT_EQ(none.trouble, save_directory_trouble::no_config);

  // A configuration file somewhere else is not the one the program opens.
  put("POOLRAD\\POOL.CFG", "a\nb\nc\nC:\\SAVE\\\n");
  EXPECT_EQ(read().trouble, save_directory_trouble::no_config);
}

TEST_F(SaveDirectory, SaysWhenTheFileDoesNotSay) {
  put("POOL.CFG", "a\r\nb\r\nc\r\n");
  EXPECT_EQ(read().trouble, save_directory_trouble::too_short);

  put("POOL.CFG", "a\r\nb\r\nc\r\n\r\ne\r\n");
  EXPECT_EQ(read().trouble, save_directory_trouble::too_short);

  put("POOL.CFG", "");
  EXPECT_EQ(read().trouble, save_directory_trouble::too_short);
}

TEST_F(SaveDirectory, SaysWhenTheLineIsNotAPathThisMachineCanName) {
  put("POOL.CFG", "a\nb\nc\nA:\\SAVE\\\n");
  EXPECT_EQ(read().trouble, save_directory_trouble::not_a_path);

  put("POOL.CFG", "a\nb\nc\nC:\\NINELETTER\\\n");
  EXPECT_EQ(read().trouble, save_directory_trouble::not_a_path);
}

TEST_F(SaveDirectory, TheTroublesHaveTheirOwnSpellings) {
  EXPECT_STREQ(save_directory_trouble_name(save_directory_trouble::none),
               "none");
  EXPECT_STREQ(save_directory_trouble_name(save_directory_trouble::no_config),
               "no-config");
  EXPECT_STREQ(save_directory_trouble_name(save_directory_trouble::unreadable),
               "unreadable");
  EXPECT_STREQ(save_directory_trouble_name(save_directory_trouble::too_short),
               "too-short");
  EXPECT_STREQ(save_directory_trouble_name(save_directory_trouble::not_a_path),
               "not-a-path");
}

TEST_F(SaveDirectory, GivesTheMatcherItsPlaces) {
  put("POOLRAD\\POOL.CFG", "a\r\nb\r\nc\r\nC:\\POOLRAD\\SAVE\\\r\n");
  save_layer_places places;
  ASSERT_TRUE(save_layer_places_of(fs, path_of("POOLRAD"), places));
  EXPECT_EQ(places.save_directory, path_of("POOLRAD\\SAVE"));
  EXPECT_EQ(places.current_directory, path_of("POOLRAD"));

  save_layer_places untouched = at_root();
  EXPECT_FALSE(save_layer_places_of(fs, dos_path{}, untouched));
  EXPECT_EQ(untouched.save_directory, at_root().save_directory);
}

}  // namespace
}  // namespace amberfolio::machine
