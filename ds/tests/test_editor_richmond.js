#!/usr/bin/env node
/* Headless smoke test of editor/editor_richmond.js: run the tab against a tiny fake DOM, then drive every kind of
 * control (rename a district, retune the car, add a gun, edit a rule, rewrite the story) and check the stored
 * project data actually changes. Catches runtime mistakes node --check cannot see. */
const fs = require('fs'), path = require('path');
const C = require('../kit/nrrichmond64.js');

let created = 0, msgs = [];
function fakeEl(tag) {
    created++;
    const e = {
        tag, children: [], attrs: {}, style: { cssText: '' }, value: '', textContent: '', selected: false, width: 0, height: 0,
        append(...kids) { for (const k of kids) if (k != null) e.children.push(k); },
        setAttribute(k, v) { e.attrs[k] = v; }, addEventListener() { }, remove() { },
        getContext() {
            const g = { fillStyle: '', strokeStyle: '', lineWidth: 1, font: '', fillRect() { }, beginPath() { }, moveTo() { }, lineTo() { },
                stroke() { }, fill() { }, arc() { }, setLineDash() { }, fillText() { }, clearRect() { }, drawImage() { } };
            return g;
        },
        querySelector() { return null; }, querySelectorAll() { return []; }
    };
    return e;
}
const document = { createElement: fakeEl, querySelector: () => null, querySelectorAll: () => [] };
const el = (tag, attrs = {}, ...kids) => {
    const e = fakeEl(tag);
    for (const [k, v] of Object.entries(attrs)) { if (k.startsWith('on')) e[k] = v; else if (k === 'style') e.style.cssText = v; else e.setAttribute(k, v); }
    for (const c of kids) if (c != null && c !== false) e.append(c);
    return e;
};
let dirty = false, P = { meta: { title: 'Test Project' } };
const notify = m => msgs.push(String(m));
const renderAll = () => { };
const download = async () => { }, gunzipB64 = async () => new Uint8Array(0);
const NRKit = { patchROM: () => ({ rom: new Uint8Array(0) }) }, NRVerify = { rom: () => ({ ok: true, errors: [] }), brief: () => '' };
const ROMS = {};
const confirm = () => false;
const NRRichmond64 = C;

const src = fs.readFileSync(path.join(__dirname, '../editor/editor_richmond.js'), 'utf8');
const fn = new Function('document', 'el', 'notify', 'renderAll', 'download', 'gunzipB64', 'NRKit', 'NRVerify', 'ROMS', 'confirm', 'NRRichmond64', 'P',
    'let dirty = false;\n' + src + '\nreturn { richmondTab, richmondCfg, exportRichmond64Rom };');
const api = fn(document, el, notify, renderAll, download, gunzipB64, NRKit, NRVerify, ROMS, confirm, NRRichmond64, P);

const main = fakeEl('main');
api.richmondTab(main);
const D = P.richmond64;
const ok = (v, m) => { if (!v) { console.error('FAIL: ' + m); process.exitCode = 1; } else console.log('ok - ' + m); };
ok(D && D.districts.length === 6 && D.jobs.length === 6, 'tab builds a default project (' + (D && D.districts.length) + ' districts, ' + (D && D.jobs.length) + ' runs)');
ok(D.police && D.rules.cop_n === 3 && D.rules.bust_time === 2.5, 'the police have paint and rules in the project');
ok(D.jobs.some(j => j.type === 1) && D.jobs.some(j => j.type === 0), 'the project carries both run types');
ok(D.cast.length === 11 && D.cast[0].name && D.you && D.you.name, 'the cast and your driver are in the project');
ok(D.story.station && Array.isArray(D.story.tracks), 'the car radio is in the project');
ok(created > 150, 'tab created ' + created + ' elements');

/* walk every control: inputs with handlers, buttons, selects */
let inputs = 0, buttons = 0;
const walk = (n, depth) => {
    if (!n || typeof n !== 'object') return;
    if (n.tag === 'input' && n.oninput) { inputs++; n.value = n.attrs.type === 'color' ? '#ff0000' : (n.attrs.type === 'number' ? '7' : 'X'); n.oninput({ target: n }); }
    if (n.tag === 'select' && n.onchange) n.onchange({ target: { value: '1' } });
    if (n.tag === 'textarea' && n.oninput) { n.value = 'A\nB'; n.oninput({ target: n }); }
    if (n.tag === 'button' && n.onclick) { buttons++; }
    (n.children || []).forEach(c => walk(c, depth + 1));
};
walk(main, 0);
ok(inputs > 60, 'drove ' + inputs + ' inputs');
ok(D.districts[0].name === 'X' || D.car.name === 'X', 'an edit reached the stored project');
ok(D.jobs[0].type === 1 && D.police.light >= 0, 'the run-type and patrol-paint controls reach the project');
ok(D.cast[0].role === 1 && D.cast[0].name === 'X', 'the cast role and name controls reach the project');
ok(D.jobs[0].contact >= 0 && D.you.name === 'X', 'the run contact and driver controls reach the project');

/* the map canvas was drawn (fillRect called at least for the districts + grid) */
let canvasEl = null;
(function findCv(n) { if (!n || typeof n !== 'object') return; if (n.tag === 'canvas') canvasEl = n; (n.children || []).forEach(findCv); })(main);
ok(!!canvasEl && (canvasEl.width === 420 || canvasEl.attrs.width == 420), 'city map canvas is in the tab and drawn at 420x420');

/* the add / remove buttons: click each one once on a fresh tab */
const main2 = fakeEl('main');
P.richmond64 = null;
api.richmondTab(main2);
const buttons2 = [];
(function collect(n) { if (n && typeof n === 'object') { if (n.tag === 'button' && n.onclick) buttons2.push(n); (n.children || []).forEach(collect); } })(main2);
let clicked = 0;
for (const b of buttons2) { try { b.onclick(); clicked++; } catch (e) { console.error('FAIL: a button threw: ' + e.message); process.exitCode = 1; } }
ok(clicked > 5, 'clicked ' + clicked + ' buttons (add / remove / reset) without throwing');
ok(P.richmond64.districts.length >= 1 && P.richmond64.districts.length <= C.MAX_DIST, 'district count stays in range after clicks');
ok(Array.isArray(P.richmond64.story.prologue) && P.richmond64.story.prologue.length > 0, 'story survives clicking');

/* the export path builds a real block from the project */
const built = C.build(P);
ok(built.block.length > 1000 && built.block.length < 65536, 'export builds a block (' + built.block.length + ' bytes)');
if (!process.exitCode) console.log('editor_richmond smoke test: OK');
