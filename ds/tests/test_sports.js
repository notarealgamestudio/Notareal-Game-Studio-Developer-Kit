// multi extreme-sports engine: one trick engine, skate / snow / bmx data (events, trick vocab, physics) read from THPS, Cool Boarders 4 and Dave Mirra BMX
const A = require('../kit/nrarcade.js'); let ok = 0, bad = 0; const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };
const stub = () => { const c = { fillStyle: '', font: '', textAlign: '', strokeStyle: '', lineWidth: 1 }; ['fillRect', 'strokeRect', 'beginPath', 'moveTo', 'lineTo', 'closePath', 'fill', 'stroke', 'arc', 'save', 'restore', 'translate', 'rotate', 'scale', 'fillText'].forEach(n => c[n] = () => {}); return c; };
const S = A.NRSkate.SPORTS; t('three sports', Object.keys(S).join() === 'skate,snow,bmx');
t('snow has its own events from Cool Boarders 4', S.snow.spots.map(s => s.name).join() === 'Big Air,Half Pipe,Slope Style');
t('bmx has Street / Dirt / Vert from Dave Mirra', S.bmx.spots.map(s => s.name).join() === 'Street,Dirt,Vert');
t('bmx grinds are peg grinds, flips are bar tricks', S.bmx.tricks.grind.some(g => g.name === 'Toothpick') && S.bmx.tricks.flip.some(g => g.name === 'Tailwhip') && S.bmx.tricks.grab.some(g => g.name === 'Superman'));
t('snow spins go to 1260', S.snow.tricks.spin.at(-1).deg === 1260);
t('sports feel different (top speed, gravity)', new Set(['skate', 'snow', 'bmx'].map(s => A.create('skate', { sport: s }, { seed: 1 }).C.maxSpeed)).size === 3);
for (const sport of ['skate', 'snow', 'bmx']) for (const spot of [0, 1, 2]) {
    const g = A.create('skate', { sport, spot }, { seed: 1 }), s = g.s;
    for (let f = 0; f < 90; f++) g.step({ ArrowUp: true });
    for (let n = 0; n < 4; n++) {
        s.state = 'air'; s.ground = false; s.y = 2.2; s.vy = .08; s.air = 8; s.speed = 3; s.z = 14 + n; s.x = 0;
        g.step({ x: true }); for (let f = 0; f < 16; f++) g.step({});
    }
    s.y = .05; s.vy = -.1; s.state = 'air'; s.ground = false; g.step({});
    for (let f = 0; f < 170 && s.status === 'play'; f++) g.step({});
    t(`${sport} ${g.spot.name}: 3D run banks a chained combo`, s.score > 800 && s.tricks > 3); g.draw(stub());
}
console.log('sports tests', ok, 'pass', bad, 'fail'); process.exit(bad ? 1 : 0);
