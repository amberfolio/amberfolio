// SPDX-License-Identifier: AGPL-3.0-only
//
// The playthrough's sidecars (slot_store.h, M5-E2c #173 and #351).
//
// Two halves, and neither of them needs a program. The *formats* are the
// stores' own — `automap_state::write_sidecar`/`read_sidecar` and
// `journal_store::write_log_sidecar`/`read_log_sidecar` — and are
// asserted against tables a test filled by hand. The *store* is this
// object, and is asserted by handing it a machine with a memory
// filesystem and the file events the DOS layer would have reported, then
// looking at what is in the filesystem afterwards.
//
// The question #351 asked first is answered here too, by
// `AnOverlandRecordRidesTheSlotSnapshot`: the wilderness the explored
// overlay draws keeps no file of its own and is in `AFMAP<L>.DAT`
// already, so it is per-slot for free and there is nothing to build for
// it.
//
// The paths and the file layout are restated here rather than read out of
// the code under test, which is `seam_automap_test.cpp`'s rule and the
// reason for it: a test that took its layout from the code it checks
// would be agreeing with itself. Every byte here is this file's own
// (PLAN.md §6).

#include "amberfolio/host/slot_store.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/host/journal_store.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/memory_vfs.h"
#include "amberfolio/machine/story.h"
#include "amberfolio/machine/vfs.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

using machine::automap_map_kind;
using machine::automap_marker;
using machine::automap_max_markers;
using machine::automap_record;
using machine::automap_state;
using machine::dos_path;
using machine::file_action;
using machine::file_event;
using machine::journal_kind;
using machine::vfs_error;

/// The names this store owns, the two an earlier build kept between saves
/// and `attach()` now takes away, and the program's own slot files it
/// watches for. Spelled out, because they are the interface a player's
/// directory sees.
constexpr std::string_view retired_map_path = "SAVE\\AFMAP.DAT";
constexpr std::string_view slot_a_path = "SAVE\\AFMAPA.DAT";
constexpr std::string_view slot_b_path = "SAVE\\AFMAPB.DAT";
constexpr std::string_view retired_log_path = "SAVE\\AFSEEN.DAT";
constexpr std::string_view log_slot_a_path = "SAVE\\AFSEENA.DAT";
constexpr std::string_view log_slot_b_path = "SAVE\\AFSEENB.DAT";
constexpr std::string_view game_slot_a = "SAVE\\SAVGAMA.DAT";
constexpr std::string_view game_slot_b = "SAVE\\SAVGAMB.DAT";

[[nodiscard]] dos_path path_of(std::string_view text) {
  const machine::vfs_result<dos_path> where =
      machine::canonicalize_host_path({text.data(), text.size()});
  EXPECT_TRUE(where.ok()) << text;
  return where.value;
}

/// One file event, as the DOS layer reports one. `moved` is whether
/// bytes went through the handle, which is meaningful for a close and is
/// what tells a load from the load menu's look at every slot in turn.
[[nodiscard]] file_event event_of(file_action what, std::string_view path,
                                  bool moved = true) {
  file_event event{};
  event.what = what;
  event.path = path_of(path);
  event.handle = 5;
  event.error = vfs_error::none;
  event.read_through = moved;
  event.written_through = moved;
  return event;
}

struct rig {
  rig()
      : files(std::make_unique<machine::memory_filesystem>()),
        box(std::make_unique<machine::machine>(machine::memory_layout::pc)) {
    box->set_filesystem(*files);
    store.set_journal_store(&log);
    // Where this disk says it saves (#397): the archive release's layout,
    // which is what every path above is spelled in. Four lines written
    // here, the fourth naming the directory and nothing else.
    configure("POOL.CFG", "C:\\SAVE\\");
  }

  /// Write a configuration file at `path` whose save-directory line is
  /// `saves`.
  void configure(std::string_view path, std::string_view saves) {
    std::string text = "-\r\n-\r\n-\r\n";
    text += saves;
    text += "\r\n";
    put(path,
        {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()});
  }

  [[nodiscard]] automap_state& maps() const noexcept { return box->automap(); }

  /// Explore one cell of one map, the way the panel's reveal would.
  void explore(std::uint8_t disk, std::uint8_t area, std::uint8_t geo,
               unsigned x, unsigned y) const {
    automap_record& map = maps().record_for(disk, area, geo);
    maps().reveal(map, x, y);
  }

  /// Whether a path is in the filesystem at all.
  [[nodiscard]] bool has(std::string_view path) const {
    return files->exists(path_of(path));
  }

  /// Cite one entry, the way a citation reaches the store: the machine's
  /// log first, then the `journal_seen` service copying it over.
  void cite(machine::journal_kind kind, std::uint16_t number) {
    box->journal().note_seen({.kind = kind, .number = number}, 8, 29, 22, 19);
    log.set_seen(box->journal().seen());
  }

  /// The whole of a file, as bytes.
  [[nodiscard]] std::vector<std::uint8_t> bytes_of(std::string_view path) {
    std::vector<std::uint8_t> out;
    const machine::vfs_result<machine::file_handle> file =
        files->open(path_of(path), machine::open_mode::read_only);
    EXPECT_TRUE(file.ok());
    std::array<std::uint8_t, slot_store_automap_capacity> buffer{};
    const machine::vfs_result<std::size_t> got =
        files->read(file.value, buffer);
    EXPECT_TRUE(got.ok());
    out.assign(buffer.begin(),
               buffer.begin() + static_cast<std::ptrdiff_t>(got.value));
    EXPECT_EQ(files->close(file.value), vfs_error::none);
    return out;
  }

  /// Put a file there that this store did not write.
  void put(std::string_view path, std::span<const std::uint8_t> data) {
    (void)files->mkdir(path_of(path).parent());
    const machine::vfs_result<machine::file_handle> file =
        files->create(path_of(path));
    ASSERT_TRUE(file.ok());
    const machine::vfs_result<std::size_t> wrote =
        files->write(file.value, data);
    ASSERT_TRUE(wrote.ok());
    ASSERT_EQ(files->close(file.value), vfs_error::none);
  }

  /// On the heap, both of them: the filesystem's arena alone is eight
  /// megabytes, which is two orders of magnitude past a thread's stack.
  std::unique_ptr<machine::memory_filesystem> files;
  std::unique_ptr<machine::machine> box;
  /// Where the read log outlives the machine (#351). Handed over in the
  /// constructor, the way `host_services::set_journal_store` hands it
  /// over on both hosts.
  journal_store log;
  slot_store store;
};

// ---------------------------------------------------------------------------
// The format, on its own
// ---------------------------------------------------------------------------

TEST(AutomapSidecar, ATableSurvivesTheRoundTrip) {
  automap_state before;
  automap_record& city = before.record_for(3, 0, 0);
  before.reveal(city, 8, 11);
  before.reveal(city, 8, 10);
  before.mark(city, 8, 11, automap_marker::entrance);
  automap_record& keep = before.record_for(8, 16, 30);
  before.reveal(keep, 1, 1);
  before.mark(keep, 2, 2, automap_marker::exit);

  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = before.write_sidecar(bytes);
  ASSERT_EQ(size, before.sidecar_bytes());
  ASSERT_GT(size, 0u);

  automap_state after;
  ASSERT_TRUE(after.read_sidecar({bytes.data(), size}));
  EXPECT_EQ(after.records_used(), 2u);

  const automap_record* city_back = after.find(3, 0, 0);
  ASSERT_NE(city_back, nullptr);
  EXPECT_TRUE(automap_state::seen(*city_back, 8, 11));
  EXPECT_TRUE(automap_state::seen(*city_back, 8, 10));
  EXPECT_FALSE(automap_state::seen(*city_back, 0, 0));
  EXPECT_EQ(automap_state::marker_at(*city_back, 8, 11),
            automap_marker::entrance);

  const automap_record* keep_back = after.find(8, 16, 30);
  ASSERT_NE(keep_back, nullptr);
  EXPECT_TRUE(automap_state::seen(*keep_back, 1, 1));
  EXPECT_EQ(automap_state::marker_at(*keep_back, 2, 2), automap_marker::exit);

  // And the third byte of the identity is in it: a grid swapped under a
  // fixed area is a different record and must come back as one.
  EXPECT_EQ(after.find(8, 16, 0), nullptr);
}

TEST(AutomapSidecar, ItSaysWhatItIsAndRefusesWhatItIsNot) {
  automap_state state;
  state.reveal(state.record_for(3, 0, 0), 1, 1);
  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = state.write_sidecar(bytes);
  ASSERT_GT(size, 0u);

  // Three bytes of name and a version, which is what a reader checks.
  EXPECT_EQ(bytes[0], 'A');
  EXPECT_EQ(bytes[1], 'F');
  EXPECT_EQ(bytes[2], 'M');
  EXPECT_EQ(bytes[3], machine::automap_sidecar_version);

  automap_state other;
  other.reveal(other.record_for(9, 9, 9), 5, 5);

  // A version it does not know, and what was already explored is
  // untouched: a refusal must not be a way of losing a map.
  std::array<std::uint8_t, slot_store_automap_capacity> wrong = bytes;
  wrong[3] = 99;
  EXPECT_FALSE(other.read_sidecar({wrong.data(), size}));
  EXPECT_NE(other.find(9, 9, 9), nullptr);

  // Not a sidecar at all.
  const std::array<std::uint8_t, 8> rubbish{1, 2, 3, 4, 5, 6, 7, 8};
  EXPECT_FALSE(other.read_sidecar(rubbish));
  EXPECT_NE(other.find(9, 9, 9), nullptr);

  // Cut short. Half a table read as a whole one is a map with holes in it
  // that nobody could tell from unexplored ground.
  EXPECT_FALSE(other.read_sidecar({bytes.data(), size - 1}));
  EXPECT_NE(other.find(9, 9, 9), nullptr);
}

TEST(AutomapSidecar, AnOverlandRecordSurvivesTheRoundTrip) {
  automap_state before;
  automap_record& wilderness = before.record_for_overland(6, 0x19);
  before.reveal(wilderness, 3, 32);
  before.reveal(wilderness, 15, 35);
  // The same disk and area as an interior record whose geometry block is
  // zero: only the kind keeps them apart.
  before.reveal(before.record_for(6, 0x19, 0), 3, 12);

  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = before.write_sidecar(bytes);
  ASSERT_GT(size, 0u);

  automap_state after;
  ASSERT_TRUE(after.read_sidecar({bytes.data(), size}));
  EXPECT_EQ(after.records_used(), 2u);

  const automap_record* back = after.find_overland(6, 0x19);
  ASSERT_NE(back, nullptr);
  EXPECT_EQ(back->kind, automap_map_kind::overland);
  EXPECT_TRUE(automap_state::seen(*back, 3, 32));
  EXPECT_TRUE(automap_state::seen(*back, 15, 35))
      << "the far corner, which is past where a grid's bitmap ends";
  EXPECT_FALSE(automap_state::seen(*back, 3, 12));

  const automap_record* grid = after.find(6, 0x19, 0);
  ASSERT_NE(grid, nullptr);
  EXPECT_EQ(grid->kind, automap_map_kind::grid);
  EXPECT_TRUE(automap_state::seen(*grid, 3, 12));
}

TEST(AutomapSidecar, AStoreWithNoNumberedPageIsWrittenAsVersionTwo) {
  // Byte for byte the file the build before numbered pages wrote: the
  // version, a row of 113 bytes, and the size that makes.
  automap_state state;
  state.reveal(state.record_for(3, 0, 0), 1, 1);
  state.reveal(state.record_for_overland(6, 0x19), 3, 32);
  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = state.write_sidecar(bytes);
  EXPECT_EQ(bytes[3], 2u);
  EXPECT_EQ(bytes[6] | (bytes[7] << 8U), 113);
  EXPECT_EQ(size, 8u + (2u * 113u));
}

TEST(AutomapSidecar, ANumberedPageRidesVersionThree) {
  // A page of a script's numbering (#609): its squares, the stored square
  // each was stood on, its turns and the borders crossed, beside a grid
  // whose row is the same width in such a file.
  automap_state before;
  automap_record& page = before.record_for_numbered(1, 32, 32, 13, 19);
  ASSERT_TRUE(before.stand_on_numbered(page, 13, 19, 11, 4, 2));
  ASSERT_TRUE(before.stand_on_numbered(page, 12, 19, 12, 4, 2));
  before.cross_numbered(page, 13, 19, page, 6);
  before.mark(page, 13, 19, automap_marker::entrance);
  before.reveal(before.record_for(1, 16, 16), 3, 3);

  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = before.write_sidecar(bytes);
  ASSERT_EQ(size, before.sidecar_bytes());
  EXPECT_EQ(bytes[3], 3u);
  constexpr std::size_t row = 113 + 1 + 256 + 256;
  EXPECT_EQ(bytes[6] | (bytes[7] << 8U), static_cast<int>(row));
  EXPECT_EQ(size, 8u + (2u * row));

  automap_state after;
  ASSERT_TRUE(after.read_sidecar({bytes.data(), size}));
  EXPECT_EQ(after.records_used(), 2u);
  EXPECT_NE(after.find(1, 16, 16), nullptr) << "the town's grid";
  const automap_record* back = after.find_numbered(1, 32, 32, 13, 19);
  ASSERT_NE(back, nullptr);
  EXPECT_EQ(back->kind, automap_map_kind::numbered);
  EXPECT_EQ(back->page, 0x10u) << "column page 0, row page 1";
  EXPECT_EQ(after.find_numbered(1, 32, 32, 13, 3), nullptr)
      << "another page is another record";
  EXPECT_TRUE(automap_state::seen(*back, 13, 19));
  EXPECT_TRUE(automap_state::seen(*back, 12, 19));
  EXPECT_FALSE(automap_state::seen(*back, 11, 19));
  EXPECT_EQ(automap_state::numbered_stored_x(*back, 13, 19), 11u);
  EXPECT_EQ(automap_state::numbered_stored_y(*back, 13, 19), 4u);
  EXPECT_EQ(automap_state::numbered_turns(*back, 13, 19), 2u);
  EXPECT_TRUE(automap_state::numbered_crossed(*back, 13, 19, 6));
  EXPECT_TRUE(automap_state::numbered_crossed(*back, 12, 19, 2));
  EXPECT_FALSE(automap_state::numbered_crossed(*back, 13, 19, 2));
  EXPECT_EQ(automap_state::marker_at(*back, 13, 19), automap_marker::entrance);
}

TEST(AutomapSidecar, ALevelRidesVersionFour) {
  // The mine's levels (#652): two pages of the same square on two levels,
  // and the ruins' page and the town beside them with no level.
  automap_state before;
  automap_record& one = before.record_for_numbered(2, 49, 48, 47, 50, 1);
  automap_record& two = before.record_for_numbered(2, 49, 48, 47, 50, 2);
  ASSERT_TRUE(before.stand_on_numbered(one, 47, 50, 4, 12, 0));
  ASSERT_TRUE(before.stand_on_numbered(two, 47, 50, 15, 0, 0));
  automap_record& ruins = before.record_for_numbered(1, 32, 32, 0, 15);
  ASSERT_TRUE(before.stand_on_numbered(ruins, 0, 15, 11, 2, 0));
  before.reveal(before.record_for(1, 16, 16), 3, 3);

  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = before.write_sidecar(bytes);
  ASSERT_EQ(size, before.sidecar_bytes());
  EXPECT_EQ(bytes[3], 4u);
  constexpr std::size_t row = 113 + 1 + 256 + 256 + 1;
  EXPECT_EQ(bytes[6] | (bytes[7] << 8U), static_cast<int>(row));
  EXPECT_EQ(size, 8u + (4u * row));

  automap_state after;
  ASSERT_TRUE(after.read_sidecar({bytes.data(), size}));
  EXPECT_EQ(after.records_used(), 4u);
  const automap_record* back_one = after.find_numbered(2, 49, 48, 47, 50, 1);
  const automap_record* back_two = after.find_numbered(2, 49, 48, 47, 50, 2);
  ASSERT_NE(back_one, nullptr);
  ASSERT_NE(back_two, nullptr);
  EXPECT_EQ(automap_state::numbered_stored_x(*back_one, 47, 50), 4u);
  EXPECT_EQ(automap_state::numbered_stored_x(*back_two, 47, 50), 15u);
  EXPECT_NE(after.find_numbered(1, 32, 32, 0, 15), nullptr)
      << "the ruins' page, at level zero";
  EXPECT_NE(after.find(1, 16, 16), nullptr);
}

TEST(AutomapSidecar, AStoreWithNoLevelIsStillWrittenAsVersionThree) {
  // Byte for byte what the build before levels wrote, and a page read from
  // it is at level zero.
  automap_state before;
  automap_record& page = before.record_for_numbered(1, 32, 32, 0, 15);
  ASSERT_TRUE(before.stand_on_numbered(page, 0, 15, 11, 2, 0));
  EXPECT_FALSE(before.holds_levels());
  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = before.write_sidecar(bytes);
  EXPECT_EQ(bytes[3], 3u);
  EXPECT_EQ(size, 8u + 626u);
  automap_state after;
  ASSERT_TRUE(after.read_sidecar({bytes.data(), size}));
  const automap_record* back = after.find_numbered(1, 32, 32, 0, 15);
  ASSERT_NE(back, nullptr);
  EXPECT_EQ(back->level, 0u);
}

TEST(AutomapSidecar, AVersionTwoFileWithANumberedKindByteHasNoPages) {
  // Only version 3 carries a page's fields, so a version-2 row that says
  // it is one is read as a grid, as any unknown kind is.
  automap_state state;
  state.reveal(state.record_for(3, 0, 0), 1, 1);
  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = state.write_sidecar(bytes);
  ASSERT_EQ(bytes[3], 2u);
  bytes[8 + 3] = 2;  // the row's kind byte
  automap_state other;
  ASSERT_TRUE(other.read_sidecar({bytes.data(), size}));
  const automap_record* back = other.find(3, 0, 0);
  ASSERT_NE(back, nullptr);
  EXPECT_EQ(back->kind, automap_map_kind::grid);
}

TEST(AutomapSidecar, AFileFromTheVersionBeforeTheOverlandStillOpens) {
  // Laid out from version 1's own documented shape (automap.h) rather
  // than written by anything here: the point is that a player's existing
  // `AFMAP<L>.DAT` opens, and a test that produced it with today's writer
  // would only be agreeing with itself.
  constexpr std::size_t header = machine::automap_sidecar_header_bytes;
  constexpr std::size_t stride = machine::automap_sidecar_v1_record_bytes;
  std::vector<std::uint8_t> file(header + stride, 0);
  file[0] = 'A';
  file[1] = 'F';
  file[2] = 'M';
  file[3] = machine::automap_sidecar_first_version;
  file[4] = 1;  // one record
  file[5] = 0;
  file[6] = static_cast<std::uint8_t>(stride);
  file[7] = static_cast<std::uint8_t>(stride >> 8U);

  std::uint8_t* row = file.data() + header;
  row[0] = 3;  // disk
  row[1] = 0;  // area
  row[2] = 3;  // geometry block
  row[3] = 1;  // one mark
  // Cell (8, 11) of a sixteen-by-sixteen grid, bit `y * 16 + x`.
  constexpr unsigned cell = (11U * 16U) + 8U;
  row[4 + (cell / 8U)] = static_cast<std::uint8_t>(1U << (cell % 8U));
  row[4 + machine::automap_grid_seen_bytes] = 8;  // mark x
  row[4 + machine::automap_grid_seen_bytes + automap_max_markers] = 11;
  row[4 + machine::automap_grid_seen_bytes + (2 * automap_max_markers)] =
      static_cast<std::uint8_t>(automap_marker::entrance);

  automap_state state;
  ASSERT_TRUE(state.read_sidecar(file));
  EXPECT_EQ(state.records_used(), 1u);
  const automap_record* back = state.find(3, 0, 3);
  ASSERT_NE(back, nullptr);
  EXPECT_EQ(back->kind, automap_map_kind::grid) << "a version-1 record is one";
  EXPECT_TRUE(automap_state::seen(*back, 8, 11));
  EXPECT_FALSE(automap_state::seen(*back, 0, 0));
  EXPECT_EQ(automap_state::marker_at(*back, 8, 11), automap_marker::entrance);

  // And what is written back out is version 2, whatever was read in.
  std::array<std::uint8_t, slot_store_automap_capacity> out{};
  const std::size_t size = state.write_sidecar(out);
  ASSERT_GT(size, 0u);
  EXPECT_EQ(out[3], machine::automap_sidecar_version);
}

TEST(AutomapSidecar, AVersionOneHeaderWithTodaysStrideIsRefused) {
  // The version and the record width have to agree, or a reader indexes
  // into the wrong rows and paints a map nobody has walked.
  automap_state state;
  state.reveal(state.record_for(3, 0, 0), 1, 1);
  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = state.write_sidecar(bytes);
  ASSERT_GT(size, 0u);
  bytes[3] = machine::automap_sidecar_first_version;

  automap_state other;
  other.reveal(other.record_for(9, 9, 9), 5, 5);
  EXPECT_FALSE(other.read_sidecar({bytes.data(), size}));
  EXPECT_NE(other.find(9, 9, 9), nullptr) << "and nothing was lost saying so";
}

TEST(AutomapSidecar, AnEmptyTableIsAFileAndNotNothing) {
  automap_state state;
  std::array<std::uint8_t, slot_store_automap_capacity> bytes{};
  const std::size_t size = state.write_sidecar(bytes);
  EXPECT_EQ(size, 8u) << "the header alone";

  automap_state after;
  after.reveal(after.record_for(1, 1, 1), 0, 0);
  EXPECT_TRUE(after.read_sidecar({bytes.data(), size}));
  EXPECT_EQ(after.records_used(), 0u) << "and it replaces what was there";
}

TEST(AutomapSidecar, AFullStoreAtItsWidestFitsTheSlotStoresBuffer) {
  // #653: every record a numbered page with a level (#652), the widest row
  // the sidecar writes, and the buffer a host writes it through holds it
  // exactly.
  auto before = std::make_unique<automap_state>();
  for (unsigned i = 0; i < automap_state::max_records; ++i) {
    const unsigned x = (i % 16U) * 16U;
    const unsigned y = (i / 16U) * 16U;
    automap_record& page = before->record_for_numbered(2, 49, 48, x, y, 3);
    ASSERT_TRUE(before->stand_on_numbered(page, x, y, i % 16U, 3, 1));
  }
  ASSERT_EQ(before->records_used(), automap_state::max_records);
  EXPECT_EQ(before->sidecar_bytes(), slot_store_automap_capacity);

  std::vector<std::uint8_t> bytes(slot_store_automap_capacity);
  ASSERT_EQ(before->write_sidecar(bytes), slot_store_automap_capacity);
  auto after = std::make_unique<automap_state>();
  ASSERT_TRUE(after->read_sidecar(bytes));
  EXPECT_EQ(after->records_used(), automap_state::max_records);
  const automap_record* last =
      after->find_numbered(2, 49, 48, 15U * 16U, 15U * 16U, 3);
  ASSERT_NE(last, nullptr);
  EXPECT_EQ(automap_state::numbered_stored_x(*last, 15U * 16U, 15U * 16U), 15U);
}

TEST(AutomapSidecar, ACountAboveTheCapacityIsRefused) {
  // The count is what a build with a smaller capacity refuses a larger
  // store's file by (automap.h, `read_sidecar`); this build does the same
  // above its own.
  automap_state state;
  state.reveal(state.record_for(3, 0, 0), 1, 1);
  std::vector<std::uint8_t> bytes(slot_store_automap_capacity);
  const std::size_t size = state.write_sidecar(bytes);
  ASSERT_GT(size, 0u);
  constexpr std::size_t too_many = automap_state::max_records + 1;
  bytes[4] = static_cast<std::uint8_t>(too_many);
  bytes[5] = static_cast<std::uint8_t>(too_many >> 8U);
  bytes.resize(machine::automap_sidecar_header_bytes +
               (too_many * machine::automap_sidecar_record_bytes));

  automap_state other;
  other.reveal(other.record_for(9, 9, 9), 5, 5);
  EXPECT_FALSE(other.read_sidecar(bytes));
  EXPECT_NE(other.find(9, 9, 9), nullptr);
}

TEST(AutomapSidecar, AFileOfTheOldSixtyFourRecordsStillOpens) {
  // What the build before #653 could write at its fullest: sixty-four
  // records, version 2.
  auto before = std::make_unique<automap_state>();
  for (unsigned i = 0; i < 64; ++i) {
    before->reveal(before->record_for(static_cast<std::uint8_t>(1 + (i / 32)),
                                      static_cast<std::uint8_t>(i % 32), 0),
                   i % 16U, 2);
  }
  std::vector<std::uint8_t> bytes(slot_store_automap_capacity);
  const std::size_t size = before->write_sidecar(bytes);
  ASSERT_EQ(size, machine::automap_sidecar_header_bytes +
                      (64 * machine::automap_sidecar_record_bytes));
  EXPECT_EQ(bytes[3], machine::automap_sidecar_version);

  auto after = std::make_unique<automap_state>();
  ASSERT_TRUE(after->read_sidecar({bytes.data(), size}));
  EXPECT_EQ(after->records_used(), 64u);
  const automap_record* first = after->find(1, 0, 0);
  ASSERT_NE(first, nullptr);
  EXPECT_TRUE(automap_state::seen(*first, 0, 2));
}

TEST(AutomapSidecar, ABufferTooSmallIsRefusedRatherThanTruncated) {
  automap_state state;
  state.reveal(state.record_for(3, 0, 0), 1, 1);
  std::array<std::uint8_t, 16> tiny{};
  EXPECT_EQ(state.write_sidecar(tiny), 0u);
}

// ---------------------------------------------------------------------------
// The store
// ---------------------------------------------------------------------------

TEST(SlotStore, OffItReadsNothingAndWritesNothing) {
  rig r;
  r.store.attach(*r.box);
  r.explore(3, 0, 0, 4, 4);
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  EXPECT_FALSE(r.has(slot_a_path));
  EXPECT_EQ(r.store.writes(), 0u);
  EXPECT_EQ(r.store.reads(), 0u);
}

TEST(SlotStore, ANewMachineStartsWithNothingWhateverIsOnTheDisk) {
  // Every run starts at the program's main menu with no party in it. A
  // map read in here would be overwritten by the first load and handed to
  // a new party by the first *Begin adventuring*, which is the bug that
  // retired the file that follows the machine between saves.
  rig first;
  first.store.enable(true);
  first.store.attach(*first.box);
  first.explore(3, 0, 0, 6, 6);
  first.cite(journal_kind::tale, 4);
  first.store.saw(event_of(file_action::create, game_slot_a));
  first.store.saw(event_of(file_action::close, game_slot_a));
  const std::vector<std::uint8_t> map = first.bytes_of(slot_a_path);
  const std::vector<std::uint8_t> log = first.bytes_of(log_slot_a_path);

  rig second;
  second.put(slot_a_path, map);
  second.put(log_slot_a_path, log);
  // Under the names an earlier build read at startup, too.
  second.put(retired_map_path, map);
  second.put(retired_log_path, log);
  second.store.enable(true);
  second.store.attach(*second.box);

  EXPECT_EQ(second.store.reads(), 0u);
  EXPECT_EQ(second.maps().records_used(), 0u);
  EXPECT_TRUE(second.log.seen().empty());
}

TEST(SlotStore, AttachTakesAwayTheFilesAnEarlierBuildKeptBetweenSaves) {
  rig r;
  const std::array<std::uint8_t, 4> stale{'A', 'F', 'M', 2};
  r.put(retired_map_path, stale);
  r.put(retired_log_path, stale);
  r.put(slot_a_path, stale);
  r.store.enable(true);
  r.store.attach(*r.box);

  EXPECT_FALSE(r.has(retired_map_path));
  EXPECT_FALSE(r.has(retired_log_path));
  EXPECT_TRUE(r.has(slot_a_path)) << "a slot's own file is not one of them";
  EXPECT_EQ(r.store.trouble(), slot_trouble::none);
}

TEST(SlotStore, OffAttachLeavesEveryFileWhereItIs) {
  rig r;
  const std::array<std::uint8_t, 4> stale{'A', 'F', 'M', 2};
  r.put(retired_map_path, stale);
  r.store.attach(*r.box);

  EXPECT_TRUE(r.has(retired_map_path))
      << "a player who has not asked for sidecars has not asked for this";
}

TEST(SlotStore, ASavedSlotGetsItsOwnSnapshot) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(3, 0, 0, 2, 3);

  // The program makes the slot file and closes it. Created means saved.
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  EXPECT_EQ(r.store.slot(), 'A');
  ASSERT_TRUE(r.has(slot_a_path)) << "the snapshot";
  EXPECT_FALSE(r.has(retired_map_path)) << "and nothing beside it";
  EXPECT_EQ(r.store.writes(), 1u);

  automap_state snapshot;
  ASSERT_TRUE(snapshot.read_sidecar(r.bytes_of(slot_a_path)));
  const automap_record* map = snapshot.find(3, 0, 0);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 2, 3));
}

TEST(SlotStore, LoadingASlotReplacesTheTableWithThatSlotsOwn) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);

  // Slot A: one cell of one map, saved.
  r.explore(3, 0, 0, 2, 3);
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  // Slot B: a different playthrough, somewhere else entirely.
  r.maps().clear();
  r.explore(8, 29, 4, 12, 12);
  r.store.saw(event_of(file_action::create, game_slot_b));
  r.store.saw(event_of(file_action::close, game_slot_b));
  ASSERT_TRUE(r.has(slot_a_path));
  ASSERT_TRUE(r.has(slot_b_path)) << "two slots, two snapshots";

  // Now the player loads A back. Found, not created, is a load.
  r.store.saw(event_of(file_action::open, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  const automap_record* city = r.maps().find(3, 0, 0);
  ASSERT_NE(city, nullptr);
  EXPECT_TRUE(automap_state::seen(*city, 2, 3));
  EXPECT_EQ(r.maps().find(8, 29, 4), nullptr)
      << "B's streets are not in A's map";
}

TEST(SlotStore, ALoadedPartyDidNotWalkFromWhereTheLastOneStood) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(3, 0, 0, 2, 3);
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  const auto stand = [&](std::uint8_t area, std::uint8_t x, std::uint8_t y) {
    for (int look = 0; look < 8; ++look) {
      static_cast<void>(r.maps().observe(3, area, 0, x, y));
    }
  };
  // On another map, and slot A loaded there.
  stand(7, 9, 9);
  ASSERT_TRUE(r.maps().settled());
  r.store.saw(event_of(file_action::open, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));
  EXPECT_FALSE(r.maps().settled());
  stand(0, 2, 3);
  EXPECT_EQ(r.maps().find(3, 7, 0), nullptr)
      << "slot A's party was never there to leave it";
  const automap_record* map = r.maps().find(3, 0, 0);
  ASSERT_NE(map, nullptr);
  EXPECT_EQ(map->marker_count, 0) << "and it came in by no door";
}

TEST(SlotStore, ASlotWithNoSnapshotComesBackEmpty) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(3, 0, 0, 1, 1);

  // A save made before this was ever switched on: the game's slot file
  // exists, ours does not. The party now in the machine is that slot's
  // party, and it has never walked anywhere this table knows about.
  r.store.saw(event_of(file_action::open, game_slot_b));
  r.store.saw(event_of(file_action::close, game_slot_b));

  EXPECT_EQ(r.maps().records_used(), 0u)
      << "the previous playthrough's streets are not this one's";
  EXPECT_EQ(r.store.reads(), 0u);
  EXPECT_EQ(r.store.trouble(), slot_trouble::none);
}

TEST(SlotStore, LoadingASlotDoesNotCloseThePanelThePlayerHasOpen) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(3, 0, 0, 1, 1);
  r.maps().set_panel_open(true);

  r.store.saw(event_of(file_action::open, game_slot_b));
  r.store.saw(event_of(file_action::close, game_slot_b));

  EXPECT_EQ(r.maps().records_used(), 0u) << "the records went";
  EXPECT_TRUE(r.maps().panel_open())
      << "and the panel did not: which map is remembered is not whether "
         "the player asked to see one";
}

TEST(SlotStore, TheLoadMenuLookingAtEverySlotIsNotNineLoads) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);

  // Slot B has a snapshot; slot A does not.
  r.explore(8, 29, 4, 12, 12);
  r.store.saw(event_of(file_action::create, game_slot_b));
  r.store.saw(event_of(file_action::close, game_slot_b));
  r.maps().clear();
  r.explore(3, 0, 0, 7, 7);

  // The load menu opens every slot in the directory in turn to find out
  // which exist, and gives each back without reading a byte. None of
  // those is a load.
  r.store.saw(event_of(file_action::open, game_slot_a, false));
  r.store.saw(event_of(file_action::close, game_slot_a, false));
  r.store.saw(event_of(file_action::open, game_slot_b, false));
  r.store.saw(event_of(file_action::close, game_slot_b, false));

  EXPECT_EQ(r.store.slot(), 'B') << "the save, and neither of the looks";
  const automap_record* here = r.maps().find(3, 0, 0);
  ASSERT_NE(here, nullptr) << "and the table in the machine is untouched";
  EXPECT_TRUE(automap_state::seen(*here, 7, 7));
  EXPECT_EQ(r.maps().find(8, 29, 4), nullptr) << "B's map was not pulled in";
}

TEST(SlotStore, ItOnlyWatchesTheProgramsSaveSlots) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(3, 0, 0, 1, 1);

  // Every other file the program touches while it saves — the character
  // files beside the slot, the archives it reads all run long — must not
  // be mistaken for one.
  r.store.saw(event_of(file_action::create, "SAVE\\CHRDATA1.SAV"));
  r.store.saw(event_of(file_action::close, "SAVE\\CHRDATA1.SAV"));
  r.store.saw(event_of(file_action::open, "GEO3.DAX"));
  r.store.saw(event_of(file_action::close, "GEO3.DAX"));
  r.store.saw(event_of(file_action::open, "SAVE\\SAVGAM.DAT"));
  r.store.saw(event_of(file_action::close, "SAVE\\SAVGAM.DAT"));

  EXPECT_EQ(r.store.slot(), 0);
  EXPECT_EQ(r.store.writes(), 0u);
}

TEST(SlotStore, AFailedOpenIsNotASlotEvent) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(3, 0, 0, 1, 1);

  // The program asking whether a slot exists is exactly how the load
  // menu builds its list, and it is not a load.
  file_event missing = event_of(file_action::open, game_slot_a);
  missing.error = vfs_error::file_not_found;
  r.store.saw(missing);

  EXPECT_EQ(r.store.slot(), 0);
  EXPECT_EQ(r.store.reads(), 0u);
}

TEST(SlotStore, SomethingElseUnderOurNameIsRefusedAndSaidOutLoud) {
  rig r;
  const std::array<std::uint8_t, 12> impostor{'N', 'O', 'T', 'M', 'I', 'N',
                                              'E', 0,   0,   0,   0,   0};
  r.put(slot_a_path, impostor);
  r.store.enable(true);
  r.store.attach(*r.box);

  r.store.saw(event_of(file_action::open, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  EXPECT_EQ(r.store.reads(), 0u);
  EXPECT_EQ(r.store.trouble(), slot_trouble::not_a_sidecar);
  EXPECT_EQ(r.maps().records_used(), 0u);
}

// ---------------------------------------------------------------------------
// The wilderness, which needed no file of its own (#351)
// ---------------------------------------------------------------------------

TEST(SlotStore, AnOverlandRecordRidesTheSlotSnapshot) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);

  // One dungeon square and one wilderness square, which are two kinds of
  // record in one table (`machine/automap.h`). The explored overlay keeps
  // nothing of its own and reads the second kind, so if the snapshot
  // carries it the overlay is per-slot and there is nothing else to do.
  r.explore(3, 0, 0, 2, 3);
  automap_record& overland = r.maps().record_for_overland(8, 29);
  r.maps().reveal(overland, 5, 7);

  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  automap_state snapshot;
  ASSERT_TRUE(snapshot.read_sidecar(r.bytes_of(slot_a_path)));
  const automap_record* dungeon = snapshot.find(3, 0, 0);
  ASSERT_NE(dungeon, nullptr);
  EXPECT_TRUE(automap_state::seen(*dungeon, 2, 3));
  const automap_record* wilderness = snapshot.find_overland(8, 29);
  ASSERT_NE(wilderness, nullptr) << "the overworld is in the slot's file";
  EXPECT_TRUE(automap_state::seen(*wilderness, 5, 7));
}

// ---------------------------------------------------------------------------
// The journal's read log, which did need one (#351)
// ---------------------------------------------------------------------------

TEST(SlotStore, OffTheReadLogIsNeitherWrittenNorRead) {
  rig r;
  r.cite(journal_kind::entry, 12);
  r.store.attach(*r.box);
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  EXPECT_FALSE(r.has(log_slot_a_path));
}

TEST(SlotStore, ASavedSlotGetsItsOwnReadLog) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.cite(journal_kind::entry, 12);

  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  ASSERT_TRUE(r.has(log_slot_a_path)) << "the snapshot";
  EXPECT_FALSE(r.has(retired_log_path)) << "and nothing beside it";

  journal_store snapshot;
  ASSERT_TRUE(snapshot.read_log_sidecar(r.bytes_of(log_slot_a_path)));
  ASSERT_EQ(snapshot.seen().size(), 1u);
  EXPECT_EQ(snapshot.seen()[0].what.number, 12);
}

TEST(SlotStore, LoadingASlotReplacesTheReadLogWithThatSlotsOwn) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);

  // Two parties in one directory, which is the test #351 asked for: A is
  // sent to Entry 12, B to Tale 4, and neither is ever told about the
  // other's.
  r.cite(journal_kind::entry, 12);
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  r.box->journal().clear_seen();
  r.log.set_seen({});
  r.cite(journal_kind::tale, 4);
  r.store.saw(event_of(file_action::create, game_slot_b));
  r.store.saw(event_of(file_action::close, game_slot_b));
  ASSERT_TRUE(r.has(log_slot_a_path));
  ASSERT_TRUE(r.has(log_slot_b_path)) << "two slots, two logs";

  // Now the player loads A back.
  r.store.saw(event_of(file_action::open, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  ASSERT_EQ(r.log.seen().size(), 1u);
  EXPECT_EQ(r.log.seen()[0].what.kind, journal_kind::entry);
  EXPECT_EQ(r.log.seen()[0].what.number, 12) << "B's reading list is not A's";

  // And into the machine, which is where the reader draws it from: a
  // store put right while the panel still listed B's would be the same
  // bug one layer up.
  const std::span<const machine::journal_seen_row> shown =
      r.box->journal().seen();
  ASSERT_EQ(shown.size(), 1u);
  EXPECT_EQ(shown[0].what.kind, journal_kind::entry);
  EXPECT_EQ(shown[0].what.number, 12);
}

TEST(SlotStore, ASlotWithNoReadLogComesBackEmpty) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  // The last party's list, in the store and in the machine.
  r.cite(journal_kind::entry, 12);
  ASSERT_EQ(r.log.seen().size(), 1u);

  // A save made before this was ever switched on. An empty log is the
  // truth about a playthrough nobody recorded one for, and keeping the
  // last party's would tell this one it had already read things it has
  // never been sent to.
  r.store.saw(event_of(file_action::open, game_slot_b));
  r.store.saw(event_of(file_action::close, game_slot_b));

  EXPECT_TRUE(r.log.seen().empty());
  EXPECT_TRUE(r.box->journal().seen().empty());
  EXPECT_EQ(r.store.trouble(), slot_trouble::none);
}

TEST(SlotStore, AMarkedRowStaysMarkedAcrossASaveAndALoad) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.cite(journal_kind::proclamation, 7);
  static_cast<void>(r.box->journal().mark_seen_read(
      {.kind = journal_kind::proclamation, .number = 7}));
  r.log.set_seen(r.box->journal().seen());

  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));
  r.box->journal().clear_seen();
  r.log.set_seen({});
  r.store.saw(event_of(file_action::open, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  ASSERT_EQ(r.log.seen().size(), 1u);
  EXPECT_TRUE(r.log.seen()[0].read)
      << "whether the player opened it is part of the row";
  ASSERT_EQ(r.box->journal().seen().size(), 1u);
  EXPECT_TRUE(r.box->journal().seen()[0].read);
}

TEST(SlotStore, SomethingElseUnderTheLogsNameIsRefusedAndSaidOutLoud) {
  rig r;
  const std::array<std::uint8_t, 12> impostor{'N', 'O', 'T', 'M', 'I', 'N',
                                              'E', 0,   0,   0,   0,   0};
  r.put(log_slot_a_path, impostor);
  r.store.enable(true);
  r.store.attach(*r.box);

  r.store.saw(event_of(file_action::open, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  EXPECT_EQ(r.store.trouble(), slot_trouble::not_a_sidecar);
  EXPECT_TRUE(r.log.seen().empty());
}

// ---------------------------------------------------------------------------
// Nothing appears until there is something to put in it (#385)
// ---------------------------------------------------------------------------

TEST(SlotStore, ASaveWithNothingAccumulatedPutsNoFileInTheDirectory) {
  // The sentence the desktop host prints when it asks permission, as an
  // assertion (`hosts/sdl/src/sidecar_consent.h`): a player who says yes
  // and then saves before walking anywhere or being cited anything finds
  // their `SAVE\` exactly as they left it. Without this the save close
  // wrote two eight-byte headers into it — the slot's map and its log —
  // each a file of ours in a directory of theirs, saying nothing.
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);

  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  EXPECT_FALSE(r.has(slot_a_path));
  EXPECT_FALSE(r.has(log_slot_a_path));
  EXPECT_EQ(r.store.writes(), 0u);
  EXPECT_EQ(r.store.trouble(), slot_trouble::none);
}

TEST(SlotStore, AnEmptySnapshotStillReplacesOneThatIsThere) {
  // The other half, and the half that must not be lost to the one above:
  // a header-only sidecar is refused only where it would *create* a file.
  // Over a snapshot that exists it is written like any other, because an
  // empty map and an empty log are the truth about the party saving now
  // and the last party's would be a lie about it.
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(3, 0, 0, 1, 1);
  r.cite(journal_kind::entry, 12);
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));
  ASSERT_TRUE(r.has(slot_a_path));
  ASSERT_TRUE(r.has(log_slot_a_path));

  // A different party in the same machine, saving over slot A.
  r.maps().clear();
  r.box->journal().clear_seen();
  r.log.set_seen({});
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));

  ASSERT_TRUE(r.has(slot_a_path));
  ASSERT_TRUE(r.has(log_slot_a_path));
  automap_state read_back;
  ASSERT_TRUE(read_back.read_sidecar(r.bytes_of(slot_a_path)));
  EXPECT_EQ(read_back.records_used(), 0u)
      << "the last party's streets are not this one's";
  journal_store log_back;
  ASSERT_TRUE(log_back.read_log_sidecar(r.bytes_of(log_slot_a_path)));
  EXPECT_TRUE(log_back.seen().empty());
}

// ---------------------------------------------------------------------------
// Beside the saves, wherever the copy keeps them (#397)
// ---------------------------------------------------------------------------

/// A rig laid out as a copy started in `\POOLRAD` whose configuration
/// file names `saves`.
void lay_out_in_poolrad(rig& r, std::string_view saves) {
  ASSERT_EQ(r.files->mkdir(path_of("POOLRAD")), vfs_error::none);
  r.configure("POOLRAD\\POOL.CFG", saves);
  ASSERT_EQ(r.box->dos().set_current_directory(*r.files, path_of("POOLRAD")),
            vfs_error::none);
}

TEST(SlotStoreDirectory, ACopyThatSavesBesideItsGameFilesGetsItsSidecarsThere) {
  rig r;
  lay_out_in_poolrad(r, "C:\\POOLRAD\\");
  r.store.enable(true);
  r.store.attach(*r.box);
  ASSERT_NE(r.store.save_directory(), nullptr);
  EXPECT_EQ(*r.store.save_directory(), path_of("POOLRAD"));

  r.explore(3, 0, 0, 1, 1);
  r.store.saw(event_of(file_action::create, "POOLRAD\\SAVGAMA.DAT"));
  r.store.saw(event_of(file_action::close, "POOLRAD\\SAVGAMA.DAT"));
  EXPECT_EQ(r.store.slot(), 'A');
  EXPECT_TRUE(r.has("POOLRAD\\AFMAPA.DAT"));
  EXPECT_FALSE(r.has(slot_a_path));
}

TEST(SlotStoreDirectory, ACopyThatSavesOneFurtherDownGetsThemThere) {
  rig r;
  lay_out_in_poolrad(r, R"(C:\POOLRAD\SAVE\)");
  r.store.enable(true);
  r.store.attach(*r.box);

  r.explore(3, 0, 0, 1, 1);
  // The archive release's slot is not this copy's, and is not watched.
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));
  EXPECT_EQ(r.store.slot(), 0);

  r.store.saw(event_of(file_action::create, "POOLRAD\\SAVE\\SAVGAMB.DAT"));
  r.store.saw(event_of(file_action::close, "POOLRAD\\SAVE\\SAVGAMB.DAT"));
  EXPECT_EQ(r.store.slot(), 'B');
  EXPECT_TRUE(r.has("POOLRAD\\SAVE\\AFMAPB.DAT"));
}

TEST(SlotStoreDirectory, ACopyThatDoesNotSayGetsNoSidecarsAndSaysSo) {
  rig r;
  // Started somewhere with no configuration file of its own: the one at
  // the root is not the one the program would open.
  ASSERT_EQ(r.files->mkdir(path_of("OTHERDIR")), vfs_error::none);
  ASSERT_EQ(r.box->dos().set_current_directory(*r.files, path_of("OTHERDIR")),
            vfs_error::none);
  r.store.enable(true);
  r.store.attach(*r.box);

  EXPECT_EQ(r.store.save_directory(), nullptr);
  EXPECT_EQ(r.store.trouble(), slot_trouble::no_save_directory);
  EXPECT_EQ(r.store.save_directory_trouble(),
            machine::save_directory_trouble::no_config);
  EXPECT_STREQ(slot_trouble_name(r.store.trouble()), "no-save-directory");

  r.explore(3, 0, 0, 1, 1);
  r.store.saw(event_of(file_action::create, game_slot_a));
  r.store.saw(event_of(file_action::close, game_slot_a));
  EXPECT_EQ(r.store.writes(), 0u);
  EXPECT_FALSE(r.has(slot_a_path));
  EXPECT_FALSE(r.has("OTHERDIR\\AFMAPA.DAT"));
}

// ---------------------------------------------------------------------------
// Beside Curse of the Azure Bonds' saves (#587)
// ---------------------------------------------------------------------------

/// A copy laid out the way Curse of the Azure Bonds is sold: started in
/// `\CURSE`, saving in `\CURSE\SAVE`, and its configuration file
/// `CURSE.CFG`, four lines with the save directory on the **third**. No
/// `POOL.CFG` anywhere. The fourth line of this rig's file names a
/// directory too, which is where a reader that took `POOL.CFG`'s line
/// would put the files.
constexpr std::string_view curse_saves = "CURSE\\SAVE";
constexpr std::string_view curse_slot_c = "CURSE\\SAVE\\SAVGAMC.DAT";
constexpr std::string_view curse_slot_d = "CURSE\\SAVE\\SAVGAMD.DAT";
constexpr std::string_view curse_map_c = "CURSE\\SAVE\\AFMAPC.DAT";
constexpr std::string_view curse_log_c = "CURSE\\SAVE\\AFSEENC.DAT";
constexpr std::string_view curse_map_d = "CURSE\\SAVE\\AFMAPD.DAT";
constexpr std::string_view curse_log_d = "CURSE\\SAVE\\AFSEEND.DAT";

void lay_out_as_curse(rig& r) {
  ASSERT_EQ(r.files->unlink(path_of("POOL.CFG")), vfs_error::none);
  ASSERT_EQ(r.files->mkdir(path_of("CURSE")), vfs_error::none);
  ASSERT_EQ(r.files->mkdir(path_of(curse_saves)), vfs_error::none);
  const std::string_view text =
      "-\r\n-\r\nC:\\CURSE\\SAVE\\\r\nC:\\CURSE\\FOURTH\\\r\n";
  r.put("CURSE\\CURSE.CFG",
        {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()});
  ASSERT_EQ(r.box->dos().set_current_directory(*r.files, path_of("CURSE")),
            vfs_error::none);
}

TEST(SlotStoreOnCurse, TheSaveDirectoryIsTheOneTheThirdLineNames) {
  rig r;
  lay_out_as_curse(r);
  r.store.enable(true);
  r.store.attach(*r.box);
  ASSERT_NE(r.store.save_directory(), nullptr);
  EXPECT_EQ(*r.store.save_directory(), path_of(curse_saves));
  EXPECT_EQ(r.store.trouble(), slot_trouble::none);
  EXPECT_EQ(r.store.save_directory_trouble(),
            machine::save_directory_trouble::none);
}

TEST(SlotStoreOnCurse, ASavedSlotGetsBothSidecarsBesideItsSaves) {
  rig r;
  lay_out_as_curse(r);
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(2, 1, 1, 7, 13);
  r.cite(journal_kind::entry, 31);

  r.store.saw(event_of(file_action::create, curse_slot_c));
  r.store.saw(event_of(file_action::close, curse_slot_c));

  EXPECT_EQ(r.store.slot(), 'C');
  EXPECT_EQ(r.store.trouble(), slot_trouble::none);
  ASSERT_TRUE(r.has(curse_map_c));
  ASSERT_TRUE(r.has(curse_log_c));
  EXPECT_FALSE(r.has("CURSE\\FOURTH\\AFMAPC.DAT")) << "line 4 is not the line";
  EXPECT_FALSE(r.has("CURSE\\FOURTH\\AFSEENC.DAT"));
  EXPECT_FALSE(r.has("CURSE\\AFMAPC.DAT")) << "nor beside the game's files";
  EXPECT_FALSE(r.has("SAVE\\AFMAPC.DAT")) << "nor where another copy saves";

  automap_state map;
  ASSERT_TRUE(map.read_sidecar(r.bytes_of(curse_map_c)));
  const automap_record* room = map.find(2, 1, 1);
  ASSERT_NE(room, nullptr);
  EXPECT_TRUE(automap_state::seen(*room, 7, 13));

  journal_store log;
  ASSERT_TRUE(log.read_log_sidecar(r.bytes_of(curse_log_c)));
  ASSERT_EQ(log.seen().size(), 1u);
  EXPECT_EQ(log.seen()[0].what.kind, journal_kind::entry);
  EXPECT_EQ(log.seen()[0].what.number, 31);
}

TEST(SlotStoreOnCurse, LoadingASlotReadsBothBackFromBesideItsSaves) {
  rig r;
  lay_out_as_curse(r);
  r.store.enable(true);
  r.store.attach(*r.box);

  // Slot C: one square of one map and one citation, saved.
  r.explore(2, 1, 1, 7, 13);
  r.cite(journal_kind::entry, 31);
  r.store.saw(event_of(file_action::create, curse_slot_c));
  r.store.saw(event_of(file_action::close, curse_slot_c));

  // Slot D: another party, somewhere else, sent to another entry.
  r.maps().clear();
  r.box->journal().clear_seen();
  r.log.set_seen({});
  r.explore(3, 2, 5, 4, 4);
  r.cite(journal_kind::entry, 7);
  r.store.saw(event_of(file_action::create, curse_slot_d));
  r.store.saw(event_of(file_action::close, curse_slot_d));
  ASSERT_TRUE(r.has(curse_map_d));
  ASSERT_TRUE(r.has(curse_log_d));

  // The load menu looks at every slot; then the player loads C.
  r.store.saw(event_of(file_action::open, curse_slot_d, false));
  r.store.saw(event_of(file_action::close, curse_slot_d, false));
  r.store.saw(event_of(file_action::open, curse_slot_c));
  r.store.saw(event_of(file_action::close, curse_slot_c));

  EXPECT_EQ(r.store.slot(), 'C');
  EXPECT_EQ(r.store.reads(), 2u) << "the map and the log";
  const automap_record* room = r.maps().find(2, 1, 1);
  ASSERT_NE(room, nullptr);
  EXPECT_TRUE(automap_state::seen(*room, 7, 13));
  EXPECT_EQ(r.maps().find(3, 2, 5), nullptr) << "D's map is not C's";
  const std::span<const machine::journal_seen_row> shown =
      r.box->journal().seen();
  ASSERT_EQ(shown.size(), 1u);
  EXPECT_EQ(shown[0].what.number, 31) << "D's reading list is not C's";
}

// Whether a party plays in story mode (machine/story.h).

constexpr std::string_view mode_slot_a_path = "SAVE\\AFMODEA.DAT";
constexpr std::string_view mode_slot_b_path = "SAVE\\AFMODEB.DAT";

void save_into(rig& r, std::string_view slot) {
  r.store.saw(event_of(file_action::create, slot));
  r.store.saw(event_of(file_action::close, slot));
}
void load_from(rig& r, std::string_view slot) {
  r.store.saw(event_of(file_action::open, slot));
  r.store.saw(event_of(file_action::close, slot));
}

TEST(SlotStoreStoryMode, EachSlotKeepsItsOwnPartysChoice) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.box->story().set_on(true);
  save_into(r, game_slot_a);
  EXPECT_TRUE(r.has(mode_slot_a_path));

  r.box->story().set_on(false);
  save_into(r, game_slot_b);
  EXPECT_FALSE(r.has(mode_slot_b_path)) << "the regular game needs no file";

  load_from(r, game_slot_a);
  EXPECT_TRUE(r.box->story().on());
  load_from(r, game_slot_b);
  EXPECT_FALSE(r.box->story().on());
  EXPECT_EQ(r.store.trouble(), slot_trouble::none);
}

TEST(SlotStoreStoryMode, TheRegularGameIsWrittenOverAStorys) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  r.box->story().set_on(true);
  save_into(r, game_slot_a);
  r.box->story().set_on(false);
  save_into(r, game_slot_a);
  r.box->story().set_on(true);
  load_from(r, game_slot_a);
  EXPECT_FALSE(r.box->story().on());
}

TEST(SlotStoreStoryMode, AFileThatIsNotOneIsTheRegularGameAndSaidAloud) {
  rig r;
  r.store.enable(true);
  r.store.attach(*r.box);
  const std::array<std::uint8_t, 6> longer{'A', 'F', 'S', 1, 1, 0};
  r.put(mode_slot_a_path, longer);
  r.box->story().set_on(true);
  load_from(r, game_slot_a);
  EXPECT_FALSE(r.box->story().on());
  EXPECT_EQ(r.store.trouble(), slot_trouble::not_a_sidecar);
}

TEST(SlotStoreStoryMode, OffNothingIsWrittenAndALoadLeavesTheChoice) {
  rig r;
  r.store.attach(*r.box);
  r.box->story().set_on(true);
  save_into(r, game_slot_a);
  EXPECT_FALSE(r.has(mode_slot_a_path));
  load_from(r, game_slot_a);
  EXPECT_TRUE(r.box->story().on());
}

// Pools of Darkness calls its slot files `.PTY`, and may have another
// game's saves named in its own save directory's style beside them.

TEST(SlotStoreOnPools, ASlotIsTheProgramsOwnWordForOne) {
  rig r;
  ASSERT_EQ(r.files->unlink(path_of("POOL.CFG")), vfs_error::none);
  ASSERT_EQ(r.files->mkdir(path_of("DARKNESS")), vfs_error::none);
  ASSERT_EQ(r.files->mkdir(path_of("DARKNESS\\SAVE")), vfs_error::none);
  const std::string_view text =
      "1\r\nV\r\nM\r\nC:\\DARKNESS\\SAVE\\\r\nC:\\SECRET\\SAVE\\\r\n";
  r.put("DARKNESS\\POOL4.CFG",
        {reinterpret_cast<const std::uint8_t*>(text.data()), text.size()});
  ASSERT_EQ(r.box->dos().set_current_directory(*r.files, path_of("DARKNESS")),
            vfs_error::none);
  sha256_digest pools;
  ASSERT_TRUE(
      machine::parse_digest(machine::known_editions()[3].fingerprint, pools));
  r.box->seams().expected(pools);
  r.store.enable(true);
  r.store.attach(*r.box);
  r.explore(2, 1, 1, 7, 13);

  r.store.saw(event_of(file_action::create, "DARKNESS\\SAVE\\SAVGAMC.DAT"));
  r.store.saw(event_of(file_action::close, "DARKNESS\\SAVE\\SAVGAMC.DAT"));
  EXPECT_EQ(r.store.slot(), 0);

  r.store.saw(event_of(file_action::create, "DARKNESS\\SAVE\\SAVGAMC.PTY"));
  r.store.saw(event_of(file_action::close, "DARKNESS\\SAVE\\SAVGAMC.PTY"));
  EXPECT_EQ(r.store.slot(), 'C');
  EXPECT_TRUE(r.files->exists(path_of("DARKNESS\\SAVE\\AFMAPC.DAT")));
}

}  // namespace
}  // namespace amberfolio::host
