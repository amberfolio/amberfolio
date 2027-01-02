// SPDX-License-Identifier: AGPL-3.0-only
//
// The picture a host shows: the machine's frame, or a picture made from it
// when one of the two seams about the picture is on (seam.h, "A seam about
// the picture").
//
//   * `widescreen` (#719): 424 pixels by 200 in the shape of pixel a 4:3
//     display gives the 320 by 200 frame, a fifth taller than it is wide,
//     which is 16:9; or as much of that as a host asks for (#724).
//   * `smooth-view` (#718): the 3D view fills its panel, turns and steps
//     glide, and it is drawn at the pixels of the window.
//
// **It reads the machine and writes nothing.** It is handed a `const
// machine&`. The framebuffer (platform.h) is what it always was, 320 by
// 200, and so is everything that is about the frame: the screen text, the
// scene, the recordings, `--verify` and a dump. This is a second picture
// beside it, for a person to look at, and a run nobody presents is the
// same run.
//
//
// How a host uses it
// ------------------
//
// It is large, and belongs on the heap, one to a machine. A host calls
// `compose()` once for each frame it may show, between runs, and then shows
// `width()` by `height()` of `pixels()` through `palette()`:
//
//     if (picture->compose()) {
//       blit(picture->pixels(), picture->palette(), picture->width());
//       const fine_part part = picture->fine_in(across, down);
//       if (part.across != 0) {
//         picture->draw_fine(across, down, finer);
//         blit_over(finer, part);
//       }
//     }
//
// `compose()` answers whether there is something new to show. With neither
// seam on it is the machine's own frame, pixel for pixel, so a host needs
// one path and not two. `width()` changes only when `widescreen` is
// switched on or off, or when a host asks for another width.
//
// **How wide is the host's to say** (`set_wide_width()`), because it depends
// on the window. A host that shows the pixels square, each a whole number of
// the display's, may have room for the 320 at a scale the 424 do not fit at,
// and asks for as many as do. It is configuration, as the switch is.
//
// **A part of it may be finer than its pixels.** The 3D view (street_view.h)
// is drawn for the window the host shows the picture in, `across` by `down`
// of that window's own pixels, and laid over the part of it `fine_in()`
// names, pixel for pixel. Under it the picture is what it is with
// `smooth-view` off, so a host that leaves this out shows the program's own
// view. `fine_changes()` says when it has to be drawn again.
//
// **The pixels are not square.** At any width a pixel is
// `pixel_tall`/`pixel_wide` as tall as it is wide where the display is to
// have the shape the program was drawn for; `widescreen` is 16:9 only then,
// and only at its full width.
//
// A pointer over the picture is over some pixel of it, and the machine's
// mouse wants a pixel of the machine's frame: `machine_pixel()` says which.
//
//
// Time
// ----
//
// A glide is paced by virtual time, like everything the machine shows: a
// run at four times the speed glides at four times the speed, and nothing
// here reads a clock. The party is where the program put it from the first
// frame of a glide; only the picture takes a moment to arrive, and keys go
// to the program as they always did.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "amberfolio/machine/clock.h"
#include "amberfolio/machine/mouse.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/street_view.h"
#include "amberfolio/machine/street_walk.h"
#include "amberfolio/machine/wide_field.h"

namespace amberfolio::machine {

class machine;

/// The width of the 16:9 picture, which is the widest there is. The thirteen
/// columns of eight pixels beyond the frame's forty keep everything on the
/// program's own grid.
inline constexpr unsigned wide_picture_width = 424;
inline constexpr unsigned wide_picture_extra = wide_picture_width - frame_width;

/// Whether `widescreen` can make a picture this wide: the frame's own forty
/// columns of eight pixels, and any number of the thirteen.
[[nodiscard]] constexpr bool is_picture_width(unsigned width) noexcept {
  return width >= frame_width && width <= wide_picture_width && width % 8U == 0;
}

/// The program's border, as the frame shows it (#719). Every screen of a
/// program's that has one is laid out on a grid of cells of eight pixels,
/// and the border is a few pictures of one cell each, used over and over:
/// those along the top edge run along, and those that come more than once
/// down the two sides run down. So where it runs is found by comparing
/// cells with one another, whatever they are pictures of.
struct picture_border {
  /// Cells each way.
  static constexpr unsigned columns = frame_width / 8U;
  static constexpr unsigned rows = frame_height / 8U;

  /// Whether there is one, all the way round.
  bool present{false};
  /// The row of cells its bottom runs along.
  std::uint8_t foot{};
  /// The column of cells a length down from the top edge divides the box
  /// at, and the row it ends at; 0 when none does.
  std::uint8_t divider{};
  std::uint8_t divider_foot{};
  /// The row that closes a picture as wide as the box at the top of it; 0
  /// when there is none.
  std::uint8_t shelf{};

  friend bool operator==(const picture_border&,
                         const picture_border&) = default;
};

/// The border in a frame, colour numbers, `frame_width` to a row.
[[nodiscard]] picture_border find_border(
    std::span<const std::uint8_t> frame) noexcept;

/// Lay `frame` out over the whole of `out`, `frame_height` rows of a width
/// that `is_picture_width()`: the box grows to the right, its content stays at
/// the left, and a panel at its right edge stays at the right edge. A picture
/// as wide as the box is in the middle of it, and so is a frame with no
/// border, with `surround` at their sides. Nothing is written when `out` is
/// any other size.
void widen_frame(std::span<const std::uint8_t> frame,
                 const picture_border& border, std::uint8_t surround,
                 std::span<std::uint8_t> out) noexcept;

/// The shape of a pixel on the display the program was drawn for.
inline constexpr unsigned pixel_tall = 6;
inline constexpr unsigned pixel_wide = 5;

/// A part of a window, in the window's own pixels. Nothing when `across` is
/// 0.
struct fine_part {
  unsigned left{};
  unsigned top{};
  unsigned across{};
  unsigned down{};

  friend bool operator==(const fine_part&, const fine_part&) = default;
};

class presentation {
 public:
  explicit presentation(const machine& box) noexcept : box_(&box) {}
  presentation(const presentation&) = delete;
  presentation& operator=(const presentation&) = delete;

  /// Bring the picture up to the machine's latest frame. True when it is
  /// not the picture it was: a new frame, or a seam switched since. Called
  /// once a frame; a frame that was never composed is one a glide skipped.
  bool compose();

  /// 320, or while `widescreen` is on the width it was given: 424 unless a
  /// host asked for less.
  [[nodiscard]] unsigned width() const noexcept { return shown_.across; }
  [[nodiscard]] static constexpr unsigned height() noexcept {
    return frame_height;
  }

  /// Whether `widescreen` was on at the last `compose()`, which `width()` does
  /// not say for a picture that was asked to be 320 wide: a host that shows
  /// the wide picture's pixels taller than they are wide does so at any width.
  [[nodiscard]] bool widescreen() const noexcept { return shown_.widescreen; }

  /// Make the picture this wide while `widescreen` is on, from the next
  /// `compose()` on: at `frame_width` it is the picture with the seam off.
  /// False, and the width what it was, unless `is_picture_width()`.
  ///
  /// For a host to call whenever its window changes, in the middle of a glide
  /// too. Nothing of the machine's depends on it, and a reset leaves it.
  [[nodiscard]] bool set_wide_width(unsigned width) noexcept;

  /// `width() * height()` palette indices, row-major.
  [[nodiscard]] std::span<const std::uint8_t> pixels() const noexcept;

  /// All 256 entries: the frame's own, and one this picture needs of its
  /// own, in a place the frame does not use (a black that is black in a
  /// fight, where the program's black is grey).
  [[nodiscard]] std::span<const rgb> palette() const noexcept;

  /// Where the 3D view goes in a window of `across` by `down` pixels with
  /// the whole picture in it, each of them showing the picture's pixel under
  /// its middle. Nothing while there is no street to show.
  [[nodiscard]] fine_part fine_in(unsigned across,
                                  unsigned down) const noexcept;
  /// Draw it: the part's pixels, row-major, `across * down` of the part.
  void draw_fine(unsigned across, unsigned down,
                 std::span<fine_pixel> out) noexcept;
  /// A number that is another one whenever what `draw_fine()` draws is.
  [[nodiscard]] std::uint64_t fine_changes() const noexcept {
    return fine_changes_;
  }

  /// The pixel of the machine's frame that is shown at, or is nearest to,
  /// this pixel of the picture.
  struct place {
    unsigned x{};
    unsigned y{};
  };
  ///
  /// A host asks this of its own pointer, so it is also where the program's
  /// cursor is shown: at this pixel of the picture, and not at the nearest
  /// one that is a pixel of the frame's.
  [[nodiscard]] place machine_pixel(unsigned x, unsigned y) const noexcept;
  /// Where the picture shows this pixel of the machine's frame, or would if
  /// nothing were drawn there instead.
  [[nodiscard]] place picture_pixel(unsigned x, unsigned y) const noexcept;

 private:
  /// What the two seams say now, and the host of the second.
  struct switches {
    bool smooth{false};
    bool widescreen{false};
    unsigned across{frame_width};
    friend bool operator==(const switches&, const switches&) = default;
  };
  [[nodiscard]] switches read_switches() const noexcept;
  /// How much wider the picture is than the frame, half of it at each side of
  /// what stands in the middle.
  [[nodiscard]] unsigned extra() const noexcept {
    return shown_.across - frame_width;
  }
  [[nodiscard]] bool wide() const noexcept { return extra() != 0; }
  [[nodiscard]] bool plain() const noexcept {
    return !shown_.smooth && !wide();
  }
  /// The 3D view's panel: the program's own, and as much wider as the picture
  /// is.
  [[nodiscard]] unsigned street_width() const noexcept {
    return street_view_narrow + extra();
  }
  /// The frame's cells, as the picture lays a row of them out.
  struct row_of_cells {
    /// The row is a picture's, in the middle from the side of the box on.
    bool pictured{false};
    /// The left panel is a window on a place, and in the middle of its own.
    bool windowed{false};
    /// The frame's pixel the picture is wider before.
    unsigned cut{};
  };
  [[nodiscard]] row_of_cells row_at(unsigned y) const noexcept;
  /// The program's cursor, in the picture.
  struct cursor {
    bool shown{false};
    int left{};
    int top{};
    mouse::masks shape{};
    friend bool operator==(const cursor&, const cursor&) = default;
  };
  /// The cursor there is now, and it drawn in the picture.
  [[nodiscard]] cursor find_cursor() const noexcept;
  void draw_cursor() noexcept;
  /// Find the border to lay this frame out by. False while the program is
  /// half way through drawing another screen.
  bool settle_border(std::span<const std::uint8_t> frame) noexcept;
  void read_palette(std::span<const std::uint8_t> frame) noexcept;

  /// What the left panel of the adventuring screen shows.
  enum class panel : std::uint8_t {
    /// What the program put there, in its own frame.
    picture,
    /// The same, and a street behind it.
    picture_in_street,
    street,
    /// A street with the window's figure standing in it.
    figure,
  };
  /// Look at the program's window, and take the party along. `seconds` have
  /// passed since the last look.
  panel follow_street(std::span<const std::uint8_t> frame,
                      double seconds) noexcept;
  void forget_street() noexcept;
  void fill_field_panel(std::span<const std::uint8_t> frame,
                        unsigned window) noexcept;

  const machine* box_;
  unsigned wide_width_{wide_picture_width};
  switches shown_{};
  std::uint64_t generation_{};
  ticks completed_at_{};
  bool composed_{false};

  /// The frame without the cursor, which is drawn last: what is under it is
  /// what is compared, widened and looked at.
  std::array<std::uint8_t, frame_pixels> frame_{};
  cursor cursor_{};
  /// The last place a host asked about: across the picture, and across the
  /// frame.
  struct hand {
    unsigned shown{};
    unsigned told{frame_width};
  };
  mutable hand hand_{};

  picture_border border_{};
  /// The frame before this one, and for how many frames a border that is
  /// not the one in use has been there.
  std::array<std::uint8_t, frame_pixels> before_{};
  unsigned unsettled_{};

  field_painter field_;
  static constexpr std::size_t side_pixels =
      std::size_t{field_side_width} * fight_window;
  std::array<std::uint8_t, side_pixels> left_{};
  std::array<std::uint8_t, side_pixels> right_{};

  street_painter painter_;
  street_walk walk_;
  street_window window_;
  /// The street the picture is made of, and room to read the next one.
  street street_{};
  street read_{};
  bool street_known_{false};
  /// The program's window, and the view its numbers describe.
  std::array<std::uint8_t, street_window_pixels> in_window_{};
  std::array<std::uint8_t, street_window_pixels> described_{};
  panel showing_{panel::picture};
  std::uint64_t fine_changes_{0};

  std::array<std::uint8_t, std::size_t{wide_picture_width} * frame_height>
      pixels_{};
  std::array<rgb, palette_entries> palette_{};
  /// The one that is always black.
  std::uint8_t black_{};
};

}  // namespace amberfolio::machine
