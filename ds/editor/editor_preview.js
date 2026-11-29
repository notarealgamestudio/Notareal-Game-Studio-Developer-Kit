/* editor_preview.js - "👁 See it in the game": a live example on every customisation tab.
   The picture is drawn by the engine that plays and exports the game (NRView -> NRArcade), with the project's own
   settings, so a change to colour, speed, counts, sprites, wall skins, camera or level layout shows up in it. For 2D
   games it draws the level the way the 2D engine shows it: backdrop, tiles, hero, enemies, items and lives.
   It is an example, not a ROM: a console build has its own screen size and colour depth. */
const PV = { cv: null, cap: null, ed: null, tab: '', timer: 0, frame: null, sig: '', busy: false, err: '', sel: -1, hit: null, mapMode: false };

function pvPrims(o) { const out = {}; for (const [k, v] of Object.entries(o || {})) if (v == null || typeof v !== 'object') out[k] = v; return out; }
/* anything that changes the picture: the game's numbers, the level, the art and the chosen looks */
function pvSig() {
    const a = P.arcade || {}, L = (P.levels && P.levels[curLevel]) || null, meta = P.meta || {};
    return JSON.stringify([a.mode, pvPrims(a.cfg), a.cfg && a.cfg.celestial, a.cfg && a.cfg.artLook, a.cfg && a.cfg.theme, a.cfg && a.cfg.spriteLook, a.cfg && a.cfg.rules, P.style, pvPrims(meta.physics), L ? [L.w, L.h, L.map.join(''), L.objects] : 0,
        P.tileset && P.tileset.image, P.background || meta.backdrop, meta.lives,
        P.sprites && Object.entries(P.sprites).map(([k, s]) => k + '=' + s.image + '/' + s.w + 'x' + s.h + '/' + s.frames),
        P.level3d && JSON.stringify([P.level3d.objs, P.level3d.spawn, P.level3d.half, Object.entries(P.level3d.facades || {}).map(([k, v]) => [k, v.name, String(v.src || '').length]), Object.entries(P.level3d.posters || {}).map(([k, v]) => [k, String(v.src || '').length]), Object.entries(P.level3d.cloth || {}).map(([k, v]) => [k, String(v.src || '').length]), Object.entries(P.level3d.faces || {}).map(([k, v]) => [k, String(v.src || '').length])]), P.fight || 0, P.puzzle || 0]);
}
/* which game this tab's options belong to: the fight ring and the puzzle boards are their own engines, the rest go
   through NRView (the minigame engines or the 2D level) */
function pvTarget() {
    const tab = PV.tab;
    if (tab === 'fight' && P.fight && typeof NRFight !== 'undefined') return 'fight';
    if ((tab === 'puzzle' || tab === 'bracelet') && P.puzzle && typeof NRPuzzle !== 'undefined') return 'puzzle';
    /* the level-builder tab always previews the map as the 3D platformer, even when another game type is selected */
    if (tab === 'level3d' && P.level3d && typeof NRArcade !== 'undefined' && NRArcade.MODES && NRArcade.MODES.sandbox3d) return 'arcade';
    return NRView.kind(P);
}
/* what the picture is made of, per tab, so the panel says which of the tab's options it shows */
function pvAbout(tab) {
    const T = {
        level: 'Your level as the 2D game draws it: backdrop, tiles, hero, enemies, items and lives. Painting the map, picking a theme, a pack or a hero changes this.',
        level3d: 'Your 3D map stood up in the 3D platformer: buildings wear their wall skin or uploaded picture, the Enemy tool places its kind and the spawn is where the hero starts.',
        chars: 'The hero and enemies as the game draws them. A premade hero, a face wrap, the character builder or another enemy sprite changes this.',
        arcade: 'Your minigame, played by its engine: colours, speed, counts, design, presets and difficulty are in this picture.',
        fight: 'The fight, drawn by the wrestling engine: wrestlers, arena, match type and rules.',
        world: 'Your RPG / open world on screen: map, people, buildings and the hero look.',
        puzzle: 'The puzzle game as it plays: board size, piece shapes, colours and rules.',
        color: 'The colouring book as it plays: the picture, the palette and the brush.',
        bracelet: 'The bracelet shop as it plays: threads, patterns, prices and days.',
        sigil: 'The rhythm / music maker as it plays: the lanes, the notes and the tempo.',
        godsim: 'Cosmos Keeper as it plays: pace, powers and the world.',
        berea: 'Berea as it plays: the map, the encounters and the campaign numbers.',
        frontier: 'The western town in 3D: buildings, people, weather and the hero look.',
        mhgb: 'Moonlight Holler as the Game Boy Color draws it: the farm, the people and the colours.',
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
    const a = P.arcade || {}, cfg = Object.assign({}, a.cfg || {});
    if (PV.tab === 'level3d') {
        const pl = await level3dPayload();
        cfg.level3d = pl.level3d; cfg.facades = pl.facades; cfg.cloth = pl.cloth; cfg.faces = pl.faces; cfg.posters = pl.posters;
        if (pl.heroStyle) cfg.heroStyle = pl.heroStyle;
        return NRView.make(P, { cfg: cfg, seed: 0x51a7, mode: 'sandbox3d' });
    }
    if (a.mode === 'sandbox3d' || a.mode === 'side3d') {
        const pl = await level3dPayload();
        if (pl.level3d.objs.length) { cfg.level3d = pl.level3d; cfg.facades = pl.facades; cfg.cloth = pl.cloth; cfg.faces = pl.faces; cfg.posters = pl.posters; }
        if (pl.heroStyle) cfg.heroStyle = pl.heroStyle;
        if (pl.level3d && pl.level3d.hp) cfg.health = pl.level3d.hp;
    }
    if (a.mode === 'rpg3d' && P.berea) cfg.berea = P.berea;
    return NRView.make(P, { cfg: cfg, seed: 0x51a7 });
}
function pvSay(g, text) {
    g.fillStyle = '#14141c'; g.fillRect(0, 0, 320, 240);
    g.fillStyle = '#cfd0da'; g.font = '12px sans-serif';
    String(text).split('\n').slice(0, 6).forEach((line, i) => g.fillText(line.slice(0, 46), 12, 30 + i * 18));
}
/* the fight and the puzzle games draw themselves onto a real canvas; manual mode keeps them off their own loop */
async function pvMakeLive(cv) {
    const kind = pvTarget();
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
        if (kind === 'fight' || kind === 'puzzle') {
            cv.width = 320; cv.height = 240;
            if (!PV.live || sig !== PV.sig) { PV.live = await pvMakeLive(cv); PV.sig = sig; }
            if (PV.live) { PV.live.game.step(2); if (PV.cap) PV.cap.textContent = PV.live.caption; }
        } else if (kind === 'arcade') {
            PV.live = null;
            const wantMode = PV.tab === 'level3d' ? 'sandbox3d' : (P.arcade && P.arcade.mode);
            if (!PV.frame || sig !== PV.sig || PV.frame.mode !== wantMode) { PV.frame = await pvMakeFrame(); PV.sig = sig; }
            if (PV.frame.game && PV.frame.game.s) PV.frame.game.s.editorSel = PV.mapMode ? PV.sel : -1;
            NRView.step(PV.frame, 8, {});
            NRView.draw(PV.frame, cv.getContext('2d'));
            if (PV.cap) PV.cap.textContent = PV.frame.caption;
            PV.err = '';
        } else if (kind === '2d') {
            PV.live = null;
            await pvDraw2d(cv);
            if (PV.cap) PV.cap.textContent = 'Your 2D level as the game draws it, with the hero, enemies, items and lives from this project.';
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
function previewCard(tabId) {
    PV.live = null; PV.sel = -1; PV.hit = null;
    const mapProject = !!(P && P.arcade && (P.arcade.mode === 'sandbox3d' || P.arcade.mode === 'side3d'));
    const editable = tabId === 'level3d' || mapProject;
    PV.mapMode = editable;
    const cv = el('canvas', { width: 320, height: 240, class: 'pix', style: 'width:100%;max-width:440px;image-rendering:pixelated;border-radius:6px;background:#14141c;display:block' + (editable ? ';cursor:pointer' : '') });
    const cap = el('p', { class: 'hint' }, 'Drawing the example…');
    const ed = editable ? el('div', {}) : null;
    const jumpChars = el('button', { class: 'alt mini', onclick: () => { if (typeof l3PvChars === 'function') l3PvChars(); else { tab = 'chars'; renderAll(); } } }, '🧍 Character editor');
    const box = el('div', { class: 'gfxpanel' },
        el('div', { class: 'row wrap' }, el('b', {}, editable ? '🎨 Click the picture to edit it' : '👁 See it in the game'), jumpChars, el('button', { class: 'alt mini', onclick: () => { PV.frame = null; PV.sig = ''; pvTick(); } }, '↻ Restart the example')),
        cv, editable ? el('p', { class: 'hint' }, 'Click a wall to change the picture it wears, or a person to open their character editor. Changes appear here immediately and are saved in this project.') : '',
        cap, ed, el('p', { class: 'hint' }, pvAbout(tabId) + ' An example drawn from this project, not a ROM: a console build has its own screen size and colour depth.'));
    PV.cv = cv; PV.cap = cap; PV.tab = tabId; PV.sig = ''; PV.ed = ed;
    if (editable) {
        PV.ed = ed;
        if (typeof l3PreviewEditor === 'function') ed.append(l3PreviewEditor());
        cv.onclick = e => {
            const s = PV.frame && PV.frame.game && PV.frame.game.s;
            if (!s || typeof s.pick !== 'function') return;
            const r = cv.getBoundingClientRect(), sx = (e.clientX - r.left) * cv.width / Math.max(1, r.width), sy = (e.clientY - r.top) * cv.height / Math.max(1, r.height);
            const hit = s.pick(sx, sy);
            PV.hit = hit; PV.sel = hit ? hit.src : -1; L3.sel = PV.sel; L3.tool = 'select';
            if (PV.frame.game.s) PV.frame.game.s.editorSel = PV.sel;
            if (typeof L3.refresh === 'function') L3.refresh();
            if (typeof l3PreviewRefresh === 'function') l3PreviewRefresh();
            if (hit && PV.cap) PV.cap.textContent = 'Selected ' + hit.label.toLowerCase() + '. Edit it below; the yellow bracket shows what is selected.';
            else if (PV.cap) PV.cap.textContent = 'Nothing selected. Click a wall or a person in the picture above.';
        };
    }
    if (!PV.timer) PV.timer = setInterval(pvTick, 150);
    setTimeout(pvTick, 0);
    return box;
}
