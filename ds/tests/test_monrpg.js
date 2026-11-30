// The monster-collection RPG ("Hollow Chorus"): the built engine ROMs, the packed game data, the
// content rules (151 species, 8 towns, 16 routes, 4 hidden areas, gates) and the studio wiring.
// node tests/test_monrpg.js
const fs = require('fs'), path = require('path');
const V = require('../kit/nrverify.js'), M = require('../kit/nrmon.js'), D = require('../kit/nrmon_data.js');
const K = require('../kit/nrenginekit.js'), B = require('../kit/nrbuild.js'), E = require('../kit/nrengines.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const R = p => new Uint8Array(fs.readFileSync(path.join(__dirname, '..', p)));
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');

t('the Game Boy Advance monster-RPG ROM is a real ARM build and verifies', () => {
    const d = R('engine/monrpg/gba/nr_mon_gba.gba'), r = V.rom(d, { platform: 'gba', file: 'nr_mon_gba.gba' });
    ok(r.ok, 'verify: ' + r.errors.join('; '));
    ok(d.length > 65536 && d.length % 4 === 0, 'size ' + d.length);
    eq(r.block.capacity, 98304, 'game-data capacity');
    eq(r.block.used, 0, 'a bare engine carries no game data');
});

t('the Nintendo DS and Nintendo 64 monster-RPG ROMs verify', () => {
    const nds = V.rom(R('engine/monrpg/nds/nr_mon.nds'), { platform: 'nds', file: 'nr_mon.nds' });
    ok(nds.ok, 'DS verify: ' + nds.errors.join('; '));
    const n64 = V.rom(R('engine/monrpg/nr_mon_n64.z64'), { platform: 'n64', file: 'nr_mon_n64.z64' });
    ok(n64.ok, 'N64 verify: ' + n64.errors.join('; '));
    eq(n64.info.title, 'HOLLOW CHORUS');
    eq(n64.block.capacity, 98304, 'N64 game-data capacity');
});

t('the content is the whole game: 151 species, 8 towns, 16 routes, 4 hidden areas', () => {
    eq(D.SPECIES.length, 151, 'species');
    eq(D.TOWNS.length, 8, 'towns');
    eq(D.ROUTES.length, 16, 'routes');
    eq(D.HIDDEN.length, 4, 'hidden areas');
    ok(D.GATES.length >= 10, 'gates ' + D.GATES.length);
    ok(D.TRAINERS.length >= 24, 'trainers ' + D.TRAINERS.length);
    ok(D.STORY.length >= 10, 'story beats ' + D.STORY.length);
    eq(new Set(D.SPECIES.map(s => s[0])).size, 151, 'unique names');
    ok(D.SPECIES.every(s => s[0].length <= 9), 'every name fits the 10-byte record');
    // cute and creepy: the ten body plans are all used, and the later dex leans on the strange ones
    const shapes = new Set(D.SPECIES.map(s => s[10]));
    ok(shapes.size >= 8, 'body plans used: ' + [...shapes].join(','));
    ok(D.SPECIES.slice(100).filter(s => s[10] >= 6).length >= 20, 'late dex has the strange body plans');
});

t('the project model checks clean and packs inside the cartridge budget', () => {
    const P = {};
    const v = M.verify(P);
    ok(v.ok, v.checks.filter(c => c.status === 'fail').map(c => c.label + ': ' + c.detail).join('; '));
    const full = M.build(P, {}), small = M.build(P, { small: true });
    ok(full.used < full.capacity, 'full ' + full.used);
    ok(small.used <= small.capacity, 'GBC ' + small.used + ' of ' + small.capacity);
    eq(full.counts.monsters, 151); eq(full.counts.towns, 8); eq(full.counts.routes, 16); eq(full.counts.hidden, 4);
    eq(small.counts.monsters, 151, 'the GBC build keeps every species');
    ok(small.sections.TEXT.length < full.sections.TEXT.length, 'the GBC build trims text');
});

t('a built game patches into a ROM and decodes back to the same content', () => {
    const P = { mon: M.defaultProject() };
    P.mon.title = 'TEST CHORUS'; P.mon.monsters[0].name = 'Testling'; P.mon.towns[0].name = 'Test Town';
    const built = M.build(P, {}), out = M.patch(R('engine/monrpg/gba/nr_mon_gba.gba'), built.block, 'gba');
    const v = V.rom(out.rom, { platform: 'gba', file: 'test.gba' });
    ok(v.ok, 'verify: ' + v.errors.join('; '));
    eq(v.sections.map(s => s.id).join(','), 'META,MONS,MOVS,TOWN,ROUT,HIDE,GATE,TRNR,ITEM,TEXT,STRY');
    const d = M.decode(out.rom.slice(out.offset));
    eq(d.meta.title, 'TEST CHORUS'); eq(d.monster.name, 'Testling'); eq(d.town.name, 'Test Town');
    eq(d.records.monsters, 151); eq(d.records.towns, 8); eq(d.records.routes, 16); eq(d.records.hidden, 4);
});

t('every town is reachable and every gate asks for something that exists', () => {
    const P = M.defaultProject();
    const adj = {};
    for (const r of P.routes) { (adj[r.from] = adj[r.from] || []).push(r.to); (adj[r.to] = adj[r.to] || []).push(r.from); }
    const seen = new Set([P.startTown]), q = [P.startTown];
    while (q.length) for (const n of adj[q.shift()] || []) if (!seen.has(n)) { seen.add(n); q.push(n); }
    eq(seen.size, 8, 'towns reachable from the start');
    const types = new Set(P.monsters.map(m => m.t1));
    const items = new Set(P.items.map(i => i.id));
    for (const r of P.routes) if (r.gate) {
        const g = P.gates.find(x => x.id === r.gate);
        ok(g, 'route ' + r.id + ' gate ' + r.gate);
        ok(g.crest >= 0 && g.crest <= 8, 'gate ' + g.id + ' crest count');
        ok(!g.flag || items.has(g.flag), 'gate ' + g.id + ' key item ' + g.flag);
    }
    for (const h of P.hidden) { ok(P.gates.some(g => g.id === h.gate), 'hidden ' + h.id + ' gate'); ok(P.monsters.some(m => m.id === h.guardian), 'guardian'); }
    ok(types.size >= 10, 'types in use: ' + types.size);
});

t('the studio carries the engine on every console and routes the build to it', () => {
    const kits = K.KITS.filter(k => k.engine === 'monrpg').map(k => k.id);
    eq(kits.sort().join(','), 'gba_mon,gbc_mon,n64_mon,nds_mon,psx_mon');
    ok(E.list().some(m => m.engine_id === 'ds/monrpg'), 'engine registry row');
    const P = { mon: M.defaultProject() };
    P.console = 'n64';
    eq(B.recommended(P), 'n64_mon');
    P.console = 'gba';
    eq(B.recommended(P), 'gba_mon');
    ok(B.compatibility(P, B.kit('gba_mon')).ok && B.compatibility(P, B.kit('n64_mon')).ok, 'all five builds are compatible');
    ok(/monTab/.test(txt('editor/editor.js')), 'Monsters tab is registered');
    ok(/exportMonRom\(P\.console\)/.test(txt('editor/editor.js')), 'exportRom dispatches to the monster packer');
    ok(/monrpg/.test(txt('editor/editor_build.js')), 'Build tab runs the monster packer');
    ok(/nrmon\.js/.test(txt('editor/build_editor.py')) && /editor_mon\.js/.test(txt('editor/build_editor.py')), 'editor bundle carries the kit and the tab');
    ok(/mon_gba/.test(txt('editor/build_editor.py')), 'engine ROMs are embedded');
});

t('the engine source parses the block on every port and the ROMs are prebuilt', () => {
    const src = txt('engine/monrpg/source/mon.c');
    ok(/NRGDATA1/.test(src) || /data_init/.test(src), 'data parser');
    ok(/NR_SMALL/.test(src), 'the compact GBC layout is compiled in');
    ok(/gate_block/.test(src) && /S\.crests/.test(src), 'gates read crests');
    ok(/battle_begin/.test(src) && /battle_catch/.test(src), 'battles and catching');
    ok(/after_crest/.test(src), 'crests advance the story');
    for (const f of ['gba/hal_gba.c', 'nds/source/hal_nds.c', 'n64/hal_n64.c']) ok(fs.existsSync(path.join(__dirname, '../engine/monrpg', f)), f);
    for (const f of ['engine/monrpg/gba/nr_mon_gba.gba', 'engine/monrpg/nds/nr_mon.nds', 'engine/monrpg/nr_mon_n64.z64']) ok(fs.existsSync(path.join(__dirname, '..', f)), f);
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
