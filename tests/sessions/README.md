# Sessions

Committed recordings, and the cross-target proof they exist to be.
[`docs/replay.md`](../../docs/replay.md) is what a recording is; this
directory is the goldens every target must reproduce. A recording is
keys, ticks and hashes, so a target that reproduces one has reproduced
every byte of RAM, every device's registers, the scheduler's deadlines,
the DOS handle table and the framebuffer at every checkpoint. Nothing in
one is content (PLAN.md §6).

**`cite` is the one session still owed a re-record (#293).** Every other
game session here was made on the boot the challenge never stops, and
each says so in one line. `cite` needs a store that is a real ingestion
of a real journal, pinned by digest, and it needs a new script as well:
since #346 a citation writes a line on the `Notes` log and draws
nothing, so the panel that is in every hash after its checkpoint is a
panel the seam no longer paints. Reaching the log with `Notes` and
opening the first proclamation from it is what it should do instead.

## What a session is

    tests/sessions/spin.rec       the recording
    tests/sessions/spin.session   the descriptor: what it is, which disk
    tests/sessions/spin/          the disk, when it can be committed

A `.rec` with no descriptor is a failure, not a skip.

**The descriptor grammar** (parsed by `scripts/sweep.py`; `#` lines are
comments):

| Line | Meaning |
| --- | --- |
| `about TEXT` | free text, repeatable |
| `disk NAME` | the disk is `tests/sessions/NAME/`, in the tree |
| `disk external` | the disk is the player's own; matched from `--game-disk` candidates by the `file`/`dir` lines |
| `file PATH SIZE SHA256` / `dir PATH` | every entry of the disk, pinned exactly in both directions |
| `document SHA256` | a document the run presented, by digest, for a seam with a possession gate. No seam in this build has one (`docs/seams.md` §5), so nothing here says it |
| `code-wheel-answered` | the code-wheel challenge had already been answered when this run was made (#291). Not a file and not a digest: since #290 the possession proof is the act, so what a replay is told is a condition. Every game session but `boot` and `boot-wheel` says it |
| `journal-store PATH` / `journal-store external SHA256` | the reader's store the run was made over; the runner copies it before running, since a run writes its log back |
| `contrast BASELINE` | assertion: agrees with BASELINE checkpoint for checkpoint until the seam first matters, then differs to the end |
| `identical BASELINE` | assertion: every checkpoint equal to BASELINE |

Both relations are checked on the files, with no disk, and fail on a
pair that checkpoints at different ticks (a comparison that would
otherwise pass by comparing nothing). `scripts/test-sweep.sh` asserts
each failure mode: identical throughout, divergent from the first
checkpoint, divergent then rejoined, different ticks.

**A pair puts its inputs at the same ticks in both halves**, because a
frame that carries an input is checkpointed whatever the cadence says.
**A pair is told the same date**: `--wall` on both halves, or
`--wall none` (what every recording here was made on).

## The sessions

| Session | Disk | Seams | Relation | What it pins |
| --- | --- | --- | --- | --- |
| `spin` | `spin/SPIN.EXE`, 34 bytes, `JMP $` behind an MZ header | none | | four frames of a machine keeping time: PIT, 8259, scheduler, renderer deadline, clock. The only committed binary; the content guard names its path |
| `spin-mouse` | the same | none | | six frames of the same with a mouse plugged in (#683): the pointer put down twice and each button pressed once, in the `input` section of every checkpoint. The program never asks. Recording format 6, its `mouse` line the machine's |
| `boot` | shipped slots | none | | the boot itself, nothing pressed, ending on the screen that asks for the code word. 72 checkpoints. With `boot-wheel`, the only pair here whose challenge is **not** answered |
| `boot-wheel` | same | code-wheel, unanswered | `identical boot` | the seam watching: `fired=144`, once per call of the program's string compare that lands in the word table, and not one of them moves the machine |
| `party` | external, pristine | code-wheel | | `docs/playable.md` leg 0: a character generated and added, `BEGIN ADVENTURING` into the opening event at 15,1 W. 131 checkpoints |
| `save` | external, pristine | code-wheel | | legs 0, 1, 3: the tour to 0,4 W, the game saved to slot A from camp. 241 checkpoints |
| `load` | external, **the disk `save` wrote** | code-wheel | | slot A loaded, the party back at 0,4 W. 87 checkpoints |
| `fight` | the disk `save` wrote | code-wheel | | leg 2: twelve steps north into orcs, `QUICK`, `THE END`. 164 checkpoints |
| `fight-cheat` | same | + cheat-invulnerable | `contrast fight` | 113 of 164 identical, divergent from tick 246,949,296; the seam fires nine times and the character is still standing at the end |
| `temple` | external, **the shipped save slots** | code-wheel | | leg 5: slot A, the temple at 3,1, `CURE BLINDNESS` bought for a thousand gold — `PLATINUM 1386` on the sheet at the end. 167 checkpoints |
| `camp` | shipped slots | code-wheel, cheat-wound-party (pulled) | | leg 7 without the Fix: slot B, `ENCAMP`, the party wounded to one hit point each, `REST`. 100 checkpoints |
| `camp-fix` | same | + encamp-fix | `contrast camp` | the same run pressing `FIX` instead of Rest at the same tick: 79 of 100 identical, divergent from tick 188,955,888; `fired=11`. Both halves pull the wound cheat at the same tick, so the only difference is one keystroke |
| `walk` | shipped slots | code-wheel | | leg 8 without the map: slot A, forty-eight moves to the armourer at 8,11, a `Tab` nothing claims. 190 checkpoints |
| `walk-map` | same | + automap | `contrast walk` | 77 of 190 identical, divergent from tick 190,944,688 (three frames after the `Tab`); the panel is in every hash after it |
| `walk-picture`, `fight-picture`, `wild-picture` | as `walk`, `fight` and `wild` | + smooth-view, widescreen | `identical` to each | every checkpoint, with both in use the whole way: they have no points (`docs/seams.md` §7a) |
| `wild` | shipped slots | code-wheel | | slot J, already on a wilderness area, eight steps north to 3,24 N. 103 checkpoints |
| `wild-trail` | same | + explored | `contrast wild` | 72 of 103 identical, divergent at the **arrival** (tick 178,216,368), because fog marks the unknown |
| `reader` | shipped slots, `journal-store tests/visual/reader-store.txt` | code-wheel, journal | | `Notes`, the row the cursor is on opened full-screen, `NEXT` to page 2/2, and out. 115 checkpoints. It was F1 and a typed number until #346 |
| `notes` | same | code-wheel, journal | | `Notes` opens the log the store carries — two rows, `*` on the unread — and six adventuring keys reach nothing while it is up. 111 checkpoints |
| `cite` | external, **pristine**, `journal-store tests/visual/cite-store.txt` | code-wheel, journal | | the program's own citation (#232): a new party east to the city hall at 3,4, whose event names proclamations LXIV, LXXVIII, CIX and LIX, then `Notes` and the first of them opened off the log. 261 checkpoints. Its store was somebody's own journal behind an external digest until #290; four proclamations written here do the same job and let anybody verify it |
| `subset-map-reader` | shipped slots | code-wheel, automap, journal | | the panel up, an entry opened over it, the map given back and put away. 108 checkpoints |
| `quiet` | shipped slots | code-wheel | | the baseline: slot A, four movement keys — one step, a wall, a turn, a wall. 90 checkpoints |
| `quiet-automap` | same | + automap | `identical quiet` | Tab never pressed |
| `quiet-encamp` | same | + encamp-fix | `identical quiet` | the camp screen never opened |
| `quiet-cheats` | same | + all three cheats | `identical quiet` | none pulled |
| `quiet-explored` | same | + explored | `identical quiet` | the overworld never shown; the points are reached half a million times |
| `quiet-journal` | same | + journal | **`contrast quiet`** | 76 of 90 identical: `Notes` goes on the party's bar the moment the bar is drawn, in `cpu`, `ram`, `devices`, `display`, `audio`. The enhancement, not a leak; `identical` is not loosened to fit |
| `quiet-font-sans` | same | + font-sans | **`contrast quiet`** | 1 of 90 identical: a face is seen from the credits' first text on, in `devices` and `display` only. The two agree again while the title's art covers every page |
| `quiet-font-chisel` | same | + font-chisel | **`contrast quiet`** | the same, in the other face |
| `quiet-all` | same | every seam that draws nothing until used: the journal, the automap, the Encamp Fix, the explored overlay, the message pause, the story mode and the three cheats | `identical quiet-journal` | ten seams armed, the code word's among them, none triggered, no more machine than the journal alone: all 90 checkpoints. Left out, each with a pair of its own: quick steps, whose movement keys click, the faces, which are alternatives and seen from the first text, `modern-controls`, which draws on sight (below), and the fanfare, which plays at every boot |
| `quiet-all-on-sight` | same | + modern-controls | **`contrast quiet-all`** | 58 of 90 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in (the cursor is the first thing that moves; the highlights and the party's bar, `Move` in `Area`'s place, follow). What it adds is the one seam beside every other: its seven pieces, which read the same keys at the same bars and draw beside each other, beside the journal that redraws the bar and asks whether the controls are on |
| `roster-add` | external, the shipped slots with a roster naming one character whose file is not there | code-wheel (and the roster fix, which is built in) | | (A)dd from the main menu and Exit: the stranded name is not on the list, and the roster the run ends with names only the character whose file is there. 69 checkpoints |
| `quiet-modern-controls` | same | + modern-controls | **`contrast quiet`** | 58 of 90 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in: the cursor first, then the party's bar in menu mode, `Move` lit and the selected name a yellow block. `quiet`'s four movement keys move nobody: the two Ups and the last select the member before (from the first, the last), and the Right steps the highlight to `Cast`; the party stays at 4,12 (#479). The enhancement, not a leak: three pieces draw on sight, so the pair is a `contrast` and there is no `identical` for the seam |
| `list-keys` | shipped slots | code-wheel | | character creation by Home and End: an elf, a woman, a magic-user, to the rolled sheet. 84 checkpoints |
| `list-down` | same | code-wheel | | the same script with Down and Up where `list-keys` presses End and Home: the program drops them and the character is the first row of every list |
| `list-down-arrows` | same | + modern-controls | **`contrast list-down`** | 58 of 84 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the highlight moves at each Down and Up and the character is the one `list-keys` makes where the baseline's is the first row of every list |
| `camp-roster` | same | code-wheel | | slot C, `ENCAMP`, then End, End and Home at the camp bar: the party cursor steps the selected member to the second, the third and back to the second. 94 checkpoints |
| `camp-down` | same | code-wheel | | slot C, `ENCAMP`, End, then Down, Down and Up at the camp bar: the program hands each arrow to the party cursor, which puts the selection back on the first member. 96 checkpoints |
| `camp-down-arrows` | same | + modern-controls | **`contrast camp-down`** | 58 of 96 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the first Down is read at the camp bar and written as End, and the selection steps to the third, fourth and third member where the seam-off run holds the first |
| `camp-pad` | same | code-wheel | | slot C, `ENCAMP`, End, Num Lock, then the keypad's 2, 2 and 8 at the camp bar: the program translates each digit into a letter the party cursor does not know and puts the selection back on the first member. 96 checkpoints |
| `camp-pad-arrows` | same | + modern-controls | **`contrast camp-pad`** | 58 of 96 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the first keypad 2 is read at the camp bar and written as the keypad's 1, which the program's table turns into End, and the selection steps to the third, fourth and third member where the seam-off run holds the first |
| `bar-enter` | shipped slots | code-wheel | | slot C, `ENCAMP`, `.` to step the highlight to ALTER, and Return at the camp bar, which the program ignores. 93 checkpoints |
| `bar-enter-keys` | same | + modern-controls | **`contrast bar-enter`** | 58 of 93 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the Return takes ALTER, and its sub-bar is up where the seam-off run shows the camp bar |
| `bar-camp` | same | code-wheel | | slot C, `ENCAMP`, a Right at the camp bar, which the program hands to the party cursor, and Return, which it ignores. 93 checkpoints |
| `bar-camp-keys` | same | + modern-controls | **`contrast bar-camp`** | 58 of 93 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the Right steps the highlight to ALTER and the Return takes it, and its sub-bar is up where the seam-off run shows the camp bar |
| `bar-yn` | same | code-wheel | | slot C's camp, `SAVE`, a Right at the slot bar, Escape, and Return at the quit prompt that follows: the program drops the Right and the Return. 100 checkpoints |
| `bar-yn-keys` | same | + modern-controls | **`contrast bar-yn`** | 58 of 100 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the Right steps the slot bar's highlight, and the Return answers the prompt `No` |
| `bar-portrait` | shipped slots | code-wheel | | character creation to the portrait bar (`HEAD BODY KEEP`), a `.` that steps the highlight to BODY, and a Return, which the program drops. 89 checkpoints |
| `bar-portrait-keys` | same | + modern-controls | **`contrast bar-portrait`** | 58 of 89 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the Return takes BODY and the body is the next one. The portrait bar is in the Enter table (#459) |
| `menu-letters` | shipped slots | code-wheel | | the main menu by letters only: `A`, `A` adds the first character, `E` back to the menu, `V` the view screen, Escape. 77 checkpoints |
| `menu-letters-cursor` | same | + modern-controls | **`contrast menu-letters`** | the same keys with the seam on and no Up, Down or Return pressed at the menu: 58 of 77 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in (the cursor is on the first command from the start, #453) |
| `menu-down` | same | code-wheel | | the main menu with no party, then Down, Down and Return, which the program drops: the menu has no cursor. 70 checkpoints |
| `menu-down-cursor` | same | + modern-controls | **`contrast menu-down`** | 58 of 70 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in: the cursor is on Create, moves to Add and Load, and the Return takes it, so the slot prompt is up where the seam-off run shows the plain menu |
| `list-keys-yellow` | same | + modern-controls | **`contrast list-keys`** | 58 of 84 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in, and the highlighted row of each pick-list is a yellow block where the baseline's is white. Each list's `Exit` bar below it has one command letter and stays white beside the yellow row (#460) |
| `move-walk` | same | code-wheel | | slot A, then Return, Up, Up, Escape, Right, Right, Return and Escape at the adventuring bar: the program ignores the Returns and Escapes, walks one square (the second Up is into a wall) and turns twice, to 4,13 N. 96 checkpoints |
| `move-walk-mode` | same | + modern-controls | **`contrast move-walk`** | 58 of 96 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in. At the party's bar `Move` is lit; Return starts walking and the bar is `Exit` alone, the Up walks to 4,13 S, Escape is `Exit` and `Move` is lit again, the two Rights step to `View` and Return opens it (#479) |
| `door-pick` | same | + modern-controls |  | slot C loaded and the cave walked to a locked door (sixteen moves and a seventeenth into it), whose bar is not raw: a 9, a Right and two Lefts are thrown away and the first member stays selected. A Return before the walk, which the program ignores and `modern-controls` takes as the lit `Move` (#479), so the walk is made in walking mode. 143 checkpoints |
| `door-pick-3` | same | + modern-controls | **`contrast door-pick`** | the same script with a 3, a Down and two Ups at the same ticks: 126 of 143 identical, divergent from tick 268,507,888. The 3 is the program's and selects nobody; the Down selects the second member, an Up the first and the next Up the last, and the party list is drawn again by the program's own routine each time. Both halves have the seam on |
| `bar-esc` | same | code-wheel | | slot C's camp, `SAVE`, Escape out of the slot bar, and Escape at the quit prompt that follows, which the program ignores. 99 checkpoints |
| `bar-esc-keys` | same | + modern-controls | **`contrast bar-esc`** | 58 of 99 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the second Escape answers the prompt `No` and the camp bar is back |
| `bar-script` | same | code-wheel | | slot A walked to the arena master's question (the status row reads 7,1): `.` steps the highlight to `NO`, then Return and Escape, which the program ignores because the script did not allow Enter. A Return before the walk, which the program ignores too, is `bar-script-keys`' way into walking mode (#479). 165 checkpoints. |
| `bar-script-keys` | same | + modern-controls | **`contrast bar-script`** | 58 of 165 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the first Return takes `Move` and the walk is made in walking mode, Return answers `No`, and Escape answers `No` to the partner question that follows. The press-Enter notice before the question, which allows Enter, is the program's own |
| `name-letters` | shipped slots | code-wheel | | character creation to the name prompt by the first row of every list, and the name BOB typed in letters and taken with Return: leg 0's creation. 84 checkpoints |
| `name-arrows` | same | code-wheel | | the same creation with a Right, an Up, a Down and a Left among the letters of the name: the program's line editor types each arrow's scan code, and the name is BMOHBPK. 88 checkpoints |
| `name-arrows-edit` | same | + modern-controls | **`contrast name-arrows`** | 58 of 88 identical, divergent from tick 147,668,400, the first frame the main menu is drawn in; the arrows type nothing and the name is BOB where the baseline's is BMOHBPK |
| `menu-letters-quick` | same | + quick-steps | `identical menu-letters` | the party menu clicks no footstep: the seam's point is reached at each sound the program starts and acts at none. All 77 checkpoints |
| `walk-quick` | same | + quick-steps | **`contrast walk`** | 81 of 190 identical, divergent from tick 197,905,488, the first footstep whose wait is skipped. `fired=26`, and the party still ends at the armourer, `8,11 E 03:18` |
| `quiet-message-pause` | shipped slots | + message-pause 1500 | `identical quiet` | no message the program moves on from is shown, so neither point is reached. All 90 checkpoints |
| `fight-pause` | the disk `save` wrote | + message-pause 1500 | **`contrast fight`** | 104 of 164 identical, divergent from tick 226,583,984, the pause that opens the battle; the same fight to the same end, the fighter down and THE END, each combat line standing a second and a half longer |
| `quiet-story-mode` | shipped slots | + story-mode | `identical quiet` | a party in play is asked nothing, and nobody opens Alter or fights. All 90 checkpoints |
| `fight-story-no` | the disk `save` wrote | code-wheel, story-mode | | `fight` with a camp before the walk: Alter, `Mode`, and `N`. The regular game's fight, to THE END |
| `fight-story-mode` | same | same | **`contrast fight-story-no`** | a `Y` for the `N` at the same tick: 83 of 181 identical, divergent from tick 196,911,088, the answer. Still THE END |
| `quiet-fanfare` | shipped slots | + fanfare | **`contrast quiet`** | 27 of 90 identical, divergent from tick 68,752,816, the end of the boot's loading: the piece's writes and the chip's registers while it plays, in `devices` and `audio` only, never `cpu`, `ram` or `display`; at the end `audio` alone, the chip handed back as it was found. `quiet`'s keys re-hashed with the seam on, so they are at `quiet`'s ticks |

### Curse of the Azure Bonds

Fifty-nine sessions, `curse-*`, on the Steam copy at `--speed 386` and
`--wall none` (#554, #555, #588). Every one is `disk external`: `curse-load` is
pinned to the disk `curse-save` wrote (the `curse-saved` snapshot), the
three `curse-journey` sessions to a disk with the party saved in slot D
on the overland map (`curse-wild`), and the rest to the copy with its
shipped slots A and B (`curse-slots`).
`docs/playable-curse.md` has the legs and the table; the pairs are the
cheats': `curse-quiet-cheats` `identical curse-quiet` (all three on,
none pulled), and `curse-fight-cheat`, `curse-fight-kill`, `curse-camp-wound` and
`curse-journey-kill` each a `contrast` with the run it differs from; and
the code wheel's (#555): `curse-boot-wheel` `identical curse-boot` (on,
a wrong letter typed, nothing latched) and `curse-boot-answered`
`contrast curse-boot` (answered, 20 of 31 checkpoints identical, then
divergent from tick 49,734,886, the first after `P`, where the challenge
would begin);
the text faces': `curse-quiet-font-sans` and `curse-quiet-font-chisel`,
each a `contrast curse-quiet` at its keys and ticks;
the message pause's, `curse-quiet-message-pause` `identical
curse-quiet` (no message pause reached) and `curse-fight-pause`
`contrast curse-fight` (82 of 195 identical, divergent from tick
142,562,734, the pause that opens the brawl), each the baseline's keys
re-hashed with the seam on, so at its ticks;
the story mode's, `curse-journey-story-mode` `identical curse-journey` (a
party in play is asked nothing) and `curse-fight-story-mode` `contrast
curse-fight-story-no` (34 of 198 identical, divergent from tick 69,620,886,
the answer as the party sets out: `curse-fight` with story mode declined, and
with it chosen, when nobody goes down in the brawl);
the smooth view's and widescreen's, `curse-town-picture` `identical
curse-town` and `curse-fight-picture` `identical curse-fight`, with both in
use the whole way (`docs/seams.md` §7a);
the journal's: `curse-quiet-journal` `contrast curse-quiet` (on, `Notes`
never chosen: 39 of 58 identical, divergent from tick 78,927,534, where
the party's bar is first drawn with `Notes` on it, as Pool of Radiance's
`quiet-journal` is a `contrast`), `curse-notes` `contrast
curse-notes-keys` (`Notes`, entry 31 opened off the log, its two pages
and its picture, and out, over `tests/visual/curse-reader-store.txt`; 39
of 78, from the same tick), `curse-cite` `contrast curse-buy` (on, the
innkeeper's entry 31 cited and logged; 39 of 133, from the same tick)
and `curse-journey-journal` `identical curse-journey` (on, nothing
cited, the party's bar never drawn); and
`modern-controls`' (#555): `curse-quiet-controls` `contrast curse-quiet`
(on, none of its keys pressed but the move mode's at the party's bar,
where nobody walks: 19 of 58 identical, divergent from tick
48,382,638, the title's bar, the first highlight drawn, which is a
white block with its margin; the main menu's cursor, its list numbered
and the selected member a white block after it), `curse-camp-arrows`
`contrast curse-camp-keys` (the arrows and Escape at the camp bar and
its Yes/No question; 19 of 81, from the same tick) and
`curse-name-arrows` `contrast curse-name-keys` (the arrows at
creation's lists and in the name; 19 of 118, from the same tick), each
the baseline's keys at its ticks with the seam on;
`curse-menu-cursor` `contrast curse-menu-keys` (the main menu's cursor:
Down, Down and Return take `LOAD SAVED GAME` with no party, `A` loads
slot A, and Up, Up, Down, Down, Down walk the party's nine rows round
both ends, where the seam-off run drops the arrows and the Return and
its `A` asks where to add a character from; 19 of 49, from the same
tick); `curse-modify-arrows` `contrast curse-modify-keys` (a new
character's Modify: Up and Down step its fields to the name, a white
block with the cursor the gap in it, where the seam-off run drops them;
19 of 161, from the same tick); the move mode's, `curse-move-walk-mode` `contrast
curse-move-walk` (`Move`, a turn, Escape back to the menu, a walk to
5,3 that goes on through five continue prompts, Down to Mark and View
off the bar; 19 of 115, from the same tick); and the automap's:
`curse-quiet-automap` `identical curse-quiet`
(on, Tab never pressed), `curse-town-map` `contrast curse-town` (Tab
at frame 4,000 ahead of the Left there, 40 of 90 identical, divergent
from tick 79,563,886) and `curse-temple-map` `contrast curse-temple`
(the same Tab: the temple's arched door a door, and the roster the
program draws at the altar given back whole; 40 of 107, from the same
tick); `modern-controls`' two at a door and at a script's question
(#588), `curse-door-arrows` `contrast curse-door-keys` (the locked door at
7,12 N, whose bar is not raw: Down, Down and Up select the second
member, the third and the second again, where the seam-off run throws
them away; 19 of 81, from the same tick) and `curse-script-esc`
`contrast curse-script-keys` (the weapon shop's question at 2,12:
Escape answers `NO` and the party is back on the street, where the
seam-off run ignores it and its Return takes `YES`; 19 of 80, from the
same tick), each walked in the move mode with a Return before the walk
that takes `AREA` in the seam-off half; and the seams together (#588):
`curse-quiet-all` `identical curse-quiet-journal` (every seam that
draws nothing until used, the code wheel, the automap, the journal, the
message pause and the three cheats, armed over `curse-quiet`'s keys and
none triggered; not the story mode, which asks this party about itself: no more machine than the journal alone, all 58
checkpoints), `curse-quiet-all-on-sight` `contrast curse-quiet-all`
(that with `modern-controls`: 19 of 58, divergent from tick 48,382,638,
the title's bar) and `curse-map-reader` (the automap up after the
innkeeper, `Notes` and entry 31 read over it, and the map given back
with the screen; Tab takes it away and brings it back; 84 checkpoints,
over `tests/visual/curse-reader-store.txt`). The other twenty-two are
the legs with no seam: a new character, a purchase, a cure at the
temple, the game's own Fix, the royal carriage, a journey on the
overland map, and the rest. Each verifies on the desktop host through
the sweep and on the wasm module (`drive.mjs --install '\CURSE'
--replay`, told a descriptor's store by hand).

### Secret of the Silver Blades

Sixty-seven sessions, `secret-*`, on the Steam copy at `--speed 386` and
`--wall none` (#608, #609, #668), each `disk external`: `secret-load` is
pinned to the disk `secret-save` wrote (the `secret-saved` snapshot), the
nineteen from the mine's lift to the end of the story each to the disk
another session leaves (the `secret-*-saved` snapshots its descriptor and
the legs' tables name), and the rest to the copy with its shipped slots A
and B (`secret-slots`). `docs/playable-secret.md`
has the legs and the table: the boot, a camp, a wandering fight, a new
party, a purchase at the armoury, a deposit at the vault, a save at
camp and its load, the same slot loaded and begun with the mouse
(`secret-mouse`, a recording of a machine with a mouse plugged in: its `mouse` line is the machine's, and a replay is
told nothing), the fight with
its aim walked (`secret-aim`), a character's name (`secret-name`), the
walk through the town to the ruins (`secret-town`), on through four of
the ruins' doors and back into the town (`secret-ruins`), the three that
go on into the story with `cheat-kill-all` pulled in their fights
(`secret-well`, `secret-headquarters` and `secret-vala`, whose seventh
member is saved at camp), the five that go on from her through the rest
of the mine the same way (`secret-mine-lower`, `secret-mine-upper`,
`secret-mine-top`, `secret-staff` and `secret-mine-deep`), the fourteen
from the mended staff through the dungeon, the glacier and the castle to
the end of the story (`secret-descent` to `secret-dreadlord`, legs 24 to
37), the party menu's
member picker answered with the number row (`secret-pick`) and Modify's
fields stepped (`secret-modify`), letters at that menu
(`secret-menu-letters`), which takes none, each with no seam, a cure at the temple on a party the wound cheat has hurt
(`secret-heal`), the automap's two pairs, `secret-camp-automap` `identical
secret-camp` (Tab never pressed) and `secret-town-map` `contrast
secret-town` (the walk with the map up), and over the ruins
`secret-ruins-automap` `identical secret-ruins` (Tab never pressed, the
ruins' pages recorded) and `secret-ruins-map` `contrast secret-ruins`
(the map up through the town and the ruins), and the cheats' pairs,
`secret-camp-cheats` `identical
secret-camp` (all three on, none pulled) and `secret-camp-wound`,
`secret-fight-cheat` and `secret-fight-kill` each a `contrast` with the
run it differs from; and the text faces', `secret-boot-font-sans` and
`secret-boot-font-chisel`, each a `contrast` with `secret-boot`; and the
message pause's, `secret-camp-message-pause` `identical secret-camp` (no
message pause reached) and `secret-fight-pause` `contrast secret-fight`
(every combat line stands the setting); and the story mode's,
`secret-load-story-mode` `identical secret-load` (a party in play) and
`secret-fight-story-mode` `contrast secret-fight-story-no` (39 of 374
identical, to the answer as the party sets out); and the smooth view's and
widescreen's, `secret-town-picture` `identical secret-town` and
`secret-fight-picture` `identical secret-fight`, both in use the whole way;
and `modern-controls`', whose
hero keys number the party menu's roster on sight, whose selection block
draws the first selection on the screen, the title's lit `PLAY`, as a
block with a margin, whose menu letters mark that menu's rows, and whose other two pieces on this program only
observe. So, as on the first two programs, no `identical` pair can exist
for it here: every run differs from its seam-off run from tick
11,951,486. `secret-pick-heroes` `contrast secret-pick` (3, 6 and 1 at
the picker choose Epona, Morgaine and Guy where the seam-off run shows
Guy three times; 5 of 68 identical) and `secret-modify-block` `contrast
secret-modify` (Modify's fields each a white block in turn; 5 of 53) and
`secret-menu-letters-taken` `contrast secret-menu-letters` (the letters
load slot A and open `PICK CHARACTER`; 5 of 28) are
the exercised pairs, and `secret-name-controls`, `secret-fight-controls`
and `secret-aim-controls`, the seam on through leg 10, leg 4 and leg 9 (the
line editor and the aim watched), are each a `contrast` with the run without
the seam (5 of 40, 371 and 406); and the journal's:
`secret-boot-journal` `identical secret-boot` (the watch never reached),
`secret-camp-journal` `contrast secret-camp` (entry 37 cited by the
opening and logged, `NOTES` on the party's bar in `AREA`'s place and
never chosen), `secret-town-journal` `contrast secret-town` (the same
on the walk to the ruins, the move mode's bar the program's) and
`secret-notes` `contrast secret-notes-keys` (`N` at the party's bar,
entry 37 read to its picture, the log again by `Return` on the lit
word, over `tests/visual/secret-reader-store.txt`). Each verifies on the desktop
host through the sweep.

### Pools of Darkness

Forty sessions, `pools-*`, on the Steam copy at `--speed 386` and
`--wall none`, each `disk external`: those that fight on the copy with a
slot D saved on the overland map (the `pools-moonsea` snapshot), the rest
on the copy with its shipped slots A and B (`pools-pristine`).
`docs/playable-pools.md` has the legs.

Sixteen have no seam: `pools-boot` (a batch file, a resident driver and
three programs, to the party menu), `pools-camp`, `pools-look`,
`pools-council` (the scene that cites entry 25), `pools-temple`,
`pools-name`, `pools-fight` (the overland map, and a fight to its end),
`pools-spell` (spells memorized, the rest that keeps them, and a fireball
thrown at the party in the next fight), `pools-aim`, `pools-pick`,
`pools-modify` and `pools-mouse` (a machine with a mouse plugged in: a
fight's bars and squares clicked); and four pressing keys this program does nothing with,
for a pair to answer: `pools-menu-letters` (letters at the party menu), `pools-walk` (Tab, over steps six frames apart),
`pools-keys` (Home, End and Escape) and `pools-notes-keys` (the reader's).

The pairs: `pools-boot-quiet` `identical pools-boot` and
`pools-camp-quiet` `identical pools-camp` (nine seams and six, none
exercised); `pools-question` `identical pools-camp` (the start-up
question watched) and `pools-question-answered` `contrast pools-camp` (not
asked again, so the keys that answered it land on the town's first page);
`pools-walk-picture` `identical pools-walk` and `pools-fight-picture`
`identical pools-fight` (the smooth view and widescreen, both in use the
whole way);
and a `contrast` each with the run it is named after for the map
(`pools-walk-map`), quick steps (`pools-walk-quick`), the reader over
`tests/visual/pools-reader-store.txt` (`pools-notes`), the faces
(`pools-boot-font-sans`, `pools-boot-font-chisel`), the message pause
(`pools-fight-pause`), the cheats (`pools-camp-wound`,
`pools-fight-kill`, `pools-spell-cheat`) and `modern-controls`
(`pools-keys-controls`, `pools-temple-controls`, `pools-name-controls`,
`pools-pick-heroes`, `pools-modify-block`, `pools-aim-controls`,
`pools-menu-letters-taken`), whose
selection block draws the first selection on the screen, so that no
`identical` pair can exist for it here.

### Champions of Krynn

Thirty-eight sessions, `champions-*`, on the Steam copy at `--speed 386` and
`--wall none`, each `disk external`: the two `champions-ending*` on the copy
with slot H saved in the keep at Kernen (the `champions-kernen` snapshot),
the rest on the copy with its shipped slots A and B (`champions-pristine`).
`docs/playable-champions.md` has the legs.

Fifteen have no seam: `champions-boot`, `champions-camp`,
`champions-look`, `champions-pick`, `champions-modify`, `champions-name`
(a character made and saved), `champions-fight` (the overland, a fight the
computer plays to its end, and the story after), `champions-aim`,
`champions-mouse` (the pointer alone, from the party menu to a fight's
turn) and `champions-question` (nine saves in camp, the rule book's question
at the next, and two wrong words); and five pressing keys this program does nothing with, for a pair
to answer: `champions-menu-letters` (letters at the party menu), `champions-walk` (Tab), `champions-keys` (Home, End and
Escape), `champions-temple` (Home and End) and `champions-notes-keys` (the
reader's). `champions-ending` is the last two fights, ended by
`cheat-kill-all` with the party invulnerable, and the story to its last
page.

The pairs: `champions-boot-quiet` `identical champions-boot` and
`champions-camp-quiet` `identical champions-camp` (the map, the journal,
the message pause and the three cheats, none exercised, and the story mode at
the boot);
`champions-question-watched` `identical champions-question`; and a
`contrast` each with the run it is named after for the map
(`champions-walk-map`, `champions-ending-map`), the question answered
before (`champions-question-answered`),
the reader over `tests/visual/champions-reader-store.txt`
(`champions-notes`), the faces (`champions-boot-font-sans`,
`champions-boot-font-chisel`), the message pause
(`champions-fight-pause`), the cheats (`champions-camp-wound`,
`champions-fight-kill`, `champions-fight-cheat`) and `modern-controls`
(`champions-keys-controls`, `champions-temple-controls`,
`champions-pick-heroes`, `champions-modify-block`,
`champions-name-controls`, `champions-aim-controls`,
`champions-menu-letters-taken`), whose selection
block draws the first selection on the screen, so that no `identical` pair
can exist for it here.

On the wasm module a replay of these is given `--install COK`.

### Death Knights of Krynn

Forty-one sessions, `knights-*`, on the Steam copy at `--speed 386` and
`--wall none`, each `disk external`: those in the outpost and on the
overland map on the copy with slots D and E saved there (the
`knights-outpost` snapshot), the two `knights-ending*` on the copy with slot
H saved on the last floor (`knights-dargaard`), the rest on the copy with
its shipped slots A and B (`knights-pristine`). `docs/playable-knights.md` has the legs.

Seventeen have no seam: `knights-boot`, `knights-camp`, `knights-look`,
`knights-journey` (the overland map, and a meeting that cannot be fled),
`knights-temple`, `knights-name`, `knights-fight` (a fight met on the
overland map, to its end), `knights-spell` (a fireball aimed by hand at the
party's own square), `knights-aim`, `knights-pick`, `knights-modify`,
`knights-mouse` and `knights-question` (nine saves in camp, the rule book's
question at the last, and two wrong words); and four pressing keys this program does nothing with,
for a pair to answer: `knights-menu-letters` (letters at the party menu), `knights-walk` (Tab), `knights-keys` (Home, End and
Escape) and `knights-notes-keys` (the walk to the scene that cites entry
40, and the reader's keys). `knights-ending` is the last fight, ended by
`cheat-kill-all`, and the story's scene to its last page.

The pairs: `knights-boot-quiet` `identical knights-boot` (seven seams),
`knights-camp-quiet` `identical knights-camp` (five),
`knights-journey-quiet` `identical knights-journey` (four) and
`knights-question-watched` `identical knights-question`, none exercised;
and a `contrast` each with the run it is named after for the map
(`knights-walk-map`, and with `modern-controls` `knights-ending-map`), the
question answered before (`knights-question-answered`), the reader over
`tests/visual/knights-reader-store.txt` (`knights-notes`), the faces
(`knights-boot-font-sans`, `knights-boot-font-chisel`), the message pause
(`knights-fight-pause`), the cheats (`knights-camp-wound`,
`knights-fight-kill`, `knights-spell-cheat`) and `modern-controls`
(`knights-keys-controls`, `knights-temple-controls`,
`knights-name-controls`, `knights-pick-heroes`, `knights-modify-block`,
`knights-aim-controls`, `knights-menu-letters-taken`), which draws on the first screen here as on Pools.

### Treasures of the Savage Frontier

Forty-four sessions, `treasures-*`, on the Steam copy at `--speed 386` and
`--wall none`, each `disk external`: thirty-eight with its shipped slots A
and B (`treasures-pristine`), and the six of `treasures-ending`,
`treasures-tunnel` and `treasures-vault` with three slots of a played party
instead, C in Farr Windward, G in Mirabar and H in Freezefire's Lair (the
`treasures-north` snapshot). `docs/playable-treasures.md` and `-story` have
the legs. On the wasm module a replay of these is given `--install
TREASURE`.

Eighteen have no seam: `treasures-boot` (the batch file, the resident
driver and two programs, to the party menu), `treasures-walk` (the opening
and a walk in Llorkh, with a Tab nothing claims), `treasures-camp`,
`treasures-look`, `treasures-temple`, `treasures-pick`,
`treasures-modify`, `treasures-name`, `treasures-fight` (a fight the
computer plays to its end), `treasures-aim`, `treasures-spell`,
`treasures-mouse`, `treasures-tunnel` (Farr Windward from the tunnel's mouth
into the town, two wall sets on one grid) and `treasures-vault` (Mirabar's
vault, a member's sheet from its bar); and three more pressing keys this program does nothing
with, for a pair to answer: `treasures-menu-letters`, `treasures-keys` and
`treasures-notes-keys`. `treasures-notes-mouse-off` is the last with a mouse
and clicks for the keys. `treasures-journey` has the kill-all cheat and no
other seam: the keep under Llorkh, the overland map and Loudwater's gate,
nine fights ended by a pull. `treasures-ending` has it too: the last battle,
whose 71 figures are the most a fight can hold, the pages and rewards after
it, and the overland map the program goes on from.

The pairs: `treasures-boot-quiet` `identical treasures-boot`,
`treasures-camp-quiet` `identical treasures-camp` and
`treasures-journey-quiet` `identical treasures-journey` (seams on, none
exercised); `treasures-question` `identical treasures-camp` (the start-up
question watched over three wrong words, after which this copy lets the
party in) and `treasures-question-answered` `contrast treasures-camp`; and
a `contrast` each with the run it is named after for the map
(`treasures-walk-map`, `treasures-tunnel-map`, whose doors are each side's
own, and `treasures-ending-map`, taken off for the pages, the fights and the
overland), the reader over
`tests/visual/treasures-reader-store.txt` (`treasures-notes`, and
`treasures-notes-mouse` `contrast treasures-notes-mouse-off` by clicks), the
faces
(`treasures-boot-font-sans`, `treasures-boot-font-chisel`), the message
pause (`treasures-fight-pause`), story mode (`treasures-fight-story-mode`,
against `treasures-fight-story-no`), the cheats (`treasures-camp-wound`,
`treasures-fight-kill`, `treasures-spell-cheat`) and `modern-controls`
(`treasures-keys-controls`, `treasures-temple-controls`,
`treasures-name-controls`, `treasures-pick-heroes`,
`treasures-modify-block`, `treasures-aim-controls`,
`treasures-menu-letters-taken`, and `treasures-vault-controls`, where Home
and End step the member). `treasures-keys-controls` opens the save
bar before anything has drawn the party's list, so its first Down loads an
overlay under the seam's call (`docs/seams.md` §3).

### The Dark Queen of Krynn

Thirty sessions, `queen-*`, on the Steam copy at `--speed 386` and
`--wall none`, each `disk external`: the four `queen-journey*` on the copy
with slot E saved on the overland map (the `queen-overland` snapshot), the
two `queen-ending*` on the copy with slot H saved before the last scene
(`queen-ending`), the rest on the copy with its shipped slot A
(`queen-pristine`). `docs/playable-queen.md` and `-queen-story` have the
legs. `queen-ending` is the last scene to the story's last page, its fight
ended by `cheat-kill-all`.

Ten have no seam: `queen-journey` (the overland map, a boat, and a city
declined), `queen-boot`, `queen-camp` (a sheet, a Fix, a rest and a
save), `queen-create`, `queen-fight` (the way into Caergoth and three
dragons, to a party that loses) and `queen-mouse` (a member, a sheet and
its items by the pointer alone); and four pressing keys this program does
nothing with, for a pair to answer: `queen-walk` (Tab), `queen-keys` (the
arrows, Return, the comma and the number row), `queen-aim` (the comma, the
full stop and Return) and `queen-notes-keys` (the reader's).

The pairs: `queen-boot-quiet` `identical queen-boot` (seven seams),
`queen-camp-quiet` `identical queen-camp` (four), `queen-journey-quiet`
`identical queen-journey` (four) and `queen-ending-story-mode` `identical
queen-ending` (the story mode, never chosen), none exercised; and a
`contrast` each with the run it is named after for the question asked once
(`queen-boot-asked`), the map (`queen-walk-map`, and with
`modern-controls` `queen-ending-map`), the reader over
`tests/visual/queen-reader-store.txt` (`queen-notes`,
`queen-journey-notes`), the message pause
(`queen-fight-pause`), the cheats (`queen-camp-wound`, `queen-fight-cheat`,
`queen-fight-kill`) and `modern-controls` (`queen-keys-controls`,
`queen-create-controls`, `queen-aim-controls`, `queen-journey-controls`),
which draws on the first bar.

`queen-boot-font-sans` and `queen-boot-font-chisel` have no relation: the
program draws text in its first frame, so they differ from `queen-boot` at
the first checkpoint.

### Gateway to the Savage Frontier

Forty-three sessions, `gateway-*`, at `--speed 386` and `--wall none`, each
`disk external`: forty-one on the Steam copy as it is installed
(`gateway-pristine`), and two on that copy with slot A saved in Ascore, a
step from the last fights (`gateway-ascore`). The installed copy has
characters and no saved game, so every run past the party menu adds the
first six of them and begins. `docs/playable-gateway.md` and
`docs/playable-gateway-story.md` have the legs.

Eighteen have no seam: `gateway-boot`, `gateway-camp` (magic, a rest, the
camp's own Fix and a save), `gateway-look`, `gateway-pick`,
`gateway-modify`, `gateway-name` (a character made and saved),
`gateway-shop`, `gateway-fight` (the first fight, played by the computer,
its treasure and the offer after it), `gateway-aim`, `gateway-journey` (out
of the city's gate and over two sheets of the overland map),
`gateway-mouse` (the pointer alone, from the party menu to a walk) and
`gateway-question` (the demonstration to its end, `PLAY`, and two wrong
words); five pressing keys this program does nothing with, for a pair to
answer: `gateway-menu-letters` (letters at the party menu), `gateway-walk`
(Tab), `gateway-keys` (Home, End and Escape), `gateway-temple` (Home, End
and Escape) and `gateway-notes-keys` (the reader's); and
`gateway-fight-story-no`, whose one seam is story mode, declined.

The pairs: `gateway-boot-quiet` `identical gateway-boot` (nine seams),
`gateway-walk-quiet` `identical gateway-walk` and `gateway-camp-quiet`
`identical gateway-camp` (six each) and `gateway-question-watched`
`identical gateway-question`, none exercised; and a `contrast` each with
the run it is named after for the map (`gateway-walk-map`), the fog on the
overland map (`gateway-journey-fog`), the question answered before
(`gateway-question-answered`), the reader over
`tests/visual/gateway-reader-store.txt` (`gateway-notes`), the faces
(`gateway-boot-font-sans`, `gateway-boot-font-chisel`), the message pause
(`gateway-fight-pause`), the cheats (`gateway-camp-wound`,
`gateway-fight-kill`, `gateway-fight-cheat`), story mode
(`gateway-fight-story-mode`) and `modern-controls`
(`gateway-keys-controls`, `gateway-temple-controls`,
`gateway-shop-controls`, `gateway-name-controls`, `gateway-pick-heroes`,
`gateway-modify-block`, `gateway-aim-controls`,
`gateway-menu-letters-taken`), which draws on the first bar here as on
Pools.

`gateway-ending` is the end of the game: the last four fights, each ended by
a pull of `cheat-kill-all` and walked off at the north edge, the pages, the
whole-screen pictures and the last page, then a step and a camp in Yartar.
`gateway-ending-map` is its `contrast` with the map and the controls on.

On the wasm module a replay of these is given `--install GATEWAY`, and a
descriptor's store or answered question by hand.

### The Candle Tithe

Eleven sessions, `tithe-*`, on the program as it ships, its ten files, at
`--speed 386` and `--wall none`, each `disk external`. It saves nothing, so
there is one disk and no slot to say. The journal's text is on that disk
(`docs/journal.md` §6b), so no run needs a store.

| Session | Seams | Relation | What it pins |
| --- | --- | --- | --- |
| `tithe-quiet` | none | | the title, the opening pages, the monk at the door, the first fight on `AUTO` to its end, and what is found after it. 71 checkpoints |
| `tithe-quiet-automap` | automap | `identical tithe-quiet` | the map never opened, over walking, a meeting and a fight |
| `tithe-quiet-journal` | journal | `contrast tithe-quiet` | 10 of 71 identical: `NOTES` is on the party's bar from the moment it is drawn, and the log is never opened |
| `tithe-quiet-font-sans`, `tithe-quiet-font-chisel` | the one named | `contrast tithe-quiet` | 1 of 71 identical: text is on the screen by the second checkpoint |
| `tithe-fight-pause` | message-pause | `contrast tithe-quiet` | 32 of 71 identical, to the first line of the fight that would have moved on; each then stands a second and a half, and the fight ends some twenty seconds later |
| `tithe-walk` | none | | the church and the cloister walk, through a secret door and back, and three `Tab`s nothing claims. 63 checkpoints |
| `tithe-walk-map` | automap | `contrast tithe-walk` | 13 of 63 identical, to the first `Tab`; the map open while the party walks, then closed and opened again |
| `tithe-walk-message-pause` | message-pause | `identical tithe-walk` | the pause on, and no line of a fight to lengthen |
| `tithe-notes-keys` | none | | the ledger that cites the program's first entry, then the reader's keys, which nothing claims. 64 checkpoints |
| `tithe-notes` | journal | `contrast tithe-notes-keys` | 10 of 64 identical, to where `NOTES` goes on the bar; the log, the entry out of `AFJOURN.TXT`, and out again |

## The matrix, by seam

| Seam | On and exercised | On and never triggered |
| --- | --- | --- |
| `code-wheel` | every game session but the boot pair: the challenge is answered before the run and the seam steps over the boot's call to the check; on Curse `curse-boot-answered`; on Pools `pools-question-answered`; on Champions `champions-question-answered`; on Death Knights `knights-question-answered`; on Treasures `treasures-question-answered`; on Dark Queen `queen-boot-asked`; on Gateway `gateway-question-answered` | `boot-wheel`, on and unanswered: it watches 144 times and triggers nothing; on Curse `curse-boot-wheel`, and `curse-quiet-all`, where the letter that answers the challenge latches nothing; on Pools `pools-question`; on Champions `champions-question-watched`; on Treasures `treasures-question`; on Dark Queen `queen-boot-quiet`; on Gateway `gateway-question-watched`, `gateway-boot-quiet` |
| `encamp-fix` | `camp-fix` | `quiet-encamp` |
| `roster-fix` (built in, always on) | `roster-add` | none can exist: there is no off. Every other session verifies with it on, `party` reaching it twice |
| `timer-fix` (built in, always on) | `walk-quick`, at every sound after a skipped wait | none can exist: there is no off. Every session without quick steps verifies with it on: the driver's vector is the BIOS's at every install |
| `smooth-view`, `widescreen` | `walk-picture`, `fight-picture`, `wild-picture`, `identical` though in use (`docs/seams.md` §7a); on Curse `curse-town-picture`, `curse-fight-picture`; on Secret `secret-town-picture`, `secret-fight-picture`; on Pools `pools-walk-picture`, `pools-fight-picture` | the same nine |
| `automap` | `walk-map`; on Curse `curse-town-map`, `curse-temple-map`, `curse-map-reader`; on Secret `secret-town-map`, `secret-ruins-map`; on Pools `pools-walk-map`; on Champions `champions-walk-map`, `champions-ending-map`; on Death Knights `knights-walk-map`; on Treasures `treasures-walk-map`, `treasures-tunnel-map`, `treasures-ending-map`; on Dark Queen `queen-walk-map`, `queen-ending-map`; on Gateway `gateway-walk-map`, `gateway-ending-map`; on The Candle Tithe `tithe-walk-map` | `quiet-automap`; on Curse `curse-quiet-automap` and `curse-quiet-all`; on Secret `secret-camp-automap`, `secret-ruins-automap`; on Pools `pools-camp-quiet`; on Champions `champions-camp-quiet`; on Death Knights `knights-camp-quiet`, `knights-journey-quiet`; on Treasures `treasures-boot-quiet`, `treasures-camp-quiet`, `treasures-journey-quiet`; on Dark Queen `queen-boot-quiet`, `queen-camp-quiet`, `queen-journey-quiet`; on Gateway `gateway-boot-quiet`, `gateway-camp-quiet`; on The Candle Tithe `tithe-quiet-automap` |
| `journal` | `reader`, `notes`, `cite`; on Curse `curse-notes`, `curse-cite`, `curse-map-reader`; on Secret `secret-notes`; on Pools `pools-notes`; on Champions `champions-notes`; on Death Knights `knights-notes`; on Treasures `treasures-notes`, `treasures-notes-mouse`; on Dark Queen `queen-notes`, `queen-journey-notes`; on Gateway `gateway-notes`; on The Candle Tithe `tithe-notes` | `quiet-journal` (a `contrast`); on Curse `curse-quiet-journal` (a `contrast`) and `curse-journey-journal` (an `identical`: the party's bar is never drawn); on Secret `secret-boot-journal` (an `identical`), and `secret-camp-journal` and `secret-town-journal` (each a `contrast`: `NOTES` on the party's bar); on Pools `pools-boot-quiet`; on Champions `champions-camp-quiet` (an `identical`: the overland's bar has no `NOTES`); on Death Knights `knights-boot-quiet`; on Treasures `treasures-boot-quiet`; on Dark Queen `queen-boot-quiet`; on Gateway `gateway-boot-quiet`; on The Candle Tithe `tithe-quiet-journal` (a `contrast`: `NOTES` on the party's bar) |
| `explored` | `wild-trail`; on Gateway `gateway-journey-fog` | `quiet-explored`; on Gateway `gateway-walk-quiet`, `gateway-camp-quiet` |
| the cheats | `fight-cheat`; `camp-fix` pulls `cheat-wound-party`; on Curse `curse-fight-cheat`, `curse-fight-kill`, `curse-camp-wound`; on Secret `secret-fight-cheat`, `secret-fight-kill`, `secret-camp-wound`; on Pools `pools-spell-cheat`, `pools-fight-kill`, `pools-camp-wound`; on Champions `champions-fight-cheat`, `champions-fight-kill`, `champions-camp-wound`; on Death Knights `knights-spell-cheat`, `knights-fight-kill`, `knights-camp-wound`; on Treasures `treasures-spell-cheat`, `treasures-fight-kill`, `treasures-ending`, `treasures-camp-wound`; on Dark Queen `queen-fight-cheat`, `queen-fight-kill`, `queen-camp-wound`; on Gateway `gateway-fight-cheat`, `gateway-fight-kill`, `gateway-camp-wound`, `gateway-ending` | `quiet-cheats`; on Curse `curse-quiet-cheats` and `curse-quiet-all`; on Secret `secret-camp-cheats`; on Pools `pools-camp-quiet`; on Champions `champions-camp-quiet`; on Death Knights `knights-camp-quiet`; on Treasures `treasures-boot-quiet`, `treasures-camp-quiet`; on Dark Queen `queen-boot-quiet`, `queen-camp-quiet`; on Gateway `gateway-walk-quiet`, `gateway-camp-quiet` |
| `modern-controls` | `list-down-arrows`, `camp-down-arrows`, `camp-pad-arrows`, `bar-enter-keys`, `bar-yn-keys`, `bar-camp-keys`, `bar-esc-keys`, `bar-script-keys`, `bar-portrait-keys`, `menu-down-cursor`, `move-walk-mode`, `door-pick-3`, `list-keys-yellow`, `name-arrows-edit` (each a `contrast`; `door-pick-3` has the seam on at both ends and differs by its keys); on Curse `curse-camp-arrows`, `curse-name-arrows`, `curse-menu-cursor`, `curse-modify-arrows`, `curse-move-walk-mode`, `curse-door-arrows`, `curse-script-esc`; on Secret `secret-pick-heroes`, `secret-modify-block`, `secret-menu-letters-taken`, `secret-name-controls` and `secret-aim-controls`; on Pools the seven above; on Champions `champions-menu-letters-taken`, `champions-keys-controls`, `champions-temple-controls`, `champions-pick-heroes`, `champions-modify-block`, `champions-name-controls`, `champions-aim-controls`; on Death Knights `knights-menu-letters-taken`, `knights-keys-controls`, `knights-temple-controls`, `knights-pick-heroes`, `knights-modify-block`, `knights-name-controls`, `knights-aim-controls`, and `knights-notes-keys` with the journal; on Treasures the seven above and `treasures-vault-controls`; on Dark Queen `queen-keys-controls`, `queen-create-controls`, `queen-aim-controls`, `queen-journey-controls`; on Gateway the eight above and `gateway-ending-map` | on Secret, Pools, the Krynn games and the two Savage Frontier games none can exist: the selection block draws the title's lit `PLAY`, and `secret-fight-controls` (a `contrast`) is the seam on and its keys never pressed. Elsewhere none can exist either: three of its pieces draw on sight, so `quiet-modern-controls`, `menu-letters-cursor` and `quiet-all-on-sight` are `contrast`s too (the pair is a `contrast`, as the faces' is). On Curse the same three draw on sight, the menu cursor, the hero keys and the selection block, so `curse-quiet-controls` is a `contrast curse-quiet` and `curse-quiet-all-on-sight` a `contrast curse-quiet-all` |
| `quick-steps` | `walk-quick`; on Pools `pools-walk-quick` | `menu-letters-quick`. Not in `quiet-all`: `quiet`'s movement keys click; on Pools `pools-camp-quiet` |
| `message-pause` | `fight-pause`; on Curse `curse-fight-pause`; on Secret `secret-fight-pause`; on Pools `pools-fight-pause`; on Champions `champions-fight-pause`; on Death Knights `knights-fight-pause`; on Treasures `treasures-fight-pause`; on Dark Queen `queen-fight-pause`; on Gateway `gateway-fight-pause`; on The Candle Tithe `tithe-fight-pause` | `quiet-message-pause`, and `quiet-all`; on Curse `curse-quiet-message-pause`, and `curse-quiet-all`; on Secret `secret-camp-message-pause`; on Pools `pools-camp-quiet`; on Champions `champions-camp-quiet`; on Death Knights `knights-camp-quiet`; on Treasures `treasures-boot-quiet`, `treasures-camp-quiet`; on Dark Queen `queen-boot-quiet`; on Gateway `gateway-boot-quiet`, `gateway-walk-quiet`; on The Candle Tithe `tithe-walk-message-pause` |
| `story-mode` | `fight-story-mode`; and `-fight-story-mode` after `curse`, `secret`, `pools`, `champions`, `knights`, `queen`, `gateway` and `treasures`: each a fight in story mode, a `contrast` with the same run with story mode declined, `-story-no`, which has the seam on as well. Chosen as the party sets out on Curse, Secret, Champions and the two Savage Frontier games, and at camp's Alter on the others, where the party is in play or, on Dark Queen, has said no at the start; there the party that loses the regular fight wins | `quiet-story-mode`, and `quiet-all`; on Curse `curse-journey-story-mode`; on Secret `secret-load-story-mode`; on Pools `pools-boot-quiet`; on Champions `champions-boot-quiet`; on Death Knights `knights-boot-quiet`; on Treasures `treasures-boot-quiet`; on Dark Queen `queen-ending-story-mode`; on Gateway `gateway-boot-quiet` |
| `fanfare` | `quiet-fanfare` (a `contrast`); on Curse `curse-quiet-fanfare` (a `contrast`) | none can exist: every boot runs the titles, where it starts. Not in `quiet-all` or `curse-quiet-all` |
| `font-sans`, `font-chisel` | `quiet-font-sans`, `quiet-font-chisel` (on is exercised: text is drawn from the first screen); on Curse `curse-quiet-font-sans`, `curse-quiet-font-chisel`; on Secret `secret-boot-font-sans`, `secret-boot-font-chisel`; on Pools `pools-boot-font-sans`, `pools-boot-font-chisel`; on Champions `champions-boot-font-sans`, `champions-boot-font-chisel`; on Death Knights `knights-boot-font-sans`, `knights-boot-font-chisel`; on Treasures `treasures-boot-font-sans`, `treasures-boot-font-chisel`; on Dark Queen `queen-boot-font-sans`, `queen-boot-font-chisel`; on Gateway `gateway-boot-font-sans`, `gateway-boot-font-chisel`; on The Candle Tithe `tithe-quiet-font-sans`, `tithe-quiet-font-chisel` | none can exist; the pair is a `contrast`, on Dark Queen no relation (above) |

**`modern-controls` is in `quiet-all-on-sight` and not in `quiet-all`.**
`quiet-all` is the claim that seams which draw nothing until used add
nothing to an idle machine, and `identical quiet-journal` is the test of it.
`modern-controls` carries the menu's cursor, the roster's numbers on the
main menu, the party bar's `Move` and the highlights' blocks, which draw as
soon as there is something to draw on, so
it cannot be in an `identical` run; it is added in `quiet-all-on-sight`,
which is a `contrast` against `quiet-all`. Curse of the Azure Bonds has
the same two, `curse-quiet-all` `identical curse-quiet-journal` and
`curse-quiet-all-on-sight` `contrast curse-quiet-all`, over the seams
that program has.

Subsets: `quiet-all` (all on but the faces and `modern-controls`),
`quiet-all-on-sight` (that, with `modern-controls`), `subset-map-reader` (two seams wanting the
same pixels), `camp-fix` (the Fix with a cheat), `wild-trail` (explored
without automap; they share a store); on Curse `curse-quiet-all`,
`curse-quiet-all-on-sight` and `curse-map-reader`.

## Running them

```sh
python3 scripts/sweep.py                         # every session, every built target
python3 scripts/sweep.py --targets contrast      # the relations only; no disk, runs in CI
python3 scripts/sweep.py --game-disk DIR ...     # repeatable; each session picks the disk its pins match
python3 scripts/sweep.py --document FILE_OR_DIR  # a gated seam's document; none today
python3 scripts/sweep.py --journal-store FILE_OR_DIR  # or $AMBERFOLIO_JOURNAL_STORE
python3 scripts/sweep.py --pin NAME --game-disk DIR   # write a descriptor's file/dir lines from a pristine snapshot
python3 scripts/sweep.py --session NAME --targets sdl --repeat N   # N replays, stopping at the first that fails
python3 scripts/sweep.py --evidence DIR          # where a failed desktop replay's output is kept
```

Outcomes are `ok`, `FAIL`, and `SKIP` with what was missing. A sweep
that verified nothing exits non-zero; `scripts/test-sweep.sh` asserts
that. The disk handed to a game session must be a **pristine snapshot**
(the sweep copies it before each run); a file the pin does not name is
"not that disk" as much as a missing one.

A desktop replay that fails leaves a file under `build/sweep-failures/`
(or `--evidence`), named in its row and never written over: the command,
the host binary's size, date and SHA-256, how the process ended, and
both of its streams. A host the system ended is a row that says
`the host crashed` with the status in words (`access violation
(0xC0000005)`, `killed by SIGSEGV`), and on Windows the host's own
account of the fault is in the file (`docs/hosts.md` §2, "What the host
says when it crashes"). `--repeat` is for the failure that does not
happen twice in a row.

On the wasm module:

```sh
node build/wasm/hosts/web/<config>/drive.mjs <disk> START.EXE --replay tests/sessions/reader.rec \
  --code-wheel-answered --journal-store tests/visual/reader-store.txt --quiet
```

`drive.mjs` puts an empty directory into the module by putting and
removing a placeholder, since the ABI has no `mkdir` (#273). It takes
`--code-wheel-answered` in the same spelling the desktop host does, and
every game session but the boot pair needs it: pass it to `boot-wheel`
and the replay diverges in the boot's tail, which is the descriptor's
line saying something.

Every re-recorded session but `cite` was replayed on the module this
way as well as on the desktop host. Doing it found one thing: this
driver never restored the store's read log into the machine, which the
dev page and the desktop host both do, so every session that *opens*
the `Notes` listing diverged here at the frame the listing is drawn.
`quiet-journal`, which only splices `Notes` onto the bar, verified
throughout, which is why nothing had said so before.

## Checkpoint cadence

Game sessions use `--record-every 128`, all of them since #293 — half of
them were on 100 before, which is why the counts in the table above are
smaller than the ones that used to be there. A frame that posted a key
and the frame the run ends on are always checkpointed.
`docs/replay.md` §3.

## Who checks them

On every push, from the same files: **native** (`SessionLibrary.*` in
`tests/core/machine/session_test.cpp`, through
`af_machine_verify_recording`), **wasm** (`hosts/web/tests/smoke.mjs`,
same ABI call, different compiler and SHA-256), **desktop**
(`sdl-host-verifies-a-session`, through `--replay`, with its own device
wiring). The first two also tamper with a hash and require the refusal.
Only sessions whose disk is in the tree run in CI, `spin` and
`spin-mouse` (the second from `smoke-mouse.mjs` and
`sdl-host-verifies-a-mouse-session`, and tampered with by a click moved
one pixel); the rest are `SKIP` there and are checked on the
maintainer's machine.

## When one of these may be re-recorded

Only when the machine it describes legitimately changes:

- `state_format_version` is bumped;
- `recording_format_oldest_read` is bumped (a format retired; bumping
  `recording_format_version` alone does not, see `docs/replay.md` §7);
- the reference device set's **attach order** changes
  (`hosts/sdl/src/wiring.cpp`, `core/src/abi.cpp`'s `reference_devices`,
  `tests/programs/machine_harness.cpp` move together);
- what `machine::reset()` leaves behind changes;
- a seam is added after the session was made and the session claims to
  carry them all (`quiet-all`, `quiet-all-on-sight`, `curse-quiet-all`,
  `curse-quiet-all-on-sight`);
- a seam the session turns on legitimately changes what it does. The
  test: the change was chosen, argued on an issue, and visible in the
  seam's source, never that a red line went green.

A version bump is a **re-hash**, never a re-typing: `docs/replay.md` §7
has the two commands, and the order that keeps a real divergence from
being re-hashed away.

If a session stops verifying and none of the above changed, the machine
changed and the finding is real.
