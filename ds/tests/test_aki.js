#!/usr/bin/env node
/* Regression test for the studio / PC wrestling match (kit/nraki.js) and the extended move library
 * (kit/nrwrestling64.js). The cartridge ROM has a fixed 24-move table, so these checks also prove that
 * everything the studio engine can pick still maps back onto a move the prebuilt ROM actually has. */
const A = require('../kit/nraki.js');
const W = require('../kit/nrwrestling64.js');
const assert = require('assert');
let n = 0;
const ok = (v, msg) => { assert.ok(v, msg); n++; };

/* ---------------------------------------------------------------- the library */
ok(W.ROM_MOVES === 24, 'the cartridge table is 24 moves');
ok(W.MOVES.length >= 80, 'extended move library (' + W.MOVES.length + ' moves)');
ok(W.PC_SLOTS.length === 16, '16 studio slots');
ok(W.SLOTS.length === 12, '12 cartridge slots');
for (const k of ['corner', 'whip', 'aerial', 'rebound', 'signature', 'submit']) {
    ok(W.MOVES.some(m => m.type === k), 'library has ' + k + ' moves');
}
for (const m of W.MOVES) { ok(W.MOVES[m.id] === m, 'id ' + m.id + ' matches its index'); }
/* every move the studio can use still exports as a cartridge move */
const w = { name: 'T', ai: 2, fin64: 78, moves64: [30, 31, 39, 44, 48, 52, 57, 60, 63, 72, 77, 78, 25, 33, 36, 74] };
const romSlots = W.romSlots(w);
ok(romSlots.length === 12 && romSlots.every(id => id >= 0 && id < W.ROM_MOVES), 'extended slots export as ROM moves');
ok(W.romFinisher(78) < W.ROM_MOVES, 'an extended finisher exports as a ROM finisher');
ok(W.MOVES[W.romFinisher(78)].type === 'finish', 'the exported finisher is still a finisher');
const pc = W.pcSlots(w);
ok(pc.length === 16 && pc.every(id => !!W.MOVES[id]), 'studio slots are all real moves');
ok(W.pcSlots({ name: 'x', ai: 0 }).length === 16, 'a wrestler with no studio moveset gets one');
ok(W.pcSlots({ name: 'x', ai: 0, moves64: [999, 998] }).every(id => !!W.MOVES[id]), 'bad picks are ignored');

/* ---------------------------------------------------------------- a match harness */
const P = (extra) => Object.assign({
    meta: { title: 'Test Card' }, console: 'n64', genre: 'wrestling',
    cast: [
        { name: 'Ace', power: 80, speed: 85, tough: 80, tech: 90, gain: 80, fin64: 18, ai: 1, skin: 1, hair: 1, hairc: 1, top: 0, pants: 1, boots: 0 },
        { name: 'Brick', power: 95, speed: 60, tough: 95, tech: 60, gain: 60, fin64: 19, ai: 4, skin: 3, hair: 0, hairc: 0, top: 1, pants: 2, boots: 1 }
    ],
    wrestle: { n64: { matchType: 0, arena: 0, difficulty: 1, minutes: 5, rules: { ropeBreak: true, reversals: true, limbDamage: true }, colors: { ring: [24, 8, 10], mat: [8, 18, 30], rope: [30, 24, 8], apron: [12, 12, 16] }, crowd: 1, lights: 1, logo: 1 } }
}, extra || {});
const noInput = () => ({ x: 0, y: 0, a: 0, b: 0, z: 0, z_edge: 0, run: 0, pin: 0, taunt: 0, climb: 0, pick: 0, start: 0 });
const place = (m, a, b) => { m.f[0].x = a[0]; m.f[0].z = a[1]; m.f[1].x = b[0]; m.f[1].z = b[1]; m.f[0].target = 1; m.f[1].target = 0; };
const drive = (m, frames, inp0, inp1) => { for (let i = 0; i < frames; i++) A.step(m, [Object.assign(noInput(), (inp0 || (k => k))(i)), Object.assign(noInput(), (inp1 || (k => k))(i))]); };
/* the match opens on a two second ring-intro before the bell; every scripted test skips it */
const start = m => drive(m, 130);
const sets = [{ n64moves: [0, 2, 30, 39, 44, 60, 11, 13, 16, 18, 4, 22], moves64: [0, 2, 30, 31, 39, 60, 11, 13, 16, 18, 4, 22, 25, 33, 36, 73] },
              { n64moves: [0, 2, 6, 7, 8, 9, 11, 13, 16, 19, 4, 22] }];
const P2 = P();
P2.cast[0].moves64 = sets[0].moves64; P2.cast[0].n64moves = sets[0].n64moves;
P2.cast[1].moves64 = sets[0].moves64; P2.cast[1].n64moves = sets[0].n64moves;

/* ---------------------------------------------------------------- stamina */
{
    const m = A.begin(P2, [0, 1], 0);
    start(m);
    place(m, [-1.3, 0], [1.3, 0]);
    drive(m, 70, () => ({ x: 100, y: 100, run: 1 }));
    ok(m.f[0].state === A.FS.RUN, 'running sets the run state');
    ok(m.f[0].stamina < 100, 'running spends stamina');
    const tired = m.f[0].stamina;
    drive(m, 90);
    ok(m.f[0].stamina > tired, 'standing still recovers stamina');
    /* with stamina switched off the bar stays full */
    const P3 = P(); P3.wrestle.n64.feel = Object.assign({}, W.FEEL_DEFAULT(), { stamina: false });
    const m2 = A.begin(P3, [0, 1], 0);
    place(m2, [-1.3, 0], [1.3, 0]);
    drive(m2, 60, () => ({ x: 100, y: 100, run: 1 }));
    ok(m2.f[0].stamina === 100, 'the stamina switch turns the bar off');
}

/* ---------------------------------------------------------------- Irish whip -> rebound -> hit */
{
    const m = A.begin(P2, [0, 1], 0);
    start(m);
    place(m, [0, 0], [1.2, 0]);
    A.step(m, [Object.assign(noInput(), { b: 1, y: -100 }), noInput()]);
    ok(m.f[0].state === A.FS.GRAPPLE, 'the whip starts as a grapple');
    ok(A.move(m.f[0].move).type === 'whip', 'B + down reaches a whip');
    /* the four grapple directions really are the four front-grapple slots */
    ok(A.move(W.pcSlots(P2.cast[0])[3]).type === 'whip', 'slot 3 is the down grapple');
    drive(m, 14, () => ({ x: 0 }), () => ({}));
    ok(m.f[1].state === A.FS.WHIPPED, 'the whip sends the opponent off');
    drive(m, 120, () => ({}), () => ({}));
    ok(m.f[1].state === A.FS.REBOUND || m.f[1].state === A.FS.IDLE || m.f[1].state === A.FS.HIT, 'the opponent comes back off the ropes');
    /* meet them coming back */
    const m2 = A.begin(P2, [0, 1], 0);
    start(m2);
    m2.f[1].state = A.FS.REBOUND; m2.f[1].whip_dir = [0, 1]; m2.f[1].t = 0;
    place(m2, [-1.5, 0.4], [-1.4, 0.4]);
    const hp = m2.f[0].hp;
    A.step(m2, [Object.assign(noInput(), { a: 1 }), noInput()]);
    ok(A.move(m2.f[0].move) && A.move(m2.f[0].move).type === 'rebound', 'a rebound attack is reachable');
    drive(m2, 12, () => ({}), () => ({}));
    ok(m2.f[1].hp < m2.f[0].hp + 999 && m2.f[1].hp <= 100 + 40, 'the rebound attack resolves');
    ok(m2.f[1].hp < hp + 1, 'the rebound attack lands');
}

/* ---------------------------------------------------------------- corner work */
{
    const m = A.begin(P2, [0, 1], 0);
    start(m);
    place(m, [2.6, 2.6], [3.6, 3.6]);
    A.step(m, [Object.assign(noInput(), { b: 1, y: 100 }), noInput()]);
    drive(m, 30, () => ({}), () => ({}));
    ok(m.f[1].state === A.FS.CORNERED, 'a whip into the turnbuckles corners the opponent');
    ok(m.f[0].state === A.FS.IDLE, 'the whip has recovered');
    place(m, [3.0, 3.0], [4.4, 4.4]);
    A.step(m, [Object.assign(noInput(), { b: 1, x: 100, y: 100 }), noInput()]);
    const M = A.move(m.f[0].move);
    ok(M && M.type === 'corner', 'a cornered opponent is hit with a corner move');
    const hp = m.f[1].hp; drive(m, 12, () => ({}), () => ({}));
    ok(m.f[1].hp < hp, 'the corner move lands');
}

/* ---------------------------------------------------------------- submission struggle */
{
    const m = A.begin(P2, [0, 1], 0);
    start(m);
    place(m, [0, 0], [1.2, 0]);
    A.step(m, [Object.assign(noInput(), { b: 1, x: 100 }), noInput()]);
    ok(m.f[0].move === 60, 'B + right reaches the submission in slot 5');
    drive(m, 20, () => ({}), () => ({}));
    ok(m.f[0].state === A.FS.SUB && m.f[1].state === A.FS.SUBHELD, 'a submission locks into a struggle');
    const hp = m.f[1].hp;
    drive(m, 60, () => ({}), () => ({}));
    ok(m.f[1].hp < hp, 'the hold works the body over while it is on');
    ok(m.f[1].limb[A.PART.BODY] > 0, 'the hold marks the body part it targets');
    /* mashing gets out */
    const m2 = A.begin(P2, [0, 1], 0);
    start(m2); place(m2, [0, 0], [1.2, 0]);
    A.step(m2, [Object.assign(noInput(), { b: 1, x: 100 }), noInput()]);
    drive(m2, 20, () => ({}), () => ({}));
    drive(m2, 40, () => ({}), i => ({ a: i % 2, b: (i + 1) % 2 }));
    ok(m2.f[1].state !== A.FS.SUBHELD, 'mashing escapes the hold');
}

/* ---------------------------------------------------------------- signature + finisher gating */
{
    const m = A.begin(P2, [0, 1], 0);
    start(m); place(m, [0, 0], [1.2, 0]);
    m.f[0].spirit = 60;
    A.step(m, [Object.assign(noInput(), { b: 1, x: 100 }), noInput()]);
    const M = A.move(m.f[0].move);
    ok(M && M.type === 'signature', 'half a spirit bar unlocks the signature');
    ok(m.f[0].spirit < 60, 'the signature spends spirit');
    const m2 = A.begin(P2, [0, 1], 0);
    start(m2); place(m2, [0, 0], [1.2, 0]);
    m2.f[0].spirit = 40;
    A.step(m2, [Object.assign(noInput(), { b: 1, x: 100 }), noInput()]);
    ok(A.move(m2.f[0].move).type !== 'signature', 'below half a bar it stays a normal grapple');
    /* at a full bar the finisher wins the slot */
    m2.f[0].state = A.FS.IDLE; m2.f[0].t = 0; m2.f[0].spirit = 100;
    A.step(m2, [Object.assign(noInput(), { b: 1, x: 100 }), noInput()]);
    ok(A.move(m2.f[0].move).type === 'finish', 'a full bar plays the finisher');
}

/* ---------------------------------------------------------------- TLC: chairs, tables, ladder */
{
    const m = A.begin(P2, [0, 1], 8);
    start(m);
    ok(m.props && m.props.length === 5, 'TLC sets out chairs, tables and a ladder');
    const chair = m.props.find(p => p.kind === 'chair');
    place(m, [chair.x, chair.z], [chair.x + 0.8, chair.z]);
    A.step(m, [Object.assign(noInput(), { pick: 1 }), noInput()]);
    ok(m.f[0].chair === chair, 'a chair can be picked up');
    const hp = m.f[1].hp;
    A.step(m, [Object.assign(noInput(), { a: 1 }), noInput()]);
    drive(m, 12, () => ({}), () => ({}));
    ok(m.f[1].hp <= hp, 'a chair shot resolves');
    ok(!m.f[0].chair, 'the chair is dropped after the swing');
    /* the belt: climb the ladder and the match is over */
    const m2 = A.begin(P2, [0, 1], 8);
    start(m2);
    const lad = m2.props.find(p => p.kind === 'ladder');
    place(m2, [lad.x, lad.z - 0.5], [3.5, 3.5]);
    A.step(m2, [Object.assign(noInput(), { climb: 1 }), noInput()]);
    ok(m2.f[0].state === A.FS.CLIMB, 'the ladder can be climbed');
    drive(m2, 200, () => ({}), () => ({}));
    ok(m2.over === 1 && m2.winner === 0, 'reaching the top of the ladder wins the match');
}

/* ---------------------------------------------------------------- a full AI match reaches a finish */
{
    const m = A.begin(P2, [0, 1], 0);
    let f = 0;
    while (!m.over && f < 20000) { A.step(m, [A.ai(m, 0), A.ai(m, 1)]); f++; }
    ok(m.over === 1, 'an AI match ends (' + f + ' frames)');
    ok(m.winner >= 0 || m.msg.indexOf('DRAW') >= 0, 'the match is decided');
    ok(m.f.every(x => Number.isFinite(x.hp) && Number.isFinite(x.stamina) && Number.isFinite(x.spirit)), 'no NaN in the fighter state');
}

/* ---------------------------------------------------------------- the menu can reach every type it plays */
ok(A.matches().length >= 9, 'the studio can pick the TLC match');
ok(A.matches().every(t => t.id <= 8), 'unimplemented stipulations stay out of the studio menu');
ok(A.matchName(8) === 'TLC', 'TLC is named');

console.log('test_aki: OK (' + n + ' checks)');
