/* Hollow Chorus - romance.
 *
 * The game has no gym-leader announcement for this: once the player has beaten the configured number of
 * gyms (two by default), every NPC of the opposite gender quietly gains a relationship meter. Talking,
 * giving a gift and winning battles fill it; at the top of the meter the player can ask that NPC to be their
 * girlfriend or boyfriend. A partner then talks about their own life and hands out tips and encouragement
 * for the rest of the run.
 *
 * All of it is project data (`P.mon.romance`, each trainer's gender and lines) and every number is on screen
 * in the Romance tab. The run keeps what has happened: run.love = { gyms, meters, partner, asked }.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && module.exports;
    const M = isNode ? require('./nrmon.js') : root.NRMon;

    const R = {};
    const num = (v, d) => (typeof v === 'number' && isFinite(v) ? v : d);
    R.GENDERS = [['f', 'Girl'], ['m', 'Boy']];
    R.WORDS = { f: 'girl', m: 'boy' };

    R.cfg = function (P) { return M.normalize(P).romance; };
    R.playerGender = function (P) { return M.normalize(P).gender || 'f'; };
    R.genderOf = tr => (tr && tr.gender) || '';
    R.word = g => R.WORDS[g] || '';
    R.romanceWord = function (P, tr) {
        /* what the player would call them: a girl NPC is a girlfriend, a boy NPC a boyfriend */
        const g = R.genderOf(tr);
        return g === 'f' ? 'girlfriend' : g === 'm' ? 'boyfriend' : 'partner';
    };
    R.trainer = function (P, id) { return (M.normalize(P).trainers || []).find(t => t.id === (id | 0)) || null; };
    R.town = function (P, id) {
        const m = M.normalize(P), tr = R.trainer(P, id);
        if (!tr) return null;
        return (m.towns || []).find(t => t.leader === tr.id) || null;
    };
    R.isLeader = tr => !!(tr && /^(Leader|Champion)\b/i.test(tr.name || ''));
    R.opposite = function (P, tr) {
        if (!tr || !tr.gender) return false;
        return tr.gender !== R.playerGender(P);
    };
    /* who can be romanced at all: the opposite gender by default, or anyone if that rule is turned off */
    R.eligible = function (P, tr) {
        if (!tr || !tr.gender) return false;
        return R.cfg(P).onlyOpposite ? R.opposite(P, tr) : true;
    };

    /* ---------------- the run's side of it ---------------- */
    R.ensure = function (run) {
        if (!run) return null;
        if (!run.love || typeof run.love !== 'object') run.love = {};
        const L = run.love;
        for (const k of ['gyms', 'meters', 'asked']) if (!L[k] || typeof L[k] !== 'object') L[k] = {};
        if (L.partner == null) L.partner = 0;
        if (L.met == null) L.met = false;
        return L;
    };
    R.gyms = function (P, run) { return Object.keys(R.ensure(run).gyms).length; };
    R.unlocked = function (P, run) { return R.gyms(P, run) >= Math.max(0, num(R.cfg(P).unlockGyms, 2)); };
    R.crestsLeft = function (P, run) { return Math.max(0, num(R.cfg(P).unlockGyms, 2) - R.gyms(P, run)); };
    /* a gym win is what opens the whole layer; nothing announces it, it simply starts */
    R.recordWin = function (P, run, trainerId) {
        const tr = R.trainer(P, trainerId);
        if (!run || !R.isLeader(tr)) return { ok: false, reason: 'That was not a gym battle.' };
        const L = R.ensure(run), was = R.unlocked(P, run);
        L.gyms[tr.id] = 1;
        const now = R.unlocked(P, run);
        if (now && !was) {
            L.met = true;
            if (Array.isArray(run.log)) run.log.push('People have started looking at you differently. Nobody says why.');
        }
        return { ok: true, tr: tr, gyms: R.gyms(P, run), unlocked: now, newly: now && !was };
    };
    R.meter = function (P, run, id) {
        const L = R.ensure(run);
        return Math.max(0, Math.min(num(R.cfg(P).max, 100), num(L.meters[id | 0], 0)));
    };
    R.add = function (P, run, id, amount, why) {
        const tr = R.trainer(P, id), c = R.cfg(P);
        if (!tr) return { ok: false, reason: 'No such person.' };
        if (!R.unlocked(P, run)) return { ok: false, reason: 'Not yet: ' + R.crestsLeft(P, run) + ' more crest' + (R.crestsLeft(P, run) === 1 ? '' : 's') + ' first.' };
        if (!R.eligible(P, tr)) return { ok: false, reason: tr.name + ' is not someone you can get to know that way.' };
        const L = R.ensure(run), before = R.meter(P, run, tr.id);
        const after = Math.max(0, Math.min(num(c.max, 100), before + num(amount, 0)));
        L.meters[tr.id] = after;
        const gained = after - before;
        if (gained && Array.isArray(run.log)) run.log.push(tr.name + (why === 'gift' ? ' accepts the gift.' : why === 'battle' ? ' was watching your battle.' : ' talks with you for a while.') + ' (' + after + '/' + num(c.max, 100) + ')');
        return { ok: true, tr: tr, meter: after, gained: gained, full: after >= num(c.askAt, 100) };
    };
    R.talk = function (P, run, id) {
        const c = R.cfg(P);
        return R.add(P, run, id, num(c.talkGain, 6), 'talk');
    };
    R.gift = function (P, run, id) {
        const c = R.cfg(P), tr = R.trainer(P, id);
        if (!tr) return { ok: false, reason: 'No such person.' };
        const cost = Math.max(0, num(c.giftCost, 0));
        if (num(run.money, 0) < cost) return { ok: false, reason: 'A gift costs ' + cost + ' gold.' };
        const before = R.meter(P, run, tr.id);
        const got = R.add(P, run, id, num(c.giftGain, 15), 'gift');
        if (!got.ok) return got;
        if (got.meter > before) run.money = num(run.money, 0) - cost;
        return Object.assign(got, { price: cost });
    };
    R.meterOfPartner = function (P, run) { return R.meter(P, run, R.partnerId(run)); };
    R.partnerId = function (run) { return R.ensure(run).partner | 0; };
    R.partner = function (P, run) { return R.trainer(P, R.partnerId(run)); };
    R.canAsk = function (P, run, id) {
        const tr = R.trainer(P, id), c = R.cfg(P);
        if (!tr) return { ok: false, reason: 'No such person.' };
        if (!R.unlocked(P, run)) return { ok: false, reason: 'Beat ' + num(c.unlockGyms, 2) + ' gyms first.' };
        if (R.partnerId(run)) {
            const with_ = R.partner(P, run);
            return { ok: false, reason: 'You are already with ' + (with_ ? with_.name : 'someone') + '.' };
        }
        if (!R.eligible(P, tr)) return { ok: false, reason: tr.name + ' is not someone you can ask.' };
        if (R.meter(P, run, tr.id) < num(c.askAt, 100)) return { ok: false, reason: 'The meter is not full yet.' };
        return { ok: true, tr: tr };
    };
    R.ask = function (P, run, id) {
        const c = R.canAsk(P, run, id);
        if (!c.ok) return c;
        const L = R.ensure(run), tr = c.tr;
        L.partner = tr.id;
        L.asked[tr.id] = 1;
        if (Array.isArray(run.log)) run.log.push('You ask ' + tr.name + ' to be your ' + R.romanceWord(P, tr) + '. ' + tr.name + ' says yes.');
        return { ok: true, tr: tr, girlfriend: tr.gender === 'f', boyfriend: tr.gender === 'm' };
    };
    R.line = function (P, run, kind) {
        const tr = R.partner(P, run);
        return tr ? (tr[kind] || '') : '';
    };
    R.tip = function (P, run) { return R.line(P, run, 'tip'); };
    R.cheer = function (P, run) { return R.line(P, run, 'cheer'); };
    R.story = function (P, run) { return R.line(P, run, 'dating'); };
    /* everyone the player could get to know, with how far along each one is */
    R.candidates = function (P, run) {
        return (M.normalize(P).trainers || []).filter(tr => R.eligible(P, tr)).map(tr => ({
            tr: tr, meter: R.meter(P, run, tr.id), max: num(R.cfg(P).max, 100),
            canAsk: R.canAsk(P, run, tr.id).ok, town: R.town(P, tr.id)
        }));
    };

    /* ---------------- studio preflight ---------------- */
    R.verify = function (P) {
        const m = M.normalize(P), c = R.cfg(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        const trainers = m.trainers || [];
        const noGender = trainers.filter(t => !t.gender);
        const noLines = trainers.filter(t => !t.dating || !t.tip || !t.cheer || t.dating.length < 20 || t.tip.length < 15 || t.cheer.length < 10);
        add('gender', 'Every NPC has a gender', noGender.length ? 'fail' : 'pass',
            noGender.length ? noGender.map(t => t.name).join(', ') + ' have none.' : trainers.length + ' NPCs: ' + trainers.filter(t => t.gender === 'f').length + ' girls, ' + trainers.filter(t => t.gender === 'm').length + ' boys.');
        add('lines', 'Every NPC has something to say once you are together', noLines.length ? 'fail' : 'pass',
            noLines.length ? noLines.map(t => t.name).join(', ') + ' are missing a line.' : 'All ' + trainers.length + ' have a life line, a tip and some encouragement.');
        add('leaders', 'Gym leaders are recognised for the unlock', trainers.filter(R.isLeader).length >= 8 ? 'pass' : 'fail',
            trainers.filter(R.isLeader).length + ' gym leaders and Champions found by name.');
        add('unlock', 'The meter opens after some gyms', num(c.unlockGyms, 0) >= 1 ? 'pass' : 'fail',
            'Opens after ' + num(c.unlockGyms, 0) + ' gym win' + (num(c.unlockGyms, 0) === 1 ? '' : 's') + ', and the game never announces it.');
        add('numbers', 'The meter numbers make sense', num(c.max, 0) > 0 && num(c.askAt, 0) > 0 && num(c.askAt, 0) <= num(c.max, 0) ? 'pass' : 'fail',
            'Meter fills to ' + num(c.max, 0) + '; asking is possible at ' + num(c.askAt, 0) + '; talk +' + num(c.talkGain, 0) + ', battle +' + num(c.battleGain, 0) + ', gift +' + num(c.giftGain, 0) + ' for ' + num(c.giftCost, 0) + ' gold.');
        const oppositeGirl = trainers.filter(t => t.gender === 'm').length;
        const oppositeBoy = trainers.filter(t => t.gender === 'f').length;
        add('both', 'There is someone for either player', oppositeGirl > 0 && oppositeBoy > 0 ? 'pass' : 'warn',
            'A girl player has ' + oppositeGirl + ' boys to meet, a boy player has ' + oppositeBoy + ' girls.');
        return { ok: !out.some(x => x.status === 'fail'), checks: out };
    };

    root.NRMonRomance = R;
    if (isNode) module.exports = R;
})(typeof window !== 'undefined' ? window : globalThis);
