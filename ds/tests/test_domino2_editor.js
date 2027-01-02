/* test_domino2_editor.js - the Mr. Domino 2 stage creator model, bundled campaign data and real validator. */
const fs = require('fs'), path = require('path'), cp = require('child_process');
const root = path.join(__dirname, '..', '..'), game = path.join(root, 'games_source/mr_domino_2_psx');
const M = require(path.join(game, 'editor/model.js'));
let pass = 0, fail = 0;
const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const eq = (a, b, m) => ok(a === b, (m || '') + ' expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a));

function pyStage(st, name) {
    const file = path.join('/tmp', 'nr_domino_editor_' + name + '.json');
    fs.writeFileSync(file, M.exportJson(st));
    const code = "import sys;sys.path.insert(0,'" + path.join(game, 'tools') + "');import stage_data,make_track;st=stage_data.load(sys.argv[1]);ps=st.get('parts') or [st];[make_track.build(sys.argv[1],p) for p in ps];print('OK')";
    const r = cp.spawnSync('python3', ['-c', code, file], { encoding: 'utf8' });
    try { fs.unlinkSync(file); } catch (e) { }
    return { ok: r.status === 0 && /OK/.test(r.stdout), err: (r.stderr || '').trim().split('\n').pop() };
}

/* ---- 1. campaign data in the editor matches the real stage JSON and generated tracks ---- */
const stages = JSON.parse(fs.readFileSync(path.join(game, 'editor/stages-data.js'), 'utf8').replace(/^[\s\S]*?window\.DOMINO_EDITOR_STAGES = /, '').replace(/;\s*$/, ''));
ok(Array.isArray(stages) && stages.length === 8, 'bundled editor data has the eight stages: the seven campaign stages and the hidden BATTLEFIELD');
const tracksH = fs.readFileSync(path.join(game, 'src/tracks.h'), 'utf8');
const lens = {}, forks = {}, joins = {};
for (const m of tracksH.matchAll(/#define (T[0-9A-Z]+)_LEN (\d+)/g)) lens[m[1]] = +m[2];
for (const m of tracksH.matchAll(/#define (T[0-9A-Z]+)_FORK_S (\d+)/g)) forks[m[1]] = +m[2];
for (const m of tracksH.matchAll(/#define (T[0-9A-Z]+)_JOIN_S (\d+)/g)) joins[m[1]] = +m[2];
for (const st of stages) {
    const src = JSON.parse(fs.readFileSync(path.join(game, 'stages/stage0' + st.id + '.json'), 'utf8'));
    ok(JSON.stringify(st) === JSON.stringify(src), 'editor data for stage ' + st.id + ' is identical to stages/stage0' + st.id + '.json');
    eq(M.validate(st).length, 0, 'campaign stage ' + st.id + ' validates');
    const parts = M.parts(st);
    parts.forEach((p, j) => {
        const name = st.track + (parts.length === 1 ? '' : String.fromCharCode(65 + j));
        const tr = M.tracksForPart(p);
        eq(tr.main.len, lens[name], 'loop length ' + name);
        (p.branches || []).forEach((b, k) => {
            const bn = name + 'B' + k;
            eq(tr.branches[k].len, lens[bn], 'branch length ' + bn);
            eq(tr.branches[k].fork_s, forks[bn], 'branch fork ' + bn);
            eq(tr.branches[k].join_s, joins[bn], 'branch join ' + bn);
        });
    });
}
const gen = cp.spawnSync('python3', [path.join(game, 'tools/make_editor_data.py'), '--check'], { encoding: 'utf8' });
ok(gen.status === 0, 'stages-data.js passes make_editor_data.py --check');

/* ---- 2. marker palette covers every kind used by every level ---- */
const kinds = M.TILE_KINDS.map(t => t.id).sort();
eq(kinds.join(','), ['recover', 'reset', 'accel', 'decel', 'hint', 'stall', 'drag', 'goal', 'jump', 'drop', 'drain'].sort().join(','), 'tile palette lists all 11 kinds');
const campaignKinds = new Set();
for (const st of stages) for (const p of M.parts(st)) {
    (p.tiles || []).forEach(t => campaignKinds.add(t.kind));
    (p.branches || []).forEach(b => (b.tiles || []).forEach(t => campaignKinds.add(t.kind)));
}
ok([...campaignKinds].every(k => kinds.includes(k)), 'every tile kind used in the campaign is in the palette');

/* ---- 3. new stage and all placement helpers produce a stage the real Python generators accept ---- */
const st = M.defaultStage(9);
eq(M.validate(st).length, 0, 'new blank stage is valid');
ok(pyStage(st, 'blank').ok, 'new blank stage passes the real stage_data.py and make_track.py');
ok(st.title === 'NEW STAGE' && st.track === 'T9' && M.mainTrack(st).len === 16000, 'new stage has its own id, track name and loop length');

const p0 = M.makeMultiPart(st)[0];
ok(M.addTrick(p0, 0, 3008, 0, false) && p0.tricks[p0.tricks.length - 1].required === false, 'optional trick switch can be placed on the main loop');
ok(M.addTrick(p0, 0, 4016, 0, true) && p0.tricks[p0.tricks.length - 1].required === true, 'required trick switch can be placed on the main loop');
ok(p0.tricks.every(t => t.fx === 'hop' && M.TRICK_VALUES.includes(t.val) && M.isInt(t.fa) && M.isInt(t.fb)) && p0.tricks[p0.tricks.length - 1].val === 150 && M.FX_KINDS.length === 12 && M.TRICK_VALUES.join(',') === '100,120,150,200,250', 'new trick switches get the hop motion with its fa/fb defaults, value 150 and the twelve editor motions');
for (const k of ['stall', 'drag', 'goal', 'jump', 'drop', 'drain']) {
    const t = M.addTile(p0, 0, k, 5000 + kinds.indexOf(k) * 96, 0);
    ok(!!t && t.kind === k, 'tile ' + k + ' can be placed');
}
const jt = p0.tiles.find(t => t.kind === 'jump'), dt = p0.tiles.find(t => t.kind === 'drop'), dr = p0.tiles.find(t => t.kind === 'drain');
ok(M.isInt(jt.to_s) && M.isInt(jt.to_lat) && M.isInt(dt.to_s) && M.isInt(dr.to_lat), 'jump/drop/drain tiles get their landing fields');
const b = M.newBranch(p0, 8000, 3000, -1); b.tricks = []; b.tiles = []; p0.branches = [b];
ok(b.side === -1 && b.points.length === 3 && M.branchTrack(p0, b).len > 0, 'branch route can be created between a fork and a join');
p0.tiles = p0.tiles.filter(t => t.kind !== 'hint');   /* up to four hints a part: put the hint on the branch */
ok(!!M.addTrick(p0, 1, 400, 0, false), 'branch switch can be placed on the branch');
ok(!!M.addTile(p0, 1, 'hint', 700, 0), 'branch hint tile can be placed on the branch');
M.addScenery(st, 1200, -300, 7);
st.parts.push(M.newPart());
ok(st.parts.length === 2 && M.validate(st).length === 0, 'multi-part stage with all markers validates in JS');
const rich = pyStage(st, 'rich');
ok(rich.ok, 'fully populated multi-part stage passes the real Python generators' + (rich.err ? ' (' + rich.err + ')' : ''));

/* ---- 4. coordinates: pointAt / nearestOnTrack round-trip on loops and branches ---- */
for (const near of [{ s: 4000, lat: 80, track: M.mainTrack(st.parts[0]), name: 'main' }, { s: 700, lat: -40, track: M.branchTrack(st.parts[0], b), closed: false, name: 'branch' }]) {
    const tr = near.track, pt = M.pointAt(tr, near.s, near.lat), hit = M.nearestOnTrack(tr, pt[0], pt[1]);
    ok(Math.abs(hit.s - near.s) <= 64 && Math.abs(hit.lat - near.lat) <= 2, 'nearest point recovers s/lat on the ' + near.name);
}

/* ---- 4b. corners: 45-degree chamfers in the editor match the generated tracks.h and the game's corner turns ---- */
{
    const nc = {}, cornersH = {};
    for (const m of tracksH.matchAll(/#define (T[0-9A-Z]+)_NC (\d+)/g)) nc[m[1]] = +m[2];
    for (const m of tracksH.matchAll(/static const track_corner_t (T[0-9A-Z]+)_C\[\d+\]=\{([\s\S]*?)\};/g)) {
        const arr = [];
        for (const q of m[2].matchAll(/\{([^}]*)\}/g)) { const a = q[1].split(',').map(Number); arr.push({ s: a[0], x: a[1], z: a[2], a_in: a[3], a_out: a[4], k: a[5] }); }
        cornersH[m[1]] = arr;
    }
    let okAll = true;
    for (const stage of stages) {
        const parts = M.parts(stage);
        parts.forEach((p, j) => {
            const name = stage.track + (parts.length === 1 ? '' : String.fromCharCode(65 + j));
            const tr = M.tracksForPart(p);
            const cmp = (js, tn) => { const want = (cornersH[tn] || []).slice(0, nc[tn] || 0); if (JSON.stringify(js.corners) !== JSON.stringify(want)) { okAll = false; console.log('corner mismatch ' + tn + ' js=' + JSON.stringify(js.corners) + ' h=' + JSON.stringify(want)); } };
            cmp(tr.main, name);
            (p.branches || []).forEach((b, k) => cmp(tr.branches[k], name + 'B' + k));
        });
    }
    ok(okAll, 'the editor track corners are identical to the generated corner tables in tracks.h for every campaign loop, part and branch');
    const m0 = M.mainTrack(M.parts(stages[0])[0]);
    eq(m0.corners.length, 0, 'the Quick Mart loop is a smooth rounded track with no corner chamfer tables');
    const near = (p, x, z, tol) => Math.abs(p[0] - x) < (tol || 0.05) && Math.abs(p[1] - z) < (tol || 0.05);
    ok(near(M.pointAt(m0, 0, 0), 0, 1900), 'the Quick Mart loop starts at (0, 1900) on its top straight');
    ok(near(M.pointAt(m0, 760, 0), 759.18, 1899.99, 1), 'the Quick Mart straight runs to (759, 1900) where the big rounded corner arc begins');
    ok(near(M.pointAt(m0, 3000, 0), 2364.96, 596.92, 0.5) && near(M.pointAt(m0, 3336, 0), 2399.97, 263.71, 0.5),
        'the Quick Mart corner is one big arc (r=1640): by s=3000 the path has curved round to (2365, 597) and at s=3336 it joins the right straight at (2400, 264)');
    ok(near(M.pointAt(m0, 3400, 0), 2400, 199.78, 0.5) && near(M.pointAt(m0, 3400, -200), 2600, 199.78, 0.5) && near(M.pointAt(m0, 3400, 200), 2200, 199.78, 0.5),
        'the old chamfer corner at s=3400 is now the straight right leg: the lane offset is perpendicular to the track (2600 / 2200 across)');
    for (const [s, lat] of [[0, 0], [760, 0], [1800, 0], [3000, -200], [3336, 0], [3400, 0], [3400, -150], [3500, 120], [3650, -80], [4200, 200], [10000, 100]]) {
        const p = M.pointAt(m0, s, lat), h = M.nearestOnTrack(m0, p[0], p[1]);
        ok(Math.abs(h.s - s) <= 8 && Math.abs(h.lat - lat) <= 2, 'editor nearest point recovers s/lat on the rounded corner (' + s + ',' + lat + ')');
    }
    {
        const part0 = M.parts(stages[0])[0], tr0 = M.tracksForPart(part0), br = tr0.branches[0];
        eq(br.len, 5216, 'the Quick Mart stockroom branch is 5216 units with its tangent fork and join ramps');
        eq(br.corners.length, 0, 'the stockroom branch has no corner table (smooth ramps only)');
        const pb = M.pointAt(br, 700, -40), hb = M.nearestOnTrack(br, pb[0], pb[1]);
        ok(Math.abs(hb.s - 700) <= 64 && Math.abs(hb.lat + 40) <= 2, 'editor nearest point recovers s/lat on the curved stockroom branch');
        /* every campaign branch and editor-made branch leaves and rejoins on the main tangent */
        let tang = true;
        for (const stage of stages) for (const p of M.parts(stage)) {
            const tr = M.tracksForPart(p), m = tr.main;
            (p.branches || []).forEach((b, k) => {
                const bb = tr.branches[k], n = m.pts.length, fi = bb.fork_s / M.STEP, ji = bb.join_s / M.STEP;
                const ma0 = m.pts[(fi + 1) % n][0] - m.pts[(fi - 1 + n) % n][0], mz0 = m.pts[(fi + 1) % n][1] - m.pts[(fi - 1 + n) % n][1];
                const ba0 = bb.pts[1][0] - bb.pts[0][0], bz0 = bb.pts[1][1] - bb.pts[0][1];
                const ma1 = m.pts[(ji + 1) % n][0] - m.pts[(ji - 1 + n) % n][0], mz1 = m.pts[(ji + 1) % n][1] - m.pts[(ji - 1 + n) % n][1];
                const ba1 = bb.pts[bb.pts.length - 1][0] - bb.pts[bb.pts.length - 2][0], bz1 = bb.pts[bb.pts.length - 1][1] - bb.pts[bb.pts.length - 2][1];
                const ang = (ax, az, bx, bz) => Math.abs(Math.atan2(ax * bz - az * bx, ax * bx + az * bz));
                if (ang(ma0, mz0, ba0, bz0) > 0.14 || ang(ma1, mz1, ba1, bz1) > 0.14) tang = false;
            });
        }
        ok(tang, 'every campaign branch leaves the fork and meets the join on the main tangent (within 8 degrees), like the original fork nodes');
    }
}

/* ---- 5. validation catches bad placements before export ---- */
{
    const bad = M.defaultStage(9); bad.tricks[1].name = bad.tricks[0].name;
    ok(M.validate(bad).some(e => /used twice/.test(e)), 'validation catches duplicate switch names');
    const bad2 = M.defaultStage(9); bad2.tricks = [{ name: 'ONLY', s: 100, lat: 0, prop: 0, refund: 70, required: false }];
    ok(M.validate(bad2).some(e => /at least one trick must be required/.test(e)), 'validation requires one required switch');
    const bad3 = M.defaultStage(9); bad3.intruder.hi = bad3.intruder.lo + 150;
    ok(M.validate(bad3).some(e => /multiple of 100/.test(e)), 'validation requires 100-unit obstacle patrol steps');
    const bad4 = M.defaultStage(9); bad4.tiles.push({ kind: 'hint', s: 900, lat: 0 });
    ok(M.validate(bad4).length === 0, 'two hint tiles on the main loop are allowed');
    for (let i = 0; i < 2; i++) bad4.tiles.push({ kind: 'hint', s: 1200 + i * 900, lat: 0 });
    ok(M.validate(bad4).length === 0, 'four hint tiles a part are allowed');
    bad4.tiles.push({ kind: 'hint', s: 9000, lat: 0 });
    ok(M.validate(bad4).some(e => /at most four hint/.test(e)), 'validation allows at most four hint tiles per part');
    const bad5 = M.defaultStage(9); delete bad5.loop.rect;
    ok(M.validate(bad5).some(e => /rounded_rect/.test(e)), 'validation catches an incomplete loop');
    const bad6 = M.defaultStage(9); bad6.tiles.push({ kind: 'jump', s: 2000, lat: 0 });
    ok(M.validate(bad6).some(e => /needs to_s/.test(e)), 'validation requires jump landing fields');
    const bad7 = M.defaultStage(9); bad7.tricks[0].fx = 'explode';
    ok(M.validate(bad7).some(e => /\.fx must be one of/.test(e)), 'validation catches an unknown cutscene reaction');
}

/* ---- 5b. sequel fields: story, music, rule, trick value and motion parameters ---- */
{
    const seq = M.defaultStage(9);
    ok(seq.story === 'BACK FROM THE BONEYARD, THE LINE RETURNS.' && seq.music === 0, 'new stage carries the story line and the engine-default music');
    ok(M.MUSIC_TRACKS.length === 8 && M.MUSIC_TRACKS[1].track === 2 && M.MUSIC_TRACKS[7].track === 8, 'music selector lists the seven CD tracks plus the default');
    const p1 = M.makeMultiPart(seq)[0];
    p1.tricks[0].fx = 'press'; const d = M.fxDefaults('press');
    ok(d.fa === 90 && d.fb === 16, 'fxDefaults returns the press motion defaults');
    p1.tricks[0].fa = d.fa; p1.tricks[0].fb = d.fb; p1.tricks[0].val = 250;
    const rl = M.ruleDefault('freezer', M.mainTrack(p1).len); p1.rule = rl;
    ok(rl.kind === 'freezer' && rl.len >= 100 && rl.s >= 0 && rl.s + rl.len <= M.mainTrack(p1).len, 'ruleDefault builds a freezer zone inside the loop');
    for (const k of ['lift', 'spill', 'conveyor']) { p1.rule = M.ruleDefault(k, M.mainTrack(p1).len); ok(M.validate(seq).length === 0 && p1.rule.s + p1.rule.len <= M.mainTrack(p1).len, 'spatial rule ' + k + ' fits the loop'); }
    p1.rule = M.ruleDefault('mirror', M.mainTrack(p1).len);
    ok(p1.rule.len === 0 && M.validate(seq).length === 0, 'mirror rule needs no length');
    for (const k of ['tide', 'timetable', 'playroom']) { p1.rule = M.ruleDefault(k, M.mainTrack(p1).len); ok(p1.rule.len >= 60 && M.validate(seq).length === 0, 'timed rule ' + k + ' has a period of 60 frames or more'); }
    p1.rule = M.ruleDefault('freezer', M.mainTrack(p1).len);
    ok(pyStage(seq, 'sequel').ok, 'stage with story, music, rule and trick val/fa/fb passes the real stage_data.py');
    const bads = M.defaultStage(9);
    bads.rule = { kind: 'freezer', s: 0, len: 50 }; ok(M.validate(bads).some(e => /rule s\/len/.test(e)), 'validation catches a too-short spatial rule');
    bads.rule = { kind: 'lava', s: 0, len: 500 }; ok(M.validate(bads).some(e => /rule.kind must be one of/.test(e)), 'validation catches an unknown rule kind');
    bads.rule = { kind: 'tide', s: 0, len: 20 }; ok(M.validate(bads).some(e => /timer period/.test(e)), 'validation catches a too-fast timed rule');
    const badt = M.defaultStage(9); badt.tricks[0].val = 300; ok(M.validate(badt).some(e => /\.val must be one of/.test(e)), 'validation catches a trick value outside 100..250');
    badt.tricks[0].val = 150; badt.tricks[0].fa = 5000; ok(M.validate(badt).some(e => /\.fa must be 0\.\.4000/.test(e)), 'validation catches fa/fb out of range');
    const bads2 = M.defaultStage(9); bads2.story = 'x'.repeat(51); ok(M.validate(bads2).some(e => /story must be one line/.test(e)), 'validation catches a story line over 50 characters');
    bads2.story = 'lowercase is not allowed'; ok(M.validate(bads2).some(e => /story must be one line/.test(e)), 'validation catches lowercase story text');
    const badm = M.defaultStage(9); badm.music = 1; ok(M.validate(badm).some(e => /music must be 0/.test(e)), 'validation catches an unknown CD track');
    badm.music = 8; ok(M.validate(badm).length === 0, 'CD track 8 is a valid stage song');
}

/* ---- 5b. camera anchors carry the side offset [s, back, height, pitch, yaw, side] ---- */
{
    const cs = M.defaultStage(9), L = M.mainTrack(cs).len;
    cs.camera = [[0, 670, 650, 32, 32, 170], [Math.round(L / 2), 700, 500, 31, 8, -105]];
    eq(M.validate(cs).length, 0, 'six-value camera anchors with a side offset validate');
    const mid = M.cameraAt(cs, Math.round(L / 4));
    eq(mid.side, 33, 'cameraAt interpolates the side offset between anchors');
    eq(mid.back, 685, 'cameraAt interpolates the other anchors too');
    const five = JSON.parse(JSON.stringify(cs)); five.camera = [[0, 670, 650, 32, 32], [Math.round(L / 2), 700, 500, 31, 8]];
    ok(M.validate(five).some(e => /6 integers/.test(e)), 'validation rejects five-value camera anchors (missing side)');
    const hi = JSON.parse(JSON.stringify(cs)); hi.camera[0][5] = 221;
    ok(M.validate(hi).some(e => /side must be -200\.\.220/.test(e)), 'validation rejects a camera side offset above 220');
    const lo = JSON.parse(JSON.stringify(cs)); lo.camera[0][5] = -201;
    ok(M.validate(lo).some(e => /side must be -200\.\.220/.test(e)), 'validation rejects a camera side offset below -200');
    eq(M.cameraAt(M.defaultStage(9), 0).side, 170, 'cameraAt falls back to the side 170 chase view when a part has no anchors');
}

/* ---- 6. editor page references the model, bundle and all core controls ---- */
const html = fs.readFileSync(path.join(game, 'editor/index.html'), 'utf8');
ok(/stages-data\.js/.test(html) && /model\.js/.test(html) && /editor\.js/.test(html), 'editor page loads bundled stages, model and UI');
const ui = fs.readFileSync(path.join(game, 'editor/editor.js'), 'utf8');
for (const word of ['trickReq', 'trickOpt', 'TILE_KINDS', 'intruder', 'branch', 'scenery', 'Export stage JSON', 'Load stage JSON', 'Undo', 'Redo', 'Validate', 'Export + Build', 'domino2_build.json', 'ruleEditor', 'fxDefaults', 'TRICK_VALUES', 'MUSIC_TRACKS'])
    ok(ui.indexOf(word) >= 0, 'editor has ' + word);
ok(/id="buildHelp"/.test(html), 'editor page has the build command help box');
const eb = cp.spawnSync('python3', [path.join(game, 'tools/editor_build.py'), '--help'], { encoding: 'utf8' });
ok(eb.status === 0 && /domino2_build\.json/.test(eb.stdout), 'editor_build.py one-click build script runs and documents the bundle command');
const syntax = cp.spawnSync(process.execPath, ['--check', path.join(game, 'editor/editor.js')], { encoding: 'utf8' });
ok(syntax.status === 0, 'editor.js parses without syntax errors');
const usedConst = [...new Set([...ui.matchAll(/\bM\.([A-Z][A-Z0-9_]+)/g)].map(m => m[1]))];
const missingConst = usedConst.filter(k => M[k] === undefined);
ok(missingConst.length === 0, 'editor.js model constants are exported by model.js' + (missingConst.length ? ' (missing: ' + missingConst.join(', ') + ')' : ''));

console.log('\nMr. Domino 2 stage editor: ' + pass + ' pass ' + fail + ' fail');
process.exit(fail ? 1 : 0);
