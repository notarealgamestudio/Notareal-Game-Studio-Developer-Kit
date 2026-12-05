/* Hollow Chorus - technical machines (TMs).
 *
 * A TM is a one-move teaching machine. In this game they are obtained the way Pokemon hands them out:
 *   gym    - the gym leader gives you one when you beat them
 *   route  - one lies on a road, and you pick it up by walking it
 *   shop   - a town's shop sells it for gold
 * The table itself is project data (Monster editor, Battle rules, TMs), so a fan can add their own.
 *
 * TM records: { id, name, move, source: 'gym'|'route'|'shop', where, price, reusable }
 * The run keeps what the player owns in run.tms ({ tmId: 1 }).
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && module.exports;
    const M = isNode ? require('./nrmon.js') : root.NRMon;
    const CARE = isNode ? require('./nrmon_care.js') : root.NRMonCare;

    const TM = {};
    const num = (v, d) => (typeof v === 'number' && isFinite(v) ? v : d);

    TM.cfg = function (P) {
        const m = M.normalize(P);
        return Array.isArray(m.tms) && m.tms.length ? m.tms : M.tmDefaults();
    };
    TM.of = function (P, id) { return TM.cfg(P).find(t => t.id === (id | 0)) || null; };
    TM.moveOf = function (P, tm) {
        if (!tm) return null;
        return (M.normalize(P).moves || []).find(m => m.id === (tm.move | 0)) || null;
    };
    TM.townOf = function (P, id) { return (M.normalize(P).towns || []).find(t => t.id === id) || null; };
    TM.routeOf = function (P, id) { return (M.normalize(P).routes || []).find(r => r.id === id) || null; };
    TM.trainerOf = function (P, id) { return (M.normalize(P).trainers || []).find(t => t.id === id) || null; };

    /* how the player gets it, in words, for the studio and the game's own text */
    TM.sourceText = function (P, tm) {
        if (!tm) return '';
        const mv = TM.moveOf(P, tm), name = mv ? mv.name : 'move ' + tm.move;
        if (tm.source === 'gym') {
            const tr = TM.trainerOf(P, tm.where);
            return 'Gym: ' + (tr ? tr.name : 'leader ' + tm.where) + ' hands it over when beaten, and it teaches ' + name + '.';
        }
        if (tm.source === 'route') {
            const r = TM.routeOf(P, tm.where);
            return 'Road: lying on ' + (r ? r.name : 'road ' + tm.where) + ', and it teaches ' + name + '.';
        }
        const t = TM.townOf(P, tm.where);
        return 'Shop: ' + (t ? t.name : 'town ' + tm.where) + ' sells it for ' + num(tm.price, 0) + ' gold, and it teaches ' + name + '.';
    };

    /* ---------------- what the player owns ---------------- */
    TM.owned = (run, id) => !!(run && run.tms && run.tms[id | 0]);
    TM.bag = function (P, run) {
        return TM.cfg(P).filter(t => TM.owned(run, t.id)).map(t => Object.assign({}, t, { mv: TM.moveOf(P, t) }));
    };
    TM.give = function (P, run, id) {
        const tm = TM.of(P, id);
        if (!tm || !run) return null;
        if (!run.tms) run.tms = {};
        if (run.tms[tm.id]) return null;
        run.tms[tm.id] = 1;
        return tm;
    };
    TM.forTrainer = function (P, trainerId) { return TM.cfg(P).filter(t => t.source === 'gym' && t.where === (trainerId | 0)); };
    TM.forRoute = function (P, routeId) { return TM.cfg(P).filter(t => t.source === 'route' && t.where === (routeId | 0)); };
    TM.forTown = function (P, townId) { return TM.cfg(P).filter(t => t.source === 'shop' && t.where === (townId | 0)); };

    /* the leader's reward: every TM that gym hands out, once */
    TM.award = function (P, run, trainerId) {
        const got = [];
        for (const tm of TM.forTrainer(P, trainerId)) {
            const g = TM.give(P, run, tm.id);
            if (g) got.push({ tm: g, mv: TM.moveOf(P, g) });
        }
        return got;
    };
    /* walking a road picks up what lies on it */
    TM.pickup = function (P, run, routeId) {
        const got = [];
        for (const tm of TM.forRoute(P, routeId)) {
            const g = TM.give(P, run, tm.id);
            if (g) got.push({ tm: g, mv: TM.moveOf(P, g) });
        }
        return got;
    };
    /* every road at once, for the studio's play-testing button */
    TM.pickupAll = function (P, run) {
        let got = [];
        for (const r of (M.normalize(P).routes || [])) got = got.concat(TM.pickup(P, run, r.id));
        return got;
    };
    TM.buy = function (P, run, tmId) {
        const tm = TM.of(P, tmId);
        if (!tm || tm.source !== 'shop') return { ok: false, reason: 'That machine is not for sale.' };
        if (TM.owned(run, tm.id)) return { ok: false, reason: 'You already own ' + tm.name + '.' };
        const price = num(tm.price, 0);
        if (num(run.money, 0) < price) return { ok: false, reason: 'Not enough gold for ' + tm.name + ' (' + price + ').' };
        run.money = num(run.money, 0) - price;
        TM.give(P, run, tm.id);
        return { ok: true, tm: tm, price: price };
    };
    TM.shop = function (P, run, townId) {
        return TM.forTown(P, townId).map(t => ({
            tm: t, mv: TM.moveOf(P, t), price: num(t.price, 0),
            owned: TM.owned(run, t.id), afford: num(run.money, 0) >= num(t.price, 0)
        }));
    };

    /* ---------------- teaching ---------------- */
    TM.knows = function (mon, moveId) {
        if (!mon || !Array.isArray(mon.moves)) return false;
        return mon.moves.some(id => (id | 0) === (moveId | 0));
    };
    /* TM.teach(P, run, partyIndex, tmId, { replace: slotIndex|true }) */
    TM.teach = function (P, run, partyIndex, tmId, opts) {
        const o = opts || {}, tm = TM.of(P, tmId), mv = TM.moveOf(P, tm);
        if (!tm) return { ok: false, reason: 'No such machine.' };
        if (!mv) return { ok: false, reason: tm.name + ' has no move set.' };
        if (!TM.owned(run, tm.id)) return { ok: false, reason: 'You do not own ' + tm.name + ' yet.' };
        const mon = run.party && run.party[partyIndex | 0];
        if (!mon) return { ok: false, reason: 'No monster in that slot.' };
        if (TM.knows(mon, mv.id)) return { ok: false, reason: 'It already knows ' + mv.name + '.' };
        if (!Array.isArray(mon.moves)) mon.moves = [];
        if (!mon.pp) mon.pp = {};
        const cap = Math.max(1, num((((M.normalize(P).battle || {}).rules) || {}).maxMoves, 4));
        let slot = -1;
        if (mon.moves.length < cap) slot = mon.moves.length;
        else if (typeof o.replace === 'number') slot = Math.max(0, Math.min(mon.moves.length - 1, o.replace | 0));
        else if (o.replace === true) {
            let weakest = 0;
            for (let i = 1; i < mon.moves.length; i++) {
                const a = (M.normalize(P).moves || []).find(x => x.id === mon.moves[i]) || { power: 0 };
                const b = (M.normalize(P).moves || []).find(x => x.id === mon.moves[weakest]) || { power: 0 };
                if (num(a.power, 0) < num(b.power, 0)) weakest = i;
            }
            slot = weakest;
        }
        if (slot < 0) return { ok: false, needsSlot: true, moves: mon.moves.slice(), reason: 'It already knows ' + cap + ' moves. Pick one to forget.' };
        const forgotten = (M.normalize(P).moves || []).find(x => x.id === mon.moves[slot]) || null;
        mon.moves[slot] = mv.id;
        mon.pp[mv.id] = Math.max(1, num(mv.pp, 10));
        /* a single-use machine is used up; a reusable one stays in the bag */
        if (!tm.reusable) delete run.tms[tm.id];
        return { ok: true, tm: tm, mv: mv, mon: mon, slot: slot, forgotten: forgotten, used: !tm.reusable };
    };

    /* ---------------- studio preflight ---------------- */
    TM.verify = function (P) {
        const m = M.normalize(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        const tms = TM.cfg(P), moves = m.moves || [], towns = m.towns || [], routes = m.routes || [], trainers = m.trainers || [];
        const ids = new Set(tms.map(t => t.id));
        const badMove = tms.filter(t => !moves.some(mv => mv.id === (t.move | 0)));
        const badSource = tms.filter(t => ['gym', 'route', 'shop'].indexOf(t.source) < 0);
        const badWhere = tms.filter(t => {
            if (t.source === 'gym') return !trainers.some(tr => tr.id === t.where);
            if (t.source === 'route') return !routes.some(r => r.id === t.where);
            return !towns.some(x => x.id === t.where);
        });
        const noPrice = tms.filter(t => t.source === 'shop' && num(t.price, 0) <= 0);
        const leaders = trainers.filter(t => /^(Leader|Champion)\b/i.test(t.name || ''));
        const bareLeaders = leaders.filter(tr => !tms.some(t => t.source === 'gym' && t.where === tr.id));
        add('count', 'Technical machines', tms.length ? 'pass' : 'fail', tms.length + ' machines: ' + tms.filter(t => t.source === 'gym').length + ' from gyms, ' +
            tms.filter(t => t.source === 'route').length + ' on roads, ' + tms.filter(t => t.source === 'shop').length + ' in shops.');
        add('unique', 'Every machine has its own number', ids.size === tms.length ? 'pass' : 'fail',
            ids.size === tms.length ? 'All ' + tms.length + ' numbers are unique.' : (tms.length - ids.size) + ' duplicate TM numbers.');
        add('move', 'Every machine teaches a real move', badMove.length ? 'fail' : 'pass',
            badMove.length ? badMove.map(t => t.name + ' -> move ' + t.move).join(', ') : 'All point at moves in this project.');
        add('source', 'Every machine has a way to be obtained', badSource.length ? 'fail' : 'pass',
            badSource.length ? badSource.map(t => t.name + ' (' + t.source + ')').join(', ') : 'Each is from a gym, a road or a shop.');
        add('where', 'Every machine names a real place', badWhere.length ? 'fail' : 'pass',
            badWhere.length ? badWhere.map(t => t.name + ' -> ' + t.where).join(', ') : 'Gyms, roads and shops all exist.');
        add('price', 'Shop machines have a price', noPrice.length ? 'fail' : 'pass',
            noPrice.length ? noPrice.map(t => t.name).join(', ') : 'Everything on a shelf costs something.');
        add('leaders', 'Every leader hands out a machine', bareLeaders.length ? 'warn' : 'pass',
            bareLeaders.length ? bareLeaders.map(t => t.name).join(', ') + ' give nothing.' : 'All ' + leaders.length + ' gyms and the Champion give a TM.');
        return { ok: !out.some(c => c.status === 'fail'), checks: out };
    };

    root.NRMonTM = TM;
    if (isNode) module.exports = TM;
})(typeof window !== 'undefined' ? window : globalThis);
