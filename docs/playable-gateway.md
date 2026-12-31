# Playable: Gateway to the Savage Frontier

How to drive a player-supplied copy of Gateway to the Savage Frontier from
its titles into the game, leg by leg: the keystrokes, what the run shows,
and the traps. `docs/playable.md` is the same for Pool of Radiance and has
the method in full; `docs/playable-champions.md` is the nearest engine.
Nothing in this repository can run any of it (PLAN.md §6).

Legs 0 to 4 are keystrokes: the opening, the first town, the first fight,
the way out of the gate, a camp with its Fix, a save and a load. Legs 5 to 7
are the overland, a second town and the first dungeon, as squares and words:
they were played by hand, not from a script. The rest of the story, to its
last page, is `docs/playable-gateway-story.md`.

---

## The method

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  ./build/<preset>/hosts/sdl/<config>/amberfolio <your-copy> GAME.EXE \
    --speed 386 --fast max --wall none --no-config \
    --press KEY@FRAME ... \
    --until <ticks> --dump run --dump-every 50
```

No `--install`: the Steam copy is recognized and laid out at `\GATEWAY`, and
the GOG copy at the root (`docs/hosts.md` §2c). The host reads the program's
argument out of the copy's `GO.BAT`.
Sixty frames to the virtual second, 19,886 ticks to the frame.

The legs are on a fresh copy of the Steam disk. It has thirteen ready
characters and no saved game, and a new party is at the first fight by
frame 4,200, so nothing here starts from a save. The GOG copy has no
character: there the party menu's `CREATE` comes first (*Other screens
driven*). Snapshot the directory and restore it between runs.

## The program's own controls

| screen | what it is | keys |
|---|---|---|
| the titles | pictures, and a tune on an AdLib card | `Escape` ends each |
| `PLAY DEMO` | under the titles | `P`, `D`. **`PLAY` after a demonstration asks a word of the printed journal**, and three wrong ones end the program |
| the party menu | a list with a highlight over a `SELECT` bar | `Up` and `Down`, then `Return`. **A letter is a command here with `modern-controls` on**, and not without it |
| a page of story | `PRESS ENTER TO CONTINUE.` | `Return` |
| the party's bar | `MOVE AREA CAST VIEW ENCAMP SEARCH LOOK` | the letters, or `Left`, `Right` and `Return`; `Up` and `Down` pick a member |
| a walk, from `MOVE` | `MOVE (USE ARROW KEYS):EXIT` | `Up` steps, `Left` and `Right` turn, `Down` turns round; `Return`, `E`, `Escape` or `0` ends it |
| the overland | the party on a sheet, over `MOVE CAST VIEW ENCAMP SEARCH LOOK` | as in a town: turns and steps, no diagonals |
| the camp bar | `SAVE VIEW MAGIC REST ALTER FIX EXIT` | the letters. The program has its own `FIX` |
| a fight | two rows of words, `MOVE VIEW AIM USE ...` | the letters, or the arrows over both rows. `Q` gives that turn and the rest of the fight to the computer; in a move `Home`, `PageUp`, `End`, `PageDown` go diagonally and `Escape` puts the fighter back |
| the end of a fight | `CONTINUE BATTLE:YES NO`, when no enemy stands | `N` takes the win |
| the treasure | `VIEW TAKE POOL SHARE EXIT` | `E` leaves; with treasure left the program asks, and `N` leaves it |
| a locked door | `LOCKED. BASH PICK EXIT` | each is tried once, and the word is gone from the bar after it |

`8 2 4 6` are the arrows everywhere. `Escape` leaves a camp, a sheet, a list
and a picker, and does nothing at a question. Nothing answers `Home` and
`End` outside a fight.

## The watch list

`--watch OFF[:N]` reads the data segment, paragraph `4C7` of the image.

| offset | what |
|---|---|
| `5D8A` | the game mode: 0 the party menu, 2 camp, 3 the walls and the overland, 4 a fight |
| `8500`, `8501`, `8502` | the party's square (column, row) and facing: 0 north, 2 east, 4 south, 6 west; the same three on the overland |
| `9E86` | the area's script block: 1 Yartar, 2 the Kraken hideout, 5 Everlund, 21 the overland |
| `6B4E` | the disk its files are on, 2 to 6 |
| `5D68` | the far pointer to the area record. Its word `+1CC` is 1 where there are walls and 0 on the overland, whose sheet, 21 to 26, is at `+248` |
| `824C:2` | how many of each side stand in a fight: the party's byte, then the enemies' |

The map is a far pointer at `84F6`, in Curse of the Azure Bonds' four planes.

---

## Leg 0: the boot to the party menu

```
--press Escape@300 --press Escape@362 --press Escape@424
--press Escape@786 --press P@1148
```

The party menu is up by frame 1,200. **Nothing is asked on the way**, and
nothing is asked at a load.

## Leg 1: six of the ready characters, and the opening

```
... leg 0 ...
--press Down@1410 --press Return@1472                      # ADD A CHARACTER
--press Return@1594 --press Down@1656                      # the first, ADD
--press Return@1718 --press Down@1780 --press Return@1842
--press Down@1904 --press Return@1966 --press Down@2028
--press Return@2090 --press Down@2152 --press Return@2214
--press Escape@2336
--press Down@2498 ... six, 62 apart --press Return@2870    # BEGIN ADVENTURING
--press Return@3132 --press Return@3294 --press Return@3456
```

Three pages of story, the last citing journal entry 5, and the party's bar
is up by frame 3,500 at `1,10` in an inn in Yartar, north, seven in the
morning. With `story-mode` on, its question is up after `BEGIN` and takes a
key of its own before the first page.

## Leg 2: the street, and the first fight

```
... leg 1 ...
--press M@3618
--press Left@3650 --press Up@3682 --press Right@3714 --press Up@3746
--press Right@3778 --press Up@3810 --press Left@3842 --press Up@3874
--press Right@3906 --press Up@3938 --press Right@3970
--press Up@4002 ... four, 32 apart
--press Y@4130                                             # help him
--press Q@4592 ... six, 262 apart
--press N@7164 --press Return@7526 --press Return@7788
--press E@8050 --press N@8312 --press Return@8674
--press N@8936 --press Return@9198
```

Out of the inn's door and down the street to `2,12`. Thugs hold a man up
there, at `4,0`, at `11,2` or at `11,12`, whichever the party comes to first,
and **the guards let nobody out of the city before that fight**. The fight's
bar is up by frame 4,250; `Q` for each of the six, and the win is taken at
`CONTINUE BATTLE`. The treasure is left, and the man's offer to come along
declined; `Y` there makes him a seventh member and is the way into the story
(leg 5).

## Leg 3: the west gate, and the overland

```
... leg 2 ...
--press Down@9862 --press Up@9894 ... four, 32 apart
--press Left@10022 --press Up@10054 --press Up@10086 --press Up@10118
--press Return@10280 --press Return@10542
--press M@10704 --press Up@10806 --press Up@10928
--press Left@11050 --press Up@11152 --press Up@11274
--press Right@11396 --press Up@11498 ... five
--press Right@12088 --press Up@12190 --press Up@12302
```

The gate is at `0,7` and `0,8`, and the party comes out beside the city at
`4,12` on sheet 22, the second from the west. At its west edge, near frame
11,750, the next sheet is loaded, and the leg ends at `13,12` on that. **A step
on the overland is twelve hours and a minute**; a step in a town is a minute.
Bands attack with `ATTACK FLEE`, and fleeing often fails.

## Leg 4: camp, its Fix, a save and a load

```
... leg 1 ...
--press E@3618                                             # ENCAMP
--press M@4166 --press M@4592 --press Down@4734
--press Return@4826 --press Escape@4948                    # a spell
--press Return@5090 --press Y@5232 --press E@5374
--press R@6368 --press H@6510 --press A@6612 --press A@6714
--press R@6816                                             # rest
--press F@7278                                             # FIX
--press S@7640 --press B@7762 --press N@8024               # slot B, stay
--press Escape@8146
```

With nobody hurt `FIX` says so. After `cheat-wound-party` it is 07:00 to
14:35 and all six whole. `Y` at `QUIT TO DOS` ends the program with code 0,
and **`Escape` at the slots leads to that question too**. The files of a save
are in the save layer's table (`docs/hosts.md` §6), under `\GATEWAY\SAVE`, or
`\SAVE` on the GOG copy; money left in a vault is a file more.

```
... leg 0 ...
--press Down@1410 --press Down@1472 --press Return@1534    # LOAD SAVED GAME
--press B@1700
--press Down@2100 ... five, 62 apart --press Return@2410
```

The party's bar is up by frame 2,500 where the party camped, with no story in
between.

## Yartar

| square | place |
|---|---|
| `1,8`; `1,6` | the inn's sign; the tavern |
| `3,6`; `7,13` | the armoury; a shop of unusual things |
| `3,9` | the training hall |
| `9,5`, from `9,6` | the vault, a file a slot |
| `9,10` | the temple, over the bridge at `7,7`, entry 2 |
| `10,7` | the waterbaron, entry 9 |
| `4,1`; `7,0` | the fish market, entry 4; the boat repairer, entry 3 |
| `13,2` | the festhall |
| `13,13` | the rescued man's house |
| `9,3` | the boats: 25 gold leaves the city by water |
| `0,7`, `0,8`; `11,0`; `15,5`; `8,15` | the gates: west, north, east, south |

## Leg 5: the mission

`Y` at the man's offer at the end of leg 2. The party is taken before the
city's guard, entries 24 and 25, and asked to go to Nesme; `Y`, and `Y` again
to the man, who joins. It stands at `14,13` in the move mode. The status line
still prints `2,12` through that scene: the squares it moved over are the
script's, and the panel stands on the stored one.

## Leg 6: the overland's places

The six sheets are 16 by 16 squares: 21 to 24 from west to east, 25 under the
last twelve columns of 22 and the first four of 23, 26 under the rest of 23
and the first four of 24. Each place asks at the step onto its square, and `Y`
goes in; the party stands beside it until then.

| place | sheet and square | script | in at |
|---|---|---|---|
| Yartar | 22, `5,12` | 1 | the gate on the side it came from: `15,5` from the east |
| Nesme | 22, `9,4` | 3 | |
| Everlund | 23, `6,5` | 5 | `8,15`, north |
| Silverymoon | 23, `7,2` | 4 | |
| Sundabar | 23, `15,4`, from `0,4` of 24 | 19 | |
| Neverwinter | 21, `4,10` | 6 | |
| Port Llast | 21, `2,7` | 7 | |
| Luskan | 21, `1,1` | 8 | |
| Secomber | 25, `12,14` | 14 | `0,13`, or `15,14` from the east |
| Loudwater | 26, `5,10` | 15 | `0,9`, or `15,9` from the east |
| Llorkh | 26, `14,11` | 16 | `0,10` |
| the Star Mounts | 26, `2,2` | 18 | `15,2`, after the event going N on `2,3` |
| Ascore | 24, `13,1`, by day | 20 | `0,7` |

Tuern, Gundarlun, Utheraal and Trisk are reached by sea only. A sheet's step
byte says what may be walked on: `0x0A` is deep river, for a boat; `0x0C` a
crossing; `0x0F` is waded.

Everlund's gate is at `8,15`. The prisoner the story wants is under the
stable at `0,6`: owlbears at `0,7`, a ramp behind the hidden door at `0,9`,
gnolls about `0,13`, a man with more owlbears at `1,13`, and the room at `5,13`.
Freed, entry 29, he gives a ring.

## Leg 7: the first dungeon

With the prisoner free the gates of Yartar let the party in and, once, not out
again: `15,5`, east, is where it was tried. It is taken to the Kraken hideout,
script 2, entry 22, at `13,15`, north.

| square | what |
|---|---|
| `11,15` | a locked door west, and a grating over it: `Y`, then a member, who may fall |
| `9,15`; `7,14` | the library, unlocked by that; scrolls |
| `10,12` | lizardmen |
| `7,8`, `13,9` | windows on a tank |
| `7,2`, `13,2`; `9,0`, `11,0` | storerooms; map rooms |
| `12,4`, west; `10,3` | a locked door to the captain's room; its other door, guarded |
| `10,4` | the captain and his spies, entry 53, and after them a place to rest |

A step onto `10,4` again asks about the stairs: `Y`, a fight in the tank, and
the party is in Yartar at `13,2`, west, by the festhall.

Legs 5 to 7 had `automap`, `explored`, `modern-controls`,
`cheat-invulnerable` and `cheat-kill-all` on, and `--wall none`; no variable
of a script was set and the party was stood nowhere by hand. The
invulnerability is from damage only: a basilisk's look still turns a member
to stone. Trolls get up again, so a pull in their fight may take a second.

## Other screens driven

| screen | how | keys |
|---|---|---|
| a new character | the party menu's `CREATE`: race, gender, class, alignment | `Return` on each; `N` at the reroll; the name and `Return`; `E` and `Y` keep the figure; `Y` saves. The name line takes letters and digits, and `Escape` accepts what is typed |
| `MODIFY` | the party menu's row for it | `Up` and `Down` step the scores and the name, `A` and `S` change a score, `Escape` leaves. A fighter's strength goes on past 18 by the percentage |
| the aim | `A` in a fight | `N`, `P` step the targets, `M` is a cursor on the arrows, `C` centres, `Escape` leaves. A step into a friend asks `ATTACK ALLY` |
| the temple | `9,10` | `H` lists the cures; `Return` on one asks |
| a shop | `3,6` | `B` lists the goods, `PageUp` and `PageDown` turn its pages |
| the demonstration | `D` under the titles | runs by itself, and any `PLAY` after it asks its question |

## The mouse

`--mouse` puts one in, and the program draws its pointer. A click on a row
of the party menu lights it, and a second or one on `SELECT` takes it; on a
bar's word it takes the word; on a page of story it goes on; on a name of the
roster it picks that member. On a walk a click at the left or the right of
the view turns the party and one at its top steps.

## The copies

`GAME.EXE` and `GAME.OVR` are one pair of files in both stores, so every
offset and every frame of a key is the same. The Steam copy's `GAME.CFG`
names a mouse and the GOG copy's does not. On the GOG copy a character was
made and added, and legs 1, 2 and 4 driven with it alone, the save loaded by a
new run, and entries 2 to 6, 9, 21, 24 and 25 read from the store its own
journal makes.
