// SPDX-License-Identifier: AGPL-3.0-only
//
// The picture a page shows (#718, #719, docs/hosts.md §16), run by
// `smoke.mjs` as one of its sections and kept in its own file (#682).
//
//   1. **The calls**, over the demo program: with neither seam on the
//      picture is the frame, in the frame's own place, and with one on it
//      is another picture while the frame stays 320 wide and where it was;
//      and what a page puts on its canvas is that picture (picture.mjs),
//      as wide as the page asked for (#724).
//   2. **The pointer**: a place over the picture is a pixel of the frame.
//   3. **Who has them on**: toggle-panel.mjs's rule for a player who never
//      said, the record that remembers one turned off, and the row the
//      panel shows. `hosts/sdl/tests/seam_host_test.cpp` and
//      `launch_config_test.cpp` say the same of the desktop host.
//   4. **The driver**: `PREFIX.shown.ppm` beside `PREFIX.ppm`, and no such
//      file from a run with no seam about the picture on.
//
// The seams are facts about one of the games, so the demo program is loaded
// as that one (`--treat-as`'s door): what is checked is the door and not
// what the picture is of.

import { spawnSync } from 'node:child_process';
import { existsSync, mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

import {
  AF_OK,
  AF_SEAM_OFF,
  AF_SEAM_UNAVAILABLE,
  Machine,
  movePointerOver,
  PointerFeed,
} from './host.mjs';
import { SEAMS_OFF_SETTING } from './persist.mjs';
import { pictureBox, shownPicture } from './picture.mjs';
import {
  applyStoredSeams,
  panelRows,
  seamsOffToStore,
  seamsToStore,
  startingSeams,
  storedSeams,
} from './toggle-panel.mjs';

const WIDE = 424;
const TALL = 200;

const same = (got, wanted) => JSON.stringify(got) === JSON.stringify(wanted);

/// A machine with `spinner` in it, loaded as the edition `word` names, or as
/// what it is when there is no word.
function loaded(module, spinner, word, check) {
  const machine = new Machine(module);
  check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
  machine.reset();
  check(machine.vfsPut('SPIN.EXE', spinner) === AF_OK, 'putting SPIN.EXE failed');
  const status =
    word === null
      ? machine.loadFromVfs('SPIN.EXE', '')
      : machine.loadFromVfsAs('SPIN.EXE', word, '');
  check(status === AF_OK, `loading SPIN.EXE as ${word} failed`);
  return machine;
}

function checkPlain(module, spinner, check) {
  const machine = loaded(module, spinner, null, check);
  check(machine.composePicture(), 'the first picture is not new');
  check(!machine.composePicture(), 'the same picture is new twice');
  check(
    machine.pictureWidth() === machine.frameWidth() &&
      machine.pictureHeight() === machine.frameHeight(),
    'the plain picture is not the size of the frame',
  );
  check(
    machine.pictureView().byteOffset === machine.framebufferView().byteOffset &&
      machine.picturePaletteView().byteOffset === machine.paletteView().byteOffset,
    'the plain picture is a copy of the frame and not the frame',
  );
  check(same(machine.pictureToFrame(319, 199), { x: 319, y: 199 }), 'the last pixel moved');
  const view = machine.seamList().filter((seam) => seam.view);
  check(
    same(
      view.map((seam) => seam.id).sort(),
      ['smooth-view', 'widescreen'],
    ) && view.every((seam) => seam.startsOn && seam.state === AF_SEAM_UNAVAILABLE),
    `the seams about the picture are ${JSON.stringify(view.map((seam) => seam.id))}`,
  );
  check(
    machine.seamList().every((seam) => seam.view || !seam.startsOn),
    'a seam that acts on the machine starts on',
  );
  check(
    same(startingSeams(machine.seamList(), null), []),
    'a program that has neither was given one',
  );
  machine.destroy();
}

function checkWide(module, spinner, check) {
  const machine = loaded(module, spinner, 'pool', check);
  const row = () => machine.seamList().find((seam) => seam.id === 'widescreen');
  check(row().state === AF_SEAM_OFF, 'the machine turned a seam on by itself');

  machine.composePicture();
  const frame = machine.framebufferView().byteOffset;
  check(machine.seamEnable('widescreen') === AF_OK, 'widescreen was refused');
  check(machine.composePicture(), 'a seam switched is not a new picture');
  check(
    machine.pictureWidth() === WIDE && machine.pictureHeight() === TALL,
    `the wide picture is ${machine.pictureWidth()} by ${machine.pictureHeight()}`,
  );
  check(machine.pictureView().length === WIDE * TALL, 'the wide picture is short');
  check(machine.pictureView().byteOffset !== frame, 'the wide picture is the frame');
  check(
    machine.frameWidth() === 320 && machine.framebufferView().byteOffset === frame,
    'the machine frame changed with the picture',
  );
  check(row().fired === 0, 'a seam about the picture ran something');

  // What a page puts on its canvas, in its box: each of the display's pixels
  // the picture's under its middle. This program has no street to show finer.
  const { across, down } = pictureBox(machine);
  check(across === WIDE * 2 && down === 480, `a wide picture's box is ${across} by ${down}`);
  const pixels = machine.pictureView();
  const palette = machine.picturePaletteView();
  const shown = shownPicture(machine, across, down);
  const wrong = [0, 1, 2, 199, 200, 479].flatMap((y) =>
    [0, 1, 103, 104, 424, 847].filter((x) => {
      const entry = pixels[Math.floor((y + 0.5) / 2.4) * WIDE + Math.floor(x / 2)] * 3;
      const at = (y * across + x) * 4;
      return ![...palette.subarray(entry, entry + 3), 255].every((byte, i) => shown[at + i] === byte);
    }),
  );
  check(wrong.length === 0, `${wrong.length} pixels are not the picture's`);
  check(
    machine.pictureFine(across, down) === null && machine.drawPictureFine(across, down) === null,
    'a screen with no street on it has a fine part',
  );
  check(
    row().reading.includes('changes only how the picture is shown'),
    `its reading is ${JSON.stringify(row().reading)}`,
  );

  // A screen with no border stands in the middle of the wide one, 52 pixels
  // in, so the middle is the middle and the far sides are the nearest edge.
  const feed = new PointerFeed(machine.frameWidth(), machine.frameHeight());
  const over = (x, y) => {
    movePointerOver(machine, feed, x, y, WIDE * 3, 720);
    const [post] = feed.take();
    return post && { x: post.x, y: post.y };
  };
  check(same(over(WIDE * 1.5, 360), { x: 160, y: 100 }), 'the middle is not the middle');
  check(same(over(0, 0), { x: 0, y: 0 }), 'the left side is not the nearest edge');
  check(same(over(WIDE * 3, 720), { x: 319, y: 199 }), 'the right side is not the nearest edge');

  // A page whose window has no room for all of it asks for less (#724).
  check(
    machine.setPictureWidth(384) && machine.pictureWidth() === WIDE,
    'a width was refused, or there before the next picture',
  );
  check(
    machine.composePicture() &&
      machine.pictureWidth() === 384 &&
      machine.pictureView().length === 384 * TALL,
    `the picture asked to be 384 wide is ${machine.pictureWidth()}`,
  );
  check(same(pictureBox(machine), { across: 768, down: 480 }), 'its box is another shape');
  check(same(machine.pictureToFrame(32, 7), { x: 0, y: 7 }), 'its frame is not in the middle');
  for (const none of [0, 312, 383, 384.5, 432, -384, 2 ** 32 + 384, NaN, '384', undefined]) {
    check(!machine.setPictureWidth(none), `a picture ${none} wide was not refused`);
  }
  check(
    !machine.composePicture() && machine.pictureWidth() === 384,
    'a width that was refused changed the picture',
  );
  check(
    machine.setPictureWidth(WIDE) && machine.composePicture() && machine.pictureWidth() === WIDE,
    'the picture did not go back to its full width',
  );

  check(machine.seamDisable('widescreen') === AF_OK, 'widescreen would not go off');
  check(
    machine.composePicture() &&
      machine.pictureWidth() === 320 &&
      machine.pictureView().byteOffset === frame,
    'the picture did not go back to being the frame',
  );
  machine.destroy();
}

function checkWhoHasThemOn(module, spinner, check) {
  check(SEAMS_OFF_SETTING === 'seams-off', `the settings key is '${SEAMS_OFF_SETTING}'`);

  // A page with no record, one whose record is not a list of names, and one
  // an earlier build wrote are the same player: nobody turned either off.
  const machine = loaded(module, spinner, 'pool', check);
  const both = ['smooth-view', 'widescreen'];
  for (const nothing of [undefined, null, 'widescreen', 7, {}, ['widescreen', 7], [], ['automap']]) {
    const got = startingSeams(machine.seamList(), storedSeams(nothing));
    check(
      same(got.toSorted(), both),
      `with a record of ${JSON.stringify(nothing) ?? 'undefined'} what starts on is ${got}`,
    );
  }
  check(
    same(startingSeams(machine.seamList(), storedSeams(['widescreen'])), ['smooth-view']),
    'a seam turned off on an earlier visit starts on',
  );

  // The whole of it, on a machine: on by the page's doing, remembered only
  // when off, and never as a seam that was turned on.
  const started = applyStoredSeams(machine, startingSeams(machine.seamList(), null));
  check(same(started.on.toSorted(), both) && started.refused.length === 0, 'neither came on');
  check(same(startingSeams(machine.seamList(), null), []), 'one that is on was asked for again');
  check(machine.seamEnable('automap') === AF_OK, 'automap was refused');
  const rows = () => panelRows(machine);
  check(same(seamsToStore(rows()), ['automap']), `the record of seams on is ${seamsToStore(rows())}`);
  check(seamsOffToStore(rows()) === null, 'both on left a record behind');

  check(machine.seamDisable('widescreen') === AF_OK, 'widescreen would not go off');
  check(same(seamsOffToStore(rows()), ['widescreen']), 'one turned off was not remembered');
  check(
    seamsOffToStore(rows(), ['widescreen'], { id: 'widescreen', on: true }) === null,
    'one turned back on was remembered off',
  );
  check(
    same(seamsOffToStore(rows(), ['another-games']), ['another-games', 'widescreen']),
    'what was said of a seam this program has not got was lost',
  );

  const row = rows().find((seam) => seam.id === 'smooth-view');
  check(row.state === 'on' && row.fired === '-', `its row reads '${row.state}' '${row.fired}'`);
  check(row.reading.includes('how the picture is shown'), `its reading is '${row.reading}'`);
  machine.destroy();
}

function checkDriver(sessions, check) {
  const driver = fileURLToPath(new URL('./drive.mjs', import.meta.url));
  const scratch = mkdtempSync(join(tmpdir(), 'amberfolio-picture-'));
  try {
    const run = (name, ...args) =>
      spawnSync(
        process.execPath,
        [
          driver, `${sessions}/spin`, 'SPIN.EXE', '--frames', '4', '--quiet',
          '--treat-as', 'pool', '--dump', join(scratch, name), '--dump-every', '2',
          ...args,
        ],
        { encoding: 'utf8' },
      );
    const header = (name) =>
      existsSync(join(scratch, name))
        ? readFileSync(join(scratch, name)).subarray(0, 15).toString('latin1')
        : 'not there';

    const wide = run('on', '--seam', 'widescreen');
    check(wide.status === 0, `a run with widescreen on exited ${wide.status}: ${wide.stdout}`);
    check(/^amberfolio: dump shown=.*on\.shown\.ppm size=848x480$/m.test(wide.stdout),
      `the driver did not say what it showed:\n${wide.stdout}`);
    for (const name of ['on.shown.ppm', 'on-000002.shown.ppm']) {
      check(header(name) === 'P6\n848 480\n255\n', `${name} begins ${JSON.stringify(header(name))}`);
    }
    for (const name of ['on.ppm', 'on-000002.ppm']) {
      check(header(name) === 'P6\n320 200\n255\n', `${name} begins ${JSON.stringify(header(name))}`);
    }

    const plain = run('off');
    check(plain.status === 0, `a run with nothing on exited ${plain.status}`);
    check(
      header('off.ppm') === 'P6\n320 200\n255\n' &&
        !existsSync(join(scratch, 'off.shown.ppm')) &&
        !existsSync(join(scratch, 'off-000002.shown.ppm')),
      'a run with no seam about the picture on dumped a second picture',
    );
    check(
      readFileSync(join(scratch, 'on.ppm')).equals(readFileSync(join(scratch, 'off.ppm'))),
      'the machine frame is another one with widescreen on',
    );
  } finally {
    rmSync(scratch, { recursive: true, force: true });
  }
}

/// Every check above, each failure pushed onto `problems` as `smoke.mjs`'s
/// own are. `sessions` is the sessions directory or null, and `spinner` the
/// bytes of its `spin/SPIN.EXE`.
export function checkPicture({ module, sessions, spinner, problems }) {
  const check = (condition, message) => {
    if (!condition) problems.push(`picture: ${message}`);
  };
  if (sessions === null) return;
  checkPlain(module, spinner, check);
  checkWide(module, spinner, check);
  checkWhoHasThemOn(module, spinner, check);
  checkDriver(sessions, check);
  console.log(
    'smoke: the picture is the frame with neither seam on and 424 wide with' +
      ' widescreen or what a page asked for, both are on for a player who never said, and the frame, the' +
      ' pointer and a dump still mean the machine',
  );
}
