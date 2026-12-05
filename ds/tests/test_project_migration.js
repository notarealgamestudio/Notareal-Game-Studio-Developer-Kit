/* test_project_migration.js - an old project file (format version 1) must open as a current version 2 game.
 *
 * Files written before version 2 have no genre, art style, tile names, DS bottom screen, songs or sounds block.
 * The studio used to open them as a game missing everything added since and wrote the old shape straight back on
 * save, which is the trap recorded in docs/HANDOFF.md §1b. NRTemplates.migrate fills only what is missing.
 *
 * node ds/tests/test_project_migration.js
 */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrtemplates.js');
const fs = require('fs'), T = require('../kit/nrtemplates.js'), K = require('../kit/nrkit.js');
const LIBJ = require('../library/library.json'), GRASS = LIBJ.tilesets.find(t => t.png === 'tiles/grass.png');
let n = 0; const ok = (c, m) => { if (!c) { console.log('FAIL', m); process.exit(1); } n++; };

/* the shape a version 1 file really has: no genre, style, tile names, touch, songs or sfx */
const v1 = () => JSON.parse(JSON.stringify({
    format: 'notareal-project', version: 1, console: 'ds', preset: 'side2d',
    meta: { title: 'Old Timer', author: 'me', tagline: 'hi', lives: 3, physics: Object.assign({ preset: 'classic' }, K.PHYSICS.classic) },
    tileset: { image: 'lib:tiles/grass.png', cols: GRASS.tiles.map(t => t.col) },
    background: 'lib:backgrounds/hills.png',
    sprites: { hero: { image: 'lib:sprites/hero_austin.png', w: 16, h: 32, frames: 5 } },
    levels: [{ name: 'Keep me', w: 8, h: 4, map: new Array(32).fill(0), objects: [] }],
}));

{   // it is brought up to the current format, in place
    const p = v1(), notes = T.migrate(p, LIBJ);
    ok(p.version === 2, 'a version 1 file becomes version 2');
    ok(!!p.genre && !!p.style, 'genre and art style are filled (' + p.genre + ' / ' + p.style + ')');
    ok(Array.isArray(p.tileset.names) && p.tileset.names.length === p.tileset.cols.length, 'every tile gets a name');
    ok(p.tileset.names[1] === GRASS.tiles[1].name, 'tile names are the library tileset\'s own names');
    ok(!!(p.touch && p.touch.layout && p.touch.theme), 'the DS bottom screen has a layout and a theme');
    ok(Array.isArray(p.songs) && p.songs.length >= 1 && p.songs[0].name, 'songs are composed so Music and ROM export work');
    ok(!!p.sfx && typeof p.sfx === 'object', 'the sounds block exists');
    ok(notes.length >= 5, 'it reports what it filled (' + notes.join(', ') + ')');
}
{   // nothing the person made is replaced
    const p = v1(), before = JSON.parse(JSON.stringify(p)); T.migrate(p, LIBJ);
    ok(p.meta.title === before.meta.title && p.meta.author === before.meta.author, 'the title and author are kept');
    ok(JSON.stringify(p.tileset.cols) === JSON.stringify(before.tileset.cols), 'the tile set is kept');
    ok(JSON.stringify(p.levels) === JSON.stringify(before.levels), 'the levels are kept');
    ok(JSON.stringify(p.sprites) === JSON.stringify(before.sprites), 'the sprites are kept');
    ok(JSON.stringify(p.meta.physics) === JSON.stringify(before.meta.physics), 'tuned movement numbers are kept, not replaced');
}
{   // idempotent: opening a current file changes nothing
    const p = v1(); T.migrate(p, LIBJ); const once = JSON.stringify(p);
    ok(T.migrate(p, LIBJ).length === 0, 'a current file reports nothing to do');
    ok(JSON.stringify(p) === once, 'a current file is not changed by a second open');
}
{   // it only ever touches a Notareal project
    const o = { hello: 1 };
    ok(T.migrate(o, LIBJ).length === 0 && o.version === undefined && o.meta === undefined, 'something that is not a Notareal project is left alone');
}
{   // the genre follows the engine, and a missing movement block comes from that genre
    const p = v1(); delete p.genre; delete p.meta.physics; T.migrate(p, LIBJ);
    ok(p.genre === 'platformer', 'a side2d file with no genre becomes a platformer');
    ok(!!(p.meta.physics && p.meta.physics.preset), 'a missing movement block is filled from the genre');
    const r = v1(); r.preset = 'race'; delete r.genre; T.migrate(r, LIBJ);
    ok(r.genre === 'racing', 'a race file with no genre becomes a racing game');
}
{   // a half-written name list is rebuilt rather than trusted
    const p = v1(); p.tileset.names = ['only one']; const notes = T.migrate(p, LIBJ);
    ok(p.tileset.names.length === p.tileset.cols.length && notes.length > 0, 'a name list that does not match the tile set is rebuilt');
}
{   // the tree's own example is a current file (it used to be the version 1 trap in docs/HANDOFF.md §1b)
    const ex = JSON.parse(fs.readFileSync(__dirname + '/../examples/lakewood_run.json', 'utf8'));
    ok(ex.version === 2, 'examples/lakewood_run.json is format version 2');
    ok(T.migrate(ex, LIBJ).length === 0, 'the example needs no migration');
    ok(Array.isArray(ex.tileset.names) && ex.tileset.names.length === ex.tileset.cols.length && !!ex.touch, 'the example carries the v2 blocks');
}
console.log('project migration: ' + n + ' checks, 0 failed');
