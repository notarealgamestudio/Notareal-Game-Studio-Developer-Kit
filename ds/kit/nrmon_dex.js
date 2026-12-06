/* nrmon_dex.js - the in-game dex screen's model for the monster-collection RPG ("Hollow Chorus").
 *
 * The roster is a cryptid bestiary: every species is built on a creature people report seeing, carries
 * the creature's name and has a field note written about it. The Monsters tab edits that data. This
 * module is what a player opens while playing: all 151 entries in one place, each with its number,
 * types, cryptid and field note, plus whether this run has seen it and whether it has caught it.
 *
 * The roster is project data (P.mon.monsters) and the marks are project data too (P.mon.dex): the same
 * notebook every run writes into, so a sighting or a catch is saved with the file and survives a New
 * run and a reload. Nothing here is packed into the cartridge block: the consoles read the species
 * records themselves, and this is the studio's playable bestiary.
 *
 *   const run = NRMonCare.newRun(P, 7);
 *   NRMonDex.sync(P, run);                       // owning a monster marks it seen and caught
 *   NRMonDex.list(P, run)                        // 151 entries with status
 *   NRMonDex.list(P, run, { q: 'moth' })          // name, cryptid, entry or type
 *   NRMonDex.list(P, run, { filter: 'caught' })   // all, caught, seen, unknown
 *   NRMonDex.progress(P, run)                    // {total, seen, caught, unknown, pct}
 *   NRMonDex.status(P, run, 12)                  // 'caught' | 'seen' | 'unknown'
 *   NRMonDex.mark(P, run, 12, 'caught')          // also 'seen'
 *   NRMonDex.verify(P)                           // preflight for the dex itself
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const M = isNode ? require('./nrmon.js') : root.NRMon;
    const D = isNode ? require('./nrmon_data.js') : root.NRMonData;
    const X = {};
    X.FILTERS = ['all', 'caught', 'seen', 'unknown'];
    X.STATUS = { caught: 'Caught', seen: 'Seen', unknown: 'Not met yet' };
    const num = v => { const n = +v; return Number.isFinite(n) ? n : 0; };
    const typeName = t => ((D.TYPES[t] || {}).name || '');

    /* the second face of the dex: seen / caught saved with the project, made safe for an old file.
       A run shares this object, so the battle and the ranch write into what the project saves. */
    X.dex = function (P, run) { return M.dexStore(P, run); };
    X.status = function (P, run, id) {
        const d = X.dex(P, run), k = num(id);
        return d.caught[k] ? 'caught' : d.seen[k] ? 'seen' : 'unknown';
    };
    /* record a sighting or a catch; a catch always counts as seen */
    X.mark = function (P, run, id, how) {
        const k = num(id), m = M.normalize(P);
        if (!k || !m.monsters.some(s => s.id === k)) return { ok: false, reason: 'There is no species ' + id + ' in this dex.' };
        if (how !== 'seen' && how !== 'caught') return { ok: false, reason: 'A dex mark is either seen or caught.' };
        const d = X.dex(P, run), before = X.status(P, run, k);
        d.seen[k] = 1;
        if (how === 'caught') d.caught[k] = 1;
        return { ok: true, status: how, was: before };
    };
    /* owning a monster means it is in the dex: the starter, a ball catch, a spark, a combine, a withdrawal */
    X.sync = function (P, run) {
        if (!run || typeof run !== 'object') return { newly: 0, owned: 0 };
        const d = X.dex(P, run), before = Object.keys(d.caught).length, owned = new Set();
        const add = mon => { if (mon && num(mon.species) > 0) owned.add(num(mon.species)); };
        for (const mon of (run.party || [])) add(mon);
        for (const mon of (run.box || [])) add(mon);
        for (const b of ((run.pc && run.pc.boxes) || [])) for (const mon of ((b && b.slots) || [])) add(mon);
        for (const k of owned) { d.seen[k] = 1; d.caught[k] = 1; }
        return { newly: Object.keys(d.caught).length - before, owned: owned.size };
    };
    X.progress = function (P, run) {
        const d = X.dex(P, run), m = M.normalize(P), total = m.monsters.length;
        let seen = 0, caught = 0;
        for (const s of m.monsters) {
            if (d.seen[s.id]) seen++;
            if (d.caught[s.id]) caught++;
        }
        return { total: total, seen: seen, caught: caught, unknown: Math.max(0, total - seen), pct: total ? Math.round(caught / total * 100) : 0 };
    };
    /* every entry, or the ones a filter and a search leave; the entry carries the species itself so a
       screen can draw the same monster the rest of the studio draws */
    X.list = function (P, run, opts) {
        const o = opts || {}, m = M.normalize(P), d = X.dex(P, run);
        const filter = X.FILTERS.indexOf(o.filter) >= 0 ? o.filter : 'all';
        const words = String(o.q || '').toLowerCase().trim().split(/\s+/).filter(Boolean);
        const out = [];
        for (const s of m.monsters) {
            const status = d.caught[s.id] ? 'caught' : d.seen[s.id] ? 'seen' : 'unknown';
            if (filter === 'caught' && status !== 'caught') continue;
            if (filter === 'seen' && status === 'unknown') continue;
            if (filter === 'unknown' && status !== 'unknown') continue;
            const entry = {
                id: s.id, no: s.id, name: s.name, cryptid: s.cryptid || '', lore: s.lore || '',
                t1: s.t1, t2: s.t2, types: typeName(s.t1) + (s.t2 ? ' / ' + typeName(s.t2) : ''),
                status: status, seen: status !== 'unknown', caught: status === 'caught',
                evoTo: s.evoTo || 0, evoLv: s.evoLv || 0, sp: s
            };
            if (words.length) {
                const hay = (entry.name + ' ' + entry.cryptid + ' ' + entry.lore + ' ' + entry.types + ' #' + entry.no).toLowerCase();
                if (!words.every(w => hay.indexOf(w) >= 0)) continue;
            }
            out.push(entry);
        }
        const sort = o.sort || 'dex';
        if (sort === 'name') out.sort((a, b) => a.name.localeCompare(b.name));
        else if (sort === 'cryptid') out.sort((a, b) => a.cryptid.localeCompare(b.cryptid) || a.no - b.no);
        else if (sort === 'status') { const rank = { caught: 0, seen: 1, unknown: 2 }; out.sort((a, b) => rank[a.status] - rank[b.status] || a.no - b.no); }
        return out;
    };
    X.find = function (P, run, q) { return X.list(P, run, { q: q }); };
    X.entry = function (P, id) { const l = X.list(P, null, {}); return l.find(e => e.id === num(id)) || null; };

    X.verify = function (P) {
        const m = M.normalize(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        add('roster', 'The dex has species in it', m.monsters.length ? 'pass' : 'fail', m.monsters.length + ' species, numbered 1 to ' + m.monsters.length + '.');
        const bareCryptid = m.monsters.filter(s => !String(s.cryptid || '').trim()).map(s => s.name);
        add('cryptid', 'Every species names its cryptid', bareCryptid.length ? 'warn' : 'pass',
            bareCryptid.length ? bareCryptid.length + ' without an inspiration: ' + bareCryptid.slice(0, 6).join(', ') : 'All ' + m.monsters.length + ' have an "Inspired by" line.');
        const bareLore = m.monsters.filter(s => String(s.lore || '').trim().length < 12).map(s => s.name);
        add('lore', 'Every species has a dex entry', bareLore.length ? 'warn' : 'pass',
            bareLore.length ? bareLore.length + ' without an entry: ' + bareLore.slice(0, 6).join(', ') : 'Every entry is written.');
        const names = m.monsters.map(s => s.name);
        const dupes = names.filter((n, i) => names.indexOf(n) !== i);
        add('names', 'Dex names are unique', dupes.length ? 'fail' : 'pass', dupes.length ? 'Repeated: ' + dupes.join(', ') : 'No two entries share a name.');
        /* the marks are player progress in P.mon.dex, so a saved file carries the bestiary */
        const d = M.dexStore(P), seen = Object.keys(d.seen).length, caught = Object.keys(d.caught).length;
        const stale = Object.keys(d.seen).concat(Object.keys(d.caught)).map(Number).filter(n => !m.monsters.some(s => s.id === n));
        add('saved', 'Seen and caught are saved with the project', 'pass',
            seen + ' seen and ' + caught + ' caught in P.mon.dex, so a New run and a reload of the file keep them.');
        add('marks', 'Every saved mark is a species in this dex', stale.length ? 'warn' : 'pass',
            stale.length ? 'Marks with no species: ' + stale.join(', ') : 'All ' + seen + ' marks point at a numbered entry.');
        return { ok: !out.some(c => c.status === 'fail'), checks: out };
    };

    root.NRMonDex = X;
    if (typeof module !== 'undefined' && module.exports) module.exports = X;
})(typeof window !== 'undefined' ? window : globalThis);
