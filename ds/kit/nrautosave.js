/* nrautosave.js - crash-safe autosave for the browser/desktop page (WP-1.3).
   Two alternating slots: a save always overwrites the OLDER slot, so a kill or a full disk in the middle of a write can only damage
   the slot being written; the other still holds the previous good copy. Each slot carries a checksum, so a half-written slot is
   ignored on recovery. Storage is injectable (localStorage in the page, a fake in tests). Nothing here touches the project itself.
     const A = NRAutosave.make(storage, 'nr_autosave')
     A.save(P)          -> {ok, slot, seq} | {ok:false, error}     A.recover() -> {project, t, seq, title} | null
     A.has()            A.clear()    (call after an explicit Save, so the prompt only appears after a real crash) */
(function (root) {
    'use strict';
    const N = {};
    const hash = s => { let h = 0x811c9dc5; for (let i = 0; i < s.length; i++) { h ^= s.charCodeAt(i); h = Math.imul(h, 16777619) >>> 0; } return h.toString(16).padStart(8, '0'); };
    N.hash = hash;
    N.make = (store, key) => {
        key = key || 'nr_autosave'; const slots = [key + '_a', key + '_b'], A = {};
        const read = k => { try { const raw = store.getItem(k); if (!raw) return null; const o = JSON.parse(raw); if (!o || typeof o.json !== 'string' || hash(o.json) !== o.sum) return null; return o; } catch (e) { return null; } };
        const all = () => slots.map(k => ({ k, v: read(k) }));
        A.save = P => {
            let json; try { json = JSON.stringify(P); } catch (e) { return { ok: false, error: 'project could not be written: ' + e.message }; }
            const cur = all(), seq = Math.max(0, ...cur.map(c => c.v ? c.v.seq : 0)) + 1;
            /* overwrite the invalid or older slot */
            const target = cur.find(c => !c.v) || cur.slice().sort((a, b) => a.v.seq - b.v.seq)[0];
            try { store.setItem(target.k, JSON.stringify({ seq, t: Date.now(), title: (P && P.meta && P.meta.title) || '', sum: hash(json), json })); } catch (e) { return { ok: false, error: 'autosave failed: ' + e.message }; }
            return { ok: true, slot: target.k, seq };
        };
        A.recover = () => { const best = all().map(c => c.v).filter(Boolean).sort((a, b) => b.seq - a.seq)[0]; if (!best) return null; try { return { project: JSON.parse(best.json), t: best.t, seq: best.seq, title: best.title }; } catch (e) { return null; } };
        A.has = () => !!A.recover();
        A.clear = () => { slots.forEach(k => { try { store.removeItem(k); } catch (e) { } }); };
        return A;
    };
    if (typeof module !== 'undefined') module.exports = N; else root.NRAutosave = N;
})(typeof window !== 'undefined' ? window : globalThis);
