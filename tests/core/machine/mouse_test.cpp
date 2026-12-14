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
  hand.compose(frame);
  EXPECT_EQ(frame, a_frame());
}

TEST(Mouse, ADriverStartsHiddenInTheMiddle) {
  mouse hand;
  hand.plug(true);
  EXPECT_FALSE(hand.shown());
  EXPECT_EQ(hand.x(), mouse::virtual_width / 2);
  EXPECT_EQ(hand.y(), mouse::virtual_height / 2);
  EXPECT_EQ(hand.buttons(), 0);

  std::vector<std::uint8_t> frame = a_frame();
  hand.compose(frame);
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
  hand.compose(frame);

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

TEST(Mouse, TheHotSpotIsThePixelThePointerIsOn) {
  mouse hand = a_shown_mouse();
  hand.set_cursor(3, 2, four_kinds());
  hand.point(100, 50);
  std::vector<std::uint8_t> frame = a_frame();
  hand.compose(frame);
  // The shape's top-left is three left and two up of the pointer.
  EXPECT_EQ(pixel(frame, 97, 48), 0);
  EXPECT_EQ(pixel(frame, 96, 48), ground);
  EXPECT_EQ(pixel(frame, 105, 48), 15);
}

TEST(Mouse, ACursorOverTheEdgeIsCutOffThere) {
  mouse hand = a_shown_mouse();
  mouse::masks solid{};
  for (std::size_t row = 0; row < mouse::cursor_size; ++row) {
    solid[mouse::cursor_size + row] = 0xFFFF;
  }
  hand.set_cursor(8, 8, solid);

  hand.point(0, 0);
  std::vector<std::uint8_t> frame = a_frame();
  hand.compose(frame);
  EXPECT_EQ(pixel(frame, 0, 0), 15);
  EXPECT_EQ(pixel(frame, 7, 7), 15);
  EXPECT_EQ(pixel(frame, 8, 8), ground);

  hand.point(319, 199);
  frame = a_frame();
  hand.compose(frame);
  EXPECT_EQ(pixel(frame, 319, 199), 15);
  EXPECT_EQ(pixel(frame, 311, 191), 15);
  EXPECT_EQ(pixel(frame, 310, 190), ground);
}

TEST(Mouse, UntilAProgramGivesAnotherTheCursorIsAnArrow) {
  mouse hand = a_shown_mouse();
  hand.point(100, 50);
  std::vector<std::uint8_t> frame = a_frame();
  hand.compose(frame);
  // Its point is the pointer's pixel, outlined in colour 0 and filled
  // with colour 15, and the picture shows beside it.
  EXPECT_EQ(pixel(frame, 100, 50), 0);
  EXPECT_EQ(pixel(frame, 101, 52), 15);
  EXPECT_EQ(pixel(frame, 102, 50), ground);
  EXPECT_EQ(pixel(frame, 115, 65), ground);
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

  // Hidden, the next frame is the picture again.
  box->pointer().hide();
  screen.on_deadline(renderer::frame_period);
  EXPECT_EQ(box->display().pixels()[std::size_t{52} * frame_width + 101], 0);
}

}  // namespace
}  // namespace amberfolio::machine
