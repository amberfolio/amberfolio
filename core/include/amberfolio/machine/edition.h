// SPDX-License-Identifier: AGPL-3.0-only
//
// The edition table: which program images this build knows by their
// SHA-256, and what it calls them (M4-F1, #95).
//
// PLAN.md §2 makes the fingerprint the identity of a player's file —
// "facts about the player's files, and the only thing the project ever
// stores about the originals" — and PLAN.md §5 makes it the key a seam
// set is keyed on. This table is the fact side of that: a fingerprint, a
// human name, and nothing else. Which seams apply to an edition is not
// stored here; a seam carries the fingerprints it is about (seam.h), and
// the set that applies to an edition is the set whose fingerprints name
// it. That keeps one fact in one place: a seam's addresses are facts
// about a binary, and the seam is where they live.
//
//
// The unrecognized path is a first-class answer
// ---------------------------------------------
//
// `find_edition()` answering null is not a failure. It is the machine
// saying "I do not know this file", which is the honest thing to say about
// an edition nobody has fingerprinted yet, and the consequence is exactly
// PLAN.md §5's rule: an unrecognized binary runs as a plain machine with
// no seams *available* — not misapplied ones, not guessed ones. Both
// hosts can show the answer, and nothing downstream treats it as an error.
//
// PLAN.md §10 asks which editions to fingerprint at launch. The answer
// is the baseline: the START.EXE that both the release sold on GOG and
// Steam and a third-party repack of it boot, which is the image this
// project's own facts were gathered against. Which *release* a copy is
// — what else it ships, where it is installed — is the host's
// requirement table (`host/edition_facts.h`), not this one. The table is
// built to grow — add a line, with the fingerprint and a name — and
// growing it is a fact-table change, not a mechanism change.
//
//
// What is deliberately not here
// -----------------------------
//
// PDF artifacts — the journal and the code wheel — are M5's, on the same
// primitive (PLAN.md §2); the table below is program images only. And
// nothing here reproduces anything: a SHA-256 names a file without
// carrying a byte of it, which is why CONTRIBUTING.md lists fingerprints
// among the things this project may write down.

#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include "amberfolio/machine/clock.h"
#include "amberfolio/sha256.h"

namespace amberfolio::machine {

/// The sound driver a program is started behind: a program of its own that
/// stays resident, under one name, which the setup copies the chosen one
/// of several over, writing the choice into the configuration file (#710).
struct driver_choice {
  /// The line whose first character is the choice. Zero for a program that
  /// has no such driver.
  std::size_t line{0};
  /// The name the driver is started by, beside the configuration file.
  std::string_view file{};
  /// The choices whose driver drives a device this machine has not got.
  std::string_view unplayed{};
  /// What a copy set to one of those is started as: the choice, and the
  /// file its driver is shipped in.
  char instead{};
  std::string_view instead_file{};
};

/// The configuration file a program reads at startup, which its seller's
/// launcher writes for the machine it is about to start, and which of its
/// lines says what (#551). Lines are numbered from one; each ends at LF,
/// a CR before it being part of the ending.
///
/// A fact about the program, not about the release: the program opens
/// this name relative to the directory it was started in and reads these
/// lines, whatever any launcher wrote into them. `launcher_view.h` reads
/// the sound line and `save_layer.h` the save-directory line.
struct launcher_configuration {
  /// The file's name, as `canonicalize()` leaves a DOS name: upper case,
  /// with the directory it is in when that is not the program's own.
  std::string_view file;
  /// The line whose first character names the sound device.
  std::size_t sound_line{0};
  /// The line that names the save directory. Zero for a file that is not
  /// lines of text, whose path is at `save_at` instead.
  std::size_t save_line{0};
  /// Every letter the program's own setup can put on the sound line,
  /// which is what a host may be asked to start it as (launcher_view.h,
  /// #616): the speaker, the Tandy chip and silence for the first two
  /// programs, and `A` as well for one that offers an AdLib card.
  std::string_view sounds{"PTS"};
  /// For a program behind a resident sound driver, which no letter on a
  /// sound line chooses.
  driver_choice driver{};
  /// In a binary file: the byte offset of a zero-terminated path, and the
  /// directory under that path the program saves in.
  std::size_t save_at{0};
  std::string_view save_under{};
  /// Where the game before this one saved, which is where this one looks for
  /// a party to go on with: a line of its own, or in a binary file the offset
  /// of a whole path. Both zero for a program whose file does not say.
  std::size_t earlier_saves_line{0};
  std::size_t earlier_saves_at{0};
};

/// One known edition: the SHA-256 of its program image, as 64 lowercase
/// hex characters, the name a host shows for it, and the configuration
/// file it reads.
struct edition {
  std::string_view fingerprint;
  std::string_view name;
  /// Empty, with no `file`, for a program that reads none. Such a program
  /// has no sound line to choose and says of no directory that it saves
  /// there: every question a host asks of the file is answered as it is for
  /// a copy without one.
  launcher_configuration configuration{};

  /// The one lower-case word this program is called by where a name has to
  /// be short: a journal store's file name, a key card's row, a page's
  /// setting. No two programs have the same.
  std::string_view word;

  /// The batch file the copy is started with, when it is started with one:
  /// it gets to the program by way of others (launch.h). Empty for a
  /// program that is started by itself.
  std::string_view launcher{};

  /// Whether the program looks for a Sound Blaster, so that a host fits
  /// one (sound_blaster.h). The first three were written before there was
  /// one, and run on a machine without it.
  bool sound_blaster{false};

  /// The speed a host starts it at when nobody has chosen one. The first
  /// three were written for an XT; a program of 1991 that draws 256
  /// colours was not, and crawls on one.
  speed_preset speed{default_speed};

  /// Whether the program has a use for a mouse's right button, where it
  /// reads a mouse at all. A host with a use of its own for that button
  /// (`docs/hosts.md` §8) gives it to a program that has one and keeps it
  /// from a program that has none. True unless it is known to be false.
  bool right_button{true};

  /// Whether the program reads a configuration file at all.
  [[nodiscard]] constexpr bool configured() const noexcept {
    return !configuration.file.empty();
  }
};

/// Every edition this build knows: the baseline (PLAN.md §10, answered
/// for M4) first, then Curse of the Azure Bonds (PLAN.md §7, M9) and
/// Secret of the Silver Blades (PLAN.md §7, M10).
[[nodiscard]] std::span<const edition> known_editions();

/// The edition whose `word` is `word`, or null for a word that is none's.
[[nodiscard]] const edition* find_edition_by_word(
    std::string_view word) noexcept;

/// The configuration of the first known edition whose configuration file
/// is called `leaf` (upper case, as `canonicalize()` leaves it), or null.
/// No two programs this build knows read the same name, which
/// `edition_test.cpp` holds. An empty `leaf` is no file's name, whatever
/// program reads none.
[[nodiscard]] const launcher_configuration* find_configuration(
    std::string_view leaf) noexcept;

/// The edition `digest` names, or null for a program this build does not
/// recognize — in which case the game runs as a plain machine and no
/// seam is available for it (PLAN.md §5).
[[nodiscard]] const edition* find_edition(const sha256_digest& digest) noexcept;

/// Whether `digest` is what `text` spells.
///
/// False for text of the wrong length or with a character that is not
/// hex: a fingerprint that is mistyped names nothing, which is the
/// failure this project wants over one that names everything. Here
/// rather than in sha256.h because it is the comparison the fact tables
/// make — a digest the machine computed against a fingerprint somebody
/// wrote down — and sha256.h knows nothing about fact tables.
[[nodiscard]] bool digest_is(const sha256_digest& digest,
                             std::string_view text) noexcept;

/// Parse 64 hex characters into a digest. False, and `out` untouched,
/// for anything that is not exactly that.
[[nodiscard]] bool parse_digest(std::string_view text,
                                sha256_digest& out) noexcept;

}  // namespace amberfolio::machine
