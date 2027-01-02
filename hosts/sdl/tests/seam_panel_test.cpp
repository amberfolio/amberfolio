// SPDX-License-Identifier: AGPL-3.0-only
//
// The toggle panel's columns (#383).
//
// The claim under test is the issue's own: **five facts on every row**,
// and `fired` among them as a number rather than a tick. A seam that
// armed and fired nothing reads exactly like one that worked (#131,
// #163), and a panel that dropped the count — or lined it up somewhere
// different on every run — would be the surface that hides the failure
// it exists to show.
//
// Beside that, the two things a reader cannot check by eye: that a value
// too long for its column stops at the column and does not walk into the
// one beside it, and that a click lands on the row it looks like it
// landed on. And which seams are rows at all (#556): the loaded
// program's, and not another game's.

#include "seam_panel.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"
#include "key_card_view.h"

namespace amberfolio::sdl {
namespace {

/// A status row with nothing wrong with it, for a test to spoil one
/// field of.
[[nodiscard]] machine::seam_status a_status() {
  return machine::seam_status{.id = "automap",
                              .about = "a panel of where the party has been",
                              .state = machine::seam_state::on,
                              .reason = machine::seam_reason::none,
                              .armed = true,
                              .fired = 12,
                              .addressed = true};
}

/// An engine that has been told it is running `program`, as a load
/// tells it.
void load(machine::seam_engine& engine, const machine::edition& program) {
  sha256_digest digest{};
  ASSERT_TRUE(machine::parse_digest(program.fingerprint, digest));
  engine.loaded(digest, machine::image_load_segment);
}

[[nodiscard]] bool lists(const std::vector<panel_row>& rows,
                         std::string_view id) {
  return std::ranges::any_of(
      rows, [&](const panel_row& row) { return row.id == id; });
}

/// Which line of `panel_lines()` seam `index` is on.
[[nodiscard]] std::string row_line(const std::vector<std::string>& lines,
                                   std::size_t index) {
  // By value: every caller below hands this a temporary vector, and a
  // reference into one is a reference into a string that is already gone.
  return lines.at(panel_first_row + index);
}

TEST(SeamPanel, PutsTheFiveFactsOnOneRow) {
  const panel_row row = panel_row_of(a_status(), machine::document_kind::none);
  EXPECT_EQ(row.id, "automap");
  EXPECT_EQ(row.state, "on armed");
  EXPECT_EQ(row.fired, 12U);
  EXPECT_EQ(row.reason, "-");
  EXPECT_EQ(row.gate, "-");

  const std::string line = row_line(panel_lines({row}, 0), 0);
  EXPECT_NE(line.find("automap"), std::string::npos);
  EXPECT_NE(line.find("on armed"), std::string::npos);
  // The number, and not a tick: this is the whole of #131's lesson on a
  // row a person looks at.
  EXPECT_NE(line.find("12"), std::string::npos);
}

TEST(SeamPanel, SaysZeroForAnArmedSeamThatFiredNothing) {
  machine::seam_status status = a_status();
  status.fired = 0;
  const std::vector<std::string> lines =
      panel_lines({panel_row_of(status, machine::document_kind::none)}, 0);
  EXPECT_NE(row_line(lines, 0).find('0'), std::string::npos);
  // And the sentence core works out about that pair (#163) is under the
  // table rather than being re-derived here.
  EXPECT_NE(lines.back().find("reached"), std::string::npos);
}

TEST(SeamPanel, KeepsCoresWordForARefusal) {
  machine::seam_status status = a_status();
  status.state = machine::seam_state::on;
  status.armed = false;
  status.reason = machine::seam_reason::document_not_presented;
  const panel_row row = panel_row_of(status, machine::document_kind::journal);
  EXPECT_EQ(row.state, "on inert");
  // Core's word, never this host's paraphrase: the part a player can act
  // on is the reason and the document it names.
  EXPECT_EQ(row.reason, "document_not_presented");
  EXPECT_EQ(row.gate, "journal");
  const std::string line = row_line(panel_lines({row}, 0), 0);
  EXPECT_NE(line.find("document_not_presented"), std::string::npos);
  EXPECT_NE(line.find("journal"), std::string::npos);
}

TEST(SeamPanel, MarksAnUnavailableSeamAsOneNobodyCanTick) {
  machine::seam_status status = a_status();
  status.state = machine::seam_state::unavailable;
  status.reason = machine::seam_reason::wrong_binary;
  status.armed = false;
  const panel_row row = panel_row_of(status, machine::document_kind::none);
  EXPECT_FALSE(row.available);
  EXPECT_FALSE(row.on);
  const std::string line = row_line(panel_lines({row}, 0), 0);
  EXPECT_EQ(line.find("[ ]"), std::string::npos);
  EXPECT_EQ(line.find("[x]"), std::string::npos);
  EXPECT_NE(line.find("wrong_binary"), std::string::npos);
}

TEST(SeamPanel, TicksTheBoxOfASeamThatIsOnAndNotOfOneThatIsOff) {
  machine::seam_status on = a_status();
  machine::seam_status off = a_status();
  off.state = machine::seam_state::off;
  off.armed = false;
  const std::vector<std::string> lines =
      panel_lines({panel_row_of(on, machine::document_kind::none),
                   panel_row_of(off, machine::document_kind::none)},
                  0);
  EXPECT_TRUE(row_line(lines, 0).starts_with("[x] "));
  EXPECT_TRUE(row_line(lines, 1).starts_with("[ ] "));
}

TEST(SeamPanel, KeepsEveryValueInsideItsOwnColumn) {
  // The longest id, state, reason and gate core can produce, all on one
  // row: the columns are sized for exactly this, and a value that walked
  // into the column beside it would put a reason where a state goes.
  machine::seam_status status = a_status();
  status.id = "cheat-invulnerable";
  status.state = machine::seam_state::unavailable;
  status.reason = machine::seam_reason::document_not_presented;
  status.armed = false;
  const std::string line = row_line(
      panel_lines({panel_row_of(status, machine::document_kind::code_wheel)},
                  0),
      0);
  EXPECT_NE(line.find("cheat-invulnerable"), std::string::npos);
  EXPECT_NE(line.find("unavailable"), std::string::npos);
  EXPECT_NE(line.find("document_not_presented"), std::string::npos);
  EXPECT_NE(line.find("code wheel"), std::string::npos);
  // A space between every pair of them, which is what "inside its own
  // column" means when the columns are fixed.
  EXPECT_EQ(line.find("cheat-invulnerableunavailable"), std::string::npos);
  EXPECT_EQ(line.find("unavailabledocument"), std::string::npos);
}

TEST(SeamPanel, LinesTheFiredColumnUpUnderItsHeading) {
  machine::seam_status few = a_status();
  few.fired = 3;
  machine::seam_status many = a_status();
  many.fired = 40125;
  const std::vector<std::string> lines =
      panel_lines({panel_row_of(few, machine::document_kind::none),
                   panel_row_of(many, machine::document_kind::none)},
                  0);
  // Right-aligned, so the last digit of every count is in one place and
  // a zero among five-figure numbers is still where a reader looks.
  const std::size_t heading = lines.at(1).find("fired");
  ASSERT_NE(heading, std::string::npos);
  const std::size_t last = heading + 4;
  EXPECT_EQ(row_line(lines, 0).at(last), '3');
  EXPECT_EQ(row_line(lines, 1).at(last), '5');
}

TEST(SeamPanel, SaysWhatTheFocusedSeamIsFor) {
  machine::seam_status one = a_status();
  machine::seam_status two = a_status();
  two.id = "journal";
  two.about = "read your own journal in the game";
  const std::vector<panel_row> rows{
      panel_row_of(one, machine::document_kind::none),
      panel_row_of(two, machine::document_kind::none)};
  EXPECT_NE(panel_lines(rows, 1)
                .at(panel_first_row + 2)
                .find("read your own journal"),
            std::string::npos);
  // And a focus on no row says so rather than describing whichever row
  // an out-of-range index happened to land on.
  EXPECT_NE(panel_lines(rows, panel_no_row)
                .at(panel_first_row + 2)
                .find("no row picked"),
            std::string::npos);
}

TEST(SeamPanel, FitsInsideTheWindowItIsGiven) {
  constexpr std::array<std::pair<int, int>, 5> windows{{
      {960, 600},
      {1272, 720},
      {320, 200},
      {1920, 480},
      {600, 1200},
  }};
  const std::vector<std::string> lines =
      panel_lines({panel_row_of(a_status(), machine::document_kind::none)}, 0);
  for (const auto& [width, height] : windows) {
    SCOPED_TRACE(std::to_string(width) + "x" + std::to_string(height));
    const panel_box box = fit_panel(lines, width, height);
    EXPECT_GE(box.scale, 1.0F);
    EXPECT_LE(box.height, static_cast<float>(height));
  }
}

TEST(SeamPanel, EveryRowCanBeClickedInAWideWindowAndAFlatOne) {
  // The program with the most rows there are, with fast-forward's under
  // them, in the window either shape opens at the default scale: turning
  // `widescreen` off is done with the panel up, and it has to be there to
  // turn back on.
  machine::seam_engine pool;
  load(pool, machine::known_editions()[0]);
  std::vector<panel_row> rows = panel_rows(pool);
  rows.push_back(fast_forward_row(host::fast_forward{}));
  const std::vector<std::string> lines = panel_lines(rows, 0);
  constexpr std::array<std::pair<int, int>, 3> windows{{
      {1272, 720},
      {960, 600},
      {848, 480},
  }};
  for (const auto& [width, height] : windows) {
    SCOPED_TRACE(std::to_string(width) + "x" + std::to_string(height));
    const panel_box box = fit_panel(lines, width, height);
    EXPECT_GE(box.left, 0.0F);
    EXPECT_GE(box.top, 0.0F);
    EXPECT_LE(box.left + box.width, static_cast<float>(width));
    EXPECT_LE(box.top + box.height, static_cast<float>(height));
    for (std::size_t i = 0; i < rows.size(); ++i) {
      const float middle =
          box.top +
          (box.scale * 8.0F * (static_cast<float>(i + panel_first_row) + 0.5F));
      EXPECT_EQ(row_under(box, rows.size(), box.left + 1.0F, middle), i);
    }
  }
}

TEST(SeamPanel, ShowsNoCountForASeamThatIsAboutThePicture) {
  machine::seam_status status = a_status();
  status.id = "widescreen";
  status.view = true;
  status.fired = 0;
  status.addressed = false;
  const panel_row row = panel_row_of(status, machine::document_kind::none);
  EXPECT_EQ(row.state, "on") << "it has no point to be armed or inert at";
  EXPECT_NE(row.reading.find("how the picture is shown"), std::string::npos);
  const std::string line = row_line(panel_lines({row}, 0), 0);
  EXPECT_EQ(line.find('0'), std::string::npos)
      << "a zero under `fired` is a seam that failed";
}

TEST(SeamPanel, FindsTheRowAPointerLandedOn) {
  std::vector<panel_row> rows;
  for (int i = 0; i < 6; ++i) {
    machine::seam_status status = a_status();
    status.id = "seam";
    rows.push_back(panel_row_of(status, machine::document_kind::none));
  }
  const std::vector<std::string> lines = panel_lines(rows, 0);
  const panel_box box = fit_panel(lines, 1920, 1200);
  const float line_height = box.scale * 8.0F;
  for (std::size_t i = 0; i < rows.size(); ++i) {
    const float middle =
        box.top +
        (line_height * (static_cast<float>(i + panel_first_row) + 0.5F));
    EXPECT_EQ(row_under(box, rows.size(), box.left + 1.0F, middle), i);
  }
  // The title, the column header and the description under the table are
  // not rows, and neither is anywhere outside the panel.
  EXPECT_EQ(row_under(box, rows.size(), box.left + 1.0F, box.top + 1.0F),
            panel_no_row);
  EXPECT_EQ(
      row_under(box, rows.size(), box.left + 1.0F, box.top + box.height - 1.0F),
      panel_no_row);
  EXPECT_EQ(row_under(box, rows.size(), box.left - 4.0F, box.top + line_height),
            panel_no_row);
}

TEST(SeamPanel, PutsTheDocumentNoticeUnderTheTableWithItsHashWhole) {
  // The document control's outcome (#384). An unrecognised document's
  // SHA-256 is the one thing that player can act on, and this line is
  // wider than the panel — so it wraps rather than being cut, and the
  // hash lands on one line of its own with all sixty-four characters on
  // it.
  const std::string hash(64, 'a');
  const std::vector<panel_row> rows{
      panel_row_of(a_status(), machine::document_kind::none)};
  const std::vector<std::string> lines = panel_lines(
      rows, 0,
      {"document unrecognized sha256=" + hash + " - no gate is satisfied by it",
       "nobody here has fingerprinted this one"});

  bool whole = false;
  for (const std::string& line : lines) {
    if (line.find(hash) != std::string::npos) {
      whole = true;
    }
  }
  EXPECT_TRUE(whole) << "the digest did not survive the panel's width";
  // Under the table, so the rows are where `row_under()` says they are.
  EXPECT_NE(row_line(lines, 0).find("automap"), std::string::npos);
  EXPECT_EQ(row_under(fit_panel(lines, 1920, 1200), rows.size(), 0.0F, 0.0F),
            panel_no_row);
}

/// The setting `message-pause` takes, as a fact table would spell it.
constexpr machine::seam_setting a_pause{.name = "pause",
                                        .unit = "ms",
                                        .minimum = 0,
                                        .maximum = 10000,
                                        .step = 250,
                                        .initial = 1500};

TEST(SeamPanel, SaysANumberWithItsNameAndUnit) {
  EXPECT_EQ(setting_text(a_pause, 1500), "pause 1500 ms");
  EXPECT_EQ(setting_text(machine::seam_setting{}, 7), "")
      << "a seam that takes no number shows none";

  panel_row row = panel_row_of(a_status(), machine::document_kind::none);
  row.setting = setting_text(a_pause, 10000);
  const std::vector<std::string> lines = panel_lines({row}, 0);
  // The widest value, whole and between its two arrows, under its
  // heading.
  const std::size_t cell = row_line(lines, 0).find("<pause 10000 ms>");
  ASSERT_NE(cell, std::string::npos);
  EXPECT_EQ(lines.at(1).find("setting"), cell + 1);
  // And a row without one has nothing there.
  const std::string plain = row_line(
      panel_lines({panel_row_of(a_status(), machine::document_kind::none)}, 0),
      0);
  EXPECT_EQ(plain.find('<'), std::string::npos);
}

TEST(SeamPanel, StepsANumberAndStopsAtItsBounds) {
  EXPECT_EQ(stepped_setting(a_pause, 1500, 1), 1750U);
  EXPECT_EQ(stepped_setting(a_pause, 1500, -1), 1250U);
  EXPECT_EQ(stepped_setting(a_pause, 1500, 0), 1500U);
  // Never past a bound: the panel offers the engine nothing it refuses.
  EXPECT_EQ(stepped_setting(a_pause, 10000, 1), 10000U);
  EXPECT_EQ(stepped_setting(a_pause, 9900, 1), 10000U);
  EXPECT_EQ(stepped_setting(a_pause, 0, -1), 0U);
  EXPECT_EQ(stepped_setting(a_pause, 100, -1), 0U);
}

TEST(SeamPanel, ClicksOnEitherHalfOfTheNumberMoveItThatWay) {
  panel_row row = panel_row_of(a_status(), machine::document_kind::none);
  row.setting = setting_text(a_pause, 1500);
  const std::vector<std::string> lines = panel_lines({row}, 0);
  const panel_box box = fit_panel(lines, 1920, 1200);
  const float cell = box.scale * 8.0F;
  const std::size_t at = row_line(lines, 0).find('<');
  ASSERT_NE(at, std::string::npos);
  const auto column = [&](std::size_t c) {
    return box.left + (cell * (static_cast<float>(c) + 0.5F));
  };
  EXPECT_EQ(setting_direction_under(box, column(at)), -1);
  EXPECT_EQ(setting_direction_under(box, column(at + 15)), 1);
  // Anywhere else on the row is the toggle it always was.
  EXPECT_EQ(setting_direction_under(box, column(4)), 0);
  EXPECT_EQ(setting_direction_under(box, box.left - 4.0F), 0);
}

TEST(SeamPanel, IsAsWideAsTheKeyCard) {
  // One rectangle for the panel and the card it steps to, so neither
  // jumps when the right button turns one into the other.
  for (const std::string& line : panel_lines(
           {panel_row_of(a_status(), machine::document_kind::none)}, 0)) {
    EXPECT_EQ(line.size(), card_columns) << line;
  }
}

TEST(SeamPanel, DoesNotListASeamThatIsAnotherProgramsOnly) {
  machine::seam_status other = a_status();
  other.state = machine::seam_state::unavailable;
  other.reason = machine::seam_reason::wrong_binary;
  other.armed = false;
  // The loaded program is one this build knows, and the seam is not its.
  EXPECT_FALSE(panel_lists(other, true));
  // A program this build does not recognize has no seam at all: every
  // row is listed and says why, where an empty panel would say nothing.
  EXPECT_TRUE(panel_lists(other, false));
}

TEST(SeamPanel, ListsASeamThatIsUnavailableOrInertForAnotherReason) {
  machine::seam_status waiting = a_status();
  waiting.armed = false;
  for (const machine::seam_reason reason :
       {machine::seam_reason::none, machine::seam_reason::module_not_resident,
        machine::seam_reason::document_not_presented,
        machine::seam_reason::schema_mismatch,
        machine::seam_reason::no_program}) {
    waiting.reason = reason;
    EXPECT_TRUE(panel_lists(waiting, true))
        << machine::seam_reason_name(reason);
    EXPECT_TRUE(panel_lists(waiting, false))
        << machine::seam_reason_name(reason);
  }
}

TEST(SeamPanel, WithNoProgramLoadedListsEverySeam) {
  const machine::seam_engine engine;
  const std::vector<panel_row> rows = panel_rows(engine);
  ASSERT_EQ(rows.size(), engine.count());
  for (const panel_row& row : rows) {
    EXPECT_EQ(row.reason, "no_program") << row.id;
  }
}

TEST(SeamPanel, ListsOnlyTheLoadedProgramsSeams) {
  const auto programs = machine::known_editions();
  ASSERT_GE(programs.size(), 2U);

  // The baseline has every seam this build lists.
  machine::seam_engine pool;
  load(pool, programs[0]);
  const std::vector<panel_row> pool_rows = panel_rows(pool);
  EXPECT_EQ(pool_rows.size(), pool.count());
  EXPECT_TRUE(lists(pool_rows, "encamp-fix"));
  EXPECT_TRUE(lists(pool_rows, "explored"));

  // Curse of the Azure Bonds has some of them, and its panel is those:
  // no row reads `wrong_binary`, and every row can be ticked.
  machine::seam_engine curse;
  load(curse, programs[1]);
  const std::vector<panel_row> curse_rows = panel_rows(curse);
  EXPECT_LT(curse_rows.size(), curse.count());
  EXPECT_FALSE(curse_rows.empty());
  for (const panel_row& row : curse_rows) {
    EXPECT_TRUE(row.available) << row.id;
    EXPECT_NE(row.reason, "wrong_binary") << row.id;
  }
  EXPECT_TRUE(lists(curse_rows, "modern-controls"));
  EXPECT_TRUE(lists(curse_rows, "automap"));
  EXPECT_TRUE(lists(curse_rows, "journal"));
  EXPECT_TRUE(lists(curse_rows, "fanfare"));
  EXPECT_TRUE(lists(curse_rows, "story-mode"));
  for (const std::string_view absent :
       {"encamp-fix", "explored", "quick-steps"}) {
    EXPECT_FALSE(lists(curse_rows, absent)) << absent;
    EXPECT_EQ(curse.status(absent).reason, machine::seam_reason::wrong_binary)
        << absent;
  }
  // And nothing else is left off: a row is missing only for that reason.
  std::size_t another_programs = 0;
  for (std::size_t i = 0; i < curse.count(); ++i) {
    if (curse.status(i).reason == machine::seam_reason::wrong_binary) {
      ++another_programs;
    }
  }
  EXPECT_EQ(curse_rows.size() + another_programs, curse.count());
}

TEST(SeamPanel, AProgramWithAFewSeamsListsThoseAndNoOther) {
  // Secret of the Silver Blades has the facts of the seams ported to it
  // so far (#608, #609), so those are its panel and every other row is
  // another program's.
  const auto programs = machine::known_editions();
  ASSERT_GE(programs.size(), 3U);
  machine::seam_engine secret;
  load(secret, programs[2]);
  ASSERT_NE(secret.known_edition(), nullptr);
  const std::vector<panel_row> rows = panel_rows(secret);
  for (const std::string_view ported :
       {"cheat-invulnerable", "cheat-kill-all", "cheat-wound-party",
        "font-sans", "font-chisel", "message-pause", "story-mode",
        "modern-controls", "journal", "automap"}) {
    EXPECT_TRUE(lists(rows, ported)) << ported;
  }
  for (const std::string_view absent : {"encamp-fix", "explored"}) {
    EXPECT_FALSE(lists(rows, absent)) << absent;
  }
  std::size_t another_programs = 0;
  for (std::size_t i = 0; i < secret.count(); ++i) {
    if (secret.status(i).reason == machine::seam_reason::wrong_binary) {
      ++another_programs;
    }
  }
  EXPECT_EQ(rows.size() + another_programs, secret.count());
}

TEST(SeamPanel, DrawsItsTitleAndHeaderOverNoRows) {
  EXPECT_FALSE(panel_lines({}, 0, {}).empty());
}

TEST(SeamPanel, ListsEverySeamForAProgramItDoesNotRecognize) {
  machine::seam_engine engine;
  engine.loaded(sha256_digest{}, machine::image_load_segment);
  ASSERT_EQ(engine.known_edition(), nullptr);
  const std::vector<panel_row> rows = panel_rows(engine);
  ASSERT_EQ(rows.size(), engine.count());
  for (const panel_row& row : rows) {
    EXPECT_FALSE(row.available) << row.id;
    EXPECT_EQ(row.reason, "wrong_binary") << row.id;
  }
}

TEST(SeamPanel, FastForwardIsARowLikeAnyOther) {
  host::fast_forward ahead;
  const panel_row off = fast_forward_row(ahead);
  EXPECT_FALSE(off.on);
  EXPECT_TRUE(off.available);
  EXPECT_EQ(off.state, "off");
  EXPECT_EQ(off.setting, "speed 4 x");

  ahead.set_on(true);
  ahead.set_factor(6);
  EXPECT_TRUE(ahead.key(true, false));
  const panel_row on = fast_forward_row(ahead);
  EXPECT_TRUE(on.on);
  EXPECT_EQ(on.fired, 1U) << "how many times it was started";
  const std::vector<std::string> lines = panel_lines({on}, 0);
  EXPECT_NE(lines[panel_first_row].find("[x] fast-forward"), std::string::npos);
  EXPECT_NE(lines[panel_first_row].find("<speed 6 x>"), std::string::npos);
}

TEST(SeamPanel, AddsNoLinesWhenThereIsNoNotice) {
  const std::vector<panel_row> rows{
      panel_row_of(a_status(), machine::document_kind::none)};
  EXPECT_EQ(panel_lines(rows, 0).size(), panel_lines(rows, 0, {}).size());
}

}  // namespace
}  // namespace amberfolio::sdl
