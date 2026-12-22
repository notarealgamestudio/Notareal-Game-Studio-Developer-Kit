#!/usr/bin/env node
/* build_hollow_world.js - package the Memphis Sigil: The Hollow open-world DS ROM.
 * The engine is ds/engine/hollow (built from the ICW town code with BlocksDS: make -C ds/engine/hollow).
 * This script patches the ROM banner and writes the artifact.
 * usage: node ds/tools/build_hollow_world.js [out.nds] */
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..');
global.window = global;
const NR = require(path.join(root, 'kit/nrkit.js'));
const out = process.argv[2] || path.join(root, 'artifacts/memphis_sigil', 'hollow_world.nds');
const engineIn = path.join(root, 'engine/hollow/nr_hollow.nds');
let rom = NR.patchBanner(new Uint8Array(fs.readFileSync(engineIn)), { title: 'MEMPHIS SIGIL\nTHE HOLLOW' });
fs.mkdirSync(path.dirname(out), { recursive: true });
fs.writeFileSync(out, rom);
console.log(out, rom.length);
