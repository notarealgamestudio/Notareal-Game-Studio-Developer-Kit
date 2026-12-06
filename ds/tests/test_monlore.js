// The world of Hollow Chorus after the resource wars: the type chart's density, the leaders' stories, and
// a setting where every man is a grandfather or a boy because the war took the rest.
// node tests/test_monlore.js
const M = require('../kit/nrmon.js'), B = require('../kit/nrmon_battle.js'), D = require('../kit/nrmon_data.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const proj = () => ({ mon: M.defaultProject() });

t('the type chart is a full 12 by 12 matrix plus the typeless row', () => {
    const P = proj(), chart = P.mon.battle.chart;
    eq(chart.length, 13, 'rows (0 = typeless)');
    for (const row of chart) eq(row.length, 13, 'columns');
    eq(D.TYPES.length, 13, 'types including none');
    for (let a = 1; a <= 12; a++) for (let d = 1; d <= 12; d++) {
        ok([0, 0.5, 1, 2].indexOf(chart[a][d]) >= 0, 'slot ' + a + ',' + d + '=' + chart[a][d]);
    }
});

t('every attacking type is strong against at least two and resisted by at least two, like Pokemon', () => {
    const P = proj(), chart = P.mon.battle.chart;
    const thin = [];
    for (let a = 1; a <= 12; a++) {
        const s = chart[a].slice(1).filter(v => v === 2).length;
        const w = chart[a].slice(1).filter(v => v === 0.5).length;
        if (s < 2 || w < 2) thin.push(D.TYPES[a].name + ' (' + s + ' strong, ' + w + ' weak)');
    }
    eq(thin.length, 0, 'thin rows: ' + thin.join(', '));
});

t('every defending type has a weakness, and there are a handful of immunities', () => {
    const P = proj(), chart = P.mon.battle.chart;
    const bare = [];
    for (let d = 1; d <= 12; d++) {
        let weak = 0;
        for (let a = 1; a <= 12; a++) if (chart[a][d] === 2) weak++;
        if (!weak) bare.push(D.TYPES[d].name);
    }
    eq(bare.length, 0, 'no weakness: ' + bare.join(', '));
    let immune = 0;
    for (let a = 1; a <= 12; a++) for (let d = 1; d <= 12; d++) if (chart[a][d] === 0) immune++;
    ok(immune >= 4 && immune <= 8, 'immunities: ' + immune);
});

t('the chart is what the battle maths reads, dual types included', () => {
    const P = proj();
    eq(B.eff(P, 1, { t1: 3, t2: 0 }), 2, 'Bloom beats Tide');
    eq(B.eff(P, 1, { t1: 2, t2: 0 }), 0.5, 'Bloom is resisted by Ember');
    eq(B.eff(P, 2, { t1: 1, t2: 5 }), 1, 'Ember vs Bloom/Stone cancels (2 x 1/2)');
    eq(B.eff(P, 2, { t1: 1, t2: 4 }), 4, 'Ember vs Bloom/Frost doubles twice');
    eq(B.eff(P, 5, { t1: 7, t2: 0 }), 0, 'Stone cannot touch Gale');
});

t('all 32 trainers have a background story worth reading', () => {
    const P = proj();
    eq(P.mon.trainers.length, 32, 'trainers');
    const bad = P.mon.trainers.filter(x => !x.bio || x.bio.length < 40);
    eq(bad.length, 0, 'short stories: ' + bad.map(x => x.name).join(', '));
    ok(P.mon.trainers.filter(x => /^Leader|Champion/i.test(x.cls)).every(x => /war|draft|golden|foundry|factory|Link Co|mill/i.test(x.bio)), 'every leader story is about the world');
});

t('every man left is a grandfather or a boy, and his story says so', () => {
    const men = ['Old Bram', 'Old Rook', 'Gaffer Gus', 'Leader Flint', 'Champion Lumen', 'Skier Nils', 'Climber Theo', 'Bug Kid Pip', 'Warhead Acolyte', 'Hush Warden'];
    const bio = n => (D.TRAINERS.find(r => r[1] === n) || [])[8] || '';
    for (const n of men) ok(/\b(ninety|eighty|seventy|sixteen|fourteen|thirteen|twelve|eleven|nine)\b/i.test(bio(n)), n + ': ' + bio(n));
    ok(!D.TRAINERS.some(r => /^(Hiker|Sailor|Miner|Engineer|Soldier|Dad|Father|Husband)\b/.test(r[1])), 'no fighting-age man titles');
});

t('the story is set after a golden era, after the war, with Link Co. robots and Team Warhead', () => {
    const P = proj(), story = P.mon.story.map(s => s.text).join(' '), lore = P.mon.lore.map(l => l.title + ' ' + l.text).join(' ');
    eq(P.mon.story.length, 12, 'beats');
    ok(/golden era|hummed before the war/i.test(story), 'the golden era');
    ok(/resource wars|the war/i.test(lore), 'the war in the history');
    ok(/Link Co/i.test(lore) && /robot/i.test(lore), 'Link Co. robots');
    ok(/Team Warhead/.test(story) && /Team Warhead/.test(lore), 'Team Warhead in both');
    ok(P.mon.lore.length >= 4, 'history blocks: ' + P.mon.lore.length);
    eq(P.mon.villain, 'Team Warhead', 'villain');
    ok(/grandfather/i.test(P.mon.blurb) && /Link Co/i.test(P.mon.blurb), 'the blurb states the premise');
});

t('the history covers the golden era, the draft, the Hush and the factory', () => {
    const P = proj(), titles = P.mon.lore.map(l => l.title).join(' | '), lore = P.mon.lore.map(l => l.text).join(' ');
    ok(/golden era/i.test(lore), 'a golden-era block: ' + titles);
    ok(P.mon.lore.some(l => /draft|war/i.test(l.title + l.text)), 'a war block');
    ok(P.mon.lore.some(l => /Link Co|factory|robot/i.test(l.title + l.text)), 'a factory block');
    ok(P.mon.lore.some(l => /Hush/i.test(l.title + l.text)), 'the Hush');
    ok(P.mon.lore.every(l => l.id && l.title && l.text.length > 60), 'every block is written');
});

t('a new project carries the machines and the history with it', () => {
    const P = proj(), m = M.normalize(P);
    eq(m.tms.length, 14, 'TMs');
    eq(m.lore.length, 6, 'lore');
    const bare = { mon: { monsters: m.monsters, moves: m.moves, trainers: m.trainers, towns: m.towns } };
    const n2 = M.normalize(bare);
    eq(n2.tms.length, 14, 'backfilled TMs');
    eq(n2.lore.length, 6, 'backfilled history');
    ok(n2.trainers.every(x => typeof x.bio === 'string'), 'backfilled stories');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
