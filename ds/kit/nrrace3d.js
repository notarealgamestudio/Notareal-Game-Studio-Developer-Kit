/* nrrace3d.js - the racing game as the STUDIO plays and previews it: the real track map, the real objects
   (start grid, rival cars, checkpoints in driving order, boost pads, finish line) and a 3D chase camera that
   draws the circuit instead of a generic band of road.
 *
 *   NRRace3D.make(P, levelIndex, { attract })  -> { s, C, route, step(keys), draw(ctx), pick(px,py), restart() }
 *   NRRace3D.route(P, L)                       -> { pts, len, half }  the racing line through the map's road tiles
 *   NRRace3D.checkLevel(P, li)                 -> { ok, issues }      a real check of the race, not a platformer check
 *   NRRace3D.icon(ctx, type, colour, w, h)     -> draws the palette picture for a track object
 *   NRRace3D.carIcon(ctx, w, h, colour)        -> a rear view of a kart (editor previews)
 *
 * Physics, checkpoints and laps are plain data (headless, testable). Nothing here touches the DOM.
 */
(function (root) {
    'use strict';
    const R = {}, W = 320, H = 240, TILE = 16;
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const rgb = (c, a) => 'rgba(' + (c[0] | 0) + ',' + (c[1] | 0) + ',' + (c[2] | 0) + ',' + (a == null ? 1 : a) + ')';
    const mix = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
    const dark = (c, k) => [c[0] * k, c[1] * k, c[2] * k];
    const hash = n => { let x = Math.sin(n * 127.1 + 311.7) * 43758.5453; return x - Math.floor(x); };

    /* ---------------------------------------------------------------- the racing line from the real map */
    /* walkable for the racing line: road / line / kerb (collision class 0); tall grass and sand are pits, not road */
    const roadAt = (P, L, x, y) => {
        if (x < 0 || y < 0 || x >= L.w || y >= L.h) return false;
        const cols = (P.tileset && P.tileset.cols) || [];
        return (cols[L.map[y * L.w + x]] || 0) === 0;
    };
    const roadAtPoint = (P, L, x, y) => roadAt(P, L, Math.floor(x / TILE), Math.floor(y / TILE));
    const bfs = (P, L, a, b) => {
        if (!a || !b) return null;
        const key = (x, y) => y * L.w + x, prev = new Map(), q = [key(a.x, a.y)], seen = new Set([key(a.x, a.y)]), goal = key(b.x, b.y);
        if (seen.has(goal)) return [a, b];
        while (q.length) {
            const at = q.shift(), x = at % L.w, y = (at / L.w) | 0;
            for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
                const nx = x + dx, ny = y + dy;
                if (!roadAt(P, L, nx, ny)) continue;
                const nk = key(nx, ny);
                if (seen.has(nk)) continue;
                seen.add(nk); prev.set(nk, at);
                if (nk === goal) {
                    const out = [];
                    for (let k = goal; k !== key(a.x, a.y); k = prev.get(k)) out.push({ x: k % L.w, y: (k / L.w) | 0 });
                    out.push({ x: a.x, y: a.y }); return out.reverse();
                }
                q.push(nk);
            }
        }
        return null;
    };
    const chaikin = (pts, times) => {
        let p = pts;
        for (let k = 0; k < (times || 2); k++) {
            if (p.length < 4) break;
            const out = [p[0]];
            for (let i = 0; i < p.length - 1; i++) {
                const a = p[i], b = p[i + 1];
                out.push({ x: a.x * .75 + b.x * .25, y: a.y * .75 + b.y * .25 }, { x: a.x * .25 + b.x * .75, y: a.y * .25 + b.y * .75 });
            }
            out.push(p[p.length - 1]); p = out;
        }
        return p;
    };
    const lengthOf = pts => { let n = 0; for (let i = 1; i < pts.length; i++) n += Math.hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y); return n; };
    R.route = (P, L) => {
        if (!P || !L || !Array.isArray(L.map)) return null;
        const objs = (L.objects || []).filter(o => o && o.type);
        const start = objs.find(o => o.type === 'start'), goal = objs.find(o => o.type === 'goal');
        if (!start || !goal) return null;
        const checks = objs.filter(o => o.type === 'check');
        const nodes = [start].concat(checks, [goal]);
        const pts = [];
        let okRoad = true;
        for (let i = 0; i < nodes.length; i++) {
            const a = nodes[i], b = nodes[(i + 1) % nodes.length];
            const leg = bfs(P, L, a, b);
            if (leg) { leg.forEach((t, j) => { if (i === 0 || j) pts.push({ x: t.x * TILE + TILE / 2, y: t.y * TILE + TILE / 2 }); }); }
            else { okRoad = false; pts.push({ x: a.x * TILE + TILE / 2, y: a.y * TILE + TILE / 2 }, { x: b.x * TILE + TILE / 2, y: b.y * TILE + TILE / 2 }); }
        }
        if (pts.length < 4) return null;
        /* close the loop */
        const first = pts[0], last = pts[pts.length - 1];
        if (Math.hypot(first.x - last.x, first.y - last.y) > 2) pts.push({ x: first.x, y: first.y });
        const smooth = chaikin(pts, 2);
        /* The road is not one width all the way round. Measure it along each point's normal so a wide start
           straight does not make the 3D road spill across narrower corners, and so the roadside props can be
           placed against the real edge instead of the start-line edge. */
        const measure = (p, i) => {
            const a = smooth[Math.max(0, i - 3)], b = smooth[Math.min(smooth.length - 1, i + 3)];
            const h = Math.atan2(b.y - a.y, b.x - a.x), nx = -Math.sin(h), ny = Math.cos(h);
            let left = 0, right = 0;
            for (let d = 2; d <= 64; d += 2) { if (!roadAtPoint(P, L, p.x + nx * d, p.y + ny * d)) break; left = d; }
            for (let d = 2; d <= 64; d += 2) { if (!roadAtPoint(P, L, p.x - nx * d, p.y - ny * d)) break; right = d; }
            p.nx = nx; p.ny = ny;
            /* The BFS line can hug one edge of a wide road. Use the full local span, symmetrically, so the
               road does not pinch to 16 px on the edge and cut through the scenery. */
            const w = clamp((left + right) / 2, 16, 40);
            p.halfL = w; p.halfR = w; p.half = w;
        };
        smooth.forEach(measure);
        /* a smoothed corner can land on the grass: keep the last believable width rather than a 16 px road */
        for (let i = 1; i < smooth.length; i++) if (smooth[i].halfL + smooth[i].halfR < 20) {
            smooth[i].halfL = smooth[i - 1].halfL; smooth[i].halfR = smooth[i - 1].halfR; smooth[i].half = smooth[i - 1].half;
        }
        const widths = smooth.map(p => p.half).sort((a, b) => a - b);
        const half = clamp(widths[widths.length >> 1] || 20, 20, 40);
        const out = { pts: smooth, len: lengthOf(smooth), half: half, fromRoad: okRoad };
        out.halfAt = (x, y) => { const n = nearestOnRoute(out, x, y), p = out.pts[n.i]; return p ? Math.max(10, p.half) : half; };
        let acc = 0; out.pts.forEach((p, i) => { if (i) acc += Math.hypot(p.x - out.pts[i - 1].x, p.y - out.pts[i - 1].y); p.d = acc; });
        /* the road only needs a point every ~12 px to look smooth: fewer quads keeps 60 fps on a laptop */
        out.road = []; for (let d = 0; d <= out.len; d += 12) out.road.push(pointAt(out, d));
        return out;
    };
    const pointAt = (route, d) => {
        const pts = route.pts, len = route.len || 1;
        d = ((d % len) + len) % len;
        let lo = 0, hi = pts.length - 1;
        while (lo < hi - 1) { const mid = (lo + hi) >> 1; if (pts[mid].d <= d) lo = mid; else hi = mid; }
        const a = pts[lo], b = pts[Math.min(pts.length - 1, lo + 1)], span = Math.max(.0001, b.d - a.d), t = clamp((d - a.d) / span, 0, 1);
        const lerp = (u, v) => u != null && v != null ? u + (v - u) * t : (u != null ? u : v);
        const halfL = lerp(a.halfL, b.halfL), halfR = lerp(a.halfR, b.halfR);
        return { x: a.x + (b.x - a.x) * t, y: a.y + (b.y - a.y) * t, heading: Math.atan2(b.y - a.y, b.x - a.x), halfL: halfL, halfR: halfR, half: halfL != null && halfR != null ? Math.min(halfL, halfR) : (halfL || halfR) };
    };
    const nearestOnRoute = (route, x, y) => {
        let best = { d: 0, dist: 1e9 };
        for (let i = 0; i < route.pts.length; i++) { const p = route.pts[i], q = Math.hypot(p.x - x, p.y - y); if (q < best.dist) best = { d: p.d || 0, dist: q, i: i }; }
        return best;
    };

    /* Roadside props are generated from the racing line, but only where the map really has grass. */
    R.decor = (P, L, route, levelIndex) => {
        const out = [];
        const clearOfRoad = (x, y) => {
            if (x < 0 || y < 0 || x >= L.w * TILE || y >= L.h * TILE) return false;
            if (roadAtPoint(P, L, x, y)) return false;
            for (let a = 0; a < 8; a++) { const t = a * Math.PI / 4; if (roadAtPoint(P, L, x + Math.cos(t) * 9, y + Math.sin(t) * 9)) return false; }
            return nearestOnRoute(route, x, y).dist > Math.max(22, route.half + 8);
        };
        let n = 0;
        for (let d = 20; d < route.len - 10; d += 34) {
            const p = pointAt(route, d), fw = { x: Math.cos(p.heading), y: Math.sin(p.heading) }, nx = -fw.y, ny = fw.x;
            for (const side of [-1, 1]) {
                const h = hash(d * 1.7 + side * 11 + (levelIndex || 0) * 31);
                if (h < .26) continue;
                const local = side > 0 ? (p.halfL || route.half) : (p.halfR || route.half);
                const rnd = hash(d * 2.3 + side);
                let x = 0, y = 0, found = false;
                for (const extra of [18, 32, 48, 66, 88]) {
                    x = p.x + nx * side * (local + extra + rnd * 18); y = p.y + ny * side * (local + extra + rnd * 18);
                    if (clearOfRoad(x, y)) { found = true; break; }
                }
                if (!found) continue;
                const kind = h > .82 ? 'tree' : h > .68 ? 'pine' : h > .55 ? 'bush' : h > .47 ? 'rock' : h > .40 ? 'sign' : h > .34 ? 'lamp' : 'billboard';
                out.push({ x: x, y: y, kind: kind, size: .7 + hash(d * 5.1 + side) * .9, seed: n++ });
            }
        }
        out.sort((a, b) => b.seed - a.seed);
        return out;
    };

    /* ---------------------------------------------------------------- a race */
    R.make = (P, levelIndex, opts) => {
        const o = opts || {}, L = (P.levels || [])[levelIndex || 0];
        if (!L) throw new Error('the racing game has no track');
        const route = R.route(P, L);
        if (!route) throw new Error('this track has no start grid and finish line yet');
        const RC = Object.assign({}, P.race || {}, o.race || {}), od = (L.objects || []);
        const start = od.find(q => q.type === 'start') || { x: 0, y: 0 };
        const goal = od.find(q => q.type === 'goal') || start;
        const checks = od.filter(q => q.type === 'check').sort((a, b) => (a.seq || 0) - (b.seq || 0));
        const boosts = od.filter(q => q.type === 'coin');
        const rivals = od.filter(q => q.type === 'walker');
        const C = {
            laps: Math.max(1, Math.min(9, +RC.laps || 3)), rivals: Math.max(0, Math.min(3, +RC.rivals || 0)),
            rivalPct: Math.max(40, Math.min(130, +RC.rivalPct || 92)), top: Math.max(1, Math.min(6, +RC.top || 3)),
            car: Array.isArray(RC.car) ? RC.car.slice(0, 3) : [214, 40, 40], rival: Array.isArray(RC.rival) ? RC.rival.slice(0, 3) : [40, 90, 220],
            checkCol: Array.isArray(RC.checkCol) ? RC.checkCol.slice(0, 3) : [255, 210, 60], finish: String(RC.finish || 'FINISH').slice(0, 12).toUpperCase(),
            boost: Math.max(1, Math.min(3, +RC.boost || 2)), sky: Array.isArray(RC.sky) ? RC.sky.slice(0, 3) : [104, 174, 245],
            ground: Array.isArray(RC.ground) ? RC.ground.slice(0, 3) : [64, 154, 72], title: String(RC.title || (P.meta && P.meta.title) || 'RACE')
        };
        const maxSpeed = 120 + C.top * 26;                                   // world pixels per second
        const sp = pointAt(route, 0);
        const s = {
            status: 'play', x: sp.x, y: sp.y, heading: sp.heading, speed: 0, time: Math.max(20, +RC.seconds || 90), t: 0,
            lap: 1, next: 0, checks: checks.length, hits: [], place: 1, msg: '', msgT: 0, shake: 0, spray: 0, wrong: 0,
            auto: !!o.attract, best: 0, lapAt: 0, drift: 0, steer: 0, finish: goal, progress: 0, route: route, u: 0
        };
        const rvs = rivals.slice(0, C.rivals).map((r, i) => ({ obj: r, u: route.len * (0.86 + i * 0.035), off: (i - (rivals.length - 1) / 2) * 9, speed: maxSpeed * C.rivalPct / 100 * (0.94 + i * 0.03), lap: 1 }));
        const tile = (x, y) => {
            const tx = Math.floor(x / TILE), ty = Math.floor(y / TILE);
            if (tx < 0 || ty < 0 || tx >= L.w || ty >= L.h) return 1;
            const cols = (P.tileset && P.tileset.cols) || [];
            return cols[L.map[ty * L.w + tx]] || 0;
        };
        const startTile = { x: start.x, y: start.y };
        const reset = () => { const p = pointAt(route, 0); s.x = p.x; s.y = p.y; s.heading = p.heading; s.speed = 0; s.next = 0; };
        const pass = () => {
            /* checkpoints in driving order, then the finish line (and a new lap) */
            if (s.next < checks.length) {
                const c = checks[s.next], cx = c.x * TILE + TILE / 2, cy = c.y * TILE + TILE / 2;
                const gate = route.halfAt ? route.halfAt(cx, cy) : route.half;
                if (Math.hypot(cx - s.x, cy - s.y) < gate + 16) { s.next++; s.time += 6; s.msg = 'CHECKPOINT ' + s.next + '/' + checks.length; s.msgT = 80; }
            } else {
                const gx = goal.x * TILE + TILE / 2, gy = goal.y * TILE + TILE / 2;
                const gate = route.halfAt ? route.halfAt(gx, gy) : route.half;
                if (Math.hypot(gx - s.x, gy - s.y) < gate + 16) {
                    if (s.lap >= C.laps) { s.status = 'win'; s.msg = 'FINISH!'; s.msgT = 999; s.time += 20; }
                    else { s.lap++; s.next = 0; s.time += 12; s.msg = 'LAP ' + s.lap + '/' + C.laps; s.msgT = 90; }
                }
            }
        };
        const step = keys => {
            const k = keys || {};
            if (s.status !== 'play') return s;
            s.t++; s.time -= 1 / 60; if (s.msgT > 0) s.msgT--; if (s.shake > 0) s.shake--;
            if (s.auto) {
                /* the preview is a camera car on the racing line: it always drives the real circuit cleanly */
                const lapLen = route.len || 1;
                s.u += (maxSpeed * .78) / 60;
                const p = pointAt(route, s.u), ahead = pointAt(route, s.u + 26);
                s.x = p.x; s.y = p.y; s.heading = p.heading; s.speed = maxSpeed * .78;
                s.steer = clamp((((ahead.x - p.x) * -Math.sin(p.heading) + (ahead.y - p.y) * Math.cos(p.heading)) / 20), -1, 1);
                s.drift = Math.abs(s.steer) * .7;
                if (s.u >= lapLen) { s.u -= lapLen; if (s.lap >= C.laps) { s.lap = 1; } else s.lap++; }
                s.next = Math.min(checks.length, Math.floor(s.u / lapLen * (checks.length + 1)));
                s.place = 1; s.progress = s.u; s.time = 99;
                if (s.lap === C.laps && s.u > lapLen * .985) { s.status = 'win'; }
                return s;
            }
            let steer = (k.ArrowRight ? 1 : 0) - (k.ArrowLeft ? 1 : 0), gas = !!k.ArrowUp, brake = !!k.ArrowDown;
            s.steer += (steer - s.steer) * .25;
            const grip = tile(s.x, s.y) === 2 ? .55 : 1;
            const turn = (1.7 + Math.min(1.2, s.speed / maxSpeed)) * grip;
            s.heading += s.steer * turn / 60 * (s.speed > 6 ? 1 : .35);
            const target = gas ? maxSpeed * grip : 0;
            if (gas) s.speed = Math.min(maxSpeed * grip, s.speed + (Math.abs(s.steer) > .5 ? 120 : 160) / 60);
            else if (brake) s.speed = Math.max(-36, s.speed - 280 / 60);
            else s.speed = Math.max(0, s.speed - 70 / 60);
            if (s.speed > target && gas) s.speed = Math.max(target, s.speed - 60 / 60);
            s.drift += (Math.abs(s.steer) * s.speed / maxSpeed - s.drift) * .2;
            const nx = s.x + Math.cos(s.heading) * s.speed / 60, ny = s.y + Math.sin(s.heading) * s.speed / 60;
            const cls = tile(nx, ny);
            if (cls === 1) { s.speed *= -.18; s.shake = 12; s.msg = 'WALL'; s.msgT = 30; }
            else if (cls === 3) {
                const cp = s.next > 0 ? checks[s.next - 1] : startTile;
                s.x = cp.x * TILE + TILE / 2; s.y = cp.y * TILE + TILE / 2; s.speed = 0; s.next = Math.max(0, s.next - 1);
                s.time = Math.max(1, s.time - 3); s.msg = 'WATER - BACK TO CHECKPOINT'; s.msgT = 70;
            } else { s.x = nx; s.y = ny; if (cls === 2) s.spray = 8; }
            if (s.spray > 0) s.spray--;
            const roadCentred = nearestOnRoute(route, s.x, s.y).dist < route.half + 14;
            s.wrong = roadCentred ? 0 : s.wrong + 1;
            if (s.wrong > 150) { s.msg = 'WRONG WAY'; s.msgT = 20; }
            for (const b of boosts) if (Math.hypot(b.x * TILE + 8 - s.x, b.y * TILE + 8 - s.y) < 18 && s.speed > 20) s.speed = Math.min(maxSpeed * 1.25, s.speed + 26 * C.boost);
            pass();
            for (const r of rvs) { r.u += r.speed / 60; if (r.u > route.len) { r.u -= route.len; r.lap++; } }
            s.place = 1 + rvs.filter(r => r.lap > s.lap || (r.lap === s.lap && r.u > nearestOnRoute(route, s.x, s.y).d)).length;
            s.progress = nearestOnRoute(route, s.x, s.y).d;
            if (s.time <= 0) { s.status = 'lose'; s.msg = 'TIME UP'; s.msgT = 999; }
            return s;
        };

        /* ---------------------------------------------------------------- draw */
        const project = (cam, wx, wy) => {
            const dx = wx - cam.x, dy = wy - cam.y, cf = Math.cos(cam.h), sf = Math.sin(cam.h);
            const rz = dx * cf + dy * sf, rx = -dx * sf + dy * cf;
            if (rz < 6) return null;
            return { x: W / 2 + rx * cam.f / rz, y: cam.hr + cam.height * cam.f / rz, z: rz, k: cam.f / rz };
        };
        const decor = R.decor(P, L, route, levelIndex);
        const drawCar = (g, x, y, w, colour, lean, player, drift) => {
            const h = w * .62, accent = dark(colour, .55), light = mix(colour, [255, 255, 255], .35);
            /* shadow */
            g.fillStyle = 'rgba(0,0,0,.28)'; g.beginPath(); g.ellipse(x, y + h * .34, w * .5, h * .16, 0, 0, 6.283); g.fill();
            /* rear wheels */
            g.fillStyle = '#16161c'; g.fillRect(x - w * .48, y + h * .02, w * .16, h * .34); g.fillRect(x + w * .32, y + h * .02, w * .16, h * .34);
            /* body */
            g.fillStyle = rgb(colour); g.beginPath();
            g.moveTo(x - w * .38, y + h * .18); g.lineTo(x - w * .45, y - h * .12); g.lineTo(x - w * .28, y - h * .34);
            g.lineTo(x + w * .28, y - h * .34); g.lineTo(x + w * .45, y - h * .12); g.lineTo(x + w * .38, y + h * .18); g.closePath(); g.fill();
            g.fillStyle = rgb(accent); g.fillRect(x - w * .34, y + h * .08, w * .68, h * .1);
            /* spoiler */
            g.fillStyle = rgb(accent); g.fillRect(x - w * .46, y - h * .44, w * .92, h * .09);
            g.fillStyle = rgb(light); g.fillRect(x - w * .34, y - h * .33, w * .68, h * .06);
            /* cockpit + driver */
            g.fillStyle = 'rgba(24,34,58,.92)'; g.beginPath(); g.ellipse(x, y - h * .18, w * .23, h * .18, 0, 0, 6.283); g.fill();
            g.fillStyle = player ? '#f0c8a0' : '#d8b090'; g.beginPath(); g.arc(x, y - h * .24, w * .09, 0, 6.283); g.fill();
            g.fillStyle = rgb(light); g.beginPath(); g.arc(x, y - h * .29, w * .1, Math.PI, 0); g.fill();
            /* lights */
            g.fillStyle = '#ffe9a8'; g.fillRect(x - w * .3, y - h * .04, w * .1, h * .06); g.fillRect(x + w * .2, y - h * .04, w * .1, h * .06);
            /* lean / drift smoke */
            if (lean) { g.fillStyle = 'rgba(255,255,255,.16)'; g.fillRect(x - w * .46 + lean * 4, y + h * .16, w * .92, h * .05); }
            if (drift > .55) { g.fillStyle = 'rgba(210,210,210,.32)'; g.beginPath(); g.arc(x - w * .4, y + h * .3, w * .1, 0, 6.283); g.arc(x + w * .4, y + h * .3, w * .1, 0, 6.283); g.fill(); }
        };
        R._car = drawCar;
        const objectScreen = [];
        const draw = g => {
            if (!g) return s;
            const cam = { x: s.x - Math.cos(s.heading) * 30, y: s.y - Math.sin(s.heading) * 30, h: s.heading, height: 27, hr: H * .40, f: 300 };
            const shake = s.shake > 0 ? (s.shake % 4 < 2 ? -2 : 2) : 0;
            g.save(); if (shake) g.translate(shake, 0);
            /* sky */
            const skyTop = mix(C.sky, [255, 255, 255], .25), skyLow = mix(C.sky, [252, 226, 190], .42);
            const sky = g.createLinearGradient(0, 0, 0, cam.hr + 12); sky.addColorStop(0, rgb(skyTop)); sky.addColorStop(1, rgb(skyLow));
            g.fillStyle = sky; g.fillRect(0, 0, W, cam.hr + 12);
            /* sun */
            const sunX = W * .72 - ((cam.h * 40) % 120), sunY = cam.hr * .38;
            const glow = g.createRadialGradient(sunX, sunY, 2, sunX, sunY, 42); glow.addColorStop(0, 'rgba(255,246,210,.95)'); glow.addColorStop(.45, 'rgba(255,232,170,.35)'); glow.addColorStop(1, 'rgba(255,232,170,0)');
            g.fillStyle = glow; g.beginPath(); g.arc(sunX, sunY, 42, 0, 6.283); g.fill();
            g.fillStyle = '#fff6d0'; g.beginPath(); g.arc(sunX, sunY, 12, 0, 6.283); g.fill();
            /* clouds */
            for (let i = 0; i < 5; i++) {
                const cx = ((i * 89 + 30 - cam.h * 26) % (W + 90)) - 30, cy = 18 + (i * 17) % 40, r = 12 + (i % 3) * 7;
                g.fillStyle = 'rgba(255,255,255,' + (.26 + (i % 3) * .08) + ')';
                g.beginPath(); g.arc(cx, cy, r, 0, 6.283); g.arc(cx + r * .8, cy + 3, r * .72, 0, 6.283); g.arc(cx - r * .8, cy + 4, r * .6, 0, 6.283); g.fill();
            }
            /* distant hills, two layers */
            for (let layer = 0; layer < 2; layer++) {
                const base = cam.hr + 2 + layer * 5, amp = 16 - layer * 6, col = layer ? mix(C.sky, [84, 132, 92], .55) : mix(C.sky, [120, 170, 190], .42);
                g.fillStyle = rgb(col, .9); g.beginPath(); g.moveTo(0, base);
                for (let x = 0; x <= W; x += 10) g.lineTo(x, base - amp * (.45 + .55 * Math.sin((x + cam.h * 40 + layer * 60) / 44 + layer)));
                g.lineTo(W, base + 20); g.lineTo(0, base + 20); g.closePath(); g.fill();
            }
            /* ground */
            const grd = g.createLinearGradient(0, cam.hr, 0, H); grd.addColorStop(0, rgb(mix(C.ground, C.sky, .34))); grd.addColorStop(.5, rgb(C.ground)); grd.addColorStop(1, rgb(dark(C.ground, .78)));
            g.fillStyle = grd; g.fillRect(0, cam.hr, W, H - cam.hr);
            /* ground texture: mowing bands that follow perspective */
            for (let i = 0; i < 9; i++) { const y = cam.hr + Math.pow(i / 9, 1.8) * (H - cam.hr); g.fillStyle = 'rgba(255,255,255,' + (i % 2 ? .035 : .02) + ')'; g.fillRect(0, y, W, 2 + i * .8); }

            /* road: every segment far to near, with kerbs and markings */
            const segs = [];
            const roadPts = route.road || route.pts;
            for (let i = 0; i < roadPts.length - 1; i++) {
                const a = roadPts[i], b = roadPts[i + 1];
                const px = project(cam, a.x, a.y), qx = project(cam, b.x, b.y);
                if (!px || !qx) continue;
                if (px.z > 620) continue;
                segs.push({ a: a, b: b, pa: px, pb: qx, z: Math.max(px.z, qx.z) });
            }
            segs.sort((a, b) => b.z - a.z);
            for (let i = 0; i < segs.length; i++) {
                const sg = segs[i], A = sg.a, B = sg.b, pa = sg.pa, pb = sg.pb;
                const dx = B.x - A.x, dy = B.y - A.y, n = Math.hypot(dx, dy) || 1, nx = -dy / n, ny = dx / n;
                const eA = A.halfL || route.half, eB = B.halfL || route.half;
                const rA = A.halfR || route.half, rB = B.halfR || route.half;
                const projectQuad = (la, lb, ra, rb) => {
                    const p1 = project(cam, A.x + nx * la, A.y + ny * la), p2 = project(cam, B.x + nx * lb, B.y + ny * lb);
                    const p3 = project(cam, B.x - nx * rb, B.y - ny * rb), p4 = project(cam, A.x - nx * ra, A.y - ny * ra);
                    return p1 && p2 && p3 && p4 ? [p1, p2, p3, p4] : null;
                };
                /* gravel / sand shoulder */
                const out = projectQuad(eA + 7, eB + 7, rA + 7, rB + 7);
                if (out) { g.fillStyle = 'rgba(170,150,110,.55)'; poly(g, out); }
                const road = projectQuad(eA, eB, rA, rB);
                if (road) {
                    const shade = .78 + (i % 3) * .05;
                    g.fillStyle = rgb([88 * shade, 88 * shade, 96 * shade]); poly(g, road);
                    /* asphalt texture: faint seams across the road */
                    if (i % 2 === 0) { g.strokeStyle = 'rgba(255,255,255,.05)'; g.lineWidth = 1; g.beginPath(); g.moveTo(road[0].x, road[0].y); g.lineTo(road[3].x, road[3].y); g.stroke(); }
                    /* kerbs follow each side's own width, so they never float over the grass */
                    for (const side of [1, -1]) {
                        const a = side > 0 ? eA : rA, b = side > 0 ? eB : rB;
                        const k1 = project(cam, A.x + nx * a * side, A.y + ny * a * side), k2 = project(cam, B.x + nx * b * side, B.y + ny * b * side);
                        const k3 = project(cam, B.x + nx * (b + 4) * side, B.y + ny * (b + 4) * side), k4 = project(cam, A.x + nx * (a + 4) * side, A.y + ny * (a + 4) * side);
                        if (k1 && k2 && k3 && k4) { g.fillStyle = (i % 2) ? '#e8e8ec' : '#d23c3c'; poly(g, [k1, k2, k3, k4]); }
                    }
                    /* centre dashes */
                    if (i % 3 === 0) {
                        const c1 = project(cam, A.x + nx * 1.4, A.y + ny * 1.4), c2 = project(cam, B.x + nx * 1.4, B.y + ny * 1.4), c3 = project(cam, B.x - nx * 1.4, B.y - ny * 1.4), c4 = project(cam, A.x - nx * 1.4, A.y - ny * 1.4);
                        if (c1 && c2 && c3 && c4) { g.fillStyle = 'rgba(250,250,235,.8)'; poly(g, [c1, c2, c3, c4]); }
                    }
                }
            }

            /* scenery + track objects + rivals, far to near */
            const items = [];
            for (const d of decor) { const p = project(cam, d.x, d.y); if (p && p.z > 150 && p.z < 560) items.push({ z: p.z, kind: 'decor', p: p, d: d }); }
            for (const o of od) {
                if (o.type !== 'check' && o.type !== 'goal' && o.type !== 'coin') continue;
                const p = project(cam, o.x * TILE + 8, o.y * TILE + 8);
                /* gates are only useful when you are about to drive through them: far ones on the other side of the
                   loop just clutter the view (and they are still in the Level map and palette to edit) */
                if (p && ((o.type === 'coin' && p.z > 45 && p.z < 560) || ((o.type === 'check' || o.type === 'goal') && p.z > 160 && p.z < 320))) items.push({ z: p.z, kind: o.type, p: p, o: o });
            }
            for (const r of rvs) { const rp = pointAt(route, r.u), p = project(cam, rp.x, rp.y); if (p && p.z > 48 && p.z < 520) items.push({ z: p.z, kind: 'rival', p: p, r: r, heading: rp.heading }); }
            items.sort((a, b) => b.z - a.z);
            objectScreen.length = 0;
            for (const it of items) {
                const z = it.z, k = it.p.k;
                if (it.kind === 'decor') {
                    const d = it.d, fog = clamp(1 - z / 620, 0, 1), sc = Math.min(clamp(k * 1.1, .08, 2.1) * d.size, 1.8);
                    const base = { x: it.p.x, y: it.p.y };
                    const shade = mix([30, 78, 42], blendTo(C.sky, .3), .12 + .34 * fog);
                    if (d.kind === 'tree') {
                        g.fillStyle = '#5a4630'; g.fillRect(base.x - 2 * sc, base.y - 22 * sc, 4 * sc, 22 * sc);
                        g.fillStyle = rgb(shade); g.beginPath(); g.arc(base.x, base.y - 30 * sc, 12 * sc, 0, 6.283); g.arc(base.x - 9 * sc, base.y - 24 * sc, 8 * sc, 0, 6.283); g.arc(base.x + 9 * sc, base.y - 24 * sc, 8 * sc, 0, 6.283); g.fill();
                    } else if (d.kind === 'pine') {
                        g.fillStyle = '#4a3a28'; g.fillRect(base.x - 1.5 * sc, base.y - 12 * sc, 3 * sc, 12 * sc);
                        g.fillStyle = rgb(mix([26, 72, 44], C.sky, .25 * fog));
                        for (let j = 0; j < 3; j++) { const w = (12 - j * 3) * sc, y = base.y - (10 + j * 9) * sc; g.beginPath(); g.moveTo(base.x, y - 12 * sc); g.lineTo(base.x - w, y); g.lineTo(base.x + w, y); g.closePath(); g.fill(); }
                    } else if (d.kind === 'bush') {
                        g.fillStyle = rgb(mix([54, 120, 62], C.sky, .2 * fog)); g.beginPath(); g.arc(base.x - 5 * sc, base.y - 5 * sc, 7 * sc, 0, 6.283); g.arc(base.x + 5 * sc, base.y - 6 * sc, 6 * sc, 0, 6.283); g.fill();
                    } else if (d.kind === 'rock') {
                        g.fillStyle = rgb(mix([132, 128, 122], C.sky, .18 * fog)); g.beginPath(); g.moveTo(base.x - 8 * sc, base.y); g.lineTo(base.x - 5 * sc, base.y - 9 * sc); g.lineTo(base.x + 3 * sc, base.y - 11 * sc); g.lineTo(base.x + 8 * sc, base.y - 3 * sc); g.lineTo(base.x + 6 * sc, base.y); g.closePath(); g.fill();
                    } else if (d.kind === 'sign') {
                        g.fillStyle = '#8a8272'; g.fillRect(base.x - 1.5 * sc, base.y - 16 * sc, 3 * sc, 16 * sc);
                        g.fillStyle = '#f2d24a'; g.fillRect(base.x - 8 * sc, base.y - 22 * sc, 16 * sc, 8 * sc);
                        g.fillStyle = '#2a2418'; g.fillRect(base.x - 5 * sc, base.y - 19 * sc, 10 * sc, 2 * sc);
                    } else if (d.kind === 'lamp') {
                        g.fillStyle = '#4a4a56'; g.fillRect(base.x - 1 * sc, base.y - 26 * sc, 2 * sc, 26 * sc); g.fillRect(base.x - 1 * sc, base.y - 27 * sc, 7 * sc, 2 * sc);
                        g.fillStyle = 'rgba(255,238,170,.9)'; g.beginPath(); g.arc(base.x + 6 * sc, base.y - 25 * sc, 2.4 * sc, 0, 6.283); g.fill();
                    } else {
                        g.fillStyle = '#3a3a44'; g.fillRect(base.x - 10 * sc, base.y - 18 * sc, 2 * sc, 18 * sc); g.fillRect(base.x + 8 * sc, base.y - 18 * sc, 2 * sc, 18 * sc);
                        g.fillStyle = rgb(C.rival); g.fillRect(base.x - 12 * sc, base.y - 32 * sc, 24 * sc, 14 * sc);
                        g.fillStyle = 'rgba(255,255,255,.75)'; g.fillRect(base.x - 8 * sc, base.y - 28 * sc, 16 * sc, 2 * sc);
                    }
                } else if (it.kind === 'check' || it.kind === 'goal') {
                    /* a gate you are already under would fill the screen: draw it from a distance, not at the start line */
                    if (z < 140) continue;
                    const finish = it.kind === 'goal', col = finish ? [240, 240, 240] : C.checkCol, sc = clamp(k * 1.5, .12, 1.6);
                    const gateRoad = route.halfAt ? route.halfAt(o.x * TILE + 8, o.y * TILE + 8) : route.half;
                    const half = Math.min(gateRoad * 1.05 * k * 1.5, W * .17), x = it.p.x, y = it.p.y;
                    if (x + half < 0 || x - half > W) continue;
                    g.fillStyle = '#e8e8f0'; g.fillRect(x - half, y - 31 * sc, 3, 31 * sc); g.fillRect(x + half - 3, y - 31 * sc, 3, 31 * sc);
                    g.fillStyle = 'rgba(20,22,28,.35)'; g.fillRect(x - half, y - 2, 3, 2); g.fillRect(x + half - 3, y - 2, 3, 2);
                    if (finish) {
                        g.fillStyle = '#1a1a20'; g.fillRect(x - half - 1, y - 38 * sc - 1, half * 2 + 4, 8 * sc + 2);
                        g.fillStyle = rgb(col); g.fillRect(x - half, y - 37 * sc, half * 2 + 2, 7 * sc);
                        for (let j = 0; j < 10; j++) for (let r = 0; r < 2; r++) { g.fillStyle = (j + r) % 2 ? '#1a1a20' : '#fff'; g.fillRect(x - half + j * (half * 2) / 10, y - 37 * sc + r * 3.5 * sc, (half * 2) / 10, 3.5 * sc); }
                    } else {
                        g.fillStyle = '#2a2518'; g.fillRect(x - half - 1, y - 32 * sc - 1, half * 2 + 4, 9 * sc + 2);
                        g.fillStyle = rgb(col); g.fillRect(x - half, y - 31 * sc, half * 2 + 2, 7 * sc);
                        g.fillStyle = 'rgba(60,48,10,.28)'; g.fillRect(x - half, y - 24 * sc, half * 2 + 2, 1.5 * sc);
                        g.fillStyle = '#2a2a20';
                        g.font = 'bold ' + Math.max(6, Math.round(8 * sc)) + 'px monospace'; g.textAlign = 'center';
                        if (half > 36) g.fillText('CHECK ' + (checks.indexOf(it.o) + 1), x, y - 26 * sc);
                    }
                    objectScreen.push({ x: x, y: y - 20 * sc, r: Math.max(16, 22 * sc), o: it.o, type: it.kind });
                } else if (it.kind === 'coin') {
                    const r = Math.min(Math.max(8, route.half * .8 * k * 1.4), 38), x = it.p.x, y = it.p.y;
                    g.fillStyle = 'rgba(70,220,255,.35)'; g.beginPath(); g.ellipse(x, y, r, r * .32, 0, 0, 6.283); g.fill();
                    g.fillStyle = 'rgba(250,240,140,.9)';
                    for (let j = 0; j < 3; j++) { const yy = y - j * r * .22; g.beginPath(); g.moveTo(x - r * .55, yy); g.lineTo(x, yy - r * .3); g.lineTo(x + r * .55, yy); g.lineTo(x, yy + r * .12); g.closePath(); g.fill(); }
                    objectScreen.push({ x: x, y: y, r: Math.max(12, r * .8), o: it.o, type: 'coin' });
                } else if (it.kind === 'rival') {
                    const w = clamp(k * 34, 6, 64), x = it.p.x, y = it.p.y;
                    drawCar(g, x, y, w, C.rival, 0, false, 0);
                    objectScreen.push({ x: x, y: y - w * .2, r: Math.max(10, w * .55), rival: it.r, type: 'walker' });
                }
            }
            /* the start grid, a painted box on the road near the car */
            {
                const p = project(cam, start.x * TILE + 8, start.y * TILE + 8);
                if (p) {
                    const startRoad = route.halfAt ? route.halfAt(start.x * TILE + 8, start.y * TILE + 8) : route.half;
                    const w = clamp(startRoad * 2 * p.k, 10, 120);
                    g.fillStyle = 'rgba(250,250,250,.16)'; g.fillRect(p.x - w / 2, p.y - 4, w, 8);
                    for (let i = 0; i < 8; i++) { g.fillStyle = i % 2 ? '#fff' : '#1a1a20'; g.fillRect(p.x - w / 2 + i * w / 8, p.y - 4, w / 8, 8); }
                    objectScreen.push({ x: p.x, y: p.y, r: 16, o: { type: 'start' }, type: 'start' });
                }
            }
            /* player kart */
            const drift = s.drift, lean = s.steer;
            const bob = Math.sin(s.t * .22) * Math.min(2, s.speed / 90);
            drawCar(g, W / 2 + lean * 10, H - 48 + bob, 74, C.car, lean, true, drift);
            objectScreen.push({ x: W / 2 + lean * 10, y: H - 58, r: 46, o: { type: 'start' }, type: 'start' });
            if (s.speed > maxSpeed * .8) { g.strokeStyle = 'rgba(255,255,255,.35)'; g.lineWidth = 1; for (let i = 0; i < 8; i++) { const x = (i * 43 + s.t * 9) % W; g.beginPath(); g.moveTo(x, H * .55 + (i % 4) * 12); g.lineTo(x - 8, H * .55 + (i % 4) * 12 + 10); g.stroke(); } }
            if (s.spray > 0) { g.fillStyle = 'rgba(180,160,110,.5)'; for (let i = 0; i < 10; i++) g.fillRect(W / 2 + (hash(s.t + i) - .5) * 70, H - 26 - hash(i + s.t) * 12, 3, 3); }

            /* HUD */
            g.fillStyle = 'rgba(10,14,26,.62)'; g.fillRect(0, 0, W, 24);
            g.fillStyle = '#fff'; g.font = 'bold 10px monospace'; g.textAlign = 'left';
            g.fillText('LAP ' + Math.min(s.lap, C.laps) + '/' + C.laps, 6, 15);
            g.fillText('POS ' + s.place + '/' + (rvs.length + 1), 72, 15);
            const tm = Math.max(0, Math.round(s.time)); g.textAlign = 'center';
            g.fillStyle = tm < 15 ? '#ff6a5a' : '#fff'; g.fillText('TIME ' + tm, W / 2, 15);
            g.textAlign = 'right'; g.fillStyle = rgb(C.checkCol); g.fillText('CHECK ' + s.next + '/' + s.checks, W - 6, 15);
            /* speedometer */
            const cx = W - 46, cy = H - 34, rad = 24, spd = clamp(s.speed / (120 + C.top * 26), 0, 1.25);
            g.fillStyle = 'rgba(10,14,26,.55)'; g.beginPath(); g.arc(cx, cy, rad + 6, 0, 6.283); g.fill();
            g.strokeStyle = 'rgba(255,255,255,.22)'; g.lineWidth = 5; g.beginPath(); g.arc(cx, cy, rad, Math.PI * .75, Math.PI * 2.25); g.stroke();
            g.strokeStyle = spd > .92 ? '#ff7a4a' : rgb(mix([90, 220, 160], [255, 210, 60], spd)); g.lineWidth = 5; g.beginPath(); g.arc(cx, cy, rad, Math.PI * .75, Math.PI * .75 + Math.PI * 1.5 * clamp(spd, 0, 1)); g.stroke();
            g.fillStyle = '#fff'; g.font = 'bold 9px monospace'; g.textAlign = 'center'; g.fillText(Math.round(s.speed / 3.6) + ' km/h', cx, cy + 2);
            /* minimap */
            {
                const mm = { x: 6, y: H - 62, w: 74, h: 54 }, rp = route.pts, mnx = Math.min(...rp.map(p => p.x)), mxx = Math.max(...rp.map(p => p.x)), mny = Math.min(...rp.map(p => p.y)), mxy = Math.max(...rp.map(p => p.y));
                const sx = (mm.w - 8) / Math.max(1, mxx - mnx), sy = (mm.h - 8) / Math.max(1, mxy - mny), sc = Math.min(sx, sy), ox = mm.x + 4 + (mm.w - 8 - (mxx - mnx) * sc) / 2, oy = mm.y + 4 + (mm.h - 8 - (mxy - mny) * sc) / 2;
                g.fillStyle = 'rgba(8,12,22,.66)'; g.fillRect(mm.x, mm.y, mm.w, mm.h);
                g.strokeStyle = 'rgba(255,255,255,.75)'; g.lineWidth = 2; g.beginPath(); rp.forEach((p, i) => { const x = ox + (p.x - mnx) * sc, y = oy + (p.y - mny) * sc; i ? g.lineTo(x, y) : g.moveTo(x, y); }); g.stroke();
                g.fillStyle = rgb(C.checkCol); for (const c of checks) g.fillRect(ox + (c.x * TILE - mnx) * sc - 1, oy + (c.y * TILE - mny) * sc - 1, 2, 2);
                g.fillStyle = '#fff'; g.beginPath(); g.arc(ox + (s.x - mnx) * sc, oy + (s.y - mny) * sc, 2.5, 0, 6.283); g.fill();
            }
            /* messages + end card */
            if (s.msgT > 0 && s.msg) {
                g.textAlign = 'center'; g.font = 'bold 14px monospace';
                const tw = g.measureText(s.msg).width + 16;
                g.fillStyle = 'rgba(10,14,26,.7)'; g.fillRect(W / 2 - tw / 2, H * .52, tw, 24);
                g.fillStyle = rgb(C.checkCol); g.fillText(s.msg, W / 2, H * .52 + 17);
            }
            if (s.status !== 'play') {
                g.fillStyle = 'rgba(6,8,16,.62)'; g.fillRect(0, H / 2 - 34, W, 68);
                g.fillStyle = s.status === 'win' ? '#5ae88a' : '#ff5a5a'; g.font = 'bold 22px monospace'; g.textAlign = 'center';
                g.fillText(s.status === 'win' ? 'FINISH!' : 'TIME UP', W / 2, H / 2 + 2);
                g.fillStyle = '#cfd6e6'; g.font = '10px monospace'; g.fillText('R to race again', W / 2, H / 2 + 22);
            }
            g.restore();
            return s;
        };
        const pick = (px, py) => {
            let best = null;
            for (const h of objectScreen) {
                const d = Math.hypot(px - h.x, py - h.y);
                if (d < h.r && (!best || d < best.d)) best = { type: h.type, label: labelOf(h.type), d: d, r: h.r };
            }
            return best;
        };
        const labelOf = t => ({ start: 'Start grid', walker: 'Rival car', check: 'Checkpoint', goal: 'Finish line', coin: 'Boost pad' }[t] || 'Track object');
                    return { s: s, C: C, route: route, step: step, draw: draw, pick: pick, restart: reset, maxSpeed: maxSpeed, objects: od };
    };
    const blendTo = (c, t) => mix(c, [255, 255, 255], t);
    const poly = (g, p) => { g.beginPath(); g.moveTo(p[0].x, p[0].y); for (let i = 1; i < p.length; i++) g.lineTo(p[i].x, p[i].y); g.closePath(); g.fill(); };

    /* ---------------------------------------------------------------- a real check of the race */
    R.checkLevel = (P, li) => {
        const L = (P.levels || [])[li || 0], out = [];
        if (!L) return { ok: false, issues: ['There is no track to check.'] };
        const objs = L.objects || [], start = objs.find(o => o.type === 'start'), goal = objs.find(o => o.type === 'goal'), checks = objs.filter(o => o.type === 'check');
        const cols = (P.tileset && P.tileset.cols) || [];
        const road = (x, y) => x >= 0 && y >= 0 && x < L.w && y < L.h && (cols[L.map[y * L.w + x]] || 0) === 0;
        if (!start) out.push('No start grid: the race has nowhere to begin. Paint one with the Start grid tool.');
        else if (!road(start.x, start.y)) out.push('The start grid is not on the road.');
        if (!goal) out.push('No finish line: the race cannot be won. Paint one with the Finish line tool.');
        else if (!road(goal.x, goal.y)) out.push('The finish line is not on the road.');
        if (!checks.length) out.push('No checkpoints: add at least one so a lap counts.');
        const reach = (a, b) => {
            if (!a || !b) return false;
            const seen = new Set([a.y * L.w + a.x]), q = [[a.x, a.y]];
            while (q.length) { const [x, y] = q.shift(); if (x === b.x && y === b.y) return true; for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const nx = x + dx, ny = y + dy, k = ny * L.w + nx; if (!road(nx, ny) || seen.has(k)) continue; seen.add(k); q.push([nx, ny]); } }
            return false;
        };
        if (start) for (const c of checks) if (!reach(start, c)) { out.push('The road does not connect the start grid to a checkpoint at ' + c.x + ',' + c.y + '.'); break; }
        if (start && goal && !reach(start, goal)) out.push('The road does not connect the start grid to the finish line.');
        if (start && goal) {
            let reachable = 0;
            for (let y = 0; y < L.h; y++) for (let x = 0; x < L.w; x++) if (road(x, y)) reachable++;
            if (!reachable) out.push('There is no road on this track yet: paint road tiles between the start and the finish.');
        }
        if (goal && checks.some(c => Math.hypot(c.x - goal.x, c.y - goal.y) < 2)) out.push('A checkpoint sits on the finish line, so the lap counter may skip it. Move it further around the track.');
        return { ok: !out.length, issues: out };
    };

    /* ---------------------------------------------------------------- palette + editor pictures */
    R.carIcon = (g, w, h, colour, keep) => {
        if (!g) return;
        const c = colour || [214, 40, 40], cx = w / 2, cy = h * .56, k = Math.min(w, h) / 42;
        if (!keep) g.clearRect && g.clearRect(0, 0, w, h);
        g.fillStyle = 'rgba(0,0,0,.25)'; g.beginPath(); g.ellipse(cx, cy + 9 * k, 15 * k, 4 * k, 0, 0, 6.283); g.fill();
        g.fillStyle = '#16161c'; g.fillRect(cx - 15 * k, cy, 5 * k, 9 * k); g.fillRect(cx + 10 * k, cy, 5 * k, 9 * k);
        g.fillStyle = rgb(c); g.beginPath(); g.moveTo(cx - 12 * k, cy + 7 * k); g.lineTo(cx - 14 * k, cy - 3 * k); g.lineTo(cx - 8 * k, cy - 9 * k); g.lineTo(cx + 8 * k, cy - 9 * k); g.lineTo(cx + 14 * k, cy - 3 * k); g.lineTo(cx + 12 * k, cy + 7 * k); g.closePath(); g.fill();
        g.fillStyle = rgb(dark(c, .55)); g.fillRect(cx - 14 * k, cy - 12 * k, 28 * k, 3 * k);
        g.fillStyle = 'rgba(20,30,52,.9)'; g.beginPath(); g.ellipse(cx, cy - 5 * k, 7 * k, 4 * k, 0, 0, 6.283); g.fill();
        g.fillStyle = '#f0c8a0'; g.beginPath(); g.arc(cx, cy - 7 * k, 3 * k, 0, 6.283); g.fill();
        g.fillStyle = mix(c, [255, 255, 255], .4); g.beginPath(); g.arc(cx, cy - 9 * k, 3.2 * k, Math.PI, 0); g.fill();
    };
    R.icon = (g, type, colour, w, h, ox, oy) => {
        if (!g) return;
        const off = ox != null || oy != null;
        if (off) { g.save(); g.translate(ox || 0, oy || 0); }
        const c = colour || [214, 40, 40], cx = w / 2, cy = h / 2;
        if (!off) g.clearRect && g.clearRect(0, 0, w, h);
        const done = () => { if (off) g.restore(); };
        if (type === 'start' || type === 'walker') { R.carIcon(g, w, h, c, off); return done(); }
        if (type === 'check') {
            g.fillStyle = '#d8d8e0'; g.fillRect(cx - 1, cy - 10, 3, 20);
            g.fillStyle = rgb([255, 210, 60]); g.beginPath(); g.moveTo(cx + 2, cy - 10); g.lineTo(cx + 12, cy - 6); g.lineTo(cx + 2, cy - 2); g.closePath(); g.fill();
            return done();
        }
        if (type === 'goal') {
            for (let y = 0; y < 4; y++) for (let x = 0; x < 8; x++) { g.fillStyle = (x + y) % 2 ? '#1a1a20' : '#fff'; g.fillRect(cx - 10 + x * 2.6, cy - 10 + y * 2.6, 2.6, 2.6); }
            g.fillStyle = '#d8d8e0'; g.fillRect(cx - 11, cy - 11, 2, 22); g.fillRect(cx + 11, cy - 11, 2, 22);
            return done();
        }
        if (type === 'coin') {
            g.fillStyle = 'rgba(70,220,255,.5)'; g.beginPath(); g.ellipse(cx, cy + 4, 11, 4, 0, 0, 6.283); g.fill();
            g.fillStyle = '#f5e04a';
            for (let j = 0; j < 3; j++) { g.beginPath(); g.moveTo(cx - 8, cy + j * 3); g.lineTo(cx, cy - 5 + j * 3); g.lineTo(cx + 8, cy + j * 3); g.lineTo(cx, cy + 2 + j * 3); g.closePath(); g.fill(); }
            return done();
        }
        return done();
    };
    if (typeof module !== 'undefined') module.exports = R; else root.NRRace3D = R;
})(typeof window !== 'undefined' ? window : globalThis);
