// WP-6.5: every bundled emulator core, SDK and npm dependency has an entry in THIRD_PARTY_NOTICES.md.
const fs = require('fs'), path = require('path'); const root = path.join(__dirname, '..', '..'); let pass = 0, fail = 0;
const ck = (n, ok, i) => { ok ? pass++ : fail++; console.log((ok ? 'PASS ' : 'FAIL ') + n + (ok || i === undefined ? '' : ' ' + JSON.stringify(i))); };
const N = fs.readFileSync(path.join(root, 'THIRD_PARTY_NOTICES.md'), 'utf8'), low = N.toLowerCase();
const has = k => low.includes(k.toLowerCase());
const cores = [...new Set(fs.readdirSync(path.join(root, 'ds/launcher/emu/data/cores')).map(f => f.replace(/(-legacy)?-wasm\.data$/, '').replace(/\.data$/, '')))];
ck('every bundled emulator core has an entry', cores.every(has), cores.filter(c => !has(c)));
const deps = Object.keys(JSON.parse(fs.readFileSync(path.join(root, 'ds/tools/package.json'), 'utf8')).dependencies || {});
ck('every npm dependency has an entry', deps.every(has), deps.filter(d => !has(d)));
ck('every SDK the docs name has an entry', ['BlocksDS', 'libdragon', 'PVSnesLib', 'PSn00bSDK', 'libnds'].every(has));
ck('the player front end, runtime and model entries exist', ['EmulatorJS', 'Node.js', 'Electron', 'llama.cpp', 'Qwen'].every(has));
ck('fonts, audio and art each have a section', ['bitmap font', 'sound effects', 'songs', 'sprites'].every(has));
ck('the non-commercial cores are called out', /snes9x[^\n]*non-commercial/i.test(N) && /genesis plus gx[^\n]*non-commercial/i.test(N) && /do not sell/i.test(N));
ck('uncertain licences are marked, not guessed', /check before release/i.test(N));
ck('the EmulatorJS licence text exists where the notices say', fs.existsSync(path.join(root, 'ds/launcher/emu/LICENSE-EmulatorJS.txt')) && fs.existsSync(path.join(root, 'ds/engine/arm7/COPYING')));
ck('the notices say they are not legal advice', /not legal advice/i.test(N));
console.log(pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
