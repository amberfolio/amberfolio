// SPDX-License-Identifier: AGPL-3.0-only
//
// What becomes of an engine's reading of a piece. journal_ocr.h has the
// rule, and journal_facts.h the facts it goes by.

#include "amberfolio/host/journal_ocr.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

#include "amberfolio/host/journal_extract.h"
#include "amberfolio/host/journal_facts.h"
#include "amberfolio/sha256.h"

namespace amberfolio::host {

std::uint32_t journal_reading_check(std::string_view line) {
  const sha256_digest digest = sha256(std::span<const std::uint8_t>(
      reinterpret_cast<const std::uint8_t*>(line.data()), line.size()));
  std::uint32_t out = 0;
  for (std::size_t i = 0; i < 4U; ++i) {
    out = (out << 8U) | digest.bytes.at(i);
  }
  return out;
}

namespace {

/// `line`, with its newline if it has one, as the rows for it put it right;
/// as it was if one of them is not over what it says it replaces.
void append_line(std::span<const journal_line_fix> table, std::string_view line,
                 std::string& out) {
  const std::string_view words =
      line.ends_with('\n') ? line.substr(0, line.size() - 1U) : line;
  std::size_t done = 0;
  const std::size_t start = out.size();
  for (const journal_line_fix& fix : std::ranges::equal_range(
           table, journal_reading_check(words), {}, &journal_line_fix::line)) {
    if (fix.at < done || fix.at > line.size() ||
        !line.substr(fix.at).starts_with(fix.read)) {
      out.resize(start);
      done = 0;
      break;
    }
    out += line.substr(done, fix.at - done);
    out += fix.printed;
    done = fix.at + fix.read.size();
  }
  out += line.substr(done);
}

}  // namespace

std::string journal_correct_piece(const journal_scan& scan,
                                  const journal_part& part,
                                  std::string_view read) {
  std::string text;
  text.reserve(read.size());
  for (const char ch : read) {
    if (part.one_paragraph && ch == '\n' && text.ends_with('\n')) {
      continue;
    }
    text.push_back(part.capitals && ch >= 'a' && ch <= 'z'
                       ? static_cast<char>(ch - 'a' + 'A')
                       : ch);
  }
  if (scan.line_fixes.empty()) {
    return text;
  }
  std::string out;
  out.reserve(text.size());
  for (std::string_view left = text; !left.empty();) {
    const std::size_t end = left.find('\n');
    const std::size_t size =
        end == std::string_view::npos ? left.size() : end + 1U;
    append_line(scan.line_fixes, left.substr(0, size), out);
    left.remove_prefix(size);
  }
  return out;
}

}  // namespace amberfolio::host
