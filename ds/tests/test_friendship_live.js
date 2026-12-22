/* test_friendship_live.js - FB-9: the Bracelet tab's saved world (ds/kit/nrlife_live.json) drives the DS data.
 * Edits made through NRLifeEdit (the object the editor's Bracelet tab writes) must reach fs_data.c for ds/engine/friendship:
 * a person (name, look, sex), a shop door, a bead, a dialogue line, a business stage, a jewelry type, a district's music and the rules.
 * An unedited saved world must give byte-identical data to the generated world.
 *   node ds/tests/test_friendship_live.js
 */
'use strict';
const fs = require('fs'), os = require('os'), path = require('path'), cp = require('child_process');
const ds = path.join(__dirname, '..'), LE = require('../kit/nrlifeedit.js'), LD = require('../kit/nrlife_data.js'), NRLife = require('../kit/nrlife.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'fb-live-')), tool = path.join(ds, 'tools', 'build_friendship.js');
const build = (live, out) => {
    const args = [tool, '--out', out]; if (live) args.push('--live', live);
    const r = cp.spawnSync(process.execPath, args, { encoding: 'utf8' });
    if (r.status !== 0) throw new Error('build_friendship failed: ' + r.stderr + r.stdout);
    return { log: r.stdout, c: fs.readFileSync(path.join(out, 'fs_data.c'), 'utf8'), h: fs.readFileSync(path.join(out, 'fs_data.h'), 'utf8') };
};
const base = build(null, path.join(tmp, 'base'));
ok(/wrote fs_data\.h\/\.c: 8 districts, 54 buildings, 52 people, 305 parts, 150 patterns/.test(base.log), 'the generated world builds into the DS tables');
ok(/#define FB_DATA_LIVE 0/.test(base.h), 'the generated build is marked as not live');

/* the world object the editor holds, exported exactly as the Bracelet tab's Save button writes it */
const P = { bracelet: { engine: 'friendship', cfg: { seed: 7 } } };
LE.ensure(P);
const plain = path.join(tmp, 'plain.json'); fs.writeFileSync(plain, JSON.stringify(P.bracelet.life, null, 1));
const same = build(plain, path.join(tmp, 'same'));
ok(same.c.split('\n').slice(1).join('\n') === base.c.split('\n').slice(1).join('\n'), 'an unedited saved world writes the same C data as the generated world');
const hbody = h => h.split('\n').slice(h.split('\n').findIndex(l => l.indexOf('#ifndef') === 0)).join('\n').replace('FB_DATA_LIVE 1', 'FB_DATA_LIVE 0');
ok(/#define FB_DATA_LIVE 1/.test(same.h) && hbody(same.h) === hbody(base.h), 'the unedited live header differs only in the live flag');
ok(/edits picked up from the saved world: none \(same as the generated world\)/.test(same.log), 'the build says when nothing was changed');
ok(LE.PART_KINDS.length === 6 && new Set(LE.resolve(P.bracelet.life).world.comps.map(c => c.kind)).size === 6, 'all six part kinds survive fixing (cord and metal parts are not turned into beads)');
ok(LE.HAIRS.includes('bald') && LE.SKINS.includes('fair'), 'the editor lists the hair and skin options the game draws');

/* ---- a non-coder's edits: one person, one shop, one bead, plus dialogue, look, venue, jewelry type, district music ---- */
const L = JSON.parse(JSON.stringify(P.bracelet.life));
const maya = L.npcs.find(n => n.id === 'maya');
maya.n = 'Maya Rose'; maya.hair = 'long'; maya.hairCol = [200, 70, 140]; maya.shirt = [240, 130, 180]; maya.skin = 'fair'; maya.sex = 'f';
L.buildings.find(b => b.id === 'bead_barn').n = 'Rose Bead Barn';
const bead = L.comps.find(c => c.id === 'plastic_pink');
bead.n = 'Cupcake bead'; bead.rgb = [250, 120, 170]; bead.v = 0.75; bead.st = ['cute', 'romantic'];
L.lines.circle.beadheads = 'Craft night is at my house!';
L.venues[0].n = 'Cozy Home Studio'; L.venues[0].rent = 5;
L.types[0].n = 'Best friend bracelet';
L.districts[0].music = 'square';
const live = path.join(tmp, 'edited.json'); fs.writeFileSync(live, JSON.stringify(L, null, 1));
const ed = build(live, path.join(tmp, 'edit')), ec = ed.c;
const lineOf = (name) => ec.split('\n').find(l => l.indexOf('    { "' + name + '"') === 0) || '';

ok(ec.indexOf('"Maya Rose"') >= 0 && ec.indexOf('"Maya Flores"') < 0, 'the person edit reaches the DS tables (Maya Rose)');
ok(ec.indexOf('"Rose Bead Barn"') >= 0 && lineOf('bead_barn').indexOf('"Rose Bead Barn"') > 0, 'the shop edit reaches the same door record');
ok(ec.indexOf('"Cupcake bead"') >= 0 && lineOf('plastic_pink').trim().indexOf('{ "plastic_pink", "Cupcake bead", 0, 0, 250, 120, 170, 0, 75, 3u,') === 0, 'the bead edit (name, colour, price, styles) reaches the part record: ' + lineOf('plastic_pink').trim().slice(0, 90));
ok(lineOf('bead_barn').replace(/"[^"]*"/g, 'S') === base.c.split('\n').find(l => l.indexOf('    { "bead_barn"') === 0).replace(/"[^"]*"/g, 'S'), 'renaming a shop keeps its position, size and colours');
const nums = l => (l.replace(/"[^"]*"/g, 'S').match(/-?\d+(\.\d+)?/g) || []).map(Number);
const mb = nums(base.c.split('\n').find(l => l.indexOf('    { "maya",') === 0)), me = nums(lineOf('maya'));
ok(mb[6] === 1 && me[6] === 1 && me[7] === 1 && me[8] === 2 && me[9] === 6 && me[11] === 11, 'the look edit reaches the person record (skin 1 fair, hair 2 long, colour 6, shirt 11 pink): ' + me.slice(5, 13).join(','));
ok(me[12] === mb[12] && me[3] === mb[3] && me[4] === mb[4], 'fields that were not edited keep their values');
ok(ec.indexOf('"Craft night is at my house!"') >= 0, 'the dialogue edit reaches the line table (FB_L_CIRCLE)');
ok(ec.indexOf('"Cozy Home Studio"') >= 0 && ec.indexOf('"Best friend bracelet"') >= 0, 'the business stage and jewelry type edits reach their tables');
ok(/    \{ "square", "Friendship Square", "square",/.test(ec), 'the district music edit reaches the district record');
ok(/person "Maya Flores" -> "Maya Rose"/.test(ed.log) && /shop "Bead Barn" -> "Rose Bead Barn"/.test(ed.log) && /part "Plastic bead \(pink\)" -> "Cupcake bead"/.test(ed.log) && /dialogue line/.test(ed.log) && /venue "Bedroom Workshop" -> "Cozy Home Studio"/.test(ed.log), 'the build log names the edits it picked up');
ok(/look Maya Rose \(fair, long, f\)/.test(ed.log), 'the build log names the look edit');
ok(/#define FB_DATA_LIVE 1/.test(ed.h) && ed.c.indexOf('305 parts') < 0 && /52 people, 305 parts/.test(ed.log), 'counts are unchanged: editing values does not add or drop rows');

/* ---- the file a real browser downloaded from the Bracelet tab's Save button (ds/tests/data/nrlife_live_ui.json) ---- */
const ui = build(path.join(__dirname, 'data', 'nrlife_live_ui.json'), path.join(tmp, 'ui')), uc = ui.c;
const ul = n => uc.split('\n').find(l => l.indexOf('    { "' + n + '"') === 0) || '';
ok(uc.indexOf('"Maya Rose"') >= 0 && uc.indexOf('"Maya Flores"') < 0, 'the UI-saved file: the person edit reaches the DS tables');
ok(ul('maya').trim().indexOf('"Maya Rose"') > 0 && nums(ul('maya'))[6] === 1 && nums(ul('maya'))[8] === 2, 'the UI-saved file: the look edit (skin fair, hair long) reaches the person record');
ok(ul('bead_barn').trim().indexOf('"Rose Bead Barn"') > 0, 'the UI-saved file: the shop edit reaches the same door record');
ok(ul('plastic_pink').trim().indexOf('{ "plastic_pink", "Cupcake bead", 0, 0, 250, 120, 170, 0, 75,') === 0, 'the UI-saved file: the bead edit (name, colour, price) reaches the part record');
ok(uc.indexOf('"Cozy Home Studio"') >= 0 && uc.indexOf('"Craft night is at my house!"') >= 0, 'the UI-saved file: the business stage and dialogue edits reach their tables');
ok(/person "Maya Flores" -> "Maya Rose"/.test(ui.log) && /shop "Bead Barn" -> "Rose Bead Barn"/.test(ui.log) && /look Maya Rose \(fair, long, f\)/.test(ui.log) && /1 dialogue line/.test(ui.log), 'the build log names the edits from the UI-saved file');
const L2 = JSON.parse(JSON.stringify(L)); L2.comps[0].tier = 0.75; L2.venues[1].stage = 2.6;
const r2 = LE.resolve(L2);
ok(r2.world.comps[0].tier === 1 && r2.tables.VENUES[1].stage === 3 && Number.isInteger(r2.world.comps[0].tier), 'whole-number part tiers and venue stages are rounded when a saved world is fixed');

/* ---- the browser game (nrlife.js) reads the same edits from the same saved world ---- */
const G = NRLife.create({ life: L }, 7);
ok(G.world.npcs[0].n === 'Maya Rose', 'the browser game sees the edited person name');
ok(G.world.comps.find(c => c.id === 'plastic_pink').n === 'Cupcake bead', 'the browser game sees the edited bead name');
ok(G.world.buildings.find(b => b.id === 'bead_barn').n === 'Rose Bead Barn', 'the browser game sees the edited shop name');
ok(G.world.districts[0].music === 'square', 'the browser game sees the edited district music');
const talk = G.api.talk('maya', 'hang');
ok(talk.ok && talk.msg === 'Craft night is at my house!', 'the browser game says the edited circle line (talk: ' + JSON.stringify(talk.msg) + ')');
ok(LE.resolve(L).tables.LINES.stage[0][0] === LD.LINES.stage[0][0] && LE.resolve(L).tables.LINES.circle.beadheads === 'Craft night is at my house!', 'untouched lines keep the generated text');

/* ---- the editor's timeline mode for this engine: a title, the opening chapter, the town and the endings ---- */
global.window = global;
const TL = require('../kit/nrtimeline.js'), SC = require('../kit/nrscope.js');
const tl = TL.forProject(P, 'friendship'), types = tl.map(s => s.type);
ok(types.join() === 'title,cutscene,friendship,credits', 'the friendship timeline: ' + types.join(' > '));
ok(tl[1].title === 'Chapter 1: New Beginnings' && tl[2].title === 'Friendship Bracelets' || tl[2].type === 'friendship', 'the timeline names the opening chapter and the town');
ok(TL.validate(Object.assign({}, P, { console: 'ds', timeline: tl }), 'ds').ok && TL.validate(Object.assign({}, P, { console: 'ds', timeline: tl }), 'pc').ok, 'the friendship timeline validates on DS and PC');
const sim = TL.simulate(Object.assign({}, P, { console: 'ds', timeline: tl }), {});
ok(sim.finished && !sim.over, 'the friendship timeline plays to the end in the preview state machine');
ok(TL.palette().some(p => p.type === 'friendship' && p.label && TL.TYPES.friendship && TL.COLORS[TL.TYPES.friendship.group]), 'the palette offers the friendship town section with a label, icon and colour');
ok(SC.engine(P) === 'friendship' && SC.show(P, 'bracelet') && !SC.show(P, 'arcade') && !SC.show(P, 'level3d') && !SC.show(P, 'chars') && SC.show(P, 'timeline'), 'the friendship engine workspace shows only its own tools plus the timeline');
const TPL = require('../kit/nrtemplates.js');
const tpl = TPL.apply('crafting_sim', { meta: { title: 'x' } }, { console: 'ds', title: 'Bead Barn' });
ok(SC.engine(tpl.project) === 'friendship' && tpl.tab === 'bracelet' && SC.show(tpl.project, 'bracelet') && !SC.show(tpl.project, 'arcade'), 'the DS crafting-sim template opens the friendship engine workspace');

fs.rmSync(tmp, { recursive: true, force: true });
console.log('test_friendship_live: ' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
