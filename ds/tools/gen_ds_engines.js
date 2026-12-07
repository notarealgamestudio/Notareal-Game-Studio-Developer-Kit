/* gen_ds_engines.js - prints the DS-engine table in ds/docs/ENGINE_INVENTORY.md straight from the packers.
 *
 * kit/nrdsgames.js knows each engine's ROM id, the studio game (`kind`) it plays, the template that opens it, the
 * section name, its size and how many fields the studio can edit. editor/build_editor.py knows which .nds file is
 * bundled. Nothing in the table is typed by hand, so a packer change shows up as a doc/test failure instead of a
 * stale paragraph:
 *
 *   node ds/tools/gen_ds_engines.js            print the table
 *   node ds/tools/gen_ds_engines.js --write    rewrite the block between the markers in the doc
 *
 * ds/tests/test_docs.js regenerates the table and fails when the doc disagrees.
 */
const fs = require('fs'), path = require('path');
const D = require('../kit/nrdsgames.js');
const root = path.join(__dirname, '..');
const BEGIN = '<!-- BEGIN ds-engines', END = '<!-- END ds-engines -->';

/* dsg = {k: gzip.compress(open(f'{K}/engine/{d}/{n}.nds','rb').read(),9) for k, d, n in [('ds_kart','kart','nr_kart'), ...]} */
const py = fs.readFileSync(path.join(root, 'editor/build_editor.py'), 'utf8');
const mapLine = (py.match(/^dsg = .*$/m) || [''])[0];
const roms = {};
for (const m of mapLine.matchAll(/\('([a-z0-9_]+)'\s*,\s*'([^']+)'\s*,\s*'([^']+)'\)/g)) roms[m[1]] = 'engine/' + m[2] + '/' + m[3] + '.nds';

const rows = () => D.IDS.map(id => {
    const g = D.GAMES[id], file = roms[g.rom] || '(not bundled by build_editor.py)';
    const abs = path.join(root, file), bytes = fs.existsSync(abs) ? fs.statSync(abs).size : 0;
    return { id, game: g.name, file, kb: Math.round(bytes / 1024), kind: g.kind || '?', template: g.template || '', section: g.section, size: g.size, fields: g.fields.length, bundled: !!roms[g.rom] };
});

const table = () => {
    const head = ['| DS game | ROM the studio patches | Studio game (`kind`) | Template that opens it on DS | Section | Editable fields | Section bytes |', '|---|---|---|---|---|---|---|'];
    return head.concat(rows().map(r => `| ${r.game} | \`${r.file}\` (${r.kb} KB) | \`${r.kind}\` | ${r.template ? '`' + r.template + '`' : '—'} | \`${r.section}\` | ${r.fields} | ${r.size} |`)).join('\n');
};

module.exports = { rows, table, roms, BEGIN, END };

if (require.main === module) {
    if (process.argv.includes('--write')) {
        const file = path.join(root, 'docs/ENGINE_INVENTORY.md'), text = fs.readFileSync(file, 'utf8');
        const a = text.indexOf(BEGIN), b = text.indexOf(END);
        if (a < 0 || b < 0) { console.error('The ds-engines markers are missing from ' + file); process.exit(1); }
        fs.writeFileSync(file, text.slice(0, a) + BEGIN + ' (generated: node ds/tools/gen_ds_engines.js) -->\n' + table() + '\n' + text.slice(b));
        console.log('rewrote the ds-engines block (' + D.IDS.length + ' engines)');
    } else console.log(table());
}
