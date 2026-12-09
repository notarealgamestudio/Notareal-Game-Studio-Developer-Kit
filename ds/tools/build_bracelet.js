#!/usr/bin/env node
/* build_bracelet.js - patch real BRDT game data (kit/nrbracelet.js) into the prebuilt Friendship Bracelets DS engine.
 * This did not exist before: the shipped nr_bracelet.nds had an empty NRGDATA1 block (0 sections), so the game
 * booted straight to "NO GAME DATA". This bakes the seeded shop (beads, patterns, customers, chapters, endings)
 * in, the same way build_cosmos_keeper.js does for Cosmos Keeper.
 * usage: node tools/build_bracelet.js [out.nds] */
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..');
global.window = global;
const NR = require(path.join(root, 'kit/nrkit.js')), B = require(path.join(root, 'kit/nrbracelet.js'));
const out = process.argv[2] || path.join(root, 'artifacts/bracelet', 'friendship_bracelets.nds');
const engineIn = path.join(root, 'engine/bracelet/nr_bracelet.nds');
const b = B.build();
let rom = NR.patchROM(new Uint8Array(fs.readFileSync(engineIn)), b.block).rom;
try { rom = NR.patchBanner(rom, { title: 'FRIENDSHIP\nBRACELETS' }); } catch (e) { console.log('banner', e.message); }
fs.mkdirSync(path.dirname(out), { recursive: true });
fs.writeFileSync(out, rom);
console.log(out, rom.length, 'stats', JSON.stringify(b.stats), 'warnings', b.warnings);
