/* editor_preview.js - "👁 See it in the game": a live example on every customisation tab.
   The picture is drawn by the engine that plays and exports the game (NRView -> NRArcade), with the project's own
   settings, so a change to colour, speed, counts, sprites, wall skins, camera or level layout shows up in it. For 2D
   games it draws the level the way the 2D engine shows it: backdrop, tiles, hero, enemies, items and lives.
   It is an example, not a ROM: a console build has its own screen size and colour depth. */
const PV = { cv: null, cap: null, ed: null, tab: '', timer: 0, frame: null, sig: '', busy: false, err: '', sel: -1, hit: null, mapMode: false, storeSel: null, skateSel: null, fightSel: null, w64Sel: null };

function pvPrims(o) { const out = {}; for (const [k, v] of Object.entries(o || {})) if (v == null || typeof v !== 'object') out[k] = v; return out; }
/* anything that changes the picture: the game's numbers, the level, the art and the chosen looks */
function pvSig() {
    const a = P.arcade || {}, L = (P.levels && P.levels[curLevel]) || null, meta = P.meta || {};
    return JSON.stringify([a.mode, pvPrims(a.cfg), a.cfg && a.cfg.celestial, a.cfg && a.cfg.artLook, a.cfg && a.cfg.theme, a.cfg && a.cfg.spriteLook, a.cfg && a.cfg.rules, P.style, pvPrims(meta.physics), L ? [L.w, L.h, L.map.join(''), L.objects] : 0,
        P.tileset && P.tileset.image, P.background || meta.backdrop, meta.lives,
        P.sprites && Object.entries(P.sprites).map(([k, s]) => k + '=' + s.image + '/' + s.w + 'x' + s.h + '/' + s.frames),
        P.level3d && JSON.stringify([P.level3d.objs, P.level3d.spawn, P.level3d.half, Object.entries(P.level3d.facades || {}).map(([k, v]) => [k, v.name, String(v.src || '').length]), Object.entries(P.level3d.posters || {}).map(([k, v]) => [k, String(v.src || '').length]), Object.entries(P.level3d.cloth || {}).map(([k, v]) => [k, String(v.src || '').length]), Object.entries(P.level3d.faces || {}).map(([k, v]) => [k, String(v.src || '').length])]),         P.fight || 0, P.wrestle || 0, P.cast || 0, P.puzzle || 0, P.money || 0, P.pzStaple || 0, P.race || 0, P.miniMode || 0, a.cfg && [a.cfg.store, a.cfg.heroStyle, a.cfg.customerStyles, a.cfg.types, a.cfg.people, a.cfg.pedStyles, a.cfg.trafficColors],
        P.world ? [P.world.player, P.world.maps.map(m => [m.id, m.w, m.h, (m.ground || []).join(''), m.entities, m.over])] : 0, P.menu, P.story, P.credits]);
}
/* which game this tab's options belong to: the fight ring and the puzzle boards are their own engines, the rest go
   through NRView (the minigame engines or the 2D level) */
function pvTarget() {
    const tab = PV.tab; PV.project = null;
    if (tab === 'puzzle' && typeof puzzleStaple === 'function' && puzzleStaple() === 'money') { PV.project = moneyProject(); return 'arcade'; }
    if (tab === 'wrestling' && P && P.wrestle && typeof w64LivePreview === 'function') return 'wrestle64';
    if (tab === 'fight' && P && P.wrestle && /wrestling/i.test(String(P.genre || '')) && typeof w64LivePreview === 'function') return 'wrestle64';
    if (tab === 'fight' && P.fight && typeof NRFight !== 'undefined') return 'fight';
    /* the bracelet bench is its own DS engine, not the match-3 board: show the real title/menu here */
    if (tab === 'bracelet') return 'bracelet';
    if (tab === 'puzzle' && P.puzzle && typeof NRPuzzle !== 'undefined') return 'puzzle';
    /* the World tab is the world map even when the project also carries an arcade setting */
    if (tab === 'world' && P.world && Array.isArray(P.world.maps) && P.world.maps.length && typeof NRWorld !== 'undefined') return 'world';
    /* the level-builder tab always previews the map as the 3D platformer, even when another game type is selected */
    if (tab === 'level3d' && P.level3d && typeof NRArcade !== 'undefined' && NRArcade.MODES && NRArcade.MODES.sandbox3d) return 'arcade';
    /* a racing project is drawn from its own track map and objects, not by the generic arcade road */
    if (P.miniMode === 'race' && P.levels && P.levels.length && typeof NRRace3D !== 'undefined') return 'race';
    return NRView.kind(P);
}
/* what the picture is made of, per tab, so the panel says which of the tab's options it shows */
function pvAbout(tab) {
    if (tab === 'level' && typeof P !== 'undefined' && P && P.miniMode === 'race') return 'Your track on the real circuit: the start grid, rival cars, checkpoints in driving order, boost pads and the finish line. Click your car, a rival, a checkpoint, a boost pad or the finish line to edit it — the same objects the game drives through.';
    const T = {
        level: 'Your level as the 2D game draws it: backdrop, tiles, hero, enemies, items and lives. Painting the map, picking a theme, a pack or a hero changes this.',
        level3d: 'Your 3D map stood up in the 3D platformer: buildings wear their wall skin or uploaded picture, the Enemy tool places its kind and the spawn is where the hero starts.',
        chars: 'The hero and enemies as the game draws them. A premade hero, a face wrap, the character builder or another enemy sprite changes this.',
        arcade: 'Your minigame, played by its engine: colours, speed, counts, design, presets and difficulty are in this picture.',
        fight: 'The 2D fight, drawn by the 2D fight engine: fighters, health, momentum and the ring palette.',
        wrestling: 'The 3D wrestling match: the same cast, ring palette, crowd and match rules the engine plays. Click a wrestler to change their look.',
        world: 'Your RPG / open world on screen: map, people, buildings and the hero look.',
        puzzle: 'The puzzle game as it plays: board size, piece shapes, colours and rules.',
        color: 'The colouring book as it plays: the picture, the palette and the brush.',
        bracelet: 'The bracelet shop as it plays: threads, patterns, prices and days.',
        sigil: 'The rhythm / music maker as it plays: the lanes, the notes and the tempo.',
        godsim: 'The god sim as it plays: pace, powers and the world.',
        berea: 'Berea as it plays: the map, the encounters and the campaign numbers.',
        frontier: 'The western town in 3D: buildings, people, weather and the hero look.',
        mhgb: 'The farm & life sim as the Game Boy Color draws it: the farm, the people and the colours.',
        assets: 'The asset library in the game: sky, ground and wall textures on the actual scene.',
        art: 'The art and sprites in the game: the hero, the tiles and the backdrop as they are used.',
        gfx: 'The graphics as the game uses them: the processed sprite on the scene it belongs to.',
        music: 'The game with this project’s music settings. The tune itself is heard with ▶ Preview on the music tab.',
        sound: 'The game with this project’s sound settings; the sounds themselves play from the buttons on this tab.',
        scenes: 'A cutscene of your game: the world you picked, the characters standing in it, the text box and the audio the scene plays.',
        story: 'A cutscene frame of your game: the banner text, the portrait and the scene behind it.',
        timeline: 'The game this timeline plays: your sections in order on the same engine.',
        settings: 'The game with this tab’s settings: title, console, look and rules.',
        identity: 'The game with its title, theme colours and cover wording.',
        touch: 'The DS game with the bottom-screen layout you pick here.'
    };
    return T[tab] || 'The game with the settings on this tab applied. Change an option and the picture follows.';
}

/* ---------- the example itself ---------- */
async function pvMakeFrame() {
    const Q = PV.project || P, a = Q.arcade || {}, cfg = Object.assign({}, a.cfg || {});
    if (PV.tab === 'level3d') {
        const pl = await level3dPayload();
        cfg.level3d = pl.level3d; cfg.facades = pl.facades; cfg.cloth = pl.cloth; cfg.faces = pl.faces; cfg.posters = pl.posters;
        if (pl.heroStyle) cfg.heroStyle = pl.heroStyle;
        return NRView.make(Q, { cfg: cfg, seed: 0x51a7, mode: 'sandbox3d' });
    }
    if (a.mode === 'sandbox3d' || a.mode === 'side3d') {
        const pl = await level3dPayload();
        if (pl.level3d.objs.length) { cfg.level3d = pl.level3d; cfg.facades = pl.facades; cfg.cloth = pl.cloth; cfg.faces = pl.faces; cfg.posters = pl.posters; }
        if (pl.heroStyle) cfg.heroStyle = pl.heroStyle;
        if (pl.level3d && pl.level3d.hp) cfg.health = pl.level3d.hp;
    }
    if (a.mode === 'rpg3d' && Q.berea) cfg.berea = Q.berea;
    return NRView.make(Q, { cfg: cfg, seed: 0x51a7 });
}
function pvSay(g, text) {
    g.fillStyle = '#14141c'; g.fillRect(0, 0, 320, 240);
    g.fillStyle = '#cfd0da'; g.font = '12px sans-serif';
    String(text).split('\n').slice(0, 6).forEach((line, i) => g.fillText(line.slice(0, 46), 12, 30 + i * 18));
}
/* the world map is drawn by NRWorld itself, on an offscreen canvas, so the picture is the same map the
   player walks through, not a hand-painted thumbnail. */
async function pvMakeWorld() {
    const c = document.createElement('canvas'); c.width = 256; c.height = 192;
    const imgs = {};
    for (const [k, s] of Object.entries(P.sprites || {})) { try { imgs[k] = await loadImage(s.image); if (s.td) imgs[k + '__td'] = await loadImage(s.td); } catch (e) { } }
    for (const t of (typeof worldTilesetList === 'function' ? worldTilesetList() : [])) { try { imgs['__ts_' + t.id] = await loadImage(t.image); } catch (e) { } }
    if (P.background) { try { imgs.__bg = await loadImage(P.background); } catch (e) { } }
    const game = NRWorld.play(c, P, { keys: {}, images: imgs, manual: true, music: () => { }, sound: () => { } });
    game.step(3);
    return { canvas: c, game: game };
}
/* the fight and the puzzle games draw themselves onto a real canvas; manual mode keeps them off their own loop */
async function pvMakeLive(cv) {
    const kind = pvTarget();
    if (kind === 'wrestle64') {
        return { mode: 'wrestle64', game: w64LivePreview(P), caption: '🤼 Wrestling 64: the 3D ring, crowd, ropes, mat and up to four wrestlers from your cast. Click a wrestler to edit their face, body and outfit; the N64 tab writes the same data into the .z64.' };
    }
    if (kind === 'fight') {
        const C = P.fight, imgs = {};
        for (const [k, s] of Object.entries(P.sprites || {})) { try { imgs[k] = await loadImage(s.image); } catch (e) { } }
        const game = NRFight.play(cv, { title: C.title, ring: C.ring || NRFight.DEFAULT.ring, moveset: C.moveset, fighters: (C.fighters || NRFight.DEFAULT.fighters).slice(0, 2) }, { manual: true, images: imgs, sprites: P.sprites, sound: () => { } });
        return { mode: 'fight', game: game, caption: 'The ring with your two fighters: names, colours, health, the ring floor and ropes, and the move set the engine reads. ' + ((C.fighters || []).map(f => f.name).join(' vs ') || '') };
    }
    if (kind === 'puzzle') {
        const cfg = Object.assign({}, (P.puzzle && P.puzzle.match3) || {});
        const game = NRPuzzle.play(cv, 'match3', cfg, { manual: true });
        return { mode: 'puzzle', game: game, caption: 'The match-3 board: size, colours, moves and score goal. Drawn by the puzzle engine that plays it.' };
    }
    return null;
}
/* the 2D game: a 160x120 window around the hero, drawn at 2x with the project's own tiles and sprites */
async function pvDraw2d(cv) {
    cv.width = 320; cv.height = 240;
    const g = cv.getContext('2d'); g.imageSmoothingEnabled = false;
    g.fillStyle = '#8fc4e8'; g.fillRect(0, 0, 320, 240);
    const c = NRView.camera(P, { level: curLevel, w: 160, h: 120 });
    if (!c) return pvSay(g, 'Add a level and the game appears here.');
    const L = c.level, S = 2, bgRef = P.background || (P.meta && P.meta.backdrop);
    PV.view = { x: c.x, y: c.y }; PV.level = L;
    if (bgRef) { try { const bg = await loadImage(bgRef); g.drawImage(bg, 0, 0, Math.min(bg.width, 256), Math.min(bg.height, 192), 0, 0, 320, 240); } catch (e) { } }
    const ts = P.tileset && P.tileset.image ? await loadImage(P.tileset.image).catch(() => null) : null;
    if (ts) for (let ty = Math.floor(c.y / 16); ty < Math.ceil((c.y + c.h) / 16); ty++) for (let tx = Math.floor(c.x / 16); tx < Math.ceil((c.x + c.w) / 16); tx++) {
        if (tx < 0 || ty < 0 || tx >= L.w || ty >= L.h) continue;
        const t = L.map[ty * L.w + tx]; if (!t) continue;
        g.drawImage(ts, t * 16, 0, 16, 16, Math.round((tx * 16 - c.x) * S), Math.round((ty * 16 - c.y) * S), 16 * S, 16 * S);
    }
    for (const o of L.objects || []) {
        if (o.type === 'power') { NR2DPowers.draw(g, Math.round((o.x * 16 + 2 - c.x) * S), Math.round((o.y * 16 + 2 - c.y) * S), 12 * S, o.power, 0); continue; }
        const icon = (typeof OBJ !== 'undefined' && OBJ.find(k => k.type === o.type) || {}).icon, s = icon && P.sprites && P.sprites[icon];
        if (!s) continue;
        try {
            const im = await loadImage(s.image), dy = o.type === 'goal' ? -16 : o.type === 'start' ? 16 - s.h : 0;
            g.drawImage(im, 0, 0, s.w, s.h, Math.round((o.x * 16 - c.x) * S), Math.round((o.y * 16 + dy - c.y) * S), s.w * S, s.h * S);
        } catch (e) { }
    }
    g.fillStyle = 'rgba(0,0,0,.38)'; g.fillRect(0, 0, 320, 20);
    g.fillStyle = '#fff'; g.font = 'bold 11px sans-serif';
    g.fillText('LIVES ' + ((P.meta && P.meta.lives) || 3), 8, 14);
    const nm = (P.meta && P.meta.title) || '';
    g.textAlign = 'right'; g.fillText(nm.slice(0, 22), 312, 14); g.textAlign = 'left';
}

async function pvTick() {
    const cv = PV.cv;
    if (!cv || !cv.isConnected) { clearInterval(PV.timer); PV.timer = 0; PV.frame = null; return; }
    if (PV.busy) return;
    PV.busy = true;
    try {
        const sig = pvSig(), kind = pvTarget();
        if (kind === 'fight' || kind === 'wrestle64' || kind === 'puzzle') {
            cv.width = 320; cv.height = 240;
            if (!PV.live || sig !== PV.sig) { PV.live = await pvMakeLive(cv); PV.sig = sig; }
            if (PV.live) { if (PV.live.mode === 'fight' && 'sel' in PV.live.game) PV.live.game.sel = PV.fightSel; if (PV.live.mode === 'wrestle64' && 'sel' in PV.live.game) PV.live.game.sel = PV.w64Sel; PV.live.game.step(2); if (PV.live.mode === 'wrestle64' && typeof PV.live.game.draw === 'function') PV.live.game.draw(cv.getContext('2d')); if (PV.cap) PV.cap.textContent = PV.live.caption; }
        } else if (kind === 'race') {
            PV.live = null;
            if (!PV.frame || !PV.frame.race || sig !== PV.sig) { PV.frame = { race: NRRace3D.make(P, curLevel, { attract: true }) }; PV.sig = sig; }
            PV.frame.race.step({}); PV.frame.race.step({});
            PV.frame.race.draw(cv.getContext('2d'));
            if (PV.cap) PV.cap.textContent = '🏁 ' + ((P.meta && P.meta.title) || 'Your race') + ' · ' + ((P.levels[curLevel] && P.levels[curLevel].name) || 'this track') + ': the real circuit, its rival cars, checkpoints and finish line. Press ▶ Test drive on the Level tab to take the wheel.';
            PV.err = '';
        } else if (kind === 'world') {
            PV.live = null;
            if (!PV.worldFrame || sig !== PV.sig) { PV.worldFrame = await pvMakeWorld(); PV.sig = sig; }
            const g = cv.getContext('2d'); g.imageSmoothingEnabled = false;
            g.fillStyle = '#05081a'; g.fillRect(0, 0, 320, 240); g.drawImage(PV.worldFrame.canvas, 0, 0, 320, 240);
            if (PV.cap) PV.cap.textContent = '🌍 ' + ((P.meta && P.meta.title) || 'Your world') + ' on the real world engine: the map, people, doors and your hero. Click it to edit the hero and map that are running here.';
            PV.err = '';
        } else if (kind === 'arcade') {
            PV.live = null;
            const Q = PV.project || P, wantMode = PV.tab === 'level3d' ? 'sandbox3d' : (Q.arcade && Q.arcade.mode);
            if (!PV.frame || sig !== PV.sig || PV.frame.mode !== wantMode) { PV.frame = await pvMakeFrame(); PV.sig = sig; }
            if (PV.frame.game && PV.frame.game.s) {
                const md = (PV.project || P).arcade && (PV.project || P).arcade.mode;
                PV.frame.game.s.editorSel = md === 'store3d' ? PV.storeSel : md === 'skate' ? PV.skateSel : (PV.mapMode ? PV.sel : -1);
            }
            NRView.step(PV.frame, 8, {});
            NRView.draw(PV.frame, cv.getContext('2d'));
            if (PV.cap) PV.cap.textContent = PV.frame.caption;
            PV.err = '';
        } else if (kind === '2d') {
            PV.live = null;
            await pvDraw2d(cv);
            if (PV.cap) PV.cap.textContent = 'Your 2D level as the game draws it, with the hero, enemies, items and lives from this project.';
            PV.err = '';
        } else if (PV_GAME_TABS[PV.tab] && typeof NRPlayMenu !== 'undefined') {
            /* game types whose engine only runs in a ROM still show their real title/menu here, so the
               tab is never a dead picture and a click still reaches that type's controls. */
            PV.live = null;
            if (!PV.menuFrame || sig !== PV.sig) { PV.menuFrame = NRPlayMenu.create(P, { w: 320, h: 240 }); PV.sig = sig; }
            PV.menuFrame.step({}); PV.menuFrame.draw(cv.getContext('2d'));
            if (PV.cap) PV.cap.textContent = '🎬 ' + ((P.meta && P.meta.title) || 'Your game') + ' — the real title and menu this project exports, drawn from its title, tagline, menu rows and story. Click it to open this game type’s controls.';
            PV.err = '';
        } else {
            pvSay(cv.getContext('2d'), 'Pick a game type (Minigames tab) or add a level, and its example appears here.');
            if (PV.cap) PV.cap.textContent = 'No game to draw yet.';
        }
    } catch (e) {
        PV.err = e.message;
        try { pvSay(cv.getContext('2d'), 'The example could not be drawn: ' + e.message); } catch (e2) { }
        if (PV.cap) PV.cap.textContent = 'The example could not be drawn: ' + e.message;
    }
    PV.busy = false;
}

/* ---------- the panel, put on every customisation tab by renderAll ---------- */
const PV_GAME_TABS = { level: 1, level3d: 1, chars: 1, arcade: 1, fight: 1, wrestling: 1, world: 1, puzzle: 1, color: 1, bracelet: 1, sigil: 1, godsim: 1, berea: 1, frontier: 1, mhgb: 1 };
/* the editor that owns the objects in this picture. A preview is not a dead screenshot: clicking it
   opens the same data the engine is drawing. */
function pvEditTab(kind, tabId) {
    if (tabId === 'bracelet') return 'bracelet';
    if (kind === 'wrestle64') return 'wrestling';
    if (kind === 'fight') return 'fight';
    if (kind === 'puzzle') return 'puzzle';
    if (kind === 'race' || kind === '2d') return 'level';
    const mode = ((PV.project || P) && (PV.project || P).arcade && (PV.project || P).arcade.mode) || '';
    if (kind === 'arcade') {
        if (mode === 'money' || mode === 'falling') return 'puzzle';
        if (mode === 'craft') return 'bracelet';
        if (mode === 'coloring' || mode === 'paint') return 'color';
        if (mode === 'frontier3d') return 'frontier';
        if (mode === 'godsim' || mode === 'alife' || mode === 'room') return 'godsim';
        if (mode === 'race' || mode === 'kartparty') return 'level';
        if (/sandbox3d|side3d|warfare3d|store3d|rpg3d|life3d/.test(mode)) return 'level3d';
        return 'arcade';
    }
    if (tabId === 'mhgb') return 'mhgb';
    if (tabId === 'sigil') return 'sigil';
    if (tabId === 'bracelet') return 'bracelet';
    if (tabId === 'frontier') return 'frontier';
    if (tabId === 'berea') return 'berea';
    if (tabId === 'godsim') return 'godsim';
    if (tabId === 'color') return 'color';
    if (tabId === 'world') return 'world';
    if (PV_GAME_TABS[tabId]) return tabId;
    return 'arcade';
}
function pvGoEdit(kind, tabId) {
    const target = pvEditTab(kind, tabId);
    if (!target) return;
    if (target === tab) {
        if (PV.quickPanel) {
            PV.quickPanel.open = true;
            try { PV.quickPanel.scrollIntoView({ block: 'nearest', behavior: 'smooth' }); const i = PV.quickPanel.querySelector('input,select,textarea'); if (i) i.focus(); } catch (e) { }
            notify('Quick edit opened under the picture: every field writes straight into this project.');
        } else notify('Use the controls below the picture to edit this game.');
        return;
    }
    tab = target; renderAll();
    notify('Opened the ' + target + ' editor for the game in the picture. The preview is drawn from the same data.');
}
/* a small in-place editor for game types whose engine objects are generated rather than stored one by one.
   It edits the real numbers the preview is using, so a click still changes the game in front of you. */
function pvQuickFields(kind) {
    const out = [];
    const commit = () => { dirty = true; PV.sig = ''; PV.frame = null; pvTick(); };
    const field = (obj, key, label, min, max, step) => {
        const v = obj[key];
        let input;
        if (typeof v === 'boolean') input = el('input', { type: 'checkbox', ...(v ? { checked: '' } : {}), onchange: e => { obj[key] = e.target.checked; commit(); } });
        else if (typeof v === 'number') input = el('input', { type: 'number', value: v, min: min == null ? undefined : min, max: max == null ? undefined : max, step: step || 1, style: 'width:64px', onchange: e => { obj[key] = Math.max(min == null ? -1e9 : min, Math.min(max == null ? 1e9 : max, +e.target.value || 0)); commit(); } });
        else if (typeof v === 'string' && /^#[0-9a-f]{6}$/i.test(v)) input = el('input', { type: 'color', value: v, onchange: e => { obj[key] = e.target.value; commit(); } });
        else input = el('input', { value: v == null ? '' : v, style: 'width:130px', onchange: e => { obj[key] = e.target.value; commit(); } });
        out.push(el('label', { style: 'margin:2px 6px 2px 0;font-size:12px' }, label + ' ', input));
    };
    if (kind === 'fight' && P.fight) {
        const C = P.fight;
        field(C, 'title', 'Match title');
        (C.fighters || []).slice(0, 2).forEach((f, i) => {
            field(f, 'name', 'Fighter ' + (i + 1) + ' name');
            field(f, 'hp', 'Health', 40, 300, 10);
            field(f, 'power', 'Power', .5, 2, .1);
            field(f, 'speed', 'Speed', .5, 1.6, .1);
            const keys = Object.keys(P.sprites || {});
            out.push(el('label', { style: 'margin:2px 6px 2px 0;font-size:12px' }, 'Sprite ', el('select', { onchange: e => { f.sprite = e.target.value; commit(); } }, ...keys.map(k => { const o = el('option', { value: k }, k); if (k === f.sprite) o.selected = true; return o; }))));
        });
        C.ring = C.ring || {};
        for (const [k, label] of [['floor', 'Ring floor'], ['rope', 'Ropes']]) if (typeof C.ring[k] === 'number') {
            const hex = '#' + C.ring[k].toString(16).padStart(6, '0');
            out.push(el('label', { style: 'margin:2px 6px 2px 0;font-size:12px' }, label + ' ', el('input', { type: 'color', value: hex, onchange: e => { C.ring[k] = parseInt(e.target.value.slice(1), 16); commit(); } })));
        }
    } else if (kind === 'puzzle' && P.puzzle) {
        const S = P.puzzle.match3 || P.puzzle[P.puzzle.mode] || P.puzzle;
        for (const [k, label, mn, mx] of [['w', 'Board width', 5, 10], ['h', 'Board height', 5, 10], ['colors', 'Gem colours', 3, 6], ['moves', 'Moves', 5, 80], ['goal', 'Score goal', 100, 20000]]) if (typeof S[k] === 'number') field(S, k, label, mn, mx);
        (S.palette || []).forEach((c, i) => out.push(el('label', { style: 'margin:2px 6px 2px 0;font-size:12px' }, 'Gem ' + (i + 1) + ' ', el('input', { type: 'color', value: c, onchange: e => { S.palette[i] = e.target.value; commit(); } }))));
    } else if (kind === 'world' && P.world) {
        const W = P.world, pl = W.player || (W.player = { hp: 5, speed: 1.4, attack: 1 });
        field(pl, 'hp', 'Hero health', 1, 99, 1);
        field(pl, 'speed', 'Walk speed', .5, 4, .1);
        field(pl, 'attack', 'Attack power', 0, 9, 1);
        if (typeof pl.sprite === 'string') field(pl, 'sprite', 'Hero sprite');
        if (W.maps && W.maps[0]) field(W.maps[0], 'name', 'First map name');
    } else if (kind === 'arcade' && (PV.project ? P.money : P.arcade)) {
        const A = (typeof NRArcade !== 'undefined') ? NRArcade : null, mode = PV.project ? 'money' : P.arcade.mode, C = PV.project ? P.money : (P.arcade.cfg = P.arcade.cfg || {});
        const D = (A && A.DEFAULTS && A.DEFAULTS[mode]) || {};
        const keys = Object.keys(D).filter(k => {
            const v = C[k] !== undefined ? C[k] : D[k];
            return ['string', 'number', 'boolean'].includes(typeof v) && !/^(level3d|facades|cloth|faces|posters|heroStyle)$/.test(k);
        }).slice(0, 14);
        for (const k of keys) { if (C[k] === undefined) C[k] = D[k]; field(C, k, k.replace(/_/g, ' ').replace(/(^|\s)\w/g, s => s.toUpperCase()), typeof D[k] === 'number' ? 0 : null, typeof D[k] === 'number' ? 100000 : null, typeof D[k] === 'number' ? 1 : null); }
        if (!keys.length) field(C, 'title', 'Title');
    }
    return out;
}
function pvQuickEditor(kind) {
    if (kind === 'fight' || kind === 'puzzle' || kind === 'arcade' || kind === 'world') {
        const fields = pvQuickFields(kind);
        if (!fields.length) return null;
        const box = el('details', { class: 'gfxpanel', style: 'margin-top:6px' }, el('summary', {}, '⚙ Quick edit this game'), el('p', { class: 'hint' }, 'These are the same values the picture is drawn from. Change one and the picture follows; the project is marked unsaved.'), el('div', { class: 'row wrap' }, ...fields));
        PV.quickPanel = box;
        return box;
    }
    return null;
}
function previewCard(tabId) {
    PV.live = null; PV.sel = -1; PV.hit = null; PV.tab = tabId; PV.quickPanel = null; PV.storeSel = null; PV.skateSel = null; PV.fightSel = null; PV.w64Sel = null;
    const gameMode = (P && P.arcade && P.arcade.mode) || '';
    const mapProject = !!(P && P.arcade && (P.arcade.mode === 'sandbox3d' || P.arcade.mode === 'side3d'));
    const can2d = !!(P && P.levels && P.levels.length);
    const raceMode = !!(P && P.miniMode === 'race' && P.levels && P.levels.length && typeof NRRace3D !== 'undefined');
    const kind = pvTarget();
    const editable = !!PV_GAME_TABS[tabId] || mapProject || can2d;
    PV.kind = kind; PV.mapMode = tabId === 'level3d' || mapProject; PV.raceMode = raceMode;
    const cv = el('canvas', { width: 320, height: 240, class: 'pix', style: 'width:100%;max-width:440px;image-rendering:pixelated;border-radius:6px;background:#14141c;display:block' + (editable ? ';cursor:pointer' : '') });
    const cap = el('p', { class: 'hint' }, 'Drawing the example…');
    const ed = editable ? el('div', {}) : null;
    const playBtn = el('button', { class: 'alt mini', onclick: () => testPlay() }, raceMode ? '▶ Test drive' : '▶ Test play');
    const jumpChars = el('button', { class: 'alt mini', onclick: () => { if (typeof l3PvChars === 'function') l3PvChars(); else { tab = 'chars'; renderAll(); } } }, '🧍 Character editor');
    const target = pvEditTab(kind, tabId);
    const quick = editable ? el('div', { class: 'row wrap', style: 'margin-top:6px' },
        el('button', { class: 'alt mini', onclick: () => pvGoEdit(kind, tabId) }, '🎨 Edit this game'),
        el('button', { class: 'alt mini', onclick: () => { tab = 'chars'; renderAll(); } }, '🧍 Characters'),
        el('button', { class: 'alt mini', onclick: () => { tab = 'assets'; renderAll(); } }, '🖼 Art & backgrounds')) : null;
    const hint = !editable ? '' : raceMode
        ? 'Click your car, a rival car, a checkpoint, a boost pad or the finish line in the picture to edit it. Every change appears here immediately and is saved in this project.'
        : kind === 'wrestle64'
            ? 'Click a wrestler in the 3D ring to open their face, body, outfit and move controls. The match, ring palette, crowd and rules are editable in the Wrestling tab below.'
            : gameMode === 'store3d'
            ? 'Click the clerk, any customer, a shelf, the counter, a prop or a wall in the 3D picture. The selected person or object is outlined in yellow and its own editor opens underneath.'
            : gameMode === 'skate'
                ? 'Click the skater, the board, a rail, a kicker or a letter in the picture. The selected thing gets its own editor underneath; every change is saved in this project.'
                : (PV.mapMode && typeof l3PreviewEditor === 'function')
            ? 'Click a wall to change the picture it wears, or a person to open their character editor. Changes appear here immediately and are saved in this project.'
            : (kind === '2d')
                ? 'Click the player or any object in the picture to change its sprite. Changes appear here immediately and are saved in this project.'
                : (kind === 'world')
                    ? 'Click anywhere in the picture to open the live world controls — hero health, walk speed, attack and the map name are the values this map is drawn from.'
                : 'Click anywhere in the picture to open the editor for this game type — ' + (target || 'this game') + '. The preview and the editor use the same project data.';
    const box = el('div', { class: 'gfxpanel' },
        el('div', { class: 'row wrap' }, el('b', {}, editable ? '🎨 Click the picture to edit it' : '👁 See it in the game'), playBtn, (typeof NRScope === 'undefined' || NRScope.hasCharacters(P)) ? jumpChars : '', el('button', { class: 'alt mini', onclick: () => { PV.frame = null; PV.sig = ''; pvTick(); } }, '↻ Restart the example')),
        cv, editable ? el('p', { class: 'hint' }, hint) : '',
        cap, ed, quick, pvQuickEditor(kind), el('p', { class: 'hint' }, pvAbout(tabId) + ' An example drawn from this project, not a ROM: a console build has its own screen size and colour depth.'));
    PV.cv = cv; PV.cap = cap; PV.sig = ''; PV.ed = ed;
    if (editable) {
        PV.ed = ed;
        if (PV.mapMode && typeof l3PreviewEditor === 'function') ed.append(l3PreviewEditor());
        cv.onclick = e => {
            const r = cv.getBoundingClientRect(), sx = (e.clientX - r.left) * cv.width / Math.max(1, r.width), sy = (e.clientY - r.top) * cv.height / Math.max(1, r.height);
            if (PV.raceMode) {
                const hit = PV.frame && PV.frame.race ? PV.frame.race.pick(sx, sy) : null;
                if (hit) { if (PV.cap) PV.cap.textContent = 'Selected ' + hit.label.toLowerCase() + '.'; if (typeof raceObjectEditor === 'function') raceObjectEditor(hit.type); }
                else if (PV.cap) PV.cap.textContent = 'Nothing selected. Click your car, a rival car, a checkpoint, a boost pad or the finish line.';
                return;
            }
            if (!PV.mapMode && kind === '2d') {
                const L = PV.level || (P.levels && P.levels[curLevel]); if (!L || !PV.view) return;
                const wx = sx / 2 + PV.view.x, wy = sy / 2 + PV.view.y;
                for (let i = L.objects.length - 1; i >= 0; i--) {
                    const o = L.objects[i], key = o.type === 'start' ? 'hero' : (typeof OBJ !== 'undefined' && OBJ.find(k => k.type === o.type) || {}).icon, sp = P.sprites && P.sprites[key];
                    const w = sp ? sp.w : 16, h = sp ? sp.h : 16, oy = o.type === 'goal' ? -16 : (o.type === 'start' ? 16 - h : 0);
                    if (wx >= o.x * 16 && wx <= o.x * 16 + w && wy >= o.y * 16 + oy && wy <= o.y * 16 + oy + h) {
                        if (PV.cap) PV.cap.textContent = 'Selected ' + (o.type === 'start' ? 'the player' : o.type) + '.';
                        gameObjectEditor(o.type); return;
                    }
                }
                if (PV.cap) PV.cap.textContent = 'Nothing selected. Click the player or an object in the picture above.'; return;
            }
            if (kind === 'wrestle64' && PV.live && PV.live.game && typeof PV.live.game.pick === 'function') {
                const hit = PV.live.game.pick(sx, sy);
                if (hit) {
                    PV.w64Sel = hit.src; PV.live.game.sel = hit.src; PV.hit = hit;
                    if (PV.cap) PV.cap.textContent = 'Selected ' + (hit.label || 'the ring') + '. Edit it below; the yellow marker shows the selection.';
                    if (PV.ed && typeof wrestle64PreviewEditor === 'function') { PV.ed.innerHTML = ''; PV.ed.append(wrestle64PreviewEditor(hit)); }
                    return;
                }
            }
            if (kind === 'fight' && PV.live && PV.live.game && typeof PV.live.game.pick === 'function') {
                const hit = PV.live.game.pick(sx, sy);
                if (hit) {
                    PV.fightSel = hit.src; PV.live.game.sel = hit.src; PV.hit = hit;
                    if (PV.cap) PV.cap.textContent = 'Selected ' + (hit.label || 'the ring') + '. Edit it below; the yellow bracket shows the selection.';
                    if (PV.ed && typeof fightPreviewEditor === 'function') { PV.ed.innerHTML = ''; PV.ed.append(fightPreviewEditor(hit)); }
                    return;
                }
            }
            if (PV.mapMode) {
                const s = PV.frame && PV.frame.game && PV.frame.game.s;
                if (!s || typeof s.pick !== 'function') return;
                const hit = s.pick(sx, sy);
                PV.hit = hit; PV.sel = hit ? hit.src : -1; L3.sel = PV.sel; L3.tool = 'select';
                if (PV.frame.game.s) PV.frame.game.s.editorSel = PV.sel;
                if (typeof L3.refresh === 'function') L3.refresh();
                if (typeof l3PreviewRefresh === 'function') l3PreviewRefresh();
                if (hit && PV.cap) PV.cap.textContent = 'Selected ' + hit.label.toLowerCase() + '. Edit it below; the yellow bracket shows what is selected.';
                else if (PV.cap) PV.cap.textContent = 'Nothing selected. Click a wall or a person in the picture above.';
                return;
            }
            if (kind === 'arcade' && PV.frame && PV.frame.game && PV.frame.game.s && typeof PV.frame.game.s.pick === 'function') {
                const s = PV.frame.game.s, hit = s.pick(sx, sy), md = (P.arcade && P.arcade.mode) || '';
                if (hit) {
                    PV.hit = hit;
                    if (PV.cap) PV.cap.textContent = 'Selected ' + (hit.label || hit.t || 'object') + '. Edit it below; the yellow bracket shows the selection.';
                    if (md === 'store3d') { PV.storeSel = hit.src; s.editorSel = hit.src; if (PV.ed && typeof storePreviewEditor === 'function') { PV.ed.innerHTML = ''; PV.ed.append(storePreviewEditor(hit)); } }
                    else if (md === 'skate') { PV.skateSel = hit.src; s.editorSel = hit.src; if (PV.ed && typeof skatePreviewEditor === 'function') { PV.ed.innerHTML = ''; PV.ed.append(skatePreviewEditor(hit)); } }
                    else pvGoEdit(kind, tabId);
                    return;
                }
            }
            pvGoEdit(kind, tabId);
        };
    }
    if (!PV.timer) PV.timer = setInterval(pvTick, 150);
    setTimeout(pvTick, 0);
    return box;
}
