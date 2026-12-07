#!/usr/bin/env node
/* Regression test for the N64 wrestling data writer. */
const W = require('../kit/nrwrestling64.js');
const assert = require('assert');
let n = 0;
const ok = (v, msg) => { assert.ok(v, msg); n++; };

ok(W.ROM_MOVES === 24, 'the cartridge move table is 24 entries');
ok(W.MOVES.length >= 80, 'the studio move library is much larger (' + W.MOVES.length + ')');
ok(W.MATCHES.length === 10, '10 match types (TLC and Exploding Barbed Wire added)');
ok(W.MATCHES[8].name === 'TLC' && W.MATCHES[9].name === 'Exploding Barbed Wire', 'new match type names');
ok(W.SLOTS.length === 12, '12 move slots');
ok(W.MOVES[18].type === 'finish', 'stunner is a finisher');
ok(W.MOVES[7].type === 'front', 'body slam is a front grapple');
ok(W.moveChoices(9).every(m => m.type === 'finish'), 'finisher slot only offers finishers');
ok(W.moveChoices(7).every(m => m.type === 'ground'), 'ground slot only offers ground moves');

const P = {
  meta: { title: 'Saturday Night Slam' }, console: 'n64', genre: 'wrestling',
  cast: [
    { name: 'Ace', skin: 1, hair: 2, hairc: 1, eyes: 1, beard: 0, top: 3, pants: 2, boots: 1, power: 92, speed: 78, tough: 88, tech: 80, gain: 70, fin: 1, heel: 0, n64taunt: 2 },
    { name: 'Brick', skin: 5, hair: 0, hairc: 0, eyes: 2, beard: 2, top: 1, pants: 1, boots: 2, power: 100, speed: 50, tough: 100, tech: 45, gain: 55, fin: 2, heel: 1, n64taunt: 1 },
    { name: 'Sky', skin: 3, hair: 4, hairc: 4, eyes: 3, beard: 0, top: 5, pants: 4, boots: 5, power: 55, speed: 100, tough: 55, tech: 92, gain: 88, fin: 0, heel: 0, n64taunt: 3 },
    { name: 'Rook', skin: 6, hair: 1, hairc: 2, eyes: 1, beard: 1, top: 2, pants: 0, boots: 3, power: 70, speed: 70, tough: 70, tech: 70, gain: 70, fin: 0, heel: 1 }
  ],
  wrestle: { n64: { title: 'Saturday Night Slam', matchType: 3, arena: 1, difficulty: 2, minutes: 10, rules: { ropeBreak: true, countOut: false, reversals: true, limbDamage: true }, colors: { ring: [30, 4, 6], mat: [4, 8, 30], rope: [30, 30, 4], apron: [8, 8, 8] }, crowd: 1, lights: 1, logo: 1 } }
};
const built = W.build(P);
ok(built.roster === 4, 'four wrestlers');
ok(built.bytes === 64 + 52 * 4, 'payload size');
const parsed = W.parse(built.block);
ok(parsed.title === 'Saturday Night Slam', 'title round trip');
ok(parsed.matchType === 3, 'match type round trip');
ok(parsed.arena === 1 && parsed.difficulty === 2 && parsed.minutes === 10, 'settings round trip');
ok(parsed.roster.length === 4 && parsed.roster[0].name === 'Ace', 'roster round trip');
ok(parsed.roster[1].finisher === 20, 'finisher maps to the sixth seal');
ok(parsed.roster[0].moves.length === 12 && parsed.roster[0].moves[0] === 0, 'moves round trip');

/* Studio-only moves must fold down onto cartridge-safe ids so a .z64 export stays playable. */
const wide = [1, 3, 10, 9, 8, 7, 11, 14, 17, 18, 5, 22, 30, 40, 50, 60];
const rom = W.romSlots({ n64moves: wide });
ok(rom.length === 12, 'twelve cartridge slots');
ok(rom.every(id => id >= 0 && id < W.ROM_MOVES), 'every exported slot is a cartridge move');
ok(wide.slice(0, 12).every((id, i) => rom[i] === id), 'cartridge-range picks are exported unchanged');
ok(W.romFinisher(W.finisherIndex(P.cast[1])) === 20, 'the third finisher exports as The Sixth Seal');
const allFin = W.moveChoices(9).map(m => W.romFinisher(m.id));
ok(allFin.every(id => id >= 0 && id < W.ROM_MOVES), 'every finisher folds to a cartridge finisher');
ok(W.pcSlots({ fin64: 75, ai: 2 }).length === 16, 'the studio build has sixteen slots');
const built16 = W.pcSlots({ fin64: 75, ai: 2 });
ok(W.slotType(15) === 'signature' && W.MOVES[built16[15]].type === 'signature', 'slot 16 is a signature move');
ok(W.MOVES[built16[9]].type === 'finish', 'slot 10 is a finisher');
const chosen = W.pcSlots({ ai: 2, moves64: [1, 3, 10, 25, 8, 57, 11, 13, 16, 19, 4, 22, 24, 33, 36, 75] });
ok(chosen[3] === 25 && chosen[15] === 75, 'a hand-built studio moveset is kept exactly');
ok(W.romChoices(9).every(m => m.id < W.ROM_MOVES), 'the cartridge panel only offers cartridge finishers');
ok(W.moveChoices(9).length > W.romChoices(9).length, 'the studio panel offers the wider library');
const feel = W.parse(W.build({ ...P, wrestle: { n64: { ...P.wrestle.n64, feel: { blood: false, stamina: false, camStyle: 2 } } } }).block);
ok(feel.roster.length === 4, 'feel settings do not disturb the roster');

/* The engine's 64K data window must hold the section with room for assets. */
ok(built.block.length < 65536, 'fits the 64K NRG window');
ok(built.block[0] === 78 && built.block[7] === 49, 'NRGDATA1 magic');

/* Limit checks. */
const P2 = { ...P, cast: P.cast.slice(0, 1) };
assert.throws(() => W.build(P2), /at least 2/); n++;
const P3 = { ...P, cast: P.cast.concat([{ name: 'Extra' }]) };
ok(W.build(P3).roster === P3.cast.length, 'a larger roster is kept');
const P4 = { ...P, cast: Array.from({ length: 20 }, (_, i) => ({ name: 'W' + i, unlock: i === 9 ? 2 : 0 })) };
ok(W.build(P4).roster === 15, 'caps at fifteen wrestlers (the engine adds one custom slot)');
const pu = W.parse(W.build({ ...P, cast: P4.cast.slice(0, 10) }).block);
ok(pu.roster.length === 10, 'ten-wrestler roster round trip');

/* Slots and custom move picks are preserved. */
P.cast[0].n64moves = [1, 3, 10, 9, 8, 7, 11, 14, 17, 18, 5, 22];
const custom = W.parse(W.build(P).block);
ok(custom.roster[0].moves[0] === 1 && custom.roster[0].moves[2] === 10, 'custom move slots preserved');

/* ---------------------------------------------------------------- the wardrobe packs by name
 * Shirts, trunk styles, faces, builds and weight classes are picked by the name of the cartridge's own art; the two
 * colour bands are indices into its 32-colour tables. Each write must reach the byte the engine reads, and a project
 * that only has the older fields must still export a colour (not its style) into the colour byte. */
ok(W.SHIRTS.length === 16 && W.TRUNK_STYLES.length === 12, '16 shirt designs and 12 trunk styles');
ok(W.FACES.length === 13 && W.FACES[0] === 'Auto' && W.FACES[12] === 'Shades', 'the twelve painted faces plus Auto');
ok(W.BUILDS.length === 4 && W.WEIGHTS.length === 3, 'four builds and three weight classes');
const dressed = { name: 'Dressed', pants: 2, trunks: 21, boots: 4, n64boots: 7, accent: 30, top: 9, beard: 6, n64build: 3, weight: 2, sex: 1 };
const L = W.lookOf(dressed);
ok(L.trunkStyle === 2 && L.trunkColor === 21, 'pants stays the trunk style and trunks the colour');
ok(L.shirt === 9 && L.face === 6 && L.build === 3 && L.weight === 2, 'the look reads by name');
ok(/Heavy woman/.test(W.lookText(dressed)) && /face mask/.test(W.lookText(dressed)) && /Crop top/.test(W.lookText(dressed)), 'a look reads as plain text');
W.setLook(dressed, 'trunkColor', 40); ok(dressed.trunks === 31, 'a colour index clamps into the palette');
W.setLook(dressed, 'trunkStyle', 99); ok(dressed.pants === 11, 'a trunk style clamps to the twelve');
W.setLook(dressed, 'shirt', 15); ok(dressed.top === 15, 'a shirt write reaches the ROM field');
W.setLook(dressed, 'bootColor', 6); ok(dressed.n64boots === 6 && dressed.boots === 6, 'the boot colour is written where the ROM reads it');
const legacy = W.parse(W.build({ ...P, cast: [Object.assign({}, P.cast[0], { pants: 3 }), P.cast[1]] }).block).roster[0];
ok(legacy.look.trunkStyle === 3 && legacy.look.trunkColor >= 1, 'an old wrestler keeps its pants as a style and still gets a colour');
const packed = W.parse(W.build({ ...P, cast: [Object.assign({}, P.cast[0], { pants: 11, trunks: 21, n64boots: 7, accent: 30, top: 14, beard: 12, n64build: 3, weight: 2 }), P.cast[1]] }).block).roster[0];
ok(packed.look.trunkStyle === 11 && packed.look.trunkColor === 21 && packed.look.bootColor === 7 && packed.look.accent === 30, 'trunks, boots and accent survive the pack');
ok(packed.look.shirt === 14 && packed.look.face === 12 && packed.look.build === 3 && packed.look.weight === 2, 'shirt, face, build and weight survive the pack');
ok(/Singles/.test(W.matchText({ matchType: 0, minutes: 10, rules: { ropeBreak: true, countOut: false, reversals: true, limbDamage: true } })) && /reversals/.test(W.matchText({ matchType: 0, minutes: 10, rules: { reversals: true } })), 'the match reads as plain text');

/* Choosing Nintendo 64 must keep the project on N64 and give it N64 defaults. */
const T = require('../kit/nrtemplates.js');
const tpl = T.apply('wrestling', { meta: {}, sprites: { hero: {}, walker: {} } }, { console: 'n64', title: 'N64 Test' });
ok(tpl.project.console === 'n64', 'wrestling template keeps the N64 console');
ok(tpl.project.wrestle && tpl.project.wrestle.n64 && tpl.project.wrestle.n64.title === 'N64 Test', 'wrestling template seeds N64 settings');
ok(tpl.project.meta.title === 'N64 Test', 'wrestling template title');

console.log('test_wrestling64: OK (' + n + ' checks)');
