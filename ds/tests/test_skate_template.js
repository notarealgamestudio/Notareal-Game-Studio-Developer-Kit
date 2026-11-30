// The skating template must always create the real skate engine. The old small-console fallback
// returned a generic side2d platformer and lost the requested console, so Play and Build opened a
// platformer instead of a skating game.
const T = require('../kit/nrtemplates.js'), A = require('../kit/nrarcade.js'), F = require('../kit/nrfit.js'),
    base = require('../examples/lakewood_run.json');
let pass = 0, fail = 0;
const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL', m)); };
const clone = o => JSON.parse(JSON.stringify(o));

for (const con of ['pc', 'ds', 'gba', 'gbc', 'gb', 'nes', 'snes', 'n64', 'psx', 'xbox']) {
    const r = T.apply('trick_sports', clone(base), { title: 'Skate Test', theme: 'city', levels: 2, seed: 7, console: con });
    const P = r.project;
    ok(r.engine === 'skate', con + ': template engine is skate, not ' + r.engine);
    ok(P.arcade && P.arcade.mode === 'skate', con + ': project has the skate game');
    ok(P.console === con, con + ': requested console kept (got ' + P.console + ')');
    ok(!P.kit || P.kit.engine !== 'side2d', con + ': no side2d kit left behind');
    let g, err = '';
    try { g = A.create(P.arcade.mode, P.arcade.cfg, { seed: 3 }); for (let i = 0; i < 90; i++) g.step({}); }
    catch (e) { err = e.message; }
    ok(!err && g && g.s && g.s.status, con + ': skate engine boots' + (err ? ' (' + err + ')' : ''));
    if (g) ok(g.P && Array.isArray(g.P.rails) && g.P.rails.length > 0, con + ': it is a skate park, not a platformer level');
}

// A project saved by the old fallback has genre 'skate', levels and no arcade game. Opening, playing
// or building it must repair it in place to the real engine.
const old = clone(base);
old.genre = 'skate';
old.console = 'gbc';
delete old.arcade;
ok(T.repair(old), 'old fallback project repaired');
ok(old.arcade && old.arcade.mode === 'skate', 'repaired project has the skate engine');
ok(old.console === 'gbc', 'repair keeps the selected console');
ok(old.levels && old.levels.length === base.levels.length, 'repair leaves the saved art and levels alone');

const plat = clone(base);
plat.genre = 'platformer';
delete plat.arcade;
ok(!T.repair(plat), 'an ordinary platformer is not turned into a skate game');

// Honest support: only DS and the PC/Xbox page have a skate build. The small consoles never claim one.
ok(F.supports('trick_sports', 'ds'), 'fit says DS can build skate');
ok(F.supports('trick_sports', 'pc'), 'fit says PC can build skate');
for (const con of ['gba', 'gbc', 'gb', 'nes', 'snes', 'n64', 'psx']) ok(!F.supports('trick_sports', con), 'fit does not claim ' + con + ' skate');
const runs = T.get('trick_sports').runs.join(' ');
for (const con of ['GBA', 'Game Boy', 'NES', 'PlayStation', 'Nintendo 64']) ok(!runs.includes(con), 'template runs do not promise ' + con);

console.log('skate template tests:', pass, 'passed,', fail, 'failed');
process.exit(fail ? 1 : 0);
