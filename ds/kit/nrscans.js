/* nrscans.js - the bridge from the Research Lab's scans to the games the studio builds.
 *
 * The desktop scanner keeps detailed measurements in physics_library.json:
 *   { games: { "Game name": { vehicles: {...}, characters: {...}, weapons: {...}, light: [...],
 *                             tables: [{ file, kind, rows, cols, stats, data }] } } }
 * and every scanned ROM gets a record in the code database (name, platform, genre, hardware use, code map).
 * This module makes both of them readable by the offline AI and usable as build presets:
 *
 *   SC.counts(lib, records)          how much data there is
 *   SC.games(lib)                    one entry per scanned game
 *   SC.search(lib, query, {records}) matching games/tables, with their numbers
 *   SC.table(lib, query, kind)       one table (columns, stats, first rows) for the AI to read
 *   SC.context(lib, text, {records}) compact prompt text, matched to the request
 *   SC.genreHint(lib, records, text) the best template id for "make a game like that ROM"
 *   SC.apply(P, lib, text, {records}) apply scanned handling to a race/combat game and record where it came from
 *
 * Only measurements are kept: no ROM bytes, pictures, sounds, text or code pass through here.
 */
(function (root) {
    'use strict';
    const SC = {};
    SC.VERSION = 1;
    const node = n => (typeof require === 'function' ? require(n) : null);
    const STOP = /^(to|in|of|on|an|as|at|be|by|do|go|if|is|it|me|my|no|or|so|up|we|the|and|for|with|that|this|make|made|game|games|want|can|cars?|you|are|from|into|have|has|but|not|all|any|some|more|new|get|set|use|add|out|one|two|its|multiple|should|would|could|like|just|then|them|they|also|build|create|play|please|about|with|using|data|rom|roms|scan|scanned)$/;
    const words = text => [...new Set((String(text || '').toLowerCase().match(/[a-z0-9]{2,}/g) || []).filter(w => !STOP.test(w)))];
    const hit = (ws, s) => { const x = String(s || '').toLowerCase(); return ws.reduce((n, w) => n + (x.includes(w) ? 1 : 0), 0); };
    const num = v => (typeof v === 'number' && isFinite(v)) ? v : (+v || 0);
    const uniq = a => [...new Set(a.filter(Boolean))];
    const cut = (s, n) => { s = String(s || ''); return s.length > n ? s.slice(0, Math.max(0, n - 1)) + '…' : s; };
    const gameRows = lib => Object.entries((lib && lib.games) || {}).map(([name, d]) => ({
        name, platform: d.platform || '', genre: d.genre || '', scanned: d.scanned || '',
        vehicles: d.vehicles || {}, characters: d.characters || {}, weapons: d.weapons || {}, light: d.light || [],
        tables: Array.isArray(d.tables) ? d.tables : []
    }));
    const recordRows = records => (records || []).filter(r => r && (r.name || r.title)).map(r => ({
        name: r.name || r.title, platform: r.platform || '', genre: r.genre || '', size: r.size || 0,
        code: r.code || null, tech: r.tech || [], uses: r.uses || [], tables: Array.isArray(r.tables) ? r.tables : []
    }));
    SC.games = lib => gameRows(lib);
    SC.counts = (lib, records) => {
        const gs = gameRows(lib), rs = recordRows(records);
        const ts = gs.reduce((n, g) => n + g.tables.length, 0), vs = gs.reduce((n, g) => n + Object.keys(g.vehicles).length, 0),
            cs = gs.reduce((n, g) => n + Object.keys(g.characters).length, 0), ws = gs.reduce((n, g) => n + Object.keys(g.weapons).length, 0);
        return { games: gs.length, records: rs.length, tables: ts, vehicles: vs, characters: cs, weapons: ws, light: gs.reduce((n, g) => n + g.light.length, 0) };
    };
    /* every table the studio can see, detailed library rows first, then the table summaries stored on ROM records */
    SC.allTables = (lib, records) => {
        const out = [];
        for (const g of gameRows(lib)) for (const t of g.tables) out.push(Object.assign({ game: g.name, platform: g.platform, genre: g.genre, detailed: !!(t.data && t.data.length) }, t));
        for (const r of recordRows(records)) for (const t of r.tables) if (!out.some(x => x.game === r.name && x.file === t.file && x.kind === t.kind)) out.push(Object.assign({ game: r.name, platform: r.platform, genre: r.genre, detailed: !!(t.data && t.data.length) }, t));
        return out;
    };
    SC.search = (lib, query, opts = {}) => {
        const ws = words(query);
        return SC.allTables(lib, opts.records).map(t => {
            const text = t.game + ' ' + t.kind + ' ' + (t.file || '');
            let score = ws.length ? hit(ws, text) : 1;
            if (t.data && ws.length && !score) score = hit(ws, JSON.stringify(t.data.slice(0, 6)));
            return { score, t };
        }).filter(x => x.score > 0).sort((a, b) => b.score - a.score).slice(0, opts.max || 8).map(x => x.t);
    };
    SC.table = (lib, query, kind) => {
        const rows = SC.search(lib, query, { max: 20 }).filter(t => !kind || t.kind === kind);
        const t = rows.find(x => x.detailed) || rows[0];
        if (!t) return null;
        const cols = ['label'].concat(Array.from({ length: Math.max(0, Math.min(24, (t.cols || 1))) }, (_, i) => 'v' + (i + 1)));
        return { game: t.game, platform: t.platform, genre: t.genre, file: t.file, kind: t.kind, rows: t.rows, cols: t.cols, stats: t.stats || [], columns: cols, data: (t.data || []).slice(0, 30) };
    };
    const vehicleList = lib => {
        const out = [];
        for (const g of gameRows(lib)) for (const [name, v] of Object.entries(g.vehicles)) {
            const kmh = num(v.maxKmh) || num(v.maxSpeed) * 3.6;
            if (kmh > 0) out.push({ game: g.name, platform: g.platform, genre: g.genre, name, kmh: Math.round(kmh), mass: num(v.mass), accel: num(v.accel), grip: num(v.grip) });
        }
        return out;
    };
    const matchingGames = (lib, text, opts = {}) => {
        const ws = words(text), gs = gameRows(lib);
        const scored = gs.map(g => ({ g, score: hit(ws, g.name + ' ' + g.genre + ' ' + Object.keys(g.vehicles).join(' ') + ' ' + g.tables.map(t => t.kind).join(' ')) })).filter(x => x.score > 0).sort((a, b) => b.score - a.score);
        if (scored.length) return scored.slice(0, opts.max || 2).map(x => x.g);
        return gs.filter(g => g.tables.length || Object.keys(g.vehicles).length).slice(0, opts.max || 2);
    };
    SC.summary = (lib, records) => {
        const c = SC.counts(lib, records), gs = gameRows(lib);
        if (!c.games && !c.records) return 'Nothing scanned yet. Scan a ROM in the Research Lab; its numbers become build data here.';
        const lines = [c.games + ' scanned game data set(s), ' + c.tables + ' detailed table(s), ' + c.vehicles + ' vehicle(s), ' + c.weapons + ' weapon(s), ' + c.characters + ' character stat row(s), plus ' + c.records + ' scanned ROM record(s).'];
        for (const g of gs.slice(0, 4)) {
            const v = Object.values(g.vehicles).map(x => Math.round(num(x.maxKmh) || num(x.maxSpeed) * 3.6)).filter(x => x > 0);
            lines.push(g.name + (g.platform ? ' (' + g.platform + ')' : '') + ': ' + Object.keys(g.vehicles).length + ' vehicles' + (v.length ? ', up to ' + Math.max(...v) + ' km/h' : '') + ', ' + g.tables.length + ' tables' + (g.tables.length ? ' [' + uniq(g.tables.map(t => t.kind)).join(', ') + ']' : ''));
        }
        return lines.join('\n');
    };
    SC.context = (lib, text, opts = {}) => {
        const c = SC.counts(lib, opts.records);
        if (!c.games) return '';
        const ws = words(text), gs = matchingGames(lib, text), lines = [];
        for (const g of gs) {
            const v = Object.values(g.vehicles).map(x => ({ kmh: Math.round(num(x.maxKmh) || num(x.maxSpeed) * 3.6), name: x.name })).filter(x => x.kmh > 0).sort((a, b) => b.kmh - a.kmh);
            const t = g.tables.slice(0, 4);
            lines.push(g.name + (g.platform ? ' (' + g.platform + ')' : '') + ': ' + Object.keys(g.vehicles).length + ' vehicles' + (v.length ? ' (fastest ' + v[0].kmh + ' km/h: ' + (Object.keys(g.vehicles).find(k => Math.round(num(g.vehicles[k].maxKmh) || num(g.vehicles[k].maxSpeed) * 3.6) === v[0].kmh) || '?') + ')' : '') + ', ' + Object.keys(g.weapons).length + ' weapons, ' + Object.keys(g.characters).length + ' character rows; tables: ' + (t.length ? t.map(x => x.kind + ' ' + x.rows + 'x' + x.cols).join(', ') : 'none') + '.');
            for (const tab of t.filter(x => x.data && x.data.length).slice(0, 1)) lines.push('  ' + tab.kind + ' (' + tab.file + '), first rows: ' + tab.data.slice(0, 3).map(r => r.join(' ')).join(' | '));
        }
        const recs = recordRows(opts.records).map(r => ({ r, score: hit(ws, r.name + ' ' + r.genre + ' ' + r.platform) })).filter(x => x.score > 0).sort((a, b) => b.score - a.score).slice(0, 2).map(x => x.r);
        if (recs.length) lines.push('Scanned ROMs that match: ' + recs.map(r => r.name + ' (' + (r.platform || '?') + (r.genre ? ', ' + r.genre : '') + (r.tables.length ? ', ' + r.tables.length + ' tables' : '') + ')').join('; ') + '.');
        if (c.vehicles) lines.push('Use scan_apply to fit the scanned vehicle handling to a race or combat game, or scan_table to read any table.');
        return cut('Scanned ROM data (measurements only, from this computer):\n' + lines.join('\n'), opts.max || 1700);
    };
    /* the template id that matches a scanned game's own genre, used when the request does not name a game type */
    const GENRE_HINT = [[/kart/, 'kart_racing'], [/racing|driving|rally/, 'racing'], [/wrestl/, 'wrestling'], [/fight/, 'fighting'], [/basket/, 'basketball'], [/baseball/, 'baseball'],
        [/first.?person|fps|shooter/, 'shooter_fps'], [/third.?person|tps/, 'shooter_tps'], [/platform/, 'platformer'], [/shoot.?em|shmup|bullet/, 'shmup'],
        [/rpg|role.?play/, 'jrpg'], [/farm/, 'farm_sim'], [/city|tycoon|build/, 'city_builder'], [/puzzle|match|falling|tetris/, 'puzzle_falling'], [/memory|card/, 'memory_puzzle'],
        [/race|kart/, 'racing'], [/sports|skate|snow|bmx/, 'trick_sports'], [/horror|survival/, 'survival_rpg'], [/adventure|zelda|dungeon/, 'action_adventure'], [/paint|colou?r/, 'coloring_book'], [/music|rhythm|beat/, 'music_maker']];
    /* the scanned-ROM records (code maps, platforms, genres) that match a request, for the planner */
    SC.recordContext = (records, text, max) => {
        const ws = words(text), rs = recordRows(records).map(r => ({ r, score: ws.length ? hit(ws, r.name + ' ' + r.genre + ' ' + r.platform + ' ' + r.tech.join(' ')) : 0 })).filter(x => x.score > 0).sort((a, b) => b.score - a.score).slice(0, 4).map(x => x.r);
        if (!rs.length) return '';
        return cut('Scanned ROM records that match: ' + rs.map(r => r.name + ' (' + (r.platform || '?') + (r.genre ? ', ' + r.genre : '') + (r.code && r.code.functions ? ', ' + r.code.functions + ' functions' : '') + ')').join('; ') + '.', max || 900);
    };
    SC.genreHint = (lib, records, text) => {
        const ws = words(text), gs0 = gameRows(lib);
        /* with one scanned game and no genre in the request, build that game's kind */
        if (!ws.length && gs0.length === 1 && gs0[0].genre) { const m = GENRE_HINT.find(([re]) => re.test(gs0[0].genre)); if (m) return m[1]; }
        if (!ws.length) return null;
        const rows = [];
        for (const r of recordRows(records)) rows.push({ s: hit(ws, r.name + ' ' + r.genre) * 2, g: r.genre });
        for (const g of gameRows(lib)) rows.push({ s: hit(ws, g.name + ' ' + g.genre), g: g.genre });
        rows.sort((a, b) => b.s - a.s);
        for (const row of rows.slice(0, 6)) { const m = GENRE_HINT.find(([re]) => re.test(String(row.g || ''))); if (m) return m[1]; }
        return null;
    };
    SC.pickVehicle = (lib, text) => {
        const vs = vehicleList(lib), ws = words(text); if (!vs.length) return null;
        const scored = vs.map(v => {
            let s = hit(ws, v.name + ' ' + v.game + ' ' + v.genre) * 3;
            if (/fast|speed|quick|race|kart|turbo/.test(text)) s += v.kmh / 40;
            if (/slow|heavy|truck|lorry|bus/.test(text)) s += (400 - v.kmh) / 40 + v.mass / 3000;
            return { v, s };
        }).sort((a, b) => b.s - a.s);
        return scored[0].v;
    };
    /* apply the matching scanned handling to the open game. It changes only settings the game really has, and
       records the game/table the numbers came from in P.scanData. No other kind of table is guessed into a setting. */
    SC.apply = (P, lib, text, opts = {}) => {
        const gs = matchingGames(lib, text, { max: 4 }), sources = uniq(gs.map(g => g.name).concat(SC.search(lib, text, { records: opts.records, max: 3 }).map(t => t.game)));
        const applied = [], notes = [], v = SC.pickVehicle(lib, text);
        if (P && v) {
            const add = (obj, key, to, label) => { if (!obj || typeof obj[key] !== 'number' || !isFinite(to)) return; const from = obj[key], val = Math.round(to); if (from === val) return; obj[key] = val; applied.push({ game: v.game, name: v.name, kind: 'vehicle handling', key: label, from, to: val }); };
            if (P.arcade && P.arcade.cfg) {
                if (typeof P.arcade.cfg.maxSpeed === 'number') add(P.arcade.cfg, 'maxSpeed', Math.max(60, Math.min(320, v.kmh)), 'arcade.cfg.maxSpeed');
                if (P.arcade.mode === 'kartparty' && typeof P.arcade.cfg.cc === 'number') { const cc = v.kmh >= 230 ? 3 : v.kmh >= 150 ? 2 : 1; add(P.arcade.cfg, 'cc', cc, 'arcade.cfg.cc'); }
            }
            if (P.race && typeof P.race.top === 'number') add(P.race, 'top', v.kmh >= 230 ? 3 : v.kmh >= 150 ? 2 : 1, 'race.top');
            if (!applied.length) notes.push('The scanned vehicle ' + v.name + ' (' + v.kmh + ' km/h) is available, but this game has no speed setting to receive it.');
        }
        const tables = SC.allTables(lib, opts.records).filter(t => !sources.length || sources.includes(t.game));
        if (tables.some(t => t.kind === 'weapons')) notes.push('A weapons table was scanned; read it with scan_table and set the gun numbers the game has.');
        if (tables.some(t => t.kind === 'character stats')) notes.push('Character stat rows were scanned; read them with scan_table before editing fighter or enemy numbers.');
        if (P) {
            const used = applied.map(a => ({ game: a.game, name: a.name, kind: a.kind, key: a.key, from: a.from, to: a.to }));
            P.scanData = Object.assign({}, P.scanData || {}, { version: SC.VERSION, sources, used, tables: tables.slice(0, 12).map(t => ({ game: t.game, kind: t.kind, file: t.file, rows: t.rows, cols: t.cols })) });
        }
        return { applied, sources, notes, scanned: !!gs.length };
    };
    if (typeof module !== 'undefined' && module.exports) module.exports = SC; else root.NRScans = SC;
})(typeof window !== 'undefined' ? window : globalThis);
