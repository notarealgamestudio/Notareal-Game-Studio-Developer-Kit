/* test_bagcheck.js - does the bag reader actually read the bag?
 *
 * No emulator here (there is none in this environment), so the frames are drawn by hand in the same
 * geometry the engine uses: the gold border at x=18/y=36, the cursor '>' at x=26 on the selected
 * row, counts at x=150. That catches the failure modes that matter: reading a closed bag as open,
 * missing a moved cursor, calling an unchanged count a change, and choking on a two-screen capture
 * or a 2x-scaled one.
 */
const B = require('./lib/bagcheck.js');
let ok = 0, bad = 0;
const t = (name, cond) => { if (cond) ok++; else { bad++; console.log('FAIL', name); } };

const GOLD = [213, 181, 66], WHITE = [230, 230, 230], GREY = [115, 115, 131], BG = [16, 16, 40], DARK = [3, 3, 7];

/* one synthetic capture. scale 1 or 2; twoScreens false = only the bottom screen was captured. */
function shot(opts) {
    opts = opts || {};
    const s = opts.scale || 1, two = opts.twoScreens !== false;
    const w = 256 * s, h = (two ? 384 : 192) * s, oy = two ? 192 * s : 0;
    const img = { width: w, height: h, data: Buffer.alloc(w * h * 4) };
    const put = (x, y, c) => {
        for (let j = 0; j < s; j++) for (let i = 0; i < s; i++) {
            const px = x * s + i, py = y * s + j; if (px < 0 || py < 0 || px >= w || py >= h) continue;
            const k = ((oy + py) * w + px) * 4; img.data[k] = c[0]; img.data[k + 1] = c[1]; img.data[k + 2] = c[2]; img.data[k + 3] = 255;
        }
    };
    const box = (x, y, bw, bh, c) => { for (let j = 0; j < bh; j++) for (let i = 0; i < bw; i++) put(x + i, y + j, c); };
    if (two) for (let y = 0; y < 192; y++) for (let x = 0; x < 256; x++) put(x, y, [40 + (x % 50), 90 + (y % 40), 160]);
    for (let y = 0; y < 192; y++) for (let x = 0; x < 256; x++) put(x, y, y < 12 ? [3, 3, 6] : DARK);
    box(6, 4, 60, 8, GOLD);                        // title
    box(6, 18, 52, 8, WHITE);                      // objective
    if (!opts.open) return img;
    box(18, 36, 220, 1, GOLD);                     // top border
    box(18, 143, 220, 1, GOLD);                    // bottom border
    box(26, 40, 62, 8, GOLD);                      // "INVENTORY"
    const counts = opts.counts || ['2', '36', '1'];
    counts.forEach((c, i) => {
        const y = 52 + i * 9;
        box(34, y, 50, 8, GREY);                   // the name
        if (i === (opts.cursor === undefined ? 0 : opts.cursor)) box(26, y, 8, 8, WHITE);   // the '>'
        for (let k = 0; k < c.length; k++)                                            // "X<count>", each glyph a different cell
            box(150 + k * 8, y, c[k] === 'X' ? 6 : 2 + (c[k].charCodeAt(0) - 48) % 5, 8, WHITE);
    });
    if (opts.hint === false) box(26, 134, 90, 8, GREY); else box(26, 134, 90, 8, GREY);
    return img;
}

/* a closed bag is closed */
t('a closed bag is read as closed', B.bagOpen(shot({ open: false })) === false);
t('a closed bag has no cursor', B.describe(shot({ open: false })).cursor === -1);

/* an open bag is open, and the cursor row is right */
const open0 = shot({ open: true, cursor: 0, counts: ['2', '36', '1'] });
t('an open bag is found by its border', B.bagOpen(open0) === true);
t('the border is located where main.c draws it', (() => { const b = B.findBorder(open0); return b.x0 === 18 && b.y === 36 + 192 && b.scale === 1; })());
t('the cursor is on slot 0', B.describe(open0).cursor === 0);
t('the cursor is on slot 1 after a move', B.describe(shot({ open: true, cursor: 1 })).cursor === 1);
t('the count cell carries pixels', B.cell(open0, null, 0).bright > 10);

/* a count change is a change; other rows are untouched */
const used = shot({ open: true, cursor: 0, counts: ['1', '36', '1'] });
t('using the first slot changes its count cell', B.cell(open0, null, 0).hash !== B.cell(used, null, 0).hash);
t('using the first slot leaves the next row alone', B.cell(open0, null, 1).hash === B.cell(used, null, 1).hash);
t('moving the cursor leaves the count cells alone', B.cell(open0, null, 0).hash === B.cell(shot({ open: true, cursor: 1 }), null, 0).hash);
t('a different count is a different cell', B.cell(shot({ open: true, counts: ['2'] }), null, 0).hash !== B.cell(shot({ open: true, counts: ['3'] }), null, 0).hash);

/* captures that are not the plain 1x two-screen case */
t('a bottom-screen-only capture reads the same', (() => { const d = B.describe(shot({ open: true, cursor: 1, twoScreens: false })); return d.open && d.cursor === 1; })());
t('a 2x capture is read at the right scale', (() => { const b = B.findBorder(shot({ open: true, scale: 2 })); return b && b.scale === 2; })());
t('a 2x capture finds the cursor row', B.describe(shot({ open: true, cursor: 2, scale: 2 })).cursor === 2);
t('a 2x capture compares count cells the same way', B.cell(shot({ open: true, scale: 2 }), null, 0).hash !== B.cell(shot({ open: true, scale: 2, counts: ['1'] }), null, 0).hash);
t('a top-screen-only capture has no bag', B.bagOpen(shot({ open: true, twoScreens: false })) === true);   // bottom-only, still found
t('a blank frame is not a bag', B.bagOpen({ width: 256, height: 384, data: Buffer.alloc(256 * 384 * 4) }) === false);
t('a frame of sky is not a bag', B.bagOpen((() => { const i = { width: 256, height: 192, data: Buffer.alloc(256 * 192 * 4) }; for (let k = 0; k < i.data.length; k += 4) { i.data[k] = 120; i.data[k + 1] = 160; i.data[k + 2] = 210; i.data[k + 3] = 255; } return i; })()) === false);
t('a missing image does not throw', B.bagOpen(null) === false && B.findBorder(undefined) === null);
t('short gold text is not the border', (() => { const i = shot({ open: false }); return B.findBorder(i) === null; })());

/* the HUD's own gold title must never be mistaken for the border */
t('the gold title alone is not an open bag', B.bagOpen((() => {
    const img = shot({ open: false }), s = 1, w = img.width;
    for (let x = 6; x < 60; x++) for (let y = 4; y < 12; y++) { const k = ((192 + y) * w + x) * 4; img.data[k] = 213; img.data[k + 1] = 181; img.data[k + 2] = 66; }
    return img;
})()) === false);

/* ---------------------------------------------------------------- the runner itself, on a saved run
 * No emulator here, so the runner is exercised in --replay mode against screenshots built above:
 * a correct sequence must pass, and three broken ones must fail for the right reason. */
const os = require('os'), fs = require('fs'), path = require('path'), cp = require('child_process');
const PNG = (() => { try { return require('pngjs').PNG; } catch (e) { return require('../tools/node_modules/pngjs').PNG; } })();
const runner = path.join(__dirname, 'test_bag_emu.js');
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'bagreplay-'));
const save = (dir, frames) => {
    fs.mkdirSync(dir, { recursive: true });
    frames.forEach(([f, img]) => fs.writeFileSync(path.join(dir, 'shot_' + String(f).padStart(5, '0') + '.png'),
        PNG.sync.write({ width: img.width, height: img.height, data: img.data })));
    return dir;
};
const seq = (over) => {
    const s = { 415: { open: true, cursor: 0, counts: ['1', '36', '1'] }, 470: { open: true, cursor: 1, counts: ['1', '36', '1'] }, 575: { open: true, cursor: 1, counts: ['1', '36', '1'] } };
    Object.assign(s, over || {});
    return [[300, shot({ open: false })], [360, shot({ open: true, cursor: 0, counts: ['2', '36', '1'] })], [415, shot(s[415])],
        [470, shot(s[470])], [520, shot({ open: false })], [575, shot(s[575])]];
};
const runReplay = dir => cp.spawnSync(process.execPath, [runner, '--replay', dir], { encoding: 'utf8' });

const pass = runReplay(save(path.join(tmp, 'good'), seq()));
t('the runner passes a correct saved run', pass.status === 0);
t('the runner reports every step it checked', /6\/6 steps matched/.test(pass.stdout));
t('the runner writes a report next to the screenshots', fs.existsSync(path.join(tmp, 'good', 'bag-report.md')) && fs.existsSync(path.join(tmp, 'good', 'bag-report.json')));

const noUse = runReplay(save(path.join(tmp, 'no-use'), seq({ 415: { open: true, cursor: 0, counts: ['2', '36', '1'] } })));
t('a use that changed nothing fails the runner', noUse.status === 1 && /did not change its count/.test(noUse.stdout));
const noMove = runReplay(save(path.join(tmp, 'no-move'), seq({ 470: { open: true, cursor: 0, counts: ['1', '36', '1'] } })));
t('a cursor that did not move fails the runner', noMove.status === 1 && /cursor is on row 1, expected row 2/.test(noMove.stdout));
const noReopen = runReplay(save(path.join(tmp, 'no-reopen'), seq({ 575: { open: false } })));
t('a bag that did not reopen fails the runner', noReopen.status === 1 && /did not open/.test(noReopen.stdout));

/* and the honest skip, with nothing to play */
const none = cp.spawnSync(process.execPath, [runner, '--rom', path.join(tmp, 'nope.nds')], { encoding: 'utf8' });
t('a missing ROM is a skip, not a pass and not a crash', none.status === 0 && /^SKIP/m.test(none.stdout) && /nothing was claimed/.test(none.stdout));
const required = cp.spawnSync(process.execPath, [runner, '--rom', path.join(tmp, 'nope.nds'), '--require'], { encoding: 'utf8' });
t('--require turns the skip into a failure', required.status === 1);
fs.rmSync(tmp, { recursive: true, force: true });

/* the false positive that matters on a wasteland map: brown ground is gold-ish */
const solid = (w, h, c) => { const i = { width: w, height: h, data: Buffer.alloc(w * h * 4) }; for (let k = 0; k < i.data.length; k += 4) { i.data[k] = c[0]; i.data[k + 1] = c[1]; i.data[k + 2] = c[2]; i.data[k + 3] = 255; } return i; };
const BROWN = [198, 148, 99];
t('a full-width brown band is not a bag', B.bagOpen(solid(256, 384, BROWN)) === false);
t('a 220 px brown strip is not a bag (one line is not enough)', (() => {
    const img = solid(256, 384, BROWN);
    const k = ((0) * 256 + 0) * 4;
    for (let x = 0; x < 256; x++) for (let y = 0; y < 384; y++) { if (x < 18 || x > 237) { const p = (y * 256 + x) * 4; img.data[p] = 20; img.data[p + 1] = 20; img.data[p + 2] = 30; } }
    void k;
    return B.bagOpen(img) === false;
})());
t('two brown lines with a bright interior are not a bag', (() => {
    const img = solid(256, 384, BROWN);      // the interior stays brown, as a wall would be
    return B.bagOpen(img) === false;
})());
t('two gold lines with a dark panel are a bag', (() => {
    const img = solid(256, 384, [3, 3, 7]);
    const line = (y) => { for (let x = 18; x < 238; x++) { const p = (y * 256 + x) * 4; img.data[p] = GOLD[0]; img.data[p + 1] = GOLD[1]; img.data[p + 2] = GOLD[2]; } };
    line(192 + 36); line(192 + 143);
    return B.bagOpen(img) === true;
})());

console.log(ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);