/* The face tools (kit/nrfaces.js): one face model for every 3D game.
 *   node ds/tests/test_faces.js
 */
const fs = require('fs'), path = require('path');
const F = require('../kit/nrfaces.js'), A = require('../kit/nrartstyle.js'), K = require('../kit/nrkit.js');
let pass = 0, fail = 0;
const t = (n, c, m) => { if (c) { pass++; console.log('PASS ' + n); } else { fail++; console.log('FAIL ' + n + (m ? ': ' + m : '')); } };
const digest = im => { let h = 0; for (let i = 0; i < im.data.length; i += 4) h = (h * 31 + im.data[i] + im.data[i + 1] * 3 + im.data[i + 2] * 7) >>> 0; return h; };
const inData = src => /^data:image\/png;base64,[A-Za-z0-9+/=]+$/.test(src || '');
const ROOT = path.join(__dirname, '..');

/* ---- the look: whichever numbers or colours a game stores ---- */
t('indices become a look (wrestling / skater records)', (() => {
    const l = F.look({ name: 'Rival', skin: 4, hairc: 3, hair: 5, beard: 2, eyes: 1, paint: 1 });
    return Array.isArray(l.skin) && l.skin.length === 3 && l.hairStyle === 5 && l.beard === 2 && l.eyes === 1 && l.paint === 1;
})());
t('colours are kept exactly (the store\'s actor styles)', (() => {
    const l = F.look({ name: 'Clerk', skin: [201, 160, 130], hair: [30, 20, 12], eye: [40, 90, 160], hairStyle: 'mohawk' });
    return l.skin[0] === 201 && l.hair[1] === 20 && l.eye[2] === 160 && l.hairStyle === 5;
})());
t('a face preset overrides the character\'s own look', (() => {
    const d = { name: 'X', skin: 2, hair: 1, beard: 0, eyes: 0 };
    const plain = F.look(d), preset = F.look(d, { hairStyle: 4, beard: 3, skin: [10, 20, 30], accent: [200, 40, 40] });
    return plain.beard === 0 && preset.beard === 3 && preset.hairStyle === 4 && preset.skin[0] === 10 && preset.accent[0] === 200;
})());
t('two characters never share a mask', (() => F.look({ name: 'A', skin: 0 }, {}).seed !== F.look({ name: 'B', skin: 0 }, {}).seed));

/* ---- the portrait: the console's own technique and face size ---- */
t('a portrait is a PNG in the console\'s face size', (() => {
    const p = F.portrait({ name: 'Hero', skin: 1, hair: 2 }, {}, 'ds');
    return inData(p.src) && p.w === A.spec('ds').character.face[0] && p.h === A.spec('ds').character.face[1] && p.im.data.length === p.w * p.h * 4;
})());
t('each console draws the same face in its own size', (() => {
    const con = A.consoles().filter(c => c !== 'pc');
    return con.every(c => { const p = F.portrait({ name: 'Hero' }, {}, c); return p.w === A.spec(c).character.face[0] && inData(p.src); });
})());
t('a Game Boy face is four shades, not a photo', (() => {
    const p = F.portrait({ name: 'Hero' }, {}, 'gb'), s = new Set();
    for (let i = 0; i < p.im.data.length; i += 4) s.add(p.im.data[i] + ',' + p.im.data[i + 1] + ',' + p.im.data[i + 2]);
    return s.size <= 4;
})());
t('different looks are different faces', (() => {
    const a = F.portrait({ name: 'Hero' }, { beard: 0, hairStyle: 4 }, 'ds'), b = F.portrait({ name: 'Hero' }, { beard: 3, hairStyle: 1 }, 'ds');
    return digest(a.im) !== digest(b.im);
})());
t('every preset is a different face', (() => {
    const P = F.presets(), seen = new Set(P.map(p => digest(F.portrait({ name: 'Hero', skin: 2 }, p.art, 'snes').im)));
    return P.length >= 8 && new Set(P.map(p => p.id)).size === P.length && seen.size >= 6;
})());

/* ---- the photo wrap and the 64x64 RGB555 wrap the wrestling ROMs read ---- */
t('a photo wrap is reduced to the console face size', (() => {
    const img = { w: 16, h: 16, data: new Uint8ClampedArray(16 * 16 * 4) };
    for (let i = 0; i < img.data.length; i += 4) { img.data[i] = 190; img.data[i + 1] = 140; img.data[i + 2] = 110; img.data[i + 3] = 255; }
    const wrap = { w: 256, h: 256, data: new Uint8ClampedArray(256 * 256 * 4) };
    for (let i = 0; i < wrap.data.length; i += 4) { wrap.data[i] = 190; wrap.data[i + 1] = 140; wrap.data[i + 2] = 110; wrap.data[i + 3] = 255; }
    const r = F.fromWrap(wrap, 'n64');
    return inData(r.src) && r.w === A.spec('n64').character.face[0] && r.im.data[0] === 190;
})());
t('the RGB555 wrap is 64x64 with the alpha bit set', (() => {
    const p = F.portrait({ name: 'Hero' }, {}, 'ds'), b = Buffer.from(F.rgb555B64(p.im, 64), 'base64');
    return b.length === 8192 && (b[0] | (b[1] << 8)) & 0x8000 && b.readUInt16LE(0) !== 0;
})());

/* ---- a 3D level: the hero and every person are editable faces ---- */
const P = {
    console: 'ds', arcade: { mode: 'sandbox3d', cfg: { heroLook: { body: 'average', outfit: 'tshirt' } } },
    level3d: { half: 30, spawn: { x: 0, z: 0 }, faces: {}, objs: [
        { t: 'npc', x: 2, z: 2, name: 'Shopkeeper', look: 'man_blue', sex: 'm' },
        { t: 'building', x: 8, z: 0, w: 6, d: 6, h: 6 },
        { t: 'npc', x: -3, z: 4, sex: 'f' }
    ] }
};
const targets = F.levelTargets(P);
t('a level offers the hero and its people, not the buildings', targets.length === 3 && targets[0].id === 'hero' && targets[1].name === 'Shopkeeper' && targets[2].name === 'Person 3');
t('setting a face stores the picture in the level and points the person at it', (() => {
    const rec = F.portrait(targets[1].data, {}, 'ds');
    targets[1].setFace(rec);
    const key = P.level3d.objs[0].faceKey;
    return key && P.level3d.faces[key] && P.level3d.faces[key].src === rec.src && targets[1].face() === rec.src;
})());
t('removing the picture leaves the game drawing its own face', (() => {
    targets[1].clearFace();
    return targets[1].face() === null && targets[1].faceOff() === true && !P.level3d.objs[0].faceKey;
})());
t('a project without a 3D level has no face targets', F.levelTargets({ arcade: { mode: 'sandbox3d', cfg: {} } }).length === 0);

/* ---- the shared cast: wrestlers and the skater ---- */
const P2 = { console: 'ds', cast: [
    { name: 'Tony', skin: 3, hair: 0, hairc: 1, eyes: 1, beard: 0, games: { wrestling: true, skate: true } },
    { name: 'Rival', skin: 5, hair: 2, hairc: 0, eyes: 2, beard: 2, games: { wrestling: true, skate: false } },
    { name: 'Skater', skin: 1, hair: 1, hairc: 2, eyes: 0, beard: 0, games: { wrestling: false, skate: true } }
] };
t('the cast of a game is exactly the characters ticked for it', (() => {
    const w = F.castTargets(P2, 'wrestling'), s = F.castTargets(P2, 'skate');
    return w.length === 2 && w[0].name === 'Tony' && s.length === 2 && s[1].name === 'Skater';
})());
t('a cast face is the 64x64 wrap the wrestling ROM paints', (() => {
    const w = F.castTargets(P2, 'wrestling')[0], rec = F.portrait(w.data, { beard: 2 }, 'ds');
    w.setFace(rec);
    const raw = Buffer.from(P2.cast[0].faceWrap.b64, 'base64');
    return raw.length === 8192 && P2.cast[0].faceSrc === rec.src && w.face() === rec.src;
})());
t('the face controls also write the numbers the engines draw the body from', (() => {
    const w = F.castTargets(P2, 'wrestling', { sync: (c, look) => { c.hair = look.hairStyle; c.beard = look.beard; } })[1];
    w.setFace(F.portrait(w.data, { hairStyle: 6, beard: 3 }, 'ds'));
    return P2.cast[1].hair === 6 && P2.cast[1].beard === 3;
})());
t('removing a cast face brings back the generated one', (() => { const w = F.castTargets(P2, 'wrestling')[0]; w.clearFace(); return !P2.cast[0].faceWrap && w.faceOff(); }));

/* ---- the menu picture: its own image, not the face skin the model wears ---- */
t('a menu picture is saved separately from the face skin', (() => {
    const c = { name: 'Promo', skin: 2, hair: 1, games: { wrestling: true } }, w = F.castTarget(c, { id: 'cast:promo' });
    w.setFace(F.portrait(c, {}, 'ds'));
    w.setShot(F.menuPicture(F.portrait({ name: 'Older him', skin: 5, hair: 4 }, {}, 'ds').im));
    const face = Buffer.from(c.faceWrap.b64, 'base64'), menu = Buffer.from(c.portraitWrap.b64, 'base64');
    return w.face() === c.faceSrc && w.shot() === c.portraitSrc && face.length === 8192 && menu.length === 46 * 46 * 2 && Buffer.compare(face.subarray(0, 4096), menu.subarray(0, 4096)) !== 0;
})());
t('the default menu picture is the crop the engine makes', (() => {
    const im = { w: 64, h: 64, data: new Uint8ClampedArray(64 * 64 * 4) };
    for (let y = 0; y < 64; y++) for (let x = 0; x < 64; x++) { const i = (y * 64 + x) * 4; im.data[i] = x; im.data[i + 1] = y; im.data[i + 3] = 255; }
    const p = F.menuPicture(im), px = (x, y) => Array.from(p.im.data.slice((y * 46 + x) * 4, (y * 46 + x) * 4 + 2));
    return p.w === 46 && p.h === 46 && px(0, 0).join() === '17,11' && px(45, 45).join() === '46,56';
})());
t('removing the menu picture puts the face back on the menu', (() => {
    const c = { name: 'Promo', games: { wrestling: true } }, w = F.castTarget(c, { id: 'cast:promo2' });
    w.setFace(F.portrait(c, {}, 'ds')); w.setShot(F.menuPicture(F.portrait(c, {}, 'ds').im)); w.clearShot();
    return !c.portraitWrap && w.shot() === null && w.shotOff() === true && !!c.faceWrap;
})());

/* ---- a whole roster's photos, paired with the people they belong to ---- */
t('a photo named after its wrestler goes to that wrestler', (() => {
    const p = F.photoPairs(['Hero', 'Rival'], ['rival.png', 'hero face.jpg']);
    return p.length === 2 && p[0].i === 0 && p[0].f === 1 && p[1].i === 1 && p[1].f === 0;
})());
t('photos with no name fill the roster in order, and the last person is left alone', (() => {
    const p = F.photoPairs(['A', 'B', 'C'], ['one.png', 'two.png']);
    return p[0].f === 0 && p[1].f === 1 && p[2].f === -1 && p[2].i === 2;
})());
t('one photo is never given to two people', (() => {
    const used = F.photoPairs(['Hero', 'Hero 2', 'Rival'], ['hero.png']).map(p => p.f).filter(f => f >= 0);
    return used.length === 1 && new Set(used).size === 1;
})());
t('a roster with no photos is left exactly as it is', F.photoPairs(['Hero', 'Rival'], []).every(p => p.f === -1));

/* ---- an art pack: portraits and face skins, one folder each ---- */
t('the folder a picture is in says what it is', (() => F.packFolder('portraits/Steve.png') === 'shot' && F.packFolder('art/face_skins/Steve.png') === 'face' && F.packFolder('menus/Steve.png') === 'shot' && F.packFolder('heads/Steve.png') === 'face' && F.packFolder('art/Steve.png') === '' && F.packFolder('Steve.png') === ''));
t('a pack splits into menu pictures and face skins', (() => {
    const p = F.artPack(['portraits/Steve.png', 'face_skins/Steve.png', 'portraits/Rebecca.png', 'face_skins/Rebecca.png', 'notes.txt']);
    return p.shots.length === 2 && p.faces.length === 2 && p.loose.length === 1 && !p.flat &&
        p.shots[0].name === 'Steve.png' && p.shots[0].i === 0 && p.faces[1].name === 'Rebecca.png' && p.faces[1].i === 3;
})());
t('one flat folder of photos is offered for the faces', (() => {
    const p = F.artPack(['Steve.png', 'Rebecca.png']);
    return p.flat && !p.shots.length && !p.loose.length && p.faces.length === 2 && p.faces[0].name === 'Steve.png';
})());
t('a pack from a Windows folder still sorts', F.artPack(['art\\portraits\\Steve.png', 'art\\face_skins\\Steve.png']).shots.length === 1 && F.artPack(['art\\portraits\\Steve.png', 'art\\face_skins\\Steve.png']).faces.length === 1);
t('the pack pairs pictures with the roster by name', (() => {
    const p = F.artPack(['portraits/Rebecca.png', 'face_skins/Steve.png']);
    const who = F.photoPairs(['Steve', 'Rebecca'], p.shots.map(e => e.name)), face = F.photoPairs(['Steve', 'Rebecca'], p.faces.map(e => e.name));
    return who[0].f === -1 && who[1].f === 0 && face[0].f === 0 && face[1].f === -1;
})());
t('a 128x160 portrait keeps its frame instead of being squashed square', (() => {
    const im = { w: 128, h: 160, data: new Uint8ClampedArray(128 * 160 * 4) };
    for (let y = 0; y < 160; y++) for (let x = 0; x < 128; x++) {
        const i = (y * 128 + x) * 4, band = y >= 16 && y < 144; im.data[i] = band ? 200 : 10; im.data[i + 3] = 255;
    }
    const p = F.menuPicture(im, { whole: true }), px = (x, y) => p.im.data[(y * 46 + x) * 4];
    return p.w === 46 && p.h === 46 && px(0, 0) === 200 && px(23, 45) === 200;
})());
t('a square picture is left as it is', F.square({ w: 8, h: 8, data: new Uint8ClampedArray(256) }).w === 8);

/* ---- on the head: the engine's cylindrical UV mapping, and the nudge that gets baked ---- */
const tile = (() => {
    const im = { w: 64, h: 64, data: new Uint8ClampedArray(64 * 64 * 4) };
    for (let q = 0; q < 64 * 64; q++) { im.data[q * 4] = 226; im.data[q * 4 + 1] = 180; im.data[q * 4 + 2] = 150; im.data[q * 4 + 3] = 255; }
    for (let y = 24; y < 32; y++) for (let x = 26; x < 38; x++) { const i = (y * 64 + x) * 4; im.data[i] = 30; im.data[i + 1] = 30; im.data[i + 2] = 200; }
    return im;
})();
const blue = (im, x, y) => { const i = (y * im.w + x) * 4; return im.data[i + 2] > im.data[i] + 60; };
t('the head preview is drawn at the size asked for', (() => { const h = F.headImage(tile, { size: 96 }); return h.w === 96 && h.h === 96 && h.data.length === 96 * 96 * 4; })());
t('the middle of the picture lands on the front of the head', (() => {
    const h = F.headImage(tile, { size: 96, yaw: 0 });
    return blue(h, 48, 43) && !blue(h, 6, 6) && !blue(h, 90, 90);
})());
t('a nudge with no numbers changes nothing', digest(F.alignWrap(tile, {})) === digest(tile));
t('panning the picture slides it on the tile', (() => { const a = F.alignWrap(tile, { panX: 0.25 }); return blue(a, 14, 27) && !blue(a, 31, 27); })());
t('zooming the picture doubles it around the middle', (() => { const a = F.alignWrap(tile, { zoom: 2 }); return blue(a, 15, 13) && !blue(a, 31, 27); })());
t('panning wraps round the edge instead of leaving a gap', (() => { const a = F.alignWrap(tile, { panX: 0.75 }); return a.w === 64 && a.data.every((v, i) => i % 4 !== 3 || v === 255); })());

/* ---- every 3D game's tab carries the tools, and the page carries the modules ---- */
const ed = f => fs.readFileSync(path.join(ROOT, 'editor', f), 'utf8');
t('the 3D level / world tab has the face tools', /faceStudioLevel\(\)/.test(ed('editor_level3d.js')));
t('the Hollow and Friendship Town panels have them', /faceStudioLevel\(/.test(ed('editor_games3d.js')));
t('the store builder has them for its crowd', /targets: storeFaceTargets/.test(ed('editor_store.js')));
t('both wrestling tabs have them', (ed('editor_fight.js').match(/faceStudioCast\('wrestling'/g) || []).length === 2);
t('the skate tab has them', /faceStudioCast\('skate'/.test(ed('editor_templates.js')));
t('the face maker can put a photo straight on a game', /onUse\(body\._wrap, det\)/.test(ed('editor_plus.js')));
t('the face panel takes a whole roster of photos at once, for the faces and the menus', (() => {
    const s = ed('editor_faces.js');
    return /NRFaces\.photoPairs\(/.test(s) && /Photos for the faces/.test(s) && /Photos for the menus/.test(s) && /multiple: 'multiple'/.test(s);
})());
t('the face panel takes a whole art pack in one pick', (() => {
    const s = ed('editor_faces.js');
    return /NRFaces\.artPack\(/.test(s) && /Use an art pack folder/.test(s) && /webkitdirectory/.test(s) && /menuPicture\(im, \{ whole: true \}\)/.test(s);
})());
t('the face panel stays open when a button in it redraws the tab', (() => {
    const s = ed('editor_faces.js');
    return /FACE_OPEN/.test(s) && /addEventListener\('toggle'/.test(s) && /panel\.open = title in FACE_OPEN/.test(s);
})());
t('the face panel shows the picture on the head, with a nudge that must be saved', (() => {
    const s = ed('editor_faces.js');
    return /NRFaces\.headImage\(/.test(s) && /NRFaces\.alignWrap\(/.test(s) && /Save this alignment/.test(s) && /type: 'range'/.test(s) && /on the head/.test(s);
})());
const be = fs.readFileSync(path.join(ROOT, 'editor', 'build_editor.py'), 'utf8');
t('the page bundles the kit module and the panel', /'nrfaces\.js'/.test(be) && /editor_faces\.js/.test(be));

console.log('\nfaces tests', pass, 'pass', fail, 'fail');
process.exit(fail ? 1 : 0);
