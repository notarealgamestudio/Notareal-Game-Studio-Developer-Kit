/* Cosmos Keeper: every stage, upgrade, trait, fact, person and ending can be overridden and rides in the GSDT block. */
const G = require('../kit/nrgodsim.js'); let n = 0; const ok = (c, m) => { if (!c) { console.log('FAIL', m); process.exit(1); } n++; };
const txt = (blk, s) => Buffer.from(blk).includes(Buffer.from(s));
const def = G.build({ godsim: { cfg: { title: 'X' } } }).block;
const P = { godsim: { cfg: { title: 'Pet Planet', pace: 25 }, data: { stages: [{ name: 'hatchery', era: 'DAY ONE', resource: 'seeds', goal: 5000, click: 7, ups: [{ name: 'tiny nest', cost: 11, auto: 3 }], traits: [{ name: 'fluffy', env: 1 }], facts: ['a brand new fact'], slots: ['wing'], skyA: [255, 0, 0] }], people: ['zed'], endings: ['best end'] } } };
const R = G.resolve(P), b = G.build(P).block;
ok(R.stages[0].name === 'HATCHERY' && R.stages[0].goal === 5000 && R.stages[0].ups[0].cost === 11 && R.stages[0].ups[1].name === G.STAGES[0][8][1], 'overrides resolve, untouched fields keep defaults');
ok(txt(b, 'HATCHERY') && txt(b, 'TINY NEST') && txt(b, 'FLUFFY') && txt(b, 'a brand new fact') && txt(b, 'ZED') && txt(b, 'BEST END') && txt(b, 'PET PLANET'), 'edited text is in the block');
ok(!txt(b, G.STAGES[0][0]) || G.STAGES[0][0] === 'HATCHERY', 'old stage name is gone');
ok(Buffer.compare(Buffer.from(def), Buffer.from(G.build({ godsim: { cfg: { title: 'X' }, data: { stages: [], people: [], endings: [] } } }).block)) === 0, 'empty overrides equal the defaults');
ok(G.simulate({ pace: 25 }, P).length === 12 && G.simulate({ pace: 25 }, P)[0] < 5000, 'pacing check uses the edited goals');
ok(G.resolve({ godsim: { cfg: {}, data: { stages: [{ goal: -5, ups: [{ cost: 'abc' }] }] } } }).stages[0].goal === 10, 'bad numbers are clamped');
console.log('godsim edit: ' + n + ' checks, 0 failed');
