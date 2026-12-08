// WP-7.8: the README a visitor lands on: quickstart first, every link points at a file that exists, honest about testing.
const fs = require('fs'), path = require('path'); const root = path.join(__dirname, '..', '..'); let pass = 0, fail = 0;
const ck = (n, ok, i) => { ok ? pass++ : fail++; console.log((ok ? 'PASS ' : 'FAIL ') + n + (ok || i === undefined ? '' : ' ' + JSON.stringify(i))); };
const R = fs.readFileSync(path.join(root, 'README.md'), 'utf8');
ck('README opens with what the kit is and a quickstart before any reference', R.indexOf('Make your first game in 10 minutes') > 0 && R.indexOf('Make your first game in 10 minutes') < R.indexOf('# Reference'));
const links = [...R.matchAll(/\]\(([^)#]+)(#[^)]*)?\)/g)].map(m => m[1]).filter(l => !/^https?:/.test(l)); const gone = links.filter(l => !fs.existsSync(path.join(root, l)));
ck('every relative link points at a file that exists', gone.length === 0, gone);
const names = ['Somari Maker', 'Tony Soprano Pro Skater - Glorified Crew', 'Moonlight Holler DS', 'Cosmos Keeper', 'Get Away Drivers', 'Convenience Store 64', 'Bmac Goes to War', 'Super Moonlight Holler', 'ICW'];
ck('all nine games are listed under their own names', names.every(n => R.includes('| ' + n + ' |')), names.filter(n => !R.includes('| ' + n + ' |')));
ck('it says plainly what was not tested', /not been checked by ear|nothing here has been tested on a real handheld/i.test(R));
ck('it no longer claims the studio has no emulator', !/does not contain an emulator/i.test(R));
ck('it links the beginner script, the upgrade plan, the task board and the notices', ['docs/BEGINNER_SCRIPT.md', 'docs/GAME_UPGRADE_PLAN.md', 'docs/TASKBOARD.md', 'THIRD_PARTY_NOTICES.md'].every(f => R.includes(f)));
ck('a Windows start path and a any-computer path are both given', /NotarealStudio\.exe/.test(R) && /studio\.html/.test(R));
console.log(pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
