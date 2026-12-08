// Regenerates the DEFAULTS block in kit/nrbmac.js from the real engine tables (tests/bmac_dump.c compiled with the host cc).
const cp = require('child_process'), fs = require('fs'), path = require('path'), os = require('os');
const root = path.join(__dirname, '..'), exe = path.join(os.tmpdir(), 'bmdump_gen');
cp.execFileSync('cc', ['-std=gnu99', '-o', exe, path.join(root, 'tests/bmac_dump.c')]);
const d = JSON.parse(cp.execFileSync(exe).toString()); delete d.applied;
const f = path.join(root, 'kit/nrbmac.js'), s = fs.readFileSync(f, 'utf8');
const a = s.indexOf('/*DEFAULTS*/') + 12, b = s.indexOf('/*END*/');
fs.writeFileSync(f, s.slice(0, a) + '\n    const DEFAULTS = ' + JSON.stringify(d) + ';\n    ' + s.slice(b));
console.log('kit/nrbmac.js defaults regenerated');
