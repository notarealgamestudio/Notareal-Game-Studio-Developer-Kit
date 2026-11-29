/* Starter 3D packs: every 3D engine has packs, each pack is a real skyline + ground + wall texture and a character
 * look, applying one fills the Asset library slots and the engine's hero look, the skate pack fills the shared cast,
 * and the pickers sit in the tabs that own those engines. */
const fs = require('fs'), path = require('path');
const P = require('../kit/nrpacks.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const hash = px => { let h = 2166136261; for (let i = 0; i < px.length; i++) { h ^= px[i]; h = Math.imul(h, 16777619) >>> 0; } return h.toString(16); };
const opaque = px => { for (let i = 3; i < px.length; i += 4) if (px[i] < 255) return false; return true; };

const ENGINES = ['warfare', 'sandbox', 'store', 'rpg', 'frontier', 'skate'];
t('all six 3D engines have at least two packs', ENGINES.every(e => P.list3d(e).length >= 2));
t('engines3d lists exactly those engines', P.engines3d().sort().join() === [...ENGINES].sort().join());
t('3D pack ids are unique', new Set(P.PACKS3D.map(p => p.id)).size === P.PACKS3D.length);
t('every 3D pack names its engine, has a name and an about line', P.PACKS3D.every(p => ENGINES.includes(p.engine) && p.name && p.about.length > 30));
t('every sky style is known', P.PACKS3D.every(p => P.SKY3D_STYLES.includes(p.sky.sil)));
t('every ground style is known', P.PACKS3D.every(p => P.LAND3D_STYLES.includes(p.land.style)));
t('every wall style is known', P.PACKS3D.every(p => P.WALL3D_STYLES.includes(p.wall.style)));
t('every character look has skin, hair, shirt, pants and shoes colours and a body size',
    P.PACKS3D.every(p => ['skin', 'hair', 'shirt', 'pants', 'shoes'].every(k => Array.isArray(p.look[k]) && p.look[k].length === 3 && p.look[k].every(v => v >= 0 && v <= 255)) && typeof p.look.height === 'number' && typeof p.look.bulk === 'number'));
t('the skate packs carry the numeric sliders the skate ROM reads', P.list3d('skate').every(p => p.skate && p.skate.skin >= 0 && p.skate.top >= 0 && p.skate.boots >= 0));

const first = P.PACKS3D[0], tx = P.textures3d(first);
t('the skyline is a 256x96 opaque backdrop', tx.sky.w === 256 && tx.sky.h === 96 && tx.sky.pixels.length === 256 * 96 * 4 && opaque(tx.sky.pixels));
t('the ground and wall are 32x32 opaque tiles', tx.land.w === 32 && tx.land.h === 32 && tx.wall.w === 32 && opaque(tx.land.pixels) && opaque(tx.wall.pixels));
t('sky, ground and wall are all different pictures', new Set([tx.sky, tx.land, tx.wall].map(i => hash(i.pixels))).size === 3);
t('every 3D pack looks different from the others', new Set(P.PACKS3D.map(p => { const x = P.textures3d(p); return hash(x.sky.pixels) + hash(x.land.pixels) + hash(x.wall.pixels); })).size === P.PACKS3D.length);
t('the ground tile is not one flat colour', new Set([...P.land3d(first).pixels].filter((_, i) => i % 4 === 0)).size > 8);
t('the skyline has a horizon silhouette (the bottom rows differ from the top)', hash(tx.sky.pixels.subarray(0, 256 * 20 * 4)) !== hash(tx.sky.pixels.subarray(256 * 70 * 4)));

const project = {
    assets: { sky: 'old-sky', land: 'old-land', wall: 'old-wall', buildings: ['building_house'], props: ['prop_tree'], imports: { sky: [], land: [], building: [{ id: 'b1' }], prop: [] } },
    arcade: { mode: 'warfare3d', cfg: { title: 'My War', difficulty: 2 } }, meta: { title: 'Test' }, levels: [{ map: [1, 2, 3] }]
};
let calls = [];
const r = P.apply3d(project, 'ashfront', (w, h, px) => { calls.push([w, h, px.length]); return 'img:' + w + 'x' + h; });
t('apply3d succeeds and names the pack and its style key', r.ok && r.pack.id === 'ashfront' && r.pack.engine === 'warfare' && r.styleKey === 'pack_ashfront');
t('apply3d fills the three asset-library texture slots', r.project.assets.sky === 'img:256x96' && r.project.assets.land === 'img:32x32' && r.project.assets.wall === 'img:32x32');
t('apply3d renders three images', calls.length === 3 && calls[0][2] === 256 * 96 * 4);
t('apply3d keeps the building and prop picks and their imports', r.project.assets.buildings.join() === 'building_house' && r.project.assets.props.join() === 'prop_tree' && r.project.assets.imports.building[0].id === 'b1');
t('apply3d keeps the engine settings and only adds the look', r.project.arcade.mode === 'warfare3d' && r.project.arcade.cfg.title === 'My War' && r.project.arcade.cfg.difficulty === 2 && r.project.arcade.cfg.hero === 'pack_ashfront');
t('apply3d writes a full character look', r.project.arcade.cfg.heroStyle.shirt.join() === '92,110,74' && r.project.arcade.cfg.heroStyle.height === 1.04);
t('apply3d leaves levels and meta alone', r.project.levels[0].map.join() === '1,2,3' && r.project.meta.title === 'Test');
t('apply3d does not mutate the source project', project.assets.sky === 'old-sky' && !project.arcade.cfg.heroStyle);

const fresh = P.apply3d({}, 'polar', () => 'img');
t('apply3d can start a 3D game from an empty project', fresh.ok && fresh.project.arcade.mode === 'warfare3d' && fresh.project.assets.sky === 'img' && fresh.project.assets.buildings.length === 0);

const sk = P.apply3d({ cast: [{ name: 'Riley', sex: 1, games: { wrestling: true, skate: true } }] }, 'bowlbash', () => 'img');
t('the skate pack writes the skater sliders into the engine config', sk.project.arcade.mode === 'skate' && sk.project.arcade.cfg.skin === 4 && sk.project.arcade.cfg.top === 6 && sk.project.arcade.cfg.__s3 === 1);
t('the skate pack updates the existing skater in the shared cast', sk.project.cast.length === 1 && sk.project.cast[0].name === 'Riley' && sk.project.cast[0].sex === 1 && sk.project.cast[0].skin === 4 && sk.project.cast[0].games.skate === true);
const sk2 = P.apply3d({}, 'downtown', () => 'img');
t('the skate pack creates a skater when there is no cast', sk2.project.cast.length === 1 && sk2.project.cast[0].skin === 2 && sk2.project.cast[0].games.skate === true);

t('apply3d refuses an unknown pack', !P.apply3d(project, 'nope', () => 'img').ok);
t('apply3d refuses a missing image renderer', !P.apply3d(project, 'ashfront').ok);

/* the pickers are in the tabs that own the engines */
const src = f => fs.readFileSync(path.join(__dirname, '..', 'editor', f), 'utf8');
t('the arcade tab picks packs for warfare, sandbox, store, RPG, frontier and skate', /packPicker3d\(e3\)/.test(src('editor_templates.js')) && /warfare3d: 'warfare'/.test(src('editor_templates.js')) && /rpg3d: 'rpg'/.test(src('editor_templates.js')));
t('the frontier tab offers its packs', /packPicker3d\('frontier'\)/.test(src('editor_frontier.js')));
t('the store builder offers its packs', /packPicker3d\('store'\)/.test(src('editor_store.js')));
t('the skate park builder offers its packs', /packPicker3d\('skate'\)/.test(src('editor_skatepark.js')));
t('the picker lives in the shared editor script', /function packPicker3d/.test(src('editor.js')) && /NRPacks\.apply3d/.test(src('editor.js')));
t('the packs module is in the editor bundle', /nrpacks\.js/.test(fs.readFileSync(path.join(__dirname, '..', 'editor', 'build_editor.py'), 'utf8')));

/* the 3D engines read the pack's look */
const kit = f => fs.readFileSync(path.join(__dirname, '..', 'kit', f), 'utf8');
t('the sandbox engine uses the pack look', /C\.heroStyle \|\| An\.STYLES\[C\.hero\]/.test(kit('nr3d_sandbox.js')));
t('the store engine uses the pack look', /C\.heroStyle \|\| An\.STYLES\[C\.hero\]/.test(kit('nr3d_store.js')));
t('the RPG engine uses the pack look', /C\.heroStyle \|\| \{\}/.test(kit('nr3d_rpg.js')));
t('the warfare engine uses the pack look', /C\.heroStyle \|\| An\.STYLES\.soldier/.test(kit('nr3d_war.js')));

console.log('3D pack tests', ok, 'pass', bad, 'fail');
process.exit(bad ? 1 : 0);
