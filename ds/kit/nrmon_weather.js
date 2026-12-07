/* nrmon_weather.js - weather for the monster-collection RPG ("Hollow Chorus").
 *
 * Weather is ordinary data (P.mon.weather.kinds): each kind names the types it strengthens and weakens,
 * how much it chips a turn, and how it touches accuracy, catching and the wild encounter rate. A route
 * stores which kind it runs under (Routes tab), so the world has weather without a single hard-coded map.
 *
 *   NRMonWeather.at(P, 3)                 -> the kind id route 3 rolls under
 *   NRMonWeather.damage(P, kind, type)    -> the damage multiplier for a move type
 *   NRMonWeather.begin(P, st, kind, route)  -> starts a spell on a battle state
 *   NRMonWeather.tick(P, st)              -> chip damage and the turn counter
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const M = isNode ? require('./nrmon.js') : root.NRMon;
    const WX = {};
    const num = (v, d) => { const n = +v; return Number.isFinite(n) ? n : d; };
    const has = (list, v) => Array.isArray(list) && list.indexOf(v | 0) >= 0;

    WX.cfg = function (P) {
        const base = M.weatherDefaults(), w = (P && P.mon && P.mon.weather) || {};
        return {
            default: num(w.default, base.default) | 0,
            turns: Math.max(0, num(w.turns, base.turns) | 0),
            kinds: Array.isArray(w.kinds) && w.kinds.length ? w.kinds : base.kinds
        };
    };
    WX.kinds = P => WX.cfg(P).kinds;
    WX.of = function (P, id) {
        const cfg = WX.cfg(P);
        return cfg.kinds.find(k => (k.id | 0) === (id | 0)) || cfg.kinds[0];
    };
    WX.name = (P, id) => (WX.of(P, id) || {}).name || 'Clear';
    WX.colour = (P, id) => (WX.of(P, id) || {}).colour || '#7fc9ff';
    /* the kind a route runs under; a route without one uses the project default */
    WX.at = function (P, routeId) {
        if (routeId == null) return WX.cfg(P).default;
        const m = M.normalize(P);
        const place = (m.routes || []).find(r => r.id === routeId) || (m.hidden || []).find(h => h.id === routeId);
        const id = place && place.weather != null ? place.weather : WX.cfg(P).default;
        return (WX.of(P, id) || {}).id | 0;
    };
    /* damage: a boosted type hits harder, a weakened one fizzles */
    WX.damage = function (P, kindId, type) {
        const k = WX.of(P, kindId);
        if (!k || !(k.id | 0)) return 1;
        let mul = 1;
        if (has(k.boosts, type)) mul *= num(k.boostMul, 1.5);
        if (has(k.weakens, type)) mul *= num(k.weakenMul, 0.67);
        return mul;
    };
    /* chip damage a turn: 0 when the kind is harmless to this monster's types */
    WX.chip = function (P, kindId, sp) {
        const k = WX.of(P, kindId);
        if (!k || !(k.id | 0) || !num(k.chip, 0)) return 0;
        if (sp && (has(k.chipSafe, sp.t1) || has(k.chipSafe, sp.t2))) return 0;
        return num(k.chip, 0);
    };
    WX.accMul = (P, kindId) => num((WX.of(P, kindId) || {}).accMul, 1);
    WX.catchMul = (P, kindId) => num((WX.of(P, kindId) || {}).catchMul, 1);
    WX.encMul = (P, kindId) => num((WX.of(P, kindId) || {}).encMul, 1);
    WX.note = (P, kindId) => (WX.of(P, kindId) || {}).note || '';

    /* start a spell on a battle state: the kind wins over the route, and clear means no counter */
    WX.begin = function (P, st, kindId, routeId) {
        if (!st) return null;
        const cfg = WX.cfg(P), id = kindId == null ? WX.at(P, routeId) : (kindId | 0);
        const k = WX.of(P, id);
        st.weather = k.id | 0;
        st.weatherTurns = (k.id | 0) ? cfg.turns : 0;
        if (k.id | 0) st.log.push(k.name + ': ' + (k.note || ''));
        return k;
    };
    /* the end of a turn: chip both sides, then count the spell down. Returns what happened so the battle
     * can log it and faint whoever ran out of HP. */
    WX.tick = function (P, st) {
        const out = { msgs: [], fainted: [] };
        if (!st || !(st.weather | 0)) return out;
        for (const side of ['own', 'foe']) {
            const mon = side === 'own' ? st.own : st.foe;
            if (!mon || mon.hp <= 0) continue;
            const sp = M.normalize(P).monsters.find(s => s.id === mon.species) || {};
            const frac = WX.chip(P, st.weather, sp);
            if (!frac) continue;
            const maxhp = Math.max(1, mon.maxhp || 1);
            const dmg = Math.max(1, Math.floor(maxhp * frac));
            mon.hp = Math.max(0, mon.hp - dmg);
            out.msgs.push(((mon.name) || ((sp && sp.name) || 'The monster')) + ' is hurt by ' + WX.name(P, st.weather) + ' (' + dmg + ').');
            if (mon.hp <= 0) out.fainted.push(side);
        }
        st.weatherTurns = Math.max(0, (st.weatherTurns | 0) - 1);
        if (!st.weatherTurns) {
            out.msgs.push('The ' + String(WX.name(P, st.weather)).toLowerCase() + ' clears.');
            st.weather = 0;
        }
        return out;
    };

    WX.verify = function (P) {
        const cfg = WX.cfg(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        const ids = new Set(), bad = [];
        for (const k of cfg.kinds) {
            if (ids.has(k.id)) bad.push(k.name + ' repeats id ' + k.id); else ids.add(k.id);
            for (const key of ['boostMul', 'weakenMul', 'accMul', 'catchMul', 'encMul']) {
                const v = num(k[key], 1);
                if (!(v > 0 && v <= 4)) bad.push(k.name + ' has ' + key + ' ' + v);
            }
            if (!(num(k.chip, 0) >= 0 && num(k.chip, 0) < 0.5)) bad.push(k.name + ' chips ' + Math.round(num(k.chip, 0) * 100) + '% a turn');
        }
        add('kinds', 'Weather kinds are well formed', bad.length ? 'fail' : 'pass', bad.length ? bad.join('; ') : cfg.kinds.length + ' kinds, ids unique, every multiplier between 0 and 4.');
        add('default', 'A default kind exists', cfg.kinds.some(k => (k.id | 0) === cfg.default) ? 'pass' : 'fail', 'Routes without their own weather run under ' + WX.name(P, cfg.default) + '.');
        add('turns', 'A spell lasts a sensible number of turns', cfg.turns >= 1 && cfg.turns <= 20 ? 'pass' : 'warn', cfg.turns + ' turns.');
        const m = M.normalize(P), badRoute = m.routes.filter(r => !ids.has(r.weather | 0));
        add('routes', 'Every route has a real weather', badRoute.length ? 'fail' : 'pass', badRoute.length ? badRoute.map(r => r.name).join(', ') : m.routes.length + ' routes, ' + m.routes.filter(r => (r.weather | 0) !== cfg.default).length + ' of them with their own weather.');
        return { ok: !out.some(c => c.status === 'fail'), checks: out };
    };

    root.NRMonWeather = WX;
    if (typeof module !== 'undefined' && module.exports) module.exports = WX;
})(typeof window !== 'undefined' ? window : globalThis);
