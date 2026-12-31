// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of Treasures of the Savage Frontier's journal, the Steam release's
// document and the GOG release's. journal_facts.h has the reasoning, and
// docs/journal.md section 3 the method.

#include <array>
#include <cstddef>
#include <cstdint>

#include "amberfolio/host/journal_facts.h"
#include "journal_facts_savage.h"

namespace amberfolio::host::journal_rows {
namespace {

// The Steam release: the booklet's sheets as scans, two printed pages to a
// sheet and two columns to a printed page, each with the words a scanner's
// software read off it laid over the scan in an invisible font. The entries
// are on thirteen pages, 15 to 28 but for 17, which is a map of the region.
// Offsets, lengths, decoded sizes, boxes in points, a SHA-256 per item and
// the letters the layer misreads: no word of the document is here.
//
// This layer writes its own spaces and starts runs inside words
// (`journal_edition::layer_spaces`). Lines are 10.3 to 11.3 points apart
// inside a paragraph and 12.9 or more where one opens. A heading and a title
// are pieces of their own. A piece at the head of a column opens a paragraph
// but for two that carry a sentence on, in entries 24 and 30, and one in 73
// that carries a paragraph on.
//
// Entry 67's lines are stepped round the edge of entry 65's map, so each is
// a piece: its indent is the map's and opens nothing. Entry 19's piece stops
// short of a speck the layer reads as a mark.
//
// The maps of entries 65 and 83 are drawings with writing under them, on a
// torn sheet of blue paper. Each is two pictures, the drawing and the
// writing, inside the sheet's edges: in one picture the names would be too
// small to read.

constexpr std::array<journal_text_font, 3> steam_fonts_a{{
    {.resource = "C0_0", .ascii = true},
    {.resource = "T1_0", .ascii = true},
    {.resource = "T1_1", .ascii = true},
}};
constexpr std::array<journal_text_font, 4> steam_fonts_b{{
    {.resource = "T1_0", .ascii = true},
    {.resource = "T1_1", .ascii = true},
    {.resource = "T1_2", .ascii = true},
    {.resource = "T1_3", .ascii = true},
}};
constexpr std::array<journal_text_font, 3> steam_fonts_c{{
    {.resource = "T1_0", .ascii = true},
    {.resource = "T1_1", .ascii = true},
    {.resource = "T1_2", .ascii = true},
}};
constexpr std::array<journal_text_font, 5> steam_fonts_d{{
    {.resource = "C0_0", .ascii = true},
    {.resource = "T1_0", .ascii = true},
    {.resource = "T1_1", .ascii = true},
    {.resource = "T1_2", .ascii = true},
    {.resource = "T1_3", .ascii = true},
}};
constexpr std::array<journal_text_font, 4> steam_fonts_e{{
    {.resource = "C0_0", .ascii = true},
    {.resource = "T1_0", .ascii = true},
    {.resource = "T1_1", .ascii = true},
    {.resource = "T1_2", .ascii = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry001{{
    {.page = 15, .box = {.left = 17, .bottom = 483, .right = 196, .top = 484}},
    {.page = 15,
     .box = {.left = 18, .bottom = 468, .right = 196, .top = 469},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry001_fixes{{
    {.at = 41, .read = "(j", .printed = "G"},
}};
constexpr std::array<journal_fragment, 1> steam_entry001_art{{
    {.page = 15,
     .offset = 10735587,
     .length = 786133,
     .image = {.width = 3246,
               .height = 2445,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 79, .top = 543, .width = 677, .height = 933}},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry002{{
    {.page = 15, .box = {.left = 16, .bottom = 202, .right = 196, .top = 203}},
    {.page = 15,
     .box = {.left = 17, .bottom = 187, .right = 196, .top = 188},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 17, .bottom = 113, .right = 196, .top = 175},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry003{{
    {.page = 15, .box = {.left = 200, .bottom = 483, .right = 392, .top = 484}},
    {.page = 15,
     .box = {.left = 201, .bottom = 468, .right = 392, .top = 469},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 201, .bottom = 316, .right = 392, .top = 456},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry003_fixes{{
    {.at = 46, .read = "(j", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry004{{
    {.page = 15, .box = {.left = 199, .bottom = 294, .right = 392, .top = 295}},
    {.page = 15,
     .box = {.left = 201, .bottom = 279, .right = 392, .top = 280},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 200, .bottom = 28, .right = 392, .top = 266},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry004_fixes{{
    {.at = 20, .read = "Ci", .printed = "G"},
    {.at = 332, .read = "~", .printed = "a"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry005{{
    {.page = 15, .box = {.left = 410, .bottom = 538, .right = 582, .top = 539}},
    {.page = 15,
     .box = {.left = 411, .bottom = 523, .right = 582, .top = 524},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 410, .bottom = 331, .right = 582, .top = 510},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry006{{
    {.page = 15, .box = {.left = 409, .bottom = 309, .right = 582, .top = 310}},
    {.page = 15,
     .box = {.left = 411, .bottom = 294, .right = 582, .top = 295},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 409, .bottom = 53, .right = 582, .top = 281},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry007{{
    {.page = 15, .box = {.left = 593, .bottom = 538, .right = 780, .top = 539}},
    {.page = 15,
     .box = {.left = 594, .bottom = 523, .right = 780, .top = 524},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 593, .bottom = 364, .right = 780, .top = 509},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry008{{
    {.page = 15, .box = {.left = 592, .bottom = 342, .right = 780, .top = 343}},
    {.page = 15,
     .box = {.left = 594, .bottom = 327, .right = 780, .top = 328},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 593, .bottom = 229, .right = 780, .top = 313},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry008_fixes{{
    {.at = 114, .read = "m", .printed = "rn"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry009{{
    {.page = 15, .box = {.left = 592, .bottom = 208, .right = 780, .top = 209}},
    {.page = 15,
     .box = {.left = 593, .bottom = 193, .right = 780, .top = 194},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 593, .bottom = 90, .right = 780, .top = 179},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry009_fixes{{
    {.at = 30, .read = "lq", .printed = "IG"},
    {.at = 160, .read = ".", .printed = ""},
    {.at = 227, .read = "l", .printed = "I"},
}};
constexpr std::array<journal_text_fragment, 5> steam_entry010{{
    {.page = 16, .box = {.left = 17, .bottom = 538, .right = 196, .top = 539}},
    {.page = 16,
     .box = {.left = 17, .bottom = 523, .right = 196, .top = 524},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 19, .bottom = 454, .right = 196, .top = 510},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 17, .bottom = 127, .right = 196, .top = 294},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 202, .bottom = 463, .right = 392, .top = 541},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry010_fixes{{
    {.at = 24, .read = "l<", .printed = "K"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry011{{
    {.page = 16, .box = {.left = 200, .bottom = 441, .right = 392, .top = 442}},
    {.page = 16,
     .box = {.left = 201, .bottom = 426, .right = 392, .top = 427},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 201, .bottom = 126, .right = 392, .top = 413},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry011_fixes{{
    {.at = 890, .read = "d", .printed = "ct"},
    {.at = 926, .read = "", .printed = " "},
    {.at = 954, .read = " .", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry012{{
    {.page = 16, .box = {.left = 199, .bottom = 102, .right = 392, .top = 103}},
    {.page = 16,
     .box = {.left = 200, .bottom = 87, .right = 392, .top = 88},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 201, .bottom = 40, .right = 392, .top = 74},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 411, .bottom = 418, .right = 582, .top = 542},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry012_fixes{{
    {.at = 267, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry013{{
    {.page = 16, .box = {.left = 409, .bottom = 396, .right = 582, .top = 397}},
    {.page = 16,
     .box = {.left = 411, .bottom = 381, .right = 582, .top = 382},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 410, .bottom = 212, .right = 582, .top = 368},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry013_fixes{{
    {.at = 29, .read = "x", .printed = "X"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry014{{
    {.page = 16, .box = {.left = 409, .bottom = 190, .right = 582, .top = 191}},
    {.page = 16,
     .box = {.left = 410, .bottom = 175, .right = 582, .top = 176},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 410, .bottom = 100, .right = 582, .top = 162},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry014_fixes{{
    {.at = 130, .read = " ", .printed = ""},
    {.at = 135, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry015{{
    {.page = 16, .box = {.left = 593, .bottom = 538, .right = 780, .top = 539}},
    {.page = 16,
     .box = {.left = 594, .bottom = 523, .right = 780, .top = 524},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 594, .bottom = 443, .right = 780, .top = 510},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry015_fixes{{
    {.at = 27, .read = "V", .printed = "U"},
    {.at = 130, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry016{{
    {.page = 16, .box = {.left = 592, .bottom = 421, .right = 780, .top = 422}},
    {.page = 16,
     .box = {.left = 593, .bottom = 406, .right = 780, .top = 407},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 593, .bottom = 126, .right = 780, .top = 393},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 4> steam_entry016_fixes{{
    {.at = 25, .read = "V", .printed = "U"},
    {.at = 40, .read = "(iV", .printed = "GU"},
    {.at = 174, .read = "", .printed = " "},
    {.at = 767, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry017{{
    {.page = 18, .box = {.left = 15, .bottom = 539, .right = 196, .top = 540}},
    {.page = 18,
     .box = {.left = 16, .bottom = 524, .right = 196, .top = 525},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 15, .bottom = 216, .right = 196, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 5> steam_entry017_fixes{{
    {.at = 2, .read = "V", .printed = "U"},
    {.at = 22, .read = "Qv", .printed = "GU"},
    {.at = 32, .read = "s", .printed = "S"},
    {.at = 188, .read = "", .printed = " "},
    {.at = 688, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry018{{
    {.page = 18, .box = {.left = 13, .bottom = 194, .right = 196, .top = 195}},
    {.page = 18,
     .box = {.left = 14, .bottom = 180, .right = 196, .top = 181},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 15, .bottom = 111, .right = 196, .top = 166},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry019{{
    {.page = 18, .box = {.left = 201, .bottom = 539, .right = 392, .top = 540}},
    {.page = 18,
     .box = {.left = 200, .bottom = 524, .right = 392, .top = 525},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 199, .bottom = 448, .right = 385, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry019_fixes{{
    {.at = 26, .read = "", .printed = "'"},
    {.at = 128, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry020{{
    {.page = 18, .box = {.left = 197, .bottom = 426, .right = 392, .top = 427}},
    {.page = 18,
     .box = {.left = 199, .bottom = 411, .right = 392, .top = 412},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 198, .bottom = 164, .right = 392, .top = 398},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry020_fixes{{
    {.at = 2, .read = "V", .printed = "U"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry021{{
    {.page = 18, .box = {.left = 196, .bottom = 142, .right = 392, .top = 143}},
    {.page = 18,
     .box = {.left = 197, .bottom = 127, .right = 392, .top = 128},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 198, .bottom = 30, .right = 392, .top = 114},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry021_fixes{{
    {.at = 2, .read = "V", .printed = "U"},
    {.at = 125, .read = " ", .printed = ""},
    {.at = 337, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 5> steam_entry022{{
    {.page = 18, .box = {.left = 411, .bottom = 537, .right = 582, .top = 538}},
    {.page = 18,
     .box = {.left = 413, .bottom = 522, .right = 582, .top = 523},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 411, .bottom = 30, .right = 582, .top = 509},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 596, .bottom = 473, .right = 780, .top = 540},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 595, .bottom = 290, .right = 780, .top = 313},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 8> steam_entry022_fixes{{
    {.at = 18, .read = "0VQ", .printed = "OUG"},
    {.at = 32, .read = "Q", .printed = "G"},
    {.at = 235, .read = "f", .printed = "F"},
    {.at = 391, .read = "", .printed = " "},
    {.at = 1342, .read = "", .printed = "\"I"},
    {.at = 1343, .read = "T", .printed = ""},
    {.at = 1599, .read = "", .printed = " "},
    {.at = 1708, .read = "f", .printed = "F"},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry023{{
    {.page = 18, .box = {.left = 593, .bottom = 268, .right = 780, .top = 269}},
    {.page = 18,
     .box = {.left = 595, .bottom = 253, .right = 780, .top = 254},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 595, .bottom = 124, .right = 780, .top = 240},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 16, .bottom = 424, .right = 196, .top = 541},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry023_fixes{{
    {.at = 2, .read = "V", .printed = "U"},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry024{{
    {.page = 19, .box = {.left = 14, .bottom = 259, .right = 196, .top = 260}},
    {.page = 19,
     .box = {.left = 15, .bottom = 244, .right = 196, .top = 245},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 14, .bottom = 64, .right = 196, .top = 230},
     .begins_paragraph = true},
    {.page = 19, .box = {.left = 199, .bottom = 373, .right = 392, .top = 541}},
}};
constexpr std::array<journal_text_fix, 5> steam_entry024_fixes{{
    {.at = 20, .read = "V", .printed = "U"},
    {.at = 184, .read = "m", .printed = "rn"},
    {.at = 388, .read = "e", .printed = "c"},
    {.at = 518, .read = "", .printed = " "},
    {.at = 1093, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry025{{
    {.page = 19, .box = {.left = 197, .bottom = 352, .right = 392, .top = 353}},
    {.page = 19,
     .box = {.left = 199, .bottom = 337, .right = 392, .top = 338},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 197, .bottom = 41, .right = 392, .top = 323},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 6> steam_entry025_fixes{{
    {.at = 23, .read = "ov", .printed = "OU"},
    {.at = 34, .read = "Q", .printed = "G"},
    {.at = 243, .read = "", .printed = " "},
    {.at = 541, .read = "m", .printed = "rn"},
    {.at = 752, .read = "m", .printed = "rn"},
    {.at = 837, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry026{{
    {.page = 19, .box = {.left = 410, .bottom = 536, .right = 582, .top = 537}},
    {.page = 19,
     .box = {.left = 411, .bottom = 521, .right = 582, .top = 522},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 411, .bottom = 296, .right = 582, .top = 508},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry026_fixes{{
    {.at = 22, .read = "CiV", .printed = "GU"},
    {.at = 116, .read = "''", .printed = "\""},
    {.at = 648, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry027{{
    {.page = 19, .box = {.left = 409, .bottom = 273, .right = 582, .top = 274}},
    {.page = 19,
     .box = {.left = 410, .bottom = 258, .right = 582, .top = 259},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 410, .bottom = 96, .right = 582, .top = 246},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 5> steam_entry027_fixes{{
    {.at = 19, .read = "V", .printed = "U"},
    {.at = 21, .read = "Q", .printed = "G"},
    {.at = 28, .read = "Q", .printed = "G"},
    {.at = 319, .read = "", .printed = " "},
    {.at = 442, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry028{{
    {.page = 19, .box = {.left = 593, .bottom = 536, .right = 780, .top = 537}},
    {.page = 19,
     .box = {.left = 594, .bottom = 521, .right = 780, .top = 522},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 594, .bottom = 343, .right = 780, .top = 508},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry028_fixes{{
    {.at = 578, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry029{{
    {.page = 19, .box = {.left = 592, .bottom = 321, .right = 780, .top = 322}},
    {.page = 19,
     .box = {.left = 593, .bottom = 306, .right = 780, .top = 307},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 593, .bottom = 178, .right = 780, .top = 294},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry029_fixes{{
    {.at = 28, .read = "", .printed = "'"},
    {.at = 300, .read = "", .printed = " "},
    {.at = 398, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry030{{
    {.page = 19, .box = {.left = 592, .bottom = 156, .right = 780, .top = 157}},
    {.page = 19,
     .box = {.left = 593, .bottom = 142, .right = 780, .top = 143},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 593, .bottom = 46, .right = 780, .top = 129},
     .begins_paragraph = true},
    {.page = 20, .box = {.left = 17, .bottom = 456, .right = 196, .top = 540}},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry031{{
    {.page = 20, .box = {.left = 15, .bottom = 433, .right = 196, .top = 434}},
    {.page = 20,
     .box = {.left = 16, .bottom = 419, .right = 196, .top = 420},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 16, .bottom = 304, .right = 196, .top = 405},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry031_fixes{{
    {.at = 22, .read = "CjV", .printed = "GU"},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry032{{
    {.page = 20, .box = {.left = 15, .bottom = 282, .right = 196, .top = 283}},
    {.page = 20,
     .box = {.left = 16, .bottom = 267, .right = 196, .top = 268},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 15, .bottom = 54, .right = 196, .top = 254},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 200, .bottom = 488, .right = 392, .top = 540},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry032_fixes{{
    {.at = 29, .read = "", .printed = "'"},
    {.at = 188, .read = "''", .printed = "\""},
    {.at = 464, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry033{{
    {.page = 20, .box = {.left = 198, .bottom = 466, .right = 392, .top = 467}},
    {.page = 20,
     .box = {.left = 199, .bottom = 451, .right = 392, .top = 452},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 199, .bottom = 282, .right = 392, .top = 438},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry033_fixes{{
    {.at = 22, .read = "CjV", .printed = "GU"},
    {.at = 516, .read = "", .printed = " "},
    {.at = 545, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 6> steam_entry034{{
    {.page = 20, .box = {.left = 197, .bottom = 260, .right = 392, .top = 261}},
    {.page = 20,
     .box = {.left = 199, .bottom = 245, .right = 392, .top = 246},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 198, .bottom = 21, .right = 392, .top = 232},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 410, .bottom = 45, .right = 582, .top = 539},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 595, .bottom = 505, .right = 780, .top = 539},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 593, .bottom = 85, .right = 780, .top = 345},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 6> steam_entry034_fixes{{
    {.at = 242, .read = "rn", .printed = "m"},
    {.at = 762, .read = "p", .printed = "b"},
    {.at = 764, .read = " ", .printed = ""},
    {.at = 817, .read = "", .printed = " "},
    {.at = 1444, .read = "", .printed = " "},
    {.at = 3016, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry035{{
    {.page = 21, .box = {.left = 15, .bottom = 537, .right = 196, .top = 538}},
    {.page = 21,
     .box = {.left = 16, .bottom = 522, .right = 196, .top = 523},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 16, .bottom = 386, .right = 196, .top = 509},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry036{{
    {.page = 21, .box = {.left = 15, .bottom = 363, .right = 196, .top = 364}},
    {.page = 21,
     .box = {.left = 16, .bottom = 348, .right = 196, .top = 349},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 16, .bottom = 143, .right = 196, .top = 336},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry036_fixes{{
    {.at = 90, .read = "", .printed = " "},
    {.at = 371, .read = "", .printed = " "},
    {.at = 506, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry037{{
    {.page = 21, .box = {.left = 198, .bottom = 537, .right = 392, .top = 538}},
    {.page = 21,
     .box = {.left = 199, .bottom = 522, .right = 392, .top = 523},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 199, .bottom = 397, .right = 392, .top = 509},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry038{{
    {.page = 21, .box = {.left = 198, .bottom = 374, .right = 392, .top = 375}},
    {.page = 21,
     .box = {.left = 199, .bottom = 360, .right = 392, .top = 361},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 199, .bottom = 97, .right = 392, .top = 347},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry038_fixes{{
    {.at = 257, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry039{{
    {.page = 21, .box = {.left = 410, .bottom = 537, .right = 582, .top = 538}},
    {.page = 21,
     .box = {.left = 411, .bottom = 522, .right = 582, .top = 523},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 412, .bottom = 269, .right = 582, .top = 509},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry039_fixes{{
    {.at = 156, .read = "1", .printed = "I"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry040{{
    {.page = 21, .box = {.left = 410, .bottom = 247, .right = 582, .top = 248}},
    {.page = 21,
     .box = {.left = 410, .bottom = 233, .right = 582, .top = 234},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 411, .bottom = 53, .right = 582, .top = 219},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 5> steam_entry040_fixes{{
    {.at = 20, .read = "(j", .printed = "G"},
    {.at = 264, .read = "", .printed = " "},
    {.at = 300, .read = "", .printed = " "},
    {.at = 376, .read = "m", .printed = "rn"},
    {.at = 421, .read = "1", .printed = "I"},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry041{{
    {.page = 21, .box = {.left = 593, .bottom = 538, .right = 780, .top = 539}},
    {.page = 21,
     .box = {.left = 594, .bottom = 522, .right = 780, .top = 523},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 594, .bottom = 464, .right = 780, .top = 509},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 595, .bottom = 138, .right = 780, .top = 305},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry041_fixes{{
    {.at = 23, .read = "V", .printed = "U"},
    {.at = 27, .read = "V", .printed = "U"},
    {.at = 170, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry042{{
    {.page = 22, .box = {.left = 14, .bottom = 538, .right = 196, .top = 539}},
    {.page = 22,
     .box = {.left = 15, .bottom = 523, .right = 196, .top = 524},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 16, .bottom = 444, .right = 196, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry042_fixes{{
    {.at = 22, .read = "(jV", .printed = "GU"},
    {.at = 83, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry043{{
    {.page = 22, .box = {.left = 14, .bottom = 278, .right = 196, .top = 279}},
    {.page = 22,
     .box = {.left = 15, .bottom = 263, .right = 196, .top = 264},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 15, .bottom = 144, .right = 196, .top = 250},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 5> steam_entry043_fixes{{
    {.at = 21, .read = "", .printed = " "},
    {.at = 24, .read = "I", .printed = "T"},
    {.at = 275, .read = " ", .printed = ""},
    {.at = 372, .read = "", .printed = "\"I"},
    {.at = 373, .read = "T", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry044{{
    {.page = 22, .box = {.left = 198, .bottom = 539, .right = 392, .top = 540}},
    {.page = 22,
     .box = {.left = 199, .bottom = 523, .right = 392, .top = 524},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 199, .bottom = 348, .right = 392, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry044_fixes{{
    {.at = 187, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry045{{
    {.page = 22, .box = {.left = 197, .bottom = 326, .right = 392, .top = 327}},
    {.page = 22,
     .box = {.left = 198, .bottom = 311, .right = 392, .top = 312},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 198, .bottom = 70, .right = 392, .top = 298},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry045_fixes{{
    {.at = 74, .read = " ", .printed = ""},
    {.at = 359, .read = "", .printed = "-"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry046{{
    {.page = 22, .box = {.left = 408, .bottom = 538, .right = 582, .top = 539}},
    {.page = 22,
     .box = {.left = 409, .bottom = 523, .right = 582, .top = 524},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 410, .bottom = 444, .right = 582, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry046_fixes{{
    {.at = 32, .read = "orr", .printed = "OTE"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry047{{
    {.page = 22, .box = {.left = 409, .bottom = 420, .right = 582, .top = 421}},
    {.page = 22,
     .box = {.left = 410, .bottom = 406, .right = 582, .top = 407},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 410, .bottom = 116, .right = 582, .top = 393},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry047_fixes{{
    {.at = 427, .read = "", .printed = " "},
    {.at = 924, .read = " ", .printed = ""},
    {.at = 929, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry048{{
    {.page = 22, .box = {.left = 591, .bottom = 539, .right = 780, .top = 540}},
    {.page = 22,
     .box = {.left = 592, .bottom = 524, .right = 780, .top = 525},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 593, .bottom = 140, .right = 780, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry048_fixes{{
    {.at = 1029, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry049{{
    {.page = 23, .box = {.left = 17, .bottom = 538, .right = 196, .top = 539}},
    {.page = 23,
     .box = {.left = 18, .bottom = 523, .right = 196, .top = 524},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 18, .bottom = 486, .right = 196, .top = 510},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 15, .bottom = 77, .right = 196, .top = 327},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry049_fixes{{
    {.at = 908, .read = "", .printed = "i"},
    {.at = 909, .read = "IJ", .printed = "l"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry050{{
    {.page = 23, .box = {.left = 200, .bottom = 537, .right = 392, .top = 538}},
    {.page = 23,
     .box = {.left = 202, .bottom = 522, .right = 392, .top = 523},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 200, .bottom = 264, .right = 392, .top = 509},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry050_fixes{{
    {.at = 23, .read = "Q", .printed = "G"},
    {.at = 192, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry051{{
    {.page = 23, .box = {.left = 198, .bottom = 242, .right = 392, .top = 243}},
    {.page = 23,
     .box = {.left = 199, .bottom = 228, .right = 392, .top = 229},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 199, .bottom = 169, .right = 392, .top = 214},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry051_fixes{{
    {.at = 23, .read = "V", .printed = "U"},
    {.at = 32, .read = "QQ", .printed = "GG"},
    {.at = 41, .read = "s", .printed = "S"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry052{{
    {.page = 23, .box = {.left = 409, .bottom = 534, .right = 582, .top = 535}},
    {.page = 23,
     .box = {.left = 411, .bottom = 519, .right = 582, .top = 520},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 410, .bottom = 189, .right = 582, .top = 506},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry052_fixes{{
    {.at = 23, .read = "Q", .printed = "G"},
    {.at = 56, .read = "", .printed = " "},
    {.at = 416, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry053{{
    {.page = 23, .box = {.left = 408, .bottom = 166, .right = 582, .top = 167}},
    {.page = 23,
     .box = {.left = 409, .bottom = 151, .right = 582, .top = 152},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 409, .bottom = 22, .right = 582, .top = 139},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry053_fixes{{
    {.at = 23, .read = "on", .printed = "OTE"},
    {.at = 162, .read = "", .printed = "-"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry054{{
    {.page = 23, .box = {.left = 592, .bottom = 533, .right = 780, .top = 534}},
    {.page = 23,
     .box = {.left = 593, .bottom = 518, .right = 780, .top = 519},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 593, .bottom = 233, .right = 780, .top = 506},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry054_fixes{{
    {.at = 488, .read = "~", .printed = "e"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry055{{
    {.page = 24, .box = {.left = 19, .bottom = 536, .right = 196, .top = 537}},
    {.page = 24,
     .box = {.left = 21, .bottom = 521, .right = 196, .top = 522},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 20, .bottom = 340, .right = 196, .top = 507},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry055_fixes{{
    {.at = 32, .read = "V", .printed = "U"},
    {.at = 489, .read = "", .printed = "-"},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry056{{
    {.page = 24, .box = {.left = 19, .bottom = 318, .right = 196, .top = 319}},
    {.page = 24,
     .box = {.left = 20, .bottom = 303, .right = 196, .top = 304},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 19, .bottom = 128, .right = 196, .top = 290},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 203, .bottom = 410, .right = 392, .top = 538},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 4> steam_entry056_fixes{{
    {.at = 21, .read = "mo", .printed = "ERO"},
    {.at = 24, .read = "s", .printed = "S"},
    {.at = 835, .read = ".", .printed = ","},
    {.at = 963, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry057{{
    {.page = 24, .box = {.left = 202, .bottom = 388, .right = 392, .top = 389}},
    {.page = 24,
     .box = {.left = 203, .bottom = 373, .right = 392, .top = 374},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 203, .bottom = 214, .right = 392, .top = 360},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry057_fixes{{
    {.at = 28, .read = "", .printed = "'"},
    {.at = 132, .read = "", .printed = " "},
    {.at = 175, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry058{{
    {.page = 24, .box = {.left = 202, .bottom = 193, .right = 392, .top = 194}},
    {.page = 24,
     .box = {.left = 203, .bottom = 178, .right = 392, .top = 179},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 202, .bottom = 48, .right = 392, .top = 164},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 411, .bottom = 354, .right = 582, .top = 539},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry059{{
    {.page = 24, .box = {.left = 410, .bottom = 332, .right = 582, .top = 333}},
    {.page = 24,
     .box = {.left = 412, .bottom = 318, .right = 582, .top = 319},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 411, .bottom = 55, .right = 582, .top = 304},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry059_fixes{{
    {.at = 22, .read = "Ci", .printed = "G"},
    {.at = 706, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry060{{
    {.page = 24, .box = {.left = 593, .bottom = 536, .right = 780, .top = 537}},
    {.page = 24,
     .box = {.left = 595, .bottom = 521, .right = 780, .top = 522},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 594, .bottom = 451, .right = 780, .top = 508},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 595, .bottom = 242, .right = 780, .top = 293},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry061{{
    {.page = 24, .box = {.left = 594, .bottom = 220, .right = 780, .top = 221}},
    {.page = 24,
     .box = {.left = 595, .bottom = 205, .right = 780, .top = 206},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 595, .bottom = 65, .right = 780, .top = 192},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 19, .bottom = 444, .right = 196, .top = 539},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 4> steam_entry061_fixes{{
    {.at = 23, .read = "vl", .printed = "UI"},
    {.at = 364, .read = "", .printed = " "},
    {.at = 542, .read = "", .printed = " "},
    {.at = 603, .read = "o", .printed = "O"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry062{{
    {.page = 25, .box = {.left = 17, .bottom = 278, .right = 196, .top = 279}},
    {.page = 25,
     .box = {.left = 18, .bottom = 263, .right = 196, .top = 264},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 18, .bottom = 133, .right = 196, .top = 250},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry062_fixes{{
    {.at = 216, .read = "o", .printed = "O"},
    {.at = 326, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry063{{
    {.page = 25, .box = {.left = 201, .bottom = 535, .right = 392, .top = 536}},
    {.page = 25,
     .box = {.left = 202, .bottom = 521, .right = 392, .top = 522},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 202, .bottom = 351, .right = 392, .top = 508},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry063_fixes{{
    {.at = 31, .read = "Ci", .printed = "G"},
    {.at = 505, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry064{{
    {.page = 25, .box = {.left = 201, .bottom = 329, .right = 392, .top = 330}},
    {.page = 25,
     .box = {.left = 202, .bottom = 314, .right = 392, .top = 315},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 201, .bottom = 67, .right = 392, .top = 301},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 413, .bottom = 424, .right = 582, .top = 541},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry065{{
    {.page = 25, .box = {.left = 411, .bottom = 402, .right = 582, .top = 403}},
    {.page = 25,
     .box = {.left = 412, .bottom = 387, .right = 582, .top = 388},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 2> steam_entry065_art{{
    {.page = 25,
     .offset = 18110020,
     .length = 662442,
     .image = {.width = 3250,
               .height = 2452,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 1700, .top = 885, .width = 755, .height = 850}},
    {.page = 25,
     .offset = 18110020,
     .length = 662442,
     .image = {.width = 3250,
               .height = 2452,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 1812, .top = 1636, .width = 658, .height = 369}},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry066{{
    {.page = 25, .box = {.left = 594, .bottom = 538, .right = 780, .top = 539}},
    {.page = 25,
     .box = {.left = 596, .bottom = 523, .right = 780, .top = 524},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 596, .bottom = 253, .right = 780, .top = 509},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 16> steam_entry067{{
    {.page = 25, .box = {.left = 594, .bottom = 232, .right = 780, .top = 233}},
    {.page = 25,
     .box = {.left = 599, .bottom = 217, .right = 780, .top = 218},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 602, .bottom = 203, .right = 780, .top = 204},
     .begins_paragraph = true},
    {.page = 25, .box = {.left = 603, .bottom = 192, .right = 780, .top = 193}},
    {.page = 25, .box = {.left = 605, .bottom = 181, .right = 780, .top = 182}},
    {.page = 25, .box = {.left = 607, .bottom = 170, .right = 780, .top = 171}},
    {.page = 25, .box = {.left = 608, .bottom = 159, .right = 780, .top = 160}},
    {.page = 25, .box = {.left = 609, .bottom = 148, .right = 780, .top = 149}},
    {.page = 25, .box = {.left = 611, .bottom = 137, .right = 780, .top = 138}},
    {.page = 25,
     .box = {.left = 613, .bottom = 120, .right = 780, .top = 121},
     .begins_paragraph = true},
    {.page = 25, .box = {.left = 615, .bottom = 109, .right = 780, .top = 110}},
    {.page = 25, .box = {.left = 595, .bottom = 94, .right = 780, .top = 95}},
    {.page = 25, .box = {.left = 596, .bottom = 87, .right = 780, .top = 88}},
    {.page = 25, .box = {.left = 596, .bottom = 76, .right = 780, .top = 77}},
    {.page = 25, .box = {.left = 595, .bottom = 65, .right = 780, .top = 66}},
    {.page = 25, .box = {.left = 595, .bottom = 54, .right = 780, .top = 55}},
}};
constexpr std::array<journal_text_fix, 2> steam_entry067_fixes{{
    {.at = 25, .read = "J<", .printed = "K"},
    {.at = 349, .read = "~ ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry068{{
    {.page = 26, .box = {.left = 16, .bottom = 538, .right = 196, .top = 539}},
    {.page = 26,
     .box = {.left = 17, .bottom = 523, .right = 196, .top = 524},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 15, .bottom = 88, .right = 196, .top = 510},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 4> steam_entry068_fixes{{
    {.at = 21, .read = "Q", .printed = "G"},
    {.at = 29, .read = "ls", .printed = "IS"},
    {.at = 32, .read = "", .printed = "'"},
    {.at = 986, .read = "I", .printed = "l"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry069{{
    {.page = 26, .box = {.left = 199, .bottom = 538, .right = 392, .top = 539}},
    {.page = 26,
     .box = {.left = 200, .bottom = 523, .right = 392, .top = 524},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 200, .bottom = 403, .right = 392, .top = 510},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry069_fixes{{
    {.at = 148, .read = "1", .printed = "I"},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry070{{
    {.page = 26, .box = {.left = 198, .bottom = 381, .right = 392, .top = 382}},
    {.page = 26,
     .box = {.left = 199, .bottom = 366, .right = 392, .top = 367},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 198, .bottom = 32, .right = 392, .top = 353},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 413, .bottom = 217, .right = 582, .top = 539},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 5> steam_entry070_fixes{{
    {.at = 23, .read = "V", .printed = "U"},
    {.at = 28, .read = "V", .printed = "U"},
    {.at = 1076, .read = "'", .printed = ""},
    {.at = 1600, .read = "1", .printed = "I"},
    {.at = 1720, .read = "e", .printed = "c"},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry071{{
    {.page = 26, .box = {.left = 412, .bottom = 195, .right = 582, .top = 196}},
    {.page = 26,
     .box = {.left = 413, .bottom = 180, .right = 582, .top = 181},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 413, .bottom = 40, .right = 582, .top = 167},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 597, .bottom = 487, .right = 780, .top = 539},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry072{{
    {.page = 26, .box = {.left = 595, .bottom = 323, .right = 780, .top = 324}},
    {.page = 26,
     .box = {.left = 595, .bottom = 308, .right = 780, .top = 309},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 596, .bottom = 189, .right = 780, .top = 295},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry072_fixes{{
    {.at = 20, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 5> steam_entry073{{
    {.page = 27, .box = {.left = 14, .bottom = 537, .right = 196, .top = 538}},
    {.page = 27,
     .box = {.left = 16, .bottom = 522, .right = 196, .top = 523},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 16, .bottom = 475, .right = 196, .top = 509},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 14, .bottom = 60, .right = 196, .top = 305},
     .begins_paragraph = true},
    {.page = 27, .box = {.left = 199, .bottom = 423, .right = 392, .top = 540}},
}};
constexpr std::array<journal_text_fix, 4> steam_entry073_fixes{{
    {.at = 231, .read = "", .printed = ","},
    {.at = 262, .read = " '", .printed = ""},
    {.at = 1036, .read = "", .printed = " "},
    {.at = 1070, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry074{{
    {.page = 27, .box = {.left = 197, .bottom = 401, .right = 392, .top = 402}},
    {.page = 27,
     .box = {.left = 198, .bottom = 386, .right = 392, .top = 387},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 198, .bottom = 127, .right = 392, .top = 373},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry074_fixes{{
    {.at = 31, .read = "V", .printed = "U"},
    {.at = 102, .read = "m", .printed = "rn"},
    {.at = 414, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry075{{
    {.page = 27, .box = {.left = 196, .bottom = 105, .right = 392, .top = 106}},
    {.page = 27,
     .box = {.left = 197, .bottom = 91, .right = 392, .top = 92},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 197, .bottom = 21, .right = 392, .top = 77},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 413, .bottom = 493, .right = 582, .top = 538},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 6> steam_entry075_fixes{{
    {.at = 23, .read = "vr", .printed = "YI"},
    {.at = 26, .read = "q", .printed = "G"},
    {.at = 28, .read = "(j", .printed = "G"},
    {.at = 35, .read = "s", .printed = "S"},
    {.at = 422, .read = " ", .printed = ""},
    {.at = 427, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry076{{
    {.page = 27, .box = {.left = 412, .bottom = 470, .right = 582, .top = 471}},
    {.page = 27,
     .box = {.left = 413, .bottom = 455, .right = 582, .top = 456},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 412, .bottom = 288, .right = 582, .top = 443},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry076_fixes{{
    {.at = 27, .read = " ", .printed = ""},
    {.at = 31, .read = "I", .printed = "E"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry077{{
    {.page = 27, .box = {.left = 412, .bottom = 266, .right = 582, .top = 267}},
    {.page = 27,
     .box = {.left = 412, .bottom = 251, .right = 582, .top = 252},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 412, .bottom = 22, .right = 582, .top = 238},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> steam_entry077_fixes{{
    {.at = 42, .read = "Ci", .printed = "G"},
    {.at = 735, .read = "W", .printed = "w"},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry078{{
    {.page = 27, .box = {.left = 595, .bottom = 533, .right = 780, .top = 534}},
    {.page = 27,
     .box = {.left = 596, .bottom = 518, .right = 780, .top = 519},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 595, .bottom = 152, .right = 780, .top = 506},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> steam_entry078_fixes{{
    {.at = 1199, .read = "_", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry079{{
    {.page = 28, .box = {.left = 16, .bottom = 535, .right = 196, .top = 536}},
    {.page = 28,
     .box = {.left = 17, .bottom = 520, .right = 196, .top = 521},
     .begins_paragraph = true},
    {.page = 28,
     .box = {.left = 17, .bottom = 412, .right = 196, .top = 507},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry080{{
    {.page = 28, .box = {.left = 15, .bottom = 390, .right = 196, .top = 391}},
    {.page = 28,
     .box = {.left = 17, .bottom = 375, .right = 196, .top = 376},
     .begins_paragraph = true},
    {.page = 28,
     .box = {.left = 16, .bottom = 245, .right = 196, .top = 362},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry081{{
    {.page = 28, .box = {.left = 199, .bottom = 535, .right = 392, .top = 536}},
    {.page = 28,
     .box = {.left = 200, .bottom = 520, .right = 392, .top = 521},
     .begins_paragraph = true},
    {.page = 28,
     .box = {.left = 199, .bottom = 350, .right = 392, .top = 507},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 5> steam_entry081_fixes{{
    {.at = 29, .read = "Ci", .printed = "G"},
    {.at = 380, .read = " ", .printed = ""},
    {.at = 385, .read = " ", .printed = ""},
    {.at = 482, .read = " ", .printed = ""},
    {.at = 487, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry082{{
    {.page = 28, .box = {.left = 198, .bottom = 328, .right = 392, .top = 329}},
    {.page = 28,
     .box = {.left = 199, .bottom = 313, .right = 392, .top = 314},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> steam_entry082_fixes{{
    {.at = 26, .read = "V", .printed = "U"},
    {.at = 36, .read = "V", .printed = "U"},
    {.at = 38, .read = "Ci", .printed = "G"},
}};
constexpr std::array<journal_fragment, 1> steam_entry082_art{{
    {.page = 28,
     .offset = 20514179,
     .length = 447835,
     .image = {.width = 3246,
               .height = 2445,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 773, .top = 1204, .width = 754, .height = 760}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry083{{
    {.page = 28, .box = {.left = 411, .bottom = 533, .right = 582, .top = 534}},
    {.page = 28,
     .box = {.left = 412, .bottom = 518, .right = 582, .top = 519},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 2> steam_entry083_art{{
    {.page = 28,
     .offset = 20514179,
     .length = 447835,
     .image = {.width = 3246,
               .height = 2445,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 2050, .top = 395, .width = 810, .height = 915}},
    {.page = 28,
     .offset = 20514179,
     .length = 447835,
     .image = {.width = 3246,
               .height = 2445,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 2030, .top = 1310, .width = 620, .height = 335}},
}};

// The GOG release: the same booklet, scanned again, line for line the one the
// Steam release's document has. Each printed page is a stream of its own, a
// `/DCTDecode` gray image of about 360 by 559 samples, and no page has text
// under it. The rectangles are the Steam release's boxes carried across by the
// two scans' own register, page by page, and settled on the ink.
//
// At that size a letter is four samples high and an engine reads a third of
// them wrong as the scan stands, so this build enlarges a piece three times
// before an engine sees it (`journal_image::enlarged`), and what the pinned
// engines still misread, one in twenty-five, is in
// journal_facts_savage_fixes.cpp.
//
// Every heading, every title and every paragraph is a piece, and entry 67's
// lines are a piece each, as in the Steam release's rows and for its reason. In
// entry 21 the paragraph that opens with dots is two pieces, its first line from
// the first word on and the rest, because an engine passes over the line whole.

/// A printed page's stream: the PDF's page, where the stream's data starts,
/// `/Length`, and its samples across and down.
struct gog_scan {
  std::uint16_t page{};
  std::uint64_t at{};
  std::uint32_t bytes{};
  std::uint32_t width{};
  std::uint32_t height{};
};

constexpr std::array<gog_scan, 26> gog_scans{{
    {.page = 13,
     .at = 829786,
     .bytes = 31236,
     .width = 360,
     .height = 559},  // 0
    {.page = 14,
     .at = 939067,
     .bytes = 37426,
     .width = 360,
     .height = 559},  // 1
    {.page = 14,
     .at = 901521,
     .bytes = 35780,
     .width = 356,
     .height = 559},  // 2
    {.page = 15,
     .at = 997025,
     .bytes = 34163,
     .width = 360,
     .height = 559},  // 3
    {.page = 16,
     .at = 1033647,
     .bytes = 37458,
     .width = 359,
     .height = 559},  // 4
    {.page = 17,
     .at = 1133552,
     .bytes = 34661,
     .width = 350,
     .height = 560},  // 5
    {.page = 17,
     .at = 1091431,
     .bytes = 40262,
     .width = 360,
     .height = 560},  // 6
    {.page = 18,
     .at = 1212268,
     .bytes = 38026,
     .width = 361,
     .height = 559},  // 7
    {.page = 18,
     .at = 1170648,
     .bytes = 39852,
     .width = 362,
     .height = 560},  // 8
    {.page = 19,
     .at = 1287500,
     .bytes = 38581,
     .width = 361,
     .height = 559},  // 9
    {.page = 19,
     .at = 1252795,
     .bytes = 32937,
     .width = 361,
     .height = 559},  // 10
    {.page = 20,
     .at = 1359512,
     .bytes = 35850,
     .width = 361,
     .height = 559},  // 11
    {.page = 20,
     .at = 1328584,
     .bytes = 29160,
     .width = 359,
     .height = 559},  // 12
    {.page = 21,
     .at = 1434013,
     .bytes = 33460,
     .width = 359,
     .height = 559},  // 13
    {.page = 21,
     .at = 1397866,
     .bytes = 34379,
     .width = 360,
     .height = 559},  // 14
    {.page = 22,
     .at = 1507460,
     .bytes = 31369,
     .width = 359,
     .height = 559},  // 15
    {.page = 22,
     .at = 1470002,
     .bytes = 35690,
     .width = 360,
     .height = 559},  // 16
    {.page = 23,
     .at = 1573984,
     .bytes = 37283,
     .width = 361,
     .height = 559},  // 17
    {.page = 23,
     .at = 1541253,
     .bytes = 30963,
     .width = 361,
     .height = 559},  // 18
    {.page = 24,
     .at = 1651831,
     .bytes = 34551,
     .width = 361,
     .height = 559},  // 19
    {.page = 24,
     .at = 1613790,
     .bytes = 36337,
     .width = 361,
     .height = 559},  // 20
    {.page = 25,
     .at = 1728504,
     .bytes = 32324,
     .width = 355,
     .height = 559},  // 21
    {.page = 25,
     .at = 1688898,
     .bytes = 37914,
     .width = 361,
     .height = 559},  // 22
    {.page = 26,
     .at = 1790816,
     .bytes = 35615,
     .width = 361,
     .height = 559},  // 23
    {.page = 26,
     .at = 1763268,
     .bytes = 25780,
     .width = 361,
     .height = 559},  // 24
    {.page = 27,
     .at = 1851382,
     .bytes = 11339,
     .width = 361,
     .height = 559},  // 25
}};

/// One rectangle of a scan, by its edges.
constexpr journal_fragment gog_art(std::size_t scan, std::uint32_t left,
                                   std::uint32_t top, std::uint32_t right,
                                   std::uint32_t bottom) {
  const gog_scan& from = gog_scans.at(scan);
  return {.page = from.page,
          .offset = from.at,
          .length = from.bytes,
          .image = {.width = from.width,
                    .height = from.height,
                    .bits_per_component = 8,
                    .components = 1,
                    .filter = journal_filter::dct},
          .region = {.left = left,
                     .top = top,
                     .width = right - left,
                     .height = bottom - top}};
}

/// The same, for a piece an engine reads.
constexpr journal_fragment gog_piece(std::size_t scan, std::uint32_t left,
                                     std::uint32_t top, std::uint32_t right,
                                     std::uint32_t bottom,
                                     bool begins_paragraph = false,
                                     bool capitals = false) {
  journal_fragment piece = gog_art(scan, left, top, right, bottom);
  piece.image.enlarged = 3;
  piece.begins_paragraph = begins_paragraph;
  piece.one_paragraph = true;
  piece.capitals = capitals;
  return piece;
}

constexpr std::array<journal_fragment, 2> gog_entry001{{
    gog_piece(0, 6, 85, 105, 101, false, true),
    gog_piece(0, 7, 99, 156, 115, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry001_art{{
    gog_art(0, 11, 120, 167, 336),
}};
constexpr std::array<journal_fragment, 4> gog_entry002{{
    gog_piece(0, 6, 353, 106, 369, false, true),
    gog_piece(0, 7, 367, 65, 383, true, true),
    gog_piece(0, 8, 380, 164, 428, true),
    gog_piece(0, 8, 428, 158, 454, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry003{{
    gog_piece(0, 180, 84, 279, 100, false, true),
    gog_piece(0, 180, 98, 331, 115, true, true),
    gog_piece(0, 181, 111, 342, 201, true),
    gog_piece(0, 181, 201, 339, 260, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry004{{
    gog_piece(0, 180, 265, 280, 281, false, true),
    gog_piece(0, 181, 279, 285, 295, true, true),
    gog_piece(0, 181, 292, 343, 361, true),
    gog_piece(0, 181, 361, 341, 429, true),
    gog_piece(0, 181, 429, 345, 509, true),
    gog_piece(0, 182, 508, 338, 535, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry005{{
    gog_piece(1, 11, 41, 111, 57, false, true),
    gog_piece(1, 13, 55, 129, 71, true, true),
    gog_piece(1, 13, 69, 163, 96, true),
    gog_piece(1, 12, 96, 167, 165, true),
    gog_piece(1, 12, 165, 171, 254, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry006{{
    gog_piece(1, 12, 259, 112, 275, false, true),
    gog_piece(1, 13, 273, 123, 289, true, true),
    gog_piece(1, 13, 287, 173, 356, true),
    gog_piece(1, 12, 356, 170, 403, true),
    gog_piece(1, 12, 403, 173, 462, true),
    gog_piece(1, 13, 461, 175, 519, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry007{{
    gog_piece(1, 185, 41, 285, 57, false, true),
    gog_piece(1, 186, 55, 275, 71, true, true),
    gog_piece(1, 186, 69, 349, 138, true),
    gog_piece(1, 186, 137, 348, 196, true),
    gog_piece(1, 186, 196, 338, 223, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry008{{
    gog_piece(1, 185, 227, 285, 243, false, true),
    gog_piece(1, 186, 241, 314, 257, true, true),
    gog_piece(1, 186, 255, 347, 282, true),
    gog_piece(1, 186, 282, 349, 351, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry009{{
    gog_piece(1, 186, 355, 285, 371, false, true),
    gog_piece(1, 187, 369, 274, 385, true, true),
    gog_piece(1, 186, 383, 346, 483, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry010{{
    gog_piece(2, 4, 40, 110, 56, false, true),
    gog_piece(2, 4, 54, 82, 70, true, true),
    gog_piece(2, 6, 67, 161, 136, true),
    gog_piece(2, 5, 273, 168, 341, true),
    gog_piece(2, 6, 341, 168, 389, true),
    gog_piece(2, 6, 389, 169, 447, true),
    gog_piece(2, 179, 37, 342, 127, true),
}};
constexpr std::array<journal_fragment, 9> gog_entry011{{
    gog_piece(2, 178, 132, 282, 148, false, true),
    gog_piece(2, 179, 146, 293, 162, true, true),
    gog_piece(2, 180, 160, 235, 176, true),
    gog_piece(2, 180, 172, 342, 209, true),
    gog_piece(2, 180, 209, 337, 257, true),
    gog_piece(2, 179, 257, 343, 315, true),
    gog_piece(2, 180, 315, 337, 394, true),
    gog_piece(2, 180, 394, 337, 431, true),
    gog_piece(2, 209, 431, 342, 447, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry012{{
    gog_piece(2, 178, 455, 283, 471, false, true),
    gog_piece(2, 179, 469, 286, 485, true, true),
    gog_piece(2, 179, 482, 339, 530, true),
    gog_piece(3, 12, 36, 174, 62, true),
    gog_piece(3, 12, 62, 151, 99, true),
    gog_piece(3, 11, 100, 173, 168, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry013{{
    gog_piece(3, 10, 174, 115, 189, false, true),
    gog_piece(3, 12, 188, 116, 203, true, true),
    gog_piece(3, 12, 201, 158, 238, true),
    gog_piece(3, 12, 238, 172, 296, true),
    gog_piece(3, 11, 297, 175, 365, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry014{{
    gog_piece(3, 10, 370, 115, 386, false, true),
    gog_piece(3, 11, 384, 87, 400, true, true),
    gog_piece(3, 12, 397, 174, 434, true),
    gog_piece(3, 11, 435, 170, 471, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry015{{
    gog_piece(3, 184, 38, 288, 54, false, true),
    gog_piece(3, 185, 52, 280, 68, true, true),
    gog_piece(3, 185, 66, 348, 144, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry016{{
    gog_piece(3, 183, 150, 288, 166, false, true),
    gog_piece(3, 184, 164, 327, 180, true, true),
    gog_piece(3, 185, 177, 342, 256, true),
    gog_piece(3, 185, 257, 338, 304, true),
    gog_piece(3, 185, 304, 337, 341, true),
    gog_piece(3, 185, 341, 343, 389, true),
    gog_piece(3, 184, 389, 347, 446, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry017{{
    gog_piece(4, 8, 36, 114, 52, false, true),
    gog_piece(4, 9, 50, 116, 67, true, true),
    gog_piece(4, 10, 64, 166, 122, true),
    gog_piece(4, 9, 122, 170, 191, true),
    gog_piece(4, 9, 191, 173, 302, true),
    gog_piece(4, 10, 302, 171, 360, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry018{{
    gog_piece(4, 8, 365, 113, 381, false, true),
    gog_piece(4, 9, 379, 91, 395, true, true),
    gog_piece(4, 10, 392, 168, 461, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry019{{
    gog_piece(4, 185, 36, 290, 52, false, true),
    gog_piece(4, 183, 50, 259, 66, true, true),
    gog_piece(4, 183, 63, 346, 100, true),
    gog_piece(4, 183, 101, 342, 138, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry020{{
    gog_piece(4, 182, 143, 287, 159, false, true),
    gog_piece(4, 183, 157, 288, 174, true, true),
    gog_piece(4, 183, 170, 345, 218, true),
    gog_piece(4, 183, 218, 347, 277, true),
    gog_piece(4, 183, 276, 345, 314, true),
    gog_piece(4, 183, 314, 344, 372, true),
    gog_piece(4, 183, 372, 346, 409, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry021{{
    gog_piece(4, 182, 414, 286, 430, false, true),
    gog_piece(4, 183, 428, 256, 444, true, true),
    gog_piece(4, 183, 441, 345, 478, true),
    gog_piece(4, 199, 477, 345, 496, true),
    gog_piece(4, 183, 489, 344, 536),
}};
constexpr std::array<journal_fragment, 15> gog_entry022{{
    gog_piece(5, 7, 35, 113, 51, false, true),
    gog_piece(5, 9, 49, 93, 65, true, true),
    gog_piece(5, 9, 62, 170, 121, true),
    gog_piece(5, 9, 121, 166, 190, true),
    gog_piece(5, 10, 189, 167, 227, true),
    gog_piece(5, 9, 227, 165, 306, true),
    gog_piece(5, 10, 306, 174, 354, true),
    gog_piece(5, 11, 353, 166, 380, true),
    gog_piece(5, 10, 380, 160, 407, true),
    gog_piece(5, 11, 407, 147, 423, true),
    gog_piece(5, 11, 423, 173, 460, true),
    gog_piece(5, 11, 460, 165, 487, true),
    gog_piece(5, 11, 486, 166, 534, true),
    gog_piece(5, 183, 32, 345, 112, true),
    gog_piece(5, 183, 248, 342, 285, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry023{{
    gog_piece(5, 182, 290, 287, 307, false, true),
    gog_piece(5, 184, 304, 303, 320, true, true),
    gog_piece(5, 184, 317, 344, 365, true),
    gog_piece(5, 184, 365, 345, 444, true),
    gog_piece(6, 6, 32, 170, 112, true),
    gog_piece(6, 7, 112, 159, 160, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry024{{
    gog_piece(6, 7, 301, 112, 317, false, true),
    gog_piece(6, 8, 315, 77, 331, true, true),
    gog_piece(6, 8, 328, 170, 387, true),
    gog_piece(6, 8, 386, 171, 456, true),
    gog_piece(6, 8, 455, 170, 503, true),
    gog_piece(6, 180, 31, 339, 80),
    gog_piece(6, 180, 79, 342, 180, true),
    gog_piece(6, 181, 179, 343, 207, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry025{{
    gog_piece(6, 180, 211, 285, 227, false, true),
    gog_piece(6, 181, 225, 295, 241, true, true),
    gog_piece(6, 181, 238, 344, 287, true),
    gog_piece(6, 181, 286, 341, 366, true),
    gog_piece(6, 181, 365, 345, 487, true),
    gog_piece(6, 182, 486, 341, 524, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry026{{
    gog_piece(7, 11, 38, 116, 54, false, true),
    gog_piece(7, 12, 52, 95, 68, true, true),
    gog_piece(7, 12, 65, 172, 102, true),
    gog_piece(7, 12, 103, 174, 129, true),
    gog_piece(7, 12, 130, 174, 188, true),
    gog_piece(7, 12, 188, 168, 246, true),
    gog_piece(7, 12, 246, 173, 283, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry027{{
    gog_piece(7, 10, 288, 116, 304, false, true),
    gog_piece(7, 11, 303, 133, 319, true, true),
    gog_piece(7, 12, 316, 174, 384, true),
    gog_piece(7, 12, 384, 175, 473, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry028{{
    gog_piece(7, 184, 38, 290, 54, false, true),
    gog_piece(7, 185, 52, 307, 68, true, true),
    gog_piece(7, 186, 65, 346, 144, true),
    gog_piece(7, 185, 144, 349, 212, true),
    gog_piece(7, 186, 211, 342, 238, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry029{{
    gog_piece(7, 184, 243, 289, 259, false, true),
    gog_piece(7, 185, 257, 270, 273, true, true),
    gog_piece(7, 185, 270, 348, 317, true),
    gog_piece(7, 185, 316, 349, 395, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry030{{
    gog_piece(7, 184, 400, 289, 415, false, true),
    gog_piece(7, 185, 414, 234, 430, true, true),
    gog_piece(7, 185, 427, 348, 474, true),
    gog_piece(7, 185, 473, 346, 520, true),
    gog_piece(8, 8, 36, 171, 85),
    gog_piece(8, 9, 84, 172, 133, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry031{{
    gog_piece(8, 7, 137, 112, 154, false, true),
    gog_piece(8, 9, 151, 92, 168, true, true),
    gog_piece(8, 9, 165, 172, 192, true),
    gog_piece(8, 9, 191, 166, 240, true),
    gog_piece(8, 9, 239, 169, 277, true),
}};
constexpr std::array<journal_fragment, 9> gog_entry032{{
    gog_piece(8, 8, 282, 113, 298, false, true),
    gog_piece(8, 9, 296, 96, 312, true, true),
    gog_piece(8, 9, 309, 171, 336, true),
    gog_piece(8, 10, 336, 119, 352, true),
    gog_piece(8, 10, 352, 168, 410, true),
    gog_piece(8, 9, 410, 173, 458, true),
    gog_piece(8, 10, 457, 172, 516, true),
    gog_piece(8, 182, 36, 345, 84, true),
    gog_piece(8, 182, 84, 249, 100, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry033{{
    gog_piece(8, 181, 105, 286, 121, false, true),
    gog_piece(8, 182, 119, 266, 135, true, true),
    gog_piece(8, 182, 132, 344, 191, true),
    gog_piece(8, 182, 191, 344, 260, true),
    gog_piece(8, 183, 260, 344, 297, true),
}};
constexpr std::array<journal_fragment, 18> gog_entry034{{
    gog_piece(8, 182, 302, 287, 318, false, true),
    gog_piece(8, 183, 316, 225, 332, true, true),
    gog_piece(8, 183, 329, 346, 377, true),
    gog_piece(8, 183, 377, 345, 456, true),
    gog_piece(8, 183, 456, 345, 545, true),
    gog_piece(9, 9, 37, 155, 65, true),
    gog_piece(9, 9, 64, 172, 123, true),
    gog_piece(9, 9, 123, 171, 192, true),
    gog_piece(9, 9, 191, 171, 250, true),
    gog_piece(9, 9, 249, 171, 298, true),
    gog_piece(9, 10, 297, 172, 356, true),
    gog_piece(9, 10, 355, 172, 414, true),
    gog_piece(9, 10, 413, 173, 524, true),
    gog_piece(9, 182, 36, 343, 85, true),
    gog_piece(9, 183, 221, 344, 279, true),
    gog_piece(9, 183, 279, 342, 327, true),
    gog_piece(9, 183, 326, 346, 416, true),
    gog_piece(9, 183, 416, 345, 485, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry035{{
    gog_piece(10, 9, 46, 114, 61, false, true),
    gog_piece(10, 11, 59, 103, 75, true, true),
    gog_piece(10, 11, 73, 171, 110, true),
    gog_piece(10, 11, 110, 172, 168, true),
    gog_piece(10, 11, 168, 168, 205, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry036{{
    gog_piece(10, 9, 211, 114, 226, false, true),
    gog_piece(10, 11, 225, 89, 241, true, true),
    gog_piece(10, 11, 238, 157, 264, true),
    gog_piece(10, 11, 265, 55, 280, true),
    gog_piece(10, 11, 278, 173, 357, true),
    gog_piece(10, 11, 357, 174, 404, true),
    gog_piece(10, 11, 404, 119, 420, true),
    gog_piece(10, 30, 421, 63, 436, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry037{{
    gog_piece(10, 183, 45, 288, 61, false, true),
    gog_piece(10, 184, 60, 301, 75, true, true),
    gog_piece(10, 184, 73, 347, 109, true),
    gog_piece(10, 184, 110, 342, 136, true),
    gog_piece(10, 184, 137, 340, 194, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry038{{
    gog_piece(10, 183, 200, 288, 216, false, true),
    gog_piece(10, 184, 214, 280, 230, true, true),
    gog_piece(10, 184, 227, 344, 275, true),
    gog_piece(10, 184, 275, 345, 333, true),
    gog_piece(10, 184, 333, 346, 422, true),
    gog_piece(10, 185, 422, 346, 480, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry039{{
    gog_piece(11, 9, 41, 114, 56, false, true),
    gog_piece(11, 10, 55, 122, 71, true, true),
    gog_piece(11, 10, 68, 172, 137, true),
    gog_piece(11, 10, 137, 172, 195, true),
    gog_piece(11, 11, 196, 173, 253, true),
    gog_piece(11, 11, 254, 170, 312, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry040{{
    gog_piece(11, 9, 317, 114, 332, false, true),
    gog_piece(11, 9, 331, 87, 347, true, true),
    gog_piece(11, 11, 344, 167, 402, true),
    gog_piece(11, 11, 402, 173, 471, true),
    gog_piece(11, 11, 471, 173, 518, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry041{{
    gog_piece(11, 182, 40, 286, 56, false, true),
    gog_piece(11, 183, 54, 287, 70, true, true),
    gog_piece(11, 183, 68, 342, 126, true),
    gog_piece(11, 184, 262, 342, 320, true),
    gog_piece(11, 184, 321, 343, 389, true),
    gog_piece(11, 184, 389, 342, 437, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry042{{
    gog_piece(12, 9, 42, 114, 58, false, true),
    gog_piece(12, 10, 56, 92, 72, true, true),
    gog_piece(12, 10, 69, 173, 148, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry043{{
    gog_piece(12, 9, 290, 114, 306, false, true),
    gog_piece(12, 10, 305, 63, 320, true, true),
    gog_piece(12, 11, 317, 173, 365, true),
    gog_piece(12, 10, 365, 172, 433, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry044{{
    gog_piece(12, 182, 42, 287, 58, false, true),
    gog_piece(12, 183, 56, 277, 72, true, true),
    gog_piece(12, 184, 69, 345, 106, true),
    gog_piece(12, 184, 107, 334, 143, true),
    gog_piece(12, 184, 144, 337, 181, true),
    gog_piece(12, 184, 181, 339, 239, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry045{{
    gog_piece(12, 182, 245, 287, 260, false, true),
    gog_piece(12, 183, 259, 237, 274, true, true),
    gog_piece(12, 184, 272, 336, 298, true),
    gog_piece(12, 184, 298, 338, 335, true),
    gog_piece(12, 184, 335, 340, 362, true),
    gog_piece(12, 184, 362, 340, 409, true),
    gog_piece(12, 183, 410, 341, 436, true),
    gog_piece(12, 183, 436, 343, 504, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry046{{
    gog_piece(13, 11, 44, 116, 60, false, true),
    gog_piece(13, 12, 58, 100, 74, true, true),
    gog_piece(13, 12, 71, 175, 151, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry047{{
    gog_piece(13, 10, 156, 115, 172, false, true),
    gog_piece(13, 11, 170, 168, 186, true, true),
    gog_piece(13, 12, 183, 170, 241, true),
    gog_piece(13, 11, 241, 173, 320, true),
    gog_piece(13, 11, 320, 173, 389, true),
    gog_piece(13, 11, 388, 164, 416, true),
    gog_piece(13, 11, 415, 174, 463, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry048{{
    gog_piece(13, 184, 44, 289, 61, false, true),
    gog_piece(13, 185, 59, 279, 75, true, true),
    gog_piece(13, 185, 71, 346, 162, true),
    gog_piece(13, 184, 161, 345, 220, true),
    gog_piece(13, 183, 219, 347, 330, true),
    gog_piece(13, 184, 330, 343, 378, true),
    gog_piece(13, 184, 377, 343, 426, true),
    gog_piece(13, 184, 424, 345, 441, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry049{{
    gog_piece(14, 10, 46, 115, 63, false, true),
    gog_piece(14, 12, 61, 87, 77, true, true),
    gog_piece(14, 12, 74, 168, 112, true),
    gog_piece(14, 11, 248, 174, 286, true),
    gog_piece(14, 11, 285, 173, 365, true),
    gog_piece(14, 11, 364, 175, 454, true),
    gog_piece(14, 11, 454, 170, 502, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry050{{
    gog_piece(14, 183, 46, 288, 62, false, true),
    gog_piece(14, 185, 60, 257, 76, true, true),
    gog_piece(14, 184, 74, 344, 133, true),
    gog_piece(14, 184, 132, 345, 222, true),
    gog_piece(14, 184, 222, 347, 323, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry051{{
    gog_piece(14, 183, 327, 287, 343, false, true),
    gog_piece(14, 184, 341, 325, 357, true, true),
    gog_piece(14, 184, 354, 344, 413, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry052{{
    gog_piece(15, 10, 36, 115, 53, false, true),
    gog_piece(15, 12, 51, 77, 67, true, true),
    gog_piece(15, 11, 63, 173, 101, true),
    gog_piece(15, 11, 101, 173, 149, true),
    gog_piece(15, 12, 148, 171, 196, true),
    gog_piece(15, 12, 196, 174, 265, true),
    gog_piece(15, 12, 265, 173, 323, true),
    gog_piece(15, 12, 323, 175, 381, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry053{{
    gog_piece(15, 11, 386, 116, 403, false, true),
    gog_piece(15, 12, 400, 143, 417, true, true),
    gog_piece(15, 12, 413, 174, 472, true),
    gog_piece(15, 12, 471, 171, 540, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry054{{
    gog_piece(15, 183, 36, 288, 52, false, true),
    gog_piece(15, 184, 50, 260, 66, true, true),
    gog_piece(15, 184, 63, 346, 111, true),
    gog_piece(15, 185, 110, 347, 169, true),
    gog_piece(15, 184, 169, 355, 279, true),
    gog_piece(15, 185, 279, 345, 338, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry055{{
    gog_piece(16, 8, 40, 113, 56, false, true),
    gog_piece(16, 9, 54, 108, 70, true, true),
    gog_piece(16, 9, 67, 166, 136, true),
    gog_piece(16, 9, 136, 172, 174, true),
    gog_piece(16, 10, 173, 169, 242, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry056{{
    gog_piece(16, 9, 247, 114, 263, false, true),
    gog_piece(16, 10, 261, 97, 277, true, true),
    gog_piece(16, 10, 274, 172, 312, true),
    gog_piece(16, 10, 312, 168, 370, true),
    gog_piece(16, 11, 370, 168, 407, true),
    gog_piece(16, 10, 407, 173, 444, true),
    gog_piece(16, 182, 36, 343, 116, true),
    gog_piece(16, 182, 116, 344, 175, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry057{{
    gog_piece(16, 182, 179, 287, 195, false, true),
    gog_piece(16, 183, 193, 256, 209, true, true),
    gog_piece(16, 183, 207, 346, 276, true),
    gog_piece(16, 183, 275, 345, 334, true),
    gog_piece(16, 184, 334, 323, 361, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry058{{
    gog_piece(16, 183, 365, 288, 381, false, true),
    gog_piece(16, 184, 379, 271, 395, true, true),
    gog_piece(16, 184, 392, 341, 451, true),
    gog_piece(16, 184, 450, 346, 519, true),
    gog_piece(17, 10, 36, 171, 63, true),
    gog_piece(17, 10, 63, 166, 142, true),
    gog_piece(17, 10, 143, 149, 169, true),
    gog_piece(17, 10, 169, 167, 228, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry059{{
    gog_piece(17, 9, 232, 114, 248, false, true),
    gog_piece(17, 10, 247, 76, 262, true, true),
    gog_piece(17, 10, 260, 170, 297, true),
    gog_piece(17, 10, 297, 169, 387, true),
    gog_piece(17, 10, 387, 172, 445, true),
    gog_piece(17, 10, 445, 169, 513, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry060{{
    gog_piece(17, 182, 38, 287, 54, false, true),
    gog_piece(17, 183, 52, 255, 68, true, true),
    gog_piece(17, 182, 66, 344, 135, true),
    gog_piece(17, 183, 271, 346, 318, true),
    gog_piece(17, 184, 319, 295, 334, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry061{{
    gog_piece(17, 182, 339, 286, 355, false, true),
    gog_piece(17, 184, 353, 277, 369, true, true),
    gog_piece(17, 184, 367, 346, 435, true),
    gog_piece(17, 184, 435, 342, 503, true),
    gog_piece(18, 12, 43, 163, 91, true),
    gog_piece(18, 12, 91, 166, 149, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry062{{
    gog_piece(18, 10, 291, 115, 307, false, true),
    gog_piece(18, 12, 305, 136, 321, true, true),
    gog_piece(18, 11, 318, 168, 386, true),
    gog_piece(18, 12, 386, 154, 413, true),
    gog_piece(18, 12, 413, 72, 429, true),
    gog_piece(18, 12, 429, 171, 445, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry063{{
    gog_piece(18, 184, 46, 288, 62, false, true),
    gog_piece(18, 185, 60, 301, 76, true, true),
    gog_piece(18, 185, 73, 340, 141, true),
    gog_piece(18, 185, 142, 343, 189, true),
    gog_piece(18, 185, 189, 342, 237, true),
}};
constexpr std::array<journal_fragment, 9> gog_entry064{{
    gog_piece(18, 184, 242, 288, 258, false, true),
    gog_piece(18, 185, 256, 299, 272, true, true),
    gog_piece(18, 185, 270, 344, 306, true),
    gog_piece(18, 184, 307, 345, 375, true),
    gog_piece(18, 185, 375, 346, 402, true),
    gog_piece(18, 185, 402, 323, 439, true),
    gog_piece(18, 184, 439, 345, 507, true),
    gog_piece(19, 11, 39, 170, 118, true),
    gog_piece(19, 11, 118, 169, 166, true),
}};
constexpr std::array<journal_fragment, 2> gog_entry065{{
    gog_piece(19, 10, 170, 114, 186, false, true),
    gog_piece(19, 11, 185, 78, 200, true, true),
}};
constexpr std::array<journal_fragment, 2> gog_entry065_art{{
    gog_art(19, 10, 206, 182, 402),
    gog_art(19, 35, 378, 186, 463),
}};
constexpr std::array<journal_fragment, 7> gog_entry066{{
    gog_piece(19, 184, 41, 289, 57, false, true),
    gog_piece(19, 185, 55, 263, 71, true, true),
    gog_piece(19, 185, 69, 345, 148, true),
    gog_piece(19, 185, 149, 339, 186, true),
    gog_piece(19, 185, 186, 345, 244, true),
    gog_piece(19, 185, 244, 346, 281, true),
    gog_piece(19, 185, 281, 345, 328, true),
}};
constexpr std::array<journal_fragment, 16> gog_entry067{{
    gog_piece(19, 183, 333, 288, 349, false, true),
    gog_piece(19, 188, 347, 266, 363, true, true),
    gog_piece(19, 190, 364, 330, 374, true),
    gog_piece(19, 191, 374, 341, 384),
    gog_piece(19, 193, 385, 337, 395),
    gog_piece(19, 195, 395, 348, 405),
    gog_piece(19, 196, 405, 347, 415),
    gog_piece(19, 198, 416, 336, 426),
    gog_piece(19, 199, 427, 252, 436),
    gog_piece(19, 201, 443, 346, 453, true),
    gog_piece(19, 203, 453, 348, 463),
    gog_piece(19, 206, 464, 342, 474),
    gog_piece(19, 185, 474, 343, 484),
    gog_piece(19, 185, 484, 341, 494),
    gog_piece(19, 184, 495, 345, 505),
    gog_piece(19, 184, 505, 333, 515),
}};
constexpr std::array<journal_fragment, 9> gog_entry068{{
    gog_piece(20, 12, 34, 118, 50, false, true),
    gog_piece(20, 14, 48, 107, 65, true, true),
    gog_piece(20, 14, 61, 175, 120, true),
    gog_piece(20, 14, 120, 176, 168, true),
    gog_piece(20, 13, 168, 175, 236, true),
    gog_piece(20, 13, 236, 175, 315, true),
    gog_piece(20, 13, 316, 170, 373, true),
    gog_piece(20, 13, 374, 172, 442, true),
    gog_piece(20, 14, 442, 172, 479, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry069{{
    gog_piece(20, 186, 34, 291, 50, false, true),
    gog_piece(20, 187, 48, 293, 64, true, true),
    gog_piece(20, 187, 61, 339, 119, true),
    gog_piece(20, 187, 120, 351, 178, true),
}};
constexpr std::array<journal_fragment, 12> gog_entry070{{
    gog_piece(20, 186, 183, 291, 199, false, true),
    gog_piece(20, 187, 197, 291, 213, true, true),
    gog_piece(20, 187, 210, 345, 258, true),
    gog_piece(20, 187, 258, 350, 327, true),
    gog_piece(20, 187, 327, 349, 395, true),
    gog_piece(20, 187, 395, 350, 443, true),
    gog_piece(20, 187, 443, 351, 532, true),
    gog_piece(21, 8, 34, 170, 93, true),
    gog_piece(21, 8, 93, 162, 183, true),
    gog_piece(21, 9, 183, 171, 231, true),
    gog_piece(21, 9, 230, 172, 300, true),
    gog_piece(21, 9, 299, 167, 358, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry071{{
    gog_piece(21, 8, 362, 112, 379, false, true),
    gog_piece(21, 9, 376, 133, 393, true, true),
    gog_piece(21, 9, 389, 172, 448, true),
    gog_piece(21, 9, 448, 170, 527, true),
    gog_piece(21, 182, 34, 314, 61, true),
    gog_piece(21, 182, 61, 333, 99, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry072{{
    gog_piece(21, 181, 240, 286, 256, false, true),
    gog_piece(21, 181, 254, 258, 270, true, true),
    gog_piece(21, 182, 267, 343, 357, true),
    gog_piece(21, 183, 356, 343, 383, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry073{{
    gog_piece(22, 8, 36, 113, 53, false, true),
    gog_piece(22, 9, 51, 88, 67, true, true),
    gog_piece(22, 10, 64, 170, 112, true),
    gog_piece(22, 10, 259, 170, 339, true),
    gog_piece(22, 10, 338, 174, 449, true),
    gog_piece(22, 10, 449, 167, 507, true),
    gog_piece(22, 183, 33, 343, 92),
    gog_piece(22, 183, 92, 343, 161, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry074{{
    gog_piece(22, 182, 165, 287, 182, false, true),
    gog_piece(22, 183, 180, 282, 196, true, true),
    gog_piece(22, 184, 193, 344, 220, true),
    gog_piece(22, 184, 220, 345, 257, true),
    gog_piece(22, 183, 257, 341, 326, true),
    gog_piece(22, 184, 326, 346, 405, true),
    gog_piece(22, 184, 405, 346, 442, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry075{{
    gog_piece(22, 182, 447, 287, 463, false, true),
    gog_piece(22, 184, 461, 297, 477, true, true),
    gog_piece(22, 184, 474, 347, 543, true),
    gog_piece(23, 13, 30, 171, 89, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry076{{
    gog_piece(23, 12, 94, 117, 110, false, true),
    gog_piece(23, 14, 108, 93, 124, true, true),
    gog_piece(23, 13, 122, 69, 137, true),
    gog_piece(23, 13, 134, 170, 202, true),
    gog_piece(23, 13, 202, 175, 271, true),
    gog_piece(23, 81, 268, 122, 283, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry077{{
    gog_piece(23, 12, 289, 117, 305, false, true),
    gog_piece(23, 13, 303, 141, 319, true, true),
    gog_piece(23, 13, 316, 174, 395, true),
    gog_piece(23, 13, 395, 176, 432, true),
    gog_piece(23, 13, 432, 175, 500, true),
    gog_piece(23, 13, 500, 173, 537, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry078{{
    gog_piece(23, 185, 33, 291, 49, false, true),
    gog_piece(23, 186, 48, 288, 64, true, true),
    gog_piece(23, 186, 60, 348, 119, true),
    gog_piece(23, 186, 118, 350, 197, true),
    gog_piece(23, 186, 197, 347, 266, true),
    gog_piece(23, 186, 266, 347, 345, true),
    gog_piece(23, 186, 345, 361, 413, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry079{{
    gog_piece(24, 9, 44, 114, 60, false, true),
    gog_piece(24, 10, 58, 98, 74, true, true),
    gog_piece(24, 10, 71, 168, 98, true),
    gog_piece(24, 10, 98, 169, 177, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry080{{
    gog_piece(24, 9, 182, 114, 198, false, true),
    gog_piece(24, 11, 196, 79, 212, true, true),
    gog_piece(24, 10, 209, 171, 278, true),
    gog_piece(24, 11, 278, 168, 336, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry081{{
    gog_piece(24, 182, 43, 286, 59, false, true),
    gog_piece(24, 183, 57, 304, 73, true, true),
    gog_piece(24, 184, 70, 331, 108, true),
    gog_piece(24, 183, 108, 346, 177, true),
    gog_piece(24, 184, 176, 341, 235, true),
}};
constexpr std::array<journal_fragment, 2> gog_entry082{{
    gog_piece(24, 183, 240, 288, 256, false, true),
    gog_piece(24, 184, 254, 311, 270, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry082_art{{
    gog_art(24, 174, 279, 347, 454),
}};
constexpr std::array<journal_fragment, 2> gog_entry083{{
    gog_piece(25, 15, 44, 120, 60, false, true),
    gog_piece(25, 17, 58, 95, 74, true, true),
}};
constexpr std::array<journal_fragment, 2> gog_entry083_art{{
    gog_art(25, 95, 93, 281, 304),
    gog_art(25, 91, 302, 233, 380),
}};
}  // namespace

constexpr std::array<journal_text_page, 13> treasures_steam_pages{{
    {.page = 15,
     .offset = 10722165,
     .length = 11401,
     .decoded = 40819,
     .fonts = steam_fonts_a},
    {.page = 16,
     .offset = 11522177,
     .length = 12695,
     .decoded = 47942,
     .fonts = steam_fonts_b},
    {.page = 18,
     .offset = 12664236,
     .length = 13247,
     .decoded = 47641,
     .fonts = steam_fonts_c},
    {.page = 19,
     .offset = 13447010,
     .length = 15148,
     .decoded = 60002,
     .fonts = steam_fonts_c},
    {.page = 20,
     .offset = 14320620,
     .length = 14813,
     .decoded = 55718,
     .fonts = steam_fonts_c},
    {.page = 21,
     .offset = 15202555,
     .length = 13112,
     .decoded = 50267,
     .fonts = steam_fonts_c},
    {.page = 22,
     .offset = 15896826,
     .length = 11975,
     .decoded = 43858,
     .fonts = steam_fonts_c},
    {.page = 23,
     .offset = 16547191,
     .length = 13968,
     .decoded = 54466,
     .fonts = steam_fonts_d},
    {.page = 24,
     .offset = 17340002,
     .length = 13751,
     .decoded = 52168,
     .fonts = steam_fonts_c},
    {.page = 25,
     .offset = 18097004,
     .length = 10993,
     .decoded = 40599,
     .fonts = steam_fonts_e},
    {.page = 26,
     .offset = 18772918,
     .length = 16002,
     .decoded = 64532,
     .fonts = steam_fonts_c},
    {.page = 27,
     .offset = 19633041,
     .length = 14012,
     .decoded = 50546,
     .fonts = steam_fonts_c},
    {.page = 28,
     .offset = 20508693,
     .length = 5324,
     .decoded = 18471,
     .fonts = steam_fonts_b},
}};

constexpr std::array<journal_entry_fact, 83> treasures_steam_entries{{
    {.kind = journal_kind::entry,
     .number = 1,
     .art = steam_entry001_art,
     .text = steam_entry001,
     .text_sha256 =
         "47ed67f2a6181b476cf4975e9c6c1179209c21c614c0bf854bf46ecfea84b742",
     .fixes = steam_entry001_fixes},
    {.kind = journal_kind::entry,
     .number = 2,
     .text = steam_entry002,
     .text_sha256 =
         "198f7d19cdc3189eeb026a5b99acf610cecfaed758a46c89b05c9baab77e70a7"},
    {.kind = journal_kind::entry,
     .number = 3,
     .text = steam_entry003,
     .text_sha256 =
         "3a070c3323eae00ba52f0d79373684340cd6cc78e0257bd593f81a2384d12c6f",
     .fixes = steam_entry003_fixes},
    {.kind = journal_kind::entry,
     .number = 4,
     .text = steam_entry004,
     .text_sha256 =
         "c790ba2d2054ed5c5dd846c6e31c3c2c735f338d9e061a7df87549a6ae8a196b",
     .fixes = steam_entry004_fixes},
    {.kind = journal_kind::entry,
     .number = 5,
     .text = steam_entry005,
     .text_sha256 =
         "a689da8ee8857e68217f1ee7ada2c9897a40a90b5afc677425201cd888cd1b11"},
    {.kind = journal_kind::entry,
     .number = 6,
     .text = steam_entry006,
     .text_sha256 =
         "a7bc694613f9561b9e1a9d1c2d7f64badd4ad5038128fbacc49f93706c31d65f"},
    {.kind = journal_kind::entry,
     .number = 7,
     .text = steam_entry007,
     .text_sha256 =
         "328bf2c291d4339c44cbb7b3f83b69eb748858f4a7fa20aee537b246258b3b66"},
    {.kind = journal_kind::entry,
     .number = 8,
     .text = steam_entry008,
     .text_sha256 =
         "b0a42acf70f8234aae418a4bd6a0090b584c9445b9f80a3cc6c79f8cb765c8ef",
     .fixes = steam_entry008_fixes},
    {.kind = journal_kind::entry,
     .number = 9,
     .text = steam_entry009,
     .text_sha256 =
         "19f905e986693fcf485c20a4d89acc614da88ba1e522fdde84a0ec813d1b61c8",
     .fixes = steam_entry009_fixes},
    {.kind = journal_kind::entry,
     .number = 10,
     .text = steam_entry010,
     .text_sha256 =
         "f41722b36f4b74fde2d055b81faa83b08eeed6205afd72af6170cefc500bfa87",
     .fixes = steam_entry010_fixes},
    {.kind = journal_kind::entry,
     .number = 11,
     .text = steam_entry011,
     .text_sha256 =
         "fa6d2ab0fa3ec72a3341f9c2321c462f0272253206d4b09f4b09a41900d94ed0",
     .fixes = steam_entry011_fixes},
    {.kind = journal_kind::entry,
     .number = 12,
     .text = steam_entry012,
     .text_sha256 =
         "68ad27b213fb3b3272440c1935b4249c9efc57fc1ea3e07398cad939c2c1f92b",
     .fixes = steam_entry012_fixes},
    {.kind = journal_kind::entry,
     .number = 13,
     .text = steam_entry013,
     .text_sha256 =
         "b5a32ae4369f8a963adde985d686de89834600c309babf70e4eaf0b7a2a3f771",
     .fixes = steam_entry013_fixes},
    {.kind = journal_kind::entry,
     .number = 14,
     .text = steam_entry014,
     .text_sha256 =
         "34079bb1c8b54053846a3c1b147cb7fb847e833bb4d9af77fcb356f7511d8e1a",
     .fixes = steam_entry014_fixes},
    {.kind = journal_kind::entry,
     .number = 15,
     .text = steam_entry015,
     .text_sha256 =
         "469686cd81e4aacb901c909d180bc37cdc52d69fa26037b7f29664450e9d5077",
     .fixes = steam_entry015_fixes},
    {.kind = journal_kind::entry,
     .number = 16,
     .text = steam_entry016,
     .text_sha256 =
         "3dabe048b7828e045bd165d9f4679c6d754cc728691319153669441ff6ee6e36",
     .fixes = steam_entry016_fixes},
    {.kind = journal_kind::entry,
     .number = 17,
     .text = steam_entry017,
     .text_sha256 =
         "e20bd333fcb947d63fcc3176de92dc5aec6473bc511969a1919a1374f81509f2",
     .fixes = steam_entry017_fixes},
    {.kind = journal_kind::entry,
     .number = 18,
     .text = steam_entry018,
     .text_sha256 =
         "bced1797f1da8dc26251fc43342ee513868b93095cb2210bef90456a9067d584"},
    {.kind = journal_kind::entry,
     .number = 19,
     .text = steam_entry019,
     .text_sha256 =
         "5d364acde18d312535a90576e2b4bc438a5783b1dc1cc20bbb61ea70526349bc",
     .fixes = steam_entry019_fixes},
    {.kind = journal_kind::entry,
     .number = 20,
     .text = steam_entry020,
     .text_sha256 =
         "438c7889a0d833e419f0cd93eba3af7f214630e2af6e3afadf58cd5d85a79f3f",
     .fixes = steam_entry020_fixes},
    {.kind = journal_kind::entry,
     .number = 21,
     .text = steam_entry021,
     .text_sha256 =
         "26ab9f7f7292d3face1d557ccac90a9e24442c08c9b38e81dd27c41ef0b6ca49",
     .fixes = steam_entry021_fixes},
    {.kind = journal_kind::entry,
     .number = 22,
     .text = steam_entry022,
     .text_sha256 =
         "0451bb02a56b54ced9a8c4817b2a54d9998da76e6173463a7b3dd66df8769fc1",
     .fixes = steam_entry022_fixes},
    {.kind = journal_kind::entry,
     .number = 23,
     .text = steam_entry023,
     .text_sha256 =
         "a475a568f413531e400b4be45f1a773935e9f4fe58df4e64d2836c045c737e3b",
     .fixes = steam_entry023_fixes},
    {.kind = journal_kind::entry,
     .number = 24,
     .text = steam_entry024,
     .text_sha256 =
         "ae8e002ddfbc56f87ca6dc951d436a1102c6d0772d5b3559622064725eacaeee",
     .fixes = steam_entry024_fixes},
    {.kind = journal_kind::entry,
     .number = 25,
     .text = steam_entry025,
     .text_sha256 =
         "15beb17e6daa442d5d7c980afbca3593c0a7b1d3910d242cffa09862306d5734",
     .fixes = steam_entry025_fixes},
    {.kind = journal_kind::entry,
     .number = 26,
     .text = steam_entry026,
     .text_sha256 =
         "faa40da67cd5f9c1a925f46b4dcc313355c470770d684c1fb68dd941f876569e",
     .fixes = steam_entry026_fixes},
    {.kind = journal_kind::entry,
     .number = 27,
     .text = steam_entry027,
     .text_sha256 =
         "02d013ac3ee502211c3ba9a618ff04c975a91d2b7fb839cd6a0d7b79709160fb",
     .fixes = steam_entry027_fixes},
    {.kind = journal_kind::entry,
     .number = 28,
     .text = steam_entry028,
     .text_sha256 =
         "9d689c7a955180af2004a6a37806fa497fd5161a7d0822323d57b0f914f272b8",
     .fixes = steam_entry028_fixes},
    {.kind = journal_kind::entry,
     .number = 29,
     .text = steam_entry029,
     .text_sha256 =
         "913ba19f6a9458a2db8049928d8625d89b4e12bbd609696996417091ef3a34bb",
     .fixes = steam_entry029_fixes},
    {.kind = journal_kind::entry,
     .number = 30,
     .text = steam_entry030,
     .text_sha256 =
         "5859d92f8622353578c1bed016fc1d94df2765f15fae081a11ab5cd970cfc970"},
    {.kind = journal_kind::entry,
     .number = 31,
     .text = steam_entry031,
     .text_sha256 =
         "3118c7bc11546a2cd36c33a17f1bd13e1f5969e1cc01517e0eb2aa90198061aa",
     .fixes = steam_entry031_fixes},
    {.kind = journal_kind::entry,
     .number = 32,
     .text = steam_entry032,
     .text_sha256 =
         "593a140e72c2c41b8f305c558333cfe79e01af0470341e40587bccc62baaa02f",
     .fixes = steam_entry032_fixes},
    {.kind = journal_kind::entry,
     .number = 33,
     .text = steam_entry033,
     .text_sha256 =
         "27b65e1fe1a953ab4a6a43c00cc159d625874456c4a7d3becd1188615ef32a37",
     .fixes = steam_entry033_fixes},
    {.kind = journal_kind::entry,
     .number = 34,
     .text = steam_entry034,
     .text_sha256 =
         "11d014ddf11d9f2bd6bbd23ced9d38de5c5bf1529e6e7b9a76cf4c56388973d3",
     .fixes = steam_entry034_fixes},
    {.kind = journal_kind::entry,
     .number = 35,
     .text = steam_entry035,
     .text_sha256 =
         "eb3102f3c618876607954195b47ce2df094b0fb12e0e80ef46c7c695ee89da98"},
    {.kind = journal_kind::entry,
     .number = 36,
     .text = steam_entry036,
     .text_sha256 =
         "435b463103807e1144a7b9127aeaf06fd7b57c02c548f0bf7cf8deaa80fdd442",
     .fixes = steam_entry036_fixes},
    {.kind = journal_kind::entry,
     .number = 37,
     .text = steam_entry037,
     .text_sha256 =
         "a6de21f1fca10f78f98eb492ed4ea977a89e8bb2acc7e0fb884ed12868bf7181"},
    {.kind = journal_kind::entry,
     .number = 38,
     .text = steam_entry038,
     .text_sha256 =
         "96e3bd507a77b3b4c58ef61f1627b220ec8b708a7a6f81e1e37a5f134a537131",
     .fixes = steam_entry038_fixes},
    {.kind = journal_kind::entry,
     .number = 39,
     .text = steam_entry039,
     .text_sha256 =
         "237098c9a13be934e6fe1b64545a9c52e5f73252dcc0ad260d980f60f9eb2594",
     .fixes = steam_entry039_fixes},
    {.kind = journal_kind::entry,
     .number = 40,
     .text = steam_entry040,
     .text_sha256 =
         "260dfa5367b12d1fa03e127fdbeea0e640aa34f5a8d739e13ad3b86aea8e86b4",
     .fixes = steam_entry040_fixes},
    {.kind = journal_kind::entry,
     .number = 41,
     .text = steam_entry041,
     .text_sha256 =
         "63332405636f7a73f48b7b1ccf6448e6fbedfda3d0cd2411c66cde3455e9b4cb",
     .fixes = steam_entry041_fixes},
    {.kind = journal_kind::entry,
     .number = 42,
     .text = steam_entry042,
     .text_sha256 =
         "ede61c260e9055f8ec86455117681e08ef592f2c45207a959814ed7623cea37f",
     .fixes = steam_entry042_fixes},
    {.kind = journal_kind::entry,
     .number = 43,
     .text = steam_entry043,
     .text_sha256 =
         "a7cc183dd7e759f9896f87b3b26ada6d64ee9bd26c491eb7257b20a349cfa1e7",
     .fixes = steam_entry043_fixes},
    {.kind = journal_kind::entry,
     .number = 44,
     .text = steam_entry044,
     .text_sha256 =
         "97608255bb19d372bf2eb97d0ac47d488538bea7c874d16c358cdde3c8e85555",
     .fixes = steam_entry044_fixes},
    {.kind = journal_kind::entry,
     .number = 45,
     .text = steam_entry045,
     .text_sha256 =
         "3b36a7a0a42e4b4c65eb5416cbf7c288d3c9f3088206da9609c11392a9ca6f64",
     .fixes = steam_entry045_fixes},
    {.kind = journal_kind::entry,
     .number = 46,
     .text = steam_entry046,
     .text_sha256 =
         "8e07e29314d592ff13ab7aa800ab24f6ce7b362d47885e63f01c72e6eed15855",
     .fixes = steam_entry046_fixes},
    {.kind = journal_kind::entry,
     .number = 47,
     .text = steam_entry047,
     .text_sha256 =
         "076b2b36bc2d6a9997c553e1c4ea53db64facb7d3c30fae3adf8cf1436994c07",
     .fixes = steam_entry047_fixes},
    {.kind = journal_kind::entry,
     .number = 48,
     .text = steam_entry048,
     .text_sha256 =
         "a93aad252ae988d80b1e8fb64285c356f2d1c559a2736be6f9daf4b8e487473a",
     .fixes = steam_entry048_fixes},
    {.kind = journal_kind::entry,
     .number = 49,
     .text = steam_entry049,
     .text_sha256 =
         "3331e1659df76e3be0772eff0ea7f48a92efb8346a4d38fb374573ccbbbf4959",
     .fixes = steam_entry049_fixes},
    {.kind = journal_kind::entry,
     .number = 50,
     .text = steam_entry050,
     .text_sha256 =
         "43a5e775505d47c3188ba1308bf72e0b9f14838360b588cc1764c2f05152a1b1",
     .fixes = steam_entry050_fixes},
    {.kind = journal_kind::entry,
     .number = 51,
     .text = steam_entry051,
     .text_sha256 =
         "73886273781a6b968fe6dbf0fb11907a005708a6c2d437ffd3d03293a316f08d",
     .fixes = steam_entry051_fixes},
    {.kind = journal_kind::entry,
     .number = 52,
     .text = steam_entry052,
     .text_sha256 =
         "b77c711355625b50a48b09240b011fbf06f02a591cca487a07b4e6ca7c9e6469",
     .fixes = steam_entry052_fixes},
    {.kind = journal_kind::entry,
     .number = 53,
     .text = steam_entry053,
     .text_sha256 =
         "0ba0dfd2ae65704de49b3559c66befb86c7734950fd38622dbcde0e87b8b6f0f",
     .fixes = steam_entry053_fixes},
    {.kind = journal_kind::entry,
     .number = 54,
     .text = steam_entry054,
     .text_sha256 =
         "e72173f36154b1fab2ab66d34bcbe59b7dbc70603d8dffb697be12666d12d263",
     .fixes = steam_entry054_fixes},
    {.kind = journal_kind::entry,
     .number = 55,
     .text = steam_entry055,
     .text_sha256 =
         "3ea7bbdf2d4ef8c4df11dc19bdf4180208680176b643fc937da3adf2b570e68a",
     .fixes = steam_entry055_fixes},
    {.kind = journal_kind::entry,
     .number = 56,
     .text = steam_entry056,
     .text_sha256 =
         "370e024aefa986f1e3ecf60b51c335aea78e1fe23a148b354682a3212693922d",
     .fixes = steam_entry056_fixes},
    {.kind = journal_kind::entry,
     .number = 57,
     .text = steam_entry057,
     .text_sha256 =
         "d38ff34362d1011c49758749dfcba41228286216cedce328c39f8d6773c6eb23",
     .fixes = steam_entry057_fixes},
    {.kind = journal_kind::entry,
     .number = 58,
     .text = steam_entry058,
     .text_sha256 =
         "b4cca3706934e2f188aa4467d19ea62c0368243e7664ba62a9b1030abc6fe88f"},
    {.kind = journal_kind::entry,
     .number = 59,
     .text = steam_entry059,
     .text_sha256 =
         "7649fb59d21beb2403681332c04a7dae5cfa65eeb28a50853c04f3a09947c4d5",
     .fixes = steam_entry059_fixes},
    {.kind = journal_kind::entry,
     .number = 60,
     .text = steam_entry060,
     .text_sha256 =
         "603a263fa0218e36ae4d824972a8b1a9647b0f7761a3a120e0e32d2b947ec3bc"},
    {.kind = journal_kind::entry,
     .number = 61,
     .text = steam_entry061,
     .text_sha256 =
         "d66b2565205608dbef898e100dc43d8701cc701f474886940256926ce1382085",
     .fixes = steam_entry061_fixes},
    {.kind = journal_kind::entry,
     .number = 62,
     .text = steam_entry062,
     .text_sha256 =
         "5cf7e148bb2ebeed74c6e6a01722087ad34e63f47b57b4beeecf3d7235dc4154",
     .fixes = steam_entry062_fixes},
    {.kind = journal_kind::entry,
     .number = 63,
     .text = steam_entry063,
     .text_sha256 =
         "4466c5dfbc32dd0cfd653a4e3f97e6c64e88ad1a46c28df2fe69ae2d6761f7ca",
     .fixes = steam_entry063_fixes},
    {.kind = journal_kind::entry,
     .number = 64,
     .text = steam_entry064,
     .text_sha256 =
         "1072e0d3be7cc3913b09dd456eb24e4f3f3bc95e5dbf88cf42a49a9000ac2866"},
    {.kind = journal_kind::entry,
     .number = 65,
     .art = steam_entry065_art,
     .text = steam_entry065,
     .text_sha256 =
         "1fdd8a83480e749011c5d5446312ca18b6b40b1de23ebbee8681788a5b402b74"},
    {.kind = journal_kind::entry,
     .number = 66,
     .text = steam_entry066,
     .text_sha256 =
         "6a0388f8f327d652b0b69c89bd7dcb14a8d644e8fddd058403b8241c37b320c0"},
    {.kind = journal_kind::entry,
     .number = 67,
     .text = steam_entry067,
     .text_sha256 =
         "c8ae12a8016133fe2434e37c9585abba3e3751c328fb84af86935b6bf0694623",
     .fixes = steam_entry067_fixes},
    {.kind = journal_kind::entry,
     .number = 68,
     .text = steam_entry068,
     .text_sha256 =
         "3dc481a8a8d6ed2d9602114d9d3f5a71499f05315b6ff99881a57205f72e4b1d",
     .fixes = steam_entry068_fixes},
    {.kind = journal_kind::entry,
     .number = 69,
     .text = steam_entry069,
     .text_sha256 =
         "ece8e877542d6a5ba019c7cfac9c88698ec89069a7e0f75bc4496edef1489a3a",
     .fixes = steam_entry069_fixes},
    {.kind = journal_kind::entry,
     .number = 70,
     .text = steam_entry070,
     .text_sha256 =
         "37fa656fe54f219c64a7618efa071a3b9c741b6c0183212d1c0c59d2d89ac953",
     .fixes = steam_entry070_fixes},
    {.kind = journal_kind::entry,
     .number = 71,
     .text = steam_entry071,
     .text_sha256 =
         "1459b666bf6290526c4e897e658a9dc0251beafe7f7f8a2ed1b1f7aae090db9f"},
    {.kind = journal_kind::entry,
     .number = 72,
     .text = steam_entry072,
     .text_sha256 =
         "a433aac6d89c43abaf89be02951777dea1b9b59b5060d775291d084dc5e9d783",
     .fixes = steam_entry072_fixes},
    {.kind = journal_kind::entry,
     .number = 73,
     .text = steam_entry073,
     .text_sha256 =
         "2970b9b44fedea3afc7c9538d2c2fca74b96220720e481cfa870575f94e12e9e",
     .fixes = steam_entry073_fixes},
    {.kind = journal_kind::entry,
     .number = 74,
     .text = steam_entry074,
     .text_sha256 =
         "2f76f3a683e5f4cb311f67a2a821688e3a3cc886dad5400eaa68a97131374f09",
     .fixes = steam_entry074_fixes},
    {.kind = journal_kind::entry,
     .number = 75,
     .text = steam_entry075,
     .text_sha256 =
         "adb0cb7d734bf293ebe13c9c2f5ea61b38adea91803c2fb74482d3c833e9df6b",
     .fixes = steam_entry075_fixes},
    {.kind = journal_kind::entry,
     .number = 76,
     .text = steam_entry076,
     .text_sha256 =
         "b79bbeb9736759f6343aadcb49dee383cfe0a8bd40621e4efb82d14a367e462a",
     .fixes = steam_entry076_fixes},
    {.kind = journal_kind::entry,
     .number = 77,
     .text = steam_entry077,
     .text_sha256 =
         "e793152a26b453008a3c39bdbc960955eb1c440145a3febdd8827c4b5141d789",
     .fixes = steam_entry077_fixes},
    {.kind = journal_kind::entry,
     .number = 78,
     .text = steam_entry078,
     .text_sha256 =
         "53e46b39bfd829a027e4bd334c462b4c1315a0d74dbe01a644a4fbeef525676a",
     .fixes = steam_entry078_fixes},
    {.kind = journal_kind::entry,
     .number = 79,
     .text = steam_entry079,
     .text_sha256 =
         "2023bd4fb1e63424149a78c86188340489dbba15cb6a59e30e96e30a39f227f4"},
    {.kind = journal_kind::entry,
     .number = 80,
     .text = steam_entry080,
     .text_sha256 =
         "a6f506e7e89933028575f66ef007a27b970c224ab2aad9aad666a65cf180f0a7"},
    {.kind = journal_kind::entry,
     .number = 81,
     .text = steam_entry081,
     .text_sha256 =
         "c732031c11f6bdeaded5ce23c9e23493ffac0614481e7d9e93a6e76ce6a04fc7",
     .fixes = steam_entry081_fixes},
    {.kind = journal_kind::entry,
     .number = 82,
     .art = steam_entry082_art,
     .text = steam_entry082,
     .text_sha256 =
         "2b73a7f87989d167279934de929ff1b7bcda7fe0c82f3cb827832457ca3f2a4a",
     .fixes = steam_entry082_fixes},
    {.kind = journal_kind::entry,
     .number = 83,
     .art = steam_entry083_art,
     .text = steam_entry083,
     .text_sha256 =
         "672901a1d8f532a9b57777dff8552b943d0d63958865b5c70a4ab26437c0b3b7"},
}};

constexpr std::array<journal_entry_fact, 83> treasures_gog_entries{{
    {.kind = journal_kind::entry,
     .number = 1,
     .fragments = gog_entry001,
     .art = gog_entry001_art},
    {.kind = journal_kind::entry, .number = 2, .fragments = gog_entry002},
    {.kind = journal_kind::entry, .number = 3, .fragments = gog_entry003},
    {.kind = journal_kind::entry, .number = 4, .fragments = gog_entry004},
    {.kind = journal_kind::entry, .number = 5, .fragments = gog_entry005},
    {.kind = journal_kind::entry, .number = 6, .fragments = gog_entry006},
    {.kind = journal_kind::entry, .number = 7, .fragments = gog_entry007},
    {.kind = journal_kind::entry, .number = 8, .fragments = gog_entry008},
    {.kind = journal_kind::entry, .number = 9, .fragments = gog_entry009},
    {.kind = journal_kind::entry, .number = 10, .fragments = gog_entry010},
    {.kind = journal_kind::entry, .number = 11, .fragments = gog_entry011},
    {.kind = journal_kind::entry, .number = 12, .fragments = gog_entry012},
    {.kind = journal_kind::entry, .number = 13, .fragments = gog_entry013},
    {.kind = journal_kind::entry, .number = 14, .fragments = gog_entry014},
    {.kind = journal_kind::entry, .number = 15, .fragments = gog_entry015},
    {.kind = journal_kind::entry, .number = 16, .fragments = gog_entry016},
    {.kind = journal_kind::entry, .number = 17, .fragments = gog_entry017},
    {.kind = journal_kind::entry, .number = 18, .fragments = gog_entry018},
    {.kind = journal_kind::entry, .number = 19, .fragments = gog_entry019},
    {.kind = journal_kind::entry, .number = 20, .fragments = gog_entry020},
    {.kind = journal_kind::entry, .number = 21, .fragments = gog_entry021},
    {.kind = journal_kind::entry, .number = 22, .fragments = gog_entry022},
    {.kind = journal_kind::entry, .number = 23, .fragments = gog_entry023},
    {.kind = journal_kind::entry, .number = 24, .fragments = gog_entry024},
    {.kind = journal_kind::entry, .number = 25, .fragments = gog_entry025},
    {.kind = journal_kind::entry, .number = 26, .fragments = gog_entry026},
    {.kind = journal_kind::entry, .number = 27, .fragments = gog_entry027},
    {.kind = journal_kind::entry, .number = 28, .fragments = gog_entry028},
    {.kind = journal_kind::entry, .number = 29, .fragments = gog_entry029},
    {.kind = journal_kind::entry, .number = 30, .fragments = gog_entry030},
    {.kind = journal_kind::entry, .number = 31, .fragments = gog_entry031},
    {.kind = journal_kind::entry, .number = 32, .fragments = gog_entry032},
    {.kind = journal_kind::entry, .number = 33, .fragments = gog_entry033},
    {.kind = journal_kind::entry, .number = 34, .fragments = gog_entry034},
    {.kind = journal_kind::entry, .number = 35, .fragments = gog_entry035},
    {.kind = journal_kind::entry, .number = 36, .fragments = gog_entry036},
    {.kind = journal_kind::entry, .number = 37, .fragments = gog_entry037},
    {.kind = journal_kind::entry, .number = 38, .fragments = gog_entry038},
    {.kind = journal_kind::entry, .number = 39, .fragments = gog_entry039},
    {.kind = journal_kind::entry, .number = 40, .fragments = gog_entry040},
    {.kind = journal_kind::entry, .number = 41, .fragments = gog_entry041},
    {.kind = journal_kind::entry, .number = 42, .fragments = gog_entry042},
    {.kind = journal_kind::entry, .number = 43, .fragments = gog_entry043},
    {.kind = journal_kind::entry, .number = 44, .fragments = gog_entry044},
    {.kind = journal_kind::entry, .number = 45, .fragments = gog_entry045},
    {.kind = journal_kind::entry, .number = 46, .fragments = gog_entry046},
    {.kind = journal_kind::entry, .number = 47, .fragments = gog_entry047},
    {.kind = journal_kind::entry, .number = 48, .fragments = gog_entry048},
    {.kind = journal_kind::entry, .number = 49, .fragments = gog_entry049},
    {.kind = journal_kind::entry, .number = 50, .fragments = gog_entry050},
    {.kind = journal_kind::entry, .number = 51, .fragments = gog_entry051},
    {.kind = journal_kind::entry, .number = 52, .fragments = gog_entry052},
    {.kind = journal_kind::entry, .number = 53, .fragments = gog_entry053},
    {.kind = journal_kind::entry, .number = 54, .fragments = gog_entry054},
    {.kind = journal_kind::entry, .number = 55, .fragments = gog_entry055},
    {.kind = journal_kind::entry, .number = 56, .fragments = gog_entry056},
    {.kind = journal_kind::entry, .number = 57, .fragments = gog_entry057},
    {.kind = journal_kind::entry, .number = 58, .fragments = gog_entry058},
    {.kind = journal_kind::entry, .number = 59, .fragments = gog_entry059},
    {.kind = journal_kind::entry, .number = 60, .fragments = gog_entry060},
    {.kind = journal_kind::entry, .number = 61, .fragments = gog_entry061},
    {.kind = journal_kind::entry, .number = 62, .fragments = gog_entry062},
    {.kind = journal_kind::entry, .number = 63, .fragments = gog_entry063},
    {.kind = journal_kind::entry, .number = 64, .fragments = gog_entry064},
    {.kind = journal_kind::entry,
     .number = 65,
     .fragments = gog_entry065,
     .art = gog_entry065_art},
    {.kind = journal_kind::entry, .number = 66, .fragments = gog_entry066},
    {.kind = journal_kind::entry, .number = 67, .fragments = gog_entry067},
    {.kind = journal_kind::entry, .number = 68, .fragments = gog_entry068},
    {.kind = journal_kind::entry, .number = 69, .fragments = gog_entry069},
    {.kind = journal_kind::entry, .number = 70, .fragments = gog_entry070},
    {.kind = journal_kind::entry, .number = 71, .fragments = gog_entry071},
    {.kind = journal_kind::entry, .number = 72, .fragments = gog_entry072},
    {.kind = journal_kind::entry, .number = 73, .fragments = gog_entry073},
    {.kind = journal_kind::entry, .number = 74, .fragments = gog_entry074},
    {.kind = journal_kind::entry, .number = 75, .fragments = gog_entry075},
    {.kind = journal_kind::entry, .number = 76, .fragments = gog_entry076},
    {.kind = journal_kind::entry, .number = 77, .fragments = gog_entry077},
    {.kind = journal_kind::entry, .number = 78, .fragments = gog_entry078},
    {.kind = journal_kind::entry, .number = 79, .fragments = gog_entry079},
    {.kind = journal_kind::entry, .number = 80, .fragments = gog_entry080},
    {.kind = journal_kind::entry, .number = 81, .fragments = gog_entry081},
    {.kind = journal_kind::entry,
     .number = 82,
     .fragments = gog_entry082,
     .art = gog_entry082_art},
    {.kind = journal_kind::entry,
     .number = 83,
     .fragments = gog_entry083,
     .art = gog_entry083_art},
}};
}  // namespace amberfolio::host::journal_rows
