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
/* the shared Cast feeds the 3D warfare game: every character travels with the project as plain look numbers */
function syncWarfareCast(A) {
    if (!A || A.mode !== 'warfare3d') return;
    A.cfg = A.cfg || {};
    const C = (P.cast || []).filter(c => !c.games || c.games.warfare !== false);   /* read-only: rendering the tab must not create or dirty the project's cast */
    A.cfg.cast = C.map(c => ({ name: c.name, sex: c.sex, skin: c.skin, hair: c.hair, hairc: c.hairc, eyes: c.eyes, beard: c.beard, top: c.top, pants: c.pants, boots: c.boots, height: c.height, build: c.build }));
    if (!C.length) { A.cfg.player = -1; } else if (A.cfg.player == null || A.cfg.player >= C.length) A.cfg.player = 0;
}
function arcadeTab(main) {
    if (P && NRTemplates && NRTemplates.repair && NRTemplates.repair(P)) dirty = true;
    const box = el('div', { class: 'pane' });     box.append(el('h2', {}, '🕹 Arcade games'), el('p', { class: 'hint' }, Object.keys(NRArcade.MODES).length + ' playable games: Nova Run (the four-stage Gradius-style campaign) and endless shoot-em-ups, Money Stackaz falling blocks, breakout, racing, first-person shooter, beat-em-up, memory, town builder, hoops, baseball, rail shooter, arcade room, claw machine, air hockey and a colouring book. Change the numbers and colours, press Play, then export a page that plays offline with an Xbox controller.'));
    box.append(packPicker('arcade'));
    if (!P.arcade) { box.append(el('div', { class: 'cards' }, ...Object.entries(NRArcade.MODES).map(([k, m]) => el('div', { class: 'card' }, el('b', {}, m.name), el('small', {}, m.controls), el('button', { class: 'go', onclick: () => { P.arcade = { mode: k, cfg: Object.assign({}, NRArcade.DEFAULTS[k]) }; dirty = true; renderAll(); } }, 'Start')))));
        main.append(box); return; }
    const A = P.arcade, def = NRArcade.DEFAULTS[A.mode], fields = el('div', { class: 'row wrap' });
    syncWarfareCast(A);
    box.append(el('div', { class: 'row wrap' }, el('label', {}, 'Game ', el('select', { onchange: e => { const old = A.cfg; A.mode = e.target.value; A.cfg = Object.assign({}, NRArcade.DEFAULTS[A.mode], { title: old.title, color: old.color, color2: old.color2 }); dirty = true; renderAll(); } }, ...Object.entries(NRArcade.MODES).map(([k, m]) => el('option', Object.assign({ value: k }, A.mode === k ? { selected: '' } : {}), m.name)))), el('small', {}, NRArcade.MODES[A.mode].controls)));
    { const e3 = { warfare3d: 'warfare', sandbox3d: 'sandbox', side3d: 'sandbox', store3d: 'store', rpg3d: 'rpg', skate: 'skate', frontier3d: 'frontier' }[A.mode]; if (e3) box.append(packPicker3d(e3));
        /* every 3D engine that draws characters gets the character/object builder and the map one click away */
        if (/^(sandbox3d|side3d|warfare3d|rpg3d|store3d)$/.test(A.mode)) box.append(el('div', { class: 'row wrap' },
            el('button', { class: 'go', onclick: () => { tab = 'sprite3d'; navGrp = 'Assets'; renderAll(); } }, '🧱 Build a character / object'),
            el('button', { class: 'alt', onclick: () => { tab = 'level3d'; navGrp = 'Assets'; renderAll(); } }, '🏙 3D level builder'),
            el('span', { class: 'hint' }, 'Build a character on a skeleton you draw, or a world object (crate, barrel, chest, tree, rock, street lamp, sign, fence, torch) out of blocks, then place it in the map. A character can also be the hero or the enemies from the builder.'))); }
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
    for (const [k, v] of Object.entries(def)) { if (k === 'enemyTypes' || k === 'celestial' || k === 'perks' || k === 'loadout' || k === 'rack') continue; const cur = A.cfg[k] == null ? v : A.cfg[k];
        fields.append(el('label', {}, k === 'color' ? 'Main colour ' : k === 'color2' ? 'Second colour ' : k.replace(/([A-Z])/g, ' $1').replace(/^./, c => c.toUpperCase()) + ' ',
            k === 'ability' ? el('select', { onchange: e => { A.cfg.ability = e.target.value; dirty = true; renderAll(); } }, ...NRArcade.ABILITIES.map(a => { const o = el('option', { value: a.id }, a.name); if (String(A.cfg.ability || NRArcade.DEFAULTS.military.ability) === a.id) o.selected = true; return o; })) :
            k === 'killstreaks' ? el('input', { type: 'checkbox', checked: !!cur, onchange: e => { A.cfg.killstreaks = e.target.checked ? 1 : 0; dirty = true; } }) :
            k === 'sport' ? el('select', { onchange: e => { A.cfg.sport = e.target.value; dirty = true; renderAll(); } }, ...['skate', 'snow', 'bmx'].map(s => { const o = el('option', { value: s }, { skate: 'Skateboard', snow: 'Snowboard', bmx: 'BMX' }[s]); if ((A.cfg.sport || 'skate') === s) o.selected = true; return o; })) : typeof v === 'number' ? el('input', { type: 'number', value: cur, style: 'width:70px', onchange: e => { A.cfg[k] = +e.target.value; dirty = true; } }) : /^#/.test(v) ? el('input', { type: 'color', value: cur, onchange: e => { A.cfg[k] = e.target.value; dirty = true; } }) : el('input', { value: cur, onchange: e => { A.cfg[k] = e.target.value; dirty = true; } }))); }
    if (A.mode === 'warfare3d' && NRArcade.WAR_WEAPONS) {   /* the pre-mission weapon rack: the two weapons a mission starts with */
        const list = Object.keys(NRArcade.WAR_WEAPONS).map(id => ({ id, name: NRArcade.WAR_WEAPONS[id].name }));
        const slots = NRArcade.WARFARE_SLOTS, picks = NRArcade.warfareLoadoutFor(A.cfg);
        A.cfg.loadout = picks;
        const panel = el('div', { class: 'gfxpanel' }, el('b', {}, '🔫 Weapon rack and loadout (3D warfare)'),
            el('p', { class: 'hint' }, 'Choose the two weapons the 3D mission starts with (all four are in the rack). Dropped weapons and ammo pickups still work in the field; this one continuous battle has no between-mission unlocks.'),
            el('label', {}, el('input', { type: 'checkbox', ...(A.cfg.rack !== false ? { checked: '' } : {}), onchange: e => { A.cfg.rack = !!e.target.checked; dirty = true; renderAll(); } }), ' Show the weapon rack before the mission'));
        for (const w of list) {
            const on = picks.includes(w.id);
            panel.append(el('label', { style: 'display:block' }, el('input', { type: 'checkbox', ...(on ? { checked: '' } : {}), onchange: e => {
                let ids = picks.slice();
                if (e.target.checked) { if (ids.length >= slots) ids.shift(); ids.push(w.id); }
                else ids = ids.filter(id => id !== w.id);
                A.cfg.loadout = ids.length ? ids : [w.id];
                dirty = true; renderAll();
            } }), ' ' + w.name));
        }
        panel.append(el('p', { class: 'hint' }, 'Two slots; a weapon replaced in the field does not change this choice.'));
        box.append(panel);
    }
    if (A.mode === 'warfare3d' && NRArcade.WAR_WEAPONS) {   /* characters, weapons, enemies and squads: the 3D game's own editable data */
        const C = A.cfg.cast || [], W0 = NRArcade.WAR_WEAPONS, E0 = NRArcade.WAR_ENEMIES, SQ = NRArcade.WAR_SQUADS || [];
        const panel = el('div', { class: 'gfxpanel' }, el('b', {}, '🎭 Characters and elements (3D warfare)'),
            el('p', { class: 'hint' }, 'Choose who you play and how each enemy type looks from the shared Cast (face, hair, body and clothes are edited there; photo face wraps stay a wrestling-ROM feature, the 3D game draws the generated face). The weapon and enemy numbers and the squads below belong to this game; Reset puts the built-in game back. Main colour is the sky, second colour is the HUD accent.'),
            el('div', { class: 'row wrap' }, el('label', {}, 'Player ', el('select', { onchange: e => { A.cfg.player = +e.target.value; dirty = true; renderAll(); } }, ...[['-1', 'Default soldier'], ...C.map((c, i) => [String(i), c.name || 'Character ' + (i + 1)])].map(([v, n]) => { const o = el('option', { value: v }, n); if ((A.cfg.player == null ? -1 : A.cfg.player) === +v) o.selected = true; return o; }))),
                el('button', { class: 'alt', onclick: () => { tab = 'chars'; renderAll(); } }, '✏ Edit the cast…'), !C.length ? el('small', {}, 'No cast characters yet: add one in the Characters tab, or play the default soldier.') : ''));
        const pick = (type, label) => { A.cfg.enemyLooks = A.cfg.enemyLooks || {}; const cur = A.cfg.enemyLooks[type] == null ? -1 : A.cfg.enemyLooks[type] | 0;
            return el('label', {}, label + ' ', el('select', { onchange: e => { A.cfg.enemyLooks[type] = +e.target.value < 0 ? undefined : +e.target.value; dirty = true; renderAll(); } }, ...[['-1', 'Type look'], ...C.map((c, i) => [String(i), c.name || 'Character ' + (i + 1)])].map(([v, n]) => { const o = el('option', { value: v }, n); if (cur === +v) o.selected = true; return o; }))); };
        panel.append(el('div', { class: 'row wrap' }, el('b', {}, 'Enemy looks: '), pick('grunt', 'Scrapper'), pick('warden', 'Warden'), pick('hawk', 'Hawk')));
        A.cfg.weapons = A.cfg.weapons || {};
        panel.append(el('b', {}, '🔫 Weapon table'), el('p', { class: 'hint' }, 'The rack, pickups and HUD read these numbers. Reset restores the built-in values.'));
        for (const id of Object.keys(W0)) { const base = W0[id], ov = A.cfg.weapons[id] || {}, setW = (k, v) => { A.cfg.weapons[id] = Object.assign({}, A.cfg.weapons[id] || {}, { [k]: v }); dirty = true; };
            panel.append(el('div', { class: 'row wrap' }, el('label', {}, el('input', { value: ov.name == null ? base.name : ov.name, style: 'width:112px', onchange: e => setW('name', e.target.value) })),
                ...[['dmg', 'DMG'], ['mag', 'MAG'], ['reserve', 'RES'], ['rate', 'RATE'], ['reload', 'RELOAD'], ['spread', 'SPREAD'], ['pellets', 'PELLETS'], ['zoom', 'ZOOM']].map(([k, lab]) => el('label', {}, lab + ' ', el('input', { type: 'number', step: 'any', value: ov[k] == null ? base[k] : ov[k], style: 'width:58px', onchange: e => setW(k, +e.target.value) }))))); }
        panel.append(el('button', { class: 'alt', onclick: () => { delete A.cfg.weapons; dirty = true; renderAll(); } }, 'Reset weapon table'));
        A.cfg.enemies = A.cfg.enemies || {};
        panel.append(el('b', {}, '🎯 Enemy table'), el('p', { class: 'hint' }, 'Every number the enemy brain uses: health, shields, speed, damage, score, burst length, accuracy, cooldown and size. Names show in this editor only; the tactics themselves stay built-in.'));
        for (const id of Object.keys(E0)) { const base = E0[id], ov = A.cfg.enemies[id] || {}, setE = (k, v) => { A.cfg.enemies[id] = Object.assign({}, A.cfg.enemies[id] || {}, { [k]: v }); dirty = true; };
            panel.append(el('div', { class: 'row wrap' }, el('label', {}, el('input', { value: ov.name == null ? base.name : ov.name, style: 'width:92px', onchange: e => setE('name', e.target.value) })),
                ...[['hp', 'HP'], ['sh', 'SHIELD'], ['spd', 'SPEED'], ['dmg', 'DMG'], ['score', 'SCORE'], ['burst', 'BURST'], ['acc', 'ACC'], ['cd', 'COOLDOWN'], ['scale', 'SIZE']].map(([k, lab]) => el('label', {}, lab + ' ', el('input', { type: 'number', step: 'any', value: ov[k] == null ? base[k] : ov[k], style: 'width:58px', onchange: e => setE(k, +e.target.value) }))))); }
        panel.append(el('button', { class: 'alt', onclick: () => { delete A.cfg.enemies; dirty = true; renderAll(); } }, 'Reset enemy table'));
        A.cfg.squads = A.cfg.squads || {};
        panel.append(el('b', {}, '🗺 Squads'), el('p', { class: 'hint' }, 'Untick a squad to leave it out of this project\'s battle; objectives count the units that are still there.'));
        const sqWrap = el('div', { class: 'row wrap' });
        for (const q of SQ) { const on = A.cfg.squads[q.name] !== false; sqWrap.append(el('label', {}, el('input', { type: 'checkbox', ...(on ? { checked: '' } : {}), onchange: e => { A.cfg.squads[q.name] = e.target.checked; dirty = true; } }), ' ' + q.name)); }
        panel.append(sqWrap, el('button', { class: 'alt', onclick: () => { delete A.cfg.squads; dirty = true; renderAll(); } }, 'Reset squads'));
        box.append(panel);
    }
    const songSel = (key, label, dflt) => el('label', {}, label + ' ', el('select', { onchange: e => { A.cfg[key] = +e.target.value; dirty = true; } }, ...[['0', '(none)'], ...(P.songs || []).slice(0, 8).map((s, i) => [String(i + 1), s.name || 'Song ' + (i + 1)])].map(([v, n]) => { const o = el('option', { value: v }, n); if (String(A.cfg[key] == null ? dflt : A.cfg[key]) === v) o.selected = true; return o; })));
    if (A.mode === 'gradius') fields.append(el('label', {}, 'Campaign ', el('strong', {}, 'Nova Run: four stages, carrier power-ups, a boss at the end of each')));
    else if (A.mode === 'shmup') fields.append(el('label', {}, 'Campaign ', el('select', { onchange: e => { A.cfg.campaign = e.target.value; dirty = true; } }, ...[['', 'Endless waves'], ['gradius', 'four-stage campaign: 4 stages, carrier power-ups']].map(([v, n]) => { const o = el('option', { value: v }, n); if (String(A.cfg.campaign || '') === v) o.selected = true; return o; }))));
    fields.append(songSel('song', 'Music while playing', 1), songSel('titleSong', 'Title music', 0));
    if (A.mode === 'skate') {   /* the 3D trick engine (PC / Xbox / desktop); the DS ROM is the same 3D park design */
        fields.replaceChildren();
        const SK = NRArcade.NRSkate, S3 = Object.assign({}, SK.DEFAULTS);
        if (!A.cfg.__s3) { A.cfg = Object.assign({}, S3, A.cfg, { ollie: A.cfg.ollie === 4.6 ? 4.14 : A.cfg.ollie, spot: A.cfg.spot || 0, __s3: 1 }); }
        if (!(A.cfg.seconds >= 10)) A.cfg.seconds = S3.seconds;
        const set = (k, v) => { A.cfg[k] = v; if (k === 'park') A.cfg.spot = v; dirty = true; }, num = (k, label, step, min, max) => el('label', {}, label + ' ', el('input', { type: 'number', min: min == null ? undefined : min, max: max == null ? undefined : max, step: step || 1, value: A.cfg[k] == null ? S3[k] : A.cfg[k], style: 'width:78px', onchange: e => set(k, +e.target.value) }));
        const col = (k, label) => el('label', {}, label + ' ', el('input', { type: 'color', value: A.cfg[k] || S3[k], onchange: e => set(k, e.target.value) }));
        const feel = (name, o, tip) => el('button', { class: 'alt', title: tip, onclick: () => { Object.assign(A.cfg, o); dirty = true; renderAll(); } }, name);
        const MOVE = { turnRate: 1.76, tuck: 1.15, pump: .014, spinVert: 6, spinBuild: .5, spinMax: 20, landBase: 70, landAir: 6, lipLaunch: .8, hang: .0003, bailFrames: 75 };
        const mnum = (k, label, step) => el('label', {}, label + ' ', el('input', { type: 'number', min: 0, step: step || .01, value: A.cfg[k] == null ? MOVE[k] : A.cfg[k], style: 'width:78px', onchange: e => set(k, +e.target.value) }));
        const camp = SK.CAMPAIGN || [], defaultStory = i => JSON.parse(JSON.stringify((camp[i] && camp[i].story) || { intro: [], outro: [] }));
        const storyOf = i => JSON.parse(JSON.stringify((A.cfg.storyLevels && A.cfg.storyLevels[i]) || defaultStory(i)));
        const storyText = a => (a || []).map(l => (l.who || l.speaker || 'Tony') + ': ' + (l.text || l.line || '')).join('\n');
        const readStory = t => String(t || '').split('\n').map(s => s.trim()).filter(Boolean).map(s => { const k = s.indexOf(':'); return k > 0 ? { who: s.slice(0, k).trim(), text: s.slice(k + 1).trim() } : { who: 'Tony', text: s }; });
        const coach = () => { const b = JSON.parse(JSON.stringify(SK.COACH || [])); return b.map((c, i) => Object.assign(c, (A.cfg.coach || [])[i] || {})); };
        /* the level names and clocks come from the project's four levels (Campaign levels), so editing a level there
           changes the picker, the run length and the DS campaign together */
        const LVS = (() => { try { return (NRKit && NRKit.skateLevels) ? NRKit.skateLevels(P) : null; } catch (e) { return null; } })() || camp;
        const campPicker = el('div', { class: 'row wrap' }, el('b', {}, 'Campaign: '), el('label', {}, 'Game ', el('select', { onchange: e => { const v = e.target.value; A.cfg.campaign = v; if (v) { A.cfg.level = 0; A.cfg.coachOn = true; A.cfg.storyOn = true; A.cfg.look = ''; A.cfg.sky0 = A.cfg.sky1 = A.cfg.ground = A.cfg.rail = A.cfg.accent = ''; A.cfg.title = 'GLORIFIED CREW'; A.cfg.seconds = LVS[0].seconds; } else { A.cfg.coachOn = false; } dirty = true; renderAll(); } }, ...[['', 'Free skate'], ['glorified', 'Tony Soprano Pro Skater: Glorified Crew (4 levels)']].map(([v, n]) => { const o = el('option', { value: v }, n); if ((A.cfg.campaign || '') === v) o.selected = true; return o; }))),
            (A.cfg.campaign || '') === 'glorified' ? el('label', {}, 'Level ', el('select', { onchange: e => { A.cfg.level = +e.target.value; A.cfg.seconds = LVS[A.cfg.level].seconds; dirty = true; renderAll(); } }, ...LVS.map((c, i) => { const o = el('option', { value: i }, (i + 1) + '. ' + (c.title || c.name) + '  (' + c.seconds + 's)'); if ((A.cfg.level || 0) === i) o.selected = true; return o; }))) : '',
            (A.cfg.campaign || '') === 'glorified' ? el('label', { title: 'Exports one DS ROM with all four levels and a level select after each run' }, el('input', { type: 'checkbox', checked: A.cfg.dsCampaign !== false, onchange: e => { A.cfg.dsCampaign = e.target.checked; dirty = true; } }), ' DS: pack all 4 levels') : '',
            el('label', { title: 'Draws the seven DS-style move cards in the preview and exports them for the bottom screen' }, el('input', { type: 'checkbox', checked: !!A.cfg.coachOn, onchange: e => { A.cfg.coachOn = e.target.checked; dirty = true; } }), ' Combo coach'));
        const book = () => { if (!A.cfg.tricks) A.cfg.tricks = JSON.parse(JSON.stringify({ flip: SK.TRICKS.flip, grab: SK.TRICKS.grab, grind: SK.TRICKS.grind, manual: SK.TRICKS.manual, misc: SK.TRICKS.misc, lip: SK.TRICKS.lip, flatland: SK.TRICKS.flatland, touch: SK.TRICKS.touch, spin: SK.TRICKS.spin, specialMoves: SK.TRICKS.specialMoves, special: SK.TRICKS.special })); return A.cfg.tricks; };
        /* 107 moves in the reference's eight types: grab 29, flip 16, grind 15, manual 2, misc 24, lip 8, flatland 10,
           touch special 3 (the Proving Ground move table's own counts). Spins and V specials are the timings on top. */
        const trickBook = el('details', {}, el('summary', {}, '🪄 Trick book — 107 moves in 8 types: names, points and new moves (saved with the game)'));
        for (const [key, title] of [['flip', 'Flip tricks — 16 (X)'], ['grab', 'Grab tricks — 29 (C)'], ['grind', 'Grinds — 15 (C near a rail)'], ['manual', 'Manuals — 2'], ['misc', 'Misc tricks — 24'], ['lip', 'Lip tricks — 8 (top of a ramp)'], ['flatland', 'Flatland tricks — 10'], ['touch', 'Touch specials — 3'], ['spin', 'Spins'], ['specialMoves', 'V specials']]) {
            const wrap = el('div', { class: 'row wrap' }, el('b', {}, title + ' '));
            const read = () => A.cfg.tricks && Array.isArray(A.cfg.tricks[key]) ? A.cfg.tricks[key] : SK.TRICKS[key];
            read().forEach((t, i) => {
                const nm = el('input', { value: t.name, style: 'width:108px', onchange: e => { const B = book(); if (!B[key][i]) B[key][i] = Object.assign({}, t); B[key][i].name = e.target.value; dirty = true; renderAll(); } });
                const pt = el('input', { type: 'number', min: 0, max: 9999, value: t.pts == null ? 0 : t.pts, style: 'width:55px', onchange: e => { const B = book(); if (!B[key][i]) B[key][i] = Object.assign({}, t); B[key][i].pts = Math.max(0, Math.min(9999, +e.target.value || 0)); dirty = true; } });
                wrap.append(el('span', { class: 'row', style: 'margin:2px 8px 2px 0' }, nm, pt));
            });
            wrap.append(el('button', { class: 'alt mini', onclick: () => { const B = book(), t = { id: 'custom' + key + Date.now(), name: 'Custom ' + key, pts: 100, f: key === 'grind' || key === 'manual' ? 1 : 24, axis: 'long', turns: 1 }; B[key].push(t); dirty = true; renderAll(); } }, '+ Add'));
            trickBook.append(wrap);
        }
        trickBook.append(el('p', { class: 'hint' }, 'A flip can chain into another flip before you land. Z + X is the advanced flip; Z + C is the advanced grab or grind. This book changes the 3D game and its PC export.'), el('button', { class: 'alt', onclick: () => { delete A.cfg.tricks; dirty = true; renderAll(); } }, 'Reset the trick book'));
        const coachBook = el('details', {}, el('summary', {}, '🎮 Combo coach — the seven cards on the DS bottom screen'), ...coach().map((c, i) => el('div', { class: 'row wrap', style: 'margin:3px 0' }, el('b', { style: 'min-width:54px' }, (c.ds || c.key || '?') + ' '), el('input', { value: c.name, style: 'width:96px', onchange: e => { const B = coach(); B[i].name = e.target.value.slice(0, 15); A.cfg.coach = B; dirty = true; } }), el('input', { value: c.combo, style: 'width:132px', onchange: e => { const B = coach(); B[i].combo = e.target.value.slice(0, 23); A.cfg.coach = B; dirty = true; } }), el('input', { value: c.hint, style: 'width:240px', onchange: e => { const B = coach(); B[i].hint = e.target.value.slice(0, 47); A.cfg.coach = B; dirty = true; } }))), el('p', { class: 'hint' }, 'Each card is a button glyph, the move name, and its combo. The DS bottom screen shows all seven, highlights the one that fits what you are doing, and stores them with the game.'));
        const storyBook = el('details', {}, el('summary', {}, '📖 Story cards — intro and outro for each level'), ...camp.map((c, i) => { const st = storyOf(i), ti = el('textarea', { rows: 4, class: 'wide', oninput: e => { const S = A.cfg.storyLevels || (A.cfg.storyLevels = {}); S[i] = S[i] || defaultStory(i); S[i].intro = readStory(e.target.value); dirty = true; } }, storyText(st.intro)), to = el('textarea', { rows: 3, class: 'wide', oninput: e => { const S = A.cfg.storyLevels || (A.cfg.storyLevels = {}); S[i] = S[i] || defaultStory(i); S[i].outro = readStory(e.target.value); dirty = true; } }, storyText(st.outro));
            return el('div', { style: 'margin:6px 0;padding:6px;border-left:3px solid #6a5acd' }, el('b', {}, (i + 1) + '. ' + c.name), el('div', { class: 'row wrap' }, el('label', { style: 'flex:1' }, 'Intro (WHO: line)', ti), el('label', { style: 'flex:1' }, 'Outro', to))); }));
        box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '🛹 Skate game — 3D X-Games / THPS-style engine'), campPicker,
            el('div', { class: 'row wrap' }, el('label', {}, 'Park ', el('select', { onchange: e => { set('park', +e.target.value); A.cfg.campaign = ''; renderAll(); } }, ...['Plaza (rails, ledges, gaps)', 'Bowl (quarter-pipes and coping)', 'Street (long 3D run with gaps)'].map((n, i) => { const o = el('option', { value: i }, n); if ((A.cfg.park || 0) === i) o.selected = true; return o; }))), num('seconds', 'Session seconds', 1, 10, 300), num('goalScore', 'Score goal (0 = park default)', 500, 0, 65535), num('courseWidth', 'Park width (m, 9-21)', 1, 9, 21)),
            el('div', { class: 'row wrap' }, num('maxSpeed', 'Top speed', .1, .1, 20), num('ollie', 'Ollie pop', .05, .1, 12), num('gravity', 'Gravity', .01, .02, 1), num('pushPower', 'Push power', .05, .2, 4), num('pushRate', 'Push cadence (frames)', 1, 6, 40)),
            el('div', { class: 'row wrap' }, num('spinSpeed', 'Spin speed', .05, .2, 3), num('airControl', 'Air control', .05, .1, 3), num('trickSpeed', 'Trick speed', .05, .5, 3), num('landWindow', 'Landing window', .05, .2, 3), num('balance', 'Balance difficulty', .05, .2, 3)),
            el('div', { class: 'row wrap' }, el('b', {}, 'DS movement: '), mnum('turnRate', 'Turn rate', .01), mnum('tuck', 'Crouch tuck', .01), mnum('pump', 'Ramp pump', .001), mnum('spinVert', 'Vert spin', .1), mnum('spinBuild', 'Spin build', .05), mnum('spinMax', 'Max spin', .5)),
            el('div', { class: 'row wrap' }, el('b', {}, 'DS air and bail: '), mnum('landBase', 'Landing base', 1), mnum('landAir', 'Landing air', .5), mnum('lipLaunch', 'Lip launch', .01), mnum('hang', 'Hang time', .0001), mnum('bailFrames', 'Bail frames', 1)),
            el('div', { class: 'row wrap' }, el('b', {}, 'Feel: '), feel('X Games (responsive)', { pushPower: 1.15, pushRate: 12, spinSpeed: 1.15, airControl: 1.1, trickSpeed: 1.1, landWindow: 1.15 }, 'Snappy pushing, fast spins, forgiving landings'), feel('THPS arcade', { pushPower: 1.1, pushRate: 13, spinSpeed: 1.05, airControl: 1, trickSpeed: 1.05, landWindow: 1 }, 'The baseline arcade feel'), feel('Simulation', { pushPower: .8, pushRate: 18, spinSpeed: .82, airControl: .8, trickSpeed: .9, landWindow: .65 }, 'Real cadence, slower spins, tight landings'), feel('Big air', { maxSpeed: 5.2, ollie: 5.4, gravity: .18, landWindow: 1.2 }, 'Huge air and long hang time')),
            el('div', { class: 'row wrap' }, el('b', {}, 'Park look: '), el('label', {}, 'Style ', el('select', { onchange: e => { set('look', e.target.value); const L = SK.LOOKS[e.target.value]; if (L) { A.cfg.sky0 = L.sky0; A.cfg.sky1 = L.sky1; A.cfg.ground = L.ground; A.cfg.rail = L.rail; A.cfg.accent = L.accent; } renderAll(); } }, ...Object.keys(SK.LOOKS).map(k => { const o = el('option', { value: k }, { xgames: 'X Games sunset', sunset: 'Deep sunset', night: 'Neon night', classic: 'Classic skatepark' }[k] || k); if ((A.cfg.look || 'xgames') === k) o.selected = true; return o; }))), col('sky0', 'Sky top'), col('sky1', 'Sky bottom'), col('ground', 'Concrete'), col('rail', 'Rails'), col('accent', 'Accent')),
            el('div', { class: 'row wrap' }, el('b', {}, 'Board and skater: '), col('color', 'Deck'), col('color2', 'Trim'), num('skin', 'Skin 0-7', 1, 0, 7), num('hair', 'Hair 0-7', 1, 0, 7), num('hairc', 'Hair colour 0-7', 1, 0, 7), num('top', 'Top 0-9', 1, 0, 9), num('pants', 'Pants', 1, 0, 9), num('boots', 'Boots', 1, 0, 9), num('skaterHeight', 'Height', .05, .5, 1.5), num('skaterBuild', 'Build', .05, .5, 1.5)),
            el('p', { class: 'hint' }, 'Controls: Up pushes, Left/Right steer, Down brakes, hold Z then release for an ollie. In the air: Left/Right spin, X flips (chain X for another flip before landing), Z+X advanced flip, C grabs (Z+C advanced), C near a rail grinds, V uses a full special meter. The 3D park, skater body, particles and HUD are all drawn from these settings and saved with the project.'), trickBook, coachBook, storyBook,
            el('details', {}, el('summary', {}, '🏁 Campaign levels — the four parks, their goals, clocks, spawns and titles'), skateLevelsPanel(true))));
        const skFace = (typeof faceStudioCast === 'function') ? faceStudioCast('skate', { title: '😀 Face tools — the skaters',
            targetOpts: { textures: false, sync: (c, look) => { c.hair = ((look.hairStyle | 0) % 8 + 8) % 8; c.beard = Math.max(0, Math.min(3, look.beard | 0)); c.eyes = Math.max(0, Math.min(3, look.eyes | 0)); } },
            hint: 'The skater\u2019s face: hair style, beard, eyes and the portrait are the face the DS / N64 skate engine draws, and the numbers go into the skater record the ROM reads (SKCF). The skater\u2019s skin and hair colours are the eight-tone table controls above; a photo sets a skin tone.' }) : '';
        if (skFace) box.lastChild.append(skFace);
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
    if (A.mode === 'gradius' || A.mode === 'shmup' || A.mode === 'money' || A.mode === 'falling') box.append(el('div', { class: 'gfxpanel' }, el('h3', {}, A.mode === 'money' || A.mode === 'falling' ? '💰 Money Stackaz on a console' : '🚀 Nova Run on a console'), el('p', { class: 'hint' }, A.mode === 'money' || A.mode === 'falling' ? 'The falling-block board is playable on every console bench at that machine’s real screen size. DS is the native ROM export; NES, SNES and GBA have no native falling-block ROM in the studio yet.' : 'The four-stage campaign is playable on every console bench at that machine’s real screen size. DS is the native ROM export; NES, SNES and GBA have no native Nova Run ROM in the studio yet.'), stapleConsoles(P)));
    if (A.mode === 'military') box.append(militaryTools(A));
    box.append(fields, el('div', { class: 'row' }, el('button', { class: 'go', onclick: playArcade }, '▶ Play'), el('button', { class: 'go', onclick: exportArcade }, '⬇ Export PC game page (.html)'), el('button', { class: 'go', onclick: exportArcadeDS }, '⬇ Export Nintendo DS ROM (.nds)'), A.mode === 'basketball' ? el('button', { class: 'go', onclick: exportBasketSnes }, '⬇ Export SNES ROM (.sfc)') : '', A.mode === 'combat' ? el('button', { class: 'go', onclick: () => exportArcadeSoft('n64') }, '⬇ Export Nintendo 64 ROM (.z64)') : '', A.mode === 'combat' ? el('button', { class: 'go', onclick: () => exportArcadeSoft('psx') }, '⬇ Export PlayStation (.bin + .cue)') : '', el('button', { class: 'alt', onclick: () => { P.arcade = null; dirty = true; renderAll(); } }, 'Pick another game')),
        el('p', { class: 'hint' }, 'The page works offline, with keyboard or an Xbox controller. The DS ROM has the game on the top screen and a touch panel on the bottom (score, minimap, controls). Copy it to roms/NDS on your RG DS Plus.'));
    main.append(box);
}
async function playArcade() {
    syncWarfareCast(P.arcade);
    return playArcadeGame();
}
async function exportBasketSnes() {
    try { const out = NRSnes.patchBasket(await gunzipB64(ROMS.snes_basket), P.arcade.cfg), nm = ((P.arcade.cfg.title || 'basketball').replace(/\W+/g, '_')); await download(nm + '.sfc', out.rom, 'application/octet-stream'); notify('Saved ' + nm + '.sfc: copy it to your SNES folder (RG DS Plus: roms/SFC). Game length, difficulty, turbo speed, title, team colours and court colour come from your settings. Player names, ratings and secret characters stay the built-in 2-on-2 set on SNES; the PC build reads them. It opens on the NOTAREAL logo.'); } catch (e) { notify('Could not build the SNES ROM: ' + e.message); }
}
async function exportKartSnes() {
    try {
        const R = Object.assign({ laps: 3, rivals: 3, rivalPct: 92, top: 3 }, P.race || {});
        const cfg = { laps: R.laps, rivals: Math.max(1, Math.min(3, R.rivals || 3)), cc: R.top < 2.5 ? 1 : R.top < 3.5 ? 2 : 3, skill: R.rivalPct <= 80 ? 1 : R.rivalPct <= 100 ? 2 : 3, title: (P.meta && P.meta.title) || 'NOTAREAL KART', design: P.arcade && P.arcade.cfg && P.arcade.cfg.design, circuit: P.arcade && P.arcade.cfg && P.arcade.cfg.snesCircuit && NRKartTrack.validate(P.arcade.cfg.snesCircuit).ok ? P.arcade.cfg.snesCircuit : undefined };
        const out = NRSnes.patchKart(await gunzipB64(ROMS.snes_kart), cfg), nm = String(cfg.title).replace(/\W+/g, '_');
        await download(nm + '.sfc', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.sfc: copy it to your SNES folder (RG DS Plus: roms/SFC). It is the Mode 7 kart racer: your drawn circuit (Track tab) is built in; your colours, laps, rivals (up to 3), speed class, rival skill and title come from the Race settings. The track sections in the Levels tab preview the PC race, they do not reshape the SNES circuit. It opens on the NOTAREAL logo.');
    } catch (e) { notify('Could not build the SNES kart ROM: ' + e.message); }
}
async function exportArcadeDS() {
    try { const sk = P.arcade.mode === 'skate', w3 = NRWorld3D.MODES[P.arcade.mode] !== undefined; if (w3 && typeof l3EnsureFacadeColours === 'function') await l3EnsureFacadeColours(); const res = w3 ? NRWorld3D.build(P) : sk ? NRKit.buildDSSkate(P, { campaign: P.arcade.cfg.campaign === 'glorified' && P.arcade.cfg.dsCampaign !== false }) : NRKit.buildDSArcade(P); if (w3 || sk) res.block = await withAssets(res.block); const out = NRKit.patchROM(await gunzipB64(w3 ? ROMS.ds_world3d : sk ? ROMS.ds_skate3d : ROMS.ds_arcade), res.block), nm = ((P.arcade.cfg.title || 'arcade').replace(/\W+/g, '_')); await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy to roms/NDS on your RG DS Plus and open in DraStic. It opens on the NOTAREAL logo.' + (res.warnings && res.warnings.length ? ' Warnings: ' + res.warnings.join(' ') : '')); } catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}
/* N64 skate ROM: the same SKCF / SKPK / SKLV / SKCH block the DS engine takes, patched into the N64 soft-3D skate engine */
async function exportSkate64Rom() {
    try {
        const res = NRKit.buildDSSkate(P, { campaign: P.arcade.cfg.campaign === 'glorified' && P.arcade.cfg.dsCampaign !== false });
        res.block = await withAssets(res.block);
        const out = NRKit.patchROM(await gunzipB64(ROMS.n64_skate3d), res.block), nm = ((P.arcade.cfg.title || 'skate').replace(/\W+/g, '_'));
        await download(nm + '.z64', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.z64 (Nintendo 64, software-rendered 3D): the park, skater, goals and campaign come from your skate settings. Open it in a N64 emulator or copy it to roms/N64 on your RG DS Plus. It opens on the NOTAREAL logo.' + (res.warnings && res.warnings.length ? ' Warnings: ' + res.warnings.join(' ') : ''));
    } catch (e) { notify('Could not build the N64 skate ROM: ' + e.message); }
}
async function exportArcadeSoft(conArg) {
    const con = typeof conArg === 'string' ? conArg : P.console;
    try {
        if (NRWorld3D.MODES[P.arcade.mode] !== undefined && typeof l3EnsureFacadeColours === 'function') await l3EnsureFacadeColours();
        const res = NRWorld3D.build(P); res.block = await withAssets(res.block);
        const out = NRKit.patchROM(await gunzipB64(con === 'n64' ? ROMS.n64_world3d : ROMS.psx_world3d), res.block), nm = ((P.arcade.cfg.title || 'arcade').replace(/\W+/g, '_'));
        if (con !== 'n64') {
            /* a PlayStation program is not a Windows program: save the disc the handheld boots */
            const d = await downloadPsxDisc(out.rom, nm);
            return notify('Saved ' + d.binName + ' + ' + d.cueName + ' (software-rendered 3D, same world as the DS and PC versions). Copy both files to roms/PSX on the RG DS Plus and open the .cue in RetroArch (PCSX ReARMed); on a PC use DuckStation. It opens on the NOTAREAL logo.' + (res.warnings.length ? ' ' + res.warnings.join(' ') : ''));
        }
        await download(nm + '.z64', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.z64 (software-rendered 3D, same world as the DS and PC versions). Copy it to roms/N64 on the RG DS Plus. It opens on the NOTAREAL logo.' + (res.warnings.length ? ' ' + res.warnings.join(' ') : ''));
    } catch (e) { notify('Could not build the ' + (con === 'n64' ? 'N64' : 'PlayStation') + ' ROM: ' + e.message); }
}
async function exportArcade(why) {
    why = typeof why === 'string' ? why : '';
    try { syncWarfareCast(P.arcade); if (P.arcade && (P.arcade.mode === 'sandbox3d' || P.arcade.mode === 'side3d')) { const pl = await level3dPayload(); if (pl.level3d.objs.length) { P.arcade.cfg.level3d = pl.level3d; P.arcade.cfg.facades = pl.facades; P.arcade.cfg.cloth = pl.cloth; P.arcade.cfg.faces = pl.faces; P.arcade.cfg.posters = pl.posters; } P.arcade.cfg.heroStyle = pl.heroStyle || P.arcade.cfg.heroStyle; }
        const html = NRPc.arcadeHTML(P, { sources: effectiveSources(), assets: assetsDataUrls() }); await download(((P.arcade.cfg.title || 'arcade').replace(/[^a-z0-9]+/gi, '_').toLowerCase()) + '.html', html, 'text/html'); notify('Saved. Double-click the file to play it offline in Edge or Chrome (Xbox controller works).' + (why ? ' ' + why : '')); } catch (e) { notify('Could not export: ' + e.message); }
}
/* ------------------------------------------------------------------ Make me a game */
function aiClient() {
    const c = TPL.ai; if (c.kind === 'none') return null;
    if (c.kind === 'bundled') { if (!DESK.ok) return null; const inner = NRAI.client({ kind: 'llama', url: 'http://127.0.0.1:18080' }, (u, o) => deskCall('/api/ai', { url: u, body: JSON.parse(o.body) }).then(j => ({ json: async () => j })));
        return async (p, o) => { if (!TPL.aiReady) { const r = await deskCall('/api/ai/start', {}); if (!r.ok) throw new Error(r.msg); TPL.aiReady = 1; } return inner(p, o); }; }
    const via = DESK.ok ? ((u, o) => deskCall('/api/ai', { url: u, body: JSON.parse(o.body) }).then(j => ({ json: async () => j }))) : null;
    const pr = NRAI.provider({ provider: c.kind, url: c.url || undefined, model: c.model || undefined, apiKey: c.apiKey, cloud: c.cloud === true }, c.kind === 'llama' || c.kind === 'ollama' ? (via || undefined) : undefined);
    return NRAI.safeLlm(pr.llm, { apiKey: c.apiKey });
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


/* ---------------------------------------------------------------- the military shooter's own tools ---------------
 * The three layers that make the war game read like a modern military shooter, edited on screen and saved in the
 * project: the armour ability the soldier carries (Q), the killstreak ladder (R) and the hand-to-hand move list.
 * NRArcade reads every one of these from P.arcade.cfg, so Play, the timeline, the assistant and the PC export agree. */
function militaryTools(A) {
    const Arc = NRArcade, C = A.cfg, box = el('div', { class: 'gfxpanel' });
    if (!C.ability) C.ability = Arc.DEFAULTS.military.ability;
    const ladder = () => {
        const out = Arc.STREAKS.map(s => {
            const f = (Array.isArray(C.streakList) ? C.streakList : []).filter(x => x && x.id === s.id)[0];
            return { id: s.id, at: f && f.at != null ? f.at : s.at, on: !f || f.on !== false };
        });
        C.streakList = out;
        return out;
    };
    const book = () => { if (!C.melee || typeof C.melee !== 'object') C.melee = {}; return C.melee; };
    box.append(el('b', {}, '🎖 Armour ability, killstreak rewards and the move list'),
        el('p', { class: 'hint' }, 'Pick the power the soldier carries (fired with Q on the keyboard), set the killstreak ladder (spent with R) and retune any hand-to-hand strike. Every number is saved in this project and is what Play and the PC export run.'));
    box.append(el('div', { class: 'cards' }, ...Arc.ABILITIES.map(a => el('div', { class: 'card' + (C.ability === a.id ? ' on' : ''), onclick: () => { C.ability = a.id; dirty = true; renderAll(); } },
        el('b', {}, a.name), el('small', {}, a.about),
        el('span', { class: 'hint' }, a.dur ? Math.round(a.dur / 60) + 's on, ' + Math.round(a.cd / 60) + 's recharge' : 'no ability')))));
    const slots = () => {
        if (!Array.isArray(C.perks)) C.perks = [];
        C.perks = C.perks.filter(id => Arc.PERKS.some(p => p.id === id)).slice(0, 3);
        return C.perks;
    };
    const picked = slots();
    box.append(el('p', { class: 'hint' }, 'Perks: three passive slots, chosen before a mission and saved in this project. They stack with the armour ability, so the loadout is the other half of how you play.'),
        el('div', { class: 'cards' }, ...Arc.PERKS.map(p => {
            const on = picked.indexOf(p.id) >= 0;
            return el('div', { class: 'card' + (on ? ' on' : ''), title: on ? 'Equipped - click to take it off' : 'Click to equip (three slots)', onclick: () => {
                const list2 = slots(), at = list2.indexOf(p.id);
                if (at >= 0) list2.splice(at, 1);
                else if (list2.length < 3) list2.push(p.id);
                else { notify('Three perk slots are full - take one off first.'); return; }
                dirty = true; renderAll();
            } }, el('b', {}, p.name), el('small', {}, p.about));
        })));
    const rows = el('table', { class: 'tbl' }, el('tr', {}, el('th', {}, 'Reward'), el('th', {}, 'Kills'), el('th', {}, 'On'), el('th', {}, 'What it does')));
    const list = ladder();
    for (const s of Arc.STREAKS) {
        const cur = list.filter(x => x.id === s.id)[0];
        rows.append(el('tr', {}, el('td', {}, s.name),
            el('td', {}, el('input', { type: 'number', min: 1, max: 60, value: cur.at, style: 'width:60px', onchange: e => { cur.at = Math.max(1, Math.min(60, Math.round(+e.target.value || s.at))); dirty = true; } })),
            el('td', {}, el('input', { type: 'checkbox', checked: cur.on, onchange: e => { cur.on = e.target.checked; dirty = true; } })),
            el('td', { class: 'hint' }, s.about)));
    }
    box.append(el('p', { class: 'hint' }, 'Killstreak rewards: kills climb the ladder and the next reward waits until R spends it.'), rows);
    const mv = el('table', { class: 'tbl' }, el('tr', {}, el('th', {}, 'Strike'), el('th', {}, 'Command'), el('th', {}, 'Limb'), el('th', {}, 'Damage'), el('th', {}, 'Reach'), el('th', {}, 'Arc'), el('th', {}, 'Frames'), el('th', {}, 'Stun'), el('th', {}, 'Launch'), el('th', {}, '')));
    const B = book();
    for (const id of Object.keys(Arc.MELEE)) {
        const d = Arc.MELEE[id], cur = Object.assign({}, d, B[id] || {});
        const num = (k, min, max, step, fb) => el('input', { type: 'number', min: min, max: max, step: step || 1, value: cur[k] == null ? (fb == null ? d[k] : fb) : cur[k], style: 'width:60px', onchange: e => {
            const v = +e.target.value;
            B[id] = Object.assign({}, d, B[id] || {});
            B[id][k] = isFinite(v) ? Math.max(min, Math.min(max, v)) : d[k];
            dirty = true;
        } });
        mv.append(el('tr', {}, el('td', {}, d.name), el('td', { class: 'hint' }, d.cmd || ''), el('td', { class: 'hint' }, d.limb || '-'),
            el('td', {}, num('dmg', 0, 30, .1)), el('td', {}, num('reach', .4, 8, .1)), el('td', {}, num('arc', .1, 3, .05)), el('td', {}, num('frames', 4, 60, 1)),
            el('td', {}, num('stun', 0, 200, 5, 0)), el('td', {}, num('launch', 0, 120, 2, 0)),
            el('td', {}, el('button', { class: 'mini alt', onclick: () => { delete C.melee[id]; dirty = true; renderAll(); } }, '↺'))));
    }
    const cnum = (k, label, min, max, step) => el('label', {}, label + ' ', el('input', { type: 'number', min: min, max: max, step: step || 1, value: C[k] == null ? Arc.DEFAULTS.military[k] : C[k], style: 'width:70px', onchange: e => { const v = +e.target.value; C[k] = isFinite(v) ? Math.max(min, Math.min(max, v)) : Arc.DEFAULTS.military[k]; dirty = true; } }));
    box.append(el('p', { class: 'hint' }, 'The move list: the campaign starts with Bmac unarmed, so these strikes are the first weapon you have. Hand to hand plays like a 3D fighting game: 1 (Z) left punch, 2 (X) right punch, 3 (C) left kick, 4 (V) right kick, with f (Up) and d (Ctrl) in front of a button (f+2 the uppercut launcher, f+3 the knee launcher, d+3 the low kick, d+4 the leg sweep), 1+2 the suplex, and guard by holding back (Down) then 1+3 to parry. The ten-hit string is a fixed sequence of limbs (1,2,1,2,3,4,3,4,2,1+2) while the presses land inside the combo window. The Command column is the input the engine reads, so editing a row moves that strike to a new command; the Limb column is the button the string expects there.'), mv,
        el('div', { class: 'row wrap' }, el('b', {}, 'Combo rules: '), cnum('comboWindow', 'Combo window (frames)', 4, 120, 1), cnum('comboScale', 'Damage per combo hit', 0, 1, .05), cnum('juggleBonus', 'Juggle multiplier', 1, 4, .1), cnum('swordLunge', 'Sword lunge', 0, 3, .1)),
        el('div', { class: 'row wrap' }, el('b', {}, 'Scoring: '), cnum('hitScore', 'Points per hit', 0, 1000, 5), cnum('killScore', 'Points per kill', 0, 5000, 25), cnum('comboScore', 'Points per combo step', 0, 1000, 5)),
        el('div', { class: 'row wrap' }, el('b', {}, 'Game feel: '), cnum('animSpeed', 'Animation speed', .2, 3, .1), cnum('viewRecoil', 'View recoil', 0, 3, .1), cnum('hitStop', 'Impact stop (frames)', 0, 4, .1),
            el('button', { class: 'alt', onclick: () => { C.animSpeed = 1.35; C.viewRecoil = 1.35; C.hitStop = 1.6; dirty = true; renderAll(); } }, 'Arcade punch'),
            el('button', { class: 'alt', onclick: () => { C.animSpeed = .85; C.viewRecoil = .8; C.hitStop = .6; dirty = true; renderAll(); } }, 'Heavy simulation')));
    /* ---- the arsenal: Halo-style UNSC and Covenant weapons, every behaviour number editable ---- */
    const wbook = () => { if (!C.weapons || typeof C.weapons !== 'object') C.weapons = {}; return C.weapons; };
    const wt = el('table', { class: 'tbl' }, el('tr', {}, ...['Weapon', 'Damage', 'Rate', 'Mag', 'Reserve', 'Spread', 'Pellets', 'Burst', 'Splash', 'Homing', 'Overheat', 'Supercombine', 'Cost', ''].map(h => el('th', {}, h))));
    for (const w of Arc.WEAPONS) {
        const WB = wbook(), cur = Object.assign({}, w, WB[w.id] || {});
        const wn = (k, min, max, step) => el('input', { type: 'number', min: min, max: max, step: step || 1, value: cur[k] == null ? (w[k] || 0) : cur[k], style: 'width:56px', onchange: e => {
            const v = +e.target.value; WB[w.id] = Object.assign({}, w, WB[w.id] || {});
            WB[w.id][k] = isFinite(v) ? Math.max(min, Math.min(max, v)) : (w[k] || 0); dirty = true;
        } });
        wt.append(el('tr', { title: w.about }, el('td', {}, w.name + (w.kind === 'covenant' ? '  ⚡' : '')), el('td', {}, wn('dmg', 0, 40, .1)), el('td', {}, wn('rate', 1, 120, 1)), el('td', {}, wn('mag', 0, 200, 1)), el('td', {}, wn('reserve', 0, 600, 5)), el('td', {}, wn('spread', 0, .4, .005)), el('td', {}, wn('pellets', 1, 12, 1)), el('td', {}, wn('burst', 1, 6, 1)), el('td', {}, wn('splash', 0, 8, .2)), el('td', {}, wn('homing', 0, 1.5, .05)), el('td', {}, wn('overheat', 0, 20, .5)), el('td', {}, wn('supercombine', 0, 30, 1)), el('td', {}, wn('cost', 0, 9999, 50)),
            el('td', {}, el('button', { class: 'mini alt', onclick: () => { delete C.weapons[w.id]; dirty = true; renderAll(); } }, '↺'))));
    }
    box.append(el('p', { class: 'hint' }, 'The arsenal: UNSC firearms (MA5B assault rifle with its 60-round mag, BR55 three-round burst, M6D magnum, M90 shotgun, SRS99 sniper with a scope, M41 rocket launcher, M7 SMG) and Covenant energy weapons (homing needler with a supercombine, overheat plasma rifle, energy sword). Burst, splash, homing, overheat and supercombine are real behaviours, not labels; every number here is saved with the game and used by Play and the PC export.'), wt,
        el('div', { class: 'row wrap' },
            el('button', { class: 'alt', onclick: () => { C.streakList = Arc.STREAKS.map(s => ({ id: s.id, at: s.at, on: true })); dirty = true; renderAll(); } }, 'Reset the killstreak ladder'),
            el('button', { class: 'alt', onclick: () => { C.melee = {}; C.comboWindow = Arc.DEFAULTS.military.comboWindow; C.comboScale = Arc.DEFAULTS.military.comboScale; C.juggleBonus = Arc.DEFAULTS.military.juggleBonus; C.swordLunge = Arc.DEFAULTS.military.swordLunge; dirty = true; renderAll(); } }, 'Reset the move list and combo rules'),
            el('button', { class: 'alt', onclick: () => { C.weapons = {}; dirty = true; renderAll(); } }, 'Reset the arsenal'),
            el('button', { class: 'alt', onclick: () => { C.perks = []; dirty = true; renderAll(); } }, 'Clear the loadout'),
            el('button', { class: 'alt', onclick: () => { C.ability = Arc.DEFAULTS.military.ability; C.abilityPower = 100; C.killstreaks = 1; C.streakEase = 100; C.perks = []; dirty = true; renderAll(); } }, 'Reset the ability, the loadout and the ladder speed')));
    /* ---- the story-mode landscape: what is left of Northern California, and who holds it ---- */
    const land = () => { if (!C.landscape || typeof C.landscape !== 'object') C.landscape = {}; return C.landscape; };
    const val = () => Arc.landscape(C.landscape);
    const lnum = (k, label, min, max) => el('label', {}, label + ' ', el('input', { type: 'number', min: min, max: max, value: val()[k], style: 'width:60px', onchange: e => { const n = Math.round(+e.target.value); if (isFinite(n)) land()[k] = Math.max(min, Math.min(max, n)); else delete land()[k]; dirty = true; renderAll(); } }));
    const ltxt = (k, label, max) => el('label', {}, label + ' ', el('input', { value: val()[k] || '', maxlength: max, style: 'width:140px', onchange: e => { land()[k] = e.target.value.slice(0, max); dirty = true; } }));
    const lfac = (which, label) => { const F = val()[which]; return el('div', { class: 'row wrap' }, el('b', {}, label + ' '),
        el('input', { value: F.name || '', maxlength: 24, style: 'width:150px', onchange: e => { const f = land()[which] || (land()[which] = {}); f.name = e.target.value.slice(0, 24); dirty = true; } }),
        el('input', { type: 'color', value: F.color || '#888888', onchange: e => { const f = land()[which] || (land()[which] = {}); f.color = e.target.value; dirty = true; } })); };
    /* the situational finishes: each one can be switched off (it falls back to the plain drop) and each pays its own bonus */
    const evchk = (k, label) => el('label', {}, el('input', { type: 'checkbox', checked: C[k] !== 0, onchange: e => { C[k] = e.target.checked ? 1 : 0; dirty = true; } }), ' ' + label);
    const evnum = (k, label) => el('label', {}, label + ' ', el('input', { type: 'number', min: 0, max: 2000, value: C[k] == null ? Arc.DEFAULTS.military[k] : C[k], style: 'width:58px', onchange: e => { C[k] = Math.max(0, Math.min(2000, Math.round(+e.target.value || 0))); dirty = true; } }));
    box.append(el('details', {}, el('summary', {}, '🏚 Story-mode landscape — post-apocalyptic Northern California'),
        el('p', { class: 'hint' }, 'The campaign runs through the burnt suburb, the gutted data centre, and the stores the two factions walled into forts. Every mission map is built from these settings: the biggest wall block becomes the data centre, the next become the forts (the west half of the valley is the west faction, the east half the east faction), and the small blocks are the houses the fire took. Saved with the project and used by Play and the PC export; the N64 cartridge has its own fixed maps.'),
        el('div', { class: 'row wrap' }, ltxt('region', 'Region', 24), lnum('houses', 'Burnt houses', 0, 8), lnum('dataCenters', 'Data centres', 0, 4), lnum('fortresses', 'Fortresses', 0, 4), lnum('pines', 'Redwoods', 0, 40), lnum('smoke', 'Smoke columns', 0, 6), lnum('fires', 'Fires burning', 0, 6)),
        el('div', { class: 'row wrap' }, lfac('factionA', 'West faction'), lfac('factionB', 'East faction')),
        el('div', { class: 'row wrap' }, el('b', {}, 'Signature finish: '),
            el('label', { title: '1+2 over a man still reeling from a combo cuts to a cinematic camera and finishes him' }, el('input', { type: 'checkbox', checked: C.executions !== 0, onchange: e => { C.executions = e.target.checked ? 1 : 0; dirty = true; } }), ' Executions'),
            el('label', {}, 'Points ', el('input', { type: 'number', min: 0, max: 2000, value: C.execScore == null ? Arc.DEFAULTS.military.execScore : C.execScore, style: 'width:64px', onchange: e => { C.execScore = Math.max(0, Math.min(2000, Math.round(+e.target.value || 0))); dirty = true; } })),
            el('label', {}, 'Length (frames) ', el('input', { type: 'number', min: 40, max: 160, value: C.execTicks == null ? Arc.DEFAULTS.military.execTicks : C.execTicks, style: 'width:64px', onchange: e => { C.execTicks = Math.max(40, Math.min(160, Math.round(+e.target.value || 76))); dirty = true; } })),
            el('label', { title: 'How long the picture holds on the blow in slow motion, in frames' }, 'Slow-mo (frames) ', el('input', { type: 'number', min: 0, max: 60, value: C.execSlow == null ? Arc.DEFAULTS.military.execSlow : C.execSlow, style: 'width:56px', onchange: e => { C.execSlow = Math.max(0, Math.min(60, Math.round(+e.target.value || 0))); dirty = true; } })),
            el('label', {}, el('input', { type: 'checkbox', checked: C.ash !== 0, onchange: e => { C.ash = e.target.checked ? 1 : 0; dirty = true; } }), ' Falling ash')),
        el('div', { class: 'row wrap' }, el('b', {}, 'Situational finishes: '),
            evchk('execAir', 'Air catch'), evnum('execScoreAir', 'pts'),
            evchk('execGround', 'Ground finish'), evnum('execScoreGround', 'pts'),
            evchk('execWall', 'Wall slam'), evnum('execScoreWall', 'pts')),
        el('p', { class: 'hint' }, 'The finish changes with how the man went down: caught in the air (launcher or juggle), already on the floor from a heavy stagger, shoved into a wall when his back is to one, or the silent drop in the open. Each has its own camera, pose and caption, and its own bonus below. Switching one off falls back to the silent drop instead of refusing the finish.'),
        el('div', { class: 'row wrap' },
            el('button', { class: 'alt', onclick: () => { C.landscape = { region: 'Northern California', factionA: { name: 'Convoy survivors', color: '#4a8ac8' }, factionB: { name: 'Kane militia', color: '#c8503a' } }; dirty = true; renderAll(); } }, 'NorCal apocalypse'),
            el('button', { class: 'alt', onclick: () => { delete C.landscape; dirty = true; renderAll(); } }, 'Reset the landscape')),
        el('p', { class: 'hint' }, 'How it is drawn: the data centre is one long building with rack walls, cooling units on the roof and a collapsed corner; each fort wears its faction\u2019s flag on a watchtower and paints a barricade at the street; the houses are charred walls with no roof, roof beams down in the ash and fires still burning; redwoods line the ridge, the highway runs broken through the valley and the haze carries smoke.')));
    /* ---- the campaign itself: every mission is a row here, so renaming an area, retargeting an objective, changing
     * the map size or adding a fifth mission is an on-screen edit saved in the project instead of a code change ---- */
    const misNow = () => (Array.isArray(C.missions) && C.missions.length ? C.missions : Arc.MISSIONS);
    const misEdit = (i, k, v) => { const list = misNow().map(m => Object.assign({}, m)); list[i] = Object.assign({}, list[i]); list[i][k] = v; C.missions = list; dirty = true; };
    const misNum = (i, k, lo, hi) => el('input', { type: 'number', min: lo, max: hi, value: misNow()[i][k], style: 'width:56px', onchange: e => {
        const v = Math.round(+e.target.value); misEdit(i, k, isFinite(v) ? Math.max(lo, Math.min(hi, v)) : misNow()[i][k]); renderAll(); } });
    const misTxt = (i, k, max, wd) => el('input', { value: misNow()[i][k], maxlength: max, style: 'width:' + wd + 'px', onchange: e => { misEdit(i, k, e.target.value); renderAll(); } });
    const misPick = (i, k, values) => {
        const s = el('select', {});
        for (const v of values) { const o = el('option', { value: v }, v); if (misNow()[i][k] === v) o.selected = true; s.append(o); }
        s.onchange = () => { misEdit(i, k, s.value); renderAll(); };
        return s;
    };
    const misGun = (i, slot) => {
        const cur = (misNow()[i].find || [])[slot] || '', s = el('select', {}, el('option', { value: '' }, 'none'));
        for (const w of Arc.WEAPONS) { const o = el('option', { value: w.id }, w.short || w.name); if (w.id === cur) o.selected = true; s.append(o); }
        s.onchange = () => { const f = (misNow()[i].find || []).slice(); if (s.value) f[slot] = s.value; else f.splice(slot, 1); misEdit(i, 'find', f.filter(Boolean)); renderAll(); };
        return s;
    };
    const misMove = (i, d) => {
        const list = misNow().map(m => Object.assign({}, m)), j = i + d;
        if (j < 0 || j >= list.length) return;
        const t = list[i]; list[i] = list[j]; list[j] = t; C.missions = list; dirty = true; renderAll();
    };
    const misRows = el('table', { class: 'tbl' }, el('tr', {}, ...['#', 'Mission', 'Brief', 'Goal', 'Map', 'Enemies', 'Guards', 'Intel', 'Guns found', 'Landscape', 'Areas (comma separated)', ''].map(h => el('th', {}, h))));
    misNow().forEach((m, i) => {
        const intel = el('input', { type: 'checkbox', checked: m.intel !== 0, disabled: m.goal === 'intel', title: m.goal === 'intel' ? 'The intel objective always carries the file' : 'A black file to recover', onchange: e => { misEdit(i, 'intel', e.target.checked ? 1 : 0); renderAll(); } });
        misRows.append(el('tr', {}, el('td', {}, String(i + 1)), el('td', {}, misTxt(i, 'name', 20, 96)), el('td', {}, misTxt(i, 'brief', 90, 170)),
            el('td', {}, misPick(i, 'goal', Arc.MISSION_GOALS)), el('td', {}, misNum(i, 'size', 12, 40)), el('td', {}, misNum(i, 'enemies', 0, 40)),
            el('td', {}, misNum(i, 'guards', 0, 8)), el('td', {}, intel), el('td', {}, misGun(i, 0), ' ', misGun(i, 1)), el('td', {}, misPick(i, 'land', Arc.MISSION_LANDS)),
            el('td', {}, el('input', { value: (m.areas || []).join(', '), style: 'width:180px', onchange: e => { misEdit(i, 'areas', e.target.value.split(',').map(s => s.trim()).filter(Boolean)); renderAll(); } })),
            el('td', {}, el('button', { class: 'mini alt', title: 'Move this mission earlier', onclick: () => misMove(i, -1) }, '\u25b2'),
                el('button', { class: 'mini alt', title: 'Move this mission later', onclick: () => misMove(i, 1) }, '\u25bc'),
                el('button', { class: 'mini alt', title: 'Take this mission out of the campaign', onclick: () => {
                    if (misNow().length < 2) { notify('A campaign needs at least one mission.'); return; }
                    const list = misNow().map(q => Object.assign({}, q)); list.splice(i, 1); C.missions = list; dirty = true; renderAll();
                } }, '\u2715'))));
    });
    box.append(el('details', {}, el('summary', {}, '\ud83d\uddfa Campaign missions — rename, retarget, add a fifth'),
        el('p', { class: 'hint' }, 'Each row is one mission of the campaign and they play in this order. The name and the brief are what the mission card and the start menu show; the areas are announced one at a time as you push from the insertion point to the objective. Goal: extract (get to the extraction point), kill (drop the garrison, then extract) or intel (recover the black file, then extract). Map sets the size of the level, Enemies and Guards how many soldiers hold it, and Guns found which weapons lie in the opening area. Landscape picks the scenery the mission leans on. Every change is saved in this project and is what Play and the PC export run; the N64 cartridge keeps its own four fixed missions.'),
        misRows,
        el('div', { class: 'row wrap' },
            el('button', { class: 'alt', onclick: () => {
                const list = misNow().map(m => Object.assign({}, m));
                if (list.length >= Arc.MISSIONS_MAX) { notify('A campaign holds up to ' + Arc.MISSIONS_MAX + ' missions.'); return; }
                list.push({ name: 'New mission', brief: 'Clear the area and reach extraction.', goal: 'extract', size: 18, enemies: 8, guards: 2, intel: 0, find: ['rifle'], areas: ['Insertion', 'Approach', 'Objective', 'Extraction'], land: 'mixed' });
                C.missions = list; dirty = true; renderAll();
            } }, '\uff0b Add a mission'),
            el('button', { class: 'alt', onclick: () => { delete C.missions; dirty = true; renderAll(); } }, 'Reset the campaign to the built-in missions'))));
    /* ---- career: the progress a player carries between runs (medals, best scores and mission unlocks) ---- */
    const carNow = () => Arc.careerLoad(C);
    const carSave = c => { Arc.careerStore(C, c); dirty = true; renderAll(); };
    const car0 = carNow();
    const carRows = el('table', { class: 'tbl' }, el('tr', {}, el('th', {}, 'Mission'), el('th', {}, 'Medal'), el('th', {}, 'Best score'), el('th', {}, 'Open')));
    Arc.missionList(C).forEach((m, i) => carRows.append(el('tr', {},
        el('td', {}, (i + 1) + '  ' + m.name), el('td', {}, Arc.CAREER_MEDALS[car0.medals[i]] || 'none'),
        el('td', {}, String(car0.best[i] || 0)), el('td', {}, Arc.careerUnlocked(car0, i) ? 'yes' : 'no'))));
    const carNum = (k, label) => el('label', {}, label + ' ', el('input', { type: 'number', min: 0, max: 9999, value: C[k] == null ? Arc.DEFAULTS.military[k] : C[k], style: 'width:70px', onchange: e => { const v = Math.round(+e.target.value); if (isFinite(v)) C[k] = Math.max(0, Math.min(9999, v)); else delete C[k]; dirty = true; renderAll(); } }));
    box.append(el('details', {}, el('summary', {}, '🎖 Career — saved progress, mission unlocks and a medal per mission'),
        el('p', { class: 'hint' }, 'Career mode opens the campaign on a mission select: mission 1 is always open, and each mission you clear unlocks the next. Every mission keeps its bronze, silver or gold medal and its best score in this browser (the studio and the desktop window share the save), so progress survives closing the game. Switching it off plays the configured mission straight away.'),
        el('label', {}, el('input', { type: 'checkbox', checked: C.careerMode === 1, onchange: e => { C.careerMode = e.target.checked ? 1 : 0; dirty = true; renderAll(); } }), ' Career mode (mission select, unlocks and medals)'),
        el('p', { class: 'hint' }, 'Medals: bronze for clearing the mission, silver and gold for clearing it above these scores. A locked mission is refused until the one before it has been cleared.'),
        el('div', { class: 'row wrap' }, carNum('medalSilver', 'Silver at'), carNum('medalGold', 'Gold at')),
        carRows,
        el('div', { class: 'row wrap' },
            el('button', { class: 'alt', onclick: () => { const c2 = Arc.careerBlank(Arc.missionList(C).length); Arc.missionList(C).forEach((m, i) => { c2.cleared[i] = 1; c2.medals[i] = 3; c2.best[i] = 9999; }); carSave(c2); } }, 'Unlock every mission (gold)'),
            el('button', { class: 'alt', onclick: () => carSave(Arc.careerBlank(Arc.missionList(C).length)) }, 'Reset this career'))));
    return box;
}
