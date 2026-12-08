// Builds and runs the shared nrcapture header test.
const { execSync } = require('child_process'); const path = require('path');
const out = path.join(require('os').tmpdir(), 'nrcapture_test');
try { execSync(`gcc -Wall -Wextra -O1 -o ${out} ${path.join(__dirname, 'nrcapture_test.c')} -lm`, { stdio: 'pipe' }); const r = execSync(out).toString(); const last = r.trim().split('\n').pop(); console.log('nrcapture:', last); process.exit(/^0 failed/.test(last) ? 0 : 1); }
catch (e) { console.log('nrcapture: FAIL', (e.stdout || '') + (e.stderr || '')); process.exit(1); }
