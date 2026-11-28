/* NOTAREAL Wrestling 64: the editor-facing half of the AKI-inspired N64 engine.
 * It writes the WR64 data section the engine reads and exposes the same move
 * table to the Move Lab. The engine fixes the frame data; this layer chooses
 * which of the 24 moves fill each of a wrestler's 12 slots. */
(function (root) {
'use strict';
const W = {};
W.FORMAT = 'notareal-wrestling64';
W.VERSION = 1;

/* type: weak strike, strong strike, front grapple, back grapple, run, ground,
 * top rope, finisher, submission. part: head/body/arm/leg. */
W.MOVES = [
    { id: 0,  name: 'Jab',             type: 'weak',    dmg: 4,  startup: 5,  active: 3, recovery: 8,  range: 1.4, part: 'head', spirit: 4,  reversal: 55, knock: 0 },
    { id: 1,  name: 'Knife Chop',      type: 'weak',    dmg: 6,  startup: 7,  active: 3, recovery: 10, range: 1.5, part: 'head', spirit: 5,  reversal: 50, knock: 0 },
    { id: 2,  name: 'Big Boot',        type: 'strong',  dmg: 11, startup: 13, active: 4, recovery: 16, range: 1.8, part: 'head', spirit: 8,  reversal: 35, knock: 1 },
    { id: 3,  name: 'Dropkick',        type: 'strong',  dmg: 12, startup: 14, active: 4, recovery: 18, range: 1.8, part: 'body', spirit: 9,  reversal: 40, knock: 1 },
    { id: 4,  name: 'Clothesline',     type: 'run',     dmg: 13, startup: 12, active: 4, recovery: 16, range: 1.9, part: 'head', spirit: 10, reversal: 30, knock: 1 },
    { id: 5,  name: 'Spear',           type: 'run',     dmg: 16, startup: 16, active: 5, recovery: 22, range: 2.0, part: 'body', spirit: 12, reversal: 25, knock: 1 },
    { id: 6,  name: 'Snap Suplex',     type: 'front',   dmg: 15, startup: 18, active: 5, recovery: 26, range: 1.5, part: 'body', spirit: 11, reversal: 30, knock: 1 },
    { id: 7,  name: 'Body Slam',       type: 'front',   dmg: 13, startup: 16, active: 5, recovery: 24, range: 1.5, part: 'body', spirit: 10, reversal: 35, knock: 1 },
    { id: 8,  name: 'DDT',             type: 'front',   dmg: 17, startup: 15, active: 4, recovery: 24, range: 1.4, part: 'head', spirit: 12, reversal: 28, knock: 1 },
    { id: 9,  name: 'Powerbomb',       type: 'front',   dmg: 21, startup: 24, active: 6, recovery: 34, range: 1.5, part: 'body', spirit: 14, reversal: 18, knock: 1 },
    { id: 10, name: 'Piledriver',      type: 'front',   dmg: 22, startup: 26, active: 6, recovery: 36, range: 1.4, part: 'head', spirit: 14, reversal: 16, knock: 1 },
    { id: 11, name: 'Back Suplex',     type: 'back',    dmg: 18, startup: 20, active: 5, recovery: 28, range: 1.5, part: 'body', spirit: 12, reversal: 22, knock: 1 },
    { id: 12, name: 'Neckbreaker',     type: 'front',   dmg: 16, startup: 16, active: 4, recovery: 26, range: 1.5, part: 'head', spirit: 11, reversal: 30, knock: 1 },
    { id: 13, name: 'Elbow Drop',      type: 'ground',  dmg: 9,  startup: 12, active: 4, recovery: 20, range: 2.2, part: 'body', spirit: 8,  reversal: 45, knock: 0 },
    { id: 14, name: 'Leg Drop',        type: 'ground',  dmg: 10, startup: 13, active: 4, recovery: 20, range: 2.2, part: 'leg',  spirit: 8,  reversal: 45, knock: 0 },
    { id: 15, name: 'Stomp',           type: 'ground',  dmg: 5,  startup: 7,  active: 3, recovery: 10, range: 1.8, part: 'leg',  spirit: 5,  reversal: 60, knock: 0 },
    { id: 16, name: 'Top Rope Splash', type: 'top',     dmg: 20, startup: 26, active: 7, recovery: 30, range: 3.0, part: 'body', spirit: 15, reversal: 15, knock: 1 },
    { id: 17, name: 'Moonsault',       type: 'top',     dmg: 23, startup: 28, active: 7, recovery: 32, range: 3.0, part: 'body', spirit: 16, reversal: 12, knock: 1 },
    { id: 18, name: 'Stunner',         type: 'finish',  dmg: 30, startup: 16, active: 5, recovery: 30, range: 1.6, part: 'head', spirit: 0,  reversal: 8,  knock: 1 },
    { id: 19, name: 'Jabroni Driver',  type: 'finish',  dmg: 34, startup: 22, active: 6, recovery: 34, range: 1.5, part: 'head', spirit: 0,  reversal: 6,  knock: 1 },
    { id: 20, name: 'The Sixth Seal',  type: 'finish',  dmg: 36, startup: 26, active: 7, recovery: 38, range: 1.8, part: 'body', spirit: 0,  reversal: 5,  knock: 1 },
    { id: 21, name: 'Sleeper Hold',    type: 'submit',  dmg: 8,  startup: 18, active: 12, recovery: 30, range: 1.5, part: 'head', spirit: 8,  reversal: 25, knock: 0 },
    { id: 22, name: 'Irish Whip',      type: 'front',   dmg: 0,  startup: 8,  active: 3, recovery: 12, range: 1.6, part: 'body', spirit: 3,  reversal: 55, knock: 0 },
    { id: 23, name: 'Shining Wizard',  type: 'run',     dmg: 17, startup: 14, active: 4, recovery: 20, range: 2.0, part: 'head', spirit: 12, reversal: 25, knock: 1 }
];
W.SLOTS = [
    ['weak', 'Weak strike'], ['strong', 'Strong strike'], ['up', 'Front grapple - up'],
    ['down', 'Front grapple - down'], ['left', 'Front grapple - left'], ['right', 'Front grapple - right'],
    ['back', 'Back grapple'], ['ground', 'Ground attack'], ['top', 'Top-rope attack'],
    ['finisher', 'Finisher'], ['run', 'Running attack'], ['spare', 'Spare / taunt']
];
W.TYPES = {
    weak: 'Weak strike', strong: 'Strong strike', front: 'Front grapple', back: 'Back grapple',
    run: 'Running', ground: 'Ground', top: 'Top rope', finish: 'Finisher', submit: 'Submission'
};
W.MATCHES = [
    { id: 0, name: 'Singles', hint: 'Pinfall or submission. Rope breaks.' },
    { id: 1, name: 'No Disqualification', hint: 'No rope breaks. Anything goes.' },
    { id: 2, name: '2 out of 3 Falls', hint: 'First to two falls.' },
    { id: 3, name: 'Triple Threat', hint: 'Three wrestlers, one winner.' },
    { id: 4, name: 'Fatal 4-Way', hint: 'Four wrestlers, one winner.' },
    { id: 5, name: 'Last Man Standing', hint: 'A ten count decides it.' },
    { id: 6, name: 'Iron Man', hint: 'Most falls when time expires.' },
    { id: 7, name: 'Cage Escape', hint: 'Climb out at a corner to win.' }
];
W.DEFAULT_MOVES = [0, 2, 6, 7, 8, 9, 11, 13, 16, 18, 4, 22];
W.DEFAULT = () => ({
    title: 'Notareal Wrestling 64', matchType: 0, arena: 0, difficulty: 1, minutes: 5,
    rules: { ropeBreak: true, reversals: true, limbDamage: true },
    colors: { ring: [24, 8, 10], mat: [8, 18, 30], rope: [30, 24, 8], apron: [12, 12, 16] },
    crowd: 1, lights: 1, logo: 1
});

const byte = (v) => Math.max(0, Math.min(255, Math.round(+v || 0)));
const int = (v, lo, hi, d) => { v = Math.round(+v); return Number.isFinite(v) ? Math.max(lo, Math.min(hi, v)) : d; };
function wstr(dst, off, s, n) { const t = String(s == null ? '' : s).slice(0, n - 1); for (let i = 0; i < t.length; i++) dst[off + i] = t.charCodeAt(i) & 127; }

W.settings = P => {
    if (!P.wrestle) P.wrestle = {};
    const d = W.DEFAULT();
    if (!P.wrestle.n64) P.wrestle.n64 = d;
    const c = P.wrestle.n64;
    for (const k of ['matchType', 'arena', 'difficulty', 'minutes', 'crowd', 'lights', 'logo']) if (c[k] == null) c[k] = d[k];
    if (!c.rules) c.rules = d.rules;
    if (!c.colors) c.colors = d.colors;
    return c;
};

W.roster = P => {
    let list = [];
    if (typeof NRKit !== 'undefined' && NRKit.castFor) list = NRKit.castFor(P, 'wrestling');
    else if (P.cast) list = P.cast.filter(c => !c.games || c.games.wrestling !== false);
    if (!list || list.length < 2) list = (P.wrestle && P.wrestle.roster) || [];
    return list.slice(0, 4);
};

W.moveChoices = slot => {
    const s = W.SLOTS[slot] && W.SLOTS[slot][0];
    if (s === 'finisher') return W.MOVES.filter(m => m.type === 'finish');
    if (s === 'ground') return W.MOVES.filter(m => m.type === 'ground');
    if (s === 'top') return W.MOVES.filter(m => m.type === 'top');
    if (s === 'run') return W.MOVES.filter(m => m.type === 'run');
    if (s === 'back') return W.MOVES.filter(m => m.type === 'back');
    if (s === 'weak') return W.MOVES.filter(m => m.type === 'weak');
    if (s === 'strong') return W.MOVES.filter(m => m.type === 'strong');
    if (s === 'finisher') return W.MOVES.filter(m => m.type === 'finish');
    return W.MOVES.filter(m => m.type === 'front' || m.type === 'submit');
};

W.finisherIndex = w => {
    const n = +w.fin64;
    if (Number.isFinite(n) && W.MOVES[n] && W.MOVES[n].type === 'finish') return n;
    return [18, 19, 20, 18][Math.abs(+w.fin || 0) % 4];
};

W.slots = w => {
    const out = W.DEFAULT_MOVES.slice();
    if (Array.isArray(w.n64moves)) for (let i = 0; i < 12; i++) if (W.MOVES[w.n64moves[i]]) out[i] = +w.n64moves[i];
    out[9] = W.finisherIndex(w);
    return out;
};

W.encode = (P) => {
    const cfg = W.settings(P), list = W.roster(P);
    if (list.length < 2) throw new Error('The N64 wrestling engine needs at least 2 wrestlers.');
    const hdr = new Uint8Array(64), hr = new Uint8Array(52 * list.length);
    hdr.set([87, 82, 54, 52], 0); hdr[4] = 1; hdr[5] = list.length; hdr[6] = int(cfg.matchType, 0, 7, 0);
    hdr[7] = int(cfg.arena, 0, 2, 0); hdr[8] = int(cfg.difficulty, 0, 2, 1); hdr[9] = int(cfg.minutes, 1, 30, 5);
    hdr[10] = (cfg.rules.ropeBreak ? 1 : 0) | (cfg.rules.countOut ? 2 : 0) | (cfg.rules.reversals ? 4 : 0) | (cfg.rules.limbDamage ? 8 : 0);
    hdr[11] = cfg.matchType === 2 ? 2 : 0;
    wstr(hdr, 12, P.meta && P.meta.title || cfg.title || 'Notareal Wrestling 64', 32);
    const col = cfg.colors || W.DEFAULT().colors;
    ['ring', 'mat', 'rope', 'apron'].forEach((k, i) => { const c = col[k] || [0, 0, 0]; hdr[44 + i * 3] = byte(c[0]); hdr[45 + i * 3] = byte(c[1]); hdr[46 + i * 3] = byte(c[2]); });
    hdr[56] = cfg.crowd ? 1 : 0; hdr[57] = cfg.lights ? 1 : 0; hdr[58] = cfg.logo ? 1 : 0;
    list.forEach((w, i) => {
        const o = i * 52, mv = W.slots(w);
        wstr(hr, o, w.name || ('WRESTLER ' + (i + 1)), 16);
        hr[o + 16] = int(w.sex, 0, 1, 0); hr[o + 17] = int(w.skin, 0, 7, i % 8); hr[o + 18] = int(w.hair, 0, 7, i % 8);
        hr[o + 19] = int(w.hairc, 0, 7, i % 8); hr[o + 20] = int(w.eyes, 0, 3, 1); hr[o + 21] = int(w.beard, 0, 3, 0);
        hr[o + 22] = int(w.top, 0, 255, 1); hr[o + 23] = int(w.pants, 0, 255, 2); hr[o + 24] = int(w.boots, 0, 255, 0);
        hr[o + 25] = W.finisherIndex(w); hr[o + 26] = w.heel ? 1 : 0;
        hr[o + 27] = int(w.power, 0, 100, 70) * 100 / 100; hr[o + 28] = int(w.speed, 0, 100, 70);
        hr[o + 29] = int(w.tough, 0, 100, 70); hr[o + 30] = int(w.tech, 0, 100, 70);
        hr[o + 31] = int(w.gain, 0, 100, 70); hr[o + 32] = int(w.weight, 0, 2, 1);
        hr[o + 33] = int(w.ai, 0, 4, 0); hr[o + 34] = int(w.n64taunt, 0, 255, 0);
        for (let k = 0; k < 12; k++) hr[o + 35 + k] = W.MOVES[mv[k]] ? mv[k] : 0;
        hr[o + 47] = int(w.trunks, 0, 255, i + 1); hr[o + 48] = int(w.n64boots, 0, 255, 3); hr[o + 49] = int(w.accent, 0, 255, 5);
    });
    const payload = new Uint8Array(64 + hr.length); payload.set(hdr, 0); payload.set(hr, 64);
    const out = W.wrap(payload);
    return { block: out, roster: list.length, bytes: payload.length, cfg };
};

W.build = W.encode;
W.wrap = payload => {
    const hdr = 20 + 12, off = (hdr + 15) & ~15, total = (off + payload.length + 15) & ~15;
    const block = new Uint8Array(total), dv = new DataView(block.buffer);
    block.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0);
    dv.setUint32(12, total, true); dv.setUint32(16, 1, true);
    block.set([...'WR64'].map(c => c.charCodeAt(0)), 20); dv.setUint32(24, off, true); dv.setUint32(28, payload.length, true);
    block.set(payload, off); return block;
};

W.parse = block => {
    const b = block instanceof Uint8Array ? block : new Uint8Array(block);
    if (String.fromCharCode(...b.slice(0, 8)) !== 'NRGDATA1') throw new Error('Not an NRGDATA1 block');
    const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
    const used = dv.getUint32(12, true), count = dv.getUint32(16, true);
    if (!used) throw new Error('Empty data block');
    for (let i = 0; i < count; i++) {
        const s = 20 + i * 12;
        if (String.fromCharCode(...b.slice(s, s + 4)) !== 'WR64') continue;
        const off = dv.getUint32(s + 4, true), size = dv.getUint32(s + 8, true);
        const hdr = b.slice(off, off + 64), n = hdr[5];
        const roster = [];
        for (let k = 0; k < n; k++) {
            const o = off + 64 + k * 52, name = String.fromCharCode(...b.slice(o, o + 16)).replace(/\0.*$/, '');
            roster.push({ name, finisher: b[o + 25], moves: [...b.slice(o + 35, o + 47)], strength: b[o + 27], speed: b[o + 28], endurance: b[o + 29] });
        }
        return { title: String.fromCharCode(...hdr.slice(12, 44)).replace(/\0.*$/, ''), matchType: hdr[6], arena: hdr[7], difficulty: hdr[8], minutes: hdr[9], rules: hdr[10], size, roster };
    }
    throw new Error('No WR64 section');
};

if (typeof module !== 'undefined') module.exports = W; else root.NRWrestling64 = W;
})(typeof self !== 'undefined' ? self : this);
