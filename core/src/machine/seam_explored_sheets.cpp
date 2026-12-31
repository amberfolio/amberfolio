// SPDX-License-Identifier: AGPL-3.0-only
//
// The explored overlay (`explored`) on an overland drawn a sheet at a time:
// Gateway to the Savage Frontier. What the enhancement is, its marking and
// how both were chosen are seam_explored.cpp's; this file is the same fog on
// a program whose overland is another thing.
//
// **The overland is a grid like any other**, sixteen squares by sixteen,
// that the program draws as ground and not as walls: the area record's 3D
// word is zero. One area is six of them, a geometry block each, and the
// party's place is where it is indoors. The program shows eleven squares by
// eleven of a sheet, eight pixels a square, composed into its back buffer by
// one routine and put on the screen before that routine returns. A step, a
// turn, a new sheet and the end of an event all go through it; no picture
// does.
//
// **So that routine is the whole of the evidence.** Once it has put the
// window up, its two arguments are the party's square on the sheet being
// shown: the square is recorded, and the squares nobody has stood on are
// covered. Nothing else has to be asked about pictures, scripts or a sheet
// half changed, because the program has just drawn the map.
//
// The second point is for what arrives without a redraw of the program's own,
// the seam being switched on, a saved slot's record read in and the journal's
// reader closed over the map: the menu-bar routine at its wait for a key, when
// it is the party's bar on the overland that waits and the program's own word
// says the sheet is in the window. That word lets the routine cycle the
// water's colours, and the routine takes it back when a picture is up.
//
// **What it refuses.** A screen that is not a byte a pixel: the program as
// it is sold runs mode 13h, and set up for an EGA it is left as it is.
//
// **The record** is the automap's, one map a sheet: `overland`, the disk,
// and the sheet's geometry block where Pool of Radiance has an area's
// number. A sheet has sixteen of an overland map's thirty-six rows.

#include "seam_explored_sheets.h"

#include <algorithm>
#include <array>
#include <cstdint>

#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/seam.h"
#include "automap_overland.h"
#include "seam_pixels.h"

namespace amberfolio::machine::explored_sheets {
namespace {

/// One program's facts about its sheets.
struct sheet_facts {
  const program_profile& profile;
  /// The overlay that draws the map, and in it the instruction after the
  /// call that puts the window on the screen. The frame is up: the party's
  /// column and row are arguments, above BP.
  seam_module geometry;
  std::uint16_t sheet_shown;
  std::uint16_t frame_column;
  std::uint16_t frame_row;
  /// In the menu overlay, the menu-bar routine's look for a key, and where
  /// it goes back to for the party's bar on the overland; a walk's is the
  /// profile's `move_bar_return`.
  std::uint16_t bar_waits;
  std::uint16_t overland_bar_return;
  /// The program's word that the sheet is in the window.
  std::uint16_t data_sheet_in_window;
  /// The window, in squares and in pixels.
  int squares_across;
  std::uint16_t window_left;
  std::uint16_t window_top;
  std::uint16_t square_pixels;
};

constexpr sheet_facts gateway{
    .profile = gateway_to_the_savage_frontier,
    // Overlay 35.
    .geometry =
        {.file = "GAME.OVR",
         .file_offset = 291119,
         .length = 6106,
         .digest = "96e14f9187bcd21c459a9280a140e964044d8953e8db0f81983099dad9f"
                   "30b57",
         .load_segment_at = 0x1240},
    .sheet_shown = 0x018E,
    .frame_column = 0x0A,
    .frame_row = 0x08,
    .bar_waits = 0x144F,
    .overland_bar_return = 0x09C6,
    .data_sheet_in_window = 0xA1E6,
    .squares_across = 11,
    .window_left = 24,
    .window_top = 24,
    .square_pixels = 8};

constexpr int sheet_side = static_cast<int>(automap_map_side);
constexpr std::uint8_t fog_colour = 0;

[[nodiscard]] std::uint16_t at(std::uint16_t base, unsigned by) noexcept {
  return static_cast<std::uint16_t>(base + by);
}

/// The sheet that is loaded, and the party on it.
struct place {
  bool on_a_sheet{false};
  std::uint8_t disk{};
  std::uint8_t sheet{};
  std::uint8_t x{};
  std::uint8_t y{};
};

template <const sheet_facts& F>
[[nodiscard]] place look(machine& box, seam_context& ctx) {
  const program_profile& profile = F.profile;
  cpu::processor& cpu = box.processor();
  const std::uint16_t ds = cpu.regs()[cpu::sreg::ds];
  place found;
  if (ds != static_cast<std::uint16_t>((ctx.image_base() >> 4U) +
                                       profile.dgroup_paragraphs)) {
    ctx.decline(seam_reason::point_not_recognized);
    return found;
  }
  const std::uint16_t record = cpu.read_word(ds, profile.data_area_record);
  const std::uint16_t segment =
      cpu.read_word(ds, at(profile.data_area_record, 2));
  if (cpu.read_byte(ds, profile.data_game_mode) != profile.mode_adventure ||
      cpu.read_word(segment, at(record, profile.area_shown_in_3d)) != 0 ||
      seam_pixels::screen_of(box) != seam_pixels::screen_format::byte_a_pixel) {
    return found;
  }
  found.disk = cpu.read_byte(ds, profile.data_disk_number);
  found.sheet = cpu.read_byte(segment, at(record, profile.area_geometry_block));
  found.x = cpu.read_byte(ds, profile.data_party_x);
  found.y = cpu.read_byte(ds, profile.data_party_y);
  found.on_a_sheet = found.sheet != 0 && found.x < automap_map_side &&
                     found.y < automap_map_side;
  return found;
}

/// One square of the window under the fog: half its pixels black, as the
/// screen counts them, and the other half as the program drew them.
template <const sheet_facts& F>
void cover(cpu::processor& cpu, int column, int row) {
  const unsigned left =
      F.window_left + (static_cast<unsigned>(column) * F.square_pixels);
  const unsigned top =
      F.window_top + (static_cast<unsigned>(row) * F.square_pixels);
  for (unsigned y = top; y < top + F.square_pixels; ++y) {
    for (unsigned x = left + ((left + y) % 2U); x < left + F.square_pixels;
         x += 2U) {
      cpu.write_byte(
          seam_pixels::video_window_segment,
          static_cast<std::uint16_t>((y * seam_pixels::pixels_per_row) + x),
          fog_colour);
    }
  }
}

/// What the window under the fog depends on, never zero, which is nothing
/// drawn.
[[nodiscard]] std::uint32_t signature_of(const place& here,
                                         std::uint32_t serial) noexcept {
  const std::uint32_t where = (std::uint32_t{here.disk} << 24U) |
                              (std::uint32_t{here.sheet} << 16U) |
                              (std::uint32_t{here.y} << 8U) | here.x;
  const std::uint32_t mixed = (where * 16777619U) ^ (serial * 2654435761U);
  return mixed == 0 ? 1U : mixed;
}

/// Record the party's square and cover what nobody has stood on.
template <const sheet_facts& F>
void fog(machine& box, seam_context& ctx, const place& here) {
  automap_state& state = box.automap();
  automap_record& map = state.record_for_overland(here.disk, here.sheet);
  const std::uint32_t was = state.serial();
  static_cast<void>(state.reveal(map, here.x, here.y));
  if (state.serial() != was) {
    static_cast<void>(
        ctx.call_host(seam_host_service::automap_update, state.serial()));
  }

  // The window follows the party with it in the middle, as far as the
  // sheet goes.
  const int most = sheet_side - F.squares_across;
  const int half = F.squares_across / 2;
  const int first_column = std::clamp(here.x - half, 0, most);
  const int first_row = std::clamp(here.y - half, 0, most);
  for (int row = 0; row < F.squares_across; ++row) {
    for (int column = 0; column < F.squares_across; ++column) {
      const int x = first_column + column;
      const int y = first_row + row;
      const bool the_partys = x == int{here.x} && y == int{here.y};
      if (!the_partys && !walked_near(map, x, y)) {
        cover<F>(box.processor(), column, row);
      }
    }
  }
  state.set_explored_signature(signature_of(here, state.serial()));
}

/// The program has put a sheet in the window.
template <const sheet_facts& F>
void at_sheet_shown(machine& box, seam_context& ctx) {
  place here = look<F>(box, ctx);
  if (!here.on_a_sheet) {
    return;
  }
  cpu::processor& cpu = box.processor();
  const std::uint16_t ss = cpu.regs()[cpu::sreg::ss];
  const std::uint16_t bp = cpu.regs()[cpu::reg16::bp];
  here.x = cpu.read_byte(ss, at(bp, F.frame_column));
  here.y = cpu.read_byte(ss, at(bp, F.frame_row));
  if (here.x >= automap_map_side || here.y >= automap_map_side) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  fog<F>(box, ctx, here);
}

/// The menu-bar routine looks for a key. At the party's bar, with the sheet
/// in the window, what is on the screen is brought up to date.
template <const sheet_facts& F>
void at_bar_waits(machine& box, seam_context& ctx) {
  const place here = look<F>(box, ctx);
  if (!here.on_a_sheet) {
    return;
  }
  cpu::processor& cpu = box.processor();
  const std::uint16_t ss = cpu.regs()[cpu::sreg::ss];
  const std::uint16_t bp = cpu.regs()[cpu::reg16::bp];
  const std::uint16_t back_to = cpu.read_word(ss, at(bp, 2));
  const std::uint16_t adventure = cpu.read_word(
      static_cast<std::uint16_t>(ctx.image_base() >> 4U),
      static_cast<std::uint16_t>(F.profile.adventure_overlay.load_segment_at));
  if (cpu.read_word(ss, at(bp, 4)) != adventure ||
      (back_to != F.overland_bar_return &&
       back_to != F.profile.move_bar_return) ||
      cpu.read_byte(cpu.regs()[cpu::sreg::ds], F.data_sheet_in_window) == 0) {
    return;
  }
  automap_state& state = box.automap();
  if (box.journal().reader_open()) {
    // The journal's reader is over the window, and what it puts back when it
    // closes is the program's map: those calls are a seam's, and pass no
    // point of this one's. The first look after it covers the map again.
    state.set_explored_signature(0);
    return;
  }
  if (state.explored_signature() != signature_of(here, state.serial())) {
    fog<F>(box, ctx, here);
  }
}

template <const sheet_facts& F>
constexpr std::array<seam_point, 2> points_of{
    {{.module = F.geometry, .offset = F.sheet_shown, .run = &at_sheet_shown<F>},
     {.module = F.profile.menu_overlay,
      .offset = F.bar_waits,
      .run = &at_bar_waits<F>}}};

}  // namespace

const std::array<seam_point, 2> gateway_points = points_of<gateway>;

}  // namespace amberfolio::machine::explored_sheets
