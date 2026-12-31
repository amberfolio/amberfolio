// SPDX-License-Identifier: AGPL-3.0-only
//
// Treasures of the Savage Frontier's row of every seam that is available on
// it, and of the scene read, as knights_test.cpp has Death Knights of
// Krynn's: the mechanisms are other suites', and what is tested here is that
// this program's facts reach them. Its lettering is pictures over a picture
// of paper, so its selection block and its faces are drawn another way than
// any other program's, and those are tested whole.
//
// The offsets below are restated rather than read out of the seams. **Every
// byte here is this file's own** (PLAN.md §6).

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/glyph_pictures.h"
#include "amberfolio/machine/int10.h"
#include "amberfolio/machine/journal.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/scene.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/service_floor.h"
#include "amberfolio/machine/text_entry.h"
#include "amberfolio/machine/text_face.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::string_view treasures_fingerprint =
    "50bc5fa7f04b611eb5446d02c2b4d5bfe76d35b34f2fb5c57a8cfce8f6a3e86f";

// --- The program's facts, restated -------------------------------------------

/// An overlay's load-segment word, and where this test puts the overlay.
struct module_at {
  std::uint16_t word;
  std::uint16_t segment;
};
constexpr module_at script{.word = 0x440, .segment = 0x5400};
constexpr module_at vault{.word = 0x4A0, .segment = 0x5480};
constexpr module_at question{.word = 0x4D0, .segment = 0x5500};
constexpr module_at runner{.word = 0x590, .segment = 0x5600};
constexpr module_at fight{.word = 0x630, .segment = 0x5800};
constexpr module_at adventure{.word = 0x6C0, .segment = 0x5A00};
constexpr module_at camp{.word = 0x750, .segment = 0x5B00};
constexpr module_at slots{.word = 0x7D0, .segment = 0x6000};
constexpr module_at roster{.word = 0x840, .segment = 0x6400};
constexpr module_at view{.word = 0xC40, .segment = 0x6A00};
constexpr module_at summary{.word = 0x1060, .segment = 0x6F00};
constexpr module_at menu{.word = 0x1220, .segment = 0x7400};

constexpr std::uint16_t dgroup_paragraphs = 0xC3E;
constexpr std::uint16_t data_mode = 0x7E24;
constexpr std::uint16_t data_in_transition = 0x709D;
constexpr std::uint16_t data_adapter = 0x7E4C;
constexpr std::uint16_t data_area = 0xBC76;
constexpr std::uint16_t data_x = 0xA0C2;
constexpr std::uint16_t data_y = 0xA0C3;
constexpr std::uint16_t data_facing = 0xA0C4;
constexpr std::uint16_t data_overhead_view = 0xA0C0;
constexpr std::uint16_t data_move_mode = 0xBC87;
constexpr std::uint16_t data_map = 0xA0B8;
constexpr std::uint16_t data_record = 0x7E10;
constexpr std::uint16_t data_current = 0x9308;
constexpr std::uint16_t data_head = 0x930C;
constexpr std::uint16_t data_glyphs = 0x7032;
constexpr std::uint16_t data_paper = 0x702E;
constexpr std::uint16_t data_print_line = 0xA862;
constexpr std::uint16_t data_answers = 0xA1F8;
constexpr std::uint16_t data_out_flag = 0xA1CD;
constexpr std::uint16_t data_side_counts = 0x9E12;
constexpr std::uint16_t data_plain = 0xA220;
constexpr std::uint16_t data_bright = 0xA222;

constexpr std::uint16_t area_geo = 0x12;
constexpr std::uint16_t area_3d = 0x21;
constexpr std::uint16_t area_approach = 0x36;
constexpr std::uint16_t area_overland = 0x3F;

constexpr std::uint16_t record_next = 0x1E3;
constexpr std::uint16_t record_scratch = 0x1E7;
constexpr std::uint16_t record_status = 0x1ED;
constexpr std::uint16_t record_held = 0x1EE;
constexpr std::uint16_t record_side = 0x1EF;
constexpr std::uint16_t record_hp = 0x1FC;
constexpr std::uint16_t record_bytes = 0x200;

/// Below BP in the menu-bar routine's frame: the bar, a Pascal string, its
/// group table and whether it has two rows.
constexpr std::uint16_t bar_below = 0x26E;
constexpr std::uint16_t groups_below = 0x160;
constexpr std::uint16_t two_rows_below = 0x16B;

/// The menu-bar routine's returns into its callers.
constexpr std::uint16_t party_bar_return = 0x0328;
constexpr std::uint16_t move_bar_return = 0x04D5;

constexpr std::uint16_t key_pending = 0x9A4B;

constexpr std::uint16_t area_segment = 0x3C00;
constexpr std::uint16_t map_segment = 0x3D00;
constexpr std::uint16_t party_segment = 0x3E00;
constexpr std::uint16_t glyphs_segment = 0x4000;
constexpr std::uint16_t paper_segment = 0x4200;
constexpr std::uint16_t stack_segment = 0x5200;
constexpr std::uint16_t stack_top = 0x0800;
constexpr std::uint16_t frame_base = 0x1000;
constexpr std::uint16_t screen = 0xA000;

/// Before a picture's pixels, and the bytes of one glyph's.
constexpr std::uint16_t picture_header = 0x1B;
constexpr unsigned cell_bytes = 64;

constexpr std::uint8_t north = 0;
constexpr std::uint8_t east = 2;
constexpr std::uint8_t south = 4;

/// Keys as the BIOS ring holds them.
constexpr std::uint16_t ring_home = 0x4700;
constexpr std::uint16_t ring_end = 0x4F00;
constexpr std::uint16_t ring_up = 0x4800;
constexpr std::uint16_t ring_down = 0x5000;
constexpr std::uint16_t ring_escape = 0x011B;
constexpr std::uint16_t ring_no = 0x1C4E;
constexpr std::uint16_t ring_3 = 0x0433;
constexpr std::uint16_t ring_tab = 0x0F09;
constexpr std::uint16_t ring_f10 = 0x4400;

[[nodiscard]] constexpr std::uint16_t up(unsigned offset, unsigned by) {
  return static_cast<std::uint16_t>(offset + by);
}

/// A paper of many colours, none of them a text's.
[[nodiscard]] constexpr std::uint8_t texture(unsigned x, unsigned y) {
  return static_cast<std::uint8_t>(0x60U + (((x * 7U) + (y * 13U)) % 23U));
}

[[nodiscard]] sha256_digest treasures_digest() {
  sha256_digest digest;
  EXPECT_TRUE(parse_digest(treasures_fingerprint, digest));
  return digest;
}

/// A seam's points on this program.
[[nodiscard]] std::span<const seam_point> points_of(std::string_view id) {
  for (const seam_definition& s : all_seams()) {
    if (s.id == id) {
      return points_on(s, treasures_digest());
    }
  }
  ADD_FAILURE() << "no " << id;
  return {};
}

struct treasures_rig {
  treasures_rig() : box(std::make_unique<machine>(memory_layout::pc)) {
    box->seams().loaded(treasures_digest(), image_load_segment);
    for (const module_at& m :
         {script, vault, question, runner, fight, adventure, camp, slots,
          roster, view, summary, menu}) {
      put_word(image_load_segment, m.word, m.segment);
    }
    put_byte(data(), data_adapter, 2);
    put_byte(data(), data_plain, 0x0A);
    put_byte(data(), data_bright, 0x0F);
  }

  [[nodiscard]] static std::uint16_t data() {
    return static_cast<std::uint16_t>(image_load_segment + dgroup_paragraphs);
  }

  void put_byte(std::uint16_t segment, std::uint16_t offset,
                std::uint8_t value) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] = value;
  }
  void put_word(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t value) const {
    put_byte(segment, offset, static_cast<std::uint8_t>(value));
    put_byte(segment, up(offset, 1), static_cast<std::uint8_t>(value >> 8U));
  }
  void put_far(std::uint16_t offset, std::uint16_t segment,
               std::uint16_t at = 0) const {
    put_word(data(), offset, at);
    put_word(data(), up(offset, 2), segment);
  }
  [[nodiscard]] std::uint8_t byte(std::uint16_t segment,
                                  std::uint16_t offset) const {
    return box->memory().ram()[cpu::physical_address(segment, offset)];
  }
  [[nodiscard]] std::uint16_t word(std::uint16_t segment,
                                   std::uint16_t offset) const {
    return static_cast<std::uint16_t>(byte(segment, offset) |
                                      (byte(segment, up(offset, 1)) << 8U));
  }
  /// A Pascal string.
  void put_text(std::uint16_t segment, std::uint16_t offset,
                std::string_view text) const {
    put_byte(segment, offset, static_cast<std::uint8_t>(text.size()));
    for (unsigned i = 0; i < text.size(); ++i) {
      put_byte(segment, up(offset, 1 + i), static_cast<std::uint8_t>(text[i]));
    }
  }

  void on(std::string_view id) const {
    ASSERT_EQ(box->seams().enable(id), seam_reason::none) << id;
  }

  /// The processor on a HLT at `segment:offset`, its data and stack the
  /// program's and its frame at `frame_base`.
  [[nodiscard]] cpu::registers& stand_on(std::uint16_t segment,
                                         std::uint16_t offset) const {
    put_byte(segment, offset, 0xF4);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = data();
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = stack_top;
    r[cpu::reg16::bp] = frame_base;
    return r;
  }
  void arrive(std::uint16_t segment, std::uint16_t offset,
              std::uint8_t al = 0) const {
    stand_on(segment, offset).set(cpu::reg8::al, al);
    box->step();
  }

  void empty_the_ring() const {
    put_word(bda::segment, bda::keyboard_buffer_head, bda::keyboard_buffer);
    put_word(bda::segment, bda::keyboard_buffer_tail, bda::keyboard_buffer);
  }
  void type(std::uint16_t key) const {
    const std::uint16_t tail = word(bda::segment, bda::keyboard_buffer_tail);
    put_word(bda::segment, tail, key);
    std::uint16_t next = up(tail, 2);
    if (next >= bda::keyboard_buffer_end) {
      next = bda::keyboard_buffer;
    }
    put_word(bda::segment, bda::keyboard_buffer_tail, next);
  }

  /// `key` alone in the ring as the menu-bar routine is about to read it
  /// for the caller its frame returns to: what the ring holds after.
  [[nodiscard]] std::uint16_t press(std::uint16_t key, const module_at& from,
                                    std::uint16_t returns_to) const {
    constexpr std::uint16_t read_point = 0x152D;
    put_word(stack_segment, frame_base + 2, returns_to);
    put_word(stack_segment, frame_base + 4, from.segment);
    empty_the_ring();
    type(key);
    arrive(menu.segment, read_point);
    return word(bda::segment, word(bda::segment, bda::keyboard_buffer_head));
  }

  /// A party of `size` with `selected` the selected member; each has 30 hit
  /// points and is standing.
  void lay_party(unsigned size, unsigned selected) const {
    for (unsigned i = 0; i < size; ++i) {
      const std::uint16_t at = up(0, i * record_bytes);
      const bool tail = i + 1U == size;
      put_byte(party_segment, at, 3);
      put_byte(party_segment, up(at, record_status), 0);
      put_byte(party_segment, up(at, record_held), 1);
      put_byte(party_segment, up(at, record_side), 0);
      put_byte(party_segment, up(at, record_hp), 30);
      put_word(party_segment, up(at, record_next),
               tail ? 0 : up(at, record_bytes));
      put_word(party_segment, up(at, record_next + 2),
               tail ? 0 : party_segment);
    }
    put_far(data_head, party_segment);
    put_far(data_current, party_segment, up(0, selected * record_bytes));
  }
  [[nodiscard]] unsigned selected() const {
    return word(data(), data_current) / record_bytes;
  }
  [[nodiscard]] std::uint8_t member(unsigned i, std::uint16_t field) const {
    return byte(party_segment, up(i * record_bytes, field));
  }

  /// The grid with the party at (x, y), in script `area` with geometry
  /// block `geo`.
  void grid(std::uint8_t x, std::uint8_t y, std::uint8_t facing,
            std::uint8_t area, std::uint8_t geo) const {
    put_byte(data(), data_mode, 4);
    put_byte(data(), data_in_transition, 0);
    put_byte(data(), data_area, area);
    put_byte(data(), data_x, x);
    put_byte(data(), data_y, y);
    put_byte(data(), data_facing, facing);
    put_far(data_record, area_segment);
    put_byte(area_segment, area_geo, geo);
    put_byte(area_segment, area_3d, 1);
    put_byte(area_segment, area_overland, 0);
    put_far(data_map, map_segment);
  }

  [[nodiscard]] scene read() const {
    scene s;
    last = read_scene(*box, s);
    return s;
  }
  [[nodiscard]] std::string json() const {
    scene now{};
    (void)read_scene(*box, now);
    std::string text(scene_json(now, {}) + 1, '\0');
    text.resize(scene_json(now, text));
    return text;
  }

  /// Mode 13h, the texture on it, and the same texture as the program's
  /// paper.
  void attach_mode_13h() {
    video = std::make_unique<ega>(*box);
    box->attach(*video);
    install_int10(box->services());
    constexpr std::uint16_t code = 0x2000;
    put_word(code, 0, 0x10CD);
    put_byte(code, 2, 0xF4);
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = code;
    r.ip = 0;
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = stack_top;
    r[cpu::reg16::ax] = 0x0013;
    for (unsigned i = 0; i < 2000 && !box->processor().halted(); ++i) {
      box->step();
    }
    ASSERT_TRUE(video->shows_256_colors());
    put_far(data_paper, paper_segment);
    put_far(data_glyphs, glyphs_segment);
    for (unsigned y = 0; y < 192; ++y) {
      for (unsigned x = 0; x < 320; ++x) {
        const std::uint32_t at = cpu::physical_address(paper_segment, 0) +
                                 picture_header + (y * 320U) + x;
        box->memory().ram()[at] = texture(x, y);
        put_pixel(x, y, texture(x, y));
      }
    }
  }
  [[nodiscard]] std::uint8_t pixel(unsigned x, unsigned y) const {
    return box->processor().read_byte(screen, up(y * 320U, x));
  }
  void put_pixel(unsigned x, unsigned y, std::uint8_t colour) const {
    box->processor().write_byte(screen, up(y * 320U, x), colour);
  }

  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
  mutable scene_trouble last{scene_trouble::none};
};

// --- What is available -------------------------------------------------------

TEST(Treasures, EachSeamHasPointsOfItsOwn) {
  for (const auto& [id, count] : {
           std::pair<std::string_view, std::size_t>{"automap", 7},
           {"journal", 9},
           {"modern-controls", 36},
           {"message-pause", 7},
           {"story-mode", 5},
           {"font-sans", 2},
           {"font-chisel", 2},
           {"cheat-invulnerable", 1},
           {"cheat-kill-all", 2},
           {"cheat-wound-party", 1},
           {"code-wheel", 2},
       }) {
    const std::span<const seam_point> mine = points_of(id);
    EXPECT_EQ(mine.size(), count) << id;
    for (const seam_point& p : mine) {
      EXPECT_NE(p.run, nullptr) << id;
    }
    const treasures_rig r;
    EXPECT_EQ(r.box->seams().enable(id), seam_reason::none) << id;
  }
}

TEST(Treasures, TheSeamsItHasNoUseForAreNotAvailable) {
  // The overland is drawn whole, Fix is the game's own, no step waits for
  // its sound, and the titles have music.
  const treasures_rig r;
  for (const std::string_view id :
       {"explored", "encamp-fix", "quick-steps", "fanfare"}) {
    EXPECT_NE(r.box->seams().enable(id), seam_reason::none) << id;
  }
}

// --- The question before the first adventure ---------------------------------

TEST(Treasures, TheQuestionIsAskedOnceAndSteppedOverAfter) {
  constexpr std::uint16_t verdict = 0x0321;
  constexpr std::uint16_t asks = 0x021B;
  constexpr std::uint16_t past_it = asks + 0x39;
  const treasures_rig r;
  r.on("code-wheel");
  const cpu::registers& regs = r.box->processor().regs();
  const auto the_call = [&](std::uint16_t offset) {
    r.put_byte(image_load_segment, asks, 0x9A);
    r.put_word(image_load_segment, asks + 1, offset);
    r.put_word(image_load_segment, asks + 3, image_load_segment + 0x4C);
  };
  const auto arrive_at_the_call = [&](std::uint16_t offset) {
    r.put_byte(image_load_segment, past_it, 0xF4);
    static_cast<void>(r.stand_on(image_load_segment, asks));
    the_call(offset);
    r.box->step();
  };

  arrive_at_the_call(0x25);
  EXPECT_NE(regs[cpu::sreg::cs], image_load_segment) << "asked";

  // A wrong word is not an answer.
  r.stand_on(question.segment, verdict).set_flag(cpu::flag::zf, false);
  r.box->step();
  EXPECT_FALSE(r.box->seams().code_wheel_answered());
  r.stand_on(question.segment, verdict).set_flag(cpu::flag::zf, true);
  r.box->step();
  EXPECT_TRUE(r.box->seams().code_wheel_answered());

  arrive_at_the_call(0x25);
  EXPECT_EQ(regs[cpu::sreg::cs], image_load_segment);
  EXPECT_GE(regs.ip, past_it);

  // A call to anywhere else is left alone.
  arrive_at_the_call(0x2A);
  EXPECT_NE(regs[cpu::sreg::cs], image_load_segment);
}

// --- The scene ---------------------------------------------------------------

TEST(Treasures, TheSceneSaysWhereThePartyIs) {
  const treasures_rig r;
  r.grid(10, 7, east, 16, 16);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::explore);
  EXPECT_EQ(s.disk, 1U) << "the program has no disks";
  EXPECT_EQ(s.area, 16U);
  EXPECT_EQ(s.x, 10);
  EXPECT_EQ(s.y, 7);
  EXPECT_EQ(s.facing, east);
  EXPECT_NE(r.json().find(R"("zone":"LLORKH")"), std::string::npos) << r.json();
}

TEST(Treasures, TheOverlandIsASquareOfItsPicture) {
  // The program is in the adventuring mode there, over a grid that is no
  // walls: the area record's byte is what says it.
  const treasures_rig r;
  r.grid(5, 6, south, 51, 52);
  r.put_byte(area_segment, area_overland, 1);
  const scene s = r.read();
  ASSERT_EQ(r.last, scene_trouble::none);
  EXPECT_EQ(s.screen, scene_screen::travel);
  EXPECT_EQ(s.x, 5);
  EXPECT_EQ(s.y, 6);
  EXPECT_EQ(s.facing, south);
}

// --- The automap -------------------------------------------------------------

/// The party's own bar goes up, in the walk or not.
void put_up_the_partys_bar(const treasures_rig& r) {
  constexpr std::uint16_t bar_entry = 0x134B;
  r.put_word(stack_segment, stack_top, party_bar_return);
  r.put_word(stack_segment, stack_top + 2, adventure.segment);
  r.arrive(menu.segment, bar_entry);
}

/// Tab, and the routine asking for keys a few times.
void press_tab(const treasures_rig& r) {
  r.empty_the_ring();
  r.type(ring_tab);
  for (unsigned i = 0; i < 6; ++i) {
    r.arrive(image_load_segment, key_pending);
  }
}

TEST(Treasures, TabOpensTheMapAtThePartysBar) {
  const treasures_rig r;
  r.on("automap");
  r.lay_party(1, 0);
  r.grid(3, 3, north, 16, 16);
  put_up_the_partys_bar(r);
  press_tab(r);
  EXPECT_TRUE(r.box->automap().panel_on_screen());
  EXPECT_NE(r.box->automap().find(1, 16, 16), nullptr);
}

/// F10 is what the journal's reader brings the bar back with.
TEST(Treasures, TheMapTakesARosterKeyAndLeavesF10) {
  const treasures_rig r;
  r.on("automap");
  r.lay_party(1, 0);
  r.grid(3, 3, north, 16, 16);
  put_up_the_partys_bar(r);
  press_tab(r);
  const auto waits_after_a_poll = [&r](std::uint16_t key) {
    r.empty_the_ring();
    r.type(key);
    r.arrive(image_load_segment, key_pending);
    return r.word(bda::segment, bda::keyboard_buffer_head) !=
           r.word(bda::segment, bda::keyboard_buffer_tail);
  };
  EXPECT_FALSE(waits_after_a_poll(ring_up));
  EXPECT_TRUE(waits_after_a_poll(ring_f10));
}

/// Orlumbor's script hangs the tunnel's walls or the town's as the party
/// crosses between, and a face's number is a door in the one and not in the
/// other: a square's doors are its own side's whichever are hung.
TEST(Treasures, ATownsDoorsAreItsOwnWhileItsTunnelsWallsAreHung) {
  constexpr std::uint16_t wall_sets = 0xA0C4;
  constexpr std::uint8_t all_passable = 0x55;
  constexpr std::array<std::uint16_t, 3> tunnel{2, 0, 0};
  constexpr std::array<std::uint16_t, 3> town{10, 11, 7};
  const treasures_rig r;
  const auto faces = [&](std::uint8_t x, std::uint8_t y,
                         const std::array<std::uint16_t, 3>& hung) {
    r.grid(x, y, north, 27, 27);
    for (std::size_t slot = 0; slot < hung.size(); ++slot) {
      const auto by = static_cast<unsigned>(slot + 1) * 4U;
      r.put_word(r.data(), up(wall_sets, by), hung[slot]);
    }
    const unsigned cell = (y * 16U) + x;
    r.put_byte(map_segment, up(0, cell), 0x29);      // north 2, east 9
    r.put_byte(map_segment, up(0x100, cell), 0x5C);  // south 5, west 12
    r.put_byte(map_segment, up(0x300, cell), all_passable);
    return r.read().view[0].faces;
  };
  using enum scene_face;
  for (const auto& hung : {tunnel, town}) {
    EXPECT_EQ(faces(2, 12, hung), (std::array{opening, door, opening, door}));
    EXPECT_EQ(faces(10, 12, hung), (std::array{door, opening, door, door}));
  }
}

TEST(Treasures, TheOverlandHasNoMapOfItsOwn) {
  const treasures_rig r;
  r.on("automap");
  r.lay_party(1, 0);
  r.grid(5, 5, north, 51, 52);
  r.put_byte(area_segment, area_overland, 1);
  put_up_the_partys_bar(r);
  press_tab(r);
  EXPECT_FALSE(r.box->automap().panel_on_screen());
  EXPECT_EQ(r.box->automap().find(1, 51, 52), nullptr);
}

/// A gate left on foot: the overland goes up in the window, the roster's rows
/// are drawn over the town's map, and the party's own bar comes back.
TEST(Treasures, TheTownsMapIsOffTheOverlandsScreen) {
  constexpr std::uint16_t region_clear = 0x17A3;
  constexpr std::uint16_t roster_drawn = 0x0A20;
  const treasures_rig r;
  r.on("automap");
  r.lay_party(1, 0);
  r.grid(3, 3, north, 16, 16);
  put_up_the_partys_bar(r);
  press_tab(r);
  ASSERT_TRUE(r.box->automap().panel_on_screen());

  // Bottom, right, top and left of one row, above the return address.
  constexpr std::array<std::uint8_t, 4> row{4, 0x26, 4, 0x11};
  unsigned at = stack_top + 4U;
  for (const std::uint8_t edge : row) {
    r.put_word(stack_segment, up(0, at), edge);
    at += 2;
  }
  r.arrive(image_load_segment, region_clear);
  r.arrive(summary.segment, roster_drawn);
  r.grid(5, 5, north, 51, 52);
  r.put_byte(area_segment, area_overland, 1);
  put_up_the_partys_bar(r);
  ASSERT_TRUE(r.box->automap().roster_over_stranded());
  r.empty_the_ring();
  r.arrive(image_load_segment, key_pending);
  EXPECT_FALSE(r.box->automap().stranded());
  EXPECT_FALSE(r.box->automap().roster_over_stranded())
      << "the panel's rect cleared and the roster asked for again";
  EXPECT_TRUE(r.box->automap().panel_open()) << "for the next town";
}

// --- The journal -------------------------------------------------------------

/// The program is about to say `text`, as a new message or after the last.
void says(const treasures_rig& r, std::string_view text, bool anew) {
  constexpr std::uint16_t message_box = 0x6A8A;
  constexpr std::uint16_t text_at = 0x1800;
  r.put_text(stack_segment, text_at, text);
  r.put_word(stack_segment, stack_top + 4, text_at);
  r.put_word(stack_segment, stack_top + 6, stack_segment);
  r.put_byte(stack_segment, stack_top + 8, anew ? 1 : 0);
  r.arrive(image_load_segment, message_box);
}

TEST(Treasures, ACitationIsInTheNarration) {
  const treasures_rig r;
  r.on("journal");
  says(r, "YOU MAKE A NOTE OF IT AS JOURNAL ENTRY #4.", true);
  ASSERT_EQ(r.box->journal().seen().size(), 1U);
  EXPECT_EQ(r.box->journal().seen().front().what.number, 4);
  EXPECT_EQ(r.box->journal().seen().front().what.kind, journal_kind::entry);
  // And one whose number is another print's.
  says(r, "YOU MAKE A NOTE OF IT AS JOURNAL ENTRY ", true);
  says(r, "14", false);
  EXPECT_EQ(r.box->journal().seen().size(), 2U);
  EXPECT_EQ(r.box->journal().reader(), journal_reader_mode::closed);
}

TEST(Treasures, TheNumberTheBookletDoesNotHaveIsTheScenesEntry) {
  const treasures_rig r;
  r.on("journal");
  says(r, "YOU MAKE A NOTE OF IT AS JOURNAL ENTRY #109.", true);
  ASSERT_EQ(r.box->journal().seen().size(), 1U);
  EXPECT_EQ(r.box->journal().seen().front().what.number, 15);
}

/// The menu-bar routine has cut `bar` into groups, one a capital, for the
/// call that returns to `returns_to`, over a fresh answer table.
void routine_has_cut(const treasures_rig& r, std::string_view bar,
                     std::uint16_t returns_to) {
  constexpr std::uint16_t groups_parsed = 0x1453;
  constexpr std::uint16_t copy = frame_base - bar_below;
  constexpr std::uint16_t table = frame_base - groups_below;
  constexpr unsigned answers = 20;
  for (unsigned i = 0; i < 2 * answers; ++i) {
    r.put_byte(r.data(), up(data_answers, i), 0xFF);
  }
  r.put_text(stack_segment, copy, bar);
  unsigned groups = 0;
  for (unsigned i = 0; i < bar.size(); ++i) {
    const auto character = static_cast<std::uint8_t>(bar[i]);
    if (character >= 'A' && character <= 'Z') {
      r.put_byte(r.data(), up(data_answers, 2U * groups),
                 static_cast<std::uint8_t>(groups));
      r.put_byte(r.data(), up(data_answers, (2U * groups) + 1U), character);
      ++groups;
      r.put_byte(stack_segment, up(table, 2U * groups),
                 static_cast<std::uint8_t>(i + 1));
    }
    if (i + 1 == bar.size() || bar[i + 1] == ' ') {
      r.put_byte(stack_segment, up(table, (2U * groups) + 1U),
                 static_cast<std::uint8_t>(i + 1));
    }
  }
  r.put_byte(stack_segment, up(table, 1), static_cast<std::uint8_t>(groups));
  r.put_word(stack_segment, frame_base + 2, returns_to);
  r.put_word(stack_segment, frame_base + 4, adventure.segment);
  r.arrive(menu.segment, groups_parsed);
}

[[nodiscard]] std::string routine_copy(const treasures_rig& r) {
  std::string out;
  constexpr std::uint16_t copy = frame_base - bar_below;
  for (unsigned i = 1; i <= r.byte(stack_segment, copy); ++i) {
    out += static_cast<char>(r.byte(stack_segment, up(copy, i)));
  }
  return out;
}

/// The words the routine's table cuts its copy into.
[[nodiscard]] std::string words_of_the_table(const treasures_rig& r) {
  constexpr std::uint16_t table = frame_base - groups_below;
  const std::string bar = routine_copy(r);
  std::string out;
  for (unsigned i = 1; i <= r.byte(stack_segment, up(table, 1)); ++i) {
    const unsigned first = r.byte(stack_segment, up(table, 2U * i));
    const unsigned last = r.byte(stack_segment, up(table, (2U * i) + 1U));
    out += bar.substr(first - 1U, last - first + 1U) + "|";
  }
  return out;
}

/// The number the routine answers `letter` with, or 0xFF.
[[nodiscard]] unsigned number_of(const treasures_rig& r, char letter) {
  for (unsigned i = 0; i < 20; ++i) {
    if (r.byte(r.data(), up(data_answers, (2U * i) + 1U)) ==
        static_cast<std::uint8_t>(letter)) {
      return r.byte(r.data(), up(data_answers, 2U * i));
    }
  }
  return 0xFF;
}

TEST(Treasures, NotesTakesAreasPlaceOnThePartysBar) {
  constexpr std::string_view party_bar =
      "Move Area Cast View Encamp Search Look";
  const treasures_rig r;
  r.on("journal");
  routine_has_cut(r, "Exit", move_bar_return);
  EXPECT_EQ(routine_copy(r), "Exit");
  r.put_byte(r.data(), data_overhead_view, 1);
  routine_has_cut(r, party_bar, party_bar_return);
  EXPECT_EQ(routine_copy(r), party_bar) << "Area is what takes the view down";
  r.put_byte(r.data(), data_overhead_view, 0);
  routine_has_cut(r, party_bar, party_bar_return);
  EXPECT_EQ(routine_copy(r), "Move Notes Cast View Encamp Search Look");
  EXPECT_EQ(words_of_the_table(r), "Move|Notes|Cast|View|Encamp|Search|Look|");
  EXPECT_EQ(number_of(r, 'N'), 8U) << "seven is a word of the program's";
  r.put_byte(r.data(), data_out_flag, 0);
  r.arrive(adventure.segment, party_bar_return, 8);
  EXPECT_EQ(r.box->journal().reader(), journal_reader_mode::listing);
}

TEST(Treasures, WhereTheProgramLeavesAreaOffNotesIsAWordMore) {
  const treasures_rig r;
  r.on("journal");
  routine_has_cut(r, "Move Cast View Encamp Search Look", party_bar_return);
  EXPECT_EQ(routine_copy(r), "Move Notes Cast View Encamp Search Look");
  EXPECT_EQ(words_of_the_table(r), "Move|Notes|Cast|View|Encamp|Search|Look|");
  EXPECT_EQ(number_of(r, 'N'), 8U);
  EXPECT_EQ(number_of(r, 'C'), 1U) << "the program's own";
}

TEST(Treasures, TheBarsKeyIsPutInOnceTheScreenIsBack) {
  // Composing the screen empties the key buffer where it loads a picture.
  constexpr std::uint16_t composer_segment = image_load_segment + 0x105;
  constexpr std::uint16_t composer = 0xDE;
  constexpr std::uint8_t far_return = 0xCB;
  const treasures_rig r;
  r.put_byte(composer_segment, composer, far_return);
  r.on("journal");
  r.lay_party(1, 0);
  r.grid(5, 5, north, 51, 52);
  r.box->journal().set_reader(journal_reader_mode::listing);
  r.box->journal().set_on_screen(true);
  r.empty_the_ring();
  r.type(ring_escape);
  r.arrive(image_load_segment, key_pending);
  ASSERT_EQ(r.box->journal().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.word(bda::segment, bda::keyboard_buffer_head),
            r.word(bda::segment, bda::keyboard_buffer_tail))
      << "nothing for the composer to lose";
  r.empty_the_ring();
  for (unsigned i = 0; i < 40; ++i) {
    r.box->step();
  }
  EXPECT_EQ(r.word(bda::segment, bda::keyboard_buffer), ring_f10);
  EXPECT_EQ(r.word(bda::segment, bda::keyboard_buffer_tail),
            bda::keyboard_buffer + 2)
      << "once";
}

// --- modern-controls ---------------------------------------------------------

TEST(Treasures, HomeAndEndAreUpAndDownAtTheListsAndThePartysBars) {
  const treasures_rig r;
  r.on("modern-controls");
  for (const auto& [from, returns_to] :
       {std::pair<module_at, std::uint16_t>{menu, 0x234D},  // every list
        {adventure, party_bar_return},
        {camp, 0x2F19},
        {camp, 0x127A},
        {camp, 0x1901},
        {camp, 0x15F3},
        {runner, 0x11B8},
        {vault, 0x0186},
        {view, 0x3E52},
        {summary, 0x38F7}}) {
    EXPECT_EQ(r.press(ring_home, from, returns_to), ring_up) << returns_to;
    EXPECT_EQ(r.press(ring_end, from, returns_to), ring_down) << returns_to;
  }
  EXPECT_EQ(r.press(ring_home, fight, 0x0E6F), ring_home);
  r.put_byte(stack_segment, frame_base - two_rows_below, 1);
  EXPECT_EQ(r.press(ring_home, runner, 0x11B8), ring_home)
      << "Up there is the row above, not a member";
}

TEST(Treasures, WalkingHomeAndEndSelectAMemberAndWrap) {
  const treasures_rig r;
  r.on("modern-controls");
  r.lay_party(4, 3);
  EXPECT_NE(r.press(ring_end, adventure, move_bar_return), ring_end);
  EXPECT_EQ(r.selected(), 0U);
  EXPECT_EQ(r.press(ring_up, adventure, move_bar_return), ring_up) << "a step";
  EXPECT_EQ(r.selected(), 0U);
}

TEST(Treasures, TheSaveSlotsBarSelectsAMemberOnlyFromCamp) {
  constexpr std::uint16_t slot_bar_return = 0x2F2F;
  const treasures_rig r;
  r.on("modern-controls");
  r.lay_party(4, 1);
  EXPECT_EQ(r.press(ring_down, slots, slot_bar_return), ring_down);
  r.put_byte(r.data(), data_mode, 2);
  EXPECT_NE(r.press(ring_down, slots, slot_bar_return), ring_down);
  EXPECT_EQ(r.selected(), 2U);
}

TEST(Treasures, ADigitAtThePickerSelectsThatMember) {
  const treasures_rig r;
  r.on("modern-controls");
  r.lay_party(4, 1);
  EXPECT_EQ(r.press(ring_3, view, 0x3E52), ring_up);
  EXPECT_EQ(r.selected(), 3U) << "the Up it reads steps back to the third";
}

TEST(Treasures, EscapeIsNoAtAYesNoQuestionAndNowhereElse) {
  const treasures_rig r;
  r.on("modern-controls");
  EXPECT_EQ(r.press(ring_escape, menu, 0x2594), ring_no);
  EXPECT_EQ(r.press(ring_escape, camp, 0x2F19), ring_escape);
}

TEST(Treasures, AnArrowTypesNoDigitIntoALine) {
  constexpr std::uint16_t second_half = 0x6D42;
  constexpr std::uint8_t left = 0x4B;
  const treasures_rig r;
  r.arrive(image_load_segment, second_half, left);
  EXPECT_EQ(r.box->processor().regs().get(cpu::reg8::al), left) << "off";
  r.on("modern-controls");
  r.arrive(image_load_segment, second_half, left);
  EXPECT_EQ(r.box->processor().regs().get(cpu::reg8::al), 0);
}

TEST(Treasures, TheLineEditorSaysWhenItIsReading) {
  constexpr std::uint16_t editor_entry = 0x6CAD;
  constexpr std::uint16_t editor_return = 0x6FA0;
  const treasures_rig r;
  EXPECT_EQ(text_entry_now(*r.box), text_entry::unknown);
  r.on("modern-controls");
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
  r.arrive(image_load_segment, editor_entry);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::reading);
  r.arrive(image_load_segment, editor_return);
  EXPECT_EQ(text_entry_now(*r.box), text_entry::not_reading);
}

// --- The selection block over a picture of paper -----------------------------

/// The frames of a list row's glyph in `colour` at a text cell: the path that
/// draws a picture's pixels, the picture routine, the blitter and the string
/// routine that called it.
constexpr std::uint16_t picture_frame = 0x1080;
constexpr std::uint16_t blitter = 0x1100;
void lay_a_list_rows_glyph(const treasures_rig& r, std::uint8_t colour,
                           std::uint8_t row, std::uint8_t column) {
  constexpr std::uint16_t drawer = 0x1180;
  r.put_word(stack_segment, frame_base, picture_frame);
  r.put_word(stack_segment, frame_base + 8, colour);
  r.put_word(stack_segment, frame_base + 0x10, up(row * 8U, 0));
  r.put_word(stack_segment, frame_base + 0x12, up(column * 8U, 0));
  r.put_word(stack_segment, picture_frame, blitter);
  r.put_word(stack_segment, picture_frame + 2, 0x64DA);
  r.put_word(stack_segment, picture_frame + 4, image_load_segment);
  r.put_word(stack_segment, blitter, drawer);
  r.put_word(stack_segment, blitter + 2, 0x65E8);
  r.put_word(stack_segment, blitter + 4, image_load_segment);
  r.put_word(stack_segment, blitter + 6 + 8, colour);
  r.put_word(stack_segment, blitter + 6 + 6, 0);
  r.put_word(stack_segment, blitter + 6 + 0x0A, row);
  r.put_word(stack_segment, blitter + 6 + 0x0C, column);
  r.put_word(stack_segment, drawer + 2, 0x1C15);
  r.put_word(stack_segment, drawer + 4, menu.segment);
  r.put_word(stack_segment, drawer + 0x0C, colour);
}

/// A cell the program draws, down its lettering path and to the blitter's
/// end; its letter is a pixel of ink in the middle.
void draw_a_cell(const treasures_rig& r, std::uint8_t colour, std::uint8_t row,
                 std::uint8_t column) {
  lay_a_list_rows_glyph(r, colour, row, column);
  r.arrive(image_load_segment, 0x6178);
  r.put_pixel((column * 8U) + 3U, (row * 8U) + 3U,
              r.byte(stack_segment, frame_base + 8));
  cpu::registers& regs = r.stand_on(image_load_segment, 0x64DA);
  regs[cpu::reg16::bp] = blitter;
  r.box->step();
}

/// The selection's colour, which the list's call point has by then put in
/// place of the program's white, and a row's that is not selected.
constexpr std::uint8_t lit = 0x0E;
constexpr std::uint8_t unlit = 0x0A;

TEST(Treasures, ASelectedRowsCellIsFilledAndItsLetterBlack) {
  treasures_rig r;
  r.attach_mode_13h();
  draw_a_cell(r, lit, 5, 10);
  EXPECT_EQ(r.pixel(80, 40), texture(80, 40)) << "off, the paper";
  r.on("modern-controls");
  draw_a_cell(r, unlit, 6, 10);
  EXPECT_EQ(r.pixel(80, 48), texture(80, 48)) << "not the selected row";
  draw_a_cell(r, lit, 5, 10);
  EXPECT_EQ(r.pixel(83, 43), 0) << "the letter";
  EXPECT_EQ(r.pixel(80, 40), lit);
  EXPECT_EQ(r.pixel(87, 47), lit);
  // The margin outside is above and on the left: the letters have a column
  // of their own cell free on the right.
  EXPECT_EQ(r.pixel(80, 39), lit);
  EXPECT_EQ(r.pixel(79, 44), lit);
  EXPECT_EQ(r.pixel(88, 44), texture(88, 44));
}

TEST(Treasures, ALetterInABlockHasNoShadow) {
  constexpr std::uint16_t pixel_chosen = 0x61A0;
  constexpr std::uint16_t pixel_done = 0x61AD;
  treasures_rig r;
  r.attach_mode_13h();
  r.on("modern-controls");
  const cpu::registers& regs = r.box->processor().regs();
  const auto a_shadow_pixel_goes_to = [&](std::uint8_t colour) {
    lay_a_list_rows_glyph(r, colour, 5, 10);
    r.arrive(image_load_segment, 0x6178);
    r.put_byte(image_load_segment, pixel_done, 0xF4);
    r.arrive(image_load_segment, pixel_chosen, glyph_pictures::shadow);
    return regs.ip;
  };
  EXPECT_GE(a_shadow_pixel_goes_to(lit), pixel_done);
  EXPECT_LT(a_shadow_pixel_goes_to(unlit), pixel_done);
}

TEST(Treasures, ACellDrawnOverABlockGetsItsPaperBackFirst) {
  treasures_rig r;
  r.attach_mode_13h();
  r.on("modern-controls");
  draw_a_cell(r, lit, 5, 10);
  draw_a_cell(r, unlit, 5, 10);
  EXPECT_EQ(r.pixel(80, 40), texture(80, 40));
  EXPECT_EQ(r.pixel(83, 43), unlit) << "the letter";
  EXPECT_EQ(r.pixel(80, 39), texture(80, 39)) << "and the margin";
  EXPECT_EQ(r.pixel(79, 44), texture(79, 44));
  EXPECT_FALSE(r.box->margins().any(0));
}

TEST(Treasures, ABlockUnderTheFrameHasNoMarginInIt) {
  treasures_rig r;
  r.attach_mode_13h();
  r.on("modern-controls");
  draw_a_cell(r, lit, 1, 10);
  EXPECT_EQ(r.pixel(80, 8), lit);
  EXPECT_EQ(r.pixel(79, 12), lit) << "beside it there is one";
  for (unsigned x = 79; x < 88; ++x) {
    EXPECT_EQ(r.pixel(x, 7), texture(x, 7)) << x;
  }
}

TEST(Treasures, ALetterDrawnBesideABlockTakesItsMarginWithIt) {
  // The program puts a prompt over a bar a cell at a time from the left, and
  // draws a letter's ink and shadow only: what this machine had in the cell
  // has to go before it.
  treasures_rig r;
  r.attach_mode_13h();
  r.on("modern-controls");
  draw_a_cell(r, lit, 5, 10);
  ASSERT_EQ(r.pixel(79, 40), lit);
  draw_a_cell(r, unlit, 5, 9);
  draw_a_cell(r, unlit, 5, 10);
  for (unsigned y = 39; y < 48; ++y) {
    EXPECT_EQ(r.pixel(79, y), texture(79, y)) << y;
  }
}

// --- message-pause -----------------------------------------------------------

/// AX after the `push ax` of a wait at `segment:offset`, called from
/// `script.segment:return_offset`, over `locals` bytes of its own.
[[nodiscard]] std::uint16_t waits(const treasures_rig& r, std::uint16_t segment,
                                  std::uint16_t offset, std::uint16_t ax,
                                  std::uint16_t return_offset = 0x0100,
                                  std::uint16_t locals = 0) {
  r.put_word(stack_segment, stack_top + 2, return_offset);
  r.put_word(stack_segment, stack_top + 4, script.segment);
  cpu::registers& regs = r.stand_on(segment, offset);
  regs[cpu::reg16::bp] = up(stack_top, locals);
  regs[cpu::reg16::ax] = ax;
  r.box->step();
  return r.box->processor().regs()[cpu::reg16::ax];
}

void prints_a_line(const treasures_rig& r) {
  constexpr std::uint16_t print_clear_call = 0x0C61;
  r.put_text(r.data(), data_print_line, "A");
  r.arrive(script.segment, print_clear_call);
}

TEST(Treasures, AMessagesPauseIsLengthenedAndAnAnimationsIsNot) {
  constexpr std::uint16_t pause_push = 0x7318;
  constexpr std::uint16_t animation_return = 0x2455;
  constexpr std::uint16_t speed_four = 400;
  const treasures_rig r;
  r.put_far(data_record, area_segment);
  EXPECT_EQ(waits(r, image_load_segment, pause_push, speed_four), speed_four);
  r.on("message-pause");
  EXPECT_EQ(waits(r, image_load_segment, pause_push, speed_four), 1500U);
  EXPECT_EQ(
      waits(r, image_load_segment, pause_push, speed_four, animation_return),
      speed_four);
}

TEST(Treasures, TheScriptsWaitIsRaisedOnceForAPrintedLine) {
  constexpr std::uint16_t script_push = 0x1CE8;
  constexpr std::uint16_t script_delay = 600;
  const treasures_rig r;
  r.put_far(data_record, area_segment);
  r.on("message-pause");
  const auto scripts_wait = [&r] {
    return waits(r, script.segment, script_push, script_delay, 0x0100, 2);
  };
  EXPECT_EQ(scripts_wait(), script_delay);
  prints_a_line(r);
  EXPECT_EQ(scripts_wait(), 1500U);
  EXPECT_EQ(scripts_wait(), script_delay);
  // How far off the last meeting stood is still in the record after it.
  prints_a_line(r);
  r.put_byte(area_segment, area_approach, 2);
  EXPECT_EQ(scripts_wait(), 1500U);
}

// --- The faces ---------------------------------------------------------------

TEST(Treasures, AGlyphsPixelIsTheFacesOwn) {
  constexpr std::uint16_t pixel_loaded = 0x619B;
  constexpr unsigned index = 'H' % 64U;
  constexpr std::uint8_t the_programs = 0x42;
  const treasures_rig r;
  r.put_far(data_glyphs, glyphs_segment);
  r.on("font-sans");
  const glyph_pictures::glyph wanted =
      glyph_pictures::faced(text_face::face::sans, index);
  const auto loads = [&](std::uint16_t segment, unsigned offset) {
    cpu::registers& regs = r.stand_on(image_load_segment, pixel_loaded);
    regs[cpu::sreg::ds] = segment;
    regs[cpu::reg16::si] = up(offset, 1);
    regs.set(cpu::reg8::al, the_programs);
    r.box->step();
    return r.box->processor().regs().get(cpu::reg8::al);
  };
  for (unsigned i = 0; i < cell_bytes; ++i) {
    EXPECT_EQ(loads(glyphs_segment, picture_header + (index * cell_bytes) + i),
              wanted[i])
        << i;
  }
  EXPECT_EQ(loads(paper_segment, 0x400), the_programs) << "another picture";
}

TEST(Treasures, AWhiteLetterIsNotDrawnInTheProgramsHandFirst) {
  constexpr std::uint16_t plain_draw = 0x5013;
  constexpr std::uint16_t after_it = 0x5027;
  const treasures_rig r;
  r.put_far(data_glyphs, glyphs_segment);
  const auto goes_to = [&](std::uint16_t picture) {
    r.put_byte(stack_segment, frame_base + 0x0A, 'H' % 64U);
    r.put_word(stack_segment, frame_base + 0x0C, 0);
    r.put_word(stack_segment, frame_base + 0x0E, picture);
    r.put_byte(image_load_segment, after_it, 0xF4);
    r.arrive(image_load_segment, plain_draw);
    return r.box->processor().regs().ip;
  };
  EXPECT_LT(goes_to(glyphs_segment), after_it) << "off";
  r.on("font-chisel");
  EXPECT_GE(goes_to(glyphs_segment), after_it);
  EXPECT_LT(goes_to(paper_segment), after_it) << "another picture";
}

// --- The cheats --------------------------------------------------------------

TEST(Treasures, InvulnerableZeroesAPartyMembersDamage) {
  constexpr std::uint16_t damage_entry = 0x10FC;
  const treasures_rig r;
  r.on("cheat-invulnerable");
  r.lay_party(1, 0);
  for (const auto& [side, left] :
       {std::pair<std::uint8_t, std::uint16_t>{0, 0}, {1, 12}}) {
    r.put_byte(party_segment, record_side, side);
    // The far return, the damage, then the target's far pointer.
    r.put_word(stack_segment, stack_top + 4, 12);
    r.put_word(stack_segment, stack_top + 6, 0);
    r.put_word(stack_segment, stack_top + 8, party_segment);
    r.arrive(image_load_segment, damage_entry);
    EXPECT_EQ(r.word(stack_segment, stack_top + 4), left) << unsigned{side};
  }
}

TEST(Treasures, KillAllDownsTheEnemiesAtTheEndCheck) {
  constexpr std::uint16_t end_check = 0x10FA;
  constexpr std::uint16_t scratch = 0x0F00;
  const treasures_rig r;
  r.on("cheat-kill-all");
  ASSERT_EQ(r.box->seams().pull("cheat-kill-all", r.box->time()),
            seam_reason::none);
  r.lay_party(2, 0);
  r.put_byte(r.data(), data_mode, 5);
  r.put_byte(party_segment, record_bytes + record_side, 1);
  r.put_word(party_segment, record_bytes + record_scratch, scratch);
  r.put_word(party_segment, record_bytes + record_scratch + 2, party_segment);
  r.put_byte(r.data(), data_side_counts, 1);
  r.put_byte(r.data(), data_side_counts + 1, 1);
  r.arrive(fight.segment, end_check);
  EXPECT_EQ(r.member(1, record_hp), 0U);
  EXPECT_EQ(r.member(1, record_held), 0U);
  EXPECT_EQ(r.member(0, record_hp), 30U);
  EXPECT_EQ(r.byte(r.data(), data_side_counts + 1), 0U);
}

TEST(Treasures, WoundPartyLeavesThePartyOnOneAtCamp) {
  const treasures_rig r;
  r.on("cheat-wound-party");
  ASSERT_EQ(r.box->seams().pull("cheat-wound-party", r.box->time()),
            seam_reason::none);
  r.lay_party(2, 0);
  r.put_byte(r.data(), data_mode, 2);
  r.arrive(0x2000, 0);
  EXPECT_EQ(r.member(0, record_hp), 1U);
  EXPECT_EQ(r.member(1, record_hp), 1U);
}

}  // namespace
}  // namespace amberfolio::machine
