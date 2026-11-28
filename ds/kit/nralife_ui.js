/* nralife_ui.js (v1.0) - the playable Artificial Life build for PC / Xbox: one furnished starter home,
 * third-person movement, object interactions, live needs and emotions, autonomous household members,
 * conversation and relationships, member switching, careers, aging and generations.  Registers A.alife.
 *   g = A.create('alife', cfg, {seed}); g.step(keys); g.draw(ctx); g.G = simulation; g.rt = view state.
 * Keys: arrows / WASD move and turn the camera, Z interact or confirm, X menu or back, C fast-forward,
 *       left/right in the menu changes tab, X closes.  Console builds run nralife.js rules unchanged.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require !== 'undefined';
    const A = isNode ? require('./nrarcade.js') : root.NRArcade, N3 = isNode ? require('./nr3d.js') : root.NR3D, An = isNode ? require('./nranim.js') : root.NRAnim, AL = isNode ? require('./nralife.js') : root.NRALife;
    const W = A.W, H = A.H, TAU = Math.PI * 2, clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    A.DEFAULTS.alife = { title: 'Artificial Life', seed: 11, household: 'The Rivets', startFunds: 2400 };
    A.MODES.alife = {
        name: 'Artificial Life (3D household simulation)',
        controls: 'Arrows / WASD move, Left/Right turn the camera, Z interact / confirm, X menu / back, C fast-forward. Near a person: Z to socialise. In the menu: Left/Right tab, Up/Down choose, Z select.',
        genres: ['life_sim', 'crafting_sim', 'job_sim', 'farm_sim']
    };
    const HOUSE = AL.HOUSE, INFO = AL.OBJECT_INFO;
    const TAB = ['Household', 'Relationships', 'Careers', 'Memories'];
    const INTERACT = { fridge: 'eat', stove: 'cook', bed: 'sleep', shower: 'shower', tv: 'watch', bookshelf: 'read', phone: 'call', sofa: 'lounge', toilet: 'toilet' };
    const fmtTime = (h, m) => { const ap = h < 12 ? 'AM' : 'PM', hh = h % 12 || 12; return hh + ':' + String(m).padStart(2, '0') + ' ' + ap; };
    const rgb = c => 'rgb(' + c[0] + ',' + c[1] + ',' + c[2] + ')';
    const text = (g, s, x, y, col, size, align) => { g.font = 'bold ' + (size || 8) + 'px monospace'; g.textAlign = align || 'left'; g.textBaseline = 'alphabetic'; g.fillStyle = col || '#fff'; g.fillText(String(s), x, y); };
    const wrap = (s, n) => { const out = []; let cur = ''; for (const w of String(s).split(/\s+/)) { if ((cur + ' ' + w).trim().length > n && cur) { out.push(cur); cur = w; } else cur = (cur + ' ' + w).trim(); } if (cur) out.push(cur); return out; };

    A.alife = (cfg, o) => {
        const G = AL.create(cfg, (o && o.seed) || (cfg && cfg.seed) || 11), s = G.s;
        const R = N3.create(W, H), rt = {
            acc: 0, t: 0, near: null, nearChar: null, menu: null, socialFor: null, msg: '', msgT: 0, prev: {}, moved: false,
            camYaw: 0, pitch: -.16, dist: 3.1, leader: s.controlled, toast: '', labels: []
        };
        const actors = {}, solids = [], styleOf = c => ({ skin: c.look.skin, hair: c.look.hair, hairStyle: c.look.hairStyle, shirt: c.look.shirt, pants: c.look.pants, shoes: [40, 34, 30], height: c.stage === 'baby' ? .56 : c.stage === 'child' ? .7 : c.stage === 'teen' ? .88 : c.stage === 'elder' ? .94 : 1, bulk: c.stage === 'baby' ? .8 : .94, eye: [50, 34, 24], glasses: c.id % 5 === 0 });
        const actorFor = c => actors[c.id] || (actors[c.id] = An.actor(styleOf(c), c.id * 13 + 5));
        const say = (m, t) => { rt.msg = m; rt.msgT = t || 150; };

        /* solid furniture, with yawed footprints reduced to axis boxes for collision */
        for (const q of HOUSE.objects) {
            const info = INFO[q.kind], rot = Math.abs(Math.sin(q.yaw || 0)) > .7, w = rot ? info.d : info.w, d = rot ? info.w : info.d;
            solids.push(N3.box(q.x, 0, q.z, w, q.kind === 'phone' ? .1 : info.h, d, q.kind));
        }
        solids.push(N3.box(-HOUSE.w / 2, 0, 0, .3, HOUSE.h, HOUSE.d, 'wall'), N3.box(HOUSE.w / 2, 0, 0, .3, HOUSE.h, HOUSE.d, 'wall'));
        solids.push(N3.box(0, 0, -HOUSE.d / 2, HOUSE.w, HOUSE.h, .3, 'wall'), N3.box(-4.2, 0, HOUSE.d / 2, 3.6, HOUSE.h, .3, 'wall'), N3.box(4.2, 0, HOUSE.d / 2, 3.6, HOUSE.h, .3, 'wall'));

        /* ------------------------------------------------------------------ meshes */
        const part = (o, x, y, z, sx, sy, sz, col, top) => R.box(o.x + x, y, o.z + z, sx, sy, sz, col, o.yaw || 0, top ? [col, col, col, top, top, col] : null);
        function drawObject(o) {
            const q = INFO[o.kind] || { h: .6, w: .6, d: .6, col: [150, 150, 150] };
            const wood = [132, 94, 58], dark = [52, 54, 62], metal = [176, 184, 190];
            if (o.kind === 'fridge') { part(o, 0, 0, 0, q.w, q.h, q.d, q.col); part(o, 0, .95, .42, .7, .05, .04, metal); part(o, .3, 1.3, .42, .05, .3, .04, dark); }
            else if (o.kind === 'stove') { part(o, 0, 0, 0, q.w, q.h, q.d, q.col); for (const [bx, bz] of [[-.25, -.16], [.25, -.16], [-.25, .18], [.25, .18]]) { R.prism(o.x + bx, q.h, o.z + bz, .13, .02, 8, dark); } part(o, 0, .1, .36, .55, .22, .03, [40, 40, 44]); }
            else if (o.kind === 'bed') { part(o, 0, 0, 0, q.w, .3, q.d, wood); part(o, 0, .3, 0, q.w - .1, .22, q.d - .1, [72, 96, 160]); part(o, 0, .52, -.65, 1.2, .14, .4, [230, 232, 236]); part(o, 0, .3, -1.02, q.w, .55, .12, wood); }
            else if (o.kind === 'sofa') { part(o, 0, 0, 0, q.w, .38, q.d, q.col); part(o, 0, .38, .32, q.w, .42, .2, q.col); part(o, -q.w / 2 + .08, .38, 0, .16, .34, q.d, q.col); part(o, q.w / 2 - .08, .38, 0, .16, .34, q.d, q.col); }
            else if (o.kind === 'tv') { part(o, 0, 0, 0, q.w, .5, q.d, wood); part(o, 0, .5, 0, q.w, .8, .12, [30, 32, 38]); part(o, 0, .56, -.07, q.w - .14, .58, .02, [80, 150, 210]); }
            else if (o.kind === 'table') { part(o, 0, .68, 0, q.w, .1, q.d, q.col); for (const [lx, lz] of [[-.7, -.35], [.7, -.35], [-.7, .35], [.7, .35]]) part(o, lx, 0, lz, .1, .68, .1, wood); }
            else if (o.kind === 'bookshelf') { part(o, 0, 0, 0, q.w, q.h, q.d, q.col); for (let i = 0; i < 3; i++) { part(o, 0, .25 + i * .6, .1, q.w - .08, .05, q.d - .3, wood); for (let j = 0; j < 5; j++) R.box(o.x + .05, .3 + i * .6, o.z - .5 + j * .24, .1, .22, .18, [[200, 70, 70], [70, 120, 200], [230, 200, 90], [110, 180, 110], [180, 120, 200]][(i * 5 + j) % 5], o.yaw); } }
            else if (o.kind === 'shower') { part(o, 0, 0, 0, q.w, .12, q.d, [190, 196, 200]); part(o, 0, .12, -q.d / 2 + .04, q.w, 1.9, .06, [120, 180, 200]); part(o, -q.w / 2 + .04, .12, 0, .06, 1.9, q.d, [120, 180, 200]); R.limb([o.x, 2.1, o.z], [o.x + .25, 1.75, o.z], .03, .03, metal, 5); }
            else if (o.kind === 'toilet') { part(o, 0, 0, .1, q.w, .45, q.d, q.col); part(o, 0, .45, .1, .44, .1, .5, [240, 244, 246]); part(o, 0, .45, -.28, q.w, .45, .22, q.col); }
            else if (o.kind === 'phone') { part(o, 0, .78, 0, .28, .04, .2, dark); part(o, 0, .8, 0, .2, .03, .12, [90, 200, 150]); }
        }
        function drawRoom() {
            R.floor(-HOUSE.w / 2, -HOUSE.d / 2, HOUSE.w / 2, HOUSE.d / 2, 0, [128, 116, 100], [142, 129, 111], 1.6);
            const wall = [86, 92, 108], trim = [178, 160, 132], h = HOUSE.h;
            R.box(-HOUSE.w / 2, 0, 0, .24, h, HOUSE.d, wall, 0, [wall, wall, wall, wall, wall, wall]);
            R.box(HOUSE.w / 2, 0, 0, .24, h, HOUSE.d, wall);
            R.box(0, 0, -HOUSE.d / 2, HOUSE.w, h, .24, wall);
            R.box(-4.2, 0, HOUSE.d / 2, 3.6, h, .24, wall);
            R.box(4.2, 0, HOUSE.d / 2, 3.6, h, .24, wall);
            R.box(0, 2.25, HOUSE.d / 2, 1.6, .55, .24, wall);
            R.box(-3.1, .35, -HOUSE.d / 2 + .13, 1.8, 1.25, .05, [120, 170, 210]);
            R.box(-3.1, .35, -HOUSE.d / 2 + .13, 1.9, .08, .1, trim);
            R.box(-HOUSE.w / 2 + .14, .02, 0, .04, .22, HOUSE.d - .4, trim);
            R.box(HOUSE.w / 2 - .14, .02, 0, .04, .22, HOUSE.d - .4, trim);
            // a small rug and ceiling lamp
            R.floor(-2.4, -1.4, 2.4, 1.6, .012, [150, 96, 92], [136, 86, 84], 1.2);
            R.limb([0, 2.5, 0], [0, 2.78, 0], .012, .012, [40, 40, 44], 4); R.sphere(0, 2.5, 0, .16, [250, 226, 160], 4, 7);
        }
        function drawActors(dt) {
            const ctrl = AL.char(G, s.controlled);
            for (const c of s.chars) {
                const a = actorFor(c), busy = c.act && (c.act.id === 'sleep' || c.act.id === 'nap' || c.act.id === 'shower' || c.act.id === 'work');
                if (busy) { a.hide = true; continue; }
                a.hide = false;
                if (c.id !== s.controlled) {
                    let tx = c.pos.x, tz = c.pos.z, speed = 0;
                    if (c.act && c.act.obj) { const ob = AL.object(G, c.act.obj); if (ob) { const dx = ob.x - c.pos.x, dz = ob.z - c.pos.z, dd = Math.hypot(dx, dz); if (dd > 1.0) { tx = ob.x; tz = ob.z; speed = 1.8; } } }
                    if (!c.act) { const w = c.id * 1.7; tx = c.pos.x + Math.sin(rt.t * .25 + w) * .004; tz = c.pos.z + Math.cos(rt.t * .19 + w) * .003; speed = 1; }
                    if (speed) {
                        const dx = tx - c.pos.x, dz = tz - c.pos.z, d = Math.hypot(dx, dz) || 1, st = Math.min(d, speed * 1.6 * dt);
                        c.pos.x += dx / d * st; c.pos.z += dz / d * st; c.pos.yaw = Math.atan2(dx, dz); c.pos.moving = true;
                    } else c.pos.moving = false;
                }
                c.pos.x = clamp(c.pos.x, -HOUSE.w / 2 + .6, HOUSE.w / 2 - .6); c.pos.z = clamp(c.pos.z, -HOUSE.d / 2 + .6, HOUSE.d / 2 - .6);
                a.x = c.pos.x; a.z = c.pos.z; a.y = 0; a.yaw = c.pos.yaw;
                a.update(dt, { speed: c.pos.moving ? 2.2 : 0, grounded: true, yaw: c.pos.yaw, mood: c.emotion === 'sad' || c.emotion === 'lonely' ? 'sad' : 'onduty', energy: c.needs.energy / 100 });
                An.draw(R, a, { lod: 0 });
                const p = R.project(c.pos.x, 1.78, c.pos.z);
                if (p && p[2] < 14) rt.labels.push({ x: p[0], y: p[1], name: c.name.split(' ')[0], me: c.id === s.controlled, act: c.id === s.controlled && c.act ? c.act.label + ' ' + Math.round(c.act.t / c.act.dur * 100) + '%' : '' });
            }
            if (ctrl && ctrl.act && (ctrl.act.id === 'sleep' || ctrl.act.id === 'nap')) rt.labels.push({ x: W / 2, y: H / 2 - 20, name: '', zzz: true });
        }

        /* ------------------------------------------------------------------ player */
        const body = { x: 0, y: 0, z: 0, r: .28, h: 1.55, vx: 0, vy: 0, vz: 0 };
        const K = k => !!(gKeys && gKeys[k]); let gKeys = {};
        function nearest() {
            const c = AL.char(G, s.controlled); let bo = null, bd = 1.75, bc = null, bcd = 1.55;
            for (const ob of s.objects) { const d = Math.hypot(ob.x - c.pos.x, ob.z - c.pos.z); if (d < bd) { bd = d; bo = ob; } }
            for (const q of s.chars) if (q.id !== c.id && q.stage !== 'baby') { const d = Math.hypot(q.pos.x - c.pos.x, q.pos.z - c.pos.z); if (d < bcd) { bcd = d; bc = q; } }
            rt.near = bo; rt.nearChar = bc;
        }
        function playerMove(dt) {
            const c = AL.char(G, s.controlled); if (!c) return;
            const f = (K('up') ? 1 : 0) - (K('down') ? 1 : 0), r = (K('right') ? 1 : 0) - (K('left') ? 1 : 0);
            if (r) rt.camYaw += r * 1.9 * dt;
            if (f) {
                if (c.act && c.act.id !== 'work') { G.api.cancel(c.id); }
                body.x = c.pos.x; body.z = c.pos.z; body.vx = Math.sin(rt.camYaw) * f * 2.5 * dt; body.vz = Math.cos(rt.camYaw) * f * 2.5 * dt; body.vy = 0;
                N3.collide(solids, body, .2); c.pos.x = body.x; c.pos.z = body.z; c.pos.yaw = Math.atan2(body.vx, body.vz); c.pos.moving = true;
            } else c.pos.moving = false;
        }
        function interact() {
            const c = AL.char(G, s.controlled);
            if (rt.near) {
                const act = INTERACT[rt.near.kind]; if (!act) return;
                const res = G.api.order(c.id, act); say(res.msg, 160); return;
            }
            if (rt.nearChar) { rt.socialFor = rt.nearChar.id; rt.menu = { tab: 0, sel: 0, social: true }; return; }
            rt.menu = rt.menu || { tab: 0, sel: 0 };
        }
        function menuStep() {
            const m = rt.menu; if (!m) return;
            if (m.social) {
                const list = Object.keys(AL.SOCIAL).filter(k => { const sp = AL.SOCIAL[k]; const c = AL.char(G, s.controlled); return !sp.minStage || AL.STAGES.findIndex(x => x.id === c.stage) >= AL.STAGES.findIndex(x => x.id === sp.minStage); });
                if (K('up')) m.sel = (m.sel + list.length - 1) % list.length;
                if (K('down')) m.sel = (m.sel + 1) % list.length;
                if (K('z')) { const r = G.api.social(s.controlled, rt.socialFor, list[m.sel]); say(r.msg, 200); rt.menu = null; rt.socialFor = null; }
                if (K('x')) { rt.menu = null; rt.socialFor = null; }
                m.list = list; return;
            }
            if (K('left')) { m.tab = (m.tab + 3) % 4; m.sel = 0; }
            if (K('right')) { m.tab = (m.tab + 1) % 4; m.sel = 0; }
            const n = s.chars.length;
            if (K('up')) m.sel = (m.sel + n - 1) % n;
            if (K('down')) m.sel = (m.sel + 1) % n;
            if (K('z') && m.tab === 0) { const c = s.chars[m.sel]; const r = G.api.switchTo(c.id); say(r.msg, 120); rt.menu = null; }
            if (K('x')) rt.menu = null;
        }
        /* ------------------------------------------------------------------ draw */
        let g2d = null;
        function drawHUD() {
            const c = AL.char(G, s.controlled);
            g2d.fillStyle = 'rgba(12,14,22,.82)'; g2d.fillRect(0, 0, W, 18);
            text(g2d, 'ARTIFICIAL LIFE', 5, 12, '#ffd76a', 9);
            text(g2d, 'Day ' + s.day + '  ' + fmtTime(s.hour, s.min), W / 2, 12, '#dfe4f0', 8, 'center');
            text(g2d, AL.money(s.funds), W - 5, 12, '#9fe08a', 8, 'right');
            g2d.fillStyle = 'rgba(12,14,22,.88)'; g2d.fillRect(0, H - 52, W, 52);
            text(g2d, c.name + '  ' + (AL.stageName(c.stage)) + '  ' + c.emotion.toUpperCase(), 5, H - 40, '#ffe27a', 8);
            text(g2d, c.job ? AL.CAREERS[c.job.id].name + ' L' + c.job.level : 'No job', W - 5, H - 40, '#b8c4d8', 7, 'right');
            for (let i = 0; i < 6; i++) {
                const k = AL.NEEDS[i], v = c.needs[k], x = 5 + (i % 3) * 105, y = H - 28 + Math.floor(i / 3) * 13;
                text(g2d, AL.NEED_NAMES[k], x, y + 5, '#aab4c8', 6);
                g2d.fillStyle = '#2a2e3c'; g2d.fillRect(x + 34, y, 63, 6);
                g2d.fillStyle = AL.needColor(v); g2d.fillRect(x + 34, y, Math.round(63 * v / 100), 6);
                text(g2d, Math.round(v), x + 100, y + 5, '#dfe4f0', 6);
            }
            if (c.act) {
                const p = c.act.t / c.act.dur; g2d.fillStyle = '#2a2e3c'; g2d.fillRect(5, H - 4, 200, 3); g2d.fillStyle = '#ffd76a'; g2d.fillRect(5, H - 4, 200 * clamp(p, 0, 1), 3);
                text(g2d, c.act.label, 210, H - 2, '#ffe27a', 6);
            } else if (rt.near) {
                const act = INTERACT[rt.near.kind]; if (act) text(g2d, 'Z  ' + AL.ACTIONS[act].name + '  (' + AL.objectName(rt.near.kind) + ')', 5, H - 4, '#8be0a0', 7);
            } else if (rt.nearChar) text(g2d, 'Z  Talk to ' + rt.nearChar.name, 5, H - 4, '#8be0a0', 7);
            else text(g2d, 'X  household menu   C  fast-forward', 5, H - 4, '#6f7890', 6);
            if (rt.msgT > 0) { const lines = wrap(rt.msg, 52); g2d.fillStyle = 'rgba(12,14,22,.9)'; g2d.fillRect(6, 20, W - 12, 4 + lines.length * 10); lines.forEach((l, i) => text(g2d, l, 10, 30 + i * 10, '#f0e6c8', 7)); }
        }
        function drawMenu() {
            const m = rt.menu; if (!m) return;
            g2d.fillStyle = 'rgba(8,10,18,.94)'; g2d.fillRect(8, 22, W - 16, H - 80);
            const c = AL.char(G, s.controlled);
            if (m.social) {
                const b = AL.char(G, rt.socialFor);
                text(g2d, 'TIME WITH ' + (b ? b.name.toUpperCase() : ''), W / 2, 38, '#ffd76a', 9, 'center');
                const list = m.list || Object.keys(AL.SOCIAL);
                list.forEach((k, i) => { const y = 54 + i * 13; if (i === m.sel) { g2d.fillStyle = '#3a3560'; g2d.fillRect(18, y - 9, W - 36, 12); } text(g2d, AL.SOCIAL[k].name, 26, y, i === m.sel ? '#fff' : '#c8cede', 8); });
                text(g2d, 'Up/Down choose   Z do it   X back', W / 2, H - 64, '#7f88a0', 7, 'center'); return;
            }
            TAB.forEach((t, i) => text(g2d, (i === m.tab ? '> ' : '') + t, 18 + i * 72, 38, i === m.tab ? '#ffd76a' : '#818aa0', 7));
            g2d.fillStyle = '#2a2e42'; g2d.fillRect(16, 42, W - 32, 1);
            if (m.tab === 0) {
                s.chars.forEach((q, i) => {
                    const y = 58 + i * 19; if (i === m.sel) { g2d.fillStyle = '#343a5c'; g2d.fillRect(16, y - 12, W - 32, 18); }
                    text(g2d, q.name, 22, y, q.id === s.controlled ? '#ffe27a' : '#e4e8f2', 8);
                    text(g2d, (AL.stageName(q.stage) + '  ' + q.emotion + '  ' + Math.round(q.ageDays) + 'd'), W - 24, y, '#98a2b8', 7, 'right');
                });
                text(g2d, 'Z play as this member   X close   Left/Right tab', W / 2, H - 64, '#7f88a0', 7, 'center');
            } else if (m.tab === 1) {
                const seen = new Set();
                s.chars.forEach((q, i) => {
                    const y = 58 + i * 19, rel = AL.getRel(s, s.controlled, q.id);
                    if (q.id === s.controlled) return;
                    if (i === m.sel) { g2d.fillStyle = '#343a5c'; g2d.fillRect(16, y - 12, W - 32, 18); }
                    text(g2d, q.name.split(' ')[0], 22, y, '#e4e8f2', 8);
                    text(g2d, AL.relationshipLabel(rel) + '  F' + Math.round(rel.friendship) + ' R' + Math.round(rel.romance), W - 24, y, '#98a2b8', 7, 'right');
                });
                text(g2d, 'Stand near someone and press Z to spend time together.', W / 2, H - 64, '#7f88a0', 7, 'center');
            } else if (m.tab === 2) {
                s.chars.forEach((q, i) => {
                    const y = 58 + i * 19; if (i === m.sel) { g2d.fillStyle = '#343a5c'; g2d.fillRect(16, y - 12, W - 32, 18); }
                    text(g2d, q.name, 22, y, '#e4e8f2', 8);
                    text(g2d, q.job ? AL.CAREERS[q.job.id].name + ' L' + q.job.level + '  ' + (AL.onShift(s, q.job.id) ? 'ON SHIFT' : 'off') : '—', W - 24, y, q.job ? '#9fe08a' : '#6f7890', 7, 'right');
                });
                text(g2d, 'Work actions run during a career shift (9 AM – 1 PM).', W / 2, H - 64, '#7f88a0', 7, 'center');
            } else {
                const mem = s.memories.filter(x => x.who === s.controlled).slice(-6).reverse();
                mem.forEach((q, i) => text(g2d, 'Day ' + (1 + Math.floor(q.t / 1440)) + '  ' + q.text, 20, 58 + i * 17, '#dfe4f0', 7));
                if (!mem.length) text(g2d, 'No memories yet.', W / 2, 80, '#818aa0', 8, 'center');
                text(g2d, 'X close', W / 2, H - 64, '#7f88a0', 7, 'center');
            }
        }
        /* ------------------------------------------------------------------ loop */
        const api = {
            step: keys => {
                gKeys = keys || {}; rt.t += 1 / 60;
                const pressed = k => keys && keys[k] && !rt.prev[k];
                if (rt.menu) { if (pressed('up') || pressed('down') || pressed('left') || pressed('right') || pressed('z') || pressed('x')) menuStep(); }
                else {
                    playerMove(1 / 60);
                    if (pressed('z')) interact();
                    if (pressed('x')) rt.menu = { tab: 0, sel: 0 };
                }
                rt.prev = Object.assign({}, { up: !!(keys && keys.up), down: !!(keys && keys.down), left: !!(keys && keys.left), right: !!(keys && keys.right), z: !!(keys && keys.z), x: !!(keys && keys.x) });
                nearest();
                const rate = K('c') ? 20 : 6; rt.acc += rate / 60;
                let n = Math.floor(rt.acc); if (n > 0) { rt.acc -= n; AL.step(G, Math.min(n, 6)); }
                if (rt.msgT > 0) rt.msgT--;
            },
            draw: ctx => {
                g2d = ctx;
                const c = AL.char(G, s.controlled);
                const cam = { x: clamp(c.pos.x - Math.sin(rt.camYaw) * rt.dist, -HOUSE.w / 2 + .5, HOUSE.w / 2 - .5), y: 1.85, z: clamp(c.pos.z - Math.cos(rt.camYaw) * rt.dist, -HOUSE.d / 2 + .5, HOUSE.d / 2 - .5), yaw: rt.camYaw, pitch: rt.pitch, fov: 1.08 };
                R.begin(cam, { top: [34, 38, 54], bottom: [76, 82, 98], fogNear: 16, fogFar: 40, fog: [70, 74, 88], ambient: .62 });
                drawRoom();
                for (const ob of s.objects) drawObject(ob);
                rt.labels.length = 0;
                drawActors(1 / 60);
                R.end(ctx);
                for (const L of rt.labels) {
                    if (L.zzz) { text(g2d, 'Zzz', L.x, L.y, '#cfd8ff', 14, 'center'); continue; }
                    text(g2d, L.name, L.x, L.y, L.me ? '#ffe27a' : '#e8e8f0', 7, 'center');
                    if (L.act) text(g2d, L.act, L.x, L.y - 10, '#ffe27a', 7, 'center');
                }
                drawHUD(); drawMenu();
            },
            G, rt, s
        };
        G.draw = api.draw; G.step = api.step;
        return api;
    };
    if (typeof module !== 'undefined' && module.exports) module.exports = A.alife; else root.NRLifeAL = A.alife;
})(typeof self !== 'undefined' ? self : this);
