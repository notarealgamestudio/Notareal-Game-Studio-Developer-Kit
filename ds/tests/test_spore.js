/* Evolution stages II-V: world map, touch conversations, trust, allies and stage progression. */
const S = require('../kit/nrspore.js');
let pass = 0, fail = 0;
function t(name, fn) { try { fn(); pass++; console.log('PASS ' + name); } catch (e) { fail++; console.log('FAIL ' + name + ': ' + e.message); } }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const near = (a, b, m) => { if (Math.abs(a - b) > .001) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };

t('all four evolution-style stages after Cell exist and have a default map', () => {
    eq(S.STAGE_IDS.join(','), 'creature,tribe,civilization,space');
    for (const id of S.STAGE_IDS) {
        const c = S.defaultStage(id), v = S.validate(c);
        ok(v.ok, id + ': ' + v.problems.join(' | '));
        ok(c.nodes.length >= 4 && c.npcs.length >= 4, id + ' map and people');
        ok(c.goal >= 1 && c.goal <= c.npcs.length, id + ' goal');
        ok(c.nodes.some(n => n.locked), id + ' a locked road to unlock');
        ok(c.npcs.some(p => p.options.some(o => o.ally)), id + ' an ally option');
    }
});
t('the default project fills all four stages and keeps an active stage', () => {
    const p = S.defaultProject();
    eq(p.stage, 'creature'); eq(Object.keys(p.stages).length, 4);
    p.stage = 'space';
    const q = S.project(p);
    eq(q.stage, 'space'); ok(q.stages.space.nodes.length >= 4);
});
t('project repair keeps a custom stage and replaces a missing one', () => {
    const p = S.defaultProject(), custom = S.defaultStage('tribe');
    custom.name = 'MY TRIBE'; custom.goal = 2; p.stages.tribe = custom; delete p.stages.space;
    const q = S.project(p);
    eq(q.stages.tribe.name, 'MY TRIBE'); eq(q.stages.tribe.goal, 2);
    ok(q.stages.space && q.stages.space.nodes.length >= 4, 'space restored');
});
t('a saved stage under a key keeps that stage even if its stage field was left out', () => {
    const raw = S.defaultStage('tribe'); delete raw.stage;
    const q = S.project({ stage: 'tribe', stages: { tribe: raw, creature: S.defaultStage('creature') } });
    eq(q.stages.tribe.stage, 'tribe'); eq(q.stages.tribe.name, raw.name);
    ok(q.stages.space.nodes.length >= 4, 'missing stages still filled');
});
t('roads are two-way and a removed direction is repaired', () => {
    const c = S.defaultStage('creature');
    c.nodes[0].links = ['grove'];
    c.nodes[1].links = [];
    const n = S.normalise(c);
    ok(n.nodes[0].links.includes('grove') && n.nodes[1].links.includes('nest'), 'reciprocal road');
});
t('a human-readable stage name and goal can be changed without touching code', () => {
    const c = S.defaultStage('creature');
    c.name = 'MY WILDS'; c.goal = 4;
    const v = S.validate(c);
    ok(v.ok); eq(v.clean.name, 'MY WILDS'); eq(v.clean.goal, 4);
});
t('invalid maps and conversations are refused with reasons', () => {
    let v = S.validate({ nodes: [], npcs: [] }); ok(!v.ok && v.problems.length >= 2);
    v = S.validate({ nodes: [{ id: 'a' }, { id: 'b' }], npcs: [{ id: 'p', node: 'nowhere', options: [] }], start: 'a' });
    ok(!v.ok && v.problems.some(x => /not on the map/.test(x)), v.problems.join(' | '));
    v = S.validate({ nodes: [{ id: 'a' }, { id: 'b' }], npcs: [{ id: 'p', node: 'a', options: [] }], start: 'a', goal: 9 });
    ok(!v.ok && v.problems.some(x => /higher than/.test(x)), v.problems.join(' | '));
});
t('normalise survives junk without throwing', () => {
    const n = S.normalise({ stage: 'unknown', nodes: [null, { name: 7 }], npcs: [null, { name: 7, options: [null] }] });
    ok(n.stage === 'creature' && n.nodes.length >= 2 && n.npcs.length >= 1, 'fallback');
    ok(S.create({ nodes: [], npcs: [] }).s.status === 'play', 'create fallback');
});
t('the first place is the start and has a creature with conversation options', () => {
    const c = S.defaultStage('creature'), g = S.create(c);
    eq(g.s.node, c.start); ok(g.s.status === 'play' && g.s.mode === 'map');
    ok(g.npcAt() && g.npcAt().name === 'Pella' && g.npcAt().options.length >= 4);
});
t('tap travel only follows a road and refuses an unknown or locked place', () => {
    const c = S.defaultStage('creature'), g = S.create(c);
    ok(!g.travel('ridge').ok, 'locked ridge');
    ok(g.travel('grove').ok, 'nest to grove');
    eq(g.s.node, 'grove');
    ok(!g.travel('hollow').ok, 'not adjacent');
    ok(!g.travel('nowhere').ok, 'unknown');
    ok(g.travel('nest').ok, 'back along the same road');
});
t('a conversation opens only with the creature at the current place', () => {
    const c = S.defaultStage('creature'), g = S.create(c);
    ok(!g.talk('reed').ok, 'Reed is at the grove');
    ok(g.talk().ok, 'Pella is here'); eq(g.s.mode, 'talk'); ok(g.s.talk.text.length > 10);
    ok(g.choose('sing').ok, 'reply');
    eq(g.s.relations.pella.trust, 30);
});
t('a friendly reply raises trust and a hostile reply lowers it', () => {
    const c = S.defaultStage('creature'), g = S.create(c);
    g.talk(); g.choose('sing'); eq(g.s.relations.pella.trust, 30);
    g.choose('threaten'); eq(g.s.relations.pella.trust, 12);
});
t('an ally reply recruits only after enough trust', () => {
    const c = S.defaultStage('creature'), g = S.create(c);
    g.talk(); const before = g.choose('ally');
    ok(!g.s.relations.pella.ally, 'not ready at 18');
    ok(/not ready/i.test(g.s.talk.text), g.s.talk.text);
    g.choose('sing'); g.choose('sing');
    const r = g.choose('ally');
    ok(r.ok && g.s.relations.pella.ally && g.s.allies === 1, 'recruited');
    ok(/one of your allies/.test(g.s.talk.text), g.s.talk.text);
});
t('a guide reply unlocks a locked place, and the map then travels there', () => {
    const c = S.defaultStage('creature'), g = S.create(c);
    g.travel('grove'); g.talk(); g.choose('sing');
    ok(g.s.unlocked.ridge, 'ridge opened');
    ok(g.travel('ridge').ok, 'travel to ridge'); eq(g.s.node, 'ridge');
});
t('three allies clear the stage and advance offers the next stage', () => {
    const c = S.defaultStage('creature'), g = S.create(c);
    const befriend = () => { g.choose('sing'); g.choose('sing'); return g.choose('ally'); };
    g.talk(); befriend(); g.leave();
    g.travel('grove'); g.talk(); befriend(); g.leave();
    g.travel('nest'); g.travel('water'); g.talk(); befriend(); g.leave();
    eq(g.s.allies, 3); eq(g.s.status, 'clear');
    const a = g.advance(); ok(a.ok && a.stage === 'tribe', 'next is tribe');
    // The last stage reports completion instead of inventing an extra stage.
    const done = S.nextStage('space'); eq(done, null);
});
t('leaving and returning preserves trust, and the stage snapshot carries it', () => {
    const c = S.defaultStage('tribe'), g = S.create(c);
    g.talk(); g.choose('greet'); const trust = g.s.relations.kala.trust;
    g.leave(); eq(g.s.mode, 'map'); g.talk(); eq(g.s.talk.text, g.world.npcs.find(p => p.id === 'kala').greeting);
    eq(g.s.relations.kala.trust, trust);
    const snap = g.snapshot(); eq(snap.relations.kala.trust, trust);
});
t('every stage can reach the next one with its own starter data', () => {
    for (const id of S.STAGE_IDS) {
        const c = S.defaultStage(id), g = S.create(c);
        eq(S.nextStage(id), id === 'space' ? null : S.STAGE_IDS[S.STAGE_IDS.indexOf(id) + 1]);
        ok(g.s.mode === 'map' && g.s.relations[g.npcAt().id].trust === g.npcAt().trust, id + ' starting trust');
    }
});
t('all four stages can be cleared and each hands on to the next', () => {
    for (const id of S.STAGE_IDS) {
        const c = S.defaultStage(id); c.goal = 1;
        const g = S.create(c), p = g.npcAt(); g.talk();
        let guard = 0;
        while (g.s.relations[p.id].trust < p.allyAt && guard++ < 20) {
            const option = p.options.find(o => o.trust > 0 && !o.ally);
            ok(option, id + ' needs a friendly reply'); g.choose(option.id);
        }
        ok(g.choose('ally').ok, id + ' ally reply'); eq(g.s.status, 'clear', id + ' clear');
        const a = g.advance();
        if (S.nextStage(id)) ok(a.ok && a.stage === S.nextStage(id), id + ' advance');
        else ok(!a.ok && a.done, 'last stage reports completion');
    }
});
t('stage goals use the right words for each stage', () => {
    eq(S.goalName('creature'), 'allies'); eq(S.goalName('tribe'), 'allied tribes');
    eq(S.goalName('civilization'), 'pacts'); eq(S.goalName('space'), 'contacts');
    eq(S.goalName('creature', 1), 'ally'); eq(S.goalName('tribe', 1), 'allied tribe');
    eq(S.goalName('civilization', 1), 'pact'); eq(S.goalName('space', 1), 'contact');
    const g = S.create(S.defaultStage('creature'));
    ok(/Reach 3 allies first/.test(g.advance().why), 'plural advance message');
    const one = S.defaultStage('creature'); one.goal = 1;
    ok(/Reach 1 ally first/.test(S.create(one).advance().why), 'singular advance message');
});
t('bad option ids are refused instead of silently doing nothing', () => {
    const g = S.create(S.defaultStage('creature'));
    ok(!g.choose('sing').ok, 'no conversation'); g.talk(); ok(!g.choose('nope').ok, 'unknown reply');
});
t('describing the campaign is data the editor can use', () => {
    const d = S.describe();
    eq(d.stages.length, 4); ok(d.themes.forest && d.themes.space && d.bodies.includes('quadruped'));
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
