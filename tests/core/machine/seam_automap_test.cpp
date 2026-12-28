// SPDX-License-Identifier: AGPL-3.0-only
//
// The automap panel (seam_automap.cpp, M5-E2 #173), exercised through its
// mechanism and not through any program.
//
// Two halves, and the split is deliberate. `automap_state` (automap.h)
// reads nothing and can be tested against nothing at all; the seam is
// tested by laying a data segment and a map out the way the facts say the
// program lays them out, pointing the machine at an interception point,
// and watching what the handler does — to the store, to the panel's
// pixels, and to the planes.
//
// The offsets below are restated rather than read out of the seam, which
// is `seam_cheats_test.cpp`'s rule and the reason for it: a test that took
// its layout from the code it is checking would be agreeing with itself.
// The interception addresses *are* read from the definition, because those
// are the mechanism rather than the layout. Every byte here is this file's
// own (PLAN.md §6).

#include <array>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/state.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"
#include "machine/test_device.h"

namespace amberfolio::machine {
namespace {

// --- The facts this test lays memory out by --------------------------------

constexpr std::uint32_t dgroup_offset = 0xC7C0;

constexpr std::uint16_t data_game_mode = 0x49F3;
constexpr std::uint16_t data_view_kind = 0x49FA;
constexpr std::uint16_t data_in_transition = 0x442F;
constexpr std::uint16_t data_area_record = 0x49D2;
constexpr std::uint16_t record_geometry_block = 0x18A;
constexpr std::uint16_t data_disk_number = 0x5376;
constexpr std::uint16_t data_area_id = 0x84DC;
constexpr std::uint16_t data_party_x = 0x6AAD;
constexpr std::uint16_t data_party_y = 0x6AAE;
constexpr std::uint16_t data_party_facing = 0x6AAF;
constexpr std::uint16_t data_map_pointer = 0x6A5C;
constexpr std::uint16_t data_frame_colour = 0x6A60;
constexpr std::uint16_t data_ground_colour = 0x6A63;
constexpr std::uint16_t data_key_pushback = 0x8501;
constexpr std::uint16_t data_current_member = 0x5D92;
constexpr std::uint16_t data_menu_area_view = 0x04B6;
constexpr std::uint16_t data_menu_3d_view = 0x04DF;
constexpr std::uint16_t bar_frame_menu_offset = 18;
constexpr std::uint16_t bar_frame_menu_segment = 20;
constexpr std::uint16_t data_font_pointer = 0x5E20;
constexpr std::uint16_t data_shape_tiles = 0x6A58;
constexpr std::uint16_t data_shape_first_slot = 0x0C8C;
constexpr std::uint16_t data_shape_columns = 0x0C96;
constexpr std::uint16_t data_shape_rows = 0x0CA0;
constexpr std::uint16_t data_tile_banks = 0x5E3A;
constexpr std::uint16_t data_bank_first_tile = 0x2722;
constexpr std::uint16_t data_wall_set = 0x6AAE;
constexpr std::uint16_t wall_set_stride = 4;
constexpr std::uint16_t shape_row_bytes = 0x9C;
constexpr std::uint16_t tile_header_height = 0x00;
constexpr std::uint16_t tile_header_width = 0x02;
constexpr std::uint16_t tile_header_frame_bytes = 0x11;
constexpr std::uint16_t tile_first_frame = 0x17;

constexpr std::uint8_t mode_adventure = 4;
constexpr std::uint8_t view_kind_area = 1;

/// The wilderness travel view (M5-E5b, #254), and what it reads out of
/// the area record. `docs/explored-overlay.md` §2 has the second route
/// for each of these; they are restated here rather than read out of the
/// code under test.
constexpr std::uint8_t mode_overland = 3;
constexpr std::uint8_t view_kind_overland = 2;
constexpr std::uint16_t record_overland_column = 0x186;
constexpr std::uint16_t record_overland_row = 0x188;
constexpr std::uint16_t record_shown_in_3d = 0x1CC;

/// Where the test puts the things the data segment points at. Segments of
/// their own, so a handler that used the wrong one gives a wrong answer
/// rather than a lucky one.
constexpr std::uint16_t record_segment = 0x4000;
constexpr std::uint16_t map_segment = 0x5000;
constexpr std::uint16_t map_shape_segment = 0x6000;
constexpr std::uint16_t map_bank_segment = 0x7000;
constexpr std::uint16_t font_segment = 0x8000;
constexpr std::uint16_t member_segment = 0x9000;

constexpr std::uint16_t key_tab = 0x0F09;

/// The roster-cursor keys, in both the shapes they reach the program in.
/// With Num Lock on the keypad sends the digit, which the program
/// translates to a command letter; with it off the same key sends an
/// extended keystroke whose scan code is that letter already.
constexpr std::uint16_t key_keypad_next_member = 0x4F31;  // '1'
constexpr std::uint16_t key_keypad_prev_member = 0x4737;  // '7'
constexpr std::uint16_t key_end = 0x4F00;
constexpr std::uint16_t key_home = 0x4700;

/// Keys the party's bar answers with the same cursor step and roster
/// redraw, though no player means them as a command: every other extended
/// key that is not a move, and the keypad's odd digits.
constexpr std::uint16_t key_page_up = 0x4900;
constexpr std::uint16_t key_page_down = 0x5100;
constexpr std::uint16_t key_keypad_centre = 0x4C00;  // 5, Num Lock off
constexpr std::uint16_t key_keypad_five = 0x4C35;    // 5, Num Lock on
constexpr std::uint16_t key_keypad_nine = 0x4939;
constexpr std::uint16_t key_f2 = 0x3C00;

/// Keys the bar has its own answer for, which the panel never takes.
constexpr std::uint16_t key_up = 0x4800;
constexpr std::uint16_t key_left = 0x4B00;
constexpr std::uint16_t key_right = 0x4D00;
constexpr std::uint16_t key_down = 0x5000;
constexpr std::uint16_t key_keypad_eight = 0x4838;
constexpr std::uint16_t key_letter_s = 0x1F73;

/// What the seam hands the program's blocking read back when it has taken
/// the key that read was going to be answered with (#266, seam_key_read.h):
/// the scan code and character of `-`, which the program throws away.
constexpr std::uint16_t key_ignored = 0x0C2D;

/// The map's own four planes, and the lane numbering.
constexpr std::uint16_t plane_faces_ns = 0x000;
constexpr std::uint16_t plane_faces_sw = 0x100;
constexpr std::uint16_t plane_styles = 0x300;
constexpr unsigned lane_north = 0;
constexpr unsigned lane_east = 2;
constexpr unsigned lane_south = 4;
constexpr unsigned lane_west = 6;

/// A five-byte program that does nothing but let steps happen:
/// `MOV AX,1111h ; NOP ; HLT`. The seam's points are reached because the
/// test puts CS:IP on them, not because this program goes there.
constexpr std::array<std::uint8_t, 5> idle_program{0xB8, 0x11, 0x11, 0x90,
                                                   0xF4};

struct rig {
  rig() : box(std::make_unique<machine>(memory_layout::pc, &log)) {
    sha256_digest baseline;
    EXPECT_TRUE(parse_digest(known_editions().front().fingerprint, baseline));
    box->seams().loaded(baseline, image_load_segment);
  }

  [[nodiscard]] machine& pc() const noexcept { return *box; }
  [[nodiscard]] cpu::registers& regs() const noexcept {
    return box->processor().regs();
  }
  [[nodiscard]] automap_state& map_state() const noexcept {
    return box->automap();
  }

  /// The program's data segment, where the seam insists on finding it: at
  /// a fixed offset in the image the loader placed. A handler that read
  /// whatever DS happened to hold would pass a test that set DS to
  /// anything, so this is the one segment the tests may use.
  [[nodiscard]] static std::uint16_t dgroup() noexcept {
    return static_cast<std::uint16_t>(image_load_segment +
                                      (dgroup_offset / 16));
  }

  void enable() const {
    ASSERT_EQ(box->seams().enable("automap"), seam_reason::none);
  }

  /// The physical address one of the automap's points is armed at, by
  /// index into the definition — read from the definition, because that
  /// is the mechanism under test.
  [[nodiscard]] std::uint32_t point(std::size_t which) const {
    const seam_definition* found = box->seams().find("automap");
    EXPECT_NE(found, nullptr);
    EXPECT_LT(which, found->points.size());
    return cpu::physical_address(image_load_segment, 0) +
           found->points[which].offset;
  }

  [[nodiscard]] std::uint8_t byte_at(std::uint16_t segment,
                                     std::uint16_t offset) const {
    return box->memory().ram()[cpu::physical_address(segment, offset)];
  }
  [[nodiscard]] std::uint16_t word_at(std::uint16_t segment,
                                      std::uint16_t offset) const {
    return static_cast<std::uint16_t>(
        byte_at(segment, offset) |
        (byte_at(segment, static_cast<std::uint16_t>(offset + 1)) << 8U));
  }
  void put_byte(std::uint16_t segment, std::uint16_t offset,
                std::uint8_t value) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] = value;
  }
  void put_word(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t value) const {
    put_byte(segment, offset, static_cast<std::uint8_t>(value));
    put_byte(segment, static_cast<std::uint16_t>(offset + 1),
             static_cast<std::uint8_t>(value >> 8U));
  }

  /// Put a HLT at a point's address and stand the processor on it, with a
  /// stack and the program's own data segment. Stepping then runs the
  /// handler and, if it returns, the HLT.
  void stand_on(std::uint32_t address, std::uint16_t sp = 0x0400) const {
    box->memory().ram()[address] = 0xF4;
    box->processor().reset();
    cpu::registers& r = regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = static_cast<std::uint16_t>(
        address - cpu::physical_address(image_load_segment, 0));
    r[cpu::sreg::ds] = dgroup();
    r[cpu::sreg::ss] = dgroup();
    r[cpu::reg16::sp] = sp;
  }

  /// The adventuring screen, as far as the seam's guards can see it: the
  /// mode, the view kind, no transition in flight, an area record with a
  /// geometry block in it, and a map.
  void adventuring(std::uint8_t x, std::uint8_t y, std::uint8_t facing,
                   std::uint8_t geo = 3) const {
    const std::uint16_t ds = dgroup();
    put_byte(ds, data_game_mode, mode_adventure);
    put_byte(ds, data_view_kind, view_kind_area);
    put_byte(ds, data_in_transition, 0);
    put_word(ds, data_area_record, 0x0000);
    put_word(ds, static_cast<std::uint16_t>(data_area_record + 2),
             record_segment);
    put_byte(record_segment, record_geometry_block, geo);
    put_byte(ds, data_disk_number, 3);
    put_byte(ds, data_area_id, 0);
    put_byte(ds, data_party_x, x);
    put_byte(ds, data_party_y, y);
    put_byte(ds, data_party_facing, facing);
    put_word(ds, data_map_pointer, 0x0000);
    put_word(ds, static_cast<std::uint16_t>(data_map_pointer + 2), map_segment);
    put_byte(ds, data_frame_colour, 6);
    put_byte(ds, data_ground_colour, 2);
    put_byte(ds, data_key_pushback, 0);
    put_word(ds, data_current_member, 0x0000);
    put_word(ds, static_cast<std::uint16_t>(data_current_member + 2),
             member_segment);
    put_up_the_bar(dgroup(), data_menu_3d_view);
  }

  /// The wilderness travel view, as far as the overland recorder's guards
  /// can see it: the mode, one of the three view kinds, no transition, an
  /// area record holding the party's column and row, and the word that
  /// would say the program is drawing this area in the interior view
  /// left at zero.
  void travelling(std::uint8_t column, std::uint8_t row,
                  std::uint8_t view_kind = view_kind_overland,
                  std::uint8_t disk = 6, std::uint8_t area = 0x19) const {
    const std::uint16_t ds = dgroup();
    put_byte(ds, data_game_mode, mode_overland);
    put_byte(ds, data_view_kind, view_kind);
    put_byte(ds, data_in_transition, 0);
    put_word(ds, data_area_record, 0x0000);
    put_word(ds, static_cast<std::uint16_t>(data_area_record + 2),
             record_segment);
    put_word(record_segment, record_overland_column, column);
    put_word(record_segment, record_overland_row, row);
    put_word(record_segment, record_shown_in_3d, 0);
    put_byte(ds, data_disk_number, disk);
    put_byte(ds, data_area_id, area);
    put_byte(ds, data_key_pushback, 0);
    put_up_the_bar(dgroup(), data_menu_area_view);
  }

  /// Put a command bar up, the way the program does: stand on the sixth
  /// point with the menu's far pointer where its caller's frame would
  /// have it, and step.
  ///
  /// Driven through the point rather than by setting the flag, because
  /// the point *is* the mechanism: it is the reading of that frame that
  /// decides whose screen the panel is on.
  void put_up_the_bar(std::uint16_t segment, std::uint16_t offset) const {
    constexpr std::uint16_t sp = 0x0400;
    stand_on(point(5), sp);
    put_word(dgroup(), static_cast<std::uint16_t>(sp + bar_frame_menu_offset),
             offset);
    put_word(dgroup(), static_cast<std::uint16_t>(sp + bar_frame_menu_segment),
             segment);
    box->step();
  }

  /// Somebody other than the adventuring screen asks the player
  /// something: a vendor's yes/no, a script's menu, a shop. Its bar is a
  /// string built on the stack, which is what makes it not the party's.
  void somebody_else_asks() const { put_up_the_bar(dgroup(), 0x03F0); }

  /// A wall face on one lane of one cell, with a style: 0 solid, 1 a way
  /// through. The face nibble is what says there is a face at all.
  void face(unsigned x, unsigned y, unsigned lane, std::uint8_t nibble,
            std::uint8_t style) const {
    const auto cell = static_cast<std::uint16_t>((y * 16) + x);
    const std::uint16_t plane = (lane == lane_north || lane == lane_east)
                                    ? plane_faces_ns
                                    : plane_faces_sw;
    const bool high = lane == lane_north || lane == lane_south;
    const auto at = static_cast<std::uint16_t>(plane + cell);
    const std::uint8_t was = byte_at(map_segment, at);
    put_byte(map_segment, at,
             high ? static_cast<std::uint8_t>((was & 0x0FU) | (nibble << 4U))
                  : static_cast<std::uint8_t>((was & 0xF0U) | nibble));

    const auto style_at = static_cast<std::uint16_t>(plane_styles + cell);
    const std::uint8_t bits = byte_at(map_segment, style_at);
    const auto shift = static_cast<unsigned>(lane & 6U);
    put_byte(map_segment, style_at,
             static_cast<std::uint8_t>((bits & ~(0x03U << shift)) |
                                       (style << shift)));
  }

  /// Both sides of a border, which is what a wall a player can neither
  /// see nor walk through actually is.
  void wall_between(unsigned x, unsigned y, unsigned lane) const {
    static constexpr std::array<int, 8> dx{0, 0, 1, 0, 0, 0, -1, 0};
    static constexpr std::array<int, 8> dy{-1, 0, 0, 0, 1, 0, 0, 0};
    face(x, y, lane, 1, 0);
    const auto nx = static_cast<unsigned>(static_cast<int>(x) + dx[lane]);
    const auto ny = static_cast<unsigned>(static_cast<int>(y) + dy[lane]);
    if (nx < automap_map_side && ny < automap_map_side) {
      face(nx, ny, (lane + 4) % 8, 1, 0);
    }
  }

  /// The tiles the 3D renderer blits for a wall face of kind `nibble`,
  /// as far as the panel's colour histogram is concerned: one shape, one
  /// tile, one byte column of one scanline, every pixel of it `colour`.
  ///
  /// Laid out from the facts rather than by calling the seam's own
  /// reader — the shape-tile table, the shape geometry, the bank's first
  /// code and the tile-set header are what the program holds, and a test
  /// that took them from the code under test would be agreeing with
  /// itself.
  void wall_texture(std::uint8_t nibble, std::uint8_t colour) const {
    const std::uint16_t ds = dgroup();
    put_word(ds, data_shape_tiles, 0x0000);
    put_word(ds, static_cast<std::uint16_t>(data_shape_tiles + 2),
             map_shape_segment);
    // One shape, covering one tile, starting at slot 0.
    put_byte(ds, data_shape_first_slot, 0);
    put_byte(ds, data_shape_columns, 1);
    put_byte(ds, data_shape_rows, 1);
    put_byte(map_shape_segment,
             static_cast<std::uint16_t>((nibble - 1) * shape_row_bytes), 1);

    put_word(ds, data_bank_first_tile, 1);
    put_word(ds, data_tile_banks, 0x0000);
    put_word(ds, static_cast<std::uint16_t>(data_tile_banks + 2),
             map_bank_segment);
    put_word(map_bank_segment, tile_header_height, 1);
    put_word(map_bank_segment, tile_header_width, 1);
    put_word(map_bank_segment, tile_header_frame_bytes, 4);
    for (unsigned plane = 0; plane < 4; ++plane) {
      put_byte(map_bank_segment,
               static_cast<std::uint16_t>(tile_first_frame + plane),
               ((colour >> plane) & 1U) != 0 ? 0xFF : 0x00);
    }
  }

  /// The program's 8x8 font, where the seam has to find it: a far pointer
  /// in the data segment at sixty-four glyphs of eight bytes.
  ///
  /// Every row of glyph *g* is the byte *g*, so a glyph that reaches the
  /// panel says which index it was drawn from — which is the half of this
  /// that could go wrong quietly. The character-to-index mapping is the
  /// program's own (upper-cased, modulo sixty-four) and is restated here
  /// by the expectations rather than shared with the code under test.
  void install_font() const {
    const std::uint16_t ds = dgroup();
    put_word(ds, data_font_pointer, 0x0000);
    put_word(ds, static_cast<std::uint16_t>(data_font_pointer + 2),
             font_segment);
    for (unsigned glyph = 0; glyph < 64; ++glyph) {
      for (unsigned row = 0; row < 8; ++row) {
        put_byte(font_segment, static_cast<std::uint16_t>((glyph * 8) + row),
                 static_cast<std::uint8_t>(glyph));
      }
    }
  }

  /// One pixel of the rendered panel, before it reaches the planes.
  [[nodiscard]] std::uint8_t panel_pixel(unsigned x, unsigned y) const {
    return map_state()
        .pixels()[(static_cast<std::size_t>(y) * automap_panel_width) + x];
  }

  /// A key in the BIOS keystroke buffer, the way a typed one arrives.
  void type(std::uint16_t keystroke) const {
    const std::uint16_t tail = word_at(bda::segment, bda::keyboard_buffer_tail);
    put_word(bda::segment, tail, keystroke);
    auto next = static_cast<std::uint16_t>(tail + 2U);
    if (next >= bda::keyboard_buffer_end) {
      next = bda::keyboard_buffer;
    }
    put_word(bda::segment, bda::keyboard_buffer_tail, next);
  }

  [[nodiscard]] std::size_t keys_waiting() const {
    const std::uint16_t head = word_at(bda::segment, bda::keyboard_buffer_head);
    const std::uint16_t tail = word_at(bda::segment, bda::keyboard_buffer_tail);
    const auto span = static_cast<std::uint16_t>(bda::keyboard_buffer_end -
                                                 bda::keyboard_buffer);
    return static_cast<std::size_t>((tail + span - head) % span) / 2U;
  }

  /// Step the keyboard-poll point `times` times. Three is what it takes
  /// for a position to be believed; a fourth is the first pass that can
  /// draw anything.
  void poll(unsigned times) const {
    for (unsigned i = 0; i < times; ++i) {
      stand_on(point(0));
      box->step();
    }
  }

  /// One pixel of the panel, as it stands in the planes.
  [[nodiscard]] std::uint8_t screen_pixel(unsigned x, unsigned y) const {
    const auto offset = static_cast<std::uint16_t>((y * 40U) + (x / 8U));
    const unsigned shift = 7U - (x % 8U);
    std::uint8_t colour = 0;
    for (unsigned plane = 0; plane < ega::plane_count; ++plane) {
      const std::uint8_t bits =
          video->plane_byte(static_cast<unsigned>(plane), offset);
      colour =
          static_cast<std::uint8_t>(colour | (((bits >> shift) & 1U) << plane));
    }
    return colour;
  }

  /// The EGA, attached so there is something for a plane write to reach.
  void attach_video() {
    video = std::make_unique<ega>(*box);
    box->attach(*video);
  }

  test::recording_diagnostics log;
  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
};

// ---------------------------------------------------------------------------
// The store, on its own
// ---------------------------------------------------------------------------

TEST(AutomapState, RecordsAreKeyedOnAllThreeBytesOfAMapIdentity) {
  automap_state state;
  automap_record& first = state.record_for(3, 0, 1);
  state.reveal(first, 4, 4);

  // Same disk and area, a different geometry block: a different map, and
  // it must not inherit the first one's explored cells. This is the trap
  // automap.h names — a castle quadrant swapped in place keeps its area.
  const automap_record& swapped = state.record_for(3, 0, 2);
  EXPECT_FALSE(automap_state::seen(swapped, 4, 4));
  EXPECT_TRUE(automap_state::seen(*state.find(3, 0, 1), 4, 4));
  EXPECT_EQ(state.records_used(), 2u);
  EXPECT_EQ(state.find(3, 0, 9), nullptr);
}

TEST(AutomapState, RevealingIsIdempotentAndOnlyChangeMovesTheSerial) {
  automap_state state;
  automap_record& map = state.record_for(1, 1, 1);
  const std::uint32_t before = state.serial();
  EXPECT_TRUE(state.reveal(map, 2, 3));
  EXPECT_NE(state.serial(), before);

  const std::uint32_t after = state.serial();
  EXPECT_FALSE(state.reveal(map, 2, 3));
  EXPECT_EQ(state.serial(), after) << "nothing changed, so nothing moved";
  EXPECT_TRUE(automap_state::seen(map, 2, 3));
  EXPECT_TRUE(automap_state::seen(map, 2 + 16, 3 + 16))
      << "coordinates wrap at four bits, as the program's own do";
}

TEST(AutomapState, MarksDedupeByPositionAndTheFirstKindWins) {
  automap_state state;
  automap_record& map = state.record_for(1, 1, 1);
  state.mark(map, 5, 5, automap_marker::entrance);
  state.mark(map, 5, 5, automap_marker::exit);
  EXPECT_EQ(map.marker_count, 1);
  EXPECT_EQ(automap_state::marker_at(map, 5, 5), automap_marker::entrance);
  EXPECT_EQ(automap_state::marker_at(map, 5, 6), automap_marker::none);

  for (unsigned i = 0; i < automap_max_markers + 4; ++i) {
    state.mark(map, i, 0, automap_marker::exit);
  }
  EXPECT_EQ(map.marker_count, automap_max_markers)
      << "a bound, not a growth policy";
}

TEST(AutomapState, APositionIsNotBelievedUntilItHoldsStill) {
  automap_state state;
  EXPECT_FALSE(state.observe(3, 0, 1, 7, 5));
  EXPECT_FALSE(state.observe(3, 0, 1, 7, 5));
  EXPECT_TRUE(state.observe(3, 0, 1, 7, 5));
  EXPECT_TRUE(state.settled());
  EXPECT_EQ(state.settled_x(), 7);

  // Nothing was marked: the first position this ever settles on is
  // wherever the party happened to be, not an arrival.
  EXPECT_EQ(state.find(3, 0, 1), nullptr);
}

TEST(AutomapState, AMapChangeMarksTheCellTheePartyLeftAndTheOneItArrivesAt) {
  automap_state state;
  for (int i = 0; i < 3; ++i) {
    state.observe(3, 0, 1, 7, 5);
  }
  ASSERT_TRUE(state.settled());
  state.observe(3, 0, 1, 0, 4);  // walked to the gate

  // A new map, and the position words still hold the old cell for a
  // moment. Nothing is believed until it stops moving.
  EXPECT_FALSE(state.observe(3, 8, 1, 0, 4));
  EXPECT_FALSE(state.observe(3, 8, 1, 15, 4));
  EXPECT_FALSE(state.observe(3, 8, 1, 15, 4));
  EXPECT_TRUE(state.observe(3, 8, 1, 15, 4));

  const automap_record* left = state.find(3, 0, 1);
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(automap_state::marker_at(*left, 0, 4), automap_marker::exit);
  const automap_record* arrived = state.find(3, 8, 1);
  ASSERT_NE(arrived, nullptr);
  EXPECT_EQ(automap_state::marker_at(*arrived, 15, 4),
            automap_marker::entrance);
}

TEST(AutomapState, AStoreHoldsMoreThanAPlaythroughAndThenReusesTheOldest) {
  // #653: the most any of the three programs can claim is about 114
  // (automap.h), and the store holds more than twice that.
  static_assert(automap_state::max_records >= std::size_t{2} * 114);
  auto state = std::make_unique<automap_state>();
  for (unsigned i = 0; i < automap_state::max_records; ++i) {
    state->reveal(
        state->record_for_numbered(2, 49, 48, (i % 16U) * 16U, (i / 16U) * 16U),
        0, 0);
  }
  EXPECT_EQ(state->records_used(), automap_state::max_records);
  ASSERT_NE(state->find_numbered(2, 49, 48, 0, 0), nullptr)
      << "the first page is still there at the last";

  state->reveal(state->record_for(1, 16, 16), 3, 3);
  EXPECT_EQ(state->records_used(), automap_state::max_records);
  EXPECT_EQ(state->find_numbered(2, 49, 48, 0, 0), nullptr)
      << "one more takes the oldest-claimed slot";
  EXPECT_NE(state->find_numbered(2, 49, 48, 16, 0), nullptr);
  EXPECT_NE(state->find(1, 16, 16), nullptr);
}

TEST(AutomapState, TheCellLeftIsNotANewMapsUntilThePartyIsPlaced) {
  // #651: a script prints and waits before it places the party, the
  // position words holding the cell left for any number of looks.
  automap_state state;
  for (int i = 0; i < 3; ++i) {
    state.observe(1, 16, 16, 3, 0);
  }
  ASSERT_TRUE(state.settled());
  for (int i = 0; i < 6; ++i) {
    EXPECT_FALSE(state.observe(automap_map_kind::grid, 1, 33, 33, 3, 0,
                               /*placed=*/false));
  }
  EXPECT_EQ(state.find(1, 33, 33), nullptr);

  // The script puts the party on its square: believed as any position is.
  EXPECT_FALSE(state.observe(automap_map_kind::grid, 1, 33, 33, 1, 1, false));
  EXPECT_FALSE(state.observe(automap_map_kind::grid, 1, 33, 33, 1, 1, false));
  EXPECT_TRUE(state.observe(automap_map_kind::grid, 1, 33, 33, 1, 1, false));
  const automap_record* arrived = state.find(1, 33, 33);
  ASSERT_NE(arrived, nullptr);
  EXPECT_EQ(automap_state::marker_at(*arrived, 1, 1), automap_marker::entrance);

  // And placed on the cell left, the party's bar says so.
  automap_state again;
  for (int i = 0; i < 3; ++i) {
    again.observe(1, 16, 16, 3, 0);
  }
  for (int i = 0; i < 3; ++i) {
    EXPECT_FALSE(again.observe(automap_map_kind::grid, 1, 33, 33, 3, 0, false));
  }
  EXPECT_FALSE(again.observe(automap_map_kind::grid, 1, 33, 33, 3, 0, true));
  EXPECT_FALSE(again.observe(automap_map_kind::grid, 1, 33, 33, 3, 0, true));
  EXPECT_TRUE(again.observe(automap_map_kind::grid, 1, 33, 33, 3, 0, true));
}

TEST(AutomapState, AMapComeBackToFromAnOverlandHasItsOwnWayIn) {
  // One grid holds several places, each entered from its own square of the
  // overland, and the party comes to the second on the square it left the
  // first by.
  automap_state state;
  const auto look = [&](std::uint8_t x, std::uint8_t y) {
    return state.observe(automap_map_kind::grid, 3, 83, 83, x, y,
                         /*placed=*/state.arrived_on(3, 83, 83, 0));
  };
  for (int i = 0; i < 3; ++i) {
    look(6, 15);
  }
  state.set_arrived_map(3, 83, 83, 0);
  ASSERT_TRUE(look(6, 14));

  for (int i = 0; i < 3; ++i) {
    state.leave_for_overland(6, 14);
  }
  EXPECT_FALSE(state.settled());
  for (int i = 0; i < 6; ++i) {
    EXPECT_FALSE(look(6, 14));
  }
  EXPECT_FALSE(look(12, 7));
  EXPECT_FALSE(look(12, 7));
  EXPECT_TRUE(look(12, 7));
  const automap_record* map = state.find(3, 83, 83);
  ASSERT_NE(map, nullptr);
  EXPECT_EQ(automap_state::marker_at(*map, 6, 14), automap_marker::exit);
  EXPECT_EQ(automap_state::marker_at(*map, 12, 7), automap_marker::entrance);
}

TEST(AutomapState, TheStatusRowIsNotThePanels) {
  // The program clears its status row as the clock ticks. A panel that
  // called that "something took my cells" would flicker once a minute.
  EXPECT_FALSE(automap_state::rect_meets_panel(0x0F, 0x26, 0x0F, 0x11));
  EXPECT_TRUE(automap_state::rect_meets_panel(0x0E, 0x26, 0x0E, 0x11));
  EXPECT_TRUE(automap_state::rect_meets_panel(0x18, 0x27, 0x00, 0x00));
  EXPECT_FALSE(automap_state::rect_meets_panel(0x18, 0x10, 0x00, 0x00))
      << "the left-hand viewport is not the panel's";
}

TEST(AutomapState, AnOverlandMapIsSixteenBySixAndThirtyAndDoesNotWrap) {
  // The grid's coordinates wrap at four bits because the program's own
  // addressing does. The overland's must not: a row of 36 is off the map,
  // and wrapping it would reveal a cell nobody has walked.
  EXPECT_EQ(automap_cell_index(automap_map_kind::grid, 2, 3), 3u * 16u + 2u);
  EXPECT_EQ(automap_cell_index(automap_map_kind::grid, 2 + 16, 3 + 16),
            3u * 16u + 2u);
  EXPECT_EQ(automap_cell_index(automap_map_kind::overland, 2, 35),
            35u * 16u + 2u);
  EXPECT_EQ(automap_cell_index(automap_map_kind::overland, 2, 36),
            automap_no_cell);
  EXPECT_EQ(automap_cell_index(automap_map_kind::overland, 16, 3),
            automap_no_cell);

  automap_state state;
  automap_record& map = state.record_for_overland(6, 0x19);
  EXPECT_TRUE(state.reveal(map, 15, 35)) << "the far corner is on the map";
  EXPECT_TRUE(automap_state::seen(map, 15, 35));
  EXPECT_FALSE(state.reveal(map, 0, 36)) << "and this one is not";
  EXPECT_FALSE(automap_state::seen(map, 0, 36));
  EXPECT_FALSE(automap_state::seen(map, 15, 3)) << "and nothing wrapped onto";
}

TEST(AutomapState, AnOverlandRecordIsNotAGridRecordOnTheSameDiskAndArea) {
  automap_state state;
  state.reveal(state.record_for_overland(6, 0x19), 3, 32);
  state.reveal(state.record_for(6, 0x19, 0), 3, 12);
  EXPECT_EQ(state.records_used(), 2u) << "the kind is part of the key";

  const automap_record* overland = state.find_overland(6, 0x19);
  ASSERT_NE(overland, nullptr);
  EXPECT_TRUE(automap_state::seen(*overland, 3, 32));
  EXPECT_FALSE(automap_state::seen(*overland, 3, 12));

  const automap_record* grid = state.find(6, 0x19, 0);
  ASSERT_NE(grid, nullptr);
  EXPECT_TRUE(automap_state::seen(*grid, 3, 12));
}

TEST(AutomapState, SteppingBetweenTheOverlandAndAnInteriorIsAMapChange) {
  automap_state state;
  for (int i = 0; i < 3; ++i) {
    state.observe_overland(6, 0x19, 3, 32);
  }
  ASSERT_TRUE(state.settled());
  EXPECT_EQ(state.settled_kind(), automap_map_kind::overland);

  // The same disk, the same area, the same cell — and a different screen.
  // Believing it straight away would put the party's overland cell onto
  // an interior map.
  EXPECT_FALSE(state.observe(6, 0x19, 0, 3, 32));
  EXPECT_FALSE(state.observe(6, 0x19, 0, 3, 32));
  EXPECT_TRUE(state.observe(6, 0x19, 0, 3, 32));
  EXPECT_EQ(state.settled_kind(), automap_map_kind::grid);
}

TEST(AutomapState, TheOverlandBelievesTheFirstLook) {
  // Its recorder only looks at a window the program drew from that very
  // position, so there is no stale cell to wait out — and across a band
  // edge the party is often a step on before a second look comes.
  automap_state state;
  EXPECT_TRUE(state.observe_overland(6, 0x19, 15, 26));
  EXPECT_TRUE(state.observe_overland(7, 0x1A, 3, 26));
  EXPECT_EQ(state.settled_area(), 0x1A);
  EXPECT_EQ(state.settled_x(), 3);
}

TEST(AutomapState, TheOverlandCarriesNoMarks) {
  // Nothing draws them there, and a marker's coordinates are four-bit,
  // which a row of 32 is not. A silent wrap would mark a cell nobody has
  // been to.
  automap_state state;
  automap_record& map = state.record_for_overland(6, 0x19);
  state.mark(map, 3, 32, automap_marker::entrance);
  EXPECT_EQ(map.marker_count, 0u);
}

// --- A script's numbering (#609) ---------------------------------------------

TEST(AutomapState, ANumberedMapIsKeptInPagesOfSixteenSquares) {
  // The status line prints a byte each way; sixteen by sixteen of them is
  // a page, the page's column in the low nibble and its row in the high.
  EXPECT_EQ(automap_numbered_page(0, 15), 0x00u);
  EXPECT_EQ(automap_numbered_page(9, 16), 0x10u);
  EXPECT_EQ(automap_numbered_page(83, 56), 0x35u);
  EXPECT_EQ(automap_numbered_page(255, 255), 0xFFu);

  automap_state state;
  automap_record& top = state.record_for_numbered(1, 32, 32, 3, 15);
  automap_record& below = state.record_for_numbered(1, 32, 32, 3, 16);
  EXPECT_NE(&top, &below);
  EXPECT_EQ(&state.record_for_numbered(1, 32, 32, 15, 0), &top);
  EXPECT_EQ(top.kind, automap_map_kind::numbered);
  EXPECT_EQ(below.page, 0x10u);
  EXPECT_EQ(state.find(1, 32, 32), nullptr) << "not the stored grid's record";
}

TEST(AutomapState, StandingOnANumberedSquareKeepsWhatItIsDrawnFrom) {
  automap_state state;
  automap_record& page = state.record_for_numbered(1, 32, 32, 13, 19);
  const std::uint32_t before = state.serial();
  EXPECT_TRUE(state.stand_on_numbered(page, 13, 19, 11, 4, 2));
  EXPECT_GT(state.serial(), before);
  EXPECT_TRUE(automap_state::seen(page, 13, 19));
  EXPECT_EQ(automap_state::numbered_stored_x(page, 13, 19), 11u);
  EXPECT_EQ(automap_state::numbered_stored_y(page, 13, 19), 4u);
  EXPECT_EQ(automap_state::numbered_turns(page, 13, 19), 2u);

  const std::uint32_t again = state.serial();
  EXPECT_FALSE(state.stand_on_numbered(page, 13, 19, 11, 4, 2))
      << "the same square from the same stored square is nothing new";
  EXPECT_EQ(state.serial(), again);

  EXPECT_FALSE(
      state.stand_on_numbered(state.record_for(1, 16, 16), 3, 3, 3, 3, 0))
      << "a grid's record has no numbering";
}

TEST(AutomapState, ACrossedBorderIsMarkedOnBothSidesAcrossAPageEdge) {
  automap_state state;
  automap_record& top = state.record_for_numbered(1, 32, 32, 9, 15);
  automap_record& below = state.record_for_numbered(1, 32, 32, 9, 16);
  state.stand_on_numbered(top, 9, 15, 15, 3, 0);
  state.stand_on_numbered(below, 9, 16, 15, 4, 0);
  state.cross_numbered(top, 9, 15, below, 4);  // south
  EXPECT_TRUE(automap_state::numbered_crossed(top, 9, 15, 4));
  EXPECT_TRUE(automap_state::numbered_crossed(below, 9, 16, 0));
  EXPECT_FALSE(automap_state::numbered_crossed(top, 9, 15, 0));
  EXPECT_EQ(automap_state::numbered_turns(top, 9, 15), 0u)
      << "the crossings sit beside the turns, not over them";
}

TEST(AutomapState, ANumberedMapsMarksGoOnThePageTheSquareIsOn) {
  // From the town into the ruins and on: the town's exit on its grid, the
  // ruins' entrance on the page the line's first square is on, and a step
  // onto the next page is no map change.
  automap_state state;
  for (int i = 0; i < 3; ++i) {
    state.observe(1, 16, 16, 15, 8);
  }
  for (int i = 0; i < 3; ++i) {
    state.observe(automap_map_kind::numbered, 1, 32, 32, 0, 15);
  }
  ASSERT_TRUE(state.settled());
  const automap_record* town = state.find(1, 16, 16);
  ASSERT_NE(town, nullptr);
  EXPECT_EQ(automap_state::marker_at(*town, 15, 8), automap_marker::exit);
  const automap_record* ruins = state.find_numbered(1, 32, 32, 0, 15);
  ASSERT_NE(ruins, nullptr);
  EXPECT_EQ(automap_state::marker_at(*ruins, 0, 15), automap_marker::entrance);

  EXPECT_TRUE(state.observe(automap_map_kind::numbered, 1, 32, 32, 0, 16));
  EXPECT_EQ(state.settled_y(), 16) << "believed at once: the same map";
}

TEST(AutomapState, ALevelIsPartOfANumberedPagesIdentity) {
  // The mine's levels (#652): each numbers its squares from the same one on
  // the same grid, so the same square of two levels is two pages.
  automap_state state;
  automap_record& one = state.record_for_numbered(2, 49, 48, 47, 50, 1);
  automap_record& two = state.record_for_numbered(2, 49, 48, 47, 50, 2);
  EXPECT_NE(&one, &two);
  EXPECT_EQ(two.level, 2u);
  state.stand_on_numbered(one, 47, 50, 4, 12, 0);
  state.stand_on_numbered(two, 47, 50, 15, 0, 0);
  EXPECT_EQ(automap_state::numbered_stored_x(one, 47, 50), 4u)
      << "level 2 drew nothing over level 1";
  EXPECT_EQ(state.find_numbered(2, 49, 48, 47, 50), nullptr);
  EXPECT_TRUE(state.holds_levels());

  // A level changed under the party, the area the same, is a map change.
  for (int i = 0; i < 3; ++i) {
    state.observe(automap_map_kind::numbered, 2, 49, 48, 48, 50, true, 2);
  }
  ASSERT_TRUE(state.settled());
  EXPECT_FALSE(
      state.observe(automap_map_kind::numbered, 2, 49, 48, 52, 54, true, 3))
      << "waited out like any arrival";
  const automap_record* left = state.find_numbered(2, 49, 48, 48, 50, 2);
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(automap_state::marker_at(*left, 48, 50), automap_marker::exit);
  for (int i = 0; i < 2; ++i) {
    state.observe(automap_map_kind::numbered, 2, 49, 48, 52, 54, true, 3);
  }
  EXPECT_EQ(state.settled_level(), 3u);
}

TEST(AutomapState, ClearingDropsEverything) {
  automap_state state;
  automap_record& map = state.record_for(1, 2, 3);
  state.reveal(map, 1, 1);
  state.set_panel_open(true);
  state.set_panel_on_screen(true);
  state.clear();
  EXPECT_EQ(state.records_used(), 0u);
  EXPECT_FALSE(state.panel_open());
  EXPECT_FALSE(state.panel_on_screen());
  EXPECT_FALSE(state.settled());
  EXPECT_EQ(state.serial(), 0u);
}

// ---------------------------------------------------------------------------
// The hotkey, at the funnel
// ---------------------------------------------------------------------------

TEST(AutomapHotkey, TabIsTakenOutOfTheBufferBeforeTheProgramAsks) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(key_tab);
  ASSERT_EQ(r.keys_waiting(), 1u);

  r.poll(1);
  EXPECT_EQ(r.keys_waiting(), 0u)
      << "the program polls and the queue is as it would have been";
  EXPECT_TRUE(r.map_state().panel_open());
}

TEST(AutomapHotkey, WithTheSeamOffTabIsTheProgramsKey) {
  const rig r;
  r.adventuring(7, 5, lane_north);
  r.type(key_tab);
  r.poll(1);
  EXPECT_EQ(r.keys_waiting(), 1u);
  EXPECT_FALSE(r.map_state().panel_open());
}

TEST(AutomapHotkey, OnlyTheHeadIsClaimedSoOrderAndCountAreKept) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(0x1E61);  // an ordinary letter, first
  r.type(key_tab);

  r.poll(1);
  EXPECT_EQ(r.keys_waiting(), 2u) << "the Tab is not at the head yet";
  EXPECT_FALSE(r.map_state().panel_open());
  EXPECT_EQ(r.word_at(bda::segment,
                      r.word_at(bda::segment, bda::keyboard_buffer_head)),
            0x1E61);
}

TEST(AutomapHotkey, ACharacterAloneIsNotEnoughToBeThisSeamsKey) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(0x1709);  // Ctrl-I: the same character, the program's key
  r.poll(1);
  EXPECT_EQ(r.keys_waiting(), 1u);
  EXPECT_FALSE(r.map_state().panel_open());
}

TEST(AutomapHotkey, NothingIsTakenWhileAnExtendedKeyIsHalfDelivered) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.put_byte(rig::dgroup(), data_key_pushback, 0x48);
  r.type(key_tab);
  r.poll(1);
  EXPECT_EQ(r.keys_waiting(), 1u)
      << "the two halves of an extended key have to stay adjacent";
}

TEST(AutomapHotkey, TheReadRoutineClaimsItToo) {
  // An unconditional wait for a key is not preceded by a poll, so the
  // read routine is the only place a Tab typed into one can be taken.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(key_tab);
  r.stand_on(r.point(1));
  r.pc().step();
  EXPECT_TRUE(r.map_state().panel_open());
  EXPECT_EQ(r.keys_waiting(), 1u) << "and the read is answered, not emptied";
}

TEST(AutomapHotkey, TheBlockingReadIsAnsweredWithSomethingIgnorable) {
  // The one thing the poll may not do and this point must: put a key back
  // (#266). The program at a blocking read has committed to being handed
  // one, and a read this seam empties goes to sleep inside the BIOS -
  // where no point of this engine is reached, and the *next* key the
  // player types is handed to the program unseen. So exactly one keystroke
  // comes back, and it is the one the program's own menu-bar routine
  // throws away.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(key_tab);
  r.stand_on(r.point(1));
  r.pc().step();

  ASSERT_EQ(r.keys_waiting(), 1u) << "the read is answered, not emptied";
  const std::uint16_t head = r.word_at(bda::segment, bda::keyboard_buffer_head);
  EXPECT_EQ(r.word_at(bda::segment, head), key_ignored);
}

TEST(AutomapHotkey, TheKeyBehindOneClaimedAtTheReadStillReachesTheProgram) {
  // The defect #266 was filed for, from the player's end: Tab claimed at
  // the blocking read and nothing put back left the program asleep in the
  // BIOS, and the keystroke typed after it went straight past every point
  // this seam has. The letter is still at the head of the ring, which is
  // where the program's own read will find it.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(key_tab);
  r.type(0x1E61);  // an ordinary letter, typed while the program waits
  r.stand_on(r.point(1));
  r.pc().step();

  ASSERT_TRUE(r.map_state().panel_open());
  ASSERT_EQ(r.keys_waiting(), 2u);
  const std::uint16_t head = r.word_at(bda::segment, bda::keyboard_buffer_head);
  EXPECT_EQ(r.word_at(bda::segment, head), 0x1E61)
      << "the program is handed the key it would have been handed";
}

TEST(AutomapHotkey, ARosterCursorKeyTakenAtTheReadIsAnsweredToo) {
  // Every claim at this point is answered, not only Tab's: the same call
  // takes a roster-cursor key off the ring while the panel is up, and a
  // key taken is a key the read is short whichever one it was.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(key_tab);
  r.poll(1);
  ASSERT_TRUE(r.map_state().panel_open());

  r.type(key_keypad_next_member);
  r.stand_on(r.point(1));
  r.pc().step();

  ASSERT_EQ(r.keys_waiting(), 1u);
  const std::uint16_t head = r.word_at(bda::segment, bda::keyboard_buffer_head);
  EXPECT_EQ(r.word_at(bda::segment, head), key_ignored);
  EXPECT_TRUE(r.map_state().panel_open()) << "and it is still up";
}

TEST(AutomapHotkey, ADataSegmentThatIsNotTheProgramsIsDeclined) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(key_tab);
  r.stand_on(r.point(0));
  r.regs()[cpu::sreg::ds] = 0x1234;
  r.pc().step();

  EXPECT_EQ(r.keys_waiting(), 1u) << "declined, and nothing touched";
  EXPECT_FALSE(r.map_state().panel_open());
  const seam_status status = r.pc().seams().status("automap");
  EXPECT_GT(status.declined, 0u);
}

// ---------------------------------------------------------------------------
// Watching the party
// ---------------------------------------------------------------------------

TEST(AutomapWalk, SightCarriesForwardAndSidewaysUntilAWallStopsIt) {
  const rig r;
  r.enable();
  // An open sixteen-by-sixteen field with a wall two cells north of the
  // party, facing north from (7, 5).
  r.adventuring(7, 5, lane_north);
  r.wall_between(7, 3, lane_north);

  r.poll(4);
  const automap_record* map = r.map_state().find(3, 0, 3);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 7, 5)) << "where it stands";
  EXPECT_TRUE(automap_state::seen(*map, 7, 4));
  EXPECT_TRUE(automap_state::seen(*map, 7, 3)) << "up to the wall";
  EXPECT_FALSE(automap_state::seen(*map, 7, 2)) << "and not past it";
  EXPECT_TRUE(automap_state::seen(*map, 6, 5)) << "and to each side";
  EXPECT_TRUE(automap_state::seen(*map, 8, 5));
  EXPECT_FALSE(automap_state::seen(*map, 5, 5)) << "but not two aside";
}

TEST(AutomapWalk, AWallOnTheFarCellStopsSightJustTheSame) {
  // The program's data often records a border's wall on one side only.
  // Checking the near face alone let sight leak through it.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.face(7, 4, lane_south, 1, 0);  // the far cell's face, and nothing else

  r.poll(4);
  const automap_record* map = r.map_state().find(3, 0, 3);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 7, 5));
  EXPECT_FALSE(automap_state::seen(*map, 7, 4));
}

TEST(AutomapWalk, SightDoesNotWrapRoundTheEdgeOfTheMap) {
  const rig r;
  r.enable();
  r.adventuring(7, 0, lane_north);  // on the top row, looking off the map
  r.poll(4);
  const automap_record* map = r.map_state().find(3, 0, 3);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 7, 0));
  EXPECT_FALSE(automap_state::seen(*map, 7, 15))
      << "the grid wraps; what a player can see does not";
}

TEST(AutomapWalk, NothingIsBelievedWhileTheProgramIsMovingTheParty) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.put_byte(rig::dgroup(), data_in_transition, 1);
  r.poll(6);
  EXPECT_EQ(r.map_state().records_used(), 0u);
  EXPECT_FALSE(r.map_state().settled());
}

TEST(AutomapWalk, NothingIsWatchedOffTheAdventuringScreen) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.put_byte(rig::dgroup(), data_game_mode, 5);  // a fight
  r.poll(6);
  EXPECT_EQ(r.map_state().records_used(), 0u);
}

TEST(AutomapWalk, AnOverlandViewIsNotThisPanelsMap) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.put_byte(rig::dgroup(), data_view_kind, 2);
  r.poll(6);
  EXPECT_EQ(r.map_state().records_used(), 0u);
}

// ---------------------------------------------------------------------------
// The overland, recorded by this seam and drawn by neither (M5-E5b, #254)
// ---------------------------------------------------------------------------

TEST(AutomapOverland, TheTrailIsRecordedWithThePanelNeverAskedFor) {
  const rig r;
  r.enable();
  r.travelling(3, 32);
  r.poll(4);

  const automap_record* map = r.map_state().find_overland(6, 0x19);
  ASSERT_NE(map, nullptr) << "a player with only the automap on still has one";
  EXPECT_EQ(map->kind, automap_map_kind::overland);
  EXPECT_TRUE(automap_state::seen(*map, 3, 32));
  EXPECT_FALSE(r.map_state().panel_open());
  EXPECT_FALSE(r.map_state().panel_on_screen()) << "and nothing was drawn";
}

TEST(AutomapOverland, OnlyTheCellThePartyStandsOn) {
  // There is no fog on this screen — all twenty-five cells of the window
  // are drawn whatever the party has done — so "explored" can only mean
  // walked, and the neighbours are not it.
  const rig r;
  r.enable();
  r.travelling(3, 32);
  r.poll(4);
  const automap_record* map = r.map_state().find_overland(6, 0x19);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 3, 32));
  EXPECT_FALSE(automap_state::seen(*map, 3, 31));
  EXPECT_FALSE(automap_state::seen(*map, 2, 32));
}

TEST(AutomapOverland, AWalkLeavesATrail) {
  const rig r;
  r.enable();
  r.travelling(3, 32);
  r.poll(4);
  for (std::uint8_t row = 31; row >= 29; --row) {
    r.put_word(record_segment, record_overland_row, row);
    r.poll(2);
  }
  const automap_record* map = r.map_state().find_overland(6, 0x19);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 3, 32));
  EXPECT_TRUE(automap_state::seen(*map, 3, 31));
  EXPECT_TRUE(automap_state::seen(*map, 3, 30));
  EXPECT_TRUE(automap_state::seen(*map, 3, 29));
  EXPECT_FALSE(automap_state::seen(*map, 3, 28));
}

TEST(AutomapOverland, NothingIsRecordedWhileTheAreaIsShownInTheInteriorView) {
  // The word in the area record that makes the program draw these areas
  // in 3D leaves the view-kind byte reading 2, 3 or 4. A recorder that
  // trusted the kind byte would be reading a position the screen is not
  // about.
  const rig r;
  r.enable();
  r.travelling(3, 32);
  r.put_word(record_segment, record_shown_in_3d, 1);
  r.poll(6);
  EXPECT_EQ(r.map_state().records_used(), 0u);
}

TEST(AutomapOverland, NothingIsRecordedOffTheTravelView) {
  const rig r;
  r.enable();
  r.travelling(3, 32);
  r.put_byte(rig::dgroup(), data_view_kind, 1);  // the interior kind
  r.poll(6);
  EXPECT_EQ(r.map_state().records_used(), 0u);

  const rig other;
  other.enable();
  other.travelling(3, 32);
  other.put_byte(rig::dgroup(), data_in_transition, 1);
  other.poll(6);
  EXPECT_EQ(other.map_state().records_used(), 0u);
}

TEST(AutomapOverland, APositionOutsideTheMapIsDeclinedRatherThanRecorded) {
  const rig r;
  r.enable();
  r.travelling(3, 32);
  r.put_word(record_segment, record_overland_row, 200);
  r.poll(4);
  EXPECT_EQ(r.map_state().records_used(), 0u);
  EXPECT_GT(r.pc().seams().status("automap").declined, 0u);
}

TEST(AutomapOverland, AnAreaRecordOutsideConventionalMemoryIsNotFollowed) {
  const rig r;
  r.enable();
  r.travelling(3, 32);
  r.put_word(rig::dgroup(), static_cast<std::uint16_t>(data_area_record + 2),
             0xA000);
  r.poll(4);
  EXPECT_EQ(r.map_state().records_used(), 0u);
}

TEST(AutomapWalk, AMapPointerOutsideConventionalMemoryIsDeclined) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  // The video window. Reading it would load the adapter's latches, which
  // is a seam changing the machine in order to look at it.
  r.put_word(rig::dgroup(), static_cast<std::uint16_t>(data_map_pointer + 2),
             0xA000);
  r.poll(4);
  EXPECT_EQ(r.map_state().records_used(), 0u);
  EXPECT_GT(r.pc().seams().status("automap").declined, 0u);
}

// ---------------------------------------------------------------------------
// The panel
// ---------------------------------------------------------------------------

TEST(AutomapPanel, ClosedItDrawsNothingAtAll) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(8);

  EXPECT_GT(r.map_state().records_used(), 0u) << "it still learns the map";
  for (unsigned y = 0; y < automap_panel_height; y += 8) {
    for (unsigned x = 0; x < automap_panel_width; x += 8) {
      ASSERT_EQ(r.screen_pixel(automap_panel_x + x, automap_panel_y + y), 0)
          << "the panel is closed; nothing of it is on the screen";
    }
  }
}

TEST(AutomapPanel, TabPutsItOnTheGamesOwnScreen) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  ASSERT_TRUE(r.map_state().panel_open());
  ASSERT_TRUE(r.map_state().panel_on_screen());

  // The cell the party is standing on: a white arrow on black, seven
  // pixels a side, at (7, 5) of the grid.
  const unsigned cell_x = automap_panel_x + (7 * automap_cell_pixels);
  const unsigned cell_y = automap_panel_y + (5 * automap_cell_pixels);
  EXPECT_EQ(r.screen_pixel(cell_x + 3, cell_y + 3), 15)
      << "the arrow's stem, in the planes";

  // A cell it has seen, in the ground colour the program says the 3D
  // view's floor is.
  const unsigned seen_x = automap_panel_x + (6 * automap_cell_pixels) + 3;
  const unsigned seen_y = automap_panel_y + (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(r.screen_pixel(seen_x, seen_y), 2);

  // A cell it has not: black.
  const unsigned unseen_x = automap_panel_x + (1 * automap_cell_pixels) + 3;
  const unsigned unseen_y = automap_panel_y + (1 * automap_cell_pixels) + 3;
  EXPECT_EQ(r.screen_pixel(unseen_x, unseen_y), 0);
}

TEST(AutomapPanel, AWallIsAStrokeAndAWayThroughIsAGapInOne) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.wall_between(7, 5, lane_west);  // solid
  r.face(7, 5, lane_east, 1, 1);    // a way through
  // Something on this map is a shut door, of a *different* kind of wall
  // face — so the panel knows which faces are doors, and knows the one
  // above is not.
  r.face(2, 2, lane_north, 4, 2);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const std::array<std::uint8_t, automap_panel_pixels>& panel =
      r.map_state().pixels();
  const auto pixel = [&panel](unsigned x, unsigned y) {
    return panel[(static_cast<std::size_t>(y) * automap_panel_width) + x];
  };
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = 5 * automap_cell_pixels;

  // West: a full stroke, wall colour all the way down.
  EXPECT_EQ(pixel(x0, y0), 6);
  EXPECT_EQ(pixel(x0, y0 + 3), 6);
  EXPECT_EQ(pixel(x0, y0 + 6), 6);

  // East: a stub at each end and an opening between them.
  const unsigned xe = x0 + automap_cell_pixels - 1;
  EXPECT_EQ(pixel(xe, y0), 6);
  EXPECT_EQ(pixel(xe, y0 + 6), 6);
  EXPECT_EQ(pixel(xe, y0 + 3), 2) << "the opening is floor, not wall";
}

TEST(AutomapPanel, AShutDoorIsAYellowLeafInsideItsOwnWall) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  // On the cell ahead of the party, not the party's own: the arrow sits
  // on a black backdrop five pixels square, and the leaf is two of the
  // seven this cell has.
  r.face(7, 4, lane_west, 4, 2);  // shut: unarguably a door
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const auto& panel = r.map_state().pixels();
  const auto pixel = [&panel](unsigned x, unsigned y) {
    return panel[(static_cast<std::size_t>(y) * automap_panel_width) + x];
  };
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = 4 * automap_cell_pixels;

  // The leaf: two pixels thick, inset one at each end.
  EXPECT_EQ(pixel(x0, y0 + 3), 14);
  EXPECT_EQ(pixel(x0 + 1, y0 + 3), 14);
  // The flanks the leaf is set into: the wall's own colour, so the door
  // is a door *within* a wall rather than a break in one.
  EXPECT_EQ(pixel(x0, y0), 6);
  EXPECT_EQ(pixel(x0, y0 + 6), 6);
}

TEST(AutomapPanel, APassableFaceOfAKindSeenShutSomewhereElseIsADoorToo) {
  // The renderer picks a wall's graphic from the face nibble alone, so an
  // open door and a shut one of the same kind draw the same leaf. The
  // evidence for which kinds are doors is the shut ones.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.face(7, 5, lane_west, 4, 1);   // passable, kind 4
  r.face(2, 2, lane_north, 4, 2);  // and kind 4 is shut over there
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const auto& panel = r.map_state().pixels();
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(panel[(static_cast<std::size_t>(y0) * automap_panel_width) + x0],
            14);
  EXPECT_NE(r.map_state().door_nibbles() & (1U << 4U), 0u);
}

TEST(AutomapPanel, TheShippedDataSaysWhichFacesAreDoorsWhereAMapDoesNot) {
  // The evidence is scattered — sub-maps share a wall set and only some
  // of them have a shut instance — so the seam carries a table of every
  // shut face in the shipped data, keyed on (disk, WALLDEF block, row).
  // Here nothing on the map is shut and the table is the only witness.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.face(7, 5, lane_west, 5, 1);  // passable, kind 5 = block 1's row 4
  r.put_word(rig::dgroup(), data_wall_set + wall_set_stride, 1);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const auto& panel = r.map_state().pixels();
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(panel[(static_cast<std::size_t>(y0) * automap_panel_width) + x0],
            14);
}

TEST(AutomapPanel, ASlotFilledFromAMultiBlockLoadIsNoWitnessAtAll) {
  // 0xFFFF is what the loader stamps when it cannot say which block a
  // row came from, and the table cannot be consulted for it.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.face(7, 5, lane_west, 5, 1);
  r.face(2, 2, lane_north, 4, 2);  // some other kind is shut, so the mask
                                   // is not empty and the fallback is off
  r.put_word(rig::dgroup(), data_wall_set + wall_set_stride, 0xFFFF);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const auto& panel = r.map_state().pixels();
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(panel[(static_cast<std::size_t>(y0) * automap_panel_width) + x0], 2)
      << "not a door, so a way through, so the floor shows";
}

TEST(AutomapPanel, WithNoEvidenceAtAllAWayThroughIsDrawnAsADoor) {
  // Nothing shut on the map and nothing in the table for its wall sets.
  // The nibble cannot tell a door from an archway, so the older rule
  // stands: a passable face is a door. Drawing none would be worse.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.face(7, 5, lane_west, 4, 1);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  EXPECT_EQ(r.map_state().door_nibbles(), 0u);
  const auto& panel = r.map_state().pixels();
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(panel[(static_cast<std::size_t>(y0) * automap_panel_width) + x0],
            14);
}

TEST(AutomapPanel, ThePanelCountsWhichRuleDrewEachLeaf) {
  // All four rules draw the same yellow, and #268 is the issue that says
  // so: every driven run before it was over a map where only the last of
  // them could run, and no still could tell you that. So the panel keeps
  // a tally, and this is the one that says the tally names the rule.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.face(7, 5, lane_west, 4, 1);  // a way through, kind 4
  r.face(7, 4, lane_west, 4, 2);  // and kind 4 is shut on the cell ahead
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const automap_door_tally& drawn = r.map_state().doors_drawn();
  EXPECT_EQ(drawn.shut, 1u) << "the shut face itself needs no rule";
  EXPECT_EQ(drawn.seen_kind, 1u) << "the way through, by this map's own "
                                    "evidence";
  EXPECT_EQ(drawn.table_kind, 0u);
  EXPECT_EQ(drawn.no_evidence, 0u) << "the mask is not empty, so the "
                                      "pre-nibble rule is off";
  EXPECT_EQ(r.map_state().door_nibbles_seen(), 1U << 4U);
  EXPECT_EQ(r.map_state().door_nibbles_table(), 0u);
}

TEST(AutomapPanel, WithNoEvidenceTheTallySaysTheOldestRuleDrewIt) {
  // The counterpart, and the state every driven leg before #268 was in.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.face(7, 5, lane_west, 4, 1);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const automap_door_tally& drawn = r.map_state().doors_drawn();
  EXPECT_EQ(drawn.no_evidence, 1u);
  EXPECT_EQ(drawn.seen_kind, 0u);
  EXPECT_EQ(drawn.table_kind, 0u);
  EXPECT_EQ(drawn.shut, 0u);
}

TEST(AutomapPanel, AShutDoorRecordedOnlyOnTheFarCellStillShows) {
  // Being shut is a property of the border rather than of a side, and
  // four half-edges in the shipped data are recorded on one cell only.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.face(7, 5, lane_west, 4, 0);  // the near face: a plain solid wall
  r.face(6, 5, lane_east, 4, 2);  // the far face: shut
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const auto& panel = r.map_state().pixels();
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(panel[(static_cast<std::size_t>(y0) * automap_panel_width) + x0],
            14);
}

TEST(AutomapPanel, AWallIsTheColourOfItsOwnTexture) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.wall_between(7, 5, lane_west);  // wall face kind 1
  r.wall_texture(1, 9);             // whose tiles are bright blue
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  EXPECT_TRUE(r.map_state().wall_colour_known(1));
  EXPECT_EQ(r.map_state().wall_colour(1), 9)
      << "histogrammed out of the tiles the 3D view blits for it";
  const auto& panel = r.map_state().pixels();
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(panel[(static_cast<std::size_t>(y0) * automap_panel_width) + x0],
            9);
}

TEST(AutomapPanel, BlackIsNotAWallColourBecauseItIsTheFogsColour) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.wall_between(7, 5, lane_west);
  r.wall_texture(1, 0);  // a tile that is entirely black
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  EXPECT_FALSE(r.map_state().wall_colour_known(1));
  const auto& panel = r.map_state().pixels();
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(panel[(static_cast<std::size_t>(y0) * automap_panel_width) + x0], 6)
      << "the area's frame colour, which is the fallback";
}

TEST(AutomapPanel, ATileSetThatDoesNotAgreeWithItselfIsRefused) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.wall_between(7, 5, lane_west);
  r.wall_texture(1, 9);
  // A frame smaller than its own scanlines times its byte columns times
  // the four planes is not a tile set, whatever else it is.
  r.put_word(map_bank_segment, tile_header_frame_bytes, 2);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  EXPECT_FALSE(r.map_state().wall_colour_known(1));
}

TEST(AutomapPanel, AWallTheColourOfTheFloorIsShiftedSoItCanBeSeen) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.put_byte(rig::dgroup(), data_ground_colour, 6);  // the frame colour too
  r.wall_between(7, 5, lane_west);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  const auto& panel = r.map_state().pixels();
  const unsigned x0 = 7 * automap_cell_pixels;
  const unsigned y0 = (5 * automap_cell_pixels) + 3;
  EXPECT_EQ(panel[(static_cast<std::size_t>(y0) * automap_panel_width) + x0],
            15)
      << "6 is the floor, its bright twin 14 is the door yellow, so 15";
}

TEST(AutomapPanel, TheColoursAreWorkedOutAgainWhenTheTileSetsAreSwapped) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.wall_between(7, 5, lane_west);
  r.wall_texture(1, 9);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_EQ(r.map_state().wall_colour(1), 9);

  // The same map, a different wall set loaded under it: the cached
  // colour was histogrammed out of tiles that are not there any more.
  r.wall_texture(1, 4);
  r.put_word(rig::dgroup(), data_tile_banks + 2, map_bank_segment + 0x100);
  r.put_word(map_bank_segment + 0x100, tile_header_height, 1);
  r.put_word(map_bank_segment + 0x100, tile_header_width, 1);
  r.put_word(map_bank_segment + 0x100, tile_header_frame_bytes, 4);
  for (unsigned plane = 0; plane < 4; ++plane) {
    r.put_byte(map_bank_segment + 0x100,
               static_cast<std::uint16_t>(tile_first_frame + plane),
               ((4U >> plane) & 1U) != 0 ? 0xFF : 0x00);
  }
  r.poll(2);
  EXPECT_EQ(r.map_state().wall_colour(1), 4);
}

// ---------------------------------------------------------------------------
// The zone label (M5-E2b)
// ---------------------------------------------------------------------------
//
// The band is x in [112, 176) of the panel, eight columns of the game's
// own eight-pixel glyphs. With the rig's font every row of glyph *g* is
// the byte *g*, so the pixels of a drawn character say both which glyph
// index it came from and where the wrap put it.

/// Where a centred line of `columns` characters starts, in panel pixels.
[[nodiscard]] unsigned centred(std::size_t columns) {
  const auto band = static_cast<int>(automap_panel_width - automap_band_x);
  return automap_band_x +
         static_cast<unsigned>((band - (static_cast<int>(columns) * 8)) / 2);
}

/// The x offsets a glyph of index `g` lights, taken from the byte the rig
/// put in every one of its rows: bit 0x80 is the leftmost pixel.
[[nodiscard]] bool lit(unsigned glyph, unsigned column) {
  return ((glyph >> (7U - column)) & 1U) != 0;
}

TEST(AutomapLabel, TheZoneIsNamedInTheGamesOwnGlyphs) {
  rig r;
  r.attach_video();
  r.enable();
  r.install_font();
  r.adventuring(7, 5, lane_north);  // disk 3, area 0
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  // Two words, and eight columns cannot hold both with a space between
  // them, so the wrap puts one on each line and centres each.
  const unsigned first = centred(3);   // "NEW"
  const unsigned second = centred(5);  // "PHLAN"

  // 'N' is 0x4e, and 0x4e % 0x40 is 0x0e.
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(first + column, 8), lit(0x0E, column) ? 14 : 0)
        << "column " << column << " of the N";
  }
  // 'P' is 0x50, and 0x50 % 0x40 is 0x10 — a single pixel, in a different
  // place, on the second line ten pixels down.
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(second + column, 18), lit(0x10, column) ? 14 : 0)
        << "column " << column << " of the P";
  }

  // And it is on the game's own screen, not only in the buffer.
  EXPECT_EQ(r.screen_pixel(automap_panel_x + first + 4, automap_panel_y + 8),
            14);
}

TEST(AutomapLabel, TheBandIsTheOnlyPartOfThePanelItReaches) {
  rig r;
  r.attach_video();
  r.enable();
  r.install_font();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  // The map's sixteen seven-pixel cells end exactly where the band
  // begins, so no glyph can land on a cell and no cell on a glyph.
  for (unsigned y = 0; y < automap_panel_height; ++y) {
    ASSERT_NE(r.panel_pixel(automap_band_x - 1, y), 14)
        << "the label reached the map at row " << y;
  }
}

TEST(AutomapLabel, ALongWordIsBrokenWhereTheNameSaysItMay) {
  rig r;
  r.attach_video();
  r.enable();
  r.install_font();
  r.adventuring(7, 5, lane_north);
  const std::uint16_t ds = rig::dgroup();
  r.put_byte(ds, data_disk_number, 6);
  r.put_byte(ds, data_area_id, 25);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  // Eleven characters into eight columns: broken at its marked syllable,
  // so the first line is seven characters and ends in a hyphen and the
  // second is the remaining four.
  const unsigned first = centred(7);
  const unsigned second = centred(4);

  // '-' is 0x2d, which is under 0x40 and so is its own index.
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(first + (6 * 8) + column, 8),
              lit(0x2D, column) ? 14 : 0)
        << "column " << column << " of the hyphen";
  }
  // 'N' again, first of the remainder.
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(second + column, 18), lit(0x0E, column) ? 14 : 0)
        << "column " << column << " of the N";
  }
}

TEST(AutomapLabel, ALairIsNamedAndBreaksAtItsOwnHyphen) {
  rig r;
  r.attach_video();
  r.enable();
  r.install_font();
  // The western wilderness's grid, the thri-kreen lair's entrance walled
  // off with the square beside it from the rest of an open grid.
  r.adventuring(0, 9, lane_north, 25);
  const std::uint16_t ds = rig::dgroup();
  r.put_byte(ds, data_disk_number, 6);
  r.put_byte(ds, data_area_id, 25);
  for (const unsigned x : {0U, 1U}) {
    r.face(x, 9, lane_north, 1, 0);
    r.face(x, 9, lane_south, 1, 0);
  }
  r.face(0, 9, lane_west, 1, 0);
  r.face(1, 9, lane_east, 1, 0);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  // THRI-KREEN is ten characters into eight columns, and the break is the
  // name's own hyphen: THRI- over KREEN over LAIR, with no second hyphen
  // on the first line to push its centring four pixels left.
  const unsigned first = centred(5);
  const unsigned second = centred(5);
  // 'T' is 0x54, and 0x54 % 0x40 is 0x14.
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(first + column, 8), lit(0x14, column) ? 14 : 0)
        << "column " << column << " of the T";
  }
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(first + (4 * 8) + column, 8),
              lit(0x2D, column) ? 14 : 0)
        << "column " << column << " of the hyphen";
  }
  // 'K' is 0x4b, and 0x4b % 0x40 is 0x0b.
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(second + column, 18), lit(0x0B, column) ? 14 : 0)
        << "column " << column << " of the K";
  }
}

TEST(AutomapPanel, InALairItDrawsThatLairAndNoneOfTheOthers) {
  rig r;
  r.attach_video();
  r.enable();
  // The thri-kreen lair as above, and a square of another lair on the
  // same grid explored on an earlier visit.
  r.adventuring(0, 9, lane_north, 25);
  const std::uint16_t ds = rig::dgroup();
  r.put_byte(ds, data_disk_number, 6);
  r.put_byte(ds, data_area_id, 25);
  for (const unsigned x : {0U, 1U}) {
    r.face(x, 9, lane_north, 1, 0);
    r.face(x, 9, lane_south, 1, 0);
  }
  r.face(0, 9, lane_west, 1, 0);
  r.face(1, 9, lane_east, 1, 0);
  automap_record& map = r.map_state().record_for(6, 25, 25);
  (void)r.map_state().reveal(map, 1, 9);
  (void)r.map_state().reveal(map, 5, 5);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  EXPECT_EQ(r.panel_pixel((1 * automap_cell_pixels) + 3,
                          (9 * automap_cell_pixels) + 3),
            2)
      << "the lair's own square, in the floor colour";
  EXPECT_EQ(r.panel_pixel((5 * automap_cell_pixels) + 3,
                          (5 * automap_cell_pixels) + 3),
            0)
      << "the other lair's square, kept but not drawn";
  EXPECT_TRUE(automap_state::seen(map, 5, 5));
}

TEST(AutomapLabel, AMapNobodyHasNamedSaysItsNumber) {
  rig r;
  r.attach_video();
  r.enable();
  r.install_font();
  r.adventuring(7, 5, lane_north);
  const std::uint16_t ds = rig::dgroup();
  r.put_byte(ds, data_disk_number, 3);
  r.put_byte(ds, data_area_id, 99);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  // "AREA 99" — seven columns, on one line.
  const unsigned first = centred(7);
  // 'A' is 0x41, and 0x41 % 0x40 is 1.
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(first + column, 8), lit(0x01, column) ? 14 : 0)
        << "column " << column << " of the A";
  }
  // '9' is 0x39, its own index, twice at the end.
  for (unsigned column = 0; column < 8; ++column) {
    EXPECT_EQ(r.panel_pixel(first + (6 * 8) + column, 8),
              lit(0x39, column) ? 14 : 0)
        << "column " << column << " of the second 9";
  }
}

TEST(AutomapLabel, WithNoFontInstalledTheBandStaysEmpty) {
  rig r;
  r.attach_video();
  r.enable();
  // No install_font: the far pointer is zero, which is the program's own
  // "not loaded yet" and has to leave the band alone rather than raster a
  // label out of whatever the buffer holds.
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);

  ASSERT_TRUE(r.map_state().panel_on_screen()) << "the map itself is drawn";
  for (unsigned y = 0; y < automap_panel_height; ++y) {
    for (unsigned x = automap_band_x; x < automap_panel_width; ++x) {
      ASSERT_EQ(r.panel_pixel(x, y), 0) << "at " << x << ", " << y;
    }
  }
}

TEST(AutomapLabel, AFontThatArrivesLateStillGetsItsLabel) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_EQ(r.panel_pixel(centred(3) + 4, 8), 0) << "no font, no label";

  // Nothing about the party or the map has moved, so only the font can
  // ask for a redraw — which is what it being in the drawing signature
  // is for.
  r.install_font();
  r.poll(2);
  EXPECT_EQ(r.panel_pixel(centred(3) + 4, 8), 14);
}

TEST(AutomapPanel, AClearThatMeetsThePanelTakesItAndTheRosterGivesItBack) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_TRUE(r.map_state().panel_on_screen());

  // The program clears a box over the roster: a character sheet, an item
  // list, a message. The mode byte still says "adventuring".
  r.stand_on(r.point(2));
  r.put_word(rig::dgroup(), 0x0404, 0x0E);  // bottom
  r.put_word(rig::dgroup(), 0x0406, 0x26);  // right
  r.put_word(rig::dgroup(), 0x0408, 0x01);  // top
  r.put_word(rig::dgroup(), 0x040A, 0x11);  // left
  r.regs()[cpu::reg16::sp] = 0x0400;
  r.pc().step();
  EXPECT_TRUE(r.map_state().panel_covered());
  EXPECT_FALSE(r.map_state().panel_on_screen());

  r.poll(2);
  EXPECT_FALSE(r.map_state().panel_on_screen())
      << "while something else owns those cells the panel stays off them";

  // The program repaints the roster: the cells are the panel's again.
  r.stand_on(r.point(4));
  r.pc().step();
  EXPECT_FALSE(r.map_state().panel_covered());
  r.poll(2);
  EXPECT_TRUE(r.map_state().panel_on_screen());
}

TEST(AutomapPanel, TheStatusRowsOwnClearIsNotACover) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_TRUE(r.map_state().panel_on_screen());

  r.stand_on(r.point(2));
  r.put_word(rig::dgroup(), 0x0404, 0x0F);
  r.put_word(rig::dgroup(), 0x0406, 0x26);
  r.put_word(rig::dgroup(), 0x0408, 0x0F);
  r.put_word(rig::dgroup(), 0x040A, 0x11);
  r.regs()[cpu::reg16::sp] = 0x0400;
  r.pc().step();
  EXPECT_FALSE(r.map_state().panel_covered());
  EXPECT_TRUE(r.map_state().panel_on_screen());
}

TEST(AutomapPanel, TheWholeScreenGoingTakesThePanelWithIt) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_TRUE(r.map_state().panel_on_screen());

  r.stand_on(r.point(3));
  r.pc().step();
  EXPECT_TRUE(r.map_state().panel_covered());
  EXPECT_FALSE(r.map_state().panel_on_screen());
}

/// The program's region clear, as far as this test needs it: write the
/// four cells it was handed where the test can read them, then clean the
/// eight bytes the real routine cleans.
///
/// It has to be witnessed here rather than through the seam's own
/// covered-cells point, which is armed at this very address: points are
/// not offered while a batch is running (`seam.h`), because the machine
/// is inside the program's code at the seam's own request and that is
/// not a place a seam's facts describe.
///
///   mov bp, sp ; mov ax, [bp+4] ; mov [rect+0], ax ; ... ; retf 8
constexpr std::uint16_t program_clear_offset = 0x4047;
constexpr std::uint16_t clear_rect_witness = 0x0308;
constexpr std::array<std::uint8_t, 29> program_clear{
    0x89, 0xE5,                          // mov bp, sp
    0x8B, 0x46, 0x04, 0xA3, 0x08, 0x03,  // bottom
    0x8B, 0x46, 0x06, 0xA3, 0x0A, 0x03,  // right
    0x8B, 0x46, 0x08, 0xA3, 0x0C, 0x03,  // top
    0x8B, 0x46, 0x0A, 0xA3, 0x0E, 0x03,  // left
    0xCA, 0x08, 0x00};

/// The program's roster drawer, as far as this test needs it: write down
/// the segment it was entered with, then return from the address the
/// seam's fifth point is on, cleaning the one far pointer it takes.
///
/// Both halves matter. The segment, because the real routine reaches its
/// own literals through CS, so a seam that called it at the image base
/// rather than at the paragraph it was linked at would run the same bytes
/// and draw the roster out of the wrong ones. The return address, because
/// it is how the panel learns the roster is back.
///
///   mov ax, cs ; mov [witness], ax ; jmp <the routine's own retf>
constexpr std::uint16_t roster_witness = 0x0300;
constexpr std::uint16_t roster_paragraph = 0x0BA;
constexpr std::uint16_t roster_offset = 0x0767;
constexpr std::uint16_t roster_return = 0x148A;
constexpr std::array<std::uint8_t, 8> program_roster{0x8C, 0xC8, 0xA3, 0x00,
                                                     0x03, 0xE9, 0x7B, 0x01};
constexpr std::array<std::uint8_t, 3> program_roster_return{0xCA, 0x04, 0x00};

/// Put those two where the seam's fact table says the program keeps them.
void install_the_programs_repaint(const rig& r) {
  const auto place = [&r](std::uint32_t at,
                          std::span<const std::uint8_t> code) {
    for (std::size_t i = 0; i < code.size(); ++i) {
      r.pc().memory().ram()[at + i] = code[i];
    }
  };
  const std::uint32_t image = cpu::physical_address(image_load_segment, 0);
  place(image + program_clear_offset, program_clear);
  place(cpu::physical_address(
            static_cast<std::uint16_t>(image_load_segment + roster_paragraph),
            roster_offset),
        program_roster);
  place(image + roster_return, program_roster_return);
  r.put_word(rig::dgroup(), roster_witness, 0);
  for (std::uint16_t i = 0; i < 8; i += 2) {
    r.put_word(rig::dgroup(),
               static_cast<std::uint16_t>(clear_rect_witness + i), 0xFFFF);
  }
}

TEST(AutomapPanel, ClosingItPutsBackTheRosterAndNothingElse) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_TRUE(r.map_state().panel_on_screen());
  install_the_programs_repaint(r);

  r.type(key_tab);
  r.stand_on(r.point(0));
  const cpu::registers before = r.regs();
  r.pc().step();

  EXPECT_FALSE(r.map_state().panel_open());
  EXPECT_FALSE(r.map_state().panel_on_screen())
      << "marked down before the calls are queued, so the point being "
         "offered again cannot queue a second batch";

  // Let the batch run: the clear first, then the drawer.
  for (int i = 0; i < 40; ++i) {
    r.pc().step();
  }

  // The clear is of the panel's own rect and no more of the screen than
  // that — the row above the roster and the rows below the party are the
  // panel's too, and the drawer clears neither.
  EXPECT_EQ(r.word_at(rig::dgroup(), clear_rect_witness),
            automap_panel_bottom_row);
  EXPECT_EQ(r.word_at(rig::dgroup(),
                      static_cast<std::uint16_t>(clear_rect_witness + 2)),
            automap_panel_right_col);
  EXPECT_EQ(r.word_at(rig::dgroup(),
                      static_cast<std::uint16_t>(clear_rect_witness + 4)),
            automap_panel_top_row);
  EXPECT_EQ(r.word_at(rig::dgroup(),
                      static_cast<std::uint16_t>(clear_rect_witness + 6)),
            automap_panel_left_col);

  EXPECT_EQ(r.word_at(rig::dgroup(), roster_witness),
            static_cast<std::uint16_t>(image_load_segment + roster_paragraph))
      << "the roster drawer ran, at the segment it was linked at";
  EXPECT_EQ(r.regs()[cpu::sreg::cs], before[cpu::sreg::cs]);
  EXPECT_EQ(r.regs()[cpu::reg16::sp], before[cpu::reg16::sp])
      << "both routines cleaned their own frames and the engine put the "
         "rest back";
  EXPECT_FALSE(r.map_state().panel_open());
}

// ---------------------------------------------------------------------------
// Yielding to the program's own conversation (M5-E2d)
// ---------------------------------------------------------------------------

TEST(AutomapBar, OnlyThePartysOwnTwoBarsAreThePartys) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  EXPECT_TRUE(r.map_state().at_command_bar()) << "the 3D view's own bar";

  r.put_up_the_bar(rig::dgroup(), data_menu_area_view);
  EXPECT_TRUE(r.map_state().at_command_bar()) << "and the overhead view's";

  r.somebody_else_asks();
  EXPECT_FALSE(r.map_state().at_command_bar())
      << "a bar built on the stack is nobody's but its own";

  // The right offset in the wrong segment is not the program's string
  // either — the same offset in a stack frame that happens to be there
  // would otherwise read as the party's bar.
  r.put_up_the_bar(0x1234, data_menu_3d_view);
  EXPECT_FALSE(r.map_state().at_command_bar());
}

TEST(AutomapBar, TheAdventuringLoopsOwnCallIsThePartysWhateverBarItHands) {
  // `modern-controls`' move mode hands the adventuring loop's two calls a
  // copy of the bar on the stack (#479). The call site, the far return
  // address on top of the stack at the thunk, still says whose bar it is:
  // the instruction after the city's call or the wilderness's, in the
  // segment the overlay manager's word for overlay 14 names.
  const rig r;
  r.enable();
  constexpr std::uint16_t sp = 0x0400;
  constexpr std::uint16_t adventure_word = 0x730;
  constexpr std::uint16_t adventure_segment = 0x6400;
  r.put_word(image_load_segment, adventure_word, adventure_segment);
  const auto ask_from = [&](std::uint16_t ip, std::uint16_t cs) {
    r.put_word(rig::dgroup(), sp, ip);
    r.put_word(rig::dgroup(), static_cast<std::uint16_t>(sp + 2), cs);
    r.put_up_the_bar(rig::dgroup(), 0x03F0);
  };
  ask_from(0x09D5, adventure_segment);
  EXPECT_TRUE(r.map_state().at_command_bar()) << "the city's call";
  ask_from(0x0C45, adventure_segment);
  EXPECT_TRUE(r.map_state().at_command_bar()) << "the wilderness's";
  ask_from(0x09D5, 0x1234);
  EXPECT_FALSE(r.map_state().at_command_bar()) << "not the module's segment";
  ask_from(0x09D6, adventure_segment);
  EXPECT_FALSE(r.map_state().at_command_bar()) << "nor its call";
  r.put_word(image_load_segment, adventure_word, 0);
  ask_from(0x09D5, 0);
  EXPECT_FALSE(r.map_state().at_command_bar()) << "nor while it is out";
}

TEST(AutomapBar, SwitchedOnAtEitherOfThePartysBarsTabAnswersAtOnce) {
  // #628: switched on while the program sits in the menu-bar routine's
  // call, past the entry that says whose bar it is. The first poll reads
  // it off the routine's frame: its caller's BP at [bp], its far return
  // above, the adventuring loop's own call for either view.
  constexpr std::array<std::uint16_t, 2> call_returns{0x09D5, 0x0C45};
  for (const std::uint16_t call_return : call_returns) {
    rig r;
    r.attach_video();
    r.adventuring(7, 5, lane_north);  // the bar goes up with the seam off
    constexpr std::uint16_t adventure_word = 0x730;
    constexpr std::uint16_t adventure_segment = 0x6400;
    constexpr std::uint16_t frame = 0x0500;
    constexpr std::uint16_t frame_return_ip = frame + 2;
    constexpr std::uint16_t frame_return_cs = frame + 4;
    r.put_word(image_load_segment, adventure_word, adventure_segment);
    r.put_word(rig::dgroup(), frame, 0);
    r.put_word(rig::dgroup(), frame_return_ip, call_return);
    r.put_word(rig::dgroup(), frame_return_cs, adventure_segment);
    r.enable();
    ASSERT_FALSE(r.map_state().at_command_bar());
    r.type(key_tab);
    for (unsigned i = 0; i < 6; ++i) {
      r.stand_on(r.point(0));
      r.regs()[cpu::reg16::bp] = frame;
      r.box->step();
    }
    EXPECT_TRUE(r.map_state().at_command_bar()) << call_return;
    EXPECT_TRUE(r.map_state().panel_open()) << call_return;
    EXPECT_TRUE(r.map_state().panel_on_screen()) << call_return;
  }
}

TEST(AutomapPanel, SomebodyElseAskingTakesThePanelWithIt) {
  // A vendor's question is the case this is for: it leaves the mode at
  // "adventuring", draws in the viewport and on the message row, and
  // never touches a cell of the panel — so neither the mode byte nor any
  // of the three drawing points can see it happen.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_TRUE(r.map_state().panel_open());
  ASSERT_TRUE(r.map_state().panel_on_screen());
  install_the_programs_repaint(r);

  r.somebody_else_asks();
  r.stand_on(r.point(0));
  r.pc().step();
  EXPECT_FALSE(r.map_state().panel_on_screen()) << "nobody had to press Tab";
  EXPECT_TRUE(r.map_state().panel_open())
      << "the program's question is not the player's Tab";

  for (int i = 0; i < 40; ++i) {
    r.pc().step();
  }
  EXPECT_EQ(r.word_at(rig::dgroup(), roster_witness),
            static_cast<std::uint16_t>(image_load_segment + roster_paragraph))
      << "and the roster is back under the question";

  // The program keeps polling while the player answers; the map must not
  // come back over the question.
  r.poll(3);
  EXPECT_FALSE(r.map_state().panel_on_screen());
}

TEST(AutomapPanel, TheMapComesBackWhenThePartysBarDoes) {
  // The maintainer's report: the panel up, a wandering encounter's
  // `COMBAT WAIT FLEE PARLAY`, a successful flee, and the party back on
  // its own bar with no map. The encounter's prompt is somebody else's
  // bar; the flee puts the party's own back.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_TRUE(r.map_state().panel_on_screen());
  install_the_programs_repaint(r);

  r.somebody_else_asks();
  r.stand_on(r.point(0));
  r.pc().step();
  for (int i = 0; i < 40; ++i) {
    r.pc().step();
  }
  ASSERT_FALSE(r.map_state().panel_on_screen());

  r.put_up_the_bar(rig::dgroup(), data_menu_3d_view);
  r.poll(1);
  EXPECT_TRUE(r.map_state().panel_open());
  EXPECT_TRUE(r.map_state().panel_on_screen())
      << "drawn again with no Tab pressed";

  // And it is still the player's to put away.
  r.type(key_tab);
  r.stand_on(r.point(0));
  r.pc().step();
  EXPECT_FALSE(r.map_state().panel_open());
}

TEST(AutomapPanel, AMapPutAwayBeforeTheQuestionStaysAway) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.somebody_else_asks();
  r.poll(2);
  r.put_up_the_bar(rig::dgroup(), data_menu_3d_view);
  r.poll(2);
  EXPECT_FALSE(r.map_state().panel_open());
  EXPECT_FALSE(r.map_state().panel_on_screen());
}

TEST(AutomapPanel, SomethingThatTookTheCellsIsLeftToPutThemBack) {
  // The other half of the rule, and the reason it is "on the screen" and
  // not "open": a character sheet, a shop or a fight cleared these cells
  // to draw itself there and will repaint the roster when it is done.
  // The panel has already stopped claiming them, and it comes back the
  // way it always has — this must not turn into a close.
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_TRUE(r.map_state().panel_on_screen());

  r.stand_on(r.point(3));  // the full-screen clear
  r.pc().step();
  ASSERT_TRUE(r.map_state().panel_covered());
  ASSERT_FALSE(r.map_state().panel_on_screen());

  r.somebody_else_asks();
  r.stand_on(r.point(0));
  r.pc().step();
  EXPECT_TRUE(r.map_state().panel_open())
      << "still asked for, and it comes back when the roster does";
}

TEST(AutomapPanel, SomebodyElseAskingIsNotAReasonToStopExploring) {
  // The party can be standing where a script has something to say about.
  // A map that skipped that square would stay wrong for the rest of the
  // session, so only the presentation and the key yield.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.somebody_else_asks();
  r.poll(4);
  const automap_record* map = r.map_state().find(3, 0, 3);
  ASSERT_NE(map, nullptr);
  EXPECT_TRUE(automap_state::seen(*map, 7, 5));
}

TEST(AutomapWalk, AnArrivalIsNotBelievedOnTheSquareThePartyLeft) {
  // A script takes the party to another map (#651): the program loads it,
  // and its script prints and waits before it places the party, the square
  // the one left, in the last map's coordinates, for longer than three
  // looks. The transition byte is down by then.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.somebody_else_asks();
  r.put_byte(record_segment, record_geometry_block, 9);
  r.poll(6);
  EXPECT_EQ(r.map_state().find(3, 0, 9), nullptr)
      << "nothing of the new map from the square the party left";
  const automap_record* left = r.map_state().find(3, 0, 3);
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(automap_state::marker_at(*left, 7, 5), automap_marker::exit);

  // The script puts the party on its square, and the question it asks
  // there does not stop the exploring.
  r.put_byte(rig::dgroup(), data_party_x, 2);
  r.put_byte(rig::dgroup(), data_party_y, 12);
  r.poll(6);
  const automap_record* arrived = r.map_state().find(3, 0, 9);
  ASSERT_NE(arrived, nullptr);
  EXPECT_TRUE(automap_state::seen(*arrived, 2, 12));
  EXPECT_EQ(automap_state::marker_at(*arrived, 2, 12),
            automap_marker::entrance);
  EXPECT_EQ(automap_state::marker_at(*arrived, 7, 5), automap_marker::none);
}

TEST(AutomapWalk, AnArrivalOnTheSameSquareIsBelievedAtThePartysBar) {
  // A script may put the party on the coordinates it left: the party's own
  // bar coming up on the map says it is done.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.somebody_else_asks();
  r.put_byte(record_segment, record_geometry_block, 9);
  r.poll(6);
  EXPECT_EQ(r.map_state().find(3, 0, 9), nullptr);

  r.put_up_the_bar(rig::dgroup(), data_menu_3d_view);
  r.poll(4);
  const automap_record* arrived = r.map_state().find(3, 0, 9);
  ASSERT_NE(arrived, nullptr);
  EXPECT_TRUE(automap_state::seen(*arrived, 7, 5));
  EXPECT_EQ(automap_state::marker_at(*arrived, 7, 5), automap_marker::entrance);
}

TEST(AutomapWalk, AMapTheScriptTakesThePartyAwayFromAndBackToIsWaitedOut) {
  // Away to another map, placed there, and back with no party's bar in
  // between: the square on coming back is the other map's until it moves.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.somebody_else_asks();
  r.put_byte(record_segment, record_geometry_block, 9);
  r.put_byte(rig::dgroup(), data_party_x, 12);
  r.put_byte(rig::dgroup(), data_party_y, 9);
  r.poll(6);
  ASSERT_NE(r.map_state().find(3, 0, 9), nullptr);
  r.put_byte(record_segment, record_geometry_block, 3);
  r.poll(6);
  const automap_record* map = r.map_state().find(3, 0, 3);
  ASSERT_NE(map, nullptr);
  EXPECT_FALSE(automap_state::seen(*map, 12, 9));

  r.put_up_the_bar(rig::dgroup(), data_menu_3d_view);
  r.poll(4);
  EXPECT_TRUE(automap_state::seen(*map, 12, 9));
}

TEST(AutomapHotkey, AwayFromThePartysBarTabIsNotThisSeamsKey) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.somebody_else_asks();
  r.type(key_tab);
  r.poll(1);
  EXPECT_EQ(r.keys_waiting(), 1u) << "left where the program would find it";
  EXPECT_FALSE(r.map_state().panel_open());

  r.stand_on(r.point(1));
  r.pc().step();
  EXPECT_EQ(r.keys_waiting(), 1u) << "and the read routine declines it too";
}

TEST(AutomapHotkey, TheRosterCursorKeysAreThePanelsWhileItIsUp) {
  for (const std::uint16_t key :
       {key_keypad_next_member, key_keypad_prev_member, key_end, key_home,
        key_page_up, key_page_down, key_keypad_centre, key_keypad_five,
        key_keypad_nine, key_f2}) {
    const rig r;
    r.enable();
    r.adventuring(7, 5, lane_north);
    r.type(key_tab);
    r.poll(1);
    ASSERT_TRUE(r.map_state().panel_open());

    r.type(key);
    r.poll(1);
    EXPECT_EQ(r.keys_waiting(), 0u)
        << "the whole visible effect of keystroke " << key
        << " is a repaint of the cells the panel is on";
    EXPECT_TRUE(r.map_state().panel_open()) << "and it is still up";
  }
}

TEST(AutomapHotkey, UnderTheJournalsReaderNoKeyIsThePanels) {
  // Home and End are roster steps at the bar and rows in the reader's list.
  for (const std::uint16_t key : {key_home, key_end, key_page_down, key_tab}) {
    const rig r;
    r.enable();
    r.adventuring(7, 5, lane_north);
    r.type(key_tab);
    r.poll(1);
    ASSERT_TRUE(r.map_state().panel_open());

    r.pc().journal().set_reader(journal_reader_mode::listing);
    r.type(key);
    r.poll(1);
    EXPECT_EQ(r.keys_waiting(), 1u) << "keystroke " << key;
    EXPECT_TRUE(r.map_state().panel_open()) << "and the map is still up";
  }
}

TEST(AutomapHotkey, AMoveOrACommandIsNeverThePanels) {
  for (const std::uint16_t key : {key_up, key_left, key_right, key_down,
                                  key_keypad_eight, key_letter_s}) {
    const rig r;
    r.enable();
    r.adventuring(7, 5, lane_north);
    r.type(key_tab);
    r.poll(1);
    ASSERT_TRUE(r.map_state().panel_open());

    r.type(key);
    r.poll(1);
    EXPECT_EQ(r.keys_waiting(), 1u)
        << "keystroke " << key << " is a command the bar answers itself";
  }
}

TEST(AutomapHotkey, WithThePanelDownTheRosterCursorKeysAreTheProgramsOwn) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(key_keypad_next_member);
  r.poll(1);
  EXPECT_EQ(r.keys_waiting(), 1u)
      << "the panel is not up, so stepping the roster cursor is a command "
         "the player can see the whole of";
}

TEST(AutomapHotkey, OnceSomethingElseOwnsTheCellsTheyAreItsKeysAgain) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.type(key_tab);
  r.poll(1);
  ASSERT_TRUE(r.map_state().panel_open());

  // The full-screen clear: something has taken the panel's cells, so
  // whatever is drawing there is who a roster-cursor key belongs to.
  r.stand_on(r.point(3));
  r.pc().step();
  ASSERT_TRUE(r.map_state().panel_covered());

  r.type(key_keypad_next_member);
  r.poll(1);
  EXPECT_EQ(r.keys_waiting(), 1u);
}

// ---------------------------------------------------------------------------
// Switched off with the panel up (#657)
// ---------------------------------------------------------------------------

/// The panel up over the roster, the program's repaint in place.
void panel_up(rig& r) {
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  r.type(key_tab);
  r.poll(2);
  ASSERT_TRUE(r.map_state().panel_on_screen());
  install_the_programs_repaint(r);
}

/// How many times the engine has said the automap went off.
[[nodiscard]] std::size_t offs(const rig& r) {
  std::size_t n = 0;
  for (const seam_event& event : r.log.seam_events) {
    n += event.id == "automap" && event.kind == seam_event_kind::disabled ? 1U
                                                                          : 0U;
  }
  return n;
}

/// The program's region clear over part of the panel, not all of it: the
/// rows a message or a box takes.
void clear_part_of_the_panel(const rig& r) {
  r.stand_on(r.point(2));
  r.put_word(rig::dgroup(), 0x0404, 0x05);  // bottom
  r.put_word(rig::dgroup(), 0x0406, 0x26);  // right
  r.put_word(rig::dgroup(), 0x0408, 0x01);  // top
  r.put_word(rig::dgroup(), 0x040A, 0x11);  // left
  r.regs()[cpu::reg16::sp] = 0x0400;
  r.pc().step();
}

TEST(AutomapOff, WithThePanelUpTheRosterIsGivenBackAtTheNextPoll) {
  rig r;
  panel_up(r);
  ASSERT_EQ(r.pc().seams().disable("automap"), seam_reason::none);
  EXPECT_EQ(r.pc().seams().status("automap").state, seam_state::on)
      << "on, and saying so, until the screen is the program's again";
  EXPECT_TRUE(r.pc().seams().status("automap").stopping);
  EXPECT_EQ(offs(r), 0U);

  r.stand_on(r.point(0));
  r.pc().step();
  EXPECT_FALSE(r.map_state().panel_on_screen());
  EXPECT_EQ(r.pc().seams().status("automap").state, seam_state::on)
      << "still on while its give-back runs";
  for (int i = 0; i < 40; ++i) {
    r.pc().step();
  }

  // The two calls `Tab` makes: the panel's rect cleared, the roster drawn.
  EXPECT_EQ(r.word_at(rig::dgroup(), clear_rect_witness),
            automap_panel_bottom_row);
  EXPECT_EQ(r.word_at(rig::dgroup(),
                      static_cast<std::uint16_t>(clear_rect_witness + 6)),
            automap_panel_left_col);
  EXPECT_EQ(r.word_at(rig::dgroup(), roster_witness),
            static_cast<std::uint16_t>(image_load_segment + roster_paragraph));
  EXPECT_EQ(r.pc().seams().status("automap").state, seam_state::off);
  EXPECT_FALSE(r.pc().seams().status("automap").armed)
      << "and its points are down";
  EXPECT_EQ(offs(r), 1U);
  EXPECT_TRUE(r.map_state().panel_open())
      << "taken off the screen, as under a question, not closed";
}

TEST(AutomapOff, WithThePanelDownItIsOffAtOnce) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(4);
  ASSERT_FALSE(r.map_state().panel_on_screen());
  ASSERT_EQ(r.pc().seams().disable("automap"), seam_reason::none);
  EXPECT_EQ(r.pc().seams().status("automap").state, seam_state::off);
  EXPECT_EQ(offs(r), 1U);

  // And put away with Tab first: the roster is back, nothing is held.
  rig closed;
  panel_up(closed);
  closed.type(key_tab);
  closed.stand_on(closed.point(0));
  closed.pc().step();
  for (int i = 0; i < 40; ++i) {
    closed.pc().step();
  }
  closed.poll(1);
  ASSERT_EQ(closed.pc().seams().disable("automap"), seam_reason::none);
  EXPECT_EQ(closed.pc().seams().status("automap").state, seam_state::off);
}

TEST(AutomapOff, WhileItIsGoingOffItStartsNothingNew) {
  // Held on a stranded panel: part of it cleared, the rest beside the
  // program's drawing, which puts the roster back itself.
  rig r;
  panel_up(r);
  clear_part_of_the_panel(r);
  ASSERT_TRUE(r.map_state().stranded());
  ASSERT_EQ(r.pc().seams().disable("automap"), seam_reason::none);
  ASSERT_TRUE(r.pc().seams().status("automap").stopping);

  const std::uint32_t serial = r.map_state().serial();
  r.adventuring(9, 5, lane_north);
  r.type(key_tab);
  r.poll(5);
  EXPECT_EQ(r.keys_waiting(), 1U) << "Tab is the program's";
  EXPECT_FALSE(r.map_state().panel_on_screen()) << "nothing is drawn";
  EXPECT_EQ(r.map_state().serial(), serial) << "nothing is explored";
  EXPECT_EQ(r.pc().seams().status("automap").state, seam_state::on);

  // The program draws the roster over it: the give-back is owed, and made.
  r.stand_on(r.point(4));
  r.pc().step();
  // The return the drawer comes back through, which standing on the point
  // put a HLT over.
  install_the_programs_repaint(r);
  r.stand_on(r.point(0));
  r.pc().step();
  for (int i = 0; i < 40; ++i) {
    r.pc().step();
  }
  EXPECT_EQ(r.word_at(rig::dgroup(), roster_witness),
            static_cast<std::uint16_t>(image_load_segment + roster_paragraph));
  EXPECT_EQ(r.pc().seams().status("automap").state, seam_state::off);
}

TEST(AutomapOff, ThePanelTakenAnotherWayFinishesItThere) {
  // A camp or a sheet clears the whole screen: nothing of the panel is
  // left, and the switch-off is finished at that point.
  rig r;
  panel_up(r);
  ASSERT_EQ(r.pc().seams().disable("automap"), seam_reason::none);
  r.stand_on(r.point(3));
  r.pc().step();
  EXPECT_EQ(r.pc().seams().status("automap").state, seam_state::off);
  EXPECT_EQ(r.word_at(rig::dgroup(), roster_witness), 0U)
      << "nothing called: the program is drawing that screen itself";
}

TEST(AutomapOff, SwitchedOnAgainFirstThePanelIsAsItWas) {
  rig r;
  panel_up(r);
  ASSERT_EQ(r.pc().seams().disable("automap"), seam_reason::none);
  ASSERT_EQ(r.pc().seams().enable("automap"), seam_reason::none);
  EXPECT_FALSE(r.pc().seams().status("automap").stopping);
  r.poll(2);
  EXPECT_TRUE(r.map_state().panel_on_screen());
  EXPECT_TRUE(r.map_state().panel_open());
  EXPECT_EQ(r.word_at(rig::dgroup(), roster_witness), 0U);
  EXPECT_EQ(offs(r), 0U);
}

TEST(AutomapOff, AResetDropsItAndTheSeamIsSimplyOff) {
  rig r;
  panel_up(r);
  ASSERT_EQ(r.pc().seams().disable("automap"), seam_reason::none);
  r.pc().reset();
  EXPECT_FALSE(r.pc().seams().armed());
  sha256_digest baseline;
  ASSERT_TRUE(parse_digest(known_editions().front().fingerprint, baseline));
  r.pc().seams().loaded(baseline, image_load_segment);
  EXPECT_EQ(r.pc().seams().status("automap").state, seam_state::off);
  EXPECT_FALSE(r.pc().seams().status("automap").stopping);
}

// ---------------------------------------------------------------------------
// The fidelity pair
// ---------------------------------------------------------------------------

TEST(AutomapFidelity, OnAndNeverAskedLeavesTheRunIdentical) {
  // #173's first commit, as a test: the seam most able to break the
  // invariant, on, armed at every one of its five points, with the key
  // never pressed. Every point reads; none of them writes.
  const auto run = [](bool on) {
    const rig r;
    if (on) {
      EXPECT_EQ(r.pc().seams().enable("automap"), seam_reason::none);
      EXPECT_TRUE(r.pc().seams().armed());
    }
    r.adventuring(7, 5, lane_north);

    // Stand on the keyboard-poll point and run the idle program from
    // there, so the point is genuinely reached rather than merely armed.
    const std::uint32_t at = r.point(0);
    for (std::size_t i = 0; i < idle_program.size(); ++i) {
      r.pc().memory().ram()[at + i] = idle_program[i];
    }
    r.stand_on(at);
    r.pc().memory().ram()[at] = idle_program[0];
    for (int i = 0; i < 4; ++i) {
      r.pc().step();
    }
    return hash_state(r.pc());
  };

  EXPECT_EQ(run(false), run(true));
}

TEST(AutomapFidelity, WhatItLearnsIsNotMachineState) {
  // The panel is closed, so nothing is drawn — but the map is being
  // learned all the same, and a machine that has learned one has to hash
  // as the machine that has not.
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  const state_hashes before = hash_state(r.pc());
  r.poll(8);
  ASSERT_GT(r.map_state().records_used(), 0u);

  const rig plain;
  plain.adventuring(7, 5, lane_north);
  plain.poll(8);
  EXPECT_EQ(hash_state(r.pc()), hash_state(plain.pc()));
  EXPECT_NE(before, hash_state(r.pc()))
      << "the run did happen; it is the exploration that is not in the hash";
}

TEST(AutomapFidelity, AResetMachineHasExploredNothing) {
  const rig r;
  r.enable();
  r.adventuring(7, 5, lane_north);
  r.poll(8);
  ASSERT_GT(r.map_state().records_used(), 0u);
  r.pc().reset();
  EXPECT_EQ(r.map_state().records_used(), 0u);
  EXPECT_FALSE(r.map_state().panel_open());
}

TEST(AutomapDefinition, ItIsACommandAndNotAPullAndItNamesEveryProgram) {
  const rig r;
  const seam_definition* automap = r.pc().seams().find("automap");
  ASSERT_NE(automap, nullptr);
  EXPECT_FALSE(automap->trigger) << "a key is not a pull";
  EXPECT_EQ(automap->gate, document_kind::none);
  EXPECT_EQ(automap->schema, seam_schema_version);
  EXPECT_EQ(automap->points.size(), 6u);
  for (const seam_point& point : automap->points) {
    EXPECT_FALSE(point.at_every_step) << "every point of this seam has an "
                                         "address, which is where its safety "
                                         "comes from";
    EXPECT_EQ(point.module.file, resident_image.file);
  }
  // The baseline's points are the definition's own; every other program's
  // are its row's, and each has a suite of its own.
  EXPECT_EQ(automap->fingerprints.front(),
            known_editions().front().fingerprint);
  ASSERT_EQ(automap->fingerprints.size(), automap->programs.size() + 1);
  for (std::size_t i = 0; i < automap->programs.size(); ++i) {
    EXPECT_EQ(automap->programs[i].fingerprint, automap->fingerprints[i + 1])
        << i;
  }
  EXPECT_EQ(automap->programs[3].fingerprint, automap->fingerprints[4]);
}

}  // namespace
}  // namespace amberfolio::machine
