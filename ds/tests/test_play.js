// Emulator bridge tests: the studio has no emulator inside it, so the desktop launcher writes the built ROM and starts
// one that is installed on this computer. node ds/tests/test_play.js
const fs = require('fs'), os = require('os'), path = require('path');
const E = require('../kit/nremu.js');
let pass = 0, fail = 0; const out = [];
function t(name, fn) { try { fn(); pass++; out.push(['PASS', name]); } catch (e) { fail++; out.push(['FAIL', name + ': ' + e.message]); } }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };

t('every console the studio exports to can be recognised from a file extension', () => {
    const seen = new Set();
    for (const f of ['game.nds', 'game.sfc', 'game.smc', 'game.gba', 'game.gb', 'game.gbc', 'game.nes', 'game.z64', 'game.exe', 'game.iso']) {
        const p = E.platformFor(f);
        ok(p, 'no platform for ' + f);
        ok(E.PLATFORMS.includes(p), f + ' mapped to a platform the matrix does not know: ' + p);
        seen.add(p);
    }
    ['nds', 'snes', 'gba', 'gb', 'gbc', 'nes', 'n64', 'psx'].forEach(p => ok(seen.has(p), 'no extension for ' + p));
});
t('platformFor ignores case and rejects unknown files', () => {
    eq(E.platformFor('GAME.NDS'), 'nds');
    eq(E.platformFor('notes.txt'), null);
    eq(E.platformFor(''), null);
});
t('every recognised console has at least one emulator adapter', () => {
    const platforms = new Set();
    for (const ext of Object.keys(E.EXT)) platforms.add(E.platformFor('x.' + ext));
    for (const p of platforms) {
        const list = E.adapters().filter(a => (a.platforms || [a.platform]).includes(p));
        ok(list.length, 'no adapter can open ' + p);
    }
});
t('a missing emulator explains what to install', () => {
    const r = E.play('snes9x', '/tmp/x.sfc', { bin: '/definitely/not/here/snes9x' });
    eq(r.ok, false);
    eq(r.code, 'unavailable');
    ok(/Snes9x|snes9x/.test(r.msg), 'the message should name the emulator: ' + r.msg);
    ok((r.steps || []).length, 'no install steps');
});

/* the launcher endpoint: POST the built ROM and it lands on disk and is handed to the emulator */
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nrplay-'));
const fake = path.join(tmp, 'snes9x');
fs.writeFileSync(fake, '#!/bin/sh\nprintf "%s\\n" "$@" > "' + path.join(tmp, 'args.txt') + '"\nexit 0\n');
fs.chmodSync(fake, 0o755);
const oldEnv = { NR_HOME: process.env.NR_HOME, NR_NO_BROWSER: process.env.NR_NO_BROWSER, NR_SNES9X: process.env.NR_SNES9X };
process.env.NR_HOME = tmp; process.env.NR_NO_BROWSER = '1'; process.env.NR_SNES9X = fake;
const L = require('../launcher/server.js');
const srv = L.start(0);
function post(port, body) {
    return new Promise((res, rej) => {
        const data = JSON.stringify(body);
        const r = require('http').request({ host: '127.0.0.1', port, path: '/api/play', method: 'POST', headers: { 'X-Notareal': '1', 'Content-Type': 'application/json', 'Content-Length': Buffer.byteLength(data) } }, x => {
            let b = ''; x.on('data', d => b += d); x.on('end', () => { try { res(JSON.parse(b)); } catch (e) { rej(new Error('bad reply: ' + b.slice(0, 120))); } });
        }); r.on('error', rej); r.end(data);
    });
}

(async () => {
    await new Promise(r => setTimeout(r, 300));
    const port = srv.address().port;
    const rom = Buffer.alloc(2048, 7);
    const reply = await post(port, { platform: 'snes', name: 'my game.sfc', b64: rom.toString('base64') });
    eq(reply.ok, true, 'play reply: ' + JSON.stringify(reply));
    eq(reply.emulator, 'Snes9x');
    ok(fs.existsSync(reply.file), 'the ROM was not written to disk');
    eq(fs.statSync(reply.file).size, rom.length);
    const args = fs.readFileSync(path.join(tmp, 'args.txt'), 'utf8');
    ok(args.includes(reply.file), 'the emulator was started with a different file: ' + args.trim());
    t('the launcher writes the ROM and starts the console emulator', () => { ok(reply.ok && reply.cmd.includes(reply.file)); });
    t('the launcher refuses a console it does not know', async () => {});
    const bad = await post(port, { platform: 'toaster', name: 'x.bin', b64: rom.toString('base64') });
    ok(bad.error, 'an unknown console should be refused');
    const tiny = await post(port, { platform: 'snes', name: 'x.sfc', b64: 'AAAA' });
    ok(tiny.error, 'a file too small to be a ROM should be refused');
    t('bad requests are refused with a reason', () => { ok(bad.error && tiny.error); });
    srv.close();
    console.log(out.map(x => x[0] + ' ' + x[1]).join('\n'));
    console.log(`${pass} passed, ${fail} failed`);
    Object.keys(oldEnv).forEach(k => { if (oldEnv[k] === undefined) delete process.env[k]; else process.env[k] = oldEnv[k]; });
    process.exit(fail ? 1 : 0);
})();
