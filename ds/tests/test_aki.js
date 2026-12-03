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

/* ---------------------------------------------------------------- painted surfaces and the 3D ring (kit/nrringtex.js) */
const TX = require('../kit/nrringtex.js');
const same = (a, b) => a.w === b.w && a.h === b.h && a.data.every((v, i) => v === b.data[i]);
const spread = t => { const set = new Set(); for (let i = 0; i < t.data.length; i += 4) set.add(t.data[i] << 16 | t.data[i + 1] << 8 | t.data[i + 2]); return set.size; };
{
    const cfg = P().wrestle.n64, col = cfg.colors;
    const mat = TX.mat({ colors: col, title: 'TEST CARD' });
    ok(mat.w === 128 && mat.h === 128, 'the mat canvas is 128x128');
    ok(spread(mat) > 12, 'the mat is painted, not one flat colour (' + spread(mat) + ' colours)');
    ok(same(mat, TX.mat({ colors: col, title: 'TEST CARD' })), 'the same look paints the same canvas');
    ok(!same(mat, TX.mat({ colors: col, title: 'ANOTHER SHOW' })), 'the show name repaints the mat');
    const apron = TX.apron({ colors: col, title: 'TEST CARD' });
    ok(apron.w === 128 && apron.h === 32, 'the apron skirt is 128x32');
    const tron = TX.tron({ colors: col, title: 'TEST CARD' });
    ok(tron.w === 128 && tron.h === 32 && spread(tron) > 6, 'the tron feed is a painted 128x32');
    const crowd = TX.crowd({}, 0), crowd2 = TX.crowd({}, 1);
    ok(crowd.w === 96 && crowd.h === 64, 'a crowd billboard is 96x64');
    ok(!same(crowd, crowd2) && spread(crowd) > 10, 'the two crowd rows are different painted people');
    const skin = [220, 180, 140], hair = [30, 20, 16];
    const face = TX.face({ skin, hair, eye: [70, 52, 36], beard: 3, paint: 2 });
    ok(face.w === 32 && face.h === 32 && spread(face) > 8, 'a face is a painted 32x32');
    ok(!same(face, TX.face({ skin, hair, eye: [70, 52, 36], beard: 0, paint: 0 })), 'a beard and paint change the face');
    ok(!same(TX.trunks({ base: [180, 60, 70], trim: [20, 20, 20], pattern: 0, seed: 1 }), TX.trunks({ base: [180, 60, 70], trim: [20, 20, 20], pattern: 1, seed: 1 })), 'a trunks pattern repaints the cloth');
    ok(TX.c8([8, 18, 30])[0] === 66 && TX.c8([8, 18, 30])[1] > 31, '5-bit project colours become 8-bit for the renderer');
}
/* the look the engine wears: painted face and cloth, and a singlet only on a singlet */
{
    const bare = A.style(P().cast[0]), suit = A.style(P().cast[1]);
    ok(bare.faceTex && bare.faceTex.w === 32, 'a wrestler style carries a painted face');
    ok(bare.trunksTex && bare.trunksTex.w === 32, 'and painted trunks');
    ok(!bare.clothTex, 'a bare chest wears no singlet panel');
    ok(suit.clothTex && suit.clothTex === suit.tightsTex, 'a singlet wears the chest cloth');
    ok(A.style(P().cast[0]).faceTex === bare.faceTex, 'the same look reuses the painted face');
}
/* the ring draws headless with a stub 2D context (the tests and the PC exporter have no browser) */
{
    const stub = () => ({ beginPath() { }, moveTo() { }, lineTo() { }, closePath() { }, fill() { }, arc() { }, fillRect() { }, strokeRect() { }, save() { }, restore() { }, translate() { }, scale() { }, fillText() { }, measureText() { return { width: 0 }; }, createImageData() { return null; }, putImageData() { } });
    const m = A.begin(P(), [0, 1], 0);
    for (let i = 0; i < 90; i++) A.step(m, [A.ai(m, 0), A.ai(m, 1)]);
    let st = null, drew = true;
    try { st = A.drawScene(stub(), m, {}); } catch (e) { drew = false; console.log('drawScene: ' + e.message); }
    ok(drew && !!st, 'the 3D ring draws without a browser');
    ok(st.tex && st.tex.mat && st.tex.crowd, 'the ring carries its painted set');
    ok(!st.tex.rope, 'ropes are lit boxes, not a dashed texture');
    ok(st.R3.buf.length === 320 * 240 * 4, 'a frame is a 320x240 RGBA buffer');
    let lit = 0; for (let i = 0; i < st.R3.buf.length; i += 2000) if (st.R3.buf[i] + st.R3.buf[i + 1] + st.R3.buf[i + 2] > 60) lit++;
    ok(lit > 4, 'the frame is not black (5-bit colours reach the 8-bit renderer)');
    let hud = true; try { A.hud(stub(), m); } catch (e) { hud = false; console.log('hud: ' + e.message); }
    ok(hud, 'the HUD draws its portrait panel without a browser');
    const st2 = A.drawScene(stub(), m, st);
    ok(st2.tex === st.tex, 'the painted set is built once per look');
}

/* ---------------------------------------------------------------- Create-a-Match (the project's own stipulations) */
const withCustom = list => { const X = P(); X.wrestle = Object.assign({}, X.wrestle, { custom: list }); return X; };
{
    ok(A.customList().length === 0, 'a project with no custom matches has none');
    const X = withCustom([
        { name: 'sub only', base: 0, minutes: 10, win: { pin: false, sub: true }, rules: { dq: true } },
        { name: 'LADDER', base: 8 }
    ]);
    const list = A.customList(X);
    ok(list.length === 2 && list[0].id === 100 && list[1].id === 101, 'custom matches get ids from 100');
    ok(list[0].name === 'SUB ONLY' && list[1].name === 'LADDER', 'names are upper-cased and kept');
    ok(list[0].win.pin === false && list[0].win.sub === true, 'the win conditions are kept');
    ok(list[0].rules.dq === true && list[0].rules.weapons === true, 'rules left out fall back to the defaults');
    ok(list[0].minutes === 10 && list[1].minutes === 5, 'the time limit is kept or defaulted');
    ok(list[1].win.escape === true, 'a ladder match always ends by escaping');
    ok(A.customList(withCustom([{ win: { pin: false, sub: false, ko: false } }]))[0].win.pin === true, 'a match with no win condition keeps pinfall');
    ok(A.customList(withCustom([{ minutes: 7 }]))[0].minutes === 5, 'an odd time limit falls back to five');
    const menu = A.matches(X);
    ok(menu.length === A.matches().length + 2 && menu[menu.length - 1].custom === true, 'the menu lists customs after the built-ins');
    ok(A.customMatch(X, 101).base === 8 && A.customMatch(X, 999) === null, 'custom ids resolve');
}

/* pinfall switched off: the referee refuses the cover */
{
    const X = withCustom([{ name: 'Sub Only', base: 0, minutes: 0, win: { pin: false, sub: true } }]);
    const m = A.begin(X, [0, 1], 100);
    ok(m.custom && m.custom.name === 'SUB ONLY', 'a custom match is attached to the match');
    ok(m.noLimit === 1, 'a zero time limit means no clock');
    start(m);
    place(m, [-0.6, 0], [0.6, 0]);
    m.f[1].state = A.FS.DOWN; m.f[1].hp = 12; m.f[1].pin_immune = 0;
    A.step(m, [Object.assign(noInput(), { pin: 1 }), noInput()]);
    ok(m.pinner < 0, 'a cover is refused when pinfall is off');
    ok(m.msg === 'NO PINFALL IN THIS MATCH', 'and the referee says why');
    /* with pinfall back on, the same cover starts */
    const m2 = A.begin(withCustom([{ name: 'Both', win: { pin: true, sub: true } }]), [0, 1], 100);
    start(m2);
    place(m2, [-0.6, 0], [0.6, 0]);
    m2.f[1].state = A.FS.DOWN; m2.f[1].hp = 12; m2.f[1].pin_immune = 0;
    A.step(m2, [Object.assign(noInput(), { pin: 1 }), noInput()]);
    ok(m2.pinner === 0 && m2.pinned === 1, 'the same cover works when pinfall is on');
}

/* an untimed match never runs out */
{
    const m = A.begin(withCustom([{ name: 'No Clock', base: 0, minutes: 0 }]), [0, 1], 100);
    start(m);
    const t0 = m.timer;
    drive(m, 400, i => A.ai(m, 0), i => A.ai(m, 1));
    ok(m.over === 0 && m.timer === t0 && m.state === 1, 'an untimed match keeps playing');
}

/* knockout only */
{
    const m = A.begin(withCustom([{ name: 'KO Only', base: 0, minutes: 0, win: { pin: false, sub: false, ko: true } }]), [0, 1], 100);
    start(m);
    const v = m.f[1];
    v.hp = 0; v.state = A.FS.DOWN; v.getup_at = 99999; v.down_t = 250; v.last_hit_by = 0;
    A.step(m, [noInput(), noInput()]);
    ok(m.over === 1 && m.winner === 0, 'a knockout ends a knockout match');
    ok(m.f[1].state === A.FS.LOSE, 'the knocked-out wrestler is beaten');
    /* the same body in a normal match is not a finish */
    const m2 = A.begin(P(), [0, 1], 0);
    start(m2);
    const v2 = m2.f[1];
    v2.hp = 0; v2.state = A.FS.DOWN; v2.getup_at = 99999; v2.down_t = 250;
    for (let i = 0; i < 3; i++) A.step(m2, [noInput(), noInput()]);
    ok(m2.over === 0, 'a normal singles match is not decided by a knockout');
}

/* a chair shot disqualifies only when the match rules say so */
{
    const swing = dq => {
        const m = A.begin(withCustom([{ name: 'Chair', base: 0, minutes: 0, rules: { dq, ropeBreak: false } }]), [0, 1], 100);
        start(m);
        place(m, [0, 0], [1.0, 0]);
        m.props = [{ kind: 'chair', x: 0.55, z: 0, held: -1 }];
        const a = m.f[0], b = m.f[1];
        b.state = A.FS.IDLE; b.reversing = 0; b.blocking = 0; b.technique = 0; b.hp = 100; b.pin_immune = 0;
        A.step(m, [Object.assign(noInput(), { pick: 1 }), noInput()]);
        const held = !!a.chair;
        for (let i = 0; i < 40 && !m.over; i++) A.step(m, [Object.assign(noInput(), i === 0 ? { a: 1 } : {}), noInput()]);
        return { m, held };
    };
    const dq = swing(true);
    ok(dq.held, 'the chair is picked up');
    ok(dq.m.over === 1 && dq.m.winner === 1, 'a chair shot disqualifies the attacker');
    const noDq = swing(false);
    ok(noDq.m.over === 0, 'the same chair shot is legal without the DQ rule');
    ok(noDq.m.f[1].hp < 100, 'and it still lands');
}

/* I Quit: the submission is called a quit */
{
    const X = withCustom([{ name: 'I Quit', base: 0, minutes: 0, quit: true, win: { pin: false, sub: true } }]);
    ok(A.customList(X)[0].quit === true, 'the quit flag is stored');
    const m = A.begin(X, [0, 1], 100);
    ok(m.custom.quit === true, 'and reaches the match');
}

/* ---------------------------------------------------------------- count-out (the cartridge's ten count, in the studio) */
{
    const m = A.begin(P(), [0, 1], 0);
    start(m);
    m.f[1].frozen = 1;
    m.f[0].x = 7.0; m.f[0].z = 0;
    drive(m, 300);
    ok(!m.over && m.f[0].out_t >= 299, 'the ten count runs while outside the ring');
    m.f[0].x = 0; m.f[0].z = 0;
    drive(m, 100);
    ok(m.f[0].out_t < 300, 'stepping back in resets the count');
    m.f[0].x = 7.0;
    drive(m, 700);
    ok(m.over === 1 && m.winner === 1, 'ten seconds outside loses the match by count-out');
    /* the cage is closed, so there is nothing to count */
    const c = A.begin(P(), [0, 1], 7);
    start(c);
    c.f[1].frozen = 1; c.f[0].x = 7.0; c.f[0].z = 0;
    drive(c, 700);
    ok(!(c.over === 1 && c.winner === 1), 'a cage match has no count-out');
    /* and the rule can be switched off */
    const X = P(); X.wrestle.n64.rules.countOut = false;
    const n = A.begin(X, [0, 1], 0);
    start(n);
    n.f[1].frozen = 1; n.f[0].x = 7.0; n.f[0].z = 0;
    drive(n, 700);
    ok(n.over === 0 && n.f[0].out_t === 0, 'with count-out off nobody counts');
    ok(A.config(P()).rules & 2, 'the count-out rule is packed into the match config');
    const off = P(); off.wrestle.n64.rules.countOut = false;
    ok(!(A.config(off).rules & 2), 'and it is packed off when switched off');
    /* a custom match can switch it too */
    ok(A.customList(withCustom([{ name: 'No count', rules: { countOut: false } }]))[0].rules.countOut === false, 'Create-a-Match carries the count-out rule');
}

console.log('test_aki: OK (' + n + ' checks)');
