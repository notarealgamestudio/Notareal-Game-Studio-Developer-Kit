/* Feature: Inventory - the eight behaviours a player exercises, driven through the same keys the game reads.
 * 1 open, 2 move between slots, 3 select an item, 4 use an item, 5 remove a used-up consumable,
 * 6 close, 7 reopen, 8 verify the saved inventory state.
 * Run from ds/tools: node ../tests/test_inventory.js
 */
const A = require('../kit/nrarcade.js');
require('../kit/nr3d_rpg.js');   // registers the rpg3d mode
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const mk = (seed) => { const g = A.create('rpg3d', {}, { seed: seed || 2 }); g.step({}); g.start(); return g; };
const press = (g, n) => { g.step({ [n]: 1 }); g.step({}); };
const ids = g => g.inv.slots().map(sl => sl.id);

/* ---------------------------------------------------------------- 1. open inventory */
let g = mk();
t('1 inventory starts closed', g.inv.state().open === false && g.s.menu === null);
press(g, 'i');
t('1 I opens the inventory', g.inv.state().open === true && g.s.menu.tab === 1);
t('1 opening lists every carried slot', ids(g).join(',') === 'pistol,bat,stim,radx,bullets,soda');
t('1 cursor starts on the first slot', g.inv.state().cursor === 0);

/* ---------------------------------------------------------------- 2. move between slots */
press(g, 'ArrowDown');
t('2 Down moves to the next slot', g.inv.state().cursor === 1);
press(g, 'ArrowUp');
t('2 Up moves back', g.inv.state().cursor === 0);
press(g, 'ArrowUp');
t('2 Up stops at the first slot', g.inv.state().cursor === 0);
for (let i = 0; i < 10; i++) press(g, 'ArrowDown');
t('2 Down stops at the last slot', g.inv.state().cursor === ids(g).length - 1);
g.inv.move(-99);
t('2 moving past the start clamps instead of wrapping', g.inv.state().cursor === 0);

/* ---------------------------------------------------------------- 3. select an item */
g.inv.select(0);
t('3 select moves the cursor to a slot', g.inv.state().cursor === 0);
const stim = g.inv.select(ids(g).indexOf('stim'));
t('3 select an item', !!stim && stim.id === 'stim' && stim.kind === 'item');
t('3 selection carries the stack', stim.count === 2 && stim.usable === true && stim.quest === false);
t('3 the cursor follows the selection', g.inv.state().cursor === 2);
const gun = g.inv.select(0);
t('3 weapons are slots too and report their equipment state', gun.kind === 'weapon' && gun.name === 'Pipe pistol' && gun.equipped === true);
t('3 quest items are not usable', (() => { g.api.give('chip'); const i = ids(g).indexOf('chip'); return i >= 0 && g.inv.select(i).usable === false; })());

/* ---------------------------------------------------------------- 4. use an item */
g.inv.select(ids(g).indexOf('stim'));
g.s.hp = 10;
press(g, 'z');
t('4 Z uses the selected item', g.s.hp === 55);
t('4 using takes one from the stack', g.s.inv.stim === 1 && g.inv.select(2).count === 1);
t('4 using shows its effect', /\+45 HP/.test(g.s.msg));

/* ---------------------------------------------------------------- 5. remove a consumable item */
press(g, 'z');
t('5 using the last one empties the stack', g.s.inv.stim === 0);
t('5 the empty slot is removed', ids(g).indexOf('stim') < 0);
t('5 other slots are untouched', g.s.inv.bullets === 36 && g.s.inv.soda === 1 && ids(g).join(',') === 'pistol,bat,radx,bullets,soda,chip');
t('5 the cursor still points at a real slot', !!g.inv.slots()[g.inv.state().cursor]);
t('5 a quest item cannot be used and stays', (() => { const i = ids(g).indexOf('chip'); const r = g.inv.use(i); return r.ok === false && g.s.inv.chip === 1; })());

/* ---------------------------------------------------------------- 6. close inventory */
press(g, 'x');
t('6 X closes the inventory', g.s.menu === null && g.inv.state().open === false);

/* ---------------------------------------------------------------- 7. reopen inventory */
press(g, 'i');
t('7 I reopens the inventory', g.inv.state().open === true && g.s.menu.tab === 1);
t('7 the used-up item is still gone', ids(g).indexOf('stim') < 0);
t('7 the cursor restarts on the first slot', g.inv.state().cursor === 0);

/* ---------------------------------------------------------------- 8. verify saved inventory state */
const snap = JSON.parse(JSON.stringify(g.inv.save()));
t('8 the save is versioned and JSON-safe', snap.v === 1 && snap.inv.bullets === 36 && !('stim' in snap.inv));
const sodaIdx = ids(g).indexOf('soda');
g.inv.select(sodaIdx);
const hp0 = g.s.hp, rads0 = g.s.rads;
press(g, 'z');
t('8 using changes the live inventory', g.s.inv.soda === 0 && g.s.hp === Math.min(g.s.maxHp, hp0 + 10) && g.s.rads === rads0 + 4);
const r = g.inv.load(snap);
t('8 load accepts the save', r.ok === true);
t('8 load restores every stack', g.s.inv.soda === 1 && g.s.inv.bullets === 36 && !('stim' in g.s.inv) && g.s.inv.chip === 1);
t('8 load restores slot order', ids(g).join(',') === 'pistol,bat,radx,bullets,soda,chip');
t('8 load keeps the cursor inside the slots', g.inv.state().cursor < ids(g).length);
press(g, 'x'); press(g, 'i');
t('8 saved state survives close and reopen', ids(g).join(',') === 'pistol,bat,radx,bullets,soda,chip' && g.s.inv.soda === 1);
t('8 load refuses a foreign or missing save', g.inv.load({ v: 99, inv: {} }).ok === false && g.inv.load(null).ok === false && g.inv.load('nope').ok === false);
t('8 load drops unknown items and bad counts', (() => {
    const before = ids(g).join(',');
    const lr = g.inv.load({ v: 1, inv: { stim: 2, nope: 5, bullets: -3, soda: 1.9 }, order: ['stim', 'nope'] });
    return lr.ok === true && g.s.inv.stim === 2 && g.s.inv.soda === 1 && !('nope' in g.s.inv) && !g.s.inv.bullets && ids(g).join(',') === 'pistol,stim,soda';
})());
t('8 an empty inventory reports itself', (() => { g.inv.load({ v: 1, inv: {}, order: [], weapons: ['bat'] }); return g.inv.state().count === 1 && g.inv.use(0).ok === true; })());

/* ---------------------------------------------------------------- write-through: dropping to zero from any slot */
g = mk();
g.inv.open();
const bulletsIdx = ids(g).indexOf('bullets');
g.inv.select(bulletsIdx);
t('ammo slots are not consumables', g.inv.use(bulletsIdx).ok === false && g.s.inv.bullets === 36);
g.s.inv.soda = 1;
g.inv.select(ids(g).indexOf('soda'));
g.inv.use();
t('using the only soda removes it in one press', g.s.inv.soda === 0 && ids(g).indexOf('soda') < 0);

/* ---------------------------------------------------------------- a use that cannot help must not eat the item (same rule as the DS core) */
g = mk(); g.inv.open();
const si = ids(g).indexOf('stim');
g.inv.select(si);
const wasted = g.inv.use(si);
t('a stimpak at full health is refused, not wasted', wasted.ok === false && /wasted|No effect/.test(wasted.msg) && g.s.inv.stim === 2);
g.s.hp = 40;
g.inv.select(ids(g).indexOf('stim'));
t('a stimpak at 40 HP heals and is consumed', g.inv.use().ok === true && g.s.hp === 85 && g.s.inv.stim === 1);
g.s.inv.radaway = 1; g.s.invOrder.push('radaway'); g.s.rads = 0;
g.inv.select(ids(g).indexOf('radaway'));
const noRads = g.inv.use();
t('radaway with no rads is refused and kept', noRads.ok === false && g.s.inv.radaway === 1);
g.s.rads = 200;
g.inv.select(ids(g).indexOf('radaway'));
t('radaway with rads works and is consumed', g.inv.use().ok === true && g.s.rads === 80 && g.s.inv.radaway === 0);

console.log(ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
