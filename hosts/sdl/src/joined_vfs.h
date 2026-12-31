// SPDX-License-Identifier: AGPL-3.0-only
//
// A copy, and beside it the saves of the game before it.
//
// A sequel looks for the party it is to go on with where the game before
// it saved: a directory its own configuration file names. In one store's
// layout that is inside the copy. In the other's it is beside it, in the
// folder that store's launcher mounts and this host is not pointed at. This
// is the copy's filesystem with that one directory added, for reading: a
// program that saved into it would be writing in another game's saves. A
// file there opened for both is opened, and only reads.
//
// `earlier_saves_folder()` is the one decision, and its own function for
// install.h's reason: a test can read it without a window.

#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>

#include "amberfolio/machine/vfs.h"
#include "directory_vfs.h"

namespace amberfolio::sdl {

/// The host folder to show at `at`, the directory a copy laid out at
/// `install` names for the saves of the game before it: `flag`
/// (`--previous-saves`) when it was given; else `at` in the folder `root`
/// itself is in, when `root` is the copy's folder and `at` is not in the
/// copy. Empty when there is no such folder, or no `root` to look beside.
[[nodiscard]] std::filesystem::path earlier_saves_folder(
    const std::filesystem::path& flag, const std::filesystem::path& root,
    const machine::dos_path& install, const machine::dos_path& at);

class joined_filesystem final : public machine::filesystem {
 public:
  /// `copy`, with `saves`' root at `at`. Both must outlive this. What `copy`
  /// has at `at` is not seen.
  joined_filesystem(machine::filesystem& copy, machine::filesystem& saves,
                    const machine::dos_path& at);

  machine::vfs_result<machine::file_handle> open(
      const machine::dos_path& path, machine::open_mode mode) override;
  machine::vfs_result<std::size_t> read(machine::file_handle handle,
                                        std::span<std::uint8_t> out) override;
  machine::vfs_result<std::uint32_t> seek(machine::file_handle handle,
                                          machine::seek_origin origin,
                                          std::int32_t offset) override;
  machine::vfs_error close(machine::file_handle handle) override;

  [[nodiscard]] bool exists(const machine::dos_path& path) const override;
  [[nodiscard]] machine::vfs_result<machine::file_stat> stat(
      const machine::dos_path& path) const override;
  [[nodiscard]] machine::vfs_result<std::size_t> entry_count(
      const machine::dos_path& dir) const override;
  [[nodiscard]] machine::vfs_result<machine::directory_entry> entry_at(
      const machine::dos_path& dir, std::size_t index) const override;

 protected:
  machine::vfs_result<machine::file_handle> create_file(
      const machine::dos_path& path) override;
  machine::vfs_result<std::size_t> write_file(
      machine::file_handle handle, std::span<const std::uint8_t> in) override;
  machine::vfs_error truncate_file(machine::file_handle handle) override;
  machine::vfs_error unlink_file(const machine::dos_path& path) override;
  machine::vfs_error make_directory(const machine::dos_path& path) override;

 private:
  /// A handle of `saves` is given out with this added to its slot. No
  /// backend here has as many.
  static constexpr std::uint32_t first_saves_slot = 0x10000U;

  /// `path` as `saves` names it, when it is at or below `at_`.
  [[nodiscard]] std::optional<machine::dos_path> in_saves(
      const machine::dos_path& path) const noexcept;
  /// Whether `path` is strictly above `at_`.
  [[nodiscard]] bool above(const machine::dos_path& path) const noexcept;
  /// Whether `copy` has the next directory down from `dir` to `at_`, so
  /// that its own listing has it too.
  [[nodiscard]] bool listed(const machine::dos_path& dir) const;

  machine::filesystem* copy_;
  machine::filesystem* saves_;
  machine::dos_path at_;
};

/// The copy as a run sees it: joined with the saves of the game before it
/// when it names a directory for them and `earlier_saves_folder()` finds one,
/// and as it is otherwise. Says on stderr which folder it is.
class copy_and_earlier_saves {
 public:
  copy_and_earlier_saves(machine::filesystem& copy,
                         const std::filesystem::path& flag,
                         const std::filesystem::path& root,
                         const machine::dos_path& install);

  /// False when `--previous-saves` was given and cannot be done, which has
  /// been said by then.
  [[nodiscard]] bool ok() const noexcept { return ok_; }
  [[nodiscard]] machine::filesystem& files() noexcept {
    return joined_ ? static_cast<machine::filesystem&>(*joined_) : *copy_;
  }

 private:
  machine::filesystem* copy_;
  std::optional<directory_filesystem> saves_;
  std::optional<joined_filesystem> joined_;
  bool ok_{true};
};

}  // namespace amberfolio::sdl
