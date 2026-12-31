// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/machine/attention.h"

#include <array>
#include <cstdint>

#include "amberfolio/machine/clock.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "dark_queen.h"
#include "scene_parts.h"
#include "seam_builtin.h"
#include "tithe.h"
#include "tithe_scene.h"

namespace amberfolio::machine {
namespace {

constexpr std::array<const program_profile*, 7> profiles{
    &pool_of_radiance,
    &curse_of_the_azure_bonds,
    &secret_of_the_silver_blades,
    &pools_of_darkness,
    &champions_of_krynn,
    &death_knights_of_krynn,
    &treasures_of_the_savage_frontier};

/// Whether the program's own mode says it is fighting.
[[nodiscard]] bool fighting(const machine& box) noexcept {
  const seam_engine& seams = box.seams();
  if (!seams.have_program() || !seams.image_resident()) {
    return false;
  }
  if (digest_is(seams.program(), dark_queen::fingerprint)) {
    const scene_memory now(
        box.memory().ram(),
        seams.image_base() + dark_queen::at(dark_queen::dgroup_paragraph, 0));
    return now.data_word(dark_queen::data_mode) == dark_queen::mode_combat;
  }
  if (digest_is(seams.program(), tithe::fingerprint)) {
    return tithe::is_fighting(box.memory().ram(), seams.image_base());
  }
  for (const program_profile* profile : profiles) {
    if (digest_is(seams.program(), profile->fingerprint)) {
      const scene_memory now(box.memory().ram(),
                             seams.image_base() + profile->dgroup_offset());
      return now.data(profile->data_game_mode) == profile->mode_combat;
    }
  }
  return false;
}

/// Whether `message-pause` is holding a line up.
[[nodiscard]] bool holding_a_message(const machine& box) noexcept {
  const seam_engine& seams = box.seams();
  if (seams.status(message_pause_id).state != seam_state::on) {
    return false;
  }
  const std::uint32_t until =
      (std::uint32_t{seams.scratch(message_pause_id, message_hold_scratch + 1)}
       << 16U) |
      seams.scratch(message_pause_id, message_hold_scratch);
  return message_hold_stamp(box.time()) < until;
}

}  // namespace

void note_message_hold(const machine& box, seam_context& ctx,
                       std::uint16_t milliseconds) {
  const std::uint32_t until = message_hold_stamp(
      box.time() + ((ticks{milliseconds} * pit_input_hz) / 1000U));
  ctx.set_scratch(message_hold_scratch, static_cast<std::uint16_t>(until));
  ctx.set_scratch(message_hold_scratch + 1,
                  static_cast<std::uint16_t>(until >> 16U));
}

void message_hold_ends(seam_context& ctx) {
  ctx.set_scratch(message_hold_scratch, 0);
  ctx.set_scratch(message_hold_scratch + 1, 0);
}

attention attention_now(const machine& box) noexcept {
  if (fighting(box)) {
    return attention::fight;
  }
  return holding_a_message(box) ? attention::message : attention::none;
}

}  // namespace amberfolio::machine
