// SPDX-License-Identifier: AGPL-3.0-only
//
// The hand-written JS host — deliberately not SDL-through-Emscripten
// (PLAN.md §4). It instantiates the wasm module, wraps the C ABI
// (core/include/amberfolio/abi.h) in a small `Machine` class, and carries
// the browser-code -> XT-scancode table the core's keyboard translation
// expects (keyboard.h).
//
// It is loaded both by index.html (through app.mjs) in a browser and by
// tests/smoke.mjs under node, so **it must not touch the DOM, `window`,
// `document`, `requestAnimationFrame`, or the Web Audio API**. Anything
// that needs those lives in app.mjs (the page's own glue) and
// audio-worklet.mjs (the AudioWorkletProcessor); this file is the part
// that has to run identically in both places, so a green
// `ctest --preset wasm` genuinely means the machine ran, not just that
// the module instantiated. Emscripten's glue is generated beside this
// file at build time, hence the relative import.

import createModule from './amberfolio.mjs';
// The journal store's own wrappers, delegated to rather than duplicated
// (M5-C1, #229). `journal.mjs` stays the implementation and stays where
// the ingestion lives; what this file adds is a door, so that a save
// layer built on `Machine` never has to import a second file and reach
// past the façade for the one thing that was not behind it. The
// ingestion itself is asynchronous, engine-driven and page-shaped, and
// has no business becoming `Machine` methods — the dev page and
// `tools/drive.mjs` go on calling `journal.mjs` directly.
//
// Safe under node, where `tests/smoke.mjs` imports this file: journal.mjs
// is DOM-free for the same reason this one is, and imports nothing
// itself, so there is no cycle.
import {
  clearStoreChanged,
  readStore,
  restoreSeen,
  serializeStore,
  storeChanged,
  storeStats,
} from './journal.mjs';

// --- Status codes and constants -----------------------------------------
//
// Restated from abi.h rather than imported: a JS host has no headers, and
// a browser learns these the same way it learns everything else that
// crosses the boundary — by being told, once, in the one file allowed to
// know the numbers.

export const AF_OK = 0;
export const AF_NO_MACHINE = 1;
export const AF_STOPPED = 2;
export const AF_INVALID = 3;
/// Nothing answers this today — see abi.h, which keeps the number
/// rather than reclaiming it.
export const AF_UNIMPLEMENTED = 4;
export const AF_NO_FILESYSTEM = 5;
/// The filesystem had nothing left to do the call with — no free entry
/// for the file, no room for its bytes, no handle to open it (#158).
/// Its own code because it is the opposite kind of refusal from
/// `AF_INVALID`: a path DOS could never have named is the machine
/// working, and a full disk is the machine holding less than the player
/// handed it.
export const AF_NO_ROOM = 6;

/// A buffer big enough for any path this machine can name
/// (`af_machine_vfs_path_at`), terminator included — abi.h's
/// `AF_PATH_CAPACITY`, which is core's own `dos_path_capacity` and is
/// static_asserted against it there.
export const AF_PATH_CAPACITY = 106;
/// A document was read fine and is not one this build knows
/// (`presentDocument`, M5-D3 #171). Its own code, and not `AF_INVALID`,
/// because nothing about the request was wrong: a page cannot offer a
/// player the friendly unrecognized-artifact path PLAN.md §9 asks for if
/// "this is not a file I can read" and "this is a document I do not
/// recognize" arrive as the same number.
export const AF_UNRECOGNIZED = 7;

export const AF_KEY_UP = 0;
export const AF_KEY_DOWN = 1;

/// The two buttons of the machine's mouse (abi.h, #683).
export const AF_MOUSE_LEFT = 0;
export const AF_MOUSE_RIGHT = 1;

// --- The on-screen keyboard's model (#377) ----------------------------
//
// A phone has no keyboard and this game asks for a character's name, so
// the page paints one. What it paints is `readScreenKeyboard()` below,
// out of core, and not a table of its own: the desktop host draws the
// same three layouts from the same numbers, and a layout change has to be
// a change to `machine/screen_keyboard.h` and to no page at all.

/// What `keyAt()` and `moveFocus()` answer when there is no key — a point
/// in a gap between two keys, or a question about a layout with none.
export const AF_NO_KEY = 0xffffffff;

/// Which way `moveFocus()` moves the focus.
export const AF_NAV_LEFT = 0;
export const AF_NAV_RIGHT = 1;
export const AF_NAV_UP = 2;
export const AF_NAV_DOWN = 3;

/// The bits of the latch mask a page carries between commits, and what a
/// key's `latch` is. Zero is every other key, which taps. The two shifts
/// have a bit each because the mask is what says which key to let go of
/// again.
export const AF_LATCH_LEFT_SHIFT = 0x01;
export const AF_LATCH_RIGHT_SHIFT = 0x02;
export const AF_LATCH_CTRL = 0x04;
export const AF_LATCH_ALT = 0x08;

/// The most key events one commit can produce: a key's make and break,
/// then the breaks of the three modifiers latched under it.
export const AF_COMMIT_CAPACITY = 5;

/// Where a seam stands (abi.h's AF_SEAM_*): off, on, unavailable — and
/// the answer for an index that names no seam.
export const AF_SEAM_OFF = 0;
export const AF_SEAM_ON = 1;
export const AF_SEAM_UNAVAILABLE = 2;
export const AF_SEAM_NONE = 3;

/// Which half of a seam's number `af_machine_seam_setting_name` and
/// `af_machine_seam_setting_limit` answer (abi.h's AF_SEAM_SETTING_*).
export const AF_SEAM_SETTING_NAME = 0;
export const AF_SEAM_SETTING_UNIT = 1;
export const AF_SEAM_SETTING_MINIMUM = 0;
export const AF_SEAM_SETTING_MAXIMUM = 1;
export const AF_SEAM_SETTING_STEP = 2;
export const AF_SEAM_SETTING_INITIAL = 3;

/// The host services a seam may call out to (`machine::seam_host_service`),
/// in the order the ABI numbers them — index is `which` for
/// `af_machine_seam_host_calls` and friends, and the name is the one core
/// prints (`seam_host_service_name`), so a browser run and a desktop run
/// spell them the same.
///
/// **Five**, and this list had gone stale at three: `journal-seen`
/// (#222) reached it, `code-wheel-answered` (#291) did not, and
/// `journal-art` (#328) is the fifth. An index that is short is not a
/// wrong name, it is a missing row — the dev page simply stopped
/// reporting the services past the end of it.
///
/// There was a name here that went the other way: `save_state_changed`
/// left with the enhancement that would have called it (M5-D1, #169),
/// because a service with no consumer is a surface built on spec.
///
/// It cannot go stale quietly again: `tests/smoke.mjs` reads
/// `seam_host_service_count` and `seam_host_service_name()` out of core
/// and fails if this list disagrees with either in length or in
/// spelling (#296) — the export list's guard, applied to the other pair
/// of lists that has to agree.
export const HOST_SERVICES = [
  'journal-open',
  'automap-update',
  'journal-seen',
  'code-wheel-answered',
  'journal-art',
];

/// What one enabled seam did, as the desktop host says it at the end of a
/// run (hosts/sdl/src/seam_host.cpp): `armed fired=N`, or `inert fired=N`, and
/// the sentence that names the failure when an armed seam fired nothing,
/// with the seam's number before that sentence when it takes one
/// (` pause=1500ms`, #531).
///
/// Here rather than in either caller because both hosts have to say it
/// identically — the same argument `machine/report.h` makes for the stop
/// line. `tools/drive.mjs` prints it after every run and the dev page
/// puts it in its console and beside each seam's checkbox; a reader
/// comparing a browser run against a desktop one should be comparing two
/// runs, not two spellings.
///
/// Takes a row of `Machine.seamList()`. `armed` says an address was
/// computed out of the seam's fact table; `fired` says a handler ran
/// there, and #131's lesson is that the first cannot stand in for the
/// second.
///
/// A triggered seam (#161) carries two more numbers, and only it does:
/// `reached` is how many times its **addressed** point was arrived at
/// whether or not anybody had asked — the one measurement of how
/// promptly a pull could be served there — and `waited`/`waiting` is
/// what the last pull cost or is still costing.
///
/// **What the row means is not decided here** (#163). `seam.reading` is
/// the finished sentence, worked out by `machine::seam_reading_of` in
/// core and handed over by `af_machine_seam_reading`. It used to be
/// decided here *and* in the desktop host, out of the numbers beside it,
/// and both got it wrong the same way the moment a seam could act at a
/// point with no address: such a seam reports `fired=1 reached=0`, which
/// is a success, and both printed "armed and never reached; its point
/// may not be where its facts say" over it — #131's harm with the sign
/// flipped, a line that reads as a failure when the thing worked. A row
/// this function cannot reason about is a row it cannot contradict.
export function formatSeamFired(seam) {
  // A row from `seamList()` always carries `reached`; a caller that
  // built one by hand may not, and for an ordinary seam the two numbers
  // are the same thing — every arrival at its point runs its handler.
  const reached = seam.reached ?? seam.fired;
  let extra = '';
  if (seam.trigger) {
    extra = ` reached=${Math.round(reached)}`;
    if (seam.waiting) extra += ' waiting';
    else if (seam.fired !== 0) extra += ` waited=${Math.round(seam.waited)}`;
  }
  // A seam's number (#531), `name=valueunit`, after the counts and
  // before core's sentence, the way the desktop host prints it.
  const setting = seam.setting ? ` ${seam.setting.name}=${seam.setting.value}${seam.setting.unit}` : '';
  return `${seam.armed ? 'armed' : 'inert'} fired=${Math.round(seam.fired)}${extra}${setting}${seam.reading ?? ''}`;
}

/// Why a file the host offered did not go in, in the words a person
/// reads (M4, #158). Takes the status `Machine.vfsPut()` answered.
///
/// Here rather than in either caller for the same reason
/// `formatSeamFired` is: the dev page and `tools/drive.mjs` both print a
/// skipped list, and a player comparing what a browser said with what
/// the driver said should be comparing two disks, not two spellings.
///
/// The distinction is the whole point. `AF_INVALID` is the machine
/// working — a boxed copy carries a PDF, DOS could never have named it,
/// and the run goes on without it. `AF_NO_ROOM` is a hole in the disk
/// the machine is running: the file the program will ask for later is
/// not there. Until #158 both were `AF_INVALID` and read alike, and a
/// browser reported seven missing game data files in the same sentence
/// as a correctly-ignored PDF.
export function describeSkip(status) {
  if (status === AF_NO_ROOM) return 'no room left on the disk';
  if (status === AF_INVALID) return 'not a DOS-nameable path';
  if (status === AF_NO_FILESYSTEM) return 'no filesystem attached';
  return `status ${status}`;
}

/// Whether a skipped list is one a run can carry on past. A path DOS
/// could never have named is expected and harmless; a full filesystem
/// means the machine is holding less than the player handed it, and
/// whatever it is missing it will ask for later.
export function anySkipLostAFile(statuses) {
  return statuses.some((status) => status === AF_NO_ROOM);
}

/// The speed governor's presets (abi.h's `AF_SPEED_*`, the values of
/// `machine::speed_preset`): 4, 2, 1 or 51/256 ticks a step. `xt` is the
/// default and the machine the game was written for.
export const AF_SPEED_PC_XT = 0;
export const AF_SPEED_TURBO_XT = 1;
export const AF_SPEED_AT = 2;
export const AF_SPEED_PC_386 = 3;

/// Those four by the names the SDL host's `--speed` takes, so a preset is
/// spelled the same on both hosts — the dev page's control, the web
/// driver's `--speed` and the desktop host's all say `turbo`. Here rather
/// than in either caller for the reason the status codes are here: one
/// place is allowed to know the numbers.
export const SPEED_PRESETS = Object.freeze({
  xt: AF_SPEED_PC_XT,
  turbo: AF_SPEED_TURBO_XT,
  at: AF_SPEED_AT,
  386: AF_SPEED_PC_386,
});

/// The speed a page kept from a previous visit (#626), as one of those
/// four names, or null.
///
/// Fail-closed, like every other stored choice a page reads back: a
/// record that is missing, is not a string, or names no preset this
/// build has answers null, and null is the machine's own default — a
/// page puts nothing on its control for a value it cannot honour.
export function storedSpeed(value) {
  return typeof value === 'string' && Object.hasOwn(SPEED_PRESETS, value)
    ? value
    : null;
}

/// What a page says about the code wheel and the copy it is running
/// (#629), or null when it has nothing to say that it has not said.
///
/// Two facts decide whether the program asks its question: whether this
/// copy has **answered** it (`Machine.codeWheelAnswered()`), and whether
/// the `code-wheel` seam is **on** — the seam is the only thing that
/// steps the program past its challenge, and a seam that is off is not
/// consulted (`docs/seams.md` §10). A page that reported the first alone
/// told a player the game would not ask while it was asking.
///
/// A copy that has not answered is asked either way and has its own
/// lines on a page (nothing kept yet, a browser that keeps nothing), so
/// that case answers null and leaves them standing.
export function codeWheelLine({ answered, seamOn }) {
  if (!answered) return null;
  return seamOn
    ? 'this copy has answered; it will not be asked'
    : 'this copy has answered; with the code-wheel seam off the game still asks';
}

/// How a run ended, for `Machine.stopReport()`. `STOPPED` means the
/// machine stopped of its own accord and the report prints its reason;
/// the others are the *host's* reason, for a run this side cut short.
export const AF_RUN_END_STOPPED = 0;
export const AF_RUN_END_STEP_BUDGET = 1;
export const AF_RUN_END_TICK_BUDGET = 2;
export const AF_RUN_END_HOST_QUIT = 3;

/// Buffer sizes the two report calls will never overflow — the values of
/// `stop_report_capacity` and `trace_report_capacity`
/// (core/include/amberfolio/machine/report.h). Restated here for the
/// reason the status codes are: a JS host has no headers.
export const AF_STOP_REPORT_CAPACITY = 512;
export const AF_TRACE_REPORT_CAPACITY = 32768;

/// Unpack af_version()'s 0x00MMmmpp. The one place JS knows the packing;
/// keep it in step with AF_VERSION_* in core/include/amberfolio/abi.h.
/// Bytes a cell takes in the screen-text buffer: the character, then the
/// ink, then the paper (abi.h's `AF_SCREEN_TEXT_CELL_BYTES`).
export const SCREEN_TEXT_CELL_BYTES = 3;

/// The screen-text buffer as rows of runs, which is the shape a reader
/// wants: `[{ y, runs: [{ x, text, fg, bg }] }]`, `x` and `y` in cells
/// (eight pixels each), `fg` and `bg` palette indices.
///
/// A run is text drawn in one pair of colours, so a letter drawn in a
/// different ink from its word — a menu's shortcut letter — is a run of
/// its own, and that is the point. A blank cell is a space inside a run
/// on the same paper; two blanks together, or a cell that is not text,
/// end it, so things that are apart on the screen are apart here.
/// A cell whose bitmap is more than one character's reads as U+FFFD.
/// Rows with no text are left out.
export function screenTextRows(cells, columns, rows) {
  const out = [];
  for (let y = 0; y < rows; y += 1) {
    const runs = [];
    let run = null;
    let blanks = 0;
    const close = () => {
      if (run !== null) {
        run.text = run.text.trimEnd();
        runs.push(run);
      }
      run = null;
      blanks = 0;
    };
    for (let x = 0; x < columns; x += 1) {
      const at = (y * columns + x) * SCREEN_TEXT_CELL_BYTES;
      const code = cells[at];
      const fg = cells[at + 1];
      const bg = cells[at + 2];
      if (code === 0) {
        close();
      } else if (code === 0x20) {
        if (run === null) continue;
        if (fg !== run.bg || blanks === 1) {
          close();
          continue;
        }
        blanks += 1;
        run.text += ' ';
      } else {
        const text = code === 1 ? '�' : String.fromCharCode(code);
        if (run !== null && (run.fg !== fg || run.bg !== bg)) close();
        if (run === null) run = { x, text: '', fg, bg };
        blanks = 0;
        run.text += text;
      }
    }
    close();
    if (runs.length !== 0) out.push({ y, runs });
  }
  return out;
}

export function unpackVersion(packed) {
  return {
    major: (packed >>> 16) & 0xff,
    minor: (packed >>> 8) & 0xff,
    patch: packed & 0xff,
  };
}

export function formatVersion({ major, minor, patch }) {
  return `${major}.${minor}.${patch}`;
}

/// Instantiate the module and return it alongside the core's version.
///
/// `print`/`printErr` are routed through the caller's sink so the page and
/// the headless check can each do their own thing with what the module
/// writes.
export async function loadAmberfolio({ print, printErr } = {}) {
  const output = [];
  const capture = (sink) => (text) => {
    output.push(text);
    if (sink) sink(text);
  };

  // The module runs main() during instantiation, so the log lines above
  // land before this resolves.
  const module = await createModule({
    print: capture(print ?? ((text) => console.log(text))),
    printErr: capture(printErr ?? ((text) => console.error(text))),
  });

  return { module, version: unpackVersion(module._af_version()), output };
}

// --- The machine ---------------------------------------------------------

/// A thin wrapper over one `af_machine*` handle. Every method is a direct
/// translation of one (occasionally two, for a buffer round-trip) ABI
/// calls — the JS-side mirror of abi.cpp's own rule that the boundary
/// holds no logic of its own.
///
/// Buffers a call needs (`writeMemory`, `readMemory`, `readConsole`,
/// `renderAudio`) `_malloc`/`_free` their own scratch space rather than
/// caching one: abi.h's own warning is that a typed-array view over
/// linear memory detaches the moment memory grows, so the only safe
/// pattern is to re-derive `module.HEAPU8`/`HEAPF32` at the moment of
/// use, every time — which is what every method below does, rather than
/// holding a `Uint8Array` across a call that might allocate.
export class Machine {
  constructor(module) {
    this.module = module;
    this.handle = module._af_machine_create();
    if (this.handle === 0) {
      throw new Error(
        'af_machine_create() answered null - a machine already exists in this module',
      );
    }
  }

  /// Idempotent (abi.h): safe to call more than once, and safe to skip if
  /// a caller wants the bare CPU-and-RAM machine the ABI defaults to.
  ///
  /// It also attaches this module's `seam_host_services` (M5-D1, #169),
  /// which is a *host's* decision and so a host export rather than part
  /// of the core call. Here, and not left to each caller, for the reason
  /// this whole file exists: the page, the driver and the smoke check
  /// all go through it, and a machine whose seams call out into nothing
  /// because one of them forgot is a difference between three hosts that
  /// are meant to be one.
  ///
  /// Attaching changes nothing about a run with every seam off — no
  /// handler runs, so nothing calls out.
  attachReferenceDevices() {
    const status = this.module._af_machine_attach_reference_devices(this.handle);
    this.module._af_web_attach_host_services(this.handle);
    return status;
  }

  destroy() {
    if (this.fineRoom !== undefined) {
      this.module._free(this.fineRoom.at);
      this.fineRoom = undefined;
    }
    if (this.handle !== 0) {
      this.module._af_machine_destroy(this.handle);
      this.handle = 0;
    }
  }

  reset() {
    return this.module._af_machine_reset(this.handle);
  }

  ticksPerSecond() {
    return this.module._af_ticks_per_second();
  }

  frameWidth() {
    return this.module._af_frame_width();
  }

  frameHeight() {
    return this.module._af_frame_height();
  }

  paletteEntries() {
    return this.module._af_palette_entries();
  }

  /// Run virtual time up to `tick` (absolute, not a duration — a caller
  /// keeps its own schedule and passes points on it, so the overshoot of
  /// one slice never accumulates into drift). Answers one of the AF_*
  /// status constants above.
  ///
  /// abi.h's snippet spells the next point as `next += ticksPerSecond() /
  /// 60`, and that is right for a caller whose iterations *are* 60 Hz
  /// frames: `tools/drive.mjs` is one, being unpaced and counting frames
  /// of virtual time rather than seconds of anybody's. The dev page is
  /// not — rAF calls it at the display's rate — so it asks
  /// `pacedAdvance()` below for the point elapsed wall time implies
  /// (#157).
  runUntil(tick) {
    return this.module._af_machine_run_until(this.handle, tick);
  }

  time() {
    return this.module._af_machine_time(this.handle);
  }

  /// Scheduling steps since the last reset. The axis M3's exit criterion
  /// is stated on: the desktop host and this one report the same stop
  /// line at the same step (#84).
  steps() {
    return this.module._af_machine_steps(this.handle);
  }

  /// Start or stop the trace ring. A setting: it survives `reset()`.
  setTrace(on) {
    return this.module._af_machine_set_trace(this.handle, on ? 1 : 0);
  }

  /// The stop report, as text — the same characters the desktop host
  /// prints, formatted in core so that the two cannot drift
  /// (machine/report.h). `how` is one of the AF_RUN_END_* values above.
  stopReport(how = AF_RUN_END_STOPPED) {
    return this.#report(
      (out, max) => this.module._af_machine_stop_report(this.handle, how, out, max),
      AF_STOP_REPORT_CAPACITY,
    );
  }

  /// The trace ring, as text. One line saying so when tracing was never
  /// asked for.
  traceReport() {
    return this.#report(
      (out, max) => this.module._af_machine_trace_report(this.handle, out, max),
      AF_TRACE_REPORT_CAPACITY,
    );
  }

  stopped() {
    return this.module._af_machine_stopped(this.handle) !== 0;
  }

  stopReason() {
    return this.module._af_machine_stop_reason(this.handle);
  }

  setSpeed(preset) {
    return this.module._af_machine_set_speed(this.handle, preset);
  }

  /// How many frames have completed. A caller presents only when this
  /// differs from what it last presented (platform.h's own pull
  /// contract).
  frameGeneration() {
    return this.module._af_machine_frame_generation(this.handle);
  }

  /// A live view into the module's own framebuffer — `width * height`
  /// palette-index bytes. Not a copy: read it (or copy out of it)
  /// immediately, before anything that might grow linear memory.
  framebufferView() {
    const width = this.frameWidth();
    const height = this.frameHeight();
    const ptr = this.module._af_machine_framebuffer(this.handle);
    return this.module.HEAPU8.subarray(ptr, ptr + width * height);
  }

  /// A live view into the palette — `paletteEntries() * 3` bytes, RGB per
  /// entry. Same "read it now" rule as `framebufferView()`.
  paletteView() {
    const entries = this.paletteEntries();
    const ptr = this.module._af_machine_palette(this.handle);
    return this.module.HEAPU8.subarray(ptr, ptr + entries * 3);
  }

  // --- The picture a page shows (#718, #719, machine/presentation.h) -----
  //
  // The frame above is the machine's, 320 by 200 whatever a player chose,
  // and is what a recording, a dump and the screen text are about. This is
  // what goes in front of a person: the same frame with neither of the two
  // seams about the picture on, and a picture made from it otherwise, 424
  // wide with `widescreen`. A page that never asks shows the frame.

  /// Bring the picture up to the latest frame. True when there is something
  /// new to draw. Once for each frame that was run, before the three below
  /// are read: a glide is made a frame at a time.
  composePicture() {
    return this.module._af_machine_picture_compose(this.handle) !== 0;
  }

  /// 320, or with `widescreen` on 424 or what `setPictureWidth()` asked for;
  /// and 200.
  pictureWidth() {
    return this.module._af_machine_picture_width(this.handle);
  }

  pictureHeight() {
    return this.module._af_machine_picture_height(this.handle);
  }

  /// How wide `widescreen` makes the picture, from the next
  /// `composePicture()` on (#724): a multiple of eight from 320 to 424. True
  /// if it took; false, and the width what it was, for any other number. For
  /// a page to call whenever its box changes, the seam on or off, and it
  /// outlasts a reset.
  setPictureWidth(width) {
    return (
      width === width >>> 0 &&
      this.module._af_machine_set_picture_width(this.handle, width) === AF_OK
    );
  }

  /// A live view of the picture, `pictureWidth() * pictureHeight()` palette
  /// indices. `framebufferView()`'s rule, and one more: the picture is not
  /// always in the same place, so ask again after every compose.
  pictureView() {
    const ptr = this.module._af_machine_picture(this.handle);
    return this.module.HEAPU8.subarray(ptr, ptr + this.pictureWidth() * this.pictureHeight());
  }

  /// And of the palette it is read through, as `paletteView()` is.
  picturePaletteView() {
    const ptr = this.module._af_machine_picture_palette(this.handle);
    return this.module.HEAPU8.subarray(ptr, ptr + this.paletteEntries() * 3);
  }

  /// The pixel of the machine's frame shown at pixel `x`, `y` of the
  /// picture, or nearest to it: `{ x, y }`, as `postPointer()` takes them.
  pictureToFrame(x, y) {
    const packed = this.module._af_machine_picture_to_frame(this.handle, x, y) >>> 0;
    return { x: packed & 0xffff, y: packed >>> 16 };
  }

  /// Where the part of the picture that is finer than its pixels goes, in a
  /// box of `across` by `down` of the display's pixels with the whole picture
  /// in it: `{ left, top, across, down }`, or null while there is none. It is
  /// the 3D view, with `smooth-view` on.
  pictureFine(across, down) {
    const scratch = this.module._malloc(16);
    if (scratch === 0) throw new Error('out of wasm heap while asking for the fine part');
    try {
      if (this.module._af_machine_picture_fine(this.handle, across, down, scratch) === 0) {
        return null;
      }
      const at = new DataView(this.module.HEAPU8.buffer, scratch, 16);
      const [left, top, wide, high] = [0, 4, 8, 12].map((i) => at.getUint32(i, true));
      return { left, top, across: wide, down: high };
    } finally {
      this.module._free(scratch);
    }
  }

  /// Another number whenever `drawPictureFine()` would draw something else.
  pictureFineChanges() {
    return this.module._af_machine_picture_fine_changes(this.handle);
  }

  /// Draw that part: red, green, blue and 255 a byte each, row by row, in a
  /// live view that is good until the next call of anything. Null while there
  /// is no such part. The room for it is kept, since a glide wants it sixty
  /// times a second.
  drawPictureFine(across, down) {
    const part = this.pictureFine(across, down);
    if (part === null) return null;
    const size = part.across * part.down * 4;
    if (this.fineRoom === undefined || this.fineRoom.size < size) {
      if (this.fineRoom !== undefined) this.module._free(this.fineRoom.at);
      this.fineRoom = undefined;
      const at = this.module._malloc(size);
      if (at === 0) throw new Error('out of wasm heap while drawing the fine part');
      this.fineRoom = { at, size };
    }
    const { at } = this.fineRoom;
    const drawn = this.module._af_machine_picture_draw_fine(this.handle, across, down, at, size);
    return this.module.HEAPU8.subarray(at, at + drawn);
  }

  /// The text on the screen now, read back in the program's own font
  /// (`machine/screen_text.h`): `{ rows }`, grouped by `screenTextRows()`
  /// below, or `{ rows: null, reason }` when there is none to read —
  /// `no_program`, `wrong_binary` (a program this build has no font
  /// location for) or `no_font` (the program has not installed it yet).
  ///
  /// A read, like `framebufferView()`: taken between `runUntil()` calls,
  /// computed on the spot, and nothing about the machine changes.
  screenText() {
    const columns = this.module._af_screen_text_columns();
    const rows = this.module._af_screen_text_rows();
    const size = columns * rows * SCREEN_TEXT_CELL_BYTES;
    const whyMax = 32;
    const scratch = this.module._malloc(size + whyMax);
    if (scratch === 0) {
      throw new Error('out of wasm heap while reading the screen text');
    }
    try {
      const status = this.module._af_machine_screen_text(
        this.handle,
        scratch,
        size,
        scratch + size,
        whyMax,
      );
      if (status !== AF_OK) return { rows: null, reason: 'no_machine' };
      const heap = this.module.HEAPU8;
      let end = scratch + size;
      while (end < scratch + size + whyMax && heap[end] !== 0) end += 1;
      const reason = String.fromCharCode(...heap.subarray(scratch + size, end));
      if (reason !== 'none') return { rows: null, reason };
      return {
        rows: screenTextRows(heap.slice(scratch, scratch + size), columns, rows),
      };
    } finally {
      this.module._free(scratch);
    }
  }

  /// Copy `bytes` into the machine's RAM at physical `address`. Answers
  /// an AF_* status.
  writeMemory(address, bytes) {
    const scratch = this.module._malloc(bytes.length);
    if (scratch === 0) {
      throw new Error('out of wasm heap while writing machine memory');
    }
    try {
      this.module.HEAPU8.set(bytes, scratch);
      return this.module._af_machine_write_memory(
        this.handle,
        address,
        scratch,
        bytes.length,
      );
    } finally {
      this.module._free(scratch);
    }
  }

  /// Copy `length` bytes of the machine's RAM at physical `address` back
  /// out, as a fresh `Uint8Array`, or null when the ABI refused — a span
  /// that runs off the end of the megabyte, or no machine at all. The
  /// other half of `writeMemory()`, and the way a caller looks at a
  /// result block a program left behind.
  ///
  /// A copy rather than a view, unlike `framebufferView()`: that one is
  /// a window onto storage the machine keeps for as long as it lives, and
  /// this one is a snapshot of memory the machine goes on changing. Handing
  /// back a subarray of the scratch buffer would hand back a view of heap
  /// this method frees on its way out.
  readMemory(address, length) {
    if (length <= 0) return new Uint8Array(0);
    const scratch = this.module._malloc(length);
    if (scratch === 0) {
      throw new Error('out of wasm heap while reading machine memory');
    }
    try {
      const status = this.module._af_machine_read_memory(
        this.handle,
        address,
        scratch,
        length,
      );
      if (status !== AF_OK) return null;
      return this.module.HEAPU8.slice(scratch, scratch + length);
    } finally {
      this.module._free(scratch);
    }
  }

  /// Set the four entry-point registers a placed program needs
  /// (abi.h — everything else is already at its power-on value).
  setEntry(cs, ip, ss, sp) {
    return this.module._af_machine_set_entry(this.handle, cs, ip, ss, sp);
  }

  /// Post an XT make/break scancode (0x01-0x53, or a cursor-pad key's
  /// 0x67-0x73, keyboard.h), stamped at the machine's current virtual time.
  postKey(scancode, down) {
    return this.module._af_machine_post_key(
      this.handle,
      scancode,
      down ? AF_KEY_DOWN : AF_KEY_UP,
    );
  }

  // --- The mouse (#683, machine/mouse.h) ---------------------------------
  //
  // A machine has none unless a host plugs one in, and plugging one in is
  // an initial condition like the speed: before the first run, and never
  // under a replay, whose recording says which machine it was made on.

  /// Plug a mouse in, or take it out.
  setMouse(present) {
    return this.module._af_machine_set_mouse(this.handle, present ? 1 : 0);
  }

  /// True when this machine has a mouse.
  hasMouse() {
    return this.module._af_machine_mouse(this.handle) !== 0;
  }

  /// The pointer is over this pixel of the frame. `AF_INVALID` for a
  /// pixel outside it, and on a machine with no mouse.
  postPointer(x, y) {
    return this.module._af_machine_post_pointer(this.handle, x, y);
  }

  /// A button, `AF_MOUSE_LEFT` or `AF_MOUSE_RIGHT`, went down or came up.
  /// Posted through a `PointerFeed`, below, a click lasts long enough to
  /// be seen.
  postMouseButton(button, down) {
    return this.module._af_machine_post_mouse_button(
      this.handle,
      button,
      down ? AF_KEY_DOWN : AF_KEY_UP,
    );
  }

  /// True while the program's own cursor is on the frame, which is when a
  /// page showing the frame hides its own pointer over it.
  mouseCursorShown() {
    return this.module._af_machine_mouse_cursor_shown(this.handle) !== 0;
  }

  setWallClock(year, month, day, hour, minute, second, centisecond = 0) {
    return this.module._af_machine_set_wall_clock(
      this.handle,
      year,
      month,
      day,
      hour,
      minute,
      second,
      centisecond,
    );
  }

  /// Drain up to `max` bytes of DOS console output, as a fresh
  /// `Uint8Array` copy — code page 437 bytes, not text (platform.h);
  /// transcoding is app.mjs's job, not this one's.
  readConsole(max = 4096) {
    const scratch = this.module._malloc(max);
    if (scratch === 0) {
      throw new Error('out of wasm heap while draining the console');
    }
    try {
      const count = this.module._af_machine_read_console(
        this.handle,
        scratch,
        max,
      );
      return this.module.HEAPU8.slice(scratch, scratch + count);
    } finally {
      this.module._free(scratch);
    }
  }

  consolePending() {
    return this.module._af_machine_console_pending(this.handle);
  }

  consoleDropped() {
    return this.module._af_machine_console_dropped(this.handle);
  }

  /// Drain up to `max` characters of the running diagnostic log, as a
  /// string.
  ///
  /// What a C++ host is handed as records (machine/diagnostics.h) reaches
  /// this one as the lines core renders from them - the same characters
  /// the SDL host prints for the same record, which is the whole point of
  /// the channel (machine/log.h, #108). Notices and seam transitions
  /// always; service calls and file events after `setTrace(true)`.
  ///
  /// ASCII, not code page 437: unlike the console, these lines are
  /// written by core rather than by the program, so there is nothing here
  /// for the app to transcode. A drain can end mid-line, so a caller that
  /// wants whole lines appends what it gets and splits on the newline
  /// (app.mjs does).
  readLog(max = 8192) {
    const scratch = this.module._malloc(max);
    if (scratch === 0) {
      throw new Error('out of wasm heap while draining the log');
    }
    try {
      const count = this.module._af_machine_read_log(this.handle, scratch, max);
      const bytes = this.module.HEAPU8.subarray(scratch, scratch + count);
      let text = '';
      for (const byte of bytes) {
        text += String.fromCharCode(byte);
      }
      return text;
    } finally {
      this.module._free(scratch);
    }
  }

  logPending() {
    return this.module._af_machine_log_pending(this.handle);
  }

  /// Lines the ring had no room for, over the whole run - see abi.h. A
  /// count, not a length: a line that will not fit is dropped whole.
  logDropped() {
    return this.module._af_machine_log_dropped(this.handle);
  }

  /// Throw away what has not been drained. A host's call and not
  /// `reset()`'s: the log is not machine state (machine/log.h).
  clearLog() {
    return this.module._af_machine_clear_log(this.handle);
  }

  /// Pull `frames` mono samples at `sampleRate`. Answers `{ settled,
  /// samples }`: `samples` is always `frames` long (platform.h's "out is
  /// always written in full"), `settled` is how many of those came from
  /// settled virtual time.
  ///
  /// This is the one ABI call platform.h permits off the machine thread —
  /// see audio-worklet.mjs's own top comment for why this host still
  /// calls it on the main thread and posts the result across, which the
  /// contract explicitly allows ("one thread, any thread" includes the
  /// machine's own).
  renderAudio(frames, sampleRate) {
    const byteLength = frames * 4;
    const scratch = this.module._malloc(byteLength);
    if (scratch === 0) {
      throw new Error('out of wasm heap while rendering audio');
    }
    try {
      const settled = this.module._af_machine_render_audio(
        this.handle,
        scratch,
        frames,
        sampleRate,
      );
      const samples = new Float32Array(frames);
      samples.set(
        this.module.HEAPF32.subarray(scratch >> 2, (scratch >> 2) + frames),
      );
      return { settled, samples };
    } finally {
      this.module._free(scratch);
    }
  }

  audioUnderruns() {
    return this.module._af_machine_audio_underruns(this.handle);
  }

  audioResyncs() {
    return this.module._af_machine_audio_resyncs(this.handle);
  }

  // --- The edge log (#148) ----------------------------------------------
  //
  // What the machine published, in ticks and levels, rather than what a
  // filter made of it. The SDL host's `--dump` has written this beside
  // the WAV since #106; `tools/drive.mjs --dump` writes the same file
  // now, which is what makes the two hosts' *machines* comparable and
  // not only their renderings.

  /// Start or stop logging. A setting, not machine state: `reset()`
  /// leaves it alone and no hash sees it (abi.h).
  logEdges(on) {
    this.module._af_machine_audio_log_edges(this.handle, on ? 1 : 0);
  }

  loggingEdges() {
    return this.module._af_machine_audio_logging_edges(this.handle) !== 0;
  }

  /// Drain up to `max` edges. Answers an array of `{ at, level }`, oldest
  /// first, and removes exactly those from the log.
  ///
  /// Two scratch buffers because the ABI takes two parallel arrays, and
  /// re-derived views because a `_malloc` may have grown memory and
  /// detached any view held across it (abi.h's trap, and this file's
  /// rule at the top of the class).
  readEdges(max = 256) {
    const ticks = this.module._malloc(max * 8);
    const levels = this.module._malloc(max);
    if (ticks === 0 || levels === 0) {
      this.module._free(ticks);
      this.module._free(levels);
      throw new Error('out of wasm heap while draining the edge log');
    }
    try {
      const got = this.module._af_machine_audio_read_edges(
        this.handle,
        ticks,
        levels,
        max,
      );
      const at = new Float64Array(
        this.module.HEAPU8.buffer,
        ticks,
        got,
      );
      const level = this.module.HEAPU8.subarray(levels, levels + got);
      const out = [];
      for (let i = 0; i < got; i += 1) {
        out.push({ at: at[i], level: level[i] !== 0 });
      }
      return out;
    } finally {
      this.module._free(ticks);
      this.module._free(levels);
    }
  }

  audioEdgesDropped() {
    return this.module._af_machine_audio_edges_dropped(this.handle);
  }

  audioEdgesPending() {
    return this.module._af_machine_audio_edges_pending(this.handle);
  }

  // --- The filesystem (M3-F2, #84) --------------------------------------
  //
  // The wasm counterpart of the directory the SDL host is pointed at. A
  // browser cannot hand the core a directory, so it hands it one file at
  // a time.
  //
  // **Nothing here does name logic.** Paths go across as raw text and
  // core canonicalizes them (abi.h): a page that decided for itself what
  // `Save1.Dat` meant would be a second implementation of the rule that
  // says whether two programs are looking at the same file. Since #146
  // that includes the separator — `SAVE/SAVE1.DAT` is handed over with
  // its `/` intact and core decides what it means.

  /// Empty the filesystem. What to call before taking a second directory
  /// from the player.
  vfsClear() {
    return this.module._af_machine_vfs_clear(this.handle);
  }

  /// Put `bytes` (a Uint8Array) at `path` — `START.EXE` at the root,
  /// `SAVE/SAVE1.DAT` a directory down, either separator (#146). The
  /// directories on the way are made in core.
  ///
  /// `AF_INVALID` for a path no DOS path can equal — which is the useful
  /// answer, not a failure: a real game directory has files in it DOS
  /// could never have named, and this is where a caller gets its
  /// "skipped" list.
  ///
  /// `AF_NO_ROOM` when the filesystem is full, which is the other kind
  /// of skip and must not be printed as the same one (#158). Use
  /// `describeSkip()` above rather than spelling either out again.
  vfsPut(path, bytes) {
    return this.#withCString(path, (pathPtr) => {
      const size = bytes ? bytes.length : 0;
      if (size === 0) {
        return this.module._af_machine_vfs_put(this.handle, pathPtr, 0, 0);
      }
      const scratch = this.module._malloc(size);
      if (scratch === 0) {
        throw new Error('out of wasm heap while putting a file');
      }
      try {
        this.module.HEAPU8.set(bytes, scratch);
        return this.module._af_machine_vfs_put(this.handle, pathPtr, scratch, size);
      } finally {
        this.module._free(scratch);
      }
    });
  }

  /// Every **file** on the filesystem, wherever it lives, as
  /// `{ name, path, size }` — `name` the leaf, `path` the whole thing
  /// (`\\SAVE\\SAVE1.DAT`), in the walk order core pins: depth-first
  /// from the root, each directory's entries in name order, so a listing
  /// is the same on every host and in every run.
  ///
  /// **The whole tree, since M5-D2 (#170), and it was the root alone.**
  /// `vfsPut()` has reached below the root since #146 and this never
  /// followed it, so a page could hand over an installation and not read
  /// back one thing under `\\SAVE\\` — the same gap #146 closed on the
  /// way in, still open on the way out.
  ///
  /// Files, and only files (abi.h): what this lists is exactly what
  /// `vfsGet()` can read and `vfsRemove()` can take away, which is why a
  /// row needs no kind flag. An *empty* directory is invisible here, and
  /// nothing a caller could do with this listing could be done to one.
  vfsList() {
    const count = this.module._af_machine_vfs_count(this.handle);
    const entries = [];
    // 13 is `FILENAME.EXT` and its terminator; the ABI refuses a smaller
    // buffer rather than truncating a name. The path needs the whole of
    // AF_PATH_CAPACITY, which is core's own `dos_path_capacity`.
    const scratch = this.module._malloc(16 + AF_PATH_CAPACITY);
    if (scratch === 0) {
      throw new Error('out of wasm heap while listing the filesystem');
    }
    const pathScratch = scratch + 16;
    try {
      for (let i = 0; i < count; ++i) {
        const length = this.module._af_machine_vfs_name_at(this.handle, i, scratch, 16);
        if (length === 0) continue;
        const pathLength = this.module._af_machine_vfs_path_at(
          this.handle,
          i,
          pathScratch,
          AF_PATH_CAPACITY,
        );
        const bytes = this.module.HEAPU8.subarray(scratch, scratch + length);
        const pathBytes = this.module.HEAPU8.subarray(
          pathScratch,
          pathScratch + pathLength,
        );
        entries.push({
          name: String.fromCharCode(...bytes),
          path: String.fromCharCode(...pathBytes),
          size: this.module._af_machine_vfs_size_at(this.handle, i),
        });
      }
    } finally {
      this.module._free(scratch);
    }
    return entries;
  }

  /// How many bytes the file at `path` holds — zero for a path that names
  /// no file, and zero for a file of no bytes, which `vfsGet()` tells
  /// apart.
  vfsSize(path) {
    return this.#withCString(path, (ptr) =>
      this.module._af_machine_vfs_size(this.handle, ptr),
    );
  }

  /// Read `path` back out as a `Uint8Array`, or null if it could not be
  /// read whole.
  ///
  /// The read half of the door #170 opened: until it, a browser could
  /// hand an installation over one file at a time and never get one byte
  /// back. What wants it is a page persisting what the program wrote —
  /// the exploration sidecar now (#173), IndexedDB next.
  ///
  /// Query, then fill, which is this ABI's shape everywhere. The copy out
  /// of linear memory is a `slice()` and not a `subarray()`: a view is
  /// detached the moment the heap grows (abi.h), and what a caller does
  /// with these bytes is its own business and may well allocate.
  vfsGet(path) {
    return this.#withCString(path, (ptr) => {
      const size = this.module._af_machine_vfs_size(this.handle, ptr);
      const scratch = size === 0 ? 0 : this.module._malloc(size);
      if (size !== 0 && scratch === 0) {
        throw new Error('out of wasm heap while reading a file back');
      }
      try {
        const status = this.module._af_machine_vfs_get(
          this.handle,
          ptr,
          scratch,
          size,
        );
        if (status !== AF_OK) return null;
        return this.module.HEAPU8.slice(scratch, scratch + size);
      } finally {
        if (scratch !== 0) this.module._free(scratch);
      }
    });
  }

  /// Delete the file at `path`. `AF_OK` when it is gone, `AF_INVALID` for
  /// a path that names no file, a directory, or the root.
  ///
  /// A file, and only a file: the directory it was in stays, because
  /// `machine::filesystem` has no `rmdir` and inventing one above the
  /// interface that owns path semantics is the thing #146 settled must
  /// not happen (abi.h has the whole argument). `vfsClear()` is what
  /// removes directories.
  vfsRemove(path) {
    return this.#withCString(path, (ptr) =>
      this.module._af_machine_vfs_remove(this.handle, ptr),
    );
  }

  vfsBytesUsed() {
    return this.module._af_machine_vfs_bytes_used(this.handle);
  }

  /// How many times what the filesystem holds has changed (M5-C1, #228).
  ///
  /// One integer, so a write-back loop can ask every frame whether the
  /// disk moved and walk it only when the answer differs from the last
  /// one it saw. The same shape `frameGeneration()` has, and the same
  /// rule: **the number means nothing on its own** — the first value read
  /// is a baseline, not a claim, and zero is what a machine with no
  /// filesystem answers as well as what one nothing has happened to
  /// answers.
  ///
  /// Moved by a write that landed bytes, a create, a truncate, an
  /// unlink and a mkdir, whether the program made them or this host did
  /// through `vfsPut()` / `vfsRemove()` / `vfsClear()`. **Not** moved by
  /// a read, an open, a close or a directory listing — the game's own
  /// load menu walks `\\SAVE\\` every time a player opens it, and a
  /// counter that moved for that would be one a save loop could not use.
  ///
  /// Not an mtime and not a diff: it says something changed, never what.
  /// Finding out is the walk this is meant to save you from doing sixty
  /// times a second.
  vfsGeneration() {
    return this.module._af_machine_vfs_generation(this.handle);
  }

  /// The SHA-256 of `name` as 64 lowercase hex characters, or null if the
  /// file could not be read. The identity of a player's file (PLAN.md
  /// §2), and the same digest the desktop host prints at load.
  vfsFingerprint(name) {
    return this.#withCString(name, (namePtr) => {
      const scratch = this.module._malloc(72);
      if (scratch === 0) {
        throw new Error('out of wasm heap while fingerprinting');
      }
      try {
        const length = this.module._af_machine_vfs_fingerprint(
          this.handle,
          namePtr,
          scratch,
          72,
        );
        if (length === 0) return null;
        const bytes = this.module.HEAPU8.subarray(scratch, scratch + length);
        return String.fromCharCode(...bytes);
      } finally {
        this.module._free(scratch);
      }
    });
  }

  /// Load an MZ program off the filesystem: relocations, PSP, entry
  /// state. `AF_OK`, or `AF_INVALID` with `loadError()` saying why.
  loadFromVfs(name, commandTail = '') {
    return this.#withCString(name, (namePtr) =>
      this.#withCString(commandTail, (tailPtr) =>
        this.module._af_machine_load_from_vfs(this.handle, namePtr, tailPtr),
      ),
    );
  }

  /// The same load with the program taken to be the edition `word` names,
  /// whatever its bytes hash to: for somebody writing a program, whose
  /// fingerprint is another at every build (`abi.h`). `AF_UNRECOGNIZED` for
  /// a word that is no edition's. `programFingerprint()` is then the
  /// edition's, and `vfsFingerprint()` still the file's own.
  loadFromVfsAs(name, word, commandTail = '') {
    return this.#withCString(name, (namePtr) =>
      this.#withCString(commandTail, (tailPtr) =>
        this.#withCString(word, (wordPtr) =>
          this.module._af_machine_load_from_vfs_as(this.handle, namePtr, tailPtr, wordPtr),
        ),
      ),
    );
  }

  /// Why the last `loadFromVfs()` failed — the value of
  /// `machine::loader_error`, 0 when the last one succeeded.
  loadError() {
    return this.module._af_machine_load_error(this.handle);
  }

  // --- The directory it starts in (#397) ---------------------------------
  //
  // The copies on sale are run from `C:\POOLRAD`, not the root: their
  // launchers mount the folder one directory down and change into it.
  // A page that puts such a copy at `\POOLRAD\` makes that directory
  // current **after the files are in and before `saveSidecars()` and
  // `loadFromVfs()`** — the sidecars look for the save directory in it,
  // and the program opens its own files in it. `loadFromVfs()` still
  // takes a path from the root: `\POOLRAD\START.EXE`.

  /// Make `path` (`\POOLRAD`, `POOLRAD`, `/POOLRAD/`; `\` or `''` is the
  /// root) the directory relative names resolve in. `AF_OK`, or
  /// `AF_INVALID` for a path that names no directory, and nothing changed.
  setCurrentDirectory(path) {
    return this.#withCString(path, (ptr) =>
      this.module._af_machine_set_current_directory(this.handle, ptr),
    );
  }

  /// The current directory, `\POOLRAD`, or `\` for the root.
  currentDirectory() {
    return this.#text(
      (out, max) => this.module._af_machine_current_directory(this.handle, out, max),
      112,
    );
  }

  /// Where the program will save, read the way it reads it — its configuration file
  /// in the current directory, its save-directory line against the same:
  /// `{ directory: '\\POOLRAD\\SAVE', trouble: 'none' }`, or
  /// `{ directory: null, trouble }` with `no-config`, `unreadable`,
  /// `too-short` or `not-a-path` when the copy does not say. Nothing is
  /// assumed in its place, and `saveLayer()` answers null for such a copy.
  saveDirectory() {
    const directory = this.#text(
      (out, max) => this.module._af_machine_save_directory(this.handle, out, max),
      112,
    );
    const trouble =
      this.#text(
        (out, max) => this.module._af_machine_save_directory_trouble(this.handle, out, max),
        32,
      ) ?? 'none';
    return { directory, trouble };
  }

  // --- Identity and seams (M4-F1 #95, M4-F4 #98) -------------------------
  //
  // `loadFromVfs()` identifies the program as it loads it (abi.h), and
  // these read the answer: which known edition it is, or null for one
  // this build does not recognize — in which case no seam is available,
  // which is PLAN.md §5's rule and not a failure — and the seam list, to
  // show and to toggle. Toggling is configuration: a page does it between
  // `runUntil()` calls, never from inside one.

  /// The edition the loaded program is, as a name, or null when it is
  /// unrecognized or nothing is loaded.
  edition() {
    return this.#text((out, max) => this.module._af_machine_edition(this.handle, out, max), 128);
  }

  /// The speed to start the loaded program at when the player has chosen
  /// none, as one of `SPEED_PRESETS`' names: the edition row's own
  /// (machine/edition.h), and the machine's default for a program this
  /// build does not know. Asking sets nothing.
  editionSpeed() {
    const preset = this.module._af_machine_edition_speed(this.handle);
    return Object.keys(SPEED_PRESETS).find((name) => SPEED_PRESETS[name] === preset);
  }

  /// The SHA-256 of the loaded program, or null when nothing is loaded.
  programFingerprint() {
    return this.#text(
      (out, max) => this.module._af_machine_program_fingerprint(this.handle, out, max),
      72,
    );
  }

  /// The loaded program's **save layer** (#208): which of the files on
  /// this machine's filesystem are the player's, and which of those make
  /// up a save slot. `null` when nothing is loaded, and `null` for a
  /// program this build has no table for — the same honest "I do not
  /// know this file" `edition()` answers, and a page that gets it should
  /// persist nothing rather than persist a guess.
  ///
  /// `{ slots, members, files: [{ pattern, kind, required, about }] }`.
  /// `slots` is the slot letters in the order the program asks the
  /// directory about them; `members` is what `<N>` runs up to. A pattern
  /// carries its placeholders — `<S>` a slot letter, `<N>` a
  /// party-member index, `<NAME>` a DOS name the player chose — and
  /// `saveLayerOf()` below is the other direction, which is the one a
  /// page writing `\\SAVE\\` back into IndexedDB actually calls.
  ///
  /// **Rendered, not restated.** A page that kept its own list of which
  /// names are saves would be a second answer to the question of what
  /// belongs to the publisher and what belongs to the player, and it is
  /// the one question this project cannot have two answers to.
  saveLayer() {
    const count = this.module._af_machine_save_layer_count(this.handle);
    if (count === 0) {
      return null;
    }
    const files = [];
    for (let i = 0; i < count; ++i) {
      files.push({
        pattern:
          this.#text((out, max) => this.module._af_machine_save_layer_pattern_at(this.handle, i, out, max), 64) ?? '',
        kind:
          this.#text((out, max) => this.module._af_machine_save_layer_kind_at(this.handle, i, out, max), 32) ?? '',
        about:
          this.#text((out, max) => this.module._af_machine_save_layer_about_at(this.handle, i, out, max), 256) ?? '',
        required: this.module._af_machine_save_layer_required_at(this.handle, i) !== 0,
      });
    }
    return {
      slots: this.#text((out, max) => this.module._af_machine_save_layer_slots(this.handle, out, max), 64) ?? '',
      members: this.module._af_machine_save_layer_members(this.handle),
      files,
    };
  }

  /// Read one path against the loaded program's save layer.
  ///
  /// `{ row, kind, required, slot, member }` for a path the layer
  /// claims; `null` for one it does not, which is the answer for every
  /// game file and the one a page splitting its filesystem is asking
  /// for. `slot` is the letter or `null`; `member` the party-member
  /// index or 0.
  ///
  /// The path is spelled the way `vfsGet()` takes one — `/` and `\\`
  /// alike — and is canonicalized in core before it is matched (#146),
  /// so a page cannot reach a different answer by spelling a name
  /// differently.
  saveLayerOf(path) {
    return this.#withCString(path, (ptr) => {
      // `>>> 0` because a `uint32_t` comes back through wasm as a signed
      // i32 and `AF_SAVE_LAYER_NO_ROW` is 0xFFFFFFFF, which arrives as
      // -1. Comparing against the constant without the coercion is a
      // check that never fires, and the symptom is every game file
      // reported as belonging to the player.
      const row = this.module._af_machine_save_layer_row_of(this.handle, ptr) >>> 0;
      if (row === 0xffffffff) {
        return null;
      }
      const slot = this.module._af_machine_save_layer_slot_of(this.handle, ptr);
      return {
        row,
        kind: this.#text((out, max) => this.module._af_machine_save_layer_kind_at(this.handle, row, out, max), 32) ?? '',
        required: this.module._af_machine_save_layer_required_at(this.handle, row) !== 0,
        slot: slot === 0 ? null : String.fromCharCode(slot),
        member: this.module._af_machine_save_layer_member_of(this.handle, ptr),
      };
    });
  }

  /// The whole-state hash right now, as 64 lowercase hex characters, or
  /// null if it could not be taken. The same digest a recording's
  /// checkpoint carries (docs/replay.md §2), so a page can take one at
  /// any moment and compare it against a golden by eye.
  stateHash() {
    return this.#text(
      (out, max) => this.module._af_machine_state_hash(this.handle, out, max),
      72,
    );
  }

  /// Run this machine through `text`, a recording, and answer
  /// `{ ok, report }` — whether it was that run, and the one line saying
  /// what was verified or what differed first and where.
  ///
  /// The machine must be freshly reset with the program loaded and
  /// nothing else done to it; this drives it to the recording's end. The
  /// recording's own speed and seams are applied before they are checked,
  /// because a replay is the run the recording names (docs/replay.md §4).
  ///
  /// The text goes over as bytes rather than as a C string: a recording
  /// is ASCII by construction but it is also long, and passing a length
  /// beats hunting for a terminator in a megabyte.
  verifyRecording(text) {
    const source = String(text ?? '');
    const scratch = this.module._malloc(source.length + 1);
    if (scratch === 0) {
      throw new Error('out of wasm heap while passing a recording');
    }
    const report = this.module._malloc(512);
    if (report === 0) {
      this.module._free(scratch);
      throw new Error('out of wasm heap while passing a recording');
    }
    try {
      const heap = this.module.HEAPU8;
      for (let i = 0; i < source.length; ++i) {
        const code = source.charCodeAt(i);
        heap[scratch + i] = code < 0x100 ? code : 0x3f; // '?'
      }
      heap[scratch + source.length] = 0;
      const status = this.module._af_machine_verify_recording(
        this.handle,
        scratch,
        source.length,
        report,
        512,
      );
      let end = report;
      while (this.module.HEAPU8[end] !== 0 && end < report + 512) ++end;
      const line = String.fromCharCode(
        ...this.module.HEAPU8.subarray(report, end),
      );
      return { ok: status === AF_OK, status, report: line };
    } finally {
      this.module._free(report);
      this.module._free(scratch);
    }
  }

  /// Every seam this build's registry holds, as `{ id, about, state,
  /// reason, armed, fired }`, in registry order. `state` is one of the
  /// AF_SEAM_* values above; `reason` is the spelling core gives it
  /// (`none`, `wrong_binary`, `module_not_resident`, ...).
  ///
  /// `armed` and `fired` are different claims and both are wanted
  /// (#131): `armed` says an address was computed from the seam's fact
  /// table, `fired` says a handler actually ran there. A seam that is on
  /// and armed and has fired nothing is the failure that reads exactly
  /// like success, and until #147 a browser could not say so.
  ///
  /// `trigger`, `waiting`, `reached`, `waited` and `pulledAt` are
  /// #161's: whether this seam is pulled rather than left on, whether a
  /// pull is outstanding, how often its point has been arrived at at
  /// all, and what the last pull cost in ticks.
  ///
  /// `setting` is #531's: `null` for a seam that takes no number, or
  /// `{ name, unit, minimum, maximum, step, initial, value }` for one
  /// that does — `value` is what it is now, set or initial.
  seamList() {
    const count = this.module._af_machine_seam_count(this.handle);
    const seams = [];
    for (let i = 0; i < count; ++i) {
      seams.push({
        id: this.#text((out, max) => this.module._af_machine_seam_id(this.handle, i, out, max), 64) ?? '',
        // Room for a paragraph: a sentence longer than the buffer comes
        // back as nothing at all, not cut short, and at 256 bytes
        // `modern-controls`' own did (#680). `abi_test.cpp` holds every
        // seam this build carries to this number.
        about: this.#text((out, max) => this.module._af_machine_seam_about(this.handle, i, out, max), 1024) ?? '',
        state: this.module._af_machine_seam_state(this.handle, i),
        reason: this.#text((out, max) => this.module._af_machine_seam_reason(this.handle, i, out, max), 64) ?? '',
        // What the row means, as one sentence core decided (#163).
        // Empty when the numbers say everything there is to say.
        reading: this.#text((out, max) => this.module._af_machine_seam_reading(this.handle, i, out, max), 128) ?? '',
        // Whether it is about the picture a page shows and nothing in the
        // machine, and whether it is on for a player who never said
        // otherwise, which only such a seam may be (#718, #719). The
        // machine turns nothing on: `startingSeams()` in toggle-panel.mjs
        // is the page's rule.
        view: this.module._af_machine_seam_view(this.handle, i) !== 0,
        startsOn: this.module._af_machine_seam_starts_on(this.handle, i) !== 0,
        armed: this.module._af_machine_seam_armed(this.handle, i) !== 0,
        fired: this.module._af_machine_seam_fired(this.handle, i),
        trigger: this.module._af_machine_seam_triggered(this.handle, i) !== 0,
        waiting: this.module._af_machine_seam_waiting(this.handle, i) !== 0,
        reached: this.module._af_machine_seam_reached(this.handle, i),
        waited: this.module._af_machine_seam_waited(this.handle, i),
        pulledAt: this.module._af_machine_seam_pulled_at(this.handle, i),
        // What document this seam is gated on, in core's words (#171).
        // `no document` for every seam in this build since #290: the
        // code-wheel seam was the one gate, and it waits for a person
        // answering the challenge now rather than for a PDF (#291).
        gate: this.#text((out, max) => this.module._af_machine_seam_gate(this.handle, i, out, max), 64) ?? '',
        setting: this.#seamSetting(i),
      });
    }
    return seams;
  }

  /// Seam `index`'s number (#531), or null when it takes none: a seam
  /// with a setting always has a name, so an empty name is the answer.
  #seamSetting(index) {
    const name = this.#text(
      (out, max) => this.module._af_machine_seam_setting_name(this.handle, index, AF_SEAM_SETTING_NAME, out, max),
      64,
    );
    if (name === null) return null;
    const limit = (which) => this.module._af_machine_seam_setting_limit(this.handle, index, which) >>> 0;
    return {
      name,
      unit:
        this.#text(
          (out, max) => this.module._af_machine_seam_setting_name(this.handle, index, AF_SEAM_SETTING_UNIT, out, max),
          64,
        ) ?? '',
      minimum: limit(AF_SEAM_SETTING_MINIMUM),
      maximum: limit(AF_SEAM_SETTING_MAXIMUM),
      step: limit(AF_SEAM_SETTING_STEP),
      initial: limit(AF_SEAM_SETTING_INITIAL),
      value: this.module._af_machine_seam_setting(this.handle, index) >>> 0,
    };
  }

  /// Set the number of the seam called `id` (#531), on or off. True if
  /// it took; false for no such seam, one that takes no number, or a
  /// value outside its bounds — refused, not clamped, and nothing
  /// changed. Configuration like `seamEnable`, and it outlasts a reset.
  setSeamSetting(id, value) {
    if (!Number.isInteger(value) || value < 0 || value > 0xffffffff) return false;
    return (
      this.#withCString(id, (ptr) => this.module._af_machine_seam_set_setting(this.handle, ptr, value >>> 0)) === AF_OK
    );
  }

  /// Pull the trigger of a seam that takes one (#161). `AF_OK` if the
  /// latch took, `AF_INVALID` if there is no such seam, if it does not
  /// take a trigger, or if it is off.
  ///
  /// A configuration call between frames, like `seamEnable` — the page
  /// does it in a click handler, which runs between two rAF callbacks
  /// and so never from inside `runUntil()`.
  seamPull(id) {
    return this.#withCString(id, (ptr) => this.module._af_machine_seam_pull(this.handle, ptr));
  }

  /// Keep this playthrough's progress beside its saves, in this module's
  /// own filesystem (M5-E2c #173, #351) — the same object and the same
  /// files the desktop host's `--save-sidecars` writes, one set per saved
  /// game: what the automap has explored, which journal entries the game
  /// has cited, and whether the party plays in story mode.
  ///
  /// **Call it once the files are in and before the program is loaded**:
  /// turning it on reads where the copy saves off the filesystem, and it
  /// has to be watching before the program loads a slot. Off unless a
  /// caller asks, because writing into a filesystem somebody dropped a
  /// game into is not something to do unasked.
  saveSidecars(on) {
    return this.module._af_web_save_sidecars(this.handle, on ? 1 : 0);
  }

  // --- The journal store (M5-C1, #229) ----------------------------------
  //
  // The store was the one thing a page needed that was not on this
  // façade: its wrappers are module-level functions in `journal.mjs` that
  // take the emscripten module object. That works — `machine.module` is
  // public — but it makes a save layer import a second file and reach
  // through the façade for the thing the façade exists to be.
  //
  // These delegate. They are the *store*, not the ingestion: what comes
  // out, what goes back in, what is in there, whether it has moved since
  // it was last kept — and, since #288, the read log that travels with
  // it.

  /// The store as its file would be, ready to go in a drawer or a file.
  /// An empty store serializes to its header, so a caller with nowhere to
  /// put a header checks `journalStoreStats().size` first.
  journalStoreWrite() {
    return serializeStore(this.module);
  }

  /// A store's own bytes back in, answering a `journal_trouble` — zero
  /// for read, and one of a dozen reasons otherwise. Strict: a file that
  /// is not exactly the format is refused whole rather than half-read, so
  /// a page can say "the journal kept in this browser could not be read
  /// back" and leave the bytes where they are.
  ///
  /// Does **not** raise the changed flag: a store that was read in came
  /// from the caller, which therefore already holds it.
  journalStoreRead(text) {
    return readStore(this.module, text);
  }

  /// `{ size, recognized, corrections, fingerprint }` — how many entries
  /// the store holds, how many have text, how many carry a person's
  /// correction, and the SHA-256 of the store's own bytes. The fingerprint
  /// is the only thing about a store that may be written down anywhere
  /// (`host/journal_store.h`).
  journalStoreStats() {
    return storeStats(this.module);
  }

  /// Whether the store has moved since it was last kept, as a boolean.
  ///
  /// The cheap answer to "should I persist this", and the reason #229
  /// exists: the alternative is serializing the whole store to a string
  /// and comparing it against what was last written, every frame, to
  /// learn a fact the store had already raised.
  journalStoreChanged() {
    return storeChanged(this.module);
  }

  /// Say the bytes are somewhere. **Call it after the write, never
  /// before**: the store cannot know whether a drawer accepted them, and
  /// a flag that lowered itself on read would lose a correction made
  /// between the read and the write.
  journalStoreClearChanged() {
    return clearStoreChanged(this.module);
  }

  /// The store's **read log**, into the machine the reader draws from
  /// (#237, #288).
  ///
  /// A store holds two things and `journalStoreRead()` puts back only
  /// one of them. The text reaches the reader through the host-service
  /// pointer, which is the module's; the log — what the game has cited
  /// and which of it this player has opened — lives in the machine, and
  /// this is what puts it there (#237).
  ///
  /// **Call it after `journalStoreRead()`**, on the machine the reader
  /// will run in: the rows come out of the store, so a store that has
  /// not been read back yet has none to give. Twice is harmless — a log
  /// that already holds a row does not gain a second copy of it.
  ///
  /// `AF_OK`, or `AF_NO_MACHINE` for a machine that has been destroyed.
  journalSeenRestore() {
    return restoreSeen(this.module, this.handle);
  }

  /// What this machine's seams have asked of the host, per service
  /// (M5-D1, #169): `{ service, calls, argument, at }` for each, in the
  /// `machine::seam_host_service` order the ABI numbers them in.
  ///
  /// **Polled, and that is the point.** A page watching only for
  /// something to happen cannot tell a callout that was served from one
  /// that was never made, because both look like nothing (#153) — and
  /// with no host attached, a call is refused and counts nothing at all,
  /// so `calls === 0` on a seam that fired is a finding rather than a
  /// silence.
  ///
  /// `calls` and `argument` are the engine's record of what it routed,
  /// so they read the same here as in the SDL host's end-of-run line.
  /// `at` is this module's own implementation's — the machine's virtual
  /// time at the instant of the call, which is the fact that makes the
  /// call synchronous with the machine rather than queued behind a
  /// frame.
  seamHostServices() {
    return HOST_SERVICES.map((service, which) => ({
      service,
      calls: this.module._af_machine_seam_host_calls(this.handle, which),
      argument: this.module._af_machine_seam_host_argument(this.handle, which),
      at: this.module._af_web_host_service_at(which),
    }));
  }

  // --- Document gates (M5-D3, #171) -------------------------------------
  //
  // PLAN.md §5 gates two enhancements on a document the player holds, and
  // the rule is exact: a possession gate, which demonstrates the player
  // holds the document and no more. So the bytes of a file input cross
  // once, get hashed, and are dropped. Nothing is parsed and nothing is
  // kept.
  //
  // Presenting is configuration, like a seam toggle: a page does it in a
  // change handler, which runs between two rAF callbacks and so never
  // from inside `runUntil()`.

  /// Present `bytes` (a Uint8Array) as a document the player holds.
  ///
  /// Answers `{ status, fingerprint }`. `status` is `AF_OK` when it is an
  /// edition this build knows — and then every gate of that document's
  /// kind is satisfied for the life of this machine — `AF_UNRECOGNIZED`
  /// when the bytes hashed fine and name no edition, and `AF_INVALID` for
  /// no bytes at all.
  ///
  /// The fingerprint comes back **either way**, and that is the point: a
  /// player holding an edition nobody has fingerprinted can be shown the
  /// digest of the file they hold, which is what turns "this does not
  /// work" into a line somebody can add to `machine/document.h`'s table.
  /// A gate that armed on an unrecognized document would be a gate that
  /// armed on anything.
  presentDocument(bytes) {
    const size = bytes ? bytes.length : 0;
    if (size === 0) return { status: AF_INVALID, fingerprint: null };
    const scratch = this.module._malloc(size);
    if (scratch === 0) {
      throw new Error('out of wasm heap while presenting a document');
    }
    const digest = this.module._malloc(72);
    if (digest === 0) {
      this.module._free(scratch);
      throw new Error('out of wasm heap while presenting a document');
    }
    try {
      this.module.HEAPU8.set(bytes, scratch);
      const status = this.module._af_machine_present_document(
        this.handle,
        scratch,
        size,
        digest,
        72,
      );
      let end = digest;
      while (this.module.HEAPU8[end] !== 0 && end < digest + 72) ++end;
      const text = String.fromCharCode(
        ...this.module.HEAPU8.subarray(digest, end),
      );
      return { status, fingerprint: text.length === 0 ? null : text };
    } finally {
      this.module._free(digest);
      this.module._free(scratch);
    }
  }

  /// The documents presented and recognized so far, in the order they
  /// were presented — what a page prints back so a run says what was
  /// shown to it.
  ///
  /// `{ name, kind }` per document, both in core's own words: the name a
  /// player would call the edition, and what it is a document *for*
  /// (`code wheel`, `journal`) spelled the way a seam's `waits for`
  /// column spells it. The kind is what lets this page say about a
  /// document exactly what the desktop host says (#384), and comparing
  /// it against a row's gate is how either host finds the rows that were
  /// waiting.
  documentsHeld() {
    const count = this.module._af_machine_document_count(this.handle);
    const held = [];
    for (let i = 0; i < count; ++i) {
      held.push({
        name:
          this.#text(
            (out, max) =>
              this.module._af_machine_document_name_at(this.handle, i, out, max),
            256,
          ) ?? '',
        kind:
          this.#text(
            (out, max) =>
              this.module._af_machine_document_kind_at(this.handle, i, out, max),
            64,
          ) ?? '',
      });
    }
    return held;
  }

  /// Whether the code-wheel challenge has been answered on this machine
  /// (#291), and saying so before a run from whatever the page
  /// remembered.
  ///
  /// The seam waits for a person: with it on and this false, the game
  /// asks the question exactly as it always did and the seam only
  /// watches; with it true the challenge is never drawn. Where a page
  /// keeps the answer between visits is #292.
  codeWheelAnswered() {
    return this.module._af_machine_code_wheel_answered(this.handle) !== 0;
  }

  /// Whether the program is reading a line of text right now (#504): true
  /// from the line editor's first instruction until its return, false
  /// outside it, and **null when nothing is watching** — `modern-controls`
  /// off or unavailable, or no program loaded. A page that paints its own
  /// keyboard asks once a frame and puts it up on true; it must not guess
  /// the same thing from the screen.
  textEntry() {
    const answer = this.module._af_machine_text_entry(this.handle);
    if (answer === 1) return true;
    if (answer === 0) return false;
    return null;
  }

  /// Whether the program is holding a line up to be read or fighting
  /// (#695): one of `AF_ATTENTION_*`. The fight is known whatever seams are
  /// on, the line only while `message-pause` is.
  attention() {
    return this.module._af_machine_attention(this.handle);
  }

  /// Where the party is and what is around it (#520, #521, #523), parsed:
  /// on the interior screen `{ screen: 'explore', x, y, facing, around,
  /// view, map, ... }`, on the overland `{ screen: 'travel', x, y, facing,
  /// window, ... }`, in a fight `{ screen: 'combat', turn, waiting,
  /// nearest, aim, combatants, window, ... }`, and **null while nothing
  /// knows** — no program, or a screen no shape covers (a menu, the camp).
  /// `map` is null while the automap is off, because then nothing records
  /// where the party has been; `aim` is absent while `modern-controls` is
  /// off, because then nothing watches the aim bar. `docs/hosts.md` §13
  /// has every field. A read, so a page that never asks pays nothing.
  scene() {
    const needed = this.module._af_machine_scene_json(this.handle, 0, 0);
    const scratch = this.module._malloc(needed + 1);
    if (scratch === 0) {
      throw new Error('out of wasm heap while reading the scene');
    }
    try {
      this.module._af_machine_scene_json(this.handle, scratch, needed + 1);
      // Plain printable ASCII: the core writes nothing else. In chunks,
      // because a whole explored map is past what some engines take in
      // one spread call (`#report`).
      const bytes = this.module.HEAPU8.subarray(scratch, scratch + needed);
      let text = '';
      for (let i = 0; i < bytes.length; i += 4096) {
        text += String.fromCharCode(...bytes.subarray(i, i + 4096));
      }
      return JSON.parse(text);
    } finally {
      this.module._free(scratch);
    }
  }

  setCodeWheelAnswered(answered) {
    return this.module._af_machine_set_code_wheel_answered(
      this.handle,
      answered ? 1 : 0,
    );
  }

  // The store behind it (M6-C1b, #292) — the journal store's four doors,
  // one artifact over, with the same contract and for the same reason: the
  // module holds the store and opens nothing, the page owns the drawer.

  /// Tell this machine what the tab remembers about the copy it is
  /// running, and answer whether it was told anything. Call it once the
  /// program is loaded — there is no fingerprint to look up before that —
  /// and before the first step.
  codeWheelApply() {
    return this.module._af_web_code_wheel_apply(this.handle) !== 0;
  }

  /// The store as its file would be. An empty store serializes to its
  /// header alone, which is a page with nothing to keep.
  codeWheelStoreWrite() {
    return (
      this.#text(
        (out, max) => this.module._af_web_code_wheel_store_write(out, max),
        4096,
      ) ?? ''
    );
  }

  /// A store's own bytes back in, answering a `code_wheel_trouble` — zero
  /// for read. Strict: a drawer holding something that is not this format
  /// is refused whole and left alone, so a page can say so and a player
  /// can be asked the game's question again rather than silently kept out.
  ///
  /// Does **not** raise the changed flag: what came out of the drawer came
  /// from the page, which therefore already holds it.
  codeWheelStoreRead(text) {
    const source = String(text ?? '');
    return this.#withCString(source, (ptr) =>
      this.module._af_web_code_wheel_store_read(ptr, source.length),
    );
  }

  /// Whether somebody answered the challenge in this session, so the page
  /// has something new to put in the drawer. Raised by exactly one thing:
  /// the seam's callout when a person gets the question right.
  codeWheelStoreChanged() {
    return this.module._af_web_code_wheel_store_changed() !== 0;
  }

  /// Say the bytes are somewhere. After the write, never before.
  codeWheelStoreClearChanged() {
    return this.module._af_web_code_wheel_store_clear_changed();
  }

  /// Everything this tab remembers about answered copies, gone. The
  /// drawer is the page's to empty; this is the module's half, so that
  /// "ask me again" does not mean "ask me again after a reload".
  codeWheelStoreClear() {
    return this.module._af_web_code_wheel_store_clear();
  }

  /// Turn a seam on or off by id. `AF_OK` if it took, `AF_INVALID` if
  /// there is no such seam or it is unavailable — `seamList()` says why.
  seamEnable(id) {
    return this.#withCString(id, (ptr) => this.module._af_machine_seam_enable(this.handle, ptr));
  }

  seamDisable(id) {
    return this.#withCString(id, (ptr) => this.module._af_machine_seam_disable(this.handle, ptr));
  }

  // --- Marshalling ------------------------------------------------------

  /// Run one of the "write a NUL-terminated string into my buffer" calls
  /// and bring the characters back, or null when it answered zero. The
  /// strings are ASCII by construction (ids, names, reasons).
  #text(call, capacity) {
    const scratch = this.module._malloc(capacity);
    if (scratch === 0) {
      throw new Error('out of wasm heap while reading a string');
    }
    try {
      const length = call(scratch, capacity);
      if (length === 0) return null;
      const bytes = this.module.HEAPU8.subarray(scratch, scratch + length);
      return String.fromCharCode(...bytes);
    } finally {
      this.module._free(scratch);
    }
  }

  /// Call `use` with `text` in linear memory as a NUL-terminated C
  /// string, and free it afterwards however `use` ends.
  ///
  /// Latin-1 rather than UTF-8, deliberately: what is on the other side
  /// is a DOS short name, whose legal character set is a subset of ASCII
  /// (machine/vfs.h), and a multi-byte encoding of something outside it
  /// would arrive as several bytes core would then reject one at a time.
  /// A character past 0xFF is replaced with one core will refuse, so an
  /// illegal name is refused as an illegal name rather than silently
  /// becoming a different legal one.
  #withCString(text, use) {
    const source = String(text ?? '');
    const scratch = this.module._malloc(source.length + 1);
    if (scratch === 0) {
      throw new Error('out of wasm heap while passing a string');
    }
    try {
      const heap = this.module.HEAPU8;
      for (let i = 0; i < source.length; ++i) {
        const code = source.charCodeAt(i);
        heap[scratch + i] = code < 0x100 ? code : 0x3f; // '?'
      }
      heap[scratch + source.length] = 0;
      return use(scratch);
    } finally {
      this.module._free(scratch);
    }
  }

  /// Run one of the two report calls into a scratch buffer and bring the
  /// characters back as a string. The reports are plain ASCII by
  /// construction (machine/report.h), so byte per character is exact.
  #report(call, capacity) {
    const scratch = this.module._malloc(capacity);
    if (scratch === 0) {
      throw new Error('out of wasm heap while reading a report');
    }
    try {
      const length = call(scratch, capacity);
      const bytes = this.module.HEAPU8.subarray(scratch, scratch + length);
      let out = '';
      // In chunks: `String.fromCharCode(...bytes)` on a full trace report
      // is twenty thousand arguments, which is past what some engines
      // accept in a spread call.
      for (let i = 0; i < bytes.length; i += 4096) {
        out += String.fromCharCode(...bytes.subarray(i, i + 4096));
      }
      return out;
    } finally {
      this.module._free(scratch);
    }
  }
}

// --- Pacing: virtual time against the wall (#157) --------------------------
//
// PLAN.md §4's rule is that host wall time only throttles presentation,
// and the SDL host honours it by running exactly one frame of virtual
// time per iteration and then sleeping whatever wall time is left over
// (hosts/sdl/src/main.cpp's top comment). Its corollary is the important
// half: a host that falls behind simply does not sleep, and never runs
// the machine faster to compensate.
//
// A browser cannot copy that loop, because it does not own the cadence.
// `requestAnimationFrame` fires at the **display's** refresh rate, so the
// dev page's old "one 60 Hz frame of virtual time per callback" ran the
// machine at `refresh / 60` times real time — 4x on a 240 Hz monitor,
// compounding with whatever speed preset was selected, which is #157.
//
// So the arithmetic is turned round. rAF hands the callback a
// `DOMHighResTimeStamp`; the machine is advanced by the virtual time that
// *elapsed real time* implies, and the display's rate decides only how
// finely that advance is chopped up. A hundred callbacks at 240 Hz and
// twenty-five at 60 Hz advance the same virtual time, because they cover
// the same wall time.
//
// Absolute and not a duration, still: the caller keeps `tick` as a point
// on its own schedule and this returns the next point, so the overshoot
// of a slice — a step is indivisible — never accumulates into drift
// (abi.h's note on `af_machine_run_until`).

/// The most virtual time one callback may advance, in seconds, however
/// much wall time went by.
///
/// It has to exist. A backgrounded tab, a breakpoint, a sleeping laptop
/// or a slow first paint hands the next callback an arbitrarily large
/// delta, and running the machine forward by all of it is exactly the
/// burst of emulated instructions the SDL host's loop is written to
/// forbid. It is also what makes a host that *cannot* keep up settle
/// rather than diverge: without a cap, each callback that overran would
/// ask the next one for more virtual time than the last, and the page
/// would freeze for longer and longer.
///
/// A tenth of a second — six 60 Hz frames. Long enough that ordinary
/// jitter is absorbed rather than lost (a dropped frame or two, a GC
/// pause, an rAF throttled to 30 Hz on battery), so virtual time really
/// does track the wall on any display a person is looking at; short
/// enough that anything past it is not jitter but a stall, and a stall is
/// dropped. What is dropped is *not* remembered: virtual time falls
/// behind the wall and stays behind, which is precisely what the desktop
/// host does when it declines to sleep.
export const MAX_CATCH_UP_SECONDS = 0.1;

/// Where to run virtual time to, given where it is and how much wall time
/// has passed since the last callback.
///
/// `since` is the previous callback's `DOMHighResTimeStamp` and `now` is
/// this one's, both in milliseconds; `since` is null on the first
/// callback, which anchors the clock and advances nothing. A delta that
/// is not a positive finite number — a first frame, a clock that went
/// backwards — advances nothing rather than guessing at one.
///
/// `rate` is how many times the wall clock to run at: 1, or what
/// `FastForward` answers while it is going (#695). The clamp is on the
/// virtual time a callback runs, whatever the rate, because that is what a
/// callback spends its own time on: a page that cannot keep the rate runs
/// as fast as it can and owes nothing.
///
/// Answers the next absolute tick, the advance it represents, and whether
/// the clamp was reached, which is a fact about the host worth showing
/// rather than swallowing.
export function pacedAdvance({
  tick,
  since,
  now,
  ticksPerSecond,
  maxCatchUpSeconds = MAX_CATCH_UP_SECONDS,
  rate = 1,
}) {
  const limit =
    Number.isFinite(maxCatchUpSeconds) && maxCatchUpSeconds > 0
      ? maxCatchUpSeconds * ticksPerSecond
      : MAX_CATCH_UP_SECONDS * ticksPerSecond;
  const elapsedMs =
    Number.isFinite(since) && Number.isFinite(now) && now > since ? now - since : 0;
  const wanted = (elapsedMs / 1000) * ticksPerSecond * rate;
  const advance = Math.min(wanted, limit);
  return { tick: tick + advance, advance, clamped: wanted > limit };
}

// --- What day it is, out in the world (#320) ------------------------------
//
// The machine's date is a **seed**, never a callout: a host says "at this
// tick the wall clock read this", and every later INT 21h AH=2Ah/2Ch
// answer is that instant plus the virtual time since
// (`machine/platform.h`). Nothing under `core/` may ask the operating
// system what time it is, and `scripts/check-host-time.sh` holds it to
// that — so a host that never says leaves the clock counting from the
// DOS epoch, and the game is told it is 1 January 1980 plus however long
// it has been switched on.
//
// That is what it was told, on both hosts, until this: the ABI has had
// `af_machine_set_wall_clock()` since M2 and neither host ever called it,
// so every row of the journal's own listing read `01-01 00:04` — not a
// date, but four minutes of uptime (#320).
//
// The conversion is the whole of what can be got wrong here, so it is a
// pure function rather than three lines inside the boot path:
// `tests/smoke.mjs` drives it with a `Date` of its own choosing, which
// nothing about a browser is needed for.

/// The seven fields `Machine.setWallClock()` takes, out of a `Date`.
///
/// **Local fields and not UTC.** The date this is for is the player's own
/// calendar — what a journal row is stamped with and what the game would
/// have read off the PC it is running on — and a page that stamped an
/// evening's play with tomorrow's date because the player is east of
/// Greenwich would be answering a different question.
///
/// Null for an instant the machine would refuse: an invalid `Date`, or a
/// year outside DOS's own 1980-2099 (`wall_clock::min_year`/`max_year`).
/// Refused here rather than at the ABI so that a caller has something to
/// say about it — `af_machine_set_wall_clock()` answers `AF_INVALID` and
/// leaves a machine whose clock is silently the uptime again, which is
/// the exact failure this function exists because of.
export function wallClockFields(when) {
  const at = when instanceof Date ? when : new Date(when);
  const ms = at.getTime();
  if (!Number.isFinite(ms)) return null;
  const year = at.getFullYear();
  if (year < 1980 || year > 2099) return null;
  return {
    year,
    month: at.getMonth() + 1,
    day: at.getDate(),
    hour: at.getHours(),
    minute: at.getMinutes(),
    second: at.getSeconds(),
    // DOS 2Ch reports hundredths in DL, and that field is the difference
    // between a clock that advances and a value pushed once a frame
    // (`machine/platform.h`). A browser has milliseconds; the machine
    // takes hundredths, so this is the one place the extra digit goes.
    centisecond: Math.floor(at.getMilliseconds() / 10),
  };
}

// --- The embedded demo program (M2-H2, #55) -------------------------------
//
// hosts/web/src/demo_program.h is the source of truth for these four
// numbers; they are restated here for the same reason abi.h's status
// codes are restated above — a JS host has no headers to include them
// from. Keep them in step if that file's constants ever move.

const DEMO_PROGRAM_ADDRESS = 0x10000;
const DEMO_PROGRAM_CS = 0x1000;
const DEMO_PROGRAM_IP = 0x0000;
const DEMO_PROGRAM_SS = 0x1000;
const DEMO_PROGRAM_SP = 0xfffe;

/// Place the module's embedded demo program (hosts/web/src/demo_program.cpp)
/// into `machine`'s RAM and point CS:IP/SS:SP at it — the same
/// `af_machine_write_memory()` + `af_machine_set_entry()` pattern
/// abi.h documents as the way a self-written program gets placed until
/// the MZ loader is wired up to this ABI. Both the page (app.mjs) and
/// tests/smoke.mjs call this, so there is exactly one place that knows
/// how the demo program gets into a machine.
///
/// Requires `machine.attachReferenceDevices()` to have already been
/// called: the program uses INT 10h, INT 16h and INT 21h, none of which
/// exist on a bare machine.
export function loadDemoProgram(machine) {
  const module = machine.module;
  const ptr = module._af_web_demo_program_bytes();
  const size = module._af_web_demo_program_size();
  const bytes = module.HEAPU8.slice(ptr, ptr + size);

  const writeStatus = machine.writeMemory(DEMO_PROGRAM_ADDRESS, bytes);
  const entryStatus = machine.setEntry(
    DEMO_PROGRAM_CS,
    DEMO_PROGRAM_IP,
    DEMO_PROGRAM_SS,
    DEMO_PROGRAM_SP,
  );
  return { writeStatus, entryStatus, size };
}

// --- Keyboard: browser code -> XT scancode --------------------------------
//
// keyboard.h's `xt_keyboard::xt_table` is the authority this mirrors: XT
// scan code set 1, make codes 0x01-0x53, the 83-key IBM PC/XT keyboard.
// Keyed by `KeyboardEvent.code` (the physical key, independent of layout
// or modifier state — exactly what a scancode is) rather than `.key`
// (which reports the *character*, and would require guessing the
// scancode back out of it).
//
// The 83-key XT keyboard has exactly one Ctrl key and one Alt key — no
// left/right distinction exists in hardware for them, unlike Shift, which
// genuinely has two. Both browser variants of Ctrl and Alt therefore map
// to the same single scancode; there is nothing else it could mean on
// this machine. The numpad's Enter is folded onto the one Enter the board
// has, for the same reason. Keys the 83-key board never had (F11/F12, a
// right Ctrl/Alt as distinct keys) are simply absent — the same
// "not modelled, not guessed" gap keyboard.h documents.
//
// The arrow, Home/End, Page and Insert/Delete keys are the one thing a
// 101-key board adds that is mapped: the cursor pad, each key its keypad
// twin's code plus 0x20 (keyboard.h's `cursor_pad_of`, #517). A program
// still reads 48h for "up" from either, but Num Lock, which a player
// turns on to type amounts on the keypad, reaches only the keypad, so the
// arrows keep moving while it is on.
export const XT_SCANCODES = Object.freeze({
  Escape: 0x01,
  Digit1: 0x02,
  Digit2: 0x03,
  Digit3: 0x04,
  Digit4: 0x05,
  Digit5: 0x06,
  Digit6: 0x07,
  Digit7: 0x08,
  Digit8: 0x09,
  Digit9: 0x0a,
  Digit0: 0x0b,
  Minus: 0x0c,
  Equal: 0x0d,
  Backspace: 0x0e,
  Tab: 0x0f,
  KeyQ: 0x10,
  KeyW: 0x11,
  KeyE: 0x12,
  KeyR: 0x13,
  KeyT: 0x14,
  KeyY: 0x15,
  KeyU: 0x16,
  KeyI: 0x17,
  KeyO: 0x18,
  KeyP: 0x19,
  BracketLeft: 0x1a,
  BracketRight: 0x1b,
  Enter: 0x1c,
  NumpadEnter: 0x1c,
  ControlLeft: 0x1d,
  ControlRight: 0x1d,
  KeyA: 0x1e,
  KeyS: 0x1f,
  KeyD: 0x20,
  KeyF: 0x21,
  KeyG: 0x22,
  KeyH: 0x23,
  KeyJ: 0x24,
  KeyK: 0x25,
  KeyL: 0x26,
  Semicolon: 0x27,
  Quote: 0x28,
  Backquote: 0x29,
  ShiftLeft: 0x2a,
  Backslash: 0x2b,
  KeyZ: 0x2c,
  KeyX: 0x2d,
  KeyC: 0x2e,
  KeyV: 0x2f,
  KeyB: 0x30,
  KeyN: 0x31,
  KeyM: 0x32,
  Comma: 0x33,
  Period: 0x34,
  Slash: 0x35,
  ShiftRight: 0x36,
  NumpadMultiply: 0x37,
  AltLeft: 0x38,
  AltRight: 0x38,
  Space: 0x39,
  CapsLock: 0x3a,
  F1: 0x3b,
  F2: 0x3c,
  F3: 0x3d,
  F4: 0x3e,
  F5: 0x3f,
  F6: 0x40,
  F7: 0x41,
  F8: 0x42,
  F9: 0x43,
  F10: 0x44,
  NumLock: 0x45,
  ScrollLock: 0x46,
  Numpad7: 0x47,
  Numpad8: 0x48,
  Numpad9: 0x49,
  NumpadSubtract: 0x4a,
  Numpad4: 0x4b,
  Numpad5: 0x4c,
  Numpad6: 0x4d,
  NumpadAdd: 0x4e,
  Numpad1: 0x4f,
  Numpad2: 0x50,
  Numpad3: 0x51,
  Numpad0: 0x52,
  NumpadDecimal: 0x53,

  // The cursor pad, its keypad twin's code plus 0x20 — see the note
  // above.
  Home: 0x67,
  ArrowUp: 0x68,
  PageUp: 0x69,
  ArrowLeft: 0x6b,
  ArrowRight: 0x6d,
  End: 0x6f,
  ArrowDown: 0x70,
  PageDown: 0x71,
  Insert: 0x72,
  Delete: 0x73,
});

/// `KeyboardEvent.code` -> XT scancode, or `undefined` for a key the
/// 83-key board never had (this file's own top comment on `XT_SCANCODES`).
export function scancodeFor(code) {
  return XT_SCANCODES[code];
}

// --- Keyboard: the keys held, for a focus loss to let go of ---------------
//
// hosts/common's `held_keys` (held_keys.h, #313), in JS because a page's
// keys never pass through C++ on the way to the ABI. The page loses the
// keyboard without warning — a tab switch, a click on another window, a
// screenshot hotkey — and the `keyup` for whatever was held then goes to
// whoever has the keyboard next. The machine's BIOS keeps a modifier's
// state in the BDA shift-flag byte and has no other way of learning that
// a finger came off a key, so the bit stays set and every later letter is
// a control code (Ctrl) or is refused by the program (Alt) until the same
// key is tapped again.
//
// The fix is what the hardware would do had the person released the
// keys: post a break code for each, through `machine.postKey()` like any
// other, never the BDA written behind the machine's back. The release
// order is ascending scancode on both hosts — a rule, not a history, so
// two runs that held the same keys let go of them identically.

/// The set of scancodes with a make posted and no break yet.
export class HeldKeys {
  #held = new Set();

  /// Note a key event the page is posting: a `down` marks the scancode
  /// held, an `up` clears it.
  note(scancode, down) {
    if (down) {
      this.#held.add(scancode);
    } else {
      this.#held.delete(scancode);
    }
  }

  /// True while `scancode` has a make posted and no break.
  has(scancode) {
    return this.#held.has(scancode);
  }

  /// How many are held.
  get size() {
    return this.#held.size;
  }

  /// Every held scancode in ascending order, and forget them all: the
  /// page posts a break for each, in this order.
  releaseAll() {
    const codes = [...this.#held].sort((a, b) => a - b);
    this.#held.clear();
    return codes;
  }
}

// --- Fast-forward: a key that runs the game faster, or not (#695) ------
//
// `amberfolio/host/fast_forward.h`'s twin, rule for rule; the desktop
// host's is the one with the argument. Only the pace changes, so a run
// made with it going is the run it would have been. A press starts it and
// the next one stops it; the program never sees the key while the option is
// on; a fight that starts stops it, and a line `message-pause` is holding up
// keeps its time.
//
// Pure, with no module in it, so `tests/smoke.mjs` drives it under node.

/// What the program is doing that a person would want to be there for, as
/// `Machine.attention()` answers it (abi.h's `AF_ATTENTION_*`).
export const AF_ATTENTION_NONE = 0;
export const AF_ATTENTION_MESSAGE = 1;
export const AF_ATTENTION_FIGHT = 2;

/// The key, by `KeyboardEvent.code`: the one above Tab.
export const FAST_FORWARD_KEY = 'Backquote';
/// Times the wall clock. The most is what the clamp above leaves a page at
/// sixty callbacks a second.
export const FAST_FORWARD_MIN = 2;
export const FAST_FORWARD_MAX = 6;
export const FAST_FORWARD_DEFAULT = 4;

export class FastForward {
  #on = false;
  #factor = FAST_FORWARD_DEFAULT;
  #key = null; // whose the key went down as: 'host', 'machine', or nobody's
  #running = false;
  #fresh = false;
  #fighting = false;

  get on() {
    return this.#on;
  }

  set on(value) {
    this.#on = Boolean(value);
    if (!this.#on) this.#running = false;
  }

  get factor() {
    return this.#factor;
  }

  /// A factor outside the bounds is brought to the nearer one.
  set factor(value) {
    this.#factor = Math.min(FAST_FORWARD_MAX, Math.max(FAST_FORWARD_MIN, value));
  }

  /// The key went down, came up, or repeated. True when it is this
  /// option's and the machine is not to have it.
  key(down, repeat = false) {
    if (down && !repeat) {
      this.#key = this.#on ? 'host' : 'machine';
      this.#running = this.#on && !this.#running;
      this.#fresh = this.#running;
      return this.#on;
    }
    const ours = this.#key === null ? this.#on : this.#key === 'host';
    if (!down) this.release();
    return ours;
  }

  /// The page has lost the keyboard, and the break of a key still down with
  /// it. The pace stays as it is.
  release() {
    this.#key = null;
  }

  /// Whether it is going, and so whether `rate()` needs to be told what the
  /// program is doing. Named for the hold it once was: other pages read it.
  get held() {
    return this.#running;
  }

  /// Asked once a callback, before the run: 1 or the factor.
  rate(attention) {
    if (!this.#running) return 1;
    const fighting = attention === AF_ATTENTION_FIGHT;
    if (fighting && !this.#fighting && !this.#fresh) {
      this.#running = false;
      return 1;
    }
    this.#fresh = false;
    this.#fighting = fighting;
    return attention === AF_ATTENTION_MESSAGE ? 1 : this.#factor;
  }
}

/// What a page kept of the two controls, `{ on, factor }`. Fail-closed like
/// every stored choice: anything else is off at the default.
export function storedFastForward(value) {
  const factor = value?.factor;
  return {
    on: value?.on === true,
    factor:
      Number.isInteger(factor) && factor >= FAST_FORWARD_MIN && factor <= FAST_FORWARD_MAX
        ? factor
        : FAST_FORWARD_DEFAULT,
  };
}

// --- The pointer, between a page's events and the machine (#683) -------
//
// `host/pointer_feed.h`'s twin, rule for rule; the desktop host's is the
// one with the argument. A page's events arrive whenever they like and a
// machine runs in slices, and a program reads its mouse by asking — so a
// press and its release posted between the same two runs is a click the
// program never sees. This holds what the page heard and hands over, once
// before each run, what to post:
//
//   * one position, the latest, and only if it moved;
//   * the button edges in the order they happened, except that the
//     release of a press handed over now waits for the next `take()`, and
//     everything behind it waits with it.
//
// Pure, with no module in it, so `tests/smoke.mjs` drives it under node.

/// What a `take()` hands over: `{ button: false, x, y }` for a position,
/// `{ button: true, which, down }` for an edge.
export class PointerFeed {
  #width;
  #height;
  #at = null;
  #posted = null;
  #edges = [];
  #down = [false, false];
  #heard = [false, false];

  /// `width` by `height` is the frame, in pixels: `machine.frameWidth()`
  /// and `machine.frameHeight()`.
  constructor(width, height) {
    this.#width = width;
    this.#height = height;
  }

  /// The pointer is at `x`, `y` of a picture `across` by `down` units in
  /// size, in whatever units the page measures in: CSS pixels of the
  /// canvas's box, usually. Outside the picture is its nearest edge.
  moved(x, y, across, down) {
    this.#at = {
      x: pixelOf(x, across, this.#width),
      y: pixelOf(y, down, this.#height),
    };
  }

  /// The pointer is over this pixel of the machine's frame, for a page
  /// that worked out which it is: `movePointerOver()` below.
  at(x, y) {
    this.#at = { x, y };
  }

  /// A button went down or came up. An edge that changes nothing — a
  /// second `down` with no `up` between — is not one.
  button(which, down) {
    if (which !== AF_MOUSE_LEFT && which !== AF_MOUSE_RIGHT) return;
    if (this.#heard[which] === down) return;
    this.#heard[which] = down;
    this.#edges.push({ which, down });
  }

  /// Both buttons up: what a page says when it loses the pointer.
  releaseAll() {
    this.button(AF_MOUSE_LEFT, false);
    this.button(AF_MOUSE_RIGHT, false);
  }

  /// What to post before the next run, in order.
  take() {
    const out = [];
    const at = this.#at;
    const posted = this.#posted;
    if (at && (!posted || posted.x !== at.x || posted.y !== at.y)) {
      out.push({ button: false, x: at.x, y: at.y });
      this.#posted = { ...at };
    }
    const pressedNow = [false, false];
    let taken = 0;
    for (; taken < this.#edges.length; taken += 1) {
      const { which, down } = this.#edges[taken];
      if (!down && pressedNow[which]) break;
      if (this.#down[which] === down) continue;
      this.#down[which] = down;
      pressedNow[which] = down;
      out.push({ button: true, which, down });
    }
    this.#edges.splice(0, taken);
    return out;
  }
}

/// The pointer is at `x`, `y` of the box a page shows the **picture** in,
/// `across` by `down`. The picture may be wider than the machine's frame,
/// with more in it (#719), so the pixel under the pointer is found in the
/// picture and then asked for in the frame.
export function movePointerOver(machine, feed, x, y, across, down) {
  const at = machine.pictureToFrame(
    pixelOf(x, across, machine.pictureWidth()),
    pixelOf(y, down, machine.pictureHeight()),
  );
  feed.at(at.x, at.y);
}

/// `at` of `extent`, as one of `pixels` pixels.
function pixelOf(at, extent, pixels) {
  if (!(extent > 0) || !(at > 0)) return 0;
  const pixel = Math.floor((at * pixels) / extent);
  return pixel < pixels ? pixel : pixels - 1;
}

/// Post what a feed hands over. Returns how many posts the machine took.
export function postPointerFeed(machine, feed) {
  let posted = 0;
  for (const post of feed.take()) {
    const status = post.button
      ? machine.postMouseButton(post.which, post.down)
      : machine.postPointer(post.x, post.y);
    if (status === AF_OK) posted += 1;
  }
  return posted;
}

// --- The on-screen keyboard, read out of core (#377) ------------------
//
// Machine-less, all of it: a keyboard is not a fact about a loaded
// program — a Y/N prompt is a Y/N prompt — and the page paints one before
// anything is loaded. So these are functions taking the module, not
// methods on `Machine`.
//
// **None of it is obligatory.** `app.mjs`'s keyboard is a reference
// implementation, and a page's whole obligation for input is
// `machine.postKey()` — a scan code and a direction. A page with a
// keyboard of its own design takes `commitScancode()` for the latch rule
// and leaves the tables alone; one that likes the tables takes
// `readScreenKeyboard()` and renders them however it likes; one that
// wants neither posts scan codes and imports none of this.
//
// What a commit produces is scan codes, and the page posts them with
// `machine.postKey()` in the order they arrive. There is **no key
// repeat**: a finger held on a painted key is one keystroke, because
// nothing in the machine repeats a key and a page that invented a repeat
// would be inventing input.

/// Read a NUL-terminated string out of one of the string calls.
function screenKeyboardText(module, call, capacity) {
  const scratch = module._malloc(capacity);
  if (scratch === 0) {
    throw new Error('out of wasm heap while reading a key label');
  }
  try {
    const length = call(scratch, capacity);
    if (length === 0) return '';
    return String.fromCharCode(...module.HEAPU8.subarray(scratch, scratch + length));
  } finally {
    module._free(scratch);
  }
}

/// The whole model, in one object a page can render and then forget the
/// ABI about:
///
///   `[{ name, about, rows, width, focus, keys: [{ label, scancode, row,
///      column, width, latch }] }]`
///
/// plus `unit`, the quarter units in one key width — every `column` and
/// `width` is in those, and every row is one unit tall, so a page picks
/// what a unit is worth in pixels and multiplies.
///
/// Read once and kept: the tables never change under a running page.
export function readScreenKeyboard(module) {
  const layouts = [];
  for (let i = 0; i < module._af_screen_keyboard_layouts(); ++i) {
    const keys = [];
    for (let k = 0; k < module._af_screen_keyboard_keys(i); ++k) {
      keys.push({
        label: screenKeyboardText(
          module,
          (out, max) => module._af_screen_keyboard_key_label(i, k, out, max),
          32,
        ),
        scancode: module._af_screen_keyboard_key_scancode(i, k),
        row: module._af_screen_keyboard_key_row(i, k),
        column: module._af_screen_keyboard_key_column(i, k),
        width: module._af_screen_keyboard_key_width(i, k),
        latch: module._af_screen_keyboard_key_latch(i, k),
      });
    }
    layouts.push({
      name: screenKeyboardText(
        module,
        (out, max) => module._af_screen_keyboard_name(i, out, max),
        64,
      ),
      about: screenKeyboardText(
        module,
        (out, max) => module._af_screen_keyboard_about(i, out, max),
        256,
      ),
      rows: module._af_screen_keyboard_rows(i),
      width: module._af_screen_keyboard_width(i),
      focus: module._af_screen_keyboard_focus(i) >>> 0,
      keys,
    });
  }
  return { unit: module._af_screen_keyboard_unit(), layouts };
}

/// The key covering a point, or `AF_NO_KEY` for a gap — the pointer and
/// finger path. The page divides a pixel by the key size it chose and
/// asks, rather than deciding for itself what "close enough" means.
export function keyAt(module, layout, row, column) {
  return module._af_screen_keyboard_key_at(layout, row, column) >>> 0;
}

/// Where the focus goes when a direction is pushed — the path a d-pad and
/// the arrow keys drive. `AF_NO_KEY` in gives the layout's own start.
export function moveFocus(module, layout, key, where) {
  return module._af_screen_keyboard_move(layout, key, where) >>> 0;
}

/// Unpack the events a commit or a release wrote: each is
/// `(scancode << 1) | down`.
function readEvents(module, scratch, count) {
  const events = [];
  for (let i = 0; i < count; ++i) {
    const packed = module.HEAPU32[(scratch >> 2) + i];
    events.push({ scancode: packed >>> 1, down: (packed & 1) !== 0 });
  }
  return events;
}

/// Which modifier a make code latches (`AF_LATCH_*`), or 0 for a key that
/// taps — the layout-free form, for a page keeping its own list of keys.
export function latchOf(module, scancode) {
  return module._af_screen_keyboard_latch_of(scancode);
}

/// Commit a make code and get back `{ events, latched }`: what to post,
/// in order, and the mask to carry into the next commit. **The contract,
/// with no layout in the call** — a page painting its own keys, in its
/// own shape, gets the rule and the ordering without taking a layout, a
/// legend or a geometry from this file.
///
/// An ordinary key is a tap. A modifier *latches* — committing it puts it
/// down, committing it again lets it go, and committing any ordinary key
/// sends that key and then lets every latched modifier go behind it,
/// because a finger cannot hold Shift and press A. A scan code this
/// machine's keyboard has not got answers no events and the mask
/// unchanged.
export function commitScancode(module, scancode, latched) {
  return withCommitScratch(module, (scratch, after) =>
    module._af_screen_keyboard_commit_scancode(
      scancode,
      latched,
      scratch,
      AF_COMMIT_CAPACITY,
      after,
    ),
  );
}

/// `commitScancode()` for key `key` of `layout` — the convenience for a
/// page rendering one of the layouts, and a lookup in front of it.
export function commitKey(module, layout, key, latched) {
  return withCommitScratch(module, (scratch, after) =>
    module._af_screen_keyboard_commit(
      layout,
      key,
      latched,
      scratch,
      AF_COMMIT_CAPACITY,
      after,
    ),
  );
}

/// The events buffer and the one-word mask both commit calls write into,
/// unpacked into `{ events, latched }`. One helper because the two calls
/// differ only in which key they name.
function withCommitScratch(module, call) {
  const scratch = module._malloc(AF_COMMIT_CAPACITY * 4 + 4);
  if (scratch === 0) {
    throw new Error('out of wasm heap while committing a key');
  }
  const after = scratch + AF_COMMIT_CAPACITY * 4;
  try {
    const count = call(scratch, after);
    return {
      events: readEvents(module, scratch, count),
      latched: module.HEAPU32[after >> 2],
    };
  } finally {
    module._free(scratch);
  }
}

/// Let go of everything the mask says is down, and nothing else — what
/// the page posts when the keyboard is closed or the tab loses focus, so
/// a latched Shift does not outlive the keyboard that latched it.
export function releaseLatched(module, latched) {
  const scratch = module._malloc(AF_COMMIT_CAPACITY * 4);
  if (scratch === 0) {
    throw new Error('out of wasm heap while letting a latch go');
  }
  try {
    const count = module._af_screen_keyboard_release(
      latched,
      scratch,
      AF_COMMIT_CAPACITY,
    );
    return readEvents(module, scratch, count);
  } finally {
    module._free(scratch);
  }
}

// --- The key card (#427) ------------------------------------------------
//
// The game's keys by context, as data: one table in `hosts/common`
// (`amberfolio/host/key_card.h`) that the desktop host paints and this
// page renders, so a change to the card is a change to that table and to
// no shell. Machine-less, like the keyboard's tables above — the card is
// every program's, read before any is loaded — and plain data: a page
// that wants the card reads it once with `readKeyCard()` and renders it
// however it likes.
//
// A row may name a seam. It is shown only while that seam is on, which is
// the page's to decide because it is the page that learns a seam has been
// switched: `visibleKeyCard()` is that rule, the one `key_card_for()` has
// in C++, and `tests/smoke.mjs` checks it over the card the module hands
// out.
//
// A context or a row may name a program (#556), and is then shown only
// while that program is the one loaded: the two games do not have the
// same screens. `keyCardProgram()` turns `Machine.programFingerprint()`
// into the word the card names a program by, and `visibleKeyCard()` takes
// it.

/// The whole card, once:
///
///   `{ legend, programs: [{ word, fingerprint, legend }],
///      contexts: [{ id, title, shell, program,
///                   rows: [{ keys, does, seam, program }] }] }`
///
/// `shell` is `both` for the game's own keys, and `desktop` or `page` for
/// the keys one shell takes for itself. `seam` is empty for a row about
/// the program as it is. `program` is empty for a context or a row true
/// of every program, or one of `programs`' words; `programs` is every
/// program the card knows, the baseline first, each with the SHA-256 of
/// its program image and its note under the card (`keyCardLegend()`).
/// A screen two programs share is a context once for each, so an `id` is
/// unique within one program's card and not across the whole.
export function readKeyCard(module) {
  const needed = module._af_web_key_card_json(0, 0);
  const scratch = module._malloc(needed + 1);
  if (scratch === 0) {
    throw new Error('out of wasm heap while reading the key card');
  }
  try {
    module._af_web_key_card_json(scratch, needed + 1);
    // Plain printable ASCII, which the unit suite holds the table to.
    const text = String.fromCharCode(
      ...module.HEAPU8.subarray(scratch, scratch + needed),
    );
    return JSON.parse(text);
  } finally {
    module._free(scratch);
  }
}

/// The word `card` names the program with this fingerprint by
/// (`Machine.programFingerprint()`), or `''` for no fingerprint and for a
/// program the card does not know.
export function keyCardProgram(card, fingerprint) {
  if (typeof fingerprint !== 'string' || fingerprint === '') return '';
  const wanted = fingerprint.toLowerCase();
  const known = (card.programs ?? []).find((program) => program.fingerprint === wanted);
  return known?.word ?? '';
}

/// The note under the card for one program, a `keyCardProgram()` word:
/// that program's own (`programs[].legend`), or the baseline's top-level
/// `legend` for no word, for a program the card does not know and for a
/// card from a build whose programs carried none.
export function keyCardLegend(card, program = '') {
  const own = (card.programs ?? []).find((known) => known.word === program)?.legend;
  return typeof own === 'string' && own !== '' ? own : card.legend;
}

/// The card as one shell shows it for one program: the contexts for
/// `shell` and for `both`, each with only the rows whose seam
/// `seamIsOn(id)` says is on or that name none, and no context left with
/// nothing to show. The rule `key_card_for()` has in C++.
///
/// `program` is a `keyCardProgram()` word. A context or a row that names
/// a program is kept only for that one; with no word (nothing loaded, or
/// a program the card does not know) the card is the baseline's, the
/// first of `card.programs`.
export function visibleKeyCard(card, shell, seamIsOn, program = '') {
  const running = program || (card.programs?.[0]?.word ?? '');
  const forRunning = (named) => (named ?? '') === '' || named === running;
  const contexts = [];
  for (const context of card.contexts) {
    if (context.shell !== 'both' && context.shell !== shell) continue;
    if (!forRunning(context.program)) continue;
    const rows = context.rows.filter(
      (row) => forRunning(row.program) && (row.seam === '' || seamIsOn(row.seam)),
    );
    if (rows.length !== 0) contexts.push({ ...context, rows });
  }
  return contexts;
}

// --- Console bytes -> text -------------------------------------------------

/// DOS console output is code page 437 bytes, not text (platform.h);
/// transcoding is the host's decision. This one keeps the printable
/// ASCII range as itself and renders anything else — the CP437 graphics
/// range, control codes the demo program never sends — as a visible
/// escape, which is enough for a bare dev page that only ever echoes
/// plain keystrokes back.
export function decodeConsoleBytes(bytes) {
  let out = '';
  for (const byte of bytes) {
    if (byte === 0x0a || byte === 0x0d || (byte >= 0x20 && byte < 0x7f)) {
      out += String.fromCharCode(byte);
    } else {
      out += `\\x${byte.toString(16).padStart(2, '0')}`;
    }
  }
  return out;
}
