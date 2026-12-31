# Seams: the Savage Frontier games

The facts of the seams on the two Savage Frontier games, a section a game.
What each seam is and does is in [`seams.md`](seams.md) §10 and, for the
controls, in [`modern-controls.md`](modern-controls.md); this has only where
a program differs. How each game is driven is in its `playable` document.

## Gateway to the Savage Frontier

`GAME.EXE`, version 1.2, the same file on Steam and on GOG, with `GAME.OVR`
of 51 overlays, the same too. Numbers of overlays count its stub records from
one. The profile is `gateway_to_the_savage_frontier` (`program_profile.h`),
its data segment paragraph `0x4C7` of the image.

Its engine is Champions of Krynn's a step on: the bars, the lists, the member
picker and the move mode are that game's; the character record is Curse of
the Azure Bonds'. Three things are its own.

- **What was resident is overlaid.** The text (overlay 44), the frames and
  the region clear (40), the picture drawers (42) and the keyboard (48) are
  overlays, so a point on them is qualified like any other, and a call of the
  program's own routine goes through its stub: `text_paragraph` and
  `frames_paragraph` in the profile (`program_call.h`).
- **The program only ever asks for a key.** Its keyboard routine takes a key
  off the BIOS's ring when it asks whether one is waiting and holds it
  (`0x178C`, `0x5B7E`), so no read is owed an answer and there is no
  pushback.
- **The screen is mode 13h**, a byte a pixel, with sixteen colours set for the
  lettering and the lists, and sixteen for each wall set. A copy set up for an
  EGA (`0x5DB6` is not 3) is left as it is by `explored` and the two faces.

| seam | here |
| --- | --- |
| `automap`, `journal`, `message-pause`, `font-sans`, `font-chisel`, `explored`, `story-mode`, the three cheats, `modern-controls` | yes, below |
| `code-wheel` | yes, below: one question, on one way in |
| `encamp-fix` | no: camp has `FIX`. **Driven** after `cheat-wound-party`: one press, 07:00 to 14:35, and all six are whole |
| `quick-steps` | no: nothing waits for a click. At `386` a step or a turn is on the screen in 3 to 5 frames with the sound on and off; the sound's one wait is a poll at overlay 51 `+0x0123` |
| `fanfare` | no: the titles play a tune of the program's own on an AdLib card, unless `GAME.CFG`'s seventh line says not |
| the roster fix | not needed: Add's list is a directory search for `*.guy`, so every name on it is a file |
| the timer fix | not needed: INT 8 is taken once |

### The question

A word of the printed journal, by page, line and place in the line. Three
wrong ones end the program. **The boot does not ask it**: only `PLAY` on the
bar that comes back when a demonstration has ended does. A script opcode can
call it too, and no script does. Both stores ship the answers beside the
game, as a document of passwords.

| fact | Gateway to the Savage Frontier |
| --- | --- |
| the question | overlay 6, its load segment at image `0x480`; the stub entry `0x0047:0x0025` |
| the watch | overlay 6 `+0x0354`, the instruction after its compare: ZF is what it found |
| the call stepped over | image `0x034D`, five bytes; nothing is tested after it |

- **Driven**: the demonstration to its end, `PLAY`, and wrong words; the right
  one; and, once it has been answered, `PLAY` straight to the party menu. Test:
  `GatewayCodeWheel.TheQuestionIsAskedOnceAndSteppedOverAfter`. Sessions:
  `gateway-question`, `-watched`, `-answered`.

### The automap panel

`gateway_automap`.

| fact | Gateway to the Savage Frontier |
| --- | --- |
| the keyboard | overlay 48 `+0x05B4`, where it asks the BIOS; the key handed out, `+0x010E` |
| the region clears; the full-screen clear | overlay 40 `+0x0BD4`, overlay 44 `+0x100A`; `+0x0C06` |
| the roster's returns | overlay 30 `+0x0A1F`, all of it; `+0x0D74`, one row |
| the bar | overlay 32 `+0x1206`, the routine's own entry |
| the party's bars | the calls returning to overlay 17 `+0x0984`, in the move mode (`0xA1C0`) `+0x09F8`, and on the overland `+0x09C6` |
| an area is up | mode 3 (`0x5D8A`), area id `0x9E86`, and the area record's word `+0x1CC` not zero; its geometry block is `+0x18A` |
| the party; the map | `0x8500`, `0x8501`, `0x8502`; the far pointer at `0x84F6` |
| shape tiles; first slot, columns, rows | `0x84EE`; `0x1500`, `0x150A`, `0x1514` |
| tile banks; a bank's first tile | `0x7870`; `0x318A` |
| a slot's set is a large one | `0x84F2`, a byte a slot |
| frame, ground colour | `0x84FA`, `0x84FD`; the ground byte may be zero, and the floor is then dark grey |

- **A wall set is a bank of its own**, with sixteen colours in its header,
  four bits a component, and codes counted from the wall sets' first. A
  wall's colour on the panel is the nearest of the screen's sixteen to what
  its own set is drawn in (`histogram_tile_of_a_set()`).
- **Doors** are every row of a wall set that is a door in its picture, on
  whichever disk the set is (`gateway_door_table`); a set is the same picture
  on every disk it is on.
- **Names** are the ones the game's own lines use, twenty-one of them. Ascore's
  maze is four grids under one.
- **On the overland Tab does nothing**: the grid is the ground's pictures and
  no walls, and the picture is the map.
- **A script's walk** moves the party over squares it prints on the status
  line; the panel stands on the stored one.
- **Driven** in Yartar, Everlund and the Kraken hideout on the Steam copy, on
  a slot saved with `--save-sidecars` and loaded by a new run on the GOG one.
  Tests: `GatewayAutomap.*`, `GatewayScene.*`.

### The explored overlay

`seam_explored_sheets.cpp`. The overland is walked a square at a time on six
sheets of sixteen by sixteen, one script over them, so the fog of
`docs/explored-overlay.md` fits it: the squares the party has stood on are the
game's own and the rest are half black. A sheet is a map of
its own in the automap's record, keyed by its geometry block, 21 to 26.

| fact | Gateway to the Savage Frontier |
| --- | --- |
| the sheet has been put on the screen | overlay 35 `+0x018E`; the party's column and row at `BP+0x0A`, `BP+0x08` |
| the bar at its wait for a key | overlay 32 `+0x144F`, for the overland's bar and a walk |
| the sheet is in the window | `0xA1E6`, not zero |
| the sheet's number | the area record's `+0x248` |
| the window | eleven squares by eleven at `(24,24)`, eight pixels each |

- **The first point is all the evidence for a step, a new sheet and the end of
  an event**: each goes through that routine and no picture does. The second
  is for the seam switched on and a slot loaded at the bar.
- **The demonstration's overland is one picture**, with the 3D word not zero,
  and is left alone.
- **Driven** over sheets 21 to 25 with bands' fights between, through a town
  and back, and over a save and a load. Tests: `GatewayExplored.*`. Session:
  `gateway-journey-fog`.

### The journal reader

`gateway_journal`: Champions' reader. The journal has sixty-two entries and
no other kind.

| fact | Gateway to the Savage Frontier |
| --- | --- |
| the message box | overlay 44 `+0x0717`: the string's offset and segment at `+4` and `+6`, the clear byte at `+8` |
| the string drawer; the composer | stub entries `0x0157:0x0039`; `0x00FE:0x00CF` |
| the bar's copy, cut into groups | overlay 32 `+0x12AD`; the bar at `BP-0x7C`, its table at `BP-0xB2` |
| the party's bar; the overland's | overlay 17 `+0x0984`; `+0x09C6` |
| the overhead view | `0x84FE` |

- **`Notes` is in `Area`'s place** on the party's bar, and a seventh word at
  the end of the overland's, which has no `Area`. In a walk it is not there.
- **The opening cites entry 5**, so the log has a row before the party's first
  bar. The introduction's citation has no number and opens nothing.
- **An entry's number may be on the next print or the next row**, or after a
  space: `ENTRY #`, `ENTRY # 40`, and a print that ends at the words before
  it. All are read.
- **Driven** over a store of this project's own words: entry 5 from the log,
  its pages, its picture and back, on the walls and on the overland. The game's
  own documents are the journal tables' (`docs/journal.md`). Tests:
  `GatewayJournal.*`. Session: `gateway-notes`.

### The message pause

`gateway_message_pause`.

| fact | Gateway to the Savage Frontier |
| --- | --- |
| the pause in a fight, the game's speed times 100; its return | overlay 44 `+0x0D61`; `+0x0D67` |
| elsewhere, 220 more; its return | overlay 44 `+0x0D76`; `+0x0D7C` |
| `Delay`; its countdown | `0x23E:0x029C`; image `0x2699` |
| a script's own wait returns to | overlay 4 `+0x2AC2` |
| the script's two prints; the encounter menu's | overlay 4 `+0x0BB5`, `+0x0BD6`; `+0x2450` |
| the line it prints on | `0x8A70` |
| the frames of an approach | the block at `0x5D6C`, `+0x582` |
| the animation's wait returns to | overlay 30 `+0x33AB` |

- **A script pauses between the steps of a walk it takes the party on**, so
  its pause is a message's only after a line that has had no wait yet.
- **The first key may be in the program's hands** and not on the ring when the
  pause begins, and ends it.
- A fight's line stands 14 frames at `386` without the seam and 90 with it at
  its first setting. Read and not driven: the encounter menu's print, which no
  script here uses, an approach, and a script's walk. Tests:
  `SeamMessagePauseOnGateway.*`. Session: `gateway-fight-pause`.

### The text faces

`gateway_font`: Curse's 177 glyphs and its copy of the one to draw, at
`0x7852`, but the mode 13h path tests the copy a bit a pixel and never loads
a row. One point, overlay 44 `+0x13C3`, the branch after that test: `BX` is
the row, `AH` the bit, and the zero flag, which the handler answers, is set
where the pixel is paper. Tests: `SeamFontOnGateway.*`. Sessions:
`gateway-boot-font-sans`, `gateway-boot-font-chisel`.

### The debug cheats

| fact | Gateway to the Savage Frontier |
| --- | --- |
| game mode byte; camp, combat | `0x5D8A`; 2, 4 |
| roster head | `0x77C4` |
| side counts, a byte each | `0x824C` |
| record: next, scratch, status, held, side, hit points | `0x189`, `0x18D`, `0x195`, `0x196`, `0x197`, `0x1A4` |
| damage point | its overlay's stub entry, image `0x1087` |
| end check | overlay 11 `+0x0BBC` |

`cheat-kill-all` ends a fight when the round it is pulled in is over; trolls
get up again and take another. `cheat-invulnerable` is for damage, and a
basilisk's look does none. **Driven** in the first fight, over the overland
and in the hideout, and at camp. Tests: `GatewayCheats.*`. Sessions:
`gateway-fight-kill`, `gateway-fight-cheat`, `gateway-camp-wound`.

### The story mode

The facts `docs/seams.md` §10, *The story mode*, has for the other games.

| fact | Gateway to the Savage Frontier |
| --- | --- |
| after the roll, in the aim overlay; its target | overlay 16 `+0x1A64`; `BP+0x10` |
| after the saving throw, in the effects overlay; its load segment | overlay 29 `+0x23B8`; image `0xF50` |
| the points; whose orders a figure takes | `0x8254`; record `+0xF7` |
| the party sets out; its story has begun | image `0x024E`; area record `+0x1E4` |
| the screen's frame, drawn again | the stub entry, image `0x142F` |
| after the Alter bar's call | overlay 20 `+0x2025` |
| the bar is copied; the copy | overlay 32 `+0x123B`; `BP-0x7C` |
| an answer is | a letter |

- **A demonstration plays by itself** and is not asked: `0x5D8C` says one runs.
- **A bar keeps its lit word while the sum of its letters is the one before's**
  (`0x85BA`), so the seam puts that back with the light.
- The difficulty of `LEVEL` in Alter is the game's own and separate.
- **Driven**: No and Yes as a party sets out, both kinds of blow in a fight,
  the change at Alter, and the choice kept with a slot. Tests:
  `SeamStoryChoice.*`, `SeamStoryMode.*`, on every program's row. Sessions:
  `gateway-fight-story-no`, `gateway-fight-story-mode`.

### Modern controls

Seven pieces, thirty-four points in the definition's `programs`, in this
order: list arrows (1), bar keys (1), hero keys (8), menu letters (4),
selection block (13), text entry (2), aim watch (5).

What the program does itself decides the set, as on Champions: lists and
bars take the arrows, the party menu is a list with a cursor, and the party
walks in a mode of its own from `MOVE`, which `Escape` ends. So there is no
menu cursor and no move mode. The line editor drops the second half of an
extended key by itself, so there are no edit keys.

| fact | Gateway to the Savage Frontier |
| --- | --- |
| the menu-bar routine's read call | overlay 32 `0x145B` |
| the callers that step a member or a list on Up and Down, by their returns | the list routine, overlay 32 `0x2152`; the party's bar, 17 `0x0984`, and the overland's, `0x09C6`; camp, its Magic and Alter bars and the order screen, 20 `0x2D69`, `0x15AB`, `0x2025`, `0x1A41`; the temple, 7 `0x100F`; the treasure's two, 8 `0x1112`, `0x1424`; the shop, 9 `0x08FF`; the script prompts, 10 `0x191F`; the vault, 5 `0x0381`; the two member pickers, 22 `0x0193` and 30 `0x34D2` |
| walking, in a town and on the overland; the save slot bar | overlay 17 `0x09F8`; overlay 21 `0x3E62` |
| the Yes/No prompt's two calls, `Yes` lit and `No` lit | overlay 32 `0x23C5`; `0x245B` |
| the party | head `0x77C4`, selected member `0x77C0`, a record's next at `+0x189` |
| the roster drawer's points: the row cleared; the name paths meet; the armour class's column; the heading copied | overlay 30 `0x097E`; `0x09BD`; `0x09C5`; `0x0945` |
| the one-row drawer's: the same three | overlay 30 `0x0CDD`; `0x0D12`; `0x0D1A` |
| the line editor | overlay 44 `0x092A`, its return `0x0B16` |
| the bar leaf's glyph calls: the group's, a letter's, the rest's | overlay 32 `0x0557`, `0x05AF`, `0x05EB` |
| the list's row; the roster's selected member | overlay 32 `0x1AE4`; overlay 30 `0x09A1`, `0x0CF6` |
| the hit points' colour and string call; the score's; the percentage's; the name field's | overlay 30 `0x0B91`, `0x0BB3`; overlay 25 `0x0AD8`, `0x0B3D`; `0x0C0B`; overlay 22 `0x2A1F` |
| a glyph's cell begun and drawn; the fill's end; the picture drawer's | overlay 44 `0x138C`, `0x03BB`; overlay 40 `0x0BCE`; overlay 42 `0x16CA` |
| the aim: a target decided, returned; manual's line, decided, returned | overlay 16 `0x3493`, `0x3518`; `0x3880`, `0x3A72`, `0x3AAB` |

- **Home and End** are Up and Down at a list and at a party's bar, and select
  the member themselves in the move mode, on the walls and on the overland,
  and at camp's save bar. A fight's bar is two rows (`BP-0xBD`), over which
  they are the diagonals and the program's.
- **Escape is No** at both Yes/No calls and at a script's bar of those two
  answers.
- **The hero keys** number the roster at the party menu and pick a member by
  digit at its picker. The program draws one row again when the choice moves,
  so its drawer has points too.
- **The menu letters** are in [`modern-controls.md`](modern-controls.md),
  with their facts. A bar of one word, the party menu's `SELECT` among them,
  has no block: nothing on it is chosen from.
- **The block is white**, the program's own highlight.
- **The program's own white square** stands above the first name on the
  Magic's `DISPLAY`, with every seam off too.
- **Driven** on the Steam copy: the party menu, its picker, Modify, the
  character lists, a name, camp and its bars, the save bar, a sheet, items,
  the shop, the temple, the vault, walking, the overland, a fight's bars, the
  aim, a locked door, a member asked for by a script and the treasure's bars.
  Tests: `GatewayControls.*`, `GatewaySeams.*`, `GatewayScene.*`.
