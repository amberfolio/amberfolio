// SPDX-License-Identifier: AGPL-3.0-only
//
// replay.h has the design; this is the grammar, the player and the
// preamble writer. Everything works over caller-owned spans with a
// cursor, allocates nothing and throws nothing (PLAN.md §4).

#include "amberfolio/machine/replay.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/fingerprint.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/state.h"

namespace amberfolio::machine {
namespace {

// --- A bounded writer -------------------------------------------------------
//
// The same shape report.cpp's writer has, for the same reason: one place
// that checks, and a buffer that is always terminated.

class writer {
 public:
  explicit writer(std::span<char> out) noexcept : out_(out) {}

  void put(char c) noexcept {
    if (out_.empty() || used_ + 1 >= out_.size()) {
      overflowed_ = true;
      return;
    }
    out_[used_++] = c;
  }
  void text(std::string_view s) noexcept {
    for (const char c : s) {
      put(c);
    }
  }
  void number(std::uint64_t value) noexcept {
    std::array<char, 20> digits{};
    std::size_t count = 0;
    do {
      digits[count++] = static_cast<char>('0' + (value % 10U));
      value /= 10U;
    } while (value != 0);
    while (count > 0) {
      put(digits[--count]);
    }
  }
  /// Exactly `digits` decimal digits, zero-padded: a date field.
  void padded(std::uint32_t value, unsigned digits) noexcept {
    std::array<char, 10> out{};
    for (unsigned i = digits; i > 0; --i) {
      out[i - 1] = static_cast<char>('0' + (value % 10U));
      value /= 10U;
    }
    for (unsigned i = 0; i < digits; ++i) {
      put(out[i]);
    }
  }
  void hex(std::uint64_t value, unsigned digits) noexcept {
    constexpr std::string_view table = "0123456789abcdef";
    for (unsigned i = digits; i > 0; --i) {
      put(table[(value >> ((i - 1) * 4U)) & 0x0FU]);
    }
  }
  void digest(const sha256_digest& d) noexcept {
    for (const std::uint8_t byte : d.bytes) {
      hex(byte, 2);
    }
  }
  /// A manifest path: components joined with `\`, no leading separator.
  /// The root writes nothing, which is why no line ever carries it.
  void dos(const dos_path& p) noexcept {
    for (std::size_t i = 0; i < p.depth(); ++i) {
      if (i != 0) {
        put('\\');
      }
      const std::span<const char> component = p.component(i).text();
      text(std::string_view(component.data(), component.size()));
    }
  }
  [[nodiscard]] std::size_t finish() noexcept {
    if (!out_.empty()) {
      out_[used_] = '\0';
    }
    return overflowed_ ? 0 : used_;
  }
  [[nodiscard]] bool overflowed() const noexcept { return overflowed_; }

 private:
  std::span<char> out_;
  std::size_t used_{};
  bool overflowed_{false};
};

// --- A field reader -------------------------------------------------------------

/// Space-separated fields over one line. Each `next()` answers the next
/// field; the rest of the line is `rest()` for the one field that may
/// contain spaces (there is none today, but the shape costs nothing).
class fields {
 public:
  explicit fields(std::span<const char> line) noexcept : line_(line) {}

  [[nodiscard]] bool next(std::string_view& out) noexcept {
    while (at_ < line_.size() && line_[at_] == ' ') {
      ++at_;
    }
    if (at_ >= line_.size()) {
      return false;
    }
    const std::size_t start = at_;
    while (at_ < line_.size() && line_[at_] != ' ') {
      ++at_;
    }
    out = std::string_view(line_.data() + start, at_ - start);
    return true;
  }

  [[nodiscard]] bool exhausted() noexcept {
    std::string_view scratch;
    return !next(scratch);
  }

 private:
  std::span<const char> line_;
  std::size_t at_{};
};

[[nodiscard]] bool parse_number(std::string_view text, std::uint64_t& out,
                                std::uint64_t limit = UINT64_MAX) noexcept {
  if (text.empty() || text.size() > 20) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') {
      return false;
    }
    const auto digit = static_cast<std::uint64_t>(c - '0');
    if (value > (UINT64_MAX - digit) / 10U) {
      return false;
    }
    value = value * 10U + digit;
  }
  if (value > limit) {
    return false;
  }
  out = value;
  return true;
}

[[nodiscard]] std::uint8_t nibble(char c) noexcept {
  if (c >= '0' && c <= '9') {
    return static_cast<std::uint8_t>(c - '0');
  }
  if (c >= 'a' && c <= 'f') {
    return static_cast<std::uint8_t>(c - 'a' + 10);
  }
  if (c >= 'A' && c <= 'F') {
    return static_cast<std::uint8_t>(c - 'A' + 10);
  }
  return 0xFF;
}

[[nodiscard]] bool parse_hex(std::string_view text, std::uint64_t& out,
                             std::size_t digits) noexcept {
  if (text.size() != digits) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text) {
    const std::uint8_t n = nibble(c);
    if (n == 0xFF) {
      return false;
    }
    value = (value << 4U) | n;
  }
  out = value;
  return true;
}

/// `YYYY-MM-DD HH:MM:SS.CC`, as two fields.
[[nodiscard]] bool parse_wall(std::string_view date, std::string_view time,
                              wall_time& out) noexcept {
  const auto digit = [](char c, unsigned& value) {
    if (c < '0' || c > '9') {
      return false;
    }
    value = value * 10U + static_cast<unsigned>(c - '0');
    return true;
  };
  if (date.size() != 10 || date[4] != '-' || date[7] != '-' ||
      time.size() != 11 || time[2] != ':' || time[5] != ':' || time[8] != '.') {
    return false;
  }
  unsigned year = 0;
  unsigned month = 0;
  unsigned day = 0;
  unsigned hour = 0;
  unsigned minute = 0;
  unsigned second = 0;
  unsigned centi = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    if (!digit(date[i], year)) {
      return false;
    }
  }
  if (!digit(date[5], month) || !digit(date[6], month) ||
      !digit(date[8], day) || !digit(date[9], day) || !digit(time[0], hour) ||
      !digit(time[1], hour) || !digit(time[3], minute) ||
      !digit(time[4], minute) || !digit(time[6], second) ||
      !digit(time[7], second) || !digit(time[9], centi) ||
      !digit(time[10], centi)) {
    return false;
  }
  out = wall_time{.year = static_cast<std::uint16_t>(year),
                  .month = static_cast<std::uint8_t>(month),
                  .day = static_cast<std::uint8_t>(day),
                  .weekday = 0,
                  .hour = static_cast<std::uint8_t>(hour),
                  .minute = static_cast<std::uint8_t>(minute),
                  .second = static_cast<std::uint8_t>(second),
                  .centisecond = static_cast<std::uint8_t>(centi)};
  return true;
}

[[nodiscard]] bool parse_name(std::string_view text, dos_name& out) noexcept {
  const vfs_result<dos_name> parsed =
      dos_name::parse(std::span<const char>(text.data(), text.size()));
  if (!parsed.ok()) {
    return false;
  }
  out = parsed.value;
  return true;
}

/// A manifest path: `\`-joined components, relative to the root, no
/// leading or trailing separator and no empty component. Deliberately
/// *not* `canonicalize()`: a manifest line is a canonical value already
/// written down, and a reader that resolved `..` out of one would accept
/// two spellings of the same entry and break the ordering the manifest is
/// compared in. The root itself is not a path a line may carry.
[[nodiscard]] bool parse_path(std::string_view text, dos_path& out) noexcept {
  out = dos_path{};
  if (text.empty()) {
    return false;
  }
  std::size_t at = 0;
  while (at <= text.size()) {
    const std::size_t sep = text.find('\\', at);
    const std::size_t end = sep == std::string_view::npos ? text.size() : sep;
    dos_name component;
    if (!parse_name(text.substr(at, end - at), component) ||
        !out.push(component)) {
      return false;
    }
    if (sep == std::string_view::npos) {
      return true;
    }
    at = sep + 1;
  }
  return false;
}

/// The order the manifest is written and compared in: lexicographic over
/// the components, a path sorting before every path it is a prefix of.
/// That is exactly what a depth-first walk in `dos_name_less` order
/// produces, which is why a mismatch can be read as "one side has an
/// entry the other does not" rather than only as "these differ".
[[nodiscard]] bool dos_path_less(const dos_path& a,
                                 const dos_path& b) noexcept {
  const std::size_t n = a.depth() < b.depth() ? a.depth() : b.depth();
  for (std::size_t i = 0; i < n; ++i) {
    if (!(a.component(i) == b.component(i))) {
      return dos_name_less(a.component(i), b.component(i));
    }
  }
  return a.depth() < b.depth();
}

/// How a walk of the disk ended.
enum class walk_outcome : std::uint8_t {
  /// Every entry was visited.
  done,
  /// A directory below `dos_path::max_depth`. Refused rather than
  /// truncated: a manifest that stopped short would pin a disk that is
  /// not the disk (PLAN.md §3's "log, don't fake").
  too_deep,
  /// The filesystem would not answer for a directory it had just named.
  unreadable,
  /// The visitor said stop.
  refused,
};

/// Every entry under `at`, depth first, each directory's entries in the
/// VFS's pinned name order, a directory visited before its contents.
/// `at` is the walk's own cursor and is left as it was found.
///
/// The recursion is bounded by `dos_path::max_depth` — `push()` is what
/// stops it, and answering `too_deep` rather than descending is the whole
/// of the depth rule.
template <class Visit>
[[nodiscard]] walk_outcome walk_tree(const filesystem& fs, dos_path& at,
                                     Visit& visit) {
  const vfs_result<std::size_t> count = fs.entry_count(at);
  if (!count.ok()) {
    return walk_outcome::unreadable;
  }
  for (std::size_t i = 0; i < count.value; ++i) {
    const vfs_result<directory_entry> entry = fs.entry_at(at, i);
    if (!entry.ok()) {
      return walk_outcome::unreadable;
    }
    if (!at.push(entry.value.name)) {
      return walk_outcome::too_deep;
    }
    if (!visit(at, entry.value)) {
      at.pop();
      return walk_outcome::refused;
    }
    if (entry.value.is_directory) {
      const walk_outcome inner = walk_tree(fs, at, visit);
      if (inner != walk_outcome::done) {
        at.pop();
        return inner;
      }
    }
    at.pop();
  }
  return walk_outcome::done;
}

/// A line's first field says what it is.
[[nodiscard]] replay_line kind_of(std::string_view word) noexcept {
  if (word == "amberfolio-recording") {
    return replay_line::header;
  }
  if (word == "program") {
    return replay_line::program;
  }
  if (word == "tail") {
    return replay_line::tail;
  }
  if (word == "cwd") {
    return replay_line::cwd;
  }
  if (word == "speed") {
    return replay_line::speed;
  }
  if (word == "mouse") {
    return replay_line::mouse;
  }
  if (word == "seam") {
    return replay_line::seam;
  }
  if (word == "file") {
    return replay_line::file;
  }
  if (word == "dir") {
    return replay_line::dir;
  }
  if (word == "wall") {
    return replay_line::wall;
  }
  if (word == "key") {
    return replay_line::key;
  }
  if (word == "pull") {
    return replay_line::pull;
  }
  if (word == "point") {
    return replay_line::point;
  }
  if (word == "button") {
    return replay_line::button;
  }
  if (word == "checkpoint") {
    return replay_line::checkpoint;
  }
  if (word == "end") {
    return replay_line::end;
  }
  return replay_line::nothing;
}

[[nodiscard]] bool is_event(replay_line kind) noexcept {
  return kind == replay_line::wall || kind == replay_line::key ||
         kind == replay_line::pull || kind == replay_line::point ||
         kind == replay_line::button || kind == replay_line::checkpoint ||
         kind == replay_line::end;
}

/// A section name to its index, or `state_section_count` for none.
[[nodiscard]] std::size_t section_index(std::string_view name) noexcept {
  for (std::size_t i = 0; i < state_section_count; ++i) {
    if (name == state_section_name(static_cast<state_section>(i))) {
      return i;
    }
  }
  return state_section_count;
}

}  // namespace

// --- The grammar -------------------------------------------------------------

std::uint64_t section_prefix(const sha256_digest& digest) noexcept {
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < 8; ++i) {
    value = (value << 8U) | digest.bytes[i];
  }
  return value;
}

bool parse_replay_line(std::span<const char> line, replay_event& out) noexcept {
  // A trailing CR or LF is not part of the line.
  while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
    line = line.first(line.size() - 1);
  }

  out = replay_event{};
  fields f(line);
  std::string_view word;
  if (!f.next(word) || word.front() == '#') {
    out.kind = replay_line::nothing;
    return true;
  }
  out.kind = kind_of(word);

  std::uint64_t n = 0;
  switch (out.kind) {
    case replay_line::nothing:
      return false;

    case replay_line::header: {
      if (!f.next(word) || !parse_number(word, n, UINT32_MAX)) {
        return false;
      }
      out.format_version = static_cast<std::uint32_t>(n);
      if (!f.next(word) || !word.starts_with("state=") ||
          !parse_number(word.substr(6), n, UINT32_MAX)) {
        return false;
      }
      out.state_version = static_cast<std::uint32_t>(n);
      return f.exhausted();
    }

    case replay_line::program: {
      if (!f.next(word) || !parse_name(word, out.name)) {
        return false;
      }
      if (!f.next(word) || !parse_digest(word, out.digest)) {
        return false;
      }
      return f.exhausted();
    }

    case replay_line::tail: {
      // The hex may be absent entirely: an empty tail.
      if (!f.next(word)) {
        return true;
      }
      if (word.size() % 2 != 0 || word.size() / 2 > out.tail.size()) {
        return false;
      }
      for (std::size_t i = 0; i < word.size(); i += 2) {
        const std::uint8_t high = nibble(word[i]);
        const std::uint8_t low = nibble(word[i + 1]);
        if (high == 0xFF || low == 0xFF) {
          return false;
        }
        out.tail[i / 2] = static_cast<char>((high << 4U) | low);
      }
      out.tail_length = word.size() / 2;
      return f.exhausted();
    }

    case replay_line::speed: {
      if (!f.next(word) || !parse_number(word, n, UINT32_MAX) || n == 0) {
        return false;
      }
      out.subticks = static_cast<std::uint32_t>(n);
      return f.exhausted();
    }

    case replay_line::mouse:
      return f.exhausted();

    case replay_line::seam: {
      if (!f.next(word) || word.empty() || word.size() > replay_max_id) {
        return false;
      }
      for (std::size_t i = 0; i < word.size(); ++i) {
        out.id[i] = word[i];
      }
      out.id_length = word.size();
      if (f.next(word)) {
        if (!parse_number(word, n, 0xFFFFU)) {
          return false;
        }
        out.have_setting = true;
        out.setting = static_cast<std::uint16_t>(n);
      }
      return f.exhausted();
    }

    case replay_line::file: {
      if (!f.next(word) || !parse_path(word, out.path)) {
        return false;
      }
      if (!f.next(word) || !parse_number(word, n, UINT32_MAX)) {
        return false;
      }
      out.size = static_cast<std::uint32_t>(n);
      if (!f.next(word) || !parse_digest(word, out.digest)) {
        return false;
      }
      return f.exhausted();
    }

    case replay_line::dir:
    case replay_line::cwd: {
      if (!f.next(word) || !parse_path(word, out.path)) {
        return false;
      }
      return f.exhausted();
    }

    case replay_line::wall: {
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.at = n;
      std::string_view date;
      std::string_view time;
      if (!f.next(date) || !f.next(time) || !parse_wall(date, time, out.when)) {
        return false;
      }
      return f.exhausted();
    }

    case replay_line::key: {
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.at = n;
      if (!f.next(word) || !parse_hex(word, n, 2) || n == 0 || n > 0x7F) {
        return false;
      }
      out.scancode = static_cast<std::uint8_t>(n);
      if (!f.next(word)) {
        return false;
      }
      if (word == "down") {
        out.action = key_action::down;
      } else if (word == "up") {
        out.action = key_action::up;
      } else {
        return false;
      }
      return f.exhausted();
    }

    case replay_line::pull: {
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.at = n;
      if (!f.next(word) || word.empty() || word.size() > replay_max_id) {
        return false;
      }
      for (std::size_t i = 0; i < word.size(); ++i) {
        out.id[i] = word[i];
      }
      out.id_length = word.size();
      return f.exhausted();
    }

    case replay_line::point: {
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.at = n;
      if (!f.next(word) || !parse_number(word, n, frame_width - 1u)) {
        return false;
      }
      out.x = static_cast<std::uint16_t>(n);
      if (!f.next(word) || !parse_number(word, n, frame_height - 1u)) {
        return false;
      }
      out.y = static_cast<std::uint16_t>(n);
      return f.exhausted();
    }

    case replay_line::button: {
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.at = n;
      if (!f.next(word)) {
        return false;
      }
      if (word == "left") {
        out.button = mouse_button::left;
      } else if (word == "right") {
        out.button = mouse_button::right;
      } else {
        return false;
      }
      if (!f.next(word)) {
        return false;
      }
      if (word == "down") {
        out.action = key_action::down;
      } else if (word == "up") {
        out.action = key_action::up;
      } else {
        return false;
      }
      return f.exhausted();
    }

    case replay_line::checkpoint: {
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.at = n;
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.steps = n;
      if (!f.next(word) || !parse_digest(word, out.digest)) {
        return false;
      }
      // Then `stopped`, if the machine had, and the optional section
      // fields, each `name=hex16`, any subset, in order.
      while (f.next(word)) {
        if (word == "stopped") {
          if (out.stopped) {
            return false;
          }
          out.stopped = true;
          continue;
        }
        const std::size_t eq = word.find('=');
        if (eq == std::string_view::npos) {
          return false;
        }
        const std::size_t index = section_index(word.substr(0, eq));
        if (index == state_section_count ||
            !parse_hex(word.substr(eq + 1), n, 16)) {
          return false;
        }
        out.sections[index] = n;
        out.have_sections = true;
      }
      return true;
    }

    case replay_line::end: {
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.at = n;
      if (!f.next(word) || !parse_number(word, n)) {
        return false;
      }
      out.steps = n;
      return f.exhausted();
    }
  }
  return false;
}

std::size_t format_replay_line(const replay_event& event,
                               std::span<char> out) noexcept {
  writer w(out);
  switch (event.kind) {
    case replay_line::nothing:
      break;
    case replay_line::header:
      w.text("amberfolio-recording ");
      w.number(event.format_version);
      w.text(" state=");
      w.number(event.state_version);
      break;
    case replay_line::program: {
      w.text("program ");
      const std::span<const char> name = event.name.text();
      w.text(std::string_view(name.data(), name.size()));
      w.put(' ');
      w.digest(event.digest);
      break;
    }
    case replay_line::tail:
      w.text("tail");
      if (event.tail_length != 0) {
        w.put(' ');
        for (std::size_t i = 0; i < event.tail_length; ++i) {
          w.hex(static_cast<std::uint8_t>(event.tail[i]), 2);
        }
      }
      break;
    case replay_line::speed:
      w.text("speed ");
      w.number(event.subticks);
      break;
    case replay_line::mouse:
      w.text("mouse");
      break;
    case replay_line::seam:
      w.text("seam ");
      w.text(event.id_text());
      if (event.have_setting) {
        w.put(' ');
        w.number(event.setting);
      }
      break;
    case replay_line::file: {
      w.text("file ");
      w.dos(event.path);
      w.put(' ');
      w.number(event.size);
      w.put(' ');
      w.digest(event.digest);
      break;
    }
    case replay_line::dir:
      w.text("dir ");
      w.dos(event.path);
      break;
    case replay_line::cwd:
      w.text("cwd ");
      w.dos(event.path);
      break;
    case replay_line::wall:
      w.text("wall ");
      w.number(event.at);
      w.put(' ');
      w.padded(event.when.year, 4);
      w.put('-');
      w.padded(event.when.month, 2);
      w.put('-');
      w.padded(event.when.day, 2);
      w.put(' ');
      w.padded(event.when.hour, 2);
      w.put(':');
      w.padded(event.when.minute, 2);
      w.put(':');
      w.padded(event.when.second, 2);
      w.put('.');
      w.padded(event.when.centisecond, 2);
      break;
    case replay_line::key:
      w.text("key ");
      w.number(event.at);
      w.put(' ');
      w.hex(event.scancode, 2);
      w.text(event.action == key_action::down ? " down" : " up");
      break;
    case replay_line::pull:
      w.text("pull ");
      w.number(event.at);
      w.put(' ');
      w.text(event.id_text());
      break;
    case replay_line::point:
      w.text("point ");
      w.number(event.at);
      w.put(' ');
      w.number(event.x);
      w.put(' ');
      w.number(event.y);
      break;
    case replay_line::button:
      w.text("button ");
      w.number(event.at);
      w.text(event.button == mouse_button::left ? " left" : " right");
      w.text(event.action == key_action::down ? " down" : " up");
      break;
    case replay_line::checkpoint:
      w.text("checkpoint ");
      w.number(event.at);
      w.put(' ');
      w.number(event.steps);
      w.put(' ');
      w.digest(event.digest);
      if (event.stopped) {
        w.text(" stopped");
      }
      if (event.have_sections) {
        for (std::size_t i = 0; i < state_section_count; ++i) {
          w.put(' ');
          w.text(state_section_name(static_cast<state_section>(i)));
          w.put('=');
          w.hex(event.sections[i], 16);
        }
      }
      break;
    case replay_line::end:
      w.text("end ");
      w.number(event.at);
      w.put(' ');
      w.number(event.steps);
      break;
  }
  w.put('\n');
  return w.finish();
}

replay_event checkpoint_of(const machine& box) {
  const state_hashes hashes = hash_state(box);
  replay_event event{};
  event.kind = replay_line::checkpoint;
  event.at = box.time();
  event.steps = box.steps();
  event.digest = hashes.whole;
  event.stopped = box.stopped();
  event.have_sections = true;
  for (std::size_t i = 0; i < state_section_count; ++i) {
    event.sections[i] = section_prefix(hashes.sections[i]);
  }
  return event;
}

std::size_t write_preamble(const machine& box, filesystem& fs,
                           std::string_view program, std::span<const char> tail,
                           std::span<char> out) {
  std::size_t used = 0;
  const auto emit = [&](const replay_event& event) {
    const std::size_t n =
        format_replay_line(event, out.subspan(used < out.size() ? used : 0));
    if (n == 0) {
      return false;
    }
    used += n;
    return true;
  };

  replay_event event{};
  event.kind = replay_line::header;
  event.format_version = recording_format_version;
  event.state_version = state_format_version;
  if (!emit(event)) {
    return 0;
  }

  // A run whose program was treated as an edition it is not has no line
  // that would say so, and its `program` line would name another file.
  if (!box.seams().have_program() || box.seams().stands_in()) {
    return 0;
  }
  event = replay_event{};
  event.kind = replay_line::program;
  if (!parse_name(program, event.name)) {
    return 0;
  }
  event.digest = box.seams().program();
  if (!emit(event)) {
    return 0;
  }

  event = replay_event{};
  event.kind = replay_line::tail;
  if (tail.size() > event.tail.size()) {
    return 0;
  }
  for (std::size_t i = 0; i < tail.size(); ++i) {
    event.tail[i] = tail[i];
  }
  event.tail_length = tail.size();
  if (!emit(event)) {
    return 0;
  }

  // Only when it is not the root, which a manifest path cannot spell and
  // which a recording without the line already means (replay.h).
  if (!box.dos().current_directory().is_root()) {
    event = replay_event{};
    event.kind = replay_line::cwd;
    event.path = box.dos().current_directory();
    if (!emit(event)) {
      return 0;
    }
  }

  event = replay_event{};
  event.kind = replay_line::speed;
  event.subticks = static_cast<std::uint32_t>(box.step_cost_subticks());
  if (!emit(event)) {
    return 0;
  }

  // Only when there is one, so a recording without the line is a
  // machine without a mouse, which every recording before format 6 is.
  if (box.pointer().present()) {
    event = replay_event{};
    event.kind = replay_line::mouse;
    if (!emit(event)) {
      return 0;
    }
  }

  for (std::size_t i = 0; i < box.seams().enabled_count(); ++i) {
    const std::string_view id = box.seams().enabled_id(i);
    event = replay_event{};
    event.kind = replay_line::seam;
    if (id.size() > replay_max_id) {
      return 0;
    }
    for (std::size_t c = 0; c < id.size(); ++c) {
      event.id[c] = id[c];
    }
    event.id_length = id.size();
    // A seam that takes a number says which, whether or not it is the
    // initial one: the initial is this build's, and the run is the run.
    if (const seam_definition* seam = box.seams().find(id);
        seam != nullptr && seam->setting.present()) {
      event.have_setting = true;
      event.setting = box.seams().setting(id);
    }
    if (!emit(event)) {
      return 0;
    }
  }

  // The manifest (#155): the whole disk, depth first, each directory's
  // entries in the VFS's pinned name order, a directory's own `dir` line
  // before its contents. A file carries its size and its fingerprint; a
  // directory carries neither, because a directory has neither.
  //
  // It recurses because a recording is the statement of what disk the run
  // started from, and since #105 that includes a saved game the run
  // reads. The root alone said nothing about `\SAVE\`.
  std::size_t entries = 0;
  bool refused = false;
  auto visit = [&](const dos_path& at, const directory_entry& entry) {
    if (entries == replay_max_manifest_entries) {
      refused = true;
      return false;
    }
    ++entries;
    replay_event line{};
    line.kind = entry.is_directory ? replay_line::dir : replay_line::file;
    line.path = at;
    if (!entry.is_directory) {
      line.size = entry.size;
      const vfs_result<sha256_digest> digest = fingerprint_file(fs, at);
      if (!digest.ok()) {
        refused = true;
        return false;
      }
      line.digest = digest.value;
    }
    if (!emit(line)) {
      refused = true;
      return false;
    }
    return true;
  };
  dos_path cursor;
  if (walk_tree(fs, cursor, visit) != walk_outcome::done || refused) {
    return 0;
  }
  return used;
}

// --- The player ----------------------------------------------------------------

bool replay_player::next_line(replay_event& event) {
  while (cursor_ < text_.size()) {
    std::size_t end = cursor_;
    while (end < text_.size() && text_[end] != '\n') {
      ++end;
    }
    const std::span<const char> line = text_.subspan(cursor_, end - cursor_);
    cursor_ = end < text_.size() ? end + 1 : end;
    ++line_number_;
    if (!parse_replay_line(line, event)) {
      fail(replay_status::malformed, "a line that is not a recording line", 0);
      return false;
    }
    if (event.kind != replay_line::nothing) {
      return true;
    }
  }
  return false;
}

namespace {

/// A player as `load()` has to leave one, in static storage.
///
/// `*this = replay_player{}` is what this used to say, and it is the
/// obvious spelling — but it materializes a whole player as a temporary,
/// and since #155 a player carries the entire manifest
/// (`replay_max_manifest_entries` bounded paths, some tens of kilobytes).
/// On a wasm module's stack that is a fault, and it was: the smoke test
/// found it the first time this table grew. Copying out of an object that
/// is already there costs no stack at all, and — unlike a hand-written
/// `reset()` — cannot go stale the day this class grows a member.
///
/// At namespace scope and all-zero, so it is .bss: it costs the wasm
/// module no bytes on the wire, and nothing runs before `main` to make
/// it.
const replay_player blank{};

}  // namespace

bool replay_player::load(std::span<const char> text) {
  // A setting, not a recording's state: it survives the reset.
  const bool rehash = rehash_;
  *this = blank;
  rehash_ = rehash;
  text_ = text;

  replay_event event{};
  if (!next_line(event) || event.kind != replay_line::header) {
    fail(replay_status::malformed, "no amberfolio-recording header", 0);
    return false;
  }
  // Every version this build has ever written, read as that version wrote
  // it — replay.h's `recording_format_oldest_read` says why a version is
  // not retired while a recording of it may still exist.
  if (event.format_version < recording_format_oldest_read ||
      event.format_version > recording_format_version) {
    fail(replay_status::malformed,
         "a recording format this player does not read", event.format_version);
    return false;
  }
  if (event.state_version != state_format_version && !rehash_) {
    fail(replay_status::malformed,
         "a state layout this build does not hash; re-record",
         event.state_version);
    return false;
  }
  preamble_.format_version = event.format_version;
  preamble_.state_version = event.state_version;

  bool have_program = false;
  for (;;) {
    const std::size_t before = cursor_;
    const std::size_t before_line = line_number_;
    if (!next_line(event)) {
      if (status_ == replay_status::malformed) {
        return false;
      }
      break;  // A recording with no events: the preamble is all of it.
    }
    if (is_event(event.kind)) {
      // Put it back: the first event is `apply()`'s.
      cursor_ = before;
      line_number_ = before_line;
      break;
    }
    switch (event.kind) {
      case replay_line::program:
        preamble_.program = event.name;
        preamble_.program_digest = event.digest;
        have_program = true;
        break;
      case replay_line::tail:
        preamble_.tail = event.tail;
        preamble_.tail_length = event.tail_length;
        break;
      case replay_line::cwd:
        if (preamble_.format_version < recording_format_cwd) {
          fail(replay_status::malformed,
               "a preamble line this recording's format does not have", 0);
          return false;
        }
        preamble_.current_directory = event.path;
        break;
      case replay_line::speed:
        preamble_.subticks = event.subticks;
        preamble_.have_speed = true;
        break;
      case replay_line::mouse:
        if (preamble_.format_version < recording_format_mouse) {
          fail(replay_status::malformed,
               "a preamble line this recording's format does not have", 0);
          return false;
        }
        preamble_.mouse = true;
        break;
      case replay_line::seam:
        if (preamble_.seam_count == replay_preamble::max_seams) {
          fail(replay_status::malformed, "more seams than a recording may name",
               0);
          return false;
        }
        if (event.have_setting &&
            preamble_.format_version < recording_format_setting) {
          fail(replay_status::malformed,
               "a preamble line this recording's format does not have", 0);
          return false;
        }
        preamble_.seams[preamble_.seam_count] = event.id;
        preamble_.seam_lengths[preamble_.seam_count] = event.id_length;
        preamble_.seam_has_setting[preamble_.seam_count] = event.have_setting;
        preamble_.seam_settings[preamble_.seam_count] = event.setting;
        ++preamble_.seam_count;
        break;
      case replay_line::file:
      case replay_line::dir: {
        if (preamble_.file_count == replay_preamble::max_files) {
          fail(replay_status::malformed, "more files than a recording may name",
               0);
          return false;
        }
        const bool is_directory = event.kind == replay_line::dir;
        if (preamble_.format_version < recording_format_recursive_manifest &&
            (is_directory || event.path.depth() != 1)) {
          // A manifest line the version on the first line does not have.
          // Refused rather than read anyway: a recording says which
          // grammar it is written in, and half of one is not a grammar.
          fail(replay_status::malformed,
               "a manifest line this recording's format does not have", 0);
          return false;
        }
        preamble_.files[preamble_.file_count] = {.path = event.path,
                                                 .size = event.size,
                                                 .is_directory = is_directory,
                                                 .digest = event.digest};
        ++preamble_.file_count;
        break;
      }
      case replay_line::header:
        fail(replay_status::malformed, "a second header", 0);
        return false;
      case replay_line::nothing:
      case replay_line::wall:
      case replay_line::key:
      case replay_line::pull:
      case replay_line::point:
      case replay_line::button:
      case replay_line::checkpoint:
      case replay_line::end:
        break;
    }
  }
  if (!have_program) {
    fail(replay_status::malformed, "no program line", 0);
    return false;
  }
  status_ = replay_status::ok;
  return true;
}

replay_status replay_player::check_initial(const machine& box, filesystem* fs) {
  if (status_ != replay_status::ok) {
    return status_;
  }
  if (!box.seams().have_program() || box.seams().stands_in() ||
      !(box.seams().program() == preamble_.program_digest)) {
    fail(replay_status::malformed, "the program loaded is not the one recorded",
         0);
    return status_;
  }
  // Every relative name the program opens resolves against it, so a run
  // started anywhere else is a different run from its first open — said
  // here, by name, rather than at a checkpoint hash later.
  if (!(box.dos().current_directory() == preamble_.current_directory)) {
    fail_path("the current directory is not the one recorded",
              preamble_.current_directory);
    return status_;
  }
  if (preamble_.have_speed && box.step_cost_subticks() != preamble_.subticks) {
    fail(replay_status::malformed, "the speed is not the one recorded",
         box.step_cost_subticks());
    return status_;
  }
  // A program asks whether a driver is there before it does anything
  // else with one, so a machine that differs here is a different run
  // from that question on.
  if (box.pointer().present() != preamble_.mouse) {
    fail(replay_status::malformed,
         preamble_.mouse ? "the recorded machine had a mouse and this has none"
                         : "this machine has a mouse and the recorded one had"
                           " none",
         0);
    return status_;
  }
  // The seam set, exactly: every recorded seam on, and nothing else on.
  if (box.seams().enabled_count() != preamble_.seam_count) {
    fail(replay_status::malformed, "the seams on are not the ones recorded",
         box.seams().enabled_count());
    return status_;
  }
  for (std::size_t i = 0; i < preamble_.seam_count; ++i) {
    const seam_status row = box.seams().status(preamble_.seam(i));
    if (row.state != seam_state::on) {
      fail(replay_status::malformed, "a recorded seam is not on", i);
      return status_;
    }
    if (preamble_.seam_has_setting[i] &&
        box.seams().setting(preamble_.seam(i)) != preamble_.seam_settings[i]) {
      fail(replay_status::malformed,
           "a recorded seam's setting is not the one recorded", i);
      return status_;
    }
    // A seam that is on and shut behind a document gate (#171) would do
    // nothing all run and diverge at a checkpoint hash thousands of
    // frames later — a finding about the machine that was really a
    // finding about what the person replaying happens to hold. Said here,
    // up front, by name, exactly as a disk that differs is (#155).
    //
    // No seam in this build has a gate yet, so this cannot fire today.
    // It is written now because the alternative to writing it now is a
    // silence, and the recording format is the other half of the answer:
    // when a gated seam is first recorded, the preamble gains a line
    // naming the document the run was made with, and that is #115's to
    // add together with the gate it turns on (replay.h).
    if (row.reason == seam_reason::document_not_presented) {
      fail(replay_status::malformed,
           "a recorded seam is gated on a document that has not been"
           " presented",
           i);
      return status_;
    }
  }
  if (fs == nullptr) {
    return status_;
  }
  // How far the manifest reaches is the recording's own to say. A
  // version-1 manifest named the root and never claimed more, and the
  // seven committed sessions are version 1 — six of them of a game whose
  // disk is nobody's to re-record (replay.h's version constants).
  return preamble_.format_version < recording_format_recursive_manifest
             ? check_root_manifest(*fs)
             : check_tree_manifest(*fs);
}

replay_status replay_player::check_root_manifest(filesystem& fs) {
  const vfs_result<std::size_t> count = fs.entry_count(dos_path{});
  if (!count.ok() || count.value != preamble_.file_count) {
    fail(replay_status::malformed,
         "the filesystem holds a different number of files",
         count.ok() ? count.value : 0);
    return status_;
  }
  for (std::size_t i = 0; i < preamble_.file_count; ++i) {
    const vfs_result<directory_entry> entry = fs.entry_at(dos_path{}, i);
    const replay_preamble::file_entry& want = preamble_.files[i];
    if (!entry.ok() || want.path.depth() != 1 ||
        !(entry.value.name == want.path.leaf()) ||
        entry.value.size != want.size) {
      fail(replay_status::malformed, "a file's name or size is not as recorded",
           i);
      return status_;
    }
    if (!entry.value.is_directory) {
      const vfs_result<sha256_digest> digest = fingerprint_file(fs, want.path);
      if (!digest.ok() || !(digest.value == want.digest)) {
        fail_path("a file's fingerprint is not as recorded", want.path);
        if (digest.ok()) {
          have_digests_ = true;
          expected_ = want.digest;
          actual_ = digest.value;
        }
        return status_;
      }
    }
  }
  return status_;
}

replay_status replay_player::check_tree_manifest(filesystem& fs) {
  // Both sides are in the same total order (replay.h), so the comparison
  // is a merge: at the first place they differ, whichever path sorts
  // earlier is the one the other side is missing, and the report says
  // *which file* rather than "these disks differ".
  std::size_t index = 0;
  bool held = true;
  auto visit = [&](const dos_path& at, const directory_entry& entry) {
    if (index == preamble_.file_count) {
      fail_path("the disk holds an entry the recording does not name", at);
      held = false;
      return false;
    }
    const replay_preamble::file_entry& want = preamble_.files[index];
    if (!(want.path == at)) {
      if (dos_path_less(at, want.path)) {
        fail_path("the disk holds an entry the recording does not name", at);
      } else {
        fail_path("the recording names an entry the disk does not hold",
                  want.path);
      }
      held = false;
      return false;
    }
    if (want.is_directory != entry.is_directory) {
      fail_path(entry.is_directory
                    ? "a directory where the recording names a file"
                    : "a file where the recording names a directory",
                at);
      held = false;
      return false;
    }
    if (!entry.is_directory) {
      if (entry.size != want.size) {
        fail_path("a file's size is not as recorded", at);
        failed_at_ = entry.size;
        held = false;
        return false;
      }
      const vfs_result<sha256_digest> digest = fingerprint_file(fs, at);
      if (!digest.ok() || !(digest.value == want.digest)) {
        fail_path("a file's fingerprint is not as recorded", at);
        if (digest.ok()) {
          have_digests_ = true;
          expected_ = want.digest;
          actual_ = digest.value;
        }
        held = false;
        return false;
      }
    }
    ++index;
    return true;
  };

  dos_path cursor;
  switch (walk_tree(fs, cursor, visit)) {
    case walk_outcome::done:
      break;
    case walk_outcome::too_deep:
      fail(replay_status::malformed,
           "a directory deeper than a path this machine can name", 0);
      return status_;
    case walk_outcome::unreadable:
      fail(replay_status::malformed, "the disk could not be walked", 0);
      return status_;
    case walk_outcome::refused:
      return status_;  // `visit` already said what it found.
  }
  if (!held) {
    return status_;
  }
  if (index != preamble_.file_count) {
    fail_path("the recording names an entry the disk does not hold",
              preamble_.files[index].path);
    return status_;
  }
  return status_;
}

bool replay_player::peek() {
  if (have_pending_) {
    return true;
  }
  if (status_ != replay_status::ok) {
    return false;
  }
  if (!next_line(pending_)) {
    return false;
  }
  if (!is_event(pending_.kind)) {
    fail(replay_status::malformed,
         "an initial-condition line after the stream began", 0);
    return false;
  }
  if ((pending_.kind == replay_line::pull &&
       preamble_.format_version < recording_format_pull) ||
      ((pending_.kind == replay_line::point ||
        pending_.kind == replay_line::button) &&
       preamble_.format_version < recording_format_mouse)) {
    // A stream line the version on the first line does not have — the
    // same refusal a manifest line out of its format gets, and for the
    // same reason: a recording says which grammar it is written in.
    fail(replay_status::malformed,
         "a stream line this recording's format does not have", 0);
    return false;
  }
  have_pending_ = true;
  return true;
}

ticks replay_player::next_tick() const noexcept {
  if (status_ != replay_status::ok) {
    return never;
  }
  // `peek()` is not const; a player that has not peeked yet answers the
  // tick only after `apply()` has looked. Callers go through `apply()`
  // once at the start (at tick 0) to prime it, which every host's loop
  // does naturally: run to nothing, apply, ask.
  if (!have_pending_) {
    return never;
  }
  // Everything holds the host to its tick except a checkpoint of a
  // stopped machine, which it has to be allowed to run past in order to
  // arrive at. The header has the long version.
  if (pending_.kind == replay_line::checkpoint && pending_.stopped) {
    return never;
  }
  return pending_.at;
}

replay_status replay_player::apply(machine& box) {
  if (status_ != replay_status::ok) {
    return status_;
  }
  for (;;) {
    if (!peek()) {
      if (status_ == replay_status::ok) {
        // Text ran out without an `end`: a recording cut short. Not a
        // divergence of the machine's — the recording is incomplete —
        // and reported as malformed so the two are told apart.
        fail(replay_status::malformed, "the recording has no end line",
             box.time());
      }
      return status_;
    }
    const ticks now = box.time();
    if (pending_.at > now) {
      return status_;  // Not yet; the host runs on.
    }
    if (pending_.at < now) {
      // The host ran past an event's tick. Every event has to land on the
      // exact tick it was recorded at, or the run is not the run.
      fail(replay_status::diverged, "the machine ran past an event's tick",
           pending_.at);
      return status_;
    }

    switch (pending_.kind) {
      case replay_line::wall:
        if (!box.set_wall_time(pending_.when)) {
          fail(replay_status::malformed, "a wall seed that is not a real date",
               pending_.at);
          return status_;
        }
        break;
      case replay_line::key:
        box.post_key(pending_.scancode, pending_.action);
        ++keys_;
        break;
      case replay_line::pull:
        // An input event, like the key above it, and refused for the
        // same reasons a recorded key never is: the seam it names has to
        // be on, and it has to be one that takes a trigger. Both are
        // decided by the preamble's `seam` lines, which `check_initial`
        // has already matched against the machine — so a refusal here is
        // a recording that does not describe this build's seam table,
        // and saying "verified" of it would be the silence #131 is
        // about.
        if (box.seams().pull(pending_.id_text(), pending_.at) !=
            seam_reason::none) {
          fail(replay_status::diverged, "a recorded seam trigger was refused",
               pending_.at);
          return status_;
        }
        ++pulls_;
        break;
      case replay_line::point:
      case replay_line::button: {
        // Input events like the two above. A machine with no mouse takes
        // neither, and `check_initial` has matched the machine to the
        // preamble: a refusal is a recording that moves a mouse it says
        // the machine did not have.
        const bool taken =
            pending_.kind == replay_line::point
                ? box.post_pointer(pending_.x, pending_.y)
                : box.post_button(pending_.button,
                                  pending_.action == key_action::down);
        if (!taken) {
          fail(replay_status::malformed,
               "a pointer event in a recording of a machine with no mouse",
               pending_.at);
          return status_;
        }
        ++pointer_events_;
        break;
      }
      case replay_line::checkpoint: {
        if (box.steps() != pending_.steps) {
          fail(replay_status::diverged,
               "the step count is not the one recorded", box.steps());
          return status_;
        }
        // Before the hash, because it is the one difference the hash
        // would report as a whole state that disagrees when the plain
        // truth is that one machine stopped here and the other did not.
        if (box.stopped() != pending_.stopped) {
          fail(replay_status::diverged,
               pending_.stopped ? "the machine did not stop where the"
                                  " recording says it did"
                                : "the machine stopped where the recording"
                                  " did not",
               pending_.at);
          return status_;
        }
        if (rehash_) {
          // The line as the recording wrote it, section fields or not,
          // so that a re-hash changes hashes and nothing else.
          rehashed_ = checkpoint_of(box);
          rehashed_.have_sections = pending_.have_sections;
          ++checkpoints_;
          break;
        }
        const state_hashes hashes = hash_state(box);
        if (!(hashes.whole == pending_.digest)) {
          // Name the section, when the line carried them.
          std::string_view which = "state";
          if (pending_.have_sections) {
            for (std::size_t i = 0; i < state_section_count; ++i) {
              if (section_prefix(hashes.sections[i]) != pending_.sections[i]) {
                which = state_section_name(static_cast<state_section>(i));
                break;
              }
            }
          }
          fail_hash(which, pending_.digest, hashes.whole);
          return status_;
        }
        ++checkpoints_;
        break;
      }
      case replay_line::end:
        if (box.steps() != pending_.steps) {
          fail(replay_status::diverged,
               "the step count at the end is not the one recorded",
               box.steps());
          return status_;
        }
        status_ = replay_status::done;
        have_pending_ = false;
        return status_;
      case replay_line::header:
      case replay_line::program:
      case replay_line::tail:
      case replay_line::cwd:
      case replay_line::speed:
      case replay_line::mouse:
      case replay_line::seam:
      case replay_line::file:
      case replay_line::dir:
      case replay_line::nothing:
        break;
    }
    have_pending_ = false;
  }
}

void replay_player::fail(replay_status status, std::string_view what,
                         std::uint64_t at) {
  status_ = status;
  what_length_ = what.size() < what_.size() ? what.size() : what_.size() - 1;
  for (std::size_t i = 0; i < what_length_; ++i) {
    what_[i] = what[i];
  }
  failed_line_ = line_number_;
  failed_at_ = at;
  have_digests_ = false;
  have_where_ = false;
}

void replay_player::fail_path(std::string_view what, const dos_path& where) {
  fail(replay_status::malformed, what, 0);
  have_where_ = true;
  where_ = where;
}

void replay_player::fail_hash(std::string_view section,
                              const sha256_digest& expected,
                              const sha256_digest& actual) {
  fail(replay_status::diverged, section, pending_.at);
  have_digests_ = true;
  expected_ = expected;
  actual_ = actual;
}

std::size_t replay_player::report(std::span<char> out) const noexcept {
  writer w(out);
  w.text("amberfolio: replay ");
  switch (status_) {
    case replay_status::ok:
      w.text("in progress checkpoints=");
      w.number(checkpoints_);
      w.text(" keys=");
      w.number(keys_);
      w.text(" pulls=");
      w.number(pulls_);
      // A machine with a mouse says what its hand did; one without says
      // the line it always said.
      if (preamble_.mouse) {
        w.text(" pointer=");
        w.number(pointer_events_);
      }
      break;
    case replay_status::done:
      w.text("verified checkpoints=");
      w.number(checkpoints_);
      w.text(" keys=");
      w.number(keys_);
      w.text(" pulls=");
      w.number(pulls_);
      // A machine with a mouse says what its hand did; one without says
      // the line it always said.
      if (preamble_.mouse) {
        w.text(" pointer=");
        w.number(pointer_events_);
      }
      break;
    case replay_status::diverged:
      if (have_digests_) {
        w.text("diverged line=");
        w.number(failed_line_);
        w.text(" tick=");
        w.number(failed_at_);
        w.text(" section=");
        w.text(std::string_view(what_.data(), what_length_));
        w.text(" expected=");
        w.digest(expected_);
        w.text(" actual=");
        w.digest(actual_);
      } else {
        w.text("diverged line=");
        w.number(failed_line_);
        w.text(" at=");
        w.number(failed_at_);
        w.text(" why=");
        w.text(std::string_view(what_.data(), what_length_));
      }
      w.text(" checkpoints=");
      w.number(checkpoints_);
      break;
    case replay_status::malformed:
      w.text("refused line=");
      w.number(failed_line_);
      w.text(" why=");
      w.text(std::string_view(what_.data(), what_length_));
      // Which entry of the manifest, when it was about one. The whole
      // point of #155 is that "this is not the disk this was recorded
      // against" names the file (docs/replay.md §5).
      if (have_where_) {
        w.text(" path=");
        w.dos(where_);
      }
      if (failed_at_ != 0) {
        w.text(" value=");
        w.number(failed_at_);
      }
      if (have_digests_) {
        w.text(" expected=");
        w.digest(expected_);
        w.text(" actual=");
        w.digest(actual_);
      }
      break;
  }
  w.put('\n');
  return w.finish();
}

verify_result verify_recording(machine& box, filesystem* fs,
                               std::span<const char> text, ticks slice,
                               replay_player& player) {
  verify_result out{};
  if (!player.load(text)) {
    out.status = player.status();
    return out;
  }

  // The recording's own initial conditions, applied before they are
  // checked: a replay is the run the recording names, not a run that
  // happens to agree with it. A seam that will not turn on is not
  // reported here — `check_initial()` says "the seams on are not the ones
  // recorded", which is the same finding said once.
  if (player.preamble().have_speed) {
    box.set_step_cost_subticks(player.preamble().subticks);
  }
  if (box.pointer().present() != player.preamble().mouse) {
    box.pointer().plug(player.preamble().mouse);
  }
  for (std::size_t i = 0; i < player.preamble().seam_count; ++i) {
    static_cast<void>(box.seams().enable(player.preamble().seam(i)));
    if (player.preamble().seam_has_setting[i]) {
      static_cast<void>(box.seams().set_setting(
          player.preamble().seam(i), player.preamble().seam_settings[i]));
    }
  }

  if (player.check_initial(box, fs) != replay_status::ok) {
    out.status = player.status();
    return out;
  }

  // Primed at tick 0, because an event recorded there has to be delivered
  // before the machine has taken a step.
  replay_status status = player.apply(box);
  while (status == replay_status::ok) {
    ticks target = box.time() + slice;
    if (player.next_tick() < target) {
      target = player.next_tick();
    }
    // A machine that has stopped cannot be run any further, and a
    // recording that has more to say about one is describing a machine
    // this is not. Left to the loop below rather than checked here: the
    // `apply()` after the last slice is what notices, and it says so in
    // the words the report is written in.
    box.run(target);
    // What the program printed is taken after every slice, before what the
    // recording says of the tick, as the host that recorded it did: bytes
    // nobody has drained are state (state.h).
    std::array<std::uint8_t, 256> printed{};
    while (box.console().read(printed) != 0) {
    }
    status = player.apply(box);
  }

  out.status = status;
  out.checkpoints = player.checkpoints_verified();
  out.keys = player.keys_delivered();
  out.pulls = player.pulls_delivered();
  out.pointer_events = player.pointer_events_delivered();
  return out;
}

}  // namespace amberfolio::machine
