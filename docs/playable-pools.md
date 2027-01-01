# Playable: Pools of Darkness

How to drive a player-supplied copy of Pools of Darkness from its titles
into the game, leg by leg: the keystrokes, what the run shows, and the
traps. `docs/playable.md` is the same for Pool of Radiance and has the
method in full; `docs/playable-secret.md` is the game before this one.
Nothing in this repository can run any of it (PLAN.md §6).

Legs 0 to 7 are keystrokes, from the opening through New Phlan and the
ruins of the old town to the overland map and a fight on it. Legs 8 to 11
are the squares of the rest of the story, to its end, and leg 13 the
places off its road. Not driven: the far ends of the places leg 13 lists.

---

## The method

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  ./build/<preset>/hosts/sdl/<config>/amberfolio <your-copy> GAME.EXE \
    --fast max --wall 2026-12-23T12:00:00 --no-config \
    --press KEY@FRAME ... \
    --until <ticks> --dump run --dump-every 100
```

No `--install`: the Steam copy is recognized and laid out at `\DARKNESS`,
and the GOG copy at the root (`docs/hosts.md` §2c). No `--speed`: this edition starts at `386`. Sixty
frames to the virtual second, 19,886 ticks to the frame.

**The program named is not the first to run.** The host is given
`GAME.EXE` and starts the copy's own `START.BAT` (`docs/machine.md` §8):
the configuration program, the sound driver, which stays resident, and
`CONTROL.EXE`, which runs `VACE.EXE` for the animated opening and then the
game. The game leaving with code `17h`, a story won, has `CONTROL.EXE`
play the closing animation, `VACE.EXE` with `FINAL.ACF`; any other code
ends the run, with that code as the run's own. The closing animation
repeats until the machine is turned off: its script stops the player
program looking at the keyboard and never starts it again, where the
opening's does (operations `0Eh` and `0Dh` of an `ACF`). Both are driven;
the closing one by a control program told to run something else that ends
with `17h`.

The legs are on a fresh copy of the Steam disk with its shipped slots A
and B. The GOG copy ships slot A alone; legs 0 and 1 drive it with `A` for
`B`. Snapshot the directory and restore it between runs.

## The program's own controls

| screen | what it is | keys |
|---|---|---|
| the opening | an animation in several parts, then the titles | `Escape` ends a part, `Space` a title |
| `PLAY DEMO` | under the titles | `P`, `D` |
| the party menu | a list with a highlight over a `SELECT` bar | `Up` and `Down`, then `Return`. **A letter is a command here with `modern-controls` on**, and not without it |
| `LOAD FROM WHERE?` | `POOLS SECRET EXIT` | `P`; then the slot's letter |
| the start-up question | a page, a heading and a word number of the printed journal | a word and `Return`. **This release takes any answer** |
| a page of story | `PRESS BUTTON OR ENTER TO CONTINUE` | `Return` |
| the adventuring bar | `MOVE AREA CAST VIEW ENCAMP SEARCH LOOK` | the letters. `M` is the move mode, whose bar is `EXIT`: `Up` steps, `Left` and `Right` turn, `Down` turns round, `E` or `Return` ends it |
| the overland map | a party on a map of the Moonsea, over `MOVE ENCAMP` | in the move mode the arrows walk; the bar comes back when something is met |
| the camp bar | `SAVE VIEW MAGIC REST ALTER FIX EXIT`; in a town, where a camp is not safe, without `REST` and `FIX` | the letters. The program has its own `FIX` |
| an encounter | `ATTACK FLEE TALK WAIT` when something is seen in the distance, `ATTACK FLEE` when it is met | the letters |
| a fight | two lines: `MOVE AIM USE GUARD QUICK` over `DELAY VIEW SPEED END`, with `TURN` for a cleric or a paladin, `CAST` for a member with a spell in memory and `BANDAGE` when a member is dying | `Q` gives that member to the computer for the fight, so a party of six takes six |
| the end of a fight | `CONTINUE BATTLE? YES NO`, when no enemy stands | `N` takes the win |
| the treasure | `ITEMS : TAKE EXIT` and the like | `E` leaves; with treasure left the program asks |

## The sound

The first line of `POOL4.CFG` is the setup program's choice of driver, and
that program copies the driver over `SND.COM`. Both copies ship choice 1. Each
was driven through legs 0 and 1 and two steps of a walk.

| choice | what it is | here |
|---|---|---|
| 1 | Sound Blaster | plays: music on its AdLib half, effects as samples |
| 2 | AdLib | plays |
| 3 | Tandy 1000 EX, TX, SX, HX | plays, started as choice 1 (`docs/hosts.md` §2c) |
| 4 | Tandy 1000 SL, TL | plays, started as choice 1 |
| 5 | the speaker | plays |
| 6 | none | silent, with no `SND.COM` |

## The watch list

`--watch OFF[:N]` reads the data segment, paragraph `9E7` of the image.

| offset | what |
|---|---|
| `880C` | the game mode: 0 the party menu, 1 a temple or a shop, 2 camp, 3 a screen with no view of the walls (the overland, a full picture), 4 adventuring, 5 a fight, 6 after one, `0A` the vault |
| `A9F3`, `A9F4`, `A9F5` | the party's square (column, row) and facing: 0 north, 2 east, 4 south, 6 west; on the overland all eight, one apart |
| `C580` | the area's script block |
| `A7CE:2` | how many of each side stand in a fight: the party's byte, then the enemies' |

The map is where Secret of the Silver Blades has it, a far pointer at
`A9EA`, in the same four planes (`docs/playable-secret.md`).

---

## Leg 0: the boot to the party menu

```
--press Escape@200 --press Escape@362 --press Space@824 --press Space@986
--press P@1548
```

Two `Escape` end the opening's animation and two `Space` the titles; `P`
is `PLAY`. The party menu is up by frame 1,800. **Nothing is asked on the
way.**

## Leg 1: slot B, through the opening, to the adventuring bar

```
... leg 0 ...
--press Down@1910 --press Down@1972 --press Return@2034    # LOAD SAVED GAME
--press P@2296 --press B@2758                              # POOLS, slot B
--press Down@3420 ... five, 62 frames apart                # BEGIN ADVENTURING
--press Return@3730                                        # the question
--press Return@4092
--press Y@4754 --press Return@5006 ... ten, 252 apart
```

The question is on the screen from the first `Return` and the second is
its answer. The party stands in New Phlan (script block 16) at `15,0`.
`Y` takes the guide's tour, which walks the party round the town by
itself and ends at `3,6`, the adventuring bar up by frame 7,000. `N`
declines it, and two `Return` later the party has the bar at `11,2`, by
frame 5,400. Slot A opens the same way, and is what the sessions load.

## Leg 2: the council

```
... leg 1 ...
--press M@7526 --press Right@7568 --press Up@7600 --press Up@7652
--press Right@7704 --press Up@7736 ... eight, 52 apart
--press Right@8152 --press Up@8184 --press Left@8236 --press Up@8268
--press Right@8320 --press Up@8352 --press Up@8404
--press Return@8456 ... five, 252 apart
--press Down@9716 --press M@9968 --press Right@10010 --press Up@10042
--press Return@10094 ... eight, 252 apart
--press Up@11960 --press Up@12122 --press Up@12284 --press Up@12446
--press Y@12608 --press Return@12770 --press Return@12872
--press Return@13094 --press Return@13196 --press Return@13298
--press Return@13430 --press Return@13562
```

The council's building (script block 23) is through `11,7`, and its
chamber at `7,7`. `Y` goes in. The scene that follows cites the journal
and puts the party back in the street at `11,7`.

## Leg 3: the old town and the story's start

```
... leg 2 ...
--press KEY@FRAME for each key of the walk below
--press Up@16082 --press Up@16294 ... sixteen, 52 apart
--press Y@17286 --press Return@17498 --press Return@17600
--press T@17702 --press E@17854 --press E@18006 --press Y@18358
--press E@18570 --press N@18922
--press Return@19134 ... seventeen, to 20964
```

The walk, 44 keys:

```
Up@13694 Up@13746 Up@13798 Up@13850 Left@14012 Up@14044 Up@14096
Left@14148 Up@14180 Up@14232 Right@14284 Up@14316 Left@14368 Up@14400
Up@14452 Up@14504 Up@14556 Left@14608 Up@14640 Up@14692 Right@14744
Up@14776 Up@14828 Left@14880 Up@14912 Up@14964 Right@15016 Up@15048
Up@15100 Up@15152 Down@15204 Up@15236 Left@15288 Up@15320 Up@15372
Up@15424 Up@15476 Left@15528 Up@15560 Up@15612 Up@15664 Up@15716
Return@15878 Return@15980
```

From `11,7` the way west is through `8,4` and `3,6` to the gate at
`0,4`, whose west side leads to the old town (geometry block 17), and
from its `15,4` straight along row 4 to the far gate at `0,4`. There the
party finds a treasure (`T`, `E`), and leaving starts the story: several
animated scenes, then the overland map, the party at `26,6`.

## Leg 4: camp, and a save

```
... leg 3 ... --press E@21116 --press S@21468 --press D@21720
--press N@22172 --press Escape@22424
```

`D` is the slot, and `N` answers `QUIT TO DOS`. The files are in the save
layer's table (`docs/hosts.md` §6). The disk with this slot is the
snapshot `pools-moonsea`.

## Leg 5: a fight

On `pools-moonsea`, leg 0 and leg 1's first three lines with `D` for the
slot, `Return@3730`, `Return@4092`, then:

```
--press M@4754 --press Right@4796 --press Right@4858 --press Down@4920
--press Down@4982 --press Down@5044 --press Left@5106 --press Left@5168
--press Left@5230 --press Up@5292 --press Up@5354 --press Up@5416
--press Right@5478
--press A@5700 --press Q@6200 ... every 150 frames to 8,900
```

The party walks back and forth beside the crater until something finds
it: `ATTACK FLEE` is up by frame 5,500. `A` attacks, each `Q` gives one
member to the computer, and `CONTINUE BATTLE?` is up by frame 10,400.
**What is met follows the wall clock**, so another `--wall` is another
encounter, on another square.

## Leg 6: spells

At camp, `Down` steps the current member; `M` is the magic bar, `CAST
MEMORIZE SCRIBE DISPLAY REST EXIT`. `M` again opens the member's grimoire
a level at a time, `N` the next: `M` at the bar takes the highlighted
spell, and the bottom line counts what each level has left. `E`, then `K`
at `SPELLS OK?`, and the rest's time is already the time they take: three
of the third level and four of the first are `00:09:15`, and `R` twice
rests it. **The members of the shipped slots have nothing memorized**, so
nobody's bar in a fight has `CAST` until this has been done.

In the fight `C` lists what is in memory; `Return` takes the
highlighted row and goes to `AIM: NEXT PREV MANUAL TARGET CENTER
EXIT`, and `N` then `T` casts it at the nearest enemy. A fireball here
burns whoever stands in it, the party included.

## Leg 7: places in the two towns

From leg 3's walk, all by the program's own move mode; each asks a
question at the door that `Y` answers.

| place | town | door |
| --- | --- | --- |
| temple of Sune | New Phlan | `3,1` |
| temples of Gond | New Phlan | `4,13` and `7,14` |
| training hall | New Phlan | `7,2`, going north |
| shops | the old town | `9,3` and `14,13` |
| inns | the old town | `2,13` and `7,14` |

The training hall is where a party is changed: its list is the party
menu's, with create, modify, train, change of class, add and remove.

## Leg 8: the story, place by place

From leg 3's overland to the end, driven once, on the wasm module, with
`automap`, `journal`, `modern-controls`, `message-pause`, `quick-steps`,
`cheat-invulnerable` and `cheat-kill-all` on from the boot. The last one
ends each fight, so nothing here says how hard one is. The keys, some
6,500 of them, are not listed; what is listed is what a walk needs, the
squares it stopped at on the way. The places come in this order. A square
is column, row; the overland's is where the party stands to be asked.

| place | script | how it is reached | squares |
|---|---|---|---|
| Taydome's Keep | 22 | overland `19,1` | in at `7,15`; `7,11`, `8,5`, `9,5` |
| the Hill Giant Steading | 21 | overland `8,2` | in at `7,15`; `7,7`, `6,4`, `13,1`; out by `15,0` |
| the Fire Giant Cave | 32 | the steading's `15,0` | in at `3,15`; `11,15`, `2,3`; out at `0,0` |
| the Dragon Aerie | 33 | overland `6,0` | in at `8,15`; `4,14`, `11,1`, `9,7`, `7,2` |
| Limbo | 18 | what ends a chapter puts the party here | `8,4` is the one who heals, trains, keeps the vault and rests |
| Thorne's Cave | 34 | from Limbo | in by `1,13`; `15,8`, `9,4`, `4,7`; back at Limbo's `0,13` |
| Zhentil Keep | 19 | overland `0,4` | in at `8,15`; stores at `5,9` and `1,12`; `15,10` to the tower |
| Manshoon's Tower | 48, 49 | the city's `15,10` | in at `0,15`; every level is on the one grid |
| the Drow Stronghold | 35, 41 | the tower | in at `0,2`; `4,5`, `3,10`, `2,7` |
| Kalistes' Temple | 69, 72 | the stronghold | in at `8,15`; `12,10`, `9,5`; ends in Limbo |
| Kalistes' lands | 83, then 80 | Limbo's `8,4` | 83 is seven small places on one grid; 80 is a travel map |
| the Testing Grounds | 81, 86 | 80's `14,7` | in at `15,7`; `9,14`, `11,11`, `7,4`, `4,12`, `7,8`, `5,15` |
| Kalistes' Parlor | 82, 84 | 80's `33,1` | in at `4,0`; `7,8`, `10,1`, `2,1`, then a second grid; `2,6` |
| the way back | 80 | the parlor's `4,0` | 80's `4,13`, to Limbo |
| the Red Tower | 70, 76, then 67, 77 | overland `5,10` | in at `4,15`; three grids, 70, 71 and 67; `0,13` |
| Moander | 52 and 51 | from Limbo | 51 is a travel map and 52 its places: the way in at 51's `12,4`, two more at `15,13` and `21,3` |
| the Heart of Moander | 53, 55 | from the place at 51's `21,3`: its `12,4` going east, or its `9,5` going south | leg 9 |
| Mulmaster | 26 | overland `31,11` | in at `0,3`; `7,4`, then the arena at `7,6` |
| the Beholder Caves | 36, 38, 42 | the arena, or overland `31,13` | leg 10 |
| Dark Phlan | 64 | the pool in the caves, by way of Limbo | in at `13,0`; leg 11 |
| Gothmenes' Palace | 65, 73, 75 | Dark Phlan's `14,4` | leg 11 |
| Phlan, after the end | 24 | the closing animation | at `0,5`; `0,4` going west leads to the overland, script 25, where most towns are a menu, script 27 |

- **Every grid wraps**: a step off one edge is a step on to the other,
  and in Moander, the caves and Dark Phlan it is the way through.
- **A script goes on in the move mode.** `EXIT` may be up with a message
  still there, and the next question is asked over it.
- **Without a boat** the overland's water turns the party back.

## Leg 9: the Heart of Moander

Script 53. Script 52's `12,4` comes in at `2,15`, its `9,5` at `13,0`. The party gathers what it makes three weapons from, and goes for
the heart with them.

| what | squares |
|---|---|
| the tools | `11,1` |
| the arrow, the horn of plenty | `4,5`, `8,0` |
| the Watcher, which flees from one chamber to the next | `0,12`, `10,10` to `10,13`, `14,6`, `9,4` to `9,7`, `7,4` to `7,7` |
| the golems that magnetise | `9,3`, by way of `8,10` and `8,9` |
| the unguent | `15,3`, from `11,3` going east |
| the shock | `13,7` |
| the last chase | `15,4`, `15,15`, `12,12`, `9,12`, `9,15`, `2,15`, then `5,12` |

`2,3`, `6,3`, `10,3`, `12,3`, `14,3`, `8,8` and `10,8` move the party
elsewhere, so a walk goes round them. Out by `2,0` going north, to the
travel map at `20,3`; its `12,4` is the place the party came in by, whose
`7,10` going north is Limbo. What is won at `5,12` is
asked for at the end of leg 10, so this place comes first.

## Leg 10: the Beholder Caves

Script 36, from the arena at `0,0`: `5,6` to `5,8`, `5,10`, `1,14`,
`4,15`, south over the edge to `11,3` and `11,5`, then the labyrinth,
which is left by `12,8` going north for `14,9`. The master of the caves
is met at `12,13`, and `11,13` going west leads to `7,13`. At `8,11`
script 38 takes over. At `2,11`, going east, a passage is shut without
what leg 9 won, and is tried twice with it; `4,12` going east is the pool
to Limbo.

## Leg 11: Dark Phlan, the palace and the end

Script 64: `13,0`, `11,2`, then `0,4` going west to `15,4` and `14,4`.
The wall there asks how many times the horn is blown: once for each
member. The palace is script 65, in at `0,0`. At `3,0` `L` finds the door
to the east; `8,7` is a fight, after which script 73 runs, and `9,8` going
south is the pool. Then the party walks about until the hours run out.
Script 75 is the rest: two fights, an offer to refuse and the last fight.
The closing animation plays, and the game goes on in Phlan.

## Leg 12: the screens a store and a scroll have

| screen | where it was driven | keys |
|---|---|---|
| buying | Zhentil Keep's `5,9` | `B`, `N` for the second page, the arrows to the row, `B` again. `P` first pools the money, `S` shares it |
| leaving with money pooled | the same | `E` asks; `Y` goes back to the bar |
| `APPRAISE` | the same, with gems from a treasure | `A`, `G` or `J`, then `S` sells the one valued and `K` keeps it. Jewelry's word goes from the bar with the last piece |
| scribing | at camp, a mage scroll handed over with `VIEW`, `ITEMS`, `TRADE` | `M`, `S`, a row, `S`. The two refusals were met, a spell known and one out of reach; no spell was scribed |
| a bow | a fight on the overland, the bow and its arrows made ready | `A`, `N` to an enemy, `T` |
| raising the dead | Limbo's `8,4` | the member, `HEAL`, then the row |

## Leg 13: places off the story's road

From the overland, by its own question at the square.

| place | script | overland | squares |
|---|---|---|---|
| Myth Drannor | 66 | `0,13` | in at `15,4`; `13,6`, `10,7`, `8,4`, `4,6`, `14,1`, `15,9`. The menu there (`DETECT MAGIC`, `APPROACH`, `CHARGE`, `LEAVE`) takes `A` |
| the Temple of Tyr | 50 | `20,5` | in at `3,7`; `P` at `3,5` leads to a fight at `11,1`; `9,4`, `15,2` |
| the cave system | 37 | `27,2` | in at `0,8`; `2,5`, where a seventh joins; every room but the far east's, which wants what the others hold |
| the Drow Slave Pits | 68, 71 | from Kalistes' temple | west from the temple's `0,0`, `Y`: in at `15,1`; `9,3`, `7,13`, where `A` has a seventh join; east past `12,13` the script is 71 |
| Dave's Challenge | 39, 40 | from Phlan, after the story's end | the harbour's `13,0`: `C`, a camp to leave with `E`, `Y`; `7,5`, `7,2`, `4,2`, `2,1`; east out of `8,6` the script is 40, on the same grid: `10,6`, `10,4`, `10,2`, `12,6` |
| the small places | 20 | `9,3`, `3,9`, `1,2`, `23,12`, `20,2`, `14,2`, `30,12`, `12,3` | the farmyard, the huts, the keep, the wayhouse, the farmhouse, the stockade, the village, the crossroads |

## The mouse on this program

The program has a mouse of its own and calls the same seven functions of
the driver Secret of the Silver Blades does, so `--mouse` (`docs/hosts.md`
§14) is all it needs. Its party menu's `INITIALIZE MOUSE/JOYSTICK` turns
it off and on again.

| fact | where |
|---|---|
| a driver was found | DGROUP `C5C4` |
| the driver's position and buttons | image `0x6E42` |
| where a button becomes a key | the key read, image `0x67E8`: left is `Return`, right is `Escape`, and `C5C5` says the key came from the mouse, for the caller to look under the pointer |

Driven, with `--mouse` and `--click X,Y@FRAME`:

| click | what it does |
|---|---|
| a word of a bar, either of a fight's two rows included | takes it |
| a row of a menu or a list | lights it; on the lit row, takes it |
| a member in the party's list | picks that member |
| the text box, or the bar, of a page of story | turns the page. The picture and the party's list do not |
| the view, walking | the middle or the top steps forward, a side turns to it |
| the field, in a fight's `MOVE` or `AIM`'s `MANUAL` | the figure, or the aim, goes one square toward the pointer |
| the overland, walking | one square toward the pointer |

Driven in the street, the camp with a member's sheet and items, a temple,
the overland and a fight; not in a shop. `pools-mouse` is the fight as a
recording.

---

## The host reads on this program

The `.txt` beside a still is the screen's text (`docs/hosts.md` §10). The
`.scene.json` (§13) reads the two towns, the overland (`travel`) and
every fight; it is `null` at the menus, in camp, in a shop or temple and
at a treasure, and in a town that is a menu (script 27).
