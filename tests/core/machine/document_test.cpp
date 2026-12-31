// SPDX-License-Identifier: AGPL-3.0-only
//
// The document edition table (document.h, PLAN.md §2 and §5; M5-D3
// #171): what it knows, what it answers for a file it does not, and the
// shape every entry has to have.
//
// `edition_test.cpp` next door is the same suite one artifact over, and
// the two tables are checked the same way on purpose — a fingerprint has
// to mean the same thing whichever of them it is in.
//
// **No document is here.** Every digest below is either this file's own
// invention or the one fact `document.cpp` already keeps, and a
// fingerprint carries no byte of the file it names (CONTRIBUTING.md).
// A test that needed the document itself would be a test nobody without
// the document could run.

#include "amberfolio/machine/document.h"

#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

TEST(DocumentTable, EveryEntryIsAWellFormedFactAboutSomething) {
  // A fingerprint that is mistyped names nothing, which is the failure
  // this project wants over one that names everything (edition.h). So
  // the table is checked for shape rather than trusted to have it.
  EXPECT_FALSE(known_documents().empty())
      << "the baseline is the code wheel of the release every other fact"
         " in this tree was gathered against";
  for (const document_edition& known : known_documents()) {
    sha256_digest parsed;
    EXPECT_TRUE(parse_digest(known.fingerprint, parsed))
        << known.name << " has a fingerprint that is not 64 hex characters";
    EXPECT_FALSE(known.name.empty());
    EXPECT_NE(known.kind, document_kind::none)
        << known.name << " is a document for nothing, which is not a document";
    EXPECT_EQ(find_document(parsed), &known);
  }
}

TEST(DocumentTable, EveryFingerprintIsLowerCaseHex) {
  // The spelling `format_hex` produces, so that a line a host prints and
  // a line somebody adds to this table are comparable by eye.
  for (const document_edition& known : known_documents()) {
    for (const char c : known.fingerprint) {
      const bool digit = c >= '0' && c <= '9';
      const bool lower = c >= 'a' && c <= 'f';
      EXPECT_TRUE(digit || lower) << known.name << " has '" << c << "' in it";
    }
  }
}

TEST(DocumentTable, NoTwoEntriesShareAFingerprint) {
  for (const document_edition& a : known_documents()) {
    for (const document_edition& b : known_documents()) {
      if (&a == &b) {
        continue;
      }
      EXPECT_NE(a.fingerprint, b.fingerprint)
          << a.name << " and " << b.name << " are the same file";
    }
  }
}

TEST(DocumentTable, AnUnknownDocumentIsNull) {
  // Not a failure — the machine saying "I do not know this file", which
  // is the answer PLAN.md §9 asks for and the reason a gate can be
  // fail-closed at all.
  sha256_digest stranger;
  ASSERT_TRUE(parse_digest(
      "0000000000000000000000000000000000000000000000000000000000000000",
      stranger));
  EXPECT_EQ(find_document(stranger), nullptr);
}

TEST(DocumentTable, ADocumentIsNotABinaryAndTheTablesDoNotOverlap) {
  // The two tables are siblings and not one table with a column: a
  // program image is what the machine runs, a document is what the
  // player holds, and nothing should ever be found in both.
  for (const edition& binary : known_editions()) {
    sha256_digest digest;
    ASSERT_TRUE(parse_digest(binary.fingerprint, digest));
    EXPECT_EQ(find_document(digest), nullptr)
        << binary.name << " is in the document table";
  }
  for (const document_edition& document : known_documents()) {
    sha256_digest digest;
    ASSERT_TRUE(parse_digest(document.fingerprint, digest));
    EXPECT_EQ(find_edition(digest), nullptr)
        << document.name << " is in the binary table";
  }
}

TEST(DocumentTable, KnowsOneDocumentOfEachKindPerReleaseItHasSeen) {
  // The journal's line arrived with M5-E3b (#214); until then a
  // fingerprint was a fact about a file nobody had hashed, and this test
  // said so. Two releases' documents are here now (#398): the archive
  // release's and the Steam release's, a code wheel and a journal each;
  // Curse of the Azure Bonds' two journals, the Steam release's
  // (#555) and the GOG release's (#585); and Secret of the Silver Blades'
  // two, the Steam release's (#609) and the GOG release's (#633); and
  // Pools of Darkness' two, the Steam release's and the GOG release's
  // (#692); and the three Krynn and the two Savage Frontier games' two
  // each. No wheel is beside those sixteen, because nothing has been gated
  // on a wheel since #290. The count is what catches a row added without a thought
  // about which kind it is.
  std::size_t wheels = 0;
  std::size_t journals = 0;
  for (const document_edition& known : known_documents()) {
    wheels += known.kind == document_kind::code_wheel ? 1U : 0U;
    journals += known.kind == document_kind::journal ? 1U : 0U;
    EXPECT_NE(known.kind, document_kind::none)
        << known.name << " is in the table as no document at all";
  }
  EXPECT_EQ(wheels, 2U);
  EXPECT_EQ(journals, 18U);
}

TEST(DocumentKindName, IsTheWordsAPersonReads) {
  EXPECT_STREQ(document_kind_name(document_kind::none), "no document");
  EXPECT_STREQ(document_kind_name(document_kind::code_wheel), "code wheel");
  EXPECT_STREQ(document_kind_name(document_kind::journal), "journal");
}

}  // namespace
}  // namespace amberfolio::machine
