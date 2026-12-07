/* Docs and capabilities must agree with the code they describe.
 * node ds/tests/test_docs.js
 *
 * This exists because ds/kit/nrfit.js refused rail shooter and baseball on DS for months after both ROMs existed and
 * exported, and because docs/ENGINE_INVENTORY.md and docs/ROM_STATUS.md kept calling those engines starterless. Each
 * check below goes red when a claim drifts from the implementation:
 *
 *   1. the DS-engine table in ENGINE_INVENTORY.md is regenerated from the packers (kit/nrdsgames.js + build_editor.py)
 *   2. every engine row in that doc carries the status kit/nrenginekit.js reports for it
 *   3. a game type or engine that really exports a DS ROM is not described as refused / starterless / PC-only
 *   4. the DS template counts in ROM_STATUS.md are the ones the templates actually produce
 */
const fs = require('fs'), path = require('path');
const Tpl = require('../kit/nrtemplates.js'), Fit = require('../kit/nrfit.js'), Pack = require('../kit/nrdsgames.js'), Kit = require('../kit/nrenginekit.js');
const Gen = require('../tools/gen_ds_engines.js');

let pass = 0, fail = 0;
const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL ' + m)); };
const doc = f => fs.readFileSync(path.join(__dirname, '../docs/' + f), 'utf8');
const base = () => JSON.parse(fs.readFileSync(path.join(__dirname, '../examples/lakewood_run.json'), 'utf8'));

/* what does this studio game type really export on DS? the same routing the editor uses */
const dsGame = id => {
    try { const r = Tpl.apply(id, base(), { console: 'ds', title: 'T' }); return (r.project && r.project.dsgame && r.project.dsgame.game) || null; }
    catch (e) { return null; }
};
/* phrases that assert "this game type cannot come out of the studio on DS" */
const STALE = /no studio (data )?exporter|no exporter|still refuses|refuses on DS|no starter or studio exporter|do(es)? not have this game|desktop window only/i;

const inv = doc('ENGINE_INVENTORY.md'), roms = doc('ROM_STATUS.md');
const packRows = Gen.rows();

/* 1. the table is generated, not typed ------------------------------------------------------------- */
const block = (inv.split(Gen.BEGIN)[1] || '').split(Gen.END)[0];
ok(!!block, 'ENGINE_INVENTORY.md carries the generated ds-engines block');
ok(block.replace(/^[^\n]*-->/, '').trim() === Gen.table().trim(),
    'the DS-engine table in ENGINE_INVENTORY.md is current (run: node ds/tools/gen_ds_engines.js --write)');

/* the packer names an engine by its ROM (ds_kart); the engine kit names it by inventory id (kart_combat). Join them on
 * the source folder, so neither file has to carry the other's naming. */
const invRowFor = r => Kit.inventory().rows.find(x => String(x.source || '').split(' ')[0] === path.dirname(r.file));
const ALIAS = {}; for (const r of packRows) { const row = invRowFor(r); if (row && row.id !== r.id) { ALIAS[r.id] = row.id; ALIAS[Pack.GAMES[r.id].rom] = row.id; } }

/* 2. every packed engine: bundled, named in the doc, and reachable from a template --------------- */
for (const r of packRows) {
    ok(r.bundled && r.kb > 0, r.id + ' is bundled by editor/build_editor.py (' + r.file + ')');
    ok(inv.includes(r.id), 'ENGINE_INVENTORY.md names ' + r.id);
    ok(inv.includes(r.file), 'ENGINE_INVENTORY.md carries the ROM path the studio patches for ' + r.id + ' (' + r.file + ')');
    const st = invRowFor(r);
    ok(st, r.id + ' has a row in kit/nrenginekit.js (' + r.file + ')');
    ok(st && /DS game settings tab/.test(st.studio || ''), r.id + ' is listed in kit/nrenginekit.js as exported from the DS game settings tab');
    ok(st && st.kind === 'rom-no-kit', r.id + ' is marked a built ROM without an Engine-kits starter (' + (st && st.kind) + ')');
    ok(!r.template || Fit.supports(r.template, 'ds'),
        r.id + ' is packed but the fit matrix says its game type (' + r.template + ') has no DS export');
    if (r.template) {
        ok(Fit.supports(r.template, 'ds'), r.template + ' opens ' + r.id + ' on DS, but the fit matrix refuses it');
        ok(!!dsGame(r.template), r.template + ' on DS does not reach ' + r.id);
    }
}

/* 3. the doc's engine rows carry the status the code reports -------------------------------------- */
const EXCEPTIONS = { cell: 1 };  /* shipped inside the god-sim ROM rather than as its own cartridge */
let checkedRows = 0;
for (const line of inv.split('\n')) {
    const cells = line.split('|').map(s => s.trim());
    if (cells.length < 4 || !/`[a-z0-9_]+`/.test(cells[1] || '') || !/^\*\*/.test(cells[2] || '')) continue;
    const id = cells[1].match(/`([a-z0-9_]+)`/g).pop().slice(1, -1), status = cells[2].replace(/\*/g, '').trim();
    const st = Kit.statusOf(id) || Kit.statusOf(ALIAS[id]);
    if (!st) { ok(false, 'ENGINE_INVENTORY.md has a row for ' + id + ' that kit/nrenginekit.js does not know'); continue; }
    checkedRows++;
    ok(EXCEPTIONS[id] || status.includes(Kit.STATUS_LABEL[st.kind]),
        id + ' is "' + status + '" in ENGINE_INVENTORY.md but "' + Kit.STATUS_LABEL[st.kind] + '" in kit/nrenginekit.js');
}
ok(checkedRows >= 10, 'the engine rows were actually parsed (' + checkedRows + ')');

/* 4. no claim that a game type with a DS exporter is unexportable --------------------------------- */
const byRom = Object.fromEntries(Pack.IDS.map(id => [Pack.GAMES[id].rom, Pack.GAMES[id]]));
const KNOWN = new Set([...Tpl.ids(), ...Pack.IDS, ...Object.keys(byRom), ...Kit.inventory().rows.map(r => r.id)]);
/* a name in the line really comes out of the studio on DS: either the packer behind it, or its template's routing */
const exportsOnDs = id => {
    if (Pack.GAMES[id] || byRom[id]) return true;
    return !!dsGame(id) && Fit.supports(id, 'ds');
};
for (const [file, text] of [['ENGINE_INVENTORY.md', inv], ['ROM_STATUS.md', roms]]) {
    text.split('\n').forEach((line, i) => {
        if (!STALE.test(line)) return;
        for (const id of line.match(/[a-z][a-z0-9_]{2,}/g) || []) {
            if (!KNOWN.has(id) || !exportsOnDs(id)) continue;
            ok(false, file + ':' + (i + 1) + ' calls ' + id + ' unexportable on DS, but it exports (' +
                (Pack.GAMES[id] ? Pack.GAMES[id].rom : byRom[id] ? id : dsGame(id)) + '): ' + line.trim().slice(0, 120));
        }
    });
}
/* the template notes in the picker are capability claims too */
for (const t of Tpl.all()) {
    if (!STALE.test((t.note || '') + ' ' + (t.about || ''))) continue;
    ok(!dsGame(t.id), 'the template note for ' + t.id + ' says it is PC-only or has no exporter, but it exports the DS game ' + dsGame(t.id));
}

/* 5. every exporter has a fit-matrix cell, and the ROM_STATUS counts are the real ones ------------ */
for (const id of Tpl.ids()) { const g = dsGame(id); if (g) ok(Fit.supports(id, 'ds'), id + ' exports ' + g + ' on DS but the fit matrix says DS is planned'); }
const ids = Tpl.ids(), exported = ids.filter(id => Fit.supports(id, 'ds')), refused = ids.length - exported.length;
const counts = roms.match(/(\d+) studio game types; (\d+) export a Nintendo DS ROM, (\d+) refuse/);
ok(!!counts, 'ROM_STATUS.md states the DS template counts in the form the test can recompute');
if (counts) {
    ok(+counts[1] === ids.length, 'ROM_STATUS.md says ' + counts[1] + ' studio game types, the templates number ' + ids.length);
    ok(+counts[2] === exported.length, 'ROM_STATUS.md says ' + counts[2] + ' export a DS ROM, ' + exported.length + ' do');
    ok(+counts[3] === refused, 'ROM_STATUS.md says ' + counts[3] + ' refuse, ' + refused + ' do');
}

console.log('docs: ' + pass + ' checks, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
