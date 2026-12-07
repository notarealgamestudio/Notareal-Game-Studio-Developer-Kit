'use strict';
/* test_skate_thps.js - Tony Hawk rules in the N64 skate engine: compiles tests/skate64_rules.c (which includes the real
   engine/skate64/source/skate64.c) on the PC and runs its checks: repeat decay, special meter fill/drain/bail, the landing
   window, revert into manual, nollie, flip/grab variety, specials (air, grind, manual), lip stall + drop in, wall ride,
   landing mid-flip or sideways bails, and time up waiting for the landing. */
const cp = require('child_process'), fs = require('fs'), os = require('os'), path = require('path');
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'skthps')), exe = path.join(tmp, 'skr');
const b = cp.spawnSync('gcc', ['-O0', '-w', '-o', exe, path.join(__dirname, 'skate64_rules.c'), '-lm'], { encoding: 'utf8' });
if (b.status !== 0) { console.log('FAIL compile\n' + b.stderr); process.exit(1); }
const r = cp.spawnSync(exe, [], { encoding: 'utf8', timeout: 60000 });
process.stdout.write(r.stdout); fs.rmSync(tmp, { recursive: true, force: true });
const n = (r.stdout.match(/^ok/gm) || []).length, f = (r.stdout.match(/^FAIL/gm) || []).length;
console.log('skate thps rules:', n, 'ok,', f, 'failed'); process.exit(f || r.status ? 1 : 0);
