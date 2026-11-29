/* Templates, Arcade games and "Make me a game" (v1.1). One starter for every game type; works offline, the AI is optional. */
const TPL = { family: 'All', ai: { kind: (typeof window !== 'undefined' && window.NR_DESKTOP) ? 'bundled' : 'none', url: '', model: '' }, log: [], busy: false };
function tplBase() { return (P && P.sprites && P.tileset && P.songs && P.songs.length) ? P : EXAMPLE; }
/* Every new game starts with a Timeline plan: title -> the game's own sections -> credits. NRTimeline.forProject
 * knows every game type (platformer, race, RPG, fight, puzzle, rhythm, bracelet shop, god sim, every arcade engine),
 * so a game of any kind opens on a timeline that already contains its own game. Each section is editable in the
 * Timeline tab and in the tab that owns it. */
function tplTimeline(p, r) {
    const T = NRTimeline, ttl = (p.arcade && p.arcade.cfg && p.arcade.cfg.title) || (p.meta && p.meta.title) || p.title || p.name || 'My Game';
    const own = T.forProject(p, r && r.engine);
    return [T.step('title', { title: 'Title screen', text: ttl }), ...own, T.step('credits', { title: 'Credits' })];
}
function applyResult(r) {
    P = r.project; curLevel = 0; imgCache.clear();
    if (r.engine === 'world') { syncWorldTilesets(); P.world = (r.kind === 'survival' ? NRWorld.berea : NRWorld.starterTown)(P, (P.style || 'classic') + '_town'); castStarter(); if (r.player) Object.assign(P.world.player, r.player); }
    if (!Array.isArray(P.timeline) || !P.timeline.length) { try { P.timeline = tplTimeline(P, r); } catch (e) { console.warn('timeline plan', e); } }
    tab = r.tab; dirty = true; renderAll();
}
function useTemplate(id, o) {
    const go = () => applyResult(NRTemplates.apply(id, tplBase(), Object.assign({ theme: 'forest', levels: 3, seed: Date.now() % 100000, console: (P && P.console) || 'pc' }, o || {})));
    if (P && dirty) { const m = modal('Start a new game?', el('p', {}, 'This replaces the game you are working on. Save it first if you want to keep it.'), [['Cancel', () => true, 'alt'], ['Start new game', () => { go(); return true; }, 'go']]); return m; }
    go();
}
function templatesTab(main) {
    const all = NRTemplates.all(), fams = ['All', ...new Set(all.map(t => t.family))], box = el('div', { class: 'pane' });
    box.append(el('h2', {}, '📦 Templates: a ready game for every kind of game'), el('p', { class: 'hint' }, `${all.length} starters. Pick one and you get a game that already plays; change anything after. "Plays on" shows what you can export it as today.`),
        el('div', { class: 'row wrap' }, ...fams.map(f => el('button', { class: 'mini ' + (TPL.family === f ? '' : 'alt'), onclick: () => { TPL.family = f; renderAll(); } }, f))));
    const grid = el('div', { class: 'cards' });
    for (const t of all.filter(t => TPL.family === 'All' || t.family === TPL.family)) grid.append(el('div', { class: 'card' }, el('b', {}, t.name), el('small', {}, t.family), el('p', {}, t.about), el('small', {}, 'Plays on: ' + t.runs.join(', ')), (MEASURED.genres[t.id] ? el('small', { style: 'color:#8cf' }, 'Measured from ' + MEASURED.genres[t.id].games + ' real game' + (MEASURED.genres[t.id].games > 1 ? 's' : '')) : ''), t.note ? el('small', { style: 'color:#ffd37a' }, t.note) : '', el('button', { class: 'go', onclick: () => useTemplate(t.id, { title: t.name }) }, 'Use this template')));
    box.append(grid); main.append(box);
}
/* ------------------------------------------------------------------ Arcade tab */
function arcadeTab(main) {
    const box = el('div', { class: 'pane' });     box.append(el('h2', {}, '🕹 Arcade games'), el('p', { class: 'hint' }, Object.keys(NRArcade.MODES).length + ' playable games: shoot-em-ups (endless waves or a four-stage campaign 4-stage campaign), breakout, racing, first-person shooter, beat-em-up, falling blocks, memory, town builder, hoops, baseball, rail shooter, arcade room, claw machine, air hockey and a colouring book. Change the numbers and colours, press Play, then export a page that plays offline with an Xbox controller.'));
    box.append(packPicker('arcade'));
    if (!P.arcade) { box.append(el('div', { class: 'cards' }, ...Object.entries(NRArcade.MODES).map(([k, m]) => el('div', { class: 'card' }, el('b', {}, m.name), el('small', {}, m.controls), el('button', { class: 'go', onclick: () => { P.arcade = { mode: k, cfg: Object.assign({}, NRArcade.DEFAULTS[k]) }; dirty = true; renderAll(); } }, 'Start')))));
        main.append(box); return; }
    const A = P.arcade, def = NRArcade.DEFAULTS[A.mode], fields = el('div', { class: 'row wrap' });
    box.append(el('div', { class: 'row wrap' }, el('label', {}, 'Game ', el('select', { onchange: e => { const old = A.cfg; A.mode = e.target.value; A.cfg = Object.assign({}, NRArcade.DEFAULTS[A.mode], { title: old.title, color: old.color, color2: old.color2 }); dirty = true; renderAll(); } }, ...Object.entries(NRArcade.MODES).map(([k, m]) => el('option', Object.assign({ value: k }, A.mode === k ? { selected: '' } : {}), m.name)))), el('small', {}, NRArcade.MODES[A.mode].controls)));
    { const e3 = { warfare3d: 'warfare', sandbox3d: 'sandbox', side3d: 'sandbox', store3d: 'store', rpg3d: 'rpg', skate: 'skate', frontier3d: 'frontier' }[A.mode]; if (e3) box.append(packPicker3d(e3)); }
    if (A.mode === 'alife' && NRArcade.CELESTIAL) {
        const CEL = NRArcade.CELESTIAL, cel = A.cfg.celestial = Object.assign({ preset: 'choir' }, A.cfg.celestial || {}), eff = CEL.resolve(A.cfg);
        const setCel = (k, v) => { cel[k] = v; dirty = true; renderAll(); };
        const num = (k, n, mn, mx) => el('label', {}, n + ' ', el('input', { type: 'number', min: mn, max: mx, value: eff[k], style: 'width:62px', onchange: e => setCel(k, Math.max(mn, Math.min(mx, Math.round(+e.target.value || 0)))) }));
        const col = (k, n) => el('label', {}, n + ' ', el('input', { type: 'color', value: NRPresets.hex(eff[k]), title: 'Saved in this project and used by the PC / Xbox life sim', onchange: e => setCel(k, NRPresets.rgb(e.target.value)) }));
        const cards = el('div', { class: 'cards' }, ...CEL.presets.map(p => el('div', { class: 'card' + (eff.preset === p.id ? ' on' : ''), onclick: () => { A.cfg.celestial = { preset: p.id }; dirty = true; renderAll(); } },
            el('b', {}, p.name), el('small', {}, p.about), el('button', { class: 'go', onclick: e => { e.stopPropagation(); A.cfg.celestial = { preset: p.id }; dirty = true; renderAll(); } }, eff.preset === p.id ? 'Using this look' : 'Use this look'))));
        box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '👁 Celestial identity — the life sim\'s own look'),
            el('p', { class: 'hint' }, 'A cute-alien household that ages into many-eyed, haloed and winged forms: enormous glossy eyes, pastel skin, antennae, gold rings and a violet chapel of a home. This whole identity is exclusive to Artificial Life; other games keep their own signature screen grade in the Style lab.'),
            cards,
            el('div', { class: 'row wrap' }, el('label', {}, 'Form mix ', el('select', { onchange: e => setCel('mix', e.target.value) }, ...[['mixed', 'Cute and awe mixed'], ['alien', 'Mostly cute aliens'], ['angel', 'Mostly seraphim'], ['awe', 'Mostly watchers and thrones']].map(([v, n]) => { const o = el('option', { value: v }, n); if ((eff.mix || 'mixed') === v) o.selected = true; return o; })))),
            el('div', { class: 'row wrap' }, num('eyes', 'Orbiting eyes', 0, 10), num('wingsN', 'Wing pairs', 0, 3), num('haloN', 'Halo rings', 0, 2), num('antennae', 'Antennae', 0, 2), num('orbs', 'Floating orbs', 0, 8), el('label', {}, el('input', { type: 'checkbox', checked: !!eff.stars, onchange: e => setCel('stars', e.target.checked ? 1 : 0) }), ' Ceiling stars')),
            el('div', { class: 'row wrap' }, col('wall', 'Wall'), col('floor', 'Floor'), col('trim', 'Gold trim'), col('accent', 'Glow'), col('accent2', 'Second glow'), col('halo', 'Halo'), col('wing', 'Wings'), col('aura', 'Aura')),
            el('p', { class: 'hint' }, 'Every number and colour here is a live scene setting: it is saved with the project, used by Play and by the PC / Xbox export. The DS / N64 / PlayStation life-sim ROMs are not built yet, so there is no cartridge art to redraw.')));
    }
    for (const [k, v] of Object.entries(def)) { if (k === 'enemyTypes' || k === 'celestial') continue; const cur = A.cfg[k] == null ? v : A.cfg[k];
        fields.append(el('label', {}, k === 'color' ? 'Main colour ' : k === 'color2' ? 'Second colour ' : k.replace(/([A-Z])/g, ' $1').replace(/^./, c => c.toUpperCase()) + ' ',
            k === 'sport' ? el('select', { onchange: e => { A.cfg.sport = e.target.value; dirty = true; renderAll(); } }, ...['skate', 'snow', 'bmx'].map(s => { const o = el('option', { value: s }, { skate: 'Skateboard', snow: 'Snowboard', bmx: 'BMX' }[s]); if ((A.cfg.sport || 'skate') === s) o.selected = true; return o; })) : typeof v === 'number' ? el('input', { type: 'number', value: cur, style: 'width:70px', onchange: e => { A.cfg[k] = +e.target.value; dirty = true; } }) : /^#/.test(v) ? el('input', { type: 'color', value: cur, onchange: e => { A.cfg[k] = e.target.value; dirty = true; } }) : el('input', { value: cur, onchange: e => { A.cfg[k] = e.target.value; dirty = true; } }))); }
    const songSel = (key, label, dflt) => el('label', {}, label + ' ', el('select', { onchange: e => { A.cfg[key] = +e.target.value; dirty = true; } }, ...[['0', '(none)'], ...(P.songs || []).slice(0, 8).map((s, i) => [String(i + 1), s.name || 'Song ' + (i + 1)])].map(([v, n]) => { const o = el('option', { value: v }, n); if (String(A.cfg[key] == null ? dflt : A.cfg[key]) === v) o.selected = true; return o; })));
    if (A.mode === 'shmup' || A.mode === 'gradius') fields.append(el('label', {}, 'Campaign ', el('select', { onchange: e => { A.cfg.campaign = e.target.value; dirty = true; } }, ...[['', 'Endless waves'], ['gradius', 'four-stage campaign: 4 stages, carrier power-ups']].map(([v, n]) => { const o = el('option', { value: v }, n); if (String(A.cfg.campaign || '') === v) o.selected = true; return o; }))));
    fields.append(songSel('song', 'Music while playing', 1), songSel('titleSong', 'Title music', 0));
    if (A.mode === 'skate') {   /* 3D skate game (engine/skate3d): the same game as the ROM, so only the settings the ROM reads are shown */
        fields.replaceChildren();
        const S3 = { park: 0, seconds: 120, goalScore: 0, maxSpeed: 4.2, ollie: 4.14, gravity: .24, sex: 0, skin: 2, hair: 0, hairc: 1, eyes: 1, beard: 0, top: 1, pants: 2, boots: 4, skaterHeight: 1, skaterBuild: 1 };
        if (!A.cfg.__s3) { A.cfg = Object.assign({}, S3, A.cfg, { ollie: A.cfg.ollie === 4.6 ? 4.14 : A.cfg.ollie, spot: A.cfg.spot || 0, __s3: 1 }); }
        const set = (k, v) => { A.cfg[k] = v; if (k === 'park') A.cfg.spot = v; dirty = true; }, num = (k, label, step) => el('label', {}, label + ' ', el('input', { type: 'number', step: step || 1, value: A.cfg[k] == null ? S3[k] : A.cfg[k], style: 'width:78px', onchange: e => set(k, +e.target.value) }));
        const feel = (name, o, tip) => el('button', { class: 'alt', title: tip, onclick: () => { Object.assign(A.cfg, o); dirty = true; renderAll(); } }, name);
        box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '🛹 3D skate game (the same engine as the DS ROM)'),
            el('div', { class: 'row wrap' }, el('label', {}, 'Park ', el('select', { onchange: e => { set('park', +e.target.value); renderAll(); } }, ...['Plaza (rails, stairs, dumpster)', 'Bowl (vert and pool)', 'Street (long run with gaps)'].map((n, i) => { const o = el('option', { value: i }, n); if ((A.cfg.park || 0) === i) o.selected = true; return o; }))), num('seconds', 'Session seconds'), num('goalScore', 'Score goal (0 = park default)', 500)),
            el('div', { class: 'row wrap' }, num('maxSpeed', 'Top speed', .1), num('ollie', 'Ollie pop', .05), num('gravity', 'Gravity', .01), el('small', {}, 'Defaults are the numbers measured from a DS skateboarding game (33-frame ollie, about 20 frames of pushing to top speed).')),
            el('div', { class: 'row wrap' }, el('b', {}, 'Feel: '), feel('Sk8land (measured)', { maxSpeed: 4.2, ollie: 4.14, gravity: .24 }, 'The measured numbers'), feel('Floaty', { maxSpeed: 4.2, ollie: 4.4, gravity: .19 }, 'Longer air time'), feel('Heavy and fast', { maxSpeed: 5.2, ollie: 4.0, gravity: .30 }, 'Short hops, high speed')),
            el('div', { class: 'row wrap' }, el('b', {}, 'Skater: '), num('sex', 'Sex 0/1'), num('skin', 'Skin 0-7'), num('hair', 'Hair 0-7'), num('hairc', 'Hair colour 0-7'), num('eyes', 'Eyes 0-3'), num('beard', 'Beard 0-3'), num('top', 'Top 0-9'), num('pants', 'Pants'), num('boots', 'Boots'), num('skaterHeight', 'Height', .05), num('skaterBuild', 'Build', .05)),
            el('p', { class: 'hint' }, 'Park layouts, rails and the trick list are built into the ROM for now. They are not editable here yet.')));
    }
    if (A.mode === 'sandbox3d' || A.mode === 'side3d') {
        const cur = (Array.isArray(A.cfg.enemyTypes) ? A.cfg.enemyTypes : String(A.cfg.enemyTypes || '').split(',')).map(s => s.trim()), checks = {};
        box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '👾 Enemies in the 3D world'),
            el('p', { class: 'hint' }, 'Tick the kinds that can appear. The 3D level builder\u2019s Enemy tool places a specific kind; with no map, the island cycles the kinds you tick here.'),
            el('div', { class: 'row wrap' }, ...NRArcade.NRSandbox.ENEMIES.map(E => { const cb = el('input', { type: 'checkbox' }); cb.checked = cur.indexOf(E.id) >= 0; checks[E.id] = cb;
                cb.onchange = () => { const on = NRArcade.NRSandbox.ENEMIES.map(q => q.id).filter(id => checks[id].checked); A.cfg.enemyTypes = on.length ? on : ['walker']; dirty = true; };
                return el('label', { title: E.about }, cb, ' ' + E.name); })),
            el('p', { class: 'hint' }, NRArcade.NRSandbox.ENEMIES.map(E => E.name + ': ' + E.about).join(' '))));
    }
    /* presets built from the ROM data (city-driving / wasteland RPG tables, skateboard physics, measured movement) + the systems this game type uses */
    const prNames = NR3DPresets.list(A.mode);
    if (prNames.length) box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '🎯 Presets from the ROM data'), el('div', { class: 'row wrap' }, ...prNames.map(n => el('button', { class: 'alt', title: 'Fills in the numbers below from the scanned game data', onclick: () => { A.cfg = NR3DPresets.apply(A.mode, n, A.cfg); dirty = true; renderAll(); } }, n.replace(/ \(.*$/, ''))))));
    const gt = (GENRES.types || []).find(g => g.id === P.genre), ms = ((MEASURED || {}).genres || {})[P.genre];
    if (gt) box.append(el('details', {}, el('summary', {}, '📚 Systems behind this game type'), el('p', { class: 'hint' }, `${gt.name} uses: ${(gt.systems || []).join(' · ') || '-'}.` + (ms ? ` Measured across ${ms.games} scanned games (${(ms.platforms || []).join(', ')}): median ${ms.medianMB} MB, ${ms.medianRoutines} routines, hardware use ${Object.entries(ms.hardwareShare || {}).map(([k, v]) => k + ' ' + v + '%').join(', ')}.` : '') + ' The Technique Library tab lists the numbers pulled from each ROM.')));
    box.append(fields, el('div', { class: 'row' }, A.mode === 'skate' ? el('small', { class: 'hint' }, 'No in-editor preview for the 3D skate game yet: export the DS ROM to play it. ') : el('button', { class: 'go', onclick: playArcade }, '▶ Play'), el('button', { class: 'go', onclick: exportArcade }, A.mode === 'skate' ? '⬇ Export PC page (simple side-view version)' : '⬇ Export PC game page (.html)'), el('button', { class: 'go', onclick: exportArcadeDS }, '⬇ Export Nintendo DS ROM (.nds)'), A.mode === 'basketball' ? el('button', { class: 'go', onclick: exportBasketSnes }, '⬇ Export SNES ROM (.sfc)') : '', A.mode === 'combat' ? el('button', { class: 'go', onclick: () => exportArcadeSoft('n64') }, '⬇ Export Nintendo 64 ROM (.z64)') : '', A.mode === 'combat' ? el('button', { class: 'go', onclick: () => exportArcadeSoft('psx') }, '⬇ Export PlayStation (.exe)') : '', el('button', { class: 'alt', onclick: () => { P.arcade = null; dirty = true; renderAll(); } }, 'Pick another game')),
        el('p', { class: 'hint' }, 'The page works offline, with keyboard or an Xbox controller. The DS ROM has the game on the top screen and a touch panel on the bottom (score, minimap, controls). Copy it to roms/NDS on your RG DS Plus.'));
    main.append(box);
}
async function playArcade() {
    const A = P.arcade, cv = el('canvas', { width: 320, height: 240, class: 'pix play' }), k = {}; cv.style.cssText = 'width:100%;max-width:640px;height:auto;aspect-ratio:4/3;display:block;margin:0 auto;image-rendering:pixelated;background:#111'
    const kd = e => { k[e.key] = true; if (e.key === ' ') k.z = true; if (e.key === 'Escape') close(); if (e.key.startsWith('Arrow') || e.key === ' ') e.preventDefault(); }, ku = e => { k[e.key] = false; if (e.key === ' ') k.z = false; };
    addEventListener('keydown', kd); addEventListener('keyup', ku);
    if (A.mode === 'rpg3d' && P.berea) A.cfg.berea = P.berea;
    if (A.mode === 'sandbox3d' || A.mode === 'side3d') {
        const pl = await level3dPayload();
        if (pl.level3d.objs.length) { A.cfg.level3d = pl.level3d; A.cfg.facades = pl.facades; A.cfg.cloth = pl.cloth; A.cfg.faces = pl.faces; A.cfg.posters = pl.posters; }
        else { delete A.cfg.level3d; delete A.cfg.facades; delete A.cfg.cloth; delete A.cfg.faces; delete A.cfg.posters; }
        A.cfg.heroStyle = pl.heroStyle || A.cfg.heroStyle;
    }
    const game = NRArcade.play(cv, A.mode, A.cfg, { keys: k, seed: Date.now() & 0xffff }); window.__arcade = game;
    const close = () => { game.stop(); removeEventListener('keydown', kd); removeEventListener('keyup', ku); m.remove(); };
    const m = modal('🕹 ' + (A.cfg.title || 'Arcade'), el('div', {}, cv, el('p', { class: 'hint' }, NRArcade.MODES[A.mode].controls + ' · Z/Space = A · X = B · C = Y · Esc closes')), [['Close', () => { close(); return false; }, 'alt']]);
}
async function exportBasketSnes() {
    try { const out = NRSnes.patchBasket(await gunzipB64(ROMS.snes_basket), P.arcade.cfg), nm = ((P.arcade.cfg.title || 'basketball').replace(/\W+/g, '_')); await download(nm + '.sfc', out.rom, 'application/octet-stream'); notify('Saved ' + nm + '.sfc: copy it to your SNES folder (RG DS Plus: roms/SFC). Game length, difficulty, turbo speed, title, team colours and court colour come from your settings. Player names, ratings and secret characters stay the built-in 2-on-2 set on SNES; the PC build reads them. It opens on the NOTAREAL logo.'); } catch (e) { notify('Could not build the SNES ROM: ' + e.message); }
}
async function exportKartSnes() {
    try {
        const R = Object.assign({ laps: 3, rivals: 3, rivalPct: 92, top: 3 }, P.race || {});
        const cfg = { laps: R.laps, rivals: Math.max(1, Math.min(3, R.rivals || 3)), cc: R.top < 2.5 ? 1 : R.top < 3.5 ? 2 : 3, skill: R.rivalPct <= 80 ? 1 : R.rivalPct <= 100 ? 2 : 3, title: (P.meta && P.meta.title) || 'NOTAREAL KART', design: P.arcade && P.arcade.cfg && P.arcade.cfg.design };
        const out = NRSnes.patchKart(await gunzipB64(ROMS.snes_kart), cfg), nm = String(cfg.title).replace(/\W+/g, '_');
        await download(nm + '.sfc', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.sfc: copy it to your SNES folder (RG DS Plus: roms/SFC). It is the Mode 7 kart racer: the circuit shape is built in; your grass colour, laps, rivals (up to 3), speed class, rival skill and title come from the Race settings. The track sections in the Levels tab preview the PC race, they do not reshape the SNES circuit. It opens on the NOTAREAL logo.');
    } catch (e) { notify('Could not build the SNES kart ROM: ' + e.message); }
}
async function exportArcadeDS() {
    try { const sk = P.arcade.mode === 'skate', w3 = NRWorld3D.MODES[P.arcade.mode] !== undefined; if (w3 && typeof l3EnsureFacadeColours === 'function') await l3EnsureFacadeColours(); const res = w3 ? NRWorld3D.build(P) : sk ? NRKit.buildDSSkate(P) : NRKit.buildDSArcade(P); if (w3 || sk) res.block = await withAssets(res.block); const out = NRKit.patchROM(await gunzipB64(w3 ? ROMS.ds_world3d : sk ? ROMS.ds_skate3d : ROMS.ds_arcade), res.block), nm = ((P.arcade.cfg.title || 'arcade').replace(/\W+/g, '_')); await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy to roms/NDS on your RG DS Plus and open in DraStic. It opens on the NOTAREAL logo.' + (res.warnings && res.warnings.length ? ' Warnings: ' + res.warnings.join(' ') : '')); } catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}
async function exportArcadeSoft(conArg) {
    const con = typeof conArg === 'string' ? conArg : P.console;
    try { if (NRWorld3D.MODES[P.arcade.mode] !== undefined && typeof l3EnsureFacadeColours === 'function') await l3EnsureFacadeColours(); const res = NRWorld3D.build(P); res.block = await withAssets(res.block); const out = NRKit.patchROM(await gunzipB64(con === 'n64' ? ROMS.n64_world3d : ROMS.psx_world3d), res.block), nm = ((P.arcade.cfg.title || 'arcade').replace(/\W+/g, '_')), ext = con === 'n64' ? 'z64' : 'exe'; await download(nm + '.' + ext, out.rom, 'application/octet-stream'); notify('Saved ' + nm + '.' + ext + ' (software-rendered 3D, same world as the DS and PC versions). It opens on the NOTAREAL logo.' + (res.warnings.length ? ' ' + res.warnings.join(' ') : '')); } catch (e) { notify('Could not build the ' + (con === 'n64' ? 'N64' : 'PlayStation') + ' ROM: ' + e.message); }
}
async function exportArcade() {
    try { if (P.arcade && (P.arcade.mode === 'sandbox3d' || P.arcade.mode === 'side3d')) { const pl = await level3dPayload(); if (pl.level3d.objs.length) { P.arcade.cfg.level3d = pl.level3d; P.arcade.cfg.facades = pl.facades; P.arcade.cfg.cloth = pl.cloth; P.arcade.cfg.faces = pl.faces; P.arcade.cfg.posters = pl.posters; } P.arcade.cfg.heroStyle = pl.heroStyle || P.arcade.cfg.heroStyle; }
        const html = NRPc.arcadeHTML(P, { sources: effectiveSources(), assets: assetsDataUrls() }); await download(((P.arcade.cfg.title || 'arcade').replace(/[^a-z0-9]+/gi, '_').toLowerCase()) + '.html', html, 'text/html'); notify('Saved. Double-click the file to play it offline in Edge or Chrome (Xbox controller works).'); } catch (e) { notify('Could not export: ' + e.message); }
}
/* ------------------------------------------------------------------ Make me a game */
function aiClient() {
    const c = TPL.ai; if (c.kind === 'none') return null;
    if (c.kind === 'bundled') { if (!DESK.ok) return null; const inner = NRAI.client({ kind: 'llama', url: 'http://127.0.0.1:18080' }, (u, o) => deskCall('/api/ai', { url: u, body: JSON.parse(o.body) }).then(j => ({ json: async () => j })));
        return async (p, o) => { if (!TPL.aiReady) { const r = await deskCall('/api/ai/start', {}); if (!r.ok) throw new Error(r.msg); TPL.aiReady = 1; } return inner(p, o); }; }
    const via = DESK.ok ? ((u, o) => deskCall('/api/ai', { url: u, body: JSON.parse(o.body) }).then(j => ({ json: async () => j }))) : null;
    return NRAI.client({ kind: c.kind, url: c.url || undefined, model: c.model || undefined }, via || undefined);
}
function builderTab(main) {
    const box = el('div', { class: 'pane' }), ta = el('textarea', { rows: 3, style: 'width:100%', placeholder: 'Describe your game: "a haunted castle platformer with 4 levels called Boo Hall", "a kart race through the desert", "a farm game", "a wrestling game"...' }),
        log = el('pre', { class: 'hint', style: 'min-height:60px;white-space:pre-wrap' }, TPL.log.join('\n')), st = el('p', { class: 'hint' }, '');
    box.append(el('h2', {}, '✨ Make me a game'), el('p', { class: 'hint' }, 'Type what you want. With no AI it reads your keywords and picks the right template, theme and level count. With a local AI (below) it also names your game and writes story lines. It reads the games you scanned (vehicle handling and data tables) and fits the numbers the chosen game can use. Every level it builds is checked and can be finished. Everything runs on this computer.'), ta,
        el('div', { class: 'row' }, el('button', { class: 'go', onclick: async () => {
            if (TPL.busy || !ta.value.trim()) return; TPL.busy = true; TPL.log = []; const say = m => { TPL.log.push(m); log.textContent = TPL.log.join('\n'); };
            try { const r = await NRAI.make(ta.value, tplBase(), aiClient(), say, { scans: scanLib(), records: CODEDB.concat(labLoad()) }); const apply = () => applyResult(r); if (P && dirty) { modal('Replace your game?', el('p', {}, 'Your game "' + r.project.meta.title + '" is ready. Starting it replaces the one you are working on.'), [['Cancel', () => true, 'alt'], ['Use it', () => { apply(); return true; }, 'go']]); } else apply(); }
            catch (e) { say('Problem: ' + e.message); } TPL.busy = false; } }, '✨ Build it')), log, st);
    const ai = el('details', DESK.ok ? { open: '' } : {}, el('summary', {}, '🧠 Built-in offline AI')), kindSel = el('select', { onchange: e => { TPL.ai.kind = e.target.value; TPL.ai.url = TPL.ai.model = ''; renderAll(); } }, ...[['none', 'No AI (keywords only)'], ...(DESK.ok ? [['bundled', 'Built-in AI (Qwen 2.5, runs inside this program)']] : []), ['llama', 'llama.cpp server (127.0.0.1:8080)'], ['ollama', 'Ollama (127.0.0.1:11434)']].map(([k, n]) => el('option', Object.assign({ value: k }, TPL.ai.kind === k ? { selected: '' } : {}), n)));
    if (DESK.ok && TPL.ai.kind === 'bundled') {
        const info = el('p', { class: 'hint' }, 'Checking...'), bar = (txt) => { info.textContent = txt; };
        const poll = async () => { if (!info.isConnected) return; try { const s = await deskCall('/api/ai/status'); bar((s.ready ? '✅ AI is running. ' : s.hasServer && s.models.length ? 'Installed (' + s.models[0] + '). It starts the first time you use it. ' : '⬇ Not installed yet: ' + (s.hasServer ? '' : 'AI engine missing. ') + (s.models.length ? '' : 'Model missing (about ' + s.modelGB + ' GB). ')) + (s.phase === 'download' || s.phase === 'loading' || s.phase === 'error' ? s.msg + (s.pct ? ' ' + s.pct + '%' : '') : '') + ' Folder: ' + s.dir); } catch (e) { bar('Could not reach the program: ' + e.message); } setTimeout(poll, 2000); };
        ai.append(el('p', { class: 'hint' }, 'The AI lives inside this program: it plans your game, calls the same tools as the buttons one step at a time, checks each result and fixes mistakes. It only runs on this computer. One-time download, then it works with no internet.'), info,
            el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: async () => { const r = await deskCall('/api/ai/download', {}); bar(r.msg); } }, 'Download the AI (one time, about 2 GB)'), el('button', { class: 'alt', onclick: async () => { bar('Starting...'); const r = await deskCall('/api/ai/start', {}); if (r.ok) TPL.aiReady = 1; bar(r.msg); } }, 'Start'), el('button', { class: 'alt', onclick: async () => { await deskCall('/api/ai/stop', {}); TPL.aiReady = 0; bar('Stopped'); } }, 'Stop'),
                el('button', { class: 'alt', onclick: async () => { try { const r = await aiClient()('Reply with {"ok":1}', { maxTokens: 20 }); st.textContent = 'AI answered: ' + String(r).slice(0, 60); } catch (e) { st.textContent = 'AI did not answer: ' + e.message; } } }, 'Test')));
        setTimeout(poll, 50);
    }
    if (!(DESK.ok && TPL.ai.kind === 'bundled')) ai.append(el('p', { class: 'hint' }, 'Run a small model on your own computer (for example Qwen 2.5 7B). Nothing is sent over the internet. The AI only chooses words and numbers; the kit builds and checks the game. See HOW_TO_USE for the one-time setup.'), el('div', { class: 'row wrap' }, kindSel,
        TPL.ai.kind !== 'none' ? el('input', { placeholder: 'Model name (optional)', value: TPL.ai.model, style: 'width:180px', onchange: e => { TPL.ai.model = e.target.value; } }) : '',
        TPL.ai.kind !== 'none' ? el('button', { class: 'alt', onclick: async () => { try { const r = await aiClient()('Reply with {"ok":1}', { maxTokens: 20 }); st.textContent = 'AI answered: ' + String(r).slice(0, 60); } catch (e) { st.textContent = 'AI did not answer: ' + e.message; } } }, 'Test') : ''));
    box.append(ai); main.append(box);
    /* assistant with tools: does what the buttons do */
    const ctx = () => ({ P: () => P, tesRef: () => bereaRef(), codedb: () => CODEDB.concat(labLoad()), scans: () => scanLib(), measured: () => MEASURED, refs: () => REFS, catalog: () => CATALOG, hooks: { markDirty: () => { dirty = true; }, useTemplate: (id, o) => useTemplate(id, o), setProject: p => { P = p; curLevel = 0; dirty = true; if (typeof imgCache !== 'undefined') imgCache.clear(); renderAll(); }, exportRom: () => exportRom(), saveFile: () => saveFile(), play: () => testPlay(), newProject: () => wizard(), openProject: () => openFile(), currentTab: () => tab, openTab: t => { if (!window.NR_TABS_OK(t)) return false; tab = t; renderAll(); return true; },
        makeGame: async (text, con) => { try { const r = await NRAI.make(text, tplBase(), aiClient(), null, Object.assign({ scans: scanLib(), records: CODEDB.concat(labLoad()) }, con ? { console: con } : {})); if (!r || !r.project) return { ok: false, msg: 'The planner did not produce a game.' }; const use = () => { applyResult(r); return { ok: true, msg: 'Built ' + (r.project.meta.title || 'the game') + '.', data: { title: r.project.meta.title, genre: r.project.genre, engine: r.engine } }; }; if (P && dirty) { modal('Replace your game?', el('p', {}, 'The new game \"' + r.project.meta.title + '\" is ready. Starting it replaces the one you are working on.'), [['Cancel', () => true, 'alt'], ['Use it', () => { use(); return true; }, 'go']]); return { ok: true, msg: 'The new game is ready; confirm \"Use it\" in the window.' }; } return use(); } catch (e) { return { ok: false, msg: 'Make me a game failed: ' + e.message }; } } } });
    const ask = el('input', { placeholder: 'Tell the assistant what to change: "4 player kart game, 3 rivals, 5 laps", "late game long blade", "validate the campaign"...', style: 'width:100%' }), out = el('pre', { class: 'hint', style: 'white-space:pre-wrap;min-height:40px' }, '');
    const run = async () => { if (!ask.value.trim()) return; const r = await NRTools.agent(ask.value, ctx(), TPL.ai.kind !== 'none' ? aiClient() : null); out.textContent = (r.understood ? '(' + (r.source === 'ai' ? 'local AI' : 'keywords') + ')\n' : 'I did not understand. Tools I can use:\n' + NRTools.list().map(t => '• ' + t.about).join('\n')) + r.steps.map(s => (s.ok ? '✔ ' : '✘ ') + s.msg).join('\n'); if (P) { renderAssistKeep = true; } };
    let renderAssistKeep = false;
    box.append(el('h3', {}, '🛠 Assistant (uses the same tools as the buttons)'), el('p', { class: 'hint' }, 'It can build a whole game, change race settings, title and console, design weapons / armour / enemies from scanned RPG data, read the tables and vehicle handling you scanned, check and test the wasteland campaign, search the games you scanned, and export. It can only use the listed tools.'), ask, el('div', { class: 'row' }, el('button', { class: 'go', onclick: run }, 'Do it'), el('button', { class: 'alt', onclick: () => { out.textContent = NRTools.list().map(t => '• ' + t.id + ' - ' + t.about).join('\n'); } }, 'What can you do?')), out);
}
