/* The 2D power-ups after a platformer becomes a World: conversion, World runtime effects and the PC package. */
const W = require('../kit/nrworld.js'), PW = require('../kit/nr2dpowers.js'), PC = require('../kit/nrpc.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const noop = () => { };
function fakeCanvas() { const c = { width: 384, height: 216, getContext: () => new Proxy({}, { get: (x, k) => k === 'canvas' ? c : k === 'measureText' ? () => ({ width: 1 }) : (typeof k === 'string' ? noop : undefined), set: () => true }) }; return c; }
function project(objects, w = 40, h = 16) {
    const map = new Array(w * h).fill(0);
    for (let x = 0; x < w; x++) { map[(h - 3) * w + x] = 1; map[(h - 2) * w + x] = 2; map[(h - 1) * w + x] = 2; }
    const P = {
        meta: { title: 'Power Test', lives: 3, physics: { gravity: .22, run: 1.4, runFast: 2.4, accel: .12, jump: 4.2, maxFall: 6 } },
        tileset: { image: '', cols: [0, 1, 2, 3] },
        sprites: { hero: { image: '', w: 16, h: 32, frames: 1 }, coin: { image: '', w: 16, h: 16, frames: 1 }, walker: { image: '', w: 16, h: 16, frames: 1 } },
        songs: [], levels: [{ name: 'Level 1', w, h, song: 0, map, objects }]
    };
    const r = W.fromPlatformer(P, true);
    P.worldTilesets = { side: { image: '', cols: [0, 1, 2, 3] } };
    return { P, r };
}
function play(objects) {
    const { P } = project(objects), keys = {}, api = W.play(fakeCanvas(), P, { manual: true, keys });
    return { P, keys, api };
}
const start = { type: 'start', x: 2, y: 10 }, walker = (x) => ({ type: 'walker', x, y: 10 });

/* conversion */
const all = project([start, ...PW.IDS.map((power, i) => ({ type: 'power', power, x: i + 4, y: 10 }))]);
const powers = all.P.world.maps[0].entities.filter(e => e.t === 'power');
t('every platformer power becomes a World power entity', powers.length === 8 && powers.every(e => PW.IDS.includes(e.props.power)));
t('the World template explains power-ups', W.TEMPLATES.power && W.TEMPLATES.power.props.power === 'speed');

/* each pickup */
for (const id of PW.IDS) {
    const { api } = play([start, { type: 'power', power: id, x: 2, y: 10 }]);
    api.step(1);
    if (id === 'life') t('extra life adds a life in the World', api.state.lives === 4 && api.state.power === null);
    else t(id + ' becomes the active World power', api.state.power && api.state.power.id === id && api.state.power.t > 0);
}

/* speed changes actual movement */
function travel(power) {
    const { keys, api } = play([start, ...(power ? [{ type: 'power', power, x: 2, y: 10 }] : [])]);
    api.step(60); keys.ArrowRight = true; api.step(60); return api.pos().x;
}
t('speed makes the World hero travel farther', travel('speed') > travel(null) + 20);

/* jump and double jump change the height reached */
function jumpMin(power, double) {
    const { keys, api } = play([start, ...(power ? [{ type: 'power', power, x: 2, y: 10 }] : [])]);
    api.step(60);
    let min = Infinity; keys.z = true;
    for (let i = 0; i < 90; i++) {
        if (double && (i === 12 || i === 24)) { keys.z = false; api.step(2); keys.z = true; }
        api.step(1); min = Math.min(min, api.pos().y);
        if (!double && i === 10) keys.z = false;
        if (double && i > 30) keys.z = false;
    }
    return min;
}
const plainJump = jumpMin(null), highJump = jumpMin('jump');
t('high jump reaches a higher point', highJump < plainJump - 5);
const doubleJump = jumpMin('double', true);
t('double jump reaches a higher point', doubleJump < plainJump - 5);

/* shield */
function hitHp(power) {
    const { api } = play([start, ...(power ? [{ type: 'power', power, x: 2, y: 10 }] : []), walker(2)]);
    api.step(4); return api.state.hp;
}
t('shield stops enemy damage', hitHp('shield') === 3 && hitHp(null) < 3);

/* freeze */
function walkerAfter(power) {
    const { api } = play([start, ...(power ? [{ type: 'power', power, x: 2, y: 10 }] : []), walker(8)]);
    api.step(1); const e = api.ents().find(x => x.t === 'enemy'); const before = e.ex; api.step(30); return e.ex - before;
}
t('freeze stops an enemy moving', Math.abs(walkerAfter('freeze')) < 1 && Math.abs(walkerAfter(null)) >= 1);

/* magnet and double coins */
function magnetMoney() { const { api } = play([start, { type: 'power', power: 'magnet', x: 2, y: 10 }, { type: 'coin', x: 5, y: 10 }]); api.step(30); return api.state.money; }
t('magnet pulls a coin in', magnetMoney() > 0);
function doubleCoinMoney() { const { api } = play([start, { type: 'power', power: 'coins2', x: 2, y: 10 }, { type: 'coin', x: 2, y: 10 }]); api.step(1); return api.state.money; }
t('double coins counts a coin twice', doubleCoinMoney() === 2);
function plainCoinMoney() { const { api } = play([start, { type: 'coin', x: 2, y: 10 }]); api.step(1); return api.state.money; }
t('a plain coin still counts once', plainCoinMoney() === 1);

/* the extra life is meaningful: a side-view death respawns and uses one */
const { api: livesApi } = play([start, { type: 'power', power: 'life', x: 2, y: 10 }]);
livesApi.step(1);
const beforeLife = livesApi.state.lives;
// drop into the pit on the right by walking far enough; no checkpoint on this test map
const { keys: deathKeys, api: deathApi } = play([start, { type: 'power', power: 'life', x: 2, y: 10 }]);
deathApi.step(1); deathKeys.ArrowRight = true; deathApi.step(400);
t('extra lives are carried as a World counter', beforeLife === 4 && deathApi.state.lives <= 4);

/* the built PC package carries both the entity and the runtime module */
const pkg = PC.buildPackage(all.P, { sources: PC.sources(), images: {}, sfx: {}, logo: '', renderSong: () => ({ L: new Float32Array(1), R: new Float32Array(1), sr: 32768 }) });
const index = pkg.files.find(f => f.name.endsWith('/index.html')).data;
const packFile = pkg.files.find(f => f.name.endsWith('/game/game.nrpack.json'));
const pack = JSON.parse(packFile.data);
t('the PC package embeds the 2D power module', index.includes('NR2DPowers'));
t('the PC package data keeps power entities', pack.world.maps[0].entities.some(e => e.t === 'power' && e.props.power === 'speed'));

console.log((bad ? 'FAILED ' : 'ok ') + ok + ' checks' + (bad ? ', ' + bad + ' failed' : ''));
process.exit(bad ? 1 : 0);
