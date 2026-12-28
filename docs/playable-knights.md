# Playable: Death Knights of Krynn

How to drive a player-supplied copy of Death Knights of Krynn from its
titles into the game, leg by leg: the keystrokes, what the run shows, and
the traps. `docs/playable.md` is the same for Pool of Radiance and has the
method in full; `docs/playable-pools.md` is this program's nearest
relation. Nothing in this repository can run any of it (PLAN.md §6).

Legs 0 to 8 are keystrokes, from the opening through its fight to the
outpost, the scene that cites the journal, the overland map, a fight met
there, a camp and a save. Legs 9 to 11 are squares: the outpost's story to
the way out, the first dungeon and the overland's places. Not driven: the
story past Throtl Keep's first rooms, and the inside of every other place.

---

## The method

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  ./build/<preset>/hosts/sdl/<config>/amberfolio <your-copy> START.EXE \
    --speed 386 --fast max --wall none --no-config \
    --press KEY@FRAME ... \
    --until <ticks> --dump run --dump-every 100
```

No `--install`: the Steam copy is recognized and laid out at `\DKK`, and
the GOG copy at the root (`docs/hosts.md` §2c). Sixty frames to the
virtual second, 19,886 ticks to the frame.

The legs are on a fresh copy of the Steam disk with its shipped slots A
and B. The GOG copy ships slot A alone; legs 0, 1, 5 and 6 drive it as they
stand. Snapshot the directory and restore it between runs. The sessions of
the outpost and the overland load slots D and E of a snapshot,
`knights-outpost`: the two saves legs 1 and 9 end with.

## The program's own controls

| screen | what it is | keys |
|---|---|---|
| the titles | four pictures and the credits | `Return` ends one |
| `PLAY DEMO` | under the credits, when the tune is over or a key is pressed | `P`, `D` |
| the party menu | a list with a highlight over a `SELECT` bar | `Up` and `Down`, then `Return`. **A letter is not a command here** |
| `LOAD FROM WHERE?`, `ADD FROM WHERE?` | `DEATH CHAMPIONS EXIT` | `D`, `C`; then the slot's letter |
| a page of story | `PRESS BUTTON OR ENTER TO CONTINUE` | `Return` |
| the adventuring bar | `MOVE AREA CAST VIEW ENCAMP SEARCH LOOK` | the letters. `M` is the move mode, whose bar is `EXIT`: `Up` steps, `Left` and `Right` turn, `Down` turns round, `E`, `Return` or `Escape` ends it |
| the overland map | a party on a map, over `MOVE ENCAMP` | in the move mode the arrows, `Home`, `End`, `PageUp` and `PageDown` walk in eight directions |
| the camp bar | `SAVE VIEW MAGIC REST ALTER FIX EXIT` | the letters. The program has its own `FIX` |
| camp's own bars | `CAST MEMORIZE SCRIBE DISPLAY REST EXIT` and `ORDER DROP SPEED ICON LEVEL EXIT` | the letters |
| an encounter | `ATTACK FLEE`, with `TALK WAIT` when something is seen in the distance | the letters |
| a fight | two lines: `MOVE AIM USE CAST GUARD QUICK` over `DELAY YELL VIEW SPEED END`, with `TURN` for a member who can and `CAST` for one with a spell in memory | `Q` gives that member to the computer for the fight; `Escape` in a move puts the figure back |
| the aim | `NEXT PREV MANUAL TARGET CENTER EXIT` | `Manual` is a cursor on the arrows |
| the end of a fight | `CONTINUE BATTLE? YES NO`, when no enemy stands | `N` takes the win |
| the treasure | `VIEW TAKE POOL EXIT` | `E` leaves; with treasure left the program asks |
| a temple; a shop; a bank | `HEAL VIEW POOL APPRAISE EXIT`; `BUY VIEW POOL APPRAISE EXIT`; `VIEW POOL MONEY ITEMS EXIT` | the letters |
| the training hall | the party menu's list with `TRAIN CHARACTER` and `KNIGHT CHANGE ORDER` | `Up` and `Down`, `Return` |

An arrow types nothing in a name, and `Escape` accepts it.

## The watch list

`--watch OFF[:N]` reads the data segment, paragraph `BCE` of the image.

| offset | what |
|---|---|
| `8C4E` | the game mode: 0 the party menu, 1 a temple or a shop, 2 camp, 3 a screen with no view of the walls (the overland, a full picture), 4 adventuring, 5 a fight, 6 after one, 7 the vault |
| `C073`, `C074`, `C075` | the party's square (column, row) and facing: 0 north, 2 east, 4 south, 6 west |
| `DB6C` | the area's script block |
| `98A2` | the disk its files are on, 1 to 3 |
| `8C2D` | the far pointer to the area record: the overland's column and row at `+C3` and `+C4`, the clock from `+C7` |
| `DB7C` | the move mode |
| `BE68:2` | how many of each side stand in a fight: the party's byte, then the enemies' |

The map is where Secret of the Silver Blades has it, a far pointer at
`C06A`, in the same four planes (`docs/playable-secret.md`).

---

## Leg 0: the boot to the party menu

```
--press Return@880 --press Return@1442 --press P@1604
```

The party menu is up by frame 2,000. **Nothing is asked on the way.**

## Leg 1: slot A, through the opening and its fight, to the outpost

```
... leg 0 ...
--press Down@2066 --press Down@2128 --press Return@2190    # LOAD SAVED GAME
--press D@2252 --press A@2374                              # DEATH, slot A
--press Down@2836 ... five, 62 frames apart                # BEGIN ADVENTURING
--press Return@3146
--press Return@3568 --press N@3730 --press Return@4152 --press N@4254
--press Return@4676 --press Return@4868 --press Return@5060
--press Return@5252 --press Return@5414 --press Return@5606
--press Return@5798 --press Return@5930 --press Return@6032
--press Return@6134
```

The story's pages, two questions declined, and the fight's first turn is
up by frame 6,240. With `cheat-kill-all` on and pulled at 6236, or six `Q`
and a wait without it:

```
--press Q@6436 --press N@6898 --press Return@7320 --press Return@7542
--press N@7964 --press Return@8386
```

and the party has the adventuring bar in the outpost at `6,9`, facing
south, by frame 8,500. A save here is what the next legs load.

## Leg 2: the outpost, and the scene that cites entry 40

Leg 0, and leg 1's loading with slot D for A. The bar is up by frame 3,200.

```
--press M@3400
--press Down@3440 --press Up@3490 --press Up@3540 --press Up@3590
--press Right@3640 --press Up@3690 --press Up@3740 --press Left@3790
--press Up@3840 --press Up@3890 --press Up@3940 --press Right@3990
--press Up@4040 --press Up@4090 --press Up@4140 --press Right@4190
--press Up@4240 --press Up@4290 --press Right@4340 --press Up@4390
--press Up@4440
--press Return@4600 ... six, 150 apart
--press W@5500 --press Return@5750 --press Return@5900
--press F@6050 --press Return@6300 --press F@6450
--press Return@6700 ... seven, 200 apart
--press E@8100
```

The alcove is `9,5`. The scene there is entry 40's, the first citation a
driven run meets; `E` ends the walk. With `journal` on, `N@8400` opens the
log and `Return@8700` the entry.

## Leg 3: the overland, and a fight met there

With slot E, saved on the overland at `33,13`:

```
--press M@3400 --press Up@3500 --press Right@3600 --press Up@3700
--press Up@3800 --press Return@4100
```

A band is met on the last square and the fight's first turn is up by frame
4,900. `F` at the bar for `Return` flees, and fails here. Eight `Q` from
4900, 150 apart, give the party to the computer, and the fight ends by
itself by frame 12,000.

## Leg 4: a spell in the opening's fight

Leg 1 to the first turn, then:

```
--press E@6436 --press C@6600 --press N@6750 --press Up@6900
--press C@7050 --press M@7250 --press Left@7400 --press T@7550
```

`E` ends the first member's turn. The second has spells in memory: `C`
lists them, `N` is the second page, and `Up` the row above, a fireball;
`M` aims it by hand and `T` throws it. Aimed so, it burns the party.

## Leg 5: camp, its Fix, a save and a load

```
... leg 1 ...
--press E@9000 --press S@9150 --press F@9300 --press N@9500
```

`E` is the camp, `S` the save, `F` the slot, and `N`
answers `QUIT TO DOS`. The files are `SAVGAMF.PTY`, `VAULTF.DAT` and up to
four for each member, `CHRDATF<n>` with `.GAM`, `.JNK`, `.WIZ` and
`.EFF`, in the directory the fourth line of `DKK.CFG` names. Loading it is
leg 1's first four lines with `F` for the slot.

`F` at the camp's bar is `FIX`: one press casts the cures the party has,
rests them back and goes on until nobody is hurt, eight and a half hours
from six members at one hit point.

## Leg 6: a party from Champions of Krynn

`C` at `LOAD FROM WHERE?` lists the slots in the directory the fifth line
of `DKK.CFG` names: `C:\COK\SAVE\` on Steam, and `C:\SAVE_CH\` on GOG,
whose copy ships that directory empty but for a note. With a Champions of
Krynn copy's `SAVGAM?.DAT` and `CHRDAT*` files there, or their folder given
as `--previous-saves` (`docs/hosts.md` §2c):

```
... leg 0 ... --press Down@2066 --press Down@2128 --press Return@2190
--press C@2352 --press A@2514
--press Down@2836 --press Down@2898 --press Down@2960 --press Down@3022
--press Return@3146 --press B@3300                        # SAVE CURRENT GAME
--press Down@3700 --press Return@3800                     # BEGIN ADVENTURING
```

The six members come over with their names, classes, armour and hit points,
the save is a slot of this program's own, which loads, and the story
begins as slot A's does. With no such directory the program says it cannot
find it and goes back to the menu.

## Leg 7: a new character

```
... leg 0 ... --press Return@2066 --press Down@2366
--press Return@2428 ... five, 300 apart --press N@4100
--press K@4400 --press I@4412 --press T@4424 --press Return@4500
--press E@4800 --press E@5000 --press Y@5250 --press Y@5600
```

Race, sex, class, god, alignment, the reroll declined, the name, the
figure kept, and saved.

## Leg 8: the party menu's picker and Modify

With slot A loaded and not begun, `Return@2836` is `MODIFY CHARACTER`,
where the lit row starts, and a second `Return` takes the first member.
`Up`, `Down` and `End` step the scores, the name and the hit points, `A`
raises the one lit, and `Escape` leaves and puts them back. A row down is
`VIEW CHARACTER`, with the same picker.

## Leg 9: the outpost's story, to the gate

Script 36. The party stands on each square in turn; the letters answer
what it is asked.

| what | square | keys |
|---|---|---|
| the stairs down | `8,7` | `Y` |
| the commander | `11,8` | `Y`, `C` |
| the temple | `6,9` | |
| the commander again | `11,8` | `Y`, `Y`, `P`, then `G` |
| the tower | `4,6` | `Y` |
| the wall's corners, in turn, four times | `3,6` and `3,9` | then `G`, `T` |
| the post, and a fight | `6,8` | then `N`, `E`, `N` |
| the commander, who cites entry 8 | `11,8` | |
| the gate | from `4,7` west to `0,7` | `Y` |

The way out leads to the overland at `33,13`. The other squares: the store
`5,6`, the bank `7,5`, the training hall `10,11`, the bar `5,9`, the inn
`6,4`.

## Leg 10: the first dungeon

Throtl Keep, script 51, in at `7,15` from the overland's `23,11`. The walk
there from the outpost: north from `33,13` to `34,9`, where knights are met
and `L` leaves them, west along row 11 to `31,11`, down to row 12, west to
`24,12`, and north-west to `23,11`. In it: a woman at `5,1`, an altar at
`4,2`, bodies at `7,9` and the vault at `14,13`.

## Leg 11: the overland's places

Script 17, a picture of 38 by 15 squares. Each place asks its question at
the square. The outpost and Throtl Keep were entered; the rest are read off
the overland's script.

| place | overland | script |
|---|---|---|
| Gargath outpost | `33,13` | 36, its vault 35 |
| Throtl Keep | `23,11` | 51 |
| Kalaman | `25,1` | 32 |
| Vingaard Keep | `11,9` | 33 |
| Cekos | `7,13` | 34 |
| the High Clerist's Tower | `2,8` | 48, its crypts 49 |
| the mountain cave | `5,2` | 50 |
| Cerberus' graveyard | `22,4` | 64 |
| Cerberus | `23,4` | 80, later 84 |
| Quazle | `14,4` | 66 |
| Turef | `22,13` | 67 |
| Dulcimer | `31,5` | 81 |
| Dargaard Keep | `22,3` | 96, 97, 98 |
| the beached ship, the farming village, the Father of Trees, Gluten's Maze | `29,1`, `8,6`, `17,13`, `29,10` | 83, four places on one grid |

A step on the overland can meet a band. What is met follows the wall clock,
so another `--wall` is another meeting.

## The mouse on this program

With `--mouse` (`docs/hosts.md` §14) the program finds the driver and draws
a cursor of its own; the party menu's `INITIALIZE MOUSE/JOYSTICK` turns it
off and on again. Driven, with `--click X,Y@FRAME`:

| click | what it does |
|---|---|
| a word of a bar | takes it |
| a member in the party's list | picks that member |
| a row of a list | lights it; on the lit row, takes it |
| the field, in a fight's `MOVE` | the figure goes one square toward the pointer |
| the overland, walking | one square toward the pointer |

`knights-mouse` is the fight's as a recording. Not driven by the pointer: a
walk in a town, a shop, the aim.

---

## The host reads on this program

The `.txt` beside a still is the screen's text (`docs/hosts.md` §10). The
`.scene.json` (§13) reads the grids, the overland (`travel`) and every
fight; it is `null` at the menus, in camp, in a shop or temple, at a
treasure and in the outpost's vault.
