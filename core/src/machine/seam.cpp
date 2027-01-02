// SPDX-License-Identifier: AGPL-3.0-only
//
// seam.h has the design; this is the registry, the arming and the
// dispatch it promises.

#include "amberfolio/machine/seam.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/document.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/fingerprint.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/service_floor.h"

namespace amberfolio::machine {

seam_reading seam_reading_of(const seam_status& row) noexcept {
  // `armed` first, because every sentence below is about a seam that is
  // placed and could act. An inert one already says `inert` and why.
  if (!row.armed) {
    return seam_reading::nothing_to_say;
  }
  if (row.view) {
    return seam_reading::changes_only_the_picture;
  }
  // An outstanding pull is what the person is waiting on, so it outranks
  // whatever the seam did earlier in the run — and the two ways of
  // waiting mean opposite things. Declined is the seam working and
  // refusing; not-reached is the program not having been there.
  if (row.waiting) {
    return row.declined != 0 ? seam_reading::pulled_and_declined
                             : seam_reading::pulled_and_not_served;
  }
  // It acted, and nothing is outstanding. **No warning may be printed
  // past this line** — that is the whole of #163's defect: a seam served
  // by a point with no address reports `fired=1 reached=0`, and every
  // reading keyed on `reached == 0` called that a broken address table.
  if (row.fired != 0) {
    return row.trigger ? seam_reading::served : seam_reading::nothing_to_say;
  }
  if (row.trigger && row.reached != 0) {
    return seam_reading::reached_and_never_pulled;
  }
  // #131's warning, and it is a claim about an address: only for a seam
  // that has one, and only when the program never went to it.
  if (row.addressed && row.reached == 0) {
    return seam_reading::never_reached;
  }
  return seam_reading::nothing_to_say;
}

const char* seam_reading_text(seam_reading reading) noexcept {
  switch (reading) {
    case seam_reading::nothing_to_say:
      return "";
    case seam_reading::served:
      return " - pulled, and served";
    case seam_reading::pulled_and_not_served:
      return " - pulled, and its point not reached since";
    case seam_reading::pulled_and_declined:
      return " - pulled, and not served: what it was offered is not what its"
             " facts describe";
    case seam_reading::reached_and_never_pulled:
      return " - reached, and never pulled; this seam acts only when asked";
    case seam_reading::changes_only_the_picture:
      return " - changes only how the picture is shown, never the game";
    case seam_reading::never_reached:
      return " - armed and never reached; its point may not be where its facts"
             " say";
  }
  return "";
}

const char* seam_reason_name(seam_reason reason) noexcept {
  switch (reason) {
    case seam_reason::none:
      return "none";
    case seam_reason::unknown_seam:
      return "unknown_seam";
    case seam_reason::no_program:
      return "no_program";
    case seam_reason::wrong_binary:
      return "wrong_binary";
    case seam_reason::schema_mismatch:
      return "schema_mismatch";
    case seam_reason::module_not_resident:
      return "module_not_resident";
    case seam_reason::document_not_presented:
      return "document_not_presented";
    case seam_reason::point_not_recognized:
      return "point_not_recognized";
    case seam_reason::call_did_not_return:
      return "call_did_not_return";
    case seam_reason::too_many_points:
      return "too_many_points";
    case seam_reason::no_room:
      return "no_room";
    case seam_reason::not_triggered:
      return "not_triggered";
    case seam_reason::not_enabled:
      return "not_enabled";
    case seam_reason::no_setting:
      return "no_setting";
    case seam_reason::setting_out_of_range:
      return "setting_out_of_range";
  }
  return "unknown";
}

const char* seam_state_name(seam_state state) noexcept {
  switch (state) {
    case seam_state::off:
      return "off";
    case seam_state::on:
      return "on";
    case seam_state::unavailable:
      return "unavailable";
  }
  return "unknown";
}

const char* seam_event_kind_name(seam_event_kind kind) noexcept {
  switch (kind) {
    case seam_event_kind::enabled:
      return "on";
    case seam_event_kind::disabled:
      return "off";
    case seam_event_kind::armed:
      return "armed";
    case seam_event_kind::inert:
      return "inert";
    case seam_event_kind::refused:
      return "refused";
    case seam_event_kind::pulled:
      return "pulled";
    case seam_event_kind::served:
      return "served";
  }
  return "unknown";
}

const char* seam_host_service_name(seam_host_service which) noexcept {
  switch (which) {
    case seam_host_service::journal_open:
      return "journal-open";
    case seam_host_service::automap_update:
      return "automap-update";
    case seam_host_service::journal_seen:
      return "journal-seen";
    case seam_host_service::code_wheel_answered:
      return "code-wheel-answered";
    case seam_host_service::journal_art:
      return "journal-art";
  }
  return "unknown";
}

// --- seam_context -----------------------------------------------------------

bool seam_context::inject_keystroke(std::uint8_t scancode, std::uint8_t ascii) {
  return box_->inject_keystroke(static_cast<std::uint16_t>(
      (static_cast<std::uint16_t>(scancode) << 8U) | ascii));
}

void seam_context::redirect(std::uint16_t cs, std::uint16_t ip) {
  cpu::registers& regs = box_->processor().regs();
  regs[cpu::sreg::cs] = cs;
  regs.ip = ip;
}

bool seam_context::call_host(seam_host_service which, std::uint32_t argument) {
  seam_host_services* host = engine_->host();
  if (host == nullptr) {
    return false;
  }
  host->serve(*box_, which, argument);
  // After `serve()` and not before: the count means "a host answered
  // this", and a call that has not been answered yet has not been
  // answered (seam.h's `host_calls`). The argument is recorded with it,
  // so the pair a reader sees is always the same call.
  const auto slot = static_cast<std::size_t>(which);
  ++engine_->host_calls_[slot];
  engine_->host_arguments_[slot] = argument;
  return true;
}

bool seam_context::place_bytes(std::span<const std::uint8_t> bytes,
                               std::uint16_t& segment, std::uint16_t& offset) {
  if (bytes.empty() || inside_batch_) {
    return false;
  }
  engine_->open_batch(*box_, id_);
  if (engine_->call_.placed + bytes.size() > seam_engine::max_call_bytes) {
    return false;
  }
  engine_->call_.placed += bytes.size();
  cpu::registers& regs = box_->processor().regs();
  // Rounded up to a word, so the frame the calls are built on stays
  // word-aligned — an odd SP is not wrong on an 8086 and is not what the
  // program's own code ever leaves either.
  const auto span = static_cast<std::uint16_t>((bytes.size() + 1U) & ~1U);
  if (regs[cpu::reg16::sp] < span) {
    return false;  // no stack: the seam says nothing rather than wrapping.
  }
  regs[cpu::reg16::sp] =
      static_cast<std::uint16_t>(regs[cpu::reg16::sp] - span);
  segment = regs[cpu::sreg::ss];
  offset = regs[cpu::reg16::sp];
  // Through the bus, like every other thing a seam writes: this is the
  // program's own stack and the program's own memory map answers for it.
  for (std::size_t nth = 0; nth < bytes.size(); ++nth) {
    box_->processor().write_byte(
        segment, static_cast<std::uint16_t>(offset + nth), bytes[nth]);
  }
  return true;
}

bool seam_context::call_program(std::uint16_t segment, std::uint16_t offset,
                                std::span<const std::uint16_t> words) {
  if (words.size() > seam_engine::max_call_words || inside_batch_) {
    return false;
  }
  engine_->open_batch(*box_, id_);
  seam_engine::call_batch& batch = engine_->call_;
  if (batch.count == seam_engine::max_calls) {
    return false;
  }
  seam_engine::queued_call& queued = batch.call[batch.count];
  queued.segment = segment;
  queued.offset = offset;
  queued.words = static_cast<std::uint8_t>(words.size());
  for (std::size_t nth = 0; nth < words.size(); ++nth) {
    queued.word[nth] = words[nth];
  }
  ++batch.count;
  return true;
}

std::uint16_t seam_context::scratch(unsigned slot) const noexcept {
  const std::size_t at = engine_->index_of(id_);
  if (at == seam_engine::max_seams || slot >= seam_engine::scratch_words) {
    return 0;
  }
  return engine_->slots_[at].scratch[slot];
}

void seam_context::set_scratch(unsigned slot, std::uint16_t value) noexcept {
  const std::size_t at = engine_->index_of(id_);
  if (at == seam_engine::max_seams || slot >= seam_engine::scratch_words) {
    return;
  }
  engine_->slots_[at].scratch[slot] = value;
}

std::uint16_t seam_context::setting() const noexcept {
  return engine_->setting(id_);
}

void seam_context::offer_at(ticks moment) noexcept {
  engine_->offer_moment(id_, true, moment);
}

void seam_context::withdraw_offer() noexcept {
  engine_->offer_moment(id_, false, ticks{});
}

bool seam_context::offered() const noexcept {
  const std::size_t at = engine_->index_of(id_);
  return at != seam_engine::max_seams && engine_->slots_[at].offered;
}

void seam_context::hold(bool holding) noexcept {
  const std::size_t at = engine_->index_of(id_);
  if (at == seam_engine::max_seams || !engine_->slots_[at].enabled) {
    return;  // a stop, run for a seam that is off, holds nothing any more.
  }
  engine_->slots_[at].holding = holding;
}

void seam_context::hold_for_points(bool holding) noexcept {
  const std::size_t at = engine_->index_of(id_);
  if (at == seam_engine::max_seams || !engine_->slots_[at].enabled) {
    return;
  }
  engine_->slots_[at].held_for_points = holding;
}

bool seam_context::stopping() const noexcept {
  const std::size_t at = engine_->index_of(id_);
  return at != seam_engine::max_seams && engine_->slots_[at].stopping;
}

std::uint16_t seam_engine::scratch(std::string_view id,
                                   unsigned word) const noexcept {
  const std::size_t at = index_of(id);
  if (at == max_seams || word >= scratch_words) {
    return 0;
  }
  return slots_[at].scratch[word];
}

void seam_context::decline(seam_reason why) {
  declined_ = true;
  engine_->note_decline(id_, why);
}

// --- seam_engine -------------------------------------------------------------

seam_engine::seam_engine(diagnostics* log) noexcept : log_(log) {
  // The fixes first, so that they are the first slots and a listed index
  // is a slot index less `fixes_`.
  for (const seam_definition& seam : built_in_fixes()) {
    static_cast<void>(add(seam));
  }
  fixes_ = registered_;
  for (const seam_definition& seam : all_seams()) {
    // The build's own table cannot overflow the registry or repeat an id
    // — that would be a mistake in this tree, caught by the unit suite
    // rather than by a refusal nobody reads — so the answer is dropped.
    static_cast<void>(add(seam));
  }
}

bool seam_engine::add(const seam_definition& seam) noexcept {
  if (registered_ == max_seams || index_of(seam.id) != max_seams) {
    return false;
  }
  slots_[registered_] = {.seam = &seam, .setting = seam.setting.initial};
  ++registered_;
  return true;
}

std::size_t seam_engine::index_of(std::string_view id) const noexcept {
  for (std::size_t i = 0; i < registered_; ++i) {
    if (slots_[i].seam->id == id) {
      return i;
    }
  }
  return max_seams;
}

std::size_t seam_engine::listed_index_of(std::string_view id) const noexcept {
  const std::size_t index = index_of(id);
  return is_fix(index) ? max_seams : index;
}

const seam_definition* seam_engine::find(std::string_view id) const noexcept {
  const std::size_t index = listed_index_of(id);
  return index == max_seams ? nullptr : slots_[index].seam;
}

std::span<const seam_point> points_on(const seam_definition& seam,
                                      const sha256_digest& program) noexcept {
  for (const seam_program_points& own : seam.programs) {
    if (digest_is(program, own.fingerprint)) {
      return own.points;
    }
  }
  return seam.points;
}

bool seam_engine::applies(const seam_definition& seam) const noexcept {
  if (!have_program_) {
    return false;
  }
  for (const std::string_view fingerprint : seam.fingerprints) {
    if (digest_is(digest_, fingerprint)) {
      return true;
    }
  }
  return false;
}

seam_engine::module_anchor seam_engine::anchor_of(
    const seam_module& module) const noexcept {
  if (module.has_load_segment()) {
    return {.at = image_base() + module.load_segment_at};
  }
  if (module.has_loaded_flag()) {
    return {.at = image_base() + module.loaded_flag_at,
            .linked = static_cast<std::uint16_t>(image_segment_ +
                                                 module.linked_paragraph),
            .loaded_bits = module.loaded_flag_bits};
  }
  return {};
}

bool seam_engine::module_resident(const seam_module& module) const noexcept {
  if (!image_resident_) {
    return false;
  }
  if (module.is_resident_image()) {
    return true;
  }
  if (const module_anchor anchor = anchor_of(module); anchor.known()) {
    return segment_now(anchor) != 0;
  }
  return overlays_ != nullptr && overlays_->resident(module) != nullptr;
}

bool seam_engine::some_module_resident(
    const seam_definition& seam) const noexcept {
  // Any, not every (#477): `dispatch` offers each point on its own, so a
  // seam with one module in memory acts there while another is out, and
  // a status that called it inert would be calling a working seam broken.
  const std::span<const seam_point> points = points_on(seam, digest_);
  if (points.empty()) {
    return true;  // Nothing is needed, so nothing is missing.
  }
  for (const seam_point& point : points) {
    if (module_resident(point.module)) {
      return true;
    }
  }
  return false;
}

seam_reason seam_engine::blocking_reason(
    const seam_definition& seam) const noexcept {
  // The gate first, and seam.h says why: it is the condition a *person*
  // can do something about.
  if (!holds_document(seam.gate)) {
    return seam_reason::document_not_presented;
  }
  if (!image_resident_ || !some_module_resident(seam)) {
    return seam_reason::module_not_resident;
  }
  return seam_reason::none;
}

const document_edition* seam_engine::present_document(
    const sha256_digest& digest) {
  const document_edition* known = find_document(digest);
  if (known == nullptr) {
    for (std::size_t i = 0; i < extra_documents_count_; ++i) {
      if (digest_is(digest, extra_documents_[i]->fingerprint)) {
        known = extra_documents_[i];
        break;
      }
    }
  }
  if (known == nullptr) {
    // Unrecognized, and that is an answer rather than a failure
    // (document.h). Nothing is satisfied and nothing is remembered: a
    // gate that armed on a document this build cannot name would be a
    // gate that armed on anything.
    return nullptr;
  }
  for (std::size_t i = 0; i < documents_; ++i) {
    if (presented_[i] == known) {
      return known;  // Presenting the same document twice is presenting it.
    }
  }
  if (documents_ < max_documents) {
    presented_[documents_++] = known;
  }
  // A document arriving changes what can be armed, exactly as `enable()`
  // does — so the armed table is rebuilt here for the same reason it is
  // rebuilt there. Without this a gated seam would report `armed` from
  // `status()` (which asks the machine afresh) and have no point in the
  // table for `dispatch()` to compare against, which is #131's
  // disagreement between a claim and a fact, arranged on purpose.
  //
  // Configuration, like every other caller of this: a host presents a
  // document between `run()` calls and never from inside one.
  arm_all(overlays_);
  return known;
}

bool seam_engine::add_document(const document_edition& document) noexcept {
  if (extra_documents_count_ == max_documents) {
    return false;
  }
  extra_documents_[extra_documents_count_++] = &document;
  return true;
}

bool seam_engine::holds_document(document_kind kind) const noexcept {
  if (kind == document_kind::none) {
    return true;  // Nothing is needed, so nothing is missing.
  }
  for (std::size_t i = 0; i < documents_; ++i) {
    if (presented_[i]->kind == kind) {
      return true;
    }
  }
  return false;
}

const document_edition* seam_engine::document_at(
    std::size_t nth) const noexcept {
  return nth < documents_ ? presented_[nth] : nullptr;
}

seam_status seam_engine::status(std::size_t index) const noexcept {
  return index >= count() ? seam_status{} : slot_status(index + fixes_);
}

seam_status seam_engine::fix_status(std::string_view id) const noexcept {
  const std::size_t index = index_of(id);
  return is_fix(index) ? slot_status(index) : seam_status{};
}

seam_status seam_engine::slot_status(std::size_t index) const noexcept {
  if (index >= registered_) {
    return {};
  }
  const slot& s = slots_[index];
  seam_status out{.id = s.seam->id, .about = s.seam->about};
  out.view = s.seam->view;
  out.starts_on = s.seam->starts_on;

  if (s.seam->schema != seam_schema_version) {
    out.state = seam_state::unavailable;
    out.reason = seam_reason::schema_mismatch;
    return out;
  }
  if (!have_program_) {
    out.state = seam_state::unavailable;
    out.reason = seam_reason::no_program;
    return out;
  }
  if (!applies(*s.seam)) {
    out.state = seam_state::unavailable;
    out.reason = seam_reason::wrong_binary;
    return out;
  }
  out.state = s.enabled ? seam_state::on : seam_state::off;
  out.stopping = s.stopping;
  out.trigger = s.seam->trigger;
  out.waiting = s.waiting;
  out.pulled_at = s.pulled_at;
  out.waited = s.waited;
  out.reached = s.reached;
  // Asked of the machine rather than read off `slot`, because a module
  // qualified by the program's own record can come and go without any
  // event this engine is told about (#131). A host that prints a listing
  // gets the answer as of the moment it asked.
  const seam_reason blocked = blocking_reason(*s.seam);
  const bool armed = s.enabled && blocked == seam_reason::none;
  out.armed = armed;
  out.reason = s.enabled ? blocked : seam_reason::none;
  out.fired = s.fired;
  out.declined = s.declined;
  // A fact about the definition rather than about the run, and worked
  // out here so that no host has to walk a point table to say one
  // sentence (#163).
  out.addressed = false;
  for (const seam_point& point : points_on(*s.seam, digest_)) {
    if (!point.at_every_step && !point.at_moment) {
      out.addressed = true;
      break;
    }
  }
  return out;
}

seam_status seam_engine::status(std::string_view id) const noexcept {
  const std::size_t index = listed_index_of(id);
  return index == max_seams ? seam_status{} : slot_status(index);
}

bool seam_engine::armed(std::string_view id) const noexcept {
  const std::size_t index = listed_index_of(id);
  // Most are off, and a seam that is off needs no more asking.
  return index != max_seams && slots_[index].enabled &&
         slot_status(index).armed;
}

void seam_engine::loaded(const sha256_digest& digest,
                         std::uint16_t image_segment, const edition* treat_as) {
  clear();
  file_digest_ = digest;
  digest_ = digest;
  edition_ = find_edition(digest);
  if (treat_as != nullptr && parse_digest(treat_as->fingerprint, digest_)) {
    edition_ = treat_as;
  }
  image_segment_ = image_segment;
  image_resident_ = true;
  have_program_ = true;
  // The fixes come on with the program they name, and nothing turns them
  // off but the next program.
  for (std::size_t i = 0; i < fixes_; ++i) {
    if (slots_[i].seam->schema == seam_schema_version &&
        applies(*slots_[i].seam)) {
      static_cast<void>(enable_slot(i));
    }
  }
}

void seam_engine::expected(const sha256_digest& digest,
                           const edition* treat_as) {
  loaded(digest, 0, treat_as);
  image_gone();
}

void seam_engine::image_placed(std::uint16_t image_segment) {
  image_segment_ = image_segment;
  image_resident_ = true;
  arm_all(overlays_);
}

void seam_engine::image_gone() {
  image_segment_ = 0;
  image_resident_ = false;
  // A call made into the program goes with it, and so does what a seam was
  // holding for a point the program will not reach.
  call_ = call_batch{};
  for (std::size_t i = 0; i < registered_; ++i) {
    slots_[i].held_for_points = false;
    if (slots_[i].stopping) {
      static_cast<void>(finish_disable(i));
    }
  }
  arm_all(overlays_);
}

bool seam_engine::identify(filesystem& fs, const dos_path& path,
                           std::uint16_t image_segment) {
  const vfs_result<sha256_digest> digest = fingerprint_file(fs, path);
  if (!digest.ok()) {
    clear();
    return false;
  }
  loaded(digest.value, image_segment);
  return true;
}

void seam_engine::clear() noexcept {
  for (std::size_t i = 0; i < registered_; ++i) {
    slots_[i].enabled = false;
    slots_[i].reason = seam_reason::none;
    slots_[i].armed = false;
    // The latch goes with the enable it belongs to: a machine with no
    // program has nothing to pull a trigger on (#161).
    slots_[i].waiting = false;
    slots_[i].pulled_at = ticks{};
    slots_[i].waited = ticks{};
    // And so does a moment, for the same reason (#538), and a stop owed
    // for one: what it would put back, a reset puts back itself (#540).
    slots_[i].offered = false;
    slots_[i].moment = ticks{};
    slots_[i].holding = false;
    slots_[i].stop_owed = false;
    // And a switch-off that was waiting for a point of its own (#657):
    // the seam is simply off, as everything is, and what it held is the
    // reset machine's to put back.
    slots_[i].held_for_points = false;
    slots_[i].stopping = false;
  }
  stops_owed_ = 0;
  stopping_ = 0;
  enabled_ = 0;
  points_ = {};
  armed_ = 0;
  rebuild_filter();
  have_program_ = false;
  image_resident_ = false;
  edition_ = nullptr;
  // The host-service record goes with them (#169): it is bookkeeping
  // about what this configuration did, and a machine with no program has
  // done none of it. The attached host itself stays, the way an attached
  // device does — `set_host()` is a wiring decision and `clear()` is not.
  host_calls_ = {};
  host_arguments_ = {};
  // And so does a batch, with nothing put back (#527). Its snapshot is
  // the registers of a run that is over; restoring it onto the next boot
  // is what made a stopped Encamp Fix draw its box from a fresh DGROUP,
  // or wander into a loop on the loading screen.
  call_ = call_batch{};
}

std::uint64_t seam_engine::host_calls(seam_host_service which) const noexcept {
  return host_calls_[static_cast<std::size_t>(which)];
}

std::uint32_t seam_engine::host_argument(
    seam_host_service which) const noexcept {
  return host_arguments_[static_cast<std::size_t>(which)];
}

std::size_t seam_engine::enabled_count() const noexcept {
  std::size_t listed = 0;
  for (std::size_t i = fixes_; i < registered_; ++i) {
    listed += slots_[i].enabled ? 1U : 0U;
  }
  return listed;
}

std::string_view seam_engine::enabled_id(std::size_t nth) const noexcept {
  for (std::size_t i = fixes_; i < registered_; ++i) {
    if (!slots_[i].enabled) {
      continue;
    }
    if (nth == 0) {
      return slots_[i].seam->id;
    }
    --nth;
  }
  return {};
}

seam_error seam_engine::enable(std::string_view id) {
  const std::size_t index = listed_index_of(id);
  if (index == max_seams) {
    report(id, seam_event_kind::refused, seam_reason::unknown_seam);
    return seam_reason::unknown_seam;
  }
  slot& s = slots_[index];
  if (s.seam->schema != seam_schema_version) {
    report(id, seam_event_kind::refused, seam_reason::schema_mismatch);
    return seam_reason::schema_mismatch;
  }
  if (!have_program_) {
    report(id, seam_event_kind::refused, seam_reason::no_program);
    return seam_reason::no_program;
  }
  if (!applies(*s.seam)) {
    report(id, seam_event_kind::refused, seam_reason::wrong_binary);
    return seam_reason::wrong_binary;
  }
  return enable_slot(index);
}

seam_error seam_engine::enable_slot(std::size_t index) {
  slot& s = slots_[index];
  const std::string_view id = s.seam->id;
  if (s.enabled) {
    if (s.stopping) {
      // Switched on again before it had finished going off (#657): the
      // switch-off is cancelled, and the seam carries on with what it
      // holds, as it was.
      s.stopping = false;
      --stopping_;
    }
    return seam_reason::none;
  }

  // Room, before anything is changed: a seam that would not fit is
  // refused whole rather than half-armed. A sibling in its group is about
  // to make room of its own, so its points are not counted.
  const auto sibling = [&s](const slot& other) {
    return !s.seam->group.empty() && &other != &s &&
           other.seam->group == s.seam->group;
  };
  std::size_t wanted = points_on(*s.seam, digest_).size();
  for (std::size_t i = 0; i < registered_; ++i) {
    if (slots_[i].enabled && !sibling(slots_[i])) {
      wanted += points_on(*slots_[i].seam, digest_).size();
    }
  }
  if (wanted > max_points) {
    report(id, seam_event_kind::refused, seam_reason::too_many_points);
    return seam_reason::too_many_points;
  }

  // Alternatives: the sibling goes off first, so it says so and its
  // points come down with it. At once, whatever it holds: two of a group
  // on together is the thing a group exists to rule out, even for the
  // moment a stopping one would take (#657).
  for (std::size_t i = 0; i < registered_; ++i) {
    if (slots_[i].enabled && sibling(slots_[i])) {
      static_cast<void>(finish_disable(i));
    }
  }

  s.enabled = true;
  s.declined = 0;  // A fresh enable asks the question again.
  s.fired = 0;
  s.scratch = {};  // And a seam's own words start empty (#189).
  s.reached = 0;
  s.waiting = false;
  s.pulled_at = ticks{};
  s.waited = ticks{};
  s.offered = false;
  s.moment = ticks{};
  s.holding = false;
  s.held_for_points = false;
  ++enabled_;
  report(id, seam_event_kind::enabled, seam_reason::none);
  arm_all(overlays_);
  return seam_reason::none;
}

seam_error seam_engine::disable(std::string_view id) {
  const std::size_t index = listed_index_of(id);
  if (index == max_seams) {
    report(id, seam_event_kind::refused, seam_reason::unknown_seam);
    return seam_reason::unknown_seam;
  }
  slot& s = slots_[index];
  if (!s.enabled || s.stopping) {
    return seam_reason::none;
  }
  if (s.held_for_points && s.armed) {
    // Something of the program's is out that only a point of this seam
    // can give back (#657). The seam stays on, and says so, until one
    // has: an off seam never acts. A pull outstanding dies here rather
    // than at the finish, because a seam on its way off starts nothing.
    s.stopping = true;
    ++stopping_;
    if (s.waiting) {
      s.waiting = false;
      rebuild_filter();
    }
    return seam_reason::none;
  }
  return finish_disable(index);
}

seam_error seam_engine::finish_disable(std::size_t index) {
  slot& s = slots_[index];
  const std::string_view id = s.seam->id;
  if (!s.enabled) {
    return seam_reason::none;
  }
  if (s.stopping) {
    s.stopping = false;
    --stopping_;
  }
  s.held_for_points = false;
  s.enabled = false;
  s.armed = false;
  s.reason = seam_reason::none;
  // An outstanding pull dies with the enable. A latch that survived
  // being switched off would fire on whatever fight happened to be
  // running when somebody switched the seam back on.
  s.waiting = false;
  // A moment too: a seam switched back on starts from its own points,
  // not from somewhere in a run it was switched off in (#538). One that
  // was holding something until that moment, or until a later point of
  // its own, is owed its stop, which `arm_all()` below makes due at the
  // next step boundary (#540, #627).
  if ((s.offered || s.holding) && s.seam->stop != nullptr && !s.stop_owed) {
    s.stop_owed = true;
    ++stops_owed_;
  }
  s.offered = false;
  s.moment = ticks{};
  s.holding = false;
  --enabled_;
  report(id, seam_event_kind::disabled, seam_reason::none);
  arm_all(overlays_);
  return seam_reason::none;
}

seam_error seam_engine::pull(std::string_view id, ticks now) {
  const std::size_t index = listed_index_of(id);
  if (index == max_seams) {
    report(id, seam_event_kind::refused, seam_reason::unknown_seam);
    return seam_reason::unknown_seam;
  }
  slot& s = slots_[index];
  if (!s.seam->trigger) {
    report(id, seam_event_kind::refused, seam_reason::not_triggered);
    return seam_reason::not_triggered;
  }
  if (!s.enabled) {
    report(id, seam_event_kind::refused, seam_reason::not_enabled);
    return seam_reason::not_enabled;
  }
  if (s.waiting) {
    // Already asked, not yet served. One-shot means the second press
    // changes nothing — including the tick, so that a host showing how
    // long the pull has waited shows the wait since the first ask.
    return seam_reason::none;
  }
  s.waiting = true;
  s.pulled_at = now;
  rebuild_filter();
  report(id, seam_event_kind::pulled, seam_reason::none);
  return seam_reason::none;
}

std::uint16_t seam_engine::setting(std::string_view id) const noexcept {
  const std::size_t index = listed_index_of(id);
  if (index == max_seams || !slots_[index].seam->setting.present()) {
    return 0;
  }
  return slots_[index].setting;
}

seam_error seam_engine::set_setting(std::string_view id, std::uint16_t value) {
  const std::size_t index = listed_index_of(id);
  if (index == max_seams) {
    return seam_reason::unknown_seam;
  }
  slot& s = slots_[index];
  const seam_setting& setting = s.seam->setting;
  if (!setting.present()) {
    return seam_reason::no_setting;
  }
  if (value < setting.minimum || value > setting.maximum) {
    return seam_reason::setting_out_of_range;
  }
  s.setting = value;
  return seam_reason::none;
}

bool seam_engine::waiting(std::string_view id) const noexcept {
  const std::size_t index = listed_index_of(id);
  return index != max_seams && slots_[index].waiting;
}

void seam_engine::rearm(const overlay_tracker& overlays) {
  overlays_ = &overlays;
  arm_all(overlays_);
}

void seam_engine::arm_all(const overlay_tracker* overlays) {
  points_ = {};
  armed_ = 0;

  for (std::size_t i = 0; i < registered_; ++i) {
    slot& s = slots_[i];
    if (!s.enabled) {
      continue;
    }
    const bool was_armed = s.armed;
    const seam_reason was_reason = s.reason;

    // A gated seam whose document has not been presented arms **no
    // points at all** (#171). Not "arms them and declines": a point in
    // the table is a point `dispatch()` compares an address against, and
    // fail-closed here means the address never enters the table. The
    // loop below is skipped entirely, and the reason falls out of
    // `blocking_reason()` a few lines down like any other.
    //
    // And a program that is not in memory has no addresses at all
    // (`image_gone()`).
    const bool gated_shut = !holds_document(s.seam->gate) || !image_resident_;

    for (const seam_point& point : points_on(*s.seam, digest_)) {
      if (gated_shut) {
        break;
      }
      std::uint32_t base = 0;
      const module_anchor anchor = anchor_of(point.module);
      if (point.module.is_resident_image()) {
        base = image_base();
      } else if (anchor.known()) {
        // Nothing to add: `anchor` is the program's own note of where
        // this module is, or of whether it is there, which its manager
        // keeps up to date. Kept as an *address* and read at every step (`dispatch`) rather than dereferenced
        // here: an address worked out at arming is precisely what #131
        // was filed about. The point stays in the table whether or not
        // the module is loaded right now, too, because a module can
        // become resident without a read — a manager may answer a call
        // from a copy it already holds — and nothing would tell this
        // function to run again if it did.
      } else {
        const overlay_load* load =
            overlays == nullptr ? nullptr : overlays->resident(point.module);
        if (load == nullptr) {
          continue;
        }
        base = load->first();
      }
      // `enable()` checked the total fits; this cannot overflow, and the
      // guard is what keeps that a property of the table rather than a
      // belief about the caller.
      if (armed_ < max_points) {
        points_[armed_] = {
            // A point with no address gets none: `at` is
            // never compared for it, and a plausible-looking
            // number in a field nothing reads is the kind of
            // fact this tree does not keep.
            .at = point.at_every_step || point.at_moment ? 0
                                                         : base + point.offset,
            .module_base = base,
            .anchor = anchor,
            .offset = point.offset,
            .run = point.run,
            .owner = i,
            .at_every_step = point.at_every_step && !point.at_moment,
            // Honoured only where seam.h says it is: an
            // address point, on a seam no latch gates.
            .inside_calls = point.inside_calls && !point.at_every_step &&
                            !point.at_moment && !s.seam->trigger,
            .at_moment = point.at_moment};
        ++armed_;
      }
    }

    const seam_reason blocked = blocking_reason(*s.seam);
    s.armed = blocked == seam_reason::none;
    s.reason = blocked;

    // Said once per transition, not once per read: a program that loads
    // and unloads an overlay produces one line each way, and a seam that
    // stays inert through a thousand data reads produces none.
    if (s.armed != was_armed || s.reason != was_reason) {
      report(s.seam->id,
             s.armed ? seam_event_kind::armed : seam_event_kind::inert,
             s.reason);
    }
  }
  rebuild_filter();
}

void seam_engine::rebuild_filter() noexcept {
  // What `dispatch` would have to do something about at an address, said
  // as a test that costs less than the scan. Every clause below is the
  // negation of one of the `continue`s at the top of that scan's body,
  // and the argument that nothing is lost is the argument that each
  // `continue` is covered:
  //
  //   * a point with no handler: skipped, as in `dispatch`;
  //   * an address point at a fixed address: `point.at != at` is the
  //     `continue`, so the point matters at exactly its own address, and
  //     that address's bit (folded, which can only add a visit) is set;
  //   * a point with no address: the `continue` is "its seam's latch is
  //     down". `latched_` is the or of those latches over the points the
  //     table holds, and is rebuilt wherever one moves;
  //   * a point resolved through a load-segment word: the `continue`s are
  //     "`at` and the offset disagree in their low four bits" and then
  //     "the word, read now, says elsewhere". The first is a property of
  //     the table, so it is a mask and a bucket here: the entries are
  //     kept sorted by that nibble, so a step looks at the ones that can
  //     be here and none of the rest. The second is a property of RAM,
  //     which the program rewrites without telling anybody, so it is
  //     **not** cached: `anchored_hit()` reads the word at the step, as
  //     `dispatch` does, for the entries in the bucket, and nothing is
  //     remembered between steps. That is the only place the filter
  //     looks at the machine, and it looks at the same bytes, at the
  //     same moment, and applies the same test `dispatch` would.
  fixed_ = {};
  anchored_nibbles_ = 0;
  anchored_from_ = {};
  latched_ = false;
  std::array<std::uint8_t, 16> bucket_size{};
  for (std::size_t i = 0; i < armed_; ++i) {
    const armed_point& point = points_[i];
    if (point.run == nullptr) {
      continue;
    }
    if (point.at_moment) {
      continue;  // not about `at`: `rebuild_moments()` below.
    }
    if (point.at_every_step) {
      latched_ = latched_ || slots_[point.owner].waiting;
    } else if (point.anchor.known()) {
      const std::uint32_t nibble = point.offset & 0x0FU;
      anchored_nibbles_ =
          static_cast<std::uint16_t>(anchored_nibbles_ | (1U << nibble));
      ++bucket_size[nibble];
    } else {
      const std::uint32_t folded = point.at & fixed_mask;
      fixed_[folded >> 6U] |= std::uint64_t{1} << (folded & 63U);
    }
  }
  // Counting sort of the anchored points by nibble, stable.
  for (std::size_t n = 0; n < 16; ++n) {
    anchored_from_[n + 1U] =
        static_cast<std::uint8_t>(anchored_from_[n] + bucket_size[n]);
  }
  std::array<std::uint8_t, 16> next{};
  for (std::size_t i = 0; i < armed_; ++i) {
    const armed_point& point = points_[i];
    if (point.run == nullptr || point.at_every_step || point.at_moment ||
        !point.anchor.known()) {
      continue;
    }
    const std::uint32_t nibble = point.offset & 0x0FU;
    anchored_[anchored_from_[nibble] + next[nibble]++] = {
        .anchor = point.anchor, .offset = point.offset};
  }
  rebuild_moments();
}

void seam_engine::rebuild_moments() noexcept {
  // Over the armed table rather than the slots: a moment asked for by a
  // seam with no moment point armed is one nothing could serve, and
  // counting it would have `due()` send every step to `dispatch` to find
  // nothing there. A stop owed is due now, and its seam is off, so has no
  // point to be counted by (#540).
  next_moment_ = stops_owed_ != 0 ? ticks{} : no_moment;
  for (std::size_t i = 0; i < armed_; ++i) {
    const armed_point& point = points_[i];
    const slot& owner = slots_[point.owner];
    if (point.at_moment && point.run != nullptr && owner.offered &&
        owner.moment < next_moment_) {
      next_moment_ = owner.moment;
    }
  }
}

void seam_engine::offer_moment(std::string_view id, bool offered,
                               ticks moment) noexcept {
  const std::size_t at = index_of(id);
  if (at == max_seams) {
    return;
  }
  slots_[at].offered = offered;
  slots_[at].moment = moment;
  rebuild_moments();
}

void seam_engine::finish_stopping() {
  for (std::size_t i = 0; i < registered_; ++i) {
    const slot& s = slots_[i];
    if (!s.stopping || s.held_for_points) {
      continue;
    }
    if (call_.active && call_.owner == s.seam->id) {
      continue;  // its give-back is still running; done when it is.
    }
    static_cast<void>(finish_disable(i));
  }
}

void seam_engine::serve_stops(machine& box, std::uint32_t at) {
  // First, at the first boundary after the `disable()`, and whatever is
  // running, a batch included: a stop is at no known instruction either
  // way, and what it puts back is sounding until it does.
  for (std::size_t i = 0; i < registered_; ++i) {
    slot& s = slots_[i];
    if (!s.stop_owed) {
      continue;
    }
    s.stop_owed = false;
    seam_context ctx(box, *this, s.seam->id, at, image_base(), image_base(),
                     true);
    s.seam->stop(box, ctx);
  }
  stops_owed_ = 0;
  rebuild_moments();
}

void seam_engine::open_batch(machine& box, std::string_view id) noexcept {
  if (call_.active) {
    return;
  }
  call_.active = true;
  call_.running = false;
  call_.count = 0;
  call_.next = 0;
  call_.steps = 0;
  call_.owner = id;
  // Every word of it, IP and SP included. Restoring this is the whole of
  // how the machine gets back to the instruction it was about to execute
  // — the calls in between may clobber anything a C routine may clobber,
  // and this file does not have to know which.
  call_.saved = box.processor().regs();
}

bool seam_engine::advance_batch(machine& box) noexcept {
  cpu::registers& regs = box.processor().regs();
  if (call_.next == call_.count) {
    // Every call made. Put the machine back: the instruction the handler
    // was called at has still not run, and now it will.
    restore_saved(box);
    call_ = call_batch{};
    return true;
  }

  const queued_call& queued = call_.call[call_.next];
  ++call_.next;

  // The words, first one deepest — the order the program's own callers
  // push in — then the far return address. A far call pushes CS and then
  // IP, so IP is on top and the routine's own `retf` pops them back in
  // that order. The routine also *cleans its own arguments*, which is why
  // nothing here ever tears a frame down.
  const auto push = [&regs, &box](std::uint16_t value) {
    regs[cpu::reg16::sp] =
        static_cast<std::uint16_t>(regs[cpu::reg16::sp] - 2U);
    box.processor().write_word(regs[cpu::sreg::ss], regs[cpu::reg16::sp],
                               value);
  };
  for (std::uint8_t nth = 0; nth < queued.words; ++nth) {
    push(queued.word[nth]);
  }
  push(service::stub_segment);
  push(service::call_return_offset);

  regs[cpu::sreg::cs] = queued.segment;
  regs.ip = queued.offset;
  call_.running = true;
  return false;
}

// An overlay's record begins with an `INT 3Fh`, which is where the manager
// points the return address of a routine whose overlay it has dropped. The
// word after it is that routine's offset, the innermost one's where there
// are several: the others keep theirs in their frames. The word at `+10`
// is the segment, `seam_module::load_segment_at`.
namespace overlay_record {
constexpr std::uint8_t trap[]{0xCD, 0x3F};
constexpr std::uint16_t return_offset = 0x02;
constexpr std::uint32_t load_segment = 0x10;
/// The most frames looked at: a chain longer than this is not one.
constexpr unsigned deepest = 64;
}  // namespace overlay_record

void seam_engine::restore_saved(machine& box) noexcept {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  regs = call_.saved;
  if (!call_.anchor.known() || regs[cpu::sreg::cs] != call_.anchored) {
    return;
  }
  const std::uint16_t now = segment_now(call_.anchor);
  if (now != 0) {
    regs[cpu::sreg::cs] = now;
    return;
  }
  // Dropped. Do what the manager does to a routine it drops, for the one
  // it could not see: go back through the record's trap.
  const std::uint32_t at = call_.anchor.at - overlay_record::load_segment;
  const auto record = static_cast<std::uint16_t>(at >> 4U);
  if (call_.anchor.loaded_bits != 0 || (at & 0xFU) != 0 ||
      cpu.read_byte(record, 0) != overlay_record::trap[0] ||
      cpu.read_byte(record, 1) != overlay_record::trap[1]) {
    return;  // not such a record: nothing here knows the way back.
  }
  const std::uint16_t innermost =
      cpu.read_word(record, overlay_record::return_offset);
  if (innermost != 0) {
    const std::uint16_t ss = regs[cpu::sreg::ss];
    std::uint16_t bp = regs[cpu::reg16::bp];
    for (unsigned i = 0; bp != 0 && i < overlay_record::deepest; ++i) {
      const std::uint16_t link = cpu.read_word(ss, bp);
      if ((link & 1U) == 0 &&
          cpu.read_word(ss, static_cast<std::uint16_t>(bp + 4U)) == record) {
        cpu.write_word(ss, static_cast<std::uint16_t>(bp + 2U), innermost);
        break;
      }
      bp = static_cast<std::uint16_t>(link & ~1U);
    }
  }
  cpu.write_word(record, overlay_record::return_offset, regs.ip);
  regs[cpu::sreg::cs] = record;
  regs.ip = 0;
}

void seam_engine::abandon_batch(machine& box, seam_reason why) noexcept {
  const std::string_view id = call_.owner;
  restore_saved(box);
  call_ = call_batch{};
  report(id, seam_event_kind::inert, why);
}

void seam_engine::offer_inside_calls(machine& box, std::uint32_t at) {
  // The points whose facts hold inside the program's code whoever called
  // it (seam.h's `inside_calls`), and only those. Their handlers edit
  // registers; a context made here refuses to start a batch.
  for (std::size_t i = 0; i < armed_; ++i) {
    const armed_point& point = points_[i];
    if (!point.inside_calls || point.run == nullptr) {
      continue;
    }
    std::uint32_t base = point.module_base;
    if (point.anchor.known()) {
      // A module the program can move, read where the program says it
      // is now, as `dispatch` does: a batch can be what loads it (a call
      // through its stub), and the word says so as soon as it has.
      const std::uint16_t segment = segment_now(point.anchor);
      if (segment == 0) {
        continue;
      }
      base = static_cast<std::uint32_t>(segment) * 16U;
      if (base + point.offset != at) {
        continue;
      }
    } else if (point.at != at) {
      continue;
    }
    slot& owner = slots_[point.owner];
    ++owner.reached;
    seam_context ctx(box, *this, owner.seam->id, at, base, image_base(), true);
    point.run(box, ctx);
    if (!ctx.declined_) {
      ++owner.fired;
    }
  }
}

void seam_engine::dispatch(machine& box, std::uint32_t at) {
  if (stops_owed_ != 0) {
    serve_stops(box, at);
  }
  if (call_.active) {
    // A batch is running, and while it is the engine does one thing.
    // Points are not offered: the machine is inside the program's own
    // code at the seam's request, which is not a place a seam's facts
    // describe.
    if (!call_.running ||
        at != cpu::physical_address(service::stub_segment,
                                    service::call_return_offset)) {
      if (call_.running) {
        offer_inside_calls(box, at);
      }
      if (call_.running && ++call_.steps > max_call_steps) {
        // The call is not coming back. That is a fact table naming an
        // address that is not a routine, and the one thing it must not
        // be is a host that never returns (seam.h).
        abandon_batch(box, seam_reason::call_did_not_return);
      }
      return;
    }
    if (!advance_batch(box)) {
      return;  // the next call of the batch is under way.
    }
    // The keys the player pressed while it ran, which `step()` held for
    // it (seam.h), reach the buffer now and not a step later: the point
    // offered below is where a handler looks for one, and a handler that
    // found none would start another batch and hold them again.
    box.take_held_keys();
    // The batch is done and the machine is back on the instruction the
    // handler was called at — which is this seam's point, and the point
    // has not been offered for it yet. **Offer it again**, at the
    // restored address, so that a handler driving a sequence gets its
    // next turn: without this a seam gets exactly one batch per arrival,
    // because `step()` runs the instruction as soon as this returns and
    // the arrival is spent (#189).
    at = cpu::physical_address(box.processor().regs()[cpu::sreg::cs],
                               box.processor().regs().ip);
  }
  for (std::size_t i = 0; i < armed_; ++i) {
    const armed_point& point = points_[i];
    if (point.run == nullptr) {
      continue;
    }

    std::uint32_t base = point.module_base;
    if (point.at_moment) {
      // A point at a moment (#538). Nothing about `at`: the question is
      // whether its seam asked for a moment and the clock has reached it.
      const slot& owner = slots_[point.owner];
      if (!owner.offered || box.time() < owner.moment) {
        continue;
      }
      if (point.anchor.known()) {
        const std::uint16_t segment = segment_now(point.anchor);
        if (segment == 0) {
          continue;
        }
        base = static_cast<std::uint32_t>(segment) * 16U;
      }
    } else if (point.at_every_step) {
      // A point with no address (#163). One bool decides whether
      // anything at all happens here, and it is the latch: nobody has
      // pulled, nothing is read, nothing is compared, and the step is
      // the step the machine would have taken with this seam off.
      //
      // `waiting` alone, without asking whether the definition is a
      // trigger: only `pull()` sets it and only a trigger may be
      // pulled, so a latch that is set is a trigger's by construction —
      // and a point like this on a definition that is not one simply
      // never runs, which is the fail-closed direction.
      if (!slots_[point.owner].waiting) {
        continue;
      }
      if (point.anchor.known()) {
        // Address-free is not module-free: the module still has to be
        // in memory, and the program's own note is what says so, read
        // at the one moment when that answer is certainly current.
        const std::uint16_t segment = segment_now(point.anchor);
        if (segment == 0) {
          continue;
        }
        base = static_cast<std::uint32_t>(segment) * 16U;
      }
    } else if (point.anchor.known()) {
      // A module the program can move under us. Its address is whatever
      // the program's own record says at this instant, and nothing else
      // is trusted: not where the module last landed, not where it was
      // when the point was armed.
      //
      // The paragraph test first, and it is free. A load segment is a
      // paragraph, so if this point is here at all then `at` and the
      // point's offset agree in their low four bits — fifteen steps in
      // sixteen leave without touching memory.
      if ((at & 0x0FU) != (point.offset & 0x0FU)) {
        continue;
      }
      const std::uint16_t segment = segment_now(point.anchor);
      if (segment == 0) {
        // The program says the module is not loaded. Inert, at the one
        // moment when that answer is certainly current.
        continue;
      }
      base = static_cast<std::uint32_t>(segment) * 16U;
      if (base + point.offset != at) {
        continue;
      }
    } else if (point.at != at) {
      continue;
    }

    slot& owner = slots_[point.owner];
    if (!point.at_every_step && !point.at_moment) {
      // The arrival, counted first and whatever happens next: `reached`
      // is a fact about where the program went, and it is the only thing
      // that can say how often a trigger *could* be served (#161). A
      // point with no address has no arrivals — it is offered at every
      // step — so it counts none and leaves the number meaning what it
      // means.
      ++owner.reached;
      if (owner.seam->trigger && !owner.waiting) {
        // Reached, and nobody asked. The whole of what a triggered seam
        // does when its latch is down — no read, no write, no register
        // touched, which is what makes an untriggered run the run it
        // would have been with the seam off.
        continue;
      }
    }

    seam_context ctx(box, *this, owner.seam->id, at, base, image_base(),
                     point.at_moment);
    if (point.at_moment) {
      // Served: the moment is spent before the handler runs, so a handler
      // that wants another asks for it, and one that does not is done.
      ctx.moment_ = owner.moment;
      owner.offered = false;
      rebuild_moments();
    }
    point.run(box, ctx);
    if (call_.active && !call_.running) {
      // The handler asked the program to draw something. CS:IP is about
      // to stop being `at`, so no other point may be offered this step —
      // and the counters below still belong to the handler that ran.
      if (!ctx.declined_) {
        ++owner.fired;
      }
      call_.anchor = point.anchor;
      call_.anchored = static_cast<std::uint16_t>(base / 16U);
      advance_batch(box);
      return;
    }
    if (!ctx.declined_) {
      // Acted. A decline is a handler saying it did *not*, and counting
      // it here made the one failure this number exists to expose look
      // like success (#163).
      ++owner.fired;
    }

    if (owner.seam->trigger && owner.waiting && !ctx.declined_) {
      // Served. A handler that declined did not act, so its pull is
      // still outstanding and waits for a point that is the point.
      owner.waiting = false;
      rebuild_filter();
      owner.waited = box.time() >= owner.pulled_at
                         ? box.time() - owner.pulled_at
                         : ticks{};
      report(owner.seam->id, seam_event_kind::served, seam_reason::none);
    }
  }
  if (stopping_ != 0) {
    // A seam on its way off that a point above let go of is off now
    // (#657), after the walk and not during it: finishing rebuilds the
    // table the walk was reading.
    finish_stopping();
  }
}

void seam_engine::note_decline(std::string_view id, seam_reason why) noexcept {
  const std::size_t at = index_of(id);
  if (at == max_seams) {
    return;
  }
  const bool first = slots_[at].declined == 0;
  ++slots_[at].declined;
  if (!first) {
    // Counted every time, said once: a point offered at every step
    // declines at most of them, and a line each would bury the first.
    // The count is what reaches `seam_status`.
    return;
  }
  report(id, seam_event_kind::inert, why);
}

void seam_engine::report(std::string_view id, seam_event_kind kind,
                         seam_reason reason) noexcept {
  // A fix's comings and goings are not a host's to print: it is on with
  // its program, and saying so at every load and every overlay swap
  // would be a line about nothing anybody chose. What it declines is a
  // fact table meeting a machine it does not describe, and is said.
  if (is_fix(index_of(id)) && reason != seam_reason::point_not_recognized) {
    return;
  }
  if (log_ != nullptr) {
    log_->report(seam_event{.id = id, .kind = kind, .reason = reason});
  }
}

}  // namespace amberfolio::machine
