/* nrlogic.js - visual logic: a small closed vocabulary of triggers, conditions and actions (WP-2.5, docs/adr/0003-visual-logic.md).
   Project data (P.logic):  { symbols:{vars:[],items:[],switches:[],objects:[],sfx:[],dialogues:[]},
                              rules:[{ id, name, trigger:{type,...}, conditions:[{type,...}], actions:[{type,...}], else:[{type,...}] }] }
   A rule runs when its trigger fires; if every condition holds the actions run in order, otherwise the `else` actions run (branch).
   `delay` is an action: the actions after it wait that many ticks. compile(P) -> bytes for an 'LOGC' section; run(bytes) is the reference
   interpreter the C engines must match. validate(P, supported) checks names and says in plain words which actions an engine cannot run. */
(function (root) {
    'use strict';
    const L = {};
    /* ---- vocabulary: type -> { code, fields (names of the up-to-4 numeric args, in order), label } ---- */
    L.TRIGGERS = {
        level_start: { code: 1, args: [], label: 'When the level starts' },
        enter_area: { code: 2, args: ['x', 'y', 'w', 'h'], label: 'When the player enters an area' },
        touch_object: { code: 3, args: ['object'], label: 'When the player touches an object', sym: { object: 'objects' } },
        button: { code: 4, args: ['button'], label: 'When a button is pressed' },
        timer: { code: 5, args: ['ticks'], label: 'After some time', },
        enemy_defeated: { code: 6, args: ['object'], label: 'When an enemy is defeated', sym: { object: 'objects' } },
        dialogue_choice: { code: 7, args: ['dialogue', 'choice'], label: 'When a dialogue choice is picked', sym: { dialogue: 'dialogues' } }
    };
    L.CONDITIONS = {
        var_compare: { code: 1, args: ['var', 'op', 'value'], label: 'A number compares', sym: { var: 'vars' } },
        has_item: { code: 2, args: ['item'], label: 'The player has an item', sym: { item: 'items' } },
        switch_on: { code: 3, args: ['switch'], label: 'A switch is on', sym: { switch: 'switches' } }
    };
    L.OPS = ['==', '!=', '<', '<=', '>', '>='];
    L.ACTIONS = {
        show_object: { code: 1, args: ['object'], label: 'Show an object', sym: { object: 'objects' } },
        hide_object: { code: 2, args: ['object'], label: 'Hide an object', sym: { object: 'objects' } },
        move_object: { code: 3, args: ['object', 'x', 'y'], label: 'Move an object', sym: { object: 'objects' } },
        play_sound: { code: 4, args: ['sfx'], label: 'Play a sound', sym: { sfx: 'sfx' } },
        set_var: { code: 5, args: ['var', 'mode', 'value'], label: 'Change a number', sym: { var: 'vars' } },     // mode: 0 set, 1 add
        give_item: { code: 6, args: ['item'], label: 'Give an item', sym: { item: 'items' } },
        start_dialogue: { code: 7, args: ['dialogue'], label: 'Start a dialogue', sym: { dialogue: 'dialogues' } },
        load_level: { code: 8, args: ['level'], label: 'Go to a level' },
        spawn: { code: 9, args: ['kind', 'x', 'y'], label: 'Spawn something' },
        add_score: { code: 10, args: ['amount'], label: 'Add to the score' },
        checkpoint: { code: 11, args: [], label: 'Save a checkpoint' },
        set_switch: { code: 12, args: ['switch', 'on'], label: 'Turn a switch on or off', sym: { switch: 'switches' } },
        delay: { code: 13, args: ['ticks'], label: 'Wait' }
    };
    L.LIMITS = { rules: 64, conditions: 4, actions: 12, symbols: 32 };
    const byCode = T => Object.fromEntries(Object.entries(T).map(([k, v]) => [v.code, k]));
    const TC = byCode(L.TRIGGERS), CC = byCode(L.CONDITIONS), AC = byCode(L.ACTIONS);
    const SYMKEYS = ['vars', 'items', 'switches', 'objects', 'sfx', 'dialogues'];
    L.empty = () => ({ symbols: { vars: [], items: [], switches: [], objects: [], sfx: [], dialogues: [] }, rules: [] });
    const isNum = v => typeof v === 'number' && isFinite(v);
    const symTable = (P, kind) => ((P.logic && P.logic.symbols && P.logic.symbols[kind]) || []);
    const resolve = (P, def, field, v) => { const kind = def.sym && def.sym[field]; if (!kind) return isNum(+v) ? +v : NaN; if (isNum(v)) return v; return symTable(P, kind).indexOf(v); };
    /* ---- validate: names exist, limits hold, and (optionally) the engine can run it. supported = { triggers:[], actions:[], conditions:[] } or null for "the studio preview runs everything" ---- */
    L.validate = (P, supported) => {
        const errors = [], blocked = [], lg = P && P.logic; if (!lg) return { ok: true, errors, blocked };
        const e = m => errors.push(m);
        if (!Array.isArray(lg.rules)) return { ok: false, errors: ['logic.rules is not a list'], blocked };
        if (lg.rules.length > L.LIMITS.rules) e('There are ' + lg.rules.length + ' rules; the limit is ' + L.LIMITS.rules + '.');
        for (const k of SYMKEYS) if (symTable(P, k).length > L.LIMITS.symbols) e('Too many ' + k + ' (limit ' + L.LIMITS.symbols + ').');
        const part = (r, def, o, what) => { for (const f of def.args) { const v = o[f]; if (v === undefined || v === '') { e('Rule "' + r.name + '": ' + what + ' "' + o.type + '" needs ' + f + '.'); continue; } if (def.sym && def.sym[f] && !isNum(v) && symTable(P, def.sym[f]).indexOf(v) < 0) e('Rule "' + r.name + '": there is no ' + def.sym[f].replace(/s$/, '') + ' called "' + v + '".'); } };
        lg.rules.forEach((r, i) => {
            r.name = r.name || 'Rule ' + (i + 1);
            const T = L.TRIGGERS[r.trigger && r.trigger.type]; if (!T) e('Rule "' + r.name + '": unknown trigger "' + (r.trigger && r.trigger.type) + '".'); else { part(r, T, r.trigger, 'trigger'); if (supported && supported.triggers && !supported.triggers.includes(r.trigger.type)) blocked.push('"' + r.name + '": this engine cannot run the trigger "' + T.label + '" yet.'); }
            const cs = r.conditions || [], as = r.actions || [], es = r.else || [];
            if (cs.length > L.LIMITS.conditions) e('Rule "' + r.name + '" has ' + cs.length + ' conditions; the limit is ' + L.LIMITS.conditions + '.');
            if (as.length > L.LIMITS.actions || es.length > L.LIMITS.actions) e('Rule "' + r.name + '" has too many actions (limit ' + L.LIMITS.actions + ' in each list).');
            for (const c of cs) { const D = L.CONDITIONS[c.type]; if (!D) { e('Rule "' + r.name + '": unknown condition "' + c.type + '".'); continue; } part(r, D, c, 'condition'); if (c.type === 'var_compare' && !L.OPS.includes(c.op)) e('Rule "' + r.name + '": "' + c.op + '" is not a comparison.'); if (supported && supported.conditions && !supported.conditions.includes(c.type)) blocked.push('"' + r.name + '": this engine cannot check "' + D.label + '" yet.'); }
            for (const a of as.concat(es)) { const D = L.ACTIONS[a.type]; if (!D) { e('Rule "' + r.name + '": unknown action "' + a.type + '".'); continue; } part(r, D, a, 'action'); if (supported && supported.actions && !supported.actions.includes(a.type)) blocked.push('"' + r.name + '": this engine cannot "' + D.label + '" yet.'); }
        });
        return { ok: !errors.length, errors, blocked };
    };
    /* ---- compile: 'LOGC' payload. [ver=1][nrules] per rule: [trigger code][4 x i16 args][ncond] 5-byte conds [code][a][op][i16 value] [nact] 7-byte acts [code][3 x i16] [nelse] acts ---- */
    L.compile = P => {
        const v = L.validate(P); if (!v.ok) throw new Error('logic has problems: ' + v.errors[0]);
        const out = [1, (P.logic && P.logic.rules || []).length], i16 = n => { n = Math.max(-32768, Math.min(32767, Math.round(n))); out.push(n & 255, (n >> 8) & 255); };
        for (const r of (P.logic && P.logic.rules) || []) {
            const T = L.TRIGGERS[r.trigger.type]; out.push(T.code); for (let k = 0; k < 4; k++) i16(k < T.args.length ? resolve(P, T, T.args[k], r.trigger[T.args[k]]) : 0);
            out.push((r.conditions || []).length); for (const c of r.conditions || []) { const D = L.CONDITIONS[c.type]; out.push(D.code); if (c.type === 'var_compare') { out.push(resolve(P, D, 'var', c.var), L.OPS.indexOf(c.op)); i16(c.value); } else { out.push(resolve(P, D, D.args[0], c[D.args[0]]), 0); i16(0); } }
            for (const list of [r.actions || [], r.else || []]) { out.push(list.length); for (const a of list) { const D = L.ACTIONS[a.type]; out.push(D.code); for (let k = 0; k < 3; k++) i16(k < D.args.length ? resolve(P, D, D.args[k], a[D.args[k]]) : 0); } }
        }
        return Uint8Array.from(out);
    };
    L.decode = u8 => {
        if (u8[0] !== 1) throw new Error('unknown logic version ' + u8[0]); let p = 2; const rd = () => { const n = (u8[p] | u8[p + 1] << 8) << 16 >> 16; p += 2; return n; }, rules = [];
        for (let i = 0; i < u8[1]; i++) {
            const trig = { type: TC[u8[p++]], a: [rd(), rd(), rd(), rd()] }, nc = u8[p++], conds = [];
            for (let c = 0; c < nc; c++) { const code = u8[p++], a = u8[p++], op = u8[p++], val = rd(); conds.push({ type: CC[code], a, op, val }); }
            const lists = []; for (let l = 0; l < 2; l++) { const n = u8[p++], list = []; for (let k = 0; k < n; k++) { const code = u8[p++]; list.push({ type: AC[code], a: [rd(), rd(), rd()] }); } lists.push(list); }
            rules.push({ trigger: trig, conds, actions: lists[0], else: lists[1] });
        } return rules;
    };
    /* ---- reference interpreter. feed events with fire(); advance time with tick(); read effects from the returned list ---- */
    L.run = u8 => {
        const rules = L.decode(u8), S = { vars: new Array(32).fill(0), items: new Set(), switches: new Array(32).fill(false), score: 0, hidden: new Set(), tick: 0 }, pending = [], fired = new Set();
        const holds = c => c.type === 'var_compare' ? (() => { const v = S.vars[c.a], x = c.val; return [v === x, v !== x, v < x, v <= x, v > x, v >= x][c.op]; })() : c.type === 'has_item' ? S.items.has(c.a) : !!S.switches[c.a];
        const exec = (acts, fx) => {
            for (let i = 0; i < acts.length; i++) {
                const a = acts[i], [x, y, z] = a.a;
                switch (a.type) {
                    case 'show_object': S.hidden.delete(x); fx.push({ do: 'show', object: x }); break;
                    case 'hide_object': S.hidden.add(x); fx.push({ do: 'hide', object: x }); break;
                    case 'move_object': fx.push({ do: 'move', object: x, x: y, y: z }); break;
                    case 'play_sound': fx.push({ do: 'sound', sfx: x }); break;
                    case 'set_var': S.vars[x] = y === 1 ? S.vars[x] + z : z; break;
                    case 'give_item': S.items.add(x); fx.push({ do: 'item', item: x }); break;
                    case 'start_dialogue': fx.push({ do: 'dialogue', dialogue: x }); break;
                    case 'load_level': fx.push({ do: 'level', level: x }); return;
                    case 'spawn': fx.push({ do: 'spawn', kind: x, x: y, y: z }); break;
                    case 'add_score': S.score += x; fx.push({ do: 'score', amount: x }); break;
                    case 'checkpoint': fx.push({ do: 'checkpoint' }); break;
                    case 'set_switch': S.switches[x] = !!y; break;
                    case 'delay': pending.push({ at: S.tick + x, acts: acts.slice(i + 1) }); return;
                }
            }
        };
        const matches = (t, ev) => { if (t.type !== ev.type) return false; const a = t.a;
            switch (t.type) { case 'enter_area': return ev.x >= a[0] && ev.y >= a[1] && ev.x < a[0] + a[2] && ev.y < a[1] + a[3]; case 'touch_object': case 'enemy_defeated': return ev.object === a[0]; case 'button': return ev.button === a[0]; case 'dialogue_choice': return ev.dialogue === a[0] && ev.choice === a[1]; case 'timer': return false; default: return true; } };
        return {
            state: S,
            fire: ev => { const fx = []; rules.forEach((r, i) => { if (!matches(r.trigger, ev)) return; exec(r.conds.every(holds) ? r.actions : r.else, fx); }); return fx; },
            tick: () => { const fx = []; S.tick++; rules.forEach((r, i) => { if (r.trigger.type === 'timer' && !fired.has(i) && S.tick >= r.trigger.a[0]) { fired.add(i); exec(r.conds.every(holds) ? r.actions : r.else, fx); } }); for (let i = pending.length - 1; i >= 0; i--) if (S.tick >= pending[i].at) { const p = pending.splice(i, 1)[0]; exec(p.acts, fx); } return fx; }
        };
    };
    if (typeof module !== 'undefined') module.exports = L; else root.NRLogic = L;
})(typeof window !== 'undefined' ? window : globalThis);
