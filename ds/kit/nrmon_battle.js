/* nrmon_battle.js - the Pokemon half of the monster-collection RPG ("Hollow Chorus").
 *
 * The ranch layer (nrmon_care.js) raised a monster a week at a time; this is the part every Pokemon fan
 * expects to find, and it plays on the same project data the studio edits:
 *   - a party of up to six with switching, fainting and a blackout when the last one goes down
 *   - four move slots per monster with PP, learnsets that hand out moves at set levels, Struggle when empty
 *   - a real type matrix: the move's type against BOTH of the defender's types, STAB, immunities
 *   - physical and special categories, so Attack/Defence or Sp.Atk/Sp.Def decide the damage
 *   - status conditions (poison, burn, paralysis, sleep, freeze) and stat stages from -6 to +6
 *   - natures, abilities and held items, all ordinary editable tables
 *   - trainer battles with a team that sends out its next monster, prize money, experience and evolution
 *     by level, item or friendship
 *   - ball catching that fills the party and then the box
 *
 * Every number lives in P.mon.battle (or the species, move and item records) and is editable in the
 * studio's Monsters tab, so a user can retune the whole battle system without touching this file.
 *
 *   const run = NRMonCare.newRun(P, 7);
 *   const st = NRMonBattle.begin(P, run, { species: 12, level: 5 });
 *   NRMonBattle.action(P, st, { kind: 'move', i: 0 });
 *   NRMonBattle.action(P, st, { kind: 'ball', id: 1 });
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const M = isNode ? require('./nrmon.js') : root.NRMon;
    const CARE = isNode ? require('./nrmon_care.js') : root.NRMonCare;
    const WX = isNode ? require('./nrmon_weather.js') : root.NRMonWeather;
    const PC = isNode ? require('./nrmon_pc.js') : root.NRMonPC;
    const B = {};
    B.STATS = ['hp', 'atk', 'def', 'spa', 'sdef', 'spe'];
    B.STAT_NAMES = { hp: 'HP', atk: 'Attack', def: 'Defence', spa: 'Sp.Atk', sdef: 'Sp.Def', spe: 'Speed' };
    B.STATUS = [
        { key: '', name: 'Healthy' }, { key: 'psn', name: 'Poisoned' }, { key: 'brn', name: 'Burned' },
        { key: 'par', name: 'Paralysed' }, { key: 'slp', name: 'Asleep' }, { key: 'frz', name: 'Frozen' }
    ];
    /* the engine understands these ability and item kinds; the editor offers them as a pick list */
    B.ABILITY_KINDS = [['none', 'No effect'], ['thick', 'Takes less damage'], ['overgrow', 'Bloom moves get stronger when hurt'],
        ['blaze', 'Ember moves get stronger when hurt'], ['torrent', 'Tide moves get stronger when hurt'],
        ['sturdy', 'Survives a knockout hit at full HP'], ['swift', 'Faster'], ['poison', 'May poison on contact'],
        ['regen', 'Heals when it leaves the field']];
    B.HELD_KINDS = [['none', 'No effect'], ['leftovers', 'Heals a little each turn'], ['berry', 'Heals once when badly hurt'],
        ['band', 'Hits harder'], ['scarf', 'Faster'], ['amulet', 'More prize money']];
    /* move effects, the same numbers the cartridge engines use plus the status ones this layer adds */
    B.EFFECTS = [[0, 'Damage'], [1, 'Lower foe attack'], [2, 'Lower foe defence'], [3, 'Heal self'], [4, 'Drain half'],
        [5, 'Hits twice'], [6, 'High critical rate'], [7, 'May poison'], [8, 'Raise own defence'], [9, 'Raise own attack'],
        [10, 'Raise own speed'], [11, 'Lower foe speed'], [12, 'May paralyse'], [13, 'May burn'], [14, 'May put to sleep'],
        [15, 'May freeze'], [16, 'Raise own Sp.Atk'], [17, 'Lower foe Sp.Atk']];

    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const num = (v, d) => { const n = +v; return Number.isFinite(n) ? n : d; };
    const rnd = st => (st.seed = (st.seed * 1664525 + 1013904223) >>> 0) / 4294967296;
    const statHp = (base, lv) => clamp(Math.floor(base * 2 * lv / 100) + lv + 10, 1, 255);
    const statOther = (base, lv) => clamp(Math.floor(base * 2 * lv / 100) + 5, 1, 255);
    const STAGE = [2 / 8, 2 / 7, 2 / 6, 2 / 5, 2 / 4, 2 / 3, 1, 3 / 2, 2, 5 / 2, 3, 7 / 2, 4];

    /* ------------------------------------------------------------------ data access */
    B.cfg = function (P) {
        const base = M.battleDefaults(), b = (P && P.mon && P.mon.battle) || {};
        const pick = (k) => (Array.isArray(b[k]) && b[k].length ? b[k] : base[k]);
        return {
            rules: Object.assign({}, base.rules, b.rules && typeof b.rules === 'object' ? b.rules : {}),
            chart: pick('chart'), natures: pick('natures'), abilities: pick('abilities'), held: pick('held')
        };
    };
    B.project = P => M.normalize(P);
    B.speciesOf = function (P, id) { const list = M.normalize(P).monsters; return list.find(m => m.id === id) || list[0]; };
    B.moveOf = function (P, id) {
        const list = M.normalize(P).moves, mv = list.find(m => m.id === id);
        return mv || { id: 0, name: 'Struggle', type: 0, power: 50, acc: 100, pp: 0, effect: 0, amount: 0, cls: 0, priority: 0 };
    };
    B.itemOf = function (P, id) { return (M.normalize(P).items || []).find(i => i.id === id) || null; };
    B.trainerOf = function (P, id) { return (M.normalize(P).trainers || []).find(t => t.id === id) || null; };
    /* A part can carry an ability of its own; while it is fitted that ability wins over the species one,
       so the power is only available while the part is worn. */
    B.abilityOf = function (P, mon) {
        const cfg = B.cfg(P);
        const part = mon && mon.part && CARE && CARE.part ? CARE.part(P, mon.part) : null;
        if (part && part.ability) {
            const own = cfg.abilities.find(x => x.id === (part.ability | 0));
            if (own && own.kind !== 'none') return own;
        }
        return cfg.abilities.find(x => x.id === (mon && mon.ability)) || null;
    };
    B.heldOf = function (P, mon) { const h = B.cfg(P).held.find(x => x.id === (mon && mon.held)); return h && h.kind !== 'none' ? h : null; };
    B.natureOf = function (P, mon) { return B.cfg(P).natures.find(n => n.id === (mon && mon.nature)) || null; };
    B.stageMul = n => STAGE[clamp((n | 0) + 6, 0, 12)];
    B.freshStages = () => ({ atk: 0, def: 0, spa: 0, sdef: 0, spe: 0, acc: 0, eva: 0 });

    /* the move's type against a defender's one or two types, multiplied together */
    B.eff = function (P, type, sp) {
        const chart = B.cfg(P).chart, row = chart[type] || chart[0] || [];
        let m = 1;
        if (!sp) return m;
        if (sp.t1 > 0) m *= num(row[sp.t1], 1);
        if (sp.t2 > 0) m *= num(row[sp.t2], 1);
        return m;
    };
    /* the six stats a battle reads: base line + training bonus + part, then nature, ability and held item */
    B.stats = function (P, mon) {
        if (!mon) return { maxhp: 1, atk: 1, def: 1, spa: 1, sdef: 1, spe: 1 };
        const sp = B.speciesOf(P, mon.species), cfg = B.cfg(P), lv = clamp(mon.level | 0 || 1, 1, 100);
        const bonus = mon.bonus || {}, part = CARE && CARE.part ? CARE.part(P, mon.part) : null;
        const out = {
            maxhp: clamp(statHp(sp.hp, lv) + (bonus.hp | 0), 1, 255),
            atk: clamp(statOther(sp.atk, lv) + (bonus.atk | 0) + (part ? part.atk | 0 : 0), 1, 255),
            def: clamp(statOther(sp.def, lv) + (bonus.def | 0) + (part ? part.def | 0 : 0), 1, 255),
            spa: clamp(statOther(sp.spa == null ? sp.atk : sp.spa, lv) + (bonus.spa | 0), 1, 255),
            sdef: clamp(statOther(sp.sdef == null ? sp.def : sp.sdef, lv) + (bonus.sdef | 0), 1, 255),
            spe: clamp(statOther(sp.spd, lv) + (bonus.spd | 0) + (part ? part.spd | 0 : 0), 1, 255)
        };
        const nat = cfg.natures.find(n => n.id === (mon.nature == null ? 1 : mon.nature));
        if (nat && nat.up && nat.down && nat.up !== nat.down) {
            if (out[nat.up] != null) out[nat.up] = clamp(Math.floor(out[nat.up] * num(cfg.rules.natureUp, 1.1)), 1, 255);
            if (out[nat.down] != null) out[nat.down] = clamp(Math.floor(out[nat.down] * num(cfg.rules.natureDown, .9)), 1, 255);
        }
        const ab = B.abilityOf(P, mon);
        if (ab && ab.kind === 'swift') out.spe = clamp(Math.floor(out.spe * (1 + num(ab.amount, 20) / 100)), 1, 255);
        const held = B.heldOf(P, mon);
        if (held && held.kind === 'scarf') out.spe = clamp(Math.floor(out.spe * (1 + num(held.amount, 10) / 100)), 1, 255);
        return out;
    };
    B.speedOf = function (P, mon, stages) {
        if (!mon) return 1;
        const s = B.stats(P, mon).spe * B.stageMul(stages ? stages.spe : 0);
        const mul = mon.status === 'par' ? num(B.cfg(P).rules.paraSpeed, .5) : 1;
        return Math.max(1, Math.floor(s * mul));
    };

    /* the default learnset: moves of the monster's own types, spread over the levels */
    B.learnset = function (P, sp) {
        if (Array.isArray(sp.learn) && sp.learn.length) return sp.learn.slice().sort((a, b) => a.lv - b.lv);
        const moves = M.normalize(P).moves;
        const pool = moves.filter(m => m.type === sp.t1 || (sp.t2 && m.type === sp.t2));
        const dmg = pool.filter(m => m.power > 0).sort((a, b) => a.power - b.power);
        const util = pool.filter(m => !m.power).concat(moves.filter(m => m.type === 0 && !m.power));
        const rot = (arr) => arr.length ? arr.slice(sp.id % arr.length).concat(arr.slice(0, sp.id % arr.length)) : arr;
        const dList = rot(dmg), uList = rot(util);
        const pickD = i => dList.length ? dList[i % dList.length] : moves[0];
        const pickU = i => uList.length ? uList[i % uList.length] : moves[0];
        const out = [], seen = new Set();
        for (const [lv, mv] of [[1, pickD(0)], [6, pickU(0)], [15, pickD(1)], [23, pickD(2)], [32, pickU(1)], [41, pickD(3)]]) {
            if (!mv || seen.has(mv.id)) continue;
            seen.add(mv.id); out.push({ lv: lv, move: mv.id });
        }
        if (!out.length) out.push({ lv: 1, move: moves[0].id });
        return out;
    };

    /* fill in the battle-only fields on a monster without disturbing anything the ranch layer set */
    B.ensure = function (P, mon) {
        if (!mon) return mon;
        const sp = B.speciesOf(P, mon.species), cfg = B.cfg(P), rules = cfg.rules;
        if (!Array.isArray(mon.moves) || !mon.moves.length) {
            const due = B.learnset(P, sp).filter(e => e.lv <= (mon.level | 0 || 1)).map(e => e.move);
            mon.moves = (due.length ? due : [B.learnset(P, sp)[0].move]).slice(-num(rules.maxMoves, 4));
        }
        mon.moves = mon.moves.filter((v, i, a) => v && a.indexOf(v) === i).slice(0, num(rules.maxMoves, 4));
        if (!mon.pp || typeof mon.pp !== 'object') mon.pp = {};
        for (const id of mon.moves) if (mon.pp[id] == null) mon.pp[id] = num(B.moveOf(P, id).pp, 10);
        if (mon.status == null) mon.status = '';
        if (mon.sleep == null) mon.sleep = 0;
        if (mon.nature == null) mon.nature = 1 + Math.floor((mon.species * 7 + (mon.level | 0)) % Math.max(1, cfg.natures.length));
        if (mon.ability == null) mon.ability = sp.ability | 0;
        if (mon.held == null) mon.held = 0;
        if (mon.exp == null) mon.exp = 0;
        return mon;
    };
    B.prepare = function (P, run) {
        if (!run) return run;
        for (const m of (run.party || []).concat(run.box || [])) B.ensure(P, m);
        return run;
    };
    B.makeMon = function (P, species, level) {
        const mon = CARE ? CARE.newMon(P, species, level) : { species: species, level: level, bonus: { hp: 0, atk: 0, def: 0, spd: 0 } };
        return B.ensure(P, mon);
    };
    B.nameOf = (P, mon) => (mon ? B.speciesOf(P, mon.species).name || 'Monster' : 'Monster');

    function say(st, line) { st.log.push(String(line)); if (st.log.length > 90) st.log.shift(); return line; }
    B.say = say;

    /* ------------------------------------------------------------------ starting a battle */
    B.begin = function (P, run, opts) {
        const o = opts || {};
        B.prepare(P, run);
        const st = {
            seed: (o.seed == null ? (run.seed || 7) : o.seed) >>> 0, run: run, log: [], turn: 0,
            over: false, winner: '', needSwitch: false, kind: o.trainer ? 'trainer' : 'wild', weather: 0, weatherTurns: 0,
            trainer: o.trainer || 0, trainerName: '', foeTeam: [], foeIndex: 0, ownIndex: 0,
            stagesA: B.freshStages(), stagesB: B.freshStages(), money: 0, escaped: false
        };
        st.ownIndex = Math.max(0, (run.party || []).findIndex(m => (m.hp | 0) > 0));
        st.own = run.party[st.ownIndex];
        if (o.trainer) {
            const t = B.trainerOf(P, o.trainer);
            st.trainerName = t ? t.name : 'Trainer';
            st.foeTeam = ((t && t.team) || []).map(x => B.makeMon(P, x.species, x.lv));
            if (!st.foeTeam.length) st.foeTeam = [B.makeMon(P, o.species || 1, o.level || 5)];
            say(st, st.trainerName + ' wants to battle!');
            say(st, st.trainerName + ' sent out ' + B.nameOf(P, st.foeTeam[0]) + '!');
        } else {
            st.foeTeam = [B.makeMon(P, o.species || 1, o.level || 5)];
            say(st, 'A wild ' + B.nameOf(P, st.foeTeam[0]) + ' appeared!');
        }
        st.foe = st.foeTeam[0];
        const dex = st.run.dex || (st.run.dex = { seen: {}, caught: {} });
        dex.seen[st.foe.species] = 1;
        if (WX) WX.begin(P, st, o.weather, o.route);
        say(st, 'Go, ' + B.nameOf(P, st.own) + '!');
        return st;
    };

    /* ------------------------------------------------------------------ damage */
    B.damageRoll = function (P, st, A, Dm, mv, sa, sd) {
        const rules = B.cfg(P).rules, asp = B.speciesOf(P, A.species), dsp = B.speciesOf(P, Dm.species);
        const a = B.stats(P, A), d = B.stats(P, Dm);
        const phys = (mv.cls | 0) !== 1;
        let atk = phys ? a.atk : a.spa, def = phys ? d.def : d.sdef;
        atk = Math.max(1, Math.floor(atk * B.stageMul(sa.atk)));
        def = Math.max(1, Math.floor(def * B.stageMul(sd.def)));
        const eff = B.eff(P, mv.type, dsp);
        const crit = rnd(st) < clamp(num(rules.crit, .0625) * (mv.effect === 6 ? 4 : 1), 0, .6);
        let base = Math.floor(Math.floor((2 * clamp(A.level | 0 || 1, 1, 100)) / 5 + 2) * (mv.power | 0) * atk / def / 50) + 2;
        if (mv.type === asp.t1 || (asp.t2 && mv.type === asp.t2)) base *= num(rules.stab, 1.5);
        base *= eff;
        if (crit) base *= num(rules.critMul, 1.5);
        if (WX) base *= WX.damage(P, st.weather, mv.type);
        const abA = B.abilityOf(P, A), abD = B.abilityOf(P, Dm);
        if (abA && ['overgrow', 'blaze', 'torrent'].indexOf(abA.kind) >= 0) {
            const type = abA.kind === 'overgrow' ? 1 : abA.kind === 'blaze' ? 2 : 3;
            if (mv.type === type && A.hp * 3 <= a.maxhp) base *= 1 + num(abA.amount, 50) / 100;
        }
        if (abD && abD.kind === 'thick') base *= 1 - num(abD.amount, 10) / 100;
        const heldA = B.heldOf(P, A);
        if (heldA && heldA.kind === 'band') base *= 1 + num(heldA.amount, 10) / 100;
        if (phys && A.status === 'brn') base *= num(rules.burnMul, .5);
        const lo = num(rules.rollLow, .85), hi = num(rules.rollHigh, 1);
        base *= lo + rnd(st) * (hi - lo);
        let dmg = Math.max(1, Math.floor(base));
        if (abD && abD.kind === 'sturdy' && Dm.hp >= d.maxhp && dmg >= Dm.hp) dmg = Math.max(0, Dm.hp - 1);
        return { dmg: dmg, crit: crit, eff: eff };
    };

    /* ------------------------------------------------------------------ one move */
    B.useMove = function (P, st, side, moveId) {
        const A = side === 'own' ? st.own : st.foe, Dm = side === 'own' ? st.foe : st.own;
        if (!A || !Dm || A.hp <= 0 || Dm.hp <= 0 || st.over) return;
        const rules = B.cfg(P).rules;
        const sa = side === 'own' ? st.stagesA : st.stagesB, sd = side === 'own' ? st.stagesB : st.stagesA;
        const mv = moveId ? B.moveOf(P, moveId) : { id: 0, name: 'Struggle', type: 0, power: 50, acc: 100, effect: 0, amount: 0, cls: 0, priority: 0 };
        const tag = A.name || B.nameOf(P, A);
        if (!moveId) A.pp = A.pp || {};
        if (A.status === 'slp') {
            A.sleep = Math.max(0, (A.sleep | 0) - 1);
            if (A.sleep > 0) return say(st, tag + ' is fast asleep.');
            A.status = ''; say(st, tag + ' woke up!');
        }
        if (A.status === 'frz') {
            if (rnd(st) < num(rules.freezeThaw, .2)) { A.status = ''; say(st, tag + ' thawed out!'); }
            else return say(st, tag + ' is frozen solid.');
        }
        if (A.status === 'par' && rnd(st) < num(rules.paraSkip, .25)) return say(st, tag + ' is paralysed and cannot move!');
        if (moveId) {
            if ((A.pp[moveId] | 0) <= 0) return say(st, tag + ' has no power left for ' + mv.name + '.');
            A.pp[moveId] = (A.pp[moveId] | 0) - 1;
        }
        say(st, tag + ' used ' + mv.name + '!');
        /* accuracy, adjusted by both sides' accuracy and evasion stages */
        const acc = num(mv.acc, 100);
        if (rnd(st) * 100 >= acc * (WX ? WX.accMul(P, st.weather) : 1) * (B.stageMul(sa.acc) / B.stageMul(sd.eva))) return say(st, 'It missed!');
        if (mv.effect === 3) {
            const heal = Math.floor(B.stats(P, A).maxhp * (num(mv.amount, 50) / 100));
            A.hp = Math.min(B.stats(P, A).maxhp, A.hp + heal);
            return say(st, tag + ' recovered ' + heal + ' HP.');
        }
        if ([8, 9, 10, 16].indexOf(mv.effect) >= 0) {
            const k = mv.effect === 8 ? 'def' : mv.effect === 9 ? 'atk' : mv.effect === 10 ? 'spe' : 'spa';
            B.bump(st, sa, k, 1, say, tag, true);
            return;
        }
        if ([1, 2, 11, 17].indexOf(mv.effect) >= 0) {
            const k = mv.effect === 1 ? 'atk' : mv.effect === 2 ? 'def' : mv.effect === 11 ? 'spe' : 'spa';
            B.bump(st, sd, k, -1, say, B.nameOf(P, Dm), false);
            return;
        }
        if (mv.effect >= 12 && mv.effect <= 15) {
            const map = { 12: 'par', 13: 'brn', 14: 'slp', 15: 'frz' };
            const status = map[mv.effect];
            if (Dm.status) return say(st, B.nameOf(P, Dm) + ' is already suffering.');
            const chance = clamp(num(mv.amount, 100) / 100, .05, 1);
            if (rnd(st) > chance) return say(st, 'It had no effect on ' + B.nameOf(P, Dm) + '.');
            Dm.status = status;
            if (status === 'slp') Dm.sleep = num(rules.sleepMin, 1) + Math.floor(rnd(st) * Math.max(1, num(rules.sleepMax, 3) - num(rules.sleepMin, 1) + 1));
            return say(st, B.nameOf(P, Dm) + ' is ' + B.statusName(status) + '!');
        }
        const eff = B.eff(P, mv.type, B.speciesOf(P, Dm.species));
        if (eff === 0) return say(st, 'It does not affect ' + B.nameOf(P, Dm) + '.');
        const hits = mv.effect === 5 ? 2 : 1;
        let total = 0, crit = false;
        for (let i = 0; i < hits && Dm.hp > 0; i++) {
            const r = B.damageRoll(P, st, A, Dm, mv, sa, sd);
            crit = crit || r.crit;
            Dm.hp = Math.max(0, Dm.hp - r.dmg); total += r.dmg;
        }
        if (crit) say(st, 'A critical hit!');
        if (eff > 1) say(st, "It's super effective!");
        else if (eff < 1) say(st, "It's not very effective.");
        if (mv.effect === 4) { const back = Math.max(1, Math.floor(total / 2)); A.hp = Math.min(B.stats(P, A).maxhp, A.hp + back); say(st, B.nameOf(P, A) + ' drained ' + back + ' HP.'); }
        if (!moveId) { const recoil = Math.max(1, Math.floor(total / 4)); A.hp = Math.max(0, A.hp - recoil); say(st, B.nameOf(P, A) + ' is hit by recoil.'); }
        if (mv.effect === 7 && !Dm.status) {
            const ab = B.abilityOf(P, A);
            const chance = clamp(num(mv.amount, 50) / 100 + (ab && ab.kind === 'poison' ? num(ab.amount, 20) / 100 : 0), 0, 1);
            if (rnd(st) < chance) { Dm.status = 'psn'; say(st, B.nameOf(P, Dm) + ' is poisoned!'); }
        }
        if (A.hp <= 0 && !st.over) { say(st, B.nameOf(P, A) + ' fainted.'); B.afterFaint(P, st, side); }
        else if (Dm.hp <= 0 && !st.over) B.afterFaint(P, st, side === 'own' ? 'foe' : 'own');
    };
    B.statusName = key => ({ psn: 'poisoned', brn: 'burned', par: 'paralysed', slp: 'asleep', frz: 'frozen' }[key] || 'healthy');
    B.bump = function (st, stages, key, delta, say, who, rising) {
        const before = stages[key] | 0, after = clamp(before + delta, -6, 6);
        stages[key] = after;
        if (after === before) return say(st, who + "'s " + B.STAT_NAMES[key] + ' will not go ' + (delta > 0 ? 'higher' : 'lower') + '!');
        say(st, who + "'s " + B.STAT_NAMES[key] + (delta > 0 ? ' rose!' : ' fell!'));
    };

    /* ------------------------------------------------------------------ fainting, experience, evolution */
    B.afterFaint = function (P, st, side) {
        const rules = B.cfg(P).rules;
        if (side === 'foe') {
            say(st, B.nameOf(P, st.foe) + ' fainted!');
            B.gainExp(P, st, st.own, (st.foe.level | 0) * num(rules.expBase, 7) + (st.kind === 'trainer' ? num(rules.expTrainer, 12) : 0));
            if (st.foeIndex + 1 < st.foeTeam.length) {
                st.foeIndex += 1; st.foe = st.foeTeam[st.foeIndex]; st.stagesB = B.freshStages();
                if (st.run.dex) st.run.dex.seen[st.foe.species] = 1;
                say(st, st.trainerName + ' sent out ' + B.nameOf(P, st.foe) + '!');
            } else {
                st.over = true; st.winner = 'own';
                if (st.kind === 'trainer') {
                    const t = B.trainerOf(P, st.trainer);
                    st.money = Math.round(num(t && t.reward, 0));
                    st.run.money = (st.run.money | 0) + st.money;
                    say(st, 'You defeated ' + st.trainerName + '! Prize ' + st.money + ' gold.');
                } else say(st, 'You won the battle.');
            }
            return;
        }
        say(st, B.nameOf(P, st.own) + ' fainted.');
        const alive = (st.run.party || []).findIndex(m => (m.hp | 0) > 0);
        if (alive >= 0) { st.needSwitch = true; st.switchTo = alive; say(st, 'Choose another monster.'); }
        else {
            st.over = true; st.winner = 'foe';
            say(st, 'You have no monsters left. You hurry back to the ranch.');
            for (const m of st.run.party || []) { m.hp = B.stats(P, m).maxhp; m.status = ''; }
            st.run.losses = (st.run.losses | 0) + 1;
        }
    };
    B.gainExp = function (P, st, mon, amount) {
        const rules = B.cfg(P).rules, cost = Math.max(1, num(rules.levelCost, 24));
        mon.exp = (mon.exp | 0) + Math.max(0, amount | 0);
        while (mon.exp >= mon.level * cost && mon.level < 100) {
            mon.exp -= mon.level * cost;
            mon.level += 1;
            say(st, B.nameOf(P, mon) + ' grew to level ' + mon.level + '!');
            B.learnAtLevel(P, st, mon);
            B.evolveAtLevel(P, st, mon);
        }
        if (CARE && CARE.recalc) CARE.recalc(P, mon); else { const s = B.stats(P, mon); mon.maxhp = s.maxhp; }
        const maxhp = B.stats(P, mon).maxhp;
        if (mon.hp > maxhp) mon.hp = maxhp;
    };
    B.learnAtLevel = function (P, st, mon) {
        const sp = B.speciesOf(P, mon.species), due = B.learnset(P, sp).filter(e => e.lv === mon.level);
        for (const e of due) {
            if (mon.moves.indexOf(e.move) >= 0) continue;
            const mv = B.moveOf(P, e.move);
            if (mon.moves.length < num(B.cfg(P).rules.maxMoves, 4)) {
                mon.moves.push(e.move); mon.pp[e.move] = num(mv.pp, 10);
                say(st, B.nameOf(P, mon) + ' learned ' + mv.name + '!');
            } else {
                let worst = 0, worstPower = Infinity;
                for (let i = 0; i < mon.moves.length; i++) { const p = num(B.moveOf(P, mon.moves[i]).power, 0); if (p < worstPower) { worstPower = p; worst = i; } }
                const old = B.moveOf(P, mon.moves[worst]);
                if (num(mv.power, 0) > worstPower) {
                    delete mon.pp[mon.moves[worst]];
                    mon.moves[worst] = e.move; mon.pp[e.move] = num(mv.pp, 10);
                    say(st, B.nameOf(P, mon) + ' forgot ' + old.name + ' and learned ' + mv.name + '!');
                } else say(st, B.nameOf(P, mon) + ' wants to learn ' + mv.name + ', but its moves are stronger.');
            }
        }
    };
    B.evolveAtLevel = function (P, st, mon) {
        const sp = B.speciesOf(P, mon.species);
        if (!sp.evoTo || !sp.evoLv || mon.level < sp.evoLv) return false;
        const method = sp.evoMethod || 'level';
        if (method === 'level') return B.evolve(P, st, mon, sp);
        if (method === 'friend' && (mon.loyalty | 0) >= num(sp.evoFriend, 100)) return B.evolve(P, st, mon, sp);
        return false;
    };
    B.evolve = function (P, st, mon, sp) {
        const to = B.speciesOf(P, sp.evoTo);
        if (!to || to.id === mon.species) return false;
        const from = B.nameOf(P, mon);
        mon.species = to.id;
        if (CARE && CARE.recalc) CARE.recalc(P, mon);
        mon.hp = Math.min(mon.hp, B.stats(P, mon).maxhp);
        if (st && st.run && st.run.dex) { st.run.dex.seen[to.id] = 1; st.run.dex.caught[to.id] = 1; }
        if (st) say(st, from + ' evolved into ' + to.name + '!');
        return true;
    };
    B.evolveItem = function (P, run, idx, itemId) {
        const mon = (run.party || [])[idx];
        if (!mon) return { ok: false, msgs: ['No monster in that slot.'] };
        const sp = B.speciesOf(P, mon.species);
        if (!sp.evoTo || (sp.evoMethod || 'level') !== 'item' || (sp.evoItem | 0) !== (itemId | 0)) return { ok: false, msgs: [B.nameOf(P, mon) + ' does not react to that.'] };
        if (!(run.items[itemId] > 0)) return { ok: false, msgs: ['None of those in the bag.'] };
        run.items[itemId] -= 1;
        const ok = B.evolve(P, null, mon, sp);
        return { ok: ok, msgs: [ok ? B.nameOf(P, mon) + ' evolved!' : 'Nothing happened.'] };
    };

    /* ------------------------------------------------------------------ switching and items */
    B.switchIn = function (P, st, idx) {
        const incoming = (st.run.party || [])[idx];
        if (!incoming || (incoming.hp | 0) <= 0) return false;
        const ab = B.abilityOf(P, st.own);
        if (ab && ab.kind === 'regen' && st.own.hp > 0) {
            const maxhp = B.stats(P, st.own).maxhp;
            st.own.hp = Math.min(maxhp, st.own.hp + Math.max(1, Math.floor(maxhp * num(ab.amount, 12) / 100)));
        }
        st.ownIndex = idx; st.own = incoming; st.stagesA = B.freshStages();
        say(st, 'Go, ' + B.nameOf(P, incoming) + '!');
        return true;
    };
    B.useItem = function (P, st, id) {
        const item = B.itemOf(P, id);
        if (!item) return { ok: false, msg: 'No such item.' };
        if (!(st.run.items && st.run.items[id] > 0)) return { ok: false, msg: 'None of those left in the bag.' };
        const maxhp = B.stats(P, st.own).maxhp;
        if (item.kind === 1) {
            if (st.own.hp >= maxhp) return { ok: false, msg: B.nameOf(P, st.own) + ' is already healthy.' };
            st.run.items[id] -= 1;
            st.own.hp = Math.min(maxhp, st.own.hp + num(item.effect, 20));
            say(st, 'You used ' + item.name + '. ' + B.nameOf(P, st.own) + ' recovered health.');
            return { ok: true };
        }
        if (item.kind === 3) {
            if (st.own.hp > 0) return { ok: false, msg: 'That only works on a fainted monster.' };
            st.run.items[id] -= 1;
            st.own.hp = Math.max(1, Math.floor(maxhp * num(item.amount, 50) / 100));
            say(st, 'You used ' + item.name + '. ' + B.nameOf(P, st.own) + ' is back on its feet.');
            return { ok: true };
        }
        if (item.kind === 5) {
            const r = B.evolveItem(P, st.run, st.ownIndex, id);
            if (!r.ok) return { ok: false, msg: r.msgs[0] };
            say(st, r.msgs[0]);
            return { ok: true };
        }
        return { ok: false, msg: item.name + ' cannot be used in a battle.' };
    };
    B.ballChance = function (P, st, itemId) {
        const item = B.itemOf(P, itemId), foe = st.foe, sp = B.speciesOf(P, foe.species);
        if (!item || !foe) return 0;
        let chance = num(item.effect, 100) * num(sp.catch, 45) / 100;
        chance = chance * (3 * foe.maxhp - 2 * foe.hp) / (3 * foe.maxhp);
        if (st.kind === 'trainer') chance = chance / 3;
        if (WX) chance = chance * WX.catchMul(P, st.weather);
        return clamp(Math.round(chance), 0, 255);
    };
    B.throwBall = function (P, st, itemId) {
        const item = B.itemOf(P, itemId);
        if (!item) return { ok: false, msg: 'No such ball.' };
        if (!(st.run.items && st.run.items[itemId] > 0)) return { ok: false, msg: 'No ' + item.name + ' left in the bag.' };
        st.run.items[itemId] -= 1;
        const chance = B.ballChance(P, st, itemId);
        if (Math.floor(rnd(st) * 255) >= chance) { say(st, 'It broke free! ' + item.name + ' spent.'); return { ok: true, caught: false }; }
        const foe = st.foe;
        st.over = true; st.winner = 'caught'; st.caught = foe;
        const run = st.run, party = run.party || (run.party = []);
        let where = 'the party';
        if (party.length < 6) party.push(foe);
        else {
            const put = PC ? PC.deposit(P, run, foe) : null;
            if (put && put.ok) where = 'box ' + (put.box + 1);
            else { (run.box || (run.box = [])).push(foe); where = 'the box'; }
        }
        if (run.dex) { run.dex.seen[foe.species] = 1; run.dex.caught[foe.species] = 1; }
        say(st, 'Gotcha! ' + B.nameOf(P, foe) + ' was caught.' + (where === 'the party' ? ' It joins the party.' : ' It goes to ' + where + '.'));
        return { ok: true, caught: true };
    };
    B.pickFoeMove = function (P, st) {
        const usable = (st.foe.moves || []).filter(id => id && (st.foe.pp[id] | 0) > 0);
        if (!usable.length) return 0;
        const target = B.speciesOf(P, st.own.species);
        const scored = usable.map(id => {
            const m = B.moveOf(P, id);
            let s = (m.power | 0) * B.eff(P, m.type, target);
            if (!m.power) s = 12;
            if (m.effect === 3 && st.foe.hp < st.foe.maxhp / 2) s += 40;
            if ([12, 13, 14, 15].indexOf(m.effect) >= 0 && st.own.status) s = 0;
            return { id: id, s: s };
        });
        scored.sort((a, b) => b.s - a.s);
        return rnd(st) < .75 ? scored[0].id : scored[Math.floor(rnd(st) * scored.length)].id;
    };

    /* ------------------------------------------------------------------ end of turn */
    B.endOfTurn = function (P, st) {
        const rules = B.cfg(P).rules;
        for (const side of ['own', 'foe']) {
            const mon = side === 'own' ? st.own : st.foe;
            if (!mon || mon.hp <= 0) continue;
            const maxhp = B.stats(P, mon).maxhp;
            if (mon.status === 'psn') { mon.hp = Math.max(0, mon.hp - Math.max(1, Math.floor(maxhp * num(rules.poisonTurn, .125)))); say(st, B.nameOf(P, mon) + ' is hurt by poison.'); }
            if (mon.status === 'brn') { mon.hp = Math.max(0, mon.hp - Math.max(1, Math.floor(maxhp * num(rules.burnTurn, .0625)))); say(st, B.nameOf(P, mon) + ' is hurt by its burn.'); }
            const held = B.heldOf(P, mon);
            if (held && held.kind === 'leftovers' && mon.hp < maxhp) {
                const heal = Math.max(1, Math.floor(maxhp * num(held.amount, 6) / 100));
                mon.hp = Math.min(maxhp, mon.hp + heal);
                say(st, B.nameOf(P, mon) + ' nibbles its ' + held.name + ' (+' + heal + ' HP).');
            } else if (held && held.kind === 'berry' && mon.hp > 0 && mon.hp <= maxhp * num(rules.berryAt, .25) && !mon.berryUsed) {
                mon.berryUsed = 1;
                const heal = Math.max(1, Math.floor(maxhp * num(held.amount, 33) / 100));
                mon.hp = Math.min(maxhp, mon.hp + heal);
                say(st, B.nameOf(P, mon) + ' ate its ' + held.name + ' (+' + heal + ' HP).');
            }
            if (mon.hp <= 0 && !st.over) B.afterFaint(P, st, side);
            if (st.over) return;
        }
        if (WX && !st.over && !st.needSwitch) {
            const w = WX.tick(P, st);
            for (const line of w.msgs) say(st, line);
            for (const side of w.fainted) if (!st.over) B.afterFaint(P, st, side);
        }
    };

    /* ------------------------------------------------------------------ a turn */
    B.action = function (P, st, act) {
        if (!st || st.over) return { ok: false, events: [] };
        const a = act || {}, mark = st.log.length;
        const fail = msg => { if (msg) say(st, msg); return { ok: false, events: st.log.slice(mark) }; };
        if (st.needSwitch) {
            if (a.kind === 'switch' && B.switchIn(P, st, a.i | 0)) { st.needSwitch = false; st.turn += 1; return { ok: true, events: st.log.slice(mark) }; }
            return fail('Choose a monster that can still fight.');
        }
        let foeActs = true;
        if (a.kind === 'move') {
            let id = (st.own.moves || [])[a.i | 0] || 0;
            if (id && (st.own.pp[id] | 0) <= 0) {
                if ((st.own.moves || []).some(m => m && (st.own.pp[m] | 0) > 0)) return fail('No power left for that move.');
                id = 0;
            }
            const prio = id ? num(B.moveOf(P, id).priority, 0) : 0;
            const ownSpe = B.speedOf(P, st.own, st.stagesA), foeSpe = B.speedOf(P, st.foe, st.stagesB);
            const ownFirst = prio !== 0 ? prio > 0 : (ownSpe === foeSpe ? rnd(st) < .5 : ownSpe > foeSpe);
            if (ownFirst) {
                B.useMove(P, st, 'own', id);
                if (!st.over && !st.needSwitch) B.useMove(P, st, 'foe', B.pickFoeMove(P, st));
            } else {
                B.useMove(P, st, 'foe', B.pickFoeMove(P, st));
                if (!st.over && !st.needSwitch) B.useMove(P, st, 'own', id);
            }
            foeActs = false;
        } else if (a.kind === 'switch') {
            const idx = a.i | 0;
            if (idx === st.ownIndex || !(st.run.party || [])[idx] || st.run.party[idx].hp <= 0) return fail('That monster cannot come out.');
            B.switchIn(P, st, idx);
        } else if (a.kind === 'item') {
            const r = B.useItem(P, st, a.id);
            if (!r.ok) return fail(r.msg);
        } else if (a.kind === 'ball') {
            const r = B.throwBall(P, st, a.id);
            if (!r.ok) return fail(r.msg);
            foeActs = false;
        } else if (a.kind === 'run') {
            if (st.kind === 'trainer') return fail('You cannot run from a trainer battle.');
            const ownSpe = B.speedOf(P, st.own, st.stagesA), foeSpe = B.speedOf(P, st.foe, st.stagesB);
            if (rnd(st) < clamp(num(B.cfg(P).rules.escapeBase, .35) + (ownSpe - foeSpe) / 120, .1, .95)) {
                st.over = true; st.winner = 'run'; st.escaped = true; say(st, 'Got away safely.'); foeActs = false;
            } else say(st, 'You could not get away!');
        } else return { ok: false, events: [] };
        if (foeActs && !st.over && !st.needSwitch && st.foe.hp > 0) B.useMove(P, st, 'foe', B.pickFoeMove(P, st));
        if (!st.over && !st.needSwitch) B.endOfTurn(P, st);
        st.turn += 1;
        return { ok: true, events: st.log.slice(mark) };
    };

    /* ------------------------------------------------------------------ preflight for the Battle tab */
    B.verify = function (P) {
        const cfg = B.cfg(P), m = M.normalize(P), out = [];
        const add = (id, label, status, detail) => out.push({ id: id, label: label, status: status, detail: detail });
        const values = new Set([0, 0.5, 1, 2]);
        const chart = cfg.chart;
        const rowsOk = Array.isArray(chart) && chart.length >= 13 && chart.slice(0, 13).every(r => Array.isArray(r) && r.length >= 13);
        const badCells = rowsOk ? chart.slice(0, 13).reduce((n, r) => n + r.slice(0, 13).filter(v => !values.has(+v)).length, 0) : 169;
        add('chart', 'Type chart is a full matrix', rowsOk && !badCells ? 'pass' : 'fail',
            !rowsOk ? 'The chart needs one row and one column per type.' : (badCells ? badCells + ' cells are not 0, ½, 1 or 2.' : '13 x 13 cells: every type against every type and the two immunities.'));
        const stats = new Set(['atk', 'def', 'spa', 'sdef', 'spe']);
        const badNature = cfg.natures.filter(n => (n.up && !stats.has(n.up)) || (n.down && !stats.has(n.down)) || (n.up && n.up === n.down));
        add('natures', 'Natures raise and lower real stats', badNature.length ? 'fail' : 'pass', badNature.length ? badNature.map(n => n.name).join(', ') : cfg.natures.length + ' natures, one neutral.');
        const kinds = new Set(B.ABILITY_KINDS.map(k => k[0]));
        const badAbility = cfg.abilities.filter(a => !kinds.has(a.kind));
        add('abilities', 'Every ability does something the engine knows', badAbility.length ? 'fail' : 'pass', badAbility.length ? badAbility.map(a => a.name + ' (' + a.kind + ')').join(', ') : cfg.abilities.length + ' abilities.');
        const hkinds = new Set(B.HELD_KINDS.map(k => k[0]));
        const badHeld = cfg.held.filter(h => !hkinds.has(h.kind));
        add('held', 'Held items the engine knows', badHeld.length ? 'fail' : 'pass', badHeld.length ? badHeld.map(h => h.name).join(', ') : cfg.held.length + ' held items.');
        const abIds = new Set(cfg.abilities.map(a => a.id));
        const badSpAbility = m.monsters.filter(s => s.ability != null && !abIds.has(s.ability));
        add('speciesAbility', 'Every species has a real ability', badSpAbility.length ? 'fail' : 'pass', badSpAbility.length ? badSpAbility.length + ' species point at a missing ability.' : m.monsters.length + ' species carry an ability.');
        const moveIds = new Set(m.moves.map(x => x.id));
        const badLearn = m.monsters.filter(s => (s.learn || []).some(e => !moveIds.has(e.move)));
        add('learnsets', 'Learnsets reference real moves', badLearn.length ? 'fail' : 'pass', badLearn.length ? badLearn.length + " species' learnsets point at a missing move." : 'Every hand-written learnset resolves.');
        const badCls = m.moves.filter(x => ![0, 1, 2].includes(x.cls | 0));
        add('classes', 'Every move is physical, special or status', badCls.length ? 'fail' : 'pass',
            badCls.length ? badCls.map(x => x.name).join(', ') : m.moves.filter(x => x.cls === 0).length + ' physical, ' + m.moves.filter(x => x.cls === 1).length + ' special, ' + m.moves.filter(x => x.cls === 2).length + ' status.');
        const badEvo = m.monsters.filter(s => s.evoTo && !m.monsters.some(x => x.id === s.evoTo));
        add('evolution', 'Evolution methods resolve', badEvo.length ? 'fail' : 'pass',
            badEvo.length ? badEvo.length + ' species evolve into something missing.' : m.monsters.filter(s => s.evoMethod === 'item').length + ' use an item, ' + m.monsters.filter(s => s.evoMethod === 'friend').length + ' use friendship.');
        const r = cfg.rules, badRules = !(num(r.crit, 0) >= 0 && num(r.crit, 0) <= 1) || !(num(r.stab, 0) >= 1) || num(r.rollLow, 0) > num(r.rollHigh, 1) || !(num(r.maxMoves, 0) >= 1 && num(r.maxMoves, 0) <= 6);
        add('rules', 'Damage numbers are playable', badRules ? 'fail' : 'pass',
            'Critical ' + Math.round(num(r.crit, 0) * 1000) / 10 + '%, x' + r.critMul + '; STAB x' + r.stab + '; roll ' + Math.round(num(r.rollLow, 0) * 100) + '-' + Math.round(num(r.rollHigh, 1) * 100) + '%.');
        return { ok: !out.some(c => c.status === 'fail'), checks: out };
    };

    root.NRMonBattle = B;
    if (typeof module !== 'undefined' && module.exports) module.exports = B;
})(typeof window !== 'undefined' ? window : globalThis);
