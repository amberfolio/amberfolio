# Playable: The Dark Queen of Krynn

How to drive a player-supplied copy of The Dark Queen of Krynn from its
titles into the game, leg by leg: the keystrokes, what the run shows, and
the traps. `docs/playable.md` is the same for Pool of Radiance and has the
method in full. This program is no relation of the other six: another
engine, with buttons for menus and a pointer (`docs/seams.md` §10 has its
facts). `docs/playable-queen-story.md` goes on from here to the story's last
screen. Nothing in this repository can run any of it (PLAN.md §6).

---

## The method

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  ./build/<preset>/hosts/sdl/<config>/amberfolio <your-copy> DQK.EXE \
    --speed 386 --fast max --wall none --no-config \
    --press KEY@FRAME ... \
    --until <ticks> --dump run --dump-every 100
```

No `--install`: the Steam copy is recognized and laid out at `\DQK`, and
the GOG copy at the root (`docs/hosts.md` §2c). Sixty frames to the
virtual second, 19,886 ticks to the frame. The host starts the program as
the copy's `START.BAT` does, with the sound card's addresses
(`docs/hosts.md` §2).

The legs are on a fresh copy of the Steam disk with its shipped slot A.
The GOG copy's slot A is another party in the same place; legs 0 and 1 and
the save of leg 3 drive it as they stand. Snapshot the directory and
restore it between runs. The sessions of the overland load slot E of a
snapshot, `queen-overland`: a save made outside Hizden, at `3,4` of the
northern map.

## The program's own controls

Every word a player can choose is a button, taken by its first letter or a
click. `Return` takes a button only where one word stands alone or the
program has lit one; there is no highlight to move (`modern-controls` adds
one). Letters work in either case.

| screen | what it is | keys |
|---|---|---|
| the titles | six pictures and two pages of credits | `Space` is the next one; **any other key ends them all** |
| `PLAY DEMO QUIT` | under the version | `P`, `D`, `Q` |
| the party menu | twelve buttons, a dark one not to be had | its white letter: `C D M T K` on, `A R V`, `L S B E`; `Home` and `End` pick a member |
| `LOAD FROM WHERE?` | `TDQK DKK EXIT` | `T`, `D`; then the slot's letter |
| the question | a page of the journal, a heading, and which word after it | anything, or nothing, and `Return` |
| a page of story | `PRESS RETURN TO CONTINUE` | `Return` |
| a city | a menu: `PALACE TEMPLE HALL SHOP INN BAR LEAVE` | the letters |
| the adventuring bar | `AREA CAST VIEW ENCAMP SEARCH LOOK INV` | the letters. **There is no move mode**: `Up` steps, `Left` and `Right` turn, `Down` turns round, and `Home` and `End` pick a member |
| the overland map | a party on a map, over `ENCAMP` | the arrows, `Home`, `End`, `PageUp` and `PageDown` walk in eight directions |
| the camp bar | `VIEW MAGIC REST ALT FIX LOAD SAVE EXIT` | the letters. The program has its own `FIX` |
| camp's own bars | `CAST MEMORIZE SCRIBE DISPLAY REST EXIT`, `REST DAYS HOURS MINS ADD SUBTRACT EXIT` and `ORDER DROP SPEED ICON LEVEL EXIT` | the letters |
| a member's sheet; their items | `ITEMS TRADE DROP EXIT`; `RDY USE TRADE DROP HALVE JOIN EXIT` | the letters; `Up` and `Down` on the list |
| a fight | `AIM USE GUARD QUICK` over `DELAY VIEW SPEED END`, with `CAST`, `TURN` and `YELL` for a member who can | an arrow moves or attacks at once |
| a move | `UNDO DONE`, and the squares left | the arrows; `D` keeps it, `U` or `Escape` takes it back |
| the aim | `NEXT PREV MANUAL TARGET CENTER EXIT`, over the range | `Target` is there when it can be hit |
| the end of a fight | `CONTINUE BATTLE? YES NO`, when no enemy stands | `N` takes the win |
| a temple; a shop | `HEAL VIEW REPAIR EXIT`; `BUY VIEW POOL APPRAISE EXIT` | the letters |
| a new character | pages of buttons, `DONE` and `EXIT` | the arrows push the pointer, `Return` presses, `D` is done |
| `Modify` | the scores and `KEEP EXIT` | `Up` and `Down` the field, `Right` and `Left` raise and lower it |

`Escape` leaves a list or a bar with an `Exit`.

## The watch list

`--watch OFF[:N]` reads the data segment, paragraph `322E` of the image.
The program's drivers have segments of their own, and most lines are of
one: the ones wanted say `ds=32A9`.

| offset | what |
|---|---|
| `AE57` | the game mode: 0 the party menu, 1 a temple or a shop, 2 camp, 3 the overland, 4 adventuring or a city's menu, 5 a fight, 6 after one |
| `C9F0`, `C9F1`, `C9F2` | the party's square (column, row) and facing: 0 north, 2 east, 4 south, 6 west |
| `AE63` | the area's script |
| `CA08` | the far pointer to the map |
| `B20F` | the far pointer to the state block |
| `B7F3` | how many enemies stand in a fight |

---

## Leg 0: the boot to the party menu

```
--press Return@200 --press P@320
```

`Return` ends the titles, `P` is `PLAY`, and the party menu is up by frame
340. Nothing is asked before it.

## Leg 1: slot A, through Palanthas, to the road

```
... leg 0, with P@382 ...
--press L@564 --press T@626 --press A@688 --press B@850
--press Return@1012                                       # the question
--press Return@1254 --press Return@1356 --press Return@1518
```

`BEGIN ADVENTURING` asks for a word of the journal. The copies on sale take
any answer, and an empty one. The `code-wheel` seam asks it once
(`queen-boot-asked`). Then three pages and the city of Palanthas, script 4.

```
--press P@1620 --press Return@1942 --press Return@2104
--press Return@2236 --press Return@2338 --press Return@2470   # the palace
--press L@2572 --press Return@2894                            # out
```

The palace is five pages and cites entry 54. `LEAVE` is two pages, and the
party stands at 3,2 outside Caergoth, facing east, at eleven in the
morning, with the adventuring bar up.

## Leg 2: into Caergoth, and three dragons

```
... leg 1 ...
--press Up@3086 ... ten, 42 apart
--press Right@3506 --press Up@3533 --press Up@3575 --press Up@3617
--press Right@3659 --press Up@3686 --press Up@3728
--press Left@3770 --press Up@3797 ... four
--press Right@3965 --press Up@3992 --press Left@4034 --press Up@4061
--press Right@4103 --press Right@4130 --press Return@4157
--press Right@4199 --press Up@4226 --press Left@4268
--press Up@4295 --press Up@4337 --press Right@4379 --press Right@4406
--press Return@4433 --press Right@4475 --press Right@4502
--press Return@4529 --press Up@4571
```

What is met on the way is a page each. At 9,12 are three dragons. The first
member has the bar at frame 4,833:

```
--press A@5520 --press N@5600                             # the nearest
--press T@5760                                            # and at it
```

**The shipped party loses this fight given to the computer**: a `Q` for
each member, and a page of defeat about two thousand frames on. With
`cheat-invulnerable` it wins by frame 10,150. With `cheat-kill-all` pulled,
`N` at the question ends it, and the story goes on
(`queen-fight-kill`).

## Leg 3: camp, its Fix, a save and a load

```
... leg 1 ... --press E@3110 --press F@4450
--press S@5800 --press C@5880 --press N@6060 --press E@6160
```

`E` is the camp, `F` the `FIX`: one press casts what the party has, rests
it back and goes on until nobody is hurt. A party at one hit point each
takes eight hours. `S` asks for a slot, and then `EXIT TO DOS?`.

A save is two files, `SAVGAM<slot>.QSV` with the characters in it and
`VAULT<slot>.DAT`, in `SAVE` under the directory `DISK1\DQK.CFG` names.
A character outside a party is a `.QCH` there. Loading is leg 1's first
line with the slot's letter for `A`.

## Leg 4: a party from Death Knights of Krynn

`DKK` at `LOAD FROM WHERE?` lists the slots in the directory `DISK1\DQK.CFG`
names for it: `C:\DKK\SAVE` on Steam, and `C:\SAVE_KN` on GOG, whose copy
ships it empty but for a note. With a Death Knights of Krynn copy's saves
there, or their folder given as `--previous-saves` (`docs/hosts.md` §2c):

```
... leg 0, with P@382 ...
--press L@564 --press D@626 --press A@700
--press B@850 --press Return@1012                         # and as leg 1
```

The six come over with their names, classes, armour and hit points, and the
story begins in Palanthas as slot A's does.

## Leg 5: a new character

```
... leg 0 ... --press C@564 --press Right@800 --press Return@840
--press D@900                                             # race and class
--press M@1100 --press K@1420 --press D@1520              # Modify, and keep
--press T@1640 --press I@1652 --press N@1664 --press A@1676 --press Return@1760
```

Then the figure, `DONE`, and `Y` keeps the character, who is a file on the
disk and not in the party: `A` at the party menu, `T`, `Return` on the row,
which marks it, and `E`.

## The overland

A place outside a city or a dungeon is a square of a map, and the arrows
walk in eight directions. Each place asks its question at the square, and
**the question takes the arrows** until it is answered. Water stops the
party, and a fisherman at the straits asks to carry it over. A step can meet a
band; what is met follows the wall clock, so another `--wall` is another
meeting.

## The mouse on this program

With `--mouse` (`docs/hosts.md` §14) it finds
the driver and draws a pointer of its own, which changes with what a click
would do. Driven, with `--click X,Y@FRAME`:

| click | what it does |
|---|---|
| a button, anywhere | takes it |
| a member in the party's list | picks that member |
| a row of a list | lights it; on the lit row, takes it |
| the view, walking | the pointer is an arrow: up steps, left and right turn, at the foot turns round |
| the field, in a fight | the figure goes, or strikes, one square toward the pointer |

`queen-mouse` is a member, a sheet and its items as a recording.

---

## The host reads on this program

The `.txt` beside a still is the screen's text (`docs/hosts.md` §10), and
is the same with the pointer on a word as off it. The pointer is in the
picture, on the new character's pages without a mouse as well; the program
keeps what it lies over, and that is what is read
(`dark_queen_pointer.h`). Only a frame made while the pointer is half drawn
is read as it stands. The `.scene.json` (§13) reads the
grids, the overland (`travel`) and every fight; it is `null` at the party
menu, in camp, in a shop or temple and at a treasure, and in a city's menu
it is the square the city is on.
