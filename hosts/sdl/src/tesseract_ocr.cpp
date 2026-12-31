// SPDX-License-Identifier: AGPL-3.0-only
//
// The desktop host's OCR engine. tesseract_ocr.h has the reasoning.

#include "tesseract_ocr.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>

#include "amberfolio/host/journal_extract.h"
#include "amberfolio/host/journal_ocr.h"
#include "tsv_words.h"

namespace amberfolio::sdl {
namespace {

/// One argument, quoted for the shell `std::system` hands this to.
///
/// `shell_quoted` and not `quoted`: `std::quoted` is an exact match for a
/// `std::string` argument and this is not, so argument-dependent lookup
/// would quietly hand every call to <iomanip>'s stream manipulator.
///
/// Everything this quotes is either a path this host made in its own
/// scratch directory or the program name the player gave on the command
/// line, so the job is to survive spaces rather than to defend against a
/// hostile string — but a path with a quote in it should still fail
/// loudly rather than becoming two arguments, so the quote is dropped
/// rather than escaped: a filename this host cannot spell safely is a
/// filename it does not use.
[[nodiscard]] std::string shell_quoted(std::string_view text) {
  std::string out;
  out.reserve(text.size() + 2U);
  out.push_back('"');
  for (const char c : text) {
    if (c != '"') {
      out.push_back(c);
    }
  }
  out.push_back('"');
  return out;
}

/// Run `command`, with its output going to `log`, and answer whether it
/// exited zero.
///
/// `std::system` rather than a per-platform process API: this runs twice
/// per ingestion and once per entry, during onboarding, and a
/// `CreateProcess`/`posix_spawn` pair would be sixty lines of platform
/// difference to save a shell that is already running.
[[nodiscard]] bool run(const std::string& command, const std::string& log) {
  std::string line = command;
  line += " > ";
  line += shell_quoted(log);
  line += " 2>&1";
#ifdef _WIN32
  // cmd.exe strips the first and last quote of a command line that begins
  // with one, so a quoted program path needs the whole line wrapped
  // again. This is the documented behaviour of `cmd /c`, not a
  // workaround for it.
  line = "\"" + line + "\"";
#endif
  // NOLINTNEXTLINE(bugprone-command-processor) - see below.
  return std::system(line.c_str()) == 0;
}

// Why the suppression above, since this project's rule is to change the
// config rather than argue with it: `bugprone-command-processor` is about
// a command string an attacker can influence, and the whole design here
// is that this one cannot be. Two of the three pieces are paths this host
// invented inside its own scratch directory; the third is the program
// name the *player typed on their own command line*, which is a person
// asking this process to run a program they already could have run
// themselves. `shell_quoted` drops quote characters rather than escaping
// them, so a path this host cannot spell safely is a path it does not
// use.
//
// It is one line rather than a check turned off for the whole tree,
// because everywhere else in this repository a command processor would
// still be wrong.

/// A whole file, or an empty string.
[[nodiscard]] std::string slurp(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return {};
  }
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

/// The engine's `--version` output, cut down to its first line.
[[nodiscard]] std::string first_line(std::string_view text) {
  const std::size_t end = text.find_first_of("\r\n");
  return std::string(end == std::string_view::npos ? text
                                                   : text.substr(0, end));
}

/// Trailing blank lines are the engine's page break and not the entry's
/// text; a store that kept them would diff badly against a corrected copy
/// of the same entry for no reason at all.
void trim_trailing(std::string& text) {
  while (!text.empty() && (text.back() == '\n' || text.back() == '\r' ||
                           text.back() == ' ' || text.back() == '\f')) {
    text.pop_back();
  }
}

}  // namespace

tesseract_ocr::tesseract_ocr(std::string program)
    : program_(std::move(program)) {}

tesseract_ocr::~tesseract_ocr() {
  // The whole body inside a catch: `remove_all` takes an `error_code` and
  // so reports the filesystem's own refusals without throwing, but
  // building a `path` from a string allocates, and a destructor that let
  // that escape would end the process rather than leave a temporary
  // directory behind. Leaving it behind is the better of the two.
  try {
    if (scratch_.empty()) {
      return;
    }
    std::error_code ignored;
    std::filesystem::remove_all(scratch_, ignored);
  } catch (...) {  // NOLINT(bugprone-empty-catch) - said above.
  }
}

bool tesseract_ocr::scratch(std::string& out) {
  if (!scratch_.empty()) {
    out = scratch_;
    return true;
  }
  std::error_code why;
  std::filesystem::path where = std::filesystem::temp_directory_path(why);
  if (why) {
    return false;
  }
  // Unique per run, so two ingestions at once cannot read each other's
  // pages. A clock reading is fine here and only here: PLAN.md §4's rule
  // that nothing reads the host's clock is core's, and this is a host
  // naming a temporary directory.
  where /= "amberfolio-ocr-" +
           std::to_string(static_cast<unsigned long long>(
               std::chrono::steady_clock::now().time_since_epoch().count()));
  std::filesystem::create_directories(where, why);
  if (why) {
    return false;
  }
  scratch_ = where.string();
  out = scratch_;
  return true;
}

bool tesseract_ocr::available() {
  std::string where;
  if (!scratch(where)) {
    return false;
  }
  const std::string log =
      (std::filesystem::path(where) / "version.txt").string();
  if (!run(shell_quoted(program_) + " --version", log)) {
    return false;
  }
  engine_ = first_line(slurp(log));
  if (engine_.empty()) {
    return false;
  }
  return true;
}

bool tesseract_ocr::recognize(const host::journal_scan& scan,
                              std::string& out) {
  out.clear();
  quality_ = {};
  if (scan.empty()) {
    return false;
  }
  // Every piece, in the order the fact table put them in, joined the way
  // a reader would read them (M5-E3b, #214). A piece the engine could not
  // read fails the entry rather than leaving a hole in the middle of it:
  // half an entry that reads as a whole one is what nothing downstream
  // could detect (`host/journal_extract.h`).
  tsv_reading piece;
  double weighted = 0.0;
  for (const host::journal_part& part : scan.parts) {
    piece = {};
    const bool ok = scan.encoding == host::journal_encoding::gray
                        ? recognize_bitmap(part.gray, piece)
                        : recognize_encoded(part, piece);
    if (!ok) {
      out.clear();
      quality_ = {};
      return false;
    }
    // One newline, and two where the table says this piece opens a
    // paragraph rather than carrying the last one on (#361). The rule is
    // `journal_join_piece`'s rather than this file's, because the other
    // desktop engine joins the same pieces and a player should not get a
    // different transcription for a build option.
    host::journal_join_piece(
        out, host::journal_correct_piece(scan, part, piece.text),
        part.begins_paragraph);
    // Weighted by words, so an entry whose second piece is three words
    // does not pull the whole entry's confidence around (#315).
    if (piece.quality.known) {
      quality_.known = true;
      quality_.words += piece.quality.words;
      quality_.doubtful += piece.quality.doubtful;
      weighted +=
          piece.quality.confidence * static_cast<double>(piece.quality.words);
    }
  }
  if (quality_.words != 0) {
    quality_.confidence = weighted / static_cast<double>(quality_.words);
  }
  return !out.empty();
}

bool tesseract_ocr::recognize_bitmap(const host::journal_bitmap& page,
                                     tsv_reading& out) {
  std::string where;
  if (!scratch(where)) {
    return false;
  }

  const std::filesystem::path root(where);
  const std::string image = (root / "entry.pgm").string();
  const std::string stem = (root / "entry").string();
  const std::string tsv = stem + ".tsv";
  const std::string log = (root / "engine.txt").string();

  {
    // P5: the binary greymap. Eight lines, and Leptonica reads it
    // natively (tesseract_ocr.h).
    std::ofstream file(image, std::ios::binary | std::ios::trunc);
    if (!file) {
      return false;
    }
    file << "P5\n" << page.width << " " << page.height << "\n255\n";
    file.write(reinterpret_cast<const char*>(page.pixels.data()),
               static_cast<std::streamsize>(page.pixels.size()));
    if (!file) {
      return false;
    }
  }

  // `--psm 6` — one uniform block of text, which is what this image is:
  // the extractor has already cropped it to the entry, so there is no
  // page layout to find and telling Tesseract to look for one is asking
  // it to invent columns in a column (tesseract_ocr.h).
  //
  // `tsv` rather than plain text, since #315. Nothing here needs the word
  // boxes — there is no rectangle to filter by — but plain text carries
  // no confidences, and the confidence is the only thing a host can say
  // about an entry nobody has corrected yet.
  const bool ok = run(shell_quoted(program_) + " " + shell_quoted(image) + " " +
                          shell_quoted(stem) + " --psm 6 tsv",
                      log);
  std::error_code ignored;
  std::filesystem::remove(image, ignored);
  if (!ok) {
    std::filesystem::remove(tsv, ignored);
    return false;
  }

  const std::string table = slurp(tsv);
  std::filesystem::remove(tsv, ignored);
  out = tsv_read(table, nullptr);
  trim_trailing(out.text);
  return !out.text.empty();
}

bool tesseract_ocr::recognize_encoded(const host::journal_part& part,
                                      tsv_reading& out) {
  std::string where;
  if (!scratch(where)) {
    return false;
  }

  const std::filesystem::path root(where);
  // Under its own name, unaltered — this host has not decoded it and has
  // no business claiming to know more about it than the document did
  // (tesseract_ocr.h). Tesseract opens it through Leptonica, which reads
  // JPEG.
  const std::string image = (root / "entry.jpg").string();
  const std::string stem = (root / "entry").string();
  const std::string tsv = stem + ".tsv";
  const std::string log = (root / "engine.txt").string();

  {
    std::ofstream file(image, std::ios::binary | std::ios::trunc);
    if (!file) {
      return false;
    }
    file.write(reinterpret_cast<const char*>(part.encoded.data()),
               static_cast<std::streamsize>(part.encoded.size()));
    if (!file) {
      return false;
    }
  }

  // `tsv` rather than the default text: this reads a whole page and only
  // part of it is the entry, so what is wanted is the words *and where
  // they were*.
  //
  // `--psm 3` — automatic page segmentation, which is Tesseract's own
  // default and what this host used to override with `--psm 6` (#315).
  // What is in this picture is a **two-page spread**, four columns of it,
  // and telling Tesseract it is one uniform block makes it read straight
  // across them: the entry's lines come back interleaved with the facing
  // page's, and the filter below then keeps a plausible-looking wreck.
  // Measured against a hand-typed truth for two real entries, that one
  // word was 12.1% and 21.1% character error against 2.9% and 4.0%.
  // tesseract_ocr.h has the whole table, including what did not help.
  const bool ok = run(shell_quoted(program_) + " " + shell_quoted(image) + " " +
                          shell_quoted(stem) + " --psm 3 tsv",
                      log);
  std::error_code ignored;
  if (!ok) {
    std::filesystem::remove(image, ignored);
    std::filesystem::remove(tsv, ignored);
    return false;
  }

  const std::string table = slurp(tsv);
  std::filesystem::remove(tsv, ignored);
  out = tsv_read(table, &part.region);
  trim_trailing(out.text);

  // Nothing kept: the piece read again on its own (#585). Automatic
  // segmentation decides what is text before anything is recognized, and
  // it can put a heading set close above a drawing into the drawing,
  // where the engine reads nothing. The same rectangle as a zone beside
  // the page (`tesseract_zone`) is read as one block, as the linked
  // engine reads every piece, so `--psm 6`; the words come back in the
  // page's coordinates and the same filter keeps them.
  if (out.text.empty()) {
    const std::string zone = stem + ".uzn";
    {
      std::ofstream file(zone, std::ios::binary | std::ios::trunc);
      file << tesseract_zone(part.region);
    }
    const bool again = run(shell_quoted(program_) + " " + shell_quoted(image) +
                               " " + shell_quoted(stem) + " --psm 6 tsv",
                           log);
    std::filesystem::remove(zone, ignored);
    if (again) {
      out = tsv_read(slurp(tsv), &part.region);
      trim_trailing(out.text);
    }
    std::filesystem::remove(tsv, ignored);
  }
  std::filesystem::remove(image, ignored);
  return !out.text.empty();
}

}  // namespace amberfolio::sdl
