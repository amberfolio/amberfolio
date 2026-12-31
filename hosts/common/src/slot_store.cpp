// SPDX-License-Identifier: AGPL-3.0-only
//
// The playthrough's sidecars, written and read. `slot_store.h` has the
// reasoning; this is the file handling under it.

#include "amberfolio/host/slot_store.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/host/journal_store.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/save_layer.h"
#include "amberfolio/machine/story.h"
#include "amberfolio/machine/vfs.h"

namespace amberfolio::host {
namespace {

/// What a save slot is called when no program this build has a save layer
/// for is running: `SAVGAM<L>.DAT`, as three of the four have it. For one
/// it has, `slot_of()` asks the layer (`machine::save_layer`, #208).
constexpr std::string_view slot_stem = "SAVGAM";
constexpr std::string_view slot_extension = ".DAT";

/// The two files this store kept between saves until it stopped: one
/// exploration table and one read log, each following the machine rather
/// than a slot. `attach()` takes them away.
constexpr std::array<std::string_view, 2> retired_working_files{"AFMAP.DAT",
                                                                "AFSEEN.DAT"};

/// The whole of one component's text, as characters. A `dos_name` is
/// already canonical and upper-cased, so nothing here folds case.
[[nodiscard]] std::string_view text_of(const machine::dos_name& name) noexcept {
  const std::span<const char> chars = name.text();
  return {chars.data(), chars.size()};
}

/// One reason, refused by the filesystem, recorded with what it said.
void refused(slot_trouble& trouble, machine::vfs_error& refusal,
             machine::vfs_error what) noexcept {
  trouble = slot_trouble::file_refused;
  refusal = what;
}

}  // namespace

const char* slot_trouble_name(slot_trouble what) noexcept {
  switch (what) {
    case slot_trouble::file_refused:
      return "file-refused";
    case slot_trouble::out_of_room:
      return "out-of-room";
    case slot_trouble::not_a_sidecar:
      return "not-a-sidecar";
    case slot_trouble::no_save_directory:
      return "no-save-directory";
    case slot_trouble::none:
      break;
  }
  return "none";
}

machine::dos_path slot_store::in_save_directory(
    std::string_view leaf) const noexcept {
  // Through `canonicalize` and not by hand, because DOS name semantics
  // are core's alone (#146). A leaf with no separator in it resolves to
  // exactly one component below the directory; one that does not name
  // is a reason to write nothing, not a reason to write somewhere else.
  const machine::vfs_result<machine::dos_path> where = machine::canonicalize(
      save_directory_, std::span<const char>(leaf.data(), leaf.size()));
  if (!where.ok() || where.value.depth() != save_directory_.depth() + 1) {
    return {};
  }
  return where.value;
}

char slot_store::slot_of(const machine::dos_path& path) const noexcept {
  if (!located_ || path.depth() != save_directory_.depth() + 1 ||
      !(path.parent() == save_directory_)) {
    return 0;
  }
  // The program's own table says what its slot file is called: one of the
  // four has its own word for it, and keeps another game's under this one.
  const machine::save_layer* layer =
      box_->seams().have_program()
          ? machine::save_layer_for(box_->seams().program())
          : nullptr;
  if (layer != nullptr) {
    const machine::save_layer_places places{
        .save_directory = save_directory_,
        .current_directory = box_->dos().current_directory()};
    const machine::save_layer_row row =
        machine::match_save_file(*layer, places, path);
    return row.file != nullptr &&
                   row.file->kind == machine::save_file_kind::slot
               ? row.slot
               : 0;
  }
  const std::string_view leaf = text_of(path.leaf());
  if (leaf.size() != slot_stem.size() + 1 + slot_extension.size()) {
    return 0;
  }
  if (!leaf.starts_with(slot_stem) || !leaf.ends_with(slot_extension)) {
    return 0;
  }
  const char letter = leaf[slot_stem.size()];
  return (letter >= 'A' && letter <= 'Z') ? letter : 0;
}

machine::dos_path slot_store::automap_slot_path(char letter) const noexcept {
  // `AFMAP<L>.DAT`: a stem of this project's own with the slot letter
  // after it, which keeps every one of these files sorting together in a
  // directory listing beside the saves they belong to.
  const std::array<char, 12> leaf{'A',    'F', 'M', 'A', 'P',
                                  letter, '.', 'D', 'A', 'T'};
  return in_save_directory({leaf.data(), 10});
}

machine::dos_path slot_store::journal_slot_path(char letter) const noexcept {
  // `AFSEEN<L>.DAT`, on the same rule. Six and a letter is seven, which
  // is inside eight-three with a character to spare.
  const std::array<char, 12> leaf{'A',    'F', 'S', 'E', 'E', 'N',
                                  letter, '.', 'D', 'A', 'T'};
  return in_save_directory({leaf.data(), 11});
}

machine::dos_path slot_store::story_slot_path(char letter) const noexcept {
  // `AFMODE<L>.DAT`, on the same rule.
  const std::array<char, 12> leaf{'A',    'F', 'M', 'O', 'D', 'E',
                                  letter, '.', 'D', 'A', 'T'};
  return in_save_directory({leaf.data(), 11});
}

void slot_store::attach(machine::machine& box) {
  box_ = &box;
  if (!enabled_) {
    return;
  }
  // Where the program saves, read the way it reads it (#397). Once, here:
  // the copy's configuration file does not change under a running
  // program, and a host sets the current directory before this.
  located_ = false;
  machine::filesystem* fs = box.vfs();
  if (fs == nullptr) {
    save_directory_trouble_ = machine::save_directory_trouble::no_config;
    trouble_ = slot_trouble::no_save_directory;
    return;
  }
  const machine::save_directory_answer saves =
      machine::read_save_directory(*fs, box.dos().current_directory());
  save_directory_trouble_ = saves.trouble;
  if (!saves.ok()) {
    trouble_ = slot_trouble::no_save_directory;
    return;
  }
  save_directory_ = saves.directory;
  located_ = true;

  // The files an earlier build kept between saves (slot_store.h). Read
  // back at startup they handed a new party the last one's map, and
  // nothing reads them now; left where they are, a browser would find
  // them in its save layer's directory and name them as files nobody
  // claims. Only ours, only by name, and only because a player asked
  // this build to keep files there.
  for (const std::string_view retired : retired_working_files) {
    const machine::dos_path path = in_save_directory(retired);
    if (!path.is_root() && fs->exists(path)) {
      (void)fs->unlink(path);
    }
  }
}

void slot_store::saw(const machine::file_event& event) {
  if (!live() || !event.ok()) {
    return;
  }

  switch (event.what) {
    case machine::file_action::create:
    case machine::file_action::open: {
      const char letter = slot_of(event.path);
      if (letter != 0) {
        pending_slot_ = letter;
        // Created means written: the program makes the slot file to save
        // into it and finds an existing one to load from.
        pending_is_save_ = event.what == machine::file_action::create;
      }
      break;
    }
    case machine::file_action::close: {
      if (pending_slot_ == 0 || slot_of(event.path) != pending_slot_) {
        break;
      }
      const char letter = pending_slot_;
      const bool saving = pending_is_save_;
      pending_slot_ = 0;
      if (!(saving ? event.written_through : event.read_through)) {
        // Opened and given back with nothing moved through it. That is
        // the load menu asking which slots exist — it opens every one of
        // them in turn to build its list — and it is not a load. Acting
        // on it would hand the player the last slot in the directory's
        // map instead of the one they chose.
        break;
      }
      slot_ = letter;
      if (saving) {
        // The slot gets its own snapshot of each.
        write_automap_to(automap_slot_path(letter));
        if (journal_ != nullptr) {
          // Written even when the log is empty, which is eight bytes of
          // header and no rows: a slot saved by a party that has been
          // cited nothing has to replace whatever snapshot was there, or
          // loading it would hand this party the last one's list.
          write_journal_to(journal_slot_path(letter));
        }
        write_story_to(story_slot_path(letter));
      } else {
        // A slot's snapshots **replace** the tables, because the party
        // now in the machine is that slot's party and nothing it walked
        // and nothing it was told has anything to do with what the last
        // one did. A slot with no snapshot beside it — a save made
        // before this was ever switched on — replaces them with nothing,
        // for the same reason: an empty map and an empty log are the
        // truth about a playthrough nobody recorded one for, and keeping
        // the previous party's would draw streets this one has never
        // seen and cite entries it has never been sent to.
        box_->automap().forget_records();
        // Nor did this party walk from where the last one stood: left
        // believed, that square would be marked as the way out of its map,
        // or as the other side of a door, in the map just read.
        box_->automap().unsettle();
        read_automap_from(automap_slot_path(letter));
        if (journal_ != nullptr) {
          journal_->forget_seen();
          read_journal_from(journal_slot_path(letter));
          // And into the machine the reader draws from, which is the one
          // step the exploration does not need: the automap seam reads
          // `box.automap()` itself, while the journal's log is *copied*
          // into `machine::journal_state` and a reader shown the store
          // alone would still be listing the last party's citations
          // (`journal_store.h`, `restore_journal_log`).
          box_->journal().clear_seen();
          restore_journal_log(box_->journal(), *journal_);
        }
        // The regular game is what a slot with nothing beside it plays.
        box_->story().clear();
        read_story_from(story_slot_path(letter));
      }
      break;
    }
    case machine::file_action::mkdir:
    case machine::file_action::unlink:
    case machine::file_action::find:
    case machine::file_action::exec:
      break;
  }
}

bool slot_store::nothing_to_put_in_it(const machine::dos_path& path,
                                      std::size_t size,
                                      std::size_t header_bytes) {
  if (size != header_bytes) {
    return false;
  }
  machine::filesystem* fs = box_->vfs();
  // A file that is already there is replaced by the empty one whatever
  // it holds — that is the "a snapshot must replace the last party's
  // list" rule above, and an empty snapshot is the truth about a party
  // that has been cited nothing. What this refuses is *creating* one.
  return fs == nullptr || path.is_root() || !fs->exists(path);
}

void slot_store::write_automap_to(const machine::dos_path& path) {
  std::span<std::uint8_t> bytes = automap_bytes_;
  const std::size_t size = box_->automap().write_sidecar(bytes);
  if (size == 0) {
    return;
  }
  if (nothing_to_put_in_it(path, size, machine::automap_sidecar_header_bytes)) {
    return;
  }
  write_whole(path, {bytes.data(), size});
}

void slot_store::write_journal_to(const machine::dos_path& path) {
  std::array<std::uint8_t, slot_store_journal_capacity> bytes{};
  const std::size_t size = journal_->write_log_sidecar(bytes);
  if (size == 0) {
    return;
  }
  if (nothing_to_put_in_it(path, size, journal_log_sidecar_header_bytes)) {
    return;
  }
  write_whole(path, {bytes.data(), size});
}

void slot_store::write_story_to(const machine::dos_path& path) {
  // The regular game is what a slot without the file plays, so it says
  // something only over a file that is there.
  machine::filesystem* fs = box_->vfs();
  if (!box_->story().on() &&
      (fs == nullptr || path.is_root() || !fs->exists(path))) {
    return;
  }
  write_whole(path, box_->story().sidecar());
}

void slot_store::read_story_from(const machine::dos_path& path) {
  // A byte more than the format, so a longer file is not taken for one.
  std::array<std::uint8_t, machine::story_sidecar_bytes + 1U> bytes{};
  std::size_t got = 0;
  if (!read_whole(path, bytes, got)) {
    return;
  }
  if (!box_->story().read_sidecar(std::span(bytes).first(got))) {
    trouble_ = slot_trouble::not_a_sidecar;
    return;
  }
  ++reads_;
}

void slot_store::read_automap_from(const machine::dos_path& path) {
  std::span<std::uint8_t> bytes = automap_bytes_;
  std::size_t got = 0;
  if (!read_whole(path, bytes, got)) {
    return;
  }
  if (!box_->automap().read_sidecar({bytes.data(), got})) {
    // A file that is there and is not one of ours. Refused rather than
    // guessed at, and said out loud: this is the one failure a player
    // would otherwise meet as an empty map with no explanation.
    trouble_ = slot_trouble::not_a_sidecar;
    return;
  }
  ++reads_;
}

void slot_store::read_journal_from(const machine::dos_path& path) {
  std::array<std::uint8_t, slot_store_journal_capacity> bytes{};
  std::size_t got = 0;
  if (!read_whole(path, bytes, got)) {
    return;
  }
  if (!journal_->read_log_sidecar({bytes.data(), got})) {
    trouble_ = slot_trouble::not_a_sidecar;
    return;
  }
  ++reads_;
}

void slot_store::write_whole(const machine::dos_path& path,
                             std::span<const std::uint8_t> bytes) {
  machine::filesystem* fs = box_->vfs();
  if (fs == nullptr || path.is_root()) {
    return;
  }

  // The directory the saves are in is the program's own and is there by
  // the time anything has been explored; making it is for the case where
  // a player pointed the host at an installation that has never been
  // saved in. An error is not one — it already exists.
  (void)fs->mkdir(path.parent());

  const machine::vfs_result<machine::file_handle> file = fs->create(path);
  if (!file.ok()) {
    refused(trouble_, refusal_, file.error);
    return;
  }
  const machine::vfs_result<std::size_t> wrote = fs->write(file.value, bytes);
  const machine::vfs_error closed = fs->close(file.value);
  if (!wrote.ok()) {
    refused(trouble_, refusal_, wrote.error);
    return;
  }
  if (closed != machine::vfs_error::none) {
    refused(trouble_, refusal_, closed);
    return;
  }
  if (wrote.value != bytes.size()) {
    // A short count is what `write()` answers on a backend that has run
    // out of room, exactly as AH=40h does on a full disk.
    trouble_ = slot_trouble::out_of_room;
    return;
  }
  ++writes_;
}

bool slot_store::read_whole(const machine::dos_path& path,
                            std::span<std::uint8_t> into, std::size_t& got) {
  got = 0;
  machine::filesystem* fs = box_->vfs();
  if (fs == nullptr || path.is_root() || !fs->exists(path)) {
    // Not being there is the ordinary case on a first run and is not
    // trouble: there is nothing to say about a map nobody has drawn or a
    // game nobody has been told to read anything by.
    return false;
  }

  const machine::vfs_result<machine::file_handle> file =
      fs->open(path, machine::open_mode::read_only);
  if (!file.ok()) {
    refused(trouble_, refusal_, file.error);
    return false;
  }
  const machine::vfs_result<std::size_t> read = fs->read(file.value, into);
  (void)fs->close(file.value);
  if (!read.ok()) {
    refused(trouble_, refusal_, read.error);
    return false;
  }
  // A file that is there and holds nothing is **not** the same as no
  // file, and it goes on to the format check like any other: an empty
  // sidecar is a truncated one, which is a file this build should say it
  // cannot read rather than pass over in silence.
  got = read.value;
  return true;
}

}  // namespace amberfolio::host
