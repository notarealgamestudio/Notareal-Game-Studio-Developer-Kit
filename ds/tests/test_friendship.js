// DS-vs-JS score parity for Friendship Bracelets (FB-3): the 20 designs scored inside the DS ROM by
// fb_dbg_score_test() (fixture: tests/data/friendship_scores_c.json, dumped by tools/fb_bot.py --scenario scores)
// must give the same quality, fair price, labor minutes and pattern as the browser game's nrlife.js evaluation.
const NRLife = require('../kit/nrlife.js'), LD = require('../kit/nrlife_data.js'), fs = require('fs');
let ok = 0, bad = 0; const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };
const fixture = JSON.parse(fs.readFileSync(__dirname + '/data/friendship_scores_c.json', 'utf8'));
const TIDS = ['friend', 'beaded', 'anklet', 'necklace', 'keychain', 'charm', 'layered', 'earrings', 'ring', 'wirestone', 'namejewel', 'mixed', 'silver', 'goldpiece', 'gemset', 'luxbrace', 'designer', 'resin', 'phone', 'customcut'];
const POOL = ['plastic_pink', 'plastic_white', 'plastic_sky', 'glass_yellow', 'glass_teal', 'wood_brown', 'clay_red', 'letter_M', 'letter_A', 'letter_Y', 'pony_purple', 'faceted_teal'];
const G = NRLife.create({}, 7), A = G.api, W = G.world;
t('fixture has 20 ROM cases', fixture.length === 20);
t('ROM types and JS types both cover the 20 design types', TIDS.every(id => W.types ? !!W.types.find(x => x.id === id) : !!LD.TYPES.find(x => x.id === id)));
for (let k = 0; k < 20; k++) {
    const T = LD.TYPES.find(x => x.id === TIDS[k]);
    const s0 = Math.min(T.slots[0], T.slots[1]), s1 = Math.max(T.slots[0], T.slots[1]);
    const len = Math.max(3, Math.min(32, Math.floor((s0 + s1 + 1) / 2)));
    const slots = [];
    for (let i = 0; i < len; i++) {
        const a = k % 12, b = (k + 3) % 12; let p;
        if (k % 4 === 0) p = (i & 1) ? b : a;
        else if (k % 4 === 1) p = (k + i) % 12;
        else if (k % 4 === 2) p = i < 3 ? 7 + i : (k + i) % 12;
        else p = (k + (i < len / 2 ? i : len - 1 - i)) % 12;
        slots.push(POOL[p]);
    }
    const d = { type: TIDS[k], slots, cord: 'cotton_pink', clasp: LD.CLASPS[k % LD.CLASPS.length].id, name: 'c' + k };
    const ev = A.eval(d), c = fixture[k];
    t('case ' + k + ' (' + TIDS[k] + ') quality ' + ev.quality + ' == ROM ' + c.q, ev.quality === c.q);
    t('case ' + k + ' fair $' + ev.fair.toFixed(2) + ' == ROM $' + (c.fair / 100).toFixed(2), Math.round(ev.fair * 100) === c.fair);
    t('case ' + k + ' labor ' + ev.labor + ' == ROM ' + c.labor, ev.labor === c.labor);
    t('case ' + k + ' pattern "' + ev.pattern + '" == ROM "' + c.pat + '"', ev.pattern === c.pat);
}
console.log('test_friendship: ' + ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
