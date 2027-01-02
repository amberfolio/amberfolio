// SPDX-License-Identifier: AGPL-3.0-only

#include "desktop_window.h"

#include <SDL3/SDL.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <vector>

#include "amberfolio/host/pointer_feed.h"
#include "amberfolio/machine/presentation.h"
#include "audio_device.h"
#include "options.h"
#include "overlays.h"
#include "picture_geometry.h"
#include "window_checks.h"

namespace amberfolio::sdl {

bool desktop_window::make_texture(unsigned width) {
  if (texture_ != nullptr) {
    SDL_DestroyTexture(texture_);
  }
  texture_ = SDL_CreateTexture(
      renderer_, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING,
      static_cast<int>(width), static_cast<int>(machine::frame_height));
  if (texture_ == nullptr) {
    std::fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
    return false;
  }
  // Always: a pixel of the picture is one colour to its edges, at a scale
  // that is not a whole number too.
  SDL_SetTextureScaleMode(texture_, SDL_SCALEMODE_NEAREST);
  return true;
}

desktop_window::display_room desktop_window::room() const {
  display_room out;
  SDL_Rect usable{};
  if (!SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(window_), &usable)) {
    return out;
  }
  out.at = {.x = usable.x, .y = usable.y};
  out.usable = {.width = usable.w, .height = usable.h};
  // A system that will not say how wide its borders are is taken to have
  // none: the window is then a title bar too tall at worst.
  static_cast<void>(
      SDL_GetWindowBordersSize(window_, &out.borders.top, &out.borders.left,
                               &out.borders.bottom, &out.borders.right));
  return out;
}

void desktop_window::shape_window(unsigned width) {
  window_place was{};
  window_size before{};
  SDL_GetWindowPosition(window_, &was.x, &was.y);
  SDL_GetWindowSize(window_, &before.width, &before.height);

  const display_room display = room();
  const window_size asked = asked_window(width, scale_);
  const window_size now = fitted_window(width, scale_, display.inside());
  given_ = now;
  if (now != asked && !said_fitted_) {
    said_fitted_ = true;
    std::fprintf(stderr,
                 "amberfolio: --scale %u is a window of %dx%d, more than this"
                 " display has room for; it is %dx%d\n",
                 scale_, asked.width, asked.height, now.width, now.height);
  }
  if (now == before) {
    return;
  }
  SDL_SetWindowSize(window_, now.width, now.height);
  window_place at{.x = was.x + ((before.width - now.width) / 2),
                  .y = was.y + ((before.height - now.height) / 2)};
  if (display.usable != window_size{}) {
    at = kept_on_display(at, now, display.borders, display.at, display.usable);
  }
  SDL_SetWindowPosition(window_, at.x, at.y);
  // Some systems answer later, and until then the window has the size
  // somebody else gave it.
  static_cast<void>(SDL_SyncWindow(window_));
}

bool desktop_window::sized_by_hand() const {
  window_size now{};
  return SDL_GetWindowSize(window_, &now.width, &now.height) && now != given_;
}

window_size desktop_window::target() const {
  // Not SDL_GetRenderOutputSize(), which asks the system: a window somebody
  // has just resized is the new size there before SDL has been told, and
  // what is drawn until then still goes to a target of the old one.
  window_size out{};
  SDL_GetCurrentRenderOutputSize(renderer_, &out.width, &out.height);
  return out;
}

void desktop_window::lay_out() {
  pixels_ = target();
  box_ = box_in(picture_width_, widescreen_, pixels_);
}

bool desktop_window::follow(machine::presentation& picture) {
  const window_size now = target();
  static_cast<void>(picture.set_wide_width(
      sized_by_hand() ? width_to_fill(now) : machine::wide_picture_width));
  return now != pixels_;
}

bool desktop_window::open(const options& opts,
                          const machine::presentation& picture,
                          std::vector<scripted_press>& presses,
                          audio_bridge& bridge) {
  scale_ = opts.scale;
  picture_width_ = picture.width();
  widescreen_ = picture.widescreen();
  // A wide window is not shown until it is known to fit, which the display
  // and the window's own borders say and only a window can ask.
  const bool wide = is_wide(picture_width_);
  const window_size asked = asked_window(picture_width_, scale_);
  if (!SDL_CreateWindowAndRenderer(
          "amberfolio", asked.width, asked.height,
          SDL_WINDOW_RESIZABLE | (wide ? SDL_WINDOW_HIDDEN : 0), &window_,
          &renderer_)) {
    std::fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n",
                 SDL_GetError());
    SDL_Quit();
    return false;
  }
  given_ = asked;
  SDL_SetWindowMinimumSize(window_, static_cast<int>(machine::frame_width),
                           static_cast<int>(machine::frame_height));
  if (wide) {
    shape_window(picture_width_);
    SDL_ShowWindow(window_);
  }
  // Now, and not at parse time: what SDL calls a key is a question
  // about SDL's own tables, and asking it before SDL_Init is asking it
  // early.
  for (scripted_press& press : presses) {
    press.code = SDL_GetScancodeFromName(press.key.c_str());
    if (press.code == SDL_SCANCODE_UNKNOWN) {
      std::fprintf(stderr, "amberfolio: SDL has no key called '%s'\n",
                   press.key.c_str());
      SDL_Quit();
      return false;
    }
  }

  if (!make_texture(picture_width_)) {
    SDL_Quit();
    return false;
  }
  lay_out();

  const SDL_AudioSpec spec{.format = SDL_AUDIO_F32,
                           .channels = 1,
                           .freq = static_cast<int>(audio_sample_rate)};
  audio_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec,
                                     feed_audio, &bridge);
  if (audio_ != nullptr) {
    SDL_ResumeAudioStreamDevice(audio_);
  }
  return true;
}

void desktop_window::lay_fine(machine::presentation& picture) {
  const auto across = static_cast<unsigned>(box_.width);
  const auto down = static_cast<unsigned>(box_.height);
  const machine::fine_part part = picture.fine_in(across, down);
  if (part.across == 0) {
    fine_ = {};
    return;
  }
  const bool resized = part.across != fine_.across || part.down != fine_.down;
  if (resized && fine_texture_ != nullptr) {
    SDL_DestroyTexture(fine_texture_);
    fine_texture_ = nullptr;
  }
  const bool missing = fine_texture_ == nullptr;
  if (missing) {
    fine_texture_ = SDL_CreateTexture(
        renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
        static_cast<int>(part.across), static_cast<int>(part.down));
    if (fine_texture_ == nullptr) {
      // The picture under it is the program's own view, and is shown.
      std::fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
      fine_ = {};
      return;
    }
    SDL_SetTextureScaleMode(fine_texture_, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(fine_texture_, SDL_BLENDMODE_NONE);
  }
  if (missing || part != fine_ || picture.fine_changes() != fine_changes_) {
    fine_pixels_.resize(std::size_t{part.across} * part.down);
    picture.draw_fine(across, down, fine_pixels_);
    SDL_UpdateTexture(
        fine_texture_, nullptr, fine_pixels_.data(),
        static_cast<int>(part.across * sizeof(machine::fine_pixel)));
    fine_changes_ = picture.fine_changes();
  }
  fine_ = part;
  const SDL_FRect at{
      .x = static_cast<float>(box_.left) + static_cast<float>(part.left),
      .y = static_cast<float>(box_.top) + static_cast<float>(part.top),
      .w = static_cast<float>(part.across),
      .h = static_cast<float>(part.down)};
  SDL_RenderTexture(renderer_, fine_texture_, nullptr, &at);
}

void desktop_window::present(machine::presentation& picture,
                             overlays& furniture, bool verify,
                             verify_report& report) {
  if (picture.width() != picture_width_) {
    if (!make_texture(picture.width())) {
      return;
    }
    picture_width_ = picture.width();
  }
  if (picture.widescreen() != widescreen_) {
    widescreen_ = picture.widescreen();
    if (!sized_by_hand()) {
      shape_window(picture_width_);
    }
  }
  lay_out();
  const std::span<const std::uint8_t> pixels = picture.pixels();
  const std::span<const machine::rgb> palette = picture.palette();
  argb_.resize(pixels.size());
  for (std::size_t i = 0; i < argb_.size(); ++i) {
    const machine::rgb color = palette[pixels[i]];
    argb_[i] = (static_cast<std::uint32_t>(color.red) << 16) |
               (static_cast<std::uint32_t>(color.green) << 8) |
               static_cast<std::uint32_t>(color.blue);
  }
  SDL_UpdateTexture(texture_, nullptr, argb_.data(),
                    static_cast<int>(picture_width_ * sizeof(std::uint32_t)));
  // Black round the picture, whatever an overlay drew with last.
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, SDL_ALPHA_OPAQUE);
  SDL_RenderClear(renderer_);
  const SDL_FRect at{.x = static_cast<float>(box_.left),
                     .y = static_cast<float>(box_.top),
                     .w = static_cast<float>(box_.width),
                     .h = static_cast<float>(box_.height)};
  SDL_RenderTexture(renderer_, texture_, nullptr, &at);
  lay_fine(picture);
  if (verify) {
    verify_target(renderer_, argb_, picture_width_, box_,
                  {.at = fine_, .pixels = fine_pixels_}, report);
  }
  // After the read-back, and deliberately: `--verify` is a claim
  // about the picture's own pixels, and an overlay in the target
  // would make it a claim about this host's furniture instead.
  furniture.draw(renderer_);
  SDL_RenderPresent(renderer_);
  ++report.presented;
}

void desktop_window::point_at(float x, float y,
                              const machine::presentation& picture,
                              host::pointer_feed& into) const {
  int width = 0;
  int height = 0;
  if (window_ == nullptr || !SDL_GetWindowSize(window_, &width, &height) ||
      width <= 0 || height <= 0) {
    return;
  }
  // From the window's units to its pixels, and into the picture's box.
  const auto along = [](float at, int units, int pixels, int start) {
    return (at * static_cast<float>(pixels) / static_cast<float>(units)) -
           static_cast<float>(start);
  };
  const machine::presentation::place under = picture.machine_pixel(
      host::pixel_under(along(x, width, pixels_.width, box_.left),
                        static_cast<float>(box_.width), picture.width()),
      host::pixel_under(along(y, height, pixels_.height, box_.top),
                        static_cast<float>(box_.height), picture.height()));
  into.at(under.x, under.y);
}

void desktop_window::show_system_pointer(bool show) {
  if (show == pointer_shown_) {
    return;
  }
  pointer_shown_ = show;
  if (show) {
    SDL_ShowCursor();
  } else {
    SDL_HideCursor();
  }
}

void desktop_window::close() {
  if (audio_ != nullptr) {
    SDL_DestroyAudioStream(audio_);
  }
  if (texture_ != nullptr) {
    SDL_DestroyTexture(texture_);
  }
  if (fine_texture_ != nullptr) {
    SDL_DestroyTexture(fine_texture_);
  }
  if (renderer_ != nullptr) {
    SDL_DestroyRenderer(renderer_);
  }
  if (window_ != nullptr) {
    SDL_DestroyWindow(window_);
  }
  SDL_Quit();
}

}  // namespace amberfolio::sdl
