/* nrfixes.js - the studio's fix register: every fix made to the program, written so the assistant can use it.
 *
 * The rule the owner set: document every ROM/tool problem in the dev kit. This is that document, as data. Each entry says
 * the symptom the user sees, the cause we found, the fix that worked, where it was fixed (file), what proves it (test) and
 * which consoles/areas it applies to. The assistant reads them through:
 *
 *   NRFixes.ALL                 -> every entry
 *   NRFixes.list(q, k)          -> entries matching words (symptom/cause/fix/area)
 *   NRFixes.about(id)           -> one entry in full
 *   NRFixes.record(entry)       -> add a new one (validated), for fixes found later
 *   NRFixes.seed(knowledge)     -> copies them into nrknowledge's FIXES so the existing lookups and prompts use them
 *   NRFixes.prompt(text)        -> a compact block for an AI prompt (what was already tried and worked)
 *
 * Tools registered in nrtools.js: fix_list, fix_about, fix_record.
 */
(function (root) {
    'use strict';
    const F = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Tools = () => isNode ? require('./nrtools.js') : root.NRTools;
    const ok = (msg, data) => ({ ok: true, msg, data }), no = msg => ({ ok: false, msg });

    /* id, area, consoles, symptom, cause, fix, where, test */
    const ENTRIES = [
        { id: 'ds-touch-pad-vs-scene-buttons', area: 'ds screens', consoles: ['ds'], symptom: 'The game plan said the DS bottom screen was done, but the exported ROM had no working second screen.', cause: 'The exporter reads P.touch and writes a TPAD section (engine/side2d reads it: buttons with engine actions plus live widgets). The plan was writing scene buttons into P.ds.bottomScreen, which no exporter reads.', fix: 'Write P.touch = { layout: "command", theme: "cute" } when the project has no touch layout, and keep P.ds.bottomScreen for the editor/PC scene buttons only. The plan now has two items: "bottom screen (touch pad the ROM draws)" and "buttons that jump to timeline scenes" (partial: the ROM reads actions, not scene jumps).', where: 'kit/nrplan.js (complete + audit), kit/nrkit.js TPAD writer, engine/side2d/source/main.c', test: 'tests/test_plan.js asserts the touch pad compiles for every DS starter; tests/test_ds_tpad.js checks the TPAD section lands in the DS data block.' },
        { id: 'desktop-port-zero', area: 'desktop launcher', consoles: ['*'], symptom: 'The Windows package check said "the packaged program never reported a studio port".', cause: 'Electron starts the studio with port 0 (any free port) but start() logged the requested port, so launcher.log said http://127.0.0.1:0/.', fix: 'Record the port after listen() (srv.address().port) and log that; use it for the request handler too.', where: 'ds/launcher/server.js', test: 'run the bundled launcher with start(0) and read launcher.log (verified), plus the Windows package job.' },
        { id: 'gcc15-unterminated-string', area: 'tests', consoles: ['*'], symptom: 'CI failed compiling the inventory host test with -Werror.', cause: '"FIZZY COLA" is 10 characters plus the terminator, but the engine field is char name[10].', fix: 'Use a name that fits (COLA) and add a check that every shipped item name fits the 10-byte field.', where: 'ds/tests/test_inv_c.c, ds/tests/test_inventory_ds.js', test: 'test_inventory_ds (38 checks) + the unit job.' },
        { id: 'bin2o-readme', area: 'ds build', consoles: ['ds'], symptom: 'The DS starter project failed to link: "No rule to make target README.txt.o".', cause: 'BINFILES globbed every file in data/, including notes.', fix: 'Filter %.txt and %.md out of BINFILES; real data files still link.', where: 'ds/platform/nds/template/Makefile', test: 'the DS build job builds and validates a starter project.' },
        { id: 'pngjs-missing', area: 'tests', consoles: ['*'], symptom: 'The BlocksDS job died with MODULE_NOT_FOUND for pngjs.', cause: 'The image tests run in that container but dependencies were only installed in the unit job.', fix: 'npm ci in the BlocksDS job before the tests.', where: '.github/workflows/devkit.yml', test: 'BlocksDS job.' },
        { id: 'sh-not-bash', area: 'ci', consoles: ['*'], symptom: 'CI steps failed with exit 2 and no message.', cause: 'set -o pipefail and process substitution are bash-only; the containers run sh.', fix: 'POSIX capture (exec 3>&1 1>>log 2>&1) and a failure step that emits ::error annotations.', where: '.github/workflows/devkit.yml', test: 'CI runs; annotations readable without admin rights.' },
        { id: 'python3-in-blocksds', area: 'ci', consoles: ['ds'], symptom: 'The store host tests failed before running.', cause: 'The BlocksDS container has no python3; the tests need gcc, node and python3.', fix: 'Move those tests to the unit job, which has all three.', where: '.github/workflows/devkit.yml', test: 'unit job runs the store host tests.' },
        { id: 'tab-without-button', area: 'studio ui', consoles: ['*'], symptom: 'The Asset library, 3D level builder, Berea and Moonlight Holler could not be opened from the interface.', cause: 'The tab functions and TABS entries existed, but the page had no nav button for them.', fix: 'Add the four nav buttons and let the capability audit (nrcapabilities.js) check every tab the index points at really exists in the page.', where: 'ds/editor/editor.html, ds/kit/nrcapabilities.js', test: 'tests/test_capabilities.js (27 checks) plus the packaged page check.' },
        { id: 'skate-export-routing', area: 'export', consoles: ['ds'], symptom: 'A DS skate game exported the platformer ROM.', cause: 'exportRom routed only NRWorld3D modes to the DS arcade exporter; skate was not in that list.', fix: 'Route P.arcade.mode === "skate" to the same exporter, which patches the skate engine with SKCF/SKPK.', where: 'ds/editor/editor.js', test: 'kit audit for ds_skate3d; the DS build job.' },
        { id: 'plan-claimed-done', area: 'studio plan', consoles: ['*'], symptom: 'The game plan checklist showed items as done that the engines do not do.', cause: 'The check tested only that the data existed, not that any engine read it (bottom-screen buttons, shared cast).', fix: 'Items now name what the engine actually reads; the doc-level gaps are "partial" with the reason, never "done".', where: 'ds/kit/nrplan.js', test: 'tests/test_plan.js checks the partials carry notes.' },
        { id: 'kit-without-ai-tool', area: 'assistant', consoles: ['*'], symptom: 'The assistant could not open an engine starter or edit its text/sprites, although the tab could.', cause: 'The engine kits shipped with UI only; nrtools had no tools for them.', fix: 'kit/nrkitai.js registers the kit tools and nrcapabilities.js fails the build if a capability loses its tool or its screen.', where: 'ds/kit/nrkitai.js, ds/kit/nrcapabilities.js', test: 'tests/test_capabilities.js.' },
        { id: 'moonlight-line-edit', area: 'content', consoles: ['gbc'], symptom: 'Editing one Moonlight Holler line dropped the other lines on that page.', cause: 'The text tool wrote the new line as the whole page.', fix: 'Keep the page, replace the one line (setText handles mh.dialog paths specially).', where: 'ds/kit/nrenginekit.js', test: 'test_enginekit (Moonlight Holler dialogue checks).' },
        { id: 'gradius-not-in-bundle', area: 'studio ui', consoles: ['ds', 'pc'], symptom: 'The four-stage campaign campaign could not be found anywhere in the studio, although its engine and campaign data existed.', cause: 'kit/nrgradius.js was never added to the editor bundle (editor/build_editor.py), so the page had no NRArcade.MODES.gradius and no gradiusCampaign(); a DS export of that mode also hit "Unknown arcade game: gradius".', fix: 'Bundle the module; accept mode "gradius" in NR.buildDSArcade by mapping it to shmup + campaign "gradius" (CMP4); give the Arcade tab a Campaign selector for the shoot-em-up.', where: 'ds/editor/build_editor.py, ds/kit/nrkit.js, ds/editor/editor_templates.js', test: 'tests/test_kit.js checks the mode, the four stages, the bundle entries and the CMP4 section both ways.' },
        { id: 'sandbox3d-lava-hidden', area: '3d viewability', consoles: ['pc', 'ds', 'n64', 'psx'], symptom: 'The lava pit in the 3D platformer looked like ordinary ground: the orange lava was never visible.', cause: 'The sandbox drew the lava at y = -4.5 but then drew one full 90 x 90 ground plane at y = 0 over the whole map, so the ground covered the pit and its lava.', fix: 'Cut the ground into four rectangles around SB.PIT (north, south, west, east), brighten and animate the lava surface, and add a Hazard object to the 3D level builder that the PC/Xbox sandbox compiles and renders above the floor. Hazard hits respawn the player at the last safe spot.', where: 'ds/kit/nr3d_sandbox.js, ds/editor/editor_level3d.js', test: 'tests/test_story_view.js renders the default and a custom level and counts visible lava pixels.' }
    ];
    F.ALL = () => ENTRIES.map(e => Object.assign({}, e));
    const words = s => String(s || '').toLowerCase().split(/[^a-z0-9]+/).filter(w => w.length > 2);
    F.list = (q, limit) => { const w = words(q); if (!w.length) return F.ALL().slice(0, limit || 20);
        return ENTRIES.map(e => { const hay = (e.id + ' ' + e.area + ' ' + e.symptom + ' ' + e.cause + ' ' + e.fix).toLowerCase(); return { e, n: w.filter(x => hay.includes(x)).length }; })
            .filter(x => x.n > 0).sort((a, b) => b.n - a.n).slice(0, limit || 8).map(x => Object.assign({}, x.e)); };
    F.about = id => ENTRIES.find(e => e.id === id) || null;
    F.record = entry => {
        if (!entry || !entry.id || !entry.symptom || !entry.fix) return no('A fix needs an id, the symptom and the fix.');
        if (ENTRIES.some(e => e.id === entry.id)) return no('There is already a fix called ' + entry.id + '.');
        ENTRIES.push({ area: String(entry.area || 'general'), consoles: entry.consoles || ['*'], symptom: String(entry.symptom), cause: String(entry.cause || ''), fix: String(entry.fix), where: String(entry.where || ''), test: String(entry.test || ''), id: String(entry.id), when: new Date().toISOString() });
        return ok('Recorded the fix "' + entry.id + '". The assistant will find it from now on.', entry);
    };
    /* hand them to the knowledge base so K.lookup / K.context see them */
    F.seed = knowledge => {
        const K = knowledge || (isNode ? require('./nrknowledge.js') : root.NRKnowledge);
        if (!K || !K.FIXES) return 0; let n = 0;
        for (const e of ENTRIES) { if (K.FIXES.some(f => f.id === 'reg-' + e.id)) continue; K.FIXES.push({ id: 'reg-' + e.id, con: e.consoles, consoles: e.consoles, kw: e.area + ' ' + e.id.replace(/-/g, ' '), symptom: e.symptom, cause: e.cause, fix: e.fix + (e.where ? ' (' + e.where + ')' : ''), from: 'nrfixes' }); n++; }
        return n;
    };
    F.prompt = text => { const hits = F.list(text, 4); return hits.length ? 'Fixes already made in this project that may apply:\n' + hits.map(e => '- [' + e.area + '] ' + e.symptom + ' Cause: ' + e.cause + ' Fix: ' + e.fix).join('\n') : ''; };
    function register() {
        const T = Tools(); if (!T || !T.register) return;
        T.register({ id: 'fix_list', about: 'List the fixes already made in this project (DS screens, export routing, CI, launcher, UI), or search them with words. Use before inventing a new fix.', args: { query: 'words (optional)' }, permission: 'read', output: 'matching fixes with their symptom, cause and fix', fn: a => { const l = F.list(a.query, 12); return l.length ? ok(l.length + ' fixes:\n' + l.map(e => e.id + ': ' + e.symptom + ' -> ' + e.fix).join('\n'), l) : no('No recorded fix matches that.'); } });
        T.register({ id: 'fix_about', about: 'Read one recorded fix in full (symptom, cause, fix, files, test).', args: { id: 'fix id from fix_list' }, permission: 'read', output: 'the whole entry', fn: a => { const e = F.about(String(a.id)); return e ? ok(e.symptom + ' Cause: ' + e.cause + ' Fix: ' + e.fix + (e.where ? ' Files: ' + e.where : '') + (e.test ? ' Test: ' + e.test : ''), e) : no('There is no fix called ' + a.id + '. Use fix_list.'); } });
        T.register({ id: 'fix_record', about: 'Record a fix that was just made, so the assistant and the Fix tab know it next time. Needs an id, the symptom the user saw, the cause and the fix.', args: { id: 'short id', symptom: 'what the user saw', cause: 'why it happened', fix: 'what fixed it', where: 'files (optional)', test: 'what proves it (optional)' }, permission: 'workspace', output: 'the stored entry', fn: a => F.record(a) });
    }
    F.register = register; register();
    if (typeof module !== 'undefined') module.exports = F; else root.NRFixes = F;
})(typeof window !== 'undefined' ? window : globalThis);
