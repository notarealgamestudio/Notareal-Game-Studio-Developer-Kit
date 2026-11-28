// Every game type can be built on the Timeline: NRTimeline.forProject gives each engine its own section,
// the palette offers it, and the result validates on the console that game runs on.
global.window = global;
const T = require('../kit/nrtimeline.js');
let f = 0; const ck = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) f++; };
const STORY = new Set(['title', 'loading', 'cutscene', 'dialogue', 'menu', 'credits', 'transition']);

function project(P, engine, label, want, con) {
    const tl = T.forProject(P, engine), game = tl.filter(s => !STORY.has(s.type));
    const got = game.map(s => s.type + (s.mode ? ':' + s.mode : '')).join(' + ') || 'NOTHING';
    ck(game.length > 0 && (!want || got.indexOf(want) === 0), label + ' -> ' + got);
    const v = T.validate(Object.assign({}, P, { timeline: tl }), con || P.console || 'pc');
    ck(v.ok, label + ' timeline validates' + (v.errors.length ? ': ' + v.errors.join(' | ') : ''));
    return tl;
}

const L3 = () => [{ name: 'One' }, { name: 'Two' }, { name: 'Three' }];
project({ levels: L3() }, 'side2d', 'platformer (levels)', 'level');
project({ levels: L3(), miniMode: 'race' }, 'race', 'racing (tracks)', 'race');
project({ levels: L3(), console: 'ds', arcade: { mode: 'race', cfg: {} } }, 'race', 'racing on the DS (arcade engine)', 'arcade:race', 'ds');
project({ levels: L3(), console: 'n64' }, 'fps3d', 'first-person mazes (N64)', 'fps', 'n64');
project({ arcade: { mode: 'shmup', cfg: {} } }, 'arcade', 'shoot-em-up', 'arcade:shmup');
project({ arcade: { mode: 'skate', cfg: {} } }, 'skate', 'skateboarding', 'arcade:skate');
project({ world: { maps: [{ id: 'town', name: 'Town' }] } }, 'world', 'open world (PC)', 'world');
project({ console: 'gba', world: { maps: [{ id: 'town', name: 'Town' }] } }, 'rpgmini', 'RPG ROM (GBA)', 'world', 'gba');
project({ console: 'nes', world: { maps: [{ id: 'cave', name: 'Cave' }] } }, 'rpgmini', 'RPG ROM (NES)', 'world', 'nes');
project({ puzzle: { mode: 'match3' } }, 'puzzle', 'match-3 puzzle', 'puzzle');
project({ fight: { title: 'Main event' } }, 'fight', 'fighting / wrestling', 'fight');
project({ sigil: {} }, 'music', 'rhythm / music maker (PC)', 'sigil');
project({ console: 'ds', sigil: {} }, 'music', 'rhythm set (DS ROM)', 'sigil', 'ds');
project({ console: 'ds', bracelet: {} }, 'bracelet', 'bracelet shop (DS ROM)', 'bracelet', 'ds');
project({ console: 'ds', godsim: {} }, 'godsim', 'Cosmos Keeper (DS ROM)', 'godsim', 'ds');
project({ sigil: {} }, 'music', 'rhythm set ignores an arcade mode it does not own', 'sigil');
project({ console: 'n64', fight: { title: 'Main event' } }, 'fight', 'wrestling match (N64 engine)', 'fight', 'n64');
project({ console: 'n64', arcade: { mode: 'combat', cfg: {} } }, 'arcade', 'vehicle combat (N64)', 'arcade:combat', 'n64');
project({ console: 'snes', levels: L3(), arcade: { mode: 'race', cfg: {} } }, 'race', 'Mode 7 kart (SNES)', 'arcade:race', 'snes');

// story sections keep their place around the game
const withStory = T.forProject({ cutscenes: [{ when: 'intro', text: 'Hi' }, { when: 'ending', text: 'Bye' }], sigil: {} }, 'music');
ck(withStory[0].type === 'cutscene' && withStory[withStory.length - 1].type === 'cutscene', 'intro and ending wrap the game section');

// an empty project falls back to nothing rather than inventing a game
ck(T.forProject({}, null).length === 0, 'an empty project has no invented section');
ck(T.forProject({ levels: L3() }, null)[0].type === 'level', 'the engine can be detected from the project');

// the palette offers the engine-specific sections
const pal = T.palette().map(p => p.type);
ck(pal.includes('sigil') && pal.includes('bracelet') && pal.includes('godsim'), 'palette has rhythm, bracelet shop and god sim');
ck(['sigil', 'bracelet', 'godsim'].every(t => T.TYPES[t] && T.COLORS[T.TYPES[t].group]), 'new step types have a label, icon and colour');

// every step type a game can use is allowed on PC
const fams = new Set(Object.values(T.TYPES).map(t => t.family));
ck([...fams].every(fm => T.CAN.pc.includes(fm)), 'PC accepts every section family');

// the DS builds these engines as ROMs, so its timeline accepts them
ck(['music', 'bracelet', 'godsim'].every(fm => T.CAN.ds.includes(fm)), 'DS accepts rhythm, bracelet and god sim');

// a mixed timeline is still refused on a console that builds one engine per ROM, and accepted on PC
const mixed = [{ id: 'a', type: 'level', title: 'L', level: 0, onWin: 'next', onLose: 'retry' },
    { id: 'b', type: 'fight', title: 'F', onWin: 'next', onLose: 'retry' }];
ck(!T.validate({ levels: L3(), timeline: mixed, console: 'gba' }, 'gba').ok, 'a mixed timeline is still refused on the GBA');
ck(T.validate({ levels: L3(), timeline: mixed, console: 'pc' }, 'pc').ok, 'the same mixed timeline is fine on PC');

// the editor really uses the builder: new games and the Timeline tab both call it
const fs = require('fs');
const tplSrc = fs.readFileSync(__dirname + '/../editor/editor_templates.js', 'utf8');
const tabSrc = fs.readFileSync(__dirname + '/../editor/editor_timeline.js', 'utf8');
ck(/function tplTimeline[\s\S]{0,600}forProject/.test(tplSrc), 'every new game seeds its timeline from NRTimeline.forProject');
ck(/forProject\(P\)/.test(tabSrc), 'the Timeline tab seeds any project from NRTimeline.forProject');

console.log(f ? 'test_timeline_types: ' + f + ' FAILED' : 'test_timeline_types: OK');
process.exit(f ? 1 : 0);
