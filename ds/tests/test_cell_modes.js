/* COSMOS KEEPER Stage I: the three life modes.
 * Humanoid: sperm -> egg -> womb -> creature, with absorbed rival traits and a clickable creature map.
 * Nudibranch: a reef where every meal is a body plan. The existing cell mode must stay byte-for-byte the same.
 */
const C = require('../kit/nrcell.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };

/* ---------------- mode data ---------------- */
t('there are three life modes', C.MODE_IDS.length === 3 && C.MODE_IDS.join(',') === 'cell,humanoid,nudibranch');
t('an unknown mode falls back to the tide pool', C.mode('nope') === 'cell');
t('each mode has its own starter build', C.defaultBuild().name === 'FIRST SPARK' && C.defaultBuild('humanoid').name === 'HUMAN SPERM' && C.defaultBuild('nudibranch').name === 'NUDIBRANCH');
t('the nudibranch starts able to eat plants and meat', C.workshop.stats(C.defaultBuild('nudibranch')).bite >= 1 && C.workshop.stats(C.defaultBuild('nudibranch')).diet === 'mixed');
t('the CELL section puts the mode in the unused byte after the name', C.pack({}, C.defaultBuild())[35] === 0 && C.pack({ mode: 'humanoid' }, C.defaultBuild('humanoid'))[35] === 1 && C.pack({ mode: 'nudibranch' }, C.defaultBuild('nudibranch'))[35] === 2);
t('mode 0 keeps the original section bytes for old data', C.pack({})[35] === 0 && C.build({}).stats.mode === 'cell');
t('a long name is not overwritten by the mode byte', C.pack({ mode: 'nudibranch' }, { name: 'ABCDEFGHIJKLMNO', parts: [{ id: 'frill' }] })[34] === 'O'.charCodeAt(0));

/* ---------------- humanoid: sperm race ---------------- */
const h = C.create({ mode: 'humanoid', seed: 21 });
t('humanoid starts as a sperm with an egg ahead', h.s.mode === 'humanoid' && h.s.phase === 'sperm' && h.s.egg && h.s.rivals.length === 10);
t('the humanoid starter is a sperm build', h.s.build.name === 'HUMAN SPERM');
const baseSpeed = h.s.stats.speed;
h.s.rivals = [{ x: h.s.px, y: h.s.py, r: 4, on: 1, kind: 'fast', ability: 'fast', name: 'FAST SPERM', color: 'RUST' }];
h.step({});
t('touching a rival absorbs it', h.s.rivals[0].on === 0 && h.s.absorbed === 1 && h.s.abilities.fast === 1);
t('absorbed sperm make the swimmer faster', h.s.stats.speed > baseSpeed && h.s.traits.includes('FAST SPERM'));
t('the absorbed body is named on the HUD', /FAST SPERM/.test(h.s.last));

/* reaching the egg changes the level, not just the message */
h.s.egg = { x: h.s.px, y: h.s.py, r: 16 };
h.step({});
t('reaching the egg enters the womb', h.s.phase === 'womb' && h.s.womb && h.s.womb.goal === 5);
t('the womb has nutrients to tap', h.s.womb.food.length === 8 && h.s.womb.food.some(f => f.on));
h.s.womb.food = [{ x: h.s.px, y: h.s.py, r: 4, on: 1 }];
h.step({});
t('a womb nutrient grows the embryo', h.s.womb.eaten === 1 && h.s.growth > 0);
for (let i = 0; i < 4 && h.s.phase === 'womb'; i++) { h.s.womb.food.push({ x: h.s.px, y: h.s.py, r: 4, on: 1 }); h.step({}); }
t('enough womb food is birth into the creature stage', h.s.phase === 'creature' && h.s.creature && h.s.world);
t('the creature stage has a world and things to find', h.s.world.w === 384 && h.s.world.h === 288 && h.s.creature.props.length > 0 && h.s.creature.food.length > 0);

/* the creature stage is a world you can tap on the bottom map */
const startX = h.s.px, startY = h.s.py;
h.moveToMap(40, 40);
for (let i = 0; i < 120; i++) h.step({});
t('a map click sets a world target and the creature walks to it', h.s.px < startX && h.s.py < startY);

/* ---------------- nudibranch: eat to evolve ---------------- */
const n = C.create({ mode: 'nudibranch', seed: 22, energyDrain: 0 });
t('nudibranch starts as a nudibranch in a reef', n.s.mode === 'nudibranch' && n.s.phase === 'reef' && n.s.build.name === 'NUDIBRANCH');
t('the reef has different kinds of prey', new Set(n.s.prey.map(p => p.kind)).size >= 3);
t('nothing has been absorbed yet', Object.keys(n.s.abilities).length === 0 && n.s.size === 1);

n.s.energy = 40;
n.s.food = [{ x: n.s.px, y: n.s.py, r: 3, on: 1, kind: 'plant' }];
n.step({});
t('eating a plant gives photosynthesis', n.s.abilities.photosynthesis === 1 && n.s.stats.plant > C.workshop.stats(n.s.build).plant);
const sunEnergy = n.s.energy = 50;
n.step({});
t('photosynthesis feeds the nudibranch over time', n.s.energy > sunEnergy);

n.s.prey = [{ x: n.s.px + 6, y: n.s.py, vx: 0, vy: 0, r: 4, hp: 2, on: 1, kind: 'starfish', name: 'STARFISH' }];
n.s.health = 40;
n.step({ b: 1 });
t('eating a starfish gives regeneration', n.s.abilities.regenerate === 1 && n.s.devoured.starfish === 1);
const hurt = n.s.health = 50;
n.step({});
t('regeneration restores health over time', n.s.health > hurt);

n.s.prey = [{ x: n.s.px + 6, y: n.s.py, vx: 0, vy: 0, r: 4, hp: 2, on: 1, kind: 'giant', name: 'GIANT CREATURE' }];
n.step({ b: 1 });
t('eating a giant creature makes the nudibranch grow', n.s.abilities.giant === 1 && n.s.size > 1 && n.s.devoured.giant === 1);

n.s.mutations = 0; n.s.status = 'play';   /* keep testing bodies after the early mutation goal */
n.s.prey = [{ x: n.s.px + 6, y: n.s.py, vx: 0, vy: 0, r: 4, hp: 2, on: 1, kind: 'crab', name: 'CRAB' }];
n.step({ b: 1 });
n.s.prey = [{ x: n.s.px + 6, y: n.s.py, vx: 0, vy: 0, r: 4, hp: 2, on: 1, kind: 'urchin', name: 'URCHIN' }];
n.step({ b: 1 });
n.s.prey = [{ x: n.s.px + 6, y: n.s.py, vx: 0, vy: 0, r: 4, hp: 2, on: 1, kind: 'jellyfish', name: 'JELLYFISH' }];
n.step({ b: 1 });
t('crab armour, urchin spines and jelly shock are kept too', n.s.abilities.armour === 1 && n.s.abilities.thorns === 1 && n.s.abilities.shock === 1);
t('the absorbed body list names every meal', n.s.devoured.crab === 1 && n.s.devoured.urchin === 1 && n.s.devoured.jelly === 1);

/* ---------------- tap targets and saving ---------------- */
const tap = C.create({ mode: 'nudibranch', seed: 23 });
tap.setTarget(tap.s.px + 40, tap.s.py);
for (let i = 0; i < 80; i++) tap.step({});
t('a tap target moves the swimmer even without a held mouse button', tap.s.px > 120);
const snap = n.snapshot(), back = C.restore({ mode: 'nudibranch', seed: 22 }, snap);
t('a mode snapshot restores the body plan', back.s.mode === 'nudibranch' && back.s.abilities.giant === 1 && back.s.size > 1 && back.s.devoured.starfish === 1);
const hsnap = h.snapshot(), hback = C.restore({ mode: 'humanoid', seed: 21 }, hsnap);
t('a humanoid snapshot restores the stage and world', hback.s.mode === 'humanoid' && hback.s.phase === 'creature' && hback.s.world.w === 384);

console.log(ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
