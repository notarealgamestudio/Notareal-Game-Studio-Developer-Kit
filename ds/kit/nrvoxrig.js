/* nrvoxrig.js - build a 3D character the way the studio's players think about it: draw a skeleton, say how far each joint may
   turn, paint the body pixel by pixel in small blocks around the bones, then use it as a hero, enemy or object in the 3D engines
   (Nintendo 64, PlayStation, PC / Xbox). It extends the sprite3d model (kit/nrsprite3d.js) without changing it:
     m.limits  { jointId: {x:[lo,hi], y:[lo,hi], z:[lo,hi]} }   radians; every pose is clamped to these
     m.palette [[r,g,b], ...]  up to 32 colours; index 0 is "empty"
     m.voxels  [{ id, name, bone, pos:[x,y,z], cell, size:[nx,ny,nz], cells:{"i,j,k": paletteIndex} }]
     m.clips   [{ id, name, loop, ms, keys:[{ t, rots:{jointId:{x,y,z}} }] }]   your own animations (or baked from the built-in motions)
   bake(m) turns the painted voxels into ordinary sprite3d boxes (merged runs of one colour), so every renderer that draws a
   sprite3d model draws these too. exportRig(m) writes the compact RIG1 binary the C engines read (docs/RIG_FORMAT.md). */
(function (root) {
    'use strict';
    const V = {}, node = typeof require === 'function' && typeof module !== 'undefined';
    const S = node ? require('./nrsprite3d.js') : root.NRSprite3D;
    const PI = Math.PI, clamp = (v, a, b) => Math.max(a, Math.min(b, v));
    /* what each platform can hold per model; read from the platform profile when there is one */
    V.BUDGET = { n64: { boxes: 160, joints: 24, clips: 8 }, psx: { boxes: 200, joints: 24, clips: 8 }, ds: { boxes: 120, joints: 20, clips: 6 }, pc: { boxes: 2000, joints: 64, clips: 32 } };
    V.PALETTE = [null, [30, 24, 20], [92, 60, 40], [196, 140, 100], [236, 196, 160], [240, 240, 240], [150, 150, 160], [60, 60, 70], [200, 40, 40], [240, 120, 40], [240, 210, 60], [70, 170, 70], [40, 120, 200], [30, 50, 120], [140, 70, 170], [230, 120, 170]];
    /* ---- joint limits ---- */
    const LIM = [
        [/hip/i, { x: [-1.6, 1.2], y: [-.7, .7], z: [-.8, .8] }], [/knee/i, { x: [-.1, 2.6], y: [-.2, .2], z: [-.1, .1] }], [/foot|ankle/i, { x: [-.9, .9], y: [-.4, .4], z: [-.4, .4] }],
        [/shoulder/i, { x: [-3.1, 3.1], y: [-1.4, 1.4], z: [-2.4, 2.4] }], [/elbow/i, { x: [-.3, 2.6], y: [-.3, .3], z: [-.1, .1] }], [/hand|wrist/i, { x: [-.9, .9], y: [-.6, .6], z: [-.6, .6] }],
        [/neck/i, { x: [-.5, .6], y: [-.9, .9], z: [-.3, .3] }], [/head/i, { x: [-.7, .8], y: [-1.3, 1.3], z: [-.5, .5] }], [/chest|spine|torso/i, { x: [-.5, .7], y: [-.8, .8], z: [-.4, .4] }],
        [/hips|pelvis|root/i, { x: [-.6, .6], y: [-.9, .9], z: [-.4, .4] }], [/tail|wing/i, { x: [-1.2, 1.2], y: [-1.2, 1.2], z: [-1.2, 1.2] }]];
    V.defaultLimit = id => { for (const [re, l] of LIM) if (re.test(id)) return { x: l.x.slice(), y: l.y.slice(), z: l.z.slice() }; return { x: [-1.2, 1.2], y: [-1.2, 1.2], z: [-1.2, 1.2] }; };
    V.ensure = m => {
        if (!m.limits) m.limits = {}; for (const j of m.joints || []) if (!m.limits[j.id]) m.limits[j.id] = V.defaultLimit(j.id);
        if (!Array.isArray(m.palette) || !m.palette.length) m.palette = V.PALETTE.map(c => c && c.slice());
        if (!Array.isArray(m.voxels)) m.voxels = []; if (!Array.isArray(m.clips)) m.clips = [];
        return m;
    };
    V.setLimit = (m, joint, axis, lo, hi) => { V.ensure(m); if (!m.limits[joint]) throw new Error('no joint "' + joint + '"'); if (!['x', 'y', 'z'].includes(axis)) throw new Error('axis must be x, y or z'); lo = +lo; hi = +hi; if (!(lo <= hi)) throw new Error('the lowest angle must not be above the highest'); m.limits[joint][axis] = [clamp(lo, -PI, PI), clamp(hi, -PI, PI)]; return m.limits[joint][axis]; };
    V.clampRot = (m, joint, r) => { const l = (m.limits && m.limits[joint]) || V.defaultLimit(joint); return { x: clamp(+r.x || 0, l.x[0], l.x[1]), y: clamp(+r.y || 0, l.y[0], l.y[1]), z: clamp(+r.z || 0, l.z[0], l.z[1]) }; };
    V.clampPose = (m, rots) => { const o = {}; for (const id of Object.keys(rots || {})) o[id] = V.clampRot(m, id, rots[id]); return o; };
    /* the built-in motions (walk, idle, attack, ...) with every angle held inside the limits */
    V.pose = (m, actor, opts) => { const p = S.pose(m, actor, opts); p.rots = V.clampPose(m, p.rots); return p; };
    /* ---- clips: your own animations ---- */
    V.newClip = (m, name, ms, loop) => { V.ensure(m); const c = { id: 'clip_' + (m.clips.length + 1), name: name || 'Move ' + (m.clips.length + 1), loop: loop !== false, ms: ms || 800, keys: [{ t: 0, rots: {} }] }; m.clips.push(c); return c; };
    V.setKey = (m, clip, t, joint, rot) => { const c = typeof clip === 'string' ? m.clips.find(x => x.id === clip) : clip; if (!c) throw new Error('no such clip'); let k = c.keys.find(x => x.t === t); if (!k) { k = { t, rots: {} }; c.keys.push(k); c.keys.sort((a, b) => a.t - b.t); } k.rots[joint] = V.clampRot(m, joint, rot); return k.rots[joint]; };
    V.sample = (m, clip, tMs) => {
        const c = typeof clip === 'string' ? m.clips.find(x => x.id === clip) : clip; if (!c || !c.keys.length) return {};
        const T = c.loop ? ((tMs % c.ms) + c.ms) % c.ms : clamp(tMs, 0, c.ms), keys = c.keys; let a = keys[keys.length - 1], b = keys[0], span = 0;
        for (let i = 0; i < keys.length; i++) if (keys[i].t <= T) a = keys[i];
        const ia = keys.indexOf(a); b = keys[ia + 1] || (c.loop ? keys[0] : a); const tb = ia + 1 < keys.length ? b.t : (c.loop ? c.ms : a.t); span = tb - a.t; const f = span > 0 ? clamp((T - a.t) / span, 0, 1) : 0;
        const out = {}, ids = new Set([...Object.keys(a.rots), ...Object.keys(b.rots)]);
        for (const id of ids) { const ra = a.rots[id] || { x: 0, y: 0, z: 0 }, rb = b.rots[id] || { x: 0, y: 0, z: 0 }; out[id] = V.clampRot(m, id, { x: ra.x + (rb.x - ra.x) * f, y: ra.y + (rb.y - ra.y) * f, z: ra.z + (rb.z - ra.z) * f }); }
        return out;
    };
    /* sample one of the built-in motions around a whole cycle into a clip, so engines need no motion code of their own */
    V.bakeMotion = (m, motion, keys) => {
        V.ensure(m); keys = keys || 8; const c = { id: 'motion_' + motion, name: motion, loop: !['attack', 'kick', 'jump', 'wave'].includes(motion) ? true : true, ms: motion === 'run' ? 500 : motion === 'idle' || motion === 'float' ? 2000 : 800, keys: [] };
        for (let i = 0; i < keys; i++) { const ph = (i / keys) * 2 * PI, p = V.pose(m, { speed: 1, t: (i / keys) * (c.ms / 1000) }, { motion, phase: ph, t: (i / keys) * (c.ms / 1000) }); c.keys.push({ t: Math.round(i / keys * c.ms), rots: p.rots }); }
        const at = m.clips.findIndex(x => x.id === c.id); if (at >= 0) m.clips[at] = c; else m.clips.push(c); return c;
    };
    /* ---- voxel painting ---- */
    V.newPart = (m, o) => { V.ensure(m); o = o || {}; const bone = o.bone || (m.joints[0] && m.joints[0].id); if (!S.joint(m, bone)) throw new Error('no bone "' + bone + '"'); const size = (o.size || [8, 8, 8]).map(v => clamp(Math.round(v), 1, 16)), j = S.joint(m, bone);
        const p = { id: o.id || 'part_' + (m.voxels.length + 1), name: o.name || 'Part ' + (m.voxels.length + 1), bone, pos: (o.pos || [j.x, j.y, j.z]).map(Number), cell: o.cell || .04, size, cells: {} }; m.voxels.push(p); return p; };
    const key = (i, j, k) => i + ',' + j + ',' + k, inside = (p, i, j, k) => i >= 0 && j >= 0 && k >= 0 && i < p.size[0] && j < p.size[1] && k < p.size[2];
    V.paint = (m, part, i, j, k, ci, opt) => {
        const p = typeof part === 'string' ? m.voxels.find(x => x.id === part) : part; if (!p) throw new Error('no such part'); ci = Math.round(ci);
        if (ci < 0 || ci >= m.palette.length) throw new Error('colour ' + ci + ' is not in the palette'); const put = (a, b, c) => { if (!inside(p, a, b, c)) return false; if (ci === 0) delete p.cells[key(a, b, c)]; else p.cells[key(a, b, c)] = ci; return true; };
        const ok = put(i, j, k); if (opt && opt.mirrorX) put(p.size[0] - 1 - i, j, k); return ok;
    };
    V.erase = (m, part, i, j, k, opt) => V.paint(m, part, i, j, k, 0, opt);
    V.fillBox = (m, part, a, b, ci) => { const p = typeof part === 'string' ? m.voxels.find(x => x.id === part) : part; let n = 0; for (let i = Math.min(a[0], b[0]); i <= Math.max(a[0], b[0]); i++) for (let j = Math.min(a[1], b[1]); j <= Math.max(a[1], b[1]); j++) for (let k = Math.min(a[2], b[2]); k <= Math.max(a[2], b[2]); k++) if (V.paint(m, p, i, j, k, ci)) n++; return n; };
    V.count = p => Object.keys(p.cells).length;
    V.mirrorPart = (m, part) => { const p = typeof part === 'string' ? m.voxels.find(x => x.id === part) : part; const flip = id => /L$/.test(id) ? id.replace(/L$/, 'R') : /R$/.test(id) ? id.replace(/R$/, 'L') : null; const bone = flip(p.bone); if (!bone || !S.joint(m, bone)) throw new Error('"' + p.bone + '" has no left/right partner bone'); const q = V.newPart(m, { bone, name: p.name.replace(/Left|Right/, s => s === 'Left' ? 'Right' : 'Left') + ' (mirror)', size: p.size, pos: [-p.pos[0], p.pos[1], p.pos[2]], cell: p.cell }); for (const k of Object.keys(p.cells)) { const [i, j, kk] = k.split(',').map(Number); q.cells[key(p.size[0] - 1 - i, j, kk)] = p.cells[k]; } return q; };
    /* greedy merge of same-colour cells into the fewest boxes (x runs, then y, then z) */
    V.toBoxes = (m, part) => {
        const p = typeof part === 'string' ? m.voxels.find(x => x.id === part) : part, used = new Set(), out = [], [nx, ny, nz] = p.size, c = p.cell;
        for (let k = 0; k < nz; k++) for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) {
            const kk = key(i, j, k), col = p.cells[kk]; if (!col || used.has(kk)) continue;
            let w = 1; while (i + w < nx && p.cells[key(i + w, j, k)] === col && !used.has(key(i + w, j, k))) w++;
            let h = 1; grow: while (j + h < ny) { for (let a = 0; a < w; a++) { const q = key(i + a, j + h, k); if (p.cells[q] !== col || used.has(q)) break grow; } h++; }
            let d = 1; grow2: while (k + d < nz) { for (let b = 0; b < h; b++) for (let a = 0; a < w; a++) { const q = key(i + a, j + b, k + d); if (p.cells[q] !== col || used.has(q)) break grow2; } d++; }
            for (let dk = 0; dk < d; dk++) for (let b = 0; b < h; b++) for (let a = 0; a < w; a++) used.add(key(i + a, j + b, k + dk));
            const cen = [p.pos[0] + (i + (w - 1) / 2 - (nx - 1) / 2) * c, p.pos[1] + (j + (h - 1) / 2 - (ny - 1) / 2) * c, p.pos[2] + (k + (d - 1) / 2 - (nz - 1) / 2) * c];
            out.push({ bone: p.bone, pos: cen.map(v => +v.toFixed(4)), size: [w * c, h * c, d * c].map(v => +v.toFixed(4)), color: (m.palette[col] || [200, 200, 200]).slice(0, 3), name: p.name, from: p.id });
        }
        return out;
    };
    /* replace every painted box in m.blocks with a fresh set from the voxels; boxes you placed by hand are kept */
    V.bake = m => { V.ensure(m); m.blocks = (m.blocks || []).filter(b => !b.from); let n = 0; for (const p of m.voxels) for (const b of V.toBoxes(m, p)) { b.id = 'vox_' + p.id + '_' + (n++); m.blocks.push(b); } return n; };
    /* ---- budgets ---- */
    V.budget = (m, platform) => {
        const B = V.BUDGET[platform]; if (!B) throw new Error('unknown platform "' + platform + '"'); const warnings = [], boxes = (m.blocks || []).length, joints = (m.joints || []).length, clips = (m.clips || []).length;
        if (boxes > B.boxes) warnings.push('This model has ' + boxes + ' boxes; ' + platform.toUpperCase() + ' runs best under ' + B.boxes + '. Paint with bigger blocks or fewer separate colours (same-colour neighbours merge into one box).');
        if (joints > B.joints) warnings.push('It has ' + joints + ' joints; the limit on ' + platform.toUpperCase() + ' is ' + B.joints + '.'); if (clips > B.clips) warnings.push('It has ' + clips + ' animations; the limit on ' + platform.toUpperCase() + ' is ' + B.clips + '.');
        return { ok: !warnings.length, boxes, joints, clips, limit: B, warnings };
    };
    /* ---- RIG1 binary (see docs/RIG_FORMAT.md) ---- */
    V.ANG = 40;      // angle unit: 1/40 radian in an i8
    const rgb555 = c => ((c[0] >> 3) & 31) | (((c[1] >> 3) & 31) << 5) | (((c[2] >> 3) & 31) << 10);
    V.exportRig = (m, opt) => {
        V.ensure(m); opt = opt || {}; const J = m.joints, jidx = {}; J.forEach((j, i) => jidx[j.id] = i); const boxes = m.blocks || [];
        if (J.length > 63) throw new Error('too many joints for the RIG1 format (63 maximum)'); if (boxes.length > 4000) throw new Error('too many boxes for the RIG1 format (4000 maximum)');
        const clips = (opt.clips || m.clips).slice(0, 15), mm = v => clamp(Math.round(v * 1000), -32768, 32767), a8 = v => clamp(Math.round(v * V.ANG), -127, 127);
        const bytes = []; const u8 = v => bytes.push(v & 255), u16 = v => { bytes.push(v & 255, (v >> 8) & 255); }, i16 = v => u16(v & 0xffff);
        [...'RIG1'].forEach(c => u8(c.charCodeAt(0))); u8(1); u8(J.length); u16(boxes.length); u8(clips.length); u8(0); u16(mm(m.height || 1.8) & 0xffff);
        for (const j of J) { u8(j.parent == null ? 255 : jidx[j.parent]); u8(0); i16(mm(j.x)); i16(mm(j.y)); i16(mm(j.z)); const l = m.limits[j.id]; for (const ax of ['x', 'y', 'z']) u8(a8(l[ax][0])); for (const ax of ['x', 'y', 'z']) u8(a8(l[ax][1])); }
        for (const b of boxes) { u8(jidx[b.bone] === undefined ? 0 : jidx[b.bone]); u8(0); i16(mm(b.pos[0])); i16(mm(b.pos[1])); i16(mm(b.pos[2])); u16(Math.max(1, mm(b.size[0]))); u16(Math.max(1, mm(b.size[1]))); u16(Math.max(1, mm(b.size[2]))); u16(rgb555(b.color)); }
        for (const c of clips) { const nm = (c.name || c.id).slice(0, 8); for (let i = 0; i < 8; i++) u8(i < nm.length ? nm.charCodeAt(i) : 0); u8(c.keys.length); u8(c.loop ? 1 : 0); u16(c.ms); for (const k of c.keys) { u16(k.t); for (const j of J) { const r = V.clampRot(m, j.id, (k.rots && k.rots[j.id]) || {}); u8(a8(r.x)); u8(a8(r.y)); u8(a8(r.z)); } } }
        return Uint8Array.from(bytes);
    };
    /* reader used by tests and by the studio preview; the C engines implement the same layout */
    V.parseRig = u8 => {
        const dv = new DataView(u8.buffer, u8.byteOffset, u8.length); if (String.fromCharCode(u8[0], u8[1], u8[2], u8[3]) !== 'RIG1') throw new Error('not a RIG1 file');
        const nj = u8[5], nb = dv.getUint16(6, true), nc = u8[8], rig = { height: dv.getInt16(10, true) / 1000, joints: [], boxes: [], clips: [] }, s8 = o => (u8[o] << 24) >> 24; let p = 12;
        for (let i = 0; i < nj; i++) { rig.joints.push({ parent: u8[p] === 255 ? -1 : u8[p], x: dv.getInt16(p + 2, true), y: dv.getInt16(p + 4, true), z: dv.getInt16(p + 6, true), lo: [s8(p + 8), s8(p + 9), s8(p + 10)], hi: [s8(p + 11), s8(p + 12), s8(p + 13)] }); p += 14; }
        for (let i = 0; i < nb; i++) { rig.boxes.push({ joint: u8[p], x: dv.getInt16(p + 2, true), y: dv.getInt16(p + 4, true), z: dv.getInt16(p + 6, true), w: dv.getUint16(p + 8, true), h: dv.getUint16(p + 10, true), d: dv.getUint16(p + 12, true), col: dv.getUint16(p + 14, true) }); p += 16; }
        for (let c = 0; c < nc; c++) { const name = String.fromCharCode(...u8.subarray(p, p + 8)).replace(/\0+$/, ''), nk = u8[p + 8], loop = u8[p + 9], ms = dv.getUint16(p + 10, true); p += 12; const keys = []; for (let k = 0; k < nk; k++) { const t = dv.getUint16(p, true); p += 2; const rots = []; for (let j = 0; j < nj; j++) { rots.push([s8(p), s8(p + 1), s8(p + 2)]); p += 3; } keys.push({ t, rots }); } rig.clips.push({ name, loop, ms, keys }); }
        return rig;
    };
    if (typeof module !== 'undefined') module.exports = V; else root.NRVoxRig = V;
})(typeof window !== 'undefined' ? window : globalThis);
