// SPDX-License-Identifier: AGPL-3.0-only
//
// Headless check that the wasm module loads and its ABI answers — the
// same thing index.html shows a human, in a form CI can run (issue #3
// wires it into the build matrix). Registered with CTest by
// hosts/web/CMakeLists.txt and run from the build tree, beside the glue
// this imports.
//
//     node smoke.mjs --expect <major.minor.patch>
//
// Usable by hand too: pass no --expect and it just reports what it found;
// the checks that need the source tree are skipped without --sessions and
// --core rather than failing.
//
// Ten checks now (M2-F4 #45, M2-H2 #55, M3-F2 #84, M4-W1 #108, #157,
// M5-E3 #174, M6-C1 #296, M6 #381):
//
//   1. The version the module reports is the version CMake built.
//   2. **Every name in the export list is actually exported.** This is
//      the guard for the ABI's one quiet failure mode: a function added
//      to core/include/amberfolio/abi.h and not added to
//      -sEXPORTED_FUNCTIONS in hosts/web/CMakeLists.txt is simply missing
//      from the module, and nothing in the build says so. The list below
//      is the third reader of that guest list, and the point is that it
//      is a separate one — two lists that must agree, checked.
//   3. The ABI boundary answers correctly in isolation: a bare machine
//      (no reference devices attached) refuses on its own — memory,
//      audio, input, clock and console all cross into wasm, and a
//      filesystem call says there is no filesystem rather than pretending.
//   4. **The actual thing the page runs.** Create a machine, attach the
//      reference device set, load the embedded demo program
//      (hosts/web/src/demo_program.cpp) through host.mjs's own
//      `Machine`/`loadDemoProgram` — the same code hosts/web/page/app.mjs
//      calls — run it, post a key, and assert a framebuffer hash, the
//      console bytes the key echo produced, and that the key was
//      observed. This is the wasm quarter of the M2 exit criterion
//      (PLAN.md §7): the machine runs correctly on this target, not
//      merely that it compiles for it.
//   5. **The VFS path M3-F2 (#84) added**, which is how a player's
//      directory gets into a browser at all: put a self-written program
//      into the machine's filesystem, list it back, fingerprint it, load
//      it *from there*, run it, and read the stop report. That is the
//      whole of what the dev page's picker does, minus the DOM — and the
//      stop report is the thing the desktop host has to agree with at the
//      same step, so a check that it is produced at all belongs in CI
//      even though the comparison itself is a local procedure (#92).
//   6. **The headless web driver** (`tools/drive.mjs`, M4-W1 #108) — the
//      thing a person actually points at their own copy, run here against
//      the repository's own 34-byte disk. It is spawned as a process, not
//      imported and called, because what is being checked is the tool as
//      a person invokes it: the command line, the report lines, the
//      exit code, and the files it writes.
//   7. **The dev page's pacing** (#157), on a clock made of numbers. The
//      page's run loop cannot be run here — there is no rAF and no
//      display — so its one decision, where elapsed wall time says
//      virtual time should be, is a pure function in host.mjs and this
//      drives it. Before #157 the display's refresh rate decided virtual
//      time, and a 240 Hz monitor ran the machine at 4x.
//   8. **The journal's ingestion** (M5-E3, #174), over a document this
//      project generates — because no real edition may ever be in this
//      tree. The module hashes it, finds its edition, follows each
//      entry's offset, inflates the stream and crops the region; this
//      file holds the loop, because a browser's OCR engine is
//      asynchronous and cannot be called from C++. What only this can
//      settle is that the inverted loop works across the ABI — and, since
//      M5-E3f, that the store it produces goes out to a browser's own
//      key-value drawer and comes back with its corrections intact, which
//      is what makes an ingestion a thing a player does once.
//   9. **The host-service list agrees with core's** (#296). host.mjs
//      transcribes `machine::seam_host_service` and had gone short by
//      one, which is check 2's failure mode in the other list: nothing
//      is wrong, the list merely stops early, and the rows past its end
//      are never read. Checked against `seam_host_service_count` and
//      `seam_host_service_name()` in the source tree, which is why
//      --core is a path.
//  10. **What the page keeps between visits** (#381). The database
//      cannot be driven here — node has no `indexedDB` — so the three
//      decisions that matter are plain functions in `page/persist.mjs`
//      and this drives them: which side of the save layer a file is kept
//      on, what a refused write says, and that the synchronous drawer
//      `journal.mjs` is handed stays owed until the database takes it.
//  11. **Where a copy sits and what it opens on** (#624, #625, #626,
//      #629). The page's drop zone, its program select and its two
//      remembered choices cannot be driven here either, so each of
//      their decisions is a function this drives: where a dropped item
//      sits (`picker.mjs`), which directory a recognized copy is laid
//      out under and which program it opens on (`editions.mjs`, over
//      the real table and over files the module itself fingerprints),
//      which speed a stored record names, and what the code wheel's
//      line says with the seam on and off (`host.mjs`).

import { spawnSync } from 'node:child_process';
import {
  copyFileSync,
  mkdirSync,
  mkdtempSync,
  readFileSync,
  rmSync,
  writeFileSync,
} from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

import { EXPECTED_EXPORTS } from './smoke-exports.mjs';
import { checkMouse } from './smoke-mouse.mjs';
import { checkTreatAs } from './smoke-treat-as.mjs';
import {
  loadAmberfolio,
  formatVersion,
  HOST_SERVICES,
  Machine,
  loadDemoProgram,
  decodeConsoleBytes,
  scancodeFor,
  HeldKeys,
  AF_OK,
  AF_INVALID,
  AF_NO_MACHINE,
  AF_NO_FILESYSTEM,
  AF_NO_ROOM,
  describeSkip,
  AF_KEY_DOWN,
  AF_KEY_UP,
  AF_RUN_END_STOPPED,
  AF_SEAM_OFF,
  AF_SEAM_ON,
  AF_SEAM_UNAVAILABLE,
  formatSeamFired,
  AF_UNRECOGNIZED,
  pacedAdvance,
  wallClockFields,
  MAX_CATCH_UP_SECONDS,
  FastForward,
  FAST_FORWARD_DEFAULT,
  FAST_FORWARD_KEY,
  FAST_FORWARD_MAX,
  FAST_FORWARD_MIN,
  storedFastForward,
  AF_ATTENTION_FIGHT,
  AF_ATTENTION_MESSAGE,
  AF_ATTENTION_NONE,
  readScreenKeyboard,
  readKeyCard,
  keyCardProgram,
  keyCardLegend,
  visibleKeyCard,
  commitKey,
  commitScancode,
  latchOf,
  moveFocus,
  keyAt,
  releaseLatched,
  AF_NO_KEY,
  AF_NAV_RIGHT,
  AF_LATCH_LEFT_SHIFT,
  AF_LATCH_CTRL,
  screenTextRows,
  SCREEN_TEXT_CELL_BYTES,
  storedSpeed,
  codeWheelLine,
  SPEED_PRESETS,
} from './host.mjs';
import {
  encodePpm,
  keyNameToScancode,
  parseArgs as parseDriveArgs,
} from './drive.mjs';
import {
  matchEdition,
  placeUnder,
  programChoice,
  readEditions,
  settleInstall,
} from './editions.mjs';
import { readDropped } from './picker.mjs';
import {
  cacheDrawer,
  describeRefusal,
  partitionDisk,
  readBack,
  sized,
  textDrawer,
  STORES,
  TEXT_STORE,
  SEAMS_SETTING,
  SEAM_SETTINGS_SETTING,
} from './persist.mjs';
import {
  applyStoredSeams,
  applyStoredSeamSettings,
  panelLists,
  panelRow,
  panelRows,
  rowsAsLeft,
  seamSettingsToStore,
  seamsToStore,
  settingEntry,
  storedSeamSettings,
  storedSeams,
  PANEL_COLUMNS,
} from './toggle-panel.mjs';
import { describeDocument, seamsWaitingOn, showDocument } from './documents.mjs';
import {
  readSidecarAnswer,
  shouldAskAboutSidecars,
  sidecarQuestion,
  sidecarStatus,
  SIDECARS_ALREADY_ANSWERED,
  SIDECARS_ASK,
  SIDECARS_NOTHING_TO_WRITE_BESIDE,
  SIDECARS_NOWHERE_TO_REMEMBER,
} from './sidecars.mjs';

/// FNV-1a, 32-bit. No third-party dependency (PLAN.md §4's house style,
/// applied to the one leaf test script that runs under plain node rather
/// than a bundler) is worth pulling in to hash 64,000 bytes once per CI
/// run; this is a dozen lines and every implementation of FNV-1a agrees
/// with every other one, which is the property a pinned test hash needs.
/// A self-written MZ executable around `image`: a two-paragraph header,
/// no relocations, so that CS:IP lands on the image's first byte and
/// SS:SP a quarter of a kilobyte above it. Every byte of it is ours
/// (CONTRIBUTING.md) — nothing in this repository ships a program.
function makeMzImage(image) {
  const header = new Uint8Array(32);
  const put16 = (at, value) => {
    header[at] = value & 0xff;
    header[at + 1] = (value >> 8) & 0xff;
  };
  header[0] = 0x4d; // 'M'
  header[1] = 0x5a; // 'Z'
  put16(2, header.length + image.length); // bytes in the last page
  put16(4, 1); // pages
  put16(6, 0); // relocations
  put16(8, 2); // header paragraphs
  put16(10, 0x0010); // MINALLOC
  put16(12, 0xffff); // MAXALLOC
  put16(16, 0x0100); // initial SP
  put16(24, 0x001c); // relocation table offset
  const exe = new Uint8Array(header.length + image.length);
  exe.set(header, 0);
  exe.set(image, header.length);
  return exe;
}

function fnv1a32(bytes) {
  let hash = 0x811c9dc5;
  for (const byte of bytes) {
    hash ^= byte;
    hash = Math.imul(hash, 0x01000193) >>> 0;
  }
  return hash >>> 0;
}

/// The demo program's framebuffer hash after `settleTicks` of virtual
/// time — see demo_program.cpp for exactly what it draws and why the
/// result is deterministic. Captured from a real run of this module and
/// pinned here the same way the M1 conformance suite pins its vectors: a
/// changed hash means the drawn pattern changed, which means either the
/// demo program or something underneath it (the EGA write pipeline, the
/// renderer, int10.h's mode-0Dh table) moved, and either is worth a human
/// looking at rather than the test quietly re-pinning itself.
const EXPECTED_FRAMEBUFFER_HASH = 0x24846c85;

function parseArgs(argv) {
  const sessionsIndex = argv.indexOf('--sessions');
  const sessions = sessionsIndex === -1 ? null : argv[sessionsIndex + 1];
  if (sessionsIndex !== -1 && !sessions) {
    console.error('smoke: --sessions needs a directory argument');
    process.exit(2);
  }

  // The source tree's `core/`, so the host-service check below can read
  // the list it is a transcription of (#296). Optional, like --sessions:
  // run by hand with neither and what is left is still the module.
  const coreIndex = argv.indexOf('--core');
  const core = coreIndex === -1 ? null : argv[coreIndex + 1];
  if (coreIndex !== -1 && !core) {
    console.error('smoke: --core needs a directory argument');
    process.exit(2);
  }

  const expectIndex = argv.indexOf('--expect');
  if (expectIndex === -1) return { expected: null, sessions, core };

  const expected = argv[expectIndex + 1];
  if (!expected) {
    console.error('smoke: --expect needs a version argument');
    process.exit(2);
  }
  return { expected, sessions, core };
}

const { expected, sessions, core } = parseArgs(process.argv.slice(2));

// Keep the module's own stdout/stderr distinguishable from ours: a version
// that matches for the wrong reason is exactly what this is meant to catch.
const { module, version, output } = await loadAmberfolio({
  print: (text) => console.log(`  [module] ${text}`),
  printErr: (text) => console.error(`  [module] ${text}`),
});

const found = formatVersion(version);
console.log(`smoke: af_version() reports ${found}`);

const problems = [];
if (expected && found !== expected) {
  problems.push(`expected af_version() to report ${expected}, got ${found}`);
}
if (output.length === 0) {
  problems.push('the module produced no output, so main() did not run');
}

// --- The export list --------------------------------------------------

const missing = EXPECTED_EXPORTS.filter(
  (name) => typeof module[name] !== 'function',
);
if (missing.length > 0) {
  problems.push(
    `these ABI functions are not exported by the module: ${missing.join(', ')}` +
      ' — add them to -sEXPORTED_FUNCTIONS in hosts/web/CMakeLists.txt',
  );
}
if (
  typeof module.HEAPU8 === 'undefined' ||
  typeof module.HEAPF32 === 'undefined' ||
  typeof module.HEAPU32 === 'undefined'
) {
  problems.push(
    'HEAPU8/HEAPF32/HEAPU32 are not all on the module; a host cannot read the' +
      ' framebuffer, fill an audio buffer or unpack a committed key',
  );
}
console.log(`smoke: ${EXPECTED_EXPORTS.length - missing.length}/${EXPECTED_EXPORTS.length} ABI exports present`);

// --- The host-service list, against core's own (#296) -----------------
//
// `HOST_SERVICES` in host.mjs is a transcription of
// `machine::seam_host_service`, and a transcription drifts silently: at
// v0.4.0 it listed three names where core had four, so
// `Machine.seamHostServices()` answered three rows, the dev page
// reported nothing about `code-wheel-answered`, and
// `_af_machine_seam_host_calls(handle, 3)` was never read. Nothing said
// so, because a list that is short is not a list that is wrong — it is
// one that stops early.
//
// So this is the export list's guard applied to the other pair of lists
// that has to agree. Both halves are checked, because the two ways to
// drift are different failures: the **count** against
// `seam_host_service_count`, which is the number the ABI bounds `which`
// against, and the **names** against `seam_host_service_name()`, which
// is what both hosts print and which a reader comparing a browser run
// with a desktop one is comparing.
//
// Read out of the source rather than asked of the module: the ABI has no
// door onto either, and a door cut only so a test could look through it
// would be a surface built on spec (host.mjs says the same about
// `save_state_changed`).
if (core !== null) {
  const header = readFileSync(
    join(core, 'include', 'amberfolio', 'machine', 'seam.h'), 'utf8');
  const body = readFileSync(
    join(core, 'src', 'machine', 'seam.cpp'), 'utf8');

  const countMatch = /seam_host_service_count\s*=\s*(\d+)\s*;/.exec(header);
  const nameFunction =
    /seam_host_service_name\(seam_host_service which\) noexcept \{([\s\S]*?)\n\}/
      .exec(body);
  if (countMatch === null || nameFunction === null) {
    problems.push(
      'core/include/amberfolio/machine/seam.h or core/src/machine/seam.cpp no' +
        ' longer reads the way this check parses it; the host-service list is' +
        ' unguarded until that is fixed',
    );
  } else {
    const count = Number(countMatch[1]);
    // The switch's own arms, in the order they are written, which is the
    // order the enumeration numbers them in. `unknown` is the function's
    // fall-through and names no service.
    const names = [...nameFunction[1].matchAll(/return "([^"]+)";/g)]
      .map((match) => match[1])
      .filter((name) => name !== 'unknown');
    if (HOST_SERVICES.length !== count) {
      problems.push(
        `host.mjs's HOST_SERVICES has ${HOST_SERVICES.length} name(s) and core's` +
          ` seam_host_service_count is ${count} — add the missing name(s) to` +
          ' hosts/web/page/host.mjs, in the order the ABI numbers them',
      );
    }
    if (names.join(',') !== HOST_SERVICES.join(',')) {
      problems.push(
        `host.mjs's HOST_SERVICES is ${JSON.stringify(HOST_SERVICES)} where` +
          ` seam_host_service_name() says ${JSON.stringify(names)}`,
      );
    }
    console.log(
      `smoke: ${HOST_SERVICES.length} host service(s), named as core names them`,
    );
  }
}

// --- The edition table beside the module (#207) -----------------------
//
// `editions.json` is the requirement table both hosts read: a page
// fetches it while the module is still downloading, and `hosts/common`
// compiles its C++ arrays out of the same file. Two things can go wrong
// here that nothing else would catch — the file is not placed beside the
// module, so a served page 404s the checklist it asks for; and it is
// placed but says something `editions.mjs` cannot read.
//
// The matching itself is the C++'s twin and is checked the same way
// (hosts/common/tests/edition_facts_test.cpp): a whole copy of each row,
// with a POOL.CFG of the player's own, matches that row complete, and a
// set that belongs to nothing names no edition rather than guessing one.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };
  const table = JSON.parse(
    readFileSync(fileURLToPath(new URL('./editions.json', import.meta.url)), 'utf8'),
  );
  const editions = readEditions(table);
  console.log(`smoke: ${editions.length} edition(s) beside the module`);

  for (const edition of editions) {
    const boot = edition.artifacts.find(
      (artifact) => artifact.kind === 'file' && artifact.name === edition.boot,
    );
    check(
      boot !== undefined && boot.sha256 === edition.fingerprint,
      `${edition.id}: the boot file ${edition.boot} is not an artifact carrying` +
        " the edition's own fingerprint",
    );

    // Every file it ships, and a configuration file of the player's own:
    // POOL.CFG is required by name, whatever the launcher wrote into it.
    const whole = edition.artifacts
      .filter((artifact) => artifact.kind === 'file' || artifact.kind === 'configuration')
      .map((artifact) => ({
        name: artifact.name,
        sha256: artifact.sha256 ?? 'e'.repeat(64),
      }));
    const complete = matchEdition(editions, whole);
    check(
      complete.edition === edition && complete.unclaimed.length === 0,
      `${edition.id}: a whole copy of it did not match it`,
    );
    check(complete.complete, `${edition.id}: a whole copy of it is not complete`);
  }

  const foreign = matchEdition(editions, [
    { name: 'README.TXT', sha256: 'c'.repeat(64) },
  ]);
  check(
    foreign.edition === null && foreign.unclaimed.length === 1,
    'a file belonging to no edition named one anyway',
  );
  const config = matchEdition(editions, [{ name: 'POOL.CFG', sha256: 'e'.repeat(64) }]);
  check(config.edition === null, 'a lone configuration file named an edition');
}

// --- The on-screen keyboard's model (#377) ----------------------------
//
// The model itself is core's, and core's own tests pin it. What is
// checked here is the crossing: the page's reader gets three layouts with
// keys on them, the hit test and the focus move answer indices, and a
// commit's packed events come back out of HEAPU32 the right way round —
// the one place a wrong shift or a wrong heap view would leave the page
// posting nonsense at the machine and nothing saying so.

if (missing.length === 0) {
  const keyboard = readScreenKeyboard(module);
  const named = Object.fromEntries(
    keyboard.layouts.map((layout, index) => [layout.name, index]),
  );
  if (keyboard.unit !== 4) {
    problems.push(`the keyboard's unit is ${keyboard.unit}, not 4 quarter units`);
  }
  if (!('prompt' in named) || !('name' in named) || !('full' in named)) {
    problems.push(
      `the keyboard's layouts are ${JSON.stringify(Object.keys(named))}, not` +
        ' prompt/name/full',
    );
  } else {
    const full = keyboard.layouts[named.full];
    if (full.keys.length !== 83) {
      problems.push(
        `the full layout has ${full.keys.length} keys, not the machine's 83`,
      );
    }
    if (full.keys.some((one) => one.label === '' || one.scancode === 0)) {
      problems.push('a key came across with no legend or no scan code');
    }

    // The hit test finds the key the model says is at that point, and a
    // point past the last row is a gap.
    const first = full.keys[0];
    if (keyAt(module, named.full, first.row, first.column) !== 0) {
      problems.push("the hit test did not find the layout's first key under it");
    }
    if (keyAt(module, named.full, full.rows, 0) !== AF_NO_KEY) {
      problems.push('the hit test found a key on a row that is not there');
    }
    if (moveFocus(module, named.full, AF_NO_KEY, AF_NAV_RIGHT) !== full.focus) {
      problems.push('moving from no focus at all did not start where the layout says');
    }

    // A shift latches and comes up behind the next key — the contract the
    // page's own posting loop depends on.
    const shift = full.keys.findIndex((one) => one.latch === AF_LATCH_LEFT_SHIFT);
    const letter = full.keys.findIndex((one) => one.scancode === 0x1e);
    const down = commitKey(module, named.full, shift, 0);
    const typed = commitKey(module, named.full, letter, down.latched);
    const packed = [
      down.events.length === 1 && down.events[0].down,
      down.latched === AF_LATCH_LEFT_SHIFT,
      typed.events.length === 3,
      typed.events[2].scancode === full.keys[shift].scancode,
      typed.events[2].down === false,
      typed.latched === 0,
    ];
    if (packed.some((ok) => !ok)) {
      problems.push(
        `a latched shift did not come back the way it went in: ${JSON.stringify({ down, typed })}`,
      );
    }
    if (releaseLatched(module, AF_LATCH_LEFT_SHIFT).length !== 1) {
      problems.push('letting a latch go did not produce its break');
    }

    // The same contract with no layout in the call — the layer a page
    // that paints its own keys takes, and the claim that the keyboards
    // this repository ships are a reference implementation rather than
    // the interface.
    if (latchOf(module, 0x2a) !== AF_LATCH_LEFT_SHIFT || latchOf(module, 0x1e) !== 0) {
      problems.push('latchOf() does not answer for a bare scan code');
    }
    const bare = commitScancode(module, 0x2a, 0);
    const bareTyped = commitScancode(module, 0x1e, bare.latched);
    const bareOk = [
      bare.events.length === 1 && bare.latched === AF_LATCH_LEFT_SHIFT,
      bareTyped.events.length === 3,
      bareTyped.events[2].scancode === 0x2a && bareTyped.events[2].down === false,
      bareTyped.latched === 0,
      // And a code this machine's keyboard has not got is refused.
      commitScancode(module, 0xe0, AF_LATCH_CTRL).events.length === 0,
    ];
    if (bareOk.some((ok) => !ok)) {
      problems.push(
        `the layout-free commit does not match the contract: ${JSON.stringify({ bare, bareTyped })}`,
      );
    }
    console.log(
      `smoke: ${keyboard.layouts.length} keyboard layout(s), ${full.keys.length}` +
        ' keys on the full one',
    );
  }
}

// --- The key card (#427) ----------------------------------------------
//
// The table is `hosts/common`'s and `key_card_test.cpp` holds its shape.
// What is checked here is the crossing and the page's half: the JSON comes
// out of linear memory whole, every row says something, every seam a row
// names is a seam this module carries, and the rule that shows a seam's
// rows only while the seam is on does so — which is the rule the desktop
// host applies in C++ to the same table.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };
  const card = readKeyCard(module);
  check(card.contexts.length > 0, 'the key card came across with no contexts');
  check(typeof card.legend === 'string' && card.legend !== '', 'the key card has no legend');
  const seen = new Set();
  let rows = 0;
  for (const context of card.contexts) {
    // A screen two programs share is a context once for each: an id is
    // unique within one program's card.
    const named = `${context.id}/${context.program ?? ''}`;
    check(!seen.has(named), `the key card names ${named} twice`);
    seen.add(named);
    check(
      ['both', 'desktop', 'page'].includes(context.shell),
      `${context.id} is for the shell ${JSON.stringify(context.shell)}`,
    );
    check(context.title !== '' && context.rows.length > 0, `${context.id} has no title or no rows`);
    for (const row of context.rows) {
      rows += 1;
      check(
        row.keys !== '' && row.does !== '' && typeof row.seam === 'string',
        `a row of ${context.id} is missing a word: ${JSON.stringify(row)}`,
      );
    }
  }

  // The seams a row names are ones this module carries.
  const machine = new Machine(module);
  check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
  machine.reset();
  const carried = new Set(machine.seamList().map((seam) => seam.id));
  machine.destroy();
  for (const context of card.contexts) {
    for (const row of context.rows) {
      check(
        row.seam === '' || carried.has(row.seam),
        `the key card names the seam ${row.seam}, which this module does not carry`,
      );
    }
  }

  // With nothing on, the card is the program as it is: no seam's row and
  // no context made of nothing else, and none of the desktop's own.
  const none = visibleKeyCard(card, 'page', () => false);
  check(
    none.every((context) => context.rows.every((row) => row.seam === '')),
    'a seam row was shown with every seam off',
  );
  check(!none.some((context) => context.id === 'journal'), 'the journal context showed with the seam off');
  check(!none.some((context) => context.shell === 'desktop'), "the desktop's keys were shown to the page");
  check(none.some((context) => context.shell === 'page'), "the page's own key was not shown to the page");
  // Turn one on and its rows and only its rows arrive.
  const journal = visibleKeyCard(card, 'page', (id) => id === 'journal');
  check(journal.some((context) => context.id === 'journal'), 'the journal context did not show with the seam on');
  check(
    journal.every((context) => context.rows.every((row) => row.seam === '' || row.seam === 'journal')),
    "another seam's row was shown with only the journal on",
  );
  check(
    visibleKeyCard(card, 'desktop', () => true).some((context) => context.id === 'desktop'),
    "the desktop's own keys were not shown to the desktop",
  );

  // A program's rows follow the program (#556): the card names the
  // programs it knows, the baseline first, and a context or a row that
  // names one is shown for that one only.
  const programs = card.programs ?? [];
  check(
    programs.length === 8 &&
      programs[0].word === 'pool' &&
      programs[1].word === 'curse' &&
      programs[2].word === 'blades' &&
      programs[3].word === 'pools' &&
      programs.slice(4).map((program) => program.word).join() === 'champions,knights,queen,tithe',
    `the key card's programs are ${JSON.stringify(programs)}`,
  );
  check(
    programs.every((program) => /^[0-9a-f]{64}$/.test(program.fingerprint)),
    'a program on the key card has no fingerprint',
  );
  const words = new Set(programs.map((program) => program.word));
  for (const context of card.contexts) {
    check(
      context.program === '' || words.has(context.program),
      `${context.id} is for the program ${JSON.stringify(context.program)}`,
    );
    for (const row of context.rows) {
      check(
        row.program === '' || words.has(row.program),
        `a row of ${context.id} is for the program ${JSON.stringify(row.program)}`,
      );
    }
  }
  check(
    keyCardProgram(card, programs[1]?.fingerprint) === 'curse' &&
      keyCardProgram(card, programs[1]?.fingerprint.toUpperCase()) === 'curse',
    "a program's fingerprint did not name its word",
  );
  check(
    keyCardProgram(card, null) === '' && keyCardProgram(card, '0'.repeat(64)) === '',
    'a program the card does not know was given a word',
  );
  const everything = () => true;
  const has = (contexts, id) => contexts.some((context) => context.id === id);
  const shownFor = (word) => visibleKeyCard(card, 'page', everything, word);
  const pool = shownFor('pool');
  const curse = shownFor('curse');
  const blades = shownFor('blades');
  const pools = shownFor('pools');
  check(has(pool, 'wilderness') && !has(pool, 'journey'), "the baseline's card is not its own");
  check(
    has(curse, 'journey') && !has(curse, 'wilderness'),
    "Curse's card shows a wilderness it does not have, or no journey",
  );
  // Secret of the Silver Blades: its own screens, Notes among them, and with
  // every seam on only the message pause's rows, the automap's, the
  // journal's and modern-controls' three, the party menu's letters, the
  // number row at its picker and the selection's block on the bars' card.
  check(
    has(blades, 'explore') && has(blades, 'combat') && !has(blades, 'wilderness') &&
      !has(blades, 'journey') && has(blades, 'journal'),
    "Secret of the Silver Blades' card is not its own",
  );
  check(
    blades.every((context) =>
      context.rows.every(
        (row) =>
          row.seam === '' ||
          row.seam === 'message-pause' ||
          row.seam === 'automap' ||
          row.seam === 'journal' ||
          (row.seam === 'modern-controls' &&
            (context.id === 'menu' || context.id === 'bars')),
      ),
    ),
    "Secret of the Silver Blades' card shows a seam's key it does not take",
  );
  // Pools of Darkness: its own screens, the overland it walks among them,
  // and modern-controls' keys everywhere but there and in a fight.
  check(
    has(pools, 'explore') && has(pools, 'overland') && has(pools, 'fields') &&
      has(pools, 'journal') && !has(pools, 'wilderness') && !has(pools, 'journey'),
    "Pools of Darkness' card is not its own",
  );
  check(
    pools.every((context) =>
      context.rows.every(
        (row) =>
          row.seam === '' ||
          row.seam === 'message-pause' ||
          row.seam === 'automap' ||
          row.seam === 'journal' ||
          (row.seam === 'modern-controls' &&
            context.id !== 'overland' && context.id !== 'combat'),
      ),
    ),
    "Pools of Darkness' card shows a seam's key it does not take",
  );
  // Each program's note under the card: the baseline's for the first two
  // and for an unknown program, its own for the other two.
  check(
    keyCardLegend(card, 'pool') === card.legend &&
      keyCardLegend(card, 'curse') === card.legend &&
      keyCardLegend(card, '') === card.legend &&
      keyCardLegend(card, 'another') === card.legend &&
      typeof programs[2]?.legend === 'string' &&
      keyCardLegend(card, 'blades') === programs[2].legend &&
      keyCardLegend(card, 'blades') !== card.legend &&
      typeof programs[3]?.legend === 'string' &&
      keyCardLegend(card, 'pools') === programs[3].legend &&
      keyCardLegend(card, 'pools') !== card.legend &&
      keyCardLegend(card, 'pools') !== keyCardLegend(card, 'blades'),
    "a program's note under the key card is not its own",
  );
  for (const [word, shown] of [
    ['pool', pool],
    ['curse', curse],
    ['blades', blades],
    ['pools', pools],
    ...['champions', 'knights', 'queen'].map((word) => [word, shownFor(word)]),
  ]) {
    // One context of an id for a program: the page keys its DOM on it.
    const ids = shown.map((context) => context.id);
    check(new Set(ids).size === ids.length, `the card for ${word} shows one id twice`);
    check(
      shown.every(
        (context) =>
          (context.program === '' || context.program === word) &&
          context.rows.every((row) => row.program === '' || row.program === word),
      ),
      `the card for ${word} shows another program's row`,
    );
    // One key, one row: where the two programs differ on a key each has
    // a row for it, and a player is shown one.
    for (const context of shown) {
      const keys = context.rows.map((row) => row.keys);
      check(
        new Set(keys).size === keys.length,
        `the card for ${word} lists a key twice in ${context.id}`,
      );
    }
    // A screen both programs have says something for each.
    for (const context of card.contexts) {
      if (context.program === '' && context.shell !== 'desktop') {
        check(has(shown, context.id), `the card for ${word} has nothing in ${context.id}`);
      }
    }
  }
  // No program, and one the card does not know: the baseline's card.
  const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
  check(same(visibleKeyCard(card, 'page', everything), pool), 'with no program the card is not the baseline\'s');
  check(same(visibleKeyCard(card, 'page', everything, ''), pool), "an unknown program's card is not the baseline's");
  // And a card from a build that named no program is shown whole, as it
  // always was.
  const older = {
    legend: card.legend,
    contexts: card.contexts.map((context) => ({
      id: context.id,
      title: context.title,
      shell: context.shell,
      rows: context.rows.map((row) => ({ keys: row.keys, does: row.does, seam: row.seam })),
    })),
  };
  check(
    visibleKeyCard(older, 'page', everything).length ===
      card.contexts.filter((context) => context.shell !== 'desktop').length,
    'a card that names no program lost a context',
  );
  console.log(
    `smoke: key card of ${card.contexts.length} contexts and ${rows} rows, ` +
      `${pool.length} shown for ${programs[0]?.word}, ${curse.length} for ${programs[1]?.word}, ` +
      `${blades.length} for ${programs[2]?.word} and ${pools.length} for ${programs[3]?.word}`,
  );
}

// --- The machine ------------------------------------------------------
//
// Everything past here needs the exports, so it is skipped if any are
// missing rather than adding a second failure that says the same thing.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const box = module._af_machine_create();
  check(box !== 0, 'af_machine_create() answered null');

  if (box !== 0) {
    check(
      module._af_machine_create() === 0,
      'a second af_machine_create() answered a handle; there is one machine',
    );

    check(module._af_frame_width() === 320, 'frame width is not 320');
    check(module._af_frame_height() === 200, 'frame height is not 200');
    check(module._af_palette_entries() === 256, 'palette is not 256 entries');
    check(
      module._af_ticks_per_second() === 1193182,
      'the tick rate is not the PIT input clock',
    );

    // A self-written program: JMP to itself, two bytes, at 1000:0000. It
    // is here to consume virtual time and prove the entry point works,
    // and it is ours — nothing in this repository ever carries bytes from
    // anywhere else (CONTRIBUTING.md).
    const program = new Uint8Array([0xeb, 0xfe]);
    const scratch = module._malloc(program.length);
    module.HEAPU8.set(program, scratch);
    check(
      module._af_machine_write_memory(box, 0x10000, scratch, program.length) ===
        AF_OK,
      'af_machine_write_memory() refused the program',
    );

    // And read it back, which is the check that the two halves agree
    // about where "physical address" is.
    module.HEAPU8.fill(0, scratch, scratch + program.length);
    check(
      module._af_machine_read_memory(box, 0x10000, scratch, program.length) ===
        AF_OK,
      'af_machine_read_memory() refused',
    );
    check(
      module.HEAPU8[scratch] === 0xeb && module.HEAPU8[scratch + 1] === 0xfe,
      'memory did not read back what was written',
    );
    module._free(scratch);

    // A machine exists; a filesystem does not, because the reference
    // device set was never attached. AF_NO_MACHINE would be a lie about
    // the first, which is why AF_NO_FILESYSTEM has its own number.
    check(
      module._af_machine_load_from_vfs(box, 0, 0) === AF_NO_FILESYSTEM,
      'a bare machine should say it has no filesystem, not that it has no machine',
    );
    check(
      module._af_machine_vfs_count(box) === 0,
      'a bare machine listed files it does not have',
    );

    check(
      module._af_machine_set_entry(box, 0x1000, 0, 0x1000, 0xfffe) === AF_OK,
      'af_machine_set_entry() refused',
    );

    // The clock, seeded rather than read from the OS — core never asks
    // the host what time it is (PLAN.md §4).
    check(
      module._af_machine_set_wall_clock(box, 1986, 6, 17, 12, 30, 0, 0) ===
        AF_OK,
      'af_machine_set_wall_clock() refused a real date',
    );
    check(
      module._af_machine_set_wall_clock(box, 1986, 2, 30, 0, 0, 0, 0) !== AF_OK,
      'af_machine_set_wall_clock() accepted 30 February',
    );

    // One frame of virtual time.
    const frame = module._af_ticks_per_second() / 60;
    check(
      module._af_machine_run_until(box, frame) === AF_OK,
      'the machine stopped during the first frame',
    );
    check(
      module._af_machine_time(box) >= frame,
      'the virtual clock did not reach the frame boundary',
    );
    check(module._af_machine_stopped(box) === 0, 'the machine is stopped');

    // Frame out: a pointer into linear memory, and a generation counter.
    const pixels = module._af_machine_framebuffer(box);
    const palette = module._af_machine_palette(box);
    check(pixels !== 0 && palette !== 0, 'the framebuffer pointers are null');

    // Audio pull, into a buffer this side owns and frees.
    const frames = 64;
    const samples = module._malloc(frames * 4);
    const filled = module._af_machine_render_audio(box, samples, frames, 44100);
    check(
      filled === frames,
      `expected ${frames} settled audio frames, got ${filled}`,
    );
    const heard = module.HEAPF32.subarray(samples >> 2, (samples >> 2) + frames);
    check(
      heard.every((sample) => sample === 0),
      'a bare machine (no reference devices attached) produced sound',
    );
    module._free(samples);

    check(
      module._af_machine_post_key(box, 0x1e, 1) === AF_OK,
      'af_machine_post_key() refused a make code',
    );
    check(
      module._af_machine_post_key(box, 0x9e, 1) !== AF_OK,
      'af_machine_post_key() accepted a code with the release bit set',
    );

    // Console: this machine is bare (no reference devices, no DOS layer
    // attached — af_machine_attach_reference_devices() was never
    // called), so there is nothing to drain. The section below attaches
    // the reference set on a machine of its own and checks the console
    // again, once the demo program has actually written to it.
    check(
      module._af_machine_console_pending(box) === 0,
      'something wrote to the console on a machine with no DOS layer attached',
    );

    module._af_machine_destroy(box);
    const again = module._af_machine_create();
    check(again !== 0, 'the machine could not be created again after destroy');
    module._af_machine_destroy(again);
  }

  console.log('smoke: the machine ran a frame and every interface answered');
}

// --- Screen text (machine/screen_text.h) --------------------------------
//
// The matcher is the core's, and tests/core holds it down. What is here is
// the page's half: that a machine with nothing to read says why, and that
// the cells become the rows and runs a reader is handed.
if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  const none = machine.screenText();
  check(
    none.rows === null && none.reason === 'no_program',
    `screenText() on a machine with no program answered ${JSON.stringify(none)}`,
  );
  machine.destroy();

  // One row of forty cells: a white shortcut letter, the rest of its word
  // in green, one blank, a second word, two blanks, a third word, then a
  // cell that is not text and one whose bitmap is two characters'.
  const columns = 40;
  const cells = new Uint8Array(columns * 2 * SCREEN_TEXT_CELL_BYTES);
  const put = (x, y, code, fg, bg) => {
    const at = (y * columns + x) * SCREEN_TEXT_CELL_BYTES;
    cells.set([code, fg, bg], at);
  };
  for (let x = 0; x < columns; x += 1) {
    put(x, 0, 0x20, 0, 0);
    put(x, 1, 0x20, 0, 0);
  }
  // A blank is ink on ink, as the core reports it: one colour, no glyph.
  [...'CREATE NEW'].forEach((ch, i) => {
    if (ch !== ' ') put(1 + i, 1, ch.charCodeAt(0), i === 0 ? 15 : 10, 0);
  });
  [...'BOB'].forEach((ch, i) => put(13 + i, 1, ch.charCodeAt(0), 10, 0));
  put(17, 1, 0x00, 0, 0);
  put(18, 1, 0x01, 10, 0);
  const rows = screenTextRows(cells, columns, 2);
  const want = [
    {
      y: 1,
      runs: [
        { x: 1, text: 'C', fg: 15, bg: 0 },
        { x: 2, text: 'REATE NEW', fg: 10, bg: 0 },
        { x: 13, text: 'BOB', fg: 10, bg: 0 },
        { x: 18, text: '�', fg: 10, bg: 0 },
      ],
    },
  ];
  check(
    JSON.stringify(rows) === JSON.stringify(want),
    `screenTextRows() answered ${JSON.stringify(rows)}`,
  );

  console.log('smoke: screen text says why there is none, and groups runs');
}

// --- The M2-H2 demo program ---------------------------------------------
//
// Everything above is a boundary check on a bare machine. This is the
// thing hosts/web/page/app.mjs actually runs: a machine with the
// reference device set attached, running the embedded demo program
// (hosts/web/src/demo_program.cpp) through host.mjs's own
// `Machine`/`loadDemoProgram` — not a second, parallel re-implementation
// of what app.mjs does, the same code path. This is the wasm quarter of
// the M2 exit criterion (PLAN.md §7): "self-written real-mode test
// programs run correctly on all targets," demonstrated here on wasm the
// same way tests/programs demonstrates it on every native target.
if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(machine.handle !== 0, 'Machine construction answered a null handle');

  const attachStatus = machine.attachReferenceDevices();
  check(
    attachStatus === AF_OK,
    `af_machine_attach_reference_devices() answered ${attachStatus}`,
  );
  // Idempotent, per abi.h — a second call must not disturb anything.
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices a second time did not answer AF_OK',
  );

  const { writeStatus, entryStatus, size } = loadDemoProgram(machine);
  check(
    writeStatus === AF_OK,
    `loading the demo program failed to write its bytes (status ${writeStatus})`,
  );
  check(
    entryStatus === AF_OK,
    `loading the demo program failed to set its entry point (status ${entryStatus})`,
  );
  check(size > 0, 'the embedded demo program is empty');

  // Enough virtual time for the mode-set, the 8000-byte draw loop and the
  // tone setup to finish and the CPU to reach the echo loop's blocking
  // key read, which halts (keyboard.h's "AH=00h on an empty buffer").
  // The draw loop alone is ~40,000 instructions at 4 ticks/step (the
  // default PC/XT speed, clock.h) — about 160,000 ticks — so this is a
  // generous multiple of that, and comfortably more than one 60 Hz frame
  // period (~19,886 ticks) so the renderer has composed at least once.
  const settleTicks = 400_000;

  // The edge log on before the run, so the tone below can be checked as
  // the machine *published* it and not only as the filter rendered it
  // (#148). Off by default, and asserted so: a browser that paid for
  // this on every run would be paying for a facility almost no run uses
  // (platform.h).
  check(
    !machine.loggingEdges(),
    'the edge log was on before anybody asked for it',
  );
  machine.logEdges(true);
  check(machine.loggingEdges(), 'the edge log would not switch on');

  const settleStatus = machine.runUntil(settleTicks);
  check(
    settleStatus === AF_OK,
    `the machine stopped while drawing (status ${settleStatus}, reason ` +
      `${machine.stopReason()})`,
  );
  check(
    machine.time() >= settleTicks,
    'virtual time did not reach the settle point',
  );

  // --- Video: a hash of the drawn pattern ---------------------------------

  // The renderer is scheduled, not attached (renderer.h), and composes
  // on its own 60 Hz virtual-time deadline — this is the check that it
  // actually fired at least once, so the framebuffer hash below is a
  // hash of the drawn picture and not of an all-zero frame nothing ever
  // composed into.
  check(
    machine.frameGeneration() > 0,
    'the renderer never composed a frame - frameGeneration() is still 0',
  );

  const pixels = machine.framebufferView();
  check(
    pixels.length === machine.frameWidth() * machine.frameHeight(),
    'the framebuffer is not width*height bytes',
  );
  const framebufferHash = fnv1a32(pixels);
  check(
    framebufferHash === EXPECTED_FRAMEBUFFER_HASH,
    `framebuffer hash is 0x${framebufferHash.toString(16)}, expected ` +
      `0x${EXPECTED_FRAMEBUFFER_HASH.toString(16)} - the drawn pattern changed`,
  );

  // --- Sound: the tone should have left non-silent, settled samples ------

  const toneCheck = machine.renderAudio(64, 44100);
  check(
    toneCheck.settled === 64,
    `expected 64 settled audio frames once the tone is programmed, got ${toneCheck.settled}`,
  );
  check(
    Array.from(toneCheck.samples).some((sample) => sample !== 0),
    'the tone PIT channel 2 was programmed for produced no sound',
  );

  // --- And the same tone as the machine published it (#148) --------------
  //
  // The other half of #106's question, which a browser could not ask at
  // all before this door existed: not "does it sound like something" but
  // "did the machine put the right edges at the right ticks". The list
  // is what the SDL host's `--dump PREFIX.edges` writes and what
  // `tools/drive.mjs --dump` now writes here, so the two hosts can be
  // compared as machines rather than as renderings.
  const edges = machine.readEdges(1024);
  check(edges.length > 4, `the edge log holds ${edges.length} edges, expected a tone`);
  check(
    machine.audioEdgesDropped() === 0,
    `the edge log dropped ${machine.audioEdgesDropped()} edges - the list has a hole`,
  );
  for (let i = 1; i < edges.length; i += 1) {
    check(
      edges[i].at > edges[i - 1].at,
      `edge ${i} is at tick ${edges[i].at}, not after ${edges[i - 1].at}`,
    );
    check(
      edges[i].level !== edges[i - 1].level,
      `edge ${i} repeats the level of the one before it`,
    );
  }
  // Drained means gone: what makes a host's file the whole run rather
  // than its last thousand edges.
  check(
    machine.audioEdgesPending() === 0,
    'the edge log still holds edges after a full drain',
  );
  check(machine.readEdges(16).length === 0, 'a drained edge log gave more edges');
  machine.logEdges(false);

  // --- Keyboard: post a key, and prove the machine observed it -----------

  const beforeEcho = machine.time();
  check(
    machine.postKey(0x1e, AF_KEY_DOWN) === AF_OK,
    "posting the 'a' key's make code failed",
  );
  check(
    machine.postKey(0x1e, AF_KEY_UP) === AF_OK,
    "posting the 'a' key's break code failed",
  );

  const echoStatus = machine.runUntil(beforeEcho + 50_000);
  check(
    echoStatus === AF_OK,
    `the machine stopped while echoing the key (status ${echoStatus}, reason ` +
      `${machine.stopReason()})`,
  );

  // --- Console: the DOS AH=02h write the key echo produced ---------------

  const consoleBytes = machine.readConsole();
  check(
    consoleBytes.length === 1 && consoleBytes[0] === 0x61,
    `console output was ${JSON.stringify(Array.from(consoleBytes))}, ` +
      "expected a single 0x61 ('a') - the key event was not observed",
  );
  console.log(
    `smoke: the demo program echoed ${JSON.stringify(decodeConsoleBytes(new Uint8Array([0x61])))} after a posted key`,
  );

  // --- The account: the same lines the desktop host prints (#108) --------
  //
  // The high-volume channels are off until asked for, exactly as the SDL
  // host's `--trace` asks for them, so the check is in two halves: quiet
  // by default, and then the program's own service calls once tracing is
  // on. What is asserted is the *shape core renders*, because that shape
  // is the whole claim - a browser run and a desktop run of one program
  // have to produce the same characters, not merely the same events.
  machine.clearLog();
  check(
    machine.logPending() === 0,
    'the log still had characters pending after clearLog()',
  );

  const quiet = machine.time();
  machine.runUntil(quiet + 50_000);
  check(
    machine.readLog() === '',
    'service calls reached the log with tracing off',
  );

  machine.setTrace(true);
  check(
    machine.postKey(0x1e, AF_KEY_DOWN) === AF_OK,
    "posting the 'a' key's make code a second time failed",
  );
  check(machine.postKey(0x1e, AF_KEY_UP) === AF_OK, 'posting a break code failed');
  machine.runUntil(machine.time() + 50_000);

  const logged = machine.readLog();
  check(
    /^amberfolio: call INT[0-9A-F]{2} ax=[0-9A-F]{4} from=[0-9A-F]{4}:[0-9A-F]{4} (handled|unimplemented)$/m.test(
      logged,
    ),
    `the log carried no service-call line in core's format; got ${JSON.stringify(logged.slice(0, 200))}`,
  );
  check(
    logged.endsWith('\n'),
    'the log did not end on a line break - a line was cut in half',
  );
  // The demo program polls INT 16h in a tight loop, so a traced slice of
  // it produces thousands of call lines - far more than a bounded ring
  // can hold between two drains, and diagnostics.h says as much about
  // this channel. What is asserted is therefore not that nothing was
  // dropped: it is that overflow is *reported* rather than silent, and
  // that every line that did arrive is whole. A traced browser run is a
  // sample plus a count, and the count is what makes it honest.
  const dropped = machine.logDropped();
  check(
    dropped > 0,
    'the tight INT 16h poll did not overflow the log ring - either the ' +
      'ring grew or the trace channel stopped reporting',
  );
  check(
    machine.logDropped() === dropped,
    'the drop count moved across a drain - it is a property of the run',
  );
  console.log(
    `smoke: the diagnostics account crossed the ABI ` +
      `(${logged.split('\n').length - 1} lines, ${dropped} dropped and counted)`,
  );

  machine.destroy();

  console.log(
    'smoke: the demo program drew a frame, played a tone, and echoed a key',
  );
}

// --- The filesystem, and a program loaded off it (M3-F2, #84) -----------
//
// The dev page's picker reads a player's files in the browser and puts
// them in the machine one at a time; everything after that — the names,
// the listing order, the fingerprint, the load — is core's. This drives
// exactly that path with a program of our own, so the ABI surface a
// browser depends on is asserted here rather than only in a browser
// nobody can run in CI.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices failed',
  );
  // The RESET line, as app.mjs pulls it and as the SDL host's own wiring
  // does: it is part of powering the machine on, and skipping it leaves
  // the frame generation one behind a desktop run of the same program
  // (see app.mjs for the whole argument).
  machine.reset();

  // A self-written MZ program: a two-paragraph header, no relocations,
  // and an image that writes 'H' to the console through INT 21h AH=02h
  // and exits with code 11. Every byte is ours (CONTRIBUTING.md); the
  // listing beside it is what makes that checkable by eye.
  const image = new Uint8Array([
    0xb2, 0x48, // MOV DL, 'H'
    0xb4, 0x02, // MOV AH, 02h    ; console output
    0xcd, 0x21, // INT 21h
    0xb8, 0x0b, 0x4c, // MOV AX, 4C0Bh  ; exit, code 11
    0xcd, 0x21, // INT 21h
  ]);
  const exe = makeMzImage(image);

  check(machine.vfsPut('HELLO.EXE', exe) === AF_OK, 'putting HELLO.EXE failed');

  // Lower case in, upper case out: the page does no name logic and core
  // canonicalizes (abi.h). And a name no DOS short name can equal is
  // refused rather than mangled, which is how a page gets its "skipped"
  // list for the files a boxed copy carries.
  check(machine.vfsPut('notes.txt', new Uint8Array([1])) === AF_OK,
        'putting a lower-case name failed');
  check(
    machine.vfsPut('code wheel.pdf', new Uint8Array([1])) === AF_INVALID,
    'a name with a space in it was accepted as a DOS short name',
  );

  const listing = machine.vfsList();
  check(listing.length === 2, `expected 2 files, got ${listing.length}`);
  // Pinned name order (machine/vfs.h), so a listing is the same on every
  // host and in every run.
  check(
    listing[0]?.name === 'HELLO.EXE' && listing[1]?.name === 'NOTES.TXT',
    `listing is ${JSON.stringify(listing.map((e) => e.name))}, expected ` +
      "['HELLO.EXE', 'NOTES.TXT'] in pinned name order",
  );
  // The leaf and the whole path are different answers, and since #170
  // both are given. At the root they differ only by the separator; a
  // directory down they do not (below).
  check(
    listing[0]?.path === '\\HELLO.EXE' && listing[1]?.path === '\\NOTES.TXT',
    `paths are ${JSON.stringify(listing.map((e) => e.path))}`,
  );
  check(
    listing[0]?.size === exe.length,
    `HELLO.EXE is ${listing[0]?.size} bytes, expected ${exe.length}`,
  );
  check(
    machine.vfsBytesUsed() === exe.length + 1,
    `the filesystem holds ${machine.vfsBytesUsed()} bytes, expected ${exe.length + 1}`,
  );

  // The identity of the file — a fact about it, and the same digest the
  // desktop host prints at load.
  const digest = machine.vfsFingerprint('HELLO.EXE');
  check(
    typeof digest === 'string' && /^[0-9a-f]{64}$/.test(digest),
    `the fingerprint of HELLO.EXE is ${JSON.stringify(digest)}`,
  );
  check(
    machine.vfsFingerprint('GONE.DAT') === null,
    'a file that is not there was fingerprinted anyway',
  );

  const loadStatus = machine.loadFromVfs('HELLO.EXE', ' ARG');
  check(
    loadStatus === AF_OK,
    `loading HELLO.EXE off the filesystem answered ${loadStatus} ` +
      `(loader error ${machine.loadError()})`,
  );

  // Run it to its own exit, and read what it said.
  let text = '';
  for (let frame = 0; frame < 60 && !machine.stopped(); ++frame) {
    machine.runUntil(machine.ticksPerSecond() * ((frame + 1) / 60));
    const bytes = machine.readConsole();
    if (bytes.length > 0) text += decodeConsoleBytes(bytes);
  }
  check(text === 'H', `the program printed ${JSON.stringify(text)}, expected "H"`);
  check(machine.stopped(), 'the program never exited');
  check(machine.steps() > 0, 'the machine took no steps');

  // And the report: the same fixed lines the desktop host prints,
  // formatted in core so the two cannot drift (machine/report.h).
  const report = machine.stopReport(AF_RUN_END_STOPPED);
  check(
    report.includes('amberfolio: stop reason=program_exited '),
    `the stop report does not say the program exited:\n${report}`,
  );
  check(
    report.includes('amberfolio: stop exit=11'),
    `the stop report does not carry the exit code the program chose:\n${report}`,
  );
  check(
    !report.includes('next='),
    `a program that exited was given a worklist line:\n${report}`,
  );

  console.log(
    `smoke: a program loaded off the filesystem printed "H", exited 11, and ` +
      'reported its stop',
  );

  machine.destroy();
}

// --- A file below the root, opened by the program (M4, #146) -------------
//
// Until #146 the ABI's door reached the root and no further, so a host
// handing over a real installation dropped every subdirectory — and
// `\SAVE\` is where a shipped save slot lives, which is why a browser
// could start a game and never resume one (docs/playable.md).
//
// This is the widened door, end to end and on the machine a browser runs:
// a page hands over `SAVE/SAVE1.DAT` in the browser's own spelling, core
// makes `\SAVE` and puts the file in it, and a program of our own opens
// `\SAVE\SAVE1.DAT` in DOS's spelling and prints the byte it read. That
// the two spellings are one file is the part core decides and neither
// host may (abi.h); that the byte comes back is the part the whole issue
// was about.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices failed',
  );
  machine.reset();

  // The path the *program* asks DOS for. The page hands the same file
  // over as `SAVE/SAVE1.DAT` below.
  const dosPath = '\\SAVE\\SAVE1.DAT';

  // And the path the program *writes*, which is the other half of the
  // round trip M5-D2 (#170) needed: a page could put a file in, and
  // until that door there was no way to read one back out — so nothing
  // a browser ran could be checked by what it left on the disk.
  const dosOutPath = '\\SAVE\\ECHO.DAT';

  // Laid out by hand, because the image carries its own data: the code
  // first, then the two ASCIZ paths, then a one-byte buffer. DS is set
  // from CS so that all of them are addressed at their offset in the
  // image, which is where the loader puts CS:0000.
  const codeLength = 76;
  const pathAt = codeLength;
  const outPathAt = pathAt + dosPath.length + 1;
  const bufferAt = outPathAt + dosOutPath.length + 1;
  // `refused:` is the last two instructions; each JC reaches it from the
  // instruction after itself, which is why the displacements are written
  // as arithmetic rather than as two numbers to keep in step by hand.
  const refusedAt = 71;
  const code = [
    0x8c, 0xc8, //             MOV AX, CS
    0x8e, 0xd8, //             MOV DS, AX
    0xba, pathAt, 0x00, //     MOV DX, path
    0xb8, 0x00, 0x3d, //       MOV AX, 3D00h   ; open, read-only
    0xcd, 0x21, //             INT 21h
    0x72, refusedAt - 14, //   JC  refused
    0x89, 0xc3, //             MOV BX, AX      ; the handle DOS gave us
    0xba, bufferAt, 0x00, //   MOV DX, buffer
    0xb9, 0x01, 0x00, //       MOV CX, 1
    0xb4, 0x3f, //             MOV AH, 3Fh     ; read
    0xcd, 0x21, //             INT 21h
    0xb4, 0x3e, //             MOV AH, 3Eh     ; close
    0xcd, 0x21, //             INT 21h
    0x8a, 0x16, bufferAt, 0x00, // MOV DL, [buffer]
    0xb4, 0x02, //             MOV AH, 02h     ; console output
    0xcd, 0x21, //             INT 21h
    0xba, outPathAt, 0x00, //  MOV DX, outPath
    0xb9, 0x00, 0x00, //       MOV CX, 0       ; no attributes
    0xb4, 0x3c, //             MOV AH, 3Ch     ; create
    0xcd, 0x21, //             INT 21h
    0x72, refusedAt - 50, //   JC  refused
    0x89, 0xc3, //             MOV BX, AX
    0xba, bufferAt, 0x00, //   MOV DX, buffer
    0xb9, 0x01, 0x00, //       MOV CX, 1
    0xb4, 0x40, //             MOV AH, 40h     ; write
    0xcd, 0x21, //             INT 21h
    0xb4, 0x3e, //             MOV AH, 3Eh     ; close
    0xcd, 0x21, //             INT 21h
    0xb8, 0x00, 0x4c, //       MOV AX, 4C00h   ; exit 0
    0xcd, 0x21, //             INT 21h
    // refused:
    0xb8, 0x01, 0x4c, //       MOV AX, 4C01h   ; exit 1
    0xcd, 0x21, //             INT 21h
  ];
  check(
    code.length === codeLength,
    `the reader program is ${code.length} bytes, not the ${codeLength} its ` +
      'own offsets were computed from',
  );

  const image = new Uint8Array(bufferAt + 1);
  image.set(code, 0);
  for (let i = 0; i < dosPath.length; ++i) image[pathAt + i] = dosPath.charCodeAt(i);
  for (let i = 0; i < dosOutPath.length; ++i) {
    image[outPathAt + i] = dosOutPath.charCodeAt(i);
  }
  const exe = makeMzImage(image);

  // --- The generation counter (M5-C1, #228) ----------------------------
  //
  // The one number a page's write-back loop asks per frame instead of
  // walking the disk. Read here before anything is put, so that every
  // claim below is about a difference and never about the value.
  const genFresh = machine.vfsGeneration();

  check(machine.vfsPut('READSAVE.EXE', exe) === AF_OK, 'putting READSAVE.EXE failed');
  check(
    machine.vfsGeneration() > genFresh,
    'putting a file did not move the generation counter',
  );

  // The put a browser makes: the browser's separator, the player's own
  // capitalization, and a directory nothing has made yet.
  const slot = new Uint8Array([0x53]); // 'S'
  check(
    machine.vfsPut('save/Save1.Dat', slot) === AF_OK,
    'putting a file into a subdirectory was refused',
  );
  // A component no DOS short name can equal is still the useful refusal,
  // anywhere in the path rather than only at its end.
  check(
    machine.vfsPut('SAVE/code wheel.pdf', slot) === AF_INVALID,
    'a path with a space in a component was accepted',
  );

  const genPut = machine.vfsGeneration();

  // The listing walks the whole tree since #170: the program at the
  // root, and the save one directory down at its own path — where
  // before there was one row saying `SAVE` and no way to see what was
  // behind it. Depth-first in pinned name order, so `READSAVE.EXE`
  // comes first and the walk descends into `SAVE` after it.
  const listing = machine.vfsList();
  const wantedPaths = ['\\READSAVE.EXE', '\\SAVE\\SAVE1.DAT'];
  check(
    JSON.stringify(listing.map((e) => e.path)) === JSON.stringify(wantedPaths),
    `the tree holds ${JSON.stringify(listing.map((e) => e.path))}, expected ` +
      JSON.stringify(wantedPaths),
  );
  check(
    listing[1]?.name === 'SAVE1.DAT',
    `the leaf of the saved file is ${JSON.stringify(listing[1]?.name)}`,
  );

  // --- Reading it back, and taking it away (M5-D2, #170) ---------------
  //
  // The round trip this door exists for: a page put a file below the
  // root, the machine can be asked what is there, and now the page can
  // read the bytes back and remove them. Until #170 the second half of
  // that sentence did not exist — a browser could hand an installation
  // over one file at a time and never get one byte back.
  check(
    machine.vfsSize('save/Save1.Dat') === 1,
    `the saved file measures ${machine.vfsSize('save/Save1.Dat')} bytes, expected 1`,
  );
  const readBack = machine.vfsGet('\\SAVE\\SAVE1.DAT');
  check(
    readBack !== null && readBack.length === 1 && readBack[0] === 0x53,
    `reading the saved file back gave ${JSON.stringify(readBack && Array.from(readBack))}, expected [83]`,
  );
  check(
    machine.vfsGet('SAVE/GONE.DAT') === null,
    'a file that is not there was read back all the same',
  );
  check(
    machine.vfsSize('SAVE/GONE.DAT') === 0,
    'a file that is not there has a size',
  );

  // One file, either spelling — the identity of a player's file is taken
  // in core and does not depend on how a host spelled the way to it.
  const digest = machine.vfsFingerprint('save/Save1.Dat');
  check(
    typeof digest === 'string' && /^[0-9a-f]{64}$/.test(digest),
    `the fingerprint of the saved file is ${JSON.stringify(digest)}`,
  );
  check(
    machine.vfsFingerprint(dosPath) === digest,
    "the browser's spelling and DOS's spelling fingerprint differently",
  );

  // Everything since the put has been a listing, a size, a read and two
  // fingerprints — the traffic the game's own load menu makes — and none
  // of it changed the disk. A counter that moved for any of it is a
  // counter a write-back loop would walk the disk for on every frame a
  // player spent in a menu.
  check(
    machine.vfsGeneration() === genPut,
    'listing and reading the filesystem moved the generation counter',
  );

  const loadStatus = machine.loadFromVfs('READSAVE.EXE', '');
  check(
    loadStatus === AF_OK,
    `loading READSAVE.EXE answered ${loadStatus} (loader error ${machine.loadError()})`,
  );

  let text = '';
  for (let frame = 0; frame < 60 && !machine.stopped(); ++frame) {
    machine.runUntil(machine.ticksPerSecond() * ((frame + 1) / 60));
    const bytes = machine.readConsole();
    if (bytes.length > 0) text += decodeConsoleBytes(bytes);
  }
  // 'S' is the byte the page put in the file. Anything else — including
  // nothing — means DOS did not open the file the page wrote, which is
  // the failure #146 was filed about.
  check(
    text === 'S',
    `the program printed ${JSON.stringify(text)}, expected "S" — the byte ` +
      'the page put in the file below the root',
  );
  check(machine.stopped(), 'the reader program never exited');
  check(
    machine.stopReport(AF_RUN_END_STOPPED).includes('amberfolio: stop exit=0'),
    'the reader program did not exit 0, so it could not open the file',
  );

  // --- What the *program* left behind (M5-D2, #170) ---------------------
  //
  // The round trip the door exists for, and the half that could not be
  // asked before it: the page put a file in, the program read it and
  // wrote a second one of its own below the root, and now the page reads
  // that one back and takes it away. Every step of that is a browser
  // asking the machine what happened rather than being told.
  const afterRun = machine.vfsList();
  check(
    afterRun.some((entry) => entry.path === '\\SAVE\\ECHO.DAT'),
    `the program's own file is not in the tree: ${JSON.stringify(afterRun.map((e) => e.path))}`,
  );
  // The half a host cannot get any other way cheaply: the *program*
  // wrote a file, and the counter moved for it exactly as it moved for
  // the page's own put.
  check(
    machine.vfsGeneration() > genPut,
    "the program's own write did not move the generation counter",
  );
  const genWrote = machine.vfsGeneration();

  const echoed = machine.vfsGet('save/echo.dat');
  check(
    echoed !== null && echoed.length === 1 && echoed[0] === 0x53,
    `the program wrote ${JSON.stringify(echoed && Array.from(echoed))}, expected [83] — the byte it read`,
  );

  // And away again. A file, and only a file: `\\SAVE` stays, which the
  // listing cannot show because a listing is files (abi.h) — what shows
  // it is that the file that is still in there is still readable.
  check(machine.vfsRemove('\\SAVE\\ECHO.DAT') === AF_OK, 'removing the file the program wrote was refused');
  check(machine.vfsGet('\\SAVE\\ECHO.DAT') === null, 'the removed file could still be read');
  check(machine.vfsRemove('\\SAVE\\ECHO.DAT') === AF_INVALID, 'removing it twice answered as though it had done something');
  check(machine.vfsRemove('SAVE') === AF_INVALID, 'a directory was removed by a call that does not remove directories');
  check(
    machine.vfsGet('\\SAVE\\SAVE1.DAT') !== null,
    'the file beside it went too',
  );
  check(
    machine.vfsGeneration() > genWrote,
    'removing a file did not move the generation counter',
  );

  console.log(
    'smoke: a file put below the root was opened by the program at its own ' +
      'DOS path, and the file the program wrote was listed, read back and ' +
      'removed',
  );

  machine.destroy();
}

// --- A reset closes what the program had open (#514) --------------------
//
// A player rerolling by resetting and loading again: every reset used to
// leave the program's open files open on the filesystem, which has
// sixteen slots, and after fifteen of them nothing could be read off the
// disk — not by the game, not by the page. A program of our own opens a
// file and spins; it is reset and loaded again three times as often as
// there are slots, and the disk must still load, hash and read.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices failed',
  );
  machine.reset();

  // DS=CS; open `A.DAT` read-only; spin, holding it open.
  const name = 'A.DAT';
  const nameAt = 12;
  const code = [
    0x0e, //                   PUSH CS
    0x1f, //                   POP  DS
    0xb8, 0x00, 0x3d, //       MOV  AX, 3D00h  ; open, read-only
    0xba, nameAt, 0x00, //     MOV  DX, name
    0xcd, 0x21, //             INT  21h
    0xeb, 0xfe, //             JMP  $
  ];
  check(
    code.length === nameAt,
    `the holding program is ${code.length} bytes, not the ${nameAt} its name was placed after`,
  );
  const image = new Uint8Array(nameAt + name.length + 1);
  image.set(code, 0);
  for (let i = 0; i < name.length; ++i) image[nameAt + i] = name.charCodeAt(i);

  check(machine.vfsPut('HOLDOPEN.EXE', makeMzImage(image)) === AF_OK, 'putting HOLDOPEN.EXE failed');
  check(machine.vfsPut(name, new Uint8Array([1, 2, 3])) === AF_OK, `putting ${name} failed`);
  check(
    machine.vfsPut('SAVE/SAVGAMA.DAT', new Uint8Array([9, 9, 9])) === AF_OK,
    'putting SAVE/SAVGAMA.DAT failed',
  );

  const tenth = Math.floor(machine.ticksPerSecond() / 10);
  const runs = 48;
  const before = problems.length;
  for (let run = 0; run < runs; ++run) {
    if (run > 0) machine.reset();
    const loaded = machine.loadFromVfs('HOLDOPEN.EXE');
    if (loaded !== AF_OK) {
      problems.push(`reset ${run}: the program would not load (error ${machine.loadError()})`);
      break;
    }
    machine.runUntil(machine.time() + tenth);
    if (machine.vfsFingerprint('SAVE/SAVGAMA.DAT') === null) {
      problems.push(`reset ${run}: a file on the disk could no longer be hashed`);
      break;
    }
    if (machine.vfsGet('SAVE/SAVGAMA.DAT')?.length !== 3) {
      problems.push(`reset ${run}: a file on the disk could no longer be read`);
      break;
    }
  }

  if (problems.length === before) {
    console.log(
      `smoke: a program holding a file open was reset ${runs} times and the ` +
        'disk still loaded, hashed and read',
    );
  }

  machine.destroy();
}

// --- A disk of the real shape, and the two ways one is refused (#158) ----
//
// A shipped installation is a flat root of about a hundred and twenty
// files with a `SAVE\` under it already holding the slot files an archive
// release ships — 195 entries before a player has saved anything. The
// backend held 192, so the table filled part-way through the disk: seven
// of the game's own data files were refused, the game booted and ran
// without them, and the symptom loud enough to notice was that no save
// could be written at all.
//
// Two things are checked here, and the second is the one that survives
// the next disk. First, that shape goes in whole and a save can still be
// made after it. Second, when a filesystem *is* full, the refusal says
// so — `AF_NO_ROOM`, distinct from the `AF_INVALID` that a path DOS
// could never have named gets. Both were `AF_INVALID` before, and a
// skipped list of eight things read as eight of the same thing.
//
// No game content is here (CONTRIBUTING.md): the entry counts are the
// fact, and every name below is this file's own.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices failed',
  );
  machine.reset();

  const byte = new Uint8Array([0x2a]);
  const rootFiles = 122;
  const shippedSlots = 72;

  let refused = 0;
  for (let i = 0; i < rootFiles; ++i) {
    if (machine.vfsPut(`DATA${i}.DAT`, byte) !== AF_OK) refused += 1;
  }
  for (let i = 0; i < shippedSlots; ++i) {
    if (machine.vfsPut(`SAVE/SLOT${i}.DAT`, byte) !== AF_OK) refused += 1;
  }
  check(
    refused === 0,
    `${refused} of a ${rootFiles + shippedSlots}-file installation were ` +
      'refused; the disk the browser boots would have holes in it',
  );
  // Every file, wherever it lives — 190 of 195 taken was the bug. Since
  // #170 the listing walks the tree, so the shipped slots are *in* this
  // number rather than standing behind one row saying `SAVE`.
  const treeListing = machine.vfsList();
  check(
    treeListing.length === rootFiles + shippedSlots,
    `the tree holds ${treeListing.length} files, expected ${rootFiles + shippedSlots}`,
  );
  check(
    treeListing.some((entry) => entry.path.startsWith('\\SAVE\\')),
    'nothing under the SAVE directory core made on the way is in the listing',
  );

  // What the bug's symptom was: a save still has somewhere to go, and it
  // is seven files — the slot, and a character file for each of a party
  // of six.
  let saved = 0;
  if (machine.vfsPut('SAVE/SAVGAMA.DAT', byte) === AF_OK) saved += 1;
  for (let i = 0; i < 6; ++i) {
    if (machine.vfsPut(`SAVE/CHAR${i}.CHA`, byte) === AF_OK) saved += 1;
  }
  check(saved === 7, `only ${saved} of a 7-file save could be written`);

  // Now fill it the rest of the way and read the refusal. The bound is
  // core's and this side does not restate it — it puts files until one
  // does not fit, which is exactly what a page does.
  let held = 0;
  let full = AF_OK;
  for (let i = 0; i < 4096; ++i) {
    const status = machine.vfsPut(`FILL${i}.DAT`, byte);
    if (status !== AF_OK) {
      full = status;
      break;
    }
    held += 1;
  }
  check(
    full === AF_NO_ROOM,
    `a full filesystem answered ${full}, expected AF_NO_ROOM (${AF_NO_ROOM})`,
  );
  check(
    describeSkip(full) === 'no room left on the disk',
    `a full filesystem is described as ${JSON.stringify(describeSkip(full))}`,
  );
  check(
    held > 0,
    'the filesystem was already full before this test put anything in it',
  );

  // And the other refusal, from that same full filesystem. These two
  // being one status is what made a browser report seven missing game
  // data files in the same sentence as a PDF it was right to ignore.
  const unnameable = machine.vfsPut('code wheel.pdf', byte);
  check(
    unnameable === AF_INVALID,
    `a name no DOS short name can equal answered ${unnameable}`,
  );
  check(
    describeSkip(unnameable) === 'not a DOS-nameable path',
    `an unnameable path is described as ${JSON.stringify(describeSkip(unnameable))}`,
  );
  check(
    describeSkip(full) !== describeSkip(unnameable),
    'a full disk and an illegal name are still reported the same way',
  );

  // The move abi.h tells a host that ran out of room to make.
  check(machine.vfsClear() === AF_OK, 'clearing a full filesystem failed');
  check(
    machine.vfsPut('WALLDEF3.DAX', byte) === AF_OK,
    'a cleared filesystem still had no room',
  );

  console.log(
    'smoke: a 195-entry installation went in whole, a save was written ' +
      'after it, and a full disk says so rather than saying "bad name"',
  );

  machine.destroy();
}

// --- A seam, toggled through the ABI (M4-F4, #98) -------------------------
//
// The probe program tests/programs runs with its seam on and off, staged
// here through the web host's own export and loaded off the filesystem
// like a player's program. What this asserts is the toggle surface a page
// sits on: the program is identified as it loads (unrecognized edition,
// which is the honest answer for a test program), the seam is listed as
// off and available, the code-wheel seam is listed as unavailable with
// its reason, and turning the probe on changes the result block in
// exactly the way the native suite asserts it does.
//
// And, since #147, what the seams *did*. Two seams are registered, not
// one: `probe`, whose points the program runs through, and
// `probe-unreached`, armed on an instruction past the exit that the
// program never executes. Both are keyed to the same file, so both are
// available and both arm - `af_machine_seam_armed` cannot tell them
// apart. `af_machine_seam_fired` can, and the assertion that
// `probe-unreached` finishes a whole run at zero is the one this issue
// was filed for: "armed and fired nothing" is the failure that reads
// exactly like success, and a browser had no way to say it.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const runProbe = (seamOn) => {
    const machine = new Machine(module);
    check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
    machine.reset();
    check(
      module._af_web_probe_seam_register(machine.handle) === AF_OK,
      'the probe seams could not be registered',
    );

    const ptr = module._af_web_probe_program_bytes();
    const size = module._af_web_probe_program_size();
    const exe = module.HEAPU8.slice(ptr, ptr + size);
    check(size > 0, 'the probe program is empty');
    check(machine.vfsPut('PROBE.EXE', exe) === AF_OK, 'putting PROBE.EXE failed');

    // Before the load: no program is known, so every seam is unavailable
    // for want of one.
    check(machine.edition() === null, 'an edition was reported before anything loaded');
    check(
      machine.seamList().every((s) => s.state === AF_SEAM_UNAVAILABLE && s.reason === 'no_program'),
      'seams were available before a program was loaded',
    );

    // A sentence longer than the page's buffer reads as nothing (#680).
    const mute = machine.seamList().find((s) => s.about === '');
    check(!mute, `no about for seam ${mute?.id}`);

    const loadStatus = machine.loadFromVfs('PROBE.EXE', '');
    check(loadStatus === AF_OK, `loading PROBE.EXE answered ${loadStatus}`);

    // The load identified the program: its fingerprint is known, it is no
    // edition this build recognizes, and the listing says which seams
    // apply to it.
    const fingerprint = machine.programFingerprint();
    check(
      typeof fingerprint === 'string' && /^[0-9a-f]{64}$/.test(fingerprint),
      `the program's fingerprint is ${JSON.stringify(fingerprint)}`,
    );
    check(fingerprint === machine.vfsFingerprint('PROBE.EXE'), 'the machine and the filesystem disagree about the fingerprint');
    check(machine.edition() === null, 'a test program was recognized as a known edition');

    const before = machine.seamList();
    const probe = before.find((s) => s.id === 'probe');
    const wheel = before.find((s) => s.id === 'code-wheel');
    check(probe !== undefined, 'the probe seam is not listed');
    check(probe?.state === AF_SEAM_OFF && probe?.reason === 'none', `the probe seam starts ${JSON.stringify(probe)}`);
    check(probe?.fired === 0, `a seam that is off has fired ${JSON.stringify(probe?.fired)} times`);
    check(wheel !== undefined, 'the code-wheel seam is not listed');
    check(
      wheel?.state === AF_SEAM_UNAVAILABLE && wheel?.reason === 'wrong_binary',
      `the code-wheel seam should be unavailable for a test program: ${JSON.stringify(wheel)}`,
    );

    if (seamOn) {
      check(machine.seamEnable('probe') === AF_OK, 'enabling the probe seam was refused');
      const on = machine.seamList().find((s) => s.id === 'probe');
      check(on?.state === AF_SEAM_ON && on?.armed === true, `the probe seam did not arm: ${JSON.stringify(on)}`);
      check(on?.fired === 0, `the probe seam fired ${on?.fired} times before a step was taken`);

      // The pair (#147). This one arms exactly as the working seam does
      // - same program, same fingerprint, `armed === true` - and its
      // point is on an instruction past the program's exit. Nothing
      // visible before the run distinguishes the two.
      check(
        machine.seamEnable('probe-unreached') === AF_OK,
        'enabling the unreached probe seam was refused',
      );
      const never = machine.seamList().find((s) => s.id === 'probe-unreached');
      check(
        never?.state === AF_SEAM_ON && never?.armed === true,
        `the unreached probe seam did not arm: ${JSON.stringify(never)}`,
      );

      // And the one that calls out (M5-D1, #169). Its two points are the
      // register edit and the second store, each reached exactly once,
      // and each asks the host for one service. Enabled beside the two
      // above rather than in a run of its own because it changes nothing
      // they assert: a callout does not touch the machine.
      check(
        machine.seamEnable('probe-host') === AF_OK,
        'enabling the calling-out probe seam was refused',
      );
      const calling = machine.seamList().find((s) => s.id === 'probe-host');
      check(
        calling?.state === AF_SEAM_ON && calling?.armed === true,
        `the calling-out probe seam did not arm: ${JSON.stringify(calling)}`,
      );
      check(
        machine.seamHostServices().every((row) => row.calls === 0),
        'a host service was counted before a step was taken',
      );

      check(machine.seamEnable('code-wheel') === AF_INVALID, 'an unavailable seam was enabled');
      check(machine.seamEnable('no-such-seam') === AF_INVALID, 'a seam that does not exist was enabled');
    }

    for (let frame = 0; frame < 120 && !machine.stopped(); ++frame) {
      machine.runUntil(machine.ticksPerSecond() * ((frame + 1) / 60));
    }
    check(machine.stopped(), `the probe program never exited (seam ${seamOn ? 'on' : 'off'})`);
    check(
      machine.stopReport(AF_RUN_END_STOPPED).includes('amberfolio: stop exit=136'),
      `the probe program did not exit 88h (seam ${seamOn ? 'on' : 'off'})`,
    );

    // The result block: two words at image segment 0060h, offset 0800h
    // (tests/programs/machine_harness.h) — physical 0x600 + 0x800. Read
    // through host.mjs's own wrapper, not the raw export: this check is
    // meant to be the page's code path, and a `_af_machine_read_memory`
    // called by hand here was a wrapper that did not exist saying it did
    // (#108).
    // Four words since #169: the program's own two, and the two the
    // calling-out seam writes to say whether anybody answered its
    // callouts.
    const block = machine.readMemory(0x600 + 0x800, 8);
    check(block !== null, 'reading the result block failed');
    check(
      machine.readMemory(0x0f_ff_ff, 4) === null,
      'a read that runs off the end of the megabyte was allowed',
    );
    const words = block === null
      ? [0, 0, 0, 0]
      : [0, 1, 2, 3].map((i) => block[i * 2] | (block[i * 2 + 1] << 8));

    // What the seams did, read off the run that just ended - the browser
    // half of the line the desktop host prints at the end of every run
    // (#131, #147).
    const after = machine.seamList();
    const fired = Object.fromEntries(after.map((s) => [s.id, s.fired]));
    const states = Object.fromEntries(after.map((s) => [s.id, s.state]));
    const lines = Object.fromEntries(after.map((s) => [s.id, formatSeamFired(s)]));
    const hostServices = machine.seamHostServices();
    machine.destroy();
    return { words, fired, states, lines, hostServices };
  };

  const off = runProbe(false);
  check(off.words[0] === 0x1111 && off.words[1] === 0x0000, `seam off: result block is ${JSON.stringify(off.words.map((w) => w.toString(16)))}, expected 1111, 0`);
  const on = runProbe(true);
  check(on.words[0] === 0x2222 && on.words[1] === 0x256b, `seam on: result block is ${JSON.stringify(on.words.map((w) => w.toString(16)))}, expected 2222, 256b`);

  // --- The host-service door, in a browser's module (M5-D1, #169) -------
  //
  // A seam called out twice, and something answered — which is the whole
  // of what this issue had to prove on this target, because until it
  // `seam_context::call_host()` answered false on every machine in the
  // tree. Three things say so and they are not the same thing:
  //
  //   * the seam's own result words, written by its handlers from what
  //     `call_host()` answered — the machine's account;
  //   * the polled counts, which are the engine's account of what it
  //     routed and are what a page can ask for at any moment;
  //   * the tick, which is this module's *implementation's* account and
  //     is the fact a queue drained on the next frame could not have.
  //
  // And the run with the seams off says all three are zero, which is
  // what stops any of them from being true by accident.
  check(
    on.words[2] === 0x5555 && on.words[3] === 0x5555,
    `seam on: the callouts report ${JSON.stringify(on.words.slice(2).map((w) => w.toString(16)))}, expected 5555, 5555`,
  );
  check(
    off.words[2] === 0 && off.words[3] === 0,
    `seam off: the callout words are ${JSON.stringify(off.words.slice(2))}, expected 0, 0`,
  );
  const journal = on.hostServices[0];
  const automap = on.hostServices[1];
  check(
    journal?.service === 'journal-open' && automap?.service === 'automap-update',
    `the host services are named ${JSON.stringify(on.hostServices.map((r) => r.service))}`,
  );
  check(
    journal?.calls === 1 && automap?.calls === 1,
    `the callouts were served ${JSON.stringify(on.hostServices.map((r) => r.calls))} time(s), expected 1 and 1`,
  );
  check(
    journal?.argument === 0x1234 && automap?.argument === 0x00abcdef,
    `the callouts carried ${JSON.stringify(on.hostServices.map((r) => r.argument))}`,
  );
  check(
    automap?.at > journal?.at,
    'the two callouts were served at the same virtual time, so neither is' +
      ` a reading of the machine at its own moment: ${JSON.stringify(on.hostServices.map((r) => r.at))}`,
  );
  check(
    off.hostServices.every((row) => row.calls === 0),
    `a run with every seam off served ${JSON.stringify(off.hostServices.map((r) => r.calls))} callout(s)`,
  );

  // --- What the seams did, not what they were armed at (#147) -----------
  //
  // Three claims, and the middle one is the issue:
  //
  //   * a seam that ran reports a count a browser can see;
  //   * a seam that armed and was never reached reports **zero** - the
  //     failure #131 spent a milestone not seeing, because `armed` says
  //     the same thing either way;
  //   * a seam left off reports zero, so the count belongs to the enable
  //     it was made under and not to the machine's whole life.
  check(on.fired.probe > 0, `the probe seam ran but reports fired=${on.fired.probe}`);
  check(
    on.fired['probe-unreached'] === 0,
    'a seam armed where the program never goes reports ' +
      `fired=${on.fired['probe-unreached']}, and the whole point of the count is that it is 0`,
  );
  check(
    on.states['probe-unreached'] === AF_SEAM_ON,
    'the unreached probe seam was not still on at the end of the run',
  );
  check(
    off.fired.probe === 0 && off.fired['probe-unreached'] === 0,
    `a seam that was never enabled reports ${JSON.stringify(off.fired)}`,
  );

  // The line both JS surfaces print, checked as the pure function it is
  // (host.mjs). The driver and the dev page share it precisely so a
  // browser run and a desktop run can be compared as two runs rather than
  // as two spellings.
  //
  // What it does **not** decide any more is what the row means (#163):
  // `reading` is the finished sentence, worked out once in core and
  // carried over by `af_machine_seam_reading`, and all this checks is
  // that the numbers are laid out right and the sentence goes on the
  // end. The sentences themselves are asserted below against rows from
  // runs that really happened, which is a stronger claim than a string
  // pinned by hand here could be — a hand-built row can be made to say
  // anything, including something the C++ never says.
  check(
    formatSeamFired({ armed: true, fired: 9 }) === 'armed fired=9',
    `a fired seam formats as "${formatSeamFired({ armed: true, fired: 9 })}"`,
  );
  check(
    formatSeamFired({ armed: false, fired: 0 }) === 'inert fired=0',
    `an inert seam formats as "${formatSeamFired({ armed: false, fired: 0 })}"`,
  );
  check(
    formatSeamFired({ armed: true, fired: 0, reading: ' - a sentence core decided' }) ===
      'armed fired=0 - a sentence core decided',
    'the reading is not appended to the row',
  );
  check(
    formatSeamFired({ armed: true, fired: 1, trigger: true, reached: 12, waited: 1868720 }) ===
      'armed fired=1 reached=12 waited=1868720',
    'a served pull does not report what it waited',
  );
  check(
    formatSeamFired({ armed: true, fired: 0, trigger: true, reached: 12, waiting: true }) ===
      'armed fired=0 reached=12 waiting',
    'a pending pull does not show as waiting',
  );
  // A seam's number (#531) goes last, after core's sentence, in the
  // desktop host's spelling: `name=valueunit`.
  check(
    formatSeamFired({
      armed: true,
      fired: 3,
      reading: ' - a sentence',
      setting: { name: 'pause', unit: 'ms', value: 1500 },
    }) === 'armed fired=3 pause=1500ms - a sentence',
    "a seam's number is not before the sentence on its line",
  );

  // And the two rows that must never contradict themselves, from runs
  // that happened. `probe` acted; `probe-unreached` armed at an address
  // the program never executes, which is #131's failure built on
  // purpose, and is the one row that has earned the warning.
  check(
    on.lines.probe === `armed fired=${Math.round(on.fired.probe)}`,
    `a seam that acted carries a sentence: "${on.lines.probe}"`,
  );
  check(
    on.lines['probe-unreached'] ===
      'armed fired=0 - armed and never reached; its point may not be where its facts say',
    `the unreached seam's row reads "${on.lines['probe-unreached']}"`,
  );

  // --- The trigger (#161) -----------------------------------------------
  //
  // The host -> seam direction, asked of a browser. `probe-trigger` is
  // the same program, the same point and the same handler as `probe`'s
  // register edit, declared as a trigger — so the only thing that
  // decides whether the result block carries 1111h or 2222h is whether
  // anybody pulled it. On and never asked has to be the plain machine's
  // run, which is #96's rule with #161's latch in it.
  const runTrigger = (pull) => {
    const machine = new Machine(module);
    check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
    machine.reset();
    check(
      module._af_web_probe_seam_register(machine.handle) === AF_OK,
      'the probe seams could not be registered',
    );
    const ptr = module._af_web_probe_program_bytes();
    const size = module._af_web_probe_program_size();
    check(machine.vfsPut('PROBE.EXE', module.HEAPU8.slice(ptr, ptr + size)) === AF_OK, 'putting PROBE.EXE failed');
    check(machine.loadFromVfs('PROBE.EXE', '') === AF_OK, 'loading PROBE.EXE failed');

    const listed = machine.seamList().find((s) => s.id === 'probe-trigger');
    check(listed?.trigger === true, `probe-trigger is not listed as a trigger: ${JSON.stringify(listed)}`);
    check(
      machine.seamPull('probe-trigger') === AF_INVALID,
      'a trigger on a seam that is off was accepted',
    );
    check(machine.seamEnable('probe-trigger') === AF_OK, 'enabling probe-trigger was refused');
    check(
      machine.seamPull('probe') === AF_INVALID,
      'a seam that takes no trigger accepted one',
    );
    if (pull) {
      check(machine.seamPull('probe-trigger') === AF_OK, 'pulling probe-trigger was refused');
      const waiting = machine.seamList().find((s) => s.id === 'probe-trigger');
      check(waiting?.waiting === true, `a pull did not show as waiting: ${JSON.stringify(waiting)}`);
    }

    for (let frame = 0; frame < 120 && !machine.stopped(); ++frame) {
      machine.runUntil(machine.ticksPerSecond() * ((frame + 1) / 60));
    }
    check(machine.stopped(), `the probe program never exited (trigger ${pull ? 'pulled' : 'idle'})`);
    const block = machine.readMemory(0x600 + 0x800, 4);
    const words = block === null ? [0, 0] : [block[0] | (block[1] << 8), block[2] | (block[3] << 8)];
    const row = machine.seamList().find((s) => s.id === 'probe-trigger');
    machine.destroy();
    return { words, row };
  };

  const idle = runTrigger(false);
  check(
    idle.words[0] === 0x1111,
    `a trigger nobody pulled changed the run: ${idle.words[0].toString(16)}`,
  );
  check(idle.row?.fired === 0, `a trigger nobody pulled fired ${idle.row?.fired} times`);
  check(
    idle.row?.reached > 0,
    'a trigger nobody pulled was never reached either, so the equality above says nothing',
  );
  check(idle.row?.waiting === false, 'a trigger nobody pulled reports a pull outstanding');

  const pulled = runTrigger(true);
  check(
    pulled.words[0] === 0x2222,
    `a pulled trigger did not act: ${pulled.words[0].toString(16)}`,
  );
  check(pulled.row?.fired === 1, `a pulled trigger fired ${pulled.row?.fired} times, expected 1`);
  check(pulled.row?.waiting === false, 'a served pull is still outstanding');
  check(
    pulled.row?.reached === idle.row?.reached,
    `the point was reached ${pulled.row?.reached} times pulled and ${idle.row?.reached} times not; ` +
      'the arrival is the same either way and only what happens there differs',
  );

  // --- The point with no address (#163) ---------------------------------
  //
  // `probe-pull`'s one point has no address at all: it is offered at
  // every step boundary while the pull is outstanding, declines until
  // the program has stored its own first answer, and marks a third
  // result word at the first step after that. Asked of a browser because
  // "one bool per step when nobody pulled" is a claim about a hot path,
  // and hot paths differ per target.
  const runPullPoint = (pull) => {
    const machine = new Machine(module);
    check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
    machine.reset();
    check(
      module._af_web_probe_seam_register(machine.handle) === AF_OK,
      'the probe seams could not be registered',
    );
    const ptr = module._af_web_probe_program_bytes();
    const size = module._af_web_probe_program_size();
    check(machine.vfsPut('PROBE.EXE', module.HEAPU8.slice(ptr, ptr + size)) === AF_OK, 'putting PROBE.EXE failed');
    check(machine.loadFromVfs('PROBE.EXE', '') === AF_OK, 'loading PROBE.EXE failed');
    check(machine.seamEnable('probe-pull') === AF_OK, 'enabling probe-pull was refused');
    if (pull) {
      check(machine.seamPull('probe-pull') === AF_OK, 'pulling probe-pull was refused');
    }
    for (let frame = 0; frame < 120 && !machine.stopped(); ++frame) {
      machine.runUntil(machine.ticksPerSecond() * ((frame + 1) / 60));
    }
    check(machine.stopped(), `the probe program never exited (pull point ${pull ? 'pulled' : 'idle'})`);
    const block = machine.readMemory(0x600 + 0x800, 6);
    const mark = block === null ? -1 : block[4] | (block[5] << 8);
    const row = machine.seamList().find((s) => s.id === 'probe-pull');
    machine.destroy();
    return { mark, row };
  };

  const notPulled = runPullPoint(false);
  check(
    notPulled.mark === 0,
    `a point with no address acted without being pulled: ${notPulled.mark.toString(16)}`,
  );
  check(notPulled.row?.fired === 0, `an unpulled point with no address fired ${notPulled.row?.fired} times`);
  check(
    notPulled.row?.reached === 0,
    'a point with no address counted an arrival, and it has no address to arrive at',
  );

  const pulledPoint = runPullPoint(true);
  check(
    pulledPoint.mark === 0x3333,
    `a pulled point with no address left no mark: ${pulledPoint.mark.toString(16)}`,
  );
  check(
    pulledPoint.row?.fired === 1,
    `a pulled point with no address fired ${pulledPoint.row?.fired} times, expected 1 — ` +
      'the offers it declined are not firings',
  );
  check(pulledPoint.row?.waiting === false, 'a served pull is still outstanding');

  // --- What each row *means*, from four runs that happened (#163) -------
  //
  // The sentence is core's (`machine::seam_reading_of`), the same one the
  // desktop host prints, and these are the states a person is actually
  // looking at. The last pair is the defect this all exists for: a seam
  // served by a point with no address reports `fired=1 reached=0`, and
  // every earlier reading keyed on `reached === 0` called that a broken
  // address table — `fired=1` and "never reached" cannot both be true.
  check(
    idle.row?.reading === ' - reached, and never pulled; this seam acts only when asked',
    `an unpulled trigger's row reads "${idle.row?.reading}"`,
  );
  check(
    pulled.row?.reading === ' - pulled, and served',
    `a served trigger's row reads "${pulled.row?.reading}"`,
  );
  check(
    notPulled.row?.reading === '',
    'a point with no address that nobody pulled says something, and there is ' +
      `nothing to say: "${notPulled.row?.reading}"`,
  );
  check(
    pulledPoint.row?.reading === ' - pulled, and served',
    `a served point with no address reads "${pulledPoint.row?.reading}"`,
  );
  check(
    !notPulled.row?.reading.includes('never reached') &&
      !pulledPoint.row?.reading.includes('never reached'),
    'a seam with no addressed point was told its address may be wrong',
  );
  check(
    formatSeamFired(pulledPoint.row) ===
      `armed fired=1 reached=0 waited=${Math.round(pulledPoint.row?.waited)} - pulled, and served`,
    `a served address-free point's whole line reads "${formatSeamFired(pulledPoint.row)}"`,
  );

  console.log(
    'smoke: the probe seam listed, toggled, edited a register, posted a key ' +
      `and reported fired=${on.fired.probe}; the unreached one reported fired=0; ` +
      `the trigger acted only when pulled (reached=${pulled.row?.reached} either way); ` +
      `the address-free point read "${formatSeamFired(pulledPoint.row)}"`,
  );
  console.log(
    'smoke: a seam called out and this module answered - ' +
      on.hostServices
        .map((r) => `${r.service} calls=${r.calls} last=${r.argument} at=${r.at}`)
        .join(', ') +
      '; with the seams off, nothing was asked of anybody',
  );
}

// --- Document gates (M5-D3, #171) ----------------------------------------
//
// PLAN.md §5's possession gate, in a browser's module: bytes in, a
// fingerprint out, and an answer that says "I do not know this file"
// rather than guessing.
//
// **Nothing here is a document.** The bytes are this file's own three,
// and what is asserted is the path, not the table: that the digest comes
// back either way, that an edition nobody fingerprinted satisfies
// nothing, and that every seam this build carries says what document it
// needs.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices failed',
  );
  machine.reset();

  check(machine.documentsHeld().length === 0, 'a document was held before one was presented');

  const abc = new Uint8Array([0x61, 0x62, 0x63]);
  const shown = machine.presentDocument(abc);
  check(
    shown.status === AF_UNRECOGNIZED,
    `presenting three bytes of this file's own answered ${shown.status}, expected AF_UNRECOGNIZED`,
  );
  // FIPS 180-4 appendix B.1's digest of "abc" — the same answer every
  // other SHA-256 in the world gives, and written back even for a
  // document this build does not know, because that is the fingerprint a
  // player would be asked to report.
  check(
    shown.fingerprint ===
      'ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad',
    `the fingerprint came back as ${JSON.stringify(shown.fingerprint)}`,
  );
  check(
    machine.documentsHeld().length === 0,
    'an unrecognized document was held anyway, so a gate could arm on anything',
  );

  const nothing = machine.presentDocument(new Uint8Array(0));
  check(nothing.status === AF_INVALID, `a document of no bytes answered ${nothing.status}`);

  // Every seam says what it is gated on, in core's words, and the point
  // of asking is that a page shows the answer rather than working it out
  // (#163's argument, one field over).
  //
  // **No seam in this build is gated**, and that is the answer since
  // #290: the code-wheel seam was the one that was, on a PDF of the
  // wheel, and the releases sold today ship a code generator application
  // instead of that file — so it waits for a person answering the
  // program's own challenge instead (#291). The door is unchanged, and
  // what exercises it with a gate is `SeamGate.*` in the native suite,
  // over a fixture seam and a synthetic document.
  const seams = machine.seamList();
  check(seams.length > 0, 'no seams to ask about their gates');
  for (const seam of seams) {
    check(
      seam.gate === 'no document',
      `seam ${JSON.stringify(seam.id)} reports gate ${JSON.stringify(seam.gate)}, wanted "no document"`,
    );
  }

  // --- The document control (#384) ---------------------------------------
  //
  // The two outcomes as a player reads them, in the words the desktop
  // host prints (`hosts/sdl/src/document_control.cpp`'s
  // `document_lines()`, held down by `DocumentControl.*` over there).
  // The unrecognised one is what every real document gets from this
  // build's tables through this file's own three bytes, and its whole
  // point is the hash: a page that said "not recognised" and stopped
  // would have thrown away the only thing that player can act on.
  //
  // The whole path first, through the control the page wires to its file
  // input: bytes in, an outcome out, and the fingerprint on it whichever
  // way it went.
  const control = showDocument(machine, abc);
  check(
    control.status === AF_UNRECOGNIZED &&
      !control.recognized &&
      control.fingerprint === shown.fingerprint &&
      control.name === '' &&
      control.waiting.length === 0,
    `the document control answered ${JSON.stringify(control)}`,
  );

  const unknown = describeDocument({
    recognized: false,
    fingerprint: shown.fingerprint,
    name: '',
    kind: '',
    waiting: [],
  });
  check(
    unknown[0] ===
      `document unrecognized sha256=${shown.fingerprint} - no gate is` +
        ' satisfied by it',
    `the unrecognised line reads ${JSON.stringify(unknown[0])}`,
  );
  check(
    unknown[1] ===
      'nobody here has fingerprinted this one - that sha256 is what an entry' +
        ' in the table is made of',
    `the second unrecognised line reads ${JSON.stringify(unknown[1])}`,
  );

  // And a recognised one, over a document and a gated row this file
  // stands up: no seam in this build is gated (#290), so the path that
  // lights a row has nothing here to light and would otherwise never be
  // exercised at all.
  const lit = describeDocument({
    recognized: true,
    fingerprint: shown.fingerprint,
    name: 'a code wheel this test claims',
    kind: 'code wheel',
    waiting: seamsWaitingOn(
      [
        { id: 'gated-here', gate: 'code wheel' },
        { id: 'gated-elsewhere', gate: 'journal' },
        { id: 'waits-on-nothing', gate: 'no document' },
      ],
      'code wheel',
    ),
  });
  check(
    lit[0] ===
      `document a code wheel this test claims (code wheel) sha256=${shown.fingerprint}`,
    `the recognised line reads ${JSON.stringify(lit[0])}`,
  );
  check(
    lit[1] === 'the code wheel lights 1 seam: gated-here',
    `the lit-rows line reads ${JSON.stringify(lit[1])}`,
  );

  // What this build actually says today, and it says it plainly rather
  // than looking broken: nothing here waits on a document.
  check(
    seamsWaitingOn(
      machine.seamList().map((seam) => ({ id: seam.id, gate: seam.gate })),
      'code wheel',
    ).length === 0,
    'a seam in this build claims to wait on the code wheel',
  );

  machine.destroy();
  console.log(
    'smoke: an unrecognized document was reported with its fingerprint and ' +
      'satisfied nothing; every seam says what it needs',
  );
}

// --- The save layer (#208) ------------------------------------------------
//
// Which of the files on the machine's filesystem are the player's, asked
// through the module a browser actually fetches. A page splitting its
// filesystem in two — the game's files one side, the playthrough's the
// other — has to draw that line, and this is the door it draws it with.
//
// **The fail-closed half is what can be checked here.** The table this
// build carries is about a program no test in this repository may run
// (CLAUDE.md), so what is asserted is the answer for a program it does
// not know: nothing, rather than a guess. The table's own shape is
// checked natively (`SaveLayer.*`), and that it is *true* was gathered
// by watching a real copy write its files (`docs/hosts.md` §6).

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices failed',
  );
  machine.reset();

  // Before a program: no layer, and no row for a name that would match
  // one if there were.
  check(machine.saveLayer() === null, 'a save layer was reported before anything loaded');
  check(
    machine.saveLayerOf('SAVE/SAVGAMA.DAT') === null,
    'a path was placed in a save layer before a program was loaded',
  );

  const ptr = module._af_web_probe_program_bytes();
  const size = module._af_web_probe_program_size();
  check(size > 0, 'the probe program is empty');
  check(
    machine.vfsPut('PROBE.EXE', module.HEAPU8.slice(ptr, ptr + size)) === AF_OK,
    'putting PROBE.EXE failed',
  );
  check(machine.loadFromVfs('PROBE.EXE', '') === AF_OK, 'loading PROBE.EXE failed');

  // Loaded, and unrecognized — the same answer `edition()` gives, and
  // the one this has to give too. A layer guessed from a filename is the
  // single thing #208 exists to stop.
  check(machine.edition() === null, 'a test program was recognized as a known edition');
  check(
    machine.saveLayer() === null,
    'a save layer was reported for a program this build has no table for',
  );
  for (const path of ['SAVE/SAVGAMA.DAT', 'SAVE/CHRDATA1.SAV', 'START.EXE']) {
    check(
      machine.saveLayerOf(path) === null,
      `${path} was placed in the save layer of an unrecognized program`,
    );
  }

  machine.destroy();
  console.log(
    'smoke: a program this build has no table for has no save layer, and no ' +
      'path is claimed for one',
  );
}

// --- The directory a program starts in, and where it saves (#397) ---------
//
// The storefront copies sit at `\POOLRAD` and are started there; the page
// puts the files at their place, makes the directory current, and asks
// where the program will save — all before a program is loaded. The
// configuration file here is four lines of layout written for the check.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
  machine.reset();

  check(machine.currentDirectory() === '\\', `a new machine starts in ${machine.currentDirectory()}`);
  const none = machine.saveDirectory();
  check(
    none.directory === null && none.trouble === 'no-config',
    `a disk with no configuration file says it saves in ${JSON.stringify(none)}`,
  );

  const cfg = new TextEncoder().encode('-\r\n-\r\n-\r\nC:\\POOLRAD\\SAVE\\\r\n');
  check(machine.vfsPut('POOLRAD/POOL.CFG', cfg) === AF_OK, 'putting POOLRAD/POOL.CFG failed');
  check(
    machine.setCurrentDirectory('NOPE') === AF_INVALID,
    'a directory that is not there was made current',
  );
  check(
    machine.setCurrentDirectory('\\POOLRAD') === AF_OK,
    'the directory the copy sits in could not be made current',
  );
  check(
    machine.currentDirectory() === '\\POOLRAD',
    `the current directory reads back as ${machine.currentDirectory()}`,
  );
  const saves = machine.saveDirectory();
  check(
    saves.directory === '\\POOLRAD\\SAVE' && saves.trouble === 'none',
    `a copy started in \\POOLRAD saves in ${JSON.stringify(saves)}`,
  );

  machine.destroy();
  console.log('smoke: a copy started in \\POOLRAD is told where it saves before it loads');
}

// --- The code wheel's answer, kept between visits (M6-C1b, #292) -----------
//
// The seam itself is exercised natively (`SeamCodeWheel.*`); what has no
// other home is the *browser's* half — the six doors a page keeps a store
// through, and the lookup that tells a machine what this tab remembers
// about the copy it is running. The whole point of them is a second visit,
// so the check is a store written out, handed back in as a page would on
// the next load, and applied to a machine whose program is in it.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const machine = new Machine(module);
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices failed',
  );
  machine.reset();

  check(
    machine.codeWheelStoreWrite() === 'amberfolio-code-wheel 1\n',
    'an empty store did not serialize to its header alone',
  );
  check(!machine.codeWheelStoreChanged(), 'a fresh store says it has moved');
  check(
    !machine.codeWheelAnswered(),
    'a machine claimed the challenge was answered before it was told anything',
  );
  check(!machine.codeWheelApply(), 'a machine with no program was told something');
  check(
    machine.textEntry() === null,
    'a machine with no program said whether it was reading a line of text',
  );
  check(
    machine.scene() === null,
    'a machine with no program said where the party is',
  );
  check(
    machine.attention() === AF_ATTENTION_NONE,
    'a machine with no program said it was showing a line or fighting',
  );

  const ptr = module._af_web_probe_program_bytes();
  const size = module._af_web_probe_program_size();
  check(
    machine.vfsPut('PROBE.EXE', module.HEAPU8.slice(ptr, ptr + size)) === AF_OK,
    'putting PROBE.EXE failed',
  );
  check(machine.loadFromVfs('PROBE.EXE', '') === AF_OK, 'loading PROBE.EXE failed');
  const program = machine.programFingerprint();
  check(
    typeof program === 'string' && program.length === 64,
    `the loaded program has no fingerprint to key a store by: ${program}`,
  );

  // A copy that is not this one changes nothing, which is what keying the
  // store by the program is for.
  const stranger =
    'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa';
  check(
    machine.codeWheelStoreRead(`amberfolio-code-wheel 1\nanswered ${stranger}\n`) === 0,
    'a store naming another copy was refused',
  );
  check(!machine.codeWheelApply(), 'another copy\'s answer was applied to this one');
  check(!machine.codeWheelAnswered(), 'the latch went up for a copy nobody ran');

  // And this one does.
  check(
    machine.codeWheelStoreRead(`amberfolio-code-wheel 1\nanswered ${program}\n`) === 0,
    'a store naming this copy was refused',
  );
  check(
    !machine.codeWheelStoreChanged(),
    'reading a store raised the changed flag, so every page would write back what it just read',
  );
  check(machine.codeWheelApply(), 'this copy\'s own answer was not applied');
  check(machine.codeWheelAnswered(), 'the machine was not told the challenge had been answered');

  // What a page puts back in its drawer is what it read, plus whatever a
  // person answered in this session.
  check(
    machine.codeWheelStoreWrite() === `amberfolio-code-wheel 1\nanswered ${program}\n`,
    'the store did not write back what it was handed',
  );

  // A drawer holding something else is refused whole and the machine is
  // left alone, which is what lets a page say so and ask the game's own
  // question again rather than silently keeping somebody out.
  check(
    machine.codeWheelStoreRead('amberfolio-journal 3\n') !== 0,
    'a journal store was accepted as a code-wheel store',
  );
  check(
    machine.codeWheelStoreWrite() === `amberfolio-code-wheel 1\nanswered ${program}\n`,
    'a refused store was half-read into the object',
  );

  // Forget it: the module's own half of the page's button.
  check(machine.codeWheelStoreClear() === AF_OK, 'clearing the store was refused');
  check(
    machine.codeWheelStoreWrite() === 'amberfolio-code-wheel 1\n',
    'the store was not emptied',
  );
  check(
    machine.codeWheelAnswered(),
    'forgetting the store un-answered a machine that had already been told, which nothing can honestly do',
  );

  machine.destroy();
  console.log(
    'smoke: the code wheel\'s store went out to a browser drawer and back, ' +
      'and told a machine about the copy it was running',
  );
}

// --- What the page keeps between visits (M6, #381) ------------------------
//
// The database itself cannot be driven from here — node has no
// `indexedDB` — and that is why the three decisions worth arguing about
// are plain functions in `page/persist.mjs` with no database anywhere
// near them. What is checked here is those:
//
//   * where a file goes, which is the save layer's answer and not the
//     page's (`docs/hosts.md` §6), including the two fail-closed cases: a
//     program with no layer, and a file that appeared during a run that
//     the table does not name;
//   * what a refusal says, because a quota is a report and not an
//     exception a page may swallow (CLAUDE.md);
//   * that the synchronous drawer `journal.mjs`'s store functions are
//     handed keeps its word — including the one thing a `localStorage`
//     drawer never had to do, which is stay owed after a refused write.

{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  // --- Where a file goes ---------------------------------------------
  //
  // A stand-in machine, because the real table is about a program no test
  // in this repository may run (CLAUDE.md) and what is being checked is
  // the page's reading of an answer, not the answer.
  const standIn = (paths, rows) => ({
    vfsList: () => paths.map((path) => ({ path, name: path, size: 0 })),
    saveLayerOf: (path) => rows[path] ?? null,
  });

  const split = partitionDisk(
    standIn(
      [
        '\\SAVE\\SAVGAMA.DAT',
        '\\SAVE\\CHRDATA1.SAV',
        '\\SAVE\\AFMAPA.DAT',
        '\\SAVE\\CHARLIST.TXT',
        'POOL.CFG',
        '\\START.EXE',
        '\\SAVE\\MINIMAP.DAT',
      ],
      {
        '\\SAVE\\SAVGAMA.DAT': { kind: 'slot' },
        '\\SAVE\\CHRDATA1.SAV': { kind: 'member' },
        '\\SAVE\\AFMAPA.DAT': { kind: 'sidecar' },
        '\\SAVE\\CHARLIST.TXT': { kind: 'roster' },
        'POOL.CFG': { kind: 'config' },
      },
    ),
    new Set(['POOL.CFG', '\\START.EXE']),
  );
  check(
    split.play.join(',') ===
      '\\SAVE\\SAVGAMA.DAT,\\SAVE\\CHRDATA1.SAV,\\SAVE\\AFMAPA.DAT,' +
        '\\SAVE\\CHARLIST.TXT',
    `the playthrough's files came out as ${split.play.join(',')}`,
  );
  check(
    split.config.join(',') === 'POOL.CFG',
    "the program's own settings were not put back with the copy",
  );
  check(
    split.game.join(',') === '\\START.EXE',
    `a dropped game file came out as ${split.game.join(',')}`,
  );
  // §6's honest failure to watch for: a file the table does not name and
  // nobody dropped. Reported, and deliberately not kept — whose bytes
  // those are is the one thing this must not guess about.
  check(
    split.strangers.join(',') === '\\SAVE\\MINIMAP.DAT',
    `a file nothing claims came out as ${split.strangers.join(',')}`,
  );

  // --- The same, through the real ABI, for a program with no layer ----
  //
  // `saveLayerOf()` answers null for every path when this build has no
  // table for the loaded program, and §6's rule for that answer is to
  // persist nothing rather than persist a guess. So nothing may land on
  // the playthrough's side, whatever the names look like.
  if (missing.length === 0) {
    const box = new Machine(module);
    check(
      box.attachReferenceDevices() === AF_OK,
      'attaching the reference devices for the persistence check failed',
    );
    box.reset();
    check(
      box.vfsPut('A.DAT', Uint8Array.of(1, 2, 3)) === AF_OK,
      'putting A.DAT failed',
    );
    check(
      box.vfsPut('SAVE/SAVGAMA.DAT', Uint8Array.of(9)) === AF_OK,
      'putting a save-shaped file failed',
    );
    const ptr = module._af_web_probe_program_bytes();
    const size = module._af_web_probe_program_size();
    check(
      box.vfsPut('PROBE.EXE', module.HEAPU8.slice(ptr, ptr + size)) === AF_OK,
      'putting PROBE.EXE for the persistence check failed',
    );
    check(
      box.loadFromVfs('PROBE.EXE', '') === AF_OK,
      'loading PROBE.EXE for the persistence check failed',
    );
    check(box.saveLayer() === null, 'the probe program grew a save layer');

    const blind = partitionDisk(box, new Set(['\\A.DAT']));
    check(
      blind.play.length === 0,
      'a program with no save layer had files placed on the playthrough side',
    );
    check(
      blind.config.length === 0,
      'a program with no save layer had a config file claimed',
    );
    check(
      blind.game.join(',') === '\\A.DAT',
      `a dropped file came out as ${blind.game.join(',')} with no save layer`,
    );
    check(
      blind.strangers.includes('\\SAVE\\SAVGAMA.DAT'),
      'a save-shaped name nobody dropped was not reported as unclaimed',
    );

    // Reading back is what actually crosses the ABI on the way out
    // (#170's door, which the page had never called). A path that will
    // not read whole is skipped and counted, never kept as a file of no
    // bytes — which would come back next visit as a corrupt save wearing
    // the shape of a real one.
    const out = readBack(box, ['\\A.DAT', '\\NOWHERE.DAT']);
    check(
      out.records.length === 1 && out.records[0][0] === '\\A.DAT',
      'reading the disk back did not answer the one file that is there',
    );
    check(out.bytes === 3, `reading back counted ${out.bytes} bytes, wanted 3`);
    check(
      out.records[0][1].length === 3 && out.records[0][1][0] === 1,
      'the bytes read back off the machine are not the bytes put in',
    );
    check(
      out.unreadable.join(',') === '\\NOWHERE.DAT',
      'a path that reads back as nothing was kept rather than counted',
    );
    box.destroy();
  }

  // --- What a refusal says --------------------------------------------
  const quota = describeRefusal(
    { name: 'QuotaExceededError', message: 'no room' },
    {
      what: 'the copy you dropped',
      bytes: 3 * 1024 * 1024,
      estimate: { usage: 1024, quota: 2048 },
    },
  );
  for (const wanted of [
    'the copy you dropped',
    '3.0 MiB',
    'QuotaExceededError',
    'no room',
    '1 KiB of 2 KiB',
    'Nothing was written',
    'Free some',
  ]) {
    check(quota.includes(wanted), `a quota refusal does not say '${wanted}'`);
  }
  const other = describeRefusal(new Error('the write was aborted'), {
    what: 'your saved games',
  });
  check(
    other.includes('the write was aborted') &&
      other.includes('would not say how much room'),
    `a refusal with no estimate reads '${other}'`,
  );
  check(
    !other.includes('Free some'),
    'a failure that is not a quota was reported as one',
  );
  check(
    sized(0) === '0 bytes' &&
      sized(1536) === '2 KiB' &&
      sized(3 * 1024 * 1024) === '3.0 MiB' &&
      // A browser's own answer to "how much room is there" is measured in
      // these, and `10240.0 MiB` is a number nobody reads.
      sized(10 * 1024 * 1024 * 1024) === '10.0 GiB',
    'byte counts are not rendered the way a person reads one',
  );

  // --- The drawer -----------------------------------------------------
  const drawer = cacheDrawer([['kept.v1', 'already here']]);
  check(drawer.getItem('kept.v1') === 'already here', 'the drawer lost a record');
  check(drawer.getItem('missing') === null, 'the drawer invented a record');
  check(
    drawer.changes().length === 0,
    'a drawer nobody wrote to owed the database something',
  );
  drawer.setItem('kept.v1', 'already here');
  check(
    drawer.changes().length === 0,
    'writing the same text back owed the database a write',
  );
  drawer.removeItem('never there');
  check(
    drawer.changes().length === 0,
    'removing a record that was never there owed the database a delete',
  );
  drawer.setItem('kept.v1', 'new');
  drawer.setItem('other.v1', 'x');
  check(drawer.changes().length === 2, 'two writes did not owe two records');
  // A refused write settles nothing, so both stay owed and the next
  // flush tries again. This is the whole reason the drawer exists rather
  // than a `Map`: `localStorage` threw where a database cannot.
  check(
    drawer.changes().length === 2,
    'a write nobody settled stopped being owed on its own',
  );
  drawer.settled(['other.v1']);
  const owed = drawer.changes();
  check(
    owed.length === 1 && owed[0][0] === 'kept.v1' && owed[0][1] === 'new',
    'settling one record left the wrong one owed',
  );
  drawer.settled(['kept.v1']);
  drawer.removeItem('kept.v1');
  const removed = drawer.changes();
  check(
    removed.length === 1 && removed[0][0] === 'kept.v1' && removed[0][1] === null,
    'a removed record is not offered to the database as a delete',
  );
  check(drawer.getItem('kept.v1') === null, 'a removed record is still readable');
  check(drawer.characters() === 1, `the drawer holds ${drawer.characters()} characters, wanted 1`);

  // --- The move off localStorage --------------------------------------
  //
  // A player who spent an hour of OCR in the old drawer is not going to
  // be told to do it again because the drawer moved house. What the
  // database already holds wins, what only the old drawer holds comes
  // across, and the old copy is **left where it is** — bytes some later
  // build cannot read are bytes a player still has, and *Forget
  // everything* is what removes both.
  {
    const written = [];
    const database = {
      all: async (store) => {
        check(store === TEXT_STORE, `the drawer read ${store}`);
        return new Map([['a', 'in the database']]);
      },
      write: async (store, puts) => {
        written.push([store, puts]);
      },
    };
    const old = new Map([
      ['a', 'in the old drawer'],
      ['b', 'only in the old drawer'],
    ]);
    const legacy = {
      getItem: (key) => (old.has(key) ? old.get(key) : null),
      setItem: (key, value) => old.set(key, value),
      removeItem: (key) => old.delete(key),
    };
    const { drawer: moved, migrated } = await textDrawer(
      database,
      ['a', 'b', 'c'],
      legacy,
    );
    check(migrated.join(',') === 'b', `${migrated.join(',')} came across, wanted b`);
    check(
      moved.getItem('a') === 'in the database',
      'a record in the database was overwritten by the old drawer',
    );
    check(
      moved.getItem('b') === 'only in the old drawer',
      'a record only the old drawer had did not come across',
    );
    check(moved.getItem('c') === null, 'a record nobody had came across anyway');
    check(
      old.get('b') === 'only in the old drawer',
      'the old copy was deleted rather than left where it was',
    );
    check(
      written.length === 1 && written[0][1].length === 1,
      'the migration wrote something other than the one record it moved',
    );
    check(
      moved.changes().length === 0,
      'a record that came across was owed to the database a second time',
    );

    // A browser that keeps nothing: no database, no throw, an empty
    // drawer, and nothing claimed to have moved.
    const nowhere = await textDrawer(null, ['a'], null);
    check(
      nowhere.drawer.getItem('a') === null && nowhere.migrated.length === 0,
      'a browser that keeps nothing produced a drawer with something in it',
    );
  }

  check(
    STORES.length === 4 && STORES.includes(TEXT_STORE),
    `the schema has ${STORES.length} stores, wanted 4`,
  );

  console.log(
    'smoke: the save layer decides which side of the boundary a file is' +
      ' kept on, a program with no layer keeps nothing, a refusal says why,' +
      ' and the drawer stays owed until the database takes it',
  );
}

// --- The toggle panel's model (#383) --------------------------------------
//
// One panel on both hosts, and the part that can be checked without a
// browser is the part that matters: the five facts a row carries, spelled
// the way the desktop host spells them, and what a *stored* choice means.
//
// The C++ half is `hosts/sdl/tests/seam_panel_test.cpp` and it makes the
// same claims about the same words. Two hosts that disagreed about
// whether a seam is `on inert` or `unavailable` would be two hosts a
// player cannot compare.

{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  /// A `seamList()` row with nothing wrong with it, for a check to spoil
  /// one field of.
  const aSeam = (over = {}) => ({
    id: 'automap',
    about: 'a panel of where the party has been',
    state: AF_SEAM_ON,
    reason: 'none',
    reading: '',
    armed: true,
    fired: 12,
    trigger: false,
    gate: 'no document',
    ...over,
  });

  // --- The five facts, in the desktop host's words --------------------
  const armed = panelRow(aSeam());
  check(armed.state === 'on armed', `an armed seam reads '${armed.state}'`);
  // A **number**, not a tick (#131, #163). A seam that armed and fired
  // nothing reads exactly like one that worked, and this is the only
  // thing on the row that says otherwise.
  check(armed.fired === 12, `fired came out as ${armed.fired}`);
  check(typeof armed.fired === 'number', 'fired is not a number');
  check(armed.reason === '-', `a seam with nothing wrong reads '${armed.reason}'`);
  check(armed.gate === '-', `a seam that waits on nothing reads '${armed.gate}'`);
  check(armed.on && armed.available, 'an enabled seam is not on, or not available');

  check(
    PANEL_COLUMNS.map((column) => column.key).join(',') ===
      'id,state,fired,reason,gate',
    'the panel is not the five facts in the order both hosts put them in',
  );
  check(
    PANEL_COLUMNS.filter((column) => column.numeric)
      .map((column) => column.key)
      .join(',') === 'fired',
    'fired is not the column that lines up as a number',
  );

  const inert = panelRow(
    aSeam({ armed: false, reason: 'document_not_presented', gate: 'journal' }),
  );
  check(inert.state === 'on inert', `an unarmed enabled seam reads '${inert.state}'`);
  // Core's own word, never this host's paraphrase: the part a player can
  // act on is the reason and the document it names.
  check(
    inert.reason === 'document_not_presented' && inert.gate === 'journal',
    `a refusal came out as '${inert.reason}' waiting for '${inert.gate}'`,
  );

  const away = panelRow(
    aSeam({ state: AF_SEAM_UNAVAILABLE, armed: false, reason: 'wrong_binary' }),
  );
  check(away.state === 'unavailable', `a seam for another program reads '${away.state}'`);
  check(
    !away.available && !away.on,
    'a seam for another program came out as one a player may tick',
  );
  check(
    panelRow(aSeam({ state: AF_SEAM_OFF, armed: false, fired: 0 })).state === 'off',
    'a seam nobody turned on does not read off',
  );

  // --- Which seams are rows at all (#556) ------------------------------
  //
  // The loaded program's. A seam whose facts describe the other game is
  // not listed once this build knows which game is loaded; a seam that
  // waits on a module or a document is, and so is every seam for a
  // program nobody recognizes and before anything is loaded.
  const anothers = aSeam({
    id: 'explored',
    state: AF_SEAM_UNAVAILABLE,
    armed: false,
    reason: 'wrong_binary',
  });
  check(!panelLists(anothers, true), "another program's seam is listed for a known program");
  check(panelLists(anothers, false), 'an unrecognized program was shown an empty panel');
  for (const reason of ['none', 'module_not_resident', 'document_not_presented', 'no_program']) {
    check(
      panelLists(aSeam({ armed: false, reason }), true) &&
        panelLists(aSeam({ armed: false, reason }), false),
      `a seam whose reason is ${reason} is not listed`,
    );
  }
  const listed = (edition, seams) =>
    panelRows({ edition: () => edition, seamList: () => seams })
      .map((row) => row.id)
      .join(',');
  const carried = [
    aSeam(),
    anothers,
    aSeam({ id: 'journal', armed: false, reason: 'module_not_resident' }),
  ];
  check(
    listed('a game this build knows', carried) === 'automap,journal',
    `a known program's panel lists ${listed('a game this build knows', carried)}`,
  );
  check(
    listed(null, carried) === 'automap,explored,journal',
    `an unrecognized program's panel lists ${listed(null, carried)}`,
  );
  {
    // And the real thing with nothing loaded: every seam, as it was.
    const fresh = new Machine(module);
    check(fresh.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
    fresh.reset();
    const every = fresh.seamList();
    check(
      every.length > 0 && panelRows(fresh).length === every.length,
      `with no program loaded the panel lists ${panelRows(fresh).length} of ${every.length} seams`,
    );
    fresh.destroy();
  }

  // Core's sentence about what the numbers mean (#163) arrives with the
  // separator it is printed after; the panel supplies its own.
  const said = panelRow(
    aSeam({ fired: 0, reading: ' - armed, and never reached' }),
  );
  check(
    said.reading === 'armed, and never reached',
    `the reading came out as '${said.reading}'`,
  );
  check(said.fired === 0, 'a seam that fired nothing did not say zero');

  // --- What a stored choice means, fail-closed ------------------------
  //
  // The rule #383 turns on: **a player who has never opened the panel
  // gets every seam off.** So every reading of a record that is not a
  // list of names is *no choice*, and there is no reading of any record
  // that means "inherit whatever is on".
  check(storedSeams(['automap', 'journal']).join(',') === 'automap,journal',
    'a stored list of names did not come back as one');
  check(
    storedSeams(['automap', 'automap']).join(',') === 'automap',
    'a stored list with a name twice turned it on twice',
  );
  check(storedSeams([]).length === 0, 'a stored empty list is not an empty choice');
  for (const nothing of [
    undefined,
    null,
    'automap',
    7,
    { automap: true },
    ['automap', 7],
    ['automap', ''],
  ]) {
    check(
      storedSeams(nothing) === null,
      `a record of ${JSON.stringify(nothing) ?? 'undefined'} was read as a choice`,
    );
  }

  // A player who has turned everything back off leaves the record a
  // player who never opened the panel has. There is one meaning of off.
  check(
    seamsToStore([panelRow(aSeam()), panelRow(aSeam({ id: 'journal' }))]).join(',') ===
      'automap,journal',
    'the seams that are on did not come out as the record to store',
  );
  check(
    seamsToStore([panelRow(aSeam({ state: AF_SEAM_OFF, armed: false }))]) === null,
    'a player who turned everything off left a record behind',
  );
  // A seam unticked while it is still on its way off (#657): core says on
  // until a point of its own has put the screen back, and the record says
  // what the player chose.
  check(
    seamsToStore([panelRow(aSeam())], { id: 'automap', on: false }) === null,
    'a seam switched off but still stopping was remembered on',
  );
  check(
    seamsToStore(
      [panelRow(aSeam()), panelRow(aSeam({ id: 'journal' }))],
      { id: 'automap', on: false },
    ).join(',') === 'journal',
    'switching one seam off changed what was remembered about another',
  );
  // And the box itself (#665's wait can be as long as a player looks at a
  // menu): a seam unticked here reads off in the panel's rows while core
  // still has it on, and is core's row again once core has said off.
  {
    const leftOff = new Set(['automap']);
    const stopping = rowsAsLeft(
      [panelRow(aSeam()), panelRow(aSeam({ id: 'journal' }))],
      leftOff,
    );
    check(
      stopping[0].on === false && stopping[1].on === true,
      'a seam unticked and still stopping came back ticked',
    );
    check(
      seamsToStore(stopping).join(',') === 'journal',
      'a seam still stopping was remembered on when another row was toggled',
    );
    const off = rowsAsLeft([panelRow(aSeam({ state: AF_SEAM_OFF, armed: false }))], leftOff);
    check(off[0].on === false && leftOff.size === 0, 'the note outlived the stop');
    const again = rowsAsLeft([panelRow(aSeam())], leftOff);
    check(again[0].on === true, 'a seam on again after its stop read as off');
  }
  check(SEAMS_SETTING === 'seams', `the settings key is '${SEAMS_SETTING}'`);

  // --- A stored choice is applied, never assumed ----------------------
  //
  // Through the same `seamEnable()` a click takes, with the refusal
  // carried out with core's reason on it. A remembered seam this program
  // has no addresses for is a row a player can read, not a page that
  // will not come up.
  {
    const asked = [];
    const stand = {
      seamEnable: (id) => {
        asked.push(id);
        return id === 'gone' ? AF_INVALID : AF_OK;
      },
      seamList: () => [{ id: 'gone', reason: 'wrong_binary' }],
    };
    const applied = applyStoredSeams(stand, ['automap', 'gone']);
    check(asked.join(',') === 'automap,gone', 'a stored choice skipped a seam');
    check(applied.on.join(',') === 'automap', `${applied.on.join(',')} took`);
    check(
      applied.refused.length === 1 &&
        applied.refused[0].id === 'gone' &&
        applied.refused[0].reason === 'wrong_binary',
      'a refused stored seam lost core\'s reason for it',
    );
    // Null is the whole point of `storedSeams()`: no record, nothing on.
    check(
      applyStoredSeams(stand, storedSeams(null)).on.length === 0,
      'a browser with no record turned a seam on',
    );
  }

  // --- A seam's number (#531) ------------------------------------------
  const pause = { name: 'pause', unit: 'ms', minimum: 0, maximum: 10000, step: 250, initial: 1500, value: 1500 };
  check(panelRow(aSeam()).setting === null, 'a seam with no number grew one on its row');
  check(panelRow(aSeam({ setting: pause })).setting === pause, "a seam's number is not on its row");
  check(settingEntry(pause, ' 2500 ') === 2500, 'a typed whole number in range was not taken');
  for (const bad of ['', '-1', '1.5', '10001', 'abc', '1e3']) {
    check(settingEntry(pause, bad) === null, `the entry ${JSON.stringify(bad)} was taken`);
  }
  check(settingEntry(null, '5') === null, 'a seam with no number took one');
  check(SEAM_SETTINGS_SETTING === 'seam-settings', `the settings key is '${SEAM_SETTINGS_SETTING}'`);
  check(
    JSON.stringify(storedSeamSettings({ 'message-pause': 2500 })) === '{"message-pause":2500}',
    'a stored number did not come back as one',
  );
  for (const nothing of [undefined, null, 7, 'x', [1], { a: -1 }, { a: 1.5 }, { a: '5' }]) {
    check(
      storedSeamSettings(nothing) === null,
      `a record of ${JSON.stringify(nothing) ?? 'undefined'} was read as a choice of numbers`,
    );
  }
  check(
    seamSettingsToStore([panelRow(aSeam({ setting: pause }))]) === null,
    'a number left at its initial was written down',
  );
  check(
    JSON.stringify(
      seamSettingsToStore([
        panelRow(aSeam()),
        panelRow(aSeam({ id: 'message-pause', setting: { ...pause, value: 3000 } })),
      ]),
    ) === '{"message-pause":3000}',
    'a moved number did not come out as the record to store',
  );
  {
    const stand = { setSeamSetting: (id, value) => id === 'message-pause' && value <= 10000 };
    const applied = applyStoredSeamSettings(stand, { 'message-pause': 2000, gone: 5, far: 99999 });
    check(
      JSON.stringify(applied) ===
        '{"set":[{"id":"message-pause","value":2000}],"refused":["gone","far"]}',
      `stored numbers applied as ${JSON.stringify(applied)}`,
    );
    check(
      applyStoredSeamSettings(stand, storedSeamSettings(null)).set.length === 0,
      'a browser with no record set a number',
    );
  }

  console.log(
    'smoke: the toggle panel says the same five facts a desktop panel' +
      ' does, a stored choice that is not a list of names is no choice,' +
      ' and one that is goes through seamEnable with its refusals kept',
  );
}

// --- A seam's number, through the module (#531) ---------------------------
//
// `message-pause` is the one seam that takes a number. The listing carries
// it before any program is loaded, a value set comes back, one outside the
// bounds is refused and changes nothing, and a reset keeps what was chosen.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };
  const machine = new Machine(module);
  check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
  machine.reset();
  const row = () => machine.seamList().find((seam) => seam.id === 'message-pause');
  const listed = row()?.setting;
  check(
    JSON.stringify(listed) ===
      '{"name":"pause","unit":"ms","minimum":0,"maximum":10000,"step":250,"initial":1500,"value":1500}',
    `message-pause lists its number as ${JSON.stringify(listed)}`,
  );
  check(
    machine.seamList().every((seam) => seam.id === 'message-pause' || seam.setting === null),
    'a seam with no number listed one',
  );
  check(machine.setSeamSetting('message-pause', 2750), 'setting message-pause to 2750 was refused');
  check(row()?.setting?.value === 2750, `message-pause reads ${row()?.setting?.value} after 2750`);
  check(!machine.setSeamSetting('message-pause', 10001), 'a number past the maximum was taken');
  check(!machine.setSeamSetting('message-pause', -1), 'a negative number was taken');
  check(!machine.setSeamSetting('message-pause', 1.5), 'a fraction was taken');
  check(!machine.setSeamSetting('no-such-seam', 100), 'a number for no seam was taken');
  check(row()?.setting?.value === 2750, 'a refused number changed the value');
  machine.reset();
  check(row()?.setting?.value === 2750, `a reset put message-pause back to ${row()?.setting?.value}`);
  machine.destroy();
  console.log('smoke: message-pause lists, sets, refuses and keeps its number across a reset');
}

// --- Where a copy sits, and what it opens on (#624, #625, #626, #629) ------
//
// Four things a browser run found the page getting wrong, each of them a
// decision and none of them the DOM's, so each is a function and each is
// driven here.
//
//   * A drop of a folder's contents emptied its `SAVE` folder in among
//     its files (#625). One folder dropped alone is the disk; several
//     items are what was in one, each under its own name.
//   * A storefront copy given as its own folder sat at the root while
//     its configuration file named saves under its launcher's directory
//     (#624). A recognized, whole copy whose boot file is at the root of
//     what was given is laid out under its edition row's `install`, as
//     the desktop host mounts one; a copy already inside a folder, one
//     whose row installs at the root, an incomplete one and an
//     unrecognized one are left where they are.
//   * A reload opened on the first `.EXE` rather than the program last
//     booted, and so did a first drop (#626): the page offered a program
//     under one spelling at a drop and another at a restore. It lists
//     what landed now, both times, so a remembered program is found by
//     being equal; a record in another spelling is resolved by core's
//     own reading of it; and a recognized copy opens on its edition's
//     boot file. The speed is remembered, fail-closed.
//   * The code wheel's line said a copy that had answered would not be
//     asked with the seam off, when it is (#629).
//
// Every name and byte below is this file's own (CONTRIBUTING.md); the
// table is the build's, and what is read from it is names and digests.

if (missing.length === 0) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  // --- #625: where a dropped item sits ---------------------------------
  //
  // Entries of this check's own, with the two things the real ones do
  // that are easy to get wrong: a file is handed over through a
  // callback, and a directory's reader answers in batches until it
  // answers an empty one.
  const dropped = (name, bytes = [name.length]) => ({
    isFile: true,
    isDirectory: false,
    name,
    file: (resolve) =>
      resolve({ arrayBuffer: async () => Uint8Array.from(bytes).buffer }),
  });
  const droppedFolder = (name, children) => ({
    isFile: false,
    isDirectory: true,
    name,
    createReader() {
      const left = [...children];
      return { readEntries: (resolve) => resolve(left.splice(0, 2)) };
    },
  });
  const copy = () => [
    dropped('START.EXE', [7, 7, 7]),
    dropped('GAME.OVR'),
    droppedFolder('SAVE', [dropped('A.DAT'), dropped('B.DAT'), dropped('C.DAT')]),
  ];
  const sits = async (entries) =>
    (await readDropped(entries)).map((file) => file.path).join(' ');

  const alone = await sits([droppedFolder('MYCOPY', copy())]);
  check(
    alone === 'START.EXE GAME.OVR SAVE/A.DAT SAVE/B.DAT SAVE/C.DAT',
    `one folder dropped alone is the disk, and it landed as: ${alone}`,
  );
  const contents = await sits(copy());
  check(
    contents === 'START.EXE GAME.OVR SAVE/A.DAT SAVE/B.DAT SAVE/C.DAT',
    "a folder's contents, dropped, did not keep the dropped directory's " +
      `name in front of what is in it: ${contents}`,
  );
  const two = await sits([
    droppedFolder('ONE', [dropped('A.EXE')]),
    droppedFolder('TWO', [dropped('B.EXE'), droppedFolder('DEEP', [dropped('C.DAT')])]),
  ]);
  check(
    two === 'ONE/A.EXE TWO/B.EXE TWO/DEEP/C.DAT',
    `two folders dropped together did not each keep their name: ${two}`,
  );
  check(
    (await sits([dropped('README.TXT')])) === 'README.TXT',
    'a single dropped file is not at the root under its own name',
  );
  const bytesOf = (await readDropped(copy()))[0].bytes;
  check(
    bytesOf instanceof Uint8Array && bytesOf.join(',') === '7,7,7',
    'a dropped file did not arrive with its bytes',
  );

  // --- #624: the build's own table --------------------------------------
  const table = readEditions(
    JSON.parse(
      readFileSync(fileURLToPath(new URL('./editions.json', import.meta.url)), 'utf8'),
    ),
  );
  const atRoot = (edition) => edition.install.replace(/[\\/]/g, '') === '';
  check(
    table.some((edition) => !atRoot(edition)) && table.some(atRoot),
    'the table no longer has both a row installed at the root and one that is not',
  );
  for (const edition of table) {
    // A whole copy of the row, each file under `prefix`.
    const whole = (prefix) =>
      edition.artifacts
        .filter((artifact) => artifact.kind === 'file' || artifact.kind === 'configuration')
        .map((artifact) => ({
          name: `${prefix}${artifact.name}`,
          sha256: artifact.sha256 ?? 'e'.repeat(64),
        }));
    const expected = atRoot(edition) ? null : edition.install;

    // Given as its own folder, as a picker spells it and as core does.
    const own = settleInstall(table, whole(''));
    check(
      own.edition === edition && own.complete && own.boot === edition.boot,
      `${edition.id}: a whole copy given as its own folder was read as ` +
        `${own.edition?.id}, complete=${own.complete}, boot=${own.boot}`,
    );
    check(
      own.install === expected,
      `${edition.id}: a copy given as its own folder is laid out under ` +
        `${own.install}, and its row says ${edition.install}`,
    );
    const listed = settleInstall(table, whole('\\'));
    check(
      listed.install === expected && listed.boot === `\\${edition.boot}`,
      `${edition.id}: the same copy, as the filesystem lists it, settled ` +
        `differently (${listed.install}, ${listed.boot})`,
    );

    // Given as a folder that holds the copy's own: left where it is.
    const inside = settleInstall(table, whole('GAME/'));
    check(
      inside.edition === edition &&
        inside.install === null &&
        inside.boot === `GAME/${edition.boot}`,
      `${edition.id}: a copy already inside a folder was moved to ` +
        `${inside.install} (boot ${inside.boot})`,
    );

    // One required file short: a closest match is not a layout.
    const dropOne = edition.artifacts.find(
      (artifact) =>
        artifact.kind === 'file' && artifact.required === true && artifact.name !== edition.boot,
    );
    if (dropOne !== undefined) {
      const short = settleInstall(
        table,
        whole('').filter((file) => file.name !== dropOne.name),
      );
      check(
        short.install === null && !short.complete,
        `${edition.id}: a copy missing a required file was laid out under ${short.install}`,
      );
    }
  }
  const stranger = settleInstall(table, [{ name: 'README.TXT', sha256: 'c'.repeat(64) }]);
  check(
    stranger.edition === null && stranger.install === null && stranger.boot === null,
    'files of no edition were given an install directory or a boot file',
  );
  check(
    placeUnder('\\CURSE', 'SAVE/SAVGAMA.DAT') === '\\CURSE\\SAVE/SAVGAMA.DAT' &&
      placeUnder('\\CURSE\\', '\\START.EXE') === '\\CURSE\\START.EXE',
    'a path is not joined under an install directory as given',
  );

  // --- #624 and #626: through the module ---------------------------------
  //
  // A copy of this check's own, in the shape that failed: a tool whose
  // name sorts ahead of the boot file, a configuration file, a save
  // directory. Its edition row is made of the digests the module itself
  // answers, which is where a page gets them.
  const machine = new Machine(module);
  check(
    machine.attachReferenceDevices() === AF_OK,
    'attaching the reference devices failed',
  );
  machine.reset();
  const given = [
    { path: 'AARDVARK.EXE', bytes: makeMzImage(new Uint8Array([0x90, 0xf4])) },
    { path: 'BOOT.EXE', bytes: makeMzImage(new Uint8Array([0xf4])) },
    { path: 'DATA.DAX', bytes: new Uint8Array([1, 2, 3]) },
    { path: 'PROBE.CFG', bytes: new Uint8Array([0x45, 0x0d, 0x0a]) },
    { path: 'SAVE/SLOT.DAT', bytes: new Uint8Array([9]) },
  ];
  const landed = () =>
    machine.vfsList().map((entry) => ({
      path: entry.path,
      name: entry.path,
      size: entry.size,
      sha256: machine.vfsFingerprint(entry.path) ?? '',
    }));
  for (const file of given) {
    check(machine.vfsPut(file.path, file.bytes) === AF_OK, `${file.path} was refused`);
  }
  const print = (name) => machine.vfsFingerprint(name);
  const probe = [
    {
      id: 'probe',
      name: 'a copy this check made',
      boot: 'BOOT.EXE',
      fingerprint: print('BOOT.EXE'),
      install: '\\PROBE',
      artifacts: [
        { kind: 'file', name: 'BOOT.EXE', required: true, sha256: print('BOOT.EXE') },
        { kind: 'file', name: 'AARDVARK.EXE', required: true, sha256: print('AARDVARK.EXE') },
        { kind: 'file', name: 'DATA.DAX', required: true, sha256: print('DATA.DAX') },
        { kind: 'configuration', name: 'PROBE.CFG', required: true },
      ],
    },
  ];

  const first = settleInstall(probe, landed());
  check(
    first.install === '\\PROBE' && first.boot === '\\BOOT.EXE',
    `a copy at the root settled as install=${first.install} boot=${first.boot}`,
  );
  check(machine.vfsClear() === AF_OK, 'clearing the filesystem failed');
  for (const file of given) {
    check(
      machine.vfsPut(placeUnder(first.install, file.path), file.bytes) === AF_OK,
      `${file.path} was refused under ${first.install}`,
    );
  }
  const listing = landed();
  const paths = listing.map((file) => file.path).sort().join(' ');
  check(
    paths ===
      '\\PROBE\\AARDVARK.EXE \\PROBE\\BOOT.EXE \\PROBE\\DATA.DAX ' +
        '\\PROBE\\PROBE.CFG \\PROBE\\SAVE\\SLOT.DAT',
    `the copy was laid out as: ${paths}`,
  );
  const second = settleInstall(probe, listing);
  check(
    second.complete && second.install === null && second.boot === '\\PROBE\\BOOT.EXE',
    `a copy under its install directory settled as install=${second.install} ` +
      `boot=${second.boot}`,
  );
  check(
    machine.setCurrentDirectory('\\PROBE') === AF_OK &&
      machine.currentDirectory() === '\\PROBE',
    `the install directory did not become current (${machine.currentDirectory()})`,
  );

  // The select's order, programs first, and what it opens on.
  const isProgram = (file) => /\.(exe|com)$/i.test(file.path);
  const options = [...listing.filter(isProgram), ...listing.filter((file) => !isProgram(file))];
  check(
    options[0].path === '\\PROBE\\AARDVARK.EXE',
    'the tool no longer sorts ahead of the boot file, so the checks below prove nothing',
  );
  check(
    programChoice(options, { boot: second.boot }) === '\\PROBE\\BOOT.EXE',
    'a recognized copy did not open on its boot file',
  );
  check(
    programChoice(options, { remembered: '\\PROBE\\AARDVARK.EXE', boot: second.boot }) ===
      '\\PROBE\\AARDVARK.EXE',
    'the program remembered from the last boot was not chosen again',
  );
  // A record in another spelling of the same path: core says what it
  // reads as, and the option holding those bytes is the one.
  const older = 'Probe/Aardvark.exe';
  check(
    programChoice(options, {
      remembered: older,
      rememberedSha256: machine.vfsFingerprint(older),
      boot: second.boot,
    }) === '\\PROBE\\AARDVARK.EXE',
    `a program remembered as ${older} was not found again`,
  );
  check(
    programChoice(options, {
      remembered: '\\GONE.EXE',
      rememberedSha256: machine.vfsFingerprint('\\GONE.EXE'),
      boot: second.boot,
    }) === '\\PROBE\\BOOT.EXE',
    'a remembered program that is gone did not fall back to the boot file',
  );
  check(
    programChoice(options) === '\\PROBE\\AARDVARK.EXE' && programChoice([]) === null,
    'with nothing remembered and no edition the first program is not the choice',
  );
  machine.destroy();

  // --- #626: the speed, remembered ---------------------------------------
  for (const name of Object.keys(SPEED_PRESETS)) {
    check(storedSpeed(name) === name, `a stored speed of ${name} was not read back`);
  }
  for (const nothing of [null, undefined, '', 'warp', 3, 386, ['386'], { speed: 'at' }, 'toString']) {
    check(
      storedSpeed(nothing) === null,
      `a stored speed of ${JSON.stringify(nothing)} named a preset`,
    );
  }

  // --- #629: the code wheel's line ---------------------------------------
  const asked = codeWheelLine({ answered: true, seamOn: false });
  const skipped = codeWheelLine({ answered: true, seamOn: true });
  check(
    typeof skipped === 'string' && /will not be asked/.test(skipped),
    `an answered copy with the seam on reads: ${skipped}`,
  );
  check(
    typeof asked === 'string' &&
      asked !== skipped &&
      !/will not be asked/.test(asked) &&
      /code-wheel seam off/.test(asked) &&
      /asks/.test(asked),
    `an answered copy with the seam off reads: ${asked}`,
  );
  check(
    codeWheelLine({ answered: false, seamOn: true }) === null &&
      codeWheelLine({ answered: false, seamOn: false }) === null,
    'a copy that has not answered was given a line of its own',
  );

  console.log(
    'smoke: a dropped directory keeps its name, a recognized copy is laid' +
      ' out under its install directory and opens on its boot file, a' +
      ' remembered program and speed are found again, and the code' +
      " wheel's line follows the seam",
  );
}

// --- The one permission this page asks for (M6, #385) ---------------------
//
// `saveSidecars(on)` writes this build's own files into the copy a player
// dropped, so the page asks before it does, once. The panel is DOM and is
// not checked here; the two decisions under it are plain functions with
// no browser anywhere near them, and both of them are the kind that go
// wrong quietly.
//
// The one with teeth is that **silence is neither a yes nor a no**. An
// absent setting read as consent would write files on the strength of a
// click that never happened; read as a refusal it would write down an
// answer nobody gave and stop the question ever being asked again.

{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  check(readSidecarAnswer(true) === true, 'a yes did not come back as one');
  check(readSidecarAnswer(false) === false, 'a no did not come back as one');
  for (const notAnAnswer of [undefined, null, 'true', 'on', 1, 0, {}, '']) {
    check(
      readSidecarAnswer(notAnAnswer) === null,
      `${JSON.stringify(notAnAnswer) ?? 'undefined'} was read as an answer`,
    );
  }

  const visit = (over = {}) => ({
    answered: null,
    canRemember: true,
    haveDisk: true,
    ...over,
  });
  check(
    shouldAskAboutSidecars(visit()) === SIDECARS_ASK,
    'a visit with a disk and nothing remembered was not asked',
  );
  check(
    shouldAskAboutSidecars(visit({ answered: false })) ===
      SIDECARS_ALREADY_ANSWERED,
    'a remembered no was asked again, which is not asking once',
  );
  check(
    shouldAskAboutSidecars(visit({ canRemember: false })) ===
      SIDECARS_NOWHERE_TO_REMEMBER,
    'a browser that keeps nothing was asked a question it could not keep',
  );
  check(
    shouldAskAboutSidecars(visit({ haveDisk: false })) ===
      SIDECARS_NOTHING_TO_WRITE_BESIDE,
    'a visit with no copy in it was asked about files with nowhere to go',
  );
  // Remembered first, whatever else is true of the visit: an answer this
  // browser is holding is the answer, and a page that asked again because
  // the disk had not come back yet would be asking twice.
  check(
    shouldAskAboutSidecars(visit({ answered: true, haveDisk: false })) ===
      SIDECARS_ALREADY_ANSWERED,
    'a remembered answer lost to a visit with no disk in it yet',
  );

  // The question names the files, because a player can only delete a file
  // they have been told the name of - and it says the thing `slot_store`
  // makes true, which is the sentence the two have to keep in step.
  const whole = sidecarQuestion().join(' ');
  for (const wanted of [
    'AFMAPA.DAT',
    'AFSEENA.DAT',
    'the folder your saved games are in',
    'until there is something to put in it',
    'remembers what you answer',
  ]) {
    check(whole.includes(wanted), `the question never says '${wanted}'`);
  }
  check(
    sidecarStatus(null).includes('not answered yet') &&
      !sidecarStatus(false).includes('not answered yet'),
    'the panel cannot tell a refusal from a question nobody answered',
  );

  console.log(
    'smoke: the page asks about the sidecars once, remembers the answer,' +
      ' and reads silence as neither a yes nor a no',
  );
}

// --- The keys a keyboard-driven game needs (#84) -------------------------
//
// The table itself is a pure function and needs no module, so this runs
// whatever else did. It is here because the arrows and the Page keys were
// simply absent until #84 — a gap that made a keyboard-driven game
// unplayable in a browser while the desktop host had had them all along,
// and exactly the kind of thing that is wrong in one row and right in
// every other.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  // The cursor pad is its keypad twin plus 0x20 (#517), so Num Lock,
  // which reaches only the keypad, never turns an arrow into a digit.
  const expected = {
    ArrowUp: 0x68,
    ArrowDown: 0x70,
    ArrowLeft: 0x6b,
    ArrowRight: 0x6d,
    Home: 0x67,
    End: 0x6f,
    PageUp: 0x69,
    PageDown: 0x71,
    Insert: 0x72,
    Delete: 0x73,
    Numpad8: 0x48,
    Numpad2: 0x50,
    Numpad7: 0x47,
    NumpadDecimal: 0x53,
    Escape: 0x01,
    Enter: 0x1c,
    NumpadEnter: 0x1c,
    F1: 0x3b,
    F10: 0x44,
  };
  for (const [code, scancode] of Object.entries(expected)) {
    check(
      scancodeFor(code) === scancode,
      `${code} maps to ${scancodeFor(code)}, expected 0x${scancode.toString(16)}`,
    );
  }
  // And keys the 83-key board never had stay absent, so the browser keeps
  // its own shortcuts for them (app.mjs only calls preventDefault on keys
  // the machine claims).
  for (const code of ['F11', 'F12', 'MetaLeft', 'ContextMenu']) {
    check(
      scancodeFor(code) === undefined,
      `${code} was mapped to a scancode the 83-key board does not have`,
    );
  }
  console.log(`smoke: ${Object.keys(expected).length} keyboard rows check out`);
}

// The keys a page still holds a make for (#313): what a focus loss lets
// go of, and in which order. The same claims hosts/common's
// held_keys_test.cpp makes of the desktop host's twin — a key is held from
// its make to its break, a release lets go of every held key once and in
// ascending scancode order, and afterwards nothing is held.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };
  const ctrl = 0x1d;
  const leftShift = 0x2a;
  const alt = 0x38;
  const keyA = 0x1e;

  const held = new HeldKeys();
  check(held.size === 0, 'a fresh HeldKeys holds something');
  check(held.releaseAll().length === 0, 'a fresh HeldKeys released something');

  held.note(alt, true);
  check(held.has(alt), 'Alt was not held after its make');
  held.note(alt, false);
  check(!held.has(alt), 'Alt was still held after its break');
  check(held.size === 0, 'a made-and-broken key was still counted');

  // A repeated make is still one key.
  held.note(keyA, true);
  held.note(keyA, true);
  check(held.size === 1, 'a repeated make was counted twice');
  held.note(keyA, false);

  // AltGr on a Hungarian layout plus a letter still down, made in the
  // order a person made them, released in scancode order.
  held.note(alt, true);
  held.note(ctrl, true);
  held.note(leftShift, true);
  held.note(keyA, true);
  held.note(leftShift, false);
  const released = held.releaseAll();
  check(
    released.length === 3 &&
      released[0] === ctrl &&
      released[1] === keyA &&
      released[2] === alt,
    `focus loss released [${released.map((c) => c.toString(16)).join(', ')}],` +
      ' expected [1d, 1e, 38]',
  );
  check(held.size === 0, 'keys were still held after a release');
  check(!held.has(alt) && !held.has(ctrl), 'a released modifier was still held');
  check(held.releaseAll().length === 0, 'a second release let go of something');

  // A break for a key never made is nothing.
  held.note(ctrl, false);
  check(held.size === 0, 'a break for an unmade key was held');

  console.log('smoke: a focus loss lets go of every held key, in scancode order');
}


// `JMP $` behind a two-paragraph MZ header: the program
// `tests/sessions/spin.rec` was recorded of. It never stops, so every
// checkpoint taken of it is of a running machine and a recording of it
// ends on a tick its recorder chose.
//
// Read off the session's own disk rather than assembled here. A session
// is a recording *plus* the disk it was recorded against — one copy of
// the bytes, pinned by the recording's own manifest, and the same pair
// `scripts/sweep.py` hands to the desktop host.
const spinner = sessions === null
  ? new Uint8Array(0)
  : new Uint8Array(readFileSync(`${sessions}/spin/SPIN.EXE`));

// --- Replay, on wasm (#100) ----------------------------------------------
//
// The claim M4-R1 exists to make is that a run is *keys, ticks and
// hashes* and that a machine handed those three reproduces it — on every
// target, from the same core. The native suite makes it in
// `AbiReplay.ARecordingBuiltFromAbiAnswersVerifiesThroughTheAbi`; this is
// the same check on the target that shares none of the native toolchain,
// which is the only place it could plausibly come apart. If SHA-256, the
// state layout, the scheduler's tie-break or the EGA's arithmetic differed
// by one byte under Emscripten, a recording made here would not verify
// here — and one made on a desktop would not verify here either, which is
// what the committed session library (#101) will go on to assert.
//
// The recording is built out of nothing but ABI answers, so this also
// pins `stateHash()` and `verifyRecording()` against each other: two
// functions that disagreed about what the machine is would fail this and
// nothing else.

if (missing.length === 0 && sessions !== null) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  check(spinner.length === 34, `tests/sessions/spin/SPIN.EXE is ${spinner.length} bytes, expected 34`);

  // One 60 Hz frame of virtual time — the boundary the verifier runs to,
  // and so the boundary a recording it will read must checkpoint on.
  const frameTicks = 1193182 / 60;

  const equipped = () => {
    const machine = new Machine(module);
    check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
    // The RESET line, which programs the PIT and the 8259 through real
    // bus cycles. A machine that skipped it has different device state
    // from one that powered on, and a recording is about device state.
    machine.reset();
    check(machine.vfsPut('SPIN.EXE', spinner) === AF_OK, 'putting SPIN.EXE failed');
    check(machine.loadFromVfs('SPIN.EXE', '') === AF_OK, 'loading SPIN.EXE failed');
    return machine;
  };

  const recorder = equipped();
  const fingerprint = recorder.programFingerprint();
  check(
    typeof fingerprint === 'string' && fingerprint.length === 64,
    `the program's fingerprint is ${JSON.stringify(fingerprint)}`,
  );

  const lines = [
    'amberfolio-recording 1 state=3',
    `program SPIN.EXE ${fingerprint}`,
    'tail',
    `file SPIN.EXE 34 ${recorder.vfsFingerprint('SPIN.EXE')}`,
  ];

  const first = recorder.stateHash();
  check(
    typeof first === 'string' && first.length === 64 && /^[0-9a-f]+$/.test(first),
    `the state hash is ${JSON.stringify(first)}`,
  );

  for (let frame = 1; frame <= 4; ++frame) {
    check(recorder.runUntil(frameTicks * frame) === AF_OK, `the machine stopped in frame ${frame}`);
    lines.push(`checkpoint ${Math.round(recorder.time())} ${Math.round(recorder.steps())} ${recorder.stateHash()}`);
  }
  check(recorder.stateHash() !== first, 'the state hash did not move as the machine ran');
  lines.push(`end ${Math.round(recorder.time())} ${Math.round(recorder.steps())}`);
  recorder.destroy();

  const text = `${lines.join('\n')}\n`;

  const player = equipped();
  const verdict = player.verifyRecording(text);
  check(verdict.ok, `the recording did not verify: ${verdict.report}`);
  check(
    verdict.report.includes('replay verified checkpoints=4'),
    `the report is ${JSON.stringify(verdict.report)}`,
  );
  player.destroy();

  // And it can fail. One wrong checkpoint hash, and the same machine
  // refuses the same recording — otherwise everything above is a test of
  // a function that always says yes.
  const tampered = text.replace(/(checkpoint \d+ \d+ )[0-9a-f]{64}/, `$1${'a'.repeat(64)}`);
  check(tampered !== text, 'the recording could not be tampered with');
  const skeptic = equipped();
  const refused = skeptic.verifyRecording(tampered);
  check(!refused.ok, 'a recording with a wrong checkpoint hash was accepted');
  check(
    refused.report.includes('replay diverged'),
    `a tampered recording was refused, but as ${JSON.stringify(refused.report)}`,
  );
  skeptic.destroy();

  console.log('smoke: a recording built from ABI answers verified on wasm, and a tampered one did not');
}

// --- The committed session library, on wasm (#100) -----------------------
//
// The other half of `tests/core/machine/session_test.cpp`, and the reason
// either exists: the same file, verified by two builds that share no
// compiler, no standard library and no SHA-256 implementation. A pair of
// builds that agreed about a program's answer and disagreed about the
// machine underneath it would fail here and nowhere else.
//
// tests/sessions/README.md says what each session pins and the short list
// of changes that may legitimately re-record one. A red result here is
// not on that list.

if (missing.length === 0 && sessions !== null) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const text = readFileSync(`${sessions}/spin.rec`, 'latin1');
  check(text.length > 0, 'tests/sessions/spin.rec is empty');

  const loaded = () => {
    const machine = new Machine(module);
    check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
    machine.reset();
    check(machine.vfsPut('SPIN.EXE', spinner) === AF_OK, 'putting SPIN.EXE failed');
    check(machine.loadFromVfs('SPIN.EXE', '') === AF_OK, 'loading SPIN.EXE failed');
    return machine;
  };

  const machine = loaded();
  const verdict = machine.verifyRecording(text);
  check(
    verdict.ok,
    `tests/sessions/spin.rec did not verify on wasm: ${verdict.report}\n` +
      '        tests/sessions/README.md says when a session may legitimately be\n' +
      '        re-recorded. If none of those changed, this is a finding about the\n' +
      '        machine and not about the golden.',
  );
  check(
    verdict.report.includes('replay verified checkpoints=4'),
    `the report is ${JSON.stringify(verdict.report)}`,
  );
  machine.destroy();

  // And it can fail here too.
  const tampered = text.replace(/(checkpoint \d+ \d+ )[0-9a-f]{64}/, `$1${'a'.repeat(64)}`);
  check(tampered !== text, 'the committed session could not be tampered with');
  const skeptic = loaded();
  const refused = skeptic.verifyRecording(tampered);
  check(!refused.ok, 'a committed session with a wrong checkpoint hash was accepted');
  skeptic.destroy();

  console.log('smoke: the committed session tests/sessions/spin.rec verified on wasm');
}

// --- The manifest reaches the saved game (#155) ---------------------------
//
// A recording's manifest is the statement of what disk the run started
// from. Until #155 it named the root and nothing below it, so a `.rec`
// verified **on its own** — which is what `af_machine_verify_recording`
// is, and the browser's only path to one — could begin from a different
// saved party and not say so, diverging thousands of frames later at a
// checkpoint hash. That reads as a finding about the machine and is
// really a finding about a directory.
//
// Here on wasm rather than only natively because this is the target where
// the ABI *is* the surface: a page hands over a whole installation, saves
// and all (#146), and the recording has to speak for every byte of it.

if (missing.length === 0 && sessions !== null) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const frameTicks = 1193182 / 60;
  const saved = new Uint8Array([0x53]);

  // A machine holding the spinner at the root and one saved-game file
  // below it, the shape a player's installation arrives in.
  const equipped = (save) => {
    const machine = new Machine(module);
    check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
    machine.reset();
    check(machine.vfsPut('SPIN.EXE', spinner) === AF_OK, 'putting SPIN.EXE failed');
    check(machine.vfsPut('SAVE/SAVE1.DAT', save) === AF_OK, 'putting SAVE/SAVE1.DAT failed');
    check(machine.loadFromVfs('SPIN.EXE', '') === AF_OK, 'loading SPIN.EXE failed');
    return machine;
  };

  const recorder = equipped(saved);
  // Depth first, each directory's entries in the VFS's pinned name order,
  // a directory's own line before its contents — so `SAVE` and everything
  // under it come before `SPIN.EXE`, and the directory itself carries
  // neither a size nor a digest because it has neither.
  const lines = [
    'amberfolio-recording 2 state=3',
    `program SPIN.EXE ${recorder.programFingerprint()}`,
    'tail',
    'dir SAVE',
    `file SAVE\\SAVE1.DAT ${saved.length} ${recorder.vfsFingerprint('SAVE/SAVE1.DAT')}`,
    `file SPIN.EXE ${spinner.length} ${recorder.vfsFingerprint('SPIN.EXE')}`,
  ];
  for (let frame = 1; frame <= 4; ++frame) {
    check(recorder.runUntil(frameTicks * frame) === AF_OK, `the machine stopped in frame ${frame}`);
    lines.push(`checkpoint ${Math.round(recorder.time())} ${Math.round(recorder.steps())} ${recorder.stateHash()}`);
  }
  lines.push(`end ${Math.round(recorder.time())} ${Math.round(recorder.steps())}`);
  recorder.destroy();
  const text = `${lines.join('\n')}\n`;

  const player = equipped(saved);
  const verdict = player.verifyRecording(text);
  check(verdict.ok, `a recording naming a nested file did not verify: ${verdict.report}`);
  player.destroy();

  // One byte of the saved game, one run further along. Refused at the
  // manifest, naming the file — not at a checkpoint, and not as a
  // divergence.
  const skeptic = equipped(new Uint8Array([0x54]));
  const refused = skeptic.verifyRecording(text);
  check(!refused.ok, 'a disk whose saved game differs was accepted');
  check(
    refused.report.includes('replay refused') &&
      refused.report.includes('path=SAVE\\SAVE1.DAT'),
    `the refusal does not name the nested file: ${JSON.stringify(refused.report)}`,
  );
  check(
    !refused.report.includes('diverged'),
    `the wrong disk was reported as a divergence: ${JSON.stringify(refused.report)}`,
  );
  skeptic.destroy();

  // And the sensitivity that makes the two checks above mean something:
  // with the nested lines taken out, the recording is not a description
  // of this disk at all and is refused for that instead.
  const rootOnly = text
    .split('\n')
    .filter((line) => !line.startsWith('dir ') && !line.startsWith('file SAVE\\'))
    .join('\n');
  const partial = equipped(saved);
  check(!partial.verifyRecording(rootOnly).ok, 'a manifest missing the saved game was accepted');
  partial.destroy();

  console.log('smoke: a recording pins the saved game below the root, and a disk that differs there is refused by name');
}

// --- The headless web driver (M4-W1, #108) -------------------------------
//
// `tools/drive.mjs` is the web half of what the SDL host's `--press` /
// `--until` / `--dump` do: a directory, a program, keys at frames, a
// picture at the end, and the same report lines core formats for both
// hosts. Before it, the desktop half of every comparison in
// `docs/hosts.md` was one command and the web half was a person clicking
// through a page, which is not a thing a script can repeat.
//
// It is **spawned**, not imported and called. What is under test is the
// tool as a person invokes it — the command line, the exit code, the
// lines on stdout, the files on disk — and a function called in-process
// would check none of those four. The disk is the repository's own
// `tests/sessions/spin/`: nothing here runs a game, here or anywhere
// else, and the driver's own top comment says why it never can.

if (missing.length === 0 && sessions !== null) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const driver = fileURLToPath(new URL('./drive.mjs', import.meta.url));
  const disk = `${sessions}/spin`;
  const scratch = mkdtempSync(join(tmpdir(), 'amberfolio-drive-'));

  /// The driver, run the way a person runs it, with its output captured.
  /// `process.execPath` rather than a bare `node`: the runner may have
  /// been started by emsdk's own node, and this should use whichever one
  /// is running it rather than whichever one is first on PATH.
  const run = (...args) =>
    spawnSync(process.execPath, [driver, disk, 'SPIN.EXE', ...args], {
      encoding: 'utf8',
    });

  const dump = join(scratch, 'spin');
  const first = run('--frames', '4', '--press', 'A@1', '--press', 'Up@2', '--dump', dump);
  check(first.status === 0, `the driver exited ${first.status}: ${first.stderr}`);
  const said = first.stdout ?? '';

  // The identity of the file, before anything ran — the same line the
  // SDL host prints, and the reason the two can be compared at all.
  check(
    /^amberfolio: load SPIN\.EXE sha256=[0-9a-f]{64}$/m.test(said),
    `the driver printed no load line:\n${said}`,
  );
  // The stop report, formatted in core (machine/report.h). A frame
  // budget is the host's reason for ending a run and not the machine's,
  // so it reports as a tick budget: the machine is still running.
  check(
    /^amberfolio: stop reason=tick_budget steps=\d+ ticks=\d+ frames=\d+ /m.test(said),
    `the driver printed no stop report:\n${said}`,
  );
  check(
    said.includes('amberfolio: press A frame=1') &&
      said.includes('amberfolio: press Up frame=2'),
    `the driver did not say which keys it posted:\n${said}`,
  );
  // Every seam this build carries, in the SDL host's own `--seams`
  // shape. `SPIN.EXE` is no known edition, so all of them are
  // unavailable and each says why — PLAN.md §5's rule reported rather
  // than a silence.
  check(
    /^amberfolio: seams \S+ unavailable wrong_binary - /m.test(said),
    `the driver printed no seam table:\n${said}`,
  );
  check(
    /^amberfolio: audio underruns=\d+ resyncs=\d+$/m.test(said),
    `the driver printed no audio counters:\n${said}`,
  );

  // The throughput measurement, which #116 was closed without having an
  // instrument for. What is asserted is that it is a real quotient of
  // two real quantities — virtual time covered over wall time spent —
  // and not that it is any particular number: the number is a property
  // of the machine it ran on and of nothing in this repository.
  const throughput =
    /^amberfolio: throughput virtual=([\d.]+)s wall=([\d.]+)s factor=([\d.]+)x steps=(\d+) steps\/s=(\d+)$/m.exec(
      said,
    );
  check(throughput !== null, `the driver printed no throughput line:\n${said}`);
  if (throughput !== null) {
    const [, virtualSeconds, wallSeconds, factor, steps] = throughput;
    check(Number(virtualSeconds) > 0, 'the driver covered no virtual time');
    check(Number(wallSeconds) > 0, 'the driver spent no wall time');
    check(Number(steps) > 0, 'the driver took no steps');
    check(
      Math.abs(
        Number(factor) / (Number(virtualSeconds) / Number(wallSeconds)) - 1,
      ) < 0.01,
      `factor=${factor} is not virtual/wall (${virtualSeconds}/${wallSeconds})`,
    );
  }

  // The state hash: the same digest a recording's checkpoint carries
  // (docs/replay.md §2), and the one line two hosts' runs can be
  // compared on. Two runs of one script must end in the same machine, or
  // nothing above this is worth reading.
  const hashOf = (text) => /^amberfolio: state hash=([0-9a-f]{64})$/m.exec(text)?.[1];
  const hash = hashOf(said);
  check(hash !== undefined, `the driver printed no state hash:\n${said}`);
  const again = run('--frames', '4', '--press', 'A@1', '--press', 'Up@2');
  check(again.status === 0, `the second run exited ${again.status}: ${again.stderr}`);
  check(
    hashOf(again.stdout ?? '') === hash,
    'two runs of one script disagreed about the machine they ended in',
  );

  // The picture. A PPM the SDL host's `--dump` could have written, with
  // the machine's own dimensions in its header — parsed rather than
  // hashed, because what is asserted is that a frame was written at all
  // and in the format both hosts agree on.
  const ppm = readFileSync(`${dump}.ppm`);
  const ppmHeader = 'P6\n320 200\n255\n';
  check(
    ppm.subarray(0, ppmHeader.length).toString('latin1') === ppmHeader,
    `the dumped frame's header is ${JSON.stringify(ppm.subarray(0, 16).toString('latin1'))}`,
  );
  check(
    ppm.length === ppmHeader.length + 320 * 200 * 3,
    `the dumped frame is ${ppm.length} bytes, expected ${ppmHeader.length + 320 * 200 * 3}`,
  );

  // And the edge list, `--dump`'s third file (#148). `SPIN.EXE` is ten
  // bytes of `JMP $` and publishes nothing, so what is checked here is
  // the shape and the *statement*: a program that made no sound says so
  // with a count of zero, because a missing file is not an answer and a
  // silent run and a broken dump must not look alike. The tone this
  // format carries is checked against a machine that makes one, above,
  // and byte for byte against the SDL host's own file by a person
  // (docs/hosts.md 4).
  const edgeFile = readFileSync(`${dump}.edges`, 'utf8').split('\n');
  check(
    edgeFile[0] === '# amberfolio audio edges' &&
      edgeFile[1] === '# pit-input-hz 1193182' &&
      edgeFile[2] === '# tick level',
    `the dumped edge list has the wrong header: ${JSON.stringify(edgeFile.slice(0, 3))}`,
  );
  check(
    edgeFile[3] === '# edges 0 dropped 0',
    `a machine that published nothing wrote ${JSON.stringify(edgeFile[3])}`,
  );
  check(
    /^amberfolio: dump edges=\S+\.edges count=\d+ dropped=\d+$/m.test(said),
    `the driver did not report its edge list:\n${said}`,
  );

  // And the refusal. A seam whose addresses are facts about another
  // binary must not quietly not happen: a script that asked for the
  // cheats seam and got a plain machine would be the worst outcome this
  // whole apparatus has (PLAN.md §5), so the run ends and says why.
  const refused = run('--frames', '1', '--seam', 'cheat-invulnerable');
  check(refused.status === 1, `a refused seam exited ${refused.status}`);
  check(
    (refused.stdout ?? '').includes(
      'amberfolio: seam cheat-invulnerable refused (wrong_binary)',
    ),
    `a refused seam did not say why:\n${refused.stdout}`,
  );
  const unknown = run('--frames', '1', '--seam', 'no-such-seam');
  check(unknown.status === 1, `a seam that does not exist exited ${unknown.status}`);

  // A key the 83-key board never had is refused at the command line
  // rather than posted as something else, and a listing is a question
  // whose answer is the whole of what was asked for.
  const bad = run('--press', 'F11@1', '--frames', '1');
  check(bad.status === 2, `--press F11 exited ${bad.status}, expected a usage failure`);
  const listed = run('--seams');
  check(listed.status === 0, `--seams exited ${listed.status}`);
  check(
    !(listed.stdout ?? '').includes('amberfolio: stop '),
    '--seams ran the machine; a listing is a question, not a run',
  );

  // --- What is under the directory, too (M4, #146) ----------------------
  //
  // The driver used to read the top of the directory it was given and
  // nothing below it, and reported what it left behind as
  // `disk skipped SAVE (not a file)` — which is where a Gold Box save
  // slot lives, so a player could not arrive in a browser with one. It
  // walks now.
  //
  // The disk here is the repository's own `spin/` copied into a scratch
  // directory with a subdirectory added, because `tests/sessions/spin/`
  // is what `spin.rec` was recorded against and a new entry in it would
  // change that recording's initial conditions (docs/replay.md §1).
  const nested = join(scratch, 'disk');
  mkdirSync(join(nested, 'SAVE'), { recursive: true });
  copyFileSync(join(disk, 'SPIN.EXE'), join(nested, 'SPIN.EXE'));
  writeFileSync(join(nested, 'SAVE', 'SAVE1.DAT'), Buffer.from([0x53]));

  const walked = spawnSync(
    process.execPath,
    [driver, nested, 'SPIN.EXE', '--frames', '1', '--quiet'],
    { encoding: 'utf8' },
  );
  check(walked.status === 0, `the driver exited ${walked.status}: ${walked.stderr}`);
  const walkedSaid = walked.stdout ?? '';
  // Two files taken, nothing skipped: the program at the top and the one
  // in the subdirectory, whose bytes are counted in the total.
  check(
    /^amberfolio: disk files=2 dirs=0 skipped=0 bytes=35$/m.test(walkedSaid),
    `the driver did not walk the subdirectory:\n${walkedSaid}`,
  );
  check(
    !walkedSaid.includes('disk skipped'),
    `the driver skipped something it should have walked into:\n${walkedSaid}`,
  );

  // --- And what is on it afterwards (M5-D2, #170) -----------------------
  //
  // `--vfs-list` is the driver's half of the SDL host's flag of the same
  // name: what the run left behind, at each file's own path. Before the
  // door it opened, the only thing a web run could say about the disk
  // was what went *in*.
  const afterRun = spawnSync(
    process.execPath,
    [driver, nested, 'SPIN.EXE', '--frames', '1', '--quiet', '--vfs-list'],
    { encoding: 'utf8' },
  );
  check(afterRun.status === 0, `--vfs-list exited ${afterRun.status}: ${afterRun.stderr}`);
  const afterSaid = afterRun.stdout ?? '';
  for (const line of [
    'amberfolio: vfs 2 file(s)',
    'amberfolio: vfs \\SAVE\\SAVE1.DAT 1',
    'amberfolio: vfs \\SPIN.EXE 34',
  ]) {
    check(afterSaid.includes(line), `--vfs-list never said "${line}": ${afterSaid}`);
  }
  // The generation counter travels with the listing (M5-C1, #228). The
  // value is the driver's own staging — a create and a write per file,
  // plus the directory — so what is asserted is that it is there and is
  // not zero, which is the only claim a run with no predecessor can make.
  check(
    /amberfolio: vfs 2 file\(s\) generation=[1-9][0-9]*/.test(afterSaid),
    `--vfs-list printed no generation counter: ${afterSaid}`,
  );
  // --- Presenting a document (M5-D3, #171) ------------------------------
  //
  // The driver's `--document` is the SDL host's flag of the same name,
  // spelled identically. What it is given here is a file of this test's
  // own three bytes, so what is asserted is the *path* — hashed, not
  // recognized, reported with its fingerprint, nothing satisfied — and
  // never a table entry nobody without the document could check.
  const notADocument = join(scratch, 'not-a-document.bin');
  writeFileSync(notADocument, Buffer.from([0x61, 0x62, 0x63]));
  const presented = spawnSync(
    process.execPath,
    [driver, nested, 'SPIN.EXE', '--frames', '1', '--quiet',
      '--document', notADocument],
    { encoding: 'utf8' },
  );
  check(presented.status === 0, `--document exited ${presented.status}: ${presented.stderr}`);
  check(
    (presented.stdout ?? '').includes(
      'amberfolio: document unrecognized sha256=ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad',
    ),
    `--document did not report an unrecognized file with its fingerprint: ${presented.stdout}`,
  );

  // --- A disk the machine cannot hold, said so (M4, #158) ---------------
  //
  // The line a person reads when a directory overruns the filesystem.
  // Both refusals printed `(status 3)` until #158, so the run that found
  // this reported seven of a game's data files in the same words as a
  // PDF it was right to ignore. They are different sentences now, and a
  // disk with a hole in it says so once more, loudly, on its own line —
  // because everything after it is a run on a disk that is not the one
  // the caller named.
  //
  // The filler count is deliberately not `max_entries`: this side does
  // not restate core's bound, it hands over more files than any bound
  // this backend will plausibly have and checks what comes back.
  const toobig = join(scratch, 'toobig');
  mkdirSync(toobig, { recursive: true });
  copyFileSync(join(disk, 'SPIN.EXE'), join(toobig, 'SPIN.EXE'));
  for (let i = 0; i < 700; ++i) {
    writeFileSync(join(toobig, `F${i}.DAT`), Buffer.from([0x2a]));
  }
  // And one name DOS could never have had, so both refusals are in the
  // same output and can be told apart in it.
  writeFileSync(join(toobig, 'code wheel.pdf'), Buffer.from([0x2a]));

  // Nothing is asserted about the exit code, and that is on purpose:
  // `readdirSync` hands files back in the order the operating system
  // keeps them, so whether `SPIN.EXE` itself is one of the ones that fit
  // differs between the three platforms this runs on. What is under test
  // is the report of the disk, which is printed before anything is
  // loaded — and which is the only thing that told anybody the disk was
  // wrong.
  const overrun = spawnSync(
    process.execPath,
    [driver, toobig, 'SPIN.EXE', '--frames', '1', '--quiet'],
    { encoding: 'utf8' },
  );
  const overrunSaid = overrun.stdout ?? '';

  // Before anything about *what* it said: that all of it arrived. A pipe
  // is an asynchronous stream in node and `process.exit()` drops whatever
  // is still queued on one, so a run that prints a line per skipped file
  // — this one, six hundred-odd times — used to lose its tail, and the
  // tail is where the summary lives. It failed in Release and passed in
  // Debug, on the same code and the same disk, because the only variable
  // was how fast the process reached the exit; the driver flushes before
  // exiting now. Counting the lines against the number the report claims
  // is the assertion that would have caught it: a truncated list is a
  // count that does not add up, whichever line it stopped at.
  const claimed = /^amberfolio: disk files=\d+ dirs=\d+ skipped=(\d+) /m.exec(overrunSaid);
  check(claimed !== null, `the overrun disk printed no report:\n${overrunSaid.slice(0, 2000)}`);
  if (claimed !== null) {
    const printed = overrunSaid
      .split('\n')
      .filter((line) => line.startsWith('amberfolio: disk skipped ')).length;
    check(
      printed === Number(claimed[1]),
      `the driver reported ${claimed[1]} skipped files and printed ${printed} ` +
        'of them - its output was cut off',
    );
  }

  check(
    overrunSaid.includes('(no room left on the disk)'),
    `an overrun disk did not say what was wrong:\n${overrunSaid.slice(0, 4000)}`,
  );
  check(
    overrunSaid.includes('code wheel.pdf (not a DOS-nameable path)'),
    'a name DOS could never have had was not reported as such:\n' +
      overrunSaid.slice(0, 4000),
  );
  check(
    /^amberfolio: disk INCOMPLETE - /m.test(overrunSaid),
    `an overrun disk was not called incomplete:\n${overrunSaid.slice(0, 4000)}`,
  );
  check(
    !overrunSaid.includes('(status 3)'),
    'a refusal is still printed as a bare status number:\n' +
      overrunSaid.slice(0, 4000),
  );

  rmSync(scratch, { recursive: true, force: true });
  console.log(
    'smoke: the headless web driver ran a disk, walked below it, listed it ' +
      'back afterwards, presented a document it did not recognize, pressed ' +
      'keys, dumped a frame and measured itself',
  );
}

// --- The driver's own parsing (M4-W1, #108) ------------------------------
//
// Pure functions, so they need no module and no process — and they are
// where the two hosts' *procedures* meet. `docs/playable.md` writes every
// key of every leg in SDL's spelling; a leg drivable there and not here
// would be parity in the machine and none in the practice. So both
// spellings resolve, through host.mjs's one scancode table and no second
// one.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const pairs = {
    KeyA: 0x1e,
    A: 0x1e,
    a: 0x1e,
    Enter: 0x1c,
    Return: 0x1c,
    ArrowUp: 0x68,
    Up: 0x68,
    Numpad5: 0x4c,
    'Keypad 5': 0x4c,
    Digit7: 0x08,
    7: 0x08,
    Escape: 0x01,
    F10: 0x44,
  };
  for (const [name, scancode] of Object.entries(pairs)) {
    check(
      keyNameToScancode(name) === scancode,
      `--press ${name} resolves to ${keyNameToScancode(name)}, expected ` +
        `0x${scancode.toString(16)}`,
    );
  }
  for (const name of ['F11', 'MetaLeft', 'Menu', '']) {
    check(
      keyNameToScancode(name) === undefined,
      `--press ${name} resolved to a scancode the 83-key board does not have`,
    );
  }

  // The command line refuses rather than guesses, and every refusal says
  // what was wrong with what it was given.
  check(parseDriveArgs([]).error !== undefined, 'the driver accepted no arguments at all');
  check(
    parseDriveArgs(['dir']).error !== undefined,
    'the driver accepted a directory with no program',
  );
  check(
    parseDriveArgs(['dir', 'P.EXE', '--press', 'A']).error !== undefined,
    'the driver accepted a --press with no frame',
  );
  check(
    parseDriveArgs(['dir', 'P.EXE', '--speed', 'pentium']).error !== undefined,
    'the driver accepted a speed preset that does not exist',
  );
  check(
    parseDriveArgs(['dir', 'P.EXE', '--dump-every', '10']).error !== undefined,
    'the driver accepted --dump-every with no --dump to share a prefix with',
  );
  check(
    parseDriveArgs(['dir', 'P.EXE', '--frames', '-3']).error !== undefined,
    'the driver accepted a negative frame budget',
  );
  check(
    parseDriveArgs(['dir', 'P.EXE', '--pull', 'cheat-kill-all']).error !== undefined,
    'the driver accepted a --pull with no frame',
  );
  const ok = parseDriveArgs([
    'dir', 'P.EXE', '--frames', '10', '--press', 'Return@4', '--seam', 'a',
    '--seam', 'b', '--pull', 'a@7', '--speed', '386', '--', 'ONE', 'TWO',
  ]);
  check(ok.error === undefined, `a good command line was refused: ${ok.error}`);
  check(
    ok.frames === 10 && ok.seams.length === 2 && ok.speed === '386',
    'the command line did not parse',
  );
  // The single leading space DOS's own command-line parsing leaves in
  // front of a tail — the same shape the SDL host hands the loader.
  check(ok.tail === ' ONE TWO', `the command tail is ${JSON.stringify(ok.tail)}`);
  check(
    ok.presses[0]?.scancode === 0x1c,
    'Return@4 did not resolve to the Enter scancode',
  );
  check(
    ok.pulls[0]?.id === 'a' && ok.pulls[0]?.frame === 7,
    `--pull a@7 parsed as ${JSON.stringify(ok.pulls[0])}`,
  );
  const numbered = parseDriveArgs([
    'dir', 'P.EXE', '--seam', 'message-pause', '--setting', 'message-pause=2500',
  ]);
  check(
    JSON.stringify(numbered.settings) === '[{"id":"message-pause","value":2500}]',
    `--setting message-pause=2500 parsed as ${JSON.stringify(numbered.settings)}`,
  );
  for (const bad of ['message-pause', '=5', 'message-pause=', 'message-pause=-1', 'message-pause=1.5']) {
    check(
      parseDriveArgs(['dir', 'P.EXE', '--setting', bad]).error !== undefined,
      `the driver accepted --setting ${bad}`,
    );
  }
  check(
    parseDriveArgs(['dir', 'P.EXE', '--replay', 'r.txt', '--setting', 'a=1']).error !== undefined,
    'the driver accepted --setting beside --replay',
  );

  // The PPM encoder, on a picture small enough to write out by hand: two
  // pixels, palette entries 1 and 0, and the P6 header both hosts agree
  // on.
  const encoded = encodePpm(
    2,
    1,
    new Uint8Array([1, 0]),
    new Uint8Array([9, 8, 7, 6, 5, 4]),
  );
  check(
    encoded.toString('latin1') ===
      `P6\n2 1\n255\n${String.fromCharCode(6, 5, 4, 9, 8, 7)}`,
    `the PPM encoder wrote ${JSON.stringify(encoded.toString('latin1'))}`,
  );

  console.log("smoke: the driver reads both hosts' key spellings and refuses the rest");
}

// --- The AudioWorklet's underrun policy (M4-A1 #106, M4-W1 #108) ---------
//
// `tests/core/machine/platform_test.cpp`'s
// `AnUnderrunHoldsTheLevelAndKeepsItsPlace` pins core's rule. This is its
// counterpart one layer out, and it exists because the two hosts had
// quietly disagreed: the worklet filled silence where core holds. The
// reconciliation (audio-worklet.mjs's own top comment) is hold across the
// seam, then fade — core's rule for as long as core's reasoning holds,
// and silence once it stops holding, because a stalled tab is not a pull
// that ran a few microseconds past the horizon.
//
// The processor is a class in a global scope a browser provides
// (`AudioWorkletGlobalScope`), so the three things that scope has and
// node does not are stubbed here. Stubbing them is the whole trick: the
// file under test is imported and run unmodified, and what is faked is
// the room it runs in, not the thing being checked.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const rate = 48000;
  globalThis.sampleRate = rate;
  globalThis.AudioWorkletProcessor = class {
    constructor() {
      this.port = { postMessage: (data) => posted.push(data), onmessage: null };
    }
  };
  const posted = [];
  let registeredAs = null;
  let Processor = null;
  globalThis.registerProcessor = (name, type) => {
    registeredAs = name;
    Processor = type;
  };

  await import('./audio-worklet.mjs');
  check(
    registeredAs === 'amberfolio-speaker',
    `the processor registered as ${JSON.stringify(registeredAs)}; app.mjs asks for` +
      ' "amberfolio-speaker"',
  );

  if (Processor !== null) {
    const processor = new Processor();
    const quantum = () => {
      const channel = new Float32Array(128);
      processor.process([], [[channel]]);
      return channel;
    };

    // One chunk of a level held high — 64 samples, half a quantum, so
    // the starvation begins inside the same call that plays them.
    processor.port.onmessage({ data: new Float32Array(64).fill(1) });
    const played = quantum();
    check(
      played.slice(0, 64).every((sample) => sample === 1),
      'the processor did not play the chunk it was posted',
    );
    // The seam: held at the level the last real sample was at, which is
    // exactly what `audio_timeline::render()` does when it runs out of
    // settled time. A step to zero here would be an edge in the output
    // that the machine never generated.
    check(
      played.slice(64).every((sample) => sample === 1),
      'the first samples of an underrun were not the held level',
    );
    check(
      posted.length === 1 && posted[0].underruns === 1,
      `the processor reported ${JSON.stringify(posted)}, expected one underrun`,
    );

    // And then it goes away. `holdSamples` is 3 ms and `rampSamples` 6,
    // so by 16 ms of starvation there is nothing left — a cone that is
    // not being driven should not be left deflected, however quiet a
    // constant deflection is.
    let sample = 1;
    let quanta = 0;
    while (sample !== 0 && quanta < 16) {
      const filled = quantum();
      check(
        filled.every((value) => value <= sample + 1e-6 && value >= 0),
        'the fade to silence was not monotonic',
      );
      sample = filled[filled.length - 1];
      quanta += 1;
    }
    check(sample === 0, `after ${quanta} quanta of starvation the output is ${sample}`);
    check(
      quanta * 128 <= Math.round(rate * 0.02),
      `the fade took ${quanta * 128} samples, which is more than 20 ms`,
    );

    // One run of starvation is one underrun, however many quanta it
    // lasted: the count is of events a listener would notice, not of
    // samples nobody generated.
    check(
      posted.length === 1,
      `a single stall reported ${posted.length} underruns`,
    );

    // And it recovers: a chunk arriving after a stall plays at once, and
    // the next stall counts as a second one.
    processor.port.onmessage({ data: new Float32Array(8).fill(-1) });
    const recovered = quantum();
    check(
      recovered[0] === -1,
      `after a stall the next chunk played as ${recovered[0]}, expected -1`,
    );
    check(
      posted.length === 2 && posted[1].underruns === 2,
      'the stall after a recovery was not counted as a second underrun',
    );
  }

  console.log(
    'smoke: the speaker worklet holds the level across a short gap and fades to silence',
  );

  // --- Volume and mute (M4-A1 remainder, #148) -------------------------
  //
  // The same room, a fresh processor, and the three claims
  // `hosts/sdl/tests/audio_gain_test.cpp` makes of the desktop host's
  // gain — asked of this one because the two are separate
  // implementations of one decision, exactly as the underrun policy
  // above is. Nothing is shared between them but the reasoning, so
  // nothing but a test on each side can say they agree.
  //
  //   1. unity does not touch a sample;
  //   2. a volume scales every sample by it, once the glide has landed;
  //   3. mute is silence — arithmetically zero, including the held
  //      level an underrun invents, which is the half only this file can
  //      check because only this side of the boundary invents one.
  if (Processor !== null) {
    const processor = new Processor();
    const quantum = () => {
      const channel = new Float32Array(128);
      processor.process([], [[channel]]);
      return channel;
    };
    /// Feed one quantum's worth of a constant level and answer what came
    /// out. A fresh chunk per call, so the queue never runs dry and what
    /// is measured is the gain and not the underrun policy.
    const playing = (level) => {
      processor.port.onmessage({ data: new Float32Array(128).fill(level) });
      return quantum();
    };
    /// The glide is six milliseconds; run it out and a little past, so
    /// what follows is the settled gain.
    const settle = (level) => {
      const quanta = Math.ceil((rate * 0.006) / 128) + 1;
      for (let i = 0; i < quanta; ++i) playing(level);
    };

    // 1. Unity. Not "close to": the same bits, which is what makes the
    // numbers in docs/hosts.md §4 numbers about this host too.
    const untouched = playing(0.125);
    check(
      untouched.every((sample) => sample === 0.125),
      'the worklet altered a sample with the volume where it starts',
    );

    // 2. A volume, once it has arrived, is a multiply and nothing else.
    processor.port.onmessage({ data: { gain: 0.5 } });
    settle(0.25);
    const halved = playing(0.25);
    check(
      halved.every((sample) => sample === 0.125),
      `at half volume a 0.25 sample came out as ${halved[0]}`,
    );

    // And the walk to it is a walk: the first quantum after a change is
    // between the two levels rather than at either, which is the click
    // this glide exists to remove.
    processor.port.onmessage({ data: { gain: 1 } });
    const walking = playing(0.25);
    check(
      walking[0] > 0.125 && walking[0] < 0.25 && walking[127] > walking[0],
      `a volume change stepped rather than glided: ${walking[0]} then ${walking[127]}`,
    );

    // 3. Mute. Every sample exactly zero, which is the value platform.h
    // reserves for silence — and the monotonic way down, so the mute is
    // not itself a click.
    processor.port.onmessage({ data: { gain: 0 } });
    let previous = 0.25;
    let quanta = 0;
    while (previous !== 0 && quanta < 16) {
      const fading = playing(0.25);
      for (const sample of fading) {
        if (sample > previous + 1e-6 || sample < 0) {
          check(false, `the mute was not a monotonic fade: ${sample} after ${previous}`);
          break;
        }
        previous = sample;
      }
      quanta += 1;
    }
    check(previous === 0, `after ${quanta} quanta of muting the output is ${previous}`);
    const silent = playing(0.25);
    check(
      silent.every((sample) => sample === 0),
      'a muted worklet handed the destination something other than zero',
    );

    // The half of it that only this host has: a stall while muted must
    // be silent too. `starvedSample()` invents the held level and the
    // fade out of it on this side of the boundary, so a gain applied
    // before the postMessage — in app.mjs, where the chunks are pulled —
    // would leave a muted player hearing the held sample. Here it does
    // not, because the multiply is where the sample is written.
    const stalled = quantum();
    check(
      stalled.every((sample) => sample === 0),
      'a muted worklet held a level through an underrun instead of silence',
    );

    // And it comes back. A gain of one restores the samples themselves,
    // not an approximation of them.
    processor.port.onmessage({ data: { gain: 1 } });
    settle(0.25);
    const restored = playing(0.25);
    check(
      restored.every((sample) => sample === 0.25),
      `unmuting gave back ${restored[0]} where the machine made 0.25`,
    );

    // A gain nobody should be able to ask for is clamped rather than
    // honoured: this host does not amplify, so the loudest thing a
    // player hears is the thing `render()` produced.
    processor.port.onmessage({ data: { gain: 4 } });
    const capped = playing(0.25);
    check(
      capped.every((sample) => sample === 0.25),
      `a gain of 4 was honoured: 0.25 came out as ${capped[0]}`,
    );
  }

  console.log('smoke: the speaker worklet mutes to silence and scales linearly');
}

// --- The dev page's pacing, on a synthetic clock (#157) ------------------
//
// The defect this pins was browser-only by construction and stayed
// invisible for exactly that reason: there is no rAF here and no display,
// so the page's run loop could not be driven at all. `pacedAdvance()` is
// the loop's one decision — where elapsed wall time says virtual time
// should be — factored out of the callback so a clock made of numbers can
// ask it.
//
// The old loop advanced one 60 Hz frame per rAF callback, and rAF fires
// at the *display's* refresh rate, so the machine ran at `refresh / 60`
// times real time: 4x on the 240 Hz monitor #157 was found on. The
// assertion that says it is fixed is the equivalence below — a hundred
// callbacks at 240 Hz and twenty-five at 60 Hz cover the same span of
// wall time, so they must advance the same virtual time.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const ticksPerSecond = 1193182;
  const oneFrame = ticksPerSecond / 60;

  // The machine's own number and not a copy of it that could drift: the
  // synthetic clock below is only meaningful in the units the PIT counts
  // in (abi.h's `af_ticks_per_second`).
  if (missing.length === 0) {
    check(
      module._af_ticks_per_second() === ticksPerSecond,
      `af_ticks_per_second() is ${module._af_ticks_per_second()}, not the ` +
        `${ticksPerSecond} this check paces against`,
    );
  }

  /// `count` callbacks at `hz`, driven exactly as the rAF callback drives
  /// it: the timestamp of one callback becomes the `since` of the next,
  /// and the answer's tick becomes the next call's `tick`.
  ///
  /// The clock is anchored by a callback at t=0 that is not one of the
  /// `count` — the real loop's first callback has nothing to measure
  /// against either — so `count` callbacks at `hz` span exactly
  /// `count / hz` seconds of wall time and the two rates below are
  /// comparing the same span.
  const runAt = (hz, count, options = {}) => {
    let tick = 0;
    let clamped = 0;
    pacedAdvance({ tick, since: null, now: 0, ticksPerSecond, ...options });
    let since = 0;
    for (let i = 0; i < count; ++i) {
      const now = ((i + 1) * 1000) / hz;
      const paced = pacedAdvance({ tick, since, now, ticksPerSecond, ...options });
      tick = paced.tick;
      since = now;
      if (paced.clamped) clamped += 1;
    }
    return { tick, clamped };
  };

  // The assertion #157 asks for. Five twelfths of a second of wall time,
  // chopped four times as finely on one display as on the other: a
  // hundred callbacks at 240 Hz and twenty-five at 60 Hz must advance the
  // same virtual time, because they cover the same wall time. Under the
  // old loop the first advanced four times the second.
  const fast = runAt(240, 100);
  const slow = runAt(60, 25);
  check(
    Math.abs(fast.tick - slow.tick) < oneFrame,
    `100 callbacks at 240 Hz advanced ${fast.tick} ticks and 25 at 60 Hz ` +
      `advanced ${slow.tick}: the display's refresh rate is still deciding ` +
      'virtual time (#157)',
  );
  check(
    Math.abs(fast.tick - ticksPerSecond * (100 / 240)) < 1,
    `100 callbacks at 240 Hz advanced ${fast.tick} ticks, not the ` +
      `${ticksPerSecond * (100 / 240)} of the wall time they spanned`,
  );
  check(
    fast.clamped === 0 && slow.clamped === 0,
    'an ordinary run hit the catch-up clamp',
  );

  // And a second of it, at every rate a person's display or a browser's
  // battery throttling might hand this loop — 30 Hz being what rAF is
  // slowed to on power saving, and the reason the clamp is not one frame.
  for (const hz of [240, 144, 120, 60, 30]) {
    const run = runAt(hz, hz);
    check(
      Math.abs(run.tick - ticksPerSecond) < 1,
      `a second of callbacks at ${hz} Hz advanced ${run.tick} ticks, not ` +
        `${ticksPerSecond}`,
    );
    check(run.clamped === 0, `${hz} Hz callbacks hit the catch-up clamp`);
  }

  // The first callback has nothing to measure against and advances
  // nothing rather than guessing; so does a clock that went backwards.
  const first = pacedAdvance({ tick: 500, since: null, now: 16.7, ticksPerSecond });
  check(
    first.tick === 500 && first.advance === 0 && !first.clamped,
    `the first callback advanced ${first.advance} ticks with nothing to measure`,
  );
  const backwards = pacedAdvance({ tick: 500, since: 100, now: 90, ticksPerSecond });
  check(
    backwards.tick === 500 && backwards.advance === 0,
    'a timestamp that went backwards advanced virtual time',
  );

  // The clamp: a backgrounded tab, a breakpoint, a laptop that slept.
  // The whole point is that the answer is the clamp and not the delta —
  // running the machine forward by a minute in one callback is the burst
  // of emulated instructions hosts/sdl/src/main.cpp's loop is written to
  // forbid.
  const stalled = pacedAdvance({ tick: 0, since: 0, now: 60000, ticksPerSecond });
  check(
    stalled.clamped && stalled.advance === MAX_CATCH_UP_SECONDS * ticksPerSecond,
    `a 60-second delta advanced ${stalled.advance / ticksPerSecond}s of virtual ` +
      `time; the clamp is ${MAX_CATCH_UP_SECONDS}s`,
  );

  // And the excess is dropped, not banked. The callback after a stall
  // advances its own delta and no more — virtual time stays behind the
  // wall, which is what the desktop host does when it declines to sleep.
  const after = pacedAdvance({
    tick: stalled.tick,
    since: 60000,
    now: 60000 + 1000 / 60,
    ticksPerSecond,
  });
  check(
    !after.clamped && Math.abs(after.advance - oneFrame) < 1,
    `the callback after a stall advanced ${after.advance} ticks instead of ` +
      `one frame's ${oneFrame}: the lost time was banked and paid back in a burst`,
  );

  // The clamp is a parameter with a default, and a caller that hands it
  // nonsense gets the default rather than a machine that never advances.
  const explicit = pacedAdvance({
    tick: 0, since: 0, now: 10000, ticksPerSecond, maxCatchUpSeconds: 0.5,
  });
  check(
    explicit.advance === 0.5 * ticksPerSecond,
    `an explicit half-second clamp advanced ${explicit.advance} ticks`,
  );
  for (const bad of [0, -1, Number.NaN, undefined]) {
    const answer = pacedAdvance({
      tick: 0, since: 0, now: 10000, ticksPerSecond, maxCatchUpSeconds: bad,
    });
    check(
      answer.advance === MAX_CATCH_UP_SECONDS * ticksPerSecond,
      `a clamp of ${bad} advanced ${answer.advance} ticks instead of the default`,
    );
  }

  // Fast-forward (#695): a rate multiplies what the wall asks for and
  // leaves the clamp where it was, so the most it is offered at is what
  // sixty callbacks a second can keep, and a slower page settles below it.
  const twice = runAt(60, 60, { rate: FAST_FORWARD_MIN });
  check(
    twice.clamped === 0 && Math.abs(twice.tick - 2 * ticksPerSecond) < 1,
    `a second at 60 Hz and twice the pace advanced ${twice.tick} ticks`,
  );
  const most = runAt(60, 60, { rate: FAST_FORWARD_MAX });
  check(
    Math.abs(most.tick - FAST_FORWARD_MAX * ticksPerSecond) < oneFrame,
    `a second at 60 Hz and ${FAST_FORWARD_MAX} times the pace advanced ${most.tick} ticks`,
  );
  const settled = runAt(30, 30, { rate: FAST_FORWARD_MAX });
  check(
    Math.abs(settled.tick - 3 * ticksPerSecond) < 1,
    `a second at 30 Hz and ${FAST_FORWARD_MAX} times the pace advanced ` +
      `${settled.tick} ticks; the clamp allows three seconds' worth`,
  );

  console.log(
    'smoke: the page paces virtual time against the wall, not against the display',
  );
}

// --- Fast-forward (#695) -------------------------------------------------
//
// `FastForward` against the rules `hosts/common/tests/fast_forward_test.cpp`
// holds its C++ twin to, and then the one that matters: a machine run
// through its callbacks is, at the same tick, the machine that was
// not.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };
  const quiet = AF_ATTENTION_NONE;

  const ahead = new FastForward();
  check(!ahead.on && ahead.factor === FAST_FORWARD_DEFAULT, 'fast-forward starts on');
  check(
    !ahead.key(true) && ahead.rate(quiet) === 1 && !ahead.key(false),
    'fast-forward took its key while it was off',
  );
  check(
    scancodeFor(FAST_FORWARD_KEY) === 0x29,
    "the key is not the machine's own while fast-forward is off",
  );

  ahead.on = true;
  check(ahead.key(true) && ahead.key(true, true), 'fast-forward let its key through');
  check(ahead.held && ahead.rate(quiet) === FAST_FORWARD_DEFAULT, 'a press did not speed the run up');
  check(ahead.key(false) && ahead.rate(quiet) > 1, 'the pace went with the key');
  check(ahead.key(true) && !ahead.held && ahead.rate(quiet) === 1, 'a second press did not stop it');
  check(ahead.key(true, true) && ahead.rate(quiet) === 1, 'a repeat started it again');
  ahead.key(false);

  ahead.key(true);
  ahead.release();
  check(
    ahead.key(true, true) && ahead.rate(quiet) > 1,
    'the page losing the keyboard, or a repeat after it, changed the pace',
  );
  ahead.key(false);
  ahead.on = false;
  ahead.on = true;
  check(ahead.rate(quiet) === 1, 'switched off and on again it was still going');
  ahead.key(true); // and still down as the switch goes off

  ahead.on = false;
  check(ahead.rate(quiet) === 1, 'the pace outlived the switch');
  check(ahead.key(false), 'the machine was given the break of a key it never had');
  check(!ahead.key(true), 'the machine was not given its key back');
  ahead.on = true;
  check(
    !ahead.key(true, true) && !ahead.key(false),
    'the machine was left holding a key it was given',
  );

  check(ahead.rate(quiet) === 1, 'switched on again it was going');
  ahead.key(true);
  ahead.key(false);
  check(ahead.rate(quiet) > 1, 'a press did not speed the run up');
  check(
    ahead.rate(AF_ATTENTION_FIGHT) === 1 && ahead.rate(AF_ATTENTION_FIGHT) === 1,
    'a fight that started was run through',
  );
  ahead.key(true);
  check(
    ahead.rate(AF_ATTENTION_FIGHT) > 1 && ahead.rate(quiet) > 1,
    'started inside a fight it did not go on for it',
  );
  check(
    ahead.rate(AF_ATTENTION_MESSAGE) === 1 && ahead.rate(quiet) > 1,
    'a held-up line did not keep its time, or stopped it',
  );

  ahead.factor = 100;
  check(ahead.factor === FAST_FORWARD_MAX, 'a factor past the bounds was kept');
  ahead.factor = 0;
  check(ahead.factor === FAST_FORWARD_MIN, 'a factor short of the bounds was kept');

  for (const nothing of [null, undefined, true, 4, 'on', [], {}, { on: 'yes', factor: 9 }]) {
    const stored = storedFastForward(nothing);
    check(
      stored.on === false && stored.factor === FAST_FORWARD_DEFAULT,
      `a record of ${JSON.stringify(nothing)} was read as a choice`,
    );
  }
  const kept = storedFastForward({ on: true, factor: 6 });
  check(kept.on && kept.factor === 6, 'a kept choice did not come back');

  if (missing.length === 0) {
    // One module to a machine (abi.h), so two of them: the embedded demo,
    // paced as the page paces it, to the same tick.
    const runDemo = async (hurry) => {
      const machine = new Machine((await loadAmberfolio()).module);
      machine.attachReferenceDevices();
      machine.reset();
      loadDemoProgram(machine);
      const pressed = new FastForward();
      pressed.on = true;
      const ticksPerSecond = machine.ticksPerSecond();
      const end = 2 * ticksPerSecond;
      let next = machine.time();
      let callbacks = 0;
      for (let now = 0; next < end; now += 1000 / 60) {
        if (hurry && (callbacks === 5 || callbacks === 20)) {
          pressed.key(true);
          pressed.key(false);
        }
        const paced = pacedAdvance({
          tick: next,
          since: callbacks === 0 ? null : now - 1000 / 60,
          now,
          ticksPerSecond,
          rate: pressed.rate(machine.attention()),
        });
        next = Math.min(paced.tick, end);
        machine.runUntil(next);
        callbacks += 1;
      }
      return { callbacks, steps: machine.steps(), state: machine.stateHash() };
    };
    const plain = await runDemo(false);
    const hurried = await runDemo(true);
    check(
      hurried.callbacks < plain.callbacks - 30,
      `the hurried run took ${hurried.callbacks} callbacks and the plain one ${plain.callbacks}`,
    );
    check(
      hurried.steps === plain.steps && hurried.state === plain.state,
      'a run with fast-forward did not end in the state of one without',
    );
  }

  console.log('smoke: fast-forward changes how long a run takes and nothing else');
}

// --- The date the page tells the machine (#320) --------------------------
//
// The machine's clock is a seed plus virtual time and never a callout
// (`machine/platform.h`), so a page that never seeds it is not a page
// with an approximate date: its machine counts from 1 January 1980, and
// the journal's listing stamps every entry with the run's own uptime.
// That is what both hosts did until #320.
//
// The seeding itself is one call in `ensureMachine()` and cannot be
// driven here — there is no DOM and no `Boot` button. What can be, and is
// where the mistakes live, is the conversion: `Date` counts months from
// zero and milliseconds where DOS counts hundredths, and the range DOS
// holds is narrower than the range a browser's clock can report. So
// `wallClockFields()` is a pure function in host.mjs and this drives it
// with dates of its own choosing.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  // Constructed from local components and read back as local fields, so
  // the assertion says nothing about the zone this runs in — which is a
  // property of the CI box and not of the code.
  const fields = wallClockFields(new Date(1991, 4, 17, 13, 5, 7, 456));
  check(fields !== null, "a date in the middle of DOS's range was refused");
  if (fields !== null) {
    check(
      fields.year === 1991 && fields.month === 5 && fields.day === 17,
      `17 May 1991 came out as ${fields.year}-${fields.month}-${fields.day}`,
    );
    check(
      fields.hour === 13 && fields.minute === 5 && fields.second === 7,
      `13:05:07 came out as ${fields.hour}:${fields.minute}:${fields.second}`,
    );
    // 456 ms is 45 hundredths and not 46: DOS's centisecond is the
    // hundredth that has *started*, the same way a clock reading 13:05
    // is not 13:06 because the minute is half over.
    check(
      fields.centisecond === 45,
      `456 ms came out as ${fields.centisecond} hundredths`,
    );
  }

  // The last millisecond of a second is still that second. A rounding
  // conversion would answer 100 here, which `wall_clock::set()` refuses —
  // and the page would leave the machine unseeded roughly once every
  // hundred visits, which is exactly the kind of defect nobody would
  // ever reproduce.
  const last = wallClockFields(new Date(2001, 0, 1, 0, 0, 0, 999));
  check(
    last !== null && last.centisecond === 99,
    `999 ms came out as ${last === null ? 'nothing' : last.centisecond} hundredths`,
  );

  // And the three a page has to be ready for. DOS's own range is
  // 1980-2099 (`wall_clock::min_year`/`max_year`), so a clock outside it
  // is refused here rather than at the ABI, where the answer would be a
  // status code and a machine still counting from 1980.
  check(
    wallClockFields(new Date(1979, 11, 31, 23, 59, 59)) === null,
    'a date before the DOS epoch was accepted',
  );
  check(
    wallClockFields(new Date(2100, 0, 1)) === null,
    "a date past DOS's last year was accepted",
  );
  check(
    wallClockFields(new Date(Number.NaN)) === null,
    'an invalid Date was accepted',
  );

  // And what the page will actually hand the machine on the day this
  // runs, which is the one case no fixed date can stand in for: a clock
  // this build cannot seed from would leave every run of it stamped with
  // its uptime, and nothing else here would notice.
  const today = wallClockFields(new Date());
  check(
    today !== null,
    "this machine's own clock is not a date the emulated DOS can hold",
  );

  console.log('smoke: the page converts a browser Date into a DOS wall clock');
}

// --- 8. The journal's ingestion, on the module that will do it (#174) ---
//
// The whole pipeline in the browser's own module: hash a document, look
// its edition up, follow each entry's offset, inflate, undo the
// predictor, crop, recognize, and keep the text. The desktop suite
// asserts the same pipeline in C++; what only this can settle is whether
// it works *here*, across the ABI, with the loop held by JavaScript —
// which is how a browser has to do it, because its OCR engine is
// asynchronous and cannot be called from C++.
//
// **The document is one this project generates.** `known_journals()` is
// empty and no real edition may ever be in this tree (CONTRIBUTING.md),
// so the artifact is the module's own synthetic PDF and the engine is the
// page's fixture — which answers only for pixels whose hash equals the
// module's *independent* expectation, so a store with its words in it is
// evidence the extraction was right rather than evidence a call was made.
{
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const {
    ingestJournal,
    journalText,
    probeDocument,
    probeEngine,
    serializeStore,
    correctJournalEntry,
    journalCitation,
    journalKind,
    journalNumber,
    currentScan,
    wordsWithin,
    readWithin,
    readPiece,
    joinPieces,
    DOUBTFUL_CONFIDENCE,
    wordCount,
    engineVersion,
    ENGINE_VERSION_FILE,
    JOURNAL_JPEG,
    keepStore,
    restoreStore,
    storedStore,
    forgetStore,
    clearStore,
    restoreSeen,
    citeAllJournal,
    storeChanged,
    clearStoreChanged,
    JOURNAL_STORE_KEY,
    readStore,
    storeProgram,
    journalStoreKey,
    journalStoreKeys,
    restoreStoreFor,
  } = await import('./journal.mjs');

  const document = probeDocument(module);
  check(document.length > 64, 'the probe document is empty');
  check(
    String.fromCharCode(...document.subarray(0, 5)) === '%PDF-',
    'the probe document is not a PDF',
  );

  const report = await ingestJournal(module, document, {
    engine: probeEngine(module),
  });
  check(report.ok, `the probe document was not ingested: ${report.trouble}`);
  check(report.entries === 4, `the probe has ${report.entries} rows, expected 4`);
  check(report.extracted === 4, `${report.extracted} of 4 rows extracted`);
  check(
    report.recognized === 4,
    `${report.recognized} of 4 rows were read; the fixture only answers for` +
      ' a scan that matches what the extraction was supposed to produce',
  );
  // The fixture reports no confidences, so the ingestion's own quality
  // list is empty rather than four unknowns (#315): "this engine does not
  // report confidence" and "the engine was not sure" are different facts,
  // and a list of zeros would say the second one loudly.
  check(
    Array.isArray(report.quality) && report.quality.length === 0,
    `the fixture engine reported ${report.quality?.length} qualities, not 0`,
  );
  check(
    report.reading && report.reading.known === false,
    'an engine that says nothing was reported as an engine that was unsure',
  );

  for (const number of [1, 2, 3]) {
    const cite = journalCitation('entry', number);
    // Entry two carries a **paragraph break** (#331), and this is that
    // blank line crossing the ABI: the reader draws one as a paragraph
    // and a single newline as a space (#316), so a store, a
    // serialization or a string hand-off that normalized whitespace
    // anywhere would take the shape of every real entry away and look
    // like nothing at all.
    const want =
      number === 2
        ? 'AMBER FOLIO PROBE\n\nENTRY 2'
        : `AMBER FOLIO PROBE ENTRY ${number}`;
    check(
      journalText(module, cite) === want,
      `entry ${number} reads ${JSON.stringify(journalText(module, cite))}`,
    );
  }

  // The fourth row is a **tale** numbered one, over entry one's own
  // rectangle (M5-E3d, #218). Two rows sharing a number is the thing
  // the kind was added to make possible, and this is it crossing the
  // ABI: a module that keyed on the number alone would have written
  // one row here and this would read nothing.
  check(
    journalText(module, journalCitation('tale', 1)) ===
      'AMBER FOLIO PROBE ENTRY 1',
    `tale 1 reads '${journalText(module, journalCitation('tale', 1))}'`,
  );
  check(
    journalKind(module._af_web_journal_entry_citation(3)) === 'tale' &&
      journalNumber(module._af_web_journal_entry_citation(3)) === 1,
    'the fourth row of the probe is not tale one',
  );

  // Entry 3 is the one this module does **not** decode (M5-E3a, #212):
  // its stream crosses to the page as its own bytes with the entry's
  // rectangle beside it, and the page's fixture only answers for the
  // exact bytes the module's own encoder wrote. That the third entry has
  // words in the store at all is the whole passthrough, end to end,
  // through the ABI — which is the one thing the C++ suite cannot say.
  check(
    module._af_web_journal_extract(2) === 0,
    'the encoded entry did not extract',
  );
  check(
    module._af_web_journal_encoding() === JOURNAL_JPEG,
    'the encoded entry did not come across as an encoded scan',
  );
  const encoded = currentScan(module);
  check(encoded !== null && encoded.kind === 'jpeg', 'no encoded scan');
  // Two pieces: the probe's encoded entry flows the way a real edition's
  // entries do (#214), so this is the multi-piece path through the ABI.
  check(
    encoded.parts.length === 2 &&
      module._af_web_journal_part_count() === 2,
    `the encoded entry came across in ${encoded.parts.length} pieces, wanted 2`,
  );
  for (const part of encoded.parts) {
    check(part.bytes.length > 32, 'an encoded piece is empty');
    check(
      part.bytes[0] === 0xff &&
        part.bytes[1] === 0xd8 &&
        part.bytes[part.bytes.length - 2] === 0xff &&
        part.bytes[part.bytes.length - 1] === 0xd9,
      'an encoded piece is not a JPEG between its own markers',
    );
    check(
      part.region.width > 0 && part.region.height > 0 && part.region.left > 0,
      'an encoded piece carries no region for the engine to apply',
    );
    check(
      module._af_web_journal_image_width(0) === 0,
      'an encoded scan should have no decoded pixels to offer',
    );
  }
  check(
    encoded.parts[0].region.top !== encoded.parts[1].region.top,
    'the two pieces are the same rectangle, so nothing was joined',
  );
  // And the one fact about a piece that is neither pixels nor a
  // rectangle (#361): whether it opens a paragraph. The probe's second
  // piece does, so a build that dropped the flag between the fact table
  // and this page would answer false twice.
  check(
    encoded.parts[0].beginsParagraph === false &&
      encoded.parts[1].beginsParagraph === true,
    'the paragraph flag did not cross the ABI with the pieces',
  );
  check(
    module._af_web_journal_part_begins_paragraph(1) === 1 &&
      module._af_web_journal_part_begins_paragraph(0) === 0 &&
      module._af_web_journal_part_begins_paragraph(9) === 0,
    'the paragraph entry point does not agree with the scan it describes',
  );

  // And the region really does filter: words outside it are not the
  // entry's, which is `journal_ocr.h`'s contract on the page's side.
  //
  // **In the pinned version's own shape**, and that is the point of it.
  // This check used to hand the filter a flat `words` array the test
  // wrote — tesseract.js 4's shape — and passed for a milestone while the
  // pinned tesseract.js 6 answered `blocks[].paragraphs[].lines[].words[]`
  // and the filter read `undefined` on every real page (#306). So the
  // shape below is the one measured off the pinned engine in a browser
  // — a word's `bbox` is `{ x0, y0, x1, y1 }`, a line is the engine's
  // own grouping — and the old shape is asserted **refused**, not empty:
  // a filter that answers '' for an answer it does not understand is the
  // bug this is here to keep out.
  const word = (text, x0, y0) => ({
    text,
    bbox: { x0, y0, x1: x0 + 10, y1: y0 + 10 },
    confidence: 90,
  });
  const region = { left: 0, top: 0, width: 64, height: 32 };
  const answer = {
    text: 'kept also\nsecond dropped\n',
    blocks: [
      {
        bbox: { x0: 0, y0: 0, x1: 300, y1: 300 },
        paragraphs: [
          {
            lines: [
              { words: [word('kept', 10, 10), word('also', 30, 10)] },
              { words: [word('second', 10, 20), word('dropped', 200, 200)] },
              { words: [word('gone', 200, 210)] },
            ],
          },
        ],
      },
    ],
  };
  const filtered = wordsWithin(answer, region);
  check(
    filtered === 'kept also\nsecond',
    `the region filter answered ${JSON.stringify(filtered)}`,
  );
  check(wordCount(answer) === 5, `the page holds ${wordCount(answer)} words, not 5`);
  let refusedFor = null;
  try {
    wordsWithin(
      { words: [word('kept', 10, 10)], text: 'kept\n' },
      region,
    );
  } catch (problem) {
    refusedFor = String(problem?.message ?? problem);
  }
  check(
    refusedFor !== null && refusedFor.includes('no blocks'),
    `an answer without blocks was not refused by name: ${refusedFor}`,
  );
  check(wordsWithin({ blocks: [] }, region) === '', 'an empty page is not empty');

  // Where the blank lines go (#331, #345). The reader honours a blank
  // line and nothing else (#316), so this is the whole of how an entry
  // reads. A new *block* breaks; inside a block the printed page decides,
  // because the engine's own paragraphs split a real column wherever it
  // had failed to read a line's first word.
  const para = (...lines) => ({ lines });
  const broken = {
    blocks: [
      {
        paragraphs: [
          para(
            { words: [word('one', 10, 2), word('two', 30, 2)] },
            { words: [word('three', 10, 8)] },
          ),
          // The engine calls this a new paragraph and it is not one: the
          // line is not indented, so nothing opens.
          para({ words: [word('four', 10, 14)] }),
        ],
      },
      // A new block is a different region of the page and does break.
      { paragraphs: [para({ words: [word('five', 10, 20)] })] },
    ],
  };
  check(
    wordsWithin(broken, region) === 'one two\nthree\nfour\n\nfive',
    `the paragraphs came out as ${JSON.stringify(wordsWithin(broken, region))}`,
  );

  // And an indent that *is* one: a heading at the margin, ended, with an
  // indented line under it. The desktop's filter carries the identical
  // rule and `tsv_words.h` argues for it.
  const indented = {
    blocks: [
      {
        paragraphs: [
          para(
            { words: [word('heading.', 10, 2)] },
            { words: [word('indented', 22, 8)] },
            { words: [word('flush', 10, 14)] },
          ),
        ],
      },
    ],
  };
  check(
    wordsWithin(indented, region) === 'heading.\n\nindented\nflush',
    `the indent came out as ${JSON.stringify(wordsWithin(indented, region))}`,
  );

  // And the two ways to get it wrong, both of which produce a *wrong*
  // break rather than a missing one. A break falls only between two lines
  // that both kept something: a rectangle that clips a block gains none
  // at the crop, so the fragment joins to the next one with the single
  // newline `recognize` writes, and a page whose first blocks fell
  // outside does not open on a blank line either.
  const clipped = {
    blocks: [
      { paragraphs: [para({ words: [word('outside', 200, 200)] })] },
      { paragraphs: [para({ words: [word('kept', 10, 2)] })] },
      // Clipped: nothing of this block is inside the rectangle, so it
      // neither earns a break nor swallows one.
      { paragraphs: [para({ words: [word('past', 200, 210)] })] },
    ],
  };
  check(
    wordsWithin(clipped, region) === 'kept',
    `a clipped page answered ${JSON.stringify(wordsWithin(clipped, region))}`,
  );

  // And what the engine thought of the words it kept (#315), which the
  // filter was parsing past and throwing away. Two claims: the summary is
  // over the words the *rectangle* kept and never the whole page — on an
  // encoded scan most of the page is a different entry, and a confidence
  // averaged over those would be a number about somebody else's page —
  // and a null rectangle keeps everything, which is the decoded path,
  // where the image already is the entry.
  const unsure = {
    text: 'sure unsure\n',
    blocks: [
      {
        paragraphs: [
          {
            lines: [
              {
                words: [
                  word('sure', 10, 10),
                  { ...word('unsure', 30, 10), confidence: 20 },
                  { ...word('elsewhere', 200, 200), confidence: 10 },
                ],
              },
            ],
          },
        ],
      },
    ],
  };
  const kept = readWithin(unsure, region);
  check(kept.text === 'sure unsure', `the reading answered ${JSON.stringify(kept.text)}`);
  check(kept.quality.known, 'the engine said nothing about words it gave numbers for');
  check(kept.quality.words === 2, `${kept.quality.words} words counted, not 2`);
  check(
    kept.quality.doubtful === 1,
    `${kept.quality.doubtful} doubtful, not 1 - the threshold is ${DOUBTFUL_CONFIDENCE}`,
  );
  check(
    Math.abs(kept.quality.confidence - 55) < 1e-9,
    `the mean confidence is ${kept.quality.confidence}, not 55 -` +
      " the word outside the rectangle was counted, so it is somebody else's",
  );
  const everything = readWithin(unsure, null);
  check(
    everything.quality.words === 3 && everything.text === 'sure unsure elsewhere',
    'a null rectangle did not keep the whole page',
  );
  // A word the engine gave no number for is text this page has no opinion
  // about — not a zero, which would say it was sure the word was wrong.
  const silent = {
    blocks: [{ paragraphs: [{ lines: [{ words: [{ text: 'x', bbox: { x0: 1, y0: 1, x1: 2, y1: 2 } }] }] }] }],
  };
  const quiet = readWithin(silent, region);
  check(
    quiet.text === 'x' && !quiet.quality.known && quiet.quality.words === 0,
    'a word with no confidence became an opinion',
  );

  // A piece the page's reading kept nothing of is read again on its own
  // (#585): an engine segmenting a whole spread can call a heading part
  // of the drawing under it and read nothing there. The second reading
  // is asked for only then, and is filtered to the same rectangle.
  let asked = 0;
  const alone = async () => {
    ++asked;
    return {
      blocks: [
        {
          paragraphs: [
            para({ words: [word('heading', 10, 10), word('beside', 200, 10)] }),
          ],
        },
      ],
    };
  };
  const readAlready = await readPiece(answer, region, alone);
  check(
    readAlready.text === 'kept also\nsecond' && !readAlready.again && asked === 0,
    'a piece the page reading kept words of was read a second time',
  );
  const readAgain = await readPiece(clipped, { left: 100, top: 0, width: 50, height: 50 }, alone);
  check(
    readAgain.text === '' && readAgain.again && asked === 1,
    'a second reading kept words outside the rectangle it was asked about',
  );
  const missed = {
    blocks: [{ paragraphs: [para({ words: [word('elsewhere', 200, 200)] })] }],
  };
  const found = await readPiece(missed, region, alone);
  check(
    found.text === 'heading' && found.again && found.quality.words === 1 && asked === 2,
    `a piece the page reading missed read ${JSON.stringify(found.text)} on its own`,
  );
  const unasked = await readPiece(missed, region, null);
  check(
    unasked.text === '' && !unasked.again,
    'a piece with no second reading to ask for invented one',
  );

  // How the pieces of one entry are joined (#331, #361), which is the
  // half of a reading that is not the engine's: the desktop's
  // `journal_join_piece` and this have to answer the same page the
  // same way, and neither host has an engine in CI to ask.
  check(
    joinPieces([
      { text: 'the sentence runs', opens: false },
      { text: 'on to here', opens: false },
    ]) === 'the sentence runs\non to here',
    'a fragment boundary stopped being a continuation',
  );
  check(
    joinPieces([
      { text: 'one thought ends.', opens: false },
      { text: 'Another begins.', opens: true },
    ]) === 'one thought ends.\n\nAnother begins.',
    'a boundary the fact table called a paragraph break came out as one line',
  );
  check(
    joinPieces([{ text: 'alone', opens: true }]) === 'alone',
    'a reading opened on a blank line, with nothing before it to break from',
  );

  // The engine's *name*, which was the other half of what the first real
  // sitting found: the UMD bundle exports no version, so the store's
  // engine line read `tesseract.js (unversioned)` (#306). It reads the
  // `version.txt` that `scripts/fetch-ocr-engine.py` leaves beside the
  // engine instead, and the fetch is injectable so that this needs
  // neither a browser nor the 32 MB the engine weighs.
  const served = (body, ok = true) => async () => ({
    ok,
    status: ok ? 200 : 404,
    text: async () => body,
  });
  const unrecorded = `(version unrecorded - no ${ENGINE_VERSION_FILE} beside it)`;
  check(
    (await engineVersion('v', served('6.0.1\n'))) === '6.0.1',
    'the pinned version beside the engine did not become its name',
  );
  check(
    (await engineVersion('v', served('', false))) === unrecorded,
    'a missing version.txt did not say so',
  );
  check(
    (await engineVersion('v', served('<!doctype html><title>dev server</title>'))) ===
      unrecorded,
    'a server that answers every path with its index page named the engine after it',
  );
  check(
    (await engineVersion('v', () => {
      throw new Error('offline');
    })) === unrecorded,
    'a fetch that threw did not fall back to the unrecorded name',
  );

  // An engine that throws puts its own sentence in the report, on the
  // entry it happened on, and the ingestion carries on — the desktop's
  // loop does the same past `engine_failed`. Before #306 the throw took
  // the whole ingestion down and an empty answer said only "did not read
  // it", which is what a real journal came back with.
  const said = 'the worker could not fetch its core (a made-up reason)';
  let calls = 0;
  const thrown = await ingestJournal(module, document, {
    engine: {
      name: 'a fixture that throws',
      recognize() {
        ++calls;
        throw new Error(said);
      },
    },
  });
  check(thrown.ok, 'an engine that throws took the ingestion down');
  check(calls === 4, `the loop stopped after ${calls} of 4 rows`);
  check(thrown.recognized === 0, 'a throw was counted as a recognition');
  check(
    thrown.firstTrouble?.what === said,
    `the report says ${JSON.stringify(thrown.firstTrouble?.what)}, not the engine's own words`,
  );
  check(
    journalKind(thrown.firstTrouble?.citation) === 'entry' &&
      journalNumber(thrown.firstTrouble?.citation) === 1,
    'the trouble is not on the first row',
  );
  // Back to a store the checks below expect.
  const restoredReport = await ingestJournal(module, document, {
    engine: probeEngine(module),
  });
  check(restoredReport.recognized === 4, 'the probe engine did not read all four rows again');
  check(report.store.fingerprint.length === 64, 'the store has no fingerprint');

  // A correction is what a reader shows, and it survives the next
  // ingestion — #174's one behavioural requirement of the store, checked
  // through the ABI rather than only in C++.
  module._af_web_journal_probe(1);
  const corrected = 'A PERSON WROTE THIS';
  correctJournalEntry(module, journalCitation('entry', 1), corrected);
  check(
    journalText(module, journalCitation('entry', 1)) === corrected,
    'the correction did not take',
  );
  check(
    journalText(module, journalCitation('tale', 1)) !== corrected,
    'correcting entry one changed tale one, which is the same number',
  );

  const again = await ingestJournal(module, document, {
    engine: probeEngine(module),
  });
  check(again.ok, 'the second ingestion failed');
  check(
    journalText(module, journalCitation('entry', 1)) === corrected,
    'a re-ingestion overwrote a correction',
  );
  check(
    again.store.corrections === 1,
    `the store reports ${again.store.corrections} corrections after one`,
  );

  // --- The entries that are pictures (#345) ------------------------------
  //
  // A browser made none of these until the decoder moved into the library
  // both hosts link: a drawing has no words in it, so there is no OCR
  // engine to hand a `/DCTDecode` page to, and what a player got was an
  // entry's caption with the map missing under it. The probe has two
  // pictures on purpose and they arrive by different routes -- one off a
  // page this module inflates, one off a page it decodes -- so a wasm
  // build that could only do the first fails here.
  check(
    again.art === 2 && again.pictures === 2,
    `the ingestion reports ${again.pictures} of ${again.art} pictures, not 2 of 2`,
  );
  check(
    again.store.pictures === 2,
    `the store holds ${again.store.pictures} pictures, not two`,
  );
  check(
    module._af_web_journal_art_count(0) === 1,
    'the fact table does not say the probe entry one has a picture',
  );

  const text = serializeStore(module);
  check(
    text.startsWith('amberfolio-journal 5\n'),
    'the serialized store does not start with its own header',
  );
  check(
    text.includes('scanned entry 1 ') && text.includes('scanned tale 1 '),
    'the store did not keep entry one and tale one apart',
  );
  check(
    text.includes(corrected),
    'the serialized store does not carry the correction',
  );
  check(
    (text.match(/^picture /gm) ?? []).length === 2,
    'the serialized store does not carry the two pictures',
  );

  // --- Kept between visits (M5-E3f) --------------------------------------
  //
  // The drawer is a fake one: `localStorage` is a browser's and this runs
  // under node, and the page's own functions take the storage rather than
  // reaching for the global precisely so that this can be checked at all.
  // What it settles is the round trip — a store out, the tab's copy gone,
  // the same store back with the correction still in it — which is the
  // whole of "you do not have to OCR your journal again".
  const drawer = new Map();
  const storage = {
    getItem: (key) => (drawer.has(key) ? drawer.get(key) : null),
    setItem: (key, value) => drawer.set(key, String(value)),
    removeItem: (key) => drawer.delete(key),
  };

  const put = keepStore(module, { storage });
  check(put.kept, `the store was not kept: ${put.why}`);
  check(
    storedStore({ storage }) === text,
    'what went into the drawer is not what the module serialized',
  );

  // The tab's copy gone. This is the half of a reset that a reload would
  // otherwise be needed for, and it is also what makes the restore below
  // evidence rather than a no-op.
  clearStore(module);
  check(
    module._af_web_journal_store_size() === 0,
    'clearing the store left entries in it',
  );
  check(
    journalText(module, journalCitation('entry', 1)) === '',
    'a cleared store still answers for entry one',
  );

  const back = restoreStore(module, { storage });
  check(back.restored, `the kept store did not come back: ${back.why}`);
  check(
    back.entries === 4 && back.corrections === 1,
    `the restored store has ${back.entries} entries and` +
      ` ${back.corrections} corrections, wanted 4 and 1`,
  );
  check(
    journalText(module, journalCitation('entry', 1)) === corrected,
    'a correction did not survive the drawer',
  );
  check(
    journalText(module, journalCitation('tale', 1)) === 'AMBER FOLIO PROBE ENTRY 1',
    'the restored store lost the row that shares a number with entry one',
  );
  check(back.fingerprint.length === 64, 'the restored store has no fingerprint');

  // A restore never lands on top of a store that is already there — the
  // guard that keeps a page's load-time restore from overwriting an
  // ingestion. Ordinary, so it carries no complaint.
  const overwrite = restoreStore(module, { storage });
  check(
    !overwrite.restored && overwrite.why === null,
    'a restore overwrote a store that was already loaded',
  );

  // A drawer with something else in it: a reason, and the bytes left
  // exactly where they were. A build that cannot read a player's
  // corrections has no business being the thing that deletes them.
  const rubbish = 'this is not a journal store';
  const strangeDrawer = new Map([[JOURNAL_STORE_KEY, rubbish]]);
  const strange = {
    getItem: (key) => (strangeDrawer.has(key) ? strangeDrawer.get(key) : null),
    setItem: (key, value) => strangeDrawer.set(key, String(value)),
    removeItem: (key) => strangeDrawer.delete(key),
  };
  clearStore(module);
  const refused = restoreStore(module, { storage: strange });
  check(!refused.restored, 'a drawer full of rubbish was read as a store');
  check(
    (refused.why ?? '').includes('could not be read back'),
    `an unreadable store was reported as '${refused.why}'`,
  );
  check(
    strange.getItem(JOURNAL_STORE_KEY) === rubbish,
    'a store this build could not read was deleted rather than reported',
  );

  // --- The read log survives a reload (STO-4, #237) --------------------
  //
  // A store holds two things and only one of them used to arrive. The
  // text reaches the reader through the host-service pointer; the log —
  // what the game has cited and which of it this player has opened —
  // lives in the machine, and nothing was putting it there. So a
  // terminal restored a player's `*` marks across runs and a browser
  // silently did not.
  //
  // What can be checked from here is the door: that it exists, that it
  // refuses a machine it was not given, and that it takes one. The
  // ordering it has to get right — the store's log is newest first and
  // `note_seen` puts each row on the front — is held down where it can
  // be seen, in `hosts/common/tests/journal_store_test.cpp`'s
  // `JournalLogRestore` cases, because the machine's own log is not
  // readable across the ABI.
  check(
    restoreSeen(module, 0) === AF_NO_MACHINE,
    'restoring a read log into no machine was not refused',
  );
  {
    const box = new Machine(module);
    check(box.attachReferenceDevices() === AF_OK, 'attaching for the read log failed');
    check(
      restoreSeen(module, box.handle) === AF_OK,
      'a read log could not be restored into a machine',
    );
    // Twice is harmless: a page that reloads its store and then restores
    // again must not hand the reader two of every row.
    check(
      restoreSeen(module, box.handle) === AF_OK,
      'restoring a read log twice was refused',
    );

    // --- The cheat that cites everything (#301) ------------------------
    //
    // The store is empty here (the rubbish drawer above cleared it), and
    // an empty store cites nothing and touches nothing — the reader's own
    // "no journal" is the answer for that player. Then the kept store is
    // brought back — the probe's four rows, entries 1, 2 and 3 and the
    // tale numbered one, nothing cited — and citing them all puts four
    // rows on the machine's log and, through the store's own `set_seen`,
    // four `seen` lines into the store, Entry 1 first. The ordering is
    // held down in C++ (`JournalCiteAll` in
    // `hosts/common/tests/journal_store_test.cpp`); what is checked here
    // is the door: that it answers four, twice, and that it leaves the
    // text's flag alone. The store is emptied again at the end, because
    // the checks below expect it empty.
    check(
      citeAllJournal(module, 0) === 0,
      'citing into no machine claimed to have cited something',
    );
    clearStoreChanged(module);
    check(
      citeAllJournal(module, box.handle) === 0 && !storeChanged(module),
      'citing an empty store claimed to have cited something, or raised the flag',
    );
    check(
      restoreStore(module, { storage }).restored,
      'the kept store did not come back for the cite',
    );
    clearStoreChanged(module);
    const cited = citeAllJournal(module, box.handle);
    check(cited === 4, `citing the probe's store cited ${cited} rows, expected 4`);
    check(
      !storeChanged(module),
      'citing raised the *text* flag, so a page would rewrite a transcription',
    );

    // Where the rows actually landed since #351: the read log, which is a
    // fact about a playthrough and goes beside a slot the program saves;
    // the text beside it is a fact about the player's document. The
    // store's own serialization no longer carries a word of it. The row
    // order and the fields are held down in C++ (`JournalCiteAll`,
    // `JournalStore` in `hosts/common/tests/journal_store_test.cpp`),
    // because the log is not readable across this ABI.
    check(
      !serializeStore(module).includes('\nseen '),
      'the store still carries the read log in its own file',
    );
    check(
      citeAllJournal(module, box.handle) === 4,
      'citing everything twice cited a different number of rows',
    );

    clearStore(module);
    box.destroy();
  }

  // An empty store is not written, and that is not a failure: a page that
  // ingested nothing has nothing to keep.
  const untouched = new Map();
  const nothingYet = {
    getItem: () => null,
    setItem: (key, value) => untouched.set(key, value),
    removeItem: (key) => untouched.delete(key),
  };
  const nothing = keepStore(module, { storage: nothingYet });
  check(
    !nothing.kept && nothing.why === null && untouched.size === 0,
    'an empty store was written to the drawer',
  );

  // And a browser that keeps nothing is a sentence rather than a throw,
  // which is what a private window or blocked site data looks like.
  check(
    keepStore(module, { storage: null }).why !== null,
    'keeping a store with nowhere to put it did not say so',
  );
  check(
    restoreStore(module, { storage: null }).restored === false,
    'a restore from nowhere claimed to have restored something',
  );

  // Forget: the drawer emptied, and saying whether there was anything in
  // it. Twice, because the second time there is not.
  restoreStore(module, { storage });
  const gone = forgetStore({ storage });
  check(gone.forgotten, 'forgetting a kept store said there was none');
  check(storedStore({ storage }) === null, 'a forgotten store is still there');
  check(
    !forgetStore({ storage }).forgotten,
    'forgetting nothing claimed to have forgotten something',
  );
  clearStore(module);
  check(
    restoreStore(module, { storage }).restored === false,
    'a forgotten store came back',
  );

  // --- A record for each game (#584) ------------------------------------
  //
  // One record for both games had one game's entry answer the other's
  // citation: the game cites by section and number and each game numbers
  // its own journal. So a store is kept under the program it is the
  // journal of, and the running program's is what a boot puts in the
  // module.
  //
  // The two stores are this file's own words. Their edition lines are the
  // fingerprints of the two Steam journals, which is a fact about a file
  // and carries none of it; the programs are the two images' own.
  {
    const POOL = 'd825df2b174675c9088ba1489488bdeebe66ad2a22943f17d3a198e60b6a07bd';
    const CURSE = '42fcefd6785679568b00bc1fb5b1d81ac2773416be4a35e0363920ddf6b78acd';
    const storeOf = (edition, words) =>
      'amberfolio-journal 5\n' +
      `edition ${edition}\n` +
      'engine hand\n' +
      `scanned entry 12 ${new TextEncoder().encode(words).length}\n` +
      `${words}\n`;
    const poolStore = storeOf(
      'a31368c35c527ce3f760ffac0596ab96254c79b22f7e89be219c6238954ac1ee',
      'the first game, entry twelve',
    );
    const curseStore = storeOf(
      '68bd9d4734a232a0a18c44510985e61a489adc17693ecdfb411c6cd2dfec8031',
      'the second game, entry twelve',
    );
    const twelve = journalCitation('entry', 12);

    const games = new Map();
    const gameStorage = {
      getItem: (key) => (games.has(key) ? games.get(key) : null),
      setItem: (key, value) => games.set(key, String(value)),
      removeItem: (key) => games.delete(key),
      keys: () => [...games.keys()],
    };

    clearStore(module);
    check(storeProgram(module) === '', 'an empty store named a program');
    check(readStore(module, poolStore) === 0, 'the first store was not read');
    check(
      storeProgram(module) === POOL,
      `the first store is the journal of ${storeProgram(module)}`,
    );
    check(
      keepStore(module, { storage: gameStorage }).kept &&
        games.has(journalStoreKey(POOL)) &&
        !games.has(JOURNAL_STORE_KEY),
      'a game\'s store was not kept under that game\'s own key',
    );

    // The other game boots. Its record is not there yet, and the store
    // in the module is not its journal: out it goes.
    const none = restoreStoreFor(module, CURSE, { storage: gameStorage });
    check(
      none.changed && !none.restored && module._af_web_journal_store_size() === 0,
      'the first game\'s journal stayed in the module for the second game',
    );

    // Its own journal read, and kept beside the first.
    check(readStore(module, curseStore) === 0, 'the second store was not read');
    check(storeProgram(module) === CURSE, 'the second store named the wrong program');
    keepStore(module, { storage: gameStorage });
    check(
      games.has(journalStoreKey(POOL)) && games.has(journalStoreKey(CURSE)),
      'keeping the second game\'s journal lost the first\'s',
    );
    check(
      journalStoreKeys(gameStorage).length === 2,
      'the drawer does not say it holds two journals',
    );

    // Back and forth with nothing read again, which is the point.
    const first = restoreStoreFor(module, POOL, { storage: gameStorage });
    check(
      first.changed && first.restored && storeProgram(module) === POOL,
      'booting the first game did not put its journal in the module',
    );
    check(
      journalText(module, twelve) === 'the first game, entry twelve',
      'the first game reads the wrong entry twelve',
    );
    const second = restoreStoreFor(module, CURSE, { storage: gameStorage });
    check(
      second.changed && second.restored && storeProgram(module) === CURSE,
      'booting the second game did not put its journal in the module',
    );
    check(
      journalText(module, twelve) === 'the second game, entry twelve',
      'the second game reads the wrong entry twelve',
    );
    const again = restoreStoreFor(module, CURSE, { storage: gameStorage });
    check(
      !again.changed && !again.restored,
      'a store that is already the running game\'s was read in again',
    );

    // The one record from before, which is whichever game's its edition
    // says: taken by that game, kept under its key, left where it was,
    // and never read for the other.
    const before = new Map([[JOURNAL_STORE_KEY, poolStore]]);
    const beforeStorage = {
      getItem: (key) => (before.has(key) ? before.get(key) : null),
      setItem: (key, value) => before.set(key, String(value)),
      removeItem: (key) => before.delete(key),
      keys: () => [...before.keys()],
    };
    clearStore(module);
    const notTheirs = restoreStoreFor(module, CURSE, { storage: beforeStorage });
    check(
      !notTheirs.restored &&
        module._af_web_journal_store_size() === 0 &&
        before.size === 1,
      'the record from before was read for the other game',
    );
    const theirs = restoreStoreFor(module, POOL, { storage: beforeStorage });
    check(
      theirs.restored &&
        theirs.changed &&
        before.get(journalStoreKey(POOL)) !== undefined &&
        before.get(JOURNAL_STORE_KEY) === poolStore,
      'the record from before was not taken by the game it is the journal of',
    );

    // A store of no program (the probe's, one written by hand) is left
    // where a page put it, whichever game boots.
    clearStore(module);
    check(
      readStore(module, storeOf('0'.repeat(64), 'nobody\'s')) === 0,
      'a store of no known edition was not read',
    );
    const nobodys = restoreStoreFor(module, POOL, { storage: gameStorage });
    check(
      !nobodys.changed && journalText(module, twelve) === 'nobody\'s',
      'a store of no program was taken out of the module at a boot',
    );

    // And forgetting forgets every game's.
    check(
      forgetStore({ storage: gameStorage }).forgotten && games.size === 0,
      'forgetting left a game\'s journal in the drawer',
    );
    clearStore(module);
    clearStoreChanged(module);
  }

  // --- The store on the facade, and its flag (M5-C1, #229) -------------
  //
  // Five methods on `Machine`, so a save layer built on the facade never
  // has to import this file and reach past it for the one thing that was
  // not behind it. They delegate — `journal.mjs` stays the
  // implementation — and what is checked here is the door, not the
  // store, which `hosts/common/tests/journal_store_test.cpp` holds down.
  //
  // The store is empty at this point (the forget above cleared it), and
  // this block leaves it holding `text` again; nothing below reads it.
  {
    const box = new Machine(module);
    check(
      box.attachReferenceDevices() === AF_OK,
      'attaching for the store facade failed',
    );

    check(
      box.journalStoreRead(text) === 0,
      'the facade could not read a store back in',
    );
    // The one write that raises nothing: those bytes came from the
    // caller, which therefore already holds them. Without this rule a
    // page would write back, on every load, the store it had just read.
    check(
      !box.journalStoreChanged(),
      'reading a store in raised the changed flag',
    );
    check(
      box.journalStoreWrite() === text,
      'what the facade wrote out is not what went in',
    );

    const stats = box.journalStoreStats();
    check(
      stats.size === 4 && stats.recognized === 4 && stats.corrections === 1,
      `the facade reports ${JSON.stringify(stats)}, wanted 4/4/1`,
    );
    check(
      stats.fingerprint.length === 64,
      'the facade reported a store with no fingerprint',
    );

    // A correction raises it, reading it does not lower it, and only the
    // caller does — the whole of #229's second half.
    correctJournalEntry(
      module,
      journalCitation('entry', 2),
      'fixed through the facade',
    );
    check(
      box.journalStoreChanged(),
      'a correction did not raise the changed flag',
    );
    check(
      box.journalStoreChanged(),
      'reading the changed flag lowered it',
    );
    box.journalStoreClearChanged();
    check(
      !box.journalStoreChanged(),
      'clearing the changed flag did not lower it',
    );
    check(
      box.journalStoreStats().corrections === 2,
      'the correction made through the facade is not in the store',
    );

    box.destroy();
  }

  // --- The read log on the facade too (#288) ---------------------------
  //
  // `journalStoreRead()` puts a kept store's *text* back through
  // `Machine`; the log used to go back through this file's module-level
  // `restoreSeen(module, handle)`, which wanted `machine.handle` -- a
  // field documented nowhere. A consumer that used only the facade lost
  // every `*` in the reader's log on reload. `journalSeenRestore()` is
  // that second half, delegating to the same export.
  //
  // The machine's own log is not readable across this ABI, so the way to
  // see that a row landed *in the machine* is to put it back out again:
  // `cite_all_journal()` ends with `store.set_seen(into.seen())`, so the
  // store's log after a cite is the machine's log, and `note_seen`'s
  // move-up rule keeps a row's read flag. A row restored as read is
  // therefore still read after a cite, and one that never reached the
  // machine is not -- which is the whole difference between the two
  // machines below.
  {
    // A version 4 store: the format that still carried its log, which is
    // exactly what a page kept from an older build hands back. Two
    // entries so the ordering shows, and the log holds the first of
    // them, read.
    const kept =
      'amberfolio-journal 4\n' +
      'edition a journal this project made up\n' +
      'engine none\n' +
      'scanned entry 1 5\nfirst\n' +
      'scanned entry 2 6\nsecond\n' +
      'seen entry 1 9 6 21 53 1\n';

    // Without the restore: the machine's log starts empty, and citing
    // everything files both entries. Which rows come back read, and in
    // what order, is `restore_journal_log`'s and is held down in C++
    // (`hosts/common/tests/journal_store_test.cpp`): the log is not
    // readable across this ABI, so what is checked here is the facade.
    const cold = new Machine(module);
    check(
      cold.attachReferenceDevices() === AF_OK,
      'attaching for the read log facade failed',
    );
    clearStore(module);
    check(cold.journalStoreRead(kept) === 0, 'a version 4 store was refused');
    check(
      citeAllJournal(module, cold.handle) === 2,
      'citing the kept store cited the wrong number of rows',
    );
    cold.destroy();

    // With it, through the facade and nothing else.
    const warm = new Machine(module);
    check(
      warm.attachReferenceDevices() === AF_OK,
      'attaching for the read log facade failed',
    );
    clearStore(module);
    check(
      warm.journalStoreRead(kept) === 0,
      'a version 4 store was refused by the facade',
    );
    check(
      warm.journalSeenRestore() === AF_OK,
      'the facade would not restore a read log',
    );
    // Twice is harmless, which is what lets a page call it after every
    // restore without counting.
    check(
      warm.journalSeenRestore() === AF_OK,
      'restoring a read log twice through the facade was refused',
    );
    check(
      citeAllJournal(module, warm.handle) === 2,
      'citing after a restore cited the wrong number of rows',
    );
    warm.destroy();
    clearStore(module);
  }

  // And the shipped table knows nothing about a document this project
  // made up, which is the state every *real* journal is in too until
  // somebody fingerprints one.
  module._af_web_journal_probe(0);
  const stranger = await ingestJournal(module, document, { engine: null });
  check(!stranger.ok, 'the shipped table recognized the synthetic probe');
  check(
    stranger.fingerprint.length === 64,
    'an unrecognized document came back without its fingerprint',
  );
  check(
    (stranger.trouble ?? '').includes('not a journal edition this build knows'),
    `an unrecognized document was reported as '${stranger.trouble}'`,
  );

  // --- An edition typeset as text (#398) --------------------------------
  //
  // Read inside the module with no engine at all: the loader handed in is
  // one that fails the check if anything calls it, because the whole
  // point for a page is that nothing is fetched. The two items' words are
  // the text probe's own invention (hosts/common/src/journal_text_probe.cpp)
  // and the module checks each against the edition table's digest, so a
  // store with them in it is the route read exactly, across the ABI.
  {
    const { textProbeDocument, TEXT_ENGINE } = await import('./journal.mjs');
    const text = textProbeDocument(module);
    let asked = false;
    const read = await ingestJournal(module, text, {
      loadEngine: async () => {
        asked = true;
        return { engine: null, why: 'nobody should have asked' };
      },
    });
    check(read.ok, `the text probe was not ingested: ${read.trouble}`);
    check(!asked, 'an engine was loaded for an edition typeset as text');
    check(read.ownText === true, 'the text probe was not read as text');
    check(
      read.entries === 2 && read.extracted === 2 && read.recognized === 2,
      `the text probe read ${read.recognized} of ${read.entries}` +
        ` (${read.firstTrouble?.what ?? 'no trouble named'})`,
    );
    check(
      read.art === 1 && read.pictures === 1,
      `the text probe made ${read.pictures} of ${read.art} pictures`,
    );
    check(read.engine === TEXT_ENGINE, `the engine is '${read.engine}'`);
    const entry = journalText(module, journalCitation('entry', 1));
    check(
      entry ===
        'Entry 1:\n\nThe amber lamp burns low over the folio, and its keeper' +
          ' writes by night. A self-taught scribe, she keeps no calendar.' +
          '\n\n\u201CTwo lamps,\u201D she says (softly).',
      `the text probe's entry reads ${JSON.stringify(entry)}`,
    );
    check(
      journalText(module, journalCitation('tale', 1)) ===
        'Tale 1: A folio of amber pages sings when opened.',
      "the text probe's tale does not read as written",
    );
    check(
      serializeStore(module).includes(`engine ${TEXT_ENGINE}\n`),
      "the text probe's store does not say how it was read",
    );
    clearStore(module);
    module._af_web_journal_probe(0);
  }

  console.log(
    'smoke: a synthetic journal edition ingested through the ABI, four rows' +
      ' read including two that share a number, a correction kept across a' +
      ' re-ingestion, and the whole store out to a browser drawer and back;' +
      ' and a synthetic edition typeset as text read with no engine at all',
  );
}

// --- The mouse (#683), in its own file (#682) ------------------------------

if (missing.length === 0) checkMouse({ module, sessions, spinner, problems });
if (missing.length === 0) checkTreatAs({ sessions, problems });

if (problems.length > 0) {
  for (const problem of problems) console.error(`smoke: FAIL: ${problem}`);
  process.exit(1);
}

console.log('smoke: OK');
