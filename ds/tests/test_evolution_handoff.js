/* The cleared Stage I cell becomes the Stage II creature: the editor mapping, the engine mapping and the SPOR
 * bytes must all agree on its name, colour and shape. */
const fs = require('fs'), cp = require('child_process'), path = require('path'), os = require('os');
const Cell = require('../kit/nrcell.js'), Spore = require('../kit/nrspore.js');
let pass = 0, fail = 0;
const ck = (n, ok, why) => { if (ok) pass++; else { fail++; console.log('FAIL', n + (why ? ': ' + why : '')); } };
const eq = (a, b, m) => ck(m || 'equal', a === b, 'expected ' + b + ', got ' + a);
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'evo-'));
const exe = path.join(tmp, 'evolve_dump'), rom = path.join(tmp, 'spore_dump');
const src = path.join(__dirname, '../engine/godsim/source');
cp.execFileSync('cc', ['-std=c99', '-Wall', '-Wextra', '-Werror', '-I', src,
    path.join(src, 'cell.c'), path.join(src, 'evolve.c'), path.join(__dirname, 'evolve_dump.c'), '-o', exe]);
cp.execFileSync('cc', ['-std=c99', '-Wall', '-Wextra', '-Werror', '-I', src,
    path.join(src, 'spore.c'), path.join(__dirname, 'spore_dump.c'), '-o', rom]);

function engineLook(build, mode) {
    const f = path.join(tmp, 'cell.bin');
    fs.writeFileSync(f, Buffer.from(Cell.pack(mode ? { mode } : {}, build)));
    return JSON.parse(cp.execFileSync(exe, [f]).toString());
}
function unpackSpore(bytes) {
    const f = path.join(tmp, 'spor.bin');
    fs.writeFileSync(f, Buffer.from(bytes));
    return JSON.parse(cp.execFileSync(rom, [f]).toString());
}

/* ---- the mapping, on real CELL bytes ---- */
const cases = [
    { why: 'the default cell (flagellum + filter, pale)', build: Cell.defaultBuild('cell') },
    { why: 'a jaw hunter', build: { name: 'REEF TOOTH', color: 4, pattern: 0, parts: [{ id: 'flagellum' }, { id: 'jaw' }] } },
    { why: 'an armoured grazer', build: { name: 'STONE GRAZER', color: 6, pattern: 2, parts: [{ id: 'filter' }, { id: 'shell' }] } },
    { why: 'an electric hunter', build: { name: 'SPARK HUNTER', color: 5, pattern: 1, parts: [{ id: 'flagellum' }, { id: 'shock' }] } },
    { why: 'a sensing swimmer', build: { name: 'DEEP LISTENER', color: 3, pattern: 0, parts: [{ id: 'filter' }, { id: 'antenna' }] } },
    { why: 'an eyespotted swimmer', build: { name: 'LIGHT CHASER', color: 1, pattern: 3, parts: [{ id: 'cilia' }, { id: 'filter' }, { id: 'eyespot' }] } },
    { why: 'a plain frilled swimmer', build: { name: 'SOFT BODY', color: 7, pattern: 0, parts: [{ id: 'cilia' }, { id: 'filter' }, { id: 'frill' }] } },
    { why: 'a nudibranch (jaw + frill)', build: Cell.defaultBuild('nudibranch') }
];
for (const c of cases) {
    const js = Spore.fromCell(c.build, Cell.PALETTE), eng = engineLook(c.build);
    ck('engine reads the cell bytes: ' + c.why, eng.rc === 0);
    eq(eng.name, js.name, c.why + ': name');
    eq(eng.body, Spore.BODIES.indexOf(js.body), c.why + ': body plan');
    eq(eng.color.join(','), js.color.slice(1).match(/../g).map(h => parseInt(h, 16)).join(','), c.why + ': palette colour');
}
ck('a hunter cell becomes a brute', Spore.fromCell(cases[1].build, Cell.PALETTE).body === 'brute');
ck('a grazer with a shell becomes a brute', Spore.fromCell(cases[2].build, Cell.PALETTE).body === 'brute');
ck('a sensing swimmer becomes a bird', Spore.fromCell(cases[4].build, Cell.PALETTE).body === 'bird');
ck('a plain swimmer stays a quadruped', Spore.fromCell(cases[6].build, Cell.PALETTE).body === 'quadruped');

/* the humanoid mode already grew a body, and the engine and editor agree on the biped */
const humanBuild = Cell.defaultBuild('humanoid');
const jsHuman = Spore.fromCell(humanBuild, Cell.PALETTE, 'humanoid'), engHuman = engineLook(humanBuild, 'humanoid');
eq(jsHuman.body, 'biped', 'a humanoid clear walks out as a biped');
eq(engHuman.body, 0, 'the engine unpacks the humanoid body plan');
eq(engHuman.name, jsHuman.name, 'the humanoid creature name agrees');
eq(Spore.fromCell(humanBuild, Cell.PALETTE, 1).body, 'biped', 'the numeric mode works too');
ck('a humanoid is not a brute even with a jaw', Spore.fromCell({ name: 'X', color: 0, parts: [{ id: 'jaw' }] }, Cell.PALETTE, 'humanoid').body === 'biped');
ck('the name is carried unchanged', Spore.fromCell(cases[2].build, Cell.PALETTE).name === 'STONE GRAZER');
ck('the palette colour is carried', Spore.fromCell(cases[3].build, Cell.PALETTE).color === '#60d8e2');

/* ---- the project hand-off ---- */
const cleared = { build: cases[1].build, cleared: true };
const P = { cell: cleared };
const before = Spore.defaultProject().stages.creature;
eq(before.playerName, 'You', 'the creature starts as the stage default');
const look = Spore.carryFromProject(P);
ck('a cleared cell is carried into the project', !!look);
const st = P.spore.stages.creature;
eq(st.playerName, 'REEF TOOTH', 'carried name');
eq(st.playerColor, '#d6804e', 'carried colour');
eq(st.playerBody, 'brute', 'carried body');
ck('the carry is recorded so it is not applied twice', st.carriedFrom === look.signature && st.carried && st.carried.body === 'brute');
const snapshot = JSON.stringify(st);
Spore.carryFromProject(P);
eq(JSON.stringify(P.spore.stages.creature), snapshot, 'a second pass changes nothing');

/* an editor edit of the creature stays until the cell itself changes */
P.spore.stages.creature.playerName = 'MY OWN NAME';
Spore.carryFromProject(P);
eq(P.spore.stages.creature.playerName, 'MY OWN NAME', 'a manual rename is kept');
P.cell.build.name = 'REEF TOOTH II';
Spore.carryFromProject(P);
eq(P.spore.stages.creature.playerName, 'REEF TOOTH II', 'a rebuilt cell is carried again');
const repaired = Spore.project(P.spore).stages.creature;
eq(repaired.playerName, 'REEF TOOTH II', 'the carried look survives a project repair');
ck(repaired.carried && repaired.carriedFrom, 'the carry record survives a project repair');

/* a humanoid run carries its biped body into Stage II */
const H = { cell: { build: humanBuild, mode: 'humanoid', cleared: true } };
Spore.carryFromProject(H);
eq(H.spore.stages.creature.playerName, 'HUMAN SPERM', 'the humanoid name is carried');
eq(H.spore.stages.creature.playerBody, 'biped', 'the humanoid biped is carried');
fs.writeFileSync(path.join(tmp, 'h.bin'), Buffer.from(Spore.pack(H.spore)));
const packedH = JSON.parse(cp.execFileSync(rom, [path.join(tmp, 'h.bin')]).toString());
eq(packedH.stages[0].playerBody, 0, 'the packed humanoid creature starts as a biped');
eq(packedH.stages[0].player, 'HUMAN SPERM', 'the packed humanoid creature keeps its name');

/* not cleared: nothing moves */
const Q = { cell: { build: cases[1].build, cleared: false } };
eq(Spore.carryFromProject(Q), null, 'an uncleared cell is not carried');
ck(!Q.spore, 'an uncleared run does not create a stage project');
const R = { cell: { build: cases[1].build, cleared: true } };
Spore.carryFromProject(R);
R.cell.cleared = false;
const kept = R.spore.stages.creature.playerName;
Spore.carryFromProject(R);
eq(R.spore.stages.creature.playerName, kept, 'losing the cleared flag does not undo a carry');

/* ---- the packed SPOR bytes carry the same creature into the engine ---- */
const packed = unpackSpore(Spore.pack(P.spore));
ck('the carried creature is in the packed stage data', packed.rc === 0);
eq(packed.stages[0].player, 'REEF TOOTH II', 'the engine unpacks the carried name');
eq(packed.stages[0].playerBody, Spore.BODIES.indexOf('brute'), 'the engine unpacks the carried body');
eq(packed.stages[0].playerColor.join(','), '214,128,78', 'the engine unpacks the carried colour');

/* the other stages keep their own defaults */
eq(packed.stages[1].player, 'You', 'the tribe stage still starts with the stage default');
eq(packed.stages[0].name, P.spore.stages.creature.name, 'the stage name itself is untouched by the carry');

console.log(pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
