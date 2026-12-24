// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal text store. journal_store.h has the reasoning and the
// format.

#include "amberfolio/host/journal_store.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "amberfolio/host/journal_facts.h"
#include "amberfolio/host/journal_picture.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/sha256.h"

namespace amberfolio::host {
namespace {

/// A decimal number, and where it ended. No sign, no space, no leading
/// plus: this parser is deliberately unforgiving, because everything it
/// reads is something this project wrote.
[[nodiscard]] bool take_number(std::string_view text, std::size_t& at,
                               std::uint64_t limit,
                               std::uint64_t& out) noexcept {
  const std::size_t start = at;
  std::uint64_t value = 0;
  while (at < text.size() && text[at] >= '0' && text[at] <= '9') {
    value = (value * 10U) + static_cast<std::uint64_t>(text[at] - '0');
    if (value > limit) {
      return false;
    }
    ++at;
  }
  if (at == start) {
    return false;
  }
  out = value;
  return true;
}

[[nodiscard]] bool take_literal(std::string_view text, std::size_t& at,
                                std::string_view what) noexcept {
  if (text.substr(at, what.size()) != what) {
    return false;
  }
  at += what.size();
  return true;
}

/// The rest of the line, and past its newline. False at the end of the
/// text: every line this format has ends with one.
[[nodiscard]] bool take_line(std::string_view text, std::size_t& at,
                             std::string_view& out) noexcept {
  const std::size_t end = text.find('\n', at);
  if (end == std::string_view::npos) {
    return false;
  }
  out = text.substr(at, end - at);
  at = end + 1U;
  return true;
}

/// One lower-case word, up to but not including the space after it.
///
/// The space is left for the caller's `take_literal`, so a record whose
/// word runs straight into its number is refused rather than read as a
/// word this build happens not to know.
[[nodiscard]] bool take_word(std::string_view text, std::size_t& at,
                             std::string_view& out) noexcept {
  std::size_t end = at;
  while (end < text.size() && text[end] >= 'a' && text[end] <= 'z') {
    ++end;
  }
  if (end == at) {
    return false;
  }
  out = text.substr(at, end - at);
  at = end;
  return true;
}

void append_number(std::string& out, std::uint64_t value) {
  char digits[24];
  std::size_t at = sizeof(digits);
  do {
    digits[--at] = static_cast<char>('0' + (value % 10U));
    value /= 10U;
  } while (value != 0U);
  out.append(digits + at, sizeof(digits) - at);
}

void append_record(std::string& out, std::string_view keyword,
                   machine::journal_citation what, std::string_view body) {
  if (body.empty()) {
    return;
  }
  out.append(keyword);
  out.push_back(' ');
  out.append(journal_kind_name(what.kind));
  out.push_back(' ');
  append_number(out, what.number);
  out.push_back(' ');
  append_number(out, body.size());
  out.push_back('\n');
  out.append(body);
  out.push_back('\n');
}

}  // namespace

namespace {

/// The order the store keeps: by section, then by number within it.
///
/// A pair and not a number, which is what #218 is about. `kind` first
/// rather than `number` first only because it makes a serialized store
/// readable by a person — the three sections come out in blocks — and any
/// total order would do for `fingerprint()`.
[[nodiscard]] constexpr auto key_of(machine::journal_citation what) noexcept {
  return std::pair{static_cast<std::uint8_t>(what.kind), what.number};
}

[[nodiscard]] constexpr auto key_of(const journal_text& entry) noexcept {
  return std::pair{static_cast<std::uint8_t>(entry.kind), entry.number};
}

/// A picture's key is the citation's and then which picture of it — an
/// entry may have several and their printed order is part of what was
/// stored, not an artefact of what was written first.
[[nodiscard]] constexpr auto key_of(const journal_picture& what) noexcept {
  return std::tuple{static_cast<std::uint8_t>(what.what.kind), what.what.number,
                    what.nth};
}

[[nodiscard]] constexpr auto key_of(machine::journal_citation what,
                                    std::uint8_t nth) noexcept {
  return std::tuple{static_cast<std::uint8_t>(what.kind), what.number, nth};
}

}  // namespace

const journal_text* journal_store::find(
    machine::journal_citation what) const noexcept {
  const auto found = std::ranges::lower_bound(
      entries_, key_of(what), {},
      [](const journal_text& entry) { return key_of(entry); });
  if (found == entries_.end() || key_of(*found) != key_of(what)) {
    return nullptr;
  }
  return &*found;
}

std::string_view journal_store::text(
    machine::journal_citation what) const noexcept {
  const journal_text* entry = find(what);
  return entry == nullptr ? std::string_view{} : entry->text();
}

journal_text* journal_store::entry_for(machine::journal_citation what) {
  const auto at = std::ranges::lower_bound(
      entries_, key_of(what), {},
      [](const journal_text& entry) { return key_of(entry); });
  if (at != entries_.end() && key_of(*at) == key_of(what)) {
    return &*at;
  }
  if (entries_.size() >= journal_max_entries) {
    return nullptr;
  }
  return &*entries_.insert(at, journal_text{.kind = what.kind,
                                            .number = what.number,
                                            .scanned = {},
                                            .corrected = {}});
}

bool journal_store::record_scan(machine::journal_citation what,
                                std::string_view text) {
  if (text.size() > journal_max_entry_bytes) {
    return false;
  }
  journal_text* entry = entry_for(what);
  if (entry == nullptr) {
    return false;
  }
  entry->scanned.assign(text);
  changed_ = true;
  return true;
}

std::span<const journal_picture> journal_store::pictures(
    machine::journal_citation what) const noexcept {
  const auto first = std::ranges::lower_bound(
      pictures_, key_of(what, 0), {},
      [](const journal_picture& one) { return key_of(one); });
  auto last = first;
  while (last != pictures_.end() && last->what == what) {
    ++last;
  }
  return {pictures_.data() + (first - pictures_.begin()),
          static_cast<std::size_t>(last - first)};
}

const journal_picture* journal_store::picture(machine::journal_citation what,
                                              std::uint8_t nth) const noexcept {
  const auto found = std::ranges::lower_bound(
      pictures_, key_of(what, nth), {},
      [](const journal_picture& one) { return key_of(one); });
  if (found == pictures_.end() || key_of(*found) != key_of(what, nth)) {
    return nullptr;
  }
  return &*found;
}

bool journal_store::record_picture(journal_picture what) {
  // Everything a picture claims about itself is checked, because the
  // reader draws it from these numbers and a store outlives the build
  // that wrote it. A shape the screen has no room for, a byte count that
  // is not the one its shape implies, a citation that names nothing:
  // each of those is a store that would draw as noise.
  if (!what.what || what.nth >= machine::journal_art_per_entry ||
      what.width == 0 || what.height == 0 ||
      what.width > machine::journal_art_width ||
      what.height > machine::journal_art_height ||
      what.levels.size() !=
          machine::journal_art_stride(what.width) * what.height) {
    return false;
  }
  const auto at = std::ranges::lower_bound(
      pictures_, key_of(what.what, what.nth), {},
      [](const journal_picture& one) { return key_of(one); });
  if (at != pictures_.end() && key_of(*at) == key_of(what.what, what.nth)) {
    *at = std::move(what);
  } else {
    if (pictures_.size() >= journal_max_pictures) {
      return false;
    }
    pictures_.insert(at, std::move(what));
  }
  changed_ = true;
  return true;
}

bool journal_store::correct(machine::journal_citation what,
                            std::string_view text) {
  if (text.size() > journal_max_entry_bytes) {
    return false;
  }
  journal_text* entry = entry_for(what);
  if (entry == nullptr) {
    return false;
  }
  entry->corrected.assign(text);
  changed_ = true;
  return true;
}

void journal_store::set_seen(std::span<const machine::journal_seen_row> rows) {
  seen_.assign(rows.begin(), rows.size() > machine::journal_log_rows
                                 ? rows.begin() + machine::journal_log_rows
                                 : rows.end());
  // No flag (#351): the log is not in the store's own file, so a
  // citation gives a host nothing of the store's to write.
}

void journal_store::forget_seen() {
  if (seen_.empty()) {
    return;
  }
  seen_.clear();
}

std::size_t journal_store::recognized() const noexcept {
  return static_cast<std::size_t>(std::ranges::count_if(
      entries_, [](const journal_text& e) { return !e.text().empty(); }));
}

std::size_t journal_store::corrections() const noexcept {
  return static_cast<std::size_t>(std::ranges::count_if(
      entries_, [](const journal_text& e) { return !e.corrected.empty(); }));
}

void journal_store::clear() {
  edition_.clear();
  engine_.clear();
  entries_.clear();
  pictures_.clear();
  seen_.clear();
  changed_ = true;
}

std::string journal_store::serialize() const {
  std::string out;
  out.append(journal_store_magic);
  out.push_back(' ');
  append_number(out, journal_store_version);
  out.push_back('\n');
  out.append("edition ");
  out.append(edition_);
  out.push_back('\n');
  out.append("engine ");
  out.append(engine_);
  out.push_back('\n');
  for (const journal_text& entry : entries_) {
    const machine::journal_citation what{.kind = entry.kind,
                                         .number = entry.number};
    append_record(out, "scanned", what, entry.scanned);
    append_record(out, "corrected", what, entry.corrected);
  }
  // Then the pictures (#328), after the texts: a picture is one of the
  // entry's two contents. The length counts the base64 text rather than
  // the bytes it stands for, so the same length-prefixed reader takes it.
  for (const journal_picture& one : pictures_) {
    const std::string body = encode_base64(one.levels);
    out.append("picture ");
    out.append(journal_kind_name(one.what.kind));
    out.push_back(' ');
    append_number(out, one.what.number);
    out.push_back(' ');
    append_number(out, one.nth);
    out.push_back(' ');
    append_number(out, one.width);
    out.push_back(' ');
    append_number(out, one.height);
    out.push_back(' ');
    append_number(out, body.size());
    out.push_back('\n');
    out.append(body);
    out.push_back('\n');
  }

  // And no log. It was written here until #351 moved it beside the
  // save it belongs to (`slot_store.h`), which is why the version
  // above is 5: a build that still expected `seen` lines would read
  // this file and conclude the player had been cited nothing, and a
  // version field exists so that it does not have to guess.
  return out;
}

journal_trouble journal_store::parse(std::string_view whole) {
  if (whole.size() > journal_max_entries * journal_max_entry_bytes * 2U) {
    return journal_trouble::too_large;
  }

  // A store is a file a player may edit, and an editor on Windows writes
  // CRLF. Every length in the format counts bytes, so a file an editor
  // has been through would otherwise disagree with its own counts on
  // every record and be refused whole -- which is a correct refusal and a
  // useless one. Normalizing first makes a round trip through Notepad
  // lossless, and `serialize()` writes LF whatever came in.
  //
  // Only when there is something to normalize: the common case is a file
  // this build wrote, and it pays nothing.
  std::string normalized;
  if (whole.find('\r') != std::string_view::npos) {
    normalized.reserve(whole.size());
    for (std::size_t i = 0; i < whole.size(); ++i) {
      if (whole[i] == '\r' && i + 1U < whole.size() && whole[i + 1U] == '\n') {
        continue;
      }
      normalized.push_back(whole[i]);
    }
  }
  const std::string_view text =
      normalized.empty() ? whole : std::string_view(normalized);

  std::size_t at = 0;
  if (!take_literal(text, at, journal_store_magic) ||
      !take_literal(text, at, " ")) {
    return journal_trouble::not_a_store;
  }
  std::uint64_t version = 0;
  if (!take_number(text, at, 0xFFFFU, version) ||
      !take_literal(text, at, "\n")) {
    return journal_trouble::not_a_store;
  }
  // A store from a *later* format is refused rather than read as far as
  // it parses: what a version number is for. An older one is read, which
  // is the other half of what it is for — see the format in the header.
  if (version > journal_store_version ||
      version < journal_store_oldest_version) {
    return journal_trouble::not_a_store;
  }
  // Version 1 predates the sections and so has no kind on its records.
  const bool kinded = version >= 2U;
  // The versions that kept the log in this file (#351). Version 5 does
  // not, so a `seen` line in one is a file that is not this format —
  // refused whole, which is what every other unrecognized line gets.
  const bool logged = version >= 2U && version <= 4U;
  // Version 3 and earlier predate the pictures (#328).
  const bool pictured = version >= 4U;

  std::string_view edition;
  std::string_view engine;
  if (!take_literal(text, at, "edition ") || !take_line(text, at, edition) ||
      !take_literal(text, at, "engine ") || !take_line(text, at, engine)) {
    return journal_trouble::not_a_store;
  }

  // Built beside the live one and swapped in at the end, so a file that
  // goes wrong at its last record leaves the store exactly as it was.
  journal_store read;
  read.edition_.assign(edition);
  read.engine_.assign(engine);

  while (at < text.size()) {
    const bool scanned = text.compare(at, 8, "scanned ") == 0;
    const bool corrected = text.compare(at, 10, "corrected ") == 0;
    const bool seen = logged && text.compare(at, 5, "seen ") == 0;
    const bool picture = pictured && text.compare(at, 8, "picture ") == 0;
    if (!scanned && !corrected && !seen && !picture) {
      return journal_trouble::not_a_store;
    }
    if (picture) {
      at += 8U;
      journal_picture one;
      std::string_view word;
      std::array<std::uint64_t, 4> fields{};
      std::uint64_t number = 0;
      std::uint64_t length = 0;
      if (!take_word(text, at, word) ||
          !journal_kind_from_name(word, one.what.kind) ||
          !take_literal(text, at, " ") ||
          !take_number(text, at, 0xFFFFU, number)) {
        return journal_trouble::not_a_store;
      }
      one.what.number = static_cast<std::uint16_t>(number);
      const std::array<std::uint64_t, 4> limits{
          machine::journal_art_per_entry, machine::journal_art_width,
          machine::journal_art_height, journal_max_picture_text};
      for (std::size_t i = 0; i < fields.size(); ++i) {
        if (!take_literal(text, at, " ") ||
            !take_number(text, at, limits[i], fields[i])) {
          return journal_trouble::not_a_store;
        }
      }
      if (!take_literal(text, at, "\n")) {
        return journal_trouble::not_a_store;
      }
      one.nth = static_cast<std::uint8_t>(fields[0]);
      one.width = static_cast<std::uint16_t>(fields[1]);
      one.height = static_cast<std::uint16_t>(fields[2]);
      length = fields[3];
      if (text.size() - at < length + 1U ||
          text[at + static_cast<std::size_t>(length)] != '\n') {
        return journal_trouble::not_a_store;
      }
      const std::string_view body =
          text.substr(at, static_cast<std::size_t>(length));
      at += static_cast<std::size_t>(length) + 1U;
      // A picture that does not decode, or that decodes to a size its
      // own shape does not imply, refuses the whole store. The same
      // strictness the texts get and for the same reason: half a store
      // read is the one outcome nothing downstream could detect.
      if (!decode_base64(body, one.levels) ||
          !read.record_picture(std::move(one))) {
        return journal_trouble::not_a_store;
      }
      continue;
    }
    if (seen) {
      at += 5U;
      machine::journal_seen_row row;
      std::uint64_t number = 0;
      std::array<std::uint64_t, 5> fields{};
      std::string_view word;
      if (!take_word(text, at, word) ||
          !journal_kind_from_name(word, row.what.kind) ||
          !take_literal(text, at, " ") ||
          !take_number(text, at, 0xFFFFU, number)) {
        return journal_trouble::not_a_store;
      }
      row.what.number = static_cast<std::uint16_t>(number);
      for (std::uint64_t& field : fields) {
        if (!take_literal(text, at, " ") ||
            !take_number(text, at, 0xFFU, field)) {
          return journal_trouble::not_a_store;
        }
      }
      if (!take_literal(text, at, "\n")) {
        return journal_trouble::not_a_store;
      }
      row.month = static_cast<std::uint8_t>(fields[0]);
      row.day = static_cast<std::uint8_t>(fields[1]);
      row.hour = static_cast<std::uint8_t>(fields[2]);
      row.minute = static_cast<std::uint8_t>(fields[3]);
      row.read = fields[4] != 0;
      if (!row.what) {
        return journal_trouble::not_a_store;
      }
      if (read.seen_.size() < machine::journal_log_rows) {
        read.seen_.push_back(row);
      }
      continue;
    }
    at += scanned ? 8U : 10U;

    journal_kind kind = journal_kind::entry;
    if (kinded) {
      std::string_view word;
      if (!take_word(text, at, word) || !journal_kind_from_name(word, kind) ||
          !take_literal(text, at, " ")) {
        return journal_trouble::not_a_store;
      }
    }

    std::uint64_t number = 0;
    std::uint64_t length = 0;
    if (!take_number(text, at, 0xFFFFU, number) ||
        !take_literal(text, at, " ") ||
        !take_number(text, at, journal_max_entry_bytes, length) ||
        !take_literal(text, at, "\n")) {
      return journal_trouble::not_a_store;
    }
    if (text.size() - at < length + 1U ||
        text[at + static_cast<std::size_t>(length)] != '\n') {
      return journal_trouble::not_a_store;
    }
    const std::string_view body =
        text.substr(at, static_cast<std::size_t>(length));
    at += static_cast<std::size_t>(length) + 1U;

    const machine::journal_citation what{
        .kind = kind, .number = static_cast<std::uint16_t>(number)};
    const bool stored =
        scanned ? read.record_scan(what, body) : read.correct(what, body);
    if (!stored) {
      return journal_trouble::too_large;
    }
  }

  *this = std::move(read);
  // Down, and not carried over from the scratch store the records were
  // built into: what this store now holds is exactly the bytes a host
  // just handed it, so there is nothing for that host to write back
  // (journal_store.h says why `parse` is the one write that does not
  // raise the flag). Without this line every host would save, on
  // startup, the file it had just read.
  changed_ = false;
  return journal_trouble::none;
}

// ---------------------------------------------------------------------------
// The read log's sidecar (#351)
// ---------------------------------------------------------------------------
//
// The layout is `journal_store.h`'s. These three are `automap_state`'s
// three, on the same header and with the same refusals, because
// `slot_store` writes both files through one pair of calls.

namespace {

/// Two bytes little-endian, in and out. The exploration sidecar's own
/// pair (`core/src/machine/automap.cpp`), spelled again rather than
/// shared: they are three lines, and a header in `hosts/common` that
/// existed to hold them would be a dependency for nothing.
void put_word(std::span<std::uint8_t> out, std::size_t at,
              std::uint16_t value) noexcept {
  out[at] = static_cast<std::uint8_t>(value & 0xFFU);
  out[at + 1] = static_cast<std::uint8_t>((value >> 8) & 0xFFU);
}

[[nodiscard]] std::uint16_t word_at(std::span<const std::uint8_t> in,
                                    std::size_t at) noexcept {
  return static_cast<std::uint16_t>(
      in[at] | (static_cast<std::uint16_t>(in[at + 1]) << 8));
}

/// The row's fields, by offset.
constexpr std::size_t log_field_kind = 0;
constexpr std::size_t log_field_number = 1;
constexpr std::size_t log_field_month = 3;
constexpr std::size_t log_field_day = 4;
constexpr std::size_t log_field_hour = 5;
constexpr std::size_t log_field_minute = 6;
constexpr std::size_t log_field_read = 7;

}  // namespace

std::size_t journal_store::log_sidecar_bytes() const noexcept {
  return journal_log_sidecar_header_bytes +
         (seen_.size() * journal_log_sidecar_record_bytes);
}

std::size_t journal_store::write_log_sidecar(
    std::span<std::uint8_t> out) const noexcept {
  const std::size_t wanted = log_sidecar_bytes();
  if (out.size() < wanted) {
    return 0;
  }

  for (std::size_t i = 0; i < journal_log_sidecar_magic.size(); ++i) {
    out[i] = static_cast<std::uint8_t>(journal_log_sidecar_magic[i]);
  }
  out[journal_log_sidecar_magic.size()] = journal_log_sidecar_version;
  put_word(out, 4, static_cast<std::uint16_t>(seen_.size()));
  put_word(out, 6,
           static_cast<std::uint16_t>(journal_log_sidecar_record_bytes));

  std::size_t at = journal_log_sidecar_header_bytes;
  for (const machine::journal_seen_row& row : seen_) {
    const std::span<std::uint8_t> one =
        out.subspan(at, journal_log_sidecar_record_bytes);
    one[log_field_kind] = static_cast<std::uint8_t>(row.what.kind);
    put_word(one, log_field_number, row.what.number);
    one[log_field_month] = row.month;
    one[log_field_day] = row.day;
    one[log_field_hour] = row.hour;
    one[log_field_minute] = row.minute;
    one[log_field_read] = row.read ? 1U : 0U;
    at += journal_log_sidecar_record_bytes;
  }
  return wanted;
}

bool journal_store::read_log_sidecar(std::span<const std::uint8_t> in) {
  if (in.size() < journal_log_sidecar_header_bytes) {
    return false;
  }
  for (std::size_t i = 0; i < journal_log_sidecar_magic.size(); ++i) {
    if (in[i] != static_cast<std::uint8_t>(journal_log_sidecar_magic[i])) {
      return false;
    }
  }
  if (in[journal_log_sidecar_magic.size()] != journal_log_sidecar_version) {
    return false;
  }
  const std::size_t count = word_at(in, 4);
  if (word_at(in, 6) != journal_log_sidecar_record_bytes) {
    return false;
  }
  if (count > machine::journal_log_rows) {
    return false;
  }
  if (in.size() < journal_log_sidecar_header_bytes +
                      (count * journal_log_sidecar_record_bytes)) {
    return false;
  }

  // Built beside and swapped in at the end, the way `parse()` is: a file
  // that turns out to be malformed at its last row leaves the log
  // exactly as it was.
  std::vector<machine::journal_seen_row> rows;
  rows.reserve(count);
  std::size_t at = journal_log_sidecar_header_bytes;
  for (std::size_t i = 0; i < count; ++i) {
    const std::span<const std::uint8_t> one =
        in.subspan(at, journal_log_sidecar_record_bytes);
    const std::uint8_t kind = one[log_field_kind];
    if (kind >= machine::journal_kinds) {
      // A section this build has no name for. Refused rather than
      // clamped: a row filed under the wrong section is a citation that
      // opens the wrong text, which is worse than a file this build says
      // it cannot read.
      return false;
    }
    machine::journal_seen_row row;
    row.what.kind = static_cast<machine::journal_kind>(kind);
    row.what.number = word_at(one, log_field_number);
    row.month = one[log_field_month];
    row.day = one[log_field_day];
    row.hour = one[log_field_hour];
    row.minute = one[log_field_minute];
    row.read = one[log_field_read] != 0U;
    rows.push_back(row);
    at += journal_log_sidecar_record_bytes;
  }

  seen_ = std::move(rows);
  return true;
}

sha256_digest journal_store::fingerprint() const {
  const std::string bytes = serialize();
  return sha256(std::span<const std::uint8_t>(
      reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size()));
}

std::string journal_store_word(const machine::edition& program) {
  const std::string_view file = program.configuration.file;
  const std::string_view stem = file.substr(0, file.find('.'));
  // Pools of Darkness' file is numbered beside Pool of Radiance's; a name
  // a player reads says which game it is.
  if (stem == "POOL4") {
    return "pools";
  }
  std::string word;
  word.reserve(stem.size());
  for (const char c : stem) {
    word.push_back(c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c);
  }
  return word;
}

std::string journal_store_filename_for(const machine::edition& program) {
  return "journal-" + journal_store_word(program) + ".txt";
}

void restore_journal_log(machine::journal_state& into,
                         const journal_store& from) noexcept {
  const std::span<const machine::journal_seen_row> stored = from.seen();
  for (std::size_t i = stored.size(); i > 0; --i) {
    const machine::journal_seen_row& row = stored[i - 1];
    into.note_seen(row.what, row.month, row.day, row.hour, row.minute);
    if (row.read) {
      static_cast<void>(into.mark_seen_read(row.what));
    }
  }
  into.set_seen_changed(false);
}

std::size_t cite_all_journal(machine::journal_state& into, journal_store& store,
                             const machine::wall_time& when) {
  const std::vector<journal_text>& all = store.entries();
  if (all.empty()) {
    // Nothing to cite, and nothing touched: not the log, not the store's
    // flag. The reader's own "no journal" is the honest answer here.
    return 0;
  }
  // Backwards through a store sorted by section and then number, so that
  // the front of the log ends up being the front of the book (header).
  for (std::size_t i = all.size(); i > 0; --i) {
    const journal_text& item = all[i - 1];
    into.note_seen({.kind = item.kind, .number = item.number}, when.month,
                   when.day, when.hour, when.minute);
  }
  // The `journal_seen` service's own two lines (`host_services.cpp`): the
  // machine's log into the store, and the machine told a host has it.
  // Here rather than left to the seam, because the seam only copies when
  // it is on and reaches a point, and a person who asked for this on a
  // run that never gets there still asked for it to be kept.
  store.set_seen(into.seen());
  into.set_seen_changed(false);
  return all.size();
}

std::size_t cite_all_journal(machine::machine& box, journal_store& store) {
  // Another program's journal has nothing of this one's to cite (#584):
  // its numbers are that game's, and the reader would refuse every row.
  if (box.seams().have_program() &&
      journal_owner_of(store.edition(), box.seams().program()) ==
          journal_owner::another_program) {
    return 0;
  }
  return cite_all_journal(box.journal(), store, box.wall().at(box.time()));
}

}  // namespace amberfolio::host
