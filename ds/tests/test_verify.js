// The studio checks its own builds: NRVerify reads every console's header and the packed NRGDATA block with no
// emulator and no outside ROM tool. These cases are the real engine ROMs in this repository, a real export
// (NRKit.patchROM), and deliberate damage that must be caught.
const fs = require('fs'), path = require('path');
const V = require('../kit/nrverify.js');
const NRKit = require('../kit/nrkit.js');
const NRLab = require('../kit/nrlab.js'), NRPlatform = require('../kit/nrplatform.js');
let f = 0; const ck = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) f++; };
const root = path.join(__dirname, '..', '..');
const read = p => new Uint8Array(fs.readFileSync(path.join(root, p)));
const has = (arr, re) => arr.some(m => re.test(m));

/* a block shaped exactly like the ones every builder produces (see NR.patchROM) */
function block(secs) {
    const hdr = 20 + secs.length * 12, off = (hdr + 15) & ~15;
    let total = off; for (const s of secs) total = (total + s[1] + 15) & ~15;
    const b = new Uint8Array(total), v = new DataView(b.buffer);
    b.set([78, 82, 71, 68, 65, 84, 65, 49], 0);
    v.setUint32(12, total, true); v.setUint32(16, secs.length, true);
    let at = off;
    secs.forEach(([id, size], i) => {
        b.set([...id].map(c => c.charCodeAt(0)), 20 + i * 12);
        v.setUint32(24 + i * 12, at, true); v.setUint32(28 + i * 12, size, true);
        at = (at + size + 15) & ~15;
    });
    return b;
}
const patchAt = (rom, blockBytes) => NRKit.patchROM(rom, blockBytes);

/* ---- the engine templates that ship in the repo */
const z64 = read('ds/engine/wrestling64/nr_wrestling64.z64');
const t64 = V.rom(z64);
ck(t64.platform === 'n64' && t64.name === 'Nintendo 64', 'N64 wrestling template is detected as a Nintendo 64 image');
ck(t64.ok, 'N64 wrestling template verifies clean' + (t64.errors.length ? ': ' + t64.errors.join(' | ') : ''));
ck(t64.block && t64.block.capacity >= 65536, 'N64 template carries an NRGDATA block with capacity ' + (t64.block ? t64.block.capacity : 0));
ck(t64.warnings.some(w => /bare engine template/.test(w)), 'an unpacked template is reported as a template, not a finished game');
ck(t64.info.byteOrder === 'z64 (big endian)', 'N64 byte order is reported (' + t64.info.byteOrder + ')');

const nds = read('ds/engine/wrestling/nr_wrestling.nds');
const tnds = V.rom(nds);
ck(tnds.platform === 'nds' && tnds.ok, 'DS wrestling template verifies clean' + (tnds.errors.length ? ': ' + tnds.errors.join(' | ') : ''));
ck(tnds.info.arm9.size > 0 && tnds.info.arm7.size > 0, 'the DS ARM9 and ARM7 programs are both inside the file');
ck(tnds.info.banner !== 'none', 'the DS template has a banner');
const puzzleRom = V.rom(read('ds/engine/puzzle/nr_puzzle.nds'));
ck(puzzleRom.ok, 'the trimmed 231 KB puzzle engine is a valid DS image' + (puzzleRom.errors.length ? ': ' + puzzleRom.errors.join(' | ') : ''));
const moonlight = V.rom(read('ds/engine/gb_moonlight/moonlight-holler.gb'));
ck(moonlight.ok, 'the GBC Moonlight engine checks as a Game Boy Color image' + (moonlight.errors.length ? ': ' + moonlight.errors.join(' | ') : ''));
const miniN64 = V.rom(read('mini/n64/nr_mini_n64.z64'));
ck(miniN64.ok && miniN64.info.gameData === 'mini-engine format (NRMNDATA)', 'the N64 mini engine is accepted with its NRMNDATA block' + (miniN64.errors.length ? ': ' + miniN64.errors.join(' | ') : ''));

/* ---- a real export: the game data is patched in, then checked */
const out64 = patchAt(z64, block([['WR64', 512]]));
const e64 = V.rom(out64.rom);
ck(e64.ok, 'an exported N64 wrestling ROM verifies clean' + (e64.errors.length ? ': ' + e64.errors.join(' | ') : ''));
ck(e64.sections.length === 1 && e64.sections[0].id === 'WR64', 'the exported N64 ROM reports its WR64 section (' + e64.sections.map(s => s.id + ' ' + s.size + 'B').join(', ') + ')');
ck(!e64.warnings.some(w => /bare engine template/.test(w)), 'a packed ROM is not called a template');

const outds = patchAt(nds, block([['WRCF', 40], ['SONG', 128]]));
const eds = V.rom(outds.rom);
ck(eds.ok, 'an exported DS wrestling ROM verifies clean' + (eds.errors.length ? ': ' + eds.errors.join(' | ') : ''));
ck(eds.sections.map(s => s.id).join(',') === 'WRCF,SONG', 'both DS game sections are listed in order (' + eds.sections.map(s => s.id).join(', ') + ')');
ck(eds.sections.every(s => s.offset >= 20 + eds.sections.length * 12 && s.offset + s.size <= eds.block.used), 'every DS section sits inside the packed data');

/* ---- SNES / PlayStation: their engines pack data in their own format, which is not an error */
const sfc = V.rom(read('snes/side2d/nr_side2d.sfc'));
ck(sfc.platform === 'snes' && sfc.ok, 'SNES ROM verifies clean' + (sfc.errors.length ? ': ' + sfc.errors.join(' | ') : ''));
ck(sfc.info.map === 'LoROM' || sfc.info.map === 'HiROM', 'the SNES memory map is reported (' + sfc.info.map + ')');

const psxBytes = read('ds/engine/w3soft/nr_w3soft_psx.exe');
const psx = V.rom(psxBytes);
ck(psx.platform === 'psx' && psx.ok, 'PlayStation program verifies clean' + (psx.errors.length ? ': ' + psx.errors.join(' | ') : ''));

/* ---- one detector, one DS validator: the checker reuses the kit's own instead of keeping a third copy */
ck(V.detect(z64) === NRLab.detect(z64) && V.detect(sfc) === NRLab.detect(sfc), 'the platform detector is NRLab.detect (same answer on the N64 and SNES builds)');
ck(NRLab.detect(psxBytes) === 'psxexe' && V.detect(psxBytes) === 'psx', 'a PS-X EXE is detected once (by the lab) and reported as PlayStation');
ck(V.crc16(nds, 0, 0x15E) === NRPlatform.crc16(nds.subarray(0, 0x15E), 0x15E), 'the DS header CRC16 is the DS validator\'s own function');

/* ---- damage must be caught, not waved through */
const badHeader = nds.slice(); badHeader[0x15E] ^= 0xFF;
const bad = V.rom(badHeader);
ck(!bad.ok && has(bad.errors, /header crc16/i), 'a broken DS header checksum is reported');
const dsProblems = NRPlatform.ds.validate(badHeader).problems;
ck(dsProblems.length > 0 && dsProblems.every(m => bad.errors.indexOf(m) >= 0), 'the DS findings in a report are the DS validator\'s own, not a second set of rules');

const trunc = V.rom(z64.slice(0, 4096));
ck(!trunc.ok && has(trunc.errors, /too small/i), 'a truncated N64 ROM is refused as too small');

const outside = outds.rom.slice();
new DataView(outside.buffer, outside.byteOffset, outside.byteLength).setUint32(V.nrg(outside).at + 20 + 4, 0xFFFFFF, true);
const out2 = V.rom(outside);
ck(!out2.ok && has(out2.errors, /runs past the end/i), 'a game section pointing outside the packed data is reported');

const overlap = patchAt(nds, (() => { const b = block([['AAA1', 64], ['BBB2', 64]]), v = new DataView(b.buffer); v.setUint32(20 + 12 + 4, v.getUint32(24, true), true); return b; })());
const ores = V.rom(overlap.rom);
ck(!ores.ok && has(ores.errors, /overlap/i), 'two game sections in the same place are reported');

/* NR.patchROM already refuses to write more than the capacity; the checker must refuse a ROM that claims it anyway */
const tooBig = nds.slice(), tbv = new DataView(tooBig.buffer, tooBig.byteOffset, tooBig.byteLength), tbat = V.nrg(tooBig).at;
tbv.setUint32(tbat + 8, 65536, true); tbv.setUint32(tbat + 12, 70000, true);
ck(!V.rom(tooBig).ok && has(V.rom(tooBig).errors, /can only hold/i), 'a DS build claiming more data than the engine holds is refused');

ck(!V.rom(new Uint8Array(0)).ok, 'empty bytes are refused');
ck(!V.rom(new Uint8Array(700)).ok, '700 zero bytes are refused as an unknown ROM');

/* ---- Game Boy: the boot ROM checks the logo and the header checksum */
const gbLogo = [0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B, 0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D, 0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E, 0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99, 0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC, 0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E];
const gbRom = () => {
    const b = new Uint8Array(32768); b.set(gbLogo, 0x104);
    for (let i = 0; i < 8; i++) b[0x134 + i] = 65 + i;
    b[0x147] = 0x1B; b[0x148] = 0;
    let x = 0; for (let i = 0x134; i <= 0x14C; i++) x = (x - b[i] - 1) & 0xFF;
    b[0x14D] = x; return b;
};
const gbOk = V.rom(gbRom());
ck(gbOk.platform === 'gb' && gbOk.ok, 'a well-formed Game Boy ROM verifies' + (gbOk.errors.length ? ': ' + gbOk.errors.join(' | ') : ''));
const gbBadRom = gbRom(); gbBadRom[0x110] ^= 0xFF;
const gbBad = V.rom(gbBadRom);
ck(!gbBad.ok && has(gbBad.errors, /logo/i), 'a Game Boy ROM with a broken Nintendo logo is refused');

/* ---- Game Boy Advance: the detector's rule is byte 3 = 0xEA, the header checksum must match */
const gbaRom = () => {
    const b = new Uint8Array(128 << 10); b[3] = 0xEA; b[0xB2] = 0x96;
    'NRTEST GAME'.split('').forEach((c, i) => { b[0xA0 + i] = c.charCodeAt(0); });
    'NRGS'.split('').forEach((c, i) => { b[0xAC + i] = c.charCodeAt(0); });
    let s = 0x19; for (let i = 0xA0; i <= 0xBC; i++) s += b[i];
    b[0xBD] = (-s) & 0xFF; return b;
};
const gbaOk = V.rom(gbaRom());
ck(gbaOk.platform === 'gba' && gbaOk.ok, 'a well-formed GBA ROM is detected and verifies' + (gbaOk.errors.length ? ': ' + gbaOk.errors.join(' | ') : ''));
const gbaBadRom = gbaRom(); gbaBadRom[0xBD] ^= 0xFF;
ck(!V.rom(gbaBadRom).ok, 'a GBA ROM with a wrong header checksum is refused');

/* ---- the report a person reads */
ck(/verified/.test(V.brief(e64)), 'brief() says the exported ROM was verified');
ck(V.summary(e64).join('\n').indexOf('WR64') >= 0, 'summary() lists the game sections');
ck(V.summary(tnds).join('\n').indexOf('needs a real emulator') >= 0, 'summary() says what it cannot prove (running the game)');
ck(/NOT clean/.test(V.brief(bad)), 'brief() on a damaged ROM says NOT clean');

console.log(f ? f + ' check(s) failed' : 'test_verify: OK');
process.exit(f ? 1 : 0);
