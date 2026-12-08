/* test_platforms.js - WP-1.6: platform profiles are complete, nrplatforms.js matches the JSON, and the numbers the
   fit checker and the mini exporter use are the profile numbers. node ds/tests/test_platforms.js */
'use strict';
const fs = require('fs'), path = require('path'), D = path.join(__dirname, '../kit/platforms');
const PL = require('../kit/nrplatforms.js'), F = require('../kit/nrfit.js'), M = require('../kit/nrmini.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const ids = ['ds', 'snes', 'gba', 'gbc', 'gb', 'nes', 'psx', 'n64', 'pc'];
ok(ids.every(i => PL.get(i)), 'every console has a profile');
for (const f of fs.readdirSync(D).filter(f => /\.json$/.test(f))) { const j = JSON.parse(fs.readFileSync(path.join(D, f), 'utf8')); ok(JSON.stringify(PL.get(j.id)) === JSON.stringify(j), f + ': nrplatforms.js is up to date (run node tools/gen_platforms.js)'); ok(j.screen && j.audio && j.save && j.memory && j.hard_limits.length, f + ': screen, audio, save, memory and hard limits are filled in'); }
for (const i of ids) ok(JSON.stringify(F.CONSOLES[i]) === JSON.stringify(PL.get(i).fit), i + ': nrfit reads the profile numbers');
/* the mini exporter keeps its own table; it must agree with the profile copy */
for (const i of ['gb', 'nes', 'gba', 'n64', 'psx']) ok(JSON.stringify(M.CON[i]) === JSON.stringify(PL.get(i).mini_engine), i + ': mini exporter table equals the profile copy');
ok(PL.get('nes').hard_limits.some(l => /2273/.test(l)) && PL.get('gbc').hard_limits.some(l => /vblank/.test(l)), 'hard-won limits are recorded');
console.log('platforms: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
