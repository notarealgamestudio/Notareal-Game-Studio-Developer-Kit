#!/usr/bin/env node
/* AKI-style N64 ROM identity: read, write and check the cartridge header.
 *
 * vpw2romid (https://github.com/AKI-Club/vpw2romid) recognises an AKI wrestling cartridge by four bytes in its
 * header: the Z64 magic at 0x00, the four-character product code at 0x3B (for No Mercy, "NW4E"), and the mask
 * revision at 0x3F; it also reports the two header checksums at 0x10 and 0x14. A launcher that reads cartridge
 * headers (AkiLauncher names a ROM by the game its header identifies) needs the same fields to be present and
 * well formed, so this tool gives the notareal N64 builds a real product code, region and revision instead of the
 * placeholder the linker leaves, and checks any ROM's header the way those tools do.
 *
 * Usage:
 *   node tools/n64romid.js rom.z64                     report the header
 *   node tools/n64romid.js rom.z64 --json              the same, as JSON
 *   node tools/n64romid.js rom.z64 --code NRWE --rev 1 --patch out.z64
 *
 * A tool that only patched without checking would be worthless, so `--patch` re-reads its own output and refuses
 * to write a header it cannot read back.
 */
'use strict';
const fs = require('fs');

const R = {};
R.MAGIC = [0x80, 0x37, 0x12, 0x40];
R.TITLE_AT = 0x20;
R.TITLE_LEN = 20;
R.CODE_AT = 0x3B;
R.CODE_LEN = 4;
R.REV_AT = 0x3F;
R.CK1_AT = 0x10;
R.CK2_AT = 0x14;
R.REGIONS = { J: 'Japan', E: 'North America', P: 'Europe', D: 'Germany', F: 'France', I: 'Italy', S: 'Spain', X: 'Europe', Y: 'Europe', H: 'Netherlands', A: 'Asia', L: 'Canada' };

/* The six AKI cartridges, by product code, so a header can be named the way vpw2romid names it. */
R.AKI = { NWNE: 'WCW vs. nWo: World Tour', NVPJ: 'Virtual Pro-Wrestling 64', NW2E: 'WCW/nWo Revenge', NWXE: 'WWF WrestleMania 2000', NA2J: 'Virtual Pro-Wrestling 2', NW4E: 'WWF No Mercy' };

const ascii = s => [...s].filter(c => c >= 0x20 && c < 0x7F).map(c => String.fromCharCode(c)).join('');

R.read = (buf, at) => {
    at = at | 0;
    if (buf.length < at + 0x40) throw new Error('File is shorter than an N64 header (0x40 bytes)');
    const b = buf.subarray(at, at + 0x40);
    const code = ascii(b.subarray(R.CODE_AT, R.CODE_AT + R.CODE_LEN));
    const problems = [];
    const magic = [...b.subarray(0, 4)];
    if (magic.join(',') !== R.MAGIC.join(',')) problems.push('magic is not 80 37 12 40 (this is not a big-endian .z64)');
    if (code.length !== 4) problems.push('product code at 0x3B is not four printable characters');
    const title = ascii(b.subarray(R.TITLE_AT, R.TITLE_AT + R.TITLE_LEN)).replace(/\0+$/, '').trimEnd();
    if (!title) problems.push('title at 0x20 is empty');
    const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
    const ck1 = dv.getUint32(R.CK1_AT), ck2 = dv.getUint32(R.CK2_AT);
    const out = {
        magic: magic.map(v => v.toString(16).padStart(2, '0')).join(' '), title, code,
        region: R.REGIONS[code.slice(3)] || '', revision: b[R.REV_AT], checksum1: ck1, checksum2: ck2,
        checksums: ck1 === 0 && ck2 === 0 ? 'unset' : 'set',
        size: buf.length - at, aki: R.AKI[code] || '', problems
    };
    out.ok = problems.length === 0;
    return out;
};

/* Writes the identity fields. The checksums are not touched: they belong to the boot code the linker wrote, and a
 * wrong pair is worse than none. Everything else in the header is left exactly as it was. */
R.patch = (buf, o) => {
    o = o || {};
    const out = Uint8Array.from(buf);
    if (o.code != null) {
        const c = String(o.code).toUpperCase();
        if (!/^[A-Z0-9]{4}$/.test(c)) throw new Error('A product code is four characters: three for the game, one for the region (NW4E)');
        if (!R.REGIONS[c[3]]) throw new Error('Unknown region letter ' + c[3] + '; use J, E, P, D, F, I, S, X or Y');
        for (let i = 0; i < 4; i++) out[R.CODE_AT + i] = c.charCodeAt(i);
    }
    if (o.region != null) {
        const r = String(o.region).toUpperCase();
        if (!R.REGIONS[r]) throw new Error('Unknown region letter ' + r);
        out[R.CODE_AT + 3] = r.charCodeAt(0);
    }
    if (o.title != null) {
        const t = String(o.title).slice(0, R.TITLE_LEN);
        for (let i = 0; i < R.TITLE_LEN; i++) out[R.TITLE_AT + i] = i < t.length ? t.charCodeAt(i) : 0;
    }
    if (o.revision != null) out[R.REV_AT] = Math.max(0, Math.min(255, o.revision | 0));
    return out;
};

R.report = h => {
    const L = [];
    L.push('Z64 header at 0x00: ' + h.magic + (h.magic === '80 37 12 40' ? ' (big-endian cartridge)' : ' NOT a .z64'));
    L.push('Title   0x20: ' + JSON.stringify(h.title));
    L.push('Code    0x3B: ' + h.code + (h.region ? ' (' + h.region + ')' : '') + (h.aki ? ' - ' + h.aki : ' (not one of the six AKI cartridges)'));
    L.push('Version 0x3F: ' + h.revision);
    L.push('Checksums 0x10/0x14: ' + h.checksums + (h.checksums === 'unset' ? ' (the notareal boot code does not use them)' : ''));
    L.push('Carted size: ' + h.size.toLocaleString() + ' bytes');
    for (const p of h.problems) L.push('PROBLEM: ' + p);
    return L.join('\n');
};

if (require.main === module) {
    const args = process.argv.slice(2);
    const file = args.find(a => !a.startsWith('-'));
    if (!file) { console.error('usage: n64romid.js rom.z64 [--json] [--code NRWE] [--rev 1] [--title TEXT] [--patch out.z64]'); process.exit(2); }
    const opt = (name, def) => { const i = args.indexOf(name); return i >= 0 && args[i + 1] && !args[i + 1].startsWith('--') ? args[i + 1] : def; };
    const buf = fs.readFileSync(file);
    let header = R.read(buf);
    if (args.includes('--json')) console.log(JSON.stringify(header, null, 2));
    else console.log(R.report(header));
    const patchAt = args.indexOf('--patch');
    if (args.includes('--code') || args.includes('--rev') || args.includes('--title') || args.includes('--region') || patchAt >= 0) {
        const out = R.patch(buf, { code: opt('--code', null), region: opt('--region', null), revision: opt('--rev', null) == null ? null : +opt('--rev', null), title: opt('--title', null) });
        const back = R.read(out);
        if (!back.ok) { console.error('Refusing to write a header that does not read back:\n' + R.report(back)); process.exit(1); }
        if (patchAt >= 0) {
            fs.writeFileSync(args[patchAt + 1], out);
            if (!args.includes('--json')) console.log('\nWrote ' + args[patchAt + 1] + '\n\n' + R.report(back));
        } else if (!args.includes('--json')) console.log('\nThe patched header would read:\n' + R.report(back));
    }
}

module.exports = R;
