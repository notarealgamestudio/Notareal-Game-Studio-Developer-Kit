const D = require('../kit/nrdrive.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
t('vehicle roster', D.VEHICLES.length >= 11 && D.info('exotic').name === 'Exotic' && D.info('kart').cls === 'Kart');
t('handling presets', D.PRESETS.length === 5 && D.preset('roadtrip').top > 1 && D.preset('simulation').grip > 1);
t('camera views', D.VIEWS.length === 3 && D.view('hood').first && D.view('bumper').first && !D.view('chase').first);
t('stats merge vehicle + preset', D.stats('kart', 'kart').handling > D.stats('kart', 'simulation').handling && D.stats('stock', 'arcade').top > D.stats('van', 'arcade').top);
t('3D stats exist', D.stats('sedan', 'arcade').top3d > 5 && D.stats('exotic', 'arcade').top3d > D.stats('van', 'arcade').top3d);

let st = { v: 0, yaw: 0, boost: 0, charge: 0 };
for (let i = 0; i < 120; i++) D.step(st, { gas: true }, 1 / 60, D.stats('kart', 'kart'));
t('accelerates with gas', st.v > 5);
const yaw0 = st.yaw;
for (let i = 0; i < 60; i++) D.step(st, { gas: true, steer: 1 }, 1 / 60, D.stats('kart', 'kart'));
t('steers', st.yaw > yaw0);

let d = { v: 12, yaw: 0, boost: 0, charge: 0 };
for (let i = 0; i < 60; i++) D.step(d, { gas: true, steer: 1, drift: true }, 1 / 60, D.stats('kart', 'drift'));
t('drifting builds a charge', d.drifting && d.charge > .5);
D.step(d, { gas: true, steer: 0 }, 1 / 60, D.stats('kart', 'drift'));
t('releasing a drift gives a mini-turbo', d.boost > 0 && !d.drifting);

t('speed and time helpers', D.kmh(10) === 80 && D.time(3600) === '1:00.00' && D.rankWord(3) === '3rd');
console.log(ok + ' ok, ' + bad + ' fail'); process.exit(bad ? 1 : 0);
