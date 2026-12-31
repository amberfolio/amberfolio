# Playable: Champions of Krynn

How to drive a player-supplied copy of Champions of Krynn from its titles
into the game, leg by leg: the keystrokes, what the run shows, and the
traps. `docs/playable.md` is the same for Pool of Radiance and has the
method in full; `docs/playable-pools.md` is the game before this one here.
Nothing in this repository can run any of it (PLAN.md §6).

Legs 0 to 6 are keystrokes, from the opening through the first fight to a
town and to the first dungeon's gate, and a camp with its Fix, a save and a
load. Leg 7 is the overland's places. Legs 8 to 25 are the story to its
last screen and after, as squares and words rather than frames: they were
played by hand, not from a script.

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
the GOG copy at the root (`docs/hosts.md` §2c). Sixty frames to the
virtual second, 19,886 ticks to the frame.

The legs are on a fresh copy of the Steam disk with its shipped slots A
and B. The GOG copy ships slot A alone; legs 0 to 4 and the save and load of
leg 6 drive it as they stand. Snapshot the directory and restore it between runs.

## The program's own controls

| screen | what it is | keys |
|---|---|---|
| the titles | four pictures | `Space` ends them |
| `PLAY DEMO` | under the titles | `P`, `D` |
| the party menu | a list with a highlight over a `SELECT` bar | `Up` and `Down`, then `Return`. **A letter is a command here with `modern-controls` on**, and not without it |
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
| the tomb of Sir Dargaard | `11,3` | 67 | `7,7`, north |
| the southern outpost | `15,11` | 17; 68 once the second outpost has given entry 86 | a menu; `15,8`, west |
| Sanction | `10,13` | 80, two temples 81 and 82 | `10,0`, south, citing entry 69 |
| the flying citadels | none: a dragon's back | 96 | `7,7` on the first, no square on the status line |
| the ogre base | `16,3` | 99 | `15,8`, west |
| Kernen | `31,3` | 97, its keep 98 | `12,13`, from the second citadel. The overland's square goes in nowhere: after the end it is a page |

All but the citadels and Kernen were walked to from leg 3. A step on a grid is a minute of
game time.

## Legs 8 to 25: the story

From leg 4, in the order they were played. The runs had `automap`,
`journal`, `modern-controls` and `message-pause` on throughout,
`font-chisel` in the ogre base, Jelek, Huerzyd and the keep at Kernen and
`font-sans` in Neraka, the southern outpost and Kernen. A square is the
status line's. Fights were ended by `cheat-kill-all` under
`cheat-invulnerable` but for three, which the computer won for the party
with `Q` and no cheat: the caravan's, the one at Throtl's gate, in some
19,600 frames with a member at no hit points, and the mercenaries' at
Sanction's inn. Three of camp's `FIX` made the party whole after the second.
No variable of the script was set and the party was stood nowhere by hand.

A place's script asks with a bar, and the answers here are its words. Each
place's way out to the overland is its way in unless a line says otherwise.

| leg | place | in at | what ends it |
|---|---|---|---|
| 8 | the outpost, 17 | a menu | the Commandant's first order |
| 9 | Throtl, 32 | `7,15` | the temple's door, `8,6` |
| 10 | its temple, 33, and catacombs, 34 | `8,6`; `0,0` | the white dragons, `1,9` |
| 11 | the second outpost, 17, and Gargath, 48 | a menu; `8,15` | the hidden way to the keep, `3,0` |
| 12 | Gargath Keep, 49 | `11,15` | the tower's top, `0,15` |
| 13 | the tomb of Sir Dargaard, 67 | `7,7` | the crypt, `13,15` |
| 14 | the ogre base, 99 | `15,8` | the ogres' leader in his office, `6,8` |
| 15 | Jelek, 50 | `2,15` | the rose bush, `2,2`, and the graves' house, `2,1` |
| 16 | Neraka, 64 | `15,7` with a guide, `0,0` without | the stairs down, `8,14` |
| 17 | its prison, 66 | `8,0` | the passage up, `0,9` |
| 18 | the southern outpost, 68 | `15,8` | the barracks, `3,6` |
| 19 | Sanction, 80 | `10,0` | the secret way at `8,9` |
| 20 | the temple of Huerzyd, 81 | `0,2` | the way out at `0,10`, west |
| 21 | the temple of Duerghast, 82 | `15,0` | the messengers, `2,5` and `2,8`, and a dragon's back |
| 22 | the flying citadels, 96 | none | the crash, then the dragons at `0,9` |
| 23 | Kernen, 97 | `12,13` | the keep's doors, `7,8` |
| 24 | its keep, 98 | `7,7` | the dragons at `3,1`, and the last page |
| 25 | after the end | `12,4` on the overland | nothing: the game goes on |

**8, the outpost.** After the caravan the Commandant sends the party to
Throtl. The bar's tales are the journal's tavern tales; the hall trains a
member who has the experience, and a caster picks a spell off its list.
Every later visit brings the next order, and a Knight pays a tithe of what
he carries at each.

**9, Throtl.** `7,12` is entry 38. A soldier at `4,0`, entry 35, comes along
and turns on the party at `2,6`; the kender at `2,3`, entry 82, comes along
too, and the knight at `2,6` is entries 67 and 7. By `6,10` to `6,11`,
entries 73 and 9, they leave again. The cleric at `2,15` has the key, and
the door behind it glows at `7,6` east and `12,8` north.

**10, the temple and the catacombs.** The temple stands on Throtl's own
grid. Its approach is at `8,7`; the altar at `12,7` breaks the wards, and
`15,7` is entry 10. The stairs are `9,0`, north. The catacombs' status line
prints no square and the panel stands on the stored one; the ways through
its edges are `15,0` to `0,1`, `15,1` to `0,3` and `0,8` to `15,4`. Out to
the overland by `0,9`, west.

**11, Gargath.** The outpost at `13,5` sends the party here. The gate asks
who speaks, and a guide leads from `8,14` to `11,12`: entries 48, 26 and 43.
The inn is `8,10`, the tavern `5,12`, the soldiers `11,10`; the officers at
`13,6` ask for a unit's number, which is typed. The keep is behind a hidden
wall: `8,7`, `8,5`, `9,2`, `8,1`, `5,0`, then `3,0`, north.

**12, Gargath Keep.** The hall is `5,9`, a prisoner at `1,1` is entry 42. The
winding stairs go `6,10`, `0,12`, `2,12`, `4,12`, `0,14`, `0,15`, and the
dragons at the top end it. Out by `11,15`, south.

**13, the tomb.** The second outpost's order, entry 18. Three tests, in any
order, and **the treasure rooms, `1,3`, `2,1` and `5,3`, are left alone**:
one thing taken and the party is without honor, met by guards at every
door for good. Battle is `1,8` to `1,12`, always `ATTACK`. Honor is `9,4` to
`9,2`: `ALL THREE` at `10,4`, `RIGHT` at `14,3` and the sword taken from the
treasure's list, then given away at `9,2`. Fear is `9,8` to `14,5`: `Y` at
each of three rings of fire, with a Knight. Then `11,12` lets the party
pass, a Knight answers at `12,13` and `9,13`, and the crypt is `13,15`.

**14, the ogre base.** `8,13` is the manor's gate, the old ogre at `8,12` is
entry 24 and gives the sign that `GREET` uses on a patrol. A letter is found
at `12,11` after its guards. With it, `GREET` and then `TELL ABOUT ASSASSINS`
in the hall at `8,7` splits the ogres; `6,8` is entry 32 and puts the party
out on the overland. `ATTACK` in the hall ends the place too, without the
entry.

**15, Jelek.** A guide joins at the gate, entries 47, 76 and 45. The inn is
`1,13`, the ale house `3,12`, the armoury `4,14`, the magic shop `6,12`. At
`10,14` the guide shows what he is; the thief after that fight is entry 59.
The graveyard is entered at `11,5`; `13,5` is entry 28 and `12,7` entry 71.
`13,0` leads to a safe rest at `15,3`. The rose at `2,2` wakes black
dragons.

**16, Neraka.** At the second outpost the Commandant's successor speaks, and
at his door the guide asks to go at once. Of the town only the south matters:
`13,8`, the base's gate, then `10,13`, `8,11`, the papers at `11,9`, entry 77,
and `8,14`, entry 49, whose stairs lead down.

**17, the prison.** `12,2` is entry 56 and `11,6` entry 74, with a task: the
cells at `13,5`, `13,10`, `11,10`, `10,10`, `10,13`, `11,13` and `14,13`, and
word of it at `15,8`. Then the barracks, `6,12`, and the green dragons,
`3,14`. **Before the cells are open every way out asks twice**, and leaving
ends them.

**18, the southern outpost.** Entry 86 names it. The guards walk the party
from the gate to `4,8`, entry 12, and out again; the squares and the facing
are the script's. `ATTACK` at `5,8`, then the office at `3,8` and the
barracks at `3,6`, entries 22 and 4. The tavern is `11,6`, the inn `8,6`.

**19, Sanction.** Notices at the gate are entries 69 and 64. The training
hall is `14,1`, the magic shop `14,9`, the weaponsmith `12,12`, the inn
`13,14` and the tavern `10,9`, whose tale is 48. Mercenaries at `14,14`
offer `FIGHT BACK OFF`; pickpockets are caught in the streets, and minotaur
patrols ask `PARLAY FIGHT RUNAWAY` and then for a manner. A dark elf at
`14,11`, attacked, has entry 16. The treasure is `12,15`. The woman whose
scream is heard is in the warehouse, `5,5`, in the cell at `9,6`; after that
she waits on the south pier, `1,12`, with entries 88 and 19 and the amulet
that shows the secret way at `8,9`.

**20, Huerzyd.** The amulet's friend stands at `14,4`; he opens the small
door at `15,2`, and the step west at `13,0` comes out at `15,15`. The
conclave is `13,12`. The passages after it leave by the west edge: `0,15` to
`10,14`, `0,14` to `10,12`, `0,13` to `7,10`. At `4,10`, entry 63 and a
treasure. The temple's own treasure is behind the statues, at `6,7`, with a
trap a thief can remove; entry 37.

**21, Duerghast.** The dungeons first: `13,3`, the jailer's room `15,6`, the
torturers' `15,7` with its `RESCUE`, another friend at `15,9`, fighters at
`13,9` who go away after `PARLAY`, the lance at `11,13`, and the stairs up at
`5,15`, south, to `12,0`. In the temple, entry 61 is at `10,3`; the fighter
surprised at `5,7` has run to `4,8`, entry 29; the note is `6,9` and the eggs
`2,10`. The arena is `2,3` and `4,2`. `3,5`, east, comes out on the walkway
at `0,15`, for the fight with the temple's master, and `0,15`, west, goes
back. The status line's facing on the walkway is one the script printed; the
panel shows the party's own.

**22, the citadels.** The status line has no square, and the panel stands on
the stored one. The flight there and the camp on a dragon's back are the
script's. On the first, the stairs are `8,9`, east, then `10,11`, east, time
after time, up to `11,11`, where a kender comes along; rest before the last
step, which is a fight and the crash. On the second, `12,1`, east, goes down
and `13,1`, west, up; the treasure is `14,10`; `11,4`, west, goes to `5,0`;
the stairs are `2,0`, a disguise is at `3,7`, and the dragons at `0,9` end in
Kernen.

**23, Kernen.** Two ways were played: straight to the keep and `ATTACK`, and
the talker's, in the disguise. `14,12` is entry 53, and `TALK` there entry
81. The ogres at `14,9` and `11,11` side with the party, and so do the
patrols that take a `GREET` after that; their leader is `0,4`. A crown lies
at `14,7`, and the old dragon at `3,11` thins the gate's guard for it. The
plotters are `14,2`; the barracks, `5,11` and `10,14`, burn after a `TALK`;
the hall that trains is `6,14`. The streets' ends are choked: `15,3` and
`13,2`. The keep's doors are `7,8`, and their menu is a column.

**24, the keep.** Guards at `7,7`, `7,4`, `8,3` and `4,4`, and no way back
out. The library at `9,2` has a book whose lock opens to a thief or to the
key, which is in the bedroom at `10,5` and found only with `SEARCH` on; with
the book read, the laboratory at `11,2` makes the salve, and the salve is
what passes `4,3`. The study is `10,6`. The ogres' leader is `5,3`, entry
79. The treasure is `7,1`, behind a door north of `7,2` that asks
`BASH PICK EXIT` and takes one try at each approach. The dragons' master is
`4,6`; the passage found there leads to `4,2`, the last enemy and his guard,
and after that fight the script takes the party to `3,1` and three dragons.
Then a page in the view, and a picture over the whole screen with five pages
under it.

`champions-ending` is that from a slot saved at `4,6`:

```
... leg 1's first line, H for the slot, five Down and Return ...
--press M@4400 --press Tab@4500 --press Up@4600 --press Down@4700
--press Up@4800 --press Y@5000                             # the passage
--press Return@5300 ... four, 220 apart
--pull cheat-kill-all@6500
--press N@7200 --press Return@7350 --press E@7500 --press N@7620
--press Return@7900 ... six, 220 apart
--pull cheat-kill-all@9700
--press N@9900 --press Return@10050 --press E@10200 --press N@10320
--press Return@10700 ... seven, 260 apart
```

The picture is up by frame 10,800 and the overland by 12,400.

**25, after.** The party is at `12,4` and may go on. The second outpost and
Kernen, `31,3`, have a page each for it, and the outpost's temple raises a
member who died.

### What was looked at

- **The map.** Its name in every place, walls, doors and what is seen on
  every floor above, off and on with Tab, and out of the way under a
  script's picture, a fight, a shop and the last pages.
- **The journal.** `NOTES` for every entry the scripts cited in these legs,
  and the drawings of 63 and 81.
- **The bars and lists.** The block and the arrows at every bar, picker and
  column of these legs: the camp's `ORDER`, where a member is taken and set
  down; the treasure's bar and its lists; a locked door's; a hall's; a
  temple's cures.
- **The message pause** at a step onto a script's square, at the line an
  encounter prints, in a fight, and at a death outside one, which waits for
  a key by itself.
- **A save and a load** on a fresh boot in Sanction, both temples, the
  citadel, Kernen and its keep, with the map's file in the keep and the
  journal's log in Jelek.
- **The magic**: a caster's new spell in a hall; in camp the grimoire's
  list, `MEMORIZE`, its rest and the spell in memory; and `FIX` after the
  fights.

### What no run has reached

- In Sanction, the thieves' guild, and either temple by its front gate.
- In the second citadel, the way without the disguise.
- In Kernen, `REPORT HUMANS` at the barracks and at the keep's doors, and
  the crown given at the doors.
- The entries only those ways cite, and most of the ways a fight can be
  talked out of.
- An end with slot B's party.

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
