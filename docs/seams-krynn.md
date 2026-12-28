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
| `code-wheel` | no: the program asks nothing. The boot at image `0x0216` jumps over the call at `0x0218` to `0x024B`, and nothing else calls it |
| `encamp-fix` | no: camp has `FIX`. **Driven** after `cheat-wound-party`: three presses, 12:02 to 00:32 of game time, and all six are whole |
| `quick-steps` | no: the sound driver, image `0x7EA0`, waits for nothing. A step has one pause, `Delay(50)` between its two clicks (overlay 15 `0x0813` to `0x0828`). At `386` a turn is on the screen in 5 or 6 frames and a step in 8 or 9 |
| `explored` | no: the overland is one picture shown whole |
| `fanfare` | no: the titles (overlay 2 `+0x063C`) play a tune of their own unless the sound device, data-segment `0x577A`, is 5 |
| the roster fix | not needed: Add's list is a directory search for `*.who`, so every name on it is a file. With the `.STF` taken away the character is still added and nothing waits |
| the timer fix | not needed: INT 8 is taken once (image `0x7F5A` to `0x9145`), behind a started byte at data-segment `0x577C`; the stop is at `0x917A` |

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

Six pieces, twenty-six points in the definition's `programs`, in this
order: list arrows (1), bar keys (1), hero keys (5), selection block (12),
text entry (2), aim watch (5).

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
- **The block is white**, the program's own highlight.
- **Driven** on the Steam copy: the party menu, its picker, Modify, the
  character lists, a name, camp and its bars, the save bar, a sheet, items,
  the shop, the temple, walking, the overland, a fight's bars and the aim.
  Reached by no driven run with the seam on: the party-order screen and
  the treasure's bars. Tests: `ChampionsControls.*`, `ChampionsSeams.*`, `ChampionsScene.*`.
