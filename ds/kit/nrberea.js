/* Berea tools: Appalachian post-collapse RPG data + simulation (factions, settlement, government, quests, regions, creatures, cybernetics).
 * Pure data and rules so designers can edit and verify a campaign. Runtime hook: survival_rpg template -> P.berea. */
(function (root) {
    'use strict';
    const B = {};
    const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
    function rng(seed) { let s = (seed >>> 0) || 1; return () => (s = (Math.imul(s, 1664525) + 1013904223) >>> 0) / 4294967296; }
    /* ---------------- character systems */
    B.SPECIAL = [['STR', 'Strength', 'melee damage, carry weight'], ['PER', 'Perception', 'detection, aimed-shot accuracy'], ['END', 'Endurance', 'health, radiation resist'], ['CHA', 'Charisma', 'speech, barter, settlement leadership'], ['INT', 'Intelligence', 'skill points, hacking, science'], ['AGI', 'Agility', 'action points, stealth'], ['LCK', 'Luck', 'criticals, loot quality']];
    B.SKILLS = [['guns', 'Guns', 'PER'], ['melee', 'Melee', 'STR'], ['explosives', 'Explosives', 'PER'], ['lockpick', 'Lockpick', 'PER'], ['science', 'Science', 'INT'], ['repair', 'Repair', 'INT'], ['medicine', 'Medicine', 'INT'], ['survival', 'Survival', 'END'], ['speech', 'Speech', 'CHA'], ['barter', 'Barter', 'CHA'], ['sneak', 'Sneak', 'AGI'], ['leadership', 'Leadership', 'CHA']].map(a => ({ id: a[0], n: a[1], stat: a[2], cap: 100 }));
    B.PERKS = []; B.SKILLS.forEach(sk => [25, 50, 75].forEach((lv, i) => B.PERKS.push({ id: sk.id + (i + 1), skill: sk.id, lvl: lv, n: sk.n + ' ' + ['Apprentice', 'Expert', 'Master'][i], rank: i + 1 })));
    B.REP_TAGS = ['Hero of the Holler', 'Merciful', 'Ruthless', 'Trader', 'Scavenger', 'Peacemaker', 'Warlord', 'Doctor', 'Builder', 'Spy'];
    B.xpFor = lv => Math.round(100 * Math.pow(lv, 1.55)); B.MAXLV = 30;
    B.levelUp = c => { let lv = c.level || 1, xp = c.xp || 0, gained = 0; while (lv < B.MAXLV && xp >= B.xpFor(lv + 1)) { lv++; gained += 5 + Math.floor(((c.special || {}).INT || 5) / 2); } return { level: lv, skillPoints: gained }; };
    /* ---------------- factions: 6 axes */
    B.AXES = ['trust', 'fear', 'respect', 'trade', 'military', 'political'];
    B.FACTIONS = [
        { id: 'holler', n: 'Moonlight Holler Settlers', about: 'Your home settlement: farmers, musicians and scavengers.', ideal: 'community' },
        { id: 'ridge', n: 'Ridge Militia', about: 'Hillside militia holding the passes.', ideal: 'strength' },
        { id: 'college', n: 'College Remnant', about: 'Berea College scholars keeping science alive.', ideal: 'knowledge' },
        { id: 'traders', n: 'Kentucky Caravans', about: 'Trade caravans linking every settlement.', ideal: 'commerce' },
        { id: 'preachers', n: 'Hollow Congregation', about: 'Faith community with strict codes and strong aid.', ideal: 'faith' },
        { id: 'raiders', n: 'Red Creek Raiders', about: 'Raiders who tax the roads.', ideal: 'dominance' },
        { id: 'machine', n: 'Old Arsenal Machines', about: 'Surviving robot networks guarding military depots.', ideal: 'order' },
        { id: 'miners', n: 'Deep Seam Union', about: 'Miners with coal, metal and a grudge.', ideal: 'labor' }];
    B.RELATIONS = {}; (function () { const f = B.FACTIONS.map(x => x.id), r = {}; f.forEach(a => { r[a] = {}; f.forEach(b => { r[a][b] = a === b ? 100 : 0; }); });
        const set = (a, b, v) => { r[a][b] = v; r[b][a] = v; };
        set('holler', 'ridge', 40); set('holler', 'college', 30); set('holler', 'traders', 50); set('holler', 'preachers', 35); set('holler', 'raiders', -80); set('holler', 'machine', -40); set('holler', 'miners', 30);
        set('ridge', 'college', 10); set('ridge', 'traders', 20); set('ridge', 'preachers', 45); set('ridge', 'raiders', -90); set('ridge', 'machine', -50); set('ridge', 'miners', 15);
        set('college', 'traders', 30); set('college', 'preachers', -35); set('college', 'raiders', -60); set('college', 'machine', 25); set('college', 'miners', 20);
        set('traders', 'preachers', 10); set('traders', 'raiders', -40); set('traders', 'machine', -20); set('traders', 'miners', 45);
        set('preachers', 'raiders', -70); set('preachers', 'machine', -60); set('preachers', 'miners', 25);
        set('raiders', 'machine', -30); set('raiders', 'miners', -50); set('machine', 'miners', -35); B.RELATIONS = r; })();
    B.newRep = () => { const o = {}; B.FACTIONS.forEach(f => { o[f.id] = {}; B.AXES.forEach(a => { o[f.id][a] = 0; }); }); return o; };
    /* an action on one faction ripples to the others by their relationship (allies share, enemies mirror at 1/3) */
    B.repChange = (rep, faction, axis, delta) => { if (!rep[faction] || !B.AXES.includes(axis)) return rep; rep[faction][axis] = clamp(rep[faction][axis] + delta, -100, 100);
        for (const f of B.FACTIONS) { if (f.id === faction) continue; const k = B.RELATIONS[faction][f.id] / 100; if (Math.abs(k) < .15) continue; rep[f.id][axis] = clamp(rep[f.id][axis] + Math.round(delta * k * .35), -100, 100); } return rep; };
    B.standing = (rep, id) => { const r = rep[id]; return Math.round((r.trust * 1.2 + r.respect + r.trade * .6 + r.military * .6 + r.political * .6 - Math.max(0, r.fear) * .3) / 4); };
    B.attitude = v => v >= 50 ? 'devoted' : v >= 20 ? 'friendly' : v > -20 ? 'neutral' : v > -50 ? 'hostile' : 'enemy';
    /* ---------------- regions, maps, travel */
    B.REGIONS = [{ id: 'holler', n: 'Moonlight Holler', danger: 1, faction: 'holler' }, { id: 'town', n: 'Berea Town', danger: 2, faction: 'college' }, { id: 'ridge', n: 'Pine Mountain Ridge', danger: 3, faction: 'ridge' }, { id: 'creek', n: 'Red Creek Flats', danger: 4, faction: 'raiders' }, { id: 'seam', n: 'Deep Seam Mines', danger: 4, faction: 'miners' }, { id: 'arsenal', n: 'Blue Grass Arsenal', danger: 5, faction: 'machine' }, { id: 'chapel', n: 'Hollow Chapel Valley', danger: 2, faction: 'preachers' }, { id: 'crossing', n: 'Kentucky River Crossing', danger: 3, faction: 'traders' }];
    B.MAP_KINDS = ['village', 'farm', 'ruin', 'cave', 'bunker', 'camp', 'bridge', 'church', 'mine', 'depot', 'forest', 'lake'];
    B.buildMaps = seed => { const r = rng(seed || 7), maps = [], pre = ['Old', 'Broken', 'Hidden', 'Sunken', 'Burnt', 'Quiet', 'Rusted', 'Gray', 'Lost', 'High'], nouns = { village: 'Row', farm: 'Farmstead', ruin: 'Ruins', cave: 'Cave', bunker: 'Bunker', camp: 'Camp', bridge: 'Bridge', church: 'Chapel', mine: 'Shaft', depot: 'Depot', forest: 'Woods', lake: 'Shore' };
        B.REGIONS.forEach((rg, ri) => { const n = 4 + Math.floor(r() * 3); for (let i = 0; i < n; i++) { const k = B.MAP_KINDS[Math.floor(r() * B.MAP_KINDS.length)]; maps.push({ id: rg.id + '_' + i, region: rg.id, kind: k, n: pre[Math.floor(r() * pre.length)] + ' ' + nouns[k], w: 24 + Math.floor(r() * 24), h: 24 + Math.floor(r() * 24), exits: [], settleSite: false, danger: clamp(rg.danger + Math.floor(r() * 3) - 1, 1, 5), loot: Math.round(1 + r() * 4) }); } });
        const by = {}; maps.forEach(m => (by[m.region] = by[m.region] || []).push(m));
        const link = (a, b) => { if (!a.exits.includes(b.id)) a.exits.push(b.id); if (!b.exits.includes(a.id)) b.exits.push(a.id); };
        Object.values(by).forEach(l => { for (let i = 1; i < l.length; i++) link(l[i - 1], l[i]); if (l.length > 3) link(l[0], l[l.length - 1]); });
        B.REGIONS.forEach((rg, i) => { const a = by[rg.id][0], b = by[B.REGIONS[(i + 1) % B.REGIONS.length].id][0]; link(a, b); }); link(by.holler[0], by.ridge[0]); link(by.town[0], by.crossing[0]);
        maps.filter(m => ['village', 'farm', 'camp', 'ruin'].includes(m.kind)).slice(0, 12).forEach(m => { m.settleSite = true; }); by.holler[0].settleSite = true; by.holler[0].home = true; return maps; };
    B.path = (maps, from, to) => { const mp = {}; maps.forEach(m => { mp[m.id] = m; }); const q = [[from]], seen = { [from]: 1 }; while (q.length) { const p = q.shift(), c = p[p.length - 1]; if (c === to) return p; for (const e of (mp[c] || { exits: [] }).exits) if (!seen[e]) { seen[e] = 1; q.push(p.concat(e)); } } return null; };
    B.travel = (maps, from, to) => { const p = B.path(maps, from, to); if (!p) return { ok: false }; const mp = {}; maps.forEach(m => { mp[m.id] = m; }); let hours = 0, risk = 0; for (let i = 1; i < p.length; i++) { hours += 1 + (mp[p[i]].region !== mp[p[i - 1]].region ? 2 : 0); risk += mp[p[i]].danger; } return { ok: true, path: p, hours, risk }; };
    /* ---------------- physical 3D world compiled from the edited map + NPC tables ---------------- */
    B.hash = s => { let h = 2166136261; s = String(s || ''); for (let i = 0; i < s.length; i++) { h ^= s.charCodeAt(i); h = Math.imul(h, 16777619); } return h >>> 0; };
    /* Build one playable 3D map from P.berea. Every field the editor exposes has a physical effect:
       map name/region (HUD + palette), w/h (bounds), kind (buildings, props, enemy mix), danger (enemy count),
       loot (crates), settleSite (extra homes, well, market), exits (walk-up gates that travel), and NPC rows
       (who is on the map, where they stand, what they say / sell / give / follow). */
    B.world = (project, mapId) => {
        let b = project && project.berea ? project.berea : project;
        if (!b || !b.cfg) b = B.defaults();
        const seed = (b.cfg && b.cfg.seed) || 7;
        const maps = Array.isArray(b.maps) && b.maps.length ? b.maps : B.buildMaps(seed);
        const srcNpcs = Array.isArray(b.npcs) && b.npcs.length ? b.npcs : B.buildNPCs(seed);
        const regions = Array.isArray(b.regions) && b.regions.length ? b.regions : B.REGIONS;
        const factions = Array.isArray(b.factions) && b.factions.length ? b.factions : B.FACTIONS;
        const home = maps.find(m => m.home) || maps.find(m => m.settleSite) || maps[0];
        const map = maps.find(m => m.id === mapId) || home;
        const region = regions.find(r => r.id === map.region) || { id: map.region, n: map.region || 'The hills', danger: 1, faction: 'holler' };
        const faction = factions.find(f => f.id === region.faction) || factions[0] || { id: region.faction, n: 'Settlers' };
        const kind = String(map.kind || 'village').toLowerCase();
        const spanX = clamp(Math.round((Number(map.w) || 36) * 2), 16, 168), spanZ = clamp(Math.round((Number(map.h) || 36) * 2), 16, 168);
        const halfX = spanX / 2, halfZ = spanZ / 2, danger = clamp(Math.round(Number(map.danger) || 1), 1, 5);
        const r = rng((seed * 131 + B.hash(map.id) + 17) >>> 0), props = [], rocks = [], trees = [], crates = [], exits = [];
        const add = (x, z, w, d, h, col, k, name, extra) => { const p = Object.assign({ x, z, w, d, h, col, kind: k || 'wall', name: name || '', x0: x - w / 2, x1: x + w / 2, z0: z - d / 2, z1: z + d / 2 }, extra || {}); props.push(p); return p; };
        const style = { holler: [116, 104, 74], town: [126, 112, 86], ridge: [94, 108, 88], creek: [132, 92, 66], seam: [90, 84, 80], arsenal: [100, 106, 108], chapel: [118, 112, 100], crossing: [96, 112, 116] };
        const base = style[region.id] || [114, 104, 80], accent = [Math.min(240, base[0] + 34), Math.min(240, base[1] + 24), Math.min(240, base[2] + 12)];
        /* map edge: a low post ring makes the edited width and height visible underfoot */
        for (let i = 0; i < 16; i++) { const a = i / 16 * Math.PI * 2; add(Math.cos(a) * halfX * .97, Math.sin(a) * halfZ * .97, 1.2, 1.2, 1.1, base, 'post', 'Boundary'); }
        const solidAt = (x, z, rad) => props.some(p => !p.pass && x > p.x0 - rad && x < p.x1 + rad && z > p.z0 - rad && z < p.z1 + rad);
        let start = { x: 0, z: halfZ * .72, yaw: Math.PI };
        const freeSpot = (x, z, rad, minStart) => { for (let i = 0; i < 80; i++) { const a = i * 2.399, rr = i * .7; const px = x + Math.cos(a) * rr, pz = z + Math.sin(a) * rr; if (Math.abs(px) < halfX - 2 && Math.abs(pz) < halfZ - 2 && !solidAt(px, pz, rad) && Math.hypot(px - start.x, pz - start.z) > (minStart || 0)) return { x: px, z: pz }; } return { x: 0, z: 0 }; };
        const safeStart = freeSpot(0, halfZ * .72, 1.2, 0); if (!solidAt(safeStart.x, safeStart.z, .8)) start = { x: safeStart.x, z: safeStart.z, yaw: Math.PI };
        /* layout by kind; every kind reads differently in 3D */
        if (map.settleSite) {
            for (let i = 0; i < 4; i++) { const a = i / 4 * Math.PI * 2 + .4; add(Math.cos(a) * halfX * .4, Math.sin(a) * halfZ * .4, Math.min(7, halfX * .34), Math.min(6, halfZ * .3), 3 + r() * 1.4, accent, 'house', ['Home', 'Cabin', 'Longhouse', 'Steading'][i]); }
            add(0, 0, 1.7, 1.7, 1.2, [110, 118, 124], 'well', 'Settlement well', { pass: 1 });
            add(halfX * .58, -halfZ * .08, 3.2, 2.2, 1.3, [150, 126, 84], 'stall', 'Market stall');
        }
        if (kind === 'farm') {
            add(-halfX * .32, -halfZ * .14, Math.min(11, halfX * .5), Math.min(9, halfZ * .36), 4.4, [126, 88, 62], 'barn', 'Barn');
            add(halfX * .34, -halfZ * .28, 3.4, 3.4, 6, [158, 154, 140], 'silo', 'Silo');
            for (let i = 0; i < 4; i++) add(-halfX * .38 + (i % 2) * halfX * .26, halfZ * .12 + Math.floor(i / 2) * halfZ * .25, Math.min(9, halfX * .25), Math.min(6, halfZ * .18), .18, i % 2 ? [92, 126, 58] : [124, 108, 62], 'field', 'Field', { pass: 1 });
            add(halfX * .42, halfZ * .3, 2.6, 2.6, 2.4, [142, 112, 74], 'shed', 'Tool shed');
        } else if (kind === 'ruin') {
            for (let i = 0; i < 9; i++) { const x = (r() - .5) * spanX * .7, z = (r() - .5) * spanZ * .7; add(x, z, 2.2 + r() * 4, 1 + r() * 3, 1 + r() * 3.2, [104, 100, 94], 'ruin', 'Broken wall'); }
            add(0, -halfZ * .18, Math.min(8, halfX * .3), Math.min(8, halfZ * .3), 5.5, [114, 108, 98], 'ruin', 'Old tower');
        } else if (kind === 'cave') {
            add(0, -halfZ * .62, Math.min(12, halfX * .52), Math.min(7, halfZ * .28), 4.6, [64, 62, 58], 'cavemouth', 'Cave mouth');
            for (let i = 0; i < 12; i++) { const a = i / 12 * Math.PI * 2; rocks.push({ x: Math.cos(a) * halfX * .56, z: Math.sin(a) * halfZ * .52, s: .9 + r() * 1.4 }); }
        } else if (kind === 'bunker' || kind === 'depot') {
            add(-halfX * .12, -halfZ * .4, Math.min(14, halfX * .62), Math.min(8, halfZ * .34), 4.8, [96, 100, 108], 'bunker', kind === 'depot' ? 'OLD DEPOT' : 'VAULT 77', { vault: 1, id: 'vault' });
            add(halfX * .5, halfZ * .1, Math.min(7, halfX * .3), Math.min(7, halfZ * .28), 3.8, [110, 104, 92], 'warehouse', 'Warehouse');
            for (let i = 0; i < 3; i++) add(-halfX * .5 + i * halfX * .18, halfZ * .42, 3.4, 3.4, 2.4, i % 2 ? [120, 94, 64] : [94, 106, 100], 'container', 'Container');
            add(halfX * .58, -halfZ * .52, 2.4, 2.4, 7, [104, 108, 104], 'tower', 'Watch tower');
        } else if (kind === 'camp') {
            for (let i = 0; i < 5; i++) { const a = i / 5 * Math.PI * 2; add(Math.cos(a) * halfX * .38, Math.sin(a) * halfZ * .38, 4.8, 4.8, 2.4, [112, 82, 60], 'tent', 'Tent'); }
            add(0, 0, 2.2, 2.2, .5, [210, 120, 58], 'fire', 'Campfire', { pass: 1 });
            add(0, -halfZ * .38, Math.min(9, halfX * .36), Math.min(7, halfZ * .3), 3.4, [86, 62, 54], 'tent', 'Chief tent');
        } else if (kind === 'bridge') {
            add(0, 0, spanX * .92, Math.min(5, halfZ * .2), .18, [122, 108, 86], 'bridge', 'Bridge', { pass: 1 });
            add(0, -halfZ * .28, spanX * .94, Math.min(7, halfZ * .24), .1, [70, 104, 120], 'water', 'Creek', { pass: 1 });
            add(-halfX * .46, 0, 3.2, 3.2, 4.2, [112, 102, 88], 'gate', 'West gate');
            add(halfX * .46, 0, 3.2, 3.2, 4.2, [112, 102, 88], 'gate', 'East gate');
        } else if (kind === 'church') {
            add(0, -halfZ * .18, Math.min(10, halfX * .44), Math.min(13, halfZ * .48), 5.2, [138, 132, 116], 'chapel', 'Chapel');
            add(0, halfZ * .05, 2.4, 2.4, 7, [150, 144, 126], 'steeple', 'Steeple');
            for (let i = 0; i < 8; i++) add(-halfX * .4 + (i % 4) * halfX * .26, halfZ * .28 + Math.floor(i / 4) * halfZ * .18, 1.1, .7, 1.3, [122, 116, 106], 'grave', 'Grave', { pass: 1 });
        } else if (kind === 'mine') {
            add(0, -halfZ * .58, Math.min(11, halfX * .46), Math.min(7, halfZ * .28), 4.4, [70, 66, 62], 'mine', 'Mine shaft');
            for (let i = 0; i < 4; i++) add(-halfX * .3 + i * halfX * .2, -halfZ * .22, 1.1, 1.1, 4.8, [110, 88, 64], 'beam', 'Support beam');
            add(halfX * .34, halfZ * .18, 3.4, 2.4, 1.6, [118, 112, 100], 'cart', 'Ore cart');
        } else if (kind === 'forest') {
            for (let i = 0; i < 22; i++) { const x = (r() - .5) * spanX * .86, z = (r() - .5) * spanZ * .86; if (!solidAt(x, z, 1) && Math.hypot(x - start.x, z - start.z) > 7) trees.push({ x, z, s: .8 + r() * 1.3 }); }
            add(halfX * .18, -halfZ * .12, Math.min(7, halfX * .3), Math.min(6, halfZ * .26), 3.2, [116, 92, 66], 'cabin', 'Ranger cabin');
        } else if (kind === 'lake') {
            add(halfX * .42, 0, spanX * .42, spanZ * .66, .08, [66, 104, 124], 'water', 'Lake', { pass: 1 });
            add(halfX * .48, 0, 3, spanZ * .42, .16, [124, 106, 80], 'dock', 'Dock', { pass: 1 });
            add(-halfX * .42, -halfZ * .2, Math.min(8, halfX * .32), Math.min(7, halfZ * .28), 3.4, [122, 100, 72], 'cabin', 'Shore cabin');
        } else {
            for (let i = 0; i < 5; i++) { const a = i / 5 * Math.PI * 2 + .3; add(Math.cos(a) * halfX * .42, Math.sin(a) * halfZ * .42, Math.min(7, halfX * .3), Math.min(6, halfZ * .26), 3 + r() * 1.4, accent, 'house', ['House', 'Store', 'Workshop', 'Inn', 'Hearth'][i]); }
            if (!map.settleSite) add(0, 0, 1.5, 1.5, 1.1, [108, 116, 120], 'well', 'Well', { pass: 1 });
        }
        /* crates follow the edited loot rating */
        const crateN = clamp(Math.round(Number(map.loot) || 2), 1, 5);
        for (let i = 0; i < crateN; i++) { const p = freeSpot((r() - .5) * spanX * .7, (r() - .5) * spanZ * .7, .8, 2.5); crates.push({ x: p.x, z: p.z, open: false, id: map.id + '_c' + i, tier: clamp(Math.round(danger / 2), 1, 3) }); }
        /* rocks and trees by kind */
        const rockN = /cave|mine|ridge|arsenal/.test(kind) ? 18 : (kind === 'lake' ? 8 : 10), treeN = /forest|holler|farm|chapel/.test(kind) ? 20 : 8;
        for (let i = 0; i < rockN + treeN; i++) { const x = (r() - .5) * spanX * .88, z = (r() - .5) * spanZ * .88; if (solidAt(x, z, 1) || Math.hypot(x - start.x, z - start.z) < 7) continue; if (i < rockN) rocks.push({ x, z, s: .7 + r() * 1.2 }); else trees.push({ x, z, s: .7 + r() * 1.2 }); }
        /* assign every edited NPC to a map in their edited region, and mark the role anchors for the story */
        const byRegion = {}, ix = {}; maps.forEach(m => (byRegion[m.region] = byRegion[m.region] || []).push(m));
        const allNpcs = srcNpcs.map((src, i) => {
            const n = Object.assign({}, src), rid = n.region || region.id, list = byRegion[rid] && byRegion[rid].length ? byRegion[rid] : maps;
            const k = ix[rid] || 0; ix[rid] = k + 1;
            n.id = n.id || ('n' + i); n.n = n.n || 'Settler'; n.region = rid; n._map = (list[k % list.length] || map).id; n.face = 0;
            return n;
        });
        const roleOf = re => allNpcs.find(n => !n.storyRole && re.test(String(n.role || '')));
        const setRole = (re, role) => { const n = roleOf(re); if (n) n.storyRole = role; return n; };
        setRole(/guard|sheriff|militia|watch|soldier/, 'raid');
        const vaultMap = maps.find(m => /bunker|depot/.test(String(m.kind || '').toLowerCase()));
        if (vaultMap) setRole(/medic|doctor|nurse|healer|surgeon/, 'chip');
        setRole(/scavenger|smuggler|drunk|musician|hunter/, 'key');
        if (!allNpcs.some(n => n.storyRole === 'raid')) { const q = allNpcs.find(n => n.questGiver) || allNpcs[0]; if (q) q.storyRole = 'raid'; }
        const mapNpcs = allNpcs.filter(n => n._map === map.id), npcCount = mapNpcs.length;
        mapNpcs.forEach((n, i) => {
            const ring = Math.min(halfX, halfZ) * (npcCount > 7 ? .5 : .34);
            let at = null;
            for (let k = 0; k < 64 && !at; k++) { const a = (i / Math.max(1, npcCount)) * Math.PI * 2 + k * .31, rad = ring + (k % 4) * 1.3; const x = Math.cos(a) * rad, z = Math.sin(a) * rad; if (!solidAt(x, z, 1.1) && Math.hypot(x - start.x, z - start.z) > 2.5) at = { x, z }; }
            n.x = at ? at.x : 0; n.z = at ? at.z : halfZ * .2; n.face = Math.atan2(-n.x, -n.z);
        });
        /* citizen safety nets: the dog and the map's named landmarks */
        const vault = props.find(p => p.vault), ruins = props.find(p => p.kind === 'ruin'), tent = props.find(p => p.kind === 'tent');
        const craterOn = danger >= 4 && /cave|mine|bunker|depot|arsenal/.test(kind);
        const crater = craterOn ? { x: -halfX * .48, z: -halfZ * .48, r: Math.min(halfX, halfZ) * .18 } : { x: 0, z: 0, r: 0 };
        const places = { town: { x: 0, z: 0 }, camp: tent ? { x: tent.x, z: tent.z } : { x: -halfX * .4, z: -halfZ * .4 }, vault: vault ? { x: vault.x, z: vault.z } : { x: 0, z: 0 }, ruins: ruins ? { x: ruins.x, z: ruins.z } : { x: start.x + 5, z: start.z - 5 }, crater };
        const dogSpot = freeSpot(places.ruins.x - 4, places.ruins.z + 5, .8, 3);
        /* exits become physical gates on the edited map edge; each names its destination */
        const ids = Array.from(new Set((map.exits || []).filter(id => id !== map.id && maps.some(m => m.id === id)))).slice(0, 16);
        ids.forEach((id, i) => {
            const target = maps.find(m => m.id === id), a = ids.length === 1 ? -Math.PI / 2 : i / ids.length * Math.PI * 2 - Math.PI / 2;
            const ex = { x: Math.cos(a) * halfX * .88, z: Math.sin(a) * halfZ * .88, to: id, n: target.n, i };
            exits.push(ex); add(ex.x, ex.z, 2.8, 1.2, .9, [142, 118, 76], 'exit', target.n, { exit: id, id: 'exit_' + i, pass: 1 });
        });
        /* danger drives the population; the kinds pick the creatures */
        const spawns = [], spawnCount = clamp(Math.round(4 + danger * 3.2 + (kind === 'camp' ? 2 : 0)), 4, 30);
        const enemyType = () => {
            const x = r();
            if (danger >= 5 && x < .16) return 'mutant';
            if (kind === 'camp' && danger >= 4 && x > .87) return 'chief';
            if (kind === 'ruin' || kind === 'church') return x < .55 ? 'ghoul' : x < .8 ? 'dog' : 'raider';
            if (kind === 'forest' || kind === 'lake') return x < .38 ? 'dog' : x < .66 ? 'scorpion' : x < .86 ? 'raider' : 'ghoul';
            if (kind === 'cave' || kind === 'mine') return x < .45 ? 'ghoul' : x < .7 ? 'scorpion' : 'raider';
            return x < .42 ? 'raider' : x < .62 ? 'dog' : x < .8 ? 'scorpion' : 'ghoul';
        };
        for (let i = 0; i < 120 && spawns.length < spawnCount; i++) {
            const x = (r() - .5) * spanX * .78, z = (r() - .5) * spanZ * .78;
            if (Math.hypot(x - start.x, z - start.z) < 10 || solidAt(x, z, 1.2)) continue;
            if (mapNpcs.some(n => Math.hypot(n.x - x, n.z - z) < 4) || exits.some(e => Math.hypot(e.x - x, e.z - z) < 6)) continue;
            spawns.push({ type: enemyType(), x, z });
        }
        const marks = [['START', start], ['TOWN', places.town]].concat(vault ? [['VAULT', places.vault]] : []).concat(exits.map(e => [String(e.n).slice(0, 11).toUpperCase(), e]));
        return { B: props, places, rocks, trees, crates, npcs: mapNpcs, allNpcs, npcById: allNpcs.reduce((o, n) => (o[n.id] = n, o), {}), exits, spawns, start, dog: dogSpot, bounds: { x0: -halfX, z0: -halfZ, x1: halfX, z1: halfZ }, map, region, faction, maps, ground: base, accent, hasVault: !!vault, mapMarks: marks, isBerea: true };
    };
    /* ---------------- settlement */
    B.STRUCTURES = [['hut', 'Shelter', 'housing', 20, { house: 4 }], ['cabin', 'Cabin', 'housing', 60, { house: 8 }], ['longhouse', 'Longhouse', 'housing', 140, { house: 16 }], ['garden', 'Garden', 'food', 25, { food: 6, jobs: 1 }], ['farm', 'Farm plot', 'food', 70, { food: 16, jobs: 3 }], ['smoke', 'Smokehouse', 'food', 90, { food: 10, jobs: 2 }], ['well', 'Well', 'water', 40, { water: 14 }], ['purifier', 'Water purifier', 'water', 160, { water: 40, jobs: 1 }], ['generator', 'Generator', 'power', 120, { power: 20 }], ['solar', 'Solar array', 'power', 260, { power: 40 }], ['workshop', 'Workshop', 'industry', 110, { jobs: 4, parts: 6 }], ['forge', 'Forge', 'industry', 180, { jobs: 5, parts: 12 }], ['clinic', 'Clinic', 'service', 150, { jobs: 3, health: 12, morale: 4 }], ['school', 'Schoolhouse', 'service', 130, { jobs: 2, morale: 5, skill: 1 }], ['tavern', 'Tavern', 'service', 100, { jobs: 3, morale: 10 }], ['stage', 'Music stage', 'service', 90, { jobs: 2, morale: 12 }], ['church', 'Chapel', 'service', 80, { jobs: 1, morale: 8 }], ['market', 'Market stalls', 'trade', 100, { jobs: 4, trade: 10 }], ['depot', 'Caravan depot', 'trade', 220, { jobs: 5, trade: 25 }], ['wall', 'Palisade wall', 'defense', 90, { defense: 12 }], ['gate', 'Gatehouse', 'defense', 140, { defense: 18, jobs: 2 }], ['tower', 'Watch tower', 'defense', 110, { defense: 15, jobs: 1 }], ['turret', 'Auto turret', 'defense', 260, { defense: 30, power: -4 }], ['barracks', 'Barracks', 'defense', 200, { defense: 14, jobs: 4, house: 6 }], ['armory', 'Armory', 'defense', 170, { defense: 10, jobs: 2 }], ['lab', 'Science lab', 'science', 300, { jobs: 4, tech: 1, power: -6 }], ['library', 'Library', 'science', 160, { jobs: 2, tech: 1, morale: 3 }], ['radio', 'Radio tower', 'science', 240, { jobs: 2, political: 4, power: -3 }], ['hall', 'Town hall', 'government', 200, { jobs: 3, political: 8 }], ['court', 'Courthouse', 'government', 280, { jobs: 3, legit: 8 }], ['jail', 'Jail', 'government', 120, { jobs: 2, order: 8 }], ['garage', 'Vehicle garage', 'industry', 210, { jobs: 3, parts: 5 }]].map(a => ({ id: a[0], n: a[1], cat: a[2], cost: a[3], fx: a[4] }));
    B.GRID = [8, 8];
    B.newSettlement = (name, siteMap) => ({ name: name || 'Moonlight Holler', site: siteMap || 'holler_0', plots: [], pop: 6, morale: 60, gold: 120, food: 40, water: 30, power: 0, parts: 20, day: 1, stage: 1, influence: 0, legit: 50, policies: [], defenseHist: [], routes: [], log: [], structures: B.STRUCTURES });
    B.totals = S => { const t = { house: 6, food: 0, water: 0, power: 0, parts: 0, jobs: 0, defense: 4, morale: 0, health: 0, trade: 0, tech: 0, political: 0, legit: 0, order: 0 }; const list = (S && S.structures) || B.STRUCTURES; for (const p of S.plots) { const st = list.find(x => x.id === p.id); if (!st) continue; for (const k in st.fx) t[k] = (t[k] || 0) + st.fx[k]; } return t; };
    B.place = (S, id, x, y) => { const st = ((S && S.structures) || B.STRUCTURES).find(s => s.id === id); if (!st) return { ok: false, msg: 'Unknown structure.' }; if (x < 0 || y < 0 || x >= B.GRID[0] || y >= B.GRID[1]) return { ok: false, msg: 'Off the grid.' }; if (S.plots.some(p => p.x === x && p.y === y)) return { ok: false, msg: 'Plot taken.' }; if (S.gold < st.cost) return { ok: false, msg: 'Need ' + st.cost + ' caps.' }; if (S.plots.length >= 64) return { ok: false, msg: 'Settlement is full.' }; S.gold -= st.cost; S.plots.push({ id, x, y }); return { ok: true }; };
    B.demolish = (S, x, y) => { const i = S.plots.findIndex(p => p.x === x && p.y === y); if (i < 0) return { ok: false }; const st = ((S && S.structures) || B.STRUCTURES).find(s => s.id === S.plots[i].id); if (!st) return { ok: false }; S.gold += Math.floor(st.cost * .4); S.plots.splice(i, 1); return { ok: true }; };
    B.SETTLE_EVENTS = [['visitors', 'Traveler seeks shelter', { pop: 2 }], ['drought', 'Dry spell', { water: -12, morale: -3 }], ['harvest', 'Bumper harvest', { food: 20, morale: 4 }], ['fight', 'Brawl in the tavern', { morale: -4 }], ['sick', 'Fever spreads', { pop: -1, morale: -5 }], ['raid', 'Raiders probe the wall', { raid: 1 }], ['festival', 'Barn dance', { morale: 8 }], ['trader', 'Caravan stops by', { gold: 40 }], ['breakdown', 'Generator breakdown', { power: -10 }], ['robots', 'Stray robots near the fence', { raid: 2 }]];
    B.settleDay = (S, seed) => { const r = rng((seed || 1) * 977 + S.day), t = B.totals(S), notes = []; S.day++;
        S.food += t.food - S.pop * 1.5 + (S.policies.includes('rationing') ? S.pop * .4 : 0); S.water += t.water - S.pop; S.parts += t.parts; S.power = t.power;
        const workers = Math.min(S.pop, t.jobs), idle = S.pop - workers; S.gold += workers * 3 + t.trade + S.routes.reduce((a, rt) => a + rt.profit, 0) - (S.policies.includes('tax_low') ? 0 : -S.pop);
        if (S.policies.includes('tax_low')) S.gold -= Math.floor(S.pop * .5);
        let dm = t.morale * .25 - idle * .6 + (S.food < 0 ? -6 : 1) + (S.water < 0 ? -6 : 0) + (S.policies.includes('curfew') ? -2 : 0) + (S.policies.includes('festivals') ? 2 : 0) + (S.legit - 50) * .03;
        S.morale = clamp(Math.round(S.morale + dm), 0, 100); if (S.food < 0) { S.food = 0; S.pop = Math.max(1, S.pop - 1); notes.push('Hunger: someone left.'); } if (S.water < 0) { S.water = 0; S.morale = clamp(S.morale - 4, 0, 100); }
        if (S.pop < t.house && S.morale >= 55 && S.food > S.pop * 3 && r() < .35) { S.pop++; notes.push('A newcomer joined.'); } if (S.morale < 25 && S.pop > 2 && r() < .3) { S.pop--; notes.push('Despair: someone left.'); }
        S.influence += Math.round(t.political * .5 + S.pop * .05); S.legit = clamp(S.legit + (S.morale > 60 ? 1 : S.morale < 35 ? -2 : 0) * (S.policies.includes('free_press') ? 1.2 : 1) + t.legit * .05, 0, 100);
        let ev = null; if (r() < .38) { const e = B.SETTLE_EVENTS[Math.floor(r() * B.SETTLE_EVENTS.length)]; ev = e[0]; notes.push(e[1]); const fx = e[2]; if (fx.pop) S.pop = Math.max(1, S.pop + fx.pop); if (fx.morale) S.morale = clamp(S.morale + fx.morale, 0, 100); if (fx.food) S.food += fx.food; if (fx.water) S.water += fx.water; if (fx.gold) S.gold += fx.gold; if (fx.raid) { const atk = 6 + S.day * .6 * fx.raid + r() * 8, def = t.defense + Math.min(S.pop, 10) * .8 + (S.policies.includes('militia') ? 8 : 0), held = def >= atk; S.defenseHist.push(held); notes.push(held ? 'The defenses held.' : 'Raiders broke through! Losses.'); if (!held) { S.food = Math.max(0, S.food - 12); S.gold = Math.max(0, S.gold - 30); S.pop = Math.max(1, S.pop - 1); S.morale = clamp(S.morale - 8, 0, 100); } } }
        S.stage = B.govStageFor(S); S.log = notes.concat(S.log).slice(0, 30); return { notes, event: ev }; };
    B.addRoute = (S, from, to, maps) => { const tr = B.travel(maps, from, to); if (!tr.ok) return { ok: false, msg: 'No path.' }; if (!S.plots.some(p => p.id === 'depot')) return { ok: false, msg: 'Needs a caravan depot.' }; if (S.routes.length >= 6) return { ok: false, msg: 'Route limit.' }; const profit = Math.max(2, Math.round(14 - tr.risk * 1.1 + tr.hours * .6)); S.routes.push({ from, to, hours: tr.hours, risk: tr.risk, profit }); return { ok: true, profit }; };
    B.routeRaid = (S, i, seed) => { const rt = S.routes[i]; if (!rt) return false; const r = rng((seed || 3) + i * 31 + S.day); if (r() < rt.risk * .03 - (S.plots.some(p => p.id === 'tower') ? .03 : 0)) { S.routes.splice(i, 1); return true; } return false; };
    /* ---------------- government */
    B.GOV = [{ stage: 1, n: 'Survival Camp', pop: 0 }, { stage: 2, n: 'Village Council', pop: 12 }, { stage: 3, n: 'Elected Mayor', pop: 22 }, { stage: 4, n: 'Charter Town', pop: 35 }, { stage: 5, n: 'Regional Authority', pop: 55 }, { stage: 6, n: 'Commonwealth', pop: 80 }];
    B.POLICIES = [['rationing', 'Food rationing', 'Eat less, grow slower'], ['tax_low', 'Light taxes', 'Morale up, income down'], ['curfew', 'Curfew', 'Defense up, morale down'], ['festivals', 'Festival days', 'Morale up'], ['militia', 'Citizen militia', 'Defense +8'], ['free_press', 'Free press', 'Legitimacy swings harder'], ['open_borders', 'Open borders', 'More newcomers'], ['trade_charter', 'Trade charter', 'Routes pay more']].map(a => ({ id: a[0], n: a[1], fx: a[2] }));
    B.govStageFor = S => { let st = 1; for (const g of B.GOV) if (S.pop >= g.pop && (g.stage < 3 || S.plots.some(p => p.id === 'hall')) && (g.stage < 4 || S.plots.some(p => p.id === 'court')) && (g.stage < 5 || S.plots.some(p => p.id === 'radio')) && (g.stage < 6 || S.routes.length >= 3)) st = g.stage; return st; };
    B.setPolicy = (S, id, on) => { if (!B.POLICIES.find(p => p.id === id)) return { ok: false }; if (S.stage < 2) return { ok: false, msg: 'Needs a Village Council.' }; const has = S.policies.includes(id); if (on && !has) { if (S.influence < 5) return { ok: false, msg: 'Needs 5 influence.' }; S.influence -= 5; S.policies.push(id); } if (!on && has) S.policies = S.policies.filter(x => x !== id); return { ok: true }; };
    B.election = (S, candidates, seed) => { if (S.stage < 3) return { ok: false, msg: 'Elections start at Elected Mayor.' }; const r = rng((seed || 5) + S.day), sc = candidates.map(c => ({ id: c.id, n: c.n, score: (c.charm || 50) + (c.rep || 0) * .5 + (S.legit - 50) * (c.incumbent ? .4 : -.2) + r() * 20 })).sort((a, b) => b.score - a.score); S.mayor = sc[0].id; S.legit = clamp(S.legit + 6, 0, 100); return { ok: true, winner: sc[0], results: sc }; };
    B.coup = S => { if (S.legit > 25) return false; S.legit = 40; S.mayor = 'strongman'; S.morale = clamp(S.morale - 15, 0, 100); return true; };
    /* ---------------- infected + robots + cybernetics */
    B.INFECTED = [['shamble', 'Shambler', 40, 6, 1, 'slow melee'], ['runner', 'Runner', 30, 8, 3, 'fast, weak'], ['bloat', 'Bloater', 90, 14, 1, 'explodes in spores'], ['spitter', 'Spitter', 35, 10, 2, 'ranged acid'], ['brute', 'Brute', 220, 22, 1, 'armoured charger'], ['screamer', 'Screamer', 25, 3, 2, 'calls the horde'], ['crawler', 'Crawler', 30, 7, 2, 'ambushes from vents'], ['ferals', 'Feral Hound', 45, 9, 4, 'packs'], ['alpha', 'Hive Alpha', 600, 30, 2, 'boss: commands infected']].map(a => ({ id: a[0], n: a[1], hp: a[2], dmg: a[3], spd: a[4], note: a[5] }));
    B.ROBOTS = [['scout', 'Scout Drone', 30, 6, 4, 'fast recon, calls allies'], ['guard', 'Guard Bot', 120, 14, 2, 'patrols depots'], ['turret', 'Sentry Turret', 80, 18, 0, 'fixed, hackable'], ['medic', 'Medic Bot', 60, 0, 2, 'heals machines'], ['heavy', 'Heavy Walker', 400, 35, 1, 'rocket arm'], ['overseer', 'Arsenal Overseer', 900, 40, 1, 'boss: spawns drones']].map(a => ({ id: a[0], n: a[1], hp: a[2], dmg: a[3], spd: a[4], note: a[5], hackable: a[0] !== 'overseer' }));
    B.CYBER = [['eyes', 'Optic Implant', [['t1', 'Night sight', 400], ['t2', 'Threat overlay', 900], ['t3', 'Targeting lock', 1800]]], ['arms', 'Servo Arms', [['t1', 'Grip assist', 400], ['t2', 'Power strike', 900], ['t3', 'Hydraulic fist', 1800]]], ['legs', 'Spring Legs', [['t1', 'Quiet step', 400], ['t2', 'Sprint boost', 900], ['t3', 'Wall leap', 1800]]], ['core', 'Core Filter', [['t1', 'Rad filter', 400], ['t2', 'Toxin scrub', 900], ['t3', 'Regeneration', 1800]]], ['mind', 'Neural Link', [['t1', 'Hack assist', 400], ['t2', 'Machine tongue', 900], ['t3', 'Drone command', 1800]]]].map(a => ({ id: a[0], n: a[1], tiers: a[2].map((t, i) => ({ id: t[0], n: t[1], cost: t[2], tier: i + 1 })) }));
    B.install = (c, part, tier) => { const p = B.CYBER.find(x => x.id === part); if (!p) return { ok: false, msg: 'Unknown part.' }; const t = p.tiers[tier - 1]; if (!t) return { ok: false, msg: 'No such tier.' }; c.cyber = c.cyber || {}; if ((c.cyber[part] || 0) >= tier) return { ok: false, msg: 'Already installed.' }; if ((c.cyber[part] || 0) !== tier - 1) return { ok: false, msg: 'Install the earlier tier first.' }; if (tier >= 2 && (c.skills || {}).science < 30 && !c.surgeon) return { ok: false, msg: 'Needs a surgeon or Science 30.' }; if ((c.caps || 0) < t.cost) return { ok: false, msg: 'Need ' + t.cost + ' caps.' }; const load = Object.values(c.cyber).reduce((a, b) => a + b, 0) + 1; if (load > 9) return { ok: false, msg: 'Too much hardware (humanity limit).' }; c.caps -= t.cost; c.cyber[part] = tier; c.humanity = (c.humanity == null ? 100 : c.humanity) - tier * 4; return { ok: true, humanity: c.humanity }; };
    /* ---------------- quests */
    B.MAIN = ['Wake in the Holler', 'The Hungry Winter', 'Radio Static', 'Berea College Gate', 'Ghost of the Library', 'Pine Mountain Run', 'Militia Debts', 'Red Creek Toll', 'The Caravan Pact', 'Chapel Fever', 'Into the Seam', 'The Union Strike', 'Blue Grass Arsenal', 'Overseer Handshake', 'Hive Under the Hill', 'The Cure Recipe', 'Settlement Charter', 'The First Election', 'Siege of the Holler', 'Choose the Network', 'Last Broadcast', 'After the Fall'].map((n, i) => ({ id: 'm' + (i + 1), n, act: i < 7 ? 1 : i < 15 ? 2 : 3, requires: i ? ['m' + i] : [] }));
    B.SOLUTIONS = ['combat', 'stealth', 'speech', 'science', 'barter', 'sabotage'];
    B.exampleQuests = () => [
        { id: 'q_toll', n: 'The Toll Bridge', faction: 'raiders', sol: { combat: { rep: [['raiders', 'fear', -10], ['ridge', 'respect', 8]], ok: 'You clear the bridge.' }, stealth: { skill: ['sneak', 40], rep: [['raiders', 'trust', 0]], ok: 'You slip across at night.' }, speech: { skill: ['speech', 45], rep: [['raiders', 'respect', 8]], ok: 'You talk them down to half.' }, barter: { skill: ['barter', 30], rep: [['traders', 'trade', 6]], ok: 'You pay and gain a caravan friend.' } } },
        { id: 'q_power', n: 'Power for the Clinic', faction: 'holler', sol: { science: { skill: ['science', 40], rep: [['college', 'respect', 8]], ok: 'You rewire the solar array.' }, sabotage: { skill: ['repair', 30], rep: [['machine', 'fear', 10]], ok: 'You pull power from the arsenal grid.' }, barter: { skill: ['barter', 35], rep: [['traders', 'trade', 10]], ok: 'You trade for a generator.' } } },
        { id: 'q_fever', n: 'Chapel Fever', faction: 'preachers', sol: { science: { skill: ['medicine', 45], rep: [['preachers', 'trust', 12], ['college', 'respect', 5]], ok: 'You synthesize a cure.' }, speech: { skill: ['speech', 40], rep: [['preachers', 'political', 8]], ok: 'You convince the congregation to quarantine.' }, combat: { rep: [['preachers', 'fear', 10], ['holler', 'trust', -8]], ok: 'You burn the infected ward. They hate it.' } } },
        { id: 'q_strike', n: 'Deep Seam Strike', faction: 'miners', sol: { speech: { skill: ['speech', 50], rep: [['miners', 'trust', 12], ['traders', 'trade', -4]], ok: 'You broker a deal.' }, combat: { rep: [['miners', 'fear', 12], ['traders', 'trade', 6]], ok: 'You break the strike.' }, sabotage: { skill: ['sneak', 45], rep: [['miners', 'trust', -6], ['raiders', 'respect', 6]], ok: 'You sabotage the owners.' } } },
        { id: 'q_hack', n: 'The Arsenal Door', faction: 'machine', sol: { science: { skill: ['science', 55], rep: [['machine', 'respect', 12]], ok: 'You hack the overseer.' }, combat: { rep: [['machine', 'fear', 14]], ok: 'You blast through the guard line.' }, stealth: { skill: ['sneak', 55], rep: [], ok: 'You crawl through the vent.' } } }];
    B.solveQuest = (q, c, rep, how) => { const s = q.sol[how]; if (!s) return { ok: false, msg: 'No such approach.' }; if (s.skill && ((c.skills || {})[s.skill[0]] || 0) < s.skill[1]) return { ok: false, msg: 'Needs ' + s.skill[0] + ' ' + s.skill[1] + '.' }; for (const r of s.rep) B.repChange(rep, r[0], r[1], r[2]); return { ok: true, msg: s.ok }; };
    B.ENDINGS = [{ id: 'commonwealth', n: 'The Commonwealth', need: 'Government stage 6 and 3+ allied factions' }, { id: 'network', n: 'The Network (join the machines)', need: 'Machine respect 60+, cybernetics 6+' }, { id: 'cure', n: 'The Cure', need: 'College respect 60+, Chapel trust 40+' }, { id: 'warlord', n: 'Warlord of the Ridge', need: 'Militia military 60+, Raider fear 60+' }, { id: 'caravan', n: 'Caravan King', need: 'Trade 70+ with Caravans and 4+ routes' }, { id: 'holler', n: 'Home in the Holler', need: 'Keep the Holler alive, morale 70+' }];
    B.endingFor = (S, rep, c) => { const allies = B.FACTIONS.filter(f => B.standing(rep, f.id) >= 20).length, cy = Object.values((c || {}).cyber || {}).reduce((a, b) => a + b, 0);
        if (S.stage >= 6 && allies >= 3) return B.ENDINGS[0]; if (rep.machine.respect >= 60 && cy >= 6) return B.ENDINGS[1]; if (rep.college.respect >= 60 && rep.preachers.trust >= 40) return B.ENDINGS[2]; if (rep.ridge.military >= 60 && rep.raiders.fear >= 60) return B.ENDINGS[3]; if (rep.traders.trade >= 70 && S.routes.length >= 4) return B.ENDINGS[4]; return B.ENDINGS[5]; };
    /* ---------------- NPC roster (50+) */
    B.ROLES = ['farmer', 'medic', 'scavenger', 'guard', 'trader', 'preacher', 'scholar', 'miner', 'mechanic', 'musician', 'smuggler', 'cook', 'hunter', 'engineer', 'teacher'];
    B.FIRST = ['Dolly', 'Earl', 'Junebug', 'Clyde', 'Opal', 'Hank', 'Loretta', 'Buck', 'Maybelle', 'Wade', 'Tansy', 'Cletus', 'Ivy', 'Roscoe', 'Pearl', 'Boone', 'Hattie', 'Silas', 'Verna', 'Jed', 'Nell', 'Amos', 'Daisy', 'Virgil', 'Eula'];
    B.LAST = ['Combs', 'Hensley', 'Caudill', 'Napier', 'Gabbard', 'Lakes', 'Rowland', 'Isaacs', 'Kidd', 'Dees', 'Moberly', 'Cornett', 'Hacker', 'Sparks', 'Mullins'];
    B.TRAITS = ['stubborn', 'kind', 'sly', 'brave', 'bitter', 'curious', 'devout', 'greedy', 'loyal', 'nervous'];
    B.buildNPCs = seed => { const r = rng((seed || 7) + 99), out = [], used = {}; const fid = B.FACTIONS.map(f => f.id); for (let i = 0; i < 56; i++) { let n; do { n = B.FIRST[Math.floor(r() * B.FIRST.length)] + ' ' + B.LAST[Math.floor(r() * B.LAST.length)]; } while (used[n]); used[n] = 1; const f = fid[i % fid.length]; out.push({ id: 'n' + i, n, faction: f, region: B.REGIONS.find(g => g.faction === f).id, role: B.ROLES[Math.floor(r() * B.ROLES.length)], trait: B.TRAITS[Math.floor(r() * B.TRAITS.length)], skills: { [B.SKILLS[Math.floor(r() * 12)].id]: 30 + Math.floor(r() * 50) }, companion: i < 8, vendor: i % 5 === 1, questGiver: i % 4 === 2, hp: 40 + Math.floor(r() * 60), dialogue: ['greet', 'rumor', 'quest', 'barter', 'farewell'], hair: ['short', 'long', 'bald', 'braid', 'cap'][Math.floor(r() * 5)], outfit: ['overalls', 'flannel', 'scrubs', 'leather', 'scrap armor'][Math.floor(r() * 5)] }); } return out; };
    B.THEME = { palette: { sky: [150, 170, 160], ridge: [60, 80, 64], mud: [96, 78, 56], rust: [150, 90, 50], fog: [190, 196, 186], neon: [120, 220, 150] }, fonts: 'chunky stencil + hand-lettered signs', props: ['tobacco barn', 'church steeple', 'kudzu', 'coal tipple', 'covered bridge', 'water tower', 'trailer homes', 'radio mast'], audio: { radio: ['bluegrass', 'gospel quartet', 'static drift', 'banjo march'], ambience: ['crickets', 'creek', 'wind in pines', 'distant generator'], stingers: ['fiddle sting', 'drone hum', 'church bell'] }, notes: 'Appalachian hills, fog, kudzu over ruins, hand-painted signs, bluegrass radio.' };
    /* ---------------- real-game numbers: scale the monsters, weapons and faction ranks of a campaign from a scanned RPG (kit/nrtes.js) */
    B.applyReal = (b, ref, T) => { const real = { source: (ref.source.files || []).join(' + '), infected: {}, robots: {}, weapons: [], armor: [], ladder: T.rankLadder(ref, 6), level: T.levelCurve(ref) };
        const scale = (list, bucket, start, step, mult) => list.forEach((c, i) => { const lv = start + i * step, a = T.creatureAdvice(ref, lv)[0]; if (a) bucket[c.id] = { level: lv, hp: Math.round(a.health * mult), dmg: Math.round((a.attacks[1] || 10) * mult * .6), ref: a.example }; });
        scale(B.INFECTED, real.infected, 2, 3, 1); scale(B.ROBOTS, real.robots, 4, 4, 1.15);
        [1, 3, 7].forEach(ty => [.2, .5, .85].forEach(tier => { const w = T.weaponAdvice(ref, ty, tier); if (w) real.weapons.push(w); }));
        [1, 8, 4].forEach(ty => [.2, .5, .85].forEach(tier => { const a = T.armorAdvice(ref, ty, tier); if (a) real.armor.push(a); })); b.real = real; return real; };
    B.creatures = b => { const src = (b && b.creatures) || {}; const inf = Array.isArray(src.infected) && src.infected.length ? src.infected : B.INFECTED, rob = Array.isArray(src.robots) && src.robots.length ? src.robots : B.ROBOTS;
        return { infected: inf.map(c => Object.assign({}, c, b && b.real && b.real.infected[c.id] ? { hp: b.real.infected[c.id].hp, dmg: b.real.infected[c.id].dmg, level: b.real.infected[c.id].level } : {})), robots: rob.map(c => Object.assign({}, c, b && b.real && b.real.robots[c.id] ? { hp: b.real.robots[c.id].hp, dmg: b.real.robots[c.id].dmg, level: b.real.robots[c.id].level } : {})) }; };
    /* ---------------- project build + validation */
    B.defaults = seed => ({ cfg: { title: 'Berea After the Fall', seed: seed || 7 }, special: { STR: 5, PER: 5, END: 5, CHA: 5, INT: 5, AGI: 5, LCK: 5 }, settlement: B.newSettlement('Moonlight Holler', 'holler_0'), npcOverrides: {}, quests: B.exampleQuests() });
    B.build = P => { const b = P.berea || B.defaults(); const seed = b.cfg.seed || 7;
        const maps = Array.isArray(b.maps) && b.maps.length ? b.maps : B.buildMaps(seed), npcs = Array.isArray(b.npcs) && b.npcs.length ? b.npcs : B.buildNPCs(seed);
        const factions = Array.isArray(b.factions) && b.factions.length ? b.factions : B.FACTIONS, regions = Array.isArray(b.regions) && b.regions.length ? b.regions : B.REGIONS;
        const structures = Array.isArray(b.structures) && b.structures.length ? b.structures : B.STRUCTURES, quests = Array.isArray(b.quests) ? b.quests : B.exampleQuests();
        if (b.settlement) b.settlement.structures = structures;
        return { cfg: b.cfg, maps, npcs, factions, regions, structures, quests, main: B.MAIN, creatures: B.creatures(b), cyber: Array.isArray(b.cyber) && b.cyber.length ? b.cyber : B.CYBER, stats: { maps: maps.length, regions: regions.length, npcs: npcs.length, structures: structures.length, factions: factions.length, infected: b.creatures && b.creatures.infected ? b.creatures.infected.length : B.INFECTED.length, robots: b.creatures && b.creatures.robots ? b.creatures.robots.length : B.ROBOTS.length, main: B.MAIN.length, quests: quests.length, skills: B.SKILLS.length, perks: B.PERKS.length } }; };
    B.validate = P => { const r = B.build(P), errs = [], mp = {}; r.maps.forEach(m => { mp[m.id] = m; });
        if (r.stats.maps < 30 || r.stats.maps > 50) errs.push('Map count ' + r.stats.maps + ' should be 30-50.'); if (r.stats.npcs < 50) errs.push('Need 50+ NPCs.'); if (r.stats.main !== 22) errs.push('Main story needs 22 missions.'); if (r.stats.structures < 30) errs.push('Need 30+ structures.'); if (r.stats.infected < 9) errs.push('Need 9 infected types.');
        if (r.stats.factions < 2) errs.push('Need at least 2 factions.');
        const home = r.maps.find(m => m.home); if (!home) errs.push('No home map.'); else for (const m of r.maps) if (!B.path(r.maps, home.id, m.id)) errs.push('Map unreachable: ' + m.id);
        if (r.maps.filter(m => m.settleSite).length < 3) errs.push('Need 3+ settlement sites.');
        for (const q of r.quests) { if (Object.keys(q.sol).length < 2) errs.push('Quest ' + q.id + ' needs 2+ solutions.'); for (const k in q.sol) if (!B.SOLUTIONS.includes(k)) errs.push('Quest ' + q.id + ' unknown approach ' + k); }
        for (const n of r.npcs) if (!mp[n.region + '_0']) errs.push('NPC region missing map: ' + n.id); return { ok: !errs.length, errors: errs, stats: r.stats }; };
    /* a scripted playthrough used by tests and the editor's "Run a test campaign" button */
    B.simulate = (P, days) => { const b = P.berea || B.defaults(), r = B.build(P), S = JSON.parse(JSON.stringify(b.settlement)), rep = B.newRep(), c = { level: 1, xp: 0, skills: { science: 35, speech: 45, barter: 30 }, special: b.special, caps: 3000, cyber: {} }, seed = b.cfg.seed || 7; S.gold = 3000; const lines = [];
        ['garden', 'hut', 'cabin', 'farm', 'well', 'generator', 'workshop', 'market', 'tavern', 'hall', 'tower', 'wall', 'depot', 'clinic', 'court', 'radio'].forEach((id, i) => B.place(S, id, i % 8, Math.floor(i / 8)));
        for (let d = 0; d < (days || 60); d++) { B.settleDay(S, seed); if (d === 5) B.addRoute(S, 'holler_0', 'crossing_0', r.maps); S.influence += 3; }
        r.quests.forEach(q => { const how = Object.keys(q.sol).find(k => B.solveQuest(q, c, rep, k).ok); if (how) lines.push(q.id + ':' + how); }); return { S, rep, lines, ending: B.endingFor(S, rep, c), alive: S.pop >= 1 }; };
    if (typeof module !== 'undefined') module.exports = B; else root.NRBerea = B;
})(typeof window !== 'undefined' ? window : globalThis);
