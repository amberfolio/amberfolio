// SPDX-License-Identifier: AGPL-3.0-only
//
// The wrapper joined_vfs.h describes.

#include "joined_vfs.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <span>
#include <string_view>
#include <system_error>

#include "amberfolio/machine/report.h"
#include "amberfolio/machine/save_layer.h"
#include "amberfolio/machine/vfs.h"

namespace amberfolio::sdl {

using machine::directory_entry;
using machine::dos_path;
using machine::file_handle;
using machine::file_stat;
using machine::vfs_error;
using machine::vfs_result;

namespace {

[[nodiscard]] bool starts_with(const dos_path& path, const dos_path& with) {
  if (path.depth() < with.depth()) {
    return false;
  }
  for (std::size_t i = 0; i < with.depth(); ++i) {
    if (!(path.component(i) == with.component(i))) {
      return false;
    }
  }
  return true;
}

}  // namespace

std::filesystem::path earlier_saves_folder(const std::filesystem::path& flag,
                                           const std::filesystem::path& root,
                                           const dos_path& install,
                                           const dos_path& at) {
  if (!flag.empty()) {
    return flag;
  }
  // Only a copy laid out one directory down, whose launcher mounts the
  // folder it is in; and only what is not the copy's own.
  if (root.empty() || install.depth() != 1 || at.is_root() ||
      starts_with(at, install)) {
    return {};
  }
  std::error_code trouble;
  std::filesystem::path folder = std::filesystem::absolute(root / "", trouble)
                                     .lexically_normal()
                                     .parent_path()
                                     .parent_path();
  for (std::size_t i = 0; i < at.depth(); ++i) {
    const std::span<const char> name = at.component(i).text();
    folder /= std::string_view(name.data(), name.size());
  }
  return !trouble && std::filesystem::is_directory(folder, trouble)
             ? folder
             : std::filesystem::path{};
}

joined_filesystem::joined_filesystem(machine::filesystem& copy,
                                     machine::filesystem& saves,
                                     const dos_path& at)
    : copy_(&copy), saves_(&saves), at_(at) {}

std::optional<dos_path> joined_filesystem::in_saves(
    const dos_path& path) const noexcept {
  if (!starts_with(path, at_)) {
    return std::nullopt;
  }
  dos_path rest;
  for (std::size_t i = at_.depth(); i < path.depth(); ++i) {
    static_cast<void>(rest.push(path.component(i)));
  }
  return rest;
}

bool joined_filesystem::above(const dos_path& path) const noexcept {
  return path.depth() < at_.depth() && starts_with(at_, path);
}

bool joined_filesystem::listed(const dos_path& dir) const {
  dos_path next = dir;
  return next.push(at_.component(dir.depth())) && copy_->exists(next);
}

vfs_result<file_handle> joined_filesystem::open(const dos_path& path,
                                                machine::open_mode mode) {
  if (const std::optional<dos_path> rest = in_saves(path)) {
    // A program may ask to write as well and only read, as Treasures of the
    // Savage Frontier does. It is opened, and a write to it is refused.
    if (mode == machine::open_mode::write_only) {
      return {.error = saves_->exists(*rest) ? vfs_error::access_denied
                                             : vfs_error::file_not_found};
    }
    vfs_result<file_handle> opened =
        saves_->open(*rest, machine::open_mode::read_only);
    if (opened.ok()) {
      opened.value.slot += first_saves_slot;
    }
    return opened;
  }
  return copy_->open(path, mode);
}

vfs_result<std::size_t> joined_filesystem::read(file_handle handle,
                                                std::span<std::uint8_t> out) {
  return handle.slot < first_saves_slot
             ? copy_->read(handle, out)
             : saves_->read({.slot = handle.slot - first_saves_slot}, out);
}

vfs_result<std::uint32_t> joined_filesystem::seek(file_handle handle,
                                                  machine::seek_origin origin,
                                                  std::int32_t offset) {
  return handle.slot < first_saves_slot
             ? copy_->seek(handle, origin, offset)
             : saves_->seek({.slot = handle.slot - first_saves_slot}, origin,
                            offset);
}

vfs_error joined_filesystem::close(file_handle handle) {
  return handle.slot < first_saves_slot
             ? copy_->close(handle)
             : saves_->close({.slot = handle.slot - first_saves_slot});
}

bool joined_filesystem::exists(const dos_path& path) const {
  if (const std::optional<dos_path> rest = in_saves(path)) {
    return saves_->exists(*rest);
  }
  return above(path) || copy_->exists(path);
}

vfs_result<file_stat> joined_filesystem::stat(const dos_path& path) const {
  if (const std::optional<dos_path> rest = in_saves(path)) {
    return saves_->stat(*rest);
  }
  if (above(path)) {
    return {.value = {.size = 0, .is_directory = true}};
  }
  return copy_->stat(path);
}

vfs_result<std::size_t> joined_filesystem::entry_count(
    const dos_path& dir) const {
  if (const std::optional<dos_path> rest = in_saves(dir)) {
    return saves_->entry_count(*rest);
  }
  const vfs_result<std::size_t> own = copy_->entry_count(dir);
  if (!above(dir)) {
    return own;
  }
  const std::size_t count = own.ok() ? own.value : 0;
  return {.value = listed(dir) ? count : count + 1};
}

vfs_result<directory_entry> joined_filesystem::entry_at(
    const dos_path& dir, std::size_t index) const {
  if (const std::optional<dos_path> rest = in_saves(dir)) {
    return saves_->entry_at(*rest, index);
  }
  if (!above(dir) || listed(dir)) {
    return copy_->entry_at(dir, index);
  }
  // After everything the copy has there.
  const vfs_result<std::size_t> own = copy_->entry_count(dir);
  const std::size_t count = own.ok() ? own.value : 0;
  if (index < count) {
    return copy_->entry_at(dir, index);
  }
  if (index != count) {
    return {.error = vfs_error::no_more_files};
  }
  return {.value = {.name = at_.component(dir.depth()),
                    .size = 0,
                    .is_directory = true}};
}

vfs_result<file_handle> joined_filesystem::create_file(const dos_path& path) {
  if (in_saves(path)) {
    return {.error = vfs_error::access_denied};
  }
  return copy_->create(path);
}

vfs_result<std::size_t> joined_filesystem::write_file(
    file_handle handle, std::span<const std::uint8_t> in) {
  return handle.slot < first_saves_slot
             ? copy_->write(handle, in)
             : vfs_result<std::size_t>{.error = vfs_error::access_denied};
}

vfs_error joined_filesystem::truncate_file(file_handle handle) {
  return handle.slot < first_saves_slot ? copy_->truncate(handle)
                                        : vfs_error::access_denied;
}

vfs_error joined_filesystem::unlink_file(const dos_path& path) {
  return in_saves(path) ? vfs_error::access_denied : copy_->unlink(path);
}

vfs_error joined_filesystem::make_directory(const dos_path& path) {
  return in_saves(path) ? vfs_error::access_denied : copy_->mkdir(path);
}

copy_and_earlier_saves::copy_and_earlier_saves(
    machine::filesystem& copy, const std::filesystem::path& flag,
    const std::filesystem::path& root, const dos_path& install)
    : copy_(&copy) {
  const machine::save_directory_answer named =
      machine::read_earlier_saves_directory(copy, install);
  if (!named.ok()) {
    if (!flag.empty()) {
      std::fprintf(stderr,
                   "amberfolio: --previous-saves: this copy names no"
                   " directory for the saves of a game before it\n");
      ok_ = false;
    }
    return;
  }
  const std::filesystem::path folder =
      earlier_saves_folder(flag, root, install, named.directory);
  if (folder.empty()) {
    return;
  }
  // Never over the copy itself or its own saves, which a configuration
  // file somebody has edited can name.
  const machine::save_directory_answer own =
      machine::read_save_directory(copy, install);
  if (starts_with(install, named.directory) ||
      (own.ok() && starts_with(own.directory, named.directory))) {
    std::fprintf(stderr,
                 "amberfolio: --previous-saves: this copy names its own"
                 " directory for the saves of the game before it\n");
    ok_ = false;
    return;
  }
  saves_.emplace(folder);
  if (!saves_->usable()) {
    std::fprintf(stderr,
                 "amberfolio: --previous-saves: %s is not a directory\n",
                 folder.string().c_str());
    ok_ = false;
    return;
  }
  joined_.emplace(copy, *saves_, named.directory);
  std::array<char, machine::dos_path_capacity> at{};
  static_cast<void>(machine::format_dos_path(named.directory, at));
  std::fprintf(stderr, "amberfolio: previous saves %s, from %s\n", at.data(),
               folder.string().c_str());
}

}  // namespace amberfolio::sdl
