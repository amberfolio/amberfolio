// SPDX-License-Identifier: AGPL-3.0-only
//
// The select-yellow piece of `modern-controls` (seam_modern_controls.cpp):
// every selection the player can move is drawn as a yellow block with its
// letters cut out of it, and a command's key letter as a white one (#453,
// #483).
//
//
// What the program does, stated as facts
// --------------------------------------
//
// All of it addresses, offsets and colour numbers. Not one byte of the
// program is reproduced here.
//
// **A selection is drawn in whatever its caller's "bright" colour is, and
// that is white nearly everywhere.** Five routines draw one:
//
//   * **The menu-bar routine's highlighted group** (overlay 25, `0x03BD`).
//     A command bar is a string of words, a word is a group, and the
//     highlighted group is drawn by the routine's leaf at `0x01DA` one
//     character at a time through the program's glyph blitter, every
//     character in the colour its caller passed as `color_hi`. A character
//     outside the highlight is drawn by the same leaf in `color_hi` when
//     it is a **command letter** (one of `0-9` and `A-Z`, which is why
//     the bars are mixed case: a capital is the key, a lower-case letter
//     is the rest of the word) and in `color_lo` when it is not. Callers
//     pass `0x0F` nearly always, and the confirmation prompts of the camp
//     and the party screen pass `0x0E`, the prompts of the character
//     screen `0x0D`.
//   * **The pick-list's highlighted row** (overlay 25, the leaf at
//     `0x0969`, called from the list routine at `0x0D9A`): the selected
//     row's trimmed text, redrawn whole by the program's string routine in
//     the list's `color_hi`.
//   * **The party roster's selected member** (the resident drawer at
//     paragraph `0xBA`, offset `0x0767`): the selected member's name is
//     drawn in white and every other member's in a colour for the
//     member's state. The party-member picker and the party-order screen
//     show their selection through this drawer.
//   * **Modify's selected score** (overlay 19, `0x0901` for the six
//     abilities and the resident `0x0973` for hit points): a score is
//     drawn in green, and light magenta (`0x0D`) when the caller passes a
//     nonzero first argument. Modify is the only caller that does.
//
// Everything is drawn a glyph or a string at a time with the colour as one
// pushed word, or, for Modify, as one local the routine stores before it
// draws. **A byte argument is pushed as a whole register** (`mov al, x` and
// `push ax`), so its high half is whatever the register held, and the
// routine reads the low byte and nothing else. So does this seam: a point
// compares and rewrites the low byte of such a word and leaves the rest.
//
// **Every glyph goes through the blitter** (seam_font.cpp), and the string
// routine is a loop over it, in the blitter's own paragraph. On the EGA the
// blitter takes each of the glyph's eight rows into DL and stores it to each
// page, once for every plane the colour lights; a plane the colour does not
// light it stores as zero. **So a cell is opaque**: whatever was in it is
// gone, and a row stored inverted draws the paper in the colour and the
// letter in black. The blitter and the string routine keep BP frames, with
// the far return address above the saved BP and the arguments above that,
// so from a store instruction the frames lead back to the call that drew
// the glyph.
//
//
// What the seam does
// ------------------
//
// **Rewrites one colour, in one stack word or one local, before a draw.**
// Nothing else: no position, no text, no extra glyph. The program draws in
// its own font, so the faces (`font-sans`, `font-chisel`) letter everything
// here too.
//
//   * **The bar's highlighted group** (point 1, the glyph call in the
//     leaf's highlighted arm). A command letter keeps `color_hi`, and
//     every other character is yellow. Where `color_hi` is already
//     yellow, a command letter is drawn white, so the key still stands out.
//     A bar with a single command letter (a script's one-choice notice, the
//     walking bar's `Exit`) has its one group lit, the command Return takes,
//     but for the blanks after its last letter (#498). A notice, a sentence
//     and not a word, is yellow from its first letter.
//   * **The pick-list's row** (point 2, the string call): yellow.
//   * **The roster's selected member** (point 3, the string call at the
//     drawer's selected-member arm, `inside_calls`: the automap and the
//     journal give the roster back through a batch): yellow, where the
//     program draws white. A number `hero-keys` draws in front of the name
//     is a hotkey and stays white.
//   * **Modify's selected score** (points 4 and 5, after the colour is
//     chosen and before it is used): yellow where the program chose light
//     magenta.
//
// A point **checks the frame it was told is there** and declines, touching
// nothing, when it is not: the glyph or string call's own other words, and
// the colour the caller's frame says it passed. A colour is never
// rewritten to be what it already is.
//
// **Inverts every glyph of a selection** (points 8 and 9, the blitter's two
// row stores, #483). A colour alone is not a selection: yellow is also a
// hurt character's hit points and the prompt colour of a few questions,
// and white is every key letter. So the store follows the frames back to
// the call that drew its glyph, and inverts DL when that call is one of the
// draws above with the colour this seam gave it: a bar character in the lit
// word, the pick-list's row, the roster's selected member, Modify's
// highlighted score. The colours stay what the points above made them, so
// the lit word is a yellow block and its key letter a white one. A face's
// row is in DL by then: the faces' points are the instructions after the
// fetches, which run before the stores.
//
// **Two other seams draw a selection of their own.** `menu-cursor` draws
// the main menu's cursor row, and the journal its listing's cursor row and
// the lit word of its bar, through the program's string routine in a batch
// (seam.h). Those calls return to the batch's own address, and each sets
// `selection_mark` in the high half of the colour word it pushes: the string
// routine reads the low byte, so the program never sees it, and the store
// inverts what a marked call draws (docs/seams.md §10).
//
//
// The fidelity claim (docs/seams.md §8.5)
// ---------------------------------------
//
// On, the seam is seen the first time a highlight is drawn: a command bar
// has one, and the party roster has a selected member, from the first
// screen that shows either. There is no "on and untriggered", so the pair
// is a `contrast` (`quiet-select-yellow` against `quiet`), the shape the
// faces' pair has. What the contrast may differ in is the display and the
// video memory, and the points' own stack words, which sit where the
// program leaves them. Off, the engine is not consulted (§7).
//
//
// What it is not yet, at the point of definition (docs/seams.md §8.5)
// -------------------------------------------------------------------
//
// **On Curse of the Azure Bonds** (#555) the blitter takes the paper's
// colour as well as the ink's, writes one page, and masks the two with the
// glyph's row in AH from a path it calls near; and the program draws its
// own highlight, the bar's group and the list's row, as black ink on
// `color_hi`'s paper. The points there take the colour off the paper and
// hand the decided one to the ink, and the one row write inverts the mask,
// so a selection is the same block (`highlight_on_paper`, `row_write_depth`,
// docs/modern-controls.md). Its colour is the program's own highlight's,
// white, not the baseline's yellow (the profile's `selection_colour`): a
// bar's lit word is the white block the program draws, and the roster's
// selected member, Modify's score and the seams' own selections are white
// blocks beside it. Every "yellow" below is the selection's colour there.
//
// **On Secret of the Silver Blades** (#609) the mechanism is Curse's, with
// the program's own facts in its row: the same blitter and string routine,
// the highlight on paper, white. Two draws more: the routine that draws one
// member's row again (a picker's step) has a selected-member arm of its
// own, and Modify's score draws a mark beside a score that differs from the
// character's own. A bar whose text has no command letter (the treasure
// notice's `press <enter>/<return> to continue`) is given a group from
// position 0 by the program and drawn as a white block; the leaf's reading
// finds no key there, so the points decline it and it is the program's
// block, with no margin.
//
// **On Pools of Darkness** the draws are Secret's and the screen is mode
// 13h, a byte a pixel. The blitter's path stores each pixel in its ink or
// its paper, so a block is the two arguments changed over once a cell
// (`cell_begun`) and no row is inverted; the margins are bytes read and
// written (`linear_screen`), on the one page there is. The bar's colours
// are bytes of the data segment, and a bar may take two rows. Set up for
// another adapter the program keeps its own highlight and this piece does
// nothing.
//
// **On Treasures of the Savage Frontier** a selection is white letters and
// nothing else, and the letters are pictures over a picture of the paper
// (glyph_pictures.h). A cell of a selection is filled in the selection's
// colour before the program draws its letter in it, in black and without its
// shadow (`lettering`); a cell that was one and is drawn again as another
// text gets its paper back first, which the program had no need to do. The
// letters are in columns 0 to 6, so the margin outside the block is on its
// left, and what is painted over and put back is the paper.
//
// The selection already on the screen at a switch keeps its colour until
// the program draws it again, as a face does. While the seam is switched
// off and stopping (another piece giving back what only the program can
// draw, #665), the colour points leave the program's colours and the
// stores invert nothing, so what is drawn then, the give-back included, is
// drawn as with the seam off; the margin's points go on settling. The icon editor's cell cursor
// (a box drawn on a grid of pixels, in a colour that has to show against
// the art) and the combat grid's aim cursor are movable and are not a
// selection among text, and are left as the program draws them.

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

#include "amberfolio/cpu/address.h"
#include "amberfolio/cpu/processor.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/glyph_pictures.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_map.h"
#include "amberfolio/machine/overlay.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/machine/screen_text.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/selection_margin.h"
#include "amberfolio/machine/service_floor.h"
#include "seam_builtin.h"
#include "seam_menu_bar.h"

namespace amberfolio::machine {
namespace {

// --- The program's colours --------------------------------------------------

constexpr std::uint8_t colour_yellow = 0x0E;
constexpr std::uint8_t colour_white = 0x0F;
constexpr std::uint8_t colour_magenta = 0x0D;
constexpr std::uint8_t colour_green = 0x0A;

// --- One program's facts ----------------------------------------------------

/// Where a call's words are, as distances from the top of the stack at the
/// call: the colour the routine draws in, the colour of the paper behind it
/// (zero where the routine takes none: it then draws on black), and the cell.
struct call_shape {
  std::uint16_t colour;
  std::uint16_t paper;
  std::uint16_t row;
  std::uint16_t column;
};

/// What this piece needs to know about one program, apart from its profile
/// (the modules, the pick-list's call into the menu-bar routine, the data
/// segment): the calls that draw a selection, the blitter's own
/// instructions, and the shape of the two calls a selection is drawn with.
struct select_yellow_facts {
  const program_profile& profile;

  /// In the profile's `menu_overlay`: the bar leaf's three glyph calls (the
  /// highlighted group's, a command letter outside it, any other character
  /// outside it), and the pick-list's highlight-on leaf's string call.
  std::uint32_t bar_group_call;
  std::uint32_t bar_letter_call;
  std::uint32_t bar_rest_call;
  std::uint32_t list_row_call;

  /// In the menu-bar routine's frame, below its BP: the bar, a Pascal
  /// string; its length (a byte of its own); and the group table, a first
  /// and a last position to a group, the first at
  /// `caller - caller_groups + 2g`. And in the leaf's, the position of the
  /// character it is drawing.
  std::uint16_t caller_bar;
  std::uint16_t caller_bar_length;
  std::uint16_t caller_groups;
  std::uint16_t leaf_index;

  /// The longest bar, in characters.
  std::uint8_t longest_bar;

  /// Where the bar's two colours are: words above the menu-bar routine's
  /// BP, or, on a program whose routine takes none, bytes of the data
  /// segment. The list's highlighted row is drawn in the same bright there.
  std::uint16_t data_colour_lo;
  std::uint16_t data_colour_hi;

  /// Whether a bar may take two rows, the last two of the screen: an `@` in
  /// it ends the first, and is no more a character of a word than a space.
  bool two_row_bars;

  /// Whether the program draws its own highlight, the bar's group and the
  /// list's row, as paper in the highlight's colour with the ink black. A
  /// program that does draws a selection the seam's way already, but in its
  /// own colour.
  bool highlight_on_paper;

  /// In the profile's `summary_overlay`: the string call at the roster
  /// drawer's selected-member arm, the instruction after the colour of a
  /// hit-point value is chosen, and the string call that draws it.
  std::uint32_t roster_selected_call;
  std::uint32_t hit_points_chosen;
  std::uint32_t hit_points_string_call;
  /// The hit points' draw's frame: its argument that says highlighted, a
  /// byte this far above BP, and the colour it chooses, a local this far
  /// below BP.
  std::uint16_t hit_points_highlighted;
  std::uint16_t hit_points_local_colour;
  /// In the same module, a routine that draws one member's row again (the
  /// one a picker steps the selection with): the string call at its
  /// selected-member arm, and its frame's column and row bytes below BP (the
  /// member's far pointer is where the drawer's is). Zero where there is no
  /// such routine.
  std::uint32_t row_selected_call;
  std::uint16_t row_selected_column;
  std::uint16_t row_selected_row;

  /// In the profile's `view_overlay`: the instruction after an ability
  /// score's colour is chosen, and the string calls of the score, of
  /// exceptional strength's percentage and, where the program draws one, of
  /// the mark beside a score that differs from the character's own (zero
  /// where it does not).
  std::uint32_t score_chosen;
  std::uint32_t score_string_call;
  std::uint32_t percentage_string_call;
  std::uint32_t mark_string_call;
  /// The colour it chooses, a local this far below its BP.
  std::uint16_t score_local_colour{0x2B};

  /// In the profile's `roster_overlay`: the string call that draws the
  /// character editor's name field highlighted, in light magenta at the
  /// sheet's first cell, or zero where the editor has no name field.
  std::uint32_t name_string_call;

  /// The resident image: the blitter's EGA row writes, one per page it
  /// draws to, each the instruction that stores (or masks with) the row;
  /// the register the row is in there; and how many BP frames below the
  /// blitter's own the writes are (zero where the blitter writes the rows
  /// itself, one where it calls a path per adapter, near, with a frame).
  std::array<std::uint32_t, 2> row_writes;
  std::size_t row_write_count;
  cpu::reg8 row_register;
  unsigned row_write_depth;

  /// On a program that draws its text in mode 13h, zero on any other: the
  /// blitter's VGA path once its frame is up and before it stores a pixel,
  /// where its ink and paper arguments are, above its BP, and the data
  /// segment's byte that says which adapter it draws for. Such a program
  /// has no row write a block is made at: the two colours change places.
  std::uint32_t cell_begun;
  std::uint16_t cell_ink;
  std::uint16_t cell_paper;
  std::uint16_t data_adapter;

  /// On a program whose glyphs are pictures, all zero on any other: in the
  /// path that draws one, the instruction after its frame is up; the
  /// instruction with a pixel that is drawn in AL, and the one that goes on to
  /// the next without drawing it; and in the frame, above BP, the colour (a
  /// byte pushed as a word) and the cell's top and left pixel. The path is
  /// `row_write_depth` frames below the blitter's own, and the frame between
  /// them returns to `picture_return`, a far one, when the blitter called.
  struct lettering_path {
    std::uint32_t cell_begun{0};
    std::uint32_t pixel_chosen{0};
    std::uint32_t pixel_done{0};
    std::uint32_t picture_return{0};
    std::uint16_t colour{0};
    std::uint16_t top{0};
    std::uint16_t left{0};
  } lettering{};

  /// The resident image: the blitter's step to the next cell, `inc` of its
  /// column argument once a cell is drawn on the EGA; the rectangle fill's
  /// epilogue, `mov sp, bp`, once the rectangle is filled; and the picture
  /// drawer's, once a picture is drawn at a cell.
  std::uint32_t cell_drawn;
  std::uint32_t rectangle_filled;
  std::uint32_t picture_drawn;

  /// A second rectangle fill's end, or zero; and the frame both have.
  std::uint32_t rectangle_cleared;
  bool fill_takes_a_page;
  bool fill_takes_a_colour{true};

  /// How much further above its BP the picture drawer's arguments are than
  /// where most programs have them: one takes a picture's number first.
  std::uint16_t picture_frame_shift{0};
  /// A second picture drawer's end, its frame like the first's, or zero.
  std::uint32_t second_picture_drawn{0};

  /// Which side of a block its outer margin is on (selection_margin.h).
  selection_margins::side margin_side{selection_margins::side::right};

  /// The string routine's call into the blitter, as the image offset of the
  /// instruction after it: the routine pushes CS and calls near, so the
  /// blitter's frame holds a far return like any other.
  std::uint32_t string_glyph_return;

  /// The glyph blitter's call and the string routine's. Each also takes,
  /// from the top, words this seam reads the same on every program: the
  /// blitter a fold flag, the character and a count; the string routine the
  /// string's offset and segment.
  call_shape glyph;
  call_shape string;

  /// The display pages the blitter draws a glyph to: the data segment's
  /// words that hold their segments, or, where it draws to one fixed
  /// segment, that segment and zero words.
  std::array<std::uint16_t, 2> data_page_segments;
  std::uint16_t fixed_page_segment;

  /// Where the picture drawer is. The blitter and the string routine are in
  /// the profile's `text_overlay` and the fills in its `frames_overlay`.
  /// Each is the resident image on every program but the last.
  seam_module picture_module = resident_image;

  /// What `data_adapter` holds for a VGA.
  std::uint8_t adapter_vga = 2;

  /// The colour the character editor draws its selected value and name in.
  std::uint8_t editor_highlight = colour_magenta;
};

/// Pool of Radiance: the baseline edition (program_profile.h). The bar leaf
/// and the pick-list are overlay 25's, the roster drawer and the hit points'
/// draw resident, Modify's score overlay 19's (the character sheet's: file
/// offset 135226, 11026 bytes, its word `0x0860`). The blitter (paragraph
/// `0x709`, `0x01DF`) writes each row to both pages itself, from DL.
constexpr select_yellow_facts pool_of_radiance_select_yellow{
    .profile = pool_of_radiance,
    .bar_group_call = 0x0273,
    .bar_letter_call = 0x02CA,
    .bar_rest_call = 0x0305,
    .list_row_call = 0x09FD,
    .caller_bar = 0x53,
    .caller_bar_length = 0x64,
    .caller_groups = 0x8F,
    .leaf_index = 1,
    .longest_bar = 0x28,
    .data_colour_lo = 0,
    .data_colour_hi = 0,
    .two_row_bars = false,
    .highlight_on_paper = false,
    .roster_selected_call = 0x13AF,
    .hit_points_chosen = 0x153F,
    .hit_points_string_call = 0x155E,
    .hit_points_highlighted = 6,
    .hit_points_local_colour = 1,
    .row_selected_call = 0,
    .row_selected_column = 0,
    .row_selected_row = 0,
    .score_chosen = 0x0918,
    .score_string_call = 0x0976,
    .percentage_string_call = 0x0A41,
    .mark_string_call = 0,
    .name_string_call = 0,
    .row_writes = {0x74A2, 0x74C8},
    .row_write_count = 2,
    .row_register = cpu::reg8::dl,
    .row_write_depth = 0,
    .cell_begun = 0,
    .cell_ink = 0,
    .cell_paper = 0,
    .data_adapter = 0,
    .cell_drawn = 0x7667,
    .rectangle_filled = 0x71FB,
    .picture_drawn = 0x618C,
    .rectangle_cleared = 0,
    .fill_takes_a_page = true,
    .string_glyph_return = 0x7724,
    .glyph = {.colour = 6, .paper = 0, .row = 8, .column = 0x0A},
    .string = {.colour = 4, .paper = 0, .row = 6, .column = 8},
    .data_page_segments = {0x4A16, 0x4A18},
    .fixed_page_segment = 0};

/// Curse of the Azure Bonds (#555). The bar leaf and the pick-list are
/// overlay 27's, the roster drawer and the hit points' draw overlay 25's,
/// Modify's score overlay 20's. Its blitter (paragraph `0x4CE`, `0x01DF`)
/// takes the paper's colour after the colour, copies the glyph and calls a
/// path per adapter, near, with a frame: the EGA path draws one page, the
/// fixed `0xA000`, masking the paper and the ink with the row in AH. The
/// program draws its own highlight, the bar's group and the list's row, as
/// paper in the highlight's colour.
constexpr select_yellow_facts curse_select_yellow{
    .profile = curse_of_the_azure_bonds,
    .bar_group_call = 0x0285,
    .bar_letter_call = 0x02DF,
    .bar_rest_call = 0x031D,
    .list_row_call = 0x0AFC,
    .caller_bar = 0x53,
    .caller_bar_length = 0x64,
    .caller_groups = 0x8F,
    .leaf_index = 1,
    .longest_bar = 0x28,
    .data_colour_lo = 0,
    .data_colour_hi = 0,
    .two_row_bars = false,
    .highlight_on_paper = true,
    .roster_selected_call = 0x0853,
    .hit_points_chosen = 0x09E6,
    .hit_points_string_call = 0x0A08,
    .hit_points_highlighted = 6,
    .hit_points_local_colour = 1,
    .row_selected_call = 0,
    .row_selected_column = 0,
    .row_selected_row = 0,
    .score_chosen = 0x09C5,
    .score_string_call = 0x0A2A,
    .percentage_string_call = 0x0AF8,
    .mark_string_call = 0,
    .name_string_call = 0x2775,
    .row_writes = {0x5A93, 0},
    .row_write_count = 1,
    .row_register = cpu::reg8::ah,
    .row_write_depth = 1,
    .cell_begun = 0,
    .cell_ink = 0,
    .cell_paper = 0,
    .data_adapter = 0,
    .cell_drawn = 0x4F98,
    .rectangle_filled = 0x4E4B,
    .picture_drawn = 0x3542,
    .rectangle_cleared = 0,
    .fill_takes_a_page = true,
    .string_glyph_return = 0x509B,
    .glyph = {.colour = 8, .paper = 6, .row = 0x0A, .column = 0x0C},
    .string = {.colour = 6, .paper = 4, .row = 8, .column = 0x0A},
    .data_page_segments = {},
    .fixed_page_segment = 0xA000};

/// Secret of the Silver Blades (#609). Curse of the Azure Bonds' mechanism
/// throughout, one compiler generation on. The bar leaf (`0x01D0`) and the
/// list routine (`0x1565`) are overlay 29's, the leaf the same routine with
/// the caller's bar length and group table four bytes further down its
/// frame; the roster drawer, its one-row redraw and the hit points' draw
/// overlay 27's; Modify's score overlay 22's and its name field overlay
/// 20's. The blitter (paragraph `0x540`, `0x01E7`) and its EGA path are
/// Curse's instruction for instruction, the program draws its highlight on
/// paper as Curse's does, and the hit points' draw takes one argument more
/// (whether to draw the maximum after the value), so its highlighted byte
/// is at `BP+8` and its colour a local below a 256-byte buffer.
constexpr select_yellow_facts secret_select_yellow{
    .profile = secret_of_the_silver_blades,
    .bar_group_call = 0x0271,
    .bar_letter_call = 0x02CB,
    .bar_rest_call = 0x0309,
    .list_row_call = 0x104B,
    .caller_bar = 0x53,
    .caller_bar_length = 0x68,
    .caller_groups = 0x93,
    .leaf_index = 1,
    .longest_bar = 0x28,
    .data_colour_lo = 0,
    .data_colour_hi = 0,
    .two_row_bars = false,
    .highlight_on_paper = true,
    .roster_selected_call = 0x08A9,
    .hit_points_chosen = 0x0BD5,
    .hit_points_string_call = 0x0C0D,
    .hit_points_highlighted = 8,
    .hit_points_local_colour = 0x101,
    .row_selected_call = 0x0A34,
    .row_selected_column = 9,
    .row_selected_row = 0x0A,
    .score_chosen = 0x0AF9,
    .score_string_call = 0x0B5E,
    .percentage_string_call = 0x0C2C,
    .mark_string_call = 0x0C8E,
    .name_string_call = 0x256B,
    .row_writes = {0x62B4, 0},
    .row_write_count = 1,
    .row_register = cpu::reg8::ah,
    .row_write_depth = 1,
    .cell_begun = 0,
    .cell_ink = 0,
    .cell_paper = 0,
    .data_adapter = 0,
    .cell_drawn = 0x56C0,
    .rectangle_filled = 0x5573,
    .picture_drawn = 0x3CBE,
    .rectangle_cleared = 0,
    .fill_takes_a_page = true,
    .string_glyph_return = 0x57D4,
    .glyph = {.colour = 8, .paper = 6, .row = 0x0A, .column = 0x0C},
    .string = {.colour = 6, .paper = 4, .row = 8, .column = 0x0A},
    .data_page_segments = {},
    .fixed_page_segment = 0xA000};

/// Pools of Darkness. Secret of the Silver Blades' draws again, at this
/// program's addresses: the bar leaf (`0x025A`) and the list's (`0x192D`)
/// are overlay 28's, the roster drawer, its one-row redraw and the hit
/// points' draw overlay 25's, Modify's score overlay 20's and its name
/// field overlay 16's. Three things differ. The bar routine takes no
/// colours: the plain, the prompt and the lit are bytes of the data
/// segment. A bar may take two rows. And the screen is mode 13h, a byte a
/// pixel: the blitter (paragraph `0x47F`, `0x01DF`) calls a path that
/// stores each pixel in the ink or the paper, so a block is the two
/// changed over, once a cell.
constexpr select_yellow_facts pools_select_yellow{
    .profile = pools_of_darkness,
    .bar_group_call = 0x0349,
    .bar_letter_call = 0x03A3,
    .bar_rest_call = 0x03E0,
    .list_row_call = 0x19C0,
    .caller_bar = pools_of_darkness.menu_local_bar,
    .caller_bar_length = pools_of_darkness.menu_local_bar,
    .caller_groups = 0x17B,
    .leaf_index = 3,
    .longest_bar = 0x51,
    .data_colour_lo = 0xAB36,
    .data_colour_hi = 0xAB38,
    .two_row_bars = true,
    .highlight_on_paper = true,
    .roster_selected_call = 0x08A6,
    .hit_points_chosen = 0x0BDA,
    .hit_points_string_call = 0x0C12,
    .hit_points_highlighted = 8,
    .hit_points_local_colour = 0x101,
    .row_selected_call = 0x0A36,
    .row_selected_column = 9,
    .row_selected_row = 0x0A,
    .score_chosen = 0x0AFC,
    .score_string_call = 0x0B61,
    .percentage_string_call = 0x0C2F,
    .mark_string_call = 0x0C91,
    .name_string_call = 0x25AC,
    .row_writes = {},
    .row_write_count = 0,
    .row_register = cpu::reg8::al,
    .row_write_depth = 1,
    .cell_begun = 0x59C2,
    .cell_ink = 0x0A,
    .cell_paper = 8,
    .data_adapter = 0x8834,
    .cell_drawn = 0x4AEA,
    .rectangle_filled = 0x56EC,
    .picture_drawn = 0x2D27,
    .rectangle_cleared = 0x17CA,
    .fill_takes_a_page = false,
    .string_glyph_return = 0x4BBB,
    .glyph = {.colour = 8, .paper = 6, .row = 0x0A, .column = 0x0C},
    .string = {.colour = 6, .paper = 4, .row = 8, .column = 0x0A},
    .data_page_segments = {},
    .fixed_page_segment = 0xA000};

/// Champions of Krynn. Secret of the Silver Blades' draws at this program's
/// addresses: the bar leaf (`0x01E9`) and the list's are overlay 27's, the
/// roster drawer and the hit points' draw overlay 25's, Modify's score
/// overlay 20's and its name field overlay 19's. No routine draws one row
/// of the roster again.
constexpr select_yellow_facts champions_select_yellow{
    .profile = champions_of_krynn,
    .bar_group_call = 0x028A,
    .bar_letter_call = 0x02E4,
    .bar_rest_call = 0x0322,
    .list_row_call = 0x0FC5,
    .caller_bar = 0x53,
    .caller_bar_length = 0x68,
    .caller_groups = 0x93,
    .leaf_index = 1,
    .longest_bar = 0x28,
    .data_colour_lo = 0,
    .data_colour_hi = 0,
    .two_row_bars = false,
    .highlight_on_paper = true,
    .roster_selected_call = 0x08A1,
    .hit_points_chosen = 0x0A3C,
    .hit_points_string_call = 0x0A74,
    .hit_points_highlighted = 8,
    .hit_points_local_colour = 0x101,
    .row_selected_call = 0,
    .row_selected_column = 0,
    .row_selected_row = 0,
    .score_chosen = 0x0B67,
    .score_string_call = 0x0BCC,
    .percentage_string_call = 0x0C9A,
    .mark_string_call = 0x0CFC,
    .name_string_call = 0x2812,
    .row_writes = {0x5FFF, 0},
    .row_write_count = 1,
    .row_register = cpu::reg8::ah,
    .row_write_depth = 1,
    .cell_begun = 0,
    .cell_ink = 0,
    .cell_paper = 0,
    .data_adapter = 0,
    .cell_drawn = 0x54C8,
    .rectangle_filled = 0x537B,
    .picture_drawn = 0x3AD2,
    .rectangle_cleared = 0,
    .fill_takes_a_page = true,
    .string_glyph_return = 0x55DA,
    .glyph = {.colour = 8, .paper = 6, .row = 0x0A, .column = 0x0C},
    .string = {.colour = 6, .paper = 4, .row = 8, .column = 0x0A},
    .data_page_segments = {},
    .fixed_page_segment = 0xA000};

/// Death Knights of Krynn. Pools of Darkness' menus and rosters, the bar's
/// colours bytes of the data segment and two rows to a bar, on Secret of the
/// Silver Blades' screen: the blitter (paragraph `0x4E4`, `0x01F5`) and its
/// EGA path are that program's, so a block is made at the row write.
constexpr select_yellow_facts knights_select_yellow{
    .profile = death_knights_of_krynn,
    .bar_group_call = 0x034D,
    .bar_letter_call = 0x03A8,
    .bar_rest_call = 0x03E6,
    .list_row_call = 0x17A0,
    .caller_bar = death_knights_of_krynn.menu_local_bar,
    .caller_bar_length = death_knights_of_krynn.menu_local_bar,
    .caller_groups = 0x16A,
    .leaf_index = 3,
    .longest_bar = 0x51,
    .data_colour_lo = 0xC148,
    .data_colour_hi = 0xC14A,
    .two_row_bars = true,
    .highlight_on_paper = true,
    .roster_selected_call = 0x0878,
    .hit_points_chosen = 0x0BAC,
    .hit_points_string_call = 0x0BE4,
    .hit_points_highlighted = 8,
    .hit_points_local_colour = 0x101,
    .row_selected_call = 0x0A09,
    .row_selected_column = 9,
    .row_selected_row = 0x0A,
    .score_chosen = 0x0AC5,
    .score_string_call = 0x0B2A,
    .percentage_string_call = 0x0BF8,
    .mark_string_call = 0x0C5A,
    .name_string_call = 0x2520,
    .row_writes = {0x5C7E, 0},
    .row_write_count = 1,
    .row_register = cpu::reg8::ah,
    .row_write_depth = 1,
    .cell_begun = 0,
    .cell_ink = 0,
    .cell_paper = 0,
    .data_adapter = 0,
    .cell_drawn = 0x510E,
    .rectangle_filled = 0x4FD0,
    .picture_drawn = 0x36BD,
    .rectangle_cleared = 0,
    .fill_takes_a_page = true,
    .string_glyph_return = 0x5222,
    .glyph = {.colour = 8, .paper = 6, .row = 0x0A, .column = 0x0C},
    .string = {.colour = 6, .paper = 4, .row = 8, .column = 0x0A},
    .data_page_segments = {},
    .fixed_page_segment = 0xA000};

/// Gateway to the Savage Frontier. Champions of Krynn's menus and Secret of
/// the Silver Blades' rosters on Pools of Darkness' screen, a byte a pixel,
/// and what the older programs keep resident in overlays: the blitter and
/// the string routine in the text's, the one fill in the frames', the picture
/// drawer in the pictures'. The bars' colours are the routine's arguments,
/// which it copies to the data segment for every draw to take them from; a
/// bar may take two rows; and the editor draws its selected value white where
/// the others draw it light magenta.
constexpr select_yellow_facts gateway_select_yellow{
    .profile = gateway_to_the_savage_frontier,
    .bar_group_call = 0x0557,
    .bar_letter_call = 0x05AF,
    .bar_rest_call = 0x05EB,
    .list_row_call = 0x1AE4,
    .caller_bar = gateway_to_the_savage_frontier.menu_local_bar,
    .caller_bar_length = 0x87,
    .caller_groups = 0xB2,
    .leaf_index = 1,
    .longest_bar = 0x50,
    .data_colour_lo = 0x85B8,
    .data_colour_hi = 0x85B9,
    .two_row_bars = true,
    .highlight_on_paper = true,
    .roster_selected_call = 0x09A1,
    .hit_points_chosen = 0x0B91,
    .hit_points_string_call = 0x0BB3,
    .hit_points_highlighted = 6,
    .hit_points_local_colour = 1,
    .row_selected_call = 0x0CF6,
    .row_selected_column = 9,
    .row_selected_row = 0x0A,
    .score_chosen = 0x0AD8,
    .score_string_call = 0x0B3D,
    .percentage_string_call = 0x0C0B,
    .mark_string_call = 0,
    .score_local_colour = 0x2C,
    .name_string_call = 0x2A1F,
    .row_writes = {},
    .row_write_count = 0,
    .row_register = cpu::reg8::al,
    .row_write_depth = 1,
    .cell_begun = 0x138C,
    .cell_ink = 8,
    .cell_paper = 6,
    .data_adapter = 0x5DB6,
    .cell_drawn = 0x03BB,
    .rectangle_filled = 0x0BCE,
    .picture_drawn = 0x16CA,
    .rectangle_cleared = 0,
    .fill_takes_a_page = false,
    .string_glyph_return = 0x048C,
    .glyph = {.colour = 8, .paper = 6, .row = 0x0A, .column = 0x0C},
    .string = {.colour = 6, .paper = 4, .row = 8, .column = 0x0A},
    .data_page_segments = {},
    .fixed_page_segment = 0xA000,
    .picture_module = gateway_to_the_savage_frontier_modules::pictures,
    .adapter_vga = 3,
    .editor_highlight = colour_white};

/// Treasures of the Savage Frontier. Pools of Darkness' menus and rosters:
/// the bar leaf (`0x04A2`) and the list's (`0x1AFB`) are overlay 31's, the
/// roster drawer, its one-row redraw and the hit points' draw overlay 28's,
/// Modify's score overlay 23's and its name field overlay 19's. The program
/// draws no highlight but its white, and its letters are pictures: the
/// blitter (paragraph `0x624`, `0x0222`) calls the program's picture routine,
/// and that the path at `0x6175`.
constexpr select_yellow_facts treasures_select_yellow{
    .profile = treasures_of_the_savage_frontier,
    .bar_group_call = 0x05C4,
    .bar_letter_call = 0x0648,
    .bar_rest_call = 0x0685,
    .list_row_call = 0x1C10,
    .caller_bar = treasures_of_the_savage_frontier.menu_local_bar,
    .caller_bar_length = treasures_of_the_savage_frontier.menu_local_bar,
    .caller_groups = 0x160,
    .leaf_index = 3,
    .longest_bar = 0x51,
    .data_colour_lo = 0xA220,
    .data_colour_hi = 0xA222,
    .two_row_bars = true,
    .highlight_on_paper = false,
    .roster_selected_call = 0x0942,
    .hit_points_chosen = 0x0CA2,
    .hit_points_string_call = 0x0CDA,
    .hit_points_highlighted = 8,
    .hit_points_local_colour = 0x101,
    .row_selected_call = 0x0AEE,
    .row_selected_column = 9,
    .row_selected_row = 0x0A,
    .score_chosen = 0x0B82,
    .score_string_call = 0x0BE7,
    .percentage_string_call = 0x0CB5,
    .mark_string_call = 0x0D17,
    .score_local_colour = 0x2C,
    .name_string_call = 0x2687,
    .row_writes = {},
    .row_write_count = 0,
    .row_register = cpu::reg8::al,
    .row_write_depth = 2,
    .cell_begun = 0,
    .cell_ink = 0,
    .cell_paper = 0,
    .data_adapter = 0x7E4C,
    .lettering = {.cell_begun = 0x6178,
                  .pixel_chosen = 0x61A0,
                  .pixel_done = 0x61AD,
                  .picture_return = 0x64DA,
                  .colour = 8,
                  .top = 0x10,
                  .left = 0x12},
    .cell_drawn = 0x64DA,
    .rectangle_filled = 0x18CE,
    .picture_drawn = 0x35DA,
    .rectangle_cleared = 0x1877,
    .fill_takes_a_page = false,
    .fill_takes_a_colour = false,
    .picture_frame_shift = 2,
    .second_picture_drawn = 0x4CD4,
    .margin_side = selection_margins::side::left,
    .string_glyph_return = 0x65E8,
    .glyph = {.colour = 8, .paper = 6, .row = 0x0A, .column = 0x0C},
    .string = {.colour = 6, .paper = 4, .row = 8, .column = 0x0A},
    .data_page_segments = {},
    .fixed_page_segment = 0xA000};

// --- The calls a store follows back to --------------------------------------

/// Every call below is a direct far call, five bytes, so the return address
/// a callee's frame holds is the call's offset and five.
constexpr std::uint32_t far_call = 5;

// --- The frames the points read ---------------------------------------------
//
// The same on every program this build knows: the bar leaf, the list leaf,
// the roster drawer and Modify's two draws are one routine each, built for
// each game. Where a later program's frame has moved, the offset is a
// member of the program's row instead (`select_yellow_facts`).

/// The bar leaf's frame, above BP: the caller's BP, as the near argument
/// the leaf reaches the caller's locals through. In the caller's frame, at
/// BP + 0x0E, the colour it was handed for letters and the highlight.
constexpr std::uint16_t leaf_caller_bp = 6;
constexpr std::uint16_t caller_colour_hi = 0x0E;
constexpr std::uint16_t caller_colour_lo = 0x10;

/// The menu-bar routine's frame, above its BP: the far return address into
/// whoever called it.
constexpr std::uint16_t caller_return_ip = 2;
constexpr std::uint16_t caller_return_cs = 4;

/// The leaf's argument, the group the highlight is on (a byte at BP + 8).
/// Its position in the bar (one-based) and the caller's bar and group table
/// are the row's.
constexpr std::uint16_t leaf_group = 8;

/// The glyph blitter's call, from the top of the stack: a fold flag, the
/// character and a count, then the program's own `call_shape`.
constexpr std::uint16_t glyph_fold = 0;
constexpr std::uint16_t glyph_character = 2;
constexpr std::uint16_t glyph_count = 4;
constexpr std::uint16_t bar_row = 0x18;
/// What ends the first row of a two-row bar.
constexpr std::uint8_t row_break = '@';

/// The string drawer's call, from the top of the stack: the string's offset
/// and segment, then the program's own `call_shape`.
constexpr std::uint16_t string_offset = 0;
constexpr std::uint16_t string_segment = 2;

/// The list leaf's frame: its context's near pointer at BP + 6, and the
/// colour it draws a highlighted row in at +0x20 of that context.
constexpr std::uint16_t list_context = 6;
constexpr std::uint16_t list_colour_hi = 0x20;

/// The roster drawer's frame, below BP: the column and row bytes of the
/// cell it is drawing at and the far pointer to the member (offset, then
/// segment).
constexpr std::uint16_t roster_column = 5;
constexpr std::uint16_t roster_row = 6;
constexpr std::uint16_t roster_member = 4;

/// Modify's ability score draw: the first argument is above BP at +6 (a
/// nonzero byte means "highlighted"), and the colour is a local, below BP,
/// where the row says. The hit points' draw keeps the same two.
constexpr std::uint16_t score_highlighted = 6;

/// A callee's frame, above its BP: the caller's BP, the far return address
/// (offset, then segment) and the first of the arguments, the last pushed.
constexpr std::uint16_t frame_saved_bp = 0;
constexpr std::uint16_t frame_return_ip = 2;
constexpr std::uint16_t frame_return_cs = 4;
constexpr std::uint16_t frame_arguments = 6;

/// The rectangle fill's frame: from BP + 6, the fill, the page, then the
/// bottom, right, top and left cells.
constexpr std::uint16_t fill_page = 8;
constexpr std::uint16_t fill_bottom = 0x0A;

/// Pools of Darkness has two fills, and neither takes a page: the clear's
/// frame from BP + 6 is the bottom, right, top and left cells, and the
/// other's is the fill and then those four.
constexpr std::uint16_t clear_bottom = 6;
constexpr std::uint16_t pageless_fill_bottom = 8;

/// The picture drawer's frame: from BP + 6, the picture's far pointer
/// (offset, then segment), then the row and the column of its top-left
/// cell. A picture starts with its height in lines and its width in bytes,
/// a byte being one cell's width on the EGA.
constexpr std::uint16_t picture_pointer = 6;
constexpr std::uint16_t picture_row = 0x0A;
constexpr std::uint16_t picture_column = 0x0C;
constexpr std::uint16_t picture_lines = 0;
constexpr std::uint16_t picture_bytes = 2;

/// The display pages: a page is `0xA000` and the next is `0x200` paragraphs
/// on (the fill's page select).
constexpr std::uint16_t first_page_segment = 0xA000;
constexpr std::uint16_t page_paragraphs = 0x200;

// --- Reading the machine ----------------------------------------------------

struct stack {
  cpu::processor& cpu;
  std::uint16_t ss;
  std::uint16_t sp;
  std::uint16_t bp;

  /// A word pushed as a word: an offset, a segment, a column.
  [[nodiscard]] std::uint16_t top(std::uint16_t distance) const {
    return cpu.read_word(ss, static_cast<std::uint16_t>(sp + distance));
  }
  /// A byte pushed as a register: the low half of the word.
  [[nodiscard]] std::uint8_t top_byte(std::uint16_t distance) const {
    return cpu.read_byte(ss, static_cast<std::uint16_t>(sp + distance));
  }
  void set_top_byte(std::uint16_t distance, std::uint8_t value) const {
    cpu.write_byte(ss, static_cast<std::uint16_t>(sp + distance), value);
  }
  [[nodiscard]] std::uint16_t above_bp(std::uint16_t distance) const {
    return cpu.read_word(ss, static_cast<std::uint16_t>(bp + distance));
  }
  [[nodiscard]] std::uint16_t word_below_bp(std::uint16_t distance) const {
    return cpu.read_word(ss, static_cast<std::uint16_t>(bp - distance));
  }
  [[nodiscard]] std::uint8_t byte_below_bp(std::uint16_t distance) const {
    return cpu.read_byte(ss, static_cast<std::uint16_t>(bp - distance));
  }
  [[nodiscard]] std::uint8_t byte_above_bp(std::uint16_t distance) const {
    return cpu.read_byte(ss, static_cast<std::uint16_t>(bp + distance));
  }
};

[[nodiscard]] stack stack_of(machine& box) {
  cpu::processor& cpu = box.processor();
  cpu::registers& regs = cpu.regs();
  return {.cpu = cpu,
          .ss = regs[cpu::sreg::ss],
          .sp = regs[cpu::reg16::sp],
          .bp = regs[cpu::reg16::bp]};
}

/// The program's data segment.
template <const select_yellow_facts& F>
[[nodiscard]] std::uint16_t dgroup_of(const seam_context& ctx) {
  return static_cast<std::uint16_t>((ctx.image_base() / 16U) +
                                    F.profile.dgroup_paragraphs);
}

/// Whether the program is drawing for the adapter this row's facts are
/// about. A program with one path has no other; Pools of Darkness set up
/// for an EGA or a Tandy keeps its own highlight, a block already.
template <const select_yellow_facts& F>
[[nodiscard]] bool this_adapter(cpu::processor& cpu, const seam_context& ctx) {
  return F.data_adapter == 0 ||
         cpu.read_byte(dgroup_of<F>(ctx), F.data_adapter) == F.adapter_vga;
}

/// The colour of the paper a call at the top of `s` draws on: the word
/// `distance` from the top, or black for a routine that takes none (a
/// distance of zero, which is never a colour's).
[[nodiscard]] std::uint8_t paper_of(const stack& s, std::uint16_t distance) {
  return distance == 0 ? std::uint8_t{0} : s.top_byte(distance);
}

/// Whether `c` is a character the menu-bar routine takes as a command
/// letter: the class `0-9` and `A-Z`.
[[nodiscard]] constexpr bool is_command_letter(std::uint8_t c) noexcept {
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z');
}

/// Where `module` starts now: the image for the resident image, the segment
/// the manager says for an overlay, or zero while it is not loaded. Zero
/// matches no return: no caller's code is at the bottom of memory.
[[nodiscard]] std::uint32_t module_start(cpu::processor& cpu,
                                         const seam_context& ctx,
                                         const seam_module& module) {
  if (module.is_resident_image()) {
    return ctx.image_base();
  }
  const std::uint16_t segment =
      menu_bar::loaded_at(cpu, ctx, module.load_segment_at);
  return segment == 0 ? 0 : cpu::physical_address(segment, 0);
}

// --- Points 1, 6 and 7: the bar ---------------------------------------------
//
// The leaf draws one character at a time through one of three calls: the
// highlighted group's (point 1), a command letter outside it (point 6) and
// any other character outside it (point 7). Which a character goes through
// is the program's group table, and a **group is not a word**: it runs from
// a command letter to two characters before the next, so on a bar whose
// command letters are not the first letters of its words (a digit at the end
// of one) the program's highlight is a word and a half. The seam draws the
// **word**: the run of characters between spaces that holds the group's
// command letter, and every whole word after it that the group holds too,
// for a script's option is a phrase (`Tell the truth?`, #483). It is yellow, with each command letter in it in the bar's
// bright; every character outside it is drawn as the bar draws the
// unselected, a command letter in the bright and the rest in the dim. The
// three points make the same decision for their own character, so the
// program's table, its highlight byte and its key matching are not touched
// and a character of the word the program left outside the group is lit by
// the point it goes through.
//
// **A bar with one command letter has nothing to choose between**, but its
// one command is what Return takes: the script runner hands every one-choice
// prompt to the routine as such a bar (`Press <enter>/<return> to continue`,
// stored as written here, one capital and the rest lower case, though the
// face draws lower case as capitals), and the walking bar is `Exit` alone.
// So what the program lights of it, its **group** and not the word, is lit
// as a word is: the key white and the rest yellow, as blocks (#483), but for
// a notice, whose capital only starts a sentence: all yellow; a
// character outside the group (a leading space) is drawn as the program
// draws it, the swapped pair below put right. It was left as the program
// draws it until then (#460). **The pick-list's `Exit` is the exception**:
// under a list Return takes the row, which is the selection, so that bar is
// left as drawn. The rule is the number of command letters and not the
// case: the save and load slot bars (`A B C E J`) are all capitals and are
// real choices, one letter to a group.

/// The pair a few callers hand the bar the wrong way round: white for
/// `color_lo` and green for `color_hi`. Left alone the bar draws its
/// non-letter characters white, its command letters green and its
/// highlighted group green, which is the look of every other bar turned
/// inside out. With the seam on such a bar is drawn the way the others are:
/// the rest of each word green, each command letter white (docs/seams.md
/// §10 names the callers, and why the pair is recognised at the drawer and
/// not by caller).
[[nodiscard]] constexpr bool is_swapped(std::uint8_t color_lo,
                                        std::uint8_t color_hi) noexcept {
  return color_lo == colour_white && color_hi == colour_green;
}

/// What a character is drawn in. `in_word` is whether it is in the
/// highlighted word; `swapped` whether the bar is one of the swapped pairs;
/// `selection` the program's selection colour (program_profile.h).
[[nodiscard]] constexpr std::uint8_t bar_colour(
    std::uint8_t character, bool in_word, std::uint8_t color_lo,
    std::uint8_t color_hi, std::uint8_t selection) noexcept {
  const bool swapped = is_swapped(color_lo, color_hi);
  const std::uint8_t bright = swapped ? colour_white : color_hi;
  const std::uint8_t dim = swapped ? colour_green : color_lo;
  if (!is_command_letter(character)) {
    return in_word ? selection : dim;
  }
  // The key stays the bar's bright, unless that is the selection's colour
  // already and the rest of the word is about to be, which would lose it on
  // the baseline. On Curse the bright and the selection are both white, and
  // the word is one white block, as the program draws its own.
  return in_word && bright == selection ? colour_white : bright;
}

/// What a character of a bar with one command letter is drawn in: what the
/// program chose, except that a swapped pair is put the right way round (its
/// bright green becomes white and its dim white green, which is what
/// `bar_colour` does for the characters of a bar that has a selection).
[[nodiscard]] constexpr std::uint8_t unselected_bar_colour(
    std::uint8_t drawn, std::uint8_t color_lo, std::uint8_t color_hi) noexcept {
  if (!is_swapped(color_lo, color_hi)) {
    return drawn;
  }
  return drawn == color_hi ? colour_white : colour_green;
}

/// What a point reads of the bar: the call's own words and the frames of the
/// leaf and of the routine that drew it.
struct bar_call {
  std::uint8_t color_lo{};
  std::uint8_t color_hi{};
  std::uint8_t character{};
  std::uint8_t colour{};
  bool in_word{false};
  bool one_command{false};
  /// A blank with nothing but blanks after it: the program's group of a
  /// one-command bar runs to the bar's end, `A ` at a load bar with one slot.
  bool trailing_blank{false};
  /// A word after the key's, so the bar is a sentence and not a word: the
  /// script runner's notice, `Press <enter>/<return> to continue`.
  bool sentence{false};
};

/// Read the call and work out whether its character is in the word the
/// highlight is on. False if it is not the call these facts describe.
template <const select_yellow_facts& F>
[[nodiscard]] bool read_bar_call(const stack& s, const seam_context& ctx,
                                 bar_call& out) {
  out.colour = s.top_byte(F.glyph.colour);
  out.character = s.top_byte(glyph_character);
  const std::uint8_t row = s.top_byte(F.glyph.row);
  if (s.top_byte(glyph_fold) != 1 || s.top_byte(glyph_count) != 1 ||
      (row != bar_row && !(F.two_row_bars && row == bar_row - 1))) {
    return false;
  }
  const std::uint16_t caller = s.above_bp(leaf_caller_bp);
  const auto at = [&](std::uint16_t offset) {
    return s.cpu.read_byte(s.ss, static_cast<std::uint16_t>(offset));
  };
  if constexpr (F.data_colour_hi != 0) {
    out.color_hi = s.cpu.read_byte(dgroup_of<F>(ctx), F.data_colour_hi);
    out.color_lo = s.cpu.read_byte(dgroup_of<F>(ctx), F.data_colour_lo);
  } else {
    out.color_hi = at(static_cast<std::uint16_t>(caller + caller_colour_hi));
    out.color_lo = at(static_cast<std::uint16_t>(caller + caller_colour_lo));
  }

  // The bar as the routine copied it, the character this call is drawing,
  // and the group the highlight is on.
  const std::uint8_t length =
      at(static_cast<std::uint16_t>(caller - F.caller_bar_length));
  const std::uint8_t index = s.byte_below_bp(F.leaf_index);
  const std::uint8_t group = s.byte_above_bp(leaf_group);
  if (length == 0 || length > F.longest_bar || index < 1 || index > length ||
      group < 1 || group > F.longest_bar / 2) {
    return false;
  }
  const auto bar = [&](std::uint8_t position) {
    const std::uint8_t c =
        at(static_cast<std::uint16_t>(caller - F.caller_bar + position));
    return F.two_row_bars && c == row_break ? std::uint8_t{' '} : c;
  };
  if (bar(index) != out.character) {
    return false;
  }
  const std::uint8_t letter =
      at(static_cast<std::uint16_t>(caller - F.caller_groups + (2U * group)));
  if (letter < 1 || letter > length || bar(letter) == ' ') {
    return false;
  }
  std::uint8_t first = letter;
  while (first > 1 && bar(static_cast<std::uint8_t>(first - 1)) != ' ') {
    --first;
  }
  std::uint8_t last = letter;
  while (last < length && bar(static_cast<std::uint8_t>(last + 1)) != ' ') {
    ++last;
  }
  // And every whole word after it that the program's group holds too: a
  // script's option is a phrase, `Tell the truth?`, one group and one key
  // (#483). A word the group only begins, as on the icon editor's bar,
  // stays out.
  const std::uint8_t group_last = at(
      static_cast<std::uint16_t>(caller - F.caller_groups + (2U * group) + 1U));
  while (last + 1U < length &&
         bar(static_cast<std::uint8_t>(last + 1)) == ' ') {
    auto end = static_cast<std::uint8_t>(last + 2);
    while (end < length && bar(static_cast<std::uint8_t>(end + 1)) != ' ') {
      ++end;
    }
    if (end > group_last || bar(static_cast<std::uint8_t>(last + 2)) == ' ') {
      break;
    }
    last = end;
  }
  out.in_word = index >= first && index <= last;
  unsigned commands = 0;
  for (std::uint8_t position = 1; position <= length; ++position) {
    if (is_command_letter(bar(position))) {
      ++commands;
    }
  }
  out.one_command = commands == 1;
  for (auto position = static_cast<std::uint8_t>(letter + 1);
       position <= length; ++position) {
    if (bar(position) != ' ' &&
        bar(static_cast<std::uint8_t>(position - 1)) == ' ') {
      out.sentence = true;
      break;
    }
  }
  out.trailing_blank = true;
  for (std::uint8_t position = index; position <= length; ++position) {
    if (bar(position) != ' ') {
      out.trailing_blank = false;
      break;
    }
  }
  return true;
}

/// Whether the menu-bar routine drawing this bar was called by the pick-list
/// routine, for the list's `Exit`: the routine's frame is the leaf's caller
/// BP, and its return address is the list's call. Return there takes the
/// list's row, so the bar's one command is not the selection.
template <const select_yellow_facts& F>
[[nodiscard]] bool pick_lists_bar(const stack& s, const seam_context& ctx) {
  const std::uint16_t routine = s.above_bp(leaf_caller_bp);
  const std::uint16_t back = s.cpu.read_word(
      s.ss, static_cast<std::uint16_t>(routine + caller_return_ip));
  const std::uint16_t segment = s.cpu.read_word(
      s.ss, static_cast<std::uint16_t>(routine + caller_return_cs));
  const std::uint16_t list =
      menu_bar::loaded_at(s.cpu, ctx, F.profile.menu_overlay.load_segment_at);
  return back == F.profile.pick_list_bar_return && list != 0 && segment == list;
}

/// Whether a bar with one command lights the character this call draws:
/// the character is in the program's group (the highlighted arm's call),
/// and the bar is not the pick-list's.
template <const select_yellow_facts& F>
[[nodiscard]] bool one_command_lit(const stack& s, const seam_context& ctx,
                                   bool group_arm) {
  return group_arm && !pick_lists_bar<F>(s, ctx);
}

/// One of the three bar points. `which` says which colour the program was
/// about to draw in: the bright for the highlight's arm and the letters', the
/// dim for the rest.
template <const select_yellow_facts& F>
void at_bar(machine& box, seam_context& ctx, bool expect_bright,
            bool group_arm) {
  if (ctx.stopping()) {
    return;  // on its way off: the program's colours (#665).
  }
  const bool needs_colour = group_arm;
  const stack s = stack_of(box);
  if (!this_adapter<F>(s.cpu, ctx)) {
    return;
  }
  bar_call call;
  if (!read_bar_call<F>(s, ctx, call)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  // Where the program draws its highlight on paper, the group's colour is
  // the paper's and the ink is black; everywhere else the paper is black.
  const bool on_paper = F.highlight_on_paper && group_arm;
  const std::uint8_t paper = paper_of(s, F.glyph.paper);
  if (on_paper) {
    if (call.colour != 0) {
      ctx.decline(seam_reason::point_not_recognized);
      return;
    }
    call.colour = paper;
  } else if (paper != 0) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (call.colour != (expect_bright ? call.color_hi : call.color_lo) ||
      (needs_colour && call.color_hi == 0)) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if (call.color_hi == 0) {
    // A bar with no colour is not drawn: the main menu's.
    return;
  }
  // A bar of one command is lit where the program lights it, its group,
  // and drawn as any lit word is (#483).
  const bool lit = call.one_command ? one_command_lit<F>(s, ctx, group_arm) &&
                                          !call.trailing_blank
                                    : call.in_word;
  // A notice's capital is where its sentence starts, not a key set apart
  // from other keys, so a lit notice is one block in the selection's colour.
  const std::uint8_t colour =
      call.one_command && !lit
          ? unselected_bar_colour(call.colour, call.color_lo, call.color_hi)
      : call.one_command && call.sentence
          ? F.profile.selection_colour
          : bar_colour(call.character, lit, call.color_lo, call.color_hi,
                       F.profile.selection_colour);
  if (on_paper) {
    // The colour goes on the ink and the paper is black, as for every other
    // character: the stores make a selection a block (points 8 and 9).
    s.set_top_byte(F.glyph.colour, colour);
    s.set_top_byte(F.glyph.paper, 0);
    return;
  }
  if (colour != call.colour) {
    s.set_top_byte(F.glyph.colour, colour);
  }
}

template <const select_yellow_facts& F>
void at_bar_group(machine& box, seam_context& ctx) {
  at_bar<F>(box, ctx, true, true);
}
template <const select_yellow_facts& F>
void at_bar_letter(machine& box, seam_context& ctx) {
  at_bar<F>(box, ctx, true, false);
}
template <const select_yellow_facts& F>
void at_bar_rest(machine& box, seam_context& ctx) {
  at_bar<F>(box, ctx, false, false);
}

// --- Point 2: the pick-list's row -------------------------------------------

template <const select_yellow_facts& F>
void at_list_row(machine& box, seam_context& ctx) {
  if (ctx.stopping()) {
    return;  // on its way off: the program's colours (#665).
  }
  constexpr std::uint8_t selection = F.profile.selection_colour;
  const stack s = stack_of(box);
  if (!this_adapter<F>(s.cpu, ctx)) {
    return;
  }
  std::uint8_t colour = s.top_byte(F.string.colour);
  std::uint8_t black = paper_of(s, F.string.paper);
  if constexpr (F.highlight_on_paper) {
    // The program draws the row as paper in the highlight's colour, the
    // ink black.
    std::swap(colour, black);
  }
  if (s.top(string_segment) != s.ss) {
    // The row is drawn from a buffer on the leaf's own stack.
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  const std::uint16_t context = s.above_bp(list_context);
  const std::uint8_t bright =
      F.data_colour_hi != 0
          ? s.cpu.read_byte(dgroup_of<F>(ctx), F.data_colour_hi)
          : s.cpu.read_byte(
                s.ss, static_cast<std::uint16_t>(context + list_colour_hi));
  if (black != 0 || bright != colour) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  if constexpr (F.highlight_on_paper) {
    // The colour goes on the ink and the paper is black, as for every other
    // string: the stores make the row a block (points 8 and 9).
    s.set_top_byte(F.string.paper, 0);
    s.set_top_byte(F.string.colour, colour == 0 ? colour : selection);
  } else if (colour != 0 && colour != selection) {
    s.set_top_byte(F.string.colour, selection);
  }
}

// --- Point 3: the roster's selected member ----------------------------------

/// The selected member's string call in a routine whose frame keeps the
/// cell's column and row bytes `column_at` and `row_at` below BP, and the
/// member's far pointer where the drawer's is.
template <const select_yellow_facts& F>
void selected_member(machine& box, seam_context& ctx, std::uint16_t column_at,
                     std::uint16_t row_at) {
  if (ctx.stopping()) {
    return;  // on its way off: the program's colours (#665).
  }
  const stack s = stack_of(box);
  // The call's own words against the drawer's frame: the cell and the
  // member it is drawing.
  const bool is_the_call =
      s.top(string_offset) == s.word_below_bp(roster_member) &&
      s.top(string_segment) == s.word_below_bp(roster_member - 2U) &&
      s.top_byte(F.string.row) == s.byte_below_bp(row_at) &&
      s.top_byte(F.string.column) == s.byte_below_bp(column_at) &&
      paper_of(s, F.string.paper) == 0;
  if (!is_the_call) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  // White is the program's, and on a program whose selection is white it is
  // left as it is: the store makes it a block (points 8 and 9).
  if (s.top_byte(F.string.colour) == colour_white &&
      F.profile.selection_colour != colour_white) {
    s.set_top_byte(F.string.colour, F.profile.selection_colour);
  }
}

template <const select_yellow_facts& F>
void at_selected_member(machine& box, seam_context& ctx) {
  selected_member<F>(box, ctx, roster_column, roster_row);
}

/// The same arm in the routine that draws one member's row again, where a
/// program has one (Secret of the Silver Blades: a picker's step).
template <const select_yellow_facts& F>
void at_selected_row(machine& box, seam_context& ctx) {
  selected_member<F>(box, ctx, F.row_selected_column, F.row_selected_row);
}

// --- Points 4 and 5: Modify's selected score --------------------------------

/// A score draw's colour local: the editor's highlight when the caller said
/// "highlighted" (the byte `highlighted_at` above BP), green when it did not.
/// Anything else is not the routine these facts describe.
void choose_score_colour(machine& box, seam_context& ctx,
                         std::uint16_t highlighted_at, std::uint16_t local,
                         bool may_be_yellow, std::uint8_t highlight,
                         std::uint8_t selection) {
  if (ctx.stopping()) {
    return;  // on its way off: the program's colours (#665).
  }
  const stack s = stack_of(box);
  const bool highlighted = s.byte_above_bp(highlighted_at) != 0;
  const std::uint8_t colour = s.byte_below_bp(local);
  if (highlighted) {
    if (colour != highlight) {
      ctx.decline(seam_reason::point_not_recognized);
      return;
    }
    s.cpu.write_byte(s.ss, static_cast<std::uint16_t>(s.bp - local), selection);
    return;
  }
  if (colour != colour_green && !(may_be_yellow && colour == colour_yellow)) {
    ctx.decline(seam_reason::point_not_recognized);
  }
}

template <const select_yellow_facts& F>
void at_ability_score(machine& box, seam_context& ctx) {
  if (!this_adapter<F>(box.processor(), ctx)) {
    return;
  }
  choose_score_colour(box, ctx, score_highlighted, F.score_local_colour, false,
                      F.editor_highlight, F.profile.selection_colour);
}

template <const select_yellow_facts& F>
void at_hit_points(machine& box, seam_context& ctx) {
  if (!this_adapter<F>(box.processor(), ctx)) {
    return;
  }
  // A hit-point value is yellow when the character is hurt.
  choose_score_colour(box, ctx, F.hit_points_highlighted,
                      F.hit_points_local_colour, true, F.editor_highlight,
                      F.profile.selection_colour);
}

// --- The name field (Curse only) --------------------------------------------
//
// Curse's editor has a field Pool of Radiance's does not: the character's
// name, at the sheet's first cell. Highlighted, the program draws the name
// in light magenta (one string call, the colour pushed as an immediate) and
// then the letter under its cursor, or a cursor mark past the end, in white
// on black over it. The name is a selection like a score: its colour is
// made the selection's here, and the stores make it a block. The cursor's
// letter is the program's own call and is left alone, so it is a white
// letter on black inside the block: the cursor is the gap in it.

/// The name field's cell: the first row and the first column.
constexpr std::uint8_t name_row = 1;
constexpr std::uint8_t name_column = 1;

template <const select_yellow_facts& F>
void at_name_field(machine& box, seam_context& ctx) {
  if (ctx.stopping() || !this_adapter<F>(box.processor(), ctx)) {
    return;  // on its way off: the program's colours (#665).
  }
  const stack s = stack_of(box);
  if (s.top_byte(F.string.colour) != F.editor_highlight ||
      paper_of(s, F.string.paper) != 0 ||
      s.top_byte(F.string.row) != name_row ||
      s.top_byte(F.string.column) != name_column) {
    ctx.decline(seam_reason::point_not_recognized);
    return;
  }
  s.set_top_byte(F.string.colour, F.profile.selection_colour);
}

// --- Points 8 and 9: the blitter's stores ------------------------------------
//
// A store has nothing to decline: every glyph the program draws passes
// through it, and one that is not a selection is the ordinary case. It looks
// at frames and writes the row's register, and nothing else.

/// The far return address in the frame at SS:`frame`, as an address.
[[nodiscard]] std::uint32_t return_of(const stack& s, std::uint16_t frame) {
  const std::uint16_t ip = s.cpu.read_word(
      s.ss, static_cast<std::uint16_t>(frame + frame_return_ip));
  const std::uint16_t cs = s.cpu.read_word(
      s.ss, static_cast<std::uint16_t>(frame + frame_return_cs));
  return cpu::physical_address(cs, ip);
}

/// Whether the call returning to `from` is one in `module` at `offset`.
[[nodiscard]] constexpr bool returns_to(std::uint32_t from,
                                        std::uint32_t module,
                                        std::uint32_t offset) noexcept {
  return module != 0 && from == module + offset + far_call;
}

/// Whether the glyph the blitter is drawing, whose frame is at SS:BP, is a
/// character of a selection.
template <const select_yellow_facts& F>
[[nodiscard]] bool draws_a_selection(const stack& s, const seam_context& ctx) {
  if (ctx.stopping()) {
    return false;  // on its way off, nothing is a block (#665).
  }
  const std::uint32_t from = return_of(s, s.bp);
  const std::uint32_t bar = module_start(s.cpu, ctx, F.profile.menu_overlay);

  // A bar's character, drawn by the bar leaf a glyph at a time. The call's
  // words are the blitter's arguments and the leaf's frame is the one the
  // blitter saved, so the point's own reading of the bar answers.
  if (returns_to(from, bar, F.bar_group_call) ||
      returns_to(from, bar, F.bar_letter_call) ||
      returns_to(from, bar, F.bar_rest_call)) {
    const stack call{.cpu = s.cpu,
                     .ss = s.ss,
                     .sp = static_cast<std::uint16_t>(s.bp + frame_arguments),
                     .bp = s.cpu.read_word(s.ss, static_cast<std::uint16_t>(
                                                     s.bp + frame_saved_bp))};
    bar_call read;
    if (!read_bar_call<F>(call, ctx, read) || read.color_hi == 0) {
      return false;
    }
    if (!read.one_command) {
      return read.in_word;
    }
    // A bar of one command is the command Return takes: a notice's `Press
    // <enter>`, the walking bar's `Exit`. What the program lights of it, its
    // group, is the block. But for the pick-list's `Exit`, where Return takes
    // the row.
    return one_command_lit<F>(call, ctx,
                              returns_to(from, bar, F.bar_group_call)) &&
           !read.trailing_blank;
  }

  // Anything else is a string, drawn by the string routine.
  if (from != module_start(s.cpu, ctx, F.profile.text_overlay) +
                  F.string_glyph_return) {
    return false;
  }
  const std::uint16_t drawer =
      s.cpu.read_word(s.ss, static_cast<std::uint16_t>(s.bp + frame_saved_bp));
  const std::uint16_t colour = s.cpu.read_word(
      s.ss,
      static_cast<std::uint16_t>(drawer + frame_arguments + F.string.colour));
  const std::uint32_t caller = return_of(s, drawer);

  // A seam's own selection, drawn in a batch and marked as one.
  if (caller == cpu::physical_address(service::stub_segment,
                                      service::call_return_offset)) {
    return (colour & selection_mark) == selection_mark;
  }
  // The program's, in the selection's colour the points above gave it (or,
  // where that is white, the program's own: the selected member).
  if ((colour & 0xFFU) != F.profile.selection_colour) {
    return false;
  }
  const std::uint32_t summary =
      module_start(s.cpu, ctx, F.profile.summary_overlay);
  if (returns_to(caller, bar, F.list_row_call) ||
      returns_to(caller, summary, F.roster_selected_call) ||
      (F.row_selected_call != 0 &&
       returns_to(caller, summary, F.row_selected_call))) {
    return true;
  }
  // Yellow is also a hurt character's hit points: the draw says whether it
  // is the highlighted one, in the argument at `at` above its BP.
  const auto highlighted = [&](std::uint16_t at) {
    const std::uint16_t score = s.cpu.read_word(
        s.ss, static_cast<std::uint16_t>(drawer + frame_saved_bp));
    return s.cpu.read_byte(s.ss, static_cast<std::uint16_t>(score + at)) != 0;
  };
  const std::uint32_t sheet = module_start(s.cpu, ctx, F.profile.view_overlay);
  if (returns_to(caller, sheet, F.score_string_call) ||
      returns_to(caller, sheet, F.percentage_string_call) ||
      (F.mark_string_call != 0 &&
       returns_to(caller, sheet, F.mark_string_call))) {
    return highlighted(score_highlighted);
  }
  if (returns_to(caller, summary, F.hit_points_string_call)) {
    return highlighted(F.hit_points_highlighted);
  }
  // The name field, in the colour its point gave it, where there is one.
  return F.name_string_call != 0 &&
         returns_to(caller, module_start(s.cpu, ctx, F.profile.roster_overlay),
                    F.name_string_call);
}

/// The blitter's own frame, from a point `depth` frames below it.
[[nodiscard]] stack blitter_frame(const stack& s, unsigned depth) {
  stack out = s;
  for (unsigned i = 0; i < depth; ++i) {
    out.bp = s.cpu.read_word(
        s.ss, static_cast<std::uint16_t>(out.bp + frame_saved_bp));
  }
  return out;
}

template <const select_yellow_facts& F>
void at_row_store(machine& box, seam_context& ctx) {
  const stack s = stack_of(box);
  if (!draws_a_selection<F>(blitter_frame(s, F.row_write_depth), ctx)) {
    return;
  }
  cpu::registers& regs = box.processor().regs();
  regs.set(F.row_register,
           static_cast<std::uint8_t>(~regs.get(F.row_register)));
}

/// The same on a screen of a byte a pixel, once a cell: the path stores each
/// pixel in one of its two colours, so a block is the two changed over.
template <const select_yellow_facts& F>
void at_cell_begun(machine& box, seam_context& ctx) {
  const stack s = stack_of(box);
  if (!draws_a_selection<F>(blitter_frame(s, F.row_write_depth), ctx)) {
    return;
  }
  const std::uint8_t ink = s.byte_above_bp(F.cell_ink);
  const std::uint8_t paper = s.byte_above_bp(F.cell_paper);
  s.cpu.write_byte(s.ss, static_cast<std::uint16_t>(s.bp + F.cell_ink), paper);
  s.cpu.write_byte(s.ss, static_cast<std::uint16_t>(s.bp + F.cell_paper), ink);
}

// --- The same where a glyph is a picture ------------------------------------

/// What the high half of the path's colour word says once a cell is a
/// block: the program pushes a byte, so nothing else puts anything there.
constexpr std::uint8_t cell_is_a_block = 0x80;

/// The path is about to draw a glyph's picture. A selection's cell is filled
/// with the selection's colour, and its ink made black. A cell that holds a
/// block and is no longer one gets its ground back, and so do the pixels of
/// one that holds the margin of the block beside it or below: the path draws
/// over them and leaves the rest of the cell as it is.
template <const select_yellow_facts& F>
void at_lettering_begun(machine& box, seam_context& ctx) {
  const stack s = stack_of(box);
  const std::uint16_t picture =
      s.cpu.read_word(s.ss, static_cast<std::uint16_t>(s.bp + frame_saved_bp));
  if (return_of(s, picture) != ctx.image_base() + F.lettering.picture_return) {
    return;  // Some other picture.
  }
  const stack blitter = blitter_frame(s, F.row_write_depth);
  const std::uint8_t row = blitter.byte_above_bp(frame_arguments + F.glyph.row);
  const std::uint8_t column =
      blitter.byte_above_bp(frame_arguments + F.glyph.column);
  const std::uint16_t top = s.above_bp(F.lettering.top);
  const std::uint16_t left = s.above_bp(F.lettering.left);
  if (top > frame_height - text_cell_pixels ||
      left > frame_width - text_cell_pixels) {
    return;
  }
  const auto pixel = [&](unsigned x, unsigned y) {
    return static_cast<std::uint16_t>(((top + y) * frame_width) + left + x);
  };
  if (draws_a_selection<F>(blitter, ctx)) {
    const std::uint8_t colour = s.byte_above_bp(F.lettering.colour);
    for (unsigned y = 0; y < text_cell_pixels; ++y) {
      for (unsigned x = 0; x < text_cell_pixels; ++x) {
        s.cpu.write_byte(first_page_segment, pixel(x, y), colour);
      }
    }
    s.cpu.write_word(
        s.ss, static_cast<std::uint16_t>(s.bp + F.lettering.colour),
        static_cast<std::uint16_t>(std::uint16_t{cell_is_a_block} << 8U));
    return;
  }
  const bool was_a_block = box.margins().block(0, row, column) != 0;
  const selection_margins::strip margin = box.margins().owned(0, row, column);
  if (!was_a_block && std::ranges::all_of(margin.bits, [](std::uint8_t bits) {
        return bits == 0;
      })) {
    return;
  }
  const std::span<const std::uint8_t> ram = std::as_const(box).memory().ram();
  const glyph_pictures::location ground =
      glyph_pictures::find(ram, ctx.image_base(), F.profile);
  for (unsigned y = 0; y < text_cell_pixels; ++y) {
    for (unsigned x = 0; x < text_cell_pixels; ++x) {
      const bool ours =
          (margin.bits[y] & (0x80U >> x)) != 0 &&
          s.cpu.read_byte(first_page_segment, pixel(x, y)) == margin.colour[y];
      if (!was_a_block && !ours) {
        continue;
      }
      s.cpu.write_byte(
          first_page_segment, pixel(x, y),
          glyph_pictures::paper_at(ram, ground, left + x, top + y));
    }
  }
}

/// A pixel the path is about to draw: a letter in a block has no shadow.
template <const select_yellow_facts& F>
void at_lettering_pixel(machine& box, seam_context& ctx) {
  cpu::registers& regs = box.processor().regs();
  if (regs.get(cpu::reg8::al) != glyph_pictures::shadow) {
    return;
  }
  const stack s = stack_of(box);
  if (s.byte_above_bp(F.lettering.colour + 1U) != cell_is_a_block) {
    return;
  }
  ctx.redirect(regs[cpu::sreg::cs], static_cast<std::uint16_t>(
                                        regs.ip + (F.lettering.pixel_done -
                                                   F.lettering.pixel_chosen)));
}

// --- Points 10 to 12: the margin outside the block ---------------------------
//
// selection_margin.h has the argument. Every face leaves column 0 and row 7
// of a cell paper, so a block keeps its left and bottom margin in its own
// cells; its top is row 7 of the cell above, and its right column 0 of the
// cell after its last. Those are painted, only over black, each time the
// program draws a cell, fills a rectangle or lays a picture, and taken back,
// only where they are still this machine's, when the block under them goes.

/// The graphics controller's and the sequencer's registers this paints
/// with. Every one is read first and written back after (the adapter here
/// answers a read of each), so the program finds what it left.
constexpr std::uint8_t gc_set_reset = 0;
constexpr std::uint8_t gc_enable_set_reset = 1;
constexpr std::uint8_t gc_color_compare = 2;
constexpr std::uint8_t gc_data_rotate = 3;
constexpr std::uint8_t gc_mode = 5;
constexpr std::uint8_t gc_color_dont_care = 7;
constexpr std::uint8_t gc_bit_mask = 8;
constexpr std::uint8_t sequencer_map_mask = 2;
constexpr std::array<std::uint8_t, 7> gc_saved{
    gc_set_reset, gc_enable_set_reset, gc_color_compare, gc_data_rotate,
    gc_mode,      gc_color_dont_care,  gc_bit_mask};

constexpr std::uint8_t read_mode_compare = 0x08;
constexpr std::uint8_t all_planes = 0x0F;
constexpr std::uint8_t all_bits = 0xFF;
constexpr std::uint16_t bytes_per_line = 40;

/// The adapter's registers, read on the way in and written back on the way
/// out.
class adapter_kept {
 public:
  explicit adapter_kept(machine& box) : box_(box) {
    gc_index_ = box_.read_port8(ega::graphics_index_port);
    for (std::size_t i = 0; i < gc_saved.size(); ++i) {
      box_.write_port8(ega::graphics_index_port, gc_saved[i]);
      gc_[i] = box_.read_port8(ega::graphics_data_port);
    }
    seq_index_ = box_.read_port8(ega::sequencer_index_port);
    box_.write_port8(ega::sequencer_index_port, sequencer_map_mask);
    map_mask_ = box_.read_port8(ega::sequencer_data_port);
    box_.write_port8(ega::sequencer_data_port, all_planes);
    gc(gc_data_rotate, 0);
    gc(gc_color_dont_care, all_planes);
  }
  adapter_kept(const adapter_kept&) = delete;
  adapter_kept& operator=(const adapter_kept&) = delete;
  adapter_kept(adapter_kept&&) = delete;
  adapter_kept& operator=(adapter_kept&&) = delete;
  ~adapter_kept() {
    box_.write_port8(ega::sequencer_index_port, sequencer_map_mask);
    box_.write_port8(ega::sequencer_data_port, map_mask_);
    box_.write_port8(ega::sequencer_index_port, seq_index_);
    for (std::size_t i = 0; i < gc_saved.size(); ++i) {
      gc(gc_saved[i], gc_[i]);
    }
    box_.write_port8(ega::graphics_index_port, gc_index_);
  }

  void gc(std::uint8_t index, std::uint8_t value) {
    box_.write_port8(ega::graphics_index_port, index);
    box_.write_port8(ega::graphics_data_port, value);
  }

  /// Of `bits` in the byte at `segment:offset`, the pixels in `colour`.
  [[nodiscard]] std::uint8_t in_colour(std::uint16_t segment,
                                       std::uint16_t offset,
                                       std::uint8_t colour, std::uint8_t bits) {
    gc(gc_mode, read_mode_compare);
    gc(gc_color_compare, colour);
    return static_cast<std::uint8_t>(
        box_.processor().read_byte(segment, offset) & bits);
  }

  /// `bits` of the byte at `segment:offset` set to `colour`, every other
  /// pixel kept: a masked write, which reads first to load the latches.
  /// Of `bits`, the pixels with nothing drawn on them, and those put back
  /// to nothing: the ground is black.
  [[nodiscard]] std::uint8_t bare(std::uint16_t segment, std::uint16_t offset,
                                  std::uint8_t bits) {
    return in_colour(segment, offset, 0, bits);
  }
  void restore(std::uint16_t segment, std::uint16_t offset, std::uint8_t bits) {
    paint(segment, offset, 0, bits);
  }

  void paint(std::uint16_t segment, std::uint16_t offset, std::uint8_t colour,
             std::uint8_t bits) {
    gc(gc_mode, 0);
    gc(gc_set_reset, colour);
    gc(gc_enable_set_reset, all_planes);
    gc(gc_bit_mask, bits);
    static_cast<void>(box_.processor().read_byte(segment, offset));
    box_.processor().write_byte(segment, offset, all_bits);
  }

 private:
  machine& box_;
  std::uint8_t gc_index_{};
  std::array<std::uint8_t, gc_saved.size()> gc_{};
  std::uint8_t seq_index_{};
  std::uint8_t map_mask_{};
};

/// The same questions of a screen of a byte a pixel (mode 13h). It has no
/// registers to keep, and a byte's eight pixels are eight bytes, the leftmost
/// first. Its ground is black too, but on a program that draws its text over
/// a picture of paper: there it is the paper (glyph_pictures.h).
class linear_screen {
 public:
  explicit linear_screen(machine& box) : box_(box) {
    const program_profile* profile =
        find_program_profile(box.seams().program());
    if (profile != nullptr) {
      ground_ = glyph_pictures::find(std::as_const(box).memory().ram(),
                                     box.seams().image_base(), *profile);
    }
  }

  [[nodiscard]] std::uint8_t in_colour(std::uint16_t segment,
                                       std::uint16_t offset,
                                       std::uint8_t colour, std::uint8_t bits) {
    std::uint8_t out = 0;
    for (unsigned x = 0; x < 8; ++x) {
      const auto bit = static_cast<std::uint8_t>(0x80U >> x);
      if ((bits & bit) != 0 &&
          box_.processor().read_byte(segment, pixel(offset, x)) == colour) {
        out |= bit;
      }
    }
    return out;
  }

  [[nodiscard]] std::uint8_t bare(std::uint16_t segment, std::uint16_t offset,
                                  std::uint8_t bits) {
    std::uint8_t out = 0;
    // On paper the top text row is the frame's, and its worn edge shows
    // some of it: a shop's first row would have a margin there in pieces.
    if (ground_.paper != 0 &&
        offset < bytes_per_line * selection_margins::lines) {
      return out;
    }
    for (unsigned x = 0; x < 8; ++x) {
      const auto bit = static_cast<std::uint8_t>(0x80U >> x);
      if ((bits & bit) != 0) {
        out |= in_colour(segment, offset, ground(offset, x), bit);
      }
    }
    return out;
  }

  void restore(std::uint16_t segment, std::uint16_t offset, std::uint8_t bits) {
    for (unsigned x = 0; x < 8; ++x) {
      const auto bit = static_cast<std::uint8_t>(0x80U >> x);
      if ((bits & bit) != 0) {
        paint(segment, offset, ground(offset, x), bit);
      }
    }
  }

  void paint(std::uint16_t segment, std::uint16_t offset, std::uint8_t colour,
             std::uint8_t bits) {
    for (unsigned x = 0; x < 8; ++x) {
      if ((bits & (0x80U >> x)) != 0) {
        box_.processor().write_byte(segment, pixel(offset, x), colour);
      }
    }
  }

 private:
  [[nodiscard]] static std::uint16_t pixel(std::uint16_t offset,
                                           unsigned x) noexcept {
    return static_cast<std::uint16_t>((offset * 8U) + x);
  }
  [[nodiscard]] std::uint8_t ground(std::uint16_t offset, unsigned x) const {
    const unsigned at = (offset * 8U) + x;
    return glyph_pictures::paper_at(std::as_const(box_).memory().ram(), ground_,
                                    at % frame_width, at / frame_width);
  }

  machine& box_;
  glyph_pictures::location ground_{};
};

/// What a program's margins are read and painted through.
template <const select_yellow_facts& F>
using screen_of =
    std::conditional_t<F.data_adapter == 0, adapter_kept, linear_screen>;

/// The page a display segment is, or `pages` for none of them.
[[nodiscard]] unsigned page_of(std::uint16_t segment) noexcept {
  if (segment < first_page_segment) {
    return selection_margins::pages;
  }
  const unsigned page = (segment - first_page_segment) / page_paragraphs;
  return (segment - first_page_segment) % page_paragraphs == 0
             ? page
             : selection_margins::pages;
}

[[nodiscard]] std::uint16_t offset_of(unsigned row, unsigned column,
                                      unsigned line) noexcept {
  return static_cast<std::uint16_t>(
      (((row * selection_margins::lines) + line) * bytes_per_line) + column);
}

/// Whether the block at `row`, `column` is still one on the screen: the
/// column and the row of its own margin, paper in every glyph, are its colour
/// but for a descender or two. Something the program drew there some other way (the
/// automap's panel over the roster) is not, and the block is forgotten.
template <typename Screen>
[[nodiscard]] bool still_a_block(Screen& adapter, std::uint16_t segment,
                                 unsigned row, unsigned column,
                                 std::uint8_t colour,
                                 selection_margins::side side) {
  constexpr unsigned enough = 6;
  // The margin outside is on the one side, the one inside on the other.
  const std::uint8_t inside =
      side == selection_margins::side::right ? 0x80 : 0x01;
  const unsigned bottom = std::popcount(adapter.in_colour(
      segment, offset_of(row, column, selection_margins::lines - 1), colour,
      all_bits));
  unsigned beside = 0;
  for (unsigned line = 0; line < selection_margins::lines; ++line) {
    beside += adapter.in_colour(segment, offset_of(row, column, line), colour,
                                inside) != 0
                  ? 1U
                  : 0U;
  }
  return bottom >= enough && beside >= enough;
}

/// The cells whose margin may have changed, settled on one page: what each
/// wants is painted and what it no longer wants is taken back.
template <typename Screen, std::size_t N>
void settle(machine& box, unsigned page, std::uint16_t segment,
            const std::array<std::array<int, 2>, N>& cells, std::size_t count,
            selection_margins::side side) {
  selection_margins& margins = box.margins();
  // The column a block is in, from the cell its side margin lies in.
  const int beside = side == selection_margins::side::right ? -1 : 1;
  std::optional<Screen> adapter;
  for (std::size_t i = 0; i < count; ++i) {
    const int row = cells[i][0];
    const int column = cells[i][1];
    if (row < 0 || column < 0) {
      continue;
    }
    const auto r = static_cast<unsigned>(row);
    const auto c = static_cast<unsigned>(column);
    // What this machine holds here, checked on the screen first. A picture
    // (the frame's border row over a bar, a tile at a time) does not say
    // which page it is drawn on, and a margin pixel it has drawn over is not
    // this machine's any more: forgotten, so it is painted again if it is
    // still wanted.
    const selection_margins::strip held = margins.owned(page, r, c);
    selection_margins::strip lost;
    bool any_lost = false;
    for (unsigned line = 0; line < selection_margins::lines; ++line) {
      if (held.bits[line] == 0) {
        continue;
      }
      if (!adapter) {
        adapter.emplace(box);
      }
      const std::uint8_t still = adapter->in_colour(
          segment, offset_of(r, c, line), held.colour[line], held.bits[line]);
      lost.bits[line] = static_cast<std::uint8_t>(held.bits[line] & ~still);
      any_lost = any_lost || lost.bits[line] != 0;
    }
    if (any_lost) {
      margins.done(page, r, c, lost, selection_margins::strip{});
    }
    selection_margins::change change = margins.needed(page, r, c, side);
    if (change.empty()) {
      continue;
    }
    if (!adapter) {
      adapter.emplace(box);
    }
    // A block this paints beside has to be one still.
    bool forgot = false;
    for (const std::array<int, 2> from :
         {std::array<int, 2>{row + 1, column},
          std::array<int, 2>{row, column + beside},
          std::array<int, 2>{row + 1, column + beside}}) {
      if (from[0] < 0 || from[1] < 0) {
        continue;
      }
      const auto fr = static_cast<unsigned>(from[0]);
      const auto fc = static_cast<unsigned>(from[1]);
      const std::uint8_t colour = margins.block(page, fr, fc);
      if (colour != 0 &&
          !still_a_block(*adapter, segment, fr, fc, colour, side)) {
        margins.forget_block(page, fr, fc);
        forgot = true;
      }
    }
    if (forgot) {
      change = margins.needed(page, r, c, side);
    }
    selection_margins::strip erased;
    selection_margins::strip painted;
    for (unsigned line = 0; line < selection_margins::lines; ++line) {
      if (change.erase.bits[line] == 0 && change.paint.bits[line] == 0) {
        continue;
      }
      const std::uint16_t at = offset_of(r, c, line);
      // Taken back only where it is still this machine's colour.
      const std::uint8_t back = adapter->in_colour(
          segment, at, change.erase.colour[line], change.erase.bits[line]);
      if (back != 0) {
        adapter->restore(segment, at, back);
      }
      erased.bits[line] = change.erase.bits[line];
      // Painted only where nothing is drawn.
      const std::uint8_t onto =
          adapter->bare(segment, at, change.paint.bits[line]);
      if (onto != 0) {
        adapter->paint(segment, at, change.paint.colour[line], onto);
      }
      painted.bits[line] = onto;
      painted.colour[line] = change.paint.colour[line];
    }
    margins.done(page, r, c, erased, painted);
  }
}

/// Whether a page holds a block or a margin pixel of this machine's, said
/// to the engine after each of the three points below: a seam switched off
/// while it holds one has no point left to take its margin back with, and
/// is owed its stop (seam.h, `seam_context::hold`; #655).
void note_holding(const machine& box, seam_context& ctx) noexcept {
  const selection_margins& margins = box.margins();
  bool any = false;
  for (unsigned page = 0; page < selection_margins::pages; ++page) {
    any = any || margins.any(page);
  }
  ctx.hold(any);
}

/// The display segments the blitter draws to, without a repeat.
template <const select_yellow_facts& F>
[[nodiscard]] std::array<std::uint16_t, 2> drawn_pages(const stack& s,
                                                       const seam_context& ctx,
                                                       std::size_t& count) {
  std::array<std::uint16_t, 2> out{};
  count = 0;
  if constexpr (F.fixed_page_segment != 0) {
    out[count++] = F.fixed_page_segment;
  } else {
    const auto dgroup = static_cast<std::uint16_t>((ctx.image_base() / 16U) +
                                                   F.profile.dgroup_paragraphs);
    for (const std::uint16_t word : F.data_page_segments) {
      const std::uint16_t segment = s.cpu.read_word(dgroup, word);
      if (page_of(segment) < selection_margins::pages &&
          (count == 0 || out[0] != segment)) {
        out[count++] = segment;
      }
    }
  }
  return out;
}

template <const select_yellow_facts& F>
void at_cell_drawn(machine& box, seam_context& ctx) {
  const stack s = stack_of(box);
  if (!this_adapter<F>(s.cpu, ctx)) {
    return;
  }
  const std::uint8_t row = s.byte_above_bp(frame_arguments + F.glyph.row);
  const std::uint8_t column = s.byte_above_bp(frame_arguments + F.glyph.column);
  if (row >= selection_margins::rows || column >= selection_margins::columns) {
    return;
  }
  const std::uint8_t colour =
      draws_a_selection<F>(s, ctx)
          ? s.byte_above_bp(frame_arguments + F.glyph.colour)
          : 0;
  std::size_t count = 0;
  const std::array<std::uint16_t, 2> segments = drawn_pages<F>(s, ctx, count);
  for (std::size_t i = 0; i < count; ++i) {
    const unsigned page = page_of(segments[i]);
    box.margins().drawn(page, row, column, colour);
    if (!box.margins().any(page)) {
      continue;
    }
    // The cell, and the three whose margin it can be: above, beside, and
    // above and beside.
    const int r = row;
    const int c = column;
    const int b =
        F.margin_side == selection_margins::side::right ? c + 1 : c - 1;
    const std::array<std::array<int, 2>, 4> cells{
        {{r, c}, {r - 1, c}, {r, b}, {r - 1, b}}};
    settle<screen_of<F>>(box, page, segments[i], cells, cells.size(),
                         F.margin_side);
  }
  note_holding(box, ctx);
}

/// A fill's cells are its last four arguments: `bottom_at` above BP the
/// bottom, and the right, the top and the left a word apart above it.
template <const select_yellow_facts& F>
void rectangle_changed(machine& box, seam_context& ctx, unsigned page,
                       std::uint16_t bottom_at) {
  const stack s = stack_of(box);
  if (page >= selection_margins::pages || !box.margins().any(page)) {
    return;
  }
  const auto signed_at = [&](std::uint16_t at) {
    return static_cast<int>(static_cast<std::int8_t>(s.byte_above_bp(at)));
  };
  const int top =
      std::max(signed_at(static_cast<std::uint16_t>(bottom_at + 4)), 0);
  const int left =
      std::max(signed_at(static_cast<std::uint16_t>(bottom_at + 6)), 0);
  const int bottom = std::min(signed_at(bottom_at),
                              static_cast<int>(selection_margins::rows) - 1);
  const int right =
      std::min(signed_at(static_cast<std::uint16_t>(bottom_at + 2)),
               static_cast<int>(selection_margins::columns) - 1);
  if (top > bottom || left > right) {
    return;
  }
  box.margins().cleared(
      page, static_cast<unsigned>(top), static_cast<unsigned>(left),
      static_cast<unsigned>(bottom), static_cast<unsigned>(right));
  // Every cell of the rectangle and the ring around it.
  const auto segment =
      static_cast<std::uint16_t>(first_page_segment + (page * page_paragraphs));
  constexpr std::size_t most = std::size_t{selection_margins::rows + 2} *
                               (selection_margins::columns + 2);
  std::array<std::array<int, 2>, most> cells{};
  std::size_t count = 0;
  for (int row = top - 1; row <= bottom + 1; ++row) {
    for (int column = left - 1; column <= right + 1; ++column) {
      cells[count++] = {row, column};
    }
  }
  settle<screen_of<F>>(box, page, segment, cells, count, F.margin_side);
  note_holding(box, ctx);
}

template <const select_yellow_facts& F>
void at_rectangle_filled(machine& box, seam_context& ctx) {
  if constexpr (F.fill_takes_a_page) {
    rectangle_changed<F>(box, ctx, stack_of(box).byte_above_bp(fill_page),
                         fill_bottom);
  } else {
    rectangle_changed<F>(
        box, ctx, 0,
        F.fill_takes_a_colour ? pageless_fill_bottom : clear_bottom);
  }
}

template <const select_yellow_facts& F>
void at_rectangle_cleared(machine& box, seam_context& ctx) {
  rectangle_changed<F>(box, ctx, 0, clear_bottom);
}

// A picture the program lays over a margin (the frame's chain above a bar,
// each time a report or a screen borders itself) took the margin pixels in
// its cells with it. Its cells are settled at once, before another frame is
// shown, and inside a batch too, where the Fix's report borders itself: what
// each held is checked on the screen, and painted again over black. The
// drawer finds its page through a line table of its own, not the blitter's
// words, so every page that holds a margin is settled, and one the picture
// did not touch has lost nothing.
template <const select_yellow_facts& F>
void at_picture_drawn(machine& box, seam_context& ctx) {
  const stack s = stack_of(box);
  constexpr std::uint16_t shift = F.picture_frame_shift;
  const std::uint16_t offset = s.above_bp(picture_pointer + shift);
  const std::uint16_t segment = s.above_bp(picture_pointer + 2 + shift);
  if (offset == 0 && segment == 0) {
    return;  // The drawer draws nothing for no picture.
  }
  constexpr int rows = selection_margins::rows;
  constexpr int columns = selection_margins::columns;
  const int lines = s.cpu.read_word(
      segment, static_cast<std::uint16_t>(offset + picture_lines));
  const int bytes = s.cpu.read_word(
      segment, static_cast<std::uint16_t>(offset + picture_bytes));
  const int row = static_cast<std::int16_t>(s.above_bp(picture_row + shift));
  const int column =
      static_cast<std::int16_t>(s.above_bp(picture_column + shift));
  const int top = std::max(row, 0);
  const int left = std::max(column, 0);
  const int bottom = std::min(row + ((lines + 7) / 8) - 1, rows - 1);
  const int right = std::min(column + bytes - 1, columns - 1);
  if (top > bottom || left > right) {
    return;
  }
  std::array<std::array<int, 2>, std::size_t{rows} * columns> cells{};
  std::size_t count = 0;
  for (int r = top; r <= bottom; ++r) {
    for (int c = left; c <= right; ++c) {
      cells[count++] = {r, c};
    }
  }
  for (unsigned page = 0; page < selection_margins::pages; ++page) {
    if (box.margins().any(page)) {
      settle<screen_of<F>>(box, page,
                           static_cast<std::uint16_t>(first_page_segment +
                                                      (page * page_paragraphs)),
                           cells, count, F.margin_side);
    }
  }
  note_holding(box, ctx);
}

// --- The definition ---------------------------------------------------------

/// A program's points: the seven that choose a colour, the row writes, the
/// three that settle the margin, the name field's where the editor has one,
/// and the selected member's in the routine that draws one row again where
/// the program has one.
template <const select_yellow_facts& F>
constexpr auto select_yellow_points_of() {
  constexpr std::size_t name_points = F.name_string_call != 0 ? 1 : 0;
  constexpr std::size_t row_points = F.row_selected_call != 0 ? 1 : 0;
  constexpr std::size_t cell_points = F.cell_begun != 0 ? 1 : 0;
  constexpr std::size_t clear_points = F.rectangle_cleared != 0 ? 1 : 0;
  constexpr std::size_t lettering_points = F.lettering.cell_begun != 0 ? 2 : 0;
  constexpr std::size_t picture_points = F.second_picture_drawn != 0 ? 1 : 0;
  std::array<seam_point, 10 + F.row_write_count + name_points + row_points +
                             cell_points + clear_points + lettering_points +
                             picture_points>
      out{{{.module = F.profile.menu_overlay,
            .offset = F.bar_group_call,
            .run = &at_bar_group<F>},
           {.module = F.profile.menu_overlay,
            .offset = F.list_row_call,
            .run = &at_list_row<F>},
           {.module = F.profile.summary_overlay,
            .offset = F.roster_selected_call,
            .run = &at_selected_member<F>,
            .inside_calls = true},
           {.module = F.profile.view_overlay,
            .offset = F.score_chosen,
            .run = &at_ability_score<F>},
           {.module = F.profile.summary_overlay,
            .offset = F.hit_points_chosen,
            .run = &at_hit_points<F>},
           {.module = F.profile.menu_overlay,
            .offset = F.bar_letter_call,
            .run = &at_bar_letter<F>},
           {.module = F.profile.menu_overlay,
            .offset = F.bar_rest_call,
            .run = &at_bar_rest<F>}}};
  std::size_t next = 7;
  // The stores run inside batches too: the roster is given back through
  // one, and the seams' own selections are drawn in one.
  for (std::size_t i = 0; i < F.row_write_count; ++i) {
    out[next++] = {.module = F.profile.text_overlay,
                   .offset = F.row_writes[i],
                   .run = &at_row_store<F>,
                   .inside_calls = true};
  }
  if constexpr (cell_points != 0) {
    out[next++] = {.module = F.profile.text_overlay,
                   .offset = F.cell_begun,
                   .run = &at_cell_begun<F>,
                   .inside_calls = true};
  }
  out[next++] = {.module = F.profile.text_overlay,
                 .offset = F.cell_drawn,
                 .run = &at_cell_drawn<F>,
                 .inside_calls = true};
  out[next++] = {.module = F.profile.frames_overlay,
                 .offset = F.rectangle_filled,
                 .run = &at_rectangle_filled<F>,
                 .inside_calls = true};
  // Inside batches too: the Fix's report borders itself through one.
  out[next++] = {.module = F.picture_module,
                 .offset = F.picture_drawn,
                 .run = &at_picture_drawn<F>,
                 .inside_calls = true};
  if constexpr (lettering_points != 0) {
    out[next++] = {.module = resident_image,
                   .offset = F.lettering.cell_begun,
                   .run = &at_lettering_begun<F>,
                   .inside_calls = true};
    out[next++] = {.module = resident_image,
                   .offset = F.lettering.pixel_chosen,
                   .run = &at_lettering_pixel<F>,
                   .inside_calls = true};
  }
  if constexpr (picture_points != 0) {
    out[next++] = {.module = resident_image,
                   .offset = F.second_picture_drawn,
                   .run = &at_picture_drawn<F>,
                   .inside_calls = true};
  }
  if constexpr (clear_points != 0) {
    out[next++] = {.module = F.profile.frames_overlay,
                   .offset = F.rectangle_cleared,
                   .run = &at_rectangle_cleared<F>,
                   .inside_calls = true};
  }
  if constexpr (name_points != 0) {
    out[next++] = {.module = F.profile.roster_overlay,
                   .offset = F.name_string_call,
                   .run = &at_name_field<F>};
  }
  // Inside batches too, as the drawer's: a picker's step draws through it.
  if constexpr (row_points != 0) {
    out[next++] = {.module = F.profile.summary_overlay,
                   .offset = F.row_selected_call,
                   .run = &at_selected_row<F>,
                   .inside_calls = true};
  }
  return out;
}

constexpr auto select_yellow_point_table =
    select_yellow_points_of<pool_of_radiance_select_yellow>();
static_assert(select_yellow_point_table.size() == select_yellow_point_count);

constexpr auto curse_select_yellow_point_table =
    select_yellow_points_of<curse_select_yellow>();
static_assert(curse_select_yellow_point_table.size() ==
              curse_select_yellow_point_count);

constexpr auto secret_select_yellow_point_table =
    select_yellow_points_of<secret_select_yellow>();
static_assert(secret_select_yellow_point_table.size() ==
              secret_select_yellow_point_count);

constexpr auto pools_select_yellow_point_table =
    select_yellow_points_of<pools_select_yellow>();
static_assert(pools_select_yellow_point_table.size() ==
              pools_select_yellow_point_count);

constexpr auto champions_select_yellow_point_table =
    select_yellow_points_of<champions_select_yellow>();
static_assert(champions_select_yellow_point_table.size() ==
              champions_select_yellow_point_count);

constexpr auto knights_select_yellow_point_table =
    select_yellow_points_of<knights_select_yellow>();
static_assert(knights_select_yellow_point_table.size() ==
              knights_select_yellow_point_count);

constexpr auto gateway_select_yellow_point_table =
    select_yellow_points_of<gateway_select_yellow>();
static_assert(gateway_select_yellow_point_table.size() ==
              gateway_select_yellow_point_count);

constexpr auto treasures_select_yellow_point_table =
    select_yellow_points_of<treasures_select_yellow>();
static_assert(treasures_select_yellow_point_table.size() ==
              treasures_select_yellow_point_count);

/// Every margin pixel this machine still holds, back to the ground through
/// `Screen`, only where it is still this machine's colour.
template <typename Screen>
void take_back(machine& box) {
  selection_margins& margins = box.margins();
  std::optional<Screen> adapter;
  for (unsigned page = 0; page < selection_margins::pages; ++page) {
    if (!margins.any(page)) {
      continue;
    }
    const auto segment = static_cast<std::uint16_t>(first_page_segment +
                                                    (page * page_paragraphs));
    for (unsigned row = 0; row < selection_margins::rows; ++row) {
      for (unsigned column = 0; column < selection_margins::columns; ++column) {
        const selection_margins::strip& held = margins.owned(page, row, column);
        for (unsigned line = 0; line < selection_margins::lines; ++line) {
          if (held.bits[line] == 0) {
            continue;
          }
          if (!adapter) {
            adapter.emplace(box);
          }
          const std::uint16_t at = offset_of(row, column, line);
          const std::uint8_t back = adapter->in_colour(
              segment, at, held.colour[line], held.bits[line]);
          if (back != 0) {
            adapter->restore(segment, at, back);
          }
        }
      }
    }
  }
}

}  // namespace

std::span<const seam_point> select_yellow_points() noexcept {
  return select_yellow_point_table;
}

std::span<const seam_point> curse_select_yellow_points() noexcept {
  return curse_select_yellow_point_table;
}

std::span<const seam_point> secret_select_yellow_points() noexcept {
  return secret_select_yellow_point_table;
}

std::span<const seam_point> pools_select_yellow_points() noexcept {
  return pools_select_yellow_point_table;
}

std::span<const seam_point> champions_select_yellow_points() noexcept {
  return champions_select_yellow_point_table;
}

std::span<const seam_point> knights_select_yellow_points() noexcept {
  return knights_select_yellow_point_table;
}

std::span<const seam_point> gateway_select_yellow_points() noexcept {
  return gateway_select_yellow_point_table;
}

std::span<const seam_point> treasures_select_yellow_points() noexcept {
  return treasures_select_yellow_point_table;
}

// The seam switched off with a margin on the screen (#655). The program
// never draws in most of the margin's pixels (the frame's black above a
// bar, the column right of the roster's names), so with the seam off
// nothing would settle them: every one this machine still holds, on both
// pages, goes back to black now, only where it is still this machine's
// colour, as `settle` takes one back. The blocks are left: their cells are
// the program's, drawn by its own blitter with the rows inverted, and they
// are the program's again at its next draw of them. Then the bookkeeping
// goes, so a seam switched on again starts from what it draws itself.
void take_back_selection_margins(machine& box) {
  selection_margins& margins = box.margins();
  // The stop lands at no known instruction, perhaps between the program's
  // read that loads the latches and the latched write after it, so the
  // latches are put back as they were after the last write here; the
  // registers are, by `adapter_kept`. The three points leave the latches
  // as their last read loaded them, as they always have; putting them back
  // there too would change the state of every run with the seam on.
  ega* const video =
      ega::of(box.memory().owner(std::uint32_t{first_page_segment} * 16U));
  std::array<std::uint8_t, ega::plane_count> latched{};
  if (video != nullptr) {
    latched = video->latches();
  }
  if (video != nullptr && video->shows_256_colors()) {
    take_back<linear_screen>(box);
  } else {
    take_back<adapter_kept>(box);
  }
  if (video != nullptr) {
    video->restore_latches(latched);
  }
  margins.clear();
}

}  // namespace amberfolio::machine
