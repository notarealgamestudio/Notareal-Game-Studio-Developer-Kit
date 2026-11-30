/* test_bmac.js - the built-in modern military shooter preset: it appears in the template list under a game
 * style, builds a complete war game (four missions, zombie finale, weapons, editable cast) and the engine plays it.
 * Runs from ds/tools: node ../tests/test_bmac.js */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js'); require('../kit/nrtimeline.js');
const T = require('../kit/nrtemplates.js'), A = require('../kit/nrarcade.js'), TL = require('../kit/nrtimeline.js'), V = require('../kit/nrview.js'),
    base = require('../examples/lakewood_run.json');
/* a canvas stand-in: enough of the 2D API to draw a frame without a browser */
const ctx = () => { const g = { font: '', fillStyle: '', strokeStyle: '', textAlign: '', lineWidth: 1, globalAlpha: 1, canvas: { width: 320, height: 240 } }; for (const k of ['fillRect', 'strokeRect', 'clearRect', 'fillText', 'beginPath', 'closePath', 'moveTo', 'lineTo', 'arc', 'fill', 'stroke', 'save', 'restore', 'translate', 'rotate', 'scale', 'bezierCurveTo']) g[k] = () => {}; g.createLinearGradient = () => ({ addColorStop() {} }); return g; };
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('  ok   ' + n); } catch (e) { fail++; console.log('  FAIL ' + n + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };

const rec = T.all().find(x => x.id === 'bmac_goes_to_war');

t('the preset is in the built-in list', () => {
    ok(rec, 'NRTemplates.all() lists bmac_goes_to_war');
    ok(rec.name === 'Modern military shooter', 'name is a game style, got ' + rec.name);
    ok(rec.engine === 'arcade' && rec.kind === 'military', 'it uses the military shooter engine, got ' + rec.engine + '/' + rec.kind);
    ok(rec.tab === 'arcade', 'it opens the Arcade tab');
    ok(/war/i.test(rec.about) && /mission/i.test(rec.about), 'its description says what the game is');
});

const r = T.apply('bmac_goes_to_war', base, {});
const P = r.project;

t('one click builds the whole game', () => {
    ok(r.engine === 'arcade' && r.tab === 'arcade', 'engine and tab are set');
    ok(P.meta.title === 'Modern Military Shooter', 'project title is Modern Military Shooter, got ' + P.meta.title);
    ok(P.genre === 'military_shooter', 'genre is military shooter');
    ok(P.arcade && P.arcade.mode === 'military', 'the Arcade tab holds the military game');
    ok(P.arcade.cfg.title === 'MODERN MILITARY SHOOTER', 'the in-game title is set');
    ok(P.arcade.cfg.mode === 'campaign', 'it starts in the campaign');
});

t('it has a title screen, four missions and the zombie finale', () => {
    const tl = P.timeline, types = tl.map(s => s.type);
    ok(types[0] === 'title', 'opens on the title screen');
    ok(types[types.length - 1] === 'credits', 'ends on credits');
    const missions = tl.filter(s => s.type === 'arcade' && s.cfg.mode === 'campaign');
    ok(missions.length === 4, 'four campaign missions, got ' + missions.length);
    ok(missions.map(s => s.cfg.mission).join() === '0,1,2,3', 'each mission is a different level');
    ok(tl.filter(s => s.type === 'cutscene').length >= 4, 'a briefing before the missions');
    const zombie = tl.find(s => s.type === 'arcade' && s.cfg.mode === 'zombies');
    ok(zombie && zombie.needs === 'm4', 'the zombie finale unlocks after mission 4');
    ok(TL.validate(P, P.console || 'ds').ok, 'the timeline validates for the DS');
});

t('enemies, weapons and the areas they are in', () => {
    ok(A.MISSIONS.length >= 4, 'the engine has at least four missions');
    ok(A.MISSIONS.every(m => m.enemies > 0 && m.brief && m.areas.length === 4 && m.find.length >= 1), 'every mission has enemies, a briefing, four named areas and weapons to find');
    ok(A.WEAPONS.length === 5, 'five weapons, got ' + A.WEAPONS.length);
    ok(A.WEAPONS.every(w => w.name && w.dmg > 0 && w.mag > 0), 'every weapon has damage and a magazine');
    const g = A.military({ mode: 'campaign', mission: 0, health: 100 }, { seed: 4 });
    ok(g.s.en.length > 0, 'soldiers are on the map');
    ok(g.s.en.some(e => e.type === 'guard'), 'batons wait at the insertion point');
    ok(g.s.guns.length === 0, 'Bmac starts unarmed, with his fists');
    ok(g.s.pickups.length === 2 && g.s.pickups.every(p => A.WEAPONS.some(w => w.id === p.id)), 'the pistol and rifle are lying in the mission');
    let frames = 0; while (g.s.brief > 0 && frames++ < 300) g.step({ z: true });
    const p = g.s.pickups[0];
    g.s.x = p.x; g.s.y = p.y; g.step({});
    ok(g.s.guns.length === 1 && g.s.guns[0].id === p.id && g.s.guns[0].mag > 0, 'walking over a weapon picks it up loaded');
    for (let i = 0; i < 20; i++) g.step({ z: true });
    ok(g.s.guns[0].mag < A.WEAPONS.find(w => w.id === p.id).mag, 'and it fires');
});

t('the campaign is made of named areas', () => {
    const g = A.military({ mode: 'campaign', mission: 1, health: 100 }, { seed: 4 }), s = g.s;
    let f = 0; while (s.brief > 0 && f++ < 300) g.step({ z: true });
    ok(s.area === 0 && A.MISSIONS[1].areas[0], 'you start in the first area, got ' + s.area);
    s.x = s.exit.x; s.y = s.exit.y; g.step({});
    ok(s.area === 3, 'the extraction point is the last area, got ' + s.area);
    ok(/^AREA 4: REAR EXIT/.test(s.msg || ''), 'and the game names it, got ' + s.msg);
});

t('shielded shooter movement: strafe, jump, crouch and recharging shields', () => {
    const g = A.military({ mode: 'campaign', mission: 0, health: 100 }, { seed: 3 }), s = g.s;
    let f = 0; while (s.brief > 0 && f++ < 300) g.step({ z: true });
    ok(s.shield === s.shieldMax && s.shieldMax === 60, 'Bmac starts behind a full shield');
    const a0 = s.a;
    for (let i = 0; i < 12; i++) g.step({ Shift: true, ArrowRight: true });
    ok(s.a === a0, 'Shift + Left/Right strafes instead of turning');
    g.step({ Control: true }); ok(s.crouch === 1, 'Ctrl crouches');
    g.step({}); ok(s.crouch === 0, 'and stands back up');
    g.step({ ' ': true }); ok(s.height > 0, 'Space jumps and lifts the camera');
    for (let i = 0; i < 90; i++) g.step({});
    ok(s.height === 0, 'and lands again');
    s.en = []; s.shield = 0; s.regen = 0;
    for (let i = 0; i < 60; i++) g.step({});
    ok(s.shield > 0, 'the shield recharges out of contact');
});

t('3D collision moves toward walls and stops with clearance on every mission', () => {
    for (const seed of [4, 7, 11]) for (let mission = 0; mission < 4; mission++) {
        const where = 'seed ' + seed + ', mission ' + (mission + 1);
        const g = A.military({ mode: 'campaign', mission: mission, health: 100 }, { seed }), s = g.s;
        let f = 0; while (s.brief > 0 && f++ < 300) g.step({ z: true });
        /* keep one far-away enemy alive: an empty map would finish mission 1 and rebuild the game mid-walk */
        s.en = [{ x: -20, y: -20, hp: 999, type: 'soldier', cd: 1e9 }]; s.status = 'play'; s.hp = 100; s.brief = 0;
        let wall = null;
        for (let y = 3; y < g.M.length - 3 && !wall; y++) for (let x = 4; x < g.M.length - 3; x++) if (g.M[y][x] && !g.M[y][x - 1] && !g.M[y][x - 2] && !g.M[y][x - 3]) { wall = { x: x, y: y }; break; }
        ok(wall, where + ': the map has a wall with an open approach');
        s.x = wall.x - 1.5; s.y = wall.y + .5; s.a = 0;
        const x0 = s.x;
        let minClear = Infinity, insideFrames = 0;
        for (let i = 0; i < 80; i++) {
            g.step({ ArrowUp: true });
            const cx = Math.floor(s.x), cy = Math.floor(s.y);
            if (!g.M[cy] || g.M[cy][cx] !== 0) insideFrames++;
            minClear = Math.min(minClear, wall.x - s.x);
        }
        const xStop = s.x;
        for (let i = 0; i < 20; i++) g.step({ ArrowUp: true });
        ok(s.x - x0 > .8, where + ': Bmac actually walked toward the wall, moved ' + (s.x - x0).toFixed(2));
        ok(insideFrames === 0, where + ': the camera never entered a wall cell');
        ok(minClear >= .38, where + ': clearance never dropped below 0.38, min ' + minClear.toFixed(2));
        ok(wall.x - xStop >= .38, where + ': Bmac stopped short of the wall, clearance ' + (wall.x - xStop).toFixed(2));
        ok(Math.abs(s.x - xStop) < .03, where + ': holding forward against the wall did not move him through it');
    }
});

t('unarmed Bmac fights hand to hand like 3D fighting', () => {
    const g = A.military({ mode: 'campaign', mission: 0, health: 100 }, { seed: 4 }), s = g.s;
    let f = 0; while (s.brief > 0 && f++ < 300) g.step({ z: true });
    ok(A.MELEE.jab && A.MELEE.upper && A.MELEE.sweep && A.MELEE.throw, 'the fists have a limb list');
    ok(s.guns.length === 0, 'Bmac has no weapon yet');
    const place = () => { const e = s.en.filter(q => q.hp > 0)[0]; e.x = s.x + Math.cos(s.a) * 1.1; e.y = s.y + Math.sin(s.a) * 1.1; return e; };
    for (let i = 0; i < 12; i++) g.step({});   /* let the strike from the briefing finish */
    let e = place(), hp = e.hp;
    g.step({ z: true });
    ok(e.hp < hp && s.strikeId === 'jab', 'Z is the jab');
    for (let i = 0; i < 14; i++) g.step({});
    e = place(); hp = e.hp;
    g.step({ z: true, ArrowUp: true });
    ok(e.hp < hp && s.strikeId === 'upper', 'Up+Z is the uppercut');
    ok(s.combo >= 2, 'and the combo builds, got ' + s.combo);
    for (let i = 0; i < 24; i++) g.step({});
    e = place(); g.step({ z: true, x: true });
    ok(s.strikeId === 'throw', 'Z+X throws at close range');
    for (let i = 0; i < 30; i++) g.step({});
    g.step({ c: true });
    ok(s.block === 1, 'C blocks while unarmed');
    ok(s.pickups.length > 0, 'the weapon is still waiting to be found');
});

t('the characters are there to edit', () => {
    ok(P.cast.length >= 4, 'Bmac and the squad are in the cast');
    const b = P.cast.find(c => c.name === 'Bmac');
    ok(b && b.games && b.games.arcade, 'Bmac is tagged for this engine');
    ok(P.cast.every(c => c.name && c.skin != null && c.hair != null && c.top != null), 'every character has an editable look');
    ok(P.timeline.some(s => s.speaker === 'Bmac'), 'Bmac speaks in the story timeline');
});

/* the cast is not just a list: the engine plays it */
const castCfg = A.withCast(P.arcade.cfg, P.cast);

const bossOf = (g) => g.s.en.find(e => e.type === 'boss');

const play = (mode, seeds, frames, keys) => {
    const g = A.military(Object.assign({}, castCfg, mode), { seed: seeds });
    for (let i = 0; i < frames; i++) g.step(keys(i));
    return g;
};
const patrol = i => ({ z: i % 3 === 0, ArrowUp: i % 90 < 30, ArrowLeft: i % 70 < 12 });
t('Bmac and the squad are in the game, not only in the cast list', () => {
    const g = A.military(castCfg, { seed: 4 }), s = g.s;
    ok(s.hero === 'Bmac', 'Bmac is the soldier you play, got ' + s.hero);
    ok(s.look && s.look.name === 'Bmac' && s.look.top === A.castLook(P.cast[0]).top, 'his uniform colour comes from the cast');
    ok(s.friends.length === 2, 'two squad mates on the map, got ' + s.friends.length);
    ok(s.friends.map(f => f.name).join() === 'Sgt. Ruiz,Doyle', 'Ruiz and Doyle, got ' + s.friends.map(f => f.name).join());
    ok(s.friends.every(f => f.look && f.look.top && f.hp > 0), 'each one has a look and health');
    ok(s.en.some(e => e.type === 'soldier'), 'the enemy soldiers are still there');
    g.draw(ctx());
});
t('Colonel Kane commands the enemy in the last mission', () => {
    const g = A.military(A.withCast(Object.assign({}, P.arcade.cfg, { mission: 3 }), P.cast), { seed: 4 });
    const k = bossOf(g);
    ok(k && k.name === 'Colonel Kane', 'Kane is on the command post map');
    ok(k.look && k.look.top === A.castLook(P.cast.find(c => c.name === 'Colonel Kane')).top, 'he wears his own cast colours');
    ok(k.hp > 3, 'he takes more than a soldier, got ' + k.hp);
    g.draw(ctx());
    ok(!bossOf(A.military(A.withCast(Object.assign({}, P.arcade.cfg, { mission: 0 }), P.cast), { seed: 4 })), 'no commander in mission 1');
});
t('the squad really fights with you', () => {
    const g = A.military(castCfg, { seed: 4 }), s = g.s;
    let f = 0; while (s.brief > 0 && f++ < 300) g.step({ z: true });
    const e = s.en.find(q => q.hp > 0), mate = s.friends[0];
    mate.x = e.x; mate.y = e.y; mate.cd = 0;
    const hp0 = e.hp;
    for (let i = 0; i < 40 && e.hp >= hp0; i++) g.step({});
    ok(e.hp < hp0, 'Ruiz shot the soldier beside him');
    g.draw(ctx());
});
t('editing a character in Characters changes the game', () => {
    const P2 = JSON.parse(JSON.stringify(P));
    P2.cast.find(c => c.name === 'Bmac').top = 0;
    P2.cast.find(c => c.name === 'Sgt. Ruiz').skin = 0;
    const f = V.make(P2);
    ok(f.mode === 'military', 'the preview plays the military game');
    ok(f.game.s.look.top === A.CAST_PAL.top[0], 'Bmac wears the new uniform colour, got ' + f.game.s.look.top);
    ok(f.game.s.friends[0].look.skin === A.CAST_PAL.skin[0], 'Ruiz gets the new skin tone, got ' + f.game.s.friends[0].look.skin);
    const before = A.military(castCfg, { seed: 2 }).s.look.top;
    ok(before !== f.game.s.look.top, 'the game really changed, not just the data');
});
t('all four missions and the zombie finale still play with the squad', () => {
    for (let m = 0; m < 4; m++) {
        const g = play({ mission: m }, 5, 900, patrol);
        ok(['play', 'win', 'lose'].includes(g.s.status), 'mission ' + (m + 1) + ' runs, status ' + g.s.status);
        ok(g.s.friends.length === 2, 'mission ' + (m + 1) + ' has the squad');
        g.draw(ctx());
    }
    const z = play({ mode: 'zombies', rounds: 2 }, 5, 1800, i => ({ z: i % 3 === 0, ArrowLeft: i % 80 < 12 }));
    ok(['play', 'win', 'lose'].includes(z.s.status), 'the zombie finale runs, status ' + z.s.status);
    ok(z.s.friends.length === 2, 'the squad fights the zombies too');
    z.draw(ctx());
});

t('a headless bot wins every mission from the unarmed start', () => {
    for (const seed of [4, 7]) for (let m = 0; m < 4; m++) {
        const g = A.military(A.withCast(Object.assign({}, P.arcade.cfg, { mission: m, single: true }), P.cast), { seed: seed }), s = g.s;
        ok(s.guns.length === 0, 'mission ' + (m + 1) + ' seed ' + seed + ' starts Bmac unarmed');
        const near = s.pickups.slice().sort((a, b) => Math.hypot(a.x - s.x, a.y - s.y) - Math.hypot(b.x - s.x, b.y - s.y))[0];
        ok(near && Math.hypot(near.x - s.x, near.y - s.y) < 3, 'mission ' + (m + 1) + ': the first weapon is in the starting area, ' + (near ? Math.hypot(near.x - s.x, near.y - s.y).toFixed(2) : 'missing') + ' tiles away');
        let f = 0;
        for (; f < 20000 && s.status === 'play'; f++) g.step(A.militaryBot(g));
        ok(s.status === 'win', 'mission ' + (m + 1) + ' seed ' + seed + ' was won by the bot, status ' + s.status + ' after ' + f + ' frames');
        ok(s.guns.length > 0, 'mission ' + (m + 1) + ': it found a weapon on the way');
        g.draw(ctx());
    }
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
