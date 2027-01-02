// SPDX-License-Identifier: AGPL-3.0-only
//
// The toggle panel's model, in the page (#383).
//
// One panel on both hosts, the same five facts in the same order and in
// the same words: **name, state, fired, reason, gate**. The desktop half
// is `hosts/sdl/src/seam_panel.{h,cpp}`, which argues each of the five
// and why `fired` is a number; this is the browser's, and the two are
// deliberately spelled the same so that a player who reads a forum post
// about one is reading about the other.
//
// Which seams are rows is the same on both too: the loaded program's
// (`panelLists()`), so a game's panel does not carry the other game's
// enhancements as rows nobody can tick.
//
// DOM-free, like host.mjs and persist.mjs and for their reason: `ctest
// --preset wasm` imports this under node, where there is no `document`.
// The row, the stored choice and what a refusal costs are plain
// functions here; `app.mjs` turns rows into a table and is the only part
// a test cannot reach.
//
//
// Off by default has to survive persistence
// -----------------------------------------
//
// `storedSeams()` is where that lives. A record that is not an array of
// strings — missing, `null`, a number, an object an older build wrote, a
// string somebody hand-edited into the database — is **no choice**, and
// no choice is every seam off. There is no reading of a stored value
// that means "leave the defaults alone and inherit whatever is on",
// because the default *is* off and a player who has never opened this
// panel must find it that way (CLAUDE.md's fidelity invariant).
//
// **Except the two seams about the picture** (#718, #719), which act on
// nothing in the machine and which a page has on for a player who never
// said. `startingSeams()` is the rule, and what is remembered about one of
// them is that it was turned off: `persist.mjs`'s `seams-off` record, read
// by the same `storedSeams()`, so that a record that is missing or is not a
// list of names is no choice, and no choice is on. The `seams` record never
// names either. Every shell that serves this page gets both records' rules
// from here.
//
// And a choice that is stored is applied through the same `seamEnable()`
// a click takes, with the refusal reported — never by assuming it took.
// `applyStoredSeams()` is that, and it answers what was refused so the
// page can say so: a remembered seam this program has no addresses for
// is a row with a reason on it, not a silent nothing and not a launch
// that stops.

import { AF_OK, AF_SEAM_OFF, AF_SEAM_ON, AF_SEAM_UNAVAILABLE } from './host.mjs';

/// The columns, in order, as `{ key, heading, numeric }`.
///
/// A table rather than five hand-written cells so that the page and this
/// file cannot disagree about how many there are, and `numeric` is what
/// puts `fired` under a right-aligned heading — the point of the number
/// (#131, #163) is that a reader spots a zero among the others, which a
/// ragged column defeats.
export const PANEL_COLUMNS = Object.freeze([
  { key: 'id', heading: 'seam', numeric: false },
  { key: 'state', heading: 'state', numeric: false },
  { key: 'fired', heading: 'fired', numeric: true },
  { key: 'reason', heading: 'reason', numeric: false },
  { key: 'gate', heading: 'waits for', numeric: false },
]);

/// What core says for a seam that waits on no document. Mapped to `-`
/// so the column reads the way the desktop panel's does; every seam in
/// this build says it, and will until #384's document control lands.
const NO_GATE = 'no document';

/// The five facts about one seam, out of a `Machine.seamList()` row.
///
/// The spellings are the desktop panel's, character for character:
/// `off` / `on armed` / `on inert` / `unavailable`, a `fired` that is a
/// number, core's own word for a reason and `-` for none.
///
/// A seam about the picture has nothing that could run, so its row is `on`
/// and `-`: an `armed` and a zero there would be the words of a failure over
/// the two seams that cannot have one.
///
/// **The reason is never paraphrased.** A panel that showed `off` where
/// core said `document_not_presented` would be throwing away the part a
/// player can act on, which is the whole complaint #383 was filed over.
export function panelRow(seam) {
  const on = seam.state === AF_SEAM_ON;
  const available = seam.state !== AF_SEAM_UNAVAILABLE;
  let state = 'off';
  if (seam.state === AF_SEAM_UNAVAILABLE) state = 'unavailable';
  // The two claims an enabled seam can make, and they are different:
  // `armed` says at least one of its points can act, `inert` says no
  // module its points live in is resident yet (#477).
  else if (on && seam.view) state = 'on';
  else if (on) state = seam.armed ? 'on armed' : 'on inert';
  const reason = !seam.reason || seam.reason === 'none' ? '-' : seam.reason;
  const gate = !seam.gate || seam.gate === NO_GATE ? '-' : seam.gate;
  // `seam_reading_text()`'s sentence without the ` - ` it arrives with:
  // the panel supplies its own separator, exactly as the desktop one
  // does.
  const reading = (seam.reading ?? '').startsWith(' - ')
    ? seam.reading.slice(3)
    : (seam.reading ?? '');
  return {
    id: seam.id,
    about: seam.about,
    state,
    fired: seam.view ? '-' : Math.round(seam.fired ?? 0),
    reason,
    gate,
    reading,
    on,
    available,
    startsOn: Boolean(seam.startsOn),
    trigger: Boolean(seam.trigger),
    // The seam's one number (#531), or null: `{ name, unit, minimum,
    // maximum, step, initial, value }` exactly as `seamList()` gave it.
    setting: seam.setting ?? null,
  };
}

/// A number typed into a seam's setting box, as the value to set, or
/// null for an entry that is not one: empty, not a whole number, or
/// outside the setting's bounds. Null is what snaps the box back to the
/// value the seam has; core would refuse the same entries (`AF_INVALID`),
/// and this answers first so the page never asks it to.
export function settingEntry(setting, text) {
  if (!setting) return null;
  const trimmed = String(text ?? '').trim();
  if (!/^\d+$/.test(trimmed)) return null;
  const value = Number(trimmed);
  if (value < setting.minimum || value > setting.maximum) return null;
  return value;
}

/// What a stored record of seam numbers means, fail-closed like
/// `storedSeams()`: an object from seam id to a whole number, or **null
/// for no choice**. Anything else — an array, a string, an entry that is
/// not a non-negative integer — is no choice, and no choice leaves every
/// seam at its initial.
export function storedSeamSettings(value) {
  if (value === null || typeof value !== 'object' || Array.isArray(value)) return null;
  const chosen = {};
  for (const [id, number] of Object.entries(value)) {
    if (id === '' || !Number.isInteger(number) || number < 0) return null;
    chosen[id] = number;
  }
  return chosen;
}

/// The seam numbers a player has moved off their initial, as the record
/// to store, or null when none has — so that a player who put every
/// number back leaves the record a player who never touched one has,
/// `seamsToStore()`'s one meaning of the default.
export function seamSettingsToStore(rows) {
  const chosen = {};
  for (const row of rows) {
    if (row.setting && row.setting.value !== row.setting.initial) {
      chosen[row.id] = row.setting.value;
    }
  }
  return Object.keys(chosen).length === 0 ? null : chosen;
}

/// A stored record of seam numbers applied to a machine, through the
/// same `setSeamSetting()` the panel's box takes. Answers `{ set,
/// refused }`: `{ id, value }` for each that took, and the ids this
/// build refused — no such seam, one that takes no number, a value
/// outside its bounds. A refusal is dropped quietly, the way a stale
/// seam choice costs a run nothing.
export function applyStoredSeamSettings(machine, chosen) {
  const set = [];
  const refused = [];
  for (const [id, value] of Object.entries(chosen ?? {})) {
    if (machine.setSeamSetting(id, value)) set.push({ id, value });
    else refused.push(id);
  }
  return { set, refused };
}

/// What core says of a seam whose facts describe another program than
/// the one loaded (`machine::seam_reason::wrong_binary`).
const ANOTHER_PROGRAMS = 'wrong_binary';

/// Whether the panel lists a seam, out of a `Machine.seamList()` row.
///
/// **The panel lists the loaded program's seams** (#556), on both hosts
/// (`panel_lists()` in `hosts/sdl/src/seam_panel.h`). A seam that is
/// another game's is not a choice a player of this one has. Every other
/// reason stays on its row: a module not loaded yet and a document not
/// presented change while the program runs.
///
/// `programKnown` is whether this build recognizes the loaded program
/// (`Machine.edition()` answers a name). For one it does not, every seam
/// reads `wrong_binary` and every row is listed and says so, where an
/// empty panel would hide the one fact that player needs; with nothing
/// loaded the reason is `no_program` and every row is listed too.
export function panelLists(seam, programKnown) {
  return !programKnown || seam.reason !== ANOTHER_PROGRAMS;
}

/// The seams the panel lists, as rows.
export function panelRows(machine) {
  const programKnown = machine.edition() !== null;
  return machine
    .seamList()
    .filter((seam) => panelLists(seam, programKnown))
    .map(panelRow);
}

/// What a stored record means, fail-closed.
///
/// Answers an array of ids, or **null for no choice at all**. Anything
/// that is not an array of non-empty strings is no choice: a record from
/// a build that kept something else, a value a person put there by hand,
/// a `null` from a browser that keeps nothing. Duplicates are dropped
/// and the order the record gives is kept, because the order a player
/// turned them on in is the only order there is.
///
/// Null and `[]` are different answers and the page prints different
/// sentences for them — "you have never chosen" and "you chose none" —
/// but they turn on exactly the same seams, which is none.
export function storedSeams(value) {
  if (!Array.isArray(value)) return null;
  const ids = [];
  for (const entry of value) {
    if (typeof entry !== 'string' || entry === '') return null;
    if (!ids.includes(entry)) ids.push(entry);
  }
  return ids;
}

/// The rows as the player left them: core's, except that a seam they
/// switched off in the panel reads off from then on, though core has it on
/// a while longer.
///
/// A seam switched off with something of its own on the screen stays on,
/// stopping, until a point of its own has put the screen back
/// (docs/seams.md §3b, #657). For the automap that is its next key at the
/// party's bar; for `modern-controls` it is the next key at a menu (#665),
/// which can be as long as the player cares to look at the screen. The
/// ABI's row says on throughout and has no word for stopping, so a box
/// drawn from it comes back ticked half a second after it was unticked.
///
/// `leftOff` is the page's own note of what was switched off here and is
/// not off in core yet: a `Set` of ids, which this keeps. An id core now
/// says is off is taken out of it, so the next time that seam is on,
/// however it came on, its row is core's again.
export function rowsAsLeft(rows, leftOff) {
  for (const row of rows) {
    if (!row.on) leftOff.delete(row.id);
  }
  return rows.map((row) => (leftOff.has(row.id) ? { ...row, on: false } : row));
}

/// The seams to turn on though nobody named them (#718, #719), out of a
/// `Machine.seamList()` after the stored ones are on: every one that says it
/// starts on, that this program has, and that `off`, the `seams-off` record
/// as `storedSeams()` read it, does not name.
///
/// The machine turns nothing on by itself (`af_machine_seam_starts_on()`),
/// so a page that never asks this has neither. Ask it once, after the
/// program is loaded and before it runs, and hand the answer to
/// `applyStoredSeams()`. Not for a recording being verified, whose seams are
/// its own. The desktop's twin is `starting_seams()`
/// (hosts/sdl/src/seam_host.h).
export function startingSeams(seams, off) {
  const turnedOff = new Set(off ?? []);
  return seams
    .filter((seam) => seam.startsOn && seam.state === AF_SEAM_OFF && !turnedOff.has(seam.id))
    .map((seam) => seam.id);
}

/// The seams that are on right now, as the record to store, or null when
/// none is. Without the ones that start on, whose choice is
/// `seamsOffToStore()`'s.
///
/// Null rather than `[]` for a player who has turned everything back
/// off, so that the record they leave behind is the record a player who
/// never opened the panel has. There is one meaning of "off" and it does
/// not depend on how you got there.
///
/// `chosen`, `{ id, on }`, is the row a player has just toggled, stored as
/// they left it rather than as core has it: a seam switched off with
/// something of its own on the screen stays on, stopping, until a point of
/// its own has put the screen back (docs/seams.md §3b, #657), and the
/// choice is off all the same.
export function seamsToStore(rows, chosen = null) {
  const on = rows
    .filter((row) => !row.startsOn)
    .filter((row) => (chosen !== null && row.id === chosen.id ? chosen.on : row.on))
    .map((row) => row.id);
  return on.length === 0 ? null : on;
}

/// The seams that start on and are off right now, as the `seams-off` record
/// to store, or null when none is: both on is the record of a player who
/// never said.
///
/// `before` is that record as it was. What it says about a seam this program
/// does not have is kept: the panel never showed it, so nobody has changed
/// their mind about it. `chosen` is `seamsToStore()`'s.
export function seamsOffToStore(rows, before = null, chosen = null) {
  const shown = new Map(
    rows
      .filter((row) => row.startsOn && row.available)
      .map((row) => [
        row.id,
        chosen !== null && row.id === chosen.id ? chosen.on : row.on,
      ]),
  );
  const off = (before ?? []).filter((id) => !shown.has(id));
  for (const [id, on] of shown) {
    if (!on) off.push(id);
  }
  return off.length === 0 ? null : off;
}

/// A stored choice applied to a machine, through the same `seamEnable()`
/// a click takes.
///
/// Answers `{ on, refused }` — the ids that took, and `{ id, reason }`
/// for each that did not, with core's reason on it. A refusal is
/// reported and never fatal: a player who turned a seam on for one
/// program and has loaded another today gets a row with a reason, not a
/// page that will not come up. The desktop host makes the same
/// distinction between a remembered choice and a `--seam` flag
/// (hosts/sdl/src/launch_config.cpp).
export function applyStoredSeams(machine, ids) {
  const on = [];
  const refused = [];
  for (const id of ids ?? []) {
    if (machine.seamEnable(id) === AF_OK) {
      on.push(id);
      continue;
    }
    const after = machine.seamList().find((seam) => seam.id === id);
    refused.push({ id, reason: after?.reason ?? 'unknown_seam' });
  }
  return { on, refused };
}
