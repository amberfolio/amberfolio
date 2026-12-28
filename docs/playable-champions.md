# Playable: Champions of Krynn

How to drive a player-supplied copy of Champions of Krynn from its titles
into the game, leg by leg: the keystrokes, what the run shows, and the
traps. `docs/playable.md` is the same for Pool of Radiance and has the
method in full; `docs/playable-pools.md` is the game before this one here.
Nothing in this repository can run any of it (PLAN.md §6).

Legs 0 to 6 are keystrokes, from the opening through the first fight to a
town and to the first dungeon's gate, and a camp with its Fix, a save and a
load. Leg 7 is the overland's places. Not driven: the story past the first
visit to each place there.

---

## The method

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  ./build/<preset>/hosts/sdl/<config>/amberfolio <your-copy> START.EXE \
    --speed 386 --fast max --wall none --no-config \
    --press KEY@FRAME ... \
    --until <ticks> --dump run --dump-every 100
```

No `--install`: the Steam copy is recognized and laid out at `\COK`, and
the GOG copy at the root (`docs/hosts.md` §2c). `--speed 386` has to be
said: this edition starts at `xt`, where the titles alone take two minutes.
Sixty frames to the virtual second, 19,886 ticks to the frame.

The legs are on a fresh copy of the Steam disk with its shipped slots A
and B. The GOG copy ships slot A alone; legs 0 to 4 and the save and load of
leg 6 drive it as they stand. Snapshot the directory and restore it between runs.

## The program's own controls

| screen | what it is | keys |
|---|---|---|
| the titles | four pictures | `Space` ends them |
| `PLAY DEMO` | under the titles | `P`, `D` |
| the party menu | a list with a highlight over a `SELECT` bar | `Up` and `Down`, then `Return`. **A letter is not a command here** |
| a page of story | `PRESS <ENTER>/<RETURN> TO CONTINUE` | `Return` |
| the outpost | two bars: `INN HALL COMMANDANT ARMOURY NEXT LEAVE` and `VAULT TEMPLE BAR PREV LEAVE` | the letters |
| the overland | a party on a map, over `MOVE ENCAMP` | in the move mode the arrows, `Home`, `End`, `PageUp` and `PageDown` walk in eight directions; `E` or `Return` ends it |
| the adventuring bar | `MOVE AREA CAST VIEW ENCAMP SEARCH LOOK` | the letters. `M` is the move mode, whose bar is `EXIT`: `Up` steps, `Left` and `Right` turn, `Down` turns round, `E` or `Return` ends it |
| the camp bar | `SAVE VIEW MAGIC REST ALTER FIX EXIT` | the letters. The program has its own `FIX` |
| a fight | one line: `MOVE VIEW AIM USE DONE`, with `CAST` for a member with a spell in memory and `YELL` for a kender | `D` is `GUARD DELAY QUIT AUTO SPEED EXIT`, where `A` gives that member to the computer **for this fight and the ones after it**, and `Q` ends the turn |
| the end of a fight | `CONTINUE BATTLE:YES NO`, when no enemy stands | `N` takes the win |
| the treasure | `VIEW TAKE POOL SHARE EXIT` | `E` leaves; with treasure left the program asks, and `N` leaves it |

`8 2 4 6` are the arrows everywhere. `Escape` leaves a camp, a sheet, a
list and a picker, puts a fighter back where his move began, and does
nothing at a bar, at a question or on a walk.

## The watch list

`--watch OFF[:N]` reads the data segment, paragraph `BC6` of the image.

| offset | what |
|---|---|
| `4B49` | the game mode: 0 the party menu, 2 camp, 3 a screen with no view of the walls (the overland, a full picture), 4 adventuring, 5 a fight |
| `6D85`, `6D86`, `6D87` | the party's square (column, row) and facing: 0 north, 2 east, 4 south, 6 west; on the overland the square is two words of the area record, `+186` and `+188` |
| `8846` | the area's script block |
| `5782` | the disk its files are on, 1 to 3 |
| `4B28` | the far pointer to the area record |
| `6B2C:2` | how many of each side stand in a fight: the party's byte, then the enemies' |

The map is where Curse of the Azure Bonds has it, a far pointer at `6D7C`,
in the same four planes.

---

## Leg 0: the boot to the party menu

```
--press Space@900 --press P@1162
```

`Space` ends the titles and `P` is `PLAY`. The party menu is up by frame
1,500. **Nothing is asked on the way.**

## Leg 1: slot A, through the opening, to the outpost

```
--press Space@900 --press P@1162
--press Down@2248 --press Down@2310 --press Return@2372    # LOAD SAVED GAME
--press A@2734                                             # slot A
--press Down@3296 ... five, 62 frames apart                # BEGIN ADVENTURING
--press Return@3606
--press Return@4428 --press Return@4590 --press Return@4782
--press Return@4884 --press Return@5016 --press Return@5178
--press Return@5280
```

Seven pages of story, the last citing journal entry 51, and the outpost's
first bar is up by frame 5,350, the party at `7,13`. Slot B opens the same
way, with a party of its own.

## Leg 2: the overland, and the caravan's fight

```
... leg 1 ...
--press N@5482 --press L@5604 --press N@5866               # leave, no camp
--press M@6128 --press Right@6250 --press Down@6392
--press Return@6594
--press D@6800 --press A@6900 ... six pairs, 300 apart
```

`N` answers the outpost's question on the way out. The overland is script
16; the outpost is at `1,3`, and the caravan is met at `2,3` or beside it.
The fight's bar is up by frame 6,700. Each `D`, `A` gives one member to the
computer, and `CONTINUE BATTLE:` is up by frame 9,300.

## Leg 3: after it

```
... leg 2 ...
--press N@9400 --press Return@9552 --press E@9614 --press N@9696
--press Return@9938 --press Return@10100 --press N@10322
--press Return@10544
```

The treasure is left, two pages and a question follow (`N` declines), and
the party has the overland back in the move mode, by frame 10,600.

## Leg 4: a town

```
... leg 3 ...
--press PageDown@10646 ... four, 52 apart
--press Right@10854 ... six, 52 apart
--press Y@11290
```

Jelek, at the overland's `12,7`. The party is inside its gate at `2,15`,
going north, in the move mode, by frame 11,400. North of it at `2,13` is an
inn's sign, and `E` there gives the party's bar. Bands of enemies wait in
the streets east of the gate; the lane north to `2,12` is quiet.

## Leg 5: the first dungeon's gate

```
... leg 3 ...
--press Up@10646 --press Up@10768 --press Y@10890
--press A@11312
```

Throtl, at the overland's `2,1`: the party comes to `7,15` and is told to
leave. `A` attacks. **The members given to the computer in leg 2 still
are**, so no key is needed in this fight; without a cheat it is a long one,
not over by frame 17,000. With `cheat-invulnerable` and `cheat-kill-all`
on and the second pulled at 6912 and 11776:

```
--press N@13400 --press Return@13552 --press E@13614 --press N@13696
```

and the party stands in Throtl at `7,15` in the move mode by frame 13,800.

## Leg 6: camp, its Fix, a save and a load

```
... leg 1 ... --press N@5482 --press L@5604 --press N@5866
--press E@6128                                             # ENCAMP
--press F@6400                                             # FIX
--press S@6800 --press D@7000 --press N@7400               # slot D, stay
--press E@7600
```

One `FIX` is five hours, the cures the party has and the rest that gives
them back; a party badly hurt takes several. `Y` at `QUIT TO DOS` ends the
program with code 0. The files of a save are in the save layer's table
(`docs/hosts.md` §6). Loading it is leg 1's first three lines with `D` for
the slot, five `Down` and `Return`, and the party is where it camped with no
story in between.

## Leg 7: the overland's places

Each asks its question at the square; `Y` goes in.

| place | overland | script | in at |
|---|---|---|---|
| the outpost | `1,3` | 17 | a menu |
| Throtl | `2,1` | 32, its temple 33, its catacombs 34 | `7,15`, north |
| the second outpost | `13,5` | 17 | a menu |
| Gargath | `14,3` | 48, the keep 49 | `8,15`, north, at a gate with a menu |
| Jelek | `12,7` | 50 | `2,15`, north |
| Neraka | `17,8` | 64, the prison 66 | `0,0`, east |
| the tomb of Sir Dargaard | `11,3` | 67 | not entered |
| the southern outpost | `15,11` | 17; script 68 is a grid of it for later in the story | a menu |
| Sanction | `10,13` | 80, two temples 81 and 82 | `10,0`, south, citing entry 69 |
| the ogre base | `16,3` | 99 | not entered |
| Kernen | `31,3` | 97, its keep 98 | not entered |

All of them were walked to from leg 3. A step on a grid is a minute of
game time.

## Other screens driven

| screen | how | keys |
|---|---|---|
| a new character | the party menu's `CREATE`: race, gender, class, god, alignment | `Return` on each; `N` at the reroll; the name and `Return`; `E` and `Y` keep the figure; `Y` saves |
| `MODIFY` | the party menu's third row | `Return` on the member; the arrows step the scores, the name and the hit points; `K` keeps, `E` or `Escape` leaves |
| the outpost's temple | its second bar's `T` | `H` lists ten cures; `Return` on one asks |
| the outpost's shop | its first bar's `A` | `B` lists the goods |
| the aim | a fight's `A` | `N` and `P` step the targets, `T` shoots at one in range, `M` is a cursor on the arrows; `Escape` goes back a bar |

## The mouse on this program

With `--mouse` the program finds the driver and draws a cursor of its own.
The left button is `Return` on what it is over: a row of a list lights at
one click and is taken by a click on `SELECT`; a word of a bar is taken at
once; a click on a page of story's bar goes on; a name in the roster picks that
member; on a walk or in a fighter's move a click beside the party steps that
way. `champions-mouse` is a run of it from the party menu to a sheet opened
in the caravan's fight, by the pointer alone.
