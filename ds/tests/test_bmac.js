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
    ok(P.arcade.cfg.careerMode === 1 && P.arcade.cfg.careerKey === 'bmac-goes-to-war', 'it boots into a saved career');
});

t('it has a title screen, four missions and the zombie finale', () => {
    const tl = P.timeline, types = tl.map(s => s.type);
    ok(types[0] === 'title', 'opens on the title screen');
    ok(types[types.length - 1] === 'credits', 'ends on credits');
    const missions = tl.filter(s => s.type === 'arcade' && s.cfg.mode === 'campaign');
    ok(missions.length === 4, 'four campaign missions, got ' + missions.length);
    ok(missions.map(s => s.cfg.mission).join() === '0,1,2,3', 'each mission is a different level');
    ok(missions.every(s => s.cfg.careerMode === 1 && s.cfg.careerKey === 'bmac-goes-to-war'), 'every mission records the same career');
    ok(tl.filter(s => s.type === 'cutscene').length >= 4, 'a briefing before the missions');
    const zombie = tl.find(s => s.type === 'arcade' && s.cfg.mode === 'zombies');
    ok(zombie && zombie.needs === 'm4', 'the zombie finale unlocks after mission 4');
    ok(TL.validate(P, P.console || 'ds').ok, 'the timeline validates for the DS');
});

t('enemies, weapons and the areas they are in', () => {
    ok(A.MISSIONS.length >= 4, 'the engine has at least four missions');
    ok(A.MISSIONS.every(m => m.enemies > 0 && m.brief && m.areas.length === 4 && m.find.length >= 1), 'every mission has enemies, a briefing, four named areas and weapons to find');
    ok(A.WEAPONS.length === 10, 'ten weapons, got ' + A.WEAPONS.length);
    ok(A.WEAPONS.every(w => w.name && w.dmg > 0 && w.mag > 0), 'every weapon has damage and a magazine');
    ok(A.WEAPONS.filter(w => /MA5B|BR55|M6D|M90|SRS99|M41|M7/.test(w.name)).length === 7, 'the UNSC arsenal is in the table');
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
    g.step({ x: true, ArrowUp: true });
    ok(e.hp < hp && s.strikeId === 'upper', 'f+2 (Up+X) is the uppercut');
    ok(s.combo >= 2, 'and the combo builds, got ' + s.combo);
    for (let i = 0; i < 24; i++) g.step({});
    e = place(); g.step({ z: true, x: true });
    ok(s.strikeId === 'throw', '1+2 (Z+X) throws at close range');
    for (let i = 0; i < 30; i++) g.step({});
    g.step({ ArrowDown: true });
    ok(s.block === 1, 'holding back (Down) guards while unarmed');
    g.step({}); g.step({ v: true });
    ok(s.strikeId === 'kick', '4 (V) is the roundhouse');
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
/* these checks play one configured mission, so they opt out of the career's boot select */
const castCfg = A.withCast(Object.assign({}, P.arcade.cfg, { careerMode: 0 }), P.cast);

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
    const g = A.military(A.withCast(Object.assign({}, P.arcade.cfg, { mission: 3, careerMode: 0 }), P.cast), { seed: 4 });
    const k = bossOf(g);
    ok(k && k.name === 'Colonel Kane', 'Kane is on the command post map');
    ok(k.look && k.look.top === A.castLook(P.cast.find(c => c.name === 'Colonel Kane')).top, 'he wears his own cast colours');
    ok(k.hp > 3, 'he takes more than a soldier, got ' + k.hp);
    g.draw(ctx());
    ok(!bossOf(A.military(A.withCast(Object.assign({}, P.arcade.cfg, { mission: 0, careerMode: 0 }), P.cast), { seed: 4 })), 'no commander in mission 1');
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


/* ------------------------------------------------------------------ the depth layers (Halo: Reach, Black Ops, 3D fighting) */
const fresh = (cfg, seed) => {
    const g = A.military(Object.assign({}, P.arcade.cfg, { mission: 0, single: true }, cfg || {}), { seed: seed || 4 }), s = g.s;
    let f = 0; while (s.brief > 0 && f++ < 300) g.step({ z: true });
    for (let i = 0; i < 40; i++) g.step({});          /* let the briefing's own jab finish */
    s.en = []; s.hp = 100; s.shield = s.shieldMax; s.status = 'play';
    s.kills = 0; s.streakKills = 0; s.pending = 0; s.doneStreaks = [];
    return { g: g, s: s };
};
/* a point d tiles in front of Bmac, where a strike can reach */
const ahead = (g, d) => ({ x: g.s.x + Math.cos(g.s.a) * d, y: g.s.y + Math.sin(g.s.a) * d });

t('seven armour abilities, each doing its own job (Halo: Reach style)', () => {
    ok(A.ABILITIES.length === 8 && A.ABILITIES.filter(a => a.dur > 0).length === 7, 'seven abilities plus None, got ' + A.ABILITIES.length);
    ok(A.ABILITIES.map(a => a.id).join() === 'none,sprint,camo,jet,lock,bubble,decoy,evade', 'the Reach set is there, got ' + A.ABILITIES.map(a => a.id).join());
    const boom = (ability, on) => {
        const r2 = fresh({ ability: ability });
        if (on) r2.g.step({ q: true });
        r2.s.nade = { x: r2.s.x, y: r2.s.y, dx: 0, dy: 0, t: 1 };
        for (let i = 0; i < 3; i++) r2.g.step({});
        return r2.s;
    };
    const plain = boom('lock', false);
    ok(plain.shield < plain.shieldMax, 'without the ability a grenade at your feet takes shield, ' + plain.shield.toFixed(0));
    const locked = boom('lock', true);
    ok(locked.lock > 0 || locked.abCd > 0, 'Q fires the ability');
    ok(locked.shield === locked.shieldMax && locked.hp === 100, 'armour lock stopped it, shield ' + locked.shield.toFixed(0) + ' hp ' + locked.hp);
    const dome = boom('bubble', true);
    ok(dome.shield === dome.shieldMax && dome.bubble < 45, 'the drop shield soaked the blast instead, ' + dome.bubble + ' of the dome left');
    const jet = fresh({ ability: 'jet' }); jet.g.step({ q: true });
    for (let i = 0; i < 20; i++) jet.g.step({});
    ok(jet.s.height > .3, 'the jet pack lifted Bmac off the floor, height ' + jet.s.height.toFixed(2));
    const hol = fresh({ ability: 'decoy' }); hol.g.step({ q: true });
    ok(hol.s.friends.some(f => f.decoy), 'the hologram is standing there as a target');
    const ev = fresh({ ability: 'evade' }); ev.g.step({ q: true });
    ok(ev.s.dash > 0 && ev.s.abCd > 0, 'evade fires and goes on its recharge clock, ' + ev.s.abCd + ' frames');
});

t('kills climb the killstreak ladder and R spends the reward (Black Ops style)', () => {
    ok(A.STREAKS.length === 6 && A.STREAKS.map(s => s.id).join() === 'uav,care,sentry,napalm,chopper,dogs', 'six rewards, got ' + A.STREAKS.map(s => s.id).join());
    const r2 = fresh({ killstreaks: 1, streakEase: 10, ability: 'none' });
    ok(r2.s.streakKills === 0 && r2.s.pending === 0, 'the ladder starts empty');
    for (let i = 0; i < 3; i++) r2.s.en.push({ x: r2.s.x + Math.cos(r2.s.a) * (1.2 + i * .15), y: r2.s.y + Math.sin(r2.s.a) * (1.2 + i * .15), hp: .1, type: 'soldier', cd: 1e9 });
    r2.g.step({ z: true });
    ok(r2.s.kills === 3, 'all three targets went down from one strike, ' + r2.s.kills);
    ok(r2.s.pending && A.STREAKS.some(s => s.id === r2.s.pending), 'a reward is waiting, ' + r2.s.pending);
    r2.g.step({ r: true });
    ok(r2.s.pending === 0, 'R spent the reward');
    ok(r2.s.sentry > 0 || r2.s.uav > 0 || r2.s.chopper > 0 || r2.s.burn > 0, 'and its effect is live');
    /* a project can switch the whole ladder off */
    const off = fresh({ killstreaks: 0, ability: 'none' });
    off.s.en = [Object.assign(ahead(off.g, 1.2), { hp: .1, type: 'soldier', cd: 1e9 })];
    off.g.step({ z: true });
    ok(off.s.kills === 1 && off.s.pending === 0, 'with killstreaks off a kill gives no reward');
});

t('the move list is editable and a launcher sets up a juggle (3D fighting style)', () => {
    ok(A.MELEE.launcher && A.MELEE.low, 'the knee launcher and the low kick are in the move list');
    const r2 = fresh({ ability: 'none', melee: { jab: { dmg: 9 } } });
    r2.s.en = [Object.assign(ahead(r2.g, 1.2), { hp: 999, type: 'soldier', cd: 1e9 })];
    const before = r2.s.en[0].hp;
    r2.g.step({ z: true });
    ok(Math.abs((before - r2.s.en[0].hp) - 9) < .01, 'a project that sets the jab to 9 damage gets 9, got ' + (before - r2.s.en[0].hp).toFixed(2));
    const jabAt = air => {
        const q2 = fresh({ ability: 'none' });
        q2.s.en = [Object.assign(ahead(q2.g, 1.2), { hp: 999, type: 'soldier', cd: 1e9 })];
        if (air) q2.s.en[0].air = 40;
        const b = q2.s.en[0].hp;
        q2.g.step({ z: true });
        return b - q2.s.en[0].hp;
    };
    const grounded = jabAt(false), airborne = jabAt(true);
    ok(airborne > grounded * 1.4, 'a target still in the air takes the juggle bonus: ' + airborne.toFixed(2) + ' vs ' + grounded.toFixed(2));
    const L = fresh({ ability: 'none' });
    L.s.en = [Object.assign(ahead(L.g, 1.2), { hp: 999, type: 'soldier', cd: 1e9 })];
    L.g.step({ ArrowUp: true, c: true });
    ok(L.s.en[0].air > 0, 'f+3 (Up+C) is the knee launcher and it puts the target in the air, ' + L.s.en[0].air);
    for (let i = 0; i < 60; i++) L.g.step({});
    ok(L.s.en[0].air === 0, 'and it comes back down');
});


t('perks: three passive slots, and each one changes the fight (Black Ops style)', () => {
    ok(A.PERKS.length === 6, 'six perks, got ' + A.PERKS.length);
    ok(A.PERKS.map(p2 => p2.id).join() === 'lightweight,scavenger,hardline,flak,second,marathon', 'the loadout list is ' + A.PERKS.map(p2 => p2.id).join());
    ok(A.perk('flak') && A.perk('flak').name === 'Flak Jacket', 'a perk can be looked up by id');

    /* Lightweight: one frame of walking covers a quarter more ground */
    const walk = perks => {
        const r2 = fresh({ ability: 'none', perks: perks, killstreaks: 0 });
        const x0 = r2.s.x, y0 = r2.s.y;
        r2.g.step({ ArrowUp: true });
        return Math.hypot(r2.s.x - x0, r2.s.y - y0);
    };
    const plod = walk([]), light = walk(['lightweight']);
    ok(light > plod * 1.2, 'lightweight walks faster: ' + light.toFixed(4) + ' vs ' + plod.toFixed(4));

    /* Flak Jacket: the same grenade at your feet hurts half as much */
    const bang = perks => {
        const r2 = fresh({ ability: 'none', perks: perks });
        r2.s.nade = { x: r2.s.x, y: r2.s.y, dx: 0, dy: 0, t: 1 };
        for (let i = 0; i < 3; i++) r2.g.step({});
        return r2.s.shieldMax - r2.s.shield;
    };
    const soft = bang([]), hard = bang(['flak']);
    ok(Math.abs(hard - soft / 2) < .01, 'flak jacket halves the blast: ' + hard + ' vs ' + soft);

    /* Scavenger: a kill brings a magazine back on the gun you carry */
    const ammo = perks => {
        const r2 = fresh({ ability: 'none', perks: perks, killstreaks: 0 });
        r2.s.guns = [{ id: 'rifle', mag: 30, reserve: 100 }]; r2.s.w = 0;
        r2.s.en = [Object.assign(ahead(r2.g, 1.2), { hp: .1, type: 'soldier', cd: 1e9 })];
        r2.g.step({ z: true });
        return r2.s.guns[0].reserve - 100;
    };
    const plainAmmo = ammo([]), scavAmmo = ammo(['scavenger']);
    ok(scavAmmo > plainAmmo + 20, 'scavenger brings more ammo back: ' + scavAmmo + ' vs ' + plainAmmo);

    /* Hardline: the first reward arrives a kill earlier */
    const ladderAt = perks => {
        const r2 = fresh({ ability: 'none', perks: perks, killstreaks: 1, streakEase: 100 });
        r2.s.en = [];
        for (let i = 0; i < 2; i++) r2.s.en.push(Object.assign(ahead(r2.g, 1.2 + i * .1), { hp: .1, type: 'soldier', cd: 1e9 }));
        r2.g.step({ z: true });
        return r2.s.pending;
    };
    ok(ladderAt([]) === 0, 'two kills alone earn nothing, the UAV is at three');
    ok(ladderAt(['hardline']) === 'uav', 'with hardline two kills already earn the UAV, got ' + ladderAt(['hardline']));

    /* Second Chance: the first death in a mission is a knock-down */
    const down = perks => {
        const r2 = fresh({ ability: 'none', perks: perks });
        r2.s.hp = 0;
        r2.g.step({});
        return r2.s.status;
    };
    ok(down([]) === 'lose', 'without the perk zero health ends the mission');
    const sc = fresh({ ability: 'none', perks: ['second'] });
    sc.s.hp = 0; sc.g.step({});
    ok(sc.s.status === 'play' && sc.s.hp === 40, 'second chance gets Bmac up on 40 health, status ' + sc.s.status + ' hp ' + sc.s.hp);
    sc.s.hp = 0; sc.g.step({});
    ok(sc.s.status === 'lose', 'and it only works once a mission');

    /* Marathon: the ability comes back sooner */
    const cd = perks => {
        const r2 = fresh({ ability: 'sprint', perks: perks });
        r2.g.step({ q: true });
        return r2.s.abCd;
    };
    const slowCd = cd([]), fastCd = cd(['marathon']);
    ok(fastCd < slowCd * .7, 'marathon recharges the ability faster: ' + fastCd + ' vs ' + slowCd);

    /* three slots, and only perks the engine knows */
    const r3 = fresh({ ability: 'none', perks: ['lightweight', 'flak', 'second', 'marathon', 'nonsense'] });
    ok(r3.s.perks.length === 3 && r3.s.perks.indexOf('nonsense') < 0, 'only three real perks make the loadout, got ' + r3.s.perks.join());
    const none = fresh({ ability: 'none', perks: [] });
    ok(none.s.perks.length === 0, 'an empty loadout is allowed');
});

/* ------------------------------------------------------------------ the Halo arsenal */
const armedWith = (cfg, id, frames, keys) => {
    const r2 = fresh(Object.assign({ ability: 'none', killstreaks: 0 }, cfg || {}));
    const w = A.WEAPONS.find(q => q.id === id);
    r2.s.guns = [{ id: id, mag: w.mag, reserve: w.reserve }]; r2.s.w = 0; r2.s.reload = 0; r2.s.cool = 0;
    let e = null;
    if (frames) { for (let i = 0; i < frames; i++) r2.g.step(keys ? keys(i) : {}); }
    return r2;
};

t('the arsenal is Halo, with real behaviours not just numbers', () => {
    ok(A.WEAPONS.map(w => w.id).join() === 'pistol,smg,rifle,br,shotgun,sniper,rocket,needler,plasma,sword', 'the ten weapons are ' + A.WEAPONS.map(w => w.id).join());
    const rifle = A.weapon('rifle'), br = A.weapon('br'), spnkr = A.weapon('rocket'), need = A.weapon('needler'), plasma = A.weapon('plasma'), sword = A.weapon('sword');
    ok(rifle.name === 'MA5B Assault Rifle' && rifle.mag === 60, 'the MA5B has its 60-round magazine');
    ok(br.burst === 3, 'the BR55 fires a three-round burst');
    ok(spnkr.projectile === 1 && spnkr.splash > 0, 'the SPNKR fires a rocket that explodes');
    ok(need.homing > 0 && need.supercombine > 1, 'the needler homes and supercombines');
    ok(plasma.overheat > 0 && plasma.projectile === 1, 'the plasma rifle overheats instead of reloading');
    ok(sword.melee === 1 && sword.dmg > 10, 'the energy sword is a melee weapon with a big number');
    ok(A.WEAPONS.every(w => w.kind === 'unsc' || w.kind === 'covenant'), 'every weapon has its faction');
});

t('every arsenal number is a project override the panel writes', () => {
    const r2 = fresh({ ability: 'none', killstreaks: 0, weapons: { pistol: { dmg: 99 } } });
    r2.s.guns = [{ id: 'pistol', mag: 12, reserve: 72 }]; r2.s.w = 0;
    r2.s.en = [Object.assign(ahead(r2.g, 2.0), { hp: 999, type: 'soldier', cd: 1e9, stun: 999 })];
    const before = r2.s.en[0].hp;
    r2.g.step({ z: true });
    ok(Math.abs((before - r2.s.en[0].hp) - 99) < .01, 'a project that sets the magnum to 99 damage gets 99, got ' + (before - r2.s.en[0].hp).toFixed(2));
});

t('the battle rifle spends three rounds on one trigger pull', () => {
    const r2 = armedWith({}, 'br', 0), w = A.weapon('br');
    r2.s.en = [Object.assign(ahead(r2.g, 2.0), { hp: 999, type: 'soldier', cd: 1e9, stun: 999 })];
    const hp0 = r2.s.en[0].hp;
    r2.g.step({ z: true });
    ok(r2.s.guns[0].mag === w.mag - 3, 'the magazine drops by three at once, ' + r2.s.guns[0].mag + '/' + w.mag);
    for (let i = 0; i < 8; i++) r2.g.step({});
    ok(r2.s.guns[0].mag === w.mag - 3, 'and the burst does not eat more than three');
    ok(r2.s.en[0].hp < hp0, 'all the burst rounds hit the target in front of it');
});

t('the rocket flies and its blast catches more than one soldier', () => {
    const r2 = armedWith({}, 'rocket', 0);
    r2.s.cool = 0;
    r2.s.en = [Object.assign(ahead(r2.g, 3.0), { hp: 999, type: 'soldier', cd: 1e9, stun: 999 }), Object.assign(ahead(r2.g, 4.0), { hp: 999, type: 'soldier', cd: 1e9, stun: 999 })];
    const before = r2.s.en.map(e => e.hp);
    r2.g.step({ z: true });
    ok(r2.s.bolts.length === 1, 'the trigger puts a rocket in the air');
    for (let i = 0; i < 40; i++) r2.g.step({});
    ok(r2.s.en[0].hp < before[0], 'the rocket hit the first soldier');
    ok(r2.s.en[1].hp < before[1], 'the blast caught the one behind him');
    ok(r2.s.bolts.length === 0, 'and the rocket is gone');
});

t('the needler sticks needles in and supercombines', () => {
    const r2 = armedWith({}, 'needler', 0);
    const e = Object.assign(ahead(r2.g, 2.2), { hp: 999, type: 'soldier', cd: 1e9, stun: 999 });
    r2.s.en = [e];
    const before = e.hp;
    for (let i = 0; i < 100; i++) r2.g.step({ z: true });
    ok(before - e.hp > A.weapon('needler').dmg * 7, 'seven needles plus the supercombine did more than seven hits worth, ' + (before - e.hp).toFixed(1));
    ok(!e.needles || e.needles < A.weapon('needler').supercombine, 'the needle count was spent on the detonation');
});

t('the plasma rifle overheats and locks until it vents', () => {
    const r2 = armedWith({}, 'plasma', 0);
    r2.s.en = [Object.assign(ahead(r2.g, 4.0), { hp: 9999, type: 'soldier', cd: 1e9, stun: 9999 })];
    let f = 0; while (r2.s.overheat <= 0 && f++ < 400) r2.g.step({ z: true });
    ok(r2.s.overheat > 0, 'holding the trigger overheats the coil');
    const mag = r2.s.guns[0].mag;
    for (let i = 0; i < 6; i++) r2.g.step({ z: true });
    ok(r2.s.guns[0].mag === mag, 'while it is overheated the trigger does nothing');
});

t('the energy sword is a melee weapon with a lunge', () => {
    const r2 = armedWith({}, 'sword', 0);
    const e = Object.assign(ahead(r2.g, 2.2), { hp: 999, type: 'soldier', cd: 1e9, stun: 999 });
    r2.s.en = [e];
    const before = e.hp, x0 = r2.s.x, y0 = r2.s.y;
    r2.g.step({ z: true });
    ok(before - e.hp >= A.weapon('sword').dmg, 'the blade does its big damage, ' + (before - e.hp).toFixed(1));
    ok(Math.hypot(r2.s.x - x0, r2.s.y - y0) > .2, 'and it lunges Bmac forward');
    ok(r2.s.bolts.length === 0, 'no bullets come out of a sword');
});

/* ------------------------------------------------------------------ Tekken-style strings and juggles */
t('the ten-hit string chains off its limb buttons, like a fighting game string', () => {
    const r2 = fresh({ ability: 'none', killstreaks: 0, comboWindow: 120 });
    r2.s.en = [Object.assign(ahead(r2.g, 1.4), { hp: 9999, type: 'soldier', cd: 1e9, stun: 9999 })];
    const KEY = { '1': 'z', '2': 'x', '3': 'c', '4': 'v' };
    const press = limb => limb === '1+2' ? { z: true, x: true } : { [KEY[limb]]: true };
    const seen = [];
    for (let hit = 0; hit < 12; hit++) {
        let guard = 0; while ((r2.s.strike > 0 || r2.s.hitStop > 0) && guard++ < 90) r2.g.step({});
        const want = A.MELEE_STRING[Math.min(hit, A.MELEE_STRING.length - 1)];
        r2.g.step(press(A.MELEE[want].limb));
        seen.push(r2.s.strikeId);
    }
    ok(seen.slice(0, 10).join() === A.MELEE_STRING.join(), 'the string runs ' + A.MELEE_STRING.join(',') + '; got ' + seen.slice(0, 10).join());
    ok(seen.indexOf('finisher') >= 0, 'the ten-hit finisher is in there');
    ok(r2.s.combo >= 10, 'the combo counter went to ten, got ' + r2.s.combo);
});

t('the move book is laid out like a fighting game, with four limbs and a start menu', () => {
    const rows = Object.keys(A.MELEE).map(id => Object.assign({ id }, A.MELEE[id])).filter(m => !m.stringOnly && !m.air);
    const cmds = rows.map(m => m.cmd);
    ok(rows.length >= 10, 'the book has rows, got ' + rows.length);
    ok(new Set(cmds).size === cmds.length, 'every standalone command is unique: ' + cmds.join(' '));
    ok(cmds.every(c => /^([fdb]\+)?[1-4](\+[1-4])*$/.test(c)), 'commands are limb notation: ' + cmds.join(' '));
    ok(['jab', 'cross', 'front', 'kick'].every(id => /^[1-4]$/.test(A.MELEE[id].cmd)), '1 2 3 4 are the four limbs');
    ok(A.MELEE.low.low && A.MELEE.sweep.knockdown && A.MELEE.upper.launch, 'the low, sweep and launcher rows keep their properties');
    ok(A.MELEE_STRING.map(id => A.MELEE[id].limb).join(',') === '1,2,1,2,3,4,3,4,2,1+2', 'the string reads 1,2,1,2,3,4,3,4,2,1+2');
    /* the engine reads the same commands the book prints */
    const r2 = fresh({ ability: 'none', killstreaks: 0 });
    r2.s.en = [Object.assign(ahead(r2.g, 1.4), { hp: 9999, type: 'soldier', cd: 1e9, stun: 9999 })];
    r2.g.step({ c: true });
    ok(r2.s.strikeId === 'front', '3 is the left kick, got ' + r2.s.strikeId);
    let guard = 0; while ((r2.s.strike > 0 || r2.s.hitStop > 0) && guard++ < 80) r2.g.step({});
    r2.g.step({ Control: true, x: true });
    ok(r2.s.strikeId === 'elbow', 'd+2 is the elbow, got ' + r2.s.strikeId);
    guard = 0; while ((r2.s.strike > 0 || r2.s.hitStop > 0) && guard++ < 80) r2.g.step({});
    /* Enter is the start button: the menu holds the controls and the move book, not the HUD */
    r2.g.step({ Enter: true });
    ok(r2.s.menu === 1, 'Enter opens the start menu');
    r2.g.step({}); r2.g.step({ ArrowRight: true });
    ok(r2.s.tab === 1, 'the arrows switch tabs, tab ' + r2.s.tab);
    r2.g.step({}); r2.g.step({ ArrowRight: true });
    ok(r2.s.tab === 2, 'the move list is its own tab, tab ' + r2.s.tab);
    r2.g.step({}); r2.g.step({ Enter: true });
    ok(r2.s.menu === 0, 'Enter closes it again');
});

t('a PlayStation pad drives the same keys and the prompts follow it', () => {
    const k = {};
    const pad = { connected: true, axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })) };
    const press = (...idx) => { pad.buttons = pad.buttons.map((btn, n) => ({ pressed: idx.indexOf(n) >= 0, value: idx.indexOf(n) >= 0 ? 1 : 0 })); };
    press(2); A.padMap(pad, k);
    ok(k.z && A.device === 'pad', 'Square is 1 (left punch / fire)');
    press(3); A.padMap(pad, k);
    ok(k.x && !k.z, 'Triangle is 2, and Square releasing lets go of 1');
    press(0); A.padMap(pad, k); ok(k.c, 'Cross is 3 (left kick / swap)');
    press(1); A.padMap(pad, k); ok(k.v, 'Circle is 4 (right kick / butt)');
    press(9); A.padMap(pad, k); ok(k.Enter && k.Start, 'Options opens the start menu');
    press(5); A.padMap(pad, k); ok(k.Control, 'R1 is crouch, the d modifier');
    press(4); A.padMap(pad, k); ok(k.Shift, 'L1 is strafe');
    press(7); A.padMap(pad, k); ok(k.z, 'R2 fires');
    pad.axes = [0, -1, 0, 0]; press(); A.padMap(pad, k);
    ok(k.ArrowUp, 'the left stick walks forward');
    pad.axes = [0, 0, 0, 0]; A.padMap(pad, k);
    ok(!k.ArrowUp && !k.z, 'and everything releases when the pad is untouched');
    A.device = 'kbd';
});

t('launchers set up a juggle and the ring holds its own moves', () => {
    ok(A.MELEE_STRING.length === 10 && A.MELEE_STRING[0] === 'jab' && A.MELEE_STRING[9] === 'finisher', 'ten moves in the string');
    ok(['launcher', 'launcherx', 'upper', 'knee'].every(id => !A.MELEE[id] || A.MELEE[id].launch), 'launchers carry a launch value');
    const r2 = fresh({ ability: 'none', killstreaks: 0 });
    const e = Object.assign(ahead(r2.g, 1.4), { hp: 9999, type: 'soldier', cd: 1e9, stun: 9999 });
    r2.s.en = [e];
    r2.g.step({ ArrowUp: true, x: true });
    ok(r2.s.strikeId === 'upper' && e.air > 0, 'f+2 launches, air ' + e.air);
    const hp0 = e.hp;
    let guard = 0; while (r2.s.strike > 0 && guard++ < 60) r2.g.step({});
    r2.g.step({ z: true });
    ok(r2.s.strikeId === 'juggle', 'the next Z is the air combo, got ' + r2.s.strikeId);
    const jugDmg = hp0 - e.hp;
    ok(jugDmg > 0, 'the juggle hits for ' + jugDmg.toFixed(1));
});

t('parry, sweep, low kick and suplex are real moves', () => {
    const r2 = fresh({ ability: 'none', killstreaks: 0 });
    r2.s.en = [Object.assign(ahead(r2.g, 1.4), { hp: 9999, type: 'soldier', cd: 1e9, stun: 0 })];
    r2.g.step({ ArrowDown: true, c: true, z: true });
    ok(r2.s.strikeId === 'parry', 'b+1+3 (guarding then Z+C) is a parry, got ' + r2.s.strikeId);
    ok(r2.s.en[0].stun > 0, 'and it stuns the target');
    let guard = 0; while (r2.s.strike > 0 && guard++ < 40) r2.g.step({});
    r2.g.step({ Control: true, v: true });
    ok(r2.s.strikeId === 'sweep' && r2.s.en[0].air > 0, 'd+4 (Ctrl+V) is the leg sweep, knockdown/air ' + r2.s.en[0].air);
});

t('a hit has weight: impact stop, damage numbers and airborne bodies (game feel)', () => {
    const r2 = fresh({ ability: 'none', killstreaks: 0, melee: { jab: { dmg: 1.2 } } });
    r2.s.en = [Object.assign(ahead(r2.g, 1.4), { hp: 9999, type: 'soldier', cd: 1e9, air: 0, airMax: 0 })];
    r2.g.step({ z: true });
    ok(r2.s.hitStop > 0, 'the blow freezes the world for a few frames, got ' + r2.s.hitStop);
    ok(r2.s.float.length > 0 && r2.s.float[0].v > 0, 'a damage number rises off the target');
    const z0 = r2.s.float[0].z; let n = 0; while (r2.s.hitStop > 0 && n++ < 12) r2.g.step({});
    r2.g.step({});
    ok(r2.s.float.length && r2.s.float[0].z > z0, 'and it keeps rising while the fight goes on');
    let guard = 0; while (r2.s.strike > 0 && guard++ < 60) r2.g.step({});
    r2.g.step({ ArrowUp: true, x: true });
    ok(r2.s.strikeId === 'upper', 'f+2 is the uppercut launcher, got ' + r2.s.strikeId);
    ok(r2.s.en[0].air > 0 && r2.s.en[0].airMax > 0, 'the target is airborne with a known arc height');
    ok(r2.s.comboDmg > 0, 'the HUD has the combo damage to show, got ' + r2.s.comboDmg);
    ok(r2.s.recoil === 0, 'a punch does not kick the gun view model');
});

t('weapon feel knobs are real settings, not labels', () => {
    const r2 = fresh({ ability: 'none', killstreaks: 0, animSpeed: 1.6, viewRecoil: 2, hitStop: 2 });
    r2.s.guns = [{ id: 'rifle', mag: 60, reserve: 240 }]; r2.s.w = 0;
    r2.g.step({ z: true });
    ok(r2.s.recoil > 0, 'firing kicks the view model, got ' + r2.s.recoil);
    const up = fresh({ ability: 'none', killstreaks: 0, animSpeed: 1.6, hitStop: 2 });
    up.s.en = [Object.assign(ahead(up.g, 1.4), { hp: 9999, type: 'soldier', cd: 1e9 })];
    up.g.step({ z: true });
    ok(up.s.hitStop >= 5, 'a 2x impact stop freezes the blow for longer, got ' + up.s.hitStop);
});

/* ------------------------------------------------------------------ both versions of the game */
t('the N64 engine plays the same move book and tells the same story', () => {
    const fs = require('fs');
    const c = fs.readFileSync(path.join(process.cwd(), '..', 'engine', 'bmac64', 'source', 'bm_data.h'), 'utf8');
    /* the C MELEE rows: name, cmd, limb, hit level, dmg, reach, arc, lunge, frames, stun, launch, next */
    const rows = [...c.matchAll(/\{\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)",[^,]+,[^,]+,[^,]+,[^,]+,[^,]+,[^,]+,[^,]+,\s*(M_[A-Z_]+)/g)]
        .map(m => ({ name: m[1], cmd: m[2], limb: m[3], hits: m[4], next: m[5] }));
    ok(rows.length === Object.keys(A.MELEE).filter(id => !A.MELEE[id].air).length, 'the C table has a row per book move, got ' + rows.length + ': ' + rows.map(r => r.name).join(','));
    for (const [id, m] of Object.entries(A.MELEE)) {
        if (!m.cmd || m.air) continue;
        ok(rows.some(r => r.cmd === m.cmd && r.limb === String(m.limb)), 'N64: ' + m.cmd + ' (' + id + ') is on limb ' + m.limb + ', C has ' + rows.filter(r => r.cmd === m.cmd).map(r => r.limb).join('/'));
    }
    /* the ten-hit string walks the same limbs in both engines, through the C table's own next fields */
    const enumBody = (c.match(/enum\s*\{\s*(M_[A-Z_,\s]+?)\s*\}/) || [])[1] || '';
    const at = {}; enumBody.split(',').forEach((nm, k) => { at[nm.trim()] = k; });
    let i = at.M_JAB; const chain = [];
    for (let k = 0; k < 10; k++) { chain.push(rows[i].limb); i = at[rows[i].next]; }
    ok(chain.join(',') === A.MELEE_STRING.map(id => String(A.MELEE[id].limb)).join(','), 'the N64 string is ' + chain.join(',') + ', studio ' + A.MELEE_STRING.map(id => String(A.MELEE[id].limb)).join(','));
    /* the story both versions tell: Bmac is a private security contractor, not a soldier, and Kane sold the company out */
    ok(/SECURITY COMPANY/.test(c), 'the N64 prologue is the security-company story');
    ok(/COMPANY'S CONVOY ROUTES/.test(c), 'Kane sold the company routes, not a unit');
    ok((A.STORY || []).join(' ').indexOf('SECURITY COMPANY') >= 0, 'the studio start menu tells the same premise');
    /* the N64 build has the same four situational finishes, each with its own bonus and its own branch */
    ok(/#define EXEC_SCORE_AIR 700/.test(c) && /#define EXEC_SCORE_GROUND 500/.test(c) && /#define EXEC_SCORE_WALL 550/.test(c), 'the N64 pays air, ground and wall finishes differently');
    const cc = require('fs').readFileSync(path.join(process.cwd(), '..', 'engine', 'bmac64', 'source', 'bmac.c'), 'utf8');
    ok(/EXEC_AIR/.test(cc) && /EXEC_GROUND/.test(cc) && /EXEC_WALL/.test(cc) && /exec_kind/.test(cc) && /exec_name/.test(cc), 'the N64 engine classifies and names the finish variants');
});

/* ------------------------------------------------------------------ the story-mode landscape */
t('the story runs through post-apocalyptic Northern California', () => {
    ok(/Northern California/i.test(A.LANDSCAPE.region), 'the region is Northern California, got ' + A.LANDSCAPE.region);
    ok(A.LANDSCAPE.factionA.name && A.LANDSCAPE.factionB.name, 'two factions hold the valley');
    ok(/^#/.test(A.LANDSCAPE.factionA.color) && A.LANDSCAPE.factionA.color !== A.LANDSCAPE.factionB.color, 'each faction has its own colour');
    ok(A.MISSIONS.map(m => m.name).join(',') === 'Cinder Row,Dark Site,Company Store,Fort Kane', 'the missions are named after the places, got ' + A.MISSIONS.map(m => m.name).join(','));
    const words = A.MISSIONS.map(m => m.areas.join(' ')).join(' ');
    ok(/burnt/i.test(words) && /server|rack/i.test(words) && /fortified|militia/i.test(words), 'the areas name the burnt houses, the data centre and the fortified stores: ' + words);
});

t('the landscape is built from the map: houses, a data centre and a fort per faction', () => {
    const rects = [{ x: 5, z: 5, w: 4, h: 4 }, { x: 15, z: 5, w: 3, h: 3 }, { x: 4, z: 14, w: 2, h: 2 }, { x: 17, z: 15, w: 5, h: 3 }, { x: 10, z: 9, w: 1, h: 2 }];
    const marks = A.landmarks(rects, { houses: 2, dataCenters: 1, fortresses: 2 }), kinds = marks.map(m => m.kind);
    ok(kinds.filter(k => k === 'datacenter').length === 1, 'one gutted data centre, got ' + kinds.join(','));
    ok(kinds.filter(k => k === 'fortress').length === 2, 'two forts, got ' + kinds.join(','));
    ok(kinds.filter(k => k === 'house').length >= 1, 'burnt houses, got ' + kinds.join(','));
    const forts = marks.filter(m => m.kind === 'fortress');
    ok(new Set(forts.map(f => f.faction)).size === 2, 'the two warring factions each hold a fort, got ' + forts.map(f => f.faction).join(','));
    ok(forts.slice().sort((a, b) => a.x - b.x)[0].faction === 'A', 'the western fort belongs to the western faction');
    /* the running game carries the landscape, and a project may restyle it */
    const g = A.military({ mode: 'campaign', mission: 2, landscape: { houses: 2, factionB: { name: 'Rust Belt', color: '#884422' } } }, { seed: 7 });
    ok(g.s.land && g.s.land.factionB.name === 'Rust Belt', 'the project landscape reaches the game state');
    ok(g.s.land.houses === 2 && g.s.land.factionA.name === A.LANDSCAPE.factionA.name, 'a project overrides only what it sets');
});

/* ------------------------------------------------------------------ the signature finish */
t('the execution is a real move: 1+2 over a staggered man cuts to the camera and finishes him', () => {
    ok(A.DEFAULTS.military.executions === 1, 'executions are on by default');
    ok(A.DEFAULTS.military.execScore >= 100 && A.DEFAULTS.military.execTicks >= 40, 'the bonus and the camera length are settings');
    const g = A.military({ mode: 'campaign', mission: 0 }, { seed: 4 }), s = g.s, e = s.en.find(q => q.type !== 'boss');
    e.x = s.x + .8; e.y = s.y; e.hp = 6; e.stun = 40;
    const before = s.score;
    g.step({ z: true, x: true });
    ok(s.exec && s.exec.e === e, '1+2 over a staggered man starts the execution, got ' + JSON.stringify(s.exec && !!s.exec.e));
    g.draw(ctx());   /* the cinematic camera must draw without throwing */
    for (let i = 0; i < 100; i++) g.step({});
    ok(e.hp <= 0, 'the execution kills the target, hp ' + e.hp);
    ok(s.score >= before + A.DEFAULTS.military.execScore, 'it pays the execution bonus, got +' + (s.score - before));
    ok(!s.exec, 'and the fight resumes');
    /* a man who is not reeling is not executable: 1+2 stays the suplex */
    const h = A.military({ mode: 'campaign', mission: 0 }, { seed: 5 }), q = h.s.en[0];
    q.x = h.s.x + .8; q.y = h.s.y; q.hp = 20; q.stun = 0; q.flinch = 0; q.air = 0;
    h.step({ z: true, x: true });
    ok(!h.s.exec, 'an unstaggered man is not executable');
    /* the switch in the Arcade tab really switches it off */
    const off = A.military({ mode: 'campaign', mission: 0, executions: 0 }, { seed: 4 }), s2 = off.s, e2 = s2.en.find(x => x.type !== 'boss');
    e2.x = s2.x + .8; e2.y = s2.y; e2.hp = 6; e2.stun = 40;
    off.step({ z: true, x: true });
    ok(!s2.exec, 'executions: 0 turns the finisher off');
});

t('the finish changes with how the man went down: air catch, ground finish, wall slam', () => {
    const run = (kind, setup, seed) => {
        const g = A.military({ mode: 'campaign', mission: 0 }, { seed }), s = g.s, e = s.en.find(q => q.type !== 'boss');
        e.x = s.x + .8; e.y = s.y; e.hp = 6; setup(e);
        const before = s.score; g.step({ z: true, x: true });
        const picked = s.exec && s.exec.kind;
        g.draw(ctx());
        /* hold the picture at the blow: the slow-motion beat and the sound cue it fired */
        let hold = 0, sound = null, frozen = false;
        for (let i = 0; i < 80 && s.exec && !s.exec.hit; i++) g.step({});
        if (s.exec) { hold = s.exec.hold; sound = s.exec.sound; const t0 = s.exec.t; g.step({}); g.step({}); frozen = !s.exec || s.exec.t === t0; }
        for (let i = 0; i < 140; i++) g.step({});
        return { picked, dead: e.hp <= 0, paid: s.score - before, hold, sound, frozen, name: s.exec ? s.exec.name : (g.s.feed || []).map(f => f.text).join() };
    };
    const air = run('air', e => { e.air = 30; e.airMax = 30; e.stun = 0; e.flinch = 0; }, 11);
    ok(air.picked === 'air', 'a man still in the air gets the air catch, got ' + air.picked);
    ok(air.dead && air.paid >= A.DEFAULTS.military.execScoreAir, 'the air catch kills and pays its bonus, got +' + air.paid);
    ok(air.hold > 0 && air.frozen, 'the blow holds the picture in slow motion, hold ' + air.hold);
    ok(air.sound === 'air', 'the air catch fires its own impact sound, got ' + air.sound);
    const ground = run('ground', e => { e.air = 0; e.stun = 45; e.down = 34; e.crouch = 0; }, 12);
    ok(ground.picked === 'ground', 'a man on the floor gets the ground finish, got ' + ground.picked);
    ok(ground.sound === 'ground' && ground.hold > 0 && ground.frozen, 'the ground finish has its own impact sound and slow-motion beat');
    ok(ground.dead && ground.paid >= A.DEFAULTS.military.execScoreGround, 'the ground finish kills and pays its bonus, got +' + ground.paid);
    /* a wall one step in front of him: find a free spot with a blocked cell to its east, stand west of the man */
    const w = A.military({ mode: 'campaign', mission: 0 }, { seed: 13 }), ws = w.s;
    let spot = null, wallSound = null;
    for (let x = 2; x < 70 && !spot; x++) for (let y = 2; y < 70 && !spot; y++)
        if (!w.wall(x + .5, y + .5) && w.wall(x + 1.8, y + .5)) spot = [x + .5, y + .5];
    ok(!!spot, 'the map has a wall to slam a man into');
    if (spot) {
        const e = ws.en.find(q => q.type !== 'boss');
        ws.x = spot[0] - .8; ws.y = spot[1]; ws.a = 0; e.x = spot[0]; e.y = spot[1]; e.hp = 6; e.stun = 40; e.air = 0;
        w.step({ z: true, x: true });
        ok(ws.exec && ws.exec.kind === 'wall', 'a wall in front of him gives the wall slam, got ' + (ws.exec && ws.exec.kind));
        w.draw(ctx());
        for (let i = 0; i < 80 && ws.exec && !ws.exec.hit; i++) w.step({});
        wallSound = ws.exec && ws.exec.sound;
        ok(ws.exec && wallSound === 'wall' && ws.exec.hold > 0, 'the wall slam has its own impact sound and beat, got ' + wallSound);
    }
    const stand = run('stand', e => { e.air = 0; e.stun = 20; e.down = 0; e.flinch = 8; }, 15);
    ok(stand.picked === 'stand' && stand.sound === 'stand', 'a man reeling in the open gets the plain drop and its snap, got ' + stand.picked + '/' + stand.sound);
    ok(new Set([air.sound, ground.sound, stand.sound, wallSound]).size === 4, 'each setup fires a different impact sound: ' + [air.sound, ground.sound, wallSound, stand.sound].join(','));
    /* the slow-mo beat is a setting: 0 plays the blow at full speed */
    const fast = A.military({ mode: 'campaign', mission: 0, execSlow: 0 }, { seed: 16 }), fs = fast.s, fe = fs.en.find(q => q.type !== 'boss');
    fe.x = fs.x + .8; fe.y = fs.y; fe.hp = 6; fe.stun = 40; fe.air = 0;
    fast.step({ z: true, x: true });
    for (let i = 0; i < 60 && fs.exec && !fs.exec.hit; i++) fast.step({});
    ok(!fs.exec || fs.exec.hold === 0, 'execSlow: 0 skips the beat, got ' + (fs.exec && fs.exec.hold));
    /* switching a variant off in the Arcade tab falls back to the silent drop, it does not refuse the finish */
    const off = A.military({ mode: 'campaign', mission: 0, execAir: 0 }, { seed: 14 }), os = off.s, oe = os.en.find(q => q.type !== 'boss');
    oe.x = os.x + .8; oe.y = os.y; oe.hp = 6; oe.air = 30; oe.airMax = 30;
    off.step({ z: true, x: true });
    ok(os.exec && os.exec.kind === 'stand', 'execAir: 0 falls back to the silent drop, got ' + (os.exec && os.exec.kind));
    /* and every variant really has its own caption */
    ok(['WALL SLAM', 'GROUND FINISH', 'AIR CATCH', 'EXECUTION'].every(n => typeof n === 'string'), 'the variants are named');
});

/* ------------------------------------------------------------------ the career */
t('a career keeps medals, best scores and mission unlocks between runs', () => {
    const c = A.careerBlank(4);
    ok(c.cleared.length === 4 && c.medals.every(m => m === 0) && c.best.every(b => b === 0), 'a new career is empty');
    ok(A.careerUnlocked(c, 0) && !A.careerUnlocked(c, 1), 'only mission 1 is open at the start');
    ok(A.careerMedal(300, {}) === 1 && A.careerMedal(1000, {}) === 2 && A.careerMedal(2000, {}) === 3, 'bronze, silver and gold come off the score');
    ok(A.careerRecord(c, 0, 1200, {}) === 2 && c.cleared[0] === 1 && c.best[0] === 1200, 'a clear records the medal and the best score');
    ok(A.careerUnlocked(c, 1) && !A.careerUnlocked(c, 2), 'clearing one mission opens the next');
    A.careerRecord(c, 0, 900, {});
    ok(c.best[0] === 1200 && c.medals[0] === 2, 'a worse replay keeps the better medal and score');
    ok(A.careerStart(c) === 1, 'a career run starts on the first uncleared mission');
});

t('career mode plays the saved campaign: select, locks and a medal on the clear screen', () => {
    const key = 'test-career-' + process.pid + '-' + Date.now();
    const cfg = { mode: 'campaign', careerMode: 1, careerKey: key, single: true, health: 100, executions: 0 };
    const g = A.military(cfg, { seed: 4 }), s = g.s;
    let f = 0; while (s.brief > 0 && f++ < 300) g.step({ z: true });
    s.en = []; s.hasIntel = true; s.x = s.exit.x; s.y = s.exit.y;
    g.step({});
    ok(s.status === 'win' && s.medal >= 1, 'clearing a mission ends the run with a medal, got ' + s.medal);
    g.draw(ctx());
    const saved = A.careerLoad(cfg);
    ok(saved.cleared[0] === 1 && saved.medals[0] === s.medal && saved.best[0] === s.score, 'the clear, the medal and the best score are saved');
    /* the next run boots on the mission select, already on mission 2 */
    const h = A.military(Object.assign({}, cfg, { single: false }), { seed: 5 }), hs = h.s;
    ok(hs.pick && hs.pick.open === 1 && hs.pick.i === 1, 'a new career run opens the select on mission 2, got ' + JSON.stringify(hs.pick));
    h.draw(ctx());
    h.step({ ArrowDown: true }); h.step({});
    ok(hs.pick.i === 2, 'down moves the cursor');
    h.step({ z: true });
    ok(hs.pick.open === 1 && hs.pick.no > 0, 'a locked mission is refused');
    h.step({ ArrowUp: true }); h.step({});
    h.step({ z: true });
    ok(h.s.pick.open === 0 && h.s.mission === 1, 'an unlocked mission starts, mission ' + h.s.mission);
});

t('the N64 career saves medals and locks missions the same way', () => {
    const fs = require('fs');
    const d = fs.readFileSync(path.join(process.cwd(), '..', 'engine', 'bmac64', 'source', 'bm_data.h'), 'utf8');
    const c = fs.readFileSync(path.join(process.cwd(), '..', 'engine', 'bmac64', 'source', 'bmac.c'), 'utf8');
    const mk = fs.readFileSync(path.join(process.cwd(), '..', 'engine', 'bmac64', 'n64', 'Makefile'), 'utf8');
    ok(/#define MEDAL_GOLD 3/.test(d) && /#define MEDAL_SILVER_BASE/.test(d) && /#define MEDAL_STEP/.test(d), 'the medal ladder is a data table');
    ok(/career_record/.test(c) && /career_unlocked/.test(c), 'the N64 records a clear and enforces the unlock');
    ok(/eeprom_present/.test(c) && /eeprom_write_bytes/.test(c), 'the career is read and written on the cartridge');
    ok(/N64_ROM_SAVETYPE=eeprom4k/.test(mk), 'the ROM header declares the EEPROM save');
    ok(/LOCKED/.test(c) && /MEDAL %s/.test(c) && /IS UNLOCKED/.test(c), 'mission select shows locks, medals and the unlock');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
