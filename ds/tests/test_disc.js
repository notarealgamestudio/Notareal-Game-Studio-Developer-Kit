/* test_disc.js - PlayStation exports must hand out something a PlayStation can boot.
 *
 * The studio's PSX builders make a PS-EXE, and a PS-EXE is a PlayStation program: on Windows, macOS and Linux
 * it is not runnable at all. NRDisc wraps it in an ISO 9660 file system with SYSTEM.CNF and writes real
 * Mode 2 / 2352 sectors, so the download is a .bin + .cue pair an emulator (or a burned CD-R) boots.
 * Runs from ds/tools: node ../tests/test_disc.js
 */
'use strict';
const path = require('path'), fs = require('fs');
const D = require('../kit/nrdisc.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('  ok   ' + n); } catch (e) { fail++; console.log('  FAIL ' + n + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || 'not equal') + ': ' + JSON.stringify(a) + ' !== ' + JSON.stringify(b)); };

const EXE = path.join(__dirname, '..', 'engine', 'wrestling64', 'psx', 'notareal_wrestling_psx.exe');
const exe = new Uint8Array(fs.readFileSync(EXE));

t('the prebuilt wrestling PS-EXE is a PS-EXE', () => {
    eq(String.fromCharCode.apply(null, exe.subarray(0, 8)), 'PS-X EXE');
    ok(exe.length > 64 * 1024, 'the program has real code in it (' + exe.length + ' bytes)');
});

t('a file that is not a PS-EXE is refused instead of wrapped', () => {
    let threw = '';
    try { D.psx(new Uint8Array(4096), { title: 'x' }); } catch (e) { threw = e.message; }
    ok(/PS-EXE/.test(threw), 'the error names the problem, got "' + threw + '"');
});

const disc = D.psx(exe, { title: 'wrestling_test' });

t('the image is whole sectors and at least the system area plus one file', () => {
    eq(disc.bin.length, disc.sectors * 2352);
    ok(disc.sectors >= 21 + Math.ceil(exe.length / 2048), 'enough sectors for the program');
    ok(disc.bin.length < 4 * 1024 * 1024, 'the disc stays small (' + disc.bin.length + ' bytes)');
});

t('every sector is a Mode 2 Form 1 sector with sync, address and mode', () => {
    for (let lba = 0; lba < disc.sectors; lba++) {
        const o = lba * 2352;
        eq(disc.bin[o], 0x00, 'sync[0] at ' + lba);
        for (let i = 1; i <= 10; i++) eq(disc.bin[o + i], 0xFF, 'sync[' + i + '] at ' + lba);
        eq(disc.bin[o + 11], 0x00, 'sync[11] at ' + lba);
        eq(disc.bin[o + 15], 0x02, 'mode at ' + lba);
        eq(disc.bin[o + 18], 0x08, 'submode data bit at ' + lba);
        const m = Math.floor(lba / 4500), s = Math.floor(lba / 75) % 60, f = lba % 75;
        eq(disc.bin[o + 12], ((Math.floor(m / 10) << 4) | (m % 10)), 'minute BCD at ' + lba);
        eq(disc.bin[o + 13], ((Math.floor(s / 10) << 4) | (s % 10)), 'second BCD at ' + lba);
        eq(disc.bin[o + 14], ((Math.floor(f / 10) << 4) | (f % 10)), 'frame BCD at ' + lba);
    }
});

t('each data sector carries the EDC and ECC bytes a CD reader checks', () => {
    for (const lba of [16, 20, 21, disc.sectors - 1]) {
        const o = lba * 2352;
        let nz = 0;
        for (let i = 2072; i < 2352; i++) if (disc.bin[o + i]) nz++;
        ok(nz > 100, 'sector ' + lba + ' has ' + nz + ' parity bytes');
    }
});

t('the volume says CD001 and the root directory lists SYSTEM.CNF and the program', () => {
    const pvd = disc.bin.subarray(16 * 2352 + 24, 16 * 2352 + 24 + 2048);
    eq(String.fromCharCode.apply(null, pvd.subarray(1, 6)), 'CD001');
    const names = [];
    const rootLba = pvd[156 + 2] | (pvd[156 + 3] << 8) | (pvd[156 + 4] << 16) | (pvd[156 + 5] << 24);
    const dir = disc.bin.subarray(rootLba * 2352 + 24, rootLba * 2352 + 24 + 2048);
    for (let p = 0; p < 2048;) {
        const len = dir[p]; if (!len) break;
        names.push(String.fromCharCode.apply(null, dir.subarray(p + 33, p + 33 + dir[p + 32])));
        p += len;
    }
    ok(names.includes('SYSTEM.CNF;1'), 'SYSTEM.CNF is in the root: ' + names.join(', '));
    ok(names.includes('PSX.EXE;1'), 'PSX.EXE is in the root: ' + names.join(', '));
});

t('SYSTEM.CNF boots the program, and the program comes back byte for byte', () => {
    const system = String.fromCharCode.apply(null, D.extract(disc.bin, 'SYSTEM.CNF'));
    ok(/BOOT\s*=\s*cdrom:\\PSX\.EXE;1/.test(system), 'BOOT line points at PSX.EXE, got: ' + system.split('\r\n')[0]);
    const back = D.extract(disc.bin, 'PSX.EXE');
    eq(back.length, exe.length, 'program size');
    for (let i = 0; i < exe.length; i++) if (back[i] !== exe[i]) throw new Error('program byte ' + i + ' differs');
});

t('the boot check agrees the disc is bootable', () => {
    const b = D.boot(disc.bin);
    ok(b.ok, b.errors.join('; '));
    eq(b.exeName, 'PSX.EXE');
    ok(b.system.indexOf('STACK') > 0, 'SYSTEM.CNF has the stack line the BIOS expects');
});

t('the cue pairs with the bin and says Mode 2 / 2352', () => {
    ok(disc.cue.indexOf('FILE "' + disc.binName + '" BINARY') === 0, disc.cue);
    ok(/TRACK 01 MODE2\/2352/.test(disc.cue), disc.cue);
    ok(/INDEX 01 00:00:00/.test(disc.cue), disc.cue);
});

t('the exported names are safe file names and match each other', () => {
    eq(disc.binName, 'wrestling_test.bin');
    eq(disc.cueName, 'wrestling_test.cue');
    ok(/^[A-Za-z0-9_.-]+$/.test(disc.binName), disc.binName);
});

console.log(`\n${pass} pass, ${fail} fail`);
process.exit(fail ? 1 : 0);
