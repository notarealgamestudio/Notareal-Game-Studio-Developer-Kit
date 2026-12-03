require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js'); require('../kit/nr3d_war.js'); require('../kit/nr3d_store.js'); require('../kit/nr3d_rpg.js');
const K = require('../kit/nrenginekit.js');
let pass = 0, fail = 0; const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL', m)); };

/* 1. every engine the studio ships has a starter, and the starter is a playable project */
ok(K.KITS.length >= 23, 'a kit for every engine (' + K.KITS.length + ')');
const cov = K.coverage();
ok(cov.ok, 'the shipped engine ROMs all have a starter: missing ' + cov.missing.join(', '));
const inv = K.inventory(), sum = K.summary();
ok(inv.rows.length === K.KITS.length + K.EXTRA_STATUS.length, 'the inventory lists kits and extra engines (' + inv.rows.length + ')');
const romKits = K.KITS.filter(k => k.id !== 'pc' && (K.KIT_STATUS[k.id] ? K.KIT_STATUS[k.id].kind !== 'source-only' : true));
ok(sum.rom === romKits.length, 'built-ROM starters are counted separately (' + sum.rom + ')');
ok(K.KITS.length - 1 - romKits.length === 2 && K.KIT_STATUS.gbc_mon.kind === 'source-only' && K.KIT_STATUS.psx_mon.kind === 'source-only', 'the two source-only monster kits are not counted as built ROMs');
ok(sum.host === 1 && inv.byId.pc.kind === 'host', 'the PC page is host, not a ROM');
ok(inv.byId.ds_basketball.kind === 'rom-no-kit', 'DS basketball is a built ROM without a starter');
/* the ROM in the tree must really be a DS cartridge: built here, and its header checks out */
const basketRom = require('fs').readFileSync('../engine/basketball/nr_basketball.nds'), basketVal = require('../kit/nrplatform.js').validate(basketRom);
ok(basketVal.ok && basketRom.length > 65536, 'the DS basketball ROM is a valid cartridge (' + Math.round(basketRom.length / 1024) + ' KB)');
ok(inv.byId.kart_combat.kind === 'rom-no-kit', 'kart combat is a built DS ROM without a starter');
const kartRom = require('fs').readFileSync('../engine/kart/nr_kart.nds'), kartVal = require('../kit/nrplatform.js').validate(kartRom);
ok(kartVal.ok && kartRom.length > 65536, 'the DS kart combat ROM is a valid cartridge (' + Math.round(kartRom.length / 1024) + ' KB)');
for (const id of ['ds_baseball', 'ds_jobsim', 'ds_rail', 'ds_side3d', 'life3d']) ok(inv.byId[id] && inv.byId[id].kind === 'rom-no-kit', id + ' is a built ROM without a starter');
for (const [id, p] of [['ds_baseball', '../engine/baseball/nr_baseball.nds'], ['ds_jobsim', '../engine/jobsim/nr_jobsim.nds'], ['ds_rail', '../engine/railshooter/nr_rail.nds'], ['ds_side3d', '../engine/side3d/nr_side3d.nds'], ['life3d', '../engine/life3d/nr_life3d.nds']]) {
    const rom = require('fs').readFileSync(p), val = require('../kit/nrplatform.js').validate(rom);
    ok(val.ok && rom.length > 65536, id + ' ships a valid DS cartridge (' + Math.round(rom.length / 1024) + ' KB)');
}
ok(inv.byId.psx_wrestling64.kind === 'rom-no-kit', 'PSX wrestling is marked ROM without a starter');
ok(inv.byId.frontier3d.kind === 'editor-rom', 'Frontier is marked editor + ROM');
ok(inv.byId.cell.kind === 'rom-no-kit', 'the Cell stage ships in the rebuilt DS god-sim ROM without its own starter');
ok(require('fs').statSync('../engine/godsim/nr_godsim.nds').size > 280000, 'the god-sim ROM was rebuilt with cell.c linked in');
ok(sum.withGaps >= 6, 'the inventory exposes real gaps (' + sum.withGaps + ')');

/* The library PNG decoder behind every prerender, title card and store picture: an unfilter fix once left it
   shearing rows into colour noise, so the hills must come back as hills. */
const hills = K.image('lib:backgrounds/hills.png');
ok(hills && hills.w === 256 && hills.h === 192, 'a library PNG decodes at its own size');
if (hills) {
    const cols = new Set(); for (let i = 0; i < hills.data.length; i += 4) cols.add(hills.data[i] + ',' + hills.data[i + 1] + ',' + hills.data[i + 2]);
    ok(cols.size < 128, 'a library PNG decodes cleanly (' + cols.size + ' colours, not noise)');
    ok(hills.data[0] === 110 && hills.data[1] === 180 && hills.data[2] === 250, 'the first pixel is the sky blue the file holds');
}

for (const kit of K.KITS) {
    let P;
    try { P = K.start(kit.id, { seed: 4, title: 'Test ' + kit.id }); } catch (e) { ok(false, kit.id + ' starts: ' + e.message); continue; }
    ok(!!P && P.kit && P.kit.engine === kit.id, kit.id + ' remembers which engine it is');
    ok(P.meta.title.length > 0 && P.meta.title.length <= 30, kit.id + ' has a title');
    ok(P.console === kit.console, kit.id + ' keeps its console (' + P.console + ')');
    /* something to play: levels, a world, a mode, or engine data */
    const playable = (P.levels || []).length > 0 || (P.world && (P.world.maps || []).length) || (P.arcade && P.arcade.cfg) || P.sigil || P.bracelet || P.godsim || P.moonlight || (P.puzzle) || P.fight || (P.mon && (P.mon.monsters || []).length);
    ok(!!playable, kit.id + ' has a game in it');
    /* the four things the request names */
    ok(K.texts(P).length > 0, kit.id + ' has editable text');
    ok(K.sprites(P).length > 0, kit.id + ' has editable sprites');
    ok(K.textures(P).length > 0, kit.id + ' lists its textures');
    ok(K.backgrounds(P).length > 0, kit.id + ' lists its backgrounds');
    ok(K.timeline(P, kit.id).length > 0, kit.id + ' gets a timeline');
    /* text round-trip */
    const t0 = K.texts(P)[0]; K.setText(P, t0.path, 'Renamed'); ok(K.texts(P)[0].value === 'Renamed', kit.id + ' text can be edited');
}

/* 2. engine-specific data really is there (this is what makes the starter that engine's game) */
const byId = id => K.start(id, { seed: 2 });
ok(byId('ds_puzzle').puzzle.mode.length > 0, 'puzzle starter carries its mode');
ok(byId('ds_sigil').sigil.npat > 0, 'sigil starter carries its pattern count');
ok(byId('ds_bracelet').bracelet.cfg.days === 28, 'bracelet starter carries 28 days');
ok(byId('ds_godsim').godsim.cfg.pace > 0, 'godsim starter carries its pace');
ok(byId('n64_wrestling64').wrestle.n64.rules !== undefined || byId('n64_wrestling64').wrestle.n64.arena !== undefined, 'wrestling 64 starter carries its match rules');
ok(byId('ds_wrestling').fight.moveset === true, 'DS wrestling starter carries the moveset');
ok(byId('ds_world3d').arcade.mode === 'sandbox3d', '3D world starter is the sandbox mode');
ok(byId('n64_world3d').console === 'n64' && byId('psx_world3d').console === 'psx', 'the software-rendered 3D starters keep their console');
ok(byId('snes_kart').miniMode === 'race', 'SNES kart starter is a race');
ok((byId('ds_side2d').levels || []).length === 3, 'side-scroller starter has 3 levels');

/* 3. prerendering: a real PNG, decodable, not a flat colour */
for (const id of ['ds_side2d', 'snes_side2d', 'mini_gb', 'ds_world3d', 'n64_wrestling64', 'pc']) {
    const P = K.start(id, { seed: 9 }), r = K.prerender(P);
    ok(r.png[0] === 137 && r.png[1] === 80 && r.png[2] === 78 && r.png[3] === 71, id + ' prerender is a PNG');
    const back = K.readPng(r.png);
    ok(back.w === r.w && back.h === r.h, id + ' prerender keeps the engine resolution ' + r.w + 'x' + r.h);
    const colours = new Set(); for (let i = 0; i < back.data.length; i += 4) colours.add(back.data[i] << 16 | back.data[i + 1] << 8 | back.data[i + 2]);
    ok(colours.size > 3, id + ' prerender draws the game, not one colour (' + colours.size + ')');
    const card = K.card(P); ok(card.title.length > 0 && card.png.length > 100, id + ' title card renders');
}
/* 3b. the wrestling starters open on their own pre-rendered key art: a dark arena, a gold spotlit logo and the
   ring/apron colours from the project - not the platformer backdrop they used to share. */
for (const id of ['n64_wrestling64', 'ds_wrestling']) {
    const P = K.start(id, { seed: 9, title: 'Squared Circle Icons' }), r = K.prerender(P);
    const at = (x, y) => { const i = (y * r.w + x) * 4; return [r.rgba[i], r.rgba[i + 1], r.rgba[i + 2]]; };
    const lum = c => c[0] * .3 + c[1] * .59 + c[2] * .11;
    ok(lum(at(2, r.h - 2)) < 70, id + ' key art is a dark arena at the edges (' + Math.round(lum(at(2, r.h - 2))) + ')');
    let bright = 0, gold = 0;
    for (let y = 0; y < Math.round(r.h * 0.4); y++) for (let x = 0; x < r.w; x++) { const c = at(x, y); if (lum(c) > 170) bright++; if (c[0] > 190 && c[1] > 130 && c[2] < 130) gold++; }
    ok(bright > r.w * 2, id + ' key art carries a big bright logo (' + bright + ' bright pixels)');
    ok(gold > 300, id + ' the logo is gold, not white (' + gold + ')');
    const renamed = K.prerender(K.start(id, { seed: 9, title: 'Night of Champions' }));
    let diff = 0; for (let i = 0; i < r.rgba.length; i += 4) if (r.rgba[i] !== renamed.rgba[i] || r.rgba[i + 1] !== renamed.rgba[i + 1]) diff++;
    ok(diff > 200, id + ' the project title is what the key art says (' + diff + ' pixels change)');
    const recoloured = K.start(id, { seed: 9, title: 'Squared Circle Icons' }); recoloured.wrestle.n64.colors.mat = [31, 0, 31];
    const alt = K.prerender(recoloured);
    let changed = 0; for (let i = 0; i < r.rgba.length; i += 4) if (Math.abs(r.rgba[i] - alt.rgba[i]) > 8) changed++;
    ok(changed > 100, id + ' the ring colours from the project are painted into the art (' + changed + ' pixels change)');
    const card = K.card(P);
    ok(card.png.length > 100 && card.title === 'SQUARED CIRCLE ICONS', id + ' gets a store card from the same art');
}

const sheet = K.sheet(K.start('ds_side2d'));
ok(sheet.sprites > 0 && K.readPng(sheet.png).w === 384, 'sprite sheet prerenders every sprite');

/* 5. the GBC game whose engine is a finished ROM: its dialogue is the editable text */
const mh = K.start('gb_moonlight');
const ml = K.texts(mh).filter(t => t.moonlight);
ok(ml.length > 20, 'Moonlight Holler exposes its dialogue (' + ml.length + ' lines)');
K.setText(mh, ml[0].path, 'TESTING ONE TWO');
ok(K.texts(mh).find(t => t.path.join('.') === ml[0].path.join('.')).value === 'TESTING ONE TWO', 'a Moonlight Holler line can be rewritten');
ok(K.texts(mh).filter(t => t.moonlight && t.value === 'TESTING ONE TWO').length === 1, 'only the edited line changes');

/* 4. the library art the prerender reads is real */
const img = K.image('lib:tiles/grass.png');
ok(img && img.w % 16 === 0 && img.h === 16, 'library tile sheet decodes (' + (img && img.w) + 'x' + (img && img.h) + ')');
const bg = K.image('lib:backgrounds/hills.png');
ok(bg && bg.w >= 128, 'library backdrop decodes (' + (bg && bg.w) + 'x' + (bg && bg.h) + ')');

console.log(pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
