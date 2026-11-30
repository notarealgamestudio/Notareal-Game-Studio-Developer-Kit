/* The AI's tool loop must actually see the design library and work record, not just have them on disk. */
const T = require('../kit/nrtools.js');
const K = require('../kit/nrknowledge.js');
const GENRES = require('../presets/genres.json').types;
let ok = 0, bad = 0;
const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };
const ctx = {
    P: () => null,
    codedb: () => [],
    measured: () => ({}),
    scans: () => ({ games: {} }),
    catalog: () => [],
    refs: () => ({}),
    hooks: {}
};

const farm = T.retrieve(ctx, 'design a farm game with seasons, animals and a shop');
t('retrieval includes the farm blueprint', /Farm \/ life sim/.test(farm) && /seasons/i.test(farm));
t('retrieval includes design options', /Options for this type/i.test(farm));
t('retrieval includes design basics', /Design basics/i.test(farm));

const spooky = T.retrieve(ctx, 'design a haunted lighthouse game with storms and ghosts');
t('theme is not lost to the word design', /Haunted/i.test(spooky) && !/Crafting \/ jewelry life sim/.test(spooky));
t('unmatched type does not dump every id', !/Game types in the library: platformer, puzzle_platformer/.test(spooky));

const work = T.retrieve(ctx, 'how was the Moonlight map and item editing built');
t('retrieval includes the work record', /Studio work record/i.test(work) && /Moonlight Holler/.test(work));
t('work record keeps the real offsets and method', /0x416D8/.test(work) && /PyBoy/.test(work));
t('work record keeps the toolchain limit', /GBDK|SDCC|toolchain/i.test(work));

const list = T.run('game_knowledge', { topic: 'genres' }, ctx);
t('game_knowledge lists every type', list.ok && new RegExp(String(GENRES.length) + ' game types').test(list.msg));
const one = T.run('game_knowledge', { topic: 'genre', id: 'platformer' }, ctx);
t('game_knowledge returns one full blueprint', one.ok && /Core loop/i.test(one.msg) && /Options/i.test(one.msg) && one.data && one.data.progression);
const themes = T.run('game_knowledge', { topic: 'themes' }, ctx);
t('game_knowledge lists themes', themes.ok && /Haunted/i.test(themes.msg));
const models = T.run('game_knowledge', { topic: 'progression' }, ctx);
t('game_knowledge lists progression models', models.ok && /Linear stages/i.test(models.msg));
const log = T.run('game_knowledge', { topic: 'worklog' }, ctx);
t('game_knowledge lists the work record', log.ok && /Moonlight Holler/.test(log.msg));
const detail = T.run('game_knowledge', { topic: 'worklog', id: 'moonlight' }, ctx);
t('game_knowledge returns the work detail', detail.ok && /0x416D8/.test(detail.msg) && /PyBoy/.test(detail.msg));

const prompt = T.step_prompt('design a spooky farm game', ctx, []);
t('step prompt carries the guide', /Game design library/.test(prompt));
t('step prompt carries the design context', /Farm \/ life sim|Haunted|Design basics/i.test(prompt));
t('design library has every game type', Object.keys(K.GAME.genres).length === GENRES.length);

console.log(ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
