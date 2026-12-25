// SPDX-License-Identifier: AGPL-3.0-only
//
// One edition of the journal fact table, Pools of Darkness' GOG journal
// (#692), in a unit of its own as the Steam edition's is.
// journal_facts.h has the reasoning, and docs/journal.md section 3 the
// method and what this edition's measurement had to know.

#include "journal_facts_pools_gog.h"

#include <array>
#include <cstdint>

#include "amberfolio/host/journal_facts.h"

namespace amberfolio::host::journal_rows {
namespace {

/// The Adventurer's Journal of **Pools of Darkness** as the GOG release
/// ships it (#692): the printed booklet scanned, thirty-three pages, every
/// one `/DCTDecode`, RGB, eight bits a component. Thirty-one are two-page
/// spreads of 1650 by 1275 samples; the first and the last are single
/// pages. The entries are on eleven of the spreads, pages 15 to 25. It is
/// the booklet the Steam release typesets as text, entry for entry:
/// ninety-nine entries, 1 to 12 and 14 to 100, and six pictures on the
/// same six entries.
///
/// **Measured, never transcribed**: offsets, lengths, an image's shape
/// and rectangles of it. No pixel and no word of the document is here.
///
/// **A heading is a piece of its own, and so is its title.** Both are
/// printed blue, the heading in the larger capitals, and the body under
/// them brown. Every entry has all of the first two: ninety-nine headings,
/// ninety-nine titles and a hundred and twenty-three pieces of body are
/// its three hundred and twenty-one pieces. Four entries, 5, 23, 45 and
/// 98, are a heading, a title and a map, and have no body.
///
/// How the rectangles were found:
///
/// - **Headings by their ink.** Each connected run of ink is blue or brown
///   by the average colour of its samples, which a thin stroke's own edge
///   samples are not to be trusted for. A blue line of the heading's
///   height at a column's margin is a heading, and the blue under it is
///   its title.
/// - **Four columns to a spread**, by the margin their headings share:
///   from 42 to 72 samples, 424 to 453, 873 to 900 and 1252 to 1280. The
///   spread of page 17 is set right of the others, so a column's margin is
///   the page's own and not the edition's.
/// - **A piece hugs its own ink**, and no two pieces share a sample. Every
///   run of ink in the columns is wholly inside one piece; what is in none
///   is the spine's shadow, the pages' edges and the section's title above
///   entry 1.
/// - **The order is the numbering**, down a column and on to the next: no
///   entry steps over another here.
/// - **Entry 36's map** runs across both columns of page 19's left-hand
///   page, under the end of entry 37 and round entry 38, which is set in
///   the notch of it. One rectangle holds all of the map and so some of
///   both, as two of Secret of the Silver Blades' do. Entry 38 is cut
///   where its margin steps with the map's edge: its heading is set on two
///   lines and its body is four pieces.
///
/// **Where a piece opens a paragraph** (#361): every title and every
/// body's first piece does. Of the twenty-eight pieces that carry a body
/// on, ten do, by the Steam edition's text of the same entry, and the
/// other eighteen carry on a sentence.

/// A scan of the GOG edition: the byte offset of its stream's first data
/// byte, and its `/Length`. Indexed by page, from page 15.
struct scan {
  std::uint64_t at{};
  std::uint32_t bytes{};
};
constexpr std::array<scan, 11> scans{{
    {.at = 5474184, .bytes = 401736},  // page 15
    {.at = 5876450, .bytes = 482009},  // page 16
    {.at = 6358989, .bytes = 404811},  // page 17
    {.at = 6764330, .bytes = 484327},  // page 18
    {.at = 7249187, .bytes = 444740},  // page 19
    {.at = 7694457, .bytes = 420804},  // page 20
    {.at = 8115793, .bytes = 468129},  // page 21
    {.at = 8584461, .bytes = 437869},  // page 22
    {.at = 9022869, .bytes = 483212},  // page 23
    {.at = 9506620, .bytes = 470476},  // page 24
    {.at = 9977635, .bytes = 426120},  // page 25
}};

/// Every one of those scans is one shape: a two-page spread, carried to
/// the engine rather than decoded (#212).
constexpr journal_image spread{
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
constexpr journal_fragment piece(std::uint16_t page, journal_region region,
                                 bool begins_paragraph = false) {
  const scan& from = scans.at(page - 15U);
  return {.page = page,
          .offset = from.at,
          .length = from.bytes,
          .image = spread,
          .region = region,
          .begins_paragraph = begins_paragraph};
}

constexpr std::array<journal_fragment, 3> entry001{{
    piece(15, {.left = 47, .top = 160, .width = 221, .height = 31}),
    piece(15, {.left = 50, .top = 196, .width = 315, .height = 27}, true),
    piece(15, {.left = 48, .top = 227, .width = 342, .height = 130}, true),
}};
constexpr std::array<journal_fragment, 4> entry002{{
    piece(15, {.left = 48, .top = 370, .width = 224, .height = 31}),
    piece(15, {.left = 50, .top = 406, .width = 211, .height = 30}, true),
    piece(15, {.left = 48, .top = 437, .width = 350, .height = 600}, true),
    piece(15, {.left = 429, .top = 118, .width = 335, .height = 177}, true),
}};
constexpr std::array<journal_fragment, 3> entry003{{
    piece(15, {.left = 429, .top = 312, .width = 224, .height = 31}),
    piece(15, {.left = 434, .top = 348, .width = 282, .height = 27}, true),
    piece(15, {.left = 431, .top = 379, .width = 344, .height = 355}, true),
}};
constexpr std::array<journal_fragment, 3> entry004{{
    piece(15, {.left = 432, .top = 750, .width = 223, .height = 32}),
    piece(15, {.left = 434, .top = 787, .width = 263, .height = 27}, true),
    piece(15, {.left = 432, .top = 818, .width = 352, .height = 307}, true),
}};
constexpr std::array<journal_fragment, 2> entry005{{
    piece(15, {.left = 876, .top = 109, .width = 223, .height = 32}),
    piece(15, {.left = 881, .top = 146, .width = 138, .height = 27}, true),
}};
constexpr std::array<journal_fragment, 1> entry005_art{{
    piece(15, {.left = 884, .top = 195, .width = 338, .height = 211}),
}};
constexpr std::array<journal_fragment, 3> entry006{{
    piece(15, {.left = 879, .top = 435, .width = 224, .height = 32}),
    piece(15, {.left = 882, .top = 472, .width = 139, .height = 27}, true),
    piece(15, {.left = 884, .top = 502, .width = 353, .height = 342}, true),
}};
constexpr std::array<journal_fragment, 4> entry007{{
    piece(15, {.left = 883, .top = 861, .width = 224, .height = 32}),
    piece(15, {.left = 886, .top = 897, .width = 314, .height = 30}, true),
    piece(15, {.left = 888, .top = 928, .width = 347, .height = 264}, true),
    piece(15, {.left = 1260, .top = 107, .width = 352, .height = 497}, true),
}};
constexpr std::array<journal_fragment, 4> entry008{{
    piece(15, {.left = 1260, .top = 617, .width = 224, .height = 32}),
    piece(15, {.left = 1263, .top = 653, .width = 222, .height = 27}, true),
    piece(15, {.left = 1266, .top = 684, .width = 342, .height = 282}, true),
    piece(16, {.left = 53, .top = 111, .width = 349, .height = 201}),
}};
constexpr std::array<journal_fragment, 3> entry009{{
    piece(16, {.left = 52, .top = 329, .width = 224, .height = 31}),
    piece(16, {.left = 54, .top = 366, .width = 206, .height = 26}, true),
    piece(16, {.left = 54, .top = 396, .width = 349, .height = 207}, true),
}};
constexpr std::array<journal_fragment, 3> entry010{{
    piece(16, {.left = 53, .top = 616, .width = 237, .height = 31}),
    piece(16, {.left = 55, .top = 652, .width = 317, .height = 27}, true),
    piece(16, {.left = 55, .top = 683, .width = 342, .height = 233}, true),
}};
constexpr std::array<journal_fragment, 4> entry011{{
    piece(16, {.left = 54, .top = 928, .width = 234, .height = 32}),
    piece(16, {.left = 56, .top = 964, .width = 280, .height = 54}, true),
    piece(16, {.left = 57, .top = 1019, .width = 348, .height = 105}, true),
    piece(16, {.left = 434, .top = 110, .width = 350, .height = 227}, true),
}};
constexpr std::array<journal_fragment, 3> entry012{{
    piece(16, {.left = 434, .top = 354, .width = 236, .height = 31}),
    piece(16, {.left = 438, .top = 389, .width = 335, .height = 31}, true),
    piece(16, {.left = 437, .top = 421, .width = 346, .height = 359}, true),
}};
constexpr std::array<journal_fragment, 4> entry014{{
    piece(16, {.left = 435, .top = 792, .width = 237, .height = 32}),
    piece(16, {.left = 439, .top = 829, .width = 232, .height = 51}, true),
    piece(16, {.left = 439, .top = 883, .width = 344, .height = 282}, true),
    piece(16, {.left = 877, .top = 105, .width = 353, .height = 506}),
}};
constexpr std::array<journal_fragment, 4> entry015{{
    piece(16, {.left = 880, .top = 628, .width = 236, .height = 32}),
    piece(16, {.left = 884, .top = 665, .width = 270, .height = 27}, true),
    piece(16, {.left = 884, .top = 694, .width = 351, .height = 493}, true),
    piece(16, {.left = 1257, .top = 103, .width = 351, .height = 396}),
}};
constexpr std::array<journal_fragment, 3> entry016{{
    piece(16, {.left = 1258, .top = 512, .width = 236, .height = 32}),
    piece(16, {.left = 1260, .top = 548, .width = 238, .height = 27}, true),
    piece(16, {.left = 1262, .top = 578, .width = 346, .height = 317}, true),
}};
constexpr std::array<journal_fragment, 4> entry017{{
    piece(16, {.left = 1262, .top = 912, .width = 237, .height = 32}),
    piece(16, {.left = 1267, .top = 948, .width = 305, .height = 27}, true),
    piece(16, {.left = 1266, .top = 978, .width = 331, .height = 103}, true),
    piece(17, {.left = 70, .top = 109, .width = 348, .height = 270}),
}};
constexpr std::array<journal_fragment, 3> entry018{{
    piece(17, {.left = 68, .top = 391, .width = 237, .height = 32}),
    piece(17, {.left = 71, .top = 427, .width = 275, .height = 27}, true),
    piece(17, {.left = 72, .top = 458, .width = 351, .height = 233}, true),
}};
constexpr std::array<journal_fragment, 4> entry019{{
    piece(17, {.left = 70, .top = 703, .width = 237, .height = 32}),
    piece(17, {.left = 74, .top = 739, .width = 315, .height = 31}, true),
    piece(17, {.left = 73, .top = 770, .width = 347, .height = 271}, true),
    piece(17, {.left = 451, .top = 108, .width = 349, .height = 114}, true),
}};
constexpr std::array<journal_fragment, 3> entry020{{
    piece(17, {.left = 449, .top = 238, .width = 236, .height = 32}),
    piece(17, {.left = 453, .top = 275, .width = 127, .height = 27}, true),
    piece(17, {.left = 453, .top = 305, .width = 345, .height = 482}, true),
}};
constexpr std::array<journal_fragment, 3> entry021{{
    piece(17, {.left = 452, .top = 803, .width = 233, .height = 32}),
    piece(17, {.left = 455, .top = 839, .width = 285, .height = 30}, true),
    piece(17, {.left = 456, .top = 869, .width = 336, .height = 82}, true),
}};
constexpr std::array<journal_fragment, 4> entry022{{
    piece(17, {.left = 453, .top = 963, .width = 236, .height = 32}),
    piece(17, {.left = 456, .top = 1000, .width = 199, .height = 54}, true),
    piece(17, {.left = 457, .top = 1054, .width = 348, .height = 102}, true),
    piece(17, {.left = 898, .top = 106, .width = 351, .height = 155}, true),
}};
constexpr std::array<journal_fragment, 2> entry023{{
    piece(17, {.left = 895, .top = 274, .width = 236, .height = 32}),
    piece(17, {.left = 900, .top = 310, .width = 257, .height = 27}, true),
}};
constexpr std::array<journal_fragment, 1> entry023_art{{
    piece(17, {.left = 903, .top = 348, .width = 348, .height = 207}),
}};
constexpr std::array<journal_fragment, 3> entry024{{
    piece(17, {.left = 897, .top = 616, .width = 237, .height = 32}),
    piece(17, {.left = 900, .top = 653, .width = 223, .height = 26}, true),
    piece(17, {.left = 901, .top = 689, .width = 136, .height = 235}, true),
}};
constexpr std::array<journal_fragment, 4> entry025{{
    piece(17, {.left = 899, .top = 936, .width = 236, .height = 32}),
    piece(17, {.left = 902, .top = 973, .width = 75, .height = 27}, true),
    piece(17, {.left = 903, .top = 1003, .width = 343, .height = 205}, true),
    piece(17, {.left = 1278, .top = 105, .width = 348, .height = 193}),
}};
constexpr std::array<journal_fragment, 3> entry026{{
    piece(17, {.left = 1275, .top = 311, .width = 236, .height = 31}),
    piece(17, {.left = 1278, .top = 347, .width = 221, .height = 29}, true),
    piece(17, {.left = 1280, .top = 378, .width = 346, .height = 182}, true),
}};
constexpr std::array<journal_fragment, 3> entry027{{
    piece(17, {.left = 1276, .top = 572, .width = 238, .height = 31}),
    piece(17, {.left = 1279, .top = 608, .width = 124, .height = 30}, true),
    piece(17, {.left = 1282, .top = 639, .width = 349, .height = 409}, true),
}};
constexpr std::array<journal_fragment, 3> entry028{{
    piece(18, {.left = 40, .top = 106, .width = 236, .height = 31}),
    piece(18, {.left = 42, .top = 142, .width = 258, .height = 27}, true),
    piece(18, {.left = 42, .top = 173, .width = 350, .height = 510}, true),
}};
constexpr std::array<journal_fragment, 4> entry029{{
    piece(18, {.left = 41, .top = 695, .width = 237, .height = 32}),
    piece(18, {.left = 45, .top = 732, .width = 344, .height = 29}, true),
    piece(18, {.left = 44, .top = 763, .width = 350, .height = 384}, true),
    piece(18, {.left = 424, .top = 106, .width = 345, .height = 101}),
}};
constexpr std::array<journal_fragment, 3> entry030{{
    piece(18, {.left = 422, .top = 224, .width = 236, .height = 31}),
    piece(18, {.left = 425, .top = 260, .width = 286, .height = 29}, true),
    piece(18, {.left = 425, .top = 291, .width = 331, .height = 101}, true),
}};
constexpr std::array<journal_fragment, 3> entry031{{
    piece(18, {.left = 423, .top = 409, .width = 233, .height = 31}),
    piece(18, {.left = 427, .top = 445, .width = 164, .height = 27}, true),
    piece(18, {.left = 425, .top = 476, .width = 347, .height = 536}, true),
}};
constexpr std::array<journal_fragment, 4> entry032{{
    piece(18, {.left = 424, .top = 1025, .width = 236, .height = 31}),
    piece(18, {.left = 427, .top = 1060, .width = 281, .height = 30}, true),
    piece(18, {.left = 426, .top = 1090, .width = 351, .height = 105}, true),
    piece(18, {.left = 881, .top = 108, .width = 337, .height = 206}),
}};
constexpr std::array<journal_fragment, 3> entry033{{
    piece(18, {.left = 879, .top = 326, .width = 236, .height = 32}),
    piece(18, {.left = 882, .top = 363, .width = 348, .height = 27}, true),
    piece(18, {.left = 882, .top = 394, .width = 351, .height = 459}, true),
}};
constexpr std::array<journal_fragment, 4> entry034{{
    piece(18, {.left = 880, .top = 865, .width = 236, .height = 31}),
    piece(18, {.left = 883, .top = 901, .width = 191, .height = 27}, true),
    piece(18, {.left = 883, .top = 932, .width = 348, .height = 268}, true),
    piece(18, {.left = 1260, .top = 108, .width = 347, .height = 105}),
}};
constexpr std::array<journal_fragment, 4> entry035{{
    piece(18, {.left = 1257, .top = 226, .width = 236, .height = 31}),
    piece(18, {.left = 1261, .top = 262, .width = 159, .height = 27}, true),
    piece(18, {.left = 1261, .top = 293, .width = 347, .height = 837}, true),
    piece(19, {.left = 47, .top = 108, .width = 347, .height = 80}),
}};
constexpr std::array<journal_fragment, 3> entry036{{
    piece(19, {.left = 44, .top = 200, .width = 236, .height = 31}),
    piece(19, {.left = 48, .top = 236, .width = 159, .height = 27}, true),
    piece(19, {.left = 48, .top = 267, .width = 349, .height = 460}, true),
}};
constexpr std::array<journal_fragment, 1> entry036_art{{
    piece(19, {.left = 48, .top = 748, .width = 499, .height = 399}),
}};
constexpr std::array<journal_fragment, 3> entry037{{
    piece(19, {.left = 425, .top = 108, .width = 237, .height = 31}),
    piece(19, {.left = 428, .top = 144, .width = 189, .height = 26}, true),
    piece(19, {.left = 429, .top = 174, .width = 352, .height = 611}, true),
}};
constexpr std::array<journal_fragment, 7> entry038{{
    piece(19, {.left = 470, .top = 801, .width = 127, .height = 56}),
    piece(19, {.left = 472, .top = 865, .width = 298, .height = 26}, true),
    piece(19, {.left = 474, .top = 895, .width = 271, .height = 53}, true),
    piece(19, {.left = 538, .top = 948, .width = 217, .height = 25}),
    piece(19, {.left = 572, .top = 973, .width = 203, .height = 149}),
    piece(19, {.left = 431, .top = 1122, .width = 346, .height = 54}),
    piece(19, {.left = 872, .top = 114, .width = 335, .height = 80}),
}};
constexpr std::array<journal_fragment, 3> entry039{{
    piece(19, {.left = 871, .top = 206, .width = 236, .height = 33}),
    piece(19, {.left = 875, .top = 243, .width = 246, .height = 51}, true),
    piece(19, {.left = 873, .top = 297, .width = 349, .height = 367}, true),
}};
constexpr std::array<journal_fragment, 4> entry040{{
    piece(19, {.left = 872, .top = 681, .width = 236, .height = 31}),
    piece(19, {.left = 874, .top = 717, .width = 216, .height = 27}, true),
    piece(19, {.left = 873, .top = 748, .width = 345, .height = 408}, true),
    piece(19, {.left = 1252, .top = 115, .width = 329, .height = 104}),
}};
constexpr std::array<journal_fragment, 3> entry041{{
    piece(19, {.left = 1250, .top = 232, .width = 234, .height = 31}),
    piece(19, {.left = 1254, .top = 268, .width = 270, .height = 27}, true),
    piece(19, {.left = 1252, .top = 299, .width = 351, .height = 345}, true),
}};
constexpr std::array<journal_fragment, 3> entry042{{
    piece(19, {.left = 1251, .top = 657, .width = 236, .height = 31}),
    piece(19, {.left = 1255, .top = 693, .width = 211, .height = 55}, true),
    piece(19, {.left = 1253, .top = 748, .width = 347, .height = 320}, true),
}};
constexpr std::array<journal_fragment, 3> entry043{{
    piece(20, {.left = 38, .top = 119, .width = 236, .height = 31}),
    piece(20, {.left = 42, .top = 155, .width = 198, .height = 27}, true),
    piece(20, {.left = 41, .top = 184, .width = 348, .height = 279}, true),
}};
constexpr std::array<journal_fragment, 3> entry044{{
    piece(20, {.left = 40, .top = 480, .width = 236, .height = 32}),
    piece(20, {.left = 42, .top = 516, .width = 221, .height = 27}, true),
    piece(20, {.left = 43, .top = 547, .width = 351, .height = 562}, true),
}};
constexpr std::array<journal_fragment, 2> entry045{{
    piece(20, {.left = 420, .top = 118, .width = 235, .height = 31}),
    piece(20, {.left = 422, .top = 154, .width = 183, .height = 26}, true),
}};
constexpr std::array<journal_fragment, 1> entry045_art{{
    piece(20, {.left = 428, .top = 198, .width = 341, .height = 365}),
}};
constexpr std::array<journal_fragment, 3> entry046{{
    piece(20, {.left = 422, .top = 597, .width = 236, .height = 31}),
    piece(20, {.left = 425, .top = 633, .width = 195, .height = 27}, true),
    piece(20, {.left = 426, .top = 665, .width = 341, .height = 537}, true),
}};
constexpr std::array<journal_fragment, 3> entry047{{
    piece(20, {.left = 869, .top = 115, .width = 236, .height = 33}),
    piece(20, {.left = 872, .top = 151, .width = 194, .height = 30}, true),
    piece(20, {.left = 872, .top = 181, .width = 350, .height = 295}, true),
}};
constexpr std::array<journal_fragment, 3> entry048{{
    piece(20, {.left = 870, .top = 488, .width = 237, .height = 32}),
    piece(20, {.left = 875, .top = 525, .width = 147, .height = 27}, true),
    piece(20, {.left = 873, .top = 555, .width = 341, .height = 257}, true),
}};
constexpr std::array<journal_fragment, 3> entry049{{
    piece(20, {.left = 871, .top = 825, .width = 237, .height = 31}),
    piece(20, {.left = 876, .top = 861, .width = 256, .height = 30}, true),
    piece(20, {.left = 875, .top = 892, .width = 331, .height = 130}, true),
}};
constexpr std::array<journal_fragment, 4> entry050{{
    piece(20, {.left = 872, .top = 1034, .width = 237, .height = 31}),
    piece(20, {.left = 876, .top = 1070, .width = 239, .height = 27}, true),
    piece(20, {.left = 876, .top = 1100, .width = 348, .height = 106}, true),
    piece(20, {.left = 1251, .top = 114, .width = 348, .height = 76}),
}};
constexpr std::array<journal_fragment, 3> entry051{{
    piece(20, {.left = 1248, .top = 207, .width = 234, .height = 31}),
    piece(20, {.left = 1252, .top = 243, .width = 350, .height = 27}, true),
    piece(20, {.left = 1251, .top = 274, .width = 351, .height = 882}, true),
}};
constexpr std::array<journal_fragment, 3> entry052{{
    piece(21, {.left = 40, .top = 114, .width = 236, .height = 31}),
    piece(21, {.left = 44, .top = 150, .width = 232, .height = 30}, true),
    piece(21, {.left = 41, .top = 180, .width = 346, .height = 244}, true),
}};
constexpr std::array<journal_fragment, 3> entry053{{
    piece(21, {.left = 42, .top = 437, .width = 236, .height = 31}),
    piece(21, {.left = 46, .top = 473, .width = 344, .height = 30}, true),
    piece(21, {.left = 44, .top = 504, .width = 351, .height = 157}, true),
}};
constexpr std::array<journal_fragment, 3> entry054{{
    piece(21, {.left = 43, .top = 673, .width = 236, .height = 32}),
    piece(21, {.left = 47, .top = 709, .width = 215, .height = 27}, true),
    piece(21, {.left = 45, .top = 740, .width = 341, .height = 346}, true),
}};
constexpr std::array<journal_fragment, 3> entry055{{
    piece(21, {.left = 421, .top = 112, .width = 236, .height = 32}),
    piece(21, {.left = 426, .top = 148, .width = 229, .height = 27}, true),
    piece(21, {.left = 424, .top = 178, .width = 350, .height = 320}, true),
}};
constexpr std::array<journal_fragment, 3> entry056{{
    piece(21, {.left = 424, .top = 511, .width = 236, .height = 32}),
    piece(21, {.left = 426, .top = 547, .width = 346, .height = 27}, true),
    piece(21, {.left = 426, .top = 577, .width = 336, .height = 233}, true),
}};
constexpr std::array<journal_fragment, 4> entry057{{
    piece(21, {.left = 425, .top = 823, .width = 237, .height = 32}),
    piece(21, {.left = 428, .top = 860, .width = 165, .height = 29}, true),
    piece(21, {.left = 428, .top = 890, .width = 351, .height = 330}, true),
    piece(21, {.left = 878, .top = 112, .width = 340, .height = 106}),
}};
constexpr std::array<journal_fragment, 3> entry058{{
    piece(21, {.left = 876, .top = 229, .width = 236, .height = 34}),
    piece(21, {.left = 881, .top = 267, .width = 85, .height = 26}, true),
    piece(21, {.left = 879, .top = 295, .width = 343, .height = 243}, true),
}};
constexpr std::array<journal_fragment, 3> entry059{{
    piece(21, {.left = 878, .top = 551, .width = 236, .height = 32}),
    piece(21, {.left = 881, .top = 587, .width = 221, .height = 51}, true),
    piece(21, {.left = 881, .top = 641, .width = 351, .height = 363}, true),
}};
constexpr std::array<journal_fragment, 3> entry060{{
    piece(21, {.left = 880, .top = 1020, .width = 236, .height = 31}),
    piece(21, {.left = 884, .top = 1056, .width = 248, .height = 52}, true),
    piece(21, {.left = 884, .top = 1109, .width = 342, .height = 126}, true),
}};
constexpr std::array<journal_fragment, 3> entry061{{
    piece(21, {.left = 1254, .top = 111, .width = 234, .height = 31}),
    piece(21, {.left = 1258, .top = 147, .width = 244, .height = 30}, true),
    piece(21, {.left = 1258, .top = 178, .width = 349, .height = 192}, true),
}};
constexpr std::array<journal_fragment, 3> entry062{{
    piece(21, {.left = 1256, .top = 383, .width = 236, .height = 32}),
    piece(21, {.left = 1260, .top = 420, .width = 257, .height = 30}, true),
    piece(21, {.left = 1259, .top = 451, .width = 345, .height = 370}, true),
}};
constexpr std::array<journal_fragment, 3> entry063{{
    piece(21, {.left = 1258, .top = 834, .width = 236, .height = 31}),
    piece(21, {.left = 1261, .top = 871, .width = 164, .height = 26}, true),
    piece(21, {.left = 1261, .top = 900, .width = 350, .height = 269}, true),
}};
constexpr std::array<journal_fragment, 3> entry064{{
    piece(22, {.left = 43, .top = 109, .width = 236, .height = 31}),
    piece(22, {.left = 46, .top = 145, .width = 137, .height = 27}, true),
    piece(22, {.left = 46, .top = 477, .width = 347, .height = 181}, true),
}};
constexpr std::array<journal_fragment, 1> entry064_art{{
    piece(22, {.left = 62, .top = 187, .width = 275, .height = 268}),
}};
constexpr std::array<journal_fragment, 3> entry065{{
    piece(22, {.left = 43, .top = 671, .width = 236, .height = 31}),
    piece(22, {.left = 47, .top = 708, .width = 242, .height = 53}, true),
    piece(22, {.left = 45, .top = 762, .width = 349, .height = 409}, true),
}};
constexpr std::array<journal_fragment, 3> entry066{{
    piece(22, {.left = 424, .top = 109, .width = 236, .height = 31}),
    piece(22, {.left = 427, .top = 146, .width = 200, .height = 50}, true),
    piece(22, {.left = 427, .top = 200, .width = 342, .height = 265}, true),
}};
constexpr std::array<journal_fragment, 3> entry067{{
    piece(22, {.left = 425, .top = 482, .width = 237, .height = 31}),
    piece(22, {.left = 428, .top = 518, .width = 280, .height = 30}, true),
    piece(22, {.left = 428, .top = 549, .width = 343, .height = 283}, true),
}};
constexpr std::array<journal_fragment, 4> entry068{{
    piece(22, {.left = 425, .top = 845, .width = 237, .height = 31}),
    piece(22, {.left = 430, .top = 881, .width = 273, .height = 27}, true),
    piece(22, {.left = 428, .top = 912, .width = 345, .height = 293}, true),
    piece(22, {.left = 879, .top = 110, .width = 347, .height = 196}, true),
}};
constexpr std::array<journal_fragment, 3> entry069{{
    piece(22, {.left = 877, .top = 316, .width = 236, .height = 33}),
    piece(22, {.left = 880, .top = 352, .width = 285, .height = 30}, true),
    piece(22, {.left = 879, .top = 383, .width = 342, .height = 106}, true),
}};
constexpr std::array<journal_fragment, 3> entry070{{
    piece(22, {.left = 878, .top = 501, .width = 236, .height = 32}),
    piece(22, {.left = 882, .top = 538, .width = 169, .height = 29}, true),
    piece(22, {.left = 880, .top = 568, .width = 344, .height = 244}, true),
}};
constexpr std::array<journal_fragment, 3> entry071{{
    piece(22, {.left = 878, .top = 825, .width = 234, .height = 31}),
    piece(22, {.left = 883, .top = 860, .width = 267, .height = 29}, true),
    piece(22, {.left = 882, .top = 900, .width = 349, .height = 325}, true),
}};
constexpr std::array<journal_fragment, 3> entry072{{
    piece(22, {.left = 1255, .top = 110, .width = 236, .height = 31}),
    piece(22, {.left = 1259, .top = 146, .width = 147, .height = 27}, true),
    piece(22, {.left = 1258, .top = 177, .width = 350, .height = 761}, true),
}};
constexpr std::array<journal_fragment, 3> entry073{{
    piece(23, {.left = 45, .top = 110, .width = 236, .height = 31}),
    piece(23, {.left = 48, .top = 146, .width = 194, .height = 27}, true),
    piece(23, {.left = 47, .top = 176, .width = 344, .height = 434}, true),
}};
constexpr std::array<journal_fragment, 4> entry074{{
    piece(23, {.left = 45, .top = 623, .width = 236, .height = 31}),
    piece(23, {.left = 47, .top = 660, .width = 225, .height = 53}, true),
    piece(23, {.left = 46, .top = 714, .width = 352, .height = 392}, true),
    piece(23, {.left = 429, .top = 111, .width = 349, .height = 648}, true),
}};
constexpr std::array<journal_fragment, 3> entry075{{
    piece(23, {.left = 426, .top = 772, .width = 236, .height = 31}),
    piece(23, {.left = 430, .top = 808, .width = 333, .height = 30}, true),
    piece(23, {.left = 428, .top = 839, .width = 350, .height = 302}, true),
}};
constexpr std::array<journal_fragment, 3> entry076{{
    piece(23, {.left = 871, .top = 115, .width = 236, .height = 35}),
    piece(23, {.left = 875, .top = 151, .width = 246, .height = 53}, true),
    piece(23, {.left = 874, .top = 206, .width = 346, .height = 370}, true),
}};
constexpr std::array<journal_fragment, 3> entry077{{
    piece(23, {.left = 872, .top = 589, .width = 237, .height = 31}),
    piece(23, {.left = 877, .top = 625, .width = 285, .height = 29}, true),
    piece(23, {.left = 875, .top = 656, .width = 350, .height = 232}, true),
}};
constexpr std::array<journal_fragment, 4> entry078{{
    piece(23, {.left = 873, .top = 899, .width = 237, .height = 31}),
    piece(23, {.left = 876, .top = 935, .width = 237, .height = 28}, true),
    piece(23, {.left = 876, .top = 967, .width = 347, .height = 268}, true),
    piece(23, {.left = 1252, .top = 115, .width = 343, .height = 130}),
}};
constexpr std::array<journal_fragment, 3> entry079{{
    piece(23, {.left = 1250, .top = 257, .width = 237, .height = 32}),
    piece(23, {.left = 1253, .top = 293, .width = 241, .height = 27}, true),
    piece(23, {.left = 1252, .top = 325, .width = 347, .height = 455}, true),
}};
constexpr std::array<journal_fragment, 3> entry080{{
    piece(23, {.left = 1252, .top = 796, .width = 236, .height = 31}),
    piece(23, {.left = 1255, .top = 832, .width = 145, .height = 27}, true),
    piece(23, {.left = 1255, .top = 864, .width = 349, .height = 329}, true),
}};
constexpr std::array<journal_fragment, 3> entry081{{
    piece(24, {.left = 40, .top = 117, .width = 234, .height = 31}),
    piece(24, {.left = 42, .top = 153, .width = 347, .height = 26}, true),
    piece(24, {.left = 43, .top = 183, .width = 319, .height = 153}, true),
}};
constexpr std::array<journal_fragment, 3> entry082{{
    piece(24, {.left = 41, .top = 351, .width = 236, .height = 31}),
    piece(24, {.left = 45, .top = 388, .width = 226, .height = 26}, true),
    piece(24, {.left = 43, .top = 418, .width = 351, .height = 245}, true),
}};
constexpr std::array<journal_fragment, 3> entry083{{
    piece(24, {.left = 41, .top = 676, .width = 236, .height = 31}),
    piece(24, {.left = 45, .top = 712, .width = 217, .height = 52}, true),
    piece(24, {.left = 42, .top = 776, .width = 349, .height = 337}, true),
}};
constexpr std::array<journal_fragment, 3> entry084{{
    piece(24, {.left = 422, .top = 117, .width = 236, .height = 31}),
    piece(24, {.left = 425, .top = 153, .width = 200, .height = 27}, true),
    piece(24, {.left = 425, .top = 183, .width = 345, .height = 270}, true),
}};
constexpr std::array<journal_fragment, 3> entry085{{
    piece(24, {.left = 423, .top = 465, .width = 235, .height = 31}),
    piece(24, {.left = 425, .top = 502, .width = 346, .height = 27}, true),
    piece(24, {.left = 426, .top = 532, .width = 340, .height = 81}, true),
}};
constexpr std::array<journal_fragment, 3> entry086{{
    piece(24, {.left = 423, .top = 625, .width = 236, .height = 32}),
    piece(24, {.left = 427, .top = 662, .width = 283, .height = 30}, true),
    piece(24, {.left = 425, .top = 692, .width = 342, .height = 207}, true),
}};
constexpr std::array<journal_fragment, 3> entry087{{
    piece(24, {.left = 423, .top = 912, .width = 237, .height = 32}),
    piece(24, {.left = 425, .top = 948, .width = 190, .height = 27}, true),
    piece(24, {.left = 426, .top = 978, .width = 342, .height = 152}, true),
}};
constexpr std::array<journal_fragment, 3> entry088{{
    piece(24, {.left = 870, .top = 114, .width = 236, .height = 35}),
    piece(24, {.left = 874, .top = 150, .width = 199, .height = 30}, true),
    piece(24, {.left = 873, .top = 180, .width = 350, .height = 661}, true),
}};
constexpr std::array<journal_fragment, 4> entry089{{
    piece(24, {.left = 872, .top = 852, .width = 236, .height = 31}),
    piece(24, {.left = 875, .top = 888, .width = 214, .height = 28}, true),
    piece(24, {.left = 874, .top = 919, .width = 349, .height = 307}, true),
    piece(24, {.left = 1251, .top = 114, .width = 345, .height = 433}),
}};
constexpr std::array<journal_fragment, 4> entry090{{
    piece(24, {.left = 1250, .top = 560, .width = 236, .height = 31}),
    piece(24, {.left = 1254, .top = 596, .width = 257, .height = 30}, true),
    piece(24, {.left = 1252, .top = 626, .width = 350, .height = 543}, true),
    piece(25, {.left = 46, .top = 112, .width = 337, .height = 126}, true),
}};
constexpr std::array<journal_fragment, 3> entry091{{
    piece(25, {.left = 43, .top = 254, .width = 233, .height = 31}),
    piece(25, {.left = 47, .top = 290, .width = 161, .height = 27}, true),
    piece(25, {.left = 46, .top = 321, .width = 350, .height = 410}, true),
}};
constexpr std::array<journal_fragment, 4> entry092{{
    piece(25, {.left = 44, .top = 743, .width = 236, .height = 32}),
    piece(25, {.left = 47, .top = 780, .width = 241, .height = 54}, true),
    piece(25, {.left = 46, .top = 835, .width = 349, .height = 106}, true),
    piece(25, {.left = 427, .top = 112, .width = 344, .height = 344}, true),
}};
constexpr std::array<journal_fragment, 3> entry093{{
    piece(25, {.left = 425, .top = 469, .width = 236, .height = 31}),
    piece(25, {.left = 428, .top = 505, .width = 208, .height = 27}, true),
    piece(25, {.left = 428, .top = 536, .width = 342, .height = 152}, true),
}};
constexpr std::array<journal_fragment, 3> entry094{{
    piece(25, {.left = 425, .top = 705, .width = 236, .height = 31}),
    piece(25, {.left = 430, .top = 741, .width = 165, .height = 27}, true),
    piece(25, {.left = 428, .top = 772, .width = 347, .height = 254}, true),
}};
constexpr std::array<journal_fragment, 4> entry095{{
    piece(25, {.left = 426, .top = 1041, .width = 235, .height = 32}),
    piece(25, {.left = 429, .top = 1077, .width = 205, .height = 29}, true),
    piece(25, {.left = 429, .top = 1108, .width = 347, .height = 81}, true),
    piece(25, {.left = 880, .top = 112, .width = 352, .height = 467}, true),
}};
constexpr std::array<journal_fragment, 3> entry096{{
    piece(25, {.left = 878, .top = 596, .width = 236, .height = 31}),
    piece(25, {.left = 882, .top = 632, .width = 133, .height = 27}, true),
    piece(25, {.left = 881, .top = 663, .width = 332, .height = 155}, true),
}};
constexpr std::array<journal_fragment, 3> entry097{{
    piece(25, {.left = 879, .top = 830, .width = 236, .height = 31}),
    piece(25, {.left = 881, .top = 866, .width = 87, .height = 28}, true),
    piece(25, {.left = 881, .top = 897, .width = 350, .height = 319}, true),
}};
constexpr std::array<journal_fragment, 2> entry098{{
    piece(25, {.left = 1256, .top = 112, .width = 236, .height = 31}),
    piece(25, {.left = 1260, .top = 148, .width = 304, .height = 27}, true),
}};
constexpr std::array<journal_fragment, 1> entry098_art{{
    piece(25, {.left = 1264, .top = 187, .width = 330, .height = 240}),
}};
constexpr std::array<journal_fragment, 3> entry099{{
    piece(25, {.left = 1257, .top = 475, .width = 236, .height = 31}),
    piece(25, {.left = 1259, .top = 511, .width = 232, .height = 27}, true),
    piece(25, {.left = 1259, .top = 542, .width = 350, .height = 207}, true),
}};
constexpr std::array<journal_fragment, 3> entry100{{
    piece(25, {.left = 1257, .top = 761, .width = 249, .height = 31}),
    piece(25, {.left = 1260, .top = 794, .width = 118, .height = 25}, true),
    piece(25, {.left = 1260, .top = 831, .width = 350, .height = 202}, true),
}};

}  // namespace

constexpr std::array<journal_entry_fact, 99> pools_gog_entries{{
    {.kind = journal_kind::entry, .number = 1, .fragments = entry001},
    {.kind = journal_kind::entry, .number = 2, .fragments = entry002},
    {.kind = journal_kind::entry, .number = 3, .fragments = entry003},
    {.kind = journal_kind::entry, .number = 4, .fragments = entry004},
    {.kind = journal_kind::entry,
     .number = 5,
     .fragments = entry005,
     .art = entry005_art},
    {.kind = journal_kind::entry, .number = 6, .fragments = entry006},
    {.kind = journal_kind::entry, .number = 7, .fragments = entry007},
    {.kind = journal_kind::entry, .number = 8, .fragments = entry008},
    {.kind = journal_kind::entry, .number = 9, .fragments = entry009},
    {.kind = journal_kind::entry, .number = 10, .fragments = entry010},
    {.kind = journal_kind::entry, .number = 11, .fragments = entry011},
    {.kind = journal_kind::entry, .number = 12, .fragments = entry012},
    {.kind = journal_kind::entry, .number = 14, .fragments = entry014},
    {.kind = journal_kind::entry, .number = 15, .fragments = entry015},
    {.kind = journal_kind::entry, .number = 16, .fragments = entry016},
    {.kind = journal_kind::entry, .number = 17, .fragments = entry017},
    {.kind = journal_kind::entry, .number = 18, .fragments = entry018},
    {.kind = journal_kind::entry, .number = 19, .fragments = entry019},
    {.kind = journal_kind::entry, .number = 20, .fragments = entry020},
    {.kind = journal_kind::entry, .number = 21, .fragments = entry021},
    {.kind = journal_kind::entry, .number = 22, .fragments = entry022},
    {.kind = journal_kind::entry,
     .number = 23,
     .fragments = entry023,
     .art = entry023_art},
    {.kind = journal_kind::entry, .number = 24, .fragments = entry024},
    {.kind = journal_kind::entry, .number = 25, .fragments = entry025},
    {.kind = journal_kind::entry, .number = 26, .fragments = entry026},
    {.kind = journal_kind::entry, .number = 27, .fragments = entry027},
    {.kind = journal_kind::entry, .number = 28, .fragments = entry028},
    {.kind = journal_kind::entry, .number = 29, .fragments = entry029},
    {.kind = journal_kind::entry, .number = 30, .fragments = entry030},
    {.kind = journal_kind::entry, .number = 31, .fragments = entry031},
    {.kind = journal_kind::entry, .number = 32, .fragments = entry032},
    {.kind = journal_kind::entry, .number = 33, .fragments = entry033},
    {.kind = journal_kind::entry, .number = 34, .fragments = entry034},
    {.kind = journal_kind::entry, .number = 35, .fragments = entry035},
    {.kind = journal_kind::entry,
     .number = 36,
     .fragments = entry036,
     .art = entry036_art},
    {.kind = journal_kind::entry, .number = 37, .fragments = entry037},
    {.kind = journal_kind::entry, .number = 38, .fragments = entry038},
    {.kind = journal_kind::entry, .number = 39, .fragments = entry039},
    {.kind = journal_kind::entry, .number = 40, .fragments = entry040},
    {.kind = journal_kind::entry, .number = 41, .fragments = entry041},
    {.kind = journal_kind::entry, .number = 42, .fragments = entry042},
    {.kind = journal_kind::entry, .number = 43, .fragments = entry043},
    {.kind = journal_kind::entry, .number = 44, .fragments = entry044},
    {.kind = journal_kind::entry,
     .number = 45,
     .fragments = entry045,
     .art = entry045_art},
    {.kind = journal_kind::entry, .number = 46, .fragments = entry046},
    {.kind = journal_kind::entry, .number = 47, .fragments = entry047},
    {.kind = journal_kind::entry, .number = 48, .fragments = entry048},
    {.kind = journal_kind::entry, .number = 49, .fragments = entry049},
    {.kind = journal_kind::entry, .number = 50, .fragments = entry050},
    {.kind = journal_kind::entry, .number = 51, .fragments = entry051},
    {.kind = journal_kind::entry, .number = 52, .fragments = entry052},
    {.kind = journal_kind::entry, .number = 53, .fragments = entry053},
    {.kind = journal_kind::entry, .number = 54, .fragments = entry054},
    {.kind = journal_kind::entry, .number = 55, .fragments = entry055},
    {.kind = journal_kind::entry, .number = 56, .fragments = entry056},
    {.kind = journal_kind::entry, .number = 57, .fragments = entry057},
    {.kind = journal_kind::entry, .number = 58, .fragments = entry058},
    {.kind = journal_kind::entry, .number = 59, .fragments = entry059},
    {.kind = journal_kind::entry, .number = 60, .fragments = entry060},
    {.kind = journal_kind::entry, .number = 61, .fragments = entry061},
    {.kind = journal_kind::entry, .number = 62, .fragments = entry062},
    {.kind = journal_kind::entry, .number = 63, .fragments = entry063},
    {.kind = journal_kind::entry,
     .number = 64,
     .fragments = entry064,
     .art = entry064_art},
    {.kind = journal_kind::entry, .number = 65, .fragments = entry065},
    {.kind = journal_kind::entry, .number = 66, .fragments = entry066},
    {.kind = journal_kind::entry, .number = 67, .fragments = entry067},
    {.kind = journal_kind::entry, .number = 68, .fragments = entry068},
    {.kind = journal_kind::entry, .number = 69, .fragments = entry069},
    {.kind = journal_kind::entry, .number = 70, .fragments = entry070},
    {.kind = journal_kind::entry, .number = 71, .fragments = entry071},
    {.kind = journal_kind::entry, .number = 72, .fragments = entry072},
    {.kind = journal_kind::entry, .number = 73, .fragments = entry073},
    {.kind = journal_kind::entry, .number = 74, .fragments = entry074},
    {.kind = journal_kind::entry, .number = 75, .fragments = entry075},
    {.kind = journal_kind::entry, .number = 76, .fragments = entry076},
    {.kind = journal_kind::entry, .number = 77, .fragments = entry077},
    {.kind = journal_kind::entry, .number = 78, .fragments = entry078},
    {.kind = journal_kind::entry, .number = 79, .fragments = entry079},
    {.kind = journal_kind::entry, .number = 80, .fragments = entry080},
    {.kind = journal_kind::entry, .number = 81, .fragments = entry081},
    {.kind = journal_kind::entry, .number = 82, .fragments = entry082},
    {.kind = journal_kind::entry, .number = 83, .fragments = entry083},
    {.kind = journal_kind::entry, .number = 84, .fragments = entry084},
    {.kind = journal_kind::entry, .number = 85, .fragments = entry085},
    {.kind = journal_kind::entry, .number = 86, .fragments = entry086},
    {.kind = journal_kind::entry, .number = 87, .fragments = entry087},
    {.kind = journal_kind::entry, .number = 88, .fragments = entry088},
    {.kind = journal_kind::entry, .number = 89, .fragments = entry089},
    {.kind = journal_kind::entry, .number = 90, .fragments = entry090},
    {.kind = journal_kind::entry, .number = 91, .fragments = entry091},
    {.kind = journal_kind::entry, .number = 92, .fragments = entry092},
    {.kind = journal_kind::entry, .number = 93, .fragments = entry093},
    {.kind = journal_kind::entry, .number = 94, .fragments = entry094},
    {.kind = journal_kind::entry, .number = 95, .fragments = entry095},
    {.kind = journal_kind::entry, .number = 96, .fragments = entry096},
    {.kind = journal_kind::entry, .number = 97, .fragments = entry097},
    {.kind = journal_kind::entry,
     .number = 98,
     .fragments = entry098,
     .art = entry098_art},
    {.kind = journal_kind::entry, .number = 99, .fragments = entry099},
    {.kind = journal_kind::entry, .number = 100, .fragments = entry100},
}};

}  // namespace amberfolio::host::journal_rows
