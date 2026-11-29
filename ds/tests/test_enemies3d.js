/* test_enemies3d.js - the 3D platformer enemy roster, building facades and 3D-level worlds.
 * Runs from ds/tools: node ../tests/test_enemies3d.js */
const A = require('../kit/nrarcade.js');
require('../kit/nr3d_sandbox.js');
const F = require('../kit/nrfacade.js');
const SB = A.NRSandbox;
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const keys = (o) => Object.assign({ left: false, right: false, up: false, down: false, jump: false, punch: false, slide: false }, o || {});
function mk(cfg, level) { return A.create('sandbox3d', Object.assign({ hero: 'austin', enemies: 6 }, cfg || {}, level ? { level3d: level } : {}), { seed: 11 }); }
function levelWith(objs) { return { half: 40, spawn: { x: 0, z: 0 }, objs }; }
function onlyGame(type) { const g = mk({ enemyTypes: [type], enemies: 1 }); return { g, s: g.s, e: g.s.en[0] }; }
function place(g, e) { const p = g.s.p; p.x = e.x; p.z = e.z + .05; p.y = e.y + 2; p.vx = p.vz = 0; p.vy = -6; p.ground = false; }

t('six enemy kinds with abilities', () => {
    ok(SB.ENEMIES.length === 6, 'expected 6 kinds, got ' + SB.ENEMIES.length);
    ok(new Set(SB.ENEMY_IDS).size === 6, 'ids must be unique');
    for (const E of SB.ENEMIES) { ok(E.name && E.about && E.body && E.feet, E.id + ' needs name/about/colours'); ok(typeof E.speed === 'number' && typeof E.chase === 'number', E.id + ' needs speeds'); }
    ok(SB.enemyInfo('flyer').stomp === false && SB.enemyInfo('flyer').air, 'flyer hovers and cannot be stomped');
    ok(SB.enemyInfo('spiky').stomp === false && SB.enemyInfo('spiky').spikes, 'spiker is spiked');
    ok(SB.enemyInfo('charger').dash && SB.enemyInfo('shooter').shoot && SB.enemyInfo('hopper').hop, 'dash / shoot / hop abilities');
    ok(SB.enemyInfo('nope').id === 'walker', 'unknown kind falls back to walker');
});

t('facade skins: many distinct 64x64 textures', () => {
    ok(F.list().length >= 8, 'expected at least 8 skins, got ' + F.list().length);
    ok(F.exteriors().length >= 8 && F.wallpapers().length >= 4, 'exteriors and wallpapers are both stocked');
    const sigs = new Set();
    for (const id of F.list()) {
        const tex = F.texture(id);
        ok(tex.w === 64 && tex.h === 64 && tex.data.length === 64 * 64 * 4, id + ' size');
        ok(tex.data[3] === 255, id + ' alpha');
        sigs.add(Array.from(tex.data.filter((v, i) => i % 97 === 0)).join(','));
    }
    ok(sigs.size >= F.list().length - 1, 'skins should look different, got ' + sigs.size + '/' + F.list().length);
});

t('uploaded picture becomes a tileable facade', () => {
    const img = { w: 4, h: 4, data: new Array(4 * 4 * 4).fill(0).map((_, i) => i % 4 === 0 ? 255 : i % 4 === 3 ? 255 : 20) };
    const tex = F.fromImage(img, { size: 32 });
    ok(tex.w === 32 && tex.h === 32 && Array.isArray(tex.data), 'fromImage returns plain 32x32 array');
    ok(tex.data.length === 32 * 32 * 4, 'pixel count');
    ok(F.fromImage(null).w === 64, 'missing image falls back to a plain facade');
});

t('a 3D level becomes the platformer world', () => {
    const g = mk({}, levelWith([
        { t: 'building', x: 6, z: 10, w: 8, d: 6, h: 12, skin: 'brick', col: [160, 90, 70] },
        { t: 'ramp', x: -6, z: 6, w: 4, d: 6, h: 2, axis: 'z' },
        { t: 'star', x: 0, z: 14 },
        { t: 'enemy', x: 2, z: 4, kind: 'flyer' },
        { t: 'enemy', x: -2, z: 4, kind: 'spiky' },
        { t: 'prop', x: 8, z: -4, id: 'prop_tree' },
        { t: 'health', x: 3, z: 3 }
    ]));
    const s = g.s;
    ok(s.world.S.filter(b => b.building).length === 1, 'one textured building box');
    ok(s.world.S.find(b => b.building).facade === 'brick', 'building keeps its skin');
    ok(s.world.S.some(b => b.ramp), 'ramp kept');
    ok(s.world.S.filter(b => b.tree).length === 1, 'tree prop is one tree box');
    ok(s.starList.length === 1, 'one star from the map');
    ok(s.en.length === 2 && s.en[0].type === 'flyer' && s.en[1].type === 'spiky', 'enemy kinds from the map');
    ok(s.coinList.length === 1, 'health pickup became a coin');
    ok(s.goal === 1, 'goal is the stars that exist');
});

t('walker dies under a stomp', () => {
    const { g, e } = onlyGame('walker'); place(g, e);
    for (let i = 0; i < 8; i++) g.step(keys());
    ok(e.dead === 1, 'walker should be stomped');
});

t('stomping a spiker hurts the player', () => {
    const { g, s, e } = onlyGame('spiky'), hp = s.health; place(g, e); e.cd = 0;
    for (let i = 0; i < 8; i++) g.step(keys());
    ok(!e.dead, 'spiker survives a stomp');
    ok(s.health < hp, 'player took damage, health ' + s.health + ' from ' + hp);
});

t('stomping a flyer hurts the player', () => {
    const { g, s, e } = onlyGame('flyer'), hp = s.health; place(g, e);
    for (let i = 0; i < 8; i++) g.step(keys());
    ok(!e.dead, 'flyer survives a stomp');
    ok(s.health < hp, 'player took damage from the flyer');
});

t('a ground pound kills the spiked shell', () => {
    const { g, s, e } = onlyGame('spiky'); place(g, e); s.kind = 'pound';
    for (let i = 0; i < 8; i++) g.step(keys());
    ok(e.dead === 1, 'pound should kill the spiker');
});

t('charger winds up then dashes', () => {
    const { g, s, e } = onlyGame('charger'); s.p.x = e.x + 4; s.p.z = e.z; s.p.y = e.y; e.cd = 0;
    let wind = 0, dash = 0;
    for (let i = 0; i < 180; i++) { g.step(keys()); if (e.wind > 0) wind++; if (e.dash > 0) dash++; }
    ok(wind > 0, 'charger should telegraph a dash');
    ok(dash > 0, 'charger should dash');
});

t('spitter shoots slow shots', () => {
    const { g, s, e } = onlyGame('shooter'); s.p.x = e.x + 5; s.p.z = e.z; s.p.y = e.y; e.cd = 0;
    let seen = 0;
    for (let i = 0; i < 120; i++) { g.step(keys()); seen = Math.max(seen, s.shots.length); }
    ok(seen >= 1, 'spitter should have fired, shots seen ' + seen);
});

t('hopper leaves the ground', () => {
    const { g, s, e } = onlyGame('hopper'); s.p.x = e.x + 2; s.p.z = e.z; s.p.y = e.y; e.cd = 0;
    let top = 0;
    for (let i = 0; i < 150; i++) { g.step(keys()); top = Math.max(top, e.y); }
    ok(top > .3, 'hopper should hop, peak ' + top.toFixed(2));
});

t('enemy kinds filter and count are respected', () => {
    const g = mk({ enemyTypes: ['spiky', 'flyer'], enemies: 5 });
    ok(g.s.en.length === 5, 'five enemies requested, got ' + g.s.en.length);
    ok(g.s.en.every(e => e.type === 'spiky' || e.type === 'flyer'), 'only the ticked kinds');
    const g2 = mk({ enemyTypes: [], enemies: 2 });
    ok(g2.s.en.every(e => SB.ENEMY_IDS.indexOf(e.type) >= 0), 'empty list falls back to every kind');
    ok(mk({ enemies: 999 }).s.en.length <= 60, 'enemy count is clamped');
});

t('a building skin the engine does not know still draws flat', () => {
    const g = mk({}, levelWith([{ t: 'building', x: 0, z: 8, w: 6, d: 6, h: 8, skin: 'not_a_skin' }]));
    ok(g.s.world.S[0].facade === 'not_a_skin', 'unknown key carried through');
    ok(F.texture('not_a_skin').w === 64, 'renderer falls back to a plain facade');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
