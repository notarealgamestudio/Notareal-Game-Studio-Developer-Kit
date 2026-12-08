/* The C logic interpreter (engine/common/nrlogic.h) against the reference (NRLogic.run): the same random scripts and events must give the same effects and the same numbers, switches, items and score. */
const L = require('../kit/nrlogic.js'), { execFileSync, spawnSync } = require('child_process'), fs = require('fs');
let seed = 12345; const rnd = n => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed % n; };
const bin = '/tmp/logic_host'; execFileSync('gcc', ['-O1', '-w', '-o', bin, __dirname + '/logic_host.c']);
const i16 = (o, n) => { n = Math.max(-32768, Math.min(32767, n)); o.push(n & 255, (n >> 8) & 255); };
function randomRules() {
    const out = [1], nr = 1 + rnd(8); out.push(nr);
    for (let r = 0; r < nr; r++) {
        const tc = 1 + rnd(7); out.push(tc);
        const a = tc === 2 ? [rnd(5), rnd(5), 1 + rnd(5), 1 + rnd(5)] : tc === 5 ? [1 + rnd(40), 0, 0, 0] : tc === 7 ? [rnd(5), rnd(5), 0, 0] : [rnd(5), 0, 0, 0]; a.forEach(v => i16(out, v));
        const nc = rnd(4) === 0 ? 1 + rnd(2) : 0; out.push(nc);
        for (let c = 0; c < nc; c++) { const cc = 1 + rnd(3); out.push(cc, cc === 1 ? rnd(4) : rnd(5), cc === 1 ? rnd(6) : 0); i16(out, rnd(7) - 3); }
        for (let l = 0; l < 2; l++) { const na = rnd(5); out.push(na); for (let k = 0; k < na; k++) { const ac = 1 + rnd(13); out.push(ac); const x = ac === 5 ? rnd(4) : ac === 12 ? rnd(4) : ac === 13 ? rnd(6) : rnd(6); i16(out, x); i16(out, ac === 5 ? rnd(2) : ac === 12 ? rnd(2) : rnd(6)); i16(out, rnd(9) - 4); } }
    }
    return Uint8Array.from(out);
}
function decodeTriggers(u8) { return L.decode(u8).map(r => ({ t: { level_start: 1, enter_area: 2, touch_object: 3, button: 4, timer: 5, enemy_defeated: 6, dialogue_choice: 7 }[r.trigger.type], a: r.trigger.type === 'enter_area' ? r.trigger.a[0] + (rnd(3) ? 0 : 1) : r.trigger.a[0], b: r.trigger.type === 'enter_area' ? r.trigger.a[1] : r.trigger.a[1] })); }
const ACT = { show: 1, hide: 2, move: 3, sound: 4, item: 6, dialogue: 7, level: 8, spawn: 9, score: 10, checkpoint: 11 };
const fmt = f => f.do === 'show' ? [1, f.object, 0, 0] : f.do === 'hide' ? [2, f.object, 0, 0] : f.do === 'move' ? [3, f.object, f.x, f.y] : f.do === 'sound' ? [4, f.sfx, 0, 0] : f.do === 'item' ? [6, f.item, 0, 0] : f.do === 'dialogue' ? [7, f.dialogue, 0, 0] : f.do === 'level' ? [8, f.level, 0, 0] : f.do === 'spawn' ? [9, f.kind, f.x, f.y] : f.do === 'score' ? [10, f.amount, 0, 0] : [11, 0, 0, 0];
let ok = 0, bad = 0, totalFx = 0, scripts = 200;
for (let s = 0; s < scripts; s++) {
    const bytes = randomRules(), trig = decodeTriggers(bytes), ref = L.run(bytes), cmds = ['L ' + Buffer.from(bytes).toString('hex')], expect = [];
    for (let e = 0; e < 400; e++) {
        if (rnd(4) === 0) { cmds.push('T'); expect.push(ref.tick().map(fmt)); continue; }
        const rt = trig[rnd(trig.length)], t = rt.t, a = rt.a, b = rt.b, name = ['', 'level_start', 'enter_area', 'touch_object', 'button', 'timer', 'enemy_defeated', 'dialogue_choice'][t];
        cmds.push(`F ${t} ${a} ${b}`); const ev = { type: name, x: a, y: b, object: a, button: a, dialogue: a, choice: b }; expect.push(ref.fire(ev).map(fmt));
    }
    cmds.push('Q');
    const out = spawnSync(bin, { input: cmds.join('\n') + '\n', encoding: 'utf8' }).stdout.split('\n');
    let o = 1, good = out[0] === 'init 1', why = '';
    for (let i = 0; i < expect.length && good; i++) { const got = []; while (o < out.length && out[o] !== '.') got.push(out[o++].slice(3).split(' ').map(Number)); o++; if (JSON.stringify(got) !== JSON.stringify(expect[i])) { good = false; why = 'event ' + i + ' C ' + JSON.stringify(got) + ' ref ' + JSON.stringify(expect[i]); } totalFx += got.length; }
    if (good) { const st = ref.state, want = ['S', ...st.vars, ...st.switches.map(x => +x), ...Array.from({ length: 32 }, (_, i) => +st.items.has(i)), st.score].join(' '); if (out[o] !== want) { good = false; why = 'state C ' + out[o] + ' ref ' + want; } }
    if (good) ok++; else { bad++; if (bad < 3) console.log('FAIL script ' + s + ': ' + why); }
}
console.log((bad ? 'FAIL' : 'PASS') + ' C interpreter matches the reference on ' + ok + '/' + scripts + ' random scripts (' + totalFx + ' effects compared)');
console.log('logic C diff: ' + ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
