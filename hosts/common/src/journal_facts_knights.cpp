// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of Death Knights of Krynn's journal: journal_facts_krynn.h has what
// they are and how the two stores' documents share them.

#include <array>

#include "amberfolio/host/journal_facts.h"
#include "journal_facts_krynn.h"

namespace amberfolio::host::journal_rows {
namespace {

constexpr std::array<journal_text_fragment, 3> entry001{{
    {.page = 19, .box = {.left = 35, .bottom = 477, .right = 205, .top = 478}},
    {.page = 19,
     .box = {.left = 36, .bottom = 460, .right = 205, .top = 461},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 36, .bottom = 282, .right = 205, .top = 446},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 4> entry001_fixes{{
    {.at = 380, .read = "", .printed = " "},
    {.at = 381, .read = "", .printed = " "},
    {.at = 446, .read = "", .printed = " "},
    {.at = 447, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry002{{
    {.page = 19, .box = {.left = 35, .bottom = 258, .right = 205, .top = 259}},
    {.page = 19,
     .box = {.left = 36, .bottom = 241, .right = 205, .top = 242},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 36, .bottom = 64, .right = 205, .top = 228},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry002_fixes{{
    {.at = 82, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry003{{
    {.page = 19, .box = {.left = 218, .bottom = 477, .right = 400, .top = 478}},
    {.page = 19,
     .box = {.left = 219, .bottom = 264, .right = 400, .top = 463},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry004{{
    {.page = 19, .box = {.left = 217, .bottom = 240, .right = 400, .top = 241}},
    {.page = 19,
     .box = {.left = 219, .bottom = 224, .right = 400, .top = 225},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 219, .bottom = 144, .right = 400, .top = 210},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry005{{
    {.page = 19, .box = {.left = 217, .bottom = 121, .right = 400, .top = 122}},
    {.page = 19,
     .box = {.left = 218, .bottom = 104, .right = 400, .top = 105},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 219, .bottom = 51, .right = 400, .top = 91},
     .begins_paragraph = true},
    {.page = 19, .box = {.left = 428, .bottom = 409, .right = 595, .top = 523}},
}};
constexpr std::array<journal_text_fragment, 3> entry006{{
    {.page = 19, .box = {.left = 427, .bottom = 386, .right = 595, .top = 387}},
    {.page = 19,
     .box = {.left = 429, .bottom = 370, .right = 595, .top = 371},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 428, .bottom = 79, .right = 595, .top = 356},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry006_fixes{{
    {.at = 163, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry007{{
    {.page = 19, .box = {.left = 607, .bottom = 522, .right = 793, .top = 523}},
    {.page = 19,
     .box = {.left = 609, .bottom = 505, .right = 793, .top = 506},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 609, .bottom = 46, .right = 793, .top = 491},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry007_fixes{{
    {.at = 308, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 4> entry008{{
    {.page = 20, .box = {.left = 35, .bottom = 520, .right = 205, .top = 521}},
    {.page = 20,
     .box = {.left = 36, .bottom = 505, .right = 205, .top = 506},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 36, .bottom = 386, .right = 205, .top = 497},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 36, .bottom = 54, .right = 205, .top = 204},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry008_fixes{{
    {.at = 52, .read = "C,", .printed = "G"},
    {.at = 65, .read = "\n\n", .printed = " "},
    {.at = 359, .read = "\n\n", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry009{{
    {.page = 20, .box = {.left = 217, .bottom = 520, .right = 400, .top = 521}},
    {.page = 20,
     .box = {.left = 219, .bottom = 504, .right = 400, .top = 505},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 219, .bottom = 287, .right = 400, .top = 491},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry009_fixes{{
    {.at = 29, .read = "V", .printed = "U"},
    {.at = 31, .read = "V", .printed = "U"},
}};
constexpr std::array<journal_text_fragment, 3> entry010{{
    {.page = 20, .box = {.left = 217, .bottom = 262, .right = 400, .top = 263}},
    {.page = 20,
     .box = {.left = 218, .bottom = 247, .right = 400, .top = 248},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 218, .bottom = 81, .right = 400, .top = 239},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 6> entry010_fixes{{
    {.at = 26, .read = "Q", .printed = "G"},
    {.at = 33, .read = "Q", .printed = "G"},
    {.at = 69, .read = "\n\n", .printed = " "},
    {.at = 169, .read = "rn", .printed = "m"},
    {.at = 222, .read = " ", .printed = "\n\n"},
    {.at = 257, .read = "\n\n", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 4> entry011{{
    {.page = 20, .box = {.left = 425, .bottom = 519, .right = 595, .top = 520}},
    {.page = 20,
     .box = {.left = 427, .bottom = 504, .right = 595, .top = 505},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 427, .bottom = 319, .right = 595, .top = 491},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 427, .bottom = 280, .right = 595, .top = 313},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 4> entry011_fixes{{
    {.at = 102, .read = " ", .printed = "\n\n"},
    {.at = 137, .read = "\n\n", .printed = " "},
    {.at = 326, .read = " ", .printed = "\n\n"},
    {.at = 494, .read = "\n\n", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry012{{
    {.page = 20, .box = {.left = 426, .bottom = 255, .right = 595, .top = 256}},
    {.page = 20,
     .box = {.left = 427, .bottom = 240, .right = 595, .top = 241},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 428, .bottom = 62, .right = 595, .top = 232},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry012_fixes{{
    {.at = 75, .read = "-\n\n", .printed = ""},
    {.at = 388, .read = " ", .printed = "\n\n"},
    {.at = 416, .read = "\n\n", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry014{{
    {.page = 20, .box = {.left = 606, .bottom = 521, .right = 793, .top = 522}},
    {.page = 20,
     .box = {.left = 608, .bottom = 506, .right = 793, .top = 507},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 608, .bottom = 379, .right = 793, .top = 492},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry015{{
    {.page = 20, .box = {.left = 607, .bottom = 354, .right = 793, .top = 355}},
    {.page = 20,
     .box = {.left = 608, .bottom = 339, .right = 793, .top = 340},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 608, .bottom = 49, .right = 793, .top = 325},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 7> entry015_fixes{{
    {.at = 33, .read = "V", .printed = "U"},
    {.at = 35, .read = " ", .printed = "-"},
    {.at = 149, .read = " ", .printed = "-"},
    {.at = 295, .read = " '", .printed = "\n\n\""},
    {.at = 328, .read = "\n\n", .printed = " "},
    {.at = 468, .read = " ", .printed = "\n\n"},
    {.at = 501, .read = "\n\n", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry016{{
    {.page = 21, .box = {.left = 35, .bottom = 524, .right = 205, .top = 525}},
    {.page = 21,
     .box = {.left = 37, .bottom = 508, .right = 205, .top = 509},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 36, .bottom = 376, .right = 205, .top = 494},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry017{{
    {.page = 21, .box = {.left = 34, .bottom = 352, .right = 205, .top = 353}},
    {.page = 21,
     .box = {.left = 36, .bottom = 336, .right = 205, .top = 337},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 34, .bottom = 46, .right = 205, .top = 322},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry017_fixes{{
    {.at = 27, .read = "is ", .printed = ""},
    {.at = 31, .read = " ", .printed = "ST"},
}};
constexpr std::array<journal_text_fragment, 3> entry018{{
    {.page = 21, .box = {.left = 218, .bottom = 524, .right = 400, .top = 525}},
    {.page = 21,
     .box = {.left = 219, .bottom = 507, .right = 400, .top = 508},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 218, .bottom = 180, .right = 400, .top = 493},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry019{{
    {.page = 21, .box = {.left = 216, .bottom = 157, .right = 400, .top = 158}},
    {.page = 21,
     .box = {.left = 217, .bottom = 141, .right = 400, .top = 142},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 217, .bottom = 48, .right = 400, .top = 127},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 426, .bottom = 469, .right = 595, .top = 522},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry019_fixes{{
    {.at = 22, .read = "I", .printed = "L"},
    {.at = 36, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 3> entry020{{
    {.page = 21, .box = {.left = 425, .bottom = 445, .right = 595, .top = 446}},
    {.page = 21,
     .box = {.left = 427, .bottom = 429, .right = 595, .top = 430},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 426, .bottom = 95, .right = 595, .top = 415},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry021{{
    {.page = 21, .box = {.left = 606, .bottom = 521, .right = 793, .top = 522}},
    {.page = 21,
     .box = {.left = 607, .bottom = 504, .right = 793, .top = 505},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 608, .bottom = 320, .right = 793, .top = 490},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry022{{
    {.page = 21, .box = {.left = 607, .bottom = 297, .right = 793, .top = 298}},
    {.page = 21,
     .box = {.left = 608, .bottom = 280, .right = 793, .top = 281},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 608, .bottom = 35, .right = 793, .top = 266},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 39, .bottom = 446, .right = 205, .top = 524},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry022_fixes{{
    {.at = 274, .read = "p", .printed = "g"},
    {.at = 364, .read = "'", .printed = "\""},
    {.at = 455, .read = "p", .printed = "g"},
}};
constexpr std::array<journal_text_fragment, 3> entry023{{
    {.page = 22, .box = {.left = 38, .bottom = 421, .right = 205, .top = 423}},
    {.page = 22,
     .box = {.left = 39, .bottom = 405, .right = 205, .top = 406},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 38, .bottom = 286, .right = 205, .top = 391},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry024{{
    {.page = 22, .box = {.left = 36, .bottom = 263, .right = 205, .top = 264}},
    {.page = 22,
     .box = {.left = 38, .bottom = 247, .right = 205, .top = 248},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 37, .bottom = 56, .right = 205, .top = 232},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 223, .bottom = 495, .right = 400, .top = 523},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry025{{
    {.page = 22, .box = {.left = 221, .bottom = 472, .right = 400, .top = 474}},
    {.page = 22,
     .box = {.left = 222, .bottom = 456, .right = 400, .top = 457},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 222, .bottom = 342, .right = 400, .top = 442},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 5> entry025_fixes{{
    {.at = 28, .read = " I ", .printed = "T"},
    {.at = 61, .read = "", .printed = " "},
    {.at = 62, .read = "", .printed = " "},
    {.at = 229, .read = "", .printed = " "},
    {.at = 230, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry026{{
    {.page = 22, .box = {.left = 220, .bottom = 318, .right = 400, .top = 319}},
    {.page = 22,
     .box = {.left = 221, .bottom = 302, .right = 400, .top = 303},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 219, .bottom = 98, .right = 400, .top = 288},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry027{{
    {.page = 22, .box = {.left = 218, .bottom = 74, .right = 400, .top = 75}},
    {.page = 22,
     .box = {.left = 219, .bottom = 58, .right = 400, .top = 59},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 219, .bottom = 30, .right = 400, .top = 44},
     .begins_paragraph = true},
    {.page = 22, .box = {.left = 429, .bottom = 378, .right = 595, .top = 522}},
}};
constexpr std::array<journal_text_fragment, 3> entry028{{
    {.page = 22, .box = {.left = 428, .bottom = 355, .right = 595, .top = 356}},
    {.page = 22,
     .box = {.left = 429, .bottom = 338, .right = 595, .top = 339},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 429, .bottom = 155, .right = 595, .top = 324},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry028_fixes{{
    {.at = 396, .read = "", .printed = " "},
    {.at = 397, .read = "", .printed = " "},
    {.at = 464, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 4> entry029{{
    {.page = 22, .box = {.left = 429, .bottom = 131, .right = 595, .top = 132}},
    {.page = 22,
     .box = {.left = 430, .bottom = 115, .right = 595, .top = 116},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 430, .bottom = 49, .right = 595, .top = 101},
     .begins_paragraph = true},
    {.page = 22, .box = {.left = 610, .bottom = 456, .right = 793, .top = 523}},
}};
constexpr std::array<journal_text_fix, 2> entry029_fixes{{
    {.at = 46, .read = "'", .printed = "\""},
    {.at = 122, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry030{{
    {.page = 22, .box = {.left = 609, .bottom = 260, .right = 793, .top = 261}},
    {.page = 22,
     .box = {.left = 611, .bottom = 244, .right = 793, .top = 245},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 611, .bottom = 87, .right = 793, .top = 230},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 5> entry031{{
    {.page = 23, .box = {.left = 37, .bottom = 519, .right = 205, .top = 520}},
    {.page = 23,
     .box = {.left = 38, .bottom = 503, .right = 205, .top = 504},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 38, .bottom = 461, .right = 205, .top = 489},
     .begins_paragraph = true},
    {.page = 23, .box = {.left = 34, .bottom = 91, .right = 205, .top = 268}},
    {.page = 23, .box = {.left = 221, .bottom = 480, .right = 400, .top = 520}},
}};
constexpr std::array<journal_text_fix, 3> entry031_fixes{{
    {.at = 18, .read = "C/", .printed = "G"},
    {.at = 106, .read = "Ca", .printed = "G"},
    {.at = 560, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry032{{
    {.page = 23, .box = {.left = 219, .bottom = 456, .right = 400, .top = 457}},
    {.page = 23,
     .box = {.left = 220, .bottom = 440, .right = 400, .top = 441},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 219, .bottom = 360, .right = 400, .top = 426},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry033{{
    {.page = 23, .box = {.left = 218, .bottom = 336, .right = 400, .top = 337}},
    {.page = 23,
     .box = {.left = 220, .bottom = 320, .right = 400, .top = 321},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 217, .bottom = 38, .right = 400, .top = 305},
     .begins_paragraph = true},
    {.page = 23, .box = {.left = 426, .bottom = 490, .right = 595, .top = 517}},
}};
constexpr std::array<journal_text_fix, 2> entry033_fixes{{
    {.at = 19, .read = " ", .printed = ""},
    {.at = 534, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 3> entry034{{
    {.page = 23, .box = {.left = 425, .bottom = 466, .right = 595, .top = 467}},
    {.page = 23,
     .box = {.left = 426, .bottom = 450, .right = 595, .top = 451},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 426, .bottom = 219, .right = 595, .top = 436},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry035{{
    {.page = 23, .box = {.left = 426, .bottom = 195, .right = 595, .top = 196}},
    {.page = 23,
     .box = {.left = 428, .bottom = 179, .right = 595, .top = 180},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 428, .bottom = 40, .right = 595, .top = 165},
     .begins_paragraph = true},
    {.page = 23, .box = {.left = 607, .bottom = 430, .right = 793, .top = 518}},
}};
constexpr std::array<journal_text_fragment, 3> entry036{{
    {.page = 23, .box = {.left = 606, .bottom = 406, .right = 793, .top = 408}},
    {.page = 23,
     .box = {.left = 608, .bottom = 390, .right = 793, .top = 391},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 608, .bottom = 83, .right = 793, .top = 376},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry036_fixes{{
    {.at = 230, .read = "", .printed = "-"},
    {.at = 409, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry037{{
    {.page = 24, .box = {.left = 39, .bottom = 519, .right = 205, .top = 521}},
    {.page = 24,
     .box = {.left = 40, .bottom = 504, .right = 205, .top = 505},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry037_fixes{{
    {.at = 21, .read = "/", .printed = ""},
    {.at = 23, .read = " ", .printed = "'"},
}};
constexpr std::array<journal_text_fragment, 3> entry038{{
    {.page = 24, .box = {.left = 37, .bottom = 233, .right = 205, .top = 234}},
    {.page = 24,
     .box = {.left = 39, .bottom = 217, .right = 205, .top = 218},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 37, .bottom = 43, .right = 205, .top = 203},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry039{{
    {.page = 24, .box = {.left = 221, .bottom = 518, .right = 400, .top = 519}},
    {.page = 24,
     .box = {.left = 223, .bottom = 502, .right = 400, .top = 503},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 222, .bottom = 331, .right = 400, .top = 488},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry040{{
    {.page = 24, .box = {.left = 220, .bottom = 307, .right = 400, .top = 308}},
    {.page = 24,
     .box = {.left = 221, .bottom = 291, .right = 400, .top = 292},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 221, .bottom = 133, .right = 400, .top = 277},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry040_fixes{{
    {.at = 26, .read = "!s", .printed = "'S"},
}};
constexpr std::array<journal_text_fragment, 4> entry041{{
    {.page = 24, .box = {.left = 219, .bottom = 110, .right = 400, .top = 111}},
    {.page = 24,
     .box = {.left = 221, .bottom = 94, .right = 400, .top = 95},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 220, .bottom = 28, .right = 400, .top = 80},
     .begins_paragraph = true},
    {.page = 24, .box = {.left = 428, .bottom = 227, .right = 595, .top = 522}},
}};
constexpr std::array<journal_text_fix, 1> entry041_fixes{{
    {.at = 25, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 4> entry042{{
    {.page = 24, .box = {.left = 429, .bottom = 203, .right = 595, .top = 204}},
    {.page = 24,
     .box = {.left = 431, .bottom = 186, .right = 595, .top = 187},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 431, .bottom = 31, .right = 595, .top = 173},
     .begins_paragraph = true},
    {.page = 24, .box = {.left = 609, .bottom = 306, .right = 793, .top = 523}},
}};
constexpr std::array<journal_text_fix, 2> entry042_fixes{{
    {.at = 27, .read = "'", .printed = "\""},
    {.at = 540, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 3> entry043{{
    {.page = 24, .box = {.left = 610, .bottom = 282, .right = 793, .top = 283}},
    {.page = 24,
     .box = {.left = 611, .bottom = 266, .right = 793, .top = 267},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 611, .bottom = 42, .right = 793, .top = 252},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry043_fixes{{
    {.at = 169, .read = "ou", .printed = "OU"},
    {.at = 451, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 1> entry044{{
    {.page = 25, .box = {.left = 37, .bottom = 513, .right = 205, .top = 514}},
}};
constexpr std::array<journal_text_fix, 1> entry044_fixes{{
    {.at = 16, .read = " ", .printed = "\n\n"},
}};
constexpr std::array<journal_text_fragment, 5> entry045{{
    {.page = 25, .box = {.left = 37, .bottom = 106, .right = 205, .top = 107}},
    {.page = 25,
     .box = {.left = 39, .bottom = 84, .right = 205, .top = 85},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 38, .bottom = 44, .right = 205, .top = 70},
     .begins_paragraph = true},
    {.page = 25, .box = {.left = 221, .bottom = 29, .right = 400, .top = 108}},
    {.page = 25,
     .box = {.left = 428, .bottom = 458, .right = 595, .top = 524},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry045_fixes{{
    {.at = 39, .read = "'", .printed = "\""},
    {.at = 536, .read = "C", .printed = "G"},
    {.at = 538, .read = "o", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry046{{
    {.page = 25, .box = {.left = 427, .bottom = 434, .right = 595, .top = 435}},
    {.page = 25,
     .box = {.left = 429, .bottom = 418, .right = 595, .top = 419},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 429, .bottom = 299, .right = 595, .top = 404},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry047{{
    {.page = 25, .box = {.left = 428, .bottom = 275, .right = 595, .top = 276}},
    {.page = 25,
     .box = {.left = 429, .bottom = 259, .right = 595, .top = 260},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 430, .bottom = 179, .right = 595, .top = 245},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 4> entry047_fixes{{
    {.at = 30, .read = " ", .printed = "'"},
    {.at = 141, .read = "", .printed = " "},
    {.at = 142, .read = "", .printed = " "},
    {.at = 163, .read = "", .printed = " - "},
}};
constexpr std::array<journal_text_fragment, 4> entry048{{
    {.page = 25, .box = {.left = 429, .bottom = 156, .right = 595, .top = 157}},
    {.page = 25,
     .box = {.left = 430, .bottom = 139, .right = 595, .top = 140},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 431, .bottom = 60, .right = 595, .top = 125},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 609, .bottom = 373, .right = 793, .top = 525},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry049{{
    {.page = 25, .box = {.left = 608, .bottom = 349, .right = 793, .top = 350}},
    {.page = 25,
     .box = {.left = 610, .bottom = 333, .right = 793, .top = 334},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 610, .bottom = 142, .right = 793, .top = 319},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry050{{
    {.page = 25, .box = {.left = 610, .bottom = 118, .right = 793, .top = 119}},
    {.page = 25,
     .box = {.left = 611, .bottom = 102, .right = 793, .top = 103},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 612, .bottom = 48, .right = 793, .top = 88},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 40, .bottom = 373, .right = 205, .top = 526},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry050_fixes{{
    {.at = 389, .read = "t", .printed = "l"},
}};
constexpr std::array<journal_text_fragment, 3> entry051{{
    {.page = 26, .box = {.left = 39, .bottom = 350, .right = 205, .top = 351}},
    {.page = 26,
     .box = {.left = 40, .bottom = 334, .right = 205, .top = 335},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 39, .bottom = 60, .right = 205, .top = 320},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry051_fixes{{
    {.at = 204, .read = "", .printed = " "},
    {.at = 205, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry052{{
    {.page = 26, .box = {.left = 222, .bottom = 522, .right = 400, .top = 523}},
    {.page = 26,
     .box = {.left = 224, .bottom = 506, .right = 400, .top = 507},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 223, .bottom = 387, .right = 400, .top = 492},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry053{{
    {.page = 26, .box = {.left = 222, .bottom = 363, .right = 400, .top = 364}},
    {.page = 26,
     .box = {.left = 222, .bottom = 347, .right = 400, .top = 348},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 222, .bottom = 103, .right = 400, .top = 333},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry054{{
    {.page = 26, .box = {.left = 425, .bottom = 522, .right = 595, .top = 524}},
    {.page = 26,
     .box = {.left = 426, .bottom = 506, .right = 595, .top = 507},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 426, .bottom = 150, .right = 595, .top = 492},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry055{{
    {.page = 26, .box = {.left = 428, .bottom = 126, .right = 595, .top = 128}},
    {.page = 26,
     .box = {.left = 429, .bottom = 110, .right = 595, .top = 111},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 429, .bottom = 44, .right = 595, .top = 96},
     .begins_paragraph = true},
    {.page = 26, .box = {.left = 607, .bottom = 498, .right = 793, .top = 526}},
}};
constexpr std::array<journal_text_fragment, 3> entry056{{
    {.page = 26, .box = {.left = 607, .bottom = 302, .right = 793, .top = 304}},
    {.page = 26,
     .box = {.left = 608, .bottom = 286, .right = 793, .top = 287},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 609, .bottom = 69, .right = 793, .top = 272},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry056_fixes{{
    {.at = 522, .read = "ou", .printed = "OU"},
}};
constexpr std::array<journal_text_fragment, 3> entry057{{
    {.page = 27, .box = {.left = 38, .bottom = 526, .right = 205, .top = 527}},
    {.page = 27,
     .box = {.left = 40, .bottom = 509, .right = 205, .top = 510},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 36, .bottom = 254, .right = 205, .top = 495},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry058{{
    {.page = 27, .box = {.left = 34, .bottom = 231, .right = 205, .top = 232}},
    {.page = 27,
     .box = {.left = 36, .bottom = 214, .right = 205, .top = 215},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 34, .bottom = 46, .right = 205, .top = 201},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry058_fixes{{
    {.at = 58, .read = " ", .printed = "\n\n"},
    {.at = 78, .read = " ", .printed = "\n\n"},
}};
constexpr std::array<journal_text_fragment, 3> entry059{{
    {.page = 27, .box = {.left = 220, .bottom = 524, .right = 400, .top = 525}},
    {.page = 27,
     .box = {.left = 222, .bottom = 507, .right = 400, .top = 508},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 219, .bottom = 258, .right = 400, .top = 493},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry060{{
    {.page = 27, .box = {.left = 217, .bottom = 234, .right = 400, .top = 236}},
    {.page = 27,
     .box = {.left = 218, .bottom = 218, .right = 400, .top = 219},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 217, .bottom = 66, .right = 400, .top = 205},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 423, .bottom = 468, .right = 595, .top = 521},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry061{{
    {.page = 27, .box = {.left = 423, .bottom = 444, .right = 595, .top = 446}},
    {.page = 27,
     .box = {.left = 425, .bottom = 428, .right = 595, .top = 429},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 424, .bottom = 185, .right = 595, .top = 414},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry061_fixes{{
    {.at = 504, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 4> entry062{{
    {.page = 27, .box = {.left = 424, .bottom = 161, .right = 595, .top = 162}},
    {.page = 27,
     .box = {.left = 425, .bottom = 145, .right = 595, .top = 146},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 425, .bottom = 53, .right = 595, .top = 131},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 605, .bottom = 417, .right = 793, .top = 522},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry063{{
    {.page = 27, .box = {.left = 604, .bottom = 393, .right = 793, .top = 394}},
    {.page = 27,
     .box = {.left = 606, .bottom = 377, .right = 793, .top = 378},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 605, .bottom = 159, .right = 793, .top = 363},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry064{{
    {.page = 27, .box = {.left = 605, .bottom = 135, .right = 793, .top = 136}},
    {.page = 27,
     .box = {.left = 606, .bottom = 119, .right = 793, .top = 120},
     .begins_paragraph = true},
    {.page = 27,
     .box = {.left = 606, .bottom = 66, .right = 793, .top = 105},
     .begins_paragraph = true},
    {.page = 28,
     .box = {.left = 37, .bottom = 431, .right = 205, .top = 523},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry065{{
    {.page = 28, .box = {.left = 35, .bottom = 407, .right = 205, .top = 408}},
    {.page = 28,
     .box = {.left = 36, .bottom = 390, .right = 205, .top = 391},
     .begins_paragraph = true},
    {.page = 28,
     .box = {.left = 36, .bottom = 88, .right = 205, .top = 377},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 9> entry065_fixes{{
    {.at = 39, .read = "\"", .printed = ""},
    {.at = 103, .read = "", .printed = " "},
    {.at = 147, .read = "\"", .printed = ""},
    {.at = 305, .read = "", .printed = " "},
    {.at = 347, .read = "", .printed = " "},
    {.at = 376, .read = "Q", .printed = "G"},
    {.at = 433, .read = " ", .printed = ""},
    {.at = 440, .read = " ", .printed = ""},
    {.at = 665, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry066{{
    {.page = 28, .box = {.left = 218, .bottom = 520, .right = 400, .top = 521}},
    {.page = 28,
     .box = {.left = 220, .bottom = 504, .right = 400, .top = 505},
     .begins_paragraph = true},
    {.page = 28,
     .box = {.left = 219, .bottom = 174, .right = 400, .top = 490},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry066_fixes{{
    {.at = 286, .read = "", .printed = " - "},
    {.at = 450, .read = "", .printed = " "},
}};

/// The items as both stores have them, without their pictures.
constexpr std::array<journal_entry_fact, 65> items{{
    {.kind = journal_kind::entry,
     .number = 1,
     .text = entry001,
     .text_sha256 =
         "2a822b65a4fe491e560d8c32e82c4a506e23eb5f56c552ae6c3964cf9bdc7fdf",
     .fixes = entry001_fixes},
    {.kind = journal_kind::entry,
     .number = 2,
     .text = entry002,
     .text_sha256 =
         "54b92c81c68cc3a1959417d5f02160dcd3179c4bfbf7ff6c1f209c28a4741ef4",
     .fixes = entry002_fixes},
    {.kind = journal_kind::entry,
     .number = 3,
     .text = entry003,
     .text_sha256 =
         "ed877c7422d357647691046c80a3f6c60d9cfa049b6a64b855a49197de3b628a"},
    {.kind = journal_kind::entry,
     .number = 4,
     .text = entry004,
     .text_sha256 =
         "c8ddbf7d3bb973faef589471bf98e24e2eba43786ec369db46d8ea39c88e1fb9"},
    {.kind = journal_kind::entry,
     .number = 5,
     .text = entry005,
     .text_sha256 =
         "d1cab1faff0d461ff0c64c24336d31e037a3807ada9334d9e85220cdf69af325"},
    {.kind = journal_kind::entry,
     .number = 6,
     .text = entry006,
     .text_sha256 =
         "36dfeb14da3ef5c797f0e42144b9d6b8fadfbbeb8c3bc65fcbaea219808b840e",
     .fixes = entry006_fixes},
    {.kind = journal_kind::entry,
     .number = 7,
     .text = entry007,
     .text_sha256 =
         "b0df5c65d670f83e803a5cb9b02ff93c5d1b2ea4df223f716c79e90e9e45f145",
     .fixes = entry007_fixes},
    {.kind = journal_kind::entry,
     .number = 8,
     .text = entry008,
     .text_sha256 =
         "4f0143c6fd4637e87e7f3064a6480c8b3a445122657b151aa1bbaf02ae20b45e",
     .fixes = entry008_fixes},
    {.kind = journal_kind::entry,
     .number = 9,
     .text = entry009,
     .text_sha256 =
         "30d5333d1134a5f01dcba2837ea721342701ef2fd093d27cad351aebae68ebcb",
     .fixes = entry009_fixes},
    {.kind = journal_kind::entry,
     .number = 10,
     .text = entry010,
     .text_sha256 =
         "e832cc269affa96da571464d8ebfccf828e9bd4b5feac7e0958a6b7777417ce2",
     .fixes = entry010_fixes},
    {.kind = journal_kind::entry,
     .number = 11,
     .text = entry011,
     .text_sha256 =
         "8f4452e0efc7f5d2c374f1b94e2f5a63ea4c1e07cd5cd9931c8ecc3f6b78db91",
     .fixes = entry011_fixes},
    {.kind = journal_kind::entry,
     .number = 12,
     .text = entry012,
     .text_sha256 =
         "cb940a190f1ab581ff005f4129e1fd4a4c9651d04547a396531b34e89a7f23f9",
     .fixes = entry012_fixes},
    {.kind = journal_kind::entry,
     .number = 14,
     .text = entry014,
     .text_sha256 =
         "85b6a6b9e76c95680bbb85336af20834a88636570eda5e6a66bfe5f90739b62c"},
    {.kind = journal_kind::entry,
     .number = 15,
     .text = entry015,
     .text_sha256 =
         "76cf34f6244bdbbe644fc1265363610f5c8d6057dcc95b15aa5d11dacb7ed50d",
     .fixes = entry015_fixes},
    {.kind = journal_kind::entry,
     .number = 16,
     .text = entry016,
     .text_sha256 =
         "e1b2d932e8c23a880b24239899802e2f940f974f476f1a82b068c356cc0f784f"},
    {.kind = journal_kind::entry,
     .number = 17,
     .text = entry017,
     .text_sha256 =
         "2958e99b07006703fc54bfd417930bbd1043400c25e04d22074bf88b8f7015a1",
     .fixes = entry017_fixes},
    {.kind = journal_kind::entry,
     .number = 18,
     .text = entry018,
     .text_sha256 =
         "bb0c5c016a9cc97e7943829d9062d723a15791590190b2c02506f15b0cea2561"},
    {.kind = journal_kind::entry,
     .number = 19,
     .text = entry019,
     .text_sha256 =
         "f7ed45e70229a794d0c276fc00b629f15fa2745f8921d78ac5e83f15ae1efea1",
     .fixes = entry019_fixes},
    {.kind = journal_kind::entry,
     .number = 20,
     .text = entry020,
     .text_sha256 =
         "21f3d719ad3cb493bfcb6264d0a1d944fefff1db20cebd09def8edcf836f942d"},
    {.kind = journal_kind::entry,
     .number = 21,
     .text = entry021,
     .text_sha256 =
         "c2ddc3f4e8d0e2755c8bc69ef0b677ebff7c7a9bb63bd66a7890c755c4d65d1d"},
    {.kind = journal_kind::entry,
     .number = 22,
     .text = entry022,
     .text_sha256 =
         "56222d331e21549ec553bc73c7adcf1d20beb78ad707042789ff135d2a4c583d",
     .fixes = entry022_fixes},
    {.kind = journal_kind::entry,
     .number = 23,
     .text = entry023,
     .text_sha256 =
         "581aa28986dd7df2afc2a1de5e0ad664d7eaab9a8a231bada9ce144a9e9a21a1"},
    {.kind = journal_kind::entry,
     .number = 24,
     .text = entry024,
     .text_sha256 =
         "30d1725182ca76bc8f0d9cedf5cbbf2d08e1f5621a9ab79b7a9925a61ed824ad"},
    {.kind = journal_kind::entry,
     .number = 25,
     .text = entry025,
     .text_sha256 =
         "e99574abea9a2081fb6487185dec289f66371dc50d3e5003a6e2d4d784fd1e8b",
     .fixes = entry025_fixes},
    {.kind = journal_kind::entry,
     .number = 26,
     .text = entry026,
     .text_sha256 =
         "89e7457401879a53e8e1c6ef3b0928df931b2011136cfe54eab8f441e2b5670b"},
    {.kind = journal_kind::entry,
     .number = 27,
     .text = entry027,
     .text_sha256 =
         "924dcde201afd5001eda651104ee01e11768009ba9fed025b5c7d4a35cd2786e"},
    {.kind = journal_kind::entry,
     .number = 28,
     .text = entry028,
     .text_sha256 =
         "fa09b6db3d08838886125649b08674de5c83f84b76b49545d82ef46d48d23863",
     .fixes = entry028_fixes},
    {.kind = journal_kind::entry,
     .number = 29,
     .text = entry029,
     .text_sha256 =
         "f678b812f1edd8bde5f30d99936424a6c960f64674cd8a3e674e7d0a594c4c62",
     .fixes = entry029_fixes},
    {.kind = journal_kind::entry,
     .number = 30,
     .text = entry030,
     .text_sha256 =
         "c79d23ac2c9ce8cded4d36eb7e264a0a4d9d34a38bd6a480fc7c7fe69d87c92d"},
    {.kind = journal_kind::entry,
     .number = 31,
     .text = entry031,
     .text_sha256 =
         "3f442664f6a95216d458f1fee38df304671579317831658f121a0523a9c8ddba",
     .fixes = entry031_fixes},
    {.kind = journal_kind::entry,
     .number = 32,
     .text = entry032,
     .text_sha256 =
         "e7e127530b275e719098f761f9a09cc61e6f3867579a59f7da3c9d60ae120e09"},
    {.kind = journal_kind::entry,
     .number = 33,
     .text = entry033,
     .text_sha256 =
         "0091656c84bcda258fa48b6c197749811ad1a3b0d51cf061aa2f30fc59b18883",
     .fixes = entry033_fixes},
    {.kind = journal_kind::entry,
     .number = 34,
     .text = entry034,
     .text_sha256 =
         "74da372a039dada58b873935a7d37f25f07af7727fa5cf70d25dfdabca6e4cd8"},
    {.kind = journal_kind::entry,
     .number = 35,
     .text = entry035,
     .text_sha256 =
         "a69113af3dd3a2fabb1689b6c5de999fd4ff47caa548d3cadda26a828a259e0e"},
    {.kind = journal_kind::entry,
     .number = 36,
     .text = entry036,
     .text_sha256 =
         "935011bf7d84464bbfc0b44087e5da9b06de7ad558a58d76083881897cd87469",
     .fixes = entry036_fixes},
    {.kind = journal_kind::entry,
     .number = 37,
     .text = entry037,
     .text_sha256 =
         "f321608fadf9a3dfe3b23919225b266c2d5feb6ae95de573ce49a894e270fedf",
     .fixes = entry037_fixes},
    {.kind = journal_kind::entry,
     .number = 38,
     .text = entry038,
     .text_sha256 =
         "89b86798c3f82857947e948d4b6e109b440306a67f6c8828a48c3eb9eb91e54a"},
    {.kind = journal_kind::entry,
     .number = 39,
     .text = entry039,
     .text_sha256 =
         "17889d22b553d3e124f731fccdc3bc21e5ae4fb72167f50301a030222d69c22d"},
    {.kind = journal_kind::entry,
     .number = 40,
     .text = entry040,
     .text_sha256 =
         "dbda4d3224c298b3821a74e41a376a0bc5daa6af077f8ab3dd892c957dc6f027",
     .fixes = entry040_fixes},
    {.kind = journal_kind::entry,
     .number = 41,
     .text = entry041,
     .text_sha256 =
         "770b60b9fc38d1a62e5e1a3631fe4b31aa8a97837144b7c7d39f0150f150995e",
     .fixes = entry041_fixes},
    {.kind = journal_kind::entry,
     .number = 42,
     .text = entry042,
     .text_sha256 =
         "d921ce9997b7b2b5d0448abd234b0b8956f86836992f1471e4545660cc95ab7f",
     .fixes = entry042_fixes},
    {.kind = journal_kind::entry,
     .number = 43,
     .text = entry043,
     .text_sha256 =
         "c2f2a34b20dcd2ebc580233fd94d69ff0d5358133f85c47f21e6ba6528bee6a3",
     .fixes = entry043_fixes},
    {.kind = journal_kind::entry,
     .number = 44,
     .text = entry044,
     .text_sha256 =
         "0851dcecd17e1b38d6641088582b2fa9ed0a947b55a6d8356f35ecf344c338ee",
     .fixes = entry044_fixes},
    {.kind = journal_kind::entry,
     .number = 45,
     .text = entry045,
     .text_sha256 =
         "781f1e1ae86feeaaf4ed3c67ead35a9d4184a30eb30fef37d4fb376f7aa3037d",
     .fixes = entry045_fixes},
    {.kind = journal_kind::entry,
     .number = 46,
     .text = entry046,
     .text_sha256 =
         "b7cf5fc411faf67c9ea1937250fc926934a7a776364514719bf426345ee09b30"},
    {.kind = journal_kind::entry,
     .number = 47,
     .text = entry047,
     .text_sha256 =
         "c8d8c5fd5937b5ee5236841b0d90c65378c0d93273b65af4f81b3dfa29b5b2d1",
     .fixes = entry047_fixes},
    {.kind = journal_kind::entry,
     .number = 48,
     .text = entry048,
     .text_sha256 =
         "047806a3cb2df7dcc65848e23b6ac9761982ecf6dd13c784f58cafa2a8b4c6ea"},
    {.kind = journal_kind::entry,
     .number = 49,
     .text = entry049,
     .text_sha256 =
         "ffd5791e9cafcce5d0cef16d0cadadf83e46fb9db31dd861db535f23ec895d2f"},
    {.kind = journal_kind::entry,
     .number = 50,
     .text = entry050,
     .text_sha256 =
         "bc3daab1dcf0a236467597d6483b3ccf978f0bd0df1d92b571371c5b0108329d",
     .fixes = entry050_fixes},
    {.kind = journal_kind::entry,
     .number = 51,
     .text = entry051,
     .text_sha256 =
         "93ca30b783fae6af51e9e62365845ea5f147671328fb3c6a383d3edc3fb4819b",
     .fixes = entry051_fixes},
    {.kind = journal_kind::entry,
     .number = 52,
     .text = entry052,
     .text_sha256 =
         "12d52a650dc96eed4b9fb16085b16ae73ae391a7330f42d1197be06c700de80b"},
    {.kind = journal_kind::entry,
     .number = 53,
     .text = entry053,
     .text_sha256 =
         "051d456541c9cd0c192484458e499153b7396634013e68628b2dbba2a50ef838"},
    {.kind = journal_kind::entry,
     .number = 54,
     .text = entry054,
     .text_sha256 =
         "aa1d9f2be2d8a45b17efdb3a0154e3e268c3a15048e61e11d6c15b447d3f5dbf"},
    {.kind = journal_kind::entry,
     .number = 55,
     .text = entry055,
     .text_sha256 =
         "001e7d45b04c748dbd05bf482eef9ccf1c96649ae0afa33e999956c0fd5f6a69"},
    {.kind = journal_kind::entry,
     .number = 56,
     .text = entry056,
     .text_sha256 =
         "3b9f68cef8670af367291b42d2b3f9e582a1865d940c39d370e67476d5200276",
     .fixes = entry056_fixes},
    {.kind = journal_kind::entry,
     .number = 57,
     .text = entry057,
     .text_sha256 =
         "53de84cb82cb9f33465394d927627a48d1f5a5567d54cb69f9e862d0482ce31d"},
    {.kind = journal_kind::entry,
     .number = 58,
     .text = entry058,
     .text_sha256 =
         "33d8d1ffda0a21102651d5ef6c262e545e6442f3488134d1a6b9491dc67fce28",
     .fixes = entry058_fixes},
    {.kind = journal_kind::entry,
     .number = 59,
     .text = entry059,
     .text_sha256 =
         "2bc6947a2066e8f5c3a5a44ead8fad71e7f24ee82575ea0873dcbb0150396a4c"},
    {.kind = journal_kind::entry,
     .number = 60,
     .text = entry060,
     .text_sha256 =
         "b00e37896e24ad51b1835cda44299487f2dcf13e5057912f915a0bb9a7a55427"},
    {.kind = journal_kind::entry,
     .number = 61,
     .text = entry061,
     .text_sha256 =
         "52d250f1a7e57bfce12fee6424dd2cf9658c642ca129950772285556dbea12af",
     .fixes = entry061_fixes},
    {.kind = journal_kind::entry,
     .number = 62,
     .text = entry062,
     .text_sha256 =
         "50b265e3009fda34144b18052ce97271b97b0aeb2f023a6fa46e74277c733946"},
    {.kind = journal_kind::entry,
     .number = 63,
     .text = entry063,
     .text_sha256 =
         "e3d3da9df8bfcff7388d82db15518d9d583aa0a2d23e62e2163ca10e0f779523"},
    {.kind = journal_kind::entry,
     .number = 64,
     .text = entry064,
     .text_sha256 =
         "3fb18546cedbca33f6bfa776ccad9acaba0d17e3adfa89efdca41109370e8f02"},
    {.kind = journal_kind::entry,
     .number = 65,
     .text = entry065,
     .text_sha256 =
         "7e9b9c58e69b45ebefcad0836e17eb77575bc5310697ac54d9a4670151a4b8a6",
     .fixes = entry065_fixes},
    {.kind = journal_kind::entry,
     .number = 66,
     .text = entry066,
     .text_sha256 =
         "ab9490ee1aecc89525af64faa4914ecaf4a9b52b607b184569ef4c4635170d1a",
     .fixes = entry066_fixes},
}};

/// The drawings, in the order of the items they are on.
constexpr std::array<krynn_drawing, 2> drawings{{
    {.entry = 37,
     .page = 24,
     .region = {.left = 100, .top = 269, .width = 289, .height = 411}},
    {.entry = 44,
     .page = 25,
     .region = {.left = 76, .top = 216, .width = 732, .height = 803}},
}};

constexpr std::array<krynn_stream, 2> steam_scans{{
    {.page = 24, .offset = 5936207, .length = 244115},
    {.page = 25, .offset = 6183693, .length = 234595},
}};
constexpr auto steam_art = on_scans(drawings, steam_scans);
constexpr std::array<krynn_stream, 2> gog_scans{{
    {.page = 24, .offset = 5821885, .length = 244115},
    {.page = 25, .offset = 6069055, .length = 234595},
}};
constexpr auto gog_art = on_scans(drawings, gog_scans);

}  // namespace

constexpr std::array<journal_entry_fact, 65> knights_steam_entries =
    with_drawings(items, drawings, steam_art);
constexpr std::array<journal_text_page, 10> knights_steam_pages{{
    {.page = 19,
     .offset = 4588818,
     .length = 3909,
     .decoded = 11222,
     .fonts = krynn_font},
    {.page = 20,
     .offset = 4860950,
     .length = 3742,
     .decoded = 10772,
     .fonts = krynn_font},
    {.page = 21,
     .offset = 5133117,
     .length = 4034,
     .decoded = 11663,
     .fonts = krynn_font},
    {.page = 22,
     .offset = 5394964,
     .length = 4111,
     .decoded = 12277,
     .fonts = krynn_font},
    {.page = 23,
     .offset = 5663402,
     .length = 4029,
     .decoded = 11916,
     .fonts = krynn_font},
    {.page = 24,
     .offset = 5932175,
     .length = 3845,
     .decoded = 10839,
     .fonts = krynn_font},
    {.page = 25,
     .offset = 6180932,
     .length = 2574,
     .decoded = 7144,
     .fonts = krynn_font},
    {.page = 26,
     .offset = 6418897,
     .length = 4191,
     .decoded = 12932,
     .fonts = krynn_font},
    {.page = 27,
     .offset = 6672362,
     .length = 4352,
     .decoded = 13596,
     .fonts = krynn_font},
    {.page = 28,
     .offset = 6960410,
     .length = 5520,
     .decoded = 23260,
     .fonts = krynn_font},
}};
constexpr std::array<journal_entry_fact, 65> knights_gog_entries =
    with_drawings(items, drawings, gog_art);
constexpr std::array<journal_text_page, 10> knights_gog_pages{{
    {.page = 19,
     .offset = 4476004,
     .length = 3909,
     .decoded = 11222,
     .fonts = krynn_font},
    {.page = 20,
     .offset = 4747828,
     .length = 3742,
     .decoded = 10772,
     .fonts = krynn_font},
    {.page = 21,
     .offset = 5019688,
     .length = 4034,
     .decoded = 11663,
     .fonts = krynn_font},
    {.page = 22,
     .offset = 5281222,
     .length = 4111,
     .decoded = 12277,
     .fonts = krynn_font},
    {.page = 23,
     .offset = 5549345,
     .length = 4029,
     .decoded = 11916,
     .fonts = krynn_font},
    {.page = 24,
     .offset = 5817803,
     .length = 3845,
     .decoded = 10839,
     .fonts = krynn_font},
    {.page = 25,
     .offset = 6066244,
     .length = 2574,
     .decoded = 7144,
     .fonts = krynn_font},
    {.page = 26,
     .offset = 6303894,
     .length = 4191,
     .decoded = 12932,
     .fonts = krynn_font},
    {.page = 27,
     .offset = 6557043,
     .length = 4352,
     .decoded = 13596,
     .fonts = krynn_font},
    {.page = 28,
     .offset = 6844774,
     .length = 5520,
     .decoded = 23260,
     .fonts = krynn_font},
}};

}  // namespace amberfolio::host::journal_rows
