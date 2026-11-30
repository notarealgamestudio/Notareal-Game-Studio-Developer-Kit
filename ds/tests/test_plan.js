require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js'); require('../kit/nr3d_war.js'); require('../kit/nr3d_store.js'); require('../kit/nr3d_rpg.js'); require('../kit/nrgradius.js');
const K = require('../kit/nrenginekit.js'), PN = require('../kit/nrplan.js'), T = require('../kit/nrtimeline.js'), A = require('../kit/nrarcade.js');
let pass = 0, fail = 0; const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL', m)); };

/* the plan every engine is held to, item by item */
const items = PN.items();
ok(items.length >= 13, 'the plan has every item the audits name (' + items.length + ')');
for (const id of ['title', 'gameplay', 'ending', 'music', 'sfx', 'banner', 'bottomscreen', 'cast', 'art', 'editors', 'timeline', 'prerender', 'playable'])
    ok(items.some(i => i.id === id), 'the plan includes ' + id);

/* every engine: nothing missing once the starter is opened */
const all = PN.auditAll();
ok(all.engines === K.KITS.length, 'the audit covers every engine (' + all.engines + ')');
ok(all.ok, 'no engine is missing a planned item: ' + PN.missingAll().join(' | '));

for (const kit of K.KITS) {
    const P = K.start(kit.id, { seed: 6 }), a = PN.audit(P, kit);
    ok(a.missing === 0, kit.id + ' has no missing plan item');
    /* the filled plan is a real game loop, not empty boxes */
    const types = (P.timeline || []).map(s => s.type);
    ok(types[0] === 'title', kit.id + ' opens on the title screen');
    ok(types[types.length - 1] === 'credits', kit.id + ' ends on credits');
    ok(types.length >= 3, kit.id + ' has title, the game and credits (' + types.join(',') + ')');
    ok(T.validate(P, kit.console).errors.length === 0, kit.id + ' timeline validates for ' + kit.console);
    ok((P.cast || []).length > 0, kit.id + ' has the shared cast');
    ok(P.background || (P.assets && (P.assets.sky || P.assets.land)), kit.id + ' has art');
    if (kit.console === 'ds') {
        ok(P.banner && P.banner.title, kit.id + ' has a DS banner');
        ok((P.ds.bottomScreen.buttons || []).filter(b => b && b.label).length >= 2, kit.id + ' has bottom-screen buttons');
        for (const b of P.ds.bottomScreen.buttons) ok(b.action !== 'scene' || types.length && (P.timeline || []).some(s => s.id === b.target), kit.id + ' button "' + b.label + '" points at a real step');
    }
    /* the plan is idempotent: running it again changes nothing */
    const before = JSON.stringify({ t: P.timeline, b: P.banner, d: P.ds, c: P.cast, a: P.assets, f: P.fight });
    const again = PN.complete(P, kit);
    ok(again.filled.length === 0, kit.id + ' plan is complete already (' + again.filled.join(',') + ')');
    ok(before === JSON.stringify({ t: P.timeline, b: P.banner, d: P.ds, c: P.cast, a: P.assets, f: P.fight }), kit.id + ' running the plan again changes nothing');
}

/* the engine-specific content the audits promise actually lands in the project */
const ds = K.start('ds_side2d');
ok(ds.cutscenes.length >= 2 && ds.cutscenes.some(c => c.when === 'intro') && ds.cutscenes.some(c => c.when === 'ending'), 'DS platformer gets intro + ending cutscenes');
const skate = K.start('ds_skate3d');
ok(skate.skatepark && skate.skatepark.on && skate.skatepark.rails.length > 0, 'skate starter has a custom SKPK park');
ok(skate.skatepark.letters.length === 7, 'the park has all 7 letters');
const shmup = K.start('ds_arcade');
const nova = shmup.arcade.cfg.campaign === 'gradius' ? A.gradiusCampaign() : null;
ok((shmup.arcade.cfg.design && shmup.arcade.cfg.design.waves.length >= 2 && shmup.arcade.cfg.design.boss.hp > 0) || (nova && nova.stages.length === 4 && nova.stages.every(s => s.boss && s.boss.hp > 0)), 'shoot-em-up starter has its own waves and boss (or the four-stage Nova campaign)');
ok(!!A.MODES[shmup.arcade.mode], 'the design belongs to a real arcade mode');
const kart = K.start('snes_kart');
ok(kart.arcade.cfg.design.track.length >= 3, 'SNES kart starter has a designed track');
const wr = K.start('ds_wrestling');
ok(wr.fight.ring && wr.fight.ring.floor, 'wrestling starter has a ring');
ok(K.start('ds_fight').fight.moveset === true, 'fighter starter uses the move set');

/* the capability matrix says, per engine, what that engine's own plan is */
const caps = all.rows.map(r => ({ id: r.engine, caps: (r.caps || []).map(c => c.id + ':' + c.status) }));
ok(caps.every(c => c.caps.length > 0), 'every engine reports its own capabilities');
ok(caps.filter(c => c.caps.some(x => x.endsWith(':missing'))).length === 0, 'no engine capability is simply missing: ' + caps.filter(c => c.caps.some(x => x.endsWith(':missing'))).map(c => c.id).join(','));
ok(caps.find(c => c.id === 'gb_moonlight').caps.includes('maps:partial'), 'Moonlight Holler offers map editing and reports the untouched starter honestly');
ok(caps.find(c => c.id === 'snes_basket').caps.includes('colors:done'), 'SNES basketball exports team and court colours');
ok(caps.find(c => c.id === 'snes_basket').caps.includes('teams:partial'), 'SNES basketball honestly reports built-in names and ratings');
ok(caps.find(c => c.id === 'snes_kart').caps.includes('colors:done'), 'SNES kart exports the track designer\'s grass colour');
ok(caps.find(c => c.id === 'snes_kart').caps.includes('track:partial'), 'SNES kart honestly reports the fixed circuit shape');

console.log(pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
