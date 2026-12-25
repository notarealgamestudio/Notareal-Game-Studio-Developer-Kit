/* nrnorthmemphis.js - the editable content of the Sixth Seal music game (the North Memphis career).
 *
 * The music tab makes songs; this module is the game those songs are played in: the eight areas of
 * North Memphis (each with a venue, a rival, an unlock rule and one mixtape track), the six sigils and
 * the six rivals. Every list is plain data held in P.sixthseal.content, so the editor can change it
 * and the campaign, the 3D level and the exported DS / N64 / PSX world all read the same object.
 *
 *   H.defaults()        -> a fresh editable copy of the shipped content
 *   H.content(P)        -> P.sixthseal.content, repaired, or defaults
 *   H.set(P, content)   -> store a repaired copy on the project
 *   H.fix(c)            -> fill/clamp/repair, never throws on a partial object
 *   H.validate(c)       -> { errors, warnings } for the editor to show
 *   H.campaign(c)       -> areas with gates, track/sigil objectives and the final rival
 *   H.canEnter(state, area), H.simulate(c)
 *   H.level(c)          -> the 3D level the prebuilt world3d engine plays (P.level3d)
 */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined' && typeof require !== 'undefined';
    const H = {}; H.VER = 1;
    const clone = o => JSON.parse(JSON.stringify(o));
    const num = (v, d, lo, hi) => { const n = +v; return isFinite(n) ? Math.max(lo, Math.min(hi, n)) : d; };
    const txt = (v, n) => String(v == null ? '' : v).replace(/\s+/g, ' ').trim().slice(0, n);

    H.KINDS = ['studio', 'hub', 'gig', 'battle', 'quest'];
    H.OBJECTIVE_KINDS = ['track', 'seal'];

    /* North Memphis's own look: the engine header carries sky and ground colours, so these are data, not art */
    H.WORLDS = {
        memphis: { name: 'Memphis night', skyTop: '#140d24', skyBottom: '#54367a', ground: '#2f2a3a' },
        blacklight: { name: 'Blacklight club', skyTop: '#090a1a', skyBottom: '#2a1a5a', ground: '#231c34' },
        graveyard: { name: 'Graveyard dawn', skyTop: '#241b2e', skyBottom: '#8a5a62', ground: '#3a3a2e' }
    };
    const hex = v => /^#[0-9a-f]{6}$/i.test(v || '') ? String(v).toLowerCase() : '';
    const worldDefault = () => Object.assign({ preset: 'memphis', health: 100 }, H.WORLDS.memphis);
    const worldFix = w => {
        const o = w && typeof w === 'object' ? w : {}, preset = H.WORLDS[o.preset] ? o.preset : 'memphis', base = H.WORLDS[preset];
        return { preset, skyTop: hex(o.skyTop) || base.skyTop, skyBottom: hex(o.skyBottom) || base.skyBottom, ground: hex(o.ground) || base.ground, health: num(o.health, 100, 1, 100) };
    };

    /* the map: eight areas, each doing one job in the game and holding one objective */
    const AREAS = () => [
        { id: 'studio', name: 'The Underground Studio', about: 'Home base: write and edit beats, record the mixtape, keep the rack.', kind: 'studio', open: 0, sigil: '', pay: 0, col: '#5a4a8a', final: false, objective: { kind: '', name: '' } },
        { id: 'strip', name: 'The Strip', about: 'Hub: producers, errands, equipment and the people who book shows.', kind: 'hub', open: 0, sigil: '', pay: 0, col: '#b08a3a', final: false, objective: { kind: 'track', name: 'Track 1 - Strip Sessions' } },
        { id: 'club', name: 'The Blacklight Club', about: 'Saturday DJ gigs: pick three tracks and read the crowd for cash and respect.', kind: 'gig', open: 0, sigil: '', pay: 90, col: '#6a3a9a', final: false, objective: { kind: 'track', name: 'Track 2 - Blacklight Nights' } },
        { id: 'graveyard', name: 'The Graveyard', about: 'Secrets and hidden sigils; the tape sounds different after midnight.', kind: 'quest', open: 0, sigil: '', pay: 0, col: '#6a7a4a', final: false, objective: { kind: 'track', name: 'Track 3 - Bones and Tape' } },
        { id: 'chapel', name: 'The Chapel', about: 'Lore, rare presets and story events behind the organ.', kind: 'quest', open: 0, sigil: '', pay: 0, col: '#9a8a5a', final: false, objective: { kind: 'track', name: 'Track 4 - Organ Loft' } },
        { id: 'rooftop', name: 'Rooftop Cypher', about: 'Open-air battles over the city; the crowd wants bass and percussion.', kind: 'battle', open: 12, sigil: '', pay: 0, col: '#8a4a3a', final: false, objective: { kind: 'track', name: 'Track 5 - Rooftop Cypher' } },
        { id: 'radio', name: 'The Radio Tower', about: 'Dead air, old transmitters and the frequency nobody is supposed to find.', kind: 'quest', open: 20, sigil: '', pay: 0, col: '#4a6a7a', final: false, objective: { kind: 'track', name: 'Track 6 - Dead Frequency' } },
        { id: 'north', name: 'North Memphis', about: 'The main storyline: the last battle, where every sigil is checked.', kind: 'battle', open: 40, sigil: 'sixfold_seal', pay: 0, col: '#3a2a4a', final: true, objective: { kind: 'seal', name: 'The Sixth Seal - final track' } }
    ];

    const RIVALS = () => [
        { id: 'phantom', name: 'DJ Phantom', area: 'graveyard', style: 'horror samples, distorted drums', reward: { cash: 120, respect: 8 }, sigil: '', look: 'man_old', sex: 'm', role: 'stand', body: 'tall', outfit: 'shirt' },
        { id: 'reverend', name: 'The Reverend', area: 'chapel', style: 'organ, slow beats', reward: { cash: 100, respect: 8 }, sigil: '', look: 'man_old', sex: 'm', role: 'stand', body: 'average', outfit: 'suit' },
        { id: 'cemetery', name: "Lil' Cemetery", area: 'rooftop', style: 'heavy bass and percussion', reward: { cash: 140, respect: 10 }, sigil: 'serpent_groove', look: 'boy', sex: 'm', role: 'stand', body: 'short', outfit: 'tshirt' },
        { id: 'ghost', name: 'The Memphis Ghost', area: 'club', style: 'tape-worn, soulful textures', reward: { cash: 180, respect: 14 }, sigil: 'sixfold_seal', look: 'man_guard', sex: 'm', role: 'stand', body: 'athletic', outfit: 'suit' },
        { id: 'static', name: 'DJ Static', area: 'radio', style: 'noise, radio static, broken tape', reward: { cash: 160, respect: 12 }, sigil: 'dead_frequency', look: 'man_worker', sex: 'm', role: 'stand', body: 'slim', outfit: 'shirt' },
        { id: 'warden', name: 'The Warden', area: 'north', style: 'everything at once', reward: { cash: 260, respect: 20 }, sigil: 'sixfold_seal', look: 'man_guard', sex: 'm', role: 'stand', body: 'heavy', outfit: 'suit' }
    ];

    const SIGILS = () => [
        { id: 'grave_mark', name: 'Grave Mark', unlocks: 'Distorted drum kit, Graveyard Growl bass', how: 'Cemetery quest', place: 'The Graveyard' },
        { id: 'red_eye', name: 'Red Eye', unlocks: 'Horror and ambient samples, Chapel Choir', how: 'Chapel quest', place: 'The Chapel' },
        { id: 'sixfold_seal', name: 'The Sixfold Seal', unlocks: 'The sixth instrument layer: a second keys part', how: 'Beat The Memphis Ghost at the club', place: 'The Blacklight Club' },
        { id: 'black_candle', name: 'Black Candle', unlocks: 'Ambient and pad presets', how: 'Club reputation milestone (30 respect)', place: 'The Blacklight Club' },
        { id: 'serpent_groove', name: 'Serpent Groove', unlocks: 'Funk bass, Serpent kit, Funk Clav', how: 'Win a beat battle', place: 'The Strip' },
        { id: 'dead_frequency', name: 'Dead Frequency', unlocks: 'Radio Static and Dead Frequency tape', how: 'Hidden studio quest', place: 'The Underground Studio' }
    ];

    H.defaults = () => ({ ver: H.VER, world: worldDefault(), areas: AREAS(), rivals: RIVALS(), sigils: SIGILS() });

    const list = (v, d) => Array.isArray(v) ? v : d;   // an explicit [] stays empty so validate can report it

    H.fix = c => {
        const d = H.defaults(), o = c && typeof c === 'object' ? clone(c) : {};
        const out = { ver: H.VER, world: worldFix(o.world) };
        out.areas = list(o.areas, d.areas).map((a, i) => ({
            id: txt(a.id || 'area' + i, 24).replace(/[^a-z0-9_]/gi, '') || 'area' + i,
            name: txt(a.name, 28) || 'Area ' + (i + 1),
            about: txt(a.about, 140),
            kind: H.KINDS.includes(a.kind) ? a.kind : 'hub',
            open: num(a.open, 0, 0, 999),
            sigil: txt(a.sigil, 24),
            pay: num(a.pay, 0, 0, 9999),
            col: /^#[0-9a-f]{6}$/i.test(a.col || '') ? a.col : '#5a4a8a', skin: txt(a.skin, 32) || 'plain', poster: txt(a.poster, 32), roof: txt(a.roof, 32),
            final: !!a.final,
            objective: { kind: H.OBJECTIVE_KINDS.includes((a.objective || {}).kind) ? a.objective.kind : '', name: txt((a.objective || {}).name, 40) }
        }));
        out.rivals = list(o.rivals, d.rivals).map((r, i) => {
            const rw = r.reward || {};
            return {
                id: txt(r.id || 'rival' + i, 24).replace(/[^a-z0-9_]/gi, '') || 'rival' + i,
                name: txt(r.name, 28) || 'Rival ' + (i + 1),
                area: txt(r.area, 24),
                style: txt(r.style, 80),
                reward: { cash: num(rw.cash, 0, 0, 9999), respect: num(rw.respect, 0, 0, 999) },
                sigil: txt(r.sigil, 24),
                look: txt(r.look, 24) || ['man_old', 'woman_red', 'man_blue', 'man_guard', 'woman_green', 'man_worker'][i % 6],
                sex: r.sex === 'f' ? 'f' : 'm', role: txt(r.role, 16) || 'stand',
                body: txt(r.body, 16) || 'average', outfit: txt(r.outfit, 16) || 'tshirt'
            };
        });
        out.sigils = list(o.sigils, d.sigils).map((s, i) => ({ id: txt(s.id || 'sigil' + i, 24).replace(/[^a-z0-9_]/gi, '') || 'sigil' + i, name: txt(s.name, 28) || 'Sigil ' + (i + 1), unlocks: txt(s.unlocks, 120), how: txt(s.how, 120), place: txt(s.place, 40) }));
        /* unique ids, valid references */
        const uid = (arr, key) => { const seen = new Set(); arr.forEach((x, i) => { if (seen.has(x[key])) x[key] = x[key] + '_' + (i + 1); seen.add(x[key]); }); };
        uid(out.areas, 'id'); uid(out.rivals, 'id'); uid(out.sigils, 'id');
        const areaIds = new Set(out.areas.map(a => a.id)), sigilIds = new Set(out.sigils.map(s => s.id));
        out.areas.forEach(a => { if (a.sigil && !sigilIds.has(a.sigil)) a.sigil = ''; });
        out.rivals.forEach(r => { if (r.area && !areaIds.has(r.area)) r.area = out.areas.length ? out.areas[0].id : ''; if (r.sigil && !sigilIds.has(r.sigil)) r.sigil = ''; });
        return out;
    };

    H.content = P => { const c = P && P.sixthseal && P.sixthseal.content; return c ? H.fix(c) : H.defaults(); };
    H.set = (P, c) => { if (!P.sixthseal) P.sixthseal = {}; P.sixthseal.content = H.fix(c); return P.sixthseal.content; };
    H.reset = P => { if (P.sixthseal) delete P.sixthseal.content; return H.defaults(); };

    H.validate = c => {
        const C = H.fix(c), errors = [], warnings = [];
        if (!C.areas.length) errors.push('North Memphis needs at least one area.');
        if (!C.rivals.length) errors.push('North Memphis needs at least one rival.');
        const sigilIds = new Set(C.sigils.map(s => s.id));
        C.areas.forEach(a => {
            if (a.sigil && !sigilIds.has(a.sigil)) warnings.push(a.name + ' needs a sigil that does not exist.');
            if (!a.objective.name) warnings.push(a.name + ' has no track or seal to collect.');
        });
        C.rivals.forEach(r => { if (!C.areas.some(a => a.id === r.area)) warnings.push(r.name + ' has no area.'); });
        const finals = C.areas.filter(a => a.final);
        if (finals.length > 1) warnings.push('More than one final area: the first one ends the campaign.');
        if (!finals.length) warnings.push('No area is marked final: the last battle area ends the campaign.');
        if (!C.areas.some(a => a.kind === 'gig')) warnings.push('No gig area: DJ gigs cannot be played anywhere.');
        if (!C.areas.some(a => a.kind === 'studio')) warnings.push('No studio area: there is nowhere to make beats.');
        return { errors, warnings };
    };

    /* ---------------- the campaign: gates, tracks, sigils and the final rival ----------------
       Areas open on respect or on a sigil you have earned, each area holds one mixtape track, and the
       final area needs every objective and ends with its rival. H.simulate walks a legal route and
       fails honestly when one gate can never open. */
    H.campaign = content => {
        const C = H.fix(content), finArea = H.finalArea(C);
        const areas = C.areas.map(a => ({
            id: a.id, name: a.name, kind: a.kind, final: a === finArea, pay: a.pay,
            requires: { respect: a.open || 0, sigils: a.sigil ? [a.sigil] : [] },
            objectives: a.objective.name ? [{ id: a.id + ':' + (a.objective.kind || 'track'), kind: a.objective.kind || 'track', name: a.objective.name, area: a.id }] : [],
            rivals: C.rivals.filter(r => r.area === a.id).map(r => ({ id: r.id, name: r.name, reward: r.reward, sigil: r.sigil }))
        }));
        const objectives = areas.flatMap(a => a.objectives);
        const fin = H.finalArea({ areas });
        const finalRival = fin && fin.rivals[fin.rivals.length - 1] || null;
        return { areas, objectives, finalArea: fin ? fin.id : null, finalRival };
    };
    H.finalArea = C => { const areas = (C && C.areas) || []; return areas.find(a => a.final) || areas.slice().reverse().find(a => a.kind === 'battle') || areas[areas.length - 1] || null; };
    H.canEnter = (state, area) => (state.respect || 0) >= area.requires.respect && area.requires.sigils.every(s => (state.sigils || []).includes(s));
    H.simulate = content => {
        const camp = H.campaign(content), state = { respect: 0, cash: 0, sigils: [], objectives: [], beaten: [], won: false }, steps = [], done = new Set();
        let progress = true, guard = 0;
        while (progress && guard++ < 60) {
            progress = false;
            for (const a of camp.areas) {
                if (done.has(a.id) || !H.canEnter(state, a)) continue;
                if (a.kind === 'gig') { state.respect += 6; state.cash += a.pay || 90; steps.push({ area: a.id, what: 'gig', respect: 6, cash: a.pay || 90 }); }
                for (const r of a.rivals) {
                    state.respect += r.reward.respect || 0; state.cash += r.reward.cash || 0; state.beaten.push(r.id);
                    if (r.sigil && !state.sigils.includes(r.sigil)) state.sigils.push(r.sigil);
                    steps.push({ area: a.id, what: 'rival', rival: r.name, respect: r.reward.respect || 0, sigil: r.sigil || null });
                }
                for (const o of a.objectives) { state.objectives.push(o.id); steps.push({ area: a.id, what: o.kind, objective: o.name }); }
                if (a.final) {
                    state.won = !!camp.finalRival && state.beaten.includes(camp.finalRival.id) && state.objectives.length === camp.objectives.length;
                    steps.push({ area: a.id, what: 'final', rival: camp.finalRival ? camp.finalRival.name : '', won: state.won });
                }
                done.add(a.id); progress = true;
            }
        }
        const stuck = camp.areas.filter(a => !done.has(a.id)).map(a => ({ area: a.id, name: a.name, needs: a.requires, why: (state.sigils || []).filter(s => !a.requires.sigils.includes(s)) }));
        if (!state.won && camp.finalArea && done.has(camp.finalArea)) stuck.push({ area: camp.finalArea, name: 'Final battle', needs: { objectives: camp.objectives.length, rival: camp.finalRival ? camp.finalRival.name : null }, why: 'the final area was reached but not every objective or rival was beaten' });
        return { ok: state.won, steps, state, stuck, objectives: camp.objectives.length };
    };

    /* ---------------- the 3D North Memphis map: what the DS / N64 / PSX world engine walks around in ----------------
       Eight areas in a 4 x 2 grid. Each area gets its venue building and street furniture; a rival
       stands in its area, each track is a star, gated areas get an arch, and the final rival is the
       only enemy type 3 on the map. The player starts in the Underground Studio. */
    H.SPACING = 46;
    const hexRgb = h => [parseInt(h.slice(1, 3), 16) || 90, parseInt(h.slice(3, 5), 16) || 70, parseInt(h.slice(5, 7), 16) || 120];
    H.level = content => {
        const C = H.fix(content), objs = [], cols = 4, half = 96, W = C.world;
        if (!C.areas.length) return { half, spawn: { x: 0, z: 0 }, yaw: 180, objs: [] };
        const at = i => ({ x: (i % cols - (cols - 1) / 2) * H.SPACING, z: (Math.floor(i / cols) - .5) * (H.SPACING + 8) });
        const fin = H.finalArea(C), finalRival = fin && C.rivals.filter(r => r.area === fin.id).slice(-1)[0];
        C.areas.forEach((a, i) => {
            const p = at(i), col = hexRgb(a.col);
            objs.push({ t: 'building', x: p.x, z: p.z - 13, w: 20, d: 12, h: 8, col, skin: a.skin || 'plain', poster: a.poster || undefined, roof: a.roof || undefined });
            objs.push({ t: 'prop', id: 'lamp', x: p.x - 8, z: p.z + 8 }, { t: 'prop', id: 'sign', x: p.x + 8, z: p.z + 8 });
            if (a.kind === 'studio') objs.push({ t: 'prop', id: 'bench', x: p.x, z: p.z + 5 }, { t: 'prop', id: 'crate', x: p.x + 10, z: p.z + 4 });
            if (a.kind === 'gig') objs.push({ t: 'prop', id: 'bench', x: p.x - 5, z: p.z + 4 }, { t: 'prop', id: 'bench', x: p.x + 5, z: p.z + 4 }, { t: 'npc', x: p.x - 6, z: p.z + 1 }, { t: 'npc', x: p.x + 6, z: p.z + 1 });
            C.rivals.filter(r => r.area === a.id).forEach(r => objs.push({ t: 'npc', x: p.x + 5, z: p.z + 4, name: r.name, role: r.role || 'stand', line: r.style, look: r.look, sex: r.sex, body: r.body, outfit: r.outfit }));
            if (a.objective.name) objs.push({ t: 'star', x: p.x - 6, z: p.z + 2, name: a.objective.name });
            if (a.kind === 'quest' || a.kind === 'gig') objs.push({ t: 'health', x: p.x + 9, z: p.z + 10 });
            if (a.kind === 'battle') objs.push({ t: 'enemy', kind: 0, x: p.x - 9, z: p.z + 10 }, { t: 'enemy', kind: i % 2 ? 2 : 1, x: p.x + 10, z: p.z + 11 });
            if (a === fin) objs.push({ t: 'boss', x: p.x + 2, z: p.z + 6 });
            /* the gate is a real arch at the area entrance; its key is in the level data and the campaign */
            if (a.open > 0 || a.sigil) objs.push({ t: 'prop', id: 'lamp', x: p.x - 9, z: p.z + 13 }, { t: 'prop', id: 'lamp', x: p.x + 9, z: p.z + 13 });
        });
        const sp = at(Math.max(0, C.areas.findIndex(a => a.kind === 'studio')));
        const objectives = C.areas.filter(a => a.objective.name).map(a => {
            const p = at(C.areas.indexOf(a));
            return { id: a.id + ':' + (a.objective.kind || 'track'), kind: a.objective.kind || 'track', name: a.objective.name, area: a.id, areaName: a.name, x: p.x - 6, z: p.z + 2 };
        });
        const gates = C.areas.filter(a => a.open > 0 || a.sigil).map(a => { const p = at(C.areas.indexOf(a)); return { area: a.id, name: a.name, respect: a.open || 0, sigils: a.sigil ? [a.sigil] : [], x: p.x, z: p.z + 13 }; });
        const boss = { name: String(finalRival ? finalRival.name : 'THE WARDEN').toUpperCase().slice(0, 31), hp: 520, sh: 0, spd: 34, dmg: 14, cd: 50, burst: 2, acc: 40, score: 5000, scale: 170, range: 15, col: [220, 60, 90] };
        const etypes = [
            { name: 'static', hp: 60, sh: 0, spd: 26, dmg: 6, cd: 60, burst: 1, acc: 30, score: 100, scale: 100, range: 12, col: [120, 140, 150] },
            { name: 'northside', hp: 110, sh: 0, spd: 28, dmg: 9, cd: 50, burst: 2, acc: 35, score: 180, scale: 110, range: 12, col: [140, 80, 150] },
            { name: 'warden guard', hp: 180, sh: 0, spd: 30, dmg: 11, cd: 45, burst: 2, acc: 38, score: 260, scale: 120, range: 13, col: [90, 90, 190] },
            boss
        ];
        const weapons = [{ name: 'SIDEARM', dmg: 12, rate: 10, mag: 12, pellets: 1, reserve: 120, spread: 20, autof: 0, reload: 60 }];
        const sky = [hexRgb(W.skyTop), hexRgb(W.skyBottom)], ground = hexRgb(W.ground);
        return { half, spawn: { x: sp.x, z: sp.z + 16 }, yaw: 180, objs, objectives, gates, boss: { name: boss.name, area: fin ? fin.id : '', hp: boss.hp }, goal: objectives.length, hp: W.health, sky, ground, etypes, weapons };
    };

    H.stats = content => {
        const C = H.fix(content);
        return { areas: C.areas.length, gigs: C.areas.filter(a => a.kind === 'gig').length, rivals: C.rivals.length, sigils: C.sigils.length, objectives: C.areas.filter(a => a.objective.name).length, gates: C.areas.filter(a => a.open > 0 || a.sigil).length };
    };

    if (node) module.exports = H; else root.NRNorthMemphis = H;
})(typeof self !== 'undefined' ? self : this);
