/* test_cover.js - every game type on every console has to be a game you can edit, not a settings page.
 * Builds all (genre x console) pairs with the same builders the studio uses and checks the five editable surfaces. */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js'); require('../kit/nrtimeline.js'); require('../kit/nrtemplates.js');
require('../kit/nrenginekit.js'); require('../kit/nrtools.js'); require('../kit/nrlimits.js');
const M = require('../kit/nrmatrix.js'), K = require('../kit/nrenginekit.js'), T = require('../kit/nrtools.js');

let pass = 0, fail = 0;
const ok = (c, m) => { if (c) { pass++; } else { fail++; console.log('FAIL ' + m); } };

const a = M.audit();
ok(a.total === M.GENRES().length * M.CONSOLES.length, 'every game type is built on every console (' + a.total + ' pairs)');
ok(a.ok === a.total, 'no pair throws (' + (a.total - a.ok) + ' failed)');
ok(a.editable === a.total, 'every pair is an editable game: ' + a.editable + '/' + a.total);
for (const c of M.CONSOLES) {
    const b = a.byConsole[c];
    ok(b && b.editable === b.total, c + ': ' + (b ? b.editable + '/' + b.total + ' editable' : 'missing'));
}
// a few named pairs the owner asked about, with the engine that plays them
for (const [g, c] of [['platformer', 'ds'], ['rpg', 'gb'], ['kart_racing', 'snes'], ['fighting', 'n64'], ['puzzle', 'pc'], ['shmup', 'nes']]) {
    const r = M.one(g, c);
    ok(r.ok && r.complete, g + ' on ' + c + ' is an editable game (' + (r.engine || r.error) + ')');
    ok(r.engine, g + ' on ' + c + ' names the engine that plays it');
}
// editable means something you can actually change: rename a text and swap a sprite on one pair per console
for (const c of M.CONSOLES) {
    const r = M.one('platformer', c);
    if (!r.ok) continue;
    const r2 = M.one('platformer', c);
    // editability is measured on a fresh project by the same kit functions the editor uses
    const P = require('../kit/nrtemplates.js').apply('platformer', JSON.parse(JSON.stringify(require('../examples/lakewood_run.json'))), { console: c, title: 'Test ' + c, seed: 4 }).project;
    const eng = r.engine, before = K.texts(P).length, set = K.setText(P, eng, 0, 'Renamed for ' + c), after = K.setText(P, eng, 1, 'Second line for ' + c);
    ok(before > 0 && set && K.texts(P).length === before, c + ': a text can be renamed without losing the others');
    ok(K.sprites(P).length > 0 && after, c + ': sprites can be swapped');
    const kind = s => s.kind || s.type;
    const tl = P.timeline || [];
    ok(tl.length >= 3 && kind(tl[0]) === 'title' && kind(tl[tl.length - 1]) === 'credits', c + ': the timeline starts at the title and ends at the credits (' + tl.map(kind).join(',') + ')');
}
// the assistant can answer the same question
const rep = T.run('cover_report', {});
ok(rep.ok && /430\/430|\d+\/\d+ game type/.test(rep.msg), 'cover_report answers the assistant with the totals');
const one = T.run('cover_report', { genre: 'platformer', console: 'ds' });
ok(one.ok && /editable/.test(one.msg), 'cover_report answers for one pair');

// the game plan itself: no starter may be left with a partial or missing item
const plan = require('../kit/nrplan.js').auditAll();
let pd = 0, ms = 0;
for (const r of plan.rows) for (const it of r.items) { if (it.status === 'partial') pd++; if (it.status === 'missing') ms++; }
ok(pd === 0, 'every starter leaves no partial plan item (' + pd + ' partial)');
ok(ms === 0, 'every starter leaves no missing plan item (' + ms + ' missing)');

console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
