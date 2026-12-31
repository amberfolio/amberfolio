# Seams: the Savage Frontier games

The facts of the seams on the two Savage Frontier games, a section a game.
What each seam is and does is in [`seams.md`](seams.md) §10 and, for the
controls, in [`modern-controls.md`](modern-controls.md); this has only where
a program differs. How each game is driven is in its `playable` document.

## Gateway to the Savage Frontier
## Treasures of the Savage Frontier

`GAME.EXE`, the same file on Steam and on GOG, started by a batch file
through `CONTROL.EXE`, with `GAME.OVR` of 38 overlays. Numbers of overlays
count its stub records from one. The profile is
`treasures_of_the_savage_frontier` (`program_profile.h`), its data segment
paragraph `0xC3E` of the image.

Its engine is Pools of Darkness' a version on: a screen of a byte a pixel,
bars that answer with a word's number, lists over a bar, a move mode, the aim,
an area record of bytes. Four things are its own.

- **A letter is a picture**, a byte a pixel in ink, shadow or nothing, over a
  picture of the paper (`glyph_pictures.h`). The font is the far pointer at
  data-segment `0x7032` and the paper the one at `0x702E`; the bottom row and
  a fight's screen have no paper. The faces, the selection block, the panel's
  words and the screen's text (`docs/hosts.md` §10) all read those pictures.
- **A selection has no colour of its own**: it is white letters among green
  ones.
- **The overland is walked as a town is**, by turning and stepping on a grid
  of sixteen by sixteen, in the mode a town is walked in; the window shows a
  picture of eleven squares by eleven in place of the walls.
- **Overlays 14, 15 and 17 have no counterpart** in Pools of Darkness: 14 and
  15 are screens of the developers' behind a switch at data-segment
  `0x701E`, and 17 is what the companions think of the
  party's members.

| seam | here |
| --- | --- |
| `automap`, `journal`, `message-pause`, `font-sans`, `font-chisel`, `story-mode`, the three cheats, `modern-controls` | yes, below |
| `code-wheel` | yes, below: a question at the first `BEGIN ADVENTURING` of a run |
| `encamp-fix` | no: camp has `FIX`. **Driven** after `cheat-wound-party`: three presses, 00:00 to 03:45, leave one member three points short, and a fourth, five minutes, has all six whole |
| `quick-steps` | no: nothing waits for a step's sound, a sample of 132 bytes that is over within a frame. With `Up` held at `386` the party steps every three frames |
| `explored` | no: the overland's picture is shown whole |
| `fanfare` | no: the titles play music of the program's own |
| the roster fix | not needed: Add's list is a directory search (overlay 18 `+0x033A`, `+0x0340`), so every name on it is a file |
| the timer fix | not needed: the music's start, image `0x8E47`, has one caller, `0x774C`, behind a state byte at data-segment `0x88D9`, and its stop, `0x8F0C`, gives the timer back when the titles end |

### The question

A word of the printed journal, in overlay 5, asked when a party first sets
out. Three wrong words and **this program goes on anyway**, on both stores'
copies: the branch after its verdict goes the same way for both. The seam
still remembers a right answer only.

| fact | Treasures of the Savage Frontier |
| --- | --- |
| the question | overlay 5, 837 bytes, its load segment at image `0x4D0`; the stub entry `0x004C:0x0025` |
| the watch | overlay 5 `+0x0321`, the verdict's compare, which every way through passes: ZF is what it found |
| the call stepped over | image `0x021B`, and `0x39` bytes with the four the routine sets, data-segment `0xBCB2` to `0xBCB5` |

- **Driven**: three wrong words, a right one, and the question stepped over
  after it. Test: `Treasures.TheQuestionIsAskedOnceAndSteppedOverAfter`.
  Sessions: `treasures-question`, `treasures-question-answered`.

### The automap panel

`treasures_automap`.

| fact | Treasures of the Savage Frontier |
| --- | --- |
| the keyboard: is a key waiting; the read | image `0x9A4B`; `0x9A5D` |
| the region clear, which every other goes through; the full-screen clear | image `0x17A3`; `0x71FD` |
| the roster's returns | overlay 28 `+0x0A20`, all of it; `+0x0BD4`, one row |
| the bar | overlay 31 `+0x134B`, the routine's own entry |
| the party's bars | the calls returning to overlay 13 `+0x0328` and, in the move mode (data-segment `0xBC87`), `+0x04D5` |
| an area is up | mode 4 (`0x7E24`), area id `0xBC76`, the map pointer not zero, and the area record's `+0x3F` not 1, which is the overland |
| the area record | the far pointer at `0x7E10`; geometry block `+0x12`, shown in 3D `+0x21` |
| the party; the map | `0xA0C2`, `0xA0C3`, `0xA0C4`; the far pointer at `0xA0B8` |
| shape tiles; first slot, columns, rows | `0xA0B4`; `0x0DF8`, `0x0E02`, `0x0E0C` |
| tile banks; a bank's first tile | `0x93C2`; `0x43D4` |
| frame, ground colour; the screen's colours | `0xA0BC`, `0xA0BF`; `0xC914` |

- **A script hangs up to three wall sets**, five faces from each. A slot that
  is zero holds nothing, and the set before it goes on into it.
- **Doors.** No face of any grid is shut, so a door is a row of a wall set
  whose picture is a door, as on Pools of Darkness: eleven sets have some
  (`treasures_door_table`).
- **Names** are the ones the game's own lines use, twenty-nine of them, and
  one for a grid inside another place, the ship at Port Llast.
- **On the overland Tab does nothing**: its grid says where a river or a
  mountain stops the party, and is no map of a place.
- **The panel's words** are the ink of the program's letters without their
  shadow, which black does not show.
- **F10 does not close the panel**: the journal's reader uses it to bring the
  bar back.
- **Driven** in Llorkh and in the keep under it on the Steam copy, on the
  overland, and on GOG's over a save with `--save-sidecars` and a load.
  Tests: `Treasures.TabOpensTheMapAtThePartysBar`,
  `Treasures.TheOverlandHasNoMapOfItsOwn`, `AutomapFaces.*`. Session:
  `treasures-walk-map`.

### The journal reader

`treasures_journal`: Pools of Darkness' bar and table of answers, and Curse of
the Azure Bonds' message box. The journal has eighty-three entries and no
other kind.

| fact | Treasures of the Savage Frontier |
| --- | --- |
| the message box | image `0x6A8A`: the string's offset and segment at `+4` and `+6`, the clear byte at `+8` |
| the frame round the page | image `0x1BD4` |
| the bar's copy, cut into groups | overlay 31 `+0x1453`; its table at `BP-0x160` |
| the answers; not zero when one is a key | data-segment `0xA1F8`; `0xA1CD` |
| `Notes`' answer | 8 |
| the overhead view | data-segment `0xA0C0` |
| the program's second look for a key returns to | image `0x8865` |

- **It cites in its narration.** The command Pools of Darkness cites with is
  there and no script uses it, so the point is the message box.
- **One line cites entry 109**, and the booklet ends at 83. The scene is entry
  15's, which nothing else cites, and the log has it as 15.
- **A number may be printed by itself**, after a print that ends at `ENTRY`.
  It is read.
- **`Notes` is in `Area`'s place**, and where the program leaves `Area` off
  its bar, on the overland and in many a place, a word more after the first.
  In a walk it is not there.
- **The key that brings the bar back is F10.** `Escape` at this bar starts a
  walk. The loop hands every extended key on and answers one it does not know
  by drawing the member's row, the status line and the bar again. Loading a
  picture for the window empties the key buffer, so the key is put in once
  the screen is there.
- **A click falls through the reader** to the bar it covers, as on the other
  programs with a mouse.
- **Driven** over this project's own words and over the store built from each
  store's document: entries 1, 3, 8, 24, 19, 11 and 10, both pages of a long
  one, a picture, and the bar after each. Tests:
  `Treasures.ACitationIsInTheNarration`,
  `Treasures.TheNumberTheBookletDoesNotHaveIsTheScenesEntry`,
  `Treasures.NotesTakesAreasPlaceOnThePartysBar`,
  `Treasures.WhereTheProgramLeavesAreaOffNotesIsAWordMore`,
  `Treasures.TheBarsKeyIsPutInOnceTheScreenIsBack`. Session:
  `treasures-notes`.

### The message pause

`treasures_message_pause`.

| fact | Treasures of the Savage Frontier |
| --- | --- |
| the pause, the game's speed times 100; its return | image `0x7318`; `0x731E` |
| `Delay`; its countdown | `0x975:0x029C`; image `0x9A09` |
| a script's own wait; its return | overlay 2 `+0x1CE8`; `+0x1CEE` |
| the script's two prints; the encounter menu's | overlay 2 `+0x0C35`, `+0x0C61`; `+0x123E` |
| the line it prints on | data-segment `0xA862` |
| the frames of an approach | the block at data-segment `0x7E10`, `+0x36`, a byte |
| the animation's wait returns to | overlay 2 `+0x2455` |

- **Driven**: a fight's lines, and a script's own wait at the tavern in
  Leilon. Read and not driven: the encounter menu's print, which no script
  here uses; a chance meeting puts up `ATTACK FLEE` by itself. Tests:
  `Treasures.AMessagesPauseIsLengthenedAndAnAnimationsIsNot`,
  `Treasures.TheScriptsWaitIsRaisedOnceForAPrintedLineAndNotAnApproach`.
  Session: `treasures-fight-pause`.

### The text faces

`treasures_font`: sixty-four letters. The path that draws lettering reads a
picture's pixel at a time, and the point is the instruction after the read,
where the face's own pixel, ink or shadow, takes its place. A white letter is
drawn twice, first as any picture and then as lettering, and with a face on
the first of the two is stepped over.

| fact | Treasures of the Savage Frontier |
| --- | --- |
| a letter's pixel read | image `0x619B`: AL holds it, DS:SI is past it |
| the white letter's first drawing; past it | image `0x5013`; `0x5027` |
| the adapter it draws for | data-segment `0x7E4C`, 2 for the VGA; for another both faces are off |

`LOADING...PLEASE WAIT`, before the titles, is in a plain font of the
program's image. `font-sans`, whose shapes those already are, leaves it as it
is. Tests: `Treasures.AGlyphsPixelIsTheFacesOwn`,
`Treasures.AWhiteLetterIsNotDrawnInTheProgramsHandFirst`. Sessions:
`treasures-boot-font-sans`, `treasures-boot-font-chisel`.

### The debug cheats

| fact | Treasures of the Savage Frontier |
| --- | --- |
| game mode byte; camp, combat | data-segment `0x7E24`; 2, 5 |
| roster head | data-segment `0x930C` |
| side counts, a byte each | data-segment `0x9E12` |
| record: next, scratch, status, held, side, hit points | `0x1E3`, `0x1E7`, `0x1ED`, `0x1EE`, `0x1EF`, `0x1FC` |
| damage point | its overlay's stub entry, image `0x10FC` |
| end check | overlay 10 `+0x10FA` |

**Driven** in nine fights of the keep and the overland, and at camp. Tests:
`Treasures.KillAllDownsTheEnemiesAtTheEndCheck`,
`Treasures.InvulnerableZeroesAPartyMembersDamage`,
`Treasures.WoundPartyLeavesThePartyOnOneAtCamp`. Sessions:
`treasures-fight-kill`, `treasures-spell-cheat`, `treasures-camp-wound`.

### The story mode

The facts `docs/seams.md` §10, *The story mode*, has for the other games.

| fact | Treasures of the Savage Frontier |
| --- | --- |
| after the roll, in the aim overlay; its target | overlay 22 `+0x17C5`; `BP+0x10` |
| after the saving throw, in the effects overlay; its load segment | overlay 27 `+0x2234`; image `0xFC0` |
| the points; whose orders a figure takes | data-segment `0x9E20`, a word; record `+0x147` |
| the party sets out; its story has begun | image `0x0272`, after the question; area record `+0x15` |
| the screen's frame, drawn again | image `0x1B38` |
| after the Alter bar's call | overlay 16 `+0x1901` |
| the bar is copied; the copy | overlay 31 `+0x13E0`; `BP-0x12A` |
| an answer is | a number, out of `0xA1F8`; `0xA1CD` when it is a key |

**Driven**: No and Yes as a party sets out, a blow and a fireball in a fight,
the change at Alter and back. Tests: `SeamStoryChoice.*`, `SeamStoryMode.*`,
on every program's row. Sessions: `treasures-fight-story-no`,
`treasures-fight-story-mode`.

### Modern controls

Eight pieces, thirty-six points in the definition's `programs`, in this order:
list arrows (1), bar keys (1), hero keys (6), menu letters (4), edit keys (1),
selection block (16), text entry (2), aim watch (5).

What the program does itself decides the set, as on Pools of Darkness: lists
and the party's bars take Up and Down, bars take Left, Right and Return, the
party menu is a list with a cursor, and the party walks in a mode of its own,
which `Escape` ends and also starts. So there is no menu cursor and no move
mode.

| fact | Treasures of the Savage Frontier |
| --- | --- |
| the menu-bar routine's read call; whether the bar has two rows | overlay 31 `0x152D`; a byte at `BP-0x16B` |
| the callers that step a member or a list on Up and Down, by their returns | the list routine, overlay 31 `0x234D`; the party's bar, 13 `0x0328`; camp, its Magic and Alter bars and the order screen, 16 `0x2F19`, `0x127A`, `0x1901`, `0x15F3`; the temple, 6 `0x0C02`; the treasure's two, 7 `0x1093`, `0x1286`; the shop, 8 `0x0859`; the script prompts, 9 `0x11B8`; the two member pickers, 23 `0x3E52` and 28 `0x38F7` |
| walking; the save slot bar | overlay 13 `0x04D5`; overlay 18 `0x2F2F` |
| the Yes/No prompt's return | overlay 31 `0x2594` |
| the party | head data-segment `0x930C`, selected member `0x9308`, the one before `0x9304`, a record's next at `+0x1E3` |
| the roster drawer's points: the row cleared; the name paths meet; the armour class's column; the heading copied | overlay 28 `0x091F`; `0x095E`; `0x09A2`; `0x08E6` |
| the one-row drawer's: before the name; the name paths meet; the armour class's column | overlay 28 `0x0AD5`; `0x0B0A`; `0x0B4E` |
| the party menu's call returns; every row drawn; a row drawn unlit; the key not acted on | overlay 19 `0x02C5`; overlay 31 `0x1A4E`; `0x1D91`; `0x23C9` |
| the row at the top of a list | data-segment `0xA1CA` |
| the line editor; its return; its second read's instruction after | image `0x6CAD`; `0x6FA0`; `0x6D42` |
| the bar leaf's calls: the group's, a letter's, the rest's | overlay 31 `0x05C4`, `0x0648`, `0x0685` |
| the bars' colours, plain, prompt and lit | data-segment `0xA220`, `0xA221`, `0xA222` |
| the list's row; the roster's selected member, in the drawer and the one-row routine | overlay 31 `0x1C10`; overlay 28 `0x0942`, `0x0AEE` |
| the hit points' colour and string call; the score's colour and its three; the name field's | overlay 28 `0x0CA2`, `0x0CDA`; overlay 23 `0x0B82`, `0x0BE7`, `0x0CB5`, `0x0D17`; overlay 19 `0x2687` |
| a letter: its cell begun, a pixel chosen, a pixel done, its cell drawn | image `0x6178`, `0x61A0`, `0x61AD`, `0x64DA` |
| the fill's end; the clear's; the picture drawers' | image `0x18CE`; `0x1877`; `0x35DA`, `0x4CD4` |
| the aim: a target decided, returned; manual's line, decided, returned | overlay 22 `0x2EAE`, `0x2EEC`; `0x31D2`, `0x337D`, `0x33CC` |

- **Home and End** become Up and Down at the callers above, unless the bar has
  two rows, a fight's, and select the member themselves in a walk, on the
  overland too, and at camp's save bar, wrapping as the program's cursor does.
- **Picking a member can load an overlay.** Where the save bar's Down is the
  first use of the roster drawer since a boot, the program's overlay manager
  moves the overlay the seam's point is in to make room; `docs/seams.md` §3
  has the way back. `treasures-keys-controls` begins with it.
- **Escape is No** at the Yes/No prompt and at a script's bar of those two
  answers.
- **The hero keys** are Pools of Darkness': the number stands before the name,
  which moves two columns to its right, and the armour class is not moved.
- **The edit keys.** The editor takes the arrows, Home and End for the digits
  of the keypad, as on Pools of Darkness.
- **The block is yellow, with black letters and a white key letter.** White is
  what the program's selections already are, and on its green lettering a white
  block and a white word are hard to tell apart. A cell of a selection is
  filled before the letter is drawn, in black and without its shadow, and gets
  its paper back when it is drawn as another text. A letter fills columns 0 to
  6 of its cell, so the block's outer margin is on its **left**, and there is
  one above but in the screen's top row, which is the frame's.
- **Driven** on the Steam copy: the party menu, its letters, its picker by
  digit and End, Modify, a name, the character lists, camp and its bars, the save bar, a
  sheet, items, a spell list, the armoury, the temple, the training hall,
  walking, the overland, a fight's bars, the aim, the treasure's bar and list,
  and the seam switched off with a selection up. Tests: `Treasures.*`.
  Sessions: `treasures-*-controls`, `treasures-pick-heroes`,
  `treasures-modify-block`, `treasures-menu-letters-taken`.
