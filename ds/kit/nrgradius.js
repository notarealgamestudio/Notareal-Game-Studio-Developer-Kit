/* nrgradius.js - a four-stage campaign campaign for the ds/arcade shoot-em-up.
 *
 * Nova, but beatable: four stages, each with its own backdrop, enemy roster and boss, getting harder
 * without the Nova III wall. Power-ups come from coloured carriers:
 *   - a magenta Power Capsule enemy is in every stage and cycles Speed Up / Rapid / Shield;
 *   - every stage has ONE second carrier in its own colour (red, green, blue, gold) and destroying it is
 *     the only way to get that stage's exclusive power-up (Option / Missile / Spread / Nova).
 * Nova rule: power-ups carry over from stage to stage, dying restarts the current stage (not the run).
 *
 * A.create('gradius', cfg, { seed }) -> { s, step(keys), draw(ctx) }
 * keys: arrows move, z fire, c Nova Bomb (when you have one).
 * The stage simulation is A.shmup (kit/nrarcade.js), so enemy movement, fire and bosses are the same
 * tested code; this module adds staging, carriers, drops, the weapon rack, shields and the stage look.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const A = isNode ? require('./nrarcade.js') : root.NRArcade;
    const W = A.W || 320, H = A.H || 240;
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;

    /* ---- the weapon rack (what a carrier drops) ---- */
    A.GRADIUS_POWERUPS = {
        speed: { name: 'Speed Up', max: 3, icon: 'SPD', note: 'Nova speed-up: three steps, then it caps' },
        rapid: { name: 'Rapid Fire', max: 2, icon: 'RPD', note: 'shorter shot cooldown' },
        shield: { name: 'Shield', max: 3, icon: 'SHD', note: 'a bubble that absorbs two hits before it pops' },
        option: { name: 'Option', max: 2, icon: 'OPT', note: 'a wing gun that fires with you (stage 1 exclusive)' },
        missile: { name: 'Homing Missile', max: 1, icon: 'MSL', note: 'lobs a homing missile while you fire (stage 2 exclusive)' },
        spread: { name: 'Spread Shot', max: 1, icon: 'SPR', note: 'two angled shots with every shot (stage 3 exclusive)' },
        nova: { name: 'Nova Bomb', max: 1, icon: 'NVA', note: 'press C to clear bullets and hit everything (stage 4 exclusive)' }
    };
    A.GRADIUS_COMMON = ['speed', 'rapid', 'shield'];   /* the capsule cycle */

    /* ---- four stages: unique look, own roster, own boss, own exclusive carrier ---- */
    const T = (name, o) => Object.assign({ name, hp: 1, speed: 1, pattern: 0, fire: 0, score: 100, color: 0, size: 0 }, o);
    const stages = [
        { id: 'approach', name: 'First Approach', theme: 'Open space convoy', bg: '#070d24', star: '#42508f', accent: '#7ad4ff',
          drop: 0.18, lives: 5, boss: { hp: 24, pattern: 0, fire: 72 },
          types: [T('Scout', { tint: '#8fd3ff', fire: 210 }), T('Power Capsule', { tint: '#ff4ad2', hp: 1, speed: .7, pattern: 1, carrier: 'common', score: 150 }),
                  T('Red Hostile', { tint: '#ff4a4a', hp: 2, pattern: 1, fire: 120, size: 1, carrier: 'special', score: 300 })],
          waves: [{ at: 60, type: 0, n: 3, form: 0, x: 128 }, { at: 200, type: 1, n: 1, form: 2, x: 80 },
                  { at: 300, type: 0, n: 4, form: 1, x: 128 }, { at: 430, type: 2, n: 1, form: 2, x: 96 },
                  { at: 520, type: 0, n: 6, form: 0, x: 128 }, { at: 700, type: 0, n: 4, form: 3, x: 128 }],
          special: 'option', carrier: 2 },
        { id: 'belt', name: 'Meteor Belt', theme: 'Rock storm', bg: '#190f08', star: '#8a5a3a', accent: '#ffb14a',
          drop: 0.22, lives: 5, boss: { hp: 32, pattern: 1, fire: 64 },
          types: [T('Rock Diver', { tint: '#c98a5a', hp: 2, speed: 1.4, pattern: 3 }), T('Power Capsule', { tint: '#ff4ad2', hp: 1, speed: .7, pattern: 1, carrier: 'common', score: 150 }),
                  T('Sweeper', { tint: '#ffb14a', hp: 2, pattern: 1, fire: 150 }), T('Green Hostile', { tint: '#4aff8a', hp: 3, pattern: 3, fire: 110, size: 1, carrier: 'special', score: 400 })],
          waves: [{ at: 60, type: 0, n: 3, form: 1, x: 128 }, { at: 230, type: 1, n: 1, form: 2, x: 90 },
                  { at: 320, type: 2, n: 3, form: 0, x: 128 }, { at: 440, type: 3, n: 1, form: 2, x: 110 },
                  { at: 540, type: 0, n: 6, form: 3, x: 128 }, { at: 700, type: 2, n: 6, form: 1, x: 128 },
                  { at: 860, type: 0, n: 5, form: 2, x: 96 }],
          special: 'missile', carrier: 3 },
        { id: 'ice', name: 'Ice Field', theme: 'Frozen debris', bg: '#08131c', star: '#3f8fa8', accent: '#9fe8ff',
          drop: 0.24, lives: 5, boss: { hp: 40, pattern: 2, fire: 56 },
          types: [T('Frost Weaver', { tint: '#9fe8ff', hp: 2, pattern: 1, fire: 140 }), T('Power Capsule', { tint: '#ff4ad2', hp: 1, speed: .7, pattern: 1, carrier: 'common', score: 150 }),
                  T('Ice Chaser', { tint: '#c8f0ff', hp: 3, pattern: 2, fire: 120, size: 1 }), T('Blue Hostile', { tint: '#4a9bff', hp: 3, pattern: 1, fire: 100, size: 1, carrier: 'special', score: 500 })],
          waves: [{ at: 60, type: 0, n: 4, form: 0, x: 128 }, { at: 230, type: 1, n: 1, form: 2, x: 128 },
                  { at: 310, type: 2, n: 3, form: 3, x: 128 }, { at: 460, type: 3, n: 1, form: 2, x: 140 },
                  { at: 560, type: 0, n: 6, form: 1, x: 128 }, { at: 700, type: 2, n: 5, form: 0, x: 128 },
                  { at: 850, type: 0, n: 6, form: 3, x: 128 }, { at: 980, type: 2, n: 4, form: 2, x: 96 }],
          special: 'spread', carrier: 3 },
        { id: 'core', name: 'Core Assault', theme: 'Enemy stronghold', bg: '#1a0714', star: '#a83f6a', accent: '#ff7ac8',
          drop: 0.26, lives: 5, boss: { hp: 48, pattern: 1, fire: 48 },
          types: [T('Core Drone', { tint: '#ff7ac8', hp: 2, pattern: 0, fire: 110 }), T('Power Capsule', { tint: '#ff4ad2', hp: 1, speed: .7, pattern: 1, carrier: 'common', score: 150 }),
                  T('Core Hunter', { tint: '#ff4a7a', hp: 3, pattern: 2, fire: 90, size: 1 }), T('Gold Hostile', { tint: '#ffd24a', hp: 4, pattern: 2, fire: 70, size: 1, carrier: 'special', score: 800 }),
                  T('Elite Diver', { tint: '#ff8a42', hp: 4, pattern: 3, fire: 60, size: 1 })],
          waves: [{ at: 60, type: 0, n: 4, form: 0, x: 128 }, { at: 230, type: 1, n: 1, form: 2, x: 128 },
                  { at: 300, type: 2, n: 4, form: 1, x: 128 }, { at: 450, type: 3, n: 1, form: 2, x: 120 },
                  { at: 560, type: 4, n: 3, form: 3, x: 128 }, { at: 700, type: 0, n: 6, form: 1, x: 128 },
                  { at: 840, type: 2, n: 5, form: 0, x: 128 }, { at: 980, type: 4, n: 4, form: 2, x: 90 },
                  { at: 1120, type: 2, n: 6, form: 3, x: 128 }],
          special: 'nova', carrier: 3 }
    ];
    A.GRADIUS = { title: 'Nova Run', stages, powerups: A.GRADIUS_POWERUPS, common: A.GRADIUS_COMMON };
    A.DEFAULTS = A.DEFAULTS || {};
    A.DEFAULTS.gradius = { title: 'Nova Run', lives: 5, speed: 3, fireRate: 8, color: '#4ae8ff', color2: '#ff5a5a' };
    A.MODES = A.MODES || {};
    A.MODES.gradius = { name: 'Nova Run (four-stage Gradius-style campaign)', about: 'Four-stage shoot-em-up campaign (carrier power-ups)', controls: 'D-pad move, Z fire, C Nova Bomb', genres: ['shmup', 'rail_shooter'] };

    /* sanity: the campaign as data, so tools and tests can read it without starting a game */
    A.gradiusData = () => stages.map((st, i) => ({
        stage: i + 1, id: st.id, name: st.name, theme: st.theme, bg: st.bg, accent: st.accent,
        enemies: st.types.map(t => t.name), boss: st.boss.hp, exclusive: st.special,
        carrier: st.types[st.carrier] && st.types[st.carrier].name, carrier_tint: st.types[st.carrier] && st.types[st.carrier].tint,
        max_fire_interval: Math.min(...st.types.filter(t => t.fire).map(t => t.fire).concat([999]))
    }));

    const dist = (a, b, c, d) => Math.hypot(a - c, b - d);

    A.gradius = (cfg, o) => {
        cfg = cfg || {}; o = o || {};
        const seed0 = (o.seed || 1) | 0;
        const s = { status: 'play', stage: 0, score: 0, lives: (cfg.lives | 0) || A.DEFAULTS.gradius.lives, t: 0,
                    powers: {}, shield: 0, pickups: [], shots: [], ms: [], stageTime: 0, stageRestarts: 0, world: null };
        let g = null, pendingCarrier = null, lastShots = 0, missileT = 0, capsuleCycle = 0, carryScore = 0;

        const power = {
            has: id => !!s.powers[id], count: id => s.powers[id] | 0,
            gain(id, n) {
                const P = A.GRADIUS_POWERUPS[id]; if (!P) return 0;
                const before = s.powers[id] | 0, after = Math.min(P.max, before + (n || 1));
                s.powers[id] = after; return after - before;     /* 0 = already maxed */
            }
        };
        const applyRack = () => {
            if (!g) return;
            g.C.speed = 3 + Math.min(3, power.count('speed'));
            g.C.fireRate = Math.max(4, 8 - 2 * power.count('rapid'));
        };
        const load = i => {
            const st = stages[clamp(i, 0, stages.length - 1)];
            g = A.shmup({ title: A.GRADIUS.title, lives: 1, speed: 3, fireRate: 8, color: cfg.color || A.DEFAULTS.gradius.color,
                          color2: A.DEFAULTS.gradius.color2, boss: 1,
                          design: { types: st.types, waves: st.waves, boss: st.boss } }, { seed: seed0 + i * 977 });
            carryScore = s.score; s.world = g.s; s.stageTime = 0; s.pickups = []; s.shots = []; s.ms = []; pendingCarrier = null; lastShots = 0; s.shield = power.count('shield');
            applyRack(); g.s.inv = 60;   /* a short grace period at the start of a stage */
        };
        load(0);

        const tickExtras = keys => {
            const w = g.s, fired = w.shots.length > lastShots; lastShots = w.shots.length;
            /* options: wing guns fire when you fire */
            if (power.count('option') && fired) {
                for (let i = 0; i < power.count('option'); i++) w.shots.push({ x: w.px + (i ? 14 : -14), y: w.py + 4, opt: 1 });
            }
            /* homing missiles: auto, one every 24 frames while you hold fire */
            if (power.has('missile') && keys.z) {
                if (++missileT >= 24) { missileT = 0; s.ms.push({ x: w.px, y: w.py - 6, vx: 0, vy: -3 }); }
            } else missileT = 0;
            /* spread: two angled shots with every shot */
            if (power.has('spread') && fired) {
                s.shots.push({ x: w.px, y: w.py - 6, vx: -1.6, vy: -5.4, dmg: 1 }, { x: w.px, y: w.py - 6, vx: 1.6, vy: -5.4, dmg: 1 });
            }
            /* nova bomb */
            if (keys.c && power.count('nova')) {
                s.powers.nova = 0; s.shield = 0;
                w.eb = [];
                for (const e of w.en) { if (e.hp > 0) e.hp -= 3; }
                if (w.boss && w.boss.hp > 0) w.boss.hp -= 10;
                s.flash = 12;
            }
            /* wrapper bullets (spread) and missiles */
            for (const b of s.shots) { b.x += b.vx; b.y += b.vy; }
            s.shots = s.shots.filter(b => b.y > -8 && b.x > -8 && b.x < W + 8);
            for (let i = 0; i < s.ms.length; i++) {
                const m = s.ms[i]; let best = null, bd = 1e9;
                for (const e of w.en) if (e.hp > 0) { const d = dist(m.x, m.y, e.x, e.y); if (d < bd) { bd = d; best = e; } }
                if (w.boss && w.boss.hp > 0) { const d = dist(m.x, m.y, w.boss.x, w.boss.y); if (d < bd) best = w.boss; }
                if (best) { const d = Math.max(1, dist(m.x, m.y, best.x, best.y)); m.vx = clamp((best.x - m.x) / d * 3.4, -3.4, 3.4); m.vy = clamp((best.y - m.y) / d * 3.4, -3.4, 1); }
                m.x += m.vx; m.y += m.vy;
                if (m.y < -10 || m.x < -10 || m.x > W + 10) { s.ms.splice(i--, 1); continue; }
                let hit = null;
                for (const e of w.en) if (e.hp > 0 && dist(m.x, m.y, e.x, e.y) < 12) { hit = e; break; }
                if (!hit && w.boss && w.boss.hp > 0 && dist(m.x, m.y, w.boss.x, w.boss.y) < 22) hit = w.boss;
                if (hit) { hit.hp -= 2; s.ms.splice(i--, 1); }
            }
            /* wrapper bullets hitting things */
            for (let i = 0; i < s.shots.length; i++) {
                const b = s.shots[i]; let hit = null;
                for (const e of w.en) if (e.hp > 0 && dist(b.x, b.y, e.x, e.y) < 12) { hit = e; break; }
                if (!hit && w.boss && w.boss.hp > 0 && dist(b.x, b.y, w.boss.x, w.boss.y) < 22) hit = w.boss;
                if (hit) { hit.hp -= b.dmg || 1; s.shots.splice(i--, 1); }
            }
        };

        const dropFrom = e => {
            const st = stages[s.stage];
            if (e.ty.carrier === 'common') {
                const id = A.GRADIUS_COMMON[capsuleCycle++ % A.GRADIUS_COMMON.length];
                s.pickups.push({ x: e.x, y: e.y, id, kind: 'common', t: 0 });
            } else if (e.ty.carrier === 'special') {
                s.pickups.push({ x: e.x, y: e.y, id: st.special, kind: 'special', t: 0 });
            }
        };

        const step = keys => {
            keys = keys || {};
            if (s.status !== 'play') return;
            s.t++; s.stageTime++;
            if (s.flash) s.flash--;
            const prev = g.s.en.slice(), prevBoss = g.s.boss ? g.s.boss.hp : 0, prevLives = g.s.lives;
            g.step(keys);
            /* carriers die -> their drop falls */
            for (const e of prev) if (e.hp <= 0 && e.ty && e.ty.carrier && !e._dropped) { e._dropped = 1; dropFrom(e); }
            if (g.s.boss && prevBoss > 0 && g.s.boss.hp <= 0) s.score += 2000 + s.stage * 500;
            tickExtras(keys);
            for (const p of s.pickups) { p.t++; p.y += .7; }
            for (let i = 0; i < s.pickups.length; i++) {
                const p = s.pickups[i];
                if (dist(p.x, p.y, g.s.px, g.s.py) < 14) { power.gain(p.id, p.id === 'shield' ? 2 : 1); applyRack(); if (p.id === 'shield') s.shield = power.count('shield'); s.pickups.splice(i--, 1); continue; }
                if (p.y > H + 12) s.pickups.splice(i--, 1);
            }
            /* a hit: shield first, then a life */
            if (g.s.lives < prevLives || g.s.status === 'lose') {
                if (power.count('shield') > 0) { s.powers.shield = power.count('shield') - 1; s.shield = s.powers.shield; g.s.lives = 1; g.s.status = 'play'; g.s.inv = 90; g.s.eb = []; }
                else {
                    s.lives--;
                    if (s.lives <= 0) { s.status = 'lose'; return; }
                    s.stageRestarts++; load(s.stage);       /* Nova rule: back to the start of this stage */
                    return;
                }
            }
            s.score = carryScore + g.s.score;    /* the score carries across stages, like the power-ups */
            if (g.s.status === 'win') {
                s.score += 1000 * (s.stage + 1);
                if (s.stage + 1 >= stages.length) { s.status = 'win'; return; }
                s.stage++; s.lives++; load(s.stage);        /* stage clear: one extra life */
            }
        };

        const draw = g2 => {
            const st = stages[s.stage], w = g.s;
            g2.fillStyle = st.bg; g2.fillRect(0, 0, W, H);
            for (let i = 0; i < 48; i++) { g2.fillStyle = st.star; g2.fillRect((i * 89 + (i % 7) * 13) % W, (i * 47 + w.t * (1 + i % 3)) % H, 1, i % 5 ? 1 : 2); }
            const SC = ['#fff', '#ffd24a', '#5be08a', '#c07aff', '#ffffff'];
            for (const e of w.en) {
                g2.fillStyle = (e.ty && e.ty.tint) || st.accent; const z = e.ty ? [7, 10, 15][e.ty.size | 0] || 7 : 7;
                g2.fillRect(e.x - z, e.y - z * .85, z * 2, z * 1.7);
                if (e.ty && e.ty.carrier) { g2.fillStyle = '#fff'; g2.fillRect(e.x - z - 2, e.y - z * .85 - 2, 4, 4); g2.fillRect(e.x + z - 2, e.y - z * .85 - 2, 4, 4); }
            }
            g2.fillStyle = '#ffd24a'; for (const b of w.eb) g2.fillRect(b.x - 2, b.y - 2, 4, 4);
            g2.fillStyle = '#fff'; for (const b of w.shots) g2.fillRect(b.x - 1, b.y - 4, 2, 6);
            g2.fillStyle = '#ff9ad2'; for (const b of s.shots) g2.fillRect(b.x - 1.5, b.y - 3, 3, 5);
            for (const m of s.ms) { g2.fillStyle = '#8affc8'; g2.fillRect(m.x - 2, m.y - 3, 4, 6); }
            for (const p of s.pickups) {
                g2.fillStyle = p.kind === 'special' ? '#fff' : '#ff4ad2';
                g2.beginPath(); g2.moveTo(p.x, p.y - 6); g2.lineTo(p.x + 6, p.y); g2.lineTo(p.x, p.y + 6); g2.lineTo(p.x - 6, p.y); g2.fill();
                if (p.kind === 'special') { g2.fillStyle = '#000'; g2.fillRect(p.x - 2, p.y - 2, 4, 4); }
            }
            if (w.boss) { g2.fillStyle = st.accent; g2.fillRect(w.boss.x - 24, w.boss.y - 12, 48, 24); g2.fillStyle = '#fff'; g2.fillRect(w.boss.x - 24, w.boss.y - 18, 48 * w.boss.hp / (w.boss.max || 1), 3); }
            if (!(w.inv > 0 && w.t % 6 < 3)) {
                g2.fillStyle = cfg.color || A.DEFAULTS.gradius.color;
                g2.beginPath(); g2.moveTo(w.px, w.py - 8); g2.lineTo(w.px - 7, w.py + 7); g2.lineTo(w.px + 7, w.py + 7); g2.fill();
                for (let i = 0; i < power.count('option'); i++) { const ox = w.px + (i ? 14 : -14); g2.fillStyle = '#9ff'; g2.fillRect(ox - 3, w.py + 2 + i * 6, 6, 5); }
                if (s.shield > 0) { g2.strokeStyle = '#7af'; g2.lineWidth = 1; g2.beginPath(); g2.arc(w.px, w.py, 12, 0, 7); g2.stroke(); }
            }
            g2.font = '8px monospace'; g2.textAlign = 'left'; g2.fillStyle = '#9aa';
            g2.fillText('STAGE ' + (s.stage + 1) + '/' + stages.length + '  ' + st.name.toUpperCase(), 4, 10);
            g2.textAlign = 'right'; g2.fillStyle = '#fff'; g2.fillText('SCORE ' + s.score, W - 4, 10);
            g2.textAlign = 'left'; g2.fillStyle = '#fff'; g2.fillText('LIVES ' + s.lives, 4, H - 4);
            const rack = Object.keys(s.powers).filter(k => s.powers[k]).map(k => (A.GRADIUS_POWERUPS[k] || {}).icon + (s.powers[k] > 1 ? s.powers[k] : '')).join(' ');
            if (rack) { g2.textAlign = 'right'; g2.fillText(rack, W - 4, H - 4); }
            if (s.status !== 'play') { g2.fillStyle = 'rgba(0,0,0,.6)'; g2.fillRect(0, H / 2 - 24, W, 48); g2.textAlign = 'center';
                g2.fillStyle = s.status === 'win' ? '#4ae87a' : '#ff5a5a'; g2.font = '20px monospace'; g2.fillText(s.status === 'win' ? 'CAMPAIGN COMPLETE' : 'GAME OVER', W / 2, H / 2 + 4);
                g2.fillStyle = '#aaa'; g2.font = '9px monospace'; g2.fillText('press A', W / 2, H / 2 + 20); }
        };

        return { s, step, draw, get game() { return g; }, get stage() { return stages[s.stage]; } };
    };

    /* the campaign in the shape the DS packer (NR.shmupCampaign) takes */
    A.gradiusCampaign = () => ({ stages: stages });

    /* how a stage's difficulty reads, used by the docs and the fairness test */
    A.gradiusLadder = () => stages.map((st, i) => {
        const fire = st.types.filter(t => t.fire).map(t => t.fire);
        return { stage: i + 1, enemy_hp: Math.max(...st.types.map(t => t.hp)), fastest_enemy_fire: Math.min(...fire),
                 enemies: st.waves.reduce((n, w) => n + w.n, 0), boss_hp: st.boss.hp, exclusive: st.special };
    });

    if (typeof module !== 'undefined') module.exports = A; else root.NRArcade = A;
})(typeof window !== 'undefined' ? window : globalThis);
