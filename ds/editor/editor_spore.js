/* Evolution stages II-V: a DS-style editor with a 3D top screen and a touch-screen world map /
   conversation panel. Stage, map, people, dialogue and rewards are project data (P.spore);
   nothing here needs code to make a different campaign. */

const SPORE_MODELS = new Map();
let SPORE_RAF = 0, SPORE_HITS = [], SPORE_UI = { node: '', npc: '', option: '' };
let SPORE_R = null;

/* A cleared Stage I cell walks into CREATURE: NRSpore.carryFromProject applies its name, palette colour and
   a body plan from its parts, and only when the cell's build has changed since the last carry. */
function sporeProject() { P.spore = NRSpore.project(P.spore); NRSpore.carryFromProject(P); return P.spore; }
function sporeCfg() { const S = sporeProject(); return S.stages[S.stage] || S.stages.creature; }
function sporeHex(h) { return /^#[0-9a-f]{6}$/i.test(h || '') ? h : '#8fd878'; }
function sporeRgb(h) { return NR3D.hex(sporeHex(h)); }
function sporeNode(cfg, id) { return (cfg.nodes || []).find(n => n.id === id) || cfg.nodes[0]; }
function sporeNpc(cfg, id) { return (cfg.npcs || []).find(p => p.id === id) || null; }
function sporeNpcAt(cfg, sim) { return sim && sim.npcAt ? sim.npcAt() : null; }
function sporeStageNum(id) { const d = NRSpore.stageDef(id); return d ? d.number : 2; }

/* A custom model from the 3D sprite builder is used when selected; otherwise a stage body is
   coloured from the NPC's own palette. The model cache is cleared whenever the preview restarts. */
function sporeModelFor(cfg, look) {
    const body = look.body || cfg.playerBody || 'quadruped', name = look.name || 'Creature', colour = sporeHex(look.color);
    const key = [body, name, colour, look.model || ''].join('|');
    if (SPORE_MODELS.has(key)) return SPORE_MODELS.get(key);
    let m = null;
    if (look.model && P.sprite3d && Array.isArray(P.sprite3d.models)) {
        const found = P.sprite3d.models.find(x => x.id === look.model);
        if (found) m = NRSprite3D.clone(found);
    }
    if (!m) {
        m = NRSprite3D.defaultModel(body, name);
        const c = sporeRgb(colour);
        for (const b of m.blocks) {
            if (!/eye|nose|tooth|beak/i.test(String(b.name || ''))) {
                const k = /leg|arm|tail|wing|shin|paw|thigh|forearm/i.test(String(b.name || '')) ? .78 : 1;
                b.color = [Math.round(c[0] * k), Math.round(c[1] * k), Math.round(c[2] * k)];
            }
        }
    }
    SPORE_MODELS.set(key, m);
    return m;
}
function sporePlayerModel(cfg) { return sporeModelFor(cfg, { body: cfg.playerBody, name: cfg.playerName || 'You', color: cfg.playerColor, model: cfg.playerModel }); }
function sporeNpcModel(cfg, npc) { return sporeModelFor(cfg, { body: npc.body, name: npc.species || npc.name, color: npc.color }); }

function sporeTop(ctx, cfg, sim) {
    const theme = NRSpore.THEMES[cfg.theme] || NRSpore.THEMES.forest;
    if (!SPORE_R) SPORE_R = NR3D.create(256, 192);
    const R = SPORE_R;
    R.fx = false; R.smooth = true;
    const talking = sim.s.mode === 'talk';
    const camera = talking
        ? { x: 0, y: 1.38, z: -2.35, yaw: 0, pitch: -.03, fov: 1.12 }
        : { x: 0, y: 1.72, z: -3.55, yaw: 0, pitch: -.07, fov: 1.08 };
    R.begin(camera, { top: theme.sky[0], bottom: theme.sky[1], fog: theme.fog, fogNear: 18, fogFar: 70, ambient: .55 });
    if (!talking) {
        R.quad([-16, 0, -7], [16, 0, -7], [16, 0, 18], [-16, 0, 18], theme.ground);
        R.quad([-2.1, .01, -5], [2.1, .01, -5], [2.1, .01, 16], [-2.1, .01, 16], theme.ground2);
        sporeProps(R, cfg, sim, theme);
    } else {
        R.quad([-9, 0, -4], [9, 0, -4], [9, 0, 8], [-9, 0, 8], theme.ground);
        R.quad([-2.2, .01, -3], [2.2, .01, -3], [2.2, .01, 6], [-2.2, .01, 6], theme.ground2);
        sporeProps(R, cfg, sim, theme, .45);
    }
    if (talking) {
        const npc = sim.talkNpc || sporeNpc(cfg, sim.s.talk && sim.s.talk.npc);
        if (npc) {
            R.prism(0, 0, 0, .72, .10, 12, theme.accent);
            const a = NRSprite3D.actor(sporeNpcModel(cfg, npc), { x: 0, y: .10, z: 0, yaw: Math.PI, t: sim.s.t / 60 });
            NRSprite3D.draw(R, a, { motion: 'idle' });
        }
    } else {
        const player = sporePlayerModel(cfg);
        const a = NRSprite3D.actor(player, { x: 0, y: 0, z: 1.05, yaw: Math.PI, t: sim.s.t / 60 });
        NRSprite3D.draw(R, a, { motion: 'idle' });
        const npc = sporeNpcAt(cfg, sim);
        if (npc) {
            const b = NRSprite3D.actor(sporeNpcModel(cfg, npc), { x: 1.75, y: 0, z: 2.25, yaw: Math.PI + .22, t: sim.s.t / 60 + 1.2 });
            NRSprite3D.draw(R, b, { motion: 'idle' });
        }
    }
    R.end(ctx);
    const g = ctx, n = sporeNode(cfg, sim.s.node);
    g.save();
    g.fillStyle = 'rgba(3,10,18,.58)'; g.fillRect(0, 0, 256, 18);
    g.font = 'bold 7px monospace'; g.textAlign = 'left'; g.fillStyle = '#e9fff2';
    g.fillText('TOP · ' + NRSpore.stageDef(cfg.stage).name + ' · ' + n.name.toUpperCase(), 6, 11);
    g.textAlign = 'right'; g.fillStyle = '#ffe08a';
    g.fillText(String(sim.s.allies) + '/' + cfg.goal + ' ' + String(NRSpore.goalName(cfg.stage)).toUpperCase(), 250, 11);
    if (talking) {
        const npc = sporeNpc(cfg, sim.s.talk && sim.s.talk.npc);
        if (npc) {
            const rel = sim.s.relations[npc.id] || { trust: npc.trust };
            g.fillStyle = 'rgba(3,10,18,.65)'; g.fillRect(0, 158, 256, 34);
            g.textAlign = 'left'; g.fillStyle = npc.color || '#8fd878'; g.font = 'bold 9px monospace'; g.fillText(npc.name, 7, 170);
            g.fillStyle = '#cfe9db'; g.font = '7px monospace'; g.fillText(npc.species + ' · ' + (rel.ally ? 'ALLY' : 'TRUST ' + rel.trust + '%'), 7, 181);
            g.fillStyle = '#ffe08a'; g.fillRect(184, 171, 65, 4); g.fillStyle = '#7fe08a'; g.fillRect(184, 171, 65 * Math.max(0, Math.min(100, rel.trust)) / 100, 4);
        }
    } else if (sim.s.message) {
        g.fillStyle = 'rgba(3,10,18,.52)'; g.fillRect(0, 174, 256, 18);
        g.fillStyle = '#d9f8e6'; g.font = '7px monospace'; g.textAlign = 'left'; g.fillText(sim.s.message.slice(0, 48), 6, 186);
    }
    g.restore();
}

function sporeProps(R, cfg, sim, theme, scale) {
    scale = scale || 1;
    const n = sporeNode(cfg, sim.s.node);
    let seed = (cfg.seed || 7) ^ (n.id.split('').reduce((a, c) => (a * 31 + c.charCodeAt(0)) >>> 0, 7));
    const rnd = () => { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; };
    const count = cfg.theme === 'space' ? 6 : 7;
    for (let i = 0; i < count; i++) {
        const x = (-6 + rnd() * 12) * scale, z = (3.2 + i * 1.55 + rnd() * .8) * (scale === 1 ? 1 : .5), s = (.65 + rnd() * .7) * scale;
        if (cfg.theme === 'forest') {
            R.box(x, 0, z, .16 * s, 1.25 * s, .16 * s, [78, 52, 32]);
            R.sphere(x, 1.30 * s, z, .72 * s, [48, 126, 66], 4, 7, .62 * s);
            R.sphere(x + .22 * s, 1.55 * s, z, .48 * s, [72, 154, 78], 3, 6, .35 * s);
        } else if (cfg.theme === 'savanna') {
            R.box(x, 0, z, .20 * s, 1.45 * s, .20 * s, [112, 76, 42]);
            R.quad([x - 1.0 * s, 1.35 * s, z], [x + 1.0 * s, 1.35 * s, z], [x + .8 * s, 1.55 * s, z + .7 * s], [x - .8 * s, 1.55 * s, z + .7 * s], [116, 144, 58]);
            R.sphere(x - .45 * s, 1.54 * s, z, .70 * s, [132, 158, 64], 3, 6, .35 * s);
        } else if (cfg.theme === 'city') {
            const h = 1.2 + rnd() * 3.2;
            R.box(x, 0, z, .9 * s, h * s, .9 * s, [104, 112, 128]);
            R.box(x, h * s * .48, z + .46, .5 * s, .22 * s, .03, [232, 208, 110]);
            R.box(x, h * s * .74, z + .46, .34 * s, .16 * s, .03, [232, 208, 110]);
        } else {
            const y = 1.2 + rnd() * 2.4;
            R.sphere(x, y, z + 3, .16 + rnd() * .34, [190, 220, 245], 2, 4);
        }
    }
    if (cfg.theme === 'space') {
        R.sphere(-5, 3.2, 15, 2.2, [90, 120, 190], 7, 10, 2.0);
        R.sphere(5.2, 5.2, 22, 2.8, [170, 100, 150], 7, 10, 2.5);
        R.quad([-2.0, 0, -2], [2.4, 0, -2], [2.4, 0, 4], [-2.0, 0, 4], [46, 44, 68]);
    }
}

function sporeWrap(g, text, x, y, w, lh, max) {
    const words = String(text || '').split(/\s+/), lines = []; let line = '';
    for (const word of words) {
        if ((line + ' ' + word).trim().length > w) { if (line) lines.push(line); line = word; }
        else line = (line + ' ' + word).trim();
        if (lines.length >= max - 1) break;
    }
    if (line) lines.push(line);
    lines.slice(0, max).forEach((ln, i) => g.fillText(ln, x, y + i * lh));
    return lines.length;
}

function sporeBottom(ctx, cfg, sim) {
    const g = ctx; SPORE_HITS = []; g.clearRect(0, 0, 256, 192);
    const theme = NRSpore.THEMES[cfg.theme] || NRSpore.THEMES.forest;
    g.fillStyle = '#07131f'; g.fillRect(0, 0, 256, 192);
    g.fillStyle = 'rgba(60,130,120,.12)'; for (let y = 0; y < 192; y += 6) g.fillRect(0, y, 256, 1);
    g.fillStyle = 'rgba(3,10,18,.78)'; g.fillRect(0, 0, 256, 20);
    g.font = 'bold 8px monospace'; g.textAlign = 'left'; g.fillStyle = '#bff5d2';
    g.fillText('TOUCH · ' + NRSpore.stageDef(cfg.stage).name + ' STAGE', 6, 12);
    g.textAlign = 'right'; g.fillStyle = '#ffe08a';
    g.fillText(String(sim.s.allies) + '/' + cfg.goal + ' ' + String(NRSpore.goalName(cfg.stage)).toUpperCase(), 250, 12);
    if (sim.s.status === 'clear') { sporeClearScreen(g, cfg, sim); return; }
    if (sim.s.mode === 'talk' && sim.s.talk) { sporeTalkScreen(g, cfg, sim); return; }
    sporeMapScreen(g, cfg, sim, theme);
}

function sporeMapScreen(g, cfg, sim, theme) {
    const pos = n => [8 + n.x / 100 * 240, 30 + n.y / 100 * 120];
    const current = sporeNode(cfg, sim.s.node), cur = pos(current);
    for (const n of cfg.nodes) {
        const p = pos(n);
        for (const id of n.links || []) {
            const q = sporeNode(cfg, id); if (!q) continue;
            const pp = pos(q), on = n.id === sim.s.node && q.id !== n.id;
            g.strokeStyle = on ? 'rgba(255,224,138,.65)' : 'rgba(100,190,170,.22)'; g.lineWidth = on ? 1.5 : 1;
            g.beginPath(); g.moveTo(p[0], p[1]); g.lineTo(pp[0], pp[1]); g.stroke();
        }
    }
    for (const n of cfg.nodes) {
        const p = pos(n), here = n.id === sim.s.node, locked = n.locked && !sim.s.unlocked[n.id], seen = sim.s.visited[n.id];
        g.fillStyle = here ? 'rgba(255,224,138,.24)' : 'rgba(7,19,31,.88)';
        g.beginPath(); g.arc(p[0], p[1], here ? 10 : 8, 0, 7); g.fill();
        g.strokeStyle = here ? '#ffe08a' : locked ? '#726a78' : seen ? '#82d8b4' : '#5f8f8c';
        g.lineWidth = here ? 2 : 1.2; g.stroke();
        g.fillStyle = locked ? '#5d5666' : here ? '#ffe08a' : seen ? '#bff5d2' : '#8fb9b4';
        g.beginPath(); g.arc(p[0], p[1], 2.8, 0, 7); g.fill();
        if (locked) { g.fillStyle = '#c0a8b8'; g.font = '7px monospace'; g.textAlign = 'center'; g.fillText('×', p[0], p[1] + 2); }
        g.font = '6px monospace'; g.textAlign = 'left'; g.fillStyle = here ? '#fff4c8' : locked ? '#7c7080' : '#a9d6c8';
        g.fillText(n.name.slice(0, 14), p[0] + 10, p[1] + 2);
        const npc = (cfg.npcs || []).find(x => x.node === n.id);
        if (npc) {
            g.fillStyle = sporeHex(npc.color); g.fillRect(p[0] - 11, p[1] - 10, 4, 4);
            if (sim.s.relations[npc.id] && sim.s.relations[npc.id].ally) { g.fillStyle = '#7fe08a'; g.fillRect(p[0] - 12, p[1] - 11, 6, 6); }
        }
        if (here) {
            g.strokeStyle = 'rgba(255,224,138,.42)'; g.beginPath(); g.arc(p[0], p[1], 14, 0, 7); g.stroke();
        }
        SPORE_HITS.push({ x: p[0] - 13, y: p[1] - 13, w: 26, h: 26, act: () => { const r = sim.travel(n.id); SPORE_FLASH = r.why || ''; } });
    }
    /* nodes are labelled in place; keep the footer for what the stylus can do now */
    g.fillStyle = 'rgba(3,10,18,.84)'; g.fillRect(0, 156, 256, 36);
    g.font = '7px monospace'; g.textAlign = 'left'; g.fillStyle = '#cfe9db';
    g.fillText(sim.s.message ? sim.s.message.slice(0, 50) : 'Tap a connected place to travel.', 6, 168);
    g.fillStyle = '#78a99f'; g.font = '6px monospace'; g.fillText('CURRENT: ' + current.name, 6, 180);
    const npc = sporeNpcAt(cfg, sim);
    if (npc) {
        const bx = 158, by = 156, bw = 92, bh = 27;
        g.fillStyle = '#1b4a43'; g.fillRect(bx, by, bw, bh); g.strokeStyle = '#ffe08a'; g.strokeRect(bx + .5, by + .5, bw - 1, bh - 1);
        g.fillStyle = '#ffe08a'; g.font = 'bold 7px monospace'; g.textAlign = 'center'; g.fillText('TALK', bx + bw / 2, by + 11);
        g.fillStyle = '#bff5d2'; g.font = '6px monospace'; g.fillText(npc.name.slice(0, 15), bx + bw / 2, by + 21);
        SPORE_HITS.push({ x: bx, y: by, w: bw, h: bh, act: () => { const r = sim.talk(); if (!r.ok) SPORE_FLASH = r.why; } });
    }
    g.textAlign = 'left';
}

function sporeTalkScreen(g, cfg, sim) {
    const npc = sporeNpc(cfg, sim.s.talk.npc); if (!npc) return;
    const rel = sim.s.relations[npc.id] || { trust: npc.trust, ally: false };
    g.fillStyle = 'rgba(4,14,22,.78)'; g.fillRect(0, 20, 256, 108);
    g.strokeStyle = sporeHex(npc.color); g.lineWidth = 1; g.strokeRect(4.5, 24.5, 247, 99);
    g.textAlign = 'left'; g.font = 'bold 9px monospace'; g.fillStyle = sporeHex(npc.color);
    g.fillText(npc.name, 9, 36); g.font = '7px monospace'; g.fillStyle = '#a9d6c8'; g.fillText(npc.species, 9, 46);
    g.textAlign = 'right'; g.fillStyle = rel.ally ? '#7fe08a' : '#ffe08a';
    g.fillText(rel.ally ? 'ALLY' : 'TRUST ' + rel.trust + '%', 246, 36);
    g.fillStyle = '#25384a'; g.fillRect(176, 42, 70, 3); g.fillStyle = rel.ally ? '#7fe08a' : '#ffe08a';
    g.fillRect(176, 42, 70 * Math.max(0, Math.min(100, rel.trust)) / 100, 3);
    g.font = '7px monospace'; g.fillStyle = '#e8fff2'; g.textAlign = 'left';
    sporeWrap(g, sim.s.talk.text, 9, 58, 50, 9, 4);
    const opts = npc.options || [];
    const startY = 78, row = 16;
    g.font = '7px monospace';
    opts.slice(0, 6).forEach((o, i) => {
        const y = startY + i * row, on = sim.s.talk.option === o.id;
        g.fillStyle = on ? 'rgba(62,130,112,.55)' : (i % 2 ? 'rgba(18,46,52,.72)' : 'rgba(24,58,62,.72)');
        g.fillRect(5, y - 9, 246, row - 2);
        g.fillStyle = o.tone === 'hostile' ? '#ff8c8c' : o.ally ? '#ffe08a' : '#cfe9db';
        g.textAlign = 'left'; g.fillText((i + 1) + '. ' + o.label.slice(0, 30), 9, y + 1);
        g.textAlign = 'right'; g.fillStyle = o.trust >= 0 ? '#7fe08a' : '#ff8c8c';
        g.fillText((o.trust >= 0 ? '+' : '') + o.trust, 244, y + 1);
        SPORE_HITS.push({ x: 5, y: y - 9, w: 246, h: row - 2, act: () => { sim.choose(o.id); SPORE_FLASH = ''; } });
    });
    g.fillStyle = '#78a99f'; g.font = '6px monospace'; g.textAlign = 'left';
    g.fillText(sim.s.status === 'clear' ? 'STAGE CLEAR · choose a new road.' : 'Tap a reply to change trust. Build ' + npc.allyAt + '% for an ally.', 7, 167);
    g.fillStyle = '#1b4a43'; g.fillRect(190, 171, 60, 15); g.strokeStyle = '#ffe08a'; g.strokeRect(190.5, 171.5, 59, 14);
    g.fillStyle = '#ffe08a'; g.font = '7px monospace'; g.textAlign = 'center'; g.fillText('LEAVE', 220, 181);
    SPORE_HITS.push({ x: 190, y: 171, w: 60, h: 15, act: () => { sim.leave(); } });
    if (sim.s.status === 'clear') {
        g.fillStyle = 'rgba(3,10,18,.86)'; g.fillRect(0, 136, 180, 20);
        g.fillStyle = '#7fe08a'; g.font = 'bold 8px monospace'; g.textAlign = 'left'; g.fillText('STAGE CLEAR — ADVANCE WHEN READY', 7, 149);
    }
}

function sporeClearScreen(g, cfg, sim) {
    const def = NRSpore.stageDef(cfg.stage), next = NRSpore.nextStage(cfg.stage);
    g.fillStyle = 'rgba(3,10,18,.9)'; g.fillRect(0, 20, 256, 172);
    g.textAlign = 'center'; g.fillStyle = '#ffe08a'; g.font = 'bold 13px monospace';
    g.fillText('STAGE CLEAR', 128, 58);
    g.fillStyle = '#bff5d2'; g.font = '8px monospace';
    g.fillText(def.name + ' · ' + sim.s.allies + '/' + cfg.goal + ' ' + NRSpore.goalName(cfg.stage, cfg.goal), 128, 76);
    g.fillStyle = '#a9d6c8'; g.font = '7px monospace';
    g.fillText(next ? 'The next stage is waiting.' : 'The Evolution campaign is complete.', 128, 94);
    const bx = 46, by = 118, bw = 164, bh = 28;
    g.fillStyle = '#1b4a43'; g.fillRect(bx, by, bw, bh); g.strokeStyle = '#ffe08a'; g.strokeRect(bx + .5, by + .5, bw - 1, bh - 1);
    g.fillStyle = '#ffe08a'; g.font = 'bold 9px monospace';
    g.fillText(next ? 'ADVANCE TO ' + NRSpore.stageDef(next).name : 'CAMPAIGN COMPLETE', 128, by + 18);
    SPORE_HITS.push({ x: bx, y: by, w: bw, h: bh, act: () => { if (next) sporeAdvance(cfg); } });
}

function sporeAdvance(cfg) {
    const S = sporeProject(), nxt = NRSpore.nextStage(cfg.stage);
    if (!nxt) return notify('The Evolution campaign is complete.');
    S.stage = nxt; dirty = true;
    SPORE_UI = { node: '', npc: '', option: '' };
    notify('Stage ' + NRSpore.stageDef(nxt).number + ': ' + NRSpore.stageDef(nxt).name + '.');
    renderAll();
}

function evolutionTab(main) {
    if (!P) return;
    const S = sporeProject(), cfg = S.stages[S.stage] || S.stages.creature;
    if (!cfg.nodes.some(n => n.id === SPORE_UI.node)) SPORE_UI.node = cfg.start;
    if (!cfg.npcs.some(p => p.id === SPORE_UI.npc)) SPORE_UI.npc = (cfg.npcs[0] || {}).id || '';
    SPORE_MODELS.clear();
    const box = el('div', { class: 'pane' }), panel = el('div', { class: 'side' });
    const topCv = el('canvas', { width: 256, height: 192, style: 'width:100%;max-width:512px;display:block;image-rendering:pixelated;background:#041018;border-radius:5px' });
    const botCv = el('canvas', { width: 256, height: 192, style: 'width:100%;max-width:512px;display:block;image-rendering:pixelated;background:#07131f;border-radius:5px;margin-top:4px;cursor:pointer' });
    const topCtx = topCv.getContext('2d'), botCtx = botCv.getContext('2d');
    let sim = null;
    const start = () => { SPORE_MODELS.clear(); sim = NRSpore.create(cfg, { seed: cfg.seed }); SPORE_UI.node = sim.s.node; SPORE_UI.npc = (sim.npcAt() || {}).id || ''; };
    const redraw = () => { if (!sim) return; sporeTop(topCtx, cfg, sim); sporeBottom(botCtx, cfg, sim); };
    const restart = () => { start(); redraw(); };
    const advance = () => {
        const r = sim.advance(); if (!r.ok) return notify(r.why);
        sporeAdvance(cfg);
    };
    const bottomPoint = e => { const r = botCv.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * 256, (e.clientY - r.top) / r.height * 192]; };
    botCv.addEventListener('pointerdown', e => {
        e.preventDefault();
        const [x, y] = bottomPoint(e);
        for (const h of SPORE_HITS) if (x >= h.x && x <= h.x + h.w && y >= h.y && y <= h.y + h.h) { h.act(); redraw(); return; }
    });
    /* The editor panel. Every field is project data: there is no hidden stage script to edit. */
    const stageBtns = el('div', { class: 'row wrap' }, ...NRSpore.STAGES.map(st => el('button', {
        class: 'mini ' + (S.stage === st.id ? 'go' : 'alt'),
        onclick: () => { S.stage = st.id; dirty = true; SPORE_UI = { node: '', npc: '', option: '' }; renderAll(); }
    }, st.number + '. ' + st.name)));
    const valid = NRSpore.validate(cfg);
    const stat = el('p', { class: 'hint' }, valid.ok ? `${cfg.nodes.length} places · ${cfg.npcs.length} conversations · ${cfg.goal} ${NRSpore.goalName(cfg.stage, cfg.goal)} to clear · every road is two-way.` : '⚠ ' + valid.problems.join(' '));
    /* Text lengths and counts are what the DS data format holds, so the warning appears while editing, not at build time. */
    const dsLim = NRSpore.dsProblems(S);
    const dsNote = el('p', { class: 'hint' }, dsLim.length ? '⚠ DS build: ' + dsLim.slice(0, 2).join(' ') : 'DS build: all four stages fit (' + NRSpore.LIMITS.places + ' places, ' + NRSpore.LIMITS.contacts + ' conversations, ' + NRSpore.LIMITS.options + ' replies each, ' + NRSpore.LIMITS.greeting + '-character greetings and replies).');
    const carried = S.stages.creature.carried;
    const carryNote = el('p', { class: 'hint' }, carried
        ? '🧬 From your cleared cell: ' + carried.name + ' · ' + carried.body + ' · ' + carried.color
        : P.cell && P.cell.cleared ? 'Stage I is clear: your cell will lead Stage II.' : 'Clear Stage I in the Life tab to carry its name, colour and shape into CREATURE.');
    const stageSettings = el('div', { class: 'gfxpanel' }, el('b', {}, 'Stage settings'),
        el('div', { class: 'row wrap' },
            el('label', {}, 'Name ', el('input', { value: cfg.name, maxlength: 31, onchange: e => { cfg.name = e.target.value.slice(0, 31); dirty = true; } })),
            el('label', {}, 'Goal ', el('input', { type: 'number', min: 1, max: 8, value: cfg.goal, style: 'width:56px', onchange: e => { cfg.goal = Math.max(1, Math.min(8, +e.target.value || 1)); dirty = true; renderAll(); } })),
            el('label', {}, 'Seed ', el('input', { type: 'number', min: 1, max: 9999, value: cfg.seed, style: 'width:64px', onchange: e => { cfg.seed = Math.max(1, Math.min(9999, +e.target.value || 1)); dirty = true; restart(); } }))),
        el('div', { class: 'row wrap' },
            el('label', {}, 'Theme ', el('select', { onchange: e => { cfg.theme = e.target.value; dirty = true; redraw(); drawNpcEditor(); } }, ...NRSpore.THEME_IDS.map(id => { const o = el('option', { value: id }, NRSpore.THEMES[id].name); if (id === cfg.theme) o.selected = true; return o; }))),
            el('label', {}, 'Player body ', el('select', { onchange: e => { cfg.playerBody = e.target.value; dirty = true; redraw(); } }, ...NRSpore.BODIES.map(id => { const o = el('option', { value: id }, id); if (id === cfg.playerBody) o.selected = true; return o; }))),
            el('label', {}, 'Player colour ', el('input', { type: 'color', value: cfg.playerColor, onchange: e => { cfg.playerColor = e.target.value; dirty = true; SPORE_MODELS.clear(); redraw(); } }))),
        el('div', { class: 'row wrap' },
            el('label', {}, 'Player look ', el('select', { onchange: e => { cfg.playerModel = e.target.value; dirty = true; SPORE_MODELS.clear(); redraw(); } },
                el('option', { value: '' }, 'Default ' + cfg.playerBody),
                ...((P.sprite3d && P.sprite3d.models) || []).map(m => { const o = el('option', { value: m.id }, '3D sprite: ' + m.name); if (m.id === cfg.playerModel) o.selected = true; return o; })))),
        el('label', {}, 'Start ', el('select', { onchange: e => { cfg.start = e.target.value; dirty = true; restart(); } }, ...cfg.nodes.map(n => { const o = el('option', { value: n.id }, n.name); if (n.id === cfg.start) o.selected = true; return o; }))));

    const nodeSel = el('select', { onchange: e => { SPORE_UI.node = e.target.value; SPORE_UI.npc = ''; renderAll(); } }, ...cfg.nodes.map(n => { const o = el('option', { value: n.id }, n.name); if (n.id === (SPORE_UI.node || cfg.start)) o.selected = true; return o; }));
    const nodeBody = el('div');
    function drawNodeEditor() {
        const n = sporeNode(cfg, SPORE_UI.node || cfg.start); if (!n) return;
        const links = el('div', { class: 'row wrap' }, el('small', {}, 'Roads:'), ...cfg.nodes.filter(q => q.id !== n.id).map(q => {
            const cb = el('input', { type: 'checkbox' }); cb.checked = (n.links || []).includes(q.id);
            cb.onchange = () => {
                if (cb.checked) { if (!n.links.includes(q.id)) n.links.push(q.id); if (!q.links.includes(n.id)) q.links.push(n.id); }
                else { n.links = n.links.filter(x => x !== q.id); q.links = q.links.filter(x => x !== n.id); }
                dirty = true; restart(); drawNodeEditor();
            };
            return el('label', { title: q.name }, cb, ' ' + q.name.slice(0, 11));
        }));
        nodeBody.replaceChildren(
            el('div', { class: 'row wrap' }, el('label', {}, 'Place ', nodeSel), el('button', { class: 'alt', onclick: () => {
                const id = 'place_' + Date.now().toString(36); cfg.nodes.push({ id, name: 'New place', x: 50, y: 50, kind: NRSpore.kinds(cfg.stage)[0].id, links: [], locked: false, desc: '' }); SPORE_UI.node = id; dirty = true; renderAll();
            } }, '＋ Place'), el('button', { class: 'alt', onclick: () => {
                if (cfg.nodes.length <= 2) return notify('A map needs at least two places.');
                if (!confirm('Remove ' + n.name + ' and its roads?')) return;
                cfg.nodes = cfg.nodes.filter(q => q.id !== n.id);
                for (const q of cfg.nodes) q.links = (q.links || []).filter(id => id !== n.id);
                for (const p of cfg.npcs) if (p.node === n.id) p.node = cfg.nodes[0].id;
                if (cfg.start === n.id) cfg.start = cfg.nodes[0].id;
                SPORE_UI.node = cfg.nodes[0].id; dirty = true; renderAll();
            } }, '✕ Place')),
            el('div', { class: 'row wrap' },
                el('label', {}, 'Name ', el('input', { value: n.name, maxlength: 24, onchange: e => { n.name = e.target.value.slice(0, 24); dirty = true; redraw(); } })),
                el('label', {}, 'Kind ', el('select', { onchange: e => { n.kind = e.target.value; dirty = true; redraw(); } }, ...NRSpore.kinds(cfg.stage).map(k => { const o = el('option', { value: k.id }, k.name); if (k.id === n.kind) o.selected = true; return o; }))),
                el('label', {}, 'X ', el('input', { type: 'number', min: 8, max: 92, value: n.x, style: 'width:56px', onchange: e => { n.x = Math.max(8, Math.min(92, +e.target.value || 50)); dirty = true; redraw(); } })),
                el('label', {}, 'Y ', el('input', { type: 'number', min: 12, max: 88, value: n.y, style: 'width:56px', onchange: e => { n.y = Math.max(12, Math.min(88, +e.target.value || 50)); dirty = true; redraw(); } }))),
            el('label', {}, 'Description ', el('textarea', { rows: 2, onchange: e => { n.desc = e.target.value.slice(0, 140); dirty = true; } }, n.desc || '')),
            el('label', {}, el('input', { type: 'checkbox', ...(n.locked ? { checked: '' } : {}), onchange: e => { n.locked = e.target.checked; dirty = true; redraw(); } }), ' Locked until someone opens the road'),
            links);
    }
    drawNodeEditor();

    const npcSel = el('select', { onchange: e => { SPORE_UI.npc = e.target.value; renderAll(); } }, ...cfg.npcs.map(p => { const o = el('option', { value: p.id }, p.name); if (p.id === SPORE_UI.npc) o.selected = true; return o; }));
    const npcBody = el('div');
    function drawNpcEditor() {
        const p = sporeNpc(cfg, SPORE_UI.npc); if (!p) return;
        const nodeList = el('select', { onchange: e => { p.node = e.target.value; dirty = true; restart(); drawNpcEditor(); } }, ...cfg.nodes.map(n => { const o = el('option', { value: n.id }, n.name); if (n.id === p.node) o.selected = true; return o; }));
        const options = el('div');
        (p.options || []).forEach((o, i) => {
            const label = el('input', { value: o.label, maxlength: 28, onchange: e => { o.label = e.target.value.slice(0, 28); dirty = true; redraw(); } });
            const trust = el('input', { type: 'number', min: -50, max: 50, value: o.trust, style: 'width:48px', onchange: e => { o.trust = Math.max(-50, Math.min(50, +e.target.value || 0)); dirty = true; restart(); } });
            const ally = el('input', { type: 'checkbox' }); ally.checked = !!o.ally; ally.onchange = () => { o.ally = ally.checked; dirty = true; restart(); };
            const unlock = el('select', { onchange: e => { o.unlock = e.target.value; dirty = true; redraw(); } }, el('option', { value: '' }, 'No new road'), ...cfg.nodes.map(n => { const x = el('option', { value: n.id }, n.name); if (n.id === o.unlock) x.selected = true; return x; }));
            const response = el('input', { value: o.response, maxlength: 140, style: 'width:100%', onchange: e => { o.response = e.target.value.slice(0, 140); dirty = true; redraw(); } });
            options.append(el('div', { class: 'rule' },
                el('div', { class: 'row wrap' }, label, trust, el('label', { title: 'This option can recruit them once trust reaches their ally threshold' }, ally, ' ally'), el('label', {}, 'unlocks ', unlock),
                    el('button', { class: 'mini alt', onclick: () => { p.options.splice(i, 1); dirty = true; renderAll(); } }, '✕')),
                el('div', { class: 'row' }, el('small', {}, 'Reply '), response)));
        });
        const addOpt = el('button', { class: 'mini alt', onclick: () => {
            const t = NRSpore.optionTemplates(cfg.stage)[0]; t.id = 'option_' + Date.now().toString(36); t.label = 'New reply'; t.response = 'They consider your words.'; t.trust = 5; t.ally = false; t.unlock = '';
            p.options.push(t); dirty = true; renderAll();
        } }, '＋ Conversation option');
        /* A creature's portrait is the same model the top screen draws, so the editor cannot describe a face the game does not use. */
        const portrait = el('canvas', { width: 140, height: 90, style: 'width:140px;height:90px;image-rendering:pixelated;background:#07131f;border-radius:5px' });
        const R = NR3D.create(140, 90);
        const theme = NRSpore.THEMES[cfg.theme] || NRSpore.THEMES.forest;
        R.begin({ x: 0, y: 1.1, z: -2.9, yaw: 0, pitch: -.02, fov: 1.05 }, { top: theme.sky[0], bottom: theme.sky[1], fog: theme.fog, ambient: .55 });
        const a = NRSprite3D.actor(sporeNpcModel(cfg, p), { x: 0, y: 0, z: 0, yaw: Math.PI, t: 1 });
        NRSprite3D.draw(R, a, { motion: 'idle' }); R.end(portrait.getContext('2d'));
        npcBody.replaceChildren(
            el('div', { class: 'row wrap' }, el('label', {}, 'Creature ', npcSel), portrait),
            el('div', { class: 'row wrap' },
                el('label', {}, 'Name ', el('input', { value: p.name, maxlength: 24, onchange: e => { p.name = e.target.value.slice(0, 24); dirty = true; redraw(); } })),
                el('label', {}, 'Species ', el('input', { value: p.species, maxlength: 20, onchange: e => { p.species = e.target.value.slice(0, 20); dirty = true; redraw(); } }))),
            el('div', { class: 'row wrap' },
                el('label', {}, 'At ', nodeList),
                el('label', {}, 'Body ', el('select', { onchange: e => { p.body = e.target.value; dirty = true; redraw(); drawNpcEditor(); } }, ...NRSpore.BODIES.map(b => { const o = el('option', { value: b }, b); if (b === p.body) o.selected = true; return o; }))),
                el('label', {}, 'Colour ', el('input', { type: 'color', value: p.color, onchange: e => { p.color = e.target.value; dirty = true; SPORE_MODELS.clear(); redraw(); drawNpcEditor(); } }))),
            el('label', {}, 'Greeting ', el('textarea', { rows: 2, onchange: e => { p.greeting = e.target.value.slice(0, 180); dirty = true; restart(); } }, p.greeting)),
            el('div', { class: 'row wrap' }, el('label', {}, 'Trust ', el('input', { type: 'number', min: -50, max: 90, value: p.trust, style: 'width:56px', onchange: e => { p.trust = Math.max(-50, Math.min(90, +e.target.value || 0)); dirty = true; restart(); } })), el('label', {}, 'Ally at ', el('input', { type: 'number', min: 10, max: 100, value: p.allyAt, style: 'width:56px', onchange: e => { p.allyAt = Math.max(10, Math.min(100, +e.target.value || 40)); dirty = true; restart(); } })), options.children.length ? '' : ''),
            options, addOpt,
            el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => {
                const id = 'friend_' + Date.now().toString(36); cfg.npcs.push({ id, name: 'New neighbour', species: 'Creature', body: cfg.playerBody, color: '#8fd878', node: SPORE_UI.node || cfg.start, greeting: 'They watch you from a safe distance.', trust: 18, allyAt: 40, options: NRSpore.optionTemplates(cfg.stage) }); SPORE_UI.npc = id; dirty = true; renderAll();
            } }, '＋ Creature'), el('button', { class: 'mini alt', onclick: () => {
                if (cfg.npcs.length <= 1) return notify('Keep at least one creature on the map.');
                if (!confirm('Remove ' + p.name + ' and their conversation?')) return;
                cfg.npcs = cfg.npcs.filter(x => x.id !== p.id); SPORE_UI.npc = (cfg.npcs[0] || {}).id || ''; dirty = true; renderAll();
            } }, '✕ Creature')));
    }
    drawNpcEditor();

    panel.append(el('h3', {}, '🧬 Evolution stages'), stat, dsNote, carryNote, stageBtns, stageSettings,
        el('div', { class: 'gfxpanel' }, el('b', {}, 'World map'), nodeBody),
        el('div', { class: 'gfxpanel' }, el('b', {}, 'Creature conversations'), npcBody),
        el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: restart }, '↻ Restart preview'), el('button', { class: 'go', onclick: advance }, '➡ Advance stage'), el('button', { class: 'alt', onclick: () => {
            if (!confirm('Replace this stage with the starter map, creatures and conversations?')) return;
            S.stages[cfg.stage] = NRSpore.defaultStage(cfg.stage); dirty = true; renderAll();
        } }, '↺ Reset stage')), el('p', { class: 'hint' }, 'Everything is saved in P.spore with the project. The bottom screen is the touch screen: tap a road-connected place to travel, then TALK. Replies change trust; enough trust plus an ally reply recruits them. Top screen: 3D area around the current place, or a creature close-up during TALK.'));

    const consoleBox = el('div', { style: 'display:flex;flex-direction:column;align-items:center;gap:4px;background:#20243a;padding:10px;border-radius:18px;border:2px solid #4b3f70;max-width:540px' },
        el('small', { style: 'color:#bff5d2;font-family:monospace;letter-spacing:1px' }, 'TOP · 3D WORLD / CREATURE'),
        topCv, el('small', { style: 'color:#bff5d2;font-family:monospace;letter-spacing:1px;margin-top:4px' }, 'BOTTOM · TOUCH SCREEN'),
        botCv,
        el('p', { class: 'hint', style: 'text-align:center' }, 'Tap the bottom screen to travel or answer. This is the DS dual-screen layout: the top screen is the 3D view; the bottom is the map and conversations.'));
    box.append(el('h2', {}, '🧬 Evolution stages — Creature to Space'), el('p', { class: 'hint' }, 'A five-stage evolution-style campaign. Stage I is the cell tide pool in Cosmos; these are Stages II–V. The top screen is the actual 3D renderer (areas and creatures), the touch screen is for world-map travel and NPC replies.'), el('div', { class: 'split' }, consoleBox, panel));
    main.append(box);
    start();
    const loop = () => { if (!topCv.isConnected) { SPORE_RAF = 0; return; } sim.step(); redraw(); SPORE_RAF = requestAnimationFrame(loop); };
    SPORE_RAF = requestAnimationFrame(loop);
}
