/* test_logic.js - WP-2.5: the visual logic vocabulary, validation, compile/decode and the reference interpreter. node ds/tests/test_logic.js */
'use strict';
const L = require('../kit/nrlogic.js'), S = require('../kit/nrproject.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const proj = () => ({ format: 'notareal-project', version: 2, meta: { title: 'T' }, levels: [], logic: { symbols: { vars: ['coins', 'door'], items: ['key'], switches: ['lever'], objects: ['gate', 'chest', 'ghost'], sfx: ['ding'], dialogues: ['elder'] }, rules: [] } });
/* a door that opens when the player touches the chest while holding the key; otherwise a hint plays */
const P = proj(); P.logic.rules.push(
  { id: 1, name: 'Open the gate', trigger: { type: 'touch_object', object: 'chest' }, conditions: [{ type: 'has_item', item: 'key' }], actions: [{ type: 'hide_object', object: 'gate' }, { type: 'play_sound', sfx: 'ding' }, { type: 'add_score', amount: 50 }], else: [{ type: 'start_dialogue', dialogue: 'elder' }] },
  { id: 2, name: 'Coins count', trigger: { type: 'enter_area', x: 10, y: 4, w: 3, h: 2 }, conditions: [], actions: [{ type: 'set_var', var: 'coins', mode: 1, value: 5 }, { type: 'give_item', item: 'key' }], else: [] },
  { id: 3, name: 'Late ghost', trigger: { type: 'level_start' }, conditions: [], actions: [{ type: 'delay', ticks: 30 }, { type: 'show_object', object: 'ghost' }, { type: 'checkpoint' }], else: [] },
  { id: 4, name: 'Boss timer', trigger: { type: 'timer', ticks: 100 }, conditions: [{ type: 'var_compare', var: 'coins', op: '>=', value: 5 }], actions: [{ type: 'load_level', level: 2 }], else: [{ type: 'spawn', kind: 1, x: 8, y: 8 }] });
ok(L.validate(P).ok, 'a good project validates: ' + L.validate(P).errors.join('; '));
const bytes = L.compile(P); ok(bytes[0] === 1 && bytes[1] === 4, 'compiled header: version 1, 4 rules'); ok(bytes.length < 400, 'compact: ' + bytes.length + ' bytes for 4 rules');
const dec = L.decode(bytes); ok(dec.length === 4 && dec[0].trigger.type === 'touch_object' && dec[3].conds[0].op === 5, 'decodes back to the same rules');
/* the interpreter: touching the chest WITHOUT the key goes to the else branch (dialogue), no score */
let R = L.run(bytes), fx = R.fire({ type: 'touch_object', object: 1 }); ok(fx.length === 1 && fx[0].do === 'dialogue' && R.state.score === 0, 'without the key: dialogue, no score');
/* walk into the area -> coins +5 and the key; then the chest opens the gate */
fx = R.fire({ type: 'enter_area', x: 11, y: 5 }); ok(R.state.vars[0] === 5 && R.state.items.has(0), 'entering the area adds 5 coins and gives the key');
ok(R.fire({ type: 'enter_area', x: 2, y: 2 }).length === 0, 'outside the area nothing happens');
fx = R.fire({ type: 'touch_object', object: 1 }); ok(fx.map(f => f.do).join() === 'hide,sound,score' && R.state.score === 50 && R.state.hidden.has(0), 'with the key: gate hidden, sound, +50');
/* delay: the actions after it wait 30 ticks */
R = L.run(bytes); fx = R.fire({ type: 'level_start' }); ok(fx.length === 0, 'delay holds the actions back'); let got = []; for (let i = 0; i < 29; i++) got = got.concat(R.tick()); ok(got.filter(f => f.do === 'show').length === 0, 'nothing before 30 ticks'); got = got.concat(R.tick()); ok(got.map(f => f.do).join() === 'show,checkpoint', 'after 30 ticks: show then checkpoint');
/* timer + condition + else */
R = L.run(bytes); let all = []; for (let i = 0; i < 100; i++) all = all.concat(R.tick()); ok(all.some(f => f.do === 'spawn'), 'timer at 100 ticks: coins < 5 so the else branch spawns');
R = L.run(bytes); R.fire({ type: 'enter_area', x: 10, y: 4 }); all = []; for (let i = 0; i < 100; i++) all = all.concat(R.tick()); ok(all.some(f => f.do === 'level' && f.level === 2), 'timer with 5 coins: goes to level 2');
/* validation says things in plain words */
const bad = proj(); bad.logic.rules.push({ name: 'Oops', trigger: { type: 'touch_object', object: 'dragon' }, conditions: [{ type: 'var_compare', var: 'coins', op: '=>', value: 1 }], actions: [{ type: 'fly' }], else: [] });
const vb = L.validate(bad); ok(!vb.ok && vb.errors.some(m => /no object called "dragon"/.test(m)) && vb.errors.some(m => /not a comparison/.test(m)) && vb.errors.some(m => /unknown action "fly"/.test(m)), 'bad names, comparisons and actions are reported plainly');
let threw = false; try { L.compile(bad); } catch (e) { threw = /logic has problems/.test(e.message); } ok(threw, 'compile refuses a project with problems');
/* limits */
const big = proj(); for (let i = 0; i < 65; i++) big.logic.rules.push({ name: 'r' + i, trigger: { type: 'level_start' }, conditions: [], actions: [], else: [] }); ok(L.validate(big).errors.some(m => /limit is 64/.test(m)), 'more than 64 rules is refused');
/* engine support: an engine that lists no actions blocks them with an explanation */
const sup = L.validate(P, { triggers: ['level_start'], actions: ['play_sound'], conditions: [] }); ok(sup.blocked.length > 0 && sup.blocked.some(m => /cannot "Hide an object"/.test(m)), 'unsupported actions are blocked with a plain explanation');
/* the project with logic still validates as a project; vocabulary is complete */
S.migrate(P); ok(S.validate(P).ok, 'a project with logic is still a valid project'); ok(Object.keys(L.TRIGGERS).length === 7 && Object.keys(L.ACTIONS).length === 13 && Object.keys(L.CONDITIONS).length === 3, 'the vocabulary has the 7 triggers, 3 conditions and 13 actions of the plan');
console.log('logic: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
