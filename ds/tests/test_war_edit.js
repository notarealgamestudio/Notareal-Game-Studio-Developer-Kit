// 3D warfare (warfare3d): editable characters (shared cast), weapons, enemies, squads and colours
const A = require('../kit/nrarcade.js'), WR = require('../kit/nr3d_war.js'), An = require('../kit/nranim.js'); let ok = 0, bad = 0;
const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };
const stub = () => new Proxy({}, { get: (o, k) => k === 'createImageData' ? (w, h) => ({ data: new Uint8ClampedArray(w * h * 4), width: w, height: h }) : () => { }, set: () => true });
const eq = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const cast = [
    { name: 'Nova', skin: 0, hair: 1, hairc: 0, beard: 0, top: 1, pants: 2, boots: 4, height: 1.1, build: .9 },
    { name: 'Kade', skin: 4, hair: 4, hairc: 5, beard: 3, top: 6, pants: 0, boots: 1, height: 1.2, build: 1.3 }
];

/* the editor builds its panel from these kit tables: each must be published after its table exists (published too early it is undefined) */
t('the kit publishes every editable table for the editor', A.WAR_SQUADS === WR.SQUADS && !!A.WAR_WEAPONS.ar && !!A.WAR_ENEMIES.grunt && A.WARFARE_SLOTS === 2);

/* the cast's numbers become a drawable look */
const nova = An.lookFor(cast[0]), kade = An.lookFor(cast[1]);
t('cast skin uses the DS cast palette (0 lightest to 7 darkest)', eq(nova.skin, [250, 220, 200]) && eq(kade.skin, [164, 112, 80]));
t('cast hair style and hair colour are both read', nova.hairStyle === 'mohawk' && eq(nova.hair, [18, 14, 14]) && kade.hairStyle === 'bun' && eq(kade.hair, [170, 140, 90]));
t('cast clothes use the top, pants and boots gear colours', eq(nova.shirt, [40, 80, 180]) && eq(nova.pants, [30, 40, 80]) && eq(nova.shoes, [28, 28, 32]));
t('cast eyes pick an iris colour', eq(nova.eye, [90, 60, 30]) && eq(An.lookFor({ eyes: 2 }).eye, [70, 110, 170]));
t('beard 3 draws a moustache; full beard uses the hair colour', kade.mustache && !kade.beard && eq(An.lookFor({ beard: 4, hairc: 0 }).beard, [18, 14, 14]) && !nova.mustache && !nova.stubble);
t('height and build follow the character', nova.height === 1.1 && nova.bulk === .9 && kade.height === 1.2 && kade.bulk === 1.3);
t('an empty look falls back to the soldier', An.lookFor(null).helmet != null);

/* the player can be a cast member, by number */
const g = A.create('warfare3d', { rack: false, cast, player: 1 }, { seed: 7 }), s = g.s;
t('the chosen player character is drawn', eq(g.avatar.style.skin, [164, 112, 80]) && g.avatar.style.hairStyle === 'bun' && g.avatar.style.height === 1.2);
t('the chosen character name reaches the HUD', s.playerName === 'Kade' && s.castIx === 1);
t('a cast character does not change the player hitbox', s.p.h === 1.8);

/* per-enemy looks from the same cast, and the type keeps its size */
const ge = A.create('warfare3d', { rack: false, cast, enemyLooks: { grunt: 0, warden: 1 } }, { seed: 7 }), se = ge.s;
const grunt = se.en.find(e => e.type === 'grunt'), warden = se.en.find(e => e.type === 'warden'), hawk = se.en.find(e => e.type === 'hawk');
t('grunts wear the cast look picked for them', eq(grunt.actor.style.skin, [250, 220, 200]) && grunt.actor.style.height === .78);
t('wardens wear their cast look and keep the warden size', eq(warden.actor.style.skin, [164, 112, 80]) && warden.actor.style.height === 1);
t('a type with no picked look keeps its built-in style', hawk.actor.style.helmet != null);

/* a project can also pass a look object directly */
const gp = A.create('warfare3d', { rack: false, playerLook: { skin: 2, hair: 0, hairc: 1, top: 0, pants: 1, boots: 2, height: 1 } }, { seed: 1 });
t('playerLook is accepted without the shared cast', eq(gp.avatar.style.skin, [226, 180, 150]) && gp.s.playerName === '');

/* weapon stats are the project's, and the built-in table is untouched */
const gw = A.create('warfare3d', { rack: false, weapons: { ar: { name: 'Nova Rifle', dmg: 99, mag: 5 } } }, { seed: 2 }), sw = gw.s;
t('weapon name, damage and magazine come from the project', gw.arsenal.ar.name === 'Nova Rifle' && gw.arsenal.ar.dmg === 99 && sw.weapons[0].mag === 5);
t('untouched weapon stats stay at their defaults', gw.arsenal.ar.rate === 5 && gw.arsenal.ar.reserve === 224);
t('the built-in weapon table was not changed', WR.WEAPONS.ar.name === 'Assault Rifle' && WR.WEAPONS.ar.dmg === 7 && WR.WEAPONS.ar.mag === 32);
t('the rack drew the renamed weapon', (() => { try { gw.draw(stub()); return true; } catch (e) { console.log(e.message); return false; } })());

/* enemy stats are the project's, and the built-in table is untouched */
const gn = A.create('warfare3d', { rack: false, enemies: { grunt: { name: 'Mite', hp: 1, spd: 9, score: 5 } } }, { seed: 3 }), sn = gn.s;
const mite = sn.en.find(e => e.type === 'grunt');
t('enemy name, health, speed and score come from the project', mite.T.name === 'Mite' && mite.hp === 1 && mite.T.spd === 9 && mite.T.score === 5);
t('untouched enemy types keep their defaults', gn.enemyTypes.warden.hp === 45 && gn.enemyTypes.hawk.name === 'Hawk');
t('the built-in enemy table was not changed', WR.ENEMIES.grunt.name === 'Scrapper' && WR.ENEMIES.grunt.hp === 20);

/* squads are part of the editable game */
const base = A.create('warfare3d', { rack: false }, { seed: 4 }), gs = A.create('warfare3d', { rack: false, squads: { 'Hull ambush': false, 'Tower': false } }, { seed: 4 });
t('turning a squad off removes its units', gs.s.en.length === base.s.en.length - 3 && !gs.s.en.some(e => e.squad.q.name === 'Hull ambush') && !gs.s.en.some(e => e.squad.q.name === 'Tower'));
t('the other squads still spawn', gs.s.en.some(e => e.squad.q.name === 'Outpost garrison') && gs.s.en.some(e => e.squad.q.name === 'Crash site patrol'));

/* sky and accent colours are editable and parsed */
t('hex colours become RGB', eq(WR.hexRGB('#5ab0ff'), [90, 176, 255]) && eq(WR.hexRGB('ffd84a'), [255, 216, 74]) && WR.hexRGB('nope') === null);
t('the project colours reach the sky and the HUD accent', eq(gs.palette.sky, [90, 176, 255]) && eq(gs.palette.accent, [255, 216, 74]));
const gc = A.create('warfare3d', { rack: false, color: '#102030', color2: '#abcdef' }, { seed: 5 });
t('a different colour pair is used', eq(gc.palette.sky, [16, 32, 48]) && eq(gc.palette.accent, [171, 205, 239]));

/* the field still draws with all the overrides on */
try {
    const gx = A.create('warfare3d', { cast, player: 0, enemyLooks: { grunt: 1 }, weapons: { sniper: { name: 'Longshot', dmg: 120 } }, enemies: { hawk: { hp: 80 } }, squads: { 'Fuel depot': false } }, { seed: 6 });
    gx.step({ z: true }); gx.draw(stub()); gx.step({ ArrowUp: true }); gx.draw(stub());
    t('the field draws with characters, tables and squads edited', true);
} catch (e) { t('the field draws with the overrides: ' + e.message, false); }

console.log('war edit tests', ok, 'pass', bad, 'fail'); process.exit(bad ? 1 : 0);
