/* nr3d_frontier_play.js - the studio player for FRONTIER (the western shooter that ships as N64 / PlayStation ROMs, engine/w3soft mode 4).
 * It plays the SAME data the ROM is built from (kit/nr3d_frontier.js: world boxes, people, dialogue trees, quests, factions, weapons, enemies), so
 * everything you edit in the Frontier tab can be walked, talked through and shot at before you export. Feel and rules follow the C engine:
 * revolver / repeater / shotgun, dialogue effects (reputation, money, quests, ammo, healing, duel, bounty), kill / fetch / duel quests, a bounty
 * the law collects on, mountable horses. It is a preview of the data, not the ROM: timing and graphics are the studio's, not the console's.
 * Keys: Up/Down walk, Left/Right turn, hold C run, Z fire (in dialogue: choose), X talk / reload (in dialogue: leave), E mount / dismount, Q next weapon.
 * g = A.create('frontier3d', cfg, {seed}); g.step(keys); g.draw(ctx); g.s = state. */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require !== 'undefined';
    const A = isNode ? require('./nrarcade.js') : root.NRArcade, N3 = isNode ? require('./nr3d.js') : root.NR3D, F = isNode ? require('./nr3d_frontier.js') : root.NRFrontier;
    const W = A.W, H = A.H, clamp = (v, a, b) => v < a ? a : v > b ? b : v, rng = seed => { let s = (seed >>> 0) || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };
    const DEF = { title: 'Frontier', health: 100, difficulty: 1, color: '#d89a4a', color2: '#f2e0b0' };
    A.DEFAULTS.frontier3d = DEF;
    A.MODES.frontier3d = { name: 'Frontier (3rd-person western: factions, dialogue, quests, duels)', controls: 'Up/Down walk, Left/Right turn, hold C run, Z fire / choose, X talk / reload, E mount horse, Q next weapon', genres: ['western'] };
    A.frontier3d = (cfg, o) => {
        const C = Object.assign({}, DEF, cfg), D = F.data(C), r = rng((o && o.seed) || 7), Wd = F.world((o && o.seed) || 7, C), solid = Wd.S.filter(b => b.y1 - b.y0 > .5 || b.y0 > 0), WP = (C.data && C.data.WEAPONS) || F.WEAPONS, EN = (C.data && C.data.ENEMIES) || F.ENEMIES, EF = (C.data && C.data.ENEMY_FACTION) || F.ENEMY_FACTION;
        const s = { status: 'play', t: 0, x: Wd.spawn.x, z: Wd.spawn.z, yaw: Wd.spawn.yaw || 0, hp: C.health, maxHp: C.health, money: 20, bounty: 0, rep: D.FACTIONS.map(() => 0), quests: D.QUESTS.map(() => 0), prog: D.QUESTS.map(() => 0), wi: 0, weapons: WP.map(w => ({ mag: w.mag, res: w.reserve })), fireT: 0, rel: 0, mounted: -1, talk: null, msg: '', msgT: 0, kills: 0, flash: 0, hit: 0, last: {}, en: [], pick: [], crates: 0, duel: null };
        const flat = []; Wd.ents.forEach((e, i) => { if (e.type <= 3) { const T = EN[e.type] || EN[0]; s.en.push({ type: e.type, x: e.x, z: e.z, yaw: 0, hp: T.hp, cd: 30 + (r() * 60 | 0), dead: 0, dt: 0, aware: 0, home: { x: e.x, z: e.z } }); } else if (e.type === 8) flat.push({ i: e.flags, x: e.x, z: e.z }); else s.pick.push({ k: e.type === 5 ? 'health' : e.type === 6 ? 'ammo' : 'crate', x: e.x, z: e.z, y: e.y || 0 }); });
        s.npcs = D.NPCS.map((n, i) => ({ n, i, x: n.x, z: n.z, hostile: false, hp: 60, dead: 0, cd: 40, yaw: 0 }));
        const say = (m, t) => { s.msg = m; s.msgT = t || 120; }, edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        const standing = f => s.rep[f] >= 20 ? 'ALLY' : s.rep[f] >= 5 ? 'FRIEND' : s.rep[f] <= -20 ? 'HATED' : s.rep[f] <= -5 ? 'WARY' : 'NEUTRAL';
        const hurt = d => { s.hp = Math.max(0, s.hp - d); s.flash = 14; if (s.hp <= 0) s.status = 'dead'; };
        const wallAt = (x, z, rad) => solid.find(b => x > b.x0 - rad && x < b.x1 + rad && z > b.z0 - rad && z < b.z1 + rad && b.y0 < 1.5);
        const move = (ent, dx, dz, rad) => { if (!wallAt(ent.x + dx, ent.z, rad)) ent.x += dx; if (!wallAt(ent.x, ent.z + dz, rad)) ent.z += dz; ent.x = clamp(ent.x, -Wd.half + 1, Wd.half - 1); ent.z = clamp(ent.z, -Wd.half + 1, Wd.half - 1); };
        const los = (x0, z0, x1, z1) => { const n = Math.ceil(Math.hypot(x1 - x0, z1 - z0) / .8); for (let i = 1; i < n; i++) { const t = i / n, bx = x0 + (x1 - x0) * t, bz = z0 + (z1 - z0) * t; const b = solid.find(q => bx > q.x0 && bx < q.x1 && bz > q.z0 && bz < q.z1 && q.y1 > 1.2 && q.y0 < 1.2); if (b) return false; } return true; };
        const killed = (type, hostileNpc) => { s.kills++; const f = EF[type] == null ? 1 : EF[type]; if (!hostileNpc) s.rep[f] = (s.rep[f] || 0) + (f === 0 ? -1 : 0); D.QUESTS.forEach((q, i) => { if (s.quests[i] === 1 && q.type === 0 && q.tg === f) s.prog[i]++; }); if (EF[type] === 0) s.bounty += 10; };
        const questDone = i => { const q = D.QUESTS[i]; return s.quests[i] === 1 && (q.type === 3 ? s.prog[i] >= 1 : s.prog[i] >= q.count); };
        const apply = op => {
            const a1 = op.a1 || 0, a2 = op.a2 || 0; let ended = true, msg = '';
            if (op.rf != null && op.rf !== 255) s.rep[op.rf] = (s.rep[op.rf] || 0) + (op.rv || 0);
            switch (op.eff | 0) {
                case 1: s.rep[a1] = (s.rep[a1] || 0) + (a2 > 127 ? a2 - 256 : a2); msg = D.FACTIONS[a1] + ' ' + standing(a1); break;
                case 2: s.money += a1 * 5; msg = '+$' + a1 * 5; break;
                case 3: if (s.money >= a1 * 5) { s.money -= a1 * 5; msg = '-$' + a1 * 5; } else { msg = 'NOT ENOUGH MONEY'; ended = true; } break;
                case 4: if (!s.quests[a1]) { s.quests[a1] = 1; s.prog[a1] = 0; msg = 'QUEST: ' + D.QUESTS[a1].n; } break;
                case 5: { let did = false; D.QUESTS.forEach((q, i) => { if (!did && s.talk && s.talk.npc.n.q === i && questDone(i)) { s.quests[i] = 2; s.money += q.reward * 5; if (q.rf != null && q.rf !== 255) s.rep[q.rf] += q.rd; msg = 'DONE: ' + q.n + ' +$' + q.reward * 5; did = true; } }); if (!did) msg = 'NOT DONE YET'; break; }
                case 6: if (s.money >= a1 * 5) { s.money -= a1 * 5; s.weapons.forEach((w, i) => { w.res += a2; }); msg = 'AMMO +' + a2; } else msg = 'NOT ENOUGH MONEY'; break;
                case 7: if (s.money >= a1 * 5) { if (s.hp >= s.maxHp) msg = 'ALREADY HEALTHY'; else { s.money -= a1 * 5; s.hp = Math.min(s.maxHp, s.hp + a2); msg = 'HEALED'; } } else msg = 'NOT ENOUGH MONEY'; break;
                case 8: { const n = s.talk && s.talk.npc; if (n) { s.duel = { npc: n, t: 180, q: a1 }; msg = 'DRAW IN 3...'; } break; }
                case 9: if (s.bounty <= 0) msg = 'NO BOUNTY'; else if (s.money >= s.bounty) { s.money -= s.bounty; s.bounty = 0; msg = 'BOUNTY PAID'; } else msg = 'NOT ENOUGH MONEY'; break;
                default: break;
            }
            if (msg) say(msg, 150); return op.next != null && op.next !== 255 ? op.next : -1;
        };
        const openTalk = n => { const active = n.n.q != null && n.n.q !== 255 && s.quests[n.n.q] >= 1; let d = n.n.d; if (active && n.n.d2 != null && n.n.d2 !== 255) d = n.n.d2; if (d == null || d === 255) { say(n.n.n + ': ...', 80); return; } s.talk = { npc: n, d, sel: 0 }; };
        const fire = () => {
            const w = s.weapons[s.wi], sp = WP[s.wi]; if (s.fireT > 0 || s.rel > 0) return; if (w.mag <= 0) { reload(); return; } w.mag--; s.fireT = sp.rate; s.recoil = 8;
            const targets = s.en.filter(e => !e.dead).map(e => ({ e, x: e.x, z: e.z, kind: 'en' })).concat(s.npcs.filter(n => n.hostile && !n.dead).map(n => ({ n, x: n.x, z: n.z, kind: 'npc' })));
            for (let p = 0; p < (sp.pellets || 1); p++) { const sprd = (sp.spread || 0) * (r() - .5) * .035; let best = null, bd = 1e9; for (const t of targets) { const dx = t.x - s.x, dz = t.z - s.z, d = Math.hypot(dx, dz), a = Math.atan2(dx, dz) - s.yaw - sprd; let da = Math.atan2(Math.sin(a), Math.cos(a)); if (Math.abs(da) * d < .7 && d < 60 && d < bd && los(s.x, s.z, t.x, t.z)) { bd = d; best = t; } }
                if (best) { s.hit = 8; if (best.kind === 'en') { best.e.hp -= sp.dmg; best.e.aware = 1; if (best.e.hp <= 0) { best.e.dead = 1; killed(best.e.type); } } else { best.n.hp -= sp.dmg; if (best.n.hp <= 0) { best.n.dead = 1; s.rep[best.n.n.f] -= 10; s.bounty += 25; say('YOU KILLED ' + best.n.n.n, 120); } } } }
            if (s.weapons[s.wi].mag <= 0) reload();
        };
        const reload = () => { const w = s.weapons[s.wi], sp = WP[s.wi]; if (s.rel > 0 || w.res <= 0 || w.mag >= sp.mag) return; s.rel = sp.reload; };
        s.step = k => {
            if (s.status !== 'play') return; const dt = 1 / 60; s.t += dt; s.msgT = Math.max(0, s.msgT - 1); s.flash = Math.max(0, s.flash - 1); s.hit = Math.max(0, s.hit - 1); s.fireT = Math.max(0, s.fireT - 1); s.recoil = Math.max(0, (s.recoil || 0) - 1);
            if (s.rel > 0 && --s.rel === 0) { const w = s.weapons[s.wi], n = Math.min(WP[s.wi].mag - w.mag, w.res); w.mag += n; w.res -= n; }
            const U = !!k.ArrowUp, Dn = !!k.ArrowDown, L = !!k.ArrowLeft, R = !!k.ArrowRight;
            if (s.talk) { const d = D.DIALOGUES[s.talk.d], opts = (d && d.o) || []; if (edge(k, 'ArrowUp') && s.talk.sel > 0) s.talk.sel--; if (edge(k, 'ArrowDown') && s.talk.sel < opts.length - 1) s.talk.sel++; if (edge(k, 'x')) s.talk = null; else if (edge(k, 'z')) { const nx = apply(opts[s.talk.sel]); if (nx >= 0 && D.DIALOGUES[nx]) s.talk = { npc: s.talk.npc, d: nx, sel: 0 }; else if (!s.duel) s.talk = null; else s.talk = null; } return; }
            if (edge(k, 'q')) { s.wi = (s.wi + 1) % s.weapons.length; s.rel = 0; say(WP[s.wi].name, 60); }
            if (edge(k, 'e')) { if (s.mounted >= 0) { s.mounted = -1; say('DISMOUNTED', 50); } else { const h = s.npcs.find(n => n.n.kind === 4 && Math.hypot(n.x - s.x, n.z - s.z) < 3); if (h) { s.mounted = h.i; say('MOUNTED', 50); } } }
            if (edge(k, 'x')) { let best = null, bd = 3; for (const n of s.npcs) { if (n.dead || n.n.kind === 4 || n.hostile) continue; const d = Math.hypot(n.x - s.x, n.z - s.z); if (d < bd) { bd = d; best = n; } } if (best && s.mounted < 0) openTalk(best); else reload(); }
            if (k.z) { if (!s.zHeld) fire(); s.zHeld = true; } else s.zHeld = false;
            const run = k.c ? 1.5 : 1, sp = (s.mounted >= 0 ? 8.5 : 4.2) * run; s.yaw += ((R ? 1 : 0) - (L ? 1 : 0)) * 2.1 * dt; const fw = (U ? 1 : 0) - (Dn ? 1 : 0);
            move(s, Math.sin(s.yaw) * fw * sp * dt, Math.cos(s.yaw) * fw * sp * dt, .5); s.bob = (s.bob || 0) + Math.abs(fw) * sp * dt * 1.4; if (s.mounted >= 0) { const h = s.npcs[s.mounted]; if (h) { h.x = s.x; h.z = s.z; h.yaw = s.yaw; } }
            for (const pk of s.pick) { if (pk.got || Math.hypot(pk.x - s.x, pk.z - s.z) > 1.5) continue; if (pk.k === 'health' && s.hp < s.maxHp) { s.hp = Math.min(s.maxHp, s.hp + 30); pk.got = 1; say('+HEALTH', 60); } else if (pk.k === 'ammo') { s.weapons.forEach((w, i) => { w.res += Math.ceil(WP[i].mag * 1.5); }); pk.got = 1; say('+AMMO', 60); } else if (pk.k === 'crate') { pk.got = 1; s.crates++; D.QUESTS.forEach((q, i) => { if (s.quests[i] === 1 && q.type === 1) s.prog[i]++; }); say('SUPPLY CRATE', 70); } }
            s.pick = s.pick.filter(p => !p.got);
            /* duel: NPC draws after the countdown; win by shooting first */
            if (s.duel) { const dd = s.duel, n = dd.npc; if (--dd.t === 0) { n.hostile = true; say('DRAW!', 60); } if (dd.t < 0 && n.dead) { D.QUESTS.forEach((q, i) => { if (s.quests[i] === 1 && q.type === 3) s.prog[i] = 1; }); s.duel = null; say('YOU WON THE DUEL', 120); } }
            /* enemies and hostile people */
            const shooters = s.en.filter(e => !e.dead).map(e => ({ o: e, T: EN[e.type] || EN[0], en: true })).concat(s.npcs.filter(n => n.hostile && !n.dead).map(n => ({ o: n, T: EN[3] || EN[0], en: false })));
            for (const q of shooters) { const e = q.o, T = q.T, dx = s.x - e.x, dz = s.z - e.z, d = Math.hypot(dx, dz); e.yaw = Math.atan2(dx, dz); const near = d < (T.range || 16) * 1.4 && los(e.x, e.z, s.x, s.z); if (q.en && !e.aware && d < 22 && near) e.aware = 1; if (!q.en) e.aware = 1;
                if (e.aware) { if (d > (T.range || 16) * .7 || !near) move(e, dx / d * (T.spd || 40) / 14 * dt, dz / d * (T.spd || 40) / 14 * dt, .5); if (near && --e.cd <= 0) { e.cd = T.cd || 50; const shots = T.burst || 1; for (let i = 0; i < shots; i++) if (r() < clamp(.85 - (T.acc || 8) * .04 - d * .01, .08, .8)) hurt(Math.max(1, Math.round((T.dmg || 7) * C.difficulty))); } } }
            for (const e of s.en) if (e.dead) e.dt++;
            if (s.bounty > 0 && s.rep[0] <= -10 && r() < .0006) { const dp = s.npcs.find(n => n.n.kind === 1 && !n.dead && !n.hostile); if (dp) { dp.hostile = true; say('THE LAW WANTS YOUR BOUNTY!', 140); } }
        };
        const R3 = N3.create(W, H); R3.fx = true; R3.sun = true;
        const person = (x, z, yaw, col, scale, dead, hat) => { const sc = scale || 1; if (dead) { R3.box(x, 0, z, 1.6 * sc, .3, .5 * sc, col, yaw); return; } R3.shadow && R3.shadow(x, .02, z, .6); R3.box(x, 0, z, .3 * sc, .8 * sc, .22 * sc, [60, 50, 44], yaw); R3.box(x, .8 * sc, z, .55 * sc, .75 * sc, .3 * sc, col, yaw); R3.sphere(x, 1.7 * sc, z, .2 * sc, [220, 180, 140], 2, 5); if (hat) R3.box(x, 1.82 * sc, z, .5 * sc, .08, .5 * sc, hat, yaw); };
        s.draw = g => {
            const eye = 1.6 + (s.mounted >= 0 ? .7 : 0) + Math.sin(s.bob || 0) * .03;
            R3.begin({ x: s.x, y: eye, z: s.z, yaw: s.yaw, pitch: 0, fov: 1.2 }, { top: [96, 150, 214], bottom: [236, 214, 170], fog: [226, 200, 160], fogNear: 40, fogFar: 150, ambient: .55 });
            R3.floor(-Wd.half - 6, -Wd.half - 6, Wd.half + 6, Wd.half + 6, 0, [196, 162, 112], [186, 152, 104], 10);
            for (const b of Wd.S) { if (Math.hypot((b.x0 + b.x1) / 2 - s.x, (b.z0 + b.z1) / 2 - s.z) > 150) continue; R3.box((b.x0 + b.x1) / 2, b.y0, (b.z0 + b.z1) / 2, b.x1 - b.x0, b.y1 - b.y0, b.z1 - b.z0, b.col, 0); }
            for (const n of s.npcs) { const k = n.n.kind, col = D.FACTIONS.length && n.n.f === 1 ? [140, 60, 50] : n.n.f === 0 ? [60, 80, 130] : [120, 100, 70]; if (k === 4) { R3.box(n.x, .5, n.z, .6, .5, 1.6, [110, 70, 40], n.yaw); R3.box(n.x, 0, n.z, .4, .6, 1.2, [70, 45, 30], n.yaw); } else person(n.x, n.z, n.yaw, n.hostile ? [170, 50, 40] : col, 1, n.dead, k === 1 ? [40, 40, 50] : k === 2 || k === 3 ? [30, 24, 20] : null); }
            for (const e of s.en) { if (e.dt > 600) continue; const T = EN[e.type] || EN[0]; person(e.x, e.z, e.yaw, T.col || [150, 90, 60], (T.scale || 100) / 100, e.dead, [30, 24, 20]); }
            for (const p of s.pick) R3.box(p.x, p.y + .15 + Math.sin(s.t * 2) * .05, p.z, .5, .3, .4, p.k === 'health' ? [235, 70, 70] : p.k === 'ammo' ? [220, 190, 70] : [150, 110, 60], s.t);
            R3.end(g);
            g.strokeStyle = s.hit > 0 ? '#ff5050' : '#fff'; g.lineWidth = 1; g.beginPath(); g.moveTo(W / 2 - 6, H / 2); g.lineTo(W / 2 + 6, H / 2); g.moveTo(W / 2, H / 2 - 6); g.lineTo(W / 2, H / 2 + 6); g.stroke();
            g.fillStyle = 'rgba(0,0,0,.45)'; g.fillRect(0, 0, W, 22); g.font = '10px monospace'; g.textAlign = 'left'; g.fillStyle = '#e84a4a'; g.fillRect(6, 7, s.hp / s.maxHp * 80, 7); g.strokeStyle = '#fff'; g.strokeRect(6, 7, 80, 7); g.fillStyle = '#ffe9a0'; g.fillText('$' + s.money, 94, 14); const w = s.weapons[s.wi]; g.textAlign = 'right'; g.fillText(WP[s.wi].name + ' ' + w.mag + '/' + w.res + (s.rel > 0 ? ' RELOAD' : ''), W - 6, 14);
            g.textAlign = 'left'; g.fillStyle = '#fff'; D.FACTIONS.forEach((f, i) => g.fillText(f + ' ' + standing(i), 6, H - 6 - (D.FACTIONS.length - 1 - i) * 11)); if (s.bounty > 0) { g.fillStyle = '#ff8a5a'; g.fillText('BOUNTY $' + s.bounty, 94, H - 6); }
            const aq = D.QUESTS.findIndex((q, i) => s.quests[i] === 1); if (aq >= 0) { const q = D.QUESTS[aq]; g.textAlign = 'right'; g.fillStyle = '#ffe14a'; g.fillText(q.n + (questDone(aq) ? ' - DONE, TURN IN' : q.type === 3 ? '' : ' ' + s.prog[aq] + '/' + q.count), W - 6, H - 6); }
            if (s.flash > 0) { g.fillStyle = 'rgba(255,40,30,' + s.flash / 40 + ')'; g.fillRect(0, 0, W, H); }
            if (s.msgT > 0 && s.msg) { g.textAlign = 'center'; g.font = 'bold 11px monospace'; g.fillStyle = '#fff'; g.fillText(s.msg, W / 2, 36); }
            if (s.talk) { const d = D.DIALOGUES[s.talk.d]; g.fillStyle = 'rgba(20,12,6,.9)'; g.fillRect(8, H - 92, W - 16, 84); g.strokeStyle = '#d8b070'; g.strokeRect(8.5, H - 91.5, W - 17, 83); g.textAlign = 'left'; g.font = '10px monospace'; g.fillStyle = '#ffd98a'; g.fillText(s.talk.npc.n.n + ':', 16, H - 78); g.fillStyle = '#fff'; g.fillText(d.t, 16, H - 65); (d.o || []).forEach((o, i) => { g.fillStyle = i === s.talk.sel ? '#ffe14a' : '#cbb89a'; g.fillText((i === s.talk.sel ? '> ' : '  ') + o.l, 22, H - 48 + i * 12); }); }
            if (s.status === 'dead') { g.fillStyle = 'rgba(0,0,0,.65)'; g.fillRect(0, H / 2 - 28, W, 56); g.textAlign = 'center'; g.fillStyle = '#ff5a5a'; g.font = '18px monospace'; g.fillText('SHOT DOWN', W / 2, H / 2 + 6); }
        };
        return { s, C, step: s.step, draw: s.draw };
    };
})(typeof window !== 'undefined' ? window : globalThis);
