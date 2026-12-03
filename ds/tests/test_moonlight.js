/* Moonlight Holler DS: the studio data round trip, the farm_sim DS template and the patched ROM layout. */
const fs = require('fs'), assert = require('assert'), M = require('../kit/nrmoonlight.js'), K = require('../kit/nrkit.js'), T = require('../kit/nrtemplates.js');
let n = 0; const ok = (c, m) => { assert(c, m); n++; };
const d0 = M.build({}); ok(d0.block.length % 16 === 0 && d0.stats.items === 11, 'default block');
const back = M.parse(d0.block); ok(JSON.stringify(back.items) === JSON.stringify(M.DEFAULT.items) && JSON.stringify(back.crops) === JSON.stringify(M.DEFAULT.crops), 'defaults round trip');
const P = { moonlight: { gold: 777, minutes: 20, items: [{ name: 'golden hoe', sell: 5 }], crops: [{ days: 2, yield: 9 }], start: [[3, 50], [0, 0]] } };
const r = M.parse(M.build(P).block);
ok(r.gold === 777 && r.minutes === 20 && r.items[0].name === 'GOLDEN HOE' && r.items[0].sell === 5 && r.crops[0].days === 2 && r.crops[0].yield === 9 && r.start[0][0] === 3 && r.start[0][1] === 50, 'edited values survive');
ok(M.fix({ gold: -5, minutes: 1, items: [{ stack: 500 }] }).minutes === 8 && M.fix({ items: [{ stack: 500 }] }).items[0].stack === 99, 'limits are clamped');
const t = T.apply('farm_sim', { meta: {}, sprites: [], tileset: [], songs: [{}], levels: [] }, { console: 'ds', title: 'My Farm', theme: 'forest', levels: 1, seed: 1 });
ok(t.engine === 'moonlight' && t.tab === 'moonlight' && t.project.moonlight, 'farm_sim on DS opens the Moonlight tab');
const rom = fs.readFileSync(__dirname + '/../engine/moonlight3d/nr_moonlight3d.nds'), out = K.patchROM(new Uint8Array(rom), M.build(P).block).rom;
ok(out.length === rom.length && Buffer.from(out).includes(Buffer.from('MHDT')), 'patched ROM carries the MHDT section');
const PN = { moonlight: { npcs: [{ name: 'dee', shirt: 0x1234, pants: 0x0555, x: 3, z: -4, lines: ['hello there', 'second line', ''] }] } };
const rn = M.parse(M.build(PN).block).npcs;
ok(rn[0].name === 'DEE' && rn[0].shirt === 0x1234 && rn[0].x === 3 && rn[0].z === -4 && rn[0].lines[0] === 'HELLO THERE' && rn[0].lines[1] === 'SECOND LINE' && rn[0].lines[2] === '', 'a person round-trips');
ok(rn[1].name === 'AUSTIN' && M.parse(M.build({}).block).npcs[3].name === '', 'other people keep their defaults; the fourth slot is empty');
console.log('moonlight: ' + n + ' checks, 0 failed');
