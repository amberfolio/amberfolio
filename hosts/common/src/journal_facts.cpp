// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal edition fact table. journal_facts.h has the reasoning; the
// hex comparison is `machine::digest_is`, because a fingerprint has to
// mean the same thing whichever of this project's three tables it is in.

#include "amberfolio/host/journal_facts.h"

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/program_profile.h"
#include "amberfolio/sha256.h"
#include "journal_facts_krynn.h"
#include "journal_facts_pools_gog.h"
#include "journal_facts_pools_steam.h"
#include "journal_facts_savage.h"
#include "journal_facts_secret_gog.h"

namespace amberfolio::host {
namespace {

/// The Adventurer's Journal as the release sold on GOG ships
/// it: **all three of its numbered sections** — fifty-eight journal
/// entries, twenty-three tavern tales and eighteen proclamations, in
/// ninety-nine rows and a hundred and seventeen pieces, across eleven
/// two-page scans (M5-E3b #214, M5-E3d #218).
///
/// **Measured, never transcribed.** Every number below is a fact about
/// the file — the byte offset of a stream, its `/Length`, an image's
/// shape, a rectangle of it — which is what CONTRIBUTING.md permits to
/// be written down about an artifact. No pixel and no word of the
/// document is here, and none ever will be.
///
/// **The entries flow, and that is why a row is a list.** They are set
/// two columns to a printed page and two printed pages to a scan, and
/// an entry runs out of its column and resumes at the top of the next;
/// four of them resume on the facing page, which is a different stream
/// altogether. Sixteen of the fifty-eight are in more than one
/// piece. `journal_fragment` is what that costs and what it buys.
///
/// A piece with no ink in it is not here: an entry that happened to end
/// exactly at the foot of its column would otherwise carry an empty
/// rectangle, and asking an engine to read a blank is asking it for an
/// answer nobody wants.
///
/// **And a boundary is usually a continuation, six times out of
/// eighteen it is not** (#361). A paragraph can end exactly where its
/// column does, and since #357 a piece can resume under its entry's own
/// drawing; either way the hosts' single newline runs the sentence
/// before the break into the sentence after it, on one line. Which
/// boundary is which is ink: a paragraph of this edition opens with an
/// indent, and the first line of a resuming piece is either within two
/// samples of that piece's own left margin — twelve of them, and the
/// widest is two — or 18 to 22 right of it, which is the six below.
/// Nothing lands between. `journal_fragment::begins_paragraph` carries
/// the answer to whoever joins the pieces.
///
/// **How the rectangles were found**, because the next person needs to
/// know whether to trust them. The column geometry was measured off the
/// scans, and an item was taken to run from its heading to the next one
/// wherever that fell. Finding the headings took two methods, and which
/// one a section needed is a fact about how it is set:
///
/// - The **entries** open with a long phrase in a display face at the
///   column margin, so the phrase's own bitmap was matched down each
///   column. The numbering that comes out is a chain, so it was checked
///   against the printed numbers on every scan — including the two places
///   a chain would have drifted silently: the maps scan, whose single
///   entry covers it end to end, and the last, which has to land on
///   fifty-eight.
/// - The **tales** and the **proclamations** are set in the body face at
///   the body size, and "Tale" is four characters indented into its own
///   paragraph. A bitmap of either correlates as well with any line of
///   prose, so instead each column was cut into lines and an engine was
///   asked what each line opened with. That is only possible since #216;
///   before it there was no engine on the machine this was measured on.
///   A gap cannot separate the proclamations either — they sit closer
///   together than the gap inside one of them — so the block breaks are
///   the measured heading positions rather than a distance.
///
/// Read back out of their own rectangles by that engine, twenty-three of
/// twenty-three tales and eighteen of eighteen proclamations begin with
/// their own printed heading. Both sections ascend in reading order,
/// which is what caught the one misreading: an italic `CIX` whose `I`
/// carries a swash, called `CLIX` by a plain run and a whitelisted one
/// alike, and settled by eye against the scan.
///
/// **The proclamations are not contiguous and do not start at one.** They
/// are printed in Roman numerals and run 59 to 214 with gaps; what is
/// stored is the value, because a numeral is a way of writing a number
/// and the reader does the writing.

// The scans these are printed on: the byte offset of each stream's
// first data byte, and its `/Length`. Measured off the document,
// not transcribed from it.
constexpr std::uint64_t scan07_at = 1861904;
constexpr std::uint32_t scan07_bytes = 312593;
constexpr std::uint64_t scan08_at = 2175041;
constexpr std::uint32_t scan08_bytes = 294838;
constexpr std::uint64_t scan09_at = 2470423;
constexpr std::uint32_t scan09_bytes = 311899;
constexpr std::uint64_t scan10_at = 2782866;
constexpr std::uint32_t scan10_bytes = 326513;
constexpr std::uint64_t scan11_at = 3109923;
constexpr std::uint32_t scan11_bytes = 330739;
constexpr std::uint64_t scan12_at = 3441206;
constexpr std::uint32_t scan12_bytes = 312119;
constexpr std::uint64_t scan13_at = 3753869;
constexpr std::uint32_t scan13_bytes = 281465;
constexpr std::uint64_t scan14_at = 4035878;
constexpr std::uint32_t scan14_bytes = 329844;
constexpr std::uint64_t scan15_at = 4366266;
constexpr std::uint32_t scan15_bytes = 344515;
constexpr std::uint64_t scan16_at = 4711325;
constexpr std::uint32_t scan16_bytes = 265755;
constexpr std::uint64_t scan17_at = 4977624;
constexpr std::uint32_t scan17_bytes = 238368;

/// Every entry scan is one shape: a two-page spread, RGB, eight bits a
/// component, `/DCTDecode` — which this build carries to the engine
/// rather than decoding (#212).
constexpr journal_image spread{
    .width = 1328,
    .height = 1003,
    .bits_per_component = 8,
    .components = 3,
    .predictor = 1,
    .filter = journal_filter::dct,
    .inverted = false,
};

// The pieces, entry by entry. A row of one is an entry that fitted in
// its column; a row of more is one that did not.
constexpr std::array<journal_fragment, 1> entry01{{
    {.page = 8,
     .offset = scan08_at,
     .length = scan08_bytes,
     .image = spread,
     .region = {.left = 702, .top = 270, .width = 290, .height = 413}},
}};
// One piece, and it used to be two (#344). The second claimed rows 8 to
// 262 of the next column, which is where the entries' own section opens:
// this scan's right-hand page carries a display heading across rows 25 to
// 64 and a paragraph across rows 89 to 232, both the width of the page
// and above the two columns, with a printed rule at rows 244 and 245
// under them. Nothing there is a numbered item, and the reader showed all
// of it as the tail of this entry. The chain that measured the table runs
// an item from its heading to the next one down the columns, and on the
// one page where a section begins that walk steps over matter printed
// above the column grid; this entry ends at the foot of its own column,
// where its last inked row is 959.
constexpr std::array<journal_fragment, 1> entry02{{
    {.page = 8,
     .offset = scan08_at,
     .length = scan08_bytes,
     .image = spread,
     .region = {.left = 702, .top = 687, .width = 290, .height = 271}},
}};
constexpr std::array<journal_fragment, 1> entry03{{
    {.page = 8,
     .offset = scan08_at,
     .length = scan08_bytes,
     .image = spread,
     .region = {.left = 992, .top = 267, .width = 297, .height = 691}},
}};
// **A text piece stops at its entry's own picture**, and resumes under
// it if there is more prose there (#357). Twelve entries have a drawing
// set in the column their caption is in, and a rectangle measured to the
// whole column hands the engine the drawing as well: the hand lettering
// on a map, the label beside a maze's door, two runes and a path
// symbol, the place names of an atlas. None of it is prose, all of it
// arrives as the entry's own words, and the reader draws the picture
// anyway. So the
// column is cut around the art rectangle -- above it, and below it where
// prose continues, which in this edition is entry 26 alone -- and a
// piece with no ink left in it is dropped.
constexpr std::array<journal_fragment, 1> entry04{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 50, .top = 23, .width = 290, .height = 55}},
}};
constexpr std::array<journal_fragment, 1> entry05{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 50, .top = 371, .width = 290, .height = 269}},
}};
// The two pieces on this printed page stop at row 780 and not at the
// foot of the scan, and so does entry 7's first piece beside them: the
// page carries the edition's legend for its map symbols under a printed
// rule at rows 784 to 787, the width of the page and below its two
// columns. That is #344's finding upside down -- there the matter was
// printed *above* the grid, here below it -- and it costs the same
// thing, because the walk that measured this table runs an item from its
// heading to the next one down the columns and steps straight over
// anything set outside them. Both entries showed the legend spliced into
// their middle, at the seam between the column they end and the one they
// resume in.
constexpr std::array<journal_fragment, 2> entry06{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 50, .top = 644, .width = 290, .height = 137}},
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 340, .top = 8, .width = 289, .height = 235}},
}};
constexpr std::array<journal_fragment, 2> entry07{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 340, .top = 247, .width = 289, .height = 534}},
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 702, .top = 8, .width = 290, .height = 392}},
}};
constexpr std::array<journal_fragment, 1> entry08{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 702, .top = 404, .width = 290, .height = 330}},
}};
constexpr std::array<journal_fragment, 2> entry09{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 702, .top = 738, .width = 290, .height = 220}},
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 992, .top = 8, .width = 297, .height = 206},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> entry10{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 992, .top = 218, .width = 297, .height = 84}},
}};
constexpr std::array<journal_fragment, 2> entry11{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 992, .top = 533, .width = 297, .height = 425}},
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 50, .top = 8, .width = 290, .height = 189}},
}};
constexpr std::array<journal_fragment, 1> entry12{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 50, .top = 201, .width = 290, .height = 208}},
}};
constexpr std::array<journal_fragment, 1> entry13{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 50, .top = 413, .width = 290, .height = 545}},
}};
constexpr std::array<journal_fragment, 1> entry14{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 340, .top = 20, .width = 289, .height = 451}},
}};
constexpr std::array<journal_fragment, 1> entry15{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 340, .top = 475, .width = 289, .height = 65}},
}};
constexpr std::array<journal_fragment, 2> entry16{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 340, .top = 826, .width = 289, .height = 132}},
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 702, .top = 8, .width = 290, .height = 352}},
}};
constexpr std::array<journal_fragment, 1> entry17{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 702, .top = 364, .width = 290, .height = 269}},
}};
constexpr std::array<journal_fragment, 2> entry18{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 702, .top = 637, .width = 290, .height = 321}},
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 992, .top = 8, .width = 297, .height = 149}},
}};
constexpr std::array<journal_fragment, 1> entry19{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 992, .top = 161, .width = 297, .height = 248}},
}};
constexpr std::array<journal_fragment, 1> entry20{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 992, .top = 413, .width = 297, .height = 545}},
}};
constexpr std::array<journal_fragment, 1> entry21{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 50, .top = 24, .width = 290, .height = 490}},
}};
constexpr std::array<journal_fragment, 1> entry22{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 50, .top = 518, .width = 290, .height = 76}},
}};
constexpr std::array<journal_fragment, 2> entry23{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 50, .top = 793, .width = 290, .height = 165}},
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 340, .top = 8, .width = 289, .height = 252},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> entry24{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 340, .top = 264, .width = 289, .height = 575}},
}};
constexpr std::array<journal_fragment, 2> entry25{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 340, .top = 843, .width = 289, .height = 115}},
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 702, .top = 8, .width = 290, .height = 457}},
}};
// The one entry of the edition whose prose resumes *under* its drawing
// rather than ending at it, which is why the cut above is two pieces and
// not a shorter one. What resumes there opens a paragraph rather than
// carrying one on (#361), which is the reading the cut itself made
// possible to get wrong: the sentence over the maze ends, and the one
// under it starts a new indented quotation.
constexpr std::array<journal_fragment, 3> entry26{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 702, .top = 469, .width = 290, .height = 166}},
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 702, .top = 855, .width = 290, .height = 103},
     .begins_paragraph = true},
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 992, .top = 8, .width = 297, .height = 255}},
}};
constexpr std::array<journal_fragment, 1> entry27{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 992, .top = 267, .width = 297, .height = 432}},
}};
constexpr std::array<journal_fragment, 1> entry28{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 992, .top = 703, .width = 297, .height = 71}},
}};
constexpr std::array<journal_fragment, 1> entry29{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 50, .top = 32, .width = 290, .height = 64}},
}};
constexpr std::array<journal_fragment, 1> entry30{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 50, .top = 380, .width = 290, .height = 578}},
}};
constexpr std::array<journal_fragment, 1> entry31{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 340, .top = 29, .width = 289, .height = 471}},
}};
constexpr std::array<journal_fragment, 1> entry32{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 340, .top = 504, .width = 289, .height = 331}},
}};
constexpr std::array<journal_fragment, 2> entry33{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 340, .top = 839, .width = 289, .height = 119}},
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 702, .top = 8, .width = 290, .height = 233}},
}};
constexpr std::array<journal_fragment, 1> entry34{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 702, .top = 245, .width = 290, .height = 289}},
}};
constexpr std::array<journal_fragment, 2> entry35{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 702, .top = 538, .width = 290, .height = 420}},
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 992, .top = 8, .width = 297, .height = 68},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> entry36{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 992, .top = 142, .width = 297, .height = 816}},
}};
// The atlas, and the one row whose rectangle is **not** a column: a
// heading and a caption set the width of the left printed page, and
// after them the whole spread is maps. Two column-shaped pieces cut the
// caption's own longest word in half, and each half was read as a word
// (#357). The right page held no prose at all once the maps were
// measured out of it, so it has no piece here.
constexpr std::array<journal_fragment, 1> entry37{{
    {.page = 13,
     .offset = scan13_at,
     .length = scan13_bytes,
     .image = spread,
     .region = {.left = 50, .top = 22, .width = 579, .height = 78}},
}};
constexpr std::array<journal_fragment, 1> entry38{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 50, .top = 21, .width = 290, .height = 470}},
}};
// The same shape again, and the matter below the grid is a drawing:
// entry 42's sketch is printed the width of this page under a rule at
// rows 731 and 732, so both columns end above it -- this one at 728, and
// entry 42's own at 751, under the caption the sketch belongs to. Left
// at the foot of the scan, this entry carried half of somebody else's
// labels and entry 42 carried the other half, ahead of its own heading.
constexpr std::array<journal_fragment, 2> entry39{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 50, .top = 495, .width = 290, .height = 234}},
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 340, .top = 8, .width = 289, .height = 169}},
}};
constexpr std::array<journal_fragment, 1> entry40{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 340, .top = 181, .width = 289, .height = 167}},
}};
constexpr std::array<journal_fragment, 1> entry41{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 340, .top = 352, .width = 289, .height = 66}},
}};
constexpr std::array<journal_fragment, 1> entry42{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 340, .top = 705, .width = 289, .height = 66}},
}};
constexpr std::array<journal_fragment, 2> entry43{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 702, .top = 21, .width = 290, .height = 937}},
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 992, .top = 8, .width = 297, .height = 190},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> entry44{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 992, .top = 202, .width = 297, .height = 756}},
}};
constexpr std::array<journal_fragment, 1> entry45{{
    {.page = 15,
     .offset = scan15_at,
     .length = scan15_bytes,
     .image = spread,
     .region = {.left = 50, .top = 21, .width = 290, .height = 937}},
}};
constexpr std::array<journal_fragment, 1> entry46{{
    {.page = 15,
     .offset = scan15_at,
     .length = scan15_bytes,
     .image = spread,
     .region = {.left = 340, .top = 19, .width = 289, .height = 716}},
}};
constexpr std::array<journal_fragment, 2> entry47{{
    {.page = 15,
     .offset = scan15_at,
     .length = scan15_bytes,
     .image = spread,
     .region = {.left = 340, .top = 739, .width = 289, .height = 219}},
    {.page = 15,
     .offset = scan15_at,
     .length = scan15_bytes,
     .image = spread,
     .region = {.left = 702, .top = 8, .width = 290, .height = 256},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> entry48{{
    {.page = 15,
     .offset = scan15_at,
     .length = scan15_bytes,
     .image = spread,
     .region = {.left = 702, .top = 268, .width = 290, .height = 489}},
}};
constexpr std::array<journal_fragment, 2> entry49{{
    {.page = 15,
     .offset = scan15_at,
     .length = scan15_bytes,
     .image = spread,
     .region = {.left = 702, .top = 761, .width = 290, .height = 197}},
    {.page = 15,
     .offset = scan15_at,
     .length = scan15_bytes,
     .image = spread,
     .region = {.left = 992, .top = 8, .width = 297, .height = 277}},
}};
constexpr std::array<journal_fragment, 1> entry50{{
    {.page = 15,
     .offset = scan15_at,
     .length = scan15_bytes,
     .image = spread,
     .region = {.left = 992, .top = 289, .width = 297, .height = 669}},
}};
constexpr std::array<journal_fragment, 1> entry51{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 50, .top = 24, .width = 290, .height = 450}},
}};
constexpr std::array<journal_fragment, 1> entry52{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 50, .top = 478, .width = 290, .height = 480}},
}};
constexpr std::array<journal_fragment, 1> entry53{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 340, .top = 24, .width = 289, .height = 205}},
}};
constexpr std::array<journal_fragment, 1> entry54{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 340, .top = 233, .width = 289, .height = 725}},
}};
constexpr std::array<journal_fragment, 1> entry55{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 702, .top = 28, .width = 290, .height = 306}},
}};
constexpr std::array<journal_fragment, 1> entry56{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 702, .top = 338, .width = 290, .height = 183}},
}};
constexpr std::array<journal_fragment, 2> entry57{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 702, .top = 525, .width = 290, .height = 433}},
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 992, .top = 8, .width = 297, .height = 177}},
}};
constexpr std::array<journal_fragment, 1> entry58{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 992, .top = 189, .width = 297, .height = 60}},
}};
constexpr std::array<journal_fragment, 1> tale01{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 64, .top = 432, .width = 273, .height = 66}},
}};
constexpr std::array<journal_fragment, 1> tale02{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 65, .top = 513, .width = 264, .height = 66}},
}};
constexpr std::array<journal_fragment, 1> tale03{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 63, .top = 595, .width = 274, .height = 66}},
}};
constexpr std::array<journal_fragment, 1> tale04{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 66, .top = 676, .width = 273, .height = 87}},
}};
constexpr std::array<journal_fragment, 1> tale05{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 67, .top = 778, .width = 271, .height = 63}},
}};
constexpr std::array<journal_fragment, 1> tale06{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 364, .top = 185, .width = 268, .height = 82}},
}};
constexpr std::array<journal_fragment, 1> tale07{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 366, .top = 287, .width = 276, .height = 62}},
}};
constexpr std::array<journal_fragment, 1> tale08{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 367, .top = 368, .width = 279, .height = 47}},
}};
constexpr std::array<journal_fragment, 1> tale09{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 368, .top = 429, .width = 270, .height = 107}},
}};
constexpr std::array<journal_fragment, 1> tale10{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 367, .top = 551, .width = 280, .height = 67}},
}};
constexpr std::array<journal_fragment, 1> tale11{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 370, .top = 633, .width = 276, .height = 62}},
}};
constexpr std::array<journal_fragment, 1> tale12{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 703, .top = 44, .width = 277, .height = 84}},
}};
constexpr std::array<journal_fragment, 1> tale13{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 704, .top = 143, .width = 269, .height = 65}},
}};
constexpr std::array<journal_fragment, 1> tale14{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 703, .top = 224, .width = 267, .height = 66}},
}};
constexpr std::array<journal_fragment, 1> tale15{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 701, .top = 305, .width = 271, .height = 86}},
}};
constexpr std::array<journal_fragment, 1> tale16{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 703, .top = 407, .width = 271, .height = 61}},
}};
constexpr std::array<journal_fragment, 1> tale17{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 703, .top = 488, .width = 278, .height = 86}},
}};
constexpr std::array<journal_fragment, 1> tale18{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 704, .top = 589, .width = 274, .height = 102}},
}};
constexpr std::array<journal_fragment, 1> tale19{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 704, .top = 712, .width = 270, .height = 86}},
}};
constexpr std::array<journal_fragment, 1> tale20{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 703, .top = 814, .width = 278, .height = 101}},
}};
constexpr std::array<journal_fragment, 1> tale21{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 1005, .top = 44, .width = 279, .height = 84}},
}};
constexpr std::array<journal_fragment, 1> tale22{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 1005, .top = 143, .width = 280, .height = 101}},
}};
constexpr std::array<journal_fragment, 1> tale23{{
    {.page = 17,
     .offset = scan17_at,
     .length = scan17_bytes,
     .image = spread,
     .region = {.left = 1007, .top = 266, .width = 268, .height = 82}},
}};
constexpr std::array<journal_fragment, 1> procl059{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 51, .top = 282, .width = 276, .height = 211}},
}};
constexpr std::array<journal_fragment, 1> procl064{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 52, .top = 509, .width = 279, .height = 189}},
}};
constexpr std::array<journal_fragment, 1> procl078{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 52, .top = 719, .width = 283, .height = 173}},
}};
constexpr std::array<journal_fragment, 1> procl101{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 356, .top = 281, .width = 282, .height = 213}},
}};
constexpr std::array<journal_fragment, 1> procl109{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 357, .top = 510, .width = 281, .height = 151}},
}};
constexpr std::array<journal_fragment, 1> procl110{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 357, .top = 678, .width = 277, .height = 173}},
}};
constexpr std::array<journal_fragment, 1> procl114{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 695, .top = 22, .width = 280, .height = 206}},
}};
constexpr std::array<journal_fragment, 1> procl120{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 697, .top = 249, .width = 284, .height = 233}},
}};
constexpr std::array<journal_fragment, 1> procl126{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 701, .top = 498, .width = 280, .height = 148}},
}};
constexpr std::array<journal_fragment, 1> procl129{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 703, .top = 667, .width = 283, .height = 210}},
}};
constexpr std::array<journal_fragment, 1> procl134{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 999, .top = 21, .width = 284, .height = 208}},
}};
constexpr std::array<journal_fragment, 1> procl154{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 1004, .top = 247, .width = 282, .height = 234}},
}};
constexpr std::array<journal_fragment, 1> procl156{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 1007, .top = 497, .width = 282, .height = 229}},
}};
constexpr std::array<journal_fragment, 2> procl170{{
    {.page = 7,
     .offset = scan07_at,
     .length = scan07_bytes,
     .image = spread,
     .region = {.left = 1009, .top = 747, .width = 285, .height = 192}},
    {.page = 8,
     .offset = scan08_at,
     .length = scan08_bytes,
     .image = spread,
     .region = {.left = 48, .top = 20, .width = 277, .height = 64}},
}};
constexpr std::array<journal_fragment, 1> procl190{{
    {.page = 8,
     .offset = scan08_at,
     .length = scan08_bytes,
     .image = spread,
     .region = {.left = 45, .top = 102, .width = 283, .height = 270}},
}};
constexpr std::array<journal_fragment, 1> procl201{{
    {.page = 8,
     .offset = scan08_at,
     .length = scan08_bytes,
     .image = spread,
     .region = {.left = 49, .top = 391, .width = 280, .height = 229}},
}};
constexpr std::array<journal_fragment, 1> procl204{{
    {.page = 8,
     .offset = scan08_at,
     .length = scan08_bytes,
     .image = spread,
     .region = {.left = 350, .top = 20, .width = 285, .height = 270}},
}};
constexpr std::array<journal_fragment, 1> procl214{{
    {.page = 8,
     .offset = scan08_at,
     .length = scan08_bytes,
     .image = spread,
     .region = {.left = 352, .top = 309, .width = 287, .height = 210}},
}};

// The pictures. Twelve of the fifty-eight entries are drawings rather
// than prose -- maps, mazes, a diagram, marks scratched in dirt -- and
// one of them, the atlas, is three maps across a whole spread; fourteen
// rectangles in all (#328). An OCR engine reads what words are on such a
// page, which is the caption, so before this the reader showed the
// caption and nineteen empty rows.
//
// **Measured to the ink, not to the column**, which is the one way these
// rectangles differ in kind from the text ones above. A text fragment is
// the column, because everything outside it is prose to throw away; a
// picture is its own bounding box, because everything outside it is
// paper to draw. Where the drawing sits inside a printed rule the rule
// is inside the rectangle, since it is part of what was printed.
//
// How they were found, so the next edition is a procedure rather than an
// archaeology (`docs/journal.md` section 11): type on these pages is an
// inked band about fourteen rows deep and then a blank one, so a run of
// consecutive inked rows much longer than that is a candidate -- a sieve
// and not an answer, because prose descenders bridge lines into runs of
// a hundred and forty rows and three of these are inside that. What it
// buys is about twenty candidates over eleven spreads, each of which was
// then looked at; the fourteenth is three runes at the top of a column
// and the sieve cannot see it at all. Each rectangle is then the
// bounding box of the candidate's ink, in a band whose top is below the
// entry's caption. Four of the fourteen fall outside every one of their
// own entry's text rectangles -- the atlas's three maps, each of which
// crosses the columns its caption is set in, and one drawing that runs
// the width of a printed page -- which is why art is a field of its own.
constexpr std::array<journal_fragment, 1> art04{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 53, .top = 78, .width = 270, .height = 269}},
}};
// Measured again: the box stopped at row 509 and the map's own bottom
// border line is rows 512 to 515, so the drawing was shown open at the
// foot. A picture is the bounding box of its ink (section 11.1) and this
// is now exactly that, 1014..1267 by 302..515.
constexpr std::array<journal_fragment, 1> art10{{
    {.page = 9,
     .offset = scan09_at,
     .length = scan09_bytes,
     .image = spread,
     .region = {.left = 1014, .top = 302, .width = 254, .height = 214}},
}};
constexpr std::array<journal_fragment, 1> art15{{
    {.page = 10,
     .offset = scan10_at,
     .length = scan10_bytes,
     .image = spread,
     .region = {.left = 355, .top = 540, .width = 251, .height = 255}},
}};
constexpr std::array<journal_fragment, 1> art22{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 52, .top = 594, .width = 272, .height = 172}},
}};
constexpr std::array<journal_fragment, 1> art26{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 713, .top = 635, .width = 256, .height = 220}},
}};
constexpr std::array<journal_fragment, 1> art28{{
    {.page = 11,
     .offset = scan11_at,
     .length = scan11_bytes,
     .image = spread,
     .region = {.left = 1015, .top = 774, .width = 268, .height = 137}},
}};
constexpr std::array<journal_fragment, 1> art29{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 50, .top = 96, .width = 247, .height = 255}},
}};
constexpr std::array<journal_fragment, 1> art35{{
    {.page = 12,
     .offset = scan12_at,
     .length = scan12_bytes,
     .image = spread,
     .region = {.left = 1034, .top = 76, .width = 210, .height = 41}},
}};
// Three, and the only entry with more than one: an atlas printed as
// three maps across a two-page spread. They are three *pictures* and not
// one in pieces -- the reader turns a page between them -- which is the
// other way art differs from the fragments above, whose pieces are
// joined into one text.
//
// Each map's own title is inside its rectangle, and so are the labels
// printed outside the first one's frame: they are the drawing's words,
// not the entry's, and measured out of it they arrived in the prose as
// the first map's title, between the two halves of the caption (#357).
constexpr std::array<journal_fragment, 3> art37{{
    {.page = 13,
     .offset = scan13_at,
     .length = scan13_bytes,
     .image = spread,
     .region = {.left = 55, .top = 100, .width = 577, .height = 359}},
    {.page = 13,
     .offset = scan13_at,
     .length = scan13_bytes,
     .image = spread,
     .region = {.left = 55, .top = 500, .width = 579, .height = 421}},
    {.page = 13,
     .offset = scan13_at,
     .length = scan13_bytes,
     .image = spread,
     .region = {.left = 708, .top = 103, .width = 584, .height = 814}},
}};
constexpr std::array<journal_fragment, 1> art41{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 366, .top = 418, .width = 254, .height = 253}},
}};
// Measured again from a band below the caption, which is the rule
// (section 11.1) and was not what the first measurement did: rows 748 to
// 752 of this band are the descenders of `drawing.` on the caption line,
// eighteen rows above the sketch's own first ink, and a rectangle that
// began there both carried a strip of somebody's prose and left the
// entry's caption nowhere to be measured.
constexpr std::array<journal_fragment, 1> art42{{
    {.page = 14,
     .offset = scan14_at,
     .length = scan14_bytes,
     .image = spread,
     .region = {.left = 95, .top = 771, .width = 502, .height = 176}},
}};
constexpr std::array<journal_fragment, 1> art58{{
    {.page = 16,
     .offset = scan16_at,
     .length = scan16_bytes,
     .image = spread,
     .region = {.left = 1011, .top = 249, .width = 269, .height = 268}},
}};

constexpr std::array<journal_entry_fact, 99> archive_entries{{
    {.kind = journal_kind::entry, .number = 1, .fragments = entry01},
    {.kind = journal_kind::entry, .number = 2, .fragments = entry02},
    {.kind = journal_kind::entry, .number = 3, .fragments = entry03},
    {.kind = journal_kind::entry,
     .number = 4,
     .fragments = entry04,
     .art = art04},
    {.kind = journal_kind::entry, .number = 5, .fragments = entry05},
    {.kind = journal_kind::entry, .number = 6, .fragments = entry06},
    {.kind = journal_kind::entry, .number = 7, .fragments = entry07},
    {.kind = journal_kind::entry, .number = 8, .fragments = entry08},
    {.kind = journal_kind::entry, .number = 9, .fragments = entry09},
    {.kind = journal_kind::entry,
     .number = 10,
     .fragments = entry10,
     .art = art10},
    {.kind = journal_kind::entry, .number = 11, .fragments = entry11},
    {.kind = journal_kind::entry, .number = 12, .fragments = entry12},
    {.kind = journal_kind::entry, .number = 13, .fragments = entry13},
    {.kind = journal_kind::entry, .number = 14, .fragments = entry14},
    {.kind = journal_kind::entry,
     .number = 15,
     .fragments = entry15,
     .art = art15},
    {.kind = journal_kind::entry, .number = 16, .fragments = entry16},
    {.kind = journal_kind::entry, .number = 17, .fragments = entry17},
    {.kind = journal_kind::entry, .number = 18, .fragments = entry18},
    {.kind = journal_kind::entry, .number = 19, .fragments = entry19},
    {.kind = journal_kind::entry, .number = 20, .fragments = entry20},
    {.kind = journal_kind::entry, .number = 21, .fragments = entry21},
    {.kind = journal_kind::entry,
     .number = 22,
     .fragments = entry22,
     .art = art22},
    {.kind = journal_kind::entry, .number = 23, .fragments = entry23},
    {.kind = journal_kind::entry, .number = 24, .fragments = entry24},
    {.kind = journal_kind::entry, .number = 25, .fragments = entry25},
    {.kind = journal_kind::entry,
     .number = 26,
     .fragments = entry26,
     .art = art26},
    {.kind = journal_kind::entry, .number = 27, .fragments = entry27},
    {.kind = journal_kind::entry,
     .number = 28,
     .fragments = entry28,
     .art = art28},
    {.kind = journal_kind::entry,
     .number = 29,
     .fragments = entry29,
     .art = art29},
    {.kind = journal_kind::entry, .number = 30, .fragments = entry30},
    {.kind = journal_kind::entry, .number = 31, .fragments = entry31},
    {.kind = journal_kind::entry, .number = 32, .fragments = entry32},
    {.kind = journal_kind::entry, .number = 33, .fragments = entry33},
    {.kind = journal_kind::entry, .number = 34, .fragments = entry34},
    {.kind = journal_kind::entry,
     .number = 35,
     .fragments = entry35,
     .art = art35},
    {.kind = journal_kind::entry, .number = 36, .fragments = entry36},
    {.kind = journal_kind::entry,
     .number = 37,
     .fragments = entry37,
     .art = art37},
    {.kind = journal_kind::entry, .number = 38, .fragments = entry38},
    {.kind = journal_kind::entry, .number = 39, .fragments = entry39},
    {.kind = journal_kind::entry, .number = 40, .fragments = entry40},
    {.kind = journal_kind::entry,
     .number = 41,
     .fragments = entry41,
     .art = art41},
    {.kind = journal_kind::entry,
     .number = 42,
     .fragments = entry42,
     .art = art42},
    {.kind = journal_kind::entry, .number = 43, .fragments = entry43},
    {.kind = journal_kind::entry, .number = 44, .fragments = entry44},
    {.kind = journal_kind::entry, .number = 45, .fragments = entry45},
    {.kind = journal_kind::entry, .number = 46, .fragments = entry46},
    {.kind = journal_kind::entry, .number = 47, .fragments = entry47},
    {.kind = journal_kind::entry, .number = 48, .fragments = entry48},
    {.kind = journal_kind::entry, .number = 49, .fragments = entry49},
    {.kind = journal_kind::entry, .number = 50, .fragments = entry50},
    {.kind = journal_kind::entry, .number = 51, .fragments = entry51},
    {.kind = journal_kind::entry, .number = 52, .fragments = entry52},
    {.kind = journal_kind::entry, .number = 53, .fragments = entry53},
    {.kind = journal_kind::entry, .number = 54, .fragments = entry54},
    {.kind = journal_kind::entry, .number = 55, .fragments = entry55},
    {.kind = journal_kind::entry, .number = 56, .fragments = entry56},
    {.kind = journal_kind::entry, .number = 57, .fragments = entry57},
    {.kind = journal_kind::entry,
     .number = 58,
     .fragments = entry58,
     .art = art58},
    {.kind = journal_kind::tale, .number = 1, .fragments = tale01},
    {.kind = journal_kind::tale, .number = 2, .fragments = tale02},
    {.kind = journal_kind::tale, .number = 3, .fragments = tale03},
    {.kind = journal_kind::tale, .number = 4, .fragments = tale04},
    {.kind = journal_kind::tale, .number = 5, .fragments = tale05},
    {.kind = journal_kind::tale, .number = 6, .fragments = tale06},
    {.kind = journal_kind::tale, .number = 7, .fragments = tale07},
    {.kind = journal_kind::tale, .number = 8, .fragments = tale08},
    {.kind = journal_kind::tale, .number = 9, .fragments = tale09},
    {.kind = journal_kind::tale, .number = 10, .fragments = tale10},
    {.kind = journal_kind::tale, .number = 11, .fragments = tale11},
    {.kind = journal_kind::tale, .number = 12, .fragments = tale12},
    {.kind = journal_kind::tale, .number = 13, .fragments = tale13},
    {.kind = journal_kind::tale, .number = 14, .fragments = tale14},
    {.kind = journal_kind::tale, .number = 15, .fragments = tale15},
    {.kind = journal_kind::tale, .number = 16, .fragments = tale16},
    {.kind = journal_kind::tale, .number = 17, .fragments = tale17},
    {.kind = journal_kind::tale, .number = 18, .fragments = tale18},
    {.kind = journal_kind::tale, .number = 19, .fragments = tale19},
    {.kind = journal_kind::tale, .number = 20, .fragments = tale20},
    {.kind = journal_kind::tale, .number = 21, .fragments = tale21},
    {.kind = journal_kind::tale, .number = 22, .fragments = tale22},
    {.kind = journal_kind::tale, .number = 23, .fragments = tale23},
    {.kind = journal_kind::proclamation, .number = 59, .fragments = procl059},
    {.kind = journal_kind::proclamation, .number = 64, .fragments = procl064},
    {.kind = journal_kind::proclamation, .number = 78, .fragments = procl078},
    {.kind = journal_kind::proclamation, .number = 101, .fragments = procl101},
    {.kind = journal_kind::proclamation, .number = 109, .fragments = procl109},
    {.kind = journal_kind::proclamation, .number = 110, .fragments = procl110},
    {.kind = journal_kind::proclamation, .number = 114, .fragments = procl114},
    {.kind = journal_kind::proclamation, .number = 120, .fragments = procl120},
    {.kind = journal_kind::proclamation, .number = 126, .fragments = procl126},
    {.kind = journal_kind::proclamation, .number = 129, .fragments = procl129},
    {.kind = journal_kind::proclamation, .number = 134, .fragments = procl134},
    {.kind = journal_kind::proclamation, .number = 154, .fragments = procl154},
    {.kind = journal_kind::proclamation, .number = 156, .fragments = procl156},
    {.kind = journal_kind::proclamation, .number = 170, .fragments = procl170},
    {.kind = journal_kind::proclamation, .number = 190, .fragments = procl190},
    {.kind = journal_kind::proclamation, .number = 201, .fragments = procl201},
    {.kind = journal_kind::proclamation, .number = 204, .fragments = procl204},
    {.kind = journal_kind::proclamation, .number = 214, .fragments = procl214},
}};

/// The Adventurer's Journal as the Steam release ships it (#398): **the
/// same ninety-nine items, typeset again as text** rather than scanned.
/// Its pages are two printed pages to a sheet, two columns to a printed
/// page, like the scans above; the words are character codes in each
/// page's content stream, in one font whose `/ToUnicode` map is the only
/// fact needed to read them (`journal_text.h`).
///
/// **Measured, never transcribed**, by the rule every row in this file
/// keeps: offsets, lengths, decoded sizes, boxes in points, and a SHA-256
/// per item of the text this build reads out of those boxes. No word of
/// the document is here.
///
/// How the boxes were found, because the next person needs to know
/// whether to trust them. Every run of the eleven pages was placed by its
/// origin and cut into the four column bands by the column margins
/// (19.84, 167.24, 340.16 and 487.56 points). An item runs from its
/// heading to the next heading in reading order: `Journal Entry N:`,
/// `Proclamation` and a numeral, `Tale N:`, each the whole of its line or
/// the start of it. **Matter outside the grid ends an item's run in that
/// column**, as it does for the scans (`docs/journal.md` §3): a section's
/// title and introduction, the map legend's note under entry 6, and the
/// atlas's three map titles, which are set in another font and in another
/// size. A box's top and bottom are the midpoints to the nearest line
/// outside the item, and no line of anything else is inside one.
///
/// What came out: fifty-eight entries, twenty-three tales and eighteen
/// proclamations — the archive edition's ninety-nine items, by the same
/// numbers — in a hundred and fifteen pieces; every section ascends in
/// reading order and every item begins with its own heading.
///
/// **The pictures** are the archive edition's fourteen, on the same
/// entries: each is an image XObject placed inside its entry's column, or
/// across the page under it (entry 42), and each rectangle is the part of
/// the image the page's clip shows. Entry 37's first two maps are one
/// image here, cut at the blank band between them; the three map titles
/// are type set above the images and so are in no picture.
constexpr std::array<journal_text_font, 1> steam_fonts{{
    {.resource = "T1_0", .offset = 15555, .length = 609, .decoded = 1335},
}};
constexpr std::array<journal_text_page, 11> steam_pages{{
    {.page = 8,
     .offset = 570438,
     .length = 5456,
     .decoded = 31945,
     .fonts = steam_fonts},
    {.page = 9,
     .offset = 576881,
     .length = 5651,
     .decoded = 31244,
     .fonts = steam_fonts},
    {.page = 10,
     .offset = 583571,
     .length = 5836,
     .decoded = 29910,
     .fonts = steam_fonts},
    {.page = 11,
     .offset = 899622,
     .length = 6352,
     .decoded = 33291,
     .fonts = steam_fonts},
    {.page = 12,
     .offset = 1038729,
     .length = 6295,
     .decoded = 32350,
     .fonts = steam_fonts},
    {.page = 13,
     .offset = 1398956,
     .length = 6384,
     .decoded = 33300,
     .fonts = steam_fonts},
    {.page = 14,
     .offset = 1516500,
     .length = 549,
     .decoded = 1404,
     .fonts = steam_fonts},
    {.page = 15,
     .offset = 2986009,
     .length = 5891,
     .decoded = 30833,
     .fonts = steam_fonts},
    {.page = 16,
     .offset = 3402647,
     .length = 7123,
     .decoded = 37946,
     .fonts = steam_fonts},
    {.page = 17,
     .offset = 3410788,
     .length = 4807,
     .decoded = 24882,
     .fonts = steam_fonts},
    {.page = 18,
     .offset = 3588833,
     .length = 4822,
     .decoded = 23794,
     .fonts = steam_fonts},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation059{{
    {.page = 8, .box = {.left = 19, .bottom = 239, .right = 166, .top = 352}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation064{{
    {.page = 8, .box = {.left = 19, .bottom = 140, .right = 166, .top = 238}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation078{{
    {.page = 8, .box = {.left = 19, .bottom = 52, .right = 166, .top = 139}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation101{{
    {.page = 8, .box = {.left = 167, .bottom = 239, .right = 339, .top = 378}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation109{{
    {.page = 8, .box = {.left = 167, .bottom = 159, .right = 339, .top = 238}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation110{{
    {.page = 8, .box = {.left = 167, .bottom = 72, .right = 339, .top = 158}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation114{{
    {.page = 8, .box = {.left = 340, .bottom = 356, .right = 486, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation120{{
    {.page = 8, .box = {.left = 340, .bottom = 237, .right = 486, .top = 355}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation126{{
    {.page = 8, .box = {.left = 340, .bottom = 157, .right = 486, .top = 236}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation129{{
    {.page = 8, .box = {.left = 340, .bottom = 49, .right = 486, .top = 156}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation134{{
    {.page = 8, .box = {.left = 487, .bottom = 356, .right = 640, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation154{{
    {.page = 8, .box = {.left = 487, .bottom = 237, .right = 640, .top = 355}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation156{{
    {.page = 8, .box = {.left = 487, .bottom = 117, .right = 640, .top = 236}},
}};
constexpr std::array<journal_text_fragment, 2> steam_proclamation170{{
    {.page = 8, .box = {.left = 487, .bottom = 40, .right = 640, .top = 116}},
    {.page = 9, .box = {.left = 19, .bottom = 407, .right = 166, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation190{{
    {.page = 9, .box = {.left = 19, .bottom = 269, .right = 166, .top = 406}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation201{{
    {.page = 9, .box = {.left = 19, .bottom = 152, .right = 166, .top = 268}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation204{{
    {.page = 9, .box = {.left = 167, .bottom = 326, .right = 339, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_proclamation214{{
    {.page = 9, .box = {.left = 167, .bottom = 219, .right = 339, .top = 325}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry001{{
    {.page = 9, .box = {.left = 340, .bottom = 157, .right = 486, .top = 359}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry002{{
    {.page = 9, .box = {.left = 340, .bottom = 20, .right = 486, .top = 156}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry003{{
    {.page = 9, .box = {.left = 487, .bottom = 22, .right = 640, .top = 382}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry004{{
    {.page = 10, .box = {.left = 19, .bottom = 364, .right = 166, .top = 461}},
}};
constexpr std::array<journal_fragment, 1> steam_entry004_art{{
    {.page = 10,
     .offset = 762137,
     .length = 136467,
     .image = {.width = 561,
               .height = 558,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 561, .height = 558}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry005{{
    {.page = 10, .box = {.left = 19, .bottom = 166, .right = 166, .top = 363}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry006{{
    {.page = 10, .box = {.left = 19, .bottom = 111, .right = 166, .top = 165}},
    {.page = 10, .box = {.left = 167, .bottom = 358, .right = 339, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry007{{
    {.page = 10, .box = {.left = 167, .bottom = 114, .right = 339, .top = 357}},
    {.page = 10, .box = {.left = 340, .bottom = 270, .right = 486, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry008{{
    {.page = 10, .box = {.left = 340, .bottom = 122, .right = 486, .top = 269}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry009{{
    {.page = 10, .box = {.left = 340, .bottom = 24, .right = 486, .top = 121}},
    {.page = 10, .box = {.left = 487, .bottom = 368, .right = 640, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry010{{
    {.page = 10, .box = {.left = 487, .bottom = 269, .right = 640, .top = 367}},
}};
constexpr std::array<journal_fragment, 1> steam_entry010_art{{
    {.page = 10,
     .offset = 591323,
     .length = 115464,
     .image = {.width = 537,
               .height = 455,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 2, .top = 5, .width = 535, .height = 450}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry011{{
    {.page = 10, .box = {.left = 487, .bottom = 24, .right = 640, .top = 268}},
    {.page = 11, .box = {.left = 19, .bottom = 407, .right = 166, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry012{{
    {.page = 11, .box = {.left = 19, .bottom = 308, .right = 166, .top = 406}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry013{{
    {.page = 11, .box = {.left = 19, .bottom = 54, .right = 166, .top = 307}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry014{{
    {.page = 11, .box = {.left = 167, .bottom = 246, .right = 339, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry015{{
    {.page = 11, .box = {.left = 167, .bottom = 152, .right = 339, .top = 245}},
}};
constexpr std::array<journal_fragment, 1> steam_entry015_art{{
    {.page = 11,
     .offset = 907832,
     .length = 129857,
     .image = {.width = 532,
               .height = 552,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 3, .width = 532, .height = 546}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry016{{
    {.page = 11, .box = {.left = 167, .bottom = 30, .right = 339, .top = 151}},
    {.page = 11, .box = {.left = 340, .bottom = 290, .right = 486, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry017{{
    {.page = 11, .box = {.left = 340, .bottom = 161, .right = 486, .top = 289}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry018{{
    {.page = 11, .box = {.left = 340, .bottom = 24, .right = 486, .top = 160}},
    {.page = 11, .box = {.left = 487, .bottom = 388, .right = 640, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry019{{
    {.page = 11, .box = {.left = 487, .bottom = 269, .right = 640, .top = 387}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry020{{
    {.page = 11, .box = {.left = 487, .bottom = 44, .right = 640, .top = 268}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry021{{
    {.page = 12, .box = {.left = 19, .bottom = 227, .right = 166, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry022{{
    {.page = 12, .box = {.left = 19, .bottom = 142, .right = 166, .top = 226}},
}};
constexpr std::array<journal_fragment, 1> steam_entry022_art{{
    {.page = 12,
     .offset = 1046882,
     .length = 107151,
     .image = {.width = 571,
               .height = 361,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 4, .top = 4, .width = 567, .height = 353}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry023{{
    {.page = 12, .box = {.left = 19, .bottom = 30, .right = 166, .top = 141}},
    {.page = 12, .box = {.left = 167, .bottom = 349, .right = 339, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry024{{
    {.page = 12, .box = {.left = 167, .bottom = 73, .right = 339, .top = 348}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry025{{
    {.page = 12, .box = {.left = 167, .bottom = 24, .right = 339, .top = 72}},
    {.page = 12, .box = {.left = 340, .bottom = 241, .right = 486, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry026{{
    {.page = 12, .box = {.left = 340, .bottom = 26, .right = 486, .top = 240}},
    {.page = 12, .box = {.left = 487, .bottom = 339, .right = 640, .top = 463}},
}};
constexpr std::array<journal_fragment, 1> steam_entry026_art{{
    {.page = 12,
     .offset = 1155949,
     .length = 179137,
     .image = {.width = 549,
               .height = 461,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 549, .height = 459}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry027{{
    {.page = 12, .box = {.left = 487, .bottom = 132, .right = 640, .top = 338}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry028{{
    {.page = 12, .box = {.left = 487, .bottom = 103, .right = 640, .top = 131}},
}};
constexpr std::array<journal_fragment, 1> steam_entry028_art{{
    {.page = 12,
     .offset = 1336943,
     .length = 60984,
     .image = {.width = 561,
               .height = 298,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 561, .height = 296}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry029{{
    {.page = 13, .box = {.left = 19, .bottom = 369, .right = 166, .top = 461}},
}};
constexpr std::array<journal_fragment, 1> steam_entry029_art{{
    {.page = 13,
     .offset = 1417808,
     .length = 97650,
     .image = {.width = 522,
               .height = 529,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 522, .height = 529}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry030{{
    {.page = 13, .box = {.left = 19, .bottom = 61, .right = 166, .top = 368}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry031{{
    {.page = 13, .box = {.left = 167, .bottom = 246, .right = 339, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry032{{
    {.page = 13, .box = {.left = 167, .bottom = 90, .right = 339, .top = 245}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry033{{
    {.page = 13, .box = {.left = 340, .bottom = 305, .right = 486, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry034{{
    {.page = 13, .box = {.left = 340, .bottom = 166, .right = 486, .top = 304}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry035{{
    {.page = 13, .box = {.left = 340, .bottom = 30, .right = 486, .top = 165}},
    {.page = 13, .box = {.left = 487, .bottom = 358, .right = 640, .top = 463}},
}};
constexpr std::array<journal_fragment, 1> steam_entry035_art{{
    {.page = 13,
     .offset = 1407195,
     .length = 8756,
     .image = {.width = 471,
               .height = 76,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 471, .height = 76}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry036{{
    {.page = 13, .box = {.left = 487, .bottom = 65, .right = 640, .top = 357}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry037{{
    {.page = 14, .box = {.left = 19, .bottom = 431, .right = 166, .top = 463}},
}};
constexpr std::array<journal_fragment, 3> steam_entry037_art{{
    {.page = 14,
     .offset = 1518909,
     .length = 819641,
     .image = {.width = 1213,
               .height = 1642,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 5, .width = 1213, .height = 694}},
    {.page = 14,
     .offset = 1518909,
     .length = 819641,
     .image = {.width = 1213,
               .height = 1642,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 815, .width = 1213, .height = 813}},
    {.page = 14,
     .offset = 2340410,
     .length = 644570,
     .image = {.width = 1197,
               .height = 1626,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 3, .top = 5, .width = 1190, .height = 1621}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry038{{
    {.page = 15, .box = {.left = 19, .bottom = 246, .right = 166, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry039{{
    {.page = 15, .box = {.left = 19, .bottom = 129, .right = 166, .top = 245}},
    {.page = 15, .box = {.left = 167, .bottom = 388, .right = 339, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry040{{
    {.page = 15, .box = {.left = 167, .bottom = 308, .right = 339, .top = 387}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry041{{
    {.page = 15, .box = {.left = 167, .bottom = 213, .right = 339, .top = 307}},
}};
constexpr std::array<journal_fragment, 1> steam_entry041_art{{
    {.page = 15,
     .offset = 3087968,
     .length = 313691,
     .image = {.width = 533,
               .height = 540,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 5, .width = 533, .height = 530}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry042{{
    {.page = 15, .box = {.left = 167, .bottom = 121, .right = 339, .top = 212}},
}};
constexpr std::array<journal_fragment, 1> steam_entry042_art{{
    {.page = 15,
     .offset = 2993758,
     .length = 92294,
     .image = {.width = 1072,
               .height = 381,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 1072, .height = 381}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry043{{
    {.page = 15, .box = {.left = 340, .bottom = 23, .right = 486, .top = 461}},
    {.page = 15, .box = {.left = 487, .bottom = 388, .right = 640, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry044{{
    {.page = 15, .box = {.left = 487, .bottom = 46, .right = 640, .top = 387}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry045{{
    {.page = 16, .box = {.left = 19, .bottom = 23, .right = 166, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry046{{
    {.page = 16, .box = {.left = 167, .bottom = 119, .right = 339, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry047{{
    {.page = 16, .box = {.left = 167, .bottom = 31, .right = 339, .top = 118}},
    {.page = 16, .box = {.left = 340, .bottom = 368, .right = 486, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry048{{
    {.page = 16, .box = {.left = 340, .bottom = 132, .right = 486, .top = 367}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry049{{
    {.page = 16, .box = {.left = 340, .bottom = 24, .right = 486, .top = 131}},
    {.page = 16, .box = {.left = 487, .bottom = 349, .right = 640, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry050{{
    {.page = 16, .box = {.left = 487, .bottom = 85, .right = 640, .top = 348}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry051{{
    {.page = 17, .box = {.left = 19, .bottom = 237, .right = 166, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry052{{
    {.page = 17, .box = {.left = 19, .bottom = 90, .right = 166, .top = 236}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry053{{
    {.page = 17, .box = {.left = 167, .bottom = 364, .right = 339, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry054{{
    {.page = 17, .box = {.left = 167, .bottom = 149, .right = 339, .top = 363}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry055{{
    {.page = 17, .box = {.left = 340, .bottom = 305, .right = 486, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry056{{
    {.page = 17, .box = {.left = 340, .bottom = 215, .right = 486, .top = 304}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry057{{
    {.page = 17, .box = {.left = 340, .bottom = 108, .right = 486, .top = 214}},
    {.page = 17, .box = {.left = 487, .bottom = 358, .right = 640, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_entry058{{
    {.page = 17, .box = {.left = 487, .bottom = 330, .right = 640, .top = 357}},
}};
constexpr std::array<journal_fragment, 1> steam_entry058_art{{
    {.page = 17,
     .offset = 3417453,
     .length = 170392,
     .image = {.width = 557,
               .height = 556,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 5, .width = 557, .height = 546}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale001{{
    {.page = 18, .box = {.left = 19, .bottom = 240, .right = 166, .top = 277}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale002{{
    {.page = 18, .box = {.left = 19, .bottom = 202, .right = 166, .top = 239}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale003{{
    {.page = 18, .box = {.left = 19, .bottom = 164, .right = 166, .top = 201}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale004{{
    {.page = 18, .box = {.left = 19, .bottom = 116, .right = 166, .top = 163}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale005{{
    {.page = 18, .box = {.left = 19, .bottom = 81, .right = 166, .top = 115}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale006{{
    {.page = 18, .box = {.left = 167, .bottom = 345, .right = 339, .top = 408}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale007{{
    {.page = 18, .box = {.left = 167, .bottom = 307, .right = 339, .top = 344}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale008{{
    {.page = 18, .box = {.left = 167, .bottom = 279, .right = 339, .top = 306}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale009{{
    {.page = 18, .box = {.left = 167, .bottom = 221, .right = 339, .top = 278}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale010{{
    {.page = 18, .box = {.left = 167, .bottom = 184, .right = 339, .top = 220}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale011{{
    {.page = 18, .box = {.left = 167, .bottom = 148, .right = 339, .top = 183}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale012{{
    {.page = 18, .box = {.left = 340, .bottom = 417, .right = 486, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale013{{
    {.page = 18, .box = {.left = 340, .bottom = 379, .right = 486, .top = 416}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale014{{
    {.page = 18, .box = {.left = 340, .bottom = 341, .right = 486, .top = 378}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale015{{
    {.page = 18, .box = {.left = 340, .bottom = 294, .right = 486, .top = 340}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale016{{
    {.page = 18, .box = {.left = 340, .bottom = 256, .right = 486, .top = 293}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale017{{
    {.page = 18, .box = {.left = 340, .bottom = 208, .right = 486, .top = 255}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale018{{
    {.page = 18, .box = {.left = 340, .bottom = 151, .right = 486, .top = 207}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale019{{
    {.page = 18, .box = {.left = 340, .bottom = 105, .right = 486, .top = 150}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale020{{
    {.page = 18, .box = {.left = 487, .bottom = 407, .right = 640, .top = 463}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale021{{
    {.page = 18, .box = {.left = 487, .bottom = 360, .right = 640, .top = 406}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale022{{
    {.page = 18, .box = {.left = 487, .bottom = 302, .right = 640, .top = 359}},
}};
constexpr std::array<journal_text_fragment, 1> steam_tale023{{
    {.page = 18, .box = {.left = 487, .bottom = 257, .right = 640, .top = 301}},
}};
constexpr std::array<journal_entry_fact, 99> steam_entries{{
    {.kind = journal_kind::proclamation,
     .number = 59,
     .art = {},
     .text = steam_proclamation059,
     .text_sha256 =
         "8aac1c6502f2f8e9c46fac5001dbbcfd542f283c20e392a14d69c63edd306c24"},
    {.kind = journal_kind::proclamation,
     .number = 64,
     .art = {},
     .text = steam_proclamation064,
     .text_sha256 =
         "70bdaf2b484d537df8422451da246bcbe45280fa84e52fc41d3b25c2247f6a83"},
    {.kind = journal_kind::proclamation,
     .number = 78,
     .art = {},
     .text = steam_proclamation078,
     .text_sha256 =
         "60a7a261d4089eb669e1afc8dad2fda84889511e27adf1a9852e0b4c26deb5eb"},
    {.kind = journal_kind::proclamation,
     .number = 101,
     .art = {},
     .text = steam_proclamation101,
     .text_sha256 =
         "e716ea58b66e644ee2576cf5889b562951e512d3637e1fa7e1b01c5b62dd18fe"},
    {.kind = journal_kind::proclamation,
     .number = 109,
     .art = {},
     .text = steam_proclamation109,
     .text_sha256 =
         "5178f1940d82b869011afcbeb76afa6c9911ae0af00c448cbf3dfbcbbbc7e214"},
    {.kind = journal_kind::proclamation,
     .number = 110,
     .art = {},
     .text = steam_proclamation110,
     .text_sha256 =
         "2f770e9de80342b48af6cecd151185850215273d659d5c3accfd71df6f814d96"},
    {.kind = journal_kind::proclamation,
     .number = 114,
     .art = {},
     .text = steam_proclamation114,
     .text_sha256 =
         "601d15798bc322a36dced22473c68e59fe95cf153fbb078f3cb9ec6b3c562f29"},
    {.kind = journal_kind::proclamation,
     .number = 120,
     .art = {},
     .text = steam_proclamation120,
     .text_sha256 =
         "7873d72756263b6b79e91d3cce760096d3a1b501a9d91e349c8b6304e1120726"},
    {.kind = journal_kind::proclamation,
     .number = 126,
     .art = {},
     .text = steam_proclamation126,
     .text_sha256 =
         "da8da89f8525bc2fc3d6873b2c337a6b72aceded5b543c2c3ae831e37cb158e2"},
    {.kind = journal_kind::proclamation,
     .number = 129,
     .art = {},
     .text = steam_proclamation129,
     .text_sha256 =
         "499b9b756cb2aeccf8702ae451e2d4a11f3324afe94d47c592034d26c8f14c53"},
    {.kind = journal_kind::proclamation,
     .number = 134,
     .art = {},
     .text = steam_proclamation134,
     .text_sha256 =
         "dd6710646dd145916ccd1f0ba7a6bee2678dc6b2f089b8d48869406cc0845dfa"},
    {.kind = journal_kind::proclamation,
     .number = 154,
     .art = {},
     .text = steam_proclamation154,
     .text_sha256 =
         "8ba9dad4c84b8d4ddf6745398022c80fbfe27491fda801d263f5fcb48ba51688"},
    {.kind = journal_kind::proclamation,
     .number = 156,
     .art = {},
     .text = steam_proclamation156,
     .text_sha256 =
         "0b2dcdd8aa9c5d52b4cd25aab994ee85f68d85544b4e458783cd4776ac2ee182"},
    {.kind = journal_kind::proclamation,
     .number = 170,
     .art = {},
     .text = steam_proclamation170,
     .text_sha256 =
         "099f3f2dd99b543ba444bf2edaf29c7798f8fb21eac10a0526c2c9504d6f5df7"},
    {.kind = journal_kind::proclamation,
     .number = 190,
     .art = {},
     .text = steam_proclamation190,
     .text_sha256 =
         "ec7bfe423239586c55ea8d20f0edc519975be2b5c97f042e01957ad0eb69ca78"},
    {.kind = journal_kind::proclamation,
     .number = 201,
     .art = {},
     .text = steam_proclamation201,
     .text_sha256 =
         "d5aa7aafc5590e7d00d83839e77f4b6d41edc2770eb5360a319913f38786bf57"},
    {.kind = journal_kind::proclamation,
     .number = 204,
     .art = {},
     .text = steam_proclamation204,
     .text_sha256 =
         "60b65cdf8f3da60024ae86e07d956eaf59c786b227e9514903a19a0560dd5142"},
    {.kind = journal_kind::proclamation,
     .number = 214,
     .art = {},
     .text = steam_proclamation214,
     .text_sha256 =
         "21c3ab76af96d9bea8f86b0fbd42beafd52b5e7ce55849cb4f1579d7a7a117fe"},
    {.kind = journal_kind::entry,
     .number = 1,
     .art = {},
     .text = steam_entry001,
     .text_sha256 =
         "a5706c12d653738f5748f08e91c4cdb21fd70a4c4c3fa04ac9bf50d882978fe9"},
    {.kind = journal_kind::entry,
     .number = 2,
     .art = {},
     .text = steam_entry002,
     .text_sha256 =
         "b7dfb14070bb075486f116d6a2307498b755815835357ea493bf78ceb0423edd"},
    {.kind = journal_kind::entry,
     .number = 3,
     .art = {},
     .text = steam_entry003,
     .text_sha256 =
         "5a85a9cb57e42a234dda90c46d841e6723d632e87d980652f601dc2ba2b30de4"},
    {.kind = journal_kind::entry,
     .number = 4,
     .art = steam_entry004_art,
     .text = steam_entry004,
     .text_sha256 =
         "6e3b89f56a87aca876fe84ff55603beca6c52f944760dcf2b892f596e6f2867f"},
    {.kind = journal_kind::entry,
     .number = 5,
     .art = {},
     .text = steam_entry005,
     .text_sha256 =
         "8464933f831c2309eda415ae95dd214c18d85eef3ac659861eb447772c4f9c48"},
    {.kind = journal_kind::entry,
     .number = 6,
     .art = {},
     .text = steam_entry006,
     .text_sha256 =
         "529265903d64e1878e70954e484c4e74f584e8834a1a53c6d303fca295dd4f98"},
    {.kind = journal_kind::entry,
     .number = 7,
     .art = {},
     .text = steam_entry007,
     .text_sha256 =
         "5f4b0ca392fa659ebecbce5fe4863254ab4b93226fea6302cf69267fe9bcb549"},
    {.kind = journal_kind::entry,
     .number = 8,
     .art = {},
     .text = steam_entry008,
     .text_sha256 =
         "38cb207bfe6bdf5bdb5b699297d41ab542313d1170723fb3800bba22df084c8e"},
    {.kind = journal_kind::entry,
     .number = 9,
     .art = {},
     .text = steam_entry009,
     .text_sha256 =
         "70132a04d88c71fa6cc94decd3c2244d21b393c38b3ed49da7e258303ad8399a"},
    {.kind = journal_kind::entry,
     .number = 10,
     .art = steam_entry010_art,
     .text = steam_entry010,
     .text_sha256 =
         "bc30899093c9878aa22493d0581653f7a823d1260fe2cf0917beb9d0e56a7236"},
    {.kind = journal_kind::entry,
     .number = 11,
     .art = {},
     .text = steam_entry011,
     .text_sha256 =
         "d8cca90f5a1167a896dffd0814dea9985f9e84f0bc2c4349f53c407b0d03e7f4"},
    {.kind = journal_kind::entry,
     .number = 12,
     .art = {},
     .text = steam_entry012,
     .text_sha256 =
         "0057a81af2c823e695f5b4c186acef738a4309166f2edf28b3eb8df2aaaf3208"},
    {.kind = journal_kind::entry,
     .number = 13,
     .art = {},
     .text = steam_entry013,
     .text_sha256 =
         "606761492842a37c47926c16343b0a98495a200db39f5f3f47dea464519aa2f6"},
    {.kind = journal_kind::entry,
     .number = 14,
     .art = {},
     .text = steam_entry014,
     .text_sha256 =
         "e8a88ebd6bb289d9eba22e8eb220f1086141afb6a603c07c5287a7ee6318415e"},
    {.kind = journal_kind::entry,
     .number = 15,
     .art = steam_entry015_art,
     .text = steam_entry015,
     .text_sha256 =
         "5f4bbaf8e7fc022eb53887774a322e00a3a438fb0caa798c432a39907049fae5"},
    {.kind = journal_kind::entry,
     .number = 16,
     .art = {},
     .text = steam_entry016,
     .text_sha256 =
         "b0e6bfde0eba2f9437aaa03c5c9684c1090c0b0bec752cc7c93bea994cca0dfa"},
    {.kind = journal_kind::entry,
     .number = 17,
     .art = {},
     .text = steam_entry017,
     .text_sha256 =
         "d9f871dcbcbe764b5aae978a68214f0ae75a70c67041e4e8b2dc8baabf3cd7a3"},
    {.kind = journal_kind::entry,
     .number = 18,
     .art = {},
     .text = steam_entry018,
     .text_sha256 =
         "958853b27ab3089ff4ec8a0fbfb01f67634c137e5e98ab8957fc712cf7deaf39"},
    {.kind = journal_kind::entry,
     .number = 19,
     .art = {},
     .text = steam_entry019,
     .text_sha256 =
         "3b00a6e21d23ebe92be6724e65cbf0ecc662a86967bc7c586aabef6b16725d46"},
    {.kind = journal_kind::entry,
     .number = 20,
     .art = {},
     .text = steam_entry020,
     .text_sha256 =
         "de31d2f7f7d77c822b6072681384790ba9069e3fe8ff376f8c945c02cf88545b"},
    {.kind = journal_kind::entry,
     .number = 21,
     .art = {},
     .text = steam_entry021,
     .text_sha256 =
         "c0ba8d4111d873c1507d58cfe4d6925f81100272e5597df652215d29a03f10f8"},
    {.kind = journal_kind::entry,
     .number = 22,
     .art = steam_entry022_art,
     .text = steam_entry022,
     .text_sha256 =
         "ad392b7b59a9d09186e76a82f45546524f805c2104776d26f63a9dbcf1d676c2"},
    {.kind = journal_kind::entry,
     .number = 23,
     .art = {},
     .text = steam_entry023,
     .text_sha256 =
         "0d10dc557e9d4f036da1a5fe780986f5a0c44d9ab8d3f050b0745cfdd68cf19f"},
    {.kind = journal_kind::entry,
     .number = 24,
     .art = {},
     .text = steam_entry024,
     .text_sha256 =
         "6397528e841754a6a7ca0040b865b05ffe0fd68e4d01e74fea2fbe7593d649a9"},
    {.kind = journal_kind::entry,
     .number = 25,
     .art = {},
     .text = steam_entry025,
     .text_sha256 =
         "3b63728c0254138013257a5806686d8a4f6630dc2fbfd307d55ad49a7c408a14"},
    {.kind = journal_kind::entry,
     .number = 26,
     .art = steam_entry026_art,
     .text = steam_entry026,
     .text_sha256 =
         "e2dbd07b184f661e45b0a0aa1feb674001d686f0d9b7b299a701873048b9e3bc"},
    {.kind = journal_kind::entry,
     .number = 27,
     .art = {},
     .text = steam_entry027,
     .text_sha256 =
         "3986b5620999ff1d75cc225c3f38407b73de42f7d9bd08892fb235c6f725249e"},
    {.kind = journal_kind::entry,
     .number = 28,
     .art = steam_entry028_art,
     .text = steam_entry028,
     .text_sha256 =
         "a10c7fdd21dd2c381cddfdfa3e8eae132e0fe64973140307f42ed32e592189ee"},
    {.kind = journal_kind::entry,
     .number = 29,
     .art = steam_entry029_art,
     .text = steam_entry029,
     .text_sha256 =
         "d96bc586c832a5aba939a2cfa35b99476c2acc0e1ce29695e70118cfb66716bf"},
    {.kind = journal_kind::entry,
     .number = 30,
     .art = {},
     .text = steam_entry030,
     .text_sha256 =
         "8f3977514702836c2a04d85e218e1915743b0a0ef5fe74fff5af1d429a71f57f"},
    {.kind = journal_kind::entry,
     .number = 31,
     .art = {},
     .text = steam_entry031,
     .text_sha256 =
         "5bb2ff2f5c0f89c1eada6cc281178c1d66d256a1b3507256fa2369ad9f4b2b58"},
    {.kind = journal_kind::entry,
     .number = 32,
     .art = {},
     .text = steam_entry032,
     .text_sha256 =
         "52e588d8c1cede02af62dde7eda488497a3cfd0623337e82c639b43cf136a972"},
    {.kind = journal_kind::entry,
     .number = 33,
     .art = {},
     .text = steam_entry033,
     .text_sha256 =
         "362e7f00fb773f6889649e8ca08831c9f12fdde44b6a1dfab021d4aa56fcf662"},
    {.kind = journal_kind::entry,
     .number = 34,
     .art = {},
     .text = steam_entry034,
     .text_sha256 =
         "e104e3cef853ba243441f1a42c055f71261e4fbde6b85f31c789310da7aa4a7e"},
    {.kind = journal_kind::entry,
     .number = 35,
     .art = steam_entry035_art,
     .text = steam_entry035,
     .text_sha256 =
         "b8949a25d191d5395195c33dba065599a962a51fa6acc423f40cec1f3875ede3"},
    {.kind = journal_kind::entry,
     .number = 36,
     .art = {},
     .text = steam_entry036,
     .text_sha256 =
         "88ed23ecb73df96fce871d138fcd6921c90fa27d766477bccdd3c36928de4853"},
    {.kind = journal_kind::entry,
     .number = 37,
     .art = steam_entry037_art,
     .text = steam_entry037,
     .text_sha256 =
         "c98546b189555a2d46789a70dfdc4373187c135286954fe079d565b8c4960ce5"},
    {.kind = journal_kind::entry,
     .number = 38,
     .art = {},
     .text = steam_entry038,
     .text_sha256 =
         "ba6e25d7feb62d4cc6f2ea710b824c962bb72ea3545f9ea1589bf855e43d85f1"},
    {.kind = journal_kind::entry,
     .number = 39,
     .art = {},
     .text = steam_entry039,
     .text_sha256 =
         "4b77c38f29b59cc465f557a288447a32398274c4bcf603a265eff7486448c342"},
    {.kind = journal_kind::entry,
     .number = 40,
     .art = {},
     .text = steam_entry040,
     .text_sha256 =
         "2e0f6c62faa189365892dd8c93bfee1886b54f05c4596d9ace1c0929dbb6fff6"},
    {.kind = journal_kind::entry,
     .number = 41,
     .art = steam_entry041_art,
     .text = steam_entry041,
     .text_sha256 =
         "8c5f0cd4748b75b1a084e04c5556d0a1b86ceb083464c7aa46b63a475c8e8409"},
    {.kind = journal_kind::entry,
     .number = 42,
     .art = steam_entry042_art,
     .text = steam_entry042,
     .text_sha256 =
         "a003a8801e0e817c4ac9946acb0d896a62447ae558b0c216f33cdb9d47427ace"},
    {.kind = journal_kind::entry,
     .number = 43,
     .art = {},
     .text = steam_entry043,
     .text_sha256 =
         "322f5e5682938dd6a932b1f1e20ac4aec523cac0ca2a53c8f3d825a5e07a6aa0"},
    {.kind = journal_kind::entry,
     .number = 44,
     .art = {},
     .text = steam_entry044,
     .text_sha256 =
         "3af4f3fde3013eca895df8271185ede582fb307c02db1190dd8a8cab40638d1e"},
    {.kind = journal_kind::entry,
     .number = 45,
     .art = {},
     .text = steam_entry045,
     .text_sha256 =
         "14f673a0ed9864c5ca0ac99ce67c62e1d764aa0553d3b17ad800f0eaa7be4951"},
    {.kind = journal_kind::entry,
     .number = 46,
     .art = {},
     .text = steam_entry046,
     .text_sha256 =
         "7962302b8d6f1bd772216f2bb9ec226cd6f5748b4de31e240cc37fb16af2473b"},
    {.kind = journal_kind::entry,
     .number = 47,
     .art = {},
     .text = steam_entry047,
     .text_sha256 =
         "875c1c9a91eb4769c12505c29ec1e9ac70b5dd7f583a27622b01773a77ab3a33"},
    {.kind = journal_kind::entry,
     .number = 48,
     .art = {},
     .text = steam_entry048,
     .text_sha256 =
         "ba5bbdf91aa99a9eec6ad1152b100d11524b21640150e61cb49c6cc40ced606e"},
    {.kind = journal_kind::entry,
     .number = 49,
     .art = {},
     .text = steam_entry049,
     .text_sha256 =
         "b0fa01e447f7c33f28e8499fafa9eecd4b8b140cf85158a142065a5f9a0949f0"},
    {.kind = journal_kind::entry,
     .number = 50,
     .art = {},
     .text = steam_entry050,
     .text_sha256 =
         "011116e98190260438e2579fd6756cb169291baad17e54d8d2aad72b2a21f34a"},
    {.kind = journal_kind::entry,
     .number = 51,
     .art = {},
     .text = steam_entry051,
     .text_sha256 =
         "922ff1a6fd636475f287ab514d42d5e17fc44615e736335cabaea7788cc71189"},
    {.kind = journal_kind::entry,
     .number = 52,
     .art = {},
     .text = steam_entry052,
     .text_sha256 =
         "61084c38bdaa5703dfa50b6e29ca4cffc1fee33e6e5cf99996af94c4c80ed1be"},
    {.kind = journal_kind::entry,
     .number = 53,
     .art = {},
     .text = steam_entry053,
     .text_sha256 =
         "6aa44121868e87b34aa89e959641320a23653b93c87787ad16c925c6a30bf693"},
    {.kind = journal_kind::entry,
     .number = 54,
     .art = {},
     .text = steam_entry054,
     .text_sha256 =
         "36b78defdbc6f3a7ca53f8a4ae4af65689720c46a4cff2ae6ddf93597c23e77b"},
    {.kind = journal_kind::entry,
     .number = 55,
     .art = {},
     .text = steam_entry055,
     .text_sha256 =
         "8892b61d925219a4377309b730ac11eceb451618abeb80734b53513e2ba0914e"},
    {.kind = journal_kind::entry,
     .number = 56,
     .art = {},
     .text = steam_entry056,
     .text_sha256 =
         "66c686174ffce5c03e135b1fd565b7f2f4de1776a3c83213baabca4ff1ab8cf7"},
    {.kind = journal_kind::entry,
     .number = 57,
     .art = {},
     .text = steam_entry057,
     .text_sha256 =
         "ccebcb8f82b76d2e0cf384c03f5b0e296f2e098df997067a0d9b4a6ad5a02271"},
    {.kind = journal_kind::entry,
     .number = 58,
     .art = steam_entry058_art,
     .text = steam_entry058,
     .text_sha256 =
         "b81038a7ab8af419f5280d057ca9f90e3726877dab66228a5880d5a5e138f210"},
    {.kind = journal_kind::tale,
     .number = 1,
     .art = {},
     .text = steam_tale001,
     .text_sha256 =
         "57cdb0843d5301dd076feb0fc3bbba59196dd904df0d95368cc6057321da1c1d"},
    {.kind = journal_kind::tale,
     .number = 2,
     .art = {},
     .text = steam_tale002,
     .text_sha256 =
         "d0a1fa31052bc9b5e21c5a268a60fad6533b54dada15b662c9caf6b7b5d71c83"},
    {.kind = journal_kind::tale,
     .number = 3,
     .art = {},
     .text = steam_tale003,
     .text_sha256 =
         "be5c3304c0c18069595273f07e6e91bc79722451060036a1172fdc2019f9430e"},
    {.kind = journal_kind::tale,
     .number = 4,
     .art = {},
     .text = steam_tale004,
     .text_sha256 =
         "461e4a33c0ca73563329649167a8164c06675f1932b2cc3331830e3035b160d3"},
    {.kind = journal_kind::tale,
     .number = 5,
     .art = {},
     .text = steam_tale005,
     .text_sha256 =
         "0e18124fb28af61bb0de2d8f0685912b2589ee3f21d373a88249e570f9034085"},
    {.kind = journal_kind::tale,
     .number = 6,
     .art = {},
     .text = steam_tale006,
     .text_sha256 =
         "7d863ac8da3956cdbd0e3778f3aceaa15a249fc926352f4694ffd365a92d3906"},
    {.kind = journal_kind::tale,
     .number = 7,
     .art = {},
     .text = steam_tale007,
     .text_sha256 =
         "36f1d6592183911ce7a29d0df93c8d88af2bf1d8d25938e6027075139923ff40"},
    {.kind = journal_kind::tale,
     .number = 8,
     .art = {},
     .text = steam_tale008,
     .text_sha256 =
         "c4f3c7223ff07ee3a4e227c790a82e2b171a2fd967fee3fdc90b003872436d82"},
    {.kind = journal_kind::tale,
     .number = 9,
     .art = {},
     .text = steam_tale009,
     .text_sha256 =
         "43ef20f3d32a2143556112959eeecdf4228b270a3954d1bd25cf4d182edff86f"},
    {.kind = journal_kind::tale,
     .number = 10,
     .art = {},
     .text = steam_tale010,
     .text_sha256 =
         "28b80bc440dff59b1c684b5083aae08083b8d026bbe91898a31804d48d7d53b6"},
    {.kind = journal_kind::tale,
     .number = 11,
     .art = {},
     .text = steam_tale011,
     .text_sha256 =
         "e492dabf3fcd17da239d47a2c38629078ac6e98a235c27fcbd855a65e287af24"},
    {.kind = journal_kind::tale,
     .number = 12,
     .art = {},
     .text = steam_tale012,
     .text_sha256 =
         "2d77dad0f4db61aa3a2bb1ec7436e4a5a2598871203cdfcd28894914128b21a7"},
    {.kind = journal_kind::tale,
     .number = 13,
     .art = {},
     .text = steam_tale013,
     .text_sha256 =
         "e706f0ac7fdc57da0947812aca1166dd501dd3c09851605990577a445650eb50"},
    {.kind = journal_kind::tale,
     .number = 14,
     .art = {},
     .text = steam_tale014,
     .text_sha256 =
         "ebc0e681c3187ff3fdb67d0d1653f08904a2f418068ce7f246d1e82ac4b721e0"},
    {.kind = journal_kind::tale,
     .number = 15,
     .art = {},
     .text = steam_tale015,
     .text_sha256 =
         "df4235b4c5052a56bfb6515b6219f44d7a1abd24b3dc09eb7611f6d1077b1fb7"},
    {.kind = journal_kind::tale,
     .number = 16,
     .art = {},
     .text = steam_tale016,
     .text_sha256 =
         "ae9530e7c9f2ecfee8988ecce65b53d0bafdbe8dfc0ba7d7bdbfa13ee919d410"},
    {.kind = journal_kind::tale,
     .number = 17,
     .art = {},
     .text = steam_tale017,
     .text_sha256 =
         "2b725451f687625c6f32059573f93571a328d2413230321891a503adb776fd56"},
    {.kind = journal_kind::tale,
     .number = 18,
     .art = {},
     .text = steam_tale018,
     .text_sha256 =
         "4ea0e09e6632cb9a8a6fb1d4fc84657cb0b80d6f7b8dc4e1936f420baf6080fd"},
    {.kind = journal_kind::tale,
     .number = 19,
     .art = {},
     .text = steam_tale019,
     .text_sha256 =
         "4e0de4002ce820a176478c96a34ef163fbbf7ac31f659d5f5e62ed219efae8c8"},
    {.kind = journal_kind::tale,
     .number = 20,
     .art = {},
     .text = steam_tale020,
     .text_sha256 =
         "9887fa62fd3b26749716ade413e627fcb36e694d52438f0b7b966179cffe155a"},
    {.kind = journal_kind::tale,
     .number = 21,
     .art = {},
     .text = steam_tale021,
     .text_sha256 =
         "c5805608ffb086790551afa998148b19922c8f09705fe004336c7e88049db4c7"},
    {.kind = journal_kind::tale,
     .number = 22,
     .art = {},
     .text = steam_tale022,
     .text_sha256 =
         "db3f054a0466c306b66e47923736505e6e67e6639eb367cd6be659f5955fb4db"},
    {.kind = journal_kind::tale,
     .number = 23,
     .art = {},
     .text = steam_tale023,
     .text_sha256 =
         "577d8db41a73af2a061365e0f11cd1feabc9dca9488b244da094cf46005a6285"},
}};

// --- curse edition begin
/// The Adventurer's Journal of **Curse of the Azure Bonds** as the Steam
/// release ships it (#555): seventeen pages, typeset as text with its
/// pictures placed as images, so it is read by §3a's route and no engine.
/// The pages are two printed pages to a sheet and two columns to a printed
/// page, like the Pool of Radiance Steam edition's.
///
/// **Measured, never transcribed**: offsets, lengths, decoded sizes, boxes
/// in points, and a SHA-256 per item of the text this build reads out of
/// those boxes. No word of the document is here.
///
/// How the boxes were found. Every line of the pages with items on them
/// was placed by its origin and cut into the four column bands, whose
/// margins are 28.35, 211.2, 416.7 and 599.5 points. An item runs from
/// its heading to the next in reading order: `Journal Entry N` and
/// `Tavern Tale N`, set larger than the body and, all but four of them,
/// after a dingbat. **Matter outside the grid ends an item's run**: the
/// introduction and its printed notes, set in another face, the two
/// sections' titles and their introductions, and the page at the end.
/// A box's top and bottom are the midpoints to the nearest line outside
/// the item. Two of them are cut where the column's margin moves: three
/// tales are set narrower beside a drawing of a wand that belongs to none
/// of them. And two pictures span both columns of a printed page, under
/// their own entry's heading, with the entry before it carried on at the
/// top of both columns; that entry's piece in the second column is its
/// last, not the next entry's first.
///
/// **The dingbat is an ornament** (`journal_text_font::ornament`): its map
/// reads it as a letter, and it is dropped.
///
/// What came out: fifty-nine entries and sixty-two tales in a hundred and
/// forty-one pieces; each section ascends in reading order and every item
/// begins with its own heading.
///
/// **The pictures** are nine, on nine entries, each an image placed in
/// its entry's column or across the page under its heading, and each
/// rectangle is the part of the image the page's clip shows. The map's
/// labels are in the images. Not in the table: the introduction's map and
/// the printed notes' three drawings, which belong to no numbered item,
/// and the wand beside the tales.
constexpr std::array<journal_text_font, 1> curse_fonts_1{{
    {.resource = "T1_1", .offset = 8496408, .length = 601, .decoded = 1323},
}};
constexpr std::array<journal_text_font, 2> curse_fonts_2{{
    {.resource = "T1_2", .offset = 8496408, .length = 601, .decoded = 1323},
    {.resource = "TT0",
     .offset = 8687742,
     .length = 235,
     .decoded = 350,
     .ornament = true},
}};
constexpr std::array<journal_text_font, 2> curse_fonts_3{{
    {.resource = "T1_1", .offset = 8496408, .length = 601, .decoded = 1323},
    {.resource = "TT0",
     .offset = 8687742,
     .length = 235,
     .decoded = 350,
     .ornament = true},
}};
constexpr std::array<journal_text_page, 12> curse_pages{{
    {.page = 2,
     .offset = 1151458,
     .length = 5250,
     .decoded = 26667,
     .fonts = curse_fonts_1},
    {.page = 6,
     .offset = 2406150,
     .length = 6292,
     .decoded = 34228,
     .fonts = curse_fonts_2},
    {.page = 7,
     .offset = 2555607,
     .length = 4794,
     .decoded = 23868,
     .fonts = curse_fonts_3},
    {.page = 8,
     .offset = 3030300,
     .length = 7072,
     .decoded = 37736,
     .fonts = curse_fonts_3},
    {.page = 9,
     .offset = 3038559,
     .length = 5502,
     .decoded = 27810,
     .fonts = curse_fonts_3},
    {.page = 10,
     .offset = 3456286,
     .length = 6941,
     .decoded = 36821,
     .fonts = curse_fonts_3},
    {.page = 11,
     .offset = 3464404,
     .length = 5956,
     .decoded = 30687,
     .fonts = curse_fonts_3},
    {.page = 12,
     .offset = 3680648,
     .length = 4037,
     .decoded = 19698,
     .fonts = curse_fonts_3},
    {.page = 13,
     .offset = 6457170,
     .length = 4776,
     .decoded = 24139,
     .fonts = curse_fonts_3},
    {.page = 14,
     .offset = 6652059,
     .length = 4789,
     .decoded = 27982,
     .fonts = curse_fonts_3},
    {.page = 15,
     .offset = 6658025,
     .length = 4738,
     .decoded = 26706,
     .fonts = curse_fonts_3},
    {.page = 16,
     .offset = 6715160,
     .length = 3831,
     .decoded = 18026,
     .fonts = curse_fonts_3},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry001{{
    {.page = 2, .box = {.left = 28, .bottom = 22, .right = 205, .top = 479}},
    {.page = 2, .box = {.left = 211, .bottom = 74, .right = 400, .top = 479}},
}};
constexpr std::array<journal_fragment, 1> curse_entry001_art{{
    {.page = 2,
     .offset = 1158684,
     .length = 30068,
     .image = {.width = 567,
               .height = 124,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 567, .height = 124}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry002{{
    {.page = 6, .box = {.left = 416, .bottom = 129, .right = 595, .top = 372}},
}};
constexpr std::array<journal_text_fragment, 3> curse_entry003{{
    {.page = 6, .box = {.left = 416, .bottom = 44, .right = 595, .top = 130}},
    {.page = 6, .box = {.left = 599, .bottom = 27, .right = 790, .top = 543}},
    {.page = 7, .box = {.left = 28, .bottom = 71, .right = 205, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry004{{
    {.page = 7, .box = {.left = 211, .bottom = 503, .right = 400, .top = 538}},
}};
constexpr std::array<journal_fragment, 1> curse_entry004_art{{
    {.page = 7,
     .offset = 2562382,
     .length = 124244,
     .image = {.width = 561,
               .height = 1997,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 4, .width = 561, .height = 1989}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry005{{
    {.page = 7, .box = {.left = 416, .bottom = 359, .right = 595, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry006{{
    {.page = 7, .box = {.left = 416, .bottom = 254, .right = 595, .top = 360}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry007{{
    {.page = 7, .box = {.left = 416, .bottom = 32, .right = 595, .top = 255}},
    {.page = 7, .box = {.left = 599, .bottom = 492, .right = 790, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry008{{
    {.page = 7, .box = {.left = 599, .bottom = 413, .right = 790, .top = 493}},
}};
constexpr std::array<journal_fragment, 1> curse_entry008_art{{
    {.page = 7,
     .offset = 2688664,
     .length = 309706,
     .image = {.width = 701,
               .height = 371,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 5, .top = 0, .width = 691, .height = 371}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry009{{
    {.page = 7, .box = {.left = 599, .bottom = 209, .right = 790, .top = 414}},
}};
constexpr std::array<journal_fragment, 1> curse_entry009_art{{
    {.page = 7,
     .offset = 3000340,
     .length = 28795,
     .image = {.width = 323,
               .height = 299,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 323, .height = 294}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry010{{
    {.page = 7, .box = {.left = 599, .bottom = 39, .right = 790, .top = 210}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry011{{
    {.page = 8, .box = {.left = 28, .bottom = 246, .right = 205, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 3> curse_entry012{{
    {.page = 8, .box = {.left = 28, .bottom = 33, .right = 205, .top = 247}},
    {.page = 8, .box = {.left = 211, .bottom = 49, .right = 400, .top = 543}},
    {.page = 8, .box = {.left = 416, .bottom = 204, .right = 595, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry013{{
    {.page = 8, .box = {.left = 416, .bottom = 69, .right = 595, .top = 205}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry014{{
    {.page = 8, .box = {.left = 599, .bottom = 384, .right = 790, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry015{{
    {.page = 8, .box = {.left = 599, .bottom = 33, .right = 790, .top = 385}},
    {.page = 9, .box = {.left = 28, .bottom = 454, .right = 205, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry016{{
    {.page = 9, .box = {.left = 28, .bottom = 312, .right = 205, .top = 455}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry017{{
    {.page = 9, .box = {.left = 28, .bottom = 221, .right = 205, .top = 313}},
}};
constexpr std::array<journal_fragment, 1> curse_entry017_art{{
    {.page = 9,
     .offset = 3348146,
     .length = 106975,
     .image = {.width = 578,
               .height = 549,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 5, .width = 578, .height = 539}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry018{{
    {.page = 9, .box = {.left = 28, .bottom = 39, .right = 205, .top = 222}},
    {.page = 9, .box = {.left = 211, .bottom = 454, .right = 400, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry019{{
    {.page = 9, .box = {.left = 211, .bottom = 325, .right = 400, .top = 455}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry020{{
    {.page = 9, .box = {.left = 211, .bottom = 305, .right = 400, .top = 326}},
}};
constexpr std::array<journal_fragment, 1> curse_entry020_art{{
    {.page = 9,
     .offset = 3046099,
     .length = 300067,
     .image = {.width = 760,
               .height = 986,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 760, .height = 986}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry021{{
    {.page = 9, .box = {.left = 416, .bottom = 259, .right = 595, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry022{{
    {.page = 9, .box = {.left = 416, .bottom = 61, .right = 595, .top = 260}},
    {.page = 9, .box = {.left = 599, .bottom = 467, .right = 790, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry023{{
    {.page = 9, .box = {.left = 599, .bottom = 275, .right = 790, .top = 468}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry024{{
    {.page = 9, .box = {.left = 599, .bottom = 145, .right = 790, .top = 276}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry025{{
    {.page = 9, .box = {.left = 599, .bottom = 39, .right = 790, .top = 146}},
    {.page = 10, .box = {.left = 28, .bottom = 467, .right = 205, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry026{{
    {.page = 10, .box = {.left = 28, .bottom = 375, .right = 205, .top = 468}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry027{{
    {.page = 10, .box = {.left = 28, .bottom = 283, .right = 205, .top = 376}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry028{{
    {.page = 10, .box = {.left = 28, .bottom = 153, .right = 205, .top = 284}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry029{{
    {.page = 10, .box = {.left = 28, .bottom = 37, .right = 205, .top = 154}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry030{{
    {.page = 10, .box = {.left = 211, .bottom = 296, .right = 400, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry031{{
    {.page = 10, .box = {.left = 211, .bottom = 154, .right = 400, .top = 297}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry032{{
    {.page = 10, .box = {.left = 211, .bottom = 32, .right = 400, .top = 155}},
    {.page = 10, .box = {.left = 416, .bottom = 467, .right = 595, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry033{{
    {.page = 10, .box = {.left = 416, .bottom = 325, .right = 595, .top = 468}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry034{{
    {.page = 10, .box = {.left = 416, .bottom = 95, .right = 595, .top = 326}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry035{{
    {.page = 10, .box = {.left = 416, .bottom = 35, .right = 595, .top = 96}},
    {.page = 10, .box = {.left = 599, .bottom = 429, .right = 790, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry036{{
    {.page = 10, .box = {.left = 599, .bottom = 237, .right = 790, .top = 430}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry037{{
    {.page = 10, .box = {.left = 599, .bottom = 47, .right = 790, .top = 238}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry038{{
    {.page = 11, .box = {.left = 28, .bottom = 98, .right = 205, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry039{{
    {.page = 11, .box = {.left = 211, .bottom = 429, .right = 400, .top = 538}},
}};
constexpr std::array<journal_fragment, 1> curse_entry039_art{{
    {.page = 11,
     .offset = 3472340,
     .length = 207131,
     .image = {.width = 677,
               .height = 735,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 677, .height = 735}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry040{{
    {.page = 11, .box = {.left = 211, .bottom = 166, .right = 400, .top = 430}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry041{{
    {.page = 11, .box = {.left = 211, .bottom = 57, .right = 400, .top = 167}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry042{{
    {.page = 11, .box = {.left = 416, .bottom = 396, .right = 595, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry043{{
    {.page = 11, .box = {.left = 416, .bottom = 316, .right = 595, .top = 397}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry044{{
    {.page = 11, .box = {.left = 416, .bottom = 82, .right = 595, .top = 317}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry045{{
    {.page = 11, .box = {.left = 599, .bottom = 409, .right = 790, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry046{{
    {.page = 11, .box = {.left = 599, .bottom = 39, .right = 790, .top = 410}},
    {.page = 12, .box = {.left = 28, .bottom = 467, .right = 205, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry047{{
    {.page = 12, .box = {.left = 28, .bottom = 362, .right = 205, .top = 468}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry048{{
    {.page = 12, .box = {.left = 28, .bottom = 170, .right = 205, .top = 363}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry049{{
    {.page = 12, .box = {.left = 28, .bottom = 33, .right = 205, .top = 171}},
    {.page = 12, .box = {.left = 211, .bottom = 379, .right = 400, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry050{{
    {.page = 12, .box = {.left = 211, .bottom = 175, .right = 400, .top = 380}},
}};
constexpr std::array<journal_text_fragment, 3> curse_entry051{{
    {.page = 12, .box = {.left = 211, .bottom = 40, .right = 400, .top = 176}},
    {.page = 12, .box = {.left = 416, .bottom = 490, .right = 595, .top = 543}},
    {.page = 12, .box = {.left = 599, .bottom = 258, .right = 790, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry052{{
    {.page = 12, .box = {.left = 416, .bottom = 468, .right = 595, .top = 491}},
}};
constexpr std::array<journal_fragment, 1> curse_entry052_art{{
    {.page = 12,
     .offset = 3686727,
     .length = 2769266,
     .image = {.width = 1510,
               .height = 1687,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 1510, .height = 1683}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry053{{
    {.page = 13, .box = {.left = 28, .bottom = 121, .right = 205, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry054{{
    {.page = 13, .box = {.left = 28, .bottom = 27, .right = 205, .top = 122}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry055{{
    {.page = 13, .box = {.left = 211, .bottom = 396, .right = 400, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry056{{
    {.page = 13, .box = {.left = 211, .bottom = 154, .right = 400, .top = 397}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry057{{
    {.page = 13, .box = {.left = 211, .bottom = 32, .right = 400, .top = 155}},
    {.page = 13, .box = {.left = 416, .bottom = 454, .right = 595, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 2> curse_entry058{{
    {.page = 13, .box = {.left = 416, .bottom = 398, .right = 595, .top = 455}},
    {.page = 13, .box = {.left = 599, .bottom = 214, .right = 790, .top = 543}},
}};
constexpr std::array<journal_text_fragment, 1> curse_entry059{{
    {.page = 13, .box = {.left = 416, .bottom = 376, .right = 595, .top = 399}},
}};
constexpr std::array<journal_fragment, 1> curse_entry059_art{{
    {.page = 13,
     .offset = 6463928,
     .length = 186965,
     .image = {.width = 1398,
               .height = 1283,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 5, .width = 1398, .height = 1278}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale001{{
    {.page = 14, .box = {.left = 28, .bottom = 307, .right = 205, .top = 362}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale002{{
    {.page = 14, .box = {.left = 28, .bottom = 227, .right = 205, .top = 308}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale003{{
    {.page = 14, .box = {.left = 28, .bottom = 160, .right = 205, .top = 228}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale004{{
    {.page = 14, .box = {.left = 28, .bottom = 106, .right = 205, .top = 161}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale005{{
    {.page = 14, .box = {.left = 28, .bottom = 38, .right = 205, .top = 107}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale006{{
    {.page = 14, .box = {.left = 211, .bottom = 459, .right = 400, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale007{{
    {.page = 14, .box = {.left = 211, .bottom = 404, .right = 400, .top = 460}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale008{{
    {.page = 14, .box = {.left = 211, .bottom = 349, .right = 400, .top = 405}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale009{{
    {.page = 14, .box = {.left = 211, .bottom = 282, .right = 400, .top = 350}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale010{{
    {.page = 14, .box = {.left = 211, .bottom = 215, .right = 400, .top = 283}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale011{{
    {.page = 14, .box = {.left = 211, .bottom = 161, .right = 400, .top = 216}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale012{{
    {.page = 14, .box = {.left = 211, .bottom = 89, .right = 400, .top = 162}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale013{{
    {.page = 14, .box = {.left = 416, .bottom = 484, .right = 595, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale014{{
    {.page = 14, .box = {.left = 416, .bottom = 416, .right = 595, .top = 485}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale015{{
    {.page = 14, .box = {.left = 416, .bottom = 349, .right = 595, .top = 417}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale016{{
    {.page = 14, .box = {.left = 416, .bottom = 245, .right = 595, .top = 350}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale017{{
    {.page = 14, .box = {.left = 416, .bottom = 190, .right = 595, .top = 246}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale018{{
    {.page = 14, .box = {.left = 416, .bottom = 136, .right = 595, .top = 191}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale019{{
    {.page = 14, .box = {.left = 416, .bottom = 76, .right = 595, .top = 137}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale020{{
    {.page = 14, .box = {.left = 599, .bottom = 484, .right = 790, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale021{{
    {.page = 14, .box = {.left = 599, .bottom = 429, .right = 790, .top = 485}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale022{{
    {.page = 14, .box = {.left = 599, .bottom = 374, .right = 790, .top = 430}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale023{{
    {.page = 14, .box = {.left = 599, .bottom = 320, .right = 790, .top = 375}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale024{{
    {.page = 14, .box = {.left = 599, .bottom = 253, .right = 790, .top = 321}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale025{{
    {.page = 14, .box = {.left = 599, .bottom = 186, .right = 790, .top = 254}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale026{{
    {.page = 14, .box = {.left = 599, .bottom = 131, .right = 790, .top = 187}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale027{{
    {.page = 14, .box = {.left = 599, .bottom = 51, .right = 790, .top = 132}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale028{{
    {.page = 15, .box = {.left = 28, .bottom = 471, .right = 205, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale029{{
    {.page = 15, .box = {.left = 28, .bottom = 404, .right = 205, .top = 472}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale030{{
    {.page = 15, .box = {.left = 28, .bottom = 337, .right = 205, .top = 405}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale031{{
    {.page = 15, .box = {.left = 28, .bottom = 295, .right = 205, .top = 338}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale032{{
    {.page = 15, .box = {.left = 28, .bottom = 228, .right = 205, .top = 296}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale033{{
    {.page = 15, .box = {.left = 28, .bottom = 148, .right = 205, .top = 229}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale034{{
    {.page = 15, .box = {.left = 28, .bottom = 53, .right = 205, .top = 149}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale035{{
    {.page = 15, .box = {.left = 211, .bottom = 471, .right = 400, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale036{{
    {.page = 15, .box = {.left = 211, .bottom = 416, .right = 400, .top = 472}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale037{{
    {.page = 15, .box = {.left = 211, .bottom = 362, .right = 400, .top = 417}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale038{{
    {.page = 15, .box = {.left = 211, .bottom = 295, .right = 400, .top = 363}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale039{{
    {.page = 15, .box = {.left = 211, .bottom = 215, .right = 400, .top = 296}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale040{{
    {.page = 15, .box = {.left = 211, .bottom = 148, .right = 400, .top = 216}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale041{{
    {.page = 15, .box = {.left = 211, .bottom = 101, .right = 400, .top = 149}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale042{{
    {.page = 15, .box = {.left = 416, .bottom = 471, .right = 595, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale043{{
    {.page = 15, .box = {.left = 416, .bottom = 404, .right = 595, .top = 472}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale044{{
    {.page = 15, .box = {.left = 416, .bottom = 337, .right = 595, .top = 405}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale045{{
    {.page = 15, .box = {.left = 416, .bottom = 270, .right = 595, .top = 338}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale046{{
    {.page = 15, .box = {.left = 416, .bottom = 190, .right = 595, .top = 271}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale047{{
    {.page = 15, .box = {.left = 416, .bottom = 136, .right = 595, .top = 191}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale048{{
    {.page = 15, .box = {.left = 416, .bottom = 64, .right = 595, .top = 137}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale049{{
    {.page = 15, .box = {.left = 599, .bottom = 484, .right = 790, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 2> curse_tale050{{
    {.page = 15, .box = {.left = 599, .bottom = 436, .right = 790, .top = 485}},
    {.page = 15, .box = {.left = 634, .bottom = 404, .right = 790, .top = 437}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale051{{
    {.page = 15, .box = {.left = 634, .bottom = 324, .right = 790, .top = 405}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale052{{
    {.page = 15, .box = {.left = 634, .bottom = 257, .right = 790, .top = 325}},
}};
constexpr std::array<journal_text_fragment, 2> curse_tale053{{
    {.page = 15, .box = {.left = 634, .bottom = 223, .right = 790, .top = 258}},
    {.page = 15, .box = {.left = 599, .bottom = 190, .right = 790, .top = 224}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale054{{
    {.page = 15, .box = {.left = 599, .bottom = 62, .right = 790, .top = 191}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale055{{
    {.page = 16, .box = {.left = 28, .bottom = 459, .right = 205, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale056{{
    {.page = 16, .box = {.left = 28, .bottom = 391, .right = 205, .top = 460}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale057{{
    {.page = 16, .box = {.left = 28, .bottom = 324, .right = 205, .top = 392}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale058{{
    {.page = 16, .box = {.left = 28, .bottom = 147, .right = 205, .top = 325}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale059{{
    {.page = 16, .box = {.left = 211, .bottom = 459, .right = 400, .top = 538}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale060{{
    {.page = 16, .box = {.left = 211, .bottom = 404, .right = 400, .top = 460}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale061{{
    {.page = 16, .box = {.left = 211, .bottom = 337, .right = 400, .top = 405}},
}};
constexpr std::array<journal_text_fragment, 1> curse_tale062{{
    {.page = 16, .box = {.left = 211, .bottom = 290, .right = 400, .top = 338}},
}};
constexpr std::array<journal_entry_fact, 121> curse_entries{{
    {.kind = journal_kind::entry,
     .number = 1,
     .art = curse_entry001_art,
     .text = curse_entry001,
     .text_sha256 =
         "6518e2785645f484d13f952453bfa97349c139be3006bc44711a9994b7cd17ad"},
    {.kind = journal_kind::entry,
     .number = 2,
     .art = {},
     .text = curse_entry002,
     .text_sha256 =
         "8a2eb5425f6a3bd07b168f97c8a5f621ae8c757b0fc3dd8cd3b4c733e70e15bd"},
    {.kind = journal_kind::entry,
     .number = 3,
     .art = {},
     .text = curse_entry003,
     .text_sha256 =
         "981316b2b18d3d1f4655cf91b99c988213fda0cd947de78610d3368d3c2ee525"},
    {.kind = journal_kind::entry,
     .number = 4,
     .art = curse_entry004_art,
     .text = curse_entry004,
     .text_sha256 =
         "b5b9518ba83c96df1bbc840250835eddfae1cd28ae1145e35a99c0198fa6c1ed"},
    {.kind = journal_kind::entry,
     .number = 5,
     .art = {},
     .text = curse_entry005,
     .text_sha256 =
         "c6d437a1cc46c7101e076350ed445e9c3adf89d518db3c3b133c4e7d56c57a09"},
    {.kind = journal_kind::entry,
     .number = 6,
     .art = {},
     .text = curse_entry006,
     .text_sha256 =
         "844004120589e8e63933f477945c9abcb0907a18e5771eedf4898c66b3dda9cd"},
    {.kind = journal_kind::entry,
     .number = 7,
     .art = {},
     .text = curse_entry007,
     .text_sha256 =
         "21e9a2a3e09939f5d230186fb565d1b41b605bff2e5f8e6ceb85fb9f3c746f97"},
    {.kind = journal_kind::entry,
     .number = 8,
     .art = curse_entry008_art,
     .text = curse_entry008,
     .text_sha256 =
         "ff15bd329b129723793e081edbd6d00fa6b13426c0749e3b513120b93905dbef"},
    {.kind = journal_kind::entry,
     .number = 9,
     .art = curse_entry009_art,
     .text = curse_entry009,
     .text_sha256 =
         "b5362e17e6c72c573ce8fa228c732496947f7b0ad9b32b732a4802f85e34c7fe"},
    {.kind = journal_kind::entry,
     .number = 10,
     .art = {},
     .text = curse_entry010,
     .text_sha256 =
         "cbe2af78303f2496407e275b402c158a93d208b7795b502e41afad88c500a39b"},
    {.kind = journal_kind::entry,
     .number = 11,
     .art = {},
     .text = curse_entry011,
     .text_sha256 =
         "daf5d92a8422a9313d0c8cce5e7203cb01713deb8eeb4ecddd0d4d014539d8ca"},
    {.kind = journal_kind::entry,
     .number = 12,
     .art = {},
     .text = curse_entry012,
     .text_sha256 =
         "ee5c2037a2508cd26e29fe6d1bf8aca08e35f7cc3ed9278cf5f1fc8ff9446368"},
    {.kind = journal_kind::entry,
     .number = 13,
     .art = {},
     .text = curse_entry013,
     .text_sha256 =
         "3d8445e0e99736f229d6cc2d00f5333df801ae35eb15cb87a5fc3ccee7f0cc56"},
    {.kind = journal_kind::entry,
     .number = 14,
     .art = {},
     .text = curse_entry014,
     .text_sha256 =
         "86cfe790e72faa4efcf40af2081c0f2ae133594962c54e8b01c956cd4ea8ccb6"},
    {.kind = journal_kind::entry,
     .number = 15,
     .art = {},
     .text = curse_entry015,
     .text_sha256 =
         "5c707eccc8284b3bc08c279d47372a71359f7b8e28b611d85425081fb5c696fc"},
    {.kind = journal_kind::entry,
     .number = 16,
     .art = {},
     .text = curse_entry016,
     .text_sha256 =
         "ab6e3e94d876aef724614065b6fac0ba95a2bb4c478a8bfe45b3efed90cefafe"},
    {.kind = journal_kind::entry,
     .number = 17,
     .art = curse_entry017_art,
     .text = curse_entry017,
     .text_sha256 =
         "a8626ecbed1db6411876fa626ca462a5de9416c40ca3420199c06ba336383594"},
    {.kind = journal_kind::entry,
     .number = 18,
     .art = {},
     .text = curse_entry018,
     .text_sha256 =
         "91991a71ef1dba40376736cc7111d0ea52c2b6610887a47cf6ab015029565140"},
    {.kind = journal_kind::entry,
     .number = 19,
     .art = {},
     .text = curse_entry019,
     .text_sha256 =
         "387e0f8ff48fc8d0032427e3c8b9aff422cb2f2818ac5ce6267901fec6eadba2"},
    {.kind = journal_kind::entry,
     .number = 20,
     .art = curse_entry020_art,
     .text = curse_entry020,
     .text_sha256 =
         "c5bb493dbb1c7217f7703627d97562b20835c57987e2fa569ebed9cc0f13114c"},
    {.kind = journal_kind::entry,
     .number = 21,
     .art = {},
     .text = curse_entry021,
     .text_sha256 =
         "554c4741a91385235d87b7e78d84bf16975796ed4bcf639a498e41de950279b9"},
    {.kind = journal_kind::entry,
     .number = 22,
     .art = {},
     .text = curse_entry022,
     .text_sha256 =
         "760049ad0f6b0850d0b358547f3336e8ff1255455a3c6be5b787a52b659820ab"},
    {.kind = journal_kind::entry,
     .number = 23,
     .art = {},
     .text = curse_entry023,
     .text_sha256 =
         "c3d3267390050c270342e7bc286f819a3e561cd55e571d1b7ade44bfdf4d5e2d"},
    {.kind = journal_kind::entry,
     .number = 24,
     .art = {},
     .text = curse_entry024,
     .text_sha256 =
         "b91c4d07025e727022ecbd60a0e6f7a18b35612c7991936e482a621eee3b9c8a"},
    {.kind = journal_kind::entry,
     .number = 25,
     .art = {},
     .text = curse_entry025,
     .text_sha256 =
         "240fce3534964649f446c36c14e88f5beddb629a6ddcdbaeed7b4ce01027fa5c"},
    {.kind = journal_kind::entry,
     .number = 26,
     .art = {},
     .text = curse_entry026,
     .text_sha256 =
         "690b8a54841ed02dc18efce9053bdd6b747bdc0fc788c9414ce4e19dadde763b"},
    {.kind = journal_kind::entry,
     .number = 27,
     .art = {},
     .text = curse_entry027,
     .text_sha256 =
         "c71bb15fbb24028b8914b3d8a0815269ad9557cbd3f5c9e7b46319dc9ba45b6e"},
    {.kind = journal_kind::entry,
     .number = 28,
     .art = {},
     .text = curse_entry028,
     .text_sha256 =
         "d95b0614c197e954f7b6983ed63e9a871f12329bf20209c32fa321b34d1206e1"},
    {.kind = journal_kind::entry,
     .number = 29,
     .art = {},
     .text = curse_entry029,
     .text_sha256 =
         "531fdc0bd280ec250c049dcfd9bbca12a47e2bd5536ce787dd94969fcaaeb89f"},
    {.kind = journal_kind::entry,
     .number = 30,
     .art = {},
     .text = curse_entry030,
     .text_sha256 =
         "fd6c3e7d8f4588cba7d090687168481801d277421017dab552d37d85c6780546"},
    {.kind = journal_kind::entry,
     .number = 31,
     .art = {},
     .text = curse_entry031,
     .text_sha256 =
         "2657b6179628f0bb68bb6f735443c4a6ff8984caf44fd6da96da403eacd6ce79"},
    {.kind = journal_kind::entry,
     .number = 32,
     .art = {},
     .text = curse_entry032,
     .text_sha256 =
         "1c933d9be1e65b74810dfdd251796a9dec20d204f55f32e3a8fb7f0e5b7a4df5"},
    {.kind = journal_kind::entry,
     .number = 33,
     .art = {},
     .text = curse_entry033,
     .text_sha256 =
         "b4473bd05b1c9e65c7ad1f4851980d85d68b93ac05a07d0766ab486328aa8dce"},
    {.kind = journal_kind::entry,
     .number = 34,
     .art = {},
     .text = curse_entry034,
     .text_sha256 =
         "2c10af0c81641da43c111638976bd41e55241cc1cc67d98bed9d2a3a4aa13546"},
    {.kind = journal_kind::entry,
     .number = 35,
     .art = {},
     .text = curse_entry035,
     .text_sha256 =
         "e28b9a5a4d21625acae786dc4ba1e8ec8d3c8795d053e9f1bfd3f83dacb03422"},
    {.kind = journal_kind::entry,
     .number = 36,
     .art = {},
     .text = curse_entry036,
     .text_sha256 =
         "498731aafc8e9c3565a63a25e0df1724e4fc4de9a38d15e71b0dff05a3994b03"},
    {.kind = journal_kind::entry,
     .number = 37,
     .art = {},
     .text = curse_entry037,
     .text_sha256 =
         "7fbc3e23fa3a471ef0a8b990997bad27cfbb2b6e9bfc93a4ad68bb5b5cfb7093"},
    {.kind = journal_kind::entry,
     .number = 38,
     .art = {},
     .text = curse_entry038,
     .text_sha256 =
         "02f2d7041a401adebb5f1bdb7d553a10724d0eee688f3028f196263be98f7c16"},
    {.kind = journal_kind::entry,
     .number = 39,
     .art = curse_entry039_art,
     .text = curse_entry039,
     .text_sha256 =
         "4fcd2a5a08da5f11f21d78c626d11547d8bf42f9d7bd4e59c620e80ef4725927"},
    {.kind = journal_kind::entry,
     .number = 40,
     .art = {},
     .text = curse_entry040,
     .text_sha256 =
         "b33f38cead0e929e662c83c22a6ebf36c294c1f01eac58fb338dd96ecd847989"},
    {.kind = journal_kind::entry,
     .number = 41,
     .art = {},
     .text = curse_entry041,
     .text_sha256 =
         "7664c93433d105d357d4a80957ceb5b725d918a2f666c887db446644bfeb98a7"},
    {.kind = journal_kind::entry,
     .number = 42,
     .art = {},
     .text = curse_entry042,
     .text_sha256 =
         "467c68f8245f2373d56d90bf87f10328cadf6afcfbd2305077d1a486f9cf5a11"},
    {.kind = journal_kind::entry,
     .number = 43,
     .art = {},
     .text = curse_entry043,
     .text_sha256 =
         "e012324af90a6f949e4eb6c9ca9558ff59fb03b87d0667e821ea91583f10fcbc"},
    {.kind = journal_kind::entry,
     .number = 44,
     .art = {},
     .text = curse_entry044,
     .text_sha256 =
         "204b5bb2e6ccf77b62acc7dc95b0c4d0877023d9c44ba367da44350b7109666e"},
    {.kind = journal_kind::entry,
     .number = 45,
     .art = {},
     .text = curse_entry045,
     .text_sha256 =
         "5de2028a9a08d4713015573a40bd106fd227a5d5010922f3f290fdc658bf2f76"},
    {.kind = journal_kind::entry,
     .number = 46,
     .art = {},
     .text = curse_entry046,
     .text_sha256 =
         "f47d3bf8db8b9cfca88a36955f0b55e41302e89a964736c3db4bdf1393c4e706"},
    {.kind = journal_kind::entry,
     .number = 47,
     .art = {},
     .text = curse_entry047,
     .text_sha256 =
         "aa9bac9fb7f0b3bcf66c55d5779600055fd398cf2a412d50c687cdb3c343de6c"},
    {.kind = journal_kind::entry,
     .number = 48,
     .art = {},
     .text = curse_entry048,
     .text_sha256 =
         "f7a24c044a8ec1fd14bac98dde8fba6c030acb2d4ce5b4019d00244ac5687219"},
    {.kind = journal_kind::entry,
     .number = 49,
     .art = {},
     .text = curse_entry049,
     .text_sha256 =
         "c7322b7f4ab654ada24311065ee5af1794a14ad7bd59c65bb9fa9ee4f9664187"},
    {.kind = journal_kind::entry,
     .number = 50,
     .art = {},
     .text = curse_entry050,
     .text_sha256 =
         "429f0f32c5701de1f45c28346a86f6544a157ec89dfab8c2c83f2876c79b6ec4"},
    {.kind = journal_kind::entry,
     .number = 51,
     .art = {},
     .text = curse_entry051,
     .text_sha256 =
         "5aa912bd2f9777f4a26b345221d1ff6c04fe6e0c68adbe74752ecaf66e9881b2"},
    {.kind = journal_kind::entry,
     .number = 52,
     .art = curse_entry052_art,
     .text = curse_entry052,
     .text_sha256 =
         "1b3a48ba943644002955a8d9352f933806de97d795f52055370ddd381b4e337c"},
    {.kind = journal_kind::entry,
     .number = 53,
     .art = {},
     .text = curse_entry053,
     .text_sha256 =
         "3af00d3d9f98c5a65d0adc30566e1593fd49179950480534460081b2c368f938"},
    {.kind = journal_kind::entry,
     .number = 54,
     .art = {},
     .text = curse_entry054,
     .text_sha256 =
         "a20e982b19108c990952ec682231b043fecc74f2911e90f4d086e2379f8f1d7a"},
    {.kind = journal_kind::entry,
     .number = 55,
     .art = {},
     .text = curse_entry055,
     .text_sha256 =
         "188c90e30b38e989cd0268cd8895e45475c7f63222a80df202580739356c3e35"},
    {.kind = journal_kind::entry,
     .number = 56,
     .art = {},
     .text = curse_entry056,
     .text_sha256 =
         "76bdd6172a125e71612f7759c602f68bc20bca53770adc7a6ea476acbcf8765d"},
    {.kind = journal_kind::entry,
     .number = 57,
     .art = {},
     .text = curse_entry057,
     .text_sha256 =
         "c15db9dac230d72396123ca9e9093413bf021f103a0ee4bdb2190b811a481284"},
    {.kind = journal_kind::entry,
     .number = 58,
     .art = {},
     .text = curse_entry058,
     .text_sha256 =
         "fcb4e80215f5bf6861923ba4316b58ce20ef6c631c59079785900dbd73305cbf"},
    {.kind = journal_kind::entry,
     .number = 59,
     .art = curse_entry059_art,
     .text = curse_entry059,
     .text_sha256 =
         "38b2d0815916bffbe7e37300c464dc23c4286d2916e1172a6670575b072f593e"},
    {.kind = journal_kind::tale,
     .number = 1,
     .art = {},
     .text = curse_tale001,
     .text_sha256 =
         "6ec55f0e61296e869351ac5b7e10dfad0a320180e70d187414cbc27eb160fb8c"},
    {.kind = journal_kind::tale,
     .number = 2,
     .art = {},
     .text = curse_tale002,
     .text_sha256 =
         "72bb350175c557e30975c940d15167d36753dff7cf89e4ae551bc430d4730a4c"},
    {.kind = journal_kind::tale,
     .number = 3,
     .art = {},
     .text = curse_tale003,
     .text_sha256 =
         "861573ebe146b4f10f413f49b8f81c2fccb192d4430e6b34659183790bc743e8"},
    {.kind = journal_kind::tale,
     .number = 4,
     .art = {},
     .text = curse_tale004,
     .text_sha256 =
         "64edae04f973cdf2de38fe0e7c6a3b811e3dd9ab217a975694231a2be2382e5c"},
    {.kind = journal_kind::tale,
     .number = 5,
     .art = {},
     .text = curse_tale005,
     .text_sha256 =
         "3dee2dd5bc5a5c875b4787b655b085139149a65671e5318d07bf967bf4f93edd"},
    {.kind = journal_kind::tale,
     .number = 6,
     .art = {},
     .text = curse_tale006,
     .text_sha256 =
         "d5a74ea334fdb95fefe09c8dbf87ab4f6839d96d0c2a4236f7fd05eef147e877"},
    {.kind = journal_kind::tale,
     .number = 7,
     .art = {},
     .text = curse_tale007,
     .text_sha256 =
         "7ab12bb74e9f59d0eb1b873d637ef9c93d3db303b149f4179091939371ea253b"},
    {.kind = journal_kind::tale,
     .number = 8,
     .art = {},
     .text = curse_tale008,
     .text_sha256 =
         "65675778716c52207dd8ecd2aacff95feb4cccbca9528f1076edb1cd6348ae1e"},
    {.kind = journal_kind::tale,
     .number = 9,
     .art = {},
     .text = curse_tale009,
     .text_sha256 =
         "eb7e9c4fee74689bcc50af0b943c0e5fb3036753edc7bb0746e0b46b1987da94"},
    {.kind = journal_kind::tale,
     .number = 10,
     .art = {},
     .text = curse_tale010,
     .text_sha256 =
         "8f089a8579b9426a49ab5cf5890fe52116e0d66d0a4e95d707606bdba2d6b0ef"},
    {.kind = journal_kind::tale,
     .number = 11,
     .art = {},
     .text = curse_tale011,
     .text_sha256 =
         "c111fc14f8206cda09b9846c6afbff88fb8fb66011d1c44543a8f91948deed71"},
    {.kind = journal_kind::tale,
     .number = 12,
     .art = {},
     .text = curse_tale012,
     .text_sha256 =
         "4595fcfeede17b77548343e8c7d1b45c1c028c9cd67387b54063fba9d3afe7eb"},
    {.kind = journal_kind::tale,
     .number = 13,
     .art = {},
     .text = curse_tale013,
     .text_sha256 =
         "d71dc87ae2f39cb723f7f9a2e42940dbaceda7c31516278100ebb5e5b33b47cf"},
    {.kind = journal_kind::tale,
     .number = 14,
     .art = {},
     .text = curse_tale014,
     .text_sha256 =
         "78162f50ea9d5a680681cf878318872c28fb12e795790b54a1f81718b93a37dc"},
    {.kind = journal_kind::tale,
     .number = 15,
     .art = {},
     .text = curse_tale015,
     .text_sha256 =
         "5d69acf587dce9d9ed822189bb94cc4fbaba0d42e1fc0e367c5d3f39e9dcf73a"},
    {.kind = journal_kind::tale,
     .number = 16,
     .art = {},
     .text = curse_tale016,
     .text_sha256 =
         "44a4950cbca21ce65f1422da34b653f9c6e8efcbd1562e09e2c4a419be296c36"},
    {.kind = journal_kind::tale,
     .number = 17,
     .art = {},
     .text = curse_tale017,
     .text_sha256 =
         "8c180b66da70392dcf761727a334e4ff5c1cc859af23dc9f7618c4620c8986ed"},
    {.kind = journal_kind::tale,
     .number = 18,
     .art = {},
     .text = curse_tale018,
     .text_sha256 =
         "c6972a9492242c4f2f4e867ed26da72a9ea43366621849690b817b6c4bbee5f7"},
    {.kind = journal_kind::tale,
     .number = 19,
     .art = {},
     .text = curse_tale019,
     .text_sha256 =
         "8c4fc1c09a91e98eecf3191ed136afc32644b7677f0c8df64b274a1b4700aa35"},
    {.kind = journal_kind::tale,
     .number = 20,
     .art = {},
     .text = curse_tale020,
     .text_sha256 =
         "fa1f8d78901304f06f8ccb503e762bd2ba40e0d551c39d9f717ff31dd1a890d1"},
    {.kind = journal_kind::tale,
     .number = 21,
     .art = {},
     .text = curse_tale021,
     .text_sha256 =
         "c06fe8236ac88b21f132731ce85ba1c63bcc0ac2badc81be1305c8b2c6d6916d"},
    {.kind = journal_kind::tale,
     .number = 22,
     .art = {},
     .text = curse_tale022,
     .text_sha256 =
         "405958daff072736cfe9202240046b359ecceb22e6bbd34d5e495d0b7bb6c91c"},
    {.kind = journal_kind::tale,
     .number = 23,
     .art = {},
     .text = curse_tale023,
     .text_sha256 =
         "35da6d925780fc1093d2c97f3786830ddd5f1b185b23169ea0fb117618ff6cef"},
    {.kind = journal_kind::tale,
     .number = 24,
     .art = {},
     .text = curse_tale024,
     .text_sha256 =
         "cdf9b223af117966c887b1984418312b2089922d0b21ffda4bb42b70b9462f02"},
    {.kind = journal_kind::tale,
     .number = 25,
     .art = {},
     .text = curse_tale025,
     .text_sha256 =
         "654ae14512a342c9821499664fbc4f6cc1ee06ebedec0afd1539fa64378117dd"},
    {.kind = journal_kind::tale,
     .number = 26,
     .art = {},
     .text = curse_tale026,
     .text_sha256 =
         "958bec196d5a0fa43e7aad8e5adc5b25fa58dce1b9f257f8faca9d26d075b355"},
    {.kind = journal_kind::tale,
     .number = 27,
     .art = {},
     .text = curse_tale027,
     .text_sha256 =
         "f37c514303de97faea1da53f79a0651f1ca8897d1b172398b0b18ef524114a07"},
    {.kind = journal_kind::tale,
     .number = 28,
     .art = {},
     .text = curse_tale028,
     .text_sha256 =
         "bd8bef7efa2eb9fa300c261ba0133bf202afdc6ca78027cc92fa3d1271399280"},
    {.kind = journal_kind::tale,
     .number = 29,
     .art = {},
     .text = curse_tale029,
     .text_sha256 =
         "8e7797a6695d0b864b86c349d1ab07ba2f9e233a72bf09855bed834c965e3c15"},
    {.kind = journal_kind::tale,
     .number = 30,
     .art = {},
     .text = curse_tale030,
     .text_sha256 =
         "1d74a9b25972a2b95e5d86f56de3acf29364fd4e160cc4adcf07331bf225061b"},
    {.kind = journal_kind::tale,
     .number = 31,
     .art = {},
     .text = curse_tale031,
     .text_sha256 =
         "f8d197d94935c951b1759559d1fad1d4d31355b8d61386706b24eb846e1f3711"},
    {.kind = journal_kind::tale,
     .number = 32,
     .art = {},
     .text = curse_tale032,
     .text_sha256 =
         "0e876f82caa69ced907a8ceb55643392b0cecacbffc8e35fb620b9bf0b4123c3"},
    {.kind = journal_kind::tale,
     .number = 33,
     .art = {},
     .text = curse_tale033,
     .text_sha256 =
         "1e44512e8e691c62ec51f814d53293083c1514bc526a1c021ae98c1c48495007"},
    {.kind = journal_kind::tale,
     .number = 34,
     .art = {},
     .text = curse_tale034,
     .text_sha256 =
         "761199e9b56da68f487bf882fabf3b10a8c31291094a6a37e723bcce61787329"},
    {.kind = journal_kind::tale,
     .number = 35,
     .art = {},
     .text = curse_tale035,
     .text_sha256 =
         "9af29126234043a3d7a675189a75f091623d604aa085f0e5589619c90b6755a6"},
    {.kind = journal_kind::tale,
     .number = 36,
     .art = {},
     .text = curse_tale036,
     .text_sha256 =
         "51fde325e77a2699b93e6d9c4913fe59459c0b40afaaf7c51bc811daf0bd0f80"},
    {.kind = journal_kind::tale,
     .number = 37,
     .art = {},
     .text = curse_tale037,
     .text_sha256 =
         "67957bf1a3c75b9e0198aae16944e033ff8013c39504bc77b9507091ba8e8e28"},
    {.kind = journal_kind::tale,
     .number = 38,
     .art = {},
     .text = curse_tale038,
     .text_sha256 =
         "0dc3bb21229e21dbbfdf48562f8d3c943df79d607d3ffb52524eb282dd5101fc"},
    {.kind = journal_kind::tale,
     .number = 39,
     .art = {},
     .text = curse_tale039,
     .text_sha256 =
         "67b1a31b946549b2e68b55c8c64b6ee71124c80db8022eccbbb51ae33933321c"},
    {.kind = journal_kind::tale,
     .number = 40,
     .art = {},
     .text = curse_tale040,
     .text_sha256 =
         "decb4865eca3126b78e93ce88a7066d94935ee5146b524f77bb6ad329d742299"},
    {.kind = journal_kind::tale,
     .number = 41,
     .art = {},
     .text = curse_tale041,
     .text_sha256 =
         "4193257b14a80c37c7c5dfea6c46bd435b253d5f3a4f118175d28ae53c88a4ca"},
    {.kind = journal_kind::tale,
     .number = 42,
     .art = {},
     .text = curse_tale042,
     .text_sha256 =
         "cea821eba346ec6602df59f48154b17fb1bbc6fc53a3b7bd21ce240af67b1eb1"},
    {.kind = journal_kind::tale,
     .number = 43,
     .art = {},
     .text = curse_tale043,
     .text_sha256 =
         "5998a6bfcfb1ecdcb5150740ce770e6e9df5ad1309065d9e94d04549ca1c3c34"},
    {.kind = journal_kind::tale,
     .number = 44,
     .art = {},
     .text = curse_tale044,
     .text_sha256 =
         "69737908c507196f4d1d2bf420b5d1e837e925cc7f969be9e3ff4779b3c3c5c4"},
    {.kind = journal_kind::tale,
     .number = 45,
     .art = {},
     .text = curse_tale045,
     .text_sha256 =
         "8d11c83963e972ee3ca8ce6c1f1405b65bd213fe2918193683255ec614fe6984"},
    {.kind = journal_kind::tale,
     .number = 46,
     .art = {},
     .text = curse_tale046,
     .text_sha256 =
         "f589a3278143681e4cf03874e6297682b00aa323221ebbf885de522c2bb79ab1"},
    {.kind = journal_kind::tale,
     .number = 47,
     .art = {},
     .text = curse_tale047,
     .text_sha256 =
         "c681fc13240fa484333da27d3048b2abd4b7c99d833bd12fbebb9eeb52d080fd"},
    {.kind = journal_kind::tale,
     .number = 48,
     .art = {},
     .text = curse_tale048,
     .text_sha256 =
         "347678458f040484e44ebe5a57a14b1b93432f0b4ffed438b655db9f4b305d24"},
    {.kind = journal_kind::tale,
     .number = 49,
     .art = {},
     .text = curse_tale049,
     .text_sha256 =
         "66772788659d9287a21c2ec7759a7269328ca7ad28e87aec286cc1b769db7138"},
    {.kind = journal_kind::tale,
     .number = 50,
     .art = {},
     .text = curse_tale050,
     .text_sha256 =
         "442fd77d42a80f81bc76627f08f2f1a28da168c316987e20251c2939b28ca3d6"},
    {.kind = journal_kind::tale,
     .number = 51,
     .art = {},
     .text = curse_tale051,
     .text_sha256 =
         "0f00039b7d8f43abbba3ea7ab099b2d0a8bfcb5402390e5ced0ac8512737eaff"},
    {.kind = journal_kind::tale,
     .number = 52,
     .art = {},
     .text = curse_tale052,
     .text_sha256 =
         "dd6fe5f729bccb8615c9346651f79b51a2a2e1c05b54d2de43e4088dead8f353"},
    {.kind = journal_kind::tale,
     .number = 53,
     .art = {},
     .text = curse_tale053,
     .text_sha256 =
         "31cf674254a3e1ab772e7767b8b87a865979ce1d91ec56e4cc8407997ca45cf7"},
    {.kind = journal_kind::tale,
     .number = 54,
     .art = {},
     .text = curse_tale054,
     .text_sha256 =
         "c9d6beb2818db214aaa1d7685deed35a527434e73db3c9215bd1040addc52c2e"},
    {.kind = journal_kind::tale,
     .number = 55,
     .art = {},
     .text = curse_tale055,
     .text_sha256 =
         "a7eeafcb0809f037acd69035600358276dccdcecb477d5fec4128dfd9375971b"},
    {.kind = journal_kind::tale,
     .number = 56,
     .art = {},
     .text = curse_tale056,
     .text_sha256 =
         "89306f01d845eb962310b25f95a2b11c2b82d5897785a1345171999f3fffc550"},
    {.kind = journal_kind::tale,
     .number = 57,
     .art = {},
     .text = curse_tale057,
     .text_sha256 =
         "267b126c65e9f07de60ae07d75d787692292dd3b817824edf39dc4a6abc8adef"},
    {.kind = journal_kind::tale,
     .number = 58,
     .art = {},
     .text = curse_tale058,
     .text_sha256 =
         "25d1749a613e4e336d0cfa81ee57e91c4d5dc9e38b56b17bada03bb5fd010a1b"},
    {.kind = journal_kind::tale,
     .number = 59,
     .art = {},
     .text = curse_tale059,
     .text_sha256 =
         "59bf05adce3a80195ce974e977b9f868830ee2eb8a7699eb11f3117b653a159f"},
    {.kind = journal_kind::tale,
     .number = 60,
     .art = {},
     .text = curse_tale060,
     .text_sha256 =
         "700e425ced1be47d24bb5ba87d4fa2e79f9ebfca997fc94d33c3edf20d5d52c4"},
    {.kind = journal_kind::tale,
     .number = 61,
     .art = {},
     .text = curse_tale061,
     .text_sha256 =
         "5673a7a48cb0729b88025da90ceb14a84b5090aaa101be1fefba0806c102eef8"},
    {.kind = journal_kind::tale,
     .number = 62,
     .art = {},
     .text = curse_tale062,
     .text_sha256 =
         "c3f204e7fe8b528b2f8e5651ba76bd599f883db55f356b9be047d8e939e90843"},
}};
// --- curse edition end

// --- curse gog edition begin
/// The Adventurer's Journal of **Curse of the Azure Bonds** as the GOG
/// release ships it (#585): the printed booklet scanned, seventeen pages,
/// every one `/DCTDecode`, RGB, eight bits a component. Fifteen are
/// two-page spreads of 1650 by 1275 samples; the first and the last are
/// single pages with no numbered item on them. It is the journal the
/// Steam release typesets as text, item for item: fifty-nine entries and
/// sixty-two tales, and nine pictures on the same nine entries.
///
/// **Measured, never transcribed**: offsets, lengths, an image's shape
/// and rectangles of it. No pixel and no word of the document is here.
///
/// **A heading is a piece of its own.** Every item but entry 1 opens with
/// a printed checkbox, which is an ornament and not a word of the item
/// (the Steam edition drops it as a font, `journal_text_font::ornament`).
/// A rectangle cannot leave it out of a column, because the body under it
/// starts at the same margin, so each item's first piece is its heading's
/// line alone, from the middle of the gap right of the checkbox to the
/// end of the heading's ink, and the body under it is the next piece and
/// opens a paragraph. A hundred and twenty-one items are two hundred and
/// fifty-five pieces: a heading each and a hundred and thirty-four pieces
/// of body. Six entries are a heading and a picture and have no body.
///
/// How the rectangles were found:
///
/// - **Four column bands to a spread**, cut at samples 438 and 1258, in
///   the gutter between a printed page's two columns on every spread,
///   with the spine between 822 and 868. A band runs from under the chain
///   printed across the head of a page to above its folio.
/// - **Headings by their ink.** They are printed in blue and the body in
///   black, so a heading is a line band whose ink is blue, wherever it
///   is. An item runs from its heading to the next in reading order. The
///   count that came out, fifty-nine and sixty-two, is the chain, and
///   every heading an engine read back out of its rectangle came back
///   with the number the chain gives it.
/// - **A piece hugs its own ink**, with four samples around it and never
///   past the middle of the gap to its neighbour. The scans are askew by
///   as much as a degree, so a band measured at the head of a page clips
///   type at its foot, and a rectangle the width of the band would take
///   in what is printed beside a narrower item.
/// - **Matter outside the grid ends a run or is stepped around**: the
///   introduction's title above entry 1 and the page facing it, the two
///   sections' titles and introductions, the folios, the rule drawn on
///   from the headings of entries 52 and 59, and a drawing with its two
///   rules and its caption between the columns of scan 15, which belongs
///   to no tale. Tales 45 to 47 are set narrower on its left, and the
///   last three lines of tale 51 and tales 52 and 53 on its right; tale
///   51's body is cut where its margin moves, because the rule over the
///   drawing is level with its second line.
/// - **Two maps span both columns of a printed page**, each under its
///   own entry's heading. Entry 51 is carried on at the top of both
///   columns above entry 52's heading; above entry 59's, the top of the
///   first column is the end of entry 57 and the top of the second is
///   entry 58 whole.
///
/// **The boundaries** (#361). Besides the body's first piece, nineteen
/// pieces carry a body on, in the next column, on the next scan or under
/// the entry's own picture. A paragraph opens with an indent, measured
/// against the piece's own left margin, which is a line fitted through
/// the left ends of its lines because of the skew: sixteen first lines
/// start within four samples of it, and three start 28 to 30 right of it,
/// in entries 1, 3 and 12. Nothing lands between.
///
/// **The pictures** are the Steam edition's nine, each the bounding box
/// of its ink in a band under its entry's heading (under the caption, for
/// entry 4). A map's labels and its key are inside the rectangle. Entry
/// 1's is a row of five symbols set in its second column, with the prose
/// cut around it. No text rectangle overlaps a picture.

/// A scan of the GOG edition: the byte offset of its stream's first data
/// byte, and its `/Length`. Indexed by page, from page 2.
struct curse_gog_scan {
  std::uint64_t at{};
  std::uint32_t bytes{};
};
constexpr std::array<curse_gog_scan, 15> curse_gog_scans{{
    {.at = 508, .bytes = 463214},      // page 2
    {.at = 464247, .bytes = 508812},   // page 3
    {.at = 973588, .bytes = 468951},   // page 4
    {.at = 1443068, .bytes = 472517},  // page 5
    {.at = 1916114, .bytes = 404815},  // page 6
    {.at = 2321458, .bytes = 355019},  // page 7
    {.at = 2677006, .bytes = 455442},  // page 8
    {.at = 3132977, .bytes = 410344},  // page 9
    {.at = 3543850, .bytes = 434285},  // page 10
    {.at = 3978664, .bytes = 406695},  // page 11
    {.at = 4385888, .bytes = 402163},  // page 12
    {.at = 4788580, .bytes = 360873},  // page 13
    {.at = 5149982, .bytes = 347721},  // page 14
    {.at = 5498232, .bytes = 353667},  // page 15
    {.at = 5852428, .bytes = 334953},  // page 16
}};

/// Every one of those scans is one shape: a two-page spread, carried to
/// the engine rather than decoded (#212).
constexpr journal_image curse_gog_spread{
    .width = 1650,
    .height = 1275,
    .bits_per_component = 8,
    .components = 3,
    .predictor = 1,
    .filter = journal_filter::dct,
    .inverted = false,
};

/// One rectangle of the spread on `page`. A page with no scan in the
/// table above does not compile.
constexpr journal_fragment curse_gog_piece(std::uint16_t page,
                                           journal_region region,
                                           bool begins_paragraph = false) {
  const curse_gog_scan& scan = curse_gog_scans.at(page - 2U);
  return {.page = page,
          .offset = scan.at,
          .length = scan.bytes,
          .image = curse_gog_spread,
          .region = region,
          .begins_paragraph = begins_paragraph};
}

constexpr std::array<journal_fragment, 4> curse_gog_entry001{{
    curse_gog_piece(2, {.left = 64, .top = 245, .width = 196, .height = 42}),
    curse_gog_piece(2, {.left = 65, .top = 287, .width = 352, .height = 905},
                    true),
    curse_gog_piece(2, {.left = 447, .top = 257, .width = 351, .height = 495}),
    curse_gog_piece(2, {.left = 450, .top = 835, .width = 346, .height = 330},
                    true),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry001_art{{
    curse_gog_piece(2, {.left = 488, .top = 767, .width = 260, .height = 45}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry002{{
    curse_gog_piece(6, {.left = 920, .top = 457, .width = 195, .height = 43}),
    curse_gog_piece(6, {.left = 892, .top = 500, .width = 352, .height = 405},
                    true),
}};
constexpr std::array<journal_fragment, 4> curse_gog_entry003{{
    curse_gog_piece(6, {.left = 918, .top = 930, .width = 195, .height = 43}),
    curse_gog_piece(6, {.left = 892, .top = 973, .width = 343, .height = 220},
                    true),
    curse_gog_piece(6,
                    {.left = 1271, .top = 122, .width = 352, .height = 1012}),
    curse_gog_piece(7, {.left = 67, .top = 109, .width = 353, .height = 877},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry004{{
    curse_gog_piece(7, {.left = 477, .top = 108, .width = 196, .height = 42}),
    curse_gog_piece(7, {.left = 479, .top = 152, .width = 175, .height = 28},
                    true),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry004_art{{
    curse_gog_piece(7, {.left = 540, .top = 194, .width = 244, .height = 992}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry005{{
    curse_gog_piece(7, {.left = 927, .top = 116, .width = 199, .height = 43}),
    curse_gog_piece(7, {.left = 899, .top = 159, .width = 352, .height = 305},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry006{{
    curse_gog_piece(7, {.left = 924, .top = 481, .width = 198, .height = 42}),
    curse_gog_piece(7, {.left = 893, .top = 523, .width = 351, .height = 165},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry007{{
    curse_gog_piece(7, {.left = 921, .top = 709, .width = 199, .height = 43}),
    curse_gog_piece(7, {.left = 890, .top = 752, .width = 348, .height = 413},
                    true),
    curse_gog_piece(7, {.left = 1281, .top = 122, .width = 326, .height = 87}),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry008{{
    curse_gog_piece(7, {.left = 1306, .top = 228, .width = 197, .height = 44}),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry008_art{{
    curse_gog_piece(7, {.left = 1281, .top = 305, .width = 317, .height = 155}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry009{{
    curse_gog_piece(7, {.left = 1303, .top = 513, .width = 197, .height = 43}),
    curse_gog_piece(7, {.left = 1301, .top = 698, .width = 305, .height = 89},
                    true),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry009_art{{
    curse_gog_piece(7, {.left = 1305, .top = 558, .width = 132, .height = 134}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry010{{
    curse_gog_piece(7, {.left = 1299, .top = 805, .width = 210, .height = 42}),
    curse_gog_piece(7, {.left = 1268, .top = 847, .width = 353, .height = 277},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry011{{
    curse_gog_piece(8, {.left = 95, .top = 106, .width = 209, .height = 43}),
    curse_gog_piece(8, {.left = 66, .top = 149, .width = 353, .height = 569},
                    true),
}};
constexpr std::array<journal_fragment, 4> curse_gog_entry012{{
    curse_gog_piece(8, {.left = 94, .top = 744, .width = 211, .height = 43}),
    curse_gog_piece(8, {.left = 68, .top = 787, .width = 340, .height = 303},
                    true),
    curse_gog_piece(8, {.left = 449, .top = 112, .width = 354, .height = 1040},
                    true),
    curse_gog_piece(8, {.left = 895, .top = 114, .width = 352, .height = 768}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry013{{
    curse_gog_piece(8, {.left = 920, .top = 900, .width = 211, .height = 43}),
    curse_gog_piece(8, {.left = 892, .top = 943, .width = 349, .height = 246},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry014{{
    curse_gog_piece(8, {.left = 1304, .top = 115, .width = 210, .height = 43}),
    curse_gog_piece(8, {.left = 1278, .top = 158, .width = 343, .height = 249},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry015{{
    curse_gog_piece(8, {.left = 1303, .top = 425, .width = 213, .height = 43}),
    curse_gog_piece(8, {.left = 1270, .top = 468, .width = 356, .height = 631},
                    true),
    curse_gog_piece(9, {.left = 70, .top = 114, .width = 344, .height = 221}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry016{{
    curse_gog_piece(9, {.left = 97, .top = 353, .width = 212, .height = 43}),
    curse_gog_piece(9, {.left = 72, .top = 396, .width = 349, .height = 250},
                    true),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry017{{
    curse_gog_piece(9, {.left = 98, .top = 664, .width = 212, .height = 43}),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry017_art{{
    curse_gog_piece(9, {.left = 76, .top = 725, .width = 250, .height = 233}),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry018{{
    curse_gog_piece(9, {.left = 98, .top = 988, .width = 212, .height = 43}),
    curse_gog_piece(9, {.left = 73, .top = 1031, .width = 349, .height = 140},
                    true),
    curse_gog_piece(9, {.left = 450, .top = 114, .width = 346, .height = 194}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry019{{
    curse_gog_piece(9, {.left = 478, .top = 327, .width = 212, .height = 43}),
    curse_gog_piece(9, {.left = 453, .top = 370, .width = 332, .height = 221},
                    true),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry020{{
    curse_gog_piece(9, {.left = 479, .top = 609, .width = 210, .height = 43}),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry020_art{{
    curse_gog_piece(9, {.left = 457, .top = 683, .width = 338, .height = 467}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry021{{
    curse_gog_piece(9, {.left = 920, .top = 112, .width = 210, .height = 43}),
    curse_gog_piece(9, {.left = 894, .top = 156, .width = 352, .height = 520},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry022{{
    curse_gog_piece(9, {.left = 922, .top = 694, .width = 211, .height = 43}),
    curse_gog_piece(9, {.left = 896, .top = 737, .width = 350, .height = 412},
                    true),
    curse_gog_piece(9, {.left = 1272, .top = 115, .width = 348, .height = 85}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry023{{
    curse_gog_piece(9, {.left = 1300, .top = 218, .width = 210, .height = 43}),
    curse_gog_piece(9, {.left = 1276, .top = 261, .width = 350, .height = 358},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry024{{
    curse_gog_piece(9, {.left = 1301, .top = 637, .width = 210, .height = 44}),
    curse_gog_piece(9, {.left = 1276, .top = 681, .width = 350, .height = 222},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry025{{
    curse_gog_piece(9, {.left = 1301, .top = 921, .width = 213, .height = 43}),
    curse_gog_piece(9, {.left = 1274, .top = 964, .width = 353, .height = 140},
                    true),
    curse_gog_piece(10, {.left = 72, .top = 107, .width = 342, .height = 113}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry026{{
    curse_gog_piece(10, {.left = 100, .top = 239, .width = 213, .height = 43}),
    curse_gog_piece(10, {.left = 74, .top = 282, .width = 344, .height = 133},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry027{{
    curse_gog_piece(10, {.left = 100, .top = 441, .width = 213, .height = 42}),
    curse_gog_piece(10, {.left = 74, .top = 483, .width = 342, .height = 133},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry028{{
    curse_gog_piece(10, {.left = 99, .top = 643, .width = 212, .height = 42}),
    curse_gog_piece(10, {.left = 71, .top = 685, .width = 344, .height = 192},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry029{{
    curse_gog_piece(10, {.left = 98, .top = 899, .width = 213, .height = 43}),
    curse_gog_piece(10, {.left = 70, .top = 942, .width = 349, .height = 140},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry030{{
    curse_gog_piece(10, {.left = 482, .top = 111, .width = 210, .height = 43}),
    curse_gog_piece(10, {.left = 455, .top = 154, .width = 352, .height = 439},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry031{{
    curse_gog_piece(10, {.left = 480, .top = 612, .width = 210, .height = 43}),
    curse_gog_piece(10, {.left = 453, .top = 655, .width = 345, .height = 220},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry032{{
    curse_gog_piece(10, {.left = 479, .top = 895, .width = 211, .height = 43}),
    curse_gog_piece(10, {.left = 449, .top = 938, .width = 350, .height = 194},
                    true),
    curse_gog_piece(10, {.left = 894, .top = 115, .width = 347, .height = 139}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry033{{
    curse_gog_piece(10, {.left = 920, .top = 274, .width = 210, .height = 42}),
    curse_gog_piece(10, {.left = 892, .top = 316, .width = 351, .height = 248},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry034{{
    curse_gog_piece(10, {.left = 921, .top = 583, .width = 210, .height = 43}),
    curse_gog_piece(10, {.left = 896, .top = 626, .width = 350, .height = 412},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry035{{
    curse_gog_piece(10, {.left = 922, .top = 1056, .width = 214, .height = 43}),
    curse_gog_piece(10, {.left = 897, .top = 1099, .width = 335, .height = 81},
                    true),
    curse_gog_piece(10,
                    {.left = 1273, .top = 113, .width = 348, .height = 194}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry036{{
    curse_gog_piece(10, {.left = 1300, .top = 326, .width = 212, .height = 43}),
    curse_gog_piece(10, {.left = 1274, .top = 369, .width = 348, .height = 331},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry037{{
    curse_gog_piece(10, {.left = 1301, .top = 718, .width = 212, .height = 43}),
    curse_gog_piece(10, {.left = 1276, .top = 761, .width = 346, .height = 273},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry038{{
    curse_gog_piece(11, {.left = 100, .top = 114, .width = 212, .height = 43}),
    curse_gog_piece(11, {.left = 71, .top = 157, .width = 353, .height = 734},
                    true),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry039{{
    curse_gog_piece(11, {.left = 481, .top = 117, .width = 212, .height = 43}),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry039_art{{
    curse_gog_piece(11, {.left = 463, .top = 189, .width = 306, .height = 327}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry040{{
    curse_gog_piece(11, {.left = 480, .top = 553, .width = 210, .height = 43}),
    curse_gog_piece(11, {.left = 454, .top = 596, .width = 348, .height = 302},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry041{{
    curse_gog_piece(11, {.left = 479, .top = 917, .width = 210, .height = 43}),
    curse_gog_piece(11, {.left = 453, .top = 960, .width = 340, .height = 188},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry042{{
    curse_gog_piece(11, {.left = 917, .top = 114, .width = 211, .height = 43}),
    curse_gog_piece(11, {.left = 892, .top = 157, .width = 347, .height = 221},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry043{{
    curse_gog_piece(11, {.left = 919, .top = 396, .width = 210, .height = 43}),
    curse_gog_piece(11, {.left = 894, .top = 439, .width = 342, .height = 113},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry044{{
    curse_gog_piece(11, {.left = 920, .top = 570, .width = 210, .height = 43}),
    curse_gog_piece(11, {.left = 892, .top = 613, .width = 345, .height = 467},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry045{{
    curse_gog_piece(11, {.left = 1296, .top = 113, .width = 212, .height = 43}),
    curse_gog_piece(11, {.left = 1271, .top = 156, .width = 344, .height = 194},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry046{{
    curse_gog_piece(11, {.left = 1298, .top = 369, .width = 212, .height = 42}),
    curse_gog_piece(11, {.left = 1274, .top = 411, .width = 349, .height = 712},
                    true),
    curse_gog_piece(12, {.left = 78, .top = 112, .width = 264, .height = 140}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry047{{
    curse_gog_piece(12, {.left = 101, .top = 271, .width = 212, .height = 43}),
    curse_gog_piece(12, {.left = 74, .top = 314, .width = 338, .height = 168},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry048{{
    curse_gog_piece(12, {.left = 99, .top = 499, .width = 212, .height = 44}),
    curse_gog_piece(12, {.left = 72, .top = 543, .width = 344, .height = 332},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry049{{
    curse_gog_piece(12, {.left = 97, .top = 892, .width = 211, .height = 44}),
    curse_gog_piece(12, {.left = 70, .top = 936, .width = 346, .height = 194},
                    true),
    curse_gog_piece(12, {.left = 453, .top = 115, .width = 351, .height = 332}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry050{{
    curse_gog_piece(12, {.left = 480, .top = 465, .width = 210, .height = 43}),
    curse_gog_piece(12, {.left = 452, .top = 508, .width = 345, .height = 385},
                    true),
}};
constexpr std::array<journal_fragment, 4> curse_gog_entry051{{
    curse_gog_piece(12, {.left = 478, .top = 939, .width = 208, .height = 43}),
    curse_gog_piece(12, {.left = 451, .top = 982, .width = 343, .height = 196},
                    true),
    curse_gog_piece(12, {.left = 895, .top = 116, .width = 338, .height = 113}),
    curse_gog_piece(12,
                    {.left = 1273, .top = 116, .width = 348, .height = 110}),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry052{{
    curse_gog_piece(12, {.left = 922, .top = 280, .width = 211, .height = 43}),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry052_art{{
    curse_gog_piece(12, {.left = 888, .top = 344, .width = 729, .height = 820}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry053{{
    curse_gog_piece(13, {.left = 101, .top = 111, .width = 210, .height = 42}),
    curse_gog_piece(13, {.left = 73, .top = 153, .width = 346, .height = 848},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry054{{
    curse_gog_piece(13, {.left = 98, .top = 1022, .width = 210, .height = 42}),
    curse_gog_piece(13, {.left = 72, .top = 1064, .width = 332, .height = 138},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry055{{
    curse_gog_piece(13, {.left = 483, .top = 114, .width = 212, .height = 41}),
    curse_gog_piece(13, {.left = 458, .top = 155, .width = 340, .height = 247},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry056{{
    curse_gog_piece(13, {.left = 483, .top = 424, .width = 211, .height = 41}),
    curse_gog_piece(13, {.left = 456, .top = 465, .width = 348, .height = 466},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_entry057{{
    curse_gog_piece(13, {.left = 481, .top = 951, .width = 212, .height = 43}),
    curse_gog_piece(13, {.left = 456, .top = 994, .width = 340, .height = 166},
                    true),
    curse_gog_piece(13, {.left = 886, .top = 122, .width = 347, .height = 218}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_entry058{{
    curse_gog_piece(13, {.left = 1289, .top = 121, .width = 211, .height = 41}),
    curse_gog_piece(13, {.left = 1266, .top = 162, .width = 347, .height = 302},
                    true),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry059{{
    curse_gog_piece(13, {.left = 916, .top = 475, .width = 210, .height = 42}),
}};
constexpr std::array<journal_fragment, 1> curse_gog_entry059_art{{
    curse_gog_piece(13, {.left = 909, .top = 561, .width = 679, .height = 619}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale001{{
    curse_gog_piece(14, {.left = 107, .top = 463, .width = 166, .height = 34}),
    curse_gog_piece(14, {.left = 82, .top = 502, .width = 319, .height = 59},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale002{{
    curse_gog_piece(14, {.left = 105, .top = 582, .width = 168, .height = 35}),
    curse_gog_piece(14, {.left = 78, .top = 622, .width = 346, .height = 89},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale003{{
    curse_gog_piece(14, {.left = 102, .top = 729, .width = 167, .height = 35}),
    curse_gog_piece(14, {.left = 74, .top = 769, .width = 337, .height = 87},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale004{{
    curse_gog_piece(14, {.left = 99, .top = 877, .width = 167, .height = 35}),
    curse_gog_piece(14, {.left = 69, .top = 917, .width = 340, .height = 57},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale005{{
    curse_gog_piece(14, {.left = 97, .top = 997, .width = 171, .height = 34}),
    curse_gog_piece(14, {.left = 70, .top = 1038, .width = 337, .height = 53},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale006{{
    curse_gog_piece(14, {.left = 495, .top = 107, .width = 170, .height = 34}),
    curse_gog_piece(14, {.left = 468, .top = 146, .width = 334, .height = 105},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale007{{
    curse_gog_piece(14, {.left = 492, .top = 279, .width = 170, .height = 35}),
    curse_gog_piece(14, {.left = 466, .top = 319, .width = 333, .height = 61},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale008{{
    curse_gog_piece(14, {.left = 490, .top = 400, .width = 168, .height = 34}),
    curse_gog_piece(14, {.left = 463, .top = 438, .width = 327, .height = 63},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale009{{
    curse_gog_piece(14, {.left = 487, .top = 518, .width = 169, .height = 35}),
    curse_gog_piece(14, {.left = 460, .top = 560, .width = 325, .height = 86},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale010{{
    curse_gog_piece(14, {.left = 484, .top = 665, .width = 181, .height = 35}),
    curse_gog_piece(14, {.left = 457, .top = 704, .width = 334, .height = 80},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale011{{
    curse_gog_piece(14, {.left = 481, .top = 812, .width = 181, .height = 34}),
    curse_gog_piece(14, {.left = 454, .top = 853, .width = 329, .height = 60},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale012{{
    curse_gog_piece(14, {.left = 479, .top = 931, .width = 183, .height = 35}),
    curse_gog_piece(14, {.left = 449, .top = 971, .width = 346, .height = 89},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale013{{
    curse_gog_piece(14, {.left = 476, .top = 1078, .width = 182, .height = 34}),
    curse_gog_piece(14, {.left = 451, .top = 1118, .width = 301, .height = 53},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale014{{
    curse_gog_piece(14, {.left = 916, .top = 113, .width = 182, .height = 35}),
    curse_gog_piece(14, {.left = 892, .top = 155, .width = 345, .height = 86},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale015{{
    curse_gog_piece(14, {.left = 918, .top = 260, .width = 184, .height = 34}),
    curse_gog_piece(14, {.left = 890, .top = 302, .width = 331, .height = 86},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale016{{
    curse_gog_piece(14, {.left = 919, .top = 405, .width = 184, .height = 35}),
    curse_gog_piece(14, {.left = 892, .top = 447, .width = 350, .height = 141},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale017{{
    curse_gog_piece(14, {.left = 921, .top = 606, .width = 184, .height = 34}),
    curse_gog_piece(14, {.left = 896, .top = 649, .width = 333, .height = 58},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale018{{
    curse_gog_piece(14, {.left = 921, .top = 725, .width = 184, .height = 34}),
    curse_gog_piece(14, {.left = 896, .top = 768, .width = 309, .height = 59},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale019{{
    curse_gog_piece(14, {.left = 922, .top = 845, .width = 183, .height = 34}),
    curse_gog_piece(14, {.left = 897, .top = 887, .width = 332, .height = 85},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale020{{
    curse_gog_piece(14, {.left = 1295, .top = 112, .width = 181, .height = 34}),
    curse_gog_piece(14, {.left = 1270, .top = 153, .width = 342, .height = 59},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale021{{
    curse_gog_piece(14, {.left = 1296, .top = 230, .width = 180, .height = 34}),
    curse_gog_piece(14, {.left = 1272, .top = 273, .width = 308, .height = 54},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale022{{
    curse_gog_piece(14, {.left = 1297, .top = 349, .width = 182, .height = 36}),
    curse_gog_piece(14, {.left = 1274, .top = 392, .width = 326, .height = 59},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale023{{
    curse_gog_piece(14, {.left = 1298, .top = 469, .width = 182, .height = 35}),
    curse_gog_piece(14, {.left = 1274, .top = 512, .width = 306, .height = 56},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale024{{
    curse_gog_piece(14, {.left = 1299, .top = 589, .width = 181, .height = 34}),
    curse_gog_piece(14, {.left = 1273, .top = 632, .width = 342, .height = 79},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale025{{
    curse_gog_piece(14, {.left = 1300, .top = 735, .width = 183, .height = 34}),
    curse_gog_piece(14, {.left = 1274, .top = 779, .width = 340, .height = 85},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale026{{
    curse_gog_piece(14, {.left = 1300, .top = 883, .width = 184, .height = 33}),
    curse_gog_piece(14, {.left = 1277, .top = 925, .width = 313, .height = 58},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale027{{
    curse_gog_piece(14,
                    {.left = 1301, .top = 1001, .width = 185, .height = 34}),
    curse_gog_piece(14, {.left = 1276, .top = 1044, .width = 335, .height = 56},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale028{{
    curse_gog_piece(15, {.left = 108, .top = 103, .width = 183, .height = 34}),
    curse_gog_piece(15, {.left = 80, .top = 145, .width = 324, .height = 84},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale029{{
    curse_gog_piece(15, {.left = 106, .top = 249, .width = 183, .height = 34}),
    curse_gog_piece(15, {.left = 80, .top = 291, .width = 339, .height = 87},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale030{{
    curse_gog_piece(15, {.left = 104, .top = 396, .width = 182, .height = 34}),
    curse_gog_piece(15, {.left = 78, .top = 437, .width = 346, .height = 81},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale031{{
    curse_gog_piece(15, {.left = 103, .top = 543, .width = 180, .height = 34}),
    curse_gog_piece(15, {.left = 103, .top = 584, .width = 193, .height = 32},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale032{{
    curse_gog_piece(15, {.left = 102, .top = 635, .width = 182, .height = 34}),
    curse_gog_piece(15, {.left = 76, .top = 677, .width = 327, .height = 85},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale033{{
    curse_gog_piece(15, {.left = 100, .top = 782, .width = 182, .height = 34}),
    curse_gog_piece(15, {.left = 73, .top = 824, .width = 344, .height = 115},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale034{{
    curse_gog_piece(15, {.left = 98, .top = 956, .width = 182, .height = 36}),
    curse_gog_piece(15, {.left = 73, .top = 1000, .width = 332, .height = 79},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale035{{
    curse_gog_piece(15, {.left = 488, .top = 110, .width = 185, .height = 34}),
    curse_gog_piece(15, {.left = 460, .top = 151, .width = 301, .height = 86},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale036{{
    curse_gog_piece(15, {.left = 487, .top = 255, .width = 184, .height = 35}),
    curse_gog_piece(15, {.left = 461, .top = 297, .width = 329, .height = 59},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale037{{
    curse_gog_piece(15, {.left = 486, .top = 375, .width = 184, .height = 35}),
    curse_gog_piece(15, {.left = 461, .top = 418, .width = 345, .height = 57},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale038{{
    curse_gog_piece(15, {.left = 484, .top = 494, .width = 183, .height = 35}),
    curse_gog_piece(15, {.left = 457, .top = 536, .width = 339, .height = 61},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale039{{
    curse_gog_piece(15, {.left = 483, .top = 614, .width = 183, .height = 34}),
    curse_gog_piece(15, {.left = 456, .top = 656, .width = 338, .height = 88},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale040{{
    curse_gog_piece(15, {.left = 481, .top = 760, .width = 181, .height = 34}),
    curse_gog_piece(15, {.left = 455, .top = 802, .width = 348, .height = 86},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale041{{
    curse_gog_piece(15, {.left = 480, .top = 906, .width = 180, .height = 35}),
    curse_gog_piece(15, {.left = 454, .top = 949, .width = 345, .height = 52},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale042{{
    curse_gog_piece(15, {.left = 478, .top = 1026, .width = 182, .height = 35}),
    curse_gog_piece(15, {.left = 452, .top = 1068, .width = 341, .height = 80},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale043{{
    curse_gog_piece(15, {.left = 910, .top = 125, .width = 181, .height = 34}),
    curse_gog_piece(15, {.left = 884, .top = 165, .width = 325, .height = 59},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale044{{
    curse_gog_piece(15, {.left = 911, .top = 245, .width = 181, .height = 34}),
    curse_gog_piece(15, {.left = 887, .top = 284, .width = 328, .height = 60},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale045{{
    curse_gog_piece(15, {.left = 912, .top = 363, .width = 185, .height = 34}),
    curse_gog_piece(15, {.left = 887, .top = 403, .width = 248, .height = 59},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale046{{
    curse_gog_piece(15, {.left = 915, .top = 482, .width = 183, .height = 34}),
    curse_gog_piece(15, {.left = 891, .top = 523, .width = 247, .height = 113},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale047{{
    curse_gog_piece(15, {.left = 916, .top = 655, .width = 184, .height = 34}),
    curse_gog_piece(15, {.left = 892, .top = 699, .width = 248, .height = 83},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale048{{
    curse_gog_piece(15, {.left = 917, .top = 802, .width = 183, .height = 34}),
    curse_gog_piece(15, {.left = 892, .top = 842, .width = 346, .height = 107},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale049{{
    curse_gog_piece(15, {.left = 918, .top = 975, .width = 183, .height = 34}),
    curse_gog_piece(15, {.left = 894, .top = 1016, .width = 340, .height = 59},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale050{{
    curse_gog_piece(15, {.left = 1290, .top = 120, .width = 181, .height = 35}),
    curse_gog_piece(15, {.left = 1265, .top = 160, .width = 339, .height = 86},
                    true),
}};
constexpr std::array<journal_fragment, 3> curse_gog_tale051{{
    curse_gog_piece(15, {.left = 1292, .top = 266, .width = 180, .height = 35}),
    curse_gog_piece(15, {.left = 1291, .top = 307, .width = 283, .height = 29},
                    true),
    curse_gog_piece(15, {.left = 1348, .top = 336, .width = 252, .height = 85}),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale052{{
    curse_gog_piece(15, {.left = 1374, .top = 439, .width = 182, .height = 35}),
    curse_gog_piece(15, {.left = 1351, .top = 480, .width = 248, .height = 87},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale053{{
    curse_gog_piece(15, {.left = 1376, .top = 587, .width = 181, .height = 34}),
    curse_gog_piece(15, {.left = 1352, .top = 627, .width = 258, .height = 114},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale054{{
    curse_gog_piece(15, {.left = 1296, .top = 761, .width = 181, .height = 35}),
    curse_gog_piece(15, {.left = 1271, .top = 802, .width = 325, .height = 140},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale055{{
    curse_gog_piece(15, {.left = 1298, .top = 962, .width = 184, .height = 34}),
    curse_gog_piece(
        15, {.left = 1274, .top = 1004, .width = 345, .height = 110}, true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale056{{
    curse_gog_piece(16, {.left = 112, .top = 111, .width = 184, .height = 34}),
    curse_gog_piece(16, {.left = 85, .top = 152, .width = 344, .height = 85},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale057{{
    curse_gog_piece(16, {.left = 111, .top = 257, .width = 184, .height = 34}),
    curse_gog_piece(16, {.left = 85, .top = 298, .width = 336, .height = 86},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale058{{
    curse_gog_piece(16, {.left = 110, .top = 404, .width = 183, .height = 34}),
    curse_gog_piece(16, {.left = 84, .top = 445, .width = 346, .height = 60},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale059{{
    curse_gog_piece(16, {.left = 109, .top = 524, .width = 183, .height = 34}),
    curse_gog_piece(16, {.left = 82, .top = 567, .width = 346, .height = 111},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale060{{
    curse_gog_piece(16, {.left = 493, .top = 115, .width = 181, .height = 34}),
    curse_gog_piece(16, {.left = 466, .top = 156, .width = 338, .height = 58},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale061{{
    curse_gog_piece(16, {.left = 492, .top = 234, .width = 181, .height = 34}),
    curse_gog_piece(16, {.left = 466, .top = 275, .width = 334, .height = 88},
                    true),
}};
constexpr std::array<journal_fragment, 2> curse_gog_tale062{{
    curse_gog_piece(16, {.left = 491, .top = 381, .width = 182, .height = 34}),
    curse_gog_piece(16, {.left = 466, .top = 422, .width = 345, .height = 60},
                    true),
}};
constexpr std::array<journal_entry_fact, 121> curse_gog_entries{{
    {.kind = journal_kind::entry,
     .number = 1,
     .fragments = curse_gog_entry001,
     .art = curse_gog_entry001_art},
    {.kind = journal_kind::entry, .number = 2, .fragments = curse_gog_entry002},
    {.kind = journal_kind::entry, .number = 3, .fragments = curse_gog_entry003},
    {.kind = journal_kind::entry,
     .number = 4,
     .fragments = curse_gog_entry004,
     .art = curse_gog_entry004_art},
    {.kind = journal_kind::entry, .number = 5, .fragments = curse_gog_entry005},
    {.kind = journal_kind::entry, .number = 6, .fragments = curse_gog_entry006},
    {.kind = journal_kind::entry, .number = 7, .fragments = curse_gog_entry007},
    {.kind = journal_kind::entry,
     .number = 8,
     .fragments = curse_gog_entry008,
     .art = curse_gog_entry008_art},
    {.kind = journal_kind::entry,
     .number = 9,
     .fragments = curse_gog_entry009,
     .art = curse_gog_entry009_art},
    {.kind = journal_kind::entry,
     .number = 10,
     .fragments = curse_gog_entry010},
    {.kind = journal_kind::entry,
     .number = 11,
     .fragments = curse_gog_entry011},
    {.kind = journal_kind::entry,
     .number = 12,
     .fragments = curse_gog_entry012},
    {.kind = journal_kind::entry,
     .number = 13,
     .fragments = curse_gog_entry013},
    {.kind = journal_kind::entry,
     .number = 14,
     .fragments = curse_gog_entry014},
    {.kind = journal_kind::entry,
     .number = 15,
     .fragments = curse_gog_entry015},
    {.kind = journal_kind::entry,
     .number = 16,
     .fragments = curse_gog_entry016},
    {.kind = journal_kind::entry,
     .number = 17,
     .fragments = curse_gog_entry017,
     .art = curse_gog_entry017_art},
    {.kind = journal_kind::entry,
     .number = 18,
     .fragments = curse_gog_entry018},
    {.kind = journal_kind::entry,
     .number = 19,
     .fragments = curse_gog_entry019},
    {.kind = journal_kind::entry,
     .number = 20,
     .fragments = curse_gog_entry020,
     .art = curse_gog_entry020_art},
    {.kind = journal_kind::entry,
     .number = 21,
     .fragments = curse_gog_entry021},
    {.kind = journal_kind::entry,
     .number = 22,
     .fragments = curse_gog_entry022},
    {.kind = journal_kind::entry,
     .number = 23,
     .fragments = curse_gog_entry023},
    {.kind = journal_kind::entry,
     .number = 24,
     .fragments = curse_gog_entry024},
    {.kind = journal_kind::entry,
     .number = 25,
     .fragments = curse_gog_entry025},
    {.kind = journal_kind::entry,
     .number = 26,
     .fragments = curse_gog_entry026},
    {.kind = journal_kind::entry,
     .number = 27,
     .fragments = curse_gog_entry027},
    {.kind = journal_kind::entry,
     .number = 28,
     .fragments = curse_gog_entry028},
    {.kind = journal_kind::entry,
     .number = 29,
     .fragments = curse_gog_entry029},
    {.kind = journal_kind::entry,
     .number = 30,
     .fragments = curse_gog_entry030},
    {.kind = journal_kind::entry,
     .number = 31,
     .fragments = curse_gog_entry031},
    {.kind = journal_kind::entry,
     .number = 32,
     .fragments = curse_gog_entry032},
    {.kind = journal_kind::entry,
     .number = 33,
     .fragments = curse_gog_entry033},
    {.kind = journal_kind::entry,
     .number = 34,
     .fragments = curse_gog_entry034},
    {.kind = journal_kind::entry,
     .number = 35,
     .fragments = curse_gog_entry035},
    {.kind = journal_kind::entry,
     .number = 36,
     .fragments = curse_gog_entry036},
    {.kind = journal_kind::entry,
     .number = 37,
     .fragments = curse_gog_entry037},
    {.kind = journal_kind::entry,
     .number = 38,
     .fragments = curse_gog_entry038},
    {.kind = journal_kind::entry,
     .number = 39,
     .fragments = curse_gog_entry039,
     .art = curse_gog_entry039_art},
    {.kind = journal_kind::entry,
     .number = 40,
     .fragments = curse_gog_entry040},
    {.kind = journal_kind::entry,
     .number = 41,
     .fragments = curse_gog_entry041},
    {.kind = journal_kind::entry,
     .number = 42,
     .fragments = curse_gog_entry042},
    {.kind = journal_kind::entry,
     .number = 43,
     .fragments = curse_gog_entry043},
    {.kind = journal_kind::entry,
     .number = 44,
     .fragments = curse_gog_entry044},
    {.kind = journal_kind::entry,
     .number = 45,
     .fragments = curse_gog_entry045},
    {.kind = journal_kind::entry,
     .number = 46,
     .fragments = curse_gog_entry046},
    {.kind = journal_kind::entry,
     .number = 47,
     .fragments = curse_gog_entry047},
    {.kind = journal_kind::entry,
     .number = 48,
     .fragments = curse_gog_entry048},
    {.kind = journal_kind::entry,
     .number = 49,
     .fragments = curse_gog_entry049},
    {.kind = journal_kind::entry,
     .number = 50,
     .fragments = curse_gog_entry050},
    {.kind = journal_kind::entry,
     .number = 51,
     .fragments = curse_gog_entry051},
    {.kind = journal_kind::entry,
     .number = 52,
     .fragments = curse_gog_entry052,
     .art = curse_gog_entry052_art},
    {.kind = journal_kind::entry,
     .number = 53,
     .fragments = curse_gog_entry053},
    {.kind = journal_kind::entry,
     .number = 54,
     .fragments = curse_gog_entry054},
    {.kind = journal_kind::entry,
     .number = 55,
     .fragments = curse_gog_entry055},
    {.kind = journal_kind::entry,
     .number = 56,
     .fragments = curse_gog_entry056},
    {.kind = journal_kind::entry,
     .number = 57,
     .fragments = curse_gog_entry057},
    {.kind = journal_kind::entry,
     .number = 58,
     .fragments = curse_gog_entry058},
    {.kind = journal_kind::entry,
     .number = 59,
     .fragments = curse_gog_entry059,
     .art = curse_gog_entry059_art},
    {.kind = journal_kind::tale, .number = 1, .fragments = curse_gog_tale001},
    {.kind = journal_kind::tale, .number = 2, .fragments = curse_gog_tale002},
    {.kind = journal_kind::tale, .number = 3, .fragments = curse_gog_tale003},
    {.kind = journal_kind::tale, .number = 4, .fragments = curse_gog_tale004},
    {.kind = journal_kind::tale, .number = 5, .fragments = curse_gog_tale005},
    {.kind = journal_kind::tale, .number = 6, .fragments = curse_gog_tale006},
    {.kind = journal_kind::tale, .number = 7, .fragments = curse_gog_tale007},
    {.kind = journal_kind::tale, .number = 8, .fragments = curse_gog_tale008},
    {.kind = journal_kind::tale, .number = 9, .fragments = curse_gog_tale009},
    {.kind = journal_kind::tale, .number = 10, .fragments = curse_gog_tale010},
    {.kind = journal_kind::tale, .number = 11, .fragments = curse_gog_tale011},
    {.kind = journal_kind::tale, .number = 12, .fragments = curse_gog_tale012},
    {.kind = journal_kind::tale, .number = 13, .fragments = curse_gog_tale013},
    {.kind = journal_kind::tale, .number = 14, .fragments = curse_gog_tale014},
    {.kind = journal_kind::tale, .number = 15, .fragments = curse_gog_tale015},
    {.kind = journal_kind::tale, .number = 16, .fragments = curse_gog_tale016},
    {.kind = journal_kind::tale, .number = 17, .fragments = curse_gog_tale017},
    {.kind = journal_kind::tale, .number = 18, .fragments = curse_gog_tale018},
    {.kind = journal_kind::tale, .number = 19, .fragments = curse_gog_tale019},
    {.kind = journal_kind::tale, .number = 20, .fragments = curse_gog_tale020},
    {.kind = journal_kind::tale, .number = 21, .fragments = curse_gog_tale021},
    {.kind = journal_kind::tale, .number = 22, .fragments = curse_gog_tale022},
    {.kind = journal_kind::tale, .number = 23, .fragments = curse_gog_tale023},
    {.kind = journal_kind::tale, .number = 24, .fragments = curse_gog_tale024},
    {.kind = journal_kind::tale, .number = 25, .fragments = curse_gog_tale025},
    {.kind = journal_kind::tale, .number = 26, .fragments = curse_gog_tale026},
    {.kind = journal_kind::tale, .number = 27, .fragments = curse_gog_tale027},
    {.kind = journal_kind::tale, .number = 28, .fragments = curse_gog_tale028},
    {.kind = journal_kind::tale, .number = 29, .fragments = curse_gog_tale029},
    {.kind = journal_kind::tale, .number = 30, .fragments = curse_gog_tale030},
    {.kind = journal_kind::tale, .number = 31, .fragments = curse_gog_tale031},
    {.kind = journal_kind::tale, .number = 32, .fragments = curse_gog_tale032},
    {.kind = journal_kind::tale, .number = 33, .fragments = curse_gog_tale033},
    {.kind = journal_kind::tale, .number = 34, .fragments = curse_gog_tale034},
    {.kind = journal_kind::tale, .number = 35, .fragments = curse_gog_tale035},
    {.kind = journal_kind::tale, .number = 36, .fragments = curse_gog_tale036},
    {.kind = journal_kind::tale, .number = 37, .fragments = curse_gog_tale037},
    {.kind = journal_kind::tale, .number = 38, .fragments = curse_gog_tale038},
    {.kind = journal_kind::tale, .number = 39, .fragments = curse_gog_tale039},
    {.kind = journal_kind::tale, .number = 40, .fragments = curse_gog_tale040},
    {.kind = journal_kind::tale, .number = 41, .fragments = curse_gog_tale041},
    {.kind = journal_kind::tale, .number = 42, .fragments = curse_gog_tale042},
    {.kind = journal_kind::tale, .number = 43, .fragments = curse_gog_tale043},
    {.kind = journal_kind::tale, .number = 44, .fragments = curse_gog_tale044},
    {.kind = journal_kind::tale, .number = 45, .fragments = curse_gog_tale045},
    {.kind = journal_kind::tale, .number = 46, .fragments = curse_gog_tale046},
    {.kind = journal_kind::tale, .number = 47, .fragments = curse_gog_tale047},
    {.kind = journal_kind::tale, .number = 48, .fragments = curse_gog_tale048},
    {.kind = journal_kind::tale, .number = 49, .fragments = curse_gog_tale049},
    {.kind = journal_kind::tale, .number = 50, .fragments = curse_gog_tale050},
    {.kind = journal_kind::tale, .number = 51, .fragments = curse_gog_tale051},
    {.kind = journal_kind::tale, .number = 52, .fragments = curse_gog_tale052},
    {.kind = journal_kind::tale, .number = 53, .fragments = curse_gog_tale053},
    {.kind = journal_kind::tale, .number = 54, .fragments = curse_gog_tale054},
    {.kind = journal_kind::tale, .number = 55, .fragments = curse_gog_tale055},
    {.kind = journal_kind::tale, .number = 56, .fragments = curse_gog_tale056},
    {.kind = journal_kind::tale, .number = 57, .fragments = curse_gog_tale057},
    {.kind = journal_kind::tale, .number = 58, .fragments = curse_gog_tale058},
    {.kind = journal_kind::tale, .number = 59, .fragments = curse_gog_tale059},
    {.kind = journal_kind::tale, .number = 60, .fragments = curse_gog_tale060},
    {.kind = journal_kind::tale, .number = 61, .fragments = curse_gog_tale061},
    {.kind = journal_kind::tale, .number = 62, .fragments = curse_gog_tale062},
}};
// --- curse gog edition end

// --- secret edition begin
/// The Adventurer's Journal of **Secret of the Silver Blades** as the Steam
/// release ships it (#609): thirty-three pages, typeset as text with its
/// pictures placed as images, so it is read by §3a's route and no engine.
/// The booklet is the game's rules as well; its one numbered section,
/// seventy-two journal entries, is on nine of the pages, 16 to 24, two
/// printed pages to a sheet and two columns to a printed page.
///
/// **Measured, never transcribed**: offsets, lengths, decoded sizes, boxes
/// in points, and a SHA-256 per item of the text this build reads out of
/// those boxes. No word of the document is here.
///
/// **One face under two fonts.** The body is set in a simple font and in
/// a composite one of the same face, line by line, so every page names
/// both and the composite one is `two_byte`. The dingbat before each
/// heading is an ornament, as in Curse of the Azure Bonds' edition.
///
/// **Its paragraphs are set apart, not indented** (`paragraph_gap`).
/// Inside a piece two baselines are 11 or 11.5 points apart within a
/// paragraph and 13.83 to 17.17 where one opens (a heading, the title
/// under it in capitals of two sizes, each paragraph of the body), and
/// nothing lands between.
///
/// How the boxes were found. Every line of the nine pages was placed by
/// its origin and cut into the four column bands, whose margins are 28.35,
/// 211.18, 416.69 and 599.53 points. An item runs from its heading,
/// `Journal Entry N` after the dingbat, to the next. A piece with no
/// heading at its head carries an item on, and which item is read off the
/// page: fourteen of them, each at the head of the next column but three,
/// which are under a map (entries 33, 37 and 50). Four frames are set at
/// margins of their own, 27.64, 210.83, 519.69 and 640.63 points, and a
/// box's left edge is its own frame's. A box's top and bottom are the
/// midpoints to the nearest line outside the piece. Matter outside the
/// grid is the section's title above entry 1 and the folios.
///
/// **Four of the fourteen boundaries are paragraph breaks**
/// (`journal_text_fragment::begins_paragraph`), and which is ink: a line
/// is broken where the next word does not fit, so a piece carries a
/// paragraph on unless the word it opens with would have fitted on the
/// line before it. The column's measure is 165.83 points. At four
/// boundaries the word fits with 16 to 103 points to spare, in entries
/// 44, 50, 53 and 55, and at the other ten it is 5 to 35 points too wide.
///
/// What came out: seventy-two entries in eighty-six pieces, thirteen of
/// them in more than one; the numbers ascend without a gap and every item
/// begins with its own heading.
///
/// **The pictures** are nineteen, on nineteen entries, each an image of
/// its own and each rectangle the part of the image the page's clip
/// shows: twelve maps, under their entry's heading with their keys and
/// labels in the image, and seven drawings set in their entry's column
/// with its prose beside them.
constexpr std::array<journal_text_font, 4> secret_fonts_1{{
    {.resource = "C2_0",
     .offset = 16329771,
     .length = 566,
     .decoded = 1411,
     .two_byte = true},
    {.resource = "TT0",
     .offset = 16698938,
     .length = 235,
     .decoded = 348,
     .ornament = true},
    {.resource = "TT1", .offset = 16264354, .length = 508, .decoded = 1069},
    {.resource = "TT2", .offset = 16264933, .length = 544, .decoded = 1177},
}};
constexpr std::array<journal_text_font, 4> secret_fonts_2{{
    {.resource = "C2_0",
     .offset = 16329771,
     .length = 566,
     .decoded = 1411,
     .two_byte = true},
    {.resource = "TT0", .offset = 16264933, .length = 544, .decoded = 1177},
    {.resource = "TT1",
     .offset = 16698938,
     .length = 235,
     .decoded = 348,
     .ornament = true},
    {.resource = "TT2", .offset = 16264354, .length = 508, .decoded = 1069},
}};
constexpr std::array<journal_text_page, 9> secret_pages{{
    {.page = 16,
     .offset = 9220805,
     .length = 4268,
     .decoded = 19430,
     .fonts = secret_fonts_1},
    {.page = 17,
     .offset = 10459329,
     .length = 8845,
     .decoded = 42359,
     .fonts = secret_fonts_1},
    {.page = 18,
     .offset = 10599889,
     .length = 7951,
     .decoded = 37309,
     .fonts = secret_fonts_2},
    {.page = 19,
     .offset = 10806868,
     .length = 5824,
     .decoded = 26737,
     .fonts = secret_fonts_1},
    {.page = 20,
     .offset = 11583861,
     .length = 4688,
     .decoded = 21134,
     .fonts = secret_fonts_1},
    {.page = 21,
     .offset = 12722690,
     .length = 5427,
     .decoded = 23443,
     .fonts = secret_fonts_2},
    {.page = 22,
     .offset = 14381508,
     .length = 6550,
     .decoded = 29559,
     .fonts = secret_fonts_1},
    {.page = 23,
     .offset = 14813466,
     .length = 7345,
     .decoded = 33249,
     .fonts = secret_fonts_1},
    {.page = 24,
     .offset = 15275811,
     .length = 3886,
     .decoded = 16088,
     .fonts = secret_fonts_1},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry001{{
    {.page = 16, .box = {.left = 28, .bottom = 280, .right = 205, .top = 566}},
}};
constexpr std::array<journal_fragment, 1> secret_entry001_art{{
    {.page = 16,
     .offset = 9227115,
     .length = 1111570,
     .image = {.width = 1266,
               .height = 2109,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 1266, .height = 2109}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry002{{
    {.page = 16, .box = {.left = 416, .bottom = 376, .right = 595, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry003{{
    {.page = 16, .box = {.left = 416, .bottom = 219, .right = 595, .top = 375}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry004{{
    {.page = 16, .box = {.left = 416, .bottom = 57, .right = 595, .top = 218}},
}};
constexpr std::array<journal_fragment, 1> secret_entry004_art{{
    {.page = 16,
     .offset = 10340665,
     .length = 118593,
     .image = {.width = 384,
               .height = 387,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 380, .height = 382}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry005{{
    {.page = 16, .box = {.left = 599, .bottom = 388, .right = 790, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry006{{
    {.page = 16, .box = {.left = 599, .bottom = 340, .right = 790, .top = 387}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry007{{
    {.page = 16, .box = {.left = 599, .bottom = 95, .right = 790, .top = 339}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry008{{
    {.page = 17, .box = {.left = 28, .bottom = 519, .right = 205, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry009{{
    {.page = 17, .box = {.left = 28, .bottom = 363, .right = 205, .top = 518}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry010{{
    {.page = 17, .box = {.left = 28, .bottom = 200, .right = 205, .top = 362}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry011{{
    {.page = 17, .box = {.left = 28, .bottom = 60, .right = 205, .top = 199}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry012{{
    {.page = 17, .box = {.left = 211, .bottom = 411, .right = 400, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry013{{
    {.page = 17, .box = {.left = 211, .bottom = 133, .right = 400, .top = 410}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry014{{
    {.page = 17, .box = {.left = 211, .bottom = 39, .right = 400, .top = 132}},
    {.page = 17, .box = {.left = 416, .bottom = 501, .right = 595, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry015{{
    {.page = 17, .box = {.left = 416, .bottom = 321, .right = 595, .top = 500}},
}};
constexpr std::array<journal_fragment, 1> secret_entry015_art{{
    {.page = 17,
     .offset = 10470154,
     .length = 129664,
     .image = {.width = 380,
               .height = 389,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 5, .top = 5, .width = 370, .height = 379}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry016{{
    {.page = 17, .box = {.left = 416, .bottom = 77, .right = 595, .top = 320}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry017{{
    {.page = 17, .box = {.left = 599, .bottom = 365, .right = 790, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry018{{
    {.page = 17, .box = {.left = 599, .bottom = 33, .right = 790, .top = 364}},
    {.page = 18, .box = {.left = 28, .bottom = 271, .right = 205, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry019{{
    {.page = 18, .box = {.left = 28, .bottom = 108, .right = 205, .top = 270}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry020{{
    {.page = 18, .box = {.left = 28, .bottom = 45, .right = 205, .top = 107}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry021{{
    {.page = 18, .box = {.left = 211, .bottom = 388, .right = 400, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry022{{
    {.page = 18, .box = {.left = 211, .bottom = 191, .right = 400, .top = 387}},
}};
constexpr std::array<journal_fragment, 1> secret_entry022_art{{
    {.page = 18,
     .offset = 10609819,
     .length = 75535,
     .image = {.width = 384,
               .height = 390,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 5, .width = 382, .height = 380}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry023{{
    {.page = 18, .box = {.left = 211, .bottom = 85, .right = 400, .top = 190}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry024{{
    {.page = 18, .box = {.left = 416, .bottom = 445, .right = 595, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry025{{
    {.page = 18, .box = {.left = 416, .bottom = 35, .right = 595, .top = 444}},
}};
constexpr std::array<journal_fragment, 1> secret_entry025_art{{
    {.page = 18,
     .offset = 10687334,
     .length = 119463,
     .image = {.width = 370,
               .height = 374,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 369, .height = 374}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry026{{
    {.page = 18, .box = {.left = 599, .bottom = 434, .right = 790, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry027{{
    {.page = 18, .box = {.left = 599, .bottom = 283, .right = 790, .top = 433}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry028{{
    {.page = 18, .box = {.left = 599, .bottom = 66, .right = 790, .top = 282}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry029{{
    {.page = 19, .box = {.left = 28, .bottom = 365, .right = 205, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry030{{
    {.page = 19, .box = {.left = 28, .bottom = 317, .right = 205, .top = 364}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry031{{
    {.page = 19, .box = {.left = 28, .bottom = 183, .right = 205, .top = 316}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry032{{
    {.page = 19, .box = {.left = 211, .bottom = 430, .right = 400, .top = 566}},
}};
constexpr std::array<journal_fragment, 1> secret_entry032_art{{
    {.page = 19,
     .offset = 10906639,
     .length = 133550,
     .image = {.width = 700,
               .height = 660,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 5, .top = 4, .width = 691, .height = 656}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry033{{
    {.page = 19, .box = {.left = 28, .bottom = 45, .right = 205, .top = 182}},
    {.page = 19, .box = {.left = 211, .bottom = 237, .right = 400, .top = 429}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry034{{
    {.page = 19, .box = {.left = 211, .bottom = 63, .right = 400, .top = 236}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry035{{
    {.page = 19, .box = {.left = 416, .bottom = 330, .right = 595, .top = 566}},
}};
constexpr std::array<journal_fragment, 1> secret_entry035_art{{
    {.page = 19,
     .offset = 11042228,
     .length = 346103,
     .image = {.width = 906,
               .height = 1629,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 906, .height = 1629}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry036{{
    {.page = 19, .box = {.left = 640, .bottom = 448, .right = 790, .top = 566}},
}};
constexpr std::array<journal_fragment, 1> secret_entry036_art{{
    {.page = 19,
     .offset = 11390370,
     .length = 193419,
     .image = {.width = 554,
               .height = 522,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 5, .top = 1, .width = 549, .height = 520}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry037{{
    {.page = 19, .box = {.left = 519, .bottom = 34, .right = 595, .top = 329}},
    {.page = 19, .box = {.left = 640, .bottom = 53, .right = 790, .top = 447}},
}};
constexpr std::array<journal_fragment, 1> secret_entry037_art{{
    {.page = 19,
     .offset = 10814671,
     .length = 89988,
     .image = {.width = 369,
               .height = 371,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 4, .top = 0, .width = 365, .height = 366}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry038{{
    {.page = 20, .box = {.left = 28, .bottom = 434, .right = 205, .top = 566}},
}};
constexpr std::array<journal_fragment, 1> secret_entry038_art{{
    {.page = 20,
     .offset = 11590592,
     .length = 496292,
     .image = {.width = 1224,
               .height = 930,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 1224, .height = 930}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry039{{
    {.page = 20, .box = {.left = 28, .bottom = 51, .right = 205, .top = 433}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry040{{
    {.page = 20, .box = {.left = 211, .bottom = 172, .right = 400, .top = 391}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry041{{
    {.page = 20, .box = {.left = 416, .bottom = 346, .right = 595, .top = 566}},
}};
constexpr std::array<journal_fragment, 1> secret_entry041_art{{
    {.page = 20,
     .offset = 12088926,
     .length = 633692,
     .image = {.width = 624,
               .height = 1518,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 624, .height = 1518}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry042{{
    {.page = 20, .box = {.left = 416, .bottom = 55, .right = 595, .top = 345}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry043{{
    {.page = 20, .box = {.left = 599, .bottom = 377, .right = 790, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 3> secret_entry044{{
    {.page = 20, .box = {.left = 599, .bottom = 102, .right = 790, .top = 376}},
    {.page = 21,
     .box = {.left = 28, .bottom = 472, .right = 205, .top = 568},
     .begins_paragraph = true},
    {.page = 21, .box = {.left = 211, .bottom = 408, .right = 400, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry045{{
    {.page = 21, .box = {.left = 28, .bottom = 348, .right = 205, .top = 471}},
}};
constexpr std::array<journal_fragment, 1> secret_entry045_art{{
    {.page = 21,
     .offset = 12730160,
     .length = 798229,
     .image = {.width = 1506,
               .height = 753,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 1506, .height = 753}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry046{{
    {.page = 21, .box = {.left = 27, .bottom = 64, .right = 205, .top = 347}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry047{{
    {.page = 21, .box = {.left = 210, .bottom = 83, .right = 400, .top = 407}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry048{{
    {.page = 21, .box = {.left = 416, .bottom = 488, .right = 595, .top = 566}},
    {.page = 21, .box = {.left = 599, .bottom = 378, .right = 790, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry049{{
    {.page = 21, .box = {.left = 416, .bottom = 351, .right = 595, .top = 487}},
}};
constexpr std::array<journal_fragment, 1> secret_entry049_art{{
    {.page = 21,
     .offset = 13530432,
     .length = 851004,
     .image = {.width = 1471,
               .height = 677,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 1, .top = 4, .width = 1465, .height = 673}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry050{{
    {.page = 21, .box = {.left = 416, .bottom = 64, .right = 595, .top = 350}},
    {.page = 21,
     .box = {.left = 599, .bottom = 82, .right = 790, .top = 377},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry051{{
    {.page = 22, .box = {.left = 28, .bottom = 394, .right = 205, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry052{{
    {.page = 22, .box = {.left = 28, .bottom = 194, .right = 205, .top = 393}},
}};
constexpr std::array<journal_fragment, 1> secret_entry052_art{{
    {.page = 22,
     .offset = 14390099,
     .length = 322141,
     .image = {.width = 719,
               .height = 684,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 5, .top = 0, .width = 714, .height = 684}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry053{{
    {.page = 22, .box = {.left = 211, .bottom = 100, .right = 400, .top = 566}},
    {.page = 22,
     .box = {.left = 416, .bottom = 489, .right = 595, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry054{{
    {.page = 22, .box = {.left = 416, .bottom = 333, .right = 595, .top = 488}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry055{{
    {.page = 22, .box = {.left = 416, .bottom = 118, .right = 595, .top = 332}},
    {.page = 22,
     .box = {.left = 599, .bottom = 351, .right = 790, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> secret_entry055_art{{
    {.page = 22,
     .offset = 14714222,
     .length = 99172,
     .image = {.width = 371,
               .height = 373,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 5, .width = 366, .height = 363}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry056{{
    {.page = 22, .box = {.left = 599, .bottom = 81, .right = 790, .top = 350}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry057{{
    {.page = 23, .box = {.left = 28, .bottom = 284, .right = 205, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry058{{
    {.page = 23, .box = {.left = 28, .bottom = 67, .right = 205, .top = 283}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry059{{
    {.page = 23, .box = {.left = 211, .bottom = 376, .right = 400, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry060{{
    {.page = 23, .box = {.left = 211, .bottom = 311, .right = 400, .top = 375}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry061{{
    {.page = 23, .box = {.left = 211, .bottom = 166, .right = 400, .top = 310}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry062{{
    {.page = 23, .box = {.left = 211, .bottom = 72, .right = 400, .top = 165}},
    {.page = 23, .box = {.left = 416, .bottom = 437, .right = 595, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry063{{
    {.page = 23, .box = {.left = 416, .bottom = 154, .right = 595, .top = 436}},
}};
constexpr std::array<journal_fragment, 1> secret_entry063_art{{
    {.page = 23,
     .offset = 14822794,
     .length = 105655,
     .image = {.width = 372,
               .height = 375,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 4, .width = 371, .height = 367}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry064{{
    {.page = 23, .box = {.left = 416, .bottom = 49, .right = 595, .top = 153}},
    {.page = 23, .box = {.left = 599, .bottom = 512, .right = 790, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry065{{
    {.page = 23, .box = {.left = 599, .bottom = 367, .right = 790, .top = 511}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry066{{
    {.page = 23, .box = {.left = 599, .bottom = 175, .right = 790, .top = 366}},
}};
constexpr std::array<journal_fragment, 1> secret_entry066_art{{
    {.page = 23,
     .offset = 14930490,
     .length = 345249,
     .image = {.width = 705,
               .height = 783,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 705, .height = 783}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry067{{
    {.page = 24, .box = {.left = 28, .bottom = 174, .right = 205, .top = 566}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry068{{
    {.page = 24, .box = {.left = 211, .bottom = 345, .right = 400, .top = 566}},
}};
constexpr std::array<journal_fragment, 1> secret_entry068_art{{
    {.page = 24,
     .offset = 15990465,
     .length = 205052,
     .image = {.width = 609,
               .height = 1401,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 0, .top = 0, .width = 609, .height = 1401}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry069{{
    {.page = 24, .box = {.left = 211, .bottom = 35, .right = 400, .top = 344}},
    {.page = 24, .box = {.left = 416, .bottom = 443, .right = 595, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 2> secret_entry070{{
    {.page = 24, .box = {.left = 416, .bottom = 356, .right = 595, .top = 442}},
    {.page = 24, .box = {.left = 599, .bottom = 512, .right = 790, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry071{{
    {.page = 24, .box = {.left = 599, .bottom = 216, .right = 790, .top = 511}},
}};
constexpr std::array<journal_text_fragment, 1> secret_entry072{{
    {.page = 24, .box = {.left = 416, .bottom = 315, .right = 595, .top = 355}},
}};
constexpr std::array<journal_fragment, 1> secret_entry072_art{{
    {.page = 24,
     .offset = 15281740,
     .length = 706741,
     .image = {.width = 1462,
               .height = 498,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 5, .top = 0, .width = 1452, .height = 496}},
}};
constexpr std::array<journal_entry_fact, 72> secret_entries{{
    {.kind = journal_kind::entry,
     .number = 1,
     .art = secret_entry001_art,
     .text = secret_entry001,
     .text_sha256 =
         "4931dda8a9de3fe9de6150c4aae90c065bb8031bc9e5571c17b3f14c30698f12"},
    {.kind = journal_kind::entry,
     .number = 2,
     .art = {},
     .text = secret_entry002,
     .text_sha256 =
         "6036e692aff5b02b86ee5036d85cdac32520fab9f04f6b9f2272f997f9a61f78"},
    {.kind = journal_kind::entry,
     .number = 3,
     .art = {},
     .text = secret_entry003,
     .text_sha256 =
         "98dadde38c18eebe862409189f85d8a116847df3abf872c7a6616aa4cafdc1e7"},
    {.kind = journal_kind::entry,
     .number = 4,
     .art = secret_entry004_art,
     .text = secret_entry004,
     .text_sha256 =
         "10d4f8a3cec3860891db15b312e09b857b707a801af26781c3ce75de2b4de9f4"},
    {.kind = journal_kind::entry,
     .number = 5,
     .art = {},
     .text = secret_entry005,
     .text_sha256 =
         "918c77630a55742af1abf8281dceb6aa06e2bb631d8b778bddbaf9cac2197b5c"},
    {.kind = journal_kind::entry,
     .number = 6,
     .art = {},
     .text = secret_entry006,
     .text_sha256 =
         "ec527fabdeb126b6293cb0405d437a55aee7ec0b366ce5cec3bcf536fcf8f687"},
    {.kind = journal_kind::entry,
     .number = 7,
     .art = {},
     .text = secret_entry007,
     .text_sha256 =
         "bcef91bcb051febacf9b15bb2e8146aa0ea7f4ac82b308a77b048144cdede66f"},
    {.kind = journal_kind::entry,
     .number = 8,
     .art = {},
     .text = secret_entry008,
     .text_sha256 =
         "f3cf2d4a77a165941d040c30f641c27065b4445b502d46802c5730ba968d2bb4"},
    {.kind = journal_kind::entry,
     .number = 9,
     .art = {},
     .text = secret_entry009,
     .text_sha256 =
         "38ab68d25ba37b2d8c1d0b29bb8fe254c4641fe7eaaccb79c8b07a6cbb88a166"},
    {.kind = journal_kind::entry,
     .number = 10,
     .art = {},
     .text = secret_entry010,
     .text_sha256 =
         "b5387418762cdd214837fe027bb0b3e018164550f48d103cb68a06b08b4c8de9"},
    {.kind = journal_kind::entry,
     .number = 11,
     .art = {},
     .text = secret_entry011,
     .text_sha256 =
         "557e355af0ef982bd5b5f58b1c13cfb318c0e147025d25f9ac659f03083c603a"},
    {.kind = journal_kind::entry,
     .number = 12,
     .art = {},
     .text = secret_entry012,
     .text_sha256 =
         "03db1cc8119a5f5b310c10117a1a19fff50c9ae775da5707b2e290ffea75ef16"},
    {.kind = journal_kind::entry,
     .number = 13,
     .art = {},
     .text = secret_entry013,
     .text_sha256 =
         "b398a024aa18422a099925c816cc0e9260f512ce9945a1640ae88d767c49834d"},
    {.kind = journal_kind::entry,
     .number = 14,
     .art = {},
     .text = secret_entry014,
     .text_sha256 =
         "37b167e518f60f7abf050c0dab33a818a80164ed017577c3d7109f9bf10a12bf"},
    {.kind = journal_kind::entry,
     .number = 15,
     .art = secret_entry015_art,
     .text = secret_entry015,
     .text_sha256 =
         "5082d3c3cf9d30308e5036d8ca19155d81f9d18a59e306b63e6302551d91b5c3"},
    {.kind = journal_kind::entry,
     .number = 16,
     .art = {},
     .text = secret_entry016,
     .text_sha256 =
         "5407c6a5385fa6046838ea8b7d03a346fe2d5c344c4f6d96ef958a63117826c4"},
    {.kind = journal_kind::entry,
     .number = 17,
     .art = {},
     .text = secret_entry017,
     .text_sha256 =
         "3a05f1bb4f6d140b1cef0638e4d38231b4863c61214c214f2e378a339924816f"},
    {.kind = journal_kind::entry,
     .number = 18,
     .art = {},
     .text = secret_entry018,
     .text_sha256 =
         "ff2838cc8b7bc3309dda1ac56b96e03068730ede387ef627e209715fa34fb936"},
    {.kind = journal_kind::entry,
     .number = 19,
     .art = {},
     .text = secret_entry019,
     .text_sha256 =
         "31a9f66094b8e38cf555657845275dc3eb82c75ce4dcdecfff605dd6ad6e650b"},
    {.kind = journal_kind::entry,
     .number = 20,
     .art = {},
     .text = secret_entry020,
     .text_sha256 =
         "0653a12473bf0a8929c6f3efdfcf8d256e5b310eb1f237956633532b6fafb710"},
    {.kind = journal_kind::entry,
     .number = 21,
     .art = {},
     .text = secret_entry021,
     .text_sha256 =
         "2505f4d814295cbe04127b1b5a3ba5e256807ac9cdc7497fabd5659cf3bffe15"},
    {.kind = journal_kind::entry,
     .number = 22,
     .art = secret_entry022_art,
     .text = secret_entry022,
     .text_sha256 =
         "b5be712f6c75c328d9a4f468f464b129cd3d9cfea7a21bf48ed32c8f822babe0"},
    {.kind = journal_kind::entry,
     .number = 23,
     .art = {},
     .text = secret_entry023,
     .text_sha256 =
         "7d8314dd6446185d03e31e8efca0a6cf8e3243279e3104066780d858d4b439b7"},
    {.kind = journal_kind::entry,
     .number = 24,
     .art = {},
     .text = secret_entry024,
     .text_sha256 =
         "181cf5f9b00f259243c823097300edc0ecbf7702e37a2ac1c747ca949fc6df2a"},
    {.kind = journal_kind::entry,
     .number = 25,
     .art = secret_entry025_art,
     .text = secret_entry025,
     .text_sha256 =
         "5fe4f495e039f07b6ebfb2f12f5b798d6da410212ad5a43e4d659c909b190263"},
    {.kind = journal_kind::entry,
     .number = 26,
     .art = {},
     .text = secret_entry026,
     .text_sha256 =
         "8762ec47fbb9c8e6542b8c6ec05d3cf2bd4f21e793503f759a69c175e7c69d97"},
    {.kind = journal_kind::entry,
     .number = 27,
     .art = {},
     .text = secret_entry027,
     .text_sha256 =
         "72ff7b42f717a11cfd02ebfe2dd99445d78596bf42d44ee52dfff13fb27a18d0"},
    {.kind = journal_kind::entry,
     .number = 28,
     .art = {},
     .text = secret_entry028,
     .text_sha256 =
         "6ffd43dd9e34adf7560a0fbf704e6474b2e0ee308c4bdbdfe5f3f5dc382a14f7"},
    {.kind = journal_kind::entry,
     .number = 29,
     .art = {},
     .text = secret_entry029,
     .text_sha256 =
         "b897cdeafe4194e65b0b04a92614b4388a384b76b28886194f02448285784198"},
    {.kind = journal_kind::entry,
     .number = 30,
     .art = {},
     .text = secret_entry030,
     .text_sha256 =
         "48a72bd115fee1295000b0f565b41e2e8ce6ef41e1519341a66dd9527c89cca3"},
    {.kind = journal_kind::entry,
     .number = 31,
     .art = {},
     .text = secret_entry031,
     .text_sha256 =
         "5baff9f870f79edb3f31ea945420dca0d36364014b9659eeae2ec1ccfc659372"},
    {.kind = journal_kind::entry,
     .number = 32,
     .art = secret_entry032_art,
     .text = secret_entry032,
     .text_sha256 =
         "946e0f5c817cf64ff782d2fad7589288aff763ec0f01035a006d94dd01ab5cac"},
    {.kind = journal_kind::entry,
     .number = 33,
     .art = {},
     .text = secret_entry033,
     .text_sha256 =
         "c1568a35a8f9c258de13a84106e8d1a9bc940ae8bf07dfde0bb079f614bee4c0"},
    {.kind = journal_kind::entry,
     .number = 34,
     .art = {},
     .text = secret_entry034,
     .text_sha256 =
         "11725ccb5e316ab23fdd66f355fd91e9d3deece74f62dc4b3a8ec762456aec1c"},
    {.kind = journal_kind::entry,
     .number = 35,
     .art = secret_entry035_art,
     .text = secret_entry035,
     .text_sha256 =
         "1614a9ce9e26f4dfb80b60fd0824c6f4581720a77ed957dff41f285900e25f65"},
    {.kind = journal_kind::entry,
     .number = 36,
     .art = secret_entry036_art,
     .text = secret_entry036,
     .text_sha256 =
         "b0e0f896372d9c7cfde733f5d63a54d5a41ff06825fa46945a5f65f69617d126"},
    {.kind = journal_kind::entry,
     .number = 37,
     .art = secret_entry037_art,
     .text = secret_entry037,
     .text_sha256 =
         "738ba4580d1a491bb25fd685609a2d5b362eef949501d2740421e45c7aadb9f1"},
    {.kind = journal_kind::entry,
     .number = 38,
     .art = secret_entry038_art,
     .text = secret_entry038,
     .text_sha256 =
         "268da9c7769f9cac45f6b89d9b6079b54ba7611adcc6c0435ac188b1e75ae307"},
    {.kind = journal_kind::entry,
     .number = 39,
     .art = {},
     .text = secret_entry039,
     .text_sha256 =
         "17b213dbd4f0ca42c0bf7d71531204c31028dedc16aba9bdc81f08fa15fdd055"},
    {.kind = journal_kind::entry,
     .number = 40,
     .art = {},
     .text = secret_entry040,
     .text_sha256 =
         "acf4ca537cb30ed2448b3c3948a2283a19f5e86c88b0eaac7e48deaf9484f033"},
    {.kind = journal_kind::entry,
     .number = 41,
     .art = secret_entry041_art,
     .text = secret_entry041,
     .text_sha256 =
         "7d5894096a4ab10e6028f0453b26de1dbe5c334d8280eef10b95e6e0e16e7a3e"},
    {.kind = journal_kind::entry,
     .number = 42,
     .art = {},
     .text = secret_entry042,
     .text_sha256 =
         "7f2d951be40556326634a1c69312035f1da0518f44d79e7d63b12ac6368d935b"},
    {.kind = journal_kind::entry,
     .number = 43,
     .art = {},
     .text = secret_entry043,
     .text_sha256 =
         "10c36deaa7a65330725ddc00d00b2d5e9e35a6688c45a38ae3805108c50214f0"},
    {.kind = journal_kind::entry,
     .number = 44,
     .art = {},
     .text = secret_entry044,
     .text_sha256 =
         "85e2c646640a7231b4330ae7067ab5db79607909bbaabf30a67777967e144305"},
    {.kind = journal_kind::entry,
     .number = 45,
     .art = secret_entry045_art,
     .text = secret_entry045,
     .text_sha256 =
         "6bf19eda1c4e9f31654fac00a6a9959b3796685dfed8c2705472f108463a04bd"},
    {.kind = journal_kind::entry,
     .number = 46,
     .art = {},
     .text = secret_entry046,
     .text_sha256 =
         "30d234a42b4bd3d8f29ff165a7c465907b9357846c258c0793a1a124d55b8ee4"},
    {.kind = journal_kind::entry,
     .number = 47,
     .art = {},
     .text = secret_entry047,
     .text_sha256 =
         "6cf4ccb9798c7f5c6c8f1d529d1ef5fefd4e59d4c000a81faed40bdbecf92dd9"},
    {.kind = journal_kind::entry,
     .number = 48,
     .art = {},
     .text = secret_entry048,
     .text_sha256 =
         "13bef86cf384cb7eede66b27bd1b69e0adbb205e288e908230908da3f9bf758a"},
    {.kind = journal_kind::entry,
     .number = 49,
     .art = secret_entry049_art,
     .text = secret_entry049,
     .text_sha256 =
         "2d21be10ca030419005690860d2dd94de0444ea1ed83e0aa992d5aa09e1fd751"},
    {.kind = journal_kind::entry,
     .number = 50,
     .art = {},
     .text = secret_entry050,
     .text_sha256 =
         "bc9bc83c407e9c6393e331c1bdbf4365639599319a34ee95eca59bbd0be667df"},
    {.kind = journal_kind::entry,
     .number = 51,
     .art = {},
     .text = secret_entry051,
     .text_sha256 =
         "59b796aecbf0868a51d90195f0abfb68a4993850dbbb9843af6c04a699ccf80b"},
    {.kind = journal_kind::entry,
     .number = 52,
     .art = secret_entry052_art,
     .text = secret_entry052,
     .text_sha256 =
         "8d99ed9c7ccbf20a4c282d20cef4307f998176597d541cdc9bf9ddaafcf66b1f"},
    {.kind = journal_kind::entry,
     .number = 53,
     .art = {},
     .text = secret_entry053,
     .text_sha256 =
         "41b096ddfcd5774c314201b8bbd672074976e590248760a724612497fce012ad"},
    {.kind = journal_kind::entry,
     .number = 54,
     .art = {},
     .text = secret_entry054,
     .text_sha256 =
         "b8a28a649d8ccaabccc6df4b4a0f0debb0d7dea5f5be56f7c2df4436f57079ee"},
    {.kind = journal_kind::entry,
     .number = 55,
     .art = secret_entry055_art,
     .text = secret_entry055,
     .text_sha256 =
         "834c5bd9af5cfb836129685f0470d69bfe7adf2239901bf81847e3c8bfde60f9"},
    {.kind = journal_kind::entry,
     .number = 56,
     .art = {},
     .text = secret_entry056,
     .text_sha256 =
         "b2a070aacfe6edbe68aa2ffa325a5ccd2dc82695c132860255f6b6ec597f2de9"},
    {.kind = journal_kind::entry,
     .number = 57,
     .art = {},
     .text = secret_entry057,
     .text_sha256 =
         "26905702ac72062a64f35913faf0d0c914deba0a8d8574ecb25bcd58be374f43"},
    {.kind = journal_kind::entry,
     .number = 58,
     .art = {},
     .text = secret_entry058,
     .text_sha256 =
         "730825607f2237204bf336ccb7d89e93ec0ea41297cf73803e7018ceb33ae014"},
    {.kind = journal_kind::entry,
     .number = 59,
     .art = {},
     .text = secret_entry059,
     .text_sha256 =
         "3541ac9e78f15f24e35175c1aad0ae3a375402f4ca7386cd519e95307b03e686"},
    {.kind = journal_kind::entry,
     .number = 60,
     .art = {},
     .text = secret_entry060,
     .text_sha256 =
         "18ebdfc737723d38b04aca95aa389af6ef7a703aca6fdea8624020bc5aac8d3c"},
    {.kind = journal_kind::entry,
     .number = 61,
     .art = {},
     .text = secret_entry061,
     .text_sha256 =
         "c6c841a5155046dec59130bbab821059c8a52697efb5e3010823420d33a4423a"},
    {.kind = journal_kind::entry,
     .number = 62,
     .art = {},
     .text = secret_entry062,
     .text_sha256 =
         "29e81149dcce3d68e8c8fbf8c3fa9c313b8d4a4aeb963be3b6f0d686db70d251"},
    {.kind = journal_kind::entry,
     .number = 63,
     .art = secret_entry063_art,
     .text = secret_entry063,
     .text_sha256 =
         "9540af09fc703b557625d02481cc5376d7b05b4e0a7bc739c51333006474cc06"},
    {.kind = journal_kind::entry,
     .number = 64,
     .art = {},
     .text = secret_entry064,
     .text_sha256 =
         "1ef246201ea206b0692d675c16aeebc9875bac01c6076e8eee494c91dce0de39"},
    {.kind = journal_kind::entry,
     .number = 65,
     .art = {},
     .text = secret_entry065,
     .text_sha256 =
         "81b52a636c94980f5d0088c9611f969a49e74dfe1cac08601b09eba53fc2c85a"},
    {.kind = journal_kind::entry,
     .number = 66,
     .art = secret_entry066_art,
     .text = secret_entry066,
     .text_sha256 =
         "3c59b85edf35ea67b07911e0559d94cb2f11be4a55b79835481f9727efa7c668"},
    {.kind = journal_kind::entry,
     .number = 67,
     .art = {},
     .text = secret_entry067,
     .text_sha256 =
         "8743797d3c03933e921c74629f92f37d7855635b4499677429233b37427b300d"},
    {.kind = journal_kind::entry,
     .number = 68,
     .art = secret_entry068_art,
     .text = secret_entry068,
     .text_sha256 =
         "ebe6f0492f7ec5e89053f6efc8d82dbbc7e5b62a2536f6ba2d198e87fd930bb0"},
    {.kind = journal_kind::entry,
     .number = 69,
     .art = {},
     .text = secret_entry069,
     .text_sha256 =
         "ddaea7086ef61892bd50dba775d1232e517aa2f20776f7bb9b9a0b9cd16a5bc2"},
    {.kind = journal_kind::entry,
     .number = 70,
     .art = {},
     .text = secret_entry070,
     .text_sha256 =
         "645a70d3a9d3aca0aafc6d0dafa227610389ab44f967b9dda8ae702c7a11e5eb"},
    {.kind = journal_kind::entry,
     .number = 71,
     .art = {},
     .text = secret_entry071,
     .text_sha256 =
         "e41fab92f165e2652b40017cfd8f6ed1c907df2d8c41368b5a2e7cdba1822b2e"},
    {.kind = journal_kind::entry,
     .number = 72,
     .art = secret_entry072_art,
     .text = secret_entry072,
     .text_sha256 =
         "60f705e5610a56eddf7e1c524ddd1d782c6397ed0e351fcee0eddc9cc3b481f8"},
}};
// --- secret edition end

/// The program Pools of Darkness runs its game in, GAME.EXE. Written out
/// here until that program has a profile (`machine/program_profile.h`).
constexpr std::string_view pools_of_darkness_program =
    "35ad635e558852925b7028a921aacafc2df8e84be24a8a1136c6267471948d69";

/// The programs the three Krynn games run in: START.EXE of Champions of
/// Krynn and of Death Knights of Krynn, and DQK.EXE of The Dark Queen of
/// Krynn. Written out here for the reason above.
constexpr std::string_view champions_program =
    "e51d88ecef07cffe4a14036de3dbdc6ce7e7ff0db7482f3771d6f99eb7bbb956";
constexpr std::string_view knights_program =
    "91b672327e7a950bcf8f044990156bbe254103c79820a4b07433aee86d3dde40";
constexpr std::string_view queen_program =
    "6b0a9ac5c873997087f1f3f626334a71092fe7c8d1e92ce7f72869a59931f837";

/// GAME.EXE of Gateway to the Savage Frontier and of Treasures of the Savage
/// Frontier, for the same reason.
constexpr std::string_view gateway_program =
    "0222834b801d9bae16b50ede0b1e738be5aa4803440980915081a1e5cfca5c00";
constexpr std::string_view treasures_program =
    "50bc5fa7f04b611eb5446d02c2b4d5bfe76d35b34f2fb5c57a8cfce8f6a3e86f";

/// The editions this build knows the insides of.
///
/// Each fingerprint is the same one `machine::known_documents()` carries
/// for the gate: one artifact seen twice, and the suite checks that the
/// two agree.
constexpr std::array<journal_edition, 18> table{{
    {.fingerprint =
         "67cbfc0c833b835494310680ad298bc4de1cdcc0168115cc3608c2f6074c737c",
     .name = "Pool of Radiance Adventurer's Journal, archive release",
     .program = machine::pool_of_radiance.fingerprint,
     .entries = archive_entries},
    {.fingerprint =
         "a31368c35c527ce3f760ffac0596ab96254c79b22f7e89be219c6238954ac1ee",
     .name = "Pool of Radiance Adventurer's Journal, Steam release",
     .program = machine::pool_of_radiance.fingerprint,
     .entries = steam_entries,
     .pages = steam_pages},
    {.fingerprint =
         "68bd9d4734a232a0a18c44510985e61a489adc17693ecdfb411c6cd2dfec8031",
     .name = "Curse of the Azure Bonds Adventurer's Journal, Steam release",
     .program = machine::curse_of_the_azure_bonds.fingerprint,
     .entries = curse_entries,
     .pages = curse_pages},
    {.fingerprint =
         "7c918ead661b353e7da606b9137929f1dee2c9c203408b0b751cf719cd8529bb",
     .name = "Curse of the Azure Bonds Adventurer's Journal, GOG release",
     .program = machine::curse_of_the_azure_bonds.fingerprint,
     .entries = curse_gog_entries},
    {.fingerprint =
         "153190ec7189e3cd72cdb608fad54aa89786a5a6b0e959a898c514b45d9e66c3",
     .name = "Secret of the Silver Blades Adventurer's Journal, Steam release",
     .program = machine::secret_of_the_silver_blades.fingerprint,
     .entries = secret_entries,
     .pages = secret_pages,
     .paragraph_gap = 13},
    {.fingerprint =
         "f26c90627c1cdb2dfacf92ad3f795545a659c7b8c6d0f44a8996f8f3a9a48a74",
     .name = "Secret of the Silver Blades Adventurer's Journal, GOG release",
     .program = machine::secret_of_the_silver_blades.fingerprint,
     .entries = journal_rows::secret_gog_entries},
    {.fingerprint =
         "3e6286560ae7807f0d1d0409273c1ca7bf8f7c81e0c738910f601cbd907ba70e",
     .name = "Pools of Darkness Adventurer's Journal, Steam release",
     .program = pools_of_darkness_program,
     .entries = journal_rows::pools_steam_entries,
     .pages = journal_rows::pools_steam_pages,
     .paragraph_gap = 13},
    {.fingerprint =
         "6677dc33be83d3fc1769dda9c01417b7a91e3433b7d39cdf9ecaaa995e32f2e8",
     .name = "Pools of Darkness Adventurer's Journal, GOG release",
     .program = pools_of_darkness_program,
     .entries = journal_rows::pools_gog_entries},
    {.fingerprint =
         "02ab0d5c19f4fccf30e1f24889b7f9296fa9e28d08850ac4746f7aa925a5db20",
     .name = "Champions of Krynn Adventurer's Journal, Steam release",
     .program = champions_program,
     .entries = journal_rows::champions_steam_entries,
     .pages = journal_rows::champions_steam_pages,
     .paragraph_gap = 13,
     .scanned_layer = true},
    {.fingerprint =
         "d67a6ebea82feedd2a2914665374f77331e056032edc551eb2a15c3abeaa9626",
     .name = "Champions of Krynn Adventurer's Journal, GOG release",
     .program = champions_program,
     .entries = journal_rows::champions_gog_entries,
     .pages = journal_rows::champions_gog_pages,
     .paragraph_gap = 13,
     .scanned_layer = true},
    {.fingerprint =
         "e1d6f873d47156afb75d19bf9b2273d37b23f884a3e827429fb4928f808c4558",
     .name = "Death Knights of Krynn Adventurer's Journal, Steam release",
     .program = knights_program,
     .entries = journal_rows::knights_steam_entries,
     .pages = journal_rows::knights_steam_pages,
     .paragraph_gap = 18,
     .scanned_layer = true},
    {.fingerprint =
         "3c61c6237690c61f9c94c15f1508c8755e64f856786cfe5ad4d7addff6245b8a",
     .name = "Death Knights of Krynn Adventurer's Journal, GOG release",
     .program = knights_program,
     .entries = journal_rows::knights_gog_entries,
     .pages = journal_rows::knights_gog_pages,
     .paragraph_gap = 18,
     .scanned_layer = true},
    {.fingerprint =
         "410a89b7dc04264bb92e5777628d178ebc42540250db03cb9f9ba9ff1bb9088e",
     .name = "The Dark Queen of Krynn Adventurer's Journal, Steam release",
     .program = queen_program,
     .entries = journal_rows::queen_steam_entries,
     .pages = journal_rows::queen_steam_pages,
     .paragraph_gap = 14,
     .scanned_layer = true},
    {.fingerprint =
         "7b67f41be2dd934aa6be2ab8d2d9f654a34eeeb23459467ee9292911acd46c18",
     .name = "The Dark Queen of Krynn Adventurer's Journal, GOG release",
     .program = queen_program,
     .entries = journal_rows::queen_gog_entries,
     .pages = journal_rows::queen_gog_pages,
     .paragraph_gap = 14,
     .scanned_layer = true},
    {.fingerprint =
         "3b6dca71d0a3090366bbf14e457eaf7692228b6a8613159ae558c181620d1ddf",
     .name = "Gateway to the Savage Frontier Adventurer's Journal, Steam "
             "release",
     .program = gateway_program,
     .entries = journal_rows::gateway_steam_entries,
     .pages = journal_rows::gateway_steam_pages,
     .paragraph_gap = 14},
    {.fingerprint =
         "1e3588f7738933d802d57499ff9648277dc7f824662240ded6a8f7b19d49ab41",
     .name = "Gateway to the Savage Frontier Adventurer's Journal, GOG "
             "release",
     .program = gateway_program,
     .entries = journal_rows::gateway_gog_entries,
     .line_fixes = journal_rows::gateway_gog_line_fixes},
    {.fingerprint =
         "2108bbfd9f7bfd8b40b0ea5f891dba6b2ca58ca6f9ab7bd26f4e833d06e259f8",
     .name = "Treasures of the Savage Frontier Adventurer's Journal, Steam "
             "release",
     .program = treasures_program,
     .entries = journal_rows::treasures_steam_entries,
     .pages = journal_rows::treasures_steam_pages,
     .paragraph_gap = 12,
     .scanned_layer = true,
     .layer_spaces = true},
    {.fingerprint =
         "0d220f6f39f0d8aaa5300e110dfc3acf6b87a9be190b16cdb226f56901f283bd",
     .name = "Treasures of the Savage Frontier Adventurer's Journal, GOG "
             "release",
     .program = treasures_program,
     .entries = journal_rows::treasures_gog_entries,
     .line_fixes = journal_rows::treasures_gog_line_fixes},
}};

}  // namespace

const char* journal_filter_name(journal_filter which) noexcept {
  switch (which) {
    case journal_filter::none:
      return "none";
    case journal_filter::flate:
      return "FlateDecode";
    case journal_filter::dct:
      return "DCTDecode";
    case journal_filter::ccitt:
      return "CCITTFaxDecode";
    case journal_filter::jbig2:
      return "JBIG2Decode";
  }
  return "unknown";
}

bool journal_filter_supported(journal_filter which) noexcept {
  // `dct` is here and is **not** decoded (below): its stream goes to the
  // engine as its own bytes (#212). The two fax filters are still refused
  // by name, which is `docs/journal.md` §4's rule rather than an
  // exception to it — a filter is added the day a document in hand asks
  // for it, and neither has.
  return journal_filter_decoded(which) || which == journal_filter::dct;
}

bool journal_filter_decoded(journal_filter which) noexcept {
  return which == journal_filter::none || which == journal_filter::flate;
}

std::span<const journal_edition> known_journals() { return table; }

const journal_edition* find_journal(std::span<const journal_edition> editions,
                                    const sha256_digest& digest) noexcept {
  for (const journal_edition& known : editions) {
    if (machine::digest_is(digest, known.fingerprint)) {
      return &known;
    }
  }
  return nullptr;
}

const journal_edition* find_journal(const sha256_digest& digest) noexcept {
  return find_journal(known_journals(), digest);
}

std::string_view journal_program_of(std::span<const journal_edition> editions,
                                    std::string_view edition) noexcept {
  sha256_digest document;
  if (!machine::parse_digest(edition, document)) {
    return {};
  }
  const journal_edition* known = find_journal(editions, document);
  return known == nullptr ? std::string_view{} : known->program;
}

std::string_view journal_program_of(std::string_view edition) noexcept {
  return journal_program_of(known_journals(), edition);
}

journal_owner journal_owner_of(std::span<const journal_edition> editions,
                               std::string_view edition,
                               const sha256_digest& program) noexcept {
  const std::string_view whose = journal_program_of(editions, edition);
  if (whose.empty()) {
    return journal_owner::unknown;
  }
  return machine::digest_is(program, whose) ? journal_owner::this_program
                                            : journal_owner::another_program;
}

journal_owner journal_owner_of(std::string_view edition,
                               const sha256_digest& program) noexcept {
  return journal_owner_of(known_journals(), edition, program);
}

}  // namespace amberfolio::host
