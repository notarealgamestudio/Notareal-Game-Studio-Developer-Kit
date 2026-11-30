/* The studio AI's knowledge: console limits, known fixes, game-design primer, every game type, themes,
   progression models, modes, glossary and the work record. */
const K = require('../kit/nrknowledge.js');
const GENRES = require('../presets/genres.json').types;
let ok = 0, bad = 0;
const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };

for (const id of ['ds', 'snes', 'gba', 'gbc', 'gb', 'nes', 'psx', 'n64', 'pc']) {
    const c = K.CONSOLES[id];
    t(id + ' complete', c && c.cpu && c.screen && c.ram && c.gfx && c.sound && c.input && c.notes);
}
t('fix count', K.FIXES.length >= 30);
t('unique fix ids', new Set(K.FIXES.map(f => f.id)).size === K.FIXES.length);
t('every fix complete', K.FIXES.every(f => f.symptom && f.cause && f.fix && f.con.length));
t('gb sprites', K.lookup('sprites invisible on game boy', 'gbc')[0].fix.id === 'gbc-oam-overwritten');
t('nes variables', K.lookup('variables reset randomly', 'nes')[0].fix.id === 'nes-bss-sram');
t('gba hang', K.lookup('hangs at start after patched', 'gba')[0].fix.id === 'gba-const-fold');
t('ds touch', K.lookup('touch tap not responding', 'ds')[0].fix.id === 'ds-touch-none');
t('console filter', !K.lookup('mirroring scroll wrap', 'snes').some(h => h.fix.con.length === 1 && h.fix.con[0] === 'nes'));
t('context text', /Nintendo DS/.test(K.context('ds', 'no sound')) && /Fix:/.test(K.context('ds', 'no sound')));
const P = {};
K.record(P, { con: ['ds'], symptom: 'zebra stripes flicker on boot', fix: 'use 32x32 palette' });
t('record found', K.lookup('zebra stripes', 'ds', P.knowledge)[0].fix.src === 'user');

/* ---- design library ---- */
t('design library loaded', !!(K.GAME && K.GAME.basics && K.GAME.genres));
t('every game type has a blueprint', GENRES.length === K.gameIds().length && GENRES.every(g => K.genre(g.id)));
t('blueprint ids match genres.json', K.gameIds().every(id => GENRES.some(g => g.id === id)));
t('every blueprint has a complete design', K.gameIds().every(id => {
    const g = K.genre(id);
    return g && g.core_loop && g.goal && g.fail && g.progression && g.session && g.curve && g.units
        && Array.isArray(g.options) && g.options.length >= 6 && Array.isArray(g.themes) && g.themes.length
        && Array.isArray(g.signature_moments) && g.onboarding && g.ending && g.avoid;
}));
t('every blueprint theme exists', K.gameIds().every(id => K.genre(id).themes.every(th => K.theme(th))));
t('at least 18 common themes', K.GAME.themes.length >= 18);
t('every theme is complete', K.GAME.themes.every(th => th.id && th.name && th.planner_theme && th.mood && th.palette.length && th.motifs.length && th.hazards.length && th.enemies.length && th.music.length && th.mechanics.length && th.story_hooks.length && th.avoid));
t('planner themes are supported by the builder', K.GAME.themes.every(th => ['forest', 'castle', 'space', 'cave', 'city', 'ice', 'fire', 'ocean', 'desert', 'factory'].includes(th.planner_theme)));
t('at least 12 progression models', K.GAME.progression_models.length >= 12);
t('every progression model is complete', K.GAME.progression_models.every(p => p.id && p.name && p.structure && p.pacing && p.difficulty && p.content_unit && p.best_for.length && p.watch_out));
t('basics cover loop, feedback, fairness and scope', K.GAME.basics.core_loop && K.GAME.basics.feedback.length && K.GAME.basics.fairness.length && K.GAME.basics.scope.length);
t('glossary and modes are present', K.GAME.glossary.length >= 15 && K.GAME.modes.length >= 8);

/* ---- retrieval and work record ---- */
const farm = K.gameContext('make a farm game with seasons and a shop', 'farm_sim');
t('farm blueprint retrieved', /Farm \/ life sim/.test(farm) && /seasons/i.test(farm) && /Options/i.test(farm));
const haunted = K.gameContext('design a haunted lighthouse with ghosts and storms');
t('theme retrieved from a description', /Haunted/i.test(haunted) && /lighthouse keeper|ghost/i.test(haunted));
const progress = K.gameContext('how should a platformer progress and get harder');
t('progression model retrieved', /Progression model/i.test(progress) && /difficulty/i.test(progress));
t('unknown genre does not crash', typeof K.gameContext('a game about nothing in particular') === 'string');
t('game brief counts the library', K.gameBrief().genres === GENRES.length && K.gameBrief().themes >= 18);
t('work record loaded', K.WORKLOG.length >= 1 && K.WORKLOG[0].title && K.WORKLOG[0].approach.length && K.WORKLOG[0].verification.length);
const work = K.workContext('how was the Moonlight map and item editing built');
t('work record retrieves the Moonlight job', /Moonlight Holler/.test(work) && /0x416D8/.test(work) && /PyBoy/.test(work));
t('work record states the toolchain limit', /toolchain|GBDK|SDCC/i.test(work));
const generalWork = K.workContext('design a space shooter with lasers');
t('general work context stays short', /Latest studio work/.test(generalWork) && generalWork.length < 320);
const allWork = K.workContext('show all work history', { all: true });
t('work record can list every entry', /work record/i.test(allWork) && /Moonlight Holler/.test(allWork));

console.log('knowledge tests', ok, 'pass', bad, 'fail');
process.exit(bad ? 1 : 0);
