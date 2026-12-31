// SPDX-License-Identifier: AGPL-3.0-only
//
// A page of text drawn by the program: its own border, its own lettering,
// its own colours, over the whole of its screen but the bottom row. The
// journal's reader is one (seam_journal.cpp), and the question the story
// mode asks at the start of a game (seam_story_mode.cpp).
//
// For the six programs that draw text through a string drawer handed a
// column, a row, a colour and a Pascal string. The Dark Queen of Krynn's
// pages are in its own files.

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "journal_reader.h"
#include "program_call.h"

namespace amberfolio::machine {

/// One program's facts about its page.
struct page_facts {
  const program_profile& profile;

  /// **The frame**, on a program that has no frame drawer taking a box and
  /// a title: its one fixed outer frame, as an offset from the image base, a
  /// routine that clears the box's interior and draws the border around it.
  /// The title is then one more line through the string drawer, centred on
  /// the box's top row the way a titled frame centres it. Zero on a program
  /// whose frame drawer is the profile's `draw_frame_entry`, which is handed
  /// the box and the title and clears nothing.
  std::uint16_t outer_frame_entry{};

  /// Whether the outer frame takes **one word** and cleans it up itself,
  /// and which. Death Knights of Krynn's reads it, one of three shapes, and
  /// zero is the page's; the others never do, and are handed `1`, as nearly
  /// every one of the program's own callers hands it.
  bool outer_frame_takes_word{false};
  std::uint16_t outer_frame_word{1};

  /// Whether the string drawer takes a **background colour** as well, a
  /// word pushed between the colour and the string. It is handed black.
  bool string_takes_background{false};
};

inline constexpr page_facts pool_of_radiance_page{.profile = pool_of_radiance};
inline constexpr page_facts curse_page{.profile = curse_of_the_azure_bonds,
                                       .outer_frame_entry = 0x1330,
                                       .string_takes_background = true};
inline constexpr page_facts secret_page{.profile = secret_of_the_silver_blades,
                                        .outer_frame_entry = 0x19D0,
                                        .outer_frame_takes_word = true,
                                        .string_takes_background = true};
inline constexpr page_facts pools_page{.profile = pools_of_darkness,
                                       .outer_frame_entry = 0x14F4,
                                       .outer_frame_takes_word = true,
                                       .string_takes_background = true};
inline constexpr page_facts champions_page{.profile = champions_of_krynn,
                                           .outer_frame_entry = 0x1280,
                                           .outer_frame_takes_word = true,
                                           .string_takes_background = true};
inline constexpr page_facts knights_page{.profile = death_knights_of_krynn,
                                         .outer_frame_entry = 0x10F0,
                                         .outer_frame_takes_word = true,
                                         .outer_frame_word = 0,
                                         .string_takes_background = true};
/// Both routines are in overlays, so both offsets are stub entries.
inline constexpr page_facts gateway_page{
    .profile = gateway_to_the_savage_frontier,
    .outer_frame_entry = 0x142A,
    .string_takes_background = true};
inline constexpr page_facts treasures_page{
    .profile = treasures_of_the_savage_frontier,
    .outer_frame_entry = 0x1BD4,
    .outer_frame_takes_word = true,
    .string_takes_background = true};

/// Queue one line through the program's own string drawer. False when the
/// batch has no room for it.
[[nodiscard]] inline bool draw_page_line(const page_facts& f, seam_context& ctx,
                                         journal_reader::list_line& line,
                                         std::uint16_t colour,
                                         std::uint16_t row,
                                         std::uint16_t column) {
  std::uint16_t segment = 0;
  std::uint16_t offset = 0;
  if (!ctx.place_bytes(line.bytes(), segment, offset)) {
    return false;
  }
  constexpr std::uint16_t black = 0;
  if (f.string_takes_background) {
    const std::array<std::uint16_t, 6> where{column, row,     colour,
                                             black,  segment, offset};
    return call_entry(ctx, f.profile.text_paragraph,
                      f.profile.draw_string_entry, where);
  }
  const std::array<std::uint16_t, 5> where{column, row, colour, segment,
                                           offset};
  return call_entry(ctx, f.profile.text_paragraph, f.profile.draw_string_entry,
                    where);
}

/// Queue the page's box, with `title` on its top row in `colour`: its
/// interior cleared, its border drawn and its title on it.
///
/// **Two calls on every program**, so a page's passes are budgeted alike.
/// Where the program has a frame drawer that takes a box and a title, the
/// region clear first, because that drawer draws only its border and its
/// title; where it has only its fixed outer frame, which clears the box
/// itself and is the same box, that frame and then the title through the
/// string drawer, centred where a titled frame centres it:
/// `(left + right - length) / 2`.
[[nodiscard]] inline bool draw_page_frame(const page_facts& f,
                                          seam_context& ctx,
                                          journal_reader::list_line& title,
                                          std::uint16_t colour) {
  using journal_reader::list_frame_bottom;
  using journal_reader::list_frame_left;
  using journal_reader::list_frame_right;
  using journal_reader::list_frame_top;
  if (f.outer_frame_entry != 0) {
    const std::array<std::uint16_t, 0> nothing{};
    const std::array<std::uint16_t, 1> one{f.outer_frame_word};
    if (!(f.outer_frame_takes_word
              ? call_entry(ctx, f.profile.frames_paragraph, f.outer_frame_entry,
                           one)
              : call_entry(ctx, f.profile.frames_paragraph, f.outer_frame_entry,
                           nothing))) {
      return false;
    }
    const std::size_t width =
        std::min<std::size_t>(title.size(), list_frame_right - list_frame_left);
    return draw_page_line(
        f, ctx, title, colour, list_frame_top,
        static_cast<std::uint16_t>(
            (list_frame_left + list_frame_right - width) / 2U));
  }
  const std::array<std::uint16_t, 4> clear{list_frame_left, list_frame_top,
                                           list_frame_right, list_frame_bottom};
  if (!call_entry(ctx, f.profile.frames_paragraph, f.profile.clear_region_entry,
                  clear)) {
    return false;
  }
  std::uint16_t title_segment = 0;
  std::uint16_t title_offset = 0;
  if (!ctx.place_bytes(title.bytes(), title_segment, title_offset)) {
    return false;
  }
  constexpr std::uint16_t style = 0;
  const std::array<std::uint16_t, 8> frame{
      list_frame_left, list_frame_top, list_frame_right, list_frame_bottom,
      style,           colour,         title_segment,    title_offset};
  return call_entry(ctx, f.profile.frames_paragraph, f.profile.draw_frame_entry,
                    frame);
}

}  // namespace amberfolio::machine
