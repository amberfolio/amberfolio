# Seams: the Krynn series

The facts of the seams on the Krynn games, a section a game. What each
seam is and does is in [`seams.md`](seams.md) §10 and, for the controls,
in [`modern-controls.md`](modern-controls.md); this has only where a
program differs. How each game is driven is in its `playable` document.

## Champions of Krynn

`START.EXE`, version 1.2, the same file on Steam and on GOG, with
`GAME.OVR` of 35 overlays. Numbers of overlays count its stub records from
one. The profile is `champions_of_krynn` (`program_profile.h`), its data
segment paragraph `0xBC6` of the image.

Its engine is between Curse of the Azure Bonds' and Secret of the Silver
Blades': the bars, the lists, the member picker, the move mode, the aim
and the mouse are Secret's; the roster, drawn whole for every step of its
cursor, the blitter and the message pause are Curse's. The overland is a
picture of 38 by 15 squares walked in eight directions, as Pools of
Darkness' is.

| seam | here |
| --- | --- |
| `automap`, `journal`, `message-pause`, `font-sans`, `font-chisel`, the three cheats, `modern-controls` | yes, below |
| `story-mode` | yes: its row is in `docs/seams.md` §10, *The story mode* |
| `code-wheel` | yes, below: a question at every tenth save. The one at the start is never asked: the boot at image `0x0216` jumps over its call at `0x0218` to `0x024B`, and nothing else calls it |
| `encamp-fix` | no: camp has `FIX`. **Driven** after `cheat-wound-party`: three presses, 12:02 to 00:32 of game time, and all six are whole |
| `quick-steps` | no: the sound driver, image `0x7EA0`, waits for nothing. A step has one pause, `Delay(50)` between its two clicks (overlay 15 `0x0813` to `0x0828`). At `386` a turn is on the screen in 5 or 6 frames and a step in 8 or 9 |
| `explored` | no: the overland is one picture shown whole |
| `fanfare` | no: the titles (overlay 2 `+0x063C`) play a tune of their own unless the sound device, data-segment `0x577A`, is 5 |
| the roster fix | not needed: Add's list is a directory search for `*.who`, so every name on it is a file. With the `.STF` taken away the character is still added and nothing waits |
| the timer fix | not needed: INT 8 is taken once (image `0x7F5A` to `0x9145`), behind a started byte at data-segment `0x577C`; the stop is at `0x917A` |

### The question at a save

The camp's `SAVE` counts itself in a word of the area record, `+0x278`. At
ten it asks for a word of the printed books, and sets the count back to
nothing after a right answer. A wrong word is asked for again, twice, and
the third leaves for DOS with the game unsaved.

| fact | Champions of Krynn |
| --- | --- |
| the question | overlay 17, the camp's, `+0x0376`; a random number of 25 into a table of five bytes a row at data-segment `0x073B` |
| the watch | overlay 17 `+0x05EA`, the instruction after its last compare: ZF is what it found |
| the call stepped over | overlay 17 `+0x2D41`, a `PUSH CS` and a near call |
| where the camp goes on | overlay 17 `+0x2D4E`, as after a right answer, before the count is set back |

- **Driven** on the Steam copy, saved nine times in camp: the tenth asks,
  takes a wrong word and asks again, latches at the right one and goes on
  to its slots; the next tenth is not asked. Three wrong ones end the
  program with code 0. Test:
  `ChampionsCodeWheel.TheSavesQuestionIsAskedOnceAndSteppedOverAfter`.

### The automap panel

`champions_automap`. The renderer's tables are Curse's, the bars and the
move mode Secret's.

| fact | Champions of Krynn |
| --- | --- |
| the keyboard | image `0x991D`, `0x992F`; pushback `0x8A55` |
| the region clears; the full-screen clear | `0x1A66`, `0x5D70`; `0x5C44` |
| the roster drawer | overlay 25, its stub entry `0x00E6:0x002A`; its return `+0x097F`. No routine draws one row again |
| the bar | overlay 27 `+0x03E2`, the routine and not its thunk (`0x0FFA`): the overlay's lists and its yes-or-no question call it near |
| the party's bars | the calls returning to overlay 15 `+0x0A51` and, in the move mode (`0x8858`), `+0x0BC4` |
| an area is up | mode 4 (`0x4B49`), area id `0x8846`, and the area record's word `+0x1CC`; its geometry block is `+0x18A` |
| the party; the map | `0x6D85`, `0x6D86`, `0x6D87`; the far pointer at `0x6D7C` |
| shape tiles; first slot, columns, rows | `0x6D78`; `0x0DF4`, `0x0DFE`, `0x0E08` |
| tile banks; a bank's first tile | `0x614A`; `0x1EC2` |
| frame, ground colour | `0x6D80`, `0x6D83`; the ground byte may be zero, and the floor is then dark grey |

- **A WALLDEF block may fill two slots**, and only the first of the two is
  given its number: the second's word stays `0xFFFF`. Such a face takes its
  door from the slot before, and the door table's rows 5 to 9 are the
  second set's. Seen live: Throtl loads block 1, Gargath 5, Neraka 19,
  Sanction 10 and 13, and Jelek 8, none and 7.
- **Doors** were derived as Curse's were, from every shut face on the
  sixteen grids and the sets each grid's script loads
  (`champions_door_table`).
- **Names** are the ones the game's own lines use, matched by what each
  script does and where the overland's script leads. Kernen's city and its
  keep are scripts 97 and 98 on one grid and one map; Throtl's temple and
  its town are 33 and 32 on one grid and two maps.
- **The status line's facing may be turned.** Two scripts put quarter
  turns in the area record's `+0x3FE`; the line adds them to the facing it
  prints and leaves the square alone. The panel shows the stored facing,
  its map's; `scene()` reports the printed one. Read in the scripts; no
  driven run has reached either place.
- **On the overland Tab does nothing**: the area record's `+0x3EE` is 1
  there and the picture is the map. The square is at `+0x186` and `+0x188`.
- **Driven** on the Steam copy in Throtl, Jelek, Neraka and Sanction, and
  on the GOG copy in Jelek; a slot saved with `--save-sidecars` and loaded
  by a new run had the map and the journal's log. Tests:
  `ChampionsAutomap.*`, `ChampionsScene.*`.

### The journal reader

`champions_journal`: Secret's reader. The booklet has eighty-eight entries
and fifty-seven tavern tales, and the text on the screen names either by
its number.

| fact | Champions of Krynn |
| --- | --- |
| the message box | image `0x56BC`, with Curse's frame: the string's offset and segment at `+4` and `+6`, the clear byte at `+8` |
| the outer frame; the string drawer | image `0x1280`, one word it never reads; `0x5563`, with a background |
| the composer | stub entry `0x00E6:0x00D9` |
| the bar's copy, cut into groups | overlay 27 `+0x043F`; the bar at `BP-0x53`, its table at `BP-0x93` |
| the party's bar | the call at overlay 15 `+0x0A4C`, its return `+0x0A51` |
| the overhead view | `0x6D84` |
| the reader's second poll | returns to image `0x63AC` |

- **`Notes` is in `Area`'s place** on the party's bar, and not in the move
  mode or on the overland's bar (`MOVE ENCAMP`): the log is read on any
  map. With the overhead view up the bar is the program's, `Area` kept.
- **The opening cites entry 51** while slot A or B begins, so the log has a
  row before the party's first bar. Sanction's gate cites 69.
- **Driven** over both documents: entry 51 from the log, its pages and
  back; a picture; the map under the reader and back. Tests:
  `ChampionsJournal.*`.

### The message pause

`champions_message_pause`: Curse's routines, with its short millisecond
and its animation step.

| fact | Champions of Krynn |
| --- | --- |
| the pause; its return; the countdown | image `0x5D68`; `0x5D6E`; `0x98D7`; `Delay` at `0x962:0x029C` |
| a script's own wait returns to | overlay 3 `+0x2C3F` |
| the script's two prints; the encounter menu's | overlay 3 `+0x0B32`, `+0x0B5D`; `+0x2687` |
| the line it prints on | `0x7430` |
| the frames of an approach | the block at `0x4B2C`, `+0x582` |
| a death's two waits return to | overlay 25 `+0x106D` in a fight, `+0x0E23` elsewhere |
| the animation's wait returns to | overlay 25 `+0x33FF` |

A fight's line stands 25 frames at `386` without the seam and 91 with it
at its first setting. Read and not driven: the encounter menu's print, an
approach, and a death outside a fight. Tests:
`SeamMessagePauseChampions.*`.

### The text faces

`champions_font`: Curse's blitter with the same 177 glyphs, one point a
face, at image `0x5FFD`. Tests: `SeamFontOnChampions.*`.

### The debug cheats

| fact | Champions of Krynn |
| --- | --- |
| game mode byte; camp, combat | `0x4B49`; 2, 5 |
| roster head | `0x609A` |
| side counts, a byte each | `0x6B2C` |
| record: next, scratch, status, held, side, hit points | `0x17F`, `0x183`, `0x188`, `0x189`, `0x18A`, `0x197` |
| damage point | its overlay's stub entry, image `0x0F07`; the routine is overlay 25 `+0x24D7` |
| end check | overlay 9 `+0x0B6D` |

**Driven** in the caravan's fight and at Throtl's gate, and at camp. Tests:
`ChampionsCheats.*`.

### Modern controls

Seven pieces, thirty points in the definition's `programs`, in this
order: list arrows (1), bar keys (1), hero keys (5), menu letters (4),
selection block (12), text entry (2), aim watch (5).

What the program does itself decides the set. Every list and every
party's bar takes Up and Down, lists take PageUp and PageDown, bars take
Left, Right and Return, `8 2 4 6` are the arrows everywhere, the party menu
is a list with a cursor, the party walks in a mode of its own from `MOVE`,
and the line editor types nothing at an arrow. So there is no menu cursor,
no move mode and no edit keys.

| fact | Champions of Krynn |
| --- | --- |
| the menu-bar routine's read call | overlay 27 `0x05B8` |
| the callers that step a member or a list on Up and Down, by their returns | the list routine, overlay 27 `0x15D2`; the party's bar, 15 `0x0A51`; camp, its Magic and Alter bars and the order screen, 17 `0x2D03`, `0x1C88`, `0x2584`, `0x201B`; the temple, 5 `0x0F54`; the treasure's two, 6 `0x1050`, `0x131C`; the shop, 7 `0x08C5`; the script prompts, 8 `0x18EC`; the two member pickers, 20 `0x3714` and 25 `0x33AF` |
| walking, in a town and on the overland; the save slot bar | overlay 15 `0x0BC4`, `0x0DAA`; overlay 18 `0x2327` |
| the Yes/No prompt's return | overlay 27 `0x17CC` |
| the party | head `0x609A`, selected member `0x6096`, a record's next at `+0x17F` |
| the roster drawer's points: the row cleared; the name paths meet; the armour class's column; the heading copied | overlay 25 `0x087E`; `0x08BD`; `0x0901`; `0x0845` |
| the line editor | image `0x5949`, its return `0x5AE6` |
| the bar leaf's glyph calls: the group's, a letter's, the rest's | overlay 27 `0x028A`, `0x02E4`, `0x0322`; the caller's bar at `BP-0x53`, its table at `BP-0x93` |
| the list's row; the roster's selected member | overlay 27 `0x0FC5`; overlay 25 `0x08A1` |
| the hit points' colour and string call; the score's colour and its three string calls; the name field's | overlay 25 `0x0A3C`, `0x0A74`; overlay 20 `0x0B67`, `0x0BCC`, `0x0C9A`, `0x0CFC`; overlay 19 `0x2812` |
| the blitter's row write; its end; the fill's end; the picture drawer's | image `0x5FFF`; `0x54C8`; `0x537B`; `0x3AD2` |
| the aim: a target decided, returned; manual's line, decided, returned | overlay 14 `0x3185`, `0x320D`; `0x356A`, `0x370F`, `0x376D` |

- **Home and End** are Up and Down at a list and at a party's bar, where
  the program ignores them or picks the first member, and select the member
  themselves in the move mode and at camp's save bar. On the overland they
  walk and are left alone.
- **Escape is No** at the Yes/No question and at a script's bar of those
  two answers, and **ends a walk**, in a town and on the overland, where
  the program takes only Return and `E`.
- **The hero keys** number the roster at the party menu and pick a member
  by digit at its picker, `4` and `6` included.
- **The menu letters** are in [`modern-controls.md`](modern-controls.md),
  with their facts.
- **The block is white**, the program's own highlight.
- **Driven** on the Steam copy: the party menu, its picker, Modify, the
  character lists, a name, camp and its bars, the save bar, a sheet, items,
  the shop, the temple, walking, the overland, a fight's bars, the aim, the
  camp's party order and the treasure's bars. Tests: `ChampionsControls.*`, `ChampionsSeams.*`, `ChampionsScene.*`.

## Death Knights of Krynn

`START.EXE`, version 1.10, the same file on Steam and on GOG, with
`GAME.OVR` of 252,469 bytes. Numbers of overlays count its stub records
from one. The profile is `death_knights_of_krynn` (`program_profile.h`),
its data segment paragraph `0xBCE` of the image.

Its engine is between Secret of the Silver Blades' and Pools of
Darkness': it draws as Secret does, planar, with Secret's blitter, wall
tables and frames; its bars of two rows, its lists, its move mode, its
overland and its scripts' journal command are Pools'.

| seam | here |
| --- | --- |
| `automap`, `journal`, `message-pause`, `font-sans`, `font-chisel`, the three cheats, `modern-controls` | yes, below |
| `story-mode` | yes: its row is in `docs/seams.md` §10, *The story mode* |
| `code-wheel` | yes, below: a question at every tenth save. The one at the start (overlay 5) has no caller |
| `encamp-fix` | no: camp has `FIX`. **Driven** after `cheat-wound-party`: one press, eight and a half hours, and all six are whole. In the outpost and on the overland what the place's script does may interrupt it, as it does any rest |
| `quick-steps` | no: nothing on a step waits for a sound. At `386` a held key steps every 5 frames and turns every 3 |
| `explored` | no: the overland is one picture shown whole |
| `fanfare` | no: the titles play a tune of their own on the AdLib card, with the sound line at the Tandy chip, the card or the speaker alike; only silence has none |
| the roster fix | not needed: Add's list is a directory search for `*.who` and `*.pc` (overlay 15 `0x0337`, `0x033D`), so every name on it is a file |
| the timer fix | not needed: the driver hooks the timer once, at image `0x8364`, behind its state byte at data-segment `0x9896` |

### The question at a save

The camp's `SAVE` counts itself in a byte of the area record, `+0x1F6`. At
ten it asks for a word after a heading of the rule book, by number and
page, and sets the count back to nothing after a right answer. **This copy
means it**: a wrong word is asked for again, twice, and the third leaves
for DOS with the game unsaved. Both stores' copies are this one.

| fact | Death Knights of Krynn |
| --- | --- |
| the question | overlay 14, the camp's, `+0x0337`; two random numbers of five into the table at data-segment `0x03CE` |
| the watch | overlay 14 `+0x0543`, the instruction after its last compare: ZF is what it found |
| the call stepped over | overlay 14 `+0x3222`, a `PUSH CS` and a near call |
| where the camp goes on | overlay 14 `+0x322F`, as after a right answer, before the count is set back |

- **Driven** on the Steam copy, with the count set to nine before a save:
  a wrong word is asked again and latches nothing; the right one latches
  and the save goes on; at the next ninth save answered, the camp goes
  straight to the slots and the count is back at nothing. Test:
  `Knights.TheSavesQuestionIsAskedOnceAndSteppedOverAfter`; sessions
  `knights-question`, `-watched` and `-answered`.

### The automap panel

`knights_automap`, eight points. The renderer's tables are Secret's; the
bars, the move mode and the overland are Pools'.

| fact | Death Knights of Krynn |
| --- | --- |
| the keyboard | image `0x952D`, `0x953F`; pushback `0xFB8F` |
| the region clears; the full-screen clear | `0x1674`, `0x59AB`; `0x5877` |
| the roster drawer | overlay 25, its stub entry `0x00CF:0x002F`; its return `+0x0956`, and the one-row routine's `+0x0AEF` |
| the bar | overlay 28 `+0x0F1B`, the routine |
| the party's bars | the calls returning to overlay 13 `+0x02B5` and, in the move mode (`0xDB7C`), `+0x0445` |
| an area is up | mode 4 (`0x8C4E`), the script `0xDB6C`, its disk `0x98A2`, and the area record's geometry block `+0xC5` |
| the party; the map | `0xC073`, `0xC074`, `0xC075`; the far pointer at `0xC06A` |
| shape tiles; first slot, columns, rows | `0xC066`; `0x06C6`, `0x06D0`, `0x06DA` |
| tile banks; a bank's first tile; its last | `0xB450`; `0x43FA`; `0x4404` |
| frame, ground colour | `0xC06E`, `0xC071` |

- **One WALLDEF block fills every slot**, as on Pools of Darkness, and no
  face of the maps is shut. A door is a face whose head-on picture is a
  door's leaf, seven blocks of them (`knights_door_table`).
- **Two places have faces of their own** (`knights_area_faces`). Kalaman's
  bazaar, script 32, is hung with cloth, face 6: a way through on the grid
  and a question in the script, and drawn a wall. The mountain cave,
  script 50, loads set 3 for its east half and set 7 for its built west
  half as the party crosses between, and has the doors of both: 4, 6, 7, 8
  and 9. Face 3 is a door at `4,6` and an arch in the cave, and is drawn
  the arch. **Driven** in both. Test:
  `Knights.ClothIsAWallAndTheCavesDoorsAreBothHalves`.
- **Four places are on one grid**, script 83's: the beached ship on two
  decks, the farming village, the Father of Trees and Gluten's Maze. Each
  is named and drawn by the walls round the party (`knights_lair_grids`);
  the maze is eight parts the script joins. Each is come to from its own
  square of the overland, with its own way in. Test:
  `AutomapState.AMapComeBackToFromAnOverlandHasItsOwnWayIn`.
- **Cerberus is two scripts**, 80 and 84, on one map. Dulcimer, 81, has
  the same grid and is a town of its own.
- **The outpost's vault, 35, is a menu** on the outpost's grid. It is the
  outpost to the panel, so a visit marks no way out.
- **On the overland Tab does nothing**: the picture is the map.
- **Driven** in every place of the game (`docs/playable-knights.md`, legs 9
  to 24), and on the GOG copy in the outpost. A save wrote the map beside
  it and the next run read it, there and in four of the later places.
  Tests: `Knights.TabOpensTheMapAtThePartysBar`,
  `Knights.APlaceIsNamed`, `Knights.APlaceOfTheSharedGridIsNamedByItsWalls`.

### The journal reader

`knights_journal`, nine points: Secret's reader and Pools' citation. The
booklet has sixty-five entries, 1 to 66 with no 13.

| fact | Death Knights of Krynn |
| --- | --- |
| the citation | overlay 3 `+0x281D`, a command of the script whose number is at `BP-0x103` |
| the outer frame; the string drawer | image `0x10F0`; `0x51AA`, with a background |
| the composer | stub entry `0x00CF:0x00E3` |
| the bar's copy, cut into groups | overlay 28 `+0x0FAB`; the bar at `BP-0x277`, its table at `BP-0x16A`, the answers at data-segment `0xC120` |
| the party's bar | the call at overlay 13 `+0x02B0`, its return `+0x02B5` |
| the overhead view | `0xC072` |
| the reader's second poll | returns to image `0x6C94` |

- **`Notes` is in `Area`'s place** on the party's bar, and not in the move
  mode or on the overland's.
- **The first citation met is entry 40**, in the outpost's alcove at `9,5`.
- **Driven** over both documents' stores: entry 40 cited by its scene,
  opened, its pages and back; the entry log's four pages with everything
  cited; the two pictures, entries 37 and 44; and the story's citations
  (`docs/playable-knights.md`). Test:
  `Knights.NotesTakesAreasPlaceOnThePartysBar`,
  `Knights.ACitationIsTheNumberInTheScriptCommandsFrame`.

### The message pause

`knights_message_pause`, seven points.

| fact | Death Knights of Krynn |
| --- | --- |
| the pause; its return; the countdown | image `0x59A3`; `0x59A9`; `0x94E7`; `Delay` at `0x923:0x029C` |
| a script's own wait returns to | overlay 3 `+0x1CA0`, its length pushed at `+0x1C9A` |
| the script's two prints; the encounter menu's | overlay 3 `+0x0B60`, `+0x0B8B`; `+0x1119` |
| the line it prints on | `0xC756` |
| the frames of an approach | a byte, the block at `0x8C31`, `+0x2C1` |
| the animation's wait returns to | image `0x237A` |

A script's wait is raised once for a line it printed, and an approach's
steps are left alone. **Driven** through the whole story. No script uses
the encounter menu, so nothing reaches its print. Test: `Knights.AMessagesPauseIsLengthenedAndAnAnimationsIsNot`,
`Knights.TheScriptsWaitIsRaisedOnceForAPrintedLineAndNotAnApproach`.

### The text faces

`knights_font`: Secret's blitter with the same 177 glyphs, one point a
face, at image `0x5C7C`. Test: `Knights.ALettersRowIsTheFacesOwn`.

### The debug cheats

| fact | Death Knights of Krynn |
| --- | --- |
| game mode byte; camp, combat | `0x8C4E`; 2, 5 |
| roster head | `0xA2C2` |
| side counts, a byte each | `0xBE68` |
| record: next, scratch, status, held, side, hit points | `0xB9`, `0xBD`, `0xC7`, `0xC8`, `0xC9`, `0xD6` |
| damage point | its overlay's stub entry, image `0x0DA1`; the routine is overlay 25 `+0x2715` |
| end check | overlay 10 `+0x0ED0` |

After `cheat-wound-party` in camp the program writes the current member's
one hit point over the number that was there, so `95` reads `91` until the
party's list is next drawn whole. **Driven** in the opening's fight, in
one met on the overland, and at camp. Tests:
`Knights.InvulnerableZeroesAPartyMembersDamage`,
`Knights.KillAllDownsTheEnemiesAtTheEndCheck`,
`Knights.WoundPartyLeavesThePartyOnOneAtCamp`.

### Modern controls

Seven pieces, thirty-two points in the definition's `programs`, in this
order: list arrows (1), bar keys (1), hero keys (6), menu letters (4),
selection block (13), text entry (2), aim watch (5).

What the program does itself decides the set, and it is what Pools of
Darkness does, but that its line editor types nothing at an arrow. So
there is no menu cursor, no move mode and no edit keys.

| fact | Death Knights of Krynn |
| --- | --- |
| the menu-bar routine's read call | overlay 28 `0x115D`; whether the bar has two rows, a byte at `BP-0x175` |
| the callers that step a member or a list on Up and Down, by their returns | the list routine, overlay 28 `0x1E4A`; the party's bar, 13 `0x02B5`; camp, its Magic and Alter bars and the order screen, 14 `0x31BE`, `0x1AA5`, `0x2222`, `0x1E06`; the temple, 6 `0x088C`; the treasure's two, 7 `0x0E40`, `0x106E`; the shop, 8 `0x07EA`; the script prompts, 9 `0x1699`; the vault, 4 `0x0172`, read and not driven; the two member pickers, 20 `0x3095` and 25 `0x3493` |
| walking; the save slot bar | overlay 13 `0x0445`; overlay 15 `0x2834` |
| the Yes/No prompt's return | overlay 28 `0x2085` |
| the party | head `0xA2C2`, selected member `0xA2C6`, the member selected before `0xA2BA`, a record's next at `+0xB9` |
| the roster drawer's points: the row cleared; the name paths meet; the armour class's column; the heading | overlay 25 `0x0855`; `0x0894`; `0x08D8`; `0x081C` |
| the one-row routine's: before the name; the name paths meet; the armour class's column | overlay 25 `0x09F0`; `0x0A25`; `0x0A69` |
| the line editor | image `0x556D`, its return `0x5714` |
| the bar leaf's glyph calls: the group's, a letter's, the rest's | overlay 28 `0x034D`, `0x03A8`, `0x03E6` |
| the bars' colours | bytes at data-segment `0xC148` to `0xC14A` |
| the list's row; the roster's selected member, in the drawer and the one-row routine | overlay 28 `0x17A0`; overlay 25 `0x0878`, `0x0A09` |
| the hit points' colour and string call; the score's colour and its three string calls; the name field's | overlay 25 `0x0BAC`, `0x0BE4`; overlay 20 `0x0AC5`, `0x0B2A`, `0x0BF8`, `0x0C5A`; overlay 16 `0x2520` |
| the blitter's row write; its end; the fill's end; the picture drawer's | image `0x5C7E`; `0x510E`; `0x4FD0`; `0x36BD` |
| the aim: a target decided, returned; manual's line, decided, returned | overlay 19 `0x2D80`, `0x2DBE`; `0x30D5`, `0x3283`, `0x32D2` |

- **Home and End** are Up and Down at a list and at a party's bar, except
  a fight's bar of two rows, and select the member themselves in the move
  mode and at camp's save bar. On the overland they walk and are left
  alone.
- **Escape is No** at the Yes/No question and at a script's bar of those
  two answers.
- **The hero keys** number the roster at the party menu and pick a member
  by digit at its picker. The roster's heading is printed out of the data
  segment and not off a copy in the frame, so the point there checks what
  is on its stack and no string.
- **The menu letters** are in [`modern-controls.md`](modern-controls.md),
  with their facts.
- **The block is white**, the program's own highlight.
- **Driven** on the Steam copy: the party menu, its picker, Modify, a new
  character and its name, camp and its bars, the save bar, a sheet, a
  spell list, the temple and its cures, walking, the overland, a fight's
  bars and the aim, the party-order screen, the shop's and the treasure's
  bars and lists, and a typed answer. Tests:
  `Knights.*`.
