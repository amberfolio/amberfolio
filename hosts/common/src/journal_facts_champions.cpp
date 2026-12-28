// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of Champions of Krynn's journal: journal_facts_krynn.h has what
// they are and how the two stores' documents share them.

#include <array>

#include "amberfolio/host/journal_facts.h"
#include "journal_facts_krynn.h"

namespace amberfolio::host::journal_rows {
namespace {

constexpr std::array<journal_text_fragment, 2> entry001{{
    {.page = 15, .box = {.left = 430, .bottom = 511, .right = 595, .top = 512}},
    {.page = 15,
     .box = {.left = 429, .bottom = 301, .right = 595, .top = 498},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry001_fixes{{
    {.at = 0, .read = "L7 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry002{{
    {.page = 15, .box = {.left = 430, .bottom = 283, .right = 595, .top = 284}},
    {.page = 15,
     .box = {.left = 430, .bottom = 174, .right = 595, .top = 271},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry002_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry003{{
    {.page = 15, .box = {.left = 431, .bottom = 156, .right = 595, .top = 157}},
    {.page = 15,
     .box = {.left = 431, .bottom = 43, .right = 595, .top = 143},
     .begins_paragraph = true},
    {.page = 15, .box = {.left = 612, .bottom = 424, .right = 793, .top = 513}},
}};
constexpr std::array<journal_text_fix, 3> entry003_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 232, .read = "'", .printed = "\""},
    {.at = 505, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry004{{
    {.page = 15, .box = {.left = 613, .bottom = 406, .right = 793, .top = 407}},
    {.page = 15,
     .box = {.left = 612, .bottom = 288, .right = 793, .top = 393},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry004_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 213, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry005{{
    {.page = 15, .box = {.left = 613, .bottom = 270, .right = 793, .top = 271}},
    {.page = 15,
     .box = {.left = 613, .bottom = 185, .right = 793, .top = 258},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry005_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 2, .read = "j", .printed = "J"},
}};
constexpr std::array<journal_text_fragment, 2> entry006{{
    {.page = 15, .box = {.left = 614, .bottom = 167, .right = 793, .top = 168}},
    {.page = 15,
     .box = {.left = 613, .bottom = 89, .right = 793, .top = 154},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry006_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 71, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry007{{
    {.page = 16, .box = {.left = 34, .bottom = 531, .right = 205, .top = 532}},
    {.page = 16,
     .box = {.left = 33, .bottom = 298, .right = 205, .top = 518},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry007_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry008{{
    {.page = 16, .box = {.left = 33, .bottom = 280, .right = 205, .top = 281}},
    {.page = 16,
     .box = {.left = 33, .bottom = 182, .right = 205, .top = 267},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry008_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry009{{
    {.page = 16, .box = {.left = 33, .bottom = 164, .right = 205, .top = 165}},
    {.page = 16,
     .box = {.left = 33, .bottom = 114, .right = 205, .top = 151},
     .begins_paragraph = true},
    {.page = 16, .box = {.left = 216, .bottom = 318, .right = 400, .top = 534}},
}};
constexpr std::array<journal_text_fix, 1> entry009_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry010{{
    {.page = 16, .box = {.left = 216, .bottom = 300, .right = 400, .top = 301}},
    {.page = 16,
     .box = {.left = 216, .bottom = 194, .right = 400, .top = 287},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry010_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry011{{
    {.page = 16, .box = {.left = 216, .bottom = 176, .right = 400, .top = 177}},
    {.page = 16,
     .box = {.left = 216, .bottom = 75, .right = 400, .top = 163},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry011_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry012{{
    {.page = 16, .box = {.left = 435, .bottom = 532, .right = 595, .top = 533}},
    {.page = 16,
     .box = {.left = 434, .bottom = 431, .right = 595, .top = 520},
     .begins_paragraph = true},
    {.page = 16, .box = {.left = 616, .bottom = 448, .right = 793, .top = 537}},
}};
constexpr std::array<journal_text_fix, 2> entry012_fixes{{
    {.at = 0, .read = ",J ", .printed = ""},
    {.at = 60, .read = "Ca", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 1> entry013{{
    {.page = 16, .box = {.left = 434, .bottom = 397, .right = 595, .top = 398}},
}};
constexpr std::array<journal_text_fix, 1> entry013_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry014{{
    {.page = 17, .box = {.left = 31, .bottom = 534, .right = 205, .top = 535}},
    {.page = 17,
     .box = {.left = 30, .bottom = 376, .right = 205, .top = 521},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry014_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry015{{
    {.page = 17, .box = {.left = 30, .bottom = 358, .right = 205, .top = 359}},
    {.page = 17,
     .box = {.left = 29, .bottom = 236, .right = 205, .top = 345},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry015_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 244, .read = "Q", .printed = "G"},
    {.at = 431, .read = "", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry016{{
    {.page = 17, .box = {.left = 30, .bottom = 218, .right = 205, .top = 219}},
    {.page = 17,
     .box = {.left = 29, .bottom = 38, .right = 205, .top = 206},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry016_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 514, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry017{{
    {.page = 17, .box = {.left = 214, .bottom = 533, .right = 400, .top = 534}},
    {.page = 17,
     .box = {.left = 213, .bottom = 483, .right = 400, .top = 520},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry017_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry018{{
    {.page = 17, .box = {.left = 214, .bottom = 465, .right = 400, .top = 466}},
    {.page = 17,
     .box = {.left = 213, .bottom = 168, .right = 400, .top = 452},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry018_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 871, .read = ",", .printed = "."},
}};
constexpr std::array<journal_text_fragment, 2> entry019{{
    {.page = 17, .box = {.left = 426, .bottom = 533, .right = 595, .top = 534}},
    {.page = 17,
     .box = {.left = 426, .bottom = 424, .right = 595, .top = 520},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry019_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry020{{
    {.page = 17, .box = {.left = 426, .bottom = 406, .right = 595, .top = 407}},
    {.page = 17,
     .box = {.left = 425, .bottom = 263, .right = 595, .top = 394},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry020_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry021{{
    {.page = 17, .box = {.left = 609, .bottom = 532, .right = 793, .top = 533}},
    {.page = 17,
     .box = {.left = 608, .bottom = 424, .right = 793, .top = 519},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry021_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry022{{
    {.page = 17, .box = {.left = 609, .bottom = 406, .right = 793, .top = 407}},
    {.page = 17,
     .box = {.left = 608, .bottom = 244, .right = 793, .top = 393},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry022_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 1> entry023{{
    {.page = 17, .box = {.left = 427, .bottom = 195, .right = 595, .top = 196}},
}};
constexpr std::array<journal_text_fix, 1> entry023_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry024{{
    {.page = 18, .box = {.left = 42, .bottom = 534, .right = 205, .top = 535}},
    {.page = 18,
     .box = {.left = 42, .bottom = 333, .right = 205, .top = 521},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry024_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 182, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry025{{
    {.page = 18, .box = {.left = 42, .bottom = 314, .right = 205, .top = 315}},
    {.page = 18,
     .box = {.left = 42, .bottom = 177, .right = 205, .top = 302},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry025_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 37, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry026{{
    {.page = 18, .box = {.left = 43, .bottom = 159, .right = 205, .top = 160}},
    {.page = 18,
     .box = {.left = 42, .bottom = 62, .right = 205, .top = 146},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry026_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 21, .read = "Q", .printed = "G"},
    {.at = 57, .read = "", .printed = "."},
}};
constexpr std::array<journal_text_fragment, 2> entry027{{
    {.page = 18, .box = {.left = 225, .bottom = 532, .right = 400, .top = 533}},
    {.page = 18,
     .box = {.left = 225, .bottom = 434, .right = 400, .top = 519},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry027_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry028{{
    {.page = 18, .box = {.left = 225, .bottom = 415, .right = 400, .top = 416}},
    {.page = 18,
     .box = {.left = 225, .bottom = 226, .right = 400, .top = 403},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry028_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 419, .read = "'", .printed = "\""},
    {.at = 573, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry029{{
    {.page = 18, .box = {.left = 226, .bottom = 208, .right = 400, .top = 209}},
    {.page = 18,
     .box = {.left = 225, .bottom = 40, .right = 400, .top = 195},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry029_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry030{{
    {.page = 18, .box = {.left = 429, .bottom = 531, .right = 595, .top = 532}},
    {.page = 18,
     .box = {.left = 428, .bottom = 421, .right = 595, .top = 518},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry030_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 2, .read = "j", .printed = "J"},
}};
constexpr std::array<journal_text_fragment, 2> entry031{{
    {.page = 18, .box = {.left = 428, .bottom = 403, .right = 595, .top = 404}},
    {.page = 18,
     .box = {.left = 427, .bottom = 342, .right = 595, .top = 390},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry031_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry032{{
    {.page = 18, .box = {.left = 428, .bottom = 323, .right = 595, .top = 324}},
    {.page = 18,
     .box = {.left = 427, .bottom = 174, .right = 595, .top = 310},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry032_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 20, .read = "C~", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry033{{
    {.page = 18, .box = {.left = 427, .bottom = 156, .right = 595, .top = 157}},
    {.page = 18,
     .box = {.left = 426, .bottom = 58, .right = 595, .top = 143},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry033_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 20, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry034{{
    {.page = 18, .box = {.left = 612, .bottom = 530, .right = 793, .top = 531}},
    {.page = 18,
     .box = {.left = 611, .bottom = 465, .right = 793, .top = 517},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry034_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 20, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry035{{
    {.page = 18, .box = {.left = 611, .bottom = 448, .right = 793, .top = 449}},
    {.page = 18,
     .box = {.left = 610, .bottom = 285, .right = 793, .top = 435},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry035_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 2, .read = "j", .printed = "J"},
}};
constexpr std::array<journal_text_fragment, 3> entry036{{
    {.page = 18, .box = {.left = 610, .bottom = 268, .right = 793, .top = 269}},
    {.page = 18,
     .box = {.left = 609, .bottom = 31, .right = 793, .top = 255},
     .begins_paragraph = true},
    {.page = 19, .box = {.left = 38, .bottom = 512, .right = 205, .top = 537}},
}};
constexpr std::array<journal_text_fix, 1> entry036_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry037{{
    {.page = 19, .box = {.left = 39, .bottom = 494, .right = 205, .top = 495}},
    {.page = 19,
     .box = {.left = 39, .bottom = 324, .right = 205, .top = 481},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry037_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry038{{
    {.page = 19, .box = {.left = 40, .bottom = 306, .right = 205, .top = 307}},
    {.page = 19,
     .box = {.left = 39, .bottom = 89, .right = 205, .top = 294},
     .begins_paragraph = true},
    {.page = 19, .box = {.left = 221, .bottom = 485, .right = 400, .top = 538}},
}};
constexpr std::array<journal_text_fix, 5> entry038_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 20, .read = "'", .printed = "\""},
    {.at = 722, .read = "!", .printed = "?"},
    {.at = 743, .read = "", .printed = "\""},
    {.at = 803, .read = "n", .printed = "rr"},
}};
constexpr std::array<journal_text_fragment, 2> entry039{{
    {.page = 19, .box = {.left = 222, .bottom = 467, .right = 400, .top = 468}},
    {.page = 19,
     .box = {.left = 222, .bottom = 329, .right = 400, .top = 454},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry039_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 367, .read = "", .printed = " "},
    {.at = 384, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 2> entry040{{
    {.page = 19, .box = {.left = 223, .bottom = 310, .right = 400, .top = 311}},
    {.page = 19,
     .box = {.left = 222, .bottom = 66, .right = 400, .top = 298},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry040_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 540, .read = "m", .printed = "rn"},
}};
constexpr std::array<journal_text_fragment, 2> entry041{{
    {.page = 19, .box = {.left = 435, .bottom = 533, .right = 595, .top = 534}},
    {.page = 19,
     .box = {.left = 423, .bottom = 435, .right = 595, .top = 520},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> entry042{{
    {.page = 19, .box = {.left = 423, .bottom = 417, .right = 595, .top = 418}},
    {.page = 19,
     .box = {.left = 423, .bottom = 335, .right = 595, .top = 404},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry042_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 161, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 3> entry043{{
    {.page = 19, .box = {.left = 422, .bottom = 318, .right = 595, .top = 319}},
    {.page = 19,
     .box = {.left = 422, .bottom = 290, .right = 595, .top = 304},
     .begins_paragraph = true},
    {.page = 19, .box = {.left = 606, .bottom = 366, .right = 793, .top = 535}},
}};
constexpr std::array<journal_text_fix, 5> entry043_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 20, .read = "'", .printed = "\""},
    {.at = 210, .read = "m", .printed = "rn"},
    {.at = 225, .read = "", .printed = "."},
    {.at = 478, .read = "", .printed = ","},
}};
constexpr std::array<journal_text_fragment, 2> entry044{{
    {.page = 19, .box = {.left = 616, .bottom = 348, .right = 793, .top = 349}},
    {.page = 19,
     .box = {.left = 605, .bottom = 285, .right = 793, .top = 335},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry044_fixes{{
    {.at = 96, .read = "", .printed = "."},
}};
constexpr std::array<journal_text_fragment, 1> entry045{{
    {.page = 19, .box = {.left = 425, .bottom = 250, .right = 595, .top = 251}},
}};
constexpr std::array<journal_text_fix, 1> entry045_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry046{{
    {.page = 20, .box = {.left = 40, .bottom = 532, .right = 205, .top = 533}},
    {.page = 20,
     .box = {.left = 40, .bottom = 434, .right = 205, .top = 519},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry046_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 246, .read = "Q", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry047{{
    {.page = 20, .box = {.left = 41, .bottom = 416, .right = 205, .top = 417}},
    {.page = 20,
     .box = {.left = 41, .bottom = 119, .right = 205, .top = 403},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry047_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry048{{
    {.page = 20, .box = {.left = 44, .bottom = 101, .right = 205, .top = 102}},
    {.page = 20,
     .box = {.left = 44, .bottom = 51, .right = 205, .top = 89},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry048_fixes{{
    {.at = 0, .read = "D ", .printed = ""},
    {.at = 2, .read = "j", .printed = "J"},
}};
constexpr std::array<journal_text_fragment, 2> entry049{{
    {.page = 20, .box = {.left = 223, .bottom = 533, .right = 400, .top = 535}},
    {.page = 20,
     .box = {.left = 223, .bottom = 419, .right = 400, .top = 521},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry049_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 49, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry050{{
    {.page = 20, .box = {.left = 224, .bottom = 401, .right = 400, .top = 403}},
    {.page = 20,
     .box = {.left = 224, .bottom = 260, .right = 400, .top = 388},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry050_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 308, .read = "CQ", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry051{{
    {.page = 20, .box = {.left = 226, .bottom = 242, .right = 400, .top = 243}},
    {.page = 20,
     .box = {.left = 226, .bottom = 92, .right = 400, .top = 229},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry051_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 20, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 3> entry052{{
    {.page = 20, .box = {.left = 228, .bottom = 75, .right = 400, .top = 76}},
    {.page = 20,
     .box = {.left = 228, .bottom = 37, .right = 400, .top = 62},
     .begins_paragraph = true},
    {.page = 20, .box = {.left = 423, .bottom = 501, .right = 595, .top = 538}},
}};
constexpr std::array<journal_text_fix, 1> entry052_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry053{{
    {.page = 20, .box = {.left = 434, .bottom = 483, .right = 595, .top = 484}},
    {.page = 20,
     .box = {.left = 423, .bottom = 392, .right = 595, .top = 470},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry053_fixes{{
    {.at = 0, .read = "j", .printed = "J"},
}};
constexpr std::array<journal_text_fragment, 2> entry054{{
    {.page = 20, .box = {.left = 423, .bottom = 375, .right = 595, .top = 376}},
    {.page = 20,
     .box = {.left = 422, .bottom = 277, .right = 595, .top = 362},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry054_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 152, .read = "!", .printed = "?"},
}};
constexpr std::array<journal_text_fragment, 2> entry055{{
    {.page = 20, .box = {.left = 422, .bottom = 260, .right = 595, .top = 261}},
    {.page = 20,
     .box = {.left = 421, .bottom = 137, .right = 595, .top = 246},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry055_fixes{{
    {.at = 0, .read = "D ", .printed = ""},
    {.at = 20, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 3> entry056{{
    {.page = 20, .box = {.left = 421, .bottom = 120, .right = 595, .top = 121}},
    {.page = 20,
     .box = {.left = 421, .bottom = 31, .right = 595, .top = 107},
     .begins_paragraph = true},
    {.page = 20, .box = {.left = 606, .bottom = 512, .right = 793, .top = 537}},
}};
constexpr std::array<journal_text_fix, 1> entry056_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry057{{
    {.page = 20, .box = {.left = 606, .bottom = 493, .right = 793, .top = 495}},
    {.page = 20,
     .box = {.left = 605, .bottom = 331, .right = 793, .top = 481},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry057_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry058{{
    {.page = 20, .box = {.left = 605, .bottom = 314, .right = 793, .top = 315}},
    {.page = 20,
     .box = {.left = 603, .bottom = 152, .right = 793, .top = 301},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry058_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 402, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 3> entry059{{
    {.page = 20, .box = {.left = 604, .bottom = 134, .right = 793, .top = 135}},
    {.page = 20,
     .box = {.left = 604, .bottom = 49, .right = 793, .top = 121},
     .begins_paragraph = true},
    {.page = 21, .box = {.left = 38, .bottom = 298, .right = 205, .top = 536}},
}};
constexpr std::array<journal_text_fix, 5> entry059_fixes{{
    {.at = 0, .read = "D ", .printed = ""},
    {.at = 2, .read = "j", .printed = "J"},
    {.at = 933, .read = "", .printed = " "},
    {.at = 934, .read = "", .printed = " "},
    {.at = 1044, .read = "!", .printed = "?"},
}};
constexpr std::array<journal_text_fragment, 2> entry060{{
    {.page = 21, .box = {.left = 40, .bottom = 280, .right = 205, .top = 282}},
    {.page = 21,
     .box = {.left = 41, .bottom = 150, .right = 205, .top = 268},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry060_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry061{{
    {.page = 21, .box = {.left = 42, .bottom = 133, .right = 205, .top = 134}},
    {.page = 21,
     .box = {.left = 42, .bottom = 71, .right = 205, .top = 120},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry061_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry062{{
    {.page = 21, .box = {.left = 221, .bottom = 533, .right = 400, .top = 534}},
    {.page = 21,
     .box = {.left = 222, .bottom = 303, .right = 400, .top = 521},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry062_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 310, .read = "m", .printed = "rn"},
    {.at = 394, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 1> entry063{{
    {.page = 21, .box = {.left = 422, .bottom = 534, .right = 595, .top = 535}},
}};
constexpr std::array<journal_text_fix, 1> entry063_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry064{{
    {.page = 21, .box = {.left = 419, .bottom = 285, .right = 595, .top = 286}},
    {.page = 21,
     .box = {.left = 419, .bottom = 200, .right = 595, .top = 272},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry064_fixes{{
    {.at = 0, .read = "D ", .printed = ""},
    {.at = 2, .read = "j", .printed = "J"},
    {.at = 95, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 2> entry065{{
    {.page = 21, .box = {.left = 430, .bottom = 181, .right = 595, .top = 183}},
    {.page = 21,
     .box = {.left = 418, .bottom = 56, .right = 595, .top = 169},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> entry066{{
    {.page = 21, .box = {.left = 603, .bottom = 532, .right = 793, .top = 534}},
    {.page = 21,
     .box = {.left = 603, .bottom = 448, .right = 793, .top = 520},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry066_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 273, .read = "C,", .printed = "G"},
}};
constexpr std::array<journal_text_fragment, 2> entry067{{
    {.page = 21, .box = {.left = 603, .bottom = 431, .right = 793, .top = 432}},
    {.page = 21,
     .box = {.left = 602, .bottom = 249, .right = 793, .top = 418},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry067_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry068{{
    {.page = 21, .box = {.left = 601, .bottom = 231, .right = 793, .top = 233}},
    {.page = 21,
     .box = {.left = 601, .bottom = 125, .right = 793, .top = 219},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry068_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry069{{
    {.page = 22, .box = {.left = 55, .bottom = 534, .right = 205, .top = 535}},
    {.page = 22,
     .box = {.left = 43, .bottom = 96, .right = 205, .top = 521},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 6> entry069_fixes{{
    {.at = 164, .read = "m", .printed = "rn"},
    {.at = 179, .read = "", .printed = "."},
    {.at = 607, .read = "Q", .printed = "G"},
    {.at = 629, .read = "", .printed = "."},
    {.at = 677, .read = "", .printed = "."},
    {.at = 985, .read = "", .printed = "."},
}};
constexpr std::array<journal_text_fragment, 2> entry070{{
    {.page = 22, .box = {.left = 227, .bottom = 535, .right = 400, .top = 536}},
    {.page = 22,
     .box = {.left = 226, .bottom = 329, .right = 400, .top = 522},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry070_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 2, .read = "j", .printed = "J"},
}};
constexpr std::array<journal_text_fragment, 2> entry071{{
    {.page = 22, .box = {.left = 235, .bottom = 311, .right = 400, .top = 312}},
    {.page = 22,
     .box = {.left = 227, .bottom = 126, .right = 400, .top = 298},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry071_fixes{{
    {.at = 0, .read = "l ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 1> entry072{{
    {.page = 22, .box = {.left = 427, .bottom = 535, .right = 595, .top = 536}},
}};
constexpr std::array<journal_text_fix, 1> entry072_fixes{{
    {.at = 0, .read = "Q ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry073{{
    {.page = 22, .box = {.left = 424, .bottom = 228, .right = 595, .top = 229}},
    {.page = 22,
     .box = {.left = 422, .bottom = 47, .right = 595, .top = 215},
     .begins_paragraph = true},
    {.page = 22, .box = {.left = 606, .bottom = 203, .right = 793, .top = 230}},
}};
constexpr std::array<journal_text_fix, 3> entry073_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 561, .read = "'", .printed = "\""},
    {.at = 698, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry074{{
    {.page = 22, .box = {.left = 617, .bottom = 186, .right = 793, .top = 187}},
    {.page = 22,
     .box = {.left = 605, .bottom = 77, .right = 793, .top = 173},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry074_fixes{{
    {.at = 0, .read = ".", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry075{{
    {.page = 23, .box = {.left = 44, .bottom = 535, .right = 205, .top = 536}},
    {.page = 23,
     .box = {.left = 44, .bottom = 329, .right = 205, .top = 522},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry075_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 59, .read = "", .printed = "."},
}};
constexpr std::array<journal_text_fragment, 2> entry076{{
    {.page = 23, .box = {.left = 57, .bottom = 311, .right = 205, .top = 312}},
    {.page = 23,
     .box = {.left = 46, .bottom = 184, .right = 205, .top = 298},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry076_fixes{{
    {.at = 18, .read = "", .printed = "..."},
}};
constexpr std::array<journal_text_fragment, 2> entry077{{
    {.page = 23, .box = {.left = 47, .bottom = 166, .right = 205, .top = 167}},
    {.page = 23,
     .box = {.left = 48, .bottom = 63, .right = 205, .top = 154},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry077_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry078{{
    {.page = 23, .box = {.left = 227, .bottom = 536, .right = 400, .top = 537}},
    {.page = 23,
     .box = {.left = 209, .bottom = 474, .right = 400, .top = 523},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> entry078_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 53, .read = "!", .printed = "?"},
}};
constexpr std::array<journal_text_fragment, 2> entry079{{
    {.page = 23, .box = {.left = 227, .bottom = 456, .right = 400, .top = 457}},
    {.page = 23,
     .box = {.left = 228, .bottom = 270, .right = 400, .top = 444},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry079_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 20, .read = "Cf", .printed = "G"},
    {.at = 58, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> entry080{{
    {.page = 23, .box = {.left = 229, .bottom = 252, .right = 400, .top = 253}},
    {.page = 23,
     .box = {.left = 229, .bottom = 60, .right = 400, .top = 240},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry080_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 1> entry081{{
    {.page = 23, .box = {.left = 428, .bottom = 535, .right = 595, .top = 536}},
}};
constexpr std::array<journal_text_fix, 1> entry081_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry082{{
    {.page = 23, .box = {.left = 426, .bottom = 255, .right = 595, .top = 256}},
    {.page = 23,
     .box = {.left = 425, .bottom = 128, .right = 595, .top = 241},
     .begins_paragraph = true},
    {.page = 23, .box = {.left = 609, .bottom = 444, .right = 793, .top = 536}},
}};
constexpr std::array<journal_text_fix, 3> entry082_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 378, .read = ",", .printed = "."},
    {.at = 526, .read = " V", .printed = "U"},
}};
constexpr std::array<journal_text_fragment, 2> entry083{{
    {.page = 23, .box = {.left = 609, .bottom = 426, .right = 793, .top = 427}},
    {.page = 23,
     .box = {.left = 609, .bottom = 335, .right = 793, .top = 413},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry083_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry084{{
    {.page = 23, .box = {.left = 609, .bottom = 318, .right = 793, .top = 319}},
    {.page = 23,
     .box = {.left = 607, .bottom = 192, .right = 793, .top = 305},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> entry084_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry085{{
    {.page = 23, .box = {.left = 608, .bottom = 174, .right = 793, .top = 175}},
    {.page = 23,
     .box = {.left = 607, .bottom = 89, .right = 793, .top = 161},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> entry085_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 2, .read = "j", .printed = "J"},
    {.at = 20, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 1> entry086{{
    {.page = 24, .box = {.left = 44, .bottom = 543, .right = 205, .top = 544}},
}};
constexpr std::array<journal_text_fix, 1> entry086_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 3> entry087{{
    {.page = 24, .box = {.left = 45, .bottom = 280, .right = 205, .top = 281}},
    {.page = 24,
     .box = {.left = 45, .bottom = 217, .right = 205, .top = 267},
     .begins_paragraph = true},
    {.page = 24, .box = {.left = 227, .bottom = 436, .right = 400, .top = 538}},
}};
constexpr std::array<journal_text_fix, 1> entry087_fixes{{
    {.at = 0, .read = "U", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> entry088{{
    {.page = 24, .box = {.left = 227, .bottom = 418, .right = 400, .top = 419}},
    {.page = 24,
     .box = {.left = 227, .bottom = 209, .right = 400, .top = 405},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 4> entry088_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
    {.at = 148, .read = "m", .printed = "rn"},
    {.at = 328, .read = "'", .printed = "\""},
    {.at = 554, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale01{{
    {.page = 24, .box = {.left = 425, .bottom = 514, .right = 595, .top = 515}},
    {.page = 24,
     .box = {.left = 425, .bottom = 464, .right = 595, .top = 501},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale01_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 41, .read = "s", .printed = "a"},
}};
constexpr std::array<journal_text_fragment, 2> tale02{{
    {.page = 24, .box = {.left = 425, .bottom = 446, .right = 595, .top = 447}},
    {.page = 24,
     .box = {.left = 424, .bottom = 408, .right = 595, .top = 433},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale02_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale03{{
    {.page = 24, .box = {.left = 424, .bottom = 390, .right = 595, .top = 391}},
    {.page = 24,
     .box = {.left = 424, .bottom = 364, .right = 595, .top = 377},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale03_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale04{{
    {.page = 24, .box = {.left = 424, .bottom = 347, .right = 595, .top = 348}},
    {.page = 24,
     .box = {.left = 423, .bottom = 297, .right = 595, .top = 333},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale04_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale05{{
    {.page = 24, .box = {.left = 423, .bottom = 279, .right = 595, .top = 280}},
    {.page = 24,
     .box = {.left = 423, .bottom = 217, .right = 595, .top = 265},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale05_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 17, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale06{{
    {.page = 24, .box = {.left = 422, .bottom = 199, .right = 595, .top = 200}},
    {.page = 24,
     .box = {.left = 422, .bottom = 138, .right = 595, .top = 186},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale06_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale07{{
    {.page = 24, .box = {.left = 422, .bottom = 120, .right = 595, .top = 121}},
    {.page = 24,
     .box = {.left = 422, .bottom = 82, .right = 595, .top = 106},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale07_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale08{{
    {.page = 24, .box = {.left = 606, .bottom = 294, .right = 793, .top = 295}},
    {.page = 24,
     .box = {.left = 605, .bottom = 244, .right = 793, .top = 281},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale08_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale09{{
    {.page = 24, .box = {.left = 605, .bottom = 227, .right = 793, .top = 228}},
    {.page = 24,
     .box = {.left = 605, .bottom = 188, .right = 793, .top = 214},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale09_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale10{{
    {.page = 24, .box = {.left = 605, .bottom = 171, .right = 793, .top = 172}},
    {.page = 24,
     .box = {.left = 604, .bottom = 97, .right = 793, .top = 158},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale10_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale11{{
    {.page = 24, .box = {.left = 604, .bottom = 80, .right = 793, .top = 81}},
    {.page = 24,
     .box = {.left = 604, .bottom = 54, .right = 793, .top = 66},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale11_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale12{{
    {.page = 25, .box = {.left = 45, .bottom = 533, .right = 205, .top = 534}},
    {.page = 25,
     .box = {.left = 45, .bottom = 507, .right = 205, .top = 520},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale12_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale13{{
    {.page = 25, .box = {.left = 45, .bottom = 489, .right = 205, .top = 490}},
    {.page = 25,
     .box = {.left = 45, .bottom = 451, .right = 205, .top = 476},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale13_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale14{{
    {.page = 25, .box = {.left = 45, .bottom = 433, .right = 205, .top = 434}},
    {.page = 25,
     .box = {.left = 45, .bottom = 311, .right = 205, .top = 420},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale14_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 18, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale15{{
    {.page = 25, .box = {.left = 46, .bottom = 293, .right = 205, .top = 294}},
    {.page = 25,
     .box = {.left = 47, .bottom = 243, .right = 205, .top = 281},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale15_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale16{{
    {.page = 25, .box = {.left = 47, .bottom = 225, .right = 205, .top = 227}},
    {.page = 25,
     .box = {.left = 47, .bottom = 176, .right = 205, .top = 213},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale16_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 91, .read = "", .printed = "-"},
}};
constexpr std::array<journal_text_fragment, 2> tale17{{
    {.page = 25, .box = {.left = 48, .bottom = 158, .right = 205, .top = 159}},
    {.page = 25,
     .box = {.left = 48, .bottom = 132, .right = 205, .top = 145},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale17_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale18{{
    {.page = 25, .box = {.left = 48, .bottom = 114, .right = 205, .top = 115}},
    {.page = 25,
     .box = {.left = 48, .bottom = 88, .right = 205, .top = 102},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale18_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale19{{
    {.page = 25, .box = {.left = 49, .bottom = 71, .right = 205, .top = 72}},
    {.page = 25,
     .box = {.left = 48, .bottom = 45, .right = 205, .top = 58},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale19_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale20{{
    {.page = 25, .box = {.left = 227, .bottom = 534, .right = 400, .top = 535}},
    {.page = 25,
     .box = {.left = 227, .bottom = 472, .right = 400, .top = 521},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale20_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale21{{
    {.page = 25, .box = {.left = 228, .bottom = 454, .right = 400, .top = 455}},
    {.page = 25,
     .box = {.left = 228, .bottom = 344, .right = 400, .top = 441},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale21_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale22{{
    {.page = 25, .box = {.left = 229, .bottom = 326, .right = 400, .top = 327}},
    {.page = 25,
     .box = {.left = 229, .bottom = 288, .right = 400, .top = 313},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale22_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale23{{
    {.page = 25, .box = {.left = 229, .bottom = 270, .right = 400, .top = 271}},
    {.page = 25,
     .box = {.left = 229, .bottom = 245, .right = 400, .top = 258},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale23_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale24{{
    {.page = 25, .box = {.left = 230, .bottom = 227, .right = 400, .top = 228}},
    {.page = 25,
     .box = {.left = 230, .bottom = 201, .right = 400, .top = 214},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale24_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale25{{
    {.page = 25, .box = {.left = 230, .bottom = 183, .right = 400, .top = 184}},
    {.page = 25,
     .box = {.left = 230, .bottom = 133, .right = 400, .top = 170},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale25_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale26{{
    {.page = 25, .box = {.left = 231, .bottom = 115, .right = 400, .top = 116}},
    {.page = 25,
     .box = {.left = 231, .bottom = 77, .right = 400, .top = 103},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale26_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale27{{
    {.page = 25, .box = {.left = 422, .bottom = 295, .right = 595, .top = 296}},
    {.page = 25,
     .box = {.left = 422, .bottom = 256, .right = 595, .top = 282},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale27_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 18, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale28{{
    {.page = 25, .box = {.left = 422, .bottom = 239, .right = 595, .top = 241}},
    {.page = 25,
     .box = {.left = 421, .bottom = 189, .right = 595, .top = 226},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale28_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 18, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale29{{
    {.page = 25, .box = {.left = 421, .bottom = 171, .right = 595, .top = 173}},
    {.page = 25,
     .box = {.left = 421, .bottom = 134, .right = 595, .top = 158},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale29_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale30{{
    {.page = 25, .box = {.left = 420, .bottom = 116, .right = 595, .top = 117}},
    {.page = 25,
     .box = {.left = 420, .bottom = 31, .right = 595, .top = 103},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale30_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale31{{
    {.page = 25, .box = {.left = 604, .bottom = 293, .right = 793, .top = 294}},
    {.page = 25,
     .box = {.left = 604, .bottom = 231, .right = 793, .top = 281},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale31_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale32{{
    {.page = 25, .box = {.left = 604, .bottom = 213, .right = 793, .top = 215}},
    {.page = 25,
     .box = {.left = 602, .bottom = 100, .right = 793, .top = 201},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale32_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale33{{
    {.page = 26, .box = {.left = 43, .bottom = 532, .right = 205, .top = 533}},
    {.page = 26,
     .box = {.left = 43, .bottom = 481, .right = 205, .top = 519},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale33_fixes{{
    {.at = 0, .read = "J ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale34{{
    {.page = 26, .box = {.left = 43, .bottom = 464, .right = 205, .top = 465}},
    {.page = 26,
     .box = {.left = 43, .bottom = 438, .right = 205, .top = 451},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale34_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale35{{
    {.page = 26, .box = {.left = 44, .bottom = 420, .right = 205, .top = 421}},
    {.page = 26,
     .box = {.left = 43, .bottom = 382, .right = 205, .top = 407},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale35_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale36{{
    {.page = 26, .box = {.left = 44, .bottom = 364, .right = 205, .top = 365}},
    {.page = 26,
     .box = {.left = 44, .bottom = 326, .right = 205, .top = 351},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale36_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale37{{
    {.page = 26, .box = {.left = 44, .bottom = 308, .right = 205, .top = 309}},
    {.page = 26,
     .box = {.left = 44, .bottom = 282, .right = 205, .top = 295},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale37_fixes{{
    {.at = 0, .read = "U ", .printed = ""},
    {.at = 18, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale38{{
    {.page = 26, .box = {.left = 44, .bottom = 264, .right = 205, .top = 265}},
    {.page = 26,
     .box = {.left = 45, .bottom = 238, .right = 205, .top = 251},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale38_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale39{{
    {.page = 26, .box = {.left = 45, .bottom = 220, .right = 205, .top = 221}},
    {.page = 26,
     .box = {.left = 45, .bottom = 170, .right = 205, .top = 207},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale39_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale40{{
    {.page = 26, .box = {.left = 45, .bottom = 153, .right = 205, .top = 154}},
    {.page = 26,
     .box = {.left = 45, .bottom = 126, .right = 205, .top = 140},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale40_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale41{{
    {.page = 26, .box = {.left = 226, .bottom = 533, .right = 400, .top = 534}},
    {.page = 26,
     .box = {.left = 226, .bottom = 446, .right = 400, .top = 520},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale41_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 177, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale42{{
    {.page = 26, .box = {.left = 226, .bottom = 429, .right = 400, .top = 430}},
    {.page = 26,
     .box = {.left = 227, .bottom = 331, .right = 400, .top = 416},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale42_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale43{{
    {.page = 26, .box = {.left = 227, .bottom = 313, .right = 400, .top = 314}},
    {.page = 26,
     .box = {.left = 227, .bottom = 263, .right = 400, .top = 300},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale43_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 18, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale44{{
    {.page = 26, .box = {.left = 227, .bottom = 245, .right = 400, .top = 246}},
    {.page = 26,
     .box = {.left = 228, .bottom = 207, .right = 400, .top = 232},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale44_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 19, .read = " ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale45{{
    {.page = 26, .box = {.left = 228, .bottom = 189, .right = 400, .top = 190}},
    {.page = 26,
     .box = {.left = 228, .bottom = 151, .right = 400, .top = 176},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale45_fixes{{
    {.at = 0, .read = "Q ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale46{{
    {.page = 26, .box = {.left = 228, .bottom = 132, .right = 400, .top = 133}},
    {.page = 26,
     .box = {.left = 228, .bottom = 46, .right = 400, .top = 119},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale46_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale47{{
    {.page = 26, .box = {.left = 426, .bottom = 533, .right = 595, .top = 534}},
    {.page = 26,
     .box = {.left = 426, .bottom = 495, .right = 595, .top = 520},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale47_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 18, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale48{{
    {.page = 26, .box = {.left = 425, .bottom = 477, .right = 595, .top = 478}},
    {.page = 26,
     .box = {.left = 424, .bottom = 367, .right = 595, .top = 464},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale48_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 287, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 2> tale49{{
    {.page = 26, .box = {.left = 424, .bottom = 349, .right = 595, .top = 350}},
    {.page = 26,
     .box = {.left = 424, .bottom = 311, .right = 595, .top = 336},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale49_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale50{{
    {.page = 26, .box = {.left = 424, .bottom = 293, .right = 595, .top = 294}},
    {.page = 26,
     .box = {.left = 423, .bottom = 144, .right = 595, .top = 281},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale50_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale51{{
    {.page = 26, .box = {.left = 423, .bottom = 126, .right = 595, .top = 127}},
    {.page = 26,
     .box = {.left = 422, .bottom = 64, .right = 595, .top = 113},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale51_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 93, .read = "\n\n", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 2> tale52{{
    {.page = 26, .box = {.left = 608, .bottom = 532, .right = 793, .top = 533}},
    {.page = 26,
     .box = {.left = 607, .bottom = 493, .right = 793, .top = 519},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale52_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 18, .read = "'", .printed = "\""},
}};
constexpr std::array<journal_text_fragment, 2> tale53{{
    {.page = 26, .box = {.left = 607, .bottom = 475, .right = 793, .top = 477}},
    {.page = 26,
     .box = {.left = 606, .bottom = 342, .right = 793, .top = 463},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 3> tale53_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 337, .read = "", .printed = " "},
    {.at = 338, .read = "", .printed = " "},
}};
constexpr std::array<journal_text_fragment, 2> tale54{{
    {.page = 26, .box = {.left = 606, .bottom = 324, .right = 793, .top = 325}},
    {.page = 26,
     .box = {.left = 606, .bottom = 273, .right = 793, .top = 311},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 2> tale54_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
    {.at = 153, .read = "'", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale55{{
    {.page = 26, .box = {.left = 606, .bottom = 256, .right = 793, .top = 257}},
    {.page = 26,
     .box = {.left = 606, .bottom = 218, .right = 793, .top = 243},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale55_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale56{{
    {.page = 26, .box = {.left = 606, .bottom = 200, .right = 793, .top = 201}},
    {.page = 26,
     .box = {.left = 605, .bottom = 150, .right = 793, .top = 187},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale56_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};
constexpr std::array<journal_text_fragment, 2> tale57{{
    {.page = 26, .box = {.left = 605, .bottom = 132, .right = 793, .top = 134}},
    {.page = 26,
     .box = {.left = 605, .bottom = 94, .right = 793, .top = 119},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fix, 1> tale57_fixes{{
    {.at = 0, .read = "0 ", .printed = ""},
}};

/// The items as both stores have them, without their pictures.
constexpr std::array<journal_entry_fact, 145> items{{
    {.kind = journal_kind::entry,
     .number = 1,
     .text = entry001,
     .text_sha256 =
         "1b14204613f447bd0cb66acd4ea907aa2f479991021c1bb0123e7a1e55f49f42",
     .fixes = entry001_fixes},
    {.kind = journal_kind::entry,
     .number = 2,
     .text = entry002,
     .text_sha256 =
         "0d6ffd7f8f0855cd2086339ac5f275c2e4141793e2a65b808ca6cea46b830631",
     .fixes = entry002_fixes},
    {.kind = journal_kind::entry,
     .number = 3,
     .text = entry003,
     .text_sha256 =
         "3a063f9378b6e5503158cbf8b8e84c2b65d0f839754814613f4b3cd163750fb6",
     .fixes = entry003_fixes},
    {.kind = journal_kind::entry,
     .number = 4,
     .text = entry004,
     .text_sha256 =
         "fa15f746ed6e5097ab341bf18cbdb327d3c38a604534f85c67b509cc67c7f654",
     .fixes = entry004_fixes},
    {.kind = journal_kind::entry,
     .number = 5,
     .text = entry005,
     .text_sha256 =
         "ff26a4b0fd1e1dd8fe8653a81f67f7bf2df6a991771687d759bdbc9517948140",
     .fixes = entry005_fixes},
    {.kind = journal_kind::entry,
     .number = 6,
     .text = entry006,
     .text_sha256 =
         "f0ca51119659ccd3b8b03e562a658b6496fc80b2911b961806c9c48c4b41a92e",
     .fixes = entry006_fixes},
    {.kind = journal_kind::entry,
     .number = 7,
     .text = entry007,
     .text_sha256 =
         "da9cfa5b8a2881f646afc8a334909b43c303e0356f53b7f231e1e97c9f07e7d9",
     .fixes = entry007_fixes},
    {.kind = journal_kind::entry,
     .number = 8,
     .text = entry008,
     .text_sha256 =
         "2b6c3c9b88c09d6243b4aa06c3031af6de083e38e8c576c514c5e296bab09d75",
     .fixes = entry008_fixes},
    {.kind = journal_kind::entry,
     .number = 9,
     .text = entry009,
     .text_sha256 =
         "995bc928ba168fbe800138a3625499bd68515739c31d0b9a5c7fd65a9e026d08",
     .fixes = entry009_fixes},
    {.kind = journal_kind::entry,
     .number = 10,
     .text = entry010,
     .text_sha256 =
         "b64d9cdbb2c984277c656f333b2bd142908dae2fcf98e4e2482a8e399d77f35b",
     .fixes = entry010_fixes},
    {.kind = journal_kind::entry,
     .number = 11,
     .text = entry011,
     .text_sha256 =
         "5a38aaf24146c3788d08b8b322c455953876f2c41302e48ed991605a2c91be35",
     .fixes = entry011_fixes},
    {.kind = journal_kind::entry,
     .number = 12,
     .text = entry012,
     .text_sha256 =
         "0d0ca42cd0cc259b0a69eab5cf85907780343841bd1536d5b4263e6fe744b759",
     .fixes = entry012_fixes},
    {.kind = journal_kind::entry,
     .number = 13,
     .text = entry013,
     .text_sha256 =
         "1d86edd7a6ba5cc6ae6e3342ca910fcde52b62d90c2c159c9df546195a8cf0ea",
     .fixes = entry013_fixes},
    {.kind = journal_kind::entry,
     .number = 14,
     .text = entry014,
     .text_sha256 =
         "a5234094236db89e66320f59070fb471af3f3ac0118205be4bb5bc6f276eb330",
     .fixes = entry014_fixes},
    {.kind = journal_kind::entry,
     .number = 15,
     .text = entry015,
     .text_sha256 =
         "c8592d4282a5f0ccfa2714d9d109c745961f3456afc24009a6b913037d1fa418",
     .fixes = entry015_fixes},
    {.kind = journal_kind::entry,
     .number = 16,
     .text = entry016,
     .text_sha256 =
         "3186995c050817ecc0a84055db8b22dd4cebe0bc76c490b4be5e6c397ccf4f15",
     .fixes = entry016_fixes},
    {.kind = journal_kind::entry,
     .number = 17,
     .text = entry017,
     .text_sha256 =
         "8104fb6ff8fb26630acd18991fefabb284b9dd3535acad6297329c23a11ed5b6",
     .fixes = entry017_fixes},
    {.kind = journal_kind::entry,
     .number = 18,
     .text = entry018,
     .text_sha256 =
         "e9f91ff7ce2113dc2001b9292c51c8d989fa26527860eb3b3403ad159158fc25",
     .fixes = entry018_fixes},
    {.kind = journal_kind::entry,
     .number = 19,
     .text = entry019,
     .text_sha256 =
         "9d159b3a68078ef184fc473dd4b63e52870d5d3e632e66942b1fa11d67051077",
     .fixes = entry019_fixes},
    {.kind = journal_kind::entry,
     .number = 20,
     .text = entry020,
     .text_sha256 =
         "4f0ed0815b60eea403107ff8566145cd4aac473a330adc026882bbdedab08949",
     .fixes = entry020_fixes},
    {.kind = journal_kind::entry,
     .number = 21,
     .text = entry021,
     .text_sha256 =
         "43400b0a14ab5ab4ec2e0cad02f843cbb5a871110f46f77f1af887b1fd3a150b",
     .fixes = entry021_fixes},
    {.kind = journal_kind::entry,
     .number = 22,
     .text = entry022,
     .text_sha256 =
         "3ca9010413aca5f4c2487541589a2e08aad969a3b43408538c45d18b07cc7a2e",
     .fixes = entry022_fixes},
    {.kind = journal_kind::entry,
     .number = 23,
     .text = entry023,
     .text_sha256 =
         "3dd0b6bff7190ad030bca4e104aa8f0ce331767951db89794c3e70ea8da01c1c",
     .fixes = entry023_fixes},
    {.kind = journal_kind::entry,
     .number = 24,
     .text = entry024,
     .text_sha256 =
         "d9111d98429a11da61eb503fa3ec51330a57ebdcd542fc2df2c3b628d31c51a9",
     .fixes = entry024_fixes},
    {.kind = journal_kind::entry,
     .number = 25,
     .text = entry025,
     .text_sha256 =
         "bb38079a4691362826c69739b6604d82a0e45bd29b4eddbb23ead2c6749fd1b3",
     .fixes = entry025_fixes},
    {.kind = journal_kind::entry,
     .number = 26,
     .text = entry026,
     .text_sha256 =
         "dc835d7f6da034ae9a60d917be0a03c04de507473716b6369b46939d6f491284",
     .fixes = entry026_fixes},
    {.kind = journal_kind::entry,
     .number = 27,
     .text = entry027,
     .text_sha256 =
         "8d7216d52991665e5ef8de707a2fd7defa6b0c47ec53eb7db52d61b95627f5e5",
     .fixes = entry027_fixes},
    {.kind = journal_kind::entry,
     .number = 28,
     .text = entry028,
     .text_sha256 =
         "e74a5dc5971c76abcf180b6f3ef7a324e5ba25ff0a18523f33708912e41c7ed6",
     .fixes = entry028_fixes},
    {.kind = journal_kind::entry,
     .number = 29,
     .text = entry029,
     .text_sha256 =
         "07baca28a0b1d10e7851565f2ecce3991d62604c70587270501740f82498bf7d",
     .fixes = entry029_fixes},
    {.kind = journal_kind::entry,
     .number = 30,
     .text = entry030,
     .text_sha256 =
         "ec49cfe9584689c9001802ca5ccf894d65fd030cb5005727539e5a009089482b",
     .fixes = entry030_fixes},
    {.kind = journal_kind::entry,
     .number = 31,
     .text = entry031,
     .text_sha256 =
         "bc45f4983e15de8021f6d84c30a08abc724ce43653e39a87d6d54072ea316aee",
     .fixes = entry031_fixes},
    {.kind = journal_kind::entry,
     .number = 32,
     .text = entry032,
     .text_sha256 =
         "b5fdac75c5bb8c0baf7d0809813d1165553243ddcb868ecbb3d9a5e138f1def4",
     .fixes = entry032_fixes},
    {.kind = journal_kind::entry,
     .number = 33,
     .text = entry033,
     .text_sha256 =
         "9d71d43b024e7efbe147f48646bbce36022dfbfceb2f4cff460aadfe5be0ab72",
     .fixes = entry033_fixes},
    {.kind = journal_kind::entry,
     .number = 34,
     .text = entry034,
     .text_sha256 =
         "f9ce0a737c9cc35e50b4443cd6b06c41e4e7a9b8df65e77e71d746f964b916a4",
     .fixes = entry034_fixes},
    {.kind = journal_kind::entry,
     .number = 35,
     .text = entry035,
     .text_sha256 =
         "14c7f6a1de96d2d66bd5f56770005acf12eedf141116bb11e0d35f8612982703",
     .fixes = entry035_fixes},
    {.kind = journal_kind::entry,
     .number = 36,
     .text = entry036,
     .text_sha256 =
         "ee97a269e08718bbb031b41263fd170135feca8c6543224816150cca5da2ee2c",
     .fixes = entry036_fixes},
    {.kind = journal_kind::entry,
     .number = 37,
     .text = entry037,
     .text_sha256 =
         "9f330b640dd1a15b3e1662b8a47a7fd37cc6f91c938894989c4b10495f4abe1b",
     .fixes = entry037_fixes},
    {.kind = journal_kind::entry,
     .number = 38,
     .text = entry038,
     .text_sha256 =
         "572015f3397c8949f00d2008ad6205e2b2704792a334383ffaff2d229a6239d0",
     .fixes = entry038_fixes},
    {.kind = journal_kind::entry,
     .number = 39,
     .text = entry039,
     .text_sha256 =
         "b1c49fb45cae073737840a43c7ab2907a9c202f5c0e3fc65e49a7b65b62a5af2",
     .fixes = entry039_fixes},
    {.kind = journal_kind::entry,
     .number = 40,
     .text = entry040,
     .text_sha256 =
         "33b39c855bc00321ce79217b7e750099a3f2a973e290ea7f4c9c1a6b35221d74",
     .fixes = entry040_fixes},
    {.kind = journal_kind::entry,
     .number = 41,
     .text = entry041,
     .text_sha256 =
         "79321e92eb21cadb0bfae39f64210b719bddc7238052f8ed5def874aa298961b"},
    {.kind = journal_kind::entry,
     .number = 42,
     .text = entry042,
     .text_sha256 =
         "b23039ca0de122c20b65a501fb988c8d6b99aacd567bda4f709627dd3337d033",
     .fixes = entry042_fixes},
    {.kind = journal_kind::entry,
     .number = 43,
     .text = entry043,
     .text_sha256 =
         "da74bea05736d4201037872b15b78a9e314feda45fd6811fb47763617c222d93",
     .fixes = entry043_fixes},
    {.kind = journal_kind::entry,
     .number = 44,
     .text = entry044,
     .text_sha256 =
         "f91cf7b9a74b281704cc7bca234f9f5a25244b00898e2ba43c26835098796d23",
     .fixes = entry044_fixes},
    {.kind = journal_kind::entry,
     .number = 45,
     .text = entry045,
     .text_sha256 =
         "494b38eef5823959d75e198340466ef3000e266569a58e1278882aced5ec0180",
     .fixes = entry045_fixes},
    {.kind = journal_kind::entry,
     .number = 46,
     .text = entry046,
     .text_sha256 =
         "c54b8d3b75e72f96711d392803d6a6a9f93289789e919723c8bf478529f72b7b",
     .fixes = entry046_fixes},
    {.kind = journal_kind::entry,
     .number = 47,
     .text = entry047,
     .text_sha256 =
         "f491f00e354bf2153294a1f168de07a149b8aeecc6da384343d3898288fba326",
     .fixes = entry047_fixes},
    {.kind = journal_kind::entry,
     .number = 48,
     .text = entry048,
     .text_sha256 =
         "59039273fd2039a3c46ea553eefae819188ccd3e6963f1b5ccfd13608ada5d8c",
     .fixes = entry048_fixes},
    {.kind = journal_kind::entry,
     .number = 49,
     .text = entry049,
     .text_sha256 =
         "7763518f7a73485e14ab169b598c2a845f7f1489526510e7415f1365e4b8584b",
     .fixes = entry049_fixes},
    {.kind = journal_kind::entry,
     .number = 50,
     .text = entry050,
     .text_sha256 =
         "0e6285bf45a69fbd64e7b9faea1cc708a09c6bbf951086dd926f48c112289b4b",
     .fixes = entry050_fixes},
    {.kind = journal_kind::entry,
     .number = 51,
     .text = entry051,
     .text_sha256 =
         "a6c42ef28fedf4335f0f94ad1760f59083358aa077bdf3eedda8ad850b8f11a2",
     .fixes = entry051_fixes},
    {.kind = journal_kind::entry,
     .number = 52,
     .text = entry052,
     .text_sha256 =
         "629cf5b5e165b8a8b7232eba01b1ef75594f34f1f2a238058a3ef4807139b65f",
     .fixes = entry052_fixes},
    {.kind = journal_kind::entry,
     .number = 53,
     .text = entry053,
     .text_sha256 =
         "8f1f1e3b6421c0ff3df23eb1ac84cb7dc6c79c099eff0f437b24990fc8b23569",
     .fixes = entry053_fixes},
    {.kind = journal_kind::entry,
     .number = 54,
     .text = entry054,
     .text_sha256 =
         "d1fbe39525fefe2b4fab27b0a5f6099ec2232662420902e940c0de4953985d78",
     .fixes = entry054_fixes},
    {.kind = journal_kind::entry,
     .number = 55,
     .text = entry055,
     .text_sha256 =
         "2a3b7f21cbe9d7b45bda966369caef1585e55ce98924089d847e2d6a2153c77f",
     .fixes = entry055_fixes},
    {.kind = journal_kind::entry,
     .number = 56,
     .text = entry056,
     .text_sha256 =
         "8ae9eb4c3015bf25b6b3a5fbe5470605a3671944dbcfc04ff513f3f438a9a706",
     .fixes = entry056_fixes},
    {.kind = journal_kind::entry,
     .number = 57,
     .text = entry057,
     .text_sha256 =
         "3f920f9c41fadb4359f90009194fa7bc5827c22ec44387450a8136325c1b5052",
     .fixes = entry057_fixes},
    {.kind = journal_kind::entry,
     .number = 58,
     .text = entry058,
     .text_sha256 =
         "b0313dcd6fbfb517e93a4ed915eaee601119f6b2ed472599d16c34805a98c069",
     .fixes = entry058_fixes},
    {.kind = journal_kind::entry,
     .number = 59,
     .text = entry059,
     .text_sha256 =
         "00a746112a3e46fe6789d80eaa002fc0b05a7b14e672c7a3d7f06e00ecce2884",
     .fixes = entry059_fixes},
    {.kind = journal_kind::entry,
     .number = 60,
     .text = entry060,
     .text_sha256 =
         "865015a651ba35a940a8e241b6226faf94c91f1b943c3fbc41020e7ca5905261",
     .fixes = entry060_fixes},
    {.kind = journal_kind::entry,
     .number = 61,
     .text = entry061,
     .text_sha256 =
         "93f3555d5406eb1e538f7535587b10624d9eaadfafd47cda28061a2b0900fa72",
     .fixes = entry061_fixes},
    {.kind = journal_kind::entry,
     .number = 62,
     .text = entry062,
     .text_sha256 =
         "a4f5c35e3863edb6398351eadf4cfa93b37c982059ab73f5a3c74f9a2a0b9584",
     .fixes = entry062_fixes},
    {.kind = journal_kind::entry,
     .number = 63,
     .text = entry063,
     .text_sha256 =
         "3b5aea49225ba07fb2e4bd106da4f9c54b5f6c8500ea01e7b191f50d49e91851",
     .fixes = entry063_fixes},
    {.kind = journal_kind::entry,
     .number = 64,
     .text = entry064,
     .text_sha256 =
         "a1478efa22a7ceea4d3fb5dc0ac47535aa15421ff9d036ec56ed32db3a0a4453",
     .fixes = entry064_fixes},
    {.kind = journal_kind::entry,
     .number = 65,
     .text = entry065,
     .text_sha256 =
         "99ecdc4c11b3605e1e90d8c7597a5e8736713951c370effb37f7a7c6096788cc"},
    {.kind = journal_kind::entry,
     .number = 66,
     .text = entry066,
     .text_sha256 =
         "c57cf07c572b834572ebdfcd169afef5a4bfed37158caf33bead5363e20d3bf2",
     .fixes = entry066_fixes},
    {.kind = journal_kind::entry,
     .number = 67,
     .text = entry067,
     .text_sha256 =
         "b307cc339bb3e6f94e3921812f8387f2b9b398f24f60d5178e5b1d4b02cea3b2",
     .fixes = entry067_fixes},
    {.kind = journal_kind::entry,
     .number = 68,
     .text = entry068,
     .text_sha256 =
         "43e0e31b8dfe963c886de571f2d661025d57fccbfc94587425755e8ff56c21f9",
     .fixes = entry068_fixes},
    {.kind = journal_kind::entry,
     .number = 69,
     .text = entry069,
     .text_sha256 =
         "4ac3c67e4905f44cef04bde23357aaab97d5ee639b4202f6b736b9ddd7816985",
     .fixes = entry069_fixes},
    {.kind = journal_kind::entry,
     .number = 70,
     .text = entry070,
     .text_sha256 =
         "4c7da514fec473311bac6fba4d5d194a8aefdc0db383eaa8ae0d23daa014dace",
     .fixes = entry070_fixes},
    {.kind = journal_kind::entry,
     .number = 71,
     .text = entry071,
     .text_sha256 =
         "b50cc428daabcb485ff466ff7941be6faec8935c1f59095890cc1d8320ac1bb3",
     .fixes = entry071_fixes},
    {.kind = journal_kind::entry,
     .number = 72,
     .text = entry072,
     .text_sha256 =
         "44933b6e1ea0991aeda9546bab87b59bbace6b07acaab6ada9bba9ac8d3a5380",
     .fixes = entry072_fixes},
    {.kind = journal_kind::entry,
     .number = 73,
     .text = entry073,
     .text_sha256 =
         "160c3c1adc6f420ee9aaa5d1ca0312383e7918485e7e8daf0327cc1785f08a07",
     .fixes = entry073_fixes},
    {.kind = journal_kind::entry,
     .number = 74,
     .text = entry074,
     .text_sha256 =
         "90438ffa1591a8a698cde1d6834be1952046d46d776ffc2f6a59f91b524d516c",
     .fixes = entry074_fixes},
    {.kind = journal_kind::entry,
     .number = 75,
     .text = entry075,
     .text_sha256 =
         "428ddab2b1112617a8b778ffa9659a0f5e2f64a3515c56ebbcf91831c7664883",
     .fixes = entry075_fixes},
    {.kind = journal_kind::entry,
     .number = 76,
     .text = entry076,
     .text_sha256 =
         "6311253a0cfd0daee0c88c67f85b50066193f189ebd06a3170fca1d7e8385b9e",
     .fixes = entry076_fixes},
    {.kind = journal_kind::entry,
     .number = 77,
     .text = entry077,
     .text_sha256 =
         "936c2dea06ffca9f80a954f754b1e0bf1df669ce38296573cce3c44a7af4722a",
     .fixes = entry077_fixes},
    {.kind = journal_kind::entry,
     .number = 78,
     .text = entry078,
     .text_sha256 =
         "2e808042eff14734cab0dc7c17ba106525bf709dc262b4f52c6b96a56e71df81",
     .fixes = entry078_fixes},
    {.kind = journal_kind::entry,
     .number = 79,
     .text = entry079,
     .text_sha256 =
         "2bdfebba84dc588cac2c33e21d4eef70e128cead4f7f897ca3490c6ef885018c",
     .fixes = entry079_fixes},
    {.kind = journal_kind::entry,
     .number = 80,
     .text = entry080,
     .text_sha256 =
         "ecd80abc840fb5110704a33cd3ee478607fe5536c9b33ed27f56d5addae07ea7",
     .fixes = entry080_fixes},
    {.kind = journal_kind::entry,
     .number = 81,
     .text = entry081,
     .text_sha256 =
         "6c948b42cbaf6ba42d813b172c0ff3cb0b066c1824622f5589cf5c2d03b61402",
     .fixes = entry081_fixes},
    {.kind = journal_kind::entry,
     .number = 82,
     .text = entry082,
     .text_sha256 =
         "66e3df5c433df4720737f1164ed7612467cd362e20903e76bccd568f97958729",
     .fixes = entry082_fixes},
    {.kind = journal_kind::entry,
     .number = 83,
     .text = entry083,
     .text_sha256 =
         "d1e7fc6753d5c2e7319c9ed256e965e5be03039e6c3ff86637cb3676b7952a17",
     .fixes = entry083_fixes},
    {.kind = journal_kind::entry,
     .number = 84,
     .text = entry084,
     .text_sha256 =
         "920aea13eb0c04d6cf178ca5daef18a5b449060fdce42ba37389e9bb5d7308dd",
     .fixes = entry084_fixes},
    {.kind = journal_kind::entry,
     .number = 85,
     .text = entry085,
     .text_sha256 =
         "8b91577c4f3881dc438618aacee815b5e544e25c898fa5088e65c9907b384a5d",
     .fixes = entry085_fixes},
    {.kind = journal_kind::entry,
     .number = 86,
     .text = entry086,
     .text_sha256 =
         "8883885c35a287431021278de4e4e06d1a6d372b20403f0f0252ac5904846af7",
     .fixes = entry086_fixes},
    {.kind = journal_kind::entry,
     .number = 87,
     .text = entry087,
     .text_sha256 =
         "4c4b1945b91d323c689848a87e488db7d432900a2a1286d98454022f85777493",
     .fixes = entry087_fixes},
    {.kind = journal_kind::entry,
     .number = 88,
     .text = entry088,
     .text_sha256 =
         "d4471d26310d2c92e64fb85ba27f36bf4fc40388f5840928becd4e135f27f572",
     .fixes = entry088_fixes},
    {.kind = journal_kind::tale,
     .number = 1,
     .text = tale01,
     .text_sha256 =
         "4cff52a0701256fccaf24f2065b8f6104663ca4263013bc9f1046cdffc04f1cd",
     .fixes = tale01_fixes},
    {.kind = journal_kind::tale,
     .number = 2,
     .text = tale02,
     .text_sha256 =
         "172f2afc799b783ff007f54b2efce47f1bfd28d8e01a345da3bf3228b171076a",
     .fixes = tale02_fixes},
    {.kind = journal_kind::tale,
     .number = 3,
     .text = tale03,
     .text_sha256 =
         "1fd776a4496f20f34c07d52eb0f2ac58659d5a72a9185b482808d5f1c36e64c5",
     .fixes = tale03_fixes},
    {.kind = journal_kind::tale,
     .number = 4,
     .text = tale04,
     .text_sha256 =
         "85e16a06bdb6adfd20344889f3f9331bc983b28c75d95e2a671e43f785d1251e",
     .fixes = tale04_fixes},
    {.kind = journal_kind::tale,
     .number = 5,
     .text = tale05,
     .text_sha256 =
         "ce5cdd0762d3144c34442e0caee85e13506f62087c68a32422d91f898c13b226",
     .fixes = tale05_fixes},
    {.kind = journal_kind::tale,
     .number = 6,
     .text = tale06,
     .text_sha256 =
         "ba2b4e740a8221b237fac8930e16cd853d7f43e1476fa81246c94956cfc22d33",
     .fixes = tale06_fixes},
    {.kind = journal_kind::tale,
     .number = 7,
     .text = tale07,
     .text_sha256 =
         "5dab35dd73630034fd84537511c0eb7ca16f1824bc5a036a1939f35b30cb6b24",
     .fixes = tale07_fixes},
    {.kind = journal_kind::tale,
     .number = 8,
     .text = tale08,
     .text_sha256 =
         "e5223002f436810a786f143e2f56826684d12ccb3e7b71f6eadfc40ef76aba28",
     .fixes = tale08_fixes},
    {.kind = journal_kind::tale,
     .number = 9,
     .text = tale09,
     .text_sha256 =
         "81f434797da1c932b4b928784eba86380f302ed1c85af8fd954ea2ddf97f103f",
     .fixes = tale09_fixes},
    {.kind = journal_kind::tale,
     .number = 10,
     .text = tale10,
     .text_sha256 =
         "33d66715c72cba5c0e5938fc3db60789f557d4c06f9839999726f84461fe0669",
     .fixes = tale10_fixes},
    {.kind = journal_kind::tale,
     .number = 11,
     .text = tale11,
     .text_sha256 =
         "b76a806be89542f0ff91a9995142965bcf53da7867d6bb37248dbe0bd8c0dd6e",
     .fixes = tale11_fixes},
    {.kind = journal_kind::tale,
     .number = 12,
     .text = tale12,
     .text_sha256 =
         "db09466a93be62b1a47edcc21edcfe94d7289fd387fdeb1b78afd4e8b5f1d107",
     .fixes = tale12_fixes},
    {.kind = journal_kind::tale,
     .number = 13,
     .text = tale13,
     .text_sha256 =
         "991b3dde605fbcf28a5625dd3bb835863a239ba0f4eeb98ae8c94b7de6f64a08",
     .fixes = tale13_fixes},
    {.kind = journal_kind::tale,
     .number = 14,
     .text = tale14,
     .text_sha256 =
         "5a6ec2ca472492f83777bd3937136963f4194e04916d91f396cabf200a7f6d17",
     .fixes = tale14_fixes},
    {.kind = journal_kind::tale,
     .number = 15,
     .text = tale15,
     .text_sha256 =
         "2a239b97620feb2af1ccf320dbe79287e9c189ccaa4dc23d53e44c3bb2540c89",
     .fixes = tale15_fixes},
    {.kind = journal_kind::tale,
     .number = 16,
     .text = tale16,
     .text_sha256 =
         "7b076ca67390f59267f9d3d43a95160d6dac8338bcb02a088a9ec42fb3d2bb06",
     .fixes = tale16_fixes},
    {.kind = journal_kind::tale,
     .number = 17,
     .text = tale17,
     .text_sha256 =
         "b5bd365b42ccd147b50f1918e67d05c73260ef884f8de33d6fc92613bb9898b2",
     .fixes = tale17_fixes},
    {.kind = journal_kind::tale,
     .number = 18,
     .text = tale18,
     .text_sha256 =
         "60a8b609d23c3865124e4f93e6d4e3ef940c414750642b11fc96757562a41cd6",
     .fixes = tale18_fixes},
    {.kind = journal_kind::tale,
     .number = 19,
     .text = tale19,
     .text_sha256 =
         "0b0791a1f9550c1a7caa538b9546b8afd6da5a736a05d5c6f787690243418654",
     .fixes = tale19_fixes},
    {.kind = journal_kind::tale,
     .number = 20,
     .text = tale20,
     .text_sha256 =
         "8a8dba2f3a68f2f8fbd7fa3f53dbdfc941bbd7b951a6e464a3c2ebb60ad7c621",
     .fixes = tale20_fixes},
    {.kind = journal_kind::tale,
     .number = 21,
     .text = tale21,
     .text_sha256 =
         "e3130fcaf98a43b33f449ddcaa2f8cfa16b5da0c1554344e1d31d7b68d430a0d",
     .fixes = tale21_fixes},
    {.kind = journal_kind::tale,
     .number = 22,
     .text = tale22,
     .text_sha256 =
         "6e3124fb648fa06772d1d2291f76e6586a595dec4f99b7dba5162cac4f60e8f1",
     .fixes = tale22_fixes},
    {.kind = journal_kind::tale,
     .number = 23,
     .text = tale23,
     .text_sha256 =
         "d369b1d2377da7925ba3cc40e5799a694d462a3e7f194428c11e8072b58c98ae",
     .fixes = tale23_fixes},
    {.kind = journal_kind::tale,
     .number = 24,
     .text = tale24,
     .text_sha256 =
         "89f92508fbef68856afff5f02bc99d8b1d9b8795ff5a90e074803267e2c6d82f",
     .fixes = tale24_fixes},
    {.kind = journal_kind::tale,
     .number = 25,
     .text = tale25,
     .text_sha256 =
         "0ad3fb78361a8caaa76cb1b33d006acaaa4282f87c81a85e4ce9c5fd56040f2c",
     .fixes = tale25_fixes},
    {.kind = journal_kind::tale,
     .number = 26,
     .text = tale26,
     .text_sha256 =
         "9e1317cd64a6e8b0a7d2f9f748da18b12b483536982aacfaafd62890a2c1e3e4",
     .fixes = tale26_fixes},
    {.kind = journal_kind::tale,
     .number = 27,
     .text = tale27,
     .text_sha256 =
         "bd613695794769690b3159501afb4e6fc055745ebcabc319ec89d142cdbb92b0",
     .fixes = tale27_fixes},
    {.kind = journal_kind::tale,
     .number = 28,
     .text = tale28,
     .text_sha256 =
         "07c52eb682ebb59ae449dfd2cc2ba3a70f22a8ce668581792d80bab41603d687",
     .fixes = tale28_fixes},
    {.kind = journal_kind::tale,
     .number = 29,
     .text = tale29,
     .text_sha256 =
         "8b452d0007d5c91d196a275d9053c7a7a4d173ebdc89762be5729d323b229a9b",
     .fixes = tale29_fixes},
    {.kind = journal_kind::tale,
     .number = 30,
     .text = tale30,
     .text_sha256 =
         "22aa47eabac8a551adc3e6a5e6d346c27ddafeffb92a10ab8673d9a7ddd45112",
     .fixes = tale30_fixes},
    {.kind = journal_kind::tale,
     .number = 31,
     .text = tale31,
     .text_sha256 =
         "2001a6a58500533bbb248773f537665c204a45810fdc295333980656204d4610",
     .fixes = tale31_fixes},
    {.kind = journal_kind::tale,
     .number = 32,
     .text = tale32,
     .text_sha256 =
         "bed085a156ebd9af25a3fb85755fbb6d6f7ff882bab9f864209ba9643c4ca728",
     .fixes = tale32_fixes},
    {.kind = journal_kind::tale,
     .number = 33,
     .text = tale33,
     .text_sha256 =
         "3b185c21b9284d9954467aad0bde608df64f568941961d0d494c1f59dded6478",
     .fixes = tale33_fixes},
    {.kind = journal_kind::tale,
     .number = 34,
     .text = tale34,
     .text_sha256 =
         "dc039ae6b2d67c0b349f9ce7443df813f363d313bf5e5f0d99e2bd7fec545f7a",
     .fixes = tale34_fixes},
    {.kind = journal_kind::tale,
     .number = 35,
     .text = tale35,
     .text_sha256 =
         "5915fb1d002aeb1d3b71ae3eae4e089a53a7e6bf7f030d211259e080ec7e8296",
     .fixes = tale35_fixes},
    {.kind = journal_kind::tale,
     .number = 36,
     .text = tale36,
     .text_sha256 =
         "d9412bb8dcee528a701409c9012e2460068d229e3d13884f1d7a325d17fede0c",
     .fixes = tale36_fixes},
    {.kind = journal_kind::tale,
     .number = 37,
     .text = tale37,
     .text_sha256 =
         "497e795577b02573d355d60801335a7aaada44eac2d83d8fb24c40168567ac31",
     .fixes = tale37_fixes},
    {.kind = journal_kind::tale,
     .number = 38,
     .text = tale38,
     .text_sha256 =
         "c64f096952f8753aba13e723bf693bb2baa5049506a32b8adae390ad6ad40415",
     .fixes = tale38_fixes},
    {.kind = journal_kind::tale,
     .number = 39,
     .text = tale39,
     .text_sha256 =
         "807f79a7992c6b2cb51dc622cc0cc84d504a5f48937920f1f15c12e0f8b65252",
     .fixes = tale39_fixes},
    {.kind = journal_kind::tale,
     .number = 40,
     .text = tale40,
     .text_sha256 =
         "8e6e305ce12d6f6a51b812608f3fb4671afe51f01e4cd32d674f1644cfd6372e",
     .fixes = tale40_fixes},
    {.kind = journal_kind::tale,
     .number = 41,
     .text = tale41,
     .text_sha256 =
         "a7e018aba0f6c7738d780b65f9d78e9f616911eafde2a47c43bcc44c9963a4d5",
     .fixes = tale41_fixes},
    {.kind = journal_kind::tale,
     .number = 42,
     .text = tale42,
     .text_sha256 =
         "57160a20da1c7c9a11fa951282355cdfd4de04608ec15282504a92878a73fe61",
     .fixes = tale42_fixes},
    {.kind = journal_kind::tale,
     .number = 43,
     .text = tale43,
     .text_sha256 =
         "98614bd0b79e3a204a3ebd484229eb3335a4ac116ddb5bb9a8f4fe85743aa0db",
     .fixes = tale43_fixes},
    {.kind = journal_kind::tale,
     .number = 44,
     .text = tale44,
     .text_sha256 =
         "a6ce762327901508a2dea4140f3478ea7abfb0328b6f5812f57351e5fcc11a7b",
     .fixes = tale44_fixes},
    {.kind = journal_kind::tale,
     .number = 45,
     .text = tale45,
     .text_sha256 =
         "bbdb5b0926086d8f56a51f929295e4261589215994ae4d5d1ff6a4b8339f3399",
     .fixes = tale45_fixes},
    {.kind = journal_kind::tale,
     .number = 46,
     .text = tale46,
     .text_sha256 =
         "e6f8bf9daf0fcf71eb6aa68fa1475b0d05d0a837a99ee1581265a82c45210122",
     .fixes = tale46_fixes},
    {.kind = journal_kind::tale,
     .number = 47,
     .text = tale47,
     .text_sha256 =
         "cd51c668bce0dbeb37d427b850322afb2c653a1ef827e53092a4540e49aa129e",
     .fixes = tale47_fixes},
    {.kind = journal_kind::tale,
     .number = 48,
     .text = tale48,
     .text_sha256 =
         "7a8b59b2c505bf3ad03ae8c7b2213aca9a0e88d8476e2f4b0d98ea339a8a70f3",
     .fixes = tale48_fixes},
    {.kind = journal_kind::tale,
     .number = 49,
     .text = tale49,
     .text_sha256 =
         "73ced9079af17eb134db4e63e8d765e80ca6c088a9d2c0fc02e4a8e69784fa21",
     .fixes = tale49_fixes},
    {.kind = journal_kind::tale,
     .number = 50,
     .text = tale50,
     .text_sha256 =
         "bce590b32e0a8dd9016214f4046ae580fcecadae77b06f4b9bc244ed83f665b0",
     .fixes = tale50_fixes},
    {.kind = journal_kind::tale,
     .number = 51,
     .text = tale51,
     .text_sha256 =
         "8e7a91801657f7b3885f3d0c28ca1200787edd2583b37687e0fc546f49a13531",
     .fixes = tale51_fixes},
    {.kind = journal_kind::tale,
     .number = 52,
     .text = tale52,
     .text_sha256 =
         "bb75417dd387414d15b21dd536a3a17f8a2e5d985dc0ca4f0d753a7880f5a4e7",
     .fixes = tale52_fixes},
    {.kind = journal_kind::tale,
     .number = 53,
     .text = tale53,
     .text_sha256 =
         "458cfcb2133951b9d068b23915c642a14e30023d0c04fe060a334f9ec2a45f5e",
     .fixes = tale53_fixes},
    {.kind = journal_kind::tale,
     .number = 54,
     .text = tale54,
     .text_sha256 =
         "9d6b498e3729f67e0c169b1c2afa82f9646e45c843f4f46391a0a054417f7c95",
     .fixes = tale54_fixes},
    {.kind = journal_kind::tale,
     .number = 55,
     .text = tale55,
     .text_sha256 =
         "f92131d92a2d1f491341d0693bdc19560d3e2b54de54b02bc23afad883d65f96",
     .fixes = tale55_fixes},
    {.kind = journal_kind::tale,
     .number = 56,
     .text = tale56,
     .text_sha256 =
         "5d5bf5a23d6964d396475f2ccb7fc88076d92ece3b0ebb8bea35d7d7b4895161",
     .fixes = tale56_fixes},
    {.kind = journal_kind::tale,
     .number = 57,
     .text = tale57,
     .text_sha256 =
         "5853b2ef102cc87d2d0409a0f51dad000e4a75375405e93e4e5e2d5913d20f63",
     .fixes = tale57_fixes},
}};

/// The drawings, in the order of the items they are on.
constexpr std::array<krynn_drawing, 12> drawings{{
    {.entry = 13,
     .page = 16,
     .region = {.left = 904, .top = 470, .width = 639, .height = 489}},
    {.entry = 18,
     .page = 17,
     .region = {.left = 443, .top = 949, .width = 220, .height = 248}},
    {.entry = 23,
     .page = 17,
     .region = {.left = 882, .top = 882, .width = 625, .height = 293}},
    {.entry = 45,
     .page = 19,
     .region = {.left = 876, .top = 764, .width = 536, .height = 313}},
    {.entry = 62,
     .page = 21,
     .region = {.left = 466, .top = 668, .width = 223, .height = 250}},
    {.entry = 63,
     .page = 21,
     .region = {.left = 878, .top = 178, .width = 342, .height = 430}},
    {.entry = 72,
     .page = 22,
     .region = {.left = 886, .top = 176, .width = 567, .height = 212}},
    {.entry = 72,
     .page = 22,
     .region = {.left = 884, .top = 433, .width = 520, .height = 156}},
    {.entry = 72,
     .page = 22,
     .region = {.left = 886, .top = 605, .width = 531, .height = 135}},
    {.entry = 72,
     .page = 22,
     .region = {.left = 1472, .top = 200, .width = 112, .height = 262}},
    {.entry = 81,
     .page = 23,
     .region = {.left = 885, .top = 173, .width = 342, .height = 491}},
    {.entry = 86,
     .page = 24,
     .region = {.left = 89, .top = 159, .width = 312, .height = 461}},
}};

constexpr std::array<krynn_stream, 7> steam_scans{{
    {.page = 16, .offset = 4032141, .length = 204578},
    {.page = 17, .offset = 4241584, .length = 249152},
    {.page = 19, .offset = 4770275, .length = 232379},
    {.page = 21, .offset = 5259612, .length = 211096},
    {.page = 22, .offset = 5475311, .length = 235616},
    {.page = 23, .offset = 5715968, .length = 243875},
    {.page = 24, .offset = 5963242, .length = 207097},
}};
constexpr auto steam_art = on_scans(drawings, steam_scans, true);
constexpr std::array<krynn_stream, 7> gog_scans{{
    {.page = 16, .offset = 3682187, .length = 204578},
    {.page = 17, .offset = 3891320, .length = 249152},
    {.page = 19, .offset = 4419391, .length = 232379},
    {.page = 21, .offset = 4908111, .length = 211096},
    {.page = 22, .offset = 5123496, .length = 235616},
    {.page = 23, .offset = 5363836, .length = 243875},
    {.page = 24, .offset = 5610795, .length = 207097},
}};
constexpr auto gog_art = on_scans(drawings, gog_scans, true);

}  // namespace

constexpr std::array<journal_entry_fact, 145> champions_steam_entries =
    with_drawings(items, drawings, steam_art);
constexpr std::array<journal_text_page, 12> champions_steam_pages{{
    {.page = 15,
     .offset = 3805374,
     .length = 3646,
     .decoded = 10790,
     .fonts = krynn_font},
    {.page = 16,
     .offset = 4028517,
     .length = 3438,
     .decoded = 10357,
     .fonts = krynn_font},
    {.page = 17,
     .offset = 4237324,
     .length = 4074,
     .decoded = 12274,
     .fonts = krynn_font},
    {.page = 18,
     .offset = 4491342,
     .length = 4921,
     .decoded = 15044,
     .fonts = krynn_font},
    {.page = 19,
     .offset = 4765819,
     .length = 4270,
     .decoded = 13227,
     .fonts = krynn_font},
    {.page = 20,
     .offset = 5003257,
     .length = 5123,
     .decoded = 14694,
     .fonts = krynn_font},
    {.page = 21,
     .offset = 5255645,
     .length = 3781,
     .decoded = 10907,
     .fonts = krynn_font},
    {.page = 22,
     .offset = 5471316,
     .length = 3808,
     .decoded = 11113,
     .fonts = krynn_font},
    {.page = 23,
     .offset = 5711538,
     .length = 4243,
     .decoded = 13047,
     .fonts = krynn_font},
    {.page = 24,
     .offset = 5960452,
     .length = 2603,
     .decoded = 7781,
     .fonts = krynn_font},
    {.page = 25,
     .offset = 6170949,
     .length = 3174,
     .decoded = 10668,
     .fonts = krynn_font},
    {.page = 26,
     .offset = 6427946,
     .length = 3900,
     .decoded = 13346,
     .fonts = krynn_font},
}};
constexpr std::array<journal_entry_fact, 145> champions_gog_entries =
    with_drawings(items, drawings, gog_art);
constexpr std::array<journal_text_page, 12> champions_gog_pages{{
    {.page = 15,
     .offset = 3455678,
     .length = 3646,
     .decoded = 10790,
     .fonts = krynn_font},
    {.page = 16,
     .offset = 3678512,
     .length = 3438,
     .decoded = 10357,
     .fonts = krynn_font},
    {.page = 17,
     .offset = 3887009,
     .length = 4074,
     .decoded = 12274,
     .fonts = krynn_font},
    {.page = 18,
     .offset = 4140716,
     .length = 4921,
     .decoded = 15044,
     .fonts = krynn_font},
    {.page = 19,
     .offset = 4414884,
     .length = 4270,
     .decoded = 13227,
     .fonts = krynn_font},
    {.page = 20,
     .offset = 4652014,
     .length = 5123,
     .decoded = 14694,
     .fonts = krynn_font},
    {.page = 21,
     .offset = 4904093,
     .length = 3781,
     .decoded = 10907,
     .fonts = krynn_font},
    {.page = 22,
     .offset = 5119451,
     .length = 3808,
     .decoded = 11113,
     .fonts = krynn_font},
    {.page = 23,
     .offset = 5359356,
     .length = 4243,
     .decoded = 13047,
     .fonts = krynn_font},
    {.page = 24,
     .offset = 5607955,
     .length = 2603,
     .decoded = 7781,
     .fonts = krynn_font},
    {.page = 25,
     .offset = 5818136,
     .length = 3174,
     .decoded = 10668,
     .fonts = krynn_font},
    {.page = 26,
     .offset = 6074818,
     .length = 3900,
     .decoded = 13346,
     .fonts = krynn_font},
}};

}  // namespace amberfolio::host::journal_rows
