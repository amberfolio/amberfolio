// SPDX-License-Identifier: AGPL-3.0-only
//
// A program started as an edition its file is not (launch.h): a developer's,
// for a program whose fingerprint is another at every build. What is held
// down is that everything looked up by fingerprint is that edition's, that
// the engine says it is a stand-in, that no recording is made of the run,
// and that the machine itself is the one it would have been.

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/fingerprint.h"
#include "amberfolio/machine/launch.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_vfs.h"
#include "amberfolio/machine/replay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/state.h"
#include "amberfolio/machine/vfs.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

/// A legal program that no table names: an MZ header and `JMP $`.
[[nodiscard]] std::array<std::uint8_t, 34> spinning_program() {
  std::array<std::uint8_t, 34> image{};
  image[0] = 'M';
  image[1] = 'Z';
  image[2] = 34;     // bytes in the last page
  image[4] = 1;      // pages
  image[8] = 2;      // header paragraphs
  image[10] = 0x10;  // MINALLOC
  image[17] = 0x01;  // initial SP 0100h
  image[24] = 0x1C;  // relocation table offset
  image[32] = 0xEB;
  image[33] = 0xFE;
  return image;
}

[[nodiscard]] dos_path path_of(std::string_view name) {
  const vfs_result<dos_path> where =
      canonicalize(dos_path{}, std::span<const char>(name));
  EXPECT_TRUE(where.ok()) << name;
  return where.value;
}

/// A machine with the program on its disk.
struct rig {
  rig()
      : fs(std::make_unique<memory_filesystem>()),
        box(std::make_unique<machine>(memory_layout::pc)) {
    box->set_filesystem(*fs);
    const std::array<std::uint8_t, 34> image = spinning_program();
    const vfs_result<file_handle> made = fs->create(path_of("T.EXE"));
    EXPECT_TRUE(made.ok());
    EXPECT_TRUE(fs->write(made.value, image).ok());
    EXPECT_EQ(fs->close(made.value), vfs_error::none);
  }

  [[nodiscard]] loader_result<launched_program> start(
      const edition* treat_as) const {
    return launch_program(*box, *fs, path_of("T.EXE"), {}, treat_as);
  }

  [[nodiscard]] std::size_t preamble() const {
    std::vector<char> buffer(replay_preamble_capacity);
    return write_preamble(*box, *fs, "T.EXE", {}, buffer);
  }

  std::unique_ptr<memory_filesystem> fs;
  std::unique_ptr<machine> box;
};

[[nodiscard]] const edition& tithe() {
  const edition* const known = find_edition_by_word("tithe");
  EXPECT_NE(known, nullptr);
  return *known;
}

TEST(TreatAs, WithoutItAProgramIsWhatItsBytesAre) {
  const rig r;
  const loader_result<launched_program> started = r.start(nullptr);
  ASSERT_TRUE(started.ok());
  EXPECT_EQ(r.box->seams().known_edition(), nullptr);
  EXPECT_EQ(r.box->seams().program(), started.value.digest);
  EXPECT_EQ(r.box->seams().file_digest(), started.value.digest);
  EXPECT_FALSE(r.box->seams().stands_in());
  EXPECT_GT(r.preamble(), 0U);
}

TEST(TreatAs, TheEditionsFactsAreTheRunsAndTheFileKeepsItsOwnDigest) {
  const rig r;
  const loader_result<launched_program> started = r.start(&tithe());
  ASSERT_TRUE(started.ok());
  const seam_engine& seams = r.box->seams();
  EXPECT_EQ(seams.known_edition(), &tithe());
  EXPECT_TRUE(digest_is(seams.program(), tithe().fingerprint));
  EXPECT_TRUE(seams.stands_in());

  // And what the file is, is still said.
  const vfs_result<sha256_digest> own =
      fingerprint_file(*r.fs, path_of("T.EXE"));
  ASSERT_TRUE(own.ok());
  EXPECT_EQ(started.value.digest, own.value);
  EXPECT_EQ(seams.file_digest(), own.value);
  EXPECT_FALSE(seams.program() == own.value);
}

TEST(TreatAs, ASeamOfThatEditionCanBeTurnedOn) {
  const std::array<std::string_view, 1> binaries{tithe().fingerprint};
  const seam_definition own{.id = "test-treat-as",
                            .about = "one that edition has",
                            .fingerprints = binaries,
                            .points = {}};
  const rig plain;
  ASSERT_TRUE(plain.box->seams().add(own));
  ASSERT_TRUE(plain.start(nullptr).ok());
  EXPECT_EQ(plain.box->seams().enable("test-treat-as"),
            seam_reason::wrong_binary);

  const rig treated;
  ASSERT_TRUE(treated.box->seams().add(own));
  ASSERT_TRUE(treated.start(&tithe()).ok());
  EXPECT_EQ(treated.box->seams().enable("test-treat-as"), seam_reason::none);
}

TEST(TreatAs, NoRecordingIsMadeOfSuchARun) {
  const rig r;
  ASSERT_TRUE(r.start(&tithe()).ok());
  EXPECT_EQ(r.preamble(), 0U);
}

TEST(TreatAs, AFileThatIsTheEditionsOwnIsNoStandIn) {
  const rig r;
  sha256_digest digest;
  ASSERT_TRUE(parse_digest(tithe().fingerprint, digest));
  r.box->seams().loaded(digest, image_load_segment, &tithe());
  EXPECT_EQ(r.box->seams().known_edition(), &tithe());
  EXPECT_FALSE(r.box->seams().stands_in());
}

TEST(TreatAs, TheMachineIsTheOneItWouldHaveBeen) {
  const rig plain;
  const rig treated;
  ASSERT_TRUE(plain.start(nullptr).ok());
  ASSERT_TRUE(treated.start(&tithe()).ok());
  EXPECT_EQ(hash_state(*plain.box), hash_state(*treated.box));
  plain.box->run(1000);
  treated.box->run(1000);
  EXPECT_EQ(hash_state(*plain.box), hash_state(*treated.box));
}

}  // namespace
}  // namespace amberfolio::machine
