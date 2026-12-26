#!/usr/bin/env node
/* build_north_memphis.js - package the Memphis Sigil: North Memphis open-world DS ROM.
 * The engine is ds/engine/northmemphis (built from the ICW town code with BlocksDS: make -C ds/engine/northmemphis).
 * This script patches the ROM banner and writes the artifact.
 * usage: node ds/tools/build_north_memphis.js [out.nds] */
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..');
global.window = global;
const NR = require(path.join(root, 'kit/nrkit.js'));
const out = process.argv[2] || path.join(root, 'artifacts/memphis_sigil', 'north_memphis.nds');
const engineIn = path.join(root, 'engine/northmemphis/nr_northmemphis.nds');
let rom = NR.patchBanner(new Uint8Array(fs.readFileSync(engineIn)), { title: 'MEMPHIS SIGIL\nNORTH MEMPHIS' });
fs.mkdirSync(path.dirname(out), { recursive: true });
fs.writeFileSync(out, rom);
console.log(out, rom.length);
