// The world: how many areas, how many tiles, how many screens - and how that compares with a Pokemon region.
// node tests/test_monworld.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), WD = require('../kit/nrmon_world.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
const proj = () => ({ mon: M.defaultProject() });

t('five consoles, each with the region size it could hold', () => {
    const list = WD.CONSOLES();
    eq(list.length, 5, 'consoles');
    eq(list.map(c => c.id).join(','), 'gbc,gba,nds,n64,psx', 'in order');
    for (const c of list) {
        ok(c.tilePx >= 8, c.id + ' tile size');
        ok(c.town[0] >= 20 && c.route[0] >= 24, c.id + ' map targets');
        ok(c.refRoutes > 0 && c.refTowns > 0, c.id + ' reference counts');
        ok(c.note.length > 20, c.id + ' says where the numbers come from');
    }
    ok(WD.console('gba').refTiles > WD.console('gbc').refTiles, 'GBA has the bigger region');
});

t('the default world measures 28 areas and 12,064 tiles, what the engine draws', () => {
    const m = WD.measure(proj());
    eq(m.areas, 28, 'areas');
    eq(m.towns, 8, 'towns'); eq(m.routes, 16, 'roads'); eq(m.hidden, 4, 'hidden');
    eq(m.tiles, 8 * 24 * 18 + 16 * 26 * 18 + 4 * 20 * 14, 'tiles');
    eq(m.tiles, 12064, 'the sum');
});

t('sizing every area like a console makes the world that console size', () => {
    const P = proj(), before = WD.measure(P).tiles;
    const r = WD.resize(P, 'gbc');
    const m = WD.measure(P);
    eq(r.towns, 8, 'every town'); eq(r.routes, 16, 'every road'); eq(r.hidden, 4, 'every hidden place');
    ok(m.tiles > before, 'the world grew: ' + before + ' -> ' + m.tiles);
    const gbc = WD.console('gbc');
    ok(M.normalize(P).routes.every(x => x.w === gbc.route[0] && x.h === gbc.route[1]), 'roads are GBC sized');
    ok(M.normalize(P).towns.every(x => x.w === gbc.town[0]), 'towns are GBC sized');
    const gba = WD.resize(P, 'gba');
    ok(gba.tiles > m.tiles, 'the GBA sizing is larger still: ' + gba.tiles);
});

t('adding roads stops at the engine limits and says so', () => {
    const P = proj();
    const r = WD.grow(P, 'gbc');
    eq(r.routes, 8, 'eight roads added (16 -> 24)');
    eq(r.hidden, 4, 'four hidden places added (4 -> 8)');
    ok(/limit/i.test(r.stopped), 'the stop is explained: ' + r.stopped);
    eq(M.normalize(P).routes.length, WD.MAX_ROUTES, 'at the road limit');
    eq(M.normalize(P).hidden.length, WD.MAX_HIDDEN, 'at the hidden limit');
    const again = WD.grow(P, 'gbc');
    eq(again.routes + again.hidden, 0, 'a second press adds nothing');
});

t('a bigger world really is bigger: the comparison moves', () => {
    const P = proj();
    const before = WD.compare(P, 'gbc');
    WD.resize(P, 'gbc');
    WD.grow(P, 'gbc');
    const after = WD.compare(P, 'gbc');
    ok(after.areas > before.areas, 'more areas: ' + before.areas + ' -> ' + after.areas);
    ok(after.tiles > before.tiles, 'more tiles: ' + before.tiles + ' -> ' + after.tiles);
    ok(after.ratio > before.ratio, 'closer to the region: ' + before.ratio + '% -> ' + after.ratio + '%');
    eq(after.refAreas, 77, 'Crystal is 54 routes and 23 towns');
    eq(after.tiles, 8 * 30 * 26 + 24 * 30 * 30 + 8 * 24 * 20, 'the tiles of the grown world');
});

t('screens are counted in the console own tiles', () => {
    const P = proj();
    const gbc = WD.screens(P, 'gbc'), gba = WD.screens(P, 'gba'), nds = WD.screens(P, 'nds');
    eq(gbc.grid[0], 20, 'GBC is 20 tiles wide'); eq(gbc.grid[1], 18, 'and 18 tall');
    eq(gba.grid[0], 30, 'GBA is 30 wide');
    eq(nds.grid[0], 16, 'DS tiles are 16 px, so 16 across a 256 px screen');
    ok(gbc.screens > 0, 'a screen count exists: ' + gbc.screens);
});

t('the roads are walked: an orphan is named', () => {
    const P = proj(), all = WD.reach(P);
    eq(all.orphanTowns.length, 0, 'the default connects every town');
    eq(all.routes, 16, 'all roads reachable');
    for (const r of M.normalize(P).routes) { r.from = 1; r.to = 1; }
    const cut = WD.reach(P);
    eq(cut.orphanTowns.length, 7, 'seven towns are now cut off');
});

t('a map too small fails, a map past the engine buffer only warns', () => {
    const P = proj();
    ok(WD.verify(P).ok, 'the default passes');
    WD.resize(P, 'gbc');
    const big = WD.verify(P);
    eq(big.ok, true, 'big maps are not an error');
    eq(big.checks.find(c => c.id === 'engine').status, 'warn', 'they are a warning: ' + big.checks.find(c => c.id === 'engine').detail);
    const tiny = proj();
    WD.resizeArea(tiny, 'route', 1, 4, 4);
    eq(M.normalize(tiny).routes[0].w, 4, 'the size was clamped low');
    eq(WD.verify(tiny).ok, false, 'and that fails the preflight');
});

t('per-area sizes are editable data and do not travel in the cartridge block', () => {
    const P = proj(), plain = proj();
    WD.resizeArea(P, 'town', 3, 40, 36);
    eq(M.normalize(P).towns.find(t => t.id === 3).w, 40, 'town 3 resized');
    eq(M.build(P, {}).used, M.build(plain, {}).used, 'the block is the same size');
    const old = proj();
    for (const t2 of old.mon.towns) { delete t2.w; delete t2.h; }
    for (const r of old.mon.routes) { delete r.w; delete r.h; delete r.weather; }
    M.normalize(old);
    ok(old.mon.towns.every(t2 => t2.w === 24 && t2.h === 18), 'towns fall back to the engine size');
    ok(old.mon.routes.every(r => r.w === 26 && r.weather === null), 'roads fall back too, with the region weather');
});

t('the studio carries the World tab', () => {
    ok(/nrmon_world\.js/.test(txt('editor/build_editor.py')), 'the module is bundled');
    const ed = txt('editor/editor_mon.js');
    ok(/'World'/.test(ed), 'the tab exists');
    ok(/NRMonWorld\.resize\(P/.test(ed) && /NRMonWorld\.grow\(P/.test(ed), 'both matching actions are wired');
    ok(/monWorldCanvas/.test(ed), 'the map preview is drawn');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
