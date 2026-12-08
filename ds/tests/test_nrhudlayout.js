// WP-5.3: the HUD editor's model and the C layout code must put every piece in the same place.
const fs = require('fs'), os = require('os'), path = require('path'), { execSync } = require('child_process'); const L = require('../kit/nrhudlayout.js'); let pass = 0, fail = 0;
const ck = (n, ok, i) => { ok ? pass++ : fail++; console.log((ok ? 'PASS ' : 'FAIL ') + n + (ok || i === undefined ? '' : ' ' + JSON.stringify(i))); };
const list = [{ kind: 'value', anchor: 'TL', text: 'DAY %d', src: 0, src2: 1, color: 'white' }, { kind: 'value', anchor: 'TR', text: '%dG', src: 1, src2: 1, color: 'yellow' }, { kind: 'clock', anchor: 'TC', text: '', src: 2, src2: 1, color: 'white' },
    { kind: 'meter', anchor: 'BL', text: 'ENERGY', src: 3, src2: 4, color: 'green' }, { kind: 'label', anchor: 'BR', text: 'moonlight', src: 0, src2: 0, color: 'blue' }, { kind: 'timer', anchor: 'TC', text: '', src: 5, src2: 0, color: 'white' }, { kind: 'value', anchor: 'TL', text: 'HEARTS %d', src: 0, src2: 0, color: 'red' }];
ck('layout validates', L.validate(list, 'ds').length === 0, L.validate(list, 'ds'));
const bad = L.validate([{ kind: 'value', anchor: 'TL', text: 'NO NUMBER', src: 0, src2: 0, color: 'white' }, { kind: 'zap', anchor: 'XX', text: '', src: 0, src2: 0, color: 'white' }]); ck('bad pieces are reported', bad.length >= 3, bad);
const many = Array.from({ length: 20 }, () => L.piece('label')); ck('too many rows for the safe area is reported', L.validate(many, 'ds').some(e => /fit inside/.test(e)));
const r = L.compile(list, 'NR_HUDT'); ck('compiles to a C table', r.ok && /NR_HUDT_N 7/.test(r.header), r.errors);
fs.writeFileSync(path.join(os.tmpdir(), 'hudlayout_gen.h'), r.header.replace('#include "../../common/nrhud.h"\n', ''));
const exe = path.join(os.tmpdir(), 'nrhudlayout_test'); execSync(`gcc -Wall -Wextra -O1 -I${os.tmpdir()} -o ${exe} ${path.join(__dirname, 'nrhudlayout_test.c')}`, { stdio: 'pipe' });
const cOut = execSync(exe).toString().trim().split('\n').filter(l => !/BAR/.test(l)).map(l => { const m = /^(-?\d+) (-?\d+) (.*)$/.exec(l); return [+m[1], +m[2], m[3]]; });
const vals = [7, 100, 364, 75, 100, 125], pv = L.preview(list, 'ds', vals).map(p => [p.x, p.y, p.text]);
ck('the editor preview places every piece where the C code does', JSON.stringify(pv) === JSON.stringify(cOut), { pv, cOut });
ck('clock 364 minutes reads 6:04AM', pv[2][2] === '6:04AM', pv[2]);
ck('N64 safe area is wider than DS', L.preview([L.piece('label')], 'n64')[0].x === 16 && L.preview([L.piece('label')], 'ds')[0].x === 6);
console.log(pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
