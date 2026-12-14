// SPDX-License-Identifier: AGPL-3.0-only
//
// The mouse on the wasm module (#683), run by `smoke.mjs` as one of its
// sections and kept in its own file (#682).
//
//   1. **The feed.** `PointerFeed` in host.mjs is `host/pointer_feed.h`'s
//      twin, and `hosts/common/tests/pointer_feed_test.cpp` is the list of
//      what it has to do; the same cases are driven here, because a twin
//      is a transcription and a transcription drifts.
//   2. **The five calls**, on a machine with no mouse and on one with:
//      what is refused, what a reset keeps.
//   3. **The driver's flags**: `--mouse`, `--click`, and what each is
//      refused beside.
//   4. **The committed session** `tests/sessions/spin-mouse.rec`, which
//      the native suite and the desktop host verify from the same file:
//      the recording plugs the mouse in, and one click a pixel to the
//      side is a divergence in the `input` section.

import {
  AF_INVALID,
  AF_MOUSE_LEFT,
  AF_MOUSE_RIGHT,
  AF_OK,
  Machine,
  PointerFeed,
  postPointerFeed,
} from './host.mjs';
import { parseArgs as parseDriveArgs } from './drive.mjs';
import { readFileSync } from 'node:fs';

const at = (x, y) => ({ button: false, x, y });
const edge = (which, down) => ({ button: true, which, down });
const same = (got, wanted) => JSON.stringify(got) === JSON.stringify(wanted);

function checkFeed(check) {
  const expect = (got, wanted, what) =>
    check(same(got, wanted), `PointerFeed: ${what}: got ${JSON.stringify(got)}`);

  let feed = new PointerFeed(320, 200);
  expect(feed.take(), [], 'a feed nothing happened to hands over something');

  // A position is a pixel of the frame, whatever the picture is scaled to.
  feed.moved(960, 600, 1920, 1200);
  expect(feed.take(), [at(160, 100)], 'the middle of a scaled picture');
  feed.moved(-5, 5000, 640, 400);
  expect(feed.take(), [at(0, 199)], 'outside the picture is its nearest edge');
  feed.moved(640, 400, 640, 400);
  expect(feed.take(), [at(319, 199)], 'the far edge is the last pixel');
  feed.moved(10, 10, 0, 0);
  expect(feed.take(), [at(0, 0)], 'a picture with no size');

  // One position a slice, the latest, and only when it moved.
  feed = new PointerFeed(320, 200);
  feed.moved(1, 1, 320, 200);
  feed.moved(2, 2, 320, 200);
  feed.moved(30.5, 40.5, 320, 200);
  expect(feed.take(), [at(30, 40)], 'three moves in a slice');
  feed.moved(30.9, 40.1, 320, 200);
  expect(feed.take(), [], 'a move inside the same pixel');

  // A click inside one slice lasts a slice.
  feed = new PointerFeed(320, 200);
  feed.moved(5.5, 6.5, 320, 200);
  feed.button(AF_MOUSE_LEFT, true);
  feed.button(AF_MOUSE_LEFT, false);
  expect(
    feed.take(),
    [at(5, 6), edge(AF_MOUSE_LEFT, true)],
    'a click in one slice, first take',
  );
  expect(feed.take(), [edge(AF_MOUSE_LEFT, false)], 'its release, a slice on');
  expect(feed.take(), [], 'and nothing after');

  // A release of a press an earlier slice posted goes straight out.
  feed.button(AF_MOUSE_RIGHT, true);
  expect(feed.take(), [edge(AF_MOUSE_RIGHT, true)], 'a press');
  feed.button(AF_MOUSE_RIGHT, false);
  expect(feed.take(), [edge(AF_MOUSE_RIGHT, false)], 'its release, later');

  // Two clicks in a slice are two clicks, a slice each; order is kept
  // across the buttons, so what waits behind a held release waits too.
  feed = new PointerFeed(320, 200);
  feed.button(AF_MOUSE_LEFT, true);
  feed.button(AF_MOUSE_LEFT, false);
  feed.button(AF_MOUSE_RIGHT, true);
  feed.button(AF_MOUSE_LEFT, true);
  expect(feed.take(), [edge(AF_MOUSE_LEFT, true)], 'a double click, first take');
  expect(
    feed.take(),
    [edge(AF_MOUSE_LEFT, false), edge(AF_MOUSE_RIGHT, true), edge(AF_MOUSE_LEFT, true)],
    'the rest, in the order it happened',
  );

  // An edge that changes nothing is not one, and neither is a third button.
  feed = new PointerFeed(320, 200);
  feed.button(AF_MOUSE_LEFT, true);
  feed.button(AF_MOUSE_LEFT, true);
  feed.button(AF_MOUSE_RIGHT, false);
  feed.button(2, true);
  expect(feed.take(), [edge(AF_MOUSE_LEFT, true)], 'redundant edges');

  // Losing the pointer lets go of whatever is down, and of nothing else.
  feed.button(AF_MOUSE_RIGHT, true);
  feed.take();
  feed.releaseAll();
  expect(
    feed.take(),
    [edge(AF_MOUSE_LEFT, false), edge(AF_MOUSE_RIGHT, false)],
    'releaseAll() with both down',
  );
  feed.releaseAll();
  expect(feed.take(), [], 'releaseAll() with neither down');
}

function checkCalls(module, check) {
  const machine = new Machine(module);
  check(!machine.hasMouse(), 'a new machine has a mouse nobody plugged in');
  check(
    machine.postPointer(10, 10) === AF_INVALID,
    'a pointer was posted to a machine with no mouse',
  );
  check(
    machine.postMouseButton(AF_MOUSE_LEFT, true) === AF_INVALID,
    'a button was posted to a machine with no mouse',
  );
  check(!machine.mouseCursorShown(), 'a machine with no mouse shows a cursor');

  check(machine.setMouse(true) === AF_OK, 'af_machine_set_mouse() refused');
  check(machine.hasMouse(), 'a plugged-in mouse is not there');
  check(machine.postPointer(319, 199) === AF_OK, 'the last pixel was refused');
  check(machine.postPointer(320, 0) === AF_INVALID, 'a pixel past the right edge was taken');
  check(machine.postPointer(0, 200) === AF_INVALID, 'a pixel past the bottom was taken');
  check(machine.postMouseButton(AF_MOUSE_LEFT, true) === AF_OK, 'the left button was refused');
  check(machine.postMouseButton(AF_MOUSE_RIGHT, false) === AF_OK, 'the right button was refused');
  check(machine.postMouseButton(2, true) === AF_INVALID, 'a third button was taken');
  check(!machine.mouseCursorShown(), 'a cursor no program has shown is on the frame');

  // And through the feed, which is how a page posts.
  const feed = new PointerFeed(machine.frameWidth(), machine.frameHeight());
  feed.moved(100, 50, 320, 200);
  feed.button(AF_MOUSE_RIGHT, true);
  feed.button(AF_MOUSE_RIGHT, false);
  check(postPointerFeed(machine, feed) === 2, 'a move and a press were not two posts');
  check(postPointerFeed(machine, feed) === 1, 'the release was not the next post');
  check(postPointerFeed(machine, feed) === 0, 'an idle feed posted something');

  machine.reset();
  check(machine.hasMouse(), 'a reset unplugged the mouse');
  check(machine.setMouse(false) === AF_OK && !machine.hasMouse(), 'the mouse would not come out');
  machine.destroy();
}

function checkFlags(check) {
  const plain = parseDriveArgs(['d', 'P.EXE']);
  check(!plain.error && plain.mouse === false, 'a run with no --mouse has a mouse');

  const made = parseDriveArgs([
    'd',
    'P.EXE',
    '--mouse',
    '--click',
    '130,116@1100',
    '--click',
    '0,199@7:right',
  ]);
  check(!made.error, `--mouse with two clicks was refused: ${made.error}`);
  check(
    made.mouse === true &&
      same(made.clicks, [
        { x: 130, y: 116, frame: 1100, right: false },
        { x: 0, y: 199, frame: 7, right: true },
      ]),
    `the clicks parsed as ${JSON.stringify(made.clicks)}`,
  );

  for (const bad of ['320,0@5', '0,200@5', '1,2', 'a,b@5', '1,2@5:middle', '-1,0@5']) {
    const refused = parseDriveArgs(['d', 'P.EXE', '--mouse', '--click', bad]);
    check(
      typeof refused.error === 'string' && refused.error.includes('--click wants X,Y@FRAME'),
      `--click ${bad} was taken`,
    );
  }
  const alone = parseDriveArgs(['d', 'P.EXE', '--click', '1,2@3']);
  check(
    typeof alone.error === 'string' && alone.error.includes('give --mouse with it'),
    '--click without --mouse was taken',
  );
  const replayed = parseDriveArgs(['d', 'P.EXE', '--mouse', '--replay', 'a.rec']);
  check(
    typeof replayed.error === 'string' &&
      replayed.error.includes('--mouse cannot be given with --replay'),
    '--mouse beside --replay was taken',
  );
}

function checkSession(module, sessions, spinner, check) {
  const text = readFileSync(`${sessions}/spin-mouse.rec`, 'latin1');
  check(text.includes('\nmouse\n'), 'tests/sessions/spin-mouse.rec has no mouse line');

  const loaded = () => {
    const machine = new Machine(module);
    check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
    machine.reset();
    check(machine.vfsPut('SPIN.EXE', spinner) === AF_OK, 'putting SPIN.EXE failed');
    check(machine.loadFromVfs('SPIN.EXE', '') === AF_OK, 'loading SPIN.EXE failed');
    return machine;
  };

  // Handed a machine nobody plugged a mouse into: the recording does it.
  const machine = loaded();
  const verdict = machine.verifyRecording(text);
  check(
    verdict.ok,
    `tests/sessions/spin-mouse.rec did not verify on wasm: ${verdict.report}`,
  );
  check(
    verdict.report.includes('replay verified checkpoints=6 keys=0 pulls=0 pointer=6'),
    `the mouse session's report is ${JSON.stringify(verdict.report)}`,
  );
  check(machine.hasMouse(), 'a verified mouse recording left a machine with no mouse');
  machine.destroy();

  // And the hand is in the hashes.
  const moved = text.replace('point 19888 10 20', 'point 19888 11 20');
  check(moved !== text, 'the mouse session could not be tampered with');
  const skeptic = loaded();
  const refused = skeptic.verifyRecording(moved);
  check(
    !refused.ok && refused.report.includes('input'),
    `a click a pixel away was not a divergence in the input section: ${refused.report}`,
  );
  skeptic.destroy();
}

/// Every check above, each failure pushed onto `problems` as `smoke.mjs`'s
/// own are. `sessions` is the sessions directory or null, and `spinner`
/// the bytes of its `spin/SPIN.EXE`.
export function checkMouse({ module, sessions, spinner, problems }) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };
  checkFeed(check);
  checkCalls(module, check);
  checkFlags(check);
  if (sessions !== null) checkSession(module, sessions, spinner, check);
  console.log(
    'smoke: the mouse - the feed keeps a click down a slice, the five calls' +
      " refuse what they should, the driver's flags parse" +
      (sessions !== null
        ? ', and tests/sessions/spin-mouse.rec verified on wasm'
        : ''),
  );
}
