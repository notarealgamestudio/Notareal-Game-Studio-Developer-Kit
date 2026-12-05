/* nrmon_art.js - what a monster looks like, at the detail each console can carry.
 *
 * The cartridge engines draw a monster from two bytes: a body plan (0..9) and a palette (0..15), through
 * sf_creature() in engine/monrpg/source/softfb.h. That is 160 possible creatures, and the packed data now
 * gives every species its own pair. This module is the richer, per-species look for the studio and the
 * specification the ports follow as they gain room:
 *
 *   - ten body plans, each with its own silhouette (blob, quadruped, bird, insect, serpent, humanoid,
 *     floating, hulking, crystal, masked)
 *   - nine features per species (eyes, horns, wings, tail, limbs, pattern, mouth, aura, size, bulk) that
 *     separate the cute starters from the pale, many-eyed things in the late dex
 *   - six console tiers: each one adds what its hardware could carry - colours, shading, a ground shadow,
 *     a glow, sparkles and texture - so the GBC gets a flat 4-colour silhouette and the PC gets the full
 *     picture, with the tiers in between.
 *
 * Everything is data: sp.art (filled in by NRMon.artDefaults and editable in the Monsters tab) plus sp.tint.
 * A part list is computed first, so the same numbers can be drawn to a canvas, printed in tests, or handed
 * to a future engine that wants to draw it natively.
 *
 *   NRMonArt.draw(ctx, P, species, { tier: 'gba', size: 64 });
 *   NRMonArt.parts(P, species, { tier: 'psx' });   // [{t:'ellipse',...}, ...] in a 100x100 box
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const M = isNode ? require('./nrmon.js') : root.NRMon;
    const A = {};

    /* six tiers, weakest first. `tones` is how many shades of the body colour the tier can show, and the
       flags are the extras that only the stronger consoles have. */
    A.TIERS = [
        { id: 'gbc', name: 'Game Boy Color', px: 48, colours: 4, tones: 2, shade: 0, shadow: 0, glow: 0, sparkle: 0, texture: 0 },
        { id: 'gba', name: 'Game Boy Advance', px: 64, colours: 16, tones: 3, shade: 1, shadow: 1, glow: 0, sparkle: 0, texture: 0 },
        { id: 'nds', name: 'Nintendo DS', px: 96, colours: 32, tones: 4, shade: 2, shadow: 1, glow: 1, sparkle: 0, texture: 0 },
        { id: 'n64', name: 'Nintendo 64', px: 128, colours: 64, tones: 5, shade: 3, shadow: 1, glow: 1, sparkle: 1, texture: 0 },
        { id: 'psx', name: 'PlayStation', px: 144, colours: 64, tones: 5, shade: 3, shadow: 1, glow: 2, sparkle: 1, texture: 1 },
        { id: 'pc', name: 'Studio (PC)', px: 192, colours: 256, tones: 6, shade: 4, shadow: 1, glow: 2, sparkle: 2, texture: 1 }
    ];
    A.tier = id => A.TIERS.find(t => t.id === id) || A.TIERS[2];
    A.TIER_IDS = A.TIERS.map(t => t.id);
    /* the sixteen palette hues, in the same order as the species tint byte */
    A.HUES = [120, 0, 210, 195, 268, 28, 338, 165, 45, 300, 20, 100, 240, 55, 180, 320];

    function hsl(h, s, l) {
        h = ((h % 360) + 360) % 360; s = Math.max(0, Math.min(100, s)) / 100; l = Math.max(0, Math.min(100, l)) / 100;
        const c = (1 - Math.abs(2 * l - 1)) * s, x = c * (1 - Math.abs((h / 60) % 2 - 1)), m = l - c / 2;
        let r = 0, g = 0, b = 0;
        if (h < 60) { r = c; g = x; } else if (h < 120) { r = x; g = c; } else if (h < 180) { g = c; b = x; }
        else if (h < 240) { g = x; b = c; } else if (h < 300) { r = x; b = c; } else { r = c; b = x; }
        const to = v => Math.round((v + m) * 255).toString(16).padStart(2, '0');
        return '#' + to(r) + to(g) + to(b);
    }
    A.hsl = hsl;
    /* the colours a tier may use for one species: only `tones` shades exist on the weak consoles */
    A.colours = function (sp, tier) {
        const h = A.HUES[(sp.tint | 0) & 15], s = 58 + ((sp.id | 0) % 3) * 7, l = 50 + ((sp.id | 0) % 2) * 4;
        const few = tier.tones <= 2;
        return {
            ink: few ? '#101014' : hsl(h, 45, 13),
            dark: hsl(h, s, l - 20),
            base: hsl(h, s, l),
            light: few ? hsl(h, s, l + 18) : hsl(h, s, l + 16),
            accent: hsl((h + 150) % 360, 62, 56),
            accent2: few ? hsl((h + 150) % 360, 62, 56) : hsl((h + 40) % 360, 64, 62),
            eye: '#ffffff',
            tooth: '#f2efe2',
            glow: hsl((h + 180) % 360, 88, 66)
        };
    };

    /* ------------------------------------------------------------------ the feature set */
    const CLAMP = (v, a, b) => v < a ? a : v > b ? b : v;
    A.artOf = function (sp) {
        const base = M.artDefaults(sp), art = sp && sp.art;
        if (!art || typeof art !== 'object') return base;
        const out = {};
        for (const k of Object.keys(base)) out[k] = art[k] == null ? base[k] : (art[k] | 0);
        for (const k of ['eyes', 'horns', 'wings', 'tail', 'limbs', 'pattern', 'mouth', 'aura', 'size', 'bulk']) out[k] = CLAMP(out[k], 0, (M.ART_FEATURES[k] || []).length - 1);
        return out;
    };
    A.signature = sp => JSON.stringify(A.artOf(sp));

    /* ------------------------------------------------------------------ geometry helpers */
    const E = (x, y, rx, ry, fill, extra) => Object.assign({ t: 'ellipse', x: x, y: y, rx: rx, ry: ry, fill: fill }, extra || {});
    const R = (x, y, w, h, fill, extra) => Object.assign({ t: 'rect', x: x, y: y, w: w, h: h, fill: fill }, extra || {});
    const POLY = (pts, fill, extra) => Object.assign({ t: 'poly', pts: pts, fill: fill }, extra || {});
    const LINE = (x1, y1, x2, y2, stroke, lw, extra) => Object.assign({ t: 'line', x1: x1, y1: y1, x2: x2, y2: y2, stroke: stroke, lw: lw || 1.2 }, extra || {});

    /* where a body plan keeps its head, so eyes, horns and mouth land in the right place */
    function headOf(shape) {
        switch (shape) {
        case 1: return { x: 74, y: 44, rx: 15, ry: 14 };
        case 2: return { x: 50, y: 30, rx: 15, ry: 14 };
        case 3: return { x: 50, y: 30, rx: 14, ry: 13 };
        case 4: return { x: 62, y: 24, rx: 15, ry: 14 };
        case 5: return { x: 50, y: 28, rx: 14, ry: 14 };
        case 6: return { x: 50, y: 40, rx: 16, ry: 15 };
        case 7: return { x: 50, y: 26, rx: 13, ry: 12 };
        case 8: return { x: 50, y: 30, rx: 13, ry: 15 };
        case 9: return { x: 50, y: 36, rx: 17, ry: 16 };
        default: return { x: 50, y: 36, rx: 18, ry: 16 };
        }
    }
    A.headOf = headOf;

    /* ------------------------------------------------------------------ the part list */
    A.parts = function (P, sp, opts) {
        const o = opts || {}, tier = A.tier(o.tier), art = A.artOf(sp), C = A.colours(sp, tier);
        const out = [], add = x => { out.push(x); return x; };
        const shape = sp.shape | 0;
        const S = [0.9, 1, 1.08][art.size] || 1;
        const B = [0.9, 1, 1.14][art.bulk] || 1;
        const head = headOf(shape);
        const hx = 50 + (head.x - 50) * S, hy = head.y * S + (1 - S) * 8, hrx = head.rx * S, hry = head.ry * S;
        const base = C.base, dark = tier.shade >= 1 ? C.dark : C.base, light = tier.shade >= 2 ? C.light : C.base;

        /* ground shadow: GBA and up */
        if (tier.shadow) add(E(50, 90, 26 * S * B, 5, 'rgba(0,0,0,0.34)'));
        /* aura: DS and up */
        if (tier.glow >= 1 && art.aura) {
            add(E(50, 58, 40 * S, 38 * S, null, { stroke: C.glow, lw: 1.6, alpha: 0.45 }));
            if (tier.glow >= 2) add(E(50, 58, 45 * S, 43 * S, null, { stroke: C.glow, lw: 0.8, alpha: 0.22 }));
        }

        /* ---- body plan */
        if (shape === 4) {                                      /* serpent: stacked coils up and to the side */
            add(E(hx - 4, hy + 9, hrx, hry, base));
            for (let i = 0; i < 3; i++) add(E(hx - 6 - i * 2, hy + 20 + i * 13, (15 - i * 2) * S * B, (11 - i) * S, i & 1 ? C.accent : base, { alpha: 0.98 }));
            add(E(50, 82, 22 * S * B, 8 * S, dark));
        } else if (shape === 8) {                               /* crystal: shards */
            add(POLY([[50, 12], [70, 44], [58, 84], [42, 84], [30, 44]], base));
            add(POLY([[50, 12], [58, 84], [50, 88], [46, 84], [40, 44]], light, { alpha: 0.85 }));
            add(POLY([[30, 44], [22, 62], [34, 70]], C.accent, { alpha: 0.9 }));
            add(POLY([[70, 44], [78, 62], [66, 70]], C.accent, { alpha: 0.9 }));
        } else if (shape === 1) {                               /* quadruped */
            add(E(46, 62, 30 * S * B, 17 * S, base));
            add(E(hx, hy + 8, hrx, hry, base));
            for (const lx of [28, 42, 56, 68]) add(R(lx - 3, 70, 7 * B, 18 * S, dark));
            add(E(46, 72, 20 * S, 7 * S, light, { alpha: 0.5 }));
        } else if (shape === 2) {                               /* bird */
            add(E(50, 58, 22 * S * B, 26 * S, base));
            add(E(hx, hy, hrx, hry, base));
            add(POLY([[28, 50], [8, 40], [12, 66], [30, 70]], C.accent));
            add(POLY([[72, 50], [92, 40], [88, 66], [70, 70]], C.accent));
            add(POLY([[hx + hrx - 2, hy + 2], [hx + hrx + 12, hy + 6], [hx + hrx - 2, hy + 10]], C.tooth));
            add(R(44, 82, 4, 8, C.tooth)); add(R(54, 82, 4, 8, C.tooth));
        } else if (shape === 3) {                               /* insect: three segments, six legs */
            for (let i = 0; i < 3; i++) add(E(50, 30 + i * 20, (16 - i * 2) * S * B, (14 - i) * S, i & 1 ? C.accent : base));
            for (let i = 0; i < 3; i++) {
                add(LINE(34 - i * 2, 36 + i * 18, 16, 30 + i * 22, dark, 2));
                add(LINE(66 + i * 2, 36 + i * 18, 84, 30 + i * 22, dark, 2));
            }
        } else if (shape === 5) {                               /* humanoid */
            add(POLY([[38, 44], [62, 44], [68, 84], [32, 84]], base));
            add(E(hx, hy + 4, hrx, hry, base));
            add(R(22, 48, 10 * B, 26, dark)); add(R(68, 48, 10 * B, 26, dark));
            add(R(38, 84, 10 * B, 10, dark)); add(R(52, 84, 10 * B, 10, dark));
            add(E(50, 66, 14 * S, 12 * S, light, { alpha: 0.45 }));
        } else if (shape === 6) {                               /* floating */
            add(E(50, 58, 22 * S * B, 24 * S, base));
            add(E(hx, hy + 6, hrx, hry, base));
            add(POLY([[36, 80], [44, 94], [50, 80]], C.accent, { alpha: 0.9 }));
            add(POLY([[50, 80], [56, 96], [62, 80]], C.accent, { alpha: 0.75 }));
            if (tier.shade >= 2) add(E(44, 48, 9 * S, 11 * S, light, { alpha: 0.5 }));
        } else if (shape === 7) {                               /* hulking */
            add(POLY([[26, 40], [74, 40], [82, 86], [18, 86]], base));
            add(E(hx, hy + 2, hrx, hry, base));
            add(E(20, 54, 14 * S * B, 20 * S, dark)); add(E(80, 54, 14 * S * B, 20 * S, dark));
            add(R(30, 84, 16 * B, 10, dark)); add(R(54, 84, 16 * B, 10, dark));
            add(E(50, 64, 20 * S, 14 * S, light, { alpha: 0.35 }));
        } else if (shape === 9) {                               /* masked */
            add(E(50, 66, 25 * S * B, 24 * S, base));
            add(E(hx, hy, hrx + 3, hry + 2, dark));
            add(E(hx, hy, hrx - 2, hry - 1, C.accent2, { alpha: 0.9 }));
            add(R(hx - hrx + 4, hy - 2, 2 * hrx - 8, 3, C.ink, { alpha: 0.6 }));
        } else {                                                /* blob */
            add(E(50, 62, 27 * S * B, 24 * S, base));
            add(E(hx, hy + 6, hrx + 2, hry, base));
        }

        /* ---- bulk shading and rim, in the order the tiers unlock it */
        if (tier.shade >= 1) add(E(50, 78, 24 * S * B, 8 * S, dark, { alpha: 0.5 }));
        if (tier.shade >= 2) add(E(50, 68, 18 * S, 9 * S, light, { alpha: 0.32 }));
        if (tier.shade >= 3) add(E(58, 54, 20 * S, 20 * S, light, { alpha: 0.22 }));

        /* ---- pattern */
        if (art.pattern && tier.tones >= 3) {
            if (art.pattern === 1) for (let i = 0; i < 3; i++) add(R(32, 52 + i * 10, 36 * B, 3, C.accent2, { alpha: 0.7 }));
            else if (art.pattern === 2) for (let i = 0; i < 4; i++) add(E(38 + (i % 2) * 20, 52 + i * 9, 4, 4, C.accent, { alpha: 0.75 }));
            else if (art.pattern === 3) add(E(50, 70, 14 * S, 12 * S, light, { alpha: 0.75 }));
            else if (art.pattern === 4) for (let i = 0; i < 3; i++) add(LINE(36 + i * 8, 46 + i * 10, 52 + i * 8, 60 + i * 8, C.ink, 1, { alpha: 0.5 }));
            else if (art.pattern === 5) for (let i = 0; i < 3; i++) add(E(38 + i * 12, 62 + (i % 2) * 8, 2.5, 2.5, C.glow, { alpha: 0.9 }));
        }

        /* ---- tail, wings, limbs */
        if (art.tail && tier.tones >= 2) {
            if (art.tail === 1) add(LINE(72, 70, 92, 56, dark, 2));
            else if (art.tail === 2) add(E(80, 64, 11 * S, 11 * S, C.accent, { alpha: 0.9 }));
            else if (art.tail === 3) add(POLY([[72, 70], [92, 62], [80, 80]], C.accent2));
            else add(POLY([[72, 68], [94, 56], [88, 76], [78, 74]], dark));
        }
        if (art.wings && tier.tones >= 2 && shape !== 2) {
            if (art.wings === 1) { add(POLY([[30, 52], [14, 42], [18, 62]], C.accent2)); add(POLY([[70, 52], [86, 42], [82, 62]], C.accent2)); }
            else if (art.wings === 2) {
                add(POLY([[30, 50], [6, 34], [10, 66]], C.accent)); add(POLY([[70, 50], [94, 34], [90, 66]], C.accent));
                if (tier.shade >= 2) { add(LINE(24, 48, 10, 40, C.ink, 1, { alpha: 0.6 })); add(LINE(76, 48, 90, 40, C.ink, 1, { alpha: 0.6 })); }
            } else if (art.wings === 3) { add(POLY([[30, 48], [4, 40], [16, 58], [8, 70], [30, 66]], C.accent2)); add(POLY([[70, 48], [96, 40], [84, 58], [92, 70], [70, 66]], C.accent2)); }
            else { add(POLY([[34, 44], [18, 26], [30, 54]], C.glow, { alpha: 0.85 })); add(POLY([[66, 44], [82, 26], [70, 54]], C.glow, { alpha: 0.85 })); }
        }
        if (art.limbs) {
            if (art.limbs === 1) { add(R(26, 58, 6 * B, 16, dark)); add(R(68, 58, 6 * B, 16, dark)); }
            else if (art.limbs === 2) { add(R(38, 74, 8 * B, 12, dark)); add(R(54, 74, 8 * B, 12, dark)); }
            else if (art.limbs === 3) for (let i = 0; i < 3; i++) { add(LINE(34, 44 + i * 12, 20, 38 + i * 14, dark, 1.6)); add(LINE(66, 44 + i * 12, 80, 38 + i * 14, dark, 1.6)); }
            else for (let i = 0; i < 3; i++) add(LINE(40 + i * 10, 78, 34 + i * 12, 92, C.accent, 1.6, { alpha: 0.85 }));
        }

        /* ---- horns, on the head */
        if (art.horns && tier.tones >= 2) {
            if (art.horns === 1) { add(POLY([[hx - 8, hy - hry], [hx - 12, hy - hry - 12], [hx - 2, hy - hry + 2]], C.tooth)); add(POLY([[hx + 8, hy - hry], [hx + 12, hy - hry - 12], [hx + 2, hy - hry + 2]], C.tooth)); }
            else if (art.horns === 2) for (let i = -1; i <= 1; i++) add(POLY([[hx + i * 9 - 2, hy - hry], [hx + i * 9, hy - hry - 11 - (i === 0 ? 4 : 0)], [hx + i * 9 + 3, hy - hry]], C.accent2));
            else if (art.horns === 3) add(POLY([[hx - 3, hy - hry], [hx + 1, hy - hry - 18], [hx + 4, hy - hry]], C.tooth));
            else { add(LINE(hx - 10, hy - hry + 2, hx - 18, hy - hry - 12, C.tooth, 2)); add(LINE(hx - 16, hy - hry - 8, hx - 22, hy - hry - 14, C.tooth, 1.6)); add(LINE(hx + 10, hy - hry + 2, hx + 18, hy - hry - 12, C.tooth, 2)); add(LINE(hx + 16, hy - hry - 8, hx + 22, hy - hry - 14, C.tooth, 1.6)); }
        }

        /* ---- eyes and mouth */
        const ey = hy - 1;
        if (art.eyes === 0) { add(E(hx - hrx * 0.4, ey, 2.2, 2.2, C.ink)); add(E(hx + hrx * 0.4, ey, 2.2, 2.2, C.ink)); }
        else if (art.eyes === 1) {
            add(E(hx - hrx * 0.42, ey, 4.6, 5, C.eye)); add(E(hx + hrx * 0.42, ey, 4.6, 5, C.eye));
            add(E(hx - hrx * 0.42 + 1, ey + 1, 2.2, 2.6, C.ink)); add(E(hx + hrx * 0.42 + 1, ey + 1, 2.2, 2.6, C.ink));
        } else if (art.eyes === 2) {
            add(E(hx - hrx * 0.45, ey, 4, 2, C.eye)); add(E(hx + hrx * 0.45, ey, 4, 2, C.eye));
            add(E(hx - hrx * 0.45, ey, 1.4, 2, C.ink)); add(E(hx + hrx * 0.45, ey, 1.4, 2, C.ink));
        } else if (art.eyes === 3) {
            for (let i = 0; i < 5; i++) {
                const ex = hx + ((i % 3) - 1) * hrx * 0.5, yy = ey + (i > 2 ? 6 : 0);
                add(E(ex, yy, 2.6, 2.6, C.glow)); add(E(ex, yy, 1.1, 1.1, C.ink));
            }
        } else if (art.eyes === 4) {
            add(E(hx, ey, 7, 7, C.eye)); add(E(hx, ey, 3.4, 4.2, C.ink)); add(E(hx - 1, ey - 2, 1.4, 1.4, C.eye));
        } else {
            add(E(hx - hrx * 0.4, ey, 3.6, 3.6, C.glow, { alpha: 0.9 })); add(E(hx + hrx * 0.4, ey, 3.6, 3.6, C.glow, { alpha: 0.9 }));
            add(E(hx - hrx * 0.4, ey, 1.6, 1.6, C.eye)); add(E(hx + hrx * 0.4, ey, 1.6, 1.6, C.eye));
        }
        if (art.mouth === 1) add(LINE(hx - 3, hy + 6, hx + 3, hy + 6, C.ink, 1.2));
        else if (art.mouth === 2) add(E(hx, hy + 7, 6, 3.4, C.ink));
        else if (art.mouth === 3) {
            add(E(hx, hy + 7, 7, 4, C.ink));
            add(POLY([[hx - 6, hy + 5], [hx - 4, hy + 10], [hx - 2, hy + 5]], C.tooth));
            add(POLY([[hx + 2, hy + 5], [hx + 4, hy + 10], [hx + 6, hy + 5]], C.tooth));
        }

        /* ---- the extras the strong consoles can afford */
        if (tier.shade >= 4) add(E(42, 46, 8 * S, 6 * S, C.eye, { alpha: 0.18 }));
        if (tier.sparkle >= 1) for (let i = 0; i < 3; i++) add(E(24 + i * 26, 20 + (i % 2) * 10, 1.8, 1.8, C.glow, { alpha: 0.8 }));
        if (tier.sparkle >= 2) for (let i = 0; i < 4; i++) add(E(18 + i * 22, 84 - (i % 2) * 6, 1.4, 1.4, C.light, { alpha: 0.7 }));
        if (tier.texture) for (let i = 0; i < 8; i++) add(E(28 + ((i * 37) % 44), 40 + ((i * 53) % 40), 1.1, 1.1, C.ink, { alpha: 0.18 }));
        /* ---- the accessory that comes with a fitted part */
        if (sp.partMark) partMark(add, tier, S, B, C, hx, hy, hrx, hry, sp.partMark);
        return out;
    };

    /* What a monster looks like right now: its species art, overridden by whatever part it is wearing.
       A part can change the eyes, horns, wings, aura, pattern and even the palette, and it draws a mark. */
    A.look = function (P, mon) {
        if (!mon) return null;
        const m = M.normalize(P), sp = (m.monsters || []).find(x => x.id === mon.species) || (m.monsters || [])[0];
        if (!sp) return null;
        const out = Object.assign({}, sp, { art: Object.assign({}, sp.art || M.artDefaults(sp)) });
        const part = mon.part ? (((m.care || {}).parts) || []).find(p => p.id === mon.part) : null;
        if (!part) return out;
        const look = part.look || {};
        for (const k of ['eyes', 'horns', 'wings', 'aura', 'pattern']) if (look[k] != null && look[k] >= 0) out.art[k] = look[k] | 0;
        if (look.tint != null && look.tint >= 0) out.tint = look.tint | 0;
        out.partMark = part.mark || '';
        out.partName = part.name || '';
        out.partId = part.id | 0;
        return out;
    };
    /* the accessory a part draws: a plate on the shoulder, a ring, a crown, a visor */
    function partMark(add, tier, S, B, C, hx, hy, hrx, hry) {
        const mk = arguments[9];
        if (!mk) return;
        if (mk === 'ring') {
            add(E(50, 58, 33 * S, 27 * S, null, { stroke: C.accent, lw: 2.2 * S, alpha: 0.55 }));
        } else if (mk === 'plate') {
            add(E(hx - 16 * S, hy + 26 * S, 9 * S * B, 7 * S, C.light, { alpha: 0.92 }));
            add(E(hx + 16 * S, hy + 26 * S, 9 * S * B, 7 * S, C.light, { alpha: 0.92 }));
        } else if (mk === 'crown') {
            for (let i = -1; i <= 1; i++) add(POLY([[hx + i * 7 * S - 3, hy - hry], [hx + i * 7 * S, hy - hry - 9 * S - (i === 0 ? 4 : 0)], [hx + i * 7 * S + 3, hy - hry]], C.accent));
        } else if (mk === 'visor') {
            add(R(hx - hrx * 0.85, hy - 3.5 * S, hrx * 1.7, 4 * S, C.glow, { alpha: 0.8 }));
        }
    }
    /* ------------------------------------------------------------------ drawing */
    A.draw = function (ctx, P, sp, opts) {
        const o = opts || {}, tier = A.tier(o.tier), box = o.size || tier.px;
        const x0 = o.x == null ? 0 : o.x, y0 = o.y == null ? 0 : o.y, k = box / 100;
        if (!ctx) return 0;
        const parts = A.parts(P, sp, { tier: tier.id });
        ctx.save();
        ctx.translate(x0, y0);
        ctx.scale(k, k);
        for (const p of parts) {
            ctx.globalAlpha = p.alpha == null ? 1 : p.alpha;
            if (p.t === 'ellipse') {
                ctx.beginPath(); ctx.ellipse(p.x, p.y, Math.max(0.2, p.rx), Math.max(0.2, p.ry), 0, 0, Math.PI * 2);
                if (p.fill) { ctx.fillStyle = p.fill; ctx.fill(); }
                if (p.stroke) { ctx.strokeStyle = p.stroke; ctx.lineWidth = p.lw || 1; ctx.stroke(); }
            } else if (p.t === 'rect') {
                ctx.fillStyle = p.fill; ctx.fillRect(p.x, p.y, p.w, p.h);
            } else if (p.t === 'poly') {
                ctx.beginPath(); p.pts.forEach((pt, i) => i ? ctx.lineTo(pt[0], pt[1]) : ctx.moveTo(pt[0], pt[1])); ctx.closePath();
                if (p.fill) { ctx.fillStyle = p.fill; ctx.fill(); }
                if (p.stroke) { ctx.strokeStyle = p.stroke; ctx.lineWidth = p.lw || 1; ctx.stroke(); }
            } else if (p.t === 'line') {
                ctx.beginPath(); ctx.moveTo(p.x1, p.y1); ctx.lineTo(p.x2, p.y2);
                ctx.strokeStyle = p.stroke; ctx.lineWidth = p.lw || 1; ctx.stroke();
            }
        }
        ctx.restore();
        return parts.length;
    };
    /* a fresh canvas at a tier's own resolution (browser only; the tests read parts instead) */
    A.canvas = function (P, sp, opts) {
        const o = opts || {}, tier = A.tier(o.tier), size = o.size || tier.px;
        if (typeof document === 'undefined') return null;
        const c = document.createElement('canvas');
        c.width = size; c.height = size;
        A.draw(c.getContext('2d'), P, sp, { tier: tier.id, size: size });
        return c;
    };

    /* ------------------------------------------------------------------ preflight for the Monsters tab */
    A.verify = function (P) {
        const m = M.normalize(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        const feats = Object.keys(M.ART_FEATURES);
        const bad = m.monsters.filter(s => feats.some(k => !(s.art && s.art[k] != null && s.art[k] >= 0 && s.art[k] < M.ART_FEATURES[k].length)));
        add('features', 'Every species has a full feature set', bad.length ? 'fail' : 'pass', bad.length ? bad.length + ' species are missing an art field.' : 'All ' + m.monsters.length + ' have eyes, horns, wings, tail, limbs, pattern, mouth, aura, size and bulk.');
        const sigs = new Set(m.monsters.map(s => A.signature(s)));
        add('unique', 'Every species has its own look', sigs.size === m.monsters.length ? 'pass' : 'warn',
            sigs.size + ' of ' + m.monsters.length + ' distinct looks' + (sigs.size === m.monsters.length ? '.' : '; the Surprise me button or a feature change separates the rest.'));
        const combos = new Set(m.monsters.map(s => (s.shape | 0) + '/' + (s.tint | 0)));
        add('console', 'Console silhouettes are distinct', combos.size >= 120 ? 'pass' : 'warn', combos.size + ' distinct body-plan/palette pairs for ' + m.monsters.length + ' species (10 plans x 16 palettes = 160 maximum).');
        return { ok: !out.some(c => c.status === 'fail'), checks: out };
    };

    root.NRMonArt = A;
    if (typeof module !== 'undefined' && module.exports) module.exports = A;
})(typeof window !== 'undefined' ? window : globalThis);
