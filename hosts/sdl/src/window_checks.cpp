// SPDX-License-Identifier: AGPL-3.0-only

#include "window_checks.h"

#include <SDL3/SDL.h>

#include <array>
#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <vector>

#include "amberfolio/machine/machine.h"
#include "audio_device.h"
#include "picture_geometry.h"

namespace amberfolio::sdl {

void push_key_event(SDL_Window* window, SDL_Scancode code, bool down) {
  SDL_Event event{};
  event.key.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
  event.key.timestamp = SDL_GetTicksNS();
  event.key.windowID = window != nullptr ? SDL_GetWindowID(window) : 0;
  event.key.scancode = code;
  event.key.key = SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, false);
  event.key.mod = SDL_KMOD_NONE;
  event.key.down = down;
  event.key.repeat = false;
  SDL_PushEvent(&event);
}

namespace {

/// `sampled_pixel()` of each of `target`, so that the walk over a window of
/// three million pixels works each answer out once.
[[nodiscard]] std::vector<sampled> sampled_along(unsigned target,
                                                 unsigned source) {
  std::vector<sampled> out;
  out.reserve(target);
  for (unsigned at = 0; at < target; ++at) {
    out.push_back(sampled_pixel(at, target, source));
  }
  return out;
}

}  // namespace

void verify_target(SDL_Renderer* renderer, std::span<const std::uint32_t> src,
                   unsigned src_width, const picture_box& box,
                   const fine_source& fine, verify_report& report) {
  SDL_Surface* shot = SDL_RenderReadPixels(renderer, nullptr);
  if (shot == nullptr) {
    ++report.unreadable;
    return;
  }

  SDL_Surface* rgb = SDL_ConvertSurface(shot, SDL_PIXELFORMAT_XRGB8888);
  SDL_DestroySurface(shot);
  if (rgb == nullptr) {
    ++report.unreadable;
    return;
  }

  // A box with fewer pixels than the picture leaves some out, and this
  // function has no derivation for which, so it says so rather than
  // guessing.
  const auto width = static_cast<unsigned>(box.width);
  const auto height = static_cast<unsigned>(box.height);
  const auto target_width = static_cast<unsigned>(rgb->w);
  const auto target_height = static_cast<unsigned>(rgb->h);
  const auto left = static_cast<unsigned>(box.left);
  const auto top = static_cast<unsigned>(box.top);
  const auto src_height =
      static_cast<unsigned>(src_width == 0 ? 0 : src.size() / src_width);
  if (src_height == 0 || width < src_width || height < src_height ||
      left + width > target_width || top + height > target_height) {
    ++report.odd_size;
    SDL_DestroySurface(rgb);
    return;
  }

  const bool lock = SDL_MUSTLOCK(rgb);
  if (lock && !SDL_LockSurface(rgb)) {
    ++report.unreadable;
    SDL_DestroySurface(rgb);
    return;
  }

  const auto* base = static_cast<const std::uint8_t*>(rgb->pixels);
  const auto pitch = static_cast<std::size_t>(rgb->pitch);
  const std::vector<sampled> across = sampled_along(width, src_width);
  const std::vector<sampled> down = sampled_along(height, src_height);
  std::uint64_t wrong = 0;
  for (unsigned at_y = 0; at_y < target_height; ++at_y) {
    const auto* row =
        reinterpret_cast<const std::uint32_t*>(base + (at_y * pitch));
    // Unsigned, so that what is before the box is past its end.
    const unsigned y = at_y - top;
    for (unsigned at_x = 0; at_x < target_width; ++at_x) {
      if (y >= height || at_x - left >= width) {
        wrong += (row[at_x] & 0x00FFFFFFU) != 0 ? 1 : 0;
      }
    }
    if (y >= height) {
      continue;
    }
    const std::size_t upper = down[y].first * src_width;
    const std::size_t lower = down[y].second * src_width;
    for (unsigned x = 0; x < width; ++x) {
      // The top eight bits are the X of XRGB8888 and belong to nobody.
      const std::uint32_t got = row[left + x] & 0x00FFFFFFU;
      // Unsigned, so that what is before the part is past its end.
      const unsigned in_x = x - fine.at.left;
      const unsigned in_y = y - fine.at.top;
      if (in_x < fine.at.across && in_y < fine.at.down) {
        const auto bytes = std::bit_cast<std::array<std::uint8_t, 4>>(
            fine.pixels[(std::size_t{in_y} * fine.at.across) + in_x]);
        const std::uint32_t wanted = (std::uint32_t{bytes[0]} << 16) |
                                     (std::uint32_t{bytes[1]} << 8) |
                                     std::uint32_t{bytes[2]};
        wrong += got != wanted ? 1 : 0;
        continue;
      }
      if (got != src[upper + across[x].first] &&
          got != src[upper + across[x].second] &&
          got != src[lower + across[x].first] &&
          got != src[lower + across[x].second]) {
        ++wrong;
      }
    }
  }

  if (lock) {
    SDL_UnlockSurface(rgb);
  }
  SDL_DestroySurface(rgb);

  ++report.checked;
  report.mismatched += wrong;
}

bool report_verify(verify_report& report, const machine::machine& box,
                   const audio_bridge& bridge) {
  report.composed = box.display().generation();
  std::fprintf(stderr,
               "amberfolio: verify - composed %llu, presented %llu,"
               " checked %llu, mismatched pixels %llu\n",
               static_cast<unsigned long long>(report.composed),
               static_cast<unsigned long long>(report.presented),
               static_cast<unsigned long long>(report.checked),
               static_cast<unsigned long long>(report.mismatched));
  std::fprintf(stderr,
               "amberfolio: verify - audio callbacks %llu, audio samples"
               " %llu, sounded %llu, keys posted %llu\n",
               static_cast<unsigned long long>(
                   bridge.callbacks.load(std::memory_order_relaxed)),
               static_cast<unsigned long long>(
                   bridge.samples.load(std::memory_order_relaxed)),
               static_cast<unsigned long long>(
                   bridge.sounded.load(std::memory_order_relaxed)),
               static_cast<unsigned long long>(report.keys));
  if (report.unreadable != 0 || report.odd_size != 0) {
    std::fprintf(stderr,
                 "amberfolio: verify - %llu targets would not read back,"
                 " %llu were smaller than the picture\n",
                 static_cast<unsigned long long>(report.unreadable),
                 static_cast<unsigned long long>(report.odd_size));
  }

  // What makes this a check rather than a printout. A run that
  // presented nothing proves nothing, and neither does one whose every
  // present was unreadable - so both are failures, in the same breath
  // as a picture that came back wrong.
  const char* wrong = nullptr;
  if (report.presented == 0) {
    wrong = "nothing was ever presented";
  } else if (report.checked == 0) {
    wrong = "no presented frame could be read back and compared";
  } else if (report.mismatched != 0) {
    wrong = "the presented picture is not the one that was uploaded";
  }
  if (wrong != nullptr) {
    std::fprintf(stderr, "amberfolio: verify FAILED - %s\n", wrong);
    std::fflush(stdout);
    return false;
  }
  std::fprintf(stderr, "amberfolio: verify OK\n");
  return true;
}

}  // namespace amberfolio::sdl
