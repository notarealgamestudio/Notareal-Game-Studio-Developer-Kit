/* nrjoyeval.js - score Joy (or any planner) against tests/joy_eval.json.
   A case passes when every tool in mustCall appears in the planner's tool list and no tool in mustNot does.
   score() also returns recall (share of required tools called) so a partly right plan is visible. */
(function (root) {
    'use strict';
    const E = {};
    E.scoreCase = (c, called) => {
        const got = new Set(called || []), need = c.mustCall || [], bad = (c.mustNot || []).filter(t => got.has(t)), miss = need.filter(t => !got.has(t));
        return { pass: !miss.length && !bad.length, recall: need.length ? (need.length - miss.length) / need.length : 1, missing: miss, forbidden: bad };
    };
    /* planner: request text -> array of tool ids (sync or async) */
    E.score = async (cases, planner) => {
        const rows = []; let pass = 0, rec = 0;
        for (const c of cases) { let t = []; try { t = await Promise.resolve(planner(c.request)); } catch (e) { t = []; } const s = E.scoreCase(c, t); rows.push(Object.assign({ request: c.request, called: t }, s)); if (s.pass) pass++; rec += s.recall; }
        return { total: cases.length, pass, passRate: cases.length ? +(pass / cases.length).toFixed(3) : 0, recall: cases.length ? +(rec / cases.length).toFixed(3) : 0, rows };
    };
    if (typeof module !== 'undefined') module.exports = E; else root.NRJoyEval = E;
})(typeof window !== 'undefined' ? window : globalThis);
