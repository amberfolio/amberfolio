// SPDX-License-Identifier: AGPL-3.0-only
//
// The key card (#427), run by `smoke.mjs` as one of its sections and kept in
// its own file (#682). The table is `hosts/common`'s and `key_card_test.cpp`
// holds its shape. What is checked here is the crossing and the page's half:
// the JSON comes out of linear memory whole, every row says something, every
// seam a row names is a seam this module carries, and the rule that shows a
// seam's rows only while the seam is on does so, which is the rule the
// desktop host applies in C++ to the same table.

import {
  Machine,
  AF_OK,
  readKeyCard,
  keyCardProgram,
  keyCardLegend,
  visibleKeyCard,
} from './host.mjs';

export function checkKeyCard({ module, problems }) {
  const check = (condition, message) => {
    if (!condition) problems.push(message);
  };

  const card = readKeyCard(module);
  check(card.contexts.length > 0, 'the key card came across with no contexts');
  check(typeof card.legend === 'string' && card.legend !== '', 'the key card has no legend');
  const seen = new Set();
  let rows = 0;
  for (const context of card.contexts) {
    // A screen two programs share is a context once for each: an id is
    // unique within one program's card.
    const named = `${context.id}/${context.program ?? ''}`;
    check(!seen.has(named), `the key card names ${named} twice`);
    seen.add(named);
    check(
      ['both', 'desktop', 'page'].includes(context.shell),
      `${context.id} is for the shell ${JSON.stringify(context.shell)}`,
    );
    check(context.title !== '' && context.rows.length > 0, `${context.id} has no title or no rows`);
    for (const row of context.rows) {
      rows += 1;
      check(
        row.keys !== '' && row.does !== '' && typeof row.seam === 'string',
        `a row of ${context.id} is missing a word: ${JSON.stringify(row)}`,
      );
    }
  }

  // The seams a row names are ones this module carries.
  const machine = new Machine(module);
  check(machine.attachReferenceDevices() === AF_OK, 'attaching the reference devices failed');
  machine.reset();
  const carried = new Set(machine.seamList().map((seam) => seam.id));
  machine.destroy();
  for (const context of card.contexts) {
    for (const row of context.rows) {
      check(
        row.seam === '' || carried.has(row.seam),
        `the key card names the seam ${row.seam}, which this module does not carry`,
      );
    }
  }

  // With nothing on, the card is the program as it is: no seam's row and
  // no context made of nothing else, and none of the desktop's own.
  const none = visibleKeyCard(card, 'page', () => false);
  check(
    none.every((context) => context.rows.every((row) => row.seam === '')),
    'a seam row was shown with every seam off',
  );
  check(!none.some((context) => context.id === 'journal'), 'the journal context showed with the seam off');
  check(!none.some((context) => context.shell === 'desktop'), "the desktop's keys were shown to the page");
  check(none.some((context) => context.shell === 'page'), "the page's own key was not shown to the page");
  // Turn one on and its rows and only its rows arrive.
  const journal = visibleKeyCard(card, 'page', (id) => id === 'journal');
  check(journal.some((context) => context.id === 'journal'), 'the journal context did not show with the seam on');
  check(
    journal.every((context) => context.rows.every((row) => row.seam === '' || row.seam === 'journal')),
    "another seam's row was shown with only the journal on",
  );
  check(
    visibleKeyCard(card, 'desktop', () => true).some((context) => context.id === 'desktop'),
    "the desktop's own keys were not shown to the desktop",
  );

  // A program's rows follow the program (#556): the card names the
  // programs it knows, the baseline first, and a context or a row that
  // names one is shown for that one only.
  const programs = card.programs ?? [];
  check(
    programs.length === 10 &&
      programs[0].word === 'pool' &&
      programs[1].word === 'curse' &&
      programs[2].word === 'blades' &&
      programs[3].word === 'pools' &&
      programs.slice(4).map((p) => p.word).join() ===
        'champions,knights,queen,gateway,treasures,tithe',
    `the key card's programs are ${JSON.stringify(programs)}`,
  );
  check(
    programs.every((program) => /^[0-9a-f]{64}$/.test(program.fingerprint)),
    'a program on the key card has no fingerprint',
  );
  const words = new Set(programs.map((program) => program.word));
  for (const context of card.contexts) {
    check(
      context.program === '' || words.has(context.program),
      `${context.id} is for the program ${JSON.stringify(context.program)}`,
    );
    for (const row of context.rows) {
      check(
        row.program === '' || words.has(row.program),
        `a row of ${context.id} is for the program ${JSON.stringify(row.program)}`,
      );
    }
  }
  check(
    keyCardProgram(card, programs[1]?.fingerprint) === 'curse' &&
      keyCardProgram(card, programs[1]?.fingerprint.toUpperCase()) === 'curse',
    "a program's fingerprint did not name its word",
  );
  check(
    keyCardProgram(card, null) === '' && keyCardProgram(card, '0'.repeat(64)) === '',
    'a program the card does not know was given a word',
  );
  const everything = () => true;
  const has = (contexts, id) => contexts.some((context) => context.id === id);
  const shownFor = (word) => visibleKeyCard(card, 'page', everything, word);
  const pool = shownFor('pool');
  const curse = shownFor('curse');
  const blades = shownFor('blades');
  const pools = shownFor('pools');
  check(has(pool, 'wilderness') && !has(pool, 'journey'), "the baseline's card is not its own");
  check(
    has(curse, 'journey') && !has(curse, 'wilderness'),
    "Curse's card shows a wilderness it does not have, or no journey",
  );
  // Secret of the Silver Blades: its own screens, Notes among them, and with
  // every seam on only the message pause's rows, the automap's, the
  // journal's and modern-controls' three, the party menu's letters, the
  // number row at its picker and the selection's block on the bars' card.
  check(
    has(blades, 'explore') && has(blades, 'combat') && !has(blades, 'wilderness') &&
      !has(blades, 'journey') && has(blades, 'journal'),
    "Secret of the Silver Blades' card is not its own",
  );
  check(
    blades.every((context) =>
      context.rows.every(
        (row) =>
          row.seam === '' ||
          row.seam === 'message-pause' ||
          row.seam === 'automap' ||
          row.seam === 'journal' ||
          (row.seam === 'modern-controls' &&
            (context.id === 'menu' || context.id === 'bars')),
      ),
    ),
    "Secret of the Silver Blades' card shows a seam's key it does not take",
  );
  // Pools of Darkness: its own screens, the overland it walks among them,
  // and modern-controls' keys everywhere but there and in a fight.
  check(
    has(pools, 'explore') && has(pools, 'overland') && has(pools, 'fields') &&
      has(pools, 'journal') && !has(pools, 'wilderness') && !has(pools, 'journey'),
    "Pools of Darkness' card is not its own",
  );
  check(
    pools.every((context) =>
      context.rows.every(
        (row) =>
          row.seam === '' ||
          row.seam === 'message-pause' ||
          row.seam === 'automap' ||
          row.seam === 'journal' ||
          (row.seam === 'modern-controls' &&
            context.id !== 'overland' && context.id !== 'combat'),
      ),
    ),
    "Pools of Darkness' card shows a seam's key it does not take",
  );
  // Each program's note under the card: the baseline's for the first two
  // and for an unknown program, its own for the other two.
  check(
    keyCardLegend(card, 'pool') === card.legend &&
      keyCardLegend(card, 'curse') === card.legend &&
      keyCardLegend(card, '') === card.legend &&
      keyCardLegend(card, 'another') === card.legend &&
      typeof programs[2]?.legend === 'string' &&
      keyCardLegend(card, 'blades') === programs[2].legend &&
      keyCardLegend(card, 'blades') !== card.legend &&
      typeof programs[3]?.legend === 'string' &&
      keyCardLegend(card, 'pools') === programs[3].legend &&
      keyCardLegend(card, 'pools') !== card.legend &&
      keyCardLegend(card, 'pools') !== keyCardLegend(card, 'blades'),
    "a program's note under the key card is not its own",
  );
  for (const [word, shown] of [
    ['pool', pool],
    ['curse', curse],
    ['blades', blades],
    ['pools', pools],
    ...['champions', 'knights', 'queen', 'gateway', 'treasures'].map((word) => [word, shownFor(word)]),
  ]) {
    // One context of an id for a program: the page keys its DOM on it.
    const ids = shown.map((context) => context.id);
    check(new Set(ids).size === ids.length, `the card for ${word} shows one id twice`);
    check(
      shown.every(
        (context) =>
          (context.program === '' || context.program === word) &&
          context.rows.every((row) => row.program === '' || row.program === word),
      ),
      `the card for ${word} shows another program's row`,
    );
    // One key, one row: where the two programs differ on a key each has
    // a row for it, and a player is shown one.
    for (const context of shown) {
      const keys = context.rows.map((row) => row.keys);
      check(
        new Set(keys).size === keys.length,
        `the card for ${word} lists a key twice in ${context.id}`,
      );
    }
    // A screen both programs have says something for each.
    for (const context of card.contexts) {
      if (context.program === '' && context.shell !== 'desktop') {
        check(has(shown, context.id), `the card for ${word} has nothing in ${context.id}`);
      }
    }
  }
  // No program, and one the card does not know: the baseline's card.
  const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
  check(same(visibleKeyCard(card, 'page', everything), pool), 'with no program the card is not the baseline\'s');
  check(same(visibleKeyCard(card, 'page', everything, ''), pool), "an unknown program's card is not the baseline's");
  // And a card from a build that named no program is shown whole, as it
  // always was.
  const older = {
    legend: card.legend,
    contexts: card.contexts.map((context) => ({
      id: context.id,
      title: context.title,
      shell: context.shell,
      rows: context.rows.map((row) => ({ keys: row.keys, does: row.does, seam: row.seam })),
    })),
  };
  check(
    visibleKeyCard(older, 'page', everything).length ===
      card.contexts.filter((context) => context.shell !== 'desktop').length,
    'a card that names no program lost a context',
  );
  console.log(
    `smoke: key card of ${card.contexts.length} contexts and ${rows} rows, ` +
      `${pool.length} shown for ${programs[0]?.word}, ${curse.length} for ${programs[1]?.word}, ` +
      `${blades.length} for ${programs[2]?.word} and ${pools.length} for ${programs[3]?.word}`,
  );
}
