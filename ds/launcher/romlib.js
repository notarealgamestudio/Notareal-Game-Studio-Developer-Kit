/* launcher/romlib.js - lets Joy search the ROM source libraries (the zips in library/rom_libraries and anything unpacked into
 * Notareal_Data/library). Read-only and fully offline. Zips are read in place with a small built-in reader (no unzip tool, nothing is
 * extracted to disk); text files (source, docs, JSON, asm, scripts) are indexed by name and content; ROM/binary files are listed only.
 * Nothing leaves the computer and nothing is written. */
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const TEXT = /\.(c|h|cpp|hpp|s|asm|inc|md|txt|json|js|py|sh|mk|makefile|ld|cfg|lst|sym|map|noi|html|css|csv|log)$|(^|\/)makefile$/i;
const MAX_FILE = 400000, MAX_SNIP = 220;

function readZip(src) {
    /* src is a file path or a Buffer (a zip inside a zip) */
    const isBuf = Buffer.isBuffer(src), fd = isBuf ? -1 : fs.openSync(src, 'r'), size = isBuf ? src.length : fs.fstatSync(fd).size;
    const rd = (buf, pos, len) => { if (isBuf) return src.copy(buf, 0, pos, pos + len); return fs.readSync(fd, buf, 0, len, pos); };
    const close = () => { if (!isBuf) fs.closeSync(fd); };
    const tail = Buffer.alloc(Math.min(size, 66000)); rd(tail, size - tail.length, tail.length);
    let e = -1; for (let i = tail.length - 22; i >= 0; i--) if (tail.readUInt32LE(i) === 0x06054b50) { e = i; break; }
    if (e < 0) { close(); throw new Error('not a zip file'); }
    let total = tail.readUInt16LE(e + 10), cdSize = tail.readUInt32LE(e + 12), cdOff = tail.readUInt32LE(e + 16);
    if (cdOff === 0xFFFFFFFF || total === 0xFFFF) { /* zip64 */
        const loc = tail.lastIndexOf(Buffer.from([0x50, 0x4b, 0x06, 0x07])); if (loc < 0) { close(); throw new Error('zip64 not supported'); }
        const o64 = Number(tail.readBigUInt64LE(loc + 8)), b = Buffer.alloc(56); rd(b, o64, 56); total = Number(b.readBigUInt64LE(32)); cdSize = Number(b.readBigUInt64LE(40)); cdOff = Number(b.readBigUInt64LE(48));
    }
    const cd = Buffer.alloc(cdSize); rd(cd, cdOff, cdSize);
    const files = []; let p = 0;
    for (let i = 0; i < total && p + 46 <= cd.length; i++) {
        if (cd.readUInt32LE(p) !== 0x02014b50) break;
        const method = cd.readUInt16LE(p + 10), csize = cd.readUInt32LE(p + 20), usize = cd.readUInt32LE(p + 24), nl = cd.readUInt16LE(p + 28), xl = cd.readUInt16LE(p + 30), cl = cd.readUInt16LE(p + 32), off = cd.readUInt32LE(p + 42);
        const name = cd.toString('utf8', p + 46, p + 46 + nl); p += 46 + nl + xl + cl;
        if (name.endsWith('/') || usize === 0xFFFFFFFF || csize === 0xFFFFFFFF || off === 0xFFFFFFFF) continue;
        files.push({ name, method, csize, usize, off });
    }
    const read = f => { const h = Buffer.alloc(30); rd(h, f.off, 30); const data = Buffer.alloc(f.csize); rd(data, f.off + 30 + h.readUInt16LE(26) + h.readUInt16LE(28), f.csize); return f.method === 0 ? data : zlib.inflateRawSync(data); };
    return { files, read, close };
}
const MAX_NESTED = 40 * 1024 * 1024;   /* zips inside a library are opened up to this size (the Windows program package inside v0.14 is skipped) */

module.exports = function createRomLib(dataDir, extraDirs, log) {
    const L = typeof log === 'function' ? log : () => {};
    const roots = () => [path.join(dataDir, 'library'), path.join(dataDir, 'library', 'rom_libraries')].concat(extraDirs || []).filter((d, i, a) => a.indexOf(d) === i && fs.existsSync(d));
    let cache = null;
    function scan() {
        const libs = [], seen = new Set();
        const walk = (dir, depth) => {
            let list; try { list = fs.readdirSync(dir, { withFileTypes: true }); } catch (e) { return; }
            for (const d of list) {
                const full = path.join(dir, d.name); if (seen.has(full)) continue;
                if (d.isDirectory() && depth < 3) { if (/^(\.git|node_modules)$/.test(d.name)) continue; walk(full, depth + 1); }
                else if (d.isFile() && /\.zip$/i.test(d.name)) { seen.add(full); libs.push({ kind: 'zip', id: d.name.replace(/\.zip$/i, ''), file: full }); }
            }
        };
        roots().forEach(r => walk(r, 0));
        const out = [];
        const addZip = (id, z, label, depth, outEntries) => {
            for (const f of z.files) {
                const name = label ? label + '!/' + f.name : f.name;
                if (/\.zip$/i.test(f.name) && depth < 2 && f.usize <= MAX_NESTED) {
                    try { const buf = z.read(f), inner = readZip(buf); addZip(id, inner, name, depth + 1, outEntries); continue; } catch (e) { /* listed as a plain file below */ }
                }
                outEntries.push({ lib: id, name, size: f.usize, text: TEXT.test(f.name) && f.usize <= MAX_FILE, f, z });
            }
        };
        for (const l of libs) {
            try {
                const z = readZip(l.file), entries = []; addZip(l.id, z, '', 0, entries);
                out.push({ id: l.id, file: l.file, count: entries.length, textCount: entries.filter(e => e.text).length, entries });
            } catch (e) { out.push({ id: l.id, file: l.file, error: e.message, count: 0, textCount: 0, entries: [] }); L('romlib: ' + l.file + ': ' + e.message); }
        }
        cache = { at: Date.now(), libs: out, textIndex: null }; return cache;
    }
    const get = () => cache || scan();
    const status = () => { const c = get(); return { ok: true, libraries: c.libs.map(l => ({ id: l.id, files: l.count, textFiles: l.textCount, error: l.error || null })), folders: roots(), note: c.libs.length ? c.libs.length + ' ROM source librar' + (c.libs.length === 1 ? 'y' : 'ies') + ' found.' : 'No ROM libraries found. Put the library zips in Notareal_Data/library (or library/rom_libraries next to the program).' }; };
    const refresh = () => { cache = null; return status(); };
    const content = e => { try { return e.z.read(e.f).toString('utf8'); } catch (x) { return ''; } };
    function search(query, max) {
        const c = get(), words = String(query || '').toLowerCase().split(/[^a-z0-9_.+-]+/).filter(w => w.length > 1).slice(0, 8);
        if (!words.length) return { ok: false, msg: 'Give some words to look for.' };
        const hits = [];
        for (const l of c.libs) for (const e of l.entries) {
            const nm = e.name.toLowerCase(); let score = 0; for (const w of words) if (nm.includes(w)) score += 6;
            let snippet = '';
            if (e.text) {
                if (!e.body) { e.body = null; }
                const need = score > 0 || words.length; /* always look inside text files */
                if (need) { const t = content(e), lc = t.toLowerCase(); let inside = 0, first = -1; for (const w of words) { const i = lc.indexOf(w); if (i >= 0) { inside++; if (first < 0 || i < first) first = i; score += Math.min(8, 2 + (lc.split(w).length - 1) * 0.2); } }
                    if (inside === words.length) score += 10; if (inside && first >= 0) snippet = t.slice(Math.max(0, first - 60), first + MAX_SNIP).replace(/\s+/g, ' ').trim(); }
            }
            if (score > 0) hits.push({ lib: l.id, file: e.name, size: e.size, score: Math.round(score * 10) / 10, snippet });
        }
        hits.sort((a, b) => b.score - a.score);
        return { ok: true, query, results: hits.slice(0, Math.max(1, Math.min(+max || 8, 20))), total: hits.length };
    }
    function read(lib, file, max) {
        const c = get(), l = c.libs.find(x => x.id === lib); if (!l) return { ok: false, msg: 'There is no library called ' + lib + '.' };
        const e = l.entries.find(x => x.name === file); if (!e) return { ok: false, msg: 'There is no file ' + file + ' in ' + lib + '.' };
        if (!e.text) return { ok: false, msg: file + ' is a binary or very large file (' + e.size + ' bytes); only its name and size are available.' };
        const t = content(e), n = Math.max(500, Math.min(+max || 6000, 16000)); return { ok: true, lib, file, size: e.size, text: t.slice(0, n), truncated: t.length > n };
    }
    function list(lib, prefix, max) {
        const c = get(), l = c.libs.find(x => x.id === lib); if (!l) return { ok: false, msg: 'There is no library called ' + lib + '.' };
        const p = String(prefix || '').toLowerCase(), r = l.entries.filter(e => e.name.toLowerCase().startsWith(p)).slice(0, Math.max(1, Math.min(+max || 60, 200)));
        return { ok: true, lib, files: r.map(e => ({ file: e.name, size: e.size, text: e.text })), total: l.entries.filter(e => e.name.toLowerCase().startsWith(p)).length };
    }
    return { status, refresh, search, read, list, readZip };
};
