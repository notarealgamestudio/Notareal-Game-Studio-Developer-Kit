/* NOTAREAL AKI-style wrestling engine (shared by the studio and the PC / Windows export).
 *  The rules are a JavaScript port of the N64 engine's match.c: spirit meter, timed
 *  reversals, limb damage, rope breaks, pins with kick-out mash, submissions, eight
 *  match types, 24 moves and a finisher that only lands on a full spirit bar.
 *  The renderer draws the same 3D ring, crowd and cast as the studio preview.
 *
 *  A.play(project, canvas, keys) -> { state, step, draw, stop }
 *  A.begin(project, picks, type)  -> match state (no canvas, used by tests)
 *  A.draw(canvasContext, match, opts) draws the match and HUD.
 */
(function (root) {
'use strict';
const A = {};
A.FORMAT = 'notareal-aki';
A.VERSION = 1;

const W = (typeof NRWrestling64 !== 'undefined') ? NRWrestling64
    : (typeof require === 'function' ? require('./nrwrestling64.js') : null);
/* the painted detail library: canvas, apron, ropes, pads, crowd, tron, faces and tights (kit/nrringtex.js) */
const TX = (typeof NRingTex !== 'undefined') ? NRingTex
    : (typeof require === 'function' ? require('./nrringtex.js') : null);
A.TEX = TX;

/* State numbers match the N64 engine's wr64.h. */
A.FS = {
    IDLE: 0, WALK: 1, RUN: 2, STRIKE: 3, GRAPPLE: 4, HELD: 5, HIT: 6,
    DOWN: 7, GETUP: 8, PIN: 9, PINNED: 10, BLOCK: 11, TAUNT: 12,
    CLIMB: 13, WIN: 14, LOSE: 15,
    /* the states the studio match adds on top of the cartridge's set */
    WHIPPED: 16, REBOUND: 17, CORNERED: 18, SUB: 19, SUBHELD: 20
};
A.PART = { HEAD: 0, BODY: 1, ARM: 2, LEG: 3 };
A.MAX = 4;

const clamp = (v, lo, hi) => v < lo ? lo : v > hi ? hi : v;
const dist = (a, b) => Math.hypot(a.x - b.x, a.z - b.z);
const isDown = f => f.state === A.FS.DOWN || f.state === A.FS.PINNED || f.state === A.FS.GETUP;
const isStanding = f => !isDown(f) && f.state !== A.FS.WIN && f.state !== A.FS.LOSE;
const canAct = f => f.state === A.FS.IDLE || f.state === A.FS.WALK || f.state === A.FS.RUN || f.state === A.FS.BLOCK;
const facingDot = (a, b) => {
    const dx = b.x - a.x, dz = b.z - a.z, l = Math.hypot(dx, dz);
    if (l < 0.001) return 1;
    return (Math.sin(a.yaw) * dx - Math.cos(a.yaw) * dz) / l;
};
const face = (f, x, z) => { f.yaw = Math.atan2(x - f.x, -(z - f.z)); };
const setState = (f, s, dur) => { f.state = s; f.t = 0; f.dur = dur || 1; };
const say = (m, s) => { m.msg = s; m.msg_t = 110; };
const nearCorner = f => Math.abs(f.x) > 3.55 && Math.abs(f.z) > 3.55;
const nearRopes = f => Math.abs(f.x) > 4.45 || Math.abs(f.z) > 4.45;
/* Brawling outside the ring, as the cartridge does it: the standard singles types let a wrestler leave (and lose by a
   ten count unless the rule is off); cage, ladder, last man standing and the barbed-wire ring are closed. */
const ringOutOk = m => m.type === 0 || m.type === 1 || m.type === 2 || m.type === 3 || m.type === 4 || m.type === 6;
const outsideRing = f => Math.abs(f.x) > 5.35 || Math.abs(f.z) > 5.35;
const partOf = M => { const p = String((M && M.limb) || (M && M.part) || 'body').toUpperCase(); return A.PART[p] != null ? A.PART[p] : A.PART.BODY; };
const revScale = m => (m.cfg && m.cfg.feel && m.cfg.feel.reversal != null ? +m.cfg.feel.reversal || 1 : 1);
const feelOn = (m, k) => !(m.cfg && m.cfg.feel && m.cfg.feel[k] === false);
const slotsOf = w => (W && W.pcSlots ? W.pcSlots(w) : ((w && (w.n64moves || w.moves64)) || []));
A.slotsOf = slotsOf;

/* deterministic xorshift, same as match.c */
let rng = 0x12345678;
A.seed = n => { rng = (n >>> 0) || 1; };
A.rand = () => { rng ^= rng << 13; rng >>>= 0; rng ^= rng >>> 17; rng ^= rng << 5; rng >>>= 0; return rng; };
const rr = n => n > 0 ? A.rand() % n : 0;

A.moves = () => (W && W.MOVES) || [];
A.move = i => A.moves()[i] || null;
A.matchName = t => ((W && W.MATCHES && W.MATCHES[t]) || {}).name || 'SINGLES';
/* Create-a-Match: the cartridge's rules are fixed in C, so a custom stipulation is a studio match built out of the
   same pieces (win conditions, time limit, weapon and rope rules). Entries live in the project as `wrestle.custom`
   and are picked from the match menu with ids from 100 up, so a saved project keeps its own match list. */
A.CUSTOM_BASE_ID = 100;
A.customList = P => {
    const w = (P && P.wrestle) || {}, list = Array.isArray(w.custom) ? w.custom : [];
    const D = (W && W.CUSTOM_DEFAULT) ? W.CUSTOM_DEFAULT() : { name: 'Custom', base: 0, minutes: 5, quit: false, win: { pin: true, sub: true, ko: false, escape: false }, rules: { dq: false, ropeBreak: true, weapons: true, blood: true, stamina: true, reversals: true } };
    return list.slice(0, 24).map((c, i) => {
        c = c || {};
        const win = Object.assign({}, D.win, c.win), rules = Object.assign({}, D.rules, c.rules);
        const out = {
            index: i, id: A.CUSTOM_BASE_ID + i,
            name: (String(c.name || D.name).slice(0, 22) || ('Custom ' + (i + 1))).toUpperCase(),
            base: clamp(c.base | 0, 0, 8),
            minutes: [0, 5, 10, 15].includes(+c.minutes) ? +c.minutes : D.minutes,
            quit: !!c.quit,
            win: { pin: win.pin !== false, sub: win.sub !== false, ko: !!win.ko, escape: !!win.escape },
            rules: { dq: !!rules.dq, ropeBreak: rules.ropeBreak !== false, countOut: rules.countOut !== false, weapons: rules.weapons !== false, blood: rules.blood !== false, stamina: rules.stamina !== false, reversals: rules.reversals !== false }
        };
        if (out.base === 7 || out.base === 8) out.win.escape = true;   /* the cage and the ladder only end by escaping */
        /* a match has to end somehow: with no win condition left, pinfall comes back rather than a match that never stops */
        if (!out.win.pin && !out.win.sub && !out.win.ko && !out.win.escape) out.win.pin = true;
        return out;
    });
};
A.customMatch = (P, id) => A.customList(P).find(c => c.id === (id | 0)) || null;
/* the match types this engine actually plays (the cage climb and the TLC props are implemented here) */
A.matches = P => {
    const base = ((W && W.MATCHES) || [{ id: 0, name: 'Singles' }]).filter(m => m.id <= 8);
    const mine = A.customList(P).map(c => ({
        id: c.id, name: c.name, custom: true,
        hint: 'Your match: ' + (c.minutes ? c.minutes + ' min' : 'no time limit') + ', ' + [c.win.pin ? 'pin' : '', c.win.sub ? 'sub' : '', c.win.ko ? 'KO' : '', c.win.escape ? 'escape' : ''].filter(Boolean).join(' / ')
    }));
    return base.concat(mine);
};
A.partName = p => ['HEAD', 'BODY', 'ARM', 'LEG'][p] || 'BODY';

A.settings = P => W ? W.settings(P) : { matchType: 0, difficulty: 1, minutes: 5, arena: 0, rules: { ropeBreak: true, countOut: true, limbDamage: true, reversals: true } };
A.roster = P => {
    let list = [];
    if (W && W.roster) list = W.roster(P);
    else if (P && P.cast) list = P.cast.filter(c => !c.games || c.games.wrestling !== false);
    return (list || []).slice(0, A.MAX);
};

/* Match settings packed the way the C core expects them. */
A.config = P => {
    const c = A.settings(P);
    const rules = c.rules || {};
    return {
        matchType: clamp(c.matchType | 0, 0, 7),
        arena: clamp(c.arena | 0, 0, 2),
        difficulty: clamp(c.difficulty | 0, 0, 2),
        minutes: [5, 10, 15].includes(+c.minutes) ? +c.minutes : 5,
        rules: (rules.ropeBreak !== false ? 1 : 0) | (rules.countOut !== false ? 2 : 0) | (rules.reversals !== false ? 4 : 0) | (rules.limbDamage !== false ? 8 : 0),
        colors: c.colors || { ring: [24, 8, 10], mat: [8, 18, 30], rope: [30, 24, 8], apron: [12, 12, 16] },
        crowd: c.crowd !== 0, lights: c.lights !== 0, logo: c.logo !== 0,
        /* the studio engine's own switches (stamina, weapons, wake-up taunts, blood, camera, arena dressing) */
        feel: Object.assign({}, (W && W.FEEL_DEFAULT) ? W.FEEL_DEFAULT() : {}, c.feel || {})
    };
};

/* ---------------------------------------------------------------- match rules (port of match.c) */
A.begin = (P, picks, type) => {
    const cfg = A.config(P), roster = A.roster(P);
    const custom = (type | 0) >= A.CUSTOM_BASE_ID ? A.customMatch(P, type | 0) : null;
    if (roster.length < 2) throw new Error('The wrestling engine needs at least 2 wrestlers.');
    picks = picks && picks.length ? picks : [0, 1];
    picks = picks.slice(0, A.MAX).map(i => ((i | 0) % roster.length + roster.length) % roster.length);
    while (picks.length < 2) picks.push((picks.length) % roster.length);
    const want = type === 3 ? 3 : type === 4 ? 4 : picks.length;
    if (want > picks.length) {
        for (let i = 0; i < roster.length && picks.length < want; i++) if (!picks.includes(i)) picks.push(i);
        while (picks.length < want) picks.push(picks[picks.length % 2] || 0);
    }
    picks = picks.slice(0, want);
    const n = picks.length;
    const m = {
        cfg, roster: [], f: [], n, type: custom ? custom.base : (type == null ? cfg.matchType : type), custom: custom || null, noLimit: 0,
        rules: cfg.rules, arena: cfg.arena, difficulty: cfg.difficulty,
        state: 0, timer: 120, frames: 0, over: 0, winner: -1,
        pinner: -1, pinned: -1, pin_t: 0, pin_count: 0,
        msg: '', msg_t: 0, bell_t: 0, camera_mode: 0, camera_t: 0, pyro_t: 0, win_t: 0,
        falls: [0, 0, 0, 0], last_fall_by: -1, hit_stop: 0, props: null, shake: 0
    };
    if (custom) {
        /* a custom stipulation only touches this match: its own weapon, blood, stamina and reversal rules, and the
           rope break and limb damage bits the rest of the engine already reads */
        m.cfg.feel = Object.assign({}, m.cfg.feel, {
            weapons: custom.rules.weapons, blood: custom.rules.blood, stamina: custom.rules.stamina,
            reversal: custom.rules.reversals ? (m.cfg.feel.reversal || 1) : 0
        });
        if (custom.rules.ropeBreak) m.rules |= 1; else m.rules &= ~1;
        if (custom.rules.countOut) m.rules |= 2; else m.rules &= ~2;
        if (custom.rules.reversals) m.rules |= 4; else m.rules &= ~4;
        if (!custom.minutes) m.noLimit = 1;
    }
    A.seed(0x4e52574b + roster.length * 977 + n);
    for (let i = 0; i < n; i++) {
        const w = roster[picks[i]];
        m.roster.push(w);
        const strength = +(w.power != null ? w.power : 70), spd = +(w.speed != null ? w.speed : 70);
        const endur = +(w.tough != null ? w.tough : (w.endurance != null ? w.endurance : 70));
        const tech = +(w.tech != null ? w.tech : 70), gain = +(w.gain != null ? w.gain : 70);
        const f = {
            id: i, hp: 100 + (endur / 2 | 0), max_hp: 100 + (endur / 2 | 0),
            spirit: 12, state: A.FS.IDLE, t: 0, dur: 1, move: 0, hit_done: 0,
            x: 0, z: 0, yaw: i & 1 ? -Math.PI / 2 : Math.PI / 2,
            limb: [0, 0, 0, 0], stun: 0, down_t: 0, getup_at: 0, wins: 0,
            pin_mash: 0, pin_count: 0, pin_immune: 0, pin_exhaust: 0, reversing: 0, reversal_t: 0, blocking: 0,
            target: -1, ai_style: (w.ai | 0) || 0, difficulty: cfg.difficulty,
            strength, speed: spd, endurance: endur, technique: tech, spirit_gain: gain,
            climbing: -1, climb_t: 0, hit_flash: 0, last_hit_by: -1,
            stamina: 100, chair: null, held_by: -1, sub: null, bleed: 0,
            human: i === 0, frozen: 0, prev_a: 0, prev_b: 0, out_t: 0
        };
        if (n === 2) { f.x = i ? 1.3 : -1.3; f.z = 0; }
        else if (n === 3) { f.x = i === 0 ? 0 : i === 1 ? -2.6 : 2.6; f.z = i === 0 ? -2 : 2.2; }
        else { f.x = i & 1 ? 2.7 : -2.7; f.z = i & 2 ? 2.7 : -2.7; }
        m.f.push(f);
    }
    /* TLC props. The cartridge has its own C set; this is the same idea for the studio and PC match. */
    if (m.type === 8 && feelOn(m, 'weapons')) m.props = [
        { kind: 'chair', x: 2.6, z: -2.4, held: -1 },
        { kind: 'chair', x: -2.8, z: 2.2, held: -1 },
        { kind: 'table', x: -3.5, z: -3.4, broken: 0 },
        { kind: 'table', x: 3.5, z: 3.4, broken: 0 },
        { kind: 'ladder', x: 0, z: 0, held: -1 }
    ];
    m.f[0].target = 1; m.f[1].target = 0;
    for (let i = 2; i < n; i++) m.f[i].target = 0;
    return m;
};

A.rosterFor = m => m.roster;

function pickTarget(m, who) {
    let best = -1, bd = 1e9;
    for (let i = 0; i < m.n; i++) if (i !== who && m.f[i].state !== A.FS.LOSE && m.f[i].state !== A.FS.WIN) {
        let d = dist(m.f[who], m.f[i]);
        if (m.f[i].state === A.FS.DOWN) d += 1.5;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

/* Which of the sixteen slots a button press reaches. The order is the same the AKI games use: what the situation
   offers beats what the buttons alone would pick, so the finisher only happens at full spirit, a signature over
   half, a corner move only in a corner, a rebound move only off the ropes and an aerial only from a corner. */
function slotFor(m, a, t, inp) {
    const w = m.roster[a.id], moves = slotsOf(w);
    let slot = 0;
    if (t.state === A.FS.CORNERED) slot = 12;
    else if (t.state === A.FS.DOWN) slot = nearCorner(a) ? 8 : 7;
    else if (t.state === A.FS.REBOUND) slot = 14;
    else if (nearCorner(a) && dist(a, t) > 1.9) slot = 13;
    else if (a.state === A.FS.RUN || (inp.run && (inp.x || inp.y))) slot = 10;
    else if (dist(a, t) <= 1.55) {
        if (a.spirit >= 100 && inp.b) slot = 9;
        else if (a.spirit >= 60 && inp.b) slot = 15;
        else if (facingDot(a, t) < -0.28) slot = 6;
        else if (inp.b) {
            /* up / down / left / right are slots 2 / 3 / 4 / 5; the old sum reached 4-7, which pointed the
               directions at the back, ground and running moves instead of the front grapples. */
            const ax = Math.abs(inp.x || 0), ay = Math.abs(inp.y || 0);
            slot = 2 + (ax > ay ? (inp.x > 0 ? 3 : 2) : (inp.y > 0 ? 0 : 1));
        } else slot = 0;
    } else slot = inp.run ? 10 : (inp.b ? 1 : 0);
    let mv = moves[slot];
    if (slot === 9 && w.fin64 != null) mv = +w.fin64;
    if (!A.move(mv)) mv = slot === 1 ? 2 : 0;
    return mv;
}

function beginMove(m, who, mv) {
    const a = m.f[who], t = m.f[a.target], M = A.move(mv);
    if (!M || !t) return;
    if (M.type !== 'aerial' && dist(a, t) > M.range + 0.35) return;
    face(a, t.x, t.z);
    a.move = mv; a.hit_done = 0; a.move_name = M.name;
    const grab = M.type === 'front' || M.type === 'back' || M.type === 'submit' || M.type === 'signature' || M.type === 'whip';
    setState(a, grab ? A.FS.GRAPPLE : A.FS.STRIKE, M.startup + M.active + M.recovery);
    if (M.type === 'aerial') a.dash = { x: t.x, z: t.z, n: Math.max(4, M.startup | 0) };
    if (M.type === 'finish') { a.spirit = 0; m.camera_mode = 2; m.camera_t = 90; say(m, M.name); }
    else if (M.type === 'signature') { a.spirit = Math.max(0, a.spirit - 55); m.camera_mode = 2; m.camera_t = 55; say(m, M.name); }
    a.stamina = Math.max(0, a.stamina - 2);
    if (grab && M.type !== 'whip' && isStanding(t) && t.state !== A.FS.BLOCK) {
        setState(t, A.FS.HELD, M.startup + M.active); t.last_hit_by = who;
    }
    if (M.type === 'run') a.state = A.FS.STRIKE;
}

/* Irish whip: the opponent runs to the nearest rope (or into the turnbuckles) and comes back. The attacker can meet
   them with the rebound slot, which is the clothesline-off-the-ropes the AKI games are built around. */
function whipOpponent(m, who) {
    const a = m.f[who], t = m.f[a.target];
    let dx = t.x - a.x, dz = t.z - a.z; const l = Math.hypot(dx, dz) || 1; dx /= l; dz /= l;
    t.whip_dir = [dx, dz];
    setState(t, A.FS.WHIPPED, 46);
    t.last_hit_by = who; t.spirit = Math.min(100, t.spirit + 2);
    say(m, 'IRISH WHIP');
}
function stepWhip(m, who) {
    const f = m.f[who]; f.t++;
    const dir = f.whip_dir || [0, 1];
    f.x = clamp(f.x + dir[0] * 0.24, -4.9, 4.9); f.z = clamp(f.z + dir[1] * 0.24, -4.9, 4.9);
    f.yaw = Math.atan2(dir[0], -dir[1]);
    /* a table in the path breaks and the whip ends in it */
    if (m.props) for (const p of m.props) if (p.kind === 'table' && !p.broken && Math.hypot(p.x - f.x, p.z - f.z) < 0.9) {
        p.broken = 1; f.x = p.x; f.z = p.z;
        setState(f, A.FS.DOWN, 1); f.down_t = 0; f.getup_at = 150;
        f.hp = Math.max(1, f.hp - 14); f.limb[A.PART.BODY] = Math.min(100, f.limb[A.PART.BODY] + 18);
        say(m, 'THROUGH THE TABLE!'); m.camera_mode = 2; m.camera_t = 40; m.shake = 10;
        return;
    }
    if (nearCorner(f)) { setState(f, A.FS.CORNERED, 100); say(m, 'INTO THE TURNBUCKLES'); return; }
    if (nearRopes(f) || f.t >= 40) {
        setState(f, A.FS.REBOUND, 52);
        f.whip_dir = [-dir[0], -dir[1]];
        say(m, 'OFF THE ROPES!');
    }
}
function stepRebound(m, who) {
    const f = m.f[who]; f.t++;
    const dir = f.whip_dir || [0, 1];
    f.x = clamp(f.x + dir[0] * 0.19, -4.9, 4.9); f.z = clamp(f.z + dir[1] * 0.19, -4.9, 4.9);
    f.yaw = Math.atan2(dir[0], -dir[1]);
    if (f.t >= 52) setState(f, A.FS.IDLE, 1);
}

/* submission holds: a struggle, not a dice roll. The victim mashes, the holder keeps the hold, ropes still break
   it, and every tick works the named body part. */
function beginSubmission(m, who, M) {
    const a = m.f[who], t = m.f[a.target];
    if (!t || !isStanding(t)) return;
    setState(a, A.FS.SUB, 1); setState(t, A.FS.SUBHELD, 1);
    const s = { who: t.id, by: who, t: 0, part: partOf(M), dmg: M.dmg, move: M.name, mash: 0 };
    a.sub = s; t.sub = s; t.held_by = who; t.sub_mash = 0;
    say(m, String(M.name || 'HOLD').toUpperCase() + ' LOCKED IN');
    m.camera_mode = 2; m.camera_t = 60;
}
function endSubmission(m, why) {
    for (const f of m.f) {
        if (f.state === A.FS.SUB) setState(f, A.FS.IDLE, 1);
        else if (f.state === A.FS.SUBHELD) setState(f, (why === 'TAP OUT!' || why === 'I QUIT!') ? A.FS.DOWN : A.FS.HIT, (why === 'TAP OUT!' || why === 'I QUIT!') ? 1 : 20);
        f.sub = null; f.held_by = -1;
    }
    say(m, why);
}
function stepSubmission(m, who) {
    const a = m.f[who], t = m.f[a.target], s = a.sub;
    if (!s || !t) { endSubmission(m, 'HOLD RELEASED'); return; }
    s.t++;
    if (s.t % 24 === 0) {
        const d = Math.max(1, (s.dmg || 6) * (60 + a.technique) / 140 | 0);
        t.hp = Math.max(0, t.hp - d);
        t.limb[s.part] = Math.min(100, t.limb[s.part] + 5);
        a.spirit = Math.min(100, a.spirit + 2);
        t.hit_flash = 6;
    }
    if ((m.rules & 1) && nearRopes(t)) { endSubmission(m, 'ROPE BREAK!'); return; }
    const need = 9 + (t.limb[s.part] / 12 | 0);
    if (s.mash >= need) { endSubmission(m, 'ESCAPED THE HOLD'); return; }
    if (s.t > 240 || t.hp <= 0) { const w = who; endSubmission(m, (m.custom && m.custom.quit) ? 'I QUIT!' : 'TAP OUT!'); awardFall(m, w); return; }
}

/* a chair is a real object: pick it up, swing it, drop it */
function grabProp(m, who) {
    const f = m.f[who];
    if (f.chair) { f.chair.held = -1; f.chair.x = f.x + Math.sin(f.yaw) * 0.6; f.chair.z = f.z - Math.cos(f.yaw) * 0.6; f.chair = null; say(m, 'DROPPED THE CHAIR'); return; }
    if (!m.props) return;
    let best = null, bd = 1.4;
    for (const p of m.props) if (p.kind === 'chair' && p.held < 0) { const d = Math.hypot(p.x - f.x, p.z - f.z); if (d < bd) { bd = d; best = p; } }
    if (!best) { say(m, 'NO CHAIR HERE'); return; }
    best.held = f.id; f.chair = best; say(m, 'PICKED UP A CHAIR');
}
function climbStart(m, who) {
    const f = m.f[who];
    if (m.type === 8) {
        const lad = (m.props || []).find(p => p.kind === 'ladder');
        if (lad && Math.hypot(f.x - lad.x, f.z - lad.z) < 1.2) { f.climbing = who; setState(f, A.FS.CLIMB, 1); f.climb_t = 0; say(m, 'UP THE LADDER!'); return; }
        say(m, 'GET TO THE LADDER'); return;
    }
    if (m.type === 7 && Math.abs(f.x) > 4.2 && Math.abs(f.z) > 4.2) { f.climbing = who; setState(f, A.FS.CLIMB, 1); f.climb_t = 0; say(m, 'CLIMB!'); return; }
    say(m, 'NOTHING TO CLIMB');
}
function wakeTaunt(m, who) {
    const f = m.f[who], t = m.f[f.target];
    setState(f, A.FS.TAUNT, 40);
    let gain = 12;
    if (t && isDown(t) && dist(f, t) < 2.4) { gain = 22; t.getup_at = Math.min(t.getup_at, t.t + 16); say(m, 'CALLED FOR THE FINISHER'); }
    f.spirit = Math.min(100, f.spirit + gain);
    f.stamina = Math.min(100, f.stamina + 6);
}

/* Each count is its own struggle: the defender has to beat this many presses inside one second. A fresh
 * wrestler only needs a few; a spent one needs more than a tired pair of thumbs can manage, which is what
 * makes a worked-over opponent stay down. */
const pinThreshold = f => Math.max(1, 3 + ((100 - Math.min(100, Math.max(0, f.hp))) / 9 | 0) + ((100 - f.spirit) / 40 | 0) + (f.pin_exhaust | 0) * 2);

function awardFall(m, who) {
    m.falls[who]++;
    m.last_fall_by = who;
    if (m.type === 2 || m.type === 6) {
        if (m.type === 2 && m.falls[who] >= 2) {
            m.over = 1; m.winner = who; m.state = 2; setState(m.f[who], A.FS.WIN, 1);
        } else {
            say(m, m.type === 6 ? 'FALL!' : '1 FALL EACH - KEEP GOING');
            for (let i = 0; i < m.n; i++) {
                const f = m.f[i];
                f.hp = f.max_hp; f.spirit = 15; f.limb = [0, 0, 0, 0];
                f.state = A.FS.IDLE; f.t = 0; f.wins = m.falls[i];
            }
            if (m.f[0]) { m.f[0].x = -1.4; m.f[0].z = 0; }
            if (m.f[1]) { m.f[1].x = 1.4; m.f[1].z = 0; }
            m.pinner = m.pinned = -1; m.pin_t = m.pin_count = 0;
        }
        return;
    }
    m.over = 1; m.winner = who; m.state = 2;
    for (let i = 0; i < m.n; i++) setState(m.f[i], i === who ? A.FS.WIN : A.FS.LOSE, 1);
    say(m, 'WINNER');
}

function applyHit(m, who, dmg, part, knock, name, finisher, M) {
    const a = m.f[who], d = m.f[a.target];
    if (!d) return;
    let reversed = 0;
    if (d.state !== A.FS.DOWN && d.state !== A.FS.HELD && d.reversing > 0 && who !== d.id) {
        /* a harder move is harder to reverse, and a hurt arm cannot grab the counter */
        const hard = M && M.reversal != null ? Math.max(0.4, (100 - M.reversal) / 100) : 1;
        const chance = (d.reversal_t + (d.technique / 3 | 0)) * hard * (1 - d.limb[A.PART.ARM] / 240);
        if (rr(100) < chance) reversed = 1;
    }
    if (reversed && !finisher) {
        setState(a, A.FS.HIT, 22); a.hit_flash = 10; a.last_hit_by = d.id;
        setState(d, A.FS.IDLE, 1); d.spirit = Math.min(100, d.spirit + 7);
        say(m, 'REVERSED!'); m.camera_mode = 2; m.camera_t = 30; return;
    }
    const atk = 50 + a.strength, def = 50 + d.endurance;
    let real = dmg * atk / def | 0;
    if (d.blocking && d.state !== A.FS.HELD) real = real * 28 / 100 | 0;
    if (m.rules & 8) real = real * (100 + (d.limb[part] / 3 | 0)) / 100 | 0;
    /* a worked-over arm hits softer, a tired wrestler hits softer, and a chair is worth the risk of the DQ */
    if (a.limb[A.PART.ARM] > 70) real = real * 82 / 100 | 0;
    if (feelOn(m, 'stamina') && a.stamina < 20) real = real * 78 / 100 | 0;
    if (a.chair) {
        real = real * 17 / 10 | 0;
        a.chair.held = -1; a.chair.x = d.x; a.chair.z = d.z; a.chair = null;
        m.hit_stop = 8; m.shake = 9; say(m, 'CHAIR SHOT!');
        if (m.custom && m.custom.rules.dq) {
            m.over = 1; m.winner = d.id; m.state = 2; say(m, 'DISQUALIFIED');
            setState(a, A.FS.LOSE, 1); setState(d, A.FS.WIN, 1); return;
        }
    }
    if (real < 1) real = 1;
    d.hp = Math.max(0, d.hp - real);
    d.limb[part] = Math.min(100, d.limb[part] + (real / 2 | 0));
    d.hit_flash = 10; d.last_hit_by = who;
    if (part === A.PART.HEAD && d.limb[A.PART.HEAD] > 65 && feelOn(m, 'blood')) d.bleed = Math.min(100, (d.bleed | 0) + 12);
    a.spirit = Math.min(100, a.spirit + 3 + (a.spirit_gain / 25 | 0));
    d.spirit = Math.min(100, d.spirit + 1);
    a.stamina = Math.max(0, a.stamina - 1.2);
    if (d.hp === 0) knock = 1;
    if (knock || d.state === A.FS.HELD) {
        setState(d, A.FS.DOWN, 1); d.down_t = 0;
        d.getup_at = 90 + ((100 - d.hp) / 2 | 0) + (d.limb[A.PART.LEG] / 3 | 0);
        if (d.hp === 0) d.getup_at = m.type === 5 ? 600 : 150;
        d.blocking = 0;
    } else setState(d, A.FS.HIT, 18 + (d.limb[A.PART.HEAD] / 20 | 0));
    m.hit_stop = finisher ? 9 : 3;
    if (finisher) { m.camera_mode = 2; m.camera_t = 80; }
    if (name) say(m, name);
}

function stepMove(m, who) {
    const a = m.f[who], t = m.f[a.target], M = A.move(a.move);
    if (!M || !t) { setState(a, A.FS.IDLE, 1); return; }
    a.t++;
    /* an aerial move travels to the target while it winds up, so a springboard really crosses the ring */
    if (a.dash) {
        a.x += (a.dash.x - a.x) * 0.34; a.z += (a.dash.z - a.z) * 0.34;
        if (a.t >= a.dash.n) a.dash = null;
    }
    if (!a.hit_done && a.t >= M.startup) {
        a.hit_done = 1;
        const ranged = M.type === 'top' || M.type === 'run' || M.type === 'ground' || M.type === 'aerial';
        if (M.type === 'whip') {
            if (dist(a, t) <= M.range + 0.45 && isStanding(t)) whipOpponent(m, who); else say(m, 'MISSED');
        } else if (dist(a, t) <= M.range + (ranged ? 0.9 : 0.3)) {
            if (M.type === 'submit' && isStanding(t) && t.state !== A.FS.DOWN && !(m.custom && !m.custom.win.sub)) beginSubmission(m, who, M);
            else {
                applyHit(m, who, M.dmg, partOf(M), M.knock, M.name, M.type === 'finish', M);
                if (M.type === 'aerial' || M.type === 'corner' || M.type === 'rebound') { m.camera_mode = 2; m.camera_t = 40; }
            }
        } else if (M.type === 'run' || M.type === 'aerial') say(m, 'MISSED');
    }
    if (a.t >= a.dur && a.state !== A.FS.CLIMB) setState(a, A.FS.IDLE, 1);
}

function beginPin(m, who) {
    if (m.custom && !m.custom.win.pin) { say(m, 'NO PINFALL IN THIS MATCH'); return; }
    const a = m.f[who], t = m.f[a.target];
    if (!t || m.type === 7 || m.type === 5 || m.type === 8) return;
    if (t.pin_immune > 0 || t.state !== A.FS.DOWN || dist(a, t) > 1.75) return;
    a.state = A.FS.PIN; a.t = 0; a.dur = 1;
    t.state = A.FS.PINNED; t.t = 0; t.pin_mash = 0; t.pin_count = 0;
    m.pinner = who; m.pinned = a.target; m.pin_t = 0; m.pin_count = 0;
    face(a, t.x, t.z); say(m, 'PIN!');
}
function breakPin(m, why) {
    const pinner = m.pinner, pinned = m.pinned;
    if (pinner >= 0) setState(m.f[pinner], why === 'KICK OUT!' ? A.FS.HIT : A.FS.IDLE, why === 'KICK OUT!' ? 34 : 1);
    if (pinned >= 0) {
        setState(m.f[pinned], A.FS.DOWN, 1);
        /* a kick-out buys a moment: no instant re-pin on the same second,
           and each escape makes the next pin a little harder to survive */
        if (why === 'KICK OUT!') { m.f[pinned].pin_immune = 100; m.f[pinned].pin_exhaust = (m.f[pinned].pin_exhaust | 0) + 1; }
    }
    m.pinner = m.pinned = -1; m.pin_t = m.pin_count = 0;
    say(m, why);
}
function processPin(m) {
    if (m.pinner < 0 || m.pinned < 0) return;
    const p = m.f[m.pinner], d = m.f[m.pinned];
    if (!p || !d || p.state !== A.FS.PIN || d.state !== A.FS.PINNED) { m.pinner = m.pinned = -1; return; }
    m.pin_t++;
    if (m.pin_t % 60 === 0) {
        if (d.pin_mash >= pinThreshold(d)) { breakPin(m, 'KICK OUT!'); return; }
        d.pin_mash = 0;
        m.pin_count++;
        if (m.pin_count >= 3) { const w = m.pinner; m.pinner = m.pinned = -1; awardFall(m, w); return; }
    }
    const rope = Math.abs(d.x) > 4.55 || Math.abs(d.z) > 4.55;
    if (rope && (m.rules & 1) && m.pin_t > 18) { breakPin(m, 'ROPE BREAK!'); return; }
    for (let i = 0; i < m.n; i++) if (i !== m.pinner && i !== m.pinned && isStanding(m.f[i])) {
        if (dist(m.f[i], d) < 1.7) { setState(m.f[i], A.FS.HIT, 10); breakPin(m, 'PIN BROKEN!'); return; }
    }
}

function stepDown(m, who) {
    const f = m.f[who];
    f.t++; f.down_t++;
    if (m.type === 5 && f.down_t === 600) { awardFall(m, f.last_hit_by >= 0 ? f.last_hit_by : 0); return; }
    if (f.t >= f.getup_at && f.state === A.FS.DOWN) setState(f, A.FS.GETUP, 28);
    if (f.state === A.FS.GETUP && f.t >= 28) setState(f, A.FS.IDLE, 1);
}

function stepHuman(m, who, inp) {
    const f = m.f[who];
    if (f.frozen || f.state === A.FS.LOSE || f.state === A.FS.WIN) return;
    if (f.state === A.FS.PINNED) {
        if (inp.a && !f.prev_a) f.pin_mash++;
        if (inp.b && !f.prev_b) f.pin_mash++;
        f.prev_a = inp.a; f.prev_b = inp.b;
        return;
    }
    if (f.state === A.FS.SUBHELD) {
        const holder = m.f[f.held_by];
        if (holder && holder.sub) { if (inp.a && !f.prev_a) holder.sub.mash++; if (inp.b && !f.prev_b) holder.sub.mash++; }
        f.prev_a = inp.a; f.prev_b = inp.b;
        return;
    }
    if (f.state === A.FS.WHIPPED || f.state === A.FS.REBOUND || f.state === A.FS.CORNERED) { f.prev_a = inp.a; f.prev_b = inp.b; return; }
    if (f.state === A.FS.DOWN) { if ((inp.a || inp.b) && f.t > 30) setState(f, A.FS.GETUP, 20); return; }
    if (f.state === A.FS.PIN || f.state === A.FS.GRAPPLE || f.state === A.FS.STRIKE || f.state === A.FS.HIT || f.state === A.FS.GETUP || f.state === A.FS.SUB) return;
    f.blocking = inp.z && canAct(f);
    if (inp.z_edge) { f.reversing = 14; f.reversal_t = Math.round((38 + (f.technique / 2 | 0) + m.difficulty * 4) * revScale(m)); }
    if (f.reversing > 0) f.reversing--;
    if (inp.start) return;
    if (inp.pin) { beginPin(m, who); return; }
    f.target = pickTarget(m, who);
    if (f.target < 0) return;
    const t = m.f[f.target];
    if (inp.pick) { grabProp(m, who); return; }
    if (inp.taunt && canAct(f)) { wakeTaunt(m, who); return; }
    if (inp.climb && canAct(f)) { climbStart(m, who); return; }
    if (canAct(f) && (inp.a || inp.b)) { beginMove(m, who, slotFor(m, f, t, inp)); return; }
    const mag = Math.hypot(inp.x || 0, inp.y || 0);
    if (mag > 12 && canAct(f)) {
        /* exhaustion is real: a wrestler with an empty stamina bar walks, and cannot start a run */
        const running = !!inp.run && f.stamina > 6;
        const stam = feelOn(m, 'stamina') ? 0.62 + 0.38 * (f.stamina / 100) : 1;
        let sp = (2.4 + (m.roster[f.id].speed | 0 || 65) / 45) * (running ? 1.8 : 1) * (1 - f.limb[A.PART.LEG] / 320) * stam;
        const dx = inp.x / 100, dz = -inp.y / 100;
        const limX = ringOutOk(m) ? 7.6 : 5.1, limZ = ringOutOk(m) ? 7.9 : 5.1;
        f.x = clamp(f.x + dx * sp * 0.018, -limX, limX);
        f.z = clamp(f.z + dz * sp * 0.018, -limZ, limZ);
        if (dist(f, t) < 2) face(f, t.x, t.z); else f.yaw = Math.atan2(dx, -dz);
        f.state = running ? A.FS.RUN : A.FS.WALK; f.t = 0;
    } else if (canAct(f)) f.state = A.FS.IDLE;
}

A.ai = (m, who) => {
    const out = { x: 0, y: 0, a: 0, b: 0, z: 0, z_edge: 0, run: 0, pin: 0, taunt: 0, climb: 0, pick: 0, start: 0 };
    const f = m.f[who];
    /* the CPU kicks out at a human rate, scaled by difficulty, instead of mashing perfectly */
    if (f.state === A.FS.PINNED) { out.a = ((m.frames + who) % (14 - m.difficulty * 3)) === 0; return out; }
    if (f.state === A.FS.SUBHELD) { out.a = ((m.frames + who) % (16 - m.difficulty * 4)) === 0; return out; }
    if (f.state === A.FS.WHIPPED || f.state === A.FS.REBOUND || f.state === A.FS.CORNERED || f.state === A.FS.SUB) return out;
    /* a knocked-out wrestler stays down: pressing up at zero health would break the Last Man Standing count */
    if (f.state === A.FS.DOWN) { if (f.t > 45 && f.hp > 0 && ((m.frames + who) & 15) === 0) out.a = 1; return out; }
    if (f.state === A.FS.PIN || f.state === A.FS.WIN || f.state === A.FS.LOSE) return out;
    if (canAct(f) && ringOutOk(m) && f.out_t > 240 && (m.rules & 2)) {
        const dx = -f.x, dz = -f.z, dd = Math.hypot(dx, dz) + 0.001;
        out.x = dx / dd * 100; out.y = -dz / dd * 100; out.run = 1; return out;
    }
    if (f.target < 0 || !m.f[f.target] || !isStanding(m.f[f.target]) || m.f[f.target].state === A.FS.LOSE) f.target = pickTarget(m, who);
    /* mid-move the input is ignored, so deciding to pin while in STRIKE/HIT only threw the chance away:
       wait for the recovery to finish and decide then. */
    if (!canAct(f)) return out;
    if (m.type === 7 && canAct(f)) {
        if (Math.abs(f.x) > 4.2 && Math.abs(f.z) > 4.2) { out.climb = 1; return out; }
        /* commit to one corner: flipping the stick at z=0 made the N64 AI
           pace along the rope instead of climbing out. */
        if (!f.cageCorner) f.cageCorner = [f.x >= 0 ? 1 : -1, f.z >= 0 ? 1 : -1];
        out.x = f.cageCorner[0] * 100; out.y = f.cageCorner[1] * 100; return out;
    }
    /* TLC: fetch a chair, and go for the belt once the spirit bar is full */
    if (m.type === 8 && canAct(f) && m.props) {
        const lad = m.props.find(p => p.kind === 'ladder');
        const foe = f.target >= 0 ? m.f[f.target] : null;
        if (lad && (f.spirit >= 55 || (foe && foe.hp <= 0 && !isStanding(foe)))) {
            const d = Math.hypot(f.x - lad.x, f.z - lad.z);
            if (d < 1.15) { out.climb = 1; return out; }
            out.x = (lad.x - f.x) / (d || 1) * 100; out.y = -(lad.z - f.z) / (d || 1) * 100; return out;
        }
        if (!f.chair) {
            let c = null, bd = 6;
            for (const p of m.props) if (p.kind === 'chair' && p.held < 0) { const d = Math.hypot(p.x - f.x, p.z - f.z); if (d < bd) { bd = d; c = p; } }
            if (c) {
                if (bd < 1.05) { out.pick = 1; return out; }
                out.x = (c.x - f.x) / (bd || 1) * 100; out.y = -(c.z - f.z) / (bd || 1) * 100; return out;
            }
        }
    }
    if (f.target < 0) return out;
    const t = m.f[f.target], d = Math.floor(dist(f, t) * 10);
    const reaction = 76 + m.difficulty * 8 - f.difficulty * 5 - (f.stamina < 25 ? 12 : 0);
    if (t.state === A.FS.STRIKE || t.state === A.FS.GRAPPLE) {
        if (rr(100) > reaction) out.z = 1;
        if (rr(100) < 18 + m.difficulty * 8) out.z_edge = 1;
    }
    /* coming off the ropes: meet them */
    if (t.state === A.FS.REBOUND && d < 24) { out.a = 1; return out; }
    if (d > 15) {
        /* walk at the opponent, not blindly up the ring (the N64 core's AI
           could walk into the far ropes when the rival stood to the side). */
        const dx = t.x - f.x, dz = t.z - f.z, len = Math.hypot(dx, dz) || 1;
        out.x = dx / len * 100; out.y = -dz / len * 100;
        out.run = d > 30 && f.stamina > 30 && rr(100) < 28;
        if (rr(100) < 2) out.taunt = 1;
        return out;
    }
    if (t.state === A.FS.CORNERED && rr(100) < 72) { out.b = 1; return out; }
    /* a downed opponent comes first: a full spirit bar with nobody standing to use it on would otherwise
       keep the CPU throwing finishers at air while the match runs out of time. */
    if (t.state === A.FS.DOWN) {
        /* Last Man Standing is a ten count: let the referee count instead of
           resetting the count with a ground attack every second. */
        if (m.type === 5) return out;
        /* the wake-up taunt: build the bar and bring them up instead of pinning */
        if (f.spirit < 92 && rr(100) < 16) { out.taunt = 1; return out; }
        /* do not pin a body lying on the ropes: it just burns a rope break */
        const canPin = !((m.rules & 1) && nearRopes(t));
        if (canPin && rr(100) < 55) { out.pin = 1; return out; }
        out.b = rr(100) < 35; out.a = out.b ? 0 : 1; return out;
    }
    if (f.spirit >= 100 && rr(100) < 55) { out.b = 1; return out; }
    if (f.spirit >= 60 && f.spirit < 100 && rr(100) < 30) { out.b = 1; return out; }
    const style = f.ai_style | 0;
    if (style === 1 || style === 4) { out.a = rr(100) < 55 ? 1 : 0; out.b = out.a ? 0 : 1; }
    else if (style === 2) out.b = 1;
    else if (style === 3 && rr(100) < 35) { out.run = 1; out.y = 100; }
    else { out.a = rr(100) < 45 ? 1 : 0; out.b = out.a ? 0 : 1; }
    out.x = rr(5) - 2; out.y = rr(5) - 2;
    if (rr(100) < 8) out.pin = 1;
    return out;
};

A.step = (m, inputs) => {
    if (m.state === 0) {
        m.timer--;
        if (m.timer <= 0) {
            m.state = 1;
            m.timer = m.noLimit ? 0 : ((m.custom ? m.custom.minutes : m.cfg.minutes) || 5) * 60 * 60;
            m.bell_t = 45; m.pyro_t = 170; say(m, 'BELL');
        }
        return m;
    }
    if (m.state === 2) return m;
    m.frames++;
    if (m.hit_stop > 0) { m.hit_stop--; return m; }
    if (m.msg_t > 0) m.msg_t--;
    if (m.bell_t > 0) m.bell_t--;
    if (m.pyro_t > 0) m.pyro_t--;
    if (m.over) m.win_t++;
    if (m.camera_t > 0) m.camera_t--; else m.camera_mode = 0;
    if (!m.noLimit) {
        if (m.timer > 0) m.timer--;
        if (m.timer === 0) {
            if (m.type === 6) {
                let best = 0, tie = 0;
                for (let i = 1; i < m.n; i++) {
                    if (m.falls[i] > m.falls[best]) { best = i; tie = 0; }
                    else if (m.falls[i] === m.falls[best]) tie = 1;
                }
                m.over = 1; m.winner = tie ? -1 : best; m.state = 2;
                say(m, tie ? 'TIME - DRAW' : 'TIME - MOST FALLS WINS');
            } else { m.over = 1; m.winner = -1; m.state = 2; say(m, 'TIME LIMIT DRAW'); }
            return m;
        }
    }
    for (let i = 0; i < m.n; i++) {
        const f = m.f[i];
        if (f.hit_flash > 0) f.hit_flash--;
        if (f.pin_immune > 0) f.pin_immune--;
        if (f.state === A.FS.CLIMB) {
            f.climb_t++;
            if (f.climb_t >= 180) { m.over = 1; m.winner = i; m.state = 2; say(m, m.type === 8 ? 'GRABBED THE BELT!' : 'ESCAPED THE CAGE!'); return m; }
            continue;
        }
        if (f.state === A.FS.TAUNT && ++f.t >= f.dur) setState(f, A.FS.IDLE, 1);
        if (f.state === A.FS.HIT && ++f.t >= f.dur) setState(f, A.FS.IDLE, 1);
        /* a grabbed wrestler is only held for the move's wind-up: without this a grapple that misses its
           distance check leaves the victim stuck in HELD for the rest of the match. */
        if (f.state === A.FS.HELD && ++f.t >= f.dur) setState(f, A.FS.IDLE, 1);
        if (f.state === A.FS.DOWN || f.state === A.FS.GETUP) stepDown(m, i);
        /* Create-a-Match knockout: a wrestler who has been out cold for four seconds is stopped by the referee */
        if (m.custom && m.custom.win.ko && f.state === A.FS.DOWN && f.hp <= 0 && f.down_t >= 240) {
            const w = f.last_hit_by >= 0 ? f.last_hit_by : (i ? 0 : 1);
            m.over = 1; m.winner = w; m.state = 2; say(m, 'KNOCKED OUT');
            setState(f, A.FS.LOSE, 1); if (m.f[w]) setState(m.f[w], A.FS.WIN, 1);
            return m;
        }
        if (f.state === A.FS.STRIKE || f.state === A.FS.GRAPPLE) stepMove(m, i);
        if (f.state === A.FS.WHIPPED) stepWhip(m, i);
        else if (f.state === A.FS.REBOUND) stepRebound(m, i);
        else if (f.state === A.FS.CORNERED) { if (++f.t >= f.dur) setState(f, A.FS.IDLE, 1); }
        else if (f.state === A.FS.SUB) stepSubmission(m, i);
        if (f.state === A.FS.PIN) f.t++;
        if (feelOn(m, 'stamina')) {
            if (f.state === A.FS.RUN) f.stamina = Math.max(0, f.stamina - 0.5);
            else if (f.state === A.FS.WALK) f.stamina = Math.max(0, f.stamina - 0.1);
            else f.stamina = Math.min(100, f.stamina + (f.state === A.FS.DOWN ? 0.55 : 0.24) * (f.limb[A.PART.BODY] > 70 ? 0.55 : 1));
        } else f.stamina = 100;
        if (f.state === A.FS.CORNERED && f.stamina < 100) f.stamina = Math.min(100, f.stamina + 0.3);
        const inp = (inputs && inputs[i]) || (f.human ? inputs && inputs[0] : null) || A.ai(m, i);
        stepHuman(m, i, inp);
    }
    /* the referee's ten count: step outside and stay there and the match is gone; get back in and the count resets */
    if (ringOutOk(m) && (m.rules & 2) && m.type !== 1) {
        for (let i = 0; i < m.n; i++) {
            const f = m.f[i];
            if (f.state === A.FS.WIN || f.state === A.FS.LOSE) continue;
            if (outsideRing(f)) {
                f.out_t = (f.out_t | 0) + 1;
                if (f.out_t % 60 === 0) say(m, String((m.roster[f.id] && m.roster[f.id].name) || 'WRESTLER').toUpperCase() + '  ' + (f.out_t / 60));
                if (f.out_t >= 600) {
                    if (m.n === 2) {
                        const w = 1 - i;
                        m.over = 1; m.winner = w; m.state = 2;
                        setState(m.f[w], A.FS.WIN, 1); setState(f, A.FS.LOSE, 1);
                        say(m, 'COUNT OUT!'); return m;
                    }
                    f.x = clamp(f.x, -4.4, 4.4); f.z = clamp(f.z, -4.4, 4.4);
                    f.hp = Math.max(1, f.hp - 10); f.out_t = 0; say(m, 'DRAGGED BACK IN');
                }
            } else if (f.out_t > 0) f.out_t = f.out_t > 4 ? f.out_t - 4 : 0;
        }
    }
    processPin(m);
    if (m.over) m.state = 2;
    return m;
};

/* inputs from a keyboard / gamepad `keys` object, with edge detection */
A.input = (keys, prev) => {
    keys = keys || {}; prev = prev || {};
    const down = (...names) => names.some(n => !!keys[n]);
    const edge = (...names) => down(...names) && !names.some(n => !!prev[n]);
    const inp = {
        x: (down('ArrowRight', 'd', 'D') ? 100 : 0) - (down('ArrowLeft', 'a', 'A') ? 100 : 0),
        y: (down('ArrowUp', 'w', 'W') ? 100 : 0) - (down('ArrowDown', 's', 'S') ? 100 : 0),
        a: edge('z', 'Z', 'j', 'J'),
        b: edge('x', 'X', 'k', 'K'),
        z: down('c', 'C', 'l', 'L'),
        z_edge: edge('c', 'C', 'l', 'L'),
        run: down('Shift', 'r', 'R'),
        pin: edge('q', 'Q', 'n', 'N'),
        taunt: edge('v', 'V', 'u', 'U'),
        climb: edge('e', 'E', 'm', 'M'),
        pick: edge('g', 'G', 'g'),
        start: edge('p', 'P', 'Start')
    };
    return inp;
};

/* ---------------------------------------------------------------- presentation */
/* The cast's colours are the cartridge's own tables (8 skins, 8 hair colours, 32 trunks and 32 boots), so the
   studio match wears exactly what the ROM draws and the editor's swatches pick the same numbers. */
const W64T = (typeof NRWrestling64 !== 'undefined' && NRWrestling64) || (typeof require === 'function' ? (() => { try { return require('./nrwrestling64.js'); } catch (e) { return null; } })() : null);
const SKIN = (W64T && W64T.SKIN) || ['#f1c27d', '#e0ac69', '#c68642', '#8d5524', '#5b3a1e', '#ffdbac', '#d9a066', '#a86b3c'];
const HAIR = (W64T && W64T.HAIR) || ['#161616', '#4a2e1c', '#8a5a2b', '#d8b45a', '#9a2b1e', '#3a4a7a', '#9a9a9a', '#5a2b6a'];
const TOPS = W64T && W64T.TRUNKS ? W64T.TRUNKS.slice() : ['#f5c542', '#e85a9a', '#3ac6d8', '#3aa85a', '#e88a2a', '#7a5ad8', '#e8e8e8', '#2a5ad8', '#d83a3a', '#222222'];
const PANTS = TOPS;
const BOOTS = (W64T && W64T.BOOTS) || ['#1b1b1b', '#e8e8e8', '#5a3a22', '#2a4a8a', '#a82a2a', '#2a7a3a', '#c8a23a', '#6a6a6a', '#b8b8c0', '#5a2a7a'];
const rgb = h => [1, 3, 5].map(i => parseInt(String(h).slice(i, i + 2), 16) || 0);
const EYE_COL = [[70, 52, 36], [64, 92, 132], [62, 108, 78], [44, 34, 30]];
const pickOf = (arr, i) => arr[((i | 0) % arr.length + arr.length) % arr.length];
/* A style carries the painted face and cloth as small textures (NRAnim draws them on the head and chest), so the
   same skin / hair / trunks / pattern data that the ROM reads also paints the studio wrestler. */
A.style = c => {
    const H = ['short', 'long', 'bun', 'curly', 'bald', 'mohawk', 'ponytail', 'crewcut'];
    /* the cartridge's own record decides the look, so the studio, the PC build and the ROM wear the same trunks,
       shirt and face; a project that only has the older fields still resolves through the same fallbacks */
    const L = (W && W.lookOf) ? W.lookOf(c, 0) : null;
    const idx = (v, n, d) => { v = Math.round(+v); return Number.isFinite(v) ? ((v % n) + n) % n : d; };
    const skin = rgb(pickOf(SKIN, L ? L.skin : c.skin)), hairC = rgb(pickOf(HAIR, L ? L.hairColor : c.hairc)),
        trunks = rgb(pickOf(PANTS, L ? L.trunkColor : c.pants)), boots = rgb(pickOf(BOOTS, L ? L.bootColor : c.boots));
    const singlet = (c.top | 0) !== 0, face = L ? L.face : (c.beard | 0);
    const sbeard = face === 2 ? 1 : (face >= 3 && face <= 5 ? 2 : 0);
    const paint = L ? [0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 1, 1][face] : (c.paint | 0);
    const st = {
        skin, hair: hairC, hairStyle: H[L ? L.hair : idx(c.hair, 8, 0)],
        shirt: singlet ? trunks : skin, pants: trunks, shoes: boots,
        height: L ? (L.sex ? .95 : 1) + L.weight * .02 : (c.height || 1),
        bulk: L ? (L.sex ? .92 : 1.08) + L.weight * .07 : (c.build || 1),
        eye: EYE_COL[L ? L.eyes : idx(c.eyes, 4, 0)],
        outfit: 'top', sleeveNone: true, stubble: sbeard === 1
    };
    if (sbeard >= 2) st.beard = hairC;
    if (TX) {
        const key = [skin.join('.'), hairC.join('.'), face, paint, c.heel, trunks.join('.'), boots.join('.'), L ? L.shirt : (c.top | 0), L ? L.trunkStyle : (c.pattern | 0)].join('.');
        st.faceTex = TX.get('face', key, () => TX.face({ skin, hair: hairC, eye: st.eye, beard: sbeard, paint, heel: c.heel | 0 }));
        st.tightsTex = TX.get('tights', key, () => TX.tights({ base: trunks, trim: TX.shade(trunks, .45), mark: String(c.name || '').replace(/[^A-Za-z0-9]/g, '').slice(0, 3) }));
        st.trunksTex = TX.get('trunks', key, () => TX.trunks({ base: trunks, trim: boots, pattern: L ? L.trunkStyle : (c.pattern | 0), seed: (L ? L.trunkStyle : (c.pants | 0)) * 7 + (c.top | 0) }));   /* trunks cloth below */
        if (singlet) st.clothTex = st.tightsTex;   /* and the chest panel is the singlet */
    }
    return st;
};

function scene(g, m, st) {
    st = st || {};
    /* the studio page has the 3D modules as globals; node (tests, the PC exporter) needs them required */
    const W3 = (typeof NR3D !== 'undefined') ? NR3D : (typeof require === 'function' ? require('./nr3d.js') : (root && root.NR3D));
    const AN = (typeof NRAnim !== 'undefined') ? NRAnim : (typeof require === 'function' ? require('./nranim.js') : (root && root.NRAnim));
    if (!W3 || !AN) return;
    const R3 = st.R3 || (st.R3 = W3.create(320, 240)); R3.fx = true; R3.sun = true;
    R3.smooth = false;   /* chunky nearest texels, the way a 1999 cartridge sampled its painted textures */
    const cfg = m.cfg || {}, raw = cfg.colors || {};
    /* the project stores arena colours 5 bits a channel; the software renderer wants 8, or the whole ring reads black */
    const c8 = c => TX ? TX.c8(c) : c;
    const col = { ring: c8(raw.ring || [24, 8, 10]), mat: c8(raw.mat || [8, 18, 30]), rope: c8(raw.rope || [30, 24, 8]), apron: c8(raw.apron || [12, 12, 16]) };
    const title = String(cfg.title || (m.meta && m.meta.title) || 'SQUARED CIRCLE ICONS').toUpperCase();
    /* every painted surface is built once per look: change a colour or the show name and the whole set repaints */
    const tkey = [title, col.mat.join('.'), col.ring.join('.'), col.apron.join('.'), col.rope.join('.'), cfg.logo ? 1 : 0, cfg.feel && cfg.feel.signs ? 1 : 0].join('|');
    if (TX && (!st.tex || st.tex.key !== tkey)) st.tex = {
        key: tkey,
        mat: TX.mat({ colors: { mat: raw.mat, ring: raw.ring }, title }),
        apron: TX.apron({ colors: { apron: raw.apron, ring: raw.ring }, title }),
        pad: TX.pad({ colors: { rope: raw.rope } }),
        crowd: TX.crowd(cfg, 0), crowd2: TX.crowd(cfg, 1),
        tron: TX.tron({ colors: { mat: raw.mat }, title })
    };
    const tex = st.tex || null;
    st.t = (st.t || 0) + 1 / 60;
    let tx = 0;
    for (let i = 0; i < m.n; i++) tx += m.f[i].x;
    tx /= Math.max(1, m.n);
    const ang = 0.62 * Math.PI * 2, distc = 10.2;
    let cx = Math.cos(ang) * distc, cz = Math.sin(ang) * distc;
    /* the show opens on a wide crane shot and eases down to the hard camera as the bell comes */
    const intro = m.state === 0 ? 1 - Math.max(0, m.timer) / 120 : 1, ease = intro * intro * (3 - 2 * intro);
    let camx = tx * 0.35, camy = 6.1 - 1.4 * ease, camz = 13.8 - 2.3 * ease;
    if (m.camera_mode === 2) { camz = 8.2; camy = 3.2; }
    if (m.camera_mode === 1) { camx = 5; camz = 8; camy = 2; }
    if (m.hit_stop > 0) { camx += (A.rand() % 100 - 50) * 0.0015; camy += (A.rand() % 100 - 50) * 0.001; }
    R3.begin({ x: camx + cx * 0.15, y: camy, z: camz, yaw: Math.atan2(-(camx + cx * 0.15), -camz), pitch: Math.atan2(1.25 - camy, camz), fov: 1.07 },
        { top: [12, 13, 26], bottom: [46, 38, 44], fog: [22, 20, 30], fogNear: 16, fogFar: 62, ambient: 0.66 });
    R3.floor(-24, -24, 24, 24, 0, [52, 50, 56], [41, 40, 46], 2);
    const feel = cfg.feel || {};
    /* the crowd: four rising tiers, a few standing, a few signs, the odd camera flash */
    if (cfg.crowd) for (let r = 0; r < 4; r++) {
        const yy = 0.72 + r * 0.6, zz = -7.2 - r * 0.85;   /* the crowd sits on the far side of the ring, not between the camera and it */
        for (let x = -10; x <= 10; x += 1.2) {
            R3.box(x, yy - 0.55, zz, 0.7, 0.8, 0.5, [31 + r * 9, 29 + r * 8, 43 + r * 9]);
            const tall = ((x * 7 + r * 13) % 4 === 0) ? 0.08 : 0;
            R3.sphere(x, yy + 0.24 + tall, zz, 0.21, [128 + r * 14, 104 + r * 11, 92 + r * 9], 3, 6);
            if (feel.signs !== false && ((x * 3 + r * 5) % 11 === 0)) R3.box(x, yy + 0.52, zz + 0.18, 0.55, 0.32, 0.03, (r & 1) ? [188, 62, 62] : [216, 206, 186]);
            if (feel.lights !== false && ((x * 5 + r * 3) % 17 === 0) && m.hit_stop <= 0) {
                /* a camera flash: a hot core with a soft halo, so the crowd twinkles in the dark */
                const fl = 0.55 + 0.45 * Math.sin(st.t * 7 + x * 1.7 + r);
                R3.box(x, yy + 0.3, zz + 0.2, 0.07, 0.07, 0.07, [255, 252, 226]);
                R3.tri([x - .3, yy + .6, zz + .21], [x + .3, yy + .6, zz + .21], [x, yy, zz + .21], [255, 250, 220], null, null, null, .10 + .12 * fl);
                R3.tri([x + .3, yy + .6, zz + .21], [x + .3, yy, zz + .21], [x, yy, zz + .21], [255, 250, 220], null, null, null, .10 + .12 * fl);
            }
        }
    }
    /* painted crowd billboards in front of the tiers: drawn people, shirts, raised arms, signs and camera flashes.
       The tier boxes behind them still give the crowd depth; the billboards give it detail the polygons cannot. */
    if (tex && cfg.crowd) for (const [zz, yy, hh, tt, li] of [[-6.95, 0.6, 1.75, tex.crowd, .82], [-8.3, 1.05, 2.1, tex.crowd2, .62]]) {
        for (const cx of [-6.6, 0, 6.6]) R3.texQuad([cx - 3.3, yy + hh, zz], [cx + 3.3, yy + hh, zz], [cx + 3.3, yy, zz], [cx - 3.3, yy, zz], tt, null, { light: li });
    }
    /* air: a thin haze band over the barricade and a glow off the video wall, so the house reads as a lit room */
    R3.tri([-14, 0.2, -6.4], [14, 0.2, -6.4], [14, 2.6, -6.4], [120, 120, 150], null, null, null, .055);
    R3.tri([-14, 2.6, -6.4], [14, 2.6, -6.4], [-14, 0.2, -6.4], [120, 120, 150], null, null, null, .055);
    /* the stage behind the crowd: ramp, posts and the big screen */
    R3.box(0, 3.1, -12.1, 14, 5.2, 0.5, [19, 21, 33]);
    if (cfg.logo) {
        R3.box(0, 4.5, -11.78, 7.6, 2.4, 0.1, [186, 132, 38]);
        R3.box(0, 4.52, -11.7, 6.8, 1.7, 0.04, [30, 22, 16]);
        if (tex) {
            R3.texQuad([-3.38, 5.3, -11.67], [3.38, 5.3, -11.67], [3.38, 3.72, -11.67], [-3.38, 3.72, -11.67], tex.tron, null, { light: 1 });
            /* the screen throws light: three nested haloes, so the bloom fades out instead of ending in a line */
            const gl = 0.045 + 0.02 * Math.sin(st.t * 2.2);
            for (const [gx, gy, a] of [[3.9, 0.7, gl], [5.2, 1.1, gl * 0.45]]) {
                const x0 = -3.38 - gx, x1 = 3.38 + gx, y0 = 3.72 - gy, y1 = 5.3 + gy;
                R3.tri([x0, y1, -11.6], [x1, y1, -11.6], [x1, y0, -11.6], [255, 214, 120], null, null, null, a);
                R3.tri([x0, y0, -11.6], [x1, y0, -11.6], [x0, y1, -11.6], [255, 214, 120], null, null, null, a);
            }
        }
        else for (let i = 0; i < 3; i++) R3.box(0, 4.95 + i * 0.32, -11.66, 5.6 - i * 0.4, 0.16, 0.02, i === 1 ? [40, 30, 20] : [200, 150, 50]);
    }
    if (feel.rig !== false) {
        R3.box(0, 6.4, -8.6, 15, 0.22, 0.3, [26, 28, 40]);
        for (const lx of [-4.6, -1.6, 1.6, 4.6]) R3.prism(lx, 5.9, -8.6, 0.34, 0.5, 8, [42, 44, 56], 0.22);
    }
    if (feel.ramp !== false) {
        R3.box(0, 0, -7.4, 4.2, 0.1, 5.2, [36, 34, 42]);
        R3.box(-2.25, 0, -7.4, 0.16, 1.0, 5.2, [22, 24, 34]);
        R3.box(2.25, 0, -7.4, 0.16, 1.0, 5.2, [22, 24, 34]);
    }
    /* the ring: a painted canvas on a cloth skirt, spiral ropes and padded corners, the way an AKI ring is dressed */
    R3.box(0, 0, 0, 11.2, 0.44, 11.2, col.apron);
    R3.box(0, 0.44, 0, 9.7, 0.16, 9.7, col.mat);
    if (tex) {
        R3.texQuad([-5.6, 0.44, 5.6], [5.6, 0.44, 5.6], [5.6, 0, 5.6], [-5.6, 0, 5.6], tex.apron, null, { light: .96 });      /* hard-cam skirt */
        R3.texQuad([5.6, 0.44, -5.6], [-5.6, 0.44, -5.6], [-5.6, 0, -5.6], [5.6, 0, -5.6], tex.apron, null, { light: .7 });
        R3.texQuad([5.6, 0.44, 5.6], [5.6, 0.44, -5.6], [5.6, 0, -5.6], [5.6, 0, 5.6], tex.apron, null, { light: .84 });
        R3.texQuad([-5.6, 0.44, -5.6], [-5.6, 0.44, 5.6], [-5.6, 0, 5.6], [-5.6, 0, -5.6], tex.apron, null, { light: .78 });
        /* an LED strip around the skirt, chasing the show colours: the one thing every arena since 1999 has */
        const LED = [[255, 64, 64], [255, 170, 64], [255, 233, 120], [96, 202, 255], [186, 122, 255]];
        const phase = Math.floor(st.t * 9);
        for (const [ax, az, dirX, off] of [[0, 5.62, 1, 0], [0, -5.62, 1, 2], [5.62, 0, 0, 4], [-5.62, 0, 0, 1]]) {
            for (let i = -2; i <= 2; i++) {
                const c = LED[((i + 2 + phase + off) % LED.length + LED.length) % LED.length];
                const x = ax + (dirX ? i * 2.1 : 0), z = az + (dirX ? 0 : i * 2.1);
                R3.box(x, 0.20, z, dirX ? 1.82 : 0.05, 0.075, dirX ? 0.05 : 1.82, c);
            }
        }
        /* the canvas itself, logo and wear included, laid on the mat box */
        R3.texQuad([-4.85, 0.601, -4.85], [4.85, 0.601, -4.85], [4.85, 0.601, 4.85], [-4.85, 0.601, 4.85], tex.mat, null, { light: .78 });
    } else {
        for (let i = 0; i < 9; i++) R3.box(-4.4 + i * 1.1, 0.62, 0, 0.05, 0.012, 9.2, i % 2 ? [226, 222, 212] : [176, 38, 42]);
        if (feel.matLogo !== false) {
            R3.prism(0, 0.61, 0, 1.5, 0.012, 20, [152, 120, 44]);
            R3.prism(0, 0.62, 0, 1.05, 0.012, 20, col.mat);
        }
    }
    for (const sx of [-4.95, 4.95]) for (const sz of [-4.95, 4.95]) {
        R3.box(sx, 0.44, sz, 0.34, 2.8, 0.34, col.ring);
        R3.box(sx, 0.44, sz, 0.5, 0.22, 0.5, col.apron);
        if (tex && R3.texBox) { R3.texBox(sx, 0.72, sz, 0.52, 0.5, 0.52, tex.pad, { uMetres: .52, vMetres: .5 }); R3.texBox(sx, 1.32, sz, 0.52, 0.5, 0.52, tex.pad, { uMetres: .52, vMetres: .5 }); }
        else { R3.box(sx, 0.72, sz, 0.52, 0.5, 0.52, col.rope); R3.box(sx, 1.32, sz, 0.52, 0.5, 0.52, col.rope); }
    }
    for (let k = 0; k < 3; k++) {
        const yy = 0.94 + k * 0.5, rc = col.rope;
        for (const [rx, rz, sideways] of [[0, -5, 1], [0, 5, 1], [-5, 0, 0], [5, 0, 0]]) for (let s = -1; s <= 1; s++) {
            /* ropes breathe and ring when the ring is hit, the way a real ring carries a bump */
            const sway = Math.sin(st.t * 1.4 + k * 1.1 + (sideways ? 0 : 1.1)) * 0.006 + (m.shake | 0) * 0.002 * Math.sin(st.t * 7);
            const sag = (s === 0 ? 0.018 : 0) + sway, cx = sideways ? s * 3.28 : rx, cz = sideways ? rz : s * 3.28;
            const sx2 = sideways ? 3.3 : 0.075, sz2 = sideways ? 0.075 : 3.3;
            R3.box(cx, yy - sag, cz, sx2, 0.075, sz2, rc);
            /* a lit strip along the top of each rope and a shadow under it: a clean ring rope, not a dashed tube */
            R3.box(cx, yy - sag + 0.062, cz, sx2 * .96, 0.014, sz2 * .96, [Math.min(255, rc[0] * 1.5 + 40), Math.min(255, rc[1] * 1.5 + 40), Math.min(255, rc[2] * 1.5 + 40)]);
        }
    }
    /* the ring lights: a square truss over the canvas, four warm cones into the mat and the pools they throw */
    if (feel.rig !== false) {
        const LAMPS = [[-2.7, -2.7], [2.7, -2.7], [-2.7, 2.7], [2.7, 2.7]], LY = 6.05;
        for (const [lx, lz] of LAMPS) {
            R3.box(lx, LY, lz, 0.5, 0.16, 0.5, [252, 226, 150]);
            for (const rr of [2.05, 0.95]) {
                for (let i = 0; i < 8; i++) {
                    const a0 = i / 8 * Math.PI * 2, a1 = (i + 1) / 8 * Math.PI * 2;
                    R3.tri([lx, LY - 0.1, lz], [lx + Math.cos(a0) * rr, 0.64, lz + Math.sin(a0) * rr], [lx + Math.cos(a1) * rr, 0.64, lz + Math.sin(a1) * rr],
                        [255, 236, 186], null, null, null, rr > 1 ? .022 : .032);
                }
            }
            for (let i = 0; i < 10; i++) {
                const a0 = i / 10 * Math.PI * 2, a1 = (i + 1) / 10 * Math.PI * 2;
                R3.tri([lx, 0.607, lz], [lx + Math.cos(a0) * 1.95, 0.607, lz + Math.sin(a0) * 1.95], [lx + Math.cos(a1) * 1.95, 0.607, lz + Math.sin(a1) * 1.95],
                    [255, 238, 196], null, null, null, .026);
            }
        }
        R3.box(0, LY + 0.02, -2.7, 6.1, 0.09, 0.09, [34, 36, 50]);
        R3.box(0, LY + 0.02, 2.7, 6.1, 0.09, 0.09, [34, 36, 50]);
        R3.box(-2.7, LY + 0.02, 0, 0.09, 0.09, 6.1, [34, 36, 50]);
        R3.box(2.7, LY + 0.02, 0, 0.09, 0.09, 6.1, [34, 36, 50]);
    }
    /* every post casts a soft shadow on the canvas, which is what makes the mat read as a surface */
    for (const sx of [-4.95, 4.95]) for (const sz of [-4.95, 4.95]) R3.shadow(sx, 0.605, sz, 0.55, 0.30);
    /* the entrance ramp is lit from below: a pulsing gold edge on both sides */
    if (feel.ramp !== false) {
        const pulse = 0.55 + 0.45 * Math.sin(st.t * 1.8);
        const gc = [Math.round(150 + 90 * pulse), Math.round(110 + 80 * pulse), Math.round(40 + 40 * pulse)];
        R3.box(-2.26, 0.02, -7.4, 0.05, 0.05, 5.2, gc);
        R3.box(2.26, 0.02, -7.4, 0.05, 0.05, 5.2, gc);
    }
    /* ring steps, the commentary table with its monitors, the barricades */
    R3.box(6.6, 0, 0, 1.5, 0.7, 2.3, [42, 44, 54]);
    R3.box(6.6, 0.7, 0, 1.1, 0.2, 1.9, [54, 56, 68]);
    R3.box(-7.0, 0, 2.6, 2.9, 0.78, 1.2, [28, 30, 42]);
    R3.box(-7.0, 0.78, 2.6, 2.9, 0.08, 1.3, [88, 60, 38]);
    R3.box(-7.6, 0.86, 2.6, 0.5, 0.34, 0.06, [40, 90, 110]);
    R3.box(-6.4, 0.86, 2.6, 0.5, 0.34, 0.06, [40, 90, 110]);
    if (feel.barricades !== false) for (const [bx, bz, rot] of [[0, -6.6, 0], [0, 6.6, 0], [-6.6, 0, 1], [6.6, 0, 1]]) {
        for (let i = -3; i <= 3; i++) R3.box(bx + (rot ? 0 : i * 1.5), 0, bz + (rot ? i * 1.5 : 0), rot ? 0.08 : 1.3, 0.95, rot ? 1.3 : 0.08, [66, 66, 80]);
        R3.box(bx, 0.62, bz, rot ? 0.1 : 9.4, 0.1, rot ? 9.4 : 0.1, [116, 116, 136]);
    }
    /* pyro: four posts fire gold sparks when the bell rings, the way the show opens */
    if (m.pyro_t > 0) {
        const age = (170 - m.pyro_t) / 170, fade = Math.max(0, m.pyro_t / 170);
        for (const sx of [-4.95, 4.95]) for (const sz of [-4.95, 4.95]) {
            for (let i = 0; i < 7; i++) {
                const h = 0.6 + age * 3.4 + i * 0.22, sp = (i - 3) * 0.10;
                const x = sx + sp * age * 3, z = sz + sp * age * 2.2, y = 2.6 + h * (1 - age * 0.35);
                R3.tri([x - .07, y + .07, z], [x + .07, y + .07, z], [x, y - .09, z], [255, 214 + i * 4, 120], null, null, null, .55 * fade);
                R3.tri([x - .13, y + .13, z], [x + .13, y + .13, z], [x, y - .16, z], [255, 176, 70], null, null, null, .18 * fade);
            }
        }
    }
    /* confetti once it is over: the show ends in falling gold */
    if (m.over && m.win_t > 0 && m.win_t < 260) {
        for (let i = 0; i < 72; i++) {
            const seed = i * 7919, t = ((m.win_t + (seed % 60)) / 90) % 3.2;
            const x = ((seed % 17) - 8) * 0.9, y = 5.4 - t * 1.9, z = ((seed % 13) - 6) * 0.8;
            if (y < 0.7) continue;
            const c = i % 3 === 0 ? [255, 214, 96] : i % 3 === 1 ? [240, 240, 255] : [255, 128, 96];
            R3.box(x + Math.sin(st.t * 2 + i) * 0.5, y, z, 0.18, 0.05, 0.10, c);
        }
    }
    /* TLC props: chairs, tables and the ladder */
    if (m.props) for (const p of m.props) {
        if (p.kind === 'chair') {
            if (p.held >= 0) continue;
            R3.box(p.x, 0, p.z, 0.5, 0.06, 0.5, [148, 148, 158]);
            R3.box(p.x, 0.06, p.z, 0.07, 0.68, 0.07, [88, 88, 98]);
            R3.box(p.x + 0.21, 0.06, p.z, 0.06, 0.92, 0.06, [88, 88, 98]);
        } else if (p.kind === 'table') {
            if (p.broken) {
                R3.box(p.x - 0.4, 0, p.z, 1.6, 0.08, 0.5, [96, 70, 44], 0.3);
                R3.box(p.x + 0.5, 0, p.z + 0.2, 1.2, 0.08, 0.4, [96, 70, 44], -0.4);
            } else {
                R3.box(p.x, 0.55, p.z, 1.9, 0.1, 1.0, [104, 76, 48]);
                for (const [ox, oz] of [[-0.85, -0.4], [0.85, -0.4], [-0.85, 0.4], [0.85, 0.4]]) R3.box(p.x + ox, 0, p.z + oz, 0.1, 0.55, 0.1, [70, 72, 84]);
            }
        } else if (p.kind === 'ladder') {
            for (const ox of [-0.45, 0.45]) R3.box(p.x + ox, 0, p.z, 0.12, 3.1, 0.12, [128, 130, 146]);
            for (let k = 0; k < 7; k++) R3.box(p.x, 0.25 + k * 0.42, p.z, 0.95, 0.07, 0.07, [150, 152, 168]);
        }
    }
    if (m.type === 7 || m.arena === 2) for (let i = -5; i <= 5; i++) {
        R3.box(i, 1.8, -5.06, 0.025, 1.8, 0.025, [95, 95, 105]); R3.box(i, 1.8, 5.06, 0.025, 1.8, 0.025, [95, 95, 105]);
        R3.box(-5.06, 1.8, i, 0.025, 1.8, 0.025, [95, 95, 105]); R3.box(5.06, 1.8, i, 0.025, 1.8, 0.025, [95, 95, 105]);
    }
    /* the referee: an AKI ref in a striped shirt, standing at the ropes with his hands at his sides */
    if (!st.ref && AN) {
        const rs = { skin: [206, 158, 118], hair: [44, 34, 26], hairStyle: 'short', shirt: [228, 228, 232], pants: [30, 30, 38], shoes: [24, 24, 28], height: .97, bulk: .98, eye: [60, 44, 34], outfit: 'shirt', sleeveLong: true };
        if (TX) rs.clothTex = TX.get('ref', 'shirt', () => TX.tights({ base: [232, 232, 236], trim: [24, 24, 30], pattern: 1, mark: 'REF' }));
        st.ref = AN.actor(rs, 7); st.ref.noIdle = true;
    }
    if (st.ref && AN) {
        const r = st.ref; r.x = 2.35; r.z = 1.5; r.y = 0.6; r.yaw = 2.4;
        r.update(1 / 60, { speed: 0, grounded: true, yaw: 2.4 });
        AN.draw(R3, r, { lod: 0 });
    }
    const key = m.roster.map(c => [c.skin, c.hair, c.hairc, c.top, c.pants, c.boots, c.height, c.build, c.pattern, c.paint, c.beard, c.eyes].join('.')).join('|');
    if (key !== st.actorKey) { st.actors = m.roster.map((c, i) => AN.actor(A.style(c), 80 + i)); st.actorKey = key; }
    const order = m.f.map((f, i) => i).sort((a, b) => m.f[b].z - m.f[a].z);
    for (const i of order) {
        const f = m.f[i], a = st.actors[i];
        if (!a) continue;
        const down = isDown(f);
        R3.shadow(f.x, 0.0, f.z, down ? 0.72 : 0.55, down ? 0.42 : 0.3);
        a.x = f.x; a.z = f.z; a.y = 0.58; a.yaw = f.yaw; a.look = { x: 0, y: 1.4, z: 0 };
        const moving = f.state === A.FS.WALK || f.state === A.FS.RUN;
        a.update(1 / 60, { speed: moving ? (f.state === A.FS.RUN ? 2.4 : 1.2) : 0, grounded: true, yaw: f.yaw });
        if (f.state !== f.__animState) {
            f.__animState = f.state;
            let clip = '';
            if (f.state === A.FS.STRIKE) clip = (A.move(f.move) || {}).part === 'leg' ? 'kick' : 'punch';
            else if (f.state === A.FS.GRAPPLE) clip = 'grab_thief';
            else if (f.state === A.FS.HIT) clip = 'hurt';
            else if (f.state === A.FS.TAUNT || f.state === A.FS.WIN) clip = 'shout';
            if (clip) { try { a.play(clip, { fade: 0.06 }); } catch (e) { } }
        }
        if (down) { a.pose.lean = 1.38; a.pose.y = -0.3; a.pose.aLp = 0.5; a.pose.aRp = 0.5; }
        else if (f.state === A.FS.HELD) { a.pose.lean = -0.25; }
        else if (f.state === A.FS.SUBHELD) { a.pose.lean = -0.5; a.pose.aLp = 1.2; a.pose.aRp = 1.2; }
        else if (f.state === A.FS.SUB) { a.pose.lean = 0.35; a.pose.aLp = 1.1; a.pose.aRp = 1.1; }
        else if (f.state === A.FS.CORNERED) { a.pose.lean = -0.35; }
        /* damage shows: a cut head, a favouring leg, a chair in hand */
        if ((f.bleed | 0) > 0) R3.box(f.x, 1.35, f.z, 0.24, 0.1 + Math.min(0.25, f.bleed / 400), 0.2, [150, 24, 28]);
        if (f.limb[A.PART.LEG] > 60 && !down) a.pose.lRk = 0.28;
        if (f.chair) R3.box(f.x + Math.sin(f.yaw) * 0.45, 0.95, f.z - Math.cos(f.yaw) * 0.45, 0.12, 0.62, 0.42, [140, 140, 152], f.yaw);
        AN.draw(R3, a, { lod: 0 });
    }
    R3.end(g);
    st.boxes = [];
    if (cfg.lights) for (const lx of [58, 160, 262]) {
        g.fillStyle = 'rgba(255,244,200,.07)'; g.beginPath(); g.moveTo(lx, 0); g.lineTo(lx - 72, 174); g.lineTo(lx + 72, 174); g.closePath(); g.fill();
    }
    return st;
}

A.drawScene = scene;

A.hud = (g, m) => {
    g.save();
    g.fillStyle = 'rgba(5,6,12,.86)'; g.fillRect(0, 0, 320, 44);
    for (let i = 0; i < m.n && i < 2; i++) {
        const f = m.f[i], bx = i ? 178 : 8, pw = 20, x = bx + pw, w = 134 - pw;
        const n = (m.roster[i] && m.roster[i].name) || ('WRESTLER ' + (i + 1));
        /* a painted portrait beside the bars, the way an AKI HUD shows who you picked */
        if (m.roster[i] && A.portrait) {
            g.fillStyle = i ? 'rgba(30,58,82,.95)' : 'rgba(58,42,18,.95)'; g.fillRect(bx, 5, pw - 2, 38);
            A.portrait(g, m.roster[i], bx + (pw - 2) / 2, 26, .3);
        }
        g.fillStyle = i ? '#9fe8ff' : '#ffd84a'; g.font = 'bold 8px monospace'; g.textAlign = 'left';
        g.fillText(n.toUpperCase().slice(0, 12), x, 9);
        /* health, spirit, stamina */
        g.fillStyle = '#321820'; g.fillRect(x, 12, w, 7);
        g.fillStyle = f.hp > f.max_hp * 0.35 ? '#4ade80' : '#f87171'; g.fillRect(x, 12, w * Math.max(0, f.hp) / f.max_hp, 7);
        g.strokeStyle = '#0a0b12'; g.strokeRect(x, 12, w, 7);
        g.fillStyle = '#1e2a48'; g.fillRect(x, 21, w, 4);
        g.fillStyle = f.spirit >= 100 ? '#ffd84a' : '#7dd3fc'; g.fillRect(x, 21, w * Math.min(1, f.spirit / 100), 4);
        g.fillStyle = '#16281c'; g.fillRect(x, 27, w, 3);
        g.fillStyle = f.stamina > 35 ? '#86efac' : '#fca5a5'; g.fillRect(x, 27, w * Math.min(1, f.stamina / 100), 3);
        for (let p = 0; p < 4; p++) {
            g.fillStyle = ['#f87171', '#fbbf24', '#60a5fa', '#a78bfa'][p];
            g.fillRect(x + p * 34, 33, 28 * Math.min(1, f.limb[p] / 100), 3);
        }
        /* what is ready right now */
        const w2 = m.roster[i] || {}, fin = A.move(w2.fin64 != null ? w2.fin64 : 18) || {}, slot = (W && W.pcSlots) ? W.pcSlots(w2) : [];
        const sig = A.move(slot[15]);
        if (f.spirit >= 100) { g.fillStyle = m.frames & 16 ? '#ffd84a' : '#fff2b0'; g.font = 'bold 7px monospace'; g.fillText(String(fin.name || 'FINISHER').toUpperCase().slice(0, 14), x, 43); }
        else if (f.spirit >= 60 && sig) { g.fillStyle = '#9fe8ff'; g.font = 'bold 7px monospace'; g.fillText('SIGNATURE: ' + String(sig.name).toUpperCase().slice(0, 11), x, 43); }
        if (f.chair) { g.fillStyle = '#d8d8e8'; g.font = 'bold 7px monospace'; g.textAlign = i ? 'right' : 'left'; g.fillText('CHAIR', i ? x + w : x, 43); }
    }
    for (let i = 2; i < m.n; i++) {
        const f = m.f[i], x = 8 + (i - 2) * 100, n = (m.roster[i] && m.roster[i].name) || ('CPU ' + i);
        g.fillStyle = '#cfd8ff'; g.font = '7px monospace'; g.fillText(n.toUpperCase().slice(0, 12), x, 46);
        g.fillStyle = '#321820'; g.fillRect(x, 49, 82, 5);
        g.fillStyle = '#f87171'; g.fillRect(x, 49, 82 * Math.max(0, f.hp) / f.max_hp, 5);
    }
    g.textAlign = 'center';
    if (m.noLimit) { g.fillStyle = '#ffd84a'; g.font = 'bold 9px monospace'; g.fillText('NO TIME LIMIT', 160, 12); }
    else {
        const sec = Math.max(0, m.timer) / 60, mm = sec / 60 | 0, ss = sec % 60 | 0;
        g.fillStyle = '#fff'; g.font = 'bold 10px monospace';
        g.fillText(mm + ':' + String(ss).padStart(2, '0'), 160, 12);
    }
    g.fillStyle = '#ffd84a'; g.font = '7px monospace'; g.fillText(String(m.custom ? m.custom.name : A.matchName(m.type)).toUpperCase(), 160, 25);
    if ((m.rules & 2) && ringOutOk(m)) {
        for (let i = 0; i < m.n; i++) {
            const f = m.f[i];
            if (f.out_t > 0 && outsideRing(f)) {
                g.fillStyle = '#ff7a7a'; g.font = 'bold 10px monospace'; g.textAlign = 'center';
                g.fillText(String(Math.min(10, Math.max(1, Math.ceil((600 - f.out_t) / 60)))), 160, 46);
                g.fillStyle = '#ffd84a'; g.font = '7px monospace'; g.fillText('COUNT OUT', 160, 56);
                break;
            }
        }
    }
    if (m.msg_t > 0) {
        g.fillStyle = m.msg_t & 8 ? '#ffe58a' : '#ff9a8a'; g.font = 'bold 9px monospace';
        g.fillText(m.msg, 160, 62);
    }
    if (m.pinner >= 0) {
        g.fillStyle = '#fff'; g.font = 'bold 22px monospace';
        g.fillText(String(m.pin_count + 1), 160, 92);
        g.fillStyle = '#ffd84a'; g.font = 'bold 8px monospace';
        g.fillText('MASH Z + X TO KICK OUT', 160, 150);
    }
    g.fillStyle = 'rgba(5,6,12,.82)'; g.fillRect(0, 222, 320, 18);
    g.fillStyle = '#cfd8ff'; g.font = '7px monospace'; g.textAlign = 'left';
    g.fillText('Z STRIKE  X GRAPPLE  C REVERSE  V TAUNT  Q PIN  E CLIMB  G CHAIR  SHIFT RUN', 6, 233);
    if (m.state === 0) {
        g.fillStyle = 'rgba(4,5,10,.7)'; g.fillRect(0, 90, 320, 40);
        g.fillStyle = '#ffd84a'; g.font = 'bold 15px monospace'; g.textAlign = 'center';
        g.fillText('GET READY', 160, 108);
        g.fillStyle = '#fff'; g.font = '9px monospace'; g.fillText('THE BELL IS COMING', 160, 122);
    }
    g.restore();
};

/* Draw the match plus HUD. opts.st keeps the 3D actor state between frames. */
A.draw = (g, m, opts) => {
    opts = opts || {};
    opts.st = scene(g, m, opts.st);
    A.hud(g, m);
    if (m.storyLabel) { g.fillStyle = 'rgba(5,6,12,.82)'; g.fillRect(0, 208, 320, 14); A.txt(g, m.storyLabel, 160, 218, 7, '#ffd84a', 'center', 1); }
    if (m.state === 2 || m.over) {
        g.save();
        g.fillStyle = 'rgba(4,5,10,.86)'; g.fillRect(0, 78, 320, 92);
        const won = m.winner === 0;
        g.fillStyle = won ? '#7CFF9B' : m.winner < 0 ? '#ffd84a' : '#FF7A7A';
        g.font = 'bold 18px monospace'; g.textAlign = 'center';
        g.fillText(won ? 'YOU WIN' : m.winner < 0 ? 'DRAW' : 'YOU LOSE', 160, 108);
        g.fillStyle = '#ffd84a'; g.font = 'bold 9px monospace';
        g.fillText(m.winner >= 0 ? ((m.roster[m.winner] && m.roster[m.winner].name) || '').toUpperCase() + ' WINS' : 'TIME LIMIT', 160, 126);
        g.fillStyle = '#cfd8ff'; g.font = '7px monospace';
        g.fillText(m.storyLabel ? 'Z CONTINUE STORY   X MENU' : 'Z REMATCH   X CHOOSE WRESTLERS', 160, 148);
        g.restore();
    }
    return opts.st;
};

/* ---------------------------------------------------------------- story mode + create-a-wrestler */
A.story = P => {
    P = P || {};
    P.wrestle = P.wrestle || {};
    if (!P.wrestle.story || !Array.isArray(P.wrestle.story.chapters)) P.wrestle.story = (W && W.STORY_DEFAULT) ? W.STORY_DEFAULT() : { title: 'The First Bell', intro: '', ending: '', chapters: [] };
    const s = P.wrestle.story;
    s.chapters = (s.chapters || []).filter(c => c && c.title);
    return s;
};
A.storyText = (text, player, opponent) => String(text || '').replace(/\{player\}/g, player || 'you').replace(/\{opponent\}/g, opponent || 'your rival');
A.cawNew = () => ({ name: 'ROOKIE', sex: 0, skin: 2, hair: 1, hairc: 1, eyes: 1, beard: 0, top: 0, pants: 0, boots: 0,
    height: 1, build: 1, power: 70, speed: 70, tough: 70, tech: 70, gain: 70, fin64: 18, moveset: 0, preset: 0, ai: 0, games: { wrestling: true, skate: false } });
A.cawSets = [
    [0, 2, 6, 7, 8, 9, 11, 13, 16, 18, 4, 22],
    [1, 2, 8, 12, 6, 7, 11, 15, 17, 18, 23, 22],
    [0, 2, 9, 10, 6, 7, 11, 13, 16, 18, 4, 22],
    [0, 3, 8, 12, 6, 9, 11, 15, 17, 18, 4, 22],
    [0, 2, 9, 10, 7, 6, 11, 14, 16, 18, 5, 22]
];
A.cawFields = [
    ['name', 'NAME', null], ['sex', 'BODY', 1], ['skin', 'SKIN', 7], ['hair', 'HAIR', 7], ['hairc', 'HAIR COLOUR', 7],
    ['eyes', 'EYES', 3], ['beard', 'BEARD', 3], ['top', 'TOP', 9], ['pants', 'PANTS', 9], ['boots', 'BOOTS', 9],
    ['height', 'HEIGHT', 0], ['build', 'BUILD', 0], ['power', 'POWER', 200], ['speed', 'SPEED', 200], ['tough', 'TOUGHNESS', 200],
    ['tech', 'TECHNIQUE', 200], ['gain', 'MOMENTUM', 200], ['moveset', 'MOVE SET', 4], ['fin64', 'FINISHER', 23], ['preset', 'THEME', 2], ['ai', 'AI STYLE', 4]
];
A.cawNames = ['ROOKIE', 'ACE', 'JAX', 'MARA', 'KADE', 'RHEA', 'SOL', 'NOVA', 'BRICK', 'SKYE'];
A.cawAdjust = (c, key, dir, fields, names, moves) => {
    if (key === 'name') { const i = Math.max(0, names.indexOf(c.name)); c.name = names[(i + (dir > 0 ? 1 : names.length - 1)) % names.length]; return c; }
    if (key === 'moveset') { c.moveset = ((+c.moveset || 0) + (dir > 0 ? 1 : 4)) % 5; c.n64moves = (A.cawSets[c.moveset] || A.cawSets[0]).slice(); return c; }
    if (key === 'fin64') { const list = (moves || []).filter(m => m.type === 'finish'); if (list.length) { const i = Math.max(0, list.findIndex(m => m.id === (+c.fin64))); c.fin64 = list[(i + (dir > 0 ? 1 : list.length - 1)) % list.length].id; } return c; }
    if (key === 'height') { c.height = Math.round(Math.max(0.8, Math.min(1.3, (+c.height || 1) + dir * 0.05)) * 100) / 100; return c; }
    if (key === 'build') { c.build = Math.round(Math.max(0.7, Math.min(1.4, (+c.build || 1) + dir * 0.05)) * 100) / 100; return c; }
    if (key === 'sex') c.sex = (+c.sex ? 0 : 1);
    else if (key === 'ai') c.ai = ((+c.ai || 0) + (dir > 0 ? 1 : 4)) % 5;
    else if (key === 'skill') { /* unused */ }
    else {
        const f = (fields || []).find(x => x[0] === key), max = f ? f[2] : 9;
        if (max != null) c[key] = Math.max(0, Math.min(max, (+c[key] || 0) + (key === 'power' || key === 'speed' || key === 'tough' || key === 'tech' || key === 'gain' ? dir * 5 : dir)));
    }
    return c;
};
A.saveCAW = (P, c) => {
    const cp = JSON.parse(JSON.stringify(c));
    cp.name = String(cp.name || 'ROOKIE').slice(0, 15);
    P.cast = Array.isArray(P.cast) ? P.cast : [];
    P.cast = P.cast.filter(x => (x.name || '') !== cp.name);
    P.cast.unshift(cp);
    P.wrestle = P.wrestle || {};
    P.wrestle.caw = cp;
    try { if (typeof localStorage !== 'undefined') localStorage.setItem('nr_wrestling_caw', JSON.stringify(cp)); } catch (e) { }
    return cp;
};
A.loadCAW = P => {
    try {
        if (typeof localStorage === 'undefined') return null;
        const c = JSON.parse(localStorage.getItem('nr_wrestling_caw') || 'null');
        if (c && c.name) { P.cast = Array.isArray(P.cast) ? P.cast : []; if (!P.cast.some(x => x.name === c.name)) P.cast.unshift(c); return c; }
    } catch (e) { }
    return null;
};

A.bg = g => {
    g.fillStyle = '#080a12'; g.fillRect(0, 0, 320, 240);
    for (let y = 0; y < 120; y++) { const t = y / 120, c = [10 + t * 18, 9 + t * 12, 20 + t * 16]; g.fillStyle = 'rgb(' + (c[0] | 0) + ',' + (c[1] | 0) + ',' + (c[2] | 0) + ')'; g.fillRect(0, y * 2, 320, 2); }
};
A.txt = (g, t, x, y, size, color, align, bold) => { g.font = (bold ? 'bold ' : '') + (size || 8) + 'px monospace'; g.fillStyle = color || '#fff'; g.textAlign = align || 'left'; g.fillText(String(t == null ? '' : t), x, y); };
A.wrap = (t, n) => { const out = [], w = String(t || '').split(/\s+/); let l = ''; for (const x of w) { if (l && (l + ' ' + x).length > n) { out.push(l); l = x; } else l = l ? l + ' ' + x : x; } if (l) out.push(l); return out; };
A.portrait = (g, c, x, y, s) => {
    const st = A.style(c), sk = 'rgb(' + st.skin.join(',') + ')', hr = 'rgb(' + st.hair.join(',') + ')', sh = 'rgb(' + st.shirt.join(',') + ')', pt = 'rgb(' + st.pants.join(',') + ')', bt = 'rgb(' + st.shoes.join(',') + ')';
    const eye = 'rgb(' + st.eye.join(',') + ')', heel = !!c.heel, paint = c.paint | 0;
    s = s || 1; g.save(); g.translate(x, y); g.scale(s, s);
    g.fillStyle = pt; g.fillRect(-13, 22, 9, 35); g.fillRect(4, 22, 9, 35);
    if ((c.pants | 0) % 3 === 1) { g.fillStyle = bt; g.fillRect(-13, 34, 9, 3); g.fillRect(4, 34, 9, 3); }   /* a stripe down the tights */
    g.fillStyle = bt; g.fillRect(-14, 54, 11, 8); g.fillRect(3, 54, 11, 8);
    g.fillStyle = sh; g.fillRect(-15, -2, 30, 27);
    if ((c.pattern | 0) === 1) { g.fillStyle = bt; g.fillRect(-9, -2, 4, 27); g.fillRect(2, -2, 4, 27); }     /* the trunks pattern carries into the portrait */
    g.fillStyle = sk; g.fillRect(-19, 0, 5, 23); g.fillRect(14, 0, 5, 23);
    g.beginPath(); g.arc(0, -17, 12, 0, Math.PI * 2); g.fill();
    g.fillStyle = hr; g.beginPath(); g.arc(0, -21, 12.5, Math.PI, 0); g.fill();
    if ((c.hair | 0) === 4) { g.fillStyle = sk; g.fillRect(-12, -29, 24, 10); }
    /* eyes with an iris, brows that slant for a heel, a mouth, facial hair and paint */
    g.fillStyle = '#f2eee6'; g.fillRect(-7, -19, 5, 3); g.fillRect(2, -19, 5, 3);
    g.fillStyle = eye; g.fillRect(-6, -19, 3, 3); g.fillRect(3, -19, 3, 3);
    g.fillStyle = '#100c0e'; g.fillRect(-5, -18, 1, 2); g.fillRect(4, -18, 1, 2);
    g.fillStyle = hr; g.fillRect(heel ? -8 : -8, heel ? -23 : -24, heel ? 7 : 6, 2); g.fillRect(heel ? 1 : 2, heel ? -24 : -24, heel ? 7 : 6, 2);
    g.fillStyle = '#7a3a38'; g.fillRect(-4, -9, 8, 1);
    if ((c.beard | 0) >= 1) { g.fillStyle = 'rgba(0,0,0,.45)'; g.fillRect(-9, -12, 18, 5); }
    if (paint === 1) { g.fillStyle = '#c8282c'; g.fillRect(-11, -13, 3, 7); g.fillRect(8, -13, 3, 7); }
    if (paint === 2) { g.fillStyle = 'rgba(20,20,32,.8)'; g.fillRect(-10, -21, 20, 5); }
    g.restore();
};
A.drawMain = (g, P, st) => {
    A.bg(g);
    A.txt(g, (((P.meta && P.meta.title) || 'NOTAREAL WRESTLING')).toUpperCase().slice(0, 28), 160, 34, 17, '#ffd84a', 'center', 1);
    A.txt(g, 'AKI-STYLE 3D WRESTLING', 160, 49, 8, '#9fe8ff', 'center', 1);
    const opts = ['STORY MODE', 'EXHIBITION', 'CREATE A WRESTLER'];
    opts.forEach((o, i) => {
        const y = 82 + i * 30, on = st.mainSel === i;
        g.fillStyle = on ? '#3a2c12' : '#121522'; g.fillRect(54, y, 212, 24);
        g.strokeStyle = on ? '#ffd84a' : '#2a2e44'; g.lineWidth = on ? 2 : 1; g.strokeRect(54, y, 212, 24);
        A.txt(g, (on ? '▶ ' : '  ') + o, 68, y + 16, i === 0 ? 10 : 9, on ? '#ffd84a' : '#d8deea', 'left', 1);
    });
    const story = A.story(P);
    A.txt(g, 'THE STORY: ' + String(story.title || 'The First Bell').toUpperCase().slice(0, 30), 160, 178, 8, '#9fe8ff', 'center');
    A.txt(g, (story.chapters || []).length + ' CHAPTERS  ·  YOUR CAW IS SAVED IN THIS BROWSER', 160, 190, 7, '#8d96aa', 'center');
    A.txt(g, 'UP / DOWN CHOOSE   Z CONFIRM', 160, 225, 8, '#9fe8ff', 'center');
};
A.drawStoryCard = (g, P, st, chapter, opponent) => {
    A.bg(g);
    A.txt(g, 'STORY MODE  ·  CHAPTER ' + (st.storyChapter + 1) + ' OF ' + (A.story(P).chapters || []).length, 160, 26, 9, '#ffd84a', 'center', 1);
    A.txt(g, String(chapter.title || '').toUpperCase().slice(0, 34), 160, 44, 13, '#fff', 'center', 1);
    A.txt(g, String(chapter.venue || '').toUpperCase().slice(0, 52), 160, 58, 7, '#9fe8ff', 'center');
    g.fillStyle = 'rgba(5,8,21,.92)'; g.fillRect(18, 70, 284, 108); g.strokeStyle = '#4a5678'; g.strokeRect(18, 70, 284, 108);
    A.txt(g, chapter.objective ? 'YOUR JOB: ' + chapter.objective : '', 28, 86, 7, '#ffd84a');
    A.wrap(A.storyText(chapter.intro || chapter.text || '', st.playerName, opponent && opponent.name), 44).slice(0, 7).forEach((l, i) => A.txt(g, l, 28, 102 + i * 11, 8, '#e8edf8'));
    A.txt(g, 'OPPONENT: ' + String((opponent && opponent.name) || '?').toUpperCase(), 28, 194, 9, '#ff9a8a', 'left', 1);
    A.txt(g, A.matchName(chapter.stipulation | 0).toUpperCase(), 292, 194, 8, '#9fe8ff', 'right');
    A.txt(g, 'Z  START MATCH       X  BACK TO MENU', 160, 226, 8, '#9fe8ff', 'center');
};
A.drawStoryResult = (g, P, st) => {
    A.bg(g); const won = st.storyWon, ch = A.story(P).chapters[st.storyChapter] || {}, last = st.storyChapter >= A.story(P).chapters.length - 1;
    A.txt(g, won ? 'CHAPTER CLEARED' : 'CHAPTER FAILED', 160, 40, 16, won ? '#7CFF9B' : '#FF7A7A', 'center', 1);
    A.txt(g, String(ch.title || '').toUpperCase(), 160, 60, 9, '#ffd84a', 'center');
    g.fillStyle = 'rgba(5,8,21,.92)'; g.fillRect(22, 78, 276, 82); g.strokeStyle = '#4a5678'; g.strokeRect(22, 78, 276, 82);
    A.wrap(A.storyText(won ? (ch.win || 'The next chapter is waiting.') : (ch.loss || 'The chapter is not over yet.'), st.playerName, st.oppName), 42).slice(0, 5).forEach((l, i) => A.txt(g, l, 32, 96 + i * 12, 8, '#e8edf8'));
    A.txt(g, won ? (last ? 'THE STORY IS COMPLETE' : 'NEXT: CHAPTER ' + (st.storyChapter + 2)) : 'TRY THE CHAPTER AGAIN', 160, 182, 9, '#ffd84a', 'center', 1);
    A.txt(g, won ? (last ? 'Z  RETURN TO THE MENU' : 'Z  NEXT CHAPTER       X  MENU') : 'Z  RETRY       X  MENU', 160, 226, 8, '#9fe8ff', 'center');
};
A.drawStoryEnd = (g, P, st) => {
    A.bg(g); const s = A.story(P);
    A.txt(g, 'THE END', 160, 44, 20, '#ffd84a', 'center', 1);
    A.txt(g, String(s.title || '').toUpperCase(), 160, 64, 9, '#9fe8ff', 'center');
    g.fillStyle = 'rgba(5,8,21,.92)'; g.fillRect(22, 80, 276, 104); g.strokeStyle = '#4a5678'; g.strokeRect(22, 80, 276, 104);
    A.wrap(A.storyText(s.ending || 'Thanks for playing.', st.playerName, st.oppName), 42).slice(0, 8).forEach((l, i) => A.txt(g, l, 32, 98 + i * 11, 8, '#e8edf8'));
    A.txt(g, 'Z  RETURN TO THE MENU', 160, 226, 8, '#9fe8ff', 'center');
};
A.drawCAW = (g, P, st) => {
    const c = st.caw, fields = A.cawFields, sel = st.cawField | 0;
    A.bg(g); A.txt(g, 'CREATE A WRESTLER', 160, 22, 14, '#ffd84a', 'center', 1);
    A.txt(g, 'THE SAME TOOLS THE DEVELOPER KIT USES', 160, 35, 7, '#9fe8ff', 'center');
    g.fillStyle = 'rgba(5,8,21,.85)'; g.fillRect(10, 44, 112, 164); g.strokeStyle = '#4a5678'; g.strokeRect(10, 44, 112, 164);
    A.portrait(g, c, 66, 112, 1.2 * (c.height || 1));
    A.txt(g, String(c.name || 'ROOKIE'), 66, 184, 10, '#fff', 'center', 1);
    A.txt(g, 'PWR ' + c.power + '  SPD ' + c.speed, 66, 197, 7, '#cfd8ff', 'center');
    A.txt(g, 'TEC ' + c.tech + '  HRT ' + c.tough, 66, 207, 7, '#cfd8ff', 'center');
    fields.forEach((f, i) => {
        const y = 45 + i * 7.7; if (y > 208) return;
        const on = i === sel, key = f[0], val = key === 'fin64' ? ((A.move(+c.fin64) || {}).name || '?') : key === 'ai' ? ['BALANCED', 'STRIKER', 'GRAPPLER', 'HIGH FLYER', 'POWERHOUSE'][+c.ai || 0] : key === 'sex' ? ['MALE', 'FEMALE'][+c.sex || 0] : key === 'moveset' ? ['BALANCED', 'STRIKER', 'GRAPPLER', 'FLYER', 'POWERHOUSE'][+c.moveset || 0] : key === 'preset' ? ['ROCK', 'DARK', 'PUNK'][+c.preset || 0] : c[key];
        if (on) { g.fillStyle = 'rgba(240,207,114,.15)'; g.fillRect(126, y - 7, 184, 10); }
        A.txt(g, (on ? '▶ ' : '  ') + f[1], 130, y, 7, on ? '#ffd84a' : '#9aa4b8');
        A.txt(g, String(val).toUpperCase().slice(0, 13), 304, y, 7, on ? '#fff' : '#cfd8ff', 'right');
    });
    A.txt(g, st.cawNameEdit ? 'TYPE A NAME   ENTER DONE   BACKSPACE ERASE' : 'UP/DOWN FIELD  LEFT/RIGHT CHANGE  Z NEXT  Z ON NAME TO TYPE  V RANDOM  Y SAVE  X BACK', 160, 224, 6, '#9fe8ff', 'center');
};

A.menu = (g, P, st, keys) => {
    const list = A.roster(P), cfg = A.config(P);
    if (st.screen === 'main') return A.drawMain(g, P, st);
    if (st.screen === 'caw') return A.drawCAW(g, P, st);
    if (st.screen === 'storyEnd') return A.drawStoryEnd(g, P, st);
    if (st.screen === 'storyResult') return A.drawStoryResult(g, P, st);
    if (st.screen === 'storyCard') { const s = A.story(P), ch = s.chapters[st.storyChapter] || {}; return A.drawStoryCard(g, P, st, ch, list[(ch.opponent | 0) % Math.max(1, list.length)]); }
    g.fillStyle = '#080a12'; g.fillRect(0, 0, 320, 240);
    for (let y = 0; y < 120; y++) {
        const t = y / 120, c = [10 + t * 18, 9 + t * 12, 20 + t * 16];
        g.fillStyle = 'rgb(' + (c[0] | 0) + ',' + (c[1] | 0) + ',' + (c[2] | 0) + ')'; g.fillRect(0, y * 2, 320, 2);
    }
    g.textAlign = 'center'; g.fillStyle = '#ffd84a'; g.font = 'bold 17px monospace';
    g.fillText((((P.meta && P.meta.title) || 'NOTAREAL WRESTLING')).toUpperCase().slice(0, 28), 160, 30);
    g.fillStyle = '#9fe8ff'; g.font = 'bold 8px monospace'; g.fillText('AKI-STYLE 3D WRESTLING', 160, 45);
    if (st.stage < 2) {
        g.fillStyle = '#fff'; g.font = 'bold 10px monospace';
        g.fillText(st.stage === 0 ? 'CHOOSE YOUR WRESTLER' : 'CHOOSE YOUR OPPONENT', 160, 66);
        const per = 2, cols = Math.min(2, list.length), rows = Math.ceil(Math.min(4, list.length) / per);
        for (let i = 0; i < Math.min(4, list.length); i++) {
            const x = 34 + (i % per) * 132, y = 78 + ((i / per) | 0) * 64, on = st.sel === i;
            g.fillStyle = on ? '#3a2c12' : '#121522'; g.fillRect(x, y, 120, 56);
            g.strokeStyle = on ? '#ffd84a' : '#2a2e44'; g.lineWidth = on ? 2 : 1; g.strokeRect(x, y, 120, 56);
            const w = list[i] || {};
            g.fillStyle = on ? '#ffd84a' : '#fff'; g.font = 'bold 9px monospace'; g.textAlign = 'left';
            g.fillText(String(w.name || ('WRESTLER ' + (i + 1))).toUpperCase().slice(0, 15), x + 8, y + 14);
            const stats = [['PWR', w.power || 65, '#f87171'], ['SPD', w.speed || 65, '#4ade80'], ['TEC', w.tech || 65, '#60a5fa']];
            stats.forEach(([n, v, c], k) => {
                g.fillStyle = '#9aa4b8'; g.font = '7px monospace'; g.fillText(n, x + 8, y + 27 + k * 9);
                g.fillStyle = '#20243a'; g.fillRect(x + 32, y + 22 + k * 9, 76, 4);
                g.fillStyle = c; g.fillRect(x + 32, y + 22 + k * 9, 76 * Math.min(100, v) / 100, 4);
            });
            g.fillStyle = '#cfd8ff'; g.font = '7px monospace';
            g.fillText((w.heel ? 'HEEL' : 'FACE') + '  ' + ((W && W.finisherIndex && A.move(W.finisherIndex(w))) || {}).name, x + 8, y + 51);
        }
        g.textAlign = 'center'; g.fillStyle = '#9fe8ff'; g.font = '8px monospace';
        g.fillText('LEFT / RIGHT CHOOSE   Z CONFIRM   X BACK', 160, 224);
    } else {
        g.fillStyle = '#fff'; g.font = 'bold 10px monospace'; g.fillText('MATCH TYPE', 160, 66);
        const MT = A.matches(P);
        for (let i = 0; i < MT.length; i++) {
            const id = MT[i].id, y = 72 + i * 16, on = st.type === id;
            g.fillStyle = on ? '#3a2c12' : '#10131e'; g.fillRect(46, y, 228, 14);
            g.strokeStyle = on ? '#ffd84a' : '#24283c'; g.strokeRect(46, y, 228, 14);
            g.fillStyle = on ? '#ffd84a' : '#d8deea'; g.font = 'bold 8px monospace'; g.textAlign = 'left';
            g.fillText(String(MT[i].name || '').toUpperCase(), 54, y + 10);
            g.fillStyle = '#8d96aa'; g.font = '7px monospace'; g.textAlign = 'right';
            g.fillText(String(MT[i].hint || '').slice(0, 30), 268, y + 10);
        }
        g.textAlign = 'center'; g.fillStyle = '#9fe8ff'; g.font = '8px monospace';
        g.fillText('UP / DOWN CHOOSE   Z START MATCH   X BACK', 160, 228);
    }
    g.textAlign = 'left'; g.fillStyle = '#5d6880'; g.font = '7px monospace';
    g.fillText('NOTAREAL GAME STUDIO  ·  ' + (cfg.minutes + ' MIN') + (cfg.rules & 1 ? '  ·  ROPE BREAKS' : '') + (cfg.rules & 8 ? '  ·  LIMB DAMAGE' : ''), 8, 236);
};

A.play = (P, cv, keys) => {
    A.loadCAW(P);
    const story = A.story(P);
    const st = { screen: 'main', mainSel: 0, stage: 0, sel: 0, type: A.config(P).matchType, match: null, prev: {}, done: false,
        mode: 'exhibition', picks: [0, 1], storyChapter: 0, storyWon: false, storyDone: false, storyNote: '', caw: A.cawNew(), cawField: 0 };
    const api = { state: st, stop: () => { st.done = true; } };
    const down = (...names) => names.some(n => !!keys[n]);
    const edge = (...names) => down(...names) && !names.some(n => st.prev[n]);
    const roster = () => A.roster(P);
    const hold = k => { st.prev = Object.assign({}, k || keys); };
    const playerName = () => ((roster()[st.picks[0]] || {}).name || 'PLAYER');
    const opponentFor = ch => { const list = roster(), n = list.length; let i = Math.abs(+ch.opponent || 0) % Math.max(1, n); if (n > 1 && i === st.picks[0]) i = (i + 1) % n; return i; };
    const startStory = () => {
        const list = roster();
        if (list.length < 2) throw new Error('The wrestling engine needs at least 2 wrestlers.');
        story.chapters = (story.chapters || []).filter(c => c && c.title);
        if (!story.chapters.length) { st.screen = 'main'; return; }
        st.storyChapter = Math.max(0, Math.min(story.chapters.length - 1, st.storyChapter | 0));
        const ch = story.chapters[st.storyChapter], oi = opponentFor(ch);
        st.picks[1] = oi; st.type = Math.max(0, Math.min(7, ch.stipulation | 0));
        st.oppName = (list[oi] || {}).name || 'RIVAL';
        st.playerName = playerName();
        st.match = A.begin(P, st.picks.slice(), st.type);
        st.match.humanPicks = st.picks.slice();
        st.match.storyLabel = 'CHAPTER ' + (st.storyChapter + 1) + '/' + story.chapters.length + '  ·  ' + String(ch.title || '').toUpperCase();
        st.screen = 'match'; st.storyDone = false;
    };
    const beginMatch = () => { st.match = A.begin(P, st.picks.slice(), st.type); st.match.humanPicks = st.picks.slice(); st.screen = 'match'; };
    api.step = k => {
        keys = k || keys || {};
        if (st.done) return;
        if (st.screen === 'main') {
            const n = 3;
            if (edge('ArrowUp', 'ArrowUp', 'w', 'W')) st.mainSel = (st.mainSel + n - 1) % n;
            if (edge('ArrowDown', 'ArrowDown', 's', 'S')) st.mainSel = (st.mainSel + 1) % n;
            if (edge('z', 'z', 'Enter', ' ')) {
                if (st.mainSel === 0) { st.mode = 'story'; st.storyChapter = 0; st.screen = 'roster'; st.stage = 0; st.sel = 0; st.picks = [0, 1]; }
                else if (st.mainSel === 1) { st.mode = 'exhibition'; st.screen = 'roster'; st.stage = 0; st.sel = 0; st.picks = [0, 1]; }
                else { st.screen = 'caw'; st.cawField = 0; st.caw = A.cawNew(); }
            } else if (edge('x', 'x')) st.done = true;
            return hold();
        }
        if (st.screen === 'caw') {
            const C = st.caw, F = A.cawFields, n = F.length, key = F[st.cawField | 0][0];
            if (st.cawNameEdit) {
                const finish = edge('Enter', 'z', 'Z');
                const typed = Object.keys(keys).filter(k => /^[A-Za-z0-9 ]$/.test(k) && !st.prev[k] && !(finish && /^(z|Z|Enter)$/.test(k)));
                if (typed.length) C.name = (String(C.name || '') + typed[0]).slice(0, 15);
                if (edge('Backspace')) C.name = String(C.name || '').slice(0, -1);
                if (finish) { st.cawNameEdit = false; st.cawField = (st.cawField + 1) % n; }
                return hold();
            }
            if (key === 'name' && edge('z', 'z', 'Enter', ' ')) { st.cawNameEdit = true; if (C.name === 'ROOKIE' || C.name === A.cawNames[0]) C.name = ''; return hold(); }
            if ((key === 'name' ? edge('ArrowUp') : edge('ArrowUp', 'w', 'W'))) st.cawField = (st.cawField + n - 1) % n;
            if ((key === 'name' ? edge('ArrowDown') : edge('ArrowDown', 's', 'S'))) st.cawField = (st.cawField + 1) % n;
            if ((key === 'name' ? edge('ArrowLeft') : edge('ArrowLeft', 'a', 'A'))) A.cawAdjust(C, key, -1, F, A.cawNames, A.moves());
            if ((key === 'name' ? edge('ArrowRight') : edge('ArrowRight', 'd', 'D'))) A.cawAdjust(C, key, 1, F, A.cawNames, A.moves());
            if (key !== 'name' && edge('z', 'z', 'Enter', ' ')) st.cawField = (st.cawField + 1) % n;
            if (edge('v', 'v', 'V')) {
                const R = A.cawNew(); R.name = A.cawNames[A.rand() % A.cawNames.length];
                R.skin = A.rand() % 8; R.hair = A.rand() % 8; R.hairc = A.rand() % 8; R.top = A.rand() % 10; R.pants = A.rand() % 10; R.boots = A.rand() % 10;
                R.power = 55 + A.rand() % 45; R.speed = 55 + A.rand() % 45; R.tough = 55 + A.rand() % 45; R.tech = 55 + A.rand() % 45; R.gain = 55 + A.rand() % 45;
                R.height = Math.round((0.9 + (A.rand() % 9) / 100) * 100) / 100; R.build = Math.round((0.85 + (A.rand() % 11) / 100) * 100) / 100;
                st.caw = R;
            }
            if (edge('y', 'y', 'Y')) { A.saveCAW(P, C); st.cawNameEdit = false; st.mode = 'exhibition'; st.screen = 'roster'; st.stage = 0; st.sel = 0; st.picks = [0, 1]; st.storyNote = 'Saved ' + C.name; }
            if (edge('x', 'x')) { st.cawNameEdit = false; st.screen = 'main'; }
            return hold();
        }
        if (st.screen === 'storyCard') {
            if (edge('z', 'z', 'Enter', ' ')) startStory();
            else if (edge('x', 'x')) st.screen = 'main';
            return hold();
        }
        if (st.screen === 'storyResult') {
            const last = st.storyChapter >= (story.chapters || []).length - 1;
            if (edge('z', 'z', 'Enter', ' ')) {
                if (!st.storyWon) { startStory(); }
                else if (last) st.screen = 'storyEnd';
                else { st.storyChapter++; st.screen = 'storyCard'; }
            } else if (edge('x', 'x')) st.screen = 'main';
            return hold();
        }
        if (st.screen === 'storyEnd') { if (edge('z', 'z', 'Enter', ' ', 'x', 'x')) st.screen = 'main'; return hold(); }
        if (st.screen === 'match' && st.match) {
            if (st.match.state !== 2) { const inp = A.input(keys, st.prev); A.step(st.match, [inp]); return hold(); }
            if (st.mode === 'story' && !st.storyDone) { st.storyDone = true; st.storyWon = st.match.winner === 0; st.screen = 'storyResult'; return hold(); }
            if (edge('z', 'z')) { beginMatch(); }
            else if (edge('x', 'x')) { st.match = null; st.screen = 'roster'; st.stage = 0; st.sel = st.picks[0]; }
            return hold();
        }
        if (st.screen === 'roster') {
            const list = roster(), lim = Math.min(4, list.length);
            if (edge('ArrowLeft', 'ArrowLeft', 'a', 'A')) st.sel = (st.sel + lim - 1) % lim;
            if (edge('ArrowRight', 'ArrowRight', 'd', 'D')) st.sel = (st.sel + 1) % lim;
            if (edge('z', 'z', 'Enter', ' ')) {
                if (st.stage === 0) {
                    st.picks[0] = st.sel;
                    if (st.mode === 'story') { const ch = (story.chapters || [])[st.storyChapter] || {}; st.picks[1] = opponentFor(ch); st.oppName = (roster()[st.picks[1]] || {}).name || 'RIVAL'; st.playerName = playerName(); st.screen = 'storyCard'; }
                    else { st.stage = 1; st.sel = st.sel === 0 ? Math.min(1, lim - 1) : 0; }
                } else if (st.sel !== st.picks[0]) { st.picks[1] = st.sel; st.screen = 'type'; st.stage = 2; }
            } else if (edge('x', 'x')) { if (st.stage) { st.stage = 0; st.sel = st.picks[0]; } else st.screen = 'main'; }
            return hold();
        }
        if (st.screen === 'type') {
            const nT = A.matches(P).length;
            if (edge('ArrowUp', 'ArrowUp', 'w', 'W')) st.type = (st.type + nT - 1) % nT;
            if (edge('ArrowDown', 'ArrowDown', 's', 'S')) st.type = (st.type + 1) % nT;
            if (edge('z', 'z', 'Enter', ' ')) beginMatch();
            else if (edge('x', 'x')) { st.screen = 'roster'; st.stage = 1; st.sel = st.picks[1]; }
            return hold();
        }
        return hold();
    };
    api.draw = g => {
        if (!g) return;
        if (st.screen === 'match' && st.match) A.draw(g, st.match, st);
        else A.menu(g, P, st, keys);
    };
    api.restart = () => { if (st.match) { st.match = A.begin(P, st.picks.slice(), st.type); st.storyDone = false; } };
    return api;
};

/* The rules core is deliberately usable without a canvas, so tests and the PC
   exporter can run hundreds of matches in node. */
if (typeof module !== 'undefined') module.exports = A; else root.NRAki = A;
})(typeof self !== 'undefined' ? self : this);
