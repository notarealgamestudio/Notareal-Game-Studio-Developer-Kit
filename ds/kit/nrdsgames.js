/* nrdsgames.js - the editor-facing half of the seven DS engines that ship with their own ROM: Wreck Road (kart combat), Sandlot Sluggers (baseball), Street Hoops (basketball),
 * Odd Jobs (job sim), Corridor Patrol (rail shooter) and Block Avenue (3D side-scroller), plus Tiny Town (3D life sim). Each engine reads one small section of its NRGDATA1 block; this module
 * holds the layout of every section as a schema (field, byte offset, range, default) so one packer, one parser and one editor form serve all of them. `kind` is the studio game the engine
 * plays: kit/nrfit.js reads it to say which game types export on DS, so an engine and its DS export cannot drift apart.
 * D.build(P) -> { block, game, bytes }, D.parse(game, section) -> values. Layouts mirror each engine's load() in engine/<name>/source/main.c; tests/test_dsgames.js round-trips them. */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined' && typeof require !== 'undefined', D = {};
    const rgb = (r, g, b) => (r & 31) | ((g & 31) << 5) | ((b & 31) << 10); D.rgb = rgb;
    const S = (key, label, off, len, def) => ({ key, label, type: 'str', off, len, def });
    const N = (key, label, off, lo, hi, def, o) => Object.assign({ key, label, type: 'u8', off, lo, hi, def }, o || {});
    const C = (key, label, off, def) => ({ key, label, type: 'col', off, def });
    /* mul: the engine multiplies the stored byte (maxSpeed x2, reload x4, boss hp x2, time x2); div: it divides (tenths, hundredths). The studio shows real units. */
    D.GAMES = {
        kart: { id: 'kart', rom: 'ds_kart', kind: 'combat', section: 'KRTC', size: 41, name: 'Wreck Road (kart combat)', template: 'vehicle_combat', blurb: 'A lap race where everyone is armed: guns, homing missiles and mines on a pseudo-3D road.', fields: [
            S('title', 'Title', 0, 24, 'WRECK ROAD'), N('laps', 'Laps', 24, 1, 9, 3), N('rivals', 'Rivals', 25, 1, 7, 5), N('hp', 'Your health', 26, 10, 255, 100), N('rivalHp', 'Rival health', 27, 5, 255, 30),
            N('maxSpeed', 'Top speed', 28, 40, 250, 150, { mul: 2 }), N('curves', 'Road curviness', 29, 1, 6, 2), N('timeLimit', 'Time limit (seconds)', 30, 30, 250, 150, { mul: 2 }), N('difficulty10', 'Rival skill (1-20)', 31, 1, 20, 10),
            N('gunDamage', 'Gun damage', 32, 1, 40, 4), N('missileDamage', 'Missile damage', 33, 1, 100, 18), N('mineDamage', 'Mine damage', 34, 1, 100, 22), N('missiles', 'Missiles you carry', 35, 1, 9, 3), N('mines', 'Mines you carry', 36, 1, 9, 2),
            C('colA', 'Your car colour', 37, rgb(27, 12, 4)), C('colB', 'Rival colour', 39, rgb(31, 20, 6))] },
        baseball: { id: 'baseball', rom: 'ds_baseball', kind: 'baseball', section: 'BLLG', size: 48, name: 'Sandlot Sluggers (baseball)', template: 'baseball', blurb: 'Pitch meter, timing swing, base runners and a few innings against the rivals.', fields: [
            S('title', 'Title', 0, 24, 'SANDLOT SLUGGERS'), S('team', 'Rival team name', 24, 12, 'RIVALS'), N('innings', 'Innings', 36, 1, 9, 3), N('pitchSpeed', 'Pitch speed', 37, 10, 120, 50), N('timingWindow', 'Swing timing window', 38, 1, 100, 50), N('difficulty', 'Difficulty (1-10)', 39, 1, 10, 5),
            C('colA', 'Your team colour', 40, rgb(31, 20, 6)), C('colB', 'Rival colour', 42, rgb(8, 24, 31)), C('dirt', 'Infield dirt', 44, rgb(22, 14, 9)), C('lines', 'Foul lines', 46, rgb(28, 26, 22))] },
        basketball: { id: 'basketball', rom: 'ds_basketball', kind: 'basketball', section: 'BKST', size: 60, name: 'Street Hoops (basketball)', template: 'basketball', blurb: '2-on-2 street basketball with a shot clock, stealing and charged shots.', fields: [
            S('title', 'Title', 0, 24, 'STREET HOOPS'), S('nameA', 'Your team', 24, 12, 'YOU'), S('nameB', 'Rival team', 36, 12, 'RIVALS'),
            C('colA', 'Your colour', 48, rgb(31, 20, 6)), C('colB', 'Rival colour', 50, rgb(8, 24, 31)), C('court', 'Court', 52, rgb(18, 11, 7)), C('lines', 'Court lines', 54, rgb(27, 24, 20)),
            N('gameClock', 'Game clock (seconds)', 56, 20, 250, 90), N('shotClock', 'Shot clock (seconds)', 57, 8, 60, 24), N('winScore', 'Points to win', 58, 3, 99, 11)] },
        jobsim: { id: 'jobsim', rom: 'ds_jobsim', kind: 'store3d', section: 'JOBS', size: 72, name: 'Odd Jobs (job sim)', template: 'job_sim', blurb: 'Four jobs, a rent that comes due and an energy bar over a number of days.', fields: [
            S('title', 'Title', 0, 24, 'ODD JOBS'), N('days', 'Days', 24, 3, 30, 10), N('energy', 'Starting energy', 25, 40, 100, 100), { key: 'rent', label: 'Rent due each day', type: 'u16', off: 26, lo: 1, hi: 400, def: 45 },
            N('pay0', 'Job 1 pay', 28, 1, 200, 14), N('pay1', 'Job 2 pay', 29, 1, 200, 22), N('pay2', 'Job 3 pay', 30, 1, 200, 18), N('pay3', 'Job 4 pay', 31, 1, 200, 28),
            N('cost0', 'Job 1 energy cost', 32, 1, 60, 10), N('cost1', 'Job 2 energy cost', 33, 1, 60, 22), N('cost2', 'Job 3 energy cost', 34, 1, 60, 16), N('cost3', 'Job 4 energy cost', 35, 1, 60, 26),
            C('colA', 'Colour A', 36, rgb(26, 17, 8)), C('colB', 'Colour B', 38, rgb(9, 17, 22)),
            S('job0', 'Job 1 name', 40, 8, 'DISHES'), S('job1', 'Job 2 name', 48, 8, 'SHELVES'), S('job2', 'Job 3 name', 56, 8, 'PAPERS'), S('job3', 'Job 4 name', 64, 8, 'PIZZA')] },
        rail: { id: 'rail', rom: 'ds_rail', kind: 'rail', section: 'RAIL', size: 40, name: 'Corridor Patrol (rail shooter)', template: 'rail_shooter', blurb: 'Waves and a boss down a corridor with stylus aim and reloading.', fields: [
            S('title', 'Title', 0, 24, 'CORRIDOR PATROL'), N('waves', 'Waves', 24, 1, 9, 3), N('perWave', 'Enemies per wave', 25, 1, 12, 4), N('enemyHp', 'Enemy health', 26, 1, 9, 2), N('mag', 'Magazine size', 27, 1, 30, 6),
            N('reload', 'Reload time (frames)', 28, 4, 240, 44, { mul: 4 }), N('telegraph', 'Enemy warning time', 29, 10, 120, 50), N('bossHp', 'Boss health', 30, 2, 250, 24, { mul: 2 }), N('difficulty', 'Difficulty (1-20)', 31, 1, 20, 10),
            C('accent', 'Accent colour', 32, rgb(31, 26, 8)), C('wall', 'Wall colour', 34, rgb(7, 7, 9)), C('floor', 'Floor colour', 36, rgb(9, 7, 6)), C('hit', 'Hit flash colour', 38, rgb(31, 10, 10))] },
        side3d: { id: 'side3d', rom: 'ds_side3d', kind: 'side3d', section: 'SDE3', size: 37, name: 'Block Avenue (3D side-scroller)', template: 'sidescroller_3d', blurb: 'A perspective lane runner with key gates across several levels.', fields: [
            S('title', 'Title', 0, 24, 'BLOCK AVENUE'), N('levels', 'Levels', 24, 1, 9, 3), N('lives', 'Lives', 25, 1, 9, 3), N('runSpeed', 'Run speed', 26, 0.5, 6, 2.2, { div: 10 }), N('jumpPower', 'Jump power', 27, 2, 12, 7, { div: 10 }),
            N('gravity', 'Gravity', 28, 0.1, 0.9, 0.42, { div: 100 }), N('lanes', 'Lanes', 29, 1, 3, 3), C('sky', 'Sky colour', 30, rgb(8, 14, 30)), C('block', 'Block colour', 32, rgb(24, 27, 36)), C('accent', 'Accent colour', 34, rgb(31, 21, 8))] },
        life3d: { id: 'life3d', rom: 'ds_life3d', kind: 'life3d', section: 'L3DT', size: 44, name: 'Tiny Town (3D life sim)', template: null, blurb: 'A small 3D town: work, shop and pay rent over a week or more.', fields: [
            S('title', 'Town name', 0, 24, 'TINY TOWN'), N('days', 'Days', 24, 1, 30, 7), N('speed', 'Walking speed', 25, 0.5, 4, 1.5, { div: 10 }), N('money', 'Starting money', 26, 0, 255, 40), N('pay', 'Pay per job', 27, 1, 255, 12), N('rent', 'Rent', 28, 0, 255, 8),
            N('price0', 'Item 1 price', 30, 1, 255, 30), N('price1', 'Item 2 price', 31, 1, 255, 18), N('price2', 'Item 3 price', 32, 1, 255, 12), N('price3', 'Item 4 price', 33, 1, 255, 10), N('price4', 'Item 5 price', 34, 1, 255, 14), N('price5', 'Item 6 price', 35, 1, 255, 16),
            C('sky', 'Sky', 36, rgb(12, 19, 27)), C('road', 'Road', 38, rgb(11, 11, 13)), C('wall', 'Walls', 40, rgb(26, 20, 14)), C('accent', 'Accent', 42, rgb(31, 22, 8))] }
    };
    D.IDS = Object.keys(D.GAMES);
    const up = (s, n) => String(s == null ? '' : s).toUpperCase().replace(/[^A-Z0-9 .'!?&-]/g, '').slice(0, n);
    const real = (f, byte) => f.mul ? byte * f.mul : f.div ? byte / f.div : byte, toByte = (f, v) => f.mul ? v / f.mul : f.div ? v * f.div : v;
    /* defaults in real units */
    D.defaults = id => { const g = D.GAMES[id], o = {}; g.fields.forEach(f => { o[f.key] = f.def; }); return o; };
    D.fix = (id, v) => {
        const g = D.GAMES[id], o = {}; v = v || {};
        g.fields.forEach(f => {
            let x = v[f.key]; if (x == null || x === '') x = f.def;
            if (f.type === 'str') o[f.key] = up(x, f.len) || f.def;
            else if (f.type === 'col') o[f.key] = (+x) & 0x7fff;
            else { const lo = f.lo, hi = f.hi; let n = +x; if (isNaN(n)) n = f.def; n = Math.max(lo, Math.min(hi, n)); o[f.key] = f.div ? Math.round(n * f.div) / f.div : f.mul ? Math.round(n / f.mul) * f.mul : Math.round(n);}
        });
        return o;
    };
    const section = (id, v) => {
        const g = D.GAMES[id], b = new Uint8Array(g.size), dv = new DataView(b.buffer), d = D.fix(id, v);
        g.fields.forEach(f => {
            const x = d[f.key];
            if (f.type === 'str') { for (let i = 0; i < x.length && i < f.len; i++) b[f.off + i] = x.charCodeAt(i); }
            else if (f.type === 'col') dv.setUint16(f.off, x, true);
            else if (f.type === 'u16') dv.setUint16(f.off, x, true);
            else b[f.off] = Math.round(toByte(f, x)) & 255;
        });
        return b;
    };
    D.build = P => {
        const id = P && P.dsgame && P.dsgame.game, g = D.GAMES[id]; if (!g) throw new Error('No DS game selected');
        const sec = section(id, P.dsgame.v), off = 48, blk = new Uint8Array((off + sec.length + 15) & ~15), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, 1, true); blk.set([...g.section].map(c => c.charCodeAt(0)), 20); v.setUint32(24, off, true); v.setUint32(28, sec.length, true); blk.set(sec, off);
        return { block: blk, game: id, bytes: sec.length };
    };
    D.parse = (id, sec) => {
        const g = D.GAMES[id], dv = new DataView(sec.buffer, sec.byteOffset, sec.byteLength), o = {};
        g.fields.forEach(f => {
            if (f.type === 'str') { let s = ''; for (let i = 0; i < f.len && sec[f.off + i]; i++) s += String.fromCharCode(sec[f.off + i]); o[f.key] = s; }
            else if (f.type === 'col') o[f.key] = dv.getUint16(f.off, true) & 0x7fff;
            else if (f.type === 'u16') o[f.key] = dv.getUint16(f.off, true);
            else o[f.key] = real(f, sec[f.off]);
        });
        return o;
    };
    D.start = (id, title) => { const v = D.defaults(id); if (title) v.title = up(title, 24); return { game: id, v }; };
    if (node) module.exports = D; else root.NRDsGames = D;
})(typeof window !== 'undefined' ? window : globalThis);
