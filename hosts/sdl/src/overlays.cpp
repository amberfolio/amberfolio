// SPDX-License-Identifier: AGPL-3.0-only

#include "overlays.h"

#include <SDL3/SDL.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/screen_keyboard.h"
#include "key_card_view.h"
#include "launch_config.h"
#include "options.h"
#include "screen_keyboard_view.h"
#include "seam_host.h"
#include "seam_panel.h"

namespace amberfolio::sdl {

namespace osk = machine::screen_keyboard;

namespace {

/// The keys the keyboard takes for itself while it is up: four to move
/// the focus and two to commit. A key it took the make of is a key it
/// also takes the break of — swallowing an unmatched break would be an
/// input the player never made, and posting one whose make it ate would
/// leave the machine holding a key nobody is pressing.
struct keyboard_control {
  SDL_Scancode code;
  osk::nav where;
  bool commits;
};
constexpr std::array<keyboard_control, 6> keyboard_controls{{
    {.code = SDL_SCANCODE_LEFT, .where = osk::nav::left, .commits = false},
    {.code = SDL_SCANCODE_RIGHT, .where = osk::nav::right, .commits = false},
    {.code = SDL_SCANCODE_UP, .where = osk::nav::up, .commits = false},
    {.code = SDL_SCANCODE_DOWN, .where = osk::nav::down, .commits = false},
    // The two that commit carry a direction they never use: an
    // aggregate has to fill every field, and `left` is as arbitrary as
    // any of them.
    {.code = SDL_SCANCODE_RETURN, .where = osk::nav::left, .commits = true},
    {.code = SDL_SCANCODE_KP_ENTER, .where = osk::nav::left, .commits = true},
}};
static_assert(keyboard_controls.size() == keyboard_control_count);

[[nodiscard]] std::size_t keyboard_control_of(SDL_Scancode code) {
  for (std::size_t i = 0; i < keyboard_controls.size(); ++i) {
    if (keyboard_controls[i].code == code) {
      return i;
    }
  }
  return keyboard_controls.size();
}

/// The keys the panel takes while it is up and the keyboard is not.
/// `keyboard_control`'s make/break rule applies here for its reason:
/// the break of a key whose make was taken is taken too.
///
/// `step` moves the focus, `toggles` turns the focused seam on or off,
/// and `adjusts` moves its number (#531). Exactly one of the three is
/// set on each; the other two are carried and never used, for the reason
/// the keyboard's two commits carry a direction they never use.
struct panel_control {
  SDL_Scancode code;
  int step;
  bool toggles;
  int adjusts;
};

constexpr std::array<panel_control, 6> panel_controls{{
    {.code = SDL_SCANCODE_UP, .step = -1, .toggles = false, .adjusts = 0},
    {.code = SDL_SCANCODE_DOWN, .step = 1, .toggles = false, .adjusts = 0},
    {.code = SDL_SCANCODE_RETURN, .step = 0, .toggles = true, .adjusts = 0},
    {.code = SDL_SCANCODE_KP_ENTER, .step = 0, .toggles = true, .adjusts = 0},
    {.code = SDL_SCANCODE_LEFT, .step = 0, .toggles = false, .adjusts = -1},
    {.code = SDL_SCANCODE_RIGHT, .step = 0, .toggles = false, .adjusts = 1},
}};
static_assert(panel_controls.size() == panel_control_count);

[[nodiscard]] std::size_t panel_control_of(SDL_Scancode code) {
  for (std::size_t i = 0; i < panel_controls.size(); ++i) {
    if (panel_controls[i].code == code) {
      return i;
    }
  }
  return panel_controls.size();
}

}  // namespace

overlays::overlays(machine::machine& box, const options& opts, bool replaying,
                   host::fast_forward& ahead, key_sink post_key,
                   std::vector<std::string> document_notice)
    : box_(box),
      opts_(opts),
      replaying_(replaying),
      ahead_(ahead),
      post_key_(std::move(post_key)),
      keyboard_layouts_(osk::layouts()),
      panel_shown_(opts.seam_panel),
      document_notice_(std::move(document_notice)) {
  if (!opts_.keyboard.empty()) {
    for (std::size_t i = 0; i < keyboard_layouts_.size(); ++i) {
      if (keyboard_layouts_[i].name == opts_.keyboard) {
        keyboard_index_ = i;
        keyboard_shown_ = true;
      }
    }
  }
  if (keyboard_shown_) {
    keyboard_focus_ = osk::default_focus(keyboard_layouts_[keyboard_index_]);
  }
}

void overlays::keyboard_unlatch() {
  const osk::commit made = osk::release_latched(keyboard_latched_);
  for (std::size_t i = 0; i < made.count; ++i) {
    post_key_(made.events[i].scancode, made.events[i].down
                                           ? machine::key_action::down
                                           : machine::key_action::up);
  }
  keyboard_latched_ = 0;
}

void overlays::keyboard_step() {
  keyboard_unlatch();
  if (!keyboard_shown_) {
    keyboard_index_ = 0;
    keyboard_shown_ = true;
  } else if (keyboard_index_ + 1 < keyboard_layouts_.size()) {
    ++keyboard_index_;
  } else {
    keyboard_shown_ = false;
  }
  keyboard_focus_ = keyboard_shown_
                        ? osk::default_focus(keyboard_layouts_[keyboard_index_])
                        : osk::no_key;
  keyboard_repaint_ = true;
}

void overlays::keyboard_commit(std::size_t at) {
  keyboard_focus_ = at;
  const osk::commit made = osk::commit_key(keyboard_layouts_[keyboard_index_],
                                           at, keyboard_latched_);
  for (std::size_t i = 0; i < made.count; ++i) {
    post_key_(made.events[i].scancode, made.events[i].down
                                           ? machine::key_action::down
                                           : machine::key_action::up);
  }
  keyboard_latched_ = made.latched;
  keyboard_repaint_ = true;
}

std::vector<panel_row> overlays::rows() const {
  std::vector<panel_row> out = sdl::panel_rows(box_.seams());
  out.push_back(sdl::fast_forward_row(ahead_));
  return out;
}

void overlays::panel_toggle(std::size_t at) {
  const std::vector<sdl::panel_row> rows = this->rows();
  if (at >= rows.size() || !rows[at].available) {
    return;
  }
  // By value: `rows` is gone by the end of this call and the id is a
  // view into a string inside it.
  const std::string id = rows[at].id;
  const bool want_on = !rows[at].on;
  panel_repaint_ = true;
  if (id == sdl::fast_forward_row_id) {
    ahead_.set_on(want_on);
    remember_fast_forward(opts_, ahead_);
    return;
  }
  if (replaying_) {
    // The panel is a view during a replay and nothing more, for the
    // reason a keystroke at the window is refused: a recording's seams
    // are its own initial condition (docs/replay.md).
    std::fprintf(stderr, "amberfolio: a replay's seams are the recording's\n");
    return;
  }
  const machine::seam_error why =
      want_on ? box_.seams().enable(id) : box_.seams().disable(id);
  if (why != machine::seam_error::none) {
    std::fprintf(stderr, "amberfolio: seam %s %s refused (%s)\n", id.c_str(),
                 want_on ? "on" : "off", seam_refusal(why));
    return;
  }
  // Nothing is said about a toggle that took: the engine's own edge log
  // already prints `seam automap on` and `seam automap armed`
  // (`drain_edges()`), and a second sentence from this host would be
  // the same transition twice. What follows says the other half — that
  // the choice was written down.
  remember_panel_seams(opts_, box_.seams());
}

void overlays::panel_adjust(std::size_t at, int direction) {
  const std::vector<sdl::panel_row> rows = this->rows();
  if (at >= rows.size()) {
    return;
  }
  // By value, for `panel_toggle()`'s reason.
  const std::string id = rows[at].id;
  if (id == sdl::fast_forward_row_id) {
    const unsigned was = ahead_.factor();
    ahead_.set_factor(direction < 0 ? was - 1 : was + 1);
    panel_repaint_ = true;
    if (ahead_.factor() != was) {
      remember_fast_forward(opts_, ahead_);
    }
    return;
  }
  const machine::seam_definition* seam = box_.seams().find(id);
  if (seam == nullptr || !seam->setting.present()) {
    return;
  }
  panel_repaint_ = true;
  if (replaying_) {
    // A recording's seams are its own initial condition, their numbers
    // with them (docs/replay.md).
    std::fprintf(stderr, "amberfolio: a replay's seams are the recording's\n");
    return;
  }
  const std::uint16_t now = box_.seams().setting(id);
  const std::uint16_t next =
      sdl::stepped_setting(seam->setting, now, direction);
  if (next == now) {
    return;
  }
  if (const machine::seam_error why = box_.seams().set_setting(id, next);
      why != machine::seam_error::none) {
    std::fprintf(stderr, "amberfolio: setting %s=%u refused (%s)\n", id.c_str(),
                 static_cast<unsigned>(next), seam_refusal(why));
    return;
  }
  // Said, because the engine logs no edge for a number the way it does
  // for a toggle; and then, like a toggle, written down.
  std::fprintf(stderr, "amberfolio: setting %s=%u\n", id.c_str(),
               static_cast<unsigned>(next));
  remember_panel_setting(opts_, id, next);
}

void overlays::panel_move(int step) {
  // The rows the panel lists, which for a recognized program are that
  // program's seams and not every seam the engine carries, and never none:
  // fast-forward's is always there.
  const std::size_t rows = this->rows().size();
  panel_repaint_ = true;
  if (card_shown_) {
    const std::size_t pages = sdl::card_pages(box_.seams()).size();
    if (pages != 0) {
      card_page_ = (card_page_ + (step < 0 ? pages - 1 : 1)) % pages;
    }
    return;
  }
  if (panel_focus_ >= rows) {
    panel_focus_ = step < 0 ? rows - 1 : 0;
    return;
  }
  if (step < 0) {
    panel_focus_ = panel_focus_ == 0 ? rows - 1 : panel_focus_ - 1;
  } else {
    panel_focus_ = panel_focus_ + 1 == rows ? 0 : panel_focus_ + 1;
  }
}

void overlays::focus_lost() {
  // Including whatever the on-screen keyboard had latched: the
  // breaks have just gone out with the rest, so the mask has to
  // stop claiming they are down (#377).
  keyboard_latched_ = 0;
  keyboard_taken_.fill(false);
  keyboard_repaint_ = true;
  panel_taken_.fill(false);
}

void overlays::document_presented(std::vector<std::string> notice) {
  document_notice_ = std::move(notice);
  panel_shown_ = true;
  card_shown_ = false;
  panel_repaint_ = true;
}

void overlays::panel_step() {
  const bool cards = panel_shown_ && !card_shown_;
  panel_shown_ = !panel_shown_ || !card_shown_;
  card_shown_ = cards;
  panel_repaint_ = true;
}

bool overlays::mouse_button_down(const SDL_Event& event,
                                 SDL_Renderer* renderer) {
  // The middle button steps the on-screen keyboard on (#377), the
  // right one opens and closes the toggle panel (#383), and the
  // left one presses whatever is under the pointer. A machine with
  // no mouse has none of the three taken from it. One with a mouse
  // (#683) has two buttons, and they are the game's: the right is
  // taken only from a program known to have no use for it, the panel
  // being the Menu key's otherwise (`take_key`), and the left only when
  // it lands on something of an overlay's.
  const bool machine_has_mouse = box_.pointer().present();
  bool taken = true;
  if (event.button.button == SDL_BUTTON_MIDDLE) {
    if (!replaying_) {
      keyboard_step();
    }
  } else if (event.button.button == SDL_BUTTON_RIGHT) {
    const machine::edition* const known = box_.seams().known_edition();
    if (machine_has_mouse && (known == nullptr || known->right_button)) {
      return false;
    }
    panel_step();
  } else if (event.button.button == SDL_BUTTON_LEFT) {
    taken = !machine_has_mouse;
    int window_width = 0;
    int window_height = 0;
    const bool sized =
        SDL_GetRenderOutputSize(renderer, &window_width, &window_height);
    // **The panel is asked first.** The two overlays can be over
    // the same pixel, and a click belongs to the one in front;
    // a click that landed on no row of the panel falls through
    // to the keyboard rather than being swallowed.
    bool taken_by_panel = false;
    if (sized && panel_shown_ && card_shown_) {
      panel_move(1);  // a click on the card turns its page
      taken_by_panel = true;
    } else if (sized && panel_shown_) {
      const std::vector<sdl::panel_row> rows = this->rows();
      const sdl::panel_box fitted =
          sdl::fit_panel(sdl::panel_lines(rows, panel_focus_, document_notice_),
                         window_width, window_height);
      const std::size_t at =
          sdl::row_under(fitted, rows.size(), event.button.x, event.button.y);
      if (at != sdl::panel_no_row) {
        panel_focus_ = at;
        // A click on the number's cell moves the number (#531); anywhere
        // else on the row is the toggle it always was.
        const int direction =
            rows[at].setting.empty()
                ? 0
                : sdl::setting_direction_under(fitted, event.button.x);
        if (direction != 0) {
          panel_adjust(at, direction);
        } else {
          panel_toggle(at);
        }
        taken_by_panel = true;
      }
    }
    if (sized && !taken_by_panel && keyboard_shown_ && !replaying_) {
      const osk::layout& shown = keyboard_layouts_[keyboard_index_];
      const std::size_t at =
          sdl::key_under(sdl::fit_keyboard(shown, window_width, window_height),
                         shown, event.button.x, event.button.y);
      if (at != osk::no_key) {
        keyboard_commit(at);
        taken = true;
      }
    }
    taken = taken || taken_by_panel;
  }
  return taken;
}

bool overlays::take_key(const SDL_Event& event) {
  const bool down = event.type == SDL_EVENT_KEY_DOWN;
  // The Menu key steps the panel as the right mouse button does (#683):
  // the way to it on a machine whose mouse has that button. An 83-key
  // board has no such key, so the machine loses nothing
  // (`keymap_test.cpp`).
  if (event.key.scancode == SDL_SCANCODE_APPLICATION) {
    if (down && !event.key.repeat) {
      panel_step();
    }
    return true;
  }
  // While the on-screen keyboard is up it owns the four arrows
  // and Return: they move its focus and commit the key under it,
  // which is how a controller mapped to those keys reaches it too
  // (#372). A person with a keyboard in front of them steps the
  // overlay off and gets them back; a person without one never had
  // them.
  //
  // The break of a key it took the make of is taken too, and the
  // break of one it did not is not: stepping the overlay on
  // between the two would otherwise leave the machine holding a
  // key nobody is pressing.
  //
  // A *repeat* is not a make, and follows whoever took the make:
  // the overlay stepping on or off under a held key must not
  // send the repeats to a different owner than the first make
  // went to, or the machine is left holding a key whose break
  // was swallowed (#426).
  const bool follows_make = !down || event.key.repeat;
  const std::size_t control = keyboard_control_of(event.key.scancode);
  const bool owned =
      control < keyboard_controls.size() &&
      (follows_make ? keyboard_taken_[control] : keyboard_shown_);
  // And the panel takes up, down, left, right and Return while it is
  // up and the keyboard is not (#383, #531) — asked first, because the same
  // break has to reach whichever overlay took its make.
  const std::size_t picked = panel_control_of(event.key.scancode);
  const bool panel_owned = picked < panel_controls.size() &&
                           (follows_make ? panel_taken_[picked]
                                         : (panel_shown_ && !keyboard_shown_));
  if (panel_owned && down) {
    panel_taken_[picked] = true;
    if (const int direction = panel_controls[picked].adjusts; direction != 0) {
      // The one control whose repeats act: holding right walks the
      // number up, which is what a player holding it expects. On the
      // key card it turns the page instead, once a press.
      if (card_shown_) {
        if (!event.key.repeat) {
          panel_move(direction);
        }
      } else {
        panel_adjust(panel_focus_, direction);
      }
    } else if (!event.key.repeat) {
      if (panel_controls[picked].toggles) {
        if (!card_shown_) {
          panel_toggle(panel_focus_);
        }
      } else {
        panel_move(panel_controls[picked].step);
      }
    }
    return true;
  }
  if (panel_owned) {
    panel_taken_[picked] = false;
    return true;
  }
  if (owned && down) {
    keyboard_taken_[control] = true;
    if (!event.key.repeat && !replaying_) {
      if (keyboard_controls[control].commits) {
        if (keyboard_focus_ != osk::no_key) {
          keyboard_commit(keyboard_focus_);
        }
      } else {
        keyboard_focus_ =
            osk::move(keyboard_layouts_[keyboard_index_], keyboard_focus_,
                      keyboard_controls[control].where);
        keyboard_repaint_ = true;
      }
    }
    return true;
  }
  if (owned) {
    keyboard_taken_[control] = false;
    return true;
  }
  return false;
}

void overlays::draw(SDL_Renderer* renderer) {
  marked_ = ahead_.running();
  if (marked_) {
    mark_paint_.draw(renderer, std::to_string(ahead_.factor()) + "x");
  }
  if (keyboard_shown_) {
    keyboard_paint_.draw(renderer, keyboard_layouts_[keyboard_index_],
                         keyboard_focus_, keyboard_latched_);
  }
  // The panel over the keyboard, because the keyboard is what a
  // person uses to drive the panel and the panel is what they came
  // to read. Its rows are built here, from the engine, at every
  // paint: `fired` is only a live number if nothing caches it.
  if (panel_shown_) {
    panel_paint_.draw(
        renderer,
        card_shown_ ? sdl::card_lines(sdl::card_pages(box_.seams()), card_page_,
                                      sdl::card_legend(box_.seams()))
                    : sdl::panel_lines(rows(), panel_focus_, document_notice_),
        card_shown_ ? sdl::panel_no_row : panel_focus_);
  }
  keyboard_repaint_ = false;
  panel_repaint_ = false;
}

}  // namespace amberfolio::sdl
