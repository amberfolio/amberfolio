// SPDX-License-Identifier: AGPL-3.0-only
//
// The services, served. host_services.h has the reasoning; this is the
// whole of what M5-D1 (#169) asked for above it, plus the consumers each
// enhancement since has added to it.

#include "amberfolio/host/host_services.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "amberfolio/host/carried_journal.h"
#include "amberfolio/host/code_wheel_store.h"
#include "amberfolio/host/journal_facts.h"
#include "amberfolio/host/journal_store.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"

namespace amberfolio::host {

namespace {

/// Whether `store` is the running program's to read from (#584). A store
/// whose edition is another program's journal is not: its entry 12 is
/// that game's entry 12. A machine with no program, and a store of no
/// edition this build knows, are read as they always were.
[[nodiscard]] bool reads_for(const journal_store& store,
                             machine::machine& box) {
  return !box.seams().have_program() ||
         journal_owner_of(store.edition(), box.seams().program()) !=
             journal_owner::another_program;
}

}  // namespace

const journal_store* host_services::journal_for(machine::machine& box) {
  // Another program's journal is no journal here (#584): the answer a
  // player with nothing read gets, and the same thing to do about it.
  const bool has_one = journal_ != nullptr &&
                       (!journal_->empty() || journal_->picture_count() != 0);
  if (has_one && reads_for(*journal_, box)) {
    return journal_;
  }
  const std::optional<journal_trouble> read =
      read_carried_journal(box, carried_);
  return read == journal_trouble::none && !carried_.empty() &&
                 reads_for(carried_, box)
             ? &carried_
             : nullptr;
}

void host_services::serve(machine::machine& box,
                          machine::seam_host_service which,
                          std::uint32_t argument) {
  // The one read, and the reason this runs where it runs: the machine's
  // own virtual clock, at the instant the seam called out. Everything
  // else a consumer will want — the party's position, the entry a
  // journal point named — is read the same way and by the enhancement
  // that wants it (#173, #175).
  host_service_record& seen = records_[static_cast<std::size_t>(which)];
  seen.seen = true;
  seen.argument = argument;
  seen.at = box.time();

  // And the consumers. `automap_update` has none beyond the record above:
  // the exploration reaches a file only when the program saves a slot
  // (`slot_store.h`).

  // A person answered the code-wheel challenge (M6-C1b, #292). What the
  // seam latched lives as long as the machine; this is where it starts
  // outliving it. The *copy* is the key, and the machine is holding it:
  // the fingerprint of the program that asked the question, which is the
  // fingerprint the seam is keyed to.
  //
  // A store that already knew answers false and nothing is raised, so a
  // second run that says the same thing does not make a host rewrite a
  // file.
  if (which == machine::seam_host_service::code_wheel_answered) {
    if (code_wheel_ != nullptr && box.seams().have_program()) {
      static_cast<void>(code_wheel_->remember(box.seams().program()));
    }
    return;
  }

  // The journal's log moved (M5-E4b, #222). What changed is in the
  // machine's own log, which is observation rather than machine state, so
  // this copies it into the store - the thing that outlives the machine -
  // and clears the flag that said there was something to copy.
  if (which == machine::seam_host_service::journal_seen) {
    if (journal_ != nullptr) {
      journal_->set_seen(box.journal().seen());
    }
    box.journal().set_seen_changed(false);
    return;
  }

  // The journal reader (M5-E4, #175). The answer goes into the machine's
  // own delivery buffer rather than back through `serve()`, which has no
  // way to carry it; `machine/journal.h` is why that buffer is not machine
  // state and why a host may write it.
  //
  // Three refusals and one answer, and each refusal is a different thing
  // for a player to do about it: nobody has read a journal, this journal
  // has no such entry, or the entry is there and the engine read nothing
  // off it (`journal_trouble` makes the same distinctions one layer down).
  if (which == machine::seam_host_service::journal_open) {
    machine::journal_state& page = box.journal();
    const journal_store* const journal = journal_for(box);
    if (journal == nullptr || journal->empty()) {
      page.refuse(machine::journal_delivery::no_journal);
      return;
    }
    // The argument is a *pair* since #218 — a section and a number packed
    // into the one word the callout carries. An argument that does not
    // decode to a citation this build knows is refused exactly like a
    // number that names nothing, because that is what it is.
    const machine::journal_citation what =
        machine::journal_open_citation(argument);
    if (!what) {
      page.refuse(machine::journal_delivery::no_entry);
      return;
    }
    const journal_text* found = journal->find(what);
    if (found == nullptr) {
      page.refuse(machine::journal_delivery::no_entry);
      return;
    }
    // `deliver()` answers `no_text` for an entry with nothing in it, so
    // the empty case needs no branch of its own here.
    page.deliver(found->text());
    return;
  }

  // The entries that are pictures (#328). The same shape one line up and
  // one difference: **every answer carries the count**, refusals
  // included, because the count is what the reader pages by. An entry
  // with no pictures is answered `refuse_art(0)`, which is not a failure
  // — it is most of the journal.
  if (which == machine::seam_host_service::journal_art) {
    machine::journal_state& page = box.journal();
    const journal_store* const journal = journal_for(box);
    if (journal == nullptr) {
      page.refuse_art(0);
      return;
    }
    const machine::journal_citation what =
        machine::journal_art_citation(argument);
    if (!what) {
      page.refuse_art(0);
      return;
    }
    const std::span<const journal_picture> all = journal->pictures(what);
    const auto of =
        static_cast<std::uint8_t>(all.size() > machine::journal_art_per_entry
                                      ? machine::journal_art_per_entry
                                      : all.size());
    const std::uint8_t nth = machine::journal_art_which(argument);
    if (nth >= of) {
      page.refuse_art(of);
      return;
    }
    const journal_picture& one = all[nth];
    page.deliver_art(one.width, one.height, one.levels, of);
  }
}

}  // namespace amberfolio::host
