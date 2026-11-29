/* Scanned ROM data as first-class AI/build input: summaries, table reads, copying numbers, scan-aware plans,
   automatic use in Make me a game, and the agent's post-build check. */
const T = require('../kit/nrtools.js'), AI = require('../kit/nrai.js'), SC = require('../kit/nrscans.js'), Scan = require('../kit/nrscan.js'), base = require('../examples/lakewood_run.json'), fs = require('fs'), os = require('os'), path = require('path');
let pass = 0, fail = 0; const t = (n, c) => { if (c) pass++; else { fail++; console.log('FAIL', n); } };
const lib = { games: {
    'Speed Test': { genre: 'racing', vehicles: { fastcar: { maxKmh: 301, mass: 900 }, truck: { maxKmh: 90, mass: 4000 } },
        weapons: { pistol: [20, 1, 8], rifle: [35, 2, 12] }, characters: { racer: [4, 8, 2] },
        tables: [
            { file: 'handling.cfg', kind: 'vehicle handling', rows: 2, cols: 18, stats: [{ min: 900, max: 4000, median: 900 }], data: [['fastcar', 900, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 301, 2, 3, 4], ['truck', 4000, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 90, 1, 2, 3]] },
            { file: 'weapon.dat', kind: 'weapons', rows: 2, cols: 3, stats: [{ min: 20, max: 35, median: 20 }, { min: 1, max: 2, median: 1 }, { min: 8, max: 12, median: 8 }], data: [['pistol', 20, 1, 8], ['rifle', 35, 2, 12]] }
        ] }
} };
const records = [{ name: 'WCW Nitro 64', platform: 'Nintendo 64', genre: 'wrestling', size: 32 << 20 }];

/* the ordinary Research Lab folder scan also keeps the numeric table it found */
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nraiscans-')); fs.writeFileSync(path.join(tmp, 'weapon.dat'), 'pistol 20 1 8\nrifle 35 2 12\nsmg 12 3 6\nshotgun 60 4 4\nsniper 90 5 2\n');
const folder = Scan.scanPath(tmp);
t('a folder scan stores its numeric table on the ROM record', folder.record && folder.record.tables.length === 1 && folder.record.tables[0].kind === 'weapons' && folder.presets && folder.presets.weapons.pistol);
t('the folder scan table is readable by the scan adapter', SC.table({ games: { Folder: { tables: folder.tables } } }, 'weapon').data.length === 5);
fs.rmSync(tmp, { recursive: true, force: true });
const counts = SC.counts(lib, records); t('counts see games, vehicles, tables, weapons and records', counts.games === 1 && counts.vehicles === 2 && counts.tables === 2 && counts.weapons === 2 && counts.records === 1);
t('summary names the scanned game and its numbers', /Speed Test/.test(SC.summary(lib, records)) && /301 km\/h/.test(SC.summary(lib, records)));
const ctxText = SC.context(lib, 'make a fast racing game');
t('scan context is compact and carries the measured rows', /301 km\/h/.test(ctxText) && /handling\.cfg/.test(ctxText) && /fastcar/.test(ctxText) && ctxText.length < 1700);
t('a short unrelated prompt still gets the available scan data', !!SC.context(lib, 'make a game'));
t('scan pick chooses fast or slow from the request', SC.pickVehicle(lib, 'a fast race').name === 'fastcar' && SC.pickVehicle(lib, 'a slow heavy truck').name === 'truck');

const ctx = { P: () => null, codedb: () => records, scans: () => lib, measured: () => ({ genres: {} }), refs: () => ({}), hooks: {} };
const retrieved = T.retrieve(ctx, 'make a fast racing game like the scanned one');
t('retrieval gives the AI the scanned build data', /Scanned game data usable in builds/.test(retrieved) && /Speed Test/.test(retrieved) && /301/.test(retrieved));
const prompt = T.step_prompt('make a fast racing game like the scanned one', ctx, []);
t('the real tool-loop prompt keeps scan data and the scan tools', /Speed Test/.test(prompt) && /scan_apply/.test(prompt) && /scan_table/.test(prompt) && prompt.length < 22000);

t('scan_summary and scan_search expose the same data as build input', /Speed Test/.test(T.run('scan_summary', {}, ctx).msg) && T.run('scan_search', { query: 'weapon' }, ctx).data.length === 1);
const table = T.run('scan_table', { query: 'weapon' }, ctx);
t('scan_table reads real rows, not only the record summary', table.ok && table.data && table.data.data.length === 2 && /pistol/.test(table.msg));
const P = { arcade: { mode: 'race', cfg: { maxSpeed: 200, damage: 5 } } };
const c = { P: () => P, codedb: () => records, scans: () => lib, hooks: { markDirty: () => {} } };
const set = T.run('scan_set', { query: 'weapon', row: 'rifle', column: 1, path: 'arcade.cfg.damage' }, c);
t('scan_set copies a chosen measured number into the game', set.ok && P.arcade.cfg.damage === 35);
const applied = T.run('scan_apply', { query: 'fast racing' }, c);
t('scan_apply fits scanned handling to a game with that setting', applied.ok && P.arcade.cfg.maxSpeed === 301 && P.scanData && /Speed Test/.test(P.scanData.sources.join(' ')));

const hinted = AI.heuristicPlan('make a game from WCW Nitro 64', { scans: { games: {} }, records });
t('a scanned game name picks its own template when the request names no genre', hinted.genre === 'wrestling');
const vague = AI.heuristicPlan('make me a game', { scans: lib });
t('with one scanned game, a two-word request builds that kind of game', vague.genre === 'racing');
const planPrompt = AI.PLAN_PROMPT('make a fast racing game', { scans: lib, records, console: 'pc' });
t('the plan prompt explains the templates and includes the scan measurements', /kart_racing/.test(planPrompt) && /Speed Test/.test(planPrompt) && /301/.test(planPrompt));

(async () => {
    const made = await AI.make('make a fast racing game', base, null, null, { console: 'pc', scans: lib, records });
    t('Make me a game actually uses the scanned handling', made.project && made.project.arcade && made.project.arcade.cfg.maxSpeed === 301);
    t('the generated project records where the numbers came from', made.project && made.project.scanData && made.project.scanData.used.some(u => u.key === 'arcade.cfg.maxSpeed' && u.to === 301));

    const fake = (() => { let n = 0; return async () => (n++ === 0
        ? JSON.stringify({ title: 'Boo Hall', genre: 'platformer', theme: 'castle', levels: 3, story: 'A ghost stole the castle keys.' })
        : JSON.stringify({ intro: 'The gate slams behind you.', middle: 'Find the three keys.', ending: 'The castle is free.' })); })();
    const story = await AI.make('a haunted castle platformer', base, fake, null, { console: 'snes' });
    t('AI story becomes a real intro/level/ending cutscene plan', story.project && story.project.cutscenes.length === 3 && story.project.timeline.some(s => s.type === 'cutscene' && /gate slams/.test(s.text)));

    let P2 = null;
    const ctx2 = { P: () => P2, codedb: () => records, scans: () => lib, hooks: { markDirty: () => {}, makeGame: async text => { const r = await AI.make(text, base, null, null, { console: 'pc', scans: lib }); P2 = r.project; return { ok: true, msg: 'Built ' + P2.meta.title + '.', data: { genre: P2.genre } }; } } };
    const script = [JSON.stringify({ tool: 'make_game', args: { prompt: 'a fast racing game' } }), JSON.stringify({ done: true, say: 'Built and checked.' })];
    const run = await T.agent('build a whole game', ctx2, async () => script.shift());
    t('the agent checks a newly built game before finishing', run.steps.length === 2 && run.steps[1].tool === 'check_project' && run.steps[1].ok);
    const routed = await T.agent('make me a game', ctx2, null);
    t('a terse "make me a game" reaches Make me a game', routed.steps[0] && routed.steps[0].tool === 'make_game');
    console.log(pass + ' passed, ' + fail + ' failed');
    process.exit(fail ? 1 : 0);
})();
