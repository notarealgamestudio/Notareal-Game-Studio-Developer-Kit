/* test_content3d.js - the 3D game's content: people (male/female, editable), drivable cars, tools (guns,
 * trampolines) and power-up objects with assignable abilities. Runs from ds/tools: node ../tests/test_content3d.js */
const A = require('../kit/nrarcade.js');
const SB = require('../kit/nr3d_sandbox.js');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const level = (objs, spawn) => ({ half: 40, spawn: spawn || { x: 0, z: 0 }, objs: objs });
const game = (objs, cfg, spawn) => A.create('sandbox3d', Object.assign({ hero: 'austin', enemies: 0, enemyTypes: ['walker'] }, cfg || {}, { level3d: level(objs, spawn) }), { seed: 5 });

t('people come as male and female looks you can tell apart', () => {
    ok(SB.CAST.length >= 8, 'expected at least 8 people, got ' + SB.CAST.length);
    ok(new Set(SB.CAST_IDS).size === SB.CAST.length, 'look ids must be unique');
    const women = SB.CAST.filter(c => c.sex === 'f'), men = SB.CAST.filter(c => c.sex === 'm');
    ok(women.length >= 3 && men.length >= 3, 'both sexes are represented: ' + women.length + ' female, ' + men.length + ' male');
    for (const c of SB.CAST) {
        ok(c.style && c.style.sex === c.sex, c.id + ' keeps its sex in the look');
        ok(c.name && c.line && SB.roleInfo(c.role).id === c.role, c.id + ' needs a name, a line and a known job');
    }
    ok(women.every(c => c.style.hairStyle === 'long' || c.style.hairStyle === 'ponytail' || c.style.hairStyle === 'bun' || c.style.hairStyle === 'curly' || c.style.skirt), 'the women read as women');
    ok(women.some(c => c.style.skirt), 'at least one woman wears a skirt');
    ok(men.every(c => c.style.bulk >= 1 || c.style.height <= .8), 'the men keep a broader build');
    ok(SB.ROLES.length >= 3 && SB.roleInfo('nope').id === 'wander', 'jobs are listed and unknown ones fall back');
});

t('cars: several styles, every one drivable', () => {
    ok(SB.CARS.length >= 6, 'expected at least 6 car styles, got ' + SB.CARS.length);
    ok(new Set(SB.CAR_IDS).size === SB.CARS.length, 'style ids must be unique');
    for (const c of SB.CARS) {
        ok(c.speed > 0 && c.accel > 0 && c.handling > 0, c.id + ' must be drivable (speed, acceleration, handling)');
        ok(c.w > 1 && c.l > 2 && c.h > .5, c.id + ' needs a real size');
        ok(Array.isArray(c.body) && c.body.length === 3, c.id + ' needs a body colour');
    }
    ok(SB.carInfo('nope').id === 'sedan', 'an unknown style falls back to the sedan');
});

t('tools: guns with ammo and a trampoline that bounces', () => {
    ok(SB.TOOLS.length >= 4, 'expected several tools');
    const guns = SB.TOOLS.filter(x => x.kind === 'gun');
    ok(guns.length >= 3, 'several guns, got ' + guns.length);
    for (const g of guns) ok(g.ammo > 0 && g.rate > 0 && g.spd > 0, g.id + ' needs ammo, a fire rate and a bullet speed');
    const tramp = SB.toolInfo('trampoline');
    ok(tramp.kind === 'bounce' && tramp.power > 8, 'the trampoline kicks the player up');
    ok(SB.toolInfo('nope').id === 'pistol', 'an unknown tool falls back to the pistol');
});

t('power-ups: presets with real abilities you can assign', () => {
    ok(SB.POWERUPS.length >= 6, 'expected at least 6 power-ups, got ' + SB.POWERUPS.length);
    ok(new Set(SB.POWERUP_IDS).size === SB.POWERUPS.length, 'power-up ids must be unique');
    for (const w of SB.POWERUPS) { ok(w.name && w.about && Array.isArray(w.colour), w.id + ' needs a name, a description and a colour'); ok(w.secs === 0 || w.secs >= 5, w.id + ' needs a usable time'); }
    ok(SB.powerInfo('nope').id === 'speed', 'an unknown ability falls back to the first preset');
});

t('the level builder objects become people, cars, tools and power-ups', () => {
    const w = SB.fromLevel(level([
        { t: 'npc', x: 1, z: 2, look: 'woman_red', sex: 'f', role: 'shop', name: 'Mia', line: 'Hi!' },
        { t: 'car', x: 3, z: 4, style: 'kart', col: [1, 2, 3], yaw: 1 },
        { t: 'tool', x: 5, z: 6, tool: 'pistol' },
        { t: 'tool', x: 7, z: 8, tool: 'trampoline' },
        { t: 'powerup', x: 9, z: 10, power: 'shield' }
    ]), {});
    ok(w.npcs.length === 1 && w.npcs[0].name === 'Mia' && w.npcs[0].role === 'shop', 'the person keeps its edits');
    ok(w.cars.length === 1 && w.cars[0].style === 'kart' && w.cars[0].col[2] === 3, 'the car keeps its style and colour');
    ok(w.tools.length === 1 && w.tools[0].tool === 'pistol', 'the gun is a pickup');
    ok(w.pads.length === 1 && w.pads[0].power === SB.toolInfo('trampoline').power, 'the trampoline is a pad');
    ok(w.powers.length === 1 && w.powers[0].power === 'shield', 'the power-up keeps its ability');
});

t('a person stands in the game, walks and talks', () => {
    const g = game([{ t: 'npc', x: 0, z: 6, look: 'woman_green', sex: 'f', role: 'wander', name: 'Ana', line: 'Hi there!' }]);
    ok(g.s.npcs.length === 1, 'one person in the world');
    const n = g.s.npcs[0];
    ok(n.name === 'Ana' && n.sex === 'f' && n.act.style.sex === 'f', 'the person keeps the edited name and sex');
    const x0 = n.x, z0 = n.z;
    let walked = 0;
    for (let i = 0; i < 240; i++) { g.step({}); walked = Math.max(walked, Math.hypot(n.x - x0, n.z - z0)); }
    ok(walked > .3, 'she walks her patch, ' + walked.toFixed(2) + 'm from where she started');
    /* walk up to her: she stops, turns and says the line she was given */
    let said = '';
    g.s.p.x = n.x; g.s.p.z = n.z - 1.4;
    for (let i = 0; i < 30; i++) { g.step({}); if (g.s.msg) said = g.s.msg; }
    ok(said.indexOf('Ana: Hi there!') >= 0, 'walking up to her makes her say her line, got "' + said + '"');
    ok(n.spd === 0, 'she stops to talk');
});

t('walk up to a car, drive it, get out', () => {
    const g = game([{ t: 'car', x: 0, z: 2, style: 'sedan' }]);
    g.step({ x: true });
    ok(g.s.drive && g.s.drive.st.id === 'sedan', 'X next to the car gets in');
    const c = g.s.drive, x0 = c.x, z0 = c.z;
    for (let i = 0; i < 90; i++) g.step({ ArrowUp: true });
    ok(Math.hypot(c.x - x0, c.z - z0) > 2, 'the car drives, moved ' + Math.hypot(c.x - x0, c.z - z0).toFixed(2) + 'm');
    ok(Math.abs(g.s.p.x - c.x) < .01 && Math.abs(g.s.p.z - c.z) < .01, 'the player rides in it');
    g.step({ v: true });
    ok(g.s.driveCam === 'hood', 'V switches the car to the first-person hood camera');
    g.step({}); g.step({ v: true });
    ok(g.s.driveCam === 'bumper', 'V again gives the low bumper camera');
    g.step({}); g.step({ v: true });
    ok(g.s.driveCam === 'chase', 'V returns to the third-person chase camera');
    for (let i = 0; i < 40; i++) g.step({ ArrowUp: true, ArrowRight: true, c: true });
    ok(c.drift > 0, 'holding C through a turn charges a drift');
    g.step({ ArrowUp: true });
    ok(c.boost > 0, 'releasing C fires the mini-turbo');
    g.step({}); g.step({ x: true });
    ok(!g.s.drive, 'X gets out');
    ok(Math.hypot(g.s.p.x - c.x, g.s.p.z - c.z) > 1, 'the player is put beside the car');
});

t('a picked-up gun shoots and drops an enemy', () => {
    const g = game([{ t: 'tool', x: 0, z: 0, tool: 'pistol' }, { t: 'enemy', x: 0, z: 5, kind: 'walker' }], { enemies: 1 });
    g.step({});
    ok(g.s.weapon && g.s.weapon.id === 'pistol' && g.s.weapon.ammo > 0, 'walking over the pistol arms the player');
    const e = g.s.en[0];
    g.step({ x: true });
    ok(g.s.pShots.length > 0, 'X fires a bullet');
    for (let i = 0; i < 60 && !e.dead; i++) g.step({});
    ok(e.dead === 1, 'the bullet drops the walker');
    ok(g.s.weapon.ammo < SB.toolInfo('pistol').ammo, 'firing spends ammo');
});

t('a trampoline bounces the player', () => {
    const g = game([{ t: 'tool', x: 0, z: 0, tool: 'trampoline' }]);
    g.s.p.y = 3; g.s.p.vy = -4; g.s.p.ground = false;
    let top = 0;
    for (let i = 0; i < 90; i++) { g.step({}); top = Math.max(top, g.s.p.y); }
    ok(top > 3.5, 'the pad should throw the player above the drop height, peak ' + top.toFixed(2));
    ok(SB.toolInfo('trampoline').power > 20, 'the trampoline kicks harder than a normal jump');
});

t('power-up objects grant the ability they were given', () => {
    const g = game([{ t: 'powerup', x: 0, z: 0, power: 'speed' }]);
    g.step({});
    ok(g.s.power && g.s.power.id === 'speed', 'the speed power-up is on');
    ok(g.s.power.t > 5, 'it lasts a while');
    const g2 = game([{ t: 'powerup', x: 0, z: 0, power: 'shield' }, { t: 'enemy', x: 1.2, z: 0, kind: 'walker' }], { enemies: 1 });
    const hp = g2.s.health;
    for (let i = 0; i < 40; i++) g2.step({});
    ok(g2.s.health === hp, 'the shield keeps the player unhurt, health ' + g2.s.health + ' of ' + hp);
    const g3 = game([{ t: 'powerup', x: 0, z: 0, power: 'life' }], { lives: 2 });
    g3.step({});
    ok(g3.s.lives === 3, 'the extra life is added, lives ' + g3.s.lives);
    const g4 = game([{ t: 'powerup', x: 0, z: 0, power: 'freeze' }, { t: 'enemy', x: 4, z: 0, kind: 'walker' }], { enemies: 1 });
    const ex = g4.s.en[0].x;
    for (let i = 0; i < 60; i++) g4.step({});
    ok(Math.abs(g4.s.en[0].x - ex) < .01, 'frozen enemies stay put');
});

t('the whole map draws with people, cars, tools and power-ups', () => {
    const g = game([{ t: 'npc', x: 1, z: 3, look: 'man_blue' }, { t: 'car', x: 4, z: 2, style: 'police' }, { t: 'tool', x: 2, z: 1, tool: 'rifle' }, { t: 'powerup', x: 3, z: 3, power: 'jump' }, { t: 'tool', x: 5, z: 5, tool: 'trampoline' }]);
    g.step({});
    const calls = { n: 0 };
    const ctx = new Proxy({ canvas: { width: 320, height: 240 } }, {
        get(o, k) { if (k in o) return o[k]; if (k === 'measureText') return () => ({ width: 6 }); if (/^create/.test(String(k))) return () => ({ addColorStop() { } }); if (k === 'getImageData') return () => ({ data: new Uint8ClampedArray(4) }); return () => { calls.n++; }; },
        set(o, k, v) { o[k] = v; return true; }
    });
    g.draw(ctx);
    ok(calls.n > 8, 'the frame drew, ' + calls.n + ' calls');
});

t('a placed object and a person wearing a built character draw in the 3D game', () => {
    const S = require('../kit/nrsprite3d.js');
    const lamp = S.defaultObject('lamp', 'Lamp'), heroModel = S.defaultModel('biped', 'Hero', 'm_hero');
    const lv = level([{ t: 'model', model: lamp.id, x: 3, z: 2, yaw: .4, scale: 1 }, { t: 'npc', x: 1, z: 4, look: 'man_blue', model: heroModel.id }]);
    lv.models = {}; lv.models[lamp.id] = lamp; lv.models[heroModel.id] = heroModel;
    const g = A.create('sandbox3d', { hero: 'austin', enemies: 0, level3d: lv }, { seed: 9 });
    g.step({});
    ok(g.s.modelList.length === 1 && g.s.modelList[0].model.name === 'Lamp', 'the map hands the placed model to the engine');
    ok(g.s.npcs.length === 1 && g.s.npcs[0].act.style.model && g.s.npcs[0].act.style.model.id === heroModel.id, 'the person wears the built character');
    const calls = { n: 0 };
    const ctx = new Proxy({ canvas: { width: 320, height: 240 } }, {
        get(o, k) { if (k in o) return o[k]; if (k === 'measureText') return () => ({ width: 6 }); if (/^create/.test(String(k))) return () => ({ addColorStop() { } }); if (k === 'getImageData') return () => ({ data: new Uint8ClampedArray(4) }); return () => { calls.n++; }; },
        set(o, k, v) { o[k] = v; return true; }
    });
    g.draw(ctx);
    ok(calls.n > 8, 'the frame drew with the built models, ' + calls.n + ' calls');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
