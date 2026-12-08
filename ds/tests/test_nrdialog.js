// WP-5.2: branching dialogue. The JS compiler and the C runtime (engine/common/nrdialog.h) must tell the same story.
const fs = require('fs'), os = require('os'), path = require('path'), { execSync } = require('child_process'); const D = require('../kit/nrdialog.js'); let pass = 0, fail = 0;
const ck = (n, ok, i) => { ok ? pass++ : fail++; console.log((ok ? 'PASS ' : 'FAIL ') + n + (ok || i === undefined ? '' : ' ' + JSON.stringify(i))); };
const SRC = `# store keeper
@hello
KEEPER: Welcome to the Holler store! What can I do for you?
? Buy seeds -> seeds
? Ask about the Holler -> holler
? Ask about the key -> key [if met]
@seeds
KEEPER: Turnips are cheap and quick. Pumpkins take their time.
? Show me the shop -> shop
? Never mind -> hello
@shop
KEEPER: Here you go.
[do shop]
@holler [set met]
KEEPER: Quiet place. Folks wave from their porches.
KEEPER: Come back if you want to know more.
-> hello
@key
KEEPER: The chocolate works key is at Walton Market. Ask Eric.
`;
const r = D.compile(SRC);
ck('sample compiles', r.ok, r.errors); ck('entries and flags are named', r.entries.hello === 0 && 'met' in r.flags, [r.entries, r.flags]);
ck('the do action is named in the header', /#define DLGA_SHOP 0/.test(r.header), r.header.slice(0,300)); ck('C header lists entries', /#define DLG_HELLO 0/.test(r.header) && /#define DLGF_MET 0/.test(r.header));
const bin = path.join(os.tmpdir(), 'nrdialog.bin'), exe = path.join(os.tmpdir(), 'nrdialog_test'); fs.writeFileSync(bin, Buffer.from(r.bytes));
execSync(`gcc -Wall -Wextra -O1 -o ${exe} ${path.join(__dirname, 'nrdialog_test.c')}`, { stdio: 'pipe' });
const c = (entry, flags, picks) => execSync([exe, bin, entry, flags].concat(picks).join(' ')).toString().trim().split('\n');
for (const [name, entry, flags, picks] of [['walk the seeds path', 'hello', 0, [0, 0]], ['loop back then holler', 'hello', 0, [0, 1, 1]], ['holler sets the flag then key shows', 'hello', 0, [1, 2]], ['key hidden until met', 'hello', 0, [2]], ['flag from save shows key at once', 'hello', 1, [2]]]) {
    const js = D.transcript(r.bytes, picks, r.entries[entry], flags), cc = c(r.entries[entry], flags, picks);
    ck(name + ': C matches JS (' + cc.length + ' lines)', JSON.stringify(js) === JSON.stringify(cc), { js, cc });
}
const t = D.transcript(r.bytes, [1, 2], 0, 0);
ck('choosing Holler then the key reaches the key line', t.some(l => /Walton Market/.test(l)), t);
const t2 = D.transcript(r.bytes, [2], 0, 0); ck('with the flag unset, the third pick lands on the last visible choice (key hidden)', t2.includes('> Ask about the Holler') && !t2.some(l => /Walton/.test(l)), t2);
const bad = D.compile('@a\nX: hi\n? go -> nowhere\n'); ck('a dangling target is an error', !bad.ok && /nothing is called @nowhere/.test(bad.errors[0]), bad.errors);
const dup = D.compile('@a\nX: hi\n@a\nX: again\n'); ck('a repeated name is an error', !dup.ok && /twice/.test(dup.errors.join()), dup.errors);
const many = D.compile('@a\nX: hi\n? a\n? b\n? c\n? d\n'); ck('a fourth choice is an error', !many.ok, many.errors);
const long = D.compile('@a\nX: ' + 'word '.repeat(30) + '\n'); ck('an over-long line is cut with a warning', long.ok && long.warnings.length === 1, long.warnings);
const orphan = D.compile('@a\nX: hi\n@b\nX: yo\n? stay -> b\nX: lost\n'); ck('an unreachable line is warned about', orphan.ok && orphan.warnings.some(w => /never be reached/.test(w)), orphan.warnings);
console.log(pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
