#!/usr/bin/env node
/* build_cosmos_stage1.js - bake the CELL section into the BlocksDS-built engine (cd engine/godsim && make first). */
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..');
const NR = require(path.join(root, 'kit/nrkit.js')), C = require(path.join(root, 'kit/nrcell.js'));
const out = process.argv[2] || path.join(root, 'artifacts/cosmos_keeper_stage1/cosmos_keeper_stage1.nds');
const b = C.build({ cell: {} });
let rom = NR.patchROM(new Uint8Array(fs.readFileSync(path.join(root, 'engine/godsim/nr_godsim.nds'))), b.block).rom;
try { rom = NR.patchBanner(rom, { title: 'COSMOS KEEPER\nStage I: Cell' }); } catch (e) { console.log('banner', e.message); }
fs.writeFileSync(out, rom); console.log(out, rom.length, b.warnings);
