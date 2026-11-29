/* nrkartparty.js - KART PARTY: a pseudo-3D kart racer for PC / Xbox / the desktop window.
 * A mix of arcade kart racing and the road-trip series:
 *   - up to 4 human players (split screen) and 3 CPU rivals, seven pick-up weapons, drift + mini-turbo, boost pads;
 *   - a full menu: Quick Race, Grand Prix (4 cups x 4 tracks, points and a podium) and Time Trial;
 *   - 16 themed tracks across Coast to Coast, World Tour, Far Frontier and Kart Party cups;
 *   - 11 vehicles from NRDrive, three speed classes, three camera views (chase, hood, bumper), laps, rivals and skill.
 * Keys: P1 arrows + Z (item / menu confirm) ; P2 W A S D + F ; P3 I J K L + H ; P4 numpad 8 4 5 6 + 0. Gamepads 1-4 drive their own player.
 * In the menu: P1 Up/Down picks a row, Left/Right changes it, Z starts.
 * g = A.create('kartparty', cfg, {seed}); g.step(keys); g.draw(ctx). keys.gp = [{ax, gas, brake, item}] optional per-pad state. */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require !== 'undefined';
    const A = isNode ? require('./nrarcade.js') : root.NRArcade;
    const DR = isNode ? (function () { try { return require('./nrdrive.js'); } catch (e) { return null; } })() : root.NRDrive;
    const W = A.W, H = A.H, clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const rng = seed => { let s = (seed >>> 0) || 1; return () => (s = (Math.imul(s, 1664525) + 1013904223) >>> 0) / 4294967296; };
    const CUP_IDS = ['coast', 'tour', 'frontier', 'party'];

    A.DEFAULTS.kartparty = {
        title: 'Kart Party', laps: 3, players: 1, cpus: 3, cc: 2, skill: 2, color: '#ff8a42', color2: '#4ae87a',
        mode: 'quick', cup: 0, track: 0, vehicle: 'kart', camera: 'chase', handling: 'kart', items: 1, drift: 1, themeMode: 'tracks'
    };
    A.MODES.kartparty = { name: 'Kart party (menus, cups, 1-4 players, 3 CPU rivals, drift & weapons)', controls: 'Menu: Up/Down pick, Left/Right change, Z start. Race: P1 arrows + Z, P2 WASD + F, P3 IJKL + H, P4 numpad 8456 + 0, or any gamepad', genres: ['kart_racing', 'racing'] };

    /* ---------- the cups: 16 tracks, each with its own sky, road and scenery colours ---------- */
    const E = (sky, sky2, ground, road, kerb, wall, accent) => ({ sky, sky2, ground, road, kerb, wall, accent, fog: sky2 });
    A.KART_CUPS = [
        { id: 'coast', name: 'Coast to Coast', about: 'Sunset highways, desert towns, city nights and the Pacific coast.', tracks: [
            { name: 'Route 66', seed: 11, laps: 3, env: E([255, 150, 70], [92, 58, 130], [196, 152, 92], [82, 78, 88], [246, 214, 120], [124, 84, 64], [255, 176, 64]) },
            { name: 'Desert Diner', seed: 23, laps: 3, env: E([248, 196, 110], [230, 150, 120], [210, 178, 110], [96, 88, 86], [240, 220, 160], [160, 110, 80], [255, 120, 84]) },
            { name: 'Night City', seed: 37, laps: 3, env: E([12, 16, 40], [44, 26, 86], [44, 48, 62], [46, 46, 58], [255, 200, 70], [26, 30, 48], [120, 220, 255]) },
            { name: 'Pacific Coast', seed: 51, laps: 3, env: E([120, 196, 240], [242, 232, 210], [188, 172, 120], [104, 100, 104], [244, 236, 190], [150, 120, 96], [255, 130, 90]) }
        ] },
        { id: 'tour', name: 'World Tour', about: 'Japan at dusk, the Egyptian desert, the Alps and an African safari.', tracks: [
            { name: 'Neon Harbor', seed: 63, laps: 3, env: E([22, 20, 54], [96, 48, 120], [42, 46, 54], [50, 50, 62], [255, 90, 170], [30, 32, 48], [255, 90, 190]) },
            { name: 'Pyramids', seed: 71, laps: 3, env: E([250, 206, 128], [238, 176, 108], [222, 190, 120], [120, 104, 88], [250, 230, 170], [186, 150, 100], [255, 190, 70]) },
            { name: 'Alpine Pass', seed: 83, laps: 3, env: E([150, 206, 245], [238, 248, 255], [234, 240, 246], [116, 120, 132], [255, 255, 255], [120, 140, 160], [110, 200, 255]) },
            { name: 'Safari', seed: 97, laps: 3, env: E([248, 198, 110], [226, 176, 120], [176, 178, 96], [138, 120, 86], [240, 210, 130], [150, 120, 70], [255, 180, 60]) }
        ] },
        { id: 'frontier', name: 'Far Frontier', about: 'Jungle midnight, a live volcano, a frozen gorge and low orbit.', tracks: [
            { name: 'Jungle Ruins', seed: 109, laps: 3, env: E([10, 36, 40], [20, 92, 82], [34, 96, 58], [58, 58, 54], [120, 255, 170], [30, 66, 60], [90, 255, 190]) },
            { name: 'Volcano', seed: 127, laps: 3, env: E([46, 10, 14], [150, 44, 24], [70, 46, 40], [64, 50, 48], [255, 120, 40], [54, 32, 30], [255, 90, 30]) },
            { name: 'Ice Gorge', seed: 139, laps: 3, env: E([70, 132, 190], [186, 228, 246], [196, 224, 240], [94, 122, 150], [230, 250, 255], [90, 120, 150], [130, 220, 255]) },
            { name: 'Low Orbit', seed: 151, laps: 3, env: E([4, 4, 18], [38, 16, 72], [34, 36, 58], [62, 64, 82], [255, 90, 200], [24, 24, 40], [255, 80, 220]) }
        ] },
        { id: 'party', name: 'Kart Party', about: 'Candy hills, a toy room, a sunny beach and a haunted castle.', tracks: [
            { name: 'Candy Hills', seed: 163, laps: 3, env: E([255, 190, 220], [255, 236, 190], [246, 170, 200], [176, 132, 160], [255, 255, 255], [210, 130, 170], [255, 90, 160]) },
            { name: 'Toy Room', seed: 179, laps: 3, env: E([120, 180, 235], [240, 230, 210], [222, 200, 160], [110, 106, 116], [255, 210, 60], [150, 120, 96], [255, 190, 50]) },
            { name: 'Sunny Beach', seed: 191, laps: 3, env: E([110, 200, 250], [254, 244, 200], [238, 216, 160], [150, 140, 130], [255, 250, 240], [120, 180, 200], [255, 160, 60]) },
            { name: 'Haunted Castle', seed: 211, laps: 3, env: E([18, 18, 34], [64, 44, 92], [54, 58, 54], [50, 48, 60], [180, 220, 120], [36, 34, 48], [170, 120, 255]) }
        ] }
    ];
    A.KART_TRACKS = () => A.KART_CUPS.reduce((out, c) => out.concat(c.tracks.map((t, i) => Object.assign({ cup: c.id, cupName: c.name, index: i }, t))), []);
    A.kartCup = (id, cfg) => {
        const base = A.KART_CUPS.find(c => c.id === id) || A.KART_CUPS[0], cfg2 = cfg || {};
        return { id: base.id, name: base.name, about: base.about, tracks: base.tracks.map((t, i) => {
            const edit = (cfg2.trackEdits && cfg2.trackEdits[base.id + ':' + i]) || {};
            return Object.assign({}, t, edit, { env: Object.assign({}, t.env, (cfg2.themeMode === 'global' ? cfg2.theme : null) || {}, edit.env || {}) });
        }) };
    };

    A.kartTrack = seed => {
        const r = rng(seed || 1), N = 40, pts = []; const R0 = 270, ph = [r() * 6, r() * 6, r() * 6];
        for (let i = 0; i < N; i++) { const a = i / N * Math.PI * 2, rad = R0 + Math.sin(a * 2 + ph[0]) * 70 + Math.sin(a * 3 + ph[1]) * 45 + Math.sin(a * 5 + ph[2]) * 22; pts.push([512 + Math.cos(a) * rad * 1.15, 512 + Math.sin(a) * rad * .95]); }
        const line = []; for (let i = 0; i < N; i++) { const p0 = pts[(i + N - 1) % N], p1 = pts[i], p2 = pts[(i + 1) % N], p3 = pts[(i + 2) % N]; for (let t = 0; t < 8; t++) { const u = t / 8, u2 = u * u, u3 = u2 * u; line.push([.5 * ((2 * p1[0]) + (-p0[0] + p2[0]) * u + (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * u2 + (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * u3), .5 * ((2 * p1[1]) + (-p0[1] + p2[1]) * u + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * u2 + (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * u3)]); } }
        const n = line.length, ROAD = 30, CELL = 2, GN = 512, mask = new Uint8Array(GN * GN);   /* 0 grass, 1 road, 2 kerb, 3 wall */
        for (let i = 0; i < n; i++) { const [x, y] = line[i]; const R = ROAD + 14; for (let gy = Math.max(0, Math.floor((y - R) / CELL)); gy <= Math.min(GN - 1, Math.floor((y + R) / CELL)); gy++) for (let gx = Math.max(0, Math.floor((x - R) / CELL)); gx <= Math.min(GN - 1, Math.floor((x + R) / CELL)); gx++) { const d = Math.hypot(gx * CELL - x, gy * CELL - y), o = gy * GN + gx; if (d < ROAD) mask[o] = 1; else if (d < ROAD + 4 && mask[o] !== 1) mask[o] = 2; } }
        const pads = [Math.floor(n * .15), Math.floor(n * .45), Math.floor(n * .75)], crates = []; for (let i = 0; i < 8; i++) { const k = Math.floor(n * (i + .5) / 8); const [x, y] = line[k], [x2, y2] = line[(k + 1) % n], ang = Math.atan2(y2 - y, x2 - x); for (let j = -1; j <= 1; j++) crates.push({ x: x + Math.cos(ang + Math.PI / 2) * j * 14, y: y + Math.sin(ang + Math.PI / 2) * j * 14, t: 0 }); }
        return { line, n, mask, GN, CELL, ROAD, pads, crates, at: (x, y) => { const gx = Math.floor(x / CELL), gy = Math.floor(y / CELL); return gx < 0 || gy < 0 || gx >= GN || gy >= GN ? 0 : mask[gy * GN + gx]; } };
    };

    const ITEMS = [null, 'TURBO', 'SHELL', 'MINE', 'SHIELD', 'OIL', 'TRIPLE', 'SHOCK'], ICOL = [0, '#ffd23a', '#e04040', '#555', '#58c8ff', '#222', '#e08030', '#b060ff'];
    const CPUS = [{ n: 'Rookie', sk: 1, col: '#4a9be8' }, { n: 'Racer', sk: 2, col: '#4ae87a' }, { n: 'Ace', sk: 3, col: '#b060ff' }], HCOL = ['#ff5a3a', '#f5d63a', '#ff6ad0', '#3aeee0'];
    const KEYMAP = [{ l: 'ArrowLeft', r: 'ArrowRight', g: 'ArrowUp', b: 'ArrowDown', i: ['z', 'Z', 'Enter'] }, { l: 'a', r: 'd', g: 'w', b: 's', i: ['f', 'F'] }, { l: 'j', r: 'l', g: 'i', b: 'k', i: ['h', 'H'] }, { l: '4', r: '6', g: '8', b: '5', i: ['0'] }];
    const DEFAULT_ENV = { sky: [70, 140, 235], sky2: [200, 225, 245], ground: [46, 140, 52], road: [108, 108, 118], kerb: [230, 60, 60], wall: [70, 70, 90], accent: [255, 210, 60], fog: [190, 210, 230] };
    const fallbackStats = id => { const v = DR ? DR.info(id) : null; return v ? { top: v.stats.top, accel: v.stats.accel, brake: v.stats.brake, handling: v.stats.handling } : { top: 46, accel: .055, brake: .14, handling: .04 }; };

    A.kartparty = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.kartparty, cfg);
        const r = rng(o.seed || 1);
        if (DR) {
            if (!DR.info(C.vehicle).id || DR.info(C.vehicle).id !== C.vehicle) C.vehicle = 'kart';
            if (!DR.preset(C.handling).id || DR.preset(C.handling).id !== C.handling) C.handling = 'kart';
            if (!DR.view(C.camera).id || DR.view(C.camera).id !== C.camera) C.camera = 'chase';
        }
        const s = { status: 'lobby', phase: 'lobby', score: 0, t: 0, humans: clamp(C.players | 0, 1, 4), maxHumans: 4, karts: [], shells: [], mines: [], cd: 0, finishT: 0, order: [], C,
            mode: ['quick', 'gp', 'timetrial'].indexOf(C.mode) >= 0 ? C.mode : 'quick', cupIdx: clamp(C.cup | 0, 0, 3), trackIdx: clamp(C.track | 0, 0, 3), sel: 0, raceNo: 0, points: {}, season: [], bestLap: 0, cam: C.camera, itemsOn: C.items ? 1 : 0, zWas: false, awarded: false };
        const cupNow = () => A.kartCup(CUP_IDS[s.cupIdx], C);
        const trackNow = () => { const cp = cupNow(); return cp.tracks[clamp(s.trackIdx, 0, cp.tracks.length - 1)]; };
        const envNow = () => Object.assign({}, DEFAULT_ENV, trackNow().env || {});
        let T = A.kartTrack(trackNow().seed), ENV = envNow();

        const menuRows = () => s.mode === 'quick' ? ['mode', 'cup', 'track', 'class', 'vehicle', 'camera', 'laps', 'rivals', 'skill', 'items', 'drift', 'start']
            : s.mode === 'gp' ? ['mode', 'cup', 'class', 'vehicle', 'camera', 'laps', 'rivals', 'skill', 'items', 'drift', 'start']
                : ['mode', 'cup', 'track', 'class', 'vehicle', 'camera', 'laps', 'start'];
        const rowLabel = { mode: 'Race mode', cup: 'Cup', track: 'Track', class: 'Speed class', vehicle: 'Vehicle', camera: 'Camera', laps: 'Laps', rivals: 'CPU rivals', skill: 'CPU skill', items: 'Items', drift: 'Drift & mini-turbo', start: '' };
        const cycle = (arr, cur) => arr[(arr.indexOf(cur) + 1 + arr.length) % arr.length];
        const cupNames = () => A.KART_CUPS.map(c => c.name);
        const vehNames = () => DR ? DR.VEHICLES.map(v => v.name) : ['Go-kart'];
        const vehIds = () => DR ? DR.vehicleIds : ['kart'];
        const camNames = () => DR ? DR.VIEWS.map(v => v.name) : ['3rd person · chase'];

        function menuMove(dir) {
            const rows = menuRows(), row = rows[Math.min(s.sel, rows.length - 1)];
            if (row === 'mode') s.mode = cycle(['quick', 'gp', 'timetrial'], s.mode);
            else if (row === 'cup') s.cupIdx = (s.cupIdx + dir + 4) % 4;
            else if (row === 'track') s.trackIdx = (s.trackIdx + dir + 4) % 4;
            else if (row === 'class') C.cc = clamp((C.cc | 0) + dir, 1, 3);
            else if (row === 'vehicle') { const ids = vehIds(); C.vehicle = ids[(ids.indexOf(C.vehicle) + dir + ids.length) % ids.length]; }
            else if (row === 'camera') { const vs = DR ? DR.VIEWS.map(v => v.id) : ['chase']; s.cam = vs[(vs.indexOf(s.cam) + dir + vs.length) % vs.length]; C.camera = s.cam; }
            else if (row === 'laps') C.laps = clamp((C.laps | 0) + dir, 1, 9);
            else if (row === 'rivals') C.cpus = clamp((C.cpus | 0) + dir, 0, 3);
            else if (row === 'skill') C.skill = clamp((C.skill | 0) + dir, 0, 2);
            else if (row === 'items') C.items = C.items ? 0 : 1;
            else if (row === 'drift') C.drift = C.drift ? 0 : 1;
            if (row !== 'mode' && row !== 'cup' && row !== 'track') { /* keep the picker in range after a mode change */ }
            s.trackIdx = clamp(s.trackIdx, 0, 3);
            T = A.kartTrack(trackNow().seed); ENV = envNow();
        }

        const startAngle = () => Math.atan2(T.line[1][1] - T.line[0][1], T.line[1][0] - T.line[0][0]);
        const mk = (i, human, spec) => {
            const sa = startAngle(), row = Math.floor(i / 2), col = i % 2;
            const bx = T.line[0][0] - Math.cos(sa) * (14 + row * 20) + Math.cos(sa + Math.PI / 2) * (col ? 10 : -10), by = T.line[0][1] - Math.sin(sa) * (14 + row * 20) + Math.sin(sa + Math.PI / 2) * (col ? 10 : -10);
            const veh = C.vehicle || 'kart';   /* the same car for every rival, so the skill setting is what decides the race */
            const st = Object.assign({}, DR ? DR.stats(veh, C.handling) : Object.assign({ top: 46 }, fallbackStats(veh)), (C.tuning && C.tuning[veh]) || {});
            const cc = [.88, 1, 1.16][clamp((C.cc | 0) - 1, 0, 2)];
            return { i, human, x: bx, y: by, a: sa, v: 0, spin: 0, boost: 0, shield: 0, item: 0, itemDelay: 0, lap: 1, wp: 0, wpc: 0, fin: 0, ftime: 0, rank: 1,
                name: human >= 0 ? 'P' + (human + 1) : spec.n, col: human >= 0 ? ((C.playerColors && C.playerColors[human]) || HCOL[human]) : spec.col, sk: spec ? spec.sk : 0, off: 0, oil: 0,
                veh, st: Object.assign({}, st, { top: st.top * .032 * cc, accel: st.accel * (0.9 + cc * .1), handling: st.handling * .8 * (0.95 + cc * .05) }),
                drift: 0, mini: 0, lapStart: 0, bestLap: 0 };
        };
        function setupRace() {
            s.trackIdx = clamp(s.mode === 'gp' ? s.raceNo : s.trackIdx, 0, 3);
            T = A.kartTrack(trackNow().seed); ENV = envNow();
            s.karts = []; s.shells = []; s.mines = []; s.order = []; s.awarded = false; s.bestLap = 0;
            const nc = s.mode === 'timetrial' ? 0 : clamp(C.cpus | 0, 0, 3);
            let i = 0;
            for (let h = 0; h < s.humans; h++) s.karts.push(mk(i++, h));
            for (let c = 0; c < nc; c++) {
                const sp = CPUS[c];
                s.karts.push(mk(i++, -1, Object.assign({}, sp, { sk: clamp(sp.sk + (C.skill | 0) - 2, 1, 3) })));
            }
            T.crates.forEach(c => { c.t = 0; });
            s.phase = 'count'; s.cd = 180; s.t = 0; s.status = 'play'; s.cam = C.camera; s.itemsOn = s.mode === 'timetrial' ? 0 : (C.items ? 1 : 0);
        }
        const ctl = (k, kt) => { const h = kt.human, m = KEYMAP[h], gp = (k.gp || [])[h] || {}; const any = a => a.some(x => k[x]); return { ax: ((k[m.r] ? 1 : 0) - (k[m.l] ? 1 : 0)) || (gp.ax || 0), gas: !!k[m.g] || !!gp.gas, brake: !!k[m.b] || !!gp.brake, item: any(m.i) || !!gp.item, drift: (!!k[m.b] || !!gp.brake) && !!C.drift }; };
        const spin = (kt, n) => { if (kt.shield > 0 || kt.spin > 0) return; kt.spin = n || 30; kt.boost = 0; kt.drift = 0; };
        function fireShell(kt, da) { for (const sh of s.shells) if (sh.l <= 0) { sh.l = 150; sh.own = kt.i; sh.a = kt.a + da; sh.x = kt.x + Math.cos(kt.a) * 14; sh.y = kt.y + Math.sin(kt.a) * 14; return; } s.shells.push({ l: 150, own: kt.i, a: kt.a + da, x: kt.x + Math.cos(kt.a) * 14, y: kt.y + Math.sin(kt.a) * 14 }); }
        function useItem(kt) { const it = kt.item; if (!it) return; kt.item = 0; if (it === 1) kt.boost = 55; else if (it === 2) fireShell(kt, 0); else if (it === 3 || it === 5) s.mines.push({ x: kt.x - Math.cos(kt.a) * 16, y: kt.y - Math.sin(kt.a) * 16, l: 900, own: kt.i, oil: it === 5 }); else if (it === 4) kt.shield = 300; else if (it === 6) { fireShell(kt, 0); fireShell(kt, .22); fireShell(kt, -.22); } else if (it === 7) { for (const o2 of s.karts) if (o2 !== kt && o2.rank < kt.rank) { spin(o2, 40); o2.v *= .5; } } }
        function giveItem(kt) { const v = r() * 100, rk = kt.rank; kt.item = rk <= 2 ? (v < 22 ? 3 : v < 44 ? 4 : v < 66 ? 5 : v < 84 ? 2 : 1) : rk <= 4 ? (v < 20 ? 1 : v < 40 ? 2 : v < 55 ? 3 : v < 70 ? 4 : v < 85 ? 6 : 5) : (v < 22 ? 1 : v < 44 ? 6 : v < 64 ? 2 : v < 84 ? 7 : 4); kt.itemDelay = 20 + r() * 40; }
        function ranks() { const key = kt => kt.fin ? 1e6 - kt.ftime : kt.lap * 10000 + kt.wp * 10 - Math.hypot(T.line[(kt.wp + 1) % T.n][0] - kt.x, T.line[(kt.wp + 1) % T.n][1] - kt.y) / 100; s.karts.forEach(a => { a.rank = 1 + s.karts.filter(b => key(b) > key(a)).length; }); }
        function drive(kt, c) {
            if (kt.spin > 0) { kt.spin--; kt.a += .3; c = { ax: 0, gas: false, brake: false }; }
            const on = T.at(kt.x, kt.y), st = kt.st;
            let cap = st.top * (on === 0 ? .5 : on === 2 ? .85 : 1) * (kt.sk ? [.9, .96, 1.02][kt.sk - 1] : 1);
            if (kt.boost > 0) { kt.boost--; cap = st.top * 1.42; kt.v = Math.max(kt.v, st.top * .9); }
            if (T.pads.some(pi => Math.hypot(T.line[pi][0] - kt.x, T.line[pi][1] - kt.y) < 22)) kt.boost = Math.max(kt.boost, 40);
            if (c.gas) kt.v = Math.min(cap, kt.v + st.accel); else kt.v *= .985;
            if (c.brake && !c.gas) kt.v = Math.max(-st.top * .35, kt.v - st.brake);
            if (kt.v > cap) kt.v -= .06;
            const speedF = clamp(Math.abs(kt.v) / Math.max(1, st.top), 0, 1), dir = kt.v < 0 ? -1 : 1;
            const driftNow = !!c.drift && !kt.spin && Math.abs(kt.v) > st.top * .3 && Math.abs(c.ax) > .1;
            if (driftNow) {
                kt.drift = Math.min(1.5, kt.drift + .026);
                kt.a += c.ax * st.handling * 1.3 * (.5 + speedF * .5) * dir;
                kt.v *= .998;
            } else {
                if (kt.drift > .35) { kt.boost = Math.max(kt.boost, 16 + kt.drift * 40); kt.mini = kt.drift; }
                kt.drift = 0;
                kt.a += c.ax * st.handling * clamp(Math.abs(kt.v) / (st.top * .55), 0, 1) * dir;
            }
            const nx = kt.x + Math.cos(kt.a) * kt.v, ny = kt.y + Math.sin(kt.a) * kt.v;
            if (T.at(nx, ny) === 3 || nx < 4 || ny < 4 || nx > 1020 || ny > 1020) { kt.v *= -.4; } else { kt.x = nx; kt.y = ny; }
            if (kt.shield > 0) kt.shield--;
            const nw = T.line[(kt.wp + 1) % T.n];
            if (Math.hypot(nw[0] - kt.x, nw[1] - kt.y) < 40) {
                kt.wp++; kt.wpc++;
                if (kt.wp >= T.n) {
                    kt.wp = 0; kt.lap++;
                    const lapT = s.t - (kt.lapStart || 0); kt.lapStart = s.t;
                    if (lapT > 0 && (!kt.bestLap || lapT < kt.bestLap)) kt.bestLap = lapT;
                    if (kt.lap > (C.laps | 0) && !kt.fin) { kt.fin = 1; kt.ftime = s.t; s.order.push(kt.i); }
                }
            }
        }
        function ai(kt) {
            const tgt = T.line[(kt.wp + 3 + kt.sk) % T.n], ang = Math.atan2(tgt[1] - kt.y, tgt[0] - kt.x); let d = ang - kt.a; while (d > Math.PI) d -= 2 * Math.PI; while (d < -Math.PI) d += 2 * Math.PI;
            const err = kt.sk === 1 ? Math.sin(s.t * .05 + kt.i) * .18 : kt.sk === 2 ? Math.sin(s.t * .07 + kt.i) * .08 : 0; d += err;
            const c = { ax: clamp(d * 3, -1, 1), gas: kt.sk > 1 || Math.abs(d) < .6 || (s.t & 3) !== 0, brake: false, drift: false };
            if (kt.item && s.itemsOn) { if (kt.itemDelay-- <= 0) { if (kt.item === 2 || kt.item === 6) { if (s.karts.some(o2 => o2 !== kt && o2.rank < kt.rank && Math.hypot(o2.x - kt.x, o2.y - kt.y) < 220)) useItem(kt); } else if (kt.item === 7) { if (kt.rank > 2) useItem(kt); } else useItem(kt); } }
            return c;
        }
        function physics() {
            for (const sh of s.shells) if (sh.l > 0) { sh.l--; let best = null, bd = 260; for (const o2 of s.karts) if (o2.i !== sh.own) { const d = Math.hypot(o2.x - sh.x, o2.y - sh.y); if (d < bd) { bd = d; best = o2; } } if (best) { let d = Math.atan2(best.y - sh.y, best.x - sh.x) - sh.a; while (d > Math.PI) d -= 2 * Math.PI; while (d < -Math.PI) d += 2 * Math.PI; sh.a += clamp(d, -.07, .07); if (bd < 11) { spin(best, 34); sh.l = 0; } } sh.x += Math.cos(sh.a) * (ktTop() + .9); sh.y += Math.sin(sh.a) * (ktTop() + .9); if (T.at(sh.x, sh.y) === 3) sh.l = 0; }
            for (const m of s.mines) if (m.l > 0) { m.l--; for (const o2 of s.karts) { if (o2.i === m.own && m.l > 860) continue; if (Math.hypot(o2.x - m.x, o2.y - m.y) < 11) { if (m.oil) { if (o2.shield <= 0) { o2.v *= .35; o2.spin = Math.max(o2.spin, 16); } } else spin(o2, 34); m.l = 0; break; } } }
            if (s.itemsOn) for (const c of T.crates) { if (c.t > 0) { c.t--; continue; } for (const kt of s.karts) if (!kt.item && Math.hypot(kt.x - c.x, kt.y - c.y) < 12) { giveItem(kt); c.t = 260; break; } }
            for (let i = 0; i < s.karts.length; i++) for (let j = i + 1; j < s.karts.length; j++) { const a = s.karts[i], b = s.karts[j], d = Math.hypot(a.x - b.x, a.y - b.y); if (d < 11 && d > .01) { const nx = (a.x - b.x) / d, ny = (a.y - b.y) / d, p = (11 - d) / 2; a.x += nx * p; a.y += ny * p; b.x -= nx * p; b.y -= ny * p; const t = a.v; a.v = a.v * .85 + b.v * .15; b.v = b.v * .85 + t * .15; } }
        }
        const ktTop = () => s.karts.length ? Math.max.apply(null, s.karts.map(k => k.st.top)) : 46;
        function award() {
            if (s.awarded) return; s.awarded = true;
            const pts = [10, 8, 6, 4, 2, 1], order = s.karts.slice().sort((a, b) => a.rank - b.rank);
            order.forEach((kt, i) => { s.points[kt.name] = (s.points[kt.name] || 0) + (pts[i] || 0); });
            s.season.push({ track: trackNow().name, cup: cupNow().name, results: order.map(k => ({ name: k.name, rank: k.rank, time: k.fin ? k.ftime : 0, best: k.bestLap || 0 })) });
        }
        function finishRace() {
            s.phase = 'results';
            const hum = s.karts.filter(x => x.human >= 0), p1 = s.karts[0];
            s.score = Math.max(0, 1000 - s.t) + (5 - (p1 ? p1.rank : 1)) * 200;
            s.status = hum.some(x => x.rank <= 3) ? 'win' : 'lose';
            s.bestLap = Math.min.apply(null, s.karts.map(k => k.bestLap || 1e9));
            if (!isFinite(s.bestLap) || s.bestLap >= 1e9) s.bestLap = 0;
            award();
        }

        const G = { s, C, get T() { return T; }, get env() { return ENV; }, cup: () => cupNow(), track: () => trackNow(), step(k) {
            const zEdge = !!k.z && !s.zWas; s.zWas = !!k.z;
            if (s.phase === 'lobby') {
                s.t++;
                for (let h = 1; h < 4; h++) { const m = KEYMAP[h], gp = (k.gp || [])[h] || {}; if (h >= s.humans && (m.i.some(x => k[x]) || gp.any) && s.humans < 4 && (!s.joinLock || s.t - s.joinLock > 12)) { s.humans++; s.joinLock = s.t; } }
                const rows = menuRows(); s.sel = clamp(s.sel, 0, rows.length - 1);
                if (k.ArrowDown) { if (!s._down) { s.sel = (s.sel + 1) % rows.length; s._down = 1; } } else s._down = 0;
                if (k.ArrowUp) { if (!s._up) { s.sel = (s.sel - 1 + rows.length) % rows.length; s._up = 1; } } else s._up = 0;
                const row = rows[s.sel];
                if (row !== 'start') {
                    if (k.ArrowRight && !s._right) { s._right = 1; menuMove(1); }
                    if (k.ArrowLeft && !s._left) { s._left = 1; menuMove(-1); }
                } else if (zEdge) { s.raceNo = 0; s.points = {}; s.season = []; s.mode === 'gp' ? s.trackIdx = 0 : 0; setupRace(); return; }
                if (!k.ArrowRight) s._right = 0; if (!k.ArrowLeft) s._left = 0;
                if (row === 'start' && zEdge) { s.raceNo = 0; s.points = {}; s.season = []; if (s.mode === 'gp') s.trackIdx = 0; setupRace(); return; }
                if (zEdge) { s.raceNo = 0; s.points = {}; s.season = []; if (s.mode === 'gp') s.trackIdx = 0; setupRace(); return; }
                return;
            }
            if (s.phase === 'results') {
                if (zEdge) {
                    if (s.mode === 'gp' && s.raceNo < 3) { s.raceNo++; setupRace(); return; }
                    if (s.mode === 'gp') { s.phase = 'champion'; s.status = 'win'; return; }
                    s.phase = 'lobby'; s.status = 'lobby'; s.karts = []; s.trackIdx = 0; s.raceNo = 0; s.points = {}; s.season = [];
                }
                return;
            }
            if (s.phase === 'champion') { if (zEdge) { s.phase = 'lobby'; s.status = 'lobby'; s.trackIdx = 0; s.raceNo = 0; s.points = {}; s.season = []; } return; }
            const vNow = !!k.v;   /* V changes the camera mid-race, like road-trip's view button */
            if (vNow && !s._vWas) { const ids = ['chase', 'hood', 'bumper']; s.cam = ids[(ids.indexOf(s.cam) + 1) % ids.length]; C.camera = s.cam; }
            s._vWas = vNow;
            if (s.status !== 'play') return;
            s.t++;
            if (s.phase === 'count') { s.cd--; if (s.cd <= 0) s.phase = 'race'; ranks(); return; }
            for (const kt of s.karts) { if (kt.fin) { drive(kt, { ax: 0, gas: false, brake: true }); continue; } let c; if (kt.human >= 0) { c = ctl(k, kt); if (c.item && !kt._ib && s.itemsOn) useItem(kt); kt._ib = c.item; } else c = ai(kt); drive(kt, c); }
            physics(); ranks();
            const hum = s.karts.filter(x => x.human >= 0);
            if (hum.every(x => x.fin) || (s.order.length && s.t - s.karts[s.order[0]].ftime > 1500) || s.order.length >= s.karts.length) { finishRace(); }
        }, draw(g) { drawAll(g); } };
        return G;

        function text(g2, t, x, y, col, sz, al) { g2.fillStyle = col; g2.font = sz + 'px monospace'; g2.textAlign = al || 'left'; g2.fillText(t, x, y); }
        function pct(v, max, w) { return Math.max(0, Math.min(1, v / Math.max(1, max))) * w; }

        /* ---------------- menu ---------------- */
        function drawMenu(g2) {
            const accent = '#' + (ENV.accent || [255, 210, 60]).map(v => clamp(v | 0, 0, 255).toString(16).padStart(2, '0')).join('');
            const skyA = ENV.sky, skyB = ENV.sky2;
            const grd = g2.createLinearGradient ? g2.createLinearGradient(0, 0, 0, H) : null;
            if (grd) { grd.addColorStop(0, 'rgb(' + skyA.join(',') + ')'); grd.addColorStop(1, 'rgb(' + skyB.join(',') + ')'); g2.fillStyle = grd; } else g2.fillStyle = '#12163a';
            g2.fillRect(0, 0, W, H);
            g2.fillStyle = 'rgba(8,8,18,.8)'; g2.fillRect(12, 7, W - 24, H - 14);
            text(g2, 'KART', W / 2, 27, accent, 24, 'center'); text(g2, 'PARTY', W / 2, 42, '#fff', 12, 'center');
            text(g2, "arcade kart racing × road-trip", W / 2, 53, '#cdd6ef', 6, 'center');
            const rows = menuRows(), cup = cupNow(), track = trackNow();
            const val = row => row === 'mode' ? (s.mode === 'gp' ? 'Grand Prix' : s.mode === 'quick' ? 'Quick race' : 'Time trial')
                : row === 'cup' ? cup.name : row === 'track' ? track.name : row === 'class' ? ['50cc', '100cc', '150cc'][clamp((C.cc | 0) - 1, 0, 2)]
                    : row === 'vehicle' ? (DR ? DR.info(C.vehicle).name : 'Go-kart') : row === 'camera' ? (DR ? DR.view(s.cam).name : 'Chase')
                        : row === 'laps' ? (C.laps | 0) + ' laps' : row === 'rivals' ? (C.cpus | 0) + ' CPU' : row === 'skill' ? ['Rookie', 'Racer', 'Ace'][clamp(C.skill | 0, 0, 2)]
                            : row === 'items' ? (C.items ? 'On · 7 weapons' : 'Off') : row === 'drift' ? (C.drift ? 'On · brake + steer' : 'Off') : '';
            const top = 64, LH = 11;
            rows.forEach((row, i) => {
                if (row === 'start') return;
                const y = top + i * LH, on = i === s.sel;
                if (on) { g2.fillStyle = accent; g2.fillRect(18, y - 8, W - 36, 10); }
                text(g2, (on ? '▶ ' : '  ') + rowLabel[row], 24, y, on ? '#101018' : '#cfd8ee', 7);
                text(g2, val(row), W - 24, y, on ? '#101018' : '#fff', 7, 'right');
            });
            const startY = 190, startOn = s.sel === rows.length - 1;
            g2.fillStyle = startOn ? accent : 'rgba(255,255,255,.14)'; g2.fillRect(24, startY - 11, W - 48, 16);
            text(g2, '▶  START  (Z)', W / 2, startY, startOn ? '#101018' : '#fff', 9, 'center');
            text(g2, 'Up/Down pick  ·  Left/Right change  ·  Z confirm', W / 2, 207, '#dbe2f2', 6, 'center');
            text(g2, 'P1 arrows+Z   P2 WASD+F   P3 IJKL+H   P4 numpad+0', W / 2, 217, '#9fabc8', 6, 'center');
            for (let h = 0; h < 4; h++) { g2.fillStyle = h < s.humans ? HCOL[h] : 'rgba(255,255,255,.15)'; g2.fillRect(24 + h * 18, 223, 14, 5); }
            text(g2, s.humans + 'P · join F / H / 0', W - 24, 228, '#fff', 6, 'right');
        }

        /* ---------------- race view ---------------- */
        function drawView(g2, kt, vx, vy, vw, vh) {
            const view = DR ? DR.view(s.cam) : { id: 'chase', first: false };
            const first = view.first, horizon = Math.floor(vh * (first ? .56 : .42));
            const camH = first ? (s.cam === 'bumper' ? 2.2 : 4.2) : 9;
            const f = vw * .62, img = g2.createImageData ? g2.createImageData(vw, vh) : null;
            const ca = Math.cos(kt.a), sa = Math.sin(kt.a);
            const camDist = first ? (s.cam === 'bumper' ? -1.4 : -.6) : 26;
            const cx = kt.x - ca * camDist, cy = kt.y - sa * camDist;
            const sky = ENV.sky || [90, 150, 235], sky2 = ENV.sky2 || [200, 225, 245], fog = ENV.fog || sky2;
            const gnd = ENV.ground || [46, 140, 52], road = ENV.road || [108, 108, 118], kerb = ENV.kerb || [230, 60, 60], wall = ENV.wall || [70, 70, 90];
            if (img && img.data) {
                const d = img.data;
                for (let y = 0; y < vh; y++) {
                    if (y <= horizon) { const t = y / Math.max(1, horizon), rr = sky[0] + (sky2[0] - sky[0]) * t, gg = sky[1] + (sky2[1] - sky[1]) * t, bb = sky[2] + (sky2[2] - sky[2]) * t; for (let x = 0; x < vw; x++) { const o = (y * vw + x) * 4; d[o] = rr; d[o + 1] = gg; d[o + 2] = bb; d[o + 3] = 255; } continue; }
                    const z = camH * f / (y - horizon), mix = clamp(1 - z / 520, .25, 1);
                    for (let x = 0; x < vw; x++) {
                        const lat = (x - vw / 2) * z / f, wx = cx + ca * z - sa * lat, wy = cy + sa * z + ca * lat, m = T.at(wx, wy), chk = ((Math.floor(wx / 12) + Math.floor(wy / 12)) & 1);
                        let rr, gg, bb;
                        if (m === 1) { const base = chk ? 16 : 0; rr = road[0] + base; gg = road[1] + base; bb = road[2] + base; if (T.pads.some(pi => Math.hypot(T.line[pi][0] - wx, T.line[pi][1] - wy) < 22)) { rr = 255; gg = 200; bb = 40; } const sl = T.line[0]; if (Math.hypot(sl[0] - wx, sl[1] - wy) < 7) { rr = gg = bb = chk ? 240 : 30; } }
                        else if (m === 2) { rr = chk ? kerb[0] : 230; gg = chk ? kerb[1] : 230; bb = chk ? kerb[2] : 230; }
                        else if (m === 3) { rr = wall[0]; gg = wall[1]; bb = wall[2]; }
                        else { rr = gnd[0] + (chk ? 8 : 0); gg = gnd[1] + (chk ? 8 : 0); bb = gnd[2] + (chk ? 8 : 0); }
                        const o = (y * vw + x) * 4; d[o] = rr * mix + fog[0] * (1 - mix) | 0; d[o + 1] = gg * mix + fog[1] * (1 - mix) | 0; d[o + 2] = bb * mix + fog[2] * (1 - mix) | 0; d[o + 3] = 255;
                    }
                }
                g2.putImageData(img, vx, vy);
            }
            g2.save && g2.save(); g2.beginPath && (g2.beginPath(), g2.rect(vx, vy, vw, vh), g2.clip && g2.clip());
            const proj = (wx, wy) => { const dx = wx - cx, dy = wy - cy, z = dx * ca + dy * sa, lat = -dx * sa + dy * ca; if (z < 4) return null; const sc = f / z; return { x: vx + vw / 2 + lat * sc, y: vy + horizon + camH * sc, sc, z }; };
            const spr = [];
            for (const o2 of s.karts) { if (o2 === kt) continue; const p = proj(o2.x, o2.y); if (p) spr.push({ p, k: 0, o: o2 }); }
            for (const c of T.crates) if (c.t <= 0 && s.itemsOn) { const p = proj(c.x, c.y); if (p && p.z < 400) spr.push({ p, k: 1 }); }
            for (const m of s.mines) if (m.l > 0) { const p = proj(m.x, m.y); if (p && p.z < 400) spr.push({ p, k: m.oil ? 4 : 2 }); }
            for (const sh of s.shells) if (sh.l > 0) { const p = proj(sh.x, sh.y); if (p) spr.push({ p, k: 3 }); }
            spr.sort((a, b) => b.p.z - a.p.z);
            for (const e of spr) {
                const p = e.p, u = Math.max(1.5, p.sc * 2.7);
                if (e.k === 0) { g2.fillStyle = e.o.col; g2.fillRect(p.x - u * 1.1, p.y - u * 1.1, u * 2.2, u * 1.1); g2.fillStyle = '#111'; g2.fillRect(p.x - u * 1.2, p.y - u * .5, u * .6, u * .5); g2.fillRect(p.x + u * .6, p.y - u * .5, u * .6, u * .5); if (e.o.shield > 0) { g2.strokeStyle = '#58c8ff'; g2.strokeRect(p.x - u * 1.3, p.y - u * 1.4, u * 2.6, u * 1.7); } if (e.o.drift > 0) { g2.fillStyle = '#ffb030'; g2.fillRect(p.x - u * 1.2, p.y - u * .2, u * .35, u * .3); } }
                else if (e.k === 1) { g2.fillStyle = '#ffd23a'; g2.fillRect(p.x - u * .6, p.y - u * 1.3, u * 1.2, u * 1.2); g2.fillStyle = '#7a5a00'; g2.fillRect(p.x - u * .15, p.y - u, u * .3, u * .5); }
                else if (e.k === 2) { g2.fillStyle = '#333'; g2.fillRect(p.x - u * .6, p.y - u * .8, u * 1.2, u * .8); g2.fillStyle = '#f33'; g2.fillRect(p.x - 1, p.y - u, 2, 2); }
                else if (e.k === 4) { g2.fillStyle = 'rgba(10,10,10,.8)'; g2.fillRect(p.x - u * 1.2, p.y - u * .3, u * 2.4, u * .35); }
                else { g2.fillStyle = '#e04040'; g2.fillRect(p.x - u * .5, p.y - u * .8, u, u * .8); }
            }
            if (!first) {
                const bx = vx + vw / 2, by = vy + vh - Math.max(8, vh * .09), us = f / 26 * 2.7, sp = kt.spin > 0 ? Math.sin(s.t * .8) * 3 : 0;
                g2.fillStyle = kt.col; g2.fillRect(bx - us * 1.1 + sp, by - us * 1.2, us * 2.2, us * 1.2);
                g2.fillStyle = '#111'; g2.fillRect(bx - us * 1.3 + sp, by - us * .6, us * .6, us * .6); g2.fillRect(bx + us * .7 + sp, by - us * .6, us * .6, us * .6);
                if (kt.shield > 0) { g2.strokeStyle = '#58c8ff'; g2.strokeRect(bx - us * 1.5, by - us * 1.6, us * 3, us * 2); }
                if (kt.boost > 0 && (s.t & 2)) { g2.fillStyle = '#ffa030'; g2.fillRect(bx - us * .4, by, us * .8, us * .6); }
            } else {
                /* dashboard for the two first-person views */
                g2.fillStyle = 'rgba(10,10,16,.92)'; g2.fillRect(vx, vy + vh - Math.max(18, vh * .13), vw, Math.max(18, vh * .13));
                g2.fillStyle = kt.col; g2.fillRect(vx + vw * .18, vy + vh - 7, vw * .64, 4);
                g2.strokeStyle = 'rgba(255,255,255,.45)'; g2.lineWidth = 3; g2.beginPath && (g2.beginPath(), g2.arc(vx + vw / 2, vy + vh - 2, Math.max(9, vw * .06), Math.PI * 1.05, Math.PI * 1.95), g2.stroke()); g2.lineWidth = 1;
            }
            const fs = Math.max(7, vw / 22), tx = (t, x, y, col, al) => A.text ? A.text(g2, t, x, y, col, fs, al) : text(g2, t, x, y, col, fs, al);
            tx('LAP ' + Math.min(kt.lap, C.laps) + '/' + C.laps, vx + 3, vy + fs + 1, '#fff');
            tx(DR ? DR.rankWord(kt.rank) + '/' + s.karts.length : kt.rank + '/' + s.karts.length, vx + vw - 3, vy + fs + 1, '#ffd23a', 'right');
            if (kt.item) { g2.fillStyle = ICOL[kt.item]; g2.fillRect(vx + vw / 2 - fs, vy + 3, fs * 2, fs * 1.4); tx(ITEMS[kt.item], vx + vw / 2, vy + fs * 2.4, '#fff', 'center'); }
            if (kt.drift > 0) { g2.fillStyle = '#000a'; g2.fillRect(vx + vw / 2 - 30, vy + vh - 26, 60, 5); g2.fillStyle = kt.drift > 1.15 ? '#ff7a2a' : kt.drift > .7 ? '#ffd23a' : '#58c8ff'; g2.fillRect(vx + vw / 2 - 30, vy + vh - 26, pct(kt.drift, 1.5, 60), 5); }
            if (kt.boost > 0 && kt.mini >= .7) tx(kt.mini > 1.15 ? 'SUPER MINI-TURBO!' : 'MINI-TURBO!', vx + vw / 2, vy + vh - 32, '#ffd23a', 'center');
            if (s.mode === 'timetrial') tx('BEST ' + (kt.bestLap ? DR.time(kt.bestLap) : '--:--'), vx + 3, vy + vh - 4, '#9fe8ff');
            if (kt.fin) tx('FINISHED ' + (DR ? DR.rankWord(kt.rank) : kt.rank), vx + vw / 2, vy + vh / 2, '#fff', 'center');
            g2.restore && g2.restore();
        }

        function resultsList(g2, x, y, w) {
            const ks = s.karts.slice().sort((a, b) => a.rank - b.rank);
            text(g2, 'POS  DRIVER        VEHICLE        TIME      PTS', x, y, '#8fa0c0', 7);
            ks.forEach((kt, i) => {
                const pts = [10, 8, 6, 4, 2, 1][i] || 0;
                text(g2, (i + 1) + '.  ' + kt.name.padEnd(12) + (DR ? DR.info(kt.veh).name : 'Kart').padEnd(14) + (kt.fin ? DR.time(kt.ftime) : 'DNF').padEnd(10) + (s.mode === 'gp' ? String(s.points[kt.name] || 0) : ''), x, y + 13 + i * 12, kt.col, 7);
            });
        }
        function drawResults(g2) {
            g2.fillStyle = 'rgba(0,0,0,.82)'; g2.fillRect(20, 18, W - 40, H - 36);
            text(g2, s.mode === 'gp' ? 'GRAND PRIX · RACE ' + (s.raceNo + 1) + '/4' : s.mode === 'timetrial' ? 'TIME TRIAL' : 'RESULTS', W / 2, 38, '#ffd23a', 14, 'center');
            text(g2, trackNow().name + ' · ' + cupNow().name, W / 2, 52, '#9fe8ff', 8, 'center');
            resultsList(g2, 40, 68, W - 80);
            if (s.mode === 'gp') {
                const tp = Object.keys(s.points).sort((a, b) => s.points[b] - s.points[a]);
                text(g2, 'CHAMPIONSHIP', W / 2, 142, '#ffd23a', 8, 'center');
                tp.slice(0, 4).forEach((n, i) => text(g2, (i + 1) + '. ' + n + '  ' + s.points[n] + ' pts', W / 2, 155 + i * 12, i === 0 ? '#fff' : '#cfd8ee', 7, 'center'));
                text(g2, s.raceNo < 3 ? 'Z: next race' : 'Z: final podium', W / 2, H - 26, '#fff', 8, 'center');
            } else if (s.mode === 'timetrial') {
                text(g2, 'BEST LAP  ' + (s.bestLap ? DR.time(s.bestLap) : '--:--'), W / 2, 130, '#9fe8ff', 12, 'center');
                text(g2, 'Z: back to the menu', W / 2, H - 26, '#fff', 8, 'center');
            } else {
                text(g2, 'Z: back to the menu', W / 2, H - 26, '#fff', 8, 'center');
            }
            if (s.mode === 'quick') text(g2, s.status === 'win' ? 'You finished on the podium!' : 'Better luck next lap.', W / 2, H - 40, s.status === 'win' ? '#7ae87a' : '#ff8a8a', 8, 'center');
        }
        function drawChampion(g2) {
            g2.fillStyle = 'rgba(8,8,20,.9)'; g2.fillRect(0, 0, W, H);
            const tp = Object.keys(s.points).sort((a, b) => s.points[b] - s.points[a]);
            text(g2, cupNow().name.toUpperCase(), W / 2, 38, '#ffd23a', 18, 'center');
            text(g2, 'CHAMPION', W / 2, 60, '#fff', 11, 'center');
            text(g2, tp[0] || '', W / 2, 92, '#ffd23a', 20, 'center');
            tp.slice(0, 4).forEach((n, i) => text(g2, (i + 1) + '. ' + n + '   ' + s.points[n] + ' pts', W / 2, 118 + i * 16, i === 0 ? '#fff' : '#cfd8ee', 10, 'center'));
            text(g2, 'Z: back to the menu', W / 2, H - 24, '#fff', 8, 'center');
        }

        function drawAll(g2) {
            if (s.phase === 'lobby') { drawMenu(g2); return; }
            if (s.phase === 'champion') { drawChampion(g2); return; }
            g2.fillStyle = '#000'; g2.fillRect(0, 0, W, H);
            const n = s.humans, rects = n === 1 ? [[0, 0, W, H]] : n === 2 ? [[0, 0, W, H / 2 - 1], [0, H / 2 + 1, W, H / 2 - 1]] : [[0, 0, W / 2 - 1, H / 2 - 1], [W / 2 + 1, 0, W / 2 - 1, H / 2 - 1], [0, H / 2 + 1, W / 2 - 1, H / 2 - 1], [W / 2 + 1, H / 2 + 1, W / 2 - 1, H / 2 - 1]];
            for (let h = 0; h < n; h++) { const rc = rects[h]; drawView(g2, s.karts[h], rc[0], rc[1], Math.floor(rc[2]), Math.floor(rc[3])); }
            if (s.phase === 'count') { const c = Math.ceil(s.cd / 60); text(g2, c > 0 ? String(c) : 'GO', W / 2, H / 2 + 12, '#fff', 40, 'center'); }
            if (s.phase === 'results') drawResults(g2);
        }
    };
    if (typeof module !== 'undefined') module.exports = A;
})(typeof window !== 'undefined' ? window : globalThis);
