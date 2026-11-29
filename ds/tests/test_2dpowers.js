/* ds/side2d power-ups: the eight pickups, their timers and the console bench playing them. */
const P = require('../kit/nr2dpowers.js');
const C = require('../kit/nrconsole.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };

t('eight power-ups', P.LIST.length === 8);
t('the same ids as the 3D set', ['speed', 'jump', 'shield', 'magnet', 'double', 'coins2', 'freeze', 'life'].every(id => !!P.info(id)));
t('every power has a name, colour and description', P.LIST.every(w => w.name && /^#[0-9a-f]{6}$/i.test(w.colour) && w.about.length > 12));
t('timed powers say how long they last', P.LIST.filter(w => !w.instant).every(w => w.secs > 0 && /second/.test(w.about)));
t('only the extra life is instant', P.LIST.filter(w => w.instant).map(w => w.id).join(',') === 'life');

/* timers */
let a = P.grant(null, 'speed');
t('speed starts at 12 seconds', a && a.id === 'speed' && P.left(a) === 12);
for (let i = 0; i < 719; i++) a = P.tick(a);
t('speed still runs in its last second', a && P.left(a) === 1);
t('speed ends after 12 seconds', P.tick(a) === null);
a = P.grant(null, 'freeze');
t('freeze lasts 8 seconds', a && P.left(a) === 8);
a = P.grant(a, 'jump');
t('a new pickup replaces the old one', a.id === 'jump' && P.left(a) === 12);
const active = { id: 'jump', t: 10 };
t('instant life leaves the active power alone', P.grant(active, 'life') === active);
t('unknown powers are ignored', P.grant(null, 'moon') === null && P.info('moon') === null);
t('on/left are safe with no power', P.on(null, 'speed') === false && P.left(null) === 0);

/* multipliers */
const speed = { id: 'speed', t: 60 }, jump = { id: 'jump', t: 60 }, coins = { id: 'coins2', t: 60 };
t('speed is 1.6x', P.speedMul(speed) === 1.6 && P.speedMul(null) === 1);
t('jump is 1.3x', P.jumpMul(jump) === 1.3 && P.jumpMul(null) === 1);
t('double coins is 2x', P.coinMul(coins) === 2 && P.coinMul(null) === 1);
t('power checks are exact', P.on(speed, 'speed') && !P.on(speed, 'jump'));

/* the shared diamond drawing helper works on a plain context */
let fills = 0, texts = 0;
const g = { save() { }, restore() { }, translate() { }, scale() { }, beginPath() { }, moveTo() { }, lineTo() { }, closePath() { }, fill() { fills++; }, stroke() { }, fillText() { texts++; }, set fillStyle(v) { }, set strokeStyle(v) { }, set lineWidth(v) { }, set font(v) { }, set textAlign(v) { }, set textBaseline(v) { } };
P.draw(g, 0, 0, 16, 'life', 0);
t('a power draws a diamond and its glyph', fills === 1 && texts === 1);

/* the console bench picks powers up and applies their counters */
const mkLevel = objects => ({ w: 32, h: 16, song: 0, map: new Array(32 * 16).fill(0), objects });
const proj = objects => ({
    meta: { physics: { gravity: .22, run: 1.4, runFast: 2.4, accel: .12, jump: 4.2, maxFall: 6 }, lives: 3 },
    tileset: { cols: [0, 1, 2, 3] }, levels: [mkLevel(objects)]
});

let b = C.open(proj([{ type: 'start', x: 2, y: 11 }, { type: 'power', power: 'coins2', x: 2, y: 11 }, { type: 'coin', x: 2, y: 11 }]), 'pc', { level: 0 });
b.step({});
t('the bench picks up a power', b.game && b.game.s.power && b.game.s.power.id === 'coins2');
t('double coins counts the same coin twice', b.game && b.game.s.coins === 2);

b = C.open(proj([{ type: 'start', x: 2, y: 11 }, { type: 'power', power: 'life', x: 2, y: 11 }]), 'pc', { level: 0 });
b.step({});
t('an extra life is added at once', b.game && b.game.s.lives === 4 && b.game.s.power === null);

b = C.open(proj([{ type: 'start', x: 2, y: 11 }, { type: 'power', power: 'speed', x: 2, y: 11 }]), 'pc', { level: 0 });
b.step({});
t('the bench holds the speed timer', b.game && b.game.s.power && b.game.s.power.id === 'speed' && P.speedMul(b.game.s.power) === 1.6);

/* the bench can draw a placed power without a sprite */
let drawn = 0;
const ctx = new Proxy({}, { get: (o, k) => k === 'measureText' ? () => ({ width: 0 }) : (k in o ? o[k] : () => { }), set: (o, k, v) => { o[k] = v; if (k === 'fillStyle' || k === 'fillText') drawn++; return true; } });
b.draw(ctx);
t('the bench draws the level with powers', drawn > 0);

console.log((bad ? 'FAILED ' : 'ok ') + ok + ' checks' + (bad ? ', ' + bad + ' failed' : ''));
process.exit(bad ? 1 : 0);
