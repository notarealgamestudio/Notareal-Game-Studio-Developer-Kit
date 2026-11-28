/* nrplatform.js - the platform adapters. The AI asks for build_project / rom_inspect / rom_validate and this
 * module decides what that means for the chosen console. Nintendo DS is the first adapter with a real toolchain
 * (devkitARM + libnds + ndstool); the other consoles report honestly what the kit can do for them today.
 *
 *   NRPlatform.list()                 -> every console and its status
 *   NRPlatform.detect()               -> which toolchains/binaries exist on THIS computer
 *   NRPlatform.ds.createProject(ws, {title, gamecode, author})   -> writes a buildable project
 *   NRPlatform.ds.build(ws, {timeoutMs})                         -> make + validate the .nds
 *   NRPlatform.ds.inspect(buf) / .validate(buf)                  -> ROM header, checksums, problems
 *   NRPlatform.ds.convertImage({width,height,rgba})              -> DS palette + 4bpp tiles + tilemap
 *
 * Nothing here pretends a tool exists: build() returns code 'no-toolchain' with install steps when
 * DEVKITARM is missing, and capabilities() says so before anything else.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const P = {};
    const node = name => { if (!isNode) throw new Error('This needs the desktop program or the command line.'); return require(name); };
    P.LOGO = [0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B, 0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D, 0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E, 0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99, 0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC, 0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E];
    const asBytes = b => b instanceof Uint8Array ? b : new Uint8Array(b);
    const u16 = (d, o) => d[o] | (d[o + 1] << 8), u32 = (d, o) => (d[o] | (d[o + 1] << 8) | (d[o + 2] << 16) | (d[o + 3] << 24)) >>> 0;
    const str = (d, o, n) => { let s = ''; for (let i = 0; i < n; i++) { const c = d[o + i]; if (!c) break; s += String.fromCharCode(c); } return s; };
    /* CRC-16 used by the NDS header (reflected 0xA001, init 0xFFFF) */
    P.crc16 = (d, len) => { d = asBytes(d); let c = 0xFFFF; for (let i = 0; i < len; i++) { c ^= d[i]; for (let b = 0; b < 8; b++) c = (c & 1) ? ((c >> 1) ^ 0xA001) : (c >> 1); } return c & 0xFFFF; };

    /* ---------- consoles ---------- */
    const PLATFORMS = [
        { id: 'nds', name: 'Nintendo DS', kind: 'toolchain', build: true, note: 'devkitARM + libnds + ndstool, or the existing BlocksDS engines.' },
        { id: 'snes', name: 'Super Nintendo', kind: 'engine-rom', build: false, note: 'PVSnesLib engines already shipped (side2d, kart, basket); no general toolchain build yet.' },
        { id: 'gba', name: 'Game Boy Advance', kind: 'engine-rom', build: false, note: 'mini engine ROMs (+ sound) are prebuilt; devkitARM GBA build not wired.' },
        { id: 'gbc', name: 'Game Boy Color', kind: 'engine-rom', build: false, note: 'mini engine + Moonlight Holler ROMs are prebuilt.' },
        { id: 'gb', name: 'Game Boy', kind: 'engine-rom', build: false, note: 'mini engine ROMs are prebuilt.' },
        { id: 'nes', name: 'NES', kind: 'engine-rom', build: false, note: 'mini engine ROMs are prebuilt.' },
        { id: 'n64', name: 'Nintendo 64', kind: 'engine-rom', build: false, note: 'libdragon/w3soft ROMs are prebuilt.' },
        { id: 'psx', name: 'PlayStation', kind: 'engine-rom', build: false, note: 'PSn00bSDK PS-EXE builds are prebuilt.' }
    ];
    P.list = () => PLATFORMS.map(p => Object.assign({}, p));
    P.get = id => P.list().find(p => p.id === String(id).toLowerCase()) || null;

    /* ---------- toolchain detection (real, no guessing) ---------- */
    P.detect = overrides => {
        overrides = overrides || {};
        if (!isNode) return { node: false, devkitpro: false, blocksds: false, make: false, ndstool: false };
        const fs = node('fs'), cp = node('child_process'), path = node('path');
        const has = p => { try { return !!p && fs.existsSync(p); } catch (e) { return false; } };
        const which = bin => overrides[bin] !== undefined ? overrides[bin] : (() => { try { return cp.execFileSync('which', [bin], { stdio: ['ignore', 'pipe', 'ignore'] }).toString().trim() || null; } catch (e) { return null; } })();
        const dkp = process.env.DEVKITPRO || '/opt/devkitpro', dka = process.env.DEVKITARM || (has(path.join(dkp, 'devkitARM')) ? path.join(dkp, 'devkitARM') : null);
        const bds = process.env.BLOCKSDS || (has('/opt/blocksds/core') ? '/opt/blocksds/core' : null);
        const make = overrides.make !== undefined ? overrides.make : which('make');
        const ndstool = overrides.ndstool !== undefined ? overrides.ndstool : (which('ndstool') || (dka && has(path.join(dka, 'bin', 'ndstool')) ? path.join(dka, 'bin', 'ndstool') : null));
        return {
            node: true, devkitpro: has(path.join(dkp, 'libnds')) ? dkp : false, devkitARM: has(dka || '') ? dka : false,
            devkitarm: !!dka && has(path.join(dka, 'ds_rules')), blocksds: has(bds || '') ? bds : false,
            make: make || false, ndstool: ndstool || false, python: which('python3') || false
        };
    };
    P.capabilities = overrides => {
        const d = P.detect(overrides);
        return {
            inspect: true, validate: true, template: true, assetConvert: true,
            build: !!(d.devkitarm && d.make), package: !!d.ndstool,
            engineRomBuild: !!(d.blocksds && d.make),
            emulator: false,
            detail: { devkitARM: !!d.devkitarm, ndstool: !!d.ndstool, make: !!d.make, blocksds: !!d.blocksds }
        };
    };
    P.installSteps = () => [
        'Nintendo DS builds need devkitARM + libnds on this computer (a desktop, not a browser tab).',
        'Windows / macOS / Linux: run the devkitPro pacman installer from https://devkitpro.org/wiki/Getting_Started',
        '  then install the DS group:  sudo dkp-pacman -S nds-dev',
        'Set the environment:  DEVKITPRO=/opt/devkitpro  DEVKITARM=/opt/devkitpro/devkitARM',
        'Check it:  make --version  &&  ndstool --help',
        'The kit\'s own engines in ds/engine build with BlocksDS instead: BLOCKSDS=/opt/blocksds/core make'
    ];

    /* ---------- ROM header ---------- */
    /* Offsets and both checksums verified against the 11 engine ROMs in this repository:
     * logo CRC16 at 0x15C over 0xC0..0x15B, header CRC16 at 0x15E over 0x000..0x15D (11/11 match),
     * ARM9 at 0x20/0x24/0x28/0x2C, ARM7 at 0x30/0x34/0x38/0x3C, banner at 0x68, used size 0x80. */
    P.inspect = buf => {
        const d = asBytes(buf);
        if (d.length < 0x200) return { ok: false, msg: 'That file is too small to be an NDS ROM (' + d.length + ' bytes).' };
        const logoCrcStored = u16(d, 0x15C), logoCrcCalc = P.crc16(d.slice(0xC0, 0x15C), 0x9C);
        const crcStored = u16(d, 0x15E), crcCalc = P.crc16(d.slice(0, 0x15E), 0x15E);
        let logoPlain = true; for (let i = 0; i < P.LOGO.length; i++) if (d[0xC0 + i] !== P.LOGO[i]) { logoPlain = false; break; }
        const info = {
            title: str(d, 0x00, 12).trim(), gameCode: str(d, 0x0C, 4), makerCode: str(d, 0x10, 2),
            unitCode: d[0x12], deviceCapacity: d[0x14], romSizeField: u32(d, 0x80), headerSize: u32(d, 0x84),
            arm9: { offset: u32(d, 0x20), entry: u32(d, 0x24), load: u32(d, 0x28), size: u32(d, 0x2C) },
            arm7: { offset: u32(d, 0x30), entry: u32(d, 0x34), load: u32(d, 0x38), size: u32(d, 0x3C) },
            fnt: { offset: u32(d, 0x40), size: u32(d, 0x44) }, fat: { offset: u32(d, 0x48), size: u32(d, 0x4C) },
            banner: u32(d, 0x68), fileSize: d.length,
            headerCrc: { stored: crcStored, computed: crcCalc, ok: crcStored === crcCalc },
            logoCrc: { stored: logoCrcStored, computed: logoCrcCalc, ok: logoCrcStored === logoCrcCalc },
            logoPlain, logoEncrypted: d[0xC0] === 0x24 && d[0xC1] === 0xFF && d[0xC2] === 0xAE && d[0xC3] === 0x51
        };
        return { ok: true, msg: (info.title || '(no title)') + '  ' + info.gameCode + '  ' + Math.round(d.length / 1024) + ' KB', rom: info };
    };
    P.validate = buf => {
        const d = asBytes(buf), r = P.inspect(d);
        if (!r.ok) return { ok: false, problems: [r.msg], warnings: [], rom: null };
        const i = r.rom, problems = [], warnings = [];
        /* ndstool stores the logo encrypted by default (0x24 0xFF 0xAE 0x51...), so the plain logo is not expected.
           What must hold is the logo CRC over whatever bytes are stored at 0xC0..0x15B. */
        if (!i.logoCrc.ok) problems.push('Nintendo logo CRC16 is ' + i.logoCrc.stored.toString(16) + ', should be ' + i.logoCrc.computed.toString(16) + ' (header 0xC0-0x15B is damaged).');
        if (!i.logoPlain && !i.logoEncrypted) warnings.push('The logo area is neither the plain Nintendo logo nor the usual encrypted one; check the toolchain that made this ROM.');
        if (!i.headerCrc.ok) problems.push('Header CRC16 is ' + i.headerCrc.stored.toString(16) + ', should be ' + i.headerCrc.computed.toString(16) + '.');
        if (i.arm9.offset < 0x200 || !i.arm9.size) problems.push('ARM9 binary is missing from the header.');
        else if (i.arm9.offset + i.arm9.size > d.length) problems.push('ARM9 binary runs past the end of the file.');
        if (!i.arm7.size) problems.push('ARM7 binary is missing from the header.');
        else if (i.arm7.offset + i.arm7.size > d.length) problems.push('ARM7 binary runs past the end of the file.');
        if (i.romSizeField && i.romSizeField > d.length) problems.push('Header says the used ROM is ' + i.romSizeField + ' bytes but the file is ' + d.length + '.');
        if (i.unitCode > 3) problems.push('Unit code ' + i.unitCode + ' is not a DS unit code.');
        if (!i.title) problems.push('The ROM title is empty.');
        if (i.gameCode === '####') warnings.push('Game code is not set (####); set GAME_CODE in the Makefile so saves and launchers can tell games apart.');
        else if (!/^[A-Z0-9]{4}$/.test(i.gameCode)) warnings.push('Game code "' + i.gameCode + '" is not 4 capital letters/digits.');
        return { ok: problems.length === 0, problems, warnings, rom: i };
    };

    /* ---------- project template ---------- */
    const TPL_ROOT = () => node('path').join(__dirname, '..', 'platform', 'nds', 'template');
    P.template = () => {
        const fs = node('fs'), path = node('path'), dir = TPL_ROOT(), files = {};
        const walk = d => { for (const e of fs.readdirSync(d, { withFileTypes: true })) { const f = path.join(d, e.name); if (e.isDirectory()) walk(f); else files[path.relative(dir, f).replace(/\\/g, '/')] = fs.readFileSync(f, 'utf8'); } };
        walk(dir); return files;
    };
    P.createProject = (ws, meta) => {
        meta = meta || {};
        const title = String(meta.title || 'Notareal Game').slice(0, 30);
        const gamecode = meta.gamecode == null || meta.gamecode === '' ? 'NRGS' : String(meta.gamecode).toUpperCase();
        if (!/^[A-Z0-9]{4}$/.test(gamecode)) return { ok: false, msg: 'Game code must be exactly 4 letters/digits (got "' + meta.gamecode + '"); it is what saves and launchers use to tell games apart.' };
        const tpl = P.template(), written = [];
        for (const [rel, body] of Object.entries(tpl)) {
            const text = rel === 'Makefile' ? body.replace('__TITLE__', title) : body.replace(/__TITLE__/g, title);
            written.push(ws.write(rel, text));
        }
        written.push(ws.write('include/README.txt', 'Put headers here. The Makefile adds -iquote include.\n'));
        written.push(ws.write('data/README.txt', 'Drop .bin files here: the Makefile links each one with bin2o (data/foo.bin -> foo_bin).\n'));
        written.push(ws.write('assets/README.txt', 'Source images and audio. Convert them with asset_convert before a build.\n'));
        written.push(ws.write('project.json', {
            format: 'notareal.project/1', platform: 'nds', title, gamecode, unitCode: 0,
            toolchain: 'devkitARM + libnds', build: 'make', rom: null,
            createdAt: new Date().toISOString(), note: 'Created by the Notareal developer tools.'
        }));
        written.push(ws.write('.gitignore', 'build/\n*.elf\n*.nds\n.devkit/backups/\n'));
        written.push(ws.write('README.md', '# ' + title + '\n\nNintendo DS project made with the Notareal Game Studio developer kit.\n\n' +
            'Build: `make` (needs devkitARM + libnds, see docs/DS_DEVELOPMENT.md).\nThe ROM appears next to this file as `<folder name>.nds`.\n'));
        ws.log({ kind: 'project', platform: 'nds', title, files: written.length });
        return { ok: true, msg: 'Created a DS project "' + title + '" (' + written.length + ' files).', files: written };
    };

    /* ---------- build ---------- */
    P.build = (ws, opts) => {
        opts = opts || {};
        const cp = node('child_process'), fs = node('fs'), path = node('path');
        const det = P.detect(opts.overrides);
        if (!isNode) return { ok: false, code: 'no-node', msg: 'Building needs the desktop program or the command line.' };
        if (!det.make) return { ok: false, code: 'no-toolchain', msg: 'make was not found. ' + P.installSteps()[0], steps: P.installSteps(), detect: det };
        if (!det.devkitarm) return { ok: false, code: 'no-toolchain', msg: 'devkitARM (with libnds ds_rules) was not found; the DS project cannot be compiled here.', steps: P.installSteps(), detect: det };
        if (!fs.existsSync(path.join(ws.root, 'Makefile'))) return { ok: false, code: 'no-project', msg: 'There is no Makefile in ' + ws.root + '.' };
        const before = ws.snapshot(), started = Date.now();
        const env = Object.assign({}, process.env, { DEVKITPRO: process.env.DEVKITPRO || path.dirname(det.devkitARM), DEVKITARM: det.devkitARM });
        const r = cp.spawnSync('make', ['-j', String(opts.jobs || 4)], { cwd: ws.root, env, encoding: 'utf8', timeout: opts.timeoutMs || 240000, maxBuffer: 16 << 20 });
        const log = String((r.stdout || '') + (r.stderr || '')).slice(-20000), elapsed = Date.now() - started;
        const changed = ws.changedSince(before);
        ws.log({ kind: 'build', platform: 'nds', code: r.status, elapsed });
        const fail = { ok: false, code: 'compile-error', msg: 'The build failed (exit ' + r.status + ').', log, errors: P.parseErrors(log), changed, elapsed, detect: det };
        if (r.error && r.error.code === 'ETIMEDOUT') return Object.assign({}, fail, { code: 'timeout', msg: 'The build ran longer than ' + Math.round((opts.timeoutMs || 240000) / 1000) + ' s and was stopped.' });
        const roms = ws.list('.', { depth: 1 }).filter(f => !f.dir && /\.nds$/i.test(f.path));
        if (r.status !== 0) return Object.assign(fail, { roms: roms.map(x => x.path) });
        const rom = roms[0];
        if (!rom) return { ok: false, code: 'no-rom', msg: 'make finished but no .nds file was produced.', log, errors: P.parseErrors(log), changed, elapsed, detect: det };
        const v = P.validate(ws.readBin(rom.path));
        ws.log({ kind: 'rom', path: rom.path, ok: v.ok, problems: v.problems });
        return {
            ok: v.ok, code: v.ok ? 'ok' : 'invalid-rom', msg: v.ok ? 'Built ' + rom.path + ' (' + Math.round(v.rom.fileSize / 1024) + ' KB, header checksum valid).' : 'The ROM was built but does not validate: ' + v.problems.join(' '),
            rom: rom.path, romInfo: v.rom, problems: v.problems, log, errors: P.parseErrors(log), changed, elapsed, detect: det
        };
    };
    P.parseErrors = log => String(log || '').split('\n').filter(l => /(^|\s)(error|Error|undefined reference|No such file)/.test(l) && !/0 errors?/.test(l)).slice(0, 20).map(s => s.trim());

    /* ---------- asset pipeline: RGBA -> DS palette + 4bpp tiles + tilemap ---------- */
    P.convertImage = (img, opts) => {
        opts = opts || {};
        const w = +img.width | 0, h = +img.height | 0, rgba = img.rgba;
        if (!w || !h || !rgba || rgba.length < w * h * 4) return { ok: false, msg: 'convertImage needs {width, height, rgba} with width*height*4 bytes.', problems: ['bad image data'] };
        const problems = [];
        if (w % 8 || h % 8) problems.push('Image is ' + w + 'x' + h + '; DS tiles are 8x8 so both sides must be a multiple of 8.');
        const maxColors = opts.maxColors === 256 ? 256 : 16, bpp = maxColors === 256 ? 8 : 4;
        const counts = new Map();
        for (let i = 0; i < w * h; i++) { const a = rgba[i * 4 + 3]; if (a < 128) continue; const k = (rgba[i * 4] >> 3 << 10) | (rgba[i * 4 + 1] >> 3 << 5) | (rgba[i * 4 + 2] >> 3); counts.set(k, (counts.get(k) || 0) + 1); }
        const top = [...counts.entries()].sort((a, b) => b[1] - a[1]).slice(0, maxColors - 1).map(e => e[0]);
        const palette = [0].concat(top);            // index 0 = transparent
        if (counts.size > maxColors) problems.push(counts.size + ' colours, reduced to ' + maxColors + ' (nearest match).');
        const nearest = k => { let best = 1, bd = 1e9; for (let i = 1; i < palette.length; i++) { const d = ((palette[i] ^ k) & 0x1F) + (((palette[i] ^ k) >> 5 & 0x1F) << 1) + (((palette[i] ^ k) >> 10 & 0x1F) << 1); if (d < bd) { bd = d; best = i; } } return best; };
        const tileW = Math.ceil(w / 8), tileH = Math.ceil(h / 8), tiles = new Uint8Array(tileW * tileH * (bpp === 8 ? 64 : 32)), tilemap = new Uint16Array(tileW * tileH);
        for (let ty = 0; ty < tileH; ty++) for (let tx = 0; tx < tileW; tx++) {
            const t = ty * tileW + tx, base = t * (bpp === 8 ? 64 : 32);
            for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) {
                const px = tx * 8 + x, py = ty * 8 + y, o = (py * w + px) * 4, a = px < w && py < h ? rgba[o + 3] : 0;
                const idx = a < 128 ? 0 : nearest((rgba[o] >> 3 << 10) | (rgba[o + 1] >> 3 << 5) | (rgba[o + 2] >> 3));
                if (bpp === 8) tiles[base + y * 8 + x] = idx; else tiles[base + y * 4 + (x >> 1)] |= (x & 1) ? (idx << 4) : (idx & 0x0F);
            }
            tilemap[t] = t & 0x3FF;
        }
        if (tileW * tileH > 1024) problems.push(tileW * tileH + ' tiles; a 4bpp OBJ sheet tops out at 1024.');
        return { ok: problems.length === 0, problems, bpp, palette, paletteCount: palette.length, tiles, tilemap, tileCount: tileW * tileH, width: w, height: h, bytes: tiles.length + tilemap.byteLength };
    };

    /* ---------- DS adapter ---------- */
    const DS = { id: 'nds', name: 'Nintendo DS', detect: P.detect, capabilities: P.capabilities, installSteps: P.installSteps, inspect: P.inspect, validate: P.validate, template: P.template, createProject: P.createProject, build: P.build, convertImage: P.convertImage, parseErrors: P.parseErrors, crc16: P.crc16 };
    P.ds = DS;
    P.adapter = id => String(id).toLowerCase() === 'nds' ? DS : null;
    if (typeof module !== 'undefined') module.exports = P; else root.NRPlatform = P;
})(typeof window !== 'undefined' ? window : globalThis);
