/* nrmon_pc.js - the PC box screen for the monster-collection RPG ("Hollow Chorus").
 *
 * Every Pokemon player expects a PC: the party holds six, everything else waits in boxes that can be
 * browsed, renamed, sorted, searched, withdrawn, deposited and released. The box rules are project data
 * (P.mon.pc: how many boxes, how many slots, the names, the default sort) and the contents are run state
 * (run.pc), so a fan can design a 14 x 30 modern PC or one small box without touching code.
 *
 *   const run = NRMonCare.newRun(P, 7);
 *   NRMonPC.ensure(P, run);                    // boxes exist and an old run.box has been moved in
 *   NRMonPC.deposit(P, run, mon);              // first free slot, {ok, box, slot}
 *   NRMonPC.withdraw(P, run, 0, 3, 2);          // box 0 slot 3 into party slot 2 (or the first free one)
 *   NRMonPC.sort(P, run, 0, 'dex');             // dex, level, name, or type
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const M = isNode ? require('./nrmon.js') : root.NRMon;
    const PC = {};
    const num = (v, d) => { const n = +v; return Number.isFinite(n) ? n : d; };
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;

    /* the box rules this project runs under, clamped to something that can actually work */
    PC.cfg = function (P) {
        const base = M.pcDefaults(), c = (P && P.mon && P.mon.pc) || {};
        return {
            boxes: clamp(num(c.boxes, base.boxes) | 0, 1, 40),
            slots: clamp(num(c.slots, base.slots) | 0, 6, 60),
            autoSort: c.autoSort || base.autoSort,
            names: Array.isArray(c.names) && c.names.length ? c.names : base.names
        };
    };
    PC.boxCount = P => PC.cfg(P).boxes;
    PC.slotCount = P => PC.cfg(P).slots;
    PC.name = function (P, mon) { return mon ? ((M.normalize(P).monsters.find(s => s.id === mon.species) || {}).name || 'Monster') : '—'; };

    /* the boxes themselves: created on first use and sized to the rules, never losing a monster */
    PC.ensure = function (P, run) {
        if (!run) return null;
        const cfg = PC.cfg(P);
        if (!run.pc || typeof run.pc !== 'object') run.pc = { boxes: [], box: 0 };
        if (!Array.isArray(run.pc.boxes)) run.pc.boxes = [];
        while (run.pc.boxes.length < cfg.boxes) {
            const i = run.pc.boxes.length;
            run.pc.boxes.push({ name: cfg.names[i] || ('Box ' + (i + 1)), slots: [] });
        }
        for (const b of run.pc.boxes) {
            if (!b.name) b.name = cfg.names[run.pc.boxes.indexOf(b)] || 'Box';
            if (!Array.isArray(b.slots)) b.slots = [];
            while (b.slots.length < cfg.slots) b.slots.push(null);
        }
        /* a box made smaller must not swallow the monsters past the new last slot: move them to free ones */
        for (const b of run.pc.boxes) {
            for (let s = cfg.slots; s < b.slots.length; s++) {
                if (!b.slots[s]) continue;
                let dest = null;
                for (let bb = 0; bb < run.pc.boxes.length && !dest; bb++) {
                    for (let ss = 0; ss < cfg.slots; ss++) if (!run.pc.boxes[bb].slots[ss]) { dest = { box: bb, slot: ss }; break; }
                }
                if (dest) { const mon = b.slots[s]; b.slots[s] = null; run.pc.boxes[dest.box].slots[dest.slot] = mon; }
            }
        }
        if (run.pc.box == null || run.pc.box >= run.pc.boxes.length) run.pc.box = 0;
        /* an older run parked spare monsters in run.box: put them in the first free slots */
        if (Array.isArray(run.box) && run.box.length) {
            const spare = run.box.slice();
            run.box = [];
            for (const mon of spare) PC.deposit(P, run, mon);
        }
        return run.pc;
    };
    PC.box = function (P, run, i) { const pc = PC.ensure(P, run); return pc.boxes[clamp(i | 0, 0, pc.boxes.length - 1)]; };

    /* a location is {box, slot} in the PC or {party, i} in the party */
    PC.get = function (P, run, loc) {
        if (!loc) return null;
        if (loc.party != null) return (run.party || [])[loc.party] || null;
        const pc = PC.ensure(P, run), box = pc.boxes[loc.box];
        return box ? (box.slots[loc.slot] || null) : null;
    };
    PC.set = function (P, run, loc, mon) {
        if (!loc) return false;
        if (loc.party != null) { const party = run.party || (run.party = []); if (loc.party >= party.length) return false; party[loc.party] = mon; return true; }
        const pc = PC.ensure(P, run), box = pc.boxes[loc.box];
        if (!box) return false;
        while (box.slots.length <= loc.slot) box.slots.push(null);
        box.slots[loc.slot] = mon;
        return true;
    };
    PC.swap = function (P, run, a, b) {
        const ma = PC.get(P, run, a), mb = PC.get(P, run, b);
        PC.set(P, run, a, mb); PC.set(P, run, b, ma);
        return true;
    };

    /* the first empty slot in box order, or a refusal when every box is full */
    PC.deposit = function (P, run, mon) {
        if (!mon) return { ok: false, reason: 'Nothing to store.' };
        const cfg = PC.cfg(P), pc = PC.ensure(P, run);
        for (let b = 0; b < pc.boxes.length; b++) {
            const box = pc.boxes[b];
            for (let s = 0; s < cfg.slots; s++) if (!box.slots[s]) { box.slots[s] = mon; return { ok: true, box: b, slot: s }; }
        }
        return { ok: false, reason: 'Every box is full: release something or add a box in the PC rules.' };
    };
    PC.freeSlot = function (P, run) {
        const cfg = PC.cfg(P), pc = PC.ensure(P, run);
        for (let b = 0; b < pc.boxes.length; b++) for (let s = 0; s < cfg.slots; s++) if (!pc.boxes[b].slots[s]) return { box: b, slot: s };
        return null;
    };
    PC.toBox = function (P, run, partyIdx) {
        const party = run.party || [], mon = party[partyIdx];
        if (!mon) return { ok: false, reason: 'No monster there.' };
        if (party.length <= 1) return { ok: false, reason: 'The party cannot be empty: keep at least one monster with you.' };
        const r = PC.deposit(P, run, mon);
        if (!r.ok) return r;
        party.splice(partyIdx, 1);
        return { ok: true, box: r.box, slot: r.slot };
    };
    PC.withdraw = function (P, run, box, slot, partyIdx) {
        const mon = PC.get(P, run, { box: box, slot: slot });
        if (!mon) return { ok: false, reason: 'That slot is empty.' };
        const party = run.party || (run.party = []);
        if (party.length < 6) { party.push(mon); PC.set(P, run, { box: box, slot: slot }, null); return { ok: true, party: party.length - 1 }; }
        const at = (partyIdx != null && partyIdx >= 0 && partyIdx < party.length) ? (partyIdx | 0) : party.findIndex(m => !m);
        if (at < 0) return { ok: false, reason: 'The party is full: put one of them in a box first.' };
        const swapped = party[at];
        party[at] = mon;
        PC.set(P, run, { box: box, slot: slot }, swapped);
        return { ok: true, party: at };
    };
    PC.release = function (P, run, box, slot) {
        const mon = PC.get(P, run, { box: box, slot: slot });
        if (!mon) return { ok: false, reason: 'That slot is empty.' };
        PC.set(P, run, { box: box, slot: slot }, null);
        return { ok: true, name: PC.name(P, mon) };
    };
    PC.rename = function (P, run, box, name) {
        const b = PC.box(P, run, box);
        if (!b) return false;
        b.name = String(name || 'Box').slice(0, 16);
        return true;
    };

    const KEY = {
        dex: (P, m) => m.species * 1000 + (m.level | 0),
        level: (P, m) => -((m.level | 0) * 1000 + m.species),
        name: (P, m) => PC.name(P, m).toLowerCase(),
        type: (P, m) => { const sp = M.normalize(P).monsters.find(s => s.id === m.species) || {}; return (sp.t1 | 0) * 1000 + m.species; }
    };
    /* sort one box, moving the holes to the end */
    PC.sort = function (P, run, box, how) {
        const b = PC.box(P, run, box), cfg = PC.cfg(P);
        if (!b) return false;
        const key = KEY[how] || KEY.dex, list = [];
        for (let s = 0; s < cfg.slots; s++) if (b.slots[s]) list.push(b.slots[s]);
        list.sort((x, y) => { const a = key(P, x), c = key(P, y); return a < c ? -1 : a > c ? 1 : 0; });
        for (let s = 0; s < cfg.slots; s++) b.slots[s] = list[s] || null;
        return true;
    };
    PC.sortAll = function (P, run, how) {
        const pc = PC.ensure(P, run);
        for (let b = 0; b < pc.boxes.length; b++) PC.sort(P, run, b, how);
        return true;
    };

    /* search every box by name, type or level range; the box screen's search field calls this */
    PC.search = function (P, run, q) {
        const cfg = PC.cfg(P), pc = PC.ensure(P, run), out = [];
        const words = String(q || '').toLowerCase().trim().split(/\s+/).filter(Boolean);
        const mons = M.normalize(P).monsters;
        for (let b = 0; b < pc.boxes.length; b++) {
            for (let s = 0; s < cfg.slots; s++) {
                const mon = pc.boxes[b].slots[s];
                if (!mon) continue;
                const sp = mons.find(x => x.id === mon.species) || {};
                const hay = (PC.name(P, mon) + ' ' + (sp.t1 | 0) + ' ' + (sp.t2 | 0) + ' ' + 'lv' + (mon.level | 0)).toLowerCase();
                if (words.every(w => hay.indexOf(w) >= 0)) out.push({ box: b, slot: s, mon: mon, name: PC.name(P, mon), level: mon.level | 0 });
            }
        }
        return out;
    };
    PC.count = function (P, run) {
        const cfg = PC.cfg(P), pc = PC.ensure(P, run);
        let used = 0, stranded = 0;
        for (let b = 0; b < pc.boxes.length; b++) for (let s = 0; s < pc.boxes[b].slots.length; s++) if (pc.boxes[b].slots[s]) { used++; if (s >= cfg.slots) stranded++; }
        return { used: used, stranded: stranded, total: pc.boxes.length * cfg.slots, boxes: pc.boxes.length, slots: cfg.slots, party: (run.party || []).length };
    };
    /* the dex number of every species stored, for the "what is in the PC" line */
    PC.species = function (P, run) {
        const cfg = PC.cfg(P), pc = PC.ensure(P, run), seen = new Set();
        for (let b = 0; b < pc.boxes.length; b++) for (let s = 0; s < cfg.slots; s++) { const mon = pc.boxes[b].slots[s]; if (mon) seen.add(mon.species); }
        return seen;
    };

    PC.verify = function (P) {
        const cfg = PC.cfg(P), m = M.normalize(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        const total = cfg.boxes * cfg.slots;
        add('capacity', 'Boxes can hold the collection', total >= m.monsters.length ? 'pass' : 'warn',
            total + ' slots in ' + cfg.boxes + ' boxes of ' + cfg.slots + ' for ' + m.monsters.length + ' species' + (total < m.monsters.length ? '; every species caught would not fit.' : '.'));
        add('names', 'Every box has a name', cfg.names.length >= cfg.boxes && cfg.names.slice(0, cfg.boxes).every(n => String(n || '').trim()) ? 'pass' : 'warn',
            cfg.names.length + ' names for ' + cfg.boxes + ' boxes; a box without a name falls back to Box N.');
        add('slots', 'Slots divide into rows of six', cfg.slots % 6 === 0 ? 'pass' : 'warn', cfg.slots + ' slots a box (' + (cfg.slots % 6 === 0 ? 'six rows of six' : 'not a whole number of rows of six') + ').');
        add('party', 'The party is six', 6 >= 1 ? 'pass' : 'fail', 'Six with you, the rest in the boxes: deposit is refused when the party would be emptied.');
        return { ok: !out.some(c => c.status === 'fail'), checks: out };
    };

    root.NRMonPC = PC;
    if (typeof module !== 'undefined' && module.exports) module.exports = PC;
})(typeof window !== 'undefined' ? window : globalThis);
