// SPDX-License-Identifier: AGPL-3.0-only
//
// The saves of the game before it, where a sequel looks for them
// (joined_vfs.h): which folder of the host's it is, that the program finds
// it on its drive beside its own files, and that it cannot write there.

#include "joined_vfs.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/machine/memory_vfs.h"
#include "amberfolio/machine/vfs.h"
#include "mounted_vfs.h"

namespace amberfolio::sdl {
namespace {

using machine::dos_path;
using machine::open_mode;
using machine::vfs_error;

[[nodiscard]] dos_path path_of(std::string_view text) {
  const machine::vfs_result<dos_path> where =
      machine::canonicalize_host_path({text.data(), text.size()});
  EXPECT_TRUE(where.ok()) << text;
  return where.value;
}

void put(machine::filesystem& files, std::string_view name,
         std::string_view text) {
  const auto made = files.create(path_of(name));
  ASSERT_TRUE(made.ok()) << name;
  const std::vector<std::uint8_t> bytes(text.begin(), text.end());
  ASSERT_TRUE(files.write(made.value, bytes).ok());
  ASSERT_EQ(files.close(made.value), vfs_error::none);
}

[[nodiscard]] std::string text_of(machine::filesystem& files,
                                  std::string_view name) {
  const auto opened = files.open(path_of(name), open_mode::read_only);
  EXPECT_TRUE(opened.ok()) << name;
  std::array<std::uint8_t, 64> bytes{};
  const auto got = files.read(opened.value, bytes);
  EXPECT_EQ(files.close(opened.value), vfs_error::none);
  std::string text;
  for (std::size_t i = 0; got.ok() && i < got.value; ++i) {
    text += static_cast<char>(bytes[i]);
  }
  return text;
}

[[nodiscard]] std::string names_in(const machine::filesystem& files,
                                   const dos_path& dir) {
  std::string all;
  const auto count = files.entry_count(dir);
  for (std::size_t i = 0; count.ok() && i < count.value; ++i) {
    const auto name = files.entry_at(dir, i).value.name.text();
    all += std::string(name.data(), name.size()) + " ";
  }
  EXPECT_EQ(files.entry_at(dir, count.value).error, vfs_error::no_more_files);
  return all;
}

/// A copy laid out at `\DQK` and a folder of saves at `\DKK\SAVE`.
struct rig {
  rig() {
    put(*game, "DQK.EXE", "queen");
    put(*party, "SAVGAMA.PTY", "party");
  }

  /// On the heap: the in-memory backend's arena is megabytes.
  std::unique_ptr<machine::memory_filesystem> game =
      std::make_unique<machine::memory_filesystem>();
  std::unique_ptr<machine::memory_filesystem> party =
      std::make_unique<machine::memory_filesystem>();
  mounted_filesystem copy{*game, path_of("DQK")};
  joined_filesystem both{copy, *party, path_of("DKK\\SAVE")};
};

TEST(JoinedFilesystem, HasTheCopyAndTheSavesEachWhereItIsLookedFor) {
  rig r;
  EXPECT_EQ(text_of(r.both, "DQK\\DQK.EXE"), "queen");
  EXPECT_EQ(text_of(r.both, "DKK\\SAVE\\SAVGAMA.PTY"), "party");
  EXPECT_EQ(names_in(r.both, dos_path{}), "DQK DKK ");
  EXPECT_EQ(names_in(r.both, path_of("DKK")), "SAVE ");
  EXPECT_EQ(names_in(r.both, path_of("DKK\\SAVE")), "SAVGAMA.PTY ");
  EXPECT_TRUE(r.both.stat(path_of("DKK")).value.is_directory);
  EXPECT_FALSE(r.both.exists(path_of("DKK\\DKK.CFG")));
  EXPECT_EQ(machine::tree_file_count(r.both), 2U);
}

TEST(JoinedFilesystem, ReadsOneOfEachAtOnce) {
  rig r;
  const auto exe = r.both.open(path_of("DQK\\DQK.EXE"), open_mode::read_only);
  const auto save =
      r.both.open(path_of("DKK\\SAVE\\SAVGAMA.PTY"), open_mode::read_only);
  ASSERT_TRUE(exe.ok() && save.ok());
  std::array<std::uint8_t, 1> one{};
  ASSERT_TRUE(r.both.seek(save.value, machine::seek_origin::begin, 4).ok());
  ASSERT_TRUE(r.both.read(save.value, one).ok());
  EXPECT_EQ(one[0], 'y');
  ASSERT_TRUE(r.both.read(exe.value, one).ok());
  EXPECT_EQ(one[0], 'q');
}

TEST(JoinedFilesystem, TheOtherGamesSavesCannotBeWritten) {
  rig r;
  EXPECT_EQ(r.both.create(path_of("DKK\\SAVE\\NEW.PTY")).error,
            vfs_error::access_denied);
  const dos_path save = path_of("DKK\\SAVE\\SAVGAMA.PTY");
  EXPECT_EQ(r.both.open(save, open_mode::write_only).error,
            vfs_error::access_denied);
  // Opened to write as well, by a program that only reads: it reads.
  const auto both_ways = r.both.open(save, open_mode::read_write);
  ASSERT_TRUE(both_ways.ok());
  std::array<std::uint8_t, 1> one{'q'};
  EXPECT_EQ(r.both.write(both_ways.value, one).error, vfs_error::access_denied);
  ASSERT_TRUE(r.both.read(both_ways.value, one).ok());
  EXPECT_EQ(one[0], 'p');
  EXPECT_EQ(r.both.close(both_ways.value), vfs_error::none);
  EXPECT_EQ(r.both.unlink(path_of("DKK\\SAVE\\SAVGAMA.PTY")),
            vfs_error::access_denied);
  EXPECT_EQ(r.both.mkdir(path_of("DKK\\SAVE\\MORE")), vfs_error::access_denied);
  EXPECT_EQ(text_of(r.both, "DKK\\SAVE\\SAVGAMA.PTY"), "party");

  // The copy's own still can.
  put(r.both, "DQK\\NEW.DAT", "new");
  EXPECT_EQ(text_of(*r.game, "NEW.DAT"), "new");
}

TEST(JoinedFilesystem, ADirectoryTheCopyHasItselfIsListedOnce) {
  // The other store's layout: the copy at the root, with a folder in it for
  // the saves, and `--previous-saves` naming another.
  rig r;
  ASSERT_EQ(r.game->mkdir(path_of("SAVE_KN")), vfs_error::none);
  put(*r.game, "SAVE_KN\\READ.TXT", "note");
  joined_filesystem both(*r.game, *r.party, path_of("SAVE_KN"));
  EXPECT_EQ(names_in(both, dos_path{}), "DQK.EXE SAVE_KN ");
  EXPECT_EQ(names_in(both, path_of("SAVE_KN")), "SAVGAMA.PTY ");
}

/// A launcher's folder, `GAME`, with a copy in it and saves beside that.
class EarlierSaves : public ::testing::Test {
 protected:
  void SetUp() override {
    std::filesystem::remove_all(top_);
    std::filesystem::create_directories(copy_);
    std::filesystem::create_directories(saves_);
  }
  void TearDown() override { std::filesystem::remove_all(top_); }

  [[nodiscard]] static std::filesystem::path folder(
      const std::filesystem::path& root, std::string_view install,
      std::string_view at) {
    return earlier_saves_folder({}, root, path_of(install), path_of(at));
  }

  std::filesystem::path top_ =
      std::filesystem::temp_directory_path() /
      ("amberfolio-joined-vfs-" +
       std::string(
           ::testing::UnitTest::GetInstance()->current_test_info()->name()));
  std::filesystem::path copy_ = top_ / "GAME" / "DQK";
  std::filesystem::path saves_ = top_ / "GAME" / "DKK" / "SAVE";
};

TEST_F(EarlierSaves, AreBesideACopyTheLauncherMountsTheFolderOf) {
  EXPECT_EQ(folder(copy_, "\\DQK", "\\DKK\\SAVE"), saves_);
  EXPECT_EQ(folder(copy_ / "", "\\DQK", "\\DKK\\SAVE"), saves_);

  // Nothing there; inside the copy; and a copy that is the whole drive.
  EXPECT_EQ(folder(copy_, "\\DQK", "\\COK\\SAVE"), "");
  EXPECT_EQ(folder(copy_, "\\DQK", "\\DQK\\SAVE"), "");
  EXPECT_EQ(folder(copy_, "\\", "\\DKK\\SAVE"), "");
  EXPECT_EQ(folder("", "\\DQK", "\\DKK\\SAVE"), "");
}

TEST_F(EarlierSaves, AreTheFolderGivenWhenOneIs) {
  const std::filesystem::path given = top_ / "ELSEWHERE";
  EXPECT_EQ(earlier_saves_folder(given, copy_, path_of("\\DQK"),
                                 path_of("\\DKK\\SAVE")),
            given);
  EXPECT_EQ(earlier_saves_folder(given, top_, dos_path{}, path_of("\\SAVE_KN")),
            given);
}

TEST_F(EarlierSaves, AreJoinedToACopyThatNamesADirectoryForThem) {
  std::ofstream(saves_ / "SAVGAMA.PTY") << "party";
  const auto game = std::make_unique<machine::memory_filesystem>();
  mounted_filesystem mounted(*game, path_of("DKQ"));
  put(*game, "DKK.CFG", "E\nT\nM\nC:\\DKQ\\SAVE\\\nC:\\DKK\\SAVE\\\nF\n");
  copy_and_earlier_saves copy(mounted, {}, copy_, path_of("DKQ"));
  ASSERT_TRUE(copy.ok());
  EXPECT_EQ(text_of(copy.files(), "DKK\\SAVE\\SAVGAMA.PTY"), "party");

  // Its own directory, or its own saves, are not given up for a folder.
  for (const std::string_view own :
       {R"(C:\)", R"(C:\DKQ\)", R"(C:\DKQ\SAVE\)"}) {
    ASSERT_EQ(game->unlink(path_of("DKK.CFG")), vfs_error::none);
    put(*game, "DKK.CFG",
        "E\nT\nM\nC:\\DKQ\\SAVE\\\n" + std::string(own) + "\nF\n");
    EXPECT_FALSE(
        copy_and_earlier_saves(mounted, top_, copy_, path_of("DKQ")).ok())
        << own;
    copy_and_earlier_saves unnamed(mounted, {}, copy_, path_of("DKQ"));
    EXPECT_TRUE(unnamed.ok()) << own;
    EXPECT_EQ(&unnamed.files(), &mounted) << own;
  }

  // One that does not is as it was, and a folder for it is refused.
  ASSERT_EQ(game->unlink(path_of("DKK.CFG")), vfs_error::none);
  put(*game, "KRYNN.CFG", "E\nT\nM\nC:\\DKQ\\SAVE\\\nF\n0\n");
  copy_and_earlier_saves alone(mounted, {}, copy_, path_of("DKQ"));
  EXPECT_TRUE(alone.ok());
  EXPECT_EQ(&alone.files(), &mounted);
  EXPECT_FALSE(
      copy_and_earlier_saves(mounted, top_, copy_, path_of("DKQ")).ok());
}

}  // namespace
}  // namespace amberfolio::sdl
