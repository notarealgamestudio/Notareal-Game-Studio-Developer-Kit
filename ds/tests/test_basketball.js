const A = require('../kit/nrarcade.js'); let ok = 0, bad = 0; const t = (n, c, x) => { c ? ok++ : (bad++, console.log('FAIL', n, x || '')); };
t('registered', A.MODES.basketball && A.DEFAULTS.basketball);
const ctx = new Proxy({}, { get: (o, k) => k === 'measureText' ? () => ({ width: 5 }) : (typeof o[k] === 'undefined' ? () => { } : o[k]), set: (o, k, v) => { o[k] = v; return true; } });
let best = null;
for (const seed of [1, 2, 3, 4]) { const g = A.create('basketball', { seconds: 60 }, { seed }), k = {}; let shots = 0, msgs = new Set(), tgt;
    for (let i = 0; i < 4000 && g.s.status === 'play'; i++) { const me = g.s.P[0], b = g.s.ball; const h = g.s.ball.h === 0; k.ArrowRight = true; k.ArrowLeft = false; k.ArrowUp = (i % 120) < 30; k.ArrowDown = false; k.z = h && (i % 90) === 60; k.x = !h && (i % 40) < 3; k.c = (i % 200) < 40; g.step(k); if (g.s.msgT > 0) msgs.add(g.s.msg); g.draw(ctx); if (!isFinite(b.x) || !isFinite(b.y) || !isFinite(b.z)) { t('finite ball', false, JSON.stringify(b)); break; } }
    t('seed ' + seed + ' ends', g.s.status !== 'play', g.s.status); t('scores sensible', g.s.score[0] + g.s.score[1] > 0, JSON.stringify(g.s.score)); best = best || [g.s.score, [...msgs]]; t('events', msgs.size >= 1, [...msgs].join()); if (seed === 1) console.log(JSON.stringify(g.s.score), [...msgs].join(','));
}
// determinism
const run = sd => { const g = A.create('basketball', {}, { seed: sd }); for (let i = 0; i < 1500; i++) g.step({ ArrowRight: i % 50 < 30, z: i % 70 === 0 }); return JSON.stringify(g.s.score) + g.s.t; }; t('deterministic', run(9) === run(9));
// roster depth, hidden unlock, initials and the court corners
const D = A.BASKETBALL_DESIGN();
t('every player has nine ratings and a look', D.home.players.every(p => ['speed', 'shooting', 'three', 'dunk', 'passing', 'blocking', 'stealing', 'defense', 'stamina'].every(k => typeof p[k] === 'number') && p.skin && p.hair), JSON.stringify(D.home.players[0]));
D.hidden[0].unlock = 'score'; D.hidden[0].need = 1;
const ug = A.create('basketball', { design: D, seconds: 20 }, { seed: 2 });
// the court is seen from above: both hoops stand on the baselines, in the middle of each end line
const MID = (74 + (A.H - 14)) / 2;
t('hoops stand on the end lines, half-way down the court', ug.s.hoops.away[0] < 70 && ug.s.hoops.home[0] > A.H + 10 && Math.abs(ug.s.hoops.home[1] - MID) < 1 && Math.abs(ug.s.hoops.away[1] - MID) < 1, JSON.stringify(ug.s.hoops));
// and the lines are painted on that floor: nothing is drawn above the court and both keys are centred on it
const ops = [];
const rec = new Proxy({}, { get: (o, k) => k === 'measureText' ? () => ({ width: 5 }) : (...a) => { if (k === 'strokeRect' || k === 'fillRect') ops.push([k, ...a]); }, set: () => true });
ug.draw(rec);
const above = ops.filter(o => o[0] === 'strokeRect' && o[2] < 73);
t('no court line is drawn above the floor', above.length === 0, JSON.stringify(above.slice(0, 3)));
const keys = ops.filter(o => o[0] === 'strokeRect' && o[3] === 52 && o[4] === 54);
t('both keys are centred on the end lines', keys.length === 2 && keys.every(k => Math.abs(k[2] + 27 - MID) < 1), JSON.stringify(keys));
ug.s.t = 0; ug.s.score[0] = 7; ug.s.score[1] = 3; ug.step({});
t('secret unlocks at the buzzer', D.hidden[0].unlocked && ug.s.status === 'entry' && ug.s.newUnlocks.includes('Cosmo'), ug.s.status + ' ' + JSON.stringify(ug.s.newUnlocks));
for (const ch of ['a', 'b', 'c']) { ug.step({ [ch]: true }); ug.step({}); }
ug.step({ Enter: true });
t('initials create a high-score row', ug.s.status === 'scoreboard' && ug.s.scores[0].name === 'ABC' && D.scores[0].score === 7, JSON.stringify(ug.s.scores));
console.log('basketball', ok, 'pass', bad, 'fail'); process.exit(bad ? 1 : 0);
