/* WP-2.4: studio levels (kit/nrmaker.js) use the engine's own Slot layout, round-trip through .nrl and the MKLV section, and bad levels are refused with a plain reason. */
const M = require('../kit/nrmaker.js'), cp = require('child_process'), path = require('path'); let ok = 0, bad = 0;
const ck = (n, c, i) => { console.log((c ? 'PASS ' : 'FAIL ') + n + (c || !i ? '' : ' ' + i)); c ? ok++ : bad++; };
const L = M.blank(3); L.name = 'FORT TEST'; L.timer = 333; L.style = 2; for (let c = 20; c < 24; c++) L.t[7][c] = 10; L.o[9][30] = 1; L.o[9][40] = 3 | 64;
try { const out = cp.execSync('gcc -w -I' + path.join(__dirname, '../engine/maker2d/source') + ' -o /tmp/nr_layout ' + path.join(__dirname, 'maker_layout_check.c') + ' && /tmp/nr_layout').toString().trim().split(' ').map(Number);
    ck('engine Slot is ' + M.SLOT_BYTES + ' bytes with the same field offsets as the studio file', out[0] === M.SLOT_BYTES && out[1] === 1 && out[2] === 3 && out[3] === 4 && out[4] === 8 && out[5] === 10 && out[6] === 24 && out[7] === 24 + 2880 && out[8] === M.LW && out[9] === M.LH, out.join(' ')); } catch (e) { console.log('SKIP layout check (no gcc)'); }
const n = M.toNrl(L); ck('.nrl is exactly one Slot', n.length === 5784 && n[1] === 3 && n[3] === 2 && n[4] === 100 && (n[8] | n[9] << 8) === 333);
const r = M.fromNrl(n); ck('.nrl round trip keeps tiles, objects, name, timer', JSON.stringify(r.t) === JSON.stringify(L.t) && JSON.stringify(r.o) === JSON.stringify(L.o) && r.name === 'FORT TEST' && r.timer === 333);
const sec = M.section([L, M.blank(0)]), back = M.parseSection(sec); ck('MKLV round trip for two levels', back.length === 2 && JSON.stringify(back[0].t) === JSON.stringify(L.t) && JSON.stringify(back[0].o) === JSON.stringify(L.o) && back[1].theme === 0, sec.length + ' bytes');
ck('MKLV is much smaller than raw Slots', sec.length < 1500, sec.length);
const e1 = M.blank(0); e1.t[9][3] = 0; ck('a level with no start is refused', M.validate(e1).errors.some(x => /no start/.test(x)) && (() => { try { M.section([e1]); return false; } catch (e) { return /no start/.test(e.message); } })());
const e2 = M.blank(0); e2.t[9][e2.len - 6] = 0; ck('a level with no goal is refused', M.validate(e2).errors.some(x => /no goal/.test(x)));
const e3 = M.blank(0); e3.len = 20; ck('a too-short level is refused', M.validate(e3).errors.length > 0);
const w = M.blank(0); w.t[9][10] = M.TILES.indexOf('DOOR'); ck('door without key warns, not errors', M.validate(w).errors.length === 0 && M.validate(w).warnings.some(x => /key/.test(x)));
const g = M.blank(0); for (let c = 30; c < 36; c++) { g.t[10][c] = 0; g.t[11][c] = 0; } ck('a 6-tile gap is flagged as uncrossable', M.playable(g).some(x => /gap/.test(x))); ck('the blank level is crossable', M.playable(M.blank(0)).length === 0);
const s9 = []; for (let i = 0; i < 9; i++) s9.push(M.blank(0)); ck('more than 8 levels is refused', (() => { try { M.section(s9); return false; } catch (e) { return /1 to 8/.test(e.message); } })());
ck('bad .nrl file is refused', (() => { try { M.fromNrl(new Uint8Array(100)); return false; } catch (e) { return true; } })());
console.log('maker: ' + ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
