# Playable: Death Knights of Krynn

How to drive a player-supplied copy of Death Knights of Krynn from its
titles into the game, leg by leg: the keystrokes, what the run shows, and
the traps. `docs/playable.md` is the same for Pool of Radiance and has the
method in full; `docs/playable-pools.md` is this program's nearest
relation. Nothing in this repository can run any of it (PLAN.md §6).

Legs 0 to 8 are keystrokes, from the opening through its fight to the
outpost, the scene that cites the journal, the overland map, a fight met
there, a camp and a save. Legs 9 to 24 are squares: the outpost's story to
the way out, the first dungeon, the overland's places, and the story through
each of them to its last screen and the free play after it.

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
`knights-outpost`: the two saves legs 1 and 9 end with. The sessions of the
story's end load slot H of `knights-dargaard`, saved at `13,2` of leg 23's
floor.

## The program's own controls

| screen | what it is | keys |
|---|---|---|
| the titles | four pictures and the credits | `Return` ends one |
| `PLAY DEMO` | under the credits, when the tune is over or a key is pressed | `P`, `D` |
| the party menu | a list with a highlight over a `SELECT` bar | `Up` and `Down`, then `Return`. **A letter is a command here with `modern-controls` on**, and not without it |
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
`24,12`, and north-west to `23,11`. In it, in turn: bodies that rise at
`7,9`, a woman at `5,1` who comes along, the altar at `4,2` and the fight
that ends the place, and the vault at `14,13` with its treasure. The way
out is the way in.

## Leg 11: the overland's places

Script 17, a picture of 38 by 15 squares. Each place asks its question at
the square, and all of them were entered. `N` there leaves the party on the
square, and the place asks again once it has stepped off and back.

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
| the Kuo-toa ship | any square of the river, once (leg 21) | 65 |
| Dave's Challenge | `0,0`, after the story's end (leg 24) | 99 |

The mountains and the sea are no way through. Row 0 of the picture is
another row once the story is over, and its west end is then open.

A step on the overland can meet a band. What is met follows the wall clock,
so another `--wall` is another meeting. One band offers to train: `Y` puts up
the party menu as a training hall, and `BEGIN ADVENTURING` goes on.

## Legs 12 to 24: the story, to its last screen

From the end of leg 10, in the order they were played. The runs had
`automap`, `journal`, `modern-controls` and `message-pause` on throughout,
`font-sans` in the High Clerist's Tower and its crypts, and `font-chisel`
in Vingaard Keep, on the overland and in Cerberus' graveyard. A square is
the status line's. Most fights were ended by `cheat-kill-all` under
`cheat-invulnerable`; legs 15 to 17 say which were not.

A place's script asks with a bar, and the letter in the tables is its
answer. Each place's way out to the overland is its way in unless a line
says otherwise.

| leg | place | in at | what ends it |
|---|---|---|---|
| 12 | Kalaman, 32 | `6,15` | the clerk's words and the merchant's escape |
| 13 | Vingaard Keep, 33 | `0,0` | a man behind the red doors, entry 66 |
| 14 | the High Clerist's Tower, 48, and its crypts, 49 | `0,1` | the crypts' last fight, `6,15` |
| 15 | the mountain cave, 50 | `15,8` | the death dragon's lair, `11,8` |
| 16 | Vingaard again, then Kalaman again | | an earring, `12,14`; entries 46, 25, 32 and 36 |
| 17 | Cekos, 34, and Turef, 67 | `7,15`; `10,0` | the daughter returned; the village freed |
| 18 | Quazle, 66, and Cerberus' graveyard, 64 | `0,14`; `8,15` | the wizard at `0,1`; the four wards |
| 19 | Cerberus, 80 and 84 | `7,15` | the town hall, `7,4` |
| 20 | Dulcimer, 81, and the Voice Wood, 82 | `7,15`; `0,8` | the Rod, `12,7` |
| 21 | the shared grid's four, 83, and the Kuo-toa ship, 65 | below | |
| 22 | Dargaard Keep, 96 and 97 | `8,15` | the prisoners and the body, `14,2` and `14,13` |
| 23 | Dargaard's top floor, 98 | `8,14` | Lord Soth, `12,6`, and the last screen |
| 24 | Dave's Challenge, 99 | `7,15` | the altar, `7,1` |

**12, Kalaman.** The way in cites entry 44 and is met by an escort to the
commander at `15,3`, entries 10 and 19. The bazaar is hung with cloth that
asks `CUT THROUGH?` at a face the panel draws a wall; its middle is `6,6`,
the pavilion `6,3`, and what is met there turns on the hour, 14 and after
being its night. The inn's rooms round `2,14` are the only rest in the
town. The clerk at `4,14` cites entry 58 after the pavilion. The training
hall is `13,8`: every member of the slot's party gained a level there, and
the casters picked their spells off the hall's own list. The temple,
`11,15`, appraises gems and jewelry.

**13, Vingaard Keep.** The status line prints no square here, and the panel
stands on the stored one. The temple is `2,5`, the halls `10,4` and `0,9`.
A rest at the inn, `15,2`, is entry 7; the merchant at `8,14` is entry 12;
then the red doors, from the candle shop at `4,10` by `5,14` to `12,11`,
are entry 66.

**14, the tower.** The stairs from the council's floor lead down to the
crypts. Entry 49 is cited in the tower. In the crypts the fights are on the
only way through, `1,0` to `6,15`.

**15, the mountain cave.** Two halves, a cave east and a building west; a
rope bridge at `12,6` and `12,4` joins them. The fight at `1,8` was won with
no cheat, and the one at `3,10` lost: the program goes back to its party
menu. Won with the cheat, the way leads by the courtyard, `6,8`, to
`11,8`.

**16, the two towns again.** In Vingaard the tenth red door is `11,15`, an
ambush, and `12,14` has the earring. With it Kalaman's commander's house,
`15,3`, plays its scenes, and the captive is at `0,11`. The gang at
`15,8` was fought and won with no cheat.

**17, Cekos and Turef.** Cekos has a floor under it by the stairs in the
house at `4,7`; entries 33, 59 and 28 are talk. In Turef the ambush is
round `8,8`, the tavern `7,10`, where `WANDER` leads by a trapdoor to
`6,9`; the locked rooms at `5,9` ask for a number, which is typed, and the
number is `88`, bought in the tavern. The magistrate is `4,9`, the relics
and the dragons' fight `6,5`. A patrol at `8,9` was beaten with no cheat
and a member killed in it: `RAISE DEAD` at Vingaard's temple brought him
back. The ambush with no cheat killed the party, and a flight at `14,6`
left the fallen behind.

**18, Quazle and the graveyard.** Quazle's guilds are `6,2`, `10,13` and
`12,13`, entries 18, 21 and 27, the philosophers' entry 52, and the wizard's
door, `0,2` north, takes `PICK`: entry 41. The graveyard's wards are
`8,0`, `15,7`, `0,7` and `8,13`; the dog at `10,13` takes `CALL`; the
diary at `0,15` is entry 38. A later visit finds it as it was before the
undead.

**19, Cerberus.** Under attack until the zombies round `7,5` and the hall
at `7,4`, entry 48, are done; the fortune teller's tent, `15,15`, frees a
prisoner, and `7,4` again and the armory, `13,0` and `14,0`, end it. The inn
is `10,5`, the tavern `10,7`.

**20, Dulcimer and the wood.** The mayor's door is `6,0` west; what he
hides is dug up at `2,13`. The gate at `15,8` leads into the Voice Wood,
where the creature at `10,6` takes `MOVE` (`ATTACK` puts the party back at
`0,8`) and `12,7` gives the Rod and a word, entries 4 and 39. From there on
the game prints no square in the wood; the panel does not need it. The wood
has four ways out: `13,0` to the overland's `31,3`, `0,0` to `23,11`,
`0,15` to `18,13`, and `0,8` to Dulcimer.

**21, the small places.**

| place | in at | squares |
|---|---|---|
| the beached ship | `7,5` | the captain `4,3`, the ladder `4,2` to `0,2` in the hold, the treasure `0,0` |
| Gluten's Maze | `6,15` | three riddles at `7,12`, typed; out at `1,14` |
| the Father of Trees | `12,7` | `Y` to the faeries; `13,4`, `14,0`, a wand at `8,0` |
| the farming village | `15,15` | a sorcerer's prison `14,10`, a fallen star `9,11`, an impostor `8,14` |
| the Kuo-toa ship | a cell, `1,15` | the slaves `4,14`, entry 15; the temple `8,13`, `Y`; torches shut the doors behind; `10,3`, `14,5`, `11,6`, and off the bow at `15,7` |

Each of the shared grid's four has its own way in on the panel. The
Kuo-toa's ship takes the party off the river once more than four bands
have been met; **the run set that count**, script variable `0x4C3C`, to 5.

**22, Dargaard Keep.** The gate asks for the wood's word at `8,15`. On the
first floor a woman met at `7,13` comes along, entry 57; a key is `5,13`;
the servants, `1,4`, are entry 22; the orb at `3,1` and four patrols free
them. The skull at `1,10` opens the throne at `8,1`, whose tunnel leads to
the graveyard's coffin, `15,0`, and back. The stairs are `14,0`. On the
second, levers at `1,1` and `3,3` raise the gates at `5,3` and `2,7`; a
cache at `7,3` is seen facing west; a dying man at `8,7` is entry 54; `3,7`
is a safe rest; `14,2` and the tome at `13,9`, read facing south, free the
prisoners, and `14,13` is the body the story is about. The stairs up are
`8,14`.

**23, the last floor.** Of the doors at each choice one is real, and it
turns to rock behind the party; `1,4` has the woman again, who names the
way at `1,2`; the spiked doors at `7,6` take `O`; the statues at `10,11`
take `I`, and join the fight at `11,11`. By `13,2`, `10,3` and `10,7` the
crawl leads to `12,6`. **The last fight** is asked after twice: `Y` strikes
with the Rod, and a whole-screen picture follows, where `N` is another
fight; the second answer changes the next pages and no more. The scene ends
in the tower's council, `2,1`, whose last page is the story's last: there
are no credits, the party stands in the tower at the party's bar, and the
game goes on. `knights-ending` is this from `13,2`.

**24, after it.** The overland shuts Dargaard Keep and opens `0,0`. In the
temple every inner door is hidden and sealed, and asks `FORCE EXAMINE PICK
LEAVE`; `7,14` is entry 45. The necklace at `7,9` is false; the true one is
down the pit at `7,5`, entry 55, where `CLIMB DOWN` asks who. With it the
altar at `7,2` takes `ADVANCE`, one fight, and the temple falls: its square
of the overland asks nothing more.

### What was looked at in them

- **The panel** in each: the name, the walls and doors against the view, the
  green arch at each way in and the cyan at each way out, a map come back
  to, and `Tab` off and on. While a page is up the panel gives its place to
  the roster and takes it back after it.
- **Slot saves with the sidecars on**, loaded by a fresh boot, in the
  farming village, on the Kuo-toa ship and on both of Dargaard's upper
  floors: the map, its marks and the journal's log as they were.
- **The tenth save** asks a question off the rule book, and
  `code-wheel` answers it (`docs/seams-krynn.md`).
- **The game's own**, the same with every seam off: a line cut at 40
  characters after an award of experience, and at the temple's heading; the
  sides of the frame left by the appraiser's picture.

**Not reached**: entries 5 and 47 in Vingaard, 31 in the crypts, 16 in
Quazle, and 51 in the graveyard, whose `GRAB RUBY` was not taken; the young
dwarf in Turef who wrestles, and the opened barracks there; the vaults
behind the hidden doors of Dave's Challenge but for one, whose chest blew up.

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
| the view, walking in a place | the sides turn the party, the top steps forward, the bottom turns it round |
| a shop's bar and its list | takes the word; lights the row, and on the lit row buys |
| the field, in an aim's `MANUAL` | the cursor goes one square toward the pointer; `TARGET` and `EXIT` are words of the bar |

`knights-mouse` is the fight's as a recording.

---

## The host reads on this program

The `.txt` beside a still is the screen's text (`docs/hosts.md` §10). The
`.scene.json` (§13) reads the grids, the overland (`travel`) and every
fight; it is `null` at the menus, in camp, in a shop or temple, at a
treasure and in the outpost's vault.
