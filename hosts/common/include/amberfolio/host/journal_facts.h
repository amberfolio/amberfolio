// SPDX-License-Identifier: AGPL-3.0-only
//
// The journal edition fact table: where each entry's scan lives inside a
// player's own PDF (M5-E3, #174).
//
// `machine/document.h` fingerprints a document the player holds and gates
// a seam on it, and it is careful to say what it is not: "a gate is over
// bytes". This is the other half, and it is the half that reads *inside*
// one — the page an entry is on, the byte offset of the image stream that
// carries its scan, how that stream is encoded, and which rectangle of
// the decoded image is the entry itself.
//
//
// Facts, and the same rule as every other fact in this tree
// --------------------------------------------------------
//
// CONTRIBUTING.md's clean-content rule permits *facts about* an artifact
// — addresses, offsets, format descriptions, fingerprints — and forbids
// any of the artifact. Everything below is the first kind. An offset is
// where something is, not what it is; a width and a height are the shape
// of a rectangle; a fingerprint names a file without carrying a byte of
// it. No page image, no glyph, no word of the journal's text is in this
// tree or ever will be — the text a player ends up with is OCRed on the
// player's own machine, out of the player's own document, and stays
// there (`journal_store.h`).
//
// This is the same standard the interception points in `docs/seams.md`
// are held to, and it is reviewed the same way.
//
//
// An extractor, not a PDF reader
// -----------------------------
//
// The table below is what makes that possible. A general-purpose PDF
// parser would have to find the objects, resolve the cross-reference
// table, walk a page tree and interpret a content stream — a large,
// input-driven surface pointed straight at a file this project did not
// make, for a benefit nobody needs: the editions are *known*, and an
// edition nobody recognized was already refused (`journal_ingest.h`
// resolves by fingerprint before it reads a byte). So the offsets are
// facts, gathered once, and the extractor follows them
// (`journal_extract.h`).
//
// **An edition typeset as text goes one step further, and no more**
// (#398, `journal_text.h`): its content streams are interpreted, but only
// streams the table names by offset, and only their text operators and
// matrix. Still no object found, no cross-reference table, no page tree.
//
// The failure mode that leaves is the good one. A table entry that is
// wrong points at bytes that do not inflate, or inflate to the wrong
// size, and the extractor says so and stops. It cannot point at bytes
// that quietly mean something else, because the size and the shape are
// facts too and every one of them is checked.
//
//
// One row, and what it took to put it there
// -----------------------------------------
//
// This table had no rows for a stated reason: these offsets are facts
// about a document somebody has to sit down with, and nobody had. M5-E3b
// (#214) is somebody sitting down with one — the GOG release's own
// journal, fifty-eight entries in seventy-eight pieces across nine
// two-page scans, every rectangle measured off the scans and every
// number checked against the printed headings. `docs/journal.md` §3 is
// the method, so the next edition is a procedure rather than an
// archaeology.
//
// Every *other* journal is still an unrecognized edition, which is the
// fail-closed direction: the offsets are true of one file and following
// them into another produces twenty failures rather than one sentence.
// And the mechanism is still proven in CI against a synthetic document
// this project builds itself (`journal_probe.h`), because the real one
// cannot be committed and CI has never seen it.
//
// **Adding an edition is adding data**: a fingerprint that also goes into
// `known_documents()` as a `journal` (the two tables are checked against
// each other in the suite), and one `journal_entry_fact` per entry.
// `docs/journal.md` §3 is the procedure.

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "amberfolio/machine/journal.h"
#include "amberfolio/sha256.h"

namespace amberfolio::host {

/// How an entry's image stream is encoded — the PDF filter its object
/// names.
///
/// Two are implemented and the rest are named. That is deliberate and it
/// is CLAUDE.md's "log, don't fake" one level up: a filter this build
/// cannot decode is refused *by name*, so somebody fingerprinting a new
/// edition learns what their document needs rather than watching an
/// extraction produce noise. Nothing here was built on spec — an edition
/// that turns out to want `dct` gets the code the day somebody has the
/// document, and `docs/journal.md` §4 says what that code would look
/// like.
enum class journal_filter : std::uint8_t {
  /// The stream is the image's samples already.
  none,
  /// `/FlateDecode` — a zlib stream. Implemented.
  flate,
  /// `/DCTDecode` — JPEG. Not implemented.
  dct,
  /// `/CCITTFaxDecode` — group 3 or 4 fax. Not implemented.
  ccitt,
  /// `/JBIG2Decode`. Not implemented.
  jbig2,
};

/// The printable name of one, as the PDF spells it. Never null.
[[nodiscard]] const char* journal_filter_name(journal_filter which) noexcept;

/// Whether this build can get an entry under `which` as far as an engine
/// (`journal_extract.h`).
///
/// **Two different questions since #212**, and keeping them apart is what
/// lets a JPEG-paged edition work without a JPEG decoder in this tree.
/// This one is "can the pipeline carry it": `none` and `flate`, which are
/// decoded here, and `dct`, which is not — its stream goes to the engine
/// as its own bytes. `/CCITTFaxDecode` and `/JBIG2Decode` are still
/// refused by name, and still not built for on spec.
[[nodiscard]] bool journal_filter_supported(journal_filter which) noexcept;

/// Whether this build turns `which` into samples of its own.
///
/// The other half of the question above. False means the engine is handed
/// the stream unaltered and told which rectangle of it is the entry —
/// `journal_extract.h`'s `journal_scan`, and the reason the region became
/// the engine's business rather than the extractor's.
[[nodiscard]] bool journal_filter_decoded(journal_filter which) noexcept;

/// The shape of the image an entry's stream decodes to.
///
/// These are the PDF image dictionary's own entries, under this
/// project's names: `/Width`, `/Height`, `/BitsPerComponent`, the number
/// of components its `/ColorSpace` implies, and the `/DecodeParms`
/// predictor. Facts about a document's structure, in the same sense a
/// struct layout is a fact.
struct journal_image {
  /// `/Width` and `/Height`, in samples.
  std::uint32_t width{};
  std::uint32_t height{};
  /// `/BitsPerComponent`: 1 or 8. Anything else is refused.
  std::uint8_t bits_per_component{8};
  /// How many components a sample has: 1 for a gray or bilevel scan, 3
  /// for RGB. Anything else is refused.
  std::uint8_t components{1};
  /// `/DecodeParms /Predictor`: 1 (or 0) for none, 10–15 for the PNG
  /// predictors, which is what a Flate-compressed image almost always
  /// uses. TIFF's predictor 2 is refused rather than guessed at.
  ///
  /// Meaningless for a filter this build does not decode: a `/DCTDecode`
  /// stream carries no predictor and nothing here would apply one.
  std::uint8_t predictor{1};
  /// The filter the stream is under.
  journal_filter filter{journal_filter::flate};
  /// `/Decode [1 0]`, or an `/ImageMask` — the sample values run the
  /// other way, so a 1 bit is ink rather than paper. Recorded here
  /// because it is a fact about the document and applying it is not
  /// optional: OCR of an inverted page recognizes nothing.
  bool inverted{false};
  /// How many times over this build enlarges a piece of the image before an
  /// engine reads it, 1 to `journal_enlarged_max`; 0 for an image that takes
  /// the route its filter says.
  ///
  /// Anything but 0 is an image this build decodes itself, a `/DCTDecode`
  /// one included, so that every engine on every host is handed the same
  /// samples. That is what `journal_edition::line_fixes` stands on, and an
  /// engine reads letters four samples high only once they are enlarged.
  std::uint8_t enlarged{0};
};

/// The most a piece is enlarged: `journal_enlarge()` is exact in 32 bits
/// up to here.
inline constexpr std::uint8_t journal_enlarged_max = 4;

/// A rectangle of the image, in its own samples.
///
/// Of the *decoded* image where this build decodes one, and of the image
/// as the document holds it where it does not (#212) — which is the same
/// rectangle either way, because a decoder does not move pixels around.
/// That is what lets it be handed to an engine as a fact about a picture
/// this build never looked at.
///
/// The entry, and not the page: a scanned page carries a heading, a
/// number, sometimes two entries. What is OCRed is the part that is the
/// entry, because everything else on the page is text the reader (#175)
/// would have to throw away afterwards, and throwing it away afterwards
/// means guessing.
struct journal_region {
  std::uint32_t left{};
  std::uint32_t top{};
  std::uint32_t width{};
  std::uint32_t height{};
};

/// One piece of one entry's scan: where its bytes are, what shape the
/// image holding them is, and which rectangle of that image this piece
/// is.
///
/// **An entry is a list of these, not one of them** (M5-E3b, #214), and
/// the reason is the first real edition. Its entries are set in columns
/// and they *flow*: an entry runs out of column and resumes at the top of
/// the next, and four of its fifty-eight resume on the facing page — a
/// different scan, a different stream. A fact table that gave an entry
/// one rectangle could describe neither: the bounding box of two columns
/// swallows the entries between them, and the first piece alone is half a
/// sentence.
///
/// So the offset and the shape live here rather than on the entry. Most
/// fragments of most editions will repeat their neighbour's, which is the
/// price of being able to say the thing that is true.
struct journal_fragment {
  /// The page of the PDF this piece's scan is on, one-based. Nothing
  /// reads it — the offset is what the extractor follows — and it is here
  /// because it is the fact a person needs to check the row by hand.
  std::uint16_t page{};
  /// The byte offset, in the file, of the first byte of the stream's
  /// data: past the `stream` keyword and its end-of-line, and not past
  /// anything else.
  std::uint64_t offset{};
  /// `/Length` — how many bytes of encoded data there are.
  std::uint32_t length{};
  journal_image image{};
  /// Which rectangle of that image this piece of the entry is.
  journal_region region{};
  /// Whether the prose in this piece **opens a paragraph** rather than
  /// carrying on the one the piece before it ended (#361).
  ///
  /// A fragment boundary is a continuation by default, and that is the
  /// whole reason a row is a list: an entry is in pieces because it ran
  /// out of column, not because the writer stopped. So the hosts join
  /// two pieces with one newline, which the reader reflows as a space
  /// (`journal_ocr.h`), and a blank line there would be a paragraph the
  /// printed page does not have — which is what #331 was, for the length
  /// of a release.
  ///
  /// It is not *always* a continuation, and this is the exception said
  /// out loud. Two things put a paragraph break on a boundary: a
  /// paragraph that happened to end exactly where its column did, and a
  /// piece that resumes under its entry's own drawing (#357). The first
  /// edition has six of them out of eighteen boundaries, and every one
  /// reads as two sentences run together on one line without this.
  ///
  /// **Measured, like every other number in a row.** In this edition a
  /// paragraph opens with an indent, so the fact is the ink: the first
  /// line of the resuming piece starts 18 to 22 samples right of that
  /// piece's own left margin, and every boundary that continues starts
  /// within two of it. `docs/journal.md` §3 is the method.
  ///
  /// Meaningless on the first fragment of an entry, which has nothing
  /// before it to break from, and on an `art` fragment, which has no
  /// prose in it at all.
  bool begins_paragraph{false};
  /// Whether this piece was measured to one paragraph, or to a heading or a
  /// title, so that a blank line an engine puts inside it is the engine's
  /// and not the page's (`journal_correct_piece`).
  bool one_paragraph{false};
  /// Whether this piece is a heading or a title set in capitals and small
  /// capitals, which an engine reads as any mixture of the two cases. What it
  /// reads is put in capitals.
  bool capitals{false};
  /// Whether this is a picture off a page that lay open on the glass, so
  /// that its paper darkens toward the spine and the reduction has to even
  /// it out (`reduce_picture`). Off, a picture is reduced as it always was.
  bool shaded{};
};

/// One font of an edition that is **text rather than scans** (#398): the
/// name a page's `/Font` resources give it, and where its `/ToUnicode`
/// CMap stream is.
///
/// A text edition's words are not pictures of words. They are character
/// codes in a page's content stream, and the one fact that turns a code
/// into a letter is the font's `/ToUnicode` map — so that stream is
/// followed by offset like everything else here, and read by
/// `journal_text.h`. A simple font's codes are one byte each; a composite
/// font's are two, and are read when the row says so (`two_byte`).
struct journal_text_font {
  /// The resource name, without its slash: what a content stream's `Tf`
  /// operator names.
  std::string_view resource;
  /// The CMap stream's data, as `journal_fragment` states a stream's: the
  /// first byte past `stream` and its end of line, and `/Length`.
  std::uint64_t offset{};
  std::uint32_t length{};
  /// How many bytes it decodes to. A fact like an image's shape, and
  /// checked the same way: a row off by an object inflates to the wrong
  /// size and says so.
  std::uint32_t decoded{};
  journal_filter filter{journal_filter::flate};
  /// Whether the font draws **ornaments rather than words** (#555): a
  /// typesetter's dingbat set before each heading, which its map reads as
  /// a letter. A run in such a font is dropped wherever it is, exactly as
  /// a picture is: it is not the item's text. Its map is still named, so
  /// a row that points at the wrong stream still fails to inflate.
  bool ornament{false};
  /// Whether the font is a **composite** one, whose codes are two bytes
  /// each, high byte first (#609). Secret of the Silver Blades' journal is
  /// set in one face under two resources, a simple font and a composite
  /// one, line by line, so half its lines are two bytes to a letter.
  ///
  /// Only a code below 256 is read, because that is all a font's map
  /// keeps (`journal_font_map`) and all that edition's composite font
  /// uses. A run of an odd number of bytes, or a code of 256 or more, is
  /// `text_unreadable` like any other code the map does not name.
  bool two_byte{false};
  /// Whether the font's codes are **ASCII as they stand**, with no map
  /// followed: a scanner's text layer (`journal_edition::scanned_layer`),
  /// whose font has a `/ToUnicode` map that leaves out most of the codes
  /// its pages use. The four facts above are nothing for one. A code that
  /// is not a printable character is a mark the scanner had no letter
  /// for, and reads as nothing; the soft hyphen is a hyphen.
  bool ascii{false};
};

/// One page of a text edition: where its content stream is, and the
/// fonts its text is set in.
struct journal_text_page {
  /// The page, one-based, as `journal_fragment::page` counts. A text
  /// fragment names its page by this number.
  std::uint16_t page{};
  std::uint64_t offset{};
  std::uint32_t length{};
  std::uint32_t decoded{};
  journal_filter filter{journal_filter::flate};
  std::span<const journal_text_font> fonts;
};

/// A rectangle of a page **in its own text space**: PDF user space, in
/// whole points, the origin at the bottom left and `top` above `bottom`.
///
/// A run of text is inside when the point it starts from — its origin on
/// the baseline — is: `left <= x < right` and `bottom <= y < top`.
/// Whole points are enough because lines are ten points apart and a box
/// is drawn in the gaps, never through a baseline.
///
/// **`left` is the column's margin**, not just its edge, and it is read:
/// a line that starts more than `journal_text_indent` points right of it
/// opens a paragraph (`journal_text.h`).
struct journal_text_box {
  std::int32_t left{};
  std::int32_t bottom{};
  std::int32_t right{};
  std::int32_t top{};
};

/// One piece of one item of a text edition: a page and a box on it.
///
/// The same idea as `journal_fragment` — an item flows out of its column
/// and resumes in the next, so it is a list of these in reading order —
/// with none of an image's facts, because there is no image.
struct journal_text_fragment {
  std::uint16_t page{};
  journal_text_box box{};
  /// Whether this piece **opens a paragraph** rather than carrying on the
  /// one the piece before it ended (#609): `journal_fragment`'s flag of
  /// the same name, for a text edition whose paragraphs are not indented.
  ///
  /// Where a paragraph opens with an indent the first line of a piece
  /// says which it is, and nothing is tabled (`journal_text.h`). Where a
  /// paragraph is set apart by space instead (`journal_edition::
  /// paragraph_gap`), the space is not there at the head of a column, so
  /// the boundary is measured another way and written down here.
  /// `docs/journal.md` §3a is the method.
  ///
  /// Meaningless on the first piece of an item, which the suite checks.
  bool begins_paragraph{false};
};

/// One place where a scanner's text layer does not say what is printed
/// (`journal_edition::scanned_layer`): at byte `at` of the text the boxes
/// read as, `read` stands where the page has `printed`.
///
/// A letter or a mark and never a word: both are what one confusion is,
/// a `Q` for a swash `G` or an `m` for an `rn`, and the suite holds them
/// to `journal_text_fix_max` bytes. Either may be empty, for a mark the
/// scanner missed or one it made up. A blank line is a paragraph break,
/// so a break the layer's uneven baselines hide or invent is one of these
/// too.
struct journal_text_fix {
  std::uint16_t at{};
  std::string_view read{};
  std::string_view printed{};
};

/// The most bytes either side of a `journal_text_fix` may have.
inline constexpr std::size_t journal_text_fix_max = 5;

/// One place where an engine misreads a line of a scan
/// (`journal_edition::line_fixes`): in the line that reads as something whose
/// `journal_reading_check()` is `line`, at byte `at`, `read` stands where the
/// page has `printed`.
///
/// Keyed by the reading and not by where the line is, because the reading is
/// what a correction is of. Two versions of an engine read some lines two
/// ways and each way has its rows; a line read some third way has none and is
/// left as it was read, so a row can never spoil a reading nobody measured.
///
/// Both sides are held to `journal_text_fix_max` bytes, as a scanner's are. A
/// `read` that is the line's own end joins the line to the next, which is
/// how a compound broken at its hyphen keeps it: a hyphen left at the end of a
/// line is the column's, and the reader drops it.
struct journal_line_fix {
  std::uint32_t line{};
  std::uint8_t at{};
  std::string_view read{};
  std::string_view printed{};
};

/// Which of the journal's numbered sections an item is in.
///
/// `machine::journal_kind`, not a second spelling of it: the recognizer
/// that decides a kind is in core (`machine/journal.h`), the host callout
/// carries one, and a table that named them differently would be a table
/// somebody has to translate. See that header for why a number alone does
/// not identify anything.
using journal_kind = machine::journal_kind;
using machine::journal_kind_from_name;
using machine::journal_kind_name;

/// One item of one edition: which section it is in, which number it is,
/// and where its scan is — in as many pieces as the page it was printed
/// on needed.
struct journal_entry_fact {
  /// Which section it is in. See `journal_kind`: without this the number
  /// below is ambiguous.
  journal_kind kind{journal_kind::entry};
  /// The number the game itself uses when it tells a player to read an
  /// entry. The store is keyed by this *and the kind*, not by the order
  /// of this table, so an edition that prints its entries out of order is
  /// a table that is out of order and nothing else.
  ///
  /// A proclamation's number is the value of its Roman numeral, and they
  /// are neither contiguous nor low: the first real edition's run from 59
  /// to 214 with gaps.
  std::uint16_t number{};
  /// Its pieces, **in reading order**: what an engine reads out of them
  /// is joined in this order, so a table whose fragments are out of order
  /// is an entry whose sentences are.
  ///
  /// Empty for a row of an edition that is text (`text` below); the
  /// suite checks every row has one or the other.
  std::span<const journal_fragment> fragments{};
  /// The rectangles of this entry that are **pictures** rather than words
  /// (#328), in the order they are printed. Usually none.
  ///
  /// **A second field rather than a flag on a fragment**, and the reason
  /// is measurement rather than tidiness. A picture's rectangle is not
  /// the entry's: of the fourteen in the one tabled edition, four are
  /// inside no text rectangle of their own entry at all — an atlas's
  /// three maps, each crossing the printed columns its caption is set
  /// in, and one drawing that runs the whole width of a page under a
  /// caption set in one column. A fragment list that had to be
  /// partitioned into words and art could describe none of them, and
  /// neither could a single rectangle per entry, which is the same
  /// argument `fragments` itself won.
  ///
  /// It is also a different *kind* of rectangle. A text fragment is
  /// measured to the column, because everything outside it is prose the
  /// reader would have to throw away; a picture is measured to its ink,
  /// because everything outside it is paper the reader would have to
  /// draw. `docs/journal.md` §11 is the method.
  ///
  /// The pieces of one entry's art are separate pictures and not one
  /// picture in pieces — an atlas is three maps and the reader turns a
  /// page between them — which is the other way this differs from
  /// `fragments`, whose pieces are joined.
  std::span<const journal_fragment> art{};
  /// Where the item is, **for an edition whose words are text** (#398):
  /// its pieces in reading order, in place of `fragments`. A row has one
  /// or the other and never both — the suite checks — because an item is
  /// either read off a picture by an engine or read out of the document.
  std::span<const journal_text_fragment> text{};
  /// The SHA-256, as 64 lowercase hex characters, of the UTF-8 this build
  /// reads out of `text` (`journal_text.h`). Empty for a scanned row.
  ///
  /// **A digest and never the words**: it names a text without carrying
  /// any of it, which is what CONTRIBUTING.md permits. It is what makes
  /// "exact" a claim rather than a hope — a read that comes out a byte
  /// different, on any build or either host, is refused with a sentence
  /// rather than stored.
  std::string_view text_sha256{};
  /// Where the document's text is not what its page has printed, in
  /// order and none overlapping (`journal_text_fix`). Applied before the
  /// digest is taken, so the digest is of the corrected text. Empty for
  /// every edition but one that is a scanner's text layer.
  std::span<const journal_text_fix> fixes{};
};

/// One journal edition this build knows the insides of.
struct journal_edition {
  /// The SHA-256 of the whole file, as 64 lowercase hex characters — the
  /// same spelling `machine::document_edition` uses, and for a recognized
  /// edition the *same value*: an edition here must be a `journal` there,
  /// which the suite checks.
  std::string_view fingerprint;
  /// The name a host prints.
  std::string_view name;
  /// The program this is the journal of: that program image's SHA-256 as
  /// `machine::edition` spells it (#584). The game cites an item by
  /// section and number, and entry 12 of one game's journal is not entry
  /// 12 of another's, so a store is the text of one program's journal and
  /// is read for no other (`journal_owner_of()`). Empty for an edition of
  /// no program, which is the probe's.
  std::string_view program{};
  /// Its entries. Not required to be sorted, and not required to be
  /// every entry the document has — an edition half-tabled is an edition
  /// whose other half a player has not got yet, which is a better answer
  /// than none.
  std::span<const journal_entry_fact> entries;
  /// The pages whose content streams hold its words, for an edition that
  /// is **text rather than scans** (#398). Empty for a scanned edition.
  std::span<const journal_text_page> pages{};
  /// How far below the line before it a line has to be set, in points, to
  /// open a paragraph, for a text edition whose paragraphs are **set
  /// apart rather than indented** (#609). Zero for an edition whose
  /// paragraphs are indents and nothing else.
  ///
  /// More than this many points between two baselines in one box is a
  /// paragraph break. Secret of the Silver Blades' journal sets a
  /// paragraph's lines 11 or 11.5 points apart and everything that opens
  /// one 13.83 or more below the line before it, with nothing between.
  std::uint16_t paragraph_gap{0};
  /// Whether its text is **a scanner's**: pages of scans, each with the
  /// words a scanner's software read off it laid over the scan in an
  /// invisible font. The words are read by the same route as a typeset
  /// edition's, and its lines are put together by three rules of their
  /// own (`journal_text.h`), because a scanner's baselines wander, its
  /// runs stand for the spaces between them, and the hyphen a line was
  /// broken with is part of the line.
  bool scanned_layer{false};
  /// Whether a scanner's layer **writes the spaces between its words**
  /// (`scanned_layer`). Off, a run boundary between two words is a space
  /// the layer left out; on, every space is in a run and a boundary is
  /// nothing, because the layer starts runs inside words as well.
  bool layer_spaces{false};
  /// What the pinned engines misread in this edition's scans, line by line,
  /// in order of `line` and then of `at`. Empty for an edition measured
  /// without, and for one no engine reads.
  std::span<const journal_line_fix> line_fixes{};

  /// Whether this edition's words are read out of the document itself,
  /// with no OCR engine anywhere (`journal_text.h`).
  [[nodiscard]] bool reads_own_text() const noexcept { return !pages.empty(); }
};

/// Every journal edition this build knows the insides of. Pool of
/// Radiance's two: the archive release's, which is scans (#214), and the
/// Steam release's, which is text (#398). Curse of the Azure Bonds'
/// two: the Steam release's, text (#555), and the GOG release's, scans
/// (#585). Secret of the Silver Blades' two: the Steam release's, text
/// (#609), and the GOG release's, scans (#633). And Pools of Darkness'
/// two: the Steam release's, text, and the GOG release's, scans (#692).
/// The three Krynn games' two each, scans with a scanner's text layer
/// that both stores sell alike but for where its streams are.
/// Gateway to the Savage Frontier's two: the Steam release's, text, and the
/// GOG release's, scans this build enlarges. And Treasures of the Savage
/// Frontier's: the Steam release's, a scanner's text layer, and the GOG
/// release's, scans this build enlarges.
/// Every other journal is reported as an unrecognized edition until
/// somebody sits down with one, which is the fail-closed direction
/// `machine/document.cpp` describes for the gate.
[[nodiscard]] std::span<const journal_edition> known_journals();

/// The edition `digest` names within `table`, or null.
///
/// `table` is a parameter rather than always `known_journals()` because
/// the probe (`journal_probe.h`) is a synthetic edition of a synthetic
/// document, and a check that had to reach into the shipped table to run
/// would be a check that changed what a player's build knows.
[[nodiscard]] const journal_edition* find_journal(
    std::span<const journal_edition> table,
    const sha256_digest& digest) noexcept;

/// The same, over the shipped table.
[[nodiscard]] const journal_edition* find_journal(
    const sha256_digest& digest) noexcept;

/// Whose journal a store's text is, to the program that is running
/// (#584).
enum class journal_owner : std::uint8_t {
  /// Nobody this build knows: no edition recorded, an edition that is not
  /// in the table, or one that names no program. A store somebody wrote
  /// by hand, and every store the session library replays over. It is
  /// read as it always was.
  unknown,
  /// The running program's own journal.
  this_program,
  /// The journal of another program this build knows. Its numbers are
  /// that game's, and a reader that opened them here would show one
  /// game's entry under the other's citation.
  another_program,
};

/// The program the edition `edition` spells (64 hex characters, as a
/// store records it) is the journal of: that program's fingerprint, or
/// nothing for an edition `table` does not have or one of no program.
[[nodiscard]] std::string_view journal_program_of(
    std::span<const journal_edition> table, std::string_view edition) noexcept;

/// The same, over the shipped table.
[[nodiscard]] std::string_view journal_program_of(
    std::string_view edition) noexcept;

/// Whose journal the edition `edition` spells (64 hex characters, as a
/// store records it) is, to the program whose image hashes to `program`.
[[nodiscard]] journal_owner journal_owner_of(
    std::span<const journal_edition> table, std::string_view edition,
    const sha256_digest& program) noexcept;

/// The same, over the shipped table.
[[nodiscard]] journal_owner journal_owner_of(
    std::string_view edition, const sha256_digest& program) noexcept;

/// The most entries one edition may have, and the most bytes of text one
/// entry's OCR may produce (`journal_store.h` enforces the second).
///
/// Bounds rather than trust: the first is a sanity limit on a fact table
/// somebody edits by hand, the second is what stops a store file from a
/// later version — or from somebody else — being read into unbounded
/// memory. Both are far above anything a real journal wants.
inline constexpr std::size_t journal_max_entries = 512;
inline constexpr std::size_t journal_max_entry_bytes = std::size_t{64} * 1024;

}  // namespace amberfolio::host
