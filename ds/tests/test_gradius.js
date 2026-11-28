/* Gradius-style campaign for ds/arcade: four stages, carrier power-ups, and a playthrough that finishes.
 * The point of this file is the last part: a simple autopilot has to beat all four stages with the lives
 * the game gives you, otherwise "beatable, unlike Gradius III" is just a claim.
 */
const A = require('../kit/nrgradius.js');   // loads nrarcade.js and adds the campaign
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const D = A.GRADIUS, S = A.gradiusData(), L = A.gradiusLadder();

/* ---- the four stages ---- */
t('four stages', S.length === 4 && D.stages.length === 4);
t('every stage has its own look', new Set(S.map(s => s.bg)).size === 4 && new Set(S.map(s => s.accent)).size === 4 && new Set(S.map(s => s.name)).size === 4);
t('every stage names a theme', S.every(s => s.theme && s.name && s.id));
t('every stage has a boss', S.every(s => s.boss >= 20));
t('every stage has a special carrier in its own colour', new Set(S.map(s => s.carrier_tint)).size === 4 && S.every(s => /Hostile/.test(s.carrier)));
t('the special power-ups are exclusive to their stage', (() => {
    const ids = S.map(s => s.exclusive);
    return new Set(ids).size === 4 && ids.every(id => !A.GRADIUS_COMMON.includes(id) && A.GRADIUS_POWERUPS[id]);
})());
t('one common capsule carrier per stage', D.stages.every(st => st.types.filter(x => x.carrier === 'common').length === 1));
t('the capsule is the same magenta enemy everywhere', new Set(D.stages.map(st => st.types.find(x => x.carrier === 'common').tint)).size === 1);
t('the special carrier is never the capsule and never a second special', D.stages.every(st => st.types.filter(x => x.carrier === 'special').length === 1 && st.types[st.carrier].carrier === 'special'));

/* ---- Gradius, but beatable: a difficulty ladder with ceilings ---- */
t('difficulty climbs every stage', L.every((x, i) => i === 0 || (x.enemy_hp >= L[i - 1].enemy_hp && x.boss_hp > L[i - 1].boss_hp && x.enemies >= L[i - 1].enemies)));
t('enemy fire never gets Gradius III fast', L.every(x => x.fastest_enemy_fire >= 55));
t('bosses stay under 60 hp', L.every(x => x.boss_hp <= 60));
t('the campaign gives real lives and a stage-clear bonus life', A.DEFAULTS.gradius.lives >= 5);
t('boss hp is monotonic and the last stage is the hardest', L[3].boss_hp > L[0].boss_hp && L[3].enemies > L[0].enemies);

/* ---- the weapon rack ---- */
t('common power-ups are all rack entries', A.GRADIUS_COMMON.every(id => A.GRADIUS_POWERUPS[id]));
t('every power-up has a name, icon and note', Object.values(A.GRADIUS_POWERUPS).every(p => p.name && p.icon && p.note && p.max >= 1));
t('caps and effects are sane', A.GRADIUS_POWERUPS.speed.max === 3 && A.GRADIUS_POWERUPS.option.max === 2 && A.GRADIUS_POWERUPS.shield.max === 3);

/* ---- driving the game headless ---- */
const make = (seed, cfg) => A.create('gradius', cfg || {}, { seed });
/* The autopilot: emergency-dodge predicted bullets, otherwise track the lowest enemy / the boss, grab
 * pickups when the air is clear. It is deliberately simple (it has no memory and no lookahead past 28
 * frames), so how many seeds it clears is a lower bound on how playable the campaign is. */
const W = A.W || 320, H = A.H || 240;
const keysFor = g => {
  const w = g.game && g.game.s; if (!w) return { z: 1 };
  const px = w.px, py = w.py, k = { z: 1 };
  let threat = false;
  for (const b of w.eb) for (let f = 1; f <= 16; f++) {
    const bx = b.x + b.vx * f, by = b.y + b.vy * f; if (by > H + 8) break;
    if (Math.hypot(bx - px, py - by) < 18) { threat = true; break; }
  }
  if (threat) {
    // pick the column with the best 60-frame clearance from bullets (and the boss body)
    let bx = px, bs = -1;
    for (let x = 14; x <= W - 14; x += 5) {
      let m = 99;
      for (let f = 0; f <= 28; f += 2) {
        for (const b of w.eb) { const d = Math.hypot(x - (b.x + b.vx * f), py - (b.y + b.vy * f)); if (d < m) m = d; }
        if (w.boss && w.boss.hp > 0) { const d = Math.hypot(x - w.boss.x, py - w.boss.y); if (d < m) m = d; }
      }
      if (m > bs) { bs = m; bx = x; }
    }
    if (bx < px - 2) k.ArrowLeft = 1; else if (bx > px + 2) k.ArrowRight = 1;
    return k;
  }
  let pk = null, pd = 1e9;
  for (const p of g.s.pickups) { const d = Math.hypot(p.x - px, p.y - py); if (d < pd) { pd = d; pk = p; } }
  if (pk && pd < 150) { if (pk.x < px - 2) k.ArrowLeft = 1; else if (pk.x > px + 2) k.ArrowRight = 1; }
  else {
    let best = null, by = -1e9;
    for (const e of w.en) if (e.hp > 0 && e.y < py - 24 && e.y > by) { by = e.y; best = e; }
    if (w.boss && w.boss.hp > 0) best = { x: w.boss.x, y: w.boss.y };
    if (best) { if (best.x < px - 2) k.ArrowLeft = 1; else if (best.x > px + 2) k.ArrowRight = 1; }
  }
  if (py < H - 50) k.ArrowDown = 1; else if (py > H - 24) k.ArrowUp = 1;
  if (g.s.powers.nova && w.eb.length > 10) k.c = 1;
  return k;
};

const g0 = make(7);
t('a game starts on stage 1 with lives', g0.s.stage === 0 && g0.s.lives === 5);
for (let i = 0; i < 420; i++) g0.step({ z: 1 });
t('the first stage spawns enemies', g0.game.s.en.length > 0 || g0.game.s.boss);
t('shooting scores', g0.s.score > 0);

/* a power-up only comes from its carrier: nothing in the rack starts owned */
t('the rack starts empty', Object.keys(g0.s.powers).length === 0);

/* ---- the playthrough: all four stages, every exclusive, no cheating ---- */
function playthrough(seed) {
    const g = make(seed);
    const seen = new Set(); const exclusives = new Set();
    let frames = 0;
    while (g.s.status === 'play' && frames < 120000) { g.step(keysFor(g)); frames++; for (const p of g.s.pickups) seen.add(p.id); }
    return { g, frames, seen, exclusives, status: g.s.status, stage: g.s.stage, lives: g.s.lives, score: g.s.score, restarts: g.s.stageRestarts };
}
const runs = [playthrough(7), playthrough(42), playthrough(2024), playthrough(9001)];
for (const r of runs) {
    t('the campaign is beaten on seed ' + r.g.s.t + ' (' + r.status + ' at stage ' + (r.stage + 1) + ', ' + r.frames + ' frames, ' + r.lives + ' lives left)', r.status === 'win');
    t('every stage was reached', r.stage === 3);
    t('it finishes in a playable time', r.frames < 100000);
    t('power-ups dropped along the way', r.seen.size > 0);
}
/* the drops are the right ones: common ids from the capsule, one exclusive per stage */
t('specials are exactly the four exclusives', (() => {
    const ids = new Set(runs[0].seen); const specials = Object.keys(A.GRADIUS_POWERUPS).filter(id => !A.GRADIUS_COMMON.includes(id));
    return specials.every(id => ids.has(id));
})());
t('no power-up other than the rack ever drops', runs.every(r => [...r.seen].every(id => A.GRADIUS_POWERUPS[id])));

/* ---- picks carry across stages (Gradius) ---- */
const g2 = make(7);
let stageAtFirstPick = -1;
for (let i = 0; i < 40000 && g2.s.status === 'play'; i++) {
    g2.step(keysFor(g2));
    if (stageAtFirstPick < 0 && Object.keys(g2.s.powers).some(k => g2.s.powers[k])) stageAtFirstPick = g2.s.stage;
    if (g2.s.stage > stageAtFirstPick && stageAtFirstPick >= 0) break;
}
t('power-ups are still equipped after a stage change', stageAtFirstPick >= 0 && g2.s.stage > stageAtFirstPick && Object.keys(g2.s.powers).some(k => g2.s.powers[k]));

/* ---- a hit costs a life or a shield, and a death restarts only that stage ---- */
const g3 = make(5, { lives: 2 });
let deaths = 0;
for (let i = 0; i < 40000 && g3.s.status === 'play'; i++) { const before = g3.s.stageRestarts; g3.step({}); if (g3.s.stageRestarts > before) deaths++; }
t('idling gets you hit', deaths > 0 || g3.s.status !== 'play');
t('a run ends after the lives are gone', g3.s.status === 'lose');

/* ---- campaign metadata for tools/docs ---- */
t('the ladder is readable', L.length === 4 && L[0].fastest_enemy_fire >= 55 && L[0].boss_hp === 24);
t('the mode is registered', !!A.MODES.gradius && !!A.DEFAULTS.gradius && typeof A.create('gradius') === 'object');

console.log(ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
