// Identity panel wiring + capability-map source checks (offline, no browser).
// node ds/tests/test_identity_editor.js
const fs = require('fs'), path = require('path');
const E = path.join(__dirname, '../editor');
let pass = 0, fail = 0;
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
function t(name, fn) { try { fn(); pass++; console.log('PASS ' + name); } catch (e) { fail++; console.log('FAIL ' + name + ': ' + e.message); } }
const read = f => fs.readFileSync(path.join(E, f), 'utf8');
const panel = read('editor_identity.js'), main = read('editor.js'), html = read('editor.html'), build = read('build_editor.py');

t('the Identity panel is syntactically valid JavaScript', () => { new Function(panel); });
t('the panel is driven by the capability map, not its own ranges', () => {
    ['NRCaps.list', 'NRCaps.groups', 'NRCaps.set', 'NRCaps.remix', 'NRCaps.remixLevel', 'NRCaps.brief'].forEach(f => ok(panel.includes(f), f));
    ok(!/domain\s*:\s*\{\s*min/.test(panel), 'no hand-written domain');
});
t('the tab is registered everywhere the editor looks', () => {
    ok(/data-tab="identity"/.test(html), 'button');
    ok(/'identity'/.test(main) && /identity: '🪪 Identity'/.test(main), 'nav label + group');
    ok(/identity: identityTab/.test(main), 'TABS map');
    ok(/'identity'/.test(main.split('NR_TABS_OK')[1].split('\n')[0]), 'NR_TABS_OK');
});
t('the bundler includes the panel', () => { ok(build.includes('editor_identity.js'), 'build_editor.py'); });
t('the panel offers both remixes and states the guarantee', () => {
    ok(/Remix identity/.test(panel) && /Remix level/.test(panel), 'buttons');
    ok(/proves the goal still reachable/.test(panel), 'capacity-check wording');
});
t('the bundler builds from this checkout, not one hard-coded machine', () => {
    ok(!build.includes('/home/claude'), 'no hard-coded author path');
    ok(/NR_KIT_DIR|os\.path\.dirname\(os\.path\.abspath/.test(build), 'resolves its own root');
    ok(build.includes('_EmptyDB'), 'tolerates a missing catalog database');
});
console.log(`identity editor tests ${pass} pass ${fail} fail`);
process.exitCode = fail ? 1 : 0;
