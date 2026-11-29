/* test_ds_screens.js - every DS game uses both screens the way its engine can: the recommended touch layout per
 * game type, what each screen shows, setting it up on a project, and the game-plan check.
 * Runs from ds/tools: node ../tests/test_ds_screens.js */
const NT = require('../kit/nrtouch.js');
const Plan = require('../kit/nrplan.js');
const K = require('../kit/nrenginekit.js');
const genres = require('../presets/genres.json');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const kitOf = (engine, id) => K.KITS.find(k => k.engine === engine && (!id || k.id === id)) || { id: 'x', name: 'x', console: 'ds', engine: engine };

t('every game type has a bottom-screen layout that exists', () => {
    for (const g of genres.types) ok(NT.LAYOUTS[g.touch_layout], 'genre "' + g.name + '" names unknown layout ' + g.touch_layout);
    ok(genres.types.length > 20, 'the genre list is loaded (' + genres.types.length + ' types)');
});

t('the recommended layout follows what the game is', () => {
    const L = (g, m) => NT.recommend(g, m);
    ok(L('platformer').id === 'mapscreen', 'a platformer gets the live map, got ' + L('platformer').id);
    ok(L('action_adventure').id === 'mapscreen', 'an adventure gets the map');
    ok(L('jrpg').id === 'command', 'an RPG gets the command menu, got ' + L('jrpg').id);
    ok(L('rpg').id === 'command', 'an RPG world gets the command menu');
    ok(L('racing').id === 'stats', 'a racer gets the stats panel');
    ok(L('fighting').id === 'stats', 'a fighter gets the stats panel');
    ok(L('shmup').id === 'quickbar', 'a shooter gets the quick bar');
    ok(L('puzzle_falling').id === 'quickbar', 'a puzzle game gets the quick bar');
    ok(L('mystery').id === 'stats', 'an unknown type falls back to stats');
    for (const g of ['platformer', 'jrpg', 'racing', 'shmup']) { const r = L(g); ok(r.why && r.why.length > 20, g + ' needs a reason shown in the editor'); ok(r.layout.items.length > 3, g + ' layout must have items'); }
});

t('each engine says what its two screens show and what the kit can drive', () => {
    const s = NT.SCREENS;
    ok(s.side2d.control === 'tpad' && /map/i.test(s.side2d.bottom), '2D games drive the touch layout and show a map or stats');
    ok(s.world.control === 'panel' && /items/i.test(s.world.bottom), 'town games show Map/World/Items/Chests');
    ok(s.world3d.control === 'builtin' && /inventory/i.test(s.world3d.bottom) && /save/i.test(s.world3d.bottom) && /map/i.test(s.world3d.bottom), '3D games have map, inventory and save on the bottom screen');
    ok(s.none.control === 'none' && /cannot|no second/i.test(s.none.bottom), 'an engine with no second screen says so');
    for (const k of Object.keys(s)) ok(s[k].top && s[k].bottom, k + ' needs both screens described');
});

t('the engine is recognised from the project', () => {
    ok(NT.engineFor({ levels: [{}] }) === 'side2d', 'levels = 2D game');
    ok(NT.engineFor({ world: { maps: [{}] } }) === 'world', 'a world project = town engine');
    ok(NT.engineFor({ arcade: { mode: 'sandbox3d' } }) === 'world3d', 'a 3D arcade mode = 3D world engine');
    ok(NT.engineFor({ arcade: { mode: 'shmup' } }) === 'arcade', 'a minigame = arcade engine');
    ok(NT.engineFor({ puzzle: {} }) === 'puzzle', 'puzzle project');
    ok(NT.engineFor({}) === 'other', 'unknown project');
});

t('setting up a DS project fills the screen its engine reads', () => {
    const p = { console: 'ds', genre: 'platformer', levels: [{}], touch: { theme: 'sleek' } };
    const r = NT.apply(p);
    ok(r.ok && r.layout === 'mapscreen', 'a platformer is set to the map layout');
    ok(p.touch.layout === 'mapscreen' && p.touch.theme === 'sleek', 'layout set, theme kept');
    ok(p.touch.items === undefined, 'no per-button overrides are left behind');
    const w = { console: 'ds', genre: 'jrpg', world: { maps: [{}], panel: false } };
    const rw = NT.apply(w);
    ok(rw.ok && w.world.panel === true, 'a DS town game gets the Map/World/Items/Chests panel');
    const d3 = { console: 'ds', genre: 'open_world_3d', arcade: { mode: 'sandbox3d', cfg: {} } };
    const r3 = NT.apply(d3);
    ok(r3.ok && r3.engine === 'world3d', '3D games are recognised');
    ok(!d3.touch, 'the 3D engine draws its own screen, so no touch layout is added');
    const pc = { console: 'snes', levels: [{}] };
    ok(!NT.apply(pc).ok, 'other consoles are refused');
});

t('the game plan checks the bottom screen per engine', () => {
    const side = { console: 'ds', genre: 'platformer', levels: [{}], meta: { title: 'x' } };
    const kit = kitOf('side2d', 'ds_side2d');
    const a1 = Plan.audit(side, kit).items.find(i => i.id === 'bottomscreen');
    ok(a1.status === 'missing', 'a 2D DS game without a touch layout is flagged, got ' + a1.status);
    NT.apply(side);
    const a2 = Plan.audit(side, kit).items.find(i => i.id === 'bottomscreen');
    ok(a2.status === 'done', 'after setup it is done, got ' + a2.status);
    const world = { console: 'ds', genre: 'jrpg', world: { maps: [{}], panel: false }, meta: { title: 'x' } };
    const aw = Plan.audit(world, kitOf('world')).items.find(i => i.id === 'bottomscreen');
    ok(aw.status === 'missing', 'a DS town game with the panel off is flagged, got ' + aw.status);
    NT.apply(world);
    ok(Plan.audit(world, kitOf('world')).items.find(i => i.id === 'bottomscreen').status === 'done', 'the panel turns it to done');
    const d3 = { console: 'ds', genre: 'open_world_3d', arcade: { mode: 'sandbox3d', cfg: {} }, meta: { title: 'x' } };
    ok(Plan.audit(d3, kitOf('arcade', 'ds_arcade')).items.find(i => i.id === 'bottomscreen').status === 'done', 'the 3D engine counts as done from its own bottom screen');
    const snes = { console: 'snes', levels: [{}], meta: { title: 'x' } };
    ok(Plan.audit(snes, K.KITS.find(k => k.console === 'snes')).items.find(i => i.id === 'bottomscreen').status === 'na', 'non-DS consoles are not applicable');
});

t('the recommended layouts draw', () => {
    for (const id of ['mapscreen', 'command', 'stats', 'quickbar']) { const im = NT.render(NT.layout(id).items, 'cute'); ok(im.w === 256 && im.h === 192 && im.data.length === 256 * 192 * 4, id + ' renders'); }
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
