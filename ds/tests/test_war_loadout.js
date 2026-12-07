// 3D warfare (warfare3d): the pre-mission weapon rack, the two-weapon loadout, and config loadouts
const A = require('../kit/nrarcade.js'), WR = require('../kit/nr3d_war.js'); let ok = 0, bad = 0;
const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };
const stub = () => new Proxy({}, { get: (o, k) => k === 'createImageData' ? (w, h) => ({ data: new Uint8ClampedArray(w * h * 4), width: w, height: h }) : () => { }, set: () => true });
const tap = (g, key) => { g.step({ [key]: true }); g.step({}); };

t('the 3D route has four weapons and two slots', Object.keys(WR.WEAPONS).join() === 'ar,pistol,shotgun,sniper' && WR.SLOTS === 2 && A.WARFARE_SLOTS === 2);
t('the play-window controls lead with the weapon rack', /^Weapon rack: Left\/Right slot, Up\/Down weapon, Z deploy\./.test(A.MODES.warfare3d.controls) && /Left\+Right swap weapon/.test(A.MODES.warfare3d.controls));
t('the default loadout is the assault rifle and the Magnum', JSON.stringify(WR.loadoutFor({})) === '["ar","pistol"]');
t('a loadout drops unknown ids and duplicates and stops at two slots', JSON.stringify(WR.loadoutFor({ loadout: ['nope', 'sniper', 'sniper', 'ar', 'shotgun'] })) === '["sniper","ar"]');
t('an empty or unknown loadout falls back to the rifle and pistol', JSON.stringify(WR.loadoutFor({ loadout: [] })) === '["ar","pistol"]' && JSON.stringify(WR.loadoutFor({ loadout: ['nope'] })) === '["ar","pistol"]');
t('the rack is on by default', A.DEFAULTS.warfare3d.rack === true && A.warfareLoadoutFor === WR.loadoutFor);

/* a mission opens on the rack: two slots, all four weapons offered, fire deploys */
const g = A.create('warfare3d', {}, { seed: 3 }), s = g.s;
t('a mission opens on the weapon rack, not in the field', !!s.rack && s.rack.open && s.weapons.map(w => w.id).join() === 'ar,pistol');
t('the rack fills both slots and offers the whole arsenal', s.rack.picks.join() === 'ar,pistol' && s.rack.unlocked.length === 4);
tap(g, 'ArrowRight'); t('Right moves to the second slot', s.rack.slot === 1);
tap(g, 'ArrowDown'); t('Down changes that slot to the next weapon', s.rack.picks[1] === 'shotgun');
tap(g, 'ArrowUp'); t('Up changes it back', s.rack.picks[1] === 'pistol');
tap(g, 'ArrowLeft'); t('Left moves back to the first slot', s.rack.slot === 0);
tap(g, 'ArrowDown'); t('the first slot can be changed too', s.rack.picks[0] === 'shotgun' && s.rack.picks[1] === 'pistol');
{ const z0 = s.p.z; for (let i = 0; i < 10; i++) g.step({ ArrowUp: true }); t('the rack holds the player still', Math.abs(s.p.z - z0) < .001); }
g.step({ z: true }); g.step({});
t('fire deploys the rack with the picked pair and full magazines', !s.rack && s.loadout.join() === s.weapons.map(w => w.id).join() && s.weapons[0].mag === WR.WEAPONS[s.weapons[0].id].mag && s.weapons[1].res === WR.WEAPONS[s.weapons[1].id].reserve);
{ const z0 = s.p.z; for (let i = 0; i < 10; i++) g.step({ ArrowUp: true }); t('after deploying the player can move', s.p.z > z0 + .1); }

/* a project can name its own pair and skip the rack */
const g2 = A.create('warfare3d', { rack: false, loadout: ['sniper'] }, { seed: 3 }), s2 = g2.s;
t('rack:false starts in the field with the project loadout', !s2.rack && s2.weapons.length === 1 && s2.weapons[0].id === 'sniper');
const q = A.create('warfare3d', { loadout: ['shotgun', 'sniper', 'ar'] }, { seed: 2 }), qs = q.s;
t('the rack is seeded from the project loadout (first two)', qs.rack && qs.rack.picks.join() === 'shotgun,sniper');

/* dropped weapons still work after deploying */
const g3 = A.create('warfare3d', { rack: false }, { seed: 4 }), s3 = g3.s;
s3.pick.push({ k: 'weapon', id: 'sniper', x: s3.p.x, z: s3.p.z, y: 0 }); g3.step({});
t('a dropped weapon still replaces the held one in the field', s3.weapons.some(w => w.id === 'sniper'));

/* both screens draw with a plain 2D context */
try { g.draw(stub()); A.create('warfare3d', {}, { seed: 5 }).draw(stub()); t('the rack and the field draw without errors', true); } catch (e) { t('the rack draws without errors: ' + e.message, false); }

console.log('war loadout tests', ok, 'pass', bad, 'fail'); process.exit(bad ? 1 : 0);
