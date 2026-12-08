// WP-6.4: the CI workflow exists and runs the node tests; the runner fails on a new failure and only reports a known one.
const fs = require('fs'), path = require('path'), cp = require('child_process'), os = require('os');
const root = path.join(__dirname, '..', '..'); let pass = 0, fail = 0;
const ck = (n, ok, i) => { ok ? pass++ : fail++; console.log((ok ? 'PASS ' : 'FAIL ') + n + (ok || i === undefined ? '' : ' ' + i)); };
const wf = fs.readFileSync(path.join(root, '.github/workflows/tests.yml'), 'utf8');
ck('workflow runs on push to main and on pull requests', /push:\s*\n\s*branches: \[main\]/.test(wf) && /pull_request:/.test(wf));
ck('workflow runs the all-tests script and installs the dependency', /tools\/run_all_tests\.sh/.test(wf) && /npm ci/.test(wf));
ck('workflow checks the task board is current', /gen_taskboard\.js --check/.test(wf));
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nrci-')), out = path.join(dir, 'out'); fs.writeFileSync(path.join(dir, 'test_good.js'), 'process.exit(0)'); fs.writeFileSync(path.join(dir, 'test_bad.js'), 'console.log("FAIL boom");process.exit(1)');
const run = known => { const kf = path.join(dir, 'known.txt'); fs.writeFileSync(kf, known); const r = cp.spawnSync('bash', [path.join(root, 'tools/run_all_tests.sh'), out], { env: Object.assign({}, process.env, { NR_TEST_DIR: dir, NR_KNOWN_FILE: kf }), encoding: 'utf8' }); return { code: r.status, out: r.stdout }; };
let r = run(''); ck('a new failure makes the run fail and is printed FAIL', r.code !== 0 && /FAIL test_bad\.js/.test(r.out), r.out);
r = run('test_bad.js # known\n'); ck('a listed failure is printed KNOWN and does not fail the run', r.code === 0 && /KNOWN test_bad\.js/.test(r.out), r.out);
ck('a known failure is still counted in the totals (not hidden)', /1 pass, 1 fail/.test(r.out), r.out);
ck('the real known-failure list names only tests that exist', fs.readFileSync(path.join(root, 'tools/known_failures.txt'), 'utf8').split('\n').filter(l => /^test_/.test(l)).every(l => fs.existsSync(path.join(root, 'ds/tests', l.split(/\s/)[0]))));
console.log(pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
