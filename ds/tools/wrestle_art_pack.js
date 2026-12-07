#!/usr/bin/env node
/* wrestle_art_pack.js - put a character art pack into the ICW wrestling DS ROM, then photograph the result.
 *
 * The pack is the same one the studio's Face tools read (editor_faces.js "Use an art pack folder", kit/nrfaces.js
 * artPack): one picture per wrestler, named after them, in two folders -
 *     portraits/<Name>.png      128x160 (or any shape), the player-menu picture: roster grid, select screen, match HUD
 *     face_skins/<Name>.png     64x64, the picture painted on the model's head
 * A folder named portraits / menus / select / promo / shot counts as menu pictures; faces / heads / skins / wrap counts
 * as face skins. A flat folder of pictures is read as face skins. Pictures are matched to the wrestlers by name
 * ("Steve ring gear.png" -> STEVE); a wrestler with no picture keeps what the engine already has.
 *
 * The twelve roster slots are the engine's own (main.c SLOT[12], cast.c names) unless the ROM you point it at carries a
 * WRCF section, in which case the names in that section win. Nothing is rebuilt and nothing is compiled: the WRCF and
 * every other section of the ROM are copied across byte for byte, and only the FACE (64x64 RGB555 per slot, 8,192 B)
 * and PORT (46x46 RGB555 per slot, 4,232 B) sections are written - the two the engine reads for pictures. No ARM
 * toolchain is needed, and no name, look, stat or rule of the game can change by accident.
 *
 * The pictures go through the same kit code the studio export uses, so the bytes are identical:
 *     kit/nrfaces.js  menuPicture(im, {whole:true}) + rgb555B64(im, 46)  -> the PORT picture (the middle square of a
 *                                                                         128x160 portrait, undistorted)
 *                     rgb555B64(im, 64)                                 -> the FACE wrap
 *     kit/nrkit.js    patchROM()                                        -> writes the block into the ROM
 *
 * Usage
 *   node tools/wrestle_art_pack.js <pack-dir> [options]
 *     --rom <rom.nds>      template to read (default engine/wrestling/nr_wrestling.nds)
 *     --out <rom.nds>      where to write the patched ROM (default artifacts/icw_wrestling/icw_wrestling.nds)
 *     --json <file>        also save the packed pictures (base64) so a build can be repeated without the originals
 *     --shots <dir>        after building, boot the ROM headless in DeSmuME and take the five screenshots there
 *     --python <exe>       interpreter that has py-desmume (default ds/.emu-libs/venv/bin/python, else python3)
 *     --libdir <dir>       extra shared libraries for DeSmuME (default ds/.emu-libs/lib when it exists)
 *     --frames <n>         frames to run for the screenshots (default 1700)
 *     --dry-run            print what would be set, build nothing
 *     --standin <dir>      write twelve labelled stand-in pictures (one pair per roster slot) into <dir> and stop,
 *                          so the whole path can be proved before the real art exists
 *
 *   node tools/wrestle_art_pack.js --standin /tmp/pack
 *   node tools/wrestle_art_pack.js /tmp/pack --out /tmp/icw.nds --shots /tmp/shots
 *   node tools/wrestle_art_pack.js ~/ICW/pack --json artifacts/icw_wrestling/artpack.json --shots artifacts/icw_wrestling/screens
 */
'use strict';
const fs = require('fs'), path = require('path'), { spawnSync } = require('child_process');
const ROOT = path.join(__dirname, '..');                    // ds/
const { PNG } = require('pngjs');
global.window = global;                                     // the kit modules are written for a browser root
const F = require('../kit/nrfaces.js'), K = require('../kit/nrkit.js');

const ROM = path.join(ROOT, 'engine/wrestling/nr_wrestling.nds');
const OUT = path.join(ROOT, 'artifacts/icw_wrestling/icw_wrestling.nds');
const EMU_PY = path.join(ROOT, '.emu-libs/venv/bin/python');
const EMU_LIB = path.join(ROOT, '.emu-libs/lib');
const FACE_BYTES = 64 * 64 * 2, PORT_BYTES = 46 * 46 * 2;
/* the scripted run the committed shots came from: START off the splash, SINGLES, your wrestler, the rival, then a few
   frames of the match with the move hints up. Each frame is renamed after the picture it is. */
const RUN = { frames: 1700, shots: [420, 540, 660, 1000, 1690],
    keys: '320-323:START,440-443:A,560-563:A,680-683:A,900-960:UP,1000-1010:A,1150-1156:A,1300-1320:RIGHT,1400-1410:A',
    names: { 420: '01_match_type.png', 540: '02_choose_wrestler.png', 660: '03_choose_opponent.png',
             1000: '04_in_ring.png', 1690: '05_move_hints.png' } };

const say = s => process.stdout.write(s + '\n');
const fail = s => { process.stderr.write(s + '\n'); process.exit(1); };

/* ---------------------------------------------------------------- the ROM's data block */
/* The engine binary contains the magic string too, and the empty template block has used = 0, so a section read is
   only valid where the capacity after the magic is a real capacity (the same test kit/nrkit.js patchROM makes). */
function readSections(buf) {
    let at = -1;
    for (let i = 0; i + 16 < buf.length; i += 4) {
        if (buf.toString('latin1', i, i + 8) !== 'NRGDATA1') continue;
        const cap = buf.readUInt32LE(i + 8);
        if (cap >= 65536 && cap <= 4 << 20) { at = i; break; }
    }
    if (at < 0) throw new Error('not a Notareal engine template: no NRGDATA1 block with a capacity');
    const capacity = buf.readUInt32LE(at + 8), used = buf.readUInt32LE(at + 12);
    const count = used >= 20 ? buf.readUInt32LE(at + 16) : 0, secs = [];
    for (let k = 0; k < count; k++) {
        const id = buf.toString('latin1', at + 20 + k * 12, at + 24 + k * 12);
        const off = buf.readUInt32LE(at + 24 + k * 12), len = buf.readUInt32LE(at + 28 + k * 12);
        secs.push({ id: id, data: Buffer.from(buf.subarray(at + off, at + off + len)) });
    }
    return { capacity: capacity, used: used, secs: secs };
}
/* the header layout kit/nrkit.js buildDSWrestling writes: magic, capacity (kept by patchROM), used, count, then a
   12-byte table per section and the payloads, every section 16-byte aligned */
function assemble(secs) {
    const hdr = 20 + 12 * secs.length; let off = (hdr + 15) & ~15;
    const offs = secs.map(s => { const o = off; off = (off + s.data.length + 15) & ~15; return o; });
    const blk = new Uint8Array(off), v = new DataView(blk.buffer);
    blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0);
    v.setUint32(12, blk.length, true); v.setUint32(16, secs.length, true);
    secs.forEach((s, k) => {
        blk.set([...s.id].map(c => c.charCodeAt(0)), 20 + k * 12);
        v.setUint32(24 + k * 12, offs[k], true); v.setUint32(28 + k * 12, s.data.length, true);
        blk.set(s.data, offs[k]);
    });
    return blk;
}
/* FACE: u8 count, 3 pad, then per record u8 roster slot, 3 pad, 64x64 RGB555. PORT: the same with 46x46. These are the
   records engine/wrestling/source/main.c load_faces() / load_portraits() read; the slot is SLOT[] index, so the art
   lands on the wrestler standing in that slot whatever the roster is called. */
function pictureSection(id, records, bytes) {
    const sec = new Uint8Array(4 + records.length * (4 + bytes));
    sec[0] = records.length;
    records.forEach(([slot, raw], k) => { sec[4 + k * (4 + bytes)] = slot; sec.set(raw, 4 + k * (4 + bytes) + 4); });
    return { id: id, data: Buffer.from(sec) };
}

/* ---------------------------------------------------------------- who is on the roster */
function stockNames() {
    const main = fs.readFileSync(path.join(ROOT, 'engine/wrestling/source/main.c'), 'utf8');
    const m = main.match(/SLOT\[12\]\s*=\s*\{([^}]*)\}/);
    if (!m) throw new Error('could not read SLOT[12] from engine/wrestling/source/main.c');
    const ids = m[1].split(',').map(s => s.trim()).filter(Boolean);
    const cast = fs.readFileSync(path.join(ROOT, 'engine/wrestling/source/cast.c'), 'utf8'), names = {};
    cast.replace(/D\[(C_[A-Z_]+)\]\s*=\s*\(Def\)\{\s*"([^"]*)"/g, (_, id, name) => { names[id] = name; });
    return ids.map(id => names[id] || id);
}
/* a WRCF record's name: 16 bytes, 7-bit, NUL padded (kit/nrkit.js writes it, main.c cast_define reads it) */
function wrcfNames(data) {
    const out = [];
    for (let i = 0; i < Math.min(12, data[0]); i++) {
        const o = 4 + i * 40; let name = '';
        for (let k = 0; k < 16; k++) { const c = data[o + k] & 127; if (!c) break; name += String.fromCharCode(c); }
        out.push(name);
    }
    return out;
}

/* ---------------------------------------------------------------- naming and packing */
const nameKey = s => String(s == null ? '' : s).toLowerCase().replace(/\.[a-z0-9]{1,5}$/, '').replace(/[^a-z0-9]+/g, ' ').trim();
/* A picture belongs to a wrestler when the file name holds their name (or the other way round), which is the studio's
   own rule (kit/nrfaces.js photoPairs), minus its "fill whoever is left in roster order" fallback: a command-line
   import should never guess, so a picture that matches nobody is reported instead of landing on a stranger. */
const nameMatch = (a, b) => { const x = nameKey(a), y = nameKey(b); return x.length >= 2 && y.length >= 2 && (x.indexOf(y) >= 0 || y.indexOf(x) >= 0); };
function pair(names, files) {
    const used = new Array(files.length).fill(false);
    return names.map(name => {
        const j = files.findIndex((f, i) => !used[i] && nameMatch(name, f.name));
        if (j >= 0) used[j] = true;
        return j;
    });
}
function readPNG(file) {
    const im = PNG.sync.read(fs.readFileSync(file));
    return { w: im.width, h: im.height, data: new Uint8ClampedArray(im.data) };
}
const b64toBytes = b64 => new Uint8Array(Buffer.from(b64, 'base64'));
/* menu picture: the pack's portrait fills the square undistorted (128x160 -> the middle 128x128 -> 46x46) */
function portraitBits(im) { return b64toBytes(F.rgb555B64(F.menuPicture(im, { whole: true }).im, F.MENU[0])); }
/* face skin: the 64x64 picture the engine paints on the head. Opaque art only - a transparent pixel packs as black,
   exactly as kit/nrfaces.js rgb555B64 does in the studio. */
function faceBits(im) { return b64toBytes(F.rgb555B64(im, 64)); }

/* ---------------------------------------------------------------- stand-in art */
const DIGITS = ['111101101101111', '010110010010111', '111001111100111', '111001111001111', '101101111001001',
                '111100111001111', '111100111101111', '111001001001001', '111101111101111', '111101111001111'];
const COLOURS = [[214, 76, 92], [64, 132, 208], [232, 168, 60], [96, 190, 120], [178, 110, 214], [70, 196, 202],
                 [236, 122, 60], [128, 148, 84], [208, 96, 160], [102, 118, 220], [196, 196, 96], [120, 120, 132]];
function rect(im, x, y, w, h, c) {
    for (let j = Math.max(0, y); j < Math.min(im.h, y + h); j++) for (let i = Math.max(0, x); i < Math.min(im.w, x + w); i++) {
        const o = (j * im.w + i) * 4;
        im.data[o] = c[0]; im.data[o + 1] = c[1]; im.data[o + 2] = c[2]; im.data[o + 3] = 255;
    }
}
function digits(im, n, x, y, s, c) {
    String(n).split('').forEach((ch, i) => {
        const g = DIGITS[ch.charCodeAt(0) - 48];
        for (let r = 0; r < 5; r++) for (let q = 0; q < 3; q++) if (g[r * 3 + q] === '1') rect(im, x + (i * 4 + q) * s, y + r * s, s, s, c);
    });
}
const im2png = im => PNG.sync.write({ width: im.w, height: im.h, data: Buffer.from(im.data.buffer, im.data.byteOffset, im.data.length) });
function standin(dir, names) {
    const ins = { portraits: path.join(dir, 'portraits'), face_skins: path.join(dir, 'face_skins') };
    Object.values(ins).forEach(d => fs.mkdirSync(d, { recursive: true }));
    names.forEach((name, i) => {
        const c = COLOURS[i % COLOURS.length], dark = c.map(v => v >> 2), file = name.charAt(0) + name.slice(1).toLowerCase();
        const p = { w: 128, h: 160, data: new Uint8ClampedArray(128 * 160 * 4) };
        rect(p, 0, 0, 128, 160, c); rect(p, 8, 8, 112, 144, dark); rect(p, 14, 14, 100, 132, c);
        rect(p, 34, 46, 60, 54, dark); rect(p, 44, 60, 12, 10, [255, 255, 255]); rect(p, 72, 60, 12, 10, [255, 255, 255]);
        rect(p, 42, 88, 44, 6, [255, 255, 255]);
        digits(p, i + 1, 50, 116, 8, [255, 255, 255]);
        fs.writeFileSync(path.join(ins.portraits, file + '.png'), im2png(p));
        const s = { w: 64, h: 64, data: new Uint8ClampedArray(64 * 64 * 4) };
        rect(s, 0, 0, 64, 64, c); rect(s, 8, 12, 48, 40, dark);
        rect(s, 18, 24, 8, 6, [255, 255, 255]); rect(s, 38, 24, 8, 6, [255, 255, 255]); rect(s, 20, 40, 24, 4, [255, 255, 255]);
        digits(s, i + 1, 24, 2, 2, [255, 255, 255]);
        fs.writeFileSync(path.join(ins.face_skins, file + '.png'), im2png(s));
    });
    return ins;
}

/* ---------------------------------------------------------------- build */
function buildRom(romBuf, art, faces, shots) {
    const tmpl = readSections(romBuf), kept = tmpl.secs.filter(s => s.id !== 'FACE' && s.id !== 'PORT');
    const secs = kept.concat([pictureSection('FACE', faces, FACE_BYTES), pictureSection('PORT', shots, PORT_BYTES)]);
    const out = K.patchROM(new Uint8Array(romBuf), assemble(secs));
    return Buffer.from(out.rom);
}

/* ---------------------------------------------------------------- headless screenshots */
function takeShots(rom, dir, opts) {
    fs.mkdirSync(dir, { recursive: true });
    const py = opts.python || (fs.existsSync(EMU_PY) ? EMU_PY : 'python3'), run = path.join(__dirname, 'dsrun.py');
    const env = Object.assign({}, process.env);
    const lib = opts.libdir || (fs.existsSync(EMU_LIB) ? EMU_LIB : '');
    if (lib) env.LD_LIBRARY_PATH = lib + (env.LD_LIBRARY_PATH ? ':' + env.LD_LIBRARY_PATH : '');
    const prefix = path.join(dir, 'run');
    const r = spawnSync(py, [run, rom, prefix, String(opts.frames || RUN.frames), '--shots', RUN.shots.join(','), '--keys', RUN.keys], { env: env, encoding: 'utf8' });
    if (r.error || r.status !== 0) fail('DeSmuME run failed (' + (r.error ? r.error.message : 'exit ' + r.status) + '):\n' + (r.stderr || r.stdout || '').split('\n').slice(-6).join('\n'));
    let n = 0;
    RUN.shots.forEach(f => {
        const from = prefix + '_' + String(f).padStart(5, '0') + '.png', to = path.join(dir, RUN.names[f]);
        if (fs.existsSync(from)) { fs.renameSync(from, to); n++; }
    });
    if (fs.existsSync(prefix + '_last.png')) fs.unlinkSync(prefix + '_last.png');
    if (n !== RUN.shots.length) fail('expected ' + RUN.shots.length + ' screenshots, got ' + n);
    return n;
}

/* ---------------------------------------------------------------- main */
function main(argv) {
    const o = { rom: ROM, out: OUT, json: '', shots: '', python: '', libdir: '', frames: RUN.frames, dry: false, standin: '', pack: '' };
    for (let i = 0; i < argv.length; i++) {
        const a = argv[i], next = () => argv[++i];
        if (a === '--rom') o.rom = next();
        else if (a === '--out') o.out = next();
        else if (a === '--json') o.json = next();
        else if (a === '--shots') o.shots = next();
        else if (a === '--python') o.python = next();
        else if (a === '--libdir') o.libdir = next();
        else if (a === '--frames') o.frames = +next();
        else if (a === '--standin') o.standin = next();
        else if (a === '--dry-run') o.dry = true;
        else if (a.startsWith('-')) fail('unknown option ' + a);
        else o.pack = a;
    }
    if (!fs.existsSync(o.rom)) fail('no template ROM at ' + o.rom);
    const romBuf = fs.readFileSync(o.rom), tmpl = readSections(romBuf), wrcf = tmpl.secs.find(s => s.id === 'WRCF');
    const stock = stockNames(), inRom = wrcf ? wrcfNames(wrcf.data) : [], names = stock.map((n, i) => inRom[i] || n);
    say('ROM     ' + path.relative(ROOT, o.rom) + '  (' + romBuf.length + ' bytes, data block ' + tmpl.used + ' / ' + tmpl.capacity + ' B)');
    say('roster  ' + names.length + ': ' + names.join(', '));
    say('names   from ' + (wrcf ? 'the ROM WRCF section' : 'the engine stock cast (main.c SLOT / cast.c) - this ROM has no WRCF'));
    if (stock.length !== 12) fail('the engine cast is ' + stock.length + ' wrestlers, not 12');
    if (!wrcf) say('heads   note: this engine build applies a FACE wrap only through a WRCF record (main.c load_roster calls\n' +
        '        cast_define with it), and this ROM has no WRCF - the menu pictures land now, the head skins are written\n' +
        '        but only show on a ROM exported with a roster (point --rom at a studio export, or at one built with\n' +
        '        kit/nrkit.js buildDSWrestling).');

    if (o.standin) {
        const ins = standin(o.standin, names);
        say('wrote   ' + names.length * 2 + ' stand-in pictures to ' + path.resolve(o.standin));
        say('        ' + path.join(ins.portraits, '<Name>.png') + '   128x160 menu pictures');
        say('        ' + path.join(ins.face_skins, '<Name>.png') + '  64x64 face skins');
        say('next    node tools/wrestle_art_pack.js ' + o.standin + ' --out /tmp/icw.nds --shots /tmp/shots');
        return 0;
    }
    if (!o.pack) fail('give the pack folder, or --standin <dir> to write test pictures first');
    if (!fs.existsSync(o.pack) || !fs.statSync(o.pack).isDirectory()) fail('no pack folder at ' + o.pack);

    /* the pack: every PNG under the folder, sorted by the folder it sits in (kit/nrfaces.js artPack) */
    const found = [];
    (function walk(d) { fs.readdirSync(d, { withFileTypes: true }).sort((a, b) => a.name.localeCompare(b.name)).forEach(e => {
        const p = path.join(d, e.name);
        if (e.isDirectory()) walk(p); else if (/\.png$/i.test(e.name)) found.push(path.relative(o.pack, p).replace(/\\/g, '/'));
    }); })(o.pack);
    if (!found.length) fail('no .png files under ' + o.pack);
    const pack = F.artPack(found);
    say('pack    ' + found.length + ' pictures: ' + pack.shots.length + ' menu pictures, ' + pack.faces.length + ' face skins' +
        (pack.loose.length ? ', ' + pack.loose.length + ' outside a pictures folder (ignored)' : '') + (pack.flat ? ' (flat folder: read as face skins)' : ''));

    const shotAt = pair(names, pack.shots), faceAt = pair(names, pack.faces), art = [];
    names.forEach((name, i) => {
        const a = {};
        if (faceAt[i] >= 0) a.face = readPNG(path.join(o.pack, pack.faces[faceAt[i]].path));
        if (shotAt[i] >= 0) a.portrait = readPNG(path.join(o.pack, pack.shots[shotAt[i]].path));
        art.push(a.face || a.portrait ? a : null);
    });
    names.forEach((name, i) => {
        const a = art[i];
        say('  ' + String(i + 1).padStart(2) + ' ' + name.padEnd(9) + (a ? [
            a.portrait ? 'portrait ' + path.basename(pack.shots[shotAt[i]].path) + (a.portrait.w !== 128 || a.portrait.h !== 160 ? ' (' + a.portrait.w + 'x' + a.portrait.h + ')' : '') : '',
            a.face ? 'face ' + path.basename(pack.faces[faceAt[i]].path) + (a.face.w !== 64 || a.face.h !== 64 ? ' (' + a.face.w + 'x' + a.face.h + ')' : '') : ''
        ].filter(Boolean).join('  |  ') : 'left as the engine has it'));
    });
    const loose = pack.shots.concat(pack.faces).filter(f => !names.some(n => nameMatch(n, f.name)));
    if (loose.length) say('note    ' + loose.length + ' picture(s) matched no wrestler: ' + loose.map(f => f.path).join(', '));
    const set = art.filter(Boolean).length;
    if (!set) fail('no picture matched a wrestler name (' + names.join(', ') + ')');
    say('art     ' + set + ' of ' + names.length + ' wrestlers get pictures');
    if (o.dry) { say('dry run: nothing written'); return 0; }

    const faces = [], shots = [];
    names.forEach((name, i) => { const a = art[i]; if (!a) return;
        if (a.face) faces.push([i, faceBits(a.face)]);
        if (a.portrait) shots.push([i, portraitBits(a.portrait)]);
    });
    if (o.json) {
        const out = { rom: path.basename(o.rom), slots: names.map((name, i) => {
            const a = art[i] || {};
            return { slot: i, name: name,
                faceWrap: a.face ? { b64: Buffer.from(faceBits(a.face)).toString('base64') } : null,
                portraitWrap: a.portrait ? { b64: Buffer.from(portraitBits(a.portrait)).toString('base64') } : null };
        }) };
        fs.mkdirSync(path.dirname(path.resolve(o.json)), { recursive: true });
        fs.writeFileSync(o.json, JSON.stringify(out, null, 1));
        say('packed  ' + path.relative(process.cwd(), path.resolve(o.json)));
    }

    const rom = buildRom(romBuf, art, faces, shots), after = readSections(rom);
    if (rom.length !== romBuf.length) fail('the patched ROM changed size (' + romBuf.length + ' -> ' + rom.length + ')');
    const afterWrcf = after.secs.find(s => s.id === 'WRCF');
    if (wrcf && (!afterWrcf || Buffer.compare(afterWrcf.data, wrcf.data) !== 0)) fail('the roster section changed while adding art - refusing to write the ROM');
    const got = id => { const s = after.secs.find(x => x.id === id); return s ? s.data : null; };
    if (!got('FACE') || !got('PORT')) fail('the FACE/PORT sections did not land');
    say('sections ' + after.secs.map(s => s.id + ' ' + s.data.length + 'B').join(', ') + '  (block ' + after.used + ' / ' + after.capacity + ' B)');
    if (after.used > after.capacity) fail('the block is over the ROM capacity');
    fs.mkdirSync(path.dirname(path.resolve(o.out)), { recursive: true });
    fs.writeFileSync(o.out, rom);
    say('wrote   ' + path.relative(process.cwd(), path.resolve(o.out)) + '  (' + rom.length + ' bytes) - copy it to roms/NDS and open it in DraStic');

    if (o.shots) {
        const n = takeShots(path.resolve(o.out), path.resolve(o.shots), o);
        say('shots   ' + n + ' screenshots in ' + path.relative(process.cwd(), path.resolve(o.shots)) + ': ' + RUN.shots.map(f => RUN.names[f]).join(', '));
    }
    return 0;
}
process.exit(main(process.argv.slice(2)));
