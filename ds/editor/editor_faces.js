/* ------------------------------------------------------------------ face studio: the same face tools on every 3D game's tab
   The ICW / Tony Soprano face tools (a generated create-a-wrestler face from look controls, a wrap made from a photo,
   a picture you upload, and the console's own technique) used to live in the Characters and Cast tabs, so only the games
   whose cast they fed could reach them. This panel puts them on each 3D game's own tab: pick one of the game's people,
   change the face, see it, and keep it in the project. A game whose engine paints faces from numbers (the store, the
   skater) gets the look controls and a live portrait instead of a picture, and the numbers are written back. */

const FACED = { con: '', who: '' };
/* A face panel is a <details>, and every button in it that keeps something in the project redraws the tab, which builds
   a fresh panel - so without this the panel shut itself the moment a face was used, saved or nudged, and the preview the
   button was about vanished with it. Remember which panels the user opened, by their title. */
const FACE_OPEN = {};
const faceA = () => (typeof NRArtStyle === 'undefined' ? null : NRArtStyle);
const faceConsoleId = () => FACED.con || (P && P.console) || 'ds';
const faceHex = c => '#' + (Array.isArray(c) ? c : [198, 150, 116]).slice(0, 3).map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join('');
const faceRGB = h => [1, 3, 5].map(i => parseInt(String(h || '#000000').slice(i, i + 2), 16) || 0);

/* draw an RGBA image into the preview canvas, one source pixel per texel */
function facePaint(cv, rec) {
    if (!cv || !rec || !rec.im) return;
    const t = el('canvas', { width: rec.im.w, height: rec.im.h });
    t.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(rec.im.data), rec.im.w, rec.im.h), 0, 0);
    const g = cv.getContext('2d'); g.imageSmoothingEnabled = false; g.clearRect(0, 0, cv.width, cv.height);
    g.drawImage(t, 0, 0, cv.width, cv.height);
}

/* opts: { targets() -> [...], title, hint, empty, open, onChange(target, rec) }
   A target is what kit/nrfaces.js makes: { id, name, data, art(), face(), setFace(rec), clearFace(), textures, sync? } */
function faceStudio(opts) {
    const A = faceA();
    if (!A || typeof NRFaces === 'undefined') return el('p', { class: 'hint' }, 'The face tools need the art doctrine (kit/nrartstyle.js) and kit/nrfaces.js; this build does not have them.');
    const targets = (opts.targets && opts.targets()) || [];
    if (!targets.length) return el('p', { class: 'hint' }, opts.empty || 'This game has no 3D characters to change yet.');

    const who = () => targets.find(t => t.id === FACED.who) || targets[0];
    const box = el('div', {});
    const cv = el('canvas', { width: 128, height: 128, style: 'width:128px;height:128px;image-rendering:pixelated;border:1px solid #3d3460;border-radius:6px;background:#111;display:block;flex:0 0 auto' });
    const mcv = el('canvas', { width: 100, height: 100, style: 'width:100px;height:100px;image-rendering:pixelated;border:1px solid #3d3460;border-radius:6px;background:#111;display:block' });
    const hcv = el('canvas', { width: 176, height: 176, style: 'width:176px;height:176px;image-rendering:pixelated;border:1px solid #3d3460;border-radius:6px;background:#111;display:block;flex:0 0 auto' });
    /* the nudge waiting to be baked: fractions of the picture, wrapping (the engine uploads face textures with wrap on) */
    const NUDGE = { zoom: 1, panX: 0, panY: 0 };
    const msg = el('p', { class: 'hint' }, '');
    const controls = el('div', { style: 'flex:1;min-width:280px' });

    function paint(rec) { facePaint(cv, rec); }
    function preview() {
        const t = who();
        if (t.face()) imageData(t.face()).then(im => paint({ im: im })).catch(() => paint(NRFaces.portrait(t.data, t.art(), faceConsoleId())));
        else paint(NRFaces.portrait(t.data, t.art(), faceConsoleId()));
        menuPreview();
        headPreview();
        note();
    }
    /* The DS wraps the 64x64 picture right round the head, and the studio's Test Play pastes it flat on the front, so a
       picture that looks right in the previews can still land its eyes in the wrong place in the cartridge. This draws
       the engine's own head (engine/wrestling/source/wrestler.c) with the picture mapped the way it maps it. */
    function headPreview() {
        const t = who();
        if (t.textures === false) return;
        const generated = NRFaces.portrait(t.data, t.art(), faceConsoleId()).im;
        const draw = im => facePaint(hcv, { im: NRFaces.headImage(im, Object.assign({ size: 176 }, NUDGE)) });
        if (t.face()) imageData(t.face()).then(im => draw(im)).catch(() => draw(generated)); else draw(generated);
    }
    async function saveAlign() {
        const t = who();
        if (t.textures === false) return;
        if (!t.face()) { notify('Give ' + t.name + ' a face picture first (a photo, an upload or a drawn face), then line it up on the head.'); return; }
        if (NUDGE.zoom === 1 && !NUDGE.panX && !NUDGE.panY) { notify('No nudge to save: the picture already sits where it is.'); return; }
        try {
            const im = await imageData(t.face());
            const baked = NRFaces.fromWrap(NRFaces.alignWrap(im, NUDGE), faceConsoleId());
            NUDGE.zoom = 1; NUDGE.panX = NUDGE.panY = 0;   // the nudge is in the picture now: preview it as it is, once
            commit(baked);
            notify('Nudge saved into ' + t.name + '\u2019s 64\u00d764 face picture. The cartridge maps it the same way this head does, and the menu picture follows it.');
        } catch (e) { notify('Could not line that picture up: ' + e.message); }
    }
    function note() {
        const t = who(), con = faceConsoleId(), spec = A.spec(con);
        msg.textContent = t.textures === false
            ? 'The ' + spec.name + ' draws this face from the numbers above, not from a picture: the portrait is exactly the face they make. ' + (opts.numberNote || '')
            : t.face()
                ? 'Saved in the project as a ' + spec.name + ' face picture (' + spec.character.face.join('×') + ', ' + spec.character.colours + ' colours). The game draws it on the head instead of the generated face.'
                : 'No face picture on ' + t.name + ' yet. Change a control or press “Use this face” and it is saved with the project.';
    }
    /* the menu picture is its own image: the face below it stays whatever is painted on the model */
    function menuPreview() {
        const t = who();
        if (!t.setShot) return;
        const generated = () => NRFaces.menuPicture(NRFaces.portrait(t.data, t.art(), faceConsoleId()).im);
        const show = rec => { if (rec && rec.im) facePaint(mcv, rec); };
        if (t.shot()) imageData(t.shot()).then(im => show({ im: im })).catch(() => show(generated()));
        else if (t.face()) imageData(t.face()).then(im => show(NRFaces.menuPicture(im))).catch(() => show(generated()));
        else show(generated());
    }
    function menuNote() {
        const t = who();
        return t.shot()
            ? 'The roster, the select screen and the match HUD draw this picture; the head keeps the face skin above.'
            : 'The menu is showing the face above, cropped the way the engine does it. Give the wrestler a different menu picture (a promo shot, an older look, ring gear) and the head keeps its own face.';
    }
    function menuFrom(rec, what) {
        const t = who();
        if (!t.setShot || !rec || !rec.im) return;
        t.setShot(NRFaces.menuPicture(rec.im));
        dirty = true; menuPreview(); note(); renderAll();
        notify('Menu picture set for ' + t.name + (what ? ' from ' + what : '') + '. The face on the model is unchanged.');
    }
    function commit(rec) {
        const t = who();
        rec = rec || NRFaces.portrait(t.data, t.art(), faceConsoleId());
        if (t.textures === false) { if (t.sync) t.sync(t.data, rec.look, rec); }
        else t.setFace(rec);
        paint(rec); menuPreview(); dirty = true;
        if (opts.onChange) opts.onChange(t, rec);
        renderAll();
    }

    function lookRow(t) {
        const look = NRFaces.look(t.data, t.art()), set = (k, v) => { const a = t.art(); if (v == null) delete a[k]; else a[k] = v; commit(); };
        const pick = (label, names, value, k) => el('label', {}, label + ' ', el('select', { onchange: e => set(k, +e.target.value) },
            ...names.map((n, i) => { const o = el('option', { value: i }, n); if ((value | 0) === i) o.selected = true; return o; })));
        const colour = (label, key, value) => el('label', {}, label + ' ', el('input', { type: 'color', value: faceHex(value), onchange: e => set(key, faceRGB(e.target.value)) }));
        return el('div', {},
            el('div', { class: 'row wrap', style: 'gap:8px;align-items:center' },
                pick('Hair', A.hairStyles(), look.hairStyle, 'hairStyle'), pick('Beard', A.beards(), look.beard, 'beard'),
                pick('Eyes', A.eyeShapes(), look.eyes, 'eyes'), pick('Paint', A.paints(), look.paint, 'paint')),
            el('div', { class: 'row wrap', style: 'gap:8px;align-items:center' },
                colour('Skin', 'skin', look.skin), colour('Hair colour', 'hair', look.hair), colour('Accent', 'accent', look.accent),
                el('label', {}, el('input', { type: 'checkbox', ...(look.scar ? { checked: '' } : {}), onchange: e => set('scar', e.target.checked) }), ' Scar'),
                el('label', {}, el('input', { type: 'checkbox', ...(look.heel ? { checked: '' } : {}), onchange: e => set('heel', e.target.checked) }), ' Heel')));
    }

    function build() {
        const t = who(), con = faceConsoleId();
        FACED.who = t.id;
        NUDGE.zoom = 1; NUDGE.panX = 0; NUDGE.panY = 0;   // a nudge belongs to one picture: a rebuilt panel starts square
        box.innerHTML = ''; controls.innerHTML = '';
        const whoSel = el('select', { onchange: e => { FACED.who = e.target.value; build(); preview(); } },
            ...targets.map(x => { const o = el('option', { value: x.id }, x.name); if (x.id === t.id) o.selected = true; return o; }));
        const conSel = el('select', { onchange: e => { FACED.con = e.target.value; build(); preview(); } },
            A.consoles().map(c => { const o = el('option', { value: c }, A.spec(c).name); if (c === con) o.selected = true; return o; }));
        const presetSel = el('select', { onchange: e => {
            const pr = NRFaces.presets().find(p => p.id === e.target.value); if (!pr) return;
            const a = t.art(); Object.keys(a).forEach(k => delete a[k]); Object.assign(a, pr.art); commit();
        } }, el('option', { value: '' }, '— pick a face to start from —'), ...NRFaces.presets().map(p => el('option', { value: p.id }, p.name)));
        const photo = () => faceWrapMaker(null, (wrap, det) => {
            if (t.textures === false) { if (det && det.skin) { t.art().skin = det.skin; } commit(); notify('Face set for ' + t.name + ': the ' + A.spec(faceConsoleId()).name + ' paints it from the skin tone and the controls.'); return; }
            commit(NRFaces.fromWrap(wrap, faceConsoleId()));
            notify('Photo made into a ' + A.spec(faceConsoleId()).name + ' face picture for ' + t.name + '. Saved with the project.');
        });
        const upload = () => {
            const inp = el('input', { type: 'file', accept: 'image/png,image/*' });
            inp.onchange = async () => {
                const f = inp.files && inp.files[0]; if (!f) return;
                try {
                    const url = await new Promise((res, rej) => { const rd = new FileReader(); rd.onload = () => res(rd.result); rd.onerror = rej; rd.readAsDataURL(f); });
                    const im = await imageData(url); commit({ src: url, w: im.w, h: im.h, im: im });
                    notify('Face picture set from ' + f.name + ' for ' + t.name + '.');
                } catch (e) { notify('Could not read that picture: ' + e.message); }
            };
            inp.click();
        };
        const menuPhoto = () => faceWrapMaker(null, wrap => menuFrom({ im: wrap }, 'a photo'));
        const menuUpload = () => {
            const inp = el('input', { type: 'file', accept: 'image/png,image/*' });
            inp.onchange = async () => {
                const f = inp.files && inp.files[0]; if (!f) return;
                try {
                    const url = await new Promise((res, rej) => { const rd = new FileReader(); rd.onload = () => res(rd.result); rd.onerror = rej; rd.readAsDataURL(f); });
                    menuFrom({ im: await imageData(url) }, f.name);
                } catch (e) { notify('Could not read that picture: ' + e.message); }
            };
            inp.click();
        };
        /* a whole roster's photos at once: a photo named after its person finds them (hero.png -> Hero), and the
           photos nobody claimed fill the people left in roster order. Faces and menu pictures both take them. */
        const fileURL = f => new Promise((res, rej) => { const rd = new FileReader(); rd.onload = () => res(rd.result); rd.onerror = rej; rd.readAsDataURL(f); });
        const bulkPhotos = kind => {
            const inp = el('input', { type: 'file', accept: 'image/png,image/jpeg,image/*', multiple: 'multiple' });
            inp.onchange = async () => {
                const files = Array.from(inp.files || []); if (!files.length) return;
                const list = kind === 'menu' ? targets.filter(x => x.setShot) : targets.filter(x => x.textures !== false);
                const plan = NRFaces.photoPairs(list.map(x => x.name), files.map(f => f.name));
                let n = 0, miss = 0;
                for (const p of plan) {
                    const t = list[p.i], f = files[p.f];
                    if (!t || !f) { miss++; continue; }
                    try {
                        const im = await imageData(await fileURL(f));
                        if (kind === 'menu') t.setShot(NRFaces.menuPicture(im)); else t.setFace(NRFaces.fromWrap(im, faceConsoleId()));
                        n++;
                    } catch (e) { miss++; }
                }
                dirty = true; preview(); renderAll();
                notify((kind === 'menu' ? 'Menu pictures' : 'Face pictures') + ' set for ' + n + (n === 1 ? ' wrestler' : ' wrestlers') + ' from ' + files.length + ' photo(s)' + (miss ? '; ' + miss + ' left alone (no photo left for them, or it could not be read)' : '') + '. Saved with the project.');
            };
            inp.click();
        };
        /* an art pack in one go: one folder of portraits (the menu pictures) and one of face skins, one file each per
           character, named after them - the layout the reference character art pack comes in */
        const artPack = () => {
            const inp = el('input', { type: 'file', accept: 'image/png,image/jpeg,image/*', multiple: 'multiple', webkitdirectory: 'webkitdirectory' });
            inp.onchange = async () => {
                const files = Array.from(inp.files || []); if (!files.length) return;
                const pack = NRFaces.artPack(files.map(f => f.webkitRelativePath || f.name));
                const facePeople = targets.filter(x => x.textures !== false), menuPeople = targets.filter(x => x.setShot);
                let nf = 0, nm = 0, miss = 0;
                const give = async (people, entries, put) => {
                    let n = 0;
                    for (const p of NRFaces.photoPairs(people.map(x => x.name), entries.map(e => e.name))) {
                        const t = people[p.i], e = entries[p.f];
                        if (!t || !e) { continue; }
                        try { put(t, await imageData(await fileURL(files[e.i]))); n++; } catch (err) { miss++; }
                    }
                    return n;
                };
                if (pack.shots.length) nm = await give(menuPeople, pack.shots, (t, im) => t.setShot(NRFaces.menuPicture(im, { whole: true })));
                if (pack.faces.length) nf = await give(facePeople, pack.faces, (t, im) => t.setFace(NRFaces.fromWrap(im, faceConsoleId())));
                dirty = true; preview(); renderAll();
                const got = [];
                if (nf) got.push(nf + (nf === 1 ? ' face picture' : ' face pictures'));
                if (nm) got.push(nm + (nm === 1 ? ' menu picture' : ' menu pictures'));
                notify((pack.flat ? 'That folder has no portraits/ or face_skins/ inside it, so the photos went on the faces' : 'Art pack') +
                    ': ' + (got.length ? got.join(' and ') + ' set for this roster from ' + files.length + ' file(s)' : 'nothing here matched this roster') +
                    (pack.loose.length ? '; ' + pack.loose.length + ' file(s) outside those folders left alone' : '') +
                    (miss ? '; ' + miss + ' picture(s) could not be read' : '') + '. Saved with the project.');
            };
            inp.click();
        };
        /* the head preview's controls: pan and size, applied to the preview as you drag and only baked on Save */
        const headRow = t.textures === false ? '' : el('div', { style: 'margin-top:8px' },
            el('div', { class: 'row wrap', style: 'gap:10px;align-items:center' },
                el('b', {}, '👤 On the head'),
                el('label', {}, 'Pan ↔ ', el('input', { type: 'range', min: -32, max: 32, step: 1, title: 'slides the picture right or left around the head', value: String(Math.round(-NUDGE.panX * 64)), oninput: e => { NUDGE.panX = -(+e.target.value) / 64; headPreview(); } })),
                el('label', {}, 'Pan ↕ ', el('input', { type: 'range', min: -32, max: 32, step: 1, title: 'slides the picture up or down the head', value: String(Math.round(-NUDGE.panY * 64)), oninput: e => { NUDGE.panY = -(+e.target.value) / 64; headPreview(); } })),
                el('label', {}, 'Size ', el('input', { type: 'range', min: 50, max: 200, step: 5, value: String(Math.round(NUDGE.zoom * 100)), oninput: e => { NUDGE.zoom = (+e.target.value) / 100; headPreview(); } })),
                el('button', { class: 'go', onclick: saveAlign }, '✔ Save this alignment'),
                el('button', { class: 'alt', onclick: () => { NUDGE.zoom = 1; NUDGE.panX = 0; NUDGE.panY = 0; renderAll(); } }, '↺ Reset')),
            el('p', { class: 'hint' }, 'The DS wraps the 64×64 picture once right round the head — its top edge is the crown and its full width goes ear to ear the long way round — so a tile drawn for a flat face can look right flat and wrong here. Drag the sliders until the eyes and mouth sit on the head, then save: the nudge is written into the picture, so the ROM draws exactly what this preview shows.'));
        controls.append(el('div', { class: 'row wrap', style: 'gap:8px;align-items:center' },
            el('label', {}, 'Who ', whoSel),
            el('label', {}, 'As drawn on ', conSel),
            el('label', {}, 'Start from ', presetSel),
            el('button', { class: 'go', onclick: () => commit() }, '✔ Use this face'),
            el('button', { class: 'alt', onclick: () => commit() }, '↻ Draw again')),
            lookRow(t),
            el('div', { class: 'row wrap', style: 'gap:8px' },
                el('button', { class: 'alt', onclick: photo }, '📷 From a photo…'),
                t.textures === false ? '' : el('button', { class: 'alt', onclick: upload }, '⬆ Upload a face picture'),
                targets.length > 1 ? el('button', { class: 'alt', title: 'Pick a folder of photos at once: name each one after its wrestler, or let them fill the roster in order', onclick: () => bulkPhotos('face') }, '📷 Photos for the faces…') : '',
                targets.length > 1 ? el('button', { class: 'alt', title: 'Pick the whole art pack folder: portraits/ and face_skins/, one picture per wrestler named after them. Each character gets both pictures in one go', onclick: artPack }, '📦 Use an art pack folder…') : '',
                t.textures === false || !t.face() ? '' : el('button', { class: 'alt', onclick: () => { t.clearFace(); dirty = true; preview(); renderAll(); } }, '✕ Remove face picture'),
                el('button', { class: 'alt', title: 'Draw a face for every person in this game from their own look', onclick: () => {
                    let n = 0; const con2 = faceConsoleId();
                    targets.forEach(x => { const rec = NRFaces.portrait(x.data, x.art(), con2); if (x.textures === false) { if (x.sync) x.sync(x.data, rec.look, rec); } else x.setFace(rec); n++; });
                    dirty = true; notify('Faces drawn for ' + n + ' character(s) in this game, each from its own look.'); renderAll();
                } }, '★ Faces for everyone')),
            headRow,
            msg,
            el('p', { class: 'hint' }, opts.hint || 'One face tool for every 3D game: the controls draw a create-a-wrestler face in the console\'s technique, a photo is cut into one, and “Faces for everyone” gives every person their own. Everything is saved in the project. With more than one person, “Photos for the faces” and “Photos for the menus” take a whole folder at once: name each photo after its wrestler (hero.png) and the rest fill the roster in order. “Use an art pack folder” takes the whole pack in one pick - portraits/ (the menu pictures) and face_skins/ (the heads) - and gives each wrestler both.'));
        if (t.setShot) controls.append(
            el('div', { class: 'row wrap', style: 'gap:8px;align-items:center;margin-top:8px' },
                el('b', {}, '🎬 Menu picture'),
                el('button', { class: 'alt', onclick: menuPhoto }, '📷 A different photo…'),
                el('button', { class: 'alt', onclick: menuUpload }, '⬆ Upload a menu picture'),
                targets.length > 1 ? el('button', { class: 'alt', title: 'A folder of promo shots at once: name each one after its wrestler, or let them fill the roster in order', onclick: () => bulkPhotos('menu') }, '🎬 Photos for the menus…') : '',
                t.shot() ? el('button', { class: 'alt', onclick: () => { t.clearShot(); dirty = true; menuPreview(); note(); renderAll(); notify('Menu picture removed: the roster and select screen show the face skin again.'); } }, '✕ Use the face again') : ''),
            el('p', { class: 'hint' }, menuNote()));
        const previews = [cv];
        if (t.textures !== false) previews.push(el('div', { style: 'flex:0 0 auto;text-align:center' }, hcv, el('div', { class: 'hint', style: 'font-size:11px' }, 'on the head')));
        if (t.setShot) previews.push(el('div', { style: 'flex:0 0 auto;text-align:center' }, mcv, el('div', { class: 'hint', style: 'font-size:11px' }, 'menu')));
        box.append(el('div', { class: 'row wrap', style: 'align-items:flex-start;gap:14px' }, ...previews, controls));
    }

    build(); preview();
    const title = opts.title || '😀 Face tools';
    const panel = el('details', { class: 'gfxpanel' }, el('summary', {}, title), box);
    panel.open = title in FACE_OPEN ? FACE_OPEN[title] : !!opts.open;
    panel.addEventListener('toggle', () => { FACE_OPEN[title] = panel.open; });
    return panel;
}

/* the 3D level / world games: the hero and every person of P.level3d */
function faceStudioLevel(opts) {
    opts = opts || {};
    return faceStudio(Object.assign({
        targets: () => (typeof NRFaces === 'undefined' ? [] : NRFaces.levelTargets(P)),
        title: '😀 Face tools — the hero and every person in this world',
        hint: 'The face of the hero and of every person placed in the 3D level builder. A face picture is saved in the level and drawn on the head by the in-editor 3D game and the PC build; the console ROM keeps the level data and paints the picture\'s colours. The look controls draw the face in this project\'s console technique.'
    }, opts));
}

/* the shared cast games: the wrestling roster and the skater */
function faceStudioCast(game, opts) {
    opts = opts || {};
    const kits = () => (typeof NRFaces === 'undefined' || typeof NRKit === 'undefined' ? [] : NRFaces.castTargets(P, game, opts.targetOpts));
    return faceStudio(Object.assign({
        targets: kits,
        title: opts.title || '😀 Face tools — the cast in this game',
        hint: opts.hint
    }, opts));
}
