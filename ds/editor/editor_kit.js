/* ------------------------------------------------------------------ Developer tools
   Every developer tool the assistant can call, with the same permission labels, and a Run button for each: the studio
   asks the desktop program to run it (launcher /api/dev) and shows the reply. In a browser copy the panel explains
   that these tools work on files, so they need the desktop program. */
function devToolsPanel() {
    const box = el('div', {}), list = el('div', {});
    const badge = p => p === 'read' ? '👁 read' : p === 'workspace' ? '📁 project files' : p === 'command' ? '⚙ runs a program' : p === 'destructive' ? '⚠ deletes' : p === 'release' ? '📤 export' : p === 'network' ? '🌐 goes online' : p;
    const load = async () => {
        list.innerHTML = '';
        if (!window.NR_DESKTOP) { list.append(el('p', { class: 'hint' }, 'These tools work on files, a build or an emulator, so they run in the desktop program (NotarealStudio.exe). In the desktop app every one of them has a Run button here and is also available to the assistant.')); return; }
        let r; try { r = await deskCall('/api/dev/tools'); } catch (e) { list.append(el('p', { class: 'hint' }, 'The desktop program did not answer: ' + e.message)); return; }
        for (const t of (r.tools || [])) {
            const args = el('input', { placeholder: '{"dir":"…"}', style: 'flex:1;min-width:160px;font-family:monospace;font-size:11px' }), out = el('small', { style: 'display:block;white-space:pre-wrap;color:#9cf' });
            const defaults = Object.keys(t.args || {}).length ? JSON.stringify(Object.fromEntries(Object.keys(t.args).map(k => [k, ''])), null, 0) : '{}';
            args.value = defaults;
            list.append(el('div', { class: 'tech small', style: 'margin:3px 0' },
                el('b', {}, t.id), el('small', {}, ' · ' + badge(t.permission)), el('div', { class: 'hint' }, t.about),
                el('div', { class: 'row' }, args, el('button', { onclick: async () => { out.textContent = 'working…'; try { let a = {}; try { a = JSON.parse(args.value || '{}'); } catch (e) { out.textContent = 'The arguments must be JSON.'; return; } const res = await deskCall('/api/dev', { tool: t.id, args: a }); out.textContent = (res.ok ? '✓ ' : '✗ ') + (res.msg || '') + (res.data ? '\n' + JSON.stringify(res.data).slice(0, 1200) : ''); } catch (e) { out.textContent = '✗ ' + e.message; } } }, 'Run')), out));
        }
    };
    box.append(el('h3', {}, '🛠 Developer tools'), el('p', { class: 'hint' }, 'Everything the assistant can do to a project on disk: create and read projects, edit files, make source files, inspect and validate ROMs, convert art, build, run an emulator, check an inventory, browse and fork engines, back up and restore, and the journal and doctor. Same tools, same permission levels - now with a button.'), list);
    load();
    return box;
}



/* the fix register, for the person as well as the assistant (kit/nrfixes.js) */
function fixRegisterPanel() {
    const box = el('div', {});
    if (typeof NRFixes === 'undefined') return box;
    const list = el('div', { class: 'row wrap', style: 'max-height:300px;overflow:auto' });
    for (const f of NRFixes.ALL()) list.append(el('div', { class: 'tech small', style: 'min-width:280px' },
        el('b', {}, f.id), el('small', {}, ' · ' + f.area), el('small', { style: 'display:block' }, 'Saw: ' + f.symptom),
        el('small', { style: 'display:block;color:#9c9' }, 'Fixed: ' + f.fix), f.where ? el('small', { style: 'display:block;color:#8cf;font-size:10px' }, f.where) : ''));
    const cov = (typeof NRMatrix !== 'undefined') ? (() => { try { const a = NRMatrix.audit(); return `${a.editable}/${a.total} game type + console pairs open as editable games${a.gaps.length ? ' (' + a.gaps.length + ' gaps)' : ''}`; } catch (e) { return 'coverage not measured in this window'; } })() : '';
    box.append(el('h3', {}, '🩹 Fixes made to the program, and why'),
        el('p', { class: 'hint' }, `${NRFixes.ALL().length} recorded fixes. The assistant reads the same register (fix_list / fix_about / fix_record) before inventing a new explanation. ` + cov), list);
    return box;
}

/* the program's own index: every capability, where a person finds it, and the assistant tool that does the same */
function capabilitiesPanel() {
    if (typeof NRCapabilities === 'undefined') return el('div');
    const a = NRCapabilities.audit(), box = el('div', {}), tbl = el('div', { class: 'row wrap', style: 'max-height:340px;overflow:auto' });
    for (const r of a.rows) tbl.append(el('div', { class: 'tech small', style: 'min-width:250px' },
        el('b', {}, (r.ui && r.ai ? '✓ ' : '✗ ') + r.label), el('small', {}, ' · ' + (r.where || 'any screen')), el('small', { style: 'color:#8cf;display:block;font-size:10px' }, 'AI: ' + (r.aiTools.join(', ') || 'none'))));
    box.append(el('h3', {}, '🔎 Every function, and where to find it'),
        el('p', { class: 'hint' }, `${a.rows.length} capabilities. Each one has a place in the studio and an assistant tool: ${a.rows.filter(r => r.ui && r.ai).length} have both, ${a.uiMissing.length} have no screen, ${a.aiMissing.length} have no tool. Click a tab above to use it; the assistant dock at the bottom can do the same things.`), tbl);
    return box;
}

/* ------------------------------------------------------------------ Engine kits
   Every engine the studio carries, as a complete little game you can open and then make your own: the text the player
   reads, the sprites, the textures, the backgrounds, the timeline for that engine, and prerendered screens (PNG).
   Starting a kit replaces the current project with that engine's playable starter (nrenginekit.js builds it from the
   same projects the exporters turn into ROMs), so nothing here is a mock-up. */
let kitPick = null;

/* a data: URL -> bytes, so the PNG downloads are real files */
function kitBytes(url) { const s = atob(url.slice(url.indexOf(',') + 1)), u = new Uint8Array(s.length); for (let i = 0; i < s.length; i++) u[i] = s.charCodeAt(i); return u; }

/* draw the game's opening screen at the engine's own resolution (canvas version of NREngineKit.prerender) */
async function kitScreen(P, opts = {}) {
    const K = NREngineKit, kit = (P.kit && K.get(P.kit.engine)) || K.list()[0], [W, H] = kit.screen;
    const c = el('canvas', { width: W, height: H, class: 'pix', style: 'width:' + Math.min(512, W * 2) + 'px;image-rendering:pixelated;background:#000' }), g = c.getContext('2d');
    g.imageSmoothingEnabled = false; g.fillStyle = '#3a4a6e'; g.fillRect(0, 0, W, H);
    /* the wrestling starters open on their own pre-rendered key art: draw the kit's own renderer, so this panel and
       the PNG the tests write are the same pixels instead of two approximations */
    if (kit.genre === 'wrestling') { try { const r = K.prerender(P); g.putImageData(new ImageData(new Uint8ClampedArray(r.rgba), W, H), 0, 0); return c; } catch (e) { } }
    const bgRef = P.background || (P.assets && P.assets.sky);
    if (bgRef) { try { const im = await loadImage(bgRef); const s = Math.max(1, Math.ceil(Math.max(W / im.width, H / im.height))); for (let y = 0; y < H; y += im.height * s) for (let x = 0; x < W; x += im.width * s) g.drawImage(im, x, y, im.width * s, im.height * s); } catch (e) { } }
    const L = P.levels && P.levels[opts.level | 0];
    if (L && P.tileset) {
        let ts = null; try { ts = await loadImage(P.tileset.image); } catch (e) { }
        for (let my = 0; my < L.h; my++) for (let mx = 0; mx < Math.min(L.w, Math.ceil(W / 16) + 1); mx++) {
            const t = L.map[my * L.w + mx]; if (!t) continue; const tile = (P.tileset.cols || [])[t] || 0;
            if (ts) g.drawImage(ts, tile * 16, 0, 16, 16, mx * 16, my * 16, 16, 16);
            else { g.fillStyle = ['#000', '#68a860', '#6060a0', '#c85a50'][tile % 4]; g.fillRect(mx * 16, my * 16, 16, 16); }
        }
        const st = (L.objects || []).find(o => o.type === 'start') || { x: 2, y: 8 };
        try { if (P.sprites.hero) { const im = await loadImage(P.sprites.hero.image); g.drawImage(im, 0, 0, im.width, im.height, st.x * 16, st.y * 16, im.width, im.height); } } catch (e) { }
    } else if (P.assets && P.assets.land) {
        try { const im = await loadImage(P.assets.land); for (let x = 0; x < W; x += im.width) for (let y = Math.floor(H * 0.66 / im.height) * im.height; y < H; y += im.height) g.drawImage(im, x, y); } catch (e) { }
    }
    return c;
}

/* the per-sprite pixel editor: every engine draws its own sprites from these images */
async function kitSpriteEditor(key) {
    const s = P.sprites[key]; if (!s) return;
    const sc = 10, cv = el('canvas', { width: s.w * sc, height: s.h * sc, class: 'pix', style: 'image-rendering:pixelated;cursor:crosshair;touch-action:none' }), g = cv.getContext('2d');
    const im = await loadImage(s.image); const c0 = el('canvas', { width: s.w, height: s.h }), g0 = c0.getContext('2d'); g0.imageSmoothingEnabled = false; g0.drawImage(im, 0, 0);
    const px = g0.getImageData(0, 0, s.w, s.h), pal = ['#000000', '#ffffff', '#e84a4a', '#4ae87a', '#4a9be8', '#ffd24a', '#8a5ae8', '#c9a66b'];
    let col = '#000000', erase = false;
    const draw = () => { g.imageSmoothingEnabled = false; g.clearRect(0, 0, cv.width, cv.height); g.drawImage(c0, 0, 0, cv.width, cv.height); g.strokeStyle = '#333'; for (let x = 1; x < s.w; x++) { g.beginPath(); g.moveTo(x * sc, 0); g.lineTo(x * sc, cv.height); g.stroke(); } for (let y = 1; y < s.h; y++) { g.beginPath(); g.moveTo(0, y * sc); g.lineTo(cv.width, y * sc); g.stroke(); } };
    const put = (e) => { const r = cv.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / (r.width / s.w)), y = Math.floor((e.clientY - r.top) / (r.height / s.h)); if (x < 0 || y < 0 || x >= s.w || y >= s.h) return;
        const d = g0.getImageData(x, y, 1, 1); if (erase) { d.data[3] = 0; } else { const c = parseInt(col.slice(1), 16); d.data[0] = c >> 16 & 255; d.data[1] = c >> 8 & 255; d.data[2] = c & 255; d.data[3] = 255; } g0.putImageData(d, x, y); draw(); };
    let down = false; cv.onpointerdown = e => { down = true; put(e); }; cv.onpointermove = e => { if (down) put(e); }; window.addEventListener('pointerup', () => down = false);
    const sw = el('div', { class: 'row wrap' }, ...pal.map(c => el('button', { style: 'background:' + c + ';width:24px;height:24px;border-radius:4px;border:2px solid #555', onclick: () => { col = c; erase = false; } })), el('button', { class: 'alt', onclick: () => { erase = true; } }, 'Eraser'));
    const body = el('div', {}, el('p', { class: 'hint' }, `Draw ${s.w}×${s.h} pixels for "${key}". The engine reads this image as an animation strip: ${s.frames} frame(s) of ${s.w} wide, all ${s.h} tall.`), cv, sw);
    const m = modal('Sprite editor: ' + key, body, [['Save sprite', () => { P.sprites[key].image = c0.toDataURL('image/png'); imgCache.clear(); dirty = true; renderAll(); }, 'go'], ['Cancel', () => true, 'alt']]);
    draw();
    return m;
}

async function kitTab(main) {
    const K = NREngineKit, box = el('div', { class: 'pane' });
    const inv = K.inventory(), sum = K.summary(), status = K.statusOf;
    const badge = r => { const s = status(r.id) || r; return (K.STATUS_LABEL[s.kind] || s.kind) + (s.gaps && s.gaps.length ? ' · ' + s.gaps.length + ' gap' + (s.gaps.length === 1 ? '' : 's') : ''); };
    box.append(el('h2', {}, '🧰 Engine kits: playable starters, with gaps marked'),
        el('p', { class: 'hint' }, 'One starter per engine the studio carries, with its text, sprites, textures, backgrounds, timeline and a prerenderer. A starter is not the same as a finished engine: the badge says whether it is a built ROM, a PC page, source only, or only an editor. Gaps are listed under the selected engine and in the plan checklist below.'));
    box.append(el('p', { class: 'hint' }, `${sum.rom} built-ROM starters · ${sum.host} PC/HTML starter · ${sum.romNoKit} ROM with no starter · ${sum.sourceOnly} source only · ${sum.hostTest} host-test only · ${sum.studioOnly + sum.editorRom + sum.partialRom} studio/editor-only or partial · ${sum.withGaps} rows carry an explicit gap.`));

    /* pick an engine */
    const cards = el('div', { class: 'row wrap' });
    for (const kit of K.list()) {
        const on = (P && P.kit && P.kit.engine === kit.id) || kitPick === kit.id, s = status(kit.id) || {};
        cards.append(el('div', { class: 'card' + (on ? ' on' : ''), style: 'width:210px;cursor:pointer', onclick: () => { kitPick = kit.id; renderAll(); } },
            el('b', {}, kit.name), el('small', {}, kit.console.toUpperCase() + ' · ' + kit.makes),
            el('small', { style: 'display:block;color:' + (s.kind === 'rom' || s.kind === 'host' ? '#8fd18f' : '#f0b45a') + ';font-size:11px' }, badge(kit)),
            el('small', { class: 'hint' }, kit.note)));
    }
    box.append(cards);
    /* the engines that have no starter are listed, not hidden behind a coverage count */
    const extra = inv.extras;
    if (extra.length) box.append(el('h3', {}, 'Engines not in the kit list'),
        el('p', { class: 'hint' }, 'These have source, a ROM, an editor or a host test, but not a complete starter kit. They are listed so the list above is not mistaken for the whole engine tree.'),
        el('div', { class: 'row wrap' }, ...extra.map(e => el('div', { class: 'tech small', style: 'min-width:250px' },
            el('b', {}, e.name), el('small', {}, ' · ' + (K.STATUS_LABEL[e.kind] || e.kind)),
            el('small', { style: 'display:block;color:#f0b45a' }, (e.gaps || []).join(' ') || 'No gap recorded.'),
            el('small', { style: 'display:block;color:#8cf;font-size:10px' }, 'Export: ' + e.export + ' · Source: ' + e.source)))));

    const sel = K.get(kitPick || (P && P.kit && P.kit.engine));
    if (!sel) { box.append(el('p', { class: 'hint' }, 'Pick an engine above to see its starter and what you can edit.')); main.append(box); return; }
    const playing = !!(P && P.kit && P.kit.engine === sel.id), ssel = status(sel.id) || {};
    box.append(el('h3', {}, sel.name + ' — ' + sel.makes),
        el('p', { style: 'margin:4px 0;color:' + (ssel.kind === 'rom' || ssel.kind === 'host' ? '#8fd18f' : '#f0b45a') }, badge(sel) + ' · ' + (ssel.studio || 'no studio player') + ' · exports ' + (ssel.export || 'nothing') + (ssel.checked ? ' · checked: ' + ssel.checked : '')),
        (ssel.gaps || []).length ? el('div', { class: 'tech small', style: 'border-left:3px solid #f0b45a;padding-left:8px' }, el('b', {}, 'What is still missing'), ...ssel.gaps.map(g => el('div', {}, '• ' + g))) : el('p', { class: 'hint' }, 'No known engine gap in this starter.'),
        el('div', { class: 'row wrap' },
            el('button', { class: 'go', onclick: () => { try { P = K.start(sel.id, { title: sel.name }); curLevel = 0; dirty = true; renderAll(); notify('Opened the ' + sel.name + ' starter. Press ▶ Play to try it, then edit the text, sprites, textures and background below.'); } catch (e) { notify('Could not open the starter: ' + e.message); } } }, playing ? '↻ Start this starter again' : '▶ Open this starter'),
            el('button', { class: 'alt', onclick: () => testPlay() }, 'Play it'),
            el('button', { class: 'alt', onclick: () => { tab = 'timeline'; renderAll(); } }, '🧭 Its timeline'),
            el('button', { class: 'alt', onclick: () => { tab = 'fix'; renderAll(); } }, '🩺 Check it')),
        el('p', { class: 'hint' }, `Exports as ${sel.exportName} for ${sel.console.toUpperCase()} on ${sel.screen[0]}×${sel.screen[1]}.`));

    if (!playing) { box.append(el('p', { class: 'hint' }, 'Open the starter to edit its text, sprites, textures and background.')); main.append(box); return; }

    const counts = K.editable(P);
    box.append(el('p', {}, `This game has ${counts.text} editable strings, ${counts.sprites} sprites, ${counts.textures} textures, ${counts.backgrounds} backgrounds and ${counts.timeline} timeline steps.`));

    /* the full game plan for this engine: every item the studio's audits name, checked on this project */
    if (typeof NRPlan !== 'undefined') {
        const plan = NRPlan.audit(P, sel), mark = s => s === 'done' ? '✓' : s === 'partial' ? '◐' : s === 'na' ? '–' : '✗';
        const rows = el('div', { class: 'row wrap' });
        for (const it of plan.items) rows.append(el('div', { class: 'tech small' + (it.status === 'missing' ? '' : ''), title: it.why || '' }, el('b', {}, mark(it.status) + ' ' + it.label), it.note ? el('small', {}, ' ' + it.note) : ''));
        for (const c of plan.caps) rows.append(el('div', { class: 'tech small' }, el('b', {}, mark(c.status) + ' ' + c.label), c.note ? el('small', {}, ' ' + c.note) : ''));
        const capGaps = plan.caps.filter(c => c.status === 'partial').length + plan.caps.filter(c => c.status === 'missing').length;
        box.append(el('h3', {}, '📋 Full game plan for this engine'),
            el('p', { class: 'hint' }, `What a finished game on ${sel.name} has to contain, checked on this project: ${plan.done} done, ${plan.partial} partial, ${plan.missing} missing, ${plan.na} not on this console.${capGaps ? ' ' + capGaps + ' engine-specific item(s) are still partial or missing - they are marked ◐/✗ and are not counted as finished.' : ' The shared plan items pass; the engine-specific list below is the honest gap list.'}`), rows,
            el('div', { class: 'row wrap' },
                el('button', { onclick: () => { const r = NRPlan.complete(P, sel); dirty = true; renderAll(); notify(r.filled.length ? 'Added: ' + r.filled.join(', ') + '.' : 'The shared plan items were already present; the engine gaps above are separate and are not filled by this button.' + (r.problems.length ? ' ' + r.problems.join(' ') : '')); } }, '✓ Complete shared plan items'),
                el('button', { class: 'alt', onclick: () => { P.planShown = true; dirty = true; renderAll(); } }, 'Refresh the checklist')));
    }

    /* 1. text */
    const tx = el('div', {});
    for (const t of K.texts(P)) {
        tx.append(el('div', { class: 'row', style: 'margin:3px 0' }, el('label', { style: 'min-width:190px;font-size:12px' }, t.label),
            t.long ? el('textarea', { style: 'flex:1;min-height:38px', onchange: e => { K.setText(P, t.path, e.target.value); dirty = true; } }, t.value)
                : el('input', { style: 'flex:1', value: t.value, onchange: e => { K.setText(P, t.path, e.target.value); dirty = true; renderAll(); } })));
    }
    box.append(el('h3', {}, '📝 Text'), el('p', { class: 'hint' }, 'Every string the player reads in this engine: title, levels, cutscenes and dialogue. Changes go straight into the game.'), tx);

    /* 2. sprites */
    const sp = el('div', { class: 'row wrap' });
    for (const s of K.spriteRoles(P)) {
        const d = el('div', { class: 'pick', style: 'padding:4px;width:96px;text-align:center' },
            el('div', { class: 'hint', style: 'font-size:10px' }, s.label), el('div', { class: 'hint', style: 'font-size:10px' }, `${s.w}×${s.h} · ${s.frames}f`));
        const cv = el('canvas', { width: s.w * 2, height: s.h * 2, class: 'pix', style: 'image-rendering:pixelated;background:#222' }); d.append(cv);
        loadImage(s.ref).then(im => { const g = cv.getContext('2d'); g.imageSmoothingEnabled = false; g.drawImage(im, 0, 0, im.width, im.height, 0, 0, s.w * 2, s.h * 2); }).catch(() => { });
        d.append(el('button', { style: 'font-size:11px;margin-top:2px', onclick: () => kitSpriteEditor(s.key) }, '✏ Edit pixels'));
        const role = s.key;
        const sel = el('select', { style: 'font-size:11px;max-width:90px', onchange: e => { const l = LIB.sprites.find(x => x.id === e.target.value); if (!l) return; P.sprites[role] = Object.assign({}, P.sprites[role], { image: 'lib:' + l.png, w: l.w, h: l.h, frames: l.frames }); imgCache.clear(); dirty = true; renderAll(); } },
            el('option', { value: '' }, 'library…'), ...LIB.sprites.filter(l => l.w === s.w).slice(0, 40).map(l => el('option', { value: l.id }, l.name)));
        d.append(sel); sp.append(d);
    }
    box.append(el('h3', {}, '🧍 Sprites'), el('p', { class: 'hint' }, 'The sprites this engine draws, what each one does in the game, and two ways to change it: draw the pixels here, or swap in a sheet from the library.'), sp);

    /* 3. textures */
    const tex = el('div', { class: 'row wrap' });
    for (const t of K.textures(P)) {
        const d = el('div', { class: 'pick', style: 'padding:4px;width:150px' }, el('b', { style: 'font-size:11px' }, t.label), el('div', { class: 'hint', style: 'font-size:10px' }, `${t.w}×${t.h} · ${t.bpp}bpp · ${t.present ? 'set' : 'not set'}`));
        if (t.ref) { const cv = el('canvas', { width: 64, height: 64, class: 'pix', style: 'image-rendering:pixelated;background:#222;width:64px' }); d.append(cv); loadImage(t.ref).then(im => { const g = cv.getContext('2d'); g.imageSmoothingEnabled = false; g.drawImage(im, 0, 0, 64, 64); }).catch(() => { }); }
        if (t.slot === 'tileset') d.append(el('select', { style: 'font-size:11px;max-width:140px', onchange: e => { const l = LIB.tilesets.find(x => x.id === e.target.value); if (!l) return; P.tileset.image = 'lib:' + l.png; imgCache.clear(); dirty = true; renderAll(); } },
            el('option', { value: '' }, 'tile sheet…'), ...LIB.tilesets.map(l => el('option', { value: l.id }, l.name))));
        else d.append(el('input', { type: 'file', accept: 'image/*', onchange: async e => { const f = e.target.files[0]; if (!f) return; P.assets = P.assets || {}; P.assets[t.slot.split('.')[1]] = await fileToDataUrl(f); dirty = true; renderAll(); } }));
        tex.append(d);
    }
    box.append(el('h3', {}, '🧱 Textures'), el('p', { class: 'hint' }, 'What the engine paints its world with: the tile sheet for the 2D games, the sky / ground / wall textures for the 3D ones (checked against the console\'s limits in the Graphics tab).'), tex);

    /* 4. backgrounds */
    const bgs = el('div', { class: 'row wrap' });
    for (const b of K.backgrounds(P)) {
        const d = el('div', { class: 'pick', style: 'padding:4px;width:150px' }, el('b', { style: 'font-size:11px' }, b.label), el('div', { class: 'hint', style: 'font-size:10px' }, b.present ? 'set' : 'none yet'));
        if (b.ref) { const cv = el('canvas', { width: 128, height: 64, class: 'pix', style: 'image-rendering:pixelated;background:#222' }); d.append(cv); loadImage(b.ref).then(im => { const g = cv.getContext('2d'); g.imageSmoothingEnabled = false; g.drawImage(im, 0, 0, 128, 64); }).catch(() => { }); }
        if (b.slot === 'background') d.append(el('select', { style: 'font-size:11px;max-width:140px', onchange: async e => { const l = LIB.backgrounds.find(x => x.id === e.target.value); if (!l) return; P.background = 'lib:' + l.png; dirty = true; renderAll(); } },
            el('option', { value: '' }, 'backdrop…'), ...LIB.backgrounds.map(l => el('option', { value: l.id }, l.name))));
        else if (typeof assetList === 'function') d.append(el('select', { style: 'font-size:11px;max-width:140px', onchange: async e => { const it = assetList('sky').find(x => x.id === e.target.value); if (!it) return; P.assets = P.assets || {}; P.assets.sky = it.ref; if (typeof assetBackdrop === 'function') await assetBackdrop(); dirty = true; renderAll(); } },
            el('option', { value: '' }, 'skyline…'), ...assetList('sky').map(x => el('option', { value: x.id }, x.name))));
        bgs.append(d);
    }
    box.append(el('h3', {}, '🌆 Backgrounds'), el('p', { class: 'hint' }, 'The backdrop behind the game (2D engines) and the skyline the 3D engines draw. Any picture you import in the Asset library shows up here too.'), bgs);

    /* 5. timeline */
    box.append(el('h3', {}, '🧭 Timeline'),
        el('p', { class: 'hint' }, `This engine's game already has ${K.timeline(P, sel.id).length} steps (title, the parts of the game, the ending). Rebuild it if you changed the levels or the mode, then edit it in the Timeline tab: order, branches, dialogue, music.`),
        el('div', { class: 'row wrap' },
            el('button', { onclick: () => { P.timeline = K.timeline(P, sel.id); dirty = true; renderAll(); } }, '↻ Rebuild timeline for this engine'),
            el('button', { class: 'alt', onclick: () => { tab = 'timeline'; renderAll(); } }, 'Open the Timeline')));

    /* 6. prerendered graphics */
    const prev = el('div', { class: 'row wrap' }), cv = await kitScreen(P);
    const addShot = async (label, canvas) => {
        const wrap = el('div', {}, el('b', { style: 'font-size:11px' }, label), canvas, el('button', { class: 'alt', style: 'display:block;margin-top:2px', onclick: () => download((P.meta.title || 'screen').replace(/\W+/g, '_') + '_' + label.replace(/\W+/g, '_') + '.png', kitBytes(canvas.toDataURL('image/png')), 'image/png') }, 'Download PNG'));
        prev.append(wrap);
    };
    await addShot('Opening screen', cv);
    /* the title card and the sprite sheet use the kit's own renderer through a canvas */
    const card = el('canvas', { width: sel.screen[0], height: sel.screen[1], class: 'pix', style: 'image-rendering:pixelated;background:#000' });
    const cg = card.getContext('2d'); cg.imageSmoothingEnabled = false;
    if (sel.genre === 'wrestling') { try { const r = NREngineKit.card(P); cg.putImageData(new ImageData(new Uint8ClampedArray(r.rgba), card.width, card.height), 0, 0); } catch (e) { cg.drawImage(cv, 0, 0); } }
    else {
        cg.drawImage(cv, 0, 0); cg.fillStyle = 'rgba(0,0,0,.55)'; cg.fillRect(0, 0, card.width, card.height);
        cg.fillStyle = '#fff'; cg.font = 'bold ' + Math.max(10, Math.min(28, Math.floor(card.width / Math.max(6, P.meta.title.length)))) + 'px monospace'; cg.textAlign = 'center';
        cg.fillText(String(P.meta.title).toUpperCase(), card.width / 2, card.height / 2);
        if (P.meta.tagline) { cg.font = '8px monospace'; cg.fillText(P.meta.tagline, card.width / 2, card.height / 2 + 18); }
    }
    await addShot('Title card', card);
    const sheet = el('canvas', { width: 384, height: 96, class: 'pix', style: 'image-rendering:pixelated;background:#20242c' }), sg = sheet.getContext('2d'); sg.imageSmoothingEnabled = false;
    let n = 0; for (const s of K.sprites(P)) { try { const im = await loadImage(s.ref); const cx = (n % 8) * 48, cy = Math.floor(n / 8) * 48; sg.drawImage(im, 0, 0, Math.min(48, s.w * Math.min(s.frames, 3)), Math.min(48, s.h), cx, cy, Math.min(48, s.w * Math.min(s.frames, 3)), Math.min(48, s.h)); } catch (e) { } n++; }
    await addShot('Sprite sheet', sheet);
    box.append(el('h3', {}, '🖼 Prerendered graphics'), el('p', { class: 'hint' }, 'Rendered from this game right now at the engine\'s own resolution, ready to use as a screenshot, a title card, a store picture or art to paint over. The same renderer writes PNGs headlessly for the tests (kit/nrenginekit.js).'), prev);

    main.append(box);
}
