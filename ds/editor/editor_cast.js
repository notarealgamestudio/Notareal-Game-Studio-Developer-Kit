/* ------------------------------------------------------------------ shared cast: one set of characters for every game type
   P.cast = [{ name, sex, skin, hair, hairc, eyes, beard, top, pants, boots, height, build, faceWrap, games:{wrestling,skate} }].
   It is a create-a-character screen: body type, dimensions, colours, and a face picture from a .png or a photo.
   The wrestling engines (DS WRCF/FACE, N64) and the skater read it; other engines' people are sprites, edited in the Kit tab. */
const CAST_SKIN = ['#f2d2b6', '#e8b98c', '#d8a06b', '#c08650', '#a86b3c', '#8a512c', '#6d3d21', '#4e2a17'];
const CAST_HAIR = ['#1b1b1b', '#4a2c12', '#7a4a1e', '#c8963c', '#efe3b0', '#8a1f2a', '#2c4a8a', '#b04ac8'];
const CAST_TOP = ['#d94f4f', '#4f7fd9', '#4fd97f', '#d9c44f', '#a04fd9', '#4fd9d4', '#d94f9e', '#e8e8e8', '#2a2a2a', '#8a5a2a'];
const CAST_BOTTOM = ['#2b3a55', '#555', '#7a5a3a', '#3a6a4a', '#6a3a6a', '#8a8a8a', '#c8c8c8', '#2a2a2a', '#4a2a2a', '#3a3a7a'];
function castInit() {
    if (!P.cast || !P.cast.length) { const W = P.wrestle && P.wrestle.roster && P.wrestle.roster.length ? P.wrestle.roster : NRKit.WRESTLE_DEFAULT().roster; P.cast = W.map((w, i) => Object.assign({}, w, { games: { wrestling: true, skate: i === 0 } })); }
    return P.cast;
}
function castNum(o, k, l, mn, mx, st) {
    return el('label', {}, l + ' ', el('input', {
        type: 'number', min: mn, max: mx, step: st || 1, value: o[k] == null ? mn : o[k], style: 'width:62px',
        onchange: e => { o[k] = Math.max(mn, Math.min(mx, +e.target.value)); dirty = true; }
    }));
}
function castFaceThumb(c) {
    const cv = el('canvas', { width: 64, height: 64, style: 'width:64px;height:64px;image-rendering:pixelated;border:1px solid #444;border-radius:4px' });
    if (c.faceWrap && c.faceWrap.b64) {
        const bs = atob(c.faceWrap.b64), im = cv.getContext('2d').createImageData(64, 64);
        for (let q = 0; q < 4096; q++) {
            const v = bs.charCodeAt(q * 2) | (bs.charCodeAt(q * 2 + 1) << 8);
            im.data[q * 4] = (v & 31) << 3; im.data[q * 4 + 1] = ((v >> 5) & 31) << 3; im.data[q * 4 + 2] = ((v >> 10) & 31) << 3; im.data[q * 4 + 3] = 255;
        }
        cv.getContext('2d').putImageData(im, 0, 0);
    }
    return cv;
}
/* the body you are building, drawn from the same numbers the engine gets */
function castBodyThumb(c) {
    const cv = el('canvas', { width: 96, height: 128, style: 'width:96px;height:128px;image-rendering:pixelated;background:#20242c;border:1px solid #444;border-radius:4px' });
    const g = cv.getContext('2d');
    const h = Math.max(0.8, Math.min(1.3, +c.height || 1)), b = Math.max(0.7, Math.min(1.4, +c.build || 1));
    const top = Math.round(128 - 108 * (h - 0.8) / 0.5), bot = 122, ch = bot - top, w = Math.round(26 * b), cx = 48;
    const skin = CAST_SKIN[(c.skin | 0) % 8], hair = CAST_HAIR[(c.hairc | 0) % 8], shirt = CAST_TOP[(c.top | 0) % 10],
        legs = CAST_BOTTOM[(c.pants | 0) % 10], boot = CAST_TOP[(c.boots | 0) % 10];
    g.fillStyle = skin; g.fillRect(cx - 8, top, 16, 16);
    g.fillStyle = hair; g.fillRect(cx - 9, top - 2, 18, 6);
    g.fillStyle = shirt; g.fillRect(cx - w / 2, top + 18, w, Math.round(ch * 0.42));
    g.fillStyle = skin; g.fillRect(cx - w / 2 - 4, top + 18, 4, Math.round(ch * 0.36)); g.fillRect(cx + w / 2, top + 18, 4, Math.round(ch * 0.36));
    const legTop = top + 18 + Math.round(ch * 0.42), lw = Math.max(5, Math.round(w * 0.36));
    g.fillStyle = legs; g.fillRect(cx - w / 2 + 2, legTop, lw, bot - legTop - 6); g.fillRect(cx + 2, legTop, lw, bot - legTop - 6);
    g.fillStyle = boot; g.fillRect(cx - w / 2 + 2, bot - 6, lw + 2, 6); g.fillRect(cx + 2, bot - 6, lw + 2, 6);
    return cv;
}
/* a .png straight into the engine's 64x64 RGB555 face wrap: exactly the picture, no detector, no cropping */
async function castFacePng(i) {
    const f = await pickFile('image/png,image/*'); if (!f) return;
    try {
        const url = await fileToDataUrl(f);
        const im = await new Promise((res, rej) => { const k = new Image(); k.onload = () => res(k); k.onerror = rej; k.src = url; });
        const c = el('canvas', { width: 64, height: 64 }), g = c.getContext('2d');
        g.imageSmoothingEnabled = false; g.drawImage(im, 0, 0, 64, 64);
        const d = g.getImageData(0, 0, 64, 64), w = NRFacePNG.fromRGBA(d.data, 64, 64);
        P.cast[i].faceWrap = { b64: w.b64 };
        dirty = true; renderAll();
        notify('Face picture set: ' + f.name + ' is now the face wrap for ' + (P.cast[i].name || 'this character') + ' (64x64, ' + w.bytes + ' bytes of RGB555).');
    } catch (e) { notify('Could not read that picture: ' + e.message); }
}
function castPanel(box) {
    const C = castInit(), games = [['wrestling', '🤼 wrestling'], ['skate', '🛹 skater']];
    box.append(el('h2', {}, '🧍 Create a character'), el('p', { class: 'hint' }, 'Build a character once - body type, height and build, skin, hair style and colour, eyes, beard, clothes, boots - and put them in the games that draw people (wrestling on DS and N64, the skater, the fighters). A .png of your face becomes the face the engine paints on the head, like a face wrap in a wrestling game. Other engines draw their people as sprites; those are edited in the Kit tab.'));
    C.forEach((c, i) => {
        c.games = c.games || { wrestling: true, skate: false };
        const bodyShot = castBodyThumb(c);
        const preset = (label, h, b) => el('button', { class: 'mini alt', onclick: () => { c.height = h; c.build = b; dirty = true; renderAll(); } }, label);
        const slider = (label, k, mn, mx) => el('label', {}, label + ' ',
            el('input', { type: 'range', min: mn, max: mx, step: 0.01, value: c[k] == null ? 1 : c[k], style: 'width:110px', oninput: e => { c[k] = +e.target.value; dirty = true; } , onchange: () => renderAll() }),
            el('b', {}, String(c[k] == null ? 1 : c[k])));
        const inGame = games.map(([g, lab]) => el('label', {}, el('input', {
            type: 'checkbox', checked: c.games[g] !== false && (g !== 'skate' || c.games[g]),
            onchange: e => { c.games[g] = e.target.checked; dirty = true; }
        }), ' ' + lab));
        const header = el('div', { class: 'row wrap' },
            el('label', {}, 'Name ', el('input', { value: c.name, style: 'width:120px', maxlength: 15, onchange: e => { c.name = e.target.value; dirty = true; } })),
            el('label', {}, 'Body ', el('select', { onchange: e => { c.sex = +e.target.value; dirty = true; } },
                ...['Male', 'Female'].map((n, k) => { const o = el('option', { value: k }, n); if ((c.sex | 0) === k) o.selected = true; return o; }))),
            el('span', {}, 'In: '), ...inGame,
            el('button', { class: 'alt', onclick: () => { if (C.length > 1) { C.splice(i, 1); dirty = true; renderAll(); } } }, 'Remove'));
        const right = el('div', {},
            el('div', { class: 'hint' }, 'Body type'),
            el('div', { class: 'row wrap' }, preset('Slim', 1, 0.82), preset('Average', 1, 1), preset('Heavy', 0.98, 1.3), preset('Tall', 1.2, 0.95), preset('Short', 0.85, 1.05)),
            el('div', { class: 'row wrap' }, slider('Height', 'height', 0.8, 1.3), slider('Build', 'build', 0.7, 1.4)),
            el('div', { class: 'row wrap' }, castFaceThumb(c),
                el('button', { class: 'alt', onclick: () => castFacePng(i) }, '🖼 Face from a .png'),
                el('button', { class: 'alt', onclick: () => faceWrapMaker(i) }, '📷 Face wrap from a photo'),
                c.faceWrap ? el('button', { class: 'alt', onclick: () => { delete c.faceWrap; dirty = true; renderAll(); } }, 'Remove face')
                    : el('span', { class: 'hint' }, 'No face picture: the engine draws a generated face.')));
        const looks = el('div', { class: 'row wrap' },
            castNum(c, 'skin', 'Skin 0-7', 0, 7), castNum(c, 'hair', 'Hair style 0-7', 0, 7), castNum(c, 'hairc', 'Hair colour 0-7', 0, 7),
            castNum(c, 'eyes', 'Eyes 0-3', 0, 3), castNum(c, 'beard', 'Beard 0-3', 0, 3),
            castNum(c, 'top', 'Top 0-9', 0, 9), castNum(c, 'pants', 'Pants 0-9', 0, 9), castNum(c, 'boots', 'Boots 0-9', 0, 9));
        const card = el('div', { class: 'gfxpanel' });
        card.append(header);
        card.append(el('div', { class: 'row wrap' }, bodyShot, right));
        card.append(looks);
        box.append(card);
    });
    const add = C.length < 12 ? el('button', { class: 'alt', onclick: () => { C.push(NRKit.CAST_NEW(C.length)); dirty = true; renderAll(); } }, '+ Add character') : '';
    box.append(el('div', { class: 'row' }, add, el('button', { onclick: () => { tab = 'chars'; faceWrapMaker && faceWrapMaker(); } }, '📷 Face from a photo…')));
    box.append(el('p', { class: 'hint' }, 'Game-specific things (a wrestler\'s finisher, stats and theme) are set in that game\'s tab. Characters are saved with the project. The 2D platformer hero (sprite based) is further down this page.'), el('hr'));
}
