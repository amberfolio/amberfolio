// SPDX-License-Identifier: AGPL-3.0-only
//
// The program profiles (program_profile.h): the list, and the lookup by a
// program image's digest.

#include "amberfolio/machine/program_profile.h"

#include <array>
#include <span>

#include "amberfolio/machine/edition.h"
#include "amberfolio/sha256.h"

namespace amberfolio::machine {
namespace {

constexpr std::array<const program_profile*, 8> profiles{
    &pool_of_radiance,
    &curse_of_the_azure_bonds,
    &secret_of_the_silver_blades,
    &pools_of_darkness,
    &champions_of_krynn,
    &death_knights_of_krynn,
    &gateway_to_the_savage_frontier,
    &treasures_of_the_savage_frontier};

}  // namespace

std::span<const program_profile* const> program_profiles() noexcept {
  return profiles;
}

const program_profile* find_program_profile(
    const sha256_digest& digest) noexcept {
  for (const program_profile* known : profiles) {
    if (digest_is(digest, known->fingerprint)) {
      return known;
    }
  }
  return nullptr;
}

}  // namespace amberfolio::machine
