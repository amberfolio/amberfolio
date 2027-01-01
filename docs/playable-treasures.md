# Playable: Treasures of the Savage Frontier

How to drive a player-supplied copy of Treasures of the Savage Frontier from
its titles into the game, leg by leg: the keystrokes, what the run shows,
and the traps. `docs/playable.md` is the same for Pool of Radiance and has
the method in full; `docs/playable-pools.md` is this program's nearest
relation. Nothing in this repository can run any of it (PLAN.md §6).

Legs 0 to 6 are keystrokes: the boot, the first town, a temple, a fight, a
spell, a camp with its Fix, a save and a load. Legs 7 to 9 are squares and
letters: the first town won, the keep under it, and the overland to the
second town's gate. `docs/playable-treasures-story.md` goes on from there to
the story's last screen.

---

## The method

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  ./build/<preset>/hosts/sdl/<config>/amberfolio <your-copy> GAME.EXE \
    --speed 386 --fast max --wall none --no-config \
    --press KEY@FRAME ... \
    --until <ticks> --dump run --dump-every 100
```

No `--install`: the Steam copy is recognized and laid out at `\TREASURE`, and
the GOG copy at the root (`docs/hosts.md` §2c). Sixty frames to the virtual
second, 19,886 ticks to the frame.

**The program named is not the first to run**: the host starts the copy's own
`START.BAT` (`docs/machine.md` §8), which runs the sound driver, resident, and
`CONTROL.EXE`, and that the game.

The legs are on a fresh copy of the Steam disk with its shipped slots A and B.
**Both slots, and slot A of the GOG copy, are the same party of six at the
same square**, `10,7` in Llorkh, with the story not begun. Snapshot the
directory and restore it between runs.

## The program's own controls

| screen | what it is | keys |
|---|---|---|
| the titles | five pictures, and music | `Escape` ends one |
| `PLAY DEMO` | after the titles; the demonstration starts by itself in thirty seconds | `P`, `D`. `Escape` is `PLAY` |
| the party menu | a list with a highlight over a `SELECT` bar | `Up` and `Down`, then `Return`. **A letter is a command here with `modern-controls` on**, and not without it |
| `LOAD FROM WHERE?`, `ADD FROM WHERE?` | `TREASURES GATEWAY EXIT` | `T`, `G`; then the slot's letter |
| the characters to add | a list over `ADD EXIT` | `A` adds the lit one. **`Return` takes `EXIT` the first time** |
| the start-up question | a page, a heading and a word number of the printed journal, at each run's first `BEGIN ADVENTURING` | a word and `Return`. **After three wrong ones the game goes on** |
| a page of story | `PRESS BUTTON OR ENTER TO CONTINUE` | `Return` |
| the party's bar | `MOVE AREA CAST VIEW ENCAMP SEARCH LOOK`, and without `AREA` where the overhead view is refused | the letters. `Up` and `Down` pick a member. `Escape` starts a walk |
| a walk, from `M` | the bar is `EXIT` | `Up` steps, `Left` and `Right` turn, `Down` turns round; `8 4 6 2` are the same; `E`, `Return` or `Escape` ends it |
| the overland | a picture round the party, in the walls' place | as in a town: turns and steps, no diagonals |
| the camp bar | `SAVE VIEW MAGIC REST ALTER FIX EXIT` | the letters. The program has its own `FIX` |
| camp's own bars | `CAST MEMORIZE SCRIBE DISPLAY REST EXIT`, `REST DAYS HOURS MINS ADD SUBTRACT EXIT` and `ORDER DROP SPEED ICON LEVEL EXIT` | the letters |
| a member's sheet; the items | `ITEMS SPELLS TRADE DROP LAY CURE EXIT`; `READY USE TRADE DROP HALVE JOIN EXIT` | the letters. `Escape` leaves |
| a list of spells | over `CAST NEXT EXIT` and the like | it opens on its **last** row, and the arrows go round |
| a chance meeting | `ATTACK FLEE` | the letters |
| a fight | two lines: `MOVE AIM USE CAST GUARD QUICK` over `DELAY VIEW SPEED END`, `CAST` for a member with a spell in memory, and `BANDAGE` when a member is dying | `Q` gives that member to the computer for the fight; `Escape` in a move puts the figure back |
| the aim | `NEXT PREV MANUAL TARGET CENTER EXIT` | `M` is a cursor on the arrows |
| the end of a fight | `CONTINUE BATTLE? YES NO`, when no enemy stands | `N` takes the win |
| the treasure | `VIEW TAKE POOL SHARE EXIT` | `E` leaves; with treasure left the program asks, and `N` leaves it |
| a temple; a shop | `HEAL VIEW REPAIR EXIT`; `BUY VIEW POOL APPRAISE EXIT` | the letters. A shop's list buys one and stays |
| the training hall | the party menu's list with `TRAIN CHARACTER` and `HUMAN CHANGE CLASSES` | `Up` and `Down`, `Return` |

`Home` and `End` do nothing anywhere but in a name, where they and the arrows
type digits.

## The watch list

`--watch OFF[:N]` reads the data segment, paragraph `C3E` of the image.

| offset | what |
|---|---|
| `7E24` | the game mode: 0 the party menu, 1 a temple or a shop, 2 camp, 4 the walls and the overland, 5 a fight, 6 after one |
| `A0C2`, `A0C3`, `A0C4` | the party's square (column, row) and facing: 0 north, 2 east, 4 south, 6 west; the same three on the overland |
| `BC76` | the area's script block |
| `7E10` | the far pointer to the area record: its geometry block is `+12`, and `+3F` is 1 on the overland |
| `BC87` | the move mode |
| `9E12:2` | how many of each side stand in a fight: the party's byte, then the enemies' |

The map is a far pointer at `A0B8`, in Pools of Darkness' planes.

---

## Leg 0: the boot to the party menu

```
--press Escape@600 --press Escape@662 --press Escape@724
--press Escape@786 --press Escape@848 --press Escape@910
```

The party menu is up by frame 970. **Nothing is asked on the way.**

## Leg 1: slot A, and the opening

```
... leg 0 ...
--press Down@972 --press Down@1034 --press Return@1096     # LOAD SAVED GAME
--press T@1158 --press A@1320                              # TREASURES, slot A
--press Down@1582 ... five, 62 apart --press Return@1892   # BEGIN ADVENTURING
--press Return@2254 --press Return@2316 --press Return@2378  # three empty words
--press Return@2540 ... nine, 62 apart                     # the story
```

The highlight is on `MODIFY CHARACTER` after a load, so five downs are
`BEGIN`. The party's bar is up by frame 3,098 at `10,7`, north, at midnight.
With `story-mode` on, its question is up between the third word and the first
page and takes a key of its own.

## Leg 2: the scene that cites entry 1, and a walk

```
... leg 1 ...
--press M@3220 --press Up@3342 --press Return@3504
--press Up@3626 --press Left@3703 --press Up@3750 --press Left@3827
--press Up@3874 --press Up@3951 --press Right@4028 --press Up@4075
--press Up@4152 --press Right@4229 --press Up@4276 --press Left@4353
--press Up@4400 --press Right@4477 --press Up@4524
```

A dwarf stops the party at `10,6` and gives it the map that is entry 1. The
walk ends at `6,5`. `L` at the party's bar at `10,7` is the same scene. With
`journal` on, `N` at the bar opens the log and `Return` the entry.

## Leg 3: the temple

```
... leg 1 ...
--press M@3098 --press Up@3140 --press Return@3217
--press Right@3279 --press Up@3326 --press Left@3403 --press Up@3450
--press G@3527                                             # GO ON
--press Up@3689 --press Right@3766 --press Up@3813 --press Left@3890
--press Up@3937 --press Up@4014 --press Right@4091 --press Up@4138
--press Up@4215 --press Up@4292 --press Right@4369 --press Up@4416
--press Y@4493 --press H@4755
```

The door at `11,5` is hidden, and shuts behind the party. `Y` at the temple's
question, `15,3`, and `H` lists the cures, for the member picked at the bar.
`Return` on one does it at once, and nothing for a member who has no need of
it. Three `E` are the street again.

## Leg 4: a fight, given to the computer

```
... leg 1 ...
--press M@3098 --press Up@3140 --press Return@3217
--press Up@3279 --press Left@3356 --press Up@3403 --press Left@3480
--press Up@3527 --press Up@3604 --press Right@3681 --press Up@3728
--press Up@3805 --press Right@3882 --press Up@3929 --press Right@4006
--press Up@4053 --press Left@4130 --press Up@4177 --press Up@4254
--press Left@4331 --press Up@4378 --press Up@4455 --press Right@4532
--press Up@4579 --press Left@4656 --press Up@4703 --press Up@4780
--press Return@4857 --press A@5119                         # ATTACK
--press Q@5481 ... six, 62 apart
--press N@6633 --press Return@6895 --press E@7057 --press N@7219
```

Two wounded Zhentarim at `4,3`, entry 3; `L` for `A` leaves them. The fight's
first turn is up by frame 5,480 and the six win it by 6,600. The treasure is
left.

## Leg 5: a spell in that fight

Leg 4 to frame 5,119, then:

```
--press C@5481 --press C@5743                              # the list's last row
--press E@5905                                             # the next member's turn
--press M@6067 --press Down@6189 --press T@6311            # aimed by hand
```

Sparkle is the first to move and a fireball the last row of her list. **It
takes a while to cast**: the aim comes up after the next member's turn. Thrown
so, it burns the party.

## Leg 6: camp, a save and a load

```
... leg 1 ...
--press E@3098                                             # ENCAMP
--press R@3300 --press H@3462 --press A@3564 --press R@3666  # rest an hour
--press F@4200                                             # FIX
--press S@4800 --press C@5000 --press N@5400               # slot C, stay
--press E@5600
```

With nobody hurt `FIX` does nothing. After `cheat-wound-party` one press casts
the cures the party has and rests them back, an hour and a quarter each time:
three presses are 00:00 to 03:45 with one member three points short, and a
fourth, five minutes, has all six whole. `Y` at `QUIT TO DOS` ends the run
with code 0. The files are `SAVGAMC.PTY`, `VAULTC.DAT` and up to three for
each member, `CHRDATC<n>` with `.SAV`, `.THG` and `.EFX`, in the directory the
fourth line of `TREASURE.CFG` names: `\TREASURE\SAVE`, or `\SAVE` on the GOG
copy.

A new run loads it:

```
... leg 0 ...
--press Down@972 --press Down@1034 --press Return@1096
--press T@1158 --press C@1320
--press Down@1582 ... five, 62 apart --press Return@1892
--press Return@2254 --press Return@2316 --press Return@2378
```

The question is asked again, and the party's bar is up by frame 2,500 where
the party camped.

## Llorkh

Script 16.

| square | what |
|---|---|
| `10,7`; `10,6` | where the party starts; the dwarf and his map, entry 1 |
| `11,5` | the hidden door, one way at a time: `G` |
| `15,3` | the temple of Dumathain |
| `3,9`; `12,1` | the inns |
| `1,3`, from `2,3` west | the training hall |
| `3,5`, from `3,6` north | the armoury: `Y`, then `B` |
| `4,3` | the two wounded men, entry 3 (leg 4) |
| `1,8` and `1,9`, through the door at `2,8` | the tavern: `HELP DWARVES RETREAT`, a fight the six win by themselves in 7,000 frames |
| `14,1` | a fight they win in 10,000 |
| `4,1`; `5,5`; `0,6`; `8,0` | fights that kill a party left to the computer: harpies are at `0,6`, driders at `8,0` |
| `2,15` | the boats |
| `8,10` | the keep's courtyard, and its fight |
| `9,10`, east | the stairs down |
| `0,10`, west | the town's gate: `STAY HERE LEAVE LLORKH`, refused until the keep is won |

## Leg 7: the keep

`treasures-journey` has this leg and the next two as keys, with
`cheat-kill-all` for its nine fights.

From `10,7` by the dwarf at `10,6`, `9,5` and `7,7` to the gate at `7,10`,
the fight in the courtyard, `8,10`, and the stairs at `9,10`. Down them is
Geildarr's Keep, script 17, in at `11,10`. The way through it, in turn:

| square | what |
|---|---|
| `12,8`; `12,5` | a fight each |
| `11,1`, from `13,4`, `13,2` and `11,3` | two women, one of them not what she seems: `ATTACK LEAVE CAST`. `C`, and Detect Magic or Dispel Magic from the cleric's list, tells them apart; then a fight, entry 24, and `A` takes Siulajia along, an eighth row in the party's list, entry 19 |
| `15,0`; `15,3`, from `15,1` and `14,3` | a fight each |
| `15,4` | Lord Geildarr: two fights, entries 11 and 10 |
| `11,10`, west by `12,5` | the way out |

Off that way: fights at `13,3` to `13,11`, and entry 8, a floor at `13,12`.

## Leg 8: the overland

West along row 10 to `0,10`, and `L` at the gate. The party is on the overland
at `14,4`, script 51, geometry block 57, after a page of weather, and an
ambush there asks `ATTACK FLEE`. The grid is sixteen by sixteen a sheet, and
rivers and mountains are its walls. West to `11,4`, a square north, and west
again to `7,3`, where `ENTER LOUDWATER? YES NO` comes.

## Leg 9: Loudwater's gate

Script 18, in at `15,4`, west. The town is leg 10, in
`docs/playable-treasures-story.md`, and the story from there on.

## A party from Gateway to the Savage Frontier

`G` at `LOAD FROM WHERE?` lists the slots in the directory the fifth line of
`TREASURE.CFG` names, `C:\GATEWAY\SAVE\` on both copies, and `G` at `ADD FROM
WHERE?` the characters there. A Gateway copy's save directory is reached in
three layouts, all driven with a party of three made and saved in Gateway:

- the two Steam copies side by side in one folder, as they install;
- a `GATEWAY\SAVE` folder in the GOG copy;
- the folder given as `--previous-saves` (`docs/hosts.md` §2c).

Gateway's files are read and never written. The members come over with their
names, classes and hit points; the program works out their armour class
again.

## Other screens driven

| screen | how | keys |
|---|---|---|
| a new character | the party menu's `CREATE`: race, sex, class, alignment | `Return` on each; `N` at the reroll; the name and `Return`; `E` and `Y` keep the figure; `Y` saves. The files are `NAME.PC`, `.THG` and `.EFX` |
| `MODIFY` | the party menu's row, and a member | `Up` and `Down` step the scores, the hit points and the name, `A` and `S` change one, `K` keeps and `Escape` leaves |
| `VIEW` | the same, with the picker | `Up` and `Down` step the members, `Return` opens the sheet |
| the items; a trade | a sheet's `I`; its `T` | the letters |
| the armoury | `3,5` | `B` lists the goods, `PageUp` and `PageDown` turn its pages, `A` appraises |
| the training hall | `1,3`, `Y` | `TRAIN CHARACTER`, and a member |
| a script's own wait | the tavern in Leilon, script 20 (leg 12) | none |
| the vault | Mirabar's, `11,13→11,14`; Yartar's and Neverwinter's are the same store | `P` puts the party's money in, `I` a member's things, `T` takes either out |
| a script's box in a page | the word at Triboar's `13,0`, the coins at the docks' `12,10` | typed, and `Return` |

## The mouse on this program

`--mouse` (`docs/hosts.md` §14) is all the Steam copy needs: the third line of
its `TREASURE.CFG` is `M`. GOG's is `N`, and there the party menu's
`INITIALIZE MOUSE/JOYSTICK` turns it on: `Return` on `MOUSE OFF`.

| fact | where |
|---|---|
| a driver was found | data segment `BCBA`; a joystick, `BD02` |

| click | what it does |
|---|---|
| a word of a bar | takes it |
| a row of a menu or a list | lights it; on the lit row, takes it |
| a member in the party's list | picks that member |
| the bar of a page of story | turns the page |
| the view, or the overland's paper, walking | the top steps forward, a side turns to it; the bottom of the paper turns round |
| the field, at a fight's `MOVE` | steps one square towards it, or says why not |
| the field, at `AIM`'s `MANUAL` | moves the aim one square towards it; a word of the bar takes it |
| the field, at the `AIM` bar itself | nothing |

A member in the list is picked at the party's bar and not in a walk. Driven at
the party menu, in the street, with a member's sheet, on the overland and in a
fight, and on GOG's copy at the menu. `treasures-mouse` is the street as a
recording.

## The sound

The first line of `TREASURE.CFG` is the setup program's choice of driver, and
that program copies the driver over `SND.COM`. Both copies ship choice 1.

| choice | what it is | here |
|---|---|---|
| 1 | Sound Blaster | plays: music on its AdLib half, effects as samples |
| 2 | AdLib | plays |
| 3 | Tandy 1000 EX, TX, SX, HX | plays, started as choice 1 |
| 4 | Tandy 1000 SL, TL | plays, started as choice 1 |
| 5 | the speaker | plays |
| 6 | none | silent |

Choices 3 and 4 play samples through parts of a Tandy 1000 this machine has
not got, so a copy set to one of them is started behind the Sound Blaster's
driver (`docs/hosts.md` §2c). The run is that of a copy set to choice 1, step
for step.
