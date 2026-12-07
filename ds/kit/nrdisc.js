/* nrdisc.js - turn a PlayStation program into a disc image the emulators and a real console accept.
 *
 * The PSX exporters in this studio produce a PS-EXE, which is a PlayStation program: Windows, macOS and Linux
 * cannot run it, and double-clicking one gets "This app can't run on your PC". A PlayStation game is booted
 * from a disc, so this module wraps the program in the smallest legal disc: an ISO 9660 file system with
 * SYSTEM.CNF pointing at the executable, written as 2352-byte Mode 2 Form 1 sectors with real EDC and ECC.
 *
 *   NRDisc.psx(exeBytes, opts)   -> { bin, cue, binName, cueName, exeName, sectors, bytes }
 *   NRDisc.cue(binName)          -> the .cue text that pairs with the .bin
 *   NRDisc.extract(bin, name)    -> a file's bytes read back out of the image (for checks and previews)
 *   NRDisc.boot(bin)             -> { ok, exe, system, errors } what the console will boot
 *
 * Everything here is pure byte work: no DOM, no node modules, so the browser tab, the desktop program and the
 * tests build the same image.
 */
(function (root) {
    'use strict';
    const D = {};
    const SECTOR = 2352, DATA = 2048;

    /* ------------------------------------------------------------------ CD-ROM Mode 2 Form 1 */
    /* EDC is a CRC-32 with the CD-ROM polynomial (0xD8018001 reflected); ECC is the P/Q Reed-Solomon pair,
     * computed over the header with the header address zeroed, exactly as a Mode 2 Form 1 data sector needs. */
    let edcLut = null, fLut = null, bLut = null;
    function tables() {
        if (edcLut) return;
        edcLut = new Uint32Array(256); fLut = new Uint8Array(256); bLut = new Uint8Array(256);
        for (let i = 0; i < 256; i++) {
            let j = (i << 1) ^ (i & 0x80 ? 0x11D : 0);
            fLut[i] = j & 0xFF;
            bLut[(i ^ j) & 0xFF] = i;
            let edc = i;
            for (let k = 0; k < 8; k++) edc = (edc >>> 1) ^ ((edc & 1) ? 0xD8018001 : 0);
            edcLut[i] = edc >>> 0;
        }
    }
    function edc(buf, from, to) {
        tables();
        let e = 0;
        for (let i = from; i < to; i++) e = (e >>> 8) ^ edcLut[(e ^ buf[i]) & 0xFF];
        return e >>> 0;
    }
    function ecc(s) {
        tables();
        for (let pass = 0; pass < 2; pass++) {
            const majorCount = pass ? 52 : 86, minorCount = pass ? 43 : 24;
            const majorMult = pass ? 86 : 2, minorInc = pass ? 88 : 86;
            const size = majorCount * minorCount;
            for (let major = 0; major < majorCount; major++) {
                let index = ((major >> 1) * majorMult) + (major & 1), a = 0, b = 0;
                for (let minor = 0; minor < minorCount; minor++) {
                    const temp = s[0xC + index];
                    index += minorInc; if (index >= size) index -= size;
                    a ^= temp; b ^= temp; a = fLut[a];
                }
                a = bLut[fLut[a] ^ b];
                s[0x81C + major] = a;
                s[0x81C + major + majorCount] = a ^ b;
            }
        }
    }
    function bcd(n) { return ((Math.floor(n / 10) << 4) | (n % 10)) & 0xFF; }
    /* one 2048-byte user sector -> one 2352-byte Mode 2 Form 1 sector */
    D.rawSector = function (lba, data, out, at) {
        const s = out || new Uint8Array(SECTOR), o = at || 0;
        s.fill(0, o, o + SECTOR);
        s[o] = 0x00; for (let i = 1; i <= 10; i++) s[o + i] = 0xFF; s[o + 11] = 0x00;
        s[o + 12] = bcd(Math.floor(lba / 4500)); s[o + 13] = bcd(Math.floor(lba / 75) % 60); s[o + 14] = bcd(lba % 75); s[o + 15] = 0x02;
        s[o + 16] = 0; s[o + 17] = 0; s[o + 18] = 0x08; s[o + 19] = 0;   /* submode: data */
        s[o + 20] = 0; s[o + 21] = 0; s[o + 22] = 0x08; s[o + 23] = 0;
        s.set(data.subarray(0, DATA), o + 24);
        const e = edc(s.subarray(o), 16, 2072);
        s[o + 2072] = e & 0xFF; s[o + 2073] = (e >>> 8) & 0xFF; s[o + 2074] = (e >>> 16) & 0xFF; s[o + 2075] = (e >>> 24) & 0xFF;
        /* ECC ignores the sector address in Mode 2 Form 1, so compute it with the header zeroed */
        const keep = [s[o + 12], s[o + 13], s[o + 14], s[o + 15]];
        s[o + 12] = s[o + 13] = s[o + 14] = s[o + 15] = 0;
        ecc(s.subarray(o, o + SECTOR));
        s[o + 12] = keep[0]; s[o + 13] = keep[1]; s[o + 14] = keep[2]; s[o + 15] = keep[3];
        return s;
    };

    /* ------------------------------------------------------------------ ISO 9660 */
    function putBoth16(b, at, n) { b[at] = n & 0xFF; b[at + 1] = (n >>> 8) & 0xFF; b[at + 2] = (n >>> 8) & 0xFF; b[at + 3] = n & 0xFF; }
    function putBoth32(b, at, n) {
        b[at] = n & 0xFF; b[at + 1] = (n >>> 8) & 0xFF; b[at + 2] = (n >>> 16) & 0xFF; b[at + 3] = (n >>> 24) & 0xFF;
        b[at + 4] = (n >>> 24) & 0xFF; b[at + 5] = (n >>> 16) & 0xFF; b[at + 6] = (n >>> 8) & 0xFF; b[at + 7] = n & 0xFF;
    }
    function putBoth16be(b, at, n) { b[at] = (n >>> 8) & 0xFF; b[at + 1] = n & 0xFF; b[at + 2] = n & 0xFF; b[at + 3] = (n >>> 8) & 0xFF; }
    function text(b, at, len, s) { for (let i = 0; i < len; i++) b[at + i] = i < s.length ? s.charCodeAt(i) & 0xFF : 0x20; }
    function stamp(b, at) { const d = new Date(); b[at] = (d.getUTCFullYear() - 1900) & 0xFF; b[at + 1] = d.getUTCMonth() + 1; b[at + 2] = d.getUTCDate(); b[at + 3] = d.getUTCHours(); b[at + 4] = d.getUTCMinutes(); b[at + 5] = d.getUTCSeconds(); b[at + 6] = 0; }

    /* a directory record (34 bytes for the root's own name, longer once a name is there) */
    function record(nameBytes, lba, size, isDir) {
        const pad = nameBytes.length % 2 ? 1 : 0, len = 33 + nameBytes.length + pad;
        const r = new Uint8Array(len);
        r[0] = len; r[1] = 0; putBoth32(r, 2, lba); putBoth32(r, 10, size); stamp(r, 18);
        r[25] = isDir ? 0x02 : 0x00; r[26] = 0; r[27] = 0; putBoth16(r, 28, 1); r[32] = nameBytes.length;
        r.set(nameBytes, 33);
        return r;
    }
    const bname = s => new Uint8Array([...s].map(c => c.charCodeAt(0) & 0xFF));

    /* Build an ISO 9660 image: system area, PVD, terminator, L/M path tables, root directory, then every file.
     * files: [{ name:'PSX.EXE', data:Uint8Array }] - 8.3 names, stored with the ISO ";1" version suffix. */
    D.iso = function (files, opts) {
        opts = opts || {};
        const list = files.map(f => ({ name: String(f.name).toUpperCase(), data: f.data }));
        const rootSector = 20, firstFile = 21;
        let at = firstFile, total = firstFile;
        for (const f of list) { f.lba = at; f.sectors = Math.max(1, Math.ceil(f.data.length / DATA)); at += f.sectors; total += f.sectors; }
        const img = new Uint8Array(total * DATA);

        /* 16: primary volume descriptor */
        const pvd = img.subarray(16 * DATA, 17 * DATA);
        pvd[0] = 1; pvd[1] = 0x43; pvd[2] = 0x44; pvd[3] = 0x30; pvd[4] = 0x30; pvd[5] = 0x31; pvd[6] = 1;
        text(pvd, 8, 32, opts.system || 'PLAYSTATION');
        text(pvd, 40, 32, (opts.volume || 'NOTAREAL').toUpperCase().slice(0, 32));
        putBoth32(pvd, 80, total);
        putBoth16(pvd, 120, 1); putBoth16(pvd, 124, 1); putBoth16(pvd, 128, DATA);
        putBoth32(pvd, 132, 10);                       /* path table size */
        pvd[140] = 18;                                  /* L path table sector */
        pvd[148] = 0; pvd[149] = 0; pvd[150] = 0; pvd[151] = 19;   /* M path table sector, big endian */
        text(pvd, 190, 128, 'NOTAREAL'); text(pvd, 318, 128, 'NOTAREAL GAME STUDIO'); text(pvd, 446, 128, 'NOTAREAL GAME STUDIO');
        text(pvd, 574, 128, 'NRDISC');
        stamp(pvd, 813); stamp(pvd, 830); pvd[881] = 1;
        pvd.set(record(new Uint8Array([0]), rootSector, DATA, true), 156);

        /* 17: volume descriptor terminator */
        const term = img.subarray(17 * DATA, 18 * DATA);
        term[0] = 255; term[1] = 0x43; term[2] = 0x44; term[3] = 0x30; term[4] = 0x30; term[5] = 0x31; term[6] = 1;

        /* 18/19: the path tables (one record: the root directory) */
        const lpt = img.subarray(18 * DATA, 19 * DATA), mpt = img.subarray(19 * DATA, 20 * DATA);
        lpt[0] = 10; lpt[1] = 0; lpt[2] = rootSector & 0xFF; lpt[3] = (rootSector >>> 8) & 0xFF; lpt[4] = 0; lpt[5] = 0;
        putBoth16(lpt, 6, 1); lpt[8] = 1; lpt[9] = 0;
        mpt[0] = 10; mpt[1] = 0; mpt[2] = 0; mpt[3] = 0; mpt[4] = (rootSector >>> 8) & 0xFF; mpt[5] = rootSector & 0xFF;
        putBoth16be(mpt, 6, 1); mpt[8] = 1; mpt[9] = 0;

        /* 20: the root directory: ".", "..", then the files */
        const dir = img.subarray(rootSector * DATA, (rootSector + 1) * DATA);
        let p = 0;
        const dot = record(new Uint8Array([0]), rootSector, DATA, true), dotdot = record(new Uint8Array([1]), rootSector, DATA, true);
        dir.set(dot, p); p += dot.length; dir.set(dotdot, p); p += dotdot.length;
        for (const f of list) {
            const r = record(bname(f.name + ';1'), f.lba, f.data.length, false);
            if (p + r.length > DATA) throw new Error('nrdisc: too many files for one directory sector');
            dir.set(r, p); p += r.length;
        }

        /* the files themselves */
        for (const f of list) img.set(f.data, f.lba * DATA);
        return { iso: img, sectors: total, files: list };
    };

    /* ------------------------------------------------------------------ the disc a console boots */
    D.cue = function (binName) {
        return 'FILE "' + binName + '" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n';
    };

    D.psx = function (exe, opts) {
        opts = opts || {};
        const title = String(opts.title || 'game').replace(/[^A-Za-z0-9_-]+/g, '_').replace(/^_+|_+$/g, '') || 'game';
        const exeName = (opts.exeName || 'PSX.EXE').toUpperCase();
        const binName = opts.binName || (title + '.bin');
        const cueName = opts.cueName || (title + '.cue');
        const bytes = exe instanceof Uint8Array ? exe : new Uint8Array(exe);
        if (bytes.length < 0x800 || String.fromCharCode(bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7]) !== 'PS-X EXE')
            throw new Error('nrdisc: that is not a PS-EXE (no PS-X EXE header)');
        const cnf = 'BOOT = cdrom:\\' + exeName + ';1\r\n' +
            'TCB = 4\r\nEVENT = 10\r\nSTACK = 801FFF00\r\n' +
            '/* NOTAREAL GAME STUDIO */\r\n';
        const iso = D.iso([
            { name: 'SYSTEM.CNF', data: bname(cnf) },
            { name: exeName, data: bytes }
        ], { volume: opts.volume || title || 'NOTAREAL' });
        const bin = new Uint8Array(iso.sectors * SECTOR);
        for (let l = 0; l < iso.sectors; l++) D.rawSector(l, iso.iso.subarray(l * DATA, (l + 1) * DATA), bin, l * SECTOR);
        return { bin, cue: D.cue(binName), binName, cueName, exeName, sectors: iso.sectors, bytes: bin.length, title: opts.title || title };
    };

    /* ------------------------------------------------------------------ reading the image back */
    function userSector(bin, lba) { return bin.subarray(lba * SECTOR + 24, lba * SECTOR + 24 + DATA); }
    D.extract = function (bin, name) {
        const want = String(name).toUpperCase().replace(/;1$/, '');
        const pvd = userSector(bin, 16);
        if (String.fromCharCode.apply(null, pvd.subarray(1, 6)) !== 'CD001') throw new Error('nrdisc: no ISO 9660 volume descriptor');
        const root = pvd.subarray(156, 156 + pvd[156]);
        const rootLba = root[2] | (root[3] << 8) | (root[4] << 16) | (root[5] << 24);
        const rootSize = root[10] | (root[11] << 8) | (root[12] << 16) | (root[13] << 24);
        for (let s = 0; s < Math.ceil(rootSize / DATA); s++) {
            const d = userSector(bin, rootLba + s);
            for (let p = 0; p < DATA;) {
                const len = d[p]; if (!len) break;
                const nlen = d[p + 32], n = String.fromCharCode.apply(null, d.subarray(p + 33, p + 33 + nlen)).replace(/;1$/, '');
                const lba = d[p + 2] | (d[p + 3] << 8) | (d[p + 4] << 16) | (d[p + 5] << 24);
                const size = d[p + 10] | (d[p + 11] << 8) | (d[p + 12] << 16) | (d[p + 13] << 24);
                if (n === want) {
                    /* user data is 2048 of every 2352 bytes, so walk sector by sector */
                    const out = new Uint8Array(size);
                    for (let i = 0; i < size; i++) out[i] = bin[(lba + Math.floor(i / DATA)) * SECTOR + 24 + (i % DATA)];
                    return out;
                }
                p += len;
            }
        }
        return null;
    };
    /* the facts a boot needs: SYSTEM.CNF present, its BOOT file present, that file is a PS-EXE */
    D.boot = function (bin) {
        const errors = [];
        let system = null, exe = null, exeName = '';
        try { system = D.extract(bin, 'SYSTEM.CNF'); } catch (e) { errors.push(e.message); }
        if (!system) errors.push('SYSTEM.CNF is missing');
        else {
            const text = String.fromCharCode.apply(null, system);
            const m = /BOOT\s*=\s*cdrom:\\?([^;\r\n]+)/i.exec(text);
            if (!m) errors.push('SYSTEM.CNF has no BOOT line');
            else {
                exeName = m[1].toUpperCase();
                exe = D.extract(bin, exeName);
                if (!exe) errors.push('the BOOT file ' + exeName + ' is not on the disc');
                else if (String.fromCharCode.apply(null, exe.subarray(0, 8)) !== 'PS-X EXE') errors.push(exeName + ' is not a PS-EXE');
            }
        }
        return { ok: !errors.length, exeName, exe, system: system ? String.fromCharCode.apply(null, system) : '', errors };
    };

    if (typeof module !== 'undefined') module.exports = D; else root.NRDisc = D;
})(typeof window !== 'undefined' ? window : globalThis);
