<!-- SPDX-License-Identifier: AGPL-3.0-only -->

# The enhancements

What this emulator adds to the game, as a player meets it. `docs/seams.md`
is the mechanism and the house style for writing another.

**Every enhancement is off by default**, and with all of them off the
machine is a plain machine (`docs/seams.md` §7 is the test), except **two
that change only the picture**, the smooth view and widescreen: they start
on, and the game cannot tell whether they are. The other
exceptions are **fixes** for ways the game breaks that nobody could want
(the roster fix and the timer fix, below): they are always on and there
is nothing to turn. **Nothing is
injected into the game**: a seam is native C++ that stops the program at
an address, reads or writes memory, and lets it continue. The program on
the disk and every file the game owns are never modified.

**Each game has its own.** An enhancement is written for a program, and
the toggle panel lists the ones the game you loaded has: Curse of the
Azure Bonds has no Encamp Fix (the game has a Fix of its own), explored
overlay or quick steps, and a fanfare of its own. Secret of the Silver
Blades has no Encamp Fix (its camp has a Fix too), no explored overlay
(no overland is walked), no quick steps (a turn never waits for its
click, and a step waits only the pause between its two), no fanfare (its
titles play a tune of their own), and needs neither fix: its Add list is
the save directory's own files, and its sound driver hooks the timer
once. Pools of Darkness has no Encamp Fix, no fanfare and neither fix, for the
same reasons, and no explored overlay, because its overland is one picture
shown whole; it has quick steps, for a wait of its own.
Its two letterings and its white selection block are for the 256 colours
it is sold set up for: a copy you set up for an EGA shows its own lettering
and highlights, and everything else is there.
The three Krynn games, Champions of Krynn, Death Knights of Krynn and The
Dark Queen of Krynn, each have the automap, the journal, the controls, the
letterings, the message pause, the story mode, the cheats and the question
asked once. Each camp has a Fix of its own, each overland is a picture shown whole (the last
game's is two), the titles play tunes of their own, and a step waits for no
sound, so they have no Encamp Fix, explored overlay, fanfare or quick steps,
and they need neither fix.
Gateway to the Savage Frontier has all of that and the explored overlay
too, because its overland is walked a square at a time. It has no Encamp Fix
(its camp has a Fix), no fanfare (its titles play a tune of their own) and no
quick steps (a step waits for no sound), and it needs neither fix. Its two
letterings, its fog and its white selection block are for the 256 colours it
is sold set up for.
Treasures of the Savage Frontier is the same: the automap, the journal, the
controls, the letterings, the message pause, the story mode, the cheats and
the question asked once, and no Encamp Fix (its camp has a Fix), explored
overlay (its overland is shown whole), fanfare (its titles have music), quick
steps or fix. Its two letterings and its yellow selection block are for the
256 colours it is sold set up for.
The key card is each game's too.

## Answer the code wheel once

**What it does.** The game asks you to look up a word on the code wheel
before it starts. **It asks you once.** The first time, the challenge
appears exactly as it always did and the seam only watches. Answer it
correctly, off whatever form of the wheel you own (the cardboard wheel,
the manual, the code generator application the current releases ship),
and from then on the challenge is never drawn: the seam steps the program
past its own call into the copy-protection routine.

**How you turn it on.** `--seam code-wheel` on the desktop, the toggle on
the web page.

**In The Dark Queen of Krynn** the question is asked and not checked: both
stores sell a copy that takes any word. So the toggle's "once" there is once
asked, whatever was typed.

**Where it is remembered.** A one-line-per-copy text file,
`code-wheel.txt`, in the per-user data directory (`%APPDATA%\amberfolio\`,
`~/Library/Application Support/amberfolio/`, `$XDG_DATA_HOME/amberfolio/`)
or wherever `--code-wheel-store` says; in a browser, this browser's own
storage. It holds the SHA-256 of the copy you answered for and nothing
else. `--forget-code-wheel`, the *Ask me again* button, or deleting the
file asks again.

**On Pools of Darkness** the question is a word of the printed journal,
and it is asked once in the same way.

**On Champions of Krynn and Death Knights of Krynn** the question is a word
of the printed books, and it comes not at the start but at every tenth save
in camp. Once you have answered it, no save asks again.

**On Gateway to the Savage Frontier** the question is a word of the printed
journal, and starting the game does not ask it: `PLAY` does, when you choose
it after watching the demonstration. Once you have answered it, `PLAY` never
asks again.

**On Treasures of the Savage Frontier** the question is a word of the printed
journal, asked when the party first sets out. The game goes on after three
wrong words; only a right one is remembered, and then it is not asked again.

**What it will not do.** Answer the challenge for you. Nothing in this
build gets past the wheel without a person having answered it once.

## The Encamp Fix

**What it does.** Puts a **`FIX`** command on the camp screen's own bar.
Press its letter and the party heals as fast as its cures allow: the cures
it already carries are cast through the game's own cast driver (one queued
back for each spent), then the party rests only as long as memorizing
those cures takes, and the Fix casts them again when the rest is over —
cast, rest, cast, until nobody is hurt. A party that can bring no cure
back rests the days the wounded still need instead. A framed report, drawn
by the game in its own font, says what happened over the whole command; a
rest the game interrupts reports `Fix: Interrupted!` and does not retry.

**How you turn it on.** `--seam encamp-fix`.

**With cures to cast**, a party a fight left low is healed in a day or two of
the game's time, where resting it out took a month: a cleric's five cures
come back every five hours or so, and each one heals more than a day's
rest does.

**With nobody holding a cure at all** — or nobody able to cast the ones
held, or an area that refuses spells — the rest is the whole of the
healing, and the report says so: hit points, the days it took, and no
spell. The rest is then as long as the worst wound, so in an area the game
rolls wandering monsters for it is likely to be interrupted before it
finishes.

**Stopping it.** Press any key while it casts and it stops after the cast
under way, with the report saying what was done; the key then reaches the
camp bar. Press one while it rests and the game asks `STOP RESTING?` as it
does for any rest: answer yes and the Fix stops there too.

**What it will not do.** Write hit points, mend the wound statuses a
fight leaves that resting cannot mend, or memorize a cure into a slot
that was empty to begin with.

## The roster fix (always on)

**What it does.** Leaves a character off the **Add** list when the
roster names it and its file is not in the save directory. The game lets
the two drift apart by itself: loading a saved game takes the files of
the party it restores out of the save directory, and the roster is only
tidied the next time the game writes it, so a name can outlive its file.
Without the fix, picking such a name asks for the save disk and waits for
ever, and the only way out is to close the game. With it, the name is
simply not on the list, and when you leave Add the game writes the roster
back without it.

**How you turn it on.** You do not: it is built in, on in every run, and
in no panel, config file or flag.

**What it will not do.** Touch a name that has its file, or one already
in the party; create, move or delete any character's file. A roster whose
files are all there is left exactly as the game built it.

## The timer fix (always on)

**What it does.** Keeps the game's sound driver from hooking the PC's
timer a second time over its own hook. Quick steps lets a footstep's
click play on with the timer still hooked, and without this fix the next
sound would hook it again: from then on every sound played thirteen
times slower, a monster's death for five or six seconds, until the game
was restarted.

**How you turn it on.** You do not: it is built in, on in every run, and
in no panel, config file or flag. It stays on when quick steps is turned
off, which is when a hook quick steps left behind still needs it.

**What it will not do.** Anything in a game that quick steps has not
touched: there, the driver always unhooks the timer before it hooks it
again, and the fix finds nothing to do.

## The automap

**What it does.** A map of the squares your party has walked, drawn over
the party roster on the game's own screen. **Tab** shows and hides it.
Walls are the colour of the tiles the 3D view draws for them, a door leaf
is drawn where a wall face's kind has been seen shut, and the zone's name
is set in the program's own glyphs. It comes down on its own whenever the
bar on the screen is not the adventuring screen's own, and comes back
after the journal has used the same cells.

**How you turn it on.** `--seam automap`. To keep the map between runs,
`--save-sidecars` on the desktop or `saveSidecars(true)` on the page
(`af_web_save_sidecars`; `hosts/web/tools/drive.mjs` is the reference
caller), which writes `\SAVE\AFMAP<L>.DAT` beside the game's saves each
time the game saves slot `L` and reads it back when you load that slot —
and the journal's read log and the story mode's choice beside it, on the one
flag. A new game starts
with an empty map, and what you explore without saving goes with the
session. The sidecars are off unless asked, because a file appearing in your
game directory changes it: **the desktop asks you before your first run
and the page asks in a panel**, once each, and remembers what you said
(`docs/hosts.md` §2b). No file appears until there is something to
put in it, so answering yes and then saving straight away leaves your
directory as it was.

**If you are writing a host**: turn the store on **once, at install,
after the files are in and before the program is loaded**, whatever the
seam's state. Every call re-attaches and reading the sidecar replaces
every record, so turning it on mid-session discards what the player
walked. A save with the store on and the seam off writes **nothing**: a
sidecar with no records in it is its header alone, and one of those goes
over a file that already exists and never into a directory that has
none.

**What it will not do.** Map the overworld; that is the explored overlay.

**In Secret of the Silver Blades** it is the same panel, up in the game's
own move mode as at the party's bar. While it is up, Up and Down (and the
keypad's 2 and 8) do not change the current member, as Home and End do
not in the first two games; in the move mode they walk. Each map is
named as a walkthrough of the game names it (New Verdigris, the Ruins,
the Well of Knowledge, `MINE LEVEL 3`, `DUNGEON LEVELS 10-7`, the
castle's levels and so on). Each level of the mine is named and mapped
on its own, though the game runs several of them on one map; where one
map holds several of the dungeon's levels, side by side, the label
names them together. No
door graphic is measured there yet, so every way through is drawn as a
door. **The ruins east of the town are
mapped in the squares the status line names there**: the game numbers
them itself, counting your steps, and moves the party between pieces of
one stored map at its doors, turning a piece as well as moving it. Each
square you stand on is drawn with the walls of the place the game keeps
you on, turned as the game turns it, a door the game carried you
through is drawn as a door, and the panel shows sixteen of the game's
squares at a time, the block of them you are in. Only the squares you
stood on are drawn there, not the ones you could see.

**In Pools of Darkness** it is the same panel, up in the game's move mode
and at the party's bar, with the places named as the same walkthrough
names them. It works in the places where the game refuses its own `AREA`
view as well. On the overland Tab does nothing: the game shows that map
whole.

**In Champions of Krynn** it is the same again, with the places named as
the game's own lines name them.

**In Death Knights of Krynn** it is the same again, with the places named
as the game's own lines name them.

**In Treasures of the Savage Frontier** it is the same again, up at the
party's bar and in the walking mode, with the places named as the game's own
lines name them. On the overland Tab does nothing: the game shows its map
round the party.

**In The Dark Queen of Krynn** the places are larger than the panel, up to
forty squares a side, and it shows sixteen squares by twelve of one, the
party in the middle until the edge of the place comes near. It is up at the
party's bar and in the walking mode, and gone from any other bar. On the
overland Tab does nothing: the game shows that map whole.

**In Gateway to the Savage Frontier** it is as in Champions of Krynn. On the
overland Tab does nothing: the game's own map is in the window there, and the
explored overlay is what remembers where you have been on it.

## The explored overlay

**What it does.** Fog of war on the game's own overworld map. The squares
your party has stood on are the game's own map; every other square is
hazed with a fine black checkerboard, so the shape of the country shows
through. The reveal radius is zero: the square you are standing on.
A picture the game puts in the map's window is left alone; the fog
comes back when the map does.

**How you turn it on.** `--seam explored`. There is no key. It shares the
automap's store and its table, so squares walked with only the automap on
are already clear.

**Where.** Pool of Radiance, and Gateway to the Savage Frontier, whose
frontier is six sheets of country, each remembered by itself. Pools of
Darkness, the three Krynn games and Treasures of the Savage Frontier show
their whole overland from the start, and the other two have none to walk.

**What it will not do.** Draw a grid, a border or lettering. The design
and every rejected candidate are in `docs/explored-overlay.md` §5.

## The journal

Two halves that meet at a text file on your own machine.

### Ingestion

**What it does.** Locates each entry inside your own Adventurer's Journal
PDF off a fact table for that edition, crops it, reads it once with an
OCR engine, and keeps the text: a file for each game beside the config on
the desktop, this browser's own storage on the web (the page's *Forget
it* button empties it). Each game reads its own journal and never the
other's. Entries that are drawings are reduced to four tones and kept
beside the text. Corrections are a second field per entry and survive
re-ingestion.

**How you turn it on.** `--journal <your PDF>` on the desktop
(`--journal-ocr PATH` names your installed Tesseract; `--journal-store`
moves the file); the file input on the page.

**What it needs.** An OCR engine: Tesseract, run as a program on the
desktop, loaded as the pinned `tesseract.js` from the page's own origin on
the web, never from a CDN. A recognised edition: the table has eighteen, nine
games' GOG and Steam journals (`docs/journal.md` §3 is how to add
one); any other PDF is refused with its fingerprint. The
Steam journals of Pool of Radiance, Curse of the Azure Bonds, Secret of the
Silver Blades, Pools of Darkness and Gateway to the Savage Frontier are
typeset as text, and all six of the Krynn games' and the Steam journal of
Treasures of the Savage Frontier carry a scanner's text; those twelve are
read with no engine at all. The two Savage Frontier journals from GOG are
small scans, and what the engines these hosts carry misread in them is
corrected as it is read; a Tesseract of another version gets fewer of those
corrections (`docs/journal.md` §3c). Every
build decodes the pages the pictures are on (`docs/journal.md` §11.4).

### The reader

**What it does.** When the game cites an entry, tale or proclamation, it
goes on your list — the game's own narration is what tells you, and the
entry is there to read when you want it. A **`Notes`** command on the
party's own bar opens that log, newest first with a `*` on the unread,
as a full screen. Picking a row opens the entry on the game's screen in
the game's font, a full screen with `NEXT`, `PREV` and `EXIT`; a picture
is the page after its caption. In a game with a mouse, a click on a row or on
a word of the bar does the same, and the right button goes back. Closing gives the screen back through the
program's own composer. **`Notes` is the only way in**, and that is why:
it is a command on the party's own bar, which is the one place a whole
screen can be handed back.

**How you turn it on.** `--seam journal`, and `--journal-store` if the
text is not where the host would look.

**What it matches.** The citation's *shape* only: the section's word
(entry, tale, proclamation, and plurals) followed by a number in that
section's notation (decimal, or Roman for proclamations), never a word
of the program's prose.

**A cheat for proof-reading** (#301): `--cite-all-journal`, or *Cite them
all (cheat)* on the page, puts every entry on the log so the OCR text can
be read off the game's screen. It is a host action, not a seam, and the
log stays filled until the store's `seen` lines are removed.

**What it will not do.** Open an entry the game has not sent you to. The
log is what the story has told you to read, and the reader shows the log;
to read the rest of a journal, `--cite-all-journal`.

**In Secret of the Silver Blades** the party's bar has no room for an
eighth word, so `NOTES` takes `AREA`'s place on it: `MOVE NOTES CAST VIEW
ENCAMP SEARCH LOOK`. The game's own overhead view, which `AREA` opened,
is not reachable while the journal is on; the automap is the map. The
rest is the same: the log, the pages, the pictures and the screen given
back (`docs/seams.md` §10).

**In Pools of Darkness and Champions of Krynn** it is the same: `NOTES` in
`AREA`'s place on the party's bar, and not on the overland's.

**In Death Knights of Krynn** it is the same as in Pools of Darkness.

**In Treasures of the Savage Frontier** it is the same, and where the game
leaves `AREA` off its bar, as on the overland, `NOTES` is a word of its own
after `MOVE`. One scene cites an entry past the journal's last; the log has
the entry the scene is.

**In The Dark Queen of Krynn** `NOTES` stands in `INV`'s place at the end of
the party's bar, and after `ENCAMP` on the overland's. `INV`, the story's
things the party carries, is still there: `I` opens it as before, and the
list of entries has it among its own buttons while there is something to
show. The pages are drawn in the game's own frame, its buttons and the mouse
work on them, and a picture is drawn in the game's colours.

**In Gateway to the Savage Frontier** `NOTES` is in `AREA`'s place on the
party's bar, and at the end of the overland's, which has no `AREA`.

## Modern controls

**What it does.** One switch for the keys and the colours a later game would
have. The game was made for a keyboard of its day: it takes a command by its
first letter, steps a list with Home and End, lights a selection white from
end to end, and types an arrow's letter into a name. With `modern-controls`
on:

- the **arrows** step the pick-lists and the selected party member, as Home
  and End do (the list arrows);
- **Left and Right step a command bar's highlight, Enter takes the lit
  command and Esc answers No** (the bar keys);
- the **main menu has a cursor** (the menu cursor);
- at the main menu, the number row's **1 to 8 select a party member**, and
  the party list shows each number (the hero keys);
- on the later games' party menu, a list there, **a row's first letter takes
  it**, and is drawn white to say so (the menu letters);
- **walking is a mode** on the party's own bar: `Move` starts it and `Exit`
  ends it, and until then Left and Right step the bar; `Area` is gone, the
  automap being the overhead view (the move mode);
- the arrows and the function keys **type nothing at a text prompt** (the
  edit keys);
- **every selection is a yellow block**, its letters cut out of it, and a
  command's key letter a white one (the selection block).

**How you turn it on.** `--seam modern-controls`, or the toggle in the panel.
It is one setting: the game's own keys and colours, or all of this. Each
part is described below, with where it works and what it leaves alone.

**When it shows.** The menu's cursor from the first frame the menu is drawn,
the main menu's numbers, the party's bar with `Move` and the blocks at the
next thing the game draws, and
each key where the part that takes it says. The panel reads `on armed` from
the start; a part whose screen the game has not loaded yet (the pick-lists'
and command bars', the main menu's and Modify's) waits for it, and the rest
work meanwhile.

**In Secret of the Silver Blades** three of the parts above are there.
The party menu takes a row's first letter, drawn white as a bar's is, as
well as the arrows and Enter.
The party menu's list shows each member's number, and when the party menu
asks you to pick a character, the number row's 1 to 8 choose that member
(the game has no member of its own to select at that menu; it asks each
time). The game's own number row is its keypad, there and everywhere, so
at that one prompt the number row's digits stop stepping the choice; the
arrows and the keypad still do. And every selection is a block: the game
already lights a bar's word and a list's row as a white block, which gains
the margin, and the current member in the party list and Modify's
selected score, hit points and name, which it shows by colour alone, are
white blocks too. The party menu's lone `SELECT` under its list is drawn
unlit, as the first two games' list `Exit` is; the treasure screen's
`PRESS <ENTER>` notice is the game's own block. The rest the game has
already (lists the arrows move, bars that take Left, Right and Enter, its
own walking mode, arrows that type nothing in a name). The toggle also
lets a host tell
whether the game is reading a line of text and where the combat aim
cursor is (`docs/hosts.md` §12 and §13).

**In Pools of Darkness** the arrows, Enter and a walking mode are the
game's own already, so the toggle adds what the other games have and it
does not:

- Home and End pick a party member again (at the party's bar, while
  walking, at camp and its bars, in a shop, a temple and at the treasure)
  and step every list. The game throws them away. On the overland they
  still walk, and at a fight's two-row bar they do nothing.
- At camp's save bar, where nothing picked a member, Up, Down, Home and
  End do.
- Esc answers No at a Yes/No question.
- At the party menu's Pick Character the number row's 1 to 8 choose a
  member, and the list shows each member's number.
- The arrows, Home and End type nothing in a name; the game takes them
  for the keypad and types its digits.
- Every selection is a white block with a margin: a bar's lit word (on
  either of a fight's two rows), a list's row, the current member in the
  party list, and Modify's selected score, hit points and name.

**In Champions of Krynn** it is the same set but for two things. The game
ignores the arrows in a name by itself, and its fights have one bar; and a
walk, which it ends only on Return or `E`, ends on Esc too.

**In Death Knights of Krynn** it is the same set but for one thing: the
game ignores the arrows in a name by itself.

**In Gateway to the Savage Frontier** it is that set, and a walk the game
ends on Esc itself. Up and Down pick a member at every bar already; Home and
End do too, on the overland as well, where the party turns and steps and
nothing else needs them. In a fight they move diagonally and are the game's.

**In Treasures of the Savage Frontier** it is Pools of Darkness' set, with
two differences. A selection is a **yellow** block with black letters, its
key letter white: the game's own selections are white words among green
ones. And Home and End pick a member while walking on the overland too, where
the party turns and steps as in a town.

**In The Dark Queen of Krynn** the commands are buttons, and the game lights
none of them. The toggle:

- lights one button wherever there are any, as a white block; Left and
  Right step it and Enter takes it, and `,` and `.` step it too, which is
  how it is done where the arrows move something (a fight, an aim, Modify);
- lights first what Enter most often means: `Target` at an aim, `Done` after
  a move, and at the party menu `Begin Adventuring` or, with no party,
  `Load Saved Game`;
- makes walking a mode, with `Move` in `Area`'s place on the party's bar and
  a bar of `Exit` alone while walking; Up and Down at the party's bar pick a
  member;
- gives the party menu a cursor the arrows move over its two columns, and
  the number row's 1 to 8 for its members, whose numbers it shows;
- draws a list's row and the current member, which the game tells by colour
  alone, as white blocks with a margin.

The pages where a new character is picked keep the game's own pointer, which
the arrows push from button to button.

### The list arrows

**What it does.** The up and down arrows step the highlight in the game's
pick-lists, as Home and End already do. A list that ignored the arrows (at
character creation, in the spell and item lists, and in every other list
the game builds with its one list routine) now follows them, one row a
press, wrapping and skipping its headings as it does for Home and End.
The party-member picker (who a spell is cast on, who an item is traded
to) steps the same way. Keypad 8 and 2 come along, as 7 and 1 always did.

**At camp and the other bars.** Home and End step the selected party
member at the camp bar, its Magic and Alter bars, the post-combat
treasure bars, the shops, the temples and the game's yes/no style script
prompts; any other key put the selection back on the first member. With
the seam on, **Up and Down step the member too**, as Home and End do. On
the party-order screen, with a member picked up, they move it up and down
the order. **The keypad's 8 and 2 do the same** with Num Lock on, at the
same bars: 8 steps back and 2 steps forward. The number row's 8 and 2 are
not touched, and are what the game makes of them.

**At a door.** The bar at a locked or stuck door, camp's Portraits and
Monsters bar and the save slot bar throw the arrows away, because the game
reads them with its bar in a mode that has no Home or End either. With the
seam on, Up and Down step the selected member there too, by the same rule
(Up from the first goes to the last, Down from the last stays), and the
party list is drawn again by the game's own routine.

**Where it works.** Inside a pick-list or the party-member picker, and at
the bars named above. Everywhere else the arrows are the game's own: in
the 3D view, the wilderness and combat they move the party, in the rest
time menu they raise and lower the time, in the stat editor they pick a
score, and at the main menu they are the menu cursor's. The seam names the bars it
steps; it does not guess.

**What it will not do.** Change the Yes/No prompt or the ability-score
screen, step the member from the keypad's 8 and 2 at the adventuring bars
(they walk and turn the party there, as the arrows do), or make a held key
repeat (the hosts drop OS key repeats, `docs/hosts.md`).

### The bar keys

**What it does.** Makes the game's command bars answer the keys a player
reaches for first. **Left and Right step the highlight** along a bar, as
`,` and `.` always did, wherever the game would otherwise throw them away.
**Enter takes the highlighted command**, as if you had typed its letter,
at nearly every bar that would have ignored it, and at the rest-time menu.
**Esc answers
No** at a Yes/No question. The bar, its highlight and its commands stay the
game's own; nothing is drawn.

**Where Enter works.** The game hands Enter back to whoever called the
bar, and each caller does as it likes with it; this seam takes it at the
callers that ask again, and leaves the ones that use it. At the Yes/No
prompt the highlight starts on `No`, so Enter answers No; Left steps it to
`Yes` first. The same goes for a question an event script asks, such as the
arena master's *do you duel?*: whatever is highlighted is what Enter answers.
A script's *press Enter to continue* is the game's own: Enter already
continues it. These take the command under the highlight: the camp bar
and its Magic, Alter and game-speed bars and Alter's portraits and monsters
bar; the adventuring bar (in menu mode, `Move` among its commands, and while
walking, its one `Exit`); the portrait bar at character creation (`Head Body
Keep`); the shops' and temples' bars and the temple's appraisal; combat's
command, Done and game-speed bars; the View bar; the post-combat treasure
and Take bars; the load-game and save-game slot bars (Return writes the
lit slot, as its letter does); and a locked or stuck door's bar (where the
game would take Return as no choice). A command the other seams add,
the Encamp Fix's `Fix` and the journal's `Notes`, is taken the same way,
and so are the bars of the Notes screen itself (below).
**The rest-time menu** is the one place the game used Enter for itself (it
meant Rest) and the seam takes it instead: it follows the highlight, which
opens on whichever word the camp bar's `Rest` left it on, `Mins`, so Left
and Right to `Rest` first.

**Where Left and Right work.** On every bar but the few that use the
arrows themselves. Those keep them: the adventuring bar, where they turn
and move the party; combat's move and aim cursors; the stat editor, where
they lower and raise a score; and two press-Enter prompts after a
fight. At the camp bar and its Magic and Alter bars the
game used an arrow only to put the selected party member back on the
first, and nobody presses an arrow for that; with the seam on they step
the highlight instead, and Home and End still step the member.

**Where Esc answers No.** At the Yes/No prompt (quit to DOS, keep this
character, and the others that use it) and at an event script's two-answer
question, *Yes* and *No*. Anywhere else Esc does what the game does with it.

**What it changes.** Two bars the game lets an arrow act on by accident,
because its scan code is also a letter. At the post-combat Take bar Right
used to take Money (`M`), and at the temple's keep-or-sell prompt Left used
to keep the gem (`K`). With the seam on both step the highlight like any
bar, and the letters still work. And one by decision: the game's rest-time
menu picks its days, hours or minutes field on Left and Right, and with
the seam on they step the highlight instead, as at any other bar. `Y`, `H`
and `M` still pick the field. At combat's aim bar (`NEXT PREV MANUAL
TARGET CENTER EXIT`) Enter takes the lit command; the game's own Enter there
repeated the last Next or Prev, by accident. At a character's Items list
(View, Items) Enter takes the lit command for the lit item, `Ready` until
Left or Right moves it; the game's own Enter there did nothing. At the
party-member picker (`Trade to?`, `Cast spell on whom`) Enter takes the lit
command too: on `Exit` it leaves, where the game's own Enter chose the
member. The picker opens on whatever the last bar left lit, so after
View's `Trade` it often opens on `Exit`.

**What it will not do.** Make Enter confirm a row in the pick-lists (it
already does, at every list but Items), or take a command where the game
gives Enter a meaning of its own: the pick-lists, the party-order screen,
combat's move and its aim cursor, the temple's keep-or-sell (where it
sells), the press-Enter notices, the icon editor. One bar drops Enter and
is left alone on purpose, because a stray Return there would do harm: the
stat editor (its `Exit` discards the edit). Make a held
key repeat (`docs/hosts.md`) or step the pick-lists and the selected member
with the up and down arrows (the list arrows, above).

### The menu cursor

**What it does.** Gives the main menu a cursor. The main menu is the
party-setup screen at the start of the game (Create, Add, Load, Exit and,
once there is a party, Drop, Modify, View, Remove, Save, Begin), and the
same menu again at a training hall, where Train is on. The game has no
highlight there: a command is taken only by its first letter. With the seam
on, a cursor is on the first command as soon as the menu is drawn, **Up and
Down** move it over the commands the menu shows, skipping none that is shown
and wrapping at both ends, and **Return** takes the command under it, as if
you had typed its letter. The cursor is the game's own string routine's, as a
pick-list lights a row: the command's first letter a white block and the
rest of the row a yellow one. In Curse of the Azure Bonds the same menu has
the same cursor (with Human Change Classes among its rows where the place
trains), and its row is a white block end to end, the colour that game
lights its own selections in.

**Visible from the start.** The cursor is on the first command whenever the
menu is drawn, so the first press moves it: Down, Down is the third command
shown. Taking a command, by its letter or by Return, ends in the game
redrawing its menu, and the cursor is on the first command again. A player
who only types letters still sees the cursor, which is the one way this
seam changes the menu without a key.

**What it will not do.** Move the party member: Home and End still do that
at this menu. Remember where the cursor was after a command, or follow the
bar's own highlight, which is not where the menu left it. Work at any other
screen: the pick-lists are the list arrows' and the horizontal bars are the
bar keys'. A press made while the cursor is still being drawn is kept and
used (the game draws a glyph at a time, so a move takes about a tenth of a
second of the game's time).

### The hero keys

**What it does.** Pick a party member with one key at the main menu (the
title screen's, and a training hall's). **The number row's `1` to `8`
select that member**, and the party list there shows each member's number
in white in front of the name: `1 FIGHTER1`. The game's own cursor does
the selecting, so the list redraws as it does for Home and End.

**Everywhere else** Up and Down select the member (the list arrows at
camp, the shops, the temple, a script's menus, the treasure bars and the
doors; the move mode at the party's own bar), so the number row does what
the game has it do: what the keypad does. `9` and `0` are always the
game's. A digit with no member behind it does nothing.

**Where it does not work.** Every screen but the main menu, as above. With
the journal reader up, `1` to `8` are its keys, as every key is.

### The move mode

**What it does.** Makes walking a mode, as the later games in the series
did, so the exploring bar can be stepped with the arrows that walk. You
arrive at the party's bar with **`Move` lit**, in the place `Area` had (in
the wilderness, in front of `Cast`). There, Left and Right step the
highlight, Up and Down select the member before or after, Enter takes the
lit command, and the bar's letters are the game's; a letter that is not on
the bar does nothing. With the map open over the party list, Up and Down
do nothing. **`M`, or Enter on `Move`,
starts walking**: the bar reads `Exit` alone, and the arrows, the keypad
and the number row walk and turn as the game has them do. **Enter, Esc or
`E` stop walking** and light `Move` again. A fight, camp, a shop, a
script's question, View or any other screen with a bar of its own also
brings you back to the bar with `Move` lit; the steps you take, what
happens on a square, a locked door's question and a message that only
waits for Enter (a sign, a line of story) do not.

**What it changes.** `Area`, the game's overhead view, is gone: the
automap (Tab) is the overhead view, and with the automap off there is
none. While walking, the letters do nothing, `Notes` among them; the
walking bar is `EXIT` alone, lit as any selection is: `E` a white block and
the rest a yellow one.

**Where it does not work.** Only the party's own bar has modes. Combat's
movement and aim, and Modify, keep their arrows. In Curse of the Azure
Bonds the party's bar in a town or a dungeon has the two modes; its
overland is a journey menu, whose bar is the game's own, stepped with
Left and Right.

### The selection block

**What it does.** Draws every selection you can move as a block of yellow
with its letters cut out of it in black, and a command's key letter as a
white block. Today the game lights a selection white from end to end, so the
capital letter that is the key disappears into it; and a selection told
apart by colour alone is lost to a player who cannot tell the colours apart.
A block is a shape, and reads whatever colours you see. With the seam on:

- **A command bar's highlighted word** (the adventuring bar, the camp bar,
  Magic, Alter, the shops, the temple, a script's menus, the save slots and
  every Yes/No question) is a yellow block with its key letter a white one.
  Only the word is lit, or the whole phrase of a script's option (`Tell the
  truth?`): on a bar whose keys are not the first letters of its words,
  like the icon editor's top bar, the game's own highlight runs on into
  part of the next word, and the seam lights the word that holds the key.
  A bar of one command is what Enter takes, and is lit too: a prompt with
  only one choice, such as `PRESS <ENTER>/<RETURN> TO CONTINUE`, is one
  yellow block, its `P` included, and the walking bar's `EXIT` is lit as a
  word is, its `E` a white block. The `Exit` under a pick-list is not lit: Enter
  there takes the list's row.
- **A pick-list's highlighted row** (race, class, spells, shops, coins, the
  list of characters to add) is a yellow block.
- **The selected party member's name** in the party list is a yellow block,
  in the 3D view, in camp, in the party-member picker and on the main menu.
  A number the hero keys draw in front of it stays white on black.
- **Modify's selected score**, which was light magenta, is a yellow block,
  hit points included.
- **The menu cursor's row** on the main menu is a yellow block with its
  first letter a white one, and, with `journal` on, the Notes list's cursor
  row is a yellow block across the row. The lit command on the Notes
  screen's bar is a yellow block with its letter a white one, a lone
  `EXIT` included.
- **In Curse of the Azure Bonds the block is white**, not yellow: that
  game already lights a bar's word and a list's row as a white block, so
  they look as it draws them, with the margin round them, and the selected
  member, Modify's score, the menu cursor's row and the Notes screen's
  selections are white blocks beside them. A number the hero keys draw in
  front of a name stays white on black.
- **In Secret of the Silver Blades the block is white too**, for the same
  reason: the game's own white blocks gain the margin, and the current
  member in the party list (at Pick Character too, moving with the
  choice), Modify's selected score, hit points and name, and the Notes
  screen's selections are white blocks. The party menu's lone `SELECT`
  under its list is not lit: Enter there takes the row. The treasure
  screen's `press <enter>/<return>` notice has no key letter at all, and
  is left as the game draws it, a white block with no margin.
- **A bar the game hands its colours the wrong way round** (the portrait
  screen's HEAD, BODY and KEEP bar, the temple's "pay for cure" and the
  detect-magic confirmations) is drawn like every other bar: key letters
  white, the rest of each word green. Without the seam they are white
  where the others are green, and green where they are white.

A block has a margin of one pixel all round, so its letters do not touch
its edges: the game's and the faces' letters leave a column on their left
and a row beneath, and the seam paints the top and the right in the cells
beside the block, only over black, and takes them back when the selection
moves. The lettering cut out of a block is the game's, or the face's when
`font-sans` or `font-chisel` is on. It is a look and has no key.

**When it shows.** At the next selection the game draws. A selection
already on the screen when you switch it keeps its look until the game
draws it again, which on most screens is the next key you press.

**What it will not do.** Mark anything that is not a selection among
text: the icon editor's cell cursor, the combat grid's cursor and the
hit-point colour of a hurt character are the game's own.

### The edit keys

**What it does.** The arrows, Home, End, the page keys, Insert, Delete and
the function keys stop typing letters where the game asks for text. Without
it, pressing Right while naming a character types an `M`, Up an `H`, Down a
`P` and Left a `K`; Home types `G` and End `O`. With it they do nothing.
Typing, Backspace, Return and Esc are as they were, and so is every other
screen: the arrows still walk, turn and step the lists.

**Where it works.** Every place the game reads a line of text: a new
character's name, a script's free-text question, a script's number prompt
(where a stray letter made the game ask again) and the code word at the
copy-protection challenge. They share one routine in the game, so they are
one setting.

**What it changes.** An Alt chord and the function keys type nothing at those
prompts either. The View > Drop money amount is the game's own and takes
digits only, so an arrow was never wrong there.

## Quick steps

**What it does.** Turning, and the next step, stop waiting for the
footstep. The game holds everything still for a tenth of a second while
each click plays: before the view turns, and both before and after the
view moves on a step forward. With quick steps on, a turn's click plays
while the view turns, six frames after the key instead of eleven at the
386 setting, and a step's second click plays while the game takes your
next key. A step's first wait stays, because it is what spaces the
step's two clicks the way the game always had them.

**How you turn it on.** `--seam quick-steps`, or its toggle in the panel.

**What it will not do.** Make anything else faster. Every other sound
waits as it always did, and the time the game spends drawing the view is
its own.

**In Pools of Darkness** a turn makes no sound and a step makes one, which
the next step waits for: a held key walks at the length of the sound,
twelve frames a step at the 386 setting. With quick steps on it takes six.
Each step is still heard; a new one cuts off the last one's quiet tail.

## The message pause

**What it does.** Gives a message the game moves on from by itself time
to be read. Every line of a fight ("... ATTACKS ... HITTING FOR 6 POINTS
OF DAMAGE"), a flashed warning, and a scripted line the game pauses after
stand for the game's pause, a quarter of a second at the game speed every
save starts with, and on the machines the game was written for the
drawing that followed made it a few seconds. At the 386 setting there is
next to no drawing, and a fight's lines go by twice a second. With the
message pause on, each of those pauses lasts at least a second and a half
and any key ends it: the key is used up ending the pause, so it does not
also answer whatever comes next.

**In Pools of Darkness** a line saying that a figure goes down stands as
long as the rest (its sound plays to its end either way), and a script's
own pause is lengthened for the first wait after a line it printed; the
steps of a walk a script takes the party on keep their pace. The bar you
last answered stays on the bottom line until the next one is drawn, as it
does without the seam, so it stands there as long as the message.

**In Death Knights of Krynn** and **in Treasures of the Savage Frontier** it
is the same as in Pools of Darkness.

**In The Dark Queen of Krynn** it is the same for a fight's lines and for a
script's. A picture's frames, a shot landing, a figure falling and a count
that runs in the text box keep their own beat.

**In Gateway to the Savage Frontier** it is the same as in Pools of Darkness.

**How you turn it on.** `--seam message-pause`, or its toggle in the
panel. The length is the seam's number, in milliseconds, from 0 to
10,000 in the panel's steps of 250: `--setting message-pause=2500`, the
number beside its toggle, or `setting message-pause 2500` in the config
file. 0 keeps the game's own length and only adds the key.

**What it will not do.** Slow anything else. The game's own speed
setting (Encamp, Alter, Speed) slows the walk and every animation with
the messages; this leaves them alone, and a game speed longer than the
number is left as you set it. A monster's approach keeps its own beat,
and so does a death in a fight, whose pause is how long its sound plays.
When the game goes straight from a line of its own into the encounter
menu (COMBAT, WAIT, FLEE...), which would wipe the line as soon as it is
typed, the message pause waits the same length first, and a key ends
that wait too. Any other line the game replaces with no pause at all is
not given one.

## Story mode

**What it does.** Gives you a choice, in the game itself: play as the game
was made, or in *story mode*, with gentler fights, for a player who is here
for the story. **Until you choose it, nothing changes.**

- **When a new party sets out**, a page says what story mode is and that you
  can change your mind at any time, and asks `Play in story mode?`. `No` is
  lit, and `No` or Escape is the regular game. A party already on its way is
  not asked.
- **At any camp**, `Encamp`, `Alter`, `Mode` says whether story mode is on and
  asks whether to turn it off, or on.

In story mode, in a fight, every blow that lands on your party takes half its
points, and every blow your party lands takes double. A fight is shorter and
costs less, and it is still a fight: a hit is never less than one point, a
badly chosen battle can still be lost, and nothing else about the enemy is
different. Every game has it.

A blow is anything that takes hit points: a weapon, an arrow, a fireball, a
dragon's breath. Half is taken after the saving throw, and rounds up. The
line the game writes says the points that were really taken.

**Who counts as your party.** Everyone fighting beside you, companions and
monsters you have charmed included, and a member of the party an enemy has
charmed: hitting your own friend to stop them does half. Your own fireball
does half to a friend who stands in it, too.

**How you get the choice.** `--seam story-mode`, or its toggle in the panel.
Off, the game asks nothing and `Mode` is not on the bar.

**Where it is remembered.** Beside the saved game, in `AFMODE<L>.DAT`, on the
one flag the automap and the journal use (`--save-sidecars`,
`docs/hosts.md` §2b): a game you load plays the way it was saved, and nothing
is written into the save itself. Without that flag the choice lasts until the
machine stops, through whatever you load, and the regular game is what the
next run starts with. A game saved before there was a choice plays the regular
game.

**What it will not do.** Protect you from what is not hit points: a hold, a
sleep, a charm, a poison that kills, a gaze that turns to stone and a level
drained are what they were, and so is the single blow that slays someone held
helpless, for you and for them. It keeps nobody from dying. Outside a fight
it does nothing: a trap or a fall in the story costs what it costs. A blow is
doubled to 255 points at most, which is more than anything in the games has
to lose.

The later games have a difficulty setting of their own, which this leaves
alone; the two can be used together.

## The smooth view

**What you see.** In Pool of Radiance, Curse of the Azure Bonds, Secret of
the Silver Blades and Pools of Darkness the street fills its panel, without
the second border round it, and it moves: a turn turns and a step walks,
in about a third of a second. You see five squares ahead instead of three.
The walls are the game's own pictures of them, every pixel a hard block of
one colour, drawn as finely as your window or your screen can: a line stays a
line however slowly it passes, and nothing is smoothed over. Where the game
paints the ground, a ceiling or a sky, the ground lies still under your feet,
the ceiling above you, and the sky, its clouds, its mountains and its sun go
round as you turn.

**What it does not change.** The party is where the game put it from the
moment you press the key, and the next key counts at once: hold one down and
the picture hurries after you. A figure that stands in the street is the
game's, a little larger. A portrait, the camp, a shop and the game's
overhead map are the game's own, in the frame they always had; in the
wide picture the street goes on at both sides of them.

**How you turn it on.** It is on. Its toggle in the panel turns it off, and
so does `--no-seam smooth-view`; the choice is remembered. It works with
widescreen or without.

**How it knows.** It reads the map, the walls and the party's square where
the game keeps them, draws the game's own view from them the game's own way,
and compares that with the window on the screen, pixel for pixel. What
matches is a street, and what does not is left to the game.

## Widescreen

**What you see.** In the same four games the picture is 16:9: 424 pixels wide
where the game's is 320, each a fifth taller than it is wide, which is the
shape the displays of the time gave them. Nothing is stretched. What is added:

- **a fight** shows eleven squares across and a bit of the next at each
  side, where it showed seven: the same ground and the same figures, those
  the game had and did not show among them;
- **the overland** of Pool of Radiance shows nine squares and a bit where it
  showed five; with the explored overlay on, the new ones have the same fog.
  The other three travel over a picture, and it stands in the middle;
- **the street** has a panel nearly twice as wide, which the smooth view
  fills. With the smooth view off the game's own view stands in the middle;
- **every other boxed screen** grows to the right, with what stood at its
  right edge still there. The title pictures stand in the middle.

**How you turn it on.** It is on. Its toggle in the panel turns it off, and
so does `--no-seam widescreen`; the choice is remembered, and without it the
window is the shape it always was. On the desktop you can drag the window to
any size while you play: between 4:3 and 16:9 the picture fills it, and a
narrower window shows that much less at the sides. A site that plays the game
may make the picture a little narrower too, where your screen has no room for
all of it.

## Fast-forward

**What it does.** Press `` ` ``, the key above Tab, and the game runs
faster: for a long fight, a rest or a walk. Press it again and it is at its
own pace at once. It is silent meanwhile, and the desktop window says how
fast it is going in its corner. Every game has it, and nothing in the game
changes: a fight hurried like this is the same fight.

It is this emulator's own control and not something added to the game, so
it is in no list of seams on the desktop's command line and needs no
particular game loaded.

**How you turn it on.** On the desktop, `--fast-forward 4`, its row at the
foot of the panel, or `fast-forward on` in the config file. On the web, the
box under the panel, with a button beside it for a screen that has no such
key. The factor is 2 to 6 times and 4 to begin with; a computer that cannot
keep up runs as fast as it can.

**What it will not do.** Run you into a fight: when one starts, the game is
back at its own pace, and you press the key again to hurry the fight. Nor
past a line you meant to read, if the message pause is on: a line it holds
up outside a fight stands as long as it would have. While
fast-forward is on the game does not get that key; it has no use for it but
in a name or an answer you type, and off, it is the game's.

## The fanfare

**What it does.** Plays a short piece on the Tandy sound chip as soon as
the boot's loading is done, one piece for each game; each was written for
this project, and nothing in either is the game's. It plays at the same
tempo at every speed setting, and a key that hurries the titles along
does not stop it.

- **Pool of Radiance**: about thirty-one seconds. The game is silent from
  the end of `LOADING...PLEASE WAIT` to its first sound in play, so the
  piece plays on through the publisher's logo, the title and the credits
  and into the menus.
- **Curse of the Azure Bonds**: *Five Sigils*, in D minor, about
  thirty-nine seconds. The game sounds once in its titles, at their
  fourth picture, and the piece plays on over it: that one sound is not
  heard while the piece plays, and the piece plays to its end.

**How you turn it on.** `--seam fanfare`, or its toggle in the panel. It
takes effect at the next boot, because the end of the loading is where
it starts. Switched off while it plays, it stops there and then, and the
chip goes quiet.

**What it will not do.** Play over the game. The first sound the game
makes, a footstep or a door, ends the piece for good (Curse's title
sound, above, is the one exception), and so does the
game's sound being turned off (Ctrl-S). It plays only through the Tandy
chip, which is how every copy is started here.

## The text faces

**What they do.** Redraw the game's lettering in a face of your choice,
in place of its own, everywhere it puts text on the screen: menus,
the character sheet, the message panel, the journal reader. Two faces,
both drawn for this project on the game's own eight-by-eight grid:
**`font-sans`**, a plain bold sans with two-pixel strokes and a slashed
zero, and **`font-chisel`**, the same face with every stroke cut at an
angle as if by a broad pen. Each letter sits in its cell where the game's
own do, a blank column on its left and a blank row beneath, so a
selection's block keeps its margin. Only the letters, the digits and the
punctuation change. The frame pieces, the blocks and the runes the game
keeps in the same table stay its own, and the game still draws only
capitals, because that is all it asks for.

**How you turn one on.** `--seam font-sans` or `--seam font-chisel`; a
toggle each in the panel. They are alternatives: turning one on turns the
other off.

**When it shows.** At the next character the game draws. Text already on
the screen keeps the face it was drawn in until the game draws it again,
which on most screens is the next key you press.

**What else follows it.** Screen text (`docs/hosts.md` §10) reads the
screen in whichever face is on, and the automap's zone label is lettered
in it.

**What it will not do.** Touch the game's own font: the seam changes each
row of a glyph as the game reads it, so off is the game's own lettering
again.

## The debug cheats

**What they do.** `cheat-invulnerable` (the party takes no damage; a
level drained is not damage, and still goes),
`cheat-kill-all` (every enemy takes 120 damage, when pulled),
`cheat-wound-party` (the whole party drops to one hit point, when pulled
at camp). Each writes through the path the program's own routines use.

**How you turn them on.** `--seam cheat-…`; the last two are pulled
(`--pull`, or the button beside the toggle) rather than left on.

**Where.** Every game: they are the first seams a game gets,
because driving its fights and camps is what they are for.

**What they are.** Test tooling, not a player feature.
`cheat-wound-party` exists so the Encamp Fix could be driven on a hurt
party. The numbers 120 and one hit point per member per day are chosen,
not measured.

## What is not here

A toggle panel and guided onboarding are M6 (#265). Save and roster
management was withdrawn from v1 (#176). Open gaps in the enhancements
above: #270, #312.
