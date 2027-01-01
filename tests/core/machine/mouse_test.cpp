// SPDX-License-Identifier: AGPL-3.0-only
//
// mouse.h (#683): the pointer a host moves, what the driver keeps, and
// the cursor on the frame.
//
// The driver's functions, as a program calls them, are
// `service_floor_test.cpp`'s. What is here is the class beneath them and
// the two things a machine promises about it: a machine with no mouse is
// the machine it always was, to the byte of its state, and a cursor is
// on the frame and never in the planes.

#include "amberfolio/machine/mouse.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/renderer.h"
#include "amberfolio/machine/state.h"
#include "gtest/gtest.h"

namespace amberfolio::machine {
namespace {

/// A frame of one colour, to draw a cursor over.
constexpr std::uint8_t ground = 5;

[[nodiscard]] std::vector<std::uint8_t> a_frame() {
  return std::vector<std::uint8_t>(frame_pixels, ground);
}

[[nodiscard]] std::uint8_t pixel(const std::vector<std::uint8_t>& frame,
                                 unsigned x, unsigned y) {
  return frame[std::size_t{y} * frame_width + x];
}

/// A frame whose every pixel says where it is, so a pixel kept from
/// under a cursor can be told from its neighbours.
[[nodiscard]] std::uint8_t pattern(unsigned x, unsigned y) {
  return static_cast<std::uint8_t>((x + (y * 3u)) & 0x0Fu);
}

[[nodiscard]] std::vector<std::uint8_t> a_patterned_frame() {
  std::vector<std::uint8_t> frame(frame_pixels);
  for (unsigned y = 0; y < frame_height; ++y) {
    for (unsigned x = 0; x < frame_width; ++x) {
      frame[std::size_t{y} * frame_width + x] = pattern(x, y);
    }
  }
  return frame;
}

/// A cursor that is colour 15 over all sixteen by sixteen.
[[nodiscard]] mouse::masks a_solid_cursor() {
  mouse::masks solid{};
  for (std::size_t row = 0; row < mouse::cursor_size; ++row) {
    solid[mouse::cursor_size + row] = 0xFFFF;
  }
  return solid;
}

/// A cursor whose top row is the four mask combinations: eight pixels
/// of 0/0, four of 0/1, then 1/1 and 1/0 by turns. Every other row
/// leaves the picture alone.
[[nodiscard]] mouse::masks four_kinds() {
  mouse::masks shape{};
  for (std::size_t row = 0; row < mouse::cursor_size; ++row) {
    shape[row] = 0xFFFF;
  }
  shape[0] = 0x000F;
  shape[mouse::cursor_size] = 0x00FA;
  return shape;
}

[[nodiscard]] std::unique_ptr<machine> a_machine() {
  return std::make_unique<machine>(memory_layout::pc, nullptr);
}

/// A mouse plugged in, reset by its program and shown.
[[nodiscard]] mouse a_shown_mouse() {
  mouse hand;
  hand.plug(true);
  hand.driver_reset();
  hand.show();
  return hand;
}

TEST(Mouse, AMachineHasNoneUnlessAskedFor) {
  const mouse hand;
  EXPECT_FALSE(hand.present());

  const std::unique_ptr<machine> box = a_machine();
  EXPECT_FALSE(box->pointer().present());
  EXPECT_FALSE(box->post_pointer(10, 10));
  EXPECT_FALSE(box->post_button(mouse_button::left, true));
  EXPECT_EQ(box->pointer().buttons(), 0);
}

TEST(Mouse, WithNoneNothingIsDrawn) {
  mouse hand;
  hand.show();
  std::vector<std::uint8_t> frame = a_frame();
  frame_cover under;
  hand.compose(frame, under);
  EXPECT_EQ(frame, a_frame());
  EXPECT_EQ(under.width, 0U);
}

TEST(Mouse, ADriverStartsHiddenInTheMiddle) {
  mouse hand;
  hand.plug(true);
  EXPECT_FALSE(hand.shown());
  EXPECT_EQ(hand.x(), mouse::virtual_width / 2);
  EXPECT_EQ(hand.y(), mouse::virtual_height / 2);
  EXPECT_EQ(hand.buttons(), 0);

  std::vector<std::uint8_t> frame = a_frame();
  frame_cover under;
  hand.compose(frame, under);
  EXPECT_EQ(frame, a_frame());
}

TEST(Mouse, ShowAndHideNest) {
  mouse hand;
  hand.plug(true);
  hand.show();
  EXPECT_TRUE(hand.shown());
  // Shown is as far as showing goes.
  hand.show();
  hand.hide();
  EXPECT_FALSE(hand.shown());
  hand.hide();
  hand.show();
  EXPECT_FALSE(hand.shown());
  hand.show();
  EXPECT_TRUE(hand.shown());
}

TEST(Mouse, AResetHidesAndCentresAndLeavesTheButtons) {
  mouse hand = a_shown_mouse();
  hand.point(3, 4);
  hand.press(mouse_button::right, true);
  hand.driver_reset();
  EXPECT_FALSE(hand.shown());
  EXPECT_EQ(hand.x(), mouse::virtual_width / 2);
  EXPECT_EQ(hand.y(), mouse::virtual_height / 2);
  EXPECT_EQ(hand.buttons(), 2);
}

TEST(Mouse, ThePointerIsOnAScreenTwiceAsWide) {
  mouse hand;
  hand.plug(true);
  hand.point(10, 20);
  EXPECT_EQ(hand.x(), 20);
  EXPECT_EQ(hand.y(), 20);
  hand.point(319, 199);
  EXPECT_EQ(hand.x(), 638);
  EXPECT_EQ(hand.y(), 199);
  // Past the frame is its edge.
  hand.point(5000, 5000);
  EXPECT_EQ(hand.x(), 638);
  EXPECT_EQ(hand.y(), 199);
}

TEST(Mouse, AButtonIsABitAndMovesNothing) {
  mouse hand;
  hand.plug(true);
  hand.point(7, 9);
  hand.press(mouse_button::left, true);
  EXPECT_EQ(hand.buttons(), 1);
  hand.press(mouse_button::right, true);
  EXPECT_EQ(hand.buttons(), 3);
  hand.press(mouse_button::left, false);
  EXPECT_EQ(hand.buttons(), 2);
  EXPECT_EQ(hand.x(), 14);
  EXPECT_EQ(hand.y(), 9);
}

TEST(Mouse, AProgramPutsTheCursorOnAnEvenColumnOfTheScreen) {
  mouse hand;
  hand.plug(true);
  hand.set_position(101, 50);
  EXPECT_EQ(hand.x(), 100);
  EXPECT_EQ(hand.y(), 50);
  hand.set_position(9999, 9999);
  EXPECT_EQ(hand.x(), 638);
  EXPECT_EQ(hand.y(), 199);
  // And the pointer's next move takes it back.
  hand.point(1, 1);
  EXPECT_EQ(hand.x(), 2);
  EXPECT_EQ(hand.y(), 1);
}

TEST(Mouse, APixelIsTheScreenMaskAndedAndTheCursorMaskFlipped) {
  mouse hand = a_shown_mouse();
  hand.set_cursor(0, 0, four_kinds());
  hand.point(100, 50);
  std::vector<std::uint8_t> frame = a_frame();
  frame_cover under;
  hand.compose(frame, under);

  // 0 and 0: colour 0.
  EXPECT_EQ(pixel(frame, 100, 50), 0);
  EXPECT_EQ(pixel(frame, 107, 50), 0);
  // 0 and 1: colour 15.
  EXPECT_EQ(pixel(frame, 108, 50), 15);
  EXPECT_EQ(pixel(frame, 111, 50), 15);
  // 1 and 1, 1 and 0, by turns: the picture inverted, and the picture.
  EXPECT_EQ(pixel(frame, 112, 50), ground ^ 15);
  EXPECT_EQ(pixel(frame, 113, 50), ground);
  EXPECT_EQ(pixel(frame, 114, 50), ground ^ 15);
  EXPECT_EQ(pixel(frame, 115, 50), ground);
  // Sixteen wide and no wider, and the rows below leave the picture.
  EXPECT_EQ(pixel(frame, 99, 50), ground);
  EXPECT_EQ(pixel(frame, 116, 50), ground);
  EXPECT_EQ(pixel(frame, 100, 51), ground);
}

TEST(Mouse, APixelOfAByteKeepsItsUpperBitsUnderTheCursor) {
  // Mode 13h: a colour past fifteen shows through a cursor whole.
  mouse hand;
  hand.plug(true);
  hand.show();
  hand.point(100, 50);
  mouse::masks shape{};
  shape[0] = 0xC000;                   // the picture, the picture
  shape[mouse::cursor_size] = 0x4000;  // left alone, flipped
  hand.set_cursor(0, 0, shape);
  auto frame = a_frame();
  frame[(std::size_t{50} * frame_width) + 100] = 0xD3;
  frame[(std::size_t{50} * frame_width) + 101] = 0xD3;
  frame_cover under;
  hand.compose(frame, under);
  EXPECT_EQ(frame[(std::size_t{50} * frame_width) + 100], 0xD3);
  EXPECT_EQ(frame[(std::size_t{50} * frame_width) + 101], 0xDC);
}

TEST(Mouse, TheHotSpotIsThePixelThePointerIsOn) {
  mouse hand = a_shown_mouse();
  hand.set_cursor(3, 2, four_kinds());
  hand.point(100, 50);
  std::vector<std::uint8_t> frame = a_frame();
  frame_cover under;
  hand.compose(frame, under);
  // The shape's top-left is three left and two up of the pointer.
  EXPECT_EQ(pixel(frame, 97, 48), 0);
  EXPECT_EQ(pixel(frame, 96, 48), ground);
  EXPECT_EQ(pixel(frame, 105, 48), 15);
}

TEST(Mouse, ACursorOverTheEdgeIsCutOffThere) {
  mouse hand = a_shown_mouse();
  hand.set_cursor(8, 8, a_solid_cursor());

  hand.point(0, 0);
  std::vector<std::uint8_t> frame = a_frame();
  frame_cover under;
  hand.compose(frame, under);
  EXPECT_EQ(pixel(frame, 0, 0), 15);
  EXPECT_EQ(pixel(frame, 7, 7), 15);
  EXPECT_EQ(pixel(frame, 8, 8), ground);

  hand.point(319, 199);
  frame = a_frame();
  hand.compose(frame, under);
  EXPECT_EQ(pixel(frame, 319, 199), 15);
  EXPECT_EQ(pixel(frame, 311, 191), 15);
  EXPECT_EQ(pixel(frame, 310, 190), ground);
}

TEST(Mouse, UntilAProgramGivesAnotherTheCursorIsAnArrow) {
  mouse hand = a_shown_mouse();
  hand.point(100, 50);
  std::vector<std::uint8_t> frame = a_frame();
  frame_cover under;
  hand.compose(frame, under);
  // Its point is the pointer's pixel, outlined in colour 0 and filled
  // with colour 15, and the picture shows beside it.
  EXPECT_EQ(pixel(frame, 100, 50), 0);
  EXPECT_EQ(pixel(frame, 101, 52), 15);
  EXPECT_EQ(pixel(frame, 102, 50), ground);
  EXPECT_EQ(pixel(frame, 115, 65), ground);
}

// --- What it covered --------------------------------------------------------
//
// The frame has the cursor and the planes never do, so the picture under
// it is kept beside the frame for a read of what the program drew.

TEST(MouseCover, WhatTheCursorCoveredIsKeptWithWhereItWas) {
  mouse hand = a_shown_mouse();
  hand.set_cursor(3, 2, a_solid_cursor());
  hand.point(100, 50);
  std::vector<std::uint8_t> frame = a_patterned_frame();
  frame_cover under;
  hand.compose(frame, under);

  // The shape's square, from the hot spot left and up of the pointer.
  EXPECT_EQ(under.left, 97U);
  EXPECT_EQ(under.top, 48U);
  EXPECT_EQ(under.width, mouse::cursor_size);
  EXPECT_EQ(under.height, mouse::cursor_size);
  EXPECT_TRUE(under.has(97, 48));
  EXPECT_TRUE(under.has(112, 63));
  EXPECT_FALSE(under.has(96, 48));
  EXPECT_FALSE(under.has(113, 63));
  EXPECT_FALSE(under.has(97, 47));
  EXPECT_FALSE(under.has(97, 64));

  // The frame has the cursor there, and the cover the picture.
  for (unsigned y = 48; y < 64; ++y) {
    for (unsigned x = 97; x < 113; ++x) {
      ASSERT_EQ(pixel(frame, x, y), 15) << x << "," << y;
      ASSERT_EQ(under.at(x, y), pattern(x, y)) << x << "," << y;
    }
  }
}

TEST(MouseCover, ACursorOverTheEdgeCoversOnlyWhatIsOnTheFrame) {
  mouse hand = a_shown_mouse();
  hand.set_cursor(8, 8, a_solid_cursor());

  hand.point(0, 0);
  std::vector<std::uint8_t> frame = a_patterned_frame();
  frame_cover under;
  hand.compose(frame, under);
  EXPECT_EQ(under.left, 0U);
  EXPECT_EQ(under.top, 0U);
  EXPECT_EQ(under.width, 8U);
  EXPECT_EQ(under.height, 8U);
  EXPECT_EQ(under.at(7, 7), pattern(7, 7));
  EXPECT_FALSE(under.has(8, 0));

  hand.point(319, 199);
  frame = a_patterned_frame();
  hand.compose(frame, under);
  EXPECT_EQ(under.left, 311U);
  EXPECT_EQ(under.top, 191U);
  EXPECT_EQ(under.width, 9U);
  EXPECT_EQ(under.height, 9U);
  EXPECT_EQ(under.at(311, 191), pattern(311, 191));
  EXPECT_EQ(under.at(319, 199), pattern(319, 199));
  EXPECT_FALSE(under.has(310, 191));
}

TEST(MouseCover, AHiddenCursorCoversNothingAndSaysSo) {
  mouse hand = a_shown_mouse();
  hand.point(100, 50);
  std::vector<std::uint8_t> frame = a_patterned_frame();
  frame_cover under;
  hand.compose(frame, under);
  ASSERT_EQ(under.width, mouse::cursor_size);

  // The cover is the last frame's, never an older one's.
  hand.hide();
  frame = a_patterned_frame();
  hand.compose(frame, under);
  EXPECT_EQ(under.width, 0U);
  EXPECT_EQ(under.height, 0U);
  EXPECT_FALSE(under.has(100, 50));
  EXPECT_EQ(frame, a_patterned_frame());
}

// --- What a machine promises ---------------------------------------------

/// A sink that keeps one section's bytes.
class one_section final : public state_sink {
 public:
  explicit one_section(state_section which) : wanted_(which) {}
  void begin(state_section which) override { in_ = which == wanted_; }
  void bytes(std::span<const std::uint8_t> data) override {
    if (in_) {
      kept.insert(kept.end(), data.begin(), data.end());
    }
  }
  std::vector<std::uint8_t> kept;

 private:
  state_section wanted_;
  bool in_{false};
};

[[nodiscard]] std::vector<std::uint8_t> input_bytes(const machine& box) {
  one_section sink(state_section::input);
  box.save_state(sink);
  return sink.kept;
}

TEST(MouseClaim, APressIsTheSeamsAndTheProgramSeesNone) {
  mouse hand;
  hand.plug(true);
  hand.set_handler(0x1F, 1, 2);
  hand.claim(true);
  hand.point(140, 196);
  static_cast<void>(hand.take_events());

  hand.press(mouse_button::left, true);
  EXPECT_EQ(hand.buttons(), 0);
  EXPECT_EQ(hand.take_events(), 0);
  EXPECT_EQ(hand.take_press(),
            (mouse_press{.button = mouse_button::left, .x = 140, .y = 196}));
  EXPECT_FALSE(hand.take_press().has_value()) << "taken once";
}

TEST(MouseClaim, AButtonHeldPastTheClaimIsNotAClickOnWhatWasBehindIt) {
  mouse hand;
  hand.plug(true);
  hand.set_handler(0x1F, 1, 2);
  hand.claim(true);
  hand.press(mouse_button::left, true);
  hand.claim(false);
  EXPECT_EQ(hand.buttons(), 0);
  hand.press(mouse_button::left, false);
  EXPECT_EQ(hand.take_events(), 0) << "nor is its release told";

  hand.press(mouse_button::left, true);
  EXPECT_EQ(hand.buttons(), 1) << "the next is the program's";
  EXPECT_EQ(hand.take_events(), mouse::left_down);
}

TEST(MouseClaim, AButtonThatWasDownComesUp) {
  // The click that opened the screen.
  mouse hand;
  hand.plug(true);
  hand.set_handler(0x1F, 1, 2);
  hand.press(mouse_button::left, true);
  static_cast<void>(hand.take_events());

  hand.claim(true);
  EXPECT_EQ(hand.buttons(), 0);
  EXPECT_EQ(hand.take_events(), mouse::left_up);
  EXPECT_FALSE(hand.take_press().has_value()) << "it was not pressed here";
  hand.press(mouse_button::left, false);
  EXPECT_EQ(hand.take_events(), 0);
}

TEST(MouseClaim, APressIsThePixelWhateverRangeTheProgramGave) {
  mouse hand;
  hand.plug(true);
  hand.set_range_x(0, 319);
  hand.claim(true);
  for (const unsigned x : {0U, 1U, 159U, 319U}) {
    hand.point(x, 199);
    hand.press(mouse_button::right, true);
    hand.press(mouse_button::right, false);
    EXPECT_EQ(hand.take_press(),
              (mouse_press{.button = mouse_button::right, .x = x, .y = 199}));
  }
}

TEST(MouseState, AMachineWithNoMouseWritesNotAByteOfOne) {
  const std::unique_ptr<machine> box = a_machine();
  // The key queue's count and its dropped counter, and nothing after
  // them: the layout every golden was hashed over.
  EXPECT_EQ(input_bytes(*box).size(), 1u + 8u);
}

TEST(MouseState, AMouseIsInTheInputSection) {
  const std::unique_ptr<machine> plain = a_machine();
  const std::unique_ptr<machine> with = a_machine();
  with->pointer().plug(true);

  const state_hashes a = hash_state(*plain);
  const state_hashes b = hash_state(*with);
  for (std::size_t i = 0; i < state_section_count; ++i) {
    const bool is_input = static_cast<state_section>(i) == state_section::input;
    EXPECT_EQ(a.sections[i] == b.sections[i], !is_input)
        << state_section_name(static_cast<state_section>(i));
  }
}

TEST(MouseState, EverythingAProgramCanReadOrSeeIsState) {
  const std::unique_ptr<machine> box = a_machine();
  box->pointer().plug(true);
  std::vector<std::uint8_t> before = input_bytes(*box);

  const auto changed = [&] {
    std::vector<std::uint8_t> now = input_bytes(*box);
    const bool differs = now != before;
    before = std::move(now);
    return differs;
  };

  EXPECT_TRUE(box->post_pointer(12, 34));
  EXPECT_TRUE(changed());
  EXPECT_TRUE(box->post_button(mouse_button::left, true));
  EXPECT_TRUE(changed());
  box->pointer().show();
  EXPECT_TRUE(changed());
  box->pointer().set_cursor(1, 0, four_kinds());
  EXPECT_TRUE(changed());
  box->pointer().set_cursor(1, 1, four_kinds());
  EXPECT_TRUE(changed());
}

TEST(MouseState, AClaimIsNoStateAndAButtonKeptFromTheProgramIs) {
  const std::unique_ptr<machine> box = a_machine();
  box->pointer().plug(true);
  const std::vector<std::uint8_t> before = input_bytes(*box);
  box->pointer().claim(true);
  EXPECT_EQ(input_bytes(*box), before);
  box->post_button(mouse_button::left, true);
  EXPECT_NE(input_bytes(*box), before);
  box->post_button(mouse_button::left, false);
  box->pointer().claim(false);
  EXPECT_EQ(input_bytes(*box), before);

  box->pointer().claim(true);
  box->post_button(mouse_button::left, true);
  box->reset();
  EXPECT_FALSE(box->pointer().claimed());
  EXPECT_EQ(input_bytes(*box), before);
}

TEST(MouseState, AResetLeavesTheMousePluggedInAndLetsGoOfItsButtons) {
  const std::unique_ptr<machine> box = a_machine();
  box->pointer().plug(true);
  box->post_pointer(12, 34);
  box->post_button(mouse_button::left, true);
  box->pointer().show();

  box->reset();
  EXPECT_TRUE(box->pointer().present());
  EXPECT_FALSE(box->pointer().shown());
  EXPECT_EQ(box->pointer().buttons(), 0);
  EXPECT_EQ(box->pointer().x(), mouse::virtual_width / 2);
}

TEST(MouseOnTheFrame, TheCursorIsOnTheFrameAndNeverInThePlanes) {
  const auto box = std::make_unique<machine>(memory_layout::pc, nullptr);
  const auto video = std::make_unique<ega>(*box);
  renderer screen(*box, *video);
  box->attach(*video);
  box->schedule(screen);
  screen.reset();

  box->pointer().plug(true);
  box->pointer().show();
  box->post_pointer(100, 50);
  screen.on_deadline(0);

  // The arrow's fill, over a picture that is colour 0 everywhere.
  const std::span<const std::uint8_t> pixels = box->display().pixels();
  EXPECT_EQ(pixels[std::size_t{52} * frame_width + 101], 15);
  // And not a bit of it in video memory.
  for (unsigned plane = 0; plane < ega::plane_count; ++plane) {
    for (std::uint32_t at = 0; at < frame_pixels / 8; ++at) {
      ASSERT_EQ(video->plane_byte(plane, static_cast<std::uint16_t>(at)), 0)
          << "plane " << plane << " byte " << at;
    }
  }

  // What it is over is the frame's to say, and the picture under it.
  const frame_cover& under = box->display().covered();
  ASSERT_TRUE(under.has(101, 52));
  EXPECT_EQ(under.at(101, 52), 0);

  // Hidden, the next frame is the picture again, with nothing over it.
  box->pointer().hide();
  screen.on_deadline(renderer::frame_period);
  EXPECT_EQ(box->display().pixels()[std::size_t{52} * frame_width + 101], 0);
  EXPECT_EQ(box->display().covered().width, 0U);
}

TEST(MouseOnTheFrame, WhatIsOverTheFrameIsNoPartOfTheState) {
  // The frame is pinned with the cursor on it; what the cursor covered
  // is the same frame's planes again and adds nothing to a hash.
  const std::unique_ptr<machine> box = a_machine();
  box->pointer().plug(true);
  box->pointer().show();
  const state_hashes before = hash_state(*box);
  box->display().writable_cover() = frame_cover{
      .left = 10, .top = 10, .width = 16, .height = 16, .under = {}};
  EXPECT_TRUE(hash_state(*box) == before);

  // And a reset leaves nothing over its black frame.
  box->reset();
  EXPECT_EQ(box->display().covered().width, 0U);
}

}  // namespace
}  // namespace amberfolio::machine
