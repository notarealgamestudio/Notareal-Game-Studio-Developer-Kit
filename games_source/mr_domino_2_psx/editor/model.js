/* Mr. Domino 2 stage editor model: schema helpers, track sampling and validation.
 * This file has no DOM code, so Node tests can load it and the browser editor uses the same rules as the
 * real Python generators (tools/make_track.py and tools/stage_data.py). */
(function (root) {
    'use strict';
    const M = {};
    const STEP = 32, MAXGAD = 12, MAXBR = 4, NTILE = 32, N_RANKS = 8, N_RIVALS = 10;
    const RANKWORD = ['TOWN', 'CITY', 'COUNTY', 'COUNTRY', 'U.S.', 'WORLD', 'EARTH', 'UNIVERSE'];
    const TEXT_CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,'!?-:/&+";
    const ASSET_RE = /^(?:[A-Z0-9]{1,6}\\)?[A-Z0-9]{1,8}\.[A-Z0-9]{1,3}$/;
    const TILE_KINDS = [
        { id: 'recover', name: 'Recover', color: '#f4f4f4', note: 'Refills stamina to full' },
        { id: 'reset', name: 'Reset', color: '#e8c83c', note: 'Wipes the line and all fired tricks' },
        { id: 'accel', name: 'Accel', color: '#3cb4e8', note: 'Temporary speed up' },
        { id: 'decel', name: 'Decel', color: '#e8564a', note: 'Temporary slow down' },
        { id: 'hint', name: 'Hint', color: '#4ae8d8', note: 'Links the chain across a gap' },
        { id: 'stall', name: 'Stall', color: '#9aa0a8', note: 'Stops Dom for about 50 frames' },
        { id: 'drag', name: 'Drag', color: '#e8a83c', note: 'Slow drag for about 45 frames' },
        { id: 'goal', name: 'Goal', color: '#ffffff', note: 'Lap end marker (the bump still starts the chain)' },
        { id: 'jump', name: 'Jump', color: '#b48cff', note: 'Rooftop jump to to_s / to_lat' },
        { id: 'drop', name: 'Drop', color: '#8f6bd8', note: 'Branch drop to to_s (same lane)' },
        { id: 'drain', name: 'Drain', color: '#5a6bd8', note: 'Drain climb to to_lat and next part' }
    ];
    const TILE_BY_ID = {}; TILE_KINDS.forEach(t => TILE_BY_ID[t.id] = t);
    const TILE_NEEDS = { jump: ['to_s', 'to_lat'], drop: ['to_s'], drain: ['to_lat'] };
    /* cutscene reaction of a trick switch's gadget (mirrors FX_KINDS in tools/stage_data.py and src/main.c): the
     * twelve motions of the sequel.  fa/fb are the motion's own distance/height and turns/hold frames (0..4000). */
    const FX_KINDS = [
        { id: 'hop', name: 'Hop / pop', fa: 300, fb: 2, faLabel: 'Hop height', fbLabel: 'Spin speed' },
        { id: 'topple', name: 'Topple over', fa: 1150, fb: 0, faLabel: 'Topple lean', fbLabel: '(unused)' },
        { id: 'spin', name: 'Spin fast', fa: 40, fb: 8, faLabel: 'Hop height', fbLabel: 'Turns' },
        { id: 'slide', name: 'Slide along the course', fa: 420, fb: 0, faLabel: 'Slide distance', fbLabel: '(unused)' },
        { id: 'burst', name: 'Burst of sparks', fa: 360, fb: 4, faLabel: 'Burst height', fbLabel: 'Turns' },
        { id: 'rise', name: 'Rise and drop back', fa: 300, fb: 40, faLabel: 'Rise height', fbLabel: 'Hold frames' },
        { id: 'swing', name: 'Swing / wobble', fa: 520, fb: 6, faLabel: 'Swing angle', fbLabel: 'Swing speed' },
        { id: 'shake', name: 'Shake', fa: 18, fb: 6, faLabel: 'Shake size', fbLabel: 'Shake speed' },
        { id: 'flip', name: 'Forward flip', fa: 320, fb: 48, faLabel: 'Flip height', fbLabel: 'Frames per flip' },
        { id: 'press', name: 'Press down', fa: 90, fb: 16, faLabel: 'Press depth', fbLabel: 'Hold frames' },
        { id: 'roll', name: 'Roll sideways', fa: 300, fb: 0, faLabel: 'Roll distance', fbLabel: '(unused)' },
        { id: 'pour', name: 'Pour / tip over', fa: 560, fb: 24, faLabel: 'Pour angle', fbLabel: 'Hold frames' }
    ];
    const FX_BY_ID = {}; FX_KINDS.forEach(f => FX_BY_ID[f.id] = f);
    /* a trick switch's own score value per chain link (mirrors TRICK_VALUES in tools/stage_data.py) */
    const TRICK_VALUES = [100, 120, 150, 200, 250];
    /* the sequel's own stage rule (mirrors RULE_KINDS in tools/stage_data.py and src/main.c).  Spatial rules use s/len
     * along the main loop; timed rules use len as the timer period in frames (0 = the engine's own period, mirror). */
    const RULE_KINDS = [
        { id: 'freezer', name: 'Freezer lane', spatial: true, len: 1400, s: 0, note: 'Cold lane: Dom slows to 60% and his day drains twice as fast.' },
        { id: 'lift', name: 'Lift shelf', spatial: true, len: 1400, s: 0, note: 'Shelf ramps up 200 units, carries Dom at 115% and rolls back down.' },
        { id: 'spill', name: 'Kitchen spill', spatial: true, len: 1400, s: 0, note: 'Slippery floor: sideways speed builds up and coasts when you let go.' },
        { id: 'mirror', name: 'Screen flip', spatial: false, len: 0, s: 0, note: 'Left and right swap for half of every 600 frames.' },
        { id: 'tide', name: 'High tide', spatial: false, len: 960, s: 0, note: 'Every len frames the water pushes Dom back to the centre lane for 120 frames.' },
        { id: 'timetable', name: 'Timetable', spatial: false, len: 720, s: 0, note: 'Every len frames the intruder runs express (double speed) for a third of the period.' },
        { id: 'conveyor', name: 'Conveyor', spatial: true, len: 1400, s: 0, note: 'Belt floor at 125% speed; each new domino lands one cell ahead.' },
        { id: 'playroom', name: 'Toy volley', spatial: false, len: 520, s: 0, note: 'Every len frames a toy dart sweeps one lane and rebounds Dom (no damage).' }
    ];
    const RULE_BY_ID = {}; RULE_KINDS.forEach(r => RULE_BY_ID[r.id] = r);
    const RULE_SPATIAL = RULE_KINDS.filter(r => r.spatial).map(r => r.id);
    /* the owner's seven songs (the CD-DA tracks on the disc, from tools/make_music.py); a stage's "music" picks one */
    const MUSIC_TRACKS = [
        { track: 0, name: 'Stage order (engine default)' },
        { track: 2, name: 'T2  05DrugWorshipers (Cover)' },
        { track: 3, name: 'T3  06ImEvilPK (Cover)' },
        { track: 4, name: 'T4  Chainsawz' },
        { track: 5, name: 'T5  Dreamin' },
        { track: 6, name: 'T6  Sativa inhale' },
        { track: 7, name: 'T7  Sativa rollercoaster' },
        { track: 8, name: 'T8  12 - C4' }
    ];
    const MAX_HINTS = 4;
    M.STEP = STEP; M.MAXGAD = MAXGAD; M.MAXBR = MAXBR; M.NTILE = NTILE; M.N_RANKS = N_RANKS; M.N_RIVALS = N_RIVALS; M.MAXCAM = 64;
    M.MAX_HINTS = MAX_HINTS; M.TRICK_VALUES = TRICK_VALUES; M.RULE_KINDS = RULE_KINDS; M.RULE_BY_ID = RULE_BY_ID; M.RULE_SPATIAL = RULE_SPATIAL;
    M.MUSIC_TRACKS = MUSIC_TRACKS;
    M.RANKWORD = RANKWORD; M.TILE_KINDS = TILE_KINDS; M.TILE_BY_ID = TILE_BY_ID; M.TILE_NEEDS = TILE_NEEDS; M.TEXT_CHARS = TEXT_CHARS;
    M.FX_KINDS = FX_KINDS; M.FX_BY_ID = FX_BY_ID;
    M.fxDefaults = id => { const f = FX_BY_ID[id] || FX_BY_ID.hop; return { fa: f.fa, fb: f.fb }; };
    M.ruleDefault = (kind, loopLen) => {
        const r = RULE_BY_ID[kind] || RULE_KINDS[0], L = loopLen || 16000;
        let s = 0, len = r.len;
        if (r.spatial) {
            len = Math.min(r.len, Math.max(100, Math.floor(L * 0.45 / 100) * 100));
            s = Math.min(Math.round(L * 0.45 / 100) * 100, Math.max(0, L - 300 - len));
            if (s < 0) s = 0;
        }
        return { kind: r.id, s, len };
    };

    M.clone = x => JSON.parse(JSON.stringify(x));
    M.isInt = v => typeof v === 'number' && Number.isFinite(v) && Math.floor(v) === v;
    M.textOk = (s, n) => typeof s === 'string' && s.length >= 1 && s.length <= n && [...s].every(c => TEXT_CHARS.indexOf(c) >= 0);
    M.assetOk = s => typeof s === 'string' && ASSET_RE.test(s);

    /* ---------------------------------------------------------------- track geometry (matches make_track.py) */
    function roundedRect(x0, z0, x1, z1, r, startX) {
        const pts = [];
        const line = (ax, az, bx, bz) => { const n = Math.max(1, Math.floor(Math.hypot(bx - ax, bz - az) + 1e-9)); for (let t = 0; t < n; t++) pts.push([ax + (bx - ax) * t / n, az + (bz - az) * t / n]); };
        const arc = (cx, cz, a0, a1) => { const n = Math.max(1, Math.floor(Math.abs(a1 - a0) * r + 1e-9)); for (let t = 0; t < n; t++) { const a = a0 + (a1 - a0) * t / n; pts.push([cx + r * Math.cos(a), cz + r * Math.sin(a)]); } };
        line(startX, z1, x1 - r, z1); arc(x1 - r, z1 - r, Math.PI / 2, 0);
        line(x1, z1 - r, x1, z0 + r); arc(x1 - r, z0 + r, 0, -Math.PI / 2);
        line(x1 - r, z0, x0 + r, z0); arc(x0 + r, z0 + r, -Math.PI / 2, -Math.PI);
        line(x0, z0 + r, x0, z1 - r); arc(x0 + r, z1 - r, -Math.PI, -3 * Math.PI / 2);
        line(x0 + r, z1, startX, z1);
        return pts;
    }
    function corner(pts, i, R, open) {
        const n = pts.length;
        const p0 = open ? pts[i - 1] : pts[(i - 1 + n) % n], p1 = pts[i], p2 = open ? pts[i + 1] : pts[(i + 1) % n];
        const v1 = [p0[0] - p1[0], p0[1] - p1[1]], v2 = [p2[0] - p1[0], p2[1] - p1[1]];
        const l1 = Math.hypot(v1[0], v1[1]), l2 = Math.hypot(v2[0], v2[1]);
        if (l1 < 1e-9 || l2 < 1e-9) return null;
        const u1 = [v1[0] / l1, v1[1] / l1], u2 = [v2[0] / l2, v2[1] / l2];
        const ang = Math.acos(Math.max(-1, Math.min(1, u1[0] * u2[0] + u1[1] * u2[1])));
        if (ang < 0.05 || ang > Math.PI - 0.05) return null;
        const t = Math.min(R / Math.tan(ang / 2), 0.45 * l1, 0.45 * l2);
        const r = t * Math.tan(ang / 2);
        let bis = [u1[0] + u2[0], u1[1] + u2[1]]; const lb = Math.hypot(bis[0], bis[1]); bis = [bis[0] / lb, bis[1] / lb];
        const dc = t / Math.cos(ang / 2), c = [p1[0] + bis[0] * dc, p1[1] + bis[1] * dc];
        const a = [p1[0] + u1[0] * t, p1[1] + u1[1] * t], b = [p1[0] + u2[0] * t, p1[1] + u2[1] * t];
        const a0 = Math.atan2(a[1] - c[1], a[0] - c[0]), a1 = Math.atan2(b[1] - c[1], b[0] - c[0]);
        const da = ((((a1 - a0 + Math.PI) % (2 * Math.PI)) + 2 * Math.PI) % (2 * Math.PI)) - Math.PI;
        const k = Math.max(2, Math.floor(Math.abs(da) * r / 40));
        const out = [];
        for (let j = 0; j <= k; j++) { const aa = a0 + da * j / k; out.push([c[0] + r * Math.cos(aa), c[1] + r * Math.sin(aa)]); }
        return out;
    }
    function fillet(pts, R) {
        const out = [];
        for (let i = 0; i < pts.length; i++) { const c = corner(pts, i, R, false); if (c) out.push(...c); else out.push(pts[i]); }
        return out;
    }
    function filletOpen(pts, R) {
        if (pts.length < 3) return pts.slice();
        const out = [pts[0]];
        for (let i = 1; i < pts.length - 1; i++) { const c = corner(pts, i, R, true); if (c) out.push(...c); else out.push(pts[i]); }
        out.push(pts[pts.length - 1]);
        return out;
    }
    function resample(pts) {
        /* n samples of equal arc length; n is the nearest multiple of 25 to perimeter/STEP, so n*32 is a
         * multiple of 100 (the 100-unit board cells tile the loop) and the closing gap matches every other gap */
        const segs = [], cum = [0];
        for (let i = 0; i < pts.length; i++) {
            const a = pts[i], b = pts[(i + 1) % pts.length];
            const d = Math.hypot(b[0] - a[0], b[1] - a[1]);
            segs.push([a[0], a[1], b[0], b[1], d]); cum.push(cum[cum.length - 1] + d);
        }
        const total = cum[cum.length - 1], n = Math.max(25, Math.floor(total / STEP / 25 + 0.5) * 25), out = [];
        let si = 0;
        for (let k = 0; k < n; k++) {
            const d = total * k / n;
            while (si < segs.length - 1 && d >= cum[si + 1]) si++;
            const [ax, az, bx, bz, ln] = segs[si], t = ln < 1e-9 ? 0 : (d - cum[si]) / ln;
            out.push([ax + (bx - ax) * t, az + (bz - az) * t]);
        }
        return out;
    }
    function resampleOpen(pts) {
        const cum = [0];
        for (let i = 0; i < pts.length - 1; i++) cum.push(cum[cum.length - 1] + Math.hypot(pts[i + 1][0] - pts[i][0], pts[i + 1][1] - pts[i][1]));
        const total = cum[cum.length - 1], n = Math.max(1, Math.round(total / STEP)), out = []; let seg = 0;
        for (let k = 0; k <= n; k++) {
            const d = total * k / n;
            while (seg < pts.length - 2 && cum[seg + 1] < d) seg++;
            const l = cum[seg + 1] - cum[seg], t = l < 1e-9 ? 0 : (d - cum[seg]) / l;
            out.push([pts[seg][0] + (pts[seg + 1][0] - pts[seg][0]) * t, pts[seg][1] + (pts[seg + 1][1] - pts[seg][1]) * t]);
        }
        return out;
    }
    function unitDir(dx, dz) { const l = Math.hypot(dx, dz); return l > 1e-9 ? [dx / l, dz / l] : [0, 0]; }
    function mainTangent(pts, i) { const n = pts.length, a = pts[(i - 1 + n) % n], b = pts[(i + 1) % n]; return unitDir(b[0] - a[0], b[1] - a[1]); }
    function bezierPts(p0, c1, c2, p3) {
        const L = Math.hypot(p3[0] - p0[0], p3[1] - p0[1]), k = Math.max(8, Math.ceil(L / 24)), out = [];
        for (let j = 0; j <= k; j++) {
            const t = j / k, u = 1 - t;
            out.push([u * u * u * p0[0] + 3 * u * u * t * c1[0] + 3 * u * t * t * c2[0] + t * t * t * p3[0],
                      u * u * u * p0[1] + 3 * u * u * t * c1[1] + 3 * u * t * t * c2[1] + t * t * t * p3[1]]);
        }
        return out;
    }
    function rotateTo(pts, tx, tz) {
        let k = 0, best = Infinity;
        for (let i = 0; i < pts.length; i++) { const d = (pts[i][0] - tx) ** 2 + (pts[i][1] - tz) ** 2; if (d < best) { best = d; k = i; } }
        return pts.slice(k).concat(pts.slice(0, k));
    }
    function heightAt(knots, s) {
        for (let i = 0; i < knots.length - 1; i++) {
            const [s0, y0] = knots[i], [s1, y1] = knots[i + 1];
            if (s <= s1) return s1 === s0 ? y0 : Math.round(y0 + (y1 - y0) * (s - s0) / (s1 - s0));
        }
        return knots[knots.length - 1][1];
    }
    M.roundedRect = roundedRect; M.fillet = fillet; M.filletOpen = filletOpen; M.resample = resample; M.resampleOpen = resampleOpen; M.heightAt = heightAt;

    /* ---- corners: the original's 45-degree corner turns, measured on the retail disc.  Every grid corner of a
     * waypoint path carries a chamfer from A = C - k*e1 + lat*n1 to B = C + k*e2 + lat*n2 (k = 400, or less on a
     * short leg): the point is interpolated linearly on A-B and heads the 45-degree diagonal.  The main loop's
     * corners are the grid waypoints; a branch's corners are its authored waypoints, with the engine s of the
     * nearest sample of the resampled branch track (the fork/join snap can lean the first/last leg a few units).
     * This mirrors tools/make_track.py and src/main.c exactly (the host test checks both against tracks.h). ---- */
    const CORNER_CUT = 400;
    M.CORNER_CUT = CORNER_CUT;
    function axisDir(ax, az, bx, bz) {
        const dx = bx - ax, dz = bz - az;
        if ((dx && dz) || (!dx && !dz)) return null;
        return [dx > 0 ? 1 : dx < 0 ? -1 : 0, dz > 0 ? 1 : dz < 0 ? -1 : 0];
    }
    function polyCorners(wpts, closed, shift, L, sWpts, sEng) {
        const sw = sWpts || wpts, n = wpts.length, cum = new Array(sw.length).fill(0);
        for (let i = 1; i < sw.length; i++) cum[i] = cum[i - 1] + Math.abs(sw[i][0] - sw[i - 1][0]) + Math.abs(sw[i][1] - sw[i - 1][1]);
        const out = [], idxs = [];
        if (closed) { for (let i = 0; i < n; i++) idxs.push(i); } else { for (let i = 1; i < n - 1; i++) idxs.push(i); }
        for (const i of idxs) {
            const p0 = closed ? wpts[(i - 1 + n) % n] : wpts[i - 1], p1 = wpts[i], p2 = closed ? wpts[(i + 1) % n] : wpts[i + 1];
            const d1 = axisDir(p0[0], p0[1], p1[0], p1[1]), d2 = axisDir(p1[0], p1[1], p2[0], p2[1]);
            if (!d1 || !d2 || d1[0] * d2[0] + d1[1] * d2[1] !== 0) continue;
            const leg1 = Math.abs(p1[0] - p0[0]) + Math.abs(p1[1] - p0[1]), leg2 = Math.abs(p2[0] - p1[0]) + Math.abs(p2[1] - p1[1]);
            const k = Math.min(CORNER_CUT, Math.floor(Math.floor(leg1) / 2 / 100) * 100, Math.floor(Math.floor(leg2) / 2 / 100) * 100);
            if (k < 100) continue;
            let s = sEng ? Number(sEng[i]) : Math.round(cum[i] - shift);
            if (closed) s = ((s % L) + L) % L;
            const x = Math.round(p1[0]), z = Math.round(p1[1]);
            const aIn = Math.round(Math.atan2(d1[1], d1[0]) * 4096 / (2 * Math.PI)) & 4095;
            const aOut = Math.round(Math.atan2(d2[1], d2[0]) * 4096 / (2 * Math.PI)) & 4095;
            out.push({ s, x, z, a_in: aIn, a_out: aOut, k });
        }
        if (closed) out.sort((a, b2) => a.s - b2.s);
        return out;
    }
    M.polyCorners = polyCorners;
    /* the point and unit tangent at s on a track (the straight track sample interpolation) */
    function sampleAt(track, s) {
        const pts = track.pts, n = pts.length;
        let i, f, a, b;
        if (track.closed) { s = ((s % track.len) + track.len) % track.len; i = Math.floor(s / STEP) % n; f = (s - i * STEP) / STEP; a = pts[i]; b = pts[(i + 1) % n]; }
        else { s = Math.max(0, Math.min(track.len, s)); i = Math.min(n - 2, Math.floor(s / STEP)); f = s / STEP - i; a = pts[i]; b = pts[Math.min(n - 1, i + 1)]; }
        const dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1;
        return { x: a[0] + dx * f, z: a[1] + dz * f, dx: dx / l, dz: dz / l };
    }
    function cornerAt(track, s) {
        const cs = track.corners || [], L = track.len;
        for (const c of cs) {
            let d = s - c.s;
            if (track.closed) { const h = L / 2; d %= L; if (d > h) d -= L; else if (d < -h) d += L; }
            if (d >= -c.k && d <= c.k) return { c, t: (d + c.k) / (2 * c.k) };
        }
        return null;
    }
    M.sampleAt = sampleAt;
    /* angle of a vector in the track's 4096-step heading units (matches ang_to in src/main.c) */
    M.angTo = (dx, dz) => {
        let ax = Math.abs(dx), az = Math.abs(dz); if (!ax && !az) return 0;
        let t = ax >= az ? Math.floor(az * 512 / ax) : 1024 - Math.floor(ax * 512 / az);
        if (dx < 0) t = 2048 - t;
        if (dz < 0) t = -t;
        return t & 4095;
    };

    M.mainTrack = part => {
        const lp = part.loop; let pts, corners = [];
        if (lp.kind === 'rounded_rect') {
            const [x0, z0, x1, z1] = lp.rect;
            if (!(x1 - x0 > 2 * lp.r && z1 - z0 > 2 * lp.r && lp.r > 0)) throw new Error('loop rect is too small for its corner radius');
            pts = resample(roundedRect(x0, z0, x1, z1, lp.r, lp.start_x || 0));
        } else if (lp.kind === 'waypoints') {
            const raw = lp.points.map(p => [Number(p[0]), Number(p[1])]);
            if (raw.length < 3) throw new Error('waypoints loop needs at least three points');
            pts = lp.fillet ? resample(fillet(raw, Number(lp.fillet))) : resample(raw);
            if (!lp.fillet) {
                let shift = 0;
                if (lp.rotate_to) {
                    const un = resample(raw); let bk = 0, bd = Infinity;
                    for (let i = 0; i < un.length; i++) { const d = (un[i][0] - lp.rotate_to[0]) ** 2 + (un[i][1] - lp.rotate_to[1]) ** 2; if (d < bd) { bd = d; bk = i; } }
                    shift = bk * STEP;
                }
                corners = polyCorners(raw, true, shift, pts.length * STEP);
            }
        } else throw new Error('loop kind must be rounded_rect or waypoints');
        if (pts.length < 8) throw new Error('loop is shorter than 8 samples');
        if (lp.rotate_to) pts = rotateTo(pts, lp.rotate_to[0], lp.rotate_to[1]);
        return { pts, len: pts.length * STEP, closed: true, corners };
    };
    M.branchTrack = (part, br) => {
        const main = M.mainTrack(part), wp = br.points;
        if (!Array.isArray(wp) || wp.length < 2) throw new Error('branch points must list [fork, ...waypoints..., join]');
        const nearIdx = (pts, p) => { let k = 0, best = Infinity; for (let i = 0; i < pts.length; i++) { const d = (pts[i][0] - p[0]) ** 2 + (pts[i][1] - p[1]) ** 2; if (d < best) { best = d; k = i; } } return k; };
        const k = nearIdx(main.pts, wp[0]), j = nearIdx(main.pts, wp[wp.length - 1]);
        if (k === j) throw new Error('branch fork and join snap to the same main sample');
        const raw = wp.map(p => [Number(p[0]), Number(p[1])]);
        const P0 = main.pts[k], Pj = main.pts[j], interior = raw.slice(1, -1), wpts = [P0].concat(interior, [Pj]);
        /* Like tools/make_track.py and the original fork nodes: cubic ramps leave the fork with the main
         * tangent and meet the join with the main tangent again, so a fork never snaps the heading. */
        let pts;
        if (!interior.length) pts = resampleOpen([P0, Pj]);
        else {
            const first = interior[0], last = interior[interior.length - 1];
            const e1 = interior.length >= 2 ? unitDir(interior[1][0] - first[0], interior[1][1] - first[1]) : unitDir(Pj[0] - first[0], Pj[1] - first[1]);
            const t0 = mainTangent(main.pts, k), L0 = Math.hypot(first[0] - P0[0], first[1] - P0[1]);
            const entry = bezierPts(P0, [P0[0] + t0[0] * 0.4 * L0, P0[1] + t0[1] * 0.4 * L0],
                [first[0] - e1[0] * 0.4 * L0, first[1] - e1[1] * 0.4 * L0], first);
            const mid = br.fillet ? filletOpen(interior, Number(br.fillet)) : interior.slice();
            const s1 = interior.length >= 2 ? unitDir(last[0] - interior[interior.length - 2][0], last[1] - interior[interior.length - 2][1]) : unitDir(Pj[0] - last[0], Pj[1] - last[1]);
            const t1 = mainTangent(main.pts, j), L1 = Math.hypot(Pj[0] - last[0], Pj[1] - last[1]);
            const exitc = bezierPts(last, [last[0] + s1[0] * 0.4 * L1, last[1] + s1[1] * 0.4 * L1],
                [Pj[0] - t1[0] * 0.4 * L1, Pj[1] - t1[1] * 0.4 * L1], Pj);
            pts = resampleOpen(entry.slice(0, -1).concat(mid, exitc.slice(1)));
        }
        if (pts.length < 3) throw new Error('branch is shorter than 3 samples');
        const sEng = br.fillet ? null : wpts.map(p => nearIdx(pts, p) * STEP);
        const corners = br.fillet ? [] : polyCorners(raw, false, 0, 0, wpts, sEng);
        return { pts, len: (pts.length - 1) * STEP, closed: false, fork_s: k * STEP, join_s: j * STEP, corners };
    };
    M.tracksForPart = part => {
        const main = M.mainTrack(part), branches = (part.branches || []).map(b => {
            try { return M.branchTrack(part, b); } catch (e) { return { error: e.message, pts: [], len: 0, closed: false, fork_s: 0, join_s: 0, corners: [] }; }
        });
        return { main, branches };
    };
    M.pointAt = (track, s, lat) => {
        const pts = track.pts, n = pts.length; if (!n) return [0, 0];
        lat = Number(lat) || 0;
        const zc = cornerAt(track, s);
        if (zc) {
            const c = zc.c, k = c.k, p1 = sampleAt(track, c.s - k), p2 = sampleAt(track, c.s + k);
            const ax = p1.x + p1.dz * lat, az = p1.z - p1.dx * lat;
            const bx = p2.x + p2.dz * lat, bz = p2.z - p2.dx * lat;
            return [ax + (bx - ax) * zc.t, az + (bz - az) * zc.t];
        }
        const p = sampleAt(track, s);
        return [p.x + p.dz * lat, p.z - p.dx * lat];
    };
    M.nearestOnTrack = (track, x, z) => {
        const pts = track.pts, n = pts.length; let best = { s: 0, lat: 0, dist: Infinity };
        if (n < 2) return best;
        const L = track.len, cs = track.corners || [];
        const consider = (s, lat, px, pz) => { const d = Math.hypot(x - px, z - pz); if (d < best.dist) best = { s, lat: Math.round(lat), dist: d }; };
        /* the straight runs: the sampled track outside the corner chamfer zones */
        let iv = [[0, L]];
        for (const c of cs) {
            const a = c.s - c.k, b = c.s + c.k, next = [];
            for (const [u, v] of iv) {
                if (b <= u || a >= v) { next.push([u, v]); continue; }
                if (a > u) next.push([u, Math.min(a, v)]);
                if (b < v) next.push([Math.max(b, u), v]);
            }
            iv = next;
        }
        for (const [u0, v0] of iv) {
            let s = u0;
            while (s < v0 - 1e-9) {
                const se = Math.min(v0, Math.floor(s / STEP) * STEP + STEP);
                const p1 = sampleAt(track, s), p2 = sampleAt(track, se);
                const vx = p2.x - p1.x, vz = p2.z - p1.z, l2 = vx * vx + vz * vz;
                let t = l2 > 0 ? ((x - p1.x) * vx + (z - p1.z) * vz) / l2 : 0; t = Math.max(0, Math.min(1, t));
                const px = p1.x + vx * t, pz = p1.z + vz * t;
                consider(s + t * (se - s), (x - px) * p1.dz - (z - pz) * p1.dx, px, pz);
                s = se;
            }
        }
        /* the chamfer surfaces: pos(t, lat) = P1 + t*(P2-P1) + lat*((1-t)*n1 + t*n2), nearest by golden section */
        for (const c of cs) {
            const k = c.k, p1 = sampleAt(track, c.s - k), p2 = sampleAt(track, c.s + k);
            const c0x = p1.x, c0z = p1.z, dx = p2.x - p1.x, dz = p2.z - p1.z;
            const w0x = p1.dz, w0z = -p1.dx, w1x = p2.dz, w1z = -p2.dx;
            const evalT = t => {
                const wx = w0x * (1 - t) + w1x * t, wz = w0z * (1 - t) + w1z * t;
                const rx = x - c0x - dx * t, rz = z - c0z - dz * t, ww = wx * wx + wz * wz || 1;
                let lat = (rx * wx + rz * wz) / ww; lat = Math.max(-380, Math.min(380, lat));   /* the walkable lane limit (LAT_MAX) */
                const px = c0x + dx * t + wx * lat, pz = c0z + dz * t + wz * lat;
                return { t, lat, px, pz, err: (x - px) ** 2 + (z - pz) ** 2 };
            };
            let bt = 0, be = Infinity; const N = 24;
            for (let j = 0; j <= N; j++) { const e = evalT(j / N); if (e.err < be) { be = e.err; bt = j / N; } }
            let lo = Math.max(0, bt - 1 / N), hi = Math.min(1, bt + 1 / N);
            for (let it = 0; it < 40; it++) { const m1 = lo + (hi - lo) * 0.382, m2 = lo + (hi - lo) * 0.618; if (evalT(m1).err < evalT(m2).err) hi = m2; else lo = m1; }
            const e = evalT((lo + hi) / 2);
            consider(c.s - k + e.t * 2 * k, e.lat, e.px, e.pz);
        }
        return best;
    };
    M.bounds = track => {
        let x0 = Infinity, z0 = Infinity, x1 = -Infinity, z1 = -Infinity;
        for (const p of track.pts) { if (p[0] < x0) x0 = p[0]; if (p[0] > x1) x1 = p[0]; if (p[1] < z0) z0 = p[1]; if (p[1] > z1) z1 = p[1]; }
        return [x0, z0, x1, z1];
    };

    /* ---------------------------------------------------------------- templates and placement helpers */
    M.emptyLoop = (n) => ({ kind: 'rounded_rect', rect: [-2500, -1850, 2500, 1850], r: 650, start_x: -1000, lane: 220, heights: { mode: 'const', y: 0 } });
    M.defaultStage = (id) => {
        id = id || 8;
        const rivals = [5000, 4200, 3600, 3000, 2600, 2200, 1800, 1500, 1300, 1100].map((score, i) => ({ name: 'RIVAL' + (i + 1), score }));
        return {
            id, title: 'NEW STAGE', sub: 'YOUR OWN COURSE',
            blurb: ['PLACE TRICKS, TILES AND OBSTACLES ON THE COURSE.', 'RUN A FULL LAP AND BUMP THE FIRST DOMINO.'],
            story: 'BACK FROM THE BONEYARD, THE LINE RETURNS.', music: 0,
            track: 'T' + id, demo: true,
            loop: M.emptyLoop(),
            assets: { floor: 'FLR1.BIN', props: 'PRP1.BIN', tex: ['S10.BIN', 'S11.BIN', 'S12.BIN'], y256: 'S1Y.BIN', y256_x: 320, char_x: 832, char_y: 0, char_tp: 13, pal: 'PAL1.BIN' },
            props: { domino: 11, pad: 5, side: 120, dom_dy: 0 },
            scenery: [],
            supply: 100,
            tricks: [
                { name: 'FIRST TRICK', s: 2016, lat: 0, prop: 0, refund: 70, required: true, fx: 'hop', val: 150, fa: 300, fb: 2 },
                { name: 'SECOND TRICK', s: 6080, lat: 0, prop: 1, refund: 70, required: true, fx: 'hop', val: 150, fa: 300, fb: 2 },
                { name: 'EXTRA TRICK', s: 12192, lat: 0, prop: 2, refund: 70, required: false, fx: 'hop', val: 120, fa: 300, fb: 2 }
            ],
            tiles: [
                { kind: 'recover', s: 1000, lat: 0 }, { kind: 'reset', s: 7104, lat: 60 },
                { kind: 'accel', s: 9152, lat: 0 }, { kind: 'decel', s: 13216, lat: 90 },
                { kind: 'hint', s: 4064, lat: -90 }
            ],
            intruder: { lo: 5200, hi: 6200, lat: 100 },
            ranks: [1000, 2000, 3500, 5500, 9000, 14000, 20000, 30000],
            rivals
        };
    };
    M.newPart = () => ({
        loop: M.emptyLoop(), tricks: [{ name: 'FINAL TRICK', s: 2016, lat: 0, prop: 0, refund: 70, required: true, fx: 'hop', val: 150, fa: 300, fb: 2 }],
        tiles: [{ kind: 'recover', s: 1000, lat: 0 }], intruder: { lo: 4000, hi: 5000, lat: 100 }
    });
    M.newBranch = (part, forkS, joinS, side) => {
        const main = M.mainTrack(part), sF = ((forkS % main.len) + main.len) % main.len, sJ = ((joinS % main.len) + main.len) % main.len;
        const a = M.pointAt(main, sF, 0), b = M.pointAt(main, sJ, 0);
        const dx = b[0] - a[0], dz = b[1] - a[1], l = Math.hypot(dx, dz) || 1, off = 700 * (side || 1);
        const mid = [Math.round((a[0] + b[0]) / 2 + dz / l * off), Math.round((a[1] + b[1]) / 2 - dx / l * off)];
        return { name: 'BRANCH ' + ((part.branches || []).length + 1), side: side === -1 ? -1 : 1, points: [[Math.round(a[0]), Math.round(a[1])], mid, [Math.round(b[0]), Math.round(b[1])]], fillet: 120, heights: { mode: 'none' }, tricks: [], tiles: [] };
    };
    M.trickName = (part, prefix) => {
        const names = new Set(); const all = p => { (p.tricks || []).forEach(t => names.add(t.name)); (p.branches || []).forEach(b => (b.tricks || []).forEach(t => names.add(t.name))); }; all(part);
        const base = (prefix || 'TRICK').toUpperCase().slice(0, 10);
        for (let i = 1; i < 100; i++) { const n = (base + ' ' + i).slice(0, 16); if (!names.has(n)) return n; }
        return 'TRICK';
    };
    M.addTrick = (part, route, s, lat, required) => {
        const tr = route > 0 ? ((part.branches || [])[route - 1] || {}).tricks : part.tricks;
        if (!tr) return null;
        const total = (part.tricks || []).length + (part.branches || []).reduce((a, b) => a + (b.tricks || []).length, 0);
        if (total >= MAXGAD || tr.length >= MAXGAD) return null;
        const t = { name: M.trickName(part, required ? 'TRICK' : 'EXTRA'), s: Math.round(s), lat: Math.round(lat), prop: 0, refund: 70, required: !!required, fx: 'hop', val: 150, fa: 300, fb: 2 };
        tr.push(t); return t;
    };
    M.addTile = (part, route, kind, s, lat) => {
        const tl = route > 0 ? ((part.branches || [])[route - 1] || {}).tiles : part.tiles;
        if (!tl || !TILE_BY_ID[kind]) return null;
        const total = (part.tiles || []).length + (part.branches || []).reduce((a, b) => a + (b.tiles || []).length, 0);
        if (total >= NTILE) return null;
        const t = { kind, s: Math.round(s), lat: Math.round(lat) };
        const need = TILE_NEEDS[kind] || [];
        let len = 0; try { len = route > 0 ? M.branchTrack(part, part.branches[route - 1]).len : M.mainTrack(part).len; } catch (e) { }
        if (need.indexOf('to_s') >= 0) t.to_s = Math.round((s + 160) % (len || 1600));
        if (need.indexOf('to_lat') >= 0) t.to_lat = Math.round(lat);
        tl.push(t); return t;
    };
    M.addIntruder = part => {
        if (!part.intruder) part.intruder = { lo: 0, hi: 100, lat: 100 };
        return part.intruder;
    };
    M.addScenery = (stage, x, z, model) => {
        if (!Array.isArray(stage.scenery)) stage.scenery = [];
        if (stage.scenery.length >= 128) return null;
        const p = { x: Math.round(x), y: 0, z: Math.round(z), model: model || 0, angle: 0, variant: 0 };
        stage.scenery.push(p); return p;
    };
    M.makeMultiPart = stage => {
        if (stage.parts) return stage.parts;
        const part = { loop: stage.loop, tricks: stage.tricks, tiles: stage.tiles, intruder: stage.intruder };
        if (stage.branches) part.branches = stage.branches;
        ['loop', 'tricks', 'tiles', 'intruder', 'branches'].forEach(k => delete stage[k]);
        stage.parts = [part]; return stage.parts;
    };
    M.parts = stage => stage.parts || [stage];

    /* ---------------------------------------------------------------- validation (mirrors the Python generators) */
    M.validatePart = (p, tag, errors) => {
        const fail = m => errors.push(tag ? tag + ': ' + m : m);
        const lp = p.loop;
        if (!lp || (lp.kind !== 'rounded_rect' && lp.kind !== 'waypoints')) fail('loop.kind must be rounded_rect or waypoints');
        else {
            if (lp.kind === 'rounded_rect') {
                if (!(Array.isArray(lp.rect) && lp.rect.length === 4 && lp.rect.every(M.isInt)) || !M.isInt(lp.r) || lp.r <= 0) fail('rounded_rect loop needs integer rect [x0,z0,x1,z1] and a positive r');
                if (!M.isInt(lp.start_x)) fail('loop.start_x must be an integer');
                else if (Array.isArray(lp.rect) && lp.rect.length === 4 && lp.rect.every(M.isInt) && M.isInt(lp.r))
                    if (!(lp.rect[2] - lp.rect[0] > 2 * lp.r && lp.rect[3] - lp.rect[1] > 2 * lp.r)) fail('loop rect is too small for its corner radius');
            } else {
                if (!Array.isArray(lp.points) || lp.points.length < 3 || !lp.points.every(q => Array.isArray(q) && q.length === 2 && q.every(M.isInt))) fail('waypoints loop needs at least three integer [x,z] points');
                if ('fillet' in lp && !(M.isInt(lp.fillet) && lp.fillet >= 0)) fail('loop.fillet must be a non-negative integer');
            }
            if ('rotate_to' in lp && !(Array.isArray(lp.rotate_to) && lp.rotate_to.length === 2 && lp.rotate_to.every(M.isInt))) fail('loop.rotate_to must be [x,z] integers');
            if ('lane' in lp && !(M.isInt(lp.lane) && lp.lane > 0 && lp.lane <= 380)) fail('loop.lane must be 1..380');
        }
        const checkHeights = (h, what) => {
            const mode = h && h.mode;
            if (mode === 'knots') { if (!(Array.isArray(h.knots) && h.knots.length >= 2 && h.knots.every(q => Array.isArray(q) && q.length === 2 && q.every(M.isInt)) && h.knots.every((q, i) => !i || h.knots[i - 1][0] <= q[0]))) fail(what + ' heights.knots must be at least two [[s,y],...] in course order'); }
            else if (mode === 'list') { if (!(Array.isArray(h.values) && h.values.every(M.isInt))) fail(what + ' heights.values must be a list of integers'); }
            else if (mode === 'const') { if (!M.isInt(h.y)) fail(what + ' heights.y must be an integer'); }
            else if (mode !== 'none' && mode !== undefined) fail(what + ' heights.mode must be none, knots, list or const');
        };
        checkHeights(lp && lp.heights, 'loop');
        let len = 0, mainTrack = null;
        try { mainTrack = M.mainTrack(p); len = mainTrack.len; } catch (e) { fail(e.message); }
        const names = new Set(); let need = 0, hints = 0, totalG = 0, totalT = 0;
        const checkTricks = (tr, what) => {
            if (!Array.isArray(tr)) { fail(what + ' must be a list'); return; }
            if (tr.length === 0 && what === 'trick') fail('trick must list 1..12 switches');
            if (tr.length > MAXGAD) fail(what + ' has more than 12 switches');
            tr.forEach((t, i) => {
                const tg = what + ' ' + (i + 1);
                if (!t || typeof t !== 'object') { fail(tg + ' is not an object'); return; }
                if (!M.textOk(t.name, 16)) fail(tg + ' name must be 1..16 allowed uppercase characters');
                else if (names.has(t.name)) fail(tg + ' name ' + JSON.stringify(t.name) + ' is used twice'); else names.add(t.name);
                if (!M.isInt(t.s) || !M.isInt(t.lat) || !M.isInt(t.prop) || !M.isInt(t.refund) || !(t.refund >= 0 && t.refund <= 255)) fail(tg + ' needs integer s, lat, prop, refund 0..255');
                else if (len && !(t.s >= 0 && t.s < len)) fail(tg + ' sits at s=' + t.s + ', off the ' + len + ' unit loop');
                if (typeof t.required !== 'boolean') fail(tg + ' required must be true or false');
                if (!TRICK_VALUES.includes(t.val)) fail(tg + '.val must be one of ' + TRICK_VALUES.join(', '));
                for (const k of ['fa', 'fb']) if (k in t && !(M.isInt(t[k]) && t[k] >= 0 && t[k] <= 4000)) fail(tg + '.' + k + ' must be 0..4000');
                if ('fx' in t && !FX_BY_ID[t.fx]) fail(tg + '.fx must be one of ' + FX_KINDS.map(f => f.id).join(', '));
                totalG++; if (t.required) need++;
            });
        };
        const checkCamera = (cam) => {
            if (cam === undefined) return;
            if (!(Array.isArray(cam) && cam.length >= 2 && cam.length <= M.MAXCAM)) { fail('camera must list 2..' + M.MAXCAM + ' anchors [s, back, height, pitch, yaw, side]'); return; }
            let last = -1;
            cam.forEach((a, i) => {
                const tg = 'camera anchor ' + (i + 1);
                if (!(Array.isArray(a) && a.length === 6 && a.every(M.isInt))) { fail(tg + ' must be 6 integers [s, back, height, pitch, yaw, side]'); return; }
                if (len && !(a[0] >= 0 && a[0] < len)) fail(tg + ' s=' + a[0] + ' is off the ' + len + ' unit loop');
                if (a[0] <= last) fail('camera anchors must be in rising s order');
                last = a[0];
                if (!(a[1] >= 200 && a[1] <= 1200)) fail(tg + ' back must be 200..1200');
                if (!(a[2] >= 120 && a[2] <= 1200)) fail(tg + ' height must be 120..1200');
                if (!(a[3] >= 0 && a[3] <= 70)) fail(tg + ' pitch must be 0..70 degrees');
                if (!(a[4] >= -45 && a[4] <= 45)) fail(tg + ' yaw must be -45..45 degrees');
                if (!(a[5] >= -200 && a[5] <= 220)) fail(tg + ' side must be -200..220');
            });
        };
        checkCamera(p.camera);
        M.cameraAt = (p, s) => {
            const cam = p && p.camera, L = mainTrack ? mainTrack.len : 0;
            if (!cam || cam.length < 1 || !L) return { back: 670, height: 650, pitch: 32, yaw: 32, side: 170 };
            if (cam.length === 1) return { back: cam[0][1], height: cam[0][2], pitch: cam[0][3], yaw: cam[0][4], side: cam[0][5] };
            s = ((s % L) + L) % L;
            let i = cam.length - 1;
            for (let k = 0; k < cam.length; k++) if (cam[k][0] <= s) i = k;
            const j = (i + 1) % cam.length, s0 = cam[i][0], s1 = cam[j][0] + (j === 0 ? L : 0), sp = (s < s0 ? s + L : s);
            const t = Math.max(0, Math.min(1, (sp - s0) / Math.max(1, s1 - s0)));
            const mix = k => cam[i][k] + (cam[j][k] - cam[i][k]) * t;
            return { back: Math.round(mix(1)), height: Math.round(mix(2)), pitch: Math.round(mix(3)), yaw: Math.round(mix(4)), side: Math.round(mix(5)) };
        };
        const checkTiles = (tl, what, allowEmpty) => {
            if (!Array.isArray(tl)) { fail(what + ' must be a list'); return; }
            if (!allowEmpty && tl.length < 1) fail(what + ' must list 1..32 floor tiles');
            if (tl.length > NTILE) fail(what + ' has more than 32 tiles');
            tl.forEach((t, i) => {
                const tg = what + ' ' + (i + 1);
                if (!t || !TILE_BY_ID[t.kind]) { fail(tg + '.kind must be one of ' + TILE_KINDS.map(k => k.id).join(', ')); return; }
                if (!M.isInt(t.s) || !M.isInt(t.lat)) fail(tg + ' needs integer s and lat');
                for (const k of ['to_s', 'to_lat']) if (k in t && !M.isInt(t[k])) fail(tg + '.' + k + ' must be an integer');
                for (const k of TILE_NEEDS[t.kind] || []) if (!(k in t)) fail(tg + ' ' + t.kind + ' tile needs ' + k);
                if (t.kind === 'hint') hints++;
                totalT++;
            });
        };
        checkTricks(p.tricks, 'trick'); checkTiles(p.tiles, 'tile', true);
        if (mainTrack) {
            const checkMainBounds = (tl, what, L) => (tl || []).forEach((t, i) => {
                if (!t || !M.isInt(t.s)) return;
                if (!(t.s >= 0 && t.s < L)) fail(what + ' tile ' + (i + 1) + ' sits at s=' + t.s + ', off the ' + L + ' unit loop');
                if (M.isInt(t.to_s) && !(t.to_s >= 0 && t.to_s < L)) fail(what + ' tile ' + (i + 1) + ' to_s=' + t.to_s + ', off the ' + L + ' unit loop');
            });
            checkMainBounds(p.tiles, 'main', len);
        }
        const ob = p.intruder;
        if (!ob || !M.isInt(ob.lo) || !M.isInt(ob.hi) || !M.isInt(ob.lat)) fail('intruder.lo, hi and lat must be integers');
        else {
            if (ob.hi <= ob.lo) fail('intruder.hi must be greater than intruder.lo');
            if ((ob.hi - ob.lo) % 100 !== 0) fail('intruder.hi - intruder.lo must be a multiple of 100');
            if (len && !(ob.lo >= 0 && ob.hi <= len)) fail('intruder patrol (' + ob.lo + '..' + ob.hi + ') does not fit the ' + len + ' unit loop');
        }
        const brs = p.branches || [];
        if (!Array.isArray(brs) || brs.length > MAXBR) fail('branches must list 0..4 branches');
        else brs.forEach((br, k) => {
            const bt = 'branch ' + (k + 1);
            if (!br || typeof br !== 'object') { fail(bt + ' is not an object'); return; }
            if (!(Array.isArray(br.points) && br.points.length >= 2 && br.points.every(q => Array.isArray(q) && q.length === 2 && q.every(M.isInt)))) fail(bt + ' needs integer points [[x,z],...] from the fork to the join');
            if (br.side !== 1 && br.side !== -1) fail(bt + '.side must be 1 (left lane) or -1 (right lane)');
            if ('fillet' in br && !(M.isInt(br.fillet) && br.fillet >= 0)) fail(bt + '.fillet must be a non-negative integer');
            checkHeights(br.heights, bt);
            checkTricks(br.tricks || [], bt + ' trick'); checkTiles(br.tiles || [], bt + ' tile', true);
            if (mainTrack) {
                try {
                    const info = M.branchTrack(p, br), blen = info.len;
                    (br.tricks || []).forEach((t, i) => {
                        if (M.isInt(t.s) && !(t.s >= 0 && t.s < blen)) fail(bt + ' trick ' + (i + 1) + ' sits at s=' + t.s + ', off the ' + blen + ' unit branch');
                    });
                    (br.tiles || []).forEach((t, i) => {
                        if (M.isInt(t.s) && !(t.s >= 0 && t.s < blen)) fail(bt + ' tile ' + (i + 1) + ' sits at s=' + t.s + ', off the ' + blen + ' unit branch');
                        if (M.isInt(t.to_s) && !(t.to_s >= 0 && t.to_s < blen)) fail(bt + ' tile ' + (i + 1) + ' to_s=' + t.to_s + ', off the ' + blen + ' unit branch');
                    });
                } catch (e) { fail(bt + ': ' + e.message); }
            }
        });
        if (p.rule !== undefined) {
            const r = p.rule;
            if (!r || typeof r !== 'object' || !RULE_BY_ID[r.kind]) fail('rule.kind must be one of ' + RULE_KINDS.map(x => x.id).join(', '));
            else {
                const rs = r.s === undefined ? 0 : r.s;
                if (!M.isInt(rs) || !M.isInt(r.len)) fail('rule needs integer s and len');
                else if (RULE_SPATIAL.indexOf(r.kind) >= 0) {
                    if (r.len < 100 || rs < 0 || (len && rs + r.len > len)) fail('rule s/len must sit on the ' + len + ' unit main loop with len >= 100');
                } else if (r.kind !== 'mirror' && r.len < 60) fail('rule.len is the timer period in frames and must be 60 or more');
            }
        }
        if (totalG > MAXGAD) fail('the part has more than 12 switches (main + branches)');
        if (totalT > NTILE) fail('the part has more than 32 floor tiles (main + branches)');
        if (need === 0) fail('at least one trick must be required to clear the stage');
        if (hints > MAX_HINTS) fail('at most four hint tiles a part');
    };
    M.validate = stage => {
        const errors = [];
        if (!stage || typeof stage !== 'object') return ['stage is not an object'];
        for (const k of ['id', 'title', 'sub', 'blurb', 'track', 'assets', 'props', 'supply', 'ranks', 'rivals']) if (!(k in stage)) errors.push('missing field ' + JSON.stringify(k));
        if (!M.isInt(stage.id) || stage.id < 1) errors.push('id must be a positive integer');
        else if (stage.track !== 'T' + stage.id) errors.push('track must be "T' + stage.id + '" to match the stage id');
        if (!M.textOk(stage.title, 28)) errors.push('title must be 1..28 allowed uppercase characters');
        if (!M.textOk(stage.sub, 40)) errors.push('sub must be 1..40 allowed uppercase characters');
        if ('story' in stage) {
            if (!(typeof stage.story === 'string' && stage.story.length <= 50) || ![...stage.story].every(c => TEXT_CHARS.indexOf(c) >= 0)) errors.push('story must be one line of at most 50 allowed uppercase characters');
        }
        if ('music' in stage && !(stage.music === 0 || (M.isInt(stage.music) && stage.music >= 2 && stage.music <= 8))) errors.push('music must be 0 (engine default) or a CD track 2..8');
        if (!(Array.isArray(stage.blurb) && stage.blurb.length === 2)) errors.push('blurb must be two lines');
        else stage.blurb.forEach((l, i) => { if (!M.textOk(l, 50)) errors.push('blurb line ' + (i + 1) + ' must be 1..50 allowed uppercase characters'); });
        const a = stage.assets || {};
        for (const k of ['floor', 'props', 'tex', 'y256', 'y256_x', 'char_x', 'char_y', 'char_tp', 'pal']) if (!(k in a)) errors.push('assets.' + k + ' is missing');
        if (a.floor && !M.assetOk(a.floor)) errors.push('assets.floor must be an 8.3 uppercase CD file name');
        if (a.props && !M.assetOk(a.props)) errors.push('assets.props must be an 8.3 uppercase CD file name');
        if (!(Array.isArray(a.tex) && a.tex.length >= 1 && a.tex.length <= 5 && a.tex.every(M.assetOk))) errors.push('assets.tex must list 1..5 texture pages');
        if (!M.assetOk(a.y256)) errors.push('assets.y256 must be an 8.3 uppercase CD file name');
        if (!M.assetOk(a.pal)) errors.push('assets.pal must be an 8.3 uppercase CD file name');
        for (const k of ['y256_x', 'char_x', 'char_y', 'char_tp']) if (!M.isInt(a[k])) errors.push('assets.' + k + ' must be an integer');
        const p = stage.props || {};
        for (const k of ['domino', 'pad', 'side', 'dom_dy']) if (!M.isInt(p[k])) { errors.push('props.' + k + ' must be an integer'); break; }
        if (!(M.isInt(stage.supply) && stage.supply >= 1 && stage.supply <= 500)) errors.push('supply must be 1..500 dominoes');
        const sc = stage.scenery || [];
        if (!Array.isArray(sc) || sc.length > 128) errors.push('scenery must be a list of at most 128 static props');
        else sc.forEach((q, i) => {
            const tag = 'scenery ' + (i + 1);
            for (const k of ['x', 'y', 'z', 'model', 'angle']) if (!M.isInt(q && q[k])) { errors.push(tag + '.' + k + ' must be an integer'); return; }
            if (!(q.model >= 0 && q.model <= 255)) errors.push(tag + '.model must be 0..255');
            if (!(q.angle >= 0 && q.angle <= 359)) errors.push(tag + '.angle must be 0..359 degrees');
            if ('variant' in q && !(M.isInt(q.variant) && q.variant >= 0 && q.variant <= 255)) errors.push(tag + '.variant must be 0..255');
        });
        if (!(Array.isArray(stage.ranks) && stage.ranks.length === N_RANKS && stage.ranks.every(v => M.isInt(v) && v > 0))) errors.push('ranks must be 8 positive integers');
        else if (stage.ranks.some((v, i) => i && stage.ranks[i - 1] >= v)) errors.push('ranks must rise from TOWN to UNIVERSE');
        if ('demo' in stage && typeof stage.demo !== 'boolean') errors.push('demo must be true (plays in the title attract demo) or false');
        if (!(Array.isArray(stage.rivals) && stage.rivals.length === N_RIVALS)) errors.push('rivals must list exactly 10 entries');
        else {
            stage.rivals.forEach((r, i) => {
                if (!r || !M.textOk(r.name, 10)) errors.push('rival ' + (i + 1) + ' name must be 1..10 allowed uppercase characters');
                if (!M.isInt(r && r.score) || r.score < 0) errors.push('rival ' + (i + 1) + ' score must be a non-negative integer');
                if (i && r && stage.rivals[i - 1] && r.score > stage.rivals[i - 1].score) errors.push('rival scores must be in descending order');
            });
        }
        if (stage.parts) {
            for (const k of ['loop', 'tricks', 'tiles', 'intruder', 'branches']) if (k in stage) errors.push(JSON.stringify(k) + ' must live inside parts when the stage has parts');
            if (!(Array.isArray(stage.parts) && stage.parts.length >= 1 && stage.parts.length <= 3)) errors.push('parts must list 1..3 parts');
            else stage.parts.forEach((part, i) => M.validatePart(part, 'part ' + (i + 1), errors));
        } else {
            for (const k of ['loop', 'tricks', 'tiles', 'intruder']) if (!(k in stage)) errors.push('missing field ' + JSON.stringify(k));
            M.validatePart(stage, '', errors);
        }
        return errors;
    };
    M.exportJson = stage => {
        const clean = JSON.parse(JSON.stringify(stage));
        const strip = o => { if (!o || typeof o !== 'object') return; for (const k of Object.keys(o)) { if (k[0] === '_') delete o[k]; else strip(o[k]); } };
        strip(clean);
        if (Array.isArray(clean.parts)) {
            clean.parts.forEach(p => {
                if (p.branches && p.branches.length === 0) delete p.branches;
                p.tricks = p.tricks || []; p.tiles = p.tiles || [];
                (p.branches || []).forEach(b => { b.tricks = b.tricks || []; b.tiles = b.tiles || []; });
            });
        } else {
            if (clean.branches && clean.branches.length === 0) delete clean.branches;
            (clean.branches || []).forEach(b => { b.tricks = b.tricks || []; b.tiles = b.tiles || []; });
        }
        return JSON.stringify(clean, null, 2) + '\n';
    };
    if (typeof module !== 'undefined' && module.exports) module.exports = M;
    else root.NRDominoModel = M;
})(typeof window !== 'undefined' ? window : globalThis);
