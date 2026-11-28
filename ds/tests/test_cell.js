/* COSMOS KEEPER Stage I: CELL - the workshop data model and the headless tide pool.
 * Normal paths and failure paths: every refusal here is one the DS side has to make too.
 */
const C = require('../kit/nrcell.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const W = C.workshop;
const near = (a, b) => Math.abs(a - b) < 1e-9;

/* ---------------- the Cell Workshop ---------------- */
const def = C.defaultBuild();
t('the default cell is a valid creation', W.validate(def).ok);
t('the default cell has a move part and a mouth', def.parts.some(p => C.PARTS[p.id].slot === 'move') && def.parts.some(p => C.PARTS[p.id].slot === 'mouth'));

const stDef = W.stats(def);
t('flagellum raises speed above the bare cell', stDef.speed > W.stats({ parts: [] }).speed);
t('the filter mouth raises plant feeding', near(stDef.plant, 0.65));
t('a bare cell can barely eat meat', W.stats({ parts: [] }).meat === 0.10);
t('a jaw gives meat feeding and a bite', (() => { const st = W.stats({ parts: [{ id: 'jaw' }] }); return near(st.meat, 0.60) && st.bite === 1; })());
t('a shell gives armour and costs speed', (() => { const st = W.stats({ parts: [{ id: 'shell' }] }); return near(st.armor, 0.60) && st.speed < W.stats({ parts: [] }).speed; })());
t('spikes give thorns', W.stats({ parts: [{ id: 'spikes' }] }).thorns === 1);
t('a toxin gland and an electric organ are weapons', W.stats({ parts: [{ id: 'toxin' }] }).toxin === 1 && W.stats({ parts: [{ id: 'shock' }] }).shock === 1);
t('complexity is the sum of part costs', W.stats({ parts: [{ id: 'shock' }, { id: 'shell' }, { id: 'frill' }] }).complexity === 5);
t('armour is capped below total immunity', W.stats({ parts: [{ id: 'shell' }, { id: 'shell' }, { id: 'shell' }] }).armor <= 0.9);
t('speed is capped', W.stats({ parts: new Array(8).fill({ id: 'flagellum' }) }).speed <= 2.6);
t('diet follows the parts: plant', W.stats({ parts: [{ id: 'filter' }, { id: 'filter' }] }).diet === 'plant');
t('diet follows the parts: meat', W.stats({ parts: [{ id: 'jaw' }, { id: 'jaw' }] }).diet === 'meat');
t('diet follows the parts: mixed', W.stats({ parts: [{ id: 'filter' }, { id: 'jaw' }] }).diet === 'mixed');

/* refusals */
t('a creation must be an object', !W.validate(null).ok && !W.validate([]).ok && !W.validate('cell').ok);
t('a creation needs a name', !W.validate({ name: '  ', parts: [{ id: 'flagellum' }] }).ok);
t('a name cannot be longer than the field', !W.validate({ name: 'X'.repeat(16), parts: [{ id: 'flagellum' }] }).ok);
t('a creation needs at least one part', !W.validate({ name: 'A', parts: [] }).ok);
t('a creation takes at most eight parts', !W.validate({ name: 'A', parts: new Array(9).fill({ id: 'frill' }) }).ok && W.validate({ name: 'A', parts: new Array(8).fill({ id: 'frill' }) }).ok);
t('an unknown part is refused by name', (() => { const v = W.validate({ name: 'A', parts: [{ id: 'laser' }] }); return !v.ok && /unknown part "laser"/.test(v.problems[0]); })());
t('an unknown colour is refused', !W.validate({ name: 'A', parts: [{ id: 'flagellum' }], color: 99 }).ok);
t('an unknown pattern is refused', !W.validate({ name: 'A', parts: [{ id: 'flagellum' }], pattern: 7 }).ok);

/* save / load */
const saved = W.save(def);
t('a valid creation saves with a version, kind and checksum', saved.ok && saved.record.v === 1 && saved.record.kind === 'cell' && /^[0-9a-f]+$/.test(saved.record.sum));
t('loading a save returns the same creation', (() => { const l = W.load(saved.record); return l.ok && JSON.stringify(l.build) === JSON.stringify(W.validate(def).clean); })());
t('a tampered checksum is refused', !W.load(Object.assign({}, saved.record, { build: { name: 'OTHER', parts: [{ id: 'flagellum' }], color: 0, pattern: 0 } })).ok);
t('an old save version is refused with a rebuild hint', (() => { const l = W.load(Object.assign({}, saved.record, { v: 0 })); return !l.ok && /version/.test(l.problems[0]); })());
t('a creature save is not a cell save', !W.load(Object.assign({}, saved.record, { kind: 'creature' })).ok);
t('a damaged build inside a save is refused', !W.load(Object.assign({}, saved.record, { build: { name: 'A', parts: [{ id: 'nope' }], color: 0, pattern: 0 } })).ok);
t('junk is refused', !W.load(null).ok && !W.load(42).ok);
t('sharing codes round-trip', (() => { const code = W.toCode(def), back = W.fromCode(code); return !!code && back.ok && back.build.name === W.validate(def).clean.name && back.build.parts.length === def.parts.length; })());
t('a bad sharing code is refused', !W.fromCode('only~three').ok && !W.fromCode('').ok);

/* ---------------- the tide pool ---------------- */
const g1 = C.create({ seed: 11 });
t('a pool starts playable with health, energy and food', g1.s.status === 'play' && g1.s.health > 0 && g1.s.energy > 0 && g1.s.food.length > 0);
t('the pool has prey and predators', g1.s.prey.length === C.DEFAULTS.prey && g1.s.predators.length === C.DEFAULTS.predators);
t('the cell starts small and with no mutations', g1.s.growth === 0 && g1.s.mutations === 0);

/* determinism */
const a = C.create({ seed: 5 }), b = C.create({ seed: 5 });
for (let i = 0; i < 200; i++) { const k = { tx: 120, ty: 100, down: 1 }; a.step(k); b.step(k); }
t('the same seed and inputs give the same run', JSON.stringify(a.snapshot()) === JSON.stringify(b.snapshot()));
const c = C.create({ seed: 6 }); for (let i = 0; i < 200; i++) c.step({ tx: 120, ty: 100, down: 1 });
t('a different seed places a different pool', JSON.stringify(c.s.food) !== JSON.stringify(a.s.food));

/* eating: put the food on the cell so the check is about the rule, not the steering */
const g2 = C.create({ seed: 3 });
g2.s.energy = 40;                      /* a full cell cannot eat more energy: start hungry, like a real one */
const e0 = g2.s.energy, gr0 = g2.s.growth, pl0 = g2.s.plant;
g2.s.food = [{ x: g2.s.px, y: g2.s.py, r: 3, on: 1, kind: 'plant' }];
g2.step({});
t('eating algae feeds the cell', g2.s.energy > e0 && g2.s.growth > gr0);
t('eating algae counts as plant feeding', g2.s.plant > pl0 && g2.s.eaten.plant === 1);
t('an eaten plant is gone', g2.s.food[0].on === 0);
t('eating gives mutation points', g2.s.mutations > 0);

/* hunting needs a jaw */
const g3 = C.create({ seed: 4, build: { name: 'JAWS', parts: [{ id: 'flagellum' }, { id: 'jaw' }], color: 1, pattern: 0 } });
g3.s.prey = [{ x: g3.s.px + 6, y: g3.s.py, vx: 0, vy: 0, r: 4, hp: 2, on: 1 }];
const m0 = g3.s.mutations, meat0 = g3.s.meat;
g3.step({ b: 1 });
t('a jaw kills nearby prey', g3.s.prey[0].hp <= 0 || !g3.s.prey[0].on);
t('killing prey gives meat and mutation points', g3.s.meat > meat0 && g3.s.mutations > m0 + 3);
const g4 = C.create({ seed: 4, build: { name: 'NO MOUTH', parts: [{ id: 'flagellum' }] } });
g4.s.prey = [{ x: g4.s.px + 6, y: g4.s.py, vx: 0, vy: 0, r: 4, hp: 2, on: 1 }];
for (let i = 0; i < 8; i++) g4.step({ b: 1 });
t('without a jaw the button does not kill prey', g4.s.prey[0].on === 1);

/* predators: armour matters, thorns bite back */
const soft = C.create({ seed: 9, build: { name: 'SOFT', parts: [{ id: 'flagellum' }] } });
soft.s.predators = [{ x: soft.s.px + 4, y: soft.s.py, r: 8, hp: 3, cd: 0, on: 1, stun: 0 }];
soft.step({});
const softLoss = 100 - soft.s.health;
const hard = C.create({ seed: 9, build: { name: 'SHELL', parts: [{ id: 'shell' }, { id: 'flagellum' }] } });
hard.s.predators = [{ x: hard.s.px + 4, y: hard.s.py, r: 8, hp: 3, cd: 0, on: 1, stun: 0 }];
hard.step({});
t('a predator bite costs health', softLoss > 0);
t('armour reduces the bite', (100 - hard.s.health) < softLoss);
const thorny = C.create({ seed: 9, build: { name: 'SPIKES', parts: [{ id: 'spikes' }, { id: 'flagellum' }] } });
thorny.s.predators = [{ x: thorny.s.px + 4, y: thorny.s.py, r: 8, hp: 1, cd: 0, on: 1, stun: 0 }];
thorny.step({});
t('spikes damage a predator that bites', thorny.s.predators[0].hp <= 0 || thorny.s.predators[0].on === 0);

/* weapons */
const tox = C.create({ seed: 12, build: { name: 'TOXIN', parts: [{ id: 'toxin' }, { id: 'flagellum' }] } });
tox.s.predators = [{ x: tox.s.px + 10, y: tox.s.py, r: 8, hp: 1, cd: 60, on: 1, stun: 0 }];
for (let i = 1; i <= 90 && tox.s.predators[0].on; i++) tox.step({ b: 1 });
t('a toxin gland kills a predator that comes close', tox.s.predators[0].on === 0);
t('the toxin counts as a kill and pays mutation points', tox.s.kills === 1 && tox.s.mutations >= 4);
const noW = C.create({ seed: 12, build: { name: 'PLAIN', parts: [{ id: 'flagellum' }] } });
noW.s.predators = [{ x: noW.s.px + 10, y: noW.s.py, r: 8, hp: 1, cd: 60, on: 1, stun: 0 }];
for (let i = 0; i < 30; i++) noW.step({ b: 1 });
t('without a weapon the button does nothing to predators', noW.s.predators[0].on === 1);

/* starvation and death */
const starve = C.create({ seed: 13, energyDrain: 6 });
for (let i = 0; i < 4000 && starve.s.status === 'play'; i++) starve.step({});
t('an empty pool starves the cell to death', starve.s.status === 'lose' && starve.s.health === 0);
const before = JSON.stringify(starve.snapshot());
starve.step({ tx: 1, ty: 1, down: 1 });
t('a finished run does not keep simulating', JSON.stringify(starve.snapshot()) === before);

/* clearing the stage */
const clr = C.create({ seed: 14, goal: 3 });
clr.s.food = [{ x: clr.s.px, y: clr.s.py, r: 3, on: 1, kind: 'plant' }, { x: clr.s.px, y: clr.s.py, r: 3, on: 1, kind: 'plant' }, { x: clr.s.px, y: clr.s.py, r: 3, on: 1, kind: 'plant' }];
clr.step({});
t('reaching the mutation goal clears the stage', clr.s.status === 'clear');

/* the workshop in the middle of a run */
const g5 = C.create({ seed: 15 });
for (let i = 0; i < 10; i++) g5.step({});
const t0 = g5.s.t;
g5.openWorkshop();
g5.step({ tx: 10, ty: 10, down: 1 });
t('the workshop pauses the pool', g5.s.paused && g5.s.t === t0);
t('a bad creation is refused and the old one stays', (() => { const r = g5.closeWorkshop({ name: '', parts: [] }); return !r.ok && g5.s.paused && g5.s.build.parts.some(p => p.id === 'flagellum'); })());
t('a good creation applies its stats immediately', (() => {
    const slow = C.workshop.stats(g5.s.build).speed;
    const r = g5.closeWorkshop({ name: 'SWIFT', parts: [{ id: 'flagellum' }, { id: 'flagellum' }], color: 2, pattern: 1 });
    return r.ok && !g5.s.paused && g5.s.stats.speed !== slow && g5.s.stats.parts === 2;
})());

/* save and restore a run */
const g6 = C.create({ seed: 16 });
for (let i = 0; i < 60; i++) g6.step({ tx: 50, ty: 50, down: 1 });
const snap = g6.snapshot();
const back = C.restore({ seed: 16 }, snap);
t('a snapshot restores the run', back.s.t === snap.t && near(back.s.px, snap.px) && back.s.build.name === snap.build.name);
t('a snapshot with a broken creation keeps the default cell', (() => { const r = C.restore({ seed: 16 }, Object.assign({}, snap, { build: { name: '', parts: [] } })); return r.s.build.parts.length >= 1; })());
t('a missing snapshot still gives a playable pool', C.restore({ seed: 16 }, null).s.status === 'play');

/* config edges */
const odd = C.create({ seed: 1, plants: -3, prey: -2, predators: -1, goal: -5 });
t('nonsense counts do not crash the pool', odd.s.food.length === 0 && odd.s.prey.length === 0 && odd.s.predators.length === 0 && odd.s.status === 'play');
t('a broken creation falls back to the default cell', C.create({ build: { name: '', parts: [] } }).s.build.parts.length === 2);


/* ---------------- the CELL section the DS reads ---------------- */
const sec = C.pack({});
t('the CELL section is 48 bytes', sec.length === 48 && C.SECTION.size === 48);
t('the section starts with version 1 and the part count', sec[0] === 1 && sec[1] === 2);
t('the section carries colour, pattern, goal and the pool counts', sec[2] === 0 && sec[3] === 0 && (sec[4] | sec[5] << 8) === 24 && (sec[6] | sec[7] << 8) === 12 && sec[8] === 14 && sec[9] === 5 && sec[10] === 3 && sec[11] === 6);
t('the part ids are indexes into the shared part table', sec[12] === C.PART_IDS.indexOf('flagellum') && sec[13] === C.PART_IDS.indexOf('filter'));
t('the name is written as text', String.fromCharCode(...sec.slice(20, 31)) === 'FIRST SPARK');
t('the section bytes are the ones the C test holds', [...sec].map(b => '0x' + b.toString(16).padStart(2, '0')).join(', ') === '0x01, 0x02, 0x00, 0x00, 0x18, 0x00, 0x0c, 0x00, 0x0e, 0x05, 0x03, 0x06, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x49, 0x52, 0x53, 0x54, 0x20, 0x53, 0x50, 0x41, 0x52, 0x4b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00');
t('an invalid creation cannot be packed', (() => { try { C.pack({}, { name: '', parts: [] }); return false; } catch (e) { return /not valid/.test(e.message); } })());
t('a long name is cut at the field, not at a byte boundary of the pool', C.pack({}, { name: 'ABCDEFGHIJKLMNO', parts: [{ id: 'frill' }] })[20 + 14] === 'O'.charCodeAt(0));

const ds = C.build({});
t('the DS block is an NRGDATA1 block with one CELL section', String.fromCharCode(...ds.block.slice(0, 8)) === 'NRGDATA1' && new DataView(ds.block.buffer).getUint32(16, true) === 1 && String.fromCharCode(...ds.block.slice(20, 24)) === 'CELL');
t('the section offset is aligned and in range', (() => { const o = new DataView(ds.block.buffer).getUint32(24, true); return o % 16 === 0 && o + 48 <= ds.block.length; })());
t('the block describes stage I', ds.stats.stage === 'I' && ds.stats.name === 'CELL' && ds.stats.parts === 2 && ds.stats.goal === 24);
t('a plain campaign build has no warnings', ds.warnings.length === 0);
t('a mixed diet build warns but still builds', C.build({ cell: { build: { name: 'BOTH', parts: [{ id: 'jaw' }, { id: 'filter' }], color: 0, pattern: 0 } } }).warnings.some(w => /mixed/.test(w)));

console.log(ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
