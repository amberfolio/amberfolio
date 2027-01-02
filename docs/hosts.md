# Checking the hosts

`docs/machine.md` covers `core/`; this covers the two hosts. `--headless`
is what a runner with no display or speaker can check; the window's own
path (texture upload, integer scaling, the audio stream, a key event to a
posted scan code) is §1's windowed cases and §3's person.

---

## 1. What CI checks now

`ctest -L smoke` on any desktop preset runs the `sdl-host-*` cases in
`hosts/sdl/CMakeLists.txt`. The ones about the host itself:

| case | what it settles |
| --- | --- |
| `sdl-host-usage` | the binary starts, links and can talk |
| `sdl-host-smoke-disk` | the smoke disk's two programs are written |
| `sdl-host-runs-a-program` | headless: loader, CPU, DOS, console, exit code |
| `sdl-host-treats-a-program-as-an-edition` | headless: `--treat-as` brings that edition's card and speed and says so loudly, and neither is there without it |
| `sdl-host-reports-a-stop` | headless: the report's shape, a bounded hang, a dumped frame |
| `sdl-host-demo-disk` | the demo disk's two programs are written |
| `sdl-host-presents-a-frame` | windowed: the picture on the render target, and a keystroke that reached the program |
| `sdl-host-sounds-a-tone` | windowed: a tone at the divisor the program asked for reached the audio device |
| `sdl-host-mutes-the-tone` | windowed: that program with `--mute` reports `sounded 0` (§4) |
| `sdl-host-shows-its-picture` | windowed and headless: the window is the picture's size, what is shown is beside the frame in a dump, and the frame is the same with the seams about the picture on and off (§16) |

The rest (`sdl-host-vfs-door`, `sdl-host-presents-a-document`,
`sdl-host-ingests-a-journal`, `sdl-host-records-and-replays`,
`sdl-host-verifies-a-session`, `sdl-host-verifies-a-mouse-session`) are
headless and belong to the doors they name.

Host tests never read the developer's config (§2a): every launch passes
`--no-config`, or `--config` with a file the test wrote (the two are refused
together), and `scripts/check-host-tests.sh` fails one that says neither.
`run-config-file.cmake` shows why: a config with every seam and
`save-sidecars` on reaches a launch that lacks the flag and not one that has it.

The windowed cases run **without** `--headless`, under SDL's `dummy` video
and audio drivers with `SDL_RENDER_DRIVER=software`: SDL's real window,
renderer, texture, audio stream and event queue, pointed at no hardware.

- `--verify` reads the render target back after each frame is drawn and
  before it is presented, and compares every pixel against the picture the
  host uploaded (§16): the machine's own frame, or with a seam about the
  picture on, what was made from it. So it claims that the window shows that
  picture, and with both seams off that it shows the machine's pixels. Under
  nearest-neighbour scaling target pixel `(x, y)` is source pixel
  `(x / scale, y / scale)`, and where a pixel of the picture is no whole
  number of the window's, the one under its middle
  (`hosts/sdl/src/picture_geometry.h`). It also counts SDL's audio
  callbacks and non-silent samples and prints §4's three counters, and
  fails if nothing was presented or the picture did not match.
- `--press KEY@FRAME` pushes a real SDL keyboard event onto SDL's own
  queue, so it returns from `SDL_PollEvent` through the real mapping table.
- `hosts/sdl/tests/keymap_test.cpp` checks the SDL-scancode to XT-scan-code
  table against core's `xt_keyboard::xt_table`.
- `hosts/sdl/tests/screen_keyboard_view_test.cpp` checks the on-screen
  keyboard's pixels (§7): every key inside the window at four window
  sizes, and a point in the middle of a key's own rectangle finding that
  key.

Rejected: SDL's `offscreen` video driver, because it creates windows
through EGL and a macOS runner has none. A system SDL3 without the `dummy`
drivers fails at window creation.

---

## 2. The boot driver

The host takes a directory and a program (#83). The method (#94): run it,
read the line it stopped on, widen that service, run it again.

```sh
amberfolio [<dir> [<program.exe>]] [options...] [-- ARGUMENTS...]
```

Both arguments come from the config file (§2a) when they are not given,
so a launch after the first needs neither. A launch with neither and no
config is a **first run**: it says what it needs and where to point it,
and exits successfully. No game directory yet is not an error.

A run prints the file's identity before anything executes and a report when
it ends:

```
amberfolio: load START.EXE sha256=<64 hex characters>
amberfolio: load psp=0050 image=0060 entry=0FD2:0012 stack=117A:0080 tail=0
...
amberfolio: stop reason=unimplemented_service steps=99172 ticks=396688 frames=20 cs=F000 ip=0121 at=0B5D2
amberfolio: stop call=INT21 ah=35 al=00 ax=3500 from=0B58:0052 outcome=handled
amberfolio: stop next=INT 21h AH=35h AL=00h
```

Every report line begins `amberfolio: stop `; `machine/report.h` is the
authority (`docs/machine.md` §5). The SHA-256 is the seam table's key
(PLAN.md §5).

### Flags

| option | what it is for |
| --- | --- |
| `--headless` | no window, no audio device; `--verify`, `--fast`, `--fast-forward`, `--volume` and `--mute` are refused with it. |
| `--install DIR` | where the directory given appears on the machine's drive, and the directory the program starts in (#397, §2c): `--install \POOLRAD` puts it at `C:\POOLRAD` and makes that current, as the storefront launchers do. Without it, the edition row's own `install` directory when every file that edition requires is here, else the root. |
| `--previous-saves FOLDER` | the folder whose files a sequel sees where it looks for the saves of the game before it (§2c). Without it, that folder beside the copy's, if there is one. |
| `--scale N` | how many pixels of the window a pixel of the picture is across: a window of 320 by 200 times `N`, or with `widescreen` on, 424 by 240 times (§16). A wide window too big for the display is the largest whole scale that fits it, and a line on stderr says which. It is the size the window opens at: an edge can be dragged from there (§16). |
| `--verify` | §1. |
| `--mouse` | plug a mouse into the machine (#683, §14): the window's pointer and its left and right buttons are the program's. Off by default; `mouse on` in the config file is the same. Works headless, where `--click` is its hand. Refused with `--replay`, whose recording says which machine it was made on. |
| `--click X,Y@FRAME[:right]` | with `--mouse`: at the top of frame `FRAME` put the pointer on pixel `X,Y` of the 320 by 200 frame and press the left button, or the right, for that frame; it comes up at the next. Repeatable. `hosts/sdl/src/press_spec.h`. |
| `--press KEY@FRAME[:down\|:up]` | post a real SDL key event at frame `FRAME`. `KEY` is any `SDL_GetScancodeFromName` name: `A`, `Escape`, `Left`, `Keypad 5`. Bare, the make and the break; `:down` the make only, so the key stays held (`Left Alt@7580:down`); `:up` the break only. `hosts/sdl/src/press_spec.h`. Repeatable. |
| `--pull ID@FRAME` | pull a seam's trigger at the top of frame `FRAME` (#161, `docs/seams.md` §3a). Needs `--seam ID`, works headless, refused with `--replay`. Repeatable. |
| `--steps N`, `--until TICKS` | bound the run, the only way to catch a hang. `--steps N` ends on step N exactly. |
| `--dump PREFIX` | at the end of the run write `PREFIX.ppm` (the machine's composed frame, whatever seams are on), `PREFIX.shown.ppm` (the picture shown, while a seam about the picture is on: §16), `PREFIX.txt` (its screen text, §10), `PREFIX.scene.json` (the scene, §13), `PREFIX.wav` (the speaker and the Tandy chip rendered, the first minute) and `PREFIX.edges` (the speaker's edges, §4). |
| `--dump-every N` | also `PREFIX-NNNNNN.ppm`, `.txt` and `.scene.json` every N frames, and `.shown.ppm` on the same terms, numbered in the frames `--press` counts. Needs `--dump`. |
| `--dump-memory` | also `PREFIX.ram`, the machine's memory (a megabyte, byte N at linear address N), and `PREFIX.regs`, the processor's registers on one line, at the end and beside every `--dump-every` still (#619). The instrument a program's facts are found with (`docs/seams.md` §8.1). Needs `--dump`. **A `.ram` holds the program that was running**: it is the player's, `.gitignore` names it, and it is never committed (CONTRIBUTING.md). |
| `--trace` | keep and print with the report the last 256 instructions, 64 service calls and 32 naming file calls; print each file the program names as it happens. |
| `--watch OFF[:N]` | print a data-segment word when it changes. `OFF` is a hex offset in the data segment, `N` is 1 or 2 bytes, default 1. Repeatable. Reads `memory_map::ram()`, not the bus, so it disturbs no EGA latch. Line format: the comment atop `hosts/sdl/src/options.h`. |
| `--seam ID` | turn one seam on (PLAN.md §5, `machine/seam.h`), refused unless the loaded program is the binary its addresses are facts about. Repeatable. |
| `--no-seam ID` | leave one seam off for this run (#718, #719). For `smooth-view` and `widescreen`, which a run with a window has on unless it is told otherwise (§16); `--headless` and `--replay` start with neither. Also leaves off one the config file turns on. Repeatable. Refused with `--replay`, and for an id this build does not have or one that `--seam` also names. |
| `--seams` | list every seam this build carries, and exit. |
| `--setting ID=VALUE` | the one number a seam takes (#531, `seam_setting` in `machine/seam.h`), such as `message-pause=2000`, in its unit (milliseconds there). Applied after the seams, whether or not this one is on; a seam that takes none, or a value outside its bounds, is **refused, not clamped**, and stops the launch. Refused with `--replay`. Repeatable; the last for a seam wins. The `--seams` listing and the end-of-run seam line carry the value as `pause=2000ms`: `amberfolio: seam message-pause armed fired=12 pause=2000ms`. |
| `--vfs-list`, `--vfs-get PATH`, `--vfs-remove PATH` | after the run: list the disk; print one file's size and SHA-256, never its bytes; delete one. |
| `--save-layer` | which of the disk's files are the player's (#208, §6): the loaded program's table beside the edition line, and after the run the files it names, each with the slot letter and party-member index its name carries. |
| `--document PATH` | present a document the player holds (`docs/seams.md`, §9). Repeatable. A file **dropped on the window** does the same thing and says the same two lines, in the panel as well as on stderr. |
| `--keyboard prompt\|name\|full` | open with the on-screen keyboard up, at that layout (#377, §7). Refused with `--headless` and with `--replay`. |
| `--record FILE`, `--record-every N`, `--replay FILE` | write the run down, checkpoint every N frames, replay a recording and check it (`docs/replay.md`). |
| `--rehash FILE` | with `--replay`: every input, tick and step count as recorded, the machine's own hash taken at each checkpoint instead of compared, and the recording written to `FILE` with only its header's state version and its hashes changed. What a `state_format_version` bump asks of the session library (`docs/replay.md` §7). |
| `--sound adlib\|tandy\|speaker\|silent` | start the copy as another sound device than Tandy, which every copy is started as (§4a, §4b), for a person comparing them by ear. Refused for a device the program's own setup does not offer, and with `--record` and `--replay`. |
| `--wall now\|none\|YYYY-MM-DD[THH:MM[:SS[.CC]]]` | seed the wall clock (#320): this host's clock; unseeded (1 January 1980 plus uptime, which every recording in `tests/sessions/` was made on); or a stated date. Read once before the first instruction, recorded as a `wall` line. Refused with `--replay`. |
| `--speed xt\|turbo\|at\|386` | which machine to be (`machine/clock.h`): 4, 2, 1 or 51/256 ticks a step. Without it, and with no `speed` in the config file, the program's edition says: `386` for Pools of Darkness, the three Krynn games, the two Savage Frontier games and The Candle Tithe, `xt` for the first three. Not a fast-forward. |
| `--treat-as WORD` | load the program as the edition this word names (`edition::word`: `pool`, `curse`, `tithe`, …), whatever the file hashes to (§5a). For somebody writing a program. Loud on stderr, never remembered, and refused with `--record` and `--replay`. |
| `--fast N\|max` | run virtual time N times faster than the wall, or unpaced. Only the loop's sleep changes (`platform.h`); the run is byte-identical. |
| `--fast-forward N\|off` | with N, 2 to 6: the key above Tab runs the game N times faster until it is pressed again (§15). `off` for this run, whatever the config file says. |
| `--save-sidecars`, `--no-save-sidecars` | keep what this playthrough has accumulated beside its saves (M5-E2c #173, #351): the automap's exploration in `AFMAP<L>.DAT`, the journal's read log in `AFSEEN<L>.DAT` and whether the party plays in story mode in `AFMODE<L>.DAT` (#700), written when the program saves slot `L` and read when it loads it, in the save directory the copy's `POOL.CFG` names (§6), never inside a save. Nothing follows the machine between saves: a new game starts empty. An `AFMAP.DAT` or `AFSEEN.DAT` an earlier build left there is removed at startup. A copy that names none gets none, and the end-of-run line says `trouble=no-save-directory`. Off by default, and a launch with a person in it is **asked** (#385, §2b); no file appears until there is something to put in it. |
| `--code-wheel-answered`, `--code-wheel-store PATH`, `--forget-code-wheel` | say the code-wheel challenge has been answered on this copy; where answered copies are remembered; forget this one (#290). A `--replay` neither reads nor writes that file unless it is named. |
| `--journal PATH`, `--journal-store PATH`, `--journal-ocr PATH\|none`, `--journal-probe`, `--cite-all-journal` | ingest a journal; where its text lives; which OCR engine; add the synthetic probe edition; cite every entry onto the `Notes` log (`docs/journal.md`). |
| `--volume 0-100`, `--mute` | how loudly to play it (§4); a run at 25% is the same run as one at 100%, to the last edge. |
| `--config PATH`, `--no-config`, `--remember`, `--forget-config` | the settings file (§2a): where it is, ignore it, write this run's settings into it, empty it. |
| `-- ARGUMENTS` | the program's command tail, with the leading space DOS leaves. |

### The keys the host takes for itself

| key | what it does |
| --- | --- |
| **F11** | toggle the mute (#148) |
| **F12** | step the volume through 25/50/75/100% and wrap (#148) |
| **Pause/Break** | pull the trigger of every triggered seam that is on (#161) |
| **right mouse button** | the toggle panel (§8), then the key card (§11), then closed. The machine's instead, when it has a mouse and a program with a use for that button (§14) |
| **Menu** | the same three steps, mouse or no mouse |
| **middle mouse button** | step the on-screen keyboard on: hidden, then each layout in turn, then hidden again (#377, §7) |
| **left mouse button** | press the on-screen key under the pointer, while it is up. On a machine with a mouse, the machine's wherever no overlay is under it |
| **`` ` ``** (above Tab) | run the game faster, and at its own pace again, **with fast-forward on** (§15); the machine's key as usual when it is off |
| **the four arrows, Return** | move the on-screen keyboard's focus and commit, **while it is up**; they reach the machine as usual when it is not |

An 83-key XT board has no scan code for any of the first three or for
Menu, so `sdl::xt_scancode()` answers 0; `keymap_test.cpp` pins that.
**The mouse needs no such argument on a machine without one**, where a
button is a control the game can never want back. On a machine with one
(`--mouse`, §14) the left and right buttons are the game's: the right is
taken only from a program known to have no use for it
(`edition::right_button`), which is why the panel has the Menu key as
well, and the left is taken only when it lands on a panel row, the key
card or a painted key. The middle button is no button of the machine's two and
stays the keyboard's. The arrows, Return and `` ` `` are the
exceptions to the rule, and they are borrowed rather than taken — only
while the keyboard is up, or fast-forward on, which is a state a person
put it in and can step out of. Rejected: the
keypad's `/` and Enter, which sit inside the game's movement cluster.
**Tab** (automap) is claimed by a seam inside
the machine, only while the seam is on (`docs/seams.md` §10). F11 and F12
work during a `--replay`; Pause does not, a pull being an input the
recording never had.

**Losing the window releases the keys.** On `SDL_EVENT_WINDOW_FOCUS_LOST`
the host posts a break code for every key it still holds a make for, in
ascending scan-code order, through the same path a key-up from the window
takes — counted and recorded like any other key, so a replay releases them
at the same tick — and never by writing the BDA shift flags (#313,
`hosts/common/include/amberfolio/host/held_keys.h`). The page does the
same on `blur` and on the tab going hidden.

**A held physical key repeats on both hosts.** The operating system's
auto-repeat of a held key reaches the machine as the same make code again,
once per repeat, with no break between: SDL's `repeat` events on the
desktop, the browser's repeating `keydown` on the page. That is what the
original keyboard did in its own hardware, and the machine cannot tell a
repeat from a make (`key_action::down`, `platform.h`): an ordinary key puts
one keystroke in the BIOS ring per make, and a repeated Caps, Num or
Scroll Lock make toggles its lock once (`machine/keyboard.h`). The rate is
the player's keyboard's and the OS's; this project sets none. A recording
holds each repeat as the `key ... down` line it is, a replay delivers them
at their ticks, and nothing struck at the window reaches the machine
during one. The host's *own* controls above ignore repeats — a held
Return does not commit an on-screen key again, a held arrow does not walk
the panel's focus — and a repeat follows whoever took its make, so
stepping the on-screen keyboard on or off under a held arrow neither
sends the machine a break it never had a make for nor swallows one it did.

### Traps

- **A frame boundary is taken off the machine's clock**,
  `box.time() + machine::ega::frame_period`, each time round: a step is
  atomic, so `run_until` overshoots by up to a step and the overshoot is
  carried. A driver wanting `--press KEY@FRAME` to name the same tick must
  do the same (§4, #273).
- **Two runs compared by hash or by pixel must be told the same date**; the
  seed is machine state and the program reads it (`docs/replay.md` §6).
  `scripts/visual-legs.py` states `--wall none` on both sides of every leg,
  and so does every recording in the session library (#293).
- **`--save-sidecars` changes the player's disk**, and every recorded
  session pins its disk by name, size and SHA-256. A run that is
  headless, driven, replayed, recorded, dumped or verified is never asked
  about it and keeps it off (§2b).
- **A hard-disk install's config names absolute paths.** A copy mounted
  somewhere its config does not expect — a store copy at the root, say —
  misses every path built from it and the program asks for a floppy. The
  edition row's `install` (or `--install`, §2c) is what puts it where its
  config looks. A failed open is a legitimate DOS answer, so the trace's
  file lines are where this shows (#121).
- **`--dump`'s sound capture follows whoever pulls the timeline**, exactly
  one consumer (`platform.h`): SDL's audio thread when a device is open,
  the machine thread when headless. It holds a minute of virtual time, then
  `(truncated)`.
- **No test here ever runs the game.** CI's proof is the smoke disk
  (`hosts/sdl/tests/make_smoke_disk.cpp`) and `cmake/run-stop-report.cmake`;
  the exit criterion is a procedure against the maintainer's copy (#92).

### What the host says when it crashes

On Windows, a desktop host that the processor ends says so on stderr
before it goes (`hosts/sdl/src/crash_report.h`, #654): the fault, then the
stack that was running, one frame a line, each as a module and an offset
into it.

```
amberfolio: crashed: access violation reading 0x0000000000000010 (0xC0000005)
amberfolio: crashed:   #0 amberfolio.exe+0x1A2B3C
amberfolio: crashed:   #1 amberfolio.exe+0x1A0F10
```

An MSVC build writes the linker's map, `amberfolio.map`, beside the
binary, and that is what turns an offset into a function: the map's
`Rva+Base` column is the offset plus the preferred load address at the
top of the file, and the frame is in the last function that starts at or
before it. The map is the build's own, so an offset is read against the
map of the binary that printed it; `scripts/sweep.py` writes that
binary's SHA-256 into what it keeps of a failed replay for that reason.

The report changes nothing about how the process ends. The exit status
is the fault's code, as it is without it. A fail-fast (an `abort()`, a
stack buffer overrun, a corrupted heap) does not pass through it and
says nothing. On Linux and macOS the system names the signal and nothing
is added.

### The file lines

`--trace` prints a line for every file the program names, live, and the
report carries the last thirty-two (#121):

```
amberfolio: file open \SAVE\CHARLIST.TXT handle=0006 none from=0B58:063B
amberfolio: file open \SAVE\CHRDATA1.ITM handle=0000 file_not_found from=0B58:1458
amberfolio: stop trace=on steps_seen=... kept=256 calls_seen=... kept=64 files_seen=... kept=32
amberfolio: stop trace file=open \POR\POOL.CFG handle=0000 path_not_found from=0B58:1458
amberfolio: stop trace file=open \ handle=0000 invalid_drive from=0B58:1458
```

A program asks whether a save slot exists by opening it, so the failures
matter. A path is never truncated: the name has been through
`canonicalize()` into a fixed-size `dos_path` or refused, and one that does
not resolve renders as `\`. `docs/machine.md` §5 has the channel's rules
and §7 why `--dump`, not a golden, is the instrument for "the title
renders".

---

## 2a. The config file (#382)

`config.txt`, in the per-user data directory this platform keeps
application data in — `%APPDATA%\amberfolio\` on Windows,
`~/Library/Application Support/amberfolio/` on macOS,
`$XDG_DATA_HOME/amberfolio/` on Linux — beside the journal's text
(`docs/journal.md` §6) and the answered code wheels (#292). `--config
PATH` points at another file, which is what the checks in
`hosts/sdl/cmake/` use so that no run of the suite reads or writes a
person's own.

```
amberfolio-config 5
game-directory C:\Games\POR
program START.EXE
seam automap
seam journal
seam-off widescreen
setting message-pause 2000
journal-ocr none
volume 75
mute off
speed at
scale 3
save-sidecars on
mouse on
fast-forward on
fast-forward-factor 4
```

One `key value` a line, the value being the whole rest of the line so a
path with spaces needs no quoting; `seam`, `seam-off` and `setting` are the
repeatable keys, `setting` naming a seam and its number and each seam at
most once; every key is optional. `seam-off` is a seam that is on for
somebody who never said, and that this player turned off (§16); the same
file naming a seam both on and off is malformed. The version is the first line's second
token, so a file from a later build is refused rather than half-read;
this build writes 5 and still reads 4, 3, 2 and 1: a 4 is a 5 with no
`seam-off`, which has both of those seams on; a 3 is a 4 with neither
`fast-forward` line (§15), a 2 a 3 with no `mouse`
line (#683, written only when there is a mouse), and a 1 a 2 with no
`setting`. `speed` is written only when somebody chose one, so that a file
that says nothing leaves each program at its edition's; and `speed xt`, which
earlier builds always wrote, says nothing. `--speed xt` is how to have it.
`hosts/sdl/src/desktop_config.h` is the authority.

**Precedence is flag > config > default**, stated once as `prefer()` in
that header and checked in `desktop_config_test.cpp`. A flag is never
overruled — including a flag that names the default, which is why the
host records *which* settings the command line mentioned rather than
comparing values. `--seam` on the command line **replaces** the file's
list rather than adding to it, so a run can turn a remembered seam off
without editing anything. It does not turn off the two that start on:
`--no-seam` does, and wins over the file's `seam` line as `--seam` wins over
its `seam-off`, **seam by seam**. `--setting` wins **seam by seam**: it replaces
the file's number for the seam it names and leaves another seam's alone.

**Only `--remember` writes it**, with one exception (§2b). A host that
wrote its settings down at the end of every run would make the next run's
seams whatever the last command line happened to say, so a driving
script's `--seam automap` would leave the seam on for a player who never
chose one. Every seam that can touch the machine is off for somebody who
never chose (CLAUDE.md's fidelity invariant), and asking is how that stays
true. A discovered OCR
engine is not written down either (`docs/journal.md` §5): a path frozen
into a file is the answer that stops being true without saying so.

The exception is an **answered question**, and it writes what the file
already said plus the one key that was asked about — never this run's
settings. The reason above is untouched by it: a key a person was asked
for in so many words is not a driving script's flag.

**The one exception is a toggle in the panel** (§8, #383), which writes
the `seam` and `seam-off` lines and nothing else about the run; a number set there
writes that seam's `setting` line and nothing else, and fast-forward's row
there writes its two lines. The rule above is about
a *flag*, and the reason it exists is that a script's `--seam` may not be
a player's choice. A click or a Return in a panel is nobody but a player.

**A remembered seam this program refuses does not stop the launch.** A
`--seam` flag that cannot be honoured is a command line to fix and still
does; a remembered choice that no longer fits — a player who turned a
seam on last week and has loaded another program today — is a row in the
panel with a reason on it, and taking the game away over one is
persistence doing harm. `run-config-file.cmake` checks both halves. A
remembered `setting` the seam refuses is the same: a line on stderr, and
the seam runs on its own default.

**A malformed file is a loud line and a clean start on the defaults.**
The line number and the line itself are printed, the file is left where
it is, and nothing half-read reaches the run.

**A `--replay` run reads no config at all**, and says so when there was
one to ignore. A recording carries its own seams, speed, keys and date
(`docs/replay.md`) and is verified by exact comparison — by the session
library, by `scripts/sweep.py`, on whatever machine happens to run them
— so a settings file that reached the run would make a recording's
answer a property of the desk it ran at.
`hosts/sdl/cmake/run-replay-past-config.cmake` replays `spin.rec` with
every setting a config can carry pointed the other way. `sweep.py` and
`scripts/visual-legs.py` pass `--no-config` as well, for the same reason
`visual-legs.py` passes `--wall none`.

**What is not in it**: the instruments. `--trace`, `--watch`, `--dump`,
`--steps`, `--press`, `--pull`, `--record` and `--replay` are things a
person points at a problem on the day they have one, and `--journal
PATH` is an ingestion that happens once.

---

## 2b. The one question either host asks (#385)

`--save-sidecars` / `saveSidecars(on)` writes files of this project's own
into the copy the player has: `AFMAP<L>.DAT`, `AFSEEN<L>.DAT` and
`AFMODE<L>.DAT` for each slot `L` the program saves, in the folder its saves are in (`\SAVE\`
on the archive release, §6). It is the one M6 surface that changes
something somebody else owns, so both hosts ask before they do, once, and
keep the answer with the rest of the settings.

**The desktop asks on stdin, from `settle_config`** (`launch_config.cpp`), before SDL comes up
— the only surface this host has at that point, and where flag > config >
default is already settled. **The page asks in a panel**, and the two
buttons record an answer rather than applying one.

**Three states, not two.** Yes, no, and *nobody has answered*. An
unanswered question keeps the sidecars off, writes nothing anywhere, and
is asked again — an empty line, a closed stdin and an absent setting are
all the third state. Reading silence as consent would write into somebody's
directory on the strength of a keypress that never happened; reading it as
a refusal would write down an answer nobody gave.

**A run nobody is watching is never asked.** Headless, `--press`,
`--pull`, `--record`, `--dump`, `--verify` — and `--replay`, which reads
no config at all (§2a). The guard is the *shape* of the run and not
`isatty`: a script that inherited a terminal is still not a person. This
is not politeness. A prompt in a sweep run hangs it, and a sidecar written
by a verification run makes the disk every recorded session pins a
different disk, which `scripts/sweep.py` answers by **skipping** the
session and naming it rather than failing it — so a wrong answer here
turns the whole session library into skips without anything going red.

**Nor is one of a program known to save nothing** (§2c, on the desktop,
`program_names_no_saves` in `sidecar_consent.h`). A program this build does
not know is asked about as before: it may have saves.

**Once, at install.** Turning the store on attaches it, and the attach
reads where the copy saves, so it needs the files in; and it has to be
watching before the program loads a slot, or that load's map is never
read. So it happens once per run, after the files are in and before the
program is loaded, on both hosts — which is why the page's panel says a
change takes effect at the next boot.

**No file appears until there is something to put in it.** A sidecar
with no records is its header alone, and `AFMODE<L>.DAT` for a party that
plays the regular game says nothing a missing one does not: one of those
is written *over* a file that already exists and never as a new one
(`hosts/common/include/amberfolio/host/slot_store.h`). Without that rule a
save by a party that had walked nowhere and been cited nothing put three
eight-byte files into the player's save directory. The replacing half
stays: an empty snapshot is the truth about the party saving now, and must
still replace the last one's.

**How big `AFMAP<L>.DAT` gets.** Eight bytes of header and a row per map
the party has stood on, 113 bytes (version 2) or, while the store holds
a page of a script's numbering, 626 (version 3), or, while it holds a
record of a level of the mine's (#652), 627 (version 4); the store holds
256 maps (`docs/seams.md` §10, #653), so the file is at most 160,520
bytes.
Both hosts write and read it through one buffer of that size in the
shared slot store; the page keeps it as it keeps every file of the
playthrough's, through `af_machine_vfs_get` into IndexedDB's `play` store (§5), with no size of
its own, so neither the ABI nor the page changed with the capacity. A
build from before #653 held 64 and refuses a file of more: the slot
loads with an empty map and `trouble=not-a-sidecar`, and its next save
of the slot replaces the file.

`hosts/sdl/src/sidecar_consent.h` and `hosts/web/page/sidecars.mjs` are
the two halves; `hosts/sdl/cmake/run-sidecar-consent.cmake` is the check
that spans two launches.

## 2c. Where a copy sits, and where it starts (#397)

The copies on sale are laid out for a launcher: the folder holding
`START.EXE` is mounted so it sits at `C:\POOLRAD`, the launcher changes
into it, and the program opens its own files — `GAME.OVR`, the `.DAX`
archives, `POOL.CFG` — by bare name. Its `POOL.CFG` names the save
directory absolutely, so a copy put anywhere else finds neither its files
nor its saves. The archive release sits at the root. Curse of the Azure
Bonds is laid out the same way at `C:\CURSE`, with `CURSE.CFG`.

Which configuration file a program reads, and which of its lines names
the sound device and which the save directory, is a fact about the
program (`launcher_configuration`, `machine/edition.h`): line 2 and line
4 of `POOL.CFG`, line 2 and line 3 of `CURSE.CFG`, line 3 of `GAME.CFG`, and
line 4 of `BLADES.CFG`, `POOL4.CFG`, `KRYNN.CFG`, `DKK.CFG` and
`TREASURE.CFG` for the save directory. A reader with no
program loaded yet reads whichever of them is in the current directory.

**A program may read none** (`edition::configured()`), as The Candle Tithe
does: it is started by itself from the root and saves nothing. Then no
file is anybody's launcher choice, the save directory is
`no-config` like that of any copy without one, there is no save layer (§6),
and nothing is asked about sidecars (§2b).

| edition | where it sits | save line | saves and sidecars in |
| --- | --- | --- | --- |
| Pool of Radiance, archive release | `\` | `C:\SAVE\` | `\SAVE` |
| Pool of Radiance, GOG | `\POOLRAD` | `C:\POOLRAD\` | `\POOLRAD`, beside the game's files |
| Pool of Radiance, Steam | `\POOLRAD` | `C:\POOLRAD\SAVE\` | `\POOLRAD\SAVE` |
| Curse of the Azure Bonds, Steam | `\CURSE` | `C:\CURSE\SAVE\` | `\CURSE\SAVE` |
| Curse of the Azure Bonds, GOG | `\` | `C:\SAVE\` | `\SAVE` |
| Secret of the Silver Blades, Steam | `\SECRET` | `C:\SECRET\SAVE\` | `\SECRET\SAVE` |
| Secret of the Silver Blades, GOG | `\` | `C:\SAVE\` | `\SAVE` |
| Pools of Darkness, Steam | `\DARKNESS` | `C:\DARKNESS\SAVE\` | `\DARKNESS\SAVE` |
| Pools of Darkness, GOG | `\` | `C:\SAVE\` | `\SAVE` |
| Champions of Krynn, Steam | `\COK` | `C:\COK\SAVE\` | `\COK\SAVE` |
| Champions of Krynn, GOG | `\` | `C:\SAVE\` | `\SAVE` |
| Death Knights of Krynn, Steam | `\DKK` | `C:\DKK\SAVE\` | `\DKK\SAVE` |
| Death Knights of Krynn, GOG | `\` | `C:\SAVE\` | `\SAVE` |
| The Dark Queen of Krynn, Steam | `\DQK` | `C:\DQK` | `\DQK\SAVE` |
| The Dark Queen of Krynn, GOG | `\` | `C:` | `\SAVE` |
| Gateway to the Savage Frontier, Steam | `\GATEWAY` | `C:\GATEWAY\SAVE\` | `\GATEWAY\SAVE` |
| Gateway to the Savage Frontier, GOG | `\` | `C:\SAVE\` | `\SAVE` |
| Treasures of the Savage Frontier, Steam | `\TREASURE` | `C:\TREASURE\SAVE\` | `\TREASURE\SAVE` |
| Treasures of the Savage Frontier, GOG | `\` | `C:\SAVE\` | `\SAVE` |

The Dark Queen's file is a record of bytes and not lines: `DISK1\DQK.CFG`
has the directory the game is in 78 bytes from its start, ended by a zero,
and the program saves in `SAVE` under that.

**Three sequels are told where the game before them saved**
(`read_earlier_saves_directory()`), and `LOAD FROM WHERE?` on their party
menus loads a party from there:

| program | where its file says it | Steam | GOG |
| --- | --- | --- | --- |
| Death Knights of Krynn | line 5 of `DKK.CFG` | `C:\COK\SAVE\` | `C:\SAVE_CH\` |
| The Dark Queen of Krynn | `DISK1\DQK.CFG`, 12 bytes in | `C:\DKK\SAVE` | `C:\SAVE_KN` |
| Treasures of the Savage Frontier | line 5 of `TREASURE.CFG` | `C:\GATEWAY\SAVE\` | `C:\GATEWAY\SAVE\` |

GOG has that folder in the copy. Steam ships it beside the copy's own,
`GAME\DKK\SAVE` by `GAME\DQK` and `GAME\GATEWAY\SAVE` by `GAME\TREASURE`,
because its launcher mounts `GAME`. The
desktop host is pointed at `GAME\DQK` and shows the program the other as
well (`hosts/sdl/src/joined_vfs.h`), read-only: `previous saves \DKK\SAVE,
from …` in the log. `--previous-saves` names any other folder in its place.
It is refused where the file names the copy itself or its own saves, which no
shipped file does.
A recording or a replay has only a folder that is named, since its disk is
the copy and nothing beside it. Bringing a party into the earlier series'
games is not in this (PLAN.md §9).

So a host puts the files where the edition row's `install` directory says
(`data/editions.json`) and makes that directory **current** before the
load (`docs/machine.md` §6). DOS never made a program's folder current by
itself — a shell or a launcher did — so the load does not either; the
host is the launcher here.

**The desktop**: `amberfolio <folder> START.EXE --install \POOLRAD` mounts
the folder given at `\POOLRAD` (`hosts/sdl/src/mounted_vfs.h`: the
directories above it exist and hold only it, and nothing can be written
beside it), makes it current, and names the program from it. Without
`--install`, a folder whose boot file an edition names and which holds
every file that edition requires is laid out where that edition's row
says; anything else sits at the root, as every run before this did. The
log says `install \POOLRAD (from --install) is current` and
`save directory \POOLRAD\SAVE` before the load.

**The page**, in this order, which is the order the site's loader keeps
too:

1. `attachReferenceDevices()`, then `vfsPut()` every file at its place —
   `POOLRAD/START.EXE`, `POOLRAD/SAVE/SAVGAMA.DAT`. Paths across the ABI
   are always from the root.
2. `setCurrentDirectory('\\POOLRAD')` (`af_machine_set_current_directory`).
   `AF_INVALID` if the directory is not there.
3. `saveSidecars(true)`, if the player said yes (§2b). It reads the save
   directory from the configuration file in the current directory, so it comes after
   2; a copy that does not say gets no sidecars.
4. `journalStoreRead()` whenever the page has the store, then
   `journalSeenRestore()`, which reads the read log's sidecar out of the
   save directory, so after 3. An ingestion (`ingestJournal()`, whose
   text route is `af_web_journal_reads_own_text` then
   `af_web_journal_read_text` per entry, #398) fills the same store from
   a document and never touches the machine's filesystem, so it is
   independent of the directory; one made this visit goes before
   `journalSeenRestore()` like a store read back.
5. `loadFromVfs('\\POOLRAD\\START.EXE')`.

`saveDirectory()` (`af_machine_save_directory`,
`af_machine_save_directory_trouble`) answers where the program will save
the moment the files are in, with no program loaded: `\POOLRAD\SAVE`, or
`null` and `no-config`, `unreadable`, `too-short` or `not-a-path`.
`currentDirectory()` reads the directory back. This page's own boot button
makes the chosen program's folder current, which is what the storefront
launchers do.

**Where the dev page puts a copy** (#624) is the desktop's rule over the
same table, `settleInstall()` in `page/editions.mjs`: a copy whose boot
file is at the root of what was given, by digest, and which holds every
file its edition requires is put under that row's `install`, and the
console says `install \CURSE (from the edition row)`. So a Steam copy
given as its own folder, by the input or by a drop, has its saves where
its `CURSE.CFG` says. A copy given as the folder that holds `CURSE\`, a
copy whose row installs at the root, an incomplete copy and an
unrecognized one stay where they were given. The decision is made at the
drop over what landed (`vfsList()`, `vfsFingerprint()`), and the files
are put a second time under the directory. A copy this browser kept is
put back where it was kept.

**A recording names the directory** as a `cwd` line in its preamble, and a
replay started anywhere else is refused before the first instruction
(`docs/replay.md`). The desktop host is given the same `--install` to
replay one, or finds the same edition row.

**The program is told it has a Tandy sound chip** (#404). Line 2 of
`POOL.CFG` and of `CURSE.CFG` names the sound device: `P` the speaker,
`T` the Tandy 1000's chip, `S` nothing. The program plays its footsteps
and its combat through the chip only when told `T`; told `P` it has the
speaker's few beeps. Steam's launchers write `T` and the repack's `P`.
This machine has both (§4a), so both hosts start every copy the way the
Tandy launcher does: the program reads its configuration through
`machine::launcher_view`, which answers a read-only open of a known
program's configuration file with its sound line's letter read as `T`
and everything else as the file has it.
The player's own file is never written — the page's copy in the browser
and the desktop's folder both keep what the launcher wrote — and every
host and every replay makes the same choice, so a recording needs no line
for it. The desktop says so when the file disagrees:

```
amberfolio: POOL.CFG sound P, started as T (Tandy sound)
```

**Pools of Darkness and Treasures of the Savage Frontier are started as they
are set, but for two choices** (#710). Their setup writes a number on the
first line and copies the driver of that number over `SND.COM`, and the two
have to agree. Choices 3 and 4 are for the Tandy 1000's own sample playback, a
sound multiplexer behind port 61h on some and a BIOS call on the others, and
this machine has neither. A copy set to one of them is started on the Sound
Blaster: the line is read as 1, and `SND.COM` as the copy's own
`SBLASTER.COM`. The files stay the player's, as above, and a copy without
that driver is left alone.

```
amberfolio: TREASURE.CFG sound 3, started as 1 (Sound Blaster)
```

---

## 3. What a person still has to check

No runner can close these. When you have done one, say so on the issue or
in the commit.

- [ ] Picture and sound on each desktop target: `DEMO.EXE` and
      `COMPOSIT.EXE` below.
- [ ] The code wheel's second launch does not ask (#290): `--seam code-wheel`,
      a correct answer typed, then the same command again, which goes from
      the titles to the menu. CI checks `SeamCodeWheel.*`, the skip and the
      store.
- [ ] Every journal entry proof-read off the game's screen against the scan:
      `--cite-all-journal` or *Cite them all (cheat)*, then `--seam journal`
      and the `Notes` log, Entry 1 first (`docs/journal.md` §10). CI checks
      only the probe edition's four rows (`run-journal.cmake` step 7,
      `smoke.mjs`).
- [ ] A cited row in the `Notes` listing carries today's date, not an uptime
      (#320): `amberfolio: wall clock 2026-09-06 08:07:10 (this host)`.
- [ ] The dev page, served by
      `python3 scripts/serve-web.py build/wasm/hosts/web/<config>`: the speed
      select; the readout `frames= steps= | audio underruns= resyncs= starved=`
      (#106); the worklet's hold-then-fade; a seam checkbox going `off`,
      `armed fired=0`, `armed fired=N`, where `armed fired=0` after a run
      that should have fired is the failure (#131); a dropped real
      installation, with `.EXE`s at the top of the listing (#158); the legs
      of `docs/playable.md` in the page.
- [ ] A real copy through the page's persistence (#381): drop the
      directory, boot, save a party, reload, boot, and load that slot. CI
      checks where a file is kept and what a refusal says (`smoke.mjs`),
      never a party, because no test here runs the game.
- [ ] A resync produced on purpose: a stalled tab, or
      `--fast` past what a 48 kHz device can consume (§4).
- [ ] Whether the game sounds right, and whether 25% is a useful quarter.
- [ ] The Tandy chip heard against a real Tandy 1000 or the Steam release
      under its own launcher (#404, §4a): footsteps in the city, a fight, and
      the balance between them and the speaker. CI checks the chip's
      arithmetic (`PsgSynth.*`, `ChipTimeline.*`), never an ear.

### The demo disk

```sh
cmake --build --preset <preset> --target amberfolio-sdl amberfolio-sdl-demo-disk
./build/<preset>/hosts/sdl/<config>/amberfolio-sdl-demo-disk build/<preset>/demo-disk
```

Both are self-written; `hosts/sdl/tests/make_demo_disk.cpp` has the
listings.

**`DEMO.EXE`**, for the senses:

```sh
./build/<preset>/hosts/sdl/<config>/amberfolio build/<preset>/demo-disk DEMO.EXE --scale 3
```

1. A window, 960×600 for `--scale 3`, titled `amberfolio`.
2. Sixteen horizontal colour bars, twelve scanlines each, in EGA palette
   order, then eight black rows. Index 6 must be **brown**, not dark
   yellow: that shows the EGA's DAC is applied, not a 4-bit ramp.
3. A 440 Hz tone, continuous, from the moment the bars appear.
4. Typed characters echoing to the terminal, one per keystroke.
5. **Escape** stops the tone and exits 0; closing the window also exits 0.

A right picture with a silent tone is a fault between
`audio_timeline::render()` and the device; `--verify` says whether the
callback ran and handed over silence:

```sh
./build/<preset>/hosts/sdl/<config>/amberfolio \
    build/<preset>/demo-disk DEMO.EXE --verify --press Escape@120
```

**`COMPOSIT.EXE`**, the one the suite asserts (#56): byte for byte what
the unit suite hashes and the wasm dev page embeds.

```sh
./build/<preset>/hosts/sdl/<config>/amberfolio build/<preset>/demo-disk COMPOSIT.EXE --scale 3
```

1. A cyan band twenty scanlines deep across rows 40-59, on black, and eight
   alternating pixels in the top-left corner.
2. A twenty-millisecond blip.
3. Nothing further until a key is pressed: it is halted inside INT 16h with
   the timer running. Press one and it echoes the character, writes
   `\RUN.LOG`, prints `DONE` and exits **90**.

`amberfolio-dump` runs the same program with no host and writes a PPM, a
WAV and a `.edges` file (§4):

```sh
./build/<preset>/tests/programs/<config>/amberfolio-dump composite <dir>
```

A right PPM with a wrong window is the host; a wrong PPM is the machine,
and `ctest -L unit` says which pixel probe stopped agreeing. Likewise for
a right edge list with wrong noise.

---

## 4. The speaker, measured

`platform.h` makes the **edge list** ("at tick T the speaker output became
high") the canonical audio state; the float samples are a rendering of it
by `audio_timeline::render()`.

### The edge list

```sh
./build/<preset>/hosts/sdl/<config>/amberfolio <dir> DEMO.EXE \
    --verify --press Escape@60 --dump /tmp/tone
```

`/tmp/tone.edges` is text: a two-line header giving the tick rate, one
`tick level` line per transition, and a `# edges N dropped M` trailer that
tells a truncated dump from a quiet run:

```
# amberfolio audio edges
# pit-input-hz 1193182
# tick level
31488 1
32844 0
34200 1
```

`32844 - 31488` is 1356, half of 2712, the divisor `DEMO.EXE` writes to
channel 2: 1,193,182 / 2712 = 440.0 Hz. `sdl-host-sounds-a-tone` checks
that 857 of the file's 858 edges are 1356 ticks apart; the odd one is the
program clearing the gate on its way out.

The log is off unless `--dump` asks, drains to the host every frame, and is
read only on the machine thread. It is not machine state: a unit test
asserts samples and the state hash are equal watched and not.

Three writers, one format (#148):

| writer | how | what it is for |
| --- | --- | --- |
| `amberfolio --dump PREFIX` | streamed, drained every frame | the desktop host |
| `node drive.mjs … --dump PREFIX` | the same, over `af_machine_audio_read_edges` | the wasm module, headless (§5) |
| `amberfolio-dump <program> [<dir>]` | `machine_setup::log_edges` | no host (§3) |

The ABI door is four calls: `af_machine_audio_log_edges`,
`_logging_edges`, `_read_edges`, `_edges_dropped`/`_edges_pending`.
`abi_test.cpp` asserts equal state hashes watched and not; the wasm smoke
check asserts a tone's shape through the door.

**A run dumped on both hosts must produce identical `.edges` files**, which
needs the driver's frame boundary taken off the machine's clock (§2's first
trap, #273). `abi.h`'s absolute-schedule run loop is right for a paced
caller (`pacedAdvance()`, §5) and wrong for a driver.

### The box filter

`tests/core/machine/platform_test.cpp`'s `AudioFilter` suite measures the
reconstruction:

| measurement | value |
| --- | --- |
| mean of a 50% tone over whole periods | **0.125**, to eleven decimal places |
| duty recovered at 12.5 / 25 / 50 / 87.5% | the duty, to 1e-11 |
| a 1000.99 Hz tone at 44,100 | **1000.908 Hz**, mean 0.125124 |
| the same edge list at 48,000 | **1001.043 Hz**, mean 0.125125 |
| the two rates' disagreement | **0.013% in frequency, 1.5e-6 in mean** |
| a rising edge against the fitted period | within **0.82 samples** at 44,100, **0.75** at 48,000 (19 µs, 16 µs) |

- **The DC offset is real, 0.125 at 50% duty, and a property, not a
  defect.** Samples run 0.0 to 0.25, silence being exactly 0.0 (#49). A
  gate held on is not a tone: the game's combat hit is 19 ms of constant
  0.25. Rejected: a high-pass in `render()`, which would stop a sample
  being the exact integral of the edge list.
- **Rejected: a better-than-box filter in v1**: what separates the two pull
  rates is one sample of edge placement no filter removes.

### Underruns and resyncs

Every run prints a line when there is something to say; `--verify` prints
it always:

```
amberfolio: audio underruns=11 resyncs=0 dropped edges=0
```

- **underruns**: the next sample would have reached past the settled
  horizon. Policy: hold the last level, do not advance the cursor
  (`platform_test.cpp`'s `AnUnderrunHoldsTheLevelAndKeepsItsPlace`). A few
  at the start of a windowed run are SDL's device pulling before any
  virtual time has settled; a count that grows is a host that cannot keep
  up.
- **resyncs**: the horizon ran more than 200 ms ahead of playback. Policy:
  jump the cursor to 20 ms behind the horizon and drop the backlog. Expect
  these under `--fast` or a stalled tab.
- **dropped edges**: the ring overflowed. Should be zero; the smoke test
  asserts it.

### Volume and mute

Both hosts have them and core has nothing of them: no field in
`audio_timeline`, no ABI export, no line in a recording, because a sample
out of `render()` is the exact integral of the edge list
(`hosts/sdl/src/audio_gain.h`).

| | desktop | browser |
| --- | --- | --- |
| set by | `--volume 0-100`, `--mute`; **F11**, **F12** | a slider and a checkbox by the speed select |
| applied in | `audio_gain::apply()`, on SDL's audio thread, after `render()` | `audio-worklet.mjs`, as each output sample is written |
| crosses the thread boundary as | a lock-free `std::atomic<float>`, relaxed both ends | a `{ gain }` `postMessage`, drained between quanta |
| measured by | `hosts/sdl/tests/audio_gain_test.cpp`, `sdl-host-mutes-the-tone` | the worklet block in `hosts/web/tests/smoke.mjs` |

Four properties hold on both, each a test:

- **Unity is a no-op, not a multiply**: the same bits `render()` produced
  (`AudioGain.UnityLeavesTheDcOffsetAndTheDutyExactlyWhereTheyWere`).
- **Mute is arithmetic silence**, every sample exactly `0.0F`, including
  the level the worklet invents when it starves. Hence the gain sits inside
  the worklet: a mute on posted chunks would not silence a stalled tab.
- **A change glides** over six milliseconds; a step would be a click.
- **Neither host amplifies**: a request above 100% is clamped.

`--dump`'s WAV is captured before the gain, so a muted run still dumps its
tone; `--verify`'s `sounded` count is after it, so a muted run reports
`sounded 0`. Both hosts are silent while fast-forward is going (§15), by the
same gain, and the WAV holds that stretch whole. The report line carries `volume=muted`, or the level, only
when it is not unity.

## 4a. The Tandy chip (#404)

The Tandy 1000's sound chip sits at port C0h (`machine/tandy_sound.h`):
an SN76489-family part clocked at 3,579,545 Hz, three times the PIT's
input, with three square-wave tone voices and one noise voice, each with
a four-bit attenuation in 2 dB steps. It is write-only; a read answers
open bus. `machine/psg.h` is the chip: what a written byte means, and what
it sounds like.

**The writes are the canonical state, not edges.** Four voices at sixteen
levels would be thousands of edges a second, so the device publishes each
byte the program writes, at its tick, onto a second ring in
`audio_timeline` (`publish_chip`). `render()` runs the chip forward over
each sample's interval on the audio thread, applying each write at its
own tick, and box-filters it exactly as it does the speaker; the two are
summed. The machine thread keeps the chip's registers as device state and
the writes as a count and a running digest, which is what a checkpoint
hashes. A silent chip is exactly 0.0, so a run that never writes C0h
sounds as it did before the chip existed.

| | |
| --- | --- |
| one voice at attenuation 0 | 0.125 of full scale (`psg_voice_amplitude`); four at once reach 0.5, and the speaker's 0.25 on top still fits |
| a tone of period N | 3,579,545 / (32 N) Hz; period 0 counts as 1024 |
| noise rates 0-3 | the register shifts every 32, 64 or 128 counter steps, or at twice tone voice 2's period |
| the noise register | the NCR 8496's: sixteen bits seeded with 0x8000, each shift feeding bit 1 XOR (white AND NOT bit 5) in at the top; reseeded only by a noise latch that changes white/periodic |
| a data byte | a tone period's high six bits; after an attenuation or noise latch, ignored |

**The noise register is the one choice that matters to the ear.** The
program rewrites the noise control every 3.9 ms while a footstep sounds,
with the same white-noise mode each time and the attenuation one step
lower, timed by the PIT and so the same at every `--speed`. A chip that reseeded on each of those writes would play
only the first few shifts after a seed, over and over: a ~470 Hz buzz in
place of a footstep (#407). The Tandy 1000's NCR 8496 reseeds only when
the mode changes, so the register runs on through the step and it
sounds as noise.

**What the program sends it.** Walking in the city is footsteps on the
noise voice, about 50-90 ms each; combat uses the tone voices as well.
Nothing is written on the title and credits screens: this program has no
title music. `--dump`'s WAV holds the first minute of a run; the desktop
prints the chip's traffic at the end of any run that had some:

```
amberfolio: tandy writes=1907 dropped=0
```

`writes` is every write the program made. `dropped` is the ring
overflowing, sound the machine made and no host got, and it is a fact
about the host and not the machine: a run nobody drains (a headless
replay) drops what a window would have played, and the two hash alike
(`AudioState` in `platform_test.cpp`; `docs/replay.md` §2). It should be
zero in a window; `psg_test.cpp`'s `ChipTimeline` suite pins the
ring's rules and `PsgSynth` the waveform.

## 4b. The AdLib card (#616)

An AdLib card sits at ports 388h and 389h (`machine/adlib.h`): a Yamaha
YM3812, the OPL2, clocked at 3,579,545 Hz like the Tandy chip. 388h is
the register address on a write and the status on a read; 389h is the
register's data. `machine/opl2.h` is the chip: what a register means,
and what it sounds like. The machine has both the Tandy chip and the
card, as a Tandy 1000 with a card in a slot did.

**A program finds the card by its timers.** The status byte's top
three bits say a timer has run out, and bits 2 and 1 always read as
ones, the YM3812's own mark. Timer 1 counts every 80 microseconds and
timer 2 every 320, which are four and sixteen of the chip's samples:
96 and 384 ticks exactly. They are computed from virtual time and
never ticked, so the detection a driver makes (mask and clear, start
timer 1 from FFh, wait, read the status) succeeds at every `--speed`.
The card's interrupt line is not wired, as on the card itself.

**The writes are the canonical state**, on the same terms as the Tandy
chip's: the device keeps the register file and the two timers as device
state, and publishes each register write, at its tick, onto a third
ring in `audio_timeline` (`publish_fm`), counted and digested for a
checkpoint. `render()` runs the chip forward on the audio thread and
box-filters it with the other two. One of the chip's samples is exactly
24 ticks (49,716 Hz), so nothing rounds. A chip nobody has written is
exactly 0.0.

| | |
| --- | --- |
| channels | nine of two operators, or six and the five rhythm instruments (BD bit 5) |
| a channel's pitch | `fnum * 49716 / 2^(20 - block)` Hz, times the operator's multiple |
| a channel at full level | 4,084 of the chip's 32,768, which is 0.0623 of full scale (`opl2_amplitude` is 0.5); the nine are summed and clipped to sixteen bits |
| the envelope | 0.1875 dB a step; a rate of `4n + f` moves `(4 + f) * 2^n / 32768` steps a sample; the attack takes an eighth of what is left each step |
| the waveforms | sine, half sine, rectified sine, pulse sine; the last three need register 01 bit 5 |
| tremolo and vibrato | 3.7 Hz and 6.1 Hz triangles, each at one of two depths (BD bits 7 and 6) |

**What is not the chip** (`opl2.h` has each): the envelope's steps are
spread evenly, where the chip spreads them through a small fixed
pattern, and the negative half of a wave is the negation of the
positive, where the chip's is one unit lower. **What is refused**: a
test bit of register 01 and the composite sine mode of register 08
(bit 7) are a loud stop, `unimplemented_device`. A write to an address
that is not a register is dropped, as the chip drops it, and the OPL3 is
not here. A Sound Blaster's digitised half is §4c.

**What a program sends it.** The first two games never touch it. Secret
of the Silver Blades looks for it at every start, and **when it finds
it plays its title tune through it, whatever its configuration file
says** short of silent: about 3,600 register writes over the two
minutes of titles at `386`, no speaker edge, and nothing to the Tandy
chip. With no card that tune is on the PC speaker. In play the card
has been quiet as far as anybody has driven (the party menu, the
story's opening, the adventuring screen: 654 writes, the driver's own
start); the program's demo plays the tune again. The effects follow
the sound line: under `T`
they are on the Tandy chip, and under `A` or `P` on the PC speaker
(measured over the program's own demo: 3,092 audible writes to the
Tandy chip and no speaker edge under `T`; 3,498 speaker edges and no
audible Tandy write under `A` or `P`). So the card adds FM title music
and changes nothing else, and `T` is still what every copy is started
as. The Tandy chip is written about 950 times a second from the party
menu on with every voice at full attenuation, which is the driver
holding it silent.

```
amberfolio: adlib writes=3609 dropped=0
```

is the desktop's line at the end of a run that wrote the card, on the
Tandy line's terms. **`--sound adlib|tandy|speaker|silent`** starts a
copy as another device, for a person comparing them by ear; it is
refused for a device the program's own setup does not offer
(`launcher_configuration::sounds`) and with `--record` and `--replay`,
because a recording has no line for it. `opl2_test.cpp` pins the
waveform, `adlib_test.cpp` the card, and `AudioTimeline` and
`AudioState` in `platform_test.cpp` the ring and the state.

## 4c. The Sound Blaster

The digitised-sound half of a Sound Blaster 1.5 (`machine/sound_blaster.h`):
base 220h, IRQ 7, DMA channel 1, DSP version 1.05. With it comes the one
channel of the 8237 it needs (`machine/dma.h`), and the interrupt
controller's line 7 (`machine/pic.h`). **It is on no machine unless the
wiring fits it**, before the first step: `wired_machine::fit_sound_blaster()`
on the desktop, `reference_devices::fit_sound_blaster()` behind the ABI.
Without it those ports are open bus and nothing about a machine or its
hash is different.

| port | |
| --- | --- |
| 226h | bit 0 up and then down resets the DSP, which says AAh 100 microseconds later |
| 22Ah | the next byte the DSP has said |
| 22Ch | a command or a parameter; read, bit 7 is busy: during a reset, and for the first half of each sample of a block |
| 22Eh | bit 7, a byte waits; reading it lowers the interrupt line |
| 02h, 03h, 83h | channel 1's address, count and page |
| 0Ah, 0Bh, 0Ch | its mask, its mode (49h and no other), the flip-flop |

**The commands** are 14h (play a block over DMA), 75h (the same of a block
Creative's 4-bit packing made, a level and then two samples a byte, which
is what every sound effect of The Dark Queen of Krynn is), 40h (the time constant:
a sample lasts 256 less it, in microseconds), D0h and D4h (pause and
continue), D1h and D3h (output connected or not), E0h and E1h (identify,
version) and F2h (raise the interrupt, by which a driver finds the line).
**What is refused**, with a loud stop: every other command, the direct
DAC, recording, the other packings and the later cards' among them; a time constant above
213, which is faster than the part's 23 kHz; and on the DMA side another
mode, another channel, a page past the first megabyte, and ports 08h,
09h, 0Dh, 0Eh and 0Fh.

**A block of N bytes ends N samples after the command**, at the tick:
byte k is read from memory at `floor(k * period)`, and the interrupt is
one sample after the last. Samples are published at their ticks onto a
fourth ring in `audio_timeline` (`publish_pcm`), and `render()` takes the
mean of the level over each output sample, as it does the speaker's, and
puts it through a two-pole low-pass at `pcm_corner_hz`, where the card has
its own. Full travel is `pcm_amplitude`, 0.35: a tune uses a few of the FM
chip's nine channels and an effect the whole of its travel. The level is held between bytes and after a block. The audio
state has the count and the digest of every sample, and only once there
has been one.

**The FM chip answers at 388h and 389h only** (§4b), where the card has it
at 228h and 229h too. Those two, and the optional C/MS chips' 220h to
223h, are open bus, with the usual one notice each.

```
amberfolio: sound blaster samples=9000 dropped=0
```

is the desktop's line, on the other two's terms; connecting and
disconnecting the output count as one each. `sound_blaster_test.cpp` and
`dma_test.cpp` are the tests, `pic_test.cpp` has the second interrupt
line, and `AudioTimeline` and `AudioState` in `platform_test.cpp` the ring.

---

## 5. The wasm host

`ctest --preset wasm` runs the module under node, headless: the ABI's
export list, the embedded demo's framebuffer hash and key echo, the
filesystem path a player's directory travels (#84), the driver below and
the worklet's underrun policy (#108). The browser half is §3.

```sh
cmake --build --preset wasm
python3 scripts/serve-web.py
```

### The release bundle

`scripts/release-bundle.sh` stages fourteen files from the module,
`hosts/web/page/` and `data/`, the OCR engine when the tree has one, plus
`SHA256SUMS` and `manifest.json`. `scripts/test-release-bundle.sh` is its
self-test.

| file | what it is |
| --- | --- |
| `amberfolio.wasm` | the module |
| `amberfolio.mjs` | the Emscripten glue |
| `host.mjs` | the `Machine` façade over the ABI |
| `app.mjs` | the dev page's run loop |
| `audio-worklet.mjs` | the speaker worklet |
| `picker.mjs` | the directory picker |
| `journal.mjs` | the journal store and ingestion; `host.mjs` imports it (#229) |
| `persist.mjs` | what the page keeps between visits, in IndexedDB (#381) |
| `toggle-panel.mjs` | the panel's rows and the stored choice (§8); `app.mjs` imports it (#383) |
| `picture.mjs` | the picture put on a canvas (§16); `app.mjs` imports it (#718) |
| `documents.mjs` | the document control's two outcomes (§9); `app.mjs` imports it (#384) |
| `sidecars.mjs` | the one question the page asks before writing beside a save (§2b, #385) |
| `editions.mjs` | the reader over the table below; `app.mjs` imports it (#207) |
| `editions.json` | what this build recognises and what each edition is made of (#207) |
| `vendor-tesseract.tar.gz` | the browser's OCR engine, when the tree has one (#287) |

Not `index.html`: the release is the emulator, not the page.

**The OCR engine rides as one tarball** (#287). `journal.mjs` refuses a CDN
and reads one library version's output shape, so which tesseract.js a page
serves is a fact about the bundle rather than a site's choice. The
`vendor/tesseract/` directory the wasm CI job stages
(`scripts/fetch-ocr-engine.py`, digests in `scripts/ocr-engine.sha256sums`)
is attached as `vendor-tesseract.tar.gz`, listed in `SHA256SUMS` and
described in `manifest.json` under `engine` — the asset's own digest and
size, the library and its pinned version, `unpacksTo`, and a digest per
file so a consumer can check what it is about to serve as well as what it
downloaded. Its entries are `vendor/tesseract/...`, so unpacking it beside
the bundle puts the engine where `ENGINE_URL` looks; a site serving under
`<origin>/emulator/<tag>/` then passes that path to
`loadEngine({ url })` and no request leaves the origin. About 13 MB as the
tarball and 32 MB unpacked, and a visitor who never picks a journal fetches
none of it — `loadEngine()` is called at an ingestion, not at page load. A
build tree that fetched no engine stages without one and says so, and the
manifest then has no `engine` key at all, the same way it has no `abi` key
for a tree older than the declaration.

```json
{
  "engine": {
    "name": "vendor-tesseract.tar.gz",
    "sha256": "…", "size": 0,
    "library": "tesseract.js", "version": "…",
    "unpacksTo": "vendor/tesseract/",
    "files": [ { "name": "vendor/tesseract/tesseract.min.js", "sha256": "…", "size": 0 } ]
  }
}
```

**Which `journal.mjs` exports are a page's** (#288). A consumer that pins a
tag transcribes the module's surface, so the file's own top comment splits
it into three: *a page's* — the ingestion and the reader's questions
(`loadEngine`, `ingestJournal`, the citation helpers, `journalText`,
`correctJournalEntry`, `clearStore`, `troubleName`, `JOURNAL_OK`); *the dev
page's drawer and panel* — how this repository's page happens to keep a
store in `localStorage`, plus the #301 cheat, which another host need not
copy; and *apparatus* — what `tests/smoke.mjs` and the tooling look inside
with, which is no promise. The store's own six are in none of them: they
are `Machine` methods (below).

### The edition table (#207, #396)

`editions.json` is what this build recognises, as data, before anything is
loaded. A row is a **release**: what one seller ships. Per row: an `id` a
roster keys on, the release's own `name` and a sentence `about` it, the
file that `boot`s it, that file's SHA-256 as `fingerprint`, the `install`
directory, and the `artifacts` a copy is made of.

```json
{
  "schema": "amberfolio.editions/2",
  "editions": [
    { "id": "por-store", "name": "…", "about": "…", "boot": "START.EXE",
      "fingerprint": "…", "install": "\\POOLRAD",
      "artifacts": [
        { "kind": "file", "name": "START.EXE", "required": true, "size": 0, "sha256": "…" },
        { "kind": "configuration", "name": "POOL.CFG", "required": true },
        { "kind": "document", "document": "journal", "required": false,
          "about": "…", "sha256": "…" }
      ] }
  ]
}
```

**Two rows, one program image.** `por-store` is the release sold on GOG
and Steam, whose two installs are byte-identical in every program and
data file; it is first, and it is the baseline. `por-archive` is a
third-party repack of the same program, the copy the session library was
recorded on (`tests/sessions/party.session` pins it and
`edition_facts_test.cpp` checks the row against it). Both boot the same
START.EXE, so `machine::known_editions()` has one row and this table two
with one `fingerprint`; a row's `name` is the release's, not the machine
edition's. The repack differs from the store release in GAME.OVR (two
bytes, in the copy-protection overlay; `docs/seams.md` §5), in the
CFG.C, CFG.EXE and POOL.BAT only it ships, and in `install`.

**`curse-steam` and `curse-gog` are a second program**: Curse of the
Azure Bonds (v1.3) as Steam and GOG sell it, so `machine::known_editions()`
has a second row and this table two more with one `fingerprint`. Every
program and data file of the two is byte-identical. They differ in
`install` (Steam's launcher mounts the copy at `C:\CURSE`, GOG's DOSBox
mounts the game folder as `C:` itself), in the `CURSE.CFG` each ships
(Steam's names `T` and `C:\CURSE\SAVE\`, GOG's `P` and `C:\SAVE\`), and
in the saved games each ships in `SAVE` (Steam slots A and B, GOG slot
A), which are not artifacts. So each row's configuration artifact
carries the **digest its seller ships the file with**: a copy whose
`CURSE.CFG` still has those bytes counts it toward that row, and one
whose player has changed it ties and gets the earlier row, Steam's.

**`secret-steam` and `secret-gog` are a third program**: Secret of the
Silver Blades (version 1.30, of May 18, 1990) as Steam and GOG sell it,
so `machine::known_editions()` has a third row and this table two more
with one `fingerprint`. Each is forty files and `BLADES.CFG`, and every
one of the forty is byte-identical between the two. They differ as
Curse's two do: in `install` (`C:\SECRET` on Steam, the root on GOG),
and in the `BLADES.CFG` each ships (Steam's names `T`, the mouse and
`C:\SECRET\SAVE\`; GOG's names `A`, the mouse and `C:\SAVE\`), whose
digest each row carries. Steam ships saved games A and B in its save
directory. **GOG ships saved game A beside the program, not in the
`SAVE` directory its configuration names**, which it ships empty, so the
program's `LOAD SAVED GAME` finds nothing on that copy as sold. Saved
games are not artifacts. Its key card is its own (§11). Its party menu's
`ADD CHARACTER TO PARTY` offers `CURSE` beside `SECRET`, and lists the
Curse of the Azure Bonds characters (`.GUY` files) in its own save
directory (`docs/playable-secret.md` leg 5): bringing a party over is
putting those files there, which neither host does for a player.

**`pools-steam` and `pools-gog` are a fourth program**: Pools of Darkness
(version 1.10) as Steam and GOG sell it (#692), so
`machine::known_editions()` has a fourth row and this table two more with
one `fingerprint`. Each is forty-eight files and `POOL4.CFG`, and
forty-seven of the forty-eight are byte-identical between the two. They
differ in `install` (`C:\DARKNESS` on Steam, the root on GOG); in the
`POOL4.CFG` each ships, whose fourth line is the save directory
(`C:\DARKNESS\SAVE\` and `C:\SAVE\`) and whose digest each row carries;
and in `START.BAT`, which is a file and not a configuration: GOG's has one
more line than Steam's, `EXIT` (`docs/machine.md` §8). So a copy whose
player has changed `POOL4.CFG` is still told apart, which the other
games' are not. Steam ships saved games A and B and GOG saved game A, each
in the `SAVE` directory its configuration names, so both load as sold.

**`tithe` is an original demo program**, The Candle Tithe, and the row that
has least in it: nine files at the root, no configuration file, no document
and one release. They are the program, its seven `.DAT` files and
`AFJOURN.TXT`, the journal it brings with it (`docs/journal.md` §6b);
`JOURNAL.TXT`, the same journal for reading without a machine, is no part of
the row. It wants a Sound Blaster (§4c) and starts at `386`.

**`install` is the directory of the machine's filesystem the copy's files
live in, which is also the DOS current directory when the program is
loaded.** DOS spelling, from the root: `\POOLRAD` for the store release,
where both storefronts' own launchers mount the copy and change into it
before running START, and `\` for the repack, which is where every
existing player's copy already is; `\CURSE` for Curse on Steam and `\`
on GOG; `\SECRET` for Secret of the Silver Blades on Steam and `\` on
GOG; `\DARKNESS` for Pools of Darkness on Steam and `\` on GOG. Each
launcher writes its own configuration file naming paths under that directory.

An artifact is one of three `kind`s. A `file` carries a name, a size and a
digest. A `configuration` file carries a name, no size, and a digest only
as its seller ships it (every row's but Pool of Radiance's, above): it is
POOL.CFG, CURSE.CFG, BLADES.CFG or POOL4.CFG, which each seller's launcher writes for its own
install (GOG's POOL.CFG is 35 bytes, Steam's 40, the repack's 24), so a
player's copy carries whatever theirs wrote. A `document` is something the player *holds*
rather than something the machine runs (`machine/document.h`), so it
carries a digest, an `about` and which `document` it is, and never a
filename — a player's own PDF is called whatever they called it. Both
Pool of Radiance rows carry the same documents, because both run the
same program.

**`required` means the copy is incomplete without it.** Every file a
release ships is required, its configuration file, where its program reads
one, is required by name, and no document is, which is PLAN.md §2's policy exactly: the
binaries are the one artifact nothing runs without, and a missing
document leaves its enhancement unavailable and changes nothing else. A
row lists only what that release ships, so a store copy is never stopped
over a file only the repack has. **The save directory is not an
artifact**: the program makes it itself (INT 21h AH=39h) the first time
it saves, so a copy without one is complete. The saved games a store
ships beside its files are not artifacts either; they are the player's
state from the first save on. `required` does not claim the machine
*opens* every required file — which of them this emulator ever reads is
not a fact anybody here has measured, and a table that guessed would tell
a player their copy was fine when it was not.

**One table, three readers.** `data/editions.json` is the table.
`hosts/common/CMakeLists.txt` compiles it into the arrays behind
`host::edition_requirements_table()` at configure time, so the desktop
host and the module carry it with no fetch; `release-bundle.sh` attaches
the file itself beside `manifest.json` and lists it in `files`, so a page
renders the checklist while the wasm is still downloading and a site
generates its edition roster without running anything;
`hosts/web/page/editions.mjs` is the reader a page uses. Adding an edition
is editing the JSON. The `schema` is a version and every reader refuses
one it does not speak, the configure included.

**Files are matched on the digest, never on the name**, in both
implementations. A renamed file still matches; a file carrying a required
artifact's name with different bytes matches nothing, so it is reported as
unclaimed while the artifact it is not is reported as missing, and those
two lines together are the fact a player can act on. **A configuration
file is matched on its name** (the last path component, any case), and
only once a row has been chosen by digest, so a lone POOL.CFG names
nothing; one that carries its seller's digest also counts toward its row
when a file of its name has those bytes. The closest row is the one the most offered files belong to by
digest, the earlier row on a tie: a store copy matches `por-store`
complete, the repack's disk matches `por-archive` complete, a set
holding only files both ship names the baseline, and a Curse copy with
its seller's `CURSE.CFG` matches that seller's row.
`host::find_requirements(fingerprint)` answers the first row for a
fingerprint, which is the baseline; which release a particular copy *is*
is a question about its other files, and the match is the answer.

`host::match_edition()` and `matchEdition()` answer the closest edition,
what matched, which required artifacts are missing, and which offered
files nothing claimed. On the unrecognised path the desktop host prints
all of it — `edition closest <name> - N of M required artifact(s) here`,
`edition missing <name>`, `edition looked at <path> <size> sha256=…` — and
the dev page appends the same lines to its console. An edition nobody has
fingerprinted yet is a first-class answer (`machine/edition.h`), and that
last line is what a request to add one has to carry.

**No ABI call, and no version moved.** The matching half needs the table
and both hosts have the table: the page reads the asset it fetched, the
module and the desktop host read the arrays compiled into them. Nothing
joined the export list.

### 5a. A program being written (`--treat-as`)

An edition is a fingerprint, and a program still being written has another
at every build: no row names it, so it gets no Sound Blaster, no speed of its
own and no seam. `--treat-as WORD`, on the desktop host and on the headless
web driver, loads it as the edition `WORD` names. Everything looked up by
fingerprint is then that edition's: the card, the speed, the seams, the
key card, the save layer.

```sh
amberfolio build/disk TITHE.EXE --headless --no-config --treat-as tithe --steps 50000000 --dump out
node drive.mjs build/disk TITHE.EXE --treat-as tithe --frames 600 --press Enter@60 --dump out
```

Nothing checks that the addresses those tables hold are true of the file, so
both hosts say what it is on stderr, whether or not anything else is quiet:

```
amberfolio: *** TREATED AS tithe (The Candle Tithe), WHICH IT IS NOT ***
amberfolio: *** TITHE.EXE has sha256 <its own>
amberfolio: *** that edition's is <the row's>; every fact used below is about that file and unchecked on this one
```

A recording names its program by fingerprint and has no line for this, so
the flag is refused with `--record` and `--replay`, and core refuses to
write or check one for such a run (`seam_engine::stands_in()`). It is not
remembered, no config key says it, and the dev page has no control for it.
Without it nothing about a run is different. The door is
`launch_program()`'s last argument in core and
`af_machine_load_from_vfs_as` in the ABI.

### What a serving page has to know (#211)

- **Single-threaded, through 1.0.** No `-pthread`, no shared memory, no
  `SharedArrayBuffer`, no worker pool; the AudioWorklet receives each chunk
  by `postMessage()` with its buffer transferred (`audio-worklet.mjs`;
  `machine/platform.h`'s "one thread, any thread"), and
  `af_machine_run_until()` and `af_machine_render_audio()` are both called
  on the main thread. A route serving this module therefore needs neither
  `Cross-Origin-Opener-Policy: same-origin` nor
  `Cross-Origin-Embedder-Policy: require-corp`, and stays embeddable. If
  that changes both headers become mandatory.
- **The ABI states its version in the manifest, before anything is
  loaded.** `af_version()` is the build (`project(VERSION ...)`), not the
  contract; the contract is `AF_ABI_VERSION_MAJOR`/`AF_ABI_VERSION_MINOR`
  in `core/include/amberfolio/abi.h`. `scripts/release-bundle.sh` reads
  those, and the export list out of the `set()` block in
  `hosts/web/CMakeLists.txt` that feeds `-sEXPORTED_FUNCTIONS`, into
  `manifest.json`:

```json
{
  "version": "0.3.0",
  "abi": { "major": 1, "minor": 1 },
  "exportsDigest": "sha256:5f2b1c…",
  "sourceCommit": "a827d9ea…",
  "files": [ { "name": "amberfolio.wasm", "sha256": "…", "size": 0 } ],
  "exports": [ "_main", "_malloc", "_free", "_af_version", "…" ]
}
```

**The bump rule, and the surface it is about (#375).** `major` moves when
an entry point is removed, renamed or changes meaning; `minor` when entry
points are added and nothing that was there changed. That surface is the
**module's**, not this header's alone: `hosts/web/CMakeLists.txt`'s own
`af_web_*` exports sit in the same `exports` block as `abi.h`'s functions,
a consumer calls both kinds without being able to tell them apart, and a
rename or removal of either moves these numbers — `abi.h` says so at
`AF_ABI_VERSION_MAJOR`'s own definition, in exactly those words. A loader
compares `major` against what it was written for and refuses before
fetching the module.

The ABI moved as follows (`abi.h` has the whole list, now at 3.11): 1.1 added the two doors below (#228, #229), 1.2 added
`af_machine_code_wheel_answered` and `af_machine_set_code_wheel_answered`
(#291), 1.3 added `af_web_journal_part_begins_paragraph` (#361), which is
how a fragment boundary that is a paragraph break reaches the page that
joins the pieces (`docs/journal.md` §5), 1.4 added the ten
`af_machine_save_layer_*` calls (#208), which are where a host learns
which of the files on the machine's filesystem are the player's (§6), 1.5
added the eighteen `af_screen_keyboard_*` calls (#377), which are the
layouts and the navigation model of the keyboard both hosts paint on the
screen (§7), and 2.0 corrects a bump 1.3 owed and did not take:
`v0.5.0` renamed `af_web_automap_store` to `af_web_save_sidecars` (#351),
squarely the module's surface the rule above covers, and declared that
minor. `v0.4.0` shipped 1.2 and `v0.5.0` shipped 1.3 — neither tag's own
manifest is rewritten by this correction; the running number moves from
here instead (#375). 2.1 adds `af_machine_document_kind_at` (#384), which
is what a page needs to say about a presented document what the desktop
host says about it: the kind, beside the name it already had (§9). 2.2
adds `af_web_journal_reads_own_text` and `af_web_journal_read_text`, how a
page ingests a journal typeset as text with no OCR engine, and
`af_web_journal_text_probe_bytes`/`_size`, the synthetic document that is
checked against (#398, §9); two `journal_trouble` codes joined the end of
that enum.
It also adds `af_machine_set_current_directory`, `af_machine_current_directory`,
`af_machine_save_directory` and `af_machine_save_directory_trouble`
(#397, §2c): the directory a program starts in, and where it saves. The
`af_machine_save_layer_*` calls kept their names and their answers on the
archive release; on another layout their rows follow the save directory
the copy names (§6). 3.1 adds `af_web_key_card_json` (#427, §11). 3.2
adds `af_machine_text_entry` (#504, §12). 3.3 adds
`af_machine_scene_json` (#520, §13). 3.4 adds a seam's one number (#531,
§8): `af_machine_seam_setting_name` (its name or unit),
`af_machine_seam_setting_limit` (minimum, maximum, step, initial),
`af_machine_seam_setting` (its value now) and
`af_machine_seam_set_setting`, which refuses a value outside the bounds
rather than clamping it. The value is configuration and outlasts
`af_machine_reset`. 3.5 adds `af_web_journal_store_program` (#584): the
fingerprint of the program the tab's journal store is the journal of, as
`af_machine_program_fingerprint` spells the one a machine is running,
which is what a page keys a kept store by so that each game has its own
(`docs/journal.md` §6). 3.6 adds the mouse (#683, §14):
`af_machine_set_mouse` and `af_machine_mouse`, `af_machine_post_pointer`
and `af_machine_post_mouse_button`, and `af_machine_mouse_cursor_shown`.
A page that never plugs one in has the machine it had. 3.7 adds
`af_machine_edition_speed`, the speed the loaded program's edition starts
at (§5), and the palette is 256 entries long, for a program that draws a
byte a pixel. 3.8 adds `af_machine_attention`, whether the program is
fighting or holding a line up to be read (§15). 3.9 adds
`af_machine_load_from_vfs_as`, the load as a named edition (§5a). 3.10
adds `af_web_journal_part_text`, what a piece of a scan says given what the
page's engine read in it (`docs/journal.md` §3c). 3.11 adds the picture a
host shows (#718, #719, §16): `af_machine_picture_compose`,
`af_machine_picture`, its `_width`, `_height` and `_palette`, and
`af_machine_picture_to_frame` for a pointer over it;
`af_machine_picture_fine`, `_fine_changes` and `_draw_fine`, the part of it
that is as fine as the window; and
`af_machine_seam_view` and `af_machine_seam_starts_on`, which seams are
about it and which of them a page turns on by itself. Nothing that was there
changed: a page that calls none of them shows the frame it showed. 3.12 adds
`af_machine_set_picture_width` (#724, §16), how wide the `widescreen` picture
is; a page that never calls it has the 424 pixels it had.

**`exportsDigest` does not depend on anyone having bumped the right
number.** It is the sha256 of the `exports` list, sorted and
newline-joined so a harmless reordering of the CMake block does not move
it, generated by `release-bundle.sh` from the same list `exports` is —
never a second one kept in step by hand. `major`/`minor` says whether a
loader *should* still work; `exportsDigest` says whether the surface it
is about to fetch bytes for is the surface a pinned digest names, catching
an add, a remove or a rename in one comparison, before a byte of the
module is fetched. It would have caught #375 by itself: 1.3's export
count went *up* by thirteen the same release a name left, which is
exactly what a count cannot see and a digest of the names does.

`scripts/test-release-bundle.sh` refuses a release whose header talks about
the version without defining one, whose export block has moved out from
under the parser, or whose `exports` lack `_af_version`. Deliberately not a
refusal: a tree with no `AF_ABI_VERSION_*` (`release.yml` bundles older
tags) stages with a notice and **no `abi` key**, read as "older than the
declaration", never as 1.0. `exportsDigest` carries no such exemption —
it is generated from the export list alone, which every tree this script
stages has.

### The two doors (#228, #229)

**`af_machine_vfs_generation()`** is a monotonic counter, so a write-back
loop need not walk `\SAVE\` per frame. `Machine.vfsGeneration()` is the
page's spelling; `tools/drive.mjs` prints it beside `--vfs-list`. It moves
for a write that landed bytes, a create, a truncate, an unlink and a mkdir,
by the program through INT 21h or by a host through `vfsPut()`,
`vfsRemove()` or `vfsClear()`; not for an open, read, seek, close,
`exists`, `stat` or listing. Not an mtime, and one host call can move it
more than once. `machine/vfs.h` states the rule, those five being
non-virtual wrappers there.

**`af_web_journal_store_changed()` / `_clear_changed()`** say whether the
journal wants saving. Every write to `host::journal_store` raises the flag,
corrections included; reading a store in does not. **The lowering is the
caller's**, a store not knowing whether `localStorage` took the bytes.
Both, plus `journalStoreWrite`, `journalStoreRead` and `journalStoreStats`,
are `Machine` methods over `page/journal.mjs` — and so, since #288, is
`journalSeenRestore()`, the store's *read log* into the machine the reader
draws from. `journalStoreRead()` puts back only the text; before #288 the
log went back through `journal.mjs`'s module-level `restoreSeen(module,
handle)`, so a page built on the facade alone lost every `*` on reload.
Call it after `journalStoreRead()`; twice is harmless. Neither adds an
entry point, so the ABI version does not move.

### Running your own copy in a browser

**start** runs the embedded demo; **run your own copy** takes a dropped or
chosen directory, a program, and **boot**. What the page keeps between
visits is below; onboarding beyond this is M6's (#265).

- Paths are decided in core: every one crosses the ABI as the player's own
  text and goes through `machine::canonicalize()`. The picker keeps
  `webkitRelativePath` (#146), `/` and `\` are one separator here, and core
  makes the directories, so a copy with a `\SAVE\` arrives with its slots.
- One folder dropped alone is the disk, as a chosen one is: its name comes
  off. Several things dropped together are what was in a folder, so each
  sits at the root under its own name and a dropped directory's name is
  in front of what it holds (#625, `readDropped()` in `page/picker.mjs`).
- The program select lists what landed on the machine's filesystem, as
  core spells it (`\CURSE\START.EXE`), programs first, at a drop and at a
  visit after one alike. It opens on the program last booted when that is
  still listed, otherwise on the file the copy's edition boots, otherwise
  on the first (#626, `programChoice()` in `page/editions.mjs`). A
  remembered name that is not a listed spelling is resolved by core:
  `vfsFingerprint()` says what bytes it reads as, and the one option
  holding them is chosen.
- A refused file says which kind (#158): a path DOS could never name is
  skipped, and one the filesystem had no room for is `AF_NO_ROOM` with its
  own console line, being a hole in the disk about to be booted. Both hosts
  use `describeSkip()` in `host.mjs`.
- The stop report is the desktop host's text (`machine/report.h`).
- Cursor keys: the arrows, Home/End, Page and Insert/Delete are the
  enhanced board's cursor pad, each its keypad twin's scancode plus `0x20`
  (`keyboard.h`, #517). The BIOS answers them with the keypad's
  navigation word whatever Num Lock says, so turning Num Lock on to type
  digits on the keypad leaves the arrows moving. Both hosts map them this
  way (`hosts/web/tests/smoke.mjs`, `keymap_test.cpp`).
- Losing the keyboard releases the keys (#313): on the window's `blur` and
  on the tab going hidden the page posts a break for every key it still
  holds a make for, in ascending scancode order, through `postKey()` like
  any `keyup` (`HeldKeys` in `host.mjs`, checked by `smoke.mjs`).
- The speed preset is a control, not a build option (#107, #108), with the
  same four names as `--speed`, and the one a person chose is on it again
  at the next visit (#626, `storedSpeed()`). Until somebody chooses, a boot
  puts it on the edition's own (`editionSpeed()`), which is not remembered; the volume slider and mute
  box are the page's (#148), applied inside the worklet (§4).
- The mouse is a checkbox beside them (#683, §14), read when a run
  starts and not after. Ticked, the canvas is the pad: pointer events
  over it are the machine's pointer and its two buttons, a finger
  included, and the page's own pointer goes away over the canvas while
  the program draws its cursor.
- The code wheel's line says what the program will do (#629,
  `codeWheelLine()` in `host.mjs`): a copy that has answered is not asked
  while the `code-wheel` seam is on, and is asked while it is off, and the
  line and the boot's console line follow the seam.

### What this browser keeps (#381)

One IndexedDB database, `amberfolio`, version 1, four object stores, all
of them out-of-line keyed. `hosts/web/page/persist.mjs` is the whole of
it; `app.mjs` uses it and no other file knows the schema.

| store | key | value | written |
| --- | --- | --- | --- |
| `disk` | the file's canonical path (`\SAVE\SAVGAMA.DAT`) | its bytes | at the drop, and for a `config` row that changed |
| `play` | the same | the same | when `af_machine_vfs_generation()` moves |
| `text` | the `localStorage` key it had; a journal store's has the fingerprint of the game it is the journal of after it (#584) | one string | at an ingestion, a correction, a *Forget*, an answered code wheel |
| `settings` | a name | JSON | the program last booted, as the filesystem lists it; the speed last chosen (#626); whether this build may keep sidecars beside the saves (#385, §2b); the seams turned on in the panel, the two about the picture turned off there, and the numbers given them (§8) |

**The save layer draws the line between the first two** (§6). On a
generation change the page walks `vfsList()` and asks
`Machine.saveLayerOf()` about each path: a `config` row is the program's
settings and goes back into `disk`, every other row it claims is the
player's and goes into `play`, and a path it claims not at all is a game
file already in `disk`. A path the layer does not claim *and* nobody
dropped is §6's honest failure — a file that appeared during a run and
that the table does not name — so it is reported and **not** kept.
**No save layer, nothing written**: a program this build has no table for
answers `null`, and §6's rule for that answer is to persist nothing
rather than persist a guess, so the write-back is not armed at all and
the page says so.

- **The generation counter is what makes it cheap** (#228). One integer
  per readout tick; the walk happens only when it differs. Half a virtual
  second rather than every frame, because what moves it is a save writing
  thirteen files over several frames and a walk per frame would be twelve
  write-backs of a half-written slot to reach the one that matters. The
  run's end takes one more.
- **A save that removes a file removes the record.** §6: a save over a
  smaller party unlinks the items file of a member who now carries
  nothing, so the write-back deletes what the store holds and the disk no
  longer does.
- **The reads are `vfsList()` and `vfsGet()`** — the doors #170 opened
  and the page had never called. What goes in is what actually landed on
  the filesystem, spelled the way core canonicalized it, so putting it
  back reaches the same paths.
- **The journal moved off `localStorage`.** The store, its read log and
  the code wheel's answered copies are records in `text`, under the names
  they had in the old drawer; what an older visit left there is copied
  across on the first open and left where it was. `journal.mjs`'s store
  functions are unchanged and still synchronous — they are called before
  anything can look at the store, where a database cannot answer — so the
  page reads the records once and hands them a `cacheDrawer()` over them,
  and reports what the database said about the write a moment later.
- **A second drop replaces the copy and keeps the saves.** Two
  installations in one filesystem is not a state any real machine has, so
  `disk` is emptied and rewritten; a party is the player's whichever copy
  it was made on, so `play` is left alone. *Forget everything* is how it
  goes.
- **Nothing here is machine state.** Everything crosses the ABI through
  `vfsPut()`/`vfsGet()` and the store doors, and none of it reaches the
  serialization or a recording's checkpoints (`docs/replay.md` §2). The
  bookkeeping — the generation last seen, which records the drawer owes —
  is the page's.
- **Nothing here turns a seam on.** Seam state is configuration and is
  safe to persist, but off-by-default has to survive persistence: a choice
  made in the panel (§8) is applied through the same `seamEnable()` a click
  takes, with the refusal reported, and a record that is not a list of
  names is no choice.
- **The sidecar answer is three-state** (§2b). `save-sidecars` in
  `settings` is `true`, `false`, or *not there* — and *not there* is not
  a `false`: it keeps the sidecars off and leaves the question to ask.
  Anything that is not exactly `true` or `false` reads as unanswered, so a
  record from a later build is a question rather than a permission
  (`page/sidecars.mjs`). It is applied once, at the boot, before
  `loadFromVfs()`; the panel's two buttons record it.

**Quota is a report, not an exception.** A write that a browser refuses —
`QuotaExceededError` or anything else — aborts its transaction, and the
page prints `NOT kept: <what> (<size>) - <error>.` with what
`navigator.storage.estimate()` says the origin is using, that nothing
already kept was touched, and what to do about it. The flag that says a
store has moved (`af_web_journal_store_changed`,
`af_web_code_wheel_store_changed`) is lowered only once the bytes are
somewhere, and a refused record stays owed, so the next write tries
again. A browser that keeps nothing at all — a private window, site data
blocked — is a sentence on the page and not a failure to load.

**Forgetting.** The per-thing controls are where they were: *Forget it*
for the journal (the record and the module's own store), *Ask me again*
for the code wheel. *Forget everything* deletes the database, removes
what the old `localStorage` drawer still holds, clears the module's two
stores, and — only when nothing is running — empties the machine's
filesystem too. It says how many files of each kind there were, because
a saved game is the one thing it cannot give back.

### Driving the page in a real browser

Some of §3's list — the persistence above, the on-screen keyboard, a
worklet's fade — can only be looked at in a browser, and a headless one
over the DevTools protocol needs no dependency at all: Node's global
`WebSocket` against `http://127.0.0.1:<port>/json/list`.

```sh
python3 scripts/serve-web.py --config Debug --port 8381
msedge --headless=new --remote-debugging-port=9333 --remote-allow-origins=* \
  --autoplay-policy=no-user-gesture-required \
  --user-data-dir=<somewhere of your own> --no-first-run about:blank
```

Three rules, because two of them cost somebody their open windows:

- **Always `--user-data-dir`, and one nobody else is using.** Without it
  the browser may attach to the person's already-running instance rather
  than starting its own, and everything below then applies to *their*
  windows.
- **Close only what you started**: `Browser.close` on the connection you
  hold, or the PID you kept. Never by process name — this is somebody's
  desktop.
- **If the port answers and you did not just start something, move**, do
  not clear it.

`--autoplay-policy=no-user-gesture-required` is not optional: without it
`run()` hangs at `audioWorklet.addModule`, the machine never advances, and
every keystroke silently echoes nothing.

### How the page keeps time

`requestAnimationFrame` fires at the display's refresh rate. Rejected: one
60 Hz frame of virtual time per callback, because it ran the machine at 4x
on a 240 Hz display (#157). `pacedAdvance()` in `host.mjs`, a pure
function, takes the callback's `DOMHighResTimeStamp` and answers where
elapsed real time says virtual time should be. The picture is drawn when
`composePicture()` says it is a new one (§16).

- **The catch-up is clamped at a tenth of a second, and what is past the
  clamp is dropped, not banked.** Virtual time falls behind and stays
  behind, which is what makes a browser that cannot keep up settle rather
  than diverge. The readout adds `stalls=N` when it has happened.
- **Fast-forward is a `rate` on the same function** (§15): it multiplies
  the elapsed time and leaves the clamp alone, so a page at sixty callbacks
  a second reaches six times the wall clock and one that cannot keep up
  settles at what it can. A clamped callback while it is going is not a
  stall. Off by default.
- `hosts/web/tests/smoke.mjs` drives `pacedAdvance()` with a synthetic
  clock: 100 callbacks at 240 Hz advance the same virtual time as 25 at
  60 Hz, plus the clamp, a first callback, a backwards clock and the
  callback after a stall.

### What day the page says it is (#320)

The wall clock is a **seed and never a callout**
(`af_machine_set_wall_clock()`): a host says "at this tick the clock read
this", and every later read (INT 21h AH=2Ah and 2Ch, and so every journal
row's stamp) is that instant plus virtual time. `wallClockFields()` in
`host.mjs` is the conversion, pure so `tests/smoke.mjs` can drive it:
`Date` months from zero to DOS's from one, milliseconds floored to
hundredths, years outside 1980-2099 refused. **Local fields, not UTC.** No
control on the page; the desktop host has `--wall` because the seed is
machine state (`docs/replay.md` §6).

**Seeded twice, and the second one is the one that counts** (#343).
`ensureMachine()` seeds it after `reset()`, which carries a seed across,
and the run loop seeds it again at the tick it is about to start stepping
from — where the desktop host has always taken its one, before the first
instruction. A page makes its machine on whichever gesture comes first and
does not step until **start** or **boot**, so without the second seed every
second in between — choosing a directory, ingesting a journal, reading the
code wheel — is wall time the clock never sees. A seed is an origin, not a
correction, so that gap does not close later: the whole journal listing
reads that many minutes stale for the rest of the session, which is what
#343 reported. The first seed stays because *Cite them all* stamps rows off
this clock and can be pressed on a tab that has booted nothing (#352's
shape, in a browser).

### What a browser run says about itself

The diagnostics sink (`machine/diagnostics.h`) does not cross the ABI. What
crosses is formatted in core by `machine::format_diagnostic()`, one line
per record; `machine/log.h` keeps the last few kilobytes,
`af_machine_read_log()` hands them over, and the SDL host renders the same
function's output to stderr, so a line is identical on both hosts.

- The log is not machine state: `af_machine_reset` leaves it alone, and
  `af_machine_clear_log` is the host's broom.
- `af_machine_set_trace` owns the trace ring and the service-call and
  file-event streams, as `--trace` does; notices and seam transitions are
  always kept, and `af_machine_trace_report` renders the ring.
- A traced browser run is a sample plus a count: a line that will not fit
  is dropped whole and counted. Take full traces on the desktop.

### Driving it headlessly: `tools/drive.mjs`

```sh
cmake --build --preset wasm-release
node build/wasm/hosts/web/Release/drive.mjs <dir> <PROGRAM.EXE> [options]
```

The dev page's run loop with the browser taken out: the same `host.mjs`
`Machine`, audio pull and log drain, over a directory walked as the SDL
host walks one (#146). Source: `hosts/web/tools/`; the build places it
beside the module, so it imports `./host.mjs` with no path.

| option | what it is for |
| --- | --- |
| `--frames N`, `--until TICKS`, `--steps N` | bound the run; with none of them a program that never stops runs for ever. |
| `--press KEY@FRAME` | post a key at the top of frame `FRAME`, counting 60 Hz frames of virtual time. Repeatable. |
| `--mouse`, `--click X,Y@FRAME[:right]` | the desktop host's two flags, spelled the same (#683, §14): a mouse in the machine, and a click on a pixel of the frame at a frame. `--mouse` is refused with `--replay`. |
| `--pull ID@FRAME` | pull a seam's trigger at the top of frame `FRAME` (#161). Repeatable. |
| `--seam ID` | turn one seam on after the load, before the first step. Repeatable; a refusal **ends the run**, so a script never silently gets a plain machine. |
| `--setting ID=VALUE` | give seam `ID` its number (#531), after the `--seam`s and before the first step: `--setting message-pause=2500`. Repeatable; a value outside the seam's bounds, or a seam that takes no number, **ends the run**. Refused with `--replay`. The seam's end-of-run line carries it, `pause=2500ms`, as the desktop's does. |
| `--seams` | list every seam this build carries, and exit. |
| `--install DIR` | put the directory's files at `DIR` (`\POOLRAD`) and make it current before the load, the desktop's `--install` (§2c). |
| `--save-sidecars` | the playthrough's sidecars, the same filenames and bytes as the desktop's, in this module's filesystem. Turn it on once, after the files are in and before the program is loaded, so the first load is watched. A driven run is never asked about this and states it (§2b). |
| `--document PATH` | present a document the player holds; hashed and dropped. Repeatable. |
| `--code-wheel-answered` | say the challenge has been answered on this copy (#291). Without it the seam only watches, and a driven run sits at the challenge for ever. |
| `--code-wheel-store PATH` | where answered copies are remembered, in the desktop host's format. Read before the first step, written when somebody answers. |
| `--journal-store PATH` | the journal text the reader is answered out of, in the desktop host's format. |
| `--replay PATH` | be the run a recording describes (`af_machine_verify_recording`), and check it. The recording decides seams and speed, so `--seam` and `--setting` are refused beside it; a document or journal store it needs is still this side's. |
| `--speed xt\|turbo\|at\|386` | the governor, spelled as on the desktop host, with the same answer when it is not given. |
| `--treat-as WORD` | the desktop's flag (§5a). Its lines go to stderr here too, the only ones that do; a word no edition has **ends the run**. Refused with `--replay`. |
| `--trace` | the trace ring and the service-call and file channels. |
| `--dump PREFIX` | `PREFIX.ppm`, `PREFIX.wav` and `PREFIX.edges`, in the SDL host's formats, `PREFIX.json`, `screenText()`'s answer (§10), `PREFIX.scene.json`, `scene()`'s (§13), and with a seam about the picture on, `PREFIX.shown.ppm` (§16). Neither is on unless `--seam` names it, as with the desktop's `--headless`. |
| `--dump-every N` | also `PREFIX-NNNNNN.ppm`, `.json`, `.scene.json` and `.shown.ppm` every N frames. |
| `--vfs-list` | every file on the disk after the run, in the SDL host's spelling. |
| `--vfs-get PATH` | one file read back after the run, as size and SHA-256, never bytes (#273). Repeatable. |
| `--save-layer` | which of the disk's files are the player's (#208, §6), in the SDL host's spelling: the table beside the edition line, the files it names after the run. |
| `--quiet` | only the report lines. |
| `-- ARGUMENTS` | the command tail, with DOS's leading space. |

Differences from the desktop host:

- **A frame is the same tick on both hosts** (#273): the boundary is
  `machine.time() + Math.trunc(ticksPerSecond() / 60)`, taken off the
  machine's clock each iteration as the SDL host's
  `box.time() + ega::frame_period` is, so `--press E@20400` names one tick.
- **It carries an empty directory** (#273): a put and the remove that
  leaves the name, the ABI having no `mkdir`; the disk line counts them
  with `dirs=`.
- **Key names take either spelling**: `--press KeyA@60` and `--press A@60`
  both resolve through `host.mjs`'s one scancode table.
- **`--steps N` is coarser**: `af_machine_run_until` takes a tick and the
  ABI has no step-bounded run, so the run ends on the first frame boundary
  at or past N. `--frames` and `--until` are exact.

A run prints the load line, the edition, every key posted, the log, and a
report block:

```
amberfolio: stop reason=tick_budget steps=298296 ticks=1193184 frames=61 ...
amberfolio: state hash=<64 hex characters>
amberfolio: audio underruns=0 resyncs=0
amberfolio: seams cheat-invulnerable unavailable wrong_binary - ...
amberfolio: throughput virtual=1.000s wall=0.008962s factor=111.59x steps=298296 steps/s=33286763
```

The first line is core's, character for character the desktop host's; the
`state hash` is a recording checkpoint's digest (`docs/replay.md` §2). Wall
time appears on the throughput line and nowhere near `core/`
(`scripts/check-host-time.sh`), and the loop is unpaced, so the factor is a
ceiling. Everything goes to stdout, including what the SDL host puts on
stderr, so:

```sh
amberfolio <dir> P.EXE --headless --until 40000000 2>desktop.txt
node .../drive.mjs <dir> P.EXE --until 40000000 >web.txt
diff <(grep '^amberfolio: stop' desktop.txt) <(grep '^amberfolio: stop' web.txt)
```

`--replay` is the only way a **game** session can reach the wasm module,
because its disk is a player's; `tests/sessions/README.md` keeps the
answers, 23 of 23. The driver reads nothing but the directory it is given,
and no game content may ever be in it (CONTRIBUTING.md). CI runs it against
`tests/sessions/spin/` from `hosts/web/tests/smoke.mjs`, which asserts the
whole report block above and that a seam keyed to another binary is refused
with an exit code. Neither host checks a seam being *accepted*: that needs
a program a seam's addresses fit.

### The audio path under load, and the underrun policy

`app.mjs` pulls, on the main thread, exactly the audio contained in the
virtual time each callback advanced, and posts each chunk to the worklet.
Two counters, shown on the page:

- **`underruns` / `resyncs`** are core's (`af_machine_audio_underruns`,
  `af_machine_audio_resyncs`): §4's policies.
- **`starved`** is the worklet's: a render quantum the audio thread had no
  chunk for, counted once per run of starvation.

Neither is machine state (`platform.h`) and nothing back-pressures into the
machine. Core's underrun is microseconds, so it holds the last level. The
worklet's is the main thread not posting in time, seconds for a
backgrounded tab, where a held non-zero level is a DC offset with a step at
both ends; so the worklet **holds and then fades to silence**, the last
real sample for three milliseconds, ramped to zero over six more, silence
thereafter (#108). `smoke.mjs` drives the processor directly, stubbing the
three `AudioWorkletGlobalScope` globals.

### The comparison first light rests on

PLAN.md §7 asks for first light on desktop **and** web; #84 is the test.
Compare

```sh
./build/<preset>/hosts/sdl/<config>/amberfolio <dir> <PROGRAM.EXE> --headless
```

against the page's console after **boot**, or against `tools/drive.mjs`,
which adds a state hash: the `amberfolio: stop ...` lines should be
identical field for field. Trap: `frames=` disagreeing and nothing else
means the machines were not powered on the same way, `reset()` blanking and
republishing the frame and advancing the generation counter. Both hosts
pull the line, `wired_machine`'s constructor (`hosts/sdl/src/wiring.cpp`) and `ensureMachine()` in
`app.mjs`. Procedure: `docs/first-light.md`, then `docs/playable.md`.

---

## 6. The save layer

Which of the files on the machine's filesystem are the **player's**, and
which of those make up save slot `S`. `machine/save_layer.h` is the fact
table; `af_machine_save_layer_*` is how a host reads it (`abi.h`), and
both hosts show it under `--save-layer`.

A host that persists a playthrough has to draw this line. A browser keeps
the game's files one side of it and writes the other side back into its
own storage after a run; the desktop host is looking at a real directory
and can say what in it is the player's. Drawing it from a filename
heuristic — *anything under `\SAVE\`*, *anything written since the run
began* — is a guess at the one place where a guess is worst, with the
publisher's bytes on one side and the player's on the other. So it is a
table, keyed on the loaded program the way a seam's addresses are.

### The table this build carries

For the program the editions this build knows share (`machine/edition.h`
— the archive release and the storefront copies boot the same
`START.EXE`). Slots are the ten letters **A** to **J**; a party's records
are numbered **1** to **8**. Curse of the Azure Bonds' table is
below this one.

Every row is a leaf in one of two directories (#397): **saves**, the
directory line 4 of the copy's `POOL.CFG` names (§2c), read relative
to the directory the program starts in; and **start**, that directory itself
(§2c). `\SAVE` and the root on the archive release, `\POOLRAD` for both
on the GOG copy, `\POOLRAD\SAVE` and `\POOLRAD` on the Steam copy.

| pattern | in | kind | required | what it is |
|---|---|---|---|---|
| `SAVGAM<S>.DAT` | saves | slot | yes | the saved game |
| `CHRDAT<S><N>.SAV` | saves | member | yes | one party member's record |
| `CHRDAT<S><N>.ITM` | saves | member | no | what that member carries |
| `CHRDAT<S><N>.SPC` | saves | member | no | that member's memorized spells |
| `CHARLIST.TXT` | saves | roster | no | the characters in no party, shared by every slot |
| `AFMAP<S>.DAT` | saves | sidecar | no | **ours**: the automap's exploration, as slot `<S>` was written |
| `AFSEEN<S>.DAT` | saves | sidecar | no | **ours**: the journal's read log, as slot `<S>` was written |
| `AFMODE<S>.DAT` | saves | sidecar | no | **ours**: whether slot `<S>`'s party plays in story mode |
| `POOL.CFG` | start | config | no | the program's settings — **a game file** |
| `<NAME>.CHA` | saves | character | no | a character kept under a name the player chose |
| `<NAME>.ITM` | saves | character | no | what that character carries |
| `<NAME>.SPC` | saves | character | no | that character's memorized spells |

`af_machine_save_layer_pattern_at` and `--save-layer` spell each row with
its directory in front, from the root: `SAVE\SAVGAM<S>.DAT` and
`POOL.CFG` on the archive release, `POOLRAD\SAVGAM<S>.DAT` and
`POOLRAD\POOL.CFG` on the GOG copy. **A copy whose `POOL.CFG` is absent
or does not name a directory has no layer**, the same answer as a program
with no table; `af_machine_save_directory_trouble` says which.

**Curse of the Azure Bonds** (#554): slots **A** to **J**, members **1**
to **8**, saves in the directory line 3 of `CURSE.CFG` names
(`\CURSE\SAVE` on Steam, `\SAVE` on GOG). A save writes the slot file
and each member's record, and an effects file for a member under one;
the program keeps no roster file, and the party menu's ADD lists every
`*.GUY` in the save directory.

| pattern | in | kind | required | what it is |
|---|---|---|---|---|
| `SAVGAM<S>.DAT` | saves | slot | yes | the saved game |
| `CHRDAT<S><N>.SAV` | saves | member | yes | one party member's record (422 bytes) |
| `CHRDAT<S><N>.SWG` | saves | member | no | what that member carries |
| `CHRDAT<S><N>.FX` | saves | member | no | the effects that member is under |
| `AFMAP<S>.DAT` | saves | sidecar | no | **ours** |
| `AFSEEN<S>.DAT` | saves | sidecar | no | **ours** |
| `AFMODE<S>.DAT` | saves | sidecar | no | **ours** |
| `CURSE.CFG` | start | config | no | the program's settings — **a game file** |
| `<NAME>.GUY` | saves | character | no | a character kept under a name the player chose |
| `<NAME>.SWG` | saves | character | no | what that character carries |
| `<NAME>.FX` | saves | character | no | the effects that character is under |

Every row has been seen written (`docs/playable-curse.md`):
`<NAME>.GUY` and `<NAME>.FX` when a new character is kept, all three
`<NAME>` files when REMOVE CHARACTER FROM PARTY takes off a member who
carries something (63 bytes of `.SWG` for one battle axe), and
`CHRDAT<S><N>.SWG` when a save is made by a party with a member who
carries something. The shipped parties carry nothing, so a save straight
from slot A or B writes no `.SWG`. `AFSEEN<S>.DAT` is the journal's
read log (#555): with `--seam journal --save-sidecars`, a save to slot C
after the innkeeper's citation of entry 31 writes `AFSEENC.DAT` (one row,
entry 31 unread), and loading C reads it back
(`save-sidecars writes=0 reads=1 slot=C trouble=none`). `AFMAP<S>.DAT`
is the automap's exploration (#555): with `--seam automap
--save-sidecars`, Tab at the opening room and a walk to the street,
`E`, `S`, `C` write `AFMAPC.DAT` (one record, disk 2, area 1, seven
squares: `save-sidecars writes=1 reads=0 slot=C trouble=none`), and
loading C reads it back, the panel at `6,12 N` drawing the room the
party stood in at the start.

**Secret of the Silver Blades** (#606): slots **A** to **J**, saves in
the directory line 4 of `BLADES.CFG` names (`\SECRET\SAVE` on Steam,
`\SAVE` on GOG).
The table is what has been watched so far, on the Steam copy.

| pattern | in | kind | required | what it is |
|---|---|---|---|---|
| `SAVGAM<S>.DAT` | saves | slot | yes | the saved game (5,469 bytes) |
| `CHRDAT<S><N>.SAV` | saves | member | yes | one party member's record (439 bytes) |
| `CHRDAT<S><N>.STF` | saves | member | no | what that member carries |
| `CHRDAT<S><N>.SFX` | saves | member | no | the effects that member is under |
| `VAULT.DAT` | saves | vault | no | what has been deposited at the town's vault: one file for every slot, written at a deposit (28 bytes after a first one) |
| `AFMAP<S>.DAT` | saves | sidecar | no | **ours**: the automap's exploration, as slot `<S>` was written |
| `AFSEEN<S>.DAT` | saves | sidecar | no | **ours**: the journal's read log, as slot `<S>` was written |
| `AFMODE<S>.DAT` | saves | sidecar | no | **ours**: whether slot `<S>`'s party plays in story mode |
| `BLADES.CFG` | start | config | no | the program's settings — **a game file** |
| `<NAME>.WHO` | saves | character | no | a character kept under a name the player chose |
| `<NAME>.STF` | saves | character | no | what that character carries |
| `<NAME>.SFX` | saves | character | no | the effects that character is under |

Watched: the load menu offers the letters whose `SAVGAM<S>.DAT` is
there, and the save prompt the ten from A to J. `SAVE CURRENT GAME` at
the party menu, into the empty slot C from a load of slot A, created
`SAVGAMC.DAT`, six `CHRDATC<N>.SAV` and an `.SFX` for members 1, 2 and
4, the three slot A has one for, opening each record first to see
whether it was there; saved over itself, slot A had each `.SFX`
unlinked and written again. `REMOVE CHARACTER FROM PARTY` on slot A's
first member created a `.WHO` and an `.SFX` under the first eight
letters of the member's name. The shipped parties carry nothing, so
neither wrote an `.STF`. After the first member took two items from the
treasure the story opens with, `ENCAMP`, `SAVE` into slot C wrote
`CHRDATC1.STF` (134 bytes) among the eleven files, and removing that
member from a load of slot C wrote a `.WHO`, an `.STF` of the same size
and an `.SFX`. **A seventh member, one who joins in the story, is a
member like the rest** (#667, `docs/playable-secret.md` leg 18): the save
at camp wrote `CHRDATC7.SAV` (439 bytes), an `.SFX` and an `.STF` of 201
bytes, no file of another kind, and loading slot C brought seven back. An
eighth, who joins in the dungeon (leg 28), was `CHRDATC8.SAV`, `.SFX` and
`.STF` (439, 9 and 67 bytes) the same way, and eight came back. A
character created and kept wrote a `.WHO` and an `.SFX` under its name,
and a first deposit at the town's vault created `VAULT.DAT`, 28 bytes,
in the save directory: one file whichever slot is loaded, so a host
that splits a playthrough by slot keeps it with all of them. **Not a
row**: a Curse of the Azure Bonds character (`*.GUY`) put there for the
program's `ADD` to list and take (`docs/playable-secret.md` leg 5),
which is that game's file. `AFSEEN<S>.DAT` is the journal's read log
(#609): with `--seam journal --save-sidecars`, a save to slot C at the
camp after the opening's citation of entry 37 writes `AFSEENC.DAT` (one
row, entry 37 unread), and loading C reads it back
(`save-sidecars writes=0 reads=1 slot=C trouble=none`). `AFMAP<S>.DAT`
is the automap's exploration (#609): with `--seam automap
--save-sidecars`, Tab at the party's bar, three steps south, then
`ENCAMP`, `SAVE`, `C` and `N` to `QUIT TO DOS` write `AFMAPC.DAT` (121
bytes: one record, disk 1, area 16, block 16, fifteen squares;
`save-sidecars writes=1 reads=0 slot=C trouble=none`), and loading C
reads it back, the panel at `3,6 S` drawing the mayor's house. A save in
the ruins writes it at the format's version 3, which carries the pages of
the script's numbering (`docs/seams.md` §10): saved at camp on the
piece the script turns (stored `12,7`, the line's `12,16`), 1,886 bytes,
three records (the town and two pages), and loading C draws that page at the first Tab. A page that writes
a playthrough back keeps the rows above and nothing else, so a file
that is not a row does not survive a reload there.

Three placeholders: `<S>` a slot letter, `<N>` a party-member index,
`<NAME>` a DOS name the player chose and this build cannot enumerate.
**Rows are tried in order and the first match wins** — `<NAME>.ITM` would
otherwise swallow a member's `CHRDAT<S><N>.ITM`, which is why the three
`<NAME>` rows are last. On the GOG copy the two directories are one, so
`POOL.CFG` sits among the saves, and its row is ahead of the `<NAME>`
rows for that reason; `hosts/common/tests/edition_facts_test.cpp` checks
that no file any edition ships is claimed as anything but that.

**`required` means the slot is incomplete without it**: the program
writes it for every save and reads it back for every load. The optional
member rows are absent when there was nothing to put in them, and a save
that finds an old items file where the member now carries nothing
*unlinks* it — so the absence is written down rather than left to a stale
file to contradict.

**Two rows are not the program's**, and are in the table because a host
splitting a filesystem needs to be told where they go. The four `AF*`
sidecars are this build's own (`host::slot_store`) and belong on the
playthrough's side: they are what the automap and the reader learnt while
that party played. `POOL.CFG` belongs on the game's side: the program
reads it at boot and only the configuration program beside it ever writes
it. A boundary is as much about what is on the other side of it, which is
why the `--save-layer` summary prints two numbers.

### Where the table came from

By watching a real copy, which is how every other fact here was gathered
— no test in this repository runs the game (CLAUDE.md), so what follows
is a procedure and not a check.

- **Ten slots, `A` to `J`.** The load menu asks the directory about
  `SAVGAM<L>.DAT` for each letter in turn, and stops at `J`. `--trace`
  over a copy with five slots in it shows five opens answering `none` and
  five answering `file_not_found`.
- **Eight members.** Loading a slot reads `CHRDAT<S>1..8`, and no
  further, whatever is on the disk.
- **What a save writes.** From the camp bar, `SAVE` into an unused
  letter: `SAVGAM<S>.DAT`, then `.SAV` for every member, `.ITM` for
  members carrying something and `.SPC` for members who cast. A party of
  six with items and no casters wrote thirteen files; a party of four
  with three casters wrote ten; a party of three in the wilderness wrote
  six.
- **A save does not tidy up after a smaller party.** Saving three members
  over a slot that held six leaves members four to six where they were.
  So the file set does not say how big the party is, and a host writing a
  directory back should write back everything the table names rather than
  everything it thinks is current.
- **`CHARLIST.TXT` is not part of a save.** It is written when a
  character is made or taken into a party; a save leaves it alone.

The runs, for anyone repeating them (`docs/playable.md` has the method):

```sh
amberfolio <a copy> START.EXE --seam code-wheel --code-wheel-answered
  --wall none --fast max --trace --save-layer
  --press L\7550 --press A\7800      LOAD SAVED GAME, slot A
  --press E\8800 --press S\9400      ENCAMP, SAVE
  --press D\10000                    into slot D, which is empty
  --until 220000000
```

and the same script through `tools/drive.mjs` with `--frames 11100
--quiet --save-layer --vfs-list`, whose listing and whose save-layer
lines name the same thirteen files.

### What the table does not name

A file it does not claim is one no traced run of this edition reads or
writes. A player's save directory may still hold some: a record past
member eight, left by nothing this program writes; and `MINIMAP.DAT` /
`MINIMAP<S>.DAT` or the Steam copy's `EXPLORED.DAT`, which some copies
carry, which the program never names in any run traced here — not a
load, not a save, in the city or on the wilderness map — and which are
therefore some other tool's.

The storefront copies were traced the same way (#397), from a copy laid
out at `\POOLRAD` and started there: the load menu asks `\POOLRAD` (GOG)
or `\POOLRAD\SAVE` (Steam) about `SAVGAMA` to `SAVGAMJ`, a load reads the
slot's records from there, and a save into an empty letter created only
files the table names there, every one of them claimed.

These belong with the files the player dropped, and stay wherever a host
put those. **The honest failure to watch for** is the other direction: a
file that *appears during a run* and that the table does not name.
`af_machine_vfs_generation()` says when the disk moved; a host that
notices such a file has found a gap in this table, and that is an issue
to file rather than a file to drop.

### Reading it

Both hosts take `--save-layer` and print the same two things: the table,
beside the edition line, because it is a fact about the program; and,
after the run, the disk read against it.

```
amberfolio: save-layer 11 row(s) slots=ABCDEFGHIJ members=8
amberfolio: save-layer \SAVE\SAVGAM<S>.DAT slot required - the saved game; ...
...
amberfolio: save-layer file \SAVE\SAVGAMF.DAT slot slot=F
amberfolio: save-layer file \SAVE\CHRDATF1.SAV member slot=F member=1
amberfolio: save-layer 79 of 205 file(s) named, 78 the playthrough's
```

A page uses `Machine.saveLayer()` for the table and
`Machine.saveLayerOf(path)` for one path — `{ row, kind, required, slot,
member }`, or `null` for a path the layer does not claim, which is the
answer for every game file and the one a page writing its saves back is
asking for. Paths are spelled either way and canonicalized in core
(#146), so no host can reach a different answer by spelling a name
differently. **What decides where the rows are is the copy's own
`POOL.CFG`, read as the program reads it** — from the current directory,
which the host set from the edition row before the load (§2c) — so a page
draws its partition from the emulator for every edition and keeps no
table of layouts of its own.

**No program loaded, one this build has no table for, or a copy that does
not say where it saves, answers nothing** — `null` from `saveLayer()`, zero from the counts,
`AF_SAVE_LAYER_NO_ROW` from `af_machine_save_layer_row_of`. That is the
same "I do not know this file" `af_machine_edition` answers for an
unrecognized binary (`machine/edition.h`), and a host that gets it should
persist nothing rather than persist a guess.

---

## 7. The on-screen keyboard (#377)

A phone has no keyboard and this game asks for a character's name,
answers Y or N a dozen times an hour, and takes single-letter commands
off its own bars. So M6's exit — *playable, text entry included, on a
device with no keyboard attached to it* — needs one painted on the
screen, and both hosts paint the same one.

**The model is core's, in `machine/screen_keyboard.h`.** Which keys are
on which layout, the legend on each, the make code it produces, where it
sits, which key the focus starts on, what moves the focus and what a
commit produces: all of it comes across the ABI, and neither host keeps a
second copy. A layout change is a change to that one file and to no host.

The header has the reasoning. What is here is the format a host reads.

### The keyboards here are reference implementations, not the interface

**Nothing in this section is obligatory.** A host's whole obligation for
input is `af_machine_post_key` — an XT set-1 make code and a direction —
and a host with a native on-screen keyboard, a chorded pad, a phone's own
IME or no screen at all is expected to post scan codes and ignore the
rest. The SDL host's rectangles and the page's buttons are *one* way of
spelling a keyboard, kept in the repository so that both hosts are usable
today and so that the model has two consumers rather than one.

What is offered is four separable layers. A host takes as many as suit it
and writes the rest; core holds no state about any of them, so they can be
mixed freely or stopped at:

| layer | calls | a host that skips it |
|---|---|---|
| 1. the wire | `af_machine_post_key` | cannot: this is the machine's whole input surface |
| 2. the contract | `af_screen_keyboard_commit_scancode`, `_latch_of`, `_release` | writes the tap-versus-latch rule and the event ordering itself |
| 3. the tables | `_layouts`, `_name`, `_about`, `_rows`, `_width`, `_keys`, `_key_*`, `_unit` | paints its own keys |
| 4. the navigation | `_focus`, `_move`, `_key_at` | has its own focus model, or none |

Layer 2 takes **no layout** — a host painting keys this build has never
heard of still gets the ordering right, which is the part that is easy to
get wrong and impossible to notice. Layer 3 needs no focus. A host that
renders the tables with its own toolkit and its own hit testing — the page
does exactly that — takes 3 and skips `_key_at`.

`tests/core/machine/keyboard_test.cpp`'s
`a_latched_shift_reaches_40_17_with_no_keyboard` is the claim, driven with
no layout, no host, no widget and no pixels: `commit_scancode()` and
`post_key()`, and the BIOS delivering the same shifted `'A'` a person
holding the key down gets.

### Three layouts

A layout is chosen by what the program is waiting for, and the three are
not the same size or the same shape:

| name | what it is for | keys |
| --- | --- | --- |
| `prompt` | the yes/no question, and the page of text waiting to be dismissed | `Y` `N` `Enter` `Esc` |
| `name` | free text: a character's name | the digits, the letters, a shift, a space, a backspace, a return |
| `full` | everything else | **all eighty-three keys this machine's keyboard has** |

The `full` layout carries scan codes `0x01` to `0x53` exactly once each,
and `screen_keyboard_test.cpp` derives that against
`xt_keyboard::xt_table` rather than trusting the list — a keyboard with a
missing key is a game with a missing command. The three sets were taken
from the screens `docs/playable.md` documents, whose legs press letters,
the digits, Return, Escape, Tab and the movement cluster.

**Which layout is up is the host's choice, and both hosts make it by
asking the player.** Nothing in core watches the program to see what it
is waiting for, because nothing outside the seam engine may look
(PLAN.md §4). A seam that knew the prompt could choose one later.

### The geometry, in quarter units

Every row is one unit tall. A key's width and its offset along its row
are in **quarter** units — `af_screen_keyboard_unit()` is that four — so
that a shift two keys wide and a return two-and-a-quarter are both
expressible without anybody inventing a fraction. A host picks what a
unit is worth in pixels and multiplies; nothing in core is in pixels.

`af_screen_keyboard_rows(layout)` and `_width(layout)` are what a host
sizes the whole keyboard from. The keys are ordered row by row and, in a
row, left to right, so a host draws them in one pass.

Nothing here is a picture of a physical board: the function keys are a
row where an XT has them in a two-by-five block, and the keypad is two
rows of seven carrying both of each key's legends, because Num Lock is
what decides between them and it decides inside the BIOS
(`machine/keyboard.h`).

### What a commit produces, and the held-key contract

`af_screen_keyboard_commit(layout, key, latched, events, max,
latched_after)` answers the key events a host must post, in order, packed
one to a `uint32_t` as `(scancode << 1) | down`. A host posts each
through `af_machine_post_key` and carries `latched_after` into the next
commit. Nothing new crosses the boundary — the BIOS cannot tell a key
committed on a painted keyboard from a key struck on a real one.

**There is no key repeat on the painted keyboard.** A finger held on a
painted key is one keystroke. The machine has no IRQ 1 and no typematic
timer, so a repeat of a *painted* key would have to be invented by a host,
and a host inventing input is the same fault as a host inventing a port's
answer. A held *physical* key is another matter: its repeat is the
keyboard's own, and both hosts post it (§2, "A held physical key repeats on
both hosts").

**A modifier latches; everything else taps.** A finger cannot hold Shift
and press A, so Shift, Ctrl and Alt stay down when committed and come up
behind the next ordinary key. `af_screen_keyboard_key_latch()` says which
bit a key is (`AF_LATCH_LEFT_SHIFT`, `_RIGHT_SHIFT`, `_CTRL`, `_ALT`) —
`af_screen_keyboard_latch_of()` is the same question about a bare scan
code — and a host lights the keys whose bit is in the mask. The order
matters and is core's: the shift's make has to reach 40:17 before the
letter's does, because a program reads that byte directly.
`af_screen_keyboard_release()` is the same events for closing the keyboard
or losing the window, so a latched Shift does not outlive the keyboard
that latched it.

**A latch is momentary, and 40:17 says so.** Because the shift comes up
behind the letter inside the same commit, a program that polls the
shift-flag byte afterwards reads it *clear* — nobody is holding a key. The
keystroke in the buffer is still the shifted one. That is the honest
answer and not a gap: a painted Shift is not a Shift wedged down.

The **lock** keys are not latching: Caps, Num and Scroll Lock toggle
inside the BIOS on the make code, so a tap is already what they want.

### Focus, and the two ways to drive it

One key is focused, and the focus is the *host's* — one integer, UI
state, and core keeps none of it. `af_screen_keyboard_focus(layout)` is
where it starts.

- **A pointer or a finger** lands on a key and commits it in one gesture.
  The page's keys are buttons, positioned from the model's own columns and
  widths, so the browser does the hit testing; the desktop host draws into
  a window where there is no widget under the pointer and asks
  `af_screen_keyboard_key_at(layout, row, column)` instead. Both put the
  keys in the same places, so a gap is a gap in both.
- **A four-way control** moves the focus with
  `af_screen_keyboard_move(layout, key, AF_NAV_*)` and commits separately.
  Left and right step within the row and wrap at its ends; up and down
  change row, wrap top to bottom, and land on the key whose span covers
  the *column* the focus left — so a wide space bar is reached from every
  key above it, and leaving it again arrives under the finger. That
  control is the arrow keys on both hosts, and a controller reaches it as
  the keys a site maps its pad to (#372).

### What each host does with it

**The desktop host** draws the keyboard over the window, sitting on the
bottom edge, at whatever size the window allows — nearly its full width
and never more than half its height. The legends are the machine's own
character generator (`machine/font.h`) at one size for the whole board,
so the keyboard looks like the machine it is attached to. `--keyboard
NAME` opens with it up; the middle mouse button steps it on through the
layouts and off again; the left button presses the key under the pointer.

A committed key goes out through the same path a key struck at the window
takes — counted, recorded, and let go of at a focus loss — so a run
driven from the painted keyboard records and replays like any other.
It is drawn **after** `--verify`'s read-back, deliberately: `--verify` is
a claim about the machine's own pixels, and an overlay in the target
would make it a claim about this host's furniture instead. And it is
refused with `--replay` for the reason `--pull` is: a replay's keys are
the recording's.

**The page** renders the keys as buttons from the same numbers
(`readScreenKeyboard()` in `host.mjs`), with a checkbox to show it and a
select to choose the layout. `commitKey()`, `moveFocus()` and
`releaseLatched()` are the same three calls one layer up, and
`commitScancode()` / `latchOf()` are layer 2 for a page that paints its
own keys. The widget itself is `wireScreenKeyboard()` in `app.mjs`, which
is the dev page's and which a serving page is free to replace outright.

---

## 8. The toggle panel (#383)

M5 built every seam and no face for one. They were reachable from
`--seam` and `--seams` on the desktop and from a line of checkboxes in
the page, which is a person reading source code to turn on an
enhancement — the thing M6's exit criterion says a new player must not
have to do. So: **one panel, the same five facts on both hosts, and a
choice made in it is remembered.**

### The five facts, and why each is on the row

A row is **name, state, fired, reason, gate**, in that order, on both
hosts. None of them is decoration.

**The rows are the loaded program's seams** (#556). A seam whose facts
describe another program, core's `wrong_binary`, is not listed once the
program is one this build recognizes: on Curse of the Azure Bonds the
panel has no row for `encamp-fix`, `explored` or `quick-steps`, and on
Secret of the Silver Blades its rows are the seams ported to it so far
(`docs/playable-secret.md` lists them). Every
other reason stays on its row, a module not loaded yet
and a document not presented among them. For a program this build does
not recognize every seam reads `wrong_binary` and every row is listed,
and with no program loaded every row is listed and reads `no_program`.
The rule is `panel_lists()` in `src/seam_panel.h` and `panelLists()` in
`page/toggle-panel.mjs`, over the reason the engine already gives;
`--seams` still prints every seam.

| column | what it is |
|---|---|
| seam | `seam_status::id`, with what the seam is for beside it |
| state | `off`, `on armed`, `on inert` or `unavailable`; `on` for a seam about the picture |
| fired | how many times a handler has **acted**, as a number; `-` for a seam about the picture |
| reason | `seam_reason_name()` — core's word, or `-` |
| waits for | the document the row is gated on, or `-` |
| setting | the seam's number, `<pause 1500 ms>`, or blank for a seam that takes none; the page shows a number box in its place (#531) |

**`state` distinguishes the two claims an enabled seam can make.** The
difference is `seam_status::armed`: at least one of the seam's points
can act, or no module its points live in is resident yet (`seams.md`
§4). A panel that showed both as "on" would hide the
commonest reason an enhancement does nothing yet.

**`fired` is a number and never a tick** (#131, #163). A seam that armed
and fired nothing reads exactly like one that worked, and the count is
the only thing on the row that makes that visible. It is why the column
is fixed-width and right-aligned on both hosts: a reader has to be able
to find a zero among the others at a glance, and a column that moved
with the longest id would put every run's zeros somewhere different.
A seam about the picture has nothing that could fire (`seams.md` §7a), and a
zero beside `armed` would be the words of a failure over the two that cannot
have one, so its row reads `on` and `-`.

**`reason` is core's own word.** A panel that showed `off` where core
said `document_not_presented` would be throwing away the part a player
can act on, which is the complaint the issue was filed over.

**`waits for` reads `-` on every row in this build**, and that is
correct rather than unfinished: since #290 no seam is gated on a
document (`seam_definition::gate`), the code-wheel seam having become
a question a person answers. The column was carried through the ABI from
#171 and rendered nowhere until now. §9's document control is what
lights it, and it needed no change to a column or a row here — the rows
are re-read from the engine, so a gate satisfied while the panel is up
takes `document_not_presented` off the row it was on. What §9 did add to
the desktop panel is a **notice under the table**: what the file a player
dropped on the window turned out to be, which is the one thing this panel
says that is not about a row.

Under the row, `seam_reading_text()` — core's sentence about what the
numbers on that row *mean* (#163), decided once in
`machine::seam_reading_of()` so that a browser run and a desktop run
cannot disagree about the same seam.

### Where a choice is kept, and how "never chose" stays off

| host | where | key |
|---|---|---|
| desktop | `config.txt` (§2a) | `seam ID`, one line each; `seam-off ID` for one that starts on and was turned off; `setting ID VALUE` for a number |
| page | IndexedDB, the `settings` store | `seams`, an array of ids; `seams-off`, the same for those that start on and were turned off; `seam-settings`, `{ id: number }` for numbers moved off their initial |

**Absence of a stored choice is *off*, except for the two about the
picture, never "unset means inherit".** A
player who has never opened the panel gets every seam that can touch the
machine off, which is the
fidelity invariant and not a preference. `smooth-view` and `widescreen`
touch nothing in it, and are on for that player (§16): what is remembered
of one is that it was turned **off**, in a record of its own, and the
record of seams turned on never names it. So a file or a browser record
written by an earlier build, which says nothing of either, has both on. Both
hosts read all of it fail-closed:
a config with no `seam` line is a player who chose none, and
`storedSeams()` in `page/toggle-panel.mjs` answers "no choice" for a
record, of either kind, that is missing, `null`, a string, a number, or a
list with anything but names in it. A player who puts every seam back as it
was leaves the same record a player who never opened the panel has — there
is one meaning of off and it does not depend on how you reached it.

A stored choice is **applied through the same `enable()` a click takes,
with the refusal reported** — never by assuming it took. And a refusal
never stops the launch: a seam a player turned on last week, against a
program they are not running today, is a row with a reason on it. A
`--seam` flag this host cannot honour still stops the run, because that
is a command line to fix.

**A toggle in the panel is written down; a `--seam` flag is not.** §2a's
rule is that only `--remember` writes the config, and the reason is that
a driving script's `--seam automap` is not somebody choosing an
enhancement — remembering it would leave the seam on for the next person
who ran the script. A click or a Return **in a panel** is nobody but a
player, and it is the only gesture either host has that cannot be
anything else. So the desktop panel writes the file's `seam` and `seam-off` lines and nothing else
about the run (`remember_panel_seams()` in `launch_config.cpp` — only the seams,
because `config_of()` would also write down this run's `--speed` and
`--scale`), and the page writes its `seams` and `seams-off` keys. `--no-config` says so
and writes nothing.

**What is written down is the choice, not the moment.** A seam switched
off with something of its own on the screen stays on, stopping, until
its next point has put the screen back (`seams.md` §3b, #657), and
neither panel remembers it on. The desktop panel reads `status()` at
every paint, so it shows on until the seam is off, and its write skips a
row whose `seam_status::stopping` is set. The page has no word for
stopping across the ABI, so it keeps its own note of a box unticked
there (`rowsAsLeft()` in `page/toggle-panel.mjs`): the box stays as the
player left it through every refresh, and the row is written as left
whichever box is toggled meanwhile, until core says the seam is off.
The row's state is core's word throughout, which differs from the box
only while the seam is stopping. Neither disagrees with core for longer
than the stop takes, and with `modern-controls` at a menu that is until
the next key (#665).

Nothing persisted is machine state. `reset()` still clears seam state,
the serialization still omits it, and no checkpoint in a recording
hashes any of it (`replay.md`).

### What each host does with it

**The desktop host** paints the panel over the window in the machine's
own character generator, at whatever size the window allows, sharing the
glyph atlas with the on-screen keyboard (`src/glyph_atlas.h`). The
columns are fixed and the arithmetic is in `src/seam_panel.{h,cpp}` where
a test can reach it — a lambda inside `main()` is arithmetic nobody can
check.

- `--seam-panel` opens with it up, the way `--keyboard` does. Refused
  with `--headless` (nothing to paint on) and with `--replay` (a
  recording's seams are its own).
- **The right mouse button opens and closes it**, on the middle button's
  own argument (#377): on a machine with no mouse, no mouse button is a
  control the game can ever want back. A second press turns it into the
  key card (§11). **So does the Menu key**, which is the way to the
  panel on a machine with a mouse (§14), where the right button is the
  game's, unless the program is known to have no use for it
  (`edition::right_button`: The Candle Tithe).
- The left button picks a row and toggles it; on the left or right half
  of a row's `setting` cell it moves that number one step down or up
  instead. The panel is asked before
  the on-screen keyboard, because the two overlays can be over the same
  pixel and a click belongs to the one in front; a click on no row falls
  through to the keyboard.
- Up, down and Return drive it, and left and right move the focused
  row's number one `step`, held keys repeating, never past its bounds
  (`stepped_setting()`), and remembered as a toggle is
  (`remember_panel_setting()`). On the key card left and right turn the
  page. All of these **only while the on-screen keyboard is not
  shown**. The keyboard already claims all four arrows and Return
  (§7), and two overlays fighting over one key is worse for a player
  than one of them waiting for the other to be stepped off.
- The last row is fast-forward's (§15), which is the host's and no
  seam's: it toggles and steps its factor as a seam's row does.
- Drawn after `--verify`'s read-back, for §7's reason. While it is up the
  frame is presented every frame and the rows are rebuilt from the engine
  at every paint, so `fired` is a live number rather than one taken
  before the machine had run a step.

**The page** renders the same five columns as a table (`renderSeams()`
in `app.mjs`, over `page/toggle-panel.mjs`'s rows), with a checkbox in
front of each row and the pull button (`seams.md` §3a) after it for a
seam that takes a trigger. Toggling is a configuration call between
frames, and the listing is re-read after every one so an on-but-inert
seam shows as such. A choice core refused puts the checkbox back and is
not written down.

A seam that takes a number (#531, `message-pause`'s `pause` in `ms`) has a
number box in the same cell, labelled with the setting's name and unit
and bounded by its minimum, maximum and step. A change is set at once,
on or off. An entry that is not a whole number inside the bounds snaps
back to the seam's value and is not written down; one that took is kept
under the `seam-settings` key as `{ "message-pause": 2500 }`, only for
numbers moved off their initial, read fail-closed like `seams`
(`storedSeamSettings()`), and set again at every boot after the seams.
A remembered value this build refuses is dropped. Core keeps the value
across a reset, so a reset needs nothing re-applied.

Fast-forward's switch, factor and button (§15) are under the table,
kept under the `fast-forward` key as `{ "on": true, "factor": 4 }`.

---

## 9. The document control (#384)

One control on each host that takes any PDF, hashes it, and says either
what edition it was recognised as — lighting the seam rows that were
waiting on it — or that **nobody here has fingerprinted this one, and
here is its SHA-256**. `af_machine_present_document` has been across the
ABI since #171 and `--document PATH` since the same issue, and until now
no shell put a face on either.

| host | the control |
| --- | --- |
| desktop | a file **dropped on the window**, or `--document PATH` (§2). The outcome goes to stderr and into the toggle panel, under the table. |
| page | the *show a document you hold* file input, `page/documents.mjs` over `Machine.presentDocument()`. The outcome goes to the status line beside it and into the console. |

### The two outcomes, in the same words on both hosts

```
document Pool of Radiance code wheel, archive release (PDF) (code wheel) sha256=0db301ae…
nothing in this build waits on the code wheel
```

```
document unrecognized sha256=ba7816bf… - no gate is satisfied by it
nobody here has fingerprinted this one - that sha256 is what an entry in the table is made of
```

The first line says what it is; the second says what it is *for* here.
When seams do wait on that kind the second line names them — `the code
wheel lights 2 seams: a, b` — and the count is a number for `fired`'s
reason (§8). The words are `document_lines()` in
`hosts/sdl/src/document_control.cpp` and `describeDocument()` in
`page/documents.mjs`, spelled once each and deliberately identical, with
`DocumentControl.*` and `tests/smoke.mjs` holding each side down.
`tools/drive.mjs` prints the same two lines with this project's
`amberfolio: ` prefix, which is the only difference between them.

**The fingerprint is on the line either way**, and that is the point of
the control rather than a detail of it: a player holding a re-scanned PDF
or a release nobody here has seen (PLAN.md §9) can act on the hash, which
is exactly what a row in `machine/document.h`'s table is made of. An
unrecognised document is a clean, loud outcome and never a guess at which
edition it might be; a report that named a likely edition would be a gate
that armed on anything, one layer up.

A file with no bytes in it is neither outcome — nothing was hashed, so
there is no fingerprint to report — and so is a path the desktop host
cannot open. Both say that instead.

### Nothing waits on a document today, and both hosts say so

Since #290 no seam in this build is gated: the code-wheel seam, the one
that was, waits for a person to answer the program's own challenge
instead (#291, §8). So every real document a player shows this build gets
`nothing in this build waits on the …`, and that is the honest current
answer rather than a control that does not work. The path that lights a
row is exercised over a stood-up gated seam and a stood-up document, in
`hosts/sdl/tests/document_control_test.cpp`, in `tests/smoke.mjs`, and by
`SeamGate.*` in core's own suite.

A seam that is on and gated is on and **inert**, with
`document_not_presented` on its row; presenting the document arms it with
no re-enable, because a gate is a condition and not a toggle. Both panels
re-read the engine at every paint or refresh, so that row relights itself
— the page's document control calls the panel's own `refresh()`, and the
desktop's rebuilds the rows from the engine anyway.

### The documents this build recognises

Twenty (`machine/document.cpp`). Pool of Radiance has four, two releases'
worth, the same four `document` artifacts on both of its rows of
`data/editions.json`, because any of them serves the one program; the
GOG release's two are named `archive release` in the table. Curse of the
Azure Bonds has two journals, on both of its rows for the same reason,
and so have Secret of the Silver Blades, Pools of Darkness, the three
Krynn games and the two Savage Frontier games:

| document | kind | sha256 |
| --- | --- | --- |
| Pool of Radiance, the GOG release's code wheel (PDF) | code wheel | `0db301ae…586fd` |
| Pool of Radiance, the GOG release's Adventurer's Journal (PDF) | journal | `67cbfc0c…c737c` |
| Pool of Radiance, the Steam release's code wheel (`codewheel-pictures-ENG.pdf`) | code wheel | `32b6bc79…f3f11` |
| Pool of Radiance, the Steam release's Adventurer's Journal (PDF) | journal | `a31368c3…4ac1ee` |
| Curse of the Azure Bonds, the Steam release's Adventurer's Journal (PDF) | journal | `68bd9d47…fec8031` |
| Curse of the Azure Bonds, the GOG release's Adventurer's Journal (PDF) | journal | `7c918ead…d8529bb` |
| Secret of the Silver Blades, the Steam release's Adventurer's Journal (PDF) | journal | `153190ec…d9e66c3` |
| Secret of the Silver Blades, the GOG release's Adventurer's Journal (PDF) | journal | `f26c9062…a9a48a74` |
| Pools of Darkness, the Steam release's Adventurer's Journal (PDF) | journal | `3e628656…7ba70e` |
| Pools of Darkness, the GOG release's Adventurer's Journal (PDF) | journal | `6677dc33…32f2e8` |
| Champions of Krynn, the Steam release's Adventurer's Journal (PDF) | journal | `02ab0d5c…a5db20` |
| Champions of Krynn, the GOG release's Adventurer's Journal (PDF) | journal | `d67a6ebe…aa9626` |
| Death Knights of Krynn, the Steam release's Adventurer's Journal (PDF) | journal | `e1d6f873…8c4558` |
| Death Knights of Krynn, the GOG release's Adventurer's Journal (PDF) | journal | `3c61c623…245b8a` |
| The Dark Queen of Krynn, the Steam release's Adventurer's Journal (PDF) | journal | `410a89b7…b9088e` |
| The Dark Queen of Krynn, the GOG release's Adventurer's Journal (PDF) | journal | `7b67f41b…cd46c18` |
| Gateway to the Savage Frontier, the Steam release's Adventurer's Journal (PDF) | journal | `3b6dca71…1d1ddf` |
| Gateway to the Savage Frontier, the GOG release's Adventurer's Journal (PDF) | journal | `1e3588f7…49ab41` |
| Treasures of the Savage Frontier, the Steam release's Adventurer's Journal (PDF) | journal | `2108bbfd…e259f8` |
| Treasures of the Savage Frontier, the GOG release's Adventurer's Journal (PDF) | journal | `0d220f6f…f283bd` |

A code wheel is a fact that gates nothing (#290). Every journal is
read, by one of two routes (`docs/journal.md` §3). For Pool of Radiance,
Curse, Secret and Pools of Darkness each GOG release's pages are scans and
go through an OCR engine, and **each Steam release's are text and are read
out of the document with no engine at all** (#398, `docs/journal.md` §3a).
The Krynn games' six are read with no engine too, out of the text layer
their scans carry (§3b there). Of the two Savage Frontier games' four,
Gateway's Steam journal is text and Treasures' has a text layer, and the two
GOG ones are scans that go through an engine (§3c there). So on the page a
player who picks one of those twelve fetches no OCR engine and nothing from `vendor/tesseract/`:
`ingestJournal()` asks the module `af_web_journal_reads_own_text()` first
and calls its engine loader only for a scanned edition. Both land in the
same store format, version 5, whose `engine` line then says `document
text`.

### What neither host keeps

The bytes are hashed and dropped. Neither host writes a document
anywhere, parses one, or remembers that one was shown: a possession gate
is over bytes, and presenting is configuration — it survives `reset()`,
it is not in the serialization, and no checkpoint in a recording hashes
any of it (`docs/replay.md`). A document is therefore shown once per
launch or per visit, and both controls say so rather than implying
otherwise. A drop during a `--replay` is refused for the reason a panel
toggle is: a recording's documents are its own initial condition.

The matching is on the bytes and never on the name — a document a player
renamed still matches, and a file called `wheel.pdf` that is something
else is reported with its hash — which is `host::match_edition()`'s rule
one artifact over (§5).

## 10. Screen text

What the program has on the screen now, read back as characters: a host
that cannot look at a picture — a screen reader, an assistant playing
for a player, a test that wants to say what a screen *says* — asks the
core rather than rasterizing a font of its own
(`core/include/amberfolio/machine/screen_text.h`). It is what the
program drew: the mouse's cursor (§14) is on the frame a host shows and
not in this, and a cell it lies over is read from the picture under it.
So is one under the pointer The Dark Queen of Krynn draws for itself, with
a mouse and without (`docs/playable-queen.md`).

### How it reads

The frame is cut into the 8x8 grid the program's text lies on, 40
columns by 25 rows, and each cell is matched against the program's own
font, read out of its memory at call time through the data-segment far
pointer the automap's zone label follows (`docs/seams.md` §10). A cell
of exactly two colours is text when one of them, as the ink, draws a
glyph exactly; a cell of one colour is a blank; anything else is not
text. A cell that does not read is read again with its column 0 and row 7
blanked out, where a selection block's margin lies (`docs/seams.md` §10),
and that reading counts only when it is one character or a blank. Nothing about the font is stored or shipped.

- **Upper case only.** The font is sixty-four glyphs indexed by the
  character upper-cased, so that is what comes back.
- **In whichever face is on.** With a text face drawing
  (`docs/enhancements.md`, `machine/text_face.h`), a cell is matched
  against the program's table with the face's glyphs written over it,
  then against the program's own for text drawn before the switch. The
  answer is the same characters either way: on the real game, 48 stills
  from the credits to the character sheet read back identically with
  either face on and with none.
- **The colours are information.** A menu's shortcut letter is a
  different ink from the rest of its word, a highlighted list item is the
  whole item in another ink, and the Modify screen's stat being changed
  is in its own ink: each is a run of its own. None of them is drawn any
  other way.
- **No guesses.** A bitmap that is two characters' reads as neither
  (U+FFFD on the page). Artwork can still happen to be exactly a glyph
  in two colours — a portrait has produced a lone `^` — so a run of one
  character in the middle of a picture is worth a second look.
- **Per program.** The font's location is a fact about a binary, like a
  seam's addresses: the profile's `data_font_pointer`, `0x5E20` on Pool
  of Radiance, `0x65AE` on Curse of the Azure Bonds and `0x7DC8` on
  Secret of the Silver Blades, whose fonts are the same sixty-four glyphs
  drawn the same way (#555, #608). The Dark Queen of Krynn's is found
  by its own facts and read another way, below. The Candle Tithe's is
  behind the far pointer at `0x1C` of its block (`docs/seams.md` §10),
  sixty-four glyphs by the character modulo 64; seven of them are
  pictures (`@ [ \ ] ^ _ $`), which its text never has, and a cell that
  matches one is not text. A program this build has no location for answers
  `wrong_binary`; one that has not installed its font yet, `no_font`; no
  program at all, `no_program`.
- **Measured, not assumed.** The grid was checked on every screen from
  the credits through character creation to the party menu and Modify;
  no text in the program is off it. The machine's own BIOS font was
  tried as a second table and matched nothing the program's had not, so
  it is not consulted.
- **The Dark Queen of Krynn draws text off the grid as well.** Its buttons
  are wherever its dialogs put them, any row of pixels and any half cell
  across, so its frame is read a second time at every such place and a
  line found there is given in the nearest cells
  (`read_text_off_the_grid()`). A line counts only with a letter or a
  digit in it. Its font is ninety-six glyphs of twelve rows, eight of them
  drawn, and the read makes the sixty-four out of those. The journal's
  `Notes` on its party bar ends in the last column, under the side of its
  button, and is read as `NOTE`.
- **Treasures of the Savage Frontier's letters are pictures**, in ink and a
  black shadow over a picture of the paper (`glyph_pictures.h`), so no cell
  of its frame has two colours. A cell is a character when every pixel of the
  letter's ink is one colour, every pixel of its shadow black and every other
  the paper's own. A message's lines are nine pixels apart, off the grid, and
  are given in the nearest rows. Both faces and a selection's block, which has
  no shadow, are read as well.

It is a read, like the framebuffer: taken between runs, computed on the
spot, not machine state, in no hash and no recording.

### The two doors

- **The page:** `Machine.screenText()` in `hosts/web/page/host.mjs`
  answers `{ rows: [{ y, runs: [{ x, text, fg, bg }] }] }`, `x` and `y`
  in cells, `fg` and `bg` palette indices; or `{ rows: null, reason }`.
  A run is text in one pair of colours; a single blank is a space inside
  a run, two end it. `screenTextRows()` is the grouping, exported on its
  own. Under it, `af_machine_screen_text` (ABI 2.3) fills a caller's
  buffer with three bytes a cell — character, ink, paper — and names the
  reason.
- **The desktop:** `--dump` writes `PREFIX.txt` beside `PREFIX.ppm`, and
  `--dump-every` a `.txt` beside each still: a `screen-text REASON`
  line, then per row a `text`, an `ink` and a `paper` line, `#` for a
  cell that is not text and `%` for an ambiguous one
  (`hosts/sdl/src/screen_text_dump.h`). `tools/drive.mjs` writes the
  page's answer as `.json` beside its stills, and the two hosts agree on
  every still of the same run.

### The check

`tests/core/machine/screen_text_test.cpp` holds the matcher and the
lookup down in CI with this project's own glyphs laid out as the
program lays its font out. `tests/visual/text-create.leg` holds eight
screens of leg 0 — the main menu, the four creation lists, the name
prompt over the rolled character, the party menu and Modify — to the
digests of the program's own `.txt` output, over a copy of the disk
(`scripts/visual-legs.py`'s `text` line). `curse-text-create.leg` holds
eleven of Curse of the Azure Bonds with `modern-controls` on, from the
title's bar through a character's creation, where every highlight is a
block with a margin and is read by the second reading above; the
title's bar and the race list read the same, byte for byte, with the
seam off.

## 11. The key card (#427)

The game's keys, by context, readable from either shell without leaving
the game. The controls are undiscoverable rather than missing: a list
steps on Home and End, a bar's highlight on `,` and `.`, and the 3D view
walks on the arrows, and nothing on the screen says so.

**One table, two readers.** The card is data in `hosts/common`
(`amberfolio/host/key_card.h`, `src/key_card.cpp`): contexts, each a list
of rows of *keys*, *what they do* and, for a seam's key, the seam. Neither
shell keeps a second copy, so a change to the card is a change to that
file.

**A program is shown its own card** (#556, #610). A context or a row may
name a program, by `key_card_program()`'s word for an edition (`edition::word`: `pool`, `curse`, `blades`, `pools`,
`champions`, `knights`, `queen`), and is then shown only while that program runs; one that names
none is true of every program, and only the desktop's own keys and the
page's name none, each shown by its own host. A screen the first two games share is in the table once for each
of them, over one list of rows, so a context's `id` is unique within a
program's card and not across the table. Curse of the Azure Bonds has no
wilderness context and has one for its overland journey; its Modify has
a context of its own, for the name field; and where the first two
programs differ on a key each has a row. Secret of the Silver Blades has
six contexts of its own and no other; The Candle Tithe has three, with only
the keys a seam gives it, because its screens name their own; Pools of Darkness, Champions of
Krynn, Death Knights of Krynn and Gateway to the Savage Frontier have ten
each, the overland among them, with Secret's rows for the journal; Treasures
of the Savage Frontier has nine, its overland being walked as a town is; and
The Dark Queen of Krynn has ten of
its own rows throughout (all below). With no
program, or one this build does not recognize, the card is the
baseline's. The JSON carries `program` on every context and row and
`programs`, each word with its program image's SHA-256 and its **note
under the card** (`legend`; the top-level `legend` is the baseline's,
and Secret of the Silver Blades' and The Dark Queen of Krynn's are their
own, as is the one Pools of Darkness, Champions of Krynn, Death Knights of
Krynn and the two Savage Frontier games share),
so a page gets the word from `Machine.programFingerprint()` through
`keyCardProgram()` and the note through `keyCardLegend()`. A page that
ignores `program` shows every game's contexts together. The JSON gained
fields and no export moved, so the ABI version does not.

| host | where | how it reads the table |
| --- | --- | --- |
| desktop | the toggle panel's second view: the right mouse button, or the Menu key, steps hidden, seams, card, hidden. Up and Down, or a click, turn the page; one context to a page | `host::key_card_for()` over the seam engine and its `known_edition()` (`src/key_card_view.*`) |
| page | the *the game's keys* box, under the seam list | `Machine`-less `readKeyCard()` over `af_web_key_card_json` (ABI 3.1), filtered by `visibleKeyCard()` for the loaded program's `keyCardProgram()` word, all in `page/host.mjs` |

Both are drawn by the shell and never into the game's screen. The page
redraws the card when the set of seams that are on changes; the desktop
builds it at every paint.

**Beside it, the controls page.** `page/controls.html`, linked from the
box, lists every controls improvement by screen, the enhancement each one
needs and what each trades (#448), and the one look, the selection as a
block (#453, #483, #555), in a part for each game (#556): a row is true
of the game whose part it is in. Every one is the single
`modern-controls` seam (#473), and the page says so in its legend.
Secret of the Silver Blades' part says that no improvement is on that
game yet and lists its own keys untagged (#610). It is the dev page's furniture, served with it and
not released, like `index.html`; the keys per screen stay the card's.

**A seam's keys show only while it is on.** A row names a seam id, and a
context left with no row to show is not shown. Adding a seam's keys is one
line in `key_card.cpp`, in the context where the key is pressed.
`tests/key_card_test.cpp` holds every named seam to `all_seams()`, so a
row for a seam that was renamed or never merged is a red test; the four
seams that take a key today (automap, journal, Encamp Fix and
`modern-controls`) are pinned there as the floor. `modern-controls` has a
row in every context where one of its pieces takes a key or draws a
selection, shown while it is on. Each
shell has its own context for the keys it takes for itself (the desktop's
are in §2's table); the page has none, because it takes none.

**The keypad is not needed.** In every bar the program reads in raw mode
(the 3D view, the wilderness, pick-lists, combat's move, Modify) the
digits `8 2 4 6` act as Up, Down, Left, Right, `7 1` as Home and End and
`9 3` as PgUp and PgDn, whether typed on the keypad or on the number
row. The card says so once, under every context, and adds that with
`modern-controls` on walking is a mode the party's bar starts with `Move`
and ends with `Exit`, and the number row's `1` to `8` pick a party member at
the main menu (the keypad's digits keep their meaning; the seam tells them
apart by scan code). Secret of the Silver Blades' note says only what is
true there: its number row's `8 2 4 6` are its arrows, and Home and End
do nothing in its lists or at its party menu.

**How each row was checked.** Driven under SDL's dummy drivers with
`--press`, reading the screen text and the stills beside them
(`docs/playable.md`): the 3D view's four moves and the party-member
cursor, on both the arrows and the number row; the wilderness's four moves
and the same cursor (Tab does nothing there); a bar's capital letter,
`,` and `.` (watching `0x6B2B`), Y and N with Return ignored at a Yes/No
question, Return ignored at the exploring and camp bars, Esc leaving
camp; a list's Home, End, Return, Esc and wrap, with Up, Down and a
too-short list's PgUp and PgDn doing nothing; the member picker's Home,
End, Return and Esc; combat's Move with all four arrows and two diagonals
on the number row, Esc, Aim with N, P, M, arrows and E, Quick, and Done's
second bar; Modify's Up, Down, Left, Right, `6`, `4`, `K` keeping, Esc and
`E` restoring, and Return doing nothing; a name's Backspace, Esc
accepting, Return and lower case shown as capitals; Tab, the camp bar's F
and the Notes log's N, Up, Down, Return, N, P and Esc with those seams on;
the main menu's capital letters and Home and End, and, with the seam on,
Up, Down and Return there (at the party-setup screen and at a training
hall); and, with `modern-controls` on, a name's arrows, Home, End and
function keys typing nothing (the name prompt at creation and the
code-word challenge).

**Rows that rest on two readings, not a drive.** A list's PgUp and PgDn
(no list in the shipped saves is longer than its window; the routine
that pages and the bar's NEXT and PREV letters agree); moving into an
enemy attacking (the routine, and the prompt's own *Move/Attack*); T in
Aim (the routine, and TARGET appearing on the bar when one is in range);
E in the member picker and in Modify (the routines, and the bar's EXIT);
and the desktop's own keys (§2's table and
`keymap.cpp`). A row that a drive contradicted was fixed before it was
written: Return does not step Modify's rows, though one routine reads as
if it does.

**Curse of the Azure Bonds' rows** were driven the same way on the Steam
copy (`docs/playable-curse.md`, `docs/modern-controls.md`), with no seam
unless one is named: the journey bar's `,` and `.`, Return taking its
lit command, the list of places on Home and End with the arrows doing
nothing, and Escape there going to the lit place; with `modern-controls`
on, Left and Right on that bar and Up and Down in that list; Escape
leaving camp and a shop's list and doing nothing at the member picker;
a list's Home, End, `7`, `1`, PgUp and PgDn, its wrap, and, with the
seam, Up, Down, `8` and `2`; the picker's Home, End, `7`, `1` and
Return; combat opening a turn on the move, the four diagonals, Escape
putting the fighter back where the move began, Aim with N, M and E, and
Done's second bar; Modify's Home and End, Right raising a score, `K`
keeping, and Escape and `E` restoring; a name's Backspace and Escape
accepting. Resting on a reading for that program: the number row's `9`
and `3` in a list, an arrow at combat's command bar starting a move
(Right driven), E at the picker and in a list (the bars' EXIT), and
every row the two programs share that is not named here. Left off its
card because nothing verified them: T in Aim, moving into an enemy as an
attack, Modify's `6` and `4`, and Return at Items.

**Secret of the Silver Blades' rows** (#610) are its own on every
screen: the exploring view, the command bars, the party menu, the
pick-lists, combat and a line of text. Every one was driven on the Steam
copy (`docs/playable-secret.md`, "The program's own controls" and its
legs), with no seam unless one is named: at the party's bar Up and Down
stepping the current member and Left and Right the lit word, on the
arrows and the number row, and Escape, `,` and `.` doing nothing; `M`
and Return on `MOVE` starting the program's own walk, and in it Up and
`8` stepping, Left, Right and `4` turning, Down turning round, Return
and `E` ending it and Escape doing nothing; a bar's letters, Return,
Y and N, Escape leaving camp and a member's sheet, and `E` then `N`
leaving a treasure screen; the party menu's Up, Down, `8` and `2`, and
Home and End doing nothing, its letters too but with `modern-controls`; a list's Up, Down, `8`, `2` and
Return, Home and End doing nothing, `E` leaving it and Escape leaving a
shop's list and the one the party menu opens; in a fight `M` and the
arrows moving the fighter, the bar counting the moves left, an arrow at
the command bar stepping its lit word and moving nobody, Escape putting
the fighter back where the move began, Aim with N, P, M, the arrows and
E, View, Quick, Done's bar and `N` at the end; and a line's letters,
digits, Backspace, Return, Escape accepting and the arrows typing
nothing. With `message-pause` on, a key ends a pause and does nothing
else (`docs/playable-secret.md`). Left off because nothing drove them:
the member picker and Modify, PgUp and PgDn, combat's diagonals, `2`
while walking, and Home and End at the party's bar, where `End` was seen
to step the member back once and `Home` to do nothing, too little to
write a row from.

**Pools of Darkness' rows** are its own on every screen but the journal's,
whose rows are Secret's. Driven on the Steam copy, seam off unless one is
named: at the party's bar Up and Down stepping the member, Left and Right
the lit word, Escape doing nothing; the walk's start on `M`, `8`, `2`, `4`
and `6`, and its end on Return, `E` and Escape; the overland's four
directions and its diagonals, `E` and Escape; Escape leaving camp, a
sheet, a list and the member picker, where `E` does nothing; the party
menu's arrows and Return, `L` and Home doing nothing with no seam; in a fight the arrows over
the two rows, `M` and a move, Escape putting the fighter back, a diagonal,
Aim's N, P and M and its cursor, Use, View, Guard, Delay, Quick and End;
Modify's arrows, its name field, `K`, `E` and Escape; and every row that
names `modern-controls` with it on. Resting on a reading: Up and Down in a
shop, PgUp and PgDn in a list, and the letters of a bar nobody opened.

**Champions of Krynn's rows** are its own for the walk, the overland and a
fight, Pools of Darkness' for the party menu, the bars, the lists, the
picker and Modify, and Secret's for a line of text and the journal. Driven
on the Steam copy, off unless one is named: the walk's `M`, the arrows and
`8 2 4 6`, its end on Return and `E`, and on Escape with `modern-controls`;
the overland's eight directions; Escape leaving camp, a sheet, a list and
the picker; a fight's one-row bar, the move and its Escape, Aim and its
cursor, and the letters under Done. Resting on a reading: PgUp and PgDn in
a list.

**Death Knights of Krynn's rows** are Pools of Darkness', which its bars,
lists, walk, overland and fights are, and Secret's for a line of text and
the journal. Driven on the Steam copy: the party menu's arrows and Return,
its letters doing nothing with no seam; the picker and Modify; the walk's keys; the
overland's eight directions; Escape leaving camp, a sheet, a list, a walk
and a fight's move; the fight's two rows, its aim and cursor; and every row
that names `modern-controls` with it on. Resting on a reading: PgUp and
PgDn in a list, and Up and Down in a shop.

**The Dark Queen of Krynn's rows** are its own on every screen, because it
is another engine. Driven on the Steam copy, off unless one is named: the
walk's four arrows; Home, End, Up and Down stepping the member at camp and
at the party menu; Escape leaving camp, a sheet and a list, and doing
nothing at the party's bar; the overland's directions and its `E`; an item
list's rows, and Return taking `Rdy`; a fight's arrows moving at once, `D`,
and Escape in a move putting the figure back; Aim's letters; the pages of a
new character, whose pointer the arrows push from button to button and
Return presses; Modify's Up and Down, its Left and Right, and Escape; a
name's letters, with Left rubbing one out and Escape giving the character
up; and every row that names a seam with it on. Resting on a reading: Alt
with S and with T, PgUp and PgDn in a list, and Space in a fight.

**Gateway to the Savage Frontier's rows** are Pools of Darkness', which its
bars, lists, picker, fights and Modify are, but for its own on the overland,
where the party turns and steps as in a town, and Secret's for a line of text
and the journal. Driven on the Steam copy, off unless `modern-controls` is
named: the party menu's arrows and Return; the picker, and its digits with the
seam on; Up, Down, `8` and `2` stepping the member at the party's bar, and
Left, Right, `4` and `6` the word; the walk's keys and its end on Return, `E`,
Escape and `0`; the overland's; Escape leaving camp, a sheet, a list and the
picker, and doing nothing at a question; a fight's two rows, a move and its
diagonals, Escape putting the fighter back, and Aim's N, P, M and C; PgUp and
PgDn in a shop's list; Modify's fields and its name; a name's letters, where
the arrows type nothing and Escape accepts it; and every row that names a seam
with it on.

**Treasures of the Savage Frontier's rows** are its own for exploring, the
overland with it, for the bars and for a line of text, Pools of Darkness' for
the party menu, the lists, the picker, a fight and Modify, and Secret's for
the journal. Driven on the Steam copy, off unless one is named: Up and Down
picking a member at the party's bar and Escape starting a walk there; the
walk's keys, `8 4 6 2` among them, and its end on Return, `E` and Escape; the
same on the overland; Escape leaving camp, a sheet, a list and the picker;
PgUp and PgDn in a shop's list; the fight's two rows, a move and its Escape,
Aim and its cursor; Modify's fields; a name, where Escape accepts it and the
arrows type digits; and every row that names a seam with it on.

## 12. A line of text, being read (#504)

Whether the program is reading a line of text right now: a new character's
name, a script's free-text answer, a script's number prompt, or the code
word at the copy-protection challenge. All four go through the program's
one line editor (`docs/seams.md` §10, "The edit keys"); The Dark Queen of
Krynn has a second, for a number, which counts as well. A page that paints
a keyboard of its own polls this once a frame, puts the keyboard up when it
turns true and takes it down when it turns false, and never works the same
thing out from the screen.

| call | answers |
|---|---|
| `af_machine_text_entry(box)` | `AF_TEXT_ENTRY_READING` (1), `AF_TEXT_ENTRY_NOT_READING` (0), or `AF_TEXT_ENTRY_UNKNOWN` (2) |
| `Machine.textEntry()` (`page/host.mjs`) | `true`, `false`, or `null` for unknown |

- **Where it comes from.** The `text-entry` piece of `modern-controls`
  notes the editor's first instruction and its one return
  (`core/src/machine/seam_text_entry.cpp`, `machine/text_entry.h`), on
  each program (`docs/modern-controls.md`).
  Reading runs from the entry until the line is accepted with Return or
  abandoned with Esc. A caller that asks again, after a number that was not
  one, enters again.
- **Unknown, and not "no", while nothing watches.** With `modern-controls`
  off or unavailable, or no program loaded, the answer is unknown: telling
  a page "not reading" would be a guess.
- **Observation.** It is kept in one of the seam's own words. It is not
  machine state, it is in no hash and no serialization, and a replay
  rebuilds it. It is dropped when the seam is turned on again or the
  machine is reset, so a page never reads a crossing whose other half
  nobody saw.
- **The desktop host** prints the state the run ended in, beside the seam
  lines: `amberfolio: text-entry reading` or `text-entry not-reading`, and
  nothing while it is unknown.

## 13. Where the party is (#520, #521, #523)

What a sighted player takes from the 3D view, the automap panel, the
overland window and the combat grid, as data: the party's square and
facing, what is on each face around it, the squares it can see, the map it
has explored, the terrain of the travel window, and in a fight who stands
where, how far each is from whoever is acting, and where the aim cursor
is. Screen text (§10) carries the menus; this
carries the places, which are not text. A screen reader turns it into
"door ahead, wall on the left"; an assistant walks from it instead of from
screenshots.

| call | answers |
|---|---|
| `af_machine_scene_json(box, out, cap)` | the scene as JSON, `null` while nothing knows; the length without the NUL, so ask with a null `out` first |
| `Machine.scene()` (`page/host.mjs`) | the parsed object, or `null` |

The interior screen (game mode 4, the sixteen-by-sixteen grid):

```json
{"screen":"explore","disk":3,"area":0,"zone":"NEW PHLAN",
 "x":4,"y":13,"facing":"west",
 "around":{"ahead":"wall","right":"open","behind":"wall","left":"wall"},
 "view":[{"x":4,"y":13,"north":"open","east":"wall","south":"wall","west":"wall"},
         {"x":4,"y":12,"north":"door","east":"wall","south":"open","west":"wall"}],
 "map":[ ...the same shape, every revealed square the automap panel draws... ]}
```

The interior screen where the area's script numbers the squares itself
(Secret of the Silver Blades' ruins, #609):

```json
{"screen":"explore","disk":1,"area":32,"zone":"RUINS",
 "x":13,"y":19,"facing":"north","stored":{"x":11,"y":4,"facing":"south"},
 "around":{"ahead":"wall","right":"wall","behind":"wall","left":"open"},
 "view":[{"x":11,"y":4,"north":"wall","east":"open","south":"wall","west":"wall"}, ...],
 "map":[ ...,{"x":13,"y":19,"north":"wall","east":"wall","south":"door","west":"open"}, ...]}
```

The overland (game mode 3, view kinds 2 to 4):

```json
{"screen":"travel","disk":6,"area":25,"zone":"WILDERNESS",
 "x":2,"y":29,"facing":"west",
 "window":{"x":0,"y":27,"rows":[[{"terrain":2,"move":"open"}, ...5], ...5]}}
```

The overland walked on a picture (game mode 3 of Pools of Darkness and of
the Krynn games, and mode 4 of Treasures of the Savage Frontier), or on a
sheet of its own (Gateway to the Savage Frontier):

```json
{"screen":"travel","disk":1,"area":17,"zone":"MOONSEA",
 "x":25,"y":5,"facing":"northwest","window":null}
```

The overland as a journey (Curse of the Azure Bonds' game mode 3, #586):

```json
{"screen":"journey","disk":1,"area":80,"place":"SHADOWDALE"}
```

A fight (game mode 5, the tactical grid):

```json
{"screen":"combat","disk":6,"area":25,"zone":"WILDERNESS",
 "turn":0,"waiting":true,"nearest":2,
 "aim":{"mode":"target","x":25,"y":12,"under":2,"range":2,"target":true},
 "combatants":[
   {"name":"HULK","side":"party","player":true,"standing":true,"status":"okay",
    "x":27,"y":13,"width":1,"height":1,"hp":51,"ac":10},
   {"name":"MULE","side":"party","player":true,"standing":true,"status":"okay",
    "x":28,"y":13,"width":1,"height":1,"range":1,"hp":82,"ac":7},
   {"name":"TIGER","side":"enemy","player":false,"standing":true,
    "status":"okay","x":25,"y":12,"width":1,"height":1,"range":2}],
 "window":{"x":24,"y":10,
           "rows":[[{"terrain":23,"move":"open","cost":1}, ...7], ...7]}}
```

- **Coordinates.** x grows east and y south. A square of the grid is 0 to
  15 each way; an overland position is a column 0 to 15 and a row 0 to
  35 of the area. They are the numbers the program's status line prints,
  and `facing` is the letter it prints. On an overland that is a picture
  and prints no numbers (Pools of Darkness, The Dark Queen of Krynn), they
  are the square its mark is on, 0 to 37 and 0 to 14, and `facing` is one
  of eight: `northeast`, `southeast`, `southwest` and `northwest` beside
  the four. The Dark Queen of Krynn's overland is two such pictures, and
  `zone` says which: `NORTHERN TALADAS` or `SOUTHERN TALADAS`. Its maps are
  up to forty squares a side, so a square of one is 0 to 39.
- **The Candle Tithe has one screen here**, `explore`: its square, its
  place and what is in sight. A fight of its is on a small field that is
  not this one's shape, so the answer is `null` from its first frame to its
  last, as on every other screen of its. A wall the party can walk through
  is a `wall` until it has.
- **`stored`**, only where an area's script numbers the squares for the
  status line itself (Secret of the Silver Blades' ruins): the party's
  square on the grid the program has loaded and its facing there, which
  the walls and the 3D view belong to. The script keeps the party on one
  sixteen-by-sixteen grid in pieces, carries it from piece to piece and
  turns a piece as well as moving it, and counts the party's steps, so
  `x`, `y` and `facing` (its numbers, 0 to 255 each way) and `stored`
  differ in square and may differ in facing. `around` and `view` are
  `stored`'s: `around` is the party's own, which no turning changes, and
  `view`'s squares and faces are the loaded grid's, north being its
  north. Absent everywhere else, where the two are one square.
- **`zone`** is the name the automap's panel prints (`AREA <n>` where its
  table has none), without the panel's soft breaks.
- **A face** is `open` (nothing there), `wall`, `opening` (a way through
  drawn in the wall that no rule calls a door: an arch), `door`, or
  `shut` (a shut door: the program asks before the party goes through).
  Doors are the automap panel's own rule (`docs/seams.md` §10, "Doors"),
  in one function both of them call (`core/src/machine/automap_faces.h`),
  so a player who hears "door" and one who sees a yellow leaf are given
  one answer. A border recorded on one side only is read from the side
  that has it, as the panel does.
- **`around`** is the party's own square turned to its facing.
- **`view`** is what the 3D view draws: the party's square first, then,
  nearest first, the squares ahead and beside it that sight reaches by the
  automap's reveal rule. Sight stops at any face, a doorway included.
- **`map`** is every square the automap has revealed on this map, row by
  row, which is what its panel draws. **`null` while the automap seam is
  off**, because then nothing records where the party has been: null is
  "not recorded", and `[]` is "nothing explored yet". Where `stored` is
  given, the squares are the script's, of the sixteen-by-sixteen page of
  its numbering the party is on (the panel shows that page): the squares
  the party stood on, each with the faces of the stored square it stood
  on there, turned as the script turned that piece, and a face the grid
  has solid that the party was carried across a `door`
  (`docs/seams.md` §10, the automap).
- **`window`** is the travel view's 5x5 window, rows from the top, cells
  west to east. `x` and `y` are its top-left cell where the program puts
  it, clamped at the map's edges exactly as the program clamps it; against
  the edge of an area's band the window shows the neighbouring band, so a
  column can be below 0 or above 15. `terrain` is the program's own number
  for a cell, the byte its move step tests, and two cells with the same
  number are the same terrain. `move` is what that step does with it:
  `open`, `blocked` (never), or `river` (only for a party that can cross
  one). **`null` where the overland is a picture** (Pools of Darkness,
  the Krynn games): such a program asks no table whether a square can be
  walked, only the
  area's script once the party is on it. `null` on Gateway to the Savage
  Frontier's sheets too, whose grid has pictures of ground and no terrain
  numbers.
- **A journey is a place and nothing else.** Curse of the Azure Bonds'
  overland is a picture of the region with the party's mark on it, and
  the party goes from place to place off a list: there is no grid to
  stand on, so no `x`, `y`, `facing`, `zone`, `window` or `map`.
  **`place`** is the town the party is at the edge of, by the name the
  program's own line there prints. From the moment a place is taken off
  the list of where to go it is that place, through the question of how
  to get there, the road and whatever happens on it; backing out of the
  choice puts it back. `null` where the program's number names no place
  this build knows. The places it may go to from
  here are the rows of a list the script builds only while it is up, and
  screen text (§10) reads them.
- **A fight has no one square for the party**, so it has no top-level
  `x`, `y` or `facing`: each figure has its own. The grid is 50 columns by
  25 rows, x east and y south, and the screen shows a 7x7 `window` of it
  whose top-left is `x`,`y`, scrolled where the program scrolls it.
- **`combatants`** are the figures in the program's own order, the party's
  first. **The party's own are listed wherever they are**, because a player
  knows where their people are; **an enemy only while any square of it is
  in the window**, because that is all the screen shows of one. `side` is
  `party` or `enemy` as the program keeps it, so a charmed figure has
  changed sides. `player` says the player gives its orders: false for a
  monster, a charmed party member, and one handed to the computer with
  QUICK. `x`,`y` is a figure's top-left square and `width`/`height` how
  many it covers: a large figure covers two each way. A fallen party
  member is `standing: false` with the status the sheet prints
  (`unconscious`, `dying`, `dead`, ...) and lies where it fell; a fallen
  enemy leaves the grid and the list. A figure with no square has no `x`.
- **`hp` and `ac` where the screen prints them**: every party member's,
  and an enemy's only while it is the one acting, whose sheet the panel
  shows. `ac` is the number the sheet prints, negative included.
- **`turn`** is an index into `combatants`, `null` between turns, and
  **`waiting`** is true while the program waits for the player's orders,
  which is only ever on a figure the player commands.
- **`range`** is how far a figure is from the acting one by the aim bar's
  own measure: the longer of the two distances and half the shorter,
  rounded down (`scene_range` in `machine/scene.h`), nearest square to
  nearest square for a large figure. It is the number the bar prints for a
  figure nothing hides; the bar itself offers only figures in sight. Absent
  on the acting figure, and on every figure between turns.
- **`nearest`** is the index of the standing figure nearest the acting one
  on the other side from it: on a party member's turn the nearest listed
  enemy, on a monster's the nearest party member. The first listed wins a
  tie. `null` between turns and when no such figure is listed.
- **The window's `rows`** are the ground under each square: `terrain` the
  program's own number, `move` `open` with the movement it `cost`s, or
  `blocked` (no figure ever steps there), or `edge` (off the grid: a step
  there is a step out of the fight, and the program asks whether to flee).
  A figure standing on a square is in `combatants`, not in the ground.
- **`aim`** is the aim bar while it waits for a key (Aim on the combat
  bar, or a spell's target):
  - `mode` is `target` (Next and Prev step through the figures in sight,
    nearest first, beginning with the acting figure itself at range 0) or
    `manual` (a cursor the arrows move square by square);
  - `x`,`y` is the cursor's square: the target's top-left square, or the
    manual cursor's own;
  - `under` is the index of the figure whose sheet the panel shows: the
    target, or in manual the figure on the cursor's square (a fallen party
    member's body included) when it is in sight. `null` when the panel
    shows no one, or someone not listed (a target outside the window);
  - `range` is the number the bar prints after `RANGE =`, `null` when it
    prints none (manual with the cursor out of sight, or a spell's aim
    from target to target);
  - `target` is whether the bar offers Target.

  **`null` while the bar is not waiting for a key**, which includes the
  moment between two keys while the cursor moves and the bar is redrawn.
  **Absent while `modern-controls` is off**: the program keeps all of it on
  the aiming routine's stack, and only that seam's `aim-watch` piece notes
  where (`docs/seams.md` §10), so absent is "not known" and `null` is "not
  aiming". Every site build turns the seam on. On The Dark Queen of Krynn
  it is never absent: the read finds the bar's own call on the program's
  stack while it waits, and what it is aiming at in the frame above it
  (`core/src/machine/dark_queen_scene.cpp`).
- **A step ahead of the picture, for a moment.** The program moves a
  figure, or scrolls the window, in its back buffer first and copies that
  to the screen when it has drawn everything; between the two the read
  already says where the figure went.
- **Null while nothing knows**: a null handle, no program, a program this
  build has no facts for, a scripted move between areas, and every screen
  none of the four shapes covers — the menus, a shop, the camp, the banner
  after a fight. A host meets a `screen` it does not know as it meets
  `null`.
- **Where the party stands, not what covers the view.** An encounter's
  picture over the travel window, or a vendor's portrait in the 3D view,
  leaves the mode where it was and the party where it was, and the scene
  still answers; screen text says what is being asked.
- **A read.** Out of RAM, between `af_machine_run_until` slices, like the
  screen text: nothing the program can see moves, nothing is kept, and it
  is in no hash and no recording. A page that never asks pays nothing.
  The facts are the automap's and the explored overlay's
  (`docs/explored-overlay.md` §2), read from the program profile
  (`core/include/amberfolio/machine/program_profile.h`), with the move
  step's terrain classes (overlay 14 rel `0x0818`) in
  `core/src/machine/scene.cpp`.
- **The tactical grid's facts**, each read by the fight's setup or round
  loop and by its drawing. The figures: far pointers to their records at
  `0x65B9 + 4·slot`, one-based, and their squares at `0x5F27 + 4·slot`
  (column, row, the slot's number, its shape: 0 off the grid, 1 one
  square, 2 with the one below, 3 with the one east, 4 two by two); slot
  0's shape byte, `0x5F2A`, is the number of slots. The acting figure: a
  far pointer at `0x5D92`. A record: a Pascal name of up to fifteen
  letters at `+0`, the status at `+0x10C` (the sheet's scale, okay to
  gone), in the fight at `+0x10D`, the side at `+0x10E` (0 the party's),
  the computer commanding it at `+0x10F`, sixty less the printed armour
  class at `+0x111`, the current hit points at `+0x11B`. The fallen: a
  count at `0x6715` and seven bytes each from `0x66DD` (the record's far
  pointer, column, row, the ground covered). The fight's block: a far
  pointer at `0x6716`; the drawn window's top-left at `+2`/`+3`; the
  ground from `+7`, fifty bytes a row. A ground number's cost is the first
  of four bytes from `0x2744`: `0xFF` blocks, and ground 0 is off the
  grid.
- **The aim bar's facts** are in `docs/modern-controls.md` ("Aim watch") and
  `core/src/machine/seam_aim_watch.cpp`: overlay 13's two key waits, the
  frame each keeps the cursor, the panel's record and the range in.
- **Both hosts' `--dump`** write it beside each still as `.scene.json`.
- **On Curse of the Azure Bonds** (#555) the same shapes, with that
  program's facts (`scene_facts`, `curse_scene`, and its profile):

  | fact | Pool of Radiance | Curse of the Azure Bonds |
  | --- | --- | --- |
  | party x, y, facing; wall sets | `0x6AAD`..`0x6AAF`; `0x6AAE` | `0x7229`..`0x722B`; `0x722A` |
  | the loaded map; the area record | `0x6A5C`; `0x49D2` (fields `0x186` to `0x1CC`) | `0x7220`; `0x4FB2` (the same fields) |
  | disk; area; in transition | `0x5376`; `0x84DC`; `0x442F` | `0x5C08`; `0x8B78`; `0x47F9` |
  | the view kind | `0x49FA` | none: mode 4 is always the grid |
  | slot records; squares; first body; body count; the fight's block | `0x65B9`; `0x5F27`; `0x66DD`; `0x6715`; `0x6716` | `0x6D4F`; `0x66BD`; `0x6E73`; `0x6EAB`; `0x6EAC` |
  | ground costs; the acting figure | `0x2744`; `0x5D92` | `0x26A4`; `0x6520` |
  | record: length, computer, AC | `0x11D`, `0x10F`, `0x111` | `0x1A6`, `0x198`, `0x19A` |
  | the aim bar's frames: target, range; manual column, row, range, record | `+0x0C`, `-0x30`; `-0x33`, `-0x34`, `-0x38`, `+0x14` (overlay 13) | `+0x0E`, `-0x30`; `-0x33`, `-0x34`, `-0x38`, `+0x16` (overlay 14) |

  - **No travel shape, a journey** (#586): Curse's overland is a picture
    travelled from place to place, and reads `journey` with the place.
    The place is a word of the area record, `+0x338`: the overland
    script's own number for where the party is, which picks the name its
    edge line prints out of a table of fourteen (three towns have two
    numbers, one for each side they are reached from). The script sets
    it when the party comes onto the overland and when a place is taken
    off the list of where to go.
  - **The journey driven** from saves at a town's edge (the `curse-wild`
    snapshot and journeys on from it): the place read is the town the
    program's edge line names at Tilverton, Shadowdale, Ashabenford and
    Dagger Falls; it becomes the place chosen as soon as it is taken off
    the list, through the question of how to get there and an event on
    the road, and goes back when the choice is backed out of; Voonlar
    is read on the road to it. The other six names are the table's own,
    read from the overland script (`ECL1.DAX` block 80) and not seen in
    a run.
  - **The zone names, lairs and door table are kept per program**,
    because they are keyed by disk and area numbers Curse uses for other
    maps. Curse's are a door table and the maps' names
    (`docs/seams.md` §10, the automap), `AREA <n>` where a grid has none:
    a door is a door where its wall graphic is one, as the panel draws it.
  - **The titles are `null`**: the program is in mode 4 from start-up,
    and an area is up only once its script's block, numbered from one,
    is loaded (the area number is zero until then).
  - **The aim** is the aim watch's, as on Pool of Radiance: absent
    while `modern-controls` is off.
  - **Driven** over `curse-fight`'s run: the room at `7,13` with walls
    north, east and south and a door west; the walk west and north along
    the street square by square; in the brawl, six of the party and a
    patron on the squares the picture draws them on, window `22,10`, the
    panel's member the `turn`, the sheet's HP and AC.
  - **The aim, driven** over the same brawl with `modern-controls` on
    (`docs/playable-curse.md` leg 3), each read beside its still: the
    square the cursor is drawn on, the sheet the panel shows and the
    number after `RANGE =`. On Mark's turn at `27,13`, window `24,10`:
    Aim opens from target to target on Mark himself, range 0 and no
    Target; Next is the patron at `28,14`, `under` its index, range 1,
    Target offered; Manual leaves the cursor there with the patron under
    it, and the arrows take it to `27,14` (nobody, range 1), `26,14` (a
    wall: the bar prints no range and `range` is `null`), `26,13` and
    `26,12` (Mathew, range 1, Target); Exit is the patron again from
    target to target, and a second Exit `"aim":null`. On Shara's turn
    Next steps nearest first through Mathew and Ledera (range 1,
    Target), Mark, Philippe, the patron at `28,14` (range 3, no Target)
    and, the window scrolled to `27,11`, Travis at range 7 and a patron
    at `32,11`, range 8. Unit: `SceneOnCurse.*`.
- **On Secret of the Silver Blades** (#609) the grid, the ruins' as
  well, where the status line prints squares of the script's own, and a
  fight anywhere, with that program's facts (`secret_scene`, and its
  profile):

  | fact | Secret of the Silver Blades |
  | --- | --- |
  | party x, y, facing; wall sets | `0x89D7`..`0x89D9`; `0x89D8` |
  | the loaded map; the area record | `0x89CE`; `0x67C6` (the geometry block at `+0x18A` and the 3D word at `+0x1CC`, as on the first two) |
  | disk; area; in transition | `0x7420`; `0xA4C2`; `0x59B5` |
  | the view kind | none: mode 4 is always the grid |
  | the square the status line prints | the area record's `+0x3FA` and `+0x3FC`, `0xFF` in the first says the stored one; the script's quarter turns at `+0x3FE` |
  | slot records; squares; first body; body count; the fight's block | `0x8571`; `0x7EDF`; `0x8695`; `0x86CD`; `0x86CE` |
  | ground costs; the acting figure | `0x1A9E`; `0x7D38` |
  | record: length, computer, AC | `0x1B7`, `0x1A9`, `0x1AB` |
  | the aim bar's frames: target, its square, range; manual range, record | `+0x14`, `+8` and `+6`, the word at `-0x31`; `-0x38`, `+0x1E` (overlay 16) |
  | the manual cursor's column and row | not in the frame: DGROUP `0x8E1F`, `0x8E20` |

  - **The map's format is the first two programs'**, by the program's
    own three routines over it (overlay 32: a face's kind at `+0x0697`,
    whether a face lets the party through at `+0x0568`, a square's own
    byte at `+0x079A`): plane 0's nibbles north and east, plane 1's
    south and west, plane 3 two bits a face. The wall sets' words are at
    a stride of four from `0x89D8`, slot 1 at `+4`: block 21 in the
    town and 7 in the ruins.
  - **The maps are named and no door graphic is measured.** `zone` is
    the automap's name for the area (`docs/seams.md` §10, the automap):
    `NEW VERDIGRIS` in the town, `RUINS` on every square of the ruins'
    numbering, `WELL OF KNOWLEDGE` at the mayor's portal; `AREA <n>`
    for the wheel lift, the opening and the title's demonstration. A
    door is what the loaded map says itself, as on a map of Pool of
    Radiance the table has no row for: the kinds it has shut somewhere,
    or, with none shut, every way through.
  - **`map` is the automap's**, as on the first two programs, while it
    is on (#609): driven down leg 3, at `15,8 E` it lists the squares
    walked from the mayor's house, his door a `door` south of `3,4`; in
    the ruins, the page of the script's numbering the party is on.
  - **The titles and the opening's pages are `null`.** The program is in
    mode 4 from start-up: the area number is zero until the first
    script is loaded, and the geometry block's word is zero while the
    script that is up has loaded none, which the opening's is (block
    17).
  - **The ruins read both squares** (`stored`, above). The line's
    routine (overlay 27 `+0x316A`) prints the low bytes of the area
    record's `+0x3FA` and `+0x3FC` unless the first word is `0xFF`, and
    the facing byte plus twice the word at `+0x3FE` while the 3D word is
    set (plus it once while it is clear; a sum that falls between two
    facings reads `null`). Nothing in the program but an area's script
    writes the three, and the town's script leaves `0xFF`. The ruins'
    keeps the party on one grid (the same map bytes, wall set and
    geometry block throughout), carries it from piece to piece through
    faces the program's step refuses, turned as well as moved, and adds
    one to its square in the direction of every step
    (`docs/playable-secret.md`, the watch list). **For a moment after an
    area changes** the record still holds the last script's numbering
    and the party the square it left, as a stored square is stale across
    any change of area; the automap believes neither until the party's
    bar is up (`docs/seams.md` §10). **A fight there reads**: it has no
    square for the party.
  - **The aim** is the aim watch's, as on the first two: absent while
    `modern-controls` is off, which on this program is that piece and
    text entry and nothing a player sees (`docs/modern-controls.md`).
    Both routines are rewritten. From target to target the routine is
    handed the target's square beside its record, and **after manual's
    Exit a square and no record**: `mode` is `target`, `x`,`y` that
    square, `under` `null` whoever stands there, because the program
    draws nobody's sheet for it (the one on the panel is left from
    manual), `range` what the bar prints and `target` false.
  - **Driven** over `docs/playable-secret.md`'s legs, each read beside
    its still. The town: `3,3` south in the mayor's house with a wall
    behind and on the left, and at `3,4` a `door` ahead; `3,8` south with
    the wall on the right; east along the street, a `door` on the right
    at `7,8` and `10,8` where the program prints the sign over a door,
    and at `15,8` the gate a `door` ahead and a wall on the right; the
    square the status line prints each time. The ruins (leg 15, with the
    automap on): at every step out and back `x`, `y` and `facing` were
    the line's and `stored` the party's bytes; at the arrival `0,15`
    east, `stored` `11,2` east; after stored `14,2`'s east face, `4,15`
    and `10,3`; on the piece turned half round, `13,19` north and
    `stored` `11,4` south with a wall `ahead` on the stored grid's south;
    `map` the page the panel drew, the faces walked through `door` on
    both sides. The fight of
    leg 4, window `24,10`: six of the party and four enemies on the
    squares the picture draws them on, three of the enemies two squares
    wide, the diagonal wall `blocked`, the panel's member the `turn`
    with the sheet's hit points and armour class; `player` false for
    each member once QUICK gives it to the computer; on an enemy's turn
    its own hit points and armour class; a fallen enemy gone from the
    list; `null` at the banner after the fight.
  - **The aim, driven** on Dominic's turn at `29,14` (leg 9): Aim opens
    from target to target on Dominic himself, range 0 and no Target;
    Next is Malachite at `28,14` (range 1, Target), then Paine at
    `28,13` (range 1, Target), then Morgaine at `27,14` (range 2, no
    Target); Prev is Paine again; Manual leaves the cursor on Paine, and
    the arrows take it to `27,13` (Guy, range 2), `27,12` (a hippogriff,
    range 3), `27,11` (another, range 4), `28,11` (nobody, range 3) and
    `28,12` (the first hippogriff's second square, range 2), each with
    the sheet the panel shows and the number after `RANGE =`; Exit is
    the square `28,13` from target to target with nobody under it (the
    window scrolled to `25,10`), and a second Exit `"aim":null`.
  - **Not seen in a run**: a party member falling (the fallen's table
    is where the code that matches Curse of the Azure Bonds' puts it,
    at Curse's distances from the tables a run did confirm), the
    transition flag set (its sites are Curse's, instruction for
    instruction; a still never falls inside one), a spell's aim, and a
    target outside the window. Unit: `SceneOnSecret.*`.
- **On Pools of Darkness** the grid, the overland walked on its picture,
  and a fight, with that program's facts (`pools_scene`, and its
  profile):

  | fact | Pools of Darkness |
  | --- | --- |
  | party x, y, facing; wall sets | `0xA9F3`..`0xA9F5`; `0xA9F4` |
  | the loaded map; the area record | `0xA9EA`; `0x87F8`, whose fields are **bytes**: the geometry block at `+0x12`, the 3D byte at `+0x21` |
  | the overland: up, column, row | the area record's `+0x23` (1), `+0x24`, `+0x25` |
  | disk; area; in transition | none, so `disk` is always 1; `0xC580`; `0x7DE7` |
  | slot records; squares; first body; body count; the fight's block | `0xA583`; `0x9EF1`; `0xA6A7`; `0xA6DF`; `0xA6E0` |
  | ground costs; the acting figure | `0x3EBA`; `0x9CEE` |
  | record: length, computer, AC | `0x1FE`, `0x1F0`, `0x1F2` |
  | the aim bar's frames: target, its square, range; manual range, record | `+0x14`, `+8` and `+6`, the word at `-9`; `-0x10`, `+0x1E` (overlay 19) |
  | the manual cursor's column and row | not in the frame: DGROUP `0xAEE5`, `0xAEE6` |
  | the bar's words, where Target is number 3 | twenty pairs from DGROUP `0xAB0E`, `0xFF` for none |

  - **`zone`** is the panel's name for the place (`docs/seams.md` §10), and
    `MOONSEA`, `MOANDER` or `KALISTES' DIMENSION` on the three travel maps.
  - **A town that is a menu is `null`** (script 27, most towns after the
    story's end): the program is in mode 4 with the last place's grid and
    square still in memory, under a picture of the town.
  - **A later wave of a fight** waits off the grid with a status past the
    sheet's scale, and is not listed.
  - **Driven**, each read beside its still. New Phlan's streets, the
    square and facing the line prints; for a moment after the party
    crosses between two maps of a town the line still prints the square
    it left. The overland: the mark's square at the arrival (`26,6`), and
    after steps west, north, south, east and northwest; a step onto the
    water, which the script puts right with a line about a boat, reads
    the square the party is left on. The arena's fight, window `24,9`:
    six of the party and eight ettins, one square wide and two high; two
    of the party standing and three bodies on the squares they are drawn
    on; a fight on the overland. The party menu, the camp, a shop, a
    temple, the treasure and the start-up question read `null`.
  - **The aim, driven** on Dominic's and Binky's turns: Next to an ettin
    at range 1 with Target and at range 2 without; Manual's cursor over
    Binky, over Paine and over an empty square at range 2; Exit is the
    square with nobody under it, and a second Exit `"aim":null`; a
    spell's aim prints no range.
  - **Not seen in a run**: a step northeast, southeast or southwest, the
    transition flag set, and manual's cursor out of sight. Unit:
    `SceneOnPools.*`.
- **On Death Knights of Krynn** the grid, the overland walked on its
  picture, and a fight, with that program's facts (`knights_scene`, and its
  profile). `disk` is 1 to 3. The overland is up while the area record's
  `+0x1F7` says so, and the square is at its `+0xC3` and `+0xC4`. A fight's
  tables are the figures' records `0xBC1D` and squares `0xB58B`, the fallen
  `0xBD41` (count `0xBD79`), the block `0xBD7A` and the ground's cost
  `0x4420`; a record is 216 bytes, whose computer flag is `+0xCA` and
  armour class `+0xCC`; manual's cursor is at `0xC4C9` and `0xC4CA`. The
  outpost's vault, a menu, is `null`. Unit: `Knights.TheSceneSaysWhereThePartyIs`,
  `Knights.TheOverlandIsASquareOfThePicture`,
  `Knights.AScriptWithNoGridIsNoScene`.
- **On Treasures of the Savage Frontier** the grid, the overland and a fight,
  with that program's facts (`treasures_scene`, and its profile). `disk` is
  always 1. The overland is up in the adventuring mode, 4, while the area
  record's `+0x3F` is 1: `screen` is `travel`, the square and the facing are
  the party's own, 0 to 15 each way, and `window` is `null`. A fight's tables
  are Pools of Darkness' at their own places: the figures' records `0x9BC6`
  and squares `0x9534`, whose count is the byte at `+2`, the fallen `0x9CEA`
  (count `0x9D22`), the block `0x9D24`, the ground's cost `0x43F8`; a record
  is 510 bytes, whose computer flag is `+0x1F0` and armour class `+0x1F2`;
  the aim bar's frames are Pools of Darkness' too, in overlay 22, and
  manual's cursor is at `0xA5D7` and `0xA5D8`. **Driven** in Llorkh, in the
  keep, over the overland and in their fights, with both of the aim's
  cursors. Unit: `Treasures.TheSceneSaysWhereThePartyIs`,
  `Treasures.TheOverlandIsASquareOfItsPicture`.

- **On Champions of Krynn** the grid, the overland walked on its picture,
  and a fight, with that program's facts (`champions_scene`, and its
  profile). The square is the one the program keeps, and the facing the
  one its line prints: two scripts turn it (the area record's `+0x3FE`).
  A fight's tables are in Secret of the Silver Blades' order: the figures'
  records `0x68D1` and squares `0x623F`, the fallen `0x69F5` (count
  `0x6A2D`), the block `0x6A2E`, the ground's cost `0x1EE4`; a record is
  409 bytes, whose computer flag is `+0x18B` and armour class `+0x18D`.
  Unit: `ChampionsScene.*`.

- **On Gateway to the Savage Frontier** the grid, the overland and a fight,
  with that program's facts (`gateway_scene`, and its profile). The mode is 3
  on the walls and on the overland, and the area record's `+0x1CC` tells them
  apart; the square is in the same three bytes on both. The overland's is 0
  to 15 each way on one of six sheets, and `zone` says which, as `FRONTIER,
  WEST`. A fight's mode is 4, and its tables are in Curse of the Azure Bonds'
  order: the figures' records `0x7FF0` and squares `0x795E`, whose count is
  the byte at `+2`, the fallen `0x8114` (count `0x814C`), the block `0x814E`,
  the ground's cost `0x31AC`; a record is 422 bytes, whose computer flag is
  `+0x198` and armour class `+0x19A`; manual's cursor is at `0xA1C7` and
  `0xA1C8`. **Driven** in three places, over the overland and in their fights,
  with both of the aim's cursors. Unit: `GatewayScene.*`.

### Beside a fight's window (#719, #722)

`widescreen` draws two squares and four pixels of a third each side of a
fight's window, and of Pool of Radiance's overland's
([`explored-overlay.md`](explored-overlay.md), "Beside the window"), from
what is in memory (`core/src/machine/wide_field.cpp`). What it reads beyond
the facts above, on Pool of Radiance:

- **The ground's picture** is the last of a ground number's four bytes, as
  it is, in the overland's two banks. Off the grid is ground 0.
- **A figure's picture** is behind a far pointer at `0x5E5A`, eight bytes a
  slot, and its slot is the record's `+0xBF`: rows, columns of eight pixels
  at `+2`, the bytes of it at `+0x11`, a far pointer to the mask at `+0x13`,
  the pixels from `+0x17` as a square's are. The mask is a byte a column,
  for all four planes, and where it is set the ground stays. The record's
  far pointer at `+0x108` has the facing at `+9`; 4 to 7 are drawn mirrored.
- **Which figures are drawn.** The program draws the ground, and then the
  figures in the order of their slots, and asks two things of each: a shape,
  and the record's in-the-fight byte. It does not ask whether anyone can see
  the figure: one that is invisible is drawn like the rest. So the sides ask
  the same two, and show nobody the window would not. The fallen of the
  party are ground, a number of their own put in the grid, and come with it;
  the other side's fallen lose their shape and are gone.
- **The marker** under whoever is acting or aimed at is picture slot `0x19`,
  on each square of the figure, over the ground and under the figure. A
  large figure half in the window has it under both halves.

The same on the other three of its series (`core/src/machine/view_program.cpp`;
how a picture is laid out is `docs/seams.md` §10's, "The smooth view"):

| | Curse | Secret | Pools |
| --- | --- | --- | --- |
| the squares' pictures | `0x65E8`, two banks | `0x7E0A`, two banks | `0x9DC0`, one |
| the figures' pictures | `0x65F0` | `0x7E12` | `0x9DC4` |
| a record's picture slot; its far pointer | `0x143`; `0x18D` | `0x155`; `0x1A1` | `0x19C`; `0x1E7` |
| the facing behind that | `+9` | `+9` | `+8` |
| what a square off the grid is drawn as | ground 0 | ground 0 | ground `0x15`, as is any number past `0x45` |

**When the sides change.** The window is drawn from memory as well and
compared with the frame, a square at a time. When each is what memory says,
the sides are drawn anew. While some are still what they were they stay with
the window: a scroll is in memory up to five seconds before it is on the
screen, and a step most of one. So a figure that steps between the two is in
one of them and not in both. Up to six squares may be something else, which
is a missile, a blow or a death, and the sides are kept current beside it.
More than that for three quarters of a second is no fight's window.

**Driven**, in seven fights and with figures of all four shapes, the large
ones put in an ordinary encounter's place on a scratch copy. Every square of
the window was the frame's pixel for pixel, but for the acting figure's and
those next to it in the middle of a step or a blow, what was in flight, and
the last rows of a window going up. Of 7,038 squares of the sides, 7,035
were the same as in the window of another frame that had the square and the
same figure on it; in the other three the figure there was the acting one,
with the marker under it. Unit: `WideFieldTest.*`, `*FightFieldTest.*`.

## 14. The mouse (#683)

A machine has a mouse when a host plugs one in, and no host does unless
a person asks: Pool of Radiance and Curse of the Azure Bonds do not read
one, the other games do, and a program that finds a driver is a
different run from its first question on. `docs/machine.md` §5 has the
driver and the cursor; this is the host's half.

**What a host owes** is three things, all through `machine::pointer()`
or the ABI's five calls (`abi.h`, 3.6):

1. **Plug it in before the first step**, `plug(true)` or
   `af_machine_set_mouse`, and never under a replay: a recording's
   `mouse` line is what plugs it there.
2. **Say where the pointer is**, as a pixel of the 320 by 200 frame:
   `post_pointer` / `af_machine_post_pointer`. A position and not a
   motion, so nothing is captured or locked, a window can be left and
   come back to, and a finger on a touch screen is a pointer.
3. **Say when a button goes down and comes up**, left or right:
   `post_button` / `af_machine_post_mouse_button`. **A program reads
   the buttons by asking**, so a press and its release posted between
   the same two slices of the run is a click it never sees.
   `host::pointer_feed` (`hosts/common`) and its twin `PointerFeed` in
   `host.mjs` are the rule both hosts here use: one position a slice,
   the latest, and the release of a press posted this slice waits for
   the next one, with everything behind it.

A posted event is input like a key: stamped at the machine's time,
written into a recording as a `point` or a `button` line, and counted in
a replay's `pointer=` (`docs/replay.md`).

| | desktop | page |
| --- | --- | --- |
| asked for by | `--mouse`, or `mouse on` in the config file | the `mouse` checkbox, read when a run starts |
| the pointer | the window's, through the picture to the frame (§16) | the canvas's, the same way; a finger too |
| the buttons | left and right; an overlay under the pointer takes the left first | left and right; the canvas's context menu is off |
| the host's own pointer | hidden while the program's cursor is shown and no overlay is up | hidden over the canvas while the program's cursor is shown |
| losing the window | both buttons come up, as held keys do (#313) | the same, on `blur` and on the tab going hidden |
| a script's hand | `--click X,Y@FRAME[:right]` | `drive.mjs`'s `--click`, spelled the same |

`af_machine_mouse_cursor_shown` is what a page hides its pointer by.
While the journal's reader is up the buttons are the reader's
(`docs/seams.md` §10), and a host posts them as ever.
The cursor a player sees is the program's own, in the frame: a host
draws none (§16 has where the picture shows it). It is in the frame a host shows and in a `--dump` still,
and in no read of the screen: the screen text (§10) is the same with
the pointer on a word as off it (`docs/machine.md` §5).

Checked by `tests/core/machine/mouse_test.cpp` (the class, the masks,
the state, what the cursor covered), `service_floor_test.cpp`'s
`mouse_driver` suite, `replay_test.cpp` and `abi_test.cpp`;
`screen_text_test.cpp` (a word under the cursor);
`dark_queen_pointer_test.cpp` (one under that program's own pointer);
`pointer_feed_test.cpp` and its
transcription in `hosts/web/tests/smoke-mouse.mjs`; and the committed
session `spin-mouse`, verified natively, on wasm and by the desktop
host (`sdl-host-verifies-a-mouse-session`). `secret-mouse`,
`pools-mouse`, `champions-mouse`, `knights-mouse`, `queen-mouse`,
`gateway-mouse` and `treasures-mouse` are the games answering it
(`docs/playable-secret.md`, `-pools`, `-champions`, `-knights`, `-queen`,
`-gateway` and `-treasures`, "The mouse").

---

## 15. Fast-forward (#695)

`` ` ``, the key above Tab, runs the game faster, for a long fight, a rest
or a walk, until it is pressed again. It is the host's and no seam's: only
the pace changes, so nothing inside the machine can tell, and a run made
with it ends in the state of one made without. `host::fast_forward`
(`hosts/common/include/amberfolio/host/fast_forward.h`) is the rules, and
`FastForward` in `page/host.mjs` the same ones for a page.

| | desktop | browser |
| --- | --- | --- |
| switched on by | `--fast-forward N`, `fast-forward on` in the config file, its row in the panel (§8) | a checkbox under the panel |
| factor | the same flag, `fast-forward-factor`, the number on that row | a select beside it |
| started and stopped by | the key | the key, or the *run faster* button, for a finger |
| shown by | its speed, in the corner of the picture | the button, pressed |
| paced in | `frame_schedule` (`hosts/sdl/src/pacing.h`) | `pacedAdvance()`'s `rate` (§5) |
| checked by | `sdl-host-fast-forward-changes-no-run`, `fast_forward_test.cpp`, `pacing_test.cpp` | `hosts/web/tests/smoke.mjs` |

- **Off by default**, and while it is off the key is the machine's.
- **Toggled, not held.** A press starts it and the next one stops it. The
  repeats of a key still down and its release change nothing, and neither
  does the window or tab losing the keyboard: a long fight is a long time to
  keep a finger down. A press under Command, or Alt on the desktop, is the
  system's way from window to window and changes nothing either.
- **It says so.** Nothing is held while it goes, and it is silent, so the
  desktop draws its speed in the corner of the picture, after `--verify`'s
  read-back like every overlay, and the page's button stays pressed.
- **The machine never gets the key** while the option is on: it is in no
  recording. Whoever took a press takes its release, so switching the
  option under a held key strands nothing. The on-screen keyboard's own
  `` ` `` is the machine's, always.
- **The factor is 2 to 6, and 4 unless chosen.** The wasm build runs the
  games at ten to twelve times real time at `386` on a desktop
  computer; six is what the page's clamp leaves at sixty callbacks a
  second (§5).
- **Silent while it is going.** The device plays at one speed, so the sound
  of four seconds in one could only be heard in pieces. The timeline is
  read to the end all the same, and the sound is where the game is when it
  stops.
- **A fight that starts stops it.** The fight goes at the game's own pace
  until the key is pressed again, and started inside a fight it goes on for
  all of it, and after it to the next.
- **A line `message-pause` holds up keeps its time**, outside a fight: the
  pace is the wall clock's until the line's time is over or a key ends it,
  and then it goes on by itself. In a fight the lines are part of what is being
  hurried. With that seam off the program's own pauses go by with the rest,
  since nothing marks them.

**What the program is doing** is a read a host makes before each slice:

| call | answers |
|---|---|
| `af_machine_attention(box)` | `AF_ATTENTION_NONE` (0), `AF_ATTENTION_MESSAGE` (1) or `AF_ATTENTION_FIGHT` (2) |
| `Machine.attention()` (`page/host.mjs`) | the same three |

The fight is the program's own mode, on every game this build knows and
whatever seams are on. The line is `message-pause`'s own note of when its
hold ends (`machine/attention.h`), so it is known only while that seam is
on. It is an observation: in no hash and no serialization.

---

## 16. The picture a host shows (#718, #719)

The machine draws a frame of 320 by 200 pixels, and a host shows a person
the *picture*: that frame, or while one of two seams is on, something made
from it. `smooth-view` draws the 3D view itself, filling its panel and
gliding from square to square; `widescreen` makes the picture 424 pixels
wide, which is 16:9, or as much of that as the host asks for, with more of a
fight and of the overland in it. What
they draw is `docs/enhancements.md`'s and `docs/seams.md` §7a's; this is
what a host does with it. `machine::presentation`
(`core/include/amberfolio/machine/presentation.h`) is the picture, one to a
machine, made from a `const machine&`.

**The frame is what it was.** `machine::display()`, `af_machine_framebuffer`
and `af_frame_width`, a `--dump`'s `.ppm`, the screen text, the scene, a
recording and its hashes are the 320 by 200 the program drew, with the seams
on and off. The picture is in none of them. To see it, a dump writes
`PREFIX.shown.ppm` beside the frame's still while one of the two is on, a
file pixel to a pixel of the window: the desktop's own, or headless the one
`--scale` would have opened, and on the page's driver its box at one pixel to
a CSS pixel. A glide is made a frame at a time, so the picture is then made on
every frame whether or not it is written.

### On, unless a player turned it off

These are the two seams that say `starts_on`, and nothing in the machine
reads it: **a host turns them on**, after the program is loaded and before
it runs, and only for somebody looking.

| | desktop | page |
| --- | --- | --- |
| the rule | `starting_seams()`, `hosts/sdl/src/seam_host.h` | `startingSeams()`, `page/toggle-panel.mjs` |
| turned off by | its row in the panel, `--no-seam ID` for a run, `seam-off ID` in the config file (§2a) | its row in the panel, kept in the `seams-off` record (§8) |
| not at all | with `--headless` or `--replay`, where `--seam ID` still turns one on | in `drive.mjs`, where `--seam ID` does |
| on a program that has neither | neither is on, and neither is a row in the panel | the same |

A recording made in a window names the seams that were on (`docs/replay.md`),
these among them: its hashes are those of a run without, and `--no-seam`
keeps them out of the file.

### Its shape

| | pixels | a pixel's shape | on the desktop | on the page |
| --- | --- | --- | --- | --- |
| `widescreen` off | 320 by 200 | square | 320 by 200 times `--scale` | 640 by 400 |
| `widescreen` on | 424 by 200 | 5 across to 6 down | 424 by 240 times `--scale` | 848 by 480, or as wide as the page has room for |

Nearest neighbour always, on both. Off is the window and the canvas this
build always had. The wide picture has the pixels of the display the program
was drawn for, a fifth taller than they are wide, and it is only then that
it is 16:9. So a row is a whole number of the window's pixels only at a
`--scale` that is a multiple of five; at 3 some rows are three of them high
and some four, and never a mixture of two colours.

**A host can ask for a narrower one** (#724): `presentation::set_wide_width()`,
`af_machine_set_picture_width`, `setPictureWidth()` on the page. It takes any
multiple of eight from 320, which is the picture with the seam off, to 424,
which is what nobody asking gets, and refuses every other number. It is for a
host that shows the pixels square, each a whole number of the display's own:
424 by 200 is then 2.12 to 1, wider than a 16:9 display, and in full screen it
may only fit at a smaller scale than the 320 picture does. Such a host works
out how many fit at that scale and asks for them.

| | 424 | 384 | 336 |
| --- | --- | --- | --- |
| a fight, squares across | 11 1/3 | 9 2/3 | 7 2/3 |
| the overland | 9 1/3 | 7 2/3 | 5 2/3 |
| the street's panel, pixels | 224 | 184 | 136 |

A narrower picture is the widest with less at the two sides of the window on a
place, and with less of the empty part of a box. The width is there from the
next compose on, which is a new picture though the frame is the same; it can
change in the middle of a run and of a glide, which goes on. With the seam off
it is kept for when it is on, and a reset leaves it. Like the picture it is in
no recording and no hash. This project's page shows the pixels a fifth taller
and never asks; the desktop asks for what fills its window.

**The desktop's window can be any size.** It opens at the one `--scale` says,
and somebody can drag an edge or fill the screen with it. The picture then
takes the width that fills it (`width_to_fill()`,
`hosts/sdl/src/picture_geometry.h`): the multiple of eight nearest to the
window's shape, from 320, which is 4:3, to 424, which is 16:9. What is left
over is made up by the pixels, an eightieth wider or narrower at most.
Outside those two shapes, and with `widescreen` off, where the picture is
always 320 square pixels across, it keeps its shape in the middle and the
rest is black (`box_in()`). It has no whole number of the window's pixels to
each of its own except by chance, so some rows and columns are a pixel wider
than others: the sizes `--scale` opens at have whole columns.

The game goes on while an edge is held. On Windows and macOS the system keeps
the thread until it is let go of, so the loop's frames are then run from an
SDL event watch (`window_watch.h`), and the picture follows the edge. On
Windows that is so for a window being moved as well. No frame is skipped and
none is another length for it, so a recording is the same one.

The desktop composes the picture once before the window opens, so that it
opens in the right shape, and changes it about its own middle when the
switch is flipped in the panel, unless somebody has given it a size of their
own, which it keeps. A wide window that does not fit the display,
its title bar and the taskbar counted, is the largest whole `--scale` that
does, and says so once:

```
amberfolio: --scale 6 is a window of 2544x1440, more than this display has room for; it is 2120x1200
```

**The 3D view is as fine as the window.** While `smooth-view` has a street to
show, its panel is not made of the picture's pixels: `presentation::fine_in()`
says which of the window's pixels it takes up, `draw_fine()` draws every one
of them (`machine/street_view.h`), and the host lays them over the rest, one
to one. So a host gives it the pixels of the display and not some smaller
number that is enlarged afterwards, which would be neither sharp nor still.
Under it the picture has the program's own view, which is what a host that
leaves the step out shows. `fine_changes()` is another number when there is
something new to draw: at rest nothing is drawn again. `--verify` compares
each pixel of it with the one that was drawn.

The overlays are the window's and not the picture's: the panel, the keyboard,
the key card and fast-forward's mark are laid out over whatever size it is
(`hosts/sdl/tests/seam_panel_test.cpp` and `screen_keyboard_view_test.cpp`
try the wide ones).

### The pointer

A program with a mouse is told a pixel of its own frame (§14), which is not
where the picture was touched: with `widescreen` on the picture is the wider
of the two, and the panels are moved besides. So a host asks the picture:
`presentation::machine_pixel()`, `af_machine_picture_to_frame`, or for a page
`movePointerOver()`, which takes a place in the canvas's box. `--click` names
a pixel of the frame, as ever.

The program's cursor is the last thing drawn in the picture, and what the
picture is made of is the frame without it: a street goes on under a cursor.
It is shown where the host last asked about its own pointer, so it stays under
the hand also where the picture has more in it than the frame. What the
program is told there is the nearest pixel of its frame, which is its
window's edge beside a fight.

### What a page owes it

A page that does nothing keeps what it has: both seams off, and
`framebufferView()` the 320 by 200 frame it always was. To show the picture,
with `host.mjs`, `toggle-panel.mjs` and `picture.mjs` from the bundle:

1. **After the load and the stored seams, before the first step**, turn on
   the ones that start on:
   `applyStoredSeams(machine, startingSeams(machine.seamList(), storedSeams(off)))`,
   `off` being this browser's `seams-off` record. Not for a recording being
   verified.
2. **Once a frame, after `runUntil()`**, call `composePicture()`. True is a
   picture to draw: `draw(machine)` of a `PictureCanvas`, made once over the
   page's canvas. It gives the canvas as many pixels as its box has on the
   display, whatever the zoom, and lays the fine part over the rest. It is
   called on every frame and not only on a new one of the machine's, since a
   glide goes on between them.
3. **Give the canvas's box its shape** before that: 424 by 240 when
   `pictureWidth()` is more than `frameWidth()`, each time, since the switch
   can be flipped in the middle of a run. The size is the style's, never the
   canvas's own `width`, and it has `image-rendering: pixelated`. A page that
   shows the pixels square calls `setPictureWidth()` whenever its room changes,
   before `composePicture()`, and gives the box the shape of
   `pictureWidth()` by 200.
4. **Give a pointer to `movePointerOver(machine, feed, x, y, width, height)`**
   where it went to `feed.moved()`, or map a pixel with `pictureToFrame(x, y)`.
   The feed stays the size of the frame.
5. **On a toggle in the panel write two records**, `seamsToStore(rows)` under
   `seams` and `seamsOffToStore(rows, before)` under `seams-off`. A page with
   a panel of its own needs the second only.

`hosts/web/page/app.mjs` does each in that order. A page that draws from the
ABI itself has the same calls under their C names (`abi.h`, 3.11 and 3.12).

Checked by `picture_geometry_test.cpp` (the window), `seam_host_test.cpp`,
`launch_config_test.cpp` and `desktop_config_test.cpp` (who has them on),
`sdl-host-shows-its-picture`, `AbiPicture.*` and `SeamView.*`, for every width
there is `presentation_test.cpp` and `wide_field_test.cpp`, and for the page
`hosts/web/tests/smoke-picture.mjs`. None of them looks at a game's
picture, which a person does.
