// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal reader (seam_journal.cpp, M5-E4 #175), exercised through
// its mechanism and not through any program.
//
// Three halves, which is what #175 asks for. The **citation recognizer**
// reads nothing and is checked against strings this file writes. The
// **reader** is checked by laying a data segment and a font out the way
// the facts say the program lays them out, standing the machine on an
// interception point, handing the seam some text through a stand-in host,
// and looking at the panel and at the planes. The **fidelity pair** is
// the seam on with nothing cited and no key pressed, against the same run
// with it off.
//
// The offsets below are restated rather than read out of the seam, which
// is `seam_cheats_test.cpp`'s rule and the reason for it: a test that took
// its layout from the code it is checking would be agreeing with itself.
// The interception addresses *are* read from the definition, because those
// are the mechanism rather than the layout.
//
// **Every byte of text here is this file's own.** Nothing in it is a
// journal, resembles a journal, or is taken from any document
// (CONTRIBUTING.md, `docs/journal.md`): the entries are sentences written
// to have the shapes the wrapper and the recognizer have to cope with.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/automap.h"
#include "amberfolio/machine/document.h"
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
constexpr std::uint16_t data_current_member = 0x5D92;
constexpr std::uint16_t data_key_pushback = 0x8501;

constexpr std::uint8_t mode_adventure = 4;
constexpr std::uint8_t mode_title = 0;

/// The message box's frame at its entry, from the far return address
/// upwards: the string's offset, then its segment, then the flag that
/// says this message is a new one.
constexpr std::uint16_t box_frame_string_offset = 4;
constexpr std::uint16_t box_frame_string_segment = 6;
constexpr std::uint16_t box_frame_clear = 8;

/// The program's own routines this seam **calls** — the two every Gold
/// Box screen is made of, the box-region clear, and the two give-backs —
/// as flat offsets in the image, and how many bytes of arguments each
/// cleans off its own stack.
///
/// The last two are reached as paragraph plus offset rather than flat,
/// because they read their own literals as `CS:<constant>`; what is
/// written here is where that lands, which is what a stand-in has to be
/// put at.
constexpr std::uint16_t image_draw_frame = 0x41F8;
constexpr std::uint16_t image_draw_string = 0x76B6;
constexpr std::uint16_t image_clear_region = 0x4047;
constexpr std::uint16_t image_screen_redraw = 0x3379;  // 0xBA0 + 0x27D9
constexpr std::uint16_t image_roster_draw = 0x1307;    // 0xBA0 + 0x767
constexpr std::uint16_t draw_frame_cleans = 0x10;
constexpr std::uint16_t draw_string_cleans = 0x0A;
constexpr std::uint16_t clear_region_cleans = 0x08;
constexpr std::uint16_t screen_redraw_cleans = 0;
constexpr std::uint16_t roster_draw_cleans = 0x04;

/// The two colours the reader's own bar is painted in (#330): the game's
/// own green for the words and its own bright for the letter each is
/// picked by, which is what every command bar in this game wears. The
/// string stand-in below tells the bar's line from a row of the log by
/// the first of them.
constexpr std::uint8_t bar_word_colour = 0x0A;
constexpr std::uint8_t bar_key_colour = 0x0F;

/// Where the stand-ins keep what they were handed: words in the data
/// segment, above everything the fact table names.
constexpr std::uint16_t frame_calls = 0x7000;
constexpr std::uint16_t string_calls = 0x7002;
constexpr std::uint16_t clear_calls = 0x7004;
constexpr std::uint16_t redraw_calls = 0x7006;
constexpr std::uint16_t roster_calls = 0x7008;
constexpr std::uint16_t frame_title_offset_seen = 0x700A;
constexpr std::uint16_t frame_title_segment_seen = 0x700C;
constexpr std::uint16_t frame_colour_seen = 0x700E;
constexpr std::uint16_t frame_bottom_seen = 0x7010;
constexpr std::uint16_t frame_right_seen = 0x7012;
constexpr std::uint16_t frame_top_seen = 0x7014;
constexpr std::uint16_t frame_left_seen = 0x7016;
constexpr std::uint16_t clears_before_frame_seen = 0x7018;
constexpr std::uint16_t clear_bottom_seen = 0x701A;
constexpr std::uint16_t clear_right_seen = 0x701C;
constexpr std::uint16_t clear_top_seen = 0x701E;
constexpr std::uint16_t clear_left_seen = 0x7020;
constexpr std::uint16_t first_row_seen = 0x7022;
constexpr std::uint16_t first_column_seen = 0x7024;
constexpr std::uint16_t first_colour_seen = 0x7026;
constexpr std::uint16_t first_string_offset_seen = 0x7028;
constexpr std::uint16_t first_string_segment_seen = 0x702A;
constexpr std::uint16_t last_row_seen = 0x702C;
constexpr std::uint16_t last_column_seen = 0x702E;
constexpr std::uint16_t last_colour_seen = 0x7030;
constexpr std::uint16_t last_string_offset_seen = 0x7032;
constexpr std::uint16_t last_string_segment_seen = 0x7034;
/// And the reader's own bar, which is no longer the last string of a
/// screen: since #330 it is four calls, the whole row in the green and
/// then the three initials over it in the bright, so `last_*` is the `E`
/// of `EXIT` and the line itself is the call before them. The stand-in
/// picks it out by the one pair no other call on these screens has -
/// column zero **and** the bar's green - because the rows are drawn at
/// column one and the three initials in the bright.
constexpr std::uint16_t bar_row_seen = 0x7036;
constexpr std::uint16_t bar_column_seen = 0x7038;
constexpr std::uint16_t bar_colour_seen = 0x703A;
constexpr std::uint16_t bar_string_offset_seen = 0x703C;
constexpr std::uint16_t bar_string_segment_seen = 0x703E;

/// **Every line of a screen, by the row it was put on** (#346). A page is
/// twenty rows the program draws, painted over several arrivals, and
/// `first_*`/`last_*` can only ever be two of them - which was enough
/// while the wrap was checked in the seam's own panel and is not now that
/// there is only the screen. Sixty-four bytes a row, indexed by the row
/// the drawer was handed, so a test asks "what is on row six" rather than
/// counting calls.
///
/// **The bytes and not the pointer.** A seam places the string it is
/// about to draw in scratch memory the engine hands out per batch
/// (`seam.h`), and a page is painted over several batches - so the far
/// pointer row three was drawn from is row seven's string by the time a
/// test reads it. Copied here, by the stand-in, at the one moment the
/// bytes are certainly the row's own.
constexpr std::uint16_t screen_row_count = 25;

/// **Every call on the bar's own row, in order** (#471): its colour and its
/// column, four bytes a call. The highlight is a call over the bar's line
/// and the key letter another over that, so what a pass drew on the row is
/// a sequence, and the two ends `last_*` keeps cannot say it.
constexpr std::uint16_t bar_trace_count = 0x7780;
constexpr std::uint16_t bar_trace_seen = 0x7800;
constexpr std::uint16_t row_text_stride = 64;
constexpr std::uint16_t row_text_seen = 0x7100;

/// Where the test puts the things the data segment points at.
constexpr std::uint16_t member_segment = 0x9000;
constexpr std::uint16_t string_segment = 0xA00;

/// The keys, as INT 16h hands them over.
constexpr std::uint16_t key_escape = 0x011B;
constexpr std::uint16_t key_backspace = 0x0E08;
constexpr std::uint16_t key_return = 0x1C0D;
constexpr std::uint16_t key_tab = 0x0F09;
constexpr std::uint16_t key_one = 0x0231;
constexpr std::uint16_t key_two = 0x0332;
constexpr std::uint16_t key_step_down = 0x5032;
/// The three words on the reader's own bar, by their first letters
/// (#317): scan code in the high byte, character in the low one, the way
/// the BIOS hands them over.
constexpr std::uint16_t key_next = 0x314E;
constexpr std::uint16_t key_next_lower = 0x316E;
constexpr std::uint16_t key_prev = 0x1950;
constexpr std::uint16_t key_prev_lower = 0x1970;
constexpr std::uint16_t key_exit = 0x1245;
/// What the seam answers the program's blocking read with when it has
/// taken the key that read was going to be handed: `-`, which is on none
/// of the program's bars.
constexpr std::uint16_t key_ignored = 0x0C2D;
/// The keystroke a give-back posts so the menu-bar routine returns.
constexpr std::uint16_t key_space = 0x3920;

/// A five-byte program that does nothing but let steps happen:
/// `MOV AX,1111h ; NOP ; HLT`. The seam's points are reached because the
/// test puts CS:IP on them, not because this program goes there.
constexpr std::array<std::uint8_t, 5> idle_program{0xB8, 0x11, 0x11, 0x90,
                                                   0xF4};

/// A host that answers `journal_open` out of one entry it was handed.
///
/// Deliberately not `host::host_services` — that object lives above the
/// core/host boundary and this suite is core's. What is under test here is
/// the seam and the buffer it reads, so the stand-in is the smallest thing
/// that fills the buffer, and the real object's own answers are asserted
/// where it lives (`hosts/common/tests/host_services_test.cpp`).
class one_entry_host final : public seam_host_services {
 public:
  /// One of the entry's pictures, as a host holds it: the shape it was
  /// reduced to and its packed levels (#328).
  struct held_picture {
    std::uint16_t width{};
    std::uint16_t height{};
    std::vector<std::uint8_t> levels;
  };

  void serve(machine& box, seam_host_service which,
             std::uint32_t argument) override {
    if (which == seam_host_service::journal_art) {
      serve_art(box, argument);
      return;
    }
    if (which != seam_host_service::journal_open) {
      return;
    }
    ++calls;
    asked = argument;
    if (empty) {
      box.journal().refuse(journal_delivery::no_journal);
      return;
    }
    if (argument != journal_open_argument(holds)) {
      box.journal().refuse(journal_delivery::no_entry);
      return;
    }
    box.journal().deliver(text);
  }

  /// The pictures half, in the shape `host::host_services` answers it:
  /// **every answer carries the count**, refusals included, because the
  /// count is what the reader pages by.
  void serve_art(machine& box, std::uint32_t argument) {
    ++art_calls;
    art_asked = argument;
    const journal_citation what = journal_art_citation(argument);
    if (empty || !what || what != holds) {
      box.journal().refuse_art(0);
      return;
    }
    const auto of = static_cast<std::uint8_t>(art.size());
    const std::uint8_t nth = journal_art_which(argument);
    if (nth >= of || withholds) {
      box.journal().refuse_art(of);
      return;
    }
    box.journal().deliver_art(art[nth].width, art[nth].height, art[nth].levels,
                              of);
  }

  /// What this host holds: one item, or nothing at all.
  ///
  /// A *citation* since #218 and not a number, because the argument that
  /// arrives is a packed pair — so a host that answered on the number
  /// alone would hand a tale the entry with the same number, which is
  /// exactly the mistake the pair exists to make impossible.
  bool empty{false};
  journal_citation holds{.kind = journal_kind::entry, .number = 12};
  std::string text;

  /// And the entry's pictures, in printed order. Empty for an entry that
  /// is prose, which is most of them.
  std::vector<held_picture> art;
  /// A host that knows how many pictures the entry has and cannot hand
  /// one over — a store with a record missing.
  bool withholds{false};

  unsigned calls{0};
  std::uint32_t asked{0};
  unsigned art_calls{0};
  std::uint32_t art_asked{0};
};

/// A picture packed the way a store keeps one: two bits a pixel, four
/// pixels a byte, the leftmost in the most significant pair, each row
/// padded to a whole byte.
///
/// Written out here rather than taken from the code under test, which is
/// this file's rule: a test that read its packing out of the reader would
/// be agreeing with itself about the one thing a store and a reader have
/// to agree on independently.
[[nodiscard]] std::vector<std::uint8_t> pack_picture(
    unsigned width, unsigned height, std::span<const std::uint8_t> levels) {
  const std::size_t stride = (width + 3U) / 4U;
  std::vector<std::uint8_t> out(stride * height, 0);
  for (unsigned y = 0; y < height; ++y) {
    for (unsigned x = 0; x < width; ++x) {
      const auto level =
          static_cast<std::uint8_t>(levels[(y * width) + x] & 0x03U);
      const unsigned shift = (3U - (x % 4U)) * 2U;
      out[(y * stride) + (x / 4U)] = static_cast<std::uint8_t>(
          out[(y * stride) + (x / 4U)] | (level << shift));
    }
  }
  return out;
}

/// One picture, every pixel the same level.
[[nodiscard]] one_entry_host::held_picture flat_picture(unsigned width,
                                                        unsigned height,
                                                        std::uint8_t level) {
  const std::vector<std::uint8_t> levels(
      static_cast<std::size_t>(width) * height, level);
  return {.width = static_cast<std::uint16_t>(width),
          .height = static_cast<std::uint16_t>(height),
          .levels = pack_picture(width, height, levels)};
}

struct rig {
  rig() : box(std::make_unique<machine>(memory_layout::pc, &log)) {
    sha256_digest baseline;
    EXPECT_TRUE(parse_digest(known_editions().front().fingerprint, baseline));
    box->seams().loaded(baseline, image_load_segment);
  }

  [[nodiscard]] machine& pc() const noexcept { return *box; }
  [[nodiscard]] journal_state& reader() const noexcept {
    return box->journal();
  }

  /// The program's data segment, where the seam insists on finding it.
  [[nodiscard]] static std::uint16_t dgroup() noexcept {
    return static_cast<std::uint16_t>(image_load_segment +
                                      (dgroup_offset / 16));
  }

  void enable() const {
    ASSERT_EQ(box->seams().enable("journal"), seam_reason::none);
  }

  /// The physical address one of the seam's points is armed at, by index
  /// into the definition — read from the definition, because that is the
  /// mechanism under test.
  [[nodiscard]] std::uint32_t point(std::size_t which) const {
    const seam_definition* found = box->seams().find("journal");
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
  /// Where a test pretends the overlay manager has put the adventuring
  /// module. Any segment clear of the image and the stack will do; the
  /// engine only cares that the word the module's facts name holds it.
  static constexpr std::uint16_t adventure_segment = 0x6000;

  /// Write what the program's overlay manager writes: the segment the
  /// adventuring module begins at right now. Zero is "not loaded", and is
  /// what a machine that has never been there reads.
  void manager_says_adventure_at(std::uint16_t segment) const {
    const seam_definition* journal = box->seams().find("journal");
    ASSERT_NE(journal, nullptr);
    for (const seam_point& point : journal->points) {
      if (point.module.has_load_segment()) {
        put_word(image_load_segment,
                 static_cast<std::uint16_t>(point.module.load_segment_at),
                 segment);
        return;
      }
    }
    FAIL() << "no point of this seam names an overlaid module";
  }

  /// Stand on a point inside the adventuring module, with the registers
  /// the loop has there: the data segment, its own frame, and — where the
  /// menu-bar routine returns — the letter it answered with in AL.
  void stand_in_adventure(std::uint16_t offset, std::uint8_t al = 0) const {
    manager_says_adventure_at(adventure_segment);
    box->memory().ram()[cpu::physical_address(adventure_segment, offset)] =
        0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = adventure_segment;
    r.ip = offset;
    r[cpu::sreg::ds] = dgroup();
    r[cpu::sreg::ss] = dgroup();
    r[cpu::reg16::sp] = 0x0700;
    r[cpu::reg16::bp] = 0x0600;
    r.set(cpu::reg8::al, al);
  }

  /// The bar as the program keeps it: a Pascal string at `offset`.
  void put_bar(std::uint16_t offset, std::string_view text) const {
    put_byte(dgroup(), offset, static_cast<std::uint8_t>(text.size()));
    for (std::size_t i = 0; i < text.size(); ++i) {
      put_byte(dgroup(), static_cast<std::uint16_t>(offset + 1 + i),
               static_cast<std::uint8_t>(text[i]));
    }
  }

  [[nodiscard]] std::string bar_at(std::uint16_t offset) const {
    const std::uint8_t length = byte_at(dgroup(), offset);
    std::string out;
    for (unsigned i = 1; i <= length; ++i) {
      out.push_back(static_cast<char>(
          byte_at(dgroup(), static_cast<std::uint16_t>(offset + i))));
    }
    return out;
  }

  /// One whole pass of the adventuring menu loop: the bar goes out, the
  /// routine answers with `letter`, and the bar comes back.
  /// The bar going out and **staying** out: the loop has called the
  /// menu-bar routine and the routine is now sitting in its key loop,
  /// which is where every key the player types at the adventuring screen
  /// is typed.
  ///
  /// `one_bar_pass()` steps `before` and then `after`, so a poll after
  /// one of those happens at the single instant that routine is *not*
  /// live — which is the one instant a real player never gets. A test
  /// about a full screen has to model the loop re-entering it (#305).
  void bar_goes_out(std::uint16_t before) const {
    stand_in_adventure(before);
    box->step();
  }

  void one_bar_pass(std::uint16_t before, std::uint16_t after,
                    std::uint8_t letter, std::uint8_t out_flag = 0) const {
    stand_in_adventure(before);
    box->step();
    stand_in_adventure(after, letter);
    put_byte(dgroup(), static_cast<std::uint16_t>(0x0600 - 0x04), out_flag);
    box->step();
  }

  void stand_on(std::uint32_t address, std::uint16_t sp = 0x0400) const {
    box->memory().ram()[address] = 0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = static_cast<std::uint16_t>(
        address - cpu::physical_address(image_load_segment, 0));
    r[cpu::sreg::ds] = dgroup();
    r[cpu::sreg::ss] = dgroup();
    r[cpu::reg16::sp] = sp;
  }

  /// A screen with a party roster on it — the only kind this reader draws
  /// over — with a font installed and nothing pushed back.
  void adventuring() const {
    const std::uint16_t ds = dgroup();
    put_byte(ds, data_game_mode, mode_adventure);
    put_byte(ds, data_key_pushback, 0);
    put_word(ds, data_current_member, 0x0000);
    put_word(ds, static_cast<std::uint16_t>(data_current_member + 2),
             member_segment);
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

  /// Step the keyboard-poll point `times` times.
  void poll(unsigned times = 1) const {
    for (unsigned i = 0; i < times; ++i) {
      stand_on(point(0));
      box->step();
    }
  }

  /// The program prints `what` into its message box: stand on the box's
  /// point with the far pointer and the flag where its caller's frame
  /// would have them, and step.
  ///
  /// Driven through the point rather than by calling the recognizer,
  /// because the point *is* the mechanism — the reading of that frame is
  /// what turns a message the program printed into a citation.
  ///
  /// `fresh` is the program's own flag: set, the box homes its cursor and
  /// clears itself, which is a message beginning; clear, this is the same
  /// message continuing. A test that says nothing means a new one, which
  /// is the case that needs no setting up.
  void program_draws(std::string_view what, bool fresh = true,
                     std::uint16_t where = 0x0100) const {
    constexpr std::uint16_t sp = 0x0400;
    stand_on(point(2), sp);
    put_word(dgroup(), static_cast<std::uint16_t>(sp + box_frame_string_offset),
             where);
    put_word(dgroup(),
             static_cast<std::uint16_t>(sp + box_frame_string_segment),
             string_segment);
    put_word(dgroup(), static_cast<std::uint16_t>(sp + box_frame_clear),
             fresh ? 1U : 0U);
    put_byte(string_segment, where, static_cast<std::uint8_t>(what.size()));
    for (std::size_t i = 0; i < what.size(); ++i) {
      put_byte(string_segment, static_cast<std::uint16_t>(where + 1 + i),
               static_cast<std::uint8_t>(what[i]));
    }
    box->step();
  }

  /// The same message, continuing: what the script does when it prints a
  /// sentence and then the number it cites.
  void program_draws_more(std::string_view what,
                          std::uint16_t where = 0x0100) const {
    program_draws(what, false, where);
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

  /// The program's drawing routines, as the least a routine can be and
  /// still be one: each counts that it was entered, keeps the words it
  /// was handed where this test can read them, and cleans its own
  /// arguments off the stack.
  ///
  /// **What is being checked is the batch and not the drawing**, which is
  /// `seam_encamp_test.cpp`'s rule and the reason for it: what the screen
  /// looks like is not a thing a test can check, and one that pretended
  /// to would be checking itself. What a test can check is that the calls
  /// were queued, in what order, with what arguments.
  void drawing_routines() const {
    frame_routine();
    string_routine();
    clear_routine();
    counting_routine(image_screen_redraw, redraw_calls, screen_redraw_cleans);
    counting_routine(image_roster_draw, roster_calls, roster_draw_cleans);
    for (const std::uint16_t at : {frame_calls,
                                   string_calls,
                                   clear_calls,
                                   redraw_calls,
                                   roster_calls,
                                   frame_title_offset_seen,
                                   frame_title_segment_seen,
                                   frame_colour_seen,
                                   frame_bottom_seen,
                                   frame_right_seen,
                                   frame_top_seen,
                                   frame_left_seen,
                                   clears_before_frame_seen,
                                   clear_bottom_seen,
                                   clear_right_seen,
                                   clear_top_seen,
                                   clear_left_seen,
                                   first_row_seen,
                                   first_column_seen,
                                   first_colour_seen,
                                   first_string_offset_seen,
                                   first_string_segment_seen,
                                   last_row_seen,
                                   last_column_seen,
                                   last_colour_seen,
                                   last_string_offset_seen,
                                   last_string_segment_seen,
                                   bar_row_seen,
                                   bar_column_seen,
                                   bar_colour_seen,
                                   bar_string_offset_seen,
                                   bar_string_segment_seen}) {
      put_word(dgroup(), at, 0);
    }
    forget_the_rows();
  }

  /// Empty the by-row table, so the next screen is read on its own.
  void forget_the_rows() const {
    for (std::uint16_t row = 0; row < screen_row_count; ++row) {
      put_byte(dgroup(), row_text_at(row), 0);
    }
  }

  /// What the program was handed for row `row`, as the characters of it.
  /// Empty when nothing was drawn there since the last `forget_the_rows()`.
  [[nodiscard]] std::string row_drawn(unsigned row) const {
    return pascal_at(dgroup(), row_text_at(static_cast<std::uint16_t>(row)));
  }

  [[nodiscard]] static std::uint16_t row_text_at(std::uint16_t row) {
    return static_cast<std::uint16_t>(row_text_seen + (row * row_text_stride));
  }

  /// Emit `bytes` at `put`, in the image, and move `put` past them.
  void emit_at(std::uint16_t& put,
               std::initializer_list<std::uint8_t> bytes) const {
    for (const std::uint8_t byte : bytes) {
      put_byte(image_load_segment, put++, byte);
    }
  }
  void emit_word_at(std::uint16_t& put, std::uint16_t value) const {
    emit_at(put, {static_cast<std::uint8_t>(value & 0xFFU),
                  static_cast<std::uint8_t>(value >> 8U)});
  }
  /// `mov ax, [bp+from]` then `mov [to], ax` — six bytes, and the unit
  /// every stand-in below is built out of.
  void emit_keep(std::uint16_t& put, std::uint8_t from,
                 std::uint16_t to) const {
    emit_at(put, {0x8B, 0x46, from, 0xA3});
    emit_word_at(put, to);
  }

  /// A routine that does nothing but count that it was entered:
  ///
  ///     inc word [counter] / retf cleans
  void counting_routine(std::uint16_t at, std::uint16_t counter,
                        std::uint16_t cleans) const {
    std::uint16_t put = at;
    emit_at(put, {0xFF, 0x06});
    emit_word_at(put, counter);
    if (cleans == 0) {
      emit_at(put, {0xCB});
      return;
    }
    emit_at(put, {0xCA});
    emit_word_at(put, cleans);
  }

  /// The frame drawer's stand-in. Its arguments, from the last pushed
  /// upwards: the title's offset and segment, the colour, the style, and
  /// the box — bottom, right, top, left. It also keeps **how many clears
  /// had happened when it was entered**, so the order of the batch is the
  /// machine's to say rather than this test's to assume.
  void frame_routine() const {
    std::uint16_t put = image_draw_frame;
    emit_at(put, {0x55, 0x89, 0xE5});
    emit_keep(put, 0x06, frame_title_offset_seen);
    emit_keep(put, 0x08, frame_title_segment_seen);
    emit_keep(put, 0x0A, frame_colour_seen);
    emit_keep(put, 0x0E, frame_bottom_seen);
    emit_keep(put, 0x10, frame_right_seen);
    emit_keep(put, 0x12, frame_top_seen);
    emit_keep(put, 0x14, frame_left_seen);
    emit_at(put, {0xA1});  // mov ax, [clear_calls]
    emit_word_at(put, clear_calls);
    emit_at(put, {0xA3});  // mov [clears_before_frame_seen], ax
    emit_word_at(put, clears_before_frame_seen);
    emit_at(put, {0xFF, 0x06});
    emit_word_at(put, frame_calls);
    emit_at(put, {0x5D, 0xCA});
    emit_word_at(put, draw_frame_cleans);
  }

  /// The box-region clear's stand-in: the four cells it was handed.
  void clear_routine() const {
    std::uint16_t put = image_clear_region;
    emit_at(put, {0x55, 0x89, 0xE5});
    emit_keep(put, 0x06, clear_bottom_seen);
    emit_keep(put, 0x08, clear_right_seen);
    emit_keep(put, 0x0A, clear_top_seen);
    emit_keep(put, 0x0C, clear_left_seen);
    emit_at(put, {0xFF, 0x06});
    emit_word_at(put, clear_calls);
    emit_at(put, {0x5D, 0xCA});
    emit_word_at(put, clear_region_cleans);
  }

  /// The Pascal string the drawer was handed, copied into the by-row
  /// table (`row_text_seen`).
  ///
  /// Hand-assembled like the rest of these stand-ins, and a copy rather
  /// than a pointer for the reason the table's own comment gives: the
  /// scratch a seam places bytes in is handed out per batch, and a page
  /// is several batches. Everything it touches is pushed, including `ES`
  /// and `DS` - the code after it writes through `DS`, and this borrows
  /// it to read the string's own segment.
  void keep_the_line_by_its_row(std::uint16_t& put) const {
    emit_at(put, {0x1E, 0x56, 0x51, 0x50, 0x06});  // push ds, si, cx, ax, es
    emit_at(put, {0x8B, 0x5E, 0x0C});              // mov bx, [bp+0x0C] (row)
    emit_at(put, {0x83, 0xFB, static_cast<std::uint8_t>(screen_row_count)});
    emit_at(put, {0x73, 0x33});  // jae done: fifty-one bytes of copy
    emit_at(put, {0xB8});        // mov ax, dgroup
    emit_word_at(put, dgroup());
    emit_at(put, {0x8E, 0xC0});  // mov es, ax
    for (int by = 0; by < 6; ++by) {
      emit_at(put, {0xD1, 0xE3});  // shl bx, 1 - six of them is the stride
    }
    emit_at(put, {0x81, 0xC3});  // add bx, row_text_seen
    emit_word_at(put, row_text_seen);
    emit_at(put, {0x8B, 0x76, 0x06});  // mov si, [bp+0x06] (string offset)
    emit_at(put, {0x8B, 0x46, 0x08});  // mov ax, [bp+0x08] (string segment)
    emit_at(put, {0x8E, 0xD8});        // mov ds, ax
    emit_at(put, {0x31, 0xC9});        // xor cx, cx
    emit_at(put, {0x8A, 0x0C});        // mov cl, [si] - the length byte
    emit_at(put, {0x41});              // inc cx - and the byte itself
    emit_at(put, {0x83, 0xF9, static_cast<std::uint8_t>(row_text_stride)});
    emit_at(put, {0x76, 0x03});  // jbe copy
    emit_at(put, {0xB9, static_cast<std::uint8_t>(row_text_stride), 0x00});
    // copy:
    emit_at(put, {0x8A, 0x04});        // mov al, [si]
    emit_at(put, {0x26, 0x88, 0x07});  // mov es:[bx], al
    emit_at(put, {0x46, 0x43});        // inc si, inc bx
    emit_at(put, {0xE2, 0xF7});        // loop copy
    // done:
    emit_at(put, {0x07, 0x58, 0x59, 0x5E, 0x1F});  // pop es, ax, cx, si, ds
  }

  /// The string drawer's stand-in, which keeps the **first** line of a
  /// screen and the **last** — where each went, in what colour, and the
  /// far pointer it arrived as, so a test can read the words back out of
  /// the machine.
  void string_routine() const {
    std::uint16_t put = image_draw_string;
    emit_at(put, {0x55, 0x89, 0xE5});
    keep_the_line_by_its_row(put);
    emit_keep(put, 0x0C, last_row_seen);
    emit_keep(put, 0x0E, last_column_seen);
    emit_keep(put, 0x0A, last_colour_seen);
    emit_keep(put, 0x06, last_string_offset_seen);
    emit_keep(put, 0x08, last_string_segment_seen);
    // The reader's own bar line: column zero and the bar's green, which
    // no other string these screens draw is (#330).
    emit_at(put, {0x83, 0x7E, 0x0E, 0x00});  // cmp word [bp+0x0E], 0
    emit_at(put, {0x75, 0x24});              // jne over both tests
    emit_at(put, {0x83, 0x7E, 0x0A, bar_word_colour});
    emit_at(put, {0x75, 0x1E});  // jne over the five pairs below
    emit_keep(put, 0x0C, bar_row_seen);
    emit_keep(put, 0x0E, bar_column_seen);
    emit_keep(put, 0x0A, bar_colour_seen);
    emit_keep(put, 0x06, bar_string_offset_seen);
    emit_keep(put, 0x08, bar_string_segment_seen);
    emit_at(put, {0x83, 0x3E});  // cmp word [string_calls], 0
    emit_word_at(put, string_calls);
    emit_at(put, {0x00});
    emit_at(put, {0x75, 30});  // jne over the five pairs below
    emit_keep(put, 0x0C, first_row_seen);
    emit_keep(put, 0x0E, first_column_seen);
    emit_keep(put, 0x0A, first_colour_seen);
    emit_keep(put, 0x06, first_string_offset_seen);
    emit_keep(put, 0x08, first_string_segment_seen);
    emit_at(put, {0xFF, 0x06});
    emit_word_at(put, string_calls);
    // The bar row's trace: colour and column, appended in order.
    emit_at(put, {0x83, 0x7E, 0x0C, 0x18});  // cmp word [bp+0x0C], 0x18
    emit_at(put, {0x75, 27});                // jne over the append
    emit_at(put, {0x8B, 0x1E});              // mov bx, [bar_trace_count]
    emit_word_at(put, bar_trace_count);
    emit_at(put, {0xD1, 0xE3, 0xD1, 0xE3});  // shl bx, 1 twice: four a call
    emit_at(put, {0x81, 0xC3});              // add bx, bar_trace_seen
    emit_word_at(put, bar_trace_seen);
    emit_at(put, {0x8B, 0x46, 0x0A, 0x89, 0x07});        // colour
    emit_at(put, {0x8B, 0x46, 0x0E, 0x89, 0x47, 0x02});  // column
    emit_at(put, {0xFF, 0x06});                          // inc the count
    emit_word_at(put, bar_trace_count);
    emit_at(put, {0x5D, 0xCA});
    emit_word_at(put, draw_string_cleans);
  }

  /// Steps until the batch the last arrival queued has run itself out.
  ///
  /// **It stops at the HLT**, which is the point the arrival was made at
  /// and the instruction the machine is put back on when a batch ends —
  /// and which the engine offers the point at again, so a screen painted
  /// over several arrivals is painted out by this one call.
  ///
  /// The budget is generous because the string stand-in copies every line
  /// it is handed (#346), which is up to sixty-four iterations of a loop
  /// per call where it used to be a handful of instructions.
  void run_the_calls(unsigned most = 262144) const {
    for (unsigned nth = 0; nth < most; ++nth) {
      box->step();
      if (box->processor().halted()) {
        return;
      }
    }
    FAIL() << "the batch never came back";
  }

  /// A Pascal string in the machine, as the characters it holds.
  [[nodiscard]] std::string pascal_at(std::uint16_t segment,
                                      std::uint16_t offset) const {
    const std::uint8_t length = byte_at(segment, offset);
    std::string out;
    for (unsigned i = 1; i <= length; ++i) {
      out.push_back(static_cast<char>(
          byte_at(segment, static_cast<std::uint16_t>(offset + i))));
    }
    return out;
  }

  [[nodiscard]] unsigned word_of(std::uint16_t offset) const {
    return word_at(dgroup(), offset);
  }

  /// What the bar's row was drawn with since the last `forget_the_bar()`:
  /// each call's colour and column, in the order they went down.
  struct bar_call {
    unsigned colour;
    unsigned column;
    [[nodiscard]] bool operator==(const bar_call&) const = default;
  };
  [[nodiscard]] std::vector<bar_call> bar_calls() const {
    std::vector<bar_call> calls;
    const unsigned count = word_of(bar_trace_count);
    for (unsigned nth = 0; nth < count && nth < 32; ++nth) {
      calls.push_back(
          {.colour =
               word_of(static_cast<std::uint16_t>(bar_trace_seen + (nth * 4U))),
           .column = word_of(
               static_cast<std::uint16_t>(bar_trace_seen + (nth * 4U) + 2U))});
    }
    return calls;
  }
  void forget_the_bar() const { put_word(dgroup(), bar_trace_count, 0); }

  /// The EGA, attached so there is something for a plane write to reach.
  void attach_video() {
    video = std::make_unique<ega>(*box);
    box->attach(*video);
  }

  /// The host, attached so that `journal_open` reaches an implementation.
  void attach_host() { box->seams().set_host(&host); }

  test::recording_diagnostics log;
  std::unique_ptr<machine> box;
  std::unique_ptr<ega> video;
  one_entry_host host;
};

// ---------------------------------------------------------------------------
// The recognizer, against strings this file writes
// ---------------------------------------------------------------------------

/// A citation, spelled out. Since #218 a citation is a *pair* — which
/// section and which number — so these tests name the section every time
/// rather than leaning on a default, which is the thing the change is
/// about.
constexpr journal_citation Entry(std::uint16_t number) {
  return {.kind = journal_kind::entry, .number = number};
}

constexpr journal_citation Tale(std::uint16_t number) {
  return {.kind = journal_kind::tale, .number = number};
}

constexpr journal_citation Proclamation(std::uint16_t number) {
  return {.kind = journal_kind::proclamation, .number = number};
}

/// No citation at all.
constexpr journal_citation Nothing() { return {}; }

// ---------------------------------------------------------------------------
// The party's own two command bars (M5-E4a, #221)
// ---------------------------------------------------------------------------

/// The two bars and their points, as the seam's facts have them. Restated
/// here rather than shared, so a change to either has to be made twice on
/// purpose (`docs/seams.md` §8.1).
constexpr std::uint16_t bar_area = 0x04B6;
constexpr std::uint16_t bar_view = 0x04DF;
constexpr std::uint16_t area_before = 0x09D0;
constexpr std::uint16_t area_after = 0x09D5;
constexpr std::uint16_t view_before = 0x0C40;
constexpr std::uint16_t view_after = 0x0C45;

/// Stand-ins for the program's own two bars: the same shape and the same
/// lengths, in this file's own words. Nothing of the program's text is
/// here, which is the whole reason the splice appends rather than
/// composes — it does not care what the bar says.
constexpr std::string_view area_words = "Aaaa Bbbb Cccc Dddddd Eeeeee Ffff";
constexpr std::string_view view_words = "Bbbb Cccc Dddddd Eeeeee Ffff";

// ---------------------------------------------------------------------------
// The page, which is a whole screen and nothing else (M5-E4d #305, #346)
// ---------------------------------------------------------------------------
//
// A page of an entry is drawn in one size, and it is opened in one place:
// while the party's own command-bar routine is the thing running, which
// is the one state in which the program's screen composer may be asked to
// put the screen back. There used to be a second size, the roster-sized
// panel a citation opened in; a citation opens nothing now (#346).
//
// The geometry restated rather than read from the seam: the listing's
// frame is columns 1 to 0x26 and rows 1 to 0x16, its title goes on the
// box's first interior row, the body starts on row 3, and the way out
// goes on row 0x18 — the screen's own last, which is where every bar in
// this game is drawn.

constexpr std::uint16_t screen_left = 1;
constexpr std::uint16_t screen_top = 1;
constexpr std::uint16_t screen_right = 0x26;
constexpr std::uint16_t screen_bottom = 0x16;
constexpr std::uint16_t screen_first_row = 3;
constexpr std::uint16_t screen_footer_row = 0x18;
constexpr int screen_columns = 38;
constexpr int screen_rows = 20;

/// The colours a page draws in: the reader's own two, so everything this
/// enhancement draws looks like one thing. The bottom row has none of its
/// own — it is the listing's bar, in `bar_word_colour` and
/// `bar_key_colour` (#330).
constexpr std::uint16_t page_title_colour = 14;
constexpr std::uint16_t page_body_colour = 10;

/// A rig standing on the adventuring screen with the party's own bar
/// live, and the program's drawing routines answering.
void a_screen_with_the_bar_live(rig& r) {
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.drawing_routines();
  r.put_bar(bar_area, area_words);
}

/// A page of `what` on the screen, opened the way a player opens one:
/// `Notes` off the party's own bar, the row the cursor is on, `Return`.
///
/// The whole of the reader's way in since #346, and the reason so many
/// tests below say it: a citation puts a line on the log and nothing on
/// the screen, so the only thing that opens a page is somebody asking.
void an_open_page(rig& r, journal_citation what) {
  r.reader().note_seen(what, 8, 29, 20, 15);
  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.forget_the_rows();
  r.type(key_return);
  r.poll();
  r.run_the_calls();
}

TEST(JournalCitation, TheShapeIsTheSectionsWordAndANumberAfterIt) {
  EXPECT_EQ(journal_citation_in("READ JOURNAL ENTRY 12"), Entry(12));
  EXPECT_EQ(journal_citation_in("YOU RECORD IT AS ENTRY 43."), Entry(43));
  EXPECT_EQ(journal_citation_in("(ENTRY 33)"), Entry(33));
  EXPECT_EQ(journal_citation_in("SEE JOURNAL ENTRY 103 NOW"), Entry(103));
  EXPECT_EQ(journal_citation_in("A JOURNAL ENTRY 4 AND MORE TEXT"), Entry(4));
}

TEST(JournalCitation, TheBooksOwnWordIsNotTheShape) {
  // #232: the word this enhancement is named after is in a citation as
  // often as not ("in your journal you note...") and never names a
  // section. Before the first real citation was seen it was the word.
  EXPECT_EQ(journal_citation_in("JOURNAL 7"), Nothing());
  EXPECT_EQ(journal_citation_in("IN YOUR JOURNAL YOU NOTE ENTRY 7"), Entry(7));
}

TEST(JournalCitation, EachSectionHasItsOwnWord) {
  // #218: three sections, each numbering from its own base, so the word
  // is what says which of them a number belongs to.
  EXPECT_EQ(journal_citation_in("TALE 4"), Tale(4));
  EXPECT_EQ(journal_citation_in("YOU OVERHEAR TAVERN TALE 17"), Tale(17));
  EXPECT_EQ(journal_citation_in("READ PROCLAMATION CCXIV"), Proclamation(214));
}

TEST(JournalCitation, AProclamationIsNumberedTheWayTheBookletNumbersIt) {
  // #232: the first citation anybody drove the reader against was four
  // proclamations at the city hall, every one a Roman numeral.
  EXPECT_EQ(journal_citation_in("PROCLAMATION LIX"), Proclamation(59));
  EXPECT_EQ(journal_citation_in("PROCLAMATION LXIV."), Proclamation(64));
  EXPECT_EQ(journal_citation_in("PROCLAMATION LXXVIII"), Proclamation(78));
  EXPECT_EQ(journal_citation_in("PROCLAMATION CIX"), Proclamation(109));
  EXPECT_EQ(journal_citation_in("PROCLAMATION MMMCMXCIX"), Proclamation(3999));
  // Digits are not how a proclamation is numbered, and a numeral is not
  // how an entry or a tale is.
  EXPECT_EQ(journal_citation_in("PROCLAMATION 214"), Nothing());
  EXPECT_EQ(journal_citation_in("ENTRY XII"), Nothing());
  EXPECT_EQ(journal_citation_in("TALE IV"), Nothing());
}

TEST(JournalNumber, EachSectionIsWrittenTheWayItIsNumbered) {
  // The other direction (#358): the store keeps a proclamation's number
  // as its value, so the reader owes the numeral back. A list that
  // skipped it offered `PROCLAMATION 101` for a thing the game's own
  // sentence, and the player's own booklet, both call CI.
  EXPECT_EQ(journal_number_as_printed(journal_kind::proclamation, 101).view(),
            "CI");
  EXPECT_EQ(journal_number_as_printed(journal_kind::proclamation, 59).view(),
            "LIX");
  EXPECT_EQ(journal_number_as_printed(journal_kind::proclamation, 214).view(),
            "CCXIV");
  EXPECT_EQ(journal_number_as_printed(journal_kind::proclamation, 3999).view(),
            "MMMCMXCIX");
  EXPECT_EQ(journal_number_as_printed(journal_kind::entry, 6).view(), "6");
  EXPECT_EQ(journal_number_as_printed(journal_kind::tale, 23).view(), "23");
  // A number with no canonical numeral is written as a number rather
  // than as something that is not one.
  EXPECT_EQ(journal_number_as_printed(journal_kind::proclamation, 0).view(),
            "0");
  EXPECT_EQ(journal_number_as_printed(journal_kind::proclamation, 4000).view(),
            "4000");
}

TEST(JournalNumber, WhatItWritesIsWhatTheRecognizerReads) {
  // The two halves are one grammar, so the whole of it round-trips: the
  // recognizer takes only canonical numerals, and this writes canonical
  // numerals or it does not write one at all.
  for (unsigned number = 1; number < 4000; ++number) {
    const journal_number written =
        journal_number_as_printed(journal_kind::proclamation, number);
    const std::string cited = "PROCLAMATION " + std::string(written.view());
    EXPECT_EQ(journal_citation_in(cited),
              Proclamation(static_cast<std::uint16_t>(number)))
        << "wrote " << written.view() << " for " << number;
  }
}

TEST(JournalCitation, AProclamationAndItsNumeralMayTouch) {
  // The program prints the word and the numeral as two operands with
  // nothing between them, so the screen reads them as one word.
  EXPECT_EQ(journal_citation_in("PROCLAMATIONCI."), Proclamation(101));
  EXPECT_EQ(journal_citation_in("PROCLAMATIONSLXIV"), Proclamation(64));
}

TEST(JournalCitation, OnlyACanonicalNumeralIsANumber) {
  // A word spelled out of the seven letters is not a number, and neither
  // is a run that is nearly one.
  EXPECT_EQ(journal_citation_in("PROCLAMATION CIVIL"), Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATION DID"), Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATION MILD"), Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATION IIII"), Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATION VV"), Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATION IL"), Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATIONS ARE POSTED ON THE WALLS"),
            Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATION XLIX"), Proclamation(49));
  EXPECT_EQ(journal_citation_in("PROCLAMATION CDXLIV"), Proclamation(444));
}

TEST(JournalCitation, ANumeralHasNoReach) {
  // Any word spelled out of the seven letters would otherwise be a
  // number: the numeral is the next word or it is nothing. Punctuation
  // between them is not a word.
  EXPECT_EQ(journal_citation_in("PROCLAMATION NUMBER XII"), Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATION: XII"), Proclamation(12));
}

TEST(JournalCitation, APluralNamesAList) {
  std::array<journal_citation, journal_citations_at_once> found{};
  ASSERT_EQ(journal_citations_in("IN YOUR JOURNAL YOU NOTE PROCLAMATIONS "
                                 "LXIV, LXXVIII, CIX, AND LIX.",
                                 found),
            4u);
  EXPECT_EQ(found[0], Proclamation(64));
  EXPECT_EQ(found[1], Proclamation(78));
  EXPECT_EQ(found[2], Proclamation(109));
  EXPECT_EQ(found[3], Proclamation(59));

  ASSERT_EQ(journal_citations_in("UNDER ENTRIES 23 AND 14.", found), 2u);
  EXPECT_EQ(found[0], Entry(23));
  EXPECT_EQ(found[1], Entry(14));

  ASSERT_EQ(journal_citations_in("TALES 3, 5 AND 7", found), 3u);
  EXPECT_EQ(found[2], Tale(7));
}

TEST(JournalCitation, AListEndsAtTheFirstThingThatIsNotANumber) {
  std::array<journal_citation, journal_citations_at_once> found{};
  ASSERT_EQ(journal_citations_in("ENTRIES 23 AND 14, AND THEN 9 MORE", found),
            2u);
  EXPECT_EQ(found[1], Entry(14));
  // A singular names one, whatever follows it.
  ASSERT_EQ(journal_citations_in("ENTRY 43 AND 2 GOLD PIECES", found), 1u);
  EXPECT_EQ(found[0], Entry(43));
}

TEST(JournalCitation, AListThatRunsOffTheEndIsNotAnsweredYet) {
  // The wrap at the city hall falls after the "and" (#232): the first
  // draw is three proclamations and the promise of a fourth, and three of
  // four is not the answer.
  std::array<journal_citation, journal_citations_at_once> found{};
  EXPECT_EQ(
      journal_citations_in("PROCLAMATIONS LXIV, LXXVIII, CIX, AND", found), 0u);
  EXPECT_EQ(journal_citations_in("PROCLAMATIONS LXIV, LXXVIII,", found), 0u);
  EXPECT_EQ(journal_citations_in("ENTRIES 23 AND", found), 0u);
  // ...and everything else in the window waits with it.
  EXPECT_EQ(journal_citations_in("TALE 7 AND PROCLAMATIONS LXIV,", found), 0u);
  // A list that simply ends is a list.
  EXPECT_EQ(journal_citations_in("PROCLAMATIONS LXIV, LXXVIII.", found), 2u);
  EXPECT_EQ(journal_citations_in("PROCLAMATIONS LXIV AND LXXVIII", found), 2u);
}

TEST(JournalCitation, ANumberNamedTwiceIsNamedOnce) {
  std::array<journal_citation, journal_citations_at_once> found{};
  ASSERT_EQ(journal_citations_in("ENTRIES 4, 4 AND 5", found), 2u);
  EXPECT_EQ(found[1], Entry(5));
}

TEST(JournalCitation, MoreThanThereIsRoomForIsTheFirstOfThem) {
  std::array<journal_citation, 2> two{};
  EXPECT_EQ(journal_citations_in("ENTRIES 1, 2, 3 AND 4", two), 2u);
  EXPECT_EQ(two[1], Entry(2));
}

TEST(JournalCitation, TheSameNumberInTwoSectionsIsTwoCitations) {
  // The whole reason the answer is a pair and not a number.
  EXPECT_NE(journal_citation_in("JOURNAL ENTRY 4"),
            journal_citation_in("TALE 4"));
  EXPECT_EQ(journal_citation_in("JOURNAL ENTRY 4").number,
            journal_citation_in("TALE 4").number);
}

TEST(JournalCitation, TheEarliestOneWinsWhicheverSectionItNames) {
  // Position outermost, word innermost — what it was when there was one
  // word, and what keeps a later sentence from outranking the drawn one.
  EXPECT_EQ(journal_citation_in("TALE 3 AND JOURNAL ENTRY 9"), Tale(3));
  EXPECT_EQ(journal_citation_in("JOURNAL ENTRY 9 AND TALE 3"), Entry(9));
  std::array<journal_citation, journal_citations_at_once> found{};
  ASSERT_EQ(journal_citations_in("TALE 3 AND JOURNAL ENTRY 9", found), 2u);
  EXPECT_EQ(found[1], Entry(9));
}

TEST(JournalCitation, WithoutTheWordItIsNotACitation) {
  EXPECT_EQ(journal_citation_in("12"), Nothing());
  EXPECT_EQ(journal_citation_in("LXIV"), Nothing());
  EXPECT_EQ(journal_citation_in("YOU FIND 12 GOLD PIECES"), Nothing());
  EXPECT_EQ(journal_citation_in("ENTRY"), Nothing());
  EXPECT_EQ(journal_citation_in("TALE"), Nothing());
  EXPECT_EQ(journal_citation_in("PROCLAMATION"), Nothing());
}

TEST(JournalCitation, ANumberTooFarAwayIsSomebodyElsesNumber) {
  // Twelve characters of reach: far enough for a word and the
  // punctuation round it, short enough that the next sentence's numbers
  // are not this citation's.
  EXPECT_EQ(journal_citation_in("ENTRY NUMBER 9"), Entry(9));
  EXPECT_EQ(journal_citation_in("ENTRY AND THEN A LONG WAY OFF 9"), Nothing());
}

TEST(JournalCitation, ItIsAWholeWordAndNotAFragment) {
  EXPECT_EQ(journal_citation_in("ENTRYWAY 4"), Nothing());
  EXPECT_EQ(journal_citation_in("REENTRY 4"), Nothing());
  // The words are short and ordinary, so this rule is doing real work:
  // without it a stale tally and a talent would both be citations.
  EXPECT_EQ(journal_citation_in("STALE 4"), Nothing());
  EXPECT_EQ(journal_citation_in("TALENT 4"), Nothing());
  // The plurals are words of their own and not fragments of anything.
  EXPECT_EQ(journal_citation_in("TALES 4"), Tale(4));
  EXPECT_EQ(journal_citation_in("ENTRIES 4"), Entry(4));
}

TEST(JournalCitation, ZeroAndARunTooLongAreNotEntryNumbers) {
  EXPECT_EQ(journal_citation_in("JOURNAL ENTRY 0"), Nothing());
  EXPECT_EQ(journal_citation_in("JOURNAL ENTRY 123456"), Nothing());
  EXPECT_EQ(journal_citation_in("JOURNAL ENTRY 9999"), Entry(9999));
}

TEST(JournalCitation, ASecondCitationInTheWindowStillCounts) {
  // The first occurrence has no number near it; the scan carries on
  // rather than answering nothing.
  EXPECT_EQ(journal_citation_in("ENTRY AND ALSO THE JOURNAL ENTRY 5"),
            Entry(5));
  EXPECT_EQ(
      journal_citation_in("PROCLAMATIONS ARE POSTED; SEE PROCLAMATION LIX"),
      Proclamation(59));
}

TEST(JournalWindow, ACitationSplitAcrossTwoDrawsIsStillOne) {
  journal_state state;
  EXPECT_EQ(state.note_drawn_text("...you record it in your journal under"
                                  " entry"),
            Nothing());
  EXPECT_EQ(state.note_drawn_text("21 before going on."), Entry(21));
  EXPECT_EQ(state.cited(), Entry(21));
  ASSERT_EQ(state.cited_all().size(), 1u);
}

TEST(JournalWindow, AListSplitAcrossTwoDrawsIsWholeOnTheSecond) {
  // The city hall, as the message panel wraps it (#232).
  journal_state state;
  EXPECT_EQ(state.note_drawn_text("PROCLAMATIONS ARE POSTED ON THE WALLS,"),
            Nothing());
  EXPECT_EQ(state.note_drawn_text("IN YOUR JOURNAL YOU NOTE"), Nothing());
  EXPECT_EQ(state.note_drawn_text("PROCLAMATIONS LXIV, LXXVIII, CIX, AND"),
            Nothing())
      << "three of four is not the answer";
  EXPECT_EQ(state.note_drawn_text("LIX."), Proclamation(64));
  ASSERT_EQ(state.cited_all().size(), 4u);
  EXPECT_EQ(state.cited_all()[1], Proclamation(78));
  EXPECT_EQ(state.cited_all()[2], Proclamation(109));
  EXPECT_EQ(state.cited_all()[3], Proclamation(59));
  EXPECT_EQ(state.note_drawn_text("PRESS <ENTER>/<RETURN> TO CONTINUE"),
            Nothing())
      << "the match emptied the window";
}

TEST(JournalWindow, AListLeftHangingIsAnsweredOnWhateverIsDrawnNext) {
  journal_state state;
  EXPECT_EQ(state.note_drawn_text("PROCLAMATIONS LXIV, LXXVIII, AND"),
            Nothing());
  EXPECT_EQ(state.note_drawn_text("PRESS <ENTER>/<RETURN> TO CONTINUE"),
            Proclamation(64));
  EXPECT_EQ(state.cited_all().size(), 2u);
}

TEST(JournalWindow, AMatchEmptiesTheWindowSoItCannotFireTwice) {
  journal_state state;
  EXPECT_EQ(state.note_drawn_text("Journal Entry 3"), Entry(3));
  EXPECT_EQ(state.note_drawn_text("and nothing more"), Nothing())
      << "the same characters must not match a second time";
}

TEST(JournalWindow, TwoStringsAreTwoWordsAndNeverOne) {
  journal_state state;
  EXPECT_EQ(state.note_drawn_text("ENT"), Nothing());
  EXPECT_EQ(state.note_drawn_text("RY 4"), Nothing())
      << "two draws are two words; a citation cannot be spelled across the "
         "seam between them";
  // A word and its numeral drawn separately are two words, and that is a
  // citation.
  EXPECT_EQ(state.note_drawn_text("PROCLAMATION"), Nothing());
  EXPECT_EQ(state.note_drawn_text("CI"), Proclamation(101));
}

TEST(JournalWindow, ForgettingItLeavesNothingToMatchAgainst) {
  journal_state state;
  EXPECT_EQ(state.note_drawn_text("in your journal you note proclamations"),
            Nothing());
  state.forget_citation();
  EXPECT_EQ(state.note_drawn_text("LXIV"), Nothing());
}

// ---------------------------------------------------------------------------
// The delivery buffer
// ---------------------------------------------------------------------------

TEST(JournalDelivery, AskingFirstMeansAnUnansweredCallIsNotTheLastAnswer) {
  journal_state state;
  state.ask(Entry(4));
  state.deliver("something");
  EXPECT_EQ(state.delivery(), journal_delivery::ready);
  state.ask(Entry(5));
  EXPECT_EQ(state.delivery(), journal_delivery::no_host);
  EXPECT_TRUE(state.text().empty());
}

TEST(JournalDelivery, NoTextIsItsOwnAnswerAndNotAReadyBlank) {
  journal_state state;
  state.ask(Entry(4));
  state.deliver("");
  EXPECT_EQ(state.delivery(), journal_delivery::no_text);
}

TEST(JournalDelivery, TextLongerThanTheBufferIsTruncatedAndSaysSo) {
  journal_state state;
  const std::string huge(journal_page_bytes + 100, 'x');
  state.ask(Entry(1));
  state.deliver(huge);
  EXPECT_EQ(state.delivery(), journal_delivery::ready);
  EXPECT_EQ(state.text().size(), journal_page_bytes);
  EXPECT_TRUE(state.truncated());
}

// ---------------------------------------------------------------------------
// The reader on the screen
// ---------------------------------------------------------------------------

TEST(JournalReader, ClosedItDrawsNothingAtAll) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.poll(4);
  EXPECT_FALSE(r.reader().reader_open());
  EXPECT_FALSE(r.reader().on_screen());
  for (unsigned x = 0; x < 4; ++x) {
    EXPECT_EQ(r.screen_pixel(automap_panel_x + x, automap_panel_y), 0);
  }
}

TEST(JournalReader, ACitationLogsTheEntryAndOpensNothing) {
  // **The whole of #346.** The entry used to open on the spot, in the
  // roster-sized panel, with nobody having pressed anything. What a
  // citation does now is put a line on the player's own list; the game's
  // own narration is the signal that it happened, and `Notes` is where
  // they read it.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.host.holds.number = 12;
  r.host.text = "A short line.";

  r.program_draws("Read journal entry 12.");
  EXPECT_EQ(r.host.calls, 0u)
      << "and no host is asked for an entry nobody has opened";
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
  ASSERT_EQ(r.reader().seen().size(), 1u);
  EXPECT_EQ(r.reader().seen().front().what, Entry(12));
  EXPECT_FALSE(r.reader().seen().front().read)
      << "unread, because nothing has read it";

  r.adventuring();
  r.poll();
  EXPECT_FALSE(r.reader().on_screen());
  for (unsigned x = 0; x < automap_panel_width; ++x) {
    for (unsigned y = 0; y < automap_panel_height; ++y) {
      ASSERT_EQ(r.screen_pixel(automap_panel_x + x, automap_panel_y + y), 0)
          << "not a pixel of it reaches the planes";
    }
  }
}

TEST(JournalReader, TheEntryOpensFromTheListingOnTheGamesOwnScreen) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 12;
  r.host.text = "A short line.";

  r.program_draws("Read journal entry 12.");
  an_open_page(r, Entry(12));

  EXPECT_EQ(r.host.calls, 1u);
  EXPECT_EQ(r.host.asked, journal_open_argument(Entry(12)));
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_TRUE(r.reader().on_screen());
  EXPECT_EQ(r.pascal_at(
                static_cast<std::uint16_t>(r.word_of(frame_title_segment_seen)),
                static_cast<std::uint16_t>(r.word_of(frame_title_offset_seen))),
            "ENTRY 12");
  EXPECT_EQ(r.row_drawn(screen_first_row), "A short line.");
  ASSERT_EQ(r.reader().seen().size(), 1u);
  EXPECT_TRUE(r.reader().seen().front().read)
      << "opening it is what takes the star off its line";
}

TEST(JournalReader, WithNoJournalOpeningAnEntryShowsNothingRatherThanABlank) {
  // #175: "reports that no journal is ingested, and the seam shows
  // nothing rather than a blank page".
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.empty = true;

  r.program_draws("Read journal entry 12.");
  EXPECT_EQ(r.host.calls, 0u) << "a citation asks a host for nothing (#346)";
  an_open_page(r, Entry(12));
  EXPECT_EQ(r.host.calls, 1u) << "the host was asked; it had nothing";
  EXPECT_EQ(r.reader().delivery(), journal_delivery::no_journal);
  EXPECT_EQ(r.row_drawn(screen_first_row + 8), "NO JOURNAL");
  EXPECT_EQ(r.row_drawn(screen_first_row + 9), "HAS BEEN READ");
}

TEST(JournalReader, WithNoHostAttachedItSaysTheSame) {
  rig r;
  r.attach_video();
  r.enable();
  r.adventuring();
  r.drawing_routines();
  r.put_bar(bar_area, area_words);
  an_open_page(r, Entry(12));
  EXPECT_EQ(r.reader().delivery(), journal_delivery::no_host);
  EXPECT_EQ(r.row_drawn(screen_first_row + 8), "NO JOURNAL");
}

TEST(JournalReader, ACitedTaleIsNotTheEntryWithTheSameNumber) {
  // The whole of #218 in one case. The game cites tale twelve while entry
  // twelve is what the host holds; a build that carried the number alone
  // would put entry twelve on the screen and be sure it was right.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.host.holds = Entry(12);
  r.host.text = "The twelfth entry.";

  r.program_draws("read tale 12");
  ASSERT_EQ(r.reader().seen().size(), 1u);
  ASSERT_EQ(r.reader().seen().front().what, Tale(12));
  an_open_page(r, Tale(12));
  EXPECT_EQ(r.host.asked, journal_open_argument(Tale(12)));
  EXPECT_EQ(r.reader().delivery(), journal_delivery::no_entry);
}

TEST(JournalReader, TheSameNumberInAnotherSectionIsAnotherLine) {
  // A citation is a *pair*: entry twelve and tale twelve are two texts,
  // so they are two lines on the log and not one moved up it.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.host.holds = Entry(12);
  r.host.text = "The twelfth entry.";

  r.program_draws("journal entry 12");
  ASSERT_EQ(r.reader().seen().size(), 1u);

  r.reader().forget_citation();
  r.program_draws("journal entry 12");
  EXPECT_EQ(r.reader().seen().size(), 1u)
      << "the same pair moves up the log rather than repeating on it";

  r.reader().forget_citation();
  r.program_draws("tale 12");
  ASSERT_EQ(r.reader().seen().size(), 2u)
      << "the same number in another section is another text";
  EXPECT_EQ(r.reader().seen().front().what, Tale(12));
  EXPECT_EQ(r.host.calls, 0u) << "and none of it asked a host anything";
}

TEST(JournalReader, AnEntryTheJournalHasNotSaysWhichKindOfNothingItIs) {
  // The log can name an entry the store does not hold - a citation goes
  // on it whether or not anything was ever ingested for it.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "Something.";

  an_open_page(r, Entry(2));
  EXPECT_EQ(r.reader().delivery(), journal_delivery::no_entry);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing)
      << "the player asked, so the answer is shown rather than swallowed";
  EXPECT_EQ(r.row_drawn(screen_first_row + 8), "NO SUCH ENTRY");
  EXPECT_EQ(r.row_drawn(screen_first_row + 9), "IN THIS JOURNAL");
}

TEST(JournalReader, ALongEntryIsWrappedAtTheWordAndPaged) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  // Two rows' worth at thirty-eight columns, with a word that must not be
  // split across them.
  r.host.text = "aaaaa bbbbb ccccc ddddd eeeee fffff ggggg hhhhh";

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row),
            "aaaaa bbbbb ccccc ddddd eeeee fffff");
  EXPECT_EQ(r.row_drawn(screen_first_row + 1), "ggggg hhhhh");
  EXPECT_EQ(r.reader().page_count(), 1u);
}

TEST(JournalReader, AWordLongerThanARowIsBrokenRatherThanDropped) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  r.host.text = std::string(50, 'q');

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row), std::string(38, 'q'));
  EXPECT_EQ(r.row_drawn(screen_first_row + 1), std::string(12, 'q'));
}

TEST(JournalReader, TheScansOwnLineBreaksAreNotThePages) {
  // #316. An OCR engine emits one newline per *printed* line, and a
  // printed column is wider than a page, so honouring a single newline
  // drew a third of a row and started again. Every line below is short
  // enough that the old rule would have given it a row of its own; what
  // the page shows is two full rows.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  r.host.text =
      "aaaa bbbb cccc dddd\n"
      "ee ff gggg hhhh\n"
      "iiii\n";

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row),
            "aaaa bbbb cccc dddd ee ff gggg hhhh");
  EXPECT_EQ(r.row_drawn(screen_first_row + 1), "iiii");
  EXPECT_EQ(r.row_drawn(screen_first_row + 2), "")
      << "three of the scan's lines, and two of the page's";
  EXPECT_EQ(r.reader().page_count(), 1u);
}

TEST(JournalReader, AScanThatEndsItsLinesWithCarriageReturnsToo) {
  // A store may be a file somebody edited on a machine whose lines end
  // \r\n, and the carriage return is already a space by the time the
  // reader sees it (journal_drawable). The rule has to survive the space
  // that leaves in front of the newline.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  r.host.text = "aaaa bbbb\r\ncccc dddd";

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row), "aaaa bbbb cccc dddd");
}

TEST(JournalReader, AnEntryThatIsOneLineIsStillOneLine) {
  // The other end of the same rule: no newline anywhere, and nothing to
  // rejoin. It is the shape a corrected entry is most likely to be in.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  r.host.text = "aaaa bbbb cccc";

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row), "aaaa bbbb cccc");
  EXPECT_EQ(r.row_drawn(screen_first_row + 1), "");
  EXPECT_EQ(r.reader().page_count(), 1u);
}

TEST(JournalReader, AWordHyphenatedAcrossTheScansLinesIsOneWord) {
  // The half of #316 a reflow alone does not fix: a word the typesetter
  // broke across two printed lines was re-hyphenated in the middle of a
  // row that had room for the whole of it.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  r.host.text =
      "the story went with-\n"
      "in bow range of us";

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row),
            "the story went within bow range of us");
  EXPECT_EQ(r.row_drawn(screen_first_row + 1), "");
}

TEST(JournalReader, AHyphenThatDidNotEndAScansLineIsLeftWhereItIs) {
  // The join is a guess, so it is made only where a typesetter's break
  // hyphen can be: at the end of a printed line, with a letter on each
  // side of it. A hyphen inside a line is part of its word, and a dash
  // standing alone at the end of one is a dash - joining that would eat
  // the word after it.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  r.host.text =
      "a well-armed man -\n"
      "and a dash";

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row), "a well-armed man - and a dash");
}

TEST(JournalReader, ABlankLineIsTheOneBreakThePageKeeps) {
  // Two or more newlines in a row is a paragraph, which is the shape an
  // engine's output really does carry - and however many blank lines the
  // scan left, the page spends one row on it.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  r.host.text =
      "one two\n"
      "\n"
      "three four\n"
      "\n"
      "\n"
      "\n"
      "five";

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row), "one two");
  EXPECT_EQ(r.row_drawn(screen_first_row + 1), "");
  EXPECT_EQ(r.row_drawn(screen_first_row + 2), "three four");
  EXPECT_EQ(r.row_drawn(screen_first_row + 3), "")
      << "three blank lines are one break, not three";
  EXPECT_EQ(r.row_drawn(screen_first_row + 4), "five");
  EXPECT_EQ(r.row_drawn(screen_first_row + 5), "");
}

TEST(JournalReader, AListKeepsItsShapeWhenItsItemsAreParagraphs) {
  // What the rule costs, said out loud. The journal has entries that are
  // genuinely lists, and a list whose items are one printed line each now
  // runs together into prose - there is nothing in the bytes that tells
  // that list from a paragraph an engine broke into lines, which is the
  // whole reason a single newline had to become a space.
  //
  // The way back is the correction field (docs/journal.md §6): a blank
  // line between the items is a break this reader keeps, and it is a
  // thing a person can type. So the shape is recoverable rather than
  // gone, and this pins the half that works.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  r.host.text =
      "first a gate\n"
      "\n"
      "second a tower\n"
      "\n"
      "third a well";

  an_open_page(r, Entry(1));
  EXPECT_EQ(r.row_drawn(screen_first_row), "first a gate");
  EXPECT_EQ(r.row_drawn(screen_first_row + 1), "");
  EXPECT_EQ(r.row_drawn(screen_first_row + 2), "second a tower");
  EXPECT_EQ(r.row_drawn(screen_first_row + 3), "");
  EXPECT_EQ(r.row_drawn(screen_first_row + 4), "third a well");
}

TEST(JournalReader, APageNeverOpensOnABlankRow) {
  // The break between two pages is already a break, so a paragraph that
  // falls on one is spent rather than drawn: a row of the player's own
  // text is worth more than a row saying a page turned.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  // Twenty rows of two words, each pair exactly the thirty-eight columns
  // a row has - so a printed line is a page row and the page is full -
  // and then a paragraph break with more after it.
  const std::string pair = "aaaaaaaaaaaaaaaaaaa bbbbbbbbbbbbbbbbbb";
  std::string text;
  for (int row = 0; row < screen_rows; ++row) {
    text += pair + "\n";
  }
  text += "\ncccccccc\n";
  r.host.text = text;

  an_open_page(r, Entry(1));
  ASSERT_EQ(r.reader().page_count(), 2u);
  EXPECT_EQ(r.row_drawn(screen_first_row), pair);

  r.forget_the_rows();
  r.type(key_next);
  r.poll();
  r.run_the_calls();
  ASSERT_EQ(r.reader().page(), 1u);
  EXPECT_EQ(r.row_drawn(screen_first_row), "cccccccc")
      << "the second page opens on the text, not on the break";
}

TEST(JournalReader, WhatAParagraphBreakCostsAnEntryInRows) {
  // The measurement #331 asked for, on text this file wrote: an entry's
  // rows and pages with the paragraph breaks the ingestion now emits,
  // against the same entry as it arrived before them - every line pushed
  // flat and joined with a single newline, which the reflow reads as a
  // space (#316). It is the *shape* of the difference rather than a
  // sample of anybody's journal: nothing that needs a document, an engine
  // or a store, and therefore a thing CI can keep.
  //
  // Four paragraphs of three printed lines each, at the column width a
  // scan of a book column actually has.
  const std::string flowing =
      "The quartermaster kept a ledger of every barrel that came\n"
      "through the gate, and he ruled a line under each day so\n"
      "that nobody could add to it afterwards.\n";
  const std::string second =
      "On the fourth night a barrel arrived with no mark on it\n"
      "at all, and the ledger says only that it was heavy and\n"
      "that two men carried it down.\n";
  const std::string third =
      "The cellar is under the north wall, and the stair to it\n"
      "is behind the door the cooper keeps shut with a wedge\n"
      "rather than a lock.\n";
  const std::string fourth =
      "Ask for the quartermaster by name and he will show you\n"
      "the ledger; ask for the barrel and he will not.\n";

  // How many rows a reading takes, and how many of them are blank: the
  // pages walked with the key a player turns them with.
  const auto measure = [](const std::string& text) {
    rig r;
    a_screen_with_the_bar_live(r);
    r.host.holds.number = 1;
    r.host.text = text;
    an_open_page(r, Entry(1));

    unsigned pages = r.reader().page_count();
    unsigned rows = 0;
    unsigned blank = 0;
    for (unsigned page = 0; page < pages; ++page) {
      if (page != 0) {
        r.forget_the_rows();
        r.type(key_next);
        r.poll();
        r.run_the_calls();
      }
      unsigned last = 0;
      unsigned empties = 0;
      for (unsigned row = 0; row < static_cast<unsigned>(screen_rows); ++row) {
        if (r.row_drawn(screen_first_row + row).empty()) {
          ++empties;
          continue;
        }
        last = row + 1U;
        blank += empties;
        empties = 0;
      }
      rows += last;
    }
    return std::array<unsigned, 3>{pages, rows, blank};
  };

  const auto broken =
      measure(flowing + "\n" + second + "\n" + third + "\n" + fourth);
  const auto flat = measure(flowing + second + third + fourth);

  // Measured once and then pinned, the way every other number in this
  // suite is. 526 characters, four paragraphs, in a page's twenty rows of
  // thirty-eight:
  //
  //             pages   body rows   blank rows
  //   flat        1         15           0
  //   broken      1         19           3
  //
  // Flat is what every reading carried until #331: **no break anywhere**,
  // one solid block of prose from the first row to the last, however many
  // paragraphs the printed page had.
  EXPECT_EQ(flat[0], 1U);
  EXPECT_EQ(flat[1], 15U);
  EXPECT_EQ(flat[2], 0U);
  // Broken shows all three boundaries and spends a row on each, which is
  // four rows and still one page - where the panel this used to be
  // measured in had to spill the third onto a page top and swallow it.
  EXPECT_EQ(broken[0], 1U);
  EXPECT_EQ(broken[1], 19U);
  EXPECT_EQ(broken[2], 3U);
}

TEST(JournalReader, NextTurnsThePagesAndStopsOnTheLast) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds.number = 1;
  // Thirteen lines of one word each: one more than a page holds.
  std::string text;
  for (int line = 0; line < 30; ++line) {
    text += "wordwordwordwordwordwordwordwordword ";
  }
  r.host.text = text;

  an_open_page(r, Entry(1));
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);
  ASSERT_GT(r.reader().page_count(), 1u);
  EXPECT_EQ(r.reader().page(), 0u);

  const unsigned pages = r.reader().page_count();
  for (unsigned page = 1; page < pages; ++page) {
    r.type(key_next);
    r.poll();
    EXPECT_EQ(r.reader().page(), page);
  }
  // And on the last page it stops, because a page names its own way out
  // and `NEXT` is not it (#317).
  r.type(key_next);
  r.poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_EQ(r.reader().page(), pages - 1U);
}

TEST(JournalReader, EscapeClosesItFromWhereverItIs) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "One short line.";
  an_open_page(r, Entry(12));
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);

  // A page opened from a row goes back to the row it was opened from
  // (#305), so Escape is two presses out of the journal and not one.
  r.type(key_escape);
  r.poll();
  r.run_the_calls();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.keys_waiting(), 0u);

  r.type(key_escape);
  r.poll();
  r.run_the_calls();
  EXPECT_FALSE(r.reader().reader_open());
  ASSERT_EQ(r.keys_waiting(), 1u)
      << "the give-back posts one keystroke, and it is the space that makes "
         "the menu-bar routine return and redraw its bar";
  EXPECT_EQ(r.word_at(bda::segment,
                      r.word_at(bda::segment, bda::keyboard_buffer_head)),
            key_space);
}

TEST(JournalReader, OffAScreenWithARosterItDrawsNothing) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_byte(rig::dgroup(), data_game_mode, mode_title);
  r.reader().set_reader(journal_reader_mode::listing);

  r.poll();
  EXPECT_FALSE(r.reader().on_screen());
}

TEST(JournalReader, SomethingClearingTheseCellsTakesTheScreenWithIt) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.poll();
  r.run_the_calls();
  ASSERT_TRUE(r.reader().on_screen());

  // The whole screen going certainly includes these cells.
  r.stand_on(r.point(4));
  r.pc().step();
  EXPECT_TRUE(r.reader().covered());
  EXPECT_FALSE(r.reader().on_screen());

  r.adventuring();
  r.poll();
  EXPECT_FALSE(r.reader().on_screen()) << "covered, so nothing is drawn";

  // And when the roster comes back the screen does too.
  r.stand_on(r.point(5));
  r.pc().step();
  EXPECT_FALSE(r.reader().covered());
  r.adventuring();
  r.poll();
  EXPECT_TRUE(r.reader().on_screen());
}

// ---------------------------------------------------------------------------
// The keys the program keeps
// ---------------------------------------------------------------------------

TEST(JournalKeys, OffAScreenWithARosterEvenTheModalKeysAreNobodys) {
  // A key claimed where nothing can be drawn is a key the player pressed
  // and saw no answer to.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.put_byte(rig::dgroup(), data_game_mode, mode_title);

  // The command still comes back off the bar, because the splice's points
  // are the loop's and not a screen's - and the reader opens, because
  // that is a fact about the bar rather than about the mode byte. What
  // does not happen is any drawing, and no key of the program's is taken.
  r.one_bar_pass(area_before, area_after, 'N');
  for (const std::uint16_t key : {key_escape, key_return, key_next}) {
    r.type(key);
  }
  r.poll(3);
  EXPECT_EQ(r.keys_waiting(), 3u)
      << "a key claimed where nothing can be drawn is a key with no answer";
  EXPECT_FALSE(r.reader().on_screen());
}

TEST(JournalKeys, WithTheReaderDownEveryKeyIsTheProgramsOwn) {
  // **Every one of them, since #346.** There was one key that was this
  // seam's on any screen with a party roster - F1, which opened a number
  // prompt - and there is none now: the reader is opened by the `Notes`
  // command on the party's own bar, so what this seam claims is exactly
  // the modal claim, and it lasts as long as the reader is on the screen.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  for (const std::uint16_t key :
       {key_escape, key_return, key_backspace, key_tab, key_one, key_next,
        key_prev, key_exit, std::uint16_t{0x3B00}}) {
    r.type(key);
  }
  r.poll(10);
  EXPECT_EQ(r.keys_waiting(), 9u)
      << "not one of these is this seam's while the reader is closed - the "
         "last of them is F1, which used to be";
}

TEST(JournalKeys, AKeyBehindAnotherIsClaimedOnThePassItWouldHaveBeenRead) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.type(key_two);
  r.type(key_escape);
  r.poll();
  EXPECT_EQ(r.keys_waiting(), 1u)
      << "only the head of the ring is ever taken, and the head is swallowed";
  EXPECT_TRUE(r.reader().reader_open()) << "the Escape behind it is untouched";
}

TEST(JournalKeys, NothingIsTakenWhileTheProgramsPushbackSlotIsArmed) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.put_byte(rig::dgroup(), data_key_pushback, 0x50);
  r.type(key_escape);
  r.poll();
  EXPECT_EQ(r.keys_waiting(), 1u);
  EXPECT_TRUE(r.reader().reader_open());
}

TEST(JournalKeys, TheBlockingReadClaimsToo) {
  // The program is about to wait for a key, and a poll may never have
  // preceded it. Point 1 is the same claim as point 0.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.type(key_escape);
  r.stand_on(r.point(1));
  r.pc().step();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalKeys, TheBlockingReadIsAnsweredWithSomethingIgnorable) {
  // The one thing the poll may not do and this point must: put a key back.
  // The program at a blocking read has committed to being handed one, and
  // a read the seam empties goes to sleep inside the BIOS - where no point
  // of this engine is reached, and the *next* key the player types is
  // handed to the program unseen. So exactly one keystroke comes back, and
  // it is the one the program's own menu-bar routine throws away.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.type(key_next);
  r.stand_on(r.point(1));
  r.pc().step();

  ASSERT_EQ(r.keys_waiting(), 1u) << "the read is answered, not emptied";
  const std::uint16_t head = r.word_at(bda::segment, bda::keyboard_buffer_head);
  EXPECT_EQ(r.word_at(bda::segment, head), key_ignored);
}

TEST(JournalKeys, ThePollLeavesNothingBehind) {
  // The counterpart, and the reason the answer belongs at the read alone:
  // at the poll the program has asked a question it can be told "no" to,
  // so a claimed key leaves an empty buffer and the program goes round its
  // own loop none the wiser.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.type(key_next);
  r.poll();
  EXPECT_EQ(r.keys_waiting(), 0u);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
}

// ---------------------------------------------------------------------------
// Fidelity
// ---------------------------------------------------------------------------

TEST(JournalFidelity, OnAndTheReaderNeverOpenedLeavesTheRunIdentical) {
  const auto run = [](bool on) {
    rig r;
    if (on) {
      EXPECT_EQ(r.pc().seams().enable("journal"), seam_reason::none);
      EXPECT_TRUE(r.pc().seams().armed());
    }
    r.adventuring();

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

TEST(JournalFidelity, WatchingTheProgramsTextIsNotMachineState) {
  rig r;
  r.attach_host();
  r.enable();
  r.adventuring();
  r.program_draws("nothing to see here at all");
  ASSERT_EQ(r.reader().cited(), Nothing());

  rig plain;
  plain.adventuring();
  plain.program_draws("nothing to see here at all");
  EXPECT_EQ(hash_state(r.pc()), hash_state(plain.pc()));
}

TEST(JournalFidelity, AResetMachineHasReadNothing) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.host.holds.number = 1;
  r.host.text = "text";
  r.program_draws("entry 1");
  r.put_bar(bar_area, area_words);
  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_TRUE(r.reader().reader_open());
  ASSERT_EQ(r.reader().seen().size(), 1u);
  r.pc().reset();
  EXPECT_FALSE(r.reader().reader_open());
  EXPECT_EQ(r.reader().cited(), Nothing());
  EXPECT_EQ(r.reader().delivery(), journal_delivery::none);
  EXPECT_TRUE(r.reader().seen().empty());
}

TEST(JournalDefinition, ItIsACommandAndNotAPullAndItNamesTheBaseline) {
  const rig r;
  const seam_definition* journal = r.pc().seams().find("journal");
  ASSERT_NE(journal, nullptr);
  EXPECT_FALSE(journal->trigger) << "a key is not a pull";
  // Ungated on purpose: the document table has no journal row, so a gate
  // would leave this seam inert for every player alive (seam_journal.cpp).
  EXPECT_EQ(journal->gate, document_kind::none);
  EXPECT_EQ(journal->schema, seam_schema_version);
  EXPECT_EQ(journal->points.size(), 10u);
  std::size_t resident = 0;
  std::size_t overlaid = 0;
  for (const seam_point& point : journal->points) {
    EXPECT_FALSE(point.at_every_step) << "every point of this seam has an "
                                         "address, which is where its safety "
                                         "comes from";
    if (point.module.file == resident_image.file) {
      ++resident;
    } else {
      ++overlaid;
    }
  }
  // Six in the resident image, and four in the adventuring loop's own
  // module (#221) — a splice-in and a splice-out per view mode. The pairs
  // have to be in the overlay: the promise is that the program's own bar
  // string is unchanged outside the one call that drew it, and only a
  // point at the call's own return can keep it.
  EXPECT_EQ(resident, 6u);
  EXPECT_EQ(overlaid, 4u);
  EXPECT_EQ(journal->fingerprints.size(), journal->programs.size() + 1)
      << "the baseline, and every program with a row of its own";
  EXPECT_EQ(journal->fingerprints.front(),
            known_editions().front().fingerprint);
}

// ---------------------------------------------------------------------------
// The command on the party's own bar (M5-E4a, #221)
// ---------------------------------------------------------------------------

TEST(JournalNotes, TheCommandGoesOnTheBarAndComesOffAgain) {
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);

  r.stand_in_adventure(area_before);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), std::string(area_words) + " Notes")
      << "the program draws the bar it is handed, so the command has to be"
         " in the string before the call";

  r.stand_in_adventure(area_after, 'X');
  r.put_byte(r.dgroup(), 0x0600 - 0x04, 0);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), area_words)
      << "outside the one call that drew it, the program's string is the"
         " program's string";
}

/// The byte every bar in the program numbers its highlight against
/// (M5-E1g, #304), restated here rather than shared for the same reason
/// the two bar offsets above are.
constexpr std::uint16_t bar_highlight = 0x6B2B;

/// The group `Notes` takes on the stand-in bar: six words, and the
/// command is appended, so it is the seventh.
constexpr std::uint8_t notes_group = 7;

TEST(JournalNotes, TheHighlightComesBackOffThisSeamsOwnCommand) {
  // #330: the routine sets the shared highlight byte to the group of the
  // command it matched, and the group it is sitting on is drawn white end
  // to end — so choosing `Notes` left the byte on a group only this seam
  // had put there, and the bar came back with `Notes` in the highlight's
  // white while every word beside it wore its initial in white and its
  // tail in green.
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  r.put_byte(r.dgroup(), bar_highlight, 3);

  r.stand_in_adventure(area_before);
  r.box->step();
  // The program's own routine, matching the spliced command.
  r.put_byte(r.dgroup(), bar_highlight, notes_group);
  r.stand_in_adventure(area_after, 'N');
  r.put_byte(r.dgroup(), 0x0600 - 0x04, 0);
  r.box->step();

  EXPECT_EQ(r.byte_at(r.dgroup(), bar_highlight), 3)
      << "back where the routine was entered, which is what a run with the "
         "seam off leaves: `N` matches none of the program's own commands, "
         "so nothing moves the byte";
}

TEST(JournalNotes, AnotherCommandsHighlightIsLeftAlone) {
  // The program's own letters are the program's own business: the byte is
  // written only where this seam's command was the one chosen.
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  r.put_byte(r.dgroup(), bar_highlight, 1);

  r.stand_in_adventure(area_before);
  r.box->step();
  r.put_byte(r.dgroup(), bar_highlight, 4);
  r.stand_in_adventure(area_after, 'D');
  r.put_byte(r.dgroup(), 0x0600 - 0x04, 0);
  r.box->step();

  EXPECT_EQ(r.byte_at(r.dgroup(), bar_highlight), 4)
      << "the program chose one of its own, and where it left the cursor is "
         "where the cursor belongs";
}

TEST(JournalNotes, ABarTheSpliceRefusedKeepsItsHighlight) {
  // Only where the bar was spliced (#304's rule, and this one's): a bar
  // with no room for the command never carried it, so its highlight is
  // never this seam's to move — whatever letter came back.
  rig r;
  r.attach_host();
  r.enable();
  const std::string full(36, 'A');
  r.put_bar(bar_area, full);
  r.put_byte(r.dgroup(), bar_highlight, 2);

  r.stand_in_adventure(area_before);
  r.box->step();
  ASSERT_EQ(r.bar_at(bar_area), full) << "36 + 6 is over the forty it has";
  r.put_byte(r.dgroup(), bar_highlight, notes_group);
  r.stand_in_adventure(area_after, 'N');
  r.put_byte(r.dgroup(), 0x0600 - 0x04, 0);
  r.box->step();

  EXPECT_EQ(r.byte_at(r.dgroup(), bar_highlight), notes_group)
      << "nothing was spliced, so nothing is put back";
}

TEST(JournalNotes, BothViewModesHaveIt) {
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  r.put_bar(bar_view, view_words);

  r.stand_in_adventure(area_before);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), std::string(area_words) + " Notes");
  EXPECT_EQ(r.bar_at(bar_view), view_words) << "one point, one bar";

  r.stand_in_adventure(view_before);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_view), std::string(view_words) + " Notes");

  // And each mode takes its own back off at its own return.
  r.stand_in_adventure(view_after, 0);
  r.put_byte(r.dgroup(), 0x0600 - 0x04, 1);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_view), view_words);
  EXPECT_EQ(r.bar_at(bar_area), std::string(area_words) + " Notes")
      << "one point, one bar, on the way out as well as the way in";
}

TEST(JournalNotes, SplicingTwiceDoesNotDoubleIt) {
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);

  r.stand_in_adventure(area_before);
  r.box->step();
  r.stand_in_adventure(area_before);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), std::string(area_words) + " Notes");
}

TEST(JournalNotes, ABarWithNoRoomIsLeftAlone) {
  // The slot is a Pascal string[40]; the splice refuses rather than
  // overruns, and the player sees the game's own bar.
  rig r;
  r.attach_host();
  r.enable();
  const std::string full(36, 'A');
  r.put_bar(bar_area, full);

  r.stand_in_adventure(area_before);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), full) << "36 + 6 is over the forty it has";
}

TEST(JournalNotes, SwitchedOffAtTheBarTheCommandComesOffTheProgramsString) {
  // #627: the player sits at the bar, inside the routine's call, which is
  // between the splice and the return that takes it out, and switches the
  // seam off there. The return is a point of a seam that is off now, so
  // the stop takes the command off instead, at the next boundary.
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  r.put_byte(r.dgroup(), bar_highlight, 3);
  r.bar_goes_out(area_before);
  ASSERT_EQ(r.bar_at(bar_area), std::string(area_words) + " Notes");
  ASSERT_TRUE(r.reader().bar_live());

  ASSERT_EQ(r.pc().seams().disable("journal"), seam_reason::none);
  EXPECT_EQ(r.bar_at(bar_area), std::string(area_words) + " Notes")
      << "switching off is configuration and runs no handler";
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), area_words)
      << "the next call is handed the program's own string";
  EXPECT_FALSE(r.reader().bar_live());
  EXPECT_EQ(r.byte_at(r.dgroup(), bar_highlight), 3)
      << "the highlight is the running call's, and left alone";
  EXPECT_FALSE(r.pc().seams().due(r.pc().time())) << "the stop ran once";

  // The return the program comes back through finds nothing to take out,
  // the seam being off, and the string stays the program's.
  r.stand_in_adventure(area_after, 'N');
  r.put_byte(r.dgroup(), 0x0600 - 0x04, 0);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), area_words);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalNotes, SwitchedOffBetweenTwoBarsItIsOwedNothing) {
  // Away from the bar the string is already the program's: nothing to put
  // back, and no stop owed.
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  r.one_bar_pass(area_before, area_after, 'X');
  ASSERT_EQ(r.bar_at(bar_area), area_words);

  ASSERT_EQ(r.pc().seams().disable("journal"), seam_reason::none);
  EXPECT_FALSE(r.pc().seams().due(r.pc().time()))
      << "nothing held, so no stop is owed";
  EXPECT_EQ(r.bar_at(bar_area), area_words);
}

TEST(JournalNotes, SwitchedOnAgainAfterTheStopItSplicesAsBefore) {
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  r.bar_goes_out(area_before);
  ASSERT_EQ(r.pc().seams().disable("journal"), seam_reason::none);
  r.box->step();
  ASSERT_EQ(r.bar_at(bar_area), area_words);

  r.enable();
  r.one_bar_pass(area_before, area_after, 'X');
  EXPECT_EQ(r.bar_at(bar_area), area_words);
  r.bar_goes_out(area_before);
  EXPECT_EQ(r.bar_at(bar_area), std::string(area_words) + " Notes");
}

TEST(JournalNotes, SwitchedOffAndOnAgainAtTheBarTheReturnStillTakesItOff) {
  // Off and straight back on, before the boundary the stop is owed at:
  // the enable starts the seam afresh, so the stop finds nothing it wrote,
  // and the seam that is on again takes the command off at the return.
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  r.bar_goes_out(area_before);
  ASSERT_EQ(r.pc().seams().disable("journal"), seam_reason::none);
  r.enable();
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), std::string(area_words) + " Notes")
      << "the running call's word, still the seam's";
  r.stand_in_adventure(area_after, 'X');
  r.put_byte(r.dgroup(), 0x0600 - 0x04, 0);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), area_words);
}

TEST(JournalNotes, ChoosingItOpensTheReader) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::closed);

  r.one_bar_pass(area_before, area_after, 'N');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing)
      << "the command opens the journal's own screen, and it is the only "
         "thing that opens anything (#346)";
}

TEST(JournalNotes, AnotherLetterIsNoneOfThisSeamsBusiness) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);

  for (const std::uint8_t letter : {'A', 'C', 'V', 'E', 'S', 'L'}) {
    r.one_bar_pass(area_before, area_after, letter);
    EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed)
        << "letter " << static_cast<char>(letter);
  }
}

TEST(JournalNotes, AKeyTheRoutineHandledItselfIsNotACommand) {
  // The loop's out-parameter is non-zero for a movement key the routine
  // translated, and the letter in AL is then not a command off the bar at
  // all. Reading it as one would open the reader on a keypad press.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);

  r.one_bar_pass(area_before, area_after, 'N', 1);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalNotes, ItIsNotOfferedTwiceWhileTheReaderIsUp) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.reader().note_seen(Entry(3), 8, 29, 20, 15);
  r.reader().note_seen(Tale(12), 8, 29, 21, 44);

  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.reader().move_list_cursor(1);
  ASSERT_EQ(r.reader().list_cursor(), 1u);

  // The player can see the journal and the way out of it is the way out
  // of it; picking the command again must not put them back at the top.
  r.one_bar_pass(area_before, area_after, 'N');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.reader().list_cursor(), 1u);
}

TEST(JournalNotes, WithTheSeamOffTheBarIsNeverTouched) {
  // The fidelity invariant, on the one thing this addition writes.
  rig r;
  r.attach_host();
  r.put_bar(bar_area, area_words);

  r.stand_in_adventure(area_before);
  r.box->step();
  EXPECT_EQ(r.bar_at(bar_area), area_words);
}

// ---------------------------------------------------------------------------
// The log of what the game has said (M5-E4b, #222)
// ---------------------------------------------------------------------------

TEST(JournalLog, ItStartsEmptyAndFillsNewestFirst) {
  journal_state state;
  EXPECT_TRUE(state.seen().empty())
      << "a player who has been told nothing has read nothing";
  EXPECT_FALSE(state.seen_changed());

  state.note_seen(Entry(3), 8, 29, 20, 15);
  state.note_seen(Tale(12), 8, 29, 21, 44);
  state.note_seen(Proclamation(109), 8, 29, 22, 19);

  ASSERT_EQ(state.seen().size(), 3u);
  EXPECT_EQ(state.seen()[0].what, Proclamation(109));
  EXPECT_EQ(state.seen()[1].what, Tale(12));
  EXPECT_EQ(state.seen()[2].what, Entry(3));
  EXPECT_EQ(state.seen()[0].hour, 22);
  EXPECT_EQ(state.seen()[0].minute, 19);
  EXPECT_TRUE(state.seen_changed());
}

TEST(JournalLog, CitingSomethingTwiceMovesItUpRatherThanRepeatingIt) {
  journal_state state;
  state.note_seen(Entry(3), 8, 29, 20, 15);
  state.note_seen(Tale(12), 8, 29, 21, 44);
  ASSERT_TRUE(state.mark_seen_read(Entry(3)));

  state.note_seen(Entry(3), 8, 30, 9, 5);
  ASSERT_EQ(state.seen().size(), 2u) << "one line, not two";
  EXPECT_EQ(state.seen()[0].what, Entry(3));
  EXPECT_EQ(state.seen()[0].day, 30) << "re-dated to when it was said again";
  EXPECT_TRUE(state.seen()[0].read)
      << "the game repeating itself does not unread what the player read";
}

TEST(JournalLog, ReadingIsTheOnlyThingThatTakesTheStarOff) {
  journal_state state;
  state.note_seen(Entry(3), 8, 29, 20, 15);
  EXPECT_FALSE(state.seen()[0].read);
  EXPECT_TRUE(state.mark_seen_read(Entry(3)));
  EXPECT_TRUE(state.seen()[0].read);

  // Something nothing cited has no line to mark, which is the ordinary
  // answer for an entry a player asked for at the prompt.
  EXPECT_FALSE(state.mark_seen_read(Entry(58)));
  EXPECT_FALSE(state.mark_seen_read(Tale(3)))
      << "the same number in another section is another thing";
}

TEST(JournalLog, TheOldestFallsOffTheEnd) {
  journal_state state;
  for (unsigned i = 1; i <= journal_log_rows + 5; ++i) {
    state.note_seen(Entry(static_cast<std::uint16_t>(i)), 8, 30, 10, 0);
  }
  ASSERT_EQ(state.seen().size(), journal_log_rows);
  EXPECT_EQ(state.seen().front().what,
            Entry(static_cast<std::uint16_t>(journal_log_rows + 5)));
  EXPECT_EQ(state.seen().back().what, Entry(6))
      << "the first five are gone, oldest first";
}

TEST(JournalLog, TheFlagIsWhatStopsAHostWritingOnEveryCitation) {
  journal_state state;
  state.note_seen(Entry(3), 8, 29, 20, 15);
  ASSERT_TRUE(state.seen_changed());
  state.set_seen_changed(false);

  EXPECT_TRUE(state.mark_seen_read(Entry(3)));
  EXPECT_TRUE(state.seen_changed()) << "reading it is a change";
  state.set_seen_changed(false);

  EXPECT_TRUE(state.mark_seen_read(Entry(3)));
  EXPECT_FALSE(state.seen_changed())
      << "reading what was already read changes nothing";
}

TEST(JournalLog, AResetMachineHasBeenToldNothing) {
  journal_state state;
  state.note_seen(Entry(3), 8, 29, 20, 15);
  state.clear();
  EXPECT_TRUE(state.seen().empty());
  EXPECT_FALSE(state.seen_changed());
}

TEST(JournalLog, ACitationGoesIntoItWithTheMachinesOwnClock) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.host.holds = Entry(12);
  r.host.text = "The twelfth entry.";
  ASSERT_TRUE(r.pc().set_wall_time(wall_time{
      .year = 2026, .month = 8, .day = 30, .hour = 22, .minute = 19}));

  r.program_draws("journal entry 12");
  r.poll();

  ASSERT_EQ(r.reader().seen().size(), 1u);
  const journal_seen_row& row = r.reader().seen().front();
  EXPECT_EQ(row.what, Entry(12));
  EXPECT_EQ(row.month, 8);
  EXPECT_EQ(row.day, 30);
  EXPECT_EQ(row.hour, 22);
  EXPECT_EQ(row.minute, 19);
  EXPECT_FALSE(row.read)
      << "a citation logs it and opens nothing, so nothing has read it (#346)";
}

TEST(JournalLog, EverythingOneMessageNamesGoesOnTheList) {
  // The city hall, as the real program prints it (#232): a sentence, and
  // then the proclamations it cites appended to it as a second message
  // box call with the flag clear. All four go on the list, in the order
  // the game said them, and every one of them carries its `*` because a
  // citation opens nothing (#346).
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.host.holds = Proclamation(64);
  r.host.text = "The sixty-fourth.";

  r.program_draws(
      "Proclamations are posted on the walls, in your journal you note ");
  r.poll();
  EXPECT_TRUE(r.reader().seen().empty())
      << "a sentence about proclamations names none";
  EXPECT_FALSE(r.reader().reader_open());

  r.program_draws_more("Proclamations LXIV, LXXVIII, CIX, and LIX.");
  r.poll();
  ASSERT_EQ(r.reader().seen().size(), 4u);
  const std::span<const journal_seen_row> seen = r.reader().seen();
  EXPECT_EQ(seen[0].what, Proclamation(64));
  EXPECT_EQ(seen[1].what, Proclamation(78));
  EXPECT_EQ(seen[2].what, Proclamation(109));
  EXPECT_EQ(seen[3].what, Proclamation(59));
  for (const journal_seen_row& row : seen) {
    EXPECT_FALSE(row.read) << "nothing has been read; the player has been told";
  }
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.host.calls, 0u);
}

TEST(JournalLog, ANewMessageIsNotReadAgainstTheOneBeforeIt) {
  // The flag the box is told to clear itself with is the program's own
  // message boundary. Without it a number that opens one message would be
  // read against a word left over from the last (#232).
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.host.holds = Entry(7);
  r.host.text = "The seventh.";

  r.program_draws("You read the notice board. Entry");
  r.poll();
  EXPECT_TRUE(r.reader().seen().empty()) << "no number yet";

  r.program_draws("7 gold pieces are missing.");
  r.poll();
  EXPECT_TRUE(r.reader().seen().empty())
      << "a new message, so the word before it is not this number's";

  // The same two strings, the second continuing the first, are one
  // citation.
  r.program_draws("You read the notice board. Entry");
  r.program_draws_more("7.");
  r.poll();
  ASSERT_EQ(r.reader().seen().size(), 1u);
  EXPECT_EQ(r.reader().seen()[0].what, Entry(7));
}

TEST(JournalLog, TheLogIsObservationAndNotMachineState) {
  // The same three terms the automap's exploration is held to.
  rig r;
  const state_hashes before = hash_state(r.pc());

  r.reader().note_seen(Entry(12), 8, 30, 22, 19);
  r.reader().note_seen(Tale(4), 8, 30, 22, 20);
  ASSERT_EQ(r.reader().seen().size(), 2u);

  EXPECT_EQ(before, hash_state(r.pc()));
}

TEST(JournalLog, AWholeCitationLeavesTheMachineWhereItFoundIt) {
  // **What #346 bought.** A citation used to open the entry, which put a
  // panel on the screen with nobody having asked - the enhancement, and
  // a real difference in a real run. It writes a line and draws nothing
  // now, so the run a citation happened in is the run with the seam off.
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.host.holds = Entry(12);
  r.host.text = "The twelfth entry.";
  r.program_draws("in your journal you note entry 12");
  ASSERT_EQ(r.reader().seen().size(), 1u);

  rig plain;
  plain.attach_video();
  plain.adventuring();
  plain.program_draws("in your journal you note entry 12");
  EXPECT_EQ(hash_state(r.pc()), hash_state(plain.pc()));
}

// ---------------------------------------------------------------------------
// The journal's own screen (M5-E4b, #222)
// ---------------------------------------------------------------------------

/// A listing of `rows` lines, open on the adventuring screen. Twenty-five
/// of them is two screenfuls of twenty and a short second one, which is
/// the shape #318 and #319 are about.
void a_listing_of(rig& r, unsigned rows) {
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.drawing_routines();
  r.put_bar(bar_area, area_words);
  for (unsigned nth = 1; nth <= rows; ++nth) {
    r.reader().note_seen(Entry(static_cast<std::uint16_t>(nth)), 8, 29, 20, 15);
  }
  r.one_bar_pass(area_before, area_after, 'N');
}

/// Which screenful of the log is on the screen: the cursor's own page,
/// which is how the seam derives it (#319).
[[nodiscard]] std::size_t listing_page(const rig& r) {
  return r.reader().list_cursor() / 20U;
}

/// A key, and then the paint it starts, let run to the end of itself.
///
/// **The batch is why this is one helper and not two calls.** Anything
/// that changes what is on this screen queues a batch of calls into the
/// program (`seam.h`), and no further arrival reaches the seam until that
/// batch has been driven - so a test that pressed two keys in a row
/// without running them measured one of them.
void press(rig& r, std::uint16_t key) {
  r.type(key);
  r.poll();
  r.run_the_calls();
  for (unsigned pass = 0; pass < 8 && !r.reader().on_screen(); ++pass) {
    r.poll();
    r.run_the_calls();
  }
}

// ---------------------------------------------------------------------------
// The mouse (#709)
// ---------------------------------------------------------------------------

/// A machine with a mouse and the log up, with `cited` entries on it.
struct clicking : rig {
  explicit clicking(unsigned cited) {
    a_screen_with_the_bar_live(*this);
    pc().pointer().plug(true);
    for (unsigned i = 1; i <= cited; ++i) {
      reader().note_seen(Entry(static_cast<std::uint16_t>(i)), 8, 29, 20, 15);
    }
    one_bar_pass(area_before, area_after, 'N');
    bar_goes_out(area_before);
    settle();
  }

  /// Let the reader finish what it is drawing.
  void settle() const {
    for (unsigned pass = 0; pass < 8; ++pass) {
      poll();
      run_the_calls();
    }
  }

  /// A click on a character cell, and the pass that hears of it.
  void click(unsigned column, unsigned row,
             mouse_button button = mouse_button::left) const {
    pc().post_pointer((column * 8U) + 4U, (row * 8U) + 4U);
    pc().post_button(button, true);
    EXPECT_EQ(pc().pointer().buttons(), 0) << "the program saw a click";
    settle();
    pc().post_button(button, false);
  }
};

TEST(JournalMouse, ALineOfTheListingIsOpened) {
  const clicking r(5);
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.click(10, 3 + 2);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_EQ(r.reader().list_cursor(), 2u);
}

TEST(JournalMouse, TheWordsOfTheBarAreTheirLetters) {
  // Twenty-five lines are two screenfuls: NEXT EXIT, and then PREV EXIT.
  const clicking r(25);
  r.click(4, 24);
  EXPECT_EQ(r.reader().list_cursor(), 0u) << "the space between two words";
  r.click(3, 24);
  EXPECT_EQ(r.reader().list_cursor(), 20u) << "NEXT";
  r.click(0, 24);
  EXPECT_EQ(r.reader().list_cursor(), 0u) << "PREV";
  r.click(5, 24);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed) << "EXIT";
}

TEST(JournalMouse, TheRightButtonIsEscape) {
  const clicking r(2);
  r.click(10, 3);
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);
  r.click(10, 3, mouse_button::right);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.click(10, 3, mouse_button::right);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalMouse, AClickOnNothingIsTakenAndDoesNothing) {
  const clicking r(2);
  r.click(10, 12);  // below the last line
  r.click(30, 24);  // beside the last word, on a word of the party's bar
  r.click(0, 4);    // the frame
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.reader().list_cursor(), 0u);
}

TEST(JournalMouse, WithTheReaderDownAClickIsTheProgramsOwn) {
  const clicking r(2);
  r.type(key_escape);
  r.settle();
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::closed);
  r.pc().post_button(mouse_button::left, true);
  EXPECT_EQ(r.pc().pointer().buttons(), 1);
}

TEST(JournalMouse, SwitchedOffWithTheReaderUpTheButtonsGoBack) {
  const clicking r(2);
  ASSERT_TRUE(r.pc().pointer().claimed());
  ASSERT_EQ(r.pc().seams().disable("journal"), seam_reason::none);
  r.pc().step();
  EXPECT_FALSE(r.pc().pointer().claimed());
}

TEST(JournalMouse, OffAScreenWithARosterTheClicksAreTheProgramsAsTheKeysAre) {
  const clicking r(2);
  r.put_byte(rig::dgroup(), data_game_mode, mode_title);
  r.poll();
  EXPECT_FALSE(r.pc().pointer().claimed());
}

TEST(JournalList, NextAndPrevReplaceTheScreenfulAndStopAtTheEnds) {
  // #319: it slid a window one row at a time, which is the one thing on
  // this screen that could not have been in the program - every long list
  // the game draws itself is replaced. `NEXT` and `PREV` replace it.
  rig r;
  a_listing_of(r, 25);
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  ASSERT_EQ(listing_page(r), 0u) << "it opens on the newest";

  press(r, key_next);
  EXPECT_EQ(listing_page(r), 1u) << "a whole screenful on";
  EXPECT_EQ(r.reader().list_cursor(), 20u)
      << "and on the first row of it, not the row it was on";

  press(r, key_next);
  EXPECT_EQ(listing_page(r), 1u)
      << "the last screenful stops rather than wrapping";

  press(r, key_prev);
  EXPECT_EQ(r.reader().list_cursor(), 0u);
  press(r, key_prev);
  EXPECT_EQ(r.reader().list_cursor(), 0u) << "and so does the first";
}

TEST(JournalList, NextOntoAShortLastScreenfulLandsOnIt) {
  // Twenty-five rows: the second screenful holds five, so the row `NEXT`
  // asks for is past the end of the log. The move clamps to the log, and
  // the row it lands on is still on the screenful that was asked for.
  rig r;
  a_listing_of(r, 22);
  press(r, key_next);
  EXPECT_EQ(listing_page(r), 1u);
  EXPECT_LT(r.reader().list_cursor(), r.reader().seen().size())
      << "and never past the end of the log";
}

TEST(JournalList, TheStepKeysMoveWithinTheScreenfulAndNeverSlideIt) {
  // The cursor keys still step a row, and stepping one is not scrolling:
  // the screenful is the cursor's own page, so it is replaced when the
  // cursor crosses into the next one and never in between.
  rig r;
  a_listing_of(r, 25);
  for (unsigned nth = 0; nth < 19; ++nth) {
    press(r, key_step_down);
    ASSERT_EQ(listing_page(r), 0u)
        << "still the first screenful at row " << r.reader().list_cursor();
  }
  press(r, key_step_down);
  EXPECT_EQ(r.reader().list_cursor(), 20u);
  EXPECT_EQ(listing_page(r), 1u) << "and the twentieth step replaces it whole";
}

TEST(JournalList, TheLetterOfEachWordIsTakenInEitherCase) {
  // A word on a bar is chosen by its letter, and a player's keyboard
  // sends whichever case they typed (#317).
  for (const std::uint16_t key :
       {key_next, key_next_lower, key_prev, key_prev_lower}) {
    const bool forward = (key & 0xFFU) == 'N' || (key & 0xFFU) == 'n';
    rig r;
    a_listing_of(r, 25);
    ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
    if (!forward) {
      press(r, key_next);
      ASSERT_EQ(r.reader().list_cursor(), 20u);
    }
    press(r, key);
    EXPECT_EQ(r.reader().list_cursor(), forward ? 20u : 0u) << "key " << key;
    EXPECT_EQ(r.keys_waiting(), 0u) << "and none of them reaches the program";
  }
}

TEST(JournalList, BackspaceIsAScreenfulBackToo) {
  // It stepped `page()` on this screen, which is the *entry's* page number
  // and nothing on the listing reads it, so the key did nothing a player
  // could see. It is `PREV` now.
  rig r;
  a_listing_of(r, 25);
  press(r, key_next);
  ASSERT_EQ(r.reader().list_cursor(), 20u);
  press(r, key_backspace);
  EXPECT_EQ(r.reader().list_cursor(), 0u);
}

TEST(JournalList, AWholeEditionIsThirteenScreenfulsAndNotTwentySix) {
  // #318's arithmetic, which is half of #319's reason for existing: the
  // log holds 256 rows since #301 raised it to hold a whole edition, so a
  // twenty-row screenful is thirteen of them where ten rows were
  // twenty-six.
  EXPECT_EQ(journal_log_rows, 256u);
  EXPECT_EQ((journal_log_rows + 19U) / 20U, 13u);
}

TEST(JournalList, TheCursorStepsAndStopsAtTheEnds) {
  journal_state state;
  state.note_seen(Entry(3), 8, 29, 20, 15);
  state.note_seen(Tale(12), 8, 29, 21, 44);
  state.note_seen(Proclamation(109), 8, 29, 22, 19);
  EXPECT_EQ(state.list_cursor(), 0u) << "it opens on the newest";

  state.move_list_cursor(1);
  EXPECT_EQ(state.list_cursor(), 1u);
  state.move_list_cursor(-1);
  EXPECT_EQ(state.list_cursor(), 0u);

  // Stops rather than wraps, at both ends: a cursor that jumped from one
  // to the other would lose a player holding a key down.
  state.move_list_cursor(-1);
  EXPECT_EQ(state.list_cursor(), 0u);
  state.move_list_cursor(9);
  EXPECT_EQ(state.list_cursor(), 2u);
  state.move_list_cursor(9);
  EXPECT_EQ(state.list_cursor(), 2u);
}

TEST(JournalList, ACursorPastTheEndOfAShrunkenLogIsStillOnIt) {
  journal_state state;
  state.note_seen(Entry(3), 8, 29, 20, 15);
  state.note_seen(Tale(12), 8, 29, 21, 44);
  state.move_list_cursor(1);
  ASSERT_EQ(state.list_cursor(), 1u);

  state.clear_seen();
  EXPECT_EQ(state.list_cursor(), 0u) << "an empty log has nowhere to point";
}

TEST(JournalList, AMovementKeyWithTheJournalDownIsThePartys) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();

  r.type(key_step_down);
  r.poll();
  EXPECT_EQ(r.keys_waiting(), 1u)
      << "with nothing up, the keys that move the party are the program's";
}

TEST(JournalList, AMovementKeyWithTheListUpStepsTheList) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.reader().note_seen(Entry(3), 8, 29, 20, 15);
  r.reader().note_seen(Tale(12), 8, 29, 21, 44);

  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);

  r.type(key_step_down);
  r.poll();
  EXPECT_EQ(r.keys_waiting(), 0u)
      << "and this seam's while the list is the thing on the screen";
  EXPECT_EQ(r.reader().list_cursor(), 1u);
}

TEST(JournalList, ReturnOpensTheLineItIsPointingAt) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);
  r.host.holds = Tale(12);
  r.host.text = "A tale.";
  r.reader().note_seen(Entry(3), 8, 29, 20, 15);
  r.reader().note_seen(Tale(12), 8, 29, 21, 44);

  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  ASSERT_EQ(r.reader().seen().front().what, Tale(12));

  r.type(key_return);
  r.poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_EQ(r.host.asked, journal_open_argument(Tale(12)))
      << "the line the cursor was on, not the number the prompt held";
  EXPECT_TRUE(r.reader().seen().front().read)
      << "opening it is what takes the star off";
}

TEST(JournalList, ReturnOnAnEmptyListOpensNothing) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);

  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.type(key_return);
  r.poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.host.calls, 0u);
}

TEST(JournalList, EscapeLeavesIt) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.put_bar(bar_area, area_words);

  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.type(key_escape);
  r.poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalList, TheLetterOnItsOwnBottomRowLeavesIt) {
  // The screen says `EXIT`, and the letter of a word on a bar is how this
  // game leaves every screen it has. Without this the only way out was a
  // key nothing on the screen named, and `E` reached the program's own
  // bar underneath and encamped instead.
  for (const std::uint16_t key :
       {std::uint16_t{0x1245}, std::uint16_t{0x1265}}) {
    rig r;
    r.attach_video();
    r.attach_host();
    r.enable();
    r.adventuring();
    r.put_bar(bar_area, area_words);

    r.one_bar_pass(area_before, area_after, 'N');
    ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
    r.type(key);
    r.poll();
    EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed)
        << "either case of the letter the screen names";
  }
}

TEST(JournalList, NoKeyAtAllReachesTheProgramWhileItIsUp) {
  // The list covers the program's own screen and the program's own command
  // bar goes on being live underneath it, so a key this seam left alone
  // chose a command, or walked the party, where nobody could see it - and
  // the program then drew its bar and its status line back over the
  // journal to prove it. Nothing gets past.
  // `S`earch, `C`ast, `V`iew, the left arrow that turns the party, and the
  // space the bar routine ends on - a fresh machine each, because what one
  // key does to a screen is not what this is asking.
  for (const std::uint16_t key :
       {std::uint16_t{0x1F73}, std::uint16_t{0x2E43}, std::uint16_t{0x2F56},
        std::uint16_t{0x4B00}, std::uint16_t{0x3920}}) {
    rig r;
    r.attach_video();
    r.attach_host();
    r.enable();
    r.adventuring();
    r.put_bar(bar_area, area_words);

    r.one_bar_pass(area_before, area_after, 'N');
    ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);

    r.type(key);
    r.poll();
    EXPECT_EQ(r.keys_waiting(), 0u) << "key " << key;
    EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing)
        << "and none of them is a way out either: key " << key;
  }
}

TEST(JournalList, ThePaintIsStartedAgainWheneverWhatItShowsChanges) {
  // It is drawn over several arrivals, so "how far have I got" has to go
  // back to nothing when the thing being drawn is no longer the same.
  journal_state state;
  state.note_seen(Entry(3), 8, 29, 20, 15);
  state.note_seen(Tale(12), 8, 29, 21, 44);
  state.set_screen_drawn(5);
  state.move_list_cursor(1);
  EXPECT_EQ(state.screen_drawn(), 0u);
}

TEST(JournalScreenPage, TheBarRoutineBeingLiveIsWhatSaysAScreenMayBeTaken) {
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  EXPECT_FALSE(r.reader().bar_live()) << "a fresh machine is in no loop";

  for (const auto& [before, after] : {std::pair{area_before, area_after},
                                      std::pair{view_before, view_after}}) {
    r.bar_goes_out(before);
    EXPECT_TRUE(r.reader().bar_live()) << "the bar is out at " << before;
    r.stand_in_adventure(after, ' ');
    r.put_byte(rig::dgroup(), static_cast<std::uint16_t>(0x0600 - 0x04), 0);
    r.box->step();
    EXPECT_FALSE(r.reader().bar_live()) << "and back at " << after;
  }
}

TEST(JournalScreenPage, AResetMachineIsInNobodysLoop) {
  rig r;
  r.attach_host();
  r.enable();
  r.put_bar(bar_area, area_words);
  r.bar_goes_out(area_before);
  ASSERT_TRUE(r.reader().bar_live());
  r.reader().clear();
  EXPECT_FALSE(r.reader().bar_live())
      << "bar_live is observation and goes with the rest of it";
}

TEST(JournalScreenPage, ReturnOnAListingRowOpensTheEntryOnTheWholeScreen) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "One short line.";
  r.reader().note_seen(Entry(12), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.bar_goes_out(area_before);
  r.poll();
  r.run_the_calls();
  ASSERT_TRUE(r.reader().on_screen()) << "the listing is up";
  const unsigned listing_frames = r.word_of(frame_calls);

  r.type(key_return);
  r.poll();
  r.run_the_calls();

  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_TRUE(r.reader().page_from_list());
  EXPECT_EQ(r.word_of(redraw_calls), 0u)
      << "the page takes the screen the listing was holding; nothing is "
         "composed back on the way in";
  EXPECT_GT(r.word_of(frame_calls), listing_frames)
      << "and the program's own frame drawer is what draws it";
  EXPECT_EQ(r.word_of(frame_left_seen), screen_left);
  EXPECT_EQ(r.word_of(frame_top_seen), screen_top);
  EXPECT_EQ(r.word_of(frame_right_seen), screen_right);
  EXPECT_EQ(r.word_of(frame_bottom_seen), screen_bottom);
  EXPECT_EQ(r.word_of(frame_colour_seen), page_title_colour);
  EXPECT_EQ(r.pascal_at(
                static_cast<std::uint16_t>(r.word_of(frame_title_segment_seen)),
                static_cast<std::uint16_t>(r.word_of(frame_title_offset_seen))),
            "ENTRY 12")
      << "titled with the section and its number, in this file's own words";
}

TEST(JournalScreenPage, ThePageClearsTheBoxBeforeItsFrameGoesOn) {
  // The listing and a page both paint into the same box, as many of its
  // twenty rows as each of them has, under titles of different lengths.
  // Anything left standing would
  // be read as part of whichever came second (#298's class of defect), so
  // the interior is cleared first — every page, not once per open.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "One short line.";
  r.reader().note_seen(Entry(12), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  r.poll();
  r.run_the_calls();

  EXPECT_EQ(r.word_of(clear_left_seen), screen_left);
  EXPECT_EQ(r.word_of(clear_top_seen), screen_top);
  EXPECT_EQ(r.word_of(clear_right_seen), screen_right);
  EXPECT_EQ(r.word_of(clear_bottom_seen), screen_bottom);
  EXPECT_EQ(r.word_of(clears_before_frame_seen), r.word_of(clear_calls))
      << "the clear is queued before the frame that goes over it";
}

TEST(JournalScreenPage, TheBodyIsTheProgramsOwnLettering) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "One short line.";
  r.reader().note_seen(Entry(12), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  r.poll();
  r.run_the_calls();

  EXPECT_EQ(r.word_of(first_row_seen), screen_first_row);
  EXPECT_EQ(r.word_of(first_column_seen), screen_left);
  EXPECT_EQ(r.word_of(first_colour_seen), page_body_colour);
  EXPECT_EQ(
      r.pascal_at(
          static_cast<std::uint16_t>(r.word_of(first_string_segment_seen)),
          static_cast<std::uint16_t>(r.word_of(first_string_offset_seen))),
      "One short line.")
      << "the entry's own text, wrapped and handed to the program";

  // And the way out, on the screen's own last row, spanning it — because
  // clearing the command bar it covers is the footer's second job.
  EXPECT_EQ(r.word_of(bar_row_seen), screen_footer_row);
  EXPECT_EQ(r.word_of(bar_column_seen), 0u);
  EXPECT_EQ(r.word_of(bar_colour_seen), bar_word_colour)
      << "the words in the game's own green, with the initials over them in "
         "the bright: the pair every bar in this game wears (#330)";
  const std::string footer = r.pascal_at(
      static_cast<std::uint16_t>(r.word_of(bar_string_segment_seen)),
      static_cast<std::uint16_t>(r.word_of(bar_string_offset_seen)));
  EXPECT_EQ(footer.size(), 40u) << "padded across the bar it covers";
  EXPECT_NE(footer.find("EXIT"), std::string::npos)
      << "a full screen covers the bar, so it has to name a way out (#317)";
  EXPECT_EQ(footer.find("NEXT"), std::string::npos)
      << "one page has no screenful after it (#342)";
  EXPECT_EQ(footer.find("PREV"), std::string::npos)
      << "and none before it either";
  EXPECT_EQ(footer.find("F1"), std::string::npos)
      << "and it names words rather than keys, like every bar in this game";

  // The last string of the screen is the last of the three initials, on
  // the bar's own row, in the bright - over the `E` of `EXIT`, which is
  // also the *first* of them here: a one-page entry has no `NEXT` or
  // `PREV` in front of it to close up over (#342).
  EXPECT_EQ(r.word_of(last_row_seen), screen_footer_row);
  EXPECT_EQ(r.word_of(last_column_seen), 0u);
  EXPECT_EQ(r.word_of(last_colour_seen), bar_key_colour);
  EXPECT_EQ(r.pascal_at(
                static_cast<std::uint16_t>(r.word_of(last_string_segment_seen)),
                static_cast<std::uint16_t>(r.word_of(last_string_offset_seen))),
            "E");
}

TEST(JournalScreenPage, TheBarIsFlushLeftAndSpacedOne) {
  // #329: it read ` NEXT   PREV   EXIT`, indented one and spaced three,
  // where every bar this program draws starts at column zero and puts one
  // space between its commands — so it did not line up with the bar it
  // covers and did not read as a bar this game drew. A first page of two
  // still has two words to space (`PREV` is the one #342 drops here), so
  // it is what exercises the spacing rule now.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  std::string text;
  for (int word = 0; word < 120; ++word) {
    text += "aaaaaaaaa ";  // four to a screen row: thirty rows, two pages
  }
  r.host.text = text;
  r.reader().note_seen(Entry(12), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  r.poll();
  r.run_the_calls();
  ASSERT_EQ(r.reader().page_count(), 2u);
  ASSERT_EQ(r.reader().page(), 0u);

  const std::string bar = r.pascal_at(
      static_cast<std::uint16_t>(r.word_of(bar_string_segment_seen)),
      static_cast<std::uint16_t>(r.word_of(bar_string_offset_seen)));
  EXPECT_EQ(bar.substr(0, 9), "NEXT EXIT")
      << "flush from column zero, one space between, closed up over the "
         "`PREV` a first page has no use for (#329, #342)";
  EXPECT_EQ(bar.size(), 40u)
      << "and still the whole row, because the padding is the clear of the "
         "adventuring bar underneath";
}

TEST(JournalScreenPage, TheBarIsFourCallsAndTwoColours) {
  // #330: one call is one colour, so the line goes down in the green and
  // an initial goes over it in the bright for every word the bar carries
  // — at the columns the words themselves put them at. A one-page entry's
  // bar carries one word (#342), so this is two calls, not four.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "One short line.";
  r.reader().note_seen(Entry(12), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  const unsigned before = r.word_of(string_calls);
  r.poll();
  r.run_the_calls();

  EXPECT_EQ(r.word_of(string_calls) - before, 3u)
      << "one line of the entry, then the bar's line and its one initial";
  EXPECT_EQ(r.word_of(bar_colour_seen), bar_word_colour) << "the green line";
  EXPECT_EQ(r.word_of(last_colour_seen), bar_key_colour)
      << "and the initial over it";
}

TEST(JournalScreenPage, AMiddlePageKeepsAllThreeWords) {
  // The same rule, read the other way round: a middle page of three has a
  // screenful on both sides of it, so `NEXT`, `PREV` and `EXIT` are all
  // live and the bar looks exactly as it always did (#341, #342).
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  std::string text;
  for (int word = 0; word < 180; ++word) {
    text += "aaaaaaaaa ";  // four to a screen row: forty-five rows, three
                           // pages
  }
  r.host.text = text;
  r.reader().note_seen(Entry(12), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  r.poll();
  r.run_the_calls();
  ASSERT_EQ(r.reader().page_count(), 3u);
  ASSERT_EQ(r.reader().page(), 0u);

  press(r, key_next);
  ASSERT_EQ(r.reader().page(), 1u) << "the middle page";

  const std::string bar = r.pascal_at(
      static_cast<std::uint16_t>(r.word_of(bar_string_segment_seen)),
      static_cast<std::uint16_t>(r.word_of(bar_string_offset_seen)));
  EXPECT_EQ(bar.substr(0, 14), "NEXT PREV EXIT")
      << "a screenful on both sides of this one keeps every word";
  EXPECT_NE(bar.find("2/3"), std::string::npos);
}

/// Paint a full-screen shape to the end of it, however many passes that
/// takes: twenty rows is four of them and a batch holds one (#318).
void until_it_settles(rig& r) {
  for (unsigned pass = 0; pass < 8 && !r.reader().on_screen(); ++pass) {
    r.poll();
    r.run_the_calls();
  }
}

TEST(JournalScreenPage, TheListingFillsTheBoxItIsDrawnIn) {
  // #318: it drew ten rows into a twenty-row box, on a reason that
  // belonged to the version of it that painted in one batch. The box's
  // body bounds it now and `list_rows_per_pass` bounds a batch, so twenty
  // rows is four passes rather than a bigger batch.
  rig r;
  a_screen_with_the_bar_live(r);
  for (unsigned nth = 1; nth <= 25U; ++nth) {
    r.reader().note_seen(Entry(static_cast<std::uint16_t>(nth)), 8, 29, 20, 15);
  }

  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.bar_goes_out(area_before);
  until_it_settles(r);
  ASSERT_TRUE(r.reader().on_screen()) << "the listing settles";

  EXPECT_EQ(r.word_of(string_calls), 23u)
      << "twenty rows of the log, then the bar's line and the two initials "
         "of `NEXT EXIT` - the first of a log's two pages has no `PREV` "
         "(#330, #341, #342)";
  EXPECT_EQ(r.word_of(last_row_seen), screen_footer_row)
      << "the bar last, on the screen's own last row";
}

TEST(JournalScreenPage, AGiveBackAtTheBlockingReadIsAnsweredByItsOwnKeystroke) {
  // The way out of the log lands at the poll on some frames and at the
  // read on others, and the read's answer (`key_ignored`) was posted *in
  // addition* to whatever the claim itself had posted. A give-back posts
  // the space that makes the menu-bar routine return; the ignorable key
  // behind it was one keystroke too many, because the program's read
  // routine drains its buffer after the key it takes and acts on the last
  // one - so the space was thrown away, the screen came back and the bar
  // did not (#325). Exactly one keystroke answers the read, and it is the
  // give-back's own.
  for (const std::uint16_t key : {key_exit, key_escape}) {
    rig r;
    a_screen_with_the_bar_live(r);
    r.one_bar_pass(area_before, area_after, 'N');
    r.bar_goes_out(area_before);
    until_it_settles(r);
    ASSERT_TRUE(r.reader().on_screen()) << "key " << key;

    r.type(key);
    r.stand_on(r.point(1));
    r.pc().step();
    ASSERT_EQ(r.reader().reader(), journal_reader_mode::closed)
        << "key " << key;
    ASSERT_EQ(r.keys_waiting(), 1u)
        << "one keystroke answers the read, not two: key " << key;
    const std::uint16_t head =
        r.word_at(bda::segment, bda::keyboard_buffer_head);
    EXPECT_EQ(r.word_at(bda::segment, head), key_space)
        << "and it is the space the bar routine returns on: key " << key;
  }
}

TEST(JournalScreenPage, TheListingCarriesTheSameBar) {
  // One bar on both full-screen shapes, because on both of them the three
  // words mean the same three things - the next screenful, the one before
  // it, and the way out (#317).
  rig r;
  a_screen_with_the_bar_live(r);
  for (unsigned nth = 1; nth <= 25U; ++nth) {
    r.reader().note_seen(Entry(static_cast<std::uint16_t>(nth)), 8, 29, 20, 15);
  }

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  until_it_settles(r);
  ASSERT_TRUE(r.reader().on_screen());

  EXPECT_EQ(r.word_of(bar_column_seen), 0u);
  const std::string bar = r.pascal_at(
      static_cast<std::uint16_t>(r.word_of(bar_string_segment_seen)),
      static_cast<std::uint16_t>(r.word_of(bar_string_offset_seen)));
  EXPECT_EQ(bar.size(), 40u) << "padded across the bar it covers";
  EXPECT_EQ(bar.substr(0, 9), "NEXT EXIT")
      << "flush left and spaced one, like the program's own bars (#329) - "
         "and closed up over `PREV`, which the first of two pages has no "
         "use for (#341, #342)";
  EXPECT_NE(bar.find("1/2"), std::string::npos)
      << "and which screenful of the log this is";
  EXPECT_EQ(bar.find("F1"), std::string::npos)
      << "and never a key this program has not asked anybody to press";
}

TEST(JournalScreenPage, AnEmptyLogsBarIsExitAlone) {
  // #341: a run that has cited nothing draws one page of one, and one
  // page of one has nowhere either side of it to go to - so the bar this
  // screen carries has already dropped `NEXT` and `PREV` by the rule
  // #342 states for a page of many, rather than needing a rule of its
  // own for a page of one.
  rig r;
  a_screen_with_the_bar_live(r);
  ASSERT_EQ(r.reader().seen().size(), 0u) << "a fresh rig has cited nothing";

  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.bar_goes_out(area_before);
  r.poll();
  r.run_the_calls();
  ASSERT_TRUE(r.reader().on_screen()) << "one page of nothing is one pass";

  EXPECT_EQ(
      r.pascal_at(
          static_cast<std::uint16_t>(r.word_of(first_string_segment_seen)),
          static_cast<std::uint16_t>(r.word_of(first_string_offset_seen))),
      "THE GAME HAS NOT SENT YOU HERE YET.");

  EXPECT_EQ(r.word_of(bar_row_seen), screen_footer_row);
  EXPECT_EQ(r.word_of(bar_column_seen), 0u);
  const std::string bar = r.pascal_at(
      static_cast<std::uint16_t>(r.word_of(bar_string_segment_seen)),
      static_cast<std::uint16_t>(r.word_of(bar_string_offset_seen)));
  EXPECT_EQ(bar.substr(0, 4), "EXIT") << "the one command left";
  EXPECT_EQ(bar.find("NEXT"), std::string::npos)
      << "there is nowhere to go forward to";
  EXPECT_EQ(bar.find("PREV"), std::string::npos) << "nor back";
  EXPECT_EQ(bar.find('/'), std::string::npos)
      << "and one page of one carries no n/m either";

  EXPECT_EQ(r.word_of(last_row_seen), screen_footer_row);
  EXPECT_EQ(r.word_of(last_column_seen), 0u)
      << "the one initial, over the `E` that now sits at column zero";
  EXPECT_EQ(r.pascal_at(
                static_cast<std::uint16_t>(r.word_of(last_string_segment_seen)),
                static_cast<std::uint16_t>(r.word_of(last_string_offset_seen))),
            "E");
}

TEST(JournalScreenPage, NextAndPrevTurnAnEntrysPagesAndStopAtTheEnds) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  std::string text;
  for (int word = 0; word < 120; ++word) {
    text += "aaaaaaaaa ";  // four to a screen row: thirty rows, two pages
  }
  r.host.text = text;
  r.reader().note_seen(Entry(12), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  r.poll();
  r.run_the_calls();
  ASSERT_EQ(r.reader().page_count(), 2u);
  ASSERT_EQ(r.reader().page(), 0u);

  press(r, key_next);
  EXPECT_EQ(r.reader().page(), 1u);
  press(r, key_next);
  EXPECT_EQ(r.reader().page(), 1u) << "the last page stops rather than wraps";
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing)
      << "and never quietly becomes the way out";

  press(r, key_prev);
  EXPECT_EQ(r.reader().page(), 0u) << "PREV is new: there was no way back";
  press(r, key_prev);
  EXPECT_EQ(r.reader().page(), 0u);
}

TEST(JournalScreenPage, ItIsWrappedThirtyEightWideAndTwentyDeep) {
  // One shape, and these are its two numbers (#346).
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  std::string text;
  for (int word = 0; word < 120; ++word) {
    text += "aaaaaaaaa ";  // nine letters and a space: three to a screen row
  }
  r.host.text = text;

  an_open_page(r, Entry(12));

  // 120 words, three to a row at thirty-eight columns (a fourth would
  // want thirty-nine), twenty rows to a page: forty rows, so two pages.
  EXPECT_EQ(r.reader().page_count(), 2u);
  EXPECT_EQ(screen_columns, 38);
  EXPECT_EQ(screen_rows, 20);
  EXPECT_EQ(r.row_drawn(screen_first_row), "aaaaaaaaa aaaaaaaaa aaaaaaaaa");
}

TEST(JournalScreenPage, LeavingItGoesBackToTheListingRatherThanOut) {
  // What a person paging through several entries needs.
  for (const std::uint16_t key : {key_escape, key_exit}) {
    rig r;
    a_screen_with_the_bar_live(r);
    r.host.holds = Entry(12);
    r.host.text = "One short line.";
    r.reader().note_seen(Entry(3), 8, 29, 20, 15);
    r.reader().note_seen(Entry(12), 8, 29, 21, 44);
    r.reader().move_list_cursor(1);

    r.one_bar_pass(area_before, area_after, 'N');
    r.bar_goes_out(area_before);
    ASSERT_EQ(r.reader().list_cursor(), 1u);
    r.type(key_return);
    r.poll();
    r.run_the_calls();
    ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);
    ASSERT_EQ(r.reader().page_count(), 1u);

    const unsigned framed = r.word_of(frame_calls);
    r.type(key);
    r.poll();
    r.run_the_calls();
    EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing)
        << "key " << key;
    EXPECT_EQ(r.reader().list_cursor(), 1u) << "and the cursor is where it was";
    EXPECT_EQ(r.word_of(redraw_calls), 0u)
        << "nothing is composed back: the same screen is still taken";
    EXPECT_GT(r.word_of(frame_calls), framed)
        << "the listing is drawn again, from the top";
    EXPECT_EQ(
        r.pascal_at(
            static_cast<std::uint16_t>(r.word_of(frame_title_segment_seen)),
            static_cast<std::uint16_t>(r.word_of(frame_title_offset_seen))),
        "ADVENTURER'S JOURNAL");
  }
}

TEST(JournalScreenPage, LeavingItHalfPaintedStillGivesTheScreenBack) {
  // A full screen is painted over successive arrivals, and a driven run
  // measured a twenty-row page taking about 230 frames to settle (#305),
  // so a player pressing Escape while it goes up is not an edge case.
  // Until `close_reader()` read the paint's progress as well as its
  // completion, that Escape closed the reader and left a half-drawn
  // screen standing with nothing coming to repaint it - seen on the
  // glass, not reasoned about.
  rig r;
  a_screen_with_the_bar_live(r);
  // A screenful of rows, which is four passes of five.
  for (unsigned nth = 1; nth <= 20; ++nth) {
    r.reader().note_seen(Entry(static_cast<std::uint16_t>(nth)), 8, 29, 20, 15);
  }

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.poll();
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  ASSERT_FALSE(r.reader().on_screen()) << "the paint has not finished";
  ASSERT_NE(r.reader().screen_drawn(), 0u) << "and it has started";

  r.type(key_escape);
  r.run_the_calls();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.word_of(redraw_calls), 1u)
      << "what is on the glass is given back, finished or not";
}

TEST(JournalScreenPage, ACitationOpensNoPageAtAllWithTheBarLive) {
  // The panel a citation used to open is gone with the citation's page
  // (#346), and nothing takes its place: the log is where a cited entry
  // is found.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "One short line.";
  r.bar_goes_out(area_before);
  ASSERT_TRUE(r.reader().bar_live());

  r.program_draws("entry 12");
  r.adventuring();
  r.poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
  r.run_the_calls();
  EXPECT_EQ(r.word_of(frame_calls), 0u);
  EXPECT_EQ(r.word_of(string_calls), 0u) << "not a word was drawn";
}

TEST(JournalScreenPage, NoKeyAtAllReachesTheProgramWhileOneIsUp) {
  // The listing's rule, for the listing's reason: the party's own bar
  // routine is live under a full-screen page — that is *why* it is one —
  // so a key this seam left alone would pick a command on a screen nobody
  // can see, and the loop would paint its bar back over the page (#230).
  for (const std::uint16_t key :
       {std::uint16_t{0x1F73}, std::uint16_t{0x2E43}, std::uint16_t{0x2F56},
        std::uint16_t{0x4B00}, std::uint16_t{0x3920}, key_return}) {
    rig r;
    a_screen_with_the_bar_live(r);
    r.host.holds = Entry(12);
    r.host.text = "One short line.";
    r.reader().note_seen(Entry(12), 8, 29, 20, 15);

    r.one_bar_pass(area_before, area_after, 'N');
    r.bar_goes_out(area_before);
    r.type(key_return);
    r.poll();
    r.run_the_calls();
    ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);

    r.type(key);
    r.poll();
    EXPECT_EQ(r.keys_waiting(), 0u) << "key " << key;
    EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing)
        << "and none of them is a way out either: key " << key;
  }
}

TEST(JournalScreenPage, TheMapDoesNotDrawOverIt) {
  // `seam_table.cpp` runs the automap before the journal, so at the two
  // shared key points the map's handler sees Tab first and takes it. It
  // toggles its own panel and draws nothing while the reader is open —
  // which is the listing's behaviour and now the page's, because the page
  // covers the map's pixels too.
  rig r;
  a_screen_with_the_bar_live(r);
  ASSERT_EQ(r.box->seams().enable("automap"), seam_reason::none);
  r.host.holds = Entry(12);
  r.host.text = "One short line.";
  r.reader().note_seen(Entry(12), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  r.poll();
  r.run_the_calls();
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);
  const std::uint32_t signature = r.reader().drawn_signature();

  r.type(key_tab);
  r.poll();
  r.run_the_calls();
  EXPECT_EQ(r.keys_waiting(), 0u) << "the map takes its own key";
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_EQ(r.reader().drawn_signature(), signature)
      << "and nothing repainted the page";
}

/// The map's own bookkeeping, and the panel it is still owed.
///
/// #332, found on a display: Tab, `Notes`, `EXIT` — and the map was gone
/// with the automap still believing it was on the screen, so the next Tab
/// was spent *closing* a panel nobody could see and the one after it
/// brought the map back.
///
/// The cause is in `seam.h` rather than in either seam: while a batch of
/// calls into the program is running the engine offers **no points at
/// all**, so the automap's own clear-region and roster-drawn points
/// cannot see a single pixel of a give-back made through the program's
/// own routines. Its `panel_covered()` never moved, its drawn signature
/// never moved, and the panel's pixels went anyway.
///
/// The automap seam is deliberately **off** here: what is under test is
/// the give-back's end of the bargain, and an automap handler at the
/// shared key point would be answering a command bar it has not watched
/// go up. The two seams together are driven in
/// `tests/visual/rdr-map-back.leg`.
TEST(JournalScreenPage, TheGiveBackTellsTheMapItsPanelWasPaintedOver) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "One short line.";

  // A map on the screen, as the automap seam leaves it: the player asked
  // for the panel, it has been drawn, and it was drawn from something.
  automap_state& map = r.pc().automap();
  map.set_panel_open(true);
  map.set_panel_on_screen(true);
  map.set_drawn_signature(0x0BADF00D);

  // The listing rather than a page, because that is the one that leaves
  // through the composer: a page opened from a listing row goes back to
  // the listing and gives nothing back (#305).
  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  r.poll();
  r.run_the_calls();

  r.type(key_escape);
  r.poll();
  r.run_the_calls();
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::closed);
  ASSERT_EQ(r.word_of(redraw_calls), 1u) << "the screen was composed back";

  EXPECT_TRUE(map.panel_open())
      << "the player asked for the panel and never un-asked";
  EXPECT_FALSE(map.panel_on_screen())
      << "and the composer painted over every pixel of it";
  EXPECT_EQ(map.drawn_signature(), 0u)
      << "so the next arrival draws rather than comparing a signature";
}

// ---------------------------------------------------------------------------
// What the reader can draw (M5-E4c, #219)
// ---------------------------------------------------------------------------
//
// Every non-ASCII character below is written as its own bytes rather than
// as a character in this file, because what is being tested is what
// happens to *bytes* - and a test whose meaning depended on this file's
// encoding would be testing the wrong thing.

/// `journal_drawable` over a buffer big enough for anything these cases
/// hand it, as a string.
[[nodiscard]] std::string Drawable(std::string_view text) {
  std::array<char, 256> into{};
  const journal_drawn out = journal_drawable(text, into);
  EXPECT_TRUE(out.complete);
  return {into.data(), out.written};
}

TEST(JournalDrawable, PlainTextIsItself) {
  EXPECT_EQ(Drawable("A ROUGHLY DRAWN CLOTH MAP."),
            "A ROUGHLY DRAWN CLOTH MAP.");
  EXPECT_EQ(Drawable("two\nlines"), "two\nlines")
      << "the layout above reads newlines, so they survive";
}

TEST(JournalDrawable, TheQuotationMarksAnEngineActuallyProduces) {
  // Two hundred and twenty-two of the two hundred and twenty-nine
  // non-ASCII characters in a real ingestion are these four.
  EXPECT_EQ(Drawable("\xE2\x80\x98Tale 4"), "'Tale 4");
  EXPECT_EQ(Drawable("\xE2\x80\x99"), "'");
  EXPECT_EQ(Drawable("\xE2\x80\x9CI am Yarash!\xE2\x80\x9D"),
            "\"I am Yarash!\"");
}

TEST(JournalDrawable, DashesAndAnEllipsis) {
  EXPECT_EQ(Drawable("a \xE2\x80\x94 b"), "a - b");
  EXPECT_EQ(Drawable("a \xE2\x80\x93 b"), "a - b");
  EXPECT_EQ(Drawable("and so\xE2\x80\xA6"), "and so...")
      << "three stops, because that is what it reads as";
}

TEST(JournalDrawable, ABarIsTheLetterAnEngineReadItFor) {
  // A sans face draws a capital I as one upright stroke and an engine
  // reads one standing alone as a bar, which the panel would draw as the
  // glyph at its value modulo sixty-four: `<` (#670). The words are this
  // test's own.
  EXPECT_EQ(Drawable("| WAS THERE"), "I WAS THERE");
  EXPECT_EQ(Drawable("AND | SAW IT. |'LL SAY SO"), "AND I SAW IT. I'LL SAY SO");
  EXPECT_EQ(Drawable("|").size(), 1u);
}

TEST(JournalDrawable, OneGlyphOutOfOneCodePoint) {
  // The whole bug: three bytes of UTF-8 drew as three glyphs, so an entry
  // opening with a curly quote opened with three pieces of furniture.
  EXPECT_EQ(Drawable("\xE2\x80\x98").size(), 1u);
  EXPECT_EQ(Drawable("\xE2\x80\x9C").size(), 1u);
  EXPECT_EQ(Drawable("\xC2\xAE").size(), 1u);
}

TEST(JournalDrawable, WhatHasNoGlyphLooksLikeIt) {
  // The other seven characters a real ingestion produced are misreads of
  // something, and a reader is better told than shown nothing.
  EXPECT_EQ(Drawable("\xC2\xAE"), "?");
  EXPECT_EQ(Drawable("\xE2\x84\xA2"), "?");
  EXPECT_EQ(Drawable("\xE4\xB8\x80"), "?");
  EXPECT_EQ(Drawable("a\xC2\xA2"
                     "b"),
            "a?b")
      << "and never silently dropped";
}

TEST(JournalDrawable, ControlCharactersBecomeSpaces) {
  EXPECT_EQ(Drawable("a\tb"), "a b");
  EXPECT_EQ(Drawable("a\rb"), "a b");
}

TEST(JournalDrawable, IllFormedBytesAreSubstitutedAndAlwaysAdvance) {
  // A store is a file a person may edit, so it may not be valid UTF-8 at
  // all. Every one of these consumes exactly one byte, so no input can
  // make the loop stand still.
  EXPECT_EQ(Drawable("a\x80"
                     "b"),
            "a?b")
      << "a stray continuation byte";
  EXPECT_EQ(Drawable("a\xC3"), "a?") << "a sequence that runs off the end";
  EXPECT_EQ(Drawable("a\xE2\x28\xA1"
                     "b"),
            "a?(?b")
      << "a continuation byte that is not one";
  EXPECT_EQ(Drawable("\xFF\xFE"), "??");
}

TEST(JournalDrawable, ItStopsOnAFullBufferRatherThanHalfACharacter) {
  std::array<char, 4> into{};
  const journal_drawn out = journal_drawable("ab\xE2\x80\xA6", into);
  EXPECT_EQ(std::string(into.data(), out.written), "ab")
      << "an ellipsis is three and two were left, so it did not go in";
  EXPECT_FALSE(out.complete);
}

TEST(JournalDelivery, APageArrivesAsSomethingThePanelCanDraw) {
  journal_state state;
  state.ask(Entry(4));
  state.deliver(
      "\xE2\x80\x98"
      "A roughly drawn cloth map.\xE2\x80\x99");
  EXPECT_EQ(state.delivery(), journal_delivery::ready);
  EXPECT_EQ(state.text(), "'A roughly drawn cloth map.'");
  EXPECT_FALSE(state.truncated());
}

TEST(JournalDelivery, ALongPageIsNoLongerCutThroughACharacter) {
  journal_state state;
  // Fill the buffer to one byte short, then hand it something that draws
  // as three: it has to be left out whole rather than half written.
  //
  // An ellipsis rather than a dash, because a dash *is* one byte once it
  // has been made drawable - which is the point of doing this here, and
  // was the first version of this test being wrong about its own subject.
  std::string page(journal_page_bytes - 1, 'x');
  page += "\xE2\x80\xA6";
  state.ask(Entry(4));
  state.deliver(page);
  EXPECT_EQ(state.text().size(), journal_page_bytes - 1);
  EXPECT_TRUE(state.truncated());
  for (const char ch : state.text()) {
    ASSERT_EQ(ch, 'x');
  }
}

// ---------------------------------------------------------------------------
// The entries that are pictures (#328)
// ---------------------------------------------------------------------------
//
// Nothing here is a picture of anything: the "drawings" below are
// rectangles of one level, or a couple of pixels this file writes, chosen
// so that what reaches the panel says which level it came from. What is
// checked is the packing, the paging and the two places a picture lands -
// never what a map looks like, which is a thing only a person on a
// display can say (`docs/journal.md` 11.2).

TEST(JournalArt, TheArgumentCarriesTheCitationAndWhichPicture) {
  // The pair `journal_open` already carries, with the picture's own
  // number in the byte above it - which is free, because a kind is three
  // values and a number is sixteen bits.
  const std::uint32_t packed = journal_art_argument(Tale(4), 2);
  EXPECT_EQ(journal_art_citation(packed), Tale(4));
  EXPECT_EQ(journal_art_which(packed), 2u);
  EXPECT_EQ(journal_art_argument(Entry(12), 0),
            journal_open_argument(Entry(12)))
      << "picture zero of an entry is the entry's own argument";
  EXPECT_EQ(journal_art_citation(journal_art_argument(Proclamation(214), 7)),
            Proclamation(214));
}

TEST(JournalArt, APictureIsUnpackedFourToAByteLeftmostFirst) {
  journal_state state;
  // Five wide, so a row is two bytes and the second carries one pixel and
  // three of padding: the tail is the case a reader walking bytes gets
  // wrong, and ink is level *zero*, so padding that stayed zero would be
  // a bright edge down the right of every picture.
  const std::array<std::uint8_t, 10> levels{0, 1, 2, 3, 0,  //
                                            3, 2, 1, 0, 3};
  const std::vector<std::uint8_t> packed = pack_picture(5, 2, levels);
  ASSERT_EQ(packed.size(), 4u);
  state.ask(Entry(4));
  state.deliver_art(5, 2, packed, 1);
  ASSERT_TRUE(state.art_ready());
  EXPECT_EQ(state.art_width(), 5u);
  EXPECT_EQ(state.art_height(), 2u);
  EXPECT_EQ(state.art_count(), 1u);
  for (unsigned y = 0; y < 2; ++y) {
    for (unsigned x = 0; x < 5; ++x) {
      EXPECT_EQ(state.art_level_at(x, y), levels[(y * 5U) + x])
          << "at " << x << "," << y;
    }
  }
  EXPECT_EQ(state.art_level_at(5, 0), journal_art_paper)
      << "outside the picture is paper, which is what a margin wants";
  EXPECT_EQ(state.art_level_at(0, 2), journal_art_paper);
}

TEST(JournalArt, APictureThatDoesNotDescribeItselfIsNotTaken) {
  // A store is a text file a person may edit and a build may be older
  // than the one that wrote it, so the shape and the bytes are held
  // against each other rather than trusted.
  journal_state state;
  state.ask(Entry(4));
  const std::vector<std::uint8_t> short_of_it(3, 0);
  state.deliver_art(5, 2, short_of_it, 1);
  EXPECT_FALSE(state.art_ready());
  EXPECT_EQ(state.art_count(), 1u) << "the count is still the host's answer";

  state.deliver_art(journal_art_width + 1U, 2,
                    std::vector<std::uint8_t>(std::size_t{2} * 77, 0), 1);
  EXPECT_FALSE(state.art_ready()) << "wider than the reader's own box";
  state.deliver_art(0, 0, {}, 1);
  EXPECT_FALSE(state.art_ready());
}

TEST(JournalArt, AskingForAnEntryDropsThePictureBeforeIt) {
  // A page of the new entry must never draw the old one's art while a
  // callout for its own is on the way.
  journal_state state;
  const std::array<std::uint8_t, 4> ink{0, 0, 0, 0};
  state.ask(Entry(4));
  state.deliver_art(4, 1, pack_picture(4, 1, ink), 1);
  ASSERT_TRUE(state.art_ready());
  state.ask(Entry(5));
  EXPECT_FALSE(state.art_ready());
  EXPECT_EQ(state.art_count(), 0u);
  EXPECT_EQ(state.art_level_at(0, 0), journal_art_paper);
}

/// Where a picture of `width` by `height` lands on the screen: centred in
/// the box's interior, which is 304x160 at (8, 24).
[[nodiscard]] std::pair<unsigned, unsigned> picture_at(unsigned width,
                                                       unsigned height) {
  return {8U + ((304U - width) / 2U), 24U + ((160U - height) / 2U)};
}

TEST(JournalArt, TheCountIsAskedForWhenAnEntryIsOpened) {
  // The count is half of how many pages the entry has, and the bar of the
  // first page says `1/2` - so it is asked for beside the text rather
  // than at the first page turn.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "A caption.";
  r.host.art.push_back(flat_picture(16, 16, journal_art_ink));

  an_open_page(r, Entry(12));
  EXPECT_EQ(r.host.art_calls, 1u);
  EXPECT_EQ(r.host.art_asked, journal_art_argument(Entry(12), 0));
  EXPECT_EQ(r.reader().art_count(), 1u);
  EXPECT_EQ(r.reader().page_count(), 2u)
      << "one page of caption and one of drawing";
  const std::string bar = r.pascal_at(
      static_cast<std::uint16_t>(r.word_of(bar_string_segment_seen)),
      static_cast<std::uint16_t>(r.word_of(bar_string_offset_seen)));
  EXPECT_NE(bar.find("1/2"), std::string::npos);
}

TEST(JournalArt, AnEntryThatIsProseCostsOneCalloutAndHoldsNothing) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(12);
  r.host.text = "A short line.";

  an_open_page(r, Entry(12));
  EXPECT_EQ(r.host.art_calls, 1u);
  EXPECT_EQ(r.reader().art_count(), 0u);
  EXPECT_FALSE(r.reader().art_ready());
  EXPECT_EQ(r.reader().page_count(), 1u);
  const std::string bar = r.pascal_at(
      static_cast<std::uint16_t>(r.word_of(bar_string_segment_seen)),
      static_cast<std::uint16_t>(r.word_of(bar_string_offset_seen)));
  EXPECT_EQ(bar.find('/'), std::string::npos)
      << "no page counter, because there is one page";
}

TEST(JournalArt, ThePictureIsThePageAfterTheText) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(4);
  r.host.text = "A roughly drawn cloth map.";
  // Eight by eight of solid ink, whole, in the brightest index the ramp
  // has, centred in the box's interior.
  r.host.art.push_back(flat_picture(8, 8, journal_art_ink));

  an_open_page(r, Entry(4));
  ASSERT_EQ(r.reader().page_count(), 2u);
  EXPECT_EQ(r.row_drawn(screen_first_row), "A roughly drawn cloth map.")
      << "page one is still the caption";

  r.type(key_next);
  r.poll();
  r.run_the_calls();
  EXPECT_EQ(r.reader().page(), 1u);
  EXPECT_EQ(r.pascal_at(
                static_cast<std::uint16_t>(r.word_of(frame_title_segment_seen)),
                static_cast<std::uint16_t>(r.word_of(frame_title_offset_seen))),
            "ENTRY 4")
      << "a picture page is still a page of the entry";

  const auto [left, top] = picture_at(8, 8);
  for (unsigned y = 0; y < 8; ++y) {
    for (unsigned x = 0; x < 8; ++x) {
      EXPECT_EQ(r.screen_pixel(left + x, top + y), 15u) << x << "," << y;
    }
  }
  EXPECT_EQ(r.screen_pixel(left - 1U, top), 0u) << "and paper is the ground";

  // On the last page `NEXT` stops rather than closing (#317).
  r.type(key_next);
  r.poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_EQ(r.reader().page(), 1u);
}

TEST(JournalArt, AnEntryWithNoTextAtAllStillShowsItsPicture) {
  // A drawing has no words in it, so a picture is reduced whether or not
  // an OCR engine was installed (`docs/journal.md` 11.4). A reader that
  // made the refusal the whole entry would show `NOTHING WAS READ` over a
  // picture it was holding.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(4);
  r.host.text = "";
  r.host.art.push_back(flat_picture(8, 8, journal_art_ink));

  an_open_page(r, Entry(4));
  ASSERT_EQ(r.reader().delivery(), journal_delivery::no_text);
  ASSERT_EQ(r.reader().page_count(), 2u);
  EXPECT_EQ(r.row_drawn(screen_first_row + 8), "NOTHING WAS READ");

  r.type(key_next);
  r.poll();
  r.run_the_calls();
  const auto [left, top] = picture_at(8, 8);
  EXPECT_EQ(r.screen_pixel(left, top), 15u);
}

TEST(JournalArt, AnAtlasIsThreePagesAndEachIsFetchedAsItIsReached) {
  // The pieces of one entry's art are separate pictures and not one
  // picture in pieces, so the reader turns a page between them - and one
  // crosses at a time, because the buffer is the whole box packed.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(37);
  r.host.text = "Three maps.";
  r.host.art.push_back(flat_picture(8, 8, 0));
  r.host.art.push_back(flat_picture(8, 8, 1));
  r.host.art.push_back(flat_picture(8, 8, 2));

  an_open_page(r, Entry(37));
  ASSERT_EQ(r.reader().page_count(), 4u);
  EXPECT_EQ(r.host.art_calls, 1u) << "the open asked for the first";

  const auto [left, top] = picture_at(8, 8);
  const std::array<std::uint8_t, 3> expected{15, 7, 8};
  for (unsigned nth = 0; nth < 3; ++nth) {
    r.type(key_next);
    r.poll();
    r.run_the_calls();
    ASSERT_EQ(r.reader().page(), nth + 1U);
    EXPECT_EQ(r.reader().art_nth(), nth);
    EXPECT_EQ(r.host.art_asked,
              journal_art_argument(Entry(37), static_cast<std::uint8_t>(nth)));
    EXPECT_EQ(r.screen_pixel(left, top), expected[nth]) << "picture " << nth;
  }
  EXPECT_EQ(r.host.art_calls, 3u)
      << "the first came with the entry; the two after it were fetched as "
         "they were reached";

  // And walking back does not fetch again what is already held.
  const unsigned fetched = r.host.art_calls;
  r.type(key_backspace);
  r.poll();
  EXPECT_EQ(r.reader().page(), 2u);
  EXPECT_EQ(r.host.art_calls, fetched + 1u)
      << "one back is a picture this buffer is not holding";
  r.poll();
  EXPECT_EQ(r.host.art_calls, fetched + 1u)
      << "and standing on it costs nothing more";
}

TEST(JournalArt, APictureTheHostWillNotHandOverSaysSo) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(4);
  r.host.text = "A caption.";
  r.host.art.push_back(flat_picture(8, 8, journal_art_ink));
  r.host.withholds = true;

  an_open_page(r, Entry(4));
  ASSERT_EQ(r.reader().art_count(), 1u);
  ASSERT_FALSE(r.reader().art_ready());
  r.forget_the_rows();
  r.type(key_next);
  r.poll();
  r.run_the_calls();
  EXPECT_EQ(r.row_drawn(screen_first_row + 8), "THE PICTURE");
  EXPECT_EQ(r.row_drawn(screen_first_row + 9), "IS NOT HERE");

  // **And it is asked for once.** The fetch asks whether a callout for
  // this picture has come back, not whether one is held - which is the
  // difference between one callout and one per arrival at the program's
  // own polling rate, for as long as the page is up.
  const unsigned asked = r.host.art_calls;
  r.poll(20);
  EXPECT_EQ(r.host.art_calls, asked);
}

TEST(JournalArt, APageNumberThatOutlivedItsEntryLandsOnTheLastPage) {
  // The count comes from a host, and a host that answered a count and
  // then stopped answering would leave the reader on a page nothing can
  // draw.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(4);
  r.host.text = "A caption.";
  r.host.art.push_back(flat_picture(8, 8, journal_art_ink));

  an_open_page(r, Entry(4));
  r.type(key_next);
  r.poll();
  r.run_the_calls();
  ASSERT_EQ(r.reader().page(), 1u);

  r.host.art.clear();
  r.reader().refuse_art(0);
  // Two arrivals: the first draws what there is now and works the page
  // count out, the second puts the page number inside it. The clamp is
  // against what a render measured rather than against a fresh count,
  // because counting means walking the whole entry and this point fires
  // tens of times a frame.
  r.poll();
  r.run_the_calls();
  r.poll();
  r.run_the_calls();
  EXPECT_EQ(r.reader().page(), 0u) << "the last page there is";
  EXPECT_EQ(r.reader().page_count(), 1u);
}

TEST(JournalArtScreen, AFullScreenPictureGoesOnAfterTheProgramsOwnFrame) {
  // A handler's own writes land the instant it runs and a call into the
  // program lands when the batch does, so a picture drawn beside the
  // frame would go under the frame it was drawn beside. It is drawn on
  // the arrival after - the program painting first and the seam after,
  // which is #303's ordering one screen up.
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(4);
  r.host.text = "A roughly drawn cloth map.";
  // Sixteen wide and eight deep of solid ink, which is two whole bytes of
  // a plane and no partial one.
  r.host.art.push_back(flat_picture(16, 8, journal_art_ink));
  r.reader().note_seen(Entry(4), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  r.poll();
  r.run_the_calls();
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);
  ASSERT_EQ(r.reader().page_count(), 2u);

  // Centred in the box's interior, which is 304x160 at (8, 24).
  const unsigned left = 8U + ((304U - 16U) / 2U);
  const unsigned top = 24U + ((160U - 8U) / 2U);

  r.type(key_next);
  r.poll();
  ASSERT_EQ(r.reader().page(), 1u);
  EXPECT_EQ(r.screen_pixel(left, top), 0u)
      << "nothing of the picture is written in the arrival that queued the "
         "frame: it would go under it";

  r.run_the_calls();
  EXPECT_TRUE(r.reader().on_screen());
  const unsigned framed = r.word_of(frame_calls);
  r.poll();
  EXPECT_EQ(r.word_of(frame_calls), framed)
      << "and the picture, once on, is not asked for again";

  for (unsigned y = 0; y < 8; ++y) {
    for (unsigned x = 0; x < 16; ++x) {
      EXPECT_EQ(r.screen_pixel(left + x, top + y), 15u) << x << "," << y;
    }
  }
  EXPECT_EQ(r.screen_pixel(left - 1U, top), 0u)
      << "and nothing outside it was written";
}

TEST(JournalArtScreen, ThePicturesPageCarriesTheSameBar) {
  rig r;
  a_screen_with_the_bar_live(r);
  r.host.holds = Entry(4);
  r.host.text = "A roughly drawn cloth map.";
  r.host.art.push_back(flat_picture(16, 8, journal_art_ink));
  r.reader().note_seen(Entry(4), 8, 29, 20, 15);

  r.one_bar_pass(area_before, area_after, 'N');
  r.bar_goes_out(area_before);
  r.type(key_return);
  r.poll();
  r.run_the_calls();
  r.type(key_next);
  r.poll();
  r.run_the_calls();

  EXPECT_EQ(r.word_of(bar_row_seen), screen_footer_row);
  const std::string bar = r.pascal_at(
      static_cast<std::uint16_t>(r.word_of(bar_string_segment_seen)),
      static_cast<std::uint16_t>(r.word_of(bar_string_offset_seen)));
  EXPECT_EQ(bar.substr(0, 9), "PREV EXIT")
      << "the last of two pages has no `NEXT`, and `EXIT` closes up over "
         "it (#342)";
  EXPECT_NE(bar.find("2/2"), std::string::npos)
      << "the page counter counts the pictures too";
}

// ---------------------------------------------------------------------------
// The reader's bars answer the bar keys (#471, #473)
// ---------------------------------------------------------------------------
//
// The reader draws bars of its own, so the program's menu-bar routine never
// sees a key pressed at them and the seam's point there cannot answer them.
// With `modern-controls` on the reader steps its own highlight on Left and
// Right and takes the highlighted command on Return, and draws that command
// as a yellow block, its key letter a white one.

constexpr std::uint16_t key_left = 0x4B00;
constexpr std::uint16_t key_right = 0x4D00;
constexpr std::uint8_t colour_yellow = 0x0E;

/// The lit word is drawn as blocks (#483): the mark in the high half of the
/// colour word is what has `select-yellow` invert it, and the program's
/// string routine reads the low byte only.
constexpr unsigned selection_mark = 0x8000;
constexpr unsigned lit_key = bar_key_colour | selection_mark;
constexpr unsigned lit_yellow = colour_yellow | selection_mark;

void with_modern_controls(rig& r) {
  ASSERT_EQ(r.pc().seams().enable("modern-controls"), seam_reason::none);
}

/// An entry of `pages` pages, open on its first.
void a_paged_entry(rig& r, unsigned pages) {
  r.host.holds = Entry(12);
  std::string text;
  for (unsigned word = 0; word < 60U * pages; ++word) {
    text += "aaaaaaaaa ";  // four to a screen row: twenty rows to a screen
  }
  r.host.text = text;
  an_open_page(r, Entry(12));
  until_it_settles(r);
  ASSERT_EQ(r.reader().page_count(), pages);
  ASSERT_EQ(r.reader().page(), 0u);
}

/// A key at the reader, and what it starts, run out.
void press_and_settle(rig& r, std::uint16_t key) {
  r.forget_the_bar();
  press(r, key);
  until_it_settles(r);
}

using calls = std::vector<rig::bar_call>;

TEST(JournalBarKeys, WithTheSeamOffLeftAndReturnAreTheReadersAndNothingIsLit) {
  rig r;
  a_screen_with_the_bar_live(r);
  a_paged_entry(r, 3);
  r.forget_the_bar();
  r.type(key_left);
  r.poll();
  r.run_the_calls();
  r.type(key_return);
  r.poll();
  r.run_the_calls();
  EXPECT_EQ(r.reader().page(), 0u) << "Return on a page was dropped, as ever";
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_TRUE(r.bar_calls().empty())
      << "and nothing was drawn, so no highlight was";
}

TEST(JournalBarKeys, AFirstDrawWithTheSeamOnLightsTheFirstWord) {
  rig r;
  a_screen_with_the_bar_live(r);
  with_modern_controls(r);
  r.forget_the_bar();
  a_paged_entry(r, 3);
  EXPECT_EQ(r.reader().bar_word(), 0u);
  const calls drawn = r.bar_calls();
  ASSERT_FALSE(drawn.empty());
  // `NEXT EXIT`: the line, then `NEXT` in the bright end to end, then the
  // initial of the word that is not lit.
  EXPECT_EQ(drawn.back(), (rig::bar_call{bar_key_colour, 5U}));
  EXPECT_NE(std::ranges::find(drawn, rig::bar_call{lit_key, 0U}), drawn.end());
}

TEST(JournalBarKeys, LeftAndRightStepTheHighlightAndWrapAtBothEnds) {
  rig r;
  a_screen_with_the_bar_live(r);
  with_modern_controls(r);
  a_paged_entry(r, 3);  // `NEXT EXIT`, on the first of three
  ASSERT_EQ(r.reader().bar_word(), 0u);

  press_and_settle(r, key_right);
  EXPECT_EQ(r.reader().bar_word(), 2u) << "`EXIT`";
  EXPECT_EQ(r.bar_calls(), (calls{{bar_word_colour, 0},
                                  {bar_key_colour, 0},
                                  {lit_key, 5},
                                  {lit_yellow, 6}}))
      << "the line, `NEXT`'s initial, then `EXIT` in the bright end to end "
         "and its tail yellow over that: the bar and nothing else was drawn "
         "again";
  press_and_settle(r, key_right);
  EXPECT_EQ(r.reader().bar_word(), 0u) << "wrapped";
  press_and_settle(r, key_left);
  EXPECT_EQ(r.reader().bar_word(), 2u) << "and back";
  EXPECT_EQ(r.reader().page(), 0u) << "stepping takes nothing";
}

TEST(JournalBarKeys, ReturnTakesTheHighlightedCommand) {
  rig r;
  a_screen_with_the_bar_live(r);
  with_modern_controls(r);
  a_paged_entry(r, 3);

  press_and_settle(r, key_return);
  EXPECT_EQ(r.reader().page(), 1u) << "`NEXT`";
  press_and_settle(r, key_return);
  EXPECT_EQ(r.reader().page(), 2u);
  EXPECT_EQ(r.reader().bar_word(), 1u)
      << "the last page has no `NEXT`, so the highlight is on the first word "
         "it does have, `PREV`";
  press_and_settle(r, key_return);
  EXPECT_EQ(r.reader().page(), 1u) << "`PREV`";
  press_and_settle(r, key_right);
  press_and_settle(r, key_return);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing)
      << "`EXIT` goes back to the listing the page was opened from";
}

TEST(JournalBarKeys, EscapeStillClosesIt) {
  rig r;
  a_screen_with_the_bar_live(r);
  with_modern_controls(r);
  a_paged_entry(r, 2);
  press_and_settle(r, key_escape);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing)
      << "a page goes back to the listing it was opened from, as ever";
  press_and_settle(r, key_escape);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalBarKeys, TheEmptyPagesLoneExitTakesReturn) {
  // No journal behind the entry: the page says so and its bar is `EXIT`.
  rig r;
  a_screen_with_the_bar_live(r);
  with_modern_controls(r);
  r.host.empty = true;
  an_open_page(r, Tale(19));
  until_it_settles(r);
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::showing);
  EXPECT_EQ(r.reader().bar_word(), 0u);

  press_and_settle(r, key_return);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
}

TEST(JournalBarKeys, AnEmptyListingsReturnClosesIt) {
  rig r;
  r.attach_video();
  r.attach_host();
  r.enable();
  r.adventuring();
  r.drawing_routines();
  r.put_bar(bar_area, area_words);
  with_modern_controls(r);
  r.one_bar_pass(area_before, area_after, 'N');
  ASSERT_EQ(r.reader().reader(), journal_reader_mode::listing);
  until_it_settles(r);

  r.type(key_return);
  r.poll();
  r.run_the_calls();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed)
      << "Notes with no journal read: Return takes the lone `EXIT`";
}

TEST(JournalBarKeys, TheListingsReturnIsTheRowsUntilTheBarIsTakenUp) {
  rig r;
  a_listing_of(r, 25);
  with_modern_controls(r);
  until_it_settles(r);
  ASSERT_EQ(r.reader().list_cursor(), 0u);

  // Right lights the first word, and Return is its now: `NEXT` is the
  // next screenful, which lands on its first row.
  press_and_settle(r, key_right);
  EXPECT_TRUE(r.reader().bar_focus());
  press_and_settle(r, key_return);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.reader().list_cursor(), 20u);

  // Down gives Return back to the rows, and it opens the one it is on.
  press_and_settle(r, key_step_down);
  EXPECT_FALSE(r.reader().bar_focus());
  r.type(key_return);
  r.poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
}

TEST(JournalBarKeys, WithTheSeamOffTheListingsReturnIsAlwaysTheRows) {
  rig r;
  a_listing_of(r, 25);
  until_it_settles(r);
  r.type(key_right);
  r.poll();
  EXPECT_FALSE(r.reader().bar_focus()) << "Right was swallowed, as ever";
  r.type(key_return);
  r.poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::showing);
}

TEST(JournalBarKeys, TheHighlightIsAYellowBlockAndItsKeyAWhiteOne) {
  rig r;
  a_screen_with_the_bar_live(r);
  with_modern_controls(r);
  r.forget_the_bar();
  a_paged_entry(r, 3);             // `NEXT EXIT`, `NEXT` lit
  press_and_settle(r, key_left);   // on to `EXIT`
  press_and_settle(r, key_right);  // and back
  EXPECT_EQ(r.bar_calls(), (calls{{bar_word_colour, 0},
                                  {lit_key, 0},
                                  {lit_yellow, 1},
                                  {bar_key_colour, 5}}))
      << "the line, `NEXT` a white block and its tail a yellow one over it so "
         "that the key stays white, then the initial of the word that is not "
         "lit";
}

TEST(JournalBarKeys, ABarOfOneCommandIsLitLikeAnyOther) {
  // Nothing to select among, but `EXIT` is what Return takes: its key a
  // white block and its tail a yellow one, as the program's own bars of one
  // command are drawn (#483).
  rig r;
  a_screen_with_the_bar_live(r);
  with_modern_controls(r);
  a_paged_entry(r, 1);  // `EXIT` alone
  press_and_settle(r, key_right);
  EXPECT_EQ(r.bar_calls(),
            (calls{{bar_word_colour, 0}, {lit_key, 0}, {lit_yellow, 1}}));
}

// ---------------------------------------------------------------------------
// Curse of the Azure Bonds (#555)
// ---------------------------------------------------------------------------
//
// The citation watch on a second program, with that program's own facts
// (seam_journal.cpp, `curse_journal`): the message box alone, chosen by
// the digest the engine was told is running.

namespace curse {
constexpr std::uint16_t dgroup_paragraphs = 0xABE;
constexpr std::uint16_t message_box = 0x5178;
constexpr std::uint16_t box_frame_clear = 8;

/// The reader's facts on this program, restated (docs/seams.md §8.1): the
/// keyboard's two entries, the party's one bar and its call and return in
/// the adventuring loop's module, the loop's out-parameter, the roster's
/// return in its overlay, the game mode and the pushback slot, the
/// highlight, the outer frame, the string drawer, the region clear, and
/// the composer's stub entry.
constexpr std::uint16_t key_pending = 0x86EB;
constexpr std::uint16_t key_read = 0x86FD;
constexpr std::uint16_t bar = 0x03D8;
constexpr std::uint16_t bar_call = 0x0927;
constexpr std::uint16_t bar_return = 0x092C;
constexpr std::uint16_t out_flag_below_bp = 4;
constexpr std::uint16_t adventure_load_segment_at = 0x9A0;
constexpr std::uint32_t adventure_file_offset = 98348;
constexpr std::uint32_t summary_file_offset = 226981;
constexpr std::uint16_t roster_drawn = 0x092E;
constexpr std::uint16_t data_game_mode = 0x4FD3;
constexpr std::uint16_t data_key_pushback = 0x8CBF;
constexpr std::uint16_t data_bar_highlight = 0x72AE;
constexpr std::uint16_t outer_frame = 0x1330;
constexpr std::uint16_t draw_string = 0x5029;
constexpr std::uint16_t draw_string_cleans = 0x0C;
constexpr std::uint16_t clear_region = 0x17FD;
constexpr std::uint16_t composer_stub = 0x0ED0 + 0x00CF;

/// Where the stand-ins below keep what they were handed, in the data
/// segment: how many times each was entered, and for every string four
/// words: column, row, colour, background.
constexpr std::uint16_t frame_calls = 0x7000;
constexpr std::uint16_t clear_calls = 0x7002;
constexpr std::uint16_t composer_calls = 0x7004;
constexpr std::uint16_t string_calls = 0x7006;
constexpr std::uint16_t string_trace = 0x7800;
}  // namespace curse

[[nodiscard]] sha256_digest curse_digest() {
  sha256_digest digest;
  EXPECT_TRUE(parse_digest(
      "42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd",
      digest));
  return digest;
}

/// A machine told Curse is running, with the journal on and a host.
struct curse_rig : rig {
  curse_rig() {
    box->seams().loaded(curse_digest(), image_load_segment);
    enable();
    attach_host();
  }

  [[nodiscard]] static std::uint16_t curse_dgroup() noexcept {
    return static_cast<std::uint16_t>(image_load_segment +
                                      curse::dgroup_paragraphs);
  }

  /// The program prints `what` into its message box, its flag word
  /// `flag`: the low byte is what the routine reads, the high byte is
  /// whatever the caller's AH held.
  void curse_draws(std::string_view what, std::uint16_t flag,
                   std::uint16_t ds = curse_dgroup()) const {
    constexpr std::uint16_t sp = 0x0400;
    constexpr std::uint16_t where = 0x0100;
    const std::uint32_t address =
        cpu::physical_address(image_load_segment, curse::message_box);
    box->memory().ram()[address] = 0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = curse::message_box;
    r[cpu::sreg::ds] = ds;
    r[cpu::sreg::ss] = ds;
    r[cpu::reg16::sp] = sp;
    put_word(ds, static_cast<std::uint16_t>(sp + 4), where);
    put_word(ds, static_cast<std::uint16_t>(sp + 6), string_segment);
    put_word(ds, static_cast<std::uint16_t>(sp + curse::box_frame_clear), flag);
    put_byte(string_segment, where, static_cast<std::uint8_t>(what.size()));
    for (std::size_t i = 0; i < what.size(); ++i) {
      put_byte(string_segment, static_cast<std::uint16_t>(where + 1 + i),
               static_cast<std::uint8_t>(what[i]));
    }
    box->step();
  }
};

TEST(JournalOnCurse, IsAvailableWithTheReadersPointsAndTheWatch) {
  const curse_rig r;
  const seam_definition* journal = r.pc().seams().find("journal");
  ASSERT_NE(journal, nullptr);
  const std::span<const seam_point> mine = points_on(*journal, curse_digest());
  ASSERT_EQ(mine.size(), 8u)
      << "the keyboard's two, the watch, the two clears, the roster's "
         "return, and the one bar's call and return";
  EXPECT_NE(mine.data(), journal->points.data());
  EXPECT_EQ(mine[0].offset, curse::key_pending);
  EXPECT_EQ(mine[1].offset, curse::key_read);
  EXPECT_EQ(mine[2].offset, curse::message_box);
  EXPECT_EQ(mine[2].module.file, resident_image.file);
  EXPECT_EQ(mine[5].module.file_offset, curse::summary_file_offset);
  EXPECT_EQ(mine[5].offset, curse::roster_drawn);
  EXPECT_EQ(mine[6].module.file_offset, curse::adventure_file_offset);
  EXPECT_EQ(mine[6].offset, curse::bar_call);
  EXPECT_EQ(mine[7].module.file_offset, curse::adventure_file_offset);
  EXPECT_EQ(mine[7].offset, curse::bar_return);
}

TEST(JournalOnCurse, ACitationInTwoPiecesGoesOnTheLog) {
  // The script prints its sentence and then the number it cites, the
  // number with the flag clear: one message, one citation.
  const curse_rig r;
  r.curse_draws("THE INNKEEPER SAYS TO READ JOURNAL ENTRY ", 0x0001);
  EXPECT_TRUE(r.reader().seen().empty());
  r.curse_draws("31", 0x0000);
  ASSERT_EQ(r.reader().seen().size(), 1u);
  EXPECT_EQ(r.reader().seen().front().what, Entry(31));
  EXPECT_FALSE(r.reader().seen().front().read);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed)
      << "a citation opens nothing";
  EXPECT_EQ(r.host.calls, 0u);
}

TEST(JournalOnCurse, TheFlagIsAByteAndTheCallersHighByteIsNotRead) {
  // The caller pushes the flag as AL with AH left over, so a continuation
  // can arrive as a word of 0x0100. Read as a word it would look like a new
  // message and empty the window between the sentence and its number.
  const curse_rig r;
  r.curse_draws("READ JOURNAL ENTRY ", 0x0001);
  r.curse_draws("31", 0x0100);
  ASSERT_EQ(r.reader().seen().size(), 1u);
  EXPECT_EQ(r.reader().seen().front().what, Entry(31));
}

TEST(JournalOnCurse, ANewMessageStillEmptiesTheWindow) {
  const curse_rig r;
  r.curse_draws("READ JOURNAL ENTRY ", 0xFF01);
  r.curse_draws("31", 0xFF01);
  EXPECT_TRUE(r.reader().seen().empty())
      << "a number that begins a message of its own is nobody's citation";
}

TEST(JournalOnCurse, WatchingIsNotMachineState) {
  const curse_rig r;
  r.curse_draws("READ JOURNAL ENTRY ", 0x0001);
  r.curse_draws("31", 0x0000);
  ASSERT_EQ(r.reader().seen().size(), 1u);

  curse_rig plain;
  ASSERT_EQ(plain.pc().seams().disable("journal"), seam_reason::none);
  plain.curse_draws("READ JOURNAL ENTRY ", 0x0001);
  plain.curse_draws("31", 0x0000);
  EXPECT_TRUE(plain.reader().seen().empty());
  EXPECT_EQ(hash_state(r.pc()), hash_state(plain.pc()))
      << "the log is observation, and the watch writes nothing the machine "
         "holds";
}

TEST(JournalOnCurse, ADataSegmentThatIsNotTheProgramsIsDeclined) {
  // Pool of Radiance's data segment is not Curse's: the message box's
  // point, reached with DS anywhere else, reads nothing.
  const curse_rig r;
  r.curse_draws("READ JOURNAL ENTRY 31", 0x0001, rig::dgroup());
  EXPECT_TRUE(r.reader().seen().empty());
  r.curse_draws("READ JOURNAL ENTRY 31", 0x0001);
  EXPECT_EQ(r.reader().seen().size(), 1u);
}

// ---------------------------------------------------------------------------
// The reader on Curse of the Azure Bonds (#555)
// ---------------------------------------------------------------------------
//
// `Notes` on the party's one bar and the reader's screen, with that
// program's facts: one bar call, no frame drawer that takes a title (the
// fixed outer frame and a title line instead), a string drawer that takes
// a background colour, and the composer behind an overlay stub.

/// The program's drawing routines on Curse, as the least each can be:
/// the outer frame and the region clear count, the composer's stub
/// counts, and the string drawer keeps every call's column, row, colour
/// and background, from its own frame (the far return, then the string,
/// the background, the colour, the row and the column).
struct curse_reader_rig : curse_rig {
  static constexpr std::uint16_t adventure_segment = 0x6000;

  curse_reader_rig() {
    attach_video();
    const std::uint16_t ds = curse_dgroup();
    put_byte(ds, curse::data_game_mode, mode_adventure);
    put_byte(ds, curse::data_key_pushback, 0);
    counting_routine(curse::outer_frame, curse::frame_calls, 0);
    counting_routine(curse::clear_region, curse::clear_calls, 0x08);
    counting_routine(curse::composer_stub, curse::composer_calls, 0);
    string_stand_in();
    for (const std::uint16_t at :
         {curse::frame_calls, curse::clear_calls, curse::composer_calls,
          curse::string_calls}) {
      put_word(ds, at, 0);
    }
    put_curse_bar(area_words);
  }

  void string_stand_in() const {
    std::uint16_t put = curse::draw_string;
    emit_at(put, {0x55, 0x89, 0xE5});  // push bp; mov bp, sp
    emit_at(put, {0x8B, 0x1E});        // mov bx, [string_calls]
    emit_word_at(put, curse::string_calls);
    emit_at(put, {0xD1, 0xE3, 0xD1, 0xE3, 0xD1, 0xE3});  // eight a call
    constexpr std::array<std::uint8_t, 4> from{0x10, 0x0E, 0x0C, 0x0A};
    for (std::size_t nth = 0; nth < from.size(); ++nth) {
      emit_at(put, {0x8B, 0x46, from[nth], 0x89, 0x87});  // mov ax, [bp+from]
      emit_word_at(
          put, static_cast<std::uint16_t>(curse::string_trace + (nth * 2U)));
    }
    emit_at(put, {0xFF, 0x06});
    emit_word_at(put, curse::string_calls);
    emit_at(put, {0x5D, 0xCA});
    emit_word_at(put, curse::draw_string_cleans);
  }

  [[nodiscard]] unsigned curse_word(std::uint16_t offset) const {
    return word_at(curse_dgroup(), offset);
  }

  struct string_call {
    unsigned column;
    unsigned row;
    unsigned colour;
    unsigned background;
    [[nodiscard]] bool operator==(const string_call&) const = default;
  };
  [[nodiscard]] string_call nth_string(unsigned nth) const {
    const auto at =
        static_cast<std::uint16_t>(curse::string_trace + (nth * 8U));
    return {.column = curse_word(at),
            .row = curse_word(static_cast<std::uint16_t>(at + 2)),
            .colour = curse_word(static_cast<std::uint16_t>(at + 4)),
            .background = curse_word(static_cast<std::uint16_t>(at + 6))};
  }

  /// Stand in the adventuring loop's module, where the overlay manager
  /// says it is, with the loop's frame and AL as the routine left it.
  void stand_in_curse_adventure(std::uint16_t offset,
                                std::uint8_t al = 0) const {
    put_word(image_load_segment, curse::adventure_load_segment_at,
             adventure_segment);
    box->memory().ram()[cpu::physical_address(adventure_segment, offset)] =
        0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = adventure_segment;
    r.ip = offset;
    r[cpu::sreg::ds] = curse_dgroup();
    r[cpu::sreg::ss] = curse_dgroup();
    r[cpu::reg16::sp] = 0x0700;
    r[cpu::reg16::bp] = 0x0600;
    r.set(cpu::reg8::al, al);
  }

  void bar_out() const {
    stand_in_curse_adventure(curse::bar_call);
    box->step();
  }

  void bar_back(std::uint8_t letter, std::uint8_t out_flag = 0) const {
    stand_in_curse_adventure(curse::bar_return, letter);
    put_byte(curse_dgroup(),
             static_cast<std::uint16_t>(0x0600 - curse::out_flag_below_bp),
             out_flag);
    box->step();
  }

  [[nodiscard]] std::string curse_bar() const {
    const std::uint8_t length = byte_at(curse_dgroup(), curse::bar);
    std::string out;
    for (unsigned i = 1; i <= length; ++i) {
      out.push_back(static_cast<char>(
          byte_at(curse_dgroup(), static_cast<std::uint16_t>(curse::bar + i))));
    }
    return out;
  }

  void put_curse_bar(std::string_view text) const {
    put_byte(curse_dgroup(), curse::bar,
             static_cast<std::uint8_t>(text.size()));
    for (std::size_t i = 0; i < text.size(); ++i) {
      put_byte(curse_dgroup(), static_cast<std::uint16_t>(curse::bar + 1 + i),
               static_cast<std::uint8_t>(text[i]));
    }
  }

  /// The program asks whether a key is waiting, and whatever that queued
  /// runs.
  void curse_poll() const {
    box->memory()
        .ram()[cpu::physical_address(image_load_segment, curse::key_pending)] =
        0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = curse::key_pending;
    r[cpu::sreg::ds] = curse_dgroup();
    r[cpu::sreg::ss] = curse_dgroup();
    r[cpu::reg16::sp] = 0x0400;
    box->step();
    run_the_calls();
  }

  /// `Notes` chosen off the bar, and the routine back in its key loop.
  void open_the_log() const {
    bar_out();
    bar_back('N');
    bar_out();
  }

  void until_it_settles() const {
    for (unsigned pass = 0; pass < 8 && !reader().on_screen(); ++pass) {
      curse_poll();
    }
  }
};

TEST(JournalReaderOnCurse, NotesGoesOnTheOneBarAndComesOffAgain) {
  const curse_reader_rig r;
  r.bar_out();
  EXPECT_EQ(r.curse_bar(), std::string{area_words} + " Notes");
  r.bar_back('A');
  EXPECT_EQ(r.curse_bar(), area_words)
      << "outside the call that drew it the program's string is its own";
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalReaderOnCurse, ChoosingItOpensTheLogAndPutsTheHighlightBack) {
  const curse_reader_rig r;
  r.put_byte(curse_reader_rig::curse_dgroup(), curse::data_bar_highlight, 2);
  r.bar_out();
  // The routine sets the highlight to the group it matched: `Notes`, the
  // seventh, which the program's own bar does not have.
  r.put_byte(curse_reader_rig::curse_dgroup(), curse::data_bar_highlight, 7);
  r.bar_back('N');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
  EXPECT_EQ(
      r.byte_at(curse_reader_rig::curse_dgroup(), curse::data_bar_highlight), 2)
      << "what the routine was entered with";
}

TEST(JournalReaderOnCurse, AKeyTheRoutineHandledItselfIsNotTheCommand) {
  // The loop's out-parameter at BP-4 says the routine answered a key it
  // translated itself: an `N` in AL there is nobody's `Notes`.
  const curse_reader_rig r;
  r.bar_out();
  r.bar_back('N', 1);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalReaderOnCurse, TheBoxIsTheOuterFrameAndATitleLine) {
  const curse_reader_rig r;
  r.open_the_log();
  r.curse_poll();
  EXPECT_EQ(r.curse_word(curse::frame_calls), 1u)
      << "the program's fixed outer frame, which clears the box itself";
  EXPECT_EQ(r.curse_word(curse::clear_calls), 0u)
      << "so no region clear before it";
  ASSERT_GE(r.curse_word(curse::string_calls), 1u);
  // `ADVENTURER'S JOURNAL`, twenty characters, centred the way a titled
  // frame centres a title: (1 + 0x26 - 20) / 2.
  EXPECT_EQ(r.nth_string(0),
            (curse_reader_rig::string_call{.column = 9,
                                           .row = screen_top,
                                           .colour = bar_key_colour,
                                           .background = 0}));
}

TEST(JournalReaderOnCurse, EveryLineIsHandedABlackBackground) {
  const curse_reader_rig r;
  r.reader().note_seen(Entry(31), 1, 1, 0, 1);
  r.open_the_log();
  r.until_it_settles();
  ASSERT_TRUE(r.reader().on_screen());
  const unsigned strings = r.curse_word(curse::string_calls);
  ASSERT_EQ(strings, 4u)
      << "the title, the log's one row, the bar, its initial";
  EXPECT_EQ(r.nth_string(1).row, screen_first_row);
  EXPECT_EQ(r.nth_string(1).column, 1u);
  EXPECT_EQ(r.nth_string(2).row, screen_footer_row);
  EXPECT_EQ(r.nth_string(2).column, 0u);
  for (unsigned nth = 0; nth < strings; ++nth) {
    EXPECT_EQ(r.nth_string(nth).background, 0u) << "call " << nth;
  }
}

TEST(JournalReaderOnCurse, TheLogsCursorRowIsAWhiteBlockUnderModernControls) {
  // Curse's selection is its own highlight's white, not the baseline's
  // yellow (#555): the cursor row is white, marked a selection.
  const curse_reader_rig r;
  ASSERT_EQ(r.box->seams().enable("modern-controls"), seam_reason::none);
  r.reader().note_seen(Entry(31), 1, 1, 0, 1);
  r.open_the_log();
  r.until_it_settles();
  ASSERT_TRUE(r.reader().on_screen());
  ASSERT_GE(r.curse_word(curse::string_calls), 2u);
  EXPECT_EQ(r.nth_string(1).row, screen_first_row);
  EXPECT_EQ(r.nth_string(1).colour, 0x800Fu);
  EXPECT_EQ(r.nth_string(1).background, 0u);
}

TEST(JournalReaderOnCurse, ClosingIsTheComposersStubAndASpace) {
  const curse_reader_rig r;
  r.open_the_log();
  r.until_it_settles();
  ASSERT_TRUE(r.reader().on_screen());
  r.type(key_escape);
  r.curse_poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.curse_word(curse::composer_calls), 1u)
      << "called through its stub entry, at the stub's own paragraph";
  ASSERT_EQ(r.keys_waiting(), 1u);
  EXPECT_EQ(r.word_at(bda::segment,
                      r.word_at(bda::segment, bda::keyboard_buffer_head)),
            key_space);
}

TEST(JournalReaderOnCurse, NeverOpenedItDrawsNothing) {
  // On and `Notes` never chosen, the bar is the program's own again the
  // moment the routine returns, and nothing is drawn.
  const curse_reader_rig r;
  r.bar_out();
  r.bar_back('A');
  r.curse_poll();
  EXPECT_EQ(r.curse_bar(), area_words);
  EXPECT_EQ(r.curse_word(curse::frame_calls), 0u);
  EXPECT_EQ(r.curse_word(curse::string_calls), 0u);
  EXPECT_EQ(r.curse_word(curse::composer_calls), 0u);
}

// ---------------------------------------------------------------------------
// Secret of the Silver Blades (#609)
// ---------------------------------------------------------------------------
//
// The citation watch on a third program, with that program's facts
// (seam_journal.cpp, `secret_journal`).

namespace secret {
constexpr std::uint16_t dgroup_paragraphs = 0xDE2;
constexpr std::uint16_t message_box = 0x58B9;
constexpr std::uint16_t box_frame_clear = 8;
}  // namespace secret

[[nodiscard]] sha256_digest secret_digest() {
  sha256_digest digest;
  EXPECT_TRUE(parse_digest(
      "8b937984878ec72aa531335dd381a21bda67675408b5fd8e716a35ccd049999e",
      digest));
  return digest;
}

/// A machine told Secret of the Silver Blades is running, with the journal
/// on and a host.
struct secret_rig : rig {
  secret_rig() {
    box->seams().loaded(secret_digest(), image_load_segment);
    enable();
    attach_host();
  }

  [[nodiscard]] static std::uint16_t secret_dgroup() noexcept {
    return static_cast<std::uint16_t>(image_load_segment +
                                      secret::dgroup_paragraphs);
  }

  /// The program prints `what` into its message box, its flag word
  /// `flag`: the low byte is what the routine reads, the high byte is
  /// whatever the caller's AH held.
  void secret_draws(std::string_view what, std::uint16_t flag,
                    std::uint16_t ds = secret_dgroup()) const {
    constexpr std::uint16_t sp = 0x0400;
    constexpr std::uint16_t where = 0x0100;
    const std::uint32_t address =
        cpu::physical_address(image_load_segment, secret::message_box);
    box->memory().ram()[address] = 0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = secret::message_box;
    r[cpu::sreg::ds] = ds;
    r[cpu::sreg::ss] = ds;
    r[cpu::reg16::sp] = sp;
    put_word(ds, static_cast<std::uint16_t>(sp + 4), where);
    put_word(ds, static_cast<std::uint16_t>(sp + 6), string_segment);
    put_word(ds, static_cast<std::uint16_t>(sp + secret::box_frame_clear),
             flag);
    put_byte(string_segment, where, static_cast<std::uint8_t>(what.size()));
    for (std::size_t i = 0; i < what.size(); ++i) {
      put_byte(string_segment, static_cast<std::uint16_t>(where + 1 + i),
               static_cast<std::uint8_t>(what[i]));
    }
    box->step();
  }
};

TEST(JournalOnSecret, ACitationInTwoPiecesGoesOnTheLog) {
  // The opening's page prints its sentence and the entry's number, the
  // number with the flag clear: one message, one citation.
  const secret_rig r;
  r.secret_draws("THE MAYOR ASKS YOU TO READ JOURNAL ENTRY ", 0x0001);
  EXPECT_TRUE(r.reader().seen().empty());
  r.secret_draws("37", 0x0000);
  ASSERT_EQ(r.reader().seen().size(), 1u);
  EXPECT_EQ(r.reader().seen().front().what, Entry(37));
  EXPECT_FALSE(r.reader().seen().front().read);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed)
      << "a citation opens nothing";
  EXPECT_EQ(r.host.calls, 0u);
}

TEST(JournalOnSecret, TheFlagIsAByteAndTheCallersHighByteIsNotRead) {
  // The script's print pushes the flag as AL with AH left over, as on
  // Curse: a continuation can arrive as a word of 0x0100.
  const secret_rig r;
  r.secret_draws("READ JOURNAL ENTRY ", 0x0001);
  r.secret_draws("37", 0x0100);
  ASSERT_EQ(r.reader().seen().size(), 1u);
  EXPECT_EQ(r.reader().seen().front().what, Entry(37));
}

TEST(JournalOnSecret, ANewMessageStillEmptiesTheWindow) {
  const secret_rig r;
  r.secret_draws("READ JOURNAL ENTRY ", 0xFF01);
  r.secret_draws("37", 0xFF01);
  EXPECT_TRUE(r.reader().seen().empty())
      << "a number that begins a message of its own is nobody's citation";
}

TEST(JournalOnSecret, WatchingIsNotMachineState) {
  const secret_rig r;
  r.secret_draws("READ JOURNAL ENTRY ", 0x0001);
  r.secret_draws("37", 0x0000);
  ASSERT_EQ(r.reader().seen().size(), 1u);

  secret_rig plain;
  ASSERT_EQ(plain.pc().seams().disable("journal"), seam_reason::none);
  plain.secret_draws("READ JOURNAL ENTRY ", 0x0001);
  plain.secret_draws("37", 0x0000);
  EXPECT_TRUE(plain.reader().seen().empty());
  EXPECT_EQ(hash_state(r.pc()), hash_state(plain.pc()))
      << "the log is observation, and the watch writes nothing the machine "
         "holds";
}

TEST(JournalOnSecret, ADataSegmentThatIsNotTheProgramsIsDeclined) {
  const secret_rig r;
  r.secret_draws("READ JOURNAL ENTRY 37", 0x0001, rig::dgroup());
  EXPECT_TRUE(r.reader().seen().empty());
  r.secret_draws("READ JOURNAL ENTRY 37", 0x0001);
  EXPECT_EQ(r.reader().seen().size(), 1u);
}

TEST(JournalOnSecret, SwitchedOffAfterACitationItIsOwedNothing) {
  const secret_rig r;
  r.secret_draws("READ JOURNAL ENTRY 37", 0x0001);
  const auto before = hash_state(r.pc());
  ASSERT_EQ(r.pc().seams().disable("journal"), seam_reason::none);
  EXPECT_EQ(hash_state(r.pc()), before);
}

// ---------------------------------------------------------------------------
// The reader on Secret of the Silver Blades (#609)
// ---------------------------------------------------------------------------
//
// `Notes` on this program's party's bar, which has no room for a word
// more: written over `Area` in the menu-bar routine's own copy of the bar,
// the groups after it moved along in the routine's table and the count
// left alone, and answered at the loop's call's return.
// The screen is Curse's: the outer frame (handed one word here), a title
// line, a string drawer that takes a background, and the composer behind
// an overlay stub.

namespace secret {
constexpr std::uint16_t key_pending = 0xBA8A;
constexpr std::uint16_t key_read = 0xBA9C;
constexpr std::uint16_t clear_region = 0x1EE9;
constexpr std::uint16_t clear_screen = 0x5EE4;
constexpr std::uint16_t outer_frame = 0x19D0;
constexpr std::uint16_t draw_string = 0x575D;
constexpr std::uint16_t draw_string_cleans = 0x0C;
constexpr std::uint16_t composer_stub = 0x1510 + 0x00E3;
constexpr std::uint16_t read_poll_return = 0x7144;
constexpr std::uint16_t data_game_mode = 0x67E7;
constexpr std::uint16_t data_key_pushback = 0xA6E9;
constexpr std::uint16_t data_bar_highlight = 0x8A61;
constexpr std::uint16_t data_overhead_view = 0x89D6;
constexpr std::uint16_t adventure_load_segment_at = 0xD70;
constexpr std::uint16_t menu_load_segment_at = 0x16C0;
constexpr std::uint32_t adventure_file_offset = 102484;
constexpr std::uint32_t summary_file_offset = 229713;
constexpr std::uint32_t menu_file_offset = 250323;
constexpr std::uint16_t party_bar_return = 0x092D;
constexpr std::uint16_t move_bar_return = 0x0AD1;
constexpr std::uint16_t groups_parsed = 0x0426;
constexpr std::uint16_t roster_drawn = 0x0984;
constexpr std::uint16_t roster_row = 0x0B17;
/// Below the menu-bar routine's BP: its copy of the bar, and its table of
/// groups (the count one byte in, then two bytes a group from the first).
constexpr std::uint16_t local_bar = 0x53;
constexpr std::uint16_t group_table = 0x93;
constexpr std::uint16_t out_flag_below_bp = 4;

/// Where the stand-ins keep what they were handed, in the data segment.
constexpr std::uint16_t frame_calls = 0x7000;
constexpr std::uint16_t frame_word = 0x7002;
constexpr std::uint16_t composer_calls = 0x7004;
constexpr std::uint16_t string_calls = 0x7006;
constexpr std::uint16_t clear_calls = 0x7008;
constexpr std::uint16_t string_trace = 0x7800;

/// The frames the tests build: the key routine's wrapper, the menu-bar
/// routine's, the loop's, and the stack under them.
constexpr std::uint16_t wrapper_bp = 0x0500;
constexpr std::uint16_t routine_bp = 0x0600;
constexpr std::uint16_t loop_bp = 0x0680;

/// The party's bar as the loop hands it over, and as the seam leaves the
/// routine's copy of it.
constexpr std::string_view party_bar = "Move Area Cast View Encamp Search Look";
constexpr std::string_view party_bar_with_notes =
    "Move Notes Cast View Encamp Search Look";
constexpr std::uint16_t adventure_segment = 0x6000;
constexpr std::uint16_t menu_segment = 0x6800;
}  // namespace secret

struct secret_reader_rig : secret_rig {
  secret_reader_rig() {
    attach_video();
    const std::uint16_t ds = secret_dgroup();
    put_byte(ds, secret::data_game_mode, mode_adventure);
    put_byte(ds, secret::data_key_pushback, 0);
    put_byte(ds, secret::data_overhead_view, 0);
    frame_stand_in();
    counting_routine(secret::clear_region, secret::clear_calls, 0x08);
    counting_routine(secret::composer_stub, secret::composer_calls, 0);
    string_stand_in();
    for (const std::uint16_t at :
         {secret::frame_calls, secret::frame_word, secret::composer_calls,
          secret::string_calls, secret::clear_calls}) {
      put_word(ds, at, 0);
    }
    put_word(image_load_segment, secret::adventure_load_segment_at,
             secret::adventure_segment);
    put_word(image_load_segment, secret::menu_load_segment_at,
             secret::menu_segment);
  }

  /// The outer frame: keeps the one word it is handed, counts, `retf 2`.
  void frame_stand_in() const {
    std::uint16_t put = secret::outer_frame;
    emit_at(put, {0x55, 0x89, 0xE5});
    emit_keep(put, 0x06, secret::frame_word);
    emit_at(put, {0xFF, 0x06});
    emit_word_at(put, secret::frame_calls);
    emit_at(put, {0x5D, 0xCA, 0x02, 0x00});
  }

  /// The string drawer: for every call its column, row, colour and
  /// background, from its own frame.
  void string_stand_in() const {
    std::uint16_t put = secret::draw_string;
    emit_at(put, {0x55, 0x89, 0xE5});  // push bp; mov bp, sp
    emit_at(put, {0x8B, 0x1E});        // mov bx, [string_calls]
    emit_word_at(put, secret::string_calls);
    emit_at(put, {0xD1, 0xE3, 0xD1, 0xE3, 0xD1, 0xE3});  // eight a call
    constexpr std::array<std::uint8_t, 4> from{0x10, 0x0E, 0x0C, 0x0A};
    for (std::size_t nth = 0; nth < from.size(); ++nth) {
      emit_at(put, {0x8B, 0x46, from[nth], 0x89, 0x87});  // mov ax, [bp+from]
      emit_word_at(
          put, static_cast<std::uint16_t>(secret::string_trace + (nth * 2U)));
    }
    emit_at(put, {0xFF, 0x06});
    emit_word_at(put, secret::string_calls);
    emit_at(put, {0x5D, 0xCA});
    emit_word_at(put, secret::draw_string_cleans);
  }

  [[nodiscard]] unsigned secret_word(std::uint16_t offset) const {
    return word_at(secret_dgroup(), offset);
  }

  struct string_call {
    unsigned column;
    unsigned row;
    unsigned colour;
    unsigned background;
    [[nodiscard]] bool operator==(const string_call&) const = default;
  };
  [[nodiscard]] string_call nth_string(unsigned nth) const {
    const auto at =
        static_cast<std::uint16_t>(secret::string_trace + (nth * 8U));
    return {.column = secret_word(at),
            .row = secret_word(static_cast<std::uint16_t>(at + 2)),
            .colour = secret_word(static_cast<std::uint16_t>(at + 4)),
            .background = secret_word(static_cast<std::uint16_t>(at + 6))};
  }

  /// The menu-bar routine's frame, called from `returns_to` in the
  /// adventuring loop's module, under the key routine's wrapper.
  void the_routine_called_from(std::uint16_t returns_to) const {
    const std::uint16_t ss = secret_dgroup();
    put_word(ss, secret::wrapper_bp, secret::routine_bp);
    put_word(ss, static_cast<std::uint16_t>(secret::wrapper_bp + 2), 0x0599);
    put_word(ss, static_cast<std::uint16_t>(secret::wrapper_bp + 4),
             secret::menu_segment);
    put_word(ss, secret::routine_bp, 0);
    put_word(ss, static_cast<std::uint16_t>(secret::routine_bp + 2),
             returns_to);
    put_word(ss, static_cast<std::uint16_t>(secret::routine_bp + 4),
             secret::adventure_segment);
  }

  /// The program asks whether a key is waiting, from inside the routine
  /// `the_routine_called_from()` built, the poll's far return `returns_to`
  /// in the image, and whatever that queued runs.
  void secret_poll(std::uint16_t returns_to = 0x72A4) const {
    const std::uint16_t ss = secret_dgroup();
    box->memory()
        .ram()[cpu::physical_address(image_load_segment, secret::key_pending)] =
        0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = image_load_segment;
    r.ip = secret::key_pending;
    r[cpu::sreg::ds] = ss;
    r[cpu::sreg::ss] = ss;
    r[cpu::reg16::sp] = 0x0400;
    r[cpu::reg16::bp] = secret::wrapper_bp;
    put_word(ss, 0x0400, returns_to);
    put_word(ss, 0x0402, image_load_segment);
    box->step();
    run_the_calls();
  }

  /// At the party's bar, sitting in the routine's key loop.
  void at_the_partys_bar() const {
    the_routine_called_from(secret::party_bar_return);
  }

  /// `Notes` chosen off the party's bar: the routine cuts its copy, comes
  /// back with the letter, the loop goes round and the routine polls again.
  void open_the_log() const {
    routine_has_cut(secret::party_bar, secret::party_bar_return);
    party_bar_back('N');
    at_the_partys_bar();
    secret_poll();
  }

  void until_it_settles() const {
    for (unsigned pass = 0; pass < 8 && !reader().on_screen(); ++pass) {
      secret_poll();
    }
  }

  /// The menu-bar routine has just cut its copy of the bar into groups:
  /// `bar` in its frame, one group a word, called from `returns_to`.
  void routine_has_cut(std::string_view bar, std::uint16_t returns_to) const {
    const std::uint16_t ss = secret_dgroup();
    const auto copy =
        static_cast<std::uint16_t>(secret::routine_bp - secret::local_bar);
    const auto table =
        static_cast<std::uint16_t>(secret::routine_bp - secret::group_table);
    for (std::uint16_t at = 0; at < 41; ++at) {
      put_byte(ss, static_cast<std::uint16_t>(copy + at), 0);
    }
    for (std::uint16_t at = 0; at < 42; ++at) {
      put_byte(ss, static_cast<std::uint16_t>(table + at), 0);
    }
    put_byte(ss, copy, static_cast<std::uint8_t>(bar.size()));
    std::uint8_t groups = 0;
    for (std::size_t i = 0; i < bar.size(); ++i) {
      put_byte(ss, static_cast<std::uint16_t>(copy + 1 + i),
               static_cast<std::uint8_t>(bar[i]));
      if (bar[i] >= 'A' && bar[i] <= 'Z') {
        ++groups;
        put_byte(ss, static_cast<std::uint16_t>(table + (2U * groups)),
                 static_cast<std::uint8_t>(i + 1));
      }
      if (groups != 0 && (i + 1 == bar.size() || bar[i + 1] == ' ')) {
        put_byte(ss, static_cast<std::uint16_t>(table + (2U * groups) + 1U),
                 static_cast<std::uint8_t>(i + 1));
      }
    }
    put_byte(ss, static_cast<std::uint16_t>(table + 1), groups);
    put_word(ss, static_cast<std::uint16_t>(secret::routine_bp + 2),
             returns_to);
    put_word(ss, static_cast<std::uint16_t>(secret::routine_bp + 4),
             secret::adventure_segment);
    the_cut_is_offered();
  }

  /// Stand on the point after the cut, in the routine's frame, and step.
  void the_cut_is_offered() const {
    const std::uint16_t ss = secret_dgroup();
    box->memory().ram()[cpu::physical_address(secret::menu_segment,
                                              secret::groups_parsed)] = 0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = secret::menu_segment;
    r.ip = secret::groups_parsed;
    r[cpu::sreg::ds] = ss;
    r[cpu::sreg::ss] = ss;
    r[cpu::reg16::sp] = 0x0500;
    r[cpu::reg16::bp] = secret::routine_bp;
    box->step();
  }

  [[nodiscard]] std::string routine_copy() const {
    return pascal_at(
        secret_dgroup(),
        static_cast<std::uint16_t>(secret::routine_bp - secret::local_bar));
  }
  [[nodiscard]] std::uint8_t table_byte(unsigned at) const {
    return byte_at(secret_dgroup(),
                   static_cast<std::uint16_t>(secret::routine_bp -
                                              secret::group_table + at));
  }

  /// The loop's call with the party's bar has come back with `letter` and
  /// `out_flag`.
  void party_bar_back(std::uint8_t letter, std::uint8_t out_flag = 0) const {
    const std::uint16_t ss = secret_dgroup();
    box->memory().ram()[cpu::physical_address(secret::adventure_segment,
                                              secret::party_bar_return)] = 0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = secret::adventure_segment;
    r.ip = secret::party_bar_return;
    r[cpu::sreg::ds] = ss;
    r[cpu::sreg::ss] = ss;
    r[cpu::reg16::sp] = 0x0700;
    r[cpu::reg16::bp] = secret::loop_bp;
    r.set(cpu::reg8::al, letter);
    put_byte(
        ss,
        static_cast<std::uint16_t>(secret::loop_bp - secret::out_flag_below_bp),
        out_flag);
    box->step();
  }
};

TEST(JournalOnSecret, IsAvailableWithTheReadersPointsAndTheWatch) {
  const secret_rig r;
  const seam_definition* journal = r.pc().seams().find("journal");
  ASSERT_NE(journal, nullptr);
  const std::span<const seam_point> mine = points_on(*journal, secret_digest());
  ASSERT_EQ(mine.size(), 9u)
      << "the keyboard's two, the watch, the two clears, the roster's two "
         "returns, the menu-bar routine's cut and the party's bar's return";
  EXPECT_NE(mine.data(), journal->points.data());
  EXPECT_EQ(mine[0].offset, secret::key_pending);
  EXPECT_EQ(mine[1].offset, secret::key_read);
  EXPECT_EQ(mine[2].offset, secret::message_box);
  EXPECT_EQ(mine[2].module.file, resident_image.file);
  EXPECT_EQ(mine[3].offset, secret::clear_region);
  EXPECT_EQ(mine[4].offset, secret::clear_screen);
  EXPECT_EQ(mine[5].module.file_offset, secret::summary_file_offset);
  EXPECT_EQ(mine[5].offset, secret::roster_drawn);
  EXPECT_EQ(mine[6].module.file_offset, secret::summary_file_offset);
  EXPECT_EQ(mine[6].offset, secret::roster_row);
  EXPECT_EQ(mine[7].module.file_offset, secret::menu_file_offset);
  EXPECT_EQ(mine[7].offset, secret::groups_parsed);
  EXPECT_EQ(mine[8].module.file_offset, secret::adventure_file_offset);
  EXPECT_EQ(mine[8].offset, secret::party_bar_return);
  EXPECT_EQ(r.pc().seams().status("journal").reason, seam_reason::none);
}

TEST(JournalReaderOnSecret, NotesTakesAreasPlaceOnThePartysBarsCopy) {
  const secret_reader_rig r;
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  EXPECT_EQ(r.routine_copy(), secret::party_bar_with_notes);
  EXPECT_EQ(r.table_byte(1), 7u)
      << "the program's count: the highlight's numbering is the program's";
  EXPECT_EQ(r.table_byte(2), 1u) << "Move's group is the program's";
  EXPECT_EQ(r.table_byte(3), 4u);
  EXPECT_EQ(r.table_byte(4), 6u) << "the group begins where Area's did";
  EXPECT_EQ(r.table_byte(5), 10u) << "and ends with the word, one on";
  EXPECT_EQ(r.table_byte(6), 12u) << "Cast, and every group after it, one on";
  EXPECT_EQ(r.table_byte(7), 15u);
  EXPECT_EQ(r.table_byte(14), 36u) << "Look";
  EXPECT_EQ(r.table_byte(15), 39u);
  EXPECT_EQ(r.table_byte(16), 0u) << "nothing past the last group";
}

TEST(JournalReaderOnSecret, OfferedAgainItIsNotWrittenTwice) {
  const secret_reader_rig r;
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  r.the_cut_is_offered();
  EXPECT_EQ(r.routine_copy(), secret::party_bar_with_notes);
  EXPECT_EQ(r.table_byte(6), 12u);
  EXPECT_EQ(r.table_byte(15), 39u);
}

TEST(JournalReaderOnSecret, AnyOtherBarsCopyIsLeftAlone) {
  // The move mode's bar, and the same words from anywhere else.
  const secret_reader_rig r;
  r.routine_has_cut("Exit", secret::move_bar_return);
  EXPECT_EQ(r.routine_copy(), "Exit");
  EXPECT_EQ(r.table_byte(1), 1u);
  EXPECT_EQ(r.table_byte(4), 0u);
  r.routine_has_cut(secret::party_bar, 0x1234);
  EXPECT_EQ(r.routine_copy(), secret::party_bar);
  EXPECT_EQ(r.table_byte(6), 11u);
}

TEST(JournalReaderOnSecret, TheSameOffsetInAnotherModuleIsNotThePartysBar) {
  const secret_reader_rig r;
  r.put_word(image_load_segment, secret::adventure_load_segment_at, 0x5000);
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  EXPECT_EQ(r.routine_copy(), secret::party_bar);
}

TEST(JournalReaderOnSecret, WithTheOverheadViewUpTheBarIsThePrograms) {
  // `Area` is the command that takes the view down: a seam switched on
  // with it up leaves the player that command until it is down.
  const secret_reader_rig r;
  r.put_byte(secret_rig::secret_dgroup(), secret::data_overhead_view, 1);
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  EXPECT_EQ(r.routine_copy(), secret::party_bar);
  r.party_bar_back('N');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
  r.put_byte(secret_rig::secret_dgroup(), secret::data_overhead_view, 0);
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  EXPECT_EQ(r.routine_copy(), secret::party_bar_with_notes);
}

TEST(JournalReaderOnSecret, ABarWithoutTheWordItReplacesIsDeclined) {
  const secret_reader_rig r;
  r.routine_has_cut("Move Cast View", secret::party_bar_return);
  EXPECT_EQ(r.routine_copy(), "Move Cast View");
  EXPECT_EQ(r.pc().seams().status("journal").fired, 0u) << "declined";
}

TEST(JournalReaderOnSecret, ABarWithNoRoomForTheLongerWordIsDeclined) {
  const secret_reader_rig r;
  const std::string_view full = "Move Area Cast View Encamp Search Looked";
  ASSERT_EQ(full.size(), 40u);
  r.routine_has_cut(full, secret::party_bar_return);
  EXPECT_EQ(r.routine_copy(), full);
  EXPECT_EQ(r.pc().seams().status("journal").fired, 0u) << "declined";
}

TEST(JournalReaderOnSecret, ChoosingItOpensTheLogAndLeavesTheHighlight) {
  const secret_reader_rig r;
  r.put_byte(secret_rig::secret_dgroup(), secret::data_bar_highlight, 1);
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  // The routine sets the highlight to the group it matched, the second:
  // the program's own numbering, so it is left where the routine put it.
  r.put_byte(secret_rig::secret_dgroup(), secret::data_bar_highlight, 2);
  r.party_bar_back('N');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
  EXPECT_EQ(r.byte_at(secret_rig::secret_dgroup(), secret::data_bar_highlight),
            2);
}

TEST(JournalReaderOnSecret, AKeyTheRoutineHandledItselfIsNotTheCommand) {
  const secret_reader_rig r;
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  r.party_bar_back('N', 1);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalReaderOnSecret, AnyOtherLetterOffTheBarIsTheLoops) {
  const secret_reader_rig r;
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  r.party_bar_back('C');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalReaderOnSecret, AnNFromACallItDidNotWriteIsNobodys) {
  // Switched on while the party's bar was already up: the running call
  // has no `Notes`, so an `N` it answers cannot be one.
  const secret_reader_rig r;
  r.party_bar_back('N');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
}

TEST(JournalReaderOnSecret, NTypedAtTheBarIsTheRoutinesToRead) {
  // No key is taken with the reader down: the routine reads `N` and
  // answers it, at the party's bar and at the move mode's alike.
  for (const std::uint16_t returns_to :
       {secret::party_bar_return, secret::move_bar_return}) {
    const secret_reader_rig r;
    r.the_routine_called_from(returns_to);
    r.type(key_next);
    r.secret_poll();
    EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed) << returns_to;
    EXPECT_EQ(r.keys_waiting(), 1u) << returns_to;
  }
}

TEST(JournalReaderOnSecret, TheBoxIsTheOuterFrameHandedOneWordAndATitle) {
  const secret_reader_rig r;
  r.open_the_log();
  EXPECT_EQ(r.secret_word(secret::frame_calls), 1u);
  EXPECT_EQ(r.secret_word(secret::frame_word), 1u)
      << "the word its own callers push, which it never reads";
  EXPECT_EQ(r.secret_word(secret::clear_calls), 0u);
  ASSERT_GE(r.secret_word(secret::string_calls), 1u);
  EXPECT_EQ(r.nth_string(0),
            (secret_reader_rig::string_call{.column = 9,
                                            .row = screen_top,
                                            .colour = bar_key_colour,
                                            .background = 0}));
}

TEST(JournalReaderOnSecret, EveryLineIsHandedABlackBackground) {
  const secret_reader_rig r;
  r.reader().note_seen(Entry(37), 1, 1, 0, 1);
  r.open_the_log();
  r.until_it_settles();
  ASSERT_TRUE(r.reader().on_screen());
  const unsigned strings = r.secret_word(secret::string_calls);
  ASSERT_EQ(strings, 4u)
      << "the title, the log's one row, the bar, its initial";
  EXPECT_EQ(r.nth_string(1).row, screen_first_row);
  EXPECT_EQ(r.nth_string(2).row, screen_footer_row);
  for (unsigned nth = 0; nth < strings; ++nth) {
    EXPECT_EQ(r.nth_string(nth).background, 0u) << "call " << nth;
  }
}

TEST(JournalReaderOnSecret, TheLogsCursorRowIsWhiteUnderModernControls) {
  // The program's own highlight is black on a white block, so a selection
  // is white, as on Curse.
  const secret_reader_rig r;
  ASSERT_EQ(r.box->seams().enable("modern-controls"), seam_reason::none);
  r.reader().note_seen(Entry(37), 1, 1, 0, 1);
  r.open_the_log();
  r.until_it_settles();
  ASSERT_GE(r.secret_word(secret::string_calls), 2u);
  EXPECT_EQ(r.nth_string(1).row, screen_first_row);
  EXPECT_EQ(r.nth_string(1).colour, 0x800Fu);
}

TEST(JournalReaderOnSecret, ClosingIsTheComposersStubAndASpace) {
  const secret_reader_rig r;
  r.open_the_log();
  r.until_it_settles();
  ASSERT_TRUE(r.reader().on_screen());
  r.type(key_escape);
  r.secret_poll();
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
  EXPECT_EQ(r.secret_word(secret::composer_calls), 1u)
      << "called through its stub entry, at the stub's own paragraph";
  ASSERT_EQ(r.keys_waiting(), 1u);
  EXPECT_EQ(r.word_at(bda::segment,
                      r.word_at(bda::segment, bda::keyboard_buffer_head)),
            key_space);
}

TEST(JournalReaderOnSecret, AKeyTakenAtTheReadsOwnPollIsAnsweredAtOnce) {
  // The read routine polls and then reads whatever its poll said: a key
  // taken at that poll would leave the read waiting inside the BIOS, so the
  // ignorable key is put where it reads.
  const secret_reader_rig r;
  r.open_the_log();
  r.until_it_settles();
  r.type(key_prev);
  r.secret_poll(secret::read_poll_return);
  ASSERT_EQ(r.keys_waiting(), 1u);
  EXPECT_EQ(r.word_at(bda::segment,
                      r.word_at(bda::segment, bda::keyboard_buffer_head)),
            key_ignored);
}

TEST(JournalReaderOnSecret, AKeyTakenAtTheBarsOwnPollIsNotAnswered) {
  const secret_reader_rig r;
  r.open_the_log();
  r.until_it_settles();
  r.type(key_prev);
  r.secret_poll();
  EXPECT_EQ(r.keys_waiting(), 0u)
      << "the bar's poll is told no and polls again";
}

TEST(JournalReaderOnSecret, NeverOpenedItDrawsNothing) {
  const secret_reader_rig r;
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  r.at_the_partys_bar();
  r.type(key_exit);
  r.secret_poll();
  r.party_bar_back('E');
  EXPECT_EQ(r.secret_word(secret::frame_calls), 0u);
  EXPECT_EQ(r.secret_word(secret::string_calls), 0u);
  EXPECT_EQ(r.secret_word(secret::composer_calls), 0u);
}

TEST(JournalReaderOnSecret, OnAndNeverAtThePartysBarTheMachineIsThePlainOnes) {
  // A key at a bar, the move mode's bar cut and come back: nothing is
  // written that a seam-off machine does not have.
  const secret_reader_rig r;
  const secret_reader_rig plain;
  ASSERT_EQ(plain.pc().seams().disable("journal"), seam_reason::none);
  for (const secret_reader_rig* one : {&r, &plain}) {
    one->the_routine_called_from(secret::move_bar_return);
    one->type(key_next);
    one->secret_poll();
    one->routine_has_cut("Exit", secret::move_bar_return);
  }
  EXPECT_EQ(hash_state(r.pc()), hash_state(plain.pc()));
}

TEST(JournalReaderOnSecret, SwitchedOffMidBarTheRunningCallKeepsItsWord) {
  // The word is in the routine's own copy, which goes with its frame: the
  // stop has nothing of the program's to put back, the running call keeps
  // `Notes` until it returns, and the next call is the program's.
  const secret_reader_rig r;
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  ASSERT_EQ(r.routine_copy(), secret::party_bar_with_notes);
  const auto before = hash_state(r.pc());
  ASSERT_EQ(r.pc().seams().disable("journal"), seam_reason::none);
  EXPECT_EQ(hash_state(r.pc()), before) << "nothing owed";
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  EXPECT_EQ(r.routine_copy(), secret::party_bar)
      << "the next call is the program's";
}

TEST(JournalReaderOnSecret, SwitchedOnAgainItWritesAsBefore) {
  const secret_reader_rig r;
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  ASSERT_EQ(r.pc().seams().disable("journal"), seam_reason::none);
  r.party_bar_back('N');
  r.enable();
  r.party_bar_back('N');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed)
      << "an N from the call before is nobody's";
  r.routine_has_cut(secret::party_bar, secret::party_bar_return);
  EXPECT_EQ(r.routine_copy(), secret::party_bar_with_notes);
  r.party_bar_back('N');
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
}

// ---------------------------------------------------------------------------
// Pools of Darkness
// ---------------------------------------------------------------------------
//
// A script command prints this program's citations and has the entry's
// number in its frame. Its bar routine answers with a word's number, out
// of a table filled before every call.

namespace pools {
constexpr std::uint16_t dgroup_paragraphs = 0x9E7;
constexpr std::uint16_t citation_call = 0x247B;
constexpr std::uint16_t citation_number = 0x103;
constexpr std::uint16_t groups_parsed = 0x1099;
constexpr std::uint16_t party_bar_return = 0x0269;
constexpr std::uint16_t move_bar_return = 0x03D0;
constexpr std::uint16_t local_bar = 0x288;
constexpr std::uint16_t group_table = 0x17B;
constexpr std::uint16_t data_answers = 0xAB0E;
constexpr std::uint16_t data_out_flag = 0xAAE6;
constexpr std::uint16_t data_overhead_view = 0xA9F2;
constexpr std::uint16_t interpreter_word = 0x410;
constexpr std::uint16_t adventure_word = 0x690;
constexpr std::uint16_t interpreter_segment = 0x5000;
constexpr std::uint16_t adventure_segment = 0x6000;
constexpr std::uint16_t menu_segment = 0x6800;
constexpr std::uint16_t frame_bp = 0x1000;
constexpr std::string_view party_bar = "Move Area Cast View Encamp Search Look";
constexpr std::string_view with_notes =
    "Move Notes Cast View Encamp Search Look";
}  // namespace pools

struct pools_rig : rig {
  pools_rig() {
    sha256_digest digest;
    EXPECT_TRUE(parse_digest(
        "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69",
        digest));
    box->seams().loaded(digest, image_load_segment);
    const seam_definition* journal = box->seams().find("journal");
    points = points_on(*journal, digest);
    put_word(image_load_segment, pools::interpreter_word,
             pools::interpreter_segment);
    put_word(image_load_segment, pools::adventure_word,
             pools::adventure_segment);
    for (const seam_point& point : points) {
      if (point.offset == pools::groups_parsed) {
        put_word(image_load_segment,
                 static_cast<std::uint16_t>(point.module.load_segment_at),
                 pools::menu_segment);
      }
    }
    enable();
    attach_host();
  }

  [[nodiscard]] static std::uint16_t data() noexcept {
    return static_cast<std::uint16_t>(image_load_segment +
                                      pools::dgroup_paragraphs);
  }

  /// One step at `segment:offset` in a frame at `frame_bp`.
  void arrive(std::uint16_t segment, std::uint16_t offset,
              std::uint8_t al = 0) const {
    box->memory().ram()[cpu::physical_address(segment, offset)] = 0xF4;
    box->processor().reset();
    cpu::registers& r = box->processor().regs();
    r[cpu::sreg::cs] = segment;
    r.ip = offset;
    r[cpu::sreg::ds] = data();
    r[cpu::sreg::ss] = data();
    r[cpu::reg16::sp] = 0x0400;
    r[cpu::reg16::bp] = pools::frame_bp;
    r.set(cpu::reg8::al, al);
    box->step();
  }

  void cites(std::uint16_t number) const {
    put_word(data(), pools::frame_bp - pools::citation_number, number);
    arrive(pools::interpreter_segment, pools::citation_call);
  }

  /// The bar routine has cut `bar` into groups, one a capital, for the
  /// loop's call that returns to `returns_to`, over a fresh answer table.
  void routine_has_cut(std::string_view bar, std::uint16_t returns_to) const {
    const auto copy =
        static_cast<std::uint16_t>(pools::frame_bp - pools::local_bar);
    const auto table =
        static_cast<std::uint16_t>(pools::frame_bp - pools::group_table);
    put_byte(data(), copy, static_cast<std::uint8_t>(bar.size()));
    std::uint8_t groups = 0;
    for (std::size_t i = 0; i < bar.size(); ++i) {
      const auto character = static_cast<std::uint8_t>(bar[i]);
      put_byte(data(), static_cast<std::uint16_t>(copy + 1 + i), character);
      if (character >= 'A' && character <= 'Z') {
        const auto answer =
            static_cast<std::uint16_t>(pools::data_answers + (2U * groups));
        put_byte(data(), answer, groups);
        put_byte(data(), static_cast<std::uint16_t>(answer + 1), character);
        ++groups;
        put_byte(data(), static_cast<std::uint16_t>(table + (2U * groups)),
                 static_cast<std::uint8_t>(i + 1));
      }
      if (i + 1 == bar.size() || bar[i + 1] == ' ') {
        put_byte(data(), static_cast<std::uint16_t>(table + (2U * groups) + 1),
                 static_cast<std::uint8_t>(i + 1));
      }
    }
    put_byte(data(), static_cast<std::uint16_t>(table + 1), groups);
    put_word(data(), pools::frame_bp + 2, returns_to);
    put_word(data(), pools::frame_bp + 4, pools::adventure_segment);
    arrive(pools::menu_segment, pools::groups_parsed);
  }
  [[nodiscard]] std::string routine_copy() const {
    return pascal_at(
        data(), static_cast<std::uint16_t>(pools::frame_bp - pools::local_bar));
  }

  void party_bar_back(std::uint8_t number, std::uint8_t flag = 0) const {
    put_byte(data(), pools::data_out_flag, flag);
    arrive(pools::adventure_segment, pools::party_bar_return, number);
  }

  std::span<const seam_point> points;
};

TEST(JournalOnPools, ACitationIsTheNumberInTheCommandsFrame) {
  const pools_rig r;
  ASSERT_EQ(r.points.size(), 9u);
  r.cites(25);
  ASSERT_EQ(r.reader().seen().size(), 1u);
  EXPECT_EQ(r.reader().seen().front().what, Entry(25));
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed)
      << "a citation is a line on the log";
}

TEST(JournalOnPools, ANumberThatIsNoEntrysIsDeclined) {
  const pools_rig r;
  r.cites(0);
  r.cites(0x100);
  EXPECT_EQ(r.reader().seen().size(), 0u);
  EXPECT_EQ(r.pc().seams().status("journal").fired, 0u);
}

TEST(JournalOnPools, WatchingIsNotMachineState) {
  const pools_rig r;
  r.cites(25);
  const pools_rig plain;
  ASSERT_EQ(plain.pc().seams().disable("journal"), seam_reason::none);
  plain.cites(25);
  EXPECT_EQ(hash_state(r.pc()), hash_state(plain.pc()));
}

TEST(JournalReaderOnPools, NotesTakesAreasPlaceAndItsAnswer) {
  const pools_rig r;
  r.routine_has_cut(pools::party_bar, pools::party_bar_return);
  EXPECT_EQ(r.routine_copy(), pools::with_notes);
  EXPECT_EQ(r.byte_at(pools_rig::data(), pools::data_answers + 2), 7u)
      << "a number the loop has no command for";
  EXPECT_EQ(r.byte_at(pools_rig::data(), pools::data_answers + 3), 'N');
  EXPECT_EQ(r.byte_at(pools_rig::data(), pools::data_answers + 4), 2u)
      << "Cast's answer is the program's";
  r.party_bar_back(7);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::listing);
}

TEST(JournalReaderOnPools, AnyOtherAnswerIsTheLoops) {
  const pools_rig r;
  r.routine_has_cut(pools::party_bar, pools::party_bar_return);
  r.party_bar_back(2);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed);
  r.routine_has_cut(pools::party_bar, pools::party_bar_return);
  r.party_bar_back(7, 1);
  EXPECT_EQ(r.reader().reader(), journal_reader_mode::closed)
      << "the flag says no word was chosen";
}

TEST(JournalReaderOnPools, TheMoveModesBarAndTheOverheadViewsAreThePrograms) {
  const pools_rig r;
  r.routine_has_cut("Exit", pools::move_bar_return);
  EXPECT_EQ(r.routine_copy(), "Exit");
  r.put_byte(pools_rig::data(), pools::data_overhead_view, 1);
  r.routine_has_cut(pools::party_bar, pools::party_bar_return);
  EXPECT_EQ(r.routine_copy(), pools::party_bar)
      << "Area is what takes the view down";
  EXPECT_EQ(r.byte_at(pools_rig::data(), pools::data_answers + 3), 'A');
}

}  // namespace
}  // namespace amberfolio::machine
