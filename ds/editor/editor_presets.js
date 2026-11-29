/* ------------------------------------------------------------------ Style lab: art, sprites and gameplay for every engine
   One place to restyle a whole project. The pack cards apply an art style, a sprite look and a gameplay pack together;
   every slider below then edits the same P.presetStyle the engines read (cfg.theme / cfg.artLook / cfg.spriteLook / cfg.rules). */
function presetsTab(main) {
    const box = el('div', { class: 'pane' });
    if (typeof NRPresets === 'undefined') { box.append(el('h2', {}, '🎨 Style lab'), el('p', { class: 'hint' }, 'The preset library did not load.')); main.append(box); return; }
    const S = NRPresets.ensure(P), theme = NRPresets.theme(P), look = NRPresets.spriteLook(P), artLook = NRPresets.artLook(P), rules = NRPresets.rules(P);
    const save = () => { dirty = true; renderAll(); };
    box.append(el('h2', {}, '🎨 Style lab — art, sprites and gameplay'),
        el('p', { class: 'hint' }, 'Restyle the whole game without touching code. A pack sets an art palette, a sprite look and a gameplay rule set at once; the controls below change any part on its own. Everything is saved in this project and the engines read it: the arcade games use the palette and rules, the kart racer uses them for its menus, tracks and HUD, the 3D worlds use the sky and ground, and the car handling preset is shared by every drivable car.'));

    const packCards = el('div', { class: 'cards' });
    NRPresets.PACKS.forEach(p => packCards.append(el('div', { class: 'card' + (S.pack === p.id ? ' on' : ''), onclick: () => { NRPresets.apply(P, p.id); save(); } },
        el('b', {}, p.name), el('small', {}, p.about),
        el('small', {}, '🎨 ' + NRPresets.art(p.art).name + ' · 🧍 ' + NRPresets.sprite(p.sprite).name + ' · 🎮 ' + NRPresets.play(p.play).name),
        el('button', { class: 'go', onclick: e => { e.stopPropagation(); NRPresets.apply(P, p.id); save(); } }, 'Use this pack'))));
    box.append(el('h3', {}, '✨ One-click packs'), packCards);

    /* ---- live preview: sky, ground, road and a sprite drawn from the current settings ---- */
    const cv = el('canvas', { width: 260, height: 120, style: 'width:100%;max-width:520px;border:1px solid #444;border-radius:8px;background:#000;image-rendering:pixelated' });
    const g = cv.getContext('2d');
    const paint = () => {
        const th = NRPresets.theme(P), lk = NRPresets.spriteLook(P), al = NRPresets.artLook(P);
        const sky = NRPresets.hex(th.sky), sky2 = NRPresets.hex(th.sky2), gnd = NRPresets.hex(th.ground), road = NRPresets.hex(th.road), acc = NRPresets.hex(th.accent), acc2 = NRPresets.hex(th.accent2), ink = NRPresets.hex(th.ink);
        if (g.createLinearGradient) { const grd = g.createLinearGradient(0, 0, 0, 120); grd.addColorStop(0, sky); grd.addColorStop(.62, sky2); g.fillStyle = grd; } else g.fillStyle = sky;
        g.fillRect(0, 0, 260, 120);
        g.fillStyle = gnd; g.fillRect(0, 78, 260, 42);
        g.fillStyle = road; g.beginPath(); g.moveTo(112, 78); g.lineTo(148, 78); g.lineTo(200, 120); g.lineTo(60, 120); g.fill();
        g.strokeStyle = acc; g.lineWidth = 2; g.beginPath(); g.moveTo(130, 78); g.lineTo(130, 120); g.stroke(); g.lineWidth = 1;
        const px = Math.max(1, Math.round(lk.pixel || 2)), hd = lk.head || 1, sq = lk.squash || 1, cx = 130, base = 78;
        const headR = 7 * hd * px * .6, bodyH = 15 * sq * px * .6, bodyW = 9 * px * .6;
        g.fillStyle = 'rgba(0,0,0,.28)'; if (lk.shadow) { g.beginPath(); g.ellipse && g.ellipse(cx, base + 2, 12 * px * .6, 3.5 * px * .6, 0, 0, 7); g.fill(); }
        const rect = (x, y, w, h, col) => { g.fillStyle = col; g.fillRect(x, y, w, h); if (lk.outline) { g.strokeStyle = ink; g.lineWidth = lk.outline; g.strokeRect(x, y, w, h); g.lineWidth = 1; } };
        rect(cx - bodyW / 2, base - bodyH, bodyW, bodyH, acc);            /* body */
        rect(cx - bodyW * .38, base - bodyH - headR * 1.6, bodyW * .76, headR * 1.4, acc2);  /* head */
        rect(cx - bodyW * .76, base - headR * 1.4, bodyW * .5, headR * 1.5, ink);            /* hair */
        rect(cx - bodyW * .62, base - bodyH * .78, bodyW * .34, bodyH * .5, ink);            /* arms/legs */
        rect(cx + bodyW * .28, base - bodyH * .78, bodyW * .34, bodyH * .5, ink);
        if (al.scanlines) { g.fillStyle = 'rgba(0,0,0,.16)'; for (let y = 0; y < 120; y += 3) g.fillRect(0, y, 260, 1); }
        if (al.glow) { g.fillStyle = 'rgba(255,255,255,.08)'; g.fillRect(0, 0, 260, 26); }
        g.fillStyle = 'rgba(0,0,0,.55)'; g.fillRect(0, 0, 150, 14); g.fillStyle = '#fff'; g.font = '9px monospace'; g.textAlign = 'left'; g.fillText(NRPresets.art(S.art).name + ' · ' + NRPresets.sprite(S.sprite).name, 4, 10);
    };
    paint();
    box.append(el('h3', {}, 'Live preview'), cv, el('p', { class: 'hint' }, 'The sky, ground, road and the sprite are drawn from the same palette, outline and shadow settings the games use.'));

    /* ---- art ---- */
    const artSel = el('select', { onchange: e => { NRPresets.applyArt(P, e.target.value); save(); } }, ...NRPresets.ART.map(a => { const o = el('option', { value: a.id }, a.name + ' — ' + a.about); if (a.id === S.art) o.selected = true; return o; }));
    const palRow = el('div', { class: 'row wrap' });
    [['sky', 'Sky top'], ['sky2', 'Sky bottom'], ['ground', 'Ground'], ['road', 'Road'], ['kerb', 'Kerb'], ['wall', 'Walls'], ['accent', 'Accent'], ['accent2', 'Second accent'], ['ink', 'Ink / outline'], ['ui', 'UI text']].forEach(([k, n]) => palRow.append(el('label', {}, n + ' ', el('input', { type: 'color', value: NRPresets.hex(theme[k]), title: 'Every engine that draws this colour uses it', onchange: e => { NRPresets.set(P, 'palette', k, e.target.value); save(); } }))));
    const artRange = (k, n, mn, mx, st) => el('label', {}, n + ' ', el('input', { type: 'range', min: mn, max: mx, step: st, value: artLook[k], onchange: e => { NRPresets.set(P, 'artLook', k, +e.target.value); save(); } }), ' ' + (+artLook[k]).toFixed(2));
    box.append(el('h3', {}, '🎨 Art style'), el('div', { class: 'row wrap' }, el('label', {}, 'Preset ', artSel), el('button', { class: 'alt', onclick: () => { NRPresets.applyArt(P, S.art); save(); } }, 'Reset this art style')),
        el('p', { class: 'hint' }, NRPresets.art(S.art).about), el('h4', {}, 'Palette'), palRow,
        el('div', { class: 'row wrap' }, artRange('dither', 'Dithering', 0, 1, .05), artRange('glow', 'Glow / bloom', 0, 1, .05), artRange('saturation', 'Saturation', 0, 1.6, .05), artRange('contrast', 'Contrast', .6, 1.6, .05), artRange('grain', 'Film grain', 0, .4, .02), artRange('scanlines', 'Scanlines', 0, 1, 1), artRange('grade', 'Game signature', 0, 2, .05)),
        el('p', { class: 'hint' }, 'Game signature is the final full-screen grade each engine applies after it draws: a mild tint, contrast and texture chosen from that game\'s story and vibe. 0 turns it off; 2 doubles it. The sliders above scale the same pass, so a style pack still restyles every screen.'),
        (() => {
            if (typeof NRArcade === 'undefined' || !NRArcade.SIGNATURE) return el('div');
            const rows = Object.keys(NRArcade.SIGNATURE).map(id => {
                const s = NRArcade.SIGNATURE[id], m = (NRArcade.MODES[id] || {}).name || id, name = m.split(' (')[0], c = s.tint || [200, 210, 230];
                return el('tr', {}, el('td', {}, el('span', { style: 'display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:6px;vertical-align:middle;background:rgb(' + c.join(',') + ')' }), name), el('td', {}, 'saturation ' + s.sat.toFixed(2) + ' · contrast ' + s.con.toFixed(2) + (s.scan ? ' · scanlines ' + Math.round(s.scan * 100) + '%' : '') + (s.grain ? ' · grain ' + Math.round(s.grain * 100) + '%' : '')));
            });
            return el('div', {}, el('h4', {}, 'Screen signature per game'), el('p', { class: 'hint' }, 'Each game keeps its own grade: the life sim is violet and gold, the kart party is bright arcade, the warfare RPG is amber, the military shooter is desaturated field green, and so on. The list is read from the engines, so newly added games appear here automatically.'), el('table', { class: 'tbl' }, el('tr', {}, el('th', {}, 'Game'), el('th', {}, 'Signature')), ...rows));
        })(),
        el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', checked: !!artLook.outline, onchange: e => { NRPresets.set(P, 'artLook', 'outline', e.target.checked ? 1 : 0); save(); } }), ' Inked outlines'),
            el('button', { class: 'alt', onclick: () => { NRPresets.applyArt(P, S.art); save(); } }, 'Reset the palette'),
            el('button', { class: 'alt', onclick: () => { if (P.arcade) { P.arcade.cfg = P.arcade.cfg || {}; P.arcade.cfg.themeMode = 'global'; P.arcade.cfg.theme = NRPresets.theme(P); } dirty = true; renderAll(); notify('This palette now repaints every kart track and the arcade menus.'); } }, 'Use this palette on every track')));

    /* ---- sprites ---- */
    const sprSel = el('select', { onchange: e => { NRPresets.applySprites(P, e.target.value); save(); } }, ...NRPresets.SPRITES.map(a => { const o = el('option', { value: a.id }, a.name + ' — ' + a.about); if (a.id === S.sprite) o.selected = true; return o; }));
    const sprRange = (k, n, mn, mx, st) => el('label', {}, n + ' ', el('input', { type: 'range', min: mn, max: mx, step: st, value: look[k], onchange: e => { NRPresets.set(P, 'sprite', k, +e.target.value); save(); } }), ' ' + (+look[k]).toFixed(2));
    box.append(el('h3', {}, '🧍 Sprites & characters'), el('div', { class: 'row wrap' }, el('label', {}, 'Sprite look ', sprSel), el('button', { class: 'alt', onclick: () => { NRPresets.applySprites(P, S.sprite); save(); } }, 'Reset this sprite look')),
        el('p', { class: 'hint' }, NRPresets.sprite(S.sprite).about),
        el('div', { class: 'row wrap' }, sprRange('pixel', 'Pixel size', 1, 4, 1), sprRange('outline', 'Outline', 0, 2, 1), sprRange('anim', 'Animation speed', .5, 2, .05), sprRange('head', 'Head size', .7, 1.5, .05), sprRange('squash', 'Squash & stretch', .5, 1.5, .05), sprRange('saturation', 'Sprite saturation', 0, 1.5, .05)),
        el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', checked: !!look.shadow, onchange: e => { NRPresets.set(P, 'sprite', 'shadow', e.target.checked ? 1 : 0); save(); } }), ' Contact shadows'), el('label', {}, el('input', { type: 'checkbox', checked: !!look.dither, onchange: e => { NRPresets.set(P, 'sprite', 'dither', e.target.checked ? .5 : 0); save(); } }), ' Dither shading')),
        el('p', { class: 'hint' }, 'Sprite looks reach the 3D characters, the in-editor 2D drawing and the PC exports. The prebuilt DS / SNES / N64 / PlayStation ROMs keep their own baked sprite data: their engines are fixed binaries, so the cartridge art is not redrawn here.'));

    /* ---- gameplay ---- */
    const playSel = el('select', { onchange: e => { NRPresets.applyPlay(P, e.target.value); save(); } }, ...NRPresets.PLAY.map(a => { const o = el('option', { value: a.id }, a.name + ' — ' + a.about); if (a.id === S.play) o.selected = true; return o; }));
    const ruleRange = (k, n, mn, mx, st) => el('label', {}, n + ' ', el('input', { type: 'range', min: mn, max: mx, step: st, value: rules[k], onchange: e => { NRPresets.set(P, 'rules', k, +e.target.value); save(); } }), ' ' + (+rules[k]).toFixed(2));
    const cams = (typeof NRDrive !== 'undefined' ? NRDrive.VIEWS : [{ id: 'chase', name: '3rd person' }, { id: 'hood', name: '1st person · hood' }, { id: 'bumper', name: '1st person · bumper' }]);
    box.append(el('h3', {}, '🎮 Gameplay'), el('div', { class: 'row wrap' }, el('label', {}, 'Rules preset ', playSel), el('button', { class: 'alt', onclick: () => { NRPresets.applyPlay(P, S.play); save(); } }, 'Reset these rules')),
        el('p', { class: 'hint' }, NRPresets.play(S.play).about),
        el('div', { class: 'row wrap' }, ruleRange('speed', 'Game speed', .5, 2, .05), ruleRange('difficulty', 'Difficulty', .4, 2, .05), ruleRange('lives', 'Lives', 1, 9, 1), ruleRange('enemies', 'Enemy count', .3, 2, .05), ruleRange('laps', 'Race laps', 1, 9, 1), ruleRange('gravity', 'Gravity', .6, 1.4, .05), ruleRange('rubber', 'Rubber-band AI', 0, 1, .05)),
        el('div', { class: 'row wrap' }, el('label', {}, 'Default camera ', el('select', { onchange: e => { NRPresets.set(P, 'rules', 'camera', e.target.value); save(); } }, ...cams.map(c => { const o = el('option', { value: c.id }, c.name); if ((rules.camera || 'chase') === c.id) o.selected = true; return o; }))),
            el('label', {}, el('input', { type: 'checkbox', checked: !!rules.items, onchange: e => { NRPresets.set(P, 'rules', 'items', e.target.checked ? 1 : 0); save(); } }), ' Items / weapons'),
            el('button', { class: 'alt', onclick: () => { NRPresets.reset(P); save(); } }, '↺ Reset the whole style')));

    /* ---- what this reaches ---- */
    const sum = NRPresets.summary(P);
    box.append(el('h3', {}, 'Where it is used'), el('table', { class: 'tbl' }, el('tr', {}, ...['Engine area', 'What it reads'].map(h => el('th', {}, h))),
        el('tr', {}, el('td', {}, 'Arcade games'), el('td', {}, 'Palette, sprite look and rules (speed, difficulty, lives, enemies, laps, camera, items)')),
        el('tr', {}, el('td', {}, 'Kart racer'), el('td', {}, 'Menu colours, every track\'s sky/road colours, laps, rivals, items and the default camera')),
        el('tr', {}, el('td', {}, '3D platforms & worlds'), el('td', {}, 'Sky, ground and the shared car handling preset / first- or third-person view')),
        el('tr', {}, el('td', {}, 'PC / Xbox export'), el('td', {}, 'The same palette and rule values, embedded in the exported page')),
        el('tr', {}, el('td', {}, 'Console ROMs'), el('td', {}, 'Fixed engines: their baked graphics and hard-coded cards are not changed by this page'))),
        el('p', { class: 'hint' }, 'Current mix: ' + sum.pack + ' · art ' + sum.art + ' · sprites ' + sum.sprite + ' · gameplay ' + sum.play + '. Saved in this project, so saving or exporting keeps it.'));
    main.append(box);
}
