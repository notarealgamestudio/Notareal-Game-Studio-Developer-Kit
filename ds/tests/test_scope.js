/* Every template must land in a workspace that contains its own editor, and engines must not carry tools that mean nothing to them. */
const fs = require('fs'), T = require('../kit/nrtemplates.js'), S = require('../kit/nrscope.js');
const src = fs.readFileSync(__dirname + '/test_templates.js', 'utf8'), base = eval('(' + src.match(/const base = (\{[\s\S]*?\n\});\n/)[1] + ')');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL', m); } };
const twoD = new Set(['platformer', 'puzzle_platformer', 'runner', 'collectathon2d', 'kids_first']);
for (const t of T.all()) for (const c of ['pc', 'xbox', 'ds', 'snes', 'gb', 'gbc', 'gba', 'nes', 'n64', 'psx']) {
    const r = T.apply(t.id, JSON.parse(JSON.stringify(base)), { console: c, title: t.name, theme: 'forest', levels: 2, seed: 5 }), P = r.project; if (r.engine === 'world' && !P.world) P.world = { maps: [{}] }; const e = S.engine(P);
    ok(!!e, t.id + '/' + c + ' has an engine (' + e + ')');
    ok(S.show(P, r.tab), t.id + '/' + c + ' opens a tab (' + r.tab + ') its workspace shows (engine ' + e + ')');
    if (!twoD.has(t.id) && !/rac|kart|shooter_fps/.test(t.id)) ok(r.tab !== 'level', t.id + '/' + c + ' is not sent to the 2D platformer editor');
    if (e && e !== 'side2d' && e !== 'fps') ok(!(S.tabs(P) || new Set()).has('level') || /race2d/.test(e), t.id + '/' + c + ' workspace has no 2D level editor');
    if (c === 'n64' && /racing/.test(t.id)) ok(r.tab === 'cruise', t.id + ' on N64 is Get Away Drivers');
}
ok(!S.hasCharacters({ moonlight: {} }) && !S.hasCharacters({ godsim: {} }) && !S.hasCharacters({ race: { n64: {} } }), 'moonlight, god sim and cruise have no character editor');
ok(S.show(null, 'level') && S.show({ moonlight: {} }, 'timeline') && !S.show({ moonlight: {} }, 'chars') && !S.show({ godsim: {} }, 'level'), 'filter rules');
console.log('scope: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
