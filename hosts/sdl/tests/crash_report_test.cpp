// SPDX-License-Identifier: AGPL-3.0-only
//
// crash_report.h: the words this host has for the fault that ended it
// (#654). The report itself is written by a process that is going away,
// which `sdl-host-says-what-ended-it` drives; what is here is the part of
// it that is arithmetic, and that it keeps to the buffer it is handed.

#include "crash_report.h"

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "gtest/gtest.h"

namespace amberfolio::sdl {
namespace {

TEST(CrashReport, AnAccessViolationSaysWhatWasDoneWhere) {
  std::array<char, 128> text{};
  EXPECT_EQ(describe_fault(text, {.code = 0xC0000005U,
                                  .has_access = true,
                                  .access = 0,
                                  .address = 0x10}),
            "access violation reading 0x0000000000000010 (0xC0000005)");
  EXPECT_EQ(
      describe_fault(
          text,
          {.code = 0xC0000005U, .has_access = true, .access = 1, .address = 0}),
      "access violation writing 0x0000000000000000 (0xC0000005)");
  EXPECT_EQ(describe_fault(text, {.code = 0xC0000005U,
                                  .has_access = true,
                                  .access = 8,
                                  .address = 0x7FF612340000ULL}),
            "access violation executing 0x00007FF612340000 (0xC0000005)");
}

TEST(CrashReport, AFaultThatTouchedNothingIsItsNameAndCode) {
  std::array<char, 128> text{};
  EXPECT_EQ(describe_fault(text, {.code = 0xC0000094U}),
            "integer division by zero (0xC0000094)");
  EXPECT_EQ(describe_fault(text, {.code = 0xC00000FDU}),
            "stack overflow (0xC00000FD)");
}

TEST(CrashReport, ACodeWithNoNameIsStillSaid) {
  std::array<char, 128> text{};
  EXPECT_TRUE(fault_name(0xE06D7363U).empty());
  EXPECT_EQ(describe_fault(text, {.code = 0xE06D7363U}),
            "exception 0xE06D7363");
}

TEST(CrashReport, AFrameIsItsModuleAndOffset) {
  std::array<char, 128> text{};
  EXPECT_EQ(describe_frame(text, "amberfolio.exe", 0x1A2B3C),
            "amberfolio.exe+0x1A2B3C");
  EXPECT_EQ(describe_frame(text, {}, 0x7FF612340000ULL), "0x00007FF612340000");
}

TEST(CrashReport, NothingIsWrittenPastTheBuffer) {
  // One spare at each end, to see that neither was touched.
  std::array<char, 18> guarded{};
  guarded.fill('#');
  const std::span<char> room(guarded.data() + 1, guarded.size() - 2);
  const std::string_view said = describe_fault(
      room,
      {.code = 0xC0000005U, .has_access = true, .access = 1, .address = 0});
  EXPECT_EQ(said, "access violatio");
  EXPECT_EQ(guarded.front(), '#');
  EXPECT_EQ(guarded.back(), '#');

  EXPECT_TRUE(describe_fault({}, {.code = 0xC0000005U}).empty());
  EXPECT_TRUE(describe_frame({}, "amberfolio.exe", 1).empty());
}

}  // namespace
}  // namespace amberfolio::sdl
