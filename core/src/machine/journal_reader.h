// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal reader's own half: what a page of an entry, the listing of
// what the game has cited and the bar under both of them hold, and what a
// key does to them. No address and no byte of any program is in here. What
// watches a program for a citation, puts `Notes` on its party's bar, draws
// what is worked out here on its screen and hands that screen back is each
// engine's own: `seam_journal.cpp` and `seam_dark_queen_journal.cpp`.

#ifndef AMBERFOLIO_MACHINE_JOURNAL_READER_H
#define AMBERFOLIO_MACHINE_JOURNAL_READER_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/mouse.h"
#include "amberfolio/machine/seam.h"

namespace amberfolio::machine {

class machine;

namespace journal_reader {

/// The programs' own character cell, which is what every number below is
/// counted in. A picture is the one thing here that is not on that grid.
constexpr int glyph_rows = 8;
constexpr int glyph_columns = 8;

constexpr std::uint8_t art_ground = 0;

/// **The ramp**: which palette index each of a stored picture's four
/// levels is drawn in (#328).
///
/// A picture crosses as *tone* and never as colour, for the reason
/// `machine/journal.h` gives at length: the drawings are one hue of ink
/// on paper, and the palette the program has installed is a fact about a
/// running machine that an ingestion cannot know. So the choice of index
/// is made here, where the rest of this reader's colours are chosen, and
/// **it is a knob**: changing it re-draws every player's pictures and
/// invalidates nobody's ingestion, which is the same arrangement
/// `explored_reveal_radius` has with the automap's sidecar.
///
/// Ink first, because level zero is the darkest sample and a page is
/// drawn on a *black* ground — so the most ink becomes the brightest
/// index and the paper becomes the ground itself. Four greys of the
/// sixteen: the program's own bright, its grey, its dark grey, and
/// black.
///
/// **Nobody has looked at one of these on a display** (`docs/journal.md`
/// §11.2), and #263 and #299 are two recorded instances of exactly that
/// gap producing the wrong answer twice. This is the first thing to
/// change when somebody does.
constexpr std::array<std::uint8_t, journal_art_levels> art_ramp{15, 7, 8,
                                                                art_ground};
static_assert(art_ramp[journal_art_paper] == art_ground,
              "paper is the page's own ground and is drawn as nothing");

/// The screen, in the character cells the frame drawer counts in: the
/// interior, because **the drawer's border falls outside the rectangle
/// on all four sides**. A box of (left, top, right, bottom) puts its
/// horizontal runs on rows `top - 1` and `bottom + 1` and its two
/// vertical runs in columns `left - 1` and `right + 1`, and the cells
/// named are what is left for a title and for text.
///
/// So the widest a full screen can be is one in and one up from the
/// edges, which is the camp panel's own rectangle in
/// `seam_encamp_fix.cpp` and is where these numbers now come from. The
/// first version of this screen asked for the whole of it — column zero
/// to column `0x27`, and a bottom of `0x17` — and got both of the
/// defects a person looking at it reported:
///
///   * **The corners were busted.** A vertical run in column `-1` or
///     column `0x28` is not clipped: the video window is row-major and
///     eight pixels to a byte, so the byte before a scanline's first is
///     the *previous* scanline's last. The left border came out at the
///     right-hand edge one pixel row high and the right border at the
///     left-hand edge one pixel row low — which is why the two chains
///     were two pixel rows out of phase with each other, and why each
///     showed only one of its two end caps.
///   * **The way out sat on the border.** A bottom of `0x17` puts the
///     lower run on row `0x18`, and row `0x18` is the screen's last —
///     the row every bar in this game is drawn on and the row this
///     screen puts `EXIT` on. One row up is `0x16`, which leaves the
///     border on `0x17` and the whole of the bottom row to the way out.
///
/// The top is row one and not row zero, and that one is not new. The
/// frame puts its title on the box top row itself rather than on the
/// border, so a box that started at zero would have its border above
/// the screen and its title clipped by the edge - which is exactly what
/// the first driven attempt looked like.
constexpr std::uint16_t list_frame_left = 1;
constexpr std::uint16_t list_frame_top = 1;
constexpr std::uint16_t list_frame_right = 0x26;
constexpr std::uint16_t list_frame_bottom = 0x16;

/// Where the rows go. The frame puts its title on the box's first interior
/// row, so the list starts below it.
constexpr std::uint16_t list_first_row = 3;

/// How many of them there are: the box's whole body, every row of it
/// (M5-E4e, #318).
///
/// It was ten, and the reason given was a batch's - twelve calls
/// (`seam.h`), one for the frame and one for the way out, so ten is what
/// is left. That was true of the version that painted this screen in one
/// go and of no version since: `list_rows_per_pass` below is what one
/// batch draws, and `screen_drawn()` is how the next one carries on. So
/// the budget bounds a **pass** and the number of passes is free, which
/// leaves the *box* as the only thing bounding the screen - and the box's
/// body is twenty rows, the same twenty a full-screen page lays its text
/// into (`screen_page.rows`, below, whose expression this is). Ten of
/// them filled and ten empty was a fossil of the old reason.
constexpr unsigned list_rows_visible = list_frame_bottom - list_first_row + 1;
static_assert(list_rows_visible == 20,
              "the listing fills the box it is drawn in");

/// How many screenfuls a log of `rows` lines comes to (M5-E4e, #319).
///
/// **At least one**, because an empty log is still a screen: it says so
/// in a line of its own, and a listing of no pages would have nothing to
/// draw that line on.
[[nodiscard]] constexpr std::size_t list_pages(std::size_t rows) noexcept {
  return rows == 0 ? 1U : ((rows + list_rows_visible - 1U) / list_rows_visible);
}

constexpr std::uint16_t list_name_column = 1;

/// The way out, on the screen's own last row - below the frame, where
/// this game draws every bar it has. It starts at column zero and spans
/// the row, because clearing the bar it covers is its second job.
constexpr std::uint16_t list_exit_row = 0x18;
constexpr std::uint16_t list_exit_column = 0;
constexpr std::size_t list_row_cells = 40;

/// The three words on it, in order, and the whole of its geometry
/// (M5-E4f, #317; #329).
///
/// The bar is built from this table rather than from a literal, so the
/// column each initial is drawn at is derived from the words in front of
/// it instead of counted by hand - `NEXT PREV EXIT`, flush from column
/// zero with **one** space between, which is what every bar this program
/// draws does.
///
/// The fourth is on the listing of a program whose party has a list of
/// items of its own to look at, and only while it has one
/// (`journal_state::lists_items()`). It stands before the way out.
constexpr std::array<std::string_view, 4> bar_words{"NEXT", "PREV", "EXIT",
                                                    "INV"};
constexpr std::uint8_t bar_word_exit = 2;
constexpr std::uint8_t bar_word_items = 3;

/// Which of `bar_words` are on the bar for a given screenful, in the
/// order they stand on it - a fixed capacity, because this program is
/// freestanding: nothing under `core/` reaches for a heap.
///
/// **`id` is each word's place in `bar_words`**, which is what the
/// highlight is kept as (`journal_state::bar_word()`, #471): a word
/// dropped from a screenful's bar does not renumber the ones after it.
struct bar_word_set {
  std::array<std::string_view, bar_words.size()> word{};
  std::array<std::uint8_t, bar_words.size()> id{};
  std::size_t count = 0;
};

/// The rule #341 and #342 asked for, read off the same two numbers the
/// `n/m` label already reads: `NEXT` when there is a screenful after this
/// one, `PREV` when there is one before it, and `EXIT` always, because
/// there is always a way out. Dropping a word here is not dropping a
/// slice of `bar_words` - a first page of several has `NEXT` and `EXIT`
/// but not `PREV`, which sits between them in the table - so this builds
/// its own short list rather than slicing the long one.
///
/// **Called once a screenful, and the result handed to both
/// `screen_bar()` and `draw_the_bar()`.** They used to walk `bar_words`
/// each on its own account; two tellings of the same rule is exactly how
/// the words on the row and the white initials painted over it could end
/// up disagreeing about what the row holds. One telling, read twice,
/// cannot drift from itself.
[[nodiscard]] constexpr bar_word_set active_bar_words(
    unsigned page, unsigned pages, bool items = false) noexcept {
  bar_word_set words;
  const auto add = [&words](std::uint8_t which) noexcept {
    words.id[words.count] = which;
    words.word[words.count++] = bar_words[which];
  };
  if (page + 1U < pages) {
    add(0);  // NEXT
  }
  if (page > 0) {
    add(1);  // PREV
  }
  if (items) {
    add(bar_word_items);
  }
  add(bar_word_exit);  // always a way out
  return words;
}

/// Where the right-hand column starts: far enough over that the
/// longest caption and number cannot reach it.
constexpr std::uint16_t list_when_column = 0x19;

/// How wide a page is, and how many lines of it there are.
///
/// **One shape** (#346). There were two — the roster-sized panel a
/// citation opened in and the full screen the `Notes` listing takes —
/// and a citation opens nothing now, so the wrap has one width and one
/// depth to work to and nothing below has a shape handed to it.
struct page_shape {
  int columns;
  int rows;
};

/// **Derived from the listing's frame rather than restated**: the
/// interior is what the frame drawer leaves, and the body begins below
/// the row the frame writes its title on. A page and the listing are the
/// same box with different things in it, so a number that moved for one
/// and not the other would be a defect nobody would see until a person
/// looked at the screen.
constexpr page_shape screen_page{
    .columns = list_frame_right - list_frame_left + 1,
    .rows = list_frame_bottom - list_first_row + 1};

static_assert(screen_page.columns == 38,
              "the screen's interior is thirty-eight glyphs wide");
static_assert(screen_page.rows == 20, "and twenty rows of it are the body");

/// **And the same box in pixels, which is what a picture is reduced to**
/// (#328). `journal_art_width`/`_height` are declared in `journal.h`
/// because a host reduces to them at ingestion, long before there is a
/// machine; they are held against the frame *here*, because this file is
/// the only thing that knows what the frame does. A host that reduced to
/// a shape this screen had no room for would produce a store nobody
/// could draw, and the store outlives the build that wrote it.
static_assert(journal_art_width ==
                  static_cast<unsigned>(screen_page.columns * glyph_columns),
              "a picture is as wide as the page's interior");
static_assert(journal_art_height ==
                  static_cast<unsigned>(screen_page.rows * glyph_rows),
              "and as deep");

/// Where that box begins on the 320x200 screen, in pixels: the interior
/// of the frame, which starts one cell in and below the row the frame
/// writes its title on. The same two numbers the rows are drawn at, in
/// pixels rather than character cells, because a picture is not on the
/// character grid and everything else here is.
constexpr int art_screen_x = list_frame_left * glyph_columns;
constexpr int art_screen_y = list_first_row * glyph_rows;
static_assert(art_screen_x == 8 && art_screen_y == 24,
              "the page's interior begins at (8, 24)");

/// How many rows one laid-out page is sized to hold.
constexpr int reader_max_body_rows = screen_page.rows;

/// The widest a laid-out row can be.
constexpr std::size_t page_line_max =
    static_cast<std::size_t>(screen_page.columns);

/// One laid-out row.
///
/// **Owned, rather than a view into the entry's own text** — which is
/// what it was until the reflow below (#316). A row is now assembled out
/// of pieces that are not side by side in the store: two of the scan's
/// own lines joined by a space, and the two halves of a word the
/// typesetter hyphenated across a line break joined by nothing at all.
/// Neither of those is a substring of anything, so neither can be a view
/// of one.
///
/// It converts to a `std::string_view` implicitly because every consumer
/// of a row wants one and not one of them cares where the bytes live.
struct page_line {
  std::array<char, page_line_max> ch{};
  unsigned length{};

  [[nodiscard]] std::size_t size() const noexcept { return length; }
  [[nodiscard]] bool empty() const noexcept { return length == 0; }
  void clear() noexcept { length = 0; }
  void add(char one) noexcept {
    if (length < ch.size()) {
      ch[length++] = one;
    }
  }
  void add(std::string_view more) noexcept {
    for (const char one : more) {
      add(one);
    }
  }
  [[nodiscard]] operator std::string_view() const noexcept {
    return {ch.data(), length};
  }
};

/// One page of wrapped text: up to the shape's rows of lines, where the
/// text after them begins, and whether there is any.
struct page_layout {
  std::array<page_line, reader_max_body_rows> line{};
  unsigned lines{};
  std::size_t next{};
  bool more{false};
};

/// Where page `wanted` begins, and how many pages there turn out to be.
struct page_walk {
  std::size_t start{};
  unsigned count{1};
};

/// How many pages an entry has, and where its pictures start (#328).
///
/// **A picture is a page of the entry, after its text pages, in printed
/// order.** The caption is the text and the drawing follows it on the
/// printed page, so `NEXT` walks from the caption into the picture and
/// `PREV` walks back — no new key, no new mode, and the paging #319 built
/// already says which page a reader is on.
///
/// A refusal is one page too. It has to be, because an entry can be a
/// drawing with pictures and *no* text — a picture is reduced whether or
/// not an OCR engine was installed, since a drawing has no words in it
/// (`docs/journal.md` §11.4) — and a reader that made the refusal the
/// whole entry would show `NOTHING WAS READ` over a picture it was
/// holding.
struct reader_pages {
  /// Pages of the entry's own text, or the one page a refusal is.
  unsigned text{1};
  /// Pictures after them, as the last callout said the entry has.
  unsigned art{0};

  [[nodiscard]] unsigned total() const noexcept { return text + art; }
};

/// What the reader calls each of the journal's sections.
///
/// Separate from `machine::journal_kind_name()`, which is the lower-case
/// token a store file and a log line use. This is a *caption*: upper case
/// because that is the case the program's font is legible in, and short
/// enough that it and its section's own numbering fit the prompt's
/// twenty-two columns — the longest this edition can print is
/// `PROCLAMATION CCXIV`, which does, with four to spare
/// (`machine::journal_number_as_printed`).
[[nodiscard]] constexpr std::string_view reader_word(
    journal_kind which) noexcept {
  switch (which) {
    case journal_kind::entry:
      return "ENTRY";
    case journal_kind::tale:
      return "TALE";
    case journal_kind::proclamation:
      return "PROCLAMATION";
  }
  return "ENTRY";
}

/// A line for the journal's own screen, as a Pascal string.
///
/// Wider than `label` because a full screen is wider than the prompt's
/// panel, and length-prefixed because that is what the program's own
/// string drawer takes. Every character in it is this file's own: the section's caption,
/// a number, and a date this project computed. Never a word of the
/// program's.
class list_line {
 public:
  void add(std::string_view what) noexcept {
    for (const char ch : what) {
      if (length_ + 1 < text_.size()) {
        text_[++length_] = static_cast<std::uint8_t>(ch);
      }
    }
  }

  /// A number, optionally padded with leading zeroes - which is what a
  /// clock wants and a section number does not.
  void add(unsigned value, unsigned width = 0) noexcept {
    std::array<char, 5> digits{};
    std::size_t count = 0;
    do {
      digits[count++] = static_cast<char>('0' + (value % 10U));
      value /= 10U;
    } while (value != 0 && count < digits.size());
    while (count < width) {
      digits[count++] = '0';
    }
    while (count > 0) {
      if (length_ + 1 < text_.size()) {
        text_[++length_] = static_cast<std::uint8_t>(digits[--count]);
      } else {
        --count;
      }
    }
  }

  /// Spaces out to `column`, so a line can carry its own right-hand
  /// column instead of costing a second call. A batch may queue twelve
  /// (`seam.h`), and a list that spent two on every row would run out
  /// halfway down itself - which is exactly what it did before this.
  void pad_to(std::size_t column) noexcept {
    while (length_ < column && length_ + 1 < text_.size()) {
      text_[++length_] = ' ';
    }
  }

  [[nodiscard]] std::size_t size() const noexcept { return length_; }

  [[nodiscard]] std::span<const std::uint8_t> bytes() noexcept {
    text_[0] = static_cast<std::uint8_t>(length_);
    return {text_.data(), length_ + 1};
  }

 private:
  std::array<std::uint8_t, 41> text_{};
  std::size_t length_{};
};

/// What the reader says instead of a page when the host had nothing.
/// Two short lines, this file's own words, and the second is what a
/// player would do about it.
struct refusal {
  std::string_view first;
  std::string_view second;
};

/// What a page says instead of a picture when the host had the count and
/// not the picture — a store with a record missing, or one written by a
/// build that could not make one.
constexpr refusal art_refusal{.first = "THE PICTURE", .second = "IS NOT HERE"};

/// What the keystroke at the head of the buffer is, to this seam.
enum class claimable : std::uint8_t {
  /// Somebody else's key. Every key is this one, nearly always.
  none,
  /// Escape: put it away, from wherever it is.
  close,
  /// Backspace: a screenful back.
  back,
  /// Return: open the entry the listing's cursor is on.
  accept,
  /// A step up or down the list (M5-E4b, #222). The numpad keys the game
  /// moves the party with, taken only while the list is the thing on the
  /// screen - the same modal claim the reader's other keys make.
  step_back,
  step_forward,
  /// Left and Right, and Return on a page, with `modern-controls` on
  /// (#471): step the highlight of the reader's own bar, and take the
  /// highlighted command. The bar is the reader's and not the program's, so
  /// the program's menu-bar routine never sees these keys and the seam's
  /// point there cannot answer them.
  bar_left,
  bar_right,
  bar_take,
  /// A screenful forward or back (M5-E4e, #319), on whichever of the two
  /// paged things is up: the log's own listing, or an entry drawn on the
  /// whole screen. `NEXT` and `PREV` on the bar both of them carry, and
  /// they stop at the ends rather than wrapping.
  page_next,
  page_prev,
  /// Anything else, while the list has the whole screen: taken and
  /// dropped.
  ///
  /// The list is the only thing this seam draws that covers the program's
  /// own screen, and the program's own command bar goes on being live
  /// underneath it - the menu-bar routine is sitting in its key loop the
  /// whole time. Every key this seam did not want therefore *acted*, on a
  /// screen the player could not see: a letter picked a command off the
  /// bar the list was drawn over, and an arrow walked the party. Worse, it
  /// showed: the loop repaints its status line every time round and the
  /// bar routine repaints its bar, so the program drew its own screen back
  /// over the list a piece at a time and left something that looked like a
  /// corrupted game rather than a journal.
  ///
  /// So while the list is up, no keystroke reaches the program at all.
  /// That is a wider claim than any other this seam makes, and it is
  /// earned by every screen that covers the bar: opened deliberately from
  /// the party's own bar, covering everything, with its own way out. The
  /// prompt's panel makes no such claim, and the file's header says why.
  swallow,
};

/// A page's footer as `screen_bar()` drew it, and the words it drew it
/// with - the pair `draw_the_bar()` needs so that it paints the initials
/// over the same words the line carries rather than asking `bar_words`
/// the question a second time (#341, #342).
struct page_footer_bar {
  bar_word_set words;
  list_line line;
};

/// One page of `text`, from the character at `start`.
[[nodiscard]] page_layout lay_out(std::string_view text, std::size_t start);

/// How many pages `text` comes to, and where page `wanted` begins.
[[nodiscard]] page_walk walk_pages(std::string_view text, unsigned wanted);

/// How many pages the entry that is up has.
[[nodiscard]] reader_pages count_pages(const journal_state& state);

/// One line of the listing: the unread mark, the section's word and its
/// number.
[[nodiscard]] list_line list_row_text(const journal_seen_row& row);

/// The moment that line was cited, in the listing's right-hand column.
void list_row_when(const journal_seen_row& row, list_line& line);

/// What a page says in the place of an entry that did not come.
[[nodiscard]] refusal refusal_for(journal_delivery why) noexcept;

/// Whether the buffer holds the entry's picture `nth`.
[[nodiscard]] bool art_is_here(const journal_state& state,
                               unsigned nth) noexcept;

/// Whether that picture has been asked for and answered, either way.
[[nodiscard]] bool art_was_asked(const journal_state& state,
                                 unsigned nth) noexcept;

/// What `key` is to the reader while `mode` is up. `bar_keys` is whether
/// Left, Right and Return work the reader's own bar (`modern-controls`).
[[nodiscard]] claimable claimable_of(std::uint16_t key,
                                     journal_reader_mode mode,
                                     bool bar_keys) noexcept;

/// The bar under a screenful: its words, and which page this is.
[[nodiscard]] list_line screen_bar(const bar_word_set& words, unsigned page,
                                   unsigned pages, bool truncated);

/// Whether the bar's highlight is what Return takes right now.
[[nodiscard]] bool bar_is_taken_up(const journal_state& state);

/// Which word of `words` the highlight is on.
[[nodiscard]] std::size_t lit_word(const bar_word_set& words,
                                   std::uint8_t kept) noexcept;

/// A page's title.
[[nodiscard]] list_line page_title(const journal_state& state);

/// Where a line of `width` cells goes to be centred on a page.
[[nodiscard]] std::uint16_t page_centred_column(std::size_t width);

/// A page's bar.
[[nodiscard]] page_footer_bar page_footer(unsigned page, unsigned pages,
                                          bool more, bool truncated);

/// The log may have changed; a host may want to write it down.
void tell_the_host_the_log_moved(machine& box, seam_context& ctx);

/// Ask the host for an entry and its first picture.
void request(machine& box, seam_context& ctx, journal_citation what);

/// The words on the bar as things stand this instant.
[[nodiscard]] bar_word_set bar_words_now(const journal_state& state);

/// Make sure the buffer holds the picture the page that is up wants.
void fetch_art_if_wanted(machine& box, seam_context& ctx);

/// What came of a key.
enum class key_result : std::uint8_t {
  /// Whatever there was to do is done.
  done,
  /// The reader is to be put away (`put_away()`).
  close,
  /// And the party's own list of items opened in its place.
  items,
};

/// Do what `which` asks of the reader. The screen catches up at its next
/// draw, by `drawing_signature()`.
[[nodiscard]] key_result act_on(machine& box, seam_context& ctx,
                                claimable which, bool bar_keys);

/// Do what a click asks of it, on a screen drawn on the character grid with
/// its bar on the last row (#709): a word of the bar is its letter, a line
/// of the listing is opened, and the right button is Escape. A click
/// anywhere else is taken and nothing happens, as with a key.
[[nodiscard]] key_result act_on_click(machine& box, seam_context& ctx,
                                      const mouse_press& press, bool bar_keys);

/// Close what is up. True when it was on the screen, whole or in part, and
/// the caller owes the program its own screen back; false when there is
/// nothing to give back, which includes a page the listing opened, whose
/// screen the listing takes over.
[[nodiscard]] bool put_away(journal_state& state);

/// Everything the reader's screen is drawn from, as one number that is never
/// zero.
[[nodiscard]] std::uint32_t drawing_signature(const journal_state& state);

/// The palette index of a page's picture at a pixel of its box.
[[nodiscard]] std::uint8_t art_colour(const journal_state& state, unsigned x,
                                      unsigned y);

}  // namespace journal_reader
}  // namespace amberfolio::machine

#endif  // AMBERFOLIO_MACHINE_JOURNAL_READER_H
