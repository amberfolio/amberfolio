// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of Treasures of the Savage Frontier's journal, the Steam release's
// document and the GOG release's. journal_facts.h has the reasoning, and
// docs/journal.md section 3 the method.

#include <array>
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

}  // namespace amberfolio::host::journal_rows
