#!/usr/bin/env node
/* Regression test for tools/n64romid.js: the AKI-style cartridge identity in an N64 header. */
const R = require('../tools/n64romid.js');
const assert = require('assert');
let n = 0;
const ok = (v, msg) => { assert.ok(v, msg); n++; };

/* A header the way libdragon leaves one: correct magic and title, placeholder code, no revision. */
const rom = new Uint8Array(2 << 20);
rom.set([0x80, 0x37, 0x12, 0x40], 0);
rom.set([...'NOTAREAL WRESTLING'].map(c => c.charCodeAt(0)), 0x20);
rom.set([...'NED\0'].map(c => c.charCodeAt(0)), 0x3B);
rom[0x3F] = 2;
let h = R.read(rom);
ok(h.magic === '80 37 12 40', 'reads the Z64 magic');
ok(h.title === 'NOTAREAL WRESTLING', 'reads the title');
ok(h.code === 'NED', 'the placeholder code is not four characters, so it fails the AKI check');
ok(!h.ok && h.problems.some(p => /product code/.test(p)), 'reports the short code');
ok(h.checksums === 'unset', 'reports the unset checksums without inventing them');
ok(h.aki === '', 'does not claim a Notareal ROM is an AKI cartridge');

const patched = R.patch(rom, { code: 'NRWE', revision: 1 });
h = R.read(patched);
ok(h.ok, 'a patched header reads back clean');
ok(h.code === 'NRWE' && h.region === 'North America', 'writes the code and names the region from its last letter');
ok(h.revision === 1, 'writes the mask revision');
ok(h.title === 'NOTAREAL WRESTLING', 'leaves the title alone');
ok(R.read(rom).code === 'NED', 'does not modify the input buffer');
ok(R.patch(rom, { region: 'J' }).slice(0x3B, 0x3F).join(',') === 'NEDJ'.split('').map(c => c.charCodeAt(0)).join(','), 'region flag rewrites the last code letter');

/* The six AKI codes are named the way vpw2romid names them, so a real dump is identified. */
const mercy = R.patch(rom, { code: 'NW4E' });
ok(R.read(mercy).aki === 'WWF No Mercy', 'names No Mercy from its product code');
assert.throws(() => R.patch(rom, { code: 'NW4' }), /four characters/);
assert.throws(() => R.patch(rom, { code: 'NW4Z' }), /region/);
assert.throws(() => R.read(new Uint8Array(8)), /shorter than an N64 header/);

/* A little-endian .v64 cannot pass for a cartridge. */
const swapped = Uint8Array.from(rom); swapped[0] = 0x40; swapped[1] = 0x12;
ok(!R.read(swapped).ok, 'rejects a byte-swapped header');

console.log('test_romid: OK (' + n + ' checks)');
