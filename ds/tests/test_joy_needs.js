/* Joy's capability / needs checklist (kit/nrcapabilities.js).
 * Every kind of assistant work says what it needs — the desktop program, the local AI, web research switched on, or a
 * permission level that asks the user first — so Joy can name what is missing instead of just failing. The joy_needs
 * tool and the Research Lab card read the same rows. */
require('../kit/nrfixes.js'); require('../kit/nrmatrix.js'); require('../kit/nrconsole.js'); require('../kit/nrcreativetools.js'); require('../kit/nrkitai.js');
const T = require('../kit/nrtools.js'), W = require('../kit/nrweb.js'), Dev = require('../kit/nrdevtools.js'), C = require('../kit/nrcapabilities.js');
let pass = 0, fail = 0; const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL', m)); };
Dev.register();
const ids = T.list().map(t => t.id);
const KNOWN = ['desktop', 'model', 'web'], ORDER = ['read', 'workspace', 'network', 'command', 'destructive', 'release'];

/* 1. the data itself */
ok(C.JOY.length >= 10, 'the checklist covers every kind of work (' + C.JOY.length + ' rows)');
ok(C.JOY.every(r => r.id && r.label && r.what && Array.isArray(r.tools) && r.tools.length), 'each row has an id, a label, plain words and the tools it uses');
ok(new Set(C.JOY.map(r => r.id)).size === C.JOY.length, 'no two rows share an id');
ok(C.JOY.every(r => (r.needs || []).every(n => KNOWN.includes(n))), 'each row only asks for a need the checklist knows');
ok(KNOWN.every(k => C.JOY_NEEDS[k] && C.JOY_NEEDS[k].label && C.JOY_NEEDS[k].why && C.JOY_NEEDS[k].fix), 'every need says what it is, why it matters and how to get it');
const missingTools = C.JOY.flatMap(r => r.tools).filter(id => !ids.includes(id));
ok(missingTools.length === 0, 'every tool a row names is really in the assistant registry: missing ' + missingTools.join(', '));

/* 2. the four requirements the owner asked for are covered by real rows */
ok(C.JOY.some(r => (r.needs || []).includes('desktop')), 'the desktop program is a stated need');
ok(C.JOY.some(r => (r.needs || []).includes('model')), 'the local AI is a stated need');
ok(C.JOY.some(r => (r.needs || []).includes('web')), 'web research is a stated need');
const rowOf = (res, id) => res.rows.find(r => r.id === id);
const full = C.joyNeeds({ desktop: true, model: true, web: true });
ok(full.ok === true && full.blocked.length === 0, 'nothing is missing when everything is there');
ok(full.rows.every(r => r.ready), 'every kind of work is ready with the desktop, the AI and web research');
ok(full.rows.every(r => !r.permission || ORDER.includes(r.permission)), 'every permission level is one the tool registry uses');

/* 3. a browser tab, keyword mode, web off: in-page work is ready and the rest says why */
const bare = C.joyNeeds({ desktop: false, model: false, web: false });
ok(rowOf(bare, 'game').ready, 'editing the open game needs nothing extra (it happens in the page)');
ok(rowOf(bare, 'fix').ready, 'looking up a known fix needs nothing extra');
ok(rowOf(bare, 'romcheck').ready, 'checking a ROM from its own bytes needs no emulator or program');
ok(!rowOf(bare, 'web').ready && rowOf(bare, 'web').blocked.map(b => b.key).includes('desktop'), 'web research names the desktop program when there is none');
ok(rowOf(bare, 'web').blocked.map(b => b.key).join() === 'desktop,web', 'web research also names its switch');
ok(!rowOf(bare, 'files').ready && rowOf(bare, 'files').blocked.map(b => b.key).join() === 'desktop', 'file work names the desktop program and nothing else');
ok(rowOf(bare, 'plan').ready, 'planning is not blocked without the AI');
ok(rowOf(bare, 'plan').degraded.length === 1 && rowOf(bare, 'plan').degraded[0].key === 'model', 'planning says the AI is what would improve it');
ok(/Install the AI/.test(rowOf(bare, 'plan').degraded[0].fix), 'the missing AI has a plain-words fix');
ok(!rowOf(bare, 'player').ready && rowOf(bare, 'player').blocked[0].key === 'desktop', 'the studio player names the desktop program');
ok(!rowOf(bare, 'export').ready === false, 'export is still offered in a browser tab (it is a download)');
ok(rowOf(bare, 'export').permission === 'release' && /approval/.test(rowOf(bare, 'export').asks || ''), 'export is release level and asks for approval first');
ok(rowOf(bare, 'remove').permission === 'destructive', 'deleting files is destructive level');
ok(bare.rows.some(r => r.permission === 'network'), 'web research carries the network permission level');

/* 4. the desktop without the web switch: only the switch is missing */
const desk = C.joyNeeds({ desktop: true, model: false, web: false });
ok(rowOf(desk, 'web').blocked.map(b => b.key).join() === 'web', 'with the desktop program the only missing thing for research is the switch');
ok(desk.rows.filter(r => r.blocked.some(b => b.key === 'desktop')).length === 0, 'nothing still claims the desktop is missing');
ok(rowOf(desk, 'files').ready && rowOf(desk, 'romlib').ready, 'file work and the ROM libraries are ready in the desktop program');
ok(rowOf(desk, 'romlib').also && /library/.test(rowOf(desk, 'romlib').also), 'the ROM libraries say the zips must be there too');

/* 5. unchecked is not the same as present */
const unknowns = C.joyNeeds({});
ok(unknowns.env.desktop !== true && unknowns.env.web !== true, 'an unchecked environment is not claimed as ready');
ok(/not checked here/.test(C.joyNeedsText({})), 'the report says when a need was not checked instead of guessing');

/* 6. the plain-words report Joy reads out */
const text = C.joyNeedsText({ desktop: false, model: false, web: false });
ok(/Joy on this machine/.test(text), 'the report starts with what Joy has');
ok(/MISSING .*Look things up online/.test(text), 'the report marks the blocked work');
ok(/needs the desktop program/.test(text) && /To get it:/.test(text), 'each block names the need and how to get it');
ok(!/READY .*Look things up online/.test(text), 'blocked work is never reported as ready');
ok((text.match(/READY /g) || []).length === bare.ready.length, 'every ready row appears once, and no blocked row does');
ok(/0 are missing something/.test(C.joyNeedsText({ desktop: true, model: true, web: true })), 'the report counts what is missing');
ok(/It asks for your approval/.test(C.joyNeedsText({ desktop: true, model: true, web: true })), 'the report says which work asks first');

/* 7. the tool, the card and the capability index */
(async () => {
    ok(T.has('joy_needs'), 'Joy has a joy_needs tool');
    const r = await T.run('joy_needs', {}, { P: () => null, hooks: {} });
    ok(r.ok && /kinds of work are ready/.test(r.msg), 'joy_needs answers with the checklist');
    ok(r.data && r.data.rows.length === C.JOY.length, 'joy_needs returns every row');
    const forced = await T.run('joy_needs', { desktop: true, model: true, web: true }, { P: () => null, hooks: {} });
    ok(forced.data.ready.length === C.JOY.length && forced.data.blocked.length === 0, 'joy_needs takes the environment it is given');
    const a = C.audit();
    ok(a.rows.some(x => x.id === 'joyneeds' && x.ui && x.ai), 'the checklist has a screen (Research Lab card) and a tool');
    ok(a.uiMissing.length === 0 && a.aiMissing.length === 0, 'the capability index is still complete: ' + a.uiMissing.concat(a.aiMissing).join(', '));
    ok(C.orphanTools().length === 0, 'no orphan tools: ' + C.orphanTools().join(', '));
    /* both directions: anything that goes online, releases or destroys must be on the checklist */
    const risky = T.list().filter(t => ['network', 'release', 'destructive'].includes(t.permission)).map(t => t.id);
    const listed = new Set(C.JOY.flatMap(x => x.tools));
    const unlisted = risky.filter(id => !listed.has(id));
    ok(risky.length >= 4, 'the registry really has network/release/destructive tools (' + risky.length + ')');
    ok(unlisted.length === 0, 'every tool that goes online, releases or destroys is on the checklist: missing ' + unlisted.join(', '));

    /* 8. a refused tool gets the line for ITS work, and Joy is told to ask for it */
    const missWeb = C.joyMissingText('web_search', { desktop: false, model: false, web: false });
    ok(/needs the desktop program/.test(missWeb) && /web research switched on/.test(missWeb), 'a refused web tool names the program and the switch');
    ok(/To get it:/.test(missWeb), 'the failed-tool line says how to get it');
    ok(/is ready here/.test(C.joyMissingText('project_set', { desktop: true, model: true, web: true })), 'a tool that is ready is reported ready, not blamed on a missing need');
    ok(/not a missing program, switch, AI or permission/.test(C.joyMissingText('project_set', { desktop: true, model: true, web: true })), 'a ready tool says the refusal was the arguments or the game');
    ok(/asks for .*approval/.test(C.joyMissingText('export_rom', { desktop: true, model: true, web: true })), 'a release tool says it asks for approval');
    ok(/not on the checklist/.test(C.joyMissingText('no_such_tool', { desktop: false, model: false, web: false })), 'a tool outside the checklist says so and still names what is missing');
    const targeted = await T.run('joy_needs', { tool: 'web_read' }, {});
    ok(targeted.ok && /needs the desktop program/.test(targeted.msg) && !/READY /.test(targeted.msg), 'joy_needs with a tool returns just that one line');
    ok(T.GUIDE && /joy_needs/.test(T.GUIDE) && /desktop program/.test(T.GUIDE) && /web research/.test(T.GUIDE) && /permission/.test(T.GUIDE), 'Joy\'s guide tells it to call joy_needs and name the missing program, switch, AI or permission');
    ok(/refusal was the arguments or the game/.test(T.GUIDE), 'Joy\'s guide says what to do when joy_needs reports the work ready');
    const dockSrc = require('fs').readFileSync(require('path').join(__dirname, '..', 'editor', 'editor_aidock.js'), 'utf8');
    ok(/NRTools\.has\('joy_needs'\)/.test(dockSrc) && /NRTools\.run\('joy_needs'/.test(dockSrc), 'the dock turns a failed step into the same joy_needs line');
    ok(/const failed = r\.steps\.filter\(s => !s\.ok\)/.test(dockSrc), 'the dock looks at the failed steps, not the whole run');
    console.log(`\njoy needs checklist ${pass} pass ${fail} fail`);
    process.exit(fail ? 1 : 0);
})();
