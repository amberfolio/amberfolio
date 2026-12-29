// SPDX-License-Identifier: AGPL-3.0-only

#include "amberfolio/host/carried_journal.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

#include "amberfolio/host/journal_store.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/vfs.h"

namespace amberfolio::host {

std::optional<journal_trouble> read_carried_journal(machine::machine& box,
                                                    journal_store& store) {
  store.clear();
  store.clear_changed();
  machine::filesystem* const disk = box.vfs();
  if (disk == nullptr) {
    return std::nullopt;
  }
  const machine::vfs_result<machine::dos_path> path = machine::canonicalize(
      box.dos().current_directory(),
      std::span<const char>(carried_journal_filename.data(),
                            carried_journal_filename.size()));
  if (!path.ok() || !disk->exists(path.value)) {
    return std::nullopt;
  }
  const machine::vfs_result<machine::file_handle> file =
      disk->open(path.value, machine::open_mode::read_only);
  if (!file.ok()) {
    return std::nullopt;
  }
  std::string whole;
  std::array<std::uint8_t, 4096> piece{};
  while (whole.size() <= carried_journal_max) {
    const machine::vfs_result<std::size_t> got = disk->read(file.value, piece);
    if (!got.ok() || got.value == 0) {
      break;
    }
    whole.append(piece.begin(),
                 piece.begin() + static_cast<std::ptrdiff_t>(got.value));
  }
  static_cast<void>(disk->close(file.value));
  const journal_trouble why = store.parse(whole);
  if (why != journal_trouble::none) {
    store.clear();
  }
  store.clear_changed();
  return why;
}

}  // namespace amberfolio::host
