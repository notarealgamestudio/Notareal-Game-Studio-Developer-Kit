const A = require('../kit/nrarcade.js');
require('../kit/nrdrive.js'); require('../kit/nrkartparty.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };

t('four road-trip / Kart cups', A.KART_CUPS.length === 4 && A.KART_CUPS.every(c => c.tracks.length === 4));
t('sixteen named tracks', A.KART_TRACKS().length === 16 && /Coast to Coast/.test(A.KART_CUPS[0].name) && /Far Frontier/.test(A.KART_CUPS[2].name));
const ed = A.kartCup('coast', { trackEdits: { 'coast:0': { name: 'Test Road', seed: 99, env: { road: [1, 2, 3] } } } });
t('track edits merge', ed.tracks[0].name === 'Test Road' && ed.tracks[0].env.road.join(',') === '1,2,3');
const gl = A.kartCup('coast', { themeMode: 'global', theme: { sky: [9, 9, 9] } });
t('global palette reaches every track', gl.tracks[0].env.sky[0] === 9 && gl.tracks[3].env.sky[0] === 9);

let g = A.create('kartparty', { mode: 'quick', players: 1, cpus: 1, laps: 1, skill: 1 }, { seed: 5 });
g.step({}); g.step({ ArrowRight: true }); g.step({});
t('menu changes race mode', g.s.mode === 'gp');
g.step({ z: true });
t('Grand Prix starts race 1', g.s.phase === 'count' && g.s.karts.length === 2 && g.s.raceNo === 0);
t('cup track selected', g.track().name === A.KART_CUPS[0].tracks[0].name);
for (let i = 0; i < 12000 && g.s.phase !== 'results'; i++) {
    const k = g.s.karts[0], tg = g.T.line[(k.wp + 3) % g.T.n]; let d = Math.atan2(tg[1] - k.y, tg[0] - k.x) - k.a;
    while (d > Math.PI) d -= 2 * Math.PI; while (d < -Math.PI) d += 2 * Math.PI;
    g.step({ ArrowUp: true, ArrowLeft: d < -.05, ArrowRight: d > .05, z: i % 120 === 0 });
}
t('Grand Prix race awards points', g.s.phase === 'results' && Object.keys(g.s.points).length === 2 && g.s.season.length === 1);
g.step({}); g.step({ z: true });
t('Grand Prix advances to race 2', g.s.phase === 'count' && g.s.raceNo === 1 && g.track().name === A.KART_CUPS[0].tracks[1].name);

g = A.create('kartparty', { mode: 'timetrial', players: 1, cpus: 3, laps: 1 }, { seed: 8 });
g.step({ z: true });
t('Time Trial is solo with no weapons', g.s.karts.length === 1 && g.s.itemsOn === 0 && g.s.mode === 'timetrial');

g = A.create('kartparty', { players: 1, cpus: 0, laps: 1, camera: 'hood', themeMode: 'global', theme: { sky: [1, 2, 3] } }, { seed: 7 });
g.step({ z: true });
t('hood camera starts', g.s.cam === 'hood' && g.s.karts[0].st.top > 0);
t('global palette reaches the live track', g.env.sky[0] === 1);
g.step({ v: true }); g.step({}); g.step({ v: true });
t('V cycles the camera', g.s.cam === 'chase');
console.log(ok + ' ok, ' + bad + ' fail'); process.exit(bad ? 1 : 0);
