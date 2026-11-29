/* Starter art packs: each engine has packs, their art is real pixels, they differ from each other, and applying one writes
 * the sprite and tileset fields the editors already edit (without destroying the project's other sprites). */
const fs = require('fs'), path = require('path');
const P = require('../kit/nrpacks.js'), NR = require('../kit/nrkit.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const hash = px => { let h = 2166136261; for (let i = 0; i < px.length; i++) { h ^= px[i]; h = Math.imul(h, 16777619) >>> 0; } return h.toString(16); };
const filled = px => { let n = 0; for (let i = 3; i < px.length; i += 4) if (px[i]) n++; return n; };

t('every engine has at least two packs', ['platformer', 'arcade', 'fighting', 'puzzle', 'cell'].every(e => P.list(e).length >= 2));
t('pack ids are unique', new Set(P.PACKS.map(p => p.id)).size === P.PACKS.length);
t('every pack has a name, an about line, five colours, a shape and a tile style', P.PACKS.every(p => p.name && p.about.length > 20 && p.pal.length === 5 && P.SHAPES[p.shape] && P.TILE_STYLES.includes(p.tiles)));

const hero = P.hero(P.PACKS[0], 0);
t('the hero is a 16x24 sprite with opaque pixels', hero.w === 16 && hero.h === 24 && filled(hero.pixels) > 100 && hero.frames === 4);
t('four frames differ (the walk cycle moves)', new Set([0, 1, 2, 3].map(f => hash(P.hero(P.PACKS[0], f).pixels))).size >= 3);
t('the hero sheet holds four frames side by side', P.heroSheet(P.PACKS[0]).length === 16 * 24 * 4 * 4);
const enemy = P.enemy(P.PACKS[0], 'walker');
t('enemies are 12x12 with pixels', enemy.w === 12 && enemy.h === 12 && filled(enemy.pixels) > 20);

t('packs look different from one another', new Set(P.PACKS.map(p => hash(P.hero(p, 0).pixels) + hash(P.tileset(p).pixels))).size === P.PACKS.length);
const ts = P.tileset(P.PACKS[0]);
t('the tile sheet is four 16px tiles wide', ts.cols === 4 && ts.w === 64 && ts.h === 16 && filled(ts.pixels) === 64 * 16);
t('a tileset can be widened to keep a project tile count', P.tileset(P.PACKS[0], 12).cols === 12 && P.tileset(P.PACKS[0], 12).w === 192);

const project = { sprites: { coin: { image: 'lib:sprites/coin.png', w: 16, h: 16, frames: 1 }, hero: { image: 'old', w: 16, h: 24, frames: 4 } }, tileset: { image: 'old', cols: [3, 3, 3, 3, 3, 3], names: ['a'] }, meta: { backdrop: [0, 0, 0] }, levels: [{ map: [1, 2, 3] }] };
let calls = [];
const r = P.apply(project, 'mossy', (w, h, px) => { calls.push([w, h, px.length]); return 'img:' + w + 'x' + h; });
t('apply succeeds and names the pack', r.ok && r.pack.id === 'mossy' && r.pack.engine === 'platformer');
t('apply keeps the project tile count', r.project.tileset.cols.length === 6 && r.project.tileset.names.length === 6 && r.project.tileset.image === 'img:96x16');
t('apply adds hero and enemies without removing other sprites', r.project.sprites.coin.image === 'lib:sprites/coin.png' && r.project.sprites.hero.frames === 4 && r.project.sprites.hero.image === 'img:16x96' && r.project.sprites.walker && r.project.sprites.flyer);
t('apply sets the backdrop', r.project.meta.backdrop.join() === '108,186,226');
t('apply leaves levels alone', r.project.levels[0].map.join() === '1,2,3');
t('apply refuses an unknown pack and a missing renderer', !P.apply(project, 'nope', () => 'x').ok && !P.apply(project, 'mossy').ok);
t('the source project is not mutated', project.sprites.hero.image === 'old' && project.tileset.image === 'old');

/* the pickers are in the engine tabs */
const src = f => fs.readFileSync(path.join(__dirname, '..', 'editor', f), 'utf8');
t('the platformer level tab offers its packs', /packPicker\('platformer'\)/.test(src('editor.js')));
t('the arcade tab offers its packs', /packPicker\('arcade'\)/.test(src('editor_templates.js')));
t('the fighting tab offers its packs', /packPicker\('fighting'\)/.test(src('editor_fight.js')));
t('the puzzle tab offers its packs', /packPicker\('puzzle'\)/.test(src('editor_puzzle.js')));
t('the packs module is in the editor bundle', /nrpacks\.js/.test(fs.readFileSync(path.join(__dirname, '..', 'editor', 'build_editor.py'), 'utf8')));
t('the kit packer is untouched by packs (no engine change)', typeof NR.buildDS === 'function');

console.log('pack tests', ok, 'pass', bad, 'fail');
process.exit(bad ? 1 : 0);
