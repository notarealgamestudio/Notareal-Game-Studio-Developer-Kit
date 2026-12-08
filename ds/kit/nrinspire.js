/* nrinspire.js - borrow an inspiration as hard as you like, keep the character's look your own (owner request, 2026-12-08).
   The owner names an inspiration and the traits to borrow (idea, personality, kind of moves, mood, silhouette type). The studio then holds the look to the owner's own:
   every "look" axis (name, palette, shape details, emblem, face) must be set by the owner and measurably different from the reference.
   It works on descriptions and numbers, never copies anyone's art. Joy never invents or renames a character for the owner. */
(function (root) {
    'use strict';
    const I = {};
    /* things that can be borrowed freely (ideas) versus things that must be the owner's own (the look) */
    I.BORROW = ['premise', 'personality', 'moveset', 'mood', 'role', 'speed feel', 'humour', 'story beats', 'silhouette type'];
    I.OWN = ['name', 'palette', 'face', 'emblem', 'ears and tail shape', 'outfit', 'catchphrases', 'logo'];
    I.make = (o = {}) => ({ inspiredBy: String(o.inspiredBy || '').slice(0, 80), borrow: (o.borrow || []).map(x => String(x).slice(0, 80)).slice(0, 12),
        look: { name: o.name || '', palette: (o.palette || []).slice(0, 6), face: o.face || '', emblem: o.emblem || '', tail: o.tail || '', ears: o.ears || '', outfit: o.outfit || '' },
        reference: { palette: (o.refPalette || []).slice(0, 6), tail: o.refTail || '', ears: o.refEars || '', emblem: o.refEmblem || '', name: o.refName || '' } });
    const hex = h => { h = String(h || '').replace('#', ''); if (h.length === 3) h = h.replace(/./g, '$&$&'); const n = parseInt(h, 16); return isNaN(n) || h.length !== 6 ? null : [(n >> 16) & 255, (n >> 8) & 255, n & 255]; };
    const hue = c => { const r = c[0] / 255, g = c[1] / 255, b = c[2] / 255, mx = Math.max(r, g, b), mn = Math.min(r, g, b), d = mx - mn; if (!d) return -1; let h = mx === r ? ((g - b) / d) % 6 : mx === g ? (b - r) / d + 2 : (r - g) / d + 4; h *= 60; return h < 0 ? h + 360 : h; };
    const dist = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
    const words = s => new Set(String(s || '').toLowerCase().split(/[^a-z0-9]+/).filter(w => w.length > 2));
    const overlap = (a, b) => { const A = words(a), B = words(b); if (!A.size || !B.size) return 0; let n = 0; A.forEach(w => { if (B.has(w)) n++; }); return n / Math.min(A.size, B.size); };
    /* returns {ok, problems[], score} - ok means the look is the owner's own and different enough */
    I.check = d => {
        const p = [], L = d.look, R = d.reference;
        if (!L.name) p.push('The character has no name yet. The owner picks it; Joy does not invent one.');
        else if (R.name && L.name.trim().toLowerCase() === R.name.trim().toLowerCase()) p.push('The name is the same as the inspiration. Use your own name.');
        else if (R.name && overlap(L.name, R.name) >= 1) p.push('The name contains the inspiration\'s name. Change it.');
        const mine = L.palette.map(hex).filter(Boolean), ref = R.palette.map(hex).filter(Boolean);
        if (!mine.length) p.push('No palette yet. Pick your own colours.');
        else if (ref.length) { const close = mine.filter(m => ref.some(r => dist(m, r) < 60)).length; if (close / mine.length > 0.5) p.push('More than half of the colours are almost the same as the inspiration\'s. Move them: change the main colour\'s hue by at least 40 degrees or swap the roles of the colours.');
            const mh = mine.map(hue).filter(h => h >= 0), rh = ref.map(hue).filter(h => h >= 0); if (mh.length && rh.length) { const m0 = mh[0], r0 = rh[0], dh = Math.min(Math.abs(m0 - r0), 360 - Math.abs(m0 - r0)); if (dh < 25 && close / mine.length > 0.3) p.push('The main colour has nearly the same hue as the inspiration\'s main colour.'); } }
        for (const [k, label] of [['tail', 'tail shape'], ['ears', 'ear shape'], ['emblem', 'emblem']]) { if (!L[k]) p.push('No ' + label + ' chosen yet.'); else if (R[k] && overlap(L[k], R[k]) >= 0.8) p.push('The ' + label + ' is described the same way as the inspiration\'s. Change it.'); }
        if (!L.face) p.push('No face described yet.');
        return { ok: !p.length, problems: p, score: Math.max(0, 100 - p.length * 20) };
    };
    I.text = d => { const c = I.check(d); return 'Inspired by ' + (d.inspiredBy || '?') + '. Borrowed ideas: ' + (d.borrow.join(', ') || 'none') + '. Look: ' + (c.ok ? 'your own and different enough.' : c.problems.join(' ')); };
    if (typeof module !== 'undefined') module.exports = I; else root.NRInspire = I;
})(typeof window !== 'undefined' ? window : globalThis);
