/* nrmon_care.js - the raising layer of the monster-collection RPG ("Hollow Chorus").
 *
 * Three series shaped this genre and each one's defining system is here:
 *   - Pokemon: the battle maths are the cartridge engine's own - one type wheel, the same damage
 *     formula, the same catch odds and the same experience/evolution rules as mon.c, so a fight in
 *     the studio plays out the way the ROM does.
 *   - Monster Rancher: a week at a time. Drills raise one stat (heavy drills also cost another),
 *     fatigue and stress build up, and a monster's life shortens when fatigue + stress x2 passes the
 *     safe line. Loyalty, training style (Doting..Spartan) and combining two monsters into a child
 *     all work the way the ranch games do.
 *   - Robopon: one part per monster (flat stats plus RAM slots), software installed into those slots
 *     as extra moves, and two batteries sparked together to make a new species.
 *
 * Everything it reads is plain data in P.mon.care, so every number is editable in the studio's Care
 * tab. The stere is the same model the console ports follow; the ports carry the collection and
 * battle game, the studio plays the raising game.
 *
 *   const run = NRMonCare.newRun(P, 7);
 *   NRMonCare.train(P, run, 0, 1);            // drill id 1 on party slot 0
 *   NRMonCare.encounter(P, run, 0, {species: 10, level: 5}, {ballId: 1});
 *   NRMonCare.tournament(P, run, 0);
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const D = isNode ? require('./nrmon_data.js') : root.NRMonData;
    const M = isNode ? require('./nrmon.js') : root.NRMon;
    const C = {};
    C.STATS = ['hp', 'atk', 'def', 'spd'];
    C.STAT_NAMES = { hp: 'HP', atk: 'Attack', def: 'Defence', spd: 'Speed' };
    /* the seven training styles: gains, fatigue and loyalty change together (Monster Rancher) */
    C.STYLE_GAIN = [0.7, 0.8, 0.9, 1, 1.15, 1.3, 1.45];
    C.STYLE_FATIGUE = [0.6, 0.75, 0.85, 1, 1.15, 1.3, 1.5];
    C.STYLE_LOYALTY = [4, 3, 2, 0, -1, -2, -4];
    /* used only when a project has no care block at all */
    C.RULES = {
        fatigueMax: 100, stressMax: 100, lifeStart: 150, lifeLossAt: 70, lifeLossPer: 35, stressWeight: 2,
        weekFatigue: 5, weekStress: 2, restFatigue: 35, restStress: 18, feedStress: 12,
        loyaltyStart: 50, loyaltyWin: 3, loyaltyLose: 2, combineInherit: 0.55, combineKeep: 0.75,
        sparkLevel: 5, tournamentFee: 30
    };
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const num = (v, d) => { const n = +v; return Number.isFinite(n) ? n : d; };
    const rnd = run => (run.seed = (run.seed * 1664525 + 1013904223) >>> 0) / 4294967296;

    /* ------------------------------------------------------------------ data access */
    C.cfg = function (P) {
        const base = M.careDefaults();
        const c = (P && P.mon && P.mon.care) || {};
        const pick = (k, fallback) => (Array.isArray(c[k]) && c[k].length ? c[k] : fallback);
        return {
            style: clamp(num(c.style, base.style) | 0, 0, 6),
            styles: Array.isArray(c.styles) && c.styles.length ? c.styles : base.styles,
            fallbackSpecies: num(c.fallbackSpecies, base.fallbackSpecies) | 0,
            rules: Object.assign({}, base.rules, c.rules && typeof c.rules === 'object' ? c.rules : {}),
            drills: pick('drills', base.drills), parts: pick('parts', base.parts), sparks: pick('sparks', base.sparks),
            combines: pick('combines', base.combines), ranks: pick('ranks', base.ranks), batteries: pick('batteries', base.batteries)
        };
    };
    C.monsters = P => M.normalize(P).monsters;
    C.species = function (P, id) {
        const list = C.monsters(P);
        return list.find(m => m.id === id) || list[0];
    };
    C.name = (P, id) => (C.species(P, id).name || 'Monster');
    C.moveList = P => M.normalize(P).moves;
    C.move = (P, id) => C.moveList(P).find(m => m.id === id) || { id: id, name: 'Move', type: 0, power: 0 };
    C.part = (P, id) => C.cfg(P).parts.find(p => p.id === id) || null;
    C.battery = (P, id) => C.cfg(P).batteries.find(b => b.id === id) || null;

    /* the engine's own stat lines (mon.c: statHp / statAtk), so a studio fight matches the ROM */
    C.statHp = (base, lv) => clamp(Math.floor(base * 2 * lv / 100) + lv + 10, 1, 255);
    C.statOther = (base, lv) => clamp(Math.floor(base * 2 * lv / 100) + 5, 1, 255);

    C.newMon = function (P, speciesId, level, over) {
        const sp = C.species(P, speciesId), rules = C.cfg(P).rules;
        const mon = Object.assign({
            species: sp.id, level: clamp(level | 0 || 1, 1, 100), exp: 0, bonus: { hp: 0, atk: 0, def: 0, spd: 0 },
            hp: 0, maxhp: 0, atk: 0, def: 0, spd: 0, fatigue: 0, stress: 0, loyalty: rules.loyaltyStart,
            life: rules.lifeStart, part: 0, software: [], retired: false
        }, over || {});
        C.recalc(P, mon);
        mon.hp = mon.maxhp;
        return mon;
    };
    C.recalc = function (P, mon) {
        const sp = C.species(P, mon.species), part = C.part(P, mon.part);
        const b = mon.bonus || (mon.bonus = { hp: 0, atk: 0, def: 0, spd: 0 });
        mon.maxhp = C.statHp(sp.hp, mon.level) + (b.hp | 0);
        mon.atk = C.statOther(sp.atk, mon.level) + (b.atk | 0) + (part ? part.atk | 0 : 0);
        mon.def = C.statOther(sp.def, mon.level) + (b.def | 0) + (part ? part.def | 0 : 0);
        mon.spd = C.statOther(sp.spd, mon.level) + (b.spd | 0) + (part ? part.spd | 0 : 0);
        mon.maxhp = clamp(mon.maxhp, 1, 255); mon.atk = clamp(mon.atk, 1, 255);
        mon.def = clamp(mon.def, 1, 255); mon.spd = clamp(mon.spd, 1, 255);
        if (mon.hp == null || mon.hp > mon.maxhp) mon.hp = mon.maxhp;
        return mon;
    };
    /* the three moves the engine gives a species, plus any software the part can hold */
    C.movesFor = function (P, mon) {
        const sp = C.species(P, mon.species);
        const base = M.movesFor(sp, C.moveList(P)) || [];
        return base.concat(mon.software || []).filter((v, i, a) => v && a.indexOf(v) === i).slice(0, 6);
    };
    C.lifeIndex = function (P, mon) {
        const rules = C.cfg(P).rules;
        return Math.max(0, mon.fatigue | 0) + Math.max(0, mon.stress | 0) * rules.stressWeight;
    };
    C.condition = function (P, mon) {
        const rules = C.cfg(P).rules, li = C.lifeIndex(P, mon);
        if (mon.life <= 0) return 'Retired';
        if (li >= rules.lifeLossAt + rules.lifeLossPer * 2) return 'Strained';
        if (li >= rules.lifeLossAt + rules.lifeLossPer) return 'Tired';
        if (li >= rules.lifeLossAt) return 'Weary';
        if (mon.fatigue >= rules.fatigueMax * .6) return 'Winded';
        return 'Fresh';
    };
    C.say = function (run, text) {
        run.log.push(String(text));
        if (run.log.length > 60) run.log.shift();
        return text;
    };

    /* ------------------------------------------------------------------ a new run */
    C.newRun = function (P, seed) {
        const mon = M.normalize(P), cfg = C.cfg(P);
        const run = {
            seed: (seed >>> 0) || 7, week: 1, money: num(mon.money, 500), rank: 0, wins: 0, losses: 0,
            party: [], box: [], retired: [], battery: {}, parts: {}, items: {}, software: [], tms: {},
            /* who the player has got to know, and who they are with (the romance layer) */
            love: { gyms: {}, meters: {}, partner: 0, asked: {}, met: false },
            log: [], over: false,
            /* the bestiary notebook is saved with the project, not with this run: a new run keeps every mark */
            dex: M.dexStore(P)
        };
        for (const b of cfg.batteries) run.battery[b.id] = 2;
        for (const p of cfg.parts.slice(0, 2)) run.parts[p.id] = 1;
        const ball = (mon.items || []).find(i => i.kind === 0);
        if (ball) run.items[ball.id] = 5;
        run.party.push(C.newMon(P, mon.monsters[0].id, 5));
        C.say(run, (mon.player || 'You') + ' signs the ranch ledger: one ' + C.name(P, run.party[0].species) + ', two batteries, a first crest to win.');
        return run;
    };

    /* ------------------------------------------------------------------ training (Monster Rancher) */
    C.week = function (P, run, mon) {
        const rules = C.cfg(P).rules;
        mon.life -= 1;
        const li = C.lifeIndex(P, mon);
        if (li >= rules.lifeLossAt) mon.life -= 1 + Math.floor((li - rules.lifeLossAt) / Math.max(1, rules.lifeLossPer));
        mon.fatigue = Math.max(0, mon.fatigue - rules.weekFatigue);
        mon.stress = Math.max(0, mon.stress - rules.weekStress);
        run.week += 1;
        if (mon.life <= 0 && !mon.retired) C.retire(P, run, mon);
        return run;
    };
    C.retire = function (P, run, mon) {
        mon.retired = true;
        const at = run.party.indexOf(mon);
        if (at >= 0) run.party.splice(at, 1);
        run.retired.push(mon);
        C.say(run, C.name(P, mon.species) + ' has lived its whole life. It is remembered in the dex and the ledger.');
        if (!run.party.length) { run.over = true; C.say(run, 'The ranch is empty. Spark a battery pair or start a new run.'); }
    };
    C.train = function (P, run, idx, drillId) {
        const mon = run.party[idx], cfg = C.cfg(P), rules = cfg.rules, drill = cfg.drills.find(d => d.id === drillId);
        if (!mon) return { ok: false, msgs: ['No monster in that slot.'] };
        if (!drill) return { ok: false, msgs: ['That drill is not in this project.'] };
        const msgs = [];
        if (mon.fatigue + num(drill.fatigue, 0) > rules.fatigueMax && rnd(run) < .7) {
            mon.stress = clamp(mon.stress + Math.round(num(drill.stress, 0) / 2), 0, rules.stressMax);
            C.say(run, C.name(P, mon.species) + ' is too tired to train (fatigue ' + mon.fatigue + '). Rest first.');
            C.week(P, run, mon);
            return { ok: false, tired: true, msgs: run.log.slice(-1) };
        }
        const li = C.lifeIndex(P, mon), roll = rnd(run);
        let result = 'success', mul = 1;
        if (mon.loyalty < 25 && roll < .25) { result = 'slacking'; mul = 0; }
        else if (li >= rules.lifeLossAt && roll < .3) { result = 'failure'; mul = .25; }
        else if (roll > .88) { result = 'great'; mul = 1.5; }
        const gain = Math.max(0, Math.round(num(drill.gain, 0) * (C.STYLE_GAIN[cfg.style] || 1) * mul));
        if (gain) mon.bonus[drill.stat] = (mon.bonus[drill.stat] | 0) + gain;
        if (drill.drop && drill.dropAmt) mon.bonus[drill.drop] = Math.max(0, (mon.bonus[drill.drop] | 0) - (num(drill.dropAmt, 0) | 0));
        mon.fatigue = clamp(mon.fatigue + Math.round(num(drill.fatigue, 0) * (C.STYLE_FATIGUE[cfg.style] || 1)), 0, rules.fatigueMax);
        mon.stress = clamp(mon.stress + num(drill.stress, 0), 0, rules.stressMax);
        mon.loyalty = clamp(mon.loyalty + (C.STYLE_LOYALTY[cfg.style] || 0) + (result === 'great' ? 1 : 0), 0, 100);
        C.recalc(P, mon);
        msgs.push(C.name(P, mon.species) + ' runs ' + drill.name + ': ' + result + (gain ? ' (+' + gain + ' ' + (C.STAT_NAMES[drill.stat] || drill.stat) + ')' : '') + '.');
        if (drill.drop && drill.dropAmt) msgs.push((C.STAT_NAMES[drill.drop] || drill.drop) + ' slipped by ' + drill.dropAmt + '.');
        C.say(run, msgs[0]);
        C.week(P, run, mon);
        if (mon.retired) msgs.push(C.name(P, mon.species) + ' has retired.');
        return { ok: true, result: result, gain: gain, mon: mon, msgs: msgs };
    };
    C.rest = function (P, run, idx) {
        const mon = run.party[idx], rules = C.cfg(P).rules;
        if (!mon) return { ok: false, msgs: ['No monster in that slot.'] };
        mon.fatigue = Math.max(0, mon.fatigue - rules.restFatigue);
        mon.stress = Math.max(0, mon.stress - rules.restStress);
        mon.loyalty = clamp(mon.loyalty + 2, 0, 100);
        mon.hp = mon.maxhp;
        C.say(run, C.name(P, mon.species) + ' rests all week. The ranch is quiet.');
        C.week(P, run, mon);
        return { ok: true, mon: mon };
    };
    C.feed = function (P, run, idx, itemId) {
        const mon = run.party[idx], rules = C.cfg(P).rules;
        const items = M.normalize(P).items || [], item = items.find(i => i.id === itemId);
        if (!mon) return { ok: false, msgs: ['No monster in that slot.'] };
        if (!item) return { ok: false, msgs: ['No such item.'] };
        if (!run.items[itemId]) return { ok: false, msgs: ['None of those in the bag.'] };
        run.items[itemId] -= 1;
        if (item.kind === 1 || item.kind === 3) mon.hp = clamp(mon.hp + (item.effect | 0), 1, mon.maxhp);
        mon.stress = Math.max(0, mon.stress - rules.feedStress);
        mon.loyalty = clamp(mon.loyalty + 1, 0, 100);
        C.say(run, C.name(P, mon.species) + ' eats ' + item.name + '. Stress falls to ' + mon.stress + '.');
        return { ok: true, mon: mon };
    };
    C.heal = function (P, mon) { mon.hp = mon.maxhp; return mon; };
    C.healAll = function (P, run) { for (const m of run.party) m.hp = m.maxhp; return run; };

    /* ------------------------------------------------------------------ parts and software (Robopon) */
    C.equip = function (P, run, idx, partId) {
        const mon = run.party[idx], cfg = C.cfg(P), part = cfg.parts.find(p => p.id === partId);
        if (!mon) return { ok: false, msgs: ['No monster in that slot.'] };
        if (!part) return { ok: false, msgs: ['No such part.'] };
        if (!run.parts[partId]) return { ok: false, msgs: ['That part is not in the workshop.'] };
        if (mon.part) run.parts[mon.part] = (run.parts[mon.part] || 0) + 1;
        run.parts[partId] -= 1;
        mon.part = partId;
        mon.software = (mon.software || []).slice(0, Math.max(0, part.slots | 0));
        C.recalc(P, mon);
        C.say(run, C.name(P, mon.species) + ' wears ' + part.name + ' (+' + part.atk + ' atk, +' + part.def + ' def, +' + part.spd + ' spd, ' + part.slots + ' software slots).');
        return { ok: true, mon: mon };
    };
    C.install = function (P, run, idx, moveId) {
        const mon = run.party[idx], part = C.part(P, mon && mon.part);
        if (!mon) return { ok: false, msgs: ['No monster in that slot.'] };
        if (!part) return { ok: false, msgs: ['Equip a part first: software goes into the part.'], };
        if (!C.move(P, moveId) || !C.moveList(P).some(m => m.id === moveId)) return { ok: false, msgs: ['No such software.'] };
        mon.software = mon.software || [];
        if (mon.software.includes(moveId)) return { ok: false, msgs: ['That software is already installed.'] };
        if (mon.software.length >= (part.slots | 0)) return { ok: false, msgs: [part.name + ' holds ' + part.slots + ' programs; remove one first.'] };
        mon.software.push(moveId);
        C.say(run, C.move(P, moveId).name + ' installed into the ' + part.name + '.');
        return { ok: true, mon: mon };
    };
    C.removeSoftware = function (P, run, idx, moveId) {
        const mon = run.party[idx];
        if (!mon) return { ok: false, msgs: ['No monster in that slot.'] };
        mon.software = (mon.software || []).filter(id => id !== moveId);
        return { ok: true, mon: mon };
    };

    /* ------------------------------------------------------------------ sparking (Robopon 2) */
    C.spark = function (P, run, a, b) {
        const cfg = C.cfg(P), ra = C.battery(P, a), rb = C.battery(P, b);
        if (!ra || !rb) return { ok: false, msgs: ['No such battery.'] };
        if (!run.battery[a] || !run.battery[b]) return { ok: false, msgs: ['Not enough of those batteries.'] };
        if (a === b && run.battery[a] < 2) return { ok: false, msgs: ['Two of that battery are needed.'] };
        run.battery[a] -= 1; run.battery[b] -= 1;
        const hit = cfg.sparks.find(s => (s.a === a && s.b === b) || (s.a === b && s.b === a));
        const species = hit ? hit.species : cfg.fallbackSpecies;
        const mon = C.newMon(P, species, cfg.rules.sparkLevel);
        const dud = !hit;
        (run.party.length < 6 ? run.party : run.box).push(mon);
        run.dex.seen[species] = 1;
        C.say(run, ra.name + ' + ' + rb.name + ' spark: ' + C.name(P, species) + ' wakes at level ' + mon.level + (dud ? ' (an incompatible pair: a dud).' : '.'));
        return { ok: true, mon: mon, dud: dud, species: species };
    };

    /* ------------------------------------------------------------------ combining (both series) */
    C.combine = function (P, run, i, j) {
        const cfg = C.cfg(P), a = run.party[i], b = run.party[j];
        if (!a || !b || i === j) return { ok: false, msgs: ['Pick two different monsters from the party.'] };
        const hit = cfg.combines.find(c => (c.a === a.species && c.b === b.species) || (c.a === b.species && c.b === a.species));
        const species = hit ? hit.species : a.species;
        const level = clamp(Math.round(Math.max(a.level, b.level) * num(cfg.rules.combineKeep, .75)), 1, 100);
        const bonus = {};
        for (const k of C.STATS) bonus[k] = Math.round(Math.max(a.bonus[k] | 0, b.bonus[k] | 0) * num(cfg.rules.combineInherit, .55));
        const mon = C.newMon(P, species, level, {
            bonus: bonus,
            loyalty: Math.round((a.loyalty + b.loyalty) / 2),
            software: (a.software || []).concat(b.software || []).filter((v, x, arr) => v && arr.indexOf(v) === x).slice(0, 3)
        });
        run.party = run.party.filter(m => m !== a && m !== b);
        (run.party.length < 6 ? run.party : run.box).push(mon);
        run.dex.seen[species] = 1;
        C.say(run, C.name(P, a.species) + ' and ' + C.name(P, b.species) + ' combine into ' + C.name(P, species) + ' (lv ' + mon.level + ', +' + C.STATS.map(k => bonus[k]).join('/') + ' inherited).');
        C.week(P, run, mon);
        return { ok: true, mon: mon, msgs: run.log.slice(-1) };
    };

    /* ------------------------------------------------------------------ battle (Pokemon maths) */
    C.typeMul = function (P, atkType, defSpecies) {
        if (!atkType || !defSpecies) return 10;
        const A = D.TYPES[atkType] || {}, d = defSpecies.t1 | 0;
        if (!A.beats && !A.weak) return 10;
        if (atkType === d) return 6;
        if (A.beats === d) return 16;
        if (A.weak === d) return 7;
        return 10;
    };
    C.stage = stage => [0.66, 0.75, 0.9, 1, 1.1, 1.25, 1.5][clamp((stage | 0) + 3, 0, 6)];
    C.damage = function (P, mv, level, atk, def, defSpecies, run) {
        if (!mv || !mv.power) return { dmg: 0, crit: false, eff: 10 };
        let dmg = Math.floor((Math.floor(2 * level / 5) + 2) * mv.power * atk / Math.max(1, def) / 50 + 2);
        const eff = C.typeMul(P, mv.type, defSpecies);
        dmg = Math.floor(dmg * eff / 10);
        const crit = rnd(run) < (0.08 + (mv.effect === 6 ? 0.08 : 0));
        if (crit) dmg = Math.floor(dmg * 1.5);
        dmg = Math.floor(dmg * (0.85 + rnd(run) * 0.16));
        return { dmg: Math.max(1, dmg), crit: crit, eff: eff };
    };
    C.attack = function (P, run, atk, def, log, bs, mine) {
        const ids = C.movesFor(P, atk), pool = ids.map(id => C.move(P, id)).filter(m => m.id);
        if (!pool.length) { log.push(C.name(P, atk.species) + ' has no move to use.'); return; }
        const mv = mine ? pool.reduce((x, y) => (y.power || 0) > (x.power || 0) ? y : x, pool[0])
            : pool[Math.floor(rnd(run) * pool.length)];
        const sideA = mine ? bs.a : bs.b, sideB = mine ? bs.b : bs.a;
        const tag = (mine ? '' : 'Wild ') + C.name(P, atk.species);
        if (mv.effect === 3) {
            const heal = Math.floor(atk.maxhp * ((mv.amount || 50) / 100));
            atk.hp = Math.min(atk.maxhp, atk.hp + heal);
            log.push(tag + ' uses ' + mv.name + ' and recovers ' + heal + ' HP.');
            return;
        }
        if ([8, 9, 10].includes(mv.effect)) {
            const k = mv.effect === 8 ? 'def' : mv.effect === 9 ? 'atk' : 'spd';
            sideA[k] = clamp(sideA[k] + 1, -3, 3);
            log.push(tag + ' uses ' + mv.name + '; ' + k.toUpperCase() + ' rises.');
            return;
        }
        const atkStat = Math.round(atk.atk * C.stage(sideA.atk)) + (mv.effect === 9 ? 0 : 0);
        const defStat = Math.round(def.def * C.stage(sideB.def));
        const r = C.damage(P, mv, atk.level, atkStat, defStat, C.species(P, def.species), run);
        if (!r.dmg) { log.push(tag + ' uses ' + mv.name + ' but misses.'); return; }
        if (mv.effect === 5) r.dmg = Math.floor(r.dmg * 1.5);
        def.hp = Math.max(0, def.hp - r.dmg);
        if (mv.effect === 4) atk.hp = Math.min(atk.maxhp, atk.hp + Math.floor(r.dmg / 2));
        if ([1, 2].includes(mv.effect)) { sideB[mv.effect === 1 ? 'atk' : 'def'] = clamp(sideB[mv.effect === 1 ? 'atk' : 'def'] - 1, -3, 3); }
        if (mv.effect === 11) sideB.spd = clamp(sideB.spd - 1, -3, 3);
        if (mv.effect === 7 && rnd(run) < .5) { if (mine) bs.bPoison = 1; else bs.aPoison = 1; }
        log.push(tag + ' uses ' + mv.name + ': ' + r.dmg + ' damage' + (r.crit ? ' (critical)' : '') + (r.eff === 16 ? ' (super effective)' : r.eff === 7 ? ' (not very effective)' : '') + '.');
    };
    C.ball = function (P, run, foe, itemId) {
        const items = M.normalize(P).items || [], item = items.find(i => i.id === itemId);
        if (!item) return { ok: false, got: false, msgs: ['No such ball.'] };
        if (!run.items[itemId]) return { ok: false, got: false, msgs: ['No ' + item.name + ' left in the bag.'] };
        run.items[itemId] -= 1;
        let chance = Math.floor((item.effect | 0) * (C.species(P, foe.species).catch | 0) / 100);
        chance = Math.floor(chance * (3 * foe.maxhp - 2 * foe.hp) / (3 * foe.maxhp));
        const got = Math.floor(rnd(run) * 255) < chance;
        return { ok: true, got: got, chance: chance, msgs: [got ? ('Gotcha! ' + C.name(P, foe.species) + ' was caught.') : ('It broke free! ' + item.name + ' spent.')] };
    };
    C.gainExp = function (P, run, mon, amount, log) {
        mon.exp += Math.max(0, amount | 0);
        let leveled = 0;
        while (mon.exp >= mon.level * 24 && mon.level < 100) {
            mon.exp -= mon.level * 24;
            mon.level += 1;
            leveled += 1;
            const sp = C.species(P, mon.species);
            if (sp.evoTo && sp.evoLv && mon.level >= sp.evoLv && C.monsters(P).some(m => m.id === sp.evoTo)) {
                const was = sp.name;
                mon.species = sp.evoTo;
                run.dex.seen[sp.evoTo] = 1;
                run.dex.caught[sp.evoTo] = 1;
                log.push(was + ' evolves into ' + C.name(P, mon.species) + '!');
            }
            log.push(C.name(P, mon.species) + ' reaches level ' + mon.level + '.');
        }
        C.recalc(P, mon);
        return { leveled: leveled, exp: mon.exp };
    };
    /* one wild (or trainer single) battle; opts: {ballId, catchBelow, trainer, money, exp} */
    C.encounter = function (P, run, idx, foe, opts) {
        const o = opts || {}, mon = run.party[idx];
        if (!mon) return { ok: false, win: false, msgs: ['No monster in that slot.'] };
        if (mon.hp <= 0) return { ok: false, win: false, faint: true, msgs: [C.name(P, mon.species) + ' has fainted. Rest or feed it first.'] };
        const f = C.newMon(P, foe.species, foe.level);
        run.dex.seen[f.species] = 1;
        const log = [], bs = { a: { atk: 0, def: 0, spd: 0 }, b: { atk: 0, def: 0, spd: 0 }, aPoison: 0, bPoison: 0 };
        log.push('A wild ' + C.name(P, f.species) + ' (lv ' + f.level + ') appears.');
        let caught = false, rounds = 0;
        while (mon.hp > 0 && f.hp > 0 && !caught && rounds++ < 80) {
            C.attack(P, run, mon, f, log, bs, true);
            if (f.hp > 0) C.attack(P, run, f, mon, log, bs, false);
            if (!o.trainer && o.ballId && f.hp > 0 && f.hp <= f.maxhp * (o.catchBelow === undefined ? .35 : o.catchBelow) && (run.items[o.ballId] || 0) > 0) {
                const b = C.ball(P, run, f, o.ballId);
                log.push(b.msgs[0]);
                if (b.got) caught = true;
            }
            if (bs.bPoison && f.hp > 0) { f.hp = Math.max(0, f.hp - 2); log.push(C.name(P, f.species) + ' is hurt by poison.'); }
            if (bs.aPoison && mon.hp > 0) { mon.hp = Math.max(0, mon.hp - 2); log.push(C.name(P, mon.species) + ' is hurt by poison.'); }
        }
        let win = false;
        if (caught) {
            (run.party.length < 6 ? run.party : run.box).push(f);
            run.dex.caught[f.species] = 1;
            win = true;
            log.push(C.name(P, f.species) + ' joins the ranch at level ' + f.level + '.');
            mon.loyalty = clamp(mon.loyalty + 1, 0, 100);
        } else if (f.hp <= 0) {
            win = true;
            const amount = (o.exp != null ? o.exp : f.level * 7 + (o.trainer ? 12 : 0));
            C.gainExp(P, run, mon, amount, log);
            if (o.money) { run.money += o.money | 0; log.push('Prize money: ' + o.money + '.'); }
            mon.loyalty = clamp(mon.loyalty + (C.cfg(P).rules.loyaltyWin | 0), 0, 100);
        } else if (mon.hp <= 0) {
            mon.hp = 0;
            mon.loyalty = clamp(mon.loyalty - (C.cfg(P).rules.loyaltyLose | 0), 0, 100);
            log.push(C.name(P, mon.species) + ' faints. The ranch will have to carry it home.');
        } else {
            log.push('Both sides give up. The wild monster slips away.');
        }
        for (const line of log) C.say(run, line);
        return { ok: true, win: win, caught: caught, faint: mon.hp <= 0, log: log, foe: f };
    };

    /* ------------------------------------------------------------------ tournaments (Monster Rancher) */
    C.tournament = function (P, run, idx) {
        const cfg = C.cfg(P), rank = cfg.ranks[run.rank];
        const mon = run.party[idx];
        if (!rank) return { ok: false, msgs: ['No tournament at this rank.'] };
        if (!mon) return { ok: false, msgs: ['No monster in that slot.'] };
        const fee = num(rank.fee, cfg.rules.tournamentFee);
        if (run.money < fee) return { ok: false, msgs: ['The ' + rank.name + ' entry fee is ' + fee + ' gold; the ledger has ' + run.money + '.'] };
        run.money -= fee;
        C.say(run, 'The ' + rank.name + ' begins. Entry fee ' + fee + ' gold.');
        let won = 0;
        for (const species of rank.species || []) {
            const r = C.encounter(P, run, idx, { species: species, level: num(rank.level, 10) }, { trainer: 1, money: 0 });
            if (!r.win) break;
            won++;
        }
        if (won === (rank.species || []).length && won > 0) {
            run.money += num(rank.prize, 0);
            run.wins += 1;
            C.say(run, 'The ' + rank.name + ' is won: ' + num(rank.prize, 0) + ' gold.');
            if (run.rank < cfg.ranks.length - 1) { run.rank += 1; C.say(run, 'The ladder opens the ' + cfg.ranks[run.rank].name + '.'); }
            return { ok: true, won: true, wins: won, msgs: run.log.slice(-3) };
        }
        run.losses += 1;
        C.say(run, 'Out of the ' + rank.name + ' after ' + won + ' win(s).');
        return { ok: true, won: false, wins: won, msgs: run.log.slice(-2) };
    };

    /* ------------------------------------------------------------------ preflight for the Care tab */
    C.verify = function (P) {
        const cfg = C.cfg(P), monsters = C.monsters(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        const speciesOk = id => monsters.some(m => m.id === id);
        const stats = new Set(cfg.drills.map(d => d.stat));
        add('drills', 'Drills train every stat', C.STATS.every(k => stats.has(k)) && cfg.drills.length >= 4 ? 'pass' : 'warn',
            cfg.drills.length + ' drills covering ' + [...stats].map(k => C.STAT_NAMES[k] || k).join(', '));
        const badDrill = cfg.drills.filter(d => !(num(d.gain, 0) > 0) || !C.STATS.includes(d.stat));
        add('drillgain', 'Every drill raises a real stat', badDrill.length ? 'fail' : 'pass', badDrill.map(d => d.name).join(', ') || 'All drills are positive.');
        const badPart = cfg.parts.filter(p => !(num(p.slots, 0) >= 0) || ![p.atk, p.def, p.spd].every(v => Number.isFinite(+v)));
        add('parts', 'Parts have numbers and slots', badPart.length ? 'fail' : 'pass', cfg.parts.length + ' parts; ' + cfg.parts.filter(p => p.slots > 0).length + ' hold software.');
        const badSpark = cfg.sparks.filter(s => !C.battery(P, s.a) || !C.battery(P, s.b) || !speciesOk(s.species));
        add('sparks', 'Spark recipes resolve', badSpark.length ? 'fail' : 'pass', badSpark.length ? badSpark.length + ' recipes point at a missing battery or species.' : cfg.sparks.length + ' pairs, ' + new Set(cfg.sparks.flatMap(s => [s.a, s.b])).size + ' of ' + cfg.batteries.length + ' batteries used.');
        add('fallback', 'Incompatible sparks make a dud', speciesOk(cfg.fallbackSpecies) ? 'pass' : 'fail', C.name(P, cfg.fallbackSpecies) + ' is the dud species.');
        const badCombine = (cfg.combines || []).filter(c => !speciesOk(c.a) || !speciesOk(c.b) || !speciesOk(c.species));
        add('combines', 'Combine recipes resolve', badCombine.length ? 'fail' : 'pass', badCombine.length ? badCombine.length + ' recipes point at a missing species.' : cfg.combines.length + ' pairs; an unlisted pair keeps the first parent.');
        const badRank = (cfg.ranks || []).filter(r => !(r.species || []).length || (r.species || []).some(s => !speciesOk(s)));
        add('ranks', 'Tournament teams resolve', badRank.length ? 'fail' : 'pass', cfg.ranks.length + ' ranks, top prize ' + Math.max(0, ...cfg.ranks.map(r => num(r.prize, 0))) + ' gold.');
        const rules = cfg.rules;
        const badRules = !(num(rules.lifeStart, 0) > 10) || !(num(rules.lifeLossAt, 0) > 0) || !(num(rules.stressWeight, 0) > 0) || num(rules.combineInherit, 0) < 0 || num(rules.combineInherit, 0) > 1;
        add('rules', 'Life and combining numbers are playable', badRules ? 'fail' : 'pass', 'Life ' + rules.lifeStart + ' weeks, safe line ' + rules.lifeLossAt + ', stress x' + rules.stressWeight + ', combining inherits ' + Math.round(num(rules.combineInherit, 0) * 100) + '%.');
        const trained = cfg.drills.every(d => !d.drop || C.STATS.includes(d.drop));
        add('drops', 'Heavy drills cost a real stat', trained ? 'pass' : 'fail', cfg.drills.filter(d => d.drop).length + ' heavy drills.');
        return { ok: !out.some(c => c.status === 'fail'), checks: out };
    };

    root.NRMonCare = C;
    if (typeof module !== 'undefined' && module.exports) module.exports = C;
})(typeof window !== 'undefined' ? window : globalThis);
