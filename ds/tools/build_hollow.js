#!/usr/bin/env node
/* build_hollow.js - patch a real SGPJ project (kit/nrsigil.js) into the prebuilt Memphis Sigil / Hollow Chorus DS engine.
 * This did not exist before: the shipped nr_sigil.nds had an empty NRGDATA1 block (0 sections). The engine only
 * reads an SGPJ section (main.c: load only checks "SGPJ"), so this is also the first thing that actually boots
 * the music-production side of the game instead of an undefined/blank state.
 * Known honest gap: the Hollow RPG city layer (kit/nrhollow.js - areas, sigils, rivals, campaign) is NOT read by
 * source/main.c at all yet - no section id or unpack call exists for it. Patching data can't fix that; it needs an
 * engine-code change, which needs a BlocksDS rebuild this machine can't do. This script only fixes the empty-data
 * crash/blank-boot and ships a real starter song so the studio side works.
 * usage: node tools/build_hollow.js [out.nds] */
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..');
global.window = global;
const NR = require(path.join(root, 'kit/nrkit.js')), S = require(path.join(root, 'kit/nrsigil.js'));
const out = process.argv[2] || path.join(root, 'artifacts/hollow', 'hollow_chorus.nds');
const engineIn = path.join(root, 'engine/sigil/nr_sigil.nds');
let P = S.starter('boom-bap');
P.name = 'THE HOLLOW';
S.applyKit(P, S.KIT_LIST.findIndex(k => k.id === 'hollow'));
const b = S.buildDS(P);
let rom = NR.patchROM(new Uint8Array(fs.readFileSync(engineIn)), b.block).rom;
try { rom = NR.patchBanner(rom, { title: 'MEMPHIS SIGIL\nHollow Chorus' }); } catch (e) { console.log('banner', e.message); }
fs.mkdirSync(path.dirname(out), { recursive: true });
fs.writeFileSync(out, rom);
console.log(out, rom.length, 'warnings', b.warnings);
