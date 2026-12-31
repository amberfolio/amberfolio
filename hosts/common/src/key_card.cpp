// SPDX-License-Identifier: AGPL-3.0-only
//
// The key card's table (#427). key_card.h says what it is and what is
// not on it; this file is the data and the two readings of it.
//
// **To add a seam's keys, add a line in the context where the key is
// pressed** and name the seam as the third word. The row shows only while
// that seam is on, and the unit suite checks the name against
// `all_seams()`. A row that is true of one program names it as the fourth
// word, and the suite checks that against the edition table.
//
// How each row was checked is in docs/hosts.md: driven against the
// running program where that is cheap, and against the routine that
// reads the key where it is not.

#include "amberfolio/host/key_card.h"

#include <array>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "amberfolio/machine/edition.h"

namespace amberfolio::host {
namespace {

// The words a row or a context names a program by: what
// `key_card_program()` answers for the editions this build knows. The
// unit suite holds each to the edition table.
constexpr std::string_view pool = "pool";
constexpr std::string_view curse = "curse";
constexpr std::string_view blades = "blades";
constexpr std::string_view pools = "pools";
constexpr std::string_view champions = "champions";
constexpr std::string_view knights = "knights";
constexpr std::string_view treasures = "treasures";
constexpr std::string_view queen = "queen";
constexpr std::string_view gateway = "gateway";
constexpr std::string_view tithe = "tithe";
constexpr std::string_view no_seam;

// Contexts are in the order a player is likely to want them: where the
// party walks, then the bars and lists every screen shares, then the
// special screens, then what a shell adds.
//
// A row that is true of one program names it as its fourth word, and a
// screen only one program has names it on the context. Where the two
// programs differ on one key there are two rows, side by side.

constexpr std::array explore_rows{
    key_row{"Up, 8", "step forward one square"},
    key_row{"Left, Right, 4, 6", "turn a quarter turn left or right"},
    key_row{"Down, 2", "turn around"},
    key_row{"Home, End, 7, 1", "select the previous or next party member"},
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk",
            "modern-controls"},
    key_row{"Return, Esc, E", "while walking: back to the bar, Move lit",
            "modern-controls"},
    key_row{"Left, Right", "at the bar: step the lit word; walking, they turn",
            "modern-controls"},
    key_row{"Up, Down",
            "at the bar: previous or next member; walking, they step",
            "modern-controls"},
    key_row{"Tab", "show or hide the map over the party list", "automap"},
};

constexpr std::array wilderness_rows{
    key_row{"Up, Right, Down, Left",
            "step one square north, east, south, west"},
    key_row{"Home, End, 7, 1", "select the previous or next party member"},
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk",
            "modern-controls"},
    key_row{"Return, Esc, E", "while walking: back to the bar, Move lit",
            "modern-controls"},
    key_row{"Left, Right", "at the bar: step the lit word; walking, they step",
            "modern-controls"},
    key_row{"Up, Down",
            "at the bar: previous or next member; walking, they step",
            "modern-controls"},
};

// Curse of the Azure Bonds has no wilderness to walk: its overland is a
// bar of the script's and a list of the places the party may go.
constexpr std::array journey_rows{
    key_row{"its first letter", "take that command of the journey's bar"},
    key_row{", and .", "step the lit command left and right"},
    key_row{"Left, Right", "step the lit command", "modern-controls"},
    key_row{"Return", "take the lit command; in the list, go to the lit place"},
    key_row{"Home, End", "in the list of places: the place above or below"},
    key_row{"Up, Down", "in the list of places: as Home and End do",
            "modern-controls"},
    key_row{"Esc", "in the list of places: goes to the lit place too"},
};

constexpr std::array bar_rows{
    key_row{"its capital letter", "take that command; lower case works",
            no_seam, pool},
    key_row{"its first letter", "take that command; lower case works", no_seam,
            curse},
    key_row{", and .", "step the highlight left and right, wrapping"},
    key_row{"Left, Right", "step the highlight, except where they move or edit",
            "modern-controls"},
    key_row{"Up, Down, keypad 8, 2",
            "previous or next member where Home and End step it",
            "modern-controls"},
    key_row{"Up, Down at a door", "and the save bar: step the selected member",
            "modern-controls"},
    key_row{"Return", "take the highlighted command at nearly every bar",
            "modern-controls", pool},
    key_row{"Return", "take the highlighted command", no_seam, curse},
    key_row{"Y, N", "answer a Yes/No question"},
    key_row{"Esc", "leave camp, a list or a picker; not the exploring bar",
            no_seam, pool},
    key_row{"Esc", "leave camp or a shop's list; not the exploring bar",
            no_seam, curse},
    key_row{"Esc at Yes/No", "answer No to the question", "modern-controls"},
    key_row{"F", "on the camp bar: Fix, rest as long as the party needs",
            "encamp-fix", pool},
    key_row{"the selection", "a block, yellow: the lit word, row or member",
            "modern-controls", pool},
    key_row{"the selection", "a block, white: the lit word, row or member",
            "modern-controls", curse},
};

constexpr std::array menu_rows{
    key_row{"its capital letter", "take that command; lower case works",
            no_seam, pool},
    key_row{"its first letter", "take that command; lower case works", no_seam,
            curse},
    key_row{"Home, End", "select the previous or next party member"},
    key_row{"Up, Down", "move a cursor over the commands shown (not 8, 2)",
            "modern-controls"},
    key_row{"Return", "take the command under the cursor", "modern-controls"},
    key_row{"1-8 on the number row",
            "select that party member; the list shows each number",
            "modern-controls"},
    key_row{"the cursor row",
            "a block like every selection, its first letter white",
            "modern-controls", pool},
    key_row{"the cursor row", "a white block from end to end",
            "modern-controls", curse},
};

constexpr std::array list_rows{
    key_row{"Home, 7", "highlight the row above; wraps within the page"},
    key_row{"End, 1", "highlight the row below; wraps within the page"},
    key_row{"Up, Down, 8, 2",
            "highlight the row above or below, like Home and End",
            "modern-controls"},
    key_row{"Return", "choose the highlighted row"},
    key_row{"Return at Items", "take the lit command: Ready, until it is moved",
            "modern-controls", pool},
    key_row{"PgUp, PgDn, 9, 3",
            "turn the page, when the list has more than one"},
    key_row{"Esc, E", "leave the list (E is the bar's EXIT)", no_seam, pool},
    key_row{"E", "leave the list (the bar's EXIT)", no_seam, curse},
    key_row{"Esc", "leave a shop's list", no_seam, curse},
};

constexpr std::array picker_rows{
    key_row{"Home, 7", "the previous member"},
    key_row{"End, 1", "the next member"},
    key_row{"Up, Down, 8, 2", "the previous or next member", "modern-controls"},
    key_row{"S, Return", "choose this member"},
    key_row{"Return on EXIT", "choose nobody", "modern-controls"},
    key_row{"Esc, E", "choose nobody", no_seam, pool},
    key_row{"E", "choose nobody (the bar's EXIT)", no_seam, curse},
};

constexpr std::array combat_rows{
    key_row{"M, then the arrows", "step one square; into an enemy is an attack",
            no_seam, pool},
    key_row{"the arrows", "a turn opens on the move: step one square", no_seam,
            curse},
    key_row{"Home, PgUp, End, PgDn", "while moving: step NW, NE, SW, SE"},
    key_row{"Esc", "while moving: stop moving", no_seam, pool},
    key_row{"Esc", "while moving: the bar, and back where the move began",
            no_seam, curse},
    key_row{"an arrow at the bar", "start a move in that direction", no_seam,
            curse},
    key_row{"A", "Aim: N, P choose a target, M a cursor, E leaves"},
    key_row{"T", "in Aim: attack the target in range", no_seam, pool},
    key_row{"Q", "Quick: the computer plays this turn"},
    key_row{"D", "Done: Guard, Delay, Quit, Speed or Exit"},
};

constexpr std::array score_rows{
    key_row{"Up, Down, 8, 2", "previous or next score; hit points come last"},
    key_row{"Right, Left, 6, 4", "raise or lower the highlighted score"},
    key_row{"K", "keep the changes"},
    key_row{"Esc, E", "put the old scores back and leave"},
};

// Curse of the Azure Bonds' Modify has a name field among its scores, and
// steps its fields on Home and End.
constexpr std::array field_rows{
    key_row{"Home, End", "the field above or below: name, scores, hit points"},
    key_row{"Up, Down", "step the fields, as Home and End do",
            "modern-controls"},
    key_row{"Right, Left",
            "raise or lower the lit score; in the name, its cursor"},
    key_row{"K", "keep the changes"},
    key_row{"Esc, E", "put the old scores back and leave"},
};

constexpr std::array text_rows{
    key_row{"letters, digits", "typed in; lower case shows as capitals"},
    key_row{"Backspace", "erase the last character"},
    key_row{"Return, Esc", "accept what is typed; Esc does not cancel"},
    key_row{"arrows, Home, F-keys",
            "do nothing here, and no longer type letters", "modern-controls"},
};

constexpr std::array journal_rows{
    key_row{"N", "on the exploring bar: open the Notes log", "journal"},
    key_row{"Up, Down", "in the log: the entry above or below", "journal"},
    key_row{"Return", "open the entry under the cursor", "journal"},
    key_row{"N, P", "in an entry: next and previous page", "journal"},
    key_row{"Left, Right",
            "with modern-controls on: step the lit word of the bar", "journal"},
    key_row{"Return, bar lit",
            "take the lit command; in the log, after Left or Right", "journal"},
    key_row{"Esc", "close the entry, then the log", "journal"},
};

// Secret of the Silver Blades has screens of the same names and other keys
// on most of them, so each of its screens is a context of its own, with
// the rows docs/playable-secret.md records as driven. One piece of
// modern-controls takes a key on this program, the hero keys at the party
// menu's member picker, and one draws every selection as a block, so of its
// rows only those two are here; the message pause's, the automap's and the
// journal's are too. Its party's bar has no room for a word more, so
// with the journal on Notes takes Area's place on it (#609).

constexpr std::array blades_explore_rows{
    key_row{"Up, Down", "at the bar: the previous or next party member"},
    key_row{"Left, Right", "at the bar: step the lit word"},
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk"},
    key_row{"Up, 8", "walking: step forward one square"},
    key_row{"Left, Right, 4, 6", "walking: turn a quarter turn left or right"},
    key_row{"Down", "walking: turn around"},
    key_row{"Return, E", "walking: back to the bar, Move lit"},
    key_row{"Esc", "nothing here, at the bar or walking"},
    key_row{"Tab", "show or hide the map over the party list", "automap"},
};

constexpr std::array blades_bar_rows{
    key_row{"its first letter", "take that command; lower case works"},
    key_row{"Left, Right", "step the lit word, except where they walk or turn"},
    key_row{"Return", "take the lit word"},
    key_row{"Y, N", "answer a Yes/No question"},
    key_row{"Esc", "leave camp or a member's sheet; not the party's bar"},
    key_row{"E, then N", "leave a treasure screen with treasure still on it"},
    key_row{"the selection", "a block, white: the lit word, row or member",
            "modern-controls"},
};

constexpr std::array blades_menu_rows{
    key_row{"Up, Down", "move the highlight over the rows"},
    key_row{"Return", "take the highlighted row"},
    key_row{"a row's white letter", "take that row", "modern-controls"},
    key_row{"Home, End", "nothing here"},
    key_row{"1-8 on the number row",
            "at Pick Character: that member; the list is numbered",
            "modern-controls"},
};

constexpr std::array blades_list_rows{
    key_row{"Up, Down", "move the lit row"},
    key_row{"Return", "take the bar's lit word for the lit row"},
    key_row{"Home, End", "nothing here"},
    key_row{"E", "leave the list (the bar's EXIT)"},
    key_row{"Esc", "leave a shop's list, or the party menu's"},
};

constexpr std::array blades_combat_rows{
    key_row{"M, then the arrows",
            "move one square a key; the bar counts what is left"},
    key_row{"Esc", "while moving: the bar, and back where the move began"},
    key_row{"A", "Aim: N, P choose a target, M a cursor, E leaves"},
    key_row{"arrows, in Aim's M", "step the cursor one square"},
    key_row{"V", "View: the member's sheet; E leaves it"},
    key_row{"Q", "Quick: the computer plays this member to the end"},
    key_row{"D", "Done: Guard, Delay, Quit, Speed or Exit"},
    key_row{"N, the fight over", "at Continue Battle: no, take the win"},
    key_row{"any key", "end a message's pause; that key does no more",
            "message-pause"},
};

constexpr std::array blades_journal_rows{
    key_row{"N", "Notes on the party's bar: open the log", "journal"},
    key_row{"A", "nothing: Notes has Area's place on the bar", "journal"},
    key_row{"Up, Down", "in the log: the entry above or below", "journal"},
    key_row{"Return", "open the entry under the cursor", "journal"},
    key_row{"N, P", "in an entry: next and previous page", "journal"},
    key_row{"Left, Right",
            "with modern-controls on: step the lit word of the bar", "journal"},
    key_row{"Return, bar lit",
            "take the lit command; in the log, after Left or Right", "journal"},
    key_row{"Esc", "close the entry, then the log", "journal"},
};

constexpr std::array blades_text_rows{
    key_row{"letters, digits", "typed in; lower case shows as capitals"},
    key_row{"Backspace", "erase the last character"},
    key_row{"Return, Esc", "accept what is typed; Esc does not cancel"},
    key_row{"arrows", "nothing here: an arrow types no letter"},
};

// Pools of Darkness is Secret's kin, and its screens are its own again: its
// lists turn a page, Escape ends a walk, its overland is walked on a picture
// and a fight's bar has two rows. modern-controls puts Home and End on its
// party and its lists, as on the first two games, and Escape on its Yes/No
// questions. Death Knights of Krynn is built the same and has the same rows,
// but for its name line, where an arrow types nothing with no seam's help
// and Escape accepts, as on Secret. Driven (docs/modern-controls.md) unless
// docs/hosts.md says a row was read.

constexpr std::array pools_explore_rows{
    key_row{"Up, Down", "at the bar: the previous or next party member"},
    key_row{"Left, Right", "at the bar: step the lit word"},
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk"},
    key_row{"Up, 8", "walking: step forward one square"},
    key_row{"Left, Right, 4, 6", "walking: turn a quarter turn left or right"},
    key_row{"Down, 2", "walking: turn around"},
    key_row{"Return, Esc, E", "walking: back to the bar, Move lit"},
    key_row{"Home, End", "the previous or next member, walking too",
            "modern-controls"},
    key_row{"Tab", "show or hide the map over the party list", "automap"},
};

constexpr std::array pools_overland_rows{
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk"},
    key_row{"Up, Right, Down, Left",
            "walking: one square north, east, south, west"},
    key_row{"Home, PgUp, End, PgDn", "walking: one square NW, NE, SW, SE"},
    key_row{"Return, Esc, E", "walking: back to the bar, Move lit"},
    key_row{"E", "at the bar: Encamp"},
};

constexpr std::array pools_bar_rows{
    key_row{"its first letter", "take that command; lower case works"},
    key_row{"Left, Right", "step the lit word, except where they walk or turn"},
    key_row{"Return", "take the lit word"},
    key_row{"Up, Down", "the previous or next member, at camp and in a shop"},
    key_row{"Home, End", "as Up and Down, and at camp's save bar too",
            "modern-controls"},
    key_row{"Y, N", "answer a Yes/No question"},
    key_row{"Esc", "leave camp or a member's sheet; not the party's bar"},
    key_row{"Esc at Yes/No", "answer No to the question", "modern-controls"},
    key_row{"the selection", "a block, white: the lit word, row or member",
            "modern-controls"},
};

constexpr std::array pools_menu_rows{
    key_row{"Up, Down", "move the highlight over the rows"},
    key_row{"Home, End", "the same", "modern-controls"},
    key_row{"Return", "take the highlighted row"},
    key_row{"a row's white letter", "take that row", "modern-controls"},
};

constexpr std::array pools_list_rows{
    key_row{"Up, Down", "move the lit row"},
    key_row{"Home, End", "the same", "modern-controls"},
    key_row{"Return", "take the bar's lit word for the lit row"},
    key_row{"PgUp, PgDn", "turn the page, when the list has more than one"},
    key_row{"Esc, E", "leave the list (E is the bar's EXIT)"},
};

constexpr std::array pools_picker_rows{
    key_row{"Up, Down", "the previous or next member"},
    key_row{"Home, End", "the same", "modern-controls"},
    key_row{"1-8 on the number row",
            "at the party menu: that member; the list is numbered",
            "modern-controls"},
    key_row{"Return", "choose this member"},
    key_row{"Esc", "choose nobody"},
};

constexpr std::array pools_combat_rows{
    key_row{"arrows, at the bar", "step the lit word; Up and Down change row"},
    key_row{"M, then the arrows",
            "move one square a key; the bar counts what is left"},
    key_row{"Home, PgUp, End, PgDn", "while moving: step NW, NE, SW, SE"},
    key_row{"Esc", "while moving: the bar, and back where the move began"},
    key_row{"A", "Aim: N, P choose a target, M a cursor, E leaves"},
    key_row{"arrows, in Aim's M", "step the cursor one square; Esc leaves it"},
    key_row{"U, V", "Use: the member's items; View: the sheet"},
    key_row{"G, D", "Guard, or Delay this member's turn"},
    key_row{"Q", "Quick: the computer plays this member to the end"},
    key_row{"E", "End the turn"},
    key_row{"any key", "end a message's pause; that key does no more",
            "message-pause"},
};

constexpr std::array pools_field_rows{
    key_row{"Up, Down", "the field above or below: name, scores, hit points"},
    key_row{"Left, Right", "step the lit word: Add, Subtract, Keep, Exit"},
    key_row{"Return, A, S", "raise or lower the lit score"},
    key_row{"letters, Backspace", "in the name: type and erase"},
    key_row{"K", "keep the changes, outside the name"},
    key_row{"Esc", "put the old scores back and leave"},
};

constexpr std::array pools_text_rows{
    key_row{"letters, digits", "typed in; lower case shows as capitals"},
    key_row{"Backspace", "erase the last character"},
    key_row{"Return", "accept what is typed"},
    key_row{"arrows, Home, F-keys",
            "do nothing here, and no longer type digits", "modern-controls"},
};

// Champions of Krynn's lists, menu, picker and Modify take Pools of
// Darkness' keys, and its line editor Secret's. Its walks are Secret's, so
// Escape ends them with modern-controls on, and a fight's bar is one row.
// Driven (docs/playable-champions.md).

constexpr std::array champions_explore_rows{
    key_row{"Up, Down", "at the bar: the previous or next party member"},
    key_row{"Left, Right", "at the bar: step the lit word"},
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk"},
    key_row{"Up, 8", "walking: step forward one square"},
    key_row{"Left, Right, 4, 6", "walking: turn a quarter turn left or right"},
    key_row{"Down, 2", "walking: turn around"},
    key_row{"Return, E", "walking: back to the bar, Move lit"},
    key_row{"Esc", "walking: the same", "modern-controls"},
    key_row{"Home, End", "the previous or next member, walking too",
            "modern-controls"},
    key_row{"Tab", "show or hide the map over the party list", "automap"},
};

constexpr std::array champions_overland_rows{
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk"},
    key_row{"Up, Right, Down, Left",
            "walking: one square north, east, south, west"},
    key_row{"Home, PgUp, End, PgDn", "walking: one square NW, NE, SW, SE"},
    key_row{"Return, E", "walking: back to the bar, Move lit"},
    key_row{"Esc", "walking: the same", "modern-controls"},
    key_row{"E", "at the bar: Encamp"},
};

constexpr std::array champions_combat_rows{
    key_row{"Left, Right", "at the bar: step the lit word"},
    key_row{"M, then the arrows",
            "move one square a key; the bar counts what is left"},
    key_row{"Home, PgUp, End, PgDn", "while moving: step NW, NE, SW, SE"},
    key_row{"Esc", "while moving: the bar, and back where the move began"},
    key_row{"A", "Aim: N, P choose a target, M a cursor, E leaves"},
    key_row{"arrows, in Aim's M", "step the cursor one square; Esc leaves it"},
    key_row{"U, V", "Use: the member's items; View: the sheet"},
    key_row{"D", "Done: Guard, Delay, Quit the turn, Auto, Speed or Exit"},
    key_row{"D, then A", "the computer plays this member to the end"},
    key_row{"N, the fight over", "at Continue Battle: no, take the win"},
    key_row{"any key", "end a message's pause; that key does no more",
            "message-pause"},
};

// Gateway to the Savage Frontier has Pools of Darkness' walk, menu, lists,
// picker, Modify and fight's bar of two rows, and Secret's line editor. Its
// overland turns and steps as its towns do. Driven
// (docs/playable-gateway.md).

constexpr std::array gateway_overland_rows{
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk"},
    key_row{"Up, 8", "walking: step one square the way the party faces"},
    key_row{"Left, Right, 4, 6", "walking: turn a quarter turn left or right"},
    key_row{"Down, 2", "walking: turn around"},
    key_row{"Return, Esc, E", "walking: back to the bar, Move lit"},
    key_row{"Home, End", "the previous or next member, walking too",
            "modern-controls"},
    key_row{"E", "at the bar: Encamp"},
};

// Treasures of the Savage Frontier is Pools of Darkness' engine a version on,
// and its menu, lists, picker, fight and Modify take the same keys. Escape at
// its party's bar starts a walk, its overland is walked as a town is, its
// name line takes Escape for Return, and its block is yellow. Driven
// (docs/playable-treasures.md).

constexpr std::array treasures_explore_rows{
    key_row{"Up, Down", "at the bar: the previous or next party member"},
    key_row{"Left, Right", "at the bar: step the lit word"},
    key_row{"M, Esc, Return on it",
            "walk: the bar is Exit alone, and the arrows walk"},
    key_row{"Up, 8", "walking: step forward one square"},
    key_row{"Left, Right, 4, 6", "walking: turn a quarter turn left or right"},
    key_row{"Down, 2", "walking: turn around"},
    key_row{"Return, Esc, E", "walking: back to the bar, Move lit"},
    key_row{"Home, End", "the previous or next member, walking too",
            "modern-controls"},
    key_row{"Tab", "show or hide the map over the party list, but overland",
            "automap"},
};

constexpr std::array treasures_bar_rows{
    key_row{"its first letter", "take that command; lower case works"},
    key_row{"Left, Right", "step the lit word, except where they walk or turn"},
    key_row{"Return", "take the lit word"},
    key_row{"Up, Down", "the previous or next member, at camp and in a shop"},
    key_row{"Home, End", "as Up and Down, and at camp's save bar too",
            "modern-controls"},
    key_row{"Y, N", "answer a Yes/No question"},
    key_row{"Esc", "leave camp or a member's sheet; at the party's bar, walk"},
    key_row{"Esc at Yes/No", "answer No to the question", "modern-controls"},
    key_row{"the selection", "a block, yellow: the lit word, row or member",
            "modern-controls"},
};

constexpr std::array treasures_text_rows{
    key_row{"letters, digits", "typed in; lower case shows as capitals"},
    key_row{"Backspace", "erase the last character"},
    key_row{"Return, Esc", "accept what is typed; Esc does not cancel"},
    key_row{"arrows, Home, F-keys",
            "do nothing here, and no longer type digits", "modern-controls"},
};

// The Dark Queen of Krynn is another engine, and its screens are its own: a
// bar's commands are buttons, the arrows are a move in a fight from the
// first, a new character is picked on pages of buttons with a pointer the
// arrows push, and a digit moves nothing. Driven (docs/playable-queen.md),
// but for the two of Alt, read from the routine that takes them.

constexpr std::array queen_explore_rows{
    key_row{"the arrows", "Up: a step; Left, Right: a turn; Down: turn round"},
    key_row{"Home, End", "select the previous or next party member"},
    key_row{"M, Return on Move",
            "walk: the bar is Exit alone, and the arrows walk",
            "modern-controls"},
    key_row{"Return, Esc, E", "while walking: back to the bar, Move lit",
            "modern-controls"},
    key_row{"Left, Right", "at the bar: step the lit word; walking, they turn",
            "modern-controls"},
    key_row{"Up, Down",
            "at the bar: previous or next member; walking, they step",
            "modern-controls"},
    key_row{"I", "Inv: the things of the story the party carries"},
    key_row{"Tab", "show or hide the map over the party list", "automap"},
};

constexpr std::array queen_overland_rows{
    key_row{"Up, Right, Down, Left", "one step north, east, south, west"},
    key_row{"Home, PgUp, End, PgDn", "one step NW, NE, SW, SE"},
    key_row{"E", "Encamp"},
    key_row{", and .", "step the lit word", "modern-controls"},
    key_row{"Return", "take the lit word", "modern-controls"},
};

constexpr std::array queen_bar_rows{
    key_row{"its first letter", "take that button; lower case works"},
    key_row{"Left, Right", "step the lit button, except where they move",
            "modern-controls"},
    key_row{", and .", "step the lit button everywhere", "modern-controls"},
    key_row{"Return", "take the lit button", "modern-controls"},
    key_row{"Y, N", "answer a Yes/No question; Return is yes, Esc is no"},
    key_row{"Home, End", "the previous or next member, at camp and in a shop"},
    key_row{"Up, Down", "the same"},
    key_row{"Esc", "leave camp or a member's sheet; not the party's bar"},
    key_row{"the selection", "a block, white: the lit button, row or member",
            "modern-controls"},
    key_row{"Alt+S, Alt+T", "the sound on or off; the music on or off"},
};

constexpr std::array queen_menu_rows{
    key_row{"its white letter",
            "take that button; a dark one is not to be had"},
    key_row{"Home, End", "select the previous or next party member"},
    key_row{"Up, Down", "the same; with modern-controls on, the cursor"},
    key_row{"the arrows", "move a cursor over the two columns of buttons",
            "modern-controls"},
    key_row{"Return", "take the button under the cursor", "modern-controls"},
    key_row{"1-8 on the number row",
            "select that party member; the list shows each number",
            "modern-controls"},
};

constexpr std::array queen_list_rows{
    key_row{"Up, Down, Home, End", "the row above or below"},
    key_row{"PgUp, PgDn", "turn the page, when the list has more than one"},
    key_row{"its first letter", "take that button of the bar for the lit row"},
    key_row{"Return", "take the bar's first button, or the lit one"},
    key_row{"Esc", "leave the list"},
};

constexpr std::array queen_combat_rows{
    key_row{"arrows, at the bar", "move or attack at once, one square a key"},
    key_row{"Home, PgUp, End, PgDn", "the same: NW, NE, SW, SE"},
    key_row{"D, while moving", "Done: the move stands"},
    key_row{"U, Esc", "while moving: back where the move began"},
    key_row{"A", "Aim: N, P a target, T attacks, M a cursor, E leaves"},
    key_row{"arrows, in Aim's M", "step the cursor one square"},
    key_row{"U, C, V", "Use an item, Cast a spell, View the member's sheet"},
    key_row{"G, D, E", "Guard, Delay, or End this member's turn"},
    key_row{"Q", "Quick: the computer plays this member to the end"},
    key_row{"Space", "take every member back from the computer"},
    key_row{", and .", "step the lit button; Return takes it",
            "modern-controls"},
    key_row{"any key", "end a message's pause; that key does no more",
            "message-pause"},
};

constexpr std::array queen_pages_rows{
    key_row{"arrows", "push the pointer to the next button that way"},
    key_row{"Return", "press the button under the pointer"},
    key_row{"D, E", "Done: on to the character; Exit: no new character"},
};

constexpr std::array queen_field_rows{
    key_row{"Up, Down, P, N", "the field above or below: scores, hit points"},
    key_row{"Right, Left, A, S", "raise or lower it"},
    key_row{"K, E", "keep the changes, or leave without them"},
    key_row{", and .", "step the lit button; Return takes it",
            "modern-controls"},
};

constexpr std::array queen_text_rows{
    key_row{"letters, digits", "typed in; lower case shows as capitals"},
    key_row{"Backspace, Left", "erase the last character"},
    key_row{"Return", "accept what is typed"},
    key_row{"Esc", "give up: a new character is not made"},
};

constexpr std::array queen_journal_rows{
    key_row{"N", "Notes on the party's bar: open the log", "journal"},
    key_row{"I", "still Inv, whose place Notes has; and in the log too",
            "journal"},
    key_row{"Up, Down", "in the log: the entry above or below", "journal"},
    key_row{"Return", "open the entry under the cursor", "journal"},
    key_row{"N, P, PgDn, PgUp", "the next and the previous page", "journal"},
    key_row{"Left, Right", "with modern-controls on: step the lit button",
            "journal"},
    key_row{"Esc, E", "close the entry, then the log", "journal"},
};

// The Candle Tithe's own screens say what takes a command, so its card is
// what the seams put on them and nothing else.
constexpr std::array tithe_explore_rows{
    key_row{"Tab", "the map over the party list, on and off", "automap"},
};
constexpr std::array tithe_combat_rows{
    key_row{"any key", "end a message's pause", "message-pause"},
};
constexpr std::array tithe_journal_rows{
    key_row{"N", "Notes on the party's bar: open the log", "journal"},
    key_row{"Up, Down", "in the log: the entry above or below", "journal"},
    key_row{"Return", "open the entry, or take the lit command", "journal"},
    key_row{"Left, Right", "step the lit word of the bar", "journal"},
    key_row{"N, P", "in an entry: next and previous page", "journal"},
    key_row{"Esc", "close the entry, then the log", "journal"},
};

constexpr std::array desktop_rows{
    key_row{"F11", "mute or unmute"},
    key_row{"F12", "volume: 25, 50, 75, 100 percent, then round again"},
    key_row{"Pause/Break", "pull every triggered seam that is on"},
    key_row{"` (above Tab)",
            "the game runs faster, or not, with fast-forward on"},
    key_row{"Right button", "the seam panel, then this card, then closed"},
    key_row{"Menu key", "the same, when the mouse is the game's"},
    key_row{"Middle button", "the on-screen keyboard: each layout, then off"},
    key_row{"Left button", "press the on-screen key; toggle a panel row"},
    key_row{"Arrows, Return", "drive the keyboard or panel while one is up"},
};

constexpr std::array page_rows{
    key_row{"` (above Tab)",
            "the game runs faster, or not, with fast-forward on"},
};

// A context is one program's, or every program's (a shell's own keys).
// A screen whose keys two games share is named once for each, over one list
// of rows, and an `id` is a program's once: no program is shown two contexts
// of one id.
constexpr std::array contexts{
    key_context{"explore", "Exploring: the 3D view (towns, dungeons)",
                explore_rows, card_shell::both, pool},
    key_context{"explore", "Exploring: the 3D view (towns, dungeons)",
                explore_rows, card_shell::both, curse},
    key_context{"explore", "Exploring: the 3D view (the town, the ruins)",
                blades_explore_rows, card_shell::both, blades},
    key_context{"explore", "Exploring: the 3D view (towns, dungeons)",
                pools_explore_rows, card_shell::both, pools},
    key_context{"explore", "Exploring: the 3D view (towns, dungeons)",
                champions_explore_rows, card_shell::both, champions},
    key_context{"explore", "Exploring: the 3D view (towns, dungeons)",
                pools_explore_rows, card_shell::both, knights},
    key_context{"explore", "Exploring: towns, dungeons and the overland map",
                treasures_explore_rows, card_shell::both, treasures},
    key_context{"explore", "Exploring: the 3D view (towns, dungeons)",
                queen_explore_rows, card_shell::both, queen},
    key_context{"explore", "Exploring: the 3D view (towns, dungeons)",
                pools_explore_rows, card_shell::both, gateway},
    key_context{"wilderness", "Exploring: the wilderness map", wilderness_rows,
                card_shell::both, pool},
    key_context{"journey", "Exploring: the overland journey", journey_rows,
                card_shell::both, curse},
    key_context{"overland", "Exploring: the overland map", pools_overland_rows,
                card_shell::both, pools},
    key_context{"overland", "Exploring: the overland map",
                champions_overland_rows, card_shell::both, champions},
    key_context{"overland", "Exploring: the overland map", pools_overland_rows,
                card_shell::both, knights},
    key_context{"overland", "Exploring: the overland map", queen_overland_rows,
                card_shell::both, queen},
    key_context{"overland", "Exploring: the overland map",
                gateway_overland_rows, card_shell::both, gateway},
    key_context{"bars", "Command bars (the line along the bottom)", bar_rows,
                card_shell::both, pool},
    key_context{"bars", "Command bars (the line along the bottom)", bar_rows,
                card_shell::both, curse},
    key_context{"bars", "Command bars (the line along the bottom)",
                blades_bar_rows, card_shell::both, blades},
    key_context{"bars", "Command bars (the line along the bottom)",
                pools_bar_rows, card_shell::both, pools},
    key_context{"bars", "Command bars (the line along the bottom)",
                pools_bar_rows, card_shell::both, champions},
    key_context{"bars", "Command bars (the line along the bottom)",
                pools_bar_rows, card_shell::both, knights},
    key_context{"bars", "Command bars (the line along the bottom)",
                treasures_bar_rows, card_shell::both, treasures},
    key_context{"bars", "Command bars (the buttons along the bottom)",
                queen_bar_rows, card_shell::both, queen},
    key_context{"bars", "Command bars (the line along the bottom)",
                pools_bar_rows, card_shell::both, gateway},
    key_context{"menu", "The main menu (party setup, training halls)",
                menu_rows, card_shell::both, pool},
    key_context{"menu", "The main menu (party setup, training halls)",
                menu_rows, card_shell::both, curse},
    key_context{"menu", "The party menu (party setup, training halls)",
                blades_menu_rows, card_shell::both, blades},
    key_context{"menu", "The party menu (party setup, training halls)",
                pools_menu_rows, card_shell::both, pools},
    key_context{"menu", "The party menu (party setup, the outpost's hall)",
                pools_menu_rows, card_shell::both, champions},
    key_context{"menu", "The party menu (party setup, training halls)",
                pools_menu_rows, card_shell::both, knights},
    key_context{"menu", "The party menu (party setup, training halls)",
                pools_menu_rows, card_shell::both, treasures},
    key_context{"menu", "The party menu (party setup, training halls)",
                queen_menu_rows, card_shell::both, queen},
    key_context{"menu", "The party menu (party setup, training halls)",
                pools_menu_rows, card_shell::both, gateway},
    key_context{"lists", "Pick-lists (race, class, shops, spells, coins)",
                list_rows, card_shell::both, pool},
    key_context{"lists", "Pick-lists (race, class, shops, spells, coins)",
                list_rows, card_shell::both, curse},
    key_context{"lists", "Pick-lists (race, class, a shop's goods, cures)",
                blades_list_rows, card_shell::both, blades},
    key_context{"lists", "Pick-lists (race, class, items, a shop's goods)",
                pools_list_rows, card_shell::both, pools},
    key_context{"lists", "Pick-lists (race, class, items, a shop's goods)",
                pools_list_rows, card_shell::both, champions},
    key_context{"lists", "Pick-lists (race, class, items, a shop's goods)",
                pools_list_rows, card_shell::both, knights},
    key_context{"lists", "Pick-lists (race, class, items, a shop's goods)",
                pools_list_rows, card_shell::both, treasures},
    key_context{"lists", "Lists (items, spells, a shop's goods, treasure)",
                queen_list_rows, card_shell::both, queen},
    key_context{"lists", "Pick-lists (race, class, items, a shop's goods)",
                pools_list_rows, card_shell::both, gateway},
    key_context{"picker", "Choosing a party member", picker_rows,
                card_shell::both, pool},
    key_context{"picker", "Choosing a party member", picker_rows,
                card_shell::both, curse},
    key_context{"picker", "Choosing a party member", pools_picker_rows,
                card_shell::both, pools},
    key_context{"picker", "Choosing a party member", pools_picker_rows,
                card_shell::both, champions},
    key_context{"picker", "Choosing a party member", pools_picker_rows,
                card_shell::both, knights},
    key_context{"picker", "Choosing a party member", pools_picker_rows,
                card_shell::both, gateway},
    key_context{"picker", "Choosing a party member", pools_picker_rows,
                card_shell::both, treasures},
    key_context{"combat", "Combat", combat_rows, card_shell::both, pool},
    key_context{"combat", "Combat", combat_rows, card_shell::both, curse},
    key_context{"combat", "Combat", blades_combat_rows, card_shell::both,
                blades},
    key_context{"combat", "Combat", pools_combat_rows, card_shell::both, pools},
    key_context{"combat", "Combat", champions_combat_rows, card_shell::both,
                champions},
    key_context{"combat", "Combat", pools_combat_rows, card_shell::both,
                knights},
    key_context{"combat", "Combat", pools_combat_rows, card_shell::both,
                treasures},
    key_context{"combat", "Combat", queen_combat_rows, card_shell::both, queen},
    key_context{"combat", "Combat", pools_combat_rows, card_shell::both,
                gateway},
    key_context{"pages", "A new character's pages of buttons", queen_pages_rows,
                card_shell::both, queen},
    key_context{"scores", "Modify: a new character's scores", score_rows,
                card_shell::both, pool},
    key_context{"fields", "Modify: a new character's scores and name",
                field_rows, card_shell::both, curse},
    key_context{"fields", "Modify: a new character's scores and name",
                pools_field_rows, card_shell::both, pools},
    key_context{"fields", "Modify: a new character's scores and name",
                pools_field_rows, card_shell::both, champions},
    key_context{"fields", "Modify: a new character's scores and name",
                pools_field_rows, card_shell::both, knights},
    key_context{"fields", "Modify: a new character's scores and name",
                pools_field_rows, card_shell::both, treasures},
    key_context{"fields", "Modify: a new character's scores", queen_field_rows,
                card_shell::both, queen},
    key_context{"fields", "Modify: a new character's scores and name",
                pools_field_rows, card_shell::both, gateway},
    key_context{"text", "Typing a name", text_rows, card_shell::both, pool},
    key_context{"text", "Typing a name", text_rows, card_shell::both, curse},
    key_context{"text", "Typing a name or a number", blades_text_rows,
                card_shell::both, blades},
    key_context{"text", "Typing a name", pools_text_rows, card_shell::both,
                pools},
    key_context{"text", "Typing a name or a number", blades_text_rows,
                card_shell::both, champions},
    key_context{"text", "Typing a name", blades_text_rows, card_shell::both,
                knights},
    key_context{"text", "Typing a name", treasures_text_rows, card_shell::both,
                treasures},
    key_context{"text", "Typing a name or a number", queen_text_rows,
                card_shell::both, queen},
    key_context{"text", "Typing a name or a number", blades_text_rows,
                card_shell::both, gateway},
    key_context{"journal", "Notes (the journal)", journal_rows,
                card_shell::both, pool},
    key_context{"journal", "Notes (the journal)", journal_rows,
                card_shell::both, curse},
    key_context{"journal", "Notes (the journal)", blades_journal_rows,
                card_shell::both, blades},
    key_context{"journal", "Notes (the journal)", blades_journal_rows,
                card_shell::both, pools},
    key_context{"journal", "Notes (the journal)", blades_journal_rows,
                card_shell::both, champions},
    key_context{"journal", "Notes (the journal)", blades_journal_rows,
                card_shell::both, knights},
    key_context{"journal", "Notes (the journal)", blades_journal_rows,
                card_shell::both, treasures},
    key_context{"journal", "Notes (the journal)", queen_journal_rows,
                card_shell::both, queen},
    key_context{"journal", "Notes (the journal)", blades_journal_rows,
                card_shell::both, gateway},
    key_context{"explore", "Exploring", tithe_explore_rows, card_shell::both,
                tithe},
    key_context{"combat", "Combat", tithe_combat_rows, card_shell::both, tithe},
    key_context{"journal", "Notes (the journal)", tithe_journal_rows,
                card_shell::both, tithe},
    key_context{"desktop", "This window (the desktop host)", desktop_rows,
                card_shell::desktop},
    key_context{"page", "This page", page_rows, card_shell::page},
};

constexpr std::string_view legend =
    "On the screens that use the arrows, the number row does what the "
    "keypad does: 8 2 4 6 are Up Down Left Right, 7 1 are Home End, 9 3 "
    "are PgUp PgDn. No keypad is needed. Where a row below names a seam, "
    "that seam changes it: with modern-controls on, walking is a mode the "
    "party's bar starts with Move and ends with Exit, and the number row's 1 "
    "to 8 pick a party member at the main menu.";

/// A program whose note is not the baseline's: what is true of the keys
/// on every one of its screens at once.
struct program_legend {
  std::string_view program;
  std::string_view text;
};

/// The note of the games that walk in a mode of their own and whose Home and
/// End do nothing by themselves.
constexpr std::string_view own_walk_legend =
    "On the screens that use the arrows, the number row does what the keypad "
    "does: 8 2 4 6 are Up Down Left Right, so no keypad is needed. Home and "
    "End do nothing in this game by themselves; with modern-controls on they "
    "step the party and the lists, as in the other games, and the number "
    "row's 1 to 8 choose a party member at the party menu's Pick Character. "
    "With the journal on, Notes takes Area's place on the party's bar, which "
    "has no room for a word more. A row that names a seam shows only while "
    "that seam is on.";

constexpr std::array legends{
    program_legend{
        .program = blades,
        .text = "On the screens that use the arrows, the number row's 8 2 4 6 "
                "are Up Down Left Right, as the keypad's are, so no keypad is "
                "needed. Home and End do nothing in this game's lists or at "
                "its party menu. With modern-controls on, the number row's 1 "
                "to 8 choose a party member at the party menu's Pick "
                "Character, where the keypad keeps its digits. With the "
                "journal on, Notes takes Area's place on the party's bar, "
                "which has no room for a word more. A row that names a seam "
                "shows only while that seam is on."},
    program_legend{.program = pools, .text = own_walk_legend},
    program_legend{.program = champions, .text = own_walk_legend},
    program_legend{.program = knights, .text = own_walk_legend},
    program_legend{.program = gateway, .text = own_walk_legend},
    program_legend{.program = treasures, .text = own_walk_legend},
    program_legend{
        .program = queen,
        .text = "The arrows, Home, End, PgUp and PgDn are the whole of it: "
                "the number row moves nothing in this game. Every button on "
                "the screen has a white letter, which takes it, and the mouse "
                "takes them too. With modern-controls on, one button is lit "
                "and walking is a mode the party's bar starts with Move and "
                "ends with Exit; the overhead map, Area, gives its place to "
                "it. A row that names a seam shows only while that seam is "
                "on."},
    program_legend{
        .program = tithe,
        .text = "This game's screens name their own keys, so this card has "
                "only what a seam puts on them. A row that names a seam "
                "shows only while that seam is on."},
};

[[nodiscard]] std::string_view shell_word(card_shell shell) {
  switch (shell) {
    case card_shell::both:
      return "both";
    case card_shell::desktop:
      return "desktop";
    case card_shell::page:
      return "page";
  }
  return "both";
}

/// `text` as a JSON string. The suite holds every word of the card to
/// printable ASCII with no quote or backslash, so this escapes nothing
/// today; it still does, so that a word added later cannot break the
/// page's reading before the test says so.
void append_string(std::string& out, std::string_view text) {
  out += '"';
  for (const char c : text) {
    if (c == '"' || c == '\\') {
      out += '\\';
    }
    out += c;
  }
  out += '"';
}

/// The word of the edition an unqualified card is for: the baseline, the
/// first row of the edition table.
[[nodiscard]] std::string baseline_program() {
  return key_card_program(&machine::known_editions().front());
}

[[nodiscard]] std::string build_json() {
  std::string out;
  out += "{\"legend\":";
  append_string(out, legend);
  out += ",\"programs\":[";
  bool first_program = true;
  for (const machine::edition& program : machine::known_editions()) {
    if (!first_program) {
      out += ',';
    }
    first_program = false;
    out += "{\"word\":";
    append_string(out, key_card_program(&program));
    out += ",\"fingerprint\":";
    append_string(out, program.fingerprint);
    out += ",\"legend\":";
    append_string(out, key_card_legend(key_card_program(&program)));
    out += '}';
  }
  out += "],\"contexts\":[";
  bool first_context = true;
  for (const key_context& context : contexts) {
    if (!first_context) {
      out += ',';
    }
    first_context = false;
    out += "{\"id\":";
    append_string(out, context.id);
    out += ",\"title\":";
    append_string(out, context.title);
    out += ",\"shell\":";
    append_string(out, shell_word(context.shell));
    out += ",\"program\":";
    append_string(out, context.program);
    out += ",\"rows\":[";
    bool first_row = true;
    for (const key_row& row : context.rows) {
      if (!first_row) {
        out += ',';
      }
      first_row = false;
      out += "{\"keys\":";
      append_string(out, row.keys);
      out += ",\"does\":";
      append_string(out, row.does);
      out += ",\"seam\":";
      append_string(out, row.seam);
      out += ",\"program\":";
      append_string(out, row.program);
      out += '}';
    }
    out += "]}";
  }
  out += "]}";
  return out;
}

}  // namespace

std::span<const key_context> key_card() { return contexts; }

std::string_view key_card_legend(std::string_view program) {
  for (const program_legend& own : legends) {
    if (own.program == program) {
      return own.text;
    }
  }
  return legend;
}

std::string key_card_program(const machine::edition* program) {
  return program == nullptr ? std::string{} : std::string(program->word);
}

std::vector<key_page> key_card_for(
    card_shell shell, std::string_view program,
    const std::function<bool(std::string_view)>& seam_on) {
  // No program, or one this build does not recognize, is shown the
  // baseline's card: what every card was before a second program had one.
  const std::string baseline = baseline_program();
  const std::string_view running = program.empty() ? baseline : program;
  const auto for_running = [running](std::string_view named) {
    return named.empty() || named == running;
  };
  std::vector<key_page> pages;
  for (const key_context& context : contexts) {
    if (context.shell != card_shell::both && context.shell != shell) {
      continue;
    }
    if (!for_running(context.program)) {
      continue;
    }
    key_page page;
    page.context = &context;
    for (const key_row& row : context.rows) {
      if (for_running(row.program) && (row.seam.empty() || seam_on(row.seam))) {
        page.rows.push_back(&row);
      }
    }
    if (!page.rows.empty()) {
      pages.push_back(std::move(page));
    }
  }
  return pages;
}

std::string_view key_card_json() {
  static const std::string json = build_json();
  return json;
}

}  // namespace amberfolio::host
