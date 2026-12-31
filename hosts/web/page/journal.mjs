// SPDX-License-Identifier: AGPL-3.0-only
//
// The browser half of the journal's ingestion (M5-E3, #174).
//
// The module does the reading: it hashes the document, looks the edition
// up, follows each entry's offset, inflates the stream, undoes the
// predictor and crops the region (`hosts/common/.../journal_extract.h`).
// What is left for this file is the part that can only happen in a
// browser — running an OCR engine that is JavaScript — and the loop that
// puts the two together.
//
// DOM-free, like host.mjs and for the same reason: `ctest --preset wasm`
// imports it under node, where there is no `document`. What it does touch
// is `fetch`, a canvas of `document`'s and `localStorage`, and all three
// are behind a guard — the engine is optional, and so is a browser that
// will keep anything. The storage functions take the drawer as an
// argument for the same reason, so that the smoke check can hand them one.
//
//
// The engine: pinned, served from here, never a CDN
// ------------------------------------------------
//
// `.tesseract-js-version` pins tesseract.js the way `.emscripten-version`
// pins emsdk. `scripts/fetch-ocr-engine.py` fetches it, its wasm core and
// its language data into the build tree beside this file, and nothing is
// committed — the same arrangement the conformance vectors have.
//
// **The deployed page does not reach a CDN at runtime.** #174 permits it
// only if the page says so, and a page that quietly fetched several
// megabytes of somebody else's JavaScript the moment a player picked a
// file would be doing something a player did not ask for and could not
// see. So the loader looks in one place — `ENGINE_URL`, beside the module
// — and when it is not there it says exactly that, names the version, and
// names the script that fetches it. An ingestion then still runs: every
// entry is decoded, nothing is recognized, and the page reports both
// numbers.
//
//
// Why the loop is inverted here and not on the desktop
// ---------------------------------------------------
//
// The desktop's engine is a program this project runs and waits for, so
// the whole ingestion is one call (`journal_ingester::run`). tesseract.js
// is asynchronous, so the C++ side cannot drive it; this file drives the
// C++ side instead — extract entry *i*, recognize its pixels, hand the
// text back, next — which is the shape `journal_ingest.h` was written for
// and says so.
//
//
// Which of these exports are a page's (#288)
// ------------------------------------------
//
// A consumer of the release bundle transcribes this module's surface and
// asserts the names on the pinned copy, so it needs to know which of them
// it is meant to be holding. Three groups:
//
// - **A page's.** The ingestion and what a reader asks of it, and the one
//   surface a host that is not this repository's dev page is expected to
//   call: `loadEngine`, `ENGINE_URL`, `ENGINE_HINT`, `ENGINE_VERSION_FILE`
//   and `engineVersion`; `ingestJournal` and `TEXT_ENGINE`;
//   `JOURNAL_KINDS`, `journalKind`,
//   `journalNumber` and `journalCitation`; `journalText`,
//   `correctJournalEntry`, `clearStore`; `troubleName` and `JOURNAL_OK`.
// - **The dev page's drawer and panel.** How *this* repository's page
//   happens to persist a store in a browser and what its journal panel
//   offers, none of which another host has to copy: `JOURNAL_STORE_KEY`,
//   `browserStorage`, `keepStore`, `storedStore`, `restoreStore`,
//   `forgetStore`, and `citeAllJournal` (the #301 cheat).
// - **Apparatus.** What `tests/smoke.mjs` and the tooling look inside
//   with, and what the ingestion itself is built out of; nothing here is
//   a promise: `probeDocument`, `textProbeDocument`, `probeEngine`,
//   `hashBytes`, `hashPixels`,
//   `currentScan`, `currentImage`, `wordsWithin`, `readWithin`,
//   `readPiece`, `joinPieces`, `wordCount`, `DOUBTFUL_CONFIDENCE`,
//   `PAGE_SCALE`,
//   `JOURNAL_GRAY`, `JOURNAL_JPEG`.
//
// The store's own six are in none of them, because a page should not be
// calling them here at all: `serializeStore`, `readStore`, `storeStats`,
// `storeChanged`, `clearStoreChanged` and `restoreSeen` are on `Machine`
// as `journalStoreWrite`, `journalStoreRead`, `journalStoreStats`,
// `journalStoreChanged`, `journalStoreClearChanged` and
// `journalSeenRestore` (#229, #288). They stay exported because host.mjs
// delegates to them and because a caller driving the module by hand may
// want them; a save layer built on the facade wants the facade.

/// Where the engine is looked for. One place, beside the page's own
/// files, and no fallback: see this file's top comment.
///
/// **It resolves against the page, not against this module**, so a host
/// that is not the dev page — one serving the bundle under a versioned
/// prefix, say — says where its own copy is with
/// `loadEngine({ url })`, which is what that argument is for (#287). The
/// engine rides on a Release as `vendor-tesseract.tar.gz` and unpacks to
/// `vendor/tesseract/`, described under `engine` in `manifest.json`; a
/// site that puts it under `<origin>/emulator/<tag>/vendor/tesseract/`
/// passes that path here and nothing leaves the origin.
export const ENGINE_URL = './vendor/tesseract/tesseract.min.js';

/// What `scripts/fetch-ocr-engine.py` puts there, so the message a player
/// sees names the thing they have to run.
export const ENGINE_HINT =
  'this build ships without one; a local build can fetch the pinned' +
  ' tesseract.js with scripts/fetch-ocr-engine.py';

/// What a store read out of an edition typeset as text says for its
/// engine (#398): `host::journal_text_engine`, the module's own words.
/// Such an edition is read out of the document with no engine at all, so
/// a page that sees this in a report has fetched nothing to get it.
export const TEXT_ENGINE = 'document text';

/// `journal_trouble::none`. Every journal call in the module answers one
/// of that enum's values rather than an `AF_*` code, because each of the
/// dozen reasons is a different sentence a player needs (hosts/web/src/
/// main.cpp says so); zero is the only one that is not a problem.
export const JOURNAL_OK = 0;

/// Read one of the module's "write a NUL-terminated string into my
/// buffer" answers. The same two-call shape host.mjs's own `#text` uses:
/// ask with null for the length, allocate, ask again.
function readText(module, call) {
  const length = call(0, 0);
  if (length === 0) return '';
  const scratch = module._malloc(length + 1);
  if (scratch === 0) throw new Error('out of wasm heap while reading a string');
  try {
    const written = call(scratch, length + 1);
    const bytes = module.HEAPU8.subarray(scratch, scratch + written);
    // UTF-8: unlike every other string that crosses this boundary, this
    // one is a transcription of a printed page and may carry anything
    // the engine read.
    return new TextDecoder().decode(bytes);
  } finally {
    module._free(scratch);
  }
}

/// Put `text` into linear memory as NUL-terminated UTF-8 and call `use`.
function withUtf8(module, text, use) {
  const bytes = new TextEncoder().encode(String(text ?? ''));
  const scratch = module._malloc(bytes.length + 1);
  if (scratch === 0) throw new Error('out of wasm heap while passing a string');
  try {
    module.HEAPU8.set(bytes, scratch);
    module.HEAPU8[scratch + bytes.length] = 0;
    return use(scratch, bytes.length);
  } finally {
    module._free(scratch);
  }
}

/// The module's own words for a trouble code, so a browser and a terminal
/// describe one finding identically.
export function troubleName(module, code) {
  return readText(module, (out, cap) =>
    module._af_web_journal_trouble_name(code, out, cap),
  );
}

/// What piece `which` of the last extraction says, given what an engine
/// read in it.
function pieceText(module, which, read) {
  if (read === '') return read;
  return withUtf8(module, read, (at) =>
    readText(module, (out, cap) =>
      module._af_web_journal_part_text(which, at, out, cap),
    ),
  );
}

/// The bitmap the last `extract` produced, as an `ImageData` an OCR
/// engine will take.
///
/// The view is re-derived on every call and never kept: a `_malloc`
/// anywhere may have grown linear memory, which detaches every existing
/// typed array (abi.h's own warning about the framebuffer). And it is
/// copied out rather than viewed, for the same reason plus one more —
/// the module reuses one buffer per entry, so a view would show the next
/// page's pixels by the time an asynchronous engine got round to reading
/// it.
///
/// A real `ImageData` where there is one, and the same three fields
/// otherwise: node has no such constructor and the smoke check runs
/// there. Nothing downstream needs more than `{ width, height, data }`,
/// and the canvas the engine is handed — which does need the real thing —
/// is only made by the browser engine.
/// Which shape the last extraction produced (#212).
export const JOURNAL_GRAY = 0;
export const JOURNAL_JPEG = 1;

/// The entry's scan: its pieces, in reading order.
///
/// `{ kind: 'gray', parts: [{ image }] }` for a page this module decoded,
/// already cropped; `{ kind: 'jpeg', parts: [{ bytes, region }] }` for one
/// it did not, where the bytes are a whole page and the region is the part
/// of it that is this piece of the entry
/// (`hosts/common/.../journal_ocr.h` says who applies it). Null when the
/// last extraction produced nothing.
///
/// Usually one piece. An edition whose entries flow between columns has
/// more (#214), and what an engine reads out of them is joined in this
/// order.
///
/// Every piece also carries `beginsParagraph` (#361): whether the prose
/// in it opens a paragraph rather than carrying on the one the piece
/// before it ended. A boundary is a continuation by default and six of
/// the one measured edition's eighteen are not, and no engine reading
/// one rectangle at a time could tell — so the fact comes out of the
/// fact table, and this is where it crosses.
///
/// The bytes are **copied** out of the module's heap. A typed array over
/// wasm memory is detached the moment that memory grows, and the next
/// thing this page does with a scan is hand it to an asynchronous engine
/// — so a view would be a use-after-free with a stack trace in somebody
/// else's library.
///
/// And `correct`, which turns what an engine read in the piece into what
/// the piece says: the module's own rule and the fact table's own
/// corrections (`journal_correct_piece`), so that both hosts make them the
/// same way. It asks about the scan the module is holding, so it is called
/// before the next entry is extracted.
export function currentScan(module) {
  const count = module._af_web_journal_part_count();
  if (count === 0) return null;
  const jpeg = module._af_web_journal_encoding() === JOURNAL_JPEG;
  const parts = [];
  for (let i = 0; i < count; ++i) {
    if (jpeg) {
      const size = module._af_web_journal_encoded_size(i);
      if (size === 0) return null;
      const at = module._af_web_journal_encoded_bytes(i);
      parts.push({
        bytes: module.HEAPU8.slice(at, at + size),
        region: {
          left: module._af_web_journal_region_left(i),
          top: module._af_web_journal_region_top(i),
          width: module._af_web_journal_region_width(i),
          height: module._af_web_journal_region_height(i),
        },
        beginsParagraph: module._af_web_journal_part_begins_paragraph(i) !== 0,
        correct: (read) => pieceText(module, i, read),
      });
    } else {
      const image = currentImage(module, i);
      if (image === null) return null;
      parts.push({
        image,
        beginsParagraph: module._af_web_journal_part_begins_paragraph(i) !== 0,
        correct: (read) => pieceText(module, i, read),
      });
    }
  }
  return { kind: jpeg ? 'jpeg' : 'gray', parts };
}

/// The words of `data` that fall inside `region`, as lines — `readWithin`
/// without the numbers, for a caller that wants only the text.
export function wordsWithin(data, region) {
  return readWithin(data, region).text;
}

/// Under this, a word is one the engine was not sure of.
///
/// The same sixty `journal_ocr.h` carries, on the same 0-100 scale, and
/// the same measurement behind it (#315): it is where the flag's
/// precision was still about three quarters on the two real entries that
/// were scored by hand, and where the share of a whole edition's words it
/// picks out fell from a quarter to a twentieth once page segmentation was
/// right. Both hosts have to use one number or two players comparing
/// their ingestions would be comparing different things.
export const DOUBTFUL_CONFIDENCE = 60;

/// How far past the column's margin a line has to start before it counts
/// as indented, as a fraction of a line's own height; and how short of
/// the column a line has to fall before it can be a paragraph's last one
/// when it does not end in a stop. `tsv_words.h` argues for both, and the
/// desktop's filter carries the identical pair.
const INDENT_OF_LINE_HEIGHT = 0.6;
const SHORT_LINE_OF_COLUMN = 0.75;

/// Whether a line ends a sentence, allowing for a closing quote after the
/// stop. A colon counts: the journal's headings end in one.
function endsASentence(text) {
  return /[.!?:]["')\]]?$/.test(text);
}

/// Whether `here` opens a new paragraph after `before`.
///
/// **The engine's blocks are trusted and its paragraphs are not** (#345).
/// A new block is a different region of the page - a heading over a
/// column, one column beside another - and it breaks. Inside a block the
/// break comes from the printed page instead: a paragraph opens on an
/// indented line whose predecessor ended, with a stop or well short of
/// the column.
///
/// The engine's paragraphs looked like the right signal and were not. On
/// the shipped edition they split a single printed paragraph wherever the
/// engine had failed to read the first word of a line - the line then
/// looks indented to it, exactly as it does to the rule below, and the
/// difference is that this one also asks whether the line before it had
/// finished. `margin` and `edge` are the column's own sides, off the
/// lines that were kept rather than off the rectangle.
function opensParagraph(before, here, margin, edge, unit) {
  const column = edge - margin;
  const ended =
    endsASentence(before.text) ||
    (column > 0 && before.right - margin < column * SHORT_LINE_OF_COLUMN);
  if (!ended) return false;
  return (
    here.block !== before.block ||
    here.left - margin > unit * INDENT_OF_LINE_HEIGHT
  );
}

/// The words of `data` that fall inside `region`, as lines, and what the
/// engine thought of them.
///
/// tesseract.js reports a `bbox` per word for the same reason Tesseract's
/// `tsv` output does, so this is the browser's half of one rule written
/// once in `journal_ocr.h`: an encoded scan is a whole page, and the
/// entry is a rectangle of it. A word counts as inside when its centre
/// is, which is what gives the same answer a crop would have.
///
/// **`region` may be null**, which keeps every word — the decoded path,
/// where the image already is the entry and there is nothing to filter
/// (#315).
///
/// **The shape it reads is the pinned version's, measured.** tesseract.js
/// 6 answers `data.blocks[].paragraphs[].lines[].words[]`, and only when
/// the recognition asked for `{ blocks: true }`; the flat `data.words`
/// this used to read was the previous major's and is not there any more.
/// That is the difference between "0 of 99 entries read" and a journal —
/// the first real page anybody put through this page found it (#306) —
/// so `data` without a `blocks` array is refused with a sentence rather
/// than read as an empty page, and a line is the engine's own grouping
/// rather than a guess from word identity.
///
/// **The quality is over the words that were kept**, never over the whole
/// page: on an encoded scan most of what the engine read is a different
/// entry, and a confidence averaged over those would be a number about
/// somebody else's page.
///
/// **And the paragraphs are the page's, not the engine's** (#331, #345).
/// The reader's reflow honours exactly one break — a blank line, which it
/// draws as a paragraph (#316) — and reads a single newline as a space,
/// because an engine emits one per *printed* line. So where the blank
/// lines fall is the whole of how an entry reads, and `opensParagraph()`
/// above is the rule that decides it: a space between two words of a
/// line, one newline between two printed lines, and a blank line where a
/// paragraph opened.
///
/// The break is only ever put **between** two lines that both kept
/// something, and that is what keeps the two wrong breaks out: a
/// rectangle that clips a block in half gains none at the crop, and the
/// join between two *fragments* of one entry is the caller's single
/// newline, because entries flow out of a column onto the facing page and
/// a break there would be a paragraph the printed page does not have.
export function readWithin(data, region) {
  const blocks = data?.blocks;
  if (!Array.isArray(blocks)) {
    throw new Error(
      'tesseract.js answered no blocks, so there is nothing to keep by' +
        ' rectangle - the pinned version and the shape this page reads' +
        ' have parted (journal.mjs, wordsWithin)',
    );
  }
  const right = region ? region.left + region.width : 0;
  const bottom = region ? region.top + region.height : 0;
  // Gathered before anything is joined, because the rule that puts the
  // blank lines in is about the column and not about one word: the
  // margin, the far edge and the size of the type are facts about every
  // line that was kept, and none is known until the last one is.
  const rows = [];
  let words = 0;
  let doubtful = 0;
  let total = 0;
  let block = 0;
  for (const one of blocks) {
    ++block;
    for (const paragraph of one?.paragraphs ?? []) {
      for (const line of paragraph?.lines ?? []) {
        const kept = [];
        let left = 0;
        let far = 0;
        let height = 0;
        for (const word of line?.words ?? []) {
          const box = word?.bbox;
          const text = word?.text ?? '';
          if (!box || text === '') continue;
          if (region) {
            const cx = (box.x0 + box.x1) / 2;
            const cy = (box.y0 + box.y1) / 2;
            if (cx < region.left || cx >= right || cy < region.top || cy >= bottom) {
              continue;
            }
          }
          if (kept.length === 0) left = box.x0;
          else left = Math.min(left, box.x0);
          far = Math.max(far, box.x1);
          height = Math.max(height, box.y1 - box.y0);
          kept.push(text);
          // A word whose confidence the engine did not give counts
          // towards nothing: this page has no opinion about it, and
          // averaging it in as a zero would say the engine was sure it
          // was wrong.
          if (typeof word.confidence === 'number') {
            ++words;
            total += word.confidence;
            if (word.confidence < DOUBTFUL_CONFIDENCE) ++doubtful;
          }
        }
        if (kept.length > 0) {
          rows.push({ block, left, right: far, height, text: kept.join(' ') });
        }
      }
    }
  }

  // The column, off the lines that were kept, and then the reading. A
  // break falls only *between* two lines that were kept, so a rectangle
  // that clips a block gains none at the crop and a reading never opens
  // or ends on one.
  const lines = [];
  if (rows.length > 0) {
    const margin = Math.min(...rows.map((row) => row.left));
    const edge = Math.max(...rows.map((row) => row.right));
    // The median, because one line of a column can be a heading in a
    // larger face, or a box the engine drew around a speck, and a mean
    // would take either seriously.
    const heights = rows.map((row) => row.height).sort((a, b) => a - b);
    const unit = heights[Math.floor(heights.length / 2)];
    lines.push(rows[0].text);
    for (let i = 1; i < rows.length; ++i) {
      if (opensParagraph(rows[i - 1], rows[i], margin, edge, unit)) lines.push('');
      lines.push(rows[i].text);
    }
  }

  return {
    text: lines.join('\n'),
    quality: {
      known: words > 0,
      words,
      doubtful,
      confidence: words > 0 ? total / words : 0,
    },
  };
}

/// What one piece of a carried page reads: the words of the page's
/// reading inside `region`, and when there are none, the words of
/// `region` read **on its own** (#585).
///
/// The page is read with automatic segmentation, and that is right for a
/// two-page spread (#315), but the segmentation decides what is text
/// before anything is recognized. A heading set close above its own
/// drawing can go into the drawing's region, and an engine does not read
/// what it has called a picture: on Curse of the Azure Bonds' GOG
/// edition the engine read nothing at all where entry 39's heading is,
/// on a page it read 785 words of, and that heading is the whole of the
/// entry's text. The same rectangle handed over as one block, which is
/// how the linked desktop engine reads every piece (`SetRectangle`),
/// reads it.
///
/// `alone` is an async function answering the engine's reading of the
/// rectangle by itself, in the page's coordinates; it is asked only when
/// the page's reading kept nothing there, so a piece that read is read
/// exactly as it was. `again` in the answer says which one this is.
export async function readPiece(data, region, alone) {
  const got = readWithin(data, region);
  if (got.text !== '' || typeof alone !== 'function') {
    return { ...got, again: false };
  }
  return { ...readWithin(await alone(), region), again: true };
}

/// Join the pieces of one entry into the reading the store keeps.
///
/// `read` is `{ text, opens }` per piece that read something, in
/// reading order. **One** newline between two of them, and that is a
/// decision rather than a default (#331): an entry is a list of
/// rectangles because entries *flow* — out of a column, onto the
/// facing page, sixteen of the first edition's fifty-eight in more
/// than one piece — so a fragment boundary is a continuation, and the
/// reader reads one newline as a space.
///
/// **Unless the fact table says otherwise** (#361), which six of that
/// edition's eighteen boundaries do: a paragraph that ended exactly
/// where its column did, or a piece that resumes under its entry's
/// own drawing (#357). There the join is a blank line, which the
/// reader draws as a paragraph; without it the sentence before the
/// break and the sentence after it come out on one line.
///
/// Out here rather than inside the engine that calls it because no
/// real engine runs in CI, and this is the half of a reading that is
/// not the engine's: `hosts/common/.../journal_ocr.h`'s
/// `journal_join_piece` is the rule the desktop's two engines share,
/// and `tests/smoke.mjs` runs this one. It differs there in one way
/// only, said out loud in that header: a desktop engine fails an entry
/// whose piece read nothing, where this one drops the piece and carries
/// its break onto the next.
export function joinPieces(read) {
  let text = '';
  for (const piece of read) {
    if (piece.text === '') continue;
    if (text !== '') text += piece.opens ? '\n\n' : '\n';
    text += piece.text;
  }
  return text.replace(/\s+$/, '');
}

/// An engine's reading of `part` as the module corrects it, or as it is
/// for a scan that carries no way to ask.
function corrected(part, text) {
  return typeof part.correct === 'function' ? part.correct(text) : text;
}

/// How many words `data` carries at all, so that a rectangle that kept
/// none of them can say whether the page was blank or the rectangle was.
export function wordCount(data) {
  let count = 0;
  for (const block of data?.blocks ?? []) {
    for (const paragraph of block?.paragraphs ?? []) {
      for (const line of paragraph?.lines ?? []) {
        for (const word of line?.words ?? []) {
          if ((word?.text ?? '') !== '') ++count;
        }
      }
    }
  }
  return count;
}

export function currentImage(module, which = 0) {
  const width = module._af_web_journal_image_width(which);
  const height = module._af_web_journal_image_height(which);
  if (width === 0 || height === 0) return null;
  const at = module._af_web_journal_image_bytes(which);
  const gray = module.HEAPU8.subarray(at, at + width * height);
  const rgba = new Uint8ClampedArray(width * height * 4);
  for (let i = 0; i < gray.length; ++i) {
    const v = gray[i];
    rgba[i * 4] = v;
    rgba[i * 4 + 1] = v;
    rgba[i * 4 + 2] = v;
    rgba[i * 4 + 3] = 255;
  }
  if (typeof ImageData === 'function') {
    return new ImageData(rgba, width, height);
  }
  return { width, height, data: rgba };
}

/// Where `scripts/fetch-ocr-engine.py` writes the version it fetched,
/// beside the engine. The UMD bundle does not carry its own — its
/// exports are `createWorker`, `recognize` and the enums — and a name
/// that read `(unversioned)` was the second thing the first real sitting
/// found (#306). The pin is a fact about the bytes beside it, checked
/// against `scripts/ocr-engine.sha256sums` when they were fetched.
export const ENGINE_VERSION_FILE = 'version.txt';

/// A canvas holding `image` — an `ImageData` — because that is what the
/// pinned tesseract.js will read. Measured in a browser, on the pinned
/// version: a Blob, a data URL and a canvas element are read; an
/// `ImageData` and an `ImageBitmap` both throw `Error attempting to read
/// image` (#306). The gray path used to hand it an `ImageBitmap`.
function canvasOf(image) {
  const canvas = document.createElement('canvas');
  canvas.width = image.width;
  canvas.height = image.height;
  canvas.getContext('2d').putImageData(image, 0, 0);
  return canvas;
}

/// How much bigger an encoded page is drawn before it is read (#315).
///
/// The journal's scans are two printed pages in 1328 by 1003 pixels, so a
/// column of body text arrives at an x-height of a handful of pixels —
/// well under what Tesseract's line recognizer wants. Measured against a
/// hand-typed truth for two real entries, at automatic page segmentation:
///
///     x1    2.9%   4.0%   character error
///     x2    2.1%   1.2%
///     x3    2.0%   1.4%
///
/// Two, then, and not three: the second doubling gives back nothing and
/// the pixels are four times as many. It costs about 40% more time per
/// page (2.9s against 4.1s on the machine this was measured on), which
/// the page cache below more than pays for.
///
/// **This is not a decoder** and does not make one of this project. #212
/// refused to decode a player's scan *here*, and that stands: what
/// happens below is the browser being asked to draw a JPEG it already
/// knows how to draw, which is the same thing it does when the plain
/// Blob path hands tesseract.js the stream. The desktop's program-driven
/// engine has no such platform decoder within reach, which is why it
/// cannot pull this lever and says so (`tesseract_ocr.h`).
export const PAGE_SCALE = 2;

/// `bytes` decoded by the browser and drawn `scale` times bigger, or null
/// if this browser will not do it.
///
/// Null rather than a throw: a browser without `createImageBitmap`, or
/// one that refuses this particular stream, should still get the reading
/// — the page segmentation fix above is most of the win and needs none of
/// this. The caller falls back to handing the engine the stream itself.
async function upscaledPage(bytes, scale) {
  if (typeof createImageBitmap !== 'function' || typeof document === 'undefined') {
    return null;
  }
  try {
    const blob = new Blob([bytes], { type: 'image/jpeg' });
    const bitmap = await createImageBitmap(blob);
    const canvas = document.createElement('canvas');
    canvas.width = bitmap.width * scale;
    canvas.height = bitmap.height * scale;
    const context = canvas.getContext('2d');
    context.imageSmoothingEnabled = true;
    context.imageSmoothingQuality = 'high';
    context.drawImage(bitmap, 0, 0, canvas.width, canvas.height);
    if (typeof bitmap.close === 'function') bitmap.close();
    return canvas;
  } catch {
    return null;
  }
}

/// `region` in the coordinates of a page drawn `scale` times bigger.
///
/// The rectangle is a fact about the image as the document holds it
/// (`journal_facts.h`), so scaling the page means scaling the rectangle
/// with it. Doing that here rather than inside the filter keeps
/// `readWithin` a function of one coordinate system.
function scaledRegion(region, scale) {
  if (scale === 1) return region;
  return {
    left: region.left * scale,
    top: region.top * scale,
    width: region.width * scale,
    height: region.height * scale,
  };
}

/// Whether two byte arrays are the same page.
///
/// Used to notice that the entry being read is on the page the last one
/// was on, which is true of most of them: the fact table's fragments are
/// in reading order and a two-page scan carries a dozen items.
function sameBytes(a, b) {
  if (a === b) return true;
  if (!a || !b || a.length !== b.length) return false;
  for (let i = 0; i < a.length; ++i) if (a[i] !== b[i]) return false;
  return true;
}

/// Load the pinned tesseract.js, or answer null with a reason.
///
/// It is loaded by `<script>` rather than `import`: tesseract.js ships a
/// UMD bundle that defines a global, and asking a browser to treat it as
/// an ES module would be asking it to be something it is not.
///
/// What comes back has a `name`, a `recognize(scan)` that answers the
/// entry's text and **throws** with the engine's own words when it
/// cannot — a rejected worker call, an answer in a shape this page does
/// not read, a page with words on it and none inside the rectangle — so
/// that `ingestJournal()` can put that sentence in the report instead of
/// "did not read it".
export async function loadEngine({ url = ENGINE_URL, language = 'eng' } = {}) {
  if (typeof document === 'undefined') {
    return { engine: null, why: 'there is no browser here to load one into' };
  }
  try {
    const present = await fetch(url, { method: 'HEAD' });
    if (!present.ok) throw new Error(`${present.status}`);
  } catch {
    return { engine: null, why: `no OCR engine at ${url} - ${ENGINE_HINT}` };
  }

  await new Promise((resolve, reject) => {
    const tag = document.createElement('script');
    tag.src = url;
    tag.onload = resolve;
    tag.onerror = () => reject(new Error(`${url} would not load`));
    document.head.append(tag);
  });
  const lib = globalThis.Tesseract;
  if (!lib || typeof lib.createWorker !== 'function') {
    return { engine: null, why: `${url} is not tesseract.js` };
  }

  // Every path it may reach for, named, and all of them under the
  // directory the library itself came from. Left to its defaults,
  // tesseract.js fetches its worker, its wasm core and its language data
  // from a CDN at the moment of the first recognition — which is exactly
  // the thing this page does not do (see the top of this file).
  const base = url.slice(0, url.lastIndexOf('/') + 1);
  const version = await engineVersion(`${base}${ENGINE_VERSION_FILE}`);
  const worker = await lib.createWorker(language, undefined, {
    workerPath: `${base}worker.min.js`,
    corePath: base,
    langPath: base,
  });

  // The two page-segmentation modes, and which picture each is true of
  // (#315). This is the single biggest thing the OCR pipeline was getting
  // wrong, and it was a default: tesseract.js reads with `SINGLE_BLOCK`
  // unless told otherwise, and a `/DCTDecode` scan of this edition is a
  // **two-page spread** with four columns on it. Told it is one uniform
  // block, Tesseract does not look for the columns; it reads straight
  // across them, so the entry's lines come back interleaved with the
  // facing page's and the region filter keeps a plausible-looking wreck.
  //
  // Measured against a hand-typed truth for two real entries of the
  // shipped edition:
  //
  //     single block   12.1%   21.1%   character error
  //     auto            2.9%    4.0%
  //
  // And over the whole edition — ninety-nine items, no truth to score
  // against but the engine's own confidence — the mean word confidence
  // went from 70.4 to 86.1, and the share of words the engine was unsure
  // of from 28% to 6.5%.
  //
  // A **decoded** scan is the opposite case: the extractor has already
  // cropped it to the entry, so there is no layout to find and single
  // block is exactly true of it. The rule is not that one mode is better
  // — it is that the mode has to match what is in the picture.
  const PSM = lib.PSM ?? { AUTO: '3', SINGLE_BLOCK: '6' };

  // One page deep, because the fact table's fragments are in reading
  // order and a two-page scan carries a dozen items: the shipped edition
  // is 119 pieces over 11 scans, so without this the page recognizes
  // every scan about eleven times over and throws ten of them away. It is
  // also what pays for `PAGE_SCALE` — 11 recognitions at 4.1 seconds
  // against 119 at 2.9 (#315).
  let page = null;
  /// What the last `recognize()` was sure of (#315). A closure variable
  /// and a method rather than a field, so that it cannot be lost by a
  /// caller that takes `recognize` off the object and calls it on its
  /// own — which is the shape `journal_ocr::quality()` has for the same
  /// reason.
  let lastQuality = { known: false, words: 0, doubtful: 0, confidence: 0 };
  async function readPage(bytes) {
    if (page && sameBytes(page.bytes, bytes)) return page;
    await worker.setParameters({ tessedit_pageseg_mode: PSM.AUTO });
    const drawn = await upscaledPage(bytes, PAGE_SCALE);
    // The stream, under its own type, exactly as the document holds it,
    // whenever this browser would not draw it — this page has not decoded
    // it and has no business claiming to know more about it than the
    // document did (#212).
    const image = drawn ?? new Blob([bytes], { type: 'image/jpeg' });
    // `blocks` has to be asked for: the pinned version answers `text`
    // alone otherwise, and a rectangle cannot be applied to that (#306).
    const { data } = await worker.recognize(image, {}, { blocks: true });
    page = { bytes, image, data, scale: drawn ? PAGE_SCALE : 1 };
    return page;
  }
  /// One rectangle of the page in hand, read by itself as one block
  /// (#585): `readPiece()`'s second reading. The engine's own
  /// `rectangle` option, so the page is neither cropped nor drawn again
  /// here, and its words come back in the page's coordinates. The mode is
  /// single block because that is what a rectangle of type is (#315);
  /// the next page's reading asks for automatic again.
  async function readAlone(region) {
    await worker.setParameters({ tessedit_pageseg_mode: PSM.SINGLE_BLOCK });
    const { data } = await worker.recognize(
      page.image,
      { rectangle: region },
      { blocks: true },
    );
    return data;
  }

  return {
    engine: {
      name: `tesseract.js ${version}`,
      async recognize(scan) {
        // Every piece, in the order the fact table put them in, joined the
        // way a reader would read them (#214).
        const read = [];
        const empty = [];
        let words = 0;
        let doubtful = 0;
        let weighted = 0;
        const keep = (quality) => {
          if (!quality.known) return;
          words += quality.words;
          doubtful += quality.doubtful;
          // Weighted by words, so an entry whose second piece is three
          // words does not pull the whole entry's confidence around.
          weighted += quality.confidence * quality.words;
        };
        // Whether the *next* piece to be kept opens a paragraph. It is
        // a running flag rather than the piece's own field because a
        // piece that read nothing is dropped below, and a break it was
        // carrying belongs to whatever comes after it.
        let opens = false;
        for (const part of scan.parts) {
          opens = opens || part.beginsParagraph === true;
          if (scan.kind === 'jpeg') {
            const { data, scale } = await readPage(part.bytes);
            const region = scaledRegion(part.region, scale);
            const got = await readPiece(data, region, () => readAlone(region));
            if (got.text === '') {
              const onPage = wordCount(data);
              empty.push(
                onPage === 0
                  ? 'the OCR engine read no words on the page'
                  : `the OCR engine read ${onPage} words on the page and` +
                    " none inside the entry's rectangle, nor in the" +
                    ' rectangle read on its own',
              );
            }
            keep(got.quality);
            if (got.text !== '') {
              read.push({ text: corrected(part, got.text), opens });
              opens = false;
            }
          } else {
            // Samples the module produced, already cropped to the entry.
            // Single block is exactly true of that, so it is asked for
            // rather than left to a default that happens to agree (#315).
            //
            // It goes through `readWithin` with **no rectangle** rather
            // than reading `data.text`, for the confidences: there is
            // nothing to filter here and the words are joined back into
            // the engine's own lines. The desktop's decoded path made the
            // same move to `tsv` in the same change, which is what keeps
            // the two hosts answering one transcription for one page
            // (`journal_ocr.h`).
            await worker.setParameters({
              tessedit_pageseg_mode: PSM.SINGLE_BLOCK,
            });
            const { data } = await worker.recognize(
              canvasOf(part.image),
              {},
              { blocks: true },
            );
            const got = readWithin(data, null);
            keep(got.quality);
            if (got.text !== '') {
              read.push({ text: corrected(part, got.text), opens });
              opens = false;
            }
          }
        }
        // A piece that read nothing beside pieces that did is a short
        // entry; every piece reading nothing is a reason, and the first
        // is the one the report carries.
        if (empty.length === scan.parts.length && empty.length > 0) {
          throw new Error(empty[0]);
        }
        // What this reading was worth, for the caller to put beside the
        // entry it belongs to. Read straight after `recognize`, the way
        // `journal_ocr::quality()` is (#315).
        lastQuality = {
          known: words > 0,
          words,
          doubtful,
          confidence: words > 0 ? weighted / words : 0,
        };
        return joinPieces(read);
      },
      /// What the last `recognize()` was sure of. Replaced by every call;
      /// meaningless before the first.
      quality() {
        return lastQuality;
      },
      async close() {
        page = null;
        await worker.terminate();
      },
    },
    why: null,
  };
}

/// What a version may look like, so that a `version.txt` that is not one
/// cannot become the engine's name. A dev server that answers every
/// unknown path with its index page is the case worth refusing: a name
/// of `tesseract.js <!doctype html>` would be a fact about nothing.
const VERSION_SHAPE = /^[0-9][0-9A-Za-z.+-]{0,31}$/;

/// The pinned version, off the file the fetch script leaves beside the
/// engine — or a name that says the file is not there, which is a build
/// tree staged by an older fetch and not an error.
///
/// `get` is the fetch to use, so that the smoke check can hand it one:
/// this is the half of #306 no browser is needed to test.
export async function engineVersion(url, get = globalThis.fetch) {
  try {
    const answer = await get(url);
    if (!answer.ok) throw new Error(`${answer.status}`);
    const text = (await answer.text()).trim();
    if (VERSION_SHAPE.test(text)) return text;
  } catch {
    // Fall through: the name below says what is missing.
  }
  return `(version unrecorded - no ${ENGINE_VERSION_FILE} beside it)`;
}

/// The journal's numbered sections, in the order the module's own
/// `machine::journal_kind` has them. A citation carries one of these and
/// a number, because all three sections number from their own bases and
/// tale 4 is not journal entry 4 (#218).
export const JOURNAL_KINDS = ['entry', 'tale', 'proclamation'];

/// Take a citation apart. The module hands these out and takes them back
/// whole, so a page only needs these to *show* one to a person.
export function journalKind(citation) {
  return JOURNAL_KINDS[citation >>> 16] ?? 'entry';
}

export function journalNumber(citation) {
  return citation & 0xffff;
}

/// Put one together — for a page asking for something nobody cited.
export function journalCitation(kind, number) {
  const which = JOURNAL_KINDS.indexOf(kind);
  if (which < 0) throw new Error(`no journal section called '${kind}'`);
  return (which << 16) | (number & 0xffff);
}

/// Ingest `bytes` — a whole document, as the player's file input gave it.
///
/// `engine` is anything with a `recognize(scan)` and a `name`; null
/// is a legitimate answer and produces a report with every entry
/// extracted and none recognized, which is what a page with no engine
/// installed should show rather than an error.
///
/// `loadEngine`, instead of `engine`, is an async function answering
/// `{ engine, why }` — `loadEngine()` below is one — and is called **only
/// if the edition needs an engine** (#398). An edition typeset as text is
/// read out of the document by the module itself, so a page that passes
/// the loader rather than a loaded engine fetches nothing for it. An
/// engine this function loaded, it closes. `report.engineWhy` carries the
/// loader's sentence when it found none.
///
/// `onProgress({ index, count, citation })` is called before each entry,
/// so a page can say where it is; a hundred entries through a wasm OCR
/// engine is not a moment. A citation is opaque here — `journalKind()`
/// and `journalNumber()` are what read it.
export async function ingestJournal(
  module,
  bytes,
  { engine = null, loadEngine: load = null, onProgress = null } = {},
) {
  const scratch = module._malloc(bytes.length);
  if (scratch === 0) throw new Error('out of wasm heap while passing a document');
  let opened;
  try {
    module.HEAPU8.set(bytes, scratch);
    opened = module._af_web_journal_ingest(scratch, bytes.length);
  } finally {
    // The module copied it (hosts/web/src/main.cpp), so this is ours to
    // free the moment the call is over.
    module._free(scratch);
  }

  const fingerprint = readText(module, (out, cap) =>
    module._af_web_journal_fingerprint(out, cap),
  );
  if (opened !== JOURNAL_OK) {
    return {
      ok: false,
      trouble: troubleName(module, opened),
      fingerprint,
      edition: null,
      entries: 0,
      extracted: 0,
      recognized: 0,
      engine: null,
    };
  }

  const edition = readText(module, (out, cap) =>
    module._af_web_journal_edition_name(out, cap),
  );
  const count = module._af_web_journal_entry_count();

  // An edition typeset as text needs no engine and gets none (#398):
  // the module reads each item out of the document and checks it against
  // the edition table's digest, and the loop below only counts.
  if (module._af_web_journal_reads_own_text() === 1) {
    return readOwnText(module, { edition, fingerprint, count, onProgress });
  }

  let loaded = false;
  let engineWhy = null;
  if (!engine && load) {
    const found = await load();
    engine = found?.engine ?? null;
    engineWhy = engine ? null : (found?.why ?? null);
    loaded = engine !== null;
  }
  try {
    return await readScans(module, {
      edition,
      fingerprint,
      count,
      engine,
      engineWhy,
      onProgress,
    });
  } finally {
    if (loaded && engine?.close) await engine.close();
  }
}

/// The text route's loop (#398): pictures as a scan's are made, then the
/// item itself, read and kept inside the module in one call.
function readOwnText(module, { edition, fingerprint, count, onProgress }) {
  let extracted = 0;
  let recognized = 0;
  let firstTrouble = null;
  let art = 0;
  let pictures = 0;
  for (let index = 0; index < count; ++index) {
    const citation = module._af_web_journal_entry_citation(index);
    if (onProgress) onProgress({ index, count, citation });
    const has = module._af_web_journal_art_count(index);
    if (has > 0) {
      art += has;
      pictures += module._af_web_journal_reduce_art(index);
    }
    const why = module._af_web_journal_read_text(index);
    if (why !== JOURNAL_OK) {
      firstTrouble ??= { citation, what: troubleName(module, why) };
      continue;
    }
    ++extracted;
    ++recognized;
  }
  return {
    ok: true,
    trouble: null,
    firstTrouble,
    fingerprint,
    edition,
    entries: count,
    extracted,
    recognized,
    art,
    pictures,
    engine: TEXT_ENGINE,
    engineWhy: null,
    /// True when no engine was asked for or fetched: the words came out
    /// of the document itself.
    ownText: true,
    store: storeStats(module),
    quality: [],
    reading: { known: false, words: 0, doubtful: 0, confidence: 0 },
    worstFirst: [],
  };
}

/// The scanned route's loop: extract, recognize in JS, hand the text back.
async function readScans(
  module,
  { edition, fingerprint, count, engine, engineWhy, onProgress },
) {
  const engineName = engine ? engine.name : 'none';
  withUtf8(module, engineName, (ptr) => module._af_web_journal_set_engine(ptr));

  let extracted = 0;
  let recognized = 0;
  let firstTrouble = null;
  // What the engine was sure of, item by item (#315). The desktop host's
  // `journal_ingest_report` carries exactly this list for exactly this
  // reason: the question after an ingestion is not "how did it go" but
  // "which of my ninety-nine entries should I look at", and only the
  // per-item numbers answer that.
  const quality = [];
  // The pictures, counted the way the desktop's report counts them: how
  // many the fact table says this edition has, and how many were made
  // (#345). Both numbers, because "this journal has no drawings" and
  // "none of them could be made" are different sentences and a single
  // count says neither.
  let art = 0;
  let pictures = 0;
  for (let index = 0; index < count; ++index) {
    const citation = module._af_web_journal_entry_citation(index);
    if (onProgress) onProgress({ index, count, citation });

    // The pictures first and **independently of the engine**: a drawing
    // has no words in it, so an entry that is a map is reduced whether or
    // not tesseract.js loaded, whether or not it read anything, and even
    // where the extraction below fails. `journal_ingest.cpp`'s `run()`
    // puts this in the same place for the same reason, and this loop is
    // that loop turned inside out.
    const has = module._af_web_journal_art_count(index);
    if (has > 0) {
      art += has;
      pictures += module._af_web_journal_reduce_art(index);
    }

    const why = module._af_web_journal_extract(index);
    if (why !== JOURNAL_OK) {
      firstTrouble ??= { citation, what: troubleName(module, why) };
      continue;
    }
    ++extracted;
    if (!engine) {
      firstTrouble ??= {
        citation,
        what: 'there is no OCR engine to read it with',
      };
      continue;
    }
    const scan = currentScan(module);
    // One entry at a time, deliberately: the whole reason the module
    // extracts on demand is that only one page's scan is in memory at
    // once (hosts/common/.../journal_ingest.h).
    // An engine that throws names its own reason, and the reason goes in
    // the report beside the entry it happened on rather than taking the
    // whole ingestion down: the desktop's loop carries on past an
    // `engine_failed` the same way (`journal_ingest.cpp`), and the
    // sentence a player gets should say what happened — a worker that
    // could not fetch its core, an answer in a shape this page does not
    // read, a page with words on it and none inside the rectangle — and
    // not only that it did.
    let text = '';
    let failed = null;
    try {
      text = scan === null ? '' : await engine.recognize(scan, { index, citation });
    } catch (problem) {
      failed = String(problem?.message ?? problem);
    }
    if (!text) {
      firstTrouble ??= {
        citation,
        what: failed ?? 'the OCR engine did not read it',
      };
      continue;
    }
    withUtf8(module, text, (ptr) =>
      module._af_web_journal_set_text(citation, ptr),
    );
    ++recognized;
    // Asked for while it is still the last thing the engine did, and
    // kept only when the engine says: "this engine does not report
    // confidences" and "the engine was not sure" are different facts, and
    // a list of unknowns would say the second (#315).
    const how = typeof engine.quality === 'function' ? engine.quality() : null;
    if (how?.known) quality.push({ citation, ...how });
  }

  // All of them together, weighted by words — an unweighted mean lets a
  // nine-word caption count as much as a nine-hundred-character entry.
  const words = quality.reduce((sum, q) => sum + q.words, 0);
  const reading = {
    known: words > 0,
    words,
    doubtful: quality.reduce((sum, q) => sum + q.doubtful, 0),
    confidence:
      words > 0
        ? quality.reduce((sum, q) => sum + q.confidence * q.words, 0) / words
        : 0,
  };

  return {
    ok: true,
    trouble: null,
    firstTrouble,
    fingerprint,
    edition,
    entries: count,
    extracted,
    recognized,
    /// The drawings: how many this edition has, and how many were
    /// reduced into the store (#345).
    art,
    pictures,
    engine: engineName,
    engineWhy,
    ownText: false,
    store: storeStats(module),
    /// What the engine was sure of, per item and altogether (#315).
    /// `worstFirst` is the order somebody proof-reading wants: least
    /// confident first, because that is where the mistakes are.
    quality,
    reading,
    worstFirst: [...quality].sort((a, b) => a.confidence - b.confidence),
  };
}

/// What a reader shows for one entry — the correction if there is one,
/// the scan otherwise. The in-game reader (M5-E4, #175) asks for the same
/// thing from inside the module, through the `journal_open` host service;
/// the page uses this to show a player what was read before they go in.
export function journalText(module, citation) {
  return readText(module, (out, cap) =>
    module._af_web_journal_text(citation, out, cap),
  );
}

/// A store's own bytes back into the module (M5-E4, #175).
///
/// The reader is answered out of this tab's store, so anything that wants
/// a reader without an ingestion in front of it — a player restoring the
/// text they exported, `tools/drive.mjs` pointed at a file — puts the
/// store in here first. Answers a `journal_trouble`: a file that is not
/// exactly the format is refused whole rather than half-read, which is
/// `journal_store.h`'s own rule and the reason it is strict.
export function readStore(module, text) {
  return withUtf8(module, text, (ptr, size) =>
    module._af_web_journal_store_read(ptr, size),
  );
}

/// The store's read log, into the machine the reader draws from.
///
/// `readStore()` above puts the *text* where the reader can ask for it.
/// The log — what the game has cited and which of it this player has
/// opened — lives in the machine, and this is what puts what the store
/// holds there (#237): nothing for a store kept since #351, and the rows
/// of an older one. A slot's own list arrives when the program loads it.
///
/// Wants a machine, so it is called once one exists; `readStore()` can be
/// called before that and often is.
export function restoreSeen(module, box) {
  return module._af_web_journal_seen_restore(box);
}

/// The debug cheat: everything the store holds, onto the machine's
/// journal log, so `Notes` lists all of it with a `*` on each until it
/// is opened (#301). A proof-reading surface for what the engine read,
/// and the page's half of the desktop's `--cite-all-journal`.
///
/// Answers how many it cited — zero for an empty store, which is left
/// alone, and zero for no machine. The rows go into the store's own log
/// the way a real citation's do, which is not the store's own file: they
/// last as long as the machine does, and a slot the program saves while
/// they are there keeps them beside it (`slot_store.h`, #351).
export function citeAllJournal(module, box) {
  return module._af_web_journal_cite_all(box);
}

/// A person's correction to one entry.
export function correctJournalEntry(module, citation, text) {
  return withUtf8(module, text, (ptr) =>
    module._af_web_journal_correct(citation, ptr),
  );
}

/// The store as its file would be, so a page can hand a player the text
/// they spent an hour correcting, and so that `keepStore` below has
/// something to put in the browser's own drawer.
export function serializeStore(module) {
  return readText(module, (out, cap) =>
    module._af_web_journal_store_write(out, cap),
  );
}

/// Everything in the module's store gone, header included.
///
/// The in-memory half of a reset. `forgetStore()` empties the drawer; this
/// empties the tab, so that "forget what you read off my journal" does not
/// mean "forget it after you reload".
export function clearStore(module) {
  return module._af_web_journal_store_clear();
}

/// What the store holds, as `{ size, recognized, corrections,
/// fingerprint }` — the four numbers a page reports about an ingestion
/// without reporting a word of what was read.
///
/// One function rather than four call sites: `ingestJournal()` above and
/// `restoreStore()` below both answer this shape, and a third caller
/// (`Machine.journalStoreStats()`, host.mjs) would have been a third
/// spelling of it.
export function storeStats(module) {
  return {
    size: module._af_web_journal_store_size(),
    recognized: module._af_web_journal_store_recognized(),
    corrections: module._af_web_journal_store_corrections(),
    pictures: module._af_web_journal_store_pictures(),
    fingerprint: readText(module, (out, cap) =>
      module._af_web_journal_store_fingerprint(out, cap),
    ),
  };
}

/// Whether the store has moved since it was last kept, and the caller
/// saying it has now (M5-C1, #229).
///
/// The cheap half of "should I persist this". Every write to the store
/// raises the flag — a scan, a correction, the edition or engine, a
/// clear, a citation logged — and `readStore()` does not, because a store
/// read in came from the page.
///
/// **Lower it only once the bytes are somewhere.** The module cannot know
/// whether `localStorage` took them, so it will not lower the flag for
/// you; and clearing it on read would lose a correction made between the
/// read and the write. `keepStore()` does not touch it either, for the
/// same reason it does not decide where a store goes.
export function storeChanged(module) {
  return module._af_web_journal_store_changed() !== 0;
}

export function clearStoreChanged(module) {
  return module._af_web_journal_store_clear_changed();
}

//
// Keeping a store between visits
// ------------------------------
//
// An ingestion of a real edition is fifty-odd entries through a wasm OCR
// engine and takes minutes. Doing that again on every visit is not a
// thing to ask of a player, and the store is the one artifact of it: a
// few tens of kilobytes of text, already serialized, already strict about
// what it will read back.
//
// **A drawer, and the page says which one.** Every function below takes
// the drawer as an argument, with `localStorage` as the default, because
// what a store is kept *in* is a page's decision and not this module's.
// The dev page hands them a drawer over its IndexedDB database (#381,
// `page/persist.mjs`), where the disk and the saves also live; a host
// that wants the key-value drawer these were written against passes
// nothing and gets it. The contract either way is the one these functions
// have always had: synchronous, and every refusal a sentence.
//
// The synchronous part is the reason the shape did not change. These are
// called at the moment the module comes up, before anything can look at
// the store, and a database cannot answer then — so the page reads its
// records once and hands over a drawer over them, and reports what the
// database said about the write a moment later. `cacheDrawer()` in
// `persist.mjs` is that drawer and its own comment argues it.
//
// **One record for each game, not one per edition** (#584). The module
// holds one store and clears it when a document of another edition is
// ingested (`journal_ingester::adopt`), so two printings of one journal
// share a record and a player who alternates between them re-reads the
// second. Two games do not: each numbers its own journal, the game cites
// by section and number, and one record for both had one game's entry
// answer the other's citation. So a store is kept under the program it is
// the journal of (`journalStoreKey()`), and `restoreStoreFor()` puts the
// running program's in the module when one is loaded.
//
// **Nothing here is quiet about failing.** A drawer that is full, a
// browser that refuses one, a store from a format this build cannot read:
// each answers a sentence a page shows, because the whole reason #174
// would not claim persistence is that losing an hour of somebody's
// corrections silently is the one failure they find out about too late.

/// Where a store goes. Versioned in the key rather than checked after
/// reading, so that a future format which this one could not parse is a
/// different drawer rather than a puzzle — the store's own header
/// versions the contents (`host/journal_store.h`).
export const JOURNAL_STORE_KEY = 'amberfolio.journal.store.v1';

/// The program the module's store is the journal of: its fingerprint, as
/// `Machine.programFingerprint()` spells the one a machine is running, or
/// `''` for an empty store and for a store of no edition this build knows
/// (#584).
export function storeProgram(module) {
  return readText(module, (out, cap) =>
    module._af_web_journal_store_program(out, cap),
  );
}

/// Where the store that is `program`'s journal goes: a record of its own
/// beside `JOURNAL_STORE_KEY`, which is where a store of no program goes
/// and where every store went before a store was a program's (#584).
export function journalStoreKey(program) {
  return program ? `${JOURNAL_STORE_KEY}.${program}` : JOURNAL_STORE_KEY;
}

/// Every key in `storage` a journal store is kept under, the one from
/// before first. A drawer says what it holds through `keys()`
/// (`persist.mjs`) or through `localStorage`'s own `length` and `key()`;
/// one that can say neither is answered with the one key from before.
export function journalStoreKeys(storage = browserStorage()) {
  if (!storage) return [];
  let all = [];
  try {
    if (typeof storage.keys === 'function') {
      all = [...storage.keys()];
    } else if (typeof storage.key === 'function') {
      for (let i = 0; i < storage.length; ++i) all.push(storage.key(i));
    } else {
      return [JOURNAL_STORE_KEY];
    }
  } catch {
    return [JOURNAL_STORE_KEY];
  }
  const ours = all
    .filter(
      (key) =>
        key === JOURNAL_STORE_KEY || key?.startsWith(`${JOURNAL_STORE_KEY}.`),
    )
    .sort();
  return ours;
}

/// The browser's drawer, or null where there is none.
///
/// Behind a try: `localStorage` is not merely absent under node, it
/// *throws* on access in a browser told to block site data, and a page
/// that let that escape would fail to load a machine over a stored
/// journal it was never going to have.
export function browserStorage() {
  try {
    return globalThis.localStorage ?? null;
  } catch {
    return null;
  }
}

/// Put the module's store in the drawer, under the program it is the
/// journal of (`journalStoreKey()`, #584) unless a `key` is named.
///
/// Answers `{ kept, characters, why }`. `kept: false` with a `why` is the
/// only failure shape — an empty store is not written and not an error,
/// because a page that ingested nothing has nothing to keep.
export function keepStore(
  module,
  {
    storage = browserStorage(),
    key = journalStoreKey(storeProgram(module)),
  } = {},
) {
  if (!storage) {
    return { kept: false, characters: 0, why: 'this browser keeps nothing' };
  }
  if (module._af_web_journal_store_size() === 0) {
    return { kept: false, characters: 0, why: null };
  }
  const text = serializeStore(module);
  try {
    storage.setItem(key, text);
  } catch (problem) {
    // Overwhelmingly a quota: a drawer with about five megabytes in it,
    // and a store is a hundredth of that, so this is a drawer somebody
    // else filled. Either way the player is told, and the old copy — if
    // there is one — is still there.
    return {
      kept: false,
      characters: text.length,
      why: `this browser would not keep it: ${problem?.name ?? problem}`,
    };
  }
  return { kept: true, characters: text.length, why: null };
}

/// What is in the drawer, without putting it anywhere. Null for nothing.
export function storedStore({
  storage = browserStorage(),
  key = JOURNAL_STORE_KEY,
} = {}) {
  if (!storage) return null;
  try {
    return storage.getItem(key);
  } catch {
    return null;
  }
}

/// The drawer's store back into the module.
///
/// Answers `{ restored, characters, entries, recognized, corrections,
/// pictures, fingerprint, why }`. Three of the four ways it declines are ordinary
/// and carry no `why` at all — no drawer, nothing in it, or a module that
/// already holds a store, which is the guard that stops a restore landing
/// on top of an ingestion. The fourth is a store this build could not
/// read, and that one is a sentence: the bytes are **left where they
/// are**, because a build that cannot read a player's corrections has no
/// business being the thing that deletes them.
export function restoreStore(
  module,
  { storage = browserStorage(), key = JOURNAL_STORE_KEY } = {},
) {
  const nothing = {
    restored: false,
    characters: 0,
    entries: 0,
    recognized: 0,
    corrections: 0,
    pictures: 0,
    fingerprint: '',
    why: null,
  };
  const text = storedStore({ storage, key });
  if (text === null || text === '') return nothing;
  if (module._af_web_journal_store_size() !== 0) return nothing;

  const why = readStore(module, text);
  if (why !== JOURNAL_OK) {
    return {
      ...nothing,
      characters: text.length,
      why: `the journal kept in this browser could not be read back:` +
        ` ${troubleName(module, why)}`,
    };
  }
  return {
    restored: true,
    characters: text.length,
    entries: module._af_web_journal_store_size(),
    recognized: module._af_web_journal_store_recognized(),
    corrections: module._af_web_journal_store_corrections(),
    pictures: module._af_web_journal_store_pictures(),
    fingerprint: readText(module, (out, cap) =>
      module._af_web_journal_store_fingerprint(out, cap),
    ),
    why: null,
  };
}

/// The running program's journal into the module, when a program has
/// just been loaded (#584).
///
/// `program` is `Machine.programFingerprint()`. What the module holds
/// when this is called is whatever the page restored as it came up, or an
/// ingestion made since, and it need not be this program's:
///
///   * this program's, or a store of no program (one handed in, the
///     probe's): left as it is;
///   * another program's: kept under its own key if it has moved, taken
///     out of the module, and this program's record read in its place;
///   * nothing: this program's record read in.
///
/// Where this program has no record yet, the one record every store was
/// kept in before is read once more and taken only if it is this
/// program's journal; it is then kept under this program's key and left
/// where it was, as the desktop host leaves its file.
///
/// Answers what `restoreStore()` answers, and `changed`: whether the
/// module's store is a different one now, which is when a page puts the
/// read log back and says what it holds.
export function restoreStoreFor(
  module,
  program,
  { storage = browserStorage() } = {},
) {
  const nothing = {
    restored: false,
    changed: false,
    characters: 0,
    entries: 0,
    recognized: 0,
    corrections: 0,
    pictures: 0,
    fingerprint: '',
    why: null,
  };
  if (!program) return nothing;

  let changed = false;
  if (module._af_web_journal_store_size() !== 0) {
    const whose = storeProgram(module);
    if (whose === '' || whose === program) return nothing;
    // Another program's. Its record is the drawer's to keep; the module
    // holds one store, and it is this program's turn.
    if (
      storage &&
      (storeChanged(module) || storedStore({ storage, key: journalStoreKey(whose) }) === null)
    ) {
      keepStore(module, { storage });
    }
    clearStore(module);
    clearStoreChanged(module);
    changed = true;
  }

  const own = restoreStore(module, { storage, key: journalStoreKey(program) });
  if (own.restored || own.why) return { ...own, changed: changed || own.restored };

  const before = restoreStore(module, { storage, key: JOURNAL_STORE_KEY });
  if (before.restored) {
    if (storeProgram(module) === program) {
      keepStore(module, { storage });
      return { ...before, changed: true };
    }
    // Somebody else's journal, or nobody's: not read under this name.
    clearStore(module);
    clearStoreChanged(module);
  }
  return { ...nothing, changed };
}

/// The drawer emptied: every journal store it keeps (`journalStoreKeys()`),
/// or the one under `key` when one is named. The module's own copy is
/// `clearStore`'s to empty; a page doing a reset wants both, and they are
/// separate because only one of them survives a reload.
export function forgetStore({ storage = browserStorage(), key = null } = {}) {
  if (!storage) return { forgotten: false, why: 'this browser keeps nothing' };
  try {
    let had = false;
    for (const each of key === null ? journalStoreKeys(storage) : [key]) {
      had = storage.getItem(each) !== null || had;
      storage.removeItem(each);
    }
    return { forgotten: had, why: null };
  } catch (problem) {
    return {
      forgotten: false,
      why: `this browser would not forget it: ${problem?.name ?? problem}`,
    };
  }
}

/// The probe: a synthetic document this project generates, so the whole
/// ingestion can be driven with no real one anywhere (`journal_probe.h`).
/// Test apparatus — `tests/smoke.mjs` is its only caller.
export function probeDocument(module) {
  module._af_web_journal_probe(1);
  const at = module._af_web_journal_probe_bytes();
  const size = module._af_web_journal_probe_size();
  return module.HEAPU8.slice(at, at + size);
}

/// The **text** probe (#398): a synthetic edition typeset as text, which
/// the module reads with no engine. Turns the probe table on too; the
/// two probes are told apart by their fingerprints.
export function textProbeDocument(module) {
  module._af_web_journal_probe(1);
  const at = module._af_web_journal_text_probe_bytes();
  const size = module._af_web_journal_text_probe_size();
  return module.HEAPU8.slice(at, at + size);
}

/// FNV-1a, 32-bit, over a bitmap's bytes. The same hash `tests/smoke.mjs`
/// uses on a framebuffer, and for the same reason: no dependency, and
/// every implementation of it agrees with every other one.
/// The same hash over plain bytes, for a scan that is a stream rather
/// than pixels (#212).
export function hashBytes(bytes) {
  let hash = 0x811c9dc5;
  for (let i = 0; i < bytes.length; ++i) {
    hash ^= bytes[i];
    hash = Math.imul(hash, 0x01000193) >>> 0;
  }
  return hash >>> 0;
}

export function hashPixels(image) {
  let hash = 0x811c9dc5;
  const { data } = image;
  // The gray channel only: the other three are a copy of it and the
  // alpha is 255 everywhere (`currentImage`), so hashing all four would
  // be hashing the same bytes four times.
  for (let i = 0; i < data.length; i += 4) {
    hash ^= data[i];
    hash = Math.imul(hash, 0x01000193) >>> 0;
  }
  return hash >>> 0;
}

/// The fixture engine, on this side of the boundary: the probe's own
/// words for the probe's own pixels, and nothing for anything else.
///
/// It compares the pixels it was handed against the module's *other*
/// derivation of them — `journal_probe_expected()`, generated from the
/// same description the document was generated from — so it cannot be
/// satisfied by an extraction that went wrong anywhere. That is what
/// makes a store with the probe's words in it evidence rather than
/// decoration, and it is the same argument the desktop fixture makes
/// (`hosts/common/.../journal_probe.h`).
export function probeEngine(module) {
  return {
    name: 'amberfolio journal probe fixture (page)',
    recognize(scan, { index }) {
      if (!scan || scan.parts.length === 0) return '';
      // Whichever shape the entry is (#212), and every piece of it (#214):
      // the module hashes the one it expected, and this hashes the ones it
      // was handed. They are the same FNV-1a over the same bytes, so a
      // passthrough that altered a single byte of a stream, or dropped a
      // piece, is a mismatch and an empty answer.
      const want = module._af_web_journal_probe_hash(index);
      for (const part of scan.parts) {
        const hash =
          scan.kind === 'jpeg'
            ? hashBytes(part.bytes)
            : part.image && part.image.width !== 0
              ? hashPixels(part.image)
              : null;
        if (hash === null || hash !== want) return '';
      }
      return readText(module, (out, cap) =>
        module._af_web_journal_probe_text(index, out, cap),
      );
    },
  };
}
