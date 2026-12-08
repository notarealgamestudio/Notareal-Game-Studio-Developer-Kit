// Builds and runs the shared game-feel library test (WP-7.2).
const { execSync } = require('child_process'); const path = require('path');
const out = path.join(require('os').tmpdir(), 'nrfeel_test');
try { execSync(`gcc -Wall -Wextra -O1 -o ${out} ${path.join(__dirname, 'nrfeel_test.c')} -lm`, { stdio: 'pipe' }); const r = execSync(out).toString(); console.log(r.trim().split('\n').pop()); process.exit(/ 0 failed/.test(r.split('\n').slice(-2).join('\n')) ? 0 : 1); }
catch (e) { console.log('nrfeel: FAIL', (e.stdout || '') + (e.stderr || '')); process.exit(1); }
