// SPDX-License-Identifier: AGPL-3.0-only
//
// The document edition table. document.h has the reasoning; the hex
// helper it compares through is edition.cpp's, because a fingerprint has
// to mean the same thing whichever table it is in.

#include "amberfolio/machine/document.h"

#include <array>
#include <span>

#include "amberfolio/machine/edition.h"
#include "amberfolio/sha256.h"

namespace amberfolio::machine {
namespace {

/// The documents this tree's facts were gathered against. The journal is
/// the PDF the release sold on GOG ships beside the game (the Steam
/// collection's is a different file, and unrecognized). The code wheel is
/// a PDF of the wheel that neither store ships: GOG ships a code
/// generator application and Steam a different PDF. It gates nothing
/// since the challenge is asked once instead (#290).
///
/// Each name says what a player would call it and which game it belongs
/// to; the title appears nominatively (TRADEMARK.md). Nothing here is a
/// byte of a document: a SHA-256 names a file without carrying any of it,
/// which is exactly what CONTRIBUTING.md permits to be written down.
///
/// **The journal's line arrived with M5-E3b (#214)**, which is the first
/// time anybody sat down with one. Until then this table had a single row
/// and said so at length: a fingerprint is a fact about a file somebody
/// hashed, and nobody had hashed that one. What it took to add it is
/// `docs/journal.md` §3, and the second half of it — where each entry is
/// inside the file — is `hosts/common/src/journal_facts.cpp`. The two are
/// checked against each other in CI, so a document known here and not
/// there fails a test rather than a player's ingestion.
///
/// **The Steam release's two** arrived with #398. Its journal is the same
/// ninety-nine items typeset again as text, and is read out of the
/// document rather than by an engine (`hosts/common/.../journal_text.h`);
/// its code wheel is a row like the one above, a fact that gates nothing
/// since #290.
///
/// **Curse of the Azure Bonds' journal** arrived with #555: the Steam
/// release's, typeset as text with its pictures placed as images, read
/// the same way. The GOG release's arrived with #585: the same journal
/// as page scans, read by an engine out of rectangles measured off them.
///
/// **Secret of the Silver Blades' journal** arrived with #609: the Steam
/// release's, typeset as text with its pictures placed as images. The
/// GOG release's arrived with #633: the same journal as page scans, read
/// by an engine out of rectangles measured off them.
///
/// **Pools of Darkness' journal** is the Steam release's, typeset as text
/// with its pictures placed as images; the GOG release's arrived with
/// #692, page scans of the same booklet.
///
/// **The three Krynn games' journals**, two each: the booklets scanned,
/// with a scanner's text layer over the pages. The two stores' documents
/// have the same pages and are different files.
constexpr std::array<document_edition, 20> table{{
    {.fingerprint =
         "0db301aeac4d2ec1e63b409ca6d3c9d39c63381d6712ff2ce7edc0528c6586fd",
     .name = "Pool of Radiance code wheel, archive release (PDF)",
     .kind = document_kind::code_wheel},
    {.fingerprint =
         "67cbfc0c833b835494310680ad298bc4de1cdcc0168115cc3608c2f6074c737c",
     .name = "Pool of Radiance Adventurer's Journal, archive release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "32b6bc792effc9778999702fa1801c41f58a504a1940ec4ce751ede8898f3f11",
     .name = "Pool of Radiance code wheel, Steam release (PDF)",
     .kind = document_kind::code_wheel},
    {.fingerprint =
         "a31368c35c527ce3f760ffac0596ab96254c79b22f7e89be219c6238954ac1ee",
     .name = "Pool of Radiance Adventurer's Journal, Steam release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "68bd9d4734a232a0a18c44510985e61a489adc17693ecdfb411c6cd2dfec8031",
     .name = "Curse of the Azure Bonds Adventurer's Journal, Steam release "
             "(PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "7c918ead661b353e7da606b9137929f1dee2c9c203408b0b751cf719cd8529bb",
     .name = "Curse of the Azure Bonds Adventurer's Journal, GOG release "
             "(PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "153190ec7189e3cd72cdb608fad54aa89786a5a6b0e959a898c514b45d9e66c3",
     .name = "Secret of the Silver Blades Adventurer's Journal, Steam "
             "release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "f26c90627c1cdb2dfacf92ad3f795545a659c7b8c6d0f44a8996f8f3a9a48a74",
     .name = "Secret of the Silver Blades Adventurer's Journal, GOG release "
             "(PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "3e6286560ae7807f0d1d0409273c1ca7bf8f7c81e0c738910f601cbd907ba70e",
     .name = "Pools of Darkness Adventurer's Journal, Steam release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "6677dc33be83d3fc1769dda9c01417b7a91e3433b7d39cdf9ecaaa995e32f2e8",
     .name = "Pools of Darkness Adventurer's Journal, GOG release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "02ab0d5c19f4fccf30e1f24889b7f9296fa9e28d08850ac4746f7aa925a5db20",
     .name = "Champions of Krynn Adventurer's Journal, Steam release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "d67a6ebea82feedd2a2914665374f77331e056032edc551eb2a15c3abeaa9626",
     .name = "Champions of Krynn Adventurer's Journal, GOG release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "e1d6f873d47156afb75d19bf9b2273d37b23f884a3e827429fb4928f808c4558",
     .name = "Death Knights of Krynn Adventurer's Journal, Steam release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "3c61c6237690c61f9c94c15f1508c8755e64f856786cfe5ad4d7addff6245b8a",
     .name = "Death Knights of Krynn Adventurer's Journal, GOG release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "410a89b7dc04264bb92e5777628d178ebc42540250db03cb9f9ba9ff1bb9088e",
     .name =
         "The Dark Queen of Krynn Adventurer's Journal, Steam release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "7b67f41be2dd934aa6be2ab8d2d9f654a34eeeb23459467ee9292911acd46c18",
     .name = "The Dark Queen of Krynn Adventurer's Journal, GOG release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "3b6dca71d0a3090366bbf14e457eaf7692228b6a8613159ae558c181620d1ddf",
     .name = "Gateway to the Savage Frontier Adventurer's Journal, Steam "
             "release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "1e3588f7738933d802d57499ff9648277dc7f824662240ded6a8f7b19d49ab41",
     .name = "Gateway to the Savage Frontier Adventurer's Journal, GOG release "
             "(PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "2108bbfd9f7bfd8b40b0ea5f891dba6b2ca58ca6f9ab7bd26f4e833d06e259f8",
     .name = "Treasures of the Savage Frontier Adventurer's Journal, Steam "
             "release (PDF)",
     .kind = document_kind::journal},
    {.fingerprint =
         "0d220f6f39f0d8aaa5300e110dfc3acf6b87a9be190b16cdb226f56901f283bd",
     .name = "Treasures of the Savage Frontier Adventurer's Journal, GOG "
             "release (PDF)",
     .kind = document_kind::journal},
}};

}  // namespace

const char* document_kind_name(document_kind kind) noexcept {
  switch (kind) {
    case document_kind::none:
      return "no document";
    case document_kind::code_wheel:
      return "code wheel";
    case document_kind::journal:
      return "journal";
  }
  return "unknown";
}

std::span<const document_edition> known_documents() { return table; }

const document_edition* find_document(const sha256_digest& digest) noexcept {
  for (const document_edition& known : table) {
    if (digest_is(digest, known.fingerprint)) {
      return &known;
    }
  }
  return nullptr;
}

}  // namespace amberfolio::machine
