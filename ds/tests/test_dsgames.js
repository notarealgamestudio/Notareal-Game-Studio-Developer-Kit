/* The seven DS engines the DS game settings tab packs: defaults round-trip, edits survive, limits clamp, and a patched ROM shows the edit in the bytes the engine reads. */
const fs = require('fs'), D = require('../kit/nrdsgames.js'), K = require('../kit/nrkit.js'); let n = 0; const ok = (c, m) => { if (!c) { console.log('FAIL', m); process.exit(1); } n++; };
const ROMS = { kart: 'kart/nr_kart.nds', baseball: 'baseball/nr_baseball.nds', basketball: 'basketball/nr_basketball.nds', jobsim: 'jobsim/nr_jobsim.nds', rail: 'railshooter/nr_rail.nds', side3d: 'side3d/nr_side3d.nds', life3d: 'life3d/nr_life3d.nds' };
for (const id of D.IDS) {
    const g = D.GAMES[id], d0 = D.start(id), r = D.parse(id, D.build({ dsgame: d0 }).block.subarray(48, 48 + g.size));
    ok(JSON.stringify(D.fix(id, r)) === JSON.stringify(D.fix(id, d0.v)), id + ' defaults round trip');
    const pad = new Set(); g.fields.forEach(f => { const w = f.type === 'str' ? f.len : f.type === 'u8' ? 1 : 2; for (let i = 0; i < w; i++) { ok(!pad.has(f.off + i), id + ' field ' + f.key + ' overlaps another'); pad.add(f.off + i); } ok(f.off + w <= g.size, id + ' field ' + f.key + ' fits the section'); });
    const num = g.fields.find(f => f.type === 'u8'), str = g.fields.find(f => f.type === 'str'), v = D.defaults(id); v[num.key] = num.hi + 999; v[str.key] = 'my game'; const e = D.parse(id, D.build({ dsgame: { game: id, v } }).block.subarray(48, 48 + g.size));
    ok(e[num.key] <= num.hi && e[str.key] === 'MY GAME', id + ' clamps and edits text');
    const rp = ROMS[id] && __dirname + '/../engine/' + ROMS[id]; if (rp && fs.existsSync(rp)) { const out = K.patchROM(new Uint8Array(fs.readFileSync(rp)), D.build({ dsgame: { game: id, v } }).block).rom; ok(Buffer.from(out).includes(Buffer.from(g.section)) && Buffer.from(out).includes(Buffer.from('MY GAME')), id + ' patched ROM carries the edit'); }
}
{   // a bitmap layer on the touch screen only shows if BG3 is switched on in the sub display control register (the rail shooter's playfield was invisible without it)
    const src = fs.readFileSync(__dirname + '/../engine/railshooter/source/main.c', 'utf8');
    ok(/videoSetModeSub\(MODE_5_2D \| DISPLAY_BG3_ACTIVE\)/.test(src) && /REG_BG3CNT_SUB/.test(src), 'rail shooter switches its touch-screen playfield layer on');
}
console.log('dsgames: ' + n + ' checks, 0 failed');
