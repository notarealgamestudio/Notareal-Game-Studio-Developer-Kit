const M = require('../kit/nrmodes.js'), R = require('../kit/nrrace3d.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const base = { meta: { title: 'T' }, songs: [], sprites: {} };
const P = M.raceProject(base, { title: 'Race Test', tracks: 2, seed: 7, rivals: 3 });
const L = P.levels[0];

const route = R.route(P, L);
t('the racing line follows the real road tiles', route && route.fromRoad && route.pts.length > 50 && route.half >= 20 && route.len > 400);
t('the racing line closes the loop', route && Math.hypot(route.pts[0].x - route.pts[route.pts.length - 1].x, route.pts[0].y - route.pts[route.pts.length - 1].y) < 2);
const roadAt = (x, y) => x >= 0 && y >= 0 && x < L.w && y < L.h && (P.tileset.cols[L.map[y * L.w + x]] || 0) === 0;
const decor = R.decor(P, L, route, 0);
t('roadside scenery never sits on the road or kerb', decor.length > 20 && decor.every(d => !roadAt(Math.floor(d.x / 16), Math.floor(d.y / 16))));
t('the road width follows the track, not only the start straight', route.pts.some(p => p.half !== route.pts[0].half) && route.halfAt);

const chk = R.checkLevel(P, 0);
t('a made track passes the race check', chk.ok && chk.issues.length === 0);
const noGoal = JSON.parse(JSON.stringify(P));
noGoal.levels[0].objects = noGoal.levels[0].objects.filter(o => o.type !== 'goal');
const noGoalRes = R.checkLevel(noGoal, 0);
t('the race check catches a track with no finish line', !noGoalRes.ok && /finish line/i.test(noGoalRes.issues.join(' ')));
const noStart = JSON.parse(JSON.stringify(P));
noStart.levels[0].objects = noStart.levels[0].objects.filter(o => o.type !== 'start');
t('the race check catches a track with no start grid', !R.checkLevel(noStart, 0).ok);

/* a gap in the road: the check must see that the circuit does not connect */
const gap = JSON.parse(JSON.stringify(P)), GL = gap.levels[0], sx = GL.objects.find(o => o.type === 'start').x;
for (let y = 0; y < GL.h; y++) { const i = y * GL.w + sx + 5; if ((gap.tileset.cols[GL.map[i]] || 0) === 0) GL.map[i] = 1; }
const gapRes = R.checkLevel(gap, 0);
t('the race check catches a broken road', !gapRes.ok && /connect|road/i.test(gapRes.issues.join(' ')));

/* drive it */
const race = R.make(P, 0, { attract: false });
const x0 = race.s.x, y0 = race.s.y;
for (let i = 0; i < 240; i++) race.step({ ArrowUp: true });
t('gas moves the car along the track', race.s.speed > 20 && Math.hypot(race.s.x - x0, race.s.y - y0) > 40);
t('a checkpoint is collected by driving through it', race.s.next >= 1);
const drawn = {};
const ctx = new Proxy({}, {
    get: (o, k) => {
        if (k === 'measureText') return () => ({ width: 10 });
        if (k === 'createLinearGradient' || k === 'createRadialGradient') return () => ({ addColorStop() { } });
        return () => { drawn[k] = (drawn[k] || 0) + 1; };
    }, set: () => true
});
const viewRace = R.make(P, 0, { attract: false });
viewRace.draw(ctx);
t('a frame draws the road, scenery and HUD', drawn.fill > 200 && drawn.lineTo > 800 && drawn.fillText >= 5 && drawn.stroke > 20);
t('the player car in the picture is clickable', (() => { const hit = viewRace.pick(160, 182); return !!(hit && hit.type === 'start'); })());
const iconCalls = {};
const iconCtx = new Proxy({}, { get: (o, k) => { if (k === 'measureText') return () => ({ width: 8 }); return () => { iconCalls[k] = (iconCalls[k] || 0) + 1; }; }, set: () => true });
R.icon(iconCtx, 'start', [255, 40, 40], 32, 32, 64, 96);
R.icon(iconCtx, 'goal', [255, 255, 255], 32, 32, 32, 32);
t('a track icon drawn at a position does not wipe the map behind it', !iconCalls.clearRect && iconCalls.fill > 4 && iconCalls.translate === 2 && iconCalls.restore === 2);

/* the preview camera car drives the circuit on its own */
const auto = R.make(P, 0, { attract: true }), lap0 = auto.s.lap;
for (let i = 0; i < 1200; i++) auto.step({});
t('the preview car drives a whole lap', auto.s.lap > lap0 || auto.s.status === 'win');

/* water puts the car back at the last checkpoint instead of leaving it stuck */
const waterP = JSON.parse(JSON.stringify(P)), WL = waterP.levels[0];
const wStart = WL.objects.find(o => o.type === 'start');
for (let y = 0; y < WL.h; y++) { const i = y * WL.w + wStart.x + 1; if ((waterP.tileset.cols[WL.map[i]] || 0) === 0) WL.map[i] = 7; }
const wr = R.make(waterP, 0, { attract: false });
for (let i = 0; i < 90; i++) wr.step({ ArrowUp: true });
t('water sends the car back to the start instead of soft-locking it', wr.s.speed >= 0 && isFinite(wr.s.x) && isFinite(wr.s.y) && Math.hypot(wr.s.x - wStart.x * 16, wr.s.y - wStart.y * 16) < 200);

console.log(ok + ' ok, ' + bad + ' fail');
process.exit(bad ? 1 : 0);
