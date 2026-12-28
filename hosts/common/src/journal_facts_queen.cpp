// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of The Dark Queen of Krynn's journal: journal_facts_krynn.h has what
// they are and how the two stores' documents share them.

#include <array>

#include "amberfolio/host/journal_facts.h"
#include "journal_facts_krynn.h"

namespace amberfolio::host::journal_rows {
namespace {

constexpr std::array<journal_text_fragment, 3> entry001{{
    {.page = 18, .box = {.left = 34, .bottom = 492, .right = 205, .top = 493}},
    {.page = 18,
     .box = {.left = 35, .bottom = 477, .right = 205, .top = 478},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 35, .bottom = 309, .right = 205, .top = 463},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry001_fixes{{
    {.at = 24, .read = "", .printed = "'"},
    {.at = 546, .read = "l", .printed = "f"},
}};
constexpr std::array<journal_text_fragment, 3> entry002{{
    {.page = 18, .box = {.left = 34, .bottom = 284, .right = 205, .top = 285}},
    {.page = 18,
     .box = {.left = 35, .bottom = 269, .right = 205, .top = 270},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 35, .bottom = 156, .right = 205, .top = 256},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry003{{
    {.page = 18, .box = {.left = 216, .bottom = 492, .right = 400, .top = 493}},
    {.page = 18,
     .box = {.left = 218, .bottom = 477, .right = 400, .top = 478},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 218, .bottom = 259, .right = 400, .top = 463},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry004{{
    {.page = 18, .box = {.left = 217, .bottom = 231, .right = 400, .top = 232}},
    {.page = 18,
     .box = {.left = 218, .bottom = 216, .right = 400, .top = 217},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 218, .bottom = 147, .right = 400, .top = 203},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry005{{
    {.page = 18, .box = {.left = 427, .bottom = 541, .right = 595, .top = 542}},
    {.page = 18,
     .box = {.left = 428, .bottom = 526, .right = 595, .top = 527},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 429, .bottom = 247, .right = 595, .top = 513},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry005_fixes{{
    {.at = 935, .read = "", .printed = " "},
    {.at = 969, .read = "", .printed = "....\""},
}};
constexpr std::array<journal_text_fragment, 3> entry006{{
    {.page = 18, .box = {.left = 428, .bottom = 220, .right = 595, .top = 221}},
    {.page = 18,
     .box = {.left = 429, .bottom = 205, .right = 595, .top = 206},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 430, .bottom = 92, .right = 595, .top = 192},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry007{{
    {.page = 18, .box = {.left = 610, .bottom = 541, .right = 793, .top = 542}},
    {.page = 18,
     .box = {.left = 611, .bottom = 527, .right = 793, .top = 528},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 611, .bottom = 352, .right = 793, .top = 513},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry007_fixes{{
    {.at = 419, .read = "li", .printed = "H"},
}};
constexpr std::array<journal_text_fragment, 3> entry008{{
    {.page = 18, .box = {.left = 610, .bottom = 325, .right = 793, .top = 326}},
    {.page = 18,
     .box = {.left = 612, .bottom = 310, .right = 793, .top = 311},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 612, .bottom = 229, .right = 793, .top = 297},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry009{{
    {.page = 18, .box = {.left = 611, .bottom = 201, .right = 793, .top = 202}},
    {.page = 18,
     .box = {.left = 612, .bottom = 186, .right = 793, .top = 187},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 612, .bottom = 128, .right = 793, .top = 173},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 37, .bottom = 451, .right = 205, .top = 546},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry010{{
    {.page = 19, .box = {.left = 36, .bottom = 426, .right = 205, .top = 427}},
    {.page = 19,
     .box = {.left = 38, .bottom = 411, .right = 205, .top = 412},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 37, .bottom = 287, .right = 205, .top = 398},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 220, .bottom = 445, .right = 400, .top = 545},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry010_fixes{{
    {.at = 38, .read = "11", .printed = "H"},
    {.at = 475, .read = "li", .printed = "H"},
    {.at = 678, .read = "M", .printed = "Kri"},
}};
constexpr std::array<journal_text_fragment, 3> entry011{{
    {.page = 19, .box = {.left = 219, .bottom = 420, .right = 400, .top = 421}},
    {.page = 19,
     .box = {.left = 220, .bottom = 405, .right = 400, .top = 406},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 220, .bottom = 326, .right = 400, .top = 392},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> entry012{{
    {.page = 19, .box = {.left = 218, .bottom = 300, .right = 400, .top = 301}},
    {.page = 19,
     .box = {.left = 220, .bottom = 285, .right = 400, .top = 286},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry014{{
    {.page = 19, .box = {.left = 428, .bottom = 543, .right = 595, .top = 544}},
    {.page = 19,
     .box = {.left = 429, .bottom = 528, .right = 595, .top = 529},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 429, .bottom = 392, .right = 595, .top = 514},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry015{{
    {.page = 19, .box = {.left = 427, .bottom = 367, .right = 595, .top = 368}},
    {.page = 19,
     .box = {.left = 429, .bottom = 353, .right = 595, .top = 354},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 428, .bottom = 287, .right = 595, .top = 339},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry016{{
    {.page = 19, .box = {.left = 427, .bottom = 260, .right = 595, .top = 261}},
    {.page = 19,
     .box = {.left = 428, .bottom = 245, .right = 595, .top = 246},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 428, .bottom = 110, .right = 595, .top = 231},
     .begins_paragraph = true},
    {.page = 19, .box = {.left = 611, .bottom = 435, .right = 793, .top = 546}},
}};
constexpr std::array<journal_text_fix, 1> entry016_fixes{{
    {.at = 731, .read = "li", .printed = "H"},
}};
constexpr std::array<journal_text_fragment, 3> entry017{{
    {.page = 19, .box = {.left = 610, .bottom = 410, .right = 793, .top = 411}},
    {.page = 19,
     .box = {.left = 611, .bottom = 395, .right = 793, .top = 396},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 611, .bottom = 177, .right = 793, .top = 381},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry018{{
    {.page = 20, .box = {.left = 36, .bottom = 543, .right = 205, .top = 544}},
    {.page = 20,
     .box = {.left = 38, .bottom = 528, .right = 205, .top = 529},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 37, .bottom = 448, .right = 205, .top = 515},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry019{{
    {.page = 20, .box = {.left = 37, .bottom = 423, .right = 205, .top = 424}},
    {.page = 20,
     .box = {.left = 38, .bottom = 408, .right = 205, .top = 409},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 38, .bottom = 257, .right = 205, .top = 395},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry020{{
    {.page = 20, .box = {.left = 38, .bottom = 231, .right = 205, .top = 233}},
    {.page = 20,
     .box = {.left = 39, .bottom = 216, .right = 205, .top = 217},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 39, .bottom = 148, .right = 205, .top = 204},
     .begins_paragraph = true},
    {.page = 20, .box = {.left = 221, .bottom = 430, .right = 400, .top = 547}},
}};
constexpr std::array<journal_text_fragment, 3> entry021{{
    {.page = 20, .box = {.left = 220, .bottom = 405, .right = 400, .top = 406}},
    {.page = 20,
     .box = {.left = 221, .bottom = 390, .right = 400, .top = 391},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 221, .bottom = 123, .right = 400, .top = 377},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry022{{
    {.page = 20, .box = {.left = 428, .bottom = 544, .right = 595, .top = 545}},
    {.page = 20,
     .box = {.left = 429, .bottom = 529, .right = 595, .top = 530},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 429, .bottom = 362, .right = 595, .top = 517},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry023{{
    {.page = 20, .box = {.left = 428, .bottom = 336, .right = 595, .top = 337}},
    {.page = 20,
     .box = {.left = 429, .bottom = 322, .right = 595, .top = 323},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 429, .bottom = 115, .right = 595, .top = 309},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 612, .bottom = 503, .right = 793, .top = 547},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry023_fixes{{
    {.at = 956, .read = "", .printed = "'"},
    {.at = 957, .read = "'", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry024{{
    {.page = 20, .box = {.left = 611, .bottom = 477, .right = 793, .top = 478}},
    {.page = 20,
     .box = {.left = 612, .bottom = 462, .right = 793, .top = 463},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 612, .bottom = 140, .right = 793, .top = 450},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry024_fixes{{
    {.at = 1060, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry025{{
    {.page = 21, .box = {.left = 36, .bottom = 546, .right = 205, .top = 547}},
    {.page = 21,
     .box = {.left = 38, .bottom = 531, .right = 205, .top = 532},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry026{{
    {.page = 21, .box = {.left = 427, .bottom = 539, .right = 595, .top = 540}},
    {.page = 21,
     .box = {.left = 429, .bottom = 524, .right = 595, .top = 525},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 428, .bottom = 339, .right = 595, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 5> entry026_fixes{{
    {.at = 15, .read = "0", .printed = "6"},
    {.at = 154, .read = "", .printed = "'"},
    {.at = 155, .read = "'", .printed = ""},
    {.at = 248, .read = "", .printed = "'"},
    {.at = 249, .read = "'", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry027{{
    {.page = 21, .box = {.left = 428, .bottom = 314, .right = 595, .top = 315}},
    {.page = 21,
     .box = {.left = 429, .bottom = 299, .right = 595, .top = 300},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 429, .bottom = 159, .right = 595, .top = 286},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry027_fixes{{
    {.at = 18, .read = "(", .printed = "G"},
    {.at = 20, .read = "V", .printed = "U"},
}};
constexpr std::array<journal_text_fragment, 3> entry028{{
    {.page = 21, .box = {.left = 428, .bottom = 134, .right = 595, .top = 135}},
    {.page = 21,
     .box = {.left = 429, .bottom = 119, .right = 595, .top = 120},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 429, .bottom = 78, .right = 595, .top = 106},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry029{{
    {.page = 21, .box = {.left = 610, .bottom = 539, .right = 793, .top = 540}},
    {.page = 21,
     .box = {.left = 611, .bottom = 524, .right = 793, .top = 525},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 611, .bottom = 420, .right = 793, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry030{{
    {.page = 21, .box = {.left = 610, .bottom = 395, .right = 793, .top = 396}},
    {.page = 21,
     .box = {.left = 612, .bottom = 380, .right = 793, .top = 381},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 611, .bottom = 202, .right = 793, .top = 367},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry030_fixes{{
    {.at = 93, .read = "", .printed = " "},
    {.at = 94, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry031{{
    {.page = 22, .box = {.left = 37, .bottom = 540, .right = 205, .top = 542}},
    {.page = 22,
     .box = {.left = 38, .bottom = 526, .right = 205, .top = 527},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 37, .bottom = 346, .right = 205, .top = 512},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry031_fixes{{
    {.at = 300, .read = "li", .printed = "H"},
    {.at = 562, .read = "n", .printed = "N"},
}};
constexpr std::array<journal_text_fragment, 3> entry032{{
    {.page = 22, .box = {.left = 36, .bottom = 321, .right = 205, .top = 323}},
    {.page = 22,
     .box = {.left = 36, .bottom = 307, .right = 205, .top = 308},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 36, .bottom = 182, .right = 205, .top = 293},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry033{{
    {.page = 22, .box = {.left = 220, .bottom = 539, .right = 400, .top = 540}},
    {.page = 22,
     .box = {.left = 221, .bottom = 524, .right = 400, .top = 525},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 220, .bottom = 367, .right = 400, .top = 511},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry034{{
    {.page = 22, .box = {.left = 218, .bottom = 342, .right = 400, .top = 343}},
    {.page = 22,
     .box = {.left = 220, .bottom = 328, .right = 400, .top = 329},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 219, .bottom = 258, .right = 400, .top = 314},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry035{{
    {.page = 22, .box = {.left = 218, .bottom = 232, .right = 400, .top = 234}},
    {.page = 22,
     .box = {.left = 219, .bottom = 218, .right = 400, .top = 219},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 218, .bottom = 116, .right = 400, .top = 205},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry036{{
    {.page = 22, .box = {.left = 428, .bottom = 538, .right = 595, .top = 539}},
    {.page = 22,
     .box = {.left = 429, .bottom = 523, .right = 595, .top = 524},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 429, .bottom = 310, .right = 595, .top = 510},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry037{{
    {.page = 22, .box = {.left = 429, .bottom = 285, .right = 595, .top = 286}},
    {.page = 22,
     .box = {.left = 430, .bottom = 270, .right = 595, .top = 271},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 430, .bottom = 129, .right = 595, .top = 257},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry038{{
    {.page = 22, .box = {.left = 610, .bottom = 538, .right = 793, .top = 539}},
    {.page = 22,
     .box = {.left = 612, .bottom = 523, .right = 793, .top = 524},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 612, .bottom = 377, .right = 793, .top = 510},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry039{{
    {.page = 22, .box = {.left = 611, .bottom = 352, .right = 793, .top = 353}},
    {.page = 22,
     .box = {.left = 613, .bottom = 337, .right = 793, .top = 338},
     .begins_paragraph = true},
    {.page = 22,
     .box = {.left = 613, .bottom = 97, .right = 793, .top = 324},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 39, .bottom = 509, .right = 205, .top = 543},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry040{{
    {.page = 23, .box = {.left = 37, .bottom = 484, .right = 205, .top = 485}},
    {.page = 23,
     .box = {.left = 39, .bottom = 470, .right = 205, .top = 471},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 38, .bottom = 345, .right = 205, .top = 456},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry041{{
    {.page = 23, .box = {.left = 36, .bottom = 320, .right = 205, .top = 321}},
    {.page = 23,
     .box = {.left = 37, .bottom = 306, .right = 205, .top = 307},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 37, .bottom = 218, .right = 205, .top = 292},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry042{{
    {.page = 23, .box = {.left = 36, .bottom = 193, .right = 205, .top = 195}},
    {.page = 23,
     .box = {.left = 37, .bottom = 179, .right = 205, .top = 180},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 36, .bottom = 78, .right = 205, .top = 166},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 220, .bottom = 359, .right = 400, .top = 542},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry043{{
    {.page = 23, .box = {.left = 218, .bottom = 333, .right = 400, .top = 335}},
    {.page = 23,
     .box = {.left = 220, .bottom = 319, .right = 400, .top = 320},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 219, .bottom = 140, .right = 400, .top = 306},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry044{{
    {.page = 23, .box = {.left = 427, .bottom = 541, .right = 595, .top = 542}},
    {.page = 23,
     .box = {.left = 429, .bottom = 526, .right = 595, .top = 527},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 429, .bottom = 286, .right = 595, .top = 513},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry044_fixes{{
    {.at = 18, .read = "Q", .printed = "G"},
    {.at = 24, .read = "V", .printed = "U"},
}};
constexpr std::array<journal_text_fragment, 3> entry045{{
    {.page = 23, .box = {.left = 428, .bottom = 261, .right = 595, .top = 262}},
    {.page = 23,
     .box = {.left = 430, .bottom = 246, .right = 595, .top = 247},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 430, .bottom = 123, .right = 595, .top = 234},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry045_fixes{{
    {.at = 28, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 3> entry046{{
    {.page = 23, .box = {.left = 610, .bottom = 541, .right = 793, .top = 542}},
    {.page = 23,
     .box = {.left = 612, .bottom = 526, .right = 793, .top = 527},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 611, .bottom = 391, .right = 793, .top = 513},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry047{{
    {.page = 23, .box = {.left = 611, .bottom = 366, .right = 793, .top = 367}},
    {.page = 23,
     .box = {.left = 612, .bottom = 351, .right = 793, .top = 352},
     .begins_paragraph = true},
    {.page = 23,
     .box = {.left = 612, .bottom = 145, .right = 793, .top = 338},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 37, .bottom = 385, .right = 205, .top = 546},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry048{{
    {.page = 24, .box = {.left = 36, .bottom = 360, .right = 205, .top = 361}},
    {.page = 24,
     .box = {.left = 37, .bottom = 346, .right = 205, .top = 347},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 37, .bottom = 269, .right = 205, .top = 332},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry049{{
    {.page = 24, .box = {.left = 35, .bottom = 245, .right = 205, .top = 246}},
    {.page = 24,
     .box = {.left = 36, .bottom = 230, .right = 205, .top = 231},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 36, .bottom = 150, .right = 205, .top = 217},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 220, .bottom = 351, .right = 400, .top = 545},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry050{{
    {.page = 24, .box = {.left = 218, .bottom = 326, .right = 400, .top = 327}},
    {.page = 24,
     .box = {.left = 220, .bottom = 298, .right = 400, .top = 312},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 219, .bottom = 98, .right = 400, .top = 285},
     .begins_paragraph = true},
    {.page = 24, .box = {.left = 427, .bottom = 230, .right = 595, .top = 545}},
}};
constexpr std::array<journal_text_fix, 4> entry050_fixes{{
    {.at = 422, .read = "Fl", .printed = "H"},
    {.at = 732, .read = "", .printed = "-"},
    {.at = 1300, .read = "", .printed = " "},
    {.at = 1365, .read = ",", .printed = ";"},
}};
constexpr std::array<journal_text_fragment, 3> entry051{{
    {.page = 24, .box = {.left = 427, .bottom = 205, .right = 595, .top = 206}},
    {.page = 24,
     .box = {.left = 428, .bottom = 190, .right = 595, .top = 191},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 428, .bottom = 144, .right = 595, .top = 177},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry051_fixes{{
    {.at = 146, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 2> entry052{{
    {.page = 24, .box = {.left = 608, .bottom = 542, .right = 793, .top = 543}},
    {.page = 24,
     .box = {.left = 610, .bottom = 527, .right = 793, .top = 528},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry052_fixes{{
    {.at = 22, .read = "P ", .printed = "'"},
    {.at = 28, .read = "o", .printed = "O"},
    {.at = 30, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry053{{
    {.page = 24, .box = {.left = 609, .bottom = 352, .right = 793, .top = 353}},
    {.page = 24,
     .box = {.left = 611, .bottom = 337, .right = 793, .top = 338},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 611, .bottom = 235, .right = 793, .top = 324},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> entry054{{
    {.page = 24, .box = {.left = 609, .bottom = 210, .right = 793, .top = 211}},
    {.page = 24,
     .box = {.left = 611, .bottom = 195, .right = 793, .top = 196},
     .begins_paragraph = true},
    {.page = 24,
     .box = {.left = 611, .bottom = 83, .right = 793, .top = 182},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 36, .bottom = 447, .right = 205, .top = 547},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry055{{
    {.page = 25, .box = {.left = 34, .bottom = 422, .right = 205, .top = 423}},
    {.page = 25,
     .box = {.left = 35, .bottom = 407, .right = 205, .top = 408},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 35, .bottom = 244, .right = 205, .top = 394},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry055_fixes{{
    {.at = 27, .read = "Q", .printed = "G"},
    {.at = 33, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 4> entry056{{
    {.page = 25, .box = {.left = 33, .bottom = 219, .right = 205, .top = 220}},
    {.page = 25,
     .box = {.left = 35, .bottom = 204, .right = 205, .top = 205},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 34, .bottom = 75, .right = 205, .top = 191},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 218, .bottom = 468, .right = 400, .top = 546},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry057{{
    {.page = 25, .box = {.left = 217, .bottom = 443, .right = 400, .top = 444}},
    {.page = 25,
     .box = {.left = 218, .bottom = 428, .right = 400, .top = 429},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 217, .bottom = 194, .right = 400, .top = 415},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry058{{
    {.page = 25, .box = {.left = 216, .bottom = 170, .right = 400, .top = 171}},
    {.page = 25,
     .box = {.left = 217, .bottom = 155, .right = 400, .top = 156},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 217, .bottom = 42, .right = 400, .top = 142},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry058_fixes{{
    {.at = 21, .read = " K", .printed = "'"},
}};
constexpr std::array<journal_text_fragment, 3> entry059{{
    {.page = 25, .box = {.left = 425, .bottom = 545, .right = 595, .top = 547}},
    {.page = 25,
     .box = {.left = 426, .bottom = 530, .right = 595, .top = 531},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 426, .bottom = 373, .right = 595, .top = 518},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry059_fixes{{
    {.at = 36, .read = "h", .printed = "H"},
}};
constexpr std::array<journal_text_fragment, 3> entry060{{
    {.page = 25, .box = {.left = 425, .bottom = 347, .right = 595, .top = 349}},
    {.page = 25,
     .box = {.left = 427, .bottom = 319, .right = 595, .top = 334},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 427, .bottom = 240, .right = 595, .top = 307},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry060_fixes{{
    {.at = 18, .read = "t.", .printed = "G"},
    {.at = 26, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 4> entry061{{
    {.page = 25, .box = {.left = 426, .bottom = 215, .right = 595, .top = 216}},
    {.page = 25,
     .box = {.left = 427, .bottom = 200, .right = 595, .top = 201},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 427, .bottom = 49, .right = 595, .top = 187},
     .begins_paragraph = true},
    {.page = 25, .box = {.left = 609, .bottom = 454, .right = 793, .top = 549}},
}};
constexpr std::array<journal_text_fragment, 3> entry062{{
    {.page = 25, .box = {.left = 608, .bottom = 429, .right = 793, .top = 430}},
    {.page = 25,
     .box = {.left = 609, .bottom = 414, .right = 793, .top = 415},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 609, .bottom = 316, .right = 793, .top = 401},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry063{{
    {.page = 25, .box = {.left = 608, .bottom = 291, .right = 793, .top = 292}},
    {.page = 25,
     .box = {.left = 609, .bottom = 276, .right = 793, .top = 277},
     .begins_paragraph = true},
    {.page = 25,
     .box = {.left = 610, .bottom = 86, .right = 793, .top = 263},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry063_fixes{{
    {.at = 498, .read = "t", .printed = "l"},
    {.at = 501, .read = "m", .printed = "rn"},
}};
constexpr std::array<journal_text_fragment, 2> entry064{{
    {.page = 26, .box = {.left = 34, .bottom = 546, .right = 205, .top = 547}},
    {.page = 26,
     .box = {.left = 36, .bottom = 531, .right = 205, .top = 532},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry064_fixes{{
    {.at = 20, .read = "V", .printed = "U"},
}};
constexpr std::array<journal_text_fragment, 3> entry065{{
    {.page = 26, .box = {.left = 426, .bottom = 543, .right = 595, .top = 544}},
    {.page = 26,
     .box = {.left = 427, .bottom = 528, .right = 595, .top = 529},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 427, .bottom = 398, .right = 595, .top = 515},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry066{{
    {.page = 26, .box = {.left = 426, .bottom = 373, .right = 595, .top = 374}},
    {.page = 26,
     .box = {.left = 427, .bottom = 358, .right = 595, .top = 359},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 427, .bottom = 184, .right = 595, .top = 345},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry066_fixes{{
    {.at = 22, .read = "O", .printed = "G"},
    {.at = 353, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry067{{
    {.page = 26, .box = {.left = 608, .bottom = 543, .right = 793, .top = 544}},
    {.page = 26,
     .box = {.left = 610, .bottom = 528, .right = 793, .top = 529},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 610, .bottom = 437, .right = 793, .top = 515},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> entry068{{
    {.page = 26, .box = {.left = 609, .bottom = 412, .right = 793, .top = 413}},
    {.page = 26,
     .box = {.left = 610, .bottom = 397, .right = 793, .top = 398},
     .begins_paragraph = true},
    {.page = 26,
     .box = {.left = 610, .bottom = 180, .right = 793, .top = 384},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry068_fixes{{
    {.at = 779, .read = "", .printed = "'"},
    {.at = 780, .read = "'", .printed = ""},
}};

/// The items as both stores have them, without their pictures.
constexpr std::array<journal_entry_fact, 67> items{{
    {.kind = journal_kind::entry,
     .number = 1,
     .text = entry001,
     .text_sha256 =
         "6beacb005f30f894b3af3b96ff74a98f3b9671ea1ad34361c23619ae16bca960",
     .fixes = entry001_fixes},
    {.kind = journal_kind::entry,
     .number = 2,
     .text = entry002,
     .text_sha256 =
         "4913bf62ffc6bd1ea72e0b2429044a9b8f9a982a585b76a20ee78d21d87b2e07"},
    {.kind = journal_kind::entry,
     .number = 3,
     .text = entry003,
     .text_sha256 =
         "bc6a42dcd2fa3644403850a0b0315db49b89fb3f6ab0630734181d71a718c3e6"},
    {.kind = journal_kind::entry,
     .number = 4,
     .text = entry004,
     .text_sha256 =
         "c8167259ab664a878ae48c395375eab058f2d8ff2d7cea21848c99679a8e3569"},
    {.kind = journal_kind::entry,
     .number = 5,
     .text = entry005,
     .text_sha256 =
         "bca811de157247317b0da86043ae97c7480ba8b3c3dafca5700361fd923d1e52",
     .fixes = entry005_fixes},
    {.kind = journal_kind::entry,
     .number = 6,
     .text = entry006,
     .text_sha256 =
         "b04c7575583f997b71a69a668d3133f30ec70e3392747223a7cc7d84bf72ecd9"},
    {.kind = journal_kind::entry,
     .number = 7,
     .text = entry007,
     .text_sha256 =
         "e9e9b7c7e598a01aacb242aa1e1bfbcd47849b815eb50a4bb361cf5e8b7793a2",
     .fixes = entry007_fixes},
    {.kind = journal_kind::entry,
     .number = 8,
     .text = entry008,
     .text_sha256 =
         "0acd113c7f5e02a1b5edce1f00c63e64ab476f3002d11e7f2b16b66ea4417aef"},
    {.kind = journal_kind::entry,
     .number = 9,
     .text = entry009,
     .text_sha256 =
         "17f9f10b2db93a5feae317f15b0fd9ee8c4ed45c41e3b3176665ab46d088dc32"},
    {.kind = journal_kind::entry,
     .number = 10,
     .text = entry010,
     .text_sha256 =
         "a9e3eb14d4f00b4f03f50e73c1a995c6c703dfd57ba5df390cef58c9f9fb7ccb",
     .fixes = entry010_fixes},
    {.kind = journal_kind::entry,
     .number = 11,
     .text = entry011,
     .text_sha256 =
         "f538ddc0585ae84a9610ed1ced78b8f664b3ce223953a86d266446486b8f7e12"},
    {.kind = journal_kind::entry,
     .number = 12,
     .text = entry012,
     .text_sha256 =
         "74d41bb9876cd21b12e6a7fb781ca952c0851b595d91cec7f99e7cae9e7a0af2"},
    {.kind = journal_kind::entry,
     .number = 14,
     .text = entry014,
     .text_sha256 =
         "550f4f213682f53fef259be2e12e8812ec23bdc46cf4ef1589ca59de946e666b"},
    {.kind = journal_kind::entry,
     .number = 15,
     .text = entry015,
     .text_sha256 =
         "cbf60cd517af01fcc1dacb6f1cf827f8ba5040944ca8cc04c8f887888bcfaba9"},
    {.kind = journal_kind::entry,
     .number = 16,
     .text = entry016,
     .text_sha256 =
         "0b5d431faa422795f6e26bf7f0d6033629657d92478f4cd9bdcc4e1517906879",
     .fixes = entry016_fixes},
    {.kind = journal_kind::entry,
     .number = 17,
     .text = entry017,
     .text_sha256 =
         "50aebcf5cb13cb5939f3abf8af8c9d7d76f5bcf49cf9cd59f3b3bd1513b46b87"},
    {.kind = journal_kind::entry,
     .number = 18,
     .text = entry018,
     .text_sha256 =
         "f7738819834a7e36401377d5f24102e80abe744bcb71d638e8ccb113d138b76b"},
    {.kind = journal_kind::entry,
     .number = 19,
     .text = entry019,
     .text_sha256 =
         "1b4573298d76ed713cb899a32da438413c84913c88cc41215b43c4b2276a2a4a"},
    {.kind = journal_kind::entry,
     .number = 20,
     .text = entry020,
     .text_sha256 =
         "01474d0cfbccd6dff661db4abf9c4148366090899eded511fcab7995482e54ad"},
    {.kind = journal_kind::entry,
     .number = 21,
     .text = entry021,
     .text_sha256 =
         "b62a0bff81c68e452cbaf7c05e46b0fadf38f0bde26bc6ba438bc027221bf56e"},
    {.kind = journal_kind::entry,
     .number = 22,
     .text = entry022,
     .text_sha256 =
         "6b0cd8bff0e5170fcce01b583b0d588706fbeb5294bfef340b88b66b4f283af0"},
    {.kind = journal_kind::entry,
     .number = 23,
     .text = entry023,
     .text_sha256 =
         "cfdee69d2e0fa649d2bf65b61d9df5da9b990234f4b77a3a4e4d050fa577b949",
     .fixes = entry023_fixes},
    {.kind = journal_kind::entry,
     .number = 24,
     .text = entry024,
     .text_sha256 =
         "912d45438e51eed152813ac4f76775d460e3d5f40a9c8d4e10e927f15754a18b",
     .fixes = entry024_fixes},
    {.kind = journal_kind::entry,
     .number = 25,
     .text = entry025,
     .text_sha256 =
         "20eb7b199bdcaee953fa11549d9e7056381c77e5c656fa180d4a282b8328dcca"},
    {.kind = journal_kind::entry,
     .number = 26,
     .text = entry026,
     .text_sha256 =
         "0037a7028f7916a32bc13a7ee448f033fedabbca519edd789220a367b67de5cf",
     .fixes = entry026_fixes},
    {.kind = journal_kind::entry,
     .number = 27,
     .text = entry027,
     .text_sha256 =
         "efd468e56038c9abba852a0d49456d68b7febbd60738d9d25c50ad0794d1e385",
     .fixes = entry027_fixes},
    {.kind = journal_kind::entry,
     .number = 28,
     .text = entry028,
     .text_sha256 =
         "988565641e8a8e72bd6a44e2a119fcb79197c56ea03fa4017c509f7ae47fbd08"},
    {.kind = journal_kind::entry,
     .number = 29,
     .text = entry029,
     .text_sha256 =
         "94d1f21a356172b4ae0aa28e499558c64e37f156fa20a245284958facae7791c"},
    {.kind = journal_kind::entry,
     .number = 30,
     .text = entry030,
     .text_sha256 =
         "cd18a91372bfea8af33d959e3f7809a36732612e2bcd89d14583f74d166ec377",
     .fixes = entry030_fixes},
    {.kind = journal_kind::entry,
     .number = 31,
     .text = entry031,
     .text_sha256 =
         "cde6c3a6bf9b277995e0272f909b9733f1d9d7b458b381aa655ad3f21b08c995",
     .fixes = entry031_fixes},
    {.kind = journal_kind::entry,
     .number = 32,
     .text = entry032,
     .text_sha256 =
         "29cf4e68071ae9deb1f91caf2908024091141fb42d5fab36d011f443f50e8b16"},
    {.kind = journal_kind::entry,
     .number = 33,
     .text = entry033,
     .text_sha256 =
         "3323ac167df5da1c62e80df648180dd2cce02092db0d8018247a0f23693a1ad4"},
    {.kind = journal_kind::entry,
     .number = 34,
     .text = entry034,
     .text_sha256 =
         "48fdaa760eeebbfbb1d1dca4f05ae81edaf726d235d175633b43e00459b02a44"},
    {.kind = journal_kind::entry,
     .number = 35,
     .text = entry035,
     .text_sha256 =
         "551aa0460d06f3a2b0c3d641bc2b38b3edf5dd89a60cb2cccb7c59f500b74f1e"},
    {.kind = journal_kind::entry,
     .number = 36,
     .text = entry036,
     .text_sha256 =
         "2d09896c84c9bb88f11aef9f7a49607711585539dd25227f63fbc78a5df9756d"},
    {.kind = journal_kind::entry,
     .number = 37,
     .text = entry037,
     .text_sha256 =
         "81bc02f1839602d7e5a44ce857e9a95945d8dc3f5b93e97cf322c172906b16e6"},
    {.kind = journal_kind::entry,
     .number = 38,
     .text = entry038,
     .text_sha256 =
         "4c4b40c644b07311e4888c2f6c8656ab1d615de531d83aab072c778dae8d608a"},
    {.kind = journal_kind::entry,
     .number = 39,
     .text = entry039,
     .text_sha256 =
         "506f9a03b11d6bdcf161bb0341ed4671637006da47a402415dcc07e9c2f03973"},
    {.kind = journal_kind::entry,
     .number = 40,
     .text = entry040,
     .text_sha256 =
         "2824c5a610d62c39ee8024c3e49e34de49238aaf595e4aca0caba66b571d2c49"},
    {.kind = journal_kind::entry,
     .number = 41,
     .text = entry041,
     .text_sha256 =
         "024242d66a71a24957e6ee8adc6c75981fe536cec5fb5ded344f8af53bee9053"},
    {.kind = journal_kind::entry,
     .number = 42,
     .text = entry042,
     .text_sha256 =
         "1a5c5a6d20e3330a1bb351abadc49d82fc50371c366323ffc89b5d8bec151e0e"},
    {.kind = journal_kind::entry,
     .number = 43,
     .text = entry043,
     .text_sha256 =
         "9175696f9c58f5da4241aea0a6d6fbc0a76d9886056d07ba26ca093f7f03d254"},
    {.kind = journal_kind::entry,
     .number = 44,
     .text = entry044,
     .text_sha256 =
         "cddcf76eb0663902824937b789e7933dd62c27428b65bf38baefed338bcb6e15",
     .fixes = entry044_fixes},
    {.kind = journal_kind::entry,
     .number = 45,
     .text = entry045,
     .text_sha256 =
         "0e086cb5f6dba0618565a0e07d0cfa28c466077d63098d763c7dcab6cf6c9a00",
     .fixes = entry045_fixes},
    {.kind = journal_kind::entry,
     .number = 46,
     .text = entry046,
     .text_sha256 =
         "e393674b01576023662d08fa0a62672b6c2f92832130dcf3dbb3c2a298ebf98b"},
    {.kind = journal_kind::entry,
     .number = 47,
     .text = entry047,
     .text_sha256 =
         "b9e876bba98ea7b51d4b5d8fcbc27c7fe5ff5598a6fde1c4c445c38bea92b623"},
    {.kind = journal_kind::entry,
     .number = 48,
     .text = entry048,
     .text_sha256 =
         "3ea4fd35d3e282cc68b32ce5a5712c5da0a30c87c948769c5f7c7d06e84e861a"},
    {.kind = journal_kind::entry,
     .number = 49,
     .text = entry049,
     .text_sha256 =
         "ef58d2047e0909b54d54b8dc70cfa4672003833b4e3c42d269494b41935be6fe"},
    {.kind = journal_kind::entry,
     .number = 50,
     .text = entry050,
     .text_sha256 =
         "a08187ad204a2ab77d7aa44438c63c7dfeb00649c208f8fbe22ed4d609ef89b7",
     .fixes = entry050_fixes},
    {.kind = journal_kind::entry,
     .number = 51,
     .text = entry051,
     .text_sha256 =
         "190fe9d542d627509af2f3e674bb7c52064bf616be1d17d20472f1106aafb925",
     .fixes = entry051_fixes},
    {.kind = journal_kind::entry,
     .number = 52,
     .text = entry052,
     .text_sha256 =
         "338d0e5bf7ceb449571cd839eccf34f53f85525cb6e95ba8ac749a6cd8127482",
     .fixes = entry052_fixes},
    {.kind = journal_kind::entry,
     .number = 53,
     .text = entry053,
     .text_sha256 =
         "9082cbb31045f98372f074e20513f6b62b389704c0893aa192b3251de987a5ae"},
    {.kind = journal_kind::entry,
     .number = 54,
     .text = entry054,
     .text_sha256 =
         "428371e00cbb7765906b87c7602aac2f192c326b2fcac5015f8bd03579ac1a32"},
    {.kind = journal_kind::entry,
     .number = 55,
     .text = entry055,
     .text_sha256 =
         "0151ebdf7aac36fd522464dee8afc26fb54c590706c8c3a386f9eef736ed5218",
     .fixes = entry055_fixes},
    {.kind = journal_kind::entry,
     .number = 56,
     .text = entry056,
     .text_sha256 =
         "a167cda543457eef56f33d5384e041f4afc999854695263abdb011c5fb3389e1"},
    {.kind = journal_kind::entry,
     .number = 57,
     .text = entry057,
     .text_sha256 =
         "f047774b75f9a9abb86364b1807f71d53a2c3fd4694637a9e624aad829e13ae9"},
    {.kind = journal_kind::entry,
     .number = 58,
     .text = entry058,
     .text_sha256 =
         "03cd2d1d044df487a9ee7030a59ccf9b6770e7c1548d79a762e51eaaf784e400",
     .fixes = entry058_fixes},
    {.kind = journal_kind::entry,
     .number = 59,
     .text = entry059,
     .text_sha256 =
         "852ee1252e669cfaddc8a56d3e68148450bf6c769a6ae650286d8430d0f5f5b1",
     .fixes = entry059_fixes},
    {.kind = journal_kind::entry,
     .number = 60,
     .text = entry060,
     .text_sha256 =
         "31607a896895b03d08aca169126f3c91584cd3e651343e24018cccc2575a9857",
     .fixes = entry060_fixes},
    {.kind = journal_kind::entry,
     .number = 61,
     .text = entry061,
     .text_sha256 =
         "74bc71f69f2fbdcb371a57f7becc1c3ef937a5d7d3bf341656dd5b4fb24ceb8b"},
    {.kind = journal_kind::entry,
     .number = 62,
     .text = entry062,
     .text_sha256 =
         "8f71bbec218305968453b7f1a042f52194a3edcb677c76c8f242f46cacaa727a"},
    {.kind = journal_kind::entry,
     .number = 63,
     .text = entry063,
     .text_sha256 =
         "c13bf7c9cb9cf74f7c9bc61d377a4d48eaa871df7ea512c8d5dd3a93d555ec08",
     .fixes = entry063_fixes},
    {.kind = journal_kind::entry,
     .number = 64,
     .text = entry064,
     .text_sha256 =
         "959a3f23b501f17e08a890bde8ebea860e024d83bdfdda08e09317a2ee9d5804",
     .fixes = entry064_fixes},
    {.kind = journal_kind::entry,
     .number = 65,
     .text = entry065,
     .text_sha256 =
         "db20afd0db0604f40b128d01e513a59e8c98475e65895b88e24723651b515899"},
    {.kind = journal_kind::entry,
     .number = 66,
     .text = entry066,
     .text_sha256 =
         "11c759d7630b394548d25e57986de8663a2ed3bc4d227f5654176f372181c411",
     .fixes = entry066_fixes},
    {.kind = journal_kind::entry,
     .number = 67,
     .text = entry067,
     .text_sha256 =
         "39fe5b0d2ff8c478d299129fd214f264068c4655d560d162aa1eb46d0dca113c"},
    {.kind = journal_kind::entry,
     .number = 68,
     .text = entry068,
     .text_sha256 =
         "0d64e403086208fc79d93e74e2b3968134d8746d83bff6b753ea1c55632bc82a",
     .fixes = entry068_fixes},
}};

/// The drawings, in the order of the items they are on.
constexpr std::array<krynn_drawing, 4> drawings{{
    {.entry = 12,
     .page = 19,
     .region = {.left = 83, .top = 726, .width = 716, .height = 224}},
    {.entry = 25,
     .page = 21,
     .region = {.left = 74, .top = 205, .width = 721, .height = 665}},
    {.entry = 52,
     .page = 24,
     .region = {.left = 1268, .top = 178, .width = 275, .height = 326}},
    {.entry = 64,
     .page = 26,
     .region = {.left = 71, .top = 221, .width = 727, .height = 806}},
}};

constexpr std::array<krynn_stream, 4> steam_scans{{
    {.page = 19, .offset = 4295454, .length = 227678},
    {.page = 21, .offset = 4779739, .length = 154776},
    {.page = 24, .offset = 5441148, .length = 248597},
    {.page = 26, .offset = 5972069, .length = 184969},
}};
constexpr auto steam_art = on_scans(drawings, steam_scans);
constexpr std::array<krynn_stream, 4> gog_scans{{
    {.page = 19, .offset = 4086879, .length = 227678},
    {.page = 21, .offset = 4570548, .length = 154776},
    {.page = 24, .offset = 5231014, .length = 248597},
    {.page = 26, .offset = 5761302, .length = 184969},
}};
constexpr auto gog_art = on_scans(drawings, gog_scans);

}  // namespace

constexpr std::array<journal_entry_fact, 67> queen_steam_entries =
    with_drawings(items, drawings, steam_art);
constexpr std::array<journal_text_page, 9> queen_steam_pages{{
    {.page = 18,
     .offset = 4052182,
     .length = 3949,
     .decoded = 11175,
     .fonts = krynn_font},
    {.page = 19,
     .offset = 4291698,
     .length = 3570,
     .decoded = 10095,
     .fonts = krynn_font},
    {.page = 20,
     .offset = 4523735,
     .length = 4313,
     .decoded = 12230,
     .fonts = krynn_font},
    {.page = 21,
     .offset = 4777384,
     .length = 2169,
     .decoded = 6030,
     .fonts = krynn_font},
    {.page = 22,
     .offset = 4935122,
     .length = 4336,
     .decoded = 12778,
     .fonts = krynn_font},
    {.page = 23,
     .offset = 5183759,
     .length = 4434,
     .decoded = 12385,
     .fonts = krynn_font},
    {.page = 24,
     .offset = 5436583,
     .length = 4378,
     .decoded = 12111,
     .fonts = krynn_font},
    {.page = 25,
     .offset = 5690355,
     .length = 5070,
     .decoded = 15156,
     .fonts = krynn_font},
    {.page = 26,
     .offset = 5969898,
     .length = 1984,
     .decoded = 5400,
     .fonts = krynn_font},
}};
constexpr std::array<journal_entry_fact, 67> queen_gog_entries =
    with_drawings(items, drawings, gog_art);
constexpr std::array<journal_text_page, 9> queen_gog_pages{{
    {.page = 18,
     .offset = 3843863,
     .length = 3949,
     .decoded = 11175,
     .fonts = krynn_font},
    {.page = 19,
     .offset = 4083072,
     .length = 3570,
     .decoded = 10095,
     .fonts = krynn_font},
    {.page = 20,
     .offset = 4314801,
     .length = 4313,
     .decoded = 12230,
     .fonts = krynn_font},
    {.page = 21,
     .offset = 4568142,
     .length = 2169,
     .decoded = 6030,
     .fonts = krynn_font},
    {.page = 22,
     .offset = 4725568,
     .length = 4336,
     .decoded = 12778,
     .fonts = krynn_font},
    {.page = 23,
     .offset = 4973890,
     .length = 4434,
     .decoded = 12385,
     .fonts = krynn_font},
    {.page = 24,
     .offset = 5226399,
     .length = 4378,
     .decoded = 12111,
     .fonts = krynn_font},
    {.page = 25,
     .offset = 5479855,
     .length = 5070,
     .decoded = 15156,
     .fonts = krynn_font},
    {.page = 26,
     .offset = 5759081,
     .length = 1984,
     .decoded = 5400,
     .fonts = krynn_font},
}};

}  // namespace amberfolio::host::journal_rows
