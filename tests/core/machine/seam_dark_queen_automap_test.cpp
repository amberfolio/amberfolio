// SPDX-License-Identifier: AGPL-3.0-only
//
// The automap panel on The Dark Queen of Krynn (seam_dark_queen_automap.cpp)
// and the maps it draws (dark_queen_map.h), over a map of this file's own.

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "gtest/gtest.h"
#include "seam_dark_queen_rig.h"

namespace amberfolio::machine {
namespace {

using namespace dark_queen_rig;  // NOLINT(google-build-using-namespace)

constexpr std::uint16_t text_paragraph = 0x0A62;
constexpr std::uint16_t clear_cells = 0x09A1;
constexpr std::uint16_t roster_paragraph = 0x1F4E;
constexpr std::uint16_t draw_roster = 0x023B;

TEST(DarkQueenAutomap, WhatThePartySeesIsRememberedWithThePanelShut) {
  const adventuring r;
  r.arm();
  r.wall(20, 5, north, 1);
  r.wait_at_the_bar();
  EXPECT_TRUE(r.seen(20, 6));
  EXPECT_TRUE(r.seen(20, 5));
  EXPECT_TRUE(r.seen(19, 5));
  EXPECT_TRUE(r.seen(21, 6));
  EXPECT_FALSE(r.seen(20, 4)) << "behind a wall";
  EXPECT_FALSE(r.kept().panel_on_screen());
  EXPECT_EQ(r.pixel(r.left_of(8) + 1, r.top_of(6) + 1), 0U);
}

TEST(DarkQueenAutomap, TabDrawsThePanelOnBothPagesAndTakesTheKey) {
  const adventuring r;
  r.arm();
  r.open_the_panel();
  EXPECT_FALSE(r.key_waiting());
  EXPECT_TRUE(r.kept().panel_on_screen());
  for (const std::uint16_t page :
       std::array<std::uint16_t, 2>{0xA000, 0xA400}) {
    // The party is in the middle: column 8 of sixteen, and row 6 of twelve.
    EXPECT_EQ(r.pixel(r.left_of(8) + 3, r.top_of(6) + 1, page), 15U);
    EXPECT_EQ(r.pixel(r.left_of(8), r.top_of(5), page), 8U) << "a floor";
    EXPECT_EQ(r.pixel(r.left_of(8), r.top_of(0), page), 0U) << "not seen";
  }
}

/// Has a routine of the program's go round on its first instruction, so that
/// a step ends in it.
void stay_at(const rig& r, std::uint16_t paragraph, std::uint16_t offset) {
  r.put(live(paragraph), offset, 0xEB);
  r.put(live(paragraph), static_cast<std::uint16_t>(offset + 1), 0xFE);
}

TEST(DarkQueenAutomap, ThePointerIsOffTheScreenWhileThePanelGoesOn) {
  const adventuring r;
  r.arm();
  r.wait_at_the_bar();
  r.type(key_tab);
  r.step_at(poll_paragraph, key_poll);
  stay_at(r, hide_pointer_paragraph, hide_pointer);
  stay_at(r, show_pointer_paragraph, show_pointer);
  r.step_at(bar_paragraph, bar_loop);
  ASSERT_EQ(r.regs()[cpu::sreg::cs], live(hide_pointer_paragraph));
  ASSERT_EQ(r.regs().ip, hide_pointer);
  EXPECT_FALSE(r.kept().panel_on_screen());
  r.put(live(hide_pointer_paragraph), hide_pointer, far_return);
  r.step();
  ASSERT_EQ(r.regs()[cpu::sreg::cs], live(show_pointer_paragraph));
  ASSERT_EQ(r.regs().ip, show_pointer);
  EXPECT_TRUE(r.kept().panel_on_screen());
}

TEST(DarkQueenAutomap, SwitchedOffWithThePointerOffItPutsThePointerBack) {
  const adventuring r;
  r.arm();
  r.wait_at_the_bar();
  r.type(key_tab);
  r.step_at(poll_paragraph, key_poll);
  stay_at(r, hide_pointer_paragraph, hide_pointer);
  stay_at(r, show_pointer_paragraph, show_pointer);
  r.step_at(bar_paragraph, bar_loop);
  ASSERT_EQ(r.box->seams().disable(r.id), seam_reason::none);
  r.put(live(hide_pointer_paragraph), hide_pointer, far_return);
  r.step();
  ASSERT_EQ(r.regs()[cpu::sreg::cs], live(show_pointer_paragraph));
  EXPECT_FALSE(r.kept().panel_on_screen());
  r.put(live(show_pointer_paragraph), show_pointer, far_return);
  r.step();
  EXPECT_FALSE(r.box->seams().armed(r.id));
}

/// The first of the program's calls that puts the party list back: its
/// cells cleared, and then the list for the selected member.
/// `act` is the step that asks for them.
template <typename Act>
void expect_the_roster_back(const adventuring& r, Act act) {
  stay_at(r, text_paragraph, clear_cells);
  stay_at(r, roster_paragraph, draw_roster);
  act();
  const auto argument = [&r](unsigned i) {
    return r.word(data_segment, static_cast<std::uint16_t>(
                                    r.regs()[cpu::reg16::sp] + 4 + (2 * i)));
  };
  ASSERT_EQ(r.regs()[cpu::sreg::cs], live(text_paragraph));
  ASSERT_EQ(r.regs().ip, clear_cells);
  EXPECT_EQ(argument(0), 0x11U) << "left";
  EXPECT_EQ(argument(1), 0x01U) << "top";
  EXPECT_EQ(argument(2), 0x26U) << "right";
  EXPECT_EQ(argument(3), 0x0BU) << "bottom";
  r.put(live(text_paragraph), clear_cells, far_return);
  r.box->step();
  r.box->step();
  ASSERT_EQ(r.regs()[cpu::sreg::cs], live(roster_paragraph));
  ASSERT_EQ(r.regs().ip, draw_roster);
  EXPECT_EQ(argument(0), 0x0010U) << "the member's offset";
  EXPECT_EQ(argument(1), 0x7000U) << "and segment";
  EXPECT_FALSE(r.kept().panel_on_screen());
}

TEST(DarkQueenAutomap, TabAgainPutsThePartyListBack) {
  const adventuring r;
  r.arm();
  r.open_the_panel();
  r.type(key_tab);
  r.step_at(poll_paragraph, key_poll);
  expect_the_roster_back(r, [&r] { r.step_at(bar_paragraph, bar_loop); });
  EXPECT_FALSE(r.kept().panel_open());
}

TEST(DarkQueenAutomap, SomebodyElsesBarGetsThePartyListAndThePanelStaysOpen) {
  const adventuring r;
  r.arm();
  r.open_the_panel();
  r.put_word(data_segment, data_bar_kind, 2);
  r.type(key_tab);
  r.step_at(poll_paragraph, key_poll);
  EXPECT_TRUE(r.key_waiting()) << "its Tab too";
  expect_the_roster_back(r, [&r] { r.step_at(bar_paragraph, bar_loop); });
  EXPECT_TRUE(r.kept().panel_open());
}

TEST(DarkQueenAutomap, SwitchedOffItPutsThePartyListBackFirst) {
  const adventuring r;
  r.arm();
  r.open_the_panel();
  ASSERT_EQ(r.box->seams().disable(r.id), seam_reason::none);
  EXPECT_TRUE(r.box->seams().armed(r.id));
  expect_the_roster_back(r, [&r] { r.step_at(bar_paragraph, bar_loop); });
}

TEST(DarkQueenAutomap, TakesTheKeysThatOnlyRedrawTheListAndNoOthers) {
  const adventuring r;
  r.arm();
  r.type(key_home);
  r.step_at(poll_paragraph, key_poll);
  EXPECT_TRUE(r.key_waiting()) << "no panel, no claim";
  r.put_word(bda::segment, bda::keyboard_buffer_head,
             r.word(bda::segment, bda::keyboard_buffer_tail));
  r.open_the_panel();
  r.type(key_home);
  r.step_at(poll_paragraph, key_poll);
  EXPECT_FALSE(r.key_waiting());
  r.type(key_up);
  r.step_at(poll_paragraph, key_poll);
  EXPECT_TRUE(r.key_waiting());
}

TEST(DarkQueenAutomap, AClearOfItsCellsTakesItOffAndOneBesideItDoesNot) {
  const adventuring r;
  r.arm();
  r.open_the_panel();
  const std::uint32_t drawn = r.kept().drawn_signature();
  r.push(std::array<std::uint16_t, 6>{0, 0, 1, 0x11, 0x26, 0x16});
  r.step_at(text_paragraph, clear_cells);
  EXPECT_TRUE(r.kept().panel_on_screen());
  EXPECT_EQ(r.kept().drawn_signature(), drawn);
  r.push(std::array<std::uint16_t, 6>{0, 0, 1, 1, 0x26, 0x16});
  r.step_at(text_paragraph, clear_cells);
  EXPECT_FALSE(r.kept().panel_on_screen());
}

TEST(DarkQueenAutomap, ThePartyListDrawnOverItHasTheWholePlaceCleared) {
  const adventuring r;
  r.arm();
  r.open_the_panel();
  stay_at(r, text_paragraph, clear_cells);
  stay_at(r, roster_paragraph, draw_roster);
  r.step_at(roster_paragraph, draw_roster);
  ASSERT_EQ(r.regs()[cpu::sreg::cs], live(text_paragraph));
  ASSERT_EQ(r.regs().ip, clear_cells);
  EXPECT_FALSE(r.kept().panel_on_screen());
  r.put(live(text_paragraph), clear_cells, far_return);
  r.box->step();
  r.box->step();
  ASSERT_EQ(r.regs()[cpu::sreg::cs], live(roster_paragraph));
  r.wait_at_the_bar(1);
  EXPECT_TRUE(r.kept().panel_on_screen());
}

TEST(DarkQueenAutomap, ARowOfThePartyListDrawnOverItBringsTheOthers) {
  constexpr std::uint16_t draw_row = 0x0065;
  const adventuring r;
  r.arm();
  r.open_the_panel();
  expect_the_roster_back(r, [&r] { r.step_at(roster_paragraph, draw_row); });
  EXPECT_TRUE(r.kept().panel_open());
}

TEST(DarkQueenAutomap, NothingIsDrawnOnAScreenOfAnotherKind) {
  const adventuring r;
  r.arm();
  r.put(data_segment, data_video_kind, 0x0E);
  r.open_the_panel();
  EXPECT_TRUE(r.kept().panel_open());
  EXPECT_FALSE(r.kept().panel_on_screen());
}

/// A square's four pixels along its north side, from the left one on.
[[nodiscard]] std::array<std::uint8_t, 4> north_side(const adventuring& r,
                                                     unsigned column,
                                                     unsigned row) {
  std::array<std::uint8_t, 4> out{};
  for (unsigned i = 0; i < out.size(); ++i) {
    out[i] =
        r.pixel(adventuring::left_of(column) + i, adventuring::top_of(row));
  }
  return out;
}

TEST(DarkQueenAutomap, AWallADoorAnOpeningAndAWindowAreWhatTheirPicturesShow) {
  // Squares beside each other, seen from the middle one a step at a time.
  const adventuring r(19, 6, north);
  r.arm();
  r.wall(19, 6, north, 1);         // cobbles
  r.wall(20, 6, north, 4, true);   // a door in them
  r.wall(21, 6, north, 7, false);  // the brick set's arch
  r.wall(22, 6, north, 13, true);  // trees far enough apart
  r.open_the_panel();
  for (std::uint8_t x = 20; x <= 23; ++x) {
    r.stand(x, 6, north);
    r.wait_at_the_bar();
  }
  // The party is on 23 now, in the window's middle: 19 is four to the left.
  constexpr std::uint8_t grey = 7;
  constexpr std::uint8_t yellow = 14;
  constexpr std::uint8_t green = 2;
  constexpr std::uint8_t ground = 8;
  using side = std::array<std::uint8_t, 4>;
  EXPECT_EQ(north_side(r, 4, 6), (side{grey, grey, grey, grey}));
  EXPECT_EQ(north_side(r, 5, 6), (side{grey, yellow, yellow, yellow}));
  EXPECT_EQ(north_side(r, 6, 6), (side{grey, ground, ground, ground}));
  EXPECT_EQ(north_side(r, 7, 6), (side{green, ground, ground, ground}));
}

TEST(DarkQueenAutomap, AWallThatLetsThePartyThroughIsOneTillItHas) {
  const adventuring r(20, 6, north);
  r.arm();
  r.wall(20, 6, north, 1, true);
  r.open_the_panel();
  const unsigned y = adventuring::top_of(6);
  EXPECT_EQ(r.pixel(adventuring::left_of(8) + 1, y), 7U);
  r.stand(20, 5, north);
  r.wait_at_the_bar();
  // The map is as tall as the window, so the square has not moved in it.
  EXPECT_EQ(r.pixel(adventuring::left_of(8) + 1, y), 14U);
}

TEST(DarkQueenAutomap, TheWindowStopsAtTheMapsEdge) {
  const adventuring r(1, 1, south);
  r.arm();
  r.open_the_panel();
  EXPECT_EQ(r.pixel(adventuring::left_of(1) + 3, adventuring::top_of(1) + 1),
            15U);
}

TEST(AutomapPages, ALargerMapIsKeptAPageAtATimeAndComesBackFromItsSidecar) {
  const auto kept = std::make_unique<automap_state>();
  kept->reveal(kept->record_for_paged(1, 0, 38, 3, 3), 3, 3);
  kept->reveal(kept->record_for_paged(1, 0, 38, 35, 18), 35, 18);
  kept->cross_numbered(kept->record_for_paged(1, 0, 38, 15, 3), 15, 3,
                       kept->record_for_paged(1, 0, 38, 16, 3), east);
  EXPECT_EQ(kept->records_used(), 3U);
  std::vector<std::uint8_t> file(kept->sidecar_bytes());
  ASSERT_EQ(kept->write_sidecar(file), file.size());
  EXPECT_EQ(file[3], automap_sidecar_numbered_version);

  const auto back = std::make_unique<automap_state>();
  ASSERT_TRUE(back->read_sidecar(file));
  const automap_record* far = back->find_paged(1, 0, 38, 35, 18);
  ASSERT_NE(far, nullptr);
  EXPECT_TRUE(automap_state::seen(*far, 35, 18));
  EXPECT_FALSE(automap_state::seen(*far, 3, 3));
  const automap_record* left = back->find_paged(1, 0, 38, 15, 3);
  const automap_record* right = back->find_paged(1, 0, 38, 16, 3);
  ASSERT_NE(left, nullptr);
  ASSERT_NE(right, nullptr);
  EXPECT_TRUE(automap_state::numbered_crossed(*left, 15, 3, east));
  EXPECT_TRUE(automap_state::numbered_crossed(*right, 16, 3, 6));
}

}  // namespace
}  // namespace amberfolio::machine
