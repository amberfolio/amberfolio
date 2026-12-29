// SPDX-License-Identifier: AGPL-3.0-only
//
// `drive.mjs --treat-as WORD` (docs/hosts.md §5a), run by `smoke.mjs` as one
// of its sections and kept in its own file (#682): a program no edition
// names, loaded as one. Its name and its speed are the run's, three lines on
// stderr say it is a stand-in, nothing of it is there without the flag, and
// a word no edition has ends the run.

import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

import { parseArgs as parseDriveArgs } from './drive.mjs';

export function checkTreatAs({ sessions, problems }) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  check(
    parseDriveArgs(['dir', 'P.EXE']).treatAs === null &&
      parseDriveArgs(['dir', 'P.EXE', '--treat-as', 'tithe']).treatAs === 'tithe',
    'the driver did not read --treat-as as the word it was given',
  );
  check(
    parseDriveArgs(['dir', 'P.EXE', '--replay', 'r.txt', '--treat-as', 'tithe']).error !==
      undefined,
    'the driver accepted --treat-as beside --replay',
  );
  if (sessions === null) return;

  const driver = fileURLToPath(new URL('./drive.mjs', import.meta.url));
  const run = (...args) =>
    spawnSync(
      process.execPath,
      [driver, `${sessions}/spin`, 'SPIN.EXE', '--frames', '1', '--quiet', ...args],
      { encoding: 'utf8' },
    );

  const treated = run('--treat-as', 'tithe');
  check(treated.status === 0, `a --treat-as run exited ${treated.status}: ${treated.stderr}`);
  check(
    /^amberfolio: edition The Candle Tithe$/m.test(treated.stdout) &&
      /^amberfolio: speed 386$/m.test(treated.stdout),
    `--treat-as did not bring the edition and its speed:\n${treated.stdout}`,
  );
  check(
    /TREATED AS tithe \(The Candle Tithe\), WHICH IT IS NOT/.test(treated.stderr) &&
      /SPIN\.EXE has sha256 [0-9a-f]{64}/.test(treated.stderr),
    `--treat-as was not loud on stderr:\n${treated.stderr}`,
  );

  const plain = run();
  check(
    /^amberfolio: edition unrecognized/m.test(plain.stdout) &&
      !/TREATED AS/.test(plain.stdout + plain.stderr),
    `a run without --treat-as was treated as something:\n${plain.stdout}${plain.stderr}`,
  );

  const unknown = run('--treat-as', 'nothing');
  check(
    unknown.status === 1 && /no edition this build knows has that word/.test(unknown.stdout),
    `--treat-as nothing exited ${unknown.status}:\n${unknown.stdout}`,
  );
  console.log('smoke: the driver loads a program as the edition a word names, loudly');
}
