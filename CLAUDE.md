# CLAUDE.md

Guidance for Claude Code working in this repository.

## What this is

Amber Folio is a purpose-built low-level emulator for the machine the SSI
Gold Box CRPGs ran on (real-mode 8086, EGA, PC speaker; for the last of
them mode 13h and a Sound Blaster), for
Windows/macOS/Linux (64-bit) and WebAssembly. v1 was Pool of Radiance
and 1.2 added Curse of the Azure Bonds, 1.3 Secret of the Silver Blades,
1.5 Pools of Darkness, 1.6 the three Krynn games and 1.11 the two Savage
Frontier games at the same bar; no milestone is open past it
(PLAN.md §7). **PLAN.md is the plan of record**: scope, architecture,
milestones and settled decisions live there. Don't re-litigate them.

**Status.** M0–M13 are done, `v1.0.0` is the release PLAN.md §1's gate
defines, and `v1.12.0` is the current tag. Every one of the nine games
plays from Steam and from GOG. A release carries the web
build; the desktop host is built from source. The game boots, plays end
to end, all six v1
enhancements work and toggle independently on both hosts, and a player
reaches all of it from the shells: onboarding, a config file, a toggle
panel, a document control and the on-screen keyboard. Past M6, 1.0 has
more: the GOG/Steam release boots, saves and reads its journal
as sold: #396–#398; every copy plays Tandy sound: #404, #407; a host can read the
screen as text; the sidecars are one set per save slot and nothing
between saves: #413; the lettering can be a bold sans or a chisel
face, two alternatives in one seam group, the journal included: #417,
#419; one `modern-controls` seam gives every list, bar, prompt and the
roster the keys a player reaches for first, with a key card and a
controls page beside it, walking a mode on the party's bar, and every
selection a yellow block with a margin rather than a colour: #423–#509;
the Encamp Fix casts the cures its rests memorize: #490; a roster name
whose file is gone is left off the Add list by a built-in fix: #506; a
host can ask whether the game is reading a line of text: #504; a
`quick-steps` seam lets turns, and the step after a step, go on
without waiting for the footstep's click: #510, and a built-in fix
keeps the sound driver from hooking the timer twice behind it: #512;
a reset or an exit closes every file the program left open: #514; a
host can read where the party is and what is around it, in a fight
as well, the aim cursor and each figure's range included: #520, #521,
#523; the Fix casts through its stub's own segment, and a reset drops
a seam's unfinished call: #526, #527; a `message-pause` seam keeps a
message the game moves on from by itself up long enough to read, any
key ending it, and is the first seam that takes a number, set from
`--setting`, the config file, both panels and the ABI, and waits
before the encounter menu wipes a line the script just printed: #531,
#533; the fog leaves a picture a script draws in the travel window
alone, and keeps off one an event leaves up: #535, #545; a `fanfare` seam plays the maintainer's own piece on the
Tandy chip from the end of the boot's loading on, paced by a point at a
moment of virtual time rather than an address, and switched off
mid-piece puts the chip back at once: #538, #540; a machine has a mouse
when a host plugs one in, off by default, which Secret of the Silver
Blades answers with its own cursor and both buttons: #683. Pools of
Darkness is a run of several programs a batch file
starts (`docs/machine.md` §8); its seams are drawn a byte a pixel: #691.
Champions of Krynn and Death Knights of Krynn are rows in the same tables;
The Dark Queen of Krynn is another program, with files of its own
(`dark_queen.h`, `seam_dark_queen_*.cpp`) behind the same switches: #694.
Gateway and Treasures of the Savage Frontier are rows in the same tables,
their facts in `docs/seams-savage.md`: #708.
A `story-mode` seam lets a player choose, in the game, to take half the
damage in a fight and deal double, in all nine games: asked when a new party
sets out, changed at camp's Alter, kept beside the save, and the regular game
until chosen: #700.
Fast-forward is a host's and no seam's: a key that runs the game faster
until it is pressed again, off by default (`docs/hosts.md` §15): #695.
Two seams are about the picture a host shows and nothing in the machine
(`presentation.h`, `docs/seams.md` §7a), on Pool of Radiance and the three
games that follow it, and both hosts start with them on: `smooth-view` draws
the 3D view itself at the window's own pixels, filling its panel, turning and
stepping smoothly: #718; `widescreen` is a 16:9 picture with more of a fight
and of the overland: #719, or as much of it as a host asks for: #724; #722 is the other three, whose ground, sky and
ceilings are pictures.
Controller support is the site's: a pad driving real keys, which
`modern-controls` turns into selection (#372, #379 and #210 closed). Open
issues are the
complete list of known gaps; docs describe what *is*, not what is owed.

**No test in this repository runs the game, and none ever will.** The
maintainer's own copy drives the game locally; CI runs everything that
needs no disk.

## Non-negotiable rules

- **Clean content.** Nothing from the original games, ever: no code
  (original, disassembled or translated), no data, no assets, no byte
  sequences, no page or text of the player's documents, no journal store
  or excerpt of one. *Facts* are fine: addresses, offsets, formats,
  SHA-256s. Full rule in CONTRIBUTING.md. Run `bash scripts/check-clean.sh`
  before every commit. **Never `git add -A`**: a stray dump beside the
  tree once reached public history (#134), and history is never rewritten.
- **Fidelity invariant.** Every seam that can touch the machine is off by
  default; the two about the picture (`seam_definition::view`) have no points
  and may start on. Nothing outside the seam engine mutates machine state. With all seams off the machine
  is a plain machine, and that is a test, not a sentence. Seam state is
  configuration, not machine state. The one exception is a **built-in
  fix** (`built_in_fixes()`, `docs/seams.md` §7): on with its program,
  listed and toggled nowhere, and only for a failure no player could
  want. It must leave the machine untouched wherever it finds nothing to
  fix, which every session verifying with it on is the test of.
- **Log, don't fake.** An unimplemented service, register or port is a
  loud log line and a clean stop, never a guessed answer. `docs/machine.md`
  §5 has the third option, a notice, and when it applies.
- **Virtual time is the only clock.** Nothing under `core/` reads host
  time (`scripts/check-host-time.sh`).
- **Every non-merge commit is DCO-signed** (`git commit -s`). New source
  files start with `// SPDX-License-Identifier: AGPL-3.0-only`.
- **Licences.** Outbound AGPL-3.0-only, inbound Apache-2.0. Dependencies
  must be AGPL-compatible (zlib/MIT/BSD/Apache-2.0 yes, GPL-2.0-only no).
  Nothing third-party is committed; it is fetched at build time.
- **Naming.** Game and franchise titles appear only nominatively
  (TRADEMARK.md).
- **A seam PR brings its pair** into `tests/sessions/`: one recording with
  the seam on and never triggered (`identical`), one on and exercised
  (`contrast`). CONTRIBUTING.md explains; `tests/sessions/README.md` has
  the grammar.

## Architecture in brief

- **Targeted LLE.** Hardware the game touches is emulated at register
  level; a thin DOS/BIOS service layer sits under it over a virtual
  filesystem. The original program runs unmodified.
- **Core/host split.** Freestanding C++23 core (`core/`), a narrow
  platform interface, two hosts: SDL3 (`hosts/sdl/`) and a hand-written
  JS page (`hosts/web/`). Shared host code in `hosts/common/`.
- **Seams** (`core/include/amberfolio/machine/seam.h`) are the only
  enhancement mechanism: fingerprint-keyed, overlay-qualified CS:IP
  points with native C++ handlers. Never injected code.
- **Enhancement designs are settled.** Implement the mechanism, don't
  redesign the feature (PLAN.md §5).
- **Everything is deterministic and replayable.** A recording is keys,
  ticks and hashes (`docs/replay.md`).

## Commands

```sh
cmake --preset linux-gcc      # or windows-msvc, macos, linux-clang, wasm
cmake --build --preset linux-gcc
ctest --preset linux-gcc      # unit + programs + host smoke checks
ctest --preset linux-gcc -L conformance   # the 8088 vectors (fetch first)
python3 scripts/fetch-conformance-vectors.py
ctest --preset wasm           # the machine programs under node

bash scripts/check-clean.sh   # content guard, before every commit
bash scripts/check-dco.sh
bash scripts/check-host-time.sh
bash scripts/check-format.sh  # clang-format, pinned in .llvm-version
bash scripts/check-tidy.sh    # needs a configured build tree
bash scripts/check-shell.sh
bash scripts/test-guards.sh   # after editing a guard
bash scripts/test-sweep.sh    # after editing sweep.py
bash scripts/test-frames.sh   # after editing frames.py
bash scripts/test-visual-legs.sh
bash scripts/test-release-bundle.sh

python3 scripts/sweep.py --targets contrast   # the session relations, no disk
python3 scripts/sweep.py                      # every session; skips loudly without a disk
python3 scripts/visual-legs.py --game-disk DIR  # on/off confinement legs
python3 scripts/frames.py ...                 # look at, crop, diff --dump stills
```

Style is decided by `.clang-format` and `.clang-tidy`, not in review.
Windows: build from a VS developer shell on a short path. README.md has
per-platform prerequisites; the wasm preset needs the emsdk pinned in
`.emscripten-version`.

## Where to look

| Doing | Read |
|---|---|
| Anything CPU | `docs/cpu-implementation.md` |
| Adding a device or a DOS/BIOS service | `docs/machine.md` |
| Writing or changing a seam | `docs/seams.md` (§8 house style, §8.4 traps, §10 per-seam facts) |
| Recording or verifying a run | `docs/replay.md`, `tests/sessions/README.md` |
| Driving a game headlessly | `docs/playable.md` and its siblings, `-curse` to `-treasures`, and the `-story` ones (legs and keystrokes), `docs/first-light.md` (the boots) |
| Hosts, flags, the wasm ABI, the speaker, the Tandy chip, the AdLib card | `docs/hosts.md` |
| The journal (ingestion, store, reader) | `docs/journal.md`, `docs/journal-test-plan.md` |
| The explored overlay's facts and decisions | `docs/explored-overlay.md` |
| What each enhancement does for a player | `docs/enhancements.md` |
| Releases, tags, the bundle | CONTRIBUTING.md "Releases and tags" |

Facts about the original program (addresses, offsets, screen geometry)
belong in the doc for the thing that uses them, stated once. Don't
duplicate them here.

## Working here

- Branch per issue, PR to `main`, merge through GitHub. The PR template's
  two checkboxes are required by a CI job; `gh pr create --body` must
  include them ticked.
- A doc says what is true now. History lives in git and closed issues;
  don't write changelogs into docs or CLAUDE.md.
- Prefer a small, well-named test over a paragraph explaining a rule.
