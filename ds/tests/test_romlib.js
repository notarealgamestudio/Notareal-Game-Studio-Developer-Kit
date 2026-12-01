/* ROM library access: zip reader, search, read, list, the Joy tools through a bridge, and refusal without the desktop program. Run from ds/tools. */
const fs = require('fs'), os = require('os'), path = require('path'), zlib = require('zlib');
let bad = 0; const ck = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) bad++; };
const crc = b => { let c, t = crc.t || (crc.t = Array.from({ length: 256 }, (_, n) => { c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; })); let r = 0xFFFFFFFF; for (const x of b) r = t[(r ^ x) & 255] ^ (r >>> 8); return (r ^ 0xFFFFFFFF) >>> 0; };
function makeZip(files) {
    const parts = [], cd = []; let off = 0;
    for (const [name, data, deflate] of files) {
        const raw = Buffer.from(data), body = deflate ? zlib.deflateRawSync(raw) : raw, nm = Buffer.from(name), h = Buffer.alloc(30);
        h.writeUInt32LE(0x04034b50, 0); h.writeUInt16LE(20, 4); h.writeUInt16LE(deflate ? 8 : 0, 8); h.writeUInt32LE(crc(raw), 14); h.writeUInt32LE(body.length, 18); h.writeUInt32LE(raw.length, 22); h.writeUInt16LE(nm.length, 26);
        parts.push(h, nm, body);
        const c = Buffer.alloc(46); c.writeUInt32LE(0x02014b50, 0); c.writeUInt16LE(20, 4); c.writeUInt16LE(20, 6); c.writeUInt16LE(deflate ? 8 : 0, 10); c.writeUInt32LE(crc(raw), 16); c.writeUInt32LE(body.length, 20); c.writeUInt32LE(raw.length, 24); c.writeUInt16LE(nm.length, 28); c.writeUInt32LE(off, 42);
        cd.push(c, nm); off += 30 + nm.length + body.length;
    }
    const cdb = Buffer.concat(cd), e = Buffer.alloc(22); e.writeUInt32LE(0x06054b50, 0); e.writeUInt16LE(files.length, 8); e.writeUInt16LE(files.length, 10); e.writeUInt32LE(cdb.length, 12); e.writeUInt32LE(off, 16);
    return Buffer.concat([...parts, cdb, e]);
}
(async () => {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nrlib-')); fs.mkdirSync(path.join(dir, 'library', 'rom_libraries'), { recursive: true });
    fs.writeFileSync(path.join(dir, 'library', 'rom_libraries', 'Test_Lib.zip'), makeZip([['02_roms/kart/main.c', 'void drift(void) { /* mode 7 hdma kart drift physics */ }\n'.repeat(5), true], ['02_roms/kart/README.md', 'Kart notes: waypoints and surface map', false], ['02_roms/kart/game.sfc', Buffer.from([0, 1, 2, 3, 4])], ['docs/HISTORY.md', 'unrelated history of the dialogue box', true]]));
    const RL = require('../launcher/romlib.js')(dir, [], () => {}), st = RL.status();
    ck(st.libraries.length === 1 && st.libraries[0].id === 'Test_Lib' && st.libraries[0].files === 4 && st.libraries[0].textFiles === 3, 'the zip is found and its files counted without extracting');
    const s = RL.search('mode 7 hdma drift');
    ck(s.ok && s.results[0].file === '02_roms/kart/main.c' && /hdma/i.test(s.results[0].snippet), 'search finds words inside a compressed source file');
    ck(RL.search('game.sfc').results.some(r => r.file.endsWith('game.sfc')), 'search finds a binary file by name');
    ck(RL.read('Test_Lib', '02_roms/kart/README.md').text.startsWith('Kart notes'), 'a stored text file reads back');
    ck(!RL.read('Test_Lib', '02_roms/kart/game.sfc').ok, 'a binary file is refused for reading');
    ck(RL.list('Test_Lib', '02_roms/kart/').total === 3, 'listing by folder prefix works');
    ck(!RL.search('').ok && !RL.read('Nope', 'x').ok, 'empty search and unknown library are refused plainly');
    const T = require('../kit/nrtools.js'), R = require('../kit/nrromlib.js');
    const noBridge = await T.run('romlib_search', { query: 'kart' }, { P: () => null, hooks: {} });
    ck(!noBridge.ok && /desktop/i.test(noBridge.msg), 'without the desktop program the tool says so');
    R.setBridge(async (p, b) => p === '/api/romlib/search' ? RL.search(b.query, b.max) : p === '/api/romlib/read' ? RL.read(b.lib, b.file, b.max) : p === '/api/romlib/list' ? RL.list(b.lib, b.prefix, b.max) : RL.status());
    const j = await T.run('romlib_search', { query: 'waypoints surface' }, { P: () => null, hooks: {} });
    ck(j.ok && /README/.test(j.msg), 'Joy tool searches through the bridge');
    const j2 = await T.run('romlib_read', { library: 'Test_Lib', file: '02_roms/kart/main.c', max: 600 }, { P: () => null, hooks: {} });
    ck(j2.ok && /drift/.test(j2.msg), 'Joy tool reads a file through the bridge');
    ck((await T.run('romlib_status', {}, { P: () => null, hooks: {} })).ok, 'Joy tool reports the libraries');
    fs.rmSync(dir, { recursive: true, force: true }); process.exit(bad ? 1 : 0);
})();
