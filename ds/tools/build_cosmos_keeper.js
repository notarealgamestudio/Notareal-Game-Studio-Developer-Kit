#!/usr/bin/env node
/* build_cosmos_keeper.js - the whole COSMOS KEEPER game: Stage I (CELL section, kit/nrcell.js) and Stages II-V (SPOR section,
 * kit/nrspore.js) in ONE NRGDATA1 block, baked into the BlocksDS engine (cd engine/godsim && make first).
 * main.c load_data reads every section of the block, so a block with CELL + SPOR plays Stage I and hands the cleared cell to Stage II.
 * usage: node tools/build_cosmos_keeper.js [out.nds]   (default: the shipped artifacts/cosmos_keeper_stage1 ROM) */
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..');
global.window = global;
const NR = require(path.join(root, 'kit/nrkit.js')), C = require(path.join(root, 'kit/nrcell.js')), S = require(path.join(root, 'kit/nrspore.js')), G = require(path.join(root, 'kit/nrgodsim.js'));
const out = process.argv[2] || path.join(root, 'artifacts/cosmos_keeper_stage1/cosmos_keeper_stage1.nds');
function sectionOf(block, id) {   // pull one section's bytes back out of a single-section block
    const v = new DataView(block.buffer, block.byteOffset, block.byteLength), n = v.getUint32(16, true);
    for (let i = 0; i < n; i++) {
        const e = 20 + i * 12;
        if (String.fromCharCode(...block.slice(e, e + 4)) === id) return block.slice(v.getUint32(e + 4, true), v.getUint32(e + 4, true) + v.getUint32(e + 8, true));
    }
    throw new Error('no ' + id + ' section');
}
function joinBlock(secs) {   // [{id, bytes}] -> NRGDATA1 block, each section 16-byte aligned
    const hdr = 20 + 12 * secs.length; let at = (hdr + 15) & ~15; const offs = [];
    for (const s of secs) { offs.push(at); at = (at + s.bytes.length + 15) & ~15; }
    const blk = new Uint8Array(at), v = new DataView(blk.buffer);
    blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, secs.length, true);
    secs.forEach((s, i) => { blk.set([...s.id].map(c => c.charCodeAt(0)), 20 + i * 12); v.setUint32(24 + i * 12, offs[i], true); v.setUint32(28 + i * 12, s.bytes.length, true); blk.set(s.bytes, offs[i]); });
    return blk;
}
if (require.main === module) {
const cell = sectionOf(C.build({ cell: {} }).block, 'CELL'), spor = sectionOf(S.build({}).block, 'SPOR'), gsdt = sectionOf(G.build({}).block, 'GSDT');
/* the whole game: Stage I (cell) + Stages II-V (creature to space) + the 12 Ages (Big Bang to Singularity); the title opens on a hub */
const block = joinBlock([{ id: 'GSDT', bytes: gsdt }, { id: 'CELL', bytes: cell }, { id: 'SPOR', bytes: spor }]);
let rom = NR.patchROM(new Uint8Array(fs.readFileSync(path.join(root, 'engine/godsim/nr_godsim.nds'))), block).rom;
try { rom = NR.patchBanner(rom, { title: 'COSMOS KEEPER\nThe whole game' }); } catch (e) { console.log('banner', e.message); }
fs.mkdirSync(path.dirname(out), { recursive: true });
fs.writeFileSync(out, rom); console.log(out, rom.length, 'GSDT', gsdt.length, 'CELL', cell.length, 'SPOR', spor.length);
}
module.exports = { joinBlock, sectionOf };
