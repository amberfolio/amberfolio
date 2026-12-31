// SPDX-License-Identifier: AGPL-3.0-only
//
// A journal on the program's own disk (carried_journal.h): when the reader
// is answered out of it, and when not.
//
// Every line of text below is this file's own.

#include "amberfolio/host/carried_journal.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "amberfolio/host/host_services.h"
#include "amberfolio/host/journal_store.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_vfs.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/vfs.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

/// As scripts/journal-store.py writes one.
constexpr std::string_view store_text =
    "amberfolio-journal 5\n"
    "edition "
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\n"
    "engine written, not read\n"
    "scanned entry 1 21\n"
    "A TITLE\n\nIts one line\n";

struct rig {
  rig()
      : files(std::make_unique<machine::memory_filesystem>()),
        box(std::make_unique<machine::machine>(machine::memory_layout::pc)) {
    box->set_filesystem(*files);
  }

  void put(std::string_view name, std::string_view text) const {
    const machine::vfs_result<machine::dos_path> path = machine::canonicalize(
        machine::dos_path{}, std::span<const char>(name.data(), name.size()));
    ASSERT_TRUE(path.ok());
    const auto file = files->create(path.value);
    ASSERT_TRUE(file.ok());
    ASSERT_TRUE(files
                    ->write(file.value,
                            {reinterpret_cast<const std::uint8_t*>(text.data()),
                             text.size()})
                    .ok());
    ASSERT_EQ(files->close(file.value), machine::vfs_error::none);
  }
  [[nodiscard]] machine::journal_delivery ask(host_services& services,
                                              std::uint16_t number) const {
    services.serve(
        *box, machine::seam_host_service::journal_open,
        machine::journal_open_argument(
            {.kind = machine::journal_kind::entry, .number = number}));
    return box->journal().delivery();
  }

  std::unique_ptr<machine::memory_filesystem> files;
  std::unique_ptr<machine::machine> box;
};

TEST(CarriedJournal, ADiskWithoutOneHasNothingToSay) {
  const rig r;
  journal_store store;
  ASSERT_TRUE(store.record_scan({.number = 4}, "old"));
  EXPECT_EQ(read_carried_journal(*r.box, store), std::nullopt);
  EXPECT_TRUE(store.empty());
}

TEST(CarriedJournal, IsReadOffTheDiskAndOwedToNoFile) {
  const rig r;
  r.put(carried_journal_filename, store_text);
  journal_store store;
  EXPECT_EQ(read_carried_journal(*r.box, store), journal_trouble::none);
  EXPECT_EQ(store.size(), 1U);
  EXPECT_FALSE(store.changed());
}

TEST(CarriedJournal, AFileThatIsSomethingElseIsSaidToBe) {
  const rig r;
  r.put(carried_journal_filename, "a letter home\n");
  journal_store store;
  EXPECT_EQ(read_carried_journal(*r.box, store), journal_trouble::not_a_store);
  EXPECT_TRUE(store.empty());
}

TEST(CarriedJournal, AnswersTheReaderWhereNoJournalWasReadIn) {
  const rig r;
  r.put(carried_journal_filename, store_text);
  host_services services;
  EXPECT_EQ(r.ask(services, 1), machine::journal_delivery::ready);
  EXPECT_EQ(r.box->journal().text(), "A TITLE\n\nIts one line");
  EXPECT_EQ(r.ask(services, 2), machine::journal_delivery::no_entry);

  journal_store empty;
  services.set_journal_store(&empty);
  EXPECT_EQ(r.ask(services, 1), machine::journal_delivery::ready);
  EXPECT_TRUE(empty.empty()) << "what the host keeps is not touched";
}

TEST(CarriedJournal, AJournalTheHostHasReadComesFirst) {
  const rig r;
  r.put(carried_journal_filename, store_text);
  host_services services;
  journal_store read;
  ASSERT_TRUE(read.record_scan({.number = 1}, "read in"));
  services.set_journal_store(&read);
  EXPECT_EQ(r.ask(services, 1), machine::journal_delivery::ready);
  EXPECT_EQ(r.box->journal().text(), "read in");
}

TEST(CarriedJournal, ABrokenOneIsNoJournal) {
  const rig r;
  r.put(carried_journal_filename, store_text.substr(0, store_text.size() - 6));
  host_services services;
  EXPECT_EQ(r.ask(services, 1), machine::journal_delivery::no_journal);
}

}  // namespace
}  // namespace amberfolio::host
