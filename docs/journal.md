# The journal

*How a player's own Adventurer's Journal becomes text and pictures this
emulator can show, and what is deliberately not here. M5-E3, issue #174;
PLAN.md §5 item 2.*

This document is the half underneath the reader: locating each entry's
scan inside the player's own PDF, decoding it, reading it once with an
OCR engine — or, for an edition typeset as text, reading the text out of
the document with no engine at all (§3a, §3b) — reducing the entries that are
drawings (§11), and keeping all of it on the player's machine. The reader itself is M5-E4 (#175), a seam
(`docs/seams.md` §10); §9 is where the two halves meet.

**Nothing from a journal is in this repository, ever**: no page, image,
word of text, or fixture that resembles one. Facts *about* a document are
fine: a fingerprint, a page number, a byte offset, an image's width. It
is CONTRIBUTING.md's rule for the game binary.

## 1. The pieces

| Piece | Where | What it does |
|---|---|---|
| The document gate | `core/.../machine/document.h` | Fingerprints a document the player holds and gates a seam on it (#171). A gate is over bytes; it never looks inside. |
| The fact table | `hosts/common/.../journal_facts.h` | Per edition, per entry, per piece of it: the page, the stream's offset and length, the image's shape, the rectangle that is that piece (§3). |
| The extractor | `hosts/common/.../journal_extract.h` | Follows an offset, inflates the stream, undoes the predictor, expands samples to gray, crops the region. |
| The reducer | `hosts/common/.../journal_picture.h` | Reduces a printed drawing, once, to four tones and the box the reader draws in (§11). |
| The engine | `hosts/common/.../journal_ocr.h` | One virtual call. The desktop runs the player's own Tesseract; the browser drives tesseract.js. |
| The text route | `hosts/common/.../journal_text.h` | For an edition typeset as text: follows each page's content stream and its font's `/ToUnicode` map by offset, reads the runs inside an item's boxes, and checks the result against the item's digest (§3a). No engine. |
| The store | `hosts/common/.../journal_store.h` | Section and number to text, with what the engine read and what a person corrected kept apart. |
| The reader | `core/.../machine/journal_reader.cpp`, `seam_journal.cpp`, `seam_dark_queen_journal.cpp`, `seam_tithe_journal.cpp` | What a page holds and what a key does to it, for every program; and the seam that shows it in the game (§9), for the programs of one engine, for The Dark Queen of Krynn and for The Candle Tithe. |

The first seven are the ingestion and run once. `journal_ingest.h` is the
order they go in. `journal_probe.h` and `journal_text_probe.h` are the
synthetic documents all of it is tested against.

## 2. Running it

On the desktop:

```sh
amberfolio <dir> <program.exe> --journal ~/Documents/journal.pdf
amberfolio <dir> <program.exe> --journal J.pdf --journal-store ./journal.txt
amberfolio <dir> <program.exe> --journal J.pdf --journal-ocr /opt/bin/tesseract
amberfolio <dir> <program.exe> --journal J.pdf --journal-ocr none
```

- `--journal` presents the document the way `--document` does, so a
  journal-gated seam arms, then reads inside it. An edition typeset as
  text (§3a) or with a scanner's text layer (§3b) needs no engine: the host says `journal text read from the
  document itself - no OCR engine needed` and looks for none.
- The store goes to the file of the game the edition is the journal of,
  `journal-pool.txt`, `journal-curse.txt`, `journal-blades.txt`,
  `journal-pools.txt`, `journal-champions.txt`, `journal-knights.txt`,
  `journal-queen.txt`, `journal-gateway.txt` or `journal-treasures.txt`, under the per-user data directory (SDL's `SDL_GetPrefPath`);
  `--journal-store` says otherwise (§6).
- An ingestion that goes wrong is one printed sentence; the run continues.
- In a browser: the dev page's **read your own journal** file input. Both
  hosts print `journal_trouble_name()`.
- `--seam journal` (or the page's checkbox) turns the reader on; the store
  is read at the start of every such run, so an ingestion is done once:

```sh
amberfolio <dir> <program.exe> --seam journal
```

## 3. Adding an edition

Eighteen editions are in the table:

| edition | fingerprint | its words are | pieces | pictures |
| --- | --- | --- | --- | --- |
| Pool of Radiance, the GOG release's (#214) | `67cbfc0c…c737c` | scans, `/DCTDecode` (§4a), read by an engine | 58 entries in 75 pieces; 99 items in 117 | 14 on 12 entries |
| Pool of Radiance, the Steam release's (#398) | `a31368c3…4ac1ee` | text, read out of the document (§3a) | 99 items in 115 pieces | 14 on the same 12 entries |
| Curse of the Azure Bonds, the Steam release's (#555) | `68bd9d47…fec8031` | text, read out of the document (§3a) | 121 items in 141 pieces | 9 on 9 entries |
| Curse of the Azure Bonds, the GOG release's (#585) | `7c918ead…d8529bb` | scans, `/DCTDecode` (§4a), read by an engine | 121 items in 255 pieces | 9 on the same 9 entries |
| Secret of the Silver Blades, the Steam release's (#609) | `153190ec…d9e66c3` | text, read out of the document (§3a) | 72 items in 86 pieces | 19 on 19 entries |
| Secret of the Silver Blades, the GOG release's (#633) | `f26c9062…a9a48a74` | scans, `/DCTDecode` (§4a), read by an engine | 72 items in 220 pieces | 19 on the same 19 entries |
| Pools of Darkness, the Steam release's | `3e628656…7ba70e` | text, read out of the document (§3a) | 99 items in 117 pieces | 6 on 6 entries |
| Pools of Darkness, the GOG release's (#692) | `6677dc33…32f2e8` | scans, `/DCTDecode` (§4a), read by an engine | 99 items in 321 pieces | 6 on the same 6 entries |
| Champions of Krynn, the Steam release's | `02ab0d5c…a5db20` | a scanner's text layer, read out of the document (§3b) | 145 items in 295 pieces | 12 on 9 entries |
| Champions of Krynn, the GOG release's | `d67a6ebe…aa9626` | the same | the same | the same |
| Death Knights of Krynn, the Steam release's | `e1d6f873…8c4558` | a scanner's text layer (§3b) | 65 items in 213 pieces | 2 on 2 entries |
| Death Knights of Krynn, the GOG release's | `3c61c623…245b8a` | the same | the same | the same |
| The Dark Queen of Krynn, the Steam release's | `410a89b7…b9088e` | a scanner's text layer (§3b) | 67 items in 210 pieces | 4 on 4 entries |
| The Dark Queen of Krynn, the GOG release's | `7b67f41b…cd46c18` | the same | the same | the same |
| Gateway to the Savage Frontier, the Steam release's | `3b6dca71…1d1ddf` | text, read out of the document (§3a) | 62 items in 149 pieces | 7 on 7 entries |
| Gateway to the Savage Frontier, the GOG release's | `1e3588f7…49ab41` | scans, enlarged here and read by an engine (§3c) | 62 items in 314 pieces | 7 on the same 7 entries |
| Treasures of the Savage Frontier, the Steam release's | `2108bbfd…e259f8` | a scanner's text layer (§3b) | 83 items in 282 pieces | 6 on 4 entries |
| Treasures of the Savage Frontier, the GOG release's | `0d220f6f…f283bd` | scans, enlarged here and read by an engine (§3c) | 83 items in 494 pieces | 6 on the same 4 entries |

Curse's journal has two numbered sections, fifty-nine entries and
sixty-two tavern tales. Its two editions have the same 121 items by the
same numbers and the same nine pictures on the same nine entries, which
the suite checks row for row.

Secret of the Silver Blades' journal has one numbered section,
seventy-two entries, in a booklet of thirty-three pages that is the
game's rules as well, with the entries on nine of them. Its two editions
have the same seventy-two entries and the same nineteen pictures on the
same nineteen entries, which the suite checks row for row: the Steam
release's typesets the booklet as text, and the GOG release's is the
printed booklet scanned.

Pools of Darkness' journal has one numbered section too, in a booklet of
thirty-three pages that is the game's rules as well, with the entries on
eleven of them. Its headings run from 1 to 100 and **the document has no
entry 13**, so there are ninety-nine; the suite holds the gap. Its two
editions have the same ninety-nine entries and the same six pictures on
the same six entries, which the suite checks row for row.

Pool of Radiance's two have the same ninety-nine items by the same
numbers — 58 entries, 23 tales, 18 proclamations — which the suite
checks, because the game cites an item by section and number. In its GOG
edition six of the 18
boundaries between an entry's pieces are paragraph breaks rather than
continuations (§5); the Steam edition measures that itself (§3a).

**The three Krynn games' booklets** are thirty-two scans each, the
game's rules and its journal in one. Champions of Krynn's has eighty-eight
entries and fifty-seven tavern tales, on pages 15 to 26. Death Knights of
Krynn's has sixty-five entries, 1 to 66 with **no entry 13**, on pages 19
to 28, and The Dark Queen of Krynn's sixty-seven, 1 to 68 with no entry 13
either, on pages 18 to 26; neither has another numbered section.

**The two Savage Frontier games' journals** have one numbered section each
and no gap: Gateway's entries 1 to 62, Treasures' 1 to 83. The two stores
sell different documents of each. Treasures' two are one booklet scanned
twice, line for line the same. Gateway's Steam document is the booklet
typeset again, and the wording is not quite the print's: twelve entries
differ from the GOG scans by a mark, a letter or a paragraph, 3, 4, 6, 11,
25, 27, 31, 33, 37, 48, 55 and 61, and each edition is read as it is
printed. One of them is a name: entry 48 is signed Selarn in print and
Selam in the typeset text.

The rest of this section is a **scanned** edition's row; §3a is a text
edition's, §3b a scanner's text layer's, and §3c a scan's that this build
enlarges.

An edition is data in two places:

1. **The gate**, `core/src/machine/document.cpp`: the SHA-256 of the
   whole file, a name a player would recognize, `document_kind::journal`.
2. **The insides**, `hosts/common/src/journal_facts.cpp`: the same
   fingerprint and one `journal_entry_fact` per item: its section
   (`journal_kind`), the number the game uses for it, and its
   `journal_fragment`s, each with the page, the byte offset of the
   stream's first data byte, its `/Length`, the image's `/Width`,
   `/Height`, `/BitsPerComponent`, component count, filter,
   `/DecodeParms /Predictor`, whether it is `/Decode [1 0]`, the
   rectangle of that image which is that piece, and whether that piece
   opens a paragraph (step 7 below). Pictures are a second span, `art`
   (§11.1). Three editions' rows, Secret of the Silver Blades' GOG
   journal's and Pools of Darkness' two, are in
   `journal_facts_secret_gog.cpp`, `journal_facts_pools_steam.cpp` and
   `journal_facts_pools_gog.cpp` beside it, and the Krynn games' in
   `journal_facts_champions.cpp`, `journal_facts_knights.cpp` and
   `journal_facts_queen.cpp`, and the Savage Frontier games' in
   `journal_facts_gateway.cpp` and `journal_facts_treasures.cpp`, because
   with them `journal_facts.cpp` would be over the content guard's 256 KiB cap;
   the table names them through those units' headers.

CI checks the two against each other, and every row's shape: region
inside its image, no two rows for one *(section, number)*, pieces in
reading order, no entry mixing a decoded filter with a carried one, and
a filter this build can carry at all. `--journal` on a document whose
edition is not in the table prints its fingerprint, which is the first
half of the row to write.

**Sections** (#218). Three numbered sections, each from its own base:
journal entries 1–58, tavern tales 1–23, proclamations in Roman numerals
59–214 with gaps. `machine::journal_kind` is the other half of every key:
the fact table's row, the store's record, the citation, the word the
reader draws. It lives in core because the recognizer decides it;
`journal_facts.h` re-exports it. `journal_open` carries one
`std::uint32_t`; a citation packs as `kind << 16 | number`
(`journal_open_argument`). Proclamations are stored as the numeral's
*value*. Store format version 2 added the kind word; a version 1 store is
read as journal entries and written back as the current version.

**An entry is a list of pieces.** Entries are set two columns to a page
and two pages to a scan, and they flow out of a column and, for four of
the 58, onto the facing page. Sixteen are in more than one piece.
`journal_entry_fact` carries a span of `journal_fragment` in reading
order, and what an engine reads is joined in that order — with one
newline, unless the piece's `begins_paragraph` says the boundary is a
paragraph break and not a continuation (§5).

**Measuring an edition's rectangles.** The tooling stays out of the
repository: it reads a document this project may never carry. The method:

1. **Scan geometry.** Column bands are the blank vertical bands wide
   enough to be gutters; the body's bottom is above the footer rule.
2. **Headings.** Entries open with one long phrase in a display face at
   the column margin: correlate one instance of its bitmap down each
   column. Rejected: gap and line-width rules, because a paragraph's last
   line is short and starts at the margin like a heading. Tales and
   proclamations are set in the body face: cut each column into lines and
   ask an OCR engine what each line opens with. Read a heading's number
   again on its own with a whitelist of the letters it can contain;
   without that `LXXVIII` comes back `LXXVIIT`.
3. **An entry runs from its heading to the next one**, across columns
   and scans — **but never across matter set outside the column grid**,
   and three pages of this edition carry some. A walk down the columns
   steps straight over it and hands it to whichever item ends beside it,
   which a reader then shows as that item's own words.
   - *Above the grid*, on the one page where a section begins: a display
     heading and a paragraph the width of the page, with a printed rule
     under them. The first item of the section stops at the foot of its
     own column and the next column begins below the rule, not at the
     head of the scan (#344).
   - *Below the grid*, on two pages: a legend belonging to no numbered
     item, and a drawing the width of a printed page, each under a rule
     of its own. Both columns end above that rule rather than at the foot
     of the scan (#357). This is the harder of the two to see, because
     the columns still end level with each other; find it by looking for
     a rule or a page-wide block low on a page and reading what the
     entries above it come back with.
4. **Check the numbering.** Entries are a counted chain: check it against
   the printed number on every scan; the last must land on 58. Tales and
   proclamations are read: they must ascend in reading order, and every
   rectangle must come back beginning with its own heading. Ascending
   order catches a swash `CIX` read as `CLIX`; settle by eye.
5. **Drop a piece with no ink in it**.
6. **Pictures** are found and measured by §11.1's rule.
7. **Mark the boundaries that are paragraph breaks** (#361). A boundary
   is a continuation by default, and this edition's six exceptions are
   ink rather than judgement: a paragraph opens with an indent, so
   compare the first line of the resuming piece with that piece's own
   left margin. Twelve of the eighteen start within two samples of it;
   six start 18 to 22 right of it. Nothing lands between, which is what
   makes the rule a measurement. Set `begins_paragraph` on the six.

**Curse's GOG edition** (#585) is the same job, and its scans change
three of the steps. It is seventeen pages, every one `/DCTDecode` RGB:
fifteen two-page spreads of 1650 by 1275 samples, and a first and a last
page with no item on them. The items are on twelve of the spreads.

- **Headings are found by their ink** (step 2). They are printed in blue
  and the body in black, so a heading is a line band whose ink is blue;
  no template and no engine is asked. The chain that comes out is 59 and
  62, and every heading an engine reads back has the chain's number.
- **A heading is a piece of its own.** Every item but entry 1 opens with
  a printed checkbox, the ornament §3a drops as a font. A rectangle
  cannot leave it out of a column, since the body starts at the same
  margin, so an item's first piece is its heading's line, from right of
  the checkbox to the end of the heading's ink, and the body under it is
  the next piece and opens a paragraph. 121 items are 255 pieces: 121
  headings and 134 pieces of body. Six entries are a heading and a
  picture and nothing else.
- **A piece hugs its own ink**, four samples around it and never past
  the middle of the gap to its neighbour. The scans are askew by as much
  as a degree, so a column band measured at the head of a page clips
  type at its foot. The bands are cut at samples 438 and 1258, in the
  gutter between a printed page's two columns on every spread.
- **Matter outside the grid** (step 3): the introduction's title above
  entry 1 and the page facing it; each section's title and
  introduction; the rule drawn on from the headings of entries 52 and
  59; and a drawing between the columns of scan 15, with a rule above
  and below it and a caption, which belongs to no tale. Six tales are
  set narrower beside it, and tale 51 is cut where its margin moves,
  because the rule over the drawing is level with its second line.
- **Two maps span both columns of a printed page**, as in the Steam
  edition (§3a): entry 51 is carried on at the top of both columns above
  entry 52's heading, and above entry 59's the first column's top is the
  end of entry 57 and the second's is entry 58 whole.
- **The boundaries** (step 7): nineteen pieces carry a body on. The
  margin an indent is measured against is a line fitted through the left
  ends of the piece's lines, because of the skew. Sixteen first lines
  start within four samples of it and three start 28 to 30 right of it,
  in entries 1, 3 and 12.

**Secret of the Silver Blades' GOG edition** (#633) is the same job
again. It is thirty-three pages, every one `/DCTDecode` RGB: thirty-one
two-page spreads of 1650 by 1275 samples and a single first and last
page. The entries are on nine of the spreads, pages 16 to 24.

- **Headings are found by their ink** (step 2), red here and the body
  blue: a line band whose ink is nearly all red, a heading's height and
  opening with the printed checkbox is a heading. All seventy-two
  headings read back, with a whitelist, as the number the chain gives
  them.
- **A heading is a piece of its own, and so is its title.** Every
  entry's heading opens with the checkbox, and sixty-eight have a title
  under it in red capitals, set at the checkbox's margin. So the first
  piece is the heading's line from right of the checkbox, the title is
  the next piece and the body the one after, each opening a paragraph:
  72 headings, 68 titles and 80 pieces of body, 220 in all. Twelve
  entries are a heading, a title and a map.
- **A piece hugs its own ink**, as in Curse's. The bands are cut between
  samples 420 and 429 and between 1235 and 1247, in the gutter between
  a printed page's two columns, and either side of the spine's shadow.
- **The order is not the numbering** on page 19 (step 4): entry 33 opens
  at the foot of the first column and is carried on under entry 32's
  map at the head of the second, and entry 37 opens beside its picture
  under entry 35's map and is carried on under entry 36's map. A piece
  with no heading at its head is given to the entry the page says it
  carries on.
- **Matter outside the grid** (step 3): the section's title above entry
  1, and a rule across a printed page under which a map spans both
  columns, on both printed pages of page 21 and the right-hand one of
  page 24. The entry before is carried on at the top of both columns,
  above the rule.
- **Seven drawings are set in their entry's column** with its prose
  beside them. A body is cut where it comes level with a drawing, eight
  samples above it or less, and where it leaves it, so the prose beside
  a drawing is a piece of its own; entry 37's heading, title and prose
  are a frame of their own beside its picture.
- **The boundaries** (step 7): twenty pieces carry a body on. This
  edition sets its paragraphs apart rather than indenting them, so a
  break is read the way §3a reads Secret's Steam edition: by whether the
  word a piece opens with, and a space of seven samples, would have
  fitted on the line before it. The measure is the column's widest line
  on that page, 333 to 343 samples, or a frame's own. Three fit, with 30
  to 105 samples to spare, in entries 44, 50 and 53; seventeen are 2 to
  61 samples too wide. All twenty agree with the Steam edition's
  paragraphs.
- **Two maps are not rectangles** (§11.1): a heading and its title are
  set in the notch of each, so the rectangle of entry 38's map holds its
  own heading and title and entry 40's, and that of entry 45's its own
  and entry 47's. None of those eight text rectangles holds a sample of
  the map; no other text rectangle overlaps a picture.

**Pools of Darkness' GOG edition** (#692) is the same job once more:
thirty-three pages, every one `/DCTDecode` RGB, thirty-one of them
two-page spreads of 1650 by 1275 samples, and the entries on eleven,
pages 15 to 25.

- **Headings are found by their ink** (step 2), blue here and the body
  brown, with no checkbox before them. A thin stroke's edge samples are
  of neither colour, so a run of ink is judged by the average of its own.
- **A heading is a piece of its own, and so is its title**, which every
  entry has: 99 headings, 99 titles and 123 pieces of body, 321 in all.
  Four entries, 5, 23, 45 and 98, are a heading, a title and a map.
- **The columns are the page's and not the edition's**: page 17's spread
  is set right of the others, so each page's four margins are read off
  its own headings.
- **The order is the numbering**, down each column and on to the next.
- **Matter outside the grid** (step 3) is the section's title above
  entry 1 alone; no map spans two columns with a rule above it.
- **Entry 36's map is not a rectangle** (§11.1). It runs across both
  columns of a printed page, and entry 38 is set in its notch: a heading
  on two lines, and a body of four pieces, cut where its margin steps
  with the map's edge.
- **The boundaries** (step 7): twenty-eight pieces carry a body on. Each
  was found in the Steam edition's text by the words it opens with, and
  ten open a paragraph there, in entries 2, 7, 11, 19, 22, 68, 74, 90, 92
  and 95. The other eighteen carry on a sentence.

**What an engine makes of a heading depends on how it is handed the
page** (#585). The linked engine reads each rectangle on its own and
reads all 121 headings. An engine handed the whole spread segments the
page before it recognizes anything, and a heading set close above a
drawing can go into the drawing's region, where nothing is read: the
desktop's Tesseract run as a program reads no word where the headings
of entries 9, 39 and 55 are, and tesseract.js on the page none where
entry 39's and tale 14's are. The rectangle is right; the engine never
looked inside it. So both of those engines read **a piece the page's
reading kept nothing of again on its own**, the rectangle handed over
as one block the way the linked engine reads every piece (§5), and with
it each reads all 121 (§7). The program-driven engine also runs the
checkbox into the first letter of eight headings. Where a piece reads
nothing even so, the hosts differ: the page drops it and keeps the rest
of the item (`journal.mjs`), and the desktop's program-driven engine
fails the item (`hosts/sdl/src/tesseract_ocr.cpp`). On Secret of the
Silver Blades' GOG edition the program-driven engine reads something in
every piece and recognizes all 72 entries, with the checkbox read as a
character in front of eleven of the headings; the linked engine begins
all 72 with their own heading. tesseract.js on the page recognizes all
72 too (§7).

**A title of two words is a short answer and a right one** (#692). The
linked engine reads a piece as one block and, where that gives fewer than
sixteen characters, again with automatic segmentation, which is what a
caption over a picture needs. Entry 5's title in Pools of Darkness' GOG
edition is twelve characters, read whole the first time and not at all
the second, so the second answer is taken only where it is at least as
long as the first (`hosts/sdl/src/tesseract_linked_ocr.cpp`).

## 3a. An edition typeset as text (#398)

The Steam release's journal is the same text typeset again, with the
pictures placed as images. Its words are character codes in each page's
content stream, so an engine would be guessing at text that is sitting
right there: `journal_text.h` reads it instead, and no OCR engine is
downloaded, installed or asked. On the page, `af_web_journal_reads_own_text()`
says so right after `af_web_journal_ingest()`, and `ingestJournal()` never
calls the engine loader it was handed.

**The facts** (`journal_facts.h`): the edition carries `pages` — for each
page, its content stream's offset, `/Length`, decoded size and filter, and
its fonts' resource names with each one's `/ToUnicode` stream stated the
same way. An item carries `text` in place of `fragments`: in reading
order, a page and a box in **points of the page's own text space**, origin
bottom left. And a `text_sha256`: the digest of the UTF-8 this build
reads out of those boxes. Never the text.

**The rules** the route reads by, each a finding off the one edition
measured:

- A run belongs to a box when its **origin** is inside. Nothing reads a
  glyph's width. A run inside a box in a font the page's facts do not
  name, or with a code its map does not, is `text_unreadable`.
- Runs on one baseline are a line; lines read top to bottom.
- A typesetter's **discretionary hyphen** is drawn as a run of its own
  at the line's end: dropped, and the word joined. A hyphen inside a run
  is the writer's and kept, so a compound broken at its hyphen joins with
  the hyphen in it. The edition has fifty discretionary hyphens in its
  items and four writer's hyphens at a line's end — two compounds, and
  two words hyphenated by hand, which therefore keep a hyphen the way
  they were printed.
- **A paragraph opens with an indent**: a line starting more than three
  points right of its box's left edge, which is the column's margin. Its
  paragraphs indent 8.5 points and every other line sits within a point
  of the margin. A fragment boundary is a continuation unless the next
  line is indented, so `begins_paragraph` is measured, not tabled.
- Lines join with a space unless the line before ended in one or in a
  hyphen; runs of spaces become one; **one line per paragraph**, blank
  lines between, so the reader's reflow (#316) has nothing to guess.
- A **Cyrillic letter drawn as a Latin one** is the Latin one. This
  edition's font maps five glyphs to Cyrillic twins (`Т`, `а`, `с`, `е`,
  `р`); the reader draws sixty-four glyphs and would otherwise draw a
  substitute where the page has a `T`. Curse's italic face adds two that
  are twins only in a cursive hand: U+0438 is a `u` and U+043F an `n`.
- A font the facts call an **ornament** is dropped wherever it is
  (`journal_text_font::ornament`, #555). Curse's headings open with a
  dingbat its map reads as a letter, set at the column's margin like the
  text, so no box can leave it out.
- A font the facts call **composite** is read two bytes to a code, high
  byte first (`journal_text_font::two_byte`, #609). Secret of the Silver
  Blades' edition sets its body in one face under two resources, a
  simple font and a composite one, line by line. A font's map keeps
  codes below 256, which is every code that composite font uses; a
  higher code, or a run that is not pairs, is `text_unreadable`.
- **An edition may set its paragraphs apart instead of indenting them**
  (`journal_edition::paragraph_gap`, #609): a line more than that many
  points below the line before it in its box opens a paragraph. Zero,
  which is every other edition's, means indents alone. Secret's is 13:
  inside a piece its baselines are 11 or 11.5 points apart within a
  paragraph and 13.83 to 17.17 where one opens, and nothing lands
  between.
- **Where paragraphs are set apart, a boundary's break is tabled**
  (`journal_text_fragment::begins_paragraph`, #609), because the space
  that sets a paragraph apart is not there at the head of a column. It
  is the scans' flag (§3) on a text piece; how it is measured is under
  Secret's edition below.

Then the digest: an item a byte different is `text_mismatch` and nothing
is kept for it. That is also what makes the two hosts agree: the store
the desktop and the module make of the real document have the same
`journal_store::fingerprint()`.

**Measuring an edition's boxes.** The tooling stays out of the
repository, as in §3. The method: place every run by its origin; cut the
page into its four column bands by the column margins; find each item's
heading — `Journal Entry N:`, `Proclamation` and a numeral, `Tale N:`,
the whole of a line or its start; run an item from its heading to the
next, **stopping at matter outside the grid** (a section's title and
introduction, the map legend's note under entry 6, the atlas's map titles,
each in another size or font); and set a box's top and bottom at the
midpoints to the nearest line outside it, then check that no line of
anything else is inside. Take each item's digest from what this build
reads, and check the count, the numbering and that every item begins with
its own heading. Pictures are §11.1's rule, with one difference: an image
is already cut out, so its rectangle is the part of it the page's clip
shows.

**Curse's edition** (#555) is set the same way, four column bands at
28.35, 211.2, 416.7 and 599.5 points, with two differences a measurement
has to know. Three tales are set narrower beside a drawing that belongs
to none of them, so a run is cut into two boxes where the margin moves
(a box's left edge is the margin its indents are read against). And two
maps span both columns of a printed page under their own entry's
heading, with the entry before carried on at the top of both columns, so
reading order there is the first column's top, the second column's top,
then the heading: a walk down one column and then the next gives the
second column's top to the entry under the map. Its matter outside the
grid is the introduction and its printed notes, set in another face, the
two sections' titles and introductions, and the last page.

**Secret of the Silver Blades' edition** (#609) has its entries on pages
16 to 24, four column bands at 28.35, 211.18, 416.69 and 599.53 points,
and a measurement has to know four things about it.

- **Headings are `Journal Entry N` after a dingbat**, and most have a
  title under them in capitals of two sizes, which are runs of two sizes
  on one baseline and read as one line.
- **A piece with no heading at its head carries an item on**, and which
  item is read off the page: fourteen pieces, each at the head of the
  next column but three, which are under a map set at the head of the
  column or across the page (entries 33, 37 and 50). Thirteen entries are
  in more than one piece and entry 44 is in three.
- **Four frames are set at margins of their own**, 27.64, 210.83, 519.69
  and 640.63 points, beside or under a picture. A box's left edge is its
  own frame's margin, so no line in it reads as indented.
- **Which boundaries are paragraph breaks is ink.** A line is broken
  where the next word does not fit, so a piece carries its paragraph on
  unless the word it opens with would have fitted on the line before it.
  The column's measure is 165.83 points, which is the widest line of the
  nine pages and what the page's margins leave. At four of the fourteen
  boundaries the word fits with 16 to 103 points to spare, in entries
  44, 50, 53 and 55; at the other ten it is 5 to 35 points too wide.
  Nothing lands between. For a frame set narrower the measure is that
  frame's own widest line.

Its matter outside the grid is the section's title above entry 1 and the
folios. Three of its words are hyphenated by hand at a line's end with
the line's own space after the hyphen, in entries 39, 53 and 55, and
read with both, as they are set.

**Pools of Darkness' edition** has its entries on pages 15 to 25, on the
same four column margins as Secret's, and asks nothing new of the route:
one face under a simple font and a composite one, no ornament, and
paragraphs set apart, 12.1 points between the baselines inside one and
14.0 or more where one opens (`paragraph_gap` is 13).

- **Which boundaries are paragraph breaks is in the codes.** This
  document keeps the space a line was broken at: a line of the body that
  carries its paragraph on ends in a space or a hyphen, and the last line
  of a paragraph in neither, with no exception on the eleven pages. Of
  the sixteen boundaries at the head of a column eleven are breaks and
  five carry on. Secret's rule, whether the next word would have fitted,
  does not serve here: the lines are broken by hand in places, and at one
  boundary (entry 32's) the word fits and the paragraph carries on.
- **Entry 38 is set around entry 36's map** at three margins, 234.07,
  280.84 and the column's own, so it is three boxes, each with its own
  left edge and none a break.
- One word, in entry 57, is hyphenated by hand at a line's end and keeps
  its hyphen.

Its matter outside the grid is the section's title above entry 1 and the
folios.

**Gateway to the Savage Frontier's edition** has its entries on pages 12
to 21, on the same four column margins as Secret's and Pools', and its
paragraphs set apart, 12 points between the baselines inside one and 16
or more where one opens (`paragraph_gap` is 14).

- **A heading is a piece of its own**, because its title is 12 points
  below it, as close as a line of one paragraph is to the next.
- **The font's map gives a space as the white square** a font shows for a
  character it does not have. The page draws nothing there, and it reads as
  a space.
- **Which boundaries are paragraph breaks is in the codes**, by Pools'
  rule, with five exceptions: the last line of a paragraph has a space
  after it in entries 5, 29, 31, 46 and 59. The GOG release's scans of
  the booklet settled them.
- **Entry 42 has a line that ends in a hyphen with a blank run after it.**
  The piece is cut before the blank, or the word would be read as two.
- **Entry 29 is the longest of any edition**, 4,196 bytes, which is why the
  reader takes eight kilobytes and not four.

Entries 36, 49 and 52 are messages in code, and their spacing is part of
them. Its matter outside the grid is the map of the region above entry 5,
the portraits with a line quoted beside them, the section's title and the
folios.

**What it read**, by hand, over the real document on both hosts:
`entries=99 extracted=99 recognized=99`, `pictures=14/14`, and the same
store fingerprint from the desktop host and the wasm module. The longest
item is under two kilobytes, inside the reader's eight.

## 3b. A scanner's text layer

The three Krynn games' booklets are scans, and over each scan the document
carries the words a scanner's software read off it, in an invisible font.
The text route reads that layer, so none of the six needs an OCR engine;
the pictures come off the scans as every edition's do.

**Why the layer and not an engine.** Both were read over every item and
compared with the corrected text, spaces and hyphens left out. The engine
is Tesseract 5.5.1 handed each column at three times its size, with `|`
counted as an `I`:

| booklet | characters | layer as it stands | engine |
| --- | --- | --- | --- |
| Champions of Krynn | 37,205 | 0.22% | 0.34% |
| Death Knights of Krynn | 28,895 | 0.17% | 0.25% |
| The Dark Queen of Krynn | 30,246 | 0.17% | 0.41% |

That is the body. The layer's one systematic fault is Champions' printed
checkbox, which it reads as a letter or two before the heading. What it
misreads is the same on every player's machine, so the table puts it
right; an engine's misreadings are its own.

**The facts.** The edition is a text edition (§3a) with
`journal_edition::scanned_layer` set. Its one font, `OPSUFont0`, has a
`/ToUnicode` map that leaves out most of the codes its pages use, and the
codes are ASCII as they stand, so the font's row says `ascii` and names no
map. Steam's and GOG's documents hold the same streams at other offsets:
a game's boxes, fixes, digests and picture rectangles are one table, and
each store has its offsets (`journal_facts_krynn.h`).

**The rules** that differ from §3a's:

- **A line is runs within seven points of its highest.** The scanner puts
  each run where it saw it, on pages that are askew; two runs of one line
  are up to seven points apart, and lines ten or more.
- **A run boundary can be a space.** The layer begins a new run in place
  of some spaces, so two runs with a letter or digit on both sides, or a
  comma or a double quote before the boundary, are joined with one.
- **The hyphen a word was broken with** ends the line's last run. It is
  dropped where a letter is before it and a small letter opens the next
  line, and kept otherwise.
- **A code that is not a printable character** reads as nothing. There
  are two, both marks of the scan.
- **Paragraphs** are indents and gaps, §3a's rules: `paragraph_gap` is 13,
  18 and 14. A heading is a piece of its own, as a scan's is.
- **Fixes** (`journal_entry_fact::fixes`): where the layer is not what the
  page has printed, a row says at which byte of the assembled text, what
  the layer has there, and what is printed. Each is a letter or a mark
  and never a word, five bytes at most on either side, which the suite
  holds. A fix that is not over what it says it replaces is
  `text_mismatch`. A paragraph break that the wandering baselines hide or
  make up is one of these too. There are 229, 90 and 47.

The digest is of the corrected text.

**Treasures of the Savage Frontier's Steam edition** is the same kind, from
another scanner's software, with the entries on thirteen pages, 15 to 28 but
for 17. Two rules are its own:

- **The layer writes its own spaces** and begins runs inside words as well,
  so a run boundary is nothing (`journal_edition::layer_spaces`).
- **A word broken at a line's end** ends in a soft hyphen, which is dropped;
  a hyphen that is part of the word is an ordinary one, and is kept.

`paragraph_gap` is 12, and there are 177 fixes. Entry 67's lines are stepped
round the edge of entry 65's map, so each is a piece: its indent is the
map's and opens no paragraph. What the booklet misprints is kept, in entries
6, 54, 64, 71, 73 and 78.

**Measuring** is §3a's method over the layer's runs, and three things more.
The corrections were found by comparing every item, word by word, with an
engine's reading of the same column, and each difference was settled on
the scan; what is misprinted in the booklet is kept as printed. A dash is
read as a hyphen between two spaces. The columns are cut at 205, 400 and
595 points.

**Matter outside the grid**: the section titles; Death Knights' portraits
with a line quoted beside them, on pages 20, 22, 23 and 26; the lettering
of the maps, which is in the layer too and in no box; and the sections
before and after the journal, which share a sheet with it on Champions'
page 15 and Death Knights' page 28.

## 3c. A scan this build enlarges

The two Savage Frontier games' GOG documents are scans with no text under
them, so an engine has to read them, and Treasures' are small: a printed
page is a gray JPEG of about 360 by 559 samples, and a letter is four samples
high. Handed a piece of that as it stands, Tesseract 5.5.1 reads 32% of its
characters wrong. Enlarged three times it reads 4.0% wrong, which is one word
in six, and nothing tried after that does better: twice to six times,
two kinds of filter, sharpening, gamma, a margin of paper, and the
engine's other page modes all come to the same.

What is left is the engine's own, and the same on every player's machine as
long as it is the same engine over the same samples. So three facts work
together:

- **`journal_image::enlarged`**: this build decodes the page itself, a
  `/DCTDecode` one included, crops each piece, and enlarges it before an
  engine sees it: twice for Gateway, three times for Treasures. `journal_enlarge()`
  works in whole numbers, so every build on every host makes the same
  samples. The scan is then a `gray` one (§4a), and an engine reads each
  piece alone, as one block.
- **`journal_fragment::one_paragraph` and `capitals`**: every heading, every
  title and every paragraph is a piece of its own, measured to its ink. A
  blank line an engine puts inside one is the engine's and is taken out, and
  a heading or a title, set in capitals and small capitals, is put in
  capitals.
- **`journal_edition::line_fixes`**: where the pinned engines misread a line,
  a row says at which byte, what the engine has there, and what is printed,
  five bytes at most on either side, as §3b's fixes are.

**A row is found by the reading.** `journal_line_fix::line` is the first four
bytes of the SHA-256 of the line as the engine read it. The two pinned
engines have one language model and are two versions, 5.5.1 linked and
tesseract.js's own, and they read 44 of Gateway's 314 pieces and 284 of
Treasures' 494 two ways, so a line read two ways has rows for each. A line
read some third way, by a player's own Tesseract of another version, has no
row and keeps that engine's reading: a correction is never put into a
reading it was not measured on. Such an engine's reading is right wherever it
reads as one of the two did, and otherwise about as good as the uncorrected
ones here:

| edition | characters | linked, uncorrected | tesseract.js, uncorrected | lines put right | rows |
| --- | --- | --- | --- | --- | --- |
| Gateway to the Savage Frontier | 37,213 | 0.45% | 0.44% | 150 | 201 |
| Treasures of the Savage Frontier | 58,093 | 4.01% | 3.98% | 1,456 | 2,606 |

With them both engines read every piece of both documents as it is printed.
The rows are in `journal_facts_savage_fixes.cpp`, in order of `line`, which is
no order of the booklet's. `journal_correct_piece()` (`journal_ocr.h`) is the
one place all of it is done: both desktop engines call it, and the page
does through `af_web_journal_part_text`.

**The method**, for the next one. Read every piece with both engines over the
samples this build makes, never over a picture of the page made some other
way. Settle what is printed: Treasures' booklet is the one Steam's document
scans, compared with it word by word on the page images, and its text is that
edition's; Gateway's is its Steam edition's text put right against the scan
wherever the two differ (§3). Align the reading and the print line by line,
and write a row for each difference. A line whose newline is in the row's
`read` is joined to the next, which is how a compound broken at its own
hyphen keeps it.

**What geometry had to do.** A piece one or two samples short loses a faint
full stop at the end of a line, so a piece is grown over the marks beside it.
An engine passes over the first line of a paragraph in entry 21 of
Treasures', which opens with dots, so that line is a piece from its first
word on. It passes over the last line of one in entry 19 too, one short word
and dots, in any box: two rows put it back.

**Matter outside the grid** is as in the Steam editions: the sections' titles,
the map of the region, and the portraits with a line quoted beside them.

## 4. What the extractor decodes, and what it refuses

Two questions, kept apart: whether an entry can reach an engine at all
(`journal_filter_supported()`) and whether this build turns the stream
into samples on the way (`journal_filter_decoded()`).

- **Decoded here**: `/FlateDecode` and unfiltered streams; 1 and 8 bits
  per component; one component (gray or bilevel) and three (RGB, to gray
  by the standard luma weights); PNG predictors 10–15, all five row
  filters; `/Decode [1 0]` and `/ImageMask`. Output is eight bits of gray
  a pixel, cropped to the entry.
- **Carried, not decoded**: `/DCTDecode` (§4a), but for an edition whose
  rows say to enlarge it (§3c), whose pages this build decodes with the
  pictures' own decoder (§11.4).
- **Refused by name**: `/CCITTFaxDecode`, `/JBIG2Decode`, TIFF's
  predictor 2, and any bit depth or component count not listed. Each
  gets written when a document that needs it is in front of somebody.

## 4a. The pages this build does not decode (M5-E3a, #212)

The archive edition is a 21-page PDF whose every page scan is
`/DCTDecode`, `/DeviceRGB`, 8 bits a component. A page of *text* is
carried to the engine undecoded, and that is still the arrangement:
`extract_scan()` (`journal_extract.h`) answers one of two things:

| | `gray` | `jpeg` |
|---|---|---|
| what the engine gets | samples this build produced | the stream, byte for byte |
| already cropped | yes | no |
| who applies the region | the extractor, before the engine sees it | the engine, to its own output |

For a carried page the engine reads the whole scan and the entry's
rectangle filters the engine's *output*: Tesseract's `tsv` and
tesseract.js's `bbox` both say where each word was, and a word is inside
when its centre is. The filter is in `journal_ocr.h`, not in each host,
so both transcribe one page the same way.

Still checked about a stream nothing looks inside: the offset and length
name bytes of *this* document, and the region is inside the table's
shape. Without the second, a rectangle off the edge reaches the engine as
a filter that matches nothing, which reads like an engine that could not
read the page.

Not a PDF parser, ever: no objects found, no cross-reference table, no
page tree. A wrong row points at bytes that do not inflate, or inflate to
the wrong size, and the extractor says which. The text route (§3a) goes
one step further and interprets a content stream, but only one the table
names and only its text operators and matrix.

A **picture** has no engine to carry a page to, so it needs the page
decoded, and since #345 every build can (`host/journal_jpeg.h`, §11.4).
That is not a JPEG decoder written here — #212's reason for refusing one
stands, and is the same reason `AmberfolioLibdeflate.cmake` gives for not
writing an inflate — it is a pinned one fetched at build time. Nothing on
the text path goes through it.

**Traps in the pinned tesseract.js** (#306):

- Version 6 has no flat `data.words[]`. It answers a `blocks` tree only
  when the call asks for `{ blocks: true }` (the worker's default is
  `{ text: true, blocks: false, ... }`); the shape is
  `data.blocks[] → paragraphs[] → lines[] → words[]`, each word
  `{ text, bbox: { x0, y0, x1, y1 }, confidence, ... }`. An answer with
  no `blocks` array is refused with a sentence, never read as blank.
- `loadImage` takes a URL, a data URL, an `IMG`/`VIDEO`/`CANVAS`,
  an `OffscreenCanvas`, a `File` or a `Blob`; an `ImageBitmap` or
  `ImageData` fails with `Error attempting to read image`, so the gray
  path hands it a canvas.
- The UMD bundle exports no version; `scripts/fetch-ocr-engine.py`
  writes `version.txt` beside the engine and the store's engine line is
  read off that.
- A test that hands the filter word boxes in a guessed shape is a test of
  the test; the smoke check uses the pinned engine's own shape.

Entry 1's rectangle, `left 702, top 270, 290x413` of a 1328x1003
two-page scan, comes back beginning `Journal Entry 1:`; the edition reads
in about 320 seconds.

## 5. The OCR engines, and the decisions about them

`.tesseract-version` and `.tesseract-js-version` pin them. Both are
Apache-2.0.

**Desktop.** Two engines, one interface (`journal_ocr.h`), chosen by a
build option (M5-E3c, #216):

- `AMBERFOLIO_LINK_TESSERACT=ON` builds Tesseract, Leptonica and
  libjpeg-turbo and links them (`cmake/AmberfolioTesseract.cmake`). Off
  by default: a long one-time build. The linked API crops to a fragment's
  rectangle directly (`SetRectangle`).
- The default build runs the player's installed Tesseract as a program
  (`hosts/sdl/src/tesseract_ocr.h`): not linked, vendored or fetched. It
  reads the whole page and filters the words afterwards. The version is
  asked of the engine and written into the store; an engine that is not
  installed is reported in as many words. Whether a packaged build ships
  one is M6's question (#265).

  **The engine is discovered rather than named** (#382,
  `hosts/sdl/src/ocr_discovery.h`): beside the binary first, because that
  is where a packaged build would put one, then each directory of `PATH`
  in the order the platform gave it. A miss is a report — the filename
  looked for and every place looked in — and not a silence, because "no
  engine" with nothing after it is the failure a player finds out about
  last. `PATHEXT` is deliberately not consulted: a `.bat` in front of an
  engine is a wrapper somebody wrote, and running one this host went
  looking for is a step past discovery into guessing.

  `--journal-ocr PATH` and `--journal-ocr none` win over discovery, and a
  build that carries its own engine (above) answers first and never
  searches. A discovered path is **not** written into the config file
  (`docs/hosts.md` §2a): discovery stays right when a player upgrades
  their engine, and a frozen path does not.

**Browser.** tesseract.js, served from the page's own origin and never a
CDN. `scripts/fetch-ocr-engine.py --into <the served directory>` fetches
the pinned library, its wasm core and one language's data into
`vendor/tesseract/`; nothing is committed. `journal.mjs` names every path
the engine may reach for (worker, core, language data) under that
directory. With the engine absent the page says so, names the script, and
the ingestion still runs and reports zero recognized. The wasm CI job runs
the fetch, so the deployed page carries all fifteen files, 32 MB.
`loadEngine()` runs at ingestion and not at page load, so only a visitor
who picks a PDF fetches anything, about seven megabytes.

Digests are pinned in `scripts/ocr-engine.sha256sums`, over the bytes as
upstream served them and not the bytes on disk: the language data is
gzipped locally and a gzip stream is not reproducible across zlib builds.
`--digests` points a run at the record; a mismatch fails the build; when
`.tesseract-js-version` moves, `--force` writes the new record.

**The whitespace a reading answers is an interface** (#331), written down
in `hosts/common/include/amberfolio/host/journal_ocr.h`, because the
reader reflows on it (§9):

| between | what an engine answers |
| --- | --- |
| two words of a printed line | a space |
| two lines of a paragraph | one newline |
| two paragraphs | a blank line |
| two fragments of one entry | one newline, the hosts' own join |
| two fragments the table calls two paragraphs | a blank line, the same join |

- A fragment boundary is **usually** a continuation (§3): one newline,
  because an entry is in pieces from running out of column and not from
  the writer stopping. Where it is not, the fact is
  `journal_fragment::begins_paragraph` and the join is a blank line
  (#361). No engine can see this: it is handed one rectangle, and the
  paragraph ended in the rectangle before it. Six of the tabled
  edition's eighteen boundaries are breaks, and each of them read as two
  sentences run together on one line until the flag existed.
- The program-driven engine derives paragraphs from Tesseract's `tsv`
  columns `block_num`, `par_num` and `line_num`. Trap: each count
  restarts inside its parent, so joining on `line_num` alone runs two
  one-line paragraphs together.
- The browser walks `blocks[].paragraphs[].lines[].words[]`. The linked
  engine's `TessBaseAPI::GetUTF8Text` already ends each line with `"\n"`
  and each paragraph with one more (tesseract 5.5.1's source; not run
  here).
- **The engine's paragraphs are not taken at face value** (#345). It
  measured badly on this edition: where the engine fails on the *first
  word* of a line, the line begins where its second word does, which
  looks to it exactly like an indent — so the reading loses a word and
  gains a break in the middle of a sentence at the same place. Two things
  have to be true instead: the line before it **ended** (a stop, or well
  short of the column), and the line itself **starts** something (a new
  block, or an indent past the column's own margin). Over the ninety-nine
  items: breaks after a finished sentence 157 → 183, breaks mid-sentence
  110 → 66.
- The margin, the far edge and the type's height are measured off the
  lines that were *kept*, so the indent is relative to the ink and the
  threshold survives a page drawn at any scale.
- A break is emitted only *between* two kept lines, so a clipped block
  gains none at the crop.
- Both hosts carry the identical rule: `hosts/sdl/src/tsv_words.h` argues
  for it and `hosts/web/page/journal.mjs` mirrors it, because a player
  should not get a different transcription for choosing a different host.

## 5a. How well it reads, and how anybody knows (#315)

**The method.** A corrected entry is ground truth for itself, so the
store already holds both halves of a comparison and no truth goes in this
repository. `hosts/common/.../journal_score.h` scores exactly the
corrected entries: character error rate (Levenshtein distance over the
length of the truth) with a word rate beside it; whitespace normalized,
case and punctuation not. Trap: never score an uncorrected entry against
itself, or the number improves every time a player finds a mistake. The
desktop host prints the rate at the end of an ingestion.

**What CI proves** is that the harness counts: `journal_probe_noisy_ocr`
appends three known characters to every correct answer, so the rate is
arithmetic off the probe's own lengths (an append is exactly three edits;
a substitution has no such guarantee).

**The one number.** On the pinned tesseract.js over the tabled edition,
`--psm 6` (one uniform block) read a two-page spread at 12–21% character
error; automatic segmentation drawn 2x reads it at 1–2%. The rule: the
segmentation mode must match the picture. Whole-page paths (the
`/DCTDecode` carry) ask for automatic; the decoded path and the linked
engine's `SetRectangle` hand over one block and keep single block.

**A piece the whole page's reading kept nothing of is read again on
its own** (#585), because automatic segmentation can file a heading
under the drawing below it and read nothing there (§3). The second
reading is the rectangle alone at single block: on the page,
tesseract.js's `rectangle` option over the page as drawn; on the
desktop, a zone file beside the page (`entry.uzn`, `tesseract_zone` in
`hosts/sdl/src/tsv_words.h`), which the CLI reads zone by zone at
`--psm 6`. Neither crops or decodes anything, and both answer words in
the page's coordinates, so the same filter keeps them. Only a piece that
read nothing is read twice, so every other piece reads exactly as it
did: Pool of Radiance's GOG edition comes out of a browser as the same
store with this rule as without it.

Rejected, measured: `user_defined_dpi=300`, `preserve_interword_spaces=1`
and reading the region as grey changed not one character; a
`--user-words` list would fix two misreadings in 341 words for a table to
keep in step; marking doubtful words in the text catches a quarter of the
errors while putting noise in front of a reader, so confidence is a
per-entry score instead.

**The asymmetry.** Drawing the page 2x needs it decoded. The browser does
that (`createImageBitmap` and a canvas, one recognition per scan and one
for each piece read again); the
program-driven desktop engine hands the CLI a file and Tesseract's CLI
has no crop or scale flag, so a default desktop ingestion reads worse
than a browser one, and the linked engine (#216) is the way to close
that. The desktop's engine run as a program has been measured on two
editions, Curse of the Azure Bonds' and Secret of the Silver Blades' GOG
ones (§7). (§11.4's
decoder is not the missing piece: it would decode the page, but the CLI
takes a path and this host does not write an image out.)

The commonest surviving errors are the opening single quote that starts
each paragraph, read as a curly double quote or `*`, and hyphenated line
breaks, which §9's reflow joins.

## 6. The store

One file of UTF-8 lines, each text length-prefixed:

```
amberfolio-journal 5
edition <64 hex>
engine tesseract 5.5.1
scanned entry 12 431
<431 bytes><newline>
corrected entry 12 438
<438 bytes><newline>
picture entry 4 0 193 160 10404
<10404 bytes of base64><newline>
```

- `scanned <kind> <number> <bytes>` and `corrected <kind> <number>
  <bytes>`, each followed by exactly that many bytes and a newline. The
  kind is the section's lower-case word (§3). A version 1 store had no
  kind word and is read as a store of journal entries, then written back
  as the current version.
- `picture <kind> <number> <nth> <width> <height> <bytes>`, the body
  base64 (§11): which of the entry's pictures, and its size in screen
  pixels.
- The `engine` line names what read the text: an engine and its version,
  `none`, or `document text` for an edition read by §3a's route. The
  format is the same either way; a text edition moved no version.
- Two texts per item and only one is ever overwritten: ingestion replaces
  `scanned` and never touches `corrected`; the reader shows the
  correction where there is one.
- Length-prefixed so a transcription line beginning `scanned entry 3 4`
  cannot be read as a header. A file that is not exactly this is refused
  whole, never half-read; CRLF is normalized first.
- A store of a different edition is cleared, not merged.
- **A store is one program's** (#584). An edition in the fact table names
  the program it is the journal of (`journal_edition::program`), because
  the game cites an item by section and number and each game numbers its
  own journal. `journal_owner_of()` says whose a store's edition is to
  the running program, and a store that is another program's journal is
  not read: the reader answers as it does with no journal
  (`host_services.cpp`), on both hosts, and `--cite-all-journal` cites
  nothing. A store of no edition the table knows (one written by hand,
  and every store the session library replays over) is read as it always
  was.
- **No read log.** A version 4 store had `seen` lines here; version 5 has
  none, and they went beside the save (§6a). A version 4 store's lines
  are still read into that run's log, and it is written back as
  version 5 without them.
- Only a store's counts and `journal_store::fingerprint()` may be written
  down anywhere (§8).

**Where it lives** is a host's business (PLAN.md §4). The desktop keeps
one file for each program, named by the stem of the configuration file
the program reads (`journal_store_filename_for()`): `journal-pool.txt`,
`journal-curse.txt` and `journal-blades.txt`, beside the config. Pools
of Darkness reads `POOL4.CFG` and its file is `journal-pools.txt`. A run
reads the running program's and writes it back; an ingestion writes the
file of the game its edition is the journal of, whichever program was
started, and then reads the running program's again. `journal.txt`, the one file every
store was kept in before, is read once more where the running program
has no file yet and only if its edition is that program's journal; it is
written under the program's own name and left where it was. A store
named with `--journal-store` is used as named. The browser keeps the
same text, a record for each game: `journal.mjs`'s `keepStore()` puts a
store under `journalStoreKey()` of the program it is the journal of
(`af_web_journal_store_program`, the module's answer), and
`restoreStoreFor()` puts the running program's in the module when one is
loaded, taking another game's out. The one record every store was kept
in before is read once more for the game it is the journal of, as the
desktop's file is. A page that keeps a store some other way asks the
same export, and has the reader's refusal either way (M5-E3f). Rejected: IndexedDB,
because this is tens of kilobytes wanted synchronously as the module
comes up. A full or blocked drawer and a store this build cannot read are
each a sentence on the page; an unreadable store is left where it is. The
page's *Forget it* button empties the drawer and the tab's copy.

## 6a. The read log, which is not in the store (#351)

The store above is about the player's **document**: what an engine read
off their copy, what they corrected, what its drawings look like reduced.
Those are true however many parties they run, which is why one file in
the per-user data directory is right for them.

Which entries the game has *cited*, when it said so, and whether they
have been opened since is about a **playthrough**. One list between two
parties tells each that it has already been sent somewhere it has never
been — the same complaint the automap's exploration answered correctly
and this answered wrongly. So the log lives where the exploration does:
a sidecar beside the saves, per slot, off unless the player asked
(`hosts/common/.../slot_store.h`).

| where | what |
| --- | --- |
| `\SAVE\AFSEEN<L>.DAT` | slot `L`'s log, written at that slot's save and read **over** the log in hand at its load, even when it is not there |

On Curse of the Azure Bonds and Secret of the Silver Blades the same
file sits in that program's save directory, one per slot `A` to `J`
(`docs/hosts.md` §6), and the citation watch is what fills it there
(`docs/seams.md` §10).

Nothing keeps the log between saves. A run starts at the program's main
menu with no party; a load brings the slot's list and a new party's is
empty. The `--cite-all-journal` cheat therefore lasts for the run, and
for any slot saved during it.

Binary and fixed-stride where the store's own file is text: `AFS`,
version 1, a count and a stride, then eight bytes a row — section,
number, month, day, hour, minute, and whether it has been opened. Text
was right for a transcription a player edits; nobody hand-edits a list of
what the game said and when, and a fixed stride is what lets a host write
one from a seam's callout without allocating.

`--save-sidecars` is the flag on the desktop, `saveSidecars(true)` on the
page, and it is the same flag the automap's sidecar rides: the permission
being asked for is "may this build write its own files beside your
saves", and that sentence is the same one for each — which is why it is
one question and both hosts ask it once (#385, `docs/hosts.md` §2b). An
empty log writes no new file; it replaces one that is there.

The store's own **changed flag** is the text's, and a citation does not
raise it: otherwise a host would rewrite a player's whole transcription
to record something that is no longer in it.

**The rows still live in `journal_store`** and reach the reader exactly
as they did: `set_seen` puts them in, `restore_journal_log()` hands them
to the machine. Nothing above the store moved.

**The read log is restored by `host::restore_journal_log()`** in
`hosts/common`, called by both hosts (the web export is
`af_web_journal_seen_restore`, #237, which reads the sidecar first). Trap:
the store and `machine::journal_state` both hold the log newest first and
`note_seen` puts each row on the *front*, so rows fed in stored order come
out upside down; `JournalLogRestore` pins the order.

**On the page it is `Machine.journalSeenRestore()`** (#288), beside the
five store methods of #229 and delegating to that same export. Call it
after `journalStoreRead()` and on the machine the reader will run in:
`journalStoreRead()` puts back a store's *text*, and this puts back the
half of it that lives in the machine. Twice is harmless. Before #288 the
only spelling was `journal.mjs`'s module-level `restoreSeen(module,
handle)`, so a consumer built on the facade alone lost every `*` on
reload. `tests/smoke.mjs` reads a version 4 store with a `seen` line
through the facade and then cites everything, because
`cite_all_journal()` copies the machine's log back into the store and
`note_seen` keeps a row's read flag: the restored row comes back read and
a row nobody restored does not.

## 6b. A journal the program brings with it

A program whose author wrote its journal too has no printed one to ask a
player for. It has the text on its own disk, in the directory it is run
from: `AFJOURN.TXT`, a store in §6's format. There is no question, no
document and no file of the player's.

- **The reader finds it by itself**, on both hosts (`carried_journal.h`,
  `host_services::journal_for()`): the store the host has comes first, and
  where that holds nothing for the running program the disk is looked at,
  through the machine's own filesystem, each time an entry is opened.
- **Nothing writes it, and nothing of it is kept** for the player: the
  desktop makes no `journal-<word>.txt` for it and a page puts nothing in
  its drawer. The desktop says on stderr that it is there, or why it could
  not be read:

  ```
  amberfolio: journal AFJOURN.TXT is on the program's own disk - entries=1 pictures=0
  ```

- **It is part of the disk**, so a replay finds it where the recording did.
- `--cite-all-journal` (§10) cites a store the host has, and nothing of
  this one.

`scripts/journal-store.py` writes one from plain text, a file for each
entry in order:

```sh
python3 scripts/journal-store.py disk/AFJOURN.TXT ledger.txt
```

A blank line ends a paragraph and any other line break is a space. Curly
quotes and dashes are written plain; a character the reader has no letter
for, and an entry over 8192 characters, stop the script. The `edition` line
is the SHA-256 of the text, which no printed journal has, so the store is
read as one written by hand is (§6).

## 7. What is checked, and what is not

**The text route, in CI on every target**, over `journal_text_probe.h`:
a second generated PDF, two pages set in an encoding of its own with a
`/ToUnicode` map, whose invented items exercise every rule of §3a — a
discretionary hyphen, a writer's hyphen, an item flowing into a second
column, an indented paragraph, a folded look-alike, `TJ`, `'`, `T*`, hex
and escaped strings, an inline image — and one picture. Its digests are
taken from the text the generator meant, not from the route's output.
The rules of #609 are read off runs it sets outside its items' boxes, as
the refusals are: a composite font's, two bytes to a code, and three
lines of which the last is set apart.
The rules of §3b are tested on content streams the suite writes itself.
`hosts/common/tests/journal_text_test.cpp` reads it and refuses a font
and a code the facts do not name, a digest that does not match, and a
stream that is not where the table says; step 8 of
`hosts/sdl/cmake/run-journal.cmake` ingests it on the desktop with no
engine; `tests/smoke.mjs` ingests it through the module with an engine
loader that fails the check if called.

**In CI, on every target**, over `journal_probe.h`: a small
byte-deterministic PDF this project generates, whose fact table is what
the generator measured while generating. Three image XObjects: eight-bit
gray with no predictor; one-bit inverted with a different PNG row filter
on every row; a carried `/DCTDecode` page (§4a) that is a flat baseline
JPEG this project encodes. The engine is a fixture that answers for
exactly one image per entry, compared against a bitmap generated from the
same description, so a store with its words in it is evidence the offset,
filter, predictor and crop were right. Three levels:

| Level | Where | What it settles |
| --- | --- | --- |
| C++ suite | `hosts/common/tests/journal_*_test.cpp` | extractor, store, ingestion, scoring, pictures |
| Desktop end to end | `hosts/sdl/cmake/run-journal.cmake` | real files on a real disk; a hand-written correction survives a second ingestion |
| wasm through the ABI | `hosts/web/tests/smoke.mjs` | the inverted loop a browser needs |

Also in CI: the region filter against word boxes in the pinned engine's
own shape (§4a); paragraph breaks in `hosts/sdl/tests/tsv_words_test.cpp`,
the page's smoke check and the probe (#331); the score harness (§5a). The
probe's carried entry has a second piece that **opens a paragraph**, so
the flag of #361 crosses the extractor, the ABI and the page on every
target, and the join it feeds runs on its own in
`hosts/common/tests/journal_ocr_test.cpp` and the page's smoke check —
which is the only way to run it, no real engine being there to ask.

**Never in CI**: any real engine or real document; the desktop engine is
off by default and no runner has the document. Huffman-coded Flate
streams are not exercised either: the probe's are stored blocks, and
inflation is libdeflate's business (`cmake/AmberfolioLibdeflate.cmake`).

**By hand, Curse's Steam edition** (#555), through the desktop host:
`entries=121 extracted=121 recognized=121`, `pictures=9/9`, store
`sha256=f4cea20cd3b573d303b718fd79569872b8caa00cffa9325e6141282a038b3159`;
every item begins with its own heading and the longest is about three
kilobytes. In the game, slot A with `journal`, `modern-controls` and
`font-sans` on and `--cite-all-journal` (and no `--save-sidecars`, whose load would put the
slot's own list over the cited one, §6a): the log lists the 121 items on
seven pages, entry 2 opens as one page of text, and entry 20 as its
heading's page and its picture, drawn whole in the box. The recorded
pair is over a store of this project's own words (`curse-notes`,
`docs/seams.md` §10).

**By hand, Secret of the Silver Blades' Steam edition** (#609), through
the desktop host: `entries=72 extracted=72 recognized=72`,
`pictures=19/19`, store
`sha256=1db3fb6628e27fa5d936123cb8c60bb9971d1161af53b3c365885aa09a570600`;
every item begins with its own heading and the longest is under two
kilobytes. Read against the printed page: the first and last entries,
entries 4 and 45 with their pictures decoded out of the store, entry 18
across two sheets, entry 44 in its three pieces and entry 50 across a
tabled break; each has the page's words and its paragraphs. The same
host reads Pool of Radiance's and Curse's Steam editions as before, 99
of 99 and 121 of 121, each item against its digest. In the game, with
`journal` on, the opening's citation puts entry 37 on the log
(`docs/seams.md` §10). On the built page in a browser (Chromium,
headless, the page's own journal input, #610): `72 of 72 entries read
from the document itself, no OCR engine needed, 19 of 19 pictures`,
nothing fetched from the engine's directory, and the same store
fingerprint. In the game, over that store, `Notes` on the party's bar opens
the log and entry 37, its two pages of text and then its picture
(`docs/seams.md` §10).

**By hand, Pools of Darkness' Steam edition**, through the desktop host:
`entries=99 extracted=99 recognized=99`, `pictures=6/6`, store
`sha256=213335ff4817f4396f667d40f8a2b9d4fec9a91af33ac5ebcc42cc418267ad62`;
every item begins with its own heading and the longest is under two
kilobytes. Every item's letters are the ones an independent PDF library
reads on its page, the eleven pages were looked over with the boxes drawn
on them, and the six pictures were decoded out of the store. Not run: the
wasm module, and the reader in the game.

**By hand, Curse's GOG edition** (#585), through the desktop host and
on the built page in a browser (Chromium, headless, the page's own
document control), each reading scored by §5a's harness against the
Steam edition's text put in the store as every item's correction:

| engine | read | characters | words |
| --- | --- | --- | --- |
| linked, Tesseract 5.5.1 (`AMBERFOLIO_LINK_TESSERACT`) | `entries=121 extracted=121 recognized=121`, `pictures=9/9` | 2.07% | 6.67% |
| the same Tesseract run as a program (`--journal-ocr`) | `entries=121 extracted=121 recognized=121`, `pictures=9/9` | 2.15% | 7.06% |
| tesseract.js 6.0.1, on the page | `121 of 121 entries`, `9 of 9 pictures` | 1.71% | 5.70% |

The harness counts every curly quotation mark and every word hyphenated
at a line's end, which the reader folds and joins (§9); with those two
folded the linked reading differs in 0.87% of its characters. Every item
of all three readings begins with its own heading, and the three
boundaries the table calls paragraph breaks are breaks in the Steam
edition's text. Entries 9, 39 and 55 on the program-driven engine, and
entry 39 and tale 14 on the page, are read by the second reading of §5a;
without it that engine recognizes 118 and the page 120, tale 14 without
its heading. Three ingestions on the page made one store. The longest item
is about three kilobytes. In the game, on the GOG copy with `journal`
on: over the linked engine's store, the innkeeper's citation
(`docs/playable-curse.md` leg 2) puts entry 31 on the log, and Return
opens it, one page of text under its heading; on the page, over the
page's own store and the page's *Cite them all* (§10), entries 20, 39
and 59 open as their heading's page and then their picture, drawn in
the box on the game's screen.

**By hand, Secret of the Silver Blades' GOG edition** (#633), through
the desktop host, each reading scored by §5a's harness against the Steam
edition's text (`sha256=1db3fb66…a570600`, above) put in the store as
every entry's correction:

| engine | read | characters | words |
| --- | --- | --- | --- |
| linked, Tesseract 5.5.1 (`AMBERFOLIO_LINK_TESSERACT`) | `entries=72 extracted=72 recognized=72`, `pictures=19/19` | 1.54% | 5.38% |
| the same Tesseract run as a program (`--journal-ocr`) | `entries=72 extracted=72 recognized=72`, `pictures=19/19` | 1.81% | 5.71% |

With curly quotation marks and words hyphenated at a line's end folded,
the linked reading differs in 0.93% of its characters and the
program-driven one in 1.19%. All 72 of the linked engine's entries begin
with their own heading, and 61 of the program-driven engine's (§3). The
three boundaries the table calls paragraph breaks are breaks in the
Steam edition's text and the other seventeen are not. The longest entry
is under two kilobytes. The nineteen pictures were looked at decoded out
of the store; entries 38's and 45's show the headings set in their
notch (§11.1). On the built page in a browser (Chromium, headless, the
page's own journal input, #610), tesseract.js 6.0.1 read it in 46
seconds: `72 of 72 entries read by tesseract.js 6.0.1, 19 of 19
pictures`, store `sha256=755712877c546dfea91da412292cb2763f18a5134c326ac70426b6e278ecbefb`.
Not done: the page's reading scored by the harness, and an entry of
this edition's store opened in the game.

**By hand, Pools of Darkness' GOG edition** (#692), the same way, against
the Steam edition's text (`sha256=213335ff…c267ad62`, above):

| engine | read | characters | words |
| --- | --- | --- | --- |
| linked, Tesseract 5.5.1 (`AMBERFOLIO_LINK_TESSERACT`) | `entries=99 extracted=99 recognized=99`, `pictures=6/6` | 1.68% | 6.03% |
| the same Tesseract run as a program (`--journal-ocr`) | `entries=99 extracted=99 recognized=99`, `pictures=6/6` | 1.81% | 6.21% |
| tesseract.js 6.0.1, on the page | `99 of 99 entries`, `6 of 6 pictures` | 1.17% | 5.79% |

The page's row is its store scored outside the harness by the same
measure. With curly quotation marks and words hyphenated at a line's end
folded, the linked reading differs in 0.65% of its characters, the
program-driven one in 0.75% and the page's in 0.56%. Every entry of all
three readings begins with its own heading, and the longest is under two
kilobytes. An engine finds the paragraphs inside a piece by itself, and
joins some short ones: the linked reading has fewer than the Steam
edition in twenty-six entries, the program-driven one in six and the
page's in nine. The page (Chromium, headless, the page's own journal
input) took 44 seconds. The six pictures were looked at decoded out of
the store, and entry 36's shows entry 38 set in its notch (§11.1). In
the game, on the GOG copy with `journal` on, over the page's store and
`--cite-all-journal`, entry 5 opens as its heading and title and then
its map.

**By hand, the Krynn games' six documents** (§3b), through the desktop
host: `entries=145 extracted=145 recognized=145` and `pictures=12/12` for
both of Champions', 65 and `2/2` for both of Death Knights', 67 and `4/4`
for both of The Dark Queen's. The two stores of a game differ in the line
that names the edition and nowhere else. The longest item is under two
kilobytes. All eighteen pictures were looked at decoded out of the store.
The module under node, with the page's own `journal.mjs` and an engine
loader that throws if it is called, makes the same six stores by
`fingerprint()`. Not done: an entry opened in a game.

**By hand, the Savage Frontier games' four documents**, through the desktop
host and through the wasm module with the page's own `journal.mjs`, the
Steam pair under node and the GOG pair in a browser (Chromium, headless):
`entries=62 extracted=62 recognized=62` and `pictures=7/7` for both of
Gateway's, 83 and `6/6` for both of Treasures'.

| document | engine | time | store |
| --- | --- | --- | --- |
| Gateway, Steam | none | under a second | `cbf873e9…eb5545c`, the same on both hosts |
| Gateway, GOG | linked, Tesseract 5.5.1 | 13 seconds | `374844d2…4a8c4b` |
| | the same Tesseract run as a program | 30 seconds | `43d88c93…2e2a3c` |
| | tesseract.js, in the browser | 36 seconds | `ccbaa330…5ca0f99` |
| Treasures, Steam | none | under a second | `b913fa1a…5dd131`, the same on both hosts |
| Treasures, GOG | linked, Tesseract 5.5.1 | 13 seconds | `f16b0f61…bc1b04` |
| | the same Tesseract run as a program | 41 seconds | `8910eaf9…8c891a` |
| | tesseract.js, in the browser | 42 seconds | `af85dec2…bb8913` |

The two Tesseracts' GOG stores differ in the line that names the engine and
nowhere else, and tesseract.js's in which way some quotation marks curl as
well. Every entry of all six GOG readings was compared with the print
as §3c settled it, once the reader had folded its quotation marks and joined
its lines (§9): none differs. Treasures' GOG readings are its Steam edition's text
entry for entry and paragraph for paragraph, and Gateway's differ from its
Steam edition's in the twelve entries §3 lists. All twenty-six pictures were
looked at decoded out of the stores. Not done: an engine of another version
over the GOG scans, and an entry opened in a game.

**By hand, the Steam edition** (§3a): every item through the desktop host
and through the module under node with the page's own `journal.mjs`, one
store fingerprint between them; in the game, `--cite-all-journal` and the
listing's keys opened entry 1 (two text pages, its paragraphs as printed)
and entry 4's drawing. Not done: the dev page in a browser over this
document.

**By hand, once each, reported per §8**: the archive edition through the
linked engine (`entries=58 extracted=58 recognized=58`; 57 of 58 begin
with their own printed heading, the other a `57` read as `37`); through
tesseract.js in a browser (99 of 99, #306); a real citation opening a
real entry (#232; `docs/seams.md` §10); the 14 pictures through the
linked decoder (§11.6). Not done: the desktop's installed engine on a
real page, a paragraph break in a real entry, a citation of an entry or
a tale, a picture on a display. #270 tracks the matrix rows.

## 8. Reporting an ingestion

What may go on #174 about an edition you hold and ingested:

- the edition's name and its SHA-256;
- how many entries the fact table has, how many were extracted, how many
  were recognized, and how many pictures;
- the engine's version string;
- `journal_store::fingerprint()`;
- the numbers of §5a: mean word confidence, words under the threshold,
  and the character and word error rates against your own corrections.

The desktop host prints every one of those on its own line. Not: any
text, any excerpt, any screenshot of an entry, any file. Ever.

## 9. The reader, and the one door between the two halves

The reader is a seam (`docs/seams.md` §10). This section is the join.

- **`journal_open`** takes a citation packed as §3 says; a host's
  `serve()` looks it up in the store. Four answers, each a different
  thing for a player to fix: the text; nobody has read a journal; no such
  entry; the entry is there and the engine read nothing off it.
- **`journal_seen`** (#222) carries nothing: the log in
  `machine::journal()` moved, and the service copies it into the store
  for the host to write. `automap_update` is the same shape.
- **The answer comes back in a buffer.** `serve()` returns `void`; the
  text goes into `machine::journal()`, observation and not machine state,
  dropped by `reset()` and absent from the state hash
  (`machine/journal.h`, `docs/seams.md` §3). The cap is eight kilobytes;
  a longer entry is delivered truncated and the reader says so.
- **A correction is what the reader gets**; the reader cannot tell.
- **A citation records and opens nothing** (#346). The game's own
  narration is what tells a player a note arrived; the citation watch
  puts the entry on the `Notes` log with the moment it was named, still
  carrying its `*`, and stops. No host is asked for the text or the
  pictures until somebody opens the entry.
- **One page size and one way in** (M5-E4d #305, #346): the frame
  drawer's full screen, twenty rows of thirty-eight characters, opened
  off the `Notes` command and off nothing else; on Secret of the Silver
  Blades, whose party's bar has no room for a word more, `Notes` takes
  `Area`'s place on it (`docs/seams.md` §10).
  `journal_state::bar_live()`, set and cleared at the `Notes` splice's
  own points, says whether the party's own command-bar routine is
  running, which is the one precondition under which the program's screen
  composer may be asked to put the screen back — and `Notes` satisfies it
  by construction, being a word on that bar. **So the reader reaches what
  the log holds and nothing else**: there is no way to name an entry the
  game has not cited, and `journal_open` is called for a row of the log
  or not at all. `host::cite_all_journal()` (§10) is how a whole store is
  read. This seam rasterizes nothing and reads no font; the program draws
  every word it shows.
- **Reflow** (#316), in the wrap and not at ingestion, so the store keeps
  the engine's lines for a correction to be written against: a single
  newline is a space; a blank line is a paragraph break and gets one
  blank row; a line ending in a hyphen joins the word after it, hyphen
  dropped, when there is a letter on each side (a guess: `WITH-` against
  `WELL-`). Cost: a list of one-line items runs together; the fix is a
  blank line between items in the correction field.
- **Each section is numbered the way its own booklet numbers it**
  (#358): decimal for entries and tales, a Roman numeral for
  proclamations, on the listing's rows and in a page's title alike.
  §3 keeps a proclamation's number as the numeral's *value* because
  comparing, sorting and keying all want a number; the writing is owed
  back here, and `machine::journal_number_as_printed()` is it — the
  mirror of the recognizer that reads the numerals the program itself
  writes, and checked against it over every number the grammar can say.
- **Transliteration** (M5-E4c, #219): the program draws one of its own
  sixty-four glyphs per byte, so on the way into the delivery buffer
  curly quotes and dashes become their plain forms, an ellipsis three
  stops, any other code point or invalid byte one visible substitute. A
  bar (`|`) becomes `I`: the font has none, and an engine reads a
  sans face's capital I standing alone as one, sixty-nine times in Secret
  of the Silver Blades' GOG edition (#670). The store is not touched.
- **The bar** (#317, #329, #330, #341, #342). The listing and a
  full-screen page carry `NEXT`, `PREV` and `EXIT` on row `0x18`, flush
  left, one space apart, each chosen by its first letter; Escape closes
  too. `NEXT` and `PREV` are only on the bar when there is a screenful to
  turn to in that direction - an empty log or a one-page entry carries
  `EXIT` alone - and a dropped word is not a gap: the rest close up, the
  same way the program's own bars do. Drawn as the program draws bars,
  in one call for the row in the message green and one more for each
  word's initial over its own cell in the bright - up to four, fewer on
  any bar that has dropped a word. There is no other key: since #346 this
  seam claims nothing at all while the reader is down.
- **The bar answers the bar keys** (#471). The reader's bars are its own,
  so the seam's point at the program's menu-bar routine cannot reach them;
  with `modern-controls` on the reader takes the keys itself. Left and Right step the
  bar's highlight over the words it has, wrapping; Return takes the lit
  command (`NEXT` and `PREV` turn the screenful, `EXIT` is Escape, which
  closes as before). A page's bar is lit from the first draw. The
  listing's is lit by its first Left or Right and not before, because
  Return there opens the row the cursor is on; Up and Down hand Return
  back to the rows. An empty log has no row, so its lone `EXIT` is lit
  and Return closes it. The highlight is the word as a white block, and over
  it its tail as a yellow one so that its key letter stays white (#483), a
  bar of one word included: it is what Return takes. A press redraws the bar and nothing else. With
  `modern-controls` off none of this exists and the reader is as it was. It is `journal_state::bar_word()` and `bar_focus()`, observation
  and never machine state.
- **`Notes` hands the highlight back** (#330): the bar routine's cursor
  group lives in the shared byte of M5-E1g (#304). `--watch 6B2B` reads
  `01` after a load, `07` from the frame `N` is pressed, `07` after the
  give-back. It is put back to what the routine was entered with, exact
  because `N` matches none of the program's own commands.
- **The listing** (#318, #319) is twenty rows and pages rather than
  scrolls: the screenful is the cursor's own page, replaced whole by
  `NEXT` and `PREV` and derived rather than kept. The cursor moves a row
  at a time inside a screenful and never slides one; `Return` opens the
  row it is on.
- **`Machine` methods** (M5-C1, #229): `journalStoreWrite`,
  `journalStoreRead`, `journalStoreStats`, `journalStoreChanged`,
  `journalStoreClearChanged`, delegating to `page/journal.mjs`. Every
  write raises `host::journal_store`'s changed flag; `journalStoreRead()`
  does not; lowering is the caller's: read the flag, write the store,
  *then* lower it.
- **Both hosts hand over the same store**: the desktop's file, read at
  the start of a run; the browser's tab, from the file input or
  `drive.mjs --journal-store`. Neither host writes to it from inside the
  game.

## 10. The cheat that cites everything (#301)

`--cite-all-journal` on the desktop and *Cite them all (cheat)* on the
dev page's journal panel, both `host::cite_all_journal()` beside
`restore_journal_log` in `hosts/common`. It fills the `Notes` listing so
a person can proof-read a whole store off the game's screen.

- It walks the store backwards (sorted by section then number, and
  `note_seen` puts each row on the front), so the listing reads Entry 1
  first, every row unread, each stamped with the machine's seeded wall
  clock.
- It clears nothing: `note_seen`'s move-up rule keeps an existing read
  flag, so a second call neither doubles nor unreads a row.
- It writes the log into the store through `set_seen`, the `journal_seen`
  service's own write, so the rows reach the sidecar beside the save
  (§6a) and survive until something replaces them or *Forget it* empties
  the drawer. With no journal ingested it does nothing and says so.
- It is a host action, not a seam, like `--forget-code-wheel`: nothing
  under `core/` moves, no host service is added, and
  `af_web_journal_cite_all` is a page export beside
  `af_web_journal_seen_restore`, not an entry point in `abi.h`.
- `journal_log_rows` went from 64 to 256 so a 99-item edition fits.

Evidence: `JournalCiteAll.*` in `hosts/common/tests/journal_store_test.cpp`
(`AWholeEditionFitsInTheLog` holds a store of the real edition's shape
with none of its words); step 7 of `hosts/sdl/cmake/run-journal.cmake`;
`tests/smoke.mjs` on the wasm module. The button has never been pressed
in a browser.

## 11. The entries that are pictures (#328)

Several entries are drawings rather than prose; an OCR engine reads only
the heading and caption off such a page. The drawing is drawn as a page
of the entry after its caption, and `NEXT` walks onto it. Ingestion is
§11.1 to §11.4; the reader is §11.5; §11.6 is the evidence.

### 11.1 Where the picture is

`journal_entry_fact::art` is a span of `journal_fragment` beside
`fragments`: a page, a stream offset, a length, the image's shape and a
rectangle, exactly like a piece of text. Rejected: a flag on a text
fragment, because four of the edition's fourteen pictures lie inside no
text rectangle of their own entry (three atlas maps crossing their
caption's columns, one drawing the width of a page).

The rule for the next edition:

- a text fragment is measured **to the column**, and **cut around the
  art**: above the drawing, and again below it where prose continues,
  with a piece that has no ink left in it dropped (#357). An engine reads
  a drawing too, and everything it makes of hand lettering arrives as the
  entry's own words — the label beside a maze's door, an engine's two
  guesses at two runes, the place names of an atlas — while the reader
  draws the picture anyway;
- a picture is measured **to its ink**, and a printed rule around the
  drawing, the drawing's title, and any label printed outside its frame
  are inside the rectangle: they are the drawing's words, not the
  entry's;
- the pieces of one entry's art are **separate pictures**, not one
  picture in pieces: an atlas of three maps is three pages.

Finding them, in two steps:

1. **The sieve.** Type has a pitch of about fourteen inked rows then a
   blank one; a picture has no blank rows while it lasts, so per column
   band a run of inked rows much longer than a line of type is a
   candidate. It is a sieve and not an answer: descenders bridge lines,
   prose produces runs of 140 rows, three pictures are 130–145 rows, and
   one (three runes, 41 rows) it cannot see at all. Look at every
   candidate and read every spread.
2. **The rectangle** is the bounding box of the ink inside a band whose
   top is below the entry's caption line. A printed rule, a row or column
   of the search area more than half ink, locates the band. Crop each
   result and look at it: the caption creeps into an ink box, and a
   drawing's own words creep out of one. A map's title and the labels
   printed outside its frame are the drawing's and belong inside the
   rectangle; a line of the drawing that falls outside it is the mistake
   to look for, and one map lost its bottom border that way (#357).

The result is in `hosts/common/src/journal_facts.cpp`. Not in the table:
the edition's legend for its map symbols, printed under its own heading
and belonging to no numbered item, so it has no key and is unreachable
from the game.

Curse's GOG edition (#585) has nine, on the entries the Steam edition
has them on, each the bounding box of its ink in a band under its
entry's heading (under the caption, for entry 4), its labels and its key
inside. Entry 1's is a row of five symbols set in the entry's second
column, and the prose is cut around it. The sieve was the ink's colour:
the drawings are printed in brown and blue, and no body rectangle has
coloured ink in it. Not in the table, as in the Steam edition: the
introduction's map, the drawings in its printed notes, and the drawing
between the tales' columns.

Curse's Steam edition has nine, on entries 1, 4, 8, 9, 17, 20, 39, 52
and 59, each an image of its own and its rectangle the part the page's
clip shows; the maps' labels are in the images. Not in the table: the
introduction's map and the three drawings in its printed notes, which
belong to no numbered item, and a drawing beside the tales that belongs
to none of them.

Secret of the Silver Blades' Steam edition has nineteen, on nineteen
entries, each an image of its own and its rectangle the part the page's
clip shows. Twelve are maps under their entry's heading, their keys and
labels in the image, on entries 1, 32, 35, 36, 38, 41, 45, 49, 52, 66,
68 and 72. Seven are drawings set in their entry's column with its prose
beside them, on entries 4, 15, 22, 25, 37, 55 and 63. Not in the table:
the rule drawn across the head of every page, and the pictures on the
booklet's other pages, which belong to no numbered item.

Pools of Darkness' Steam edition has six, each an image of its own and
its rectangle the part the page's clip shows: five maps with their keys
and labels in the image, on entries 5, 23, 36, 45 and 98, and a drawing on
entry 64. Not in the table: the band drawn across the head of every page,
and the pictures on the booklet's other pages. Its GOG edition (#692) has
the same six on the same entries, each the bounding box of its ink. Entry
36's map is not a rectangle, and the one that holds all of it holds the
end of entry 37 and entry 38's heading, title and three of its body's
four pieces as well, so those words are drawn in the picture.

Secret of the Silver Blades' GOG edition (#633) has the same nineteen,
on the same entries, each the bounding box of its ink in a box searched
around it: the twelve maps with their keys and labels inside, and the
seven drawings, which are set in their entry's column with the prose cut
around them. Two of the maps are not rectangles, and the rectangle that
holds all of one holds what is set in its notch as well: entry 38's
holds its own heading and title and entry 40's, and entry 45's its own
and entry 47's, so those words are drawn in the picture. Not in the
table, as in the Steam edition: the pictures on the booklet's other
pages.

The Krynn games' pictures are rectangles of the page scans, each the
bounding box of its ink with its key and labels inside. Champions of
Krynn has twelve on entries 13, 18, 23, 45, 62, 63, 72, 81 and 86; entry
72 is a tower of eleven floors in four pictures, three rows of floors and
the key. Death Knights of Krynn has two, on entries 37 and 44. The Dark
Queen of Krynn has four, on entries 12, 25, 52 and 64; 12 and 52 are
drawings of writing, and their words are in the picture and not in the
entry's text. Not in the table: the drawings above Champions' tales, Death
Knights' portraits, the band across the head of every page, and the
pictures on the booklets' other pages.

Gateway to the Savage Frontier has seven in both editions, maps under their
entry's heading and title and no prose, on entries 1, 7, 19, 20, 39, 58 and
61. In the GOG scans entry 7's is not a rectangle, and the one that holds
all of it holds the first letters of three lines of entry 10 as well.
Treasures of the Savage Frontier has six on four entries in both: the maps of
entries 1 and 82 with their keys, and entries 65 and 83, each a drawing with
writing under it on a torn sheet, in two pictures, because in one the
names would be too small to read. The writing of those two is in the picture
and not in the entry's text. The GOG scans are so small that the names of the
symbols in the two keys can hardly be read, on the page as in the picture.
Not in the table, in either game: the map of the region, and the portraits.

The Steam edition's fourteen are the same drawings on the same entries,
each an image of its own. Entry 37's first two maps are one image there,
cut at the blank band between them; its three map titles are type set
above the images, so they are in no picture and in no entry's text. They
are drawn by §11.2's fit from their own sizes, so the table below is the
GOG edition's.

### 11.2 What it becomes

**The box.** A page's interior is 38 cells by 20 rows: **304 x 160
pixels** at (8, 24) on the 320x200 screen. A picture is reduced to that
box once, at ingestion, and drawn whole.
`machine::journal_art_width`/`_height` are declared in core and
`static_assert`ed against the frame in `journal_reader.h`.

**The fit** allows for the display: a pixel of the 320x200 mode is a
fifth taller than wide on a 4:3 screen, so a square drawing comes out
wider in pixels. The fourteen:

| picture | printed | drawn | scale |
| --- | --- | --- | --- |
| Entry 4 | 270x269 | 193x160 | 0.71 |
| Entry 10 | 254x214 | 228x160 | 0.90 |
| Entry 15 | 251x255 | 189x160 | 0.75 |
| Entry 22 | 272x172 | 304x160 | 1.12 |
| Entry 26 | 256x220 | 223x160 | 0.87 |
| Entry 28 | 268x137 | 304x130 | 1.13 |
| Entry 29 | 247x255 | 186x160 | 0.75 |
| Entry 35 | 210x41 | 304x49 | 1.45 |
| Entry 37, first map | 577x359 | 304x158 | 0.53 |
| Entry 37, second map | 579x421 | 264x160 | 0.46 |
| Entry 37, third map | 584x814 | 138x160 | 0.24 |
| Entry 41 | 254x253 | 193x160 | 0.76 |
| Entry 42 | 502x176 | 304x89 | 0.61 |
| Entry 58 | 269x268 | 193x160 | 0.72 |

Three are drawn larger than scanned: a small drawing in a black field
reads worse than one filling the box.

**Four tones, quantized nearest, no dither**: two bits a pixel, four
pixels a byte, rows padded to a byte (`journal_art_stride`), 12,160 bytes
for the whole box. Rejected: dither, because the scan's paper is not a
flat tone and a dither speckles the whole page. A two-level threshold is
legible on all fourteen and is the fallback if the store's size ever
matters; four levels keep the hairlines the box filter has turned grey.

**Levels rather than colours.** Rejected: quantizing to the sixteen EGA
colours at ingestion, because the palette is a fact about a running
machine. The store holds tone and the reader chooses the ramp (§11.5), so
the ramp changes without invalidating an ingestion, as
`explored_reveal_radius` does (`docs/explored-overlay.md` §5).

The reduction, in `journal_picture.h`:

1. **A box filter** to the fitted shape. Rejected: nearest, because it
   loses a hairline between two sample points.
2. **Normalization onto the page's own extremes**, both ends percentiles:
   the darkest half-percent and the lightest tenth. Rejected: the raw
   extremes, because one speck of dirt sets the black point; and the
   paper's mode as the white point, because a half-ink page or a gradient
   then has no range and comes back blank. Over the real fourteen the ink
   point is 59 to 151 and the paper point 252 to 255, so a fixed black
   point would lose one end.
3. **Nearest quantization** to `journal_art_levels`.

One more step comes after the first for a picture whose row says `shaded`:
the paper of each column, the lightest quarter of it and six columns on
either side, is brought to the lightest column's. The scans of Champions of
Krynn's journal have the shadow of its spine in eight of the twelve drawings,
up to a fifth of the paper's tone, which is a level of its own without this.

Integer arithmetic throughout, and since #345 one decoder in front of it
on every target (§11.4), so a store's `fingerprint()` is stable across
builds and across hosts: two ingestions of one document report the same
hash wherever they were made.

The knobs, none needing a re-ingestion: `journal_art_levels`, the ramp,
and the fit.

### 11.3 Where it lives

In the store, as the `picture` record (§6). Rejected: a sidecar file on
the automap's pattern, because a store record rides every path the store
already has on both hosts (the `Machine` methods, the changed flag,
`drive.mjs --journal-store`, the clear on another edition,
`fingerprint()`). Cost: about 170 kilobytes packed, 230 as base64, beside
a text store of about 37.

The format is version 4; a version 3 store has no pictures and
re-ingesting adds them. There is no `corrected` beside a picture: a
better reduction is a re-ingestion.

### 11.4 Who decodes the page, and why every build now does (#345)

A `/DCTDecode` page reaches an OCR engine as its own bytes (§4a), but a
picture has no engine to hand the decoding to. `journal_page_decoder` was
built as a door for a host to fill out of something it already linked,
and what that produced was a feature one build of one host had:

- the `AMBERFOLIO_LINK_TESSERACT` desktop build made pictures out of
  Leptonica;
- a default desktop build reported `pictures=0/14` and named the filter;
- the browser had no picture path at all.

So a player who had done nothing wrong saw an entry's caption with the
map missing under it, and no way to tell that from a journal with no
drawings in it. The decoder is now `host/journal_jpeg.h`, compiled into
the library both hosts link, and every build has it;
`cmake/AmberfolioStbImage.cmake` says why it is stb_image and not the
libjpeg-turbo the OCR chain already builds.

The door itself stays, and `set_page_decoder(nullptr)` still means *no
decoder* - which is what an edition in a filter nobody has written code
for really gets, and what the probe's refusal cases are.

**One decoder, so one answer.** While Leptonica did this on one build and
nothing did it on the others, two ingestions of one document could not be
expected to agree; §11.2's note that two decoders differ on 0.37% of the
pixels by one level was about exactly that. They agree now. That same
0.37% is what checked the new decoder: stb_image's fourteen against
Leptonica's fourteen, identical shapes, no pixel more than one level
apart.

CI proves it on every target over the probe, whose `/DCTDecode` page is a
baseline JPEG this project assembles marker by marker - a hand-written
encoder and a third-party decoder agreeing on a page is a fact about both
of them (`hosts/common/tests/journal_jpeg_test.cpp`).

### 11.5 How it is drawn

Text pages are drawn by the program's own frame drawer and
`draw_string_entry` (§9). A picture has no such routine, so it is plane
surgery (`docs/seams.md` §3), on the automap's path, with a rect and a
level-to-index ramp; the packed levels are walked in place.

- **A picture is a page of the entry** after its text pages: `NEXT` walks
  from the caption into the drawing and `PREV` back. `reader_pages` in
  `journal_reader.h` is how many pages of text and how many pictures.
- **A refusal is a page too.** An entry can have pictures and no text, so
  `NOTHING WAS READ` is page one of two rather than the whole entry.
- **It is drawn whole**, in the box it was reduced to.
- **`art_ramp`** in `journal_reader.h`, ink first: the program's bright,
  its grey, its dark grey, and black, because the reader draws on a black
  ground and paper is the ground. The Dark Queen of Krynn's ground is its
  frame's own colour, and its ramp ends there.
- **It crosses on its own host service, `journal_art`**, into a buffer in
  `journal_state` on `automap.h`'s terms: twelve kilobytes of
  observation. The argument packs the citation and which picture, in the
  byte above the pair `journal_open_argument` packs. No ABI entry point:
  `serve()` is C++ inside the module on both targets.
- **Every answer carries the count**, refusals included, because the
  count is half of how many pages the reader draws. One picture crosses
  at a time; the entry's first is fetched with its text so the footer can
  say `1/2`.

**Trap: the full screen is painted in two arrivals.** A handler's own
pixels land the instant it runs; a call into the program lands when the
batch does, after the handler returns. So the arrival that turns onto a
picture page asks the program for the clear, the frame and the bar and
paints nothing; the arrival after it paints into the box. Drawn in one
pass the picture goes under the frame. `docs/seams.md` §8.4 carries it.

### 11.6 What is proven, and what is not

**In CI, on every target**, over the probe: the fit, the reduction's
three steps, the packing, both routes to the reducer, a decoder answering
the wrong page being caught, the store's round trip and refusals, and an
ingestion producing pictures with no OCR engine present
(`hosts/common/tests/journal_picture_test.cpp`, the `JournalStorePictures`
cases, `hosts/sdl/cmake/run-journal.cmake`). The reader's half, including
an entry with a drawing and no text, an atlas fetched
a page at a time, a page number outliving its entry, and the two-arrival
ordering: `tests/core/machine/seam_journal_test.cpp`'s `JournalArt` and
`JournalArtScreen`, and `hosts/common/tests/host_services_test.cpp`'s
`HostServicesArt`.

**By hand**, a **default** desktop host with `--journal` over the archive
edition and the OCR engine off:

```
journal Pool of Radiance Adventurer's Journal, archive release entries=99
journal pages decoded by stb_image
journal entries=99 extracted=99 recognized=0
journal pictures=14/14
journal store <path> entries=0 corrections=0 pictures=14
  sha256=f7e23b0bc10b0fa7e05808725ff12234b4633176766f6d7fdfb8fea6c2728807
```

Those fourteen were compared, picture by picture, with the fourteen the
linked build made out of Leptonica before #345: identical shapes, and
0.37% of the levels one step apart, which is the difference between two
JPEG decoders and nothing else (§11.4).

**And in a browser**, the built page driven headlessly over the same
document: `99 of 99 entries read by tesseract.js 6.0.1, 14 of 14
pictures`. That is the number that was zero, on the host most players
use. `reduce_entry_pictures` over the same fourteen, from greymaps of the
scans, is byte-identical to the prototype §11.2's candidates were chosen
on. The harness, the greymaps and the store stay out of the repository.

**Not proven**: nobody has looked at a picture on a display; they have
been seen only as dumped stills at 2x. The ramp's four
tones are side by side in `tests/visual/reader-art-store.txt`'s synthetic
picture and have not been judged. #270 tracks the rows.
