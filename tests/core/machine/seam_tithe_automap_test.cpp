// SPDX-License-Identifier: AGPL-3.0-only
//
// The automap panel on The Candle Tithe (seam_tithe_automap.cpp): when it is
// up and who has the roster's cells, and that the map says nothing the party
// has not seen.

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "gtest/gtest.h"
#include "seam_tithe_rig.h"

namespace amberfolio::machine {
namespace {

using namespace tithe_rig;  // NOLINT(google-build-using-namespace)

constexpr std::uint8_t black = 0;
constexpr std::uint8_t grey = 7;
constexpr std::uint8_t ground = 8;
constexpr std::uint8_t yellow = 14;

constexpr unsigned panel_left = 136;
constexpr unsigned panel_top = 8;
constexpr unsigned panel_width = 176;
constexpr unsigned panel_height = 112;
constexpr unsigned square = 7;

struct walking : rig {
  walking() : rig("automap") { arm(); }

  void open_the_panel() const {
    wait();
    type(key_tab);
    wait(2);
  }
  /// A step as the program takes one: no command line while it lasts.
  void walk_to(std::uint8_t x, std::uint8_t y, std::uint8_t facing) const {
    now(exploring, no_bar);
    wait();
    stand(x, y, facing);
    now(exploring, partys_bar);
    wait();
  }
  [[nodiscard]] const automap_state& kept() const { return box->automap(); }
  [[nodiscard]] bool seen(unsigned x, unsigned y) const {
    const automap_record* page = kept().find_paged(1, 0, 1, x, y);
    return page != nullptr && automap_state::seen(*page, x, y);
  }

  /// A pixel of a square of the panel, as it is on the screen.
  [[nodiscard]] std::uint8_t of(unsigned x, unsigned y, unsigned dx,
                                unsigned dy) const {
    return pixel(panel_left + (x * square) + dx, panel_top + (y * square) + dy);
  }
  /// A square's north side: its outer row, and the row inside it.
  [[nodiscard]] std::array<std::uint8_t, square> row_of(unsigned x, unsigned y,
                                                        unsigned dy) const {
    std::array<std::uint8_t, square> out{};
    for (unsigned dx = 0; dx < square; ++dx) {
      out[dx] = of(x, y, dx, dy);
    }
    return out;
  }
  [[nodiscard]] std::vector<std::uint8_t> panel() const {
    std::vector<std::uint8_t> out;
    out.reserve(std::size_t{panel_width} * panel_height);
    for (unsigned y = 0; y < panel_height; ++y) {
      for (unsigned x = 0; x < panel_width; ++x) {
        out.push_back(pixel(panel_left + x, panel_top + y));
      }
    }
    return out;
  }
};

using side_row = std::array<std::uint8_t, square>;

// --- When it is up ----------------------------------------------------------

TEST(TitheAutomap, TabAtThePartysBarPutsItUpAndTakesItDown) {
  const walking r;
  r.wait();
  EXPECT_EQ(r.covered(), 0U);
  r.type(key_tab);
  r.wait();
  EXPECT_EQ(r.key(), 0U) << "the key is the panel's";
  r.wait();
  EXPECT_EQ(r.covered(), panel_over_roster);
  EXPECT_EQ(r.of(8, 7, 3, 3), ground);
  EXPECT_EQ(r.calls_of(draw_roster), 0U);

  r.type(key_tab);
  r.wait(2);
  EXPECT_EQ(r.covered(), 0U);
  EXPECT_EQ(r.calls_of(draw_roster), 1U);
  r.wait(2);
  EXPECT_EQ(r.calls_of(draw_roster), 1U);
}

TEST(TitheAutomap, TabAnywhereElseIsTheProgramsOwn) {
  const walking r;
  constexpr std::array<std::array<std::uint8_t, 2>, 4> elsewhere{
      {{exploring, choice_bar},
       {exploring, no_bar},
       {meeting, choice_bar},
       {title, no_bar}}};
  for (const auto& [mode, bar] : elsewhere) {
    r.now(mode, bar);
    r.no_keys();
    r.type(key_tab);
    r.wait(2);
    EXPECT_EQ(r.key(), key_tab) << int{mode} << ' ' << int{bar};
    EXPECT_FALSE(r.kept().panel_open());
  }
}

TEST(TitheAutomap, OtherKeysAreTheProgramsOwnWithThePanelUp) {
  const walking r;
  r.open_the_panel();
  r.type(key_down);
  r.wait(2);
  EXPECT_EQ(r.key(), key_down);
}

TEST(TitheAutomap, StaysUpUnderAStepAQuestionAndAMeeting) {
  const walking r;
  r.open_the_panel();
  const std::vector<std::uint8_t> before = r.panel();
  for (const std::uint8_t bar : {no_bar, choice_bar}) {
    r.now(exploring, bar);
    r.wait(2);
    EXPECT_EQ(r.covered(), panel_over_roster);
    EXPECT_EQ(r.panel(), before);
  }
  r.now(meeting, choice_bar);
  r.wait(2);
  EXPECT_EQ(r.covered(), panel_over_roster);
  EXPECT_EQ(r.panel(), before);
  EXPECT_EQ(r.calls_of(draw_roster), 0U);
}

TEST(TitheAutomap, ComesDownForAScreenThatHasNoRosterAndBackAfterIt) {
  const walking r;
  r.open_the_panel();
  r.now(fighting, no_bar);
  // The fight's screen is over the panel already: its cells are not the
  // roster's to be drawn in.
  r.put_pixel(panel_left + 5, panel_top + 5, 3);
  r.wait();
  EXPECT_EQ(r.covered(), 0U);
  EXPECT_EQ(r.calls_of(draw_roster), 0U);
  EXPECT_TRUE(r.kept().panel_open());

  r.now(exploring, partys_bar);
  r.wait();
  EXPECT_EQ(r.covered(), panel_over_roster);
}

TEST(TitheAutomap, GivesTheRosterBackWhenNothingWentOverIt) {
  const walking r;
  r.open_the_panel();
  r.now(sheet, no_bar);
  r.wait();
  EXPECT_EQ(r.covered(), 0U);
  EXPECT_EQ(r.calls_of(draw_roster), 1U);
}

TEST(TitheAutomap, APictureOfTheScreenOverItIsFollowedByThePanel) {
  const walking r;
  r.open_the_panel();
  const std::vector<std::uint8_t> before = r.panel();
  for (unsigned x = 0; x < panel_width; ++x) {
    r.put_pixel(panel_left + x, panel_top + 40, 5);
  }
  r.now(meeting, no_bar);
  r.step_at(draw_roster);
  EXPECT_EQ(r.panel(), before);
  EXPECT_EQ(r.covered(), panel_over_roster);
}

TEST(TitheAutomap, TheScreenDrawnAgainHasItDrawnAgain) {
  const walking r;
  r.open_the_panel();
  const std::vector<std::uint8_t> before = r.panel();
  r.step_at(redraw_screen);
  r.put_pixel(panel_left + 60, panel_top + 60, 5);
  r.wait();
  EXPECT_EQ(r.panel(), before);
}

TEST(TitheAutomap, APageOverTheScreenIsLeftAlone) {
  const walking r;
  r.open_the_panel();
  r.put(block_segment, at_covered, page_over_all | panel_over_roster);
  r.put_pixel(panel_left + 60, panel_top + 60, 5);
  r.stand(9, 8, east);
  r.type(key_tab);
  r.wait(2);
  EXPECT_EQ(r.pixel(panel_left + 60, panel_top + 60), 5U);
  EXPECT_EQ(r.key(), key_tab);
}

TEST(TitheAutomap, SwitchedOffItGivesTheRosterBackFirst) {
  const walking r;
  r.open_the_panel();
  ASSERT_EQ(r.box->seams().disable(r.id), seam_reason::none);
  EXPECT_TRUE(r.box->seams().armed(r.id));
  r.wait();
  EXPECT_EQ(r.covered(), 0U);
  EXPECT_EQ(r.calls_of(draw_roster), 1U);
  EXPECT_FALSE(r.box->seams().armed(r.id));
}

TEST(TitheAutomap, ABlockOfAnotherVersionIsNotTouched) {
  const walking r;
  r.put_word(block_segment, at_version, 2);
  r.type(key_tab);
  r.wait(3);
  EXPECT_EQ(r.key(), key_tab);
  EXPECT_EQ(r.covered(), 0U);
  EXPECT_EQ(r.kept().records_used(), 0U);
}

// --- What it remembers ------------------------------------------------------

TEST(TitheAutomap, RemembersWhatThePartySeesWithThePanelClosed) {
  const walking r;
  r.wait();
  for (const unsigned y : {8U, 7U, 6U}) {
    EXPECT_TRUE(r.seen(7, y)) << y;
    EXPECT_TRUE(r.seen(8, y)) << y;
    EXPECT_TRUE(r.seen(9, y)) << y;
  }
  EXPECT_FALSE(r.seen(8, 9)) << "behind it";
  EXPECT_FALSE(r.seen(6, 8));
}

TEST(TitheAutomap, AKeyThatWaitsAlreadyLosesNoSquare) {
  // The command line ends at its first turn when a key is there, so there
  // is one look at each square and no more.
  const walking r;
  for (std::uint8_t y = 8; y > 2; --y) {
    r.stand(8, y, north);
    r.step_at(wait_turn);
  }
  EXPECT_TRUE(r.seen(7, 5));
  EXPECT_TRUE(r.seen(8, 3));
}

TEST(TitheAutomap, NothingIsSeenWhereNobodyCanStand) {
  const walking r;
  r.place(8, 7, 0);
  r.wait();
  EXPECT_FALSE(r.seen(8, 7));
  EXPECT_FALSE(r.seen(8, 6));
}

TEST(TitheAutomap, AnotherGameBeginsWithNothingSeen) {
  const walking r;
  r.wait();
  ASSERT_NE(r.kept().records_used(), 0U);
  r.now(title, no_bar);
  r.wait();
  EXPECT_EQ(r.kept().records_used(), 0U);
  r.now(exploring, partys_bar);
  r.wait();
  EXPECT_TRUE(r.seen(8, 8)) << "the same square, seen again";
}

TEST(TitheAutomap, AMapOfAnotherSizeIsNotRead) {
  const walking r;
  r.put(map_segment, 0, 17);
  r.open_the_panel();
  EXPECT_EQ(r.covered(), 0U);
  EXPECT_EQ(r.kept().records_used(), 0U);
}

// --- What it draws ----------------------------------------------------------

TEST(TitheAutomap, ASquareNobodyHasSeenIsBlankAndAWallRoundItSaysNoMore) {
  const walking r;
  r.between(8, 8, north, wall);
  r.open_the_panel();
  EXPECT_EQ(r.row_of(8, 8, 0),
            (side_row{grey, grey, grey, grey, grey, grey, grey}));
  for (unsigned dy = 0; dy < square; ++dy) {
    EXPECT_EQ(r.row_of(8, 7, dy), side_row{}) << dy;
  }
}

TEST(TitheAutomap, EverySortOfSideHasItsOwnLook) {
  const walking r;
  r.between(7, 8, north, wall);
  r.between(8, 8, north, door | passes);
  r.between(9, 8, north, opening | passes);
  r.open_the_panel();
  EXPECT_EQ(r.row_of(7, 8, 1)[3], ground);
  EXPECT_EQ(r.row_of(9, 8, 0),
            (side_row{grey, ground, ground, ground, ground, ground, grey}));
  // The leaf beside the party's mark.
  EXPECT_EQ(r.row_of(8, 8, 0),
            (side_row{grey, yellow, yellow, yellow, yellow, yellow, grey}));

  r.between(9, 8, north, opening);  // bars: seen through and no more
  r.walk_to(8, 8, east);
  EXPECT_EQ(r.row_of(9, 8, 0),
            (side_row{grey, ground, ground, grey, ground, ground, grey}));
  EXPECT_EQ(r.row_of(9, 8, 1)[3], ground);

  r.between(9, 8, north, door);  // locked
  r.walk_to(8, 8, west);
  r.walk_to(8, 8, east);
  EXPECT_EQ(r.row_of(9, 8, 1),
            (side_row{ground, yellow, yellow, yellow, yellow, yellow, ground}));
}

TEST(TitheAutomap, ASideThatOnlyOneOfTheSquaresHasIsTheirs) {
  const walking r;
  r.side(8, 7, south, wall);
  r.open_the_panel();
  EXPECT_EQ(r.row_of(8, 8, 0)[3], grey);
  EXPECT_FALSE(r.seen(8, 7)) << "and nothing is seen past it";
}

/// **The panel says nothing of a secret door**: to the pixel, it is the panel
/// of a map with a plain wall there, whatever picture the wall has.
TEST(TitheAutomap, ASecretDoorIsAPlainWallTillThePartyHasGoneThrough) {
  const walking plain;
  plain.between(8, 8, north, wall);
  plain.open_the_panel();
  const walking r;
  r.between(8, 8, north, wall | passes | 0x0D);
  r.open_the_panel();
  EXPECT_EQ(r.panel(), plain.panel());
  EXPECT_FALSE(r.seen(8, 7));

  // Turned about and beside it, still.
  plain.walk_to(7, 8, north);
  r.walk_to(7, 8, north);
  EXPECT_EQ(r.panel(), plain.panel());

  r.walk_to(8, 8, north);
  r.walk_to(8, 7, north);
  EXPECT_TRUE(r.seen(8, 7));
  EXPECT_EQ(r.row_of(8, 8, 1),
            (side_row{ground, yellow, yellow, yellow, yellow, yellow, ground}))
      << "a door from the side it was gone through";
  r.walk_to(8, 6, north);
  EXPECT_EQ(r.of(8, 7, 3, square - 2), yellow) << "and from the other";
}

TEST(TitheAutomap, APartyPutSomewhereElseHasGoneThroughNothing) {
  const walking r;
  r.between(8, 8, north, wall | passes);
  r.between(8, 6, south, wall | passes);
  r.open_the_panel();
  r.walk_to(8, 5, north);
  r.walk_to(8, 8, south);
  EXPECT_EQ(r.row_of(8, 8, 0)[3], grey);
  EXPECT_NE(r.row_of(8, 8, 1)[3], yellow);
}

TEST(TitheAutomap, ThePlacesNameIsInItsLettering) {
  const walking r;
  r.open_the_panel();
  const std::vector<std::uint8_t> before = r.panel();
  r.string_is(name_segment, 0, "SCRIPTORIUM");
  r.walk_to(8, 7, north);
  bool changed = false;
  for (unsigned y = 0; y < panel_height; ++y) {
    for (unsigned x = 16 * square; x < panel_width; ++x) {
      const std::uint8_t is = r.pixel(panel_left + x, panel_top + y);
      changed = changed || is != before[(y * panel_width) + x];
      EXPECT_TRUE(x != 16 * square || is == black)
          << "the name runs into the map at row " << y;
    }
  }
  EXPECT_TRUE(changed);
}

}  // namespace
}  // namespace amberfolio::machine
