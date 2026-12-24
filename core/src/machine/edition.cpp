// SPDX-License-Identifier: AGPL-3.0-only
//
// The edition table, and the two hex helpers every fact table compares
// through. edition.h has the reasoning.

#include "amberfolio/machine/edition.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace amberfolio::machine {
namespace {

/// One hex character as a nibble, or 0xFF for anything that is not one.
[[nodiscard]] std::uint8_t nibble(char c) noexcept {
  if (c >= '0' && c <= '9') {
    return static_cast<std::uint8_t>(c - '0');
  }
  if (c >= 'a' && c <= 'f') {
    return static_cast<std::uint8_t>(c - 'a' + 10);
  }
  if (c >= 'A' && c <= 'F') {
    return static_cast<std::uint8_t>(c - 'A' + 10);
  }
  return 0xFF;
}

/// The baseline: the program image every address in this build's seam
/// tables is a fact about. It is one image in two releases — the one sold
/// on GOG and Steam, and a third-party repack of it that the facts were
/// first gathered on — and a machine edition is a program image, so it is
/// one row here and two in the host's requirement table
/// (`host/edition_facts.h`). Named for what a player would recognize,
/// with the file the fingerprint is of, so a listing says which of a
/// directory's files it was looking at. The title appears nominatively
/// (TRADEMARK.md) — it says which game the edition is an edition of, and
/// nothing more.
///
/// The second row is the program the Steam release of Curse of the Azure
/// Bonds boots, which identifies itself as v1.3 (PLAN.md §7, M9). Its
/// facts are a profile of its own (`program_profile.h`), and a seam is
/// available on it where the seam's fingerprints name that profile.
///
/// The third row is the program the Steam release of Secret of the
/// Silver Blades boots, which identifies itself as version 1.30 (PLAN.md
/// §7, M10). It has no profile yet, and so no seam.
///
/// Each row's configuration file was read off the copies themselves:
/// `POOL.CFG` has five lines with the save directory on the fourth,
/// `CURSE.CFG` four with the save directory on the third, and
/// `BLADES.CFG` nineteen with the save directory on the fourth, after a
/// line the other two do not have (the alternate input: a joystick, a
/// mouse or neither). All three say the sound device on the second.
constexpr std::array<edition, 4> table{{
    {.fingerprint =
         "d825df2b174675c9088ba1489488bdeebe66ad2a22943f17d3a198e60b6a07bd",
     .name = "Pool of Radiance (START.EXE)",
     .configuration =
         {.file = "POOL.CFG", .sound_line = 2, .save_line = 4, .sounds = "PTS"},
     .word = "pool"},
    {.fingerprint =
         "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd",
     .name = "Curse of the Azure Bonds (START.EXE)",
     .configuration = {.file = "CURSE.CFG",
                       .sound_line = 2,
                       .save_line = 3,
                       .sounds = "PTS"},
     .word = "curse"},
    {.fingerprint =
         "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e",
     .name = "Secret of the Silver Blades (START.EXE)",
     .configuration = {.file = "BLADES.CFG",
                       .sound_line = 2,
                       .save_line = 4,
                       .sounds = "ATPS"},
     .word = "blades"},
    // Its first line is a digit and names the resident driver beside it,
    // SND.COM, which the two have to agree on: so it is started as it is
    // configured, and no line of it is this machine's to choose.
    {.fingerprint =
         "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69",
     .name = "Pools of Darkness (GAME.EXE)",
     .configuration = {.file = "POOL4.CFG",
                       .sound_line = 0,
                       .save_line = 4,
                       .sounds = "123456"},
     .word = "pools",
     .launcher = "START.BAT",
     .sound_blaster = true,
     .speed = speed_preset::pc_386},
}};

}  // namespace

std::span<const edition> known_editions() { return table; }

const launcher_configuration* find_configuration(
    std::string_view leaf) noexcept {
  for (const edition& known : table) {
    if (known.configuration.file == leaf) {
      return &known.configuration;
    }
  }
  return nullptr;
}

const edition* find_edition(const sha256_digest& digest) noexcept {
  for (const edition& known : table) {
    if (digest_is(digest, known.fingerprint)) {
      return &known;
    }
  }
  return nullptr;
}

bool digest_is(const sha256_digest& digest, std::string_view text) noexcept {
  if (text.size() != sha256_digest::text_length) {
    return false;
  }
  // A byte at a time, and the first that differs is the answer: a seam asks
  // which program this is at every key the program polls for.
  for (std::size_t i = 0; i < sha256_digest::byte_length; ++i) {
    const std::uint8_t high = nibble(text[i * 2]);
    const std::uint8_t low = nibble(text[(i * 2) + 1]);
    if (high == 0xFF || low == 0xFF ||
        static_cast<std::uint8_t>((high << 4U) | low) != digest.bytes[i]) {
      return false;
    }
  }
  return true;
}

bool parse_digest(std::string_view text, sha256_digest& out) noexcept {
  if (text.size() != sha256_digest::text_length) {
    return false;
  }
  sha256_digest parsed;
  for (std::size_t i = 0; i < sha256_digest::byte_length; ++i) {
    const std::uint8_t high = nibble(text[i * 2]);
    const std::uint8_t low = nibble(text[i * 2 + 1]);
    if (high == 0xFF || low == 0xFF) {
      return false;
    }
    parsed.bytes[i] = static_cast<std::uint8_t>((high << 4U) | low);
  }
  out = parsed;
  return true;
}

}  // namespace amberfolio::machine
