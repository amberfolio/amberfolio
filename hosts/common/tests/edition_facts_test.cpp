// SPDX-License-Identifier: AGPL-3.0-only
//
// The edition requirement table, and the joints it has to keep.
//
// The table is data/editions.json and the C++ under test is compiled
// from it (hosts/common/CMakeLists.txt), so there is nothing here about
// whether the two agree — they are one thing. What is here is everything
// the JSON could still get wrong on its own: an edition core does not
// recognise, a document core does not know, a boot file that is not in
// its own artifact list, a repack file list that has drifted from the
// pristine disk `tests/sessions/party.session` pins, and two releases of
// one program that the match cannot tell apart.

#include "amberfolio/host/edition_facts.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstddef>
#include <fstream>
#include <ios>
#include <limits>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "amberfolio/machine/document.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/save_layer.h"
#include "amberfolio/machine/vfs.h"
#include "amberfolio/sha256.h"

namespace amberfolio::host {
namespace {

using ::testing::ElementsAre;
using ::testing::IsEmpty;
using ::testing::Not;

/// The digest 64 hex characters spell. The table's own spelling is the
/// text one, and everything a host offers is bytes, so a test that
/// crosses the two needs this.
sha256_digest digest_of(std::string_view hex) {
  sha256_digest out;
  EXPECT_TRUE(machine::parse_digest(hex, out)) << hex;
  return out;
}

/// The row with this id. Every case below names the release it is
/// about, because two rows share one program image.
const edition_requirements& row(std::string_view id) {
  for (const edition_requirements& edition : edition_requirements_table()) {
    if (edition.id == id) {
      return edition;
    }
  }
  ADD_FAILURE() << "no row " << id;
  return edition_requirements_table()[0];
}

/// The release sold on GOG and Steam: the baseline, and the first row.
const edition_requirements& store() { return row("por-store"); }
/// The third-party repack the session library was recorded on.
const edition_requirements& repack() { return row("por-archive"); }
/// Curse of the Azure Bonds as Steam sells it, and as GOG does (#551).
const edition_requirements& curse() { return row("curse-steam"); }
const edition_requirements& curse_gog() { return row("curse-gog"); }
/// Secret of the Silver Blades as Steam sells it, and as GOG does (#606).
const edition_requirements& secret() { return row("secret-steam"); }
const edition_requirements& secret_gog() { return row("secret-gog"); }
/// Pools of Darkness as Steam sells it, and as GOG does (#692).
const edition_requirements& pools() { return row("pools-steam"); }
const edition_requirements& pools_gog() { return row("pools-gog"); }
/// The three Krynn games as Steam sells them, and as GOG does.
const edition_requirements& champions() { return row("champions-steam"); }
const edition_requirements& champions_gog() { return row("champions-gog"); }
const edition_requirements& knights() { return row("knights-steam"); }
const edition_requirements& knights_gog() { return row("knights-gog"); }
const edition_requirements& queen() { return row("queen-steam"); }
const edition_requirements& queen_gog() { return row("queen-gog"); }
/// The two Savage Frontier games as Steam sells them, and as GOG does.
const edition_requirements& gateway() { return row("gateway-steam"); }
const edition_requirements& gateway_gog() { return row("gateway-gog"); }
const edition_requirements& treasures() { return row("treasures-steam"); }
const edition_requirements& treasures_gog() { return row("treasures-gog"); }
/// The Candle Tithe, which has no configuration file and no document.
const edition_requirements& tithe() { return row("tithe"); }

/// Whether the program `edition` boots reads a configuration file at all.
bool configured(const edition_requirements& edition) {
  const machine::edition* program =
      machine::find_edition(digest_of(edition.fingerprint));
  return program != nullptr && program->configured();
}

/// What a player's POOL.CFG hashes to: whatever their launcher wrote,
/// which is nothing the table knows.
constexpr std::string_view players_config =
    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";

/// A player's whole copy of `edition`, as a host that walked the
/// directory would offer it: every file, and a configuration file as its
/// seller ships it where the row says what that is, or of the player's
/// own where it does not.
std::vector<offered_file> whole_copy(const edition_requirements& edition) {
  std::vector<offered_file> offered;
  for (const edition_artifact& artifact : edition.artifacts) {
    if (artifact.kind == artifact_kind::file) {
      offered.push_back(
          {.name = artifact.name, .digest = digest_of(artifact.fingerprint)});
    } else if (artifact.kind == artifact_kind::configuration) {
      offered.push_back({.name = artifact.name,
                         .digest = digest_of(artifact.fingerprint.empty()
                                                 ? players_config
                                                 : artifact.fingerprint)});
    }
  }
  return offered;
}

/// Whether `match` says `name` is missing.
bool misses(const edition_match& match, std::string_view name) {
  for (const std::size_t a : match.missing) {
    if (match.edition->artifacts[a].name == name) {
      return true;
    }
  }
  return false;
}

TEST(EditionFacts, EveryEditionIsOneTheMachineRecognizes) {
  for (const edition_requirements& edition : edition_requirements_table()) {
    sha256_digest digest;
    ASSERT_TRUE(machine::parse_digest(edition.fingerprint, digest))
        << edition.id;
    EXPECT_NE(machine::find_edition(digest), nullptr)
        << edition.id
        << ": the requirements name an edition machine::known_editions() "
           "does not, so a host could render a checklist for a program "
           "this build would then refuse every seam for";
    EXPECT_THAT(edition.name, Not(IsEmpty())) << edition.id;
    EXPECT_THAT(edition.about, Not(IsEmpty())) << edition.id;
  }
}

TEST(EditionFacts, TheStoreReleaseIsTheBaselineAndTheRepackKeepsItsId) {
  const std::span<const edition_requirements> table =
      edition_requirements_table();
  ASSERT_EQ(table.size(), 19U);
  EXPECT_EQ(&table[0], &store());
  // The site keys on ids and the session library pins this disk, so the
  // repack's id is the one it has always had.
  EXPECT_EQ(repack().id, "por-archive");
  // One program image, two releases.
  EXPECT_EQ(store().fingerprint, repack().fingerprint);
  // And Curse of the Azure Bonds after them, a second program in two
  // releases of one program image.
  EXPECT_EQ(&table[2], &curse());
  EXPECT_EQ(&table[3], &curse_gog());
  EXPECT_NE(curse().fingerprint, store().fingerprint);
  EXPECT_EQ(curse().fingerprint, curse_gog().fingerprint);
  // And Secret of the Silver Blades, a third program, in two releases of
  // one program image.
  EXPECT_EQ(&table[4], &secret());
  EXPECT_EQ(&table[5], &secret_gog());
  EXPECT_NE(secret().fingerprint, store().fingerprint);
  EXPECT_NE(secret().fingerprint, curse().fingerprint);
  EXPECT_EQ(secret().fingerprint, secret_gog().fingerprint);
  // And Pools of Darkness, a fourth program, in two releases of one
  // program image.
  EXPECT_EQ(&table[6], &pools());
  EXPECT_EQ(&table[7], &pools_gog());
  EXPECT_NE(pools().fingerprint, secret().fingerprint);
  EXPECT_EQ(pools().fingerprint, pools_gog().fingerprint);
  // And the three Krynn games, each in two releases of one program image.
  EXPECT_EQ(&table[8], &champions());
  EXPECT_EQ(&table[9], &champions_gog());
  EXPECT_EQ(champions().fingerprint, champions_gog().fingerprint);
  EXPECT_EQ(&table[10], &knights());
  EXPECT_EQ(&table[11], &knights_gog());
  EXPECT_EQ(knights().fingerprint, knights_gog().fingerprint);
  EXPECT_EQ(&table[12], &queen());
  EXPECT_EQ(&table[13], &queen_gog());
  EXPECT_EQ(queen().fingerprint, queen_gog().fingerprint);
  // And the two Savage Frontier games, the same way.
  EXPECT_EQ(&table[14], &gateway());
  EXPECT_EQ(&table[15], &gateway_gog());
  EXPECT_EQ(gateway().fingerprint, gateway_gog().fingerprint);
  EXPECT_EQ(&table[16], &treasures());
  EXPECT_EQ(&table[17], &treasures_gog());
  EXPECT_EQ(treasures().fingerprint, treasures_gog().fingerprint);
  // And The Candle Tithe, in one release.
  EXPECT_EQ(&table[18], &tithe());
  EXPECT_EQ(machine::known_editions().size(), 10U);
}

TEST(EditionFacts, ARowMayHaveNoConfigurationAndNoDocument) {
  std::vector<std::string_view> names;
  for (const edition_artifact& artifact : tithe().artifacts) {
    EXPECT_EQ(artifact.kind, artifact_kind::file) << artifact.name;
    names.push_back(artifact.name);
  }
  EXPECT_THAT(names, ElementsAre("AFJOURN.TXT", "TITHE.EXE", "TITHE1.DAT",
                                 "TITHE2.DAT", "TITHE3.DAT", "TITHE4.DAT",
                                 "TITHE5.DAT", "TITHE6.DAT", "TITHE7.DAT"));
  EXPECT_FALSE(configured(tithe()));

  // Its files are the whole of it, whatever sits beside them.
  std::vector<offered_file> offered = whole_copy(tithe());
  ASSERT_EQ(offered.size(), names.size());
  offered.push_back({.name = "POOL.CFG", .digest = digest_of(players_config)});
  edition_match match = match_edition(offered);
  ASSERT_EQ(match.edition, &tithe());
  EXPECT_TRUE(match.complete());
  EXPECT_THAT(match.unclaimed, ElementsAre(names.size()));

  // And one of them gone is a copy with that one missing.
  offered.erase(offered.begin() + 2);
  match = match_edition(offered);
  ASSERT_EQ(match.edition, &tithe());
  EXPECT_FALSE(match.complete());
  EXPECT_TRUE(misses(match, "TITHE1.DAT"));
}

TEST(EditionFacts, SecretsSteamRowIsItsFortyFilesAndItsConfiguration) {
  // Counted on the copy (#606): forty program and data files, and
  // BLADES.CFG as Steam ships it. And two documents, the journal Steam
  // ships beside it (#609) and the one GOG does (#633), on both rows, as
  // both of Curse's rows name both of its journals: either serves the one
  // program.
  for (const edition_requirements* edition : {&secret(), &secret_gog()}) {
    std::size_t files = 0;
    std::size_t configurations = 0;
    std::vector<std::string_view> documents;
    for (const edition_artifact& artifact : edition->artifacts) {
      switch (artifact.kind) {
        case artifact_kind::file:
          ++files;
          break;
        case artifact_kind::configuration:
          ++configurations;
          EXPECT_EQ(artifact.name, "BLADES.CFG");
          EXPECT_THAT(artifact.fingerprint, Not(IsEmpty()));
          break;
        case artifact_kind::document:
          documents.push_back(artifact.fingerprint);
          EXPECT_EQ(artifact.document, machine::document_kind::journal);
          break;
      }
    }
    EXPECT_EQ(files, 40U) << edition->id;
    EXPECT_EQ(configurations, 1U) << edition->id;
    EXPECT_THAT(
        documents,
        ElementsAre(
            "153190ec7189e3cd72cdb608fad54aa89786a5a6b0e959a898c514b45d9e66c3",
            "f26c90627c1cdb2dfacf92ad3f795545a659c7b8c6d0f44a8996f8f3a9a48a74"))
        << edition->id;
  }
  EXPECT_EQ(secret().boot, "START.EXE");

  // A whole copy is that row, complete, and a copy whose player has
  // changed the configuration file still is.
  std::vector<offered_file> offered = whole_copy(secret());
  edition_match match = match_edition(offered);
  ASSERT_EQ(match.edition, &secret());
  EXPECT_TRUE(match.complete());
  EXPECT_THAT(match.unclaimed, IsEmpty());
  for (offered_file& file : offered) {
    if (file.name == "BLADES.CFG") {
      file.digest = digest_of(players_config);
    }
  }
  match = match_edition(offered);
  ASSERT_EQ(match.edition, &secret());
  EXPECT_TRUE(match.complete());
}

TEST(EditionFacts, EachRowStatesWhereItIsInstalled) {
  // Where the store's own launcher mounts the copy and changes into it,
  // and the root for the repack, which is where every existing player's
  // copy already is.
  EXPECT_EQ(store().install, "\\POOLRAD");
  EXPECT_EQ(repack().install, "\\");
  EXPECT_EQ(curse().install, "\\CURSE");
  EXPECT_EQ(curse_gog().install, "\\");
  EXPECT_EQ(secret().install, "\\SECRET");
  EXPECT_EQ(secret_gog().install, "\\");
  EXPECT_EQ(pools().install, "\\DARKNESS");
  EXPECT_EQ(pools_gog().install, "\\");
  EXPECT_EQ(champions().install, "\\COK");
  EXPECT_EQ(champions_gog().install, "\\");
  EXPECT_EQ(knights().install, "\\DKK");
  EXPECT_EQ(knights_gog().install, "\\");
  EXPECT_EQ(queen().install, "\\DQK");
  EXPECT_EQ(queen_gog().install, "\\");
  EXPECT_EQ(gateway().install, "\\GATEWAY");
  EXPECT_EQ(gateway_gog().install, "\\");
  EXPECT_EQ(treasures().install, "\\TREASURE");
  EXPECT_EQ(treasures_gog().install, "\\");
  EXPECT_EQ(tithe().install, "\\");
  for (const edition_requirements& edition : edition_requirements_table()) {
    ASSERT_THAT(edition.install, Not(IsEmpty())) << edition.id;
    EXPECT_EQ(edition.install.front(), '\\') << edition.id;
    EXPECT_EQ(edition.install.find('/'), std::string_view::npos) << edition.id;
  }
}

TEST(EditionFacts, TheBootFileIsAnArtifactAndCarriesTheFingerprint) {
  for (const edition_requirements& edition : edition_requirements_table()) {
    const edition_artifact* boot = nullptr;
    for (const edition_artifact& artifact : edition.artifacts) {
      if (artifact.kind == artifact_kind::file &&
          artifact.name == edition.boot) {
        boot = &artifact;
      }
    }
    ASSERT_NE(boot, nullptr) << edition.id << ": " << edition.boot;
    EXPECT_TRUE(boot->required);
    EXPECT_EQ(boot->fingerprint, edition.fingerprint);
    EXPECT_GT(boot->size, 0U);
  }
}

TEST(EditionFacts, EveryDocumentIsOneTheMachineKnowsAndNoneIsRequired) {
  std::set<std::string_view> documents;
  for (const edition_requirements& edition : edition_requirements_table()) {
    for (const edition_artifact& artifact : edition.artifacts) {
      if (artifact.kind != artifact_kind::document) {
        continue;
      }
      documents.insert(artifact.fingerprint);
      // PLAN.md §2: the binaries are the one artifact nothing runs
      // without. A document that came back required would be this build
      // refusing a copy over a PDF.
      EXPECT_FALSE(artifact.required);
      EXPECT_THAT(artifact.name, IsEmpty());
      EXPECT_NE(artifact.document, machine::document_kind::none);

      const machine::document_edition* known =
          machine::find_document(digest_of(artifact.fingerprint));
      ASSERT_NE(known, nullptr) << artifact.about;
      EXPECT_EQ(known->kind, artifact.document);
      EXPECT_EQ(known->name, artifact.about);
    }
  }
  // Two releases of one program carry the same documents, and no
  // document the machine knows is missing from every row.
  EXPECT_EQ(documents.size(), machine::known_documents().size());
}

TEST(EditionFacts, EveryFileIsRequiredAndCarriesASizeAndADigest) {
  for (const edition_requirements& edition : edition_requirements_table()) {
    for (const edition_artifact& artifact : edition.artifacts) {
      if (artifact.kind != artifact_kind::file) {
        continue;
      }
      EXPECT_TRUE(artifact.required) << artifact.name;
      EXPECT_GT(artifact.size, 0U) << artifact.name;
      EXPECT_EQ(artifact.fingerprint.size(), sha256_digest::text_length)
          << artifact.name;
      EXPECT_EQ(artifact.document, machine::document_kind::none);
    }
  }
}

TEST(EditionFacts, TheConfigurationFileIsRequiredByNameAlone) {
  for (const edition_requirements& edition : edition_requirements_table()) {
    std::size_t configurations = 0;
    for (const edition_artifact& artifact : edition.artifacts) {
      if (artifact.kind != artifact_kind::configuration) {
        continue;
      }
      ++configurations;
      // The file its program reads, by the name it reads it under.
      const machine::edition* program =
          machine::find_edition(digest_of(edition.fingerprint));
      ASSERT_NE(program, nullptr) << edition.id;
      EXPECT_EQ(artifact.name, program->configuration.file) << edition.id;
      EXPECT_TRUE(artifact.required) << edition.id;
      // A digest, when there is one, is the seller's own file (above).
      EXPECT_TRUE(artifact.fingerprint.empty() ||
                  artifact.fingerprint.size() == sha256_digest::text_length)
          << edition.id;
      EXPECT_EQ(artifact.size, 0U) << edition.id;
    }
    // One, or none for a program that reads none.
    EXPECT_EQ(configurations, configured(edition) ? 1U : 0U) << edition.id;
  }
}

TEST(EditionFacts, TheStoreRowListsOnlyWhatTheStoresShip) {
  for (const edition_artifact& artifact : store().artifacts) {
    EXPECT_NE(artifact.name, "CFG.C");
    EXPECT_NE(artifact.name, "CFG.EXE");
    EXPECT_NE(artifact.name, "POOL.BAT");
  }
}

TEST(EditionFacts, TheSavedGamesASellerShipsAreNotArtifacts) {
  // Steam's Curse ships slots A and B in its SAVE directory. They are the
  // player's from the first save on (docs/hosts.md §5), so a copy whose
  // player has saved over them, or removed them, is still complete.
  for (const edition_requirements& edition : edition_requirements_table()) {
    for (const edition_artifact& artifact : edition.artifacts) {
      EXPECT_EQ(artifact.name.find('/'), std::string_view::npos)
          << edition.id << ": " << artifact.name;
      // One program keeps its data in directories of its own, and none of
      // those is where anything is saved.
      if (artifact.name.find('\\') != std::string_view::npos) {
        EXPECT_TRUE(artifact.name.starts_with("DISK"))
            << edition.id << ": " << artifact.name;
      }
    }
  }
}

/// The one place in this repository that already pins a pristine copy of
/// the repack, file by file: the descriptor of the session recorded on it
/// (`tests/sessions/README.md`). If the two disagree, one of them is
/// wrong about the player's disk, and a checklist that is wrong about it
/// is worse than none.
TEST(EditionFacts, TheRepackFileListIsThePristineDiskTheSessionPins) {
  const std::string path =
      std::string(AMBERFOLIO_SESSIONS_DIR) + "/party.session";
  std::ifstream descriptor(path);
  ASSERT_TRUE(descriptor.is_open()) << path;

  std::unordered_map<std::string, std::string> pinned;  // name -> "size sha"
  std::string keyword;
  while (descriptor >> keyword) {
    if (keyword == "file") {
      std::string name;
      std::string size;
      std::string sha;
      ASSERT_TRUE(static_cast<bool>(descriptor >> name >> size >> sha));
      std::string pin(size);
      pin.append(" ").append(sha);
      pinned.emplace(name, pin);
    } else {
      // A `dir` line included: the disk pins its SAVE directory, which
      // the program makes itself and no row requires.
      descriptor.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
  }
  ASSERT_THAT(pinned, Not(IsEmpty()));

  std::size_t named = 0;
  for (const edition_artifact& artifact : repack().artifacts) {
    if (artifact.kind == artifact_kind::document) {
      continue;
    }
    ++named;
    const auto found = pinned.find(std::string(artifact.name));
    ASSERT_NE(found, pinned.end())
        << artifact.name << " is required by the table and is not on the "
        << "disk party.session pins";
    if (artifact.kind == artifact_kind::file) {
      EXPECT_EQ(found->second, std::to_string(artifact.size) + " " +
                                   std::string(artifact.fingerprint));
    }
  }
  EXPECT_EQ(named, pinned.size());
}

/// The same joint for Curse of the Azure Bonds' Steam row (#554): the
/// disk `curse-boot.session` pins is that release with its shipped saves,
/// so every file the row requires is pinned as the row has it, and every
/// pinned file the row does not name is a saved game in `SAVE`.
TEST(EditionFacts, CursesSteamRowIsTheDiskItsSessionsPin) {
  const std::string path =
      std::string(AMBERFOLIO_SESSIONS_DIR) + "/curse-boot.session";
  std::ifstream descriptor(path);
  ASSERT_TRUE(descriptor.is_open()) << path;

  std::unordered_map<std::string, std::string> pinned;  // name -> "size sha"
  std::string keyword;
  while (descriptor >> keyword) {
    if (keyword == "file") {
      std::string name;
      std::string size;
      std::string sha;
      ASSERT_TRUE(static_cast<bool>(descriptor >> name >> size >> sha));
      std::string pin(size);
      pin.append(" ").append(sha);
      pinned.emplace(name, pin);
    } else {
      descriptor.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
  }
  ASSERT_THAT(pinned, Not(IsEmpty()));

  std::set<std::string> named;
  for (const edition_artifact& artifact : curse().artifacts) {
    if (artifact.kind == artifact_kind::document) {
      continue;
    }
    const auto found = pinned.find(std::string(artifact.name));
    ASSERT_NE(found, pinned.end()) << artifact.name;
    named.insert(found->first);
    if (artifact.kind == artifact_kind::file) {
      EXPECT_EQ(found->second, std::to_string(artifact.size) + " " +
                                   std::string(artifact.fingerprint));
    } else {
      // The configuration file, as Steam ships it.
      EXPECT_EQ(found->second.substr(found->second.find(' ') + 1),
                artifact.fingerprint);
    }
  }
  for (const auto& [name, pin] : pinned) {
    if (!named.contains(name)) {
      EXPECT_EQ(name.rfind("SAVE\\", 0), 0U) << name;
    }
  }
}

TEST(EditionFacts, TheFingerprintFindsTheBaseline) {
  EXPECT_EQ(find_requirements(store().fingerprint), &store());
  EXPECT_EQ(find_requirements(repack().fingerprint), &store());
  EXPECT_EQ(find_requirements(""), nullptr);
  EXPECT_EQ(find_requirements(std::string(sha256_digest::text_length, 'a')),
            nullptr);
}

TEST(EditionMatch, AWholeCopyOfEachReleaseMatchesItsOwnRowComplete) {
  for (const edition_requirements& edition : edition_requirements_table()) {
    const std::vector<offered_file> offered = whole_copy(edition);
    const edition_match match = match_edition(offered);

    ASSERT_EQ(match.edition, &edition) << edition.id;
    EXPECT_THAT(match.unclaimed, IsEmpty()) << edition.id;
    // The two documents are absent and say nothing, because neither is
    // required; the player's own POOL.CFG answers for its row.
    EXPECT_THAT(match.missing, IsEmpty()) << edition.id;
    EXPECT_TRUE(match.complete()) << edition.id;
  }
}

TEST(EditionMatch, TheConfigurationFileIsMatchedOnItsNameInAnyCaseOrPath) {
  std::vector<offered_file> offered = whole_copy(store());
  for (offered_file& file : offered) {
    if (file.name == "POOL.CFG") {
      file.name = "POOLRAD/pool.cfg";
    }
  }
  const edition_match match = match_edition(offered);
  ASSERT_EQ(match.edition, &store());
  EXPECT_TRUE(match.complete());
  EXPECT_THAT(match.unclaimed, IsEmpty());
}

TEST(EditionMatch, ACopyWithNoConfigurationIsMissingIt) {
  std::vector<offered_file> offered = whole_copy(store());
  std::erase_if(offered, [](const offered_file& file) {
    return file.name == "POOL.CFG";
  });
  const edition_match match = match_edition(offered);
  ASSERT_EQ(match.edition, &store());
  EXPECT_TRUE(misses(match, "POOL.CFG"));
  EXPECT_EQ(match.missing.size(), 1U);
}

TEST(EditionMatch, AConfigurationFileAloneNamesNothing) {
  const std::vector<offered_file> offered = {
      {.name = "POOL.CFG", .digest = digest_of(players_config)}};
  const edition_match match = match_edition(offered);
  EXPECT_EQ(match.edition, nullptr);
}

TEST(EditionMatch, SaysWhichRequiredFilesAreMissing) {
  const edition_requirements& edition = store();
  std::vector<offered_file> offered = whole_copy(edition);
  ASSERT_GT(offered.size(), 2U);
  const std::string_view dropped = offered.front().name;
  offered.erase(offered.begin());

  const edition_match match = match_edition(offered);
  ASSERT_EQ(match.edition, &edition);
  EXPECT_TRUE(misses(match, dropped)) << dropped;
}

TEST(EditionMatch, MatchesOnBytesSoARenamedFileStillCounts) {
  const edition_requirements& edition = store();
  std::vector<offered_file> offered = whole_copy(edition);
  offered.front().name = "SOMETHING.ELSE";

  const edition_match match = match_edition(offered);
  ASSERT_EQ(match.edition, &edition);
  EXPECT_THAT(match.unclaimed, IsEmpty());
}

TEST(EditionMatch, TheRightNameWithTheWrongBytesIsMissingAndUnclaimed) {
  const edition_requirements& edition = store();
  std::vector<offered_file> offered = whole_copy(edition);
  const std::string_view name = offered.front().name;
  offered.front().digest = digest_of(std::string(64, 'b'));

  const edition_match match = match_edition(offered);
  ASSERT_EQ(match.edition, &edition);
  // Both halves of the answer, which is the whole reason there are two
  // lists: the artifact is not here, and this file is not one of ours.
  EXPECT_TRUE(misses(match, name)) << name;
  ASSERT_EQ(match.unclaimed.size(), 1U);
  EXPECT_EQ(offered[match.unclaimed[0]].name, name);
}

TEST(EditionMatch, TheOverlayTellsTheTwoReleasesApart) {
  // A store copy with the repack's GAME.OVR in it: the repack's row is
  // the closer one, and what it is missing is the three files only the
  // repack ships.
  std::vector<offered_file> offered = whole_copy(store());
  for (offered_file& file : offered) {
    if (file.name == "GAME.OVR") {
      for (const edition_artifact& artifact : repack().artifacts) {
        if (artifact.name == "GAME.OVR") {
          file.digest = digest_of(artifact.fingerprint);
        }
      }
    }
  }
  const edition_match match = match_edition(offered);
  ASSERT_EQ(match.edition, &repack());
  EXPECT_THAT(match.unclaimed, IsEmpty());
  EXPECT_EQ(match.missing.size(), 3U);
  EXPECT_TRUE(misses(match, "CFG.C"));
  EXPECT_TRUE(misses(match, "CFG.EXE"));
  EXPECT_TRUE(misses(match, "POOL.BAT"));
}

TEST(EditionMatch, TheShippedConfigurationTellsCursesTwoReleasesApart) {
  // Every file but CURSE.CFG is the same in both, and the two install in
  // different places, so the configuration file as each seller ships it
  // decides.
  for (const edition_requirements* edition : {&curse(), &curse_gog()}) {
    const edition_match match = match_edition(whole_copy(*edition));
    ASSERT_EQ(match.edition, edition) << edition->id;
    EXPECT_TRUE(match.complete()) << edition->id;
    EXPECT_THAT(match.unclaimed, IsEmpty()) << edition->id;
  }
  for (const edition_artifact& artifact : curse().artifacts) {
    if (artifact.kind == artifact_kind::file) {
      EXPECT_TRUE(std::ranges::any_of(curse_gog().artifacts,
                                      [&](const edition_artifact& other) {
                                        return other.name == artifact.name &&
                                               other.fingerprint ==
                                                   artifact.fingerprint &&
                                               other.size == artifact.size;
                                      }))
          << artifact.name;
    }
  }
  EXPECT_EQ(curse().artifacts.size(), curse_gog().artifacts.size());

  // A file the player has changed answers for either row by name, and
  // the earlier row is the answer, complete.
  std::vector<offered_file> changed = whole_copy(curse_gog());
  for (offered_file& file : changed) {
    if (file.name == "CURSE.CFG") {
      file.digest = digest_of(players_config);
    }
  }
  const edition_match match = match_edition(changed);
  ASSERT_EQ(match.edition, &curse());
  EXPECT_TRUE(match.complete());
  EXPECT_THAT(match.unclaimed, IsEmpty());

  // The seller's bytes under another name are not the configuration file.
  std::vector<offered_file> renamed = whole_copy(curse_gog());
  for (offered_file& file : renamed) {
    if (file.name == "CURSE.CFG") {
      file.name = "OTHER.CFG";
    }
  }
  const edition_match lost = match_edition(renamed);
  ASSERT_EQ(lost.edition, &curse());
  EXPECT_TRUE(misses(lost, "CURSE.CFG"));
}

TEST(EditionMatch, TheShippedConfigurationTellsSecretsTwoReleasesApart) {
  // As for Curse of the Azure Bonds: every file but BLADES.CFG is the
  // same in both, the two install in different places, and the
  // configuration file as each seller ships it decides (#606).
  for (const edition_requirements* edition : {&secret(), &secret_gog()}) {
    const edition_match match = match_edition(whole_copy(*edition));
    ASSERT_EQ(match.edition, edition) << edition->id;
    EXPECT_TRUE(match.complete()) << edition->id;
    EXPECT_THAT(match.unclaimed, IsEmpty()) << edition->id;
  }
  for (const edition_artifact& artifact : secret().artifacts) {
    if (artifact.kind == artifact_kind::file) {
      EXPECT_TRUE(std::ranges::any_of(secret_gog().artifacts,
                                      [&](const edition_artifact& other) {
                                        return other.name == artifact.name &&
                                               other.fingerprint ==
                                                   artifact.fingerprint &&
                                               other.size == artifact.size;
                                      }))
          << artifact.name;
    }
  }
  EXPECT_EQ(secret().artifacts.size(), secret_gog().artifacts.size());

  // A file the player has changed answers for either row by name, and
  // the earlier row is the answer, complete.
  std::vector<offered_file> changed = whole_copy(secret_gog());
  for (offered_file& file : changed) {
    if (file.name == "BLADES.CFG") {
      file.digest = digest_of(players_config);
    }
  }
  const edition_match match = match_edition(changed);
  ASSERT_EQ(match.edition, &secret());
  EXPECT_TRUE(match.complete());
  EXPECT_THAT(match.unclaimed, IsEmpty());
}

TEST(EditionMatch, TwoFilesTellPoolsOfDarknesssTwoReleasesApart) {
  // The batch file that starts the game as well as POOL4.CFG (#692): every
  // other file is the same in both.
  for (const edition_requirements* edition : {&pools(), &pools_gog()}) {
    const edition_match match = match_edition(whole_copy(*edition));
    ASSERT_EQ(match.edition, edition) << edition->id;
    EXPECT_TRUE(match.complete()) << edition->id;
    EXPECT_THAT(match.unclaimed, IsEmpty()) << edition->id;
  }
  ASSERT_EQ(pools().artifacts.size(), pools_gog().artifacts.size());
  std::vector<std::string_view> different;
  for (std::size_t i = 0; i < pools().artifacts.size(); ++i) {
    const edition_artifact& steam = pools().artifacts[i];
    const edition_artifact& gog = pools_gog().artifacts[i];
    EXPECT_EQ(steam.name, gog.name);
    if (steam.fingerprint != gog.fingerprint) {
      different.push_back(steam.name);
    }
  }
  EXPECT_THAT(different, ElementsAre("START.BAT", "POOL4.CFG"));

  // So a copy whose player has changed the configuration is still told
  // apart, which no other game's two releases are.
  std::vector<offered_file> changed = whole_copy(pools_gog());
  for (offered_file& file : changed) {
    if (file.name == "POOL4.CFG") {
      file.digest = digest_of(players_config);
    }
  }
  const edition_match match = match_edition(changed);
  ASSERT_EQ(match.edition, &pools_gog());
  EXPECT_TRUE(match.complete());
}

TEST(EditionMatch, TheConfigurationTellsTheLaterGamesReleasesApart) {
  for (const edition_requirements* edition :
       {&champions(), &champions_gog(), &knights(), &knights_gog(), &queen(),
        &queen_gog(), &gateway(), &gateway_gog(), &treasures(),
        &treasures_gog()}) {
    const edition_match match = match_edition(whole_copy(*edition));
    ASSERT_EQ(match.edition, edition) << edition->id;
    EXPECT_TRUE(match.complete()) << edition->id;
    EXPECT_THAT(match.unclaimed, IsEmpty()) << edition->id;
  }
  const auto different = [](const edition_requirements& steam,
                            const edition_requirements& gog) {
    std::vector<std::string_view> names;
    EXPECT_EQ(steam.artifacts.size(), gog.artifacts.size());
    for (std::size_t i = 0; i < steam.artifacts.size(); ++i) {
      EXPECT_EQ(steam.artifacts[i].name, gog.artifacts[i].name);
      if (steam.artifacts[i].fingerprint != gog.artifacts[i].fingerprint) {
        names.push_back(steam.artifacts[i].name);
      }
    }
    return names;
  };
  EXPECT_THAT(different(champions(), champions_gog()),
              ElementsAre("KRYNN.CFG"));
  EXPECT_THAT(different(knights(), knights_gog()), ElementsAre("DKK.CFG"));
  EXPECT_THAT(different(queen(), queen_gog()), ElementsAre("DISK1\\DQK.CFG"));
  EXPECT_THAT(different(gateway(), gateway_gog()), ElementsAre("GAME.CFG"));
  EXPECT_THAT(different(treasures(), treasures_gog()),
              ElementsAre("START.BAT", "TREASURE.CFG"));

  // The Dark Queen's data is in directories, and its settings are too; a
  // host may give the file's own name or where it is.
  std::vector<offered_file> bare = whole_copy(queen());
  for (offered_file& file : bare) {
    if (file.name == "DISK1\\DQK.CFG") {
      file.name = "DQK.CFG";
      file.digest = digest_of(players_config);
    }
  }
  const edition_match match = match_edition(bare);
  ASSERT_EQ(match.edition, &queen());
  EXPECT_TRUE(match.complete());
}

TEST(EditionMatch, KnowsNothingRatherThanGuessingWhenNothingBelongs) {
  const std::vector<offered_file> offered = {
      {.name = "README.TXT", .digest = digest_of(std::string(64, 'c'))},
      {.name = "SETUP.EXE", .digest = digest_of(std::string(64, 'd'))},
  };
  const edition_match match = match_edition(offered);
  EXPECT_EQ(match.edition, nullptr);
  EXPECT_FALSE(match.complete());
  EXPECT_THAT(match.matched, IsEmpty());
  EXPECT_THAT(match.missing, IsEmpty());
}

TEST(EditionMatch, OneSharedFileNamesTheBaseline) {
  // START.EXE belongs to both rows equally; a tie keeps the earlier row,
  // which is the release sold today.
  const edition_requirements& edition = store();
  const std::vector<offered_file> offered = {
      {.name = edition.boot, .digest = digest_of(edition.fingerprint)}};
  const edition_match match = match_edition(offered);

  ASSERT_EQ(match.edition, &edition);
  EXPECT_EQ(match.matched.size(), 1U);
  EXPECT_THAT(match.unclaimed, IsEmpty());
  EXPECT_GT(match.missing.size(), 1U);
}

// --- Where an edition sits, and what of it is the player's (#397) --------

TEST(EditionFacts, EveryInstallDirectoryIsADirectoryTheMachineCanName) {
  for (const edition_requirements& edition : edition_requirements_table()) {
    const machine::vfs_result<machine::dos_path> install =
        machine::canonicalize_host_path(
            {edition.install.data(), edition.install.size()});
    EXPECT_TRUE(install.ok()) << edition.id << " says " << edition.install;
  }
}

/// `name` inside `directory`, as the machine names it.
machine::dos_path inside(const machine::dos_path& directory,
                         std::string_view name) {
  const machine::vfs_result<machine::dos_path> where =
      machine::canonicalize(directory, {name.data(), name.size()});
  EXPECT_TRUE(where.ok()) << name;
  return where.value;
}

TEST(EditionFacts, NoFileAnEditionShipsIsEverAPlaythroughs) {
  // The ordering trap the save layer's first-match rule has to survive: a
  // copy that saves beside its own game files puts its save directory and
  // its starting directory in one place, and then every file the
  // publisher ships is a candidate for a row. Only the configuration file
  // is named, and as the program's. Checked for every edition, laid out
  // where it installs, against the three save directories a copy can
  // name: its own folder, a folder below it, and the root's `\SAVE`.
  for (const edition_requirements& edition : edition_requirements_table()) {
    const machine::save_layer* layer =
        machine::save_layer_for(digest_of(edition.fingerprint));
    if (!configured(edition)) {
      // Nothing says where it would save, so nothing is a playthrough's.
      EXPECT_EQ(layer, nullptr) << edition.id;
      continue;
    }
    ASSERT_NE(layer, nullptr) << edition.id;
    const machine::vfs_result<machine::dos_path> install =
        machine::canonicalize_host_path(
            {edition.install.data(), edition.install.size()});
    ASSERT_TRUE(install.ok()) << edition.id;

    for (const machine::dos_path& saves :
         {install.value, inside(install.value, "SAVE"),
          inside(machine::dos_path{}, "SAVE")}) {
      const machine::save_layer_places places{
          .save_directory = saves, .current_directory = install.value};
      for (const edition_artifact& artifact : edition.artifacts) {
        if (artifact.kind == artifact_kind::document) {
          continue;
        }
        const machine::save_layer_row row = machine::match_save_file(
            *layer, places, inside(install.value, artifact.name));
        if (artifact.kind == artifact_kind::configuration) {
          ASSERT_NE(row.file, nullptr) << edition.id;
          EXPECT_EQ(row.file->kind, machine::save_file_kind::config)
              << edition.id;
        } else {
          EXPECT_EQ(row.file, nullptr)
              << edition.id << ": " << artifact.name << " was claimed as "
              << (row.file != nullptr
                      ? machine::save_file_kind_name(row.file->kind)
                      : "");
        }
      }
    }
  }
}

}  // namespace
}  // namespace amberfolio::host
