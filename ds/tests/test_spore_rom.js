/* Stages II-V on the DS: kit/nrspore.js SPOR section <-> the engine's spore_unpack (compiled with the host cc and run for real). */
const fs = require('fs'), cp = require('child_process'), path = require('path'), os = require('os');
const S = require('../kit/nrspore.js');
let pass = 0, fail = 0;
const ck = (n, ok) => { if (ok) pass++; else { fail++; console.log('FAIL', n); } };
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'spor-')), exe = path.join(tmp, 'dump');
cp.execFileSync('cc', ['-std=c99', '-Wall', '-Wextra', '-Werror', '-I', path.join(__dirname, '../engine/godsim/source'),
    path.join(__dirname, '../engine/godsim/source/spore.c'), path.join(__dirname, 'spore_dump.c'), '-o', exe]);
const run = bytes => {
    const f = path.join(tmp, 'sec.bin'); fs.writeFileSync(f, Buffer.from(bytes));
    return JSON.parse(cp.execFileSync(exe, [f]).toString());
};
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const hex = h => { const m = /^#([0-9a-f]{2})([0-9a-f]{2})([0-9a-f]{2})$/i.exec(h); return [parseInt(m[1], 16), parseInt(m[2], 16), parseInt(m[3], 16)]; };

/* the default project, stage for stage, place for place, reply for reply */
const project = S.project(S.defaultProject());
const sec = S.pack(project);
ck('the default four stages pack into one SPOR section', sec.length > 1000 && sec.length < S.LIMITS.section);
ck('the section header names the version, the four stages and the caps', sec[0] === 1 && sec[1] === 4 && sec[2] === S.LIMITS.places && sec[3] === S.LIMITS.contacts && sec[4] === S.LIMITS.options && sec[5] === S.LIMITS.greeting && sec[6] === S.LIMITS.response && sec[7] === S.LIMITS.label);
let r = run(sec);
ck('the engine accepts the default section', r.rc === 0, 'rc ' + r.rc);
ck('the engine reads all four stages', r.stages.length === 4 && r.stages.every((st, i) => st.number === i + 2));
for (let i = 0; i < 4; i++) {
    const id = S.STAGE_IDS[i], J = project.stages[id], C = r.stages[i], def = S.stageDef(id);
    ck(id + ': stage name, starting creature, theme, body, goal and start reach the engine', C.name === J.name && C.player === J.playerName && C.theme === S.THEME_IDS.indexOf(J.theme) && C.body === S.BODIES.indexOf(J.playerBody) && C.goal === J.goal && C.start === J.nodes.findIndex(n => n.id === J.start) && same(C.color, hex(J.playerColor)));
    ck(id + ': every place reaches the engine with its position, kind, lock and roads',
        C.places.length === J.nodes.length && C.places.every((P, k) => {
            const N = J.nodes[k], idx = id2i => J.nodes.findIndex(n => n.id === id2i);
            return P.name === N.name && P.x === N.x && P.y === N.y && P.kind === S.KINDS[id].findIndex(q => q[0] === N.kind)
                && P.locked === (N.locked ? 1 : 0) && same(P.links, N.links.map(idx));
        }));
    ck(id + ': every contact reaches the engine with greeting, trust, ally mark and colour',
        C.contacts.length === J.npcs.length && C.contacts.every((P, k) => {
            const N = J.npcs[k];
            return P.name === N.name && P.species === N.species && P.greeting === N.greeting && P.body === S.BODIES.indexOf(N.body)
                && P.node === J.nodes.findIndex(n => n.id === N.node) && P.trust === N.trust && P.allyAt === N.allyAt
                && same(P.color, hex(N.color)) && P.nopts === N.options.length;
        }), JSON.stringify(C.contacts.map(p => p.greeting)));
    ck(id + ': every reply reaches the engine with its words, trust, ally flag and unlock',
        C.contacts.every((P, k) => { const N = J.npcs[k]; return P.options.every((O, q) => {
            const M = N.options[q];
            return O.label === M.label && O.response === M.response && O.trust === M.trust
                && O.ally === (M.ally ? 1 : 0) && O.end === (M.end ? 1 : 0)
                && O.unlock === (M.unlock ? J.nodes.findIndex(n => n.id === M.unlock) : 255);
        }); }));
    ck(id + ': the default stage has a locked road and an ally reply to recruit with', C.places.some(P => P.locked) && C.contacts.some(P => P.options.some(O => O.ally)));
}

/* an edited campaign: renamed stage, higher goal, moved place, new greeting, a hostile reply and an unlock */
const edit = S.project(S.defaultProject());
edit.stages.tribe.name = 'MY OWN TRIBE';
edit.stages.tribe.goal = 2;
edit.stages.tribe.nodes[2].name = 'LONG GRASS';
edit.stages.tribe.nodes[2].x = 33; edit.stages.tribe.nodes[2].y = 44;
edit.stages.tribe.npcs[0].greeting = 'A NEW GREETING FROM THE EDITOR.';
edit.stages.tribe.npcs[0].options[4].label = 'Walk away';
edit.stages.tribe.npcs[0].options[4].trust = -25;
edit.stages.space.name = 'DEEP FIELD';
edit.stages.space.npcs[1].options[0].response = 'The dish turns. A road of light opens.';
r = run(S.pack(edit));
ck('edited names, goal and positions reach the engine', r.rc === 0 && r.stages[1].name === 'MY OWN TRIBE' && r.stages[1].goal === 2 && r.stages[1].places[2].name === 'LONG GRASS' && r.stages[1].places[2].x === 33 && r.stages[1].places[2].y === 44);
ck('an edited greeting and reply reach the engine', r.stages[1].contacts[0].greeting === 'A NEW GREETING FROM THE EDITOR.' && r.stages[1].contacts[0].options[4].label === 'Walk away' && r.stages[1].contacts[0].options[4].trust === -25);
ck('an edited reply in the last stage reaches the engine', r.stages[3].name === 'DEEP FIELD' && r.stages[3].contacts[1].options[0].response === 'The dish turns. A road of light opens.');
ck('untouched stages are unchanged', r.stages[0].name === project.stages.creature.name && r.stages[0].places[0].name === project.stages.creature.nodes[0].name);

/* the kit refuses what the DS cannot hold, with a reason rather than a silent trim */
const tooLong = S.project(S.defaultProject());
tooLong.stages.creature.npcs[0].options[0].response = 'X'.repeat(S.LIMITS.response + 1);
ck('a reply longer than the DS panel is reported', S.dsProblems(tooLong).some(t => /longer than 96/.test(t)));
let threw = false; try { S.pack(tooLong); } catch (e) { threw = /does not fit the DS/.test(e.message); } ck('pack refuses that project with a reason', threw);
const many = S.project(S.defaultProject());
for (let i = 0; i < 12; i++) {
    const p = many.stages.creature.npcs[i % 5];
    many.stages.creature.npcs.push(Object.assign({}, p, { id: p.id + '_' + i, name: (p.name + ' ' + i).slice(0, 16) }));
}
many.stages.creature.goal = 6;
ck('more contacts than the DS holds is reported', S.dsProblems(many).some(t => /contacts; the DS holds 16/.test(t)));

/* the NRGDATA1 block: one SPOR section, and its bytes are exactly pack() */
const b = S.build({ spore: project }), dv = new DataView(b.block.buffer);
ck('the block carries one SPOR section', dv.getUint32(16, true) === 1 && String.fromCharCode(...b.block.slice(20, 24)) === 'SPOR');
ck('the section size in the block is the packed size', dv.getUint32(28, true) === sec.length && b.block.length % 16 === 0);
const off = dv.getUint32(24, true);
ck('the SPOR bytes in the block equal pack()', same(Array.from(b.block.slice(off, off + sec.length)), Array.from(sec)));
ck('the build reports what it packed', b.stats.stages === 4 && b.stats.contacts > 0 && b.stats.bytes === sec.length);

/* hostile bytes never overrun the engine */
const evil = new Uint8Array(sec.length).fill(255); evil[0] = 1; evil[1] = 4; evil[2] = S.LIMITS.places; evil[3] = S.LIMITS.contacts; evil[4] = S.LIMITS.options;
ck('a hostile section is refused instead of read past its fields', run(evil).rc !== 0);
const wrongver = Uint8Array.from(sec); wrongver[0] = 2; ck('a future version is refused', run(wrongver).rc !== 0);
const wrongcaps = Uint8Array.from(sec); wrongcaps[2] = 12; ck('a section written for other caps is refused', run(wrongcaps).rc !== 0);
ck('a short section is refused', run(sec.slice(0, 40)).rc !== 0);
const stage0 = 16;   /* the first stage blob starts right after the 16-byte header */
const noNul = Uint8Array.from(sec);
for (let i = 0; i < S.LIMITS.stageName; i++) noNul[stage0 + 16 + i] = 65;
ck('a name with no terminator is refused', run(noNul).rc !== 0);
const badStage = Uint8Array.from(sec); badStage[stage0 + 2] = 9; ck('an unknown stage number is refused', run(badStage).rc !== 0);
const badGoal = Uint8Array.from(sec); badGoal[stage0 + 5] = 0; ck('a goal of zero allies is refused', run(badGoal).rc !== 0);

console.log(pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
