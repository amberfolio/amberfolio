// SPDX-License-Identifier: AGPL-3.0-only
//
// The menu-letters piece of `modern-controls` (#706) on the four programs
// whose party menu is a pick-list: a letter takes its row, and the rows'
// letters are marked. Each test stands the processor on one of the
// program's points (a HLT there) with the list routine's frame laid as the
// program lays it, and a stand-in for the string routine that only returns.
//
// The offsets below are restated rather than read out of the seam, which is
// the seam suites' rule. **Every byte and every row here is this file's
// own** (PLAN.md §6).

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/sha256.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

constexpr std::string_view seam_id = "modern-controls";

struct program_facts {
  std::string_view name;
  std::string_view fingerprint;
  std::uint16_t dgroup_paragraphs;
  /// The words the menu overlay's segment and the party menu's are in.
  std::uint16_t word_menu;
  std::uint16_t word_loop;
  /// In the menu overlay: the key's read, the return from the menu-bar
  /// routine into the list routine, the row drawn unlit and the key not yet
  /// acted on, every row drawn, and one row drawn unlit.
  std::uint16_t read_point;
  std::uint16_t list_return;
  std::uint16_t key_next;
  std::uint16_t rows_drawn;
  std::uint16_t row_unlit;
  /// In the party menu's overlay: the return from the list routine.
  std::uint16_t menu_return;
  /// Above the list routine's BP.
  std::uint16_t head_at;
  std::uint16_t last_row_at;
  std::uint16_t first_row_at;
  std::uint16_t column_at;
  /// The data segment's: the list's top row, the game mode, the pushback.
  std::uint16_t data_top;
  std::uint16_t data_mode;
  std::uint16_t data_pushback;
  /// The bright and the plain colour: in the list's frame, or in the data
  /// segment.
  bool colours_in_frame;
  std::uint16_t bright_at;
  std::uint16_t plain_at;
  std::uint16_t string_entry;
  /// The data segment's, on a program that has taken the key off the ring:
  /// how many characters of it are to come, and the key (its scan code when
  /// there are two, the first of them zero).
  std::uint16_t data_keys_held{0};
  std::uint16_t data_held_key{0};
};

constexpr std::array<program_facts, 6> programs{{
    {.name = "Secret",
     .fingerprint =
         "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e",
     .dgroup_paragraphs = 0xDE2,
     .word_menu = 0x16C0,
     .word_loop = 0xF00,
     .read_point = 0x05A0,
     .list_return = 0x1651,
     .key_next = 0x165F,
     .rows_drawn = 0x0F17,
     .row_unlit = 0x1151,
     .menu_return = 0x0379,
     .head_at = 0x14,
     .last_row_at = 0x18,
     .first_row_at = 0x1C,
     .column_at = 0x1E,
     .data_top = 0x8A5F,
     .data_mode = 0x67E7,
     .data_pushback = 0xA6E9,
     .colours_in_frame = true,
     .bright_at = 0x20,
     .plain_at = 0x22,
     .string_entry = 0x575D},
    {.name = "Pools",
     .fingerprint =
         "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69",
     .dgroup_paragraphs = 0x9E7,
     .word_menu = 0x1090,
     .word_loop = 0x760,
     .read_point = 0x137D,
     .list_return = 0x2053,
     .key_next = 0x20CF,
     .rows_drawn = 0x1890,
     .row_unlit = 0x1ABE,
     .menu_return = 0x02B5,
     .head_at = 0x16,
     .last_row_at = 0x1A,
     .first_row_at = 0x1E,
     .column_at = 0x20,
     .data_top = 0xAAE3,
     .data_mode = 0x880C,
     .data_pushback = 0xFB87,
     .colours_in_frame = false,
     .bright_at = 0xAB38,
     .plain_at = 0xAB36,
     .string_entry = 0x4B44},
    {.name = "Champions",
     .fingerprint =
         "e51d88ecef07cffe4a14036de3dbdc6ce7e7ff0db7482f3771d6f99eb7bbb956",
     .dgroup_paragraphs = 0xBC6,
     .word_menu = 0xFE0,
     .word_loop = 0xA50,
     .read_point = 0x05B8,
     .list_return = 0x15D2,
     .key_next = 0x15E0,
     .rows_drawn = 0x0E91,
     .row_unlit = 0x10CB,
     .menu_return = 0x0369,
     .head_at = 0x14,
     .last_row_at = 0x18,
     .first_row_at = 0x1C,
     .column_at = 0x1E,
     .data_top = 0x6E0D,
     .data_mode = 0x4B49,
     .data_pushback = 0x8A55,
     .colours_in_frame = true,
     .bright_at = 0x20,
     .plain_at = 0x22,
     .string_entry = 0x5563},
    {.name = "Knights",
     .fingerprint =
         "91b672327e7a950bcf8f044990156bbe254103c79820a4b07433aee86d3dde40",
     .dgroup_paragraphs = 0xBCE,
     .word_menu = 0xEA0,
     .word_loop = 0x620,
     .read_point = 0x115D,
     .list_return = 0x1E4A,
     .key_next = 0x1EC3,
     .rows_drawn = 0x1670,
     .row_unlit = 0x189E,
     .menu_return = 0x02B9,
     .head_at = 0x16,
     .last_row_at = 0x1A,
     .first_row_at = 0x1E,
     .column_at = 0x20,
     .data_top = 0xC0F5,
     .data_mode = 0x8C4E,
     .data_pushback = 0xFB8F,
     .colours_in_frame = false,
     .bright_at = 0xC14A,
     .plain_at = 0xC148,
     .string_entry = 0x51AA},
    {.name = "Gateway",
     .fingerprint =
         "0222834b801d9bae16b50ede0b1e738be5aa4803440980915081a1e5cfca5c00",
     .dgroup_paragraphs = 0x4C7,
     .word_menu = 0x1170,
     .word_loop = 0xB70,
     .read_point = 0x145B,
     .list_return = 0x2152,
     .key_next = 0x2165,
     .rows_drawn = 0x199C,
     .row_unlit = 0x1BEA,
     .menu_return = 0x05D0,
     .head_at = 0x14,
     .last_row_at = 0x18,
     .first_row_at = 0x1C,
     .column_at = 0x1E,
     .data_top = 0x858C,
     .data_mode = 0x5D8A,
     .data_pushback = 0,
     .colours_in_frame = true,
     .bright_at = 0x20,
     .plain_at = 0x22,
     .string_entry = 0x15A9,
     .data_keys_held = 0x178C,
     .data_held_key = 0x5B7E},
    {.name = "Treasures",
     .fingerprint =
         "50bc5fa7f04b611eb5446d02c2b4d5bfe76d35b34f2fb5c57a8cfce8f6a3e86f",
     .dgroup_paragraphs = 0xC3E,
     .word_menu = 0x1220,
     .word_loop = 0x840,
     .read_point = 0x152D,
     .list_return = 0x234D,
     .key_next = 0x23C9,
     .rows_drawn = 0x1A4E,
     .row_unlit = 0x1D91,
     .menu_return = 0x02C5,
     .head_at = 0x16,
     .last_row_at = 0x1A,
     .first_row_at = 0x1E,
     .column_at = 0x20,
     .data_top = 0xA1CA,
     .data_mode = 0x7E24,
     .data_pushback = 0xF2D1,
     .colours_in_frame = false,
     .bright_at = 0xA222,
     .plain_at = 0xA220,
     .string_entry = 0x6569},
}};

void PrintTo(const program_facts& p, std::ostream* out) { *out << p.name; }

/// Where this test puts the two overlays, the list and a stack; the BPs of
/// the list routine and of what it calls; the selection's word, on the
/// stack as the party menu's own is.
constexpr std::uint16_t menu_segment = 0x6000;
constexpr std::uint16_t loop_segment = 0x6400;
constexpr std::uint16_t other_segment = 0x6800;
constexpr std::uint16_t list_segment = 0x5800;
constexpr std::uint16_t stack_segment = 0x5000;
constexpr std::uint16_t inner_bp = 0x0600;
constexpr std::uint16_t list_bp = 0x0800;
constexpr std::uint16_t selection_at = 0x0900;
constexpr std::uint16_t node_size = 0x40;

constexpr std::uint8_t first_row = 12;
constexpr std::uint8_t last_row = 22;
constexpr std::uint8_t column = 9;
constexpr std::uint8_t bright = 0x0F;
constexpr std::uint8_t plain = 0x0A;

/// Keys as the BIOS ring holds them.
constexpr std::uint16_t ring_first = 0x1E;
constexpr std::uint16_t ring_enter = 0x1C0D;
constexpr std::uint16_t ring_down = 0x5000;
constexpr std::uint16_t ring_q = 0x1071;
constexpr std::uint16_t ring_big_q = 0x1051;
constexpr std::uint16_t ring_t = 0x1474;
constexpr std::uint16_t ring_s = 0x1F73;
constexpr std::uint16_t ring_alt_q = 0x1000;

/// One letter the string routine was handed.
struct drawn {
  std::uint16_t column;
  std::uint16_t row;
  std::uint16_t colour;
  std::string text;

  bool operator==(const drawn&) const = default;
};

void PrintTo(const drawn& d, std::ostream* out) {
  *out << d.text << " at " << d.column << "," << d.row << " in " << d.colour;
}

class SeamMenuLetters : public ::testing::TestWithParam<program_facts> {
 protected:
  void SetUp() override {
    box_ = std::make_unique<machine>(memory_layout::pc);
    sha256_digest digest;
    ASSERT_TRUE(parse_digest(GetParam().fingerprint, digest));
    box_->seams().loaded(digest, image_load_segment);
    put_word(image_load_segment, GetParam().word_menu, menu_segment);
    put_word(image_load_segment, GetParam().word_loop, loop_segment);
    // The string routine's stand-in: a NOP, which the step that makes the
    // call takes too, and a far return that drops six words.
    const std::uint16_t entry = GetParam().string_entry;
    put_byte(image_load_segment, entry, 0x90);
    put_byte(image_load_segment, static_cast<std::uint16_t>(entry + 1), 0xCA);
    put_word(image_load_segment, static_cast<std::uint16_t>(entry + 2), 12);
    lay_menu({"Quarry", "Rope", "Tar Pit", "Upland"}, 1);
  }

  void arm() { ASSERT_EQ(box_->seams().enable(seam_id), seam_reason::none); }

  [[nodiscard]] static std::uint16_t data_segment() {
    return static_cast<std::uint16_t>(image_load_segment +
                                      GetParam().dgroup_paragraphs);
  }

  void put_byte(std::uint16_t segment, std::uint16_t offset,
                std::uint8_t value) {
    box_->memory().ram()[cpu::physical_address(segment, offset)] = value;
  }

  void put_word(std::uint16_t segment, std::uint16_t offset,
                std::uint16_t value) {
    put_byte(segment, offset, static_cast<std::uint8_t>(value));
    put_byte(segment, static_cast<std::uint16_t>(offset + 1),
             static_cast<std::uint8_t>(value >> 8U));
  }

  [[nodiscard]] std::uint8_t byte(std::uint16_t segment,
                                  std::uint16_t offset) const {
    return box_->memory().ram()[cpu::physical_address(segment, offset)];
  }

  [[nodiscard]] std::uint16_t word(std::uint16_t segment,
                                   std::uint16_t offset) const {
    return static_cast<std::uint16_t>(
        byte(segment, offset) |
        (byte(segment, static_cast<std::uint16_t>(offset + 1)) << 8U));
  }

  /// The list routine's frame over `rows`, called by the party menu, with
  /// `selected` the selection.
  void lay_menu(const std::vector<std::string>& rows, std::uint16_t selected) {
    const program_facts& p = GetParam();
    for (std::size_t i = 0; i < rows.size(); ++i) {
      const auto at = static_cast<std::uint16_t>((i + 1) * node_size);
      put_byte(list_segment, at, static_cast<std::uint8_t>(rows[i].size()));
      for (std::size_t c = 0; c < rows[i].size(); ++c) {
        put_byte(list_segment, static_cast<std::uint16_t>(at + 1 + c),
                 static_cast<std::uint8_t>(rows[i][c]));
      }
      put_byte(list_segment, static_cast<std::uint16_t>(at + 0x29), 0);
      const bool last = i + 1 == rows.size();
      put_word(list_segment, static_cast<std::uint16_t>(at + 0x2A),
               last ? 0 : static_cast<std::uint16_t>(at + node_size));
      put_word(list_segment, static_cast<std::uint16_t>(at + 0x2C),
               last ? 0 : list_segment);
    }
    put_word(stack_segment, list_bp + 2, p.menu_return);
    put_word(stack_segment, list_bp + 4, loop_segment);
    put_word(stack_segment, list_bp + 0x0A, selection_at);
    put_word(stack_segment, list_bp + 0x0C, stack_segment);
    put_word(stack_segment, above(p.head_at), node_size);
    put_word(stack_segment, above(p.head_at + 2), list_segment);
    put_byte(stack_segment, above(p.first_row_at), first_row);
    put_byte(stack_segment, above(p.last_row_at), last_row);
    put_byte(stack_segment, above(p.column_at), column);
    const std::uint16_t colours =
        p.colours_in_frame ? stack_segment : data_segment();
    put_byte(colours, p.colours_in_frame ? above(p.bright_at) : p.bright_at,
             bright);
    put_byte(colours, p.colours_in_frame ? above(p.plain_at) : p.plain_at,
             plain);
    put_word(stack_segment, selection_at, selected);
  }

  [[nodiscard]] static std::uint16_t above(unsigned distance) {
    return static_cast<std::uint16_t>(list_bp + distance);
  }

  [[nodiscard]] std::uint16_t selection() const {
    return word(stack_segment, selection_at);
  }

  /// Stand on the menu overlay's `offset` and step until its HLT, taking
  /// down what the string routine is handed on the way.
  std::vector<drawn> arrive(std::uint16_t offset, std::uint16_t bp) {
    put_byte(menu_segment, offset, 0xF4);
    box_->processor().reset();
    cpu::registers& r = box_->processor().regs();
    r[cpu::sreg::cs] = menu_segment;
    r.ip = offset;
    r[cpu::sreg::ds] = data_segment();
    r[cpu::sreg::ss] = stack_segment;
    r[cpu::reg16::sp] = 0x0400;
    r[cpu::reg16::bp] = bp;
    std::vector<drawn> out;
    for (unsigned i = 0; i < 200 && !box_->processor().halted(); ++i) {
      box_->step();
      if (cpu::physical_address(r[cpu::sreg::cs], r.ip) ==
          cpu::physical_address(image_load_segment, GetParam().string_entry) +
              1U) {
        out.push_back(argument());
      }
    }
    EXPECT_TRUE(box_->processor().halted());
    return out;
  }

  /// What the call that has just reached the string routine was handed.
  [[nodiscard]] drawn argument() const {
    const std::uint16_t sp = box_->processor().regs()[cpu::reg16::sp];
    const auto at = [&](unsigned index) {
      return word(stack_segment,
                  static_cast<std::uint16_t>(sp + 4U + (2U * index)));
    };
    drawn d{.column = at(5), .row = at(4), .colour = at(3), .text = {}};
    const std::uint16_t offset = at(0);
    const std::uint16_t segment = at(1);
    for (unsigned i = 0; i < byte(segment, offset); ++i) {
      d.text += static_cast<char>(
          byte(segment, static_cast<std::uint16_t>(offset + 1U + i)));
    }
    return d;
  }

  /// The menu-bar routine about to read `key`, called by the list routine:
  /// what the key's place in the ring then holds. A program that keeps the
  /// key itself is given its characters too, and is to read the same key.
  std::uint16_t press(std::uint16_t key, std::uint16_t from = 0) {
    put_word(stack_segment, inner_bp, list_bp);
    put_word(stack_segment, inner_bp + 2,
             from == 0 ? GetParam().list_return : from);
    put_word(stack_segment, inner_bp + 4, menu_segment);
    put_word(0x40, 0x1A, ring_first);
    put_word(0x40, 0x1C, ring_first + 2);
    put_word(0x40, ring_first, key);
    const program_facts& p = GetParam();
    if (p.data_keys_held == 0) {
      at_read_ = arrive(p.read_point, inner_bp);
      return word(0x40, word(0x40, 0x1A));
    }
    put_word(0x40, 0x1A, ring_first + 2);
    const auto character = static_cast<std::uint8_t>(key);
    put_byte(data_segment(), p.data_keys_held, character == 0 ? 2 : 1);
    put_byte(data_segment(), p.data_held_key,
             character == 0 ? static_cast<std::uint8_t>(key >> 8U) : character);
    put_byte(data_segment(), static_cast<std::uint16_t>(p.data_held_key + 1),
             character == 0 ? 0 : 0xFF);
    at_read_ = arrive(p.read_point, inner_bp);
    const std::uint16_t read = word(0x40, ring_first);
    const auto low = static_cast<std::uint8_t>(read);
    EXPECT_EQ(byte(data_segment(), p.data_keys_held), low == 0 ? 2 : 1);
    EXPECT_EQ(byte(data_segment(), p.data_held_key),
              low == 0 ? static_cast<std::uint8_t>(read >> 8U) : low);
    return read;
  }

  std::vector<drawn> draw_every_row() {
    put_word(stack_segment, inner_bp + 6, list_bp);
    return arrive(GetParam().rows_drawn, inner_bp);
  }

  std::vector<drawn> draw_unlit(std::uint16_t row) {
    put_word(stack_segment, inner_bp + 6, list_bp);
    put_word(stack_segment, inner_bp + 8, row);
    return arrive(GetParam().row_unlit, inner_bp);
  }

  [[nodiscard]] seam_status status() const {
    return box_->seams().status(seam_id);
  }

  std::unique_ptr<machine> box_;
  std::vector<drawn> at_read_;
};

[[nodiscard]] drawn letter(char c, unsigned row, std::uint8_t colour) {
  return {.column = column,
          .row = static_cast<std::uint16_t>(first_row + row),
          .colour = colour,
          .text = std::string(1, c)};
}

INSTANTIATE_TEST_SUITE_P(, SeamMenuLetters, ::testing::ValuesIn(programs),
                         [](const auto& p) {
                           return std::string(p.param.name);
                         });

// --- The key -----------------------------------------------------------------

TEST_P(SeamMenuLetters, ALetterTakesItsRowInEitherCase) {
  arm();
  for (const std::uint16_t key : {ring_t, std::uint16_t{0x1454}}) {
    lay_menu({"Quarry", "Rope", "Tar Pit", "Upland"}, 1);
    EXPECT_EQ(press(key), ring_enter);
    EXPECT_EQ(selection(), 1U) << "the lit row is still to be drawn unlit";
    EXPECT_TRUE(arrive(GetParam().key_next, list_bp).empty());
    EXPECT_EQ(selection(), 2U);
  }
  EXPECT_EQ(status().declined, 0U);
}

TEST_P(SeamMenuLetters, TheRowIsTakenOnce) {
  arm();
  EXPECT_EQ(press(ring_t), ring_enter);
  arrive(GetParam().key_next, list_bp);
  lay_menu({"Quarry", "Rope", "Tar Pit", "Upland"}, 0);
  EXPECT_EQ(press(ring_down), ring_down);
  arrive(GetParam().key_next, list_bp);
  EXPECT_EQ(selection(), 0U) << "Down's step is the program's";
}

TEST_P(SeamMenuLetters, ALetterNoRowBeginsWithIsThePrograms) {
  arm();
  EXPECT_EQ(press(ring_s), ring_s) << "SELECT's letter";
  EXPECT_EQ(press(ring_alt_q), ring_alt_q);
  EXPECT_EQ(press(ring_enter), ring_enter);
  arrive(GetParam().key_next, list_bp);
  EXPECT_EQ(selection(), 1U);
}

TEST_P(SeamMenuLetters, OfTwoRowsThatBeginAlikeTheFirstHasTheLetter) {
  lay_menu({"Quarry", "Rope", "Quay"}, 1);
  arm();
  EXPECT_EQ(draw_every_row(), (std::vector<drawn>{letter('Q', 0, bright),
                                                  letter('R', 1, bright)}));
  EXPECT_EQ(press(ring_big_q), ring_enter);
  arrive(GetParam().key_next, list_bp);
  EXPECT_EQ(selection(), 0U);
}

TEST_P(SeamMenuLetters, EveryOtherListAndBarKeepsItsLetters) {
  arm();
  // Another bar in the same module.
  EXPECT_EQ(press(ring_q, 0x0777), ring_q);
  // The list routine, called by another module, and from elsewhere in the
  // party menu's: Initialize's list, the character lists.
  put_word(stack_segment, list_bp + 4, other_segment);
  EXPECT_EQ(press(ring_q), ring_q);
  EXPECT_TRUE(draw_every_row().empty());
  put_word(stack_segment, list_bp + 4, loop_segment);
  put_word(stack_segment, list_bp + 2, 0x0777);
  EXPECT_EQ(press(ring_q), ring_q);
  EXPECT_TRUE(draw_every_row().empty());
  EXPECT_EQ(status().declined, 0U);
}

TEST_P(SeamMenuLetters, APendingPushbackIsReadBeforeTheRing) {
  if (GetParam().data_pushback == 0) {
    GTEST_SKIP() << "the program pushes nothing back";
  }
  arm();
  put_byte(data_segment(), GetParam().data_pushback, 0x48);
  EXPECT_EQ(press(ring_q), ring_q);
}

TEST_P(SeamMenuLetters, OffItDoesNothing) {
  EXPECT_EQ(press(ring_q), ring_q);
  EXPECT_TRUE(draw_every_row().empty());
  EXPECT_TRUE(draw_unlit(1).empty());
}

// --- The marks ---------------------------------------------------------------

TEST_P(SeamMenuLetters, EveryRowsLetterIsDrawnInTheBarsBrightColour) {
  arm();
  EXPECT_EQ(
      draw_every_row(),
      (std::vector<drawn>{letter('Q', 0, bright), letter('R', 1, bright),
                          letter('T', 2, bright), letter('U', 3, bright)}));
  EXPECT_EQ(draw_unlit(2), std::vector<drawn>{letter('T', 2, bright)});
  EXPECT_EQ(status().declined, 0U);
}

TEST_P(SeamMenuLetters, ElevenRowsAreTheMostTheMenuShowsAndAllAreMarked) {
  std::vector<std::string> rows;
  for (char c = 'A'; c < 'A' + 11; ++c) {
    rows.push_back(std::string(1, c) + " row");
  }
  lay_menu(rows, 0);
  arm();
  EXPECT_EQ(draw_every_row().size(), 11U);
  EXPECT_EQ(status().declined, 0U);
}

TEST_P(SeamMenuLetters, ALongerListMarksTheRowsOnTheScreen) {
  std::vector<std::string> rows;
  for (char c = 'A'; c < 'A' + 13; ++c) {
    rows.push_back(std::string(1, c) + " row");
  }
  lay_menu(rows, 12);
  put_word(data_segment(), GetParam().data_top, 2);
  arm();
  const std::vector<drawn> marks = draw_every_row();
  ASSERT_EQ(marks.size(), 11U);
  EXPECT_EQ(marks.front(), letter('C', 0, bright));
  EXPECT_EQ(marks.back(), letter('M', 10, bright));
}

TEST_P(SeamMenuLetters, AListThatIsNotTheMenusShapeIsLeftAlone) {
  // A node that is its own next.
  put_word(list_segment, node_size + 0x2A, node_size);
  arm();
  EXPECT_EQ(press(ring_q), ring_q);
  EXPECT_TRUE(draw_every_row().empty());
  EXPECT_GT(status().declined, 0U);
}

// --- Switched on and off with the menu up --------------------------------------

TEST_P(SeamMenuLetters, SwitchedOnWithTheMenuUpNoRowIsMarkedAlone) {
  arm();
  EXPECT_TRUE(draw_unlit(1).empty());
  EXPECT_EQ(press(ring_q), ring_enter) << "the letter works at once";
}

TEST_P(SeamMenuLetters, SwitchedOffTheNextKeyFindsTheLettersPlain) {
  arm();
  ASSERT_EQ(draw_every_row().size(), 4U);
  ASSERT_EQ(box_->seams().disable(seam_id), seam_reason::none);
  EXPECT_TRUE(status().stopping) << "stopping: the marks are on the screen";
  EXPECT_TRUE(draw_unlit(2).empty());
  EXPECT_EQ(press(ring_q), ring_q);
  EXPECT_EQ(at_read_,
            (std::vector<drawn>{letter('Q', 0, plain), letter('T', 2, plain),
                                letter('U', 3, plain)}))
      << "all but the lit row's";
  EXPECT_EQ(status().state, seam_state::off);
}

TEST_P(SeamMenuLetters, SwitchedOffTheNextDrawOfTheMenuIsTheEnd) {
  arm();
  ASSERT_EQ(draw_every_row().size(), 4U);
  ASSERT_EQ(box_->seams().disable(seam_id), seam_reason::none);
  EXPECT_TRUE(draw_every_row().empty());
  EXPECT_EQ(status().state, seam_state::off);
}

TEST_P(SeamMenuLetters, SwitchedOffAKeyOutsideTheMenuIsTheEnd) {
  arm();
  ASSERT_EQ(draw_every_row().size(), 4U);
  ASSERT_EQ(box_->seams().disable(seam_id), seam_reason::none);
  // A screen the menu opened comes back to it.
  EXPECT_EQ(press(ring_q, 0x0777), ring_q);
  EXPECT_TRUE(status().stopping);
  put_byte(data_segment(), GetParam().data_mode, 4);
  EXPECT_EQ(press(ring_q, 0x0777), ring_q);
  EXPECT_TRUE(at_read_.empty());
  EXPECT_EQ(status().state, seam_state::off);
}

}  // namespace
}  // namespace amberfolio::machine
