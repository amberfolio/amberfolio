// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal reader's own half (`journal_reader.h`).

#include "journal_reader.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/mouse.h"
#include "amberfolio/machine/seam.h"

namespace amberfolio::machine::journal_reader {
namespace {

/// How many pages of one entry the reader will count to.
///
/// **Not derived from a full page**, which is why it did not move when a
/// page grew from 264 characters to 760 (#305) or when the smaller shape
/// went (#346). What it bounds is the *walk* over a four-kilobyte buffer,
/// and the fewest characters a page can hold is one to a line — twenty of
/// them — so the walk's real worst case is 205 pages, which is not a
/// number a reader would ever count to. Sixty-four is past any entry a
/// printed journal holds and stops a pathological buffer from being
/// walked for ever.
constexpr unsigned reader_max_pages = 64;

[[nodiscard]] constexpr bool is_space(char ch) noexcept {
  return ch == ' ' || ch == '\t' || ch == '\r';
}

/// The most characters one word of the reflowed text runs to.
///
/// Twice the widest row, and both bounds on it are real. It has to be at
/// least a row wide or a word could never fill one; and it has to be
/// small enough that a word always fits on a page that *starts* empty,
/// because a word that can never be placed is a walk that stands still.
/// Twice thirty-eight is two rows of a page twenty rows deep. A run
/// longer than this is cut here and what is left of it is the next word —
/// which is what the wrap already did at the right-hand edge.
constexpr std::size_t page_word_max = 2 * page_line_max;
static_assert(page_word_max <= static_cast<std::size_t>(screen_page.columns) *
                                   static_cast<std::size_t>(screen_page.rows),
              "a word has to fit on an empty page");

/// What the stored text reads as once its line breaks are read the way an
/// OCR engine meant them (#316).
enum class token_kind : std::uint8_t {
  end,        ///< nothing but whitespace between here and the end
  paragraph,  ///< a blank line, which is the one break the wrap honours
  word,       ///< a run of characters, perhaps rejoined across a hyphen
};

struct token {
  token_kind kind{token_kind::end};
  std::size_t next{};  ///< where the scan for the token after it begins
  unsigned length{};   ///< how much of `into` a word filled
};

/// Whether a character is one a typesetter's break hyphen may sit between.
///
/// Checked on **both** sides before two fragments are joined, because the
/// join is a guess and this is the cheap half of narrowing it. What it
/// cannot tell apart is `WITH-` (a word broken across a column) from
/// `WELL-` (a compound that happened to break there); nothing short of a
/// dictionary can. What it does rule out is the dash on a line of its
/// own, and the `-` an engine reads off a rule or a fold — either of
/// which would otherwise swallow the word after it.
[[nodiscard]] constexpr bool hyphen_may_join(char ch) noexcept {
  return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
         (ch >= '0' && ch <= '9');
}

/// The next token at or after `from`, with a word's characters written
/// into `into`.
[[nodiscard]] token next_token(std::string_view text, std::size_t from,
                               std::span<char> into) noexcept {
  token out;

  // The whitespace first, counting the line breaks in it: **one** is the
  // end of a printed line and reads as a space, **two or more** is a
  // blank line and reads as a paragraph break.
  std::size_t p = from;
  unsigned breaks = 0;
  while (p < text.size() && (is_space(text[p]) || text[p] == '\n')) {
    breaks += static_cast<unsigned>(text[p] == '\n');
    ++p;
  }
  if (p >= text.size()) {
    out.next = text.size();
    return out;
  }
  if (breaks >= 2) {
    out.kind = token_kind::paragraph;
    out.next = p;
    return out;
  }

  out.kind = token_kind::word;
  std::size_t len = 0;
  for (;;) {
    while (p < text.size() && !is_space(text[p]) && text[p] != '\n' &&
           len < into.size()) {
      into[len++] = text[p++];
    }
    out.next = p;
    if (len >= into.size()) {
      break;  // cut at the buffer; the rest of the run is the next word
    }

    // Hyphenated across the scan's own line break? Only when the run ends
    // on a hyphen with a letter before it, exactly one newline follows,
    // and a letter follows that.
    if (len < 2 || into[len - 1] != '-' || !hyphen_may_join(into[len - 2])) {
      break;
    }
    std::size_t look = p;
    unsigned over = 0;
    while (look < text.size() && (is_space(text[look]) || text[look] == '\n')) {
      over += static_cast<unsigned>(text[look] == '\n');
      ++look;
    }
    if (over != 1 || look >= text.size() || !hyphen_may_join(text[look])) {
      break;
    }
    --len;  // the hyphen belonged to the printed column, not to the word
    p = look;
  }
  out.length = static_cast<unsigned>(len);
  return out;
}

/// Which picture a callout is about, as the two questions the reader
/// asks of the buffer (#328).
///
/// The pair as well as the number, because tale 4 and entry 4 are two
/// documents and both may have art: a reader that checked only which
/// picture would draw the tale's map on the entry's page for as long as
/// it took the callout to come back.
[[nodiscard]] bool art_names(const journal_state& state,
                             unsigned nth) noexcept {
  return state.art_of() == state.entry() && state.art_nth() == nth;
}

/// Up and down the list: the numpad's own eight and two, and the cursor
/// pad's arrows at the scan codes the same keys send with NumLock off.
/// Both spellings, because a player has both keys and the program reads
/// whichever the BIOS gave it.
constexpr std::uint8_t key_step_back_char = '8';
constexpr std::uint8_t key_step_forward_char = '2';
constexpr std::uint8_t key_step_back_scan = 0x48;
constexpr std::uint8_t key_step_forward_scan = 0x50;

/// The letters the two screenful-sized things this seam draws are paged
/// by (M5-E4e, #319): `N` for the next page and `P` for the one before
/// it, in both the cases a player's keyboard sends.
///
/// **They cost this seam no new claim.** The listing and a full-screen
/// page already take every keystroke there is while they are up, for the
/// reason `claimable::swallow` gives, so `N` and `P` were being taken and
/// dropped before this and are taken and acted on after it. Nothing else
/// on this machine sees a key it would have seen, which is why paging
/// needed no argument about which letters were free - the argument the
/// `Notes` splice had to make (#221) is about a bar the *program* is
/// reading, and neither of these screens is one.
constexpr std::uint8_t key_next_upper = 'N';
constexpr std::uint8_t key_next_lower = 'n';
constexpr std::uint8_t key_prev_upper = 'P';
constexpr std::uint8_t key_prev_lower = 'p';

/// The letter the way out is named after, in both the cases a player's
/// keyboard sends. The screen says `EXIT`, and the letter of a word on a
/// bar is how every way out of every screen in this game is taken - so it
/// has to be one here too, and a player who reads the screen must not
/// have to guess at Escape. Since #317 it is the third word on both of
/// the full-screen shapes' bars rather than the only one on the
/// listing's.
constexpr std::uint8_t key_exit_upper = 'E';
constexpr std::uint8_t key_exit_lower = 'e';
constexpr std::uint16_t key_escape = 0x011B;
constexpr std::uint16_t key_backspace = 0x0E08;
constexpr std::uint16_t key_return = 0x1C0D;

/// Left and Right, as INT 16h hands them over, and the keys `modern-controls`
/// gives them to (#471).
constexpr std::uint16_t key_left = 0x4B00;
constexpr std::uint16_t key_right = 0x4D00;

/// The three words a screenful-sized reader carries on its bar, as
/// keystrokes (#317, #319). `none` for anything else, so a caller can go
/// on to whatever it does with a key it did not recognise.
///
/// Shared by the listing and a full-screen page because the two bars say
/// the same three words and mean the same three things by them - the only
/// difference is what a page *is* on each screen.
[[nodiscard]] claimable paging_key(std::uint16_t key) noexcept {
  const auto character = static_cast<std::uint8_t>(key & 0xFFU);
  if (character == key_next_upper || character == key_next_lower) {
    return claimable::page_next;
  }
  if (character == key_prev_upper || character == key_prev_lower) {
    return claimable::page_prev;
  }
  if (character == key_exit_upper || character == key_exit_lower) {
    return claimable::close;
  }
  return claimable::none;
}

}  // namespace

/// Greedy word wrap from `start`, at most one page of it.
///
/// **The scan's line breaks are not the page's** (#316), and the comment
/// that used to stand here said the opposite: it read a single newline as
/// the end of a line. An OCR engine emits one newline per *printed* line,
/// so honouring one drew the sixty-odd character column of a player's own
/// journal into a page twenty-two or thirty-eight wide and threw a third
/// of every row away — and re-hyphenated `WITH-` / `IN` in the middle of
/// a row that had room for the whole word.
///
/// So the rule is the one an engine's output actually carries: a single
/// newline is a **space**; a blank line — two or more newlines in a row —
/// is a **paragraph break** and gets one blank row, however many blank
/// lines there were; and a line ending in a hyphen **joins** to the word
/// after it with the hyphen dropped.
///
/// The de-hyphenation is a guess, and it is made *here* rather than at
/// ingestion for that reason: the store keeps what the engine read, so a
/// player proof-reading their own transcription still sees the lines the
/// engine saw, a correction is written against those lines, and a better
/// rule later needs no re-ingestion. `next_token()` holds the guess and
/// `hyphen_may_join()` is what narrows it.
///
/// What has not changed: it breaks at spaces, and a word longer than the
/// shape is wide is broken where it runs out of columns, because a word
/// that cannot fit has to go somewhere and dropping it would be losing
/// the player's own text.
page_layout lay_out(std::string_view text, std::size_t start) {
  page_layout page;
  constexpr auto rows = static_cast<unsigned>(screen_page.rows);
  constexpr auto columns = static_cast<std::size_t>(screen_page.columns);
  std::array<char, page_word_max> word{};

  // Three positions, and the distance between them is what keeps a page
  // resumable now that a row is assembled rather than pointed at: `scan`
  // is where the reading is, `current` is a row being filled that no page
  // holds yet, and `committed` is the end of the last word that reached a
  // row — the only offset the *next* page may be started from.
  std::size_t scan = std::min(start, text.size());
  std::size_t committed = scan;
  std::size_t current_end = scan;
  page_line current;

  const auto flush = [&]() {
    page.line[page.lines++] = current;
    committed = current_end;
    current.clear();
  };

  while (page.lines < rows) {
    const token piece = next_token(text, scan, word);
    if (piece.kind == token_kind::end) {
      break;
    }

    if (piece.kind == token_kind::paragraph) {
      if (current.empty() && page.lines == 0) {
        // A page never opens on a blank row: the break between two pages
        // is already a break, and a row spent saying so is a row of the
        // player's own text not shown.
        scan = piece.next;
        committed = piece.next;
        current_end = piece.next;
        continue;
      }
      if (!current.empty()) {
        flush();
      }
      if (page.lines >= rows) {
        break;
      }
      page.line[page.lines++] = page_line{};
      committed = piece.next;
      current_end = piece.next;
      scan = piece.next;
      continue;
    }

    const std::string_view one{word.data(), piece.length};
    if (one.size() > columns) {
      // Longer than a row. It takes rows of its own, and it takes all of
      // them on one page: the offset a page resumes from can name the
      // start of a word but never the middle of one this file assembled
      // rather than found.
      if (!current.empty()) {
        flush();
      }
      const auto needs =
          static_cast<unsigned>((one.size() + columns - 1) / columns);
      if (page.lines + needs > rows) {
        break;  // it goes on the next page, which starts empty and holds it
      }
      for (std::size_t at = 0; at < one.size(); at += columns) {
        page_line row;
        row.add(one.substr(at, columns));
        page.line[page.lines++] = row;
      }
      committed = piece.next;
      current_end = piece.next;
      scan = piece.next;
      continue;
    }

    if (current.empty()) {
      current.add(one);
    } else if (current.size() + 1 + one.size() <= columns) {
      current.add(' ');
      current.add(one);
    } else {
      flush();
      if (page.lines >= rows) {
        break;  // the word is unplaced, and `committed` is behind it
      }
      current.add(one);
    }
    current_end = piece.next;
    scan = piece.next;
  }

  if (!current.empty() && page.lines < rows) {
    flush();
  }

  std::size_t p = committed;
  while (p < text.size() && (is_space(text[p]) || text[p] == '\n')) {
    ++p;
  }
  page.next = p;
  page.more = p < text.size();
  return page;
}

page_walk walk_pages(std::string_view text, unsigned wanted) {
  page_walk walk;
  std::size_t at_byte = 0;
  std::size_t last_start = 0;
  unsigned page = 0;
  bool found = false;
  for (;;) {
    if (page == wanted) {
      walk.start = at_byte;
      found = true;
    }
    last_start = at_byte;
    const page_layout laid = lay_out(text, at_byte);
    if (!laid.more || page + 1 >= reader_max_pages) {
      walk.count = page + 1;
      break;
    }
    at_byte = laid.next;
    ++page;
  }
  if (!found) {
    // Asked for a page past the end — which the reader does not do, but a
    // shorter entry delivered under an older page number would. The last
    // page is the honest answer.
    walk.start = last_start;
  }
  return walk;
}

reader_pages count_pages(const journal_state& state) {
  reader_pages pages;
  pages.text = state.delivery() == journal_delivery::ready
                   ? walk_pages(state.text(), 0).count
                   : 1;
  pages.art = state.art_count();
  return pages;
}

/// One line of the log, as the screen shows it.
list_line list_row_text(const journal_seen_row& row) {
  list_line line;
  // The unread mark, and a space where it is not - so the words line up
  // whether or not a line has one. Which line the cursor is on is said in
  // colour instead, the way the program says it on its own menus.
  line.add(row.read ? "  " : "* ");
  line.add(reader_word(row.what.kind));
  line.add(" ");
  line.add(journal_number_as_printed(row.what.kind, row.what.number).view());
  return line;
}

/// The moment it was cited, onto the end of the line it belongs to.
void list_row_when(const journal_seen_row& row, list_line& line) {
  line.add(row.month, 2);
  line.add("-");
  line.add(row.day, 2);
  line.add("  ");
  line.add(row.hour, 2);
  line.add(":");
  line.add(row.minute, 2);
}

refusal refusal_for(journal_delivery why) noexcept {
  switch (why) {
    case journal_delivery::no_host:
    case journal_delivery::no_journal:
      return {.first = "NO JOURNAL", .second = "HAS BEEN READ"};
    case journal_delivery::no_entry:
      return {.first = "NO SUCH ENTRY", .second = "IN THIS JOURNAL"};
    case journal_delivery::no_text:
      return {.first = "NOTHING WAS READ", .second = "FROM THAT ENTRY"};
    case journal_delivery::none:
    case journal_delivery::ready:
      break;
  }
  return {.first = {}, .second = {}};
}

/// Whether the buffer is holding that picture — what the drawing asks.
bool art_is_here(const journal_state& state, unsigned nth) noexcept {
  return state.art_ready() && art_names(state, nth);
}

/// Whether a callout for it has already come back, with or without a
/// picture — what the *fetch* asks, and the difference matters: a host
/// that has the count and not the record would otherwise be asked again
/// on every arrival, for as long as the page was up.
bool art_was_asked(const journal_state& state, unsigned nth) noexcept {
  return state.art_answered() && art_names(state, nth);
}

claimable claimable_of(std::uint16_t key, journal_reader_mode mode,
                       bool bar_keys) noexcept {
  if (mode == journal_reader_mode::closed) {
    // **With the reader down this seam claims nothing at all** (#346).
    // There was a key here, F1, and it was this seam's on every screen
    // that had a party roster; the reader is opened by the `Notes`
    // command on the party's own bar now and by nothing else, so the
    // whole of what is claimed is the modal claim below, and it lasts
    // exactly as long as the reader is the thing on the screen.
    return claimable::none;
  }
  if (key == key_escape) {
    return claimable::close;
  }
  if (key == key_backspace) {
    return claimable::back;
  }
  if (bar_keys && (key == key_left || key == key_right)) {
    return key == key_left ? claimable::bar_left : claimable::bar_right;
  }
  if (mode == journal_reader_mode::listing) {
    if (key == key_return) {
      // The listing's Return is the row's, and `handle_keys()` hands it to
      // the bar instead when the bar has been taken up (#471).
      return claimable::accept;
    }
    // The keys the game itself moves the party with, on the numpad and on
    // the cursor pad, taken only while the list is up. A player who is
    // looking at a list expects up and down to move in it - and since
    // #319 they move it a row at a time *within* a screenful, which is
    // what stops them being a scroll.
    const auto character = static_cast<std::uint8_t>(key & 0xFFU);
    const auto scan = static_cast<std::uint8_t>(key >> 8U);
    if (character == key_step_back_char ||
        (character == 0 && scan == key_step_back_scan)) {
      return claimable::step_back;
    }
    if (character == key_step_forward_char ||
        (character == 0 && scan == key_step_forward_scan)) {
      return claimable::step_forward;
    }
    // The three words on its own bar, by their first letters, which is
    // how every screen in this game is driven (#317).
    if (const claimable paged = paging_key(key); paged != claimable::none) {
      return paged;
    }
    // And nothing else gets past. See `claimable::swallow`.
    return claimable::swallow;
  }
  if (mode == journal_reader_mode::showing) {
    // **A page swallows everything else**, for the listing's own reason
    // and not for a new one: the party's own command-bar routine is live
    // underneath it — that is *why* it may be a full screen (`journal.h`'s
    // `bar_live()`) — so a key this seam left alone would pick a command,
    // or walk the party, on a screen nobody can see, and the loop would
    // paint its bar and its status line back over the page to prove it.
    // That is #230, exactly.
    //
    if (bar_keys && key == key_return) {
      return claimable::bar_take;
    }
    if (const claimable paged = paging_key(key); paged != claimable::none) {
      return paged;
    }
    return claimable::swallow;
  }
  return claimable::none;
}

/// The reader's own command bar (M5-E4f, #317).
///
/// **Three words and their first letters**, which is the only way this
/// game is driven: every screen it has puts words on a row and takes the
/// word's initial - `EXIT`, `LOOK`, `ENCAMP`, `AREA` - and the two
/// commands this enhancement had already added were spliced onto the
/// program's own bars precisely so that they would look like the rest
/// (`Notes`, #221; `FIX`, `seam_encamp_fix.cpp`). The reader was the one
/// place that did not follow: it named the keys it wanted pressed, which
/// is not something this program has ever asked anybody to read.
///
/// **The same bar on both screens**, the log's listing and a page of an
/// entry, because on both of them the three words mean the same three
/// things - the next screenful, the one before it, and the way out. Where
/// they differ is only what a screenful *is*.
///
/// The prompt's panel spells no keys at all (`render_prompt()`), and that
/// is a fact about the screen rather than an oversight: a panel is drawn
/// beside the program's own live command bar, so `E`, `N` and `P` there
/// are the *program's* letters and taking them would pick commands off a
/// bar the player can still see. Only a screen that covers that bar may
/// spell its keys as words.
///
/// **Padded across all forty cells and drawn from column zero**, which is
/// not decoration. The frame's lower border stops at row `0x17` (above),
/// so row `0x18` is not painted by the box - and what is on it is the
/// adventuring screen's own command bar, which this screen is opened
/// from. The program's string drawer paints a cell rather than only its
/// lit pixels, so a line of spaces is the clear, and it costs no extra
/// call.
///
/// **Flush left and spaced one** (#329), which is what the program's own
/// bars are and what this one was not: it was indented by one and spaced
/// by three, so it did not line up with the bar it covers and did not
/// read as a bar this game drew. `ITEMS: BUY NEXT PREV EXIT` is the
/// program's own shop bar (`docs/playable.md`), and single spaces are its
/// rule as much as they are the party bar's.
///
/// **A dead command is not on the bar at all** (#341, #342): `NEXT` on
/// the last screenful and `PREV` on the first are keys that do nothing,
/// and a bar that named them anyway would be lying about what a player
/// can do next. `active_bar_words()` decides which of `bar_words` this
/// screenful gets; this only ever draws what it is handed.
///
/// **The words close up rather than holding their columns.** A `PREV`
/// dropped from the front leaves `EXIT` sitting where `PREV` was, not
/// where `EXIT` always sits - which is what the program's own bars do
/// (the shop bar above loses `BUY` once the pack is empty, and `ITEMS:`
/// closes up to meet `NEXT`), and a bar with a gap in the middle of it
/// would be the one bar in the game that did not look like the rest.
///
/// The `n/m` after the words is a label and not a command, so it goes
/// after them and only when there is more than one page - six spaces
/// clear of whichever word this screenful drew last, so that nobody reads
/// it as a fourth one. `+` after it is the delivery buffer's own honesty:
/// the entry was longer than the four kilobytes that crossed the host
/// boundary (journal.h), said rather than silently stopped.
list_line screen_bar(const bar_word_set& words, unsigned page, unsigned pages,
                     bool truncated) {
  list_line line;
  for (std::size_t nth = 0; nth < words.count; ++nth) {
    if (nth != 0) {
      line.add(" ");
    }
    line.add(words.word[nth]);
  }
  if (pages > 1) {
    line.add("      ");
    line.add(page + 1U);
    line.add("/");
    line.add(pages);
  }
  if (truncated) {
    line.add(" +");
  }
  line.pad_to(list_row_cells);
  return line;
}

/// Whether the bar's highlight is the thing Return takes right now.
///
/// Every screen's bar is lit from the moment it is drawn, except the
/// listing's when it has rows: Return there opens the row the cursor is
/// on, as it always did, until Left or Right takes the bar up.
bool bar_is_taken_up(const journal_state& state) {
  return state.reader() != journal_reader_mode::listing ||
         state.seen().empty() || state.bar_focus();
}

/// Which word of `words` the highlight is on: the one it was left on, or
/// the first when this screenful's bar has dropped that one.
std::size_t lit_word(const bar_word_set& words, std::uint8_t kept) noexcept {
  for (std::size_t nth = 0; nth < words.count; ++nth) {
    if (words.id[nth] == kept) {
      return nth;
    }
  }
  return 0;
}

/// The title of a page: the section's own caption and its number, this
/// file's own characters, as the frame drawer takes them.
list_line page_title(const journal_state& state) {
  list_line title;
  title.add(reader_word(state.entry().kind));
  title.add(" ");
  title.add(journal_number_as_printed(state.entry().kind, state.entry().number)
                .view());
  return title;
}

/// Where a short line goes to be centred in the box's interior, on a
/// **character cell**: the grid the program sets all of its own text on.
std::uint16_t page_centred_column(std::size_t width) {
  constexpr auto columns = static_cast<std::size_t>(screen_page.columns);
  const std::size_t take = width < columns ? width : columns;
  return static_cast<std::uint16_t>(list_frame_left + ((columns - take) / 2U));
}

/// The bottom row of a page: `screen_bar()`, which is the listing's own
/// bar and the whole of #317 (M5-E4f).
///
/// `NEXT PREV EXIT` on the screen's own last row - or as many of those
/// three as this page has a use for (#342). `PREV` is new to a *reader*
/// as well as conditional, where F1 used to only walk forward and close
/// on the last page, so a person who overshot had to leave the entry and
/// open it again.
page_footer_bar page_footer(unsigned page, unsigned pages, bool more,
                            bool truncated) {
  const bar_word_set words = active_bar_words(page, pages);
  return {.words = words,
          .line = screen_bar(words, page, pages, !more && truncated)};
}

/// The log has changed; a host may want to write it down.
///
/// Called only when something actually moved, which is what the flag on
/// the log is for: a seam that called out on every citation would have a
/// host rewriting its file for a line that was already at the top.
void tell_the_host_the_log_moved(machine& box, seam_context& ctx) {
  if (!box.journal().seen_changed()) {
    return;
  }
  (void)ctx.call_host(seam_host_service::journal_seen, 0);
}

/// Ask the host for an entry. What it answered is in `journal_state`
/// afterwards, whichever way it went — a callout nothing served leaves
/// `no_host`, which `ask()` put there before the call (journal.h).
void request(machine& box, seam_context& ctx, journal_citation what) {
  box.journal().ask(what);
  (void)ctx.call_host(seam_host_service::journal_open,
                      journal_open_argument(what));
  // And the entry's first picture, which is also how many it has (#328).
  //
  // **Asked here rather than at the first draw**, because the count is
  // half of how many pages the entry has and the reader needs that
  // before it draws anything — the footer says `1/3` on the page a
  // citation opens. Every answer carries the count, so an entry that is
  // prose costs one callout that answers zero and holds nothing.
  box.journal().ask_art(what, 0);
  (void)ctx.call_host(seam_host_service::journal_art,
                      journal_art_argument(what, 0));
  // Opening it is what takes the `*` off its line (#222). Only a line the
  // log already has: an entry the player asked for at the prompt was
  // never cited, so there is nothing to mark and nothing to write down.
  if (box.journal().mark_seen_read(what)) {
    tell_the_host_the_log_moved(box, ctx);
  }
}

/// The bar's words as they stand this instant, for a key to act on: the
/// listing's by the cursor's own page, an entry's by the page it is on.
/// Worked out and never kept, for `turn_the_page()`'s reason: the log
/// grows under a reader that is looking at it.
bar_word_set bar_words_now(const journal_state& state) {
  if (state.reader() == journal_reader_mode::listing) {
    return active_bar_words(
        static_cast<unsigned>(state.list_cursor() / list_rows_visible),
        static_cast<unsigned>(list_pages(state.seen().size())),
        state.lists_items());
  }
  const unsigned total = count_pages(state).total();
  const unsigned page = state.page() < total ? state.page() : total - 1U;
  return active_bar_words(page, total);
}

namespace {

/// A screenful forward or back, on whichever of the two paged things is
/// up (M5-E4e, #319).
///
/// **They stop at the ends rather than wrapping**, which is the rule the
/// cursor this replaced followed and for the same reason: a list with a
/// top and a bottom that jumped from one to the other would lose a player
/// who was holding a key down.
///
/// **The listing's page is a jump of its cursor**, which is why turning
/// one needs no state of its own: the screenful on the screen is the
/// cursor's own page (`draw_the_list()`), so putting the cursor on the
/// first row of the next one *is* replacing the screenful. The move
/// clamps to the log, so `NEXT` onto a short last page lands on its last
/// row rather than past it - and that row is still on the page it was
/// asked for.
///
/// The page count is worked out here rather than kept, off the log as it
/// stands this instant: the log grows underneath a reader that is looking
/// at it, and a count remembered from the pass that drew the screen would
/// be a page short of the truth.
void turn_the_page(journal_state& state, int by) {
  if (state.reader() == journal_reader_mode::listing) {
    const std::size_t pages = list_pages(state.seen().size());
    const std::size_t at = state.list_cursor() / list_rows_visible;
    if (by > 0 ? at + 1U >= pages : at == 0) {
      return;  // stops at the ends rather than wrapping
    }
    const std::size_t want = by > 0 ? at + 1U : at - 1U;
    const auto here = static_cast<std::ptrdiff_t>(state.list_cursor());
    const auto there = static_cast<std::ptrdiff_t>(want * list_rows_visible);
    state.move_list_cursor(static_cast<int>(there - here));
    return;
  }
  if (by > 0) {
    if (state.page() + 1U < state.page_count()) {
      state.set_page(static_cast<std::uint16_t>(state.page() + 1U));
    }
    return;
  }
  if (state.page() != 0) {
    state.set_page(static_cast<std::uint16_t>(state.page() - 1U));
  }
}

/// The bar has changed what it draws, and nothing else on the screen has:
/// the signature is the whole of it, so the next arrival draws the bar and
/// the rows it already has stay as they are. A picture is the exception,
/// because its second pass is the picture and not the bar.
void redraw_the_bar(journal_state& state) {
  state.set_drawn_signature(0);
  if (state.reader() == journal_reader_mode::showing &&
      state.page() >= count_pages(state).text) {
    state.set_screen_drawn(0);
  }
}

/// Settle the highlight on a word the screenful has, and say so if that
/// moved it. A word a page turn dropped from the bar is the first one.
void keep_the_bar_word(journal_state& state, const bar_word_set& words,
                       std::uint8_t kept) {
  const std::uint8_t now = words.id[lit_word(words, kept)];
  if (now != state.bar_word()) {
    state.set_bar_word(now);
    redraw_the_bar(state);
  }
}

/// Left and Right with `modern-controls` on (#471): the highlight steps through
/// the words this screenful's bar has, **wrapping at both ends** as the
/// program's own bar does. The listing's has no highlight until the first
/// of these, which lights its first word and leaves Return the row's until
/// then; Up and Down give it back (`give_the_rows_the_bar()`).
void step_the_bar(journal_state& state, int by) {
  const bar_word_set words = bar_words_now(state);
  if (state.reader() == journal_reader_mode::listing &&
      !bar_is_taken_up(state)) {
    state.set_bar_focus(true);
    state.set_bar_word(words.id[0]);
    redraw_the_bar(state);
    return;
  }
  const std::size_t at = lit_word(words, state.bar_word());
  const std::size_t to =
      (at + words.count + (by < 0 ? words.count - 1U : 1U)) % words.count;
  keep_the_bar_word(state, words, words.id[to]);
}

/// Up and Down with `modern-controls` on: the listing's rows are the thing
/// being moved again, so Return opens one.
void give_the_rows_the_bar(journal_state& state) {
  if (state.bar_focus()) {
    state.set_bar_focus(false);
    redraw_the_bar(state);
  }
}

/// Return with `modern-controls` on, on whichever bar is up (#471): take the
/// highlighted command, by the route its letter takes.
[[nodiscard]] key_result take_the_bar(journal_state& state) {
  const bar_word_set before = bar_words_now(state);
  const std::uint8_t word = before.id[lit_word(before, state.bar_word())];
  if (word == bar_word_exit) {
    return key_result::close;
  }
  if (word == bar_word_items) {
    return key_result::items;
  }
  turn_the_page(state, word == 0 ? 1 : -1);
  // The bar the new screenful has may not have the word that was
  // highlighted: `NEXT` is gone on the last one.
  keep_the_bar_word(state, bar_words_now(state), word);
  return key_result::done;
}

}  // namespace

key_result act_on(machine& box, seam_context& ctx, claimable which,
                  bool bar_keys) {
  journal_state& state = box.journal();
  switch (which) {
    case claimable::none:
      break;
    case claimable::close:
      return key_result::close;
    case claimable::back:
      // Backspace: a screenful back, which is the listing as well as an
      // entry (#319).
      turn_the_page(state, -1);
      break;
    case claimable::page_next:
      turn_the_page(state, 1);
      break;
    case claimable::page_prev:
      turn_the_page(state, -1);
      break;
    case claimable::step_back:
      state.move_list_cursor(-1);
      give_the_rows_the_bar(state);
      break;
    case claimable::step_forward:
      state.move_list_cursor(1);
      give_the_rows_the_bar(state);
      break;
    case claimable::bar_left:
      step_the_bar(state, -1);
      break;
    case claimable::bar_right:
      step_the_bar(state, 1);
      break;
    case claimable::bar_take:
      return take_the_bar(state);
    case claimable::swallow:
      // Taken off the buffer and dropped. Nothing on the screen changes,
      // so nothing is drawn: the signature the next arrival computes is
      // the one already on the glass.
      break;
    case claimable::accept: {
      // Return on the list opens the line it is pointing at. With the
      // highlight up, or no rows for Return to open (#471), it takes the
      // highlighted command, which is the way out when the log is empty.
      const std::span<const journal_seen_row> rows = state.seen();
      if (bar_keys && bar_is_taken_up(state)) {
        return take_the_bar(state);
      }
      if (rows.empty()) {
        break;
      }
      // **The screen is not given back** (#305). The page is drawn in the
      // box the listing is drawn in, so it takes that screen over rather
      // than handing it back and taking it again.
      request(box, ctx, rows[state.list_cursor()].what);
      state.set_page_from_list(true);
      state.set_reader(journal_reader_mode::showing);
      state.set_page(0);
      break;
    }
  }
  return key_result::done;
}

key_result act_on_click(machine& box, seam_context& ctx,
                        const mouse_press& press, bool bar_keys) {
  journal_state& state = box.journal();
  if (press.button == mouse_button::right) {
    return act_on(box, ctx, claimable::close, bar_keys);
  }
  const std::size_t column = press.x / static_cast<unsigned>(glyph_columns);
  const std::size_t row = press.y / static_cast<unsigned>(glyph_rows);

  if (row == list_exit_row) {
    const bar_word_set words = bar_words_now(state);
    std::size_t from = list_exit_column;
    for (std::size_t nth = 0; nth < words.count; ++nth) {
      const std::size_t past = from + words.word[nth].size();
      if (column >= from && column < past) {
        switch (words.id[nth]) {
          case bar_word_exit:
            return act_on(box, ctx, claimable::close, bar_keys);
          case bar_word_items:
            return key_result::items;
          default:
            return act_on(box, ctx,
                          words.id[nth] == 0 ? claimable::page_next
                                             : claimable::page_prev,
                          bar_keys);
        }
      }
      from = past + 1U;  // one space between two words
    }
    return key_result::done;
  }

  if (state.reader() != journal_reader_mode::listing || row < list_first_row ||
      row > list_frame_bottom || column < list_frame_left ||
      column > list_frame_right) {
    return key_result::done;
  }
  const std::size_t cursor = state.list_cursor();
  const std::size_t line =
      cursor - (cursor % list_rows_visible) + (row - list_first_row);
  if (line >= state.seen().size()) {
    return key_result::done;
  }
  state.move_list_cursor(static_cast<int>(static_cast<std::ptrdiff_t>(line) -
                                          static_cast<std::ptrdiff_t>(cursor)));
  give_the_rows_the_bar(state);
  return act_on(box, ctx, claimable::accept, bar_keys);
}

bool put_away(journal_state& state) {
  // **Anything of the reader's on the glass has to be given back, whether
  // or not the paint finished.** `on_screen()` says the *last* pass of a
  // screen ran; `screen_drawn()` says the first one did. A full screen may
  // be painted over successive arrivals and a driven run measured a
  // twenty-row page taking about 230 frames to settle (#305), so a player
  // pressing Escape while it goes up is not an edge case.
  const bool was_up = state.on_screen() || state.screen_drawn() != 0;

  // **A page opened from the listing goes back to the listing** (#305),
  // which is what a person paging through several entries needs. Nothing
  // is given back: the same screen is still taken, the cursor is where it
  // was - and so therefore is the page of the log, since #319 derives the
  // one from the other - and the listing's own first pass clears the box
  // before it draws.
  if (state.reader() == journal_reader_mode::showing &&
      state.page_from_list()) {
    state.set_reader(journal_reader_mode::listing);
    return false;
  }
  state.set_reader(journal_reader_mode::closed);
  state.set_page_from_list(false);
  return was_up;
}

/// Make sure the buffer holds the picture the page that is up wants
/// (#328).
///
/// One picture at a time, because the buffer is the page's whole box
/// packed and a page shows one; and a callout only when what is held is
/// not what is wanted, because a callout on every arrival would copy
/// twelve kilobytes at the program's own polling rate.
///
/// It also **clamps a page that has run past the end**, which is the one
/// place that can happen: the count comes from a host, and a host that
/// answered a count and then stopped answering — no store, a store
/// swapped under a running game — would leave the reader on a page
/// number nothing can draw. The last page is the honest answer, and it is
/// the same one `walk_pages()` gives for a text page past the end. It is
/// clamped against what the last render worked out rather than against a
/// fresh count, so the clamp costs nothing and lands one arrival later.
///
/// **The two early outs are the cost of this**, and they are why it may
/// run on every arrival at all: this point fires tens of times a frame,
/// and counting the pages means walking the whole delivered text. An
/// entry with no pictures — which is most of a journal — never gets that
/// far.
void fetch_art_if_wanted(machine& box, seam_context& ctx) {
  journal_state& state = box.journal();
  if (state.reader() != journal_reader_mode::showing) {
    return;
  }
  if (state.page_count() != 0 && state.page() >= state.page_count()) {
    state.set_page(static_cast<std::uint16_t>(state.page_count() - 1U));
    return;
  }
  if (state.art_count() == 0) {
    return;  // an entry that is prose: nothing to fetch and nothing to page to
  }
  const reader_pages pages = count_pages(state);
  if (state.page() < pages.text) {
    return;  // a page of the entry's own text: no picture is wanted
  }
  if (state.page() >= pages.total()) {
    return;  // past the end; the clamp above catches it once a render says so
  }
  const unsigned nth = state.page() - pages.text;
  if (art_was_asked(state, nth)) {
    return;  // held, or asked for and not given: either way, asked
  }
  state.ask_art(state.entry(), static_cast<std::uint8_t>(nth));
  (void)ctx.call_host(
      seam_host_service::journal_art,
      journal_art_argument(state.entry(), static_cast<std::uint8_t>(nth)));
}

std::uint32_t drawing_signature(const journal_state& state) {
  std::uint32_t drawn = 2166136261U;
  const auto mix = [&drawn](std::uint32_t value) noexcept {
    drawn = (drawn ^ value) * 16777619U;
    drawn ^= drawn >> 13U;
  };
  mix(static_cast<std::uint32_t>(state.reader()));
  // The list is drawn from the log and the cursor, so both are in the
  // signature: a line arriving at the top while the screen is up is a
  // screen that has to be drawn again, and the cursor is also what says
  // which page of the log is on it (#319).
  mix(static_cast<std::uint32_t>(state.seen().size()));
  mix(static_cast<std::uint32_t>(state.list_cursor()));
  mix(journal_open_argument(state.entry()));
  mix(state.page());
  mix(static_cast<std::uint32_t>(state.delivery()));
  // And the picture the buffer is holding (#328): a page that is a
  // picture is drawn from these three and from nothing else the mix
  // above already carries, so a picture arriving after the page it
  // belongs to went up is a screen that has to be drawn again.
  mix(static_cast<std::uint32_t>(state.art_count()));
  mix(static_cast<std::uint32_t>(state.art_nth()));
  mix(static_cast<std::uint32_t>(state.art_ready() ? 1U : 0U));
  if (drawn == 0) {
    // Zero is the reader's "nothing has been drawn" (journal.h), so it is
    // not allowed to be a real answer.
    drawn = 1;
  }
  return drawn;
}

std::uint8_t art_colour(const journal_state& state, unsigned x, unsigned y) {
  return art_ramp[state.art_level_at(x, y)];
}

}  // namespace amberfolio::machine::journal_reader
