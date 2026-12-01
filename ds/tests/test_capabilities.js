require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js');
require('../kit/nrfixes.js'); require('../kit/nrmatrix.js'); require('../kit/nrconsole.js'); require('../kit/nrcreativetools.js'); const C = require('../kit/nrcapabilities.js'), KAI = require('../kit/nrkitai.js'), T = require('../kit/nrtools.js'), Dev = require('../kit/nrdevtools.js'), K = require('../kit/nrenginekit.js');
let pass = 0, fail = 0; const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL', m)); };

/* 1. every capability has both sides: a place for the user and a tool for the assistant */
const a = C.audit();
ok(a.rows.length >= 60, 'the index covers the program (' + a.rows.length + ' capabilities)');
ok(a.uiMissing.length === 0, 'every capability has a user surface: missing ' + a.uiMissing.join(', '));
ok(a.aiMissing.length === 0, 'every capability has an assistant tool: missing ' + a.aiMissing.join(', '));
ok(a.ok, 'both sides present for every capability');

/* 2. nothing the assistant can do is hidden from the user: no orphan tools */
const orphans = C.orphanTools();
ok(orphans.length === 0, 'every assistant tool is in the index: orphans ' + orphans.join(', '));

/* 3. the developer tools (36) are reachable both ways */
const devIds = Dev.list().map(t => t.id);
ok(devIds.length >= 36, 'the developer tools are all indexed (' + devIds.length + ')');
ok(devIds.every(id => T.has(id)), 'every developer tool is an assistant tool');
const rows = C.ALL();
ok(devIds.every(id => rows.some(r => r.ai.includes(id) && r.fn === 'devToolsPanel')), 'every developer tool has the Developer tools panel as its user surface');

/* 4. the engine-kit tools the assistant gained all exist and are indexed */
const kitIds = KAI.ids();
ok(kitIds.length >= 10, 'engine-kit tools registered (' + kitIds.length + ')');
ok(kitIds.every(id => T.has(id)), 'each engine-kit tool is in the assistant registry');
ok(kitIds.every(id => rows.some(r => (r.ai || []).includes(id))), 'each engine-kit tool is in the capability index');

/* 5. the kit tools really drive the open game (same data the tab edits) */
let P = null;
const ctx = () => ({ P: () => P, hooks: { setProject: p => { P = p; }, markDirty: () => {} } });
let r = KAI.list_engine_kits({}, ctx());
ok(r.ok && /ds_side2d/.test(r.msg), 'list_engine_kits lists the engines');
r = KAI.open_engine_kit({ id: 'ds_side2d', title: 'Tool Made' }, ctx());
ok(r.ok && P && P.meta.title === 'Tool Made' && P.kit.engine === 'ds_side2d', 'open_engine_kit opens the starter');
r = KAI.kit_plan_check({}, ctx());
ok(r.ok && r.data && r.data.missing === 0, 'kit_plan_check says the plan is complete');
ok(/title screen/i.test(r.detail), 'kit_plan_check explains each item');
r = KAI.kit_texts({}, ctx());
ok(r.ok && r.data.length > 0, 'kit_texts lists the strings');
const titlePath = r.data.find(x => x.path.join('.') === 'meta.title');
ok(!!titlePath, 'the title string is listed with its path');
r = KAI.kit_set_text({ path: 'meta.title', value: 'Renamed By Tool' }, ctx());
ok(r.ok && P.meta.title === 'Renamed By Tool', 'kit_set_text changes the game title');
r = KAI.kit_set_sprite({ key: 'hero', sprite: 'hero_kid' }, ctx());
ok(r.ok && /hero_kid/.test(P.sprites.hero.image), 'kit_set_sprite swaps a sprite from the library');
r = KAI.kit_set_texture({ slot: 'tileset', id: 'city' }, ctx());
ok(r.ok && /tiles\/city\.png/.test(P.tileset.image), 'kit_set_texture sets the tile sheet');
r = KAI.kit_set_background({ slot: 'background', id: 'city' }, ctx());
ok(r.ok && /backgrounds\/city\.png/.test(P.background), 'kit_set_background sets the backdrop');
r = KAI.kit_timeline_rebuild({}, ctx());
ok(r.ok && P.timeline.length >= 3, 'kit_timeline_rebuild rebuilds the timeline');
P.timeline = []; r = KAI.kit_plan_complete({}, ctx());
ok(r.ok && (r.data.filled || []).length > 0 && P.timeline.length >= 2, 'kit_plan_complete fills a plan that was emptied');
r = KAI.kit_prerender({ kind: 'screen' }, ctx());
ok(r.ok && r.data.w === 256 && r.data.h === 192 && /^iVBOR/.test(r.data.pngBase64), 'kit_prerender returns a PNG at the engine resolution');
r = KAI.kit_prerender({ kind: 'card' }, ctx());
ok(r.ok && /^iVBOR/.test(r.data.pngBase64), 'kit_prerender makes the title card too');

/* 6. every tool the assistant has documents itself */
const all = T.list();
ok(all.every(t => t.id && t.about && typeof t.args === 'object'), 'every tool has an id, a description and typed args');
ok(all.every(t => !t.permission || ['read', 'workspace', 'command', 'destructive', 'release', 'network'].includes(t.permission)), 'every tool permission is one of the six documented levels (network = sends search words or a page address over the internet; off until the user switches it on)');

console.log(pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
