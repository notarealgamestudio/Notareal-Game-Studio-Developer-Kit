/* ------------------------------------------------------------------ Cosmos: the Cosmos Keeper DS ROM (god sim, evolution, household and incremental progression). Data from kit/nrgodsim.js. */
function godProj() { if (!P.godsim) P.godsim = { cfg: { title: 'Cosmos Keeper', seed: 7, pace: 25 } }; return P.godsim.cfg; }
function godsimTab(main) {
    const C = godProj(), box = el('div', { class: 'pane' }), r = NRGodSim.build(P), sim = NRGodSim.simulate(C, P);
    const num = (label, key, mn, mx) => el('label', {}, label + ' ', el('input', { type: 'number', min: mn, max: mx, value: C[key], style: 'width:70px', onchange: e => { C[key] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; renderAll(); } }));
    box.append(el('h2', {}, '🌌 God sim (12 stages)'), el('p', { class: 'hint' }, 'A god sim for the Nintendo DS in 12 stages, Big Bang to Singularity. Tap and buy upgrades that grow on their own, choose the traits of what lives in each stage, and keep the people of the late stages fed, happy and social. Real history, from 13.8 billion years ago to 2100.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: C.title || '', maxlength: 31, onchange: e => { C.title = e.target.value.slice(0, 31); dirty = true; } })), num('Seed', 'seed', 1, 9999), num('Pace (lower = faster)', 'pace', 8, 120)));
    box.append(el('p', {}, `${r.stats.stages} stages, ${r.stats.upgrades} upgrades, ${r.stats.traits} traits, ${r.stats.people} people (${r.stats.bytes} bytes). Estimated minutes per stage for a player who taps and buys: ` + sim.map(s => (s / 60).toFixed(1)).join(', ')));
    box.append(el('div', { class: 'row wrap' }, ...NRGodSim.STAGES.map((s, i) => el('span', { class: 'chip', title: s[1] }, (i + 1) + '. ' + s[0]))), el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: exportGodsimRom }, '⬇ Export DS ROM (.nds)')),
        el('p', { class: 'hint' }, 'On the DS: TAP the big button, BUILD upgrades, EVOLVE picks 3 traits (a trait that suits the world counts double), PEOPLE from the City stage, TIME lists the history. Reach the goal and ADVANCE. No save file: one run is one sitting.'));
    box.append(godStagePanel());
    box.append(cellStage());
    main.append(box);
}

/* ---- Stage I: CELL. The evolution-style tide pool from kit/nrcell.js: steer with the mouse/stylus, hunt, grow, and rebuild
 * your creature in the workshop. The same rules are ported to engine/godsim/source/cell.c, and the CELL section this
 * workshop writes (kit/nrcell.js C.build) is the data that engine unpacks. */
let CELLSIM = null, CELL_RAF = 0;
function cellConfig() {
    const c = P.cell = P.cell || {};
    c.mode = c.mode || 'cell';
    c.goal = c.goal || 24; c.canEvolveAt = c.canEvolveAt == null ? 12 : c.canEvolveAt;
    c.plants = c.plants == null ? 14 : c.plants; c.prey = c.prey == null ? 5 : c.prey; c.predators = c.predators == null ? 3 : c.predators;
    c.energyDrain = c.energyDrain || 0.055; c.seed = c.seed || 7;
    c.build = c.build || NRCell.defaultBuild(c.mode);
    return c;
}
function cellStage() {
    const cfg = cellConfig(), box = el('div', { class: 'card' });
    const cv = el('canvas', { width: 256, height: 192, style: 'width:100%;max-width:512px;display:block;image-rendering:pixelated;border-radius:6px;background:#04121c;cursor:crosshair' });
    const mapCv = el('canvas', { width: 256, height: 192, style: 'width:100%;max-width:512px;display:block;image-rendering:pixelated;border-radius:6px;background:#081820;cursor:crosshair;margin-top:6px' });
    const ctx = cv.getContext('2d'), mctx = mapCv.getContext('2d');
    const ptr = { tx: 128, ty: 96, down: false, b: 0 };
    const start = () => { CELLSIM = NRCell.create(cfg, { seed: cfg.seed }); ptr.tx = 128; ptr.ty = 96; ptr.down = false; ptr.b = 0; };
    start();

    /* ---- drawing: everything is in the DS's 256x192 top screen ---- */
    const draw = () => {
        const s = CELLSIM.s;
        if (s.mode === 'humanoid') { drawHumanoid(s); return; }
        ctx.fillStyle = '#04121c'; ctx.fillRect(0, 0, 256, 192);
        for (let i = 0; i < 6; i++) { ctx.fillStyle = 'rgba(36,96,128,' + (0.05 + i * 0.012) + ')'; ctx.fillRect(0, i * 32, 256, 32); }
        ctx.fillStyle = s.nest ? '#123a3a' : '#123a3a'; ctx.fillRect(0, 178, 256, 14);
        for (const f of s.food) if (f.on) { ctx.fillStyle = '#7fe08a'; ctx.fillRect(f.x - 1, f.y - 1, 3, 3); }
        for (const p of s.prey) if (p.on) {
            const pc = s.mode === 'nudibranch' ? ({ fish: '#f2a15a', crab: '#d87058', starfish: '#e8a0c0', giant: '#b090d0', urchin: '#a0b060', jelly: '#80d0e0' }[p.kind] || '#f2a15a') : '#f2a15a';
            ctx.fillStyle = pc; ctx.beginPath(); ctx.arc(p.x, p.y, s.mode === 'nudibranch' && p.kind === 'giant' ? 7 : 4, 0, 7); ctx.fill();
            ctx.fillStyle = '#241208'; ctx.fillRect(p.x - 2, p.y - 1, 1, 1); ctx.fillRect(p.x + 1, p.y - 1, 1, 1);
            if (s.mode === 'nudibranch' && p.kind === 'starfish') { ctx.strokeStyle = '#fff0f6'; ctx.lineWidth = 1; for (let k = 0; k < 5; k++) { const a = k / 5 * Math.PI * 2; ctx.beginPath(); ctx.moveTo(p.x, p.y); ctx.lineTo(p.x + Math.cos(a) * 6, p.y + Math.sin(a) * 6); ctx.stroke(); } }
            if (s.mode === 'nudibranch' && p.kind === 'urchin') { ctx.strokeStyle = '#e8ffb0'; for (let k = 0; k < 8; k++) { const a = k / 8 * Math.PI * 2; ctx.beginPath(); ctx.moveTo(p.x + Math.cos(a) * 3, p.y + Math.sin(a) * 3); ctx.lineTo(p.x + Math.cos(a) * 7, p.y + Math.sin(a) * 7); ctx.stroke(); } }
        }
        for (const p of s.predators) if (p.on) {
            ctx.fillStyle = p.stun > 0 ? '#6a5a86' : '#d0526a';
            ctx.beginPath();
            for (let k = 0; k < 16; k++) { const a = k / 16 * Math.PI * 2, rr = k % 2 ? p.r : p.r * 0.62; ctx[k ? 'lineTo' : 'moveTo'](p.x + Math.cos(a) * rr, p.y + Math.sin(a) * rr); }
            ctx.closePath(); ctx.fill();
            ctx.fillStyle = '#ffe0e0'; ctx.fillRect(p.x - 3, p.y - 2, 2, 2); ctx.fillRect(p.x + 2, p.y - 2, 2, 2);
        }
        /* the creature: body, colour, pattern, then one mark per part */
        const r = (5 + Math.sqrt(Math.max(0, s.growth)) * 1.1) * (s.size || 1);
        const col = (NRCell.PALETTE[s.build.color] || NRCell.PALETTE[1]).rgb;
        const parts = s.build.parts.map(p => p.id);
        if (parts.includes('flagellum')) { ctx.strokeStyle = 'rgba(200,255,230,.7)'; ctx.lineWidth = 1.5; ctx.beginPath(); ctx.moveTo(s.px - r, s.py); ctx.quadraticCurveTo(s.px - r - 6, s.py + Math.sin(s.t / 6) * 4, s.px - r - 11, s.py + Math.sin(s.t / 6) * 3); ctx.stroke(); }
        if (parts.includes('cilia')) { ctx.strokeStyle = 'rgba(200,255,230,.55)'; for (let k = 0; k < 10; k++) { const a = k / 10 * Math.PI * 2; ctx.beginPath(); ctx.moveTo(s.px + Math.cos(a) * r, s.py + Math.sin(a) * r); ctx.lineTo(s.px + Math.cos(a) * (r + 3), s.py + Math.sin(a) * (r + 3)); ctx.stroke(); } }
        ctx.fillStyle = s.hurt > 0 ? '#ff9aa8' : `rgb(${col[0]},${col[1]},${col[2]})`;
        ctx.beginPath(); ctx.arc(s.px, s.py, r, 0, 7); ctx.fill();
        ctx.save(); ctx.beginPath(); ctx.arc(s.px, s.py, r, 0, 7); ctx.clip();
        ctx.fillStyle = 'rgba(0,0,0,.28)';
        if (s.build.pattern === 1) for (let k = 0; k < 4; k++) { ctx.beginPath(); ctx.arc(s.px - r + (k * r * 0.7), s.py - r * 0.3 + (k % 2) * r, 1.8, 0, 7); ctx.fill(); }
        else if (s.build.pattern === 2) for (let k = -2; k <= 2; k++) ctx.fillRect(s.px - r, s.py + k * 3, r * 2, 1);
        else if (s.build.pattern === 3) { ctx.strokeStyle = 'rgba(0,0,0,.3)'; ctx.lineWidth = 1; for (let k = 1; k < 3; k++) { ctx.beginPath(); ctx.arc(s.px, s.py, r * k / 3, 0, 7); ctx.stroke(); } }
        ctx.restore();
        if (parts.includes('shell')) { ctx.strokeStyle = '#e8f0f4'; ctx.lineWidth = 2; ctx.beginPath(); ctx.arc(s.px, s.py, r + 2, 0, 7); ctx.stroke(); }
        if (parts.includes('spikes')) { ctx.fillStyle = '#f0f4ff'; for (let k = 0; k < 6; k++) { const a = k / 6 * Math.PI * 2, x = s.px + Math.cos(a) * r, y = s.py + Math.sin(a) * r; ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x + Math.cos(a + 0.5) * 4, y + Math.sin(a + 0.5) * 4); ctx.lineTo(x + Math.cos(a) * 3, y + Math.sin(a) * 3); ctx.fill(); } }
        if (parts.includes('eyespot') || parts.includes('antenna')) { ctx.fillStyle = '#101820'; ctx.beginPath(); ctx.arc(s.px + r * 0.45, s.py - r * 0.2, 1.6, 0, 7); ctx.fill(); ctx.fillStyle = '#fff'; ctx.fillRect(s.px + r * 0.45, s.py - r * 0.2, 0.8, 0.8); }
        if (parts.includes('jaw') || parts.includes('filter')) { ctx.strokeStyle = '#101820'; ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(s.px + r * 0.5, s.py + r * 0.35, 2.4, 0.2, 2.9); ctx.stroke(); }
        if (parts.includes('toxin') || parts.includes('shock')) { ctx.strokeStyle = parts.includes('shock') ? 'rgba(140,220,255,.5)' : 'rgba(190,255,120,.5)'; ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(s.px, s.py, r + 4, 0, 7); ctx.stroke(); }
        /* HUD, in the same 256x192 space */
        const bar = (x, y, w, v, c) => { ctx.fillStyle = 'rgba(0,0,0,.5)'; ctx.fillRect(x, y, w, 5); ctx.fillStyle = c; ctx.fillRect(x, y, Math.max(0, Math.min(1, v)) * w, 5); };
        bar(6, 6, 90, s.growth / s.goal, '#7fe08a'); bar(6, 14, 90, s.health / 100, '#ff6b7f'); bar(6, 22, 90, s.energy / 100, '#ffd166');
        ctx.fillStyle = '#dfeef6'; ctx.font = '7px monospace';
        ctx.fillText('GROWTH ' + Math.floor(s.growth) + '/' + s.goal + '  HEALTH ' + Math.round(s.health) + '  ENERGY ' + Math.round(s.energy), 6, 36);
        ctx.fillText('DIET ' + String(s.diet).toUpperCase() + '  COMPLEXITY ' + s.stats.complexity + '  T ' + s.t, 6, 46);
        if (s.mode === 'nudibranch') {
            const names = Object.keys(s.abilities || {}).filter(k => s.abilities[k]);
            ctx.fillStyle = '#9fe8f0'; ctx.font = '6px monospace';
            ctx.fillText(names.length ? 'ABSORBED: ' + names.map(k => (NRCell.ABILITIES[k] || {}).name).join(' · ') : 'EAT PLANTS AND CREATURES TO GAIN BODIES', 6, 56);
            ctx.fillText('SIZE ' + (s.size || 1).toFixed(2) + '  REGEN ' + (s.abilities.regenerate || 0) + '  SUN ' + (s.abilities.photosynthesis || 0), 6, 64);
        }
        if (s.lastT > 0) { ctx.fillStyle = '#ffe9a8'; ctx.fillText(s.last, 6, 168); }
        if (s.status !== 'play') {
            ctx.fillStyle = 'rgba(0,0,0,.72)'; ctx.fillRect(0, 78, 256, 36);
            ctx.fillStyle = s.status === 'clear' ? '#a6ffb8' : '#ff9aa8'; ctx.font = 'bold 11px monospace';
            ctx.fillText(s.status === 'clear' ? 'THE FIRST SPARK - STAGE CLEAR' : 'CONSUMED - PRESS RESTART', 20, 100);
        }
    };

    /* ---- humanoid: sperm race, womb and the 3D creature stage ---- */
    const drawHumanoid = s => {
        const bar = (x, y, w, v, c) => { ctx.fillStyle = 'rgba(0,0,0,.5)'; ctx.fillRect(x, y, w, 5); ctx.fillStyle = c; ctx.fillRect(x, y, Math.max(0, Math.min(1, v)) * w, 5); };
        if (s.phase === 'sperm') {
            ctx.fillStyle = '#061a26'; ctx.fillRect(0, 0, 256, 192);
            for (let i = 0; i < 36; i++) { ctx.fillStyle = 'rgba(80,190,220,' + (0.06 + (i % 3) * 0.03) + ')'; ctx.fillRect((i * 37 + s.t / 7) % 256, (i * 29 + Math.sin((s.t + i * 20) / 16) * 5) % 192, 2, 2); }
            ctx.strokeStyle = 'rgba(255,220,140,.35)'; ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(s.egg.x, s.egg.y, s.egg.r + 4 + Math.sin(s.t / 9) * 1.5, 0, 7); ctx.stroke();
            ctx.fillStyle = '#f5e5b0'; ctx.beginPath(); ctx.arc(s.egg.x, s.egg.y, s.egg.r, 0, 7); ctx.fill(); ctx.fillStyle = 'rgba(255,255,255,.5)'; ctx.beginPath(); ctx.arc(s.egg.x - 5, s.egg.y - 5, 4, 0, 7); ctx.fill();
            for (const q of s.rivals) if (q.on) {
                ctx.fillStyle = q.color === 'ACID' ? '#96f06e' : q.color === 'RUST' ? '#d6804e' : q.color === 'CYAN' ? '#60d8e2' : q.color === 'BRUISE' ? '#9660d2' : '#708090';
                ctx.beginPath(); ctx.arc(q.x, q.y, q.r, 0, 7); ctx.fill();
                ctx.strokeStyle = 'rgba(220,255,240,.7)'; ctx.beginPath(); ctx.moveTo(q.x - q.r, q.y); ctx.lineTo(q.x - q.r - 4, q.y + Math.sin(s.t / 5 + q.x) * 2); ctx.stroke();
            }
            const r = 4 + (s.size || 1) * 2;
            ctx.strokeStyle = 'rgba(220,255,240,.9)'; ctx.beginPath(); ctx.moveTo(s.px - r, s.py); ctx.lineTo(s.px - r - 9, s.py + Math.sin(s.t / 4) * 3); ctx.stroke();
            ctx.fillStyle = '#dff5ff'; ctx.beginPath(); ctx.arc(s.px, s.py, r, 0, 7); ctx.fill(); ctx.fillStyle = '#235'; ctx.fillRect(s.px + 1, s.py - 2, 1.5, 1.5);
            ctx.fillStyle = '#dfeef6'; ctx.font = '7px monospace';
            ctx.fillText('SPERM RACE · ABSORBED ' + s.absorbed + ' · REACH THE EGG', 6, 10);
            ctx.fillStyle = '#9fe8f0'; ctx.font = '6px monospace';
            ctx.fillText(s.traits.length ? 'TRAITS: ' + s.traits.join(' · ') : 'ABSORB RIVAL SPERM TO TAKE THEIR TAIL AND SPEED', 6, 20);
            ctx.fillText('SPEED ' + s.stats.speed.toFixed(2) + ' · SIZE ' + (s.size || 1).toFixed(2) + ' · HEALTH ' + Math.round(s.health), 6, 30);
            if (s.target) { ctx.strokeStyle = 'rgba(255,230,140,.8)'; ctx.beginPath(); ctx.arc(s.target.x, s.target.y, 5, 0, 7); ctx.stroke(); }
        } else if (s.phase === 'womb') {
            ctx.fillStyle = '#220b16'; ctx.fillRect(0, 0, 256, 192);
            ctx.strokeStyle = 'rgba(210,80,110,.25)'; ctx.lineWidth = 6; ctx.beginPath(); ctx.arc(128, 96, 88 + Math.sin(s.t / 12) * 3, 0, 7); ctx.stroke();
            for (const f of s.womb.food) if (f.on) { ctx.fillStyle = '#ffd166'; ctx.beginPath(); ctx.arc(f.x, f.y, f.r, 0, 7); ctx.fill(); }
            const r = 6 + s.womb.eaten * 2;
            ctx.fillStyle = '#f0a0b0'; ctx.beginPath(); ctx.arc(s.px, s.py, r, 0, 7); ctx.fill();
            ctx.fillStyle = '#402030'; ctx.fillRect(s.px + 2, s.py - 3, 2, 2); ctx.fillRect(s.px - 4, s.py - 3, 2, 2);
            ctx.strokeStyle = 'rgba(255,220,180,.5)'; ctx.beginPath(); ctx.moveTo(s.px - r, s.py + 2); ctx.quadraticCurveTo(s.px, s.py + 8, s.px + r, s.py + 2); ctx.stroke();
            ctx.fillStyle = '#ffe9d0'; ctx.font = '7px monospace';
            ctx.fillText('WOMB STAGE · NUTRIENTS ' + s.womb.eaten + '/' + s.womb.goal, 6, 12);
            ctx.fillStyle = '#ffc7d8'; ctx.font = '6px monospace'; ctx.fillText('TAP NUTRIENTS TO GROW · THEN YOU ARE BORN', 6, 22);
            ctx.fillStyle = '#ffd166'; ctx.fillRect(6, 30, 120 * Math.min(1, s.womb.eaten / s.womb.goal), 4);
            if (s.target) { ctx.strokeStyle = 'rgba(255,230,140,.8)'; ctx.beginPath(); ctx.arc(s.target.x, s.target.y, 5, 0, 7); ctx.stroke(); }
        } else {
            drawCreatureTop(s);
        }
    };

    const drawCreatureTop = s => {
        const W = 256, H = 192, horizon = 84, camY = s.py, camX = s.px;
        const sky = ctx.createLinearGradient(0, 0, 0, horizon); sky.addColorStop(0, '#8fd3ff'); sky.addColorStop(1, '#e5f6ff');
        ctx.fillStyle = sky; ctx.fillRect(0, 0, W, horizon);
        ctx.fillStyle = 'rgba(255,246,190,.9)'; ctx.beginPath(); ctx.arc(208, 28, 13, 0, 7); ctx.fill();
        ctx.fillStyle = '#6bb36a'; ctx.beginPath(); ctx.ellipse(35, horizon, 80, 18, 0, 0, 7); ctx.fill(); ctx.fillStyle = '#4f9c62'; ctx.beginPath(); ctx.ellipse(230, horizon, 95, 26, 0, 0, 7); ctx.fill();
        const ground = ctx.createLinearGradient(0, horizon, 0, H); ground.addColorStop(0, '#a8d47a'); ground.addColorStop(1, '#3e7b49');
        ctx.fillStyle = ground; ctx.fillRect(0, horizon, W, H - horizon);
        /* a real perspective grid: lines converge on the horizon and get wider toward the camera */
        ctx.strokeStyle = 'rgba(230,255,205,.15)'; ctx.lineWidth = 1;
        for (let i = 0; i < 9; i++) { const x = i * 32; ctx.beginPath(); ctx.moveTo(128 + (x - 128) * 0.06, horizon); ctx.lineTo(x, H); ctx.stroke(); }
        for (let i = 1; i < 8; i++) { const y = horizon + Math.pow(i / 8, 1.7) * (H - horizon); ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(W, y); ctx.stroke(); }
        const project = o => {
            const depth = camY - o.y;
            if (depth < 2 || depth > 245) return null;
            const sx = 128 + (o.x - camX) * (34 / (depth + 22));
            const sy = horizon + 5 + (1 - depth / 245) * 86;
            const sc = 0.35 + (1 - depth / 245) * 1.4;
            return { x: sx, y: sy, sc, depth };
        };
        const items = [];
        for (const p of s.creature.props) { const q = project(p); if (q) items.push({ q, p }); }
        for (const f of s.creature.food) if (f.on) { const q = project(f); if (q) items.push({ q, f }); }
        items.sort((a, b) => b.q.depth - a.q.depth);
        for (const it of items) {
            const q = it.q;
            if (it.p) {
                if (it.p.kind === 'tree') {
                    ctx.fillStyle = '#5d3c2b'; ctx.fillRect(q.x - 2 * q.sc, q.y - 22 * q.sc, 4 * q.sc, 22 * q.sc);
                    ctx.fillStyle = '#2e7f4f'; ctx.beginPath(); ctx.arc(q.x, q.y - 27 * q.sc, 11 * q.sc, 0, 7); ctx.fill();
                } else if (it.p.kind === 'rock') {
                    ctx.fillStyle = '#8b8580'; ctx.beginPath(); ctx.ellipse(q.x, q.y, 10 * q.sc, 7 * q.sc, 0, 0, 7); ctx.fill();
                } else {
                    ctx.fillStyle = '#3f9b58'; ctx.beginPath(); ctx.arc(q.x, q.y - 6 * q.sc, 8 * q.sc, 0, 7); ctx.fill();
                }
            } else {
                ctx.fillStyle = it.f.kind === 'meat' ? '#d96858' : '#ffd166'; ctx.beginPath(); ctx.arc(q.x, q.y - 3 * q.sc, 3 * q.sc, 0, 7); ctx.fill();
            }
        }
        /* the creature in third person, at the bottom of the 3D view */
        const bob = Math.sin(s.t / 5) * 1.5, cx = 128, cy = 160 + bob;
        ctx.fillStyle = 'rgba(0,0,0,.2)'; ctx.beginPath(); ctx.ellipse(cx, cy + 15, 18, 5, 0, 0, 7); ctx.fill();
        ctx.fillStyle = '#b8e0c2'; ctx.beginPath(); ctx.ellipse(cx, cy, 12, 15, 0, 0, 7); ctx.fill();
        ctx.fillStyle = '#b8e0c2'; ctx.beginPath(); ctx.arc(cx, cy - 16, 8, 0, 7); ctx.fill();
        ctx.fillStyle = '#1c2a24'; ctx.fillRect(cx - 4, cy - 18, 2, 2); ctx.fillRect(cx + 2, cy - 18, 2, 2);
        ctx.strokeStyle = '#7dbb95'; ctx.lineWidth = 3; ctx.beginPath(); ctx.moveTo(cx - 8, cy + 4); ctx.lineTo(cx - 14, cy + 16); ctx.moveTo(cx + 8, cy + 4); ctx.lineTo(cx + 14, cy + 16); ctx.stroke();
        const bar = (x, y, w, v, c) => { ctx.fillStyle = 'rgba(0,0,0,.35)'; ctx.fillRect(x, y, w, 5); ctx.fillStyle = c; ctx.fillRect(x, y, Math.max(0, Math.min(1, v)) * w, 5); };
        ctx.fillStyle = '#123'; ctx.font = '7px monospace'; ctx.fillText('CREATURE STAGE · 3D WORLD', 6, 10);
        ctx.fillStyle = '#eafff0'; ctx.font = '6px monospace'; ctx.fillText('TAP THE BOTTOM MAP TO WALK · FOOD ' + s.creature.eaten + '/' + s.creature.goal, 6, 20);
        bar(6, 28, 110, s.health / 100, '#ff6b7f'); bar(6, 36, 110, s.energy / 100, '#ffd166');
        if (s.target) { const q = project(s.target); if (q) { ctx.strokeStyle = '#ffe28a'; ctx.beginPath(); ctx.arc(q.x, q.y, 6, 0, 7); ctx.stroke(); } }
    };

    const drawMap = () => {
        const s = CELLSIM.s;
        if (s.phase !== 'creature') { mapCv.style.display = 'none'; return; }
        mapCv.style.display = 'block';
        const w = s.world.w, h = s.world.h, sc = 256 / w;
        mctx.fillStyle = '#0c2018'; mctx.fillRect(0, 0, 256, 192);
        mctx.strokeStyle = 'rgba(120,220,170,.15)'; mctx.lineWidth = 1;
        for (let x = 0; x <= w; x += 32) { mctx.beginPath(); mctx.moveTo(x * sc, 0); mctx.lineTo(x * sc, 192); mctx.stroke(); }
        for (let y = 0; y <= h; y += 32) { mctx.beginPath(); mctx.moveTo(0, y * sc); mctx.lineTo(256, y * sc); mctx.stroke(); }
        for (const p of s.creature.props) {
            mctx.fillStyle = p.kind === 'tree' ? '#3f9b58' : p.kind === 'rock' ? '#9b948c' : '#77b85c';
            mctx.beginPath(); mctx.arc(p.x * sc, p.y * sc, Math.max(1.5, p.r * sc * 0.7), 0, 7); mctx.fill();
        }
        for (const f of s.creature.food) if (f.on) { mctx.fillStyle = f.kind === 'meat' ? '#e07060' : '#ffd166'; mctx.fillRect(f.x * sc - 1.5, f.y * sc - 1.5, 3, 3); }
        const px = s.px * sc, py = s.py * sc;
        mctx.fillStyle = '#eafff0'; mctx.beginPath(); mctx.moveTo(px, py - 6); mctx.lineTo(px - 4, py + 4); mctx.lineTo(px + 4, py + 4); mctx.closePath(); mctx.fill();
        if (s.target) { mctx.strokeStyle = '#ffe28a'; mctx.beginPath(); mctx.moveTo(px, py); mctx.lineTo(s.target.x * sc, s.target.y * sc); mctx.stroke(); mctx.beginPath(); mctx.arc(s.target.x * sc, s.target.y * sc, 3, 0, 7); mctx.stroke(); }
        mctx.fillStyle = '#dfeef6'; mctx.font = '7px monospace'; mctx.fillText('BOTTOM SCREEN · MAP · TAP TO WALK', 6, 10);
    };
    const tick = () => {
        if (!cv.isConnected) { CELL_RAF = 0; return; }
        CELLSIM.step({ tx: ptr.tx, ty: ptr.ty, down: ptr.down, b: ptr.b > 0 });
        /* A cleared Stage I is what walks into Stage II: the Evolution tab carries this build's name, colour
           and body plan into the CREATURE start, once, and again if the cell is later rebuilt. */
        if (CELLSIM.s.status === 'clear' && !cfg.cleared) { cfg.cleared = true; dirty = true; notify('Stage I cleared: ' + (cfg.build.name || 'your cell') + ' will lead Stage II.'); }
        if (ptr.b > 0) ptr.b--;
        draw(); drawMap();
        CELL_RAF = requestAnimationFrame(tick);
    };
    const restart = () => { cancelAnimationFrame(CELL_RAF); start(); CELL_RAF = requestAnimationFrame(tick); };
    const at = e => { const r = cv.getBoundingClientRect(); ptr.tx = (e.clientX - r.left) / r.width * 256; ptr.ty = (e.clientY - r.top) / r.height * 192; };
    const mapAt = e => { const s = CELLSIM.s, r = mapCv.getBoundingClientRect(); const x = (e.clientX - r.left) / r.width * s.world.w, y = (e.clientY - r.top) / r.height * s.world.h; CELLSIM.moveToMap(x, y); };
    cv.addEventListener('pointerdown', e => { at(e); if (CELLSIM.s.phase === 'creature') return; ptr.down = true; CELLSIM.setTarget(ptr.tx, ptr.ty); cv.setPointerCapture(e.pointerId); });
    cv.addEventListener('pointermove', e => { if (ptr.down && CELLSIM.s.phase !== 'creature') { at(e); CELLSIM.setTarget(ptr.tx, ptr.ty); } });
    cv.addEventListener('pointerup', () => { ptr.down = false; });
    cv.addEventListener('pointercancel', () => { ptr.down = false; });
    cv.addEventListener('contextmenu', e => { e.preventDefault(); ptr.b = 3; });   // right-click bites / stings
    mapCv.addEventListener('pointerdown', e => { e.preventDefault(); mapAt(e); });

    /* ---- the workshop: parts by slot, palette, pattern, name, share code ---- */
    let build = JSON.parse(JSON.stringify(NRCell.workshop.validate(cfg.build).clean || NRCell.defaultBuild()));
    const stat = el('p', { class: 'hint' }), code = el('input', { class: 'wide', readonly: true, value: NRCell.workshop.toCode(build) || '' });
    const sync = () => {
        const st = NRCell.workshop.stats(build), v = NRCell.workshop.validate(build);
        stat.textContent = v.ok
            ? `complexity ${st.complexity} · speed ${st.speed.toFixed(2)} · armour ${st.armor.toFixed(2)} · bite ${st.bite} · sense ${Math.round(st.sense)} · reach ${st.reach} · diet ${st.diet}`
            : '⚠ ' + v.problems.join(' ');
        code.value = NRCell.workshop.toCode(build) || '';
    };
    const setPart = (slot, id) => {
        const keep = build.parts.filter(p => { const d = NRCell.PARTS[p.id]; return d && d.slot !== slot; });
        build.parts = id ? keep.concat([{ id }]) : keep;
        sync();
    };
    const slotRows = NRCell.SLOTS.map(slot => {
        const cur = (build.parts.find(p => (NRCell.PARTS[p.id] || {}).slot === slot) || {}).id || '';
        const sel = el('select', { onchange: e => setPart(slot, e.target.value) }, el('option', { value: '' }, '— none —'),
            ...Object.entries(NRCell.PARTS).filter(([, d]) => d.slot === slot).map(([id, d]) => {
                const o = el('option', { value: id }, d.name + ' (cost ' + d.cost + ')'); if (id === cur) o.selected = true; return o;
            }));
        return el('label', {}, slot.toUpperCase() + ' ', sel);
    });
    const palette = el('div', { class: 'row wrap' }, ...NRCell.PALETTE.map(p => el('button', {
        class: 'mini' + (build.color === p.id ? ' go' : ''), title: p.name, 'data-color': p.id, style: `background:rgb(${p.rgb.join(',')});color:#04121c;width:26px`,
        onclick: e => { build.color = p.id; [...palette.children].forEach(b => b.classList.toggle('go', +b.getAttribute('data-color') === p.id)); P.cell.build = JSON.parse(JSON.stringify(build)); dirty = true; sync(); }
    }, '')));
    const patterns = el('select', { onchange: e => { build.pattern = +e.target.value; sync(); } }, ...NRCell.PATTERNS.map((n, i) => { const o = el('option', { value: i }, n); if (i === build.pattern) o.selected = true; return o; }));
    const name = el('input', { class: 'wide', maxlength: 15, value: build.name, onchange: e => { build.name = e.target.value.slice(0, 15); sync(); } });
    /* SMOOTHIE-style surprised-by-random creature: parts drawn inside the same complexity budget the workshop allows */
    const randomise = () => {
        const pool = Object.keys(NRCell.PARTS), pick = a => a[Math.floor(Math.random() * a.length)];
        let best = null;
        for (let tries = 0; tries < 40 && !best; tries++) {
            const cand = { name: pick(['SPRINcity-crimeIL', 'MUDLING', 'GLASSCAP', 'TIDEBITER', 'MOSSBELL', 'DRIFTHORN', 'SHELLKIN', 'QUILLFIN']), color: Math.floor(Math.random() * NRCell.PALETTE.length), pattern: Math.floor(Math.random() * NRCell.PATTERNS.length), parts: [] };
            for (const slot of NRCell.SLOTS) if (Math.random() < 0.7) { const id = pick(pool.filter(p => NRCell.PARTS[p].slot === slot)); if (id) cand.parts.push({ id }); }
            const v = NRCell.workshop.validate(cand);
            if (v.ok && NRCell.workshop.stats(v.clean).complexity <= 8) best = v.clean;
        }
        if (!best) best = NRCell.defaultBuild();
        build = best; P.cell.build = JSON.parse(JSON.stringify(best)); dirty = true; renderAll();
    };
    const nums = (label, key, mn, mx, step) => el('label', {}, label + ' ', el('input', { type: 'number', min: mn, max: mx, step: step || 1, value: cfg[key], style: 'width:64px', onchange: e => { cfg[key] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; restart(); } }));
    const modeSel = el('select', { onchange: e => {
        cfg.mode = e.target.value; cfg.build = NRCell.defaultBuild(cfg.mode); P.cell.mode = cfg.mode; P.cell.build = JSON.parse(JSON.stringify(cfg.build)); dirty = true; renderAll();
    } }, ...Object.values(NRCell.MODES).map(m => { const o = el('option', { value: m.id }, m.name + ' — ' + m.short); if (m.id === cfg.mode) o.selected = true; return o; }));
    const panel = el('div', { class: 'side' },
        el('h3', {}, '🧬 Life workshop'), el('label', {}, 'Mode ', modeSel), el('p', { class: 'hint' }, 'Spend complexity on parts: speed costs armour, armour costs speed, weapons cost the senses you could have had. The mode is written into the CELL section, so the ROM you export plays the one you pick: Cell is the tide pool; Humanoid runs sperm → womb → creature; Nudibranch eats bodies and keeps their abilities.'),
        el('label', {}, 'Name ', name), el('label', {}, 'Pattern ', patterns), el('div', {}, el('small', {}, 'Colour'), palette),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: randomise }, '🎲 Surprise me')),
        ...slotRows, stat,
        el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: () => {
            const r = CELLSIM.closeWorkshop(build);
            if (!r.ok) return notify(r.problems.join(' '));
            P.cell.build = JSON.parse(JSON.stringify(build)); dirty = true; sync(); notify('Pool rebuilt: ' + build.name + '.');
        } }, '🧬 Apply to the pool'),
            el('button', { onclick: () => {
                const v = NRCell.workshop.fromCode(code.value);
                if (!v.ok) return notify(v.problems.join(' '));
                P.cell.build = JSON.parse(JSON.stringify(v.build)); dirty = true; renderAll(); notify('Loaded ' + v.build.name + ' from the code.');
            } }, 'Load code'),
            el('button', { class: 'alt', onclick: () => { P.cell = Object.assign({}, cfg, { build: JSON.parse(JSON.stringify(build)) }); dirty = true; notify('Saved to the project. The CELL section is written when this project is packed.'); } }, '💾 Save to project')),
        el('label', {}, 'Share code ', code),
        el('h3', {}, 'Pool'), el('div', { class: 'row wrap' }, el('small', {}, 'Presets'), ...NRRecipes.ingredients().filter(i => i.target === 'cell').map(i => el('button', { class: 'mini alt', title: i.what + ' — ' + i.origin, onclick: () => { Object.assign(cfg, i.set); dirty = true; renderAll(); notify('Preset: ' + i.name + ' (' + i.origin + ')'); } }, i.name.replace(/^Cell stage: /, '')))),
        el('p', { class: 'hint' }, 'Tap the top screen to swim toward food, or tap a target. Right-click (or the Bite button) hunts prey and stings predators. Humanoid: absorb rival sperm, reach the egg, then tap womb nutrients. Nudibranch: plants give photosynthesis; fish/crab/starfish/giant/urchin/jelly give their bodies.'),
        el('div', { class: 'row wrap' }, nums('Goal', 'goal', 4, 120), nums('Evolve at', 'canEvolveAt', 2, 120), nums('Seeds', 'seed', 1, 9999),
            el('button', { onclick: () => { ptr.b = 6; } }, '🦷 Bite'), el('button', { class: 'alt', onclick: restart }, '↻ Restart')));
    sync();
    const row = el('div', { class: 'split' }, el('div', {}, cv, el('p', { class: 'hint' }, 'Top screen: tap food or the water to swim. In the creature stage the top screen is the 3D world.'), mapCv, el('p', { class: 'hint' }, 'Bottom screen: the 2D map appears in the creature stage — tap anywhere to walk there. Playing here uses the same rules as kit/nrcell.js.')), panel);
    box.append(el('h2', {}, '🦠 Stage I — Life'), row, campaignCard(cfg));
    setTimeout(() => { if (cv.isConnected && !CELL_RAF) CELL_RAF = requestAnimationFrame(tick); }, 30);
    return box;
}

/* ---- Stage I campaign: the six levels the DS ROM plays (kit/nrcell.js C.CAMPAIGN -> CLVL section -> engine cellcamp_unpack).
 * Everything the player meets in a level is a field here: name, goal, creatures, hazards, colours, vent and kelp positions, story lines. */
function campaignCard(cfg) {
    const box = el('div', { class: 'card' }), status = el('p', { class: 'hint' });
    const camp = () => (cfg.campaign = cfg.campaign || JSON.parse(JSON.stringify(NRCell.CAMPAIGN)));
    let cur = 0;
    const body = el('div', {});
    const num = (L, key, label, lo, hi, idx) => { const get = () => idx == null ? L[key] : L[key][idx]; const set = v => { if (idx == null) L[key] = v; else L[key][idx] = v; };
        return el('label', { class: 'mini' }, label + ' ', el('input', { type: 'number', min: lo, max: hi, value: get(), style: 'width:4.5em', oninput: e => { set(Math.max(lo, Math.min(hi, +e.target.value || 0))); touch(); } })); };
    const lines = (L, key, label) => el('label', {}, el('b', {}, label + ' (max 7 lines, 30 characters each)'), el('textarea', { rows: 7, class: 'wide', oninput: e => { L[key] = e.target.value.split('\n').slice(0, 7).map(t => t.toUpperCase().slice(0, 30)); touch(); } }, (L[key] || []).join('\n')));
    function touch() { dirty = true; const v = NRCell.campaignValidate(camp()); status.textContent = v.ok ? 'Campaign is valid. It is written into the ROM when you export.' : '⚠ ' + v.problems[0]; status.style.color = v.ok ? '' : '#f66'; preview(); }
    const cv = el('canvas', { width: 256, height: 192, style: 'width:256px;border:1px solid #345;image-rendering:pixelated' });
    function preview() {
        const L = camp()[cur], g = cv.getContext('2d'), c = a => 'rgb(' + a.map(v => Math.min(255, v * 8)).join(',') + ')';
        const gr = g.createLinearGradient(0, 0, 0, 192); gr.addColorStop(0, c(L.bgA)); gr.addColorStop(1, c(L.bgB)); g.fillStyle = gr; g.fillRect(0, 0, 256, 192);
        for (let i = 0; i < (L.nvent | 0); i++) { g.fillStyle = '#c42'; g.beginPath(); g.arc(L.vx[i], L.vy[i], 14, 0, 7); g.fill(); g.fillStyle = '#fc6'; g.beginPath(); g.arc(L.vx[i], L.vy[i], 6, 0, 7); g.fill(); }
        for (let i = 0; i < (L.nkelp | 0); i++) { g.fillStyle = 'rgba(10,70,30,.8)'; g.fillRect(L.kx[i] - 14, L.ky[i] - 26, 28, 52); }
        g.fillStyle = '#fff'; g.font = '8px monospace'; g.fillText('LV' + (cur + 1) + ' ' + String(L.name || '').toUpperCase(), 4, 10);
        g.fillStyle = '#7f7'; g.fillText((L.boss ? 'BOSS' : 'GOAL ' + Math.round((cfg.goal || 24) * L.gm / 100)) + '  HUNTERS ' + (L.preds | 0), 4, 186);
    }
    function render() {
        const C = camp(), L = C[cur], last = cur === 5; body.textContent = '';
        const tabs = el('div', { class: 'row wrap' }, ...C.map((x, i) => el('button', { class: i === cur ? 'go mini' : 'mini alt', onclick: () => { cur = i; render(); } }, (i + 1) + ' ' + String(x.name || '').slice(0, 10))));
        const fields = el('div', { class: 'row wrap' },
            el('label', { class: 'mini' }, 'Name ', el('input', { value: L.name, maxlength: 16, oninput: e => { L.name = e.target.value.toUpperCase().slice(0, 16); touch(); } })),
            last ? el('small', {}, 'Boss level: ends when the Leviathan falls.') : num(L, 'gm', 'Goal % of CELL goal', 1, 2000),
            num(L, 'plants', 'Algae', 0, 24), num(L, 'prey', 'Prey', 0, 8), num(L, 'preds', 'Hunters', 0, 6), num(L, 'phpt', 'Hunter HP', 1, 20),
            num(L, 'cur', 'Current 0-2', 0, 2), num(L, 'nvent', 'Vents', 0, 4), num(L, 'nkelp', 'Kelp', 0, 4));
        const colours = el('div', { class: 'row wrap' }, el('small', {}, 'Water top r,g,b (0-28)'), ...[0, 1, 2].map(k => num(L, 'bgA', 'RGB'[k], 0, 28, k)), el('small', {}, 'bottom'), ...[0, 1, 2].map(k => num(L, 'bgB', 'RGB'[k], 0, 28, k)));
        const pos = el('div', {}, ...[['vx', 'vy', 'Vent', 'nvent'], ['kx', 'ky', 'Kelp', 'nkelp']].map(([a, b, nm, cnt]) => el('div', { class: 'row wrap' }, ...[0, 1, 2, 3].map(i => el('span', {}, el('small', {}, nm + (i + 1) + ' x,y '), num(L, a, '', 0, 255, i), num(L, b, '', 0, 191, i))))));
        body.append(tabs, fields, colours, el('small', {}, 'Positions (used up to the count above):'), pos, el('div', { class: 'split' }, el('div', {}, lines(L, 'intro', 'Story card going in')), last ? el('small', {}, 'The ending card is fixed text in cellcamp.h.') : el('div', {}, lines(L, 'outro', 'Story card coming out'))), cv);
        touch();
    }
    const reset = el('button', { class: 'alt', onclick: () => { delete cfg.campaign; cur = 0; render(); dirty = true; notify('Campaign reset to the six built-in levels.'); } }, 'Reset all six levels');
    const exp = el('button', { onclick: async () => {
        try { const v = NRCell.campaignValidate(camp()); if (!v.ok) throw new Error(v.problems[0]);
            cfg.campaign = camp(); P.cell = Object.assign({}, cfg); const res = NRCell.build(P), out = NRKit.patchROM(await gunzipB64(ROMS.ds_godsim), res.block), nm = 'cosmos_keeper_stage1';
            await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Exported ' + nm + '.nds (Stage I campaign with your levels).'); }
        catch (e) { notify('Could not build the Stage I ROM: ' + e.message); } } }, '⬇ Export Stage I ROM (.nds)');
    box.append(el('h3', {}, 'Campaign: the six levels'), el('p', { class: 'hint' }, 'Edit any level, then export. Level 1 takes its algae and prey counts from the Pool settings above; the goal percent scales the Pool goal. Nothing here needs code.'), body, status, el('div', { class: 'row' }, exp, reset));
    render();
    return box;
}

async function exportGodsimRom() {
    try { godProj(); const res = NRGodSim.build(P), out = NRKit.patchROM(await gunzipB64(ROMS.ds_godsim), res.block), nm = (godProj().title || 'cosmos').replace(/\W+/g, '_'); await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy it to roms/NDS on your RG DS Plus and open in DraStic.'); }
    catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}

/* every stage of the god sim as editable data: names, colours, goals, the six upgrades, nine traits and the facts, plus the people and the four endings. Overrides live in P.godsim.data and ride in the GSDT block. */
const godSel = { stage: 0 };
function godStagePanel() {
    godProj(); const G = NRGodSim, R = G.resolve(P), d = P.godsim.data = P.godsim.data || { stages: [], people: [], endings: [] };
    d.stages = d.stages || []; d.people = d.people || []; d.endings = d.endings || [];
    const si = Math.max(0, Math.min(godSel.stage, R.stages.length - 1)), st = R.stages[si], so = () => (d.stages[si] = d.stages[si] || {}), touch = () => { dirty = true; };
    const hex = c => '#' + c.map(v => Math.round(v).toString(16).padStart(2, '0')).join(''), unhex = h => { const n = parseInt(h.slice(1), 16); return [n >> 16 & 255, n >> 8 & 255, n & 255]; };
    const txt = (label, val, max, set, w) => el('label', { style: 'margin-right:10px' }, label + ' ', el('input', { value: val, maxlength: max, style: 'width:' + (w || 130) + 'px', oninput: e => { set(e.target.value.toUpperCase().slice(0, max)); touch(); } }));
    const num = (label, val, lo, hi, set) => el('label', { style: 'margin-right:10px' }, label + ' ', el('input', { type: 'number', min: lo, max: hi, value: val, style: 'width:100px', onchange: e => { set(Math.max(lo, Math.min(hi, Math.round(+e.target.value || lo)))); touch(); renderAll(); } }));
    const envSel = (val, set) => el('select', { onchange: e => { set(+e.target.value); touch(); } }, ...[['Any', 255], ...G.ENV.map((n, i) => [n, i])].map(([n, v]) => { const o = el('option', { value: v }, n); if (v === val) o.selected = true; return o; }));
    const colr = (label, c, key) => el('label', { style: 'margin-right:10px' }, label + ' ', el('input', { type: 'color', value: hex(c), onchange: e => { so()[key] = unhex(e.target.value); touch(); } }));
    const ups = el('div', {}), traits = el('div', {}), facts = el('div', {});
    st.ups.forEach((u, k) => ups.append(el('div', { class: 'row wrap' }, el('b', { style: 'width:20px' }, String(k + 1)), txt('Name', u.name, 16, v => { (so().ups = so().ups || [])[k] = Object.assign((so().ups[k] || {}), { name: v }); }, 150),
        num('Cost', u.cost, 1, 2000000000, v => { (so().ups = so().ups || [])[k] = Object.assign((so().ups[k] || {}), { cost: v }); }), num('Per second', u.auto, 1, 100000000, v => { (so().ups = so().ups || [])[k] = Object.assign((so().ups[k] || {}), { auto: v }); }))));
    st.traits.forEach((t, k) => traits.append(el('span', { style: 'display:inline-block;margin:2px 10px 2px 0' }, txt((k + 1) + '', t.name, 12, v => { (so().traits = so().traits || [])[k] = Object.assign((so().traits[k] || {}), { name: v }); }, 100), envSel(t.env, v => { (so().traits = so().traits || [])[k] = Object.assign((so().traits[k] || {}), { env: v }); }))));
    st.facts.forEach((f, k) => facts.append(el('label', { style: 'display:block;margin:3px 0' }, 'History line ' + (k + 1) + ' ', el('input', { value: f, maxlength: 39, style: 'width:360px', oninput: e => { (so().facts = so().facts || [])[k] = e.target.value.slice(0, 39); touch(); } }))));
    return el('div', { class: 'gfxpanel', style: 'margin:12px 0' },
        el('h3', {}, 'Every stage, upgrade, trait and ending (all editable)'), el('p', { class: 'hint' }, 'Pick a stage and change anything the game shows or paces: its name, era, resource, colours, goal, tap power, the six upgrades (name, cost, income), the nine traits and which world each suits, and the history lines. Reset puts the stage back to the built-in Cosmos Keeper.'),
        el('div', { class: 'row wrap' }, ...R.stages.map((x, i) => el('button', { class: 'mini' + (i === si ? ' on' : ''), onclick: () => { godSel.stage = i; renderAll(); } }, (i + 1) + '. ' + x.name))),
        el('div', { class: 'row wrap' }, txt('Stage name', st.name, 19, v => { so().name = v; }, 170), txt('Era', st.era, 14, v => { so().era = v; }), txt('Resource', st.resource, 12, v => { so().resource = v; }), el('label', {}, 'World ', envSel(st.env, v => { so().env = v; }))),
        el('div', { class: 'row wrap' }, ...st.slots.map((n, k) => txt('Slot ' + (k + 1), n, 10, v => { (so().slots = so().slots || [])[k] = v; }, 90))),
        el('div', { class: 'row wrap' }, colr('Sky top', st.skyA, 'skyA'), colr('Sky bottom', st.skyB, 'skyB'), colr('Accent', st.accent, 'accent'), num('Goal', st.goal, 10, 2000000000, v => { so().goal = v; }), num('Per tap', st.click, 1, 100000000, v => { so().click = v; }),
            el('button', { class: 'alt mini', onclick: () => { d.stages[si] = {}; touch(); renderAll(); } }, 'Reset this stage')),
        el('h4', {}, 'Upgrades'), ups, el('h4', {}, 'Traits (name, world it suits)'), traits, el('h4', {}, 'History'), facts,
        el('h4', {}, 'People of the later stages (12)'), el('div', { class: 'row wrap' }, ...R.people.map((n, i) => txt((i + 1) + '', n, 13, v => { d.people[i] = v; }, 90))),
        el('h4', {}, 'Four endings'), el('div', { class: 'row wrap' }, ...R.endings.map((n, i) => txt((i + 1) + '', n, 23, v => { d.endings[i] = v; }, 160))),
        el('button', { class: 'alt mini', onclick: () => { P.godsim.data = { stages: [], people: [], endings: [] }; touch(); renderAll(); } }, 'Reset everything to Cosmos Keeper'));
}
