/* test_shell.js - every game type on every console must open like a game: title, menu, story, ending, credits,
 * and those have to reach the ROM the engine builds. node ds/tests/test_shell.js */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js'); require('../kit/nrtimeline.js');
require('../kit/nrtemplates.js'); require('../kit/nrkit.js'); require('../kit/nrmini.js');
const fs = require('fs'), { PNG } = require(path.join(__dirname, '../tools/node_modules/pngjs'));
const M = require('../kit/nrmatrix.js'), T = require('../kit/nrtemplates.js'), K = require('../kit/nrkit.js'),
    Sh = require('../kit/nrshell.js'), base = () => JSON.parse(JSON.stringify(require('../examples/lakewood_run.json')));
const LIB = path.join(__dirname, '../library/'), file = r => fs.readFileSync(LIB + r.slice(4));
const assets = { img: r => { const p = PNG.sync.read(file(r)); return { w: p.width, h: p.height, data: p.data }; }, snd: r => K.toPCM8(K.parseWav(new Uint8Array(file(r)))) };

let pass = 0, fail = 0;
const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };

/* 1. every one of the 430 pairs gets the shell */
let pairs = 0, shelled = 0, firstBad = '';
for (const g of M.GENRES()) {
    for (const c of M.CONSOLES) {
        pairs++;
        try {
            const r = T.apply(typeof g === 'string' ? g : g.id, base(), { console: c, title: 'Shell Test', seed: 4 });
            const a = Sh.audit(r.project);
            if (a.ok) shelled++; else if (!firstBad) firstBad = (g.id || g) + '/' + c + ': ' + a.missing.join(', ');
        } catch (e) { if (!firstBad) firstBad = (g.id || g) + '/' + c + ' threw ' + e.message; }
    }
}
ok(pairs === M.GENRES().length * M.CONSOLES.length, 'the matrix is still ' + pairs + ' pairs');
ok(shelled === pairs, 'every pair has the shell: ' + shelled + '/' + pairs + (firstBad ? ' (first: ' + firstBad + ')' : ''));

/* 2. a shell is a start menu, not four loose fields */
const P = T.apply('platformer', base(), { console: 'ds', title: 'Shell Menu', seed: 4 }).project;
ok(P.menu.items.length >= 3, 'the start menu has at least three items');
ok(P.menu.items[0].action === 'play' && /start/i.test(P.menu.items[0].label), 'the first menu item is Start');
ok(!Sh.audit(P).missing.length, 'the shell audits clean');
ok(Sh.audit({}).ok === false, 'an empty project fails the audit (the check can fail)');

/* 3. the story is editable by path, the way the panel and the assistant do it */
Sh.set(P, 'story.intro', 'A courier wakes up on the wrong side of the lake.');
Sh.set(P, 'menu.items.2.label', 'Controls');
ok(P.story.intro.indexOf('courier') >= 0 && P.menu.items[2].label === 'Controls', 'shell fields are editable by dotted path');

/* 4. the DS platformer ROM carries the story as real cutscenes */
const res = K.buildDS(P, assets);
const txt = Buffer.from(res.block).toString('latin1');
ok(txt.indexOf('courier wakes up') >= 0, 'the intro text is in the DS data block (CUTS)');
ok(txt.indexOf('Thanks for playing') >= 0, 'the ending text is in the block too');

/* 5. the DS arcade scene router draws title, story and credits as screens */
const A = T.apply('open_world_3d', base(), { console: 'ds', title: 'Router Shell', seed: 4 }).project;
A.timeline = [
    require('../kit/nrtimeline.js').step('title', { title: 'Title screen', text: 'Router Shell' }),
    require('../kit/nrtimeline.js').step('cutscene', { title: 'Story', text: 'The tower lost its keeper.' }),
    require('../kit/nrtimeline.js').step('arcade', { title: 'The climb', mode: 'hoops' }),
    require('../kit/nrtimeline.js').step('credits', { title: 'Credits', text: A.credits })
];
const sr = K.buildDSScenes(A), sb = Buffer.from(sr.block), si = sb.indexOf('SCNS'), stxt = sb.toString('latin1');
const scnsAt = si > 0 ? new DataView(sb.buffer, sb.byteOffset, sb.byteLength).getUint32(si + 4, true) : 0;
ok(si > 0, 'the DS arcade block has a SCNS section');
ok(si > 0 && sb[scnsAt] === 4, 'it holds four scenes: title, story, game, credits (' + (scnsAt ? sb[scnsAt] : 'none') + ')');
ok(stxt.indexOf('tower lost its keeper') >= 0, 'the story card text is in the ROM');
ok(/Notareal Game Studio/.test(stxt), 'the credits card text is in the ROM');

console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
