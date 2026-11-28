// Capability map tests (offline). node ds/tests/test_caps.js
const fs = require('fs'), path = require('path');
const Caps = require('../kit/nrcaps.js'), Lim = require('../kit/nrlimits.js'), Tools = require('../kit/nrtools.js'), Tpl = require('../kit/nrtemplates.js'), Kit = require('../kit/nrkit.js');
let pass = 0, fail = 0; const out = [];
function t(name, fn) { try { fn(); pass++; out.push(['PASS', name]); } catch (e) { fail++; out.push(['FAIL', name + ': ' + e.message]); } }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const base = () => JSON.parse(fs.readFileSync(path.join(__dirname, '../examples/lakewood_run.json'), 'utf8'));
const mk = (id, o) => Tpl.apply(id, base(), Object.assign({ seed: 3 }, o || {})).project;
const find = (P, k) => Caps.list(P).find(x => x.key === k);

const PLAT = mk('platformer', { title: 'Test Land', console: 'ds' });
const STORE = mk('job_sim', { title: 'Store Shift', console: 'pc' });
const RACE = { meta: { title: 'Race Test' }, genre: 'racing', console: 'pc', race: { laps: 3, rivals: 3, players: 1, cc: 1, skill: 1 } };

t('engine detection names the real engine', () => {
    eq(Caps.engine(PLAT), 'side2d');
    eq(Caps.engine(STORE), 'arcade:store3d');
    eq(Caps.engine(RACE), 'race');
    eq(Caps.engine(null), 'none');
});
t('identity knobs exist for every project', () => {
    for (const P of [PLAT, STORE, RACE]) ['meta.title', 'meta.author', 'console', 'theme'].forEach(k => ok(find(P, k), k + ' missing'));
});
t('platformer exposes gameplay and music levers', () => {
    ok(find(PLAT, 'meta.lives'), 'lives');
    ok(find(PLAT, 'meta.titleSong'), 'title song');
    ok(find(PLAT, 'levels.0.song'), 'level song');
    ok(Caps.songs(PLAT).length > 1, 'songs ' + Caps.songs(PLAT).length);
});
t('every arcade default mode reports at least 3 levers', () => {
    const D = require('../kit/nrarcade.js').DEFAULTS;
    Object.keys(D).forEach(mode => {
        const P = { meta: { title: 'x' }, arcade: { mode, cfg: Object.assign({}, D[mode]) } };
        const g = Caps.list(P).filter(k => k.group === 'gameplay'), want = Object.keys(D[mode]).filter(k => k !== 'title' && k !== 'design').length;
        eq(g.length, want, mode + ' gameplay levers');
    });
});
t('colour levers are palette-bound', () => {
    const c = find(STORE, 'arcade.cfg.color');
    ok(c && c.domain && c.domain.palette, 'colour domain');
    const bad = Caps.set(STORE, 'arcade.cfg.color', 'red');
    ok(!bad.ok, 'plain word refused');
    ok(Caps.set(STORE, 'arcade.cfg.color', '#4ae87a').ok, 'hex accepted');
});
t('title is capped at 30 and a refusal changes nothing', () => {
    const P = JSON.parse(JSON.stringify(PLAT)), before = P.meta.title;
    const r = Caps.set(P, 'meta.title', 'x'.repeat(31));
    ok(!r.ok, '31 letters refused');
    eq(P.meta.title, before);
    ok(Caps.set(P, 'meta.title', 'Small Town').ok, 'valid title');
    eq(P.meta.title, 'Small Town');
    if (P.arcade && P.arcade.cfg) eq(P.arcade.cfg.title, 'Small Town', 'title mirrored to the game screen');
});
t('u8 lives: 9 ok, 300 refused', () => {
    const P = JSON.parse(JSON.stringify(PLAT));
    ok(Caps.set(P, 'meta.lives', 9).ok, '9');
    ok(!Caps.set(P, 'meta.lives', 300).ok, '300 refused');
    eq(P.meta.lives, 9);
});
t('song index is bounded by the real song list', () => {
    const P = JSON.parse(JSON.stringify(PLAT)), n = Caps.songs(P).length;
    ok(Caps.set(P, 'levels.0.song', n - 1).ok, 'last song');
    ok(!Caps.set(P, 'levels.0.song', n).ok, 'past the end refused');
    eq(P.levels[0].song, n - 1);
});
t('race levers use the limits set_race enforces', () => {
    const P = JSON.parse(JSON.stringify(RACE));
    ok(!Caps.set(P, 'race.laps', 0).ok, '0 laps refused');
    ok(!Caps.set(P, 'race.rivals', 4).ok, '4 rivals refused');
    ok(Caps.set(P, 'race.laps', 5).ok, '5 laps');
    eq(P.race.laps, 5);
});
t('console is an enum, not free text', () => {
    const P = JSON.parse(JSON.stringify(PLAT));
    ok(!Caps.set(P, 'console', 'dreamcast').ok, 'unknown console refused');
    ok(Caps.set(P, 'console', 'snes').ok, 'snes');
});
t('unknown key names the changeable ones', () => {
    const r = Caps.set(JSON.parse(JSON.stringify(PLAT)), 'meta.nope', 1);
    ok(!r.ok && /Changeable/.test(r.msg), r.msg);
});
t('remix is deterministic for a seed', () => {
    const A = JSON.parse(JSON.stringify(PLAT)), B = JSON.parse(JSON.stringify(PLAT));
    const ra = Caps.remix(A, { seed: 42 }), rb = Caps.remix(B, { seed: 42 });
    eq(ra.changed.length, rb.changed.length);
    eq(JSON.stringify(A), JSON.stringify(B));
});
t('remix gives a different identity', () => {
    const P = JSON.parse(JSON.stringify(PLAT)), before = P.meta.title, r = Caps.remix(P, { seed: 9 });
    ok(r.ok && r.changed.length >= 3, 'changes ' + r.changed.length);
    ok(P.meta.title !== before, 'title changed');
    ok(P.meta.title.length <= 30, 'title fits');
    ok(r.changed.some(c => c.key.indexOf('Song') > 0), 'music changed');
});
t('remix never makes a level unfinishable', () => {
    const P = JSON.parse(JSON.stringify(PLAT)); Caps.remix(P, { seed: 5 });
    P.levels.forEach((L, i) => ok(Kit.checkLevel(P, i).ok, 'level ' + i + ' still finishable'));
});
t('different seeds diverge', () => {
    const A = JSON.parse(JSON.stringify(PLAT)), B = JSON.parse(JSON.stringify(PLAT));
    Caps.remix(A, { seed: 1 }); Caps.remix(B, { seed: 2 });
    ok(JSON.stringify(A) !== JSON.stringify(B), 'seeds should differ');
});
t('remix keeps songs in range', () => {
    const P = JSON.parse(JSON.stringify(PLAT)), n = Caps.songs(P).length; Caps.remix(P, { seed: 77 });
    ok(P.meta.titleSong >= 0 && P.meta.titleSong < n, 'title song ' + P.meta.titleSong);
    P.levels.forEach(L => ok(L.song >= 0 && L.song < n, 'level song ' + L.song));
});
t('remix on a store game keeps colours legal', () => {
    const P = JSON.parse(JSON.stringify(STORE)), pal = require('../kit/nrcolor.js').PALETTE; Caps.remix(P, { seed: 4 });
    ['color', 'color2'].forEach(k => { if (k in P.arcade.cfg) ok(pal.includes(P.arcade.cfg[k]), k + ' = ' + P.arcade.cfg[k]); });
});
t('brief states engine, limits, export coverage and levers', () => {
    const b = Caps.brief(PLAT);
    ok(/engine side2d/.test(b), 'engine');
    ok(/Nintendo DS/.test(b) && /sprites/.test(b), 'hardware limits');
    ok(/Exports that exist today/.test(b), 'exports');
    ok(/Levers \(\d+\)/.test(b), 'lever count');
    ok(Caps.songs(PLAT).some(s => b.indexOf(s.name) >= 0), 'song names');
});
t('compact brief is shorter and still useful', () => {
    const full = Caps.brief(PLAT), small = Caps.brief(PLAT, { compact: true });
    ok(small.length < full.length, 'shorter');
    ok(/Changeable levers/.test(small) && /engine side2d/.test(small), 'keeps the facts');
});
t('capability tools are registered with permissions', () => {
    const ids = { caps_list: 'read', caps_brief: 'read', caps_set: 'workspace', caps_remix: 'workspace' };
    const all = Tools.list();
    Object.keys(ids).forEach(id => { const x = all.find(y => y.id === id); ok(x, id + ' missing'); eq(x.permission, ids[id], id); });
});
const ctx = P => { const c = { P: () => P, hooks: { markDirty: () => { c.dirty = true; } } }; return c; };
t('AI can list levers and change one through the tool box', () => {
    const P = JSON.parse(JSON.stringify(PLAT)), c = ctx(P);
    const l = Tools.run('caps_list', {}, c); ok(l.ok && l.data.length > 5, 'list');
    const r = Tools.run('caps_set', { key: 'meta.titleSong', value: 0 }, c); ok(r.ok && c.dirty, 'set');
});
t('a refused tool call does not mark the project dirty', () => {
    const P = JSON.parse(JSON.stringify(PLAT)), c = ctx(P);
    const r = Tools.run('caps_set', { key: 'meta.title', value: 'y'.repeat(40) }, c);
    ok(!r.ok && !c.dirty, 'refused without dirty');
});
t('AI can remix through the tool box', () => {
    const P = JSON.parse(JSON.stringify(PLAT)), c = ctx(P);
    const r = Tools.run('caps_remix', { seed: 12 }, c);
    ok(r.ok && r.data.changed.length >= 3 && c.dirty, 'remix');
});
t('caps_brief tool returns the text', () => {
    const r = Tools.run('caps_brief', {}, ctx(JSON.parse(JSON.stringify(PLAT))));
    ok(r.ok && /Levers/.test(r.msg) && r.msg.length > 200, 'brief');
});

t('a template records the console it was built for', () => {
    eq(mk('job_sim', { console: 'pc' }).console, 'pc');
    eq(mk('platformer', { console: 'snes' }).console, 'snes');
    ok(!/does not export to/.test(Caps.brief(mk('job_sim', { console: 'pc' }))), 'no console warning for a real match');
});
t('optional engine slots are refused, not turned into the string null', () => {
    const P = JSON.parse(JSON.stringify(STORE)), k = Caps.list(P).find(x => x.type === 'null');
    ok(k, 'store has an optional slot');
    const r = Caps.set(P, k.key, 'x'); ok(!r.ok, 'refused'); eq(k.value, null);
});
t('remix changes a title that already fills 30 letters', () => {
    const P = JSON.parse(JSON.stringify(PLAT)); P.meta.title = 'A'.repeat(30);
    Caps.remix(P, { seed: 3 });
    ok(P.meta.title !== 'A'.repeat(30) && P.meta.title.length <= 30, 'title ' + JSON.stringify(P.meta.title));
    ok(/Deluxe|Remix|After Hours|Midnight Cut|Pocket Edition|Arcade Cut|Director|Turbo/.test(P.meta.title), 'suffix kept');
});
t('capability domains are the same arrays nrlimits exports', () => {
    const d = k => Caps.find(RACE, k).domain;
    ['laps', 'rivals', 'players', 'cc', 'skill'].forEach(k => { const x = d('race.' + k); eq(x.min, Lim.RACE[k][0], k + ' min'); eq(x.max, Lim.RACE[k][1], k + ' max'); });
    eq(JSON.stringify(Caps.find(PLAT, 'meta.lives').domain), JSON.stringify({ min: Lim.SIDE2D.lives[0], max: Lim.SIDE2D.lives[1] }));
});
t('the race tool clamps to exactly those limits', () => {
    const P = mk('kart_racing', { console: 'pc' }), c = ctx(P);
    Tools.run('set_race', { laps: 99, rivals: 9, players: 9, cc: 9, skill: 0 }, c);
    eq(P.race.laps, Lim.RACE.laps[1]); eq(P.race.rivals, Lim.RACE.rivals[1]);
    eq(P.arcade.cfg.players, Lim.RACE.players[1]); eq(P.arcade.cfg.cc, Lim.RACE.cc[1]); eq(P.arcade.cfg.skill, Lim.RACE.skill[0]);
    ok(!Caps.set(JSON.parse(JSON.stringify(RACE)), 'race.laps', Lim.RACE.laps[1] + 1).ok, 'map refuses one past the limit');
    ok(Caps.set(JSON.parse(JSON.stringify(RACE)), 'race.laps', Lim.RACE.laps[1]).ok, 'map accepts the limit');
});
t('keyword mode (no model) can remix and explain the levers', () => {
    ok(Tools.route('remix my game').some(x => x.tool === 'caps_remix'), 'remix route');
    ok(Tools.route('what can I change in this game').some(x => x.tool === 'caps_brief'), 'brief route');
});

t('each engine is named and exposes its own levers', () => {
    const BR = mk('crafting_sim', { console: 'ds' }), GOD = mk('god_sim', { console: 'ds' }), SIG = mk('music_maker', { console: 'ds' }), PZ = mk('minigames', { console: 'ds' }), FG = mk('fighting', { console: 'ds' });
    eq(Caps.engine(BR), 'bracelet'); eq(Caps.engine(GOD), 'godsim'); eq(Caps.engine(SIG), 'music'); eq(Caps.engine(PZ), 'puzzle'); eq(Caps.engine(FG), 'fight');
    [BR, GOD, SIG, PZ, FG].forEach((P, i) => {
        const ks = Caps.list(P); ok(ks.filter(k => k.group === 'identity').length >= 3, 'engine ' + i + ' identity levers');
        ok(ks.filter(k => k.group === 'gameplay').length >= 2, 'engine ' + i + ' gameplay levers');
        ok(Caps.brief(P).indexOf('engine ' + Caps.engine(P)) >= 0, 'brief names the engine');
    });
});
t('bracelet limits are the ones the packer writes', () => {
    const P = mk('crafting_sim', { console: 'ds' });
    ok(!Caps.set(P, 'bracelet.cfg.days', 0).ok, '0 days refused');
    ok(Caps.set(P, 'bracelet.cfg.days', 255).ok, '255 days');
    ok(!Caps.set(P, 'bracelet.cfg.startMoney', 700).ok, 'u16 cents refused');
    ok(Caps.set(P, 'bracelet.cfg.startMoney', 655.35).ok, 'u16 cents');
    ok(!Caps.set(P, 'bracelet.cfg.title', 'x'.repeat(32)).ok, '31 letters');
    ok(require('../kit/nrbracelet.js').build(P).stats.beads > 0, 'packer accepts it');
});
t('god sim pace must stay positive', () => {
    const P = mk('god_sim', { console: 'ds' });
    ok(!Caps.set(P, 'godsim.cfg.pace', 0).ok, '0 refused');
    ok(Caps.set(P, 'godsim.cfg.pace', 1000).ok, '1000');
    ok(require('../kit/nrgodsim.js').build(P).stats.stages === 12, 'packer accepts it');
});
t('sigil ranges match pack/unpack', () => {
    const P = mk('music_maker', { console: 'ds' }), S = require('../kit/nrsigil.js');
    ok(!Caps.set(P, 'sigil.bpm', 241).ok, '241 bpm refused');
    ok(Caps.set(P, 'sigil.bpm', 240).ok, '240 bpm');
    ok(!Caps.set(P, 'sigil.kit', 4).ok, 'kit 4 refused');
    ok(Caps.set(P, 'sigil.kit', 3).ok, 'kit 3');
    ok(!Caps.set(P, 'sigil.chainlen', 17).ok, '17 patterns refused');
    ok(S.unpack(S.pack(P.sigil)).ok === 0, 'packed project reloads');
    Caps.remix(P, { seed: 6 });
    ok(S.unpack(S.pack(P.sigil)).ok === 0, 'remixed project still reloads');
});
t('puzzle limits are what the PZCF section clamps', () => {
    const P = mk('minigames', { console: 'ds' });
    ok(!Caps.set(P, 'puzzle.match3.w', 3).ok, '3 columns refused');
    ok(Caps.set(P, 'puzzle.match3.w', 12).ok, '12 columns');
    ok(!Caps.set(P, 'puzzle.match3.moves', 0).ok, '0 moves refused');
    ok(!Caps.set(P, 'puzzle.match3.goal', 99).ok, '99 goal refused');
    ok(Caps.set(P, 'puzzle.match3.goal', 65535).ok, 'u16 goal');
    ok(!Caps.set(P, 'puzzle.bracelet.pattern', 'zigzag').ok, 'unknown pattern refused');
    ok(Kit.buildDSPuzzle(P).block.length > 0, 'packer accepts it');
});
t('fight limits are what the FGCF section clamps', () => {
    const P = mk('fighting', { console: 'ds' });
    ok(!Caps.set(P, 'fight.fighters.0.hp', 19).ok, '19 hp refused');
    ok(Caps.set(P, 'fight.fighters.0.hp', 400).ok, '400 hp');
    ok(!Caps.set(P, 'fight.fighters.0.power', 2.1).ok, 'power 2.1 refused');
    ok(!Caps.set(P, 'fight.fighters.0.name', 'x'.repeat(16)).ok, '15 letter name');
    ok(Caps.set(P, 'fight.fighters.0.name', 'Steve').ok, 'name');
});
t('level width resizes the map instead of corrupting it', () => {
    const P = mk('platformer', { console: 'ds' }), L = P.levels[0];
    ok(Caps.set(P, 'levels.0.w', 200).ok, 'resize');
    eq(L.w, 200); eq(L.map.length, 200 * L.h);
    ok(L.objects.every(o => o.x < 200), 'objects inside');
    ok(Kit.checkLevel(P, 0).ok, 'still finishable');
});
t('remixLevel only keeps arrangements the checker proves', () => {
    const P = mk('platformer', { console: 'ds' });
    const r = Caps.remixLevel(P, 0, { seed: 11 });
    ok(r.ok, r.msg); ok(r.changed.length > 0, 'moved ' + r.changed.length);
    ok(r.check && r.check.ok, 'checker said ok');
    ok(Kit.checkLevel(P, 0).ok, 'level on the project is still finishable');
    ok(!Caps.remixLevel(P, 99).ok, 'missing level refused');
});
t('caps_remix_level tool moves things and marks the project dirty', () => {
    const P = mk('platformer', { console: 'ds' }), c = ctx(P);
    const r = Tools.run('caps_remix_level', { level: 1, seed: 4 }, c);
    ok(r.ok && c.dirty, r.msg);
    ok(Kit.checkLevel(P, 1).ok, 'level 1 finishable');
});


t('skate levers are the SKCF clamps', () => {
    const P = mk('trick_sports', { console: 'pc' });
    eq(Caps.engine(P), 'arcade:skate');
    ok(!Caps.set(P, 'arcade.cfg.seconds', 9).ok, '9 seconds refused');
    ok(Caps.set(P, 'arcade.cfg.seconds', 300).ok, '300 seconds');
    ok(!Caps.set(P, 'arcade.cfg.gravity', 0).ok, '0 gravity refused');
    ok(Caps.set(P, 'arcade.cfg.gravity', 1).ok, 'gravity 1');
    ok(!Caps.set(P, 'arcade.cfg.spot', 3).ok, 'park 3 refused');
    ok(Caps.set(P, 'arcade.cfg.spot', 2).ok, 'park 2');
    ok(Kit.buildDSSkate(P).block.length > 0, 'packer accepts it');
});


t('world levers resize maps and clamp player stats', () => {
    const P = { meta: { title: 'World Test' }, genre: 'action_adventure', console: 'ds', levels: [], songs: [], world: { player: { hp: 5, attack: 1, speed: 1.4 }, items: [], maps: [{ id: 'm1', name: 'Town', w: 16, h: 12, view: 'topdown', tileset: 'side', song: 0, ground: new Array(192).fill(1), over: new Array(192).fill(0), entities: [] }] } };
    eq(Caps.engine(P), 'world');
    ok(Caps.set(P, 'world.player.hp', 255).ok, 'u8 hp');
    ok(!Caps.set(P, 'world.player.hp', 256).ok, '256 refused');
    ok(Caps.set(P, 'world.maps.0.w', 40).ok, 'map width');
    eq(P.world.maps[0].w, 40); eq(P.world.maps[0].ground.length, 40 * 12);
});

out.forEach(r => console.log(r[0] + ' ' + r[1]));
console.log(`capability map tests ${pass} pass ${fail} fail`);
process.exitCode = fail ? 1 : 0;
