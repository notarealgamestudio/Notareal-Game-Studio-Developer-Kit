/* editor_build.js - the Build tab. Export presets per engine, preflight, one-click build, build all,
 * output naming, post-build verification and a persistent build log. The packers stay in the engine tabs;
 * this screen is the one place that runs them, the way a Godot export preset does. */
const BUILD = { running: false, progress: '', message: '', open: false };
function buildEnv() {
    let engines = [];
    try { engines = NREngines.list(); } catch (e) { engines = []; }
    return {
        engines,
        hasEngine: id => engines.some(e => e.id === id || e.id === NRBuild.romId(id)),
        desktop: !!window.NR_DESKTOP,
        verify: typeof NRVerify !== 'undefined'
    };
}
function buildPreset() {
    if (!P) return null;
    const b = NRBuild.normalize(P);
    return b.presets.find(p => p.id === b.active) || b.presets[0] || null;
}
function buildSelectPreset(id) {
    NRBuild.normalize(P); P.build.active = id; dirty = true; tab = 'build'; renderAll();
}
function openBuildTab() { if (!P) return; NRBuild.normalize(P); tab = 'build'; renderAll(); }
function buildWithEngine(id) {
    if (!P) return;
    NRBuild.normalize(P);
    let p = P.build.presets.find(x => x.engine === id || NRBuild.romId(x.engine) === id);
    if (!p) {
        const kit = NRBuild.kitForEngine(id) || { id, name: id, console: (NREngines.list().find(e => e.id === id) || {}).console || 'pc', ext: 'rom' };
        p = NRBuild.preset(P, kit, { id: NRBuild.uniqueId(P, 'bp_' + String(id).replace(/[^a-z0-9]+/gi, '_')), name: kit.name });
        P.build.presets.push(p);
    }
    P.build.active = p.id; dirty = true; tab = 'build'; renderAll();
}
function buildBytes(n) { return n > 1048576 ? (n / 1048576).toFixed(1) + ' MB' : Math.round(n / 1024) + ' KB'; }
function buildProgress(text) { BUILD.progress = String(text || ''); const n = document.getElementById('build-live'); if (n) n.textContent = BUILD.progress; }
function buildStatusRow(check) {
    const icon = { pass: '✅', warn: '⚠️', fail: '❌', skip: '•' }[check.status] || '•';
    return el('div', { style: 'display:flex;gap:8px;align-items:flex-start;padding:3px 0;border-bottom:1px solid rgba(255,255,255,.06)' },
        el('span', { style: 'width:18px;flex:none' }, icon), el('div', {}, el('b', { style: 'font-size:12px' }, check.label), check.detail ? el('div', { class: 'hint', style: 'font-size:11px' }, check.detail) : ''));
}
function buildLogRow(e) {
    const tone = e.status === 'ok' ? '#8fd18f' : e.status === 'warn' ? '#f0b45a' : '#ff8a8a';
    return el('div', { style: 'padding:4px 0;border-bottom:1px solid rgba(255,255,255,.06);font-size:12px' },
        el('span', { style: 'color:' + tone + ';font-weight:700' }, e.status === 'ok' ? '✔ ' : e.status === 'warn' ? '⚠ ' : '✘ '),
        el('span', {}, e.name || e.presetId || 'build'), el('span', { class: 'hint' }, ' · ' + String(e.at || '').slice(0, 19).replace('T', ' ')),
        e.file ? el('span', { class: 'hint' }, ' · ' + e.file + (e.bytes ? ' (' + buildBytes(e.bytes) + ')' : '')) : '',
        e.verify && e.verify.brief ? el('div', { class: 'hint', style: 'margin-left:12px;color:' + (e.verify.ok ? '#8fd18f' : '#ff8a8a') }, e.verify.brief) : '',
        (e.notes || []).length ? el('details', { style: 'margin-left:12px' }, el('summary', { class: 'hint' }, 'Details'), el('pre', { class: 'hint', style: 'white-space:pre-wrap;font-size:10px' }, (e.notes || []).join('\n'))) : '',
        e.verify && e.verify.summary && e.verify.summary.length ? el('details', { style: 'margin-left:12px' }, el('summary', { class: 'hint' }, 'ROM check'), el('pre', { class: 'hint', style: 'white-space:pre-wrap;font-size:10px' }, e.verify.summary.join('\n'))) : '');
}
async function runPresetBuild(preset, opts) {
    opts = opts || {};
    if (!P) return { ok: false, error: 'No project open.' };
    NRBuild.normalize(P);
    const env = buildEnv(), check = NRBuild.validate(P, preset, env);
    if (!check.ok && !opts.force) {
        NRBuild.log(P, { presetId: preset.id, name: preset.name, engine: preset.engine, console: preset.console, mode: preset.mode, status: 'blocked', ok: false, notes: check.errors });
        if (!opts.quiet) notify('Fix the preflight first:\n\n' + check.errors.join('\n'));
        if (tab === 'build') renderAll();
        return { ok: false, check };
    }
    BUILD.running = true; BUILD.progress = 'Preparing ' + preset.name + '…'; BUILD.message = '';
    if (tab === 'build') renderAll();
    const work = JSON.parse(JSON.stringify(P));
    NRBuild.apply(work, preset);
    const files = [], notes = [];
    const runner = {
        active: true, preset,
        capture: (name, data, type) => { try { files.push({ name, data: data instanceof Uint8Array ? data.slice() : data, type }); } catch (e) { notes.push('Could not keep the build: ' + e.message); } },
        note: msg => notes.push(String(msg || '')),
        progress: msg => buildProgress(msg),
        nameFor: name => NRBuild.output(work, preset, name)
    };
    const prevP = P, prevDirty = dirty;
    NRBuild.active = runner; P = work;
    try {
        if (preset.engine === 'gb_moonlight' && typeof exportMhgb === 'function') await exportMhgb();
        else if (preset.engine === 'monrpg' && typeof exportMonRom === 'function') await exportMonRom(preset.console);
        else if (preset.engine === 'snes_kart' && typeof exportKartSnes === 'function') await exportKartSnes();
        else if (preset.console === 'pc' && !P.sigil && !P.arcade && !P.wrestle && !/wrestling/i.test(P.genre || '') && (P.levels || P.world)) await buildPcPackage();
        else await exportRom();
    } catch (e) { notes.push('Build failed: ' + e.message); }
    finally { P = prevP; NRBuild.active = null; BUILD.running = false; dirty = prevDirty; }
    if (!files.length) {
        const msg = notes.length ? notes[notes.length - 1] : 'The exporter did not produce a file.';
        NRBuild.log(P, { presetId: preset.id, name: preset.name, engine: preset.engine, console: preset.console, mode: preset.mode, status: 'error', ok: false, notes: notes.concat(['No output file was produced.']) });
        BUILD.message = msg;
        if (!opts.quiet) notify('Build did not produce a file.\n\n' + notes.join('\n'));
        if (tab === 'build') renderAll();
        return { ok: false, error: msg, notes };
    }
    const file = files[0];
    let verify = null;
    if (preset.validate !== false && typeof NRVerify !== 'undefined' && /octet-stream/.test(String(file.type || ''))) {
        try {
            const v = NRVerify.rom(file.data, { file: file.name });
            verify = { ok: v.ok, platform: v.platform, brief: NRVerify.brief(v), summary: NRVerify.summary(v).slice(0, 40) };
        } catch (e) { notes.push('Post-build check failed: ' + e.message); }
    }
    const ok = !!verify ? verify.ok : !notes.length;
    const entry = NRBuild.log(P, {
        presetId: preset.id, name: preset.name, engine: preset.engine, console: preset.console, mode: preset.mode,
        file: file.name, bytes: file.data.length || file.data.size || 0, ok, status: ok ? 'ok' : 'warn',
        verify, notes
    });
    BUILD.message = (ok ? 'Built ' : 'Built with warnings: ') + file.name;
    dirty = true;
    if (preset.saveProject) {
        try { await download(NRBuild.outputBase(P, preset, file.name) + '.nrproj.json', JSON.stringify(P), 'application/json'); } catch (e) { notes.push('Could not save the project beside the build: ' + e.message); }
    }
    if (P.build.settings && P.build.settings.openAfterBuild && ok && window.NR_DESKTOP) setTimeout(() => { try { playInEmulator(); } catch (e) { } }, 350);
    if (tab === 'build') renderAll();
    return { ok, file, verify, entry, check };
}
async function buildPcPackage() {
    if (typeof NRPc === 'undefined' || !NRPc.buildPackage) throw new Error('The PC package builder is not loaded.');
    let Q = P;
    if (!P.world || !P.world.maps.length || P.worldFromPlatformer) {
        if (!P.levels || !P.levels.length) throw new Error('Make a World or platformer game first.');
        Q = JSON.parse(JSON.stringify(P)); NRWorld.fromPlatformer(Q, true); syncWorldTilesets(); Q.worldTilesets = P.worldTilesets;
    }
    const pk = NRPc.buildPackage(Q, await pcContext());
    await download(pk.slug + '_pc_xbox.zip', pk.zip(), 'application/zip');
    return pk;
}
async function buildAllCompatible() {
    if (!P || BUILD.running) return;
    const env = buildEnv(), all = NRBuild.normalize(P).presets.slice();
    const ready = all.filter(p => NRBuild.validate(P, p, env).ok);
    if (!ready.length) return notify('No preset passes preflight. Fix the checks on this screen first.');
    for (let i = 0; i < ready.length; i++) {
        buildProgress('Building ' + (i + 1) + ' of ' + ready.length + ': ' + ready[i].name);
        await runPresetBuild(ready[i], { quiet: true });
    }
    buildProgress('Built ' + ready.length + ' preset(s).');
    renderAll();
}
function buildProjectData() {
    if (!P) return;
    download(NRBuild.slug(P.meta && P.meta.title || 'game') + '.nrproj.json', JSON.stringify(P), 'application/json');
}
function buildPanel(main) {
    const b = NRBuild.normalize(P), box = el('div', { class: 'pane' });
    if (!b) { main.append(el('p', {}, 'Open or make a game first.')); return; }
    let preset = buildPreset();
    const body = el('div');
    const env = buildEnv();
    const render = () => {
        body.innerHTML = '';
        preset = buildPreset();
        if (!preset) { body.append(el('p', {}, 'This project has no export preset yet.')); return; }
        const kit = NRBuild.kit(preset.engine);
        const check = NRBuild.validate(P, preset, env);
        /* preset picker */
        const sel = el('select', { onchange: e => buildSelectPreset(e.target.value) }, ...b.presets.map(p => el('option', Object.assign({ value: p.id }, p.id === preset.id ? { selected: '' } : {}), p.name + ' · ' + (p.console || '') + (p.mode === 'test' ? ' · test' : ''))));
        body.append(el('div', { class: 'row wrap', style: 'align-items:center;gap:8px' }, el('b', {}, 'Export preset'), sel,
            el('button', { class: 'alt', onclick: () => {
                const kit2 = kit || NRBuild.kit('pc');
                const p = NRBuild.preset(P, kit2, { id: NRBuild.uniqueId(P, 'bp_' + kit2.id), name: kit2.name + ' copy' });
                b.presets.push(p); b.active = p.id; dirty = true; renderAll();
            } }, 'Duplicate'),
            el('button', { class: 'alt', onclick: () => {
                const kit2 = NRBuild.kit('pc');
                const p = NRBuild.preset(P, kit2, { id: NRBuild.uniqueId(P, 'bp_pc'), name: 'PC / Xbox page' });
                b.presets.push(p); b.active = p.id; dirty = true; renderAll();
            } }, '+ New preset'),
            el('button', { class: 'alt', onclick: () => {
                if (b.presets.length < 2) return notify('Keep at least one export preset.');
                if (!confirm('Delete the preset “' + preset.name + '”?')) return;
                b.presets = b.presets.filter(p => p.id !== preset.id); b.active = b.presets[0].id; dirty = true; renderAll();
            } }, 'Delete'),
            el('button', { class: 'alt', onclick: () => {
                if (!confirm('Reset export presets to the ones that fit this game?')) return;
                Object.assign(b, NRBuild.defaults(P)); dirty = true; renderAll();
            } }, 'Reset presets')));
        /* settings */
        const title = el('input', { style: 'min-width:220px', placeholder: (P.meta && P.meta.title) || 'Game title', value: preset.title, onchange: e => { preset.title = e.target.value; dirty = true; render(); } });
        const out = el('input', { style: 'min-width:220px', placeholder: NRBuild.output(P, preset), value: preset.output, onchange: e => { preset.output = e.target.value; dirty = true; render(); } });
        const name = el('input', { style: 'min-width:220px', value: preset.name, onchange: e => { preset.name = e.target.value || preset.name; dirty = true; render(); } });
        const mode = el('select', { onchange: e => { preset.mode = e.target.value; dirty = true; render(); } },
            el('option', Object.assign({ value: 'release' }, preset.mode === 'release' ? { selected: '' } : {}), 'Release'),
            el('option', Object.assign({ value: 'test' }, preset.mode === 'test' ? { selected: '' } : {}), 'Test / debug'));
        const kits = NRBuild.kits();
        if (!kits.some(k => k.id === preset.engine)) kits.push({ id: preset.engine, name: preset.engine + ' (custom)', console: preset.console, ext: 'rom' });
        const eng = el('select', { style: 'min-width:250px', onchange: e => { preset.engine = e.target.value; const k = NRBuild.kit(e.target.value); if (k) preset.console = k.console; dirty = true; render(); } },
            ...kits.map(k => {
                const avail = k.console === 'pc' || !env.engines.length || env.hasEngine(NRBuild.romId(k.id));
                return el('option', Object.assign({ value: k.id }, k.id === preset.engine ? { selected: '' } : {}, avail ? {} : { disabled: '' }), k.name + ' · ' + (NRBuild.CONSOLE_NAME[k.console] || k.console) + (avail ? '' : ' (not carried)'));
            }));
        const val = el('input', { type: 'checkbox', ...(preset.validate !== false ? { checked: '' } : {}), onchange: e => { preset.validate = e.target.checked; dirty = true; render(); } });
        const save = el('input', { type: 'checkbox', ...(preset.saveProject ? { checked: '' } : {}), onchange: e => { preset.saveProject = e.target.checked; dirty = true; } });
        const auto = el('input', { type: 'checkbox', ...(b.settings.openAfterBuild ? { checked: '' } : {}), onchange: e => { b.settings.openAfterBuild = e.target.checked; dirty = true; } });
        body.append(el('h3', {}, '⚙ Build settings'), el('div', { class: 'row wrap' },
            el('label', {}, 'Preset name ', name), el('label', {}, 'Engine template ', eng),
            el('label', {}, 'Target ', el('b', {}, NRBuild.CONSOLE_NAME[preset.console] || preset.console)),
            el('label', {}, 'Build mode ', mode)),
            el('div', { class: 'row wrap' },
                el('label', {}, 'Title override ', title), el('label', {}, 'Output file ', out)),
            el('div', { class: 'row wrap' },
                el('label', { title: 'Check the finished file for its console header and packed game sections.' }, val, ' Verify the build'),
                el('label', { title: 'Also download the editable project next to the ROM.' }, save, ' Save project with the build'),
                el('label', { title: 'Desktop program only: start the console emulator after a clean build.' }, auto, ' Play after a clean build')));
        /* preflight */
        body.append(el('h3', {}, '🩺 Preflight'), el('p', { class: 'hint' }, 'These checks run before any bytes are made. A failed check stops the build; a warning is written to the log.'),
            el('div', {}, ...check.checks.map(buildStatusRow)));
        /* actions */
        const buildBtn = el('button', { class: 'go', onclick: async () => {
            if (BUILD.running) return;
            await runPresetBuild(preset);
        } }, BUILD.running ? 'Building…' : '🔨 Build ' + (preset.mode === 'test' ? 'test' : 'release'));
        if (BUILD.running || !check.ok) buildBtn.disabled = true;
        const allBtn = el('button', { class: 'alt', onclick: buildAllCompatible }, '🔨 Build all presets');
        if (BUILD.running) allBtn.disabled = true;
        body.append(el('div', { class: 'row wrap', style: 'margin-top:10px' }, buildBtn, allBtn,
            el('button', { class: 'alt', onclick: buildProjectData }, '💾 Save project data'),
            el('button', { class: 'alt', onclick: () => { if (typeof playInEmulator === 'function') playInEmulator(); } }, '▶ Play last build'),
            el('button', { class: 'alt', onclick: () => { tab = 'engines'; renderAll(); } }, '⚙ Engine ROMs')));
        if (BUILD.progress) body.append(el('p', { class: 'hint', id: 'build-live' }, BUILD.progress));
        if (BUILD.message) body.append(el('p', { class: 'hint' }, BUILD.message));
        /* engine template for the selected target */
        if (kit) {
            const engRow = el('div', { class: 'row wrap' }, el('b', {}, 'Export template: ' + kit.name), el('span', { class: 'hint' }, (NRBuild.CONSOLE_NAME[kit.console] || kit.console) + ' · ' + (kit.note || kit.makes)));
            let has = false; try { has = env.hasEngine(NRBuild.romId(kit.id)); } catch (e) { has = false; }
            if (kit.console !== 'pc') {
                engRow.append(el('span', { class: 'hint', style: 'color:' + (has ? '#8fd18f' : '#f0b45a') }, has ? 'Engine ROM carried' : 'Engine ROM missing'),
                    el('button', { class: 'alt', onclick: async () => { try { await download(kit.id + '.' + (kit.ext || 'rom'), await NREngines.rom(NRBuild.romId(kit.id)), 'application/octet-stream'); } catch (e) { notify(e.message); } } }, 'Export engine ROM'),
                    el('button', { class: 'alt', onclick: async () => {
                        const f = await pickFile('.' + (kit.ext || 'rom') + ',.rom,.bin,.z64,.exe,.nds,.sfc'); if (!f) return;
                        try { await NREngines.install(NRBuild.romId(kit.id), new Uint8Array(await f.arrayBuffer()), kit.name); notify('Engine “' + kit.id + '” replaced. New builds use it.'); renderAll(); }
                        catch (e) { notify('Could not replace the engine: ' + e.message); }
                    } }, 'Replace engine ROM…'));
            }
            body.append(el('h3', {}, '🧱 Export template'), engRow);
        }
        /* build log */
        const log = b.log.slice().reverse();
        body.append(el('h3', {}, '📋 Build log'), log.length ? el('div', {}, ...log.map(buildLogRow)) : el('p', { class: 'hint' }, 'No builds yet. Press Build to make the first file.'),
            log.length ? el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { NRBuild.clearLog(P); dirty = true; renderAll(); } }, 'Clear log')) : '');
        /* every engine: build tools even when the project does not use it */
        const inv = (typeof NREngineKit !== 'undefined' && NREngineKit.inventory) ? NREngineKit.inventory() : { extras: [] };
        const rows = NRBuild.kits().map(k => {
            const present = k.console === 'pc' || !env.engines.length || env.hasEngine(NRBuild.romId(k.id));
            return el('tr', {},
                el('td', { style: 'padding:3px 6px' }, el('b', {}, k.name), el('div', { class: 'hint' }, k.id + ' · ' + (k.makes || ''))),
                el('td', { style: 'padding:3px 6px' }, NRBuild.CONSOLE_NAME[k.console] || k.console),
                el('td', { style: 'padding:3px 6px;font-size:11px;color:' + (present ? '#8fd18f' : '#f0b45a') }, present ? 'Ready' : 'Engine ROM missing'),
                el('td', { style: 'padding:3px 6px;white-space:nowrap' },
                    (() => { const btn = el('button', { class: 'go', onclick: () => buildWithEngine(k.id) }, 'Build…'); if (!present) btn.disabled = true; return btn; })(),
                    k.console === 'pc' ? '' : el('button', { class: 'alt', onclick: async () => { try { await download(k.id + '.' + (k.ext || 'rom'), await NREngines.rom(NRBuild.romId(k.id)), 'application/octet-stream'); } catch (e) { notify(e.message); } } }, 'Engine ROM')));
        });
        body.append(el('h3', {}, '🎯 Every engine'), el('p', { class: 'hint' }, 'Every engine the studio carries has a build target. Pick one to create or open its preset; an engine whose ROM is missing says so instead of pretending to build.'),
            el('table', { class: 'tbl', style: 'width:100%;border-collapse:collapse' }, el('tr', {}, ...['Engine', 'Console', 'Status', 'Build'].map(x => el('th', { style: 'text-align:left;padding:3px 6px;border-bottom:1px solid #444' }, x))), ...rows));
        const noRom = (inv.extras || []).filter(e => e.kind !== 'rom' && e.kind !== 'host');
        if (noRom.length) body.append(el('h3', {}, 'Engines that cannot build yet'), el('div', { class: 'row wrap' }, ...noRom.map(e => el('div', { class: 'tech small', style: 'min-width:260px' },
            el('b', {}, e.name), el('small', { style: 'display:block;color:#f0b45a' }, (NREngineKit.STATUS_LABEL[e.kind] || e.kind) + ' · ' + (e.export || 'no export')),
            el('small', { class: 'hint', style: 'display:block' }, (e.gaps || []).join(' ') || 'No build in this checkout.'),
            el('button', { class: 'alt', disabled: '', title: 'No engine ROM to build: ' + ((e.gaps || [])[0] || e.kind) }, 'Build…')))));
    };
    box.append(el('h2', {}, '🔨 Build & export'), el('p', { class: 'hint' }, 'Build presets for every engine, the way a console export works: choose the engine template, release or test, the output name and title, run the preflight, then build. Every finished file is checked from its own bytes and recorded in the project build log. The engine packers stay on their own tabs; this screen runs them.'), body);
    main.append(box); render();
}
