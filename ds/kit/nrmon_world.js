/* nrmon_world.js - how large the world is, and how large each console's Pokemon games were.
 *
 * A Pokemon region is not one map: it is dozens of town and route maps laid edge to edge. This module
 * measures this project the same way - areas, tiles of world, screens of walking - and compares it with
 * the published size of the same generation's region. `resize` sizes every area for a console, `grow`
 * adds roads and hidden places up to the engine's limits, and `verify` is the World tab's preflight.
 *
 *   NRMonWorld.compare(P, 'gba')  -> {areas, refAreas, tiles, refTiles, ratio, ...}
 *   NRMonWorld.resize(P, 'gba')   -> every town, road and hidden place set to that console's map size
 *   NRMonWorld.grow(P, 'gbc')     -> add roads and hidden areas toward the region's area count
 *   NRMonWorld.reach(P)           -> which towns the roads actually connect
 *
 * The cartridge engines draw a fixed map (mon.c: a 26 x 20 tile buffer, 24 x 18 towns, 26 x 18 roads) and
 * that is C, so a map larger than that shows in the studio, not in the ROM until mon.c is rebuilt.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const M = isNode ? require('./nrmon.js') : root.NRMon;
    const WD = {};
    WD.ENGINE = { w: 26, h: 20, town: [24, 18], route: [26, 18], hidden: [20, 14] };
    WD.MAX_ROUTES = 24;
    WD.MAX_HIDDEN = 8;

    WD.CONSOLES = function () { return M.worldConsoles(); };
    WD.console = function (id) {
        const list = WD.CONSOLES();
        return list.find(c => c.id === id) || list[0];
    };
    WD.kinds = ['town', 'route', 'hidden'];
    WD.kindName = { town: 'Town', route: 'Road', hidden: 'Hidden area' };
    function target(con, kind) {
        const c = WD.console(con);
        return kind === 'town' ? c.town : kind === 'hidden' ? c.hidden : c.route;
    }

    /* every area of the world, with the size it is drawn at */
    WD.areas = function (P) {
        const m = M.normalize(P), out = [];
        for (const t of m.towns) out.push({ kind: 'town', id: t.id, name: t.name, w: t.w | 0 || WD.ENGINE.town[0], h: t.h | 0 || WD.ENGINE.town[1], theme: t.theme });
        for (const r of m.routes) out.push({ kind: 'route', id: r.id, name: r.name, w: r.w | 0 || WD.ENGINE.route[0], h: r.h | 0 || WD.ENGINE.route[1], theme: r.theme, from: r.from, to: r.to, weather: r.weather });
        for (const h of m.hidden) out.push({ kind: 'hidden', id: h.id, name: h.name, w: h.w | 0 || WD.ENGINE.hidden[0], h: h.h | 0 || WD.ENGINE.hidden[1], theme: h.theme, weather: h.weather });
        for (const a of out) a.tiles = Math.max(0, a.w) * Math.max(0, a.h);
        return out;
    };
    WD.measure = function (P) {
        const m = M.normalize(P), areas = WD.areas(P);
        const towns = areas.filter(a => a.kind === 'town'), roads = areas.filter(a => a.kind === 'route'), hidden = areas.filter(a => a.kind === 'hidden');
        const tiles = areas.reduce((n, a) => n + a.tiles, 0);
        return {
            areas: areas.length, towns: towns.length, routes: roads.length, hidden: hidden.length,
            tiles: tiles, largest: areas.slice().sort((a, b) => b.tiles - a.tiles)[0] || null,
            list: areas
        };
    };
    /* screens of walking: a screen is the console's own resolution divided by its tile size */
    WD.screens = function (P, con) {
        const c = WD.console(con), m = WD.measure(P);
        const sw = Math.max(1, Math.floor(c.screen[0] / c.tilePx)), sh = Math.max(1, Math.floor(c.screen[1] / c.tilePx));
        return { perScreen: sw * sh, screens: Math.round(m.tiles / (sw * sh) * 10) / 10, grid: [sw, sh] };
    };
    /* the size comparison that makes the Worlds tab honest: this project against the generation's region */
    WD.compare = function (P, con) {
        const c = WD.console(con), m = WD.measure(P), sc = WD.screens(P, con);
        const refAreas = (c.refRoutes | 0) + (c.refTowns | 0);
        const refTiles = c.refTiles || refAreas * (c.area[0] * c.area[1]);
        return {
            console: c, areas: m.areas, refAreas: refAreas, tiles: m.tiles, refTiles: refTiles,
            ratio: refTiles ? Math.round(m.tiles / refTiles * 1000) / 10 : 0,
            screens: sc.screens, perScreen: sc.perScreen, grid: sc.grid,
            areaRatio: refAreas ? Math.round(m.areas / refAreas * 1000) / 10 : 0
        };
    };

    /* set every area to the size this console's Pokemon maps were, so the studio's world is that large */
    WD.resize = function (P, con) {
        const m = M.normalize(P), c = WD.console(con), out = { towns: 0, routes: 0, hidden: 0, tiles: 0 };
        for (const t of m.towns) { t.w = c.town[0]; t.h = c.town[1]; out.towns++; }
        for (const r of m.routes) { r.w = c.route[0]; r.h = c.route[1]; out.routes++; }
        for (const h of m.hidden) { h.w = c.hidden[0]; h.h = c.hidden[1]; out.hidden++; }
        out.tiles = WD.measure(P).tiles;
        return out;
    };
    WD.resizeArea = function (P, kind, id, w, h) {
        const m = M.normalize(P), list = kind === 'town' ? m.towns : kind === 'route' ? m.routes : m.hidden;
        const a = list.find(x => x.id === id);
        if (!a) return false;
        a.w = Math.max(4, Math.min(64, w | 0 || a.w)); a.h = Math.max(4, Math.min(64, h | 0 || a.h));
        return true;
    };

    /* add roads and hidden places until the world has as many areas as the generation's region, stopping at
     * the engine's table limits (24 roads, 8 hidden places). The new rows are ordinary editable data. */
    WD.grow = function (P, con) {
        const m = M.normalize(P), c = WD.console(con);
        const want = (c.refRoutes | 0) + (c.refTowns | 0);
        const out = { routes: 0, hidden: 0, stopped: '' };
        const towns = m.towns || [];
        if (!towns.length) return out;
        let guard = 0;
        while (m.routes.length + m.hidden.length + m.towns.length < want && guard++ < 40) {
            if (m.routes.length < WD.MAX_ROUTES) {
                const id = Math.max(0, ...m.routes.map(r => r.id)) + 1;
                const base = m.routes[m.routes.length - 1] || {};
                const i = m.routes.length;
                m.routes.push({
                    id: id, name: 'Road ' + id, from: towns[i % towns.length].id, to: towns[(i + 1) % towns.length].id,
                    theme: base.theme || 17, gate: 0, weather: base.weather || 0,
                    enc: (base.enc || []).slice(0, 4).map(e => ({ species: e.species, lv: e.lv, maxLv: e.maxLv })),
                    trainers: [], w: c.route[0], h: c.route[1]
                });
                out.routes++;
            } else if (m.hidden.length < WD.MAX_HIDDEN) {
                const id = Math.max(0, ...m.hidden.map(h => h.id)) + 1;
                const base = m.hidden[m.hidden.length - 1] || m.routes[m.routes.length - 1] || {};
                m.hidden.push({
                    id: id, name: 'Unmapped ' + id, theme: base.theme || 10, gate: 0, weather: base.weather || 0,
                    enc: (base.enc || []).slice(0, 3).map(e => ({ species: e.species, lv: e.lv, maxLv: e.maxLv })),
                    guardian: base.guardian || 1, lore: '', w: c.hidden[0], h: c.hidden[1]
                });
                out.hidden++;
            } else { out.stopped = 'The engines hold 24 roads and 8 hidden areas; this world is at that limit.'; break; }
        }
        return out;
    };

    /* which towns the roads actually connect, walking from the starting town */
    WD.reach = function (P) {
        const m = M.normalize(P), seenTown = new Set([m.startTown | 0]), seenRoad = new Set();
        let grew = true;
        while (grew) {
            grew = false;
            for (const r of m.routes) {
                if (seenRoad.has(r.id)) continue;
                if (seenTown.has(r.from) || seenTown.has(r.to)) {
                    seenRoad.add(r.id);
                    if (!seenTown.has(r.from)) { seenTown.add(r.from); grew = true; }
                    if (!seenTown.has(r.to)) { seenTown.add(r.to); grew = true; }
                }
            }
        }
        return {
            towns: seenTown.size, routes: seenRoad.size,
            orphanTowns: m.towns.filter(t => !seenTown.has(t.id)).map(t => t.name),
            orphanRoutes: m.routes.filter(r => !seenRoad.has(r.id)).map(r => r.name)
        };
    };

    WD.verify = function (P) {
        const m = M.normalize(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        const areas = WD.areas(P), m2 = WD.measure(P);
        const bad = areas.filter(a => !(a.w >= 8 && a.h >= 8 && a.w <= 64 && a.h <= 64));
        add('sizes', 'Every area has a size a console can hold', bad.length ? 'fail' : 'pass',
            bad.length ? bad.map(a => a.name + ' ' + a.w + 'x' + a.h).join(', ') : m2.areas + ' areas, ' + m2.tiles + ' tiles of world.');
        const big = areas.filter(a => a.w > WD.ENGINE.w || a.h > WD.ENGINE.h);
        add('engine', 'Sizes the cartridge can draw today', big.length ? 'warn' : 'pass',
            big.length ? big.length + ' areas are larger than the engine\'s 26 x 20 tile buffer: they are studio and project data until mon.c is rebuilt with bigger maps.' : 'Every area fits the engine\'s current 26 x 20 tile buffer.');
        const gbc = WD.compare(P, 'gbc'), gba = WD.compare(P, 'gba');
        add('gbc', 'Against a Game Boy Color region', gbc.ratio >= 80 ? 'pass' : gbc.ratio >= 40 ? 'warn' : 'warn',
            m2.areas + ' areas / ' + gbc.refAreas + ' and ' + m2.tiles + ' tiles / ' + gbc.refTiles + ': ' + gbc.ratio + '% of Crystal\'s world, ' + gbc.screens + ' screens.');
        add('gba', 'Against a Game Boy Advance region', gba.ratio >= 80 ? 'pass' : 'warn',
            m2.areas + ' areas / ' + gba.refAreas + ' and ' + m2.tiles + ' tiles / ' + gba.refTiles + ': ' + gba.ratio + '% of FireRed\'s world, ' + gba.screens + ' screens.');
        const r = WD.reach(P);
        add('reach', 'The roads connect the world', r.orphanTowns.length || r.orphanRoutes.length ? 'warn' : 'pass',
            r.orphanTowns.length || r.orphanRoutes.length
                ? r.towns + ' towns reachable; cut off: ' + (r.orphanTowns.concat(r.orphanRoutes).slice(0, 6).join(', ') || '—')
                : 'All ' + r.towns + ' towns and ' + r.routes + ' roads are reachable from ' + ((m.towns.find(t => t.id === m.startTown) || {}).name || 'the start') + '.');
        return { ok: !out.some(c => c.status === 'fail'), checks: out, measure: m2 };
    };

    root.NRMonWorld = WD;
    if (typeof module !== 'undefined' && module.exports) module.exports = WD;
})(typeof window !== 'undefined' ? window : globalThis);
