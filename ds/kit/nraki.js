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

/* State numbers match the N64 engine's wr64.h. */
A.FS = {
    IDLE: 0, WALK: 1, RUN: 2, STRIKE: 3, GRAPPLE: 4, HELD: 5, HIT: 6,
    DOWN: 7, GETUP: 8, PIN: 9, PINNED: 10, BLOCK: 11, TAUNT: 12,
    CLIMB: 13, WIN: 14, LOSE: 15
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

/* deterministic xorshift, same as match.c */
let rng = 0x12345678;
A.seed = n => { rng = (n >>> 0) || 1; };
A.rand = () => { rng ^= rng << 13; rng >>>= 0; rng ^= rng >>> 17; rng ^= rng << 5; rng >>>= 0; return rng; };
const rr = n => n > 0 ? A.rand() % n : 0;

A.moves = () => (W && W.MOVES) || [];
A.move = i => A.moves()[i] || null;
A.matchName = t => ((W && W.MATCHES && W.MATCHES[t]) || {}).name || 'SINGLES';
A.partName = p => ['HEAD', 'BODY', 'ARM', 'LEG'][p] || 'BODY';

A.settings = P => W ? W.settings(P) : { matchType: 0, difficulty: 1, minutes: 5, arena: 0, rules: { ropeBreak: true, limbDamage: true, reversals: true } };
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
        rules: (rules.ropeBreak !== false ? 1 : 0) | (rules.reversals !== false ? 4 : 0) | (rules.limbDamage !== false ? 8 : 0),
        colors: c.colors || { ring: [24, 8, 10], mat: [8, 18, 30], rope: [30, 24, 8], apron: [12, 12, 16] },
        crowd: c.crowd !== 0, lights: c.lights !== 0, logo: c.logo !== 0
    };
};

/* ---------------------------------------------------------------- match rules (port of match.c) */
A.begin = (P, picks, type) => {
    const cfg = A.config(P), roster = A.roster(P);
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
        cfg, roster: [], f: [], n, type: type == null ? cfg.matchType : type,
        rules: cfg.rules, arena: cfg.arena, difficulty: cfg.difficulty,
        state: 0, timer: 120, frames: 0, over: 0, winner: -1,
        pinner: -1, pinned: -1, pin_t: 0, pin_count: 0,
        msg: '', msg_t: 0, bell_t: 0, camera_mode: 0, camera_t: 0,
        falls: [0, 0, 0, 0], last_fall_by: -1, hit_stop: 0
    };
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
            human: i === 0, frozen: 0, prev_a: 0, prev_b: 0
        };
        if (n === 2) { f.x = i ? 1.3 : -1.3; f.z = 0; }
        else if (n === 3) { f.x = i === 0 ? 0 : i === 1 ? -2.6 : 2.6; f.z = i === 0 ? -2 : 2.2; }
        else { f.x = i & 1 ? 2.7 : -2.7; f.z = i & 2 ? 2.7 : -2.7; }
        m.f.push(f);
    }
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

function slotFor(m, a, t, inp) {
    const w = m.roster[a.id], moves = (W && W.slots ? W.slots(w) : w.n64moves) || [];
    let slot = 0;
    if (t.state === A.FS.DOWN) {
        const corner = Math.abs(a.x) > 4.1 && Math.abs(a.z) > 4.1;
        slot = corner && inp.b ? 8 : 7;
    } else if (a.state === A.FS.RUN || (inp.run && (inp.x || inp.y))) slot = 10;
    else if (dist(a, t) <= 1.55) {
        if (a.spirit >= 100 && inp.b) slot = 9;
        else if (facingDot(a, t) < -0.28) slot = 6;
        else if (inp.b) {
            const ax = Math.abs(inp.x), ay = Math.abs(inp.y);
            slot = 2 + (ax > ay ? (inp.x > 0 ? 5 : 4) : (inp.y > 0 ? 3 : 2));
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
    if (dist(a, t) > M.range + 0.35) return;
    face(a, t.x, t.z);
    a.move = mv; a.hit_done = 0;
    const grab = M.type === 'front' || M.type === 'back' || M.type === 'submit';
    setState(a, grab ? A.FS.GRAPPLE : A.FS.STRIKE, M.startup + M.active + M.recovery);
    if (M.type === 'finish') { a.spirit = 0; m.camera_mode = 2; m.camera_t = 90; say(m, M.name); }
    if (grab && isStanding(t) && t.state !== A.FS.BLOCK) {
        setState(t, A.FS.HELD, M.startup + M.active); t.last_hit_by = who;
    }
    if (M.type === 'run') a.state = A.FS.STRIKE;
}

const pinThreshold = f => 6 + ((100 - f.hp) / 8 | 0) + ((100 - f.spirit) / 20 | 0) + (f.pin_exhaust | 0) * 3;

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

function applyHit(m, who, dmg, part, knock, name, finisher) {
    const a = m.f[who], d = m.f[a.target];
    if (!d) return;
    let reversed = 0;
    if (d.state !== A.FS.DOWN && d.state !== A.FS.HELD && d.reversing > 0 && who !== d.id) {
        const chance = d.reversal_t + (d.technique / 3 | 0);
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
    if (real < 1) real = 1;
    d.hp = Math.max(0, d.hp - real);
    d.limb[part] = Math.min(100, d.limb[part] + (real / 2 | 0));
    d.hit_flash = 10; d.last_hit_by = who;
    a.spirit = Math.min(100, a.spirit + 3 + (a.spirit_gain / 25 | 0));
    d.spirit = Math.min(100, d.spirit + 1);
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
    if (!a.hit_done && a.t >= M.startup) {
        a.hit_done = 1;
        const ranged = M.type === 'top' || M.type === 'run' || M.type === 'ground';
        if (dist(a, t) <= M.range + (ranged ? 0.8 : 0.3)) {
            if (M.type === 'submit' && t.state !== A.FS.DOWN) {
                let chance = 22 + (100 - t.hp) / 2 - t.spirit / 3 + a.technique / 3;
                chance = Math.min(85, chance | 0);
                if (rr(100) < chance) {
                    t.hp = Math.max(0, t.hp - 12);
                    setState(t, A.FS.DOWN, 1); t.down_t = 0; t.getup_at = 180;
                    say(m, 'TAP OUT!'); awardFall(m, who); return;
                }
            }
            applyHit(m, who, M.dmg, A.PART[(M.part || 'body').toUpperCase()] != null ? A.PART[(M.part || 'body').toUpperCase()] : 1, M.knock, M.name, M.type === 'finish');
        } else if (M.type === 'run') say(m, 'MISSED');
    }
    if (a.t >= a.dur && a.state !== A.FS.CLIMB) setState(a, A.FS.IDLE, 1);
}

function beginPin(m, who) {
    const a = m.f[who], t = m.f[a.target];
    if (!t || m.type === 7 || m.type === 5) return;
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
        m.pin_count++;
        if (m.pin_count >= 3) { const w = m.pinner; m.pinner = m.pinned = -1; awardFall(m, w); return; }
    }
    const rope = Math.abs(d.x) > 4.55 || Math.abs(d.z) > 4.55;
    if (rope && (m.rules & 1) && m.pin_t > 18) { breakPin(m, 'ROPE BREAK!'); return; }
    if (d.pin_mash >= pinThreshold(d)) { breakPin(m, 'KICK OUT!'); return; }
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
    if (f.state === A.FS.DOWN) { if ((inp.a || inp.b) && f.t > 30) setState(f, A.FS.GETUP, 20); return; }
    if (f.state === A.FS.PIN || f.state === A.FS.GRAPPLE || f.state === A.FS.STRIKE || f.state === A.FS.HIT || f.state === A.FS.GETUP) return;
    f.blocking = inp.z && canAct(f);
    if (inp.z_edge) { f.reversing = 14; f.reversal_t = 38 + (f.technique / 2 | 0) + m.difficulty * 4; }
    if (f.reversing > 0) f.reversing--;
    if (inp.start) return;
    if (inp.pin) { beginPin(m, who); return; }
    if (inp.climb && Math.abs(f.x) > 4.2 && Math.abs(f.z) > 4.2) {
        f.climbing = who; setState(f, A.FS.CLIMB, 1); f.climb_t = 0; say(m, 'CLIMB!'); return;
    }
    if (inp.taunt && canAct(f)) { setState(f, A.FS.TAUNT, 40); f.spirit = Math.min(100, f.spirit + 12); return; }
    f.target = pickTarget(m, who);
    if (f.target < 0) return;
    const t = m.f[f.target];
    if (canAct(f) && (inp.a || inp.b)) { beginMove(m, who, slotFor(m, f, t, inp)); return; }
    const mag = Math.hypot(inp.x || 0, inp.y || 0);
    if (mag > 12 && canAct(f)) {
        let sp = (2.4 + (m.roster[f.id].speed | 0 || 65) / 45) * (inp.run ? 1.8 : 1) * (1 - f.limb[A.PART.LEG] / 320);
        const mm = Math.min(100, mag);
        const dx = inp.x / 100, dz = -inp.y / 100;
        f.x = clamp(f.x + dx * sp * 0.018, -5.1, 5.1);
        f.z = clamp(f.z + dz * sp * 0.018, -5.1, 5.1);
        if (dist(f, t) < 2) face(f, t.x, t.z); else f.yaw = Math.atan2(dx, -dz);
        f.state = inp.run ? A.FS.RUN : A.FS.WALK; f.t = 0;
    } else if (canAct(f)) f.state = A.FS.IDLE;
}

A.ai = (m, who) => {
    const out = { x: 0, y: 0, a: 0, b: 0, z: 0, z_edge: 0, run: 0, pin: 0, taunt: 0, climb: 0, start: 0 };
    const f = m.f[who];
    if (f.state === A.FS.PINNED) { out.a = out.b = ((m.frames + who) % 8) === 0; return out; }
    if (f.state === A.FS.DOWN) { if (f.t > 45 && ((m.frames + who) & 15) === 0) out.a = 1; return out; }
    if (f.state === A.FS.PIN || f.state === A.FS.WIN || f.state === A.FS.LOSE) return out;
    if (f.target < 0 || !m.f[f.target] || !isStanding(m.f[f.target]) || m.f[f.target].state === A.FS.LOSE) f.target = pickTarget(m, who);
    if (m.type === 7 && canAct(f)) {
        if (Math.abs(f.x) > 4.2 && Math.abs(f.z) > 4.2) { out.climb = 1; return out; }
        /* commit to one corner: flipping the stick at z=0 made the N64 AI
           pace along the rope instead of climbing out. */
        if (!f.cageCorner) f.cageCorner = [f.x >= 0 ? 1 : -1, f.z >= 0 ? 1 : -1];
        out.x = f.cageCorner[0] * 100; out.y = f.cageCorner[1] * 100; return out;
    }
    if (f.target < 0) return out;
    const t = m.f[f.target], d = Math.floor(dist(f, t) * 10);
    const reaction = 76 + m.difficulty * 8 - f.difficulty * 5;
    if (t.state === A.FS.STRIKE || t.state === A.FS.GRAPPLE) {
        if (rr(100) > reaction) out.z = 1;
        if (rr(100) < 18 + m.difficulty * 8) out.z_edge = 1;
    }
    if (d > 15) {
        /* walk at the opponent, not blindly up the ring (the N64 core's AI
           could walk into the far ropes when the rival stood to the side). */
        const dx = t.x - f.x, dz = t.z - f.z, len = Math.hypot(dx, dz) || 1;
        out.x = dx / len * 100; out.y = -dz / len * 100;
        out.run = d > 30 && rr(100) < 28;
        if (rr(100) < 2) out.taunt = 1;
        return out;
    }
    if (f.spirit >= 100 && rr(100) < 55) { out.b = 1; return out; }
    if (t.state === A.FS.DOWN) {
        /* Last Man Standing is a ten count: let the referee count instead of
           resetting the count with a ground attack every second. */
        if (m.type === 5) return out;
        if (rr(100) < 55) { out.pin = 1; return out; }
        out.b = rr(100) < 35; out.a = out.b ? 0 : 1; return out;
    }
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
            m.timer = (m.cfg.minutes || 5) * 60 * 60;
            m.bell_t = 45; say(m, 'BELL');
        }
        return m;
    }
    if (m.state === 2) return m;
    m.frames++;
    if (m.hit_stop > 0) { m.hit_stop--; return m; }
    if (m.msg_t > 0) m.msg_t--;
    if (m.bell_t > 0) m.bell_t--;
    if (m.camera_t > 0) m.camera_t--; else m.camera_mode = 0;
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
    for (let i = 0; i < m.n; i++) {
        const f = m.f[i];
        if (f.hit_flash > 0) f.hit_flash--;
        if (f.pin_immune > 0) f.pin_immune--;
        if (f.state === A.FS.CLIMB) {
            f.climb_t++;
            if (f.climb_t >= 180) { m.over = 1; m.winner = i; m.state = 2; say(m, 'ESCAPED THE CAGE!'); return m; }
            continue;
        }
        if (f.state === A.FS.TAUNT && ++f.t >= f.dur) setState(f, A.FS.IDLE, 1);
        if (f.state === A.FS.HIT && ++f.t >= f.dur) setState(f, A.FS.IDLE, 1);
        if (f.state === A.FS.DOWN || f.state === A.FS.GETUP) stepDown(m, i);
        if (f.state === A.FS.STRIKE || f.state === A.FS.GRAPPLE) stepMove(m, i);
        if (f.state === A.FS.PIN) f.t++;
        const inp = (inputs && inputs[i]) || (f.human ? inputs && inputs[0] : null) || A.ai(m, i);
        stepHuman(m, i, inp);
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
        start: edge('p', 'P', 'Start')
    };
    return inp;
};

/* ---------------------------------------------------------------- presentation */
const SKIN = ['#f1c27d', '#e0ac69', '#c68642', '#8d5524', '#5b3a1e', '#ffdbac', '#d9a066', '#a86b3c'];
const HAIR = ['#161616', '#4a2e1c', '#8a5a2b', '#d8b45a', '#9a2b1e', '#3a4a7a', '#9a9a9a', '#5a2b6a'];
const TOPS = ['#f5c542', '#e85a9a', '#3ac6d8', '#3aa85a', '#e88a2a', '#7a5ad8', '#e8e8e8', '#2a5ad8', '#d83a3a', '#222222'];
const PANTS = ['#35507a', '#1b1b1b', '#5a3a22', '#2a5a32', '#6a1e2e', '#5a5a62', '#b09a6a', '#8a4a2a', '#2a6a6a', '#2a2a2a'];
const BOOTS = ['#1b1b1b', '#e8e8e8', '#5a3a22', '#2a4a8a', '#a82a2a', '#2a7a3a', '#c8a23a', '#6a6a6a', '#b8b8c0', '#5a2a7a'];
const rgb = h => [1, 3, 5].map(i => parseInt(String(h).slice(i, i + 2), 16) || 0);
A.style = c => {
    const H = ['short', 'long', 'bun', 'curly', 'bald', 'mohawk', 'ponytail', 'crewcut'];
    return {
        skin: rgb(SKIN[((c.skin | 0) % 8 + 8) % 8]),
        hair: rgb(HAIR[((c.hairc | 0) % 8 + 8) % 8]), hairStyle: H[((c.hair | 0) % 8 + 8) % 8],
        shirt: rgb(TOPS[((c.top | 0) % 10 + 10) % 10]), pants: rgb(PANTS[((c.pants | 0) % 10 + 10) % 10]),
        shoes: rgb(BOOTS[((c.boots | 0) % 10 + 10) % 10]), height: c.height || 1, bulk: c.build || 1, eye: [60, 44, 30]
    };
};

function scene(g, m, st) {
    st = st || {};
    const W3 = (typeof NR3D !== 'undefined') ? NR3D : (root && root.NR3D);
    const AN = (typeof NRAnim !== 'undefined') ? NRAnim : (root && root.NRAnim);
    if (!W3 || !AN) return;
    const R3 = st.R3 || (st.R3 = W3.create(320, 240)); R3.fx = true; R3.sun = true;
    const cfg = m.cfg || {}, col = cfg.colors || {};
    st.t = (st.t || 0) + 1 / 60;
    let tx = 0;
    for (let i = 0; i < m.n; i++) tx += m.f[i].x;
    tx /= Math.max(1, m.n);
    const ang = 0.62 * Math.PI * 2, distc = 10.2;
    let cx = Math.cos(ang) * distc, cz = Math.sin(ang) * distc;
    let camx = tx * 0.35, camy = 4.7, camz = 11.5;
    if (m.camera_mode === 2) { camz = 8.2; camy = 3.2; }
    if (m.camera_mode === 1) { camx = 5; camz = 8; camy = 2; }
    if (m.hit_stop > 0) { camx += (A.rand() % 100 - 50) * 0.0015; camy += (A.rand() % 100 - 50) * 0.001; }
    R3.begin({ x: camx + cx * 0.15, y: camy, z: camz, yaw: Math.atan2(-(camx + cx * 0.15), -camz), pitch: Math.atan2(1.25 - camy, camz), fov: 1.07 },
        { top: [17, 18, 34], bottom: [58, 45, 48], fog: [24, 22, 34], fogNear: 17, fogFar: 65, ambient: 0.68 });
    R3.floor(-22, -22, 22, 22, 0, [55, 52, 58], [44, 42, 48], 2);
    if (cfg.crowd) for (let r = 0; r < 4; r++) {
        const yy = 0.8 + r * 0.55, zz = 7.4 + r * 0.8;
        for (let x = -10; x <= 10; x += 1.25) {
            R3.box(x, yy - 0.55, zz, 0.7, 0.75, 0.45, [38 + r * 8, 34 + r * 7, 48 + r * 8]);
            R3.sphere(x, yy + 0.22, zz, 0.22, [135 + r * 12, 110 + r * 9, 96 + r * 7], 3, 6);
        }
    }
    R3.box(0, 3.2, 11.8, 13, 4.6, 0.4, [25, 27, 40]);
    if (cfg.logo) { R3.box(0, 4.4, 11.5, 7.2, 2.2, 0.08, [185, 132, 40]); R3.box(0, 4.42, 11.42, 6.4, 1.6, 0.05, [36, 26, 18]); }
    R3.box(0, 0, 0, 11, 0.42, 11, col.apron || [12, 12, 16]); R3.box(0, 0.42, 0, 9.7, 0.16, 9.7, col.mat || [8, 18, 30]);
    for (let i = 0; i < 9; i++) R3.box(-4.4 + i * 1.1, 0.6, 0, 0.04, 0.012, 9.2, i % 2 ? [225, 220, 210] : [180, 40, 44]);
    for (const sx of [-4.9, 4.9]) for (const sz of [-4.9, 4.9]) {
        R3.box(sx, 0.42, sz, 0.32, 2.55, 0.32, col.ring || [24, 8, 10]);
        R3.box(sx, 1.9, sz, 0.44, 0.2, 0.44, col.apron || [12, 12, 16]);
    }
    for (let k = 0; k < 3; k++) {
        const yy = 0.88 + k * 0.46, rc = col.rope || [30, 24, 8];
        R3.box(0, yy, -5, 9.8, 0.075, 0.075, rc); R3.box(0, yy, 5, 9.8, 0.075, 0.075, rc);
        R3.box(-5, yy, 0, 0.075, 0.075, 9.8, rc); R3.box(5, yy, 0, 0.075, 0.075, 9.8, rc);
    }
    R3.box(6.4, 0, 0, 1.4, 0.65, 2.2, [42, 44, 54]); R3.box(-6.8, 0, 2.6, 2.8, 0.75, 1.1, [30, 32, 44]); R3.box(-6.8, 0.75, 2.6, 2.8, 0.08, 1.2, [90, 62, 40]);
    if (m.type === 7 || m.arena === 2) for (let i = -5; i <= 5; i++) {
        R3.box(i, 1.8, -5.06, 0.025, 1.8, 0.025, [95, 95, 105]); R3.box(i, 1.8, 5.06, 0.025, 1.8, 0.025, [95, 95, 105]);
        R3.box(-5.06, 1.8, i, 0.025, 1.8, 0.025, [95, 95, 105]); R3.box(5.06, 1.8, i, 0.025, 1.8, 0.025, [95, 95, 105]);
    }
    const key = m.roster.map(c => [c.skin, c.hair, c.hairc, c.top, c.pants, c.boots, c.height, c.build].join('.')).join('|');
    if (key !== st.actorKey) { st.actors = m.roster.map((c, i) => AN.actor(A.style(c), 80 + i)); st.actorKey = key; }
    const order = m.f.map((f, i) => i).sort((a, b) => m.f[b].z - m.f[a].z);
    for (const i of order) {
        const f = m.f[i], a = st.actors[i];
        if (!a) continue;
        const down = isDown(f);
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
        const f = m.f[i], x = i ? 178 : 8, w = 134, n = (m.roster[i] && m.roster[i].name) || ('WRESTLER ' + (i + 1));
        g.fillStyle = i ? '#9fe8ff' : '#ffd84a'; g.font = 'bold 8px monospace'; g.textAlign = 'left';
        g.fillText(n.toUpperCase().slice(0, 16), x, 10);
        g.fillStyle = '#321820'; g.fillRect(x, 14, w, 7);
        g.fillStyle = f.hp > f.max_hp * 0.35 ? '#4ade80' : '#f87171'; g.fillRect(x, 14, w * Math.max(0, f.hp) / f.max_hp, 7);
        g.fillStyle = '#1e2a48'; g.fillRect(x, 24, w, 4);
        g.fillStyle = '#7dd3fc'; g.fillRect(x, 24, w * Math.min(1, f.spirit / 100), 4);
        g.strokeStyle = '#0a0b12'; g.strokeRect(x, 14, w, 7);
        for (let p = 0; p < 4; p++) {
            g.fillStyle = ['#f87171', '#fbbf24', '#60a5fa', '#a78bfa'][p];
            g.fillRect(x + p * 34, 33, 28 * Math.min(1, f.limb[p] / 100), 3);
        }
    }
    for (let i = 2; i < m.n; i++) {
        const f = m.f[i], x = 8 + (i - 2) * 100, n = (m.roster[i] && m.roster[i].name) || ('CPU ' + i);
        g.fillStyle = '#cfd8ff'; g.font = '7px monospace'; g.fillText(n.toUpperCase().slice(0, 12), x, 46);
        g.fillStyle = '#321820'; g.fillRect(x, 49, 82, 5);
        g.fillStyle = '#f87171'; g.fillRect(x, 49, 82 * Math.max(0, f.hp) / f.max_hp, 5);
    }
    const sec = Math.max(0, m.timer) / 60, mm = sec / 60 | 0, ss = sec % 60 | 0;
    g.fillStyle = '#fff'; g.font = 'bold 10px monospace'; g.textAlign = 'center';
    g.fillText(mm + ':' + String(ss).padStart(2, '0'), 160, 12);
    g.fillStyle = '#ffd84a'; g.font = '7px monospace'; g.fillText(A.matchName(m.type).toUpperCase(), 160, 25);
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
    g.fillText('Z STRIKE  X GRAPPLE  C BLOCK/REVERSE  V TAUNT  Q PIN  E CLIMB  SHIFT RUN', 6, 233);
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
    s = s || 1; g.save(); g.translate(x, y); g.scale(s, s);
    g.fillStyle = pt; g.fillRect(-13, 22, 9, 35); g.fillRect(4, 22, 9, 35);
    g.fillStyle = bt; g.fillRect(-14, 54, 11, 8); g.fillRect(3, 54, 11, 8);
    g.fillStyle = sh; g.fillRect(-15, -2, 30, 27);
    g.fillStyle = sk; g.fillRect(-19, 0, 5, 23); g.fillRect(14, 0, 5, 23);
    g.beginPath(); g.arc(0, -17, 12, 0, Math.PI * 2); g.fill();
    g.fillStyle = hr; g.beginPath(); g.arc(0, -21, 12.5, Math.PI, 0); g.fill();
    if ((c.hair | 0) === 4) { g.fillStyle = sk; g.fillRect(-12, -29, 24, 10); }
    g.fillStyle = '#161616'; g.fillRect(-6, -18, 2, 2); g.fillRect(4, -18, 2, 2);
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
        for (let i = 0; i < 8; i++) {
            const y = 76 + i * 17, on = st.type === i;
            g.fillStyle = on ? '#3a2c12' : '#10131e'; g.fillRect(46, y, 228, 15);
            g.strokeStyle = on ? '#ffd84a' : '#24283c'; g.strokeRect(46, y, 228, 15);
            g.fillStyle = on ? '#ffd84a' : '#d8deea'; g.font = 'bold 8px monospace'; g.textAlign = 'left';
            g.fillText(A.matchName(i).toUpperCase(), 54, y + 10);
            g.fillStyle = '#8d96aa'; g.font = '7px monospace'; g.textAlign = 'right';
            g.fillText(((W && W.MATCHES && W.MATCHES[i] && W.MATCHES[i].hint) || '').slice(0, 32), 268, y + 10);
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
            if (edge('ArrowUp', 'ArrowUp', 'w', 'W')) st.type = (st.type + 7) % 8;
            if (edge('ArrowDown', 'ArrowDown', 's', 'S')) st.type = (st.type + 1) % 8;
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
