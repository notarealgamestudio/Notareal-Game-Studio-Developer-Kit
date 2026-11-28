#!/usr/bin/env node
/* test_bag_emu.js - the DS inventory bag, driven in a real emulator.
 *
 *   node ds/tests/test_bag_emu.js                    # play the engine ROM, check the screenshots
 *   node ds/tests/test_bag_emu.js --rom game.nds     # a different build
 *   node ds/tests/test_bag_emu.js --out shots/       # where the screenshots land
 *   node ds/tests/test_bag_emu.js --require          # a skip is a failure (when evidence is mandatory)
 *   node ds/tests/test_bag_emu.js --replay shots/    # check a saved screenshot set, no emulator
 *
 * What it proves, from screenshots only (the reading is in ds/tests/lib/bagcheck.js):
 *   1. the bag starts closed
 *   2. START opens it, cursor on slot 1
 *   3. A uses slot 1: its count changes, the row below it does not
 *   4. DOWN moves the cursor to slot 2, and uses nothing on the way
 *   5. B closes it
 *   6. START reopens it with the cursor still on slot 2
 *
 * DeSmuME is driven through the kit's own batch harness (tools/dsrun.py): scripted key holds, one
 * screenshot per step. The harness cannot pause or step frame by frame, so this is one run and the
 * checks are made on the frames it saves. When the ROM or the emulator is missing it exits 0 with
 * SKIP and says how to fix it; --require turns that into exit 1. CI runs it on the ROM that
 * ds-engine-build compiles.
 */
'use strict';
const fs = require('fs');
const path = require('path');
const ROOT = path.join(__dirname, '..');
const ROM_DEFAULT = path.join(ROOT, 'engine', 'world3d', 'nr_world3d.nds');
const B = require('./lib/bagcheck.js');

const argv = process.argv.slice(2);
const flag = k => argv.includes('--' + k);
const opt = k => { const i = argv.indexOf('--' + k); return i < 0 ? undefined : (argv[i + 1] && !argv[i + 1].startsWith('--') ? argv[i + 1] : true); };
const AS_JSON = flag('json');

/* One batch run. Frame numbers are where each key hold starts; the screenshot is taken after the
 * engine has drawn the result. Slot 1 is Stimpak in both the engine's built-in table and the kit's
 * default inventory, and its use is the visible one (count 2 -> 1) whatever else a project packs. */
const SCRIPT = {
    frames: 620,
    keys: '330-333:START,385-388:A,440-443:DOWN,495-498:B,545-548:START',
    shots: [300, 360, 415, 470, 520, 575]
};
/* step: frame, name, expected bag state, and cross-checks against earlier steps ([row, stepIndex]). */
const STEPS = [
    { frame: 300, name: 'closed', expect: { open: false } },
    { frame: 360, name: 'opened with START', expect: { open: true, cursor: 0 } },
    { frame: 415, name: 'used slot 1 with A', expect: { open: true, cursor: 0, changed: [[0, 1]], same: [[1, 1]] } },
    { frame: 470, name: 'moved with DOWN', expect: { open: true, cursor: 1, same: [[0, 2]] } },
    { frame: 520, name: 'closed with B', expect: { open: false } },
    { frame: 575, name: 'reopened with START', expect: { open: true, cursor: 1, same: [[1, 3]] } }
];

const rel = p => path.relative(process.cwd(), p) || p;
const say = s => { if (!AS_JSON) console.log(s); };

function loadPng(file) {
    let PNG;
    try { PNG = require('pngjs').PNG; } catch (e) { PNG = require(path.join(ROOT, 'tools', 'node_modules', 'pngjs')).PNG; }
    const img = PNG.sync.read(fs.readFileSync(file));
    return { width: img.width, height: img.height, data: img.data };
}

/* What the ROM's code says it can do. The engine writes NRCAPS1 + feature bits + record version into the
 * binary (main.c NR_CAPS), so a ROM built before the bag is told apart from a broken one instead of
 * failing as "the bag did not open". INVT (the packed item table) is reported alongside. */
function romCaps(rom) {
    const size = fs.statSync(rom).size;
    const fd = fs.openSync(rom, 'r');
    try {
        const buf = Buffer.alloc(Math.min(size, 32 << 20));
        fs.readSync(fd, buf, 0, buf.length, 0);
        const at = buf.indexOf('NRCAPS1');
        return { stamp: at >= 0, bits: at >= 0 ? buf[at + 7] : 0, version: at >= 0 ? buf[at + 8] : 0, invt: buf.includes('INVT') };
    } finally { fs.closeSync(fd); }
}

function finish(code, payload) {
    if (AS_JSON) console.log(JSON.stringify(payload, null, 2));
    process.exit(code);
}

function skip(reason, extra) {
    extra = extra || {};
    if (AS_JSON) return finish(flag('require') ? 1 : 0, { ok: false, skipped: true, reason, steps: extra.steps || [] });
    console.log('SKIP  the bag was not played: ' + reason);
    (extra.steps || []).forEach(s => console.log('      ' + s));
    console.log('      what still covers this feature without an emulator:');
    console.log('        ds/tests/test_inv_c.c          the C core, compiled with the host compiler');
    console.log('        ds/tests/test_inventory_ds.js  the INVT packer and the inventory tools');
    console.log('        ds/tests/test_bagcheck.js      the screenshot checks used below');
    if (extra.hint) console.log('      to run it: ' + extra.hint);
    console.log(flag('require') ? 'FAIL  --require was set, so a skip is a failure.' : '      (exit 0: nothing was claimed about the bag)');
    return process.exit(flag('require') ? 1 : 0);
}

/* ---------------------------------------------------------------- screenshot set */
const replayDir = opt('replay') ? path.resolve(String(opt('replay'))) : null;
const rom = path.resolve(String(opt('rom') || ROM_DEFAULT));
const out = path.resolve(String(opt('out') || (replayDir || path.join(ROOT, '..', 'build', 'bag-shots'))));

let emulatorInfo = { id: 'desmume', why: 'saved screenshots (--replay)', harness: null };
let screenshots = [];
let romInfo = { path: rel(rom), bytes: 0, invt: false };

say('bag emulator test - ' + (replayDir ? 'saved run in ' + rel(replayDir) : path.basename(rom)));

if (replayDir) {
    if (!fs.existsSync(replayDir)) return skip('the replay folder ' + rel(replayDir) + ' does not exist.');
    screenshots = STEPS.map(s => path.join(replayDir, 'shot_' + String(s.frame).padStart(5, '0') + '.png')).filter(f => fs.existsSync(f));
    if (!screenshots.length) return skip('the replay folder has no shot_<frame>.png screenshots.');
} else {
    if (!fs.existsSync(rom)) {
        return skip('the engine ROM is not at ' + rel(rom) + '.',
            { hint: 'cd ds/engine/world3d && make   (needs BlocksDS; CI job ds-engine-build builds and uploads it)' });
    }
    const E = require(path.join(ROOT, 'kit', 'nremu.js'));
    const probe = E.probe('desmume');
    if (!probe.available) return skip(probe.why, { steps: E.installSteps(), hint: 'python3 -m venv .venv && .venv/bin/pip install py-desmume pillow, then .venv/bin/python is on PATH and: node ds/tests/test_bag_emu.js' });
    const caps = romCaps(rom);
    if (!caps.stamp || !(caps.bits & 0x01)) {
        return skip('this ROM has no inventory code: no NRCAPS1 capability stamp with the bag bit, so it predates the feature.',
            { hint: 'rebuild it (cd ds/engine/world3d && make, or the CI job ds-engine-build) and run again' });
    }
    romInfo = { path: rel(rom), bytes: fs.statSync(rom).size, invt: caps.invt, caps: { stamp: caps.stamp, bits: caps.bits, version: caps.version } };
    emulatorInfo = { id: 'desmume', why: probe.why, harness: probe.harness ? rel(probe.harness) : null };
    say('  rom        ' + romInfo.path + ' (' + romInfo.bytes + ' bytes, INVT section: ' + (romInfo.invt ? 'yes' : 'no') + ', caps 0x' + caps.bits.toString(16) + ')');
    say('  emulator   DeSmuME (headless) via ' + (emulatorInfo.harness || 'tools/dsrun.py'));
    say('  input      ' + SCRIPT.keys);
    say('  frames     ' + SCRIPT.frames + ', screenshots at ' + SCRIPT.shots.join(', '));
    const run = E.open('desmume').runTest(rom, SCRIPT, out);
    if (!run.ok) {
        if (AS_JSON) finish(1, { ok: false, code: run.code, msg: run.msg, log: run.log });
        console.log('FAIL  the emulator run did not produce screenshots: ' + run.msg);
        String(run.log || '').split('\n').slice(-15).forEach(l => console.log('      | ' + l));
        return process.exit(1);
    }
    screenshots = run.screenshots;
}

/* ---------------------------------------------------------------- checks */
const byFrame = {};
screenshots.forEach(p => { const m = /_(\d{5})\.png$/.exec(path.basename(p)); if (m) byFrame[+m[1]] = p; });

const results = [];
let failures = 0;
for (let i = 0; i < STEPS.length; i++) {
    const step = STEPS[i], e = step.expect, file = byFrame[step.frame], problems = [];
    let info = { open: false, cursor: -1, cells: [] };
    if (!file) {
        problems.push('no screenshot at frame ' + step.frame + ' (found: ' + (Object.keys(byFrame).join(', ') || 'none') + ')');
    } else {
        info = B.describe(loadPng(file));
        if (info.open !== e.open) problems.push(e.open ? 'the bag did not open (START was ignored, or the ROM predates the bag)' : 'the bag was still open');
        if (!info.open) {   // nothing else can be read off a closed bag: one clear reason, not five
            results.push({ frame: step.frame, step: step.name, file: rel(file), info, ok: problems.length === 0, problems });
            if (problems.length) failures++;
            if (!AS_JSON) console.log('  shot ' + String(step.frame).padStart(5, '0') + '  ' + step.name.padEnd(23) + (problems.length ? 'FAILED: ' + problems.join('; ') : 'bag closed'));
            continue;
        }
        if (e.open && info.open && e.cursor !== undefined && info.cursor !== e.cursor)
            problems.push('cursor is on row ' + (info.cursor + 1) + ', expected row ' + (e.cursor + 1));
        for (const [row, at] of e.same || []) {
            const a = results[at] && results[at].info.cells[row], b = info.cells[row];
            if (!a || !b) { problems.push('row ' + (row + 1) + ' was not visible to compare with step ' + at); continue; }
            if (a.hash !== b.hash) problems.push('row ' + (row + 1) + ' changed when it should not have (the key did something else)');
        }
        for (const [row, at] of e.changed || []) {
            const a = results[at] && results[at].info.cells[row], b = info.cells[row];
            if (!a || !b) { problems.push('row ' + (row + 1) + ' was not visible to compare with step ' + at); continue; }
            if (a.hash === b.hash) problems.push('using row ' + (row + 1) + ' did not change its count (A did nothing, or the item refused to be used)');
            else if (a.bright === b.bright) problems.push('row ' + (row + 1) + ' count cell has the same lit-pixel count after use (no visible change)');
        }
    }
    const ok = problems.length === 0;
    if (!ok) failures++;
    results.push({ frame: step.frame, step: step.name, file: file ? rel(file) : null, info, ok, problems });
    if (AS_JSON) continue;
    const saw = !info.open ? 'bag closed' : 'bag open, cursor row ' + (info.cursor + 1);
    console.log('  shot ' + String(step.frame).padStart(5, '0') + '  ' + step.name.padEnd(23) + (ok ? saw : 'FAILED: ' + problems.join('; ')));
}

const report = {
    ok: failures === 0,
    rom: romInfo,
    emulator: emulatorInfo,
    input: SCRIPT,
    frames: SCRIPT.frames,
    screenshots: screenshots.map(rel),
    steps: results
};

try {
    fs.mkdirSync(out, { recursive: true });
    fs.writeFileSync(path.join(out, 'bag-report.json'), JSON.stringify(report, null, 2));
    fs.writeFileSync(path.join(out, 'bag-report.md'), [
        '# DS inventory bag - emulator test',
        '',
        '- ROM: `' + romInfo.path + '` (' + romInfo.bytes + ' bytes, INVT section: ' + (romInfo.invt ? 'yes' : 'no') + ', capability stamp ' + (romInfo.caps ? '0x' + romInfo.caps.bits.toString(16) + ' v' + romInfo.caps.version : 'none') + ')',
        '- Emulator: DeSmuME (headless) via `' + (emulatorInfo.harness || 'saved screenshots') + '`',
        '- Input: `' + SCRIPT.keys + '`',
        '- Length: ' + SCRIPT.frames + ' frames',
        '',
        '| frame | step | saw | screenshot | result |',
        '| --- | --- | --- | --- | --- |',
        ...results.map(r => '| ' + r.frame + ' | ' + r.step + ' | ' + (!r.info.open ? 'bag closed' : 'bag open, cursor row ' + (r.info.cursor + 1)) + ' | ' +
            (r.file ? '`' + path.basename(r.file) + '`' : '-') + ' | ' + (r.ok ? 'ok' : '**' + r.problems.join('; ') + '**') + ' |'),
        '',
        failures === 0 ? 'All ' + results.length + ' steps matched.' : failures + ' of ' + results.length + ' steps failed.',
        ''
    ].join('\n'));
} catch (e) {
    say('  (could not write bag-report.md next to the screenshots: ' + e.message + ')');
}

if (failures === 0) {
    say('  result     ' + results.length + '/' + results.length + ' steps matched; screenshots in ' + rel(out));
    return finish(0, report);
}
say('  result     ' + failures + '/' + results.length + ' steps FAILED; screenshots in ' + rel(out));
return finish(1, report);
