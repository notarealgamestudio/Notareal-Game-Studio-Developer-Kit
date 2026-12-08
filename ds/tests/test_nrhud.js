// Builds and runs the shared nrhud header test.
const { execSync } = require('child_process'); const path = require('path');
const out = path.join(require('os').tmpdir(), 'nrhud_test');
try { execSync(`gcc -Wall -Wextra -O1 -o ${out} ${path.join(__dirname, 'nrhud_test.c')} -lm`, { stdio: 'pipe' }); const r = execSync(out).toString(); const last = r.trim().split('\n').pop(); console.log('nrhud:', last); process.exit(/^0 failed/.test(last) ? 0 : 1); }
catch (e) { console.log('nrhud: FAIL', (e.stdout || '') + (e.stderr || '')); process.exit(1); }
