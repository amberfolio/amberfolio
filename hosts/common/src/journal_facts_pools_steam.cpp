// SPDX-License-Identifier: AGPL-3.0-only
//
// One edition of the journal fact table, Pools of Darkness' Steam journal.
// journal_facts.h has the reasoning, and docs/journal.md section 3a the
// method and what this edition's measurement had to know.

#include "journal_facts_pools_steam.h"

#include <array>

#include "amberfolio/host/journal_facts.h"

namespace amberfolio::host::journal_rows {
namespace {

/// The Adventurer's Journal of **Pools of Darkness** as the Steam release
/// ships it: thirty-three pages, typeset as text with its pictures placed
/// as images. The booklet is the game's rules as well; its one numbered
/// section, the journal entries, is on eleven of the pages, 15 to 25, two
/// printed pages to a sheet and two columns to a printed page.
///
/// **Measured, never transcribed**: offsets, lengths, decoded sizes, boxes
/// in points, and a SHA-256 per item of the text this build reads out of
/// those boxes. No word of the document is here.
///
/// **Entry 13 is not in the document.** The headings run from 1 to 100
/// without it, ninety-nine entries.
///
/// One face under a simple font and a composite one, as in Secret of the
/// Silver Blades' Steam edition; no ornament before a heading. Paragraphs
/// are set apart, not indented: baselines are 12.1 points apart inside one
/// and 14.0 or more where one opens. The column margins are 28.35, 211.18,
/// 416.69 and 599.53 points, and entry 38 is set around entry 36's map at
/// three of its own, 234.07, 280.84 and then the column's.
///
/// **Which boundaries are paragraph breaks** is read off the line before:
/// a line of the body that carries its paragraph on ends in a space or a
/// hyphen, and the last line of a paragraph ends in neither.

constexpr std::array<journal_text_font, 3> fonts{{
    {.resource = "C2_0",
     .offset = 5386015,
     .length = 594,
     .decoded = 1523,
     .two_byte = true},
    {.resource = "TT0", .offset = 7981, .length = 545, .decoded = 1189},
    {.resource = "TT1", .offset = 5384789, .length = 568, .decoded = 1273},
}};
constexpr std::array<journal_text_fragment, 1> entry001{{
    {.page = 15, .box = {.left = 28, .bottom = 437, .right = 205, .top = 537}},
}};
constexpr std::array<journal_text_fragment, 2> entry002{{
    {.page = 15, .box = {.left = 28, .bottom = 116, .right = 205, .top = 437}},
    {.page = 15,
     .box = {.left = 211, .bottom = 465, .right = 400, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry003{{
    {.page = 15, .box = {.left = 211, .bottom = 257, .right = 400, .top = 465}},
}};
constexpr std::array<journal_text_fragment, 1> entry004{{
    {.page = 15, .box = {.left = 211, .bottom = 62, .right = 400, .top = 257}},
}};
constexpr std::array<journal_text_fragment, 1> entry005{{
    {.page = 15, .box = {.left = 416, .bottom = 510, .right = 595, .top = 567}},
}};
constexpr std::array<journal_fragment, 1> entry005_art{{
    {.page = 15,
     .offset = 3596446,
     .length = 173833,
     .image = {.width = 700,
               .height = 493,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 5, .top = 5, .width = 690, .height = 483}},
}};
constexpr std::array<journal_text_fragment, 1> entry006{{
    {.page = 15, .box = {.left = 416, .bottom = 196, .right = 595, .top = 408}},
}};
constexpr std::array<journal_text_fragment, 2> entry007{{
    {.page = 15, .box = {.left = 416, .bottom = 20, .right = 595, .top = 196}},
    {.page = 15,
     .box = {.left = 599, .bottom = 315, .right = 790, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry008{{
    {.page = 15, .box = {.left = 599, .bottom = 42, .right = 790, .top = 315}},
}};
constexpr std::array<journal_text_fragment, 1> entry009{{
    {.page = 16, .box = {.left = 28, .bottom = 420, .right = 205, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry010{{
    {.page = 16, .box = {.left = 28, .bottom = 272, .right = 205, .top = 420}},
}};
constexpr std::array<journal_text_fragment, 1> entry011{{
    {.page = 16, .box = {.left = 28, .bottom = 35, .right = 205, .top = 272}},
}};
constexpr std::array<journal_text_fragment, 1> entry012{{
    {.page = 16, .box = {.left = 211, .bottom = 361, .right = 400, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 2> entry014{{
    {.page = 16, .box = {.left = 211, .bottom = 39, .right = 400, .top = 361}},
    {.page = 16,
     .box = {.left = 416, .bottom = 465, .right = 595, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> entry015{{
    {.page = 16, .box = {.left = 416, .bottom = 59, .right = 595, .top = 465}},
    {.page = 16,
     .box = {.left = 599, .bottom = 477, .right = 790, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry016{{
    {.page = 16, .box = {.left = 599, .bottom = 287, .right = 790, .top = 477}},
}};
constexpr std::array<journal_text_fragment, 1> entry017{{
    {.page = 16, .box = {.left = 599, .bottom = 74, .right = 790, .top = 287}},
}};
constexpr std::array<journal_text_fragment, 1> entry018{{
    {.page = 17, .box = {.left = 28, .bottom = 408, .right = 205, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry019{{
    {.page = 17, .box = {.left = 28, .bottom = 172, .right = 205, .top = 408}},
}};
constexpr std::array<journal_text_fragment, 1> entry020{{
    {.page = 17, .box = {.left = 211, .bottom = 288, .right = 400, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry021{{
    {.page = 17, .box = {.left = 211, .bottom = 212, .right = 400, .top = 288}},
}};
constexpr std::array<journal_text_fragment, 1> entry022{{
    {.page = 17, .box = {.left = 211, .bottom = 24, .right = 400, .top = 212}},
}};
constexpr std::array<journal_text_fragment, 1> entry023{{
    {.page = 17, .box = {.left = 416, .bottom = 509, .right = 595, .top = 567}},
}};
constexpr std::array<journal_fragment, 1> entry023_art{{
    {.page = 17,
     .offset = 3788550,
     .length = 310912,
     .image = {.width = 737,
               .height = 426,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 5, .top = 0, .width = 732, .height = 422}},
}};
constexpr std::array<journal_text_fragment, 1> entry024{{
    {.page = 17, .box = {.left = 416, .bottom = 241, .right = 595, .top = 407}},
}};
constexpr std::array<journal_text_fragment, 2> entry025{{
    {.page = 17, .box = {.left = 416, .bottom = 58, .right = 595, .top = 241}},
    {.page = 17,
     .box = {.left = 599, .bottom = 502, .right = 790, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry026{{
    {.page = 17, .box = {.left = 599, .bottom = 374, .right = 790, .top = 502}},
}};
constexpr std::array<journal_text_fragment, 1> entry027{{
    {.page = 17, .box = {.left = 599, .bottom = 132, .right = 790, .top = 374}},
}};
constexpr std::array<journal_text_fragment, 1> entry028{{
    {.page = 18, .box = {.left = 28, .bottom = 300, .right = 205, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry029{{
    {.page = 18, .box = {.left = 28, .bottom = 22, .right = 205, .top = 300}},
}};
constexpr std::array<journal_text_fragment, 1> entry030{{
    {.page = 18, .box = {.left = 211, .bottom = 469, .right = 400, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry031{{
    {.page = 18, .box = {.left = 211, .bottom = 176, .right = 400, .top = 469}},
}};
constexpr std::array<journal_text_fragment, 2> entry032{{
    {.page = 18, .box = {.left = 211, .bottom = 29, .right = 400, .top = 176}},
    {.page = 18, .box = {.left = 416, .bottom = 502, .right = 595, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> entry033{{
    {.page = 18, .box = {.left = 416, .bottom = 245, .right = 595, .top = 502}},
}};
constexpr std::array<journal_text_fragment, 1> entry034{{
    {.page = 18, .box = {.left = 416, .bottom = 20, .right = 595, .top = 245}},
}};
constexpr std::array<journal_text_fragment, 1> entry035{{
    {.page = 18, .box = {.left = 599, .bottom = 73, .right = 790, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry036{{
    {.page = 19, .box = {.left = 28, .bottom = 290, .right = 205, .top = 567}},
}};
constexpr std::array<journal_fragment, 1> entry036_art{{
    {.page = 19,
     .offset = 4118533,
     .length = 477697,
     .image = {.width = 1050,
               .height = 849,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 1050, .height = 849}},
}};
constexpr std::array<journal_text_fragment, 1> entry037{{
    {.page = 19, .box = {.left = 211, .bottom = 228, .right = 400, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 3> entry038{{
    {.page = 19, .box = {.left = 234, .bottom = 168, .right = 400, .top = 228}},
    {.page = 19, .box = {.left = 280, .bottom = 95, .right = 400, .top = 168}},
    {.page = 19, .box = {.left = 211, .bottom = 21, .right = 400, .top = 95}},
}};
constexpr std::array<journal_text_fragment, 1> entry039{{
    {.page = 19, .box = {.left = 416, .bottom = 327, .right = 595, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry040{{
    {.page = 19, .box = {.left = 416, .bottom = 36, .right = 595, .top = 327}},
}};
constexpr std::array<journal_text_fragment, 1> entry041{{
    {.page = 19, .box = {.left = 599, .bottom = 354, .right = 790, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry042{{
    {.page = 19, .box = {.left = 599, .bottom = 142, .right = 790, .top = 354}},
}};
constexpr std::array<journal_text_fragment, 1> entry043{{
    {.page = 20, .box = {.left = 28, .bottom = 384, .right = 205, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry044{{
    {.page = 20, .box = {.left = 28, .bottom = 69, .right = 205, .top = 384}},
}};
constexpr std::array<journal_text_fragment, 1> entry045{{
    {.page = 20, .box = {.left = 211, .bottom = 510, .right = 400, .top = 567}},
}};
constexpr std::array<journal_fragment, 1> entry045_art{{
    {.page = 20,
     .offset = 4606314,
     .length = 177388,
     .image = {.width = 699,
               .height = 768,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 699, .height = 768}},
}};
constexpr std::array<journal_text_fragment, 1> entry046{{
    {.page = 20, .box = {.left = 211, .bottom = 19, .right = 400, .top = 333}},
}};
constexpr std::array<journal_text_fragment, 1> entry047{{
    {.page = 20, .box = {.left = 416, .bottom = 378, .right = 595, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry048{{
    {.page = 20, .box = {.left = 416, .bottom = 218, .right = 595, .top = 378}},
}};
constexpr std::array<journal_text_fragment, 1> entry049{{
    {.page = 20, .box = {.left = 416, .bottom = 117, .right = 595, .top = 218}},
}};
constexpr std::array<journal_text_fragment, 2> entry050{{
    {.page = 20, .box = {.left = 416, .bottom = 19, .right = 595, .top = 117}},
    {.page = 20, .box = {.left = 599, .bottom = 526, .right = 790, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> entry051{{
    {.page = 20, .box = {.left = 599, .bottom = 54, .right = 790, .top = 526}},
}};
constexpr std::array<journal_text_fragment, 1> entry052{{
    {.page = 21, .box = {.left = 28, .bottom = 403, .right = 205, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry053{{
    {.page = 21, .box = {.left = 28, .bottom = 290, .right = 205, .top = 403}},
}};
constexpr std::array<journal_text_fragment, 1> entry054{{
    {.page = 21, .box = {.left = 28, .bottom = 79, .right = 205, .top = 290}},
}};
constexpr std::array<journal_text_fragment, 1> entry055{{
    {.page = 21, .box = {.left = 211, .bottom = 366, .right = 400, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry056{{
    {.page = 21, .box = {.left = 211, .bottom = 218, .right = 400, .top = 366}},
}};
constexpr std::array<journal_text_fragment, 2> entry057{{
    {.page = 21, .box = {.left = 211, .bottom = 24, .right = 400, .top = 218}},
    {.page = 21, .box = {.left = 416, .bottom = 502, .right = 595, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> entry058{{
    {.page = 21, .box = {.left = 416, .bottom = 347, .right = 595, .top = 502}},
}};
constexpr std::array<journal_text_fragment, 1> entry059{{
    {.page = 21, .box = {.left = 416, .bottom = 120, .right = 595, .top = 347}},
}};
constexpr std::array<journal_text_fragment, 2> entry060{{
    {.page = 21, .box = {.left = 416, .bottom = 22, .right = 595, .top = 120}},
    {.page = 21, .box = {.left = 599, .bottom = 526, .right = 790, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> entry061{{
    {.page = 21, .box = {.left = 599, .bottom = 396, .right = 790, .top = 526}},
}};
constexpr std::array<journal_text_fragment, 1> entry062{{
    {.page = 21, .box = {.left = 599, .bottom = 181, .right = 790, .top = 396}},
}};
constexpr std::array<journal_text_fragment, 1> entry063{{
    {.page = 21, .box = {.left = 599, .bottom = 17, .right = 790, .top = 181}},
}};
constexpr std::array<journal_text_fragment, 1> entry064{{
    {.page = 22, .box = {.left = 28, .bottom = 284, .right = 205, .top = 567}},
}};
constexpr std::array<journal_fragment, 1> entry064_art{{
    {.page = 22,
     .offset = 4802100,
     .length = 320387,
     .image = {.width = 606,
               .height = 591,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 606, .height = 586}},
}};
constexpr std::array<journal_text_fragment, 1> entry065{{
    {.page = 22, .box = {.left = 28, .bottom = 30, .right = 205, .top = 284}},
}};
constexpr std::array<journal_text_fragment, 1> entry066{{
    {.page = 22, .box = {.left = 211, .bottom = 378, .right = 400, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry067{{
    {.page = 22, .box = {.left = 211, .bottom = 206, .right = 400, .top = 378}},
}};
constexpr std::array<journal_text_fragment, 2> entry068{{
    {.page = 22, .box = {.left = 211, .bottom = 18, .right = 400, .top = 206}},
    {.page = 22,
     .box = {.left = 416, .bottom = 461, .right = 595, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry069{{
    {.page = 22, .box = {.left = 416, .bottom = 374, .right = 595, .top = 461}},
}};
constexpr std::array<journal_text_fragment, 1> entry070{{
    {.page = 22, .box = {.left = 416, .bottom = 221, .right = 595, .top = 374}},
}};
constexpr std::array<journal_text_fragment, 1> entry071{{
    {.page = 22, .box = {.left = 416, .bottom = 14, .right = 595, .top = 221}},
}};
constexpr std::array<journal_text_fragment, 1> entry072{{
    {.page = 22, .box = {.left = 599, .bottom = 170, .right = 790, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry073{{
    {.page = 23, .box = {.left = 28, .bottom = 312, .right = 205, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 2> entry074{{
    {.page = 23, .box = {.left = 28, .bottom = 64, .right = 205, .top = 312}},
    {.page = 23,
     .box = {.left = 211, .bottom = 243, .right = 400, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry075{{
    {.page = 23, .box = {.left = 211, .bottom = 48, .right = 400, .top = 243}},
}};
constexpr std::array<journal_text_fragment, 1> entry076{{
    {.page = 23, .box = {.left = 416, .bottom = 331, .right = 595, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry077{{
    {.page = 23, .box = {.left = 416, .bottom = 182, .right = 595, .top = 331}},
}};
constexpr std::array<journal_text_fragment, 2> entry078{{
    {.page = 23, .box = {.left = 416, .bottom = 18, .right = 595, .top = 182}},
    {.page = 23, .box = {.left = 599, .bottom = 477, .right = 790, .top = 568}},
}};
constexpr std::array<journal_text_fragment, 1> entry079{{
    {.page = 23, .box = {.left = 599, .bottom = 233, .right = 790, .top = 477}},
}};
constexpr std::array<journal_text_fragment, 1> entry080{{
    {.page = 23, .box = {.left = 599, .bottom = 27, .right = 790, .top = 233}},
}};
constexpr std::array<journal_text_fragment, 1> entry081{{
    {.page = 24, .box = {.left = 28, .bottom = 445, .right = 205, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry082{{
    {.page = 24, .box = {.left = 28, .bottom = 290, .right = 205, .top = 445}},
}};
constexpr std::array<journal_text_fragment, 1> entry083{{
    {.page = 24, .box = {.left = 28, .bottom = 66, .right = 205, .top = 290}},
}};
constexpr std::array<journal_text_fragment, 1> entry084{{
    {.page = 24, .box = {.left = 211, .bottom = 391, .right = 400, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 1> entry085{{
    {.page = 24, .box = {.left = 211, .bottom = 314, .right = 400, .top = 391}},
}};
constexpr std::array<journal_text_fragment, 1> entry086{{
    {.page = 24, .box = {.left = 211, .bottom = 178, .right = 400, .top = 314}},
}};
constexpr std::array<journal_text_fragment, 1> entry087{{
    {.page = 24, .box = {.left = 211, .bottom = 56, .right = 400, .top = 178}},
}};
constexpr std::array<journal_text_fragment, 1> entry088{{
    {.page = 24, .box = {.left = 416, .bottom = 203, .right = 595, .top = 567}},
}};
constexpr std::array<journal_text_fragment, 2> entry089{{
    {.page = 24, .box = {.left = 416, .bottom = 39, .right = 595, .top = 203}},
    {.page = 24,
     .box = {.left = 599, .bottom = 321, .right = 790, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> entry090{{
    {.page = 24, .box = {.left = 599, .bottom = 24, .right = 790, .top = 321}},
    {.page = 25,
     .box = {.left = 28, .bottom = 490, .right = 205, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry091{{
    {.page = 25, .box = {.left = 28, .bottom = 268, .right = 205, .top = 490}},
}};
constexpr std::array<journal_text_fragment, 2> entry092{{
    {.page = 25, .box = {.left = 28, .bottom = 32, .right = 205, .top = 268}},
    {.page = 25,
     .box = {.left = 211, .bottom = 514, .right = 400, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry093{{
    {.page = 25, .box = {.left = 211, .bottom = 401, .right = 400, .top = 514}},
}};
constexpr std::array<journal_text_fragment, 1> entry094{{
    {.page = 25, .box = {.left = 211, .bottom = 241, .right = 400, .top = 401}},
}};
constexpr std::array<journal_text_fragment, 2> entry095{{
    {.page = 25, .box = {.left = 211, .bottom = 40, .right = 400, .top = 241}},
    {.page = 25,
     .box = {.left = 416, .bottom = 441, .right = 595, .top = 568},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 1> entry096{{
    {.page = 25, .box = {.left = 416, .bottom = 329, .right = 595, .top = 441}},
}};
constexpr std::array<journal_text_fragment, 1> entry097{{
    {.page = 25, .box = {.left = 416, .bottom = 128, .right = 595, .top = 329}},
}};
constexpr std::array<journal_text_fragment, 1> entry098{{
    {.page = 25, .box = {.left = 599, .bottom = 510, .right = 790, .top = 567}},
}};
constexpr std::array<journal_fragment, 1> entry098_art{{
    {.page = 25,
     .offset = 5149862,
     .length = 132832,
     .image = {.width = 708,
               .height = 513,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 0, .top = 0, .width = 708, .height = 513}},
}};
constexpr std::array<journal_text_fragment, 1> entry099{{
    {.page = 25, .box = {.left = 599, .bottom = 241, .right = 790, .top = 387}},
}};
constexpr std::array<journal_text_fragment, 1> entry100{{
    {.page = 25, .box = {.left = 599, .bottom = 95, .right = 790, .top = 241}},
}};

}  // namespace

constexpr std::array<journal_text_page, 11> pools_steam_pages{{
    {.page = 15,
     .offset = 3587494,
     .length = 7036,
     .decoded = 29150,
     .fonts = fonts},
    {.page = 16,
     .offset = 3771352,
     .length = 7740,
     .decoded = 31261,
     .fonts = fonts},
    {.page = 17,
     .offset = 3780176,
     .length = 6458,
     .decoded = 27277,
     .fonts = fonts},
    {.page = 18,
     .offset = 4100535,
     .length = 7930,
     .decoded = 32839,
     .fonts = fonts},
    {.page = 19,
     .offset = 4109549,
     .length = 7066,
     .decoded = 29044,
     .fonts = fonts},
    {.page = 20,
     .offset = 4597314,
     .length = 7084,
     .decoded = 81840,
     .fonts = fonts},
    {.page = 21,
     .offset = 4784775,
     .length = 7541,
     .decoded = 32238,
     .fonts = fonts},
    {.page = 22,
     .offset = 4793400,
     .length = 6784,
     .decoded = 27976,
     .fonts = fonts},
    {.page = 23,
     .offset = 5123560,
     .length = 7641,
     .decoded = 31545,
     .fonts = fonts},
    {.page = 24,
     .offset = 5132274,
     .length = 7977,
     .decoded = 33276,
     .fonts = fonts},
    {.page = 25,
     .offset = 5141335,
     .length = 6611,
     .decoded = 26748,
     .fonts = fonts},
}};

constexpr std::array<journal_entry_fact, 99> pools_steam_entries{{
    {.kind = journal_kind::entry,
     .number = 1,
     .art = {},
     .text = entry001,
     .text_sha256 =
         "ffe72b46af926f780b961b05c7df15c724b0a8a9957afbb4945a22f3f8394846"},
    {.kind = journal_kind::entry,
     .number = 2,
     .art = {},
     .text = entry002,
     .text_sha256 =
         "21b3aa5f31f47439a1510938b48f0f2a6e80b242df80b0c5e933ac11c67a6e87"},
    {.kind = journal_kind::entry,
     .number = 3,
     .art = {},
     .text = entry003,
     .text_sha256 =
         "03f80cd95c4348468240fe61fa649d97112abf895ca2605187d49706166e0955"},
    {.kind = journal_kind::entry,
     .number = 4,
     .art = {},
     .text = entry004,
     .text_sha256 =
         "daebcb1662fd5179512bf4cf05208229254c22a40f58927f0aa069ec56b15bd7"},
    {.kind = journal_kind::entry,
     .number = 5,
     .art = entry005_art,
     .text = entry005,
     .text_sha256 =
         "206d8508fdcc14ace7c1afeb7955e62c37f458d1efcd856d769686aca013d780"},
    {.kind = journal_kind::entry,
     .number = 6,
     .art = {},
     .text = entry006,
     .text_sha256 =
         "782a8678e60c8114c4ad6a4d0440de9c5fc51d7a2ba355a49402a444fe0804e4"},
    {.kind = journal_kind::entry,
     .number = 7,
     .art = {},
     .text = entry007,
     .text_sha256 =
         "717be029693ff9401a4ff5908170c2797ff35e33ba6b8e9af903aa872d090584"},
    {.kind = journal_kind::entry,
     .number = 8,
     .art = {},
     .text = entry008,
     .text_sha256 =
         "48be87f1945b55224d0d78e3e021efc94bb38a346eb0b1c3f0e742dcfda4a8e6"},
    {.kind = journal_kind::entry,
     .number = 9,
     .art = {},
     .text = entry009,
     .text_sha256 =
         "eb200c217fc8363e3e924ace213c81b6202bb54a1a107f6a20e5350a1a700f86"},
    {.kind = journal_kind::entry,
     .number = 10,
     .art = {},
     .text = entry010,
     .text_sha256 =
         "7dd91f73eb6c39e9218bffe54be7f007383a18171222332e6be664bdf68221e0"},
    {.kind = journal_kind::entry,
     .number = 11,
     .art = {},
     .text = entry011,
     .text_sha256 =
         "1ec8b6b7edefb9092ab49a89cd466e8cd4a26e1ed891e3ff2becd79a2802bfc2"},
    {.kind = journal_kind::entry,
     .number = 12,
     .art = {},
     .text = entry012,
     .text_sha256 =
         "111e627ba0ad301fa80fd17f43de19ab818c9f55424deb1ae3e8ba20082b9556"},
    {.kind = journal_kind::entry,
     .number = 14,
     .art = {},
     .text = entry014,
     .text_sha256 =
         "e5638a87423a67ba85ddaf70f800024c33b12c988b55b09130d2a6656573da7b"},
    {.kind = journal_kind::entry,
     .number = 15,
     .art = {},
     .text = entry015,
     .text_sha256 =
         "72eef0de1ffe420842130a9ac04ee83a3af8085f34f98e9dd2df1a7ab8dfb2c7"},
    {.kind = journal_kind::entry,
     .number = 16,
     .art = {},
     .text = entry016,
     .text_sha256 =
         "f06d65ee56aca33aed82ae4934e6813db483ded1621fef4019bd50273002ecd3"},
    {.kind = journal_kind::entry,
     .number = 17,
     .art = {},
     .text = entry017,
     .text_sha256 =
         "839b547fa8a94e3bda46653cde773bd9e7411b59b1a17177d6a96220c9ba7f5b"},
    {.kind = journal_kind::entry,
     .number = 18,
     .art = {},
     .text = entry018,
     .text_sha256 =
         "d61fe6592d8e67a12b58699ea7aa9ef5da80492613a58d084a5190fa6320fb6e"},
    {.kind = journal_kind::entry,
     .number = 19,
     .art = {},
     .text = entry019,
     .text_sha256 =
         "5eff5e721f1e7b63c3db80acb0221553dd1e82913ef50d9ab31515669d61cd62"},
    {.kind = journal_kind::entry,
     .number = 20,
     .art = {},
     .text = entry020,
     .text_sha256 =
         "a0a3c66b10ac88462930702bb7e04d3f6f94921500f69d6c385c987213e2b2ab"},
    {.kind = journal_kind::entry,
     .number = 21,
     .art = {},
     .text = entry021,
     .text_sha256 =
         "01d9bfb366fb94af1c93b8c0ad4da0be76004fb5d14b2b080a8a471a76bf08cc"},
    {.kind = journal_kind::entry,
     .number = 22,
     .art = {},
     .text = entry022,
     .text_sha256 =
         "8f9c2bdab40946859b58a582ab873365c81b37891c8244e90de6b4dba8a8608e"},
    {.kind = journal_kind::entry,
     .number = 23,
     .art = entry023_art,
     .text = entry023,
     .text_sha256 =
         "9ddb6e1107a46a648a83d91fc7e2a70cfa0865b79b35c67e272b5b673d7dce0c"},
    {.kind = journal_kind::entry,
     .number = 24,
     .art = {},
     .text = entry024,
     .text_sha256 =
         "bfcef622a29c9220c16cfce3e85b97a549f9d9bc6a8d57a6f4af9deb87de4198"},
    {.kind = journal_kind::entry,
     .number = 25,
     .art = {},
     .text = entry025,
     .text_sha256 =
         "277a242ae82dd88009aa8aaeba4f2a2dcdeb74a550ad6578fb19dbf7d121edc9"},
    {.kind = journal_kind::entry,
     .number = 26,
     .art = {},
     .text = entry026,
     .text_sha256 =
         "f3327fd5e1f90d8d1d57aafb30e9fb88d365f6942b4d7d685d0af92898136902"},
    {.kind = journal_kind::entry,
     .number = 27,
     .art = {},
     .text = entry027,
     .text_sha256 =
         "c7614f8adcdb3b053ea89e8eabc359ec03b5e6a7ce4f4ee9d5bf124b10133ebf"},
    {.kind = journal_kind::entry,
     .number = 28,
     .art = {},
     .text = entry028,
     .text_sha256 =
         "e5eb0998053a3f8c42c365c60e3823732a6bfde9d532bc5b71bc5dfea3656137"},
    {.kind = journal_kind::entry,
     .number = 29,
     .art = {},
     .text = entry029,
     .text_sha256 =
         "a985c5d9bebfc91297d1a6feaf818444422a3bb90d5fef3a13429557fa09b1a3"},
    {.kind = journal_kind::entry,
     .number = 30,
     .art = {},
     .text = entry030,
     .text_sha256 =
         "ffe750e38d8824aa7209668b0344e995057d85d8ac3f7f815f11d150d517e231"},
    {.kind = journal_kind::entry,
     .number = 31,
     .art = {},
     .text = entry031,
     .text_sha256 =
         "84357d4ac503f984d7fe8080aa802b410881d121644ab3cd7f84e8e65fef946c"},
    {.kind = journal_kind::entry,
     .number = 32,
     .art = {},
     .text = entry032,
     .text_sha256 =
         "1bdd0c09d3107f35f55d759ce80f593b1623430752a861d46d8fc5832d2a4a18"},
    {.kind = journal_kind::entry,
     .number = 33,
     .art = {},
     .text = entry033,
     .text_sha256 =
         "569ce0d84dd8562016dc5bfe72fbebd9cce81915aa3f306aa58cb601f62d7f6c"},
    {.kind = journal_kind::entry,
     .number = 34,
     .art = {},
     .text = entry034,
     .text_sha256 =
         "30b3a17d1597bba25d37d57d90c3df1ab370c204ea44a83494ae10297da3eb22"},
    {.kind = journal_kind::entry,
     .number = 35,
     .art = {},
     .text = entry035,
     .text_sha256 =
         "55b5622abe5e7b0415f70459b7dae19f78774820719aa1059da249c24575ec7f"},
    {.kind = journal_kind::entry,
     .number = 36,
     .art = entry036_art,
     .text = entry036,
     .text_sha256 =
         "8a22b4b0a5a9e4b2ad3fe4c1cc1b3ceaaeb67323fd51e1905d99fd979aa6cfd6"},
    {.kind = journal_kind::entry,
     .number = 37,
     .art = {},
     .text = entry037,
     .text_sha256 =
         "2212eb71bf287234ce4c52df6923c542d30dcd9871e2638f522a2d39aea396e2"},
    {.kind = journal_kind::entry,
     .number = 38,
     .art = {},
     .text = entry038,
     .text_sha256 =
         "6edba44d8a2504b4314c4ff0ff3790d2df90d68d2e94abb4eb41cadb2d133bb7"},
    {.kind = journal_kind::entry,
     .number = 39,
     .art = {},
     .text = entry039,
     .text_sha256 =
         "e60a6423f4960de75c9cdd27fde605c2a07d20f9375616c9c01bc5fdcb7b8661"},
    {.kind = journal_kind::entry,
     .number = 40,
     .art = {},
     .text = entry040,
     .text_sha256 =
         "b21bdc5394d4f8c2846761de946207bc40444e503d83c3554a640db9b96d56e6"},
    {.kind = journal_kind::entry,
     .number = 41,
     .art = {},
     .text = entry041,
     .text_sha256 =
         "5b8a795b171d01a7dd3371815b1f5ce06aad4614103e32e4267001b5258cc81c"},
    {.kind = journal_kind::entry,
     .number = 42,
     .art = {},
     .text = entry042,
     .text_sha256 =
         "e2161b702ccc8081fef896836b4c4ae9a06396e855c8ed0231aaa758e9b4d2d2"},
    {.kind = journal_kind::entry,
     .number = 43,
     .art = {},
     .text = entry043,
     .text_sha256 =
         "98d6588cb61f1c16dd8549ddcc2b2b3f0770ab008227f86e8ac7cb8555976844"},
    {.kind = journal_kind::entry,
     .number = 44,
     .art = {},
     .text = entry044,
     .text_sha256 =
         "2a23855316c7d23ae6cf09020bf2d672474670648103990b3bc5d4792418eb86"},
    {.kind = journal_kind::entry,
     .number = 45,
     .art = entry045_art,
     .text = entry045,
     .text_sha256 =
         "950479f982cdf4a897e534fff20b6fa86b51931f63effd7ed520770a0284f600"},
    {.kind = journal_kind::entry,
     .number = 46,
     .art = {},
     .text = entry046,
     .text_sha256 =
         "971dcf691634e586a790efc88ea35c56d356c42c104242567dce8f6f477933df"},
    {.kind = journal_kind::entry,
     .number = 47,
     .art = {},
     .text = entry047,
     .text_sha256 =
         "3b2291f02bef1385351ec9d38284506759730a03a1455cc086e511b620586c61"},
    {.kind = journal_kind::entry,
     .number = 48,
     .art = {},
     .text = entry048,
     .text_sha256 =
         "153d6895fa87afddbb6806afd65a9e3fd273cb833164072558ec6a946d6fa114"},
    {.kind = journal_kind::entry,
     .number = 49,
     .art = {},
     .text = entry049,
     .text_sha256 =
         "a936ab884af54afe209b49cfa6ff907e7f37438c9f6d77ca89b52bdec5eb7b77"},
    {.kind = journal_kind::entry,
     .number = 50,
     .art = {},
     .text = entry050,
     .text_sha256 =
         "b0fbeabb81a0b37523e38d50e021098d9d126e50943a8a88dc722899e61e977b"},
    {.kind = journal_kind::entry,
     .number = 51,
     .art = {},
     .text = entry051,
     .text_sha256 =
         "937a9eeb50274d12500f4789a068660510a02a1298bcc351250db73885ed868a"},
    {.kind = journal_kind::entry,
     .number = 52,
     .art = {},
     .text = entry052,
     .text_sha256 =
         "16261df31a5ce32ab68c277c227c4f376ad4023b267865e427bdbf298c32e5a8"},
    {.kind = journal_kind::entry,
     .number = 53,
     .art = {},
     .text = entry053,
     .text_sha256 =
         "4f04483357ae1cc4577f64f45e64937b2ce18298a8414ad5f50e5b573d79e255"},
    {.kind = journal_kind::entry,
     .number = 54,
     .art = {},
     .text = entry054,
     .text_sha256 =
         "b3c044999a879dfb908e673d17548d744c48caf5cd71715d14b2ce32084454dc"},
    {.kind = journal_kind::entry,
     .number = 55,
     .art = {},
     .text = entry055,
     .text_sha256 =
         "4a31db92f92d7cd79c0ca102cac6ac657bac19c976ef1229c38382f20fb4ea76"},
    {.kind = journal_kind::entry,
     .number = 56,
     .art = {},
     .text = entry056,
     .text_sha256 =
         "9a9fd3b9193cae73753dbde34bf089caf0352d39b9139527d2aaaf475fe4e2fd"},
    {.kind = journal_kind::entry,
     .number = 57,
     .art = {},
     .text = entry057,
     .text_sha256 =
         "cea9aaa462c28022f476480dfa8e093a133eb7be0cb23620727c46467eec35b7"},
    {.kind = journal_kind::entry,
     .number = 58,
     .art = {},
     .text = entry058,
     .text_sha256 =
         "f603312d0fde3af693270bb11d87283a8de973581d6831a505ae1cec41fb72a9"},
    {.kind = journal_kind::entry,
     .number = 59,
     .art = {},
     .text = entry059,
     .text_sha256 =
         "3e9d3f6d240bb8cab3a27ab87ef760816e013c310dd976a7ecd94e9a48df6ca5"},
    {.kind = journal_kind::entry,
     .number = 60,
     .art = {},
     .text = entry060,
     .text_sha256 =
         "737fcb2460182eb35463b11b374072bb5a8c3140ffc01a352ea8d3e857282839"},
    {.kind = journal_kind::entry,
     .number = 61,
     .art = {},
     .text = entry061,
     .text_sha256 =
         "6ca74a780b7363041869576d4d05a6f9af30a8355c42d2b4c507b9e5a2b02961"},
    {.kind = journal_kind::entry,
     .number = 62,
     .art = {},
     .text = entry062,
     .text_sha256 =
         "f6fa567ef638490fc0926be20c68bc63edf3b13a5d10d28809e4be63940efcab"},
    {.kind = journal_kind::entry,
     .number = 63,
     .art = {},
     .text = entry063,
     .text_sha256 =
         "99a1e03f3f3e2535b6b80478bbac2c8729dae260a4b2c51507018edb228e97b9"},
    {.kind = journal_kind::entry,
     .number = 64,
     .art = entry064_art,
     .text = entry064,
     .text_sha256 =
         "52d0c80596e828a29613322542f914f82a7c070d367fe963218aa8eb55bd1d1f"},
    {.kind = journal_kind::entry,
     .number = 65,
     .art = {},
     .text = entry065,
     .text_sha256 =
         "3afa3dab42fdb966dbc3f00faf6fb170f85a1664d61f520a3105bed316ccca50"},
    {.kind = journal_kind::entry,
     .number = 66,
     .art = {},
     .text = entry066,
     .text_sha256 =
         "4f99a5708ad872440a64afc72e35b221a4e527bf08d4afcb25246eea99762013"},
    {.kind = journal_kind::entry,
     .number = 67,
     .art = {},
     .text = entry067,
     .text_sha256 =
         "53cfdd3bb48d26807a9ad8092261222ed4784bf50e8a9fc10041da269e3979bc"},
    {.kind = journal_kind::entry,
     .number = 68,
     .art = {},
     .text = entry068,
     .text_sha256 =
         "27172c1bd3aabe22bb65fc7627755afcd61e40ca9c452c325b41c36efe267e88"},
    {.kind = journal_kind::entry,
     .number = 69,
     .art = {},
     .text = entry069,
     .text_sha256 =
         "84550a353bd70c23b7c6fb552bb65e82a6cea4525cec9a03dbde20ed7d7b2142"},
    {.kind = journal_kind::entry,
     .number = 70,
     .art = {},
     .text = entry070,
     .text_sha256 =
         "6270d6c58eaa2347bd74c1c110f3129fb0cb07b98075a458aa0feaee1536d42b"},
    {.kind = journal_kind::entry,
     .number = 71,
     .art = {},
     .text = entry071,
     .text_sha256 =
         "b7a0f32bf61ae19aa14ba4005afde0e124dc67be477305381f50140521d4bbfc"},
    {.kind = journal_kind::entry,
     .number = 72,
     .art = {},
     .text = entry072,
     .text_sha256 =
         "b537545688edce58e4d3529cfcd872190d4551a4037b9497180bd83f676a0bde"},
    {.kind = journal_kind::entry,
     .number = 73,
     .art = {},
     .text = entry073,
     .text_sha256 =
         "11e0becf7219d264536ef62ab80b8418175f5f6890518211dcd223f447872c28"},
    {.kind = journal_kind::entry,
     .number = 74,
     .art = {},
     .text = entry074,
     .text_sha256 =
         "0e07dfa61acd0093653f52e59732ea1ad13efd853df2bc0f7c90ef54ef065f63"},
    {.kind = journal_kind::entry,
     .number = 75,
     .art = {},
     .text = entry075,
     .text_sha256 =
         "5d8ef88c51caeb422ce7f7afd78016bac0c180fbb4fd80d40bd555ce776f99e2"},
    {.kind = journal_kind::entry,
     .number = 76,
     .art = {},
     .text = entry076,
     .text_sha256 =
         "50df01d2bb96ade7ff84dd29262204473f2f59c003f112b5e1586ce8f9234d8c"},
    {.kind = journal_kind::entry,
     .number = 77,
     .art = {},
     .text = entry077,
     .text_sha256 =
         "09e57a686aba9ee927c99d8cdb7142d4fa6dc8541de177e19b11894da9dff4d7"},
    {.kind = journal_kind::entry,
     .number = 78,
     .art = {},
     .text = entry078,
     .text_sha256 =
         "524a6353b1f61a699991d49288569ab47caf38f8c620a7319a327121491d5971"},
    {.kind = journal_kind::entry,
     .number = 79,
     .art = {},
     .text = entry079,
     .text_sha256 =
         "368d0c2a95a6a77b5e33004f6c40740eac3cd8d84e48cf1b318075902226de4e"},
    {.kind = journal_kind::entry,
     .number = 80,
     .art = {},
     .text = entry080,
     .text_sha256 =
         "249a6778cd50809938671c52ad5ed2c58c11f0409cc0d06b549fd61b55114355"},
    {.kind = journal_kind::entry,
     .number = 81,
     .art = {},
     .text = entry081,
     .text_sha256 =
         "52251b2cd5959ace1bfba81c485d3e142e2a5e62f35adb75d1caaf5833a2fdb4"},
    {.kind = journal_kind::entry,
     .number = 82,
     .art = {},
     .text = entry082,
     .text_sha256 =
         "1bb8eb2bd587fd567f85823795faf48a5d9671115019cbd2f1ae83cb69661a90"},
    {.kind = journal_kind::entry,
     .number = 83,
     .art = {},
     .text = entry083,
     .text_sha256 =
         "50ebe15b17b18f881c819032d30036490b7e6399a158a3b7cd735f9106f573c8"},
    {.kind = journal_kind::entry,
     .number = 84,
     .art = {},
     .text = entry084,
     .text_sha256 =
         "163fa6ac960bbe385ce7ff25da6149c80c68816222add299d890f814c414ba73"},
    {.kind = journal_kind::entry,
     .number = 85,
     .art = {},
     .text = entry085,
     .text_sha256 =
         "aeb73fa886e10882fd368378b24c000c2fc382b2544b873c2709a661ea43697b"},
    {.kind = journal_kind::entry,
     .number = 86,
     .art = {},
     .text = entry086,
     .text_sha256 =
         "630cbe7d433ab00254992296402ccb68fa7d7e6ca95ce4844ba7e4d3fdf69274"},
    {.kind = journal_kind::entry,
     .number = 87,
     .art = {},
     .text = entry087,
     .text_sha256 =
         "ddc53d1a58d8a32fdb6d0b69fadcbe912b22c67f5feb62134a004a06ea03a88a"},
    {.kind = journal_kind::entry,
     .number = 88,
     .art = {},
     .text = entry088,
     .text_sha256 =
         "37c18f4896bc4e293b9366df91d8123f3da0ebfc5c6c607912ff95a1b5cb44d5"},
    {.kind = journal_kind::entry,
     .number = 89,
     .art = {},
     .text = entry089,
     .text_sha256 =
         "669ef2e1a9681ae0f801abee0f6e17e6d757c6367b9638fc0e35d3b68167bf39"},
    {.kind = journal_kind::entry,
     .number = 90,
     .art = {},
     .text = entry090,
     .text_sha256 =
         "fd2a5de73d97e21bdbc2a808d01f8ae683c79ac9169ef0db500954e0bd3c051c"},
    {.kind = journal_kind::entry,
     .number = 91,
     .art = {},
     .text = entry091,
     .text_sha256 =
         "9fc703eb5222c4daceaaea49299f7de39e8ee848b698e3832bad863112af7a6a"},
    {.kind = journal_kind::entry,
     .number = 92,
     .art = {},
     .text = entry092,
     .text_sha256 =
         "30202e9a35bf76eeb46e48e5d10cac969dc2238e14db5ae230f5b69e79130d50"},
    {.kind = journal_kind::entry,
     .number = 93,
     .art = {},
     .text = entry093,
     .text_sha256 =
         "1e8b1a2156b99c96af18f9d9716a27f54fe2e8dc98bd49c0f3993bc38b450c16"},
    {.kind = journal_kind::entry,
     .number = 94,
     .art = {},
     .text = entry094,
     .text_sha256 =
         "a5b88c11905be613bd36ac5129aa8264531afc73794b37173bd9d5007c1c7938"},
    {.kind = journal_kind::entry,
     .number = 95,
     .art = {},
     .text = entry095,
     .text_sha256 =
         "e6e7a59650b7131e67e2ce4b242f3792a782384564b399fe2f75044b2933187f"},
    {.kind = journal_kind::entry,
     .number = 96,
     .art = {},
     .text = entry096,
     .text_sha256 =
         "33988eae9d6e59f8886fb2933dfd797feaf4156b07bfa7b6a15d44718c2d2e1c"},
    {.kind = journal_kind::entry,
     .number = 97,
     .art = {},
     .text = entry097,
     .text_sha256 =
         "99a6470eda7ba1632d63008aa65d874b9390a1526b36071310c6190e2de17172"},
    {.kind = journal_kind::entry,
     .number = 98,
     .art = entry098_art,
     .text = entry098,
     .text_sha256 =
         "606efd14c620ad2ee819d28a455c7d8cc3768a6b4eee80fd89987acd89b1cdf2"},
    {.kind = journal_kind::entry,
     .number = 99,
     .art = {},
     .text = entry099,
     .text_sha256 =
         "34f8aa078f94bc6d6fa810e8f5590e17619330b64275256ea1e2af67d948c926"},
    {.kind = journal_kind::entry,
     .number = 100,
     .art = {},
     .text = entry100,
     .text_sha256 =
         "05b8408f7f46940148dae55ef80ad15d6052fcedc3a47e607a054556a12a0d9f"},
}};

}  // namespace amberfolio::host::journal_rows
