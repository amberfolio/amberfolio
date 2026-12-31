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
| the keyboard | overlay 48 `+0x05B4`, where it asks the BIOS; `+0x05AB`, where it reads the key it was told of; the key handed out, `+0x010E` |
| the region clears; the full-screen clear | overlay 40 `+0x0BD4`, overlay 44 `+0x100A`; `+0x0C06` |
| the roster's returns | overlay 30 `+0x0A1F`, all of it; `+0x0D74`, one row |
| the bar | overlay 32 `+0x1206`, the routine's own entry |
| the party's bars | the calls returning to overlay 17 `+0x0984`, in the move mode (`0xA1C0`) `+0x09F8`, and on the overland `+0x09C6` |
| an area is up | mode 3 (`0x5D8A`), area id `0x9E86`, and the area record's word `+0x1CC` not zero; its geometry block is `+0x18A` |
| the party; the map | `0x8500`, `0x8501`, `0x8502`; the far pointer at `0x84F6` |
| shape tiles; first slot, columns, rows | `0x84EE`; `0x1500`, `0x150A`, `0x1514` |
| tile banks; a bank's first tile | `0x7870`; `0x3188` |
| a slot's set is a large one | `0x84F2`, a byte a slot |
| frame, ground colour | `0x84FA`, `0x84FD`; the ground byte may be zero, and the floor is then dark grey |
| a picture is going up; it is a wide one | overlay 42 `+0x2EFD`; the area record's word `+0x3F0`, not zero |

- **A wide picture covers the map's cells** as well as the view, and gives no
  clear there, so the panel lets go of them at the picture's own point.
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
- **Driven** in every place of the story, Ascore to its last page, on the
  Steam copy, and in Yartar on the GOG one, on slots saved with
  `--save-sidecars` and loaded by a new run.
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
  is for the seam switched on, a slot loaded at the bar, and the journal
  closed over the sheet.
- **The demonstration's overland is one picture**, with the 3D word not zero,
  and is left alone.
- **Driven** over all six sheets, on foot and in a boat, with bands' fights
  between, through towns and back, and over a save and a load. Tests: `GatewayExplored.*`. Session:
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
- **Driven** over a store of this project's own words, and over what each
  shop's document gives on its own copy: every entry the scripts cite is
  cited in `docs/playable-gateway-story.md` and was found on the list, its
  pages and pictures read, on the walls and on the overland. Tests:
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
  its first setting. A walk a script takes the party on, Llorkh's to the
  cells, goes frame for frame at the program's own pace with the seam on. The
  encounter menu's print and an approach are read and not driven: no script
  of the game has either. Tests:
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
basilisk's look does none. In the fights before Ascore's plaza, which end
only when somebody walks off the map (area record `+0x402` is 1), the pull
also takes the downed off it, as the program does with a figure it downs:
their shape in the table of squares (`0x795E`, a stride of four, the fourth
byte) and their slot on each square (`0x7B12`, 50 by 25). **Driven** in the
first fight, in every place of the story to its last fight, and at camp.
Tests: `GatewayCheats.*`. Sessions: `gateway-fight-kill`,
`gateway-fight-cheat`, `gateway-camp-wound`, `gateway-ending`.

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
  aim, a locked door, a member asked for by a script and the treasure's bars;
  and on the GOG one Modify's percentage, `18(01)` and on.
  Tests: `GatewayControls.*`, `GatewaySeams.*`, `GatewayScene.*`.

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
  (`treasures_door_table`). Orlumbor and Farr Windward hang the tunnel's set
  or the town's three as the party crosses between, so there a square's doors
  are its own side's (`treasures_two_sided_grids`).
- **Names** are the ones the game's own lines use, twenty-nine of them, and
  one for a grid inside another place, the ship at Port Llast.
- **On the overland Tab does nothing**: its grid says where a river or a
  mountain stops the party, and is no map of a place. The bar there is the
  party's own, and a gate left on foot draws the roster's rows over the
  town's map without clearing round them, so the map is taken off there and
  comes back in the next town.
- **The panel's words** are the ink of the program's letters without their
  shadow, which black does not show.
- **F10 does not close the panel**: the journal's reader uses it to bring the
  bar back.
- **A wall a script opens is drawn as a wall.** The three dungeons of the
  wandering dwarves are grids of such faces.
- **Driven** in every place the story goes to on the Steam copy, on the
  overland, and on GOG's over a save with `--save-sidecars` and a load.
  Tests: `Treasures.TabOpensTheMapAtThePartysBar`,
  `Treasures.TheOverlandHasNoMapOfItsOwn`, `AutomapFaces.*`. Sessions:
  `treasures-walk-map`, `treasures-tunnel-map`, `treasures-ending-map`.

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
  store's document: every entry a script cites, which is all but 6, 13 and 82,
  both pages of a long one, the pictures, and the bar after each. Tests:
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
| the frames of an approach | none: the area record's `+0x36` is how far off a meeting stands, and no script walks a figure up |
| the animation's wait returns to | overlay 2 `+0x2455` |

- **A meeting's distance outlasts it.** The byte that Pools of Darkness'
  approach counts down is still 1 or 2 here after a meeting that ended in a
  fight, so it says nothing about a wait, and is not asked.
- **Driven**: a fight's lines, and a script's own waits at the tavern in
  Leilon, as the story reaches them. Read and not driven: the encounter
  menu's print, which no script here uses; a chance meeting puts up
  `ATTACK FLEE` by itself. Tests:
  `Treasures.AMessagesPauseIsLengthenedAndAnAnimationsIsNot`,
  `Treasures.TheScriptsWaitIsRaisedOnceForAPrintedLine`.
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

**Driven** in the fights of the whole story and at camp. The last battle has 71
figures, the party's eight among them, which is what the program's table holds
and as far as the kill-all cheat walks. It fells every enemy at once, and with
them a party member a charm has put on their side; and the crystal a fight can
win is not won, since that wants its carrier to fall before the others. Tests:
`SeamCheatKillAll.FellsTheFullestFightThereIs`,
`Treasures.KillAllDownsTheEnemiesAtTheEndCheck`,
`Treasures.InvulnerableZeroesAPartyMembersDamage`,
`Treasures.WoundPartyLeavesThePartyOnOneAtCamp`. Sessions:
`treasures-fight-kill`, `treasures-ending`, `treasures-spell-cheat`,
`treasures-camp-wound`.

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
| the callers that step a member or a list on Up and Down, by their returns | the list routine, overlay 31 `0x234D`; the party's bar, 13 `0x0328`; camp, its Magic and Alter bars and the order screen, 16 `0x2F19`, `0x127A`, `0x1901`, `0x15F3`; the temple, 6 `0x0C02`; the treasure's two, 7 `0x1093`, `0x1286`; the shop, 8 `0x0859`; the script prompts, 9 `0x11B8`; the vault, 4 `0x0186`; the two member pickers, 23 `0x3E52` and 28 `0x38F7` |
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
  the vault, the shops and prompts of every town,
  and the seam switched off with a selection up. Tests: `Treasures.*`.
  Sessions: `treasures-*-controls`, `treasures-pick-heroes`,
  `treasures-modify-block`, `treasures-menu-letters-taken`.
