// SPDX-License-Identifier: AGPL-3.0-only
//
// The rows of Gateway to the Savage Frontier's journal, the Steam release's
// document and the GOG release's. journal_facts.h has the reasoning, and
// docs/journal.md section 3 the method.

#include <array>
#include <cstdint>

#include "amberfolio/host/journal_facts.h"
#include "journal_facts_savage.h"

namespace amberfolio::host::journal_rows {
namespace {

// The Steam release: twenty-five pages, typeset as text with its pictures
// placed as images, the entries on ten of the pages, 12 to 21, two printed
// pages to a sheet and two columns to a printed page. Offsets, lengths,
// decoded sizes, boxes in points and a SHA-256 per item: no word of the
// document is here.
//
// One face under a simple font and a composite one, a second for the
// headings and an ornament before each. The column margins are 28.35,
// 211.18, 416.69 and 599.53 points. Baselines are 12 points apart inside a
// paragraph and 16 or more where one opens, but a title is 12 below its
// heading, so a heading is a piece of its own.
//
// A piece that resumes at the head of a column opens a paragraph when the
// line before it ends in neither a space nor a hyphen, which is how this
// edition's paragraphs end. Five last lines have a space after them, and
// the GOG release's scans of the same booklet say which: entries 5, 29, 31,
// 46 and 59.
//
// Entry 42 has a line that ends in a hyphen with a blank run after it: the
// piece that holds the line is cut before the blank, or the word would be
// read as two.

constexpr std::array<journal_text_font, 4> steam_fonts_a{{
    {.resource = "C2_0",
     .offset = 6193285,
     .length = 560,
     .decoded = 1397,
     .two_byte = true},
    {.resource = "TT0",
     .offset = 6200642,
     .length = 235,
     .decoded = 350,
     .ornament = true},
    {.resource = "TT1", .offset = 6013329, .length = 582, .decoded = 1309},
    {.resource = "TT2", .offset = 4654, .length = 535, .decoded = 1165},
}};
constexpr std::array<journal_text_font, 4> steam_fonts_b{{
    {.resource = "C2_0",
     .offset = 6193285,
     .length = 560,
     .decoded = 1397,
     .two_byte = true},
    {.resource = "TT0", .offset = 4654, .length = 535, .decoded = 1165},
    {.resource = "TT1",
     .offset = 6200642,
     .length = 235,
     .decoded = 350,
     .ornament = true},
    {.resource = "TT2", .offset = 6013329, .length = 582, .decoded = 1309},
}};
constexpr std::array<journal_text_font, 4> steam_fonts_c{{
    {.resource = "C2_0",
     .offset = 6193285,
     .length = 560,
     .decoded = 1397,
     .two_byte = true},
    {.resource = "TT0", .offset = 4654, .length = 535, .decoded = 1165},
    {.resource = "TT1", .offset = 6013329, .length = 582, .decoded = 1309},
    {.resource = "TT2",
     .offset = 6200642,
     .length = 235,
     .decoded = 350,
     .ornament = true},
}};
constexpr std::array<journal_text_font, 4> steam_fonts_d{{
    {.resource = "C2_0",
     .offset = 6193285,
     .length = 560,
     .decoded = 1397,
     .two_byte = true},
    {.resource = "TT0", .offset = 6013329, .length = 582, .decoded = 1309},
    {.resource = "TT1",
     .offset = 6200642,
     .length = 235,
     .decoded = 350,
     .ornament = true},
    {.resource = "TT2", .offset = 4654, .length = 535, .decoded = 1165},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry001{{
    {.page = 12, .box = {.left = 416, .bottom = 484, .right = 592, .top = 502}},
    {.page = 12,
     .box = {.left = 416, .bottom = 466, .right = 592, .top = 484},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> steam_entry001_art{{
    {.page = 12,
     .offset = 1714847,
     .length = 89648,
     .image = {.width = 737,
               .height = 783,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 2, .top = 0, .width = 732, .height = 783}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry002{{
    {.page = 12, .box = {.left = 416, .bottom = 244, .right = 592, .top = 256}},
    {.page = 12,
     .box = {.left = 416, .bottom = 45, .right = 592, .top = 244},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry003{{
    {.page = 12, .box = {.left = 599, .bottom = 484, .right = 794, .top = 502}},
    {.page = 12,
     .box = {.left = 599, .bottom = 253, .right = 794, .top = 484},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry004{{
    {.page = 12, .box = {.left = 599, .bottom = 235, .right = 794, .top = 253}},
    {.page = 12,
     .box = {.left = 599, .bottom = 58, .right = 794, .top = 235},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 5> steam_entry005{{
    {.page = 13, .box = {.left = 28, .bottom = 120, .right = 205, .top = 138}},
    {.page = 13,
     .box = {.left = 28, .bottom = 26, .right = 205, .top = 120},
     .begins_paragraph = true},
    {.page = 13, .box = {.left = 211, .bottom = 32, .right = 400, .top = 134}},
    {.page = 13,
     .box = {.left = 416, .bottom = 32, .right = 592, .top = 134},
     .begins_paragraph = true},
    {.page = 13, .box = {.left = 599, .bottom = 32, .right = 794, .top = 140}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry006{{
    {.page = 14, .box = {.left = 28, .bottom = 407, .right = 205, .top = 425}},
    {.page = 14,
     .box = {.left = 28, .bottom = 271, .right = 205, .top = 407},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry007{{
    {.page = 14, .box = {.left = 28, .bottom = 253, .right = 205, .top = 271}},
    {.page = 14,
     .box = {.left = 28, .bottom = 241, .right = 205, .top = 253},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> steam_entry007_art{{
    {.page = 14,
     .offset = 4208380,
     .length = 76874,
     .image = {.width = 879,
               .height = 720,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 11, .top = 7, .width = 860, .height = 664}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry008{{
    {.page = 14, .box = {.left = 211, .bottom = 550, .right = 400, .top = 562}},
    {.page = 14,
     .box = {.left = 211, .bottom = 377, .right = 400, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry009{{
    {.page = 14, .box = {.left = 211, .bottom = 359, .right = 400, .top = 377}},
    {.page = 14,
     .box = {.left = 211, .bottom = 198, .right = 400, .top = 359},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry010{{
    {.page = 14, .box = {.left = 211, .bottom = 180, .right = 400, .top = 198}},
    {.page = 14,
     .box = {.left = 211, .bottom = 73, .right = 400, .top = 180},
     .begins_paragraph = true},
    {.page = 14,
     .box = {.left = 416, .bottom = 486, .right = 592, .top = 563},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry011{{
    {.page = 14, .box = {.left = 416, .bottom = 468, .right = 592, .top = 486}},
    {.page = 14,
     .box = {.left = 416, .bottom = 319, .right = 592, .top = 468},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry012{{
    {.page = 14, .box = {.left = 416, .bottom = 301, .right = 592, .top = 319}},
    {.page = 14,
     .box = {.left = 416, .bottom = 140, .right = 592, .top = 301},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry013{{
    {.page = 14, .box = {.left = 599, .bottom = 550, .right = 794, .top = 568}},
    {.page = 14,
     .box = {.left = 599, .bottom = 323, .right = 794, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry014{{
    {.page = 14, .box = {.left = 599, .bottom = 305, .right = 794, .top = 323}},
    {.page = 14,
     .box = {.left = 599, .bottom = 144, .right = 794, .top = 305},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry015{{
    {.page = 14, .box = {.left = 599, .bottom = 127, .right = 794, .top = 144}},
    {.page = 14,
     .box = {.left = 599, .bottom = 43, .right = 794, .top = 127},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry016{{
    {.page = 15, .box = {.left = 28, .bottom = 550, .right = 205, .top = 568}},
    {.page = 15,
     .box = {.left = 28, .bottom = 437, .right = 205, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry017{{
    {.page = 15, .box = {.left = 28, .bottom = 419, .right = 205, .top = 437}},
    {.page = 15,
     .box = {.left = 28, .bottom = 246, .right = 205, .top = 419},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry018{{
    {.page = 15, .box = {.left = 28, .bottom = 228, .right = 205, .top = 246}},
    {.page = 15,
     .box = {.left = 28, .bottom = 85, .right = 205, .top = 228},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry019{{
    {.page = 15, .box = {.left = 211, .bottom = 550, .right = 400, .top = 562}},
    {.page = 15,
     .box = {.left = 211, .bottom = 520, .right = 400, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> steam_entry019_art{{
    {.page = 15,
     .offset = 4433503,
     .length = 169003,
     .image = {.width = 762,
               .height = 630,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 17, .top = 14, .width = 726, .height = 608}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry020{{
    {.page = 15, .box = {.left = 211, .bottom = 329, .right = 400, .top = 347}},
    {.page = 15,
     .box = {.left = 211, .bottom = 317, .right = 400, .top = 329},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> steam_entry020_art{{
    {.page = 15,
     .offset = 4604583,
     .length = 232154,
     .image = {.width = 741,
               .height = 1050,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 21, .top = 17, .width = 700, .height = 1012}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry021{{
    {.page = 15, .box = {.left = 416, .bottom = 550, .right = 592, .top = 562}},
    {.page = 15,
     .box = {.left = 416, .bottom = 418, .right = 592, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry022{{
    {.page = 15, .box = {.left = 416, .bottom = 401, .right = 592, .top = 418}},
    {.page = 15,
     .box = {.left = 416, .bottom = 234, .right = 592, .top = 401},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry023{{
    {.page = 15, .box = {.left = 416, .bottom = 216, .right = 592, .top = 234}},
    {.page = 15,
     .box = {.left = 416, .bottom = 43, .right = 592, .top = 216},
     .begins_paragraph = true},
    {.page = 15,
     .box = {.left = 599, .bottom = 449, .right = 794, .top = 569},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry024{{
    {.page = 15, .box = {.left = 599, .bottom = 276, .right = 794, .top = 294}},
    {.page = 15,
     .box = {.left = 599, .bottom = 109, .right = 794, .top = 276},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry025{{
    {.page = 16, .box = {.left = 28, .bottom = 550, .right = 205, .top = 568}},
    {.page = 16,
     .box = {.left = 28, .bottom = 168, .right = 205, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry026{{
    {.page = 16, .box = {.left = 28, .bottom = 150, .right = 205, .top = 168}},
    {.page = 16,
     .box = {.left = 28, .bottom = 72, .right = 205, .top = 150},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 211, .bottom = 480, .right = 400, .top = 563},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry027{{
    {.page = 16, .box = {.left = 211, .bottom = 462, .right = 400, .top = 480}},
    {.page = 16,
     .box = {.left = 211, .bottom = 277, .right = 400, .top = 462},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry028{{
    {.page = 16, .box = {.left = 211, .bottom = 260, .right = 400, .top = 277}},
    {.page = 16,
     .box = {.left = 211, .bottom = 92, .right = 400, .top = 260},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 7> steam_entry029{{
    {.page = 16, .box = {.left = 416, .bottom = 550, .right = 592, .top = 562}},
    {.page = 16,
     .box = {.left = 416, .bottom = 48, .right = 592, .top = 550},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 599, .bottom = 461, .right = 794, .top = 569},
     .begins_paragraph = true},
    {.page = 16,
     .box = {.left = 599, .bottom = 66, .right = 794, .top = 324},
     .begins_paragraph = true},
    {.page = 17,
     .box = {.left = 28, .bottom = 497, .right = 205, .top = 569},
     .begins_paragraph = true},
    {.page = 17,
     .box = {.left = 28, .bottom = 49, .right = 205, .top = 348},
     .begins_paragraph = true},
    {.page = 17, .box = {.left = 211, .bottom = 450, .right = 400, .top = 563}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry030{{
    {.page = 17, .box = {.left = 211, .bottom = 433, .right = 400, .top = 450}},
    {.page = 17,
     .box = {.left = 211, .bottom = 272, .right = 400, .top = 433},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry031{{
    {.page = 17, .box = {.left = 211, .bottom = 254, .right = 400, .top = 272}},
    {.page = 17,
     .box = {.left = 211, .bottom = 63, .right = 400, .top = 254},
     .begins_paragraph = true},
    {.page = 17,
     .box = {.left = 416, .bottom = 325, .right = 592, .top = 563},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry032{{
    {.page = 17, .box = {.left = 416, .bottom = 307, .right = 592, .top = 325}},
    {.page = 17,
     .box = {.left = 416, .bottom = 236, .right = 592, .top = 307},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 5> steam_entry033{{
    {.page = 17, .box = {.left = 416, .bottom = 218, .right = 592, .top = 236}},
    {.page = 17,
     .box = {.left = 416, .bottom = 33, .right = 592, .top = 218},
     .begins_paragraph = true},
    {.page = 17, .box = {.left = 599, .bottom = 43, .right = 794, .top = 569}},
    {.page = 18,
     .box = {.left = 28, .bottom = 485, .right = 205, .top = 569},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 28, .bottom = 258, .right = 205, .top = 336},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry034{{
    {.page = 18, .box = {.left = 28, .bottom = 241, .right = 205, .top = 258}},
    {.page = 18,
     .box = {.left = 28, .bottom = 32, .right = 205, .top = 241},
     .begins_paragraph = true},
    {.page = 18,
     .box = {.left = 211, .bottom = 462, .right = 400, .top = 563},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry035{{
    {.page = 18, .box = {.left = 211, .bottom = 444, .right = 400, .top = 462}},
    {.page = 18,
     .box = {.left = 211, .bottom = 271, .right = 400, .top = 444},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry036{{
    {.page = 18, .box = {.left = 211, .bottom = 253, .right = 400, .top = 271}},
    {.page = 18,
     .box = {.left = 211, .bottom = 194, .right = 400, .top = 253},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry037{{
    {.page = 18, .box = {.left = 211, .bottom = 176, .right = 400, .top = 194}},
    {.page = 18,
     .box = {.left = 211, .bottom = 33, .right = 400, .top = 176},
     .begins_paragraph = true},
    {.page = 18, .box = {.left = 416, .bottom = 212, .right = 592, .top = 563}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry038{{
    {.page = 18, .box = {.left = 416, .bottom = 195, .right = 592, .top = 212}},
    {.page = 18,
     .box = {.left = 416, .bottom = 39, .right = 592, .top = 195},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry039{{
    {.page = 18, .box = {.left = 599, .bottom = 550, .right = 794, .top = 568}},
    {.page = 18,
     .box = {.left = 599, .bottom = 532, .right = 794, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> steam_entry039_art{{
    {.page = 18,
     .offset = 5102472,
     .length = 67336,
     .image = {.width = 755,
               .height = 501,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::dct},
     .region = {.left = 29, .top = 3, .width = 712, .height = 490}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry040{{
    {.page = 18, .box = {.left = 599, .bottom = 365, .right = 794, .top = 382}},
    {.page = 18,
     .box = {.left = 599, .bottom = 216, .right = 794, .top = 365},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry041{{
    {.page = 18, .box = {.left = 599, .bottom = 198, .right = 794, .top = 216}},
    {.page = 18,
     .box = {.left = 599, .bottom = 108, .right = 794, .top = 198},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 28, .bottom = 414, .right = 205, .top = 569},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 4> steam_entry042{{
    {.page = 19, .box = {.left = 28, .bottom = 397, .right = 205, .top = 414}},
    {.page = 19,
     .box = {.left = 28, .bottom = 242, .right = 205, .top = 397},
     .begins_paragraph = true},
    {.page = 19, .box = {.left = 28, .bottom = 230, .right = 171, .top = 242}},
    {.page = 19, .box = {.left = 28, .bottom = 200, .right = 205, .top = 230}},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry043{{
    {.page = 19, .box = {.left = 28, .bottom = 183, .right = 205, .top = 200}},
    {.page = 19,
     .box = {.left = 28, .bottom = 46, .right = 205, .top = 183},
     .begins_paragraph = true},
    {.page = 19, .box = {.left = 211, .bottom = 426, .right = 400, .top = 563}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry044{{
    {.page = 19, .box = {.left = 211, .bottom = 409, .right = 400, .top = 426}},
    {.page = 19,
     .box = {.left = 211, .bottom = 284, .right = 400, .top = 409},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry045{{
    {.page = 19, .box = {.left = 211, .bottom = 266, .right = 400, .top = 284}},
    {.page = 19,
     .box = {.left = 211, .bottom = 165, .right = 400, .top = 266},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry046{{
    {.page = 19, .box = {.left = 211, .bottom = 147, .right = 400, .top = 165}},
    {.page = 19,
     .box = {.left = 211, .bottom = 46, .right = 400, .top = 147},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 416, .bottom = 486, .right = 592, .top = 563},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry047{{
    {.page = 19, .box = {.left = 416, .bottom = 468, .right = 592, .top = 486}},
    {.page = 19,
     .box = {.left = 416, .bottom = 217, .right = 592, .top = 468},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry048{{
    {.page = 19, .box = {.left = 416, .bottom = 200, .right = 592, .top = 217}},
    {.page = 19,
     .box = {.left = 416, .bottom = 111, .right = 592, .top = 200},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry049{{
    {.page = 19, .box = {.left = 416, .bottom = 93, .right = 592, .top = 111}},
    {.page = 19,
     .box = {.left = 416, .bottom = 39, .right = 592, .top = 93},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry050{{
    {.page = 19, .box = {.left = 599, .bottom = 550, .right = 794, .top = 568}},
    {.page = 19,
     .box = {.left = 599, .bottom = 430, .right = 794, .top = 550},
     .begins_paragraph = true},
    {.page = 19,
     .box = {.left = 599, .bottom = 197, .right = 794, .top = 293},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry051{{
    {.page = 19, .box = {.left = 599, .bottom = 179, .right = 794, .top = 197}},
    {.page = 19,
     .box = {.left = 599, .bottom = 48, .right = 794, .top = 179},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry052{{
    {.page = 20, .box = {.left = 28, .bottom = 550, .right = 205, .top = 568}},
    {.page = 20,
     .box = {.left = 28, .bottom = 502, .right = 205, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry053{{
    {.page = 20, .box = {.left = 28, .bottom = 334, .right = 205, .top = 352}},
    {.page = 20,
     .box = {.left = 28, .bottom = 137, .right = 205, .top = 334},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry054{{
    {.page = 20, .box = {.left = 211, .bottom = 550, .right = 400, .top = 562}},
    {.page = 20,
     .box = {.left = 211, .bottom = 293, .right = 400, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry055{{
    {.page = 20, .box = {.left = 211, .bottom = 276, .right = 400, .top = 293}},
    {.page = 20,
     .box = {.left = 211, .bottom = 48, .right = 400, .top = 276},
     .begins_paragraph = true},
    {.page = 20,
     .box = {.left = 416, .bottom = 498, .right = 592, .top = 563},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry056{{
    {.page = 20, .box = {.left = 416, .bottom = 480, .right = 592, .top = 498}},
    {.page = 20,
     .box = {.left = 416, .bottom = 355, .right = 592, .top = 480},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry057{{
    {.page = 20, .box = {.left = 416, .bottom = 337, .right = 592, .top = 355}},
    {.page = 20,
     .box = {.left = 416, .bottom = 99, .right = 592, .top = 337},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry058{{
    {.page = 20, .box = {.left = 599, .bottom = 550, .right = 794, .top = 568}},
    {.page = 20,
     .box = {.left = 599, .bottom = 520, .right = 794, .top = 550},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> steam_entry058_art{{
    {.page = 20,
     .offset = 5340174,
     .length = 239011,
     .image = {.width = 763,
               .height = 792,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 13, .top = 9, .width = 726, .height = 766}},
}};
constexpr std::array<journal_text_fragment, 3> steam_entry059{{
    {.page = 20, .box = {.left = 599, .bottom = 304, .right = 794, .top = 322}},
    {.page = 20,
     .box = {.left = 599, .bottom = 41, .right = 794, .top = 304},
     .begins_paragraph = true},
    {.page = 21,
     .box = {.left = 28, .bottom = 456, .right = 205, .top = 569},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry060{{
    {.page = 21, .box = {.left = 28, .bottom = 438, .right = 205, .top = 456}},
    {.page = 21,
     .box = {.left = 28, .bottom = 224, .right = 205, .top = 438},
     .begins_paragraph = true},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry061{{
    {.page = 21, .box = {.left = 28, .bottom = 206, .right = 205, .top = 224}},
    {.page = 21,
     .box = {.left = 28, .bottom = 194, .right = 205, .top = 206},
     .begins_paragraph = true},
}};
constexpr std::array<journal_fragment, 1> steam_entry061_art{{
    {.page = 21,
     .offset = 5588818,
     .length = 288605,
     .image = {.width = 931,
               .height = 648,
               .bits_per_component = 8,
               .components = 3,
               .filter = journal_filter::flate},
     .region = {.left = 28, .top = 13, .width = 884, .height = 616}},
}};
constexpr std::array<journal_text_fragment, 2> steam_entry062{{
    {.page = 21, .box = {.left = 211, .bottom = 550, .right = 400, .top = 562}},
    {.page = 21,
     .box = {.left = 211, .bottom = 305, .right = 400, .top = 550},
     .begins_paragraph = true},
}};

// The GOG release: the printed booklet scanned, every page `/DCTDecode`, RGB,
// eight bits a component, two printed pages to a spread of 1650 by 1275
// samples, and the entries on ten of the spreads, pages 12 to 21. Entry for
// entry it is the Steam release's booklet, in the wording of the print and
// with lines and columns of its own, so its geometry is its own too.
//
// Every heading, every title and every paragraph is a piece: each hugs its own
// ink, and no paragraph is left for an engine to find. This build decodes the
// page and enlarges a piece twice before an engine sees it, so that every host
// reads the same samples. Headings are printed red
// after a checkbox, which no piece holds, titles red under them and the body
// blue. A piece at the head of a column opens a paragraph where the Steam
// release's text does, which is all but eight times: in entries 5 (twice), 29,
// 31, 33, 37, 38 and 43 it carries a sentence on.
//
// Not in the table: the portraits and what they say, the spine's marks, the
// map of the region above entry 5 and the section's title above entry 1. Entry
// 7's map is not a rectangle, and the one that holds all of it holds the first
// letters of three lines of entry 10 as well.

/// A scan's stream: where its data starts, and `/Length`. From page 12.
struct gog_scan {
  std::uint64_t at{};
  std::uint32_t bytes{};
};

constexpr std::array<gog_scan, 10> gog_scans{{
    {.at = 4774378, .bytes = 401549},  // page 12
    {.at = 5176422, .bytes = 554303},  // page 13
    {.at = 5731220, .bytes = 421629},  // page 14
    {.at = 6153344, .bytes = 406328},  // page 15
    {.at = 6560167, .bytes = 487266},  // page 16
    {.at = 7047928, .bytes = 534970},  // page 17
    {.at = 7583393, .bytes = 455528},  // page 18
    {.at = 8039416, .bytes = 479737},  // page 19
    {.at = 8519648, .bytes = 422821},  // page 20
    {.at = 8942966, .bytes = 310864},  // page 21
}};

constexpr journal_image gog_spread{.width = 1650,
                                   .height = 1275,
                                   .bits_per_component = 8,
                                   .components = 3,
                                   .filter = journal_filter::dct};

/// One rectangle of the spread on `page`, by its edges.
constexpr journal_fragment gog_art(std::uint16_t page, std::uint32_t left,
                                   std::uint32_t top, std::uint32_t right,
                                   std::uint32_t bottom) {
  const gog_scan& from = gog_scans.at(page - 12U);
  return {.page = page,
          .offset = from.at,
          .length = from.bytes,
          .image = gog_spread,
          .region = {.left = left,
                     .top = top,
                     .width = right - left,
                     .height = bottom - top}};
}

/// The same, for a piece an engine reads.
constexpr journal_fragment gog_piece(std::uint16_t page, std::uint32_t left,
                                     std::uint32_t top, std::uint32_t right,
                                     std::uint32_t bottom,
                                     bool begins_paragraph = false,
                                     bool capitals = false) {
  journal_fragment piece = gog_art(page, left, top, right, bottom);
  piece.image.enlarged = 2;
  piece.begins_paragraph = begins_paragraph;
  piece.one_paragraph = true;
  piece.capitals = capitals;
  return piece;
}

constexpr std::array<journal_fragment, 2> gog_entry001{{
    gog_piece(12, 892, 229, 1105, 257, false, true),
    gog_piece(12, 871, 254, 1220, 281, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry001_art{
    {gog_art(12, 865, 298, 1231, 690)}};
constexpr std::array<journal_fragment, 5> gog_entry002{{
    gog_piece(12, 895, 727, 1110, 755, false, true),
    gog_piece(12, 874, 752, 1098, 778, true, true),
    gog_piece(12, 874, 783, 1225, 865, true),
    gog_piece(12, 874, 871, 1222, 1079, true),
    gog_piece(12, 876, 1085, 1228, 1166, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry003{{
    gog_piece(12, 1273, 227, 1488, 255, false, true),
    gog_piece(12, 1251, 252, 1520, 277, true, true),
    gog_piece(12, 1252, 283, 1591, 385, true),
    gog_piece(12, 1252, 396, 1601, 501, true),
    gog_piece(12, 1254, 510, 1601, 612, true),
    gog_piece(12, 1254, 624, 1604, 755, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry004{{
    gog_piece(12, 1276, 775, 1491, 803, false, true),
    gog_piece(12, 1255, 800, 1471, 826, true, true),
    gog_piece(12, 1254, 832, 1589, 912, true),
    gog_piece(12, 1255, 919, 1600, 1102, true),
    gog_piece(12, 1256, 1109, 1593, 1164, true),
}};
constexpr std::array<journal_fragment, 10> gog_entry005{{
    gog_piece(13, 64, 980, 279, 1009, false, true),
    gog_piece(13, 43, 1006, 239, 1031, true, true),
    gog_piece(13, 43, 1036, 380, 1114, true),
    gog_piece(13, 45, 1125, 383, 1203, true),
    gog_piece(13, 426, 976, 765, 1078),
    gog_piece(13, 426, 1089, 773, 1219, true),
    gog_piece(13, 871, 977, 1213, 1132, true),
    gog_piece(13, 872, 1139, 1221, 1220, true),
    gog_piece(13, 1252, 977, 1594, 1057),
    gog_piece(13, 1252, 1065, 1598, 1170, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry006{{
    gog_piece(14, 59, 390, 275, 418, false, true),
    gog_piece(14, 38, 415, 256, 444, true, true),
    gog_piece(14, 38, 446, 389, 599, true),
    gog_piece(14, 39, 611, 378, 717, true),
}};
constexpr std::array<journal_fragment, 2> gog_entry007{{
    gog_piece(14, 60, 738, 276, 766, false, true),
    gog_piece(14, 40, 763, 301, 788, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry007_art{
    {gog_art(14, 28, 795, 458, 1127)}};
constexpr std::array<journal_fragment, 4> gog_entry008{{
    gog_piece(14, 441, 88, 657, 116, false, true),
    gog_piece(14, 420, 113, 686, 163, true, true),
    gog_piece(14, 420, 169, 772, 250, true),
    gog_piece(14, 420, 257, 774, 489, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry009{{
    gog_piece(14, 443, 510, 659, 537, false, true),
    gog_piece(14, 421, 535, 696, 560, true, true),
    gog_piece(14, 421, 565, 771, 697, true),
    gog_piece(14, 418, 704, 774, 907, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry010{{
    gog_piece(14, 486, 932, 713, 960, false, true),
    gog_piece(14, 465, 958, 640, 983, true, true),
    gog_piece(14, 433, 989, 747, 1090, true),
    gog_piece(14, 422, 1101, 744, 1207, true),
    gog_piece(14, 871, 88, 1223, 245, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry011{{
    gog_piece(14, 896, 266, 1121, 294, false, true),
    gog_piece(14, 875, 291, 1112, 318, true, true),
    gog_piece(14, 876, 320, 1226, 448, true),
    gog_piece(14, 877, 459, 1228, 587, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry012{{
    gog_piece(14, 899, 611, 1125, 640, false, true),
    gog_piece(14, 878, 636, 1153, 662, true, true),
    gog_piece(14, 878, 667, 1206, 799, true),
    gog_piece(14, 879, 805, 1227, 937, true),
    gog_piece(14, 880, 944, 1211, 1000, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry013{{
    gog_piece(14, 1276, 89, 1502, 117, false, true),
    gog_piece(14, 1254, 114, 1510, 140, true, true),
    gog_piece(14, 1255, 145, 1602, 272, true),
    gog_piece(14, 1256, 283, 1594, 490, true),
    gog_piece(14, 1258, 496, 1602, 578, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry014{{
    gog_piece(14, 1279, 599, 1506, 627, false, true),
    gog_piece(14, 1260, 624, 1539, 652, true, true),
    gog_piece(14, 1258, 655, 1596, 782, true),
    gog_piece(14, 1259, 793, 1609, 950, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry015{{
    gog_piece(14, 1281, 971, 1508, 998, false, true),
    gog_piece(14, 1260, 996, 1600, 1022, true, true),
    gog_piece(14, 1260, 1026, 1572, 1082, true),
    gog_piece(14, 1261, 1090, 1602, 1169, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry016{{
    gog_piece(15, 52, 94, 279, 121, false, true),
    gog_piece(15, 31, 118, 299, 146, true, true),
    gog_piece(15, 32, 149, 375, 279, true),
    gog_piece(15, 32, 286, 376, 342, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry017{{
    gog_piece(15, 53, 363, 280, 391, false, true),
    gog_piece(15, 34, 389, 232, 414, true, true),
    gog_piece(15, 32, 419, 377, 571, true),
    gog_piece(15, 32, 582, 381, 740, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry018{{
    gog_piece(15, 53, 760, 280, 788, false, true),
    gog_piece(15, 32, 786, 350, 811, true, true),
    gog_piece(15, 32, 817, 379, 923, true),
    gog_piece(15, 32, 930, 382, 1087, true),
}};
constexpr std::array<journal_fragment, 2> gog_entry019{{
    gog_piece(15, 436, 93, 663, 120, false, true),
    gog_piece(15, 414, 118, 692, 170, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry019_art{
    {gog_art(15, 412, 187, 774, 491)}};
constexpr std::array<journal_fragment, 2> gog_entry020{{
    gog_piece(15, 436, 543, 664, 571, false, true),
    gog_piece(15, 415, 569, 706, 594, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry020_art{
    {gog_art(15, 417, 622, 767, 1128)}};
constexpr std::array<journal_fragment, 3> gog_entry021{{
    gog_piece(15, 895, 89, 1119, 118, false, true),
    gog_piece(15, 875, 115, 1024, 141, true, true),
    gog_piece(15, 873, 144, 1226, 403, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry022{{
    gog_piece(15, 899, 422, 1125, 451, false, true),
    gog_piece(15, 878, 448, 1091, 474, true, true),
    gog_piece(15, 879, 477, 1204, 585, true),
    gog_piece(15, 880, 590, 1231, 723, true),
    gog_piece(15, 881, 729, 1231, 786, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry023{{
    gog_piece(15, 902, 806, 1128, 835, false, true),
    gog_piece(15, 880, 831, 1147, 858, true, true),
    gog_piece(15, 882, 862, 1201, 915, true),
    gog_piece(15, 883, 925, 1229, 1057, true),
    gog_piece(15, 884, 1063, 1235, 1239, true),
    gog_piece(15, 1255, 84, 1609, 314, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry024{{
    gog_piece(15, 1281, 633, 1508, 662, false, true),
    gog_piece(15, 1262, 659, 1509, 684, true, true),
    gog_piece(15, 1261, 689, 1607, 918, true),
    gog_piece(15, 1263, 929, 1615, 1057, true),
}};
constexpr std::array<journal_fragment, 7> gog_entry025{{
    gog_piece(16, 52, 87, 279, 115, false, true),
    gog_piece(16, 31, 112, 312, 140, true, true),
    gog_piece(16, 32, 143, 371, 244, true),
    gog_piece(16, 31, 256, 383, 488, true),
    gog_piece(16, 31, 495, 353, 576, true),
    gog_piece(16, 31, 583, 375, 739, true),
    gog_piece(16, 30, 747, 382, 904, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry026{{
    gog_piece(16, 50, 925, 277, 952, false, true),
    gog_piece(16, 29, 951, 276, 978, true, true),
    gog_piece(16, 29, 982, 368, 1113, true),
    gog_piece(16, 415, 86, 765, 191, true),
    gog_piece(16, 415, 198, 741, 274, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry027{{
    gog_piece(16, 436, 299, 664, 327, false, true),
    gog_piece(16, 414, 325, 683, 375, true, true),
    gog_piece(16, 415, 381, 763, 512, true),
    gog_piece(16, 414, 520, 763, 697, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry028{{
    gog_piece(16, 434, 722, 662, 749, false, true),
    gog_piece(16, 414, 747, 533, 772, true, true),
    gog_piece(16, 412, 779, 764, 1007, true),
    gog_piece(16, 412, 1018, 744, 1149, true),
}};
constexpr std::array<journal_fragment, 20> gog_entry029{{
    gog_piece(16, 886, 87, 1113, 115, false, true),
    gog_piece(16, 864, 112, 1140, 139, true, true),
    gog_piece(16, 866, 142, 1209, 296, true),
    gog_piece(16, 864, 306, 1215, 487, true),
    gog_piece(16, 867, 495, 1219, 724, true),
    gog_piece(16, 868, 734, 1218, 912, true),
    gog_piece(16, 869, 923, 1222, 1105, true),
    gog_piece(16, 870, 1112, 1207, 1190, true),
    gog_piece(16, 1246, 83, 1597, 289, true),
    gog_piece(16, 1249, 590, 1596, 743, true),
    gog_piece(16, 1250, 754, 1603, 961, true),
    gog_piece(16, 1250, 969, 1588, 1149, true),
    gog_piece(17, 43, 86, 394, 212, true),
    gog_piece(17, 43, 523, 390, 726, true),
    gog_piece(17, 43, 738, 390, 844, true),
    gog_piece(17, 41, 852, 394, 1085, true),
    gog_piece(17, 43, 1092, 393, 1195, true),
    gog_piece(17, 425, 86, 763, 141),
    gog_piece(17, 423, 148, 764, 228, true),
    gog_piece(17, 426, 235, 776, 311, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry030{{
    gog_piece(17, 447, 332, 674, 359, false, true),
    gog_piece(17, 426, 357, 602, 382, true, true),
    gog_piece(17, 426, 387, 780, 538, true),
    gog_piece(17, 425, 549, 775, 681, true),
}};
constexpr std::array<journal_fragment, 9> gog_entry031{{
    gog_piece(17, 446, 697, 672, 724, false, true),
    gog_piece(17, 425, 722, 767, 749, true, true),
    gog_piece(17, 426, 752, 776, 908, true),
    gog_piece(17, 426, 915, 771, 1146, true),
    gog_piece(17, 426, 1152, 776, 1232, true),
    gog_piece(17, 860, 88, 1197, 168),
    gog_piece(17, 860, 175, 1204, 356, true),
    gog_piece(17, 861, 364, 1203, 496, true),
    gog_piece(17, 861, 502, 1208, 584, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry032{{
    gog_piece(17, 882, 604, 1109, 631, false, true),
    gog_piece(17, 861, 629, 1130, 656, true, true),
    gog_piece(17, 862, 660, 1199, 766, true),
}};
constexpr std::array<journal_fragment, 14> gog_entry033{{
    gog_piece(17, 882, 786, 1109, 814, false, true),
    gog_piece(17, 862, 812, 1051, 837, true, true),
    gog_piece(17, 861, 843, 1215, 949, true),
    gog_piece(17, 862, 957, 1203, 1062, true),
    gog_piece(17, 862, 1069, 1206, 1225, true),
    gog_piece(17, 1240, 87, 1570, 168),
    gog_piece(17, 1241, 175, 1591, 352, true),
    gog_piece(17, 1242, 364, 1594, 647, true),
    gog_piece(17, 1242, 654, 1573, 806, true),
    gog_piece(17, 1242, 818, 1593, 1000, true),
    gog_piece(17, 1242, 1007, 1581, 1209, true),
    gog_piece(18, 49, 89, 387, 244, true),
    gog_piece(18, 51, 563, 378, 618, true),
    gog_piece(18, 51, 625, 400, 707, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry034{{
    gog_piece(18, 72, 729, 299, 757, false, true),
    gog_piece(18, 51, 754, 313, 779, true, true),
    gog_piece(18, 51, 783, 397, 865, true),
    gog_piece(18, 52, 872, 402, 1055, true),
    gog_piece(18, 52, 1061, 398, 1219, true),
    gog_piece(18, 431, 89, 784, 314, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry035{{
    gog_piece(18, 454, 340, 681, 368, false, true),
    gog_piece(18, 432, 366, 675, 393, true, true),
    gog_piece(18, 432, 396, 776, 501, true),
    gog_piece(18, 433, 509, 776, 737, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry036{{
    gog_piece(18, 455, 763, 683, 790, false, true),
    gog_piece(18, 434, 787, 747, 815, true, true),
    gog_piece(18, 435, 817, 785, 895, true),
}};
constexpr std::array<journal_fragment, 12> gog_entry037{{
    gog_piece(18, 456, 921, 684, 949, false, true),
    gog_piece(18, 434, 946, 701, 971, true, true),
    gog_piece(18, 434, 975, 779, 1056, true),
    gog_piece(18, 435, 1063, 775, 1219, true),
    gog_piece(18, 870, 91, 1196, 199),
    gog_piece(18, 873, 203, 1217, 309, true),
    gog_piece(18, 873, 317, 1220, 420, true),
    gog_piece(18, 876, 430, 1223, 511, true),
    gog_piece(18, 876, 519, 1227, 651, true),
    gog_piece(18, 876, 658, 1213, 765, true),
    gog_piece(18, 878, 772, 1075, 802, true),
    gog_piece(18, 877, 821, 1225, 876, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry038{{
    gog_piece(18, 898, 893, 1126, 921, false, true),
    gog_piece(18, 879, 918, 1168, 946, true, true),
    gog_piece(18, 878, 948, 1228, 1078, true),
    gog_piece(18, 878, 1086, 1203, 1164, true),
    gog_piece(18, 1253, 89, 1591, 165),
}};
constexpr std::array<journal_fragment, 2> gog_entry039{{
    gog_piece(18, 1275, 191, 1503, 219, false, true),
    gog_piece(18, 1254, 216, 1595, 243, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry039_art{
    {gog_art(18, 1252, 255, 1608, 500)}};
constexpr std::array<journal_fragment, 4> gog_entry040{{
    gog_piece(18, 1278, 552, 1505, 580, false, true),
    gog_piece(18, 1256, 577, 1555, 604, true, true),
    gog_piece(18, 1257, 607, 1608, 739, true),
    gog_piece(18, 1258, 746, 1610, 873, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry041{{
    gog_piece(18, 1280, 899, 1504, 927, false, true),
    gog_piece(18, 1258, 925, 1526, 950, true, true),
    gog_piece(18, 1259, 954, 1609, 1110, true),
    gog_piece(19, 36, 94, 382, 199, true),
    gog_piece(19, 36, 206, 385, 337, true),
    gog_piece(19, 37, 344, 366, 400, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry042{{
    gog_piece(19, 58, 421, 285, 448, false, true),
    gog_piece(19, 37, 446, 344, 471, true, true),
    gog_piece(19, 36, 476, 381, 629, true),
    gog_piece(19, 38, 641, 365, 671, true),
    gog_piece(19, 37, 679, 370, 734, true),
    gog_piece(19, 36, 742, 385, 899, true),
}};
constexpr std::array<journal_fragment, 8> gog_entry043{{
    gog_piece(19, 58, 920, 285, 947, false, true),
    gog_piece(19, 38, 945, 206, 970, true, true),
    gog_piece(19, 37, 976, 376, 1083, true),
    gog_piece(19, 37, 1090, 380, 1142, true),
    gog_piece(19, 38, 1153, 383, 1209, true),
    gog_piece(19, 419, 93, 763, 198),
    gog_piece(19, 420, 206, 772, 286, true),
    gog_piece(19, 420, 293, 768, 400, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry044{{
    gog_piece(19, 441, 420, 668, 448, false, true),
    gog_piece(19, 420, 446, 600, 470, true, true),
    gog_piece(19, 420, 476, 772, 629, true),
    gog_piece(19, 420, 641, 760, 696, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry045{{
    gog_piece(19, 441, 717, 668, 744, false, true),
    gog_piece(19, 420, 742, 732, 769, true, true),
    gog_piece(19, 419, 773, 773, 905, true),
    gog_piece(19, 420, 912, 769, 968, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry046{{
    gog_piece(19, 441, 988, 669, 1016, false, true),
    gog_piece(19, 420, 1014, 744, 1039, true, true),
    gog_piece(19, 420, 1045, 771, 1226, true),
    gog_piece(19, 868, 88, 1220, 266, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry047{{
    gog_piece(19, 892, 290, 1120, 318, false, true),
    gog_piece(19, 873, 315, 1017, 341, true, true),
    gog_piece(19, 870, 346, 1223, 473, true),
    gog_piece(19, 872, 484, 1225, 615, true),
    gog_piece(19, 872, 622, 1224, 830, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry048{{
    gog_piece(19, 895, 851, 1122, 878, false, true),
    gog_piece(19, 874, 876, 1088, 904, true, true),
    gog_piece(19, 875, 906, 1202, 1012, true),
    gog_piece(19, 1102, 1013, 1175, 1039, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry049{{
    gog_piece(19, 897, 1064, 1124, 1091, false, true),
    gog_piece(19, 876, 1089, 1156, 1116, true, true),
    gog_piece(19, 877, 1119, 1219, 1194, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry050{{
    gog_piece(19, 1272, 89, 1499, 117, false, true),
    gog_piece(19, 1250, 115, 1479, 140, true, true),
    gog_piece(19, 1252, 145, 1602, 351, true),
    gog_piece(19, 1254, 659, 1603, 866, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry051{{
    gog_piece(19, 1276, 887, 1501, 915, false, true),
    gog_piece(19, 1254, 912, 1506, 940, true, true),
    gog_piece(19, 1255, 942, 1609, 1073, true),
    gog_piece(19, 1256, 1080, 1607, 1186, true),
}};
constexpr std::array<journal_fragment, 3> gog_entry052{{
    gog_piece(20, 59, 90, 286, 117, false, true),
    gog_piece(20, 39, 115, 319, 141, true, true),
    gog_piece(20, 40, 146, 373, 202, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry053{{
    gog_piece(20, 60, 517, 287, 545, false, true),
    gog_piece(20, 39, 543, 238, 568, true, true),
    gog_piece(20, 40, 574, 383, 655, true),
    gog_piece(20, 38, 663, 368, 841, true),
    gog_piece(20, 40, 852, 390, 980, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry054{{
    gog_piece(20, 443, 90, 670, 117, false, true),
    gog_piece(20, 422, 115, 627, 139, true, true),
    gog_piece(20, 422, 146, 771, 297, true),
    gog_piece(20, 423, 310, 766, 465, true),
    gog_piece(20, 422, 473, 769, 625, true),
    gog_piece(20, 423, 637, 729, 688, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry055{{
    gog_piece(20, 443, 713, 670, 741, false, true),
    gog_piece(20, 423, 738, 658, 789, true, true),
    gog_piece(20, 423, 795, 772, 1053, true),
    gog_piece(20, 423, 1061, 775, 1216, true),
    gog_piece(20, 860, 90, 1204, 223, true),
}};
constexpr std::array<journal_fragment, 4> gog_entry056{{
    gog_piece(20, 883, 241, 1109, 269, false, true),
    gog_piece(20, 862, 266, 1129, 292, true, true),
    gog_piece(20, 863, 297, 1210, 378, true),
    gog_piece(20, 864, 385, 1215, 517, true),
}};
constexpr std::array<journal_fragment, 6> gog_entry057{{
    gog_piece(20, 884, 537, 1111, 565, false, true),
    gog_piece(20, 863, 562, 1121, 589, true, true),
    gog_piece(20, 863, 593, 1204, 698, true),
    gog_piece(20, 865, 706, 1196, 787, true),
    gog_piece(20, 863, 796, 1209, 952, true),
    gog_piece(20, 865, 959, 1208, 1088, true),
}};
constexpr std::array<journal_fragment, 2> gog_entry058{{
    gog_piece(20, 1262, 92, 1490, 119, false, true),
    gog_piece(20, 1241, 117, 1477, 169, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry058_art{
    {gog_art(20, 1235, 179, 1597, 561)}};
constexpr std::array<journal_fragment, 8> gog_entry059{{
    gog_piece(20, 1265, 592, 1492, 620, false, true),
    gog_piece(20, 1243, 618, 1452, 642, true, true),
    gog_piece(20, 1244, 649, 1592, 805, true),
    gog_piece(20, 1245, 813, 1590, 1040, true),
    gog_piece(20, 1246, 1052, 1595, 1107, true),
    gog_piece(20, 1246, 1115, 1578, 1195, true),
    gog_piece(21, 51, 89, 401, 244, true),
    gog_piece(21, 51, 252, 333, 303, true),
}};
constexpr std::array<journal_fragment, 5> gog_entry060{{
    gog_piece(21, 72, 328, 299, 356, false, true),
    gog_piece(21, 53, 353, 301, 379, true, true),
    gog_piece(21, 51, 384, 405, 515, true),
    gog_piece(21, 52, 522, 396, 650, true),
    gog_piece(21, 52, 661, 403, 818, true),
}};
constexpr std::array<journal_fragment, 2> gog_entry061{{
    gog_piece(21, 73, 839, 297, 867, false, true),
    gog_piece(21, 52, 864, 403, 892, true, true),
}};
constexpr std::array<journal_fragment, 1> gog_entry061_art{
    {gog_art(21, 56, 905, 497, 1213)}};
constexpr std::array<journal_fragment, 7> gog_entry062{{
    gog_piece(21, 455, 91, 682, 119, false, true),
    gog_piece(21, 433, 116, 606, 141, true, true),
    gog_piece(21, 434, 146, 769, 222, true),
    gog_piece(21, 435, 234, 786, 335, true),
    gog_piece(21, 435, 347, 783, 453, true),
    gog_piece(21, 435, 461, 783, 562, true),
    gog_piece(21, 435, 574, 780, 650, true),
}};

}  // namespace

constexpr std::array<journal_text_page, 10> gateway_steam_pages{{
    {.page = 12,
     .offset = 1596851,
     .length = 5725,
     .decoded = 24771,
     .fonts = steam_fonts_a},
    {.page = 13,
     .offset = 1805581,
     .length = 2003,
     .decoded = 6908,
     .fonts = steam_fonts_b},
    {.page = 14,
     .offset = 4199681,
     .length = 6682,
     .decoded = 29264,
     .fonts = steam_fonts_b},
    {.page = 15,
     .offset = 4363983,
     .length = 5895,
     .decoded = 24613,
     .fonts = steam_fonts_a},
    {.page = 16,
     .offset = 4837835,
     .length = 7112,
     .decoded = 30274,
     .fonts = steam_fonts_c},
    {.page = 17,
     .offset = 4918532,
     .length = 7057,
     .decoded = 28634,
     .fonts = steam_fonts_d},
    {.page = 18,
     .offset = 4996633,
     .length = 7442,
     .decoded = 31046,
     .fonts = steam_fonts_d},
    {.page = 19,
     .offset = 5170906,
     .length = 8350,
     .decoded = 34924,
     .fonts = steam_fonts_d},
    {.page = 20,
     .offset = 5245913,
     .length = 7097,
     .decoded = 29888,
     .fonts = steam_fonts_d},
    {.page = 21,
     .offset = 5580327,
     .length = 6412,
     .decoded = 36158,
     .fonts = steam_fonts_c},
}};

constexpr std::array<journal_entry_fact, 62> gateway_steam_entries{{
    {.kind = journal_kind::entry,
     .number = 1,
     .art = steam_entry001_art,
     .text = steam_entry001,
     .text_sha256 =
         "f608cb7ecdcb43a1adc2aa3da213e01ce7032dc9d52e98410893800ed2005b49"},
    {.kind = journal_kind::entry,
     .number = 2,
     .art = {},
     .text = steam_entry002,
     .text_sha256 =
         "96d71f074c422ea5a9b4aa76bfc3ad26a92634d982d22e8c4d39c0144eb03870"},
    {.kind = journal_kind::entry,
     .number = 3,
     .art = {},
     .text = steam_entry003,
     .text_sha256 =
         "341b2a60c68637d81b15210fbfa81894580abad1c1c869d18cb2d5af7698b261"},
    {.kind = journal_kind::entry,
     .number = 4,
     .art = {},
     .text = steam_entry004,
     .text_sha256 =
         "2a58099259b47742645128d4ece6a2c88cc6a146094979525007339893260468"},
    {.kind = journal_kind::entry,
     .number = 5,
     .art = {},
     .text = steam_entry005,
     .text_sha256 =
         "8a2bb0952d638750d91e75f0d69c18ae4543a8d7c432164d575abd1ca40d3324"},
    {.kind = journal_kind::entry,
     .number = 6,
     .art = {},
     .text = steam_entry006,
     .text_sha256 =
         "c04947000379da8407525e3eff07d1fd966f074a472d4e880c674bd0aa616bd4"},
    {.kind = journal_kind::entry,
     .number = 7,
     .art = steam_entry007_art,
     .text = steam_entry007,
     .text_sha256 =
         "6e3ab45d137c156b1b308bc7a9f2242f787261acc52790092bdcafc4f3f9ddca"},
    {.kind = journal_kind::entry,
     .number = 8,
     .art = {},
     .text = steam_entry008,
     .text_sha256 =
         "7b2c1bd01ff81974ec84e1a3271696bce5425b6b80d95660ecbbf1b9d59a5607"},
    {.kind = journal_kind::entry,
     .number = 9,
     .art = {},
     .text = steam_entry009,
     .text_sha256 =
         "c274c142a55e9c48c15393d1a8bd924592d90b15015a92f59aa087b80a6b2df9"},
    {.kind = journal_kind::entry,
     .number = 10,
     .art = {},
     .text = steam_entry010,
     .text_sha256 =
         "ffcb491f39216a635ace96a3142c469d16ae0538cff2bc1287295e1a36f358f8"},
    {.kind = journal_kind::entry,
     .number = 11,
     .art = {},
     .text = steam_entry011,
     .text_sha256 =
         "5280fbe6c318e41ecac6b4f7e0430ee1fc90bcb918fdd732c3d0b9479d75708d"},
    {.kind = journal_kind::entry,
     .number = 12,
     .art = {},
     .text = steam_entry012,
     .text_sha256 =
         "c794b5812b6c129f85d730c40b88e6af775ef10dd52e63e772095e2571321249"},
    {.kind = journal_kind::entry,
     .number = 13,
     .art = {},
     .text = steam_entry013,
     .text_sha256 =
         "592f69488ecc55855486dace03222f60ad1c340bdb3465baa6540e7fbeae5cdb"},
    {.kind = journal_kind::entry,
     .number = 14,
     .art = {},
     .text = steam_entry014,
     .text_sha256 =
         "2c7e63fc04167055bb50b7e27467c3689f32eaefc11a8f71ea59adba8e0af86f"},
    {.kind = journal_kind::entry,
     .number = 15,
     .art = {},
     .text = steam_entry015,
     .text_sha256 =
         "4f473c910089b8406e4b62994110a4a2137bc0bcbed7a0059168c686268e7502"},
    {.kind = journal_kind::entry,
     .number = 16,
     .art = {},
     .text = steam_entry016,
     .text_sha256 =
         "1c5eeae3f2c140eb9a054d3b3a1589484697d69ad2e51ba34488a5d52c4b5042"},
    {.kind = journal_kind::entry,
     .number = 17,
     .art = {},
     .text = steam_entry017,
     .text_sha256 =
         "6ae1d775ef0e3db31edd52538cb93fe4033b0e519638d7519bb2007ed536c61f"},
    {.kind = journal_kind::entry,
     .number = 18,
     .art = {},
     .text = steam_entry018,
     .text_sha256 =
         "29f0205d8f7268c8c92008eb9d9a5aa9e0490a27ddd8bfd7aa155a42d761efc4"},
    {.kind = journal_kind::entry,
     .number = 19,
     .art = steam_entry019_art,
     .text = steam_entry019,
     .text_sha256 =
         "67b24b647a4e9143bcd2a81eeabdaa16d6b7809021b12ee13b38c71510ac4b0f"},
    {.kind = journal_kind::entry,
     .number = 20,
     .art = steam_entry020_art,
     .text = steam_entry020,
     .text_sha256 =
         "a50638c380a1b2cecded24c0990974c7a2ae3f552b0f195c879b495b5898e030"},
    {.kind = journal_kind::entry,
     .number = 21,
     .art = {},
     .text = steam_entry021,
     .text_sha256 =
         "e1df739e1480df8da12ef13a7c9239fe7a0b5d0099901ad3d4758fac8386eddf"},
    {.kind = journal_kind::entry,
     .number = 22,
     .art = {},
     .text = steam_entry022,
     .text_sha256 =
         "dba58627ef3a5354af064d533229a5caf6d05d98592638bc35495a025ffb0f38"},
    {.kind = journal_kind::entry,
     .number = 23,
     .art = {},
     .text = steam_entry023,
     .text_sha256 =
         "e191b1d574ce4eb0bf3e11bd265fe92fb8170acb4125ef5bb1df2b917dc99eec"},
    {.kind = journal_kind::entry,
     .number = 24,
     .art = {},
     .text = steam_entry024,
     .text_sha256 =
         "9182bf77fea8909ce7d56a35f3a1789dbae31f0361e1707c48c1d458177efb13"},
    {.kind = journal_kind::entry,
     .number = 25,
     .art = {},
     .text = steam_entry025,
     .text_sha256 =
         "999f3fbce784deb2f93a2644b0180335f356d4a9bd1b7687373324aa3480c5c9"},
    {.kind = journal_kind::entry,
     .number = 26,
     .art = {},
     .text = steam_entry026,
     .text_sha256 =
         "5a10d4f15c40308ad642da7e6ea1cfb3f869eb3c18bdf999de766791c8ee8288"},
    {.kind = journal_kind::entry,
     .number = 27,
     .art = {},
     .text = steam_entry027,
     .text_sha256 =
         "e20cc216cc327a28232a3ecec1e1f0af662e95fe55ad0b9d7cbe8d47471cd477"},
    {.kind = journal_kind::entry,
     .number = 28,
     .art = {},
     .text = steam_entry028,
     .text_sha256 =
         "d82fb9cfce7340f2cf265d5a40ccabfb1d6dad68528c7aef660edd9f7e56f956"},
    {.kind = journal_kind::entry,
     .number = 29,
     .art = {},
     .text = steam_entry029,
     .text_sha256 =
         "7f5862276480ca42ab09c05894f2762872a79a1d1d641e8cbf23e7b35695a190"},
    {.kind = journal_kind::entry,
     .number = 30,
     .art = {},
     .text = steam_entry030,
     .text_sha256 =
         "8be7db69f50450c59df7825e4540303d15fec70ce45d7ec20399e101fc28e5ac"},
    {.kind = journal_kind::entry,
     .number = 31,
     .art = {},
     .text = steam_entry031,
     .text_sha256 =
         "45e8f14460b4ef08ffb86d7251618ac41303d26c342f56b9b7c97975914d870d"},
    {.kind = journal_kind::entry,
     .number = 32,
     .art = {},
     .text = steam_entry032,
     .text_sha256 =
         "01f541452d69f8eb8d0866b630e8185b3fde3725e189f32e5ad22eceb55557d2"},
    {.kind = journal_kind::entry,
     .number = 33,
     .art = {},
     .text = steam_entry033,
     .text_sha256 =
         "3664c3aa15aa7d423cb8e6d98b58592f28138760dc0a3cf53aa3d3f6e1b41f45"},
    {.kind = journal_kind::entry,
     .number = 34,
     .art = {},
     .text = steam_entry034,
     .text_sha256 =
         "aa42675a20cd0fc50167a2cee2755ad3e95c9605a452de40b7c715cb69b9a8e8"},
    {.kind = journal_kind::entry,
     .number = 35,
     .art = {},
     .text = steam_entry035,
     .text_sha256 =
         "07147eaf2ade51b8592ef0286745ad7a399afafe36863f076806a893f2cc7c70"},
    {.kind = journal_kind::entry,
     .number = 36,
     .art = {},
     .text = steam_entry036,
     .text_sha256 =
         "4cac4b60d51d68ff4845ba0d57e2d6903d786fca447150e2d25255b46cb3e664"},
    {.kind = journal_kind::entry,
     .number = 37,
     .art = {},
     .text = steam_entry037,
     .text_sha256 =
         "1874cb8ea412d0ad5a2c808aa1f7d82d3bedee528f0f6ef09ff5bb9b7d717640"},
    {.kind = journal_kind::entry,
     .number = 38,
     .art = {},
     .text = steam_entry038,
     .text_sha256 =
         "7ab80e88c00df3e6edb85899897b9bcab74e6cb8d346a8a564a7c6947aef7ea3"},
    {.kind = journal_kind::entry,
     .number = 39,
     .art = steam_entry039_art,
     .text = steam_entry039,
     .text_sha256 =
         "52aceff1650a1f16af089ed98eab8e0bd0beea2d54e5abc4a2756be99fb2debd"},
    {.kind = journal_kind::entry,
     .number = 40,
     .art = {},
     .text = steam_entry040,
     .text_sha256 =
         "2b9f0f876c7bfc3bf5f42663dea714782f7bdb67044fbb57ab3c58575bab6c8f"},
    {.kind = journal_kind::entry,
     .number = 41,
     .art = {},
     .text = steam_entry041,
     .text_sha256 =
         "8d556caecda2e17b851c557b8c341e68df6dd2f240d91454496c793e6aa6cb6f"},
    {.kind = journal_kind::entry,
     .number = 42,
     .art = {},
     .text = steam_entry042,
     .text_sha256 =
         "24662b4fe9f9ecf1bdc2a368c1252faa1aceddc383ee428104a3f6fd204de946"},
    {.kind = journal_kind::entry,
     .number = 43,
     .art = {},
     .text = steam_entry043,
     .text_sha256 =
         "dfbd20376daa9d9c65c86aa442d0d06175ae3583bc140949463fd9a45171f60f"},
    {.kind = journal_kind::entry,
     .number = 44,
     .art = {},
     .text = steam_entry044,
     .text_sha256 =
         "d71d820e88a045c30718e012ed5e34a1db702a7f0d1539570330f0a81d2e8ba4"},
    {.kind = journal_kind::entry,
     .number = 45,
     .art = {},
     .text = steam_entry045,
     .text_sha256 =
         "287c6921513f7191970ad4034bf008ab78bef04cf9238887bb38e6361a46d16c"},
    {.kind = journal_kind::entry,
     .number = 46,
     .art = {},
     .text = steam_entry046,
     .text_sha256 =
         "790020980cfe72b9018a00941b0b11b595a6e090e323490e4812b8cb0f09af1c"},
    {.kind = journal_kind::entry,
     .number = 47,
     .art = {},
     .text = steam_entry047,
     .text_sha256 =
         "85acf0d6de0ea84e4530136bc147f26e3b93554012e8d0a1792d1aa9d9e48d3c"},
    {.kind = journal_kind::entry,
     .number = 48,
     .art = {},
     .text = steam_entry048,
     .text_sha256 =
         "cebe177e97cfbd769d73e62ec8e15a8d8f2bc4b82e143e3bf8fa1cc38ff0ce83"},
    {.kind = journal_kind::entry,
     .number = 49,
     .art = {},
     .text = steam_entry049,
     .text_sha256 =
         "8f6b033b260f6732d2684a10a7d31f0e121fc753331f88690ee27a5cb9569de6"},
    {.kind = journal_kind::entry,
     .number = 50,
     .art = {},
     .text = steam_entry050,
     .text_sha256 =
         "0f45b525ef4c0630f19f342bb7aa10ad0aabba8456d40a73f79b5c32717431f3"},
    {.kind = journal_kind::entry,
     .number = 51,
     .art = {},
     .text = steam_entry051,
     .text_sha256 =
         "35db3a9fd1b170a945f9dc70a18d2019d4edd448693bfd9405df7377570a1212"},
    {.kind = journal_kind::entry,
     .number = 52,
     .art = {},
     .text = steam_entry052,
     .text_sha256 =
         "1dec1d1cc4f68702aad0b8fec751430fb466503a76b8542405db28af8f0a08bf"},
    {.kind = journal_kind::entry,
     .number = 53,
     .art = {},
     .text = steam_entry053,
     .text_sha256 =
         "edf69dc6409d51d75c5e71a60f26d2174a0e920c4cda079b25ef02671066f0c6"},
    {.kind = journal_kind::entry,
     .number = 54,
     .art = {},
     .text = steam_entry054,
     .text_sha256 =
         "84c07dae29202fbcb37c0e985974db0e6cfe1bc39193b4cbe4a22836c9d10884"},
    {.kind = journal_kind::entry,
     .number = 55,
     .art = {},
     .text = steam_entry055,
     .text_sha256 =
         "94638b42c07ce3b5dd1e53527551d3d8c31010a872f7872c68d9914bcb07bc2a"},
    {.kind = journal_kind::entry,
     .number = 56,
     .art = {},
     .text = steam_entry056,
     .text_sha256 =
         "22e5a52828a89ceede3681a02d8fda3a41129c05601babc889448804b6d6ff11"},
    {.kind = journal_kind::entry,
     .number = 57,
     .art = {},
     .text = steam_entry057,
     .text_sha256 =
         "acee2735311f05e595fca90770ef63386d74dca4387b6aea963b074dbf00dc22"},
    {.kind = journal_kind::entry,
     .number = 58,
     .art = steam_entry058_art,
     .text = steam_entry058,
     .text_sha256 =
         "9712fe3ca58b8038e663bed1a3ab25bd0eee058831360a5c46968558b3d02b8f"},
    {.kind = journal_kind::entry,
     .number = 59,
     .art = {},
     .text = steam_entry059,
     .text_sha256 =
         "0fa0c7a02ba528973fc40457a129e959008fb51cd35c49eaac46c5cd6c42ca9f"},
    {.kind = journal_kind::entry,
     .number = 60,
     .art = {},
     .text = steam_entry060,
     .text_sha256 =
         "a704898af5f9883960c935db52379db8b74f6bcaef9ca9cd00fa1b1c9f04a937"},
    {.kind = journal_kind::entry,
     .number = 61,
     .art = steam_entry061_art,
     .text = steam_entry061,
     .text_sha256 =
         "8738968091e19bd9dc2efa01cb23e03e20d68f2d8c52a070898a525c0c00c14e"},
    {.kind = journal_kind::entry,
     .number = 62,
     .art = {},
     .text = steam_entry062,
     .text_sha256 =
         "442ab4e5df4039ec536397d912b1d774523d0b0e8fe5b39868720cae23a6506e"},
}};

constexpr std::array<journal_entry_fact, 62> gateway_gog_entries{{
    {.kind = journal_kind::entry,
     .number = 1,
     .fragments = gog_entry001,
     .art = gog_entry001_art},
    {.kind = journal_kind::entry, .number = 2, .fragments = gog_entry002},
    {.kind = journal_kind::entry, .number = 3, .fragments = gog_entry003},
    {.kind = journal_kind::entry, .number = 4, .fragments = gog_entry004},
    {.kind = journal_kind::entry, .number = 5, .fragments = gog_entry005},
    {.kind = journal_kind::entry, .number = 6, .fragments = gog_entry006},
    {.kind = journal_kind::entry,
     .number = 7,
     .fragments = gog_entry007,
     .art = gog_entry007_art},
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
    {.kind = journal_kind::entry,
     .number = 19,
     .fragments = gog_entry019,
     .art = gog_entry019_art},
    {.kind = journal_kind::entry,
     .number = 20,
     .fragments = gog_entry020,
     .art = gog_entry020_art},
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
    {.kind = journal_kind::entry,
     .number = 39,
     .fragments = gog_entry039,
     .art = gog_entry039_art},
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
    {.kind = journal_kind::entry,
     .number = 58,
     .fragments = gog_entry058,
     .art = gog_entry058_art},
    {.kind = journal_kind::entry, .number = 59, .fragments = gog_entry059},
    {.kind = journal_kind::entry, .number = 60, .fragments = gog_entry060},
    {.kind = journal_kind::entry,
     .number = 61,
     .fragments = gog_entry061,
     .art = gog_entry061_art},
    {.kind = journal_kind::entry, .number = 62, .fragments = gog_entry062},
}};

}  // namespace amberfolio::host::journal_rows
