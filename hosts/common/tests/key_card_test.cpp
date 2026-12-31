// SPDX-License-Identifier: AGPL-3.0-only
//
// The key card's table (#427).
//
// What a test can hold a table of words to is its shape, and that is what
// is here: every row says something, every seam a row names exists, every
// program a row or a context names is an edition, a program is shown its
// own rows and no other's, a context is not named twice for one program,
// each program has its note under the card, the words fit
// the grid the desktop host sets them in, and the JSON a page reads is
// the table and not a second copy that can drift. Whether a row is *true*
// is the other half, and no
// test in this repository runs the game: docs/hosts.md says which rows
// were driven and which rest on two readings of the program.

#include "amberfolio/host/key_card.h"

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/seam.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

[[nodiscard]] bool is_a_seam(std::string_view id) {
  const auto seams = machine::all_seams();
  return std::ranges::any_of(seams, [&](const machine::seam_definition& seam) {
    return seam.id == id;
  });
}

/// The word of every program the card may name, the baseline first.
[[nodiscard]] std::vector<std::string> program_words() {
  std::vector<std::string> words;
  for (const machine::edition& program : machine::known_editions()) {
    words.push_back(key_card_program(&program));
  }
  return words;
}

[[nodiscard]] bool is_a_program(std::string_view word) {
  return std::ranges::any_of(
      program_words(), [&](const std::string& known) { return known == word; });
}

[[nodiscard]] bool has_context(const std::vector<key_page>& pages,
                               std::string_view id) {
  return std::ranges::any_of(
      pages, [&](const key_page& page) { return page.context->id == id; });
}

[[nodiscard]] bool everything(std::string_view /*seam*/) { return true; }

[[nodiscard]] std::size_t occurrences(std::string_view text,
                                      std::string_view word) {
  std::size_t count = 0;
  for (std::size_t at = text.find(word); at != std::string_view::npos;
       at = text.find(word, at + word.size())) {
    ++count;
  }
  return count;
}

[[nodiscard]] std::size_t row_count() {
  std::size_t rows = 0;
  for (const key_context& context : key_card()) {
    rows += context.rows.size();
  }
  return rows;
}

TEST(KeyCard, EveryContextHasRowsAndEveryRowSaysSomething) {
  ASSERT_FALSE(key_card().empty());
  for (const key_context& context : key_card()) {
    SCOPED_TRACE(std::string(context.id));
    EXPECT_FALSE(context.title.empty());
    EXPECT_FALSE(context.rows.empty());
    for (const key_row& row : context.rows) {
      SCOPED_TRACE(std::string(row.keys));
      EXPECT_FALSE(row.keys.empty());
      EXPECT_FALSE(row.does.empty());
    }
  }
  EXPECT_FALSE(key_card_legend().empty());
}

TEST(KeyCard, EveryContextIsNamedOnceForAProgramInLowerCase) {
  // A screen two programs share is in the table once for each, so an id
  // is unique within a program and may recur across them.
  std::set<std::pair<std::string_view, std::string_view>> seen;
  for (const key_context& context : key_card()) {
    EXPECT_TRUE(seen.insert({context.id, context.program}).second)
        << context.id << " for " << context.program;
    EXPECT_FALSE(context.id.empty());
    for (const char c : context.id) {
      EXPECT_TRUE((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
          << context.id;
    }
  }
  // And no program is shown two contexts of one id: a page keys its DOM
  // on the id.
  for (const std::string& program : program_words()) {
    std::set<std::string_view> shown;
    for (const key_page& page :
         key_card_for(card_shell::desktop, program, everything)) {
      EXPECT_TRUE(shown.insert(page.context->id).second)
          << program << ": " << page.context->id;
    }
  }
}

TEST(KeyCard, NoKeyIsListedTwiceInOneContextOfOneProgram) {
  // Two programs may each have a row for one key, where they differ on
  // it; a player is shown one program's, and there a key is listed once.
  for (const std::string& program : program_words()) {
    for (const key_page& page :
         key_card_for(card_shell::desktop, program, everything)) {
      std::set<std::string_view> seen;
      for (const key_row* row : page.rows) {
        EXPECT_TRUE(seen.insert(row->keys).second)
            << program << ", " << page.context->id << ": " << row->keys;
      }
    }
  }
}

TEST(KeyCard, AProgramsWordIsItsEditions) {
  const auto programs = machine::known_editions();
  ASSERT_EQ(programs.size(), 10U);
  EXPECT_EQ(key_card_program(programs.data()), "pool");
  EXPECT_EQ(key_card_program(&programs[1]), "curse");
  EXPECT_EQ(key_card_program(&programs[2]), "blades");
  EXPECT_EQ(key_card_program(&programs[3]), "pools");
  EXPECT_EQ(key_card_program(&programs[4]), "champions");
  EXPECT_EQ(key_card_program(&programs[5]), "knights");
  EXPECT_EQ(key_card_program(&programs[6]), "queen");
  EXPECT_EQ(key_card_program(&programs[7]), "gateway");
  EXPECT_EQ(key_card_program(&programs[8]), "treasures");
  EXPECT_EQ(key_card_program(&programs[9]), "tithe");
  // A program this build does not recognize has no word, and is shown
  // the baseline's card.
  EXPECT_EQ(key_card_program(nullptr), "");
}

TEST(KeyCard, EveryProgramARowOrAContextNamesIsAnEdition) {
  // The seam check's twin: a row for a program whose word was mistyped
  // would be a row no player is ever shown.
  for (const key_context& context : key_card()) {
    if (!context.program.empty()) {
      EXPECT_TRUE(is_a_program(context.program))
          << context.id << " names " << context.program;
    }
    for (const key_row& row : context.rows) {
      if (!row.program.empty()) {
        EXPECT_TRUE(is_a_program(row.program))
            << context.id << ": " << row.keys << " names " << row.program;
      }
    }
  }
}

TEST(KeyCard, AProgramIsShownItsOwnScreensAndNotAnothers) {
  const std::vector<key_page> pool =
      key_card_for(card_shell::desktop, "pool", everything);
  const std::vector<key_page> curse =
      key_card_for(card_shell::desktop, "curse", everything);
  // The wilderness is walked in one game and is a journey in the other.
  EXPECT_TRUE(has_context(pool, "wilderness"));
  EXPECT_FALSE(has_context(pool, "journey"));
  EXPECT_TRUE(has_context(curse, "journey"));
  EXPECT_FALSE(has_context(curse, "wilderness"));
  // And every row shown is for every program or for that one.
  for (const key_page& page : curse) {
    EXPECT_TRUE(page.context->program.empty() ||
                page.context->program == "curse")
        << page.context->id;
    for (const key_row* row : page.rows) {
      EXPECT_TRUE(row->program.empty() || row->program == "curse")
          << page.context->id << ": " << row->keys;
    }
  }
  for (const key_page& page : pool) {
    for (const key_row* row : page.rows) {
      EXPECT_TRUE(row->program.empty() || row->program == "pool")
          << page.context->id << ": " << row->keys;
    }
  }
}

TEST(KeyCard, AProgramWhoseScreensNameTheirKeysHasOnlyWhatASeamAdds) {
  const auto no_seam = [](std::string_view /*seam*/) { return false; };
  for (const card_shell shell : {card_shell::desktop, card_shell::page}) {
    const std::vector<key_page> plain = key_card_for(shell, "tithe", no_seam);
    ASSERT_EQ(plain.size(), 1U) << "no other game's screen is its own";
    EXPECT_EQ(plain.front().context->shell, shell);
    const std::vector<key_page> with = key_card_for(shell, "tithe", everything);
    EXPECT_EQ(with.size(), 4U);
    EXPECT_TRUE(has_context(with, "explore"));
    EXPECT_TRUE(has_context(with, "combat"));
    EXPECT_TRUE(has_context(with, "journal"));
  }
  EXPECT_NE(key_card_legend("tithe"), key_card_legend())
      << "the baseline's note is about the baseline's screens";
}

TEST(KeyCard, SecretOfTheSilverBladesIsShownOnlyItsOwnScreens) {
  // Its screens share names with the first two games' and few of their
  // keys, so every one of them is its own, and the desktop's keys are
  // the only context it shares.
  const std::vector<key_page> secret =
      key_card_for(card_shell::desktop, "blades", everything);
  for (const std::string_view id : {"explore", "bars", "menu", "lists",
                                    "combat", "text", "journal", "desktop"}) {
    EXPECT_TRUE(has_context(secret, id)) << id;
  }
  // No wilderness and no journey; no member picker and no Modify driven
  // yet.
  for (const std::string_view id :
       {"wilderness", "journey", "picker", "scores", "fields"}) {
    EXPECT_FALSE(has_context(secret, id)) << id;
  }
  for (const key_page& page : secret) {
    EXPECT_TRUE(page.context->program == "blades" ||
                page.context->shell == card_shell::desktop)
        << page.context->id;
  }
}

TEST(KeyCard, SecretOfTheSilverBladesShowsNoRowOfAPieceItHasNot) {
  // With every seam on: modern-controls is on this program with two pieces
  // that take a key, the party menu's letters and the number row at its
  // picker, one that draws the selection as a block (a row of the bars' card), and otherwise
  // for a host's reads; the Encamp Fix is not on it at all. The
  // message pause is, and a key ends it; the automap is, on Tab; the
  // journal is, Notes in Area's place on the party's bar (#609).
  std::set<std::string_view> named;
  std::set<std::string_view> where_controls;
  for (const key_page& page :
       key_card_for(card_shell::desktop, "blades", everything)) {
    for (const key_row* row : page.rows) {
      if (!row->seam.empty()) {
        named.insert(row->seam);
      }
      if (row->seam == "modern-controls") {
        where_controls.insert(page.context->id);
      }
    }
  }
  EXPECT_EQ(named,
            (std::set<std::string_view>{"automap", "journal", "message-pause",
                                        "modern-controls"}));
  EXPECT_EQ(where_controls, (std::set<std::string_view>{"bars", "menu"}));
}

TEST(KeyCard, PoolsOfDarknessIsShownItsOwnScreensAndTheOverland) {
  const std::vector<key_page> pools =
      key_card_for(card_shell::desktop, "pools", everything);
  for (const std::string_view id :
       {"explore", "overland", "bars", "menu", "lists", "picker", "combat",
        "fields", "text", "journal", "desktop"}) {
    EXPECT_TRUE(has_context(pools, id)) << id;
  }
  for (const std::string_view id : {"wilderness", "journey", "scores"}) {
    EXPECT_FALSE(has_context(pools, id)) << id;
  }
  std::set<std::string_view> named;
  std::set<std::string_view> where_controls;
  for (const key_page& page : pools) {
    EXPECT_TRUE(page.context->program == "pools" ||
                page.context->shell == card_shell::desktop)
        << page.context->id;
    for (const key_row* row : page.rows) {
      if (!row->seam.empty()) {
        named.insert(row->seam);
      }
      if (row->seam == "modern-controls") {
        where_controls.insert(page.context->id);
      }
    }
  }
  EXPECT_EQ(named,
            (std::set<std::string_view>{"automap", "journal", "message-pause",
                                        "modern-controls"}));
  // Not a fight's bar, whose Up and Down change row, nor the overland,
  // whose Home and End walk.
  EXPECT_EQ(where_controls,
            (std::set<std::string_view>{"explore", "bars", "menu", "lists",
                                        "picker", "text"}));
}

TEST(KeyCard, ChampionsOfKrynnIsShownItsOwnScreensAndTheOverland) {
  const std::vector<key_page> card =
      key_card_for(card_shell::desktop, "champions", everything);
  for (const std::string_view id :
       {"explore", "overland", "bars", "menu", "lists", "picker", "combat",
        "fields", "text", "journal", "desktop"}) {
    EXPECT_TRUE(has_context(card, id)) << id;
  }
  for (const std::string_view id : {"wilderness", "journey", "scores"}) {
    EXPECT_FALSE(has_context(card, id)) << id;
  }
  std::set<std::string_view> named;
  std::set<std::string_view> where_controls;
  for (const key_page& page : card) {
    EXPECT_TRUE(page.context->program == "champions" ||
                page.context->shell == card_shell::desktop)
        << page.context->id;
    for (const key_row* row : page.rows) {
      if (!row->seam.empty()) {
        named.insert(row->seam);
      }
      if (row->seam == "modern-controls") {
        where_controls.insert(page.context->id);
      }
    }
  }
  EXPECT_EQ(named,
            (std::set<std::string_view>{"automap", "journal", "message-pause",
                                        "modern-controls"}));
  // The overland for Escape, whose Home and End walk; not a line being
  // typed, where the arrows type nothing by themselves.
  EXPECT_EQ(where_controls,
            (std::set<std::string_view>{"explore", "overland", "bars", "menu",
                                        "lists", "picker"}));
}

TEST(KeyCard, DeathKnightsOfKrynnHasPoolsOfDarknessScreens) {
  const std::vector<key_page> knights =
      key_card_for(card_shell::desktop, "knights", everything);
  const std::vector<key_page> pools =
      key_card_for(card_shell::desktop, "pools", everything);
  ASSERT_EQ(knights.size(), pools.size());
  for (std::size_t i = 0; i < knights.size(); ++i) {
    const std::string_view id = knights[i].context->id;
    EXPECT_EQ(id, pools[i].context->id);
    EXPECT_TRUE(knights[i].context->program == "knights" ||
                knights[i].context->shell == card_shell::desktop)
        << id;
    if (id != "text") {
      EXPECT_EQ(knights[i].rows, pools[i].rows) << id;
    }
    // The name line needs no seam's help with the arrows.
    for (const key_row* row : knights[i].rows) {
      EXPECT_FALSE(id == "text" && !row->seam.empty()) << row->keys;
    }
  }
}

TEST(KeyCard, TreasuresHasPoolsOfDarknessScreensAndAnOverlandWalkedAsATown) {
  const std::vector<key_page> card =
      key_card_for(card_shell::desktop, "treasures", everything);
  const std::vector<key_page> pools =
      key_card_for(card_shell::desktop, "pools", everything);
  EXPECT_FALSE(has_context(card, "overland"));
  EXPECT_EQ(card.size() + 1U, pools.size());
  const std::set<std::string_view> its_own{"explore", "bars", "text",
                                           "journal"};
  for (const key_page& page : card) {
    const std::string_view id = page.context->id;
    EXPECT_TRUE(page.context->program == "treasures" ||
                page.context->shell == card_shell::desktop)
        << id;
    const auto same = std::ranges::find_if(pools, [&id](const key_page& other) {
      return other.context->id == id;
    });
    ASSERT_NE(same, pools.end()) << id;
    if (!its_own.contains(id)) {
      EXPECT_EQ(page.rows, same->rows) << id;
    }
  }
}

TEST(KeyCard, TheDarkQueenOfKrynnIsShownItsOwnScreens) {
  const std::vector<key_page> card =
      key_card_for(card_shell::desktop, "queen", everything);
  for (const std::string_view id :
       {"explore", "overland", "bars", "menu", "lists", "combat", "pages",
        "fields", "text", "journal", "desktop"}) {
    EXPECT_TRUE(has_context(card, id)) << id;
  }
  for (const std::string_view id :
       {"wilderness", "journey", "scores", "picker"}) {
    EXPECT_FALSE(has_context(card, id)) << id;
  }
  std::set<std::string_view> named;
  for (const key_page& page : card) {
    EXPECT_TRUE(page.context->program == "queen" ||
                page.context->shell == card_shell::desktop)
        << page.context->id;
    for (const key_row* row : page.rows) {
      if (!row->seam.empty()) {
        named.insert(row->seam);
      }
      // Its number row is letters like any other, but at the party menu.
      EXPECT_TRUE(page.context->id == "menu" ||
                  row->keys.find('8') == std::string_view::npos)
          << row->keys;
    }
  }
  EXPECT_EQ(named,
            (std::set<std::string_view>{"automap", "journal", "message-pause",
                                        "modern-controls"}));
}

TEST(KeyCard, GatewayHasPoolsOfDarknessScreensAndAnOverlandOfItsOwn) {
  const std::vector<key_page> gateway =
      key_card_for(card_shell::desktop, "gateway", everything);
  const std::vector<key_page> pools =
      key_card_for(card_shell::desktop, "pools", everything);
  ASSERT_EQ(gateway.size(), pools.size());
  for (std::size_t i = 0; i < gateway.size(); ++i) {
    const std::string_view id = gateway[i].context->id;
    EXPECT_EQ(id, pools[i].context->id);
    EXPECT_TRUE(gateway[i].context->program == "gateway" ||
                gateway[i].context->shell == card_shell::desktop)
        << id;
    if (id != "text" && id != "overland") {
      EXPECT_EQ(gateway[i].rows, pools[i].rows) << id;
    }
    // Its overland is turned and stepped on; nothing there walks aslant.
    for (const key_row* row : gateway[i].rows) {
      EXPECT_FALSE(id == "overland" &&
                   row->keys.find("PgUp") != std::string_view::npos)
          << row->keys;
    }
  }
}

TEST(KeyCard, AProgramsNoteIsItsOwnOrTheBaselines) {
  EXPECT_EQ(key_card_legend("pool"), key_card_legend());
  EXPECT_EQ(key_card_legend("curse"), key_card_legend());
  EXPECT_EQ(key_card_legend("another"), key_card_legend());
  EXPECT_NE(key_card_legend("blades"), key_card_legend());
  // Secret of the Silver Blades' number row is its keypad's, and its
  // Home and End are not the first two games'.
  EXPECT_NE(key_card_legend("blades").find("number row"),
            std::string_view::npos);
  EXPECT_NE(key_card_legend("blades").find("Home"), std::string_view::npos);
  EXPECT_NE(key_card_legend("pools"), key_card_legend());
  EXPECT_NE(key_card_legend("pools"), key_card_legend("blades"));
  EXPECT_EQ(key_card_legend("champions"), key_card_legend("pools"));
  EXPECT_EQ(key_card_legend("knights"), key_card_legend("pools"));
  EXPECT_EQ(key_card_legend("gateway"), key_card_legend("pools"));
  EXPECT_EQ(key_card_legend("treasures"), key_card_legend("pools"));
  EXPECT_NE(key_card_legend("queen"), key_card_legend());
  EXPECT_NE(key_card_legend("queen"), key_card_legend("pools"));
}

TEST(KeyCard, EveryScreenBothProgramsHaveHasRowsForEach) {
  // A context that names no program is on both cards, so neither card
  // may be left with nothing to say there.
  for (const std::string& program : program_words()) {
    const std::vector<key_page> pages =
        key_card_for(card_shell::desktop, program, everything);
    for (const key_context& context : key_card()) {
      if (context.program.empty() && context.shell != card_shell::page) {
        EXPECT_TRUE(has_context(pages, context.id))
            << program << " has no row in " << context.id;
      }
    }
  }
}

TEST(KeyCard, WithNoProgramTheCardIsTheBaselines) {
  const std::vector<key_page> none =
      key_card_for(card_shell::desktop, {}, everything);
  const std::vector<key_page> baseline =
      key_card_for(card_shell::desktop, program_words().front(), everything);
  ASSERT_EQ(none.size(), baseline.size());
  for (std::size_t i = 0; i < none.size(); ++i) {
    EXPECT_EQ(none[i].context, baseline[i].context);
    EXPECT_EQ(none[i].rows, baseline[i].rows);
  }
  // A word that is no program's is shown only what every program has.
  for (const key_page& page :
       key_card_for(card_shell::desktop, "another", everything)) {
    EXPECT_TRUE(page.context->program.empty()) << page.context->id;
    for (const key_row* row : page.rows) {
      EXPECT_TRUE(row->program.empty()) << row->keys;
    }
  }
}

TEST(KeyCard, EverySeamARowNamesExists) {
  // The reason the table is held to `all_seams()` and not to a list of
  // its own: a row for a seam that was renamed, or never merged, would
  // be a row that never shows, and nothing else would say so.
  for (const key_context& context : key_card()) {
    for (const key_row& row : context.rows) {
      if (row.seam.empty()) {
        continue;
      }
      EXPECT_TRUE(is_a_seam(row.seam))
          << context.id << ": " << row.keys << " names " << row.seam;
    }
  }
}

TEST(KeyCard, TheSeamsThatTakeAKeyHaveRows) {
  // The four seams whose keys a player has to be told. A seam that is
  // added later with a key adds its rows; this is the floor, so that
  // deleting one of these is a red test and not a silent gap.
  std::set<std::string_view> named;
  for (const key_context& context : key_card()) {
    for (const key_row& row : context.rows) {
      if (!row.seam.empty()) {
        named.insert(row.seam);
      }
    }
  }
  EXPECT_TRUE(named.contains("automap"));
  EXPECT_TRUE(named.contains("journal"));
  EXPECT_TRUE(named.contains("encamp-fix"));
  EXPECT_TRUE(named.contains("modern-controls"));
}

TEST(KeyCard, TheWordsFitTheGridTheDesktopSetsThemIn) {
  for (const key_context& context : key_card()) {
    for (const key_row& row : context.rows) {
      EXPECT_LE(row.keys.size(), key_card_keys_width) << row.keys;
      EXPECT_LE(row.does.size(), key_card_does_width) << row.does;
    }
    EXPECT_LE(context.title.size(), std::size_t{60}) << context.title;
  }
}

TEST(KeyCard, EveryWordIsPrintableAsciiWithNothingToEscape) {
  const auto plain = [](std::string_view text) {
    return std::ranges::all_of(text, [](char c) {
      return c >= 0x20 && c <= 0x7E && c != '"' && c != '\\';
    });
  };
  EXPECT_TRUE(plain(key_card_legend()));
  for (const std::string& program : program_words()) {
    EXPECT_TRUE(plain(key_card_legend(program))) << program;
  }
  for (const key_context& context : key_card()) {
    EXPECT_TRUE(plain(context.id)) << context.id;
    EXPECT_TRUE(plain(context.title)) << context.title;
    EXPECT_TRUE(plain(context.program)) << context.program;
    for (const key_row& row : context.rows) {
      EXPECT_TRUE(plain(row.keys)) << row.keys;
      EXPECT_TRUE(plain(row.does)) << row.does;
      EXPECT_TRUE(plain(row.seam)) << row.seam;
      EXPECT_TRUE(plain(row.program)) << row.program;
    }
  }
}

TEST(KeyCard, WithNothingOnTheCardIsTheProgramAsItIs) {
  const auto none = [](std::string_view) { return false; };
  const std::vector<key_page> pages =
      key_card_for(card_shell::desktop, {}, none);
  ASSERT_FALSE(pages.empty());
  for (const key_page& page : pages) {
    EXPECT_FALSE(page.rows.empty());
    for (const key_row* row : page.rows) {
      EXPECT_TRUE(row->seam.empty()) << row->keys;
    }
  }
  // A context that is nothing but a seam's keys is not shown at all.
  for (const key_page& page : pages) {
    EXPECT_NE(page.context->id, "journal");
  }
}

TEST(KeyCard, ASeamsRowsAppearWhenItIsOnAndOnlyThen) {
  const auto journal = [](std::string_view id) { return id == "journal"; };
  const std::vector<key_page> pages =
      key_card_for(card_shell::desktop, {}, journal);
  const auto found = std::ranges::find_if(pages, [](const key_page& page) {
    return page.context->id == "journal";
  });
  ASSERT_NE(found, pages.end());
  EXPECT_EQ(found->rows.size(), found->context->rows.size());

  // Another seam's row in a shared context stays hidden.
  for (const key_page& page : pages) {
    for (const key_row* row : page.rows) {
      EXPECT_TRUE(row->seam.empty() || row->seam == "journal") << row->keys;
    }
  }
}

TEST(KeyCard, AShellSeesItsOwnContextsAndTheGamesButNotTheOthers) {
  const std::vector<key_page> desktop =
      key_card_for(card_shell::desktop, {}, everything);
  const std::vector<key_page> page =
      key_card_for(card_shell::page, {}, everything);
  EXPECT_TRUE(has_context(desktop, "desktop"));
  EXPECT_FALSE(has_context(page, "desktop"));
  EXPECT_TRUE(has_context(page, "page"));
  EXPECT_FALSE(has_context(desktop, "page"));
  EXPECT_TRUE(has_context(desktop, "explore"));
  EXPECT_TRUE(has_context(page, "explore"));
}

TEST(KeyCard, TheJsonIsTheTableAndNotACopyOfIt) {
  const std::string_view json = key_card_json();
  ASSERT_TRUE(json.starts_with("{\"legend\":"));
  ASSERT_TRUE(json.ends_with("]}"));
  EXPECT_EQ(occurrences(json, "\"id\":"), key_card().size());
  EXPECT_EQ(occurrences(json, "\"keys\":"), row_count());
  EXPECT_EQ(occurrences(json, "\"does\":"), row_count());
  EXPECT_EQ(occurrences(json, "\"seam\":"), row_count());
  // Which program, on every context and every row; and the programs
  // themselves, each with the fingerprint a page knows its machine by.
  const auto programs = machine::known_editions();
  EXPECT_EQ(occurrences(json, "\"program\":"), key_card().size() + row_count());
  EXPECT_EQ(occurrences(json, "\"word\":"), programs.size());
  EXPECT_EQ(occurrences(json, "\"fingerprint\":"), programs.size());
  // The top-level note and each program's.
  EXPECT_EQ(occurrences(json, "\"legend\":"), 1 + programs.size());
  for (const machine::edition& program : programs) {
    const std::string word = key_card_program(&program);
    const std::string entry = R"({"word":")" + word + R"(","fingerprint":")" +
                              std::string(program.fingerprint) +
                              R"(","legend":")" +
                              std::string(key_card_legend(word)) + R"("})";
    EXPECT_NE(json.find(entry), std::string_view::npos) << entry;
  }
  // The baseline is the first, which is the card a page with no program
  // shows.
  EXPECT_NE(json.find("\"programs\":[{\"word\":\"pool\""),
            std::string_view::npos);
  EXPECT_EQ(occurrences(json, "{"),
            1 + programs.size() + key_card().size() + row_count());
  EXPECT_EQ(occurrences(json, "}"), occurrences(json, "{"));
  EXPECT_EQ(occurrences(json, "["), 2 + key_card().size());
  EXPECT_EQ(occurrences(json, "]"), occurrences(json, "["));
  // Every word of the table is in it, verbatim.
  for (const key_context& context : key_card()) {
    EXPECT_NE(json.find(context.title), std::string_view::npos);
    for (const key_row& row : context.rows) {
      EXPECT_NE(json.find(row.keys), std::string_view::npos);
      EXPECT_NE(json.find(row.does), std::string_view::npos);
    }
  }
}

}  // namespace
}  // namespace amberfolio::host
