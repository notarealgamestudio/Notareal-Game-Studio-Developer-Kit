/* nrarcade.js (v1.1) - eight more game engines that run offline in any browser / the desktop window, and export to PC like the
 * puzzle and world engines. Every engine is a plain state machine (headless, testable): g = A.create(mode, cfg, {seed});
 * g.step(keys) once per 1/60 s, g.draw(ctx), g.s = state {status:'play'|'win'|'lose', score, lives, ...}.
 * keys: ArrowLeft/Right/Up/Down, z (A / fire), x (B), c (Y).
 * Modes: shmup, breakout, race, fps, brawler, falling, memory, sim, hoops.
 * Shapes are drawn with code so a game works the moment it is created; the Graphics tab colours (cfg.color / cfg.color2) restyle it. */
(function (root) {
    'use strict';
    const A = {}, W = 320, H = 240; A.W = W; A.H = H;
    const rng = seed => { let s = (seed >>> 0) || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v, dist = (a, b, c, d) => Math.hypot(a - c, b - d), ax = k => (k.ArrowRight ? 1 : 0) - (k.ArrowLeft ? 1 : 0), ay = k => (k.ArrowDown ? 1 : 0) - (k.ArrowUp ? 1 : 0);
    A.DEFAULTS = {
        shmup: { title: 'Star Run', lives: 3, speed: 3, fireRate: 8, waves: 6, enemyHp: 1, boss: 1, color: '#4ae8ff', color2: '#ff5a5a' },
        breakout: { title: 'Brick Smash', lives: 3, rows: 5, cols: 10, ballSpeed: 3, paddle: 48, color: '#f5c542', color2: '#4a9be8' },
        race: { title: 'Road Rush', laps: 2, laneCars: 10, maxSpeed: 200, timeLimit: 90, curves: 6, color: '#ff8a42', color2: '#4ae87a' },
        fps: { title: 'Corridor Ops', size: 16, enemies: 6, health: 100, ammo: 40, damage: 2, color: '#8b8bff', color2: '#ff5a5a' },
        brawler: { title: 'Street Brawl', lives: 3, waves: 4, enemyHp: 3, boss: 1, color: '#ffcf5a', color2: '#e84a4a' },
        falling: { title: 'Block Drop', w: 10, h: 18, startSpeed: 30, goalLines: 20, color: '#b04ae8', color2: '#4ae8ff' },
        money: { title: 'Money Stackaz', w: 10, h: 18, startSpeed: 30, goalLines: 20, color: '#ffd24a', color2: '#e84a9a' },
        maze: { title: 'Dot Dash', lives: 3, ghosts: 3, stepFrames: 9, powerFrames: 360, color: '#f5c542', color2: '#e84a8a' },
        memory: { title: 'Pair Up', pairs: 8, cols: 4, tries: 20, color: '#4ae87a', color2: '#f58a42' },
        sim: { title: 'Little Town', w: 16, h: 12, cash: 600, goalPop: 120, color: '#4ae87a', color2: '#f5c542' },
        paint: { title: 'Color Me', picture: 'house', color: '#ff7aa8', color2: '#4ae8ff' },
        military: { title: 'Task Force', mode: 'campaign', mission: 0, rounds: 10, health: 100, shield: 60, ability: 'sprint', abilityPower: 100, killstreaks: 1, streakEase: 100, perks: [], comboWindow: 26, comboScale: .2, juggleBonus: 1.6, swordLunge: 1, hitScore: 10, killScore: 100, comboScore: 15, animSpeed: 1, viewRecoil: 1, hitStop: 1, executions: 1, execScore: 250, execScoreWall: 350, execScoreGround: 300, execScoreAir: 400, execTicks: 76, execSlow: 16, execWall: 1, execGround: 1, execAir: 1, ash: 1, careerMode: 0, medalSilver: 900, medalGold: 1500, color: '#7d8a5e', color2: '#d8b25a' },
        craft: { title: 'Friendship Bracelets', threads: 5, rows: 6, perDay: 4, days: 14, cash: 40, rent: 30, goalCash: 1200, color: '#e84a8a', color2: '#f5c542' },
        hoops: { title: 'Hoop Shot', seconds: 60, goal: 12, meterSpeed: 2.2, color: '#f58a42', color2: '#ffffff' },
        combat: { title: 'Scrap Run', laps: 2, rivals: 5, hp: 100, rivalHp: 30, missiles: 3, mines: 2, gunDamage: 4, missileDamage: 18, mineDamage: 22, maxSpeed: 150, curves: 2, timeLimit: 150, difficulty: 1, color: '#4ae8ff', color2: '#ff5a5a' },
        rail: { title: 'Rail Gunner', hp: 5, mag: 6, waves: 4, bossHp: 14, civilians: .25, reticleSpeed: 3.2, difficulty: 1, color: '#ffb23a', color2: '#4ae8ff' },
        godsim: { title: 'Cosmos Keeper', pace: 25 },
        baseball: { title: 'Sandlot Slugger', innings: 3, cpuSkill: 1.2, contact: 1, power: 1, color: '#3a8a3a', color2: '#ffffff' }
    };
    A.MODES = {
        shmup: { name: 'Shoot-em-up', controls: 'D-pad move, A fire', genres: ['shmup', 'rail_shooter'] },
        breakout: { name: 'Breakout', controls: 'Left/Right paddle, A launch', genres: ['breakout'] },
        race: { name: 'Racing (pseudo-3D)', controls: 'Up gas, Down brake, Left/Right steer', genres: ['racing', 'kart_racing', 'vehicle_combat'] },
        fps: { name: 'First-person shooter', controls: 'Up/Down move, Left/Right turn, A fire', genres: ['shooter_fps', 'shooter_tps', 'rpg_linear'] },
        brawler: { name: 'Beat-em-up', controls: 'D-pad walk, A punch, B kick', genres: ['beat_em_up'] },
        falling: { name: 'Falling blocks', controls: 'Left/Right move, Up rotate, Down drop', genres: ['puzzle_falling'] },
        money: { name: 'Money Stackaz', controls: 'Left/Right move, Up rotate, Down drop', genres: ['puzzle_falling'] },
        maze: { name: 'Maze chase', controls: 'D-pad move: eat every dot, avoid the ghosts, big dots let you chase them', genres: ['minigames', 'puzzle_falling'] },
        memory: { name: 'Memory pairs', controls: 'D-pad move, A flip', genres: ['memory_puzzle', 'minigames'] },
        sim: { name: 'Town / city builder', controls: 'D-pad cursor, A build, B change building', genres: ['city_builder', 'god_sim'] },
        paint: { name: 'Coloring book', controls: 'D-pad cursor, A paint, B next colour', genres: ['coloring_book'] },
        military: { name: 'Military shooter (campaign + zombie mode)', controls: 'Up/Down move, Left/Right turn, hold Shift to strafe, Space jump, Ctrl crouch, hold F to aim/scope, Z fire, X reload, C swap weapon, V rifle butt, Up+Down grenade, Q armour ability, R killstreak reward; unarmed is a 3D fighting game: 1 Z left punch, 2 X right punch, 3 C left kick, 4 V right kick, f (Up) and d (Ctrl) in front of a button, hold Down (back) to guard, 1+2 suplex (over a man still reeling from a combo, 1+2 is the cinematic execution), b+1+3 parry. Enter opens the start menu, which holds the controls tab and the move list. A standard pad is the same game: Square 1, Triangle 2, Cross 3, Circle 4, L1 strafe, R1 crouch, L2 aim, R2 fire, L3 jump, R3 armour ability, Create killstreak, Options start menu, and the prompts switch to those names when the pad is used', genres: ['military_shooter', 'shooter_fps', 'shooter_tps'] },
        craft: { name: 'Bracelet shop (jewelry life sim)', controls: 'Z take order / tie knot, X turn away / back, C thread shop, D-pad pick threads', genres: ['crafting_sim'] },
        hoops: { name: 'Basketball shooting', controls: 'A to stop the meter, Left/Right aim', genres: ['basketball'] },
        combat: { name: 'Vehicle combat (armed vehicle combat / arcade kart racing items)', controls: 'Up gas, Down brake, Left/Right steer, hold Z machine gun, X homing missile, C drop a mine', genres: ['vehicle_combat'] },
        rail: { name: 'Rail shooter (cover rail shooter)', controls: 'Arrows aim, Z fire, hold X for cover (reloads)', genres: ['rail_shooter'] },
        godsim: { name: 'God sim (Big Bang to Singularity)', controls: 'Z tap, Up/Down pick upgrade, X buy, C next trait slot, Left/Right change trait', genres: ['god_sim'] },
        baseball: { name: 'Baseball (bat against a pitcher)', controls: 'Arrows move the bat, Z swing (time it as the ball reaches the plate)', genres: ['baseball'] }
    };
    const fillText = (g, t, x, y, c, s, al) => { g.font = (s || 10) + 'px monospace'; g.textAlign = al || 'left'; g.fillStyle = 'rgba(0,0,0,.55)'; g.fillText(t, x + 1, y + 1); g.fillStyle = c || '#fff'; g.fillText(t, x, y); };
    const hud = (g, s, C) => { fillText(g, (C.title || '').toUpperCase(), 4, 10, '#9aa', 8); fillText(g, 'SCORE ' + s.score, W - 4, 10, '#fff', 8, 'right'); if (s.lives != null) fillText(g, 'LIVES ' + s.lives, 4, H - 4, '#fff', 8); };
    const end = (g, s) => {
        if (s.status === 'play') return; g.fillStyle = 'rgba(0,0,0,.6)'; g.fillRect(0, H / 2 - 24, W, 48);
        fillText(g, s.status === 'win' ? 'YOU WIN!' : 'GAME OVER', W / 2, H / 2 + 4, s.status === 'win' ? '#4ae87a' : '#ff5a5a', 20, 'center');
        fillText(g, 'press A', W / 2, H / 2 + 20, '#aaa', 9, 'center');
        /* the career is the reason a win matters: the medal, the best score and how many missions are open */
        if (s.status === 'win' && s.career) {
            g.fillStyle = 'rgba(0,0,0,.6)'; g.fillRect(0, H / 2 + 28, W, 24);
            fillText(g, (A.CAREER_MEDALS[s.medal] || 'BRONZE') + ' MEDAL     BEST ' + (s.career.best[s.mission] || 0), W / 2, H / 2 + 44, s.medal === 3 ? '#ffd24a' : s.medal === 2 ? '#cfdce6' : '#c89a6a', 9, 'center');
        }
    };

    /* ---------------------------------------------------------------- shmup */
    /* design = { types: [{ name, hp, speed, pattern 0 straight / 1 weave / 2 chase / 3 dive, fire (avg frames between shots, 0 = never), score, color 0-4, size 0-2 }], waves: [{ at (frames), type, n, form 0 line / 1 V / 2 column / 3 sides, x }], boss: { hp, pattern 0-2, fire } } */
    A.SHMUP_DESIGN = () => ({ types: [{ name: 'Scout', hp: 1, speed: 1, pattern: 0, fire: 160, score: 100, color: 0, size: 0 }, { name: 'Weaver', hp: 2, speed: 1, pattern: 1, fire: 120, score: 150, color: 1, size: 0 }, { name: 'Chaser', hp: 2, speed: 1.2, pattern: 2, fire: 0, score: 200, color: 2, size: 1 }, { name: 'Diver', hp: 3, speed: 1, pattern: 3, fire: 0, score: 250, color: 3, size: 1 }],
        waves: [{ at: 60, type: 0, n: 4, form: 0, x: 128 }, { at: 360, type: 1, n: 5, form: 1, x: 128 }, { at: 700, type: 2, n: 3, form: 3, x: 128 }, { at: 1000, type: 0, n: 6, form: 0, x: 128 }, { at: 1300, type: 3, n: 4, form: 2, x: 80 }, { at: 1600, type: 1, n: 7, form: 1, x: 128 }], boss: { hp: 40, pattern: 0, fire: 40 } });
    A.shmup = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.shmup, cfg), r = rng(o.seed || 1), s = { status: 'play', score: 0, lives: C.lives, t: 0, px: W / 2, py: H - 30, shots: [], en: [], eb: [], cool: 0, inv: 0, wave: 0, boss: null };
        const D = C.design && C.design.waves && C.design.types ? C.design : null; if (D) { s.q = 0; s.bossHp = (D.boss && D.boss.hp) | 0; }
        const SC = [null, '#ffd24a', '#5be08a', '#c07aff', '#ffffff'];
        const spawnD = w => { const ty = D.types[w.type] || D.types[0]; for (let i = 0; i < w.n; i++) { const f = w.form | 0; let x = w.x, y = -10 - i * 14; if (f === 0) x = clamp(w.x + (i - (w.n - 1) / 2) * 34, 12, W - 12); else if (f === 1) { x = clamp(w.x + (i - (w.n - 1) / 2) * 30, 12, W - 12); y = -10 - Math.abs(i - (w.n - 1) / 2) * 16; } else if (f === 2) { x = w.x; y = -10 - i * 24; } else { x = i % 2 ? W - 16 : 16; y = -10 - i * 18; } s.en.push({ x, y, hp: ty.hp, pat: ty.pattern, ph: r() * 6, ty, t: 0 }); } };
        const spawn = () => { const n = 3 + Math.min(5, s.wave); for (let i = 0; i < n; i++) s.en.push({ x: 30 + (i + .5) * (W - 60) / n, y: -10 - i * 14, hp: C.enemyHp, pat: s.wave % 3, ph: r() * 6 }); };
        const shoot = (x, y, tx, ty, sp) => { const d = Math.max(1, dist(x, y, tx, ty)); s.eb.push({ x, y, vx: (tx - x) / d * sp, vy: (ty - y) / d * sp }); };
        return { s, C, step(k) {
            if (s.status !== 'play') return; s.t++; s.px = clamp(s.px + ax(k) * C.speed, 8, W - 8); s.py = clamp(s.py + ay(k) * C.speed, 20, H - 12);
            if (k.z && s.cool <= 0) { s.shots.push({ x: s.px, y: s.py - 8 }); s.cool = C.fireRate; } s.cool--; s.inv--;
            s.shots = s.shots.filter(b => (b.y -= 6) > -4);
            if (D) {
                while (s.q < D.waves.length && D.waves[s.q].at <= s.t) spawnD(D.waves[s.q++]);
                for (const e of s.en) { e.t++; const sp = e.ty.speed || 1; e.y += e.pat === 3 ? sp * (e.t > 40 ? 2.4 : .5) : sp * .7; if (e.pat === 1) e.x += Math.sin(s.t / 20 + e.ph) * 1.4; if (e.pat === 2) e.x += Math.sign(s.px - e.x) * .6; if (e.ty.fire && r() < 1 / e.ty.fire) shoot(e.x, e.y, s.px, s.py, 2); }
            } else
            for (const e of s.en) { e.y += .7; if (e.pat === 1) e.x += Math.sin(s.t / 20 + e.ph) * 1.4; if (e.pat === 2) e.x += Math.sign(s.px - e.x) * .5; if (r() < .006) shoot(e.x, e.y, s.px, s.py, 2); }
            if (s.boss) { const b = s.boss, bp = D && D.boss ? D.boss.pattern | 0 : 0; b.x = bp === 1 ? W / 2 + Math.sin(s.t / 55) * 90 : bp === 2 ? clamp(b.x + Math.sign(s.px - b.x) * 1.2, 30, W - 30) : W / 2 + Math.sin(s.t / 50) * 100;   /* no boss moves faster than the ship: it has to be trackable */ const fr = D && D.boss && D.boss.fire ? D.boss.fire : 40; if (s.t % fr === 0) for (let i = -1; i <= 1; i++) shoot(b.x, b.y + 10, b.x + i * 46, H, 2);   /* a 3-shot fan with real gaps: beatable */ }
            for (const b of s.shots) { for (const e of s.en) if (e.hp > 0 && Math.abs(b.x - e.x) < 10 && Math.abs(b.y - e.y) < 10) { e.hp--; b.y = -99; if (e.hp <= 0) s.score += e.ty ? e.ty.score : 100; } if (s.boss && b.y > -50 && Math.abs(b.x - s.boss.x) < 22 && Math.abs(b.y - s.boss.y) < 14) { s.boss.hp--; b.y = -99; s.score += 10; } }
            s.en = s.en.filter(e => e.hp > 0 && e.y < H + 12); s.eb = s.eb.filter(b => (b.x += b.vx, b.y += b.vy, b.y < H + 8 && b.y > -8 && b.x > -8 && b.x < W + 8));
            if (s.inv <= 0) { const hit = s.eb.some(b => dist(b.x, b.y, s.px, s.py) < 6) || s.en.some(e => dist(e.x, e.y, s.px, s.py) < 11); if (hit) { s.lives--; s.inv = 90; s.eb = []; if (s.lives <= 0) s.status = 'lose'; } }
            if (D) { if (!s.en.length && !s.boss && s.q >= D.waves.length) { if (C.boss && s.bossHp > 0) { s.boss = { x: W / 2, y: 36, hp: s.bossHp, max: s.bossHp }; } else s.status = 'win'; } }
            else if (!s.en.length && !s.boss) { if (s.wave >= C.waves) { if (C.boss) s.boss = { x: W / 2, y: 36, hp: 40 }; else s.status = 'win'; } else { s.wave++; spawn(); } }
            if (s.boss && s.boss.hp <= 0) { s.score += 2000; s.status = 'win'; }
        }, draw(g) {
            g.fillStyle = '#05060f'; g.fillRect(0, 0, W, H); for (let i = 0; i < 40; i++) { g.fillStyle = '#334'; g.fillRect((i * 97) % W, (i * 53 + s.t * (1 + i % 3)) % H, 1, 1); }
            g.fillStyle = C.color; if (s.inv <= 0 || s.t % 6 < 3) { g.beginPath(); g.moveTo(s.px, s.py - 8); g.lineTo(s.px - 7, s.py + 7); g.lineTo(s.px + 7, s.py + 7); g.fill(); }
            g.fillStyle = '#fff'; for (const b of s.shots) g.fillRect(b.x - 1, b.y - 4, 2, 6); for (const e of s.en) { g.fillStyle = e.ty && e.ty.color ? SC[e.ty.color] || C.color2 : C.color2; const z = e.ty ? [7, 10, 15][e.ty.size | 0] || 7 : 7; g.fillRect(e.x - z, e.y - z * .85, z * 2, z * 1.7); } if (s.boss) { g.fillRect(s.boss.x - 24, s.boss.y - 12, 48, 24); g.fillStyle = '#fff'; g.fillRect(s.boss.x - 24, s.boss.y - 18, 48 * s.boss.hp / (s.boss.max || 40), 3); }
            g.fillStyle = '#ffd24a'; for (const b of s.eb) g.fillRect(b.x - 2, b.y - 2, 4, 4); hud(g, s, C); end(g, s); } };
    };

    /* ---------------------------------------------------------------- breakout */
    /* design = { grid: rows of numbers, 0 = empty, 1-4 = hits the brick takes (up to 8 rows x 16 columns) } */
    A.BREAKOUT_DESIGN = () => ({ grid: [[0,0,1,1,1,1,1,1,1,1,0,0],[0,1,2,2,2,2,2,2,2,2,1,0],[1,1,2,3,3,3,3,3,3,2,1,1],[1,2,3,4,4,0,0,4,4,3,2,1],[1,1,2,3,3,3,3,3,3,2,1,1],[0,1,2,2,2,2,2,2,2,2,1,0]] });
    A.breakout = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.breakout, cfg), s = { status: 'play', score: 0, lives: C.lives, px: W / 2, bx: W / 2, by: H - 30, vx: 0, vy: 0, held: true, bricks: [], t: 0 }, bw = W / C.cols;
        const G = C.design && Array.isArray(C.design.grid) && C.design.grid.length ? C.design.grid : null, gc = G ? Math.max(...G.map(r => r.length)) : 0, gw = G ? W / gc : bw;
        if (G) G.forEach((row, y) => row.forEach((v, x) => { if (v > 0) s.bricks.push({ x: x * gw, y: 24 + y * 12, hit: false, row: y, hp: v, v, w: gw }); }));
        else for (let y = 0; y < C.rows; y++) for (let x = 0; x < C.cols; x++) s.bricks.push({ x: x * bw, y: 24 + y * 12, hit: false, row: y, hp: 1, v: 1 + y % 4, w: bw });
        return { s, C, step(k) {
            if (s.status !== 'play') return; s.t++; s.px = clamp(s.px + ax(k) * 4, C.paddle / 2, W - C.paddle / 2);
            if (s.held) { s.bx = s.px; s.by = H - 30; if (k.z) { s.held = false; s.vx = 1.2; s.vy = -C.ballSpeed; } return; }
            s.bx += s.vx; s.by += s.vy; if (s.bx < 3 || s.bx > W - 3) { s.vx = -s.vx; s.bx = clamp(s.bx, 3, W - 3); } if (s.by < 3) { s.vy = Math.abs(s.vy); }
            if (s.vy > 0 && s.by > H - 24 && s.by < H - 16 && Math.abs(s.bx - s.px) < C.paddle / 2 + 3) { s.vy = -Math.abs(s.vy); s.vx = clamp((s.bx - s.px) / (C.paddle / 2) * 3.2, -3.6, 3.6); }
            for (const b of s.bricks) if (!b.hit && s.bx > b.x - 2 && s.bx < b.x + b.w + 2 && s.by > b.y - 2 && s.by < b.y + 11) { if (--b.hp <= 0) { b.hit = true; s.score += 10 + (G ? b.v * 5 : (C.rows - b.row) * 2); } s.vy = -s.vy; break; }
            if (s.by > H) { s.lives--; s.held = true; s.vx = 0; s.vy = 0; if (s.lives <= 0) s.status = 'lose'; } if (s.bricks.every(b => b.hit)) s.status = 'win';
        }, draw(g) {
            g.fillStyle = '#080a14'; g.fillRect(0, 0, W, H); for (const b of s.bricks) if (!b.hit) { g.fillStyle = G ? ['#7ae87a', '#4ae8ff', '#f5c542', '#ff5a5a'][(b.hp - 1) & 3] : `hsl(${(b.row * 40 + 20) % 360},70%,55%)`; g.fillRect(b.x + 1, b.y + 1, b.w - 2, 10); }
            g.fillStyle = C.color; g.fillRect(s.px - C.paddle / 2, H - 20, C.paddle, 6); g.fillStyle = '#fff'; g.beginPath(); g.arc(s.bx, s.by, 3, 0, 7); g.fill(); hud(g, s, C); end(g, s); } };
    };

    /* design = { track: [{ len 1-20, curve -6..6 (negative = left) }] up to 16 sections, grass: [r, g, b] } */
    A.RACE_DESIGN = () => ({ grass: [42, 138, 42], track: [{ len: 3, curve: 0 }, { len: 2, curve: 3 }, { len: 3, curve: 6 }, { len: 2, curve: 3 }, { len: 3, curve: 0 }, { len: 2, curve: -3 }, { len: 3, curve: -6 }, { len: 2, curve: -3 }, { len: 3, curve: 0 }, { len: 2, curve: 4 }] });
    /* ---------------------------------------------------------------- race (pseudo-3D road) */
    A.race = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.race, cfg), r = rng(o.seed || 1), seg = 200, total = 600, curveAt = [], cars = [];
        const RD = C.design && Array.isArray(C.design.track) && C.design.track.length ? C.design : null, grass = RD && RD.grass ? RD.grass : [42, 138, 42];
        if (RD) { const sum = RD.track.reduce((n, q) => n + Math.max(1, q.len | 0), 0); let acc = 0, k = 0; for (let i = 0; i < total; i++) { while (k < RD.track.length - 1 && i >= (acc + Math.max(1, RD.track[k].len | 0)) / sum * total) { acc += Math.max(1, RD.track[k].len | 0); k++; } curveAt.push((RD.track[k].curve || 0) * .4); } }
        else for (let i = 0; i < total; i++) curveAt.push(Math.sin(i / (total / (C.curves * 2 * Math.PI) * 1)) * 1.6); for (let i = 0; i < C.laneCars; i++) cars.push({ z: 40 + r() * (total - 40) * 1, x: (r() - .5) * 1.4, v: 20 + r() * 40 });
        const s = { status: 'play', score: 0, t: 0, z: 0, x: 0, v: 0, lap: 1, time: C.timeLimit, crash: 0, place: 0, laps: C.laps };
        return { s, C, step(k) {
            if (s.status !== 'play') return; s.t++; if (s.t % 60 === 0) s.time--; const cur = curveAt[Math.floor(s.z) % total];
            s.v = clamp(s.v + (k.ArrowUp ? 1.2 : k.ArrowDown ? -2.4 : -.5), 0, C.maxSpeed * (Math.abs(s.x) > 1 ? .5 : 1)); s.x = clamp(s.x + ax(k) * .03 * (s.v / C.maxSpeed + .3) + cur * s.v / C.maxSpeed * .012 * -1, -1.8, 1.8);
            s.z += s.v / 60 / 4; s.score += Math.round(s.v / 30); for (const c of cars) { c.z += c.v / 60 / 4 * .6; if (c.z > s.z + total) c.z -= total; if (Math.abs(((c.z - s.z) % total + total) % total) < .6 && Math.abs(c.x - s.x) < .22) { s.v *= .4; s.crash = 20; c.z += 6; } }
            if (s.crash > 0) s.crash--; if (s.z >= s.lap * total) { s.lap++; s.time += 25; if (s.lap > C.laps) { s.status = 'win'; s.score += 1000 + s.time * 10; } } if (s.time <= 0) s.status = 'lose';
        }, draw(g) {
            g.fillStyle = '#58b8ff'; g.fillRect(0, 0, W, H / 2); g.fillStyle = `rgb(${grass[0]},${grass[1]},${grass[2]})`; g.fillRect(0, H / 2, W, H / 2); let x = 0, dx = 0, y = H; const base = Math.floor(s.z), carSprites = [];
            for (let n = 1; n < 80; n++) { const i = (base + n) % total, sc = 1 / (n * .12 + .2), yy = H / 2 + (H / 2) * sc * .55, w = 150 * sc; dx += curveAt[i] * .35; x += dx; const cx = W / 2 + x * sc * 8 - s.x * w * .9; if (yy > y) continue; g.fillStyle = `rgb(${grass[0] + (i % 6 < 3 ? 14 : 0)},${grass[1] + (i % 6 < 3 ? 14 : 0)},${grass[2] + (i % 6 < 3 ? 14 : 0)})`; g.fillRect(0, yy, W, y - yy + 1); g.fillStyle = (i % 6 < 3) ? '#d44' : '#eee'; g.fillRect(cx - w * 1.15, yy, w * 2.3, y - yy + 1); g.fillStyle = '#555'; g.fillRect(cx - w, yy, w * 2, y - yy + 1); if (i % 4 < 2) { g.fillStyle = '#ddd'; g.fillRect(cx - 2 * sc, yy, 4 * sc, y - yy + 1); } y = yy;
                // collect rivals here, but paint them after every road band: a nearer band used to cover cars on a far segment
                for (const c of cars) if (Math.floor(c.z) % total === i) carSprites.push({ cx, yy, sc, c }); }
            for (const q of carSprites) { const w = 150 * q.sc; g.fillStyle = C.color2; g.fillRect(q.cx + q.c.x * w - 10 * q.sc * 1.5, q.yy - 14 * q.sc * 1.5, 20 * q.sc * 1.5, 14 * q.sc * 1.5); }
            g.fillStyle = C.color; g.fillRect(W / 2 - 14 + (s.crash % 4 < 2 ? 0 : 3), H - 34, 28, 18); g.fillStyle = '#111'; g.fillRect(W / 2 - 16, H - 22, 6, 6); g.fillRect(W / 2 + 10, H - 22, 6, 6);
            fillText(g, Math.round(s.v) + ' km/h', W - 4, H - 4, '#fff', 9, 'right'); fillText(g, 'LAP ' + Math.min(s.lap, C.laps) + '/' + C.laps + '  TIME ' + Math.max(0, s.time), 4, 10, '#fff', 9); hud2(g, s, C); end(g, s); } };
        function hud2(g, s, C) { fillText(g, 'SCORE ' + s.score, W - 4, 10, '#fff', 8, 'right'); }
    };

    /* design = { map: [strings] up to 24 x 24: # wall, . floor, S start, X exit (PC), E enemy, H health, A ammo } */
    A.FPS_DESIGN = () => { const N = 23, G = []; for (let y = 0; y < N; y++) G.push(new Array(N).fill('#')); let seed = 12345; const rn = n => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed % n; }; const st = [[1, 1]]; G[1][1] = '.';
        while (st.length) { const [x, y] = st[st.length - 1], d = [[2, 0], [-2, 0], [0, 2], [0, -2]].filter(([dx, dy]) => x + dx > 0 && y + dy > 0 && x + dx < N - 1 && y + dy < N - 1 && G[y + dy][x + dx] === '#'); if (!d.length) { st.pop(); continue; } const [dx, dy] = d[rn(d.length)]; G[y + dy / 2][x + dx / 2] = '.'; G[y + dy][x + dx] = '.'; st.push([x + dx, y + dy]); }
        for (let i = 0; i < 40; i++) { const x = 1 + rn(N - 2), y = 1 + rn(N - 2); G[y][x] = '.'; }
        const put = (ch, n, minD) => { for (let k = 0, t = 0; k < n && t < 999; t++) { const x = 1 + rn(N - 2), y = 1 + rn(N - 2); if (G[y][x] === '.' && Math.abs(x - 1) + Math.abs(y - 1) >= minD) { G[y][x] = ch; k++; } } };
        G[1][1] = 'S'; G[N - 2][N - 2] = 'X'; put('E', 6, 8); put('H', 3, 4); put('A', 3, 4); return { map: G.map(r => r.join('')) }; };    /* ---------------------------------------------------------------- fps (raycaster) */
    A.fps = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.fps, cfg), r = rng(o.seed || 1), FD = C.design && Array.isArray(C.design.map) && C.design.map.length ? C.design : null, N = FD ? Math.max(FD.map.length, ...FD.map.map(q => q.length)) : C.size, M = []; for (let y = 0; y < N; y++) { M.push([]); for (let x = 0; x < N; x++) M[y].push(x === 0 || y === 0 || x === N - 1 || y === N - 1 ? 1 : 0); }
        for (let i = 0; i < N * 2; i++) { const x = 2 + Math.floor(r() * (N - 4)), y = 2 + Math.floor(r() * (N - 4)); if ((x < 4 && y < 4) || (x > N - 5 && y > N - 5)) continue; M[y][x] = 1; if (r() < .5 && x + 1 < N - 2) M[y][x + 1] = 1; else if (y + 1 < N - 2) M[y + 1][x] = 1; }
        const en = [], pks = []; let start = null, endp = null;
        if (FD) { for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) { const ch = (FD.map[y] || '')[x] || '#'; M[y][x] = ch === '#' ? 1 : 0; if (ch === 'E') en.push({ x: x + .5, y: y + .5, hp: 3, cd: 0 }); else if (ch === 'H' || ch === 'A') pks.push({ x: x + .5, y: y + .5, kind: ch, on: true }); else if (ch === 'S') start = { x: x + .5, y: y + .5 }; else if (ch === 'X') endp = { x: x + .5, y: y + .5 }; } }
        else for (let i = 0; i < C.enemies; i++) { let x, y; do { x = 3 + r() * (N - 6); y = 3 + r() * (N - 6); } while (M[Math.floor(y)][Math.floor(x)] || (x < 5 && y < 5)); en.push({ x, y, hp: 3, cd: 0 }); }
        const s = { status: 'play', score: 0, x: start ? start.x : 1.5, y: start ? start.y : 1.5, a: .8, hp: C.health, ammo: C.ammo, cool: 0, flash: 0, en, pks, exit: endp || { x: N - 1.5, y: N - 1.5 }, kills: 0 }, wall = (x, y) => M[Math.floor(y)] && M[Math.floor(y)][Math.floor(x)];
        const cast = (a) => { let d = 0, dx = Math.cos(a), dy = Math.sin(a); while (d < 24) { d += .05; if (wall(s.x + dx * d, s.y + dy * d)) return d; } return 24; };
        return { s, C, M, step(k) {
            if (s.status !== 'play') return; s.a += ax(k) * .045; const mv = -ay(k) * .06, nx = s.x + Math.cos(s.a) * mv, ny = s.y + Math.sin(s.a) * mv; if (!wall(nx, s.y)) s.x = nx; if (!wall(s.x, ny)) s.y = ny; s.cool--; s.flash--;
            if (k.z && s.cool <= 0 && s.ammo > 0) { s.ammo--; s.cool = 14; s.flash = 4; let best = null; for (const e of s.en) { if (e.hp <= 0) continue; const ang = Math.atan2(e.y - s.y, e.x - s.x), da = Math.abs(((ang - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI), d = dist(e.x, e.y, s.x, s.y); if (da < .13 / Math.max(.6, d / 4) + .05 && d < cast(ang) + .2 && (!best || d < best.d)) best = { e, d }; } if (best && (best.e.hp -= C.damage) <= 0) { s.kills++; s.score += 100; } }
            for (const e of s.en) { if (e.hp <= 0) continue; const d = dist(e.x, e.y, s.x, s.y); if (d < 9) { const nx = e.x + (s.x - e.x) / d * .02, ny = e.y + (s.y - e.y) / d * .02; if (!wall(nx, e.y)) e.x = nx; if (!wall(e.x, ny)) e.y = ny; if (d < 1 && --e.cd <= 0) { s.hp -= 5; e.cd = 40; } } }
            for (const p of s.pks) if (p.on && dist(p.x, p.y, s.x, s.y) < .6) { p.on = false; if (p.kind === 'H') s.hp = Math.min(C.health + 25, s.hp + 25); else s.ammo += 14; }
            if (s.hp <= 0) s.status = 'lose'; if (dist(s.x, s.y, s.exit.x, s.exit.y) < 1 && s.en.every(e => e.hp <= 0)) { s.status = 'win'; s.score += 500; }
        }, draw(g) {
            g.fillStyle = '#222'; g.fillRect(0, 0, W, H / 2); g.fillStyle = '#444'; g.fillRect(0, H / 2, W, H / 2); const depth = []; for (let col = 0; col < W; col += 2) { const a = s.a + (col / W - .5) * 1.05, d = cast(a) * Math.cos(a - s.a), h = Math.min(H, 120 / Math.max(.2, d)); depth[col] = d; g.fillStyle = `rgb(${Math.max(20, 150 - d * 14)},${Math.max(20, 120 - d * 12)},${Math.max(40, 220 - d * 16)})`; g.fillRect(col, (H - h) / 2, 2, h); }
            for (const e of [...s.en.filter(e => e.hp > 0), ...s.pks.filter(p => p.on), { x: s.exit.x, y: s.exit.y, ex: 1 }].sort((a, b) => dist(b.x, b.y, s.x, s.y) - dist(a.x, a.y, s.x, s.y))) { const ang = Math.atan2(e.y - s.y, e.x - s.x), da = ((ang - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI, d = dist(e.x, e.y, s.x, s.y); if (Math.abs(da) > .7) continue; const sx = (da / 1.05 + .5) * W, sz = Math.min(160, 90 / Math.max(.3, d)); if (depth[Math.floor(sx / 2) * 2] < d - .3) continue; g.fillStyle = e.ex ? '#4ae87a' : e.kind === 'H' ? '#ff4b6b' : e.kind === 'A' ? '#ffd24a' : C.color2; if (e.kind) g.fillRect(sx - sz / 8, H / 2 + sz * .1, sz / 4, sz / 4); else g.fillRect(sx - sz / 4, H / 2 - sz / 2 + 6, sz / 2, sz); }
            if (s.flash > 0) { g.fillStyle = '#fd8'; g.fillRect(W / 2 - 3, H / 2 - 3, 6, 6); } g.fillStyle = '#ccc'; g.fillRect(W / 2 - 1, H / 2 - 8, 2, 16); g.fillRect(W / 2 - 8, H / 2 - 1, 16, 2); g.fillStyle = '#555'; g.fillRect(W / 2 - 10, H - 30, 20, 30);
            fillText(g, 'HP ' + s.hp + '  AMMO ' + s.ammo + '  KILLS ' + s.kills + '/' + C.enemies, 4, 10, '#fff', 9); fillText(g, 'SCORE ' + s.score, W - 4, 10, '#fff', 8, 'right'); end(g, s); } };
    };

    /* design = { types: [{ name, hp, speed (0.5-2), dmg, score, color 0-4 }], waves: [{ type, n, side 0 right / 1 left / 2 both }], boss: { hp, dmg } } - waves play one after another */
    A.BRAWLER_DESIGN = () => ({ types: [{ name: 'Thug', hp: 3, speed: 1, dmg: 1, score: 50, color: 0 }, { name: 'Runner', hp: 2, speed: 1.6, dmg: 1, score: 60, color: 1 }, { name: 'Bruiser', hp: 7, speed: .7, dmg: 2, score: 120, color: 3 }],
        waves: [{ type: 0, n: 2, side: 0 }, { type: 0, n: 3, side: 2 }, { type: 1, n: 3, side: 1 }, { type: 2, n: 1, side: 0 }, { type: 1, n: 4, side: 2 }], boss: { hp: 30, dmg: 3 } });
    /* ---------------------------------------------------------------- brawler */
    A.brawler = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.brawler, cfg), r = rng(o.seed || 1), s = { status: 'play', score: 0, lives: C.lives, t: 0, px: 60, py: 170, face: 1, hp: 20, atk: 0, kind: 0, cool: 0, en: [], wave: 0, boss: null, inv: 0, cam: 0 };
        const BD = C.design && Array.isArray(C.design.waves) && C.design.types && C.design.types.length ? C.design : null, BC = [null, '#ffd24a', '#5be08a', '#c07aff', '#ffffff'];
        const spawn = () => { if (BD) { const w = BD.waves[s.wave - 1], ty = BD.types[w.type] || BD.types[0]; for (let i = 0; i < Math.min(8, w.n); i++) { const left = w.side === 1 || (w.side === 2 && i % 2); s.en.push({ x: left ? -20 - i * 24 : W + 20 + i * 24, y: 140 + r() * 70, hp: ty.hp, cd: 30 + i * 10, hit: 0, ty }); } return; } const n = 2 + s.wave; for (let i = 0; i < n; i++) s.en.push({ x: W - 20 + i * 24, y: 140 + r() * 70, hp: C.enemyHp, cd: 30 + i * 10, hit: 0 }); };
        return { s, C, step(k) {
            if (s.status !== 'play') return; s.t++; s.cool--; s.inv--; if (s.atk > 0) s.atk--; else { const mx = ax(k), my = ay(k); s.px = clamp(s.px + mx * 2, 10, W - 10); s.py = clamp(s.py + my * 1.4, 130, 215); if (mx) s.face = mx; if (s.cool <= 0 && (k.z || k.x)) { s.atk = 8; s.kind = k.x ? 1 : 0; s.cool = 16; const rng_ = s.kind ? 34 : 26, dmg = s.kind ? 2 : 1; for (const e of [...s.en, ...(s.boss ? [s.boss] : [])]) if (Math.abs(e.y - s.py) < 16 && (e.x - s.px) * s.face > 0 && Math.abs(e.x - s.px) < rng_) { e.hp -= dmg; e.hit = 8; e.x += s.face * 6; s.score += 10; } } }
            for (const e of s.en.concat(s.boss ? [s.boss] : [])) { e.hit--; e.cd--; const d = dist(e.x, e.y, s.px, s.py); if (d > 22) { e.x += Math.sign(s.px - e.x) * (e === s.boss ? .6 : e.ty ? .45 * e.ty.speed : .45); e.y += Math.sign(s.py - e.y) * .3; } else if (e.cd <= 0 && s.inv <= 0) { s.hp -= e === s.boss ? (BD && BD.boss ? BD.boss.dmg : 3) : (e.ty ? e.ty.dmg : 1); s.inv = 30; e.cd = 50; if (s.hp <= 0) { s.lives--; s.hp = 20; s.inv = 90; if (s.lives <= 0) s.status = 'lose'; } } }
            const dead = s.en.filter(e => e.hp <= 0).length; if (dead) s.score += BD ? s.en.filter(e => e.hp <= 0).reduce((n, e) => n + (e.ty ? e.ty.score : 50), 0) : dead * 50; s.en = s.en.filter(e => e.hp > 0);
            if (s.boss && s.boss.hp <= 0) { s.score += 1000; s.status = 'win'; }
            if (!s.en.length && !s.boss) { const nw = BD ? BD.waves.length : C.waves; if (s.wave >= nw) { if (C.boss) { const bh = BD && BD.boss ? BD.boss.hp : C.enemyHp * 8; s.bossMax = bh; s.boss = { x: W - 30, y: 170, hp: bh, cd: 40, hit: 0 }; } else s.status = 'win'; } else { s.wave++; spawn(); } }
        }, draw(g) {
            g.fillStyle = '#243'; g.fillRect(0, 0, W, 130); g.fillStyle = '#586'; g.fillRect(0, 130, W, H - 130); for (let i = 0; i < 8; i++) { g.fillStyle = '#354'; g.fillRect(i * 48 + 6, 40, 30, 70); }
            const body = (x, y, c, face, flash, atk) => { g.fillStyle = flash > 0 ? '#fff' : c; g.fillRect(x - 6, y - 30, 12, 22); g.fillStyle = '#e8b890'; g.fillRect(x - 5, y - 38, 10, 9); g.fillStyle = '#222'; g.fillRect(x - 6, y - 8, 5, 8); g.fillRect(x + 1, y - 8, 5, 8); if (atk) { g.fillStyle = '#e8b890'; g.fillRect(x + face * 6, y - 26, face * (atk > 1 ? 20 : 12), 5); } };
            for (const e of [...s.en, ...(s.boss ? [s.boss] : []), { player: 1 }].sort((a, b) => (a.player ? s.py : a.y) - (b.player ? s.py : b.y))) { if (e.player) { if (s.inv <= 0 || s.t % 6 < 3) body(s.px, s.py, C.color, s.face, 0, s.atk > 0 ? (s.kind ? 3 : 2) : 0); } else { body(e.x, e.y, e === s.boss ? '#a22' : (e.ty && e.ty.color ? BC[e.ty.color] : C.color2), e.x > s.px ? -1 : 1, e.hit, 0); if (e === s.boss) { g.fillStyle = '#e22'; g.fillRect(e.x - 18, e.y - 48, 36 * e.hp / (s.bossMax || C.enemyHp * 8), 3); } } }
            fillText(g, 'HP ' + s.hp, 4, 22, '#fff', 9); hud(g, s, C); end(g, s); } };
    };

    /* ---------------------------------------------------------------- falling blocks */
    const PIECES = [[[1, 1, 1, 1]], [[1, 1], [1, 1]], [[0, 1, 0], [1, 1, 1]], [[1, 0, 0], [1, 1, 1]], [[0, 0, 1], [1, 1, 1]], [[0, 1, 1], [1, 1, 0]], [[1, 1, 0], [0, 1, 1]]];
    /* design = { pieces: [{ name, cells: 16 chars of 0/1 (a 4x4 grid), color }] (1-12), speedUp: frames faster per line, fastest: frames per drop at the limit } */
    A.FALLING_DESIGN = () => { const mk = (name, rows, color) => ({ name, cells: rows.join(''), color }); return { speedUp: 1.2, fastest: 5, pieces: [mk('Line', ['0000', '1111', '0000', '0000'], '#4ae8ff'), mk('Square', ['0000', '0110', '0110', '0000'], '#f5c542'), mk('T', ['0000', '0100', '1110', '0000'], '#b04ae8'), mk('J', ['0000', '1000', '1110', '0000'], '#4a64e8'), mk('L', ['0000', '0010', '1110', '0000'], '#f58a42'), mk('S', ['0000', '0110', '1100', '0000'], '#7ae87a'), mk('Z', ['0000', '1100', '0110', '0000'], '#e84a4a')] }; };
    A.falling = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.falling, cfg), r = rng(o.seed || 1), FD = C.design && Array.isArray(C.design.pieces) && C.design.pieces.length ? C.design : null, PS = FD ? FD.pieces.slice(0, 12).map(p => { const g4 = []; for (let y = 0; y < 4; y++) g4.push([0, 1, 2, 3].map(x => (p.cells || '')[y * 4 + x] === '1' ? 1 : 0)); const rs = g4.filter(r => r.some(v => v)), cs = [0, 1, 2, 3].filter(x => rs.some(r => r[x])); return rs.length ? rs.map(r => cs.map(x => r[x])) : [[1]]; }) : PIECES, s = { status: 'play', score: 0, lines: 0, t: 0, b: Array.from({ length: C.h }, () => Array(C.w).fill(0)), p: null, px: 0, py: 0, kt: 0, last: {} }, rot = m => m[0].map((_, i) => m.map(row => row[i]).reverse());
        const fits = (m, x, y) => m.every((row, j) => row.every((v, i) => !v || (x + i >= 0 && x + i < C.w && y + j < C.h && (y + j < 0 || !s.b[y + j][x + i])))), spawn = () => { const n = Math.floor(r() * PS.length); s.p = { m: PS[n], c: n + 1 }; s.px = Math.floor((C.w - 2) / 2); s.py = 0; if (!fits(s.p.m, s.px, s.py)) s.status = 'lose'; };
        spawn(); const edge = (k, n) => { const v = !!k[n], was = !!s.last[n]; s.last[n] = v; return v && !was; };
        return { s, C, fits, rot, step(k) {
            if (s.status !== 'play') return; s.t++; if (edge(k, 'ArrowLeft') && fits(s.p.m, s.px - 1, s.py)) s.px--; if (edge(k, 'ArrowRight') && fits(s.p.m, s.px + 1, s.py)) s.px++; if (edge(k, 'ArrowUp')) { const m = rot(s.p.m); if (fits(m, s.px, s.py)) s.p.m = m; }
            const spd = Math.max(FD ? (FD.fastest || 5) : 5, C.startSpeed - s.lines * (FD && FD.speedUp != null ? FD.speedUp : 1.2)), fall = k.ArrowDown ? 3 : spd; if (++s.kt >= fall) { s.kt = 0; if (fits(s.p.m, s.px, s.py + 1)) s.py++; else { s.p.m.forEach((row, j) => row.forEach((v, i) => { if (v && s.py + j >= 0) s.b[s.py + j][s.px + i] = s.p.c; })); let n = 0; for (let y = C.h - 1; y >= 0; y--) if (s.b[y].every(v => v)) { s.b.splice(y, 1); s.b.unshift(Array(C.w).fill(0)); n++; y++; } if (n) { s.lines += n; s.score += [0, 100, 300, 500, 800][n] || 800; } if (s.lines >= C.goalLines) s.status = 'win'; else spawn(); } }
        }, draw(g) {
            g.fillStyle = '#0a0a18'; g.fillRect(0, 0, W, H); const cs = Math.floor((H - 16) / C.h), ox = (W - C.w * cs) / 2, oy = 8; g.fillStyle = '#151530'; g.fillRect(ox, oy, C.w * cs, C.h * cs); const cc = i => FD && FD.pieces[i - 1] ? FD.pieces[i - 1].color : `hsl(${i * 51},65%,55%)`;
            for (let y = 0; y < C.h; y++) for (let x = 0; x < C.w; x++) if (s.b[y][x]) { g.fillStyle = cc(s.b[y][x]); g.fillRect(ox + x * cs, oy + y * cs, cs - 1, cs - 1); } if (s.p) s.p.m.forEach((row, j) => row.forEach((v, i) => { if (v) { g.fillStyle = cc(s.p.c); g.fillRect(ox + (s.px + i) * cs, oy + (s.py + j) * cs, cs - 1, cs - 1); } }));
            fillText(g, 'LINES ' + s.lines + '/' + C.goalLines, 6, 20, '#fff', 9); fillText(g, 'SCORE ' + s.score, 6, 34, '#fff', 9); end(g, s); } };
    };

    /* Money Stackaz: the falling-block engine as its own named game, with the gold-and-pink bank theme.
       The board, speed, line goal, colours and piece shapes are all editable in the Puzzle tab. */
    A.DEFAULTS.money = Object.assign({}, A.DEFAULTS.falling, { title: 'Money Stackaz', color: '#ffd24a', color2: '#e84a9a', design: A.FALLING_DESIGN() });
    A.money = (cfg, o) => A.falling(Object.assign({}, A.DEFAULTS.money, cfg), o);

    /* ---------------------------------------------------------------- memory pairs */
    /* design = { pal: 16 colours (index 0 = transparent), cards: [{ name, px: 256 hex digits, a 16x16 picture of palette indexes }] } - 2 to 16 pairs */
    A.MEMORY_DESIGN = () => { const pal = ['#000000', '#e84a4a', '#4a9be8', '#f5c542', '#7ae87a', '#b04ae8', '#ff8c3c', '#ffffff', '#222222', '#8a5a2a', '#4ae8ff', '#ff90b0', '#3a8a3a', '#a0a0a0', '#5a3a1a', '#f0d0a0'], mk = fn => { const a = []; for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) a.push(fn(x - 7.5, y - 7.5)); return a.map(v => v.toString(16)).join(''); };
        return { pal, cards: [{ name: 'Sun', px: mk((x, y) => Math.hypot(x, y) < 5 ? 3 : 0) }, { name: 'Heart', px: mk((x, y) => ((x * x + y * y - 30) ** 3 - x * x * y * y * y * .9 * -1) < 0 && y > -6 ? 1 : 0) }, { name: 'Moon', px: mk((x, y) => Math.hypot(x, y) < 6 && Math.hypot(x - 3, y - 1) > 5 ? 7 : 0) }, { name: 'Leaf', px: mk((x, y) => Math.abs(x + y) < 2 && Math.hypot(x, y) < 7 ? 4 : (Math.hypot(x + 1, y - 1) < 6 && Math.abs(x - y) < 5 ? 12 : 0)) }, { name: 'Gem', px: mk((x, y) => Math.abs(x) + Math.abs(y) < 7 ? 10 : 0) }, { name: 'Block', px: mk((x, y) => Math.abs(x) < 5 && Math.abs(y) < 5 ? 5 : 0) }] }; };
    A.memory = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.memory, cfg), r = rng(o.seed || 1), MD = C.design && Array.isArray(C.design.cards) && C.design.cards.length >= 2 ? C.design : null; if (MD) C.pairs = Math.min(16, MD.cards.length); const n = C.pairs * 2, deck = []; for (let i = 0; i < C.pairs; i++) deck.push(i, i); for (let i = n - 1; i > 0; i--) { const j = Math.floor(r() * (i + 1)); [deck[i], deck[j]] = [deck[j], deck[i]]; }
        const s = { status: 'play', score: 0, cur: 0, up: [], found: new Set(), tries: C.tries, wait: 0, deck, last: {} }, rows = Math.ceil(n / C.cols), edge = (k, nm) => { const v = !!k[nm], w = !!s.last[nm]; s.last[nm] = v; return v && !w; };
        return { s, C, rows, step(k) {
            if (s.status !== 'play') return; if (s.wait > 0) { if (--s.wait === 0) { const [a, b] = s.up; if (deck[a] === deck[b]) { s.found.add(a); s.found.add(b); s.score += 100; } else s.tries--; s.up = []; if (s.found.size === n) { s.status = 'win'; s.score += s.tries * 20; } else if (s.tries <= 0) s.status = 'lose'; } return; }
            const x = s.cur % C.cols, y = Math.floor(s.cur / C.cols); if (edge(k, 'ArrowLeft') && x > 0) s.cur--; if (edge(k, 'ArrowRight') && x < C.cols - 1 && s.cur + 1 < n) s.cur++; if (edge(k, 'ArrowUp') && y > 0) s.cur -= C.cols; if (edge(k, 'ArrowDown') && s.cur + C.cols < n) s.cur += C.cols;
            if (edge(k, 'z') && !s.found.has(s.cur) && !s.up.includes(s.cur)) { s.up.push(s.cur); if (s.up.length === 2) s.wait = 40; }
        }, draw(g) {
            g.fillStyle = '#0b1220'; g.fillRect(0, 0, W, H); const cw = 54, ch = 50, ox = (W - C.cols * cw) / 2, oy = 30; for (let i = 0; i < n; i++) { const x = ox + (i % C.cols) * cw, y = oy + Math.floor(i / C.cols) * ch, face = s.found.has(i) || s.up.includes(i); g.fillStyle = face ? (MD ? '#f0f0e6' : `hsl(${deck[i] * 47},65%,55%)`) : C.color; g.globalAlpha = s.found.has(i) ? .35 : 1; g.fillRect(x + 2, y + 2, cw - 4, ch - 4); g.globalAlpha = 1; if (face && MD) { const px = MD.cards[deck[i]].px || '', q = Math.floor(Math.min(cw - 4, ch - 4) / 16), x0 = x + (cw - 16 * q) / 2, y0 = y + (ch - 16 * q) / 2; for (let k = 0; k < 256; k++) { const c = parseInt(px[k] || '0', 16) || 0; if (c) { g.fillStyle = MD.pal[c] || '#000'; g.fillRect(x0 + (k % 16) * q, y0 + Math.floor(k / 16) * q, q, q); } } } else if (face) fillText(g, String(deck[i] + 1), x + cw / 2, y + ch / 2 + 6, '#fff', 18, 'center'); if (i === s.cur) { g.strokeStyle = '#fff'; g.lineWidth = 2; g.strokeRect(x, y, cw, ch); } }
            fillText(g, 'TRIES LEFT ' + s.tries, 4, 14, '#fff', 9); fillText(g, 'SCORE ' + s.score, W - 4, 14, '#fff', 9, 'right'); end(g, s); } };
    };

    /* ---------------------------------------------------------------- maze chase (eat the dots, avoid the ghosts; original maze) */
    A.MAZE = ['###################', '#o.......#.......o#', '#.##.###.#.###.##.#', '#.................#', '#.##.#.#####.#.##.#', '#....#...#...#....#', '####.###.G.###.####', '#....#.......#....#', '#.##.#.#####.#.##.#', '#.................#', '#.##.###.#.###.##.#', '#o.......P.......o#', '###################'];
    A.MAZE_DESIGN = () => ({ rows: A.MAZE.slice() });
    /* a maze is usable when it is 19 x 13, has exactly one P (player) and one G (ghost start), at least one dot and every dot can be reached from P; returns a list of problems (empty = fine) */
    A.mazeCheck = rows => { const bad = []; if (!Array.isArray(rows) || rows.length !== 13 || rows.some(r => typeof r !== 'string' || r.length !== 19 || /[^#.oPG ]/.test(r))) return ['The maze must be 19 wide and 13 tall.']; const all = rows.join(''); if ((all.match(/P/g) || []).length !== 1) bad.push('Place exactly one player start (P).'); if ((all.match(/G/g) || []).length !== 1) bad.push('Place exactly one ghost start (G).'); const dots = (all.match(/[.o]/g) || []).length; if (!dots) bad.push('Add at least one dot.'); if (!bad.length) { const i = all.indexOf('P'), seen = new Set([i]), q = [i]; while (q.length) { const c = q.shift(), x = c % 19, y = (c / 19) | 0; for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const nx = x + dx, ny = y + dy; if (nx < 0 || ny < 0 || nx > 18 || ny > 12) continue; const n = ny * 19 + nx; if (all[n] !== '#' && !seen.has(n)) { seen.add(n); q.push(n); } } } let miss = 0; for (let n = 0; n < all.length; n++) if (/[.o]/.test(all[n]) && !seen.has(n)) miss++; if (miss) bad.push(miss + ' dot(s) cannot be reached from the player start.'); } return bad; };
    A.maze = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.maze, cfg), r = rng(o.seed || 1), MZ = C.design && C.design.rows && !A.mazeCheck(C.design.rows).length ? C.design.rows : A.MAZE, g0 = MZ.map(row => row.split('')), RW = g0.length, CW = g0[0].length, DX = [1, 0, -1, 0], DY = [0, 1, 0, -1], nG = Math.max(0, Math.min(3, C.ghosts | 0));
        let start = [9, 11], gs = [9, 6]; g0.forEach((row, y) => row.forEach((c, x) => { if (c === 'P') { start = [x, y]; g0[y][x] = ' '; } if (c === 'G') { gs = [x, y]; g0[y][x] = ' '; } }));
        const s = { status: 'play', score: 0, lives: C.lives, grid: g0, px: start[0], py: start[1], dir: 0, want: 0, fright: 0, t: 0, dots: 0, last: {}, ghosts: [] };
        s.grid.forEach(row => row.forEach(c => { if (c === '.' || c === 'o') s.dots++; }));
        const free = (x, y) => y >= 0 && y < RW && x >= 0 && x < CW && s.grid[y][x] !== '#', reset = () => { s.px = start[0]; s.py = start[1]; s.dir = 0; s.want = 0; s.ghosts = []; for (let i = 0; i < nG; i++) s.ghosts.push({ x: gs[0] + (i - 1), y: gs[1], dir: 0, dead: 0 }); }; reset();
        const hit = () => { for (const gh of s.ghosts) if (gh.x === s.px && gh.y === s.py) { if (s.fright > 0) { s.score += 200; gh.x = gs[0]; gh.y = gs[1]; } else { s.lives--; if (s.lives <= 0) s.status = 'lose'; else { reset(); s.fright = 0; } return; } } };
        return { s, C, step(k) {
            if (s.status !== 'play') return; s.t++; if (k.ArrowRight) s.want = 0; else if (k.ArrowDown) s.want = 1; else if (k.ArrowLeft) s.want = 2; else if (k.ArrowUp) s.want = 3; if (s.fright > 0) s.fright--;
            if (s.t % Math.max(2, C.stepFrames) === 0) { if (free(s.px + DX[s.want], s.py + DY[s.want])) s.dir = s.want; if (free(s.px + DX[s.dir], s.py + DY[s.dir])) { s.px += DX[s.dir]; s.py += DY[s.dir]; } const c = s.grid[s.py][s.px]; if (c === '.') { s.grid[s.py][s.px] = ' '; s.dots--; s.score += 10; } else if (c === 'o') { s.grid[s.py][s.px] = ' '; s.dots--; s.score += 50; s.fright = C.powerFrames; } if (s.dots <= 0) { s.status = 'win'; return; } hit(); if (s.status !== 'play') return; }
            if (s.t % (Math.max(2, C.stepFrames) + (s.fright > 0 ? 4 : 2)) === 0) { for (const gh of s.ghosts) { let opts = [0, 1, 2, 3].filter(d => free(gh.x + DX[d], gh.y + DY[d]) && d !== (gh.dir + 2) % 4); if (!opts.length) opts = [(gh.dir + 2) % 4]; let d; if (s.fright > 0 || r() < .25) d = opts[Math.floor(r() * opts.length)]; else { d = opts.reduce((b, c) => (Math.abs(gh.x + DX[c] - s.px) + Math.abs(gh.y + DY[c] - s.py) < Math.abs(gh.x + DX[b] - s.px) + Math.abs(gh.y + DY[b] - s.py) ? c : b), opts[0]); } gh.dir = d; gh.x += DX[d]; gh.y += DY[d]; } hit(); }
        }, draw(g) {
            g.fillStyle = '#05050f'; g.fillRect(0, 0, W, H); const cs = 16, ox = (W - CW * cs) / 2, oy = 22;
            for (let y = 0; y < RW; y++) for (let x = 0; x < CW; x++) { const c = s.grid[y][x]; if (c === '#') { g.fillStyle = '#2a3cc8'; g.fillRect(ox + x * cs + 1, oy + y * cs + 1, cs - 2, cs - 2); } else if (c === '.') { g.fillStyle = '#f5e6b0'; g.fillRect(ox + x * cs + 7, oy + y * cs + 7, 3, 3); } else if (c === 'o') { g.fillStyle = '#fff'; g.beginPath(); g.arc(ox + x * cs + 8, oy + y * cs + 8, 5, 0, 7); g.fill(); } }
            g.fillStyle = C.color; g.beginPath(); g.arc(ox + s.px * cs + 8, oy + s.py * cs + 8, 7, 0, 7); g.fill();
            s.ghosts.forEach((gh, i) => { g.fillStyle = s.fright > 0 ? (s.fright < 90 && s.t % 10 < 5 ? '#fff' : '#3a6aff') : ['#e84a4a', C.color2, '#4ae8ff'][i % 3]; g.fillRect(ox + gh.x * cs + 2, oy + gh.y * cs + 2, 12, 12); });
            fillText(g, 'SCORE ' + s.score, 6, 14, '#fff', 9); fillText(g, 'LIVES ' + s.lives, W - 6, 14, '#fff', 9, 'right'); end(g, s); } };
    };

    /* ---------------------------------------------------------------- town / city builder */
    A.BUILD = [{ n: 'Road', c: 5, col: '#777' }, { n: 'House', c: 40, col: '#e8a85a', pop: 6 }, { n: 'Farm', c: 30, col: '#7ac84a', food: 8 }, { n: 'Shop', c: 60, col: '#4a9be8', cash: 6 }, { n: 'Park', c: 25, col: '#2a9a4a', joy: 1 }];
    A.sim = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.sim, cfg), s = { status: 'play', score: 0, cash: C.cash, g: Array.from({ length: C.h }, () => Array(C.w).fill(0)), cx: 0, cy: 0, sel: 1, pop: 0, food: 0, joy: 0, t: 0, day: 0, last: {}, msg: '' }, edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        const near = (x, y, t) => [[1, 0], [-1, 0], [0, 1], [0, -1]].some(([dx, dy]) => s.g[y + dy] && s.g[y + dy][x + dx] === t + 1);
        const tally = () => { s.pop = 0; s.food = 0; s.joy = 0; let shopIncome = 0; for (let y = 0; y < C.h; y++) for (let x = 0; x < C.w; x++) { const t = s.g[y][x] - 1; if (t < 0) continue; const b = A.BUILD[t]; if (b.pop && near(x, y, 0)) s.pop += b.pop; if (b.food) s.food += b.food; if (b.joy) s.joy += b.joy; if (b.cash && near(x, y, 0)) shopIncome += b.cash; } s.income = shopIncome + Math.floor(s.pop * .8); };
        tally(); return { s, C, step(k) {
            if (s.status !== 'play') return; s.t++; if (edge(k, 'ArrowLeft')) s.cx = Math.max(0, s.cx - 1); if (edge(k, 'ArrowRight')) s.cx = Math.min(C.w - 1, s.cx + 1); if (edge(k, 'ArrowUp')) s.cy = Math.max(0, s.cy - 1); if (edge(k, 'ArrowDown')) s.cy = Math.min(C.h - 1, s.cy + 1); if (edge(k, 'x')) s.sel = (s.sel + 1) % A.BUILD.length;
            if (edge(k, 'z')) { const b = A.BUILD[s.sel]; if (s.g[s.cy][s.cx]) { s.g[s.cy][s.cx] = 0; s.cash += Math.floor(b.c / 2); s.msg = 'Bulldozed'; } else if (s.cash >= b.c) { s.cash -= b.c; s.g[s.cy][s.cx] = s.sel + 1; s.msg = 'Built ' + b.n; } else s.msg = 'Not enough cash'; tally(); }
            if (s.t % 120 === 0) { s.day++; const eat = Math.ceil(s.pop / 3), happy = s.food >= eat; s.cash += s.income + s.joy * 2; if (!happy) s.pop = Math.max(0, s.pop - 2); s.score = s.pop * 10 + s.cash; if (s.pop >= C.goalPop && happy) s.status = 'win'; if (s.day > 400) s.status = 'lose'; }
        }, draw(g) {
            g.fillStyle = '#3a8a3a'; g.fillRect(0, 0, W, H); const cs = Math.min(18, Math.floor((W - 8) / C.w)), ox = 4, oy = 24; for (let y = 0; y < C.h; y++) for (let x = 0; x < C.w; x++) { const t = s.g[y][x] - 1; g.fillStyle = (x + y) % 2 ? '#3f923f' : '#3a8a3a'; g.fillRect(ox + x * cs, oy + y * cs, cs, cs); if (t >= 0) { g.fillStyle = A.BUILD[t].col; g.fillRect(ox + x * cs + 1, oy + y * cs + 1, cs - 2, cs - 2); } }
            g.strokeStyle = '#fff'; g.strokeRect(ox + s.cx * cs, oy + s.cy * cs, cs, cs); fillText(g, `CASH ${s.cash}  POP ${s.pop}/${C.goalPop}  FOOD ${s.food}  DAY ${s.day}`, 4, 12, '#fff', 8); fillText(g, 'Build: ' + A.BUILD[s.sel].n + ' ($' + A.BUILD[s.sel].c + ')  ' + s.msg, 4, H - 6, '#ff0', 9); end(g, s); } };
    };

    /* ---------------------------------------------------------------- coloring book (colour by number) */
    A.PICS = { house: ['............', '.....22.....', '....2222....', '...222222...', '..22222222..', '.2222222222.', '.1111111111.', '.1133113311.', '.1133113311.', '.1111441111.', '.1111441111.', '............'],
        heart: ['............', '..111..111..', '.11111111111', '.11111111111', '.11111111111', '..111111111.', '...1111111..', '....11111...', '.....111....', '......1.....', '............', '............'],
        fish: ['............', '............', '...2222.....', '..222222..3.', '.22222222.33', '.2422222.333', '.22222222.33', '..222222..3.', '...2222.....', '............', '............', '............'] };
    A.PAINTCOL = ['#e84a4a', '#4a9be8', '#f5c542', '#4ae87a', '#2a2a2a'];
    A.paint = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.paint, cfg), pic = A.PICS[C.picture] || A.PICS.house, s = { status: 'play', score: 0, cx: 0, cy: 0, sel: 1, cells: pic.map(r => r.split('').map(ch => ch === '.' ? 0 : -1)), last: {}, left: 0 }, edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        s.left = pic.join('').replace(/\./g, '').length;
        return { s, C, step(k) {
            if (s.status !== 'play') return; if (edge(k, 'ArrowLeft')) s.cx = Math.max(0, s.cx - 1); if (edge(k, 'ArrowRight')) s.cx = Math.min(11, s.cx + 1); if (edge(k, 'ArrowUp')) s.cy = Math.max(0, s.cy - 1); if (edge(k, 'ArrowDown')) s.cy = Math.min(11, s.cy + 1); if (edge(k, 'x')) s.sel = s.sel % 4 + 1;
            if (edge(k, 'z') && pic[s.cy][s.cx] !== '.') { const want = +pic[s.cy][s.cx], was = s.cells[s.cy][s.cx]; s.cells[s.cy][s.cx] = s.sel; if (s.sel === want && was !== want) { s.score += 10; s.left--; } else if (s.sel !== want && was === want) { s.left++; s.score -= 10; } if (s.left <= 0) s.status = 'win'; }
        }, draw(g) {
            g.fillStyle = '#fff8e8'; g.fillRect(0, 0, W, H); const cs = 16, ox = 20, oy = 24; for (let y = 0; y < 12; y++) for (let x = 0; x < 12; x++) { const ch = pic[y][x]; if (ch === '.') continue; g.fillStyle = s.cells[y][x] > 0 ? A.PAINTCOL[s.cells[y][x] - 1] : '#eee'; g.fillRect(ox + x * cs, oy + y * cs, cs - 1, cs - 1); if (s.cells[y][x] < 1) fillText(g, ch, ox + x * cs + 8, oy + y * cs + 12, '#999', 9, 'center'); }
            g.strokeStyle = C.color; g.lineWidth = 2; g.strokeRect(ox + s.cx * cs, oy + s.cy * cs, cs - 1, cs - 1); for (let i = 1; i <= 4; i++) { g.fillStyle = A.PAINTCOL[i - 1]; g.fillRect(240, 40 + i * 28, 30, 22); fillText(g, String(i), 280, 56 + i * 28, '#333', 12); if (i === s.sel) { g.strokeStyle = '#000'; g.strokeRect(238, 38 + i * 28, 34, 26); } }
            fillText(g, C.title.toUpperCase() + '  Paint the numbers: 1=red 2=blue 3=yellow 4=green', 4, 12, '#333', 8); fillText(g, 'LEFT ' + s.left, 4, H - 4, '#333', 9); end(g, s); } };
    };

    /* ---------------------------------------------------------------- hoops (timing meter) */
    A.hoops = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.hoops, cfg), r = rng(o.seed || 1), s = { status: 'play', score: 0, made: 0, t: C.seconds * 60, meter: 0, dir: 1, ball: null, last: {}, aim: 0, msg: '', hx: W / 2 }, edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        return { s, C, step(k) {
            if (s.status !== 'play') return; s.t--; s.hx = W / 2 + Math.sin(s.t / 90) * 40; if (!s.ball) { s.aim = clamp(s.aim + ax(k) * .02, -.5, .5); s.meter += s.dir * C.meterSpeed; if (s.meter > 100 || s.meter < 0) { s.dir = -s.dir; s.meter = clamp(s.meter, 0, 100); } if (edge(k, 'z')) { const err = Math.abs(s.meter - 62); s.ball = { f: 0, good: err < 9 && Math.abs(s.aim) < .3, perfect: err < 3 }; s.msg = ''; } }
            else { s.ball.f++; if (s.ball.f > 60) { if (s.ball.good) { s.made++; s.score += s.ball.perfect ? 3 : 2; s.msg = s.ball.perfect ? 'PERFECT!' : 'SWISH!'; } else s.msg = 'MISS'; s.ball = null; s.meter = 0; } }
            if (s.t <= 0) s.status = s.made >= C.goal ? 'win' : 'lose';
        }, draw(g) {
            g.fillStyle = '#c8905a'; g.fillRect(0, 0, W, H); g.fillStyle = '#b07848'; g.fillRect(0, 150, W, 90); g.fillStyle = '#fff'; g.fillRect(s.hx - 22, 40, 44, 28); g.strokeStyle = C.color; g.lineWidth = 3; g.beginPath(); g.ellipse(s.hx, 72, 14, 4, 0, 0, 7); g.stroke();
            const bx = W / 2 + s.aim * 60, by = s.ball ? 200 - Math.sin(s.ball.f / 60 * Math.PI) * 120 - (s.ball.f / 60) * 60 : 200; g.fillStyle = C.color; g.beginPath(); g.arc(s.ball ? bx + (s.hx - bx) * s.ball.f / 60 : bx, by, 9, 0, 7); g.fill(); g.fillStyle = '#222'; g.fillRect(40, H - 24, 240, 10); g.fillStyle = '#4ae87a'; g.fillRect(40 + 240 * .53, H - 24, 240 * .18, 10); g.fillStyle = '#fff'; g.fillRect(40 + 2.4 * s.meter - 2, H - 28, 4, 18);
            fillText(g, `TIME ${Math.ceil(s.t / 60)}  MADE ${s.made}/${C.goal}  ${s.msg}`, 4, 12, '#fff', 9); fillText(g, 'SCORE ' + s.score, W - 4, 12, '#fff', 9, 'right'); end(g, s); } };
    };



    /* ---------------------------------------------------------------- basketball: 2-on-2 street game (NBA Jam / Street Hoops shape).
     * Arrows move, Z shoot or dunk (on defense: jump to block), X pass (on defense: steal), C turbo.
     * Every player has nine ratings (speed, shooting, three-point, dunk, passing, blocking, stealing, defense, stamina),
     * a skin tone, hair colour and a look (human, alien, robot, mascot, ghost). Hidden looks unlock through play.
     * Shot odds fall with distance and with a defender in your face; a dunk needs turbo and a clear lane. */
    A.BASKETBALL_LOOKS = [
        { id: 'human', name: 'Basketball player' },
        { id: 'alien', name: 'Alien' },
        { id: 'robot', name: 'Robot' },
        { id: 'mascot', name: 'Mascot' },
        { id: 'ghost', name: 'Ghost' }
    ];
    A.BASKETBALL_UNLOCK_KEY = 'nr.basketball.unlocked.v1';
    A.basketballHidden = () => ([
        { id: 'cosmo', name: 'Cosmo', look: 'alien', unlock: 'dunks', need: 3, unlocked: false, skin: '#77d66a', hair: '#2a1a4a', jersey: '#8a3ad8', shorts: '#2a1a4a', speed: 1.25, shooting: 1.05, three: 1.1, dunk: 1.25, passing: 1.2, blocking: 1.05, stealing: 1.15, defense: 1, stamina: 1.3 },
        { id: 'bolt', name: 'Bolt', look: 'robot', unlock: 'score', need: 21, unlocked: false, skin: '#b8c2d0', hair: '#4a5a70', jersey: '#38b8d8', shorts: '#22303c', speed: 1.1, shooting: 1.2, three: 1.25, dunk: .85, passing: 1.3, blocking: 1.15, stealing: .9, defense: 1.1, stamina: 1.35 },
        { id: 'mascot', name: 'Mascot', look: 'mascot', unlock: 'blocks', need: 3, unlocked: false, skin: '#c88a42', hair: '#4a2a14', jersey: '#f2c84a', shorts: '#8a3a1a', speed: .95, shooting: .9, three: .8, dunk: 1.45, passing: .85, blocking: 1.45, stealing: .8, defense: 1.3, stamina: .9 },
        { id: 'wisp', name: 'Wisp', look: 'ghost', unlock: 'steals', need: 3, unlocked: false, skin: '#d8e8ff', hair: '#9ab8e8', jersey: '#6a7ae8', shorts: '#3a4a9a', speed: 1.35, shooting: .95, three: 1, dunk: .7, passing: 1.35, blocking: .75, stealing: 1.45, defense: .85, stamina: 1.2 }
    ]);
    A.BASKETBALL_DESIGN = () => ({
        home: {
            name: 'Home', color: '#f58a42', trim: '#ffffff', shorts: '#8a3a1a', players: [
                { name: 'Ace', speed: 1.1, shooting: 1, three: 1, dunk: 1, passing: 1.1, blocking: .9, stealing: 1, defense: 1, stamina: 1.1, skin: '#d9a37a', hair: '#241a12' },
                { name: 'Big', speed: .85, shooting: .9, three: .8, dunk: 1.4, passing: .8, blocking: 1.3, stealing: .7, defense: 1.2, stamina: .85, skin: '#8d5a38', hair: '#111111' }
            ]
        },
        away: {
            name: 'Away', color: '#4ae8ff', trim: '#ffffff', shorts: '#1a3a5a', players: [
                { name: 'Flash', speed: 1.25, shooting: 1.1, three: 1.15, dunk: .8, passing: 1.2, blocking: .8, stealing: 1.2, defense: .9, stamina: 1.05, skin: '#c98d5e', hair: '#2a1a12' },
                { name: 'Tank', speed: .8, shooting: .85, three: .75, dunk: 1.3, passing: .75, blocking: 1.4, stealing: .8, defense: 1.3, stamina: .8, skin: '#5a3520', hair: '#111111' }
            ]
        },
        court: '#c8905a',
        scores: [],
        hidden: A.basketballHidden()
    });
    A.DEFAULTS.basketball = { title: 'Street Hoops', seconds: 90, goal: 21, skill: 1, turbo: 1, color: '#f58a42', color2: '#4ae8ff' };
    A.MODES.basketball = { name: 'Basketball (2-on-2 street game)', controls: 'Arrows move, Z shoot / dunk / block, X pass / steal, C turbo. At the buzzer, type your initials and press Enter', genres: ['basketball'] };
    A.basketball = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.basketball, cfg), r = rng(o.seed || 1);
        /* the court is seen from above, end to end: the hoops stand on the baselines, half-way down the court,
         * so the whole floor is used instead of only the top corners. */
        const COURT = { x0: 12, x1: W - 12, y0: 74, y1: H - 14 }, HX = [COURT.x0 + 28, COURT.x1 - 28], HY = (COURT.y0 + COURT.y1) / 2;
        const BD = C.design && C.design.home && C.design.away ? C.design : null, DEF = A.BASKETBALL_DESIGN();
        const TEAM = [BD ? BD.home : DEF.home, BD ? BD.away : DEF.away];
        const TC = [TEAM[0].color || C.color, TEAM[1].color || C.color2], COURTC = (BD && BD.court) || '#c8905a';
        const hidden = BD && Array.isArray(BD.hidden) ? BD.hidden : [];
        const readUnlocked = () => { try { return typeof localStorage !== 'undefined' ? JSON.parse(localStorage.getItem(A.BASKETBALL_UNLOCK_KEY) || '{}') : {}; } catch (e) { return {}; } };
        const writeUnlocked = u => { try { if (typeof localStorage !== 'undefined') localStorage.setItem(A.BASKETBALL_UNLOCK_KEY, JSON.stringify(u)); } catch (e) { } };
        const unlocked = readUnlocked();
        hidden.forEach(h => { if (h && unlocked[h.id]) h.unlocked = true; });
        const secret = hidden.find(h => h && h.unlocked);
        const scoreKey = 'nr.basketball.scores.' + String(C.title || 'street hoops').toLowerCase();
        const readScores = () => {
            let list = BD && Array.isArray(BD.scores) ? BD.scores.slice() : [];
            if (!list.length) { try { list = typeof localStorage !== 'undefined' ? JSON.parse(localStorage.getItem(scoreKey) || '[]') : []; } catch (e) { list = []; } }
            return list.filter(x => x && Number.isFinite(+x.score)).sort((a, b) => b.score - a.score).slice(0, 5);
        };
        const saveScores = list => { if (BD) BD.scores = list; try { if (typeof localStorage !== 'undefined') localStorage.setItem(scoreKey, JSON.stringify(list)); } catch (e) { } };
        const rate = (team, i, def) => {
            const src = def || (TEAM[team] && TEAM[team].players[i]) || {};
            return { name: src.name || '', speed: +src.speed || 1, shoot: +(src.shooting != null ? src.shooting : src.shoot) || 1, three: +src.three || 1,
                dunk: +src.dunk || 0, pass: +(src.passing != null ? src.passing : src.pass) || 1, block: +(src.blocking != null ? src.blocking : src.block) || 1,
                steal: +(src.stealing != null ? src.stealing : src.steal) || 1, def: +(src.defense != null ? src.defense : src.def) || 1, stamina: +src.stamina || 1,
                skin: src.skin || '#d9a37a', hair: src.hair || '#241a12', jersey: src.jersey || null, shorts: src.shorts || null, look: src.look || 'human' };
        };
        const mk = (team, i, x, y, def) => {
            const R = rate(team, i, def), T = TEAM[team] || {};
            return { team, i, x, y, z: 0, vz: 0, face: team ? -1 : 1, st: 0, cool: 0, turbo: 100, r: R, look: R.look,
                jersey: R.jersey || T.color || TC[team], shorts: R.shorts || T.shorts || '#222222', trim: T.trim || '#ffffff', skin: R.skin, hair: R.hair,
                passT: 0, celebT: 0, moving: 0, runT: 0, runPhase: 0 };
        };
        const s = { status: 'play', score: [0, 0], t: C.seconds * 60, P: [mk(0, 0, 80, 150), mk(0, 1, 110, 120, secret), mk(1, 0, 230, 150), mk(1, 1, 200, 120)],
            ball: { x: 80, y: 150, z: 14, vx: 0, vy: 0, vz: 0, h: 0, shot: null }, ctl: 0, last: {}, msg: '', msgT: 0, hang: 0, poss: 0,
            shotClock: 24 * 60, combo: 0, pass: null, scores: readScores(), entry: '', newUnlocks: [],
            stats: { points: 0, dunks: 0, blocks: 0, steals: 0, passes: 0 }, hoops: { home: [HX[1], HY], away: [HX[0], HY] } };
        const edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        const tgt = t => HX[t ? 0 : 1];
        const say = (m, n = 70) => { s.msg = m; s.msgT = n; };
        if (secret) say('SECRET: ' + secret.name, 150);
        const holder = () => s.ball.h >= 0 && s.ball.h !== null && s.ball.shot === null ? s.P[s.ball.h] : null;
        const segDist = (px, py, ax, ay, bx, by) => { const dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy; const u = l ? clamp(((px - ax) * dx + (py - ay) * dy) / l, 0, 1) : 0; return dist(px, py, ax + dx * u, ay + dy * u); };
        const shade = (hex, k) => { const h = String(hex || '#888888').replace('#', ''); const n = parseInt(h.length === 3 ? h.split('').map(x => x + x).join('') : h, 16); if (!Number.isFinite(n)) return hex; return '#' + [n >> 16 & 255, n >> 8 & 255, n & 255].map(v => Math.max(0, Math.min(255, Math.round(v * k))).toString(16).padStart(2, '0')).join(''); };
        const startPass = (from, to) => { if (!from || !to) return; const b = s.ball; b.h = null; b.shot = null; b.vx = b.vy = b.vz = 0; from.passT = 18; from.st = 4; if (from.team === 0) s.stats.passes++; say('PASS', 28); s.pass = { from, to, x: b.x, y: b.y, z: b.z, t: 0, dur: Math.max(9, 18 - from.r.pass * 4) }; };
        const sc = (t, n, how, scorer) => {
            s.score[t] += n; if (t === 0) s.stats.points += n; say(how + (n === 3 ? ' THREE!' : '!'), 90); s.ball.h = null; s.ball.shot = null;
            const p = scorer || s.P[t ? 2 : 0]; p.celebT = 110; p.celebKind = how === 'SLAM DUNK' ? 'dunk' : 'shot';
            s.P[0].x = 70; s.P[1].x = 110; s.P[2].x = 230; s.P[3].x = 200; s.P.forEach((q, i) => { q.y = HY + (i % 2 ? 30 : -30); q.z = 0; q.vz = 0; q.st = 0; });
            s.ball.h = t ? 0 : 2; s.shotClock = 24 * 60; s.poss = t ? 0 : 1; s.combo = 0;
            if ((s.score[t] >= C.goal && Math.abs(s.score[0] - s.score[1]) >= 2) || s.score[t] >= +C.goal + 10) { checkUnlocks(); s.status = 'entry'; s.entry = ''; }
        };
        const shootOdds = p => {
            const d = dist(p.x, p.y, tgt(p.team), HY), three = d > 96;
            const dq = s.P.filter(q => q.team !== p.team).sort((a, b) => dist(p.x, p.y, a.x, a.y) - dist(p.x, p.y, b.x, b.y))[0];
            const def = dq ? dist(p.x, p.y, dq.x, dq.y) : 99;
            const base = 0.88 - d / 330 - (def < 26 ? .3 * dq.r.def * (1 - def / 26) : 0);
            return clamp(base * p.r.shoot * (three ? p.r.three : 1) + (p.team ? -(C.skill - 1) * .08 : 0), .06, .95);
        };
        const doShot = (p, dunk) => {
            const b = s.ball, t = tgt(p.team); b.h = null;
            if (dunk) { p.vz = 4.6; p.st = 3; s.hang = 22; if (p.team === 0) s.stats.dunks++; b.shot = { p, dunk: true, odds: .98, f: 0, tx: t }; return; }
            p.vz = 3.2; const od = shootOdds(p), three = dist(p.x, p.y, t, HY) > 96;
            b.shot = { p, dunk: false, odds: od, f: 0, tx: t, three, good: r() < od, sx: b.x, sy: b.y };
        };
        const nearest = (t, x, y, ex) => s.P.filter(q => q.team === t && q !== ex).sort((a, b) => dist(a.x, a.y, x, y) - dist(b.x, b.y, x, y))[0];
        const move = (p, dx, dy, sp) => {
            const n = Math.hypot(dx, dy) || 1, run = p.turbo > 0 && p.runT;
            const v = (sp + (run ? 1.1 : 0)) * (p.team ? C.skill > 1 ? 1.05 : 1 : 1) * p.r.speed;
            p.x = clamp(p.x + dx / n * v, COURT.x0, COURT.x1); p.y = clamp(p.y + dy / n * v * .8, COURT.y0, COURT.y1);
            if (Math.abs(dx) > .3) p.face = Math.sign(dx);
            if (dx || dy) { p.moving = 1; p.runPhase += 1; }
        };
        const ai = (p, k) => {
            const b = s.ball, h = holder(), mine = h && h.team === p.team, t = tgt(p.team);
            if (p.z > 0 || p.cool > 0) { p.cool--; return; }
            if (h === p) {
                move(p, t - p.x, HY - p.y, 1.5); const d = dist(p.x, p.y, t, HY);
                if (d < 38 && p.turbo > 20 && r() < .06 * p.r.dunk) doShot(p, true);
                else if ((d < 96 && r() < .02 * C.skill) || s.shotClock < 70 || (d < 130 && r() < .006)) doShot(p, false);
                else if (r() < .008) { const m = nearest(p.team, p.x, p.y, p); if (m) startPass(p, m); }
                return;
            }
            if (mine) { const spot = [[t + (p.team ? 70 : -70), 126], [t + (p.team ? 120 : -120), 160]][p.i]; move(p, spot[0] - p.x, spot[1] - p.y, 1.1); return; }
            if (h) {
                const mark = s.P.filter(q => q.team === h.team).sort((a, c) => (a === h) - (c === h)).filter(q => q !== h)[0], tg2 = p.i === 0 ? h : mark;
                move(p, tg2.x - p.x, tg2.y - p.y, 1.25 * (C.skill > 1 ? 1.1 : 1));
                if (p.i === 0 && dist(p.x, p.y, h.x, h.y) < 14 && r() < clamp(.03 + p.r.steal * .035, .02, .14)) {
                    if (r() < .55) { b.h = p.team * 2 + p.i; if (p.team === 0) s.stats.steals++; say('STEAL!'); } else p.cool = 14;
                }
                if (p.i === 0 && s.ball.shot === null && dist(p.x, p.y, h.x, h.y) < 24 && r() < .01 * p.r.block) p.vz = 3 * p.r.block;
                return;
            }
            move(p, b.x - p.x, b.y - p.y, 1.3);
        };
        const submitEntry = () => {
            const name = (s.entry || 'YOU').toUpperCase().replace(/[^A-Z0-9]/g, '').slice(0, 3).padEnd(3, ' ');
            const row = { name, score: s.score[0], cpu: s.score[1], win: s.score[0] > s.score[1] };
            const list = ((BD && Array.isArray(BD.scores) ? BD.scores : s.scores) || []).concat(row).sort((a, b) => b.score - a.score).slice(0, 5);
            s.scores = list; saveScores(list); s.status = 'scoreboard'; s.entry = '';
        };
        const checkUnlocks = () => {
            if (!BD || !Array.isArray(BD.hidden)) return;
            const won = s.score[0] > s.score[1];
            for (const h of BD.hidden) {
                if (!h || h.unlocked) continue;
                const need = Math.max(1, +h.need || 1);
                const done = h.unlock === 'dunks' ? s.stats.dunks >= need : h.unlock === 'score' ? s.score[0] >= need
                    : h.unlock === 'blocks' ? s.stats.blocks >= need : h.unlock === 'steals' ? s.stats.steals >= need
                        : h.unlock === 'win' ? won && s.score[0] - s.score[1] >= need : false;
                if (done) { h.unlocked = true; s.newUnlocks.push(h.name); unlocked[h.id] = true; }
            }
            if (s.newUnlocks.length) { writeUnlocked(unlocked); say('UNLOCKED: ' + s.newUnlocks.join(', '), 220); }
        };
        const drawPlayer = (g, p) => {
            const y = p.y - p.z, face = p.face || 1, run = p.moving ? Math.sin(p.runPhase * .45) * 3 : 0;
            const hip = y - 12, chest = y - 25, head = y - 31, passing = p.passT > 0, blocking = p.st === 2 || (p.z > 3 && p.st !== 3), dunking = p.st === 3, celebrating = p.celebT > 0;
            const skin = p.skin || '#d9a37a', jersey = p.jersey || TC[p.team] || '#f58a42', shorts = p.shorts || shade(jersey, .55), trim = p.trim || '#ffffff';
            if (p.look === 'ghost') g.globalAlpha = .76;
            g.fillStyle = 'rgba(0,0,0,.32)'; g.beginPath(); g.ellipse(p.x, p.y + 1, 7, 3, 0, 0, 7); g.fill();
            g.lineCap = 'round';
            g.strokeStyle = shade(shorts, .78); g.lineWidth = 4;
            g.beginPath(); g.moveTo(p.x - 3, hip); g.lineTo(p.x - 4 + run, y - 3); g.stroke();
            g.beginPath(); g.moveTo(p.x + 3, hip); g.lineTo(p.x + 4 - run, y - 3); g.stroke();
            g.strokeStyle = '#202024'; g.lineWidth = 3;
            g.beginPath(); g.moveTo(p.x - 5 + run, y - 2); g.lineTo(p.x - 1 + run, y - 2); g.stroke();
            g.beginPath(); g.moveTo(p.x + 1 - run, y - 2); g.lineTo(p.x + 5 - run, y - 2); g.stroke();
            g.fillStyle = jersey; g.beginPath(); g.moveTo(p.x - 6, chest); g.lineTo(p.x + 6, chest); g.lineTo(p.x + 5, hip + 1); g.lineTo(p.x - 5, hip + 1); g.closePath(); g.fill();
            g.fillStyle = trim; g.fillRect(p.x - 6, chest + 5, 12, 2);
            g.strokeStyle = skin; g.lineWidth = 3;
            if (passing) {
                g.beginPath(); g.moveTo(p.x + face * 3, chest + 2); g.lineTo(p.x + face * 13, chest + 5); g.stroke();
                g.beginPath(); g.moveTo(p.x - face * 3, chest + 3); g.lineTo(p.x - face * 8, hip - 1); g.stroke();
            } else if (blocking || dunking || celebrating) {
                const up = dunking ? 18 : 14;
                g.beginPath(); g.moveTo(p.x - 4, chest + 2); g.lineTo(p.x - 8, chest - up); g.stroke();
                g.beginPath(); g.moveTo(p.x + 4, chest + 2); g.lineTo(p.x + 8, chest - up); g.stroke();
            } else {
                g.beginPath(); g.moveTo(p.x - 4, chest + 2); g.lineTo(p.x - 8 - run, hip - 1); g.stroke();
                g.beginPath(); g.moveTo(p.x + 4, chest + 2); g.lineTo(p.x + 8 + run, hip - 1); g.stroke();
            }
            if (p.look === 'robot') {
                g.fillStyle = p.hair || '#4a5a70'; g.fillRect(p.x - 6, head - 5, 12, 10); g.fillStyle = '#9ff'; g.fillRect(p.x - 4, head - 2, 3, 2); g.fillRect(p.x + 1, head - 2, 3, 2);
                g.strokeStyle = '#9ff'; g.lineWidth = 1; g.beginPath(); g.moveTo(p.x, head - 5); g.lineTo(p.x, head - 10); g.stroke();
            } else if (p.look === 'alien') {
                g.fillStyle = skin; g.beginPath(); g.ellipse(p.x, head, 7, 7.5, 0, 0, 7); g.fill();
                g.fillStyle = '#101018'; g.beginPath(); g.ellipse(p.x - 3, head - 1, 2.2, 3, .3, 0, 7); g.fill(); g.beginPath(); g.ellipse(p.x + 3, head - 1, 2.2, 3, -.3, 0, 7); g.fill();
                g.strokeStyle = skin; g.lineWidth = 1.5; g.beginPath(); g.moveTo(p.x - 3, head - 6); g.lineTo(p.x - 6, head - 11); g.stroke(); g.beginPath(); g.moveTo(p.x + 3, head - 6); g.lineTo(p.x + 6, head - 11); g.stroke();
                g.fillStyle = '#ffe14a'; g.beginPath(); g.arc(p.x - 6, head - 11, 1.2, 0, 7); g.fill(); g.beginPath(); g.arc(p.x + 6, head - 11, 1.2, 0, 7); g.fill();
            } else if (p.look === 'mascot') {
                g.fillStyle = skin; g.beginPath(); g.arc(p.x - 6, head - 5, 3.2, 0, 7); g.fill(); g.beginPath(); g.arc(p.x + 6, head - 5, 3.2, 0, 7); g.fill();
                g.beginPath(); g.arc(p.x, head, 7, 0, 7); g.fill(); g.fillStyle = '#f4e0c0'; g.beginPath(); g.ellipse(p.x, head + 3, 4, 2.5, 0, 0, 7); g.fill();
                g.fillStyle = '#202024'; g.beginPath(); g.arc(p.x - 2.5, head - 1, 1, 0, 7); g.fill(); g.beginPath(); g.arc(p.x + 2.5, head - 1, 1, 0, 7); g.fill(); g.beginPath(); g.arc(p.x, head + 2, 1.2, 0, 7); g.fill();
            } else {
                g.fillStyle = skin; g.beginPath(); g.arc(p.x, head, 5.5, 0, 7); g.fill();
                g.fillStyle = p.hair || '#241a12'; g.beginPath(); g.arc(p.x, head - 2, 5.3, Math.PI, 0); g.fill();
                g.fillStyle = '#202024'; g.beginPath(); g.arc(p.x - 2, head, .9, 0, 7); g.fill(); g.beginPath(); g.arc(p.x + 2, head, .9, 0, 7); g.fill();
            }
            if (p.look === 'ghost') g.globalAlpha = 1;
        };
        const drawCourt = g => {
            g.fillStyle = '#161c2c'; g.fillRect(0, 0, W, H);
            g.fillStyle = COURTC; g.fillRect(COURT.x0, COURT.y0, COURT.x1 - COURT.x0, COURT.y1 - COURT.y0);
            for (let x = COURT.x0; x < COURT.x1; x += 26) { g.fillStyle = 'rgba(255,255,255,.045)'; g.fillRect(x, COURT.y0, 13, COURT.y1 - COURT.y0); }
            g.strokeStyle = 'rgba(255,255,255,.9)'; g.lineWidth = 1.5; g.strokeRect(COURT.x0, COURT.y0, COURT.x1 - COURT.x0, COURT.y1 - COURT.y0);
            g.beginPath(); g.moveTo(W / 2, COURT.y0); g.lineTo(W / 2, COURT.y1); g.stroke();
            g.beginPath(); g.arc(W / 2, HY, 22, 0, 7); g.stroke();
            for (let t = 0; t < 2; t++) {
                const x = HX[t], dir = t ? -1 : 1, base = t ? COURT.x1 : COURT.x0;
                g.strokeStyle = 'rgba(255,255,255,.9)'; g.lineWidth = 1.5;
                g.strokeRect(dir > 0 ? base + 4 : base - 56, HY - 27, 52, 54);              /* the key, on the end line */
                g.beginPath(); g.arc(base + dir * 56, HY, 17, 0, 7); g.stroke();            /* free-throw circle */
                g.beginPath(); g.arc(x, HY, 78, dir > 0 ? -Math.PI / 2 : Math.PI / 2, dir > 0 ? Math.PI / 2 : Math.PI * 1.5); g.stroke();
                g.fillStyle = '#eeeeee'; g.fillRect(x - dir * 14, HY - 14, 3, 28);          /* backboard on the baseline */
                g.strokeStyle = TC[t] || '#e84a2a'; g.lineWidth = 2; g.beginPath(); g.arc(x, HY, 6, 0, 7); g.stroke();   /* rim */
                g.strokeStyle = 'rgba(255,255,255,.65)'; g.lineWidth = 1;
                for (let i = -1; i <= 1; i++) { g.beginPath(); g.moveTo(x + i * 5, HY - 2); g.lineTo(x + i * 2, HY + dir * 6); g.stroke(); }
            }
            g.strokeStyle = 'rgba(255,255,255,.9)'; g.lineWidth = 1.5;
        };
        const drawEntry = g => {
            g.fillStyle = 'rgba(0,0,0,.78)'; g.fillRect(0, 62, W, H - 62);
            fillText(g, s.score[0] > s.score[1] ? 'YOU WIN' : s.score[0] < s.score[1] ? 'GAME OVER' : 'TIED', W / 2, 92, s.score[0] > s.score[1] ? '#4ae87a' : '#ff6a6a', 22, 'center');
            fillText(g, `FINAL  ${s.score[0]} - ${s.score[1]}`, W / 2, 114, '#ffffff', 12, 'center');
            fillText(g, 'ENTER YOUR INITIALS', W / 2, 142, '#ffe14a', 11, 'center');
            for (let i = 0; i < 3; i++) {
                g.fillStyle = '#101018'; g.fillRect(W / 2 - 57 + i * 40, 154, 34, 38);
                g.strokeStyle = i === s.entry.length ? '#ffe14a' : '#888'; g.lineWidth = 2; g.strokeRect(W / 2 - 57 + i * 40, 154, 34, 38);
                fillText(g, s.entry[i] || '_', W / 2 - 40 + i * 40, 180, '#ffffff', 22, 'center');
            }
            fillText(g, 'TYPE A-Z / 0-9   BACKSPACE   ENTER', W / 2, 210, '#bfc8d8', 8, 'center');
            if (s.newUnlocks.length) fillText(g, 'UNLOCKED: ' + s.newUnlocks.join(' · '), W / 2, 226, '#ffd24a', 9, 'center');
        };
        const drawScores = g => {
            g.fillStyle = 'rgba(0,0,0,.82)'; g.fillRect(0, 62, W, H - 62);
            fillText(g, 'HIGH SCORES', W / 2, 90, '#ffe14a', 18, 'center');
            s.scores.forEach((row, i) => fillText(g, `${i + 1}. ${row.name}   ${row.score}${row.win ? '  W' : ''}`, W / 2 - 80, 118 + i * 20, i ? '#ffffff' : '#ffd24a', 11));
            fillText(g, 'PRESS A / Z TO PLAY AGAIN', W / 2, 224, '#bfc8d8', 9, 'center');
        };
        return { s, C, step(k) {
            if (s.status === 'entry') {
                for (const ch of 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789') if (s.entry.length < 3 && (edge(k, ch) || edge(k, ch.toLowerCase()))) s.entry += ch;
                if (edge(k, 'Backspace') && s.entry.length) s.entry = s.entry.slice(0, -1);
                if (edge(k, 'Enter')) submitEntry();
                return;
            }
            if (s.status !== 'play') return;
            s.t--; s.shotClock--; if (s.msgT > 0) s.msgT--;
            const b = s.ball, h0 = holder();
            s.P.forEach(p => { if (p.passT > 0) p.passT--; if (p.passT === 0 && p.st === 4) p.st = 0; if (p.celebT > 0) p.celebT--; p.moving = 0; });
            if (s.t <= 0) {
                if (s.score[0] === s.score[1]) { s.t = 20 * 60; say('OVERTIME!'); return; }
                checkUnlocks(); s.status = 'entry'; s.entry = ''; return;
            }
            if (s.shotClock <= 0 && h0) { s.shotClock = 24 * 60; if (h0.team === 0) { b.h = 2; say('SHOT CLOCK!'); } else { b.h = 0; say('SHOT CLOCK!'); } }
            if (s.pass) {
                const P = s.pass; P.t++; const u = Math.min(1, P.t / P.dur);
                b.x = P.x + (P.to.x - P.x) * u; b.y = P.y + (P.to.y - P.y) * u; b.z = P.z + Math.sin(u * Math.PI) * 14;
                if (u >= 1) {
                    let thief = null;
                    for (const q of s.P) if (q.team !== P.from.team && q !== P.from && segDist(q.x, q.y, P.x, P.y, P.to.x, P.to.y) < 11 && r() < clamp(.04 + q.r.steal * .16 - P.from.r.pass * .04, .02, .45)) { thief = q; break; }
                    if (thief) { b.h = thief.team * 2 + thief.i; if (thief.team === 0) s.stats.steals++; say('INTERCEPTED!', 90); }
                    else b.h = P.to.team * 2 + P.to.i;
                    s.pass = null;
                }
            }
            const me = h0 && h0.team === 0 ? h0 : nearest(0, b.x, b.y), mate = s.P[me === s.P[0] ? 1 : 0];
            const mx = ax(k), my = ay(k), tb = !!k.c && me.turbo > 0; me.runT = tb;
            me.turbo = clamp(me.turbo + (tb && (mx || my) ? -1.1 * C.turbo / Math.max(.5, me.r.stamina) : .35 * me.r.stamina), 0, 100);
            if (mx || my) move(me, mx, my, 1.7);
            if (edge(k, 'z') && me.z === 0) {
                if (h0 === me) { const d = dist(me.x, me.y, tgt(0), HY); doShot(me, d < 38 && tb && me.r.dunk > .3); }
                else if (h0 && h0.team === 1) { me.vz = 3.4 * (0.8 + me.r.block * .25); me.st = 2; }
            }
            if (edge(k, 'x')) {
                if (h0 === me) startPass(me, mate);
                else if (h0 && h0.team === 1 && dist(me.x, me.y, h0.x, h0.y) < 22) {
                    if (r() < clamp(.12 + me.r.steal * .28 - h0.r.pass * .06, .08, .7)) { b.h = me.i; if (me.team === 0) s.stats.steals++; say('STEAL!'); }
                    else me.cool = 12;
                } else if (!h0 && b.shot === null && dist(me.x, me.y, b.x, b.y) < 30) b.h = me.i;
            }
            s.P.forEach(p => { if (p !== me) ai(p, k); });
            s.P.forEach(p => { if (p.vz !== 0 || p.z > 0) { p.z += p.vz; p.vz -= .32; if (p.z <= 0) { p.z = 0; p.vz = 0; p.st = 0; } if (p.st === 3 && p.vz < 0 && s.hang-- > 0) { p.vz = 0; p.z = Math.max(p.z, 14); } } });
            if (b.shot && b.shot.dunk) {
                const p = b.shot.p; b.x = p.x + p.face * 4; b.y = p.y; b.z = 24 + p.z; p.x += (b.shot.tx - p.x) * .1; b.shot.f++;
                if (b.shot.f > 14) {
                    const blocker = s.P.find(q => q.team !== p.team && q.z > 8 && dist(q.x, q.y, p.x, p.y) < 18);
                    if (blocker && r() < clamp(.08 + blocker.r.block * .36, .06, .6)) { if (blocker.team === 0) s.stats.blocks++; say('BLOCKED!'); b.shot = null; b.h = null; b.vx = (r() - .5) * 3; b.vy = (r() - .5) * 2; b.vz = 2; }
                    else sc(p.team, 2, 'SLAM DUNK', p);
                    return;
                }
            } else if (b.shot) {
                const sh = b.shot, p = sh.p; sh.f++; const u = sh.f / 50;
                b.x = sh.sx + (sh.tx - sh.sx) * u; b.y = sh.sy + (HY - sh.sy) * u; b.z = 12 + Math.sin(u * Math.PI) * 54;
                const blk = s.P.find(q => q.team !== p.team && q.z > 10 && dist(q.x, q.y, p.x, p.y) < 20 && sh.f < 10);
                if (blk && r() < clamp(.12 + blk.r.block * .3 + blk.r.def * .08 - p.r.shoot * .05, .05, .75)) { if (blk.team === 0) s.stats.blocks++; say('REJECTED!'); b.shot = null; b.h = null; b.vx = (r() - .5) * 3; b.vy = (r() - .5) * 2; b.vz = 2; }
                else if (sh.f >= 50) {
                    if (sh.good) sc(p.team, sh.three ? 3 : 2, 'SWISH', p);
                    else { say('MISS'); b.shot = null; b.h = null; b.vx = (r() - .5) * 3 + (p.team ? 1 : -1); b.vy = (r() - .5) * 2; b.vz = 2.4; }
                    return;
                }
            }
            const h = holder();
            if (h) { b.x = h.x + h.face * 8; b.y = h.y; b.z = 10 + h.z + Math.abs(Math.sin(s.t / 5)) * 6; }
            else if (!b.shot && !s.pass) {
                b.x = clamp(b.x + b.vx, COURT.x0, COURT.x1); b.y = clamp(b.y + b.vy, COURT.y0 - 10, COURT.y1); b.vz -= .22; b.z += b.vz;
                if (b.z < 2) { b.z = 2; b.vz = Math.abs(b.vz) * .5; b.vx *= .9; b.vy *= .9; }
                if (b.z < 22) {
                    const q = s.P.filter(p => dist(p.x, p.y, b.x, b.y) < 14).sort((a, c) => dist(a.x, a.y, b.x, b.y) - dist(c.x, c.y, b.x, b.y))[0];
                    if (q) { b.h = q.team * 2 + q.i; b.vx = b.vy = 0; if (q.team !== s.poss) { s.poss = q.team; s.shotClock = 24 * 60; } }
                }
            }
        }, draw(g) {
            drawCourt(g);
            const list = s.P.slice().sort((a, b) => a.y - b.y), b = s.ball;
            for (const p of list) drawPlayer(g, p);
            g.fillStyle = 'rgba(0,0,0,.25)'; g.beginPath(); g.ellipse(b.x, b.y + 2, 4, 2, 0, 0, 7); g.fill();
            g.fillStyle = '#f58a42'; g.beginPath(); g.arc(b.x, b.y - b.z, 3.6, 0, 7); g.fill(); g.strokeStyle = '#222'; g.lineWidth = 1; g.stroke();
            const me = holder() && holder().team === 0 ? holder() : nearest(0, b.x, b.y);
            if (me && me.r.name) fillText(g, me.r.name, me.x, me.y - me.z - 44, '#ffe38a', 7, 'center');
            if (me) { g.fillStyle = '#ffe38a'; g.beginPath(); g.moveTo(me.x, me.y - me.z - 35); g.lineTo(me.x - 4, me.y - me.z - 41); g.lineTo(me.x + 4, me.y - me.z - 41); g.fill(); }
            fillText(g, `${C.title}`, 4, 12, '#fff', 9);
            fillText(g, `YOU ${s.score[0]}  -  ${s.score[1]} CPU   ${Math.ceil(Math.max(0, s.t) / 60)}s`, W / 2, 26, '#ffe38a', 10, 'center');
            fillText(g, `CLOCK ${Math.ceil(Math.max(0, s.shotClock) / 60)}   HIGH ${s.scores[0] ? s.scores[0].score : 0}`, W - 4, 12, '#fff', 8, 'right');
            g.fillStyle = '#222'; g.fillRect(8, 36, 60, 5); g.fillStyle = '#ffd24a'; g.fillRect(8, 36, 60 * me.turbo / 100, 5); fillText(g, 'TURBO', 8, 50, '#fff', 7);
            if (s.msgT > 0) fillText(g, s.msg, W / 2, 62, '#fff', 12, 'center');
            if (s.status === 'entry') drawEntry(g);
            else if (s.status === 'scoreboard') drawScores(g);
            else end(g, s);
        } };
    };

    /* ---------------------------------------------------------------- cast looks (Bmac and the squad, in the game) */
    /* The Characters tab stores small numbers (skin, hair, top, pants). These are the colours every engine draws them with,
     * so a change in Characters shows up in the game itself instead of only in the character sheet. */
    A.CAST_PAL = {
        skin: ['#f2c9a0', '#e2b48c', '#c98d5e', '#a76a3f', '#7d4b2a', '#5a3520', '#f7dcc0', '#8d5a38'],
        hair: ['#241a12', '#4a2c18', '#8a5a2a', '#c8a04a', '#d8d8d8', '#7a1f1f', '#2a2a2a', '#6a3a8a'],
        top: ['#3a4a60', '#7a2a2a', '#2f5a38', '#8a7a4a', '#5a3a6a', '#2a2a2a', '#a86a2a', '#4a7a8a', '#8a3a6a', '#6a7a3a'],
        pants: ['#2a3140', '#3a2a1a', '#1f2a3a', '#4a4a3a', '#5a2a2a']
    };
    /* one cast entry -> the colours the engine draws ({ name, skin, hair, top, pants }) */
    A.castLook = c => {
        const P = A.CAST_PAL, pick = (list, i, fb) => list[Math.abs((i == null ? 0 : i) | 0) % list.length] || fb;
        return { name: (c && c.name) || '', skin: pick(P.skin, c && c.skin, P.skin[1]), hair: pick(P.hair, c && c.hair, P.hair[0]), top: pick(P.top, c && c.top, P.top[0]), pants: pick(P.pants, c && c.pants, P.pants[0]) };
    };
    /* who plays which part: role 'hero' is Bmac, role 'ally' the squad, role 'boss' the enemy commander.
     * Without roles the first cast member is the hero, the next two are the squad and a cast of four or more
     * puts its last member in command of the enemy. */
    A.militaryCast = C => {
        const list = (C && Array.isArray(C.cast) ? C.cast : []).filter(c => c && c.name), role = c => (c && c.role) || '';
        const by = r => list.filter(c => role(c) === r);
        const hero = by('hero')[0] || list[0] || null;
        let allies = by('ally'), boss = by('boss')[0] || null;
        if (!allies.length) allies = list.filter(c => c !== hero && c !== boss).slice(0, 2);
        if (!boss && list.length > 3) boss = list[list.length - 1];
        return { hero: hero ? A.castLook(hero) : null, allies: allies.filter(c => c !== hero && c !== boss).slice(0, 2).map(A.castLook), boss: boss ? A.castLook(boss) : null };
    };
    /* a military cfg that carries the project's cast, so the preview, the timeline and the tests all play the same squad */
    A.withCast = (cfg, cast) => Object.assign({}, cfg || {}, { cast: Array.isArray(cast) ? cast : [] });

    /* ---------------------------------------------------------------- military shooter (modern military shooter / shielded style): campaign missions and zombie mode */
    /* ---- the arsenal: UNSC firearms and Covenant energy weapons (Halo-style). Every row is editable in the Arcade tab.
     * Beyond the old numbers each row carries its behaviour:
     *   burst        shots per trigger pull (the battle rifle fires three before it can fire again)
     *   projectile   the shot flies (rocket, needler, plasma) instead of hitting instantly
     *   splash       blast radius in metres for a projectile, on top of its direct damage
     *   homing       how hard needles bend toward the target (0 = straight line)
     *   supercombine needles it takes in one target before they all detonate
     *   overheat     heat added per shot; at 100 the plasma rifle locks until it cools
     *   scope        zoom the sniper gets while aiming
     *   melee        the energy sword: no bullets, a lunge and a wide arc instead
     * A project may override any field per weapon (cfg.weapons[id]); the engine merges them. */
    A.WEAPONS = [
        { id: 'pistol', name: 'M6D Magnum', short: 'M6D', kind: 'unsc', dmg: 4.2, rate: 18, mag: 12, reserve: 72, spread: .012, pellets: 1, cost: 0, about: 'UNSC sidearm: hard-hitting, precise, rewards a steady hand.', color: '#9aa3ad' },
        { id: 'smg', name: 'M7 SMG', short: 'M7', kind: 'unsc', dmg: 1.1, rate: 3, mag: 60, reserve: 240, spread: .075, pellets: 1, cost: 500, about: 'A 60-round hose of lead: close quarters only.', color: '#8d949c' },
        { id: 'rifle', name: 'MA5B Assault Rifle', short: 'MA5B', kind: 'unsc', dmg: 1.7, rate: 4, mag: 60, reserve: 240, spread: .05, pellets: 1, cost: 900, about: 'The UNSC workhorse: 60 rounds, an ammo counter, and enough spread to forgive a bad day.', color: '#98a08c' },
        { id: 'br', name: 'BR55 Battle Rifle', short: 'BR55', kind: 'unsc', dmg: 3.2, rate: 15, mag: 36, reserve: 144, spread: .01, pellets: 1, burst: 3, cost: 1400, about: 'Three-round burst, aimed fire: the precision rifle of the UNSC.', color: '#8a948a' },
        { id: 'shotgun', name: 'M90 Shotgun', short: 'M90', kind: 'unsc', dmg: 1.8, rate: 36, mag: 6, reserve: 36, spread: .17, pellets: 8, cost: 1200, about: 'Eight pellets a shell: the room-clearer.', color: '#8d7a5c' },
        { id: 'sniper', name: 'SRS99 Sniper', short: 'SRS99', kind: 'unsc', dmg: 12, rate: 55, mag: 4, reserve: 20, spread: .002, pellets: 1, scope: 2.2, cost: 1800, about: 'Four rounds, a scope and a very long reach.', color: '#6f7a72' },
        { id: 'rocket', name: 'M41 SPNKR', short: 'SPNKR', kind: 'unsc', dmg: 16, rate: 72, mag: 2, reserve: 8, spread: .01, pellets: 1, projectile: 1, splash: 4.2, cost: 2400, about: 'Two rockets in the tube: a direct hit or a very bad afternoon.', color: '#5d6b52' },
        { id: 'needler', name: 'Needler', short: 'NEDL', kind: 'covenant', dmg: 1.8, rate: 5, mag: 24, reserve: 96, spread: .03, pellets: 1, projectile: 1, homing: .55, supercombine: 7, superDmg: 16, cost: 1600, about: 'Covenant crystal shards that home; seven in one target detonate in a supercombine.', color: '#b46bff' },
        { id: 'plasma', name: 'Plasma Rifle', short: 'PLSM', kind: 'covenant', dmg: 2.0, rate: 5, mag: 100, reserve: 0, spread: .04, pellets: 1, projectile: 1, splash: 1.6, overheat: 4.5, cost: 1100, about: 'Blue plasma bolts: no reload, but the coil overheats if you hold the trigger.', color: '#5fd0ff' },
        { id: 'sword', name: 'Energy Sword', short: 'SWORD', kind: 'covenant', dmg: 14, rate: 26, mag: 100, reserve: 0, spread: 0, pellets: 1, melee: 1, reach: 3.2, lunge: 1, cost: 3000, about: 'A blade of plasma: no shots, a lunge, and a wide arc that ends a fight.', color: '#8ff4ff' }
    ];
    A.weapon = (id, over) => Object.assign({}, A.WEAPONS.filter(w => w.id === id)[0] || A.WEAPONS[0], over || {});
    /* The campaign runs through what is left of Northern California after the convoy war: the burnt suburb, the
     * gutted data centre, the store the militia walled into a fort and Kane's freeway yard. `land` tells the landscape
     * builder which set piece that mission leans on. */
    A.MISSIONS = [
        { name: 'Cinder Row', brief: 'Clear the burning suburb. Reach the extraction point.', goal: 'extract', size: 18, enemies: 7, intel: 0, guards: 3, find: ['pistol', 'rifle'], areas: ['Burnt houses', 'Ash street', 'Wrecked convoy', 'Extraction'], land: 'houses' },
        { name: 'Dark Site', brief: 'Kill the garrison holding the gutted data centre.', goal: 'kill', size: 20, enemies: 11, intel: 0, guards: 2, find: ['smg', 'shotgun'], areas: ['Server yard', 'Cooling row', 'Rack hall', 'Rear exit'], land: 'datacenter' },
        { name: 'Company Store', brief: 'Recover the black file from the fortified market.', goal: 'intel', size: 22, enemies: 13, intel: 1, guards: 2, find: ['rifle', 'br'], areas: ['Boarded storefronts', 'Militia line', 'Fortified market', 'Rooftop'], land: 'fortress' },
        { name: 'Fort Kane', brief: 'Take the freeway fort. Kill Kane.', goal: 'extract', size: 24, enemies: 15, intel: 0, guards: 2, find: ['sniper', 'rocket'], areas: ['Burnt overpass', 'Fort Kane', 'Motor yard', 'Helipad'], land: 'mixed' }
    ];
    /* ---- the campaign a project plays: the four written missions above, or the project's own list.
     * A mission is data: its name, brief, goal, map size, enemy and guard counts, the intel, the guns lying in the
     * opening area, the named areas announced as you push in, and the landscape it leans on. A project that carries
     * cfg.missions replaces the list (the Arcade tab's Missions panel edits it, add and remove included), and every
     * field is clamped, so bad project data cannot make a mission that cannot be finished. */
    A.MISSIONS_MAX = 8;
    A.MISSION_GOALS = ['extract', 'kill', 'intel'];
    A.MISSION_LANDS = ['mixed', 'houses', 'datacenter', 'fortress'];
    A.missionFix = (m, i) => {
        const d = A.MISSIONS[Math.abs(i || 0) % A.MISSIONS.length] || A.MISSIONS[0], src = (m && typeof m === 'object') ? m : {};
        const num = (v, lo, hi, fb) => { const n = Math.round(+v); return isFinite(n) ? Math.max(lo, Math.min(hi, n)) : fb; };
        const text = (v, fb, k) => String(v == null ? fb : v).replace(/\s+/g, ' ').trim().slice(0, k) || fb;
        const areas = (Array.isArray(src.areas) ? src.areas : d.areas).map((a, j) => text(a, d.areas[j] || ('Area ' + (j + 1)), 22)).filter(Boolean).slice(0, 8);
        const goal = A.MISSION_GOALS.indexOf(src.goal) >= 0 ? src.goal : d.goal || 'extract';
        return {
            name: text(src.name, d.name, 20), brief: text(src.brief, d.brief, 90), goal: goal,
            /* the goal that needs the intel always has an intel pickup, or the mission could never finish */
            size: num(src.size, 12, 40, d.size), enemies: num(src.enemies, 0, 40, d.enemies), guards: num(src.guards, 0, 8, d.guards || 0),
            intel: goal === 'intel' ? 1 : (src.intel != null ? (src.intel ? 1 : 0) : (d.intel ? 1 : 0)),
            find: (Array.isArray(src.find) ? src.find : (d.find || [])).filter(id => A.WEAPONS.some(w => w.id === id)).slice(0, 3),
            areas: areas.length ? areas : (d.areas || []).slice(), land: A.MISSION_LANDS.indexOf(src.land) >= 0 ? src.land : d.land || 'mixed'
        };
    };
    A.missionList = C => (Array.isArray(C && C.missions) && C.missions.length)
        ? C.missions.slice(0, A.MISSIONS_MAX).map(A.missionFix) : A.MISSIONS;
    /* ---------------------------------------------------------------- career: saved progress, unlocks and a medal per mission */
    /* Clearing a mission earns bronze; clearing it above the silver / gold score earns the better medal. The career
     * is kept per project in the browser's localStorage (the studio and the desktop window share it) and falls back
     * to memory where there is no storage, so the headless tests and the PC build still run. A mission opens when the
     * one before it has been cleared; the editor can reset or unlock the lot for testing. */
    A.CAREER_MEDALS = ['', 'BRONZE', 'SILVER', 'GOLD'];
    A.careerBlank = n => { const k = n || A.MISSIONS.length; return { v: 1, cleared: new Array(k).fill(0), medals: new Array(k).fill(0), best: new Array(k).fill(0) }; };
    A.careerFix = (c, n) => {
        const b = A.careerBlank(n); if (!c || typeof c !== 'object') return b;
        for (let i = 0; i < b.cleared.length; i++) {
            b.cleared[i] = c.cleared && c.cleared[i] ? 1 : 0;
            b.medals[i] = b.cleared[i] ? Math.max(1, Math.min(3, (c.medals && c.medals[i]) | 0)) : 0;
            b.best[i] = Math.max(0, (c.best && c.best[i]) | 0);
        }
        return b;
    };
    A.careerStorage = () => { try { return typeof localStorage !== 'undefined' ? localStorage : null; } catch (e) { return null; } };
    A.careerKey = C => 'nrarcade.career.' + String((C && (C.careerKey || C.title)) || 'military').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '').slice(0, 48);
    const CAREER_MEM = {};
    A.careerLoad = C => {
        const k = A.careerKey(C), st = A.careerStorage(), n = A.missionList(C).length; let raw = null;
        try { raw = st ? st.getItem(k) : CAREER_MEM[k]; } catch (e) {}
        try { return A.careerFix(raw ? JSON.parse(raw) : null, n); } catch (e) { return A.careerFix(null, n); }
    };
    A.careerStore = (C, c) => {
        const k = A.careerKey(C), raw = JSON.stringify(A.careerFix(c, A.missionList(C).length)); CAREER_MEM[k] = raw;
        const st = A.careerStorage(); if (st) try { st.setItem(k, raw); } catch (e) {}
        return c;
    };
    A.careerMedal = (score, C) => (score | 0) >= (C && C.medalGold != null ? +C.medalGold : A.DEFAULTS.military.medalGold) ? 3
        : (score | 0) >= (C && C.medalSilver != null ? +C.medalSilver : A.DEFAULTS.military.medalSilver) ? 2 : 1;
    A.careerUnlocked = (c, i) => i === 0 || !!(c && c.cleared && c.cleared[i - 1]);
    A.careerRecord = (c, i, score, C) => {
        if (!c || i < 0 || i >= c.cleared.length) return 0;
        const m = A.careerMedal(score, C); c.cleared[i] = 1; c.medals[i] = Math.max(c.medals[i] | 0, m); c.best[i] = Math.max(c.best[i] | 0, score | 0);
        return m;
    };
    A.careerStart = (c, fallback) => {
        for (let i = 0; i < c.cleared.length; i++) if (!c.cleared[i]) return i;
        return Math.min(fallback == null ? c.cleared.length - 1 : fallback, c.cleared.length - 1);
    };
    /* ---------------------------------------------------------------- the story-mode landscape */
    /* Post-apocalyptic Northern California: dry gold hills under a smoke haze, redwoods on the ridgeline, houses the
     * fire took the roofs off, a data centre with its racks open to the weather, and the stores the two warring
     * factions have walled into forts - the security company's survivors hold the west half of the valley, Kane's
     * militia the east. Every number and colour here is a project setting the Arcade tab can change. */
    A.LANDSCAPE = {
        region: 'Northern California',
        factionA: { name: 'Convoy survivors', color: '#4a8ac8' },
        factionB: { name: 'Kane militia', color: '#c8503a' },
        houses: 4, dataCenters: 1, fortresses: 2, pines: 26, smoke: 3, fires: 3,
        ground: [116, 104, 66], ground2: [100, 88, 56], road: [72, 70, 66],
        skyTop: [92, 100, 112], skyBottom: [198, 180, 146], fog: [178, 162, 136]
    };
    A.landscape = over => Object.assign({}, A.LANDSCAPE, over || {}, {
        factionA: Object.assign({}, A.LANDSCAPE.factionA, (over && over.factionA) || {}),
        factionB: Object.assign({}, A.LANDSCAPE.factionB, (over && over.factionB) || {})
    });
    /* Which set piece a wall rectangle is: the biggest becomes the gutted data centre, the next the fortresses (one
     * per faction, split by which side of the valley it stands on), the small ones burnt houses. Pure, so the tests
     * can prove the region has the places the story names. */
    A.landmarks = (rects, quota) => {
        const q = Object.assign({ houses: A.LANDSCAPE.houses, dataCenters: A.LANDSCAPE.dataCenters, fortresses: A.LANDSCAPE.fortresses }, quota || {});
        const out = (rects || []).slice().sort((a, b) => (b.w * b.h) - (a.w * a.h)).map(b => Object.assign({}, b));
        const mid = out.length ? Math.max.apply(null, out.map(b => b.x)) / 2 : 0;
        let houses = q.houses | 0, data = q.dataCenters | 0, forts = q.fortresses | 0;
        for (const b of out) {
            const area = b.w * b.h;
            if (data > 0 && area >= 9) { b.kind = 'datacenter'; data--; }
            else if (forts > 0 && area >= 6) { b.kind = 'fortress'; forts--; }
            else if (houses > 0 && area >= 2) { b.kind = 'house'; houses--; }
            else b.kind = '';
        }
        /* a quota the map was too small for still gets its place, and both factions always hold something */
        const spare = out.filter(b => !b.kind);
        const promote = (kind, n) => { for (let i = 0; i < n && spare.length; i++) { const b = spare.shift(); b.kind = kind; if (kind === 'fortress') b.faction = i ? 'B' : 'A'; } };
        promote('datacenter', data); promote('fortress', forts); promote('house', houses);
        /* the west of the valley is the convoy's, the east is Kane's: read off the map so it is always both factions */
        const placed = out.filter(b => b.kind === 'fortress').sort((a, b) => a.x - b.x);
        placed.forEach((b, i) => { b.faction = placed.length > 1 ? (i < placed.length / 2 ? 'A' : 'B') : (b.x < mid ? 'A' : 'B'); });
        return out;
    };
    /* the story both versions tell: Bmac rode convoy for a private security company, not an army, and Colonel Kane
     * sold the company's routes. The N64 engine prints the same premise from bm_data.h STORY_PROLOGUE. */
    A.STORY = [
        'BMAC RODE CONVOY FOR A PRIVATE SECURITY COMPANY.',
        'THE CONVOY WENT DOWN OFF THE COAST. KANE SOLD IT.',
        'NO GUN. NO RADIO. FISTS WILL DO.'
    ];
    /* Bmac's hand-to-hand list, built like a 3D fighting game's move book (Tekken-style): a limb per key, a direction that
     * changes the blow, launchers that put a body in the air, a juggle that keeps hitting it there, a throw, a parry and a
     * ten-hit string that walks down its limb buttons (1,2,1,2,3,4,3,4,2,1+2) while the combo window stays open. Every
     * row is editable in the Arcade tab, and the start menu prints the same table a fighting game does.
     *   dmg      damage of the blow (before the combo scale)
     *   reach    metres the blow covers        arc   radians either side of the facing
     *   frames   how long the strike animation lasts
     *   stun     ticks the target cannot act    launch  ticks the target spends in the air
     *   low      the blow goes under a guard    knockdown  ends a block / drops the target
     *   air      1 = this blow is meant for an airborne target (juggle)
     *   cmd      the command that throws it, in the fighting-game notation the move list shows: 1 2 3 4 are the four
     *            limbs, f/d/b prefix forward, crouch and back, and a pair (1+2) is pressed together
     *   limb     the button the ten-hit string expects on this row; hits is the hit level the list prints (h/m/l/t)
     * The ten-hit string runs jab -> straight -> hook -> elbow -> knee -> roundhouse -> low kick -> leg sweep -> uppercut ->
     * 10-hit finisher while the buttons land inside cfg.comboWindow: 1,2,1,2,3,4,3,4,2,1+2. */
    A.MELEE = {
        jab: { name: 'Jab', cmd: '1', limb: '1', dmg: 2.2, reach: 2.2, arc: .55, frames: 9, stun: 0, hits: 'h', about: 'Left hand, straight out: the 1 that starts the ten-hit string.' },
        cross: { name: 'Straight', cmd: '2', limb: '2', dmg: 2.9, reach: 2.3, arc: .5, frames: 11, stun: 0, hits: 'h', about: 'Straight right behind the jab: the 2 of the string.' },
        hook: { name: 'Hook', cmd: 'f+1', limb: '1', dmg: 3.4, reach: 2.1, arc: .52, frames: 13, stun: 10, hits: 'h', about: 'Step in and swing the left hand wide (f+1): turns the target a little.' },
        upper: { name: 'Uppercut', cmd: 'f+2', limb: '2', dmg: 5.4, reach: 2.1, arc: .6, frames: 18, stun: 45, launch: 46, hits: 'm', about: 'Forward and up with the right hand (f+2): a launcher.' },
        elbow: { name: 'Elbow Smash', cmd: 'd+2', limb: '2', dmg: 3.8, reach: 1.9, arc: .46, frames: 15, stun: 24, hits: 'm', about: 'Duck in and drive the right elbow (d+2): stuns long enough to keep the string alive.' },
        front: { name: 'Left Kick', cmd: '3', limb: '3', dmg: 3.4, reach: 2.6, arc: .5, frames: 14, stun: 14, hits: 'm', about: 'The 3: a fast left kick to the body.' },
        knee: { name: 'Knee Strike', cmd: 'f+3', limb: '3', stringOnly: 1, dmg: 3.1, reach: 2.0, arc: .48, frames: 14, stun: 0, launch: 34, hits: 'm', about: 'The left knee of the ten-hit string: lifts the target for the juggle.' },
        launcher: { name: 'Knee Launcher', cmd: 'f+3', limb: '3', dmg: 3.2, reach: 2.0, arc: .48, frames: 20, stun: 0, launch: 46, hits: 'm', about: 'Step in and drive the left knee (f+3): a launcher into the juggle.' },
        low: { name: 'Low Kick', cmd: 'd+3', limb: '3', dmg: 2.4, reach: 2.5, arc: .65, frames: 12, stun: 0, low: 1, hits: 'l', about: 'Crouch and kick low (d+3): goes under a guard.' },
        kick: { name: 'Roundhouse', cmd: '4', limb: '4', dmg: 4.2, reach: 2.8, arc: .5, frames: 16, stun: 20, hits: 'm', about: 'The 4: right leg, full turn. The big single hit.' },
        sweep: { name: 'Leg Sweep', cmd: 'd+4', limb: '4', dmg: 3.6, reach: 2.8, arc: .7, frames: 18, stun: 55, knockdown: 1, low: 1, hits: 'l', about: 'Crouch and take the legs out (d+4): knocks the target down.' },
        throw: { name: 'Suplex', cmd: '1+2', limb: '1+2', dmg: 9, reach: 1.7, arc: .9, frames: 26, stun: 70, knockdown: 1, hits: 't', about: 'Grab and suplex (1+2 at close range): the biggest single number in the book.' },
        parry: { name: 'Parry', cmd: 'b+1+3', limb: '1+3', dmg: 0, reach: 2.4, arc: .8, frames: 10, stun: 0, parry: 1, hits: '-', about: 'Hold back and press 1+3: catch the blow and open the target up, no damage on its own.' },
        juggle: { name: 'Air Combo', cmd: 'any button', dmg: 2.2, reach: 2.2, arc: .62, frames: 8, stun: 0, air: 1, juggle: 1, hits: 'm', about: 'Any button on an airborne target: keeps hitting a launched man where he hangs.' },
        finisher: { name: '10-Hit Finisher', cmd: '1+2', limb: '1+2', stringOnly: 1, dmg: 8, reach: 2.3, arc: .7, frames: 24, stun: 60, launch: 58, knockdown: 1, hits: 'm', about: 'The last blow of the ten-hit string: a thunderous launch that ends the combo.' }
    };
    /* the ten-hit string, in order: its rows' limbs are the buttons that walk down it while the combo window is open */
    A.MELEE_STRING = ['jab', 'cross', 'hook', 'elbow', 'knee', 'kick', 'low', 'sweep', 'upper', 'finisher'];
    A.move = (id, over) => Object.assign({}, A.MELEE[id] || A.MELEE.jab, over || {});
    /* ---------------------------------------------------------------- armour abilities (Halo: Reach style) */
    /* One power per soldier, fired with Q and recharging on a timer. Every number here is the default; the Arcade tab
     * edits the chosen ability and the cooldown scale, and a project can ship its own list. */
    A.ABILITIES = [
        { id: 'none', name: 'None', dur: 0, cd: 0, color: '#8a8a8a', about: 'No armour ability: the shooter as it always played.' },
        { id: 'sprint', name: 'Sprint', dur: 150, cd: 210, spd: 1.7, color: '#4ae8ff', about: 'Run at nearly twice the speed for a few seconds: close the gap or break contact.' },
        { id: 'camo', name: 'Active Camo', dur: 600, cd: 900, color: '#7affc0', about: 'Soldiers cannot pick you out and shoot far less accurately; taking a hit ends it.' },
        { id: 'jet', name: 'Jet Pack', dur: 120, cd: 360, lift: .05, color: '#ffb23a', about: 'Lift off the ground and shoot from above the crates.' },
        { id: 'lock', name: 'Armour Lock', dur: 120, cd: 480, emp: 2.6, color: '#c0a0ff', about: 'Invincible but frozen; when it ends a burst stuns everyone around you.' },
        { id: 'bubble', name: 'Drop Shield', dur: 420, cd: 720, heal: .25, color: '#6cf', about: 'A dome that soaks damage and slowly heals you while it lasts.' },
        { id: 'decoy', name: 'Hologram', dur: 480, cd: 600, color: '#9fe', about: 'A double that the enemy shoots instead of you.' },
        { id: 'evade', name: 'Evade', dur: 30, cd: 240, spd: 2.6, color: '#ffd24a', about: 'A very fast short roll in the direction you are moving.' }
    ];
    A.ability = id => A.ABILITIES.filter(a => a.id === id)[0] || A.ABILITIES[0];
    /* ---------------------------------------------------------------- killstreak rewards (Black Ops style) */
    /* Kills earn rewards that unlock in order; R spends the one waiting. The Arcade tab edits every threshold and can
     * switch any of them off, so a project can run a bare campaign or a full streak ladder. */
    A.STREAKS = [
        { id: 'uav', name: 'UAV', at: 3, dur: 1200, about: 'Marks every enemy on the compass for twenty seconds.' },
        { id: 'care', name: 'Care Package', at: 4, about: 'A fresh weapon and a grenade, dropped where you stand.' },
        { id: 'sentry', name: 'Sentry Gun', at: 5, dur: 900, dmg: 2.4, about: 'A turret that shoots whatever comes near it.' },
        { id: 'napalm', name: 'Napalm Strike', at: 6, dmg: 2.2, about: 'Burns a long strip of ground in front of you.' },
        { id: 'chopper', name: 'Chopper Gunner', at: 8, dur: 600, dmg: 3, about: 'A gunship cuts down the enemy around you.' },
        { id: 'dogs', name: 'Attack Dogs', at: 10, dur: 900, about: 'Three dogs hunt the enemy for you.' }
    ];
    A.streak = id => A.STREAKS.filter(x => x.id === id)[0] || A.STREAKS[0];
    /* ---------------------------------------------------------------- perks: passive loadout slots (Black Ops style) */
    /* Three are carried into a mission, chosen in the Arcade tab and saved with the project. Each one is a small rule the
     * engine applies for the whole run, so a loadout changes how the fight plays instead of only the numbers. */
    A.PERKS = [
        { id: 'lightweight', name: 'Lightweight', short: 'LGT', about: 'Move a quarter faster with the same kit: the difference between clearing a doorway and dying in it.' },
        { id: 'scavenger', name: 'Scavenger', short: 'SCV', about: 'Every body you drop refills a magazine on every gun you carry.' },
        { id: 'hardline', name: 'Hardline', short: 'HDL', about: 'Killstreak rewards come one kill earlier.' },
        { id: 'flak', name: 'Flak Jacket', short: 'FLK', about: 'Explosions do half damage: grenades at your feet stop being a death sentence.' },
        { id: 'second', name: 'Second Chance', short: '2ND', about: 'The first time you would go down you get back up on 40 health. Once a mission.' },
        { id: 'marathon', name: 'Marathon', short: 'MTH', about: 'The armour ability recharges 40% faster.' }
    ];
    A.perk = id => A.PERKS.filter(x => x.id === id)[0] || null;
    A.FISTS = { id: 'fists', name: 'Fists', dmg: 0, rate: 12, mag: 0, reserve: 0, spread: 0, pellets: 1 };
    /* A headless bot for the campaign: it plays with the same keys a person has (turn, walk, fire, punch), reading the
     * mission's own map to reach the weapon, the enemies, the intel and the extraction point. Deterministic for a seed,
     * so the tests can prove every mission is winnable from the unarmed start. Returns the keys for one frame. */
    A.militaryBot = (g) => {
        const s = g.s, M = g.M, k = {};
        if (!s || !M || s.status !== 'play') return k;
        if (s.brief > 0) { k.z = true; return k; }
        const N = M.length, open = (x, y) => x > 0 && y > 0 && x < N - 1 && y < N - 1 && M[y][x] === 0;
        const cellOf = p => ({ x: clamp(Math.floor(p.x), 1, N - 2), y: clamp(Math.floor(p.y), 1, N - 2) });
        const pdist = (a, b) => Math.hypot(a.x - b.x, a.y - b.y);
        const MI = A.missionList(g.C), m = MI[s.mission || 0] || MI[0], alive = s.en.filter(e => e.hp > 0);
        /* conservative line of sight: fine steps and a shoulder either side, so the bot never shoots a corner */
        const los = (a, b) => { const d = pdist(a, b); if (d < .25) return true; const ux = (b.x - a.x) / d, uy = (b.y - a.y) / d;
            for (let t = .2; t < d - .1; t += .05) for (const o of [-.18, 0, .18]) if (!open(Math.floor(a.x + ux * t - uy * o), Math.floor(a.y + uy * t + ux * o))) return false;
            return true; };
        const done = m.goal === 'kill' ? alive.length === 0 : m.goal === 'intel' ? s.hasIntel : (alive.length <= Math.ceil(m.enemies * .4) && s.hasIntel);
        const near = alive.slice().sort((a, b) => pdist(a, s) - pdist(b, s))[0];
        const bot = g.__bot || (g.__bot = { key: '', t: 99, path: [], avoid: new Set(), gkey: '', last: {} });
        const L = bot.last;
        if (L.ignore > 0) L.ignore--;
        const seen = !L.ignore && near && pdist(near, s) < (done ? 9 : 12) && los(s, near) ? near : null;
        const see = seen;
        /* if a target has been in view for 2.5 s without losing a hit point, break off and work round it */
        if (seen && bot.tref === seen) { bot.tt = (bot.tt || 0) + 1; if (bot.thp !== seen.hp) { bot.thp = seen.hp; bot.tt = 0; } }
        else { bot.tref = seen; bot.tt = 0; bot.thp = seen ? seen.hp : undefined; }
        if (bot.tt > 150) { bot.tt = 0; L.ignore = 70; L.ready = false; L.slide = 20; bot.tref = null; }
        let goal;
        if (!s.guns.length && s.pickups.length) goal = s.pickups.slice().sort((a, b) => pdist(a, s) - pdist(b, s))[0];
        else if (done) goal = s.exit;
        else if (m.goal === 'intel' && !s.hasIntel) goal = s.item;
        else goal = near || s.exit;
        if (!goal) return k;
        const bc = cellOf(s), gc = cellOf(goal);
        bot.t++;
        if (bot.gkey !== gc.x + ',' + gc.y) { bot.gkey = gc.x + ',' + gc.y; bot.avoid = new Set(); bot.path = []; bot.t = 99; L.tries = 0; }
        if (bot.t > 10 || bot.key !== gc.x + ',' + gc.y + ':' + bc.x + ',' + bc.y || !bot.path.length) {
            bot.key = gc.x + ',' + gc.y + ':' + bc.x + ',' + bc.y; bot.t = 0; bot.path = [];
            const prev = new Int32Array(N * N).fill(-2), start = bc.y * N + bc.x, target = gc.y * N + gc.x, q = [start];
            prev[start] = -1;
            for (let i = 0; i < q.length; i++) { const c = q[i], cx = c % N, cy = (c / N) | 0; if (c === target) break;
                for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const nx = cx + dx, ny = cy + dy; if (!open(nx, ny) || bot.avoid.has(ny * N + nx)) continue; const nk = ny * N + nx; if (prev[nk] !== -2) continue; prev[nk] = c; q.push(nk); } }
            if (prev[target] !== -2) { let c = target; while (c !== start && c >= 0) { bot.path.push({ x: c % N, y: (c / N) | 0 }); c = prev[c]; } bot.path.reverse(); }
            else if (bot.avoid.size) { bot.avoid = new Set(); bot.t = 99; }
        }
        let wp = bot.path[0] || gc;
        while (bot.path.length > 1 && pdist(s, { x: wp.x + .5, y: wp.y + .5 }) < .24) { bot.path.shift(); wp = bot.path[0]; L.tries = 0; L.d = null; }
        const wpC = { x: wp.x + .5, y: wp.y + .5 }, cc = { x: bc.x + .5, y: bc.y + .5 };
        /* in each cell: reach its centre once, then head for the next cell's centre (no flip-flopping mid-cell) */
        const cellKey = bc.x + ',' + bc.y;
        if (L.cell !== cellKey) { L.cell = cellKey; L.ready = false; }
        if (!L.ready && pdist(s, cc) < .1) L.ready = true;
        const walk = L.ready ? wpC : cc;
        const aim = see ? { x: see.x, y: see.y } : walk, dGoal = pdist(s, aim);
        const want = Math.atan2(aim.y - s.y, aim.x - s.x);
        const da = ((want - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI, clearShot = Math.abs(da) < .05;
        if (Math.abs(da) > .03) { if (da > 0) k.ArrowRight = true; else k.ArrowLeft = true; }
        if (see) {
            if (s.guns.length) { if (clearShot && dGoal < 18) k.z = true; if (dGoal > 2.4 && clearShot) k.ArrowUp = true; }
            else {
                /* unarmed, the bot walks the ten-hit string with the limb its next blow asks for (1/2/3/4) */
                if (dGoal > 1.3) k.ArrowUp = true;
                else {
                    const nx = (s.comboT > 0 && (s.chain || 0) > 0) ? A.MELEE_STRING[s.chain] : 'jab', lb = String((A.MELEE[nx] || A.MELEE.jab).limb || '1');
                    if (lb === '1+2') { k.z = true; k.x = true; } else if (lb === '2') k.x = true; else if (lb === '3') k.c = true; else if (lb === '4') k.v = true; else k.z = true;
                }
            }
        } else if (Math.abs(da) < .1) k.ArrowUp = true;
        if (L.ready && pdist(s, cc) < .1) { L.n = 0; }
        /* no progress: slide along the wall, then go by way of the cell centre, then route around that cell */
        const dWp = pdist(s, wpC);
        if (L.slide > 0) { L.slide--; k.ArrowUp = true; k.Shift = true; k.ArrowLeft = false; k.ArrowRight = false; k[L.side || 'ArrowLeft'] = true; L.n = 0; L.d = dWp; }
        else {
            if (k.ArrowUp) { if (L.d != null && dWp > L.d - .003) L.n++; else L.n = 0; } else L.n = 0;
            L.d = dWp;
            if (L.n > 16) {
                L.n = 0; L.tries = (L.tries || 0) + 1;
                if (L.tries === 1) { L.slide = 16; L.side = L.side === 'ArrowLeft' ? 'ArrowRight' : 'ArrowLeft'; }
                else if (L.tries === 2) { L.ready = false; L.d = null; }
                else { bot.avoid.add(wp.y * N + wp.x); bot.path = []; bot.t = 99; L.tries = 0; L.ignore = 120; }
            }
        }
        return k;
    };
    A.military = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.military, cfg), r = rng(o.seed || 1), Z = C.mode === 'zombies';
        /* the career this run reads and writes: off unless the project turns it on, and never in zombie mode */
        const CAREER = (C.careerMode && !Z) ? A.careerLoad(C) : null;
        const MIS = A.missionList(C);   /* the campaign this run plays: the defaults, or the project's own missions */
        /* the strike list the game actually uses: A.MELEE with whatever the project changed in the Arcade tab */
        const MOVES = {};
        for (const id of Object.keys(A.MELEE)) MOVES[id] = Object.assign({}, A.MELEE[id], (C.melee && C.melee[id]) || {});
        /* the command book: every strike answers to the fighting-game notation its row carries (1, f+2, d+4, 1+2, b+1+3),
         * so the move list the player reads and the input the engine reads are the same table */
        const CMD = {};
        for (const id of Object.keys(MOVES)) { const mv = MOVES[id]; if (mv.cmd && !mv.stringOnly && !mv.air) CMD[mv.cmd] = id; }
        /* the arsenal the game actually uses: the engine table with whatever the project changed per weapon */
        const WMERGED = {};
        for (const w of A.WEAPONS) WMERGED[w.id] = Object.assign({}, w, (C.weapons && C.weapons[w.id]) || {});
        const wep = id => WMERGED[id] || A.WEAPONS[0];
        const AN = () => C.animSpeed == null ? 1 : Math.max(.2, +C.animSpeed || 1);   /* animation speed only: never the rules */
        const PAD = () => A.device === 'pad';   /* was the last input a pad? the prompts follow it */
        const comboWindow = () => Math.max(0, C.comboWindow == null ? 26 : +C.comboWindow || 0);
        const comboScale = () => C.comboScale == null ? .2 : +C.comboScale || 0;
        const juggleBonus = () => C.juggleBonus == null ? 1.6 : +C.juggleBonus || 1;
        /* the three perk slots this mission runs with (at most three, and only ids the engine knows) */
        const PERKS = (Array.isArray(C.perks) ? C.perks : []).filter(id => A.perk(id)).slice(0, 3);
        const hasPerk = id => PERKS.indexOf(id) >= 0;
        const CA = A.militaryCast(C);   /* Bmac, the squad and the enemy commander from the Characters tab */
        const L = A.landscape(C.landscape || {});   /* what is left of Northern California, styled in the Arcade tab */
        let mi = Math.min(C.mission || 0, MIS.length - 1), N, M, s;
        const wallAt = (x, y) => { const row = M[Math.floor(y)]; return !row || row[Math.floor(x)] !== 0; };
        const cast = a => { let d = 0, dx = Math.cos(a), dy = Math.sin(a); while (d < 26) { d += .05; if (wallAt(s.x + dx * d, s.y + dy * d)) return d; } return 26; };
        /* exact circle-vs-cell test: every wall cell near the point is checked, so corners cannot clip the camera.
         * Player movement uses a larger radius than object placement. */
        const free = (x, y, rad) => {
            const r = rad == null ? .3 : rad;
            const x0 = Math.floor(x - r), x1 = Math.floor(x + r), y0 = Math.floor(y - r), y1 = Math.floor(y + r);
            for (let cy = y0; cy <= y1; cy++) for (let cx = x0; cx <= x1; cx++) {
                const row = M[cy];
                if (!row || row[cx] !== 0) {
                    const qx = Math.max(cx, Math.min(x, cx + 1)), qy = Math.max(cy, Math.min(y, cy + 1));
                    if (Math.hypot(x - qx, y - qy) < r) return false;
                }
            }
            return true;
        };
        const PLAYER_R = .4;
        /* move in small steps and slide along the wall: a fast or diagonal frame cannot tunnel through a corner */
        const movePlayer = (nx, ny) => {
            const dx = nx - s.x, dy = ny - s.y, len = Math.hypot(dx, dy);
            if (len < 1e-6) return;
            const n = Math.max(1, Math.ceil(len / .08));
            for (let i = 1; i <= n; i++) {
                const tx = s.x + dx / n, ty = s.y + dy / n;
                if (free(tx, ty, PLAYER_R)) { s.x = tx; s.y = ty; }
                else { if (free(tx, s.y, PLAYER_R)) s.x = tx; else if (free(s.x, ty, PLAYER_R)) s.y = ty; }
            }
        };
        let W3 = null, R3 = null;
        let reach = null; const flood = (sx, sy) => { const seen = new Set([sx + ',' + sy]), q = [[sx, sy]]; while (q.length) { const [x, y] = q.pop(); for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const nx = x + dx, ny = y + dy; if (nx > 0 && ny > 0 && nx < N - 1 && ny < N - 1 && M[ny][nx] === 0 && !seen.has(nx + ',' + ny)) { seen.add(nx + ',' + ny); q.push([nx, ny]); } } } return seen; };
        const spawnPoint = (minD) => { let x, y, n = 0; do { x = 2 + r() * (N - 4); y = 2 + r() * (N - 4); n++; } while ((wallAt(x, y) || !reach.has(Math.floor(x) + ',' + Math.floor(y)) || dist(x, y, s ? s.x : 1.5, s ? s.y : 1.5) < minD) && n < 400); return [x, y]; };
        /* which named area of the mission a point is in: the map is a run from the insertion point to the objective */
        const areaOf = (x, y) => { const list = Z ? [] : (MIS[mi].areas || []); if (!list.length) return 0; const t = clamp(((x - 1) + (y - 1)) / (2 * (N - 3)), 0, .999); return Math.min(list.length - 1, Math.floor(t * list.length)); };
        /* a free spot close to the insertion point: the first weapon and the baton guards stay in the opening area,
         * so the unarmed fight is a short doorway scrap instead of a walk across the map */
        const nearStart = (d) => { const sx = Z ? N / 2 + .5 : 1.5, sy = sx; for (let rr = d; rr < d + 4; rr += .45) for (let a = 0; a < 16; a++) { const x = sx + Math.cos(a * Math.PI / 8) * rr, y = sy + Math.sin(a * Math.PI / 8) * rr; if (!free(x, y) || !reach.has(Math.floor(x) + ',' + Math.floor(y))) continue; if (!Z && rr < 4 && areaOf(x, y) !== 0) continue; return [x, y]; } return spawnPoint(d); };
        const build = (fresh) => {
            const m = MIS[mi]; N = Z ? 20 : m.size; M = []; for (let y = 0; y < N; y++) { M.push([]); for (let x = 0; x < N; x++) M[y].push(x === 0 || y === 0 || x === N - 1 || y === N - 1 ? 1 : 0); }
            const blocks = Z ? 18 : N; for (let i = 0; i < blocks; i++) { const x = 3 + Math.floor(r() * (N - 6)), y = 3 + Math.floor(r() * (N - 6)), w = 1 + Math.floor(r() * 3), h = 1 + Math.floor(r() * 3); if (Math.abs(x - N / 2) < 3 && Math.abs(y - N / 2) < 3 && Z) continue; if (x < 4 && y < 4) continue; for (let yy = y; yy < y + h; yy++) for (let xx = x; xx < x + w; xx++) if (xx < N - 2 && yy < N - 2) M[yy][xx] = 1; }
            { const sx0 = Z ? Math.floor(N / 2) : 1, sy0 = sx0; M[sy0][sx0] = 0; reach = flood(sx0, sy0); const need = Z ? [] : [[N - 3, N - 3]].concat(m.intel ? [[N - 4, 2]] : []); need.forEach(([x, y]) => { M[y][x] = 0; M[y - 1][x] = 0; M[y][x - 1] = 0; }); reach = flood(sx0, sy0); for (const [x, y] of need) { let cx = x, cy = y, guard = 0; while (!reach.has(cx + ',' + cy) && guard++ < 80) { if (cx > sx0) cx--; else if (cx < sx0) cx++; else if (cy > sy0) cy--; else cy++; M[cy][cx] = 0; } } reach = flood(sx0, sy0); }
            const keep = s && !fresh ? { score: s.score, hp: s.hp, w: s.w, guns: s.guns, kills: s.kills, shieldMax: s.shieldMax } : null;
            s = { status: 'play', mission: mi, land: L, score: keep ? keep.score : 0, kills: keep ? keep.kills : 0, x: Z ? N / 2 + .5 : 1.5, y: Z ? N / 2 + .5 : 1.5, a: Z ? 0 : .8,
                hp: keep ? Math.min(100, keep.hp + 30) : C.health, shieldMax: keep ? keep.shieldMax : (C.shield == null ? 60 : C.shield), shield: 0, regen: 0,
                w: keep ? keep.w : 0, guns: keep ? keep.guns : (Z ? [{ id: 'pistol', mag: 12, reserve: 60 }] : []),
                en: [], eb: [], cool: 0, flash: 0, reload: 0, hurt: 0, grenades: 2, nade: null, round: 0, spawnLeft: 0, between: 120,
                intel: false, hasIntel: !m.intel, lastC: false, lastX: false, lastV: false, msg: Z ? '' : m.brief, msgT: 200, pts: 0, brief: Z ? 0 : 150,
                buyPad: { x: N / 2 + 2.5, y: N / 2 + .5 }, exit: { x: N - 2.5, y: N - 2.5 }, item: m.intel ? { x: N - 3.5, y: 2.5 } : null,
                pickups: [], area: -1, height: 0, vz: 0, crouch: 0, block: 0, strike: 0, strikeId: '', butt: 0, combo: 0, comboT: 0, chain: 0, lastStrike: '', lastMove: '', shake: 0, t: 0, tracers: [],
                bolts: [], fx: [], heat: 0, overheat: 0, burstLeft: 0, burstGap: 0, scope: 0, lastScope: false, feed: [], hitMarker: 0,
                recoil: 0, hitStop: 0, float: [], comboDmg: 0, shieldHit: 0, landKick: 0,
                menu: 0, tab: 0, lastMenu: false, lastTabL: false, lastTabR: false, career: CAREER, medal: 0 };
            s.shield = s.shieldMax;
            /* the armour ability and the killstreak ladder: fresh every mission, like the map */
            s.ability = A.ability(C.ability); s.abCd = 0; s.abT = 0; s.lastQ = false; s.lastR = false;
            s.sprint = 0; s.camo = 0; s.jet = 0; s.lock = 0; s.bubble = 0; s.bubbleT = 0; s.dash = 0;
            s.streakKills = 0; s.pending = 0; s.doneStreaks = []; s.uav = 0; s.sentry = 0; s.chopper = 0; s.burn = 0;
            s.perks = PERKS.slice(); s.usedSecond = 0;
            s.sentryX = s.x; s.sentryY = s.y;
            s.hero = CA.hero ? CA.hero.name : ''; s.look = CA.hero;
            s.friends = [];
            CA.allies.forEach((look, i) => { const dx = 1.8 + i * 1.0, x = s.x + dx, y = s.y + .8, at = free(x, y) ? [x, y] : spawnPoint(2); s.friends.push({ x: at[0], y: at[1], hp: 100, max: 100, down: 0, cd: 26 + i * 14, hit: 0, name: look.name, look: look }); });
            /* soldiers come in three silhouettes: rifleman, heavy with bulkier armour, marksman with a hood and a long rifle */
            if (!Z) for (let i = 0; i < m.enemies; i++) { const [x, y] = spawnPoint(7), st = ['grunt', 'heavy', 'marksman'][i % 3]; s.en.push({ x, y, hp: 3 + (mi > 1 ? 1 : 0), cd: 30 + Math.floor(r() * 60), type: 'soldier', style: st, gunId: st === 'marksman' ? 'sniper' : st === 'heavy' ? 'shotgun' : 'rifle' }); }
            /* guards wait at the insertion point with batons: the first area has to be won with Bmac's fists */
            if (!Z) for (let i = 0; i < (m.guards || 0); i++) { const [x, y] = nearStart(2.1 + i * .8); s.en.push({ x, y, hp: 4 + mi, cd: 20 + i * 12, type: 'guard' }); }
            if (!Z) s.total = m.enemies + (m.guards || 0);
            /* the first weapon is right there in the opening area; the rest are further into the mission */
            if (!Z) (m.find || []).forEach((id, i) => { const W2 = WMERGED[id]; if (!W2) return; const [x, y] = i === 0 ? nearStart(1.6) : nearStart(3.4 + i * 1.4); s.pickups.push({ id: id, x: x, y: y, name: W2.name }); });
            if (!Z && mi === MIS.length - 1 && CA.boss) { let bx = s.exit.x - 1, by = s.exit.y - 1; if (!free(bx, by)) { const q = spawnPoint(4); bx = q[0]; by = q[1]; } s.en.push({ x: bx, y: by, hp: 26, max: 26, cd: 30, type: 'boss', name: CA.boss.name, look: CA.boss }); }
            W3 = null;
        };
        build();
        /* a full campaign run opens on the career's mission select, its cursor already on the first uncleared mission;
         * a single configured mission (a timeline step) goes straight in */
        if (CAREER && !C.single) s.pick = { open: 1, i: A.careerStart(CAREER, mi), pu: 0, no: 0, cTab: 0 };
        const armed = () => s.guns.length > 0;
        const gun = () => armed() ? (WMERGED[s.guns[s.w].id] || A.FISTS) : A.FISTS;
        const say = (m, n) => { s.msg = m; s.msgT = n || 100; };
        const downed = e => {
            if (hasPerk('scavenger') && !Z) for (const gg of s.guns) { const w4 = wep(gg.id) || A.FISTS; gg.reserve += w4.mag; }
            award(); s.feed.push({ text: (armed() ? (gun().short || gun().name) : 'MELEE') + '   ' + (e.type === 'boss' ? (e.name || 'THE COMMANDER').toUpperCase() : e.type === 'zombie' ? 'INFECTED DOWN' : 'HOSTILE DOWN'), t: 300 }); if (s.feed.length > 4) s.feed.shift();
            if (e.type === 'boss') { s.score += 1500; say((e.name || 'THE COMMANDER').toUpperCase() + ' IS DOWN', 160); return; } s.score += Z ? 60 : (C.killScore == null ? 100 : +C.killScore || 0); };
        const hurtFriend = (f, n) => { if (!f || f.down > 0) return; f.hp -= n; f.hit = 8; if (f.hp <= 0) { f.hp = 0; f.down = 900; say(f.name.toUpperCase() + ' IS DOWN', 90); } };
        /* shielded shooter style shields: they soak the hit first and recharge when you break contact */
        const hurt = (n, boom) => {
            if (boom && hasPerk('flak')) n *= .5;          /* flak jacket: explosions do half damage */
            if (s.lock > 0) { s.shake = Math.max(s.shake, 3); return; }                  /* armour lock: nothing gets through */
            if (s.bubble > 0) { const b = Math.min(s.bubble, n); s.bubble -= b; n -= b; if (n <= 0) { s.shake = Math.max(s.shake, 2); s.shieldHit = 8; return; } }
            const t = Math.min(s.shield, n); s.shield -= t; s.hp -= n - t; s.regen = 150; s.hurt = 10; s.shake = Math.max(s.shake, 4);
            if (t > 0) s.shieldHit = 12;                             /* the shield flares when it eats a round */
            if (s.camo > 0) s.camo = Math.min(s.camo, 20);                              /* a hit breaks camouflage */
        };
        const addEnemy = (hp) => { const [x, y] = spawnPoint(8); s.en.push({ x, y, hp, cd: 0, type: 'zombie', sp: .018 + Math.min(.02, s.round * .0012) }); };
        const reloadNow = () => { if (!armed()) return; const g = s.guns[s.w], w = gun(); if (s.reload || g.mag >= w.mag || g.reserve <= 0) return; s.reload = 60; };
        /* ---- damage, splash, projectiles: one place, so every weapon behaves the same way ---- */
        const damageEnemy = (e, n) => {
            if (!e || e.hp <= 0) return;
            const pts = C.hitScore == null ? 10 : +C.hitScore || 0; e.hp -= n; s.pts += pts; s.score += pts; e.hit = 5; s.hitMarker = 9; e.flinch = 7;
            /* the little spray of blood and the damage number, so a hit reads at a glance */
            for (let i = 0; i < 3; i++) s.fx.push({ x: e.x, y: e.y, z: 1.0 + r() * .45, vx: (r() - .5) * .05, vy: (r() - .5) * .05, vz: .02 + r() * .03, t: 9 + (r() * 6 | 0), c: '#a83226' });
            s.float.push({ x: e.x, y: e.y, z: 1.45 + r() * .2, t: 32, v: Math.round(n * 10) / 10, c: n >= 6 ? '#ffd24a' : '#ffd9a0' });
            if (s.float.length > 20) s.float.shift();
            if (e.hp <= 0) { s.kills++; downed(e); if (!Z) s.guns.forEach(gg => { gg.reserve += Math.ceil((wep(gg.id) || A.FISTS).mag / 2); }); }
        };
        /* a blast: everything inside the radius takes less the further out it stands, and so does Bmac */
        const blast = (x, y, rad, dmg, color) => {
            for (const e of s.en) { if (e.hp <= 0) continue; const d = dist(e.x, e.y, x, y); if (d < rad) damageEnemy(e, dmg * (1 - .35 * d / rad)); }
            if (dist(s.x, s.y, x, y) < rad * .8) hurt(dmg * .25, true);
            for (let i = 0; i < 10; i++) { const a2 = i / 10 * Math.PI * 2, sp = .04 + r() * .05; s.fx.push({ x: x, y: y, z: .25 + r() * .6, vx: Math.cos(a2) * sp, vy: Math.sin(a2) * sp, vz: .03 + r() * .04, t: 22 + (r() * 12 | 0), c: color || '#ffb35a' }); }
            s.flash = 7; s.shake = Math.max(s.shake, 8);
        };
        /* a hitscan bullet (or a shotgun pellet): traces along the aim and hits the first body inside the cone */
        const hitscan = (w, spread) => {
            const a = s.a + (r() - .5) * spread * 2; let best = null;
            for (const e of s.en) { if (e.hp <= 0) continue; const ang = Math.atan2(e.y - s.y, e.x - s.x), da = Math.abs(((ang - a + Math.PI * 3) % (Math.PI * 2)) - Math.PI), d = dist(e.x, e.y, s.x, s.y); if (da < .11 / Math.max(.7, d / 4) + .03 && d < cast(ang) + .2 && (!best || d < best.d)) best = { e: e, d: d }; }
            if (best) damageEnemy(best.e, w.dmg);
            const tx = Math.cos(a), tz = Math.sin(a), len = best ? best.d : Math.min(7, cast(a));
            s.tracers.push({ x0: s.x + tx * .45, y0: 1.18, z0: s.y + tz * .45, x1: s.x + tx * len, y1: 1.18, z1: s.y + tz * len, t: 3 });
            return best;
        };
        /* the energy sword: a lunge and a wide arc, no bullets */
        const swordSlash = w => {
            const lunge = (C.swordLunge == null ? 1 : +C.swordLunge || 0) * (w.lunge || 0);
            if (lunge > 0) { const lx = s.x + Math.cos(s.a) * .75 * lunge, ly = s.y + Math.sin(s.a) * .75 * lunge; if (free(lx, ly, PLAYER_R)) { s.x = lx; s.y = ly; } }
            let hit = false;
            for (const e of s.en) { if (e.hp <= 0) continue; const d = dist(e.x, e.y, s.x, s.y); if (d > (w.reach || 3.2)) continue; const ang = Math.atan2(e.y - s.y, e.x - s.x), da = Math.abs(((ang - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI); if (da > .95) continue;
                damageEnemy(e, w.dmg); e.stun = Math.max(e.stun || 0, 30); hit = true; }
            s.flash = 4; s.shake = Math.max(s.shake, hit ? 9 : 3);
            for (let i = 0; i < 6; i++) s.fx.push({ x: s.x + Math.cos(s.a) * (1 + r()), y: s.y + Math.sin(s.a) * (1 + r()), z: .9 + r() * .5, vx: 0, vy: 0, vz: .01, t: 12, c: '#9ff6ff' });
            if (hit) say('ENERGY SWORD', 40);
        };
        /* one shot, whatever the weapon does: pellets, a flying rocket, homing needles, a plasma bolt, or the blade */
        const fireOne = w => {
            s.recoil = Math.min(2.4, (s.recoil || 0) + (w.recoil || 1) * (C.viewRecoil == null ? 1 : Math.max(0, +C.viewRecoil || 0)) * (w.kind === 'covenant' ? .7 : w.id === 'shotgun' ? 1.4 : w.id === 'rocket' ? 1.8 : 1));
            if (w.melee) { swordSlash(w); return; }
            if (w.projectile) {
                const sp = w.kind === 'covenant' ? .34 : (w.id === 'rocket' ? .46 : .5);
                s.bolts.push({ x: s.x + Math.cos(s.a) * .55, y: s.y + Math.sin(s.a) * .55, vx: Math.cos(s.a) * sp, vy: Math.sin(s.a) * sp, life: 110, dmg: w.dmg, splash: w.splash || 0, homing: w.homing || 0, supercombine: w.supercombine || 0, superDmg: w.superDmg || 0, needle: w.supercombine ? 1 : 0, color: w.color || (w.kind === 'covenant' ? '#8fd8ff' : '#ffc46a'), splashColor: w.kind === 'covenant' ? '#8fdcff' : '#ffb35a' });
                s.flash = 3; return;
            }
            for (let p = 0; p < (w.pellets || 1); p++) hitscan(w, w.spread || 0);
            s.flash = 4;
            /* brass out of the ejection port and a puff of smoke, so the gun feels like it is firing */
            if (!w.melee) s.fx.push({ x: s.x + Math.cos(s.a) * .5 - Math.sin(s.a) * .25, y: s.y + Math.sin(s.a) * .5 + Math.cos(s.a) * .25, z: 1.25, vx: -Math.sin(s.a) * .03, vy: Math.cos(s.a) * .03, vz: .02, t: 18, c: '#d8b25a' });
            if (!w.melee) s.fx.push({ x: s.x + Math.cos(s.a) * 1.7, y: s.y + Math.sin(s.a) * 1.7, z: 1.32, vx: Math.cos(s.a) * .02, vy: Math.sin(s.a) * .02, vz: .006, t: 20, c: '#b6b1a2' });
        };
        const fire = () => {
            if (!armed()) return; const g = s.guns[s.w], w = gun();
            if (s.reload || s.overheat > 0) return;
            if (w.melee) { if (s.cool > 0) return; g.mag = Math.max(0, g.mag - 1); s.cool = w.rate; fireOne(w); return; }
            if (s.cool > 0 || s.burstLeft > 0) return; if (g.mag <= 0) { reloadNow(); return; }
            const shots = Math.max(1, Math.min(g.mag, w.burst || 1));
            g.mag -= shots; s.cool = w.rate; s.burstLeft = Math.max(0, shots - 1); s.burstGap = 3;
            fireOne(w);
            if (w.overheat) { s.heat = (s.heat || 0) + w.overheat; if (s.heat >= 100) { s.heat = 100; s.overheat = 90; s.burstLeft = 0; say('PLASMA COIL OVERHEATED', 60); } }
        };
        /* a landed strike: limbs from A.MELEE, a combo multiplier while the chain keeps landing, a throw at close range */
        const meleeHit = id => {
            const Mv = MOVES[id] || MOVES.jab; let hit = false; const prior = s.comboT > 0;
            for (const e of s.en) { if (e.hp <= 0) continue; const d = dist(e.x, e.y, s.x, s.y); if (d > Mv.reach) continue; const ang = Math.atan2(e.y - s.y, e.x - s.x), da = Math.abs(((ang - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI); if (da > Mv.arc) continue;
                if (Mv.parry) { e.stun = Math.max(e.stun || 0, 40); hit = true; continue; }        /* a parry opens the target up; it does no damage itself */
                const jug = (e.air || 0) > 0 ? juggleBonus() : 1;   /* a target still in the air takes the juggle bonus */
                let n = Mv.dmg * (1 + Math.min(4, s.combo) * comboScale()) * jug;
                if (Mv.air && (e.air || 0) <= 0) n *= .5;           /* the air combo is a juggle tool, so it is weak on a standing target */
                e.hp -= n; e.hit = 8; e.stun = Math.max(e.stun || 0, Mv.stun || 0); e.flinch = 9;
                if (Mv.launch) { e.air = Mv.launch; e.airMax = Mv.launch; }
                if (Mv.knockdown) { e.air = Math.max(e.air || 0, 10); e.airMax = Math.max(e.airMax || 0, 10); e.down = Math.max(e.down || 0, 34); }
                hit = true; s.shake = Math.max(s.shake, Mv.launch ? 9 : 6);
                /* impact stop: a few frozen frames on the blow, the way a 3D fighting game sells a hit */
                s.hitStop = Math.max(s.hitStop, Math.round((Mv.launch ? 5 : Mv.dmg > 4 ? 4 : 3) * (C.hitStop == null ? 1 : Math.max(0, +C.hitStop || 0))));
                s.comboDmg = (s.comboDmg || 0) + n;
                for (let i = 0; i < 4; i++) s.fx.push({ x: e.x, y: e.y, z: 1.0 + r() * .5, vx: (r() - .5) * .07, vy: (r() - .5) * .07, vz: .03 + r() * .04, t: 10 + (r() * 8 | 0), c: Mv.launch ? '#ffd88a' : '#c8402e' });
                s.float.push({ x: e.x, y: e.y, z: 1.5, t: 32, v: Math.round(n * 10) / 10, c: Mv.launch || n >= 6 ? '#ffd24a' : '#ffd9a0' });
                if (s.float.length > 20) s.float.shift();
                if (e.hp <= 0) { s.kills++; downed(e); } }
            if (hit) {
                s.combo++; s.comboT = comboWindow(); s.score += (C.comboScore == null ? 15 : +C.comboScore || 0) * s.combo; s.lastMove = Mv.name;
                /* walk down the ten-hit string: the landed move decides the next one, and the finisher loops back to the jab */
                const at = A.MELEE_STRING.indexOf(id);
                s.chain = (at >= 0 && (s.stringing || id === 'jab')) ? (at + 1) % A.MELEE_STRING.length : 0;
                if (s.combo >= 3) say(s.combo + ' HIT COMBO', 60);
            } else s.chain = 0;
        };
        /* ---- the signature finish: Halo's assassination, Call of Duty's execution and Tekken's camera in one move.
         * 1+2 over a man still reeling from a combo (stunned, launched or flinching) stops the fight, swings the camera
         * to a side angle with letterbox and grain, and kills him - the shot the game is meant to be remembered by. */
        /* ---- the impact beat: the blow lands in slow motion, with its own hit sound per setup ------------------
         * Four short sounds synthesised in the browser (silent in node and in the tests, no sample bank needed). */
        const AU = (() => {
            const AC = (typeof AudioContext !== 'undefined' && AudioContext) || (typeof window !== 'undefined' && (window.AudioContext || window.webkitAudioContext)) || null;
            let ac = null;
            const ctx = () => { if (!AC) return null; try { if (!ac) ac = new AC(); if (ac.state === 'suspended') ac.resume(); } catch (e) { return null; } return ac; };
            const burst = (dur, cut, vol) => { const a = ctx(); if (!a) return; const n = Math.max(1, (a.sampleRate * dur) | 0), b = a.createBuffer(1, n, a.sampleRate), d = b.getChannelData(0); let y = 0; for (let i = 0; i < n; i++) { y += (Math.random() * 2 - 1 - y) * cut; const e = 1 - i / n; d[i] = y * e * e * vol; } const s2 = a.createBufferSource(), g2 = a.createGain(); s2.buffer = b; s2.connect(g2); g2.connect(a.destination); s2.start(); };
            const tone = (h0, h1, dur, vol) => { const a = ctx(); if (!a) return; const o2 = a.createOscillator(), g2 = a.createGain(), t0 = a.currentTime; o2.type = 'square'; o2.frequency.setValueAtTime(h0, t0); o2.frequency.exponentialRampToValueAtTime(Math.max(20, h1), t0 + dur); g2.gain.setValueAtTime(vol, t0); g2.gain.exponentialRampToValueAtTime(.0001, t0 + dur); o2.connect(g2); g2.connect(a.destination); o2.start(t0); o2.stop(t0 + dur + .02); };
            return { burst, tone };
        })();
        const execImpact = kind => {
            if (kind === 'wall') { AU.burst(.3, .12, .8); AU.tone(95, 42, .22, .18); AU.burst(.16, .5, .3); }       /* body into concrete, rubble after */
            else if (kind === 'ground') { AU.burst(.22, .09, .7); AU.tone(70, 36, .26, .2); }                       /* a knee and a stomp into the floor */
            else if (kind === 'air') { AU.burst(.34, .16, .9); AU.tone(190, 40, .3, .18); }                         /* the long fall into the slam */
            else { AU.tone(1200, 700, .06, .14); AU.burst(.1, .7, .45); }                                          /* a sharp snap in the quiet */
            return kind;
        };
        /* the finish reads off how the man was put there: caught in the air, already on the floor, shoved into a wall,
         * or dropped quietly from behind. Each variant has its own camera, pose, caption and bonus. */
        const execKind = e => {
            if ((e.air || 0) > 0 && C.execAir !== 0) return 'air';
            if ((e.down || 0) > 0 && (e.air || 0) <= 0 && C.execGround !== 0) return 'ground';
            if (C.execWall !== 0) {
                const away = Math.atan2(e.y - s.y, e.x - s.x);
                if (wallAt(e.x + Math.cos(away) * 1.1, e.y + Math.sin(away) * 1.1) || wallAt(e.x + Math.cos(away) * 1.7, e.y + Math.sin(away) * 1.7)) return 'wall';
            }
            return 'stand';
        };
        const startExec = (e, kind) => {
            const dur = Math.max(40, (C.execTicks == null ? 76 : +C.execTicks) | 0);
            /* a variant switched off in the editor falls back to the silent drop rather than refusing the finish */
            const K = C['exec' + kind[0].toUpperCase() + kind.slice(1)] === 0 ? 'stand' : kind;
            const key = { wall: 'execScoreWall', ground: 'execScoreGround', air: 'execScoreAir' }[K];
            const name = { wall: 'WALL SLAM', ground: 'GROUND FINISH', air: 'AIR CATCH' }[K] || 'EXECUTION';
            const pose = { wall: 'throw', ground: 'sweep', air: 'upper' }[K] || 'throw';
            s.exec = { t: 0, dur, e, hit: 0, kind: K, name, pose, score: key ? (C[key] == null ? A.DEFAULTS.military[key] : +C[key] || 0) : (C.execScore == null ? 250 : +C.execScore || 0) };
            s.strike = MOVES[pose].frames; s.strikeId = pose; s.lastStrike = pose; s.hitStop = 0; s.msgT = 0; s.shake = 5;
            if (K === 'air') { e.air = Math.max(e.air || 0, 34); e.airMax = Math.max(e.airMax || 34, 34); }
            if (K === 'ground') { e.crouch = 1; e.air = 0; }
        };
        const execTarget = () => s.en.filter(e => e.hp > 0 && e.type !== 'boss' && dist(e.x, e.y, s.x, s.y) < 2.2)
            .map(e => { const ang = Math.atan2(e.y - s.y, e.x - s.x), da = Math.abs(((ang - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI); return { e, kind: execKind(e), ok: da < 1.05 && ((e.stun || 0) > 0 || (e.air || 0) > 0 || (e.flinch || 0) > 0) }; })
            .filter(x => x.ok).sort((a, b) => dist(a.e.x, a.e.y, s.x, s.y) - dist(b.e.x, b.e.y, s.x, s.y))[0];
        /* Tekken-style input: 1 = left punch, 2 = right punch, 3 = left kick, 4 = right kick; f (forward, Up) and
         * d (crouch, Ctrl) in front of a button, 1+2 for the throw, b+1+3 for the parry while guarded. The commands
         * come from the move book itself, so a designer who changes a row's command changes the input with it. */
        const strike = k => {
            if (s.strike > 0) return;
            const p1 = !!k.z, p2 = !!k.x, p3 = !!k.c, p4 = !!(k.v || k.melee);
            if (!p1 && !p2 && !p3 && !p4) return;
            const fwd = !!k.ArrowUp, duck = !!(k.Control || k.crouch), back = !!k.ArrowDown;
            const btn = [p1 ? '1' : '', p2 ? '2' : '', p3 ? '3' : '', p4 ? '4' : ''].filter(Boolean).join('+');
            const pre = back ? 'b+' : fwd ? 'f+' : duck ? 'd+' : '';
            /* the execution owns 1+2 whenever a staggered man is in reach; the ten-hit string's own last blow keeps its
             * button, and otherwise 1+2 is still the suplex */
            const nextString = (s.comboT > 0 && (s.chain || 0) > 0) ? A.MELEE_STRING[s.chain] : '';
            if (!armed() && !pre && btn === '1+2' && C.executions !== 0 && nextString !== 'finisher') { const T2 = execTarget(); if (T2) { startExec(T2.e, T2.kind); return; } }
            const airborne = s.en.some(e => e.hp > 0 && (e.air || 0) > 0 && dist(e.x, e.y, s.x, s.y) < 2.4);
            let id = '', stringing = 0;
            /* the next blow of the ten-hit string owns its own button while the window is open */
            const nxt = (s.comboT > 0 && (s.chain || 0) > 0) ? A.MELEE_STRING[s.chain] : '';
            if (nxt && !pre && MOVES[nxt] && String(MOVES[nxt].limb) === btn) { id = nxt; stringing = 1; }
            if (!id && !pre && airborne && btn.length === 1) id = 'juggle';   /* a launched body gets juggled, not strung */
            if (!id) id = CMD[pre + btn] || CMD[btn] || '';
            if (id === 'throw' && !s.en.some(e => e.hp > 0 && dist(e.x, e.y, s.x, s.y) < 1.7)) id = 'jab';
            if (!id) return;
            s.stringing = stringing; s.strike = (MOVES[id] || MOVES.jab).frames; s.strikeId = id; meleeHit(id); s.lastStrike = id;
        };
        /* shielded shooter melee: a rifle butt when you have a gun, heavy and short, knocking the target out of the fight for a moment */
        const butt = () => { if (s.butt > 0) return; s.butt = 26; let hit = false; for (const e of s.en) { if (e.hp <= 0) continue; const d = dist(e.x, e.y, s.x, s.y), ang = Math.atan2(e.y - s.y, e.x - s.x), da = Math.abs(((ang - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI); if (d < 2.1 && da < .6) { e.hp -= 7; e.hit = 8; e.stun = Math.max(e.stun || 0, 30); hit = true; s.shake = 8; if (e.hp <= 0) { s.kills++; downed(e); } } } if (hit) { s.score += 25; say('MELEE', 40); } };
        /* ---- armour ability + killstreak rewards ------------------------------------------------------------ */
        const abScale = () => Math.max(.2, (C.abilityPower == null ? 100 : C.abilityPower) / 100);
        const activate = () => {
            const a = s.ability; if (!a || !a.dur || s.abCd > 0) return;
            s.abCd = Math.max(30, Math.round((a.cd || 60) * abScale() * (hasPerk('marathon') ? .6 : 1))); s.abT = a.dur;
            if (a.id === 'sprint') s.sprint = a.dur;
            else if (a.id === 'camo') s.camo = a.dur;
            else if (a.id === 'jet') s.jet = a.dur;
            else if (a.id === 'lock') s.lock = a.dur;
            else if (a.id === 'bubble') { s.bubble = 45; s.bubbleT = a.dur; }   /* 45 points of dome, on its own clock */
            else if (a.id === 'decoy') s.friends.push({ x: s.x, y: s.y, hp: 1, max: 1, down: 0, cd: 99, hit: 0, name: 'DECOY', decoy: 1, life: a.dur, look: s.look || { top: '#3a4a60', skin: '#c99a72', pants: '#2a3140' } });
            else if (a.id === 'evade') s.dash = a.dur;
            say(a.name.toUpperCase() + ' OUT', 60);
        };
        const useStreak = () => {
            if (!s.pending) { say('NO KILLSTREAK REWARD READY', 50); return; }
            const id = s.pending, rw = A.streak(id); s.pending = 0; s.streakKills = 0;
            if (id === 'uav') s.uav = rw.dur;
            else if (id === 'sentry') { s.sentry = rw.dur; s.sentryX = s.x; s.sentryY = s.y; }
            else if (id === 'chopper') s.chopper = rw.dur;
            else if (id === 'napalm') s.burn = 110;
            else if (id === 'dogs') { for (let d3 = 0; d3 < 3; d3++) { const [ex, ey] = spawnPoint(3); s.friends.push({ x: ex, y: ey, hp: 60, max: 60, down: 0, cd: 10 + d3 * 6, hit: 0, name: 'DOG ' + (d3 + 1), dog: 1, look: { top: '#6a4a2a', skin: '#8a6a3a', hair: '#3a2a1a', pants: '#4a3a22' } }); } }
            else if (id === 'care') {
                s.grenades = Math.min(4, s.grenades + 1);
                const w2 = A.WEAPONS[Math.min(A.WEAPONS.length - 1, 1 + Math.floor(r() * (A.WEAPONS.length - 1)))];   /* the care package drops a random gun, never the sword */
                s.guns.push({ id: w2.id, mag: w2.mag, reserve: w2.reserve }); s.w = s.guns.length - 1;
                say('CARE PACKAGE: ' + w2.name.toUpperCase(), 120); return;
            }
            say(rw.name.toUpperCase() + ' INBOUND', 120);
        };
        const award = () => {
            if (!C.killstreaks) return;
            s.streakKills = (s.streakKills || 0) + 1;
            const ease = Math.max(.2, (C.streakEase == null ? 100 : C.streakEase) / 100);
            const list = (C.streakList && C.streakList.length ? C.streakList.filter(x => x && x.id && x.on !== false) : A.STREAKS);
            const done = s.doneStreaks || (s.doneStreaks = []);
            const next = list.map(x => ({ id: x.id, at: Math.max(1, Math.round((x.at || A.streak(x.id).at) * ease) - (hasPerk('hardline') ? 1 : 0)) }))
                .filter(x => x.at <= s.streakKills && done.indexOf(x.id) < 0).sort((a2, b2) => a2.at - b2.at)[0];
            if (!next) return;
            done.push(next.id); s.pending = next.id;
            say('REWARD: ' + A.streak(next.id).name.toUpperCase() + '  PRESS R', 140);
        };
        /* the strip under the score: what is recharging, what is waiting, and the compass a UAV gives you */
        const milHud = g => {
            const a = s.ability; if (!a) return;
            const cw = 78, x0 = W - 4 - cw, y0 = 46;
            const full = Math.max(1, Math.round((a.cd || 1) * abScale())), ready = a.cd ? 1 - s.abCd / full : 1;
            fillText(g, 'Q ' + a.name.toUpperCase(), x0, y0, s.abCd > 0 ? '#8aa' : '#9fe', 7);
            g.fillStyle = '#123'; g.fillRect(x0, y0 + 3, cw, 3);
            g.fillStyle = a.color || '#6cf'; g.fillRect(x0, y0 + 3, cw * clamp(ready, 0, 1), 3);
            if (s.pending) fillText(g, 'R: ' + A.streak(s.pending).name.toUpperCase(), x0, y0 + 16, '#ffd24a', 7);
            else if (s.streakKills) fillText(g, 'STREAK ' + s.streakKills, x0, y0 + 16, '#8aa', 7);
            if (PERKS.length) fillText(g, PERKS.map(id => A.perk(id).short).join(' '), x0, y0 + 35, '#8aa', 7);
            if (s.uav > 0) {
                fillText(g, 'UAV', x0, y0 + 26, '#5f5', 7);
                g.fillStyle = '#5f5';
                for (const e of s.en) if (e.hp > 0) { const ang2 = Math.atan2(e.y - s.y, e.x - s.x), da2 = ((ang2 - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI; if (Math.abs(da2) < 1.3) g.fillRect(W / 2 + da2 * 96, 22, 2, 2); }
            }
        };
        /* ---- the modern-warfare HUD: compass with an objective marker, objective text, kill feed, ammo block, segmented
         * health and shield, a hit marker, a scope, a light vignette. One function for the 3D frame and the 2D fallback. */
        /* ---- the start menu: the one place the game spells the buttons out, and the move book in the layout a 3D
         * fighting game uses (command, name, damage, hit level), not a legend sprayed across the HUD. It opens on the
         * mission card before the fight and comes back on Enter during it. ---- */
        const menuTabs = CAREER ? ['MISSION', 'CONTROLS', 'MOVE LIST', 'CAREER'] : ['MISSION', 'CONTROLS', 'MOVE LIST'];
        const menuWrap = (g, txt, x, y, w, size, col) => {
            const words = String(txt || '').split(' '); let line = '', yy = y;
            for (const word of words) { const test = (line + ' ' + word).trim(); if (line && test.length * size * .62 > w) { fillText(g, line, x, yy, col, size); line = word; yy += size + 4; } else line = test; }
            if (line) fillText(g, line, x, yy, col, size);
            return yy;
        };
        const menuRow = (g, Mv, x, y) => {
            fillText(g, Mv.cmd, x, y, '#ffd24a', 7);
            fillText(g, Mv.name.toUpperCase(), x + 40, y, '#f0e8cc', 7);
            fillText(g, Mv.dmg ? (Math.round(Mv.dmg * 10) / 10).toFixed(1) : '-', x + 116, y, 'rgba(226,214,178,.9)', 7, 'right');
            fillText(g, Mv.hits || '', x + 128, y, '#9fb0c8', 6, 'center');
        };
        const menuScreen = g => {
            g.fillStyle = '#070907'; g.fillRect(0, 0, W, H);
            g.fillStyle = 'rgba(255,255,255,.028)'; g.fillRect(10, 42, W - 20, 172);
            fillText(g, 'BMAC GOES TO WAR', W / 2, 15, '#e8d9a8', 11, 'center');
            let tx = W / 2 - 90;
            for (let i = 0; i < menuTabs.length; i++) {
                const on = s.tab === i, tw = 58;
                g.fillStyle = on ? 'rgba(255,210,74,.18)' : 'rgba(255,255,255,.03)'; g.fillRect(tx, 22, tw, 12);
                if (on) { g.fillStyle = '#ffd24a'; g.fillRect(tx, 33, tw, 1); }
                fillText(g, menuTabs[i], tx + tw / 2, 31, on ? '#ffe9a8' : 'rgba(200,196,178,.66)', 7, 'center');
                tx += tw + 4;
            }
            g.fillStyle = 'rgba(220,208,180,.16)'; g.fillRect(10, 38, W - 20, 1);
            if (s.tab === 0) {
                /* the mission card: what this run is, and how it stands */
                const m = MIS[mi];
                fillText(g, 'MISSION ' + (mi + 1) + ': ' + m.name.toUpperCase(), W / 2, 57, '#e8d9a8', 9, 'center');
                const ly = menuWrap(g, m.brief, 30, 76, W - 60, 8, '#fff');
                const goal = m.goal === 'kill' ? 'ELIMINATE THE GARRISON' : m.goal === 'intel' ? 'RECOVER THE INTEL, THEN EXTRACT' : 'REACH THE EXTRACTION POINT';
                fillText(g, 'OBJECTIVE: ' + goal, W / 2, ly + 24, '#ffd24a', 7, 'center');
                if ((m.areas || []).length) fillText(g, 'AREA: ' + String((m.areas || [])[s.area] || '').toUpperCase(), W / 2, ly + 38, 'rgba(214,204,170,.8)', 7, 'center');
                fillText(g, 'HP ' + Math.max(0, Math.round(s.hp)) + '    SCORE ' + s.score + '    ' + (armed() ? (gun().short || gun().name).toUpperCase() : 'UNARMED') + '    ' + (s.ability ? s.ability.name.toUpperCase() : 'NO ABILITY'), W / 2, ly + 60, '#cfe0e8', 7, 'center');
                /* the premise: the same private-security-company story the N64 prologue tells */
                (A.STORY || []).forEach((line, i) => fillText(g, line, W / 2, ly + 74 + i * 9, 'rgba(214,204,170,.66)', 6, 'center'));
                fillText(g, 'Unarmed: 1 2 3 4 are the limbs - the MOVE LIST tab has the book.', W / 2, ly + 108, 'rgba(200,196,178,.72)', 6, 'center');
            } else if (s.tab === 1) {
                /* the controls tab: everything the keys do, including the fighting-game limb buttons */
                const pad = PAD();
                /* the prompts are whatever the player last touched: a DualShock has no Z, X or Ctrl on it */
                const kit = pad
                    ? [['MOVE', 'D-PAD'], ['TURN', 'D-PAD'], ['STRAFE', 'L1'], ['CROUCH', 'R1'], ['JUMP', 'L3'], ['FIRE', 'R2'], ['AIM / SCOPE', 'L2'], ['RELOAD', 'TRIANGLE'], ['SWAP WEAPON', 'CROSS'], ['RIFLE BUTT', 'CIRCLE'], ['GRENADE', 'UP + DOWN'], ['ARMOUR ABILITY', 'R3'], ['KILLSTREAK', 'CREATE'], ['START MENU', 'OPTIONS']]
                    : [['MOVE', 'UP / DOWN'], ['TURN', 'LEFT / RIGHT'], ['STRAFE', 'SHIFT'], ['CROUCH', 'CTRL'], ['JUMP', 'SPACE'], ['FIRE', 'Z'], ['AIM / SCOPE', 'F'], ['RELOAD', 'X'], ['SWAP WEAPON', 'C'], ['RIFLE BUTT', 'V'], ['GRENADE', 'UP + DOWN'], ['ARMOUR ABILITY', 'Q'], ['KILLSTREAK', 'R'], ['START MENU', 'ENTER / ESC']];
                const fists = pad
                    ? [['1', 'LEFT PUNCH', 'SQUARE'], ['2', 'RIGHT PUNCH', 'TRIANGLE'], ['3', 'LEFT KICK', 'CROSS'], ['4', 'RIGHT KICK', 'CIRCLE'], ['f', 'FORWARD', 'D-PAD UP'], ['d', 'CROUCH', 'R1'], ['b', 'GUARD', 'D-PAD DOWN'], ['1+2', 'THROW', 'SQUARE+TRIANGLE'], ['b+1+3', 'PARRY', 'DOWN+SQ+CROSS'], ['any', 'AIR COMBO', 'ANY']]
                    : [['1', 'LEFT PUNCH', 'Z'], ['2', 'RIGHT PUNCH', 'X'], ['3', 'LEFT KICK', 'C'], ['4', 'RIGHT KICK', 'V'], ['f', 'FORWARD', 'UP'], ['d', 'CROUCH', 'CTRL'], ['b', 'BACK / GUARD', 'DOWN'], ['1+2', 'THROW', 'Z + X'], ['b+1+3', 'PARRY', 'DOWN+Z+C'], ['any', 'AIR COMBO', 'ANY']];
                fillText(g, pad ? 'PLAYSTATION PAD' : 'KEYBOARD', W - 16, 52, '#9fb0c8', 6, 'right');
                fillText(g, 'SOLDIER', 20, 52, '#e8d9a8', 8);
                kit.forEach((r, i) => { fillText(g, r[0], 20, 66 + i * 10, 'rgba(214,204,170,.86)', 7); fillText(g, r[1], 150, 66 + i * 10, '#fff', 7, 'right'); });
                fillText(g, 'FISTS', 186, 52, '#e8d9a8', 8);
                fists.forEach((r, i) => { fillText(g, r[0], 186, 66 + i * 10, '#ffd24a', 7); fillText(g, r[1], 212, 66 + i * 10, 'rgba(214,204,170,.86)', 7); fillText(g, r[2], W - 12, 66 + i * 10, '#fff', 7, 'right'); });
            } else if (s.tab === 2) {
                /* the move list: two panels, commands on the left, exactly the notation the engine reads */
                for (const [head, ids, x] of [['PUNCHES', ['jab', 'hook', 'cross', 'upper', 'elbow', 'throw'], 16], ['KICKS', ['front', 'launcher', 'low', 'kick', 'sweep', 'parry'], 160]]) {
                    fillText(g, head, x, 52, '#e8d9a8', 8);
                    fillText(g, 'CMD', x, 62, 'rgba(180,176,160,.7)', 6); fillText(g, 'MOVE', x + 40, 62, 'rgba(180,176,160,.7)', 6); fillText(g, 'DMG', x + 116, 62, 'rgba(180,176,160,.7)', 6, 'right'); fillText(g, 'LV', x + 128, 62, 'rgba(180,176,160,.7)', 6, 'center');
                    ids.forEach((id, i) => menuRow(g, MOVES[id], x, 74 + i * 14));
                }
                g.fillStyle = 'rgba(220,208,180,.14)'; g.fillRect(16, 160, W - 32, 1);
                fillText(g, '10-HIT STRING', 16, 172, '#e8d9a8', 8);
                fillText(g, A.MELEE_STRING.map(id => (MOVES[id] || {}).limb || '?').join(','), W - 16, 172, '#ffd24a', 8, 'right');
                fillText(g, 'any button on an airborne target is the air combo', 16, 186, 'rgba(214,204,170,.8)', 7);
                fillText(g, 'h high    m mid    l low    t throw', W / 2, 192, 'rgba(160,176,196,.8)', 6, 'center');
                fillText(g, '1+2 ON A STAGGERED MAN: WALL SLAM / GROUND FINISH / AIR CATCH', W / 2, 201, 'rgba(255,214,120,.9)', 6, 'center');
            } else {
                /* the career tab: every mission, its medal and its best, and which ones the save has opened */
                const car = s.career || A.careerBlank(), sel = s.cTab || 0;
                fillText(g, 'CAREER', 16, 54, '#e8d9a8', 8);
                fillText(g, 'MEDAL', W - 72, 54, 'rgba(180,176,160,.7)', 6, 'right'); fillText(g, 'BEST', W - 16, 54, 'rgba(180,176,160,.7)', 6, 'right');
                careerList(g, 16, 70, sel, 20);
                const open = A.careerUnlocked(car, sel);
                fillText(g, open ? (PAD() ? 'CROSS  START MISSION ' + (sel + 1) : 'Z  START MISSION ' + (sel + 1)) : 'CLEAR MISSION ' + sel + ' FIRST', W / 2, 166, open ? '#ffd24a' : '#cf5a48', 7, 'center');
                fillText(g, 'BRONZE FOR A CLEAR: SILVER AND GOLD FOR A HIGHER SCORE', W / 2, 180, 'rgba(160,176,196,.8)', 6, 'center');
            }
            fillText(g, (s.brief > 0 ? (PAD() ? 'SQUARE / R2  START MISSION' : 'Z  START MISSION') : (PAD() ? 'OPTIONS  RESUME' : 'ENTER  RESUME')) + (PAD() ? '      D-PAD  SWITCH TAB' : '      LEFT / RIGHT  SWITCH TAB'), W / 2, H - 9, 'rgba(206,198,172,.85)', 7, 'center');
        };
        /* the career list shared by the boot select screen and the start-menu career tab */
        const careerList = (g, x, y, sel, step) => {
            const car = s.career || A.careerBlank();
            for (let i = 0; i < MIS.length; i++) {
                const open = A.careerUnlocked(car, i), m = car.medals[i] || 0, on = i === sel;
                if (on) { g.fillStyle = 'rgba(255,210,74,.13)'; g.fillRect(x - 4, y + i * step - 8, W - 2 * x + 8, step - 1); }
                fillText(g, (on ? '>' : ' ') + ' ' + (i + 1) + '  ' + MIS[i].name.toUpperCase(), x, y + i * step, open ? (on ? '#ffe9a8' : '#e8e0c4') : 'rgba(150,146,132,.6)', 8);
                if (open) {
                    fillText(g, m ? A.CAREER_MEDALS[m] : '-', W - x - 70, y + i * step, m === 3 ? '#ffd24a' : m === 2 ? '#cfdce6' : m === 1 ? '#c89a6a' : 'rgba(160,156,140,.7)', 7, 'right');
                    fillText(g, String(car.best[i] || 0), W - x, y + i * step, 'rgba(200,196,178,.8)', 7, 'right');
                } else fillText(g, 'LOCKED', W - x, y + i * step, 'rgba(200,110,96,.9)', 7, 'right');
            }
        };
        /* the boot screen of a career run: the whole campaign in one list, with medals and what is still locked */
        const careerScreen = g => {
            g.fillStyle = '#070907'; g.fillRect(0, 0, W, H);
            fillText(g, 'BMAC GOES TO WAR', W / 2, 20, '#e8d9a8', 13, 'center');
            fillText(g, 'CAREER', W / 2, 37, '#ffd24a', 8, 'center');
            const car = s.career || A.careerBlank(), sel = s.pick ? s.pick.i : 0;
            fillText(g, 'MEDAL', W - 88, 52, 'rgba(180,176,160,.7)', 6, 'right'); fillText(g, 'BEST', W - 20, 52, 'rgba(180,176,160,.7)', 6, 'right');
            careerList(g, 20, 68, sel, 24);
            const m = MIS[sel], open = A.careerUnlocked(car, sel);
            g.fillStyle = 'rgba(255,255,255,.04)'; g.fillRect(12, 168, W - 24, 50);
            if (open) {
                fillText(g, m.name.toUpperCase(), 20, 181, '#e8d9a8', 8);
                fillText(g, m.brief, 20, 193, 'rgba(214,204,170,.85)', 7);
                fillText(g, 'BEST ' + (car.best[sel] || 0) + '   ' + (car.medals[sel] ? A.CAREER_MEDALS[car.medals[sel]] + ' MEDAL' : 'NO MEDAL YET'), 20, 207, '#cfe0e8', 7);
            } else fillText(g, s.pick && s.pick.no > 0 ? 'THAT MISSION IS LOCKED.' : 'CLEAR MISSION ' + sel + ' TO UNLOCK THIS ONE.', W / 2, 196, '#cf5a48', 8, 'center');
            fillText(g, (PAD() ? 'D-PAD  CHOOSE      CROSS  START' : 'UP / DOWN  CHOOSE      Z  START'), W / 2, H - 8, 'rgba(206,198,172,.85)', 7, 'center');
        };
        const codHud = g => {
            const gn = armed() ? s.guns[s.w] : null, wp = gun();
            const diff = a2 => ((a2 - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI;
            /* vignette + the red edges of taking fire */
            if (g.createRadialGradient) { try { const rg = g.createRadialGradient(W / 2, H / 2, H * .32, W / 2, H / 2, H * .82); rg.addColorStop(0, 'rgba(0,0,0,0)'); rg.addColorStop(1, 'rgba(6,8,6,.46)'); g.fillStyle = rg; g.fillRect(0, 0, W, H); } catch (e) {} }
            if (s.hurt > 0 || s.hp < 30) { const a2 = Math.max(s.hurt / 26, s.hp < 30 ? .28 : 0); g.fillStyle = 'rgba(120,10,8,' + Math.min(.45, a2) + ')'; g.fillRect(0, 0, W, 7); g.fillRect(0, H - 7, W, 7); g.fillRect(0, 0, 6, H); g.fillRect(W - 6, 0, 6, H); }
            /* the energy shield flares in a ring when it eats a round */
            if (s.shieldHit > 0) { g.strokeStyle = 'rgba(120,214,240,' + Math.min(.7, s.shieldHit / 12) + ')'; g.lineWidth = 3; g.beginPath(); g.arc(W / 2, H / 2, H * .46, 0, 7); g.stroke(); }
            /* scope: the sniper's tunnel with range lines */
            if (s.scope) {
                g.fillStyle = 'rgba(0,0,0,.85)'; g.fillRect(0, 0, W, H / 2 - 44); g.fillRect(0, H / 2 + 44, W, H / 2 - 44); g.fillRect(0, H / 2 - 44, W / 2 - 66, 88); g.fillRect(W / 2 + 66, H / 2 - 44, W / 2 - 66, 88);
                g.strokeStyle = 'rgba(198,214,196,.4)'; g.lineWidth = 1; g.beginPath(); g.moveTo(W / 2 - 66, H / 2); g.lineTo(W / 2 + 66, H / 2); g.moveTo(W / 2, H / 2 - 44); g.lineTo(W / 2, H / 2 + 44); g.stroke();
                for (let i = 1; i < 4; i++) { g.fillStyle = 'rgba(198,214,196,.35)'; g.fillRect(W / 2 - 40 + i * 20, H / 2 - 2, 1, 4); }
            } else {
                g.strokeStyle = s.hitMarker > 0 ? '#ffd9c2' : 'rgba(232,240,230,.85)'; g.lineWidth = 1; g.beginPath();
                g.moveTo(W / 2 - 8, H / 2); g.lineTo(W / 2 - 3, H / 2); g.moveTo(W / 2 + 3, H / 2); g.lineTo(W / 2 + 8, H / 2); g.moveTo(W / 2, H / 2 - 8); g.lineTo(W / 2, H / 2 - 3); g.moveTo(W / 2, H / 2 + 3); g.lineTo(W / 2, H / 2 + 8); g.stroke();
            }
            /* the hit marker: four ticks that flash when a shot lands */
            if (s.hitMarker > 0) { g.strokeStyle = '#ffe6d0'; g.lineWidth = 2; g.beginPath(); g.moveTo(W / 2 - 7, H / 2 - 7); g.lineTo(W / 2 - 3, H / 2 - 3); g.moveTo(W / 2 + 7, H / 2 - 7); g.lineTo(W / 2 + 3, H / 2 - 3); g.moveTo(W / 2 - 7, H / 2 + 7); g.lineTo(W / 2 - 3, H / 2 + 3); g.moveTo(W / 2 + 7, H / 2 + 7); g.lineTo(W / 2 + 3, H / 2 + 3); g.stroke(); }
            /* compass strip with the objective marker and, with a UAV, the enemy blips */
            const cw = 168, head = ((s.a * 180 / Math.PI) % 360 + 360) % 360;
            g.fillStyle = 'rgba(12,14,10,.62)'; g.fillRect(W / 2 - cw / 2, 0, cw, 10);
            g.fillStyle = 'rgba(206,190,150,.4)'; g.fillRect(W / 2 - cw / 2, 10, cw, 1);
            for (let d = -75; d <= 75; d += 15) { const tick = ((Math.round(head + d) % 90) + 90) % 90 < 8, x = W / 2 + d * (cw / 168); g.fillStyle = tick ? '#e6dcc0' : 'rgba(198,188,158,.4)'; g.fillRect(x, tick ? 1 : 3, 1, tick ? 8 : 4); }
            for (const [lbl, ang] of [['N', 0], ['E', 90], ['S', 180], ['W', 270]]) { const dd = ((ang - head + 540) % 360) - 180; if (Math.abs(dd) < 74) fillText(g, lbl, W / 2 + dd * (cw / 168), 9, '#e6dcc0', 7, 'center'); }
            const goal = Z ? null : (!s.hasIntel && s.item ? s.item : s.exit);
            if (goal) { const dd = diff(Math.atan2(goal.y - s.y, goal.x - s.x)) * 180 / Math.PI; if (Math.abs(dd) < 74) { const x = W / 2 + dd * (cw / 168); g.fillStyle = '#ffd24a'; g.beginPath(); g.moveTo(x, 11); g.lineTo(x - 3, 15); g.lineTo(x + 3, 15); g.fill(); } }
            if (s.uav > 0) { g.fillStyle = '#7f8'; for (const e of s.en) if (e.hp > 0) { const dd = diff(Math.atan2(e.y - s.y, e.x - s.x)) * 180 / Math.PI; if (Math.abs(dd) < 74) g.fillRect(W / 2 + dd * (cw / 168) - 1, 12, 2, 2); } }
            /* objective (top left) and score + kill feed (top right) */
            fillText(g, Z ? 'SURVIVE  ROUND ' + s.round + '/' + C.rounds : 'M' + (mi + 1) + '  ' + MIS[mi].name.toUpperCase(), 4, 10, '#e8e0c4', 8);
            const areaNm = Z ? '' : ((MIS[mi].areas || [])[s.area] || '').toUpperCase();
            if (areaNm) fillText(g, areaNm, 4, 20, 'rgba(214,204,170,.8)', 7);
            fillText(g, 'SCORE ' + s.score, W - 4, 12, '#e8e0c4', 8, 'right');
            s.feed.slice(-3).forEach((f, i) => fillText(g, f.text, W - 4, 26 + i * 9, 'rgba(232,224,196,' + Math.min(1, f.t / 90).toFixed(2) + ')', 7, 'right'));
            /* health and shield, segmented, bottom left */
            g.fillStyle = 'rgba(10,12,10,.5)'; g.fillRect(4, H - 33, 112, 29);
            for (let i = 0; i < 10; i++) { const on = s.hp > i * 10; g.fillStyle = on ? (s.hp < 30 ? '#cf5a38' : '#d2c9a6') : 'rgba(70,72,62,.6)'; g.fillRect(8 + i * 8.6, H - 28, 6.6, 7); }
            g.fillStyle = '#2c302c'; g.fillRect(8, H - 17, 72, 3); g.fillStyle = '#86c8dc'; g.fillRect(8, H - 17, 72 * clamp(s.shield / s.shieldMax, 0, 1), 3);
            fillText(g, 'HP ' + Math.max(0, Math.round(s.hp)) + (armed() ? '' : '  FISTS'), 8, H - 22, '#e8e0c4', 7);
            /* ammo block, bottom right */
            if (gn) {
                g.fillStyle = 'rgba(10,12,10,.5)'; g.fillRect(W - 118, H - 33, 114, 29);
                fillText(g, (wp.short || wp.name).toUpperCase(), W - 114, H - 24, '#b9b298', 7);
                fillText(g, String(gn.mag), W - 56, H - 7, gn.mag <= Math.max(1, wp.mag * .25) ? '#ff7d58' : '#f2ecd4', 18, 'right');
                fillText(g, '/ ' + (wp.reserve ? gn.reserve : '--'), W - 8, H - 7, '#a8a490', 8, 'right');
                if (s.reload) { g.fillStyle = '#3a3c34'; g.fillRect(W - 114, H - 19, 44, 3); g.fillStyle = '#d8c89a'; g.fillRect(W - 114, H - 19, 44 * clamp(1 - s.reload / 60, 0, 1), 3); }
                if (wp.overheat) { g.fillStyle = '#2a2a30'; g.fillRect(W - 114, H - 19, 44, 3); g.fillStyle = s.overheat > 0 ? '#ff6a3a' : '#5fd0ff'; g.fillRect(W - 114, H - 19, 44 * clamp((s.heat || 0) / 100, 0, 1), 3); }
                if (gn.mag <= 0 && gn.reserve <= 0) fillText(g, PAD() ? 'NO AMMO  TRIANGLE RELOAD' : 'NO AMMO  X RELOAD', W - 60, H - 39, '#ff7d58', 7, 'center');
            }   /* no button legend on the HUD: the controls and the move book live in the start menu tabs */
            if (s.reload) fillText(g, 'RELOADING', W / 2, H - 42, '#e8d9a8', 8, 'center');
            milHud(g);
            if (s.friends.length) fillText(g, s.friends.map(f => f.name.toUpperCase() + (f.down > 0 ? ':DOWN' : ':' + Math.max(0, Math.round(f.hp)))).join('  '), 4, 32, '#9fe', 7);
            if (s.combo >= 2 && s.comboT > 0) { fillText(g, s.combo + ' HIT COMBO', W - 6, 62, '#ffd24a', 10, 'right'); if (s.lastMove) fillText(g, s.lastMove.toUpperCase(), W - 6, 72, 'rgba(232,214,160,.8)', 7, 'right'); if (s.comboDmg > 0) fillText(g, Math.round(s.comboDmg) + ' DMG', W - 6, 82, 'rgba(255,210,74,.72)', 7, 'right'); }
            if (s.msgT > 0 && s.msg) fillText(g, s.msg, W / 2, 54, '#ffe14a', 9, 'center');
            const boss = s.en.find(e => e.type === 'boss' && e.hp > 0); if (boss) { g.fillStyle = '#300'; g.fillRect(W / 2 - 50, 34, 100, 4); g.fillStyle = '#e04a3a'; g.fillRect(W / 2 - 50, 34, 100 * clamp(boss.hp / (boss.max || 26), 0, 1), 4); }

        };
        /* ---- 3D renderer: the same map, cast and rules, drawn as a textured first-person world ----
         * The browser and PC builds have NR3D; the headless tests keep the old flat draw as a stub-safe fallback. */
        const TEX = {};
        const tex3 = kind => {
            if (TEX[kind]) return TEX[kind];
            const SZ = 32, data = new Uint8Array(SZ * SZ * 4); let seed = kind === 'concrete' ? 17 : kind === 'crate' ? 29 : 41;
            const nr = () => { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; };
            for (let y = 0; y < SZ; y++) for (let x = 0; x < SZ; x++) {
                let r, g, b;
                if (kind === 'concrete') { const by = Math.floor(y / 8), off = by % 2 ? 4 : 0, mortar = y % 8 < 1 || (x + off) % 12 < 1, n = (nr() - .5) * 16; r = (mortar ? 78 : 122) + n; g = (mortar ? 78 : 118) + n; b = (mortar ? 74 : 108) + n; }
                else if (kind === 'crate') { const band = y % 8 < 1 || (y > 5 && y < 9) || (y > 23 && y < 27), grain = x % 8 === 0 ? -20 : (nr() - .5) * 18; r = (band ? 78 : 128) + grain; g = (band ? 58 : 92) + grain; b = (band ? 38 : 52) + grain; }
                else if (kind === 'burnt') { const plank = (x + Math.floor(y / 6) * 5) % 16 < 1, ember = !plank && y > 6 && y < 27 && nr() > .94, n = (nr() - .5) * 14; r = (plank ? 30 : 58) + n; g = (plank ? 25 : 47) + n; b = (plank ? 22 : 39) + n; if (ember) { r = 206 + n; g = 94 + n; b = 32 + n; } }
                else if (kind === 'server') { const led = x % 4 === 1 && y % 5 === 1, vent = y % 5 > 2, n = (nr() - .5) * 8; r = 34 + n; g = 38 + n; b = 44 + n; if (vent) { r += 8; g += 8; b += 10; } if (led) { r = 96; g = 226; b = 148; } }
                else if (kind === 'shop') { const off = Math.floor(y / 5) % 2 ? 3 : 0, mortar = y % 5 < 1 || (x + off) % 11 < 1, band = y > 1 && y < 7, n = (nr() - .5) * 12; r = (mortar ? 68 : band ? 156 : 114) + n; g = (mortar ? 62 : band ? 132 : 100) + n; b = (mortar ? 56 : band ? 108 : 84) + n; }
                else { const row = y % 7, seam = row < 1 || row > 5, n = (nr() - .5) * 18; r = (seam ? 70 : 116) + n; g = (seam ? 64 : 104) + n; b = (seam ? 46 : 70) + n; }
                const i = (y * SZ + x) * 4; data[i] = clamp(r, 0, 255); data[i + 1] = clamp(g, 0, 255); data[i + 2] = clamp(b, 0, 255); data[i + 3] = 255;
            }
            return TEX[kind] = { w: SZ, h: SZ, data };
        };
        /* The landscape is built from the map itself: wall cells merge into rectangles, and A.landmarks decides which
         * of them became the gutted data centre, which the stores the factions walled into forts, and which the houses
         * whose roofs the fire took. A different mission or seed therefore gives a different ruined town, never a
         * hand-placed set. */
        const wallRects = (L, land) => {
            const used = Array.from({ length: N }, () => Array(N).fill(false)), out = [];
            for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) {
                if (!M[y][x] || used[y][x]) continue;
                let w = 1; while (x + w < N && M[y][x + w] && !used[y][x + w]) w++;
                let h = 1; while (y + h < N) { let ok = true; for (let i = 0; i < w; i++) if (!M[y + h][x + i] || used[y + h][x + i]) { ok = false; break; } if (!ok) break; h++; }
                for (let yy = 0; yy < h; yy++) for (let xx = 0; xx < w; xx++) used[y + yy][x + xx] = true;
                out.push({ x: x + w / 2, z: y + h / 2, w, h });
            }
            /* the mission leans on one set piece (a suburb, a data centre, the fort) and the rest still appears */
            const Q = { houses: [L.houses + 3, 0, 1], datacenter: [1, 2, 2], fortress: [2, 0, 3], mixed: [L.houses, L.dataCenters, L.fortresses] }[land] || [L.houses, L.dataCenters, L.fortresses];
            const list = A.landmarks(out, { houses: Q[0], dataCenters: Q[1], fortresses: Q[2] });
            for (const b of list) if (!b.kind) b.kind = b.w * b.h >= 12 ? 'block' : 'low';
            const sky = []; for (let i = 0; i < 18; i++) { const a = i / 18 * Math.PI * 2, rr = N * 1.55 + (i % 3) * 5; sky.push({ x: N / 2 + Math.sin(a) * rr, z: N / 2 + Math.cos(a) * rr, h: 7 + (i * 7 % 13), w: 5 + (i % 4) * 2 }); }
            /* redwoods on the ridge line: tall, thin and dark, the silhouette Northern California actually has */
            const pines = []; for (let i = 0; i < (L.pines | 0); i++) { const a = i / Math.max(1, L.pines | 0) * Math.PI * 2 + (i % 4) * .12, rr = N * (.9 + (i % 5) * .04); pines.push({ x: N / 2 + Math.cos(a) * rr, z: N / 2 + Math.sin(a) * rr, w: 1 + (i % 3) * .34, h: 9 + (i * 7 % 8) }); }
            /* the highway that ran through town, broken into spans */
            const road = []; for (let i = 0; i < 10; i++) if (i % 3 !== 2) { const t = (i + .5) / 10, x = 2 + (N - 4) * t, z = 2 + (N - 4) * (1 - t * .9); if (free(x, z)) road.push({ x, z }); }
            /* fires still burning in the ruins: one per house up to the setting, never inside the insertion area */
            const fires = []; list.filter(b => b.kind === 'house' && b.x > 4 && b.z > 4).slice(0, L.fires | 0).forEach((b, i) => fires.push({ x: b.x + (i % 2 ? .7 : -.7), z: b.z + (i % 2 ? -.6 : .6), t: i }));
            /* battlefield dressing, placed by a stable hash so it never moves between frames or seeds */
            const props = [], hsh = (x, y) => ((x * 7349 + y * 9151 + x * y * 37) >>> 0) % 997;
            for (let y = 3; y < N - 3 && props.length < 9; y++) for (let x = 3; x < N - 3 && props.length < 9; x++) {
                if (M[y][x]) continue; if (x < 6 && y < 6) continue; if (x > N - 5 && y > N - 5) continue;
                const h = hsh(x, y), nx = x + .5, nz = y + .5;
                if (h % 29 === 0) props.push({ x: nx, z: nz, kind: 'sandbag', rot: (h % 7) * .7 });
                else if (h % 31 === 0) props.push({ x: nx, z: nz, kind: 'drum' });
                else if (h % 37 === 0) props.push({ x: nx, z: nz, kind: 'crate' });
                else if (h % 41 === 0) props.push({ x: nx, z: nz, kind: 'rubble' });
                else if (h % 53 === 0) props.push({ x: nx, z: nz, kind: 'antenna' });
            }
            return { N, list, sky, pines, road, fires, props, L, land };
        };
        const C3 = (c, fb) => Array.isArray(c) ? c : (typeof c === 'string' && root.NR3D && root.NR3D.hex ? root.NR3D.hex(c) : (fb || [150, 150, 150]));
        /* ---- one soldier, built like a soldier and not like a stack of crates ----------------------------------
         * Round tapered limbs with elbows and knees, a V-shaped chest under a plate carrier, a shaped head under a helmet
         * with a brim and rails, gloves, boots, knee pads, a pack and a sling. ~7.5 heads tall, ~0.28 as wide as it is high.
         * kind changes the silhouette: grunt / heavy / marksman / guard / boss / zombie. */
        const MILPAL = { gear: [52, 52, 48], gear2: [38, 40, 38], boot: [32, 29, 25], glove: [46, 43, 38], visor: [22, 28, 32], rail: [30, 32, 34], pouch: [64, 60, 48], blood: [122, 26, 24] };
        const drawGunModel = (px, py, pz, ny, id, sc) => {
            const fx = Math.sin(ny), fz = Math.cos(ny), rx = Math.cos(ny), rz = -Math.sin(ny), S = sc || 1;
            const at = (s2, u, f) => [px + rx * s2 * S + fx * f * S, py + u * S, pz + rz * s2 * S + fz * f * S];
            const w = id ? (WMERGED[id] || A.WEAPONS[0]) : null, kind = w ? w.kind : 'unsc';
            const darkG = kind === 'covenant' ? [58, 50, 78] : [40, 42, 44], trim = kind === 'covenant' ? [120, 92, 176] : [30, 31, 33];
            if (!w) return;
            if (w.melee) {
                /* the energy sword: a glowing two-pronged blade */
                R3.limb(at(0, .02, .12), at(0, .07, .62), .022, .012, [90, 210, 235], 4);
                R3.limb(at(-.06, .05, .5), at(-.035, .1, 1.0), .014, .006, [175, 246, 255], 3);
                R3.limb(at(.06, .05, .5), at(.035, .1, 1.0), .014, .006, [175, 246, 255], 3);
                R3.box(at(0, -.02, .02)[0], at(0, -.02, .02)[1], at(0, -.02, .02)[2], .05 * S, .07 * S, .07 * S, [56, 60, 64], ny);
                return;
            }
            if (id === 'rocket') {
                R3.limb(at(0, .03, -.12), at(0, .05, .9), .075, .075, [70, 78, 60], 6);
                R3.limb(at(.05, .12, .12), at(.05, .12, .30), .045, .045, [38, 42, 38], 5);
                R3.limb(at(-.05, .12, .12), at(-.05, .12, .30), .045, .045, [38, 42, 38], 5);
                R3.box(at(0, .1, .95)[0], at(0, .1, .95)[1], at(0, .1, .95)[2], .07 * S, .07 * S, .07 * S, [52, 56, 48], ny);
                return;
            }
            if (id === 'sniper') {
                R3.limb(at(0, .02, -.05), at(0, .035, .78), .028, .022, [46, 52, 48], 5);
                R3.limb(at(0, .08, .12), at(0, .08, .5), .034, .034, [26, 28, 28], 5);
                R3.box(at(0, .13, .18)[0], at(0, .13, .18)[1], at(0, .13, .18)[2], .05 * S, .05 * S, .16 * S, [30, 34, 30], ny);
                R3.box(at(0, -.03, .12)[0], at(0, -.03, .12)[1], at(0, -.03, .12)[2], .045 * S, .1 * S, .06 * S, [34, 36, 34], ny);
                return;
            }
            if (id === 'shotgun') {
                R3.limb(at(0, .02, 0), at(0, .03, .62), .034, .03, [52, 46, 36], 5);
                R3.limb(at(0, -.02, .12), at(0, -.02, .45), .036, .032, [44, 40, 32], 5);
                R3.box(at(0, .01, -.12)[0], at(0, .01, -.12)[1], at(0, .01, -.12)[2], .05 * S, .075 * S, .2 * S, [64, 54, 40], ny);
                return;
            }
            /* rifles, SMGs, pistols and the Covenant guns share a body with their own proportions and colour */
            const len = id === 'pistol' ? .28 : id === 'smg' ? .5 : id === 'br' ? .74 : id === 'needler' ? .46 : id === 'plasma' ? .5 : .66;
            const rad = id === 'pistol' ? .026 : id === 'smg' ? .027 : .03;
            const glow = kind === 'covenant' ? (id === 'needler' ? [198, 120, 255] : [96, 208, 255]) : null;
            R3.limb(at(0, .02, 0), at(0, .03, len), rad, rad * .8, glow || darkG, 6);
            R3.box(at(0, -.055, len * .45)[0], at(0, -.055, len * .45)[1], at(0, -.055, len * .45)[2], rad * 2 * S, .11 * S, .07 * S, trim, ny);   /* magazine */
            R3.box(at(0, -.03, -.06)[0], at(0, -.03, -.06)[1], at(0, -.03, -.06)[2], rad * 2.2 * S, .075 * S, .16 * S, glow || trim, ny);          /* receiver / stock */
            if (id === 'br' || id === 'sniper') R3.box(at(0, .085, len * .35)[0], at(0, .085, len * .35)[1], at(0, .085, len * .35)[2], .045 * S, .05 * S, .16 * S, [22, 24, 24], ny); /* optic */
            if (glow) R3.sphere(at(0, .03, len * .55)[0], at(0, .03, len * .55)[1], at(0, .03, len * .55)[2], .05 * S, glow, 2, 5);
        };
        const drawFigure = (e, L, o) => {
            o = o || {}; const x = e.x, z = e.y, sc = o.scale || 1, dead = !!o.dead, look = L || {};
            const face = o.face == null ? Math.atan2(s.y - z, s.x - x) : o.face, ny = Math.PI / 2 - face;
            const fx = Math.sin(ny), fz = Math.cos(ny), rx = Math.cos(ny), rz = -Math.sin(ny);
            const skin = C3(look.skin, [206, 168, 128]), top = C3(look.top, [104, 112, 88]), pants = C3(look.pants, [58, 62, 70]);
            const hit = o.hit > 0, body = hit ? [238, 232, 216] : top, gear = hit ? body : MILPAL.gear, gear2 = hit ? body : MILPAL.gear2;
            const kind = o.kind || 'grunt', heavy = kind === 'heavy' || kind === 'boss', marksman = kind === 'sniper', guard = kind === 'guard', zom = kind === 'zombie', boss = kind === 'boss';
            const bulk = (heavy ? 1.14 : marksman ? .95 : 1) * (zom ? .92 : 1);
            /* lift is how far off the ground a launched body is; lean pitches the upper body forward or back */
            const lift = o.lift || 0, lean = o.lean || 0;
            const P = (side, y, fwd) => [x + rx * side * sc + fx * (fwd + lean * Math.max(0, y - .82)) * sc, (y + lift) * sc, z + rz * side * sc + fz * (fwd + lean * Math.max(0, y - .82)) * sc];
            const t = s.t || 0, ph = (o.gait != null ? o.gait : t * .2 + (x + z) * 3.1) * AN(), air = lift > .18;
            const moving = o.moving !== false && !o.aim && !dead, amt = moving ? .30 : 0;
            const sw = Math.sin(ph) * amt, sw2 = Math.sin(ph + Math.PI) * amt;
            const crouch = o.crouch ? .3 : 0, bob = moving ? Math.abs(Math.sin(ph)) * .02 : 0;
            const hipY = .92 - crouch + bob, chestY = 1.40 - crouch + bob, shoulderY = 1.47 - crouch + bob, headY = 1.645 - crouch + bob;
            if (dead) {
                R3.shadow(x, .02, z, .62 * sc, .32);
                R3.limb(P(0, .17, -.35), P(0, .19, .55), .17 * sc, .14 * sc, body, 6);
                R3.limb(P(0, .15, .5), P(0, .16, .82), .1 * sc, .09 * sc, skin, 5);
                R3.limb(P(.15, .12, .35), P(.5, .1, .6), .08 * sc, .06 * sc, pants, 5);
                R3.limb(P(-.15, .12, .3), P(-.42, .1, .7), .08 * sc, .06 * sc, pants, 5);
                R3.box(P(-.3, .02, -.1)[0], P(-.3, .02, -.1)[1], P(-.3, .02, -.1)[2], .1 * sc, .1 * sc, .16 * sc, MILPAL.boot, ny);
                if (!zom) R3.sphere(P(0, .22, .62)[0], P(0, .22, .62)[1], P(0, .22, .62)[2], .11 * sc, C3(o.helmet, [58, 62, 52]), 3, 6);
                return;
            }
            /* distance LOD: past 15 m the small gear is dropped and the figure is drawn from a few tapered pieces */
            const far = Math.hypot(x - s.x, z - s.y) > 15;
            if (far) {
                R3.shadow(x, .02, z, .4 * sc * bulk, .3);
                for (const sg of [-1, 1]) R3.limb(P(sg * .11 * bulk, hipY, 0), P(sg * .12 * bulk, .08, 0), .085 * sc * bulk, .06 * sc * bulk, pants, 5);
                R3.limb(P(0, hipY + .04, 0), P(0, chestY, 0), .15 * sc * bulk, .2 * sc * bulk, body, 5);
                R3.sphere(P(0, headY, .005)[0], P(0, headY, .005)[1], P(0, headY, .005)[2], .09 * sc, skin, 3, 5);
                R3.sphere(P(0, headY + .03 * sc, 0)[0], P(0, headY + .03 * sc, 0)[1], P(0, headY + .03 * sc, 0)[2], .1 * sc, C3(o.helmet, [58, 62, 52]), 3, 5, .08 * sc, .1 * sc);
                for (const sg of [-1, 1]) R3.limb(P(sg * .2 * sc * bulk, shoulderY, 0), o.aim ? P(sg * .12 * sc, chestY - .18 * sc, .4 * sc) : P(sg * .24 * sc * bulk, hipY + .02, 0), .06 * sc * bulk, .045 * sc * bulk, body, 4);
                if (o.gun) R3.limb(P(.05 * sc, chestY - .12 * sc, .3 * sc), P(.05 * sc, chestY - .1 * sc, .95 * sc), .03 * sc, .022 * sc, [42, 45, 48], 4);
                return;
            }
            R3.shadow(x, .02, z, .44 * sc * bulk * (1 - Math.min(.55, lift * .45)), .34);
            /* legs: thigh, shin and boot with a knee pad; the walk swings them from the hip, and a launched body tucks */
            for (const sg of [-1, 1]) {
                const swing = air ? 0 : (sg < 0 ? sw : sw2),
                    hip = P(sg * .11 * bulk, hipY, 0),
                    knee = P(sg * .13 * bulk, air ? .64 : .52 - crouch * .55 + bob, air ? .34 : swing * .5),
                    ankle = P(sg * .14 * bulk, air ? .3 : .12, air ? .12 : swing),
                    foot = P(sg * .14 * bulk, air ? .22 : .06, air ? .02 : swing + .08);
                R3.limb(hip, knee, .095 * sc * bulk, .075 * sc * bulk, pants, 6);
                R3.limb(knee, ankle, .072 * sc * bulk, .055 * sc * bulk, pants, 6);
                R3.box(knee[0], knee[1] - .06 * sc, knee[2], .09 * sc, .1 * sc, .07 * sc, gear2, ny);            /* knee pad */
                R3.limb(ankle, foot, .075 * sc * bulk, .055 * sc * bulk, MILPAL.boot, 5);
                R3.box(foot[0] + fx * .05 * sc, foot[1] - .055 * sc, foot[2] + fz * .05 * sc, .085 * sc, .055 * sc, .17 * sc, MILPAL.boot, ny);
            }
            /* hips + belt */
            R3.limb(P(0, hipY + .06, 0), P(0, hipY - .04, 0), .135 * sc * bulk, .14 * sc * bulk, pants, 6);
            R3.box(P(0, hipY - .04, 0)[0], P(0, hipY - .04, 0)[1], P(0, hipY - .04, 0)[2], .29 * sc * bulk, .06 * sc, .2 * sc, gear2, ny);
            /* torso: a tapered chest, wider at the shoulders */
            R3.limb(P(0, hipY + .04, 0), P(0, chestY, 0), .15 * sc * bulk, .205 * sc * bulk, body, 6);
            /* plate carrier, pouches and the sling across it */
            R3.box(P(0, chestY - .3 * sc, .02 * sc)[0], P(0, chestY - .3 * sc, .02 * sc)[1], P(0, chestY - .3 * sc, .02 * sc)[2], .3 * sc * bulk, .26 * sc, .21 * sc, gear, ny);
            for (const sg of [-1, 1]) R3.box(P(sg * .095 * sc, chestY - .28 * sc, .1 * sc)[0], P(sg * .095 * sc, chestY - .28 * sc, .1 * sc)[1], P(sg * .095 * sc, chestY - .28 * sc, .1 * sc)[2], .08 * sc, .1 * sc, .07 * sc, MILPAL.pouch, ny);
            for (const sg of [-1, 1]) R3.box(P(sg * .085 * sc, chestY - .3 * sc, .1 * sc)[0], P(sg * .085 * sc, chestY - .3 * sc, .1 * sc)[1], P(sg * .085 * sc, chestY - .3 * sc, .1 * sc)[2], .05 * sc, .24 * sc, .02 * sc, [58, 50, 36], ny);
            /* shoulders: rounded pauldrons, heavier on a heavy */
            for (const sg of [-1, 1]) R3.sphere(P(sg * .2 * sc * bulk, shoulderY, 0)[0], P(sg * .2 * sc * bulk, shoulderY, 0)[1], P(sg * .2 * sc * bulk, shoulderY, 0)[2], (heavy ? .115 : .085) * sc, heavy ? gear2 : body, 3, 6, (heavy ? .11 : .085) * sc, (heavy ? .115 : .095) * sc);
            /* arms: upper, elbow, forearm, glove. An aiming soldier tucks both elbows in and points the hands forward */
            const aim = !!o.aim, rec = o.recoil || 0;
            for (const sg of [-1, 1]) {
                const shoulder = P(sg * .2 * sc * bulk, shoulderY - .02 * sc, 0);
                const swing2 = aim || air ? 0 : (sg < 0 ? sw2 : sw) * .55;
                /* a launched body flails its arms up and out; a shooting one tucks and kicks back with the recoil */
                const elbow = air ? P(sg * .31 * bulk, chestY - .02, .04) : aim ? P(sg * .21 * bulk, chestY - .26, .08 - rec * .09) : P(sg * .23 * bulk, chestY - .3, swing2 * .3);
                const hand = air ? P(sg * .37 * bulk, chestY + .11, .02) : aim ? P(sg * .12, chestY - .18 + rec * .05, (sg > 0 ? .46 : .34) - rec * .13) : P(sg * .245 * bulk, hipY + .02, swing2);
                R3.limb(shoulder, elbow, .062 * sc * bulk, .052 * sc * bulk, body, 6);
                R3.limb(elbow, hand, .052 * sc * bulk, .042 * sc * bulk, body, 6);
                R3.sphere(hand[0], hand[1], hand[2], .05 * sc, MILPAL.glove, 2, 5);
            }
            /* neck and head: a jaw, cheekbones, a helmet with a brim, rails and a goggle strip */
            R3.limb(P(0, chestY + .03 * sc, 0), P(0, headY - .075 * sc, 0), .04 * sc, .036 * sc, root.NR3D.shade(skin, .8), 5);
            R3.limb(P(0, chestY + .02 * sc, 0), P(0, chestY + .09 * sc, 0), .105 * sc, .075 * sc, body, 5);   /* collar */
            R3.sphere(P(0, headY, .005 * sc)[0], P(0, headY, .005 * sc)[1], P(0, headY, .005 * sc)[2], .084 * sc, skin, 4, 7, .097 * sc, .09 * sc);
            R3.box(P(0, headY - .1 * sc, .025 * sc)[0], P(0, headY - .1 * sc, .025 * sc)[1], P(0, headY - .1 * sc, .025 * sc)[2], .105 * sc, .05 * sc, .095 * sc, root.NR3D.shade(skin, .86), ny);  /* jaw */
            if (!zom) {
                const helm = C3(o.helmet, marksman ? [66, 62, 48] : [58, 62, 52]);
                R3.sphere(P(0, headY + .022 * sc, 0)[0], P(0, headY + .022 * sc, 0)[1], P(0, headY + .022 * sc, 0)[2], .099 * sc, helm, 4, 7, .086 * sc, .103 * sc);
                R3.box(P(0, headY + .042 * sc, .05 * sc)[0], P(0, headY + .042 * sc, .05 * sc)[1], P(0, headY + .042 * sc, .05 * sc)[2], .195 * sc, .028 * sc, .085 * sc, helm, ny);   /* brim */
                R3.box(P(0, headY - .002 * sc, .076 * sc)[0], P(0, headY - .002 * sc, .076 * sc)[1], P(0, headY - .002 * sc, .076 * sc)[2], .145 * sc, .036 * sc, .025 * sc, MILPAL.visor, ny);   /* goggles */
                for (const sg of [-1, 1]) R3.sphere(P(sg * .088 * sc, headY - .012 * sc, 0)[0], P(sg * .088 * sc, headY - .012 * sc, 0)[1], P(sg * .088 * sc, headY - .012 * sc, 0)[2], .026 * sc, helm, 2, 4);   /* ear pads */
                R3.box(P(-.085 * sc, headY + .05 * sc, 0)[0], P(-.085 * sc, headY + .05 * sc, 0)[1], P(-.085 * sc, headY + .05 * sc, 0)[2], .018 * sc, .02 * sc, .13 * sc, MILPAL.rail, ny);
            } else { R3.sphere(P(0, headY + .02 * sc, 0)[0], P(0, headY + .02 * sc, 0)[1], P(0, headY + .02 * sc, 0)[2], .09 * sc, C3(look.hair, [42, 40, 30]), 3, 5, .06 * sc, .09 * sc); }
            /* a marksman wears a hood and ghillie strands; a boss a long coat and a beret; a guard a visor and a shield */
            if (marksman) {
                R3.sphere(P(0, headY + .02 * sc, -.01 * sc)[0], P(0, headY + .02 * sc, -.01 * sc)[1], P(0, headY + .02 * sc, -.01 * sc)[2], .15 * sc, [64, 60, 44], 3, 6, .14 * sc, .17 * sc);
                for (let i = 0; i < 7; i++) { const a2 = i / 7 * Math.PI * 2; R3.limb(P(Math.cos(a2) * .13 * sc, chestY - .1 * sc, Math.sin(a2) * .1 * sc), P(Math.cos(a2) * .2 * sc, hipY + .1 * sc, Math.sin(a2) * .16 * sc), .012 * sc, .008 * sc, [74, 74, 48], 3); }
            }
            if (boss) {
                R3.limb(P(0, chestY - .02 * sc, 0), P(0, hipY - .25 * sc, 0), .19 * sc, .24 * sc, [96, 34, 32], 6);
                R3.box(P(0, headY + .09 * sc, .02 * sc)[0], P(0, headY + .09 * sc, .02 * sc)[1], P(0, headY + .09 * sc, .02 * sc)[2], .19 * sc, .045 * sc, .2 * sc, [120, 24, 22], ny);
            }
            if (guard) {
                R3.box(P(0, chestY - .18 * sc, .12 * sc)[0], P(0, chestY - .18 * sc, .12 * sc)[1], P(0, chestY - .18 * sc, .12 * sc)[2], .26 * sc, .2 * sc, .04 * sc, [46, 52, 58], ny);
            }
            /* pack on the back and the strap over the shoulder */
            R3.box(P(0, chestY - .34 * sc, -.14 * sc)[0], P(0, chestY - .34 * sc, -.14 * sc)[1], P(0, chestY - .34 * sc, -.14 * sc)[2], .26 * sc * bulk, .3 * sc, .16 * sc, gear2, ny);
            /* what is in the hands */
            const gunId = o.gun ? (o.gunId || 'rifle') : null;
            if (gunId) drawGunModel(P(.06 * sc, chestY - .12 * sc, .34 * sc)[0], P(.06 * sc, chestY - .12 * sc, .34 * sc)[1], P(.06 * sc, chestY - .12 * sc, .34 * sc)[2], ny + (aim ? .38 : .2), gunId, sc);
            if (o.baton) { const swg = o.swing || 0, h0 = P(.22 * sc, chestY - .22 * sc, .1 * sc), h1 = P(.26 * sc, chestY - .1 * sc + swg * .38, .5 * sc + swg * .22); R3.limb(h0, h1, .028 * sc, .02 * sc, [28, 28, 30], 4); }
        };
        /* ---- the first-person view model: one silhouette per weapon, so a rifle, a shotgun, a rocket tube, a purple
         * needler, a glowing plasma coil and the sword all read differently at 320x240. Gloved hands hold it. */
        const drawViewModel = g => {
            const w = gun(), id = w.id, cov = w.kind === 'covenant';
            const skin = C3(s.look && s.look.skin, [201, 154, 114]);
            const metal = cov ? '#4e4468' : '#3a3e42', metal2 = cov ? '#6f60a0' : '#24282c', trim = cov ? '#a98cff' : '#5c5d50', glove = '#4a463a';
            /* an angled basis leaning up-left out of the bottom-right corner, the way a held weapon sits on screen */
            /* the barrel runs up and to the left at about 30 degrees, the way a weapon is carried at the ready */
            const ux = -.88, uy = -.48, ln = Math.hypot(ux, uy), ax = ux / ln, ay = uy / ln, bx = -ay, by = ax;
            /* high enough above the ammo block that the weapon reads, the way a first-person gun sits in a modern shooter.
             * Recoil kicks it back toward the eye, a reload dips it out of frame and the idle breathes. */
            const rec = s.recoil || 0, dip = s.reload ? Math.sin((1 - s.reload / 60) * Math.PI) : 0, breathe = Math.sin((s.t || 0) * .055 * AN()) * 1.2;
            const OX = W * .76 + rec * 5 - dip * 5, OY = H * .90 + rec * 12 + dip * 46 + breathe, VS = .90;
            const P = (a, b) => [OX + (ax * a + bx * b) * VS, OY + (ay * a + by * b) * VS];
            const poly = (pts, c) => { g.fillStyle = c; g.beginPath(); const q0 = P(pts[0][0], pts[0][1]); g.moveTo(q0[0], q0[1]); for (let i = 1; i < pts.length; i++) { const q = P(pts[i][0], pts[i][1]); g.lineTo(q[0], q[1]); } g.closePath(); g.fill(); };
            const box = (a0, a1, b0, b1, c) => poly([[a0, b0], [a1, b0], [a1, b1], [a0, b1]], c);
            /* a gloved fist on the grip: dark leather with a knuckle highlight, never a bare skin patch */
            const hand = (a, b) => { box(a - 9, a + 7, b - 14, b + 2, glove); box(a - 6, a + 2, b - 11, b - 4, '#5a5648'); box(a - 8, a + 6, b - 2, b + 2, '#2e2b24'); };
            /* forearms come in from the corners */
            box(-14, 22, 16, 34, glove); box(10, 30, -30, -18, glove);
            let muzzle = 120;
            if (id === 'pistol') {
                /* a chunky magnum: slide, frame, trigger guard and a flared muzzle, with a highlight along the top */
                box(6, 46, 0, 13, metal); box(24, 58, 1, 10, metal2); box(8, 34, 13, 30, '#23262a'); box(30, 38, 3, 11, '#141719');
                box(8, 46, -1, 2, '#7d838a'); box(46, 58, 3, 8, '#0f1113'); box(20, 28, 12, 16, '#15181a');
                hand(18, 20); muzzle = 60;
            } else if (id === 'shotgun') {
                box(48, 118, 2, 10, metal2); box(40, 62, -2, 16, trim); box(8, 34, -8, 14, '#6a4f30'); box(50, 70, 10, 22, '#2a2622');
                hand(56, 20); hand(20, 14); muzzle = 120;
            } else if (id === 'sniper') {
                box(56, 168, 3, 8, '#23282a'); box(20, 60, -2, 12, metal); box(52, 88, -12, 0, '#15181a'); box(10, 30, 12, 24, trim); box(86, 92, -13, -1, '#3a4144');
                hand(62, 16); hand(30, 14); muzzle = 170;
            } else if (id === 'rocket') {
                box(18, 128, -6, 14, '#4c5a40'); box(18, 36, -10, 18, '#3c4834'); box(108, 126, -2, 10, '#6a7a58'); box(6, 22, 12, 24, '#2a3024');
                hand(30, 22); hand(70, 20); muzzle = 130;
            } else if (id === 'needler') {
                box(26, 96, 2, 14, '#5a4472'); poly([[40, 2], [30, -14], [52, 2]], '#c07aff'); poly([[58, 2], [50, -18], [70, 2]], '#d9a0ff'); poly([[74, 2], [72, -12], [88, 2]], '#b06aff');
                box(26, 48, 14, 24, '#42305a'); hand(34, 22); hand(64, 18); muzzle = 98;
            } else if (id === 'plasma') {
                box(26, 98, 0, 16, '#4a5a78'); box(38, 78, 4, 12, s.overheat > 0 ? '#ff7a4a' : '#5fd0ff'); box(84, 100, 2, 12, '#6f88a8');
                hand(34, 24); hand(66, 20); muzzle = 100;
            } else if (id === 'sword') {
                box(2, 22, -8, 14, '#3a4048'); box(18, 34, -4, 6, '#4a525a');
                box(34, 136, -3, 1, '#9ff4ff'); box(34, 136, 5, 9, '#9ff4ff'); box(34, 120, 1, 5, '#e0ffff');
                hand(8, 10); muzzle = 136;
            } else {
                /* MA5B / BR55 / SMG: a chunky bullpup body with a handguard, optic rail, magazine, grip and both gloves */
                box(50, 132, 2, 16, metal2);                 /* handguard and barrel shroud */
                box(76, 96, 5, 14, '#1c1e20');               /* gas block */
                box(10, 56, -4, 18, metal);                  /* receiver */
                box(30, 58, 17, 21, metal2);                 /* top rail */
                box(42, 74, 18, 34, metal2);                 /* magazine */
                box(-2, 20, -10, 13, '#2a2418');             /* stock */
                box(54, 70, -9, -1, id === 'rifle' ? '#7fc8a0' : '#3f4448');   /* ammo counter */
                box(16, 38, 18, 36, trim);                   /* pistol grip */
                if (id === 'br') box(34, 52, 21, 30, '#15181a');               /* optic */
                if (id === 'smg') { box(50, 132, 2, 10, metal2); box(30, 50, 18, 30, metal2); }
                hand(62, 28); hand(26, 26); muzzle = 134;
            }
            /* a reloading gun: the magazine drops out, then a fresh one slides home */
            if (s.reload) { const rp = 1 - s.reload / 60; if (rp < .55) { const y = rp * 120; poly([[30, 58 + y], [46, 58 + y], [44, 76 + y], [32, 76 + y]], '#20242a'); } else { const y = (1 - rp) * 40; poly([[30, -14 + y], [46, -14 + y], [44, 4 + y], [32, 4 + y]], '#20242a'); } }
            /* Halo's ammo counter sits on the rifle itself */
            if (!cov && (id === 'rifle' || id === 'br' || id === 'smg')) { const q = P(60, -5); fillText(g, String(s.guns[s.w] ? s.guns[s.w].mag : 0).padStart(2, '0'), q[0], q[1], '#8ff0c8', 7, 'center'); }
            if (cov && (s.heat || 0) > 45) { const q = P(56, 8); g.fillStyle = 'rgba(120,220,255,' + (.18 + .22 * Math.sin((s.t || 0) * .4)) + ')'; g.beginPath(); g.arc(q[0], q[1], 9, 0, 7); g.fill(); }
            if (s.flash > 0 && !w.melee) { poly([[muzzle - 4, 0], [muzzle + 12, 6], [muzzle - 4, 12]], '#ffe08a'); poly([[muzzle, 3], [muzzle + 8, 6], [muzzle, 9]], '#ff9a3a'); }
        };
        /* ---- Bmac's hands: the first-person unarmed view model -------------------------------------------------
         * Two wrapped fists on tapered sleeves in his own uniform colours, posed per strike, so a jab reads as a jab,
         * a hook swings across the screen, an uppercut rises through the middle and a roundhouse brings a boot up
         * from the floor. Tekken's readability at 320x240, with a guard stance whenever he is not swinging. */
        const drawFists = g => {
            const L = s.look || {}, sleeve = L.top || '#5c6247', sleeve2 = '#474d38',
                glove = '#3b3a32', glove2 = '#55523f', knuck = '#8a7a58', pants = L.pants || '#4a4433';
            const id = s.strike > 0 ? s.strikeId : '', Mv = MOVES[id] || MOVES.jab,
                ph = s.strike > 0 ? clamp(1 - s.strike / Math.max(4, Mv.frames), 0, 1) : 0,
                e = Math.sin(ph * Math.PI), t = s.t || 0;
            const breathe = Math.sin(t * .07 * AN()) * 2;
            const poly = pts => { g.beginPath(); g.moveTo(pts[0][0], pts[0][1]); for (let i = 1; i < pts.length; i++) g.lineTo(pts[i][0], pts[i][1]); g.closePath(); g.fill(); };
            const limb = (x0, y0, x1, y1, w0, w1, c) => {
                const dx = x1 - x0, dy = y1 - y0, d = Math.hypot(dx, dy) || 1, px = -dy / d, py = dx / d;
                g.fillStyle = c; poly([[x0 + px * w0, y0 + py * w0], [x1 + px * w1, y1 + py * w1], [x1 - px * w1, y1 - py * w1], [x0 - px * w0, y0 - py * w0]]);
            };
            /* back of the hand, knuckle wrap, finger seams, thumb and the tape at the wrist */
            const fist = (x, y, sc, rot) => {
                g.save(); g.translate(x, y); g.rotate(rot); g.scale(sc * .84, sc * .84);
                g.fillStyle = glove; poly([[-14, -13], [4, -15], [14, -9], [16, 3], [9, 13], [-8, 14], [-15, 7], [-16, -5]]);
                g.fillStyle = glove2; poly([[-12, -10], [6, -12], [12, -7], [12, 0], [-12, 1]]);
                g.fillStyle = knuck; poly([[-13, 1], [10, 1], [11, 7], [-11, 8]]);
                g.fillStyle = '#2c2b25'; for (let i = 0; i < 3; i++) g.fillRect(-7 + i * 6, -12, 1, 9);
                g.fillStyle = glove; poly([[-15, -3], [-21, 1], [-19, 7], [-13, 5]]);
                g.fillStyle = 'rgba(0,0,0,.2)'; poly([[-14, 8], [9, 8], [10, 13], [-13, 13]]);
                g.fillStyle = knuck; g.fillRect(-12, 13, 22, 3);
                g.restore();
            };
            /* an elbow between the off-screen shoulder and the hand, with a slimmer forearm and a rolled cuff,
             * so the arm reads as an arm instead of a plank across the frame */
            const arm = (sx, hx, hy, sc, rot) => {
                const ex = hx + (sx - hx) * .55, ey = H - 16;
                limb(sx, H + 54, ex, ey, 15, 12, sleeve);
                limb(ex, ey, hx, hy + 16, 16, 8, sleeve2);
                limb(hx + (ex - hx) * .08, hy + 34, hx, hy + 12, 9.5, 8.5, '#5a5236');
                fist(hx, hy, sc, rot);
            };
            let lx = W * .34, ly = H * .8 + breathe, rx = W * .66, ry = H * .8 + breathe, ls = 1, rs = 1, lr = -.16, rr = .16;
            const kicking = id === 'kick' || id === 'sweep' || id === 'launcher' || id === 'knee';
            if (s.block || id === 'parry') { lx = W * .45; ly = H * .64; rx = W * .55; ry = H * .64; lr = .55; rr = -.55; }
            else if (id && !kicking) {
                /* each strike has a target pose for the lead fist; the swing lerps to it and back with e */
                let px = W * .5, py = H * .56, psc = 1.24, prot = -.2, ox = W * .3, oy = H * .8;
                if (id === 'cross') { px = W * .46; py = H * .54; psc = 1.3; prot = .12; }
                else if (id === 'hook') { px = W * .33; py = H * .6; psc = 1.2; prot = -.95; }
                else if (id === 'elbow') { px = W * .47; py = H * .5; psc = 1.45; prot = .4; }
                else if (id === 'upper' || id === 'finisher') { px = W * .52; py = H * .44; psc = 1.26; prot = .28; }
                else if (id === 'throw') { px = W * .58; py = H * .44; psc = 1.1; prot = -.45; }
                else if (id === 'juggle') { px = W * .5; py = H * .4; psc = 1.16; prot = .3; }
                else if (id === 'low') { px = W * .5; py = H * .74; psc = 1.2; prot = .1; }
                rx += (px - rx) * e; ry += (py - ry) * e; rs += (psc - rs) * e; rr += (prot - rr) * e;
                lx += (ox - lx) * e * .6; ly += (oy - ly) * e * .6;
            }
            /* the boot comes up from the bottom of the frame for the leg strikes */
            if (kicking) {
                const sweep = id === 'sweep', by = H * (sweep ? .9 : .82) - e * H * (sweep ? .2 : .38), bx = W * .5 - e * W * .14;
                limb(W * .3, H + 40, bx - 26, by + 8, 30, 20, pants);
                g.fillStyle = pants; poly([[bx - 40, by - 6], [bx + 4, by - 22], [bx + 30, by + 6], [bx - 10, by + 24]]);
                g.fillStyle = '#221f1a'; poly([[bx - 8, by - 24], [bx + 38, by - 30], [bx + 46, by - 6], [bx + 2, by + 2]]);
                g.fillStyle = '#3a382e'; poly([[bx + 2, by - 28], [bx + 16, by - 29], [bx + 18, by - 20], [bx + 3, by - 19]]);
                g.fillStyle = '#151310'; g.fillRect(bx + 30, by - 8, 14, 3);
            }
            arm(W * .2, lx, ly, ls, lr);
            arm(W * .8, rx, ry, rs, rr);
            /* the swing arc and a tight impact star sell the blow */
            if (id && e > .25 && !kicking) { g.strokeStyle = 'rgba(242,238,214,' + (.22 * e) + ')'; g.lineWidth = 2; g.beginPath(); g.arc(rx, ry, 24 + e * 12, -1.2 + rr, .35 + rr); g.stroke(); }
            if (s.hitMarker > 0 && id) {
                const bx2 = kicking ? W * .52 : rx, by2 = kicking ? H * .5 : ry - 4;
                g.strokeStyle = 'rgba(255,232,190,' + Math.min(1, s.hitMarker / 6) + ')'; g.lineWidth = 1.5; g.beginPath();
                for (let i = 0; i < 5; i++) { const a = i / 5 * Math.PI * 2 + .4, r0 = 6, r1 = 12 + (i % 2) * 5; g.moveTo(bx2 + Math.cos(a) * r0, by2 + Math.sin(a) * r0); g.lineTo(bx2 + Math.cos(a) * r1, by2 + Math.sin(a) * r1); }
                g.stroke();
            }
        };
        const tags = [];
        const addTag = (x, y, z, text, color, bar) => { const q = R3.project(x, y, z); if (q && q[2] < 36) tags.push({ x: q[0], y: q[1], text, color, bar }); };
        const draw3D = g => {
            const N3 = root.NR3D; if (!N3 || !N3.create || !g || !g.putImageData) return false;
            const L = s.land || A.LANDSCAPE, land = (MIS[mi] || {}).land || 'mixed';
            if (!W3 || W3.N !== N || W3.land !== land || W3.L !== L) W3 = wallRects(L, land);
            if (!R3) { R3 = N3.create(W, H); R3.fx = true; R3.sun = true; }
            tags.length = 0;
            const shake = s.shake > 0 ? Math.sin((s.t || 0) * 2.6) * s.shake * .004 : 0, eye = 1.62 + s.height * .7 + (s.crouch ? -.34 : 0);
            const yaw = Math.PI / 2 - s.a, fx = Math.sin(yaw), fz = Math.cos(yaw), rx = Math.cos(yaw), rz = -Math.sin(yaw);
            /* the execution camera: a side angle on the pair, drifting in, the way a fighting game cuts to the finish */
            let camx = s.x + shake, camy = eye + Math.abs(shake) * .3, camz = s.y, yawC = yaw, pitchC = 0;
            /* the establishing shot: before the mission card appears, a slow crane pass over the valley, the way a
             * console game opens a level. It runs while the briefing clock counts down its first second and a half. */
            const cine = s.brief > 60 && !s.menu;
            if (cine) {
                const a0 = s.t * .012, ccx = N / 2, ccz = N / 2, rr = N * .62;
                camx = ccx + Math.cos(a0) * rr; camz = ccz + Math.sin(a0) * rr; camy = 8 + Math.sin(a0 * 1.7) * 1.6;
                yawC = Math.atan2(ccx - camx, ccz - camz); pitchC = -.16;
            } else if (s.exec) {
                const X = s.exec, t = clamp(X.t / X.dur, 0, 1), e = X.e, mx = (s.x + e.x) / 2, mz = (s.y + e.y) / 2,
                    aT = Math.atan2(e.y - s.y, e.x - s.x), side = Math.cos(aT) >= 0 ? 1 : -1, arc = Math.sin(t * Math.PI);
                /* the lens differs by setup: tight and level for the wall, high and steep over a man on the floor, low
                 * and rising for the catch, and the drifting side angle for the silent drop */
                let off = 3.2 - arc * 1.05, camY = 1.45 + arc * .35, pitch = -.05;
                if (X.kind === 'wall') { off = 2.6 - arc * .45; camY = 1.25 + arc * .12; pitch = -.02; }
                else if (X.kind === 'ground') { off = 2.5 - arc * .35; camY = 2.4 + arc * .15; pitch = -.42; }
                else if (X.kind === 'air') { off = 3.6 - arc * 1.2; camY = 1.0 + arc * .95; pitch = .10; }
                camx = mx - Math.sin(aT) * off * side; camz = mz + Math.cos(aT) * off * side;
                camy = camY;
                yawC = Math.atan2(mx - camx, mz - camz); pitchC = pitch;
            }
            /* post-apocalyptic NorCal: dry gold hills under a smoke haze, redwoods on the ridge, no clean air */
            R3.begin({ x: camx, y: camy, z: camz, yaw: yawC, pitch: pitchC, fov: s.scope ? Math.max(.5, 1.14 / s.scope) : 1.14 }, { top: L.skyTop, bottom: L.skyBottom, fog: L.fog, fogNear: s.exec ? 6 : 9, fogFar: 32, ambient: .6 });
            for (const m of W3.sky) R3.prism(m.x, -2, m.z, m.w, m.h, 4, [96, 86, 72], .3);
            /* the redwood belt: two tiers so the trees read as spires and not as a wall */
            for (const p of (W3.pines || [])) { R3.prism(p.x, 0, p.z, p.w, p.h, 4, [38, 54, 38], .72); R3.prism(p.x, p.h * .42, p.z, p.w * .7, p.h * .7, 4, [46, 66, 44], .84); }
            /* smoke columns off the burning suburbs, plus one over the gutted data centre */
            for (let i = 0; i < (L.smoke | 0) + 1; i++) { const a = 1.1 + i * 1.9, rr = N * 1.15, sx2 = N / 2 + Math.cos(a) * rr, sz2 = N / 2 + Math.sin(a) * rr; for (let k = 0; k < 4; k++) R3.prism(sx2 + k * .7, 2 + k * 2.4, sz2, 1.8 - k * .34, 2.4, 6, [70 + k * 8, 66 + k * 8, 62 + k * 7]); }
            { const ha = (s.t || 0) * .004, hx2 = N / 2 + Math.cos(ha) * (N * .5), hz2 = N / 2 + Math.sin(ha) * (N * .5), hy = 7.4, yawH = ha + Math.PI / 2;
                R3.box(hx2, hy, hz2, 1.4, .7, .8, [58, 62, 54], yawH);
                R3.box(hx2 - Math.cos(yawH) * 1.35, hy + .28, hz2 + Math.sin(yawH) * 1.35, .7, .18, .18, [48, 52, 46], yawH);
                R3.limb([hx2 - 1.6, hy + 1.05, hz2], [hx2 + 1.6, hy + 1.05, hz2], .035, .035, [40, 40, 40], 3, false);
                R3.limb([hx2, hy + 1.05, hz2 - 1.5], [hx2, hy + 1.05, hz2 + 1.5], .03, .03, [62, 62, 58], 3, false); }
            R3.floor(0, 0, N, N, 0, L.ground, L.ground2, 2);
            /* the highway: broken spans of cracked asphalt running through the valley */
            for (const q of (W3.road || [])) R3.quad([q.x - 1.15, .012, q.z - 1.15], [q.x + 1.15, .012, q.z - 1.15], [q.x + 1.15, .012, q.z + 1.15], [q.x - 1.15, .012, q.z + 1.15], L.road);
            for (let i = 0; i < 14; i++) { const t = i / 14, x = 1.5 + (N - 4) * t, z = 1.5 + (N - 4) * t; R3.quad([x - .55, .012, z - .55], [x + .55, .012, z - .55], [x + .55, .012, z + .55], [x - .55, .012, z + .55], [104, 92, 72]); }
            /* craters and scorch marks so the ground is fought over, not a clean grid */
            for (let i = 0; i < 6; i++) { const cx = 2.5 + (i * 5) % (N - 4), cz = 2.5 + (i * 7) % (N - 4); if (free(cx, cz)) { R3.shadow(cx, .015, cz, .34 + (i % 3) * .14, .18); R3.shadow(cx, .014, cz, .2 + (i % 2) * .1, .16); } }
            for (const b of W3.list) {
                if (b.kind === 'house') {
                    /* a house the fire took: charred walls at uneven height, the roof gone, beams down in the ash */
                    const h = 1.45 + ((b.w * 7 + b.h * 11) % 5) * .13;
                    R3.texBox(b.x, 0, b.z, b.w, h, b.h, tex3('burnt'), { uMetres: 1.2, vMetres: 1.2, top: [28, 24, 22] });
                    R3.box(b.x + b.w * .18, h + .06, b.z, b.w * .52, .1, .12, [22, 19, 17]);              /* beam across the top */
                    R3.box(b.x - b.w * .24, .06, b.z + b.h * .2, b.w * .44, .1, .16, [26, 22, 19], .6); /* beam in the ash */
                    for (let i = -1; i <= 1; i++) R3.shadow(b.x + i * .62, .016, b.z + .55, .34, .2);   /* soot and fallen roof */
                } else if (b.kind === 'datacenter') {
                    /* the gutted data centre: dark rack walls, cooling units on the roof, one corner collapsed */
                    R3.texBox(b.x, 0, b.z, b.w, 3.3, b.h, tex3('server'), { uMetres: 1.1, vMetres: 1.1, top: [42, 46, 52] });
                    R3.box(b.x, 3.32, b.z, b.w + .05, .1, b.h + .05, [56, 60, 66]);
                    for (const sx of [-1, 1]) R3.box(b.x + sx * b.w * .28, 3.68, b.z + b.h * .22, .9, .66, .9, [86, 90, 94]);   /* cooling units */
                    R3.box(b.x, 3.44, b.z - b.h * .3, b.w * .88, .08, .16, [64, 70, 78]);                                    /* cable tray */
                    R3.box(b.x + b.w * .32, 0, b.z + b.h * .3, b.w * .3, 1.15, b.h * .3, [44, 42, 40]);                       /* collapsed corner */
                    R3.box(b.x - b.w * .34, 0, b.z - b.h * .36, .7, 1.7, .5, [58, 62, 68], .3);                               /* a rack dragged outside */
                } else if (b.kind === 'fortress') {
                    /* a store walled into a fort: painted brick, a watchtower, sandbags and the faction's flag */
                    const F = b.faction === 'A' ? L.factionA : L.factionB, fc = C3(F.color, [150, 110, 90]);
                    R3.texBox(b.x, 0, b.z, b.w, 2.6, b.h, tex3('shop'), { uMetres: 1.2, vMetres: 1.2, top: [96, 84, 70] });
                    R3.box(b.x, 2.6, b.z, b.w + .06, .12, b.h + .06, [70, 60, 48]);
                    const tx = b.x + b.w * .34, tz = b.z - b.h * .34;
                    R3.box(tx, 1.6, tz, .8, 3.2, .8, [74, 68, 58]);                                                            /* watchtower */
                    R3.box(tx, 3.3, tz, 1.05, .12, 1.05, [56, 50, 44]);
                    R3.limb([tx, 3.34, tz], [tx, 4.9, tz], .04, .04, [112, 106, 96], 3, false);                                 /* flag pole */
                    R3.quad([tx, 4.86, tz], [tx + .95, 4.6, tz], [tx + .95, 4.12, tz], [tx, 4.4, tz], fc);                     /* the flag */
                    for (let i = -1; i <= 1; i++) R3.box(b.x + i * .56, .13, b.z + b.h * .5 + .26, .62, .28, .38, i % 2 ? [104, 96, 74] : [92, 86, 66], i * .4);
                    R3.box(b.x - b.w * .3, .3, b.z + b.h * .52, .9, .6, .3, fc);                                               /* painted barricade */
                } else {
                    const h = b.kind === 'block' ? 2.55 : 1.4, top = b.kind === 'block' ? [125, 122, 112] : [112, 102, 72];
                    R3.texBox(b.x, 0, b.z, b.w, h, b.h, tex3(b.kind === 'block' ? 'concrete' : 'sand'), { uMetres: 1.3, vMetres: 1.3, top });
                    if (b.kind === 'block') R3.box(b.x, h - .08, b.z, b.w + .04, .08, b.h + .04, [88, 88, 84]);
                }
            }
            /* fires still burning in the ruins: a flicker, a core and a low glow on the ground */
            for (const f of (W3.fires || [])) { const fl = .8 + Math.sin((s.t || 0) * .2 + f.t) * .2; R3.sphere(f.x, .34 + fl * .22, f.z, .3 + fl * .1, [230, 112, 36], 3, 6); R3.sphere(f.x, .72 + fl * .3, f.z, .17, [255, 196, 92], 2, 5); R3.shadow(f.x, .015, f.z, .5, .3); }
            /* sandbag nests, fuel drums, ammo crates, rubble and a blinking antenna */
            for (const p of (W3.props || [])) {
                if (p.kind === 'sandbag') { const c = Math.cos(p.rot), s2 = Math.sin(p.rot); for (let i = -1; i <= 1; i++) R3.box(p.x + i * .4 * c, .02, p.z + i * .4 * s2, .62, .26, .36, i % 2 ? [110, 102, 76] : [96, 90, 66], p.rot); R3.box(p.x, .26, p.z, .92, .24, .32, [114, 106, 80], p.rot); }
                else if (p.kind === 'drum') { R3.prism(p.x, 0, p.z, .27, .84, 8, [88, 68, 40]); R3.prism(p.x, .78, p.z, .28, .06, 8, [120, 96, 56]); R3.box(p.x, .3, p.z, .57, .05, .57, [62, 50, 30]); }
                else if (p.kind === 'crate') { R3.texBox(p.x, 0, p.z, .82, .7, .82, tex3('crate'), { uMetres: 1, vMetres: 1, top: [120, 96, 60] }); }
                else if (p.kind === 'rubble') { for (let i = 0; i < 3; i++) R3.box(p.x + (i - 1) * .24, 0, p.z + (i % 2) * .2, .3 + i * .06, .12 + i * .05, .26, [112, 108, 96], i * .5); }
                else if (p.kind === 'antenna') { R3.box(p.x, 0, p.z, .34, .1, .34, [70, 72, 68]); R3.prism(p.x, .1, p.z, .045, 3.1, 4, [92, 94, 88]); if ((s.t || 0) % 54 < 27) R3.sphere(p.x, 3.25, p.z, .09, [255, 90, 70], 2, 4); }
            }
            for (const [x, z] of [[N - 3.5, 3.5], [3.5, N - 3.5], [N - 5.5, N - 4.5]]) if (free(x, z)) { R3.box(x, .3, z, .58, .6, .58, [126, 92, 54], .3); R3.box(x, .56, z, .64, .08, .64, [78, 58, 38], .3); }
            { const ex = s.exit.x, ez = s.exit.y; R3.quad([ex - 1.3, .02, ez - 1.3], [ex + 1.3, .02, ez - 1.3], [ex + 1.3, .02, ez + 1.3], [ex - 1.3, .02, ez + 1.3], [74, 150, 98]); R3.box(ex, .08, ez, 1.8, .08, 1.8, [64, 130, 84]); R3.box(ex + 1.05, 0, ez + 1.05, .12, 1.8, .12, [52, 92, 64]); R3.sphere(ex + 1.05, 1.9, ez + 1.05, .18, [90, 240, 135], 2, 5); }
            if (s.item && !s.hasIntel) { const ix = s.item.x, iz = s.item.y; R3.box(ix, .08, iz, .36, .24, .48, [210, 168, 54], .4); R3.box(ix, .3, iz, .1, .06, .06, [70, 55, 30]); }
            for (const pk of s.pickups) { R3.box(pk.x, .06, pk.y, .48, .18, .28, [38, 38, 42]); R3.limb([pk.x - .16 * .7, .21, pk.y], [pk.x + .2 * .7, .17, pk.y - .02], .035, .028, [180, 150, 80], 4); }
            if (s.nade) R3.sphere(s.nade.x, .14, s.nade.y, .1, [70, 100, 62], 2, 5);
            for (const e of s.en) {
                const zom = e.type === 'zombie', guard = e.type === 'guard', boss = e.type === 'boss';
                /* modern-warfare uniforms: olive-drab and coyote kit, never jeans blue */
                const L = e.look || (zom ? { top: '#6a8a4a', skin: '#8aaa6a', hair: '#3a4a2a', pants: '#3a4a2a' } : guard ? { top: '#4b5340', skin: '#d8b28a', hair: '#2d2924', pants: '#3a3d30' } : boss ? { top: '#5e3430', skin: '#c99a72', hair: '#2a2020', pants: '#3c3428' } : { top: '#5c6247', skin: '#d8b28a', hair: '#2c2a22', pants: '#4a4433' });
                const amax = e.airMax || 46, lift = (e.air || 0) > 0 ? Math.sin(Math.PI * clamp(1 - e.air / amax, 0, 1)) * .92 : 0;
                drawFigure(e, L, { scale: boss ? 1.2 : zom ? .96 : 1, dead: e.hp <= 0, hit: e.hit, aim: !zom && !(e.flinch > 0) && !e.air, gun: !guard && !zom, gunId: e.gunId || (e.type === 'boss' ? 'shotgun' : 'rifle'), baton: guard, boss, kind: boss ? 'boss' : zom ? 'zombie' : guard ? 'guard' : (e.style || 'grunt'), crouch: !!e.crouch, moving: !e.aiming, lift, gait: e.gait || 0, recoil: e.recoil > 0 ? e.recoil / 7 : 0, swing: e.swing > 0 ? Math.sin((1 - e.swing / 12) * Math.PI) : 0, lean: (e.flinch > 0 ? -.5 * Math.sin(e.flinch / 7 * Math.PI) : 0) + (e.stun > 0 ? .12 : 0) + (e.air > 0 ? .1 : 0), helmet: guard ? [54, 62, 70] : boss ? [70, 30, 30] : e.style === 'marksman' ? [62, 60, 44] : e.style === 'heavy' ? [52, 56, 50] : [60, 68, 58], face: Math.atan2(s.y - e.y, s.x - e.x) });
                if (e.name && e.hp > 0) addTag(e.x, 2.05 * (boss ? 1.18 : 1), e.y, e.name.toUpperCase(), boss ? '#ff8b8b' : '#ffd36a');
            }
            for (const f of s.friends) { const down = f.down > 0; drawFigure(f, f.look, { scale: f.dog ? .62 : 1, dead: down, hit: f.hit, aim: !f.dog, gun: !down && !f.dog, gunId: 'rifle', kind: f.dog ? 'grunt' : 'grunt', face: Math.atan2(s.y - f.y, s.x - f.x) }); if (!down) addTag(f.x, f.dog ? 1.35 : 2.06, f.y, f.name.toUpperCase(), '#9fe', f.hp / f.max); }
            for (const t of (s.tracers || [])) R3.limb([t.x0, t.y0, t.z0], [t.x1, t.y1, t.z1], .012, .012, [255, 226, 140], 3, false);
            /* flying shots and the little particles of a firefight */
            for (const b of (s.bolts || [])) { R3.sphere(b.x, .95, b.y, .07, C3(b.color, [255, 190, 110]), 2, 5); R3.limb([b.x - b.vx * .06, .95, b.y - b.vy * .06], [b.x, .95, b.y], .03, .015, C3(b.color, [255, 190, 110]), 3); }
            for (const p of (s.fx || [])) R3.sphere(p.x, Math.max(.05, p.z), p.y, p.t > 14 ? .035 : .05, C3(p.c, [210, 190, 160]), 2, 4);
            /* the muzzle flash lights the ground for a frame or two */
            if (s.flash > 2 && armed()) R3.quad([s.x + fx * .8 - .7, .02, s.y + fz * .8 - .7], [s.x + fx * .8 + .7, .02, s.y + fz * .8 - .7], [s.x + fx * .8 + .7, .02, s.y + fz * .8 + .7], [s.x + fx * .8 - .7, .02, s.y + fz * .8 + .7], [126, 112, 78]);
            R3.end(g);
            /* the execution is the shot the game is meant to be remembered by: letterbox, grain and a caption */
            if (s.exec) {
                const t = clamp(s.exec.t / s.exec.dur, 0, 1), bar = Math.round(H * .13 * Math.min(1, t * 4));
                g.fillStyle = '#000'; g.fillRect(0, 0, W, bar); g.fillRect(0, H - bar, W, bar);
                g.globalAlpha = .12; g.fillStyle = '#e8dcc0';
                for (let i = 0; i < 46; i++) g.fillRect((i * 73 + (s.t * 17 | 0)) % W, (i * 151 + (s.t * 29 | 0)) % H, 1, 1);
                g.globalAlpha = 1;
                fillText(g, s.exec.name, W / 2, bar + 15, '#ffe38a', 11, 'center');
                fillText(g, 'EXECUTION', W / 2, H - bar + 4, 'rgba(190,196,206,.7)', 6, 'center');
            } else if (cine) {
                const bar = Math.round(H * .1);
                g.fillStyle = '#000'; g.fillRect(0, 0, W, bar); g.fillRect(0, H - bar, W, bar);
                g.globalAlpha = .5; g.fillStyle = '#d8ccb4';
                for (let i = 0; i < 34; i++) { const sp = .5 + (i % 4) * .35, x2 = (i * 97 + s.t * sp * 2.4) % W, y2 = (i * 61 + s.t * (.9 + (i % 5) * .4)) % H; g.fillRect(x2 | 0, y2 | 0, i % 11 === 0 ? 2 : 1, i % 11 === 0 ? 2 : 1); }
                g.globalAlpha = 1;
                fillText(g, (MIS[mi].name || '').toUpperCase(), W / 2, H - bar - 16, '#ffe38a', 14, 'center');
                fillText(g, (L.region || '').toUpperCase(), W / 2, H - bar - 4, 'rgba(214,204,170,.75)', 7, 'center');
            } else if (C.ash !== 0) {
                /* ash falling through the smoke haze: screen-space flakes, cheap and always moving */
                g.globalAlpha = .5; g.fillStyle = '#d8ccb4';
                for (let i = 0; i < 34; i++) { const sp = .5 + (i % 4) * .35, x2 = (i * 97 + s.t * sp * 2.4) % W, y2 = (i * 61 + s.t * (.9 + (i % 5) * .4)) % H; g.fillRect(x2 | 0, y2 | 0, i % 11 === 0 ? 2 : 1, i % 11 === 0 ? 2 : 1); }
                g.globalAlpha = 1;
            }
            /* first-person weapon, or Bmac's own hands when he is fighting unarmed */
            if (!s.exec) { if (armed()) drawViewModel(g); else drawFists(g); }
            /* damage numbers rise off the body they hit */
            for (const f of s.float) { const q = R3.project(f.x, f.z, f.y); if (q && q[2] < 26) { g.globalAlpha = clamp(f.t / 16, 0, 1); fillText(g, String(f.v), q[0], q[1], f.c || '#ffd9a0', 7, 'center'); g.globalAlpha = 1; } }
            for (const t of tags) { fillText(g, t.text, t.x, t.y, t.color, 7, 'center'); if (t.bar != null) { g.fillStyle = '#263'; g.fillRect(t.x - 12, t.y + 3, 24, 3); g.fillStyle = '#5e8'; g.fillRect(t.x - 12, t.y + 3, 24 * clamp(t.bar, 0, 1), 3); } }
            if (!s.exec && !cine) codHud(g);
            if ((s.brief > 0 && !cine) || s.menu) menuScreen(g);
            end(g, s);
            return true;
        };
                return { get s() { return s; }, C, M, A_missions: MIS, wall: wallAt, step(k) {
            if (s.status !== 'play') return;
            /* the career mission select: choose with up/down, fire on an unlocked mission to drop into it */
            if (s.pick && s.pick.open) {
                s.t = (s.t || 0) + 1;
                const up = !!(k.ArrowUp || k.w), dn = !!(k.ArrowDown || k.s);
                if (up && !s.pick.pu) s.pick.i = Math.max(0, s.pick.i - 1);
                if (dn && !s.pick.pu) s.pick.i = Math.min(MIS.length - 1, s.pick.i + 1);
                s.pick.pu = up || dn;
                if (s.pick.no > 0) s.pick.no--;
                if (k.z || k.Enter || k.start) {
                    const i = s.pick.i, car = s.career;
                    if (A.careerUnlocked(car, i)) { mi = i; build(1); s.career = car; s.pick = { open: 0, i: i }; }
                    else s.pick.no = 80;
                }
                return;
            }
            s.t = (s.t || 0) + 1;
            /* the execution freezes the world: no AI, no input, just the camera and the blow */
            if (s.exec) {
                const X = s.exec;
                /* slow motion: time holds on the impact frame while the sparks crawl, then the beat releases */
                if (X.hold > 0) {
                    X.hold--;
                    if (X.hold % 3 === 0) { for (const p of s.fx) { p.x += p.vx * .3; p.y += p.vy * .3; p.z += p.vz * .3; p.vz -= .0036; p.t--; } s.fx = s.fx.filter(p => p.t > 0); }
                    return;
                }
                X.t++;
                if (!X.hit && X.t >= X.dur * .45) {
                    X.hit = 1; const e = X.e; e.hp = 0; e.hit = 10; e.flinch = 12; e.stun = 60; s.kills++;
                    if (X.kind === 'air') { e.air = 0; e.crouch = 0; }   /* driven out of the air and into the floor */
                    s.score += X.score;
                    X.hold = Math.max(0, (C.execSlow == null ? 16 : +C.execSlow | 0));
                    X.sound = execImpact(X.kind);
                    s.feed.push({ text: X.name, t: 300 }); if (s.feed.length > 4) s.feed.shift();
                    const ec = X.kind === 'wall' ? '#c8b48a' : X.kind === 'ground' ? '#b8a882' : X.kind === 'air' ? '#ffd88a' : '#c8402e';
                    const ez = X.kind === 'ground' ? .3 : X.kind === 'air' ? .25 : .7;
                    for (let i = 0; i < 14; i++) s.fx.push({ x: e.x, y: e.y, z: ez + r() * .9, vx: (r() - .5) * .07, vy: (r() - .5) * .07, vz: .03 + r() * .05, t: 16 + (r() * 10 | 0), c: i % 3 ? ec : '#ffd88a' });
                    s.shake = X.kind === 'air' ? 14 : 11; s.hitMarker = 10;
                }
                if (X.t >= X.dur) s.exec = null;
                return;
            }
            /* a pad fills the same keys a keyboard does, so the console layout works in every build */
            if (typeof navigator !== 'undefined' && navigator.getGamepads) A.pollPad(k);
            /* the start menu: the mission card before the fight (tabs readable, fire starts it) and Enter/Options during it */
            const menuKey = !!(k.Enter || k.Escape || k.start);
            if (s.brief > 0) {
                s.brief--;
                if (k.ArrowLeft && !s.lastTabL) s.tab = (s.tab + menuTabs.length - 1) % menuTabs.length;
                if (k.ArrowRight && !s.lastTabR) s.tab = (s.tab + 1) % menuTabs.length;
                s.lastTabL = !!k.ArrowLeft; s.lastTabR = !!k.ArrowRight;
                if (!k.z && !k.start) return;
                s.brief = 0; s.lastMenu = menuKey;
            }
            if (menuKey && !s.lastMenu) s.menu = s.menu ? 0 : 1;
            s.lastMenu = menuKey;
            if (s.menu) {
                if (k.ArrowLeft && !s.lastTabL) s.tab = (s.tab + menuTabs.length - 1) % menuTabs.length;
                if (k.ArrowRight && !s.lastTabR) s.tab = (s.tab + 1) % menuTabs.length;
                s.lastTabL = !!k.ArrowLeft; s.lastTabR = !!k.ArrowRight;
                /* the career tab: up/down picks an unlocked mission, fire starts it from the top */
                if (s.tab === menuTabs.length - 1 && CAREER) {
                    if (k.ArrowUp && !s.cUp) s.cTab = Math.max(0, (s.cTab || 0) - 1);
                    if (k.ArrowDown && !s.cUp) s.cTab = Math.min(MIS.length - 1, (s.cTab || 0) + 1);
                    s.cUp = !!(k.ArrowUp || k.ArrowDown);
                    if (k.z && !s.cZ) {
                        const i = s.cTab || 0;
                        if (A.careerUnlocked(CAREER, i)) { mi = i; build(1); s.menu = 0; s.pick = null; say('MISSION ' + (i + 1) + ': ' + MIS[i].name.toUpperCase(), 140); }
                        else say('CLEAR MISSION ' + i + ' FIRST', 100);
                    }
                    s.cZ = !!k.z;
                }
                return;
            }
            /* impact stop: freeze the world for a few frames on a connecting blow, inputs and all */
            if (s.hitStop > 0) { s.hitStop--; s.flash--; if (s.shake > 0) s.shake--; if (s.hurt > 0) s.hurt--; if (s.hitMarker > 0) s.hitMarker--; s.recoil = Math.max(0, s.recoil - .12); for (const p of s.fx) p.t--; s.fx = s.fx.filter(p => p.t > 0); if (k.r && !s.lastR) useStreak(); s.lastR = !!k.r; return; }
            s.cool--; s.flash--; if (s.hurt > 0) s.hurt--;
            if (s.msgT > 0) s.msgT--; if (s.shake > 0) s.shake--; if (s.butt > 0) s.butt--; if (s.strike > 0) s.strike--;
            if (s.comboT > 0) s.comboT--; else { s.combo = 0; s.chain = 0; s.comboDmg = 0; }
            if (s.hitMarker > 0) s.hitMarker--;
            if (s.shieldHit > 0) s.shieldHit--;
            if (s.landKick > 0) s.landKick--;
            if (s.recoil > 0) s.recoil = Math.max(0, s.recoil - .075);
            if (s.float.length) { for (const f of s.float) { f.t--; f.z += .014; } s.float = s.float.filter(f => f.t > 0); }
            if (s.feed.length) s.feed = s.feed.filter(f => --f.t > 0);
            /* a burst rifle keeps firing after the trigger press, one round at a time */
            if (s.burstLeft > 0 && !s.reload && s.status === 'play') { if (--s.burstGap <= 0) { s.burstGap = 3; s.burstLeft--; fireOne(gun()); } }
            /* the plasma coil cools down, and a lockout clears once it has had time to vent */
            if (s.overheat > 0) s.overheat--; else if (s.heat > 0) s.heat = Math.max(0, s.heat - .25);
            /* flying shots: rockets, needles and plasma bolts, with homing, splash and the needler's supercombine */
            for (const b of s.bolts) {
                b.life--;
                if (b.homing) { const near2 = s.en.filter(e => e.hp > 0 && dist(e.x, e.y, b.x, b.y) < 11).sort((q, w2) => dist(q.x, q.y, b.x, b.y) - dist(w2.x, w2.y, b.x, b.y))[0];
                    if (near2) { const ax2 = Math.atan2(near2.y - b.y, near2.x - b.x), sp = Math.hypot(b.vx, b.vy), ca = Math.atan2(b.vy, b.vx), da2 = ((ax2 - ca + Math.PI * 3) % (Math.PI * 2)) - Math.PI; const na = ca + clamp(da2, -b.homing, b.homing); b.vx = Math.cos(na) * sp; b.vy = Math.sin(na) * sp; } }
                /* swept along the flight path: a fast rocket cannot tunnel through a body between two frames */
                const ox = b.x, oy = b.y; b.x += b.vx; b.y += b.vy;
                const n = Math.max(1, Math.ceil(Math.hypot(b.x - ox, b.y - oy) / .14)); let hit = null, hx = b.x, hy = b.y, walled = false;
                for (let k2 = 1; k2 <= n && !hit; k2++) { const px = ox + (b.x - ox) * k2 / n, py = oy + (b.y - oy) * k2 / n; if (wallAt(px, py)) { walled = true; hx = px; hy = py; break; } const q = s.en.filter(e => e.hp > 0 && dist(e.x, e.y, px, py) < .5)[0]; if (q) { hit = q; hx = px; hy = py; } }
                if (walled) { if (b.splash) blast(hx, hy, b.splash, b.dmg * .8, b.splashColor); b.life = 0; continue; }
                if (!hit) continue;
                if (b.needle) hit.needles = (hit.needles || 0) + 1;
                damageEnemy(hit, b.dmg);
                if (b.splash) blast(hx, hy, b.splash, b.dmg * .9, b.splashColor);
                if (b.needle && b.supercombine && (hit.needles || 0) >= b.supercombine) { hit.needles = 0; say('SUPERCOMBINE', 60); blast(hx, hy, 2.4, b.superDmg, '#d8a0ff'); }
                b.life = 0;
            }
            s.bolts = s.bolts.filter(b => b.life > 0);
            /* dust, blood, brass and sparks: the little stuff that makes a firefight read */
            if (s.fx.length) { for (const p of s.fx) { p.x += p.vx; p.y += p.vy; p.z += p.vz; p.vz -= .012; p.t--; } s.fx = s.fx.filter(p => p.t > 0); }
            if (s.regen > 0) s.regen--; else if (s.shield < s.shieldMax) s.shield = Math.min(s.shieldMax, s.shield + .5);
            /* shielded shooter movement: turn or strafe (hold Shift), crouch (Ctrl), jump (Space) */
            const strafing = !!(k.Shift || k.strafe), crouching = !!(k.Control || k.crouch);
            s.crouch = crouching ? 1 : 0;
            s.block = (!armed() && !!k.ArrowDown) ? 1 : 0;   /* Tekken guards by holding back: back is the Down arrow */
            /* aim: the sniper scopes in while F (or the aim button) is held */
            s.scope = ((k.aim || k.f) && armed() && gun().scope) ? gun().scope : 0;
            if (!strafing) s.a += ax(k) * .05;
            const boost = s.lock > 0 ? 0 : (s.sprint > 0 ? (s.ability.spd || 1.7) : 1) * (s.dash > 0 ? (s.ability.spd || 2.6) : 1) * (hasPerk('lightweight') ? 1.25 : 1);
            const spd = .06 * boost * (crouching ? .55 : 1), side = strafing ? ax(k) * .05 * boost * (crouching ? .55 : 1) : 0, mv = -ay(k) * spd;
            const nx = s.x + Math.cos(s.a) * mv + Math.cos(s.a + Math.PI / 2) * side, ny = s.y + Math.sin(s.a) * mv + Math.sin(s.a + Math.PI / 2) * side;
            movePlayer(nx, ny);
            if ((k[' '] || k.Space || k.jump) && s.height === 0 && !crouching) { s.vz = .085; s.height = .01; }
            if (s.height > 0 || s.vz > 0) { s.height += s.vz; s.vz -= .007; if (s.height <= 0) { if (s.vz < -.05) { s.landKick = 6; for (let i = 0; i < 5; i++) s.fx.push({ x: s.x + (r() - .5) * .5, y: s.y + (r() - .5) * .5, z: .03, vx: (r() - .5) * .03, vy: (r() - .5) * .03, vz: .012, t: 14, c: '#b8ac8a' }); } s.height = 0; s.vz = 0; } }
            /* the named areas of the mission, announced as you push into them (modern military shooter style set pieces) */
            if (!Z) { const ai = areaOf(s.x, s.y); if (ai !== s.area) { s.area = ai; const nm = (MIS[mi].areas || [])[ai]; if (nm) say('AREA ' + (ai + 1) + ': ' + nm.toUpperCase(), 110); } }
            /* walk over a fallen weapon to pick it up */
            for (let i = s.pickups.length - 1; i >= 0; i--) { const pk = s.pickups[i]; if (dist(s.x, s.y, pk.x, pk.y) < .75) { const W2 = wep(pk.id); s.guns.push({ id: pk.id, mag: W2.mag, reserve: W2.reserve }); s.w = s.guns.length - 1; s.pickups.splice(i, 1); s.score += 50; say('PICKED UP ' + W2.name.toUpperCase() + (PAD() ? '  (CROSS SWAP)' : '  (C SWAP)'), 140); } }
            if (s.reload) { if (--s.reload === 0) { const g = s.guns[s.w], w = gun(), need = w.mag - g.mag, take = Math.min(need, g.reserve); g.mag += take; g.reserve -= take; } }
            const kx = !!k.x, kc = !!k.c, kv = !!(k.v || k.f || k.melee);
            if (kx && !s.lastX && armed()) reloadNow();
            if (kc && !s.lastC && armed()) {
                const nearPad = Z && dist(s.x, s.y, s.buyPad.x, s.buyPad.y) < 1.4;
                if (nearPad) { const have = new Set(s.guns.map(g => g.id)), next = A.WEAPONS.filter(w => !w.melee || s.guns.length > 2).find(w => !have.has(w.id));
                    if (next && s.pts >= next.cost) { s.pts -= next.cost; s.guns.push({ id: next.id, mag: next.mag, reserve: next.reserve }); s.w = s.guns.length - 1; say('BOUGHT ' + next.name, 80); }
                    else if (s.pts >= 200) { s.pts -= 200; const g = s.guns[s.w], w = gun(); g.reserve = w.reserve; g.mag = w.mag; say('AMMO REFILLED', 80); }
                    else say('NEED ' + (next ? next.cost : 200) + ' POINTS', 80); }
                else s.w = (s.w + 1) % s.guns.length;
            }
            if (kv && !s.lastV && armed()) butt();
            s.lastX = kx; s.lastC = kc; s.lastV = kv;
            /* fire a gun, or use Bmac's own limbs when he has none: 1 2 3 4 are Z X C V */
            if (armed()) { if (k.z || k.x) fire(); }
            else if (k.z || k.x || k.c || k.v || k.melee) strike(k);
            else if (armed() && s.guns[s.w].mag <= 0) reloadNow();
            if (armed() && s.guns[s.w].mag <= 0 && s.guns[s.w].reserve <= 0) { const o2 = s.guns.findIndex(gg => gg.mag > 0 || gg.reserve > 0); if (o2 >= 0) { s.w = o2; say('SWITCHED WEAPON', 50); } }
            if (k.ArrowDown && k.ArrowUp && !s.nade && s.grenades > 0) { s.grenades--; s.nade = { x: s.x, y: s.y, dx: Math.cos(s.a) * .18, dy: Math.sin(s.a) * .18, t: 50 }; }
            if (s.nade) { const nd = s.nade; if (wallAt(nd.x + nd.dx, nd.y)) nd.dx *= -.5; if (wallAt(nd.x, nd.y + nd.dy)) nd.dy *= -.5; nd.x += nd.dx; nd.y += nd.dy; if (--nd.t <= 0) { for (const e of s.en) if (e.hp > 0 && dist(e.x, e.y, nd.x, nd.y) < 2.6) { e.hp -= 8; if (e.hp <= 0) { s.kills++; downed(e); } } if (dist(s.x, s.y, nd.x, nd.y) < 2) hurt(25, true); s.nade = null; s.flash = 6; } }
            /* ---- armour ability: one power on Q, recharging, with its own effect (Halo: Reach style) ---- */
            if (s.abCd > 0) s.abCd--;
            if (s.sprint > 0) s.sprint--;
            if (s.camo > 0) s.camo--;
            if (s.jet > 0) s.jet--;
            if (s.lock > 0) s.lock--;
            if (s.dash > 0) s.dash--;
            if (s.bubbleT > 0) { s.bubbleT--; s.hp = Math.min(100, s.hp + (s.ability.heal || .25)); if (!s.bubbleT) s.bubble = 0; }
            if (s.jet > 0) { s.height = Math.min(2.4, s.height + (s.ability.lift || .05)); s.vz = Math.max(s.vz, 0); }
            if (s.lock === 1) { for (const e of s.en) if (e.hp > 0 && dist(e.x, e.y, s.x, s.y) < 3.2) { e.stun = Math.max(e.stun || 0, 60); e.hp -= 1.5; } say('ARMOUR LOCK BURST', 60); }
            if (k.q && !s.lastQ) activate();
            s.lastQ = !!k.q;
            /* ---- killstreak rewards: every kill climbs the ladder, R spends the reward that is waiting (Black Ops style) ---- */
            if (s.uav > 0) s.uav--;
            if (s.sentry > 0) {
                s.sentry--;
                if (s.sentry % 9 === 0) {
                    const seen = s.en.filter(e => e.hp > 0 && dist(e.x, e.y, s.sentryX, s.sentryY) < 10)
                        .sort((a2, b2) => dist(a2.x, a2.y, s.sentryX, s.sentryY) - dist(b2.x, b2.y, s.sentryX, s.sentryY))[0];
                    if (seen) { seen.hp -= 2.4; seen.hit = 5; s.tracers.push({ x0: s.sentryX, y0: 1.1, z0: s.sentryY, x1: seen.x, y1: 1.1, z1: seen.y, t: 3 }); if (seen.hp <= 0) { s.kills++; downed(seen); } }
                }
            }
            if (s.chopper > 0) {
                s.chopper--;
                if (s.chopper % 20 === 0) {
                    const near2 = s.en.filter(e => e.hp > 0 && dist(e.x, e.y, s.x, s.y) < 16);
                    if (near2.length) { const t2 = near2[Math.floor(r() * near2.length)]; t2.hp -= 3; t2.hit = 6; s.tracers.push({ x0: s.x + Math.cos(s.a) * 3, y0: 2.4, z0: s.y + Math.sin(s.a) * 3, x1: t2.x, y1: 1.1, z1: t2.y, t: 3 }); if (t2.hp <= 0) { s.kills++; downed(t2); } }
                }
            }
            if (s.burn > 0) {
                s.burn--;
                if (s.burn % 6 === 0) for (const e of s.en) {
                    if (e.hp <= 0) continue;
                    const dx2 = e.x - s.x, dy2 = e.y - s.y, along = dx2 * Math.cos(s.a) + dy2 * Math.sin(s.a), off = Math.abs(-dx2 * Math.sin(s.a) + dy2 * Math.cos(s.a));
                    if (along > 0 && along < 9 && off < 1.8) { e.hp -= 2.2; e.hit = 4; if (e.hp <= 0) { s.kills++; downed(e); } }
                }
            }
            if (k.r && !s.lastR) useStreak();
            s.lastR = !!k.r;
            /* enemies pick the closest of Bmac and the squad: soldiers shoot it, guards charge it, zombies shamble at it */
            for (const e of s.en) {
                if (e.hp <= 0) continue; if (e.hit > 0) e.hit--; if (e.recoil > 0) e.recoil--; if (e.swing > 0) e.swing--; if (e.flinch > 0) e.flinch--; if (e.air > 0) { e.air--; if (e.air > 0) continue; e.down = Math.max(e.down || 0, 24); } if (e.down > 0) e.down--; if (e.stun > 0) { e.stun--; continue; }
                let who = { x: s.x, y: s.y, me: 1 }, d = dist(e.x, e.y, s.x, s.y);
                for (const f of s.friends) { if (f.down > 0) continue; const fd = dist(e.x, e.y, f.x, f.y); if (fd < d) { who = f; d = fd; } }
                if (e.type === 'zombie') {
                    if (e.lx !== undefined && Math.abs(e.x - e.lx) + Math.abs(e.y - e.ly) < .004) e.st = (e.st || 0) + 1; else e.st = 0; e.lx = e.x; e.ly = e.y;
                    /* a zombie that wobbles against a wall moves a little every frame, so the per-frame check above never fires: also compare against where it stood two seconds ago */
                    e.ckT = (e.ckT || 0) + 1; if (e.ckT >= 120) { if (e.ckx !== undefined && d > 1.5 && Math.hypot(e.x - e.ckx, e.y - e.cky) < .6) e.st = 101; e.ckx = e.x; e.cky = e.y; e.ckT = 0; }
                    if (e.st > 100) { const [px, py] = spawnPoint(7); e.x = px; e.y = py; e.st = 0; e.ckx = undefined; }
                    if (d > .8) { const nx2 = e.x + (who.x - e.x) / d * e.sp * 3, ny2 = e.y + (who.y - e.y) / d * e.sp * 3; if (!wallAt(nx2, e.y)) e.x = nx2; else if (!wallAt(e.x, e.y + Math.sign(who.y - e.y) * .03)) e.y += Math.sign(who.y - e.y) * .03; if (!wallAt(e.x, ny2)) e.y = ny2; else if (!wallAt(e.x + Math.sign(who.x - e.x) * .03, e.y)) e.x += Math.sign(who.x - e.x) * .03; e.gait = (e.gait || 0) + .16; }
                    else if (--e.cd <= 0) { if (who.me) { if (s.height < .3) hurt(14); } else hurtFriend(who, 14); e.cd = 38; }
                } else if (e.type === 'guard') {
                    if (d > 1.35) { const a2 = Math.atan2(who.y - e.y, who.x - e.x), nx2 = e.x + Math.cos(a2) * .028, ny2 = e.y + Math.sin(a2) * .028; if (!wallAt(nx2, e.y)) e.x = nx2; if (!wallAt(e.x, ny2)) e.y = ny2; e.gait = (e.gait || 0) + .22; }
                    else if (--e.cd <= 0) { e.cd = 42; e.swing = 12; if (who.me && s.height >= .3) say('JUMPED THE SWING', 40); else if (who.me) hurt(7 + mi); else hurtFriend(who, 7 + mi); }
                } else {
                    const boss = e.type === 'boss', ang = Math.atan2(who.y - e.y, who.x - e.x), spot = (boss ? 14 : 12) * (s.camo > 0 && who.me ? .4 : 1), seen = d < spot && (function () { let t = 0; while (t < d) { t += .1; if (wallAt(e.x + Math.cos(ang) * t, e.y + Math.sin(ang) * t)) return false; } return true; })();
                    if (seen) {
                        if (d > (boss ? 3 : 4)) { const sp2 = boss ? .026 : .018, nx2 = e.x + Math.cos(ang) * sp2, ny2 = e.y + Math.sin(ang) * sp2; if (!wallAt(nx2, e.y)) e.x = nx2; if (!wallAt(e.x, ny2)) e.y = ny2; e.gait = (e.gait || 0) + .2; }
                        if (--e.cd <= 0) { e.cd = boss ? 34 + Math.floor(r() * 20) : 55 + Math.floor(r() * 40);
                            /* the muzzle kicks and smokes, so a soldier shooting reads even at 20 metres */
                            e.recoil = 7; s.fx.push({ x: e.x + Math.cos(ang) * .5, y: e.y + Math.sin(ang) * .5, z: 1.24, vx: Math.cos(ang) * .03, vy: Math.sin(ang) * .03, vz: .01, t: 13, c: '#cfcabb' });
                            const acc = Math.max(boss ? .45 : .2, (boss ? .85 : .7) - d / 18) * (who.me && s.height >= .3 ? .5 : 1) * (who.me && s.crouch ? .75 : 1) * (who.me && s.camo > 0 ? .3 : 1); if (r() < acc) { const hit = (boss ? 9 : 6) + mi; if (who.me) hurt(hit); else hurtFriend(who, hit); } }
                    }
                }
            }
            s.en = s.en.filter(e => e.hp > 0 || (e.dead = (e.dead || 0) + 1) < 25);
            /* the squad fights: Ruiz and Doyle close on what they can see, fire on it, and get back up after a knock-down */
            for (const f of s.friends) {
                if (f.decoy) { if (--f.life <= 0) f.down = 9999; continue; }   /* a hologram does not fight or get back up */
                if (f.down > 0) { if (--f.down === 0) { f.hp = 60; const [fx, fy] = spawnPoint(2); f.x = fx; f.y = fy; say(f.name.toUpperCase() + ' IS BACK UP', 80); } continue; }
                if (f.hit > 0) f.hit--; if (f.cd > 0) f.cd--;
                const tgt = s.en.filter(e => e.hp > 0).map(e => ({ e: e, d: dist(e.x, e.y, f.x, f.y) }))
                    .filter(q => q.d < 9 && !(function () { const a2 = Math.atan2(q.e.y - f.y, q.e.x - f.x); for (let t = .2; t < q.d; t += .15) if (wallAt(f.x + Math.cos(a2) * t, f.y + Math.sin(a2) * t)) return true; return false; })())
                    .sort((a2, b2) => a2.d - b2.d)[0];
                const goal = tgt ? { x: tgt.e.x, y: tgt.e.y } : { x: s.x, y: s.y }, gd = dist(f.x, f.y, goal.x, goal.y), keep = f.dog ? 1.2 : tgt ? 3.5 : 2.2;
                if (gd > keep) { const a2 = Math.atan2(goal.y - f.y, goal.x - f.x), nx2 = f.x + Math.cos(a2) * (f.dog ? .055 : .03), ny2 = f.y + Math.sin(a2) * (f.dog ? .055 : .03); if (free(nx2, f.y)) f.x = nx2; if (free(f.x, ny2)) f.y = ny2; }
                if (tgt && f.cd <= 0) { f.cd = f.dog ? 14 : 22; const e = tgt.e; e.hp -= f.dog ? 3.2 : 1.4; e.hit = 4; if (e.hp <= 0) { s.score += 60; if (e.type === 'boss') s.score += 1000; say(f.name.toUpperCase() + ' GOT ONE', 50); } }
            }
            s.friends = s.friends.filter(f => !f.decoy || f.life > 0);
            if (Z) {
                const alive = s.en.filter(e => e.hp > 0).length;
                if (s.spawnLeft > 0) { if (s.between > 0) s.between--; else if (alive < 14 && s.t % 40 === 0) { addEnemy(2 + Math.floor(s.round * .8)); s.spawnLeft--; } }
                else if (alive === 0) { if (s.between > 0) s.between--; else { s.round++; s.spawnLeft = 4 + s.round * 3; s.between = 150; say('ROUND ' + s.round, 120); s.hp = Math.min(100, s.hp + 20); } }
                if (s.round >= C.rounds) s.status = 'win';
            } else {
                const alive = s.en.filter(e => e.hp > 0).length, m = MIS[mi];
                if (s.item && !s.hasIntel && dist(s.x, s.y, s.item.x, s.item.y) < 1) { s.hasIntel = true; s.score += 300; say('INTEL SECURED - EXTRACT', 120); }
                const done = m.goal === 'kill' ? alive === 0 : m.goal === 'intel' ? s.hasIntel : alive <= Math.ceil(m.enemies * .4);
                if (done && s.hasIntel && (m.goal === 'kill' ? true : dist(s.x, s.y, s.exit.x, s.exit.y) < 1.2)) {
                    s.score += 500;
                    /* clear a mission and the career keeps the medal, the best score and the next unlock */
                    const md = CAREER ? A.careerRecord(CAREER, mi, s.score, C) : 0;
                    if (CAREER) { s.medal = Math.max(s.medal || 0, md); A.careerStore(C, CAREER); }
                    if (mi + 1 < MIS.length && !C.single) { mi++; build(); say('MISSION ' + (mi + 1) + ': ' + MIS[mi].name.toUpperCase() + (md ? '   ' + A.CAREER_MEDALS[md] + ' MEDAL EARNED' : ''), 160); }
                    else s.status = 'win';
                }
                else if (done && dist(s.x, s.y, s.exit.x, s.exit.y) < 1.2 && !s.hasIntel) say('GET THE INTEL FIRST', 60);
            }
            if (s.tracers) s.tracers = s.tracers.filter(t => --t.t > 0);
            if (s.hp <= 0 && hasPerk('second') && !s.usedSecond) { s.usedSecond = 1; s.hp = 40; s.shield = Math.max(s.shield, 20); s.regen = 0; s.hurt = 12; say('SECOND CHANCE - GET UP', 140); }
            else if (s.hp <= 0) s.status = 'lose';
        }, draw(g) {
            if (s.pick && s.pick.open) { careerScreen(g); return; }
            if (draw3D(g)) return;
            /* the horizon rises with a high drop and shakes when a blow lands */
            const hz = H / 2 + s.height * 22, shakeX = s.shake > 0 ? (s.shake % 4 < 2 ? 1 : -1) : 0;
            g.fillStyle = Z ? '#1a1020' : '#2a3140'; g.fillRect(0, 0, W, hz); g.fillStyle = Z ? '#2a2018' : '#3a3a34'; g.fillRect(0, hz, W, H - hz);
            const depth = []; for (let col = 0; col < W; col += 2) { const a = s.a + (col / W - .5) * 1.05, d = cast(a) * Math.cos(a - s.a), h = Math.min(H * 1.6, 130 / Math.max(.2, d)); depth[col] = d; const sh = Math.max(.15, 1 - d / 14); g.fillStyle = Z ? `rgb(${90 * sh | 0},${70 * sh | 0},${70 * sh | 0})` : `rgb(${110 * sh | 0},${125 * sh | 0},${95 * sh | 0})`; g.fillRect(col + shakeX, hz - h / 2, 2, h); }
            const place = (x, y) => { const ang = Math.atan2(y - s.y, x - s.x), da = ((ang - s.a + Math.PI * 3) % (Math.PI * 2)) - Math.PI, d = dist(x, y, s.x, s.y); if (Math.abs(da) > .7 || d < .3) return null; const sx = (da / 1.05 + .5) * W, sz = Math.min(190, 100 / Math.max(.3, d)); if (depth[Math.max(0, Math.min(W - 2, Math.round(sx / 2) * 2))] < d - .2) return null; return { sx: sx + shakeX, base: hz + sz * .35, sz: sz }; };
            /* one soldier, drawn as jointed, tapered pieces rather than rectangles: hips, chest under a plate carrier,
             * pauldrons, upper arm / forearm / glove, thigh / shin / knee pad / boot, a shaped head under a helmet with a
             * brim and a goggle strip, and a weapon in the hands. kind changes the silhouette. */
            const figure = (p, L, opts) => {
                const sz = p.sz * (opts.big ? 1.2 : 1), kind = opts.kind || 'grunt', down = !!opts.down, U = sz;
                const hit = opts.hit > 0, top = hit ? '#efe9d6' : L.top, pants = L.pants, skin = L.skin;
                const helm = kind === 'heavy' ? '#34382f' : kind === 'marksman' ? '#4a4630' : kind === 'boss' ? '#4a2422' : '#3c4238';
                g.save(); g.translate(p.sx, p.base); if (down) g.rotate(Math.min(1.5, (opts.deadT || 0) / 12));
                const poly = (pts, c) => { g.fillStyle = c; g.beginPath(); g.moveTo(pts[0][0] * U, pts[0][1] * U); for (let i = 1; i < pts.length; i++) g.lineTo(pts[i][0] * U, pts[i][1] * U); g.closePath(); g.fill(); };
                const swing = opts.moving === false ? 0 : Math.sin((s.t || 0) * .22 + p.sx * .3) * .12;
                if (g.ellipse) { g.fillStyle = 'rgba(0,0,0,.3)'; g.beginPath(); g.ellipse(0, -1, U * .26, U * .06, 0, 0, 6.3); g.fill(); }
                for (const sg of [-1, 1]) {
                    const hip = sg * .1, knee = sg * .11 + swing * sg, ankle = sg * .12;
                    poly([[hip - .055, -.9], [hip + .055, -.9], [knee + .05, -.52], [knee - .045, -.52]], pants);
                    poly([[knee - .045, -.52], [knee + .05, -.52], [ankle + .042, -.1], [ankle - .042, -.1]], pants);
                    poly([[knee - .06, -.55], [knee + .06, -.55], [knee + .06, -.47], [knee - .06, -.47]], '#41453c');
                    poly([[ankle - .048, -.11], [ankle + .052, -.11], [ankle + .07, -.02], [ankle - .06, -.02]], '#2a2722');
                }
                poly([[-.15, -.92], [.15, -.92], [.21, -1.38], [-.21, -1.38]], top);
                poly([[-.14, -1.02], [.14, -1.02], [.16, -1.3], [-.16, -1.3]], kind === 'heavy' ? '#363a31' : '#48483e');
                poly([[-.05, -1.07], [.05, -1.07], [.05, -1.22], [-.05, -1.22]], '#56523c');
                poly([[-.21, -1.38], [-.13, -1.45], [-.11, -1.32], [-.2, -1.28]], top);
                poly([[.21, -1.38], [.13, -1.45], [.11, -1.32], [.2, -1.28]], top);
                for (const sg of [-1, 1]) {
                    const sh = [sg * .19, -1.34], el = opts.aim ? [sg * .15, -1.16] : [sg * .23, -1.08], hd = opts.aim ? [sg * .1, -1.05] : [sg * .24, -.84];
                    poly([[sh[0] - .042, sh[1]], [sh[0] + .042, sh[1]], [el[0] + .038, el[1]], [el[0] - .038, el[1]]], top);
                    poly([[el[0] - .038, el[1]], [el[0] + .038, el[1]], [hd[0] + .033, hd[1]], [hd[0] - .033, hd[1]]], top);
                    poly([[hd[0] - .038, hd[1] - .02], [hd[0] + .038, hd[1] - .02], [hd[0] + .038, hd[1] + .055], [hd[0] - .038, hd[1] + .055]], '#3f3c33');
                }
                poly([[-.05, -1.38], [.05, -1.38], [.05, -1.46], [-.05, -1.46]], skin);
                poly([[-.09, -1.46], [.09, -1.46], [.085, -1.6], [.05, -1.66], [-.05, -1.66], [-.085, -1.6]], skin);
                poly([[-.1, -1.62], [.1, -1.62], [.11, -1.7], [-.11, -1.7]], helm);
                poly([[-.125, -1.625], [.125, -1.625], [.125, -1.585], [-.125, -1.585]], helm);
                poly([[-.075, -1.578], [.075, -1.578], [.07, -1.548], [-.07, -1.548]], '#161d20');
                if (kind === 'marksman') poly([[-.15, -1.5], [.15, -1.5], [.11, -1.68], [-.11, -1.68]], '#4a4a30');
                if (kind === 'zombie') { poly([[-.09, -1.6], [-.02, -1.62], [.02, -1.55], [-.06, -1.52]], '#4a5a36'); poly([[.06, -1.55], [.12, -1.5], [.13, -1.4], [.07, -1.45]], '#3a4a2a'); }
                if (kind === 'boss') { poly([[-.21, -1.4], [.21, -1.4], [.28, -.95], [-.28, -.95]], '#6a2a26'); poly([[-.12, -1.7], [.12, -1.68], [.1, -1.62], [-.1, -1.62]], '#8a1e1a'); }
                if (kind === 'guard') poly([[-.13, -1.3], [.13, -1.3], [.12, -1.12], [-.12, -1.12]], '#3a4248');
                if (opts.gun) {
                    const gid = opts.gunId || 'rifle', long = gid === 'sniper' ? .52 : gid === 'pistol' ? .16 : gid === 'shotgun' ? .34 : gid === 'rocket' ? .42 : gid === 'sword' ? .3 : .38;
                    poly([[.02, -1.06], [.06, -1.08], [.06 + long, -1.12], [.06 + long - .012, -1.16], [.04, -1.1]], gid === 'needler' ? '#5a4472' : gid === 'plasma' ? '#4a5a78' : gid === 'sword' ? '#9ff4ff' : '#33362e');
                    poly([[.05, -1.04], [.1, -1.04], [.1, -1.14], [.05, -1.14]], '#22251f');
                } else if (opts.baton) poly([[.2, -1.04], [.24, -1.04], [.26, -.6], [.23, -.6]], '#1e1e20');
                g.restore();
            };
            const things = s.en.map(e => ({ x: e.x, y: e.y, e: e })).concat(s.pickups.map(pk => ({ x: pk.x, y: pk.y, pick: pk })), [{ x: s.exit.x, y: s.exit.y, ex: 1 }], s.item && !s.hasIntel ? [{ x: s.item.x, y: s.item.y, it: 1 }] : [], Z ? [{ x: s.buyPad.x, y: s.buyPad.y, pad: 1 }] : [], s.nade ? [{ x: s.nade.x, y: s.nade.y, nade: 1 }] : []).sort((a, b) => dist(b.x, b.y, s.x, s.y) - dist(a.x, a.y, s.x, s.y));
            for (const t of things) { const p = place(t.x, t.y); if (!p) continue;
                if (t.e) { const e = t.e, z = e.type === 'zombie', L = e.look || { top: z ? '#6a8a4a' : e.type === 'guard' ? '#4b5340' : '#5c6247', skin: z ? '#8aaa6a' : '#e8c8a0', hair: z ? '#3a4a2a' : '#2c2a22', pants: z ? '#3a4a2a' : '#4a4433' };
                    figure(p, L, { hit: e.hit, down: e.hp <= 0, deadT: e.dead || 0, big: e.type === 'boss', kind: z ? 'zombie' : e.type === 'guard' ? 'guard' : e.type === 'boss' ? 'boss' : (e.style || 'grunt'), gun: !z && e.type !== 'guard', gunId: e.gunId || 'rifle', aim: !z, moving: !e.aiming });
                    if (e.type === 'guard' && e.hp > 0) { g.fillStyle = '#222'; g.fillRect(p.sx + p.sz * .12, p.base - p.sz * .8, 4, p.sz * .5); g.fillStyle = '#8a6a3a'; g.fillRect(p.sx + p.sz * .1, p.base - p.sz * .86, 8, 6); }
                    if (e.type === 'boss' && e.hp > 0) { g.fillStyle = '#300'; g.fillRect(p.sx - p.sz * .3, p.base - p.sz * 1.32, p.sz * .6, 4); g.fillStyle = '#f44'; g.fillRect(p.sx - p.sz * .3, p.base - p.sz * 1.32, p.sz * .6 * Math.max(0, e.hp) / (e.max || 26), 4); }
                    if (e.name) fillText(g, e.name.toUpperCase(), p.sx, p.base - p.sz * 1.42, '#f88', 8, 'center'); }
                else if (t.pick) { g.fillStyle = '#1c1c22'; g.fillRect(p.sx - p.sz * .16, p.base - p.sz * .2, p.sz * .32, p.sz * .16); g.fillStyle = '#c8a24a'; g.fillRect(p.sx - p.sz * .12, p.base - p.sz * .17, p.sz * .24, p.sz * .1); fillText(g, t.pick.name.toUpperCase(), p.sx, p.base - p.sz * .26, '#ffe14a', 8, 'center'); }
                else if (t.ex) { g.fillStyle = '#4ae87a'; g.fillRect(p.sx - p.sz * .15, p.base - p.sz * .9, p.sz * .3, p.sz * .9); g.fillStyle = '#0a3'; g.fillRect(p.sx - p.sz * .1, p.base - p.sz * .8, p.sz * .2, p.sz * .7); }
                else if (t.it) { g.fillStyle = '#f5c542'; g.fillRect(p.sx - p.sz * .12, p.base - p.sz * .3, p.sz * .24, p.sz * .2); }
                else if (t.pad) { g.fillStyle = '#4ae8ff'; g.fillRect(p.sx - p.sz * .2, p.base - p.sz * .25, p.sz * .4, p.sz * .05); g.fillRect(p.sx - p.sz * .02, p.base - p.sz * .6, p.sz * .04, p.sz * .35); }
                else if (t.nade) { g.fillStyle = '#6a6'; g.fillRect(p.sx - 3, p.base - 6, 6, 6); } }
            /* the squad is drawn as itself: name tag over each head, a health bar while it stands, DOWN when it falls */
            for (const f of s.friends) { const p = place(f.x, f.y); if (!p) continue; const down = f.down > 0, L = f.look || { top: '#4a5a3a', skin: '#e8c8a0', hair: '#2a2a2a', pants: '#2a3140' };
                figure(p, L, { hit: f.hit, down: down, deadT: 12, kind: 'grunt', gun: !down && !f.dog, gunId: 'rifle', aim: !f.dog });
                fillText(g, f.name.toUpperCase() + (down ? ' DOWN' : ''), p.sx, p.base - p.sz * 1.42, down ? '#f88' : '#9fe', 8, 'center');
                if (!down) { g.fillStyle = '#263'; g.fillRect(p.sx - p.sz * .22, p.base - p.sz * 1.3, p.sz * .44, 3); g.fillStyle = '#5e8'; g.fillRect(p.sx - p.sz * .22, p.base - p.sz * 1.3, p.sz * .44 * Math.max(0, f.hp) / f.max, 3); } }
            if (s.hurt > 0) { g.fillStyle = `rgba(200,0,0,${s.hurt / 24})`; g.fillRect(0, 0, W, H); }
            if (s.flash > 0) { g.fillStyle = '#fd8'; g.fillRect(W / 2 - 4, H - 70, 8, 14); }
            /* Bmac on screen: his weapon, or his fists and boots when he has not found one yet */
            const HL = s.look || { top: '#3a4a60', skin: '#e8c8a0', pants: '#2a3140' };
            const hand = (x, y, r) => { g.fillStyle = HL.skin; g.beginPath(); g.arc(x, y, r, 0, 7); g.fill(); g.fillStyle = HL.top; g.fillRect(x - r, y + r - 3, r * 2, 8); };
            if (armed()) { drawViewModel(g); } else {
                const Mv = MOVES[s.strikeId] || MOVES.jab, ph = s.strike > 0 ? 1 - s.strike / Mv.frames : 0, pn = Math.sin(ph * Math.PI), id = s.strikeId;
                if (s.block) { hand(W / 2 - 20, H - 66, 9); hand(W / 2 + 20, H - 66, 9); }
                else if (id === 'kick' || id === 'sweep') { g.fillStyle = HL.pants; g.fillRect(W / 2 + 8, H - 46 - pn * 26, 18, 40); g.fillStyle = '#222'; g.fillRect(W / 2 + 5, H - 54 - pn * 40, 24, 12); hand(W / 2 - 22, H - 46, 9); }
                else if (id === 'upper') { hand(W / 2 + 16, H - 58 - pn * 96, 10); hand(W / 2 - 24, H - 46, 8); }
                else if (id === 'throw') { hand(W / 2 - 11, H - 78 - pn * 26, 10); hand(W / 2 + 11, H - 78 - pn * 26, 10); }
                else if (id === 'cross' || id === 'jab') { hand(W / 2 + 14 + pn * 46, H - 62 - pn * 8, 10); hand(W / 2 - 24, H - 46, 8); }
                else { hand(W / 2 - 24, H - 46, 9); hand(W / 2 + 24, H - 46, 9); }
            }
            /* the flat fallback draws no establishing shot: it keeps the mission card where it always was */
            if (!s.exec) codHud(g);
            if (s.brief > 0 || s.menu) menuScreen(g);
            end(g, s); } };
    };


    /* ---------------------------------------------------------------- bracelet shop (jewelry-making life sim): customers, orders, weaving, thread stock, rent, reputation */
    A.CRAFT_PATTERNS = { stripes: n => (x, y) => (x + 0) % 3, chevron: (n) => (x, y) => (Math.floor(Math.abs(x - (n - 1) / 2)) + y) % 3, diagonal: () => (x, y) => (x + y) % 3, candy: () => (x, y) => (x + (y >> 1)) % 2, diamond: (n) => (x, y) => { const c = (n - 1) / 2, d = Math.abs(x - c) + Math.abs((y % (n + 1)) - c); return Math.min(2, Math.floor(d / 2)); }, hearts: (n) => (x, y) => ((y % 4 === 0 && (x === 1 || x === n - 2)) || (y % 4 === 1) || (y % 4 === 2 && x > 0 && x < n - 1) || (y % 4 === 3 && x > 1 && x < n - 2 && n > 4)) ? 1 : 0 };
    A.CRAFT_COLORS = ['#e84a8a', '#f5c542', '#4a9be8', '#4ae87a', '#a855f7', '#f58a42', '#ffffff', '#222222'];
    A.CRAFT_NAMES = ['Rebecca', 'Austin', 'Daisy', 'Pearl', 'Squid', 'Joe', 'Michelle', 'Wendell', 'Mamaw', 'Gus'];
    A.craft = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.craft, cfg), r = rng(o.seed || 1), pats = Object.keys(A.CRAFT_PATTERNS), n = C.threads;
        const s = { status: 'play', score: 0, day: 1, cash: C.cash, rep: 1, stock: [8, 8, 8, 8, 4, 4, 4, 4], screen: 'order', cust: null, served: 0, dayServed: 0, unlocked: 2, order: null, row: 0, rowsDone: [], cur: new Array(n).fill(0), sel: 0, cc: 0, quality: 0, marker: 0, dir: 1, msg: '', msgT: 0, last: {}, shopSel: 0, earned: 0, daySales: 0, dayLeft: C.perDay, tick: 0 };
        const edge = (k, nme) => { const v = !!k[nme], w = !!s.last[nme]; s.last[nme] = v; return v && !w; };
        const say = (m, t) => { s.msg = m; s.msgT = t || 90; };
        const newCust = () => { const id = pats[Math.floor(r() * s.unlocked)], pal = []; while (pal.length < 3) { const c = Math.floor(r() * A.CRAFT_COLORS.length); if (!pal.includes(c)) pal.push(c); } s.cust = { name: A.CRAFT_NAMES[Math.floor(r() * A.CRAFT_NAMES.length)], pattern: id, pal, rows: C.rows + Math.floor(s.rep / 2), pay: Math.round(20 + s.rep * 6 + Math.floor(r() * 10)), patience: 1 }; s.screen = 'order'; };
        const startWeave = () => { const need = [0, 0, 0, 0, 0, 0, 0, 0]; s.cust.pal.forEach(c => { need[c] += Math.ceil(s.cust.rows / 3); }); const miss = s.cust.pal.find(c => s.stock[c] < Math.ceil(s.cust.rows / 3)); if (miss !== undefined) { say('Not enough ' + ['PINK', 'GOLD', 'BLUE', 'GREEN', 'PURPLE', 'ORANGE', 'WHITE', 'BLACK'][miss] + ' thread! Press C for the shop.', 120); return; } s.cust.pal.forEach(c => { s.stock[c] -= Math.ceil(s.cust.rows / 3); }); s.screen = 'weave'; s.row = 0; s.rowsDone = []; s.quality = 0; s.cur = new Array(n).fill(0); s.sel = 0; s.marker = 0; s.stage = 'pick'; };
        const gen = () => A.CRAFT_PATTERNS[s.cust.pattern](n);
        const target = (x, y) => s.cust.pal[gen()(x, y) % 3];
        const finish = () => { const q = Math.max(0, Math.min(1, s.quality / s.cust.rows)), pay = Math.round(s.cust.pay * (.4 + q * .9)), tip = q > .85 ? 5 + Math.floor(s.rep) : 0; s.cash += pay + tip; s.earned += pay + tip; s.score += pay + tip; s.served++; s.dayServed++; if (q > .8) { s.rep += .4; } else if (q < .4) s.rep = Math.max(1, s.rep - .3); say(s.cust.name + ': ' + (q > .85 ? 'PERFECT! +$' + (pay + tip) : q > .5 ? 'Nice! +$' + pay : 'Meh... +$' + pay), 120); s.dayLeft--; s.cust = null; s.screen = s.dayLeft > 0 ? 'order' : 'summary'; if (s.screen === 'order') newCust(); if (s.screen === 'summary') { s.cash -= C.rent; s.sumT = 0; s.unlocked = Math.min(pats.length, 2 + Math.floor(s.rep)); } };
        newCust();
        return { s, C, step(k) {
            if (s.status !== 'play') return; if (s.msgT > 0) s.msgT--;
            if (s.screen === 'order') { if (edge(k, 'z')) startWeave(); if (edge(k, 'x')) { s.dayLeft--; s.rep = Math.max(1, s.rep - .2); say('You turned ' + s.cust.name + ' away.', 80); if (s.dayLeft > 0) newCust(); else { s.screen = 'summary'; s.cash -= C.rent; s.sumT = 0; } } if (edge(k, 'c')) s.screen = 'shop'; }
            else if (s.screen === 'shop') { if (edge(k, 'ArrowRight')) s.shopSel = (s.shopSel + 1) % 8; if (edge(k, 'ArrowLeft')) s.shopSel = (s.shopSel + 7) % 8; if (edge(k, 'z')) { if (s.cash >= 6) { s.cash -= 6; s.stock[s.shopSel] += 6; say('Bought 6 thread', 50); } else say('Not enough cash', 60); } if (edge(k, 'x') || edge(k, 'c')) s.screen = s.cust ? 'order' : 'summary'; }
            else if (s.screen === 'weave') {
                if (s.stage === 'pick') {
                    if (edge(k, 'ArrowRight')) s.sel = (s.sel + 1) % n; if (edge(k, 'ArrowLeft')) s.sel = (s.sel + n - 1) % n;
                    if (edge(k, 'ArrowUp')) s.cur[s.sel] = (s.cur[s.sel] + 1) % 3; if (edge(k, 'ArrowDown')) s.cur[s.sel] = (s.cur[s.sel] + 2) % 3;
                    if (edge(k, 'z')) { s.stage = 'knot'; s.marker = 0; s.dir = 1; s.speed = 2 + s.rep * .2; }
                } else { s.marker += s.dir * (s.speed || 2.5); if (s.marker > 100) { s.marker = 100; s.dir = -1; } if (s.marker < 0) { s.marker = 0; s.dir = 1; }
                    if (edge(k, 'z')) { let right = 0; for (let x = 0; x < n; x++) if (s.cust.pal[s.cur[x]] === target(x, s.row)) right++; const neat = Math.abs(s.marker - 50) < 14 ? 1 : Math.abs(s.marker - 50) < 28 ? .6 : .25, rowQ = (right / n) * (.6 + neat * .4); s.quality += rowQ; s.rowsDone.push({ cur: s.cur.slice(), q: rowQ }); s.row++; s.stage = 'pick'; if (s.row >= s.cust.rows) finish(); } }
            } else if (s.screen === 'summary') { s.sumT++; if (edge(k, 'z') && s.sumT > 20) { if (s.cash < 0) { s.status = 'lose'; } else if (s.cash >= C.goalCash || s.day >= C.days) { s.status = s.cash >= C.goalCash ? 'win' : 'lose'; } else { s.day++; s.dayLeft = C.perDay; s.dayServed = 0; s.earned = 0; newCust(); } } }
        }, draw(g) {
            g.fillStyle = '#f7e9d6'; g.fillRect(0, 0, W, H); g.fillStyle = '#d9b48a'; g.fillRect(0, 0, W, 22); fillText(g, C.title.toUpperCase() + '  DAY ' + s.day + '/' + C.days, 4, 14, '#4a2f1a', 10); fillText(g, '$' + s.cash + '  REP ' + s.rep.toFixed(1) + '  GOAL $' + C.goalCash, W - 4, 14, '#4a2f1a', 9, 'right');
            const swatch = (x, y, c, sz) => { g.fillStyle = A.CRAFT_COLORS[c]; g.fillRect(x, y, sz, sz); g.strokeStyle = '#4a2f1a'; g.lineWidth = 1; g.strokeRect(x + .5, y + .5, sz - 1, sz - 1); };
            if (s.screen === 'order' && s.cust) { const c = s.cust; fillText(g, c.name + ' wants a ' + c.pattern.toUpperCase() + ' bracelet', W / 2, 50, '#4a2f1a', 11, 'center'); fillText(g, 'Colours', 60, 78, '#4a2f1a', 9); c.pal.forEach((p, i) => swatch(60 + i * 26, 84, p, 22)); fillText(g, 'Pays about $' + c.pay + '   ' + c.rows + ' rows', W / 2, 130, '#4a2f1a', 9, 'center');
                const gn = A.CRAFT_PATTERNS[c.pattern](n); for (let y = 0; y < 6; y++) for (let x = 0; x < n; x++) swatch(190 + x * 12, 72 + y * 10, c.pal[gn(x, y) % 3], 10);
                fillText(g, 'Z take the order   X turn away   C thread shop', W / 2, 200, '#8a6a4a', 8, 'center'); fillText(g, 'Customers left today: ' + s.dayLeft, W / 2, 214, '#8a6a4a', 8, 'center'); }
            else if (s.screen === 'shop') { fillText(g, 'THREAD SHOP  ($6 for 6)', W / 2, 44, '#4a2f1a', 11, 'center'); for (let i = 0; i < 8; i++) { swatch(30 + i * 34, 80, i, 26); fillText(g, 'x' + s.stock[i], 43 + i * 34, 124, '#4a2f1a', 9, 'center'); if (i === s.shopSel) { g.strokeStyle = '#d33'; g.lineWidth = 2; g.strokeRect(27 + i * 34, 77, 32, 32); } } fillText(g, 'Left/Right choose   Z buy   X back', W / 2, 190, '#8a6a4a', 8, 'center'); }
            else if (s.screen === 'weave' && s.cust) { const c = s.cust; fillText(g, 'Weaving for ' + c.name + '   row ' + (s.row + 1) + '/' + c.rows, W / 2, 38, '#4a2f1a', 10, 'center');
                const gn = A.CRAFT_PATTERNS[c.pattern](n); fillText(g, 'Pattern', 24, 60, '#8a6a4a', 8); for (let x = 0; x < n; x++) swatch(24 + x * 18, 66, c.pal[gn(x, s.row) % 3], 16);
                fillText(g, 'Your knots', 24, 104, '#8a6a4a', 8); for (let x = 0; x < n; x++) { swatch(24 + x * 18, 110, c.pal[s.cur[x]], 16); if (s.stage === 'pick' && x === s.sel) { g.strokeStyle = '#d33'; g.lineWidth = 2; g.strokeRect(22 + x * 18, 108, 20, 20); } }
                fillText(g, 'Bracelet', 190, 60, '#8a6a4a', 8); const show = s.rowsDone.slice(-9); show.forEach((row, yy) => { for (let x = 0; x < n; x++) swatch(190 + x * 12, 66 + yy * 11, c.pal[row.cur[x]], 10); });
                if (s.stage === 'knot') { g.fillStyle = '#ccc'; g.fillRect(40, 160, 240, 12); g.fillStyle = '#4ae87a'; g.fillRect(40 + 240 * .36, 160, 240 * .28, 12); g.fillStyle = '#d33'; g.fillRect(40 + 240 * s.marker / 100 - 2, 156, 4, 20); fillText(g, 'Press Z when the marker is in the green', W / 2, 192, '#4a2f1a', 8, 'center'); }
                else fillText(g, 'Left/Right pick a thread   Up/Down change colour   Z tie the knot', W / 2, 192, '#8a6a4a', 8, 'center'); }
            else if (s.screen === 'summary') { fillText(g, 'END OF DAY ' + s.day, W / 2, 56, '#4a2f1a', 13, 'center'); fillText(g, 'Bracelets made: ' + s.dayServed + '   Earned: $' + s.earned, W / 2, 84, '#4a2f1a', 10, 'center'); fillText(g, 'Rent paid: $' + C.rent + '   Cash: $' + s.cash, W / 2, 104, s.cash < 0 ? '#d33' : '#4a2f1a', 10, 'center'); fillText(g, 'Patterns unlocked: ' + s.unlocked + '/' + pats.length, W / 2, 124, '#4a2f1a', 10, 'center'); fillText(g, 'Press Z for the next day   C thread shop', W / 2, 170, '#8a6a4a', 8, 'center'); if (s.last.c) s.screen = 'shop'; }
            if (s.msgT > 0 && s.msg) { g.fillStyle = 'rgba(74,47,26,.85)'; g.fillRect(10, 214, W - 20, 18); fillText(g, s.msg, W / 2, 227, '#fff', 8, 'center'); }
            end(g, s); } };
    };

    /* ---------------------------------------------------------------- skate: shared trick / sport / park data */
/* The 3D engine (Sk3 below) owns play. This block is the data every skate project reads and saves: the move book,
 * looks, sports, spots and defaults. The old side-view simulator and canvas renderer were removed. */
    const Sk = (function () {
'use strict';
const Sk = {};

/* ---------------------------------------------------------------- the move book. pts = base score, f = frames the move takes, axis = board rotation.
 * A skater can chain any complete flip into another before landing: X, X again. Z + X picks the advanced flip for that
 * direction; Z + C picks the advanced grab / grind. V fires a full-meter special. */
/* The shape of the list is the reference's move table (Proving Ground): 107 tricks in 8 types - grab 29, flip 16,
 * grind 15, manual 2, misc 24, lip 8, flatland 10, touch special 3. The names of the first entries are the ones the DS
 * ROM prints; the rest are the same family of names. The points are this game's own scale: the ROM's table has no
 * points column, it makes the score from the move plus the spin at touchdown. Every row is editable in the editor's
 * Trick book, and a project can add or remove rows. */
Sk.TRICKS = {
    flip: [
        { id: 'kickflip', name: 'Kickflip', pts: 150, f: 24, axis: 'long', turns: 1 },
        { id: 'heelflip', name: 'Heelflip', pts: 150, f: 24, axis: 'long', turns: -1 },
        { id: 'shove', name: 'Pop Shove-it', pts: 120, f: 22, axis: 'flat', turns: .5 },
        { id: 'fsshove', name: 'FS Pop Shove-it', pts: 130, f: 22, axis: 'flat', turns: -.5 },
        { id: 'varial', name: 'Varial Kickflip', pts: 220, f: 28, axis: 'both', turns: 1 },
        { id: 'varheel', name: 'Varial Heelflip', pts: 220, f: 28, axis: 'both', turns: -1 },
        { id: 'tre', name: '360 Flip', pts: 300, f: 34, axis: 'both', turns: 1.5 },
        { id: 'hard', name: 'Hardflip', pts: 280, f: 32, axis: 'both', turns: 1.25 },
        { id: 'impossible', name: 'Impossible', pts: 260, f: 30, axis: 'wrap', turns: 1 },
        { id: 'inward', name: 'Inward Heelflip', pts: 210, f: 30, axis: 'long', turns: -1 },
        { id: 'laser', name: 'Laser Flip', pts: 340, f: 36, axis: 'both', turns: 1.5 },
        { id: 'dolphin', name: 'Dolphin Flip', pts: 300, f: 34, axis: 'both', turns: 1 },
        { id: 'hard360', name: '360 Hardflip', pts: 420, f: 40, axis: 'both', turns: 2 },
        { id: 'doublekick', name: 'Double Kickflip', pts: 420, f: 40, axis: 'long', turns: 2 },
        { id: 'doubleheel', name: 'Double Heelflip', pts: 420, f: 40, axis: 'long', turns: -2 },
        { id: 'nightmare', name: 'Nightmare Flip', pts: 480, f: 44, axis: 'both', turns: 2 }
    ],
    grab: [
        { id: 'indy', name: 'Indy', pts: 100, f: 16 }, { id: 'melon', name: 'Melon', pts: 110, f: 16 },
        { id: 'nose', name: 'Nose Grab', pts: 120, f: 16 }, { id: 'tail', name: 'Tail Grab', pts: 120, f: 16 },
        { id: 'stalefish', name: 'Stalefish', pts: 160, f: 20 }, { id: 'mute', name: 'Mute', pts: 140, f: 18 },
        { id: 'method', name: 'Method', pts: 200, f: 22 }, { id: 'japan', name: 'Japan Air', pts: 180, f: 20 },
        { id: 'christ', name: 'Christ Air', pts: 260, f: 24 }, { id: 'benihana', name: 'Benihana', pts: 180, f: 20 },
        { id: 'crossbone', name: 'Crossbone', pts: 190, f: 20 }, { id: 'rocket', name: 'Rocket Air', pts: 210, f: 22 },
        { id: 'coffin', name: 'Coffin', pts: 230, f: 22 }, { id: 'seatbelt', name: 'Seatbelt Air', pts: 240, f: 24 },
        { id: 'airwalk', name: 'Airwalk', pts: 190, f: 20 }, { id: 'sacktap', name: 'Sacktap', pts: 170, f: 18 },
        { id: 'cannonball', name: 'Cannonball', pts: 200, f: 22 }, { id: 'madonna', name: 'Madonna', pts: 240, f: 22 },
        { id: 'judo', name: 'Judo', pts: 220, f: 20 }, { id: 'wraparound', name: 'Wrap Around', pts: 210, f: 20 },
        { id: 'ollienorth', name: 'Ollie North', pts: 200, f: 20 }, { id: 'fingerflip', name: 'Fingerflip', pts: 230, f: 22 },
        { id: 'salflip360', name: '360 Sal Flip', pts: 260, f: 24 }, { id: 'soul', name: 'Soul', pts: 210, f: 20 },
        { id: 'roastbeef', name: 'Roast Beef', pts: 220, f: 20 }, { id: 'stinkbug', name: 'Stinkbug', pts: 230, f: 22 },
        { id: 'tailwhipgrab', name: 'Tailwhip Grab', pts: 250, f: 24 }, { id: 'nosebone', name: 'Nosebone', pts: 200, f: 20 },
        { id: 'crail', name: 'Crail', pts: 195, f: 20 }
    ],
    grind: [
        { id: '5050', name: '50-50', pts: 90 }, { id: '50', name: '5-0', pts: 110 }, { id: 'nose', name: 'Nosegrind', pts: 130 },
        { id: 'board', name: 'Boardslide', pts: 140 }, { id: 'lip', name: 'Lipslide', pts: 150 }, { id: 'smith', name: 'Smith', pts: 170 },
        { id: 'feeble', name: 'Feeble', pts: 170 }, { id: 'tail', name: 'Tailslide', pts: 160 }, { id: 'crook', name: 'Crooked', pts: 190 },
        { id: 'hurricane', name: 'Hurricane', pts: 210 }, { id: 'salad', name: 'Salad Grind', pts: 190 }, { id: 'suski', name: 'Suski', pts: 200 },
        { id: 'noseblunt', name: 'Noseblunt Slide', pts: 230 }, { id: 'blunt', name: 'Blunt Slide', pts: 220 },
        { id: 'overcrook', name: 'Overcrook', pts: 185 }
    ],
    manual: [{ id: 'manual', name: 'Manual', pts: 40 }, { id: 'nosemanual', name: 'Nose Manual', pts: 45 }],
    misc: [
        { id: 'boneless', name: 'Boneless', pts: 220 }, { id: 'nocomply', name: 'No Comply', pts: 180 },
        { id: 'aciddrop', name: 'Acid Drop', pts: 150 }, { id: 'spinetransfer', name: 'Spine Transfer', pts: 200 },
        { id: 'natasspin', name: 'Natas Spin', pts: 260 }, { id: 'revert', name: 'Revert', pts: 120 },
        { id: 'nosepivot', name: 'Nose Pivot', pts: 110 }, { id: 'pivot', name: 'Pivot', pts: 100 },
        { id: 'wallplant', name: 'Wallplant', pts: 150 }, { id: 'wallride', name: 'Wallride', pts: 250 },
        { id: 'backflip', name: 'Backflip', pts: 300 }, { id: 'frontflip', name: 'Front Flip', pts: 300 },
        { id: 'doublebackflip', name: 'Double Backflip', pts: 420 }, { id: 'doublefrontflip', name: 'Double Front Flip', pts: 420 },
        { id: 'roll', name: 'Roll', pts: 130 }, { id: 'doubleroll', name: 'Double Roll', pts: 220 },
        { id: 'aggrokick', name: 'Aggro Kick', pts: 90 }, { id: 'footplant', name: 'Footplant', pts: 160 },
        { id: 'bankdrop', name: 'Bank Drop', pts: 120 }, { id: 'freakout', name: 'Freak Out', pts: 60 },
        { id: 'hold', name: 'Hold', pts: 40 }, { id: 'endless', name: 'Endless', pts: 140 },
        { id: 'pedprops', name: 'Ped Props', pts: 80 }, { id: 'pedknockdown', name: 'Ped Knockdown', pts: 100 }
    ],
    lip: [
        { id: 'nosestall', name: 'Nosestall', pts: 220 }, { id: 'gymnastplant', name: 'Gymnast Plant', pts: 260 },
        { id: 'eggplant', name: 'Eggplant', pts: 240 }, { id: 'axlestall', name: 'Axle Stall', pts: 200 },
        { id: 'muteinvert', name: 'Mute Invert', pts: 300 }, { id: 'handplant', name: 'Handplant', pts: 280 },
        { id: 'rocknroll', name: '180 BS Rock N Roll', pts: 250 }, { id: 'disaster', name: 'Disaster', pts: 320 }
    ],
    flatland: [
        { id: 'halfcabimpossible', name: 'Half Cab Impossible', pts: 300 }, { id: 'pogo', name: 'Pogo', pts: 150 },
        { id: 'handstand', name: 'Handstand', pts: 200 }, { id: 'casper', name: 'Casper', pts: 220 },
        { id: 'truckstand', name: 'Truckstand', pts: 180 }, { id: 'switchfootpogo', name: 'Switchfoot Pogo', pts: 200 },
        { id: 'anticasper', name: 'Anticasper', pts: 260 }, { id: 'torail', name: 'To Rail', pts: 210 },
        { id: 'fingerflip180', name: 'Finger Flip 180', pts: 240 }, { id: 'handflip', name: 'Handflip', pts: 280 }
    ],
    touch: [
        { id: 'bottomtouch', name: 'Bottom Touch Special', pts: 250 },
        { id: 'middletouch', name: 'Middle Touch Special', pts: 300 },
        { id: 'toptouch', name: 'Top Touch Special', pts: 350 }
    ],
    spin: [{ deg: 180, name: '180', pts: 60 }, { deg: 360, name: '360', pts: 140 }, { deg: 540, name: '540', pts: 260 }, { deg: 720, name: '720', pts: 440 }, { deg: 900, name: '900', pts: 700 }, { deg: 1080, name: '1080', pts: 1050 }, { deg: 1260, name: '1260', pts: 1500 }],
    specialMoves: [
        { id: 'mctwist', name: 'McTwist', pts: 600, f: 42, axis: 'both', turns: 1 },
        { id: 'christair', name: 'Christ Air', pts: 650, f: 36, axis: 'long', turns: 1 },
        { id: 'the900', name: 'The 900', pts: 900, f: 54, axis: 'wrap', turns: 2.5 },
        { id: 'frontflip', name: 'Front Flip', pts: 700, f: 44, axis: 'flat', turns: -1 }
    ],
    special: { fill: 1000, mult: 2, note: 'A full meter makes every trick worth double and unlocks V special moves.' }
};
const SKIN = ['#f1c27d', '#e0ac69', '#c68642', '#8d5524', '#5b3a1e', '#ffdbac', '#d9a066', '#a86b3c'];
const HAIR = ['#161616', '#4a2f1a', '#8a5a2b', '#d9b35a', '#b33a3a', '#3a5a8a', '#e8e8e8', '#6a3a8a'];
const TOPS = ['#f5c542', '#e84a8a', '#4ae8ff', '#4ae87a', '#ff8a42', '#c07aff', '#f7f1dc', '#3b6ea8', '#d94a4a', '#222733'];
const PANTS = ['#35507a', '#1d2638', '#6b4a2b', '#2d5c46', '#6b2d4a', '#4a4a52', '#b8a06a', '#7a3a2a', '#2b4f6b', '#222'];
const BOOTS = ['#1b1b1b', '#f2f2f2', '#7a3a22', '#2a4a7a', '#d94a4a', '#4a7a3a', '#8a6a2a', '#333', '#bdbdbd', '#5a2a7a'];
const LOOKS = {
    xgames: { sky0: '#172442', sky1: '#ff8b5c', sun: '#ffe6a0', cloud: 'rgba(255,236,214,.42)', ground: '#6f7684', ground2: '#4d5360', rail: '#d9e6ff', accent: '#ffd24a', city: '#252e46', night: 0 },
    sunset: { sky0: '#3b1f52', sky1: '#ff9a55', sun: '#fff0a0', cloud: 'rgba(255,214,190,.38)', ground: '#765a55', ground2: '#493d45', rail: '#ffd9a0', accent: '#ffca58', city: '#2e1f35', night: 0 },
    night: { sky0: '#050b1b', sky1: '#263e68', sun: '#e8f2ff', cloud: 'rgba(155,180,225,.18)', ground: '#3b4658', ground2: '#242c3a', rail: '#b8e8ff', accent: '#72f0ff', city: '#121a2b', night: 1 },
    classic: { sky0: '#6db8e8', sky1: '#d6ecff', sun: '#fff6ca', cloud: 'rgba(255,255,255,.62)', ground: '#a5a5a5', ground2: '#7b7b7b', rail: '#f2f2f2', accent: '#f5c542', city: '#8b95a3', night: 0 }
};
Sk.LOOKS = LOOKS;
Sk.SKIN = SKIN; Sk.HAIR = HAIR; Sk.TOPS = TOPS; Sk.PANTS = PANTS; Sk.BOOTS = BOOTS;

function colors(C) {
    return { skin: SKIN[((C.skin | 0) % 8 + 8) % 8], hair: HAIR[((C.hairc | 0) % 8 + 8) % 8], hairStyle: ((C.hair | 0) % 8 + 8) % 8, top: TOPS[((C.top | 0) % 10 + 10) % 10], pants: PANTS[((C.pants | 0) % 10 + 10) % 10], boots: BOOTS[((C.boots | 0) % 10 + 10) % 10], deck: C.color || '#f5c542', accent: C.color2 || '#4ae8ff' };
}
Sk.colors = colors;

/* ---------------------------------------------------------------- parks. A spot is the piece list, run length and goals the 3D course generator reads. */
Sk.SPOTS = [
    { name: 'Parking Lot', length: 2600, seconds: 120, pieces: ['flat 200', 'rail 140', 'flat 120', 'box 90', 'flat 100', 'gap 60', 'flat 160', 'qp 90', 'flat 80', 'ledge 160', 'flat 140', 'funbox 200', 'flat 160', 'rail 160', 'flat 120', 'qp 90'], goals: [{ k: 'score', n: 4000, t: 'Score 4,000' }, { k: 'letters', n: 5, t: 'Spell S-K-A-T-E' }, { k: 'gaps', n: 1, t: 'Clear the gap' }] },
    { name: 'Skate Park', length: 3400, seconds: 120, pieces: ['flat 200', 'qp 100', 'bowl 220', 'qp 100', 'flat 120', 'rail 200', 'flat 80', 'funbox 220', 'flat 100', 'gap 80', 'ledge 220', 'flat 100', 'bowl 260', 'flat 100', 'rail 220', 'flat 140'], goals: [{ k: 'score', n: 9000, t: 'Score 9,000' }, { k: 'combo', n: 6, t: 'A 6-move combo' }, { k: 'letters', n: 5, t: 'Spell S-K-A-T-E' }, { k: 'grinds', n: 5, t: 'Five grinds' }] },
    { name: 'Downtown', length: 4200, seconds: 150, pieces: ['flat 220', 'rail 220', 'gap 70', 'ledge 240', 'down 140', 'flat 140', 'box 120', 'rail 260', 'gap 74', 'funbox 240', 'flat 120', 'ledge 300', 'qp 110', 'flat 100', 'rail 300', 'flat 160', 'gap 78', 'flat 200'], goals: [{ k: 'score', n: 16000, t: 'Score 16,000' }, { k: 'combo', n: 9, t: 'A 9-move combo' }, { k: 'gaps', n: 3, t: 'Clear three gaps' }, { k: 'letters', n: 5, t: 'Spell S-K-A-T-E' }] }
];
const PEG = [['5050', 'Double Peg', 90], ['50', 'Feeble', 120], ['nose', 'Toothpick', 150], ['board', 'Sprocket', 140], ['lip', 'Icepick', 170], ['smith', 'Smith', 170], ['feeble', 'Crooked', 180], ['tail', 'Luc-E', 190], ['crook', 'Pegless Crook', 200]];
Sk.SPORTS = {
    skate: { name: 'Skateboarding', rider: 'board' },
    snow: { name: 'Snowboarding', rider: 'snowboard', physics: { push: .06, friction: .0015, maxSpeed: 6.2, gravity: .21, ollie: 5.4, bailTime: 80, balance: .9, color: '#bfe8ff', color2: '#ff8a4a', look: 'night' },
        tricks: { flip: [{ id: 'rodeo', name: 'Rodeo', pts: 220, f: 34, axis: 'both', turns: 1.5 }, { id: 'backflip', name: 'Backflip', pts: 320, f: 40, axis: 'flat', turns: 1 }, { id: 'frontflip', name: 'Front Flip', pts: 320, f: 40, axis: 'flat', turns: -1 }, { id: 'cork', name: 'Cork', pts: 260, f: 32, axis: 'both', turns: 1 }, { id: 'misty', name: 'Misty', pts: 300, f: 36, axis: 'both', turns: 1.25 }, { id: 'tamedog', name: 'Tame Dog', pts: 200, f: 30, axis: 'long', turns: .75 }, { id: 'sloth', name: 'Sloth Roll', pts: 180, f: 28, axis: 'long', turns: .5 }, { id: 'rocketair', name: 'Rocket Air', pts: 240, f: 30, axis: 'flat', turns: .5 }],
            grab: [{ id: 'indy', name: 'Indy', pts: 110, f: 16 }, { id: 'melon', name: 'Melon', pts: 120, f: 16 }, { id: 'nose', name: 'Nose Grab', pts: 130, f: 16 }, { id: 'tail', name: 'Tail Grab', pts: 130, f: 16 }, { id: 'stalefish', name: 'Stalefish', pts: 170, f: 20 }, { id: 'mute', name: 'Mute', pts: 150, f: 18 }, { id: 'method', name: 'Method', pts: 220, f: 22 }, { id: 'japan', name: 'Japan Air', pts: 200, f: 20 }, { id: 'truck', name: 'Truck Driver', pts: 240, f: 22 }],
            grind: [{ id: '5050', name: '50-50', pts: 100 }, { id: '50', name: 'Tail Press', pts: 130 }, { id: 'nose', name: 'Nose Press', pts: 130 }, { id: 'board', name: 'Boardslide', pts: 150 }, { id: 'lip', name: 'Lipslide', pts: 160 }, { id: 'smith', name: 'Bluntslide', pts: 180 }, { id: 'feeble', name: 'Backside Slide', pts: 170 }, { id: 'tail', name: 'Tailslide', pts: 170 }, { id: 'crook', name: 'Nosepress Slide', pts: 190 }],
            manual: [{ id: 'manual', name: 'Tail Press', pts: 30 }, { id: 'nosemanual', name: 'Nose Press', pts: 35 }], spin: [{ deg: 180, name: '180', pts: 70 }, { deg: 360, name: '360', pts: 160 }, { deg: 540, name: '540', pts: 300 }, { deg: 720, name: '720', pts: 520 }, { deg: 900, name: '900', pts: 800 }, { deg: 1080, name: '1080', pts: 1200 }, { deg: 1260, name: '1260', pts: 1800 }], special: { fill: 1200, mult: 2, note: 'Boost meter: a full meter makes grabs and flips double.' } },
        spots: [{ name: 'Big Air', length: 3000, seconds: 90, pieces: ['flat 160', 'down 200', 'flat 80', 'gap 90', 'down 220', 'qp 120', 'flat 100', 'gap 100', 'down 200', 'flat 120'], goals: [{ k: 'score', n: 5000, t: 'Score 5,000' }, { k: 'combo', n: 3, t: 'Land a 3-trick combo' }] },
            { name: 'Half Pipe', length: 3200, seconds: 90, pieces: ['flat 160', 'qp 100', 'bowl 240', 'qp 100', 'bowl 240', 'qp 100', 'bowl 240', 'qp 100', 'flat 120'], goals: [{ k: 'score', n: 8000, t: 'Score 8,000' }, { k: 'combo', n: 4, t: 'Land a 4-trick combo' }] },
            { name: 'Slope Style', length: 4200, seconds: 120, pieces: ['flat 160', 'rail 200', 'down 140', 'box 120', 'gap 90', 'down 160', 'rail 240', 'funbox 200', 'gap 110', 'down 140', 'ledge 220', 'qp 110', 'rail 260', 'flat 140'], goals: [{ k: 'score', n: 14000, t: 'Score 14,000' }, { k: 'grinds', n: 5, t: 'Grind 5 rails' }, { k: 'letters', n: 5, t: 'Collect S-K-A-T-E' }] }] },
    bmx: { name: 'BMX', rider: 'bike', physics: { push: .075, friction: .005, maxSpeed: 3.8, gravity: .23, ollie: 4.2, bailTime: 75, balance: 1.05, color: '#ffb23a', color2: '#4ae8ff', look: 'xgames' },
        tricks: { flip: [{ id: 'tailwhip', name: 'Tailwhip', pts: 160, f: 28, axis: 'flat', turns: 1 }, { id: 'barspin', name: 'Barspin', pts: 150, f: 24, axis: 'flat', turns: 1 }, { id: 'xup', name: 'X-Up', pts: 130, f: 22, axis: 'flat', turns: .5 }, { id: 'turndown', name: 'Turndown', pts: 240, f: 30, axis: 'both', turns: .75 }, { id: 'candybar', name: 'Candy Bar', pts: 260, f: 32, axis: 'both', turns: 1 }, { id: 'flair', name: 'Flair', pts: 360, f: 42, axis: 'flat', turns: 1 }, { id: 'backflip', name: 'Backflip', pts: 340, f: 40, axis: 'flat', turns: 1 }, { id: 'decade', name: 'Decade', pts: 280, f: 34, axis: 'both', turns: 1 }, { id: 'tailwhipbf', name: 'Tailwhip Backflip', pts: 520, f: 48, axis: 'both', turns: 2 }],
            grab: [{ id: 'nohand', name: 'No Hander', pts: 110, f: 16 }, { id: 'nofoot', name: 'No Footer', pts: 120, f: 16 }, { id: 'seatgrab', name: 'Seat Grab', pts: 130, f: 16 }, { id: 'onefoot', name: 'One Footer', pts: 100, f: 14 }, { id: 'superman', name: 'Superman', pts: 190, f: 22 }, { id: 'supermanindian', name: 'Superman Indian', pts: 230, f: 24 }, { id: 'cancan', name: 'Can-Can', pts: 150, f: 18 }, { id: 'rocketair', name: 'Rocket Air', pts: 170, f: 20 }, { id: 'suicide', name: 'Suicide No Hander', pts: 260, f: 24 }],
            grind: PEG.map(g => ({ id: g[0], name: g[1], pts: g[2] })), manual: [{ id: 'manual', name: 'Manual', pts: 45 }, { id: 'nosemanual', name: 'Nose Wheelie', pts: 50 }],
            spin: [{ deg: 180, name: '180', pts: 60 }, { deg: 360, name: '360', pts: 140 }, { deg: 540, name: '540', pts: 260 }, { deg: 720, name: '720', pts: 440 }, { deg: 900, name: '900', pts: 700 }], special: { fill: 1000, mult: 2, note: 'A full special meter doubles bar tricks and flips.' } },
        spots: [{ name: 'Street', length: 3600, seconds: 120, pieces: ['flat 200', 'rail 180', 'flat 100', 'box 100', 'gap 70', 'flat 140', 'ledge 200', 'qp 100', 'flat 100', 'rail 220', 'funbox 200', 'flat 140'], goals: [{ k: 'score', n: 6000, t: 'Score 6,000' }, { k: 'grinds', n: 4, t: 'Peg grind 4 rails' }] },
            { name: 'Dirt', length: 3800, seconds: 120, pieces: ['flat 200', 'gap 80', 'flat 100', 'gap 100', 'down 120', 'gap 90', 'flat 100', 'gap 110', 'qp 100', 'gap 80', 'flat 100', 'gap 110', 'flat 140'], goals: [{ k: 'score', n: 8000, t: 'Score 8,000' }, { k: 'gaps', n: 4, t: 'Clear 4 gaps' }] },
            { name: 'Vert', length: 3400, seconds: 120, pieces: ['flat 180', 'qp 100', 'bowl 260', 'qp 100', 'bowl 260', 'qp 100', 'flat 120'], goals: [{ k: 'score', n: 12000, t: 'Score 12,000' }, { k: 'combo', n: 4, t: 'Land a 4-trick combo' }] }] }
};
Sk.DEFAULTS = {
    title: 'X Games: Street Session', sport: 'skate', spot: 0, seed: 3, seconds: 0,
    push: .09, maxSpeed: 4.2, gravity: .24, ollie: 4.6, friction: .006, bailTime: 70, balance: 1,
    pushPower: 1, pushRate: 14, spinSpeed: 1, airControl: 1, landWindow: 1, trickSpeed: 1,
    look: 'xgames', sky0: '#172442', sky1: '#ff8b5c', ground: '#6f7684', rail: '#d9e6ff', accent: '#ffd24a',
    color: '#f5c542', color2: '#4ae8ff', goalScore: 0,
    sex: 0, skin: 2, hair: 0, hairc: 1, eyes: 1, beard: 0, top: 1, pants: 2, boots: 4, skaterHeight: 1, skaterBuild: 1,
    tricks: null
};
    return Sk; })();

    /* ---------------------------------------------------------------- skate 3D: the PC/studio skate engine.
     * This is the 3D replacement for the old side-view NRSkate engine, built on the same NR3D software renderer and
     * NRAnim rig as the ICW / Jabroni Hawk engine. The trick book, sports and park data stay in Sk so projects keep
     * their saved names, points and custom moves; the play field is a real third-person 3D course.
     *
     * Controls: Up/W push, Left/Right steer, Down brake, hold Z then release to ollie, X flip in the air,
     * C grab (near a rail it grinds), V fires a full-meter special. */
    const Sk3 = (function () {
'use strict';
const N3 = (typeof require !== 'undefined' && typeof module !== 'undefined') ? require('./nr3d.js') : root.NR3D;
const AN = (typeof require !== 'undefined' && typeof module !== 'undefined') ? require('./nranim.js') : root.NRAnim;
const S3 = {}, W = 320, H = 240;
const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
const deep = o => JSON.parse(JSON.stringify(o));
const rng = seed => { let s = (seed >>> 0) || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };
S3.TRICKS = Sk.TRICKS; S3.SPOTS = Sk.SPOTS; S3.SPORTS = Sk.SPORTS; S3.LOOKS = Sk.LOOKS;
S3.SKIN = Sk.SKIN; S3.HAIR = Sk.HAIR; S3.TOPS = Sk.TOPS; S3.PANTS = Sk.PANTS; S3.BOOTS = Sk.BOOTS;
S3.colors = Sk.colors;
S3.DEFAULTS = Object.assign({}, Sk.DEFAULTS, { camera: 'third', courseWidth: 13, cameraDistance: 6.5, cameraHeight: 2.9, seconds: 120, campaign: '', level: 0, coachOn: false, storyOn: true });
/* The four-level Glorified Crew campaign. Each level is a real 3D course: the pieces below feed the same
 * course generator as the stock parks, and the look/props/goals/story make each place read as itself. */
S3.GLORIFIED = [
    { id: 'home', name: 'NORTH CALDWELL', subtitle: 'The house, the pool, the backyard', seconds: 150,
      look: { sky0: '#68a4e2', sky1: '#ece0be', ground: '#5e7e4a', rail: '#d8d2c2', accent: '#ffd24a' },
      pieces: ['flat 200', 'rail 140', 'ledge 140', 'gap 90', 'box 110', 'qp 140', 'rail 130', 'down 80'],
      props: [{ kind: 'house', x: 9, z: 24, col: '#d9c8a6' }, { kind: 'pool', x: -6, z: 43, col: '#3f8fbf' }, { kind: 'grill', x: 12, z: 58, col: '#8f2e2e' }, { kind: 'fence', x: -9, z: 70, col: '#ddd6c2' }],
      gab: [{ x: 2.2, z: 19, y: 1.1 }, { x: -2.6, z: 31, y: 1.4 }, { x: -4, z: 43, y: 1.2 }, { x: 4.5, z: 56, y: 1.2 }, { x: 0, z: 72, y: 1.1 }, { x: 3, z: 84, y: 1.3 }],
      npcs: [{ x: -3, z: 13, who: 'CHRISTOPHER', col: '#d9a441' }],
      goals: [{ k: 'gab', n: 5, t: 'Collect 5 gabagool' }, { k: 'score', n: 1800, t: 'Score 1,800' }, { k: 'grinds', n: 1, t: 'Grind the clothesline' }],
      story: {
        intro: [{ who: 'Christopher', text: "Tony! The pork store's short on gabagool, and the guys say you're out front doing kickflips." }, { who: 'Tony', text: "I'm not doing kickflips, Chrissy. I'm conducting a family meeting. On a skateboard." }, { who: 'Christopher', text: 'The ducks are in the pool again. Also, I wrote a screenplay about a crew that settles everything with skate challenges.' }, { who: 'Tony', text: "Everybody's got a screenplay. Get the gabagool. And tell Paulie the pool is not a marinade." }],
        outro: [{ who: 'Paulie', text: "Tone, the gabagool's moving. The psychic says it's cursed." }, { who: 'Tony', text: "The gabagool's got a best-before date, Paulie. Meet me at the store." }]
      } },
    { id: 'pork', name: "SATRIALE'S", subtitle: 'Pork store, sidewalk, loading dock', seconds: 150,
      look: { sky0: '#78a2ca', sky1: '#f2d6b2', ground: '#847e70', rail: '#ded6c6', accent: '#ff8a4a' },
      pieces: ['flat 170', 'box 100', 'rail 140', 'gap 90', 'ledge 120', 'qp 140', 'funbox 100', 'gap 80'],
      props: [{ kind: 'shop', x: 9, z: 24, col: '#b04a3a' }, { kind: 'truck', x: -7, z: 43, col: '#d8d8d0' }, { kind: 'counter', x: 4, z: 52, col: '#c8c8c0' }, { kind: 'dumpster', x: -8, z: 66, col: '#3f6a4a' }],
      gab: [{ x: 0, z: 18, y: 1.2 }, { x: 3, z: 30, y: 1.2 }, { x: -3.5, z: 44, y: 1.6 }, { x: 2.5, z: 57, y: 2.1 }, { x: -2, z: 71, y: 1.2 }, { x: 4, z: 86, y: 1.3 }],
      npcs: [{ x: 3.4, z: 15, who: 'PAULIE', col: '#c9b27a' }, { x: -3.8, z: 34, who: 'VITO', col: '#8fb3d9' }],
      goals: [{ k: 'gab', n: 6, t: 'Collect 6 gabagool' }, { k: 'score', n: 3000, t: 'Score 3,000' }, { k: 'gaps', n: 1, t: 'Clear a gap' }],
      story: {
        intro: [{ who: 'Paulie', text: "Gabagool's flying off the shelf. Literally. You gonna skate it back?" }, { who: 'Tony', text: "I'm the boss. I delegate the skating." }, { who: 'Vito', text: "The truck's parked out front. If anybody asks, the gabagool is construction material." }, { who: 'Tony', text: "That's what I said." }],
        outro: [{ who: 'Junior', text: "I hear you're jumping over dancers now. In my day we settled things with a walker and a good lawyer." }, { who: 'Tony', text: "Junior, it's a skate challenge. It's basically a committee meeting with wheels." }]
      } },
    { id: 'bing', name: 'BADA BING', subtitle: 'Stage, bar, parking lot, bad decisions', seconds: 180,
      look: { sky0: '#120a1e', sky1: '#6a2440', ground: '#3a3442', rail: '#ff5ac8', accent: '#ffd24a' },
      pieces: ['flat 160', 'qp 160', 'rail 120', 'box 110', 'gap 100', 'ledge 130', 'gap 90'],
      props: [{ kind: 'club', x: 9, z: 24, col: '#7a3a8a' }, { kind: 'pole', x: -6, z: 42, col: '#d8c8a8' }, { kind: 'booth', x: 8, z: 55, col: '#35182a' }, { kind: 'bar', x: -9, z: 30, col: '#3a1c28' }],
      gab: [{ x: -2, z: 20, y: 1.2 }, { x: 3, z: 33, y: 1.5 }, { x: -4, z: 47, y: 1.2 }, { x: 4, z: 60, y: 2.2 }, { x: 0, z: 74, y: 1.2 }, { x: -3, z: 88, y: 1.3 }],
      hoors: [{ x: -2.4, z: 48, name: 'HOOR 1' }, { x: 0, z: 53, name: 'HOOR 2' }, { x: 2.4, z: 58, name: 'HOOR 3' }],
      npcs: [{ x: 4, z: 14, who: 'CHRISTOPHER', col: '#d9a441' }],
      shooter: { x: -4.2, z: 82, name: 'CRACK HO', after: 2 },
      goals: [{ k: 'hoors', n: 3, t: 'Kickflip over 3 hoors' }, { k: 'gab', n: 6, t: 'Collect 6 gabagool' }, { k: 'score', n: 4500, t: 'Score 4,500' }],
      story: {
        intro: [{ who: 'Christopher', text: "Tony, the Bing's got a problem. Somebody's been shooting at the customers." }, { who: 'Tony', text: 'So? Charge them extra.' }, { who: 'Christopher', text: "Also, the girls want hazard pay. And the crack ho by the dumpster says you owe her twenty." }, { who: 'Tony', text: "I owe everybody twenty. Get the gabagool and try not to get shot before the chorus." }],
        outro: [{ who: 'Vito', text: 'The trucks are ready. The construction yard is quiet. Too quiet.' }, { who: 'Tony', text: "It's a construction yard, Vito. Quiet is the sound of nobody working." }]
      } },
    { id: 'yard', name: 'WASTE MANAGEMENT', subtitle: 'Construction yard, trucks, final score', seconds: 180,
      look: { sky0: '#4a4a6c', sky1: '#e89a68', ground: '#70563e', rail: '#d8a848', accent: '#ffd24a' },
      pieces: ['flat 150', 'gap 100', 'box 120', 'rail 140', 'gap 100', 'qp 160', 'ledge 120', 'down 100'],
      props: [{ kind: 'site', x: 9, z: 24, col: '#c8a04a' }, { kind: 'truck', x: -7, z: 40, col: '#3a7a3a' }, { kind: 'truck', x: 7, z: 62, col: '#2f5a3c' }, { kind: 'crane', x: 0, z: 78, col: '#d8a848' }, { kind: 'trailer', x: -10, z: 92, col: '#8c7a5e' }],
      gab: [{ x: 2, z: 19, y: 1.2 }, { x: -3, z: 33, y: 1.5 }, { x: 4, z: 46, y: 2.0 }, { x: -4, z: 61, y: 2.3 }, { x: 0, z: 77, y: 3.4 }, { x: 3, z: 91, y: 1.3 }, { x: -3, z: 104, y: 1.2 }, { x: 2, z: 116, y: 1.2 }],
      npcs: [{ x: -4, z: 14, who: 'JUNIOR', col: '#b7b7b7' }, { x: 5, z: 48, who: 'VITO', col: '#8fb3d9' }],
      shooter: { x: 5.2, z: 96, name: 'CRACK HO', after: 0 },
      goals: [{ k: 'gab', n: 8, t: 'Collect 8 gabagool' }, { k: 'score', n: 7000, t: 'Score 7,000' }, { k: 'grinds', n: 3, t: 'Grind 3 pipes' }],
      story: {
        intro: [{ who: 'Junior', text: "This is a construction site, not a skate park. I'm the boss of this family." }, { who: 'Tony', text: "You're the boss of a glorified crew, Junior. And this is a diversified portfolio." }, { who: 'Vito', text: 'The trucks are for waste management.' }, { who: 'Tony', text: "That's what I said. Now somebody get the gabagool before the crack ho finds the crane." }],
        outro: [{ who: 'Tony', text: "Four neighborhoods. One board. A whole lot of gabagool. And a family that's little more than a glorified crew." }, { who: 'Christopher', text: "That's the ending of my screenplay." }, { who: 'Tony', text: "It's the ending of every family meeting, Chrissy. Now somebody clean the pool." }]
      } }
];
S3.CAMPAIGN = S3.GLORIFIED;
/* The seven cards the DS bottom screen shows. key = desktop key, ds = DS button; combo/hint can be edited per project. */
S3.COACH = [
    { id: 'ollie', key: 'Z', ds: 'A', name: 'Ollie', combo: 'HOLD Z, RELEASE', hint: 'Hold Z to crouch, let go to pop' },
    { id: 'kickflip', key: 'X', ds: 'B', name: 'Kickflip', combo: 'IN AIR, X', hint: 'Press X in the air; X again chains' },
    { id: 'grab', key: 'C', ds: 'Y', name: 'Grab', combo: 'IN AIR, C', hint: 'Hold C while airborne' },
    { id: 'grind', key: 'C', ds: 'X', name: 'Grind', combo: 'NEAR RAIL, C', hint: 'Near a rail or ledge, press C' },
    { id: 'manual', key: 'X', ds: 'L', name: 'Manual', combo: 'ON GROUND, X', hint: 'Tap X on the ground, balance with arrows' },
    { id: 'spin', key: '← →', ds: 'D-PAD', name: 'Spin', combo: 'AIR, LEFT/RIGHT', hint: 'Left/Right in the air; land straight' },
    { id: 'special', key: 'V', ds: 'B+Y', name: 'Special', combo: 'FULL METER, V', hint: 'Fill the meter, then V in the air' }
];
function coachOf(over) {
    const base = deep(S3.COACH); if (!Array.isArray(over) || !over.length) return base;
    return base.map((c, i) => Object.assign(c, over[i] || {}));
}
function mergeTricks(base, over) {
    const out = deep(base || Sk.TRICKS);
    if (!over) return out;
    for (const k of ['flip', 'grab', 'grind', 'manual', 'spin', 'specialMoves', 'misc', 'lip', 'flatland', 'touch']) if (Array.isArray(over[k]) && over[k].length) out[k] = over[k].map(t => Object.assign({}, t));
    if (over.special) out.special = Object.assign({}, out.special, over.special);
    return out;
}
/* the DS 3D park pieces become a real 3D course: a centre lane of ramps, rails, ledges and gaps between buildings */
function course(spot, seed, width) {
    const r = rng(seed), cw = clamp(+width || 13, 9, 21), edge = cw / 2 - .2, inner = Math.max(1.8, edge - 3.9);
    const rails = [], boxes = [], gaps = [], letters = [], ramps = [], city = [], lamps = [], props = [];
    let z = 8, side = 1;
    const ACC = ['#ffd24a', '#4ae8ff', '#ff6ab0', '#7dff9a'];
    (spot.pieces || []).forEach(p => {
        const [t, ns] = String(p).split(' '), n = Math.max(14, +ns / 12), z0 = z, z1 = z + n;
        if (t === 'rail') { rails.push({ x: side * 2.2, z0: z0 + 4, z1: z1 - 4, y: .62, kind: 'rail' }); side *= -1; }
        else if (t === 'ledge') { boxes.push({ x0: -3.4, x1: 3.4, z0, z1, y: .48, kind: 'ledge' }); rails.push({ x: 3.4, z0: z0 + 2, z1: z1 - 2, y: .48, kind: 'ledge' }); }
        else if (t === 'box' || t === 'funbox') { const top = t === 'funbox' ? 1.25 : .75; boxes.push({ x0: -3.8, x1: 3.8, z0, z1, y: top, kind: t }); rails.push({ x: 3.8, z0: z0 + 3, z1: z1 - 3, y: top, kind: 'ledge' }); }
        else if (t === 'qp' || t === 'bowl') {
            /* a THPS vert ramp across the lane: ride straight at it and the transition carries you up to the lip,
               you launch, trick in the air, and come back down the matching transition behind it. This used to be
               two narrow strips at the sides of the lane that rose along the run, so holding Up never reached one
               and the only air was a fly-off the end of a strip onto the flat. */
            const h = t === 'bowl' ? 1.7 : 2.2, mid = (z0 + z1) / 2;
            ramps.push({ x0: -edge, x1: edge, z0, z1: mid, h0: 0, h1: h, kind: t });   /* up the transition to the lip */
            ramps.push({ x0: -edge, x1: edge, z0: mid, z1, h0: h, h1: 0, kind: t });   /* the transition you land back on */
        }
        else if (t === 'down') { ramps.push({ x0: -edge, x1: edge, z0, z1, h0: 2.6, h1: 0, kind: 'down' }); }
        /* a gap you can actually clear: 2.2 m of pit, well inside a full-speed ollie, with run-out either side.
           The old pit was the whole piece minus 4 m (10 m for a 'gap 90'), so the course past it was unreachable. */
        else if (t === 'gap') { gaps.push({ x0: -3.8, x1: 3.8, z0: z0 + 3, z1: Math.min(z1 - 2, z0 + 5.0), name: ['Dumpster', 'Stairs', 'Fountain', 'Bus Stop', 'Hydrant'][gaps.length % 5], done: false }); }
        z = z1;
    });
    /* a readable warm-up: one rail and one ledge in view from the start line, before the generated pieces */
    if (!rails.some(r => r.z0 < 22)) rails.push({ x: -2.8, z0: 15, z1: 24, y: .58, kind: 'rail' });
    if (!boxes.some(b => b.z0 < 38)) boxes.push({ x0: -2.2, x1: 2.2, z0: 32, z1: 37, y: .5, kind: 'ledge' });
    /* the run is as long as the pieces that were actually built (plus a short run-out). It used to be a flat 220 m
       for every spot, so on the shorter parks the letters, the gabagool, the end of the course and the finish were
       past the last piece and could never be reached. */
    const len = Math.max(60, z + 6);
    const names = 'SKATE';
    for (let i = 0; i < 5; i++) letters.push({ x: Math.sin(i * 2.1) * 3.4, z: 24 + (len - 40) * (i + .5) / 5, y: 1.5, ch: names[i], got: false });
    for (let bz = -10; bz < len + 20;) { const d = 8 + r() * 12, h = 5 + r() * 16, w = 7 + r() * 9, ox = edge + 3 + w / 2; city.push({ x: -ox, z: bz, w, d, h, col: r() < .5 ? '#6d6a63' : '#7a7168', win: r() < .7 }); city.push({ x: ox, z: bz + 3, w, d, h: Math.max(4, h * (.7 + r() * .5)), col: r() < .5 ? '#5f6268' : '#736a60', win: r() < .7 }); bz += d + 2; }
    for (let lz = 16; lz < len; lz += 34) lamps.push({ x: side * (edge + 1), z: lz, h: 4.2 });
    /* a few course props that make the four levels read as places, not an empty test plane */
    if (/House|Neighborhood|Soprano/i.test(spot.name)) props.push({ kind: 'house', x: 8, z: 28, col: '#c8b08a' }, { kind: 'pool', x: -7, z: 44, col: '#4ab8ff' });
    if (/Pork|Store|Satriale/i.test(spot.name)) props.push({ kind: 'shop', x: 8, z: 26, col: '#b04a3a' }, { kind: 'truck', x: -7, z: 48, col: '#d8d8d0' });
    if (/Bada|Bing|Club/i.test(spot.name)) props.push({ kind: 'club', x: 8, z: 26, col: '#7a3a8a' }, { kind: 'pole', x: -7, z: 52, col: '#c8c8d8' });
    if (/Construction|Waste/i.test(spot.name)) props.push({ kind: 'site', x: 8, z: 26, col: '#c8a04a' }, { kind: 'truck', x: -7, z: 50, col: '#3a7a3a' });
    if (Array.isArray(spot.props)) props.push(...deep(spot.props));
    const gab = (spot.gab || []).map((g, i) => ({ x: g.x, z: g.z, y: g.y || 1.2, got: false, spin: i * 1.7 }));
    const hoors = (spot.hoors || []).map((h, i) => ({ x: h.x, z: h.z, y: 0, name: h.name || 'HOOR ' + (i + 1), got: false, sway: i * 2.1 }));
    const npcs = (spot.npcs || []).map((n, i) => ({ x: n.x, z: n.z, who: n.who, col: n.col || '#c9b27a', yaw: n.yaw || 0, sway: i * 1.9 }));
    const shooter = spot.shooter ? Object.assign({ x: 0, z: 60, name: 'CRACK HO', after: 0, y: 0 }, spot.shooter) : null;
    return { len, rails, boxes, gaps, letters, ramps, city, lamps, props, gab, hoors, npcs, shooter, story: spot.story || null, subtitle: spot.subtitle || '', width: cw, GY: 0, ACC };
}
S3.course = course;
function groundAt(P, x, z) {
    for (const g of P.gaps) if (x > g.x0 && x < g.x1 && z > g.z0 && z < g.z1) return -999;
    let y = 0;
    for (const b of P.boxes) if (x > b.x0 && x < b.x1 && z > b.z0 && z < b.z1) y = Math.max(y, b.y);
    for (const r of P.ramps) if (x > r.x0 && x < r.x1 && z > r.z0 && z < r.z1) y = Math.max(y, r.h0 + (r.h1 - r.h0) * clamp((z - r.z0) / Math.max(.01, r.z1 - r.z0), 0, 1));
    return y;
}
S3.groundAt = groundAt;
/* the ramp under a point (highest one first): the step code uses it to follow a transition and to launch off the lip */
function rampAt(P, x, z) {
    let best = null;
    for (const r of P.ramps) if (x > r.x0 && x < r.x1 && z > r.z0 && z < r.z1) {
        const y = r.h0 + (r.h1 - r.h0) * clamp((z - r.z0) / Math.max(.01, r.z1 - r.z0), 0, 1);
        if (!best || y > best.y) best = { y: y, ramp: r };
    }
    return best;
}
S3.rampAt = rampAt;
S3.create = (cfg, o = {}) => {
    const SP = Sk.SPORTS[(cfg && cfg.sport) || 'skate'] || Sk.SPORTS.skate;
    const C = Object.assign({}, S3.DEFAULTS, SP.physics || {}, cfg);
    const campaign = C.campaign === 'glorified' || C.campaign === true;
    if (campaign && (!cfg || !cfg.title || /skate session|x games/i.test(cfg.title))) C.title = 'GLORIFIED CREW';
    const spots = campaign ? S3.GLORIFIED : (SP.spots || Sk.SPOTS);
    const spotI = campaign ? clamp(C.level | 0, 0, S3.GLORIFIED.length - 1) : (C.spot | 0) % spots.length;
    const spot = spots[spotI] || spots[0], P = course(spot, (C.seed || 3) + (o.seed || 0), C.courseWidth);
    P.story = (C.storyLevels && C.storyLevels[spotI]) || P.story;
    const T = mergeTricks(SP.tricks ? mergeTricks(Sk.TRICKS, SP.tricks) : Sk.TRICKS, C.tricks);
    const style = (() => { const c = Sk.colors(C), h = (v) => N3.hex(v); return { skin: h(c.skin), hair: h(c.hair), hairStyle: ['short', 'buzz', 'long', 'bun', 'curly', 'bald', 'ponytail', 'mohawk'][c.hairStyle] || 'short', shirt: h(c.top), pants: h(c.pants), shoes: h(c.boots), height: .92 + .12 * (C.skaterHeight || 1), bulk: .9 + .18 * (C.skaterBuild || 1), eye: [50, 34, 24] }; })();
    const s = {
        status: 'play', t: (C.seconds || spot.seconds) * 60, score: 0, x: 0, z: 12, y: 0, vx: 0, vz: 0, vy: 0, yaw: 0, speed: 0, face: 1,
        state: 'roll', ground: true, air: 0, charge: 0, crouch: 0, rot: 0, spin: 0, spinAbs: 0, spinScored: 0, trick: null, trickT: 0, trickChain: 0,
        grab: null, grabT: 0, grind: null, grindT: 0, gk: null, bal: 0, manual: 0, mkind: 0, specialMove: null,
        onRamp: null, rampSpeed: 0, vertT: 0, vert: 0, revertT: 0, wall: null, lipT: 0, lipY: 0,
        combo: [], comboPts: 0, comboT: 0, special: 0, specialOn: false, bail: 0, msg: '', msgT: 0, best: 0,
        letters: 0, gaps: 0, grinds: 0, maxCombo: 0, tricks: 0, last: {}, upT: 99, dnT: 99, cam: 0, camY: 0,
        gab: 0, hoors: 0, shooterT: 0, shooterOn: false, shot: 0, card: null, coachI: 0,
        goals: spot.goals.map(g => Object.assign({ done: false }, g)), dust: [], sparks: [], trail: [], lastGround: 0,
        flipFlash: 0, specialFlash: 0, editorSel: null, camX: 0, camZ: 0, camYaw: 0, proj: null, rig: null
    };
    const coach = coachOf(C.coach);
    const story = P.story && (P.story.intro || P.story.outro) ? P.story : null;
    if (story && story.intro && story.intro.length && C.storyOn !== false) s.card = { lines: story.intro.map(l => ({ who: l.who || l.speaker || 'TONY', text: l.text || l.line || '' })), i: 0, title: spot.name };
    const edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
    const say = (m, n) => { s.msg = m; s.msgT = n || 65; };
    const addMove = (name, pts) => {
        const dup = s.combo.includes(name) ? .5 : 1, mult = s.combo.length + 1;
        const gain = Math.round((pts || 0) * (s.specialOn ? T.special.mult : 1) * dup);
        s.combo.push(name); s.comboPts += gain; s.comboT = 150; s.special = Math.min(T.special.fill, s.special + gain * .5);
        if (s.special >= T.special.fill) s.specialOn = true;
        s.tricks++; s.maxCombo = Math.max(s.maxCombo, s.combo.length); s.lastMove = name;
        say(name + '  ' + s.comboPts + ' x' + mult, 52); s.flipFlash = 7;
    };
    const cash = () => {
        if (!s.combo.length) return;
        const total = s.comboPts * Math.max(1, s.combo.length);
        s.score += total; s.best = Math.max(s.best, total); s.lastBank = total;
        say('+' + total, 55); s.combo = []; s.comboPts = 0; s.comboT = 0; s.trickChain = 0;
    };
    const bail = why => {
        if (s.state === 'bail') return;
        s.state = 'bail'; s.bail = C.bailTime; s.speed *= .3; s.vy = 2.2; s.ground = false;
        s.combo = []; s.comboPts = 0; s.comboT = 0; s.grind = null; s.trick = null; s.grab = null; s.manual = 0;
        s.specialOn = false; s.special = Math.max(0, s.special - 300); s.specialMove = null; s.vert = 0; s.wall = null;
        for (let i = 0; i < 8; i++) s.dust.push({ x: s.x, y: s.y + .3, z: s.z, vx: (i % 2 ? 1 : -1) * (.02 + i * .004), vy: .02 + i * .003, vz: (i % 3 - 1) * .02, life: 22, max: 22, r: .05 + (i % 3) * .02, col: '#ff9a68' });
        say('BAIL! ' + (why || ''), 75);
    };
    const nearRail = () => P.rails.find(r => Math.abs(s.x - r.x) < 1.7 && s.z > r.z0 - 1 && s.z < r.z1 + 1 && s.y > r.y - 1.4 && s.y < r.y + 1.6);
    const goals = () => {
        const live = s.score + (s.combo.length ? s.comboPts * s.combo.length : 0);
        s.goals.forEach(g => { if (g.done) return; const v = ({ score: live, letters: s.letters, gaps: s.gaps, grinds: s.grinds, combo: s.maxCombo, gab: s.gab, hoors: s.hoors })[g.k]; if (v >= g.n) { g.done = true; say('GOAL: ' + g.t, 95); } });
    };
    const take = () => P.letters.forEach(l => {
        if (!l.got && Math.hypot(l.x - s.x, l.z - s.z) < 1.5 && Math.abs(l.y - (s.y + 1)) < 2) { l.got = true; s.letters++; s.score += 250; say('LETTER ' + l.ch, 45); s.special = Math.min(T.special.fill, s.special + 35); }
    });
    const takeGab = () => P.gab.forEach(g => {
        if (!g.got && Math.hypot(g.x - s.x, g.z - s.z) < 1.35 && Math.abs(g.y - (s.y + .9)) < 1.9) { g.got = true; s.gab++; s.score += 100; s.special = Math.min(T.special.fill, s.special + 8); say('GABAGOOL  ' + s.gab + '/' + P.gab.length, 40); }
    });
    const finish = status => {
        cash(); s.status = status;
        if (status === 'win' && story && story.outro && story.outro.length) s.card = { lines: story.outro.map(l => ({ who: l.who || l.speaker || 'TONY', text: l.text || l.line || '' })), i: 0, title: spot.name };
    };
    const pop = () => {
        if (!s.ground || s.state === 'air') return false;
        const ch = clamp(s.charge, 0, 14);
        s.vy = C.ollie * (.72 + ch / 14 * .5) / 60; s.ground = false; s.state = 'air'; s.air = 0; s.charge = 0;
        s.trick = null; s.trickT = 0; s.trickChain = 0; s.grab = null; s.grind = null; s.specialMove = null; s.spin = 0; s.spinAbs = 0; s.spinScored = 0;
        s.onRamp = null; s.rampSpeed = 0; s.vert = 0;
        s.y += .02; for (let i = 0; i < 4; i++) s.dust.push({ x: s.x + (i - 1.5) * .1, y: .04, z: s.z, vx: 0, vy: .02 + i * .008, vz: 0, life: 14, max: 14, r: .04, col: C.ground || '#c9c0ae' });
        return true;
    };
    const land = () => {
        const wasVert = s.vert;                                /* R right after a vert landing is a revert: it keeps the combo alive */
        const tr = s.trick, fin = tr ? s.trickT / Math.max(1, tr.f) : 1;
        const boardOk = !tr || fin >= Math.max(.55, .9 - .18 * (C.landWindow || 1));
        const spinOff = ((s.spin % 180) + 180) % 180, bad = Math.min(spinOff, 180 - spinOff) > (30 + 18 * (C.landWindow || 1));
        s.ground = true; s.vy = 0; s.air = 0; s.y = Math.max(0, groundAt(P, s.x, s.z));
        if (!boardOk || bad) { bail(!boardOk ? 'board not landed' : 'bad landing'); return; }
        const deg = Math.round(Math.abs(s.spin) / 180) * 180;
        if (deg >= 180 && deg > s.spinScored) { const sp = T.spin.filter(x => x.deg <= deg).pop(); if (sp) addMove(sp.name + (s.spin < 0 ? ' BS' : ' FS'), sp.pts); s.spinScored = deg; }
        const clean = Math.min(spinOff, 180 - spinOff) < 11, perfect = Math.min(spinOff, 180 - spinOff) < 4;
        s.state = 'roll'; s.spin = 0; s.spinAbs = 0; s.spinScored = 0; s.trick = null; s.trickT = 0; s.grab = null; s.specialMove = null; s.trickChain = 0;
        s.vert = 0; s.wall = null; s.revertT = wasVert ? 24 : 0;
        s.lastGround = 0; s.rampSpeed = 0;
        s.onRamp = rampAt(P, s.x, s.z) ? rampAt(P, s.x, s.z).ramp : null;   /* landed on a transition: keep following it */
        if (perfect && s.combo.length) { s.comboPts = Math.round(s.comboPts * 1.15); say('PERFECT LANDING  +15%', 55); }
        else if (clean && s.combo.length) { s.comboPts = Math.round(s.comboPts * 1.08); say('CLEAN  ' + s.comboPts, 42); }
        for (let i = 0; i < 7; i++) s.dust.push({ x: s.x + (i - 3) * .08, y: s.y + .03, z: s.z, vx: (i - 3) * .006, vy: .02 + (i % 3) * .008, vz: .01, life: 18, max: 18, r: .04 + (i % 3) * .02, col: C.ground || '#c9c0ae' });
        P.gaps.forEach(g => { if (!g.done && s.cleared === g) { g.done = true; s.gaps++; addMove('GAP: ' + g.name, 400); } }); s.cleared = null;
    };
    const step = k => {
        if (s.card) { if (edge(k, 'z') || edge(k, 'Enter') || edge(k, ' ') || edge(k, 'x')) { s.card.i++; if (s.card.i >= s.card.lines.length) s.card = null; } return; }
        if (s.status !== 'play') return;
        if (s.z > P.len + 4) { finish(s.goals.every(g => g.done) ? 'win' : 'lose'); return; }
        s.t--; if (s.t <= 0) { finish(s.goals.every(g => g.done) ? 'win' : 'lose'); return; }
        if (s.msgT > 0) s.msgT--; if (s.flipFlash > 0) s.flipFlash--; if (s.specialFlash > 0) s.specialFlash--;
        if (s.comboT > 0 && s.state !== 'air' && s.state !== 'grind' && s.state !== 'manual' && --s.comboT <= 0) cash();
        const pZ = edge(k, 'z'), pX = edge(k, 'x'), pC = edge(k, 'c'), pV = edge(k, 'v'), pR = edge(k, 'r');
        const push = !!(k.ArrowUp || k.w || k.W), brake = !!(k.ArrowDown || k.s || k.S);
        const steer = (k.ArrowRight || k.d || k.D ? 1 : 0) - (k.ArrowLeft || k.a || k.A ? 1 : 0);
        const fwd = { x: Math.sin(s.yaw), z: Math.cos(s.yaw) };
        const gAt = groundAt(P, s.x, s.z);
        if (s.state === 'bail') {
            s.bail--; s.vy -= C.gravity * .012; s.x += s.vx; s.z += s.vz; s.y += s.vy; s.speed *= .96;
            const g = groundAt(P, s.x, s.z); if (g > -900 && s.y < g) { s.y = g; s.vy = 0; }
            if (s.bail <= 0) { s.state = 'roll'; s.ground = true; s.speed = 0; s.vy = 0; s.charge = 0; }
            s.camX += (s.x - s.camX) * .12; s.camZ += (s.z - 7 - s.camZ) * .12; goals(); return;
        }
        if (s.ground) {
            s.speed += (push ? C.push * 1.8 * (C.pushPower || 1) : 0) - s.speed * C.friction * .55;
            if (brake) s.speed *= .94;
            s.speed = clamp(s.speed, -C.maxSpeed * .45, C.maxSpeed);
            if (!s.speed) s.speed = 0;
            if (Math.abs(s.speed) > .08) s.yaw += steer * .028 * (0.45 + Math.min(1, Math.abs(s.speed) / 2)) * (s.speed < 0 ? -1 : 1);
            const px0 = s.x;
            s.x += fwd.x * s.speed / 60; s.z += fwd.z * s.speed / 60;
            s.x = clamp(s.x, -P.width / 2 + .3, P.width / 2 - .3);
            /* a transition face higher than a step is a wall from the side: you cannot ride through it sideways */
            if (rampAt(P, s.x, s.z) && rampAt(P, s.x, s.z).y > s.y + .45) { s.x = px0; s.speed *= .8; }
            const g2 = groundAt(P, s.x, s.z), rp = rampAt(P, s.x, s.z);
            /* the lip, by position: the top end of a transition that climbs (a vert ramp's lip, or the apex of a spine).
               Waiting for the surface to stop rising missed the apex frame, so the skater rolled over the spine and
               never got the air. */
            const lipAt = s.onRamp && s.onRamp.h1 > s.onRamp.h0 ? s.onRamp.z1 - .45 : Infinity;
            const atLip = !!s.onRamp && s.speed > .8 && (s.y > g2 + .35 || s.z >= lipAt);
            if (g2 < -900) { s.ground = false; s.state = 'air'; s.vy = Math.min(s.vy, -.02); s.cleared = P.gaps.find(g => s.x > g.x0 && s.x < g.x1 && s.z > g.z0 && s.z < g.z1) || null; }
            else if (atLip) {
                const sp = Math.max(s.speed, s.rampSpeed || 0), kind = (s.onRamp && s.onRamp.kind) || '';
                if (k.r && /qp|bowl/.test(kind)) {
                    /* THPS lip trick: R on the way up stalls on the coping instead of flying off it */
                    s.state = 'lip'; s.ground = false; s.lipT = 0; s.bal = 0; s.vert = 0; s.vy = 0;
                    s.y = ((s.onRamp && s.onRamp.h1) || s.y); s.lipY = s.y;
                    s.trick = null; s.trickT = 0; s.grab = null; s.onRamp = null; s.rampSpeed = 0; s.speed = Math.max(.5, sp * .35);
                    addMove('LIP STALL', 150); say('LIP STALL', 45);
                } else {
                    /* leave the lip with the speed carried up the transition: a vert ramp gives real hang time */
                    s.state = 'air'; s.ground = false; s.air = 0; s.vy = clamp(.032 + sp * .017, .05, .13);
                    s.vert = /qp|bowl/.test(kind) ? 1 : 0; s.vertT = 1;
                    s.trick = null; s.trickT = 0; s.trickChain = 0; s.grab = null; s.grind = null; s.specialMove = null;
                    s.spin = 0; s.spinAbs = 0; s.spinScored = 0; s.cleared = null;
                    s.onRamp = null; s.rampSpeed = 0; s.special = Math.min(T.special.fill, s.special + 40);
                    say(s.vert ? 'VERT AIR' : 'AIR', 60);
                }
            } else if (rp && rp.y > s.y + .001 && s.speed > .15) {
                /* riding a transition: follow it exactly, remember the speed carried in, and let the climb cost a little */
                const rise = rp.y - s.y;
                s.y = rp.y; s.onRamp = rp.ramp; s.rampSpeed = Math.max(s.rampSpeed || 0, s.speed);
                s.speed = Math.max(.6, s.speed - rise * .35);
            } else {
                s.y = Math.max(0, g2);
                s.onRamp = rp ? rp.ramp : null;
                if (!rp) s.rampSpeed = 0;
            }
            if (k.z) s.charge = Math.min(14, s.charge + 1.15); else if (s.charge > 0) pop();
            if (s.charge >= 14 && s.ground) pop();
            if (s.state === 'roll') takeGab();
            if (s.revertT > 0) {
                s.revertT--;
                if (pR && s.state === 'roll') { s.revertT = 0; addMove('REVERT', 120); s.comboT = 150; s.speed = Math.min(C.maxSpeed, Math.abs(s.speed) + .35); say('REVERT', 40); }
            }
            if (s.state === 'roll' && pX) { s.state = 'manual'; s.manual = 1; s.mkind = 0; s.bal = 0; s.manualT = 0; addMove('Manual', 0); }
            if (s.state === 'manual') {
                s.manualT = (s.manualT || 0) + 1;
                s.bal += (Math.sin(s.t / 16) * .012 + (s.bal >= 0 ? .005 : -.005)) * (C.balance || 1);
                if (steer < 0) s.bal -= .02; if (steer > 0) s.bal += .02;
                s.comboPts += s.mkind ? 1.15 : 1; s.comboT = 150;
                if ((pZ || pX) && s.manualT > 3) { s.state = 'roll'; cash(); } else if (Math.abs(s.bal) > 1) bail('lost balance'); else if (Math.abs(s.speed) < .5) s.state = 'roll';
            }
            if (s.state === 'roll' && !s.combo.length) s.comboPts = 0;
        } else if (s.state === 'air') {
            /* a vert air hangs longer than a street ollie - THPS time to fit a whole line of tricks in one pop - and
               keeps its drift over the transition it came from instead of sailing off across the flat */
            if (s.wall) {
                /* wall ride: R in the air at the side of the park sticks you to the wall and slides you along it */
                const w = s.wall; w.t--;
                s.x = w.x; s.y = w.y; s.vy = 0; s.yaw = w.yaw;
                s.z += Math.max(.04, s.speed / 60); s.air++;
                s.comboPts += 2.5; s.comboT = 150;
                if (pZ || pR || w.t <= 0) { s.wall = null; s.x = w.x - w.side * .5; s.vy = .07; s.speed = Math.max(.9, s.speed); }
            } else {
            if (pR && Math.abs(s.x) > P.width / 2 - 1.3 && s.y > .8 && s.speed > 1.1 && s.air > 2) {
                const side = s.x < 0 ? -1 : 1;
                s.wall = { side, x: side * (P.width / 2 - .45), y: s.y, t: 34, yaw: s.yaw };
                addMove('WALL RIDE', 200);
            }
            s.air++; s.vy -= C.gravity * .012 * (s.vert ? .92 : 1); s.y += s.vy;
            const drift = s.vert ? .85 : 1;
            s.x += fwd.x * s.speed / 60 * drift; s.z += fwd.z * s.speed / 60 * drift; s.x = clamp(s.x, -P.width / 2 + .5, P.width / 2 - .5);
            if (steer) { const sr = 5.6 * (s.vert ? 1.2 : 1) * (C.spinSpeed || 1); s.spin += steer * sr; s.spinAbs += sr; s.yaw += steer * .015; }
            const canFlip = !s.trick || s.trickT >= s.trick.f * (s.vert ? .55 : .9);
            if (pX && canFlip && s.air > 2 && !s.specialMove) { const flips = k.z ? [13, 8, 9, 10, 11, 12, 13, 14, 15] : [0, 0, 1, 2, 3, 4, 5, 6, 7, 8]; const idx = flips[clamp(steer + 4, 0, 8)] || 0, t = T.flip[idx % T.flip.length]; s.trick = t; s.trickT = 0; s.trickChain++; addMove(t.name, t.pts); }
            if (pV && s.specialOn && !s.specialMove) { const moves = T.specialMoves || Sk.TRICKS.specialMoves, sm = moves[(steer ? 1 : 0) % moves.length]; s.specialMove = sm; s.trick = sm; s.trickT = 0; s.specialFlash = 28; addMove(sm.name, sm.pts); s.special = 0; s.specialOn = false; }
            if (s.trick && s.trickT < s.trick.f) s.trickT += 1.8 * (C.trickSpeed || 1);
            if (pC && !s.specialMove) {
                const rl = nearRail();
                if (rl) { const gl = k.z ? [8, 8, 9, 10, 11, 12, 13, 9, 10] : [0, 0, 1, 2, 3, 4, 5, 6, 7, 8], gd = T.grind[(gl[clamp(steer + 4, 0, 8)] || 0) % T.grind.length]; s.state = 'grind'; s.grind = rl; s.gk = gd; s.bal = 0; s.y = rl.y; s.vy = 0; s.x = rl.x; s.trick = null; s.trickT = 0; s.spin = 0; s.grab = null; s.grindT = 0; s.vert = 0; addMove(gd.name, gd.pts); s.grinds++; }
                else if (!s.grab) { const gl = k.z ? [9, 9, 10, 11, 12, 13, 9, 10, 11] : [0, 1, 2, 3, 4, 5, 6, 7, 8], g = T.grab[(gl[clamp(steer + 4, 0, 8)] || 0) % T.grab.length]; s.grab = g; s.grabT = 0; addMove(g.name, g.pts); }
            }
            if (s.grab) { s.grabT++; s.comboPts += s.vert ? 3 : 2; s.comboT = 150; if (s.grabT > s.grab.f + 10 && !k.c) s.grab = null; }
            take(); takeGab();
            P.hoors.forEach(h => { if (!h.got && Math.abs(s.x - h.x) < 2.0 && Math.abs(s.z - h.z) < 2.3 && s.y > 1.15 && s.trick) { h.got = true; s.hoors++; addMove('KICKFLIP OVER ' + h.name, 500); } });
            const gy2 = groundAt(P, s.x, s.z);
            if (gy2 < -900) { if (s.y < -2.5) { bail('fell in the gap'); s.y = 0; s.z = Math.max(0, s.z - 2); s.speed = 0; } }
            else if (s.y <= gy2 && s.vy <= 0) land();
            }
        } else if (s.state === 'lip') {
            /* a lip stall: balance on the coping, then drop back into the transition with Z */
            s.lipT++; s.y = s.lipY; s.comboT = 150; s.comboPts += 2.2;
            s.bal += (Math.sin(s.t / 13) * .02 + (s.bal >= 0 ? .006 : -.006)) * (C.balance || 1);
            if (steer) s.bal += steer * .026;
            if (Math.abs(s.bal) > 1) bail('lost the lip');
            else if (pZ || s.lipT > 110) {
                s.state = 'air'; s.ground = false; s.vert = 1; s.air = 0; s.vy = .055;
                s.speed = Math.max(.75, Math.abs(s.speed)); s.trick = null; s.trickT = 0; s.grab = null;
                s.spin = 0; s.spinAbs = 0; s.spinScored = 0; s.lipT = 0; addMove('DROP IN', 100);
            }
        } else if (s.state === 'grind') {
            const r = s.grind; if (!r) { s.state = 'air'; s.ground = false; }
            else {
                s.z += Math.max(.03, s.speed / 60); s.x = r.x; s.y = r.y; s.grindT++; s.comboT = 150;
                s.bal += (Math.sin(s.t / 11) * .02 + (s.bal >= 0 ? .007 : -.007)) * (C.balance || 1);
                if (steer) s.bal += steer * .027;
                s.comboPts += 1.3; s.speed = Math.max(1.4, s.speed - .004);
                if (s.grindT % 3 === 0) s.sparks.push({ x: s.x, y: r.y + .05, z: s.z, vx: (Math.random() - .5) * .4, vy: .1 + Math.random() * .2, vz: (Math.random() - .5) * .4, life: 13, max: 13, r: .02, col: '#ffe58a' });
                if (Math.abs(s.bal) > 1) { bail('fell off the ' + (r.kind === 'ledge' ? 'ledge' : 'rail')); return; }
                if (pZ || s.z > r.z1) { s.state = 'air'; s.ground = false; s.vy = C.ollie * .58 / 60; s.grind = null; s.air = 0; if (s.z <= r.z1) addMove('Ollie out', 20); }
            }
        }
        s.camX += (s.x - fwd.x * (C.cameraDistance || 9) - s.camX) * .12;
        s.camZ += (s.z - fwd.z * (C.cameraDistance || 9) - s.camZ) * .12;
        s.camYaw += (s.yaw - s.camYaw) * .12;
        s.camY += ((s.y + (C.cameraHeight || 3.6)) - s.camY) * .14;
        s.dust.forEach(p => { p.x += p.vx; p.y += p.vy; p.z += p.vz; p.vy -= .002; p.life--; }); s.dust = s.dust.filter(p => p.life > 0).slice(-40);
        s.sparks.forEach(p => { p.x += p.vx; p.y += p.vy; p.z += p.vz; p.vy -= .01; p.life--; }); s.sparks = s.sparks.filter(p => p.life > 0).slice(-24);
        if (s.state === 'roll' && Math.abs(s.speed) > 3.6) s.trail.push({ x: s.x, y: s.y + .02, z: s.z, life: 9, max: 9 }); s.trail = s.trail.filter(p => --p.life > 0).slice(-12);
        if (s.shot > 0) s.shot--;
        if (P.shooter && s.hoors >= (P.shooter.after || 0)) {
            s.shooterOn = true; s.shooterT++;
            if (s.shooterT > 150 && s.state !== 'bail' && Math.abs(s.z - P.shooter.z) < 13 && Math.abs(s.x - P.shooter.x) < 4.5) { s.shooterT = 0; s.shot = 24; bail(P.shooter.name + ' GOT YOU'); }
        }
        goals();
    };
    const restart = () => { const G = S3.create(C, o); Object.assign(s, G.s); return G; };

    /* ---------------------------------------------------------------- 3D drawing */
    const R = N3.create(W, H); R.fx = true; R.sun = true; R.smooth = true;
    const actor = AN.actor(style, (C.seed || 3) * 13 + 7);
    const hx = (v, d) => v == null ? d : v;
    const mix = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
    const drawBoard = (x, y, z, yaw, pitch, roll) => {
        const cy = Math.cos(yaw), sy = Math.sin(yaw), cp = Math.cos(pitch), sp = Math.sin(pitch), cr = Math.cos(roll), sr = Math.sin(roll);
        const p = (lx, ly, lz) => { const ax = lx * cr - ly * sr, ay = lx * sr + ly * cr; const by = ay * cp - lz * sp, bz = ay * sp + lz * cp; return [x + ax * cy + bz * sy, y + by, z - ax * sy + bz * cy]; };
        const deck = N3.hex(C.color || '#f5c542'), trim = N3.hex(C.color2 || '#4ae8ff'), dark = [26, 24, 28], metal = [180, 186, 196];
        const a = p(-.16, .04, -.54), b = p(.16, .04, -.54), c = p(.16, .04, .54), d = p(-.16, .04, .54);
        R.quad(a, b, c, d, deck); R.quad(p(-.13, .045, -.48), p(.13, .045, -.48), p(.13, .045, .48), p(-.13, .045, .48), trim, .65);
        R.quad(p(-.16, -.02, -.54), p(.16, -.02, -.54), p(.16, .02, -.54), p(-.16, .02, -.54), dark);
        R.quad(p(-.16, -.02, .54), p(.16, -.02, .54), p(.16, .02, .54), p(-.16, .02, .54), dark);
        for (const sx of [-1, 1]) for (const sz of [-1, 1]) { const q = p(sx * .1, -.055, sz * .34); R.box(q[0], q[1], q[2], .05, .04, .05, metal, yaw); }
        for (const sz of [-1, 1]) { const q = p(0, -.09, sz * .38); R.limb(q, [q[0], q[1] + .1, q[2]], .025, .025, metal, 4); }
    };
    const drawPerson = (x, z, shirt, pants, skin, yaw = 0) => {
        const sh = N3.hex(shirt), pt = N3.hex(pants), sk = N3.hex(skin), hr = [36, 26, 22];
        for (const sxn of [-1, 1]) { R.box(x + sxn * .11, 0, z, .12, .7, .15, pt, yaw); R.box(x + sxn * .11, 0, z + .04, .14, .1, .25, [30, 28, 30], yaw); }
        R.box(x, .68, z, .42, .58, .24, sh, yaw); R.box(x, 1.26, z, .18, .12, .18, sk, yaw); R.sphere(x, 1.44, z, .16, sk, 4, 8); R.box(x, 1.55, z, .22, .1, .2, hr, yaw);
        for (const sxn of [-1, 1]) R.limb([x + sxn * .22, 1.2, z], [x + sxn * .3, .8, z + .06], .045, .045, sk, 3);
    };
    const drawCourse = (look) => {
        const c1 = N3.hex(look.ground), c2 = N3.shade(c1, .78), rail = N3.hex(look.rail), accent = N3.hex(look.accent);
        /* concrete lane, with the gaps cut out by dark pits */
        const z0 = Math.floor((s.camZ - 16) / 4) * 4, z1 = s.camZ + 72;
        for (let z = z0; z < z1; z += 4) for (let x = -P.width / 2; x < P.width / 2; x += 4) {
            const cx = x + 2, cz = z + 2; if (groundAt(P, cx, cz) < -900) continue;
            R.quad([x, .001, z], [x, .001, z + 4], [x + 4, .001, z + 4], [x + 4, .001, z], ((Math.round(x / 4) + Math.round(z / 4)) & 1) ? c1 : c2);
        }
        P.gaps.forEach(g => { if (s.camZ > g.z1 + 20 || s.camZ < g.z0 - 30) return; R.quad([g.x0, .02, g.z0], [g.x0, .02, g.z1], [g.x1, .02, g.z1], [g.x1, .02, g.z0], [12, 14, 18]); for (let z = g.z0 + .4; z < g.z1; z += 1.2) R.box((g.x0 + g.x1) / 2, .02, z, g.x1 - g.x0 - .3, .02, .12, [50, 54, 60]); });
        /* ramps: a sloped top and solid sides */
        P.ramps.forEach(r => { if (s.camZ > r.z1 + 20 || s.camZ < r.z0 - 30) return; const y0 = r.h0, y1 = r.h1; R.quad([r.x0, y0, r.z0], [r.x0, y1, r.z1], [r.x1, y1, r.z1], [r.x1, y0, r.z0], N3.shade(c1, .9)); R.quad([r.x0, 0, r.z0], [r.x0, 0, r.z1], [r.x0, y1, r.z1], [r.x0, y0, r.z0], N3.shade(c1, .62)); R.quad([r.x1, 0, r.z0], [r.x1, y1, r.z1], [r.x1, 0, r.z1], [r.x1, y0, r.z0], N3.shade(c1, .7)); const lip = r.kind === 'qp' || r.kind === 'bowl' ? rail : accent; R.limb([r.x0, y1, r.z1], [r.x1, y1, r.z1], .05, .05, lip, 5); });
        P.boxes.forEach(b => { if (s.camZ > b.z1 + 20 || s.camZ < b.z0 - 30) return; R.box((b.x0 + b.x1) / 2, 0, (b.z0 + b.z1) / 2, b.x1 - b.x0, b.y, b.z1 - b.z0, N3.shade(c1, .86), 0, [N3.shade(c1, .76), N3.shade(c1, .76), N3.shade(c1, .86), N3.shade(c1, .9), N3.shade(c1, 1.04), N3.shade(c1, .7)]); });
        P.rails.forEach(r => { if (s.camZ > r.z1 + 12 || s.camZ < r.z0 - 12) return; const col = r.kind === 'coping' ? rail : N3.mix(rail, [255, 255, 255], .18), mz = (r.z0 + r.z1) / 2, ln = r.z1 - r.z0; R.box(r.x, r.y - .075, mz, .14, .09, ln, col); R.box(r.x, r.y - .06, mz, .07, .02, ln, N3.mix(col, [255, 255, 255], .45)); for (let z = r.z0 + .8; z < r.z1; z += 3.6) R.limb([r.x, 0, z], [r.x, r.y - .08, z], .028, .028, [108, 112, 120], 4); });
        P.letters.forEach(l => { if (l.got || s.camZ > l.z + 14 || s.camZ < l.z - 14) return; const y = l.y + Math.sin(s.t / 20 + l.z) * .16; R.sphere(l.x, y, l.z, .38, accent, 5, 10); R.sphere(l.x, y, l.z, .18, [255, 250, 200], 4, 8); R.limb([l.x, 0, l.z], [l.x, y - .4, l.z], .012, .012, N3.shade(accent, .5), 3, false); });
        P.city.forEach(b => { if (s.camZ > b.z + b.d + 20 || s.camZ < b.z - 20) return; R.box(b.x, 0, b.z + b.d / 2, b.w, b.h, b.d, N3.hex(b.col)); const wc = [230, 214, 150], wx = b.x + (b.x > 0 ? -b.w / 2 - .02 : b.w / 2 + .02); if (b.win) for (let yy = 1.4; yy < b.h - 1; yy += 2.6) for (let zz = b.z + 1.1; zz < b.z + b.d - .8; zz += 3.1) R.box(wx, yy, zz, .03, .55, 1.1, wc); });
        P.lamps.forEach(l => { if (s.camZ > l.z + 10 || s.camZ < l.z - 10) return; R.limb([l.x, 0, l.z], [l.x, l.h, l.z], .045, .045, [58, 62, 70], 5); R.sphere(l.x, l.h, l.z, .16, [255, 232, 160], 4, 8); });
        P.props.forEach(p => { if (s.camZ > p.z + 22 || s.camZ < p.z - 22) return; const col = N3.hex(p.col);
            if (p.kind === 'truck') { R.box(p.x, 0, p.z, 2.2, 1.5, 4.2, col); R.box(p.x, 1.5, p.z - 1.2, 2.2, 1.2, 1.4, N3.shade(col, .8)); R.box(p.x, 2.7, p.z - 1.2, 2.3, .18, 1.5, [235, 232, 220]); for (const zz of [-1.4, 1.4]) for (const xx of [-1, 1]) R.sphere(p.x + xx * 1.05, .35, p.z + zz, .35, [24, 24, 26], 3, 7); }
            else if (p.kind === 'pole') { R.limb([p.x, 0, p.z], [p.x, 5, p.z], .07, .07, col, 6); R.sphere(p.x, 5.1, p.z, .18, [255, 180, 220], 4, 8); }
            else if (p.kind === 'pool') { R.quad([p.x - 4, .03, p.z - 3], [p.x - 4, .03, p.z + 3], [p.x + 4, .03, p.z + 3], [p.x + 4, .03, p.z - 3], [48, 145, 205]); for (let zz = -2.5; zz <= 2.5; zz += 1.25) R.box(p.x, .035, p.z + zz, 7.6, .015, .08, [155, 225, 245]); R.box(p.x - 4.1, 0, p.z, .2, .35, 6.4, [210, 205, 190]); R.box(p.x + 4.1, 0, p.z, .2, .35, 6.4, [210, 205, 190]); }
            else if (p.kind === 'fence') { R.box(p.x, 0, p.z, 4.2, 1.15, .08, col); for (let xx = -2; xx <= 2; xx += .7) R.box(p.x + xx, 0, p.z, .09, 1.25, .12, N3.shade(col, .82)); }
            else if (p.kind === 'crane') { R.box(p.x, 0, p.z, 1.0, 8, 1.0, col); R.box(p.x + 4, 7.8, p.z, 8, .2, .25, col); R.limb([p.x + 8, 7.7, p.z], [p.x + 8, 4.2, p.z], .03, .03, [80, 80, 80], 4); R.box(p.x + 8, 3.7, p.z, .7, .5, .7, [210, 180, 80]); }
            else if (p.kind === 'bar') { R.box(p.x, 0, p.z, 8, 1.1, 2.2, col); R.box(p.x, 1.1, p.z, 8.4, .12, 2.4, [192, 160, 96]); for (let i = -1; i <= 1; i++) R.box(p.x + i * 2.6, 1.2, p.z, .3, .7, .3, [120, 60, 110]); }
            else if (p.kind === 'counter' || p.kind === 'dumpster' || p.kind === 'booth') { R.box(p.x, 0, p.z, 3.8, p.kind === 'dumpster' ? 1.7 : 1.0, 2.0, col); R.box(p.x, p.kind === 'dumpster' ? 1.7 : 1.0, p.z, 4.0, .12, 2.2, N3.shade(col, .75)); }
            else { const h = p.kind === 'club' ? 4.2 : p.kind === 'shop' ? 3.2 : p.kind === 'trailer' ? 3.5 : 3.6, w = p.kind === 'trailer' ? 6 : 5.4; R.box(p.x, 0, p.z, w, h, 7, col); R.box(p.x, h, p.z, w + .3, .25, 7.2, N3.shade(col, .72)); R.box(p.x, 0, p.z + 3.6, 1.5, 1.9, .12, [40, 30, 28]); if (p.kind !== 'trailer') for (let yy = 1; yy < h - .5; yy += 1.3) for (const xx of [-1.6, 0, 1.6]) R.box(p.x + xx, yy, p.z + 3.55, .7, .65, .08, [230, 210, 150]); } });
        P.gab.forEach(g => { if (g.got || s.camZ > g.z + 12 || s.camZ < g.z - 12) return; const y = g.y + Math.sin(s.t / 18 + g.spin) * .12; R.box(g.x - .17, y - .1, g.z, .34, .16, .5, [224, 176, 104]); R.box(g.x - .15, y + .06, g.z, .3, .08, .34, [180, 54, 48]); R.box(g.x - .2, y + .02, g.z - .2, .4, .03, .16, [246, 220, 160]); R.sphere(g.x, y + .16, g.z, .06, [255, 240, 180], 2, 5); });
        P.hoors.forEach(h => { if (s.camZ > h.z + 14 || s.camZ < h.z - 14) return; drawPerson(h.x + Math.sin(s.t / 26 + h.sway) * .16, h.z, h.got ? '#6a4a5a' : '#ff5ab4', '#2a2230', '#b97a52', 0); if (!h.got) R.sphere(h.x, 2.15, h.z, .07 + Math.sin(s.t / 5 + h.sway) * .02, [255, 230, 120], 2, 5); });
        P.npcs.forEach(n => { if (s.camZ > n.z + 16 || s.camZ < n.z - 16) return; drawPerson(n.x, n.z, n.col, '#24242c', '#b97a52', 0); });
        if (P.shooter) { const q = P.shooter; if (s.camZ < q.z + 20 && s.camZ > q.z - 20) { drawPerson(q.x, q.z, '#8a2a2a', '#24242c', '#b97a52', 0); R.limb([q.x, 1.15, q.z], [q.x + .3, 1.25, q.z + .2], .04, .04, [30, 30, 34], 3); if (s.shot > 18) R.sphere(q.x + .3, 1.25, q.z + .2, .12, [255, 220, 60], 2, 5); } }
    };
    const draw = g => {
        const base = Object.assign({}, Sk.LOOKS.xgames, Sk.LOOKS[C.look] || {}, spot.look || {});
        const look = Object.assign({}, base, { sky0: C.sky0 || base.sky0, sky1: C.sky1 || base.sky1, ground: C.ground || base.ground, rail: C.rail || base.rail, accent: C.accent || base.accent });
        const cam = { x: s.camX, y: Math.max(1.2, s.camY), z: s.camZ, yaw: s.camYaw, pitch: -.18, fov: 1.12 };
        R.begin(cam, { top: N3.hex(look.sky0), bottom: N3.hex(look.sky1), fog: N3.mix(N3.hex(look.sky1), N3.hex(look.ground), .25), fogNear: 24, fogFar: 80, sun: true });
        drawCourse(look);
        /* skater */
        const y = s.y + (s.state === 'air' ? 0 : .02);
        const pitch = s.state === 'air' ? -Math.min(.9, Math.abs(s.vy) * .18) : 0, roll = s.state === 'grind' ? .18 : 0;
        drawBoard(s.x, y + .015, s.z, s.yaw, pitch, roll);
        actor.x = s.x; actor.z = s.z; actor.y = y + .1; actor.yaw = s.yaw; actor.grounded = s.state === 'roll' || s.state === 'manual' || s.state === 'grind'; actor.vy = s.vy; actor.speed = Math.abs(s.speed); actor.crouch = s.state === 'grind' ? .18 : s.charge > 3 ? .22 : 0;
        actor.update?.(1 / 60, { speed: Math.abs(s.speed) * .35, grounded: actor.grounded, vy: s.vy * .2, yaw: s.yaw });
        if (actor.pose) {
            const P0 = actor.pose, crouchK = clamp(s.charge / 14, 0, 1);
            P0.lLp = .42; P0.lRp = -.42; P0.lLk = .48 + crouchK * .35; P0.lRk = .48 + crouchK * .35; P0.lean = .16 + crouchK * .18; P0.aLp = 1.1; P0.aRp = 1.1; P0.aLr = .75; P0.aRr = .75; P0.aLe = .55; P0.aRe = .55;
            if (s.state === 'air') { P0.lLp = .9; P0.lRp = -.2; P0.lLk = 1.2; P0.lRk = .9; P0.aLp = 2.1; P0.aRp = 1.9; P0.aLr = .4; P0.aRr = .4; }
            if (s.state === 'grind') { P0.lean = .25; P0.aLp = 1.7; P0.aRp = 1.7; P0.aLr = .3; P0.aRr = .3; }
            if (s.state === 'bail') { P0.lean = 1.2; P0.aLp = 2.4; P0.aRp = 2.2; P0.aLr = .8; P0.aRr = .8; }
            if (s.grab) { P0.aRp = 1.9; P0.aRe = 1.4; P0.lean = .42; }
        }
        AN.draw(R, actor, { lod: 0 });
        if (P.shooter) { const q = P.shooter; if (s.shot > 12 && Math.abs(s.z - q.z) < 20) R.limb([q.x + .3, 1.25, q.z + .2], [s.x, s.y + 1.0, s.z], .018, .018, [255, 70, 70], 3); }
        s.dust.forEach(p => R.sphere(p.x, p.y, p.z, p.r, N3.hex(p.col), 2, 4));
        s.sparks.forEach(p => R.sphere(p.x, p.y, p.z, p.r, N3.hex(p.col), 2, 4));
        s.trail.forEach(p => R.quad([p.x - .12, p.y, p.z - .4], [p.x - .12, p.y, p.z + .4], [p.x + .12, p.y, p.z + .4], [p.x + .12, p.y, p.z - .4], [255, 255, 255], .25));
        R.end(g);
        s.proj = { cam: cam, R: R };
        /* a story card owns the screen: no score, combo or coach panel bleeding through the text */
        if (s.card && g && g.fillText) { const lines = s.card.lines, active = lines[Math.min(s.card.i, lines.length - 1)]; g.save(); g.fillStyle = 'rgba(3,8,18,.93)'; g.fillRect(8, 42, W - 16, 144); g.fillStyle = look.accent; g.fillRect(8, 42, W - 16, 2); g.textAlign = 'center'; g.font = 'bold 10px monospace'; g.fillStyle = look.accent; g.fillText(s.card.title, W / 2, 60); g.font = 'bold 8px monospace'; g.fillStyle = '#fff'; g.fillText(String(active.who || '').toUpperCase(), W / 2, 80); g.font = '7px monospace'; g.fillStyle = '#e8dfc8'; const words = String(active.text || '').split(' '); let line = '', ly = 98; for (const w of words) { if ((line + ' ' + w).trim().length > 42) { g.fillText(line, W / 2, ly); line = w; ly += 12; } else line = (line + ' ' + w).trim(); } if (line) g.fillText(line, W / 2, ly); g.font = '6px monospace'; g.fillStyle = '#9fb0c8'; g.fillText('Z / X  NEXT   ' + (s.card.i + 1) + '/' + lines.length, W / 2, 172); g.restore(); return; }
        /* HUD on top of the rendered frame */
        if (!g || !g.fillText) return;
        g.save(); g.fillStyle = 'rgba(7,16,29,.82)'; g.fillRect(0, 0, W, 18); g.fillStyle = look.accent; g.fillRect(0, 17, W, 1);
        g.font = 'bold 7px monospace'; g.textAlign = 'left'; g.fillStyle = '#fff'; g.fillText(String(C.title || spot.name).toUpperCase().slice(0, 29), 5, 11);
        g.textAlign = 'right'; g.fillText((spot.name + '  ' + Math.max(0, Math.ceil(s.t / 60)) + 's').toUpperCase(), W - 5, 11);
        g.fillStyle = 'rgba(255,255,255,.12)'; g.fillRect(5, 20, 92, 4); g.fillStyle = s.specialOn ? '#ff6aff' : look.accent; g.fillRect(5, 20, 92 * Math.min(1, s.special / T.special.fill), 4);
        g.font = '6px monospace'; g.textAlign = 'left'; g.fillStyle = s.specialOn ? '#ff9aff' : 'rgba(255,255,255,.7)'; g.fillText(s.specialOn ? 'SPECIAL READY  V' : 'SPECIAL', 101, 24);
        if (s.state === 'grind' || s.state === 'manual' || s.state === 'lip') { g.fillStyle = 'rgba(0,0,0,.55)'; g.fillRect(W / 2 - 43, 27, 86, 8); g.fillStyle = Math.abs(s.bal) > .7 ? '#ff5a5a' : '#4ae87a'; g.fillRect(W / 2 + clamp(s.bal, -1, 1) * 39 - 2, 27, 4, 8); g.fillStyle = '#fff'; g.font = '6px monospace'; g.textAlign = 'center'; g.fillText(s.state === 'grind' ? 'GRIND BALANCE' : s.state === 'lip' ? 'LIP STALL' : (s.mkind ? 'NOSE MANUAL' : 'MANUAL'), W / 2, 43); }
        if (s.combo.length) { const ccx = C.coachOn ? W / 2 - 34 : W / 2; g.textAlign = 'center'; g.fillStyle = '#fff'; g.font = 'bold 14px monospace'; g.fillText(s.comboPts + '  x' + s.combo.length, ccx, 58); g.font = '7px monospace'; g.fillStyle = '#ffe9a0'; g.fillText(s.combo.slice(-5).join(' + '), ccx, 68); g.fillStyle = 'rgba(255,255,255,.25)'; g.fillRect(ccx - 55, 72, 110, 2); g.fillStyle = '#72f0ff'; g.fillRect(ccx - 55, 72, 110 * Math.min(1, s.comboT / 150), 2); }
        if (s.msgT > 0 && s.msg) { g.textAlign = 'center'; g.font = 'bold 12px monospace'; g.fillStyle = s.state === 'bail' ? '#ff6a6a' : (s.msg === 'PERFECT LANDING  +15%' ? '#ffe45a' : '#fff3a8'); g.fillText(s.msg, C.coachOn ? W / 2 - 44 : W / 2, 92); }
        g.font = '7px monospace'; g.textAlign = 'left'; g.fillStyle = '#fff'; for (let i = 0; i < 5; i++) { const l = P.letters[i]; g.fillStyle = l.got ? look.accent : 'rgba(255,255,255,.25)'; g.beginPath(); g.arc(9 + i * 14, H - 12, 4.5, 0, 7); g.fill(); g.fillStyle = l.got ? '#1b1b20' : '#fff'; g.textAlign = 'center'; g.font = 'bold 6px monospace'; g.fillText('SKATE'[i], 9 + i * 14, H - 9.8); }
        g.textAlign = 'right'; g.font = '7px monospace'; s.goals.forEach((gl, i) => { g.fillStyle = gl.done ? '#4ae87a' : '#fff'; g.fillText((gl.done ? '✓ ' : '○ ') + gl.t, W - 5, 34 + i * 9); });
        g.textAlign = 'left'; g.font = '6px monospace'; g.fillStyle = '#ffe9a0'; g.fillText('GAB ' + s.gab + '/' + P.gab.length, 5, H - 20); if (P.hoors.length) { g.fillStyle = '#ff9ade'; g.fillText('HOORS ' + s.hoors + '/' + P.hoors.length, 72, H - 20); }
        P.npcs.forEach(n => { const q = s.proj && s.proj.R.project(n.x, 1.75, n.z); if (q) { g.textAlign = 'center'; g.font = 'bold 5px monospace'; g.fillStyle = 'rgba(4,10,18,.72)'; g.fillRect(q[0] - n.who.length * 2.4 - 2, q[1] - 8, n.who.length * 4.8 + 4, 7); g.fillStyle = n.col; g.fillText(n.who, q[0], q[1] - 2); } });
        if (C.coachOn && !s.card) { const cw = 114, cx = W - cw - 4, cy = 74; g.fillStyle = 'rgba(4,10,18,.82)'; g.fillRect(cx, cy, cw, 122); g.fillStyle = look.accent; g.fillRect(cx, cy, cw, 1); g.textAlign = 'left'; g.font = 'bold 6px monospace'; g.fillStyle = look.accent; g.fillText('COMBO COACH', cx + 5, cy + 9);
            const active = s.state === 'air' ? 1 : s.state === 'grind' ? 3 : s.state === 'manual' ? 4 : s.specialOn ? 6 : 0;
            coach.forEach((c, i) => { const yy = cy + 14 + i * 15; if (i === active) { g.fillStyle = 'rgba(255,255,255,.16)'; g.fillRect(cx + 2, yy, cw - 4, 14); } g.fillStyle = i === active ? look.accent : 'rgba(255,255,255,.22)'; g.fillRect(cx + 5, yy + 2, 11, 10); g.fillStyle = i === active ? '#101820' : '#fff'; g.font = 'bold 6px monospace'; g.textAlign = 'center'; g.fillText(String(c.key || '?').slice(0, 3), cx + 10.5, yy + 9.5); g.textAlign = 'left'; g.fillStyle = i === active ? '#fff' : 'rgba(255,255,255,.78)'; g.font = 'bold 6px monospace'; g.fillText(c.name.toUpperCase().slice(0, 12), cx + 20, yy + 6); g.font = '5px monospace'; g.fillStyle = i === active ? '#ffe9a0' : 'rgba(255,255,255,.5)'; g.fillText((c.combo || '').slice(0, 24), cx + 20, yy + 12); }); }
        g.fillStyle = 'rgba(255,255,255,.2)'; g.fillRect(5, H - 5, W - 10, 2); g.fillStyle = look.accent; g.fillRect(5, H - 5, (W - 10) * clamp(s.z / P.len, 0, 1), 2);
        if (s.status !== 'play') { g.fillStyle = 'rgba(3,8,18,.78)'; g.fillRect(0, H / 2 - 37, W, 74); g.textAlign = 'center'; g.fillStyle = s.status === 'win' ? '#65ff95' : '#ff6a6a'; g.font = 'bold 17px monospace'; g.fillText(s.status === 'win' ? 'SESSION COMPLETE' : 'SESSION OVER', W / 2, H / 2 - 5); g.font = '8px monospace'; g.fillStyle = '#fff'; g.fillText('SCORE ' + s.score + '   BEST COMBO ' + s.best + '   LETTERS ' + s.letters + '/5', W / 2, H / 2 + 13); g.fillStyle = '#9fb0c8'; g.fillText('Press Z for another run', W / 2, H / 2 + 27); }
        g.restore();
    };
    const project = (x, y, z) => { const q = s.proj && s.proj.R.project(x, y, z); return q ? [q[0], q[1]] : null; };
    return { s, C, P, spot, T, coach, story, step, restart, draw,
        pick: (mx, my) => {
            const me = project(s.x, s.y + .9, s.z); if (me && Math.hypot(mx - me[0], my - me[1]) < 36) return { src: 'skater', kind: 'skater', label: 'Your skater and board' };
            for (let i = 0; i < P.letters.length; i++) { const q = project(P.letters[i].x, P.letters[i].y, P.letters[i].z); if (q && Math.hypot(mx - q[0], my - q[1]) < 20) return { src: 'letter:' + i, kind: 'letter', idx: i, label: 'SKATE letter ' + (i + 1) }; }
            for (let i = 0; i < P.rails.length; i++) { const r = P.rails[i], a = project(r.x, r.y, r.z0), b = project(r.x, r.y, r.z1); if (a && b && mx > Math.min(a[0], b[0]) - 8 && mx < Math.max(a[0], b[0]) + 8 && my > Math.min(a[1], b[1]) - 12 && my < Math.max(a[1], b[1]) + 12) return { src: 'rail:' + i, kind: 'rail', idx: i, label: (r.kind === 'ledge' ? 'Ledge' : 'Rail') + ' ' + (i + 1) }; }
            return { src: 'park', kind: 'park', label: 'The 3D park' };
        } };
};
    return S3; })();

    A.NRSkate = Sk3;
    A.DEFAULTS.skate = Sk3.DEFAULTS;
    A.MODES.skate = { name: 'Skateboarding (3D park / THPS-style)', controls: 'Up/W push, Left/Right steer, Down brake, hold Z then release to ollie. Air: Left/Right spin, X flip (chain X for another flip), Z+X advanced flip, C grab or rail grind (Z+C advanced), V full-meter special, R at a wall for a wall ride. Vert: R right after a vert landing reverts and keeps the combo alive, R on the way up a vert ramp stalls on the lip (Z drops back in)', genres: ['skateboarding', 'trick_sports'] };
    A.skate = (cfg, o) => Sk3.create(cfg, o);

    /* ---------------------------------------------------------------- rail shooter (light-gun style, on a fixed path). Built from the three big names of the genre:
     * cover rail shooter (duck behind cover to reload and dodge, enemies telegraph before they fire), cover rail shooter (civilians you must not shoot, weak points / headshots, boss with a moving core)
     * and horizon-wave rail shooter (waves arriving from the horizon, combo chains for clean streaks). Arrows move the reticle, Z fires, hold X for cover (reloads). */
    /* design = { waves: [{ grunts, civilians (do not shoot), hp, speed .6-1.8, fire (frames between shots, 40-200) }], boss: { hp, fire }, theme: { wall, floor, lines } } */
    A.RAIL_DESIGN = () => ({ waves: [{ grunts: 4, civilians: 0, hp: 1, speed: 1, fire: 100 }, { grunts: 5, civilians: 2, hp: 1, speed: 1, fire: 90 }, { grunts: 6, civilians: 2, hp: 2, speed: 1.1, fire: 80 }, { grunts: 8, civilians: 3, hp: 2, speed: 1.2, fire: 70 }], boss: { hp: 14, fire: 80 }, theme: { wall: '#2b3b52', floor: '#1a2230', lines: '#3d5272' } });
    A.rail = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.rail, cfg), r = rng(o.seed || 1), s = { status: 'play', score: 0, hp: C.hp, ammo: C.mag, wave: 0, cx: W / 2, cy: H / 2 - 20, cover: false, combo: 0, best: 0, en: [], t: 0, last: {}, msg: '', msgT: 0, spawnT: 40, left: 0, killed: 0, shots: 0, hits: 0, boss: null, reloadT: 0, flash: 0 }, edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        const RD = C.design && Array.isArray(C.design.waves) && C.design.waves.length ? C.design : null, NW = RD ? RD.waves.length : C.waves, BH = RD && RD.boss ? RD.boss.hp : C.bossHp;
        const spawnWave = () => { s.wave++; const w = RD && RD.waves[s.wave - 1]; const n = w ? w.grunts : 3 + s.wave + (C.difficulty > 1 ? 1 : 0); s.left = n; s.civQ = w ? w.civilians : 0; if (s.wave > NW) { s.boss = { kind: 'boss', x: W / 2, y: 100, z: .25, hp: BH, max: BH, fireT: RD && RD.boss ? RD.boss.fire : 90, tel: 0, dir: 1, core: 0 }; s.en.push(s.boss); s.msg = 'BOSS!'; s.msgT = 90; } else { s.msg = 'WAVE ' + s.wave; s.msgT = 70; } };
        spawnWave();
        const add = () => { const w = RD && RD.waves[s.wave - 1], civ = w ? (s.civQ > 0 && r() < s.civQ / (s.civQ + s.left)) : (r() < C.civilians && s.wave > 1); if (w && civ) s.civQ--; s.en.push({ kind: civ ? 'civ' : 'grunt', x: 40 + r() * (W - 80), y: 90 + r() * 70, z: .08, hp: civ ? 1 : (w ? w.hp : 1 + (s.wave > 3 ? 1 : 0)), fireT: w ? Math.round(w.fire * (.8 + r() * .4)) : 70 + Math.floor(r() * 60), tel: 0, vx: (r() - .5) * .8, dead: 0, sp: w ? w.speed : 1 }); };
        return { s, C, step(k) {
            if (s.status !== 'play') return; s.t++; if (s.msgT > 0) s.msgT--; if (s.flash > 0) s.flash--;
            s.cover = !!k.x; s.cx = clamp(s.cx + ax(k) * C.reticleSpeed, 6, W - 6); if (!s.cover) s.cy = clamp(s.cy + ay(k) * C.reticleSpeed, 40, H - 30);
            if (s.cover) { if (s.ammo < C.mag && s.t % 6 === 0) s.ammo++; }
            else if (edge(k, 'z')) {
                if (s.ammo <= 0) { s.msg = 'RELOAD: TAKE COVER'; s.msgT = 40; }
                else { s.ammo--; s.shots++; let tgt = null, best = 9; for (const e of s.en) { if (e.dead) continue; const sc = .35 + e.z * 1.1, bs = e.kind === 'boss', w = 22 * sc * (bs ? 2.6 : 1), h = 44 * sc * (bs ? 2.4 : 1), dx = Math.abs(s.cx - e.x), dy = s.cy - (e.y - h / 2); if (dx < w / 2 + 2 && Math.abs(dy) < h / 2 + 2 && e.z > (tgt ? tgt.z : -1)) { tgt = e; best = dy; } }
                    if (tgt) { const sc = .35 + tgt.z * 1.1, h = 44 * sc, head = s.cy < tgt.y - h * .22, weak = tgt.kind === 'boss' ? Math.abs(s.cx - (tgt.x + Math.sin(s.t / 14) * 26 * sc)) < 7 * sc : head;
                        if (tgt.kind === 'civ') { tgt.dead = 20; s.hp--; s.combo = 0; s.score = Math.max(0, s.score - 300); s.msg = 'DO NOT SHOOT CIVILIANS'; s.msgT = 60; s.flash = 8; }
                        else { s.hits++; tgt.hp -= weak ? 2 : 1; s.combo++; s.best = Math.max(s.best, s.combo); if (tgt.hp <= 0) { tgt.dead = 20; s.killed++; s.score += (tgt.kind === 'boss' ? 5000 : weak ? 250 : 100) * (1 + Math.min(4, Math.floor(s.combo / 4))); if (tgt.kind !== 'boss') s.left--; if (weak) { s.msg = 'HEADSHOT'; s.msgT = 30; } } else s.score += 20; } }
                    else s.combo = 0; } }
            if (s.spawnT > 0) s.spawnT--; else if (s.left - s.en.filter(e => !e.dead && e.kind !== 'civ' && e.kind !== 'boss').length > 0 && s.en.filter(e => !e.dead).length < 4 && !s.boss) { add(); s.spawnT = Math.max(24, 70 - s.wave * 6); }
            for (const e of s.en) {
                if (e.dead) { if (e.dead > 0 && --e.dead === 0) e.dead = -1; continue; }
                if (e.kind === 'boss') { e.x += e.dir * 1.1; if (e.x > W - 70 || e.x < 70) e.dir = -e.dir; e.z = Math.min(.7, e.z + .0008); }
                else { e.z = Math.min(.9, e.z + (e.kind === 'civ' ? .0016 : (.0022 + s.wave * .0002) * (e.sp || 1))); e.x = clamp(e.x + (e.vx || 0), 20, W - 20); }
                if (e.kind === 'civ') { if (e.z >= .9) e.dead = 1, e.gone = true; continue; }
                if (--e.fireT <= 0 && e.tel === 0) { e.tel = 28; } if (e.tel > 0 && --e.tel === 0) { if (!s.cover) { s.hp -= e.kind === 'boss' ? 2 : 1; s.combo = 0; s.flash = 10; s.msg = 'HIT'; s.msgT = 20; } e.fireT = e.kind === 'boss' ? 80 : 90 + Math.floor(r() * 50) - s.wave * 3; }
            }
            s.en = s.en.filter(e => e.dead !== -1);
            if (s.hp <= 0) s.status = 'lose';
            else if (s.boss && s.boss.dead) { s.status = 'win'; s.score += s.hp * 500; }
            else if (!s.boss && s.left <= 0 && !s.en.some(e => !e.dead && e.kind === 'grunt')) { if (s.wave <= NW) spawnWave(); }
        }, draw(g) {
            g.fillStyle = RD && RD.theme ? RD.theme.floor : '#1a2230'; g.fillRect(0, 0, W, H); g.fillStyle = RD && RD.theme ? RD.theme.wall : '#2b3b52'; g.fillRect(0, 0, W, 90); g.strokeStyle = RD && RD.theme ? RD.theme.lines : '#3d5272'; for (let i = 0; i < 9; i++) { g.beginPath(); g.moveTo(W / 2, 80); g.lineTo(i * 40, H); g.stroke(); } for (let i = 0; i < 6; i++) { const y = 90 + i * i * 4 + (s.t % 20) * i * .4; g.beginPath(); g.moveTo(0, y); g.lineTo(W, y); g.stroke(); }
            for (const e of s.en.slice().sort((a, b) => a.z - b.z)) { const sc = .35 + e.z * 1.1, w = 22 * sc, h = 44 * sc * (e.kind === 'boss' ? 2.4 : 1), wd = w * (e.kind === 'boss' ? 2.6 : 1); if (e.dead) { g.globalAlpha = e.dead / 20; }
                g.fillStyle = e.kind === 'civ' ? '#6ac46a' : e.kind === 'boss' ? '#8a3a3a' : e.tel ? '#ff5a5a' : '#c46a3a'; g.fillRect(e.x - wd / 2, e.y - h, wd, h); g.fillStyle = '#e8c8a0'; g.fillRect(e.x - wd * .22, e.y - h - 8 * sc, wd * .44, 8 * sc); if (e.kind === 'boss') { g.fillStyle = '#ffd24a'; g.fillRect(e.x + Math.sin(s.t / 14) * 26 * sc - 4, e.y - h * .6, 8, 8); fillText(g, 'BOSS ' + e.hp + '/' + e.max, e.x, e.y - h - 12, '#fff', 8, 'center'); }
                if (e.tel) fillText(g, '!', e.x, e.y - h - 12, '#ff0', 12, 'center'); g.globalAlpha = 1; }
            if (s.cover) { g.fillStyle = '#3b3b44'; g.fillRect(0, H - 90, W, 90); fillText(g, 'COVER  (RELOADING)', W / 2, H - 50, '#9ab', 9, 'center'); }
            else { g.strokeStyle = s.flash ? '#f55' : '#fff'; g.beginPath(); g.arc(s.cx, s.cy, 9, 0, 6.3); g.moveTo(s.cx - 14, s.cy); g.lineTo(s.cx + 14, s.cy); g.moveTo(s.cx, s.cy - 14); g.lineTo(s.cx, s.cy + 14); g.stroke(); }
            fillText(g, 'HP ' + s.hp + '  AMMO ' + s.ammo + '/' + C.mag + '  SCORE ' + s.score, 4, 12, '#fff', 9); fillText(g, 'WAVE ' + Math.min(s.wave, NW + 1) + '  COMBO ' + s.combo, W - 4, 12, '#fc6', 9, 'right'); if (s.msgT > 0) fillText(g, s.msg, W / 2, 60, '#ff0', 12, 'center'); end(g, s); } };
    };
    /* ---------------------------------------------------------------- baseball: you bat, the computer pitches. Pitch types (fastball, curve, changeup), timing + height contact, ground / fly / line-drive outcomes,
     * balls and strikes, walks, base running, innings. References: MLB The Show (timing-and-zone batting), Backyard Baseball (simple, readable, kid-friendly rules), Baseball Stars (arcade rules). */
    /* design = { pitcher: { name, pitches: { fastball, curve, change, slider: true/false }, strikeRate .3-.9, speed .7-1.4 }, field: { grass, sky, dirt colours }, you / cpu: team names } */
    A.BASEBALL_DESIGN = () => ({ you: 'Sandlot', cpu: 'Rivals', pitcher: { name: 'Big Lefty', pitches: { fastball: true, curve: true, change: true, slider: true }, strikeRate: .62, speed: 1 }, field: { grass: '#4a9a4a', sky: '#7fb8e8', dirt: '#b08a5a' } });
    A.baseball = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.baseball, cfg), r = rng(o.seed || 1), s = { status: 'play', score: 0, cpu: 0, inning: 1, top: false, outs: 0, balls: 0, strikes: 0, bases: [0, 0, 0], pitch: null, wait: 50, bx: 0, by: 0, swing: 0, result: '', resT: 0, hits: 0, hr: 0, last: {}, aim: 0, bat: 0, phase: 'wait' }, edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        const PITCHES = { fastball: { f: 38, curve: 0, name: 'FASTBALL' }, curve: { f: 50, curve: 1, name: 'CURVEBALL' }, change: { f: 62, curve: 0, name: 'CHANGEUP' }, slider: { f: 44, curve: -1, name: 'SLIDER' } }, names = Object.keys(PITCHES);
        const advance = n => { let runs = 0; for (let i = 2; i >= 0; i--) if (s.bases[i]) { const to = i + n; s.bases[i] = 0; if (to >= 3) runs++; else s.bases[to] = 1; } if (n >= 4) runs++; else if (n >= 1) s.bases[n - 1] = 1; s.score += runs; return runs; };
        const walk = () => { if (s.bases[0] && s.bases[1] && s.bases[2]) s.score++; else if (s.bases[0] && s.bases[1]) s.bases[2] = 1; else if (s.bases[0]) s.bases[1] = 1; s.bases[0] = 1; };
        const out = () => { s.outs++; s.balls = s.strikes = 0; if (s.outs >= 3) endHalf(); };
        const endHalf = () => { s.outs = s.balls = s.strikes = 0; s.bases = [0, 0, 0]; let runs = 0; for (let i = 0; i < 3; i++) if (r() < C.cpuSkill / 3.4 && r() < .85) runs += 1 + (r() < .2 ? 1 : 0); runs = Math.min(runs, 4); s.cpu += runs; s.result = 'CPU SCORES ' + runs; s.resT = 80; s.inning++; if (s.inning > C.innings) s.status = s.score > s.cpu ? 'win' : 'lose'; };
        const strike = () => { s.strikes++; s.balls >= 0 && s.strikes >= 3 && (s.result = 'STRIKE OUT', s.resT = 50, out()); };
        const ballc = () => { s.balls++; if (s.balls >= 4) { walk(); s.result = 'WALK', s.resT = 50; s.balls = s.strikes = 0; } };
        const BD = C.design && C.design.pitcher ? C.design : null, on = BD ? names.filter(n => BD.pitcher.pitches[n]) : names, pn = on.length ? on : names;
        const throwPitch = () => { const p0 = PITCHES[pn[Math.floor(r() * pn.length)]], p = BD ? Object.assign({}, p0, { f: Math.max(20, Math.round(p0.f / (BD.pitcher.speed || 1))) }) : p0, strike_ = r() < (BD ? BD.pitcher.strikeRate : .62), ty = strike_ ? (r() - .5) * 60 : (r() < .5 ? -1 : 1) * (55 + r() * 25), tx = strike_ ? (r() - .5) * 50 : (r() - .5) * 120; s.pitch = { p, f: 0, tx, ty, strike: strike_ && Math.abs(ty) < 40 && Math.abs(tx) < 30 }; s.phase = 'pitch'; };
        return { s, C, step(k) {
            if (s.status !== 'play') return; if (s.resT > 0) s.resT--; if (s.swing > 0) s.swing--;
            s.bx = clamp(s.bx + ax(k) * 2.4, -50, 50); s.by = clamp(s.by + ay(k) * 2.4, -50, 50);
            if (s.phase === 'wait') { if (--s.wait <= 0) throwPitch(); return; }
            if (s.phase === 'run') { if (--s.wait <= 0) s.phase = 'wait', s.wait = 40; return; }
            const P = s.pitch; P.f++; const t = P.f / P.p.f;
            if (edge(k, 'z') && !P.swung) { P.swung = true; s.swing = 12; const dt = (P.f - (P.p.f - 3)) / P.p.f, bx = P.tx + P.p.curve * 18 * t * (1 - t) * 3, dyv = Math.abs(P.ty - s.by), dxv = Math.abs(bx - s.bx);
                if (Math.abs(dt) < .13 && dyv < 24 + C.contact * 4 && dxv < 40) { const q = 1 - Math.abs(dt) / .13 * .6 - dyv / 80, power = clamp(q + C.power * .1 + (s.by < P.ty ? .1 : -.05), .05, 1.2); P.hit = { q, power, pull: dt < -.04 ? -1 : dt > .04 ? 1 : 0, lift: clamp((P.ty - s.by) / 30, -1, 1) };
                    const d = power * 330 * (.7 + (1 - Math.abs(P.ty - s.by) / 60) * .3); s.hits++;
                    if (Math.abs(P.hit.pull) > .5 && q < .45) { s.result = 'FOUL'; s.resT = 40; if (s.strikes < 2) s.strikes++; P.done = true; }
                    else if (q < .28) { s.result = P.hit.lift < 0 ? 'GROUND OUT' : 'POP OUT'; s.resT = 50; out(); P.done = true; }
                    else if (d > 300 && q > .6) { s.result = 'HOME RUN!'; s.hr++; advance(4); s.resT = 80; P.done = true; s.phase = 'run'; s.wait = 60; }
                    else if (d > 230) { s.result = 'TRIPLE'; advance(3); s.resT = 60; P.done = true; s.phase = 'run'; s.wait = 50; }
                    else if (d > 160) { s.result = 'DOUBLE'; advance(2); s.resT = 60; P.done = true; s.phase = 'run'; s.wait = 50; }
                    else if (d > 90) { s.result = 'SINGLE'; advance(1); s.resT = 60; P.done = true; s.phase = 'run'; s.wait = 50; }
                    else { s.result = 'FLY OUT'; s.resT = 50; out(); P.done = true; } }
                else { P.whiff = true; } }
            if (P.f >= P.p.f + 4) { if (!P.done) { if (P.swung) { s.result = 'STRIKE (SWING)'; s.resT = 40; strike(); } else if (P.strike) { s.result = 'STRIKE (LOOKING)'; s.resT = 40; strike(); } else { s.result = 'BALL'; s.resT = 40; ballc(); } } s.pitch = null; if (s.phase === 'pitch') { s.phase = 'wait'; s.wait = 36; } if (s.status === 'play' && s.phase === 'wait' && s.outs === 0 && s.balls === 0 && s.strikes === 0 && s.resT > 0) s.wait = 70; }
        }, draw(g) {
            g.fillStyle = BD && BD.field ? BD.field.grass : '#4a9a4a'; g.fillRect(0, 0, W, H); g.fillStyle = BD && BD.field ? BD.field.sky : '#7fb8e8'; g.fillRect(0, 0, W, 70); g.fillStyle = BD && BD.field ? BD.field.dirt : '#b08a5a'; g.beginPath(); g.moveTo(W / 2 - 70, 90); g.lineTo(W / 2 + 70, 90); g.lineTo(W - 20, H); g.lineTo(20, H); g.closePath(); g.fill();
            g.strokeStyle = '#fff'; g.strokeRect(W / 2 - 30, 150 - 40, 60, 80); const P = s.pitch; if (P) { const t = P.f / P.p.f, bx = W / 2 + (P.tx * t) + P.p.curve * 18 * t * (1 - t) * 3, by = 100 + (150 + P.ty - 100) * t, sc = .25 + t * 1; g.fillStyle = '#fff'; g.beginPath(); g.arc(bx, by, 6 * sc, 0, 6.3); g.fill(); }
            g.strokeStyle = s.swing ? '#fc6' : '#fff'; g.lineWidth = 3; g.beginPath(); g.moveTo(W / 2 + s.bx - 30, 150 + s.by + 10); g.lineTo(W / 2 + s.bx + 30, 150 + s.by - 10 * (s.swing ? -1 : 1)); g.stroke(); g.lineWidth = 1;
            g.fillStyle = 'rgba(0,0,0,.55)'; g.fillRect(0, 0, W, 26); fillText(g, `INN ${s.inning}/${C.innings}  ${BD && BD.you ? BD.you.toUpperCase() : 'YOU'} ${s.score}  ${BD && BD.cpu ? BD.cpu.toUpperCase() : 'CPU'} ${s.cpu}  OUTS ${s.outs}  B ${s.balls} S ${s.strikes}`, 4, 11, '#fff', 8); fillText(g, 'BASES ' + s.bases.map((b, i) => b ? i + 1 : '-').join(' '), 4, 22, '#fc6', 8); if (P) fillText(g, P.p.name, W - 4, 22, '#9cf', 8, 'right'); if (s.resT > 0) fillText(g, s.result, W / 2, 120, '#ff0', 14, 'center'); end(g, s); } };
    };

    /* ---------------------------------------------------------------- god sim (PC version of the DS "Cosmos Keeper"): 12 stages of known history, Big Bang to Singularity. Tap for the stage resource, buy upgrades that earn on their own,
     * and pick one trait per slot (Evolution): traits whose environment matches the stage give a bonus. Stage data comes from NRGodSim (the same data the DS ROM uses). The ending depends on how well your traits fit each stage (household-style care). */
    A.godsim = (cfg, o) => {
        const GS = (typeof module !== 'undefined' && typeof require === 'function') ? require('./nrgodsim.js') : root.NRGodSim;
        const C = Object.assign({}, A.DEFAULTS.godsim, cfg), S = GS.STAGES, s = { status: 'play', score: 0, stage: 0, res: 0, total: 0, n: [0, 0, 0, 0, 0, 0], pick: [0, 0, 0], sel: 0, slot: 0, matches: 0, fit: 0, t: 0, last: {}, msg: '', msgT: 0, ending: -1, goal: 0, data: null }, edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        const begin = () => { s.data = GS.stageData(s.stage, C); s.goal = s.data.goal; s.res = 0; s.total = 0; s.n = [0, 0, 0, 0, 0, 0]; s.pick = [0, 0, 0]; s.sel = 0; s.slot = 0; };
        const fitOf = () => { const st = S[s.stage], env = st[3]; let m = 0; for (let i = 0; i < 3; i++) { const tr = st[9][i * 3 + s.pick[i]]; if (tr[1] === env) m += 1; else if (tr[1] === 255) m += .3; } return m; };
        const mult = () => 1 + .25 * fitOf();
        const cost = k => Math.round(s.data.ups[k].cost * Math.pow(1.15, s.n[k]));
        const income = () => { let v = 0; for (let k = 0; k < 6; k++) v += s.n[k] * s.data.ups[k].auto; return v * mult(); };
        begin();
        return { s, C, cost, income, mult, step(k) {
            if (s.status !== 'play') return; s.t++; if (s.msgT > 0) s.msgT--;
            if (edge(k, 'z')) { s.res += s.data.click * mult(); s.total += s.data.click * mult(); }
            if (edge(k, 'ArrowDown')) s.sel = (s.sel + 1) % 6; if (edge(k, 'ArrowUp')) s.sel = (s.sel + 5) % 6;
            if (edge(k, 'c')) s.slot = (s.slot + 1) % 3;
            if (edge(k, 'ArrowRight')) s.pick[s.slot] = (s.pick[s.slot] + 1) % 3; if (edge(k, 'ArrowLeft')) s.pick[s.slot] = (s.pick[s.slot] + 2) % 3;
            if (edge(k, 'x')) { const c = cost(s.sel); if (s.res >= c) { s.res -= c; s.n[s.sel]++; s.score += 5; } else { s.msg = 'NEED ' + c; s.msgT = 40; } }
            if (s.t % 60 === 0) { const v = income(); s.res += v; s.total += v; }
            if (s.total >= s.goal) { s.matches += fitOf(); s.score += 1000 * (s.stage + 1); s.fit++; s.msg = S[s.stage][0] + ' COMPLETE'; s.msgT = 90;
                if (s.stage >= S.length - 1) { const ratio = s.matches / (S.length * 3); s.ending = ratio < .2 ? 0 : ratio < .45 ? 1 : ratio < .7 ? 2 : 3; s.status = 'win'; s.score += 5000 * (s.ending + 1); } else { s.stage++; begin(); } }
        }, draw(g) {
            const st = S[s.stage], a = st[4], b = st[5], gr = g.createLinearGradient(0, 0, 0, H); gr.addColorStop(0, `rgb(${a})`); gr.addColorStop(1, `rgb(${b})`); g.fillStyle = gr; g.fillRect(0, 0, W, H);
            const ac = `rgb(${st[6]})`; g.fillStyle = ac; for (let i = 0; i < 24; i++) { const x = (i * 97 + s.t * (.2 + (i % 5) * .1)) % W, y = (i * 53) % 120; g.fillRect(x, y, 2, 2); }
            fillText(g, st[0] + '  ' + st[1], 6, 14, '#fff', 11); fillText(g, st[2] + ' ' + Math.floor(s.res) + '  (+' + income().toFixed(1) + '/s)', 6, 28, ac, 9);
            g.fillStyle = 'rgba(0,0,0,.5)'; g.fillRect(6, 34, W - 12, 6); g.fillStyle = ac; g.fillRect(6, 34, (W - 12) * Math.min(1, s.total / s.goal), 6); fillText(g, Math.floor(s.total) + ' / ' + s.goal, W / 2, 52, '#fff', 8, 'center');
            const r = 18 + 6 * Math.sin(s.t / 20); g.fillStyle = ac; g.beginPath(); g.arc(W - 70, 100, r + s.stage * 1.5, 0, 6.3); g.fill(); fillText(g, 'Z TAP', W - 70, 150, '#fff', 8, 'center');
            for (let k = 0; k < 6; k++) { const y = 62 + k * 17, on = k === s.sel; g.fillStyle = on ? 'rgba(255,255,255,.28)' : 'rgba(0,0,0,.4)'; g.fillRect(6, y, 190, 15); fillText(g, st[8][k] + ' x' + s.n[k], 10, y + 11, s.res >= cost(k) ? '#fff' : '#889', 8); fillText(g, String(cost(k)), 192, y + 11, '#fc6', 8, 'right'); }
            for (let i = 0; i < 3; i++) { const tr = st[9][i * 3 + s.pick[i]], good = tr[1] === st[3]; fillText(g, (i === s.slot ? '> ' : '  ') + st[7][i] + ': ' + tr[0], 6, 182 + i * 12, good ? '#9f9' : '#fff', 8); }
            fillText(g, 'ENV ' + GS.ENV[st[3]] + '  x' + mult().toFixed(2), 190, 182, '#cde', 8); fillText(g, st[10][s.stage % 2], 6, 226, '#cde', 7);
            if (s.msgT > 0) fillText(g, s.msg, W / 2, 120, '#fff', 12, 'center'); if (s.status === 'win') { g.fillStyle = 'rgba(0,0,0,.7)'; g.fillRect(0, 80, W, 70); fillText(g, GS.ENDINGS[s.ending], W / 2, 112, '#ffd24a', 16, 'center'); fillText(g, 'SCORE ' + s.score + '  (Z: again)', W / 2, 134, '#fff', 9, 'center'); }
        } };
    };

    /* ---------------------------------------------------------------- vehicle combat: a lap race where everyone is armed. References: armed vehicle combat (weapons, wrecking, special attacks), arcade kart racing (pickup crates, rubber banding, position),
     * armed vehicle combat (machine gun that overheats, homing missiles, mines). Player: Z machine gun (heat meter), X homing missile, C drop a mine, Up/Down gas / brake. Rivals: drive the lane, shoot back, drop mines when ahead.
     * You win by finishing the laps in the top 3 or by wrecking every rival; you lose when your car is wrecked or the clock runs out. */
    A.combat = (cfg, o) => {
        const C = Object.assign({}, A.DEFAULTS.combat, cfg), r = rng(o.seed || 1), total = 600, curveAt = [];
        const RD = C.design && Array.isArray(C.design.track) && C.design.track.length ? C.design : null;
        if (RD) { const sum = RD.track.reduce((n, q) => n + Math.max(1, q.len | 0), 0); let acc = 0, k = 0; for (let i = 0; i < total; i++) { while (k < RD.track.length - 1 && i >= (acc + Math.max(1, RD.track[k].len | 0)) / sum * total) { acc += Math.max(1, RD.track[k].len | 0); k++; } curveAt.push((RD.track[k].curve || 0) * .4); } }
        else for (let i = 0; i < total; i++) curveAt.push(Math.sin(i / (total / (C.curves * 2 * Math.PI))) * 1.6);
        const s = { status: 'play', score: 0, t: 0, z: 0, x: 0, v: 0, hp: C.hp, heat: 0, jam: 0, missiles: C.missiles, mines: C.mines, lap: 1, time: C.timeLimit, place: C.rivals + 1, wrecked: 0, hitsTaken: 0, gunHits: 0, missileHits: 0, mineHits: 0, picked: 0, crash: 0, msg: '', msgT: 0, last: {}, rivals: [], shots: [], missilesAir: [], minesOn: [], crates: [], fx: [] };
        const edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        const say = (m, t) => { s.msg = m; s.msgT = t || 60; };
        for (let i = 0; i < C.rivals; i++) s.rivals.push({ id: i, z: 6 + i * 5, x: (i % 3 - 1) * .5, v: 0, hp: C.rivalHp, top: C.maxSpeed * (.82 + .05 * (i % 4)) * C.difficulty, fireT: 90 + i * 20, mineT: 200 + i * 40, dead: 0, lane: (i % 3 - 1) * .5, flash: 0 });
        for (let i = 0; i < 28; i++) s.crates.push({ z: 30 + i * (total * C.laps / 28) + r() * 10, x: (r() - .5) * 1.5, kind: i % 4, got: 0 });
        const crateAt = c => c.z; const prog = e => e.z;
        const dmg = (e, n, by) => { if (e.dead) return; e.hp -= n; e.flash = 8; if (e.hp <= 0) { e.dead = 120; s.wrecked++; s.score += 500 + (by === 'missile' ? 200 : 0); say('WRECKED!', 70); s.fx.push({ z: e.z, x: e.x, t: 20 }); } };
        const hurt = (n, why) => { if (s.crash > 0 && why === 'crash') return; s.hp -= n; s.hitsTaken++; s.crash = why === 'crash' ? 20 : 8; s.v *= why === 'mine' ? .5 : .85; if (why === 'mine') say('MINE!', 40); };
        const rank = () => 1 + s.rivals.filter(e => !e.dead && prog(e) > s.z).length;
        return { s, C, step(k) {
            if (s.status !== 'play') return; s.t++; if (s.t % 60 === 0) s.time--; if (s.msgT > 0) s.msgT--; if (s.crash > 0) s.crash--;
            const cur = curveAt[Math.floor(s.z) % total], off = Math.abs(s.x) > 1.05;
            s.v = clamp(s.v + (k.ArrowUp ? 1.2 : k.ArrowDown ? -2.4 : -.5), 0, C.maxSpeed * (off ? .5 : 1)); s.x = clamp(s.x + ax(k) * .03 * (s.v / C.maxSpeed + .3) - cur * s.v / C.maxSpeed * .012, -1.8, 1.8); s.z += s.v / 240; s.score += Math.round(s.v / 60);
            // weapons
            s.heat = Math.max(0, s.heat - (s.jam ? .5 : .8)); if (s.jam > 0 && --s.jam === 0) s.heat = 0;
            if (k.z && s.jam === 0 && s.t % 5 === 0) { s.shots.push({ z: s.z + .2, x: s.x, own: 1, life: 28 }); s.heat += 7; if (s.heat >= 100) { s.jam = 90; say('OVERHEAT', 60); } }
            if (edge(k, 'x') && s.missiles > 0) { let tg = null, bd = 40; for (const e of s.rivals) { const d = e.z - s.z; if (!e.dead && d > 1 && d < bd && Math.abs(e.x - s.x) < .9) { tg = e; bd = d; } } s.missiles--; s.missilesAir.push({ z: s.z + .4, x: s.x, own: 1, tg, v: s.v / 240 + .55, life: 120 }); }
            if (edge(k, 'c') && s.mines > 0) { s.mines--; s.minesOn.push({ z: s.z - .6, x: s.x, own: 1 }); }
            for (const b of s.shots) { b.life--; b.z += b.own ? .5 : -.4; for (const e of s.rivals) if (b.own && !e.dead && b.life > 0 && Math.abs(e.z - b.z) < .55 && Math.abs(e.x - b.x) < .26) { dmg(e, C.gunDamage, 'gun'); b.life = 0; s.gunHits++; s.score += 20; } if (!b.own && b.life > 0 && Math.abs(b.z - s.z) < .5 && Math.abs(b.x - s.x) < .26) { hurt(C.gunDamage * .8, 'gun'); b.life = 0; } }
            s.shots = s.shots.filter(b => b.life > 0);
            for (const m of s.missilesAir) { m.life--; if (m.own) { m.z += m.v; if (m.tg && !m.tg.dead) m.x += clamp(m.tg.x - m.x, -.04, .04); for (const e of s.rivals) if (!e.dead && Math.abs(e.z - m.z) < .6 && Math.abs(e.x - m.x) < .3) { dmg(e, C.missileDamage, 'missile'); m.life = 0; s.missileHits++; s.score += 100; s.fx.push({ z: m.z, x: m.x, t: 14 }); } } else { m.z -= m.v; m.x += clamp(s.x - m.x, -.025, .025); if (Math.abs(m.z - s.z) < .6 && Math.abs(m.x - s.x) < .3) { hurt(C.missileDamage, 'missile'); m.life = 0; s.fx.push({ z: m.z, x: m.x, t: 14 }); } } }
            s.missilesAir = s.missilesAir.filter(m => m.life > 0);
            // mines hit whoever drives over them (never the one who dropped it for the first second)
            for (const m of s.minesOn) { m.age = (m.age || 0) + 1; for (const e of s.rivals) if (!e.dead && Math.abs(e.z - m.z) < .5 && Math.abs(e.x - m.x) < .3 && (!m.own || m.age > 30)) { dmg(e, C.mineDamage, 'mine'); m.gone = 1; s.mineHits += m.own ? 1 : 0; s.score += 80; s.fx.push({ z: m.z, x: m.x, t: 14 }); } if (!m.gone && !m.own && m.age > 20 && Math.abs(s.z - m.z) < .5 && Math.abs(s.x - m.x) < .3) { hurt(C.mineDamage, 'mine'); m.gone = 1; s.fx.push({ z: m.z, x: m.x, t: 14 }); } }
            s.minesOn = s.minesOn.filter(m => !m.gone);
            for (const c of s.crates) if (!c.got && Math.abs(c.z - s.z) < .5 && Math.abs(c.x - s.x) < .3) { c.got = 1; s.picked++; s.score += 50; if (c.kind === 0) { s.missiles = Math.min(9, s.missiles + 2); say('MISSILES +2'); } else if (c.kind === 1) { s.mines = Math.min(6, s.mines + 2); say('MINES +2'); } else if (c.kind === 2) { s.hp = Math.min(C.hp, s.hp + 30); say('REPAIR +30'); } else { s.v = Math.min(C.maxSpeed * 1.2, s.v + 25); say('NITRO'); } }
            for (const c of s.crates) if (c.got && c.z < s.z - 20) c.got = 0 || c.got;
            // rivals
            for (const e of s.rivals) {
                if (e.flash > 0) e.flash--; if (e.dead) { e.dead--; if (e.dead === 0) { e.dead = -1; } continue; } if (e.dead === -1) continue;
                const gap = s.z - e.z, rubber = gap > 8 ? 1.12 : gap < -10 ? .9 : 1; e.v = clamp(e.v + (e.top * rubber - e.v) * .05, 0, C.maxSpeed * 1.1); e.z += e.v / 240 * (1 - .15 * (Math.abs(e.x) > 1.05 ? 1 : 0));
                const ahead = -gap; if (ahead > 0 && ahead < 8 && Math.abs(e.x - s.x) < .3) e.lane = e.x + (e.x > s.x ? .45 : -.45); // block / swerve
                e.x += clamp(e.lane - e.x, -.015, .015); if (r() < .004) e.lane = (r() - .5) * 1.5; e.lane = clamp(e.lane, -.9, .9);
                if (Math.abs(e.z - s.z) < .5 && Math.abs(e.x - s.x) < .3) { hurt(6, 'crash'); e.v *= .7; dmg(e, 4, 'ram'); }
                if (--e.fireT <= 0) { const behind = gap > 0 && gap < 22 && Math.abs(e.x - s.x) < .5; if (behind) { if (r() < .35) s.missilesAir.push({ z: e.z, x: e.x, own: 0, v: .4, life: 90 }); else s.shots.push({ z: e.z + .3, x: e.x, own: 0, life: 22 }); } e.fireT = Math.max(25, Math.floor((90 - 25 * C.difficulty) + r() * 70)); }
                if (--e.mineT <= 0) { if (ahead > 0) s.minesOn.push({ z: e.z - .6, x: e.x, own: 0 }); e.mineT = 260 + Math.floor(r() * 200); }
            }
            s.fx = s.fx.filter(f => --f.t > 0);
            s.place = rank();
            if (s.hp <= 0) { s.status = 'lose'; say('WRECKED', 90); }
            if (s.z >= s.lap * total) { s.lap++; s.time += 25; s.score += 300; if (s.lap > C.laps) { s.status = s.place <= 3 ? 'win' : 'lose'; s.score += s.status === 'win' ? 1000 * (4 - s.place) + s.time * 10 : 0; } }
            if (s.rivals.length && s.rivals.every(e => e.dead)) { s.status = 'win'; s.score += 3000; }
            if (s.time <= 0 && s.status === 'play') s.status = 'lose';
        }, draw(g) {
            g.fillStyle = '#58b8ff'; g.fillRect(0, 0, W, H / 2); g.fillStyle = '#2a8a2a'; g.fillRect(0, H / 2, W, H / 2); let x = 0, dx = 0, y = H; const base = Math.floor(s.z), proj = [];
            for (let n = 1; n < 70; n++) { const i = (base + n) % total, sc = 1 / (n * .12 + .2), yy = H / 2 + (H / 2) * sc * .55, w = 150 * sc; dx += curveAt[i] * .35; x += dx; const cx = W / 2 + x * sc * 8 - s.x * w * .9; proj[n] = { cx, yy, w, sc }; if (yy > y) continue; g.fillStyle = (i % 6 < 3) ? '#3a8a3a' : '#2f7a2f'; g.fillRect(0, yy, W, y - yy + 1); g.fillStyle = (i % 6 < 3) ? '#d44' : '#eee'; g.fillRect(cx - w * 1.15, yy, w * 2.3, y - yy + 1); g.fillStyle = '#555'; g.fillRect(cx - w, yy, w * 2, y - yy + 1); if (i % 4 < 2) { g.fillStyle = '#ddd'; g.fillRect(cx - 2 * sc, yy, 4 * sc, y - yy + 1); } y = yy; }
            const at = (zz, xx, f) => { const n = Math.round(zz - s.z); if (n < 1 || n >= 70 || !proj[n]) return; const q = proj[n]; f(q.cx + xx * q.w, q.yy, q.sc); };
            for (const c of s.crates) if (!c.got) at(c.z, c.x, (px, py, sc) => { g.fillStyle = ['#ff8a2a', '#8a4aff', '#4ae87a', '#4ab8ff'][c.kind]; g.fillRect(px - 6 * sc * 1.5, py - 12 * sc * 1.5, 12 * sc * 1.5, 12 * sc * 1.5); });
            for (const m of s.minesOn) at(m.z, m.x, (px, py, sc) => { g.fillStyle = '#222'; g.fillRect(px - 6 * sc * 1.5, py - 4 * sc * 1.5, 12 * sc * 1.5, 4 * sc * 1.5); g.fillStyle = '#f33'; g.fillRect(px - sc, py - 5 * sc * 1.5, 2 * sc, 2 * sc); });
            for (const e of s.rivals.slice().sort((a, b) => b.z - a.z)) if (e.dead >= 0) at(e.z, e.x, (px, py, sc) => { const w = 20 * sc * 1.5, h = 14 * sc * 1.5; g.fillStyle = e.dead > 0 ? '#555' : e.flash % 2 ? '#fff' : C.color2; g.fillRect(px - w / 2, py - h, w, h); if (!e.dead) { g.fillStyle = '#300'; g.fillRect(px - w / 2, py - h - 4, w, 2); g.fillStyle = '#4f4'; g.fillRect(px - w / 2, py - h - 4, w * Math.max(0, e.hp) / C.rivalHp, 2); } });
            for (const b of s.shots) at(b.z, b.x, (px, py, sc) => { g.fillStyle = b.own ? '#ff0' : '#f84'; g.fillRect(px - 1, py - 8 * sc, 2, 3 * sc + 2); });
            for (const m of s.missilesAir) at(m.z, m.x, (px, py, sc) => { g.fillStyle = m.own ? '#fff' : '#f55'; g.fillRect(px - 2 * sc - 1, py - 8 * sc, 4 * sc + 2, 6 * sc + 2); });
            for (const f of s.fx) at(f.z, f.x, (px, py, sc) => { g.fillStyle = f.t % 4 < 2 ? '#fd4' : '#f63'; g.beginPath(); g.arc(px, py - 8 * sc, (20 - f.t) * sc + 3, 0, 6.3); g.fill(); });
            g.fillStyle = C.color; g.fillRect(W / 2 - 14 + (s.crash % 4 < 2 ? 0 : 3), H - 34, 28, 18); g.fillStyle = '#111'; g.fillRect(W / 2 - 16, H - 22, 6, 6); g.fillRect(W / 2 + 10, H - 22, 6, 6); if (s.heat > 0) { g.fillStyle = '#ff0'; g.fillRect(W / 2 - 2, H - 40, 4, 6); }
            g.fillStyle = 'rgba(0,0,0,.55)'; g.fillRect(0, 0, W, 24); fillText(g, 'HP', 4, 10, '#fff', 8); g.fillStyle = '#400'; g.fillRect(18, 3, 60, 7); g.fillStyle = s.hp > 30 ? '#4f4' : '#f44'; g.fillRect(18, 3, 60 * Math.max(0, s.hp) / C.hp, 7); fillText(g, 'HEAT', 4, 21, '#fff', 8); g.fillStyle = '#442'; g.fillRect(30, 15, 48, 5); g.fillStyle = s.jam ? '#f44' : '#fc4'; g.fillRect(30, 15, 48 * Math.min(1, s.heat / 100), 5);
            fillText(g, 'MISSILES ' + s.missiles + '  MINES ' + s.mines, 88, 10, '#fff', 8); fillText(g, 'POS ' + s.place + '/' + (C.rivals + 1) + '  LAP ' + Math.min(s.lap, C.laps) + '/' + C.laps + '  TIME ' + Math.max(0, s.time), 88, 21, '#fff', 8); fillText(g, 'SCORE ' + s.score, W - 4, 10, '#fff', 8, 'right'); fillText(g, Math.round(s.v) + ' km/h', W - 4, H - 4, '#fff', 9, 'right');
            if (s.msgT > 0) fillText(g, s.msg, W / 2, 60, '#fff', 12, 'center'); end(g, s); } };
    };
    A.create = (mode, cfg, o) => { if (!A[mode] || !A.DEFAULTS[mode]) throw new Error('unknown arcade mode: ' + mode); return A[mode](cfg || {}, o || {}); };
    /* Each engine's story gets its own screen signature: a mild tint, contrast, scanline and grain recipe.
       The Style lab's artLook scales it (grade = 0 turns the signature off; saturation/contrast/glow/dither are the
       same controls the 2D art already uses).  Applied after the game draws, before the shared vignette. */
    A.SIGNATURE = {
        shmup: { tint: [80, 220, 255], amt: .045, sat: 1.1, con: 1.06, scan: .18, grain: .012, glow: .25 },
        breakout: { tint: [255, 190, 90], amt: .03, sat: 1.12, con: 1.04, scan: .1, grain: .008 },
        race: { tint: [255, 160, 90], amt: .055, sat: 1.14, con: 1.07, scan: .12, grain: .01 },
        fps: { tint: [130, 180, 220], amt: .035, sat: .94, con: 1.1, scan: .16, grain: .02 },
        brawler: { tint: [255, 120, 80], amt: .04, sat: 1.12, con: 1.05, scan: .1, grain: .01 },
        falling: { tint: [170, 110, 255], amt: .04, sat: 1.08, con: 1.06, scan: .12, grain: .006 },
        money: { tint: [255, 205, 70], amt: .045, sat: 1.12, con: 1.06, scan: .12, grain: .006, glow: .1 },
        maze: { tint: [90, 240, 150], amt: .035, sat: 1.05, con: 1.04, scan: .1, grain: .006 },
        memory: { tint: [255, 160, 210], amt: .035, sat: 1.06, con: 1.02 },
        sim: { tint: [255, 220, 120], amt: .035, sat: 1.04, con: 1.02 },
        paint: { tint: [255, 150, 210], amt: .03, sat: 1.1, con: 1.01 },
        military: { tint: [180, 190, 120], amt: .045, sat: .9, con: 1.12, scan: .2, grain: .03 },
        craft: { tint: [255, 170, 170], amt: .04, sat: 1.08, con: 1.03 },
        hoops: { tint: [255, 150, 70], amt: .04, sat: 1.1, con: 1.04, scan: .08 },
        combat: { tint: [255, 120, 80], amt: .045, sat: 1.12, con: 1.08, scan: .14, grain: .02 },
        rail: { tint: [255, 190, 90], amt: .045, sat: 1.04, con: 1.08, scan: .14, grain: .016 },
        godsim: { tint: [160, 130, 255], amt: .05, sat: 1.12, con: 1.06, glow: .2 },
        baseball: { tint: [190, 230, 150], amt: .03, sat: 1.03, con: 1.03 },
        basketball: { tint: [255, 150, 70], amt: .04, sat: 1.1, con: 1.04, scan: .08 },
        skate: { tint: [255, 220, 110], amt: .04, sat: 1.1, con: 1.05, scan: .08 },
        room: { tint: [255, 90, 220], amt: .045, sat: 1.16, con: 1.06, scan: .14, glow: .25 },
        airhockey: { tint: [100, 230, 255], amt: .04, sat: 1.1, con: 1.05, scan: .1 },
        claw: { tint: [255, 130, 190], amt: .04, sat: 1.12, con: 1.05 },
        coloring: { tint: [255, 240, 230], amt: .025, sat: 1.06, con: 1.01 },
        alife: { tint: [190, 150, 255], amt: .04, sat: 1.08, con: 1.05, scan: .06, grain: .012, glow: .2 },
        life3d: { tint: [120, 220, 230], amt: .035, sat: 1.06, con: 1.04, scan: .04, grain: .008 },
        kartparty: { tint: [100, 200, 255], amt: .04, sat: 1.14, con: 1.06, scan: .06, grain: .008 },
        gradivus: { tint: [90, 240, 255], amt: .05, sat: 1.16, con: 1.08, scan: .2, grain: .014, glow: .3 },
        rpg3d: { tint: [255, 190, 110], amt: .045, sat: .96, con: 1.08, scan: .08, grain: .018 },
        warfare3d: { tint: [120, 190, 255], amt: .04, sat: .92, con: 1.1, scan: .1, grain: .02 },
        store3d: { tint: [180, 255, 210], amt: .035, sat: 1.02, con: 1.04, scan: .06, grain: .012 },
        sandbox3d: { tint: [255, 220, 130], amt: .04, sat: 1.12, con: 1.04, scan: .04, grain: .006 },
        side3d: { tint: [255, 170, 100], amt: .045, sat: 1.12, con: 1.05, scan: .05, grain: .006 }
    };
    A.post = (ctx, cfg, mode) => {
        if (!ctx || typeof ctx.getImageData !== 'function' || typeof ctx.putImageData !== 'function') return false;
        const al = (cfg && cfg.artLook) || {}, sig = A.SIGNATURE[mode] || { tint: [210, 220, 240], amt: .02, sat: 1.03, con: 1.02 };
        const strength = al.grade == null ? 1 : clamp(+al.grade || 0, 0, 2); if (strength <= .001) return false;
        const three = /3d$/.test(String(mode)) || mode === 'alife', damp = three ? .5 : 1;
        const sat = Math.max(0, Math.min(3, 1 + ((sig.sat - 1) + ((al.saturation == null ? 1 : al.saturation) - 1) * damp) * strength));
        const con = Math.max(.4, Math.min(3, 1 + ((sig.con - 1) + ((al.contrast == null ? 1 : al.contrast) - 1) * damp) * strength));
        const scan = Math.min(.45, ((al.scanlines ? .22 * damp : 0) + (sig.scan || 0)) * strength);
        const grain = Math.min(.12, ((al.grain || 0) * .55 * damp + (sig.grain || 0)) * strength);
        const glow = Math.min(.8, ((al.glow || 0) * .65 * damp + (sig.glow || 0)) * strength);
        const dith = Math.min(.9, (al.dither || 0) * .45 * damp * strength);
        const amt = (sig.amt || .02) * strength * (three ? .72 : 1), tint = sig.tint || [210, 220, 240];
        if (Math.abs(sat - 1) < .002 && Math.abs(con - 1) < .002 && !scan && !grain && !glow && !dith && !amt) return false;
        let img; try { img = ctx.getImageData(0, 0, ctx.canvas ? ctx.canvas.width : W, ctx.canvas ? ctx.canvas.height : H); } catch (e) { return false; }
        if (!img || !img.data) return false; const d = img.data, iw = img.width, ih = img.height; if (!iw || !ih || iw * ih > 400000) return false;
        A._postFrame = (A._postFrame || 0) + 1; const f = A._postFrame, step = dith ? 24 - dith * 16 : 0;
        for (let y = 0; y < ih; y++) {
            const line = (scan && y % 3 === 0) ? 1 - scan * .28 : 1;
            for (let x = 0; x < iw; x++) {
                const i = (y * iw + x) * 4; if (!d[i + 3]) continue;
                let r = d[i], g = d[i + 1], b = d[i + 2];
                const l = (r + g + b) / 3; r = l + (r - l) * sat; g = l + (g - l) * sat; b = l + (b - l) * sat;
                r = (r - 128) * con + 128 + tint[0] * amt; g = (g - 128) * con + 128 + tint[1] * amt; b = (b - 128) * con + 128 + tint[2] * amt;
                if (glow) { const br = Math.max(0, (l - 145) / 110); r += (255 - r) * br * glow; g += (245 - g) * br * glow; b += (220 - b) * br * glow; }
                if (step) { const checker = ((x + y) & 1) * step * .12; r = Math.round(r / step) * step + checker; g = Math.round(g / step) * step + checker; b = Math.round(b / step) * step + checker; }
                if (grain) { const n = (((x * 73856093) ^ (y * 19349663) ^ (f * 83492791)) & 255) / 255 - .5; r += n * grain * 70; g += n * grain * 70; b += n * grain * 70; }
                d[i] = r * line; d[i + 1] = g * line; d[i + 2] = b * line;
            }
        }
        try { ctx.putImageData(img, 0, 0); } catch (e) { return false; }
        return true;
    };
    /* ---- a standard PlayStation / Xbox pad, read as the same keys a keyboard fills ----
     * The engine only ever sees one `keys` object, so the studio preview, the exported page and the desktop build all get a
     * pad from this one place. PlayStation layout, the Tekken default: Square 1 left punch, Triangle 2 right punch, Cross 3
     * left kick, Circle 4 right kick, L1 strafe, R1 crouch (the d modifier), L2 aim, R2 fire, L3 jump, R3 armour ability,
     * Create killstreak, Options the start menu, D-pad the directions. A.device remembers the last device used, so the
     * start menu can print SQUARE and OPTIONS instead of Z and ENTER. */
    A.device = 'kbd';
    A.padMap = (p, k) => {
        const b = i => !!(p && p.buttons && p.buttons[i] && (p.buttons[i].pressed || p.buttons[i].value > .5));
        const a = i => (p && p.axes && +p.axes[i]) || 0;
        const m = {}; const set = (n, on) => { if (on) m[n] = true; };
        set('ArrowLeft', a(0) < -.45 || b(14)); set('ArrowRight', a(0) > .45 || b(15));
        set('ArrowUp', a(1) < -.45 || b(12)); set('ArrowDown', a(1) > .45 || b(13));
        set('z', b(2) || b(7)); set('x', b(3)); set('c', b(0)); set('v', b(1));
        set('Shift', b(4)); set('Control', b(5)); set('f', b(6));
        set('Space', b(10)); set('q', b(11)); set('r', b(8));
        set('Enter', b(9)); set('Start', b(9));
        const prev = k.__pad;
        if (prev) for (const n of Object.keys(prev)) if (!m[n]) k[n] = false;
        for (const n of Object.keys(m)) k[n] = true;
        k.__pad = m;
        if (Object.keys(m).length) A.device = 'pad';
        return m;
    };
    A.pollPad = k => {
        try {
            if (typeof navigator === 'undefined' || !navigator.getGamepads) return null;
            const p = [...navigator.getGamepads()].filter(q => q && q.connected)[0];
            return p ? A.padMap(p, k) : null;
        } catch (e) { return null; }
    };
    /* browser loop: A.play(canvas, mode, cfg, {keys}) */
    A.play = (canvas, mode, cfg, o = {}) => {
        canvas.width = W; canvas.height = H; const g = canvas.getContext('2d'), keys = o.keys || {}; let G = A.create(mode, cfg, { seed: o.seed }), acc = 0, last = performance.now(), raf = 0, stopped = false, zWas = false;
        const pollPads = () => { try { const ps = (typeof navigator !== 'undefined' && navigator.getGamepads) ? [...navigator.getGamepads()].filter(p => p && p.connected) : []; if (!ps.length) { keys.gp = []; return; } const b = (p, i) => !!(p.buttons[i] && (p.buttons[i].pressed || p.buttons[i].value > .5)); keys.gp = ps.slice(0, 4).map(p => ({ ax: Math.abs(p.axes[0]) > .25 ? p.axes[0] : (b(p, 15) ? 1 : b(p, 14) ? -1 : 0), gas: b(p, 0) || b(p, 7), brake: b(p, 1) || b(p, 6), item: b(p, 2) || b(p, 3) || b(p, 5), any: p.buttons.some(x => x.pressed) })); if (ps[0]) A.padMap(ps[0], keys); } catch (e) {} };
        /* one cached cinematic vignette over every arcade mode: cheap, and it keeps the play field focused */
        const overlay = (() => { try {
            if (typeof document === 'undefined') return null; const oc = document.createElement('canvas'); oc.width = W; oc.height = H; const og = oc.getContext('2d'); if (!og) return null;
            const rg = og.createRadialGradient(W * .5, H * .5, Math.min(W, H) * .3, W * .5, H * .5, Math.max(W, H) * .68);
            rg.addColorStop(0, 'rgba(0,0,0,0)'); rg.addColorStop(.68, 'rgba(0,0,0,.025)'); rg.addColorStop(1, 'rgba(0,0,0,.18)');
            og.fillStyle = rg; og.fillRect(0, 0, W, H); return oc;
        } catch (e) { return null; } })();
        const loop = t => { if (stopped) return; pollPads(); acc += Math.min(100, t - last); last = t; while (acc >= 16.7) { acc -= 16.7; if (G.s.status === 'entry') G.step(keys); else if (G.s.status !== 'play') { if (keys.z && !zWas) G = A.create(mode, cfg, { seed: (Math.random() * 1e9) | 0 }); } else G.step(keys); zWas = !!keys.z; } G.draw(g); try { A.post(g, cfg, mode); } catch (e) {} if (overlay && g.drawImage) try { g.drawImage(overlay, 0, 0); } catch (e) {} raf = requestAnimationFrame(loop); };
        if (canvas.addEventListener) { let pn = 0; const pt = (e, d) => { const r = canvas.getBoundingClientRect(); keys.ptr = { x: (e.clientX - r.left) * W / (r.width || W), y: (e.clientY - r.top) * H / (r.height || H), down: d, n: d && !(keys.ptr && keys.ptr.down) ? ++pn : (keys.ptr ? keys.ptr.n : 0) }; }; canvas.addEventListener('pointerdown', e => pt(e, true)); canvas.addEventListener('pointermove', e => { if (keys.ptr && keys.ptr.down) pt(e, true); }); addEventListener('pointerup', e => { if (keys.ptr) keys.ptr.down = false; }); }
        raf = requestAnimationFrame(loop); return { get game() { return G; }, stop() { stopped = true; cancelAnimationFrame(raf); } };
    };
    if (typeof module !== 'undefined') module.exports = A; else root.NRArcade = A;
})(typeof window !== 'undefined' ? window : globalThis);
