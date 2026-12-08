/* nrverify.js - the studio's one "check this build" call. It reads bytes the game already produced, so it needs
 * no emulator, no ROM tool and no compiler: it works in the browser tab, in the desktop program and on the
 * command line.
 *
 *   NRVerify.rom(bytes)          -> { ok, platform, size, info, sections, errors, warnings }
 *   NRVerify.brief(result)       -> one line for a notification ("verified: ...")
 *   NRVerify.summary(result)     -> the full report, one line per finding
 *   NRVerify.nrg(bytes)          -> the NRGDATA1 game-data block inside an engine ROM
 *   NRVerify.detect(bytes)       -> the platform id (NRLab's detector, PlayStation EXE folded into 'psx')
 *
 * This file is the single place that says whether a build is well formed, but it does not carry a second copy
 * of anything the kit already knows how to do:
 *   - which console a file is:            NRLab.detect / NRLab.snesHeader (nrlab.js, also used by the scanner)
 *   - whether a DS header is launchable:  NRPlatform.ds.validate (nrplatform.js, also used by build_project,
 *                                         rom_validate and gameplay_test)
 * What is left here is what neither of them does: the N64 / SNES / GBA / GB / NES / PS-X header and checksum
 * rules, and the walk over the NRGDATA1 game-data block (capacity, section table, overlap, bounds).
 *
 * What it proves: the file is the console it claims to be, its header/checksums are intact, the entry points
 * and sizes are inside the file, and every section of packed game data is inside the block with no overlap.
 * What it does NOT prove: that the game runs or looks right. That needs a real emulator (docs/EMULATORS.md),
 * or the studio's own browser playtest for the engines that have one. The report says so instead of implying it.
 */
(function (root) {
    'use strict';
    const V = {};
    const dep = (mod, global) => { try { if (typeof module !== 'undefined' && typeof require === 'function') return require(mod); return root[global] || null; } catch (e) { return null; } };
    const Lab = () => dep('./nrlab.js', 'NRLab');
    const DSp = () => dep('./nrplatform.js', 'NRPlatform');
    const u8 = (d, o) => d[o] | 0, u16 = (d, o) => d[o] | d[o + 1] << 8, u32 = (d, o) => (d[o] | d[o + 1] << 8 | d[o + 2] << 16 | d[o + 3] << 24) >>> 0;
    const be16 = (d, o) => d[o] << 8 | d[o + 1], be32 = (d, o) => (d[o] << 24 | d[o + 1] << 16 | d[o + 2] << 8 | d[o + 3]) >>> 0;
    const txt = (d, o, n) => { let s = ''; for (let i = 0; i < n && o + i < d.length; i++) { const c = d[o + i]; if (!c) break; s += c >= 32 && c < 127 ? String.fromCharCode(c) : '\u00b7'; } return s.trim(); };
    const hasMagic = (d, magic) => { const m = [...magic].map(c => c.charCodeAt(0)); outer: for (let i = 0; i + m.length <= d.length; i++) { for (let j = 0; j < m.length; j++) if (d[i + j] !== m[j]) continue outer; return true; } return false; };
    const printable = s => /^[ -~]*$/.test(s) && s.length > 0;
    const hex = n => '0x' + (n >>> 0).toString(16).toUpperCase();
    const kb = n => n >= 1048576 ? Math.round(n / 1048576 * 10) / 10 + ' MB' : Math.round(n / 1024 * 10) / 10 + ' KB';

    /* [smallest, largest] plausible ROM size per console: the numbers live in kit/platforms/*.json (rom_limits); the table below is only the fallback when the profiles are not loaded */
    const PLAT = dep('./nrplatforms.js', 'NRPlatforms'), FALLBACK = { nds: [128 << 10, 256 << 20], n64: [1 << 20, 64 << 20], snes: [32 << 10, 8 << 20], gba: [32 << 10, 32 << 20], gb: [32 << 10, 8 << 20], gbc: [32 << 10, 8 << 20], nes: [16 << 10, 4 << 20], psx: [2 << 10, 128 << 20] };
    V.LIMITS = {}; Object.keys(FALLBACK).forEach(k => { const p = PLAT && PLAT.get(k === 'nds' ? 'ds' : k); V.LIMITS[k] = p && p.rom_limits ? p.rom_limits : FALLBACK[k]; });
    const nameOf = (L, p) => (L && L.PLATFORMS && L.PLATFORMS[p]) || (p === 'unknown' ? 'Unknown' : p);

    /* ------------------------------------------------------------------ detection: NRLab's, one entry point */
    /* NRLab.detect tells a PlayStation CD image ('psx') from a PS-X EXE ('psxexe'); for checking a build both are
     * the same console, so the ids are folded here instead of being detected twice. */
    V.detect = bytes => {
        const L = Lab();
        if (!L || !L.detect) throw new Error('The platform detector (nrlab.js) is not loaded.');
        const p = L.detect(bytes);
        return p === 'psxexe' ? 'psx' : p;
    };
    /* the SNES header locator the detector uses, so the checksum checks read the same header it found */
    V.snesHeader = d => { const L = Lab(); return L && L.snesHeader ? L.snesHeader(d) : null; };

    /* the DS header CRC16 belongs to the DS validator; this re-export keeps the old signature for callers */
    V.crc16 = (b, a, z) => {
        const P = DSp();
        if (!P || !P.crc16) throw new Error('The DS header checksum (nrplatform.js) is not loaded.');
        const bytes = b instanceof Uint8Array ? b.subarray(a, z) : Uint8Array.from(Array.prototype.slice.call(b, a, z));
        return P.crc16(bytes, bytes.length);
    };

    /* ------------------------------------------------------------------ NRGDATA1: the game data block every engine carries
     * Layout (written by NR.patchROM and every builder): magic[8], capacity u32 @8, used u32 @12, count u32 @16,
     * then one 12-byte record per section: id[4], offset u32, size u32. Offsets are from the block start. */
    V.BLOCK_MAGIC = [78, 82, 71, 68, 65, 84, 65, 49];
    V.nrg = bytes => {
        const d = bytes, out = { at: -1, capacity: 0, used: 0, count: 0, sections: [], errors: [], warnings: [] };
        let at = -1;
        /* the engine's own code also contains the magic string, so require a plausible capacity right after it */
        outer: for (let i = 0; i + 20 <= d.length; i += 4) {
            for (let k = 0; k < 8; k++) if (d[i + k] !== V.BLOCK_MAGIC[k]) continue outer;
            const c = u32(d, i + 8);
            if (c >= 65536 && c <= (4 << 20)) { at = i; break; }
        }
        if (at < 0) { out.missing = true; return out; }
        out.at = at;
        const cap = out.capacity = u32(d, at + 8), used = out.used = u32(d, at + 12), count = out.count = u32(d, at + 16);
        if (at + 20 > d.length) out.errors.push('The game-data block starts past the end of the file.');
        if (used > cap) out.errors.push('Game data says it uses ' + kb(used) + ' but the block can only hold ' + kb(cap) + '.' + (cap ? ' The engine will not load it.' : ''));
        if (used && used < 20) out.errors.push('Game data size ' + used + ' bytes is smaller than the block header.');
        if (used > d.length - at) out.errors.push('Game data (' + kb(used) + ') runs past the end of the ROM (' + kb(d.length - at) + ' left in the file).');
        const room = Math.max(0, (Math.min(used || cap, cap) - 20) / 12) | 0;
        if (count > room) out.errors.push(count + ' game sections do not fit in ' + kb(used || cap) + ' of data.');
        if (!used) out.warnings.push('The block is empty: this is a bare engine template, not a game with packed data.');
        const seen = [];
        for (let i = 0; i < count && 20 + i * 12 + 12 <= d.length - at; i++) {
            const o = at + 20 + i * 12, id = txt(d, o, 4), so = u32(d, o + 4), ss = u32(d, o + 8);
            const sec = { id, offset: so, size: ss };
            out.sections.push(sec);
            if (!printable(id) || /[^A-Za-z0-9_$ !]/.test(id)) out.warnings.push('Section ' + (i + 1) + ' has an odd id (' + JSON.stringify(id) + ').');
            if (so < 20 + count * 12) out.errors.push('Section ' + (id || i + 1) + ' starts inside the section table (offset ' + so + ').');
            if (!ss) out.errors.push('Section ' + (id || i + 1) + ' is empty.');
            if (used && so + ss > used) out.errors.push('Section ' + (id || i + 1) + ' (' + kb(ss) + ' at ' + so + ') runs past the end of the game data (' + kb(used) + ').');
            for (const p of seen) if (so < p.offset + p.size && p.offset < so + ss) out.errors.push('Sections ' + (p.id || '?') + ' and ' + (id || '?') + ' overlap.');
            seen.push(sec);
        }
        return out;
    };

    /* ------------------------------------------------------------------ per-console checks */
    const NEW = () => ({ ok: true, platform: 'unknown', name: 'Unknown', size: 0, info: {}, sections: [], errors: [], warnings: [], block: null });
    const E = (r, m) => { r.errors.push(m); r.ok = false; };
    const W = (r, m) => { r.warnings.push(m); };

    /* DS: the header rules are the DS validator's (NRPlatform.ds.validate), which build_project and the
     * rom_validate tool also use. Only the game-data side of a DS build is checked here. */
    function nds(d, r) {
        const P = DSp();
        if (!P || !P.ds || !P.ds.validate) { E(r, 'The DS header validator (nrplatform.js) is not loaded, so this ROM cannot be checked.'); return; }
        const v = P.ds.validate(d);
        if (!v.rom) { (v.problems || ['The DS header could not be read.']).forEach(m => E(r, m)); return; }
        const i = v.rom;
        r.info.title = i.title; r.info.gameCode = i.gameCode;
        r.info.arm9 = { offset: i.arm9.offset, size: i.arm9.size, entry: i.arm9.entry };
        r.info.arm7 = { offset: i.arm7.offset, size: i.arm7.size, entry: i.arm7.entry };
        r.info.banner = i.banner ? { offset: i.banner } : 'none';
        if (i.romSizeField) r.info.used = i.romSizeField;
        (v.problems || []).forEach(m => E(r, m));
        (v.warnings || []).forEach(m => W(r, m));
        if (d.length % 4) W(r, 'The file size is not a multiple of 4 bytes; some carts need that.');
    }

    function n64(d, r) {
        const order = be32(d, 0) === 0x80371240 ? 'z64 (big endian)' : be32(d, 0) === 0x37804012 ? 'v64 (16-bit swapped)' : 'n64 (32-bit swapped)';
        r.info.byteOrder = order;
        const g = o => order[0] === 'z' ? be32(d, o) : order[0] === 'v' ? (d[o + 1] << 8 | d[o]) << 16 | (d[o + 3] << 8 | d[o + 2]) : (d[o + 3] << 24 | d[o + 2] << 16 | d[o + 1] << 8 | d[o]) >>> 0;
        const title = txt(d, 0x20 + (order[0] === 'v' ? 1 : 0), 20).replace(/\u00b7/g, ' ');
        r.info.title = title; r.info.gameCode = txt(d, 0x3B + (order[0] === 'v' ? 1 : 0), 4);
        r.info.crc = [hex(g(0x10)), hex(g(0x14))];
        if (!printable(title)) W(r, 'The ROM title at 0x20 is empty; the console would show blanks.');
        if (d.length % 4) E(r, 'An N64 ROM must be a multiple of 4 bytes (it is ' + d.length + ').');
        const lim = V.LIMITS.n64;
        if (d.length < lim[0]) E(r, 'The file is ' + kb(d.length) + ': too small to be an N64 ROM (minimum ' + kb(lim[0]) + ').');
        if (d.length > lim[1]) E(r, 'The file is ' + kb(d.length) + ', larger than any N64 cartridge (max ' + kb(lim[1]) + ').');
        if (g(0x10) === 0 && g(0x14) === 0) r.info.note = 'The CIC checksums are zero, which is normal for a libdragon build (it replaces the boot code).';
        if ((order[0] === 'v' || order[0] === 'n') && /\.[zZ]64$/.test(String(r.file || ''))) W(r, 'The file name ends in .z64 but the bytes are ' + order + '; emulators guess from the bytes, some carts do not.');
    }

    function snes(d, r) {
        const h = V.snesHeader(d); if (!h) { E(r, 'No valid SNES header (the checksum and its complement do not add up).'); return; }
        r.info.map = h.map; r.info.headerAt = hex(h.h); r.info.title = h.title; r.info.declaredChecksum = hex(u16(d, h.h + 0x1E));
        if (!printable(h.title)) W(r, 'The SNES title is blank.');
        const lim = V.LIMITS.snes;
        if (d.length < lim[0] || d.length > lim[1]) E(r, 'The file is ' + kb(d.length) + ', outside what a SNES cartridge holds (' + kb(lim[0]) + '- ' + kb(lim[1]) + ').');
        const pow2 = n => n >= 32768 && (n & (n - 1)) === 0;
        if (!pow2(d.length)) W(r, 'The file is ' + kb(d.length) + ', which is not a power of two; real carts and most emulators expect one (a trimmed or extra-padded build).');
        if (pow2(d.length)) {
            let sum = 0; for (let i = 0; i < d.length; i++) sum += d[i];
            const comp = sum & 0xFFFF;
            r.info.computedChecksum = hex(comp);
            if (comp !== u16(d, h.h + 0x1E) && comp !== u16(d, h.h + 0x1E) + 1) W(r, 'The stored checksum ' + hex(u16(d, h.h + 0x1E)) + ' does not match the byte sum ' + hex(comp) + '; some emulators warn, most run it anyway.');
        }
    }

    function gba(d, r) {
        r.info.title = txt(d, 0xA0, 12); r.info.gameCode = txt(d, 0xAC, 4);
        /* every GBA ROM opens with an ARM branch instruction, which puts 0xEA in byte 3 (the detector's own rule) */
        if (d[3] !== 0xEA) E(r, 'Byte 3 is ' + hex(d[3]) + ', but every GBA ROM starts with an ARM branch (0xEA there); the BIOS would jump into garbage.');
        const chk = (-(0x19 + (() => { let s = 0; for (let i = 0xA0; i <= 0xBC; i++) s += d[i]; return s; })())) & 0xFF;
        r.info.headerChecksum = hex(d[0xBD]); r.info.computedChecksum = hex(chk);
        if (chk !== d[0xBD]) E(r, 'The GBA header checksum is wrong (stored ' + hex(d[0xBD]) + ', computed ' + hex(chk) + '); the BIOS shows a white screen.');
        if (!printable(r.info.title)) W(r, 'The GBA title is blank.');
        if (d.length % (32 << 10)) W(r, 'The file is ' + kb(d.length) + ', not a multiple of 32 KB; flash carts round up and may add garbage.');
        if (d.length < V.LIMITS.gba[0]) E(r, 'The file is ' + kb(d.length) + ': smaller than the smallest GBA ROM.');
        if (d.length > V.LIMITS.gba[1]) E(r, 'The file is larger than any GBA cartridge.');
    }

    function gb(d, r) {
        const P = DSp(), logo = P && P.LOGO;
        if (!logo) E(r, 'The Nintendo logo table (nrplatform.js) is not loaded, so the Game Boy header cannot be checked.');
        else {
            let ok = true; for (let i = 0; i < logo.length; i++) if (d[0x104 + i] !== logo[i]) { ok = false; break; }
            if (!ok) E(r, 'The Nintendo logo in the header is wrong; the boot ROM locks up on a real Game Boy.');
        }
        let x = 0; for (let i = 0x134; i <= 0x14C; i++) x = (x - d[i] - 1) & 0xFF;
        r.info.headerChecksum = hex(d[0x14D]); r.info.computedChecksum = hex(x);
        if (x !== d[0x14D]) E(r, 'The header checksum is wrong (stored ' + hex(d[0x14D]) + ', computed ' + hex(x) + '); the boot ROM refuses the cartridge.');
        r.info.title = txt(d, 0x134, 16).replace(/\u00b7/g, ' '); r.info.cartType = hex(d[0x147]); r.info.romSizeByte = d[0x148];
        const sizeByte = d[0x148];
        if (sizeByte > 8) W(r, 'The ROM size byte (' + sizeByte + ') is not a standard value; carts read it as a size they know.');
        else { const want = 32768 << sizeByte; r.info.declaredSize = want; if (d.length < want) E(r, 'The header says ' + kb(want) + ' but the file is only ' + kb(d.length) + '.'); }
        if (r.platform === 'gbc' && !(d[0x143] === 0x80 || d[0x143] === 0xC0)) W(r, 'This looks like a Game Boy Color ROM but the CGB flag at 0x143 is ' + hex(d[0x143]) + '.');
        if (r.platform === 'gb' && d[0x143] === 0x80) r.platform = 'gbc';
        if (d.length > V.LIMITS.gb[1]) E(r, 'The file is larger than any Game Boy cartridge.');
    }

    function nes(d, r) {
        const prg = d[4], chr = d[5], f6 = d[6], f7 = d[7], trainer = (f6 & 4) ? 512 : 0;
        r.info.prgBanks = prg; r.info.chrBanks = chr; r.info.mapper = (f7 & 0xF0) | (f6 >> 4); r.info.mirroring = (f6 & 8) ? 'four-screen' : (f6 & 1) ? 'vertical' : 'horizontal';
        if (!prg) E(r, 'The header says 0 PRG banks: the ROM has no program.');
        const want = 16 + trainer + prg * 16384 + chr * 8192;
        r.info.expectedSize = want;
        if (d.length < want) E(r, 'The header needs ' + kb(want) + ' of data but the file is only ' + kb(d.length) + '.');
        else if (d.length > want + 16) W(r, 'The file is ' + kb(d.length - want) + ' longer than the header describes; emulators ignore the extra bytes.');
        if (!chr) r.info.note = 'CHR banks are 0: the game writes its own tiles to video memory (CHR RAM).';
    }

    function psx(d, r) {
        const textSize = u32(d, 0x1C), entry = u32(d, 0x10), load = u32(d, 0x18);
        r.info.entry = hex(entry); r.info.loadAddress = hex(load); r.info.textSize = textSize;
        if (!textSize) E(r, 'The PS-X EXE header says the program is 0 bytes.');
        if (0x800 + textSize > d.length) E(r, 'The program (' + kb(textSize) + ') does not fit in the file.');
        if (d.length < V.LIMITS.psx[0]) E(r, 'The file is too small to be a PlayStation program.');
    }

    /* ------------------------------------------------------------------ the one call everything uses */
    V.rom = (bytes, opts) => {
        opts = opts || {};
        if (!bytes || !bytes.length) { const e = NEW(); E(e, 'There are no bytes to check.'); return e; }
        const L = Lab();
        if (!L || !L.detect) { const e = NEW(); E(e, 'The platform detector (nrlab.js) is not loaded, so nothing can be checked.'); return e; }
        const d = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
        const r = NEW(); r.size = d.length; r.platform = opts.platform || V.detect(d); r.name = nameOf(L, r.platform);
        if (opts.file) r.file = String(opts.file);
        if (r.platform === 'unknown') { E(r, 'This is not a ROM the studio knows: no DS, N64, SNES, GBA, Game Boy, NES or PlayStation signature.'); return r; }
        const lim = V.LIMITS[r.platform];
        if (lim && (d.length < lim[0] || d.length > lim[1])) E(r, 'The file is ' + kb(d.length) + ', outside the ' + r.name + ' range (' + kb(lim[0]) + ' to ' + kb(lim[1]) + ').');
        try { ({ nds, n64, snes, gba, gb, gbc: gb, nes, psx })[r.platform](d, r); } catch (e) { E(r, 'The header could not be read: ' + e.message); }
        if (r.platform !== 'gb' && r.platform !== 'gbc' && r.platform !== 'nes') {
            const b = V.nrg(d);
            r.block = b;
            r.sections = b.sections;
            b.errors.forEach(m => E(r, m));
            b.warnings.forEach(m => W(r, m));
            if (b.at >= 0) r.info.gameData = { at: b.at, capacity: b.capacity, used: b.used, count: b.count };
            /* the N64 mini engine carries its own NRMNDATA block instead of NRGDATA1 */
            else if (r.platform === 'n64' && hasMagic(d, 'NRMNDATA')) r.info.gameData = 'mini-engine format (NRMNDATA)';
            /* only the DS and N64 engines keep their game data in the NRGDATA1 block; the SNES and PlayStation
             * engines pack their own format, so a missing block there is normal and says nothing about the build. */
            else if (r.platform === 'nds' || r.platform === 'n64') E(r, 'No NRGDATA1 game-data block was found, so this ' + r.name + ' build carries no packed game data.');
            else r.info.gameData = 'this console packs its game data in its own format (no NRGDATA1 block)';
        }
        r.ok = r.errors.length === 0;
        return r;
    };
    /* the studio's own name for "check this build" */
    V.check = V.rom;

    V.brief = r => {
        if (!r) return 'Nothing to report.';
        if (!r.ok) return '\u2718 ' + (r.name || 'ROM') + ' NOT clean: ' + r.errors[0] + (r.errors.length > 1 ? ' (+' + (r.errors.length - 1) + ' more)' : '');
        const parts = [];
        if (r.info && r.info.title) parts.push(r.info.title);
        parts.push(kb(r.size));
        if (r.info && r.info.gameData && typeof r.info.gameData === 'object') {
            if (!r.info.gameData.count) parts.push('bare engine template, no game data packed yet');
            else parts.push(r.info.gameData.count + ' game section' + (r.info.gameData.count === 1 ? '' : 's') + ' (' + kb(r.info.gameData.used) + ' of ' + kb(r.info.gameData.capacity) + ')');
        }
        else if (r.platform !== 'gb' && r.platform !== 'gbc' && r.platform !== 'nes') parts.push('no packed game data');
        return '\u2714 ' + (r.name || 'ROM') + ' verified: ' + parts.join(', ') + (r.warnings.length ? ' \u26a0 ' + r.warnings.length + ' warning' + (r.warnings.length === 1 ? '' : 's') : '');
    };

    V.summary = r => {
        if (!r) return ['Nothing to check.'];
        const out = [ (r.ok ? '\u2714 ' : '\u2718 ') + (r.name || 'ROM') + ' \u00b7 ' + kb(r.size) + (r.platform === 'unknown' ? '' : ' \u00b7 ' + r.platform) ];
        Object.keys(r.info || {}).forEach(k => {
            const v = r.info[k];
            if (v == null || v === '' || (typeof v === 'object' && !Array.isArray(v))) {
                if (v && typeof v === 'object') out.push('  ' + k + ': ' + Object.keys(v).map(x => x + ' ' + (typeof v[x] === 'number' ? v[x] : v[x])).join(', '));
                return;
            }
            out.push('  ' + k + ': ' + v);
        });
        if (r.block && r.block.at >= 0) {
            out.push('  game data at ' + hex(r.block.at) + ': ' + r.block.count + ' section(s), ' + kb(r.block.used) + ' of ' + kb(r.block.capacity) + ' used');
            r.sections.forEach(s => out.push('    ' + (s.id || '?') + '  ' + kb(s.size) + ' at +' + s.offset));
        }
        (r.errors || []).forEach(m => out.push('  \u2718 ' + m));
        (r.warnings || []).forEach(m => out.push('  \u26a0 ' + m));
        out.push('  (This checks the file itself. Running and looking at the game needs a real emulator \u2014 see docs/EMULATORS.md.)');
        return out;
    };

    /* every console the studio exports to, so a UI can show what can be checked without any outside tool */
    V.PLATFORMS = ['nds', 'n64', 'snes', 'gba', 'gb', 'gbc', 'nes', 'psx'];
    V.canVerify = p => V.PLATFORMS.indexOf(p) >= 0;

    if (typeof module !== 'undefined') module.exports = V; else root.NRVerify = V;
})(typeof window !== 'undefined' ? window : globalThis);
