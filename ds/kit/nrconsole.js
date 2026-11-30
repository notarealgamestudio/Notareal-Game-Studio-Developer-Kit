/* nrconsole.js - the built-in console bench: every console the studio targets gets a player that both the user and the
 * assistant can drive, with the same controls, frame stepping, save states, screenshots and scripted test runs.
 *
 * What it is, precisely: the bench plays the game with the studio's own engine at the console's real screen size and
 * control layout, and it can boot-check a built ROM from its own bytes. It is NOT a CPU-level hardware emulator - for
 * a pixel-exact run the file is handed to the emulator installed on the computer (NREmu / the Console bench button),
 * and when there is none the bench says which emulator to install instead of pretending.
 *
 *   C.list()                       -> [{id, name, screen, fps, playable, file, buttons, note}]
 *   C.open(P, consoleId, o)        -> bench (see below)
 *   C.script(text)                 -> [{from,to,keys}]      "0-120:RIGHT,200-260:Z"
 *   bench.kind                     'arcade' | '2d' | 'timeline' | 'none'
 *   bench.boot(romBytes?)          -> {ok, lines[], errors[], rom}
 *   bench.step(keys) / run(frames, keys)
 *   bench.draw(ctx)                -> the console screen, at its own size
 *   bench.save() / bench.load(s)   -> a save state (plain JSON)
 *   bench.runScript({keys, frames, shots}) -> {frames, shots:[{frame,w,h,data}], state}
 *   bench.screen({key}) -> PNG data url (browser canvas only)
 *   bench.handOff(romPath)         -> open the file in an installed emulator (desktop only, honest refusal otherwise)
 */
(function (root) {
    'use strict';
    const C = {}, node = typeof require === 'function' && typeof module !== 'undefined';
    const req = m => { try { return node ? require(m) : null; } catch (e) { return null; } };
    const A = node ? req('./nrarcade.js') : root.NRArcade;
    const V = node ? req('./nrview.js') : root.NRView;
    const Fit = node ? req('./nrfit.js') : root.NRFit;
    const Ver = node ? req('./nrverify.js') : root.NRVerify;
    const Emu = node ? req('./nremu.js') : root.NREmu;
    const TL = () => (node ? req('./nrtimeline.js') : root.NRTimeline);
    const PZ = node ? req('./nrpuzzle.js') : root.NRPuzzle;
    const Fg = node ? req('./nrfight.js') : root.NRFight;
    const Wd = node ? req('./nrworld.js') : root.NRWorld;
    const PW = node ? req('./nr2dpowers.js') : root.NR2DPowers;
    const clamp = (v, a, b) => Math.max(a, Math.min(b, v));

    /* the console list: screen is the one the exported engine draws at, file is what it exports, buttons is how the
       studio's plain keys map onto the pad */
    C.CONSOLES = [
        { id: 'ds', name: 'Nintendo DS', screen: [256, 192], fps: 60, file: 'nds', fit: 'ds', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'snes', name: 'Super Nintendo', screen: [256, 224], fps: 60, file: 'sfc', fit: 'snes', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'gba', name: 'Game Boy Advance', screen: [240, 160], fps: 60, file: 'gba', fit: 'gba', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'gb', name: 'Game Boy', screen: [160, 144], fps: 60, file: 'gb', fit: 'gb', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'gbc', name: 'Game Boy Color', screen: [160, 144], fps: 60, file: 'gbc', fit: 'gbc', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'nes', name: 'NES', screen: [256, 240], fps: 60, file: 'nes', fit: 'nes', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'n64', name: 'Nintendo 64', screen: [240, 160], fps: 60, file: 'z64', fit: 'n64', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'psx', name: 'PlayStation', screen: [240, 160], fps: 60, file: 'exe', fit: 'psx', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'pc', name: 'PC / Windows', screen: [320, 240], fps: 60, file: 'html', fit: 'pc', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } },
        { id: 'xbox', name: 'Xbox pad', screen: [320, 240], fps: 60, file: 'html', fit: 'xbox', buttons: { A: 'z', B: 'x', Start: 'c', Pad: 'arrows' } }
    ];
    C.get = id => C.CONSOLES.find(c => c.id === id) || null;
    C.list = () => C.CONSOLES.map(c => {
        const play = V && V.kind ? true : false;
        return { id: c.id, name: c.name, screen: c.screen.slice(), fps: c.fps, file: c.file, buttons: Object.assign({}, c.buttons), playable: !!play, note: 'Built-in bench: the engine plays at ' + c.screen[0] + 'x' + c.screen[1] + ', with input, frame stepping, save states and scripted runs. Hardware-exact play hands the file to an installed emulator.' };
    });

    /* "0-120:RIGHT,200-260:Z" -> [{from,to,keys:[..]}] */
    C.script = text => String(text || '').split(/[,;]/).map(part => {
        const m = part.trim().match(/^(\d+)\s*-\s*(\d+)\s*:\s*(.+)$/);
        if (!m) return null;
        return { from: +m[1], to: +m[2], keys: String(m[3]).split(/[+|]/).map(k => k.trim()).filter(Boolean) };
    }).filter(Boolean);
    const held = (script, frame) => {
        const k = {};
        for (const s of script) if (frame >= s.from && frame <= s.to) for (const b of s.keys) { k[b] = true; k[b.toLowerCase()] = true; }
        return k;
    };

    /* ---------------------------------------------------------------- the 2D platformer bench
     * The same rules the DS / SNES platformer uses (gravity, run, jump, solid and jump-through tiles, coins and the goal),
     * drawn with the project's own tile colours so any console's screen can show it. */
    const solid = (kit, c) => c === 1 || (kit && kit.cols && kit.cols[c] === 1);
    function platformer(P, art) {
        const L = (P.levels || [])[0]; if (!L) return null;
        const cols = (P.tileset && P.tileset.cols) || [], ph = Object.assign({ gravity: .22, run: 1.4, runFast: 2.4, accel: .12, jump: 4.2, maxFall: 6 }, (P.meta && P.meta.physics) || {});
        const map = L.map, W = L.w, H = L.h;
        const at = (tx, ty) => (tx < 0 || tx >= W) ? 1 : (ty < 0 || ty >= H) ? 0 : map[ty * W + tx] | 0;
        const st = (L.objects || []).find(o => o.type === 'start') || { x: 2, y: H - 4 };
        const s = { x: st.x * 16 + 4, y: st.y * 16 + 2, vx: 0, vy: 0, dir: 1, ground: false, coy: 0, jb: 0, air: 0, coins: 0, lives: (P.meta && P.meta.lives) || 3, power: null, dead: 0, win: 0, frame: 0, prevJump: false };
        const things = (L.objects || []).filter(o => o.type !== 'start');
        const view = { sx: 0, sy: 0 };
        const NAMES = { coin: 'coin', heart: 'heart', goal: 'goal', spring: 'spring', check: 'checkpoint', walker: 'walker', hopper: 'hopper', flyer: 'flyer' };
        const step = k => {
            s.frame++;
            if (s.power && PW) s.power = PW.tick(s.power);
            if (s.win) { s.win++; return; }
            if (s.dead) { s.dead++; if (s.dead > 45) { s.dead = 0; s.x = st.x * 16 + 4; s.y = st.y * 16 + 2; s.vx = s.vy = 0; s.lives = Math.max(1, s.lives - 1); } return; }
            const jump = !!(k.z || k.Z || k[' '] || k.ArrowUp), pressed = jump && !s.prevJump; s.prevJump = jump;
            const maxv = ((k.x || k.X) ? ph.runFast : ph.run) * (PW ? PW.speedMul(s.power) : 1);
            if (k.ArrowLeft) { s.vx = Math.max(-maxv, s.vx - ph.accel); s.dir = -1; } else if (k.ArrowRight) { s.vx = Math.min(maxv, s.vx + ph.accel); s.dir = 1; } else s.vx = s.vx > 0 ? Math.max(0, s.vx - ph.accel) : Math.min(0, s.vx + ph.accel);
            const hw = 10, hh = 14;
            let nx = s.x + s.vx;
            const hitX = dir => { for (let yy = s.y + 2; yy <= s.y + hh - 3; yy += 6) { if (solid(P.tileset, at(Math.floor((dir > 0 ? nx + hw : nx) / 16), Math.floor(yy / 16)))) return true; } return false; };
            if (s.vx > 0 && hitX(1)) { nx = Math.floor((nx + hw) / 16) * 16 - hw; s.vx = 0; }
            if (s.vx < 0 && hitX(-1)) { nx = Math.floor(nx / 16) * 16 + 16; s.vx = 0; }
            s.x = Math.max(0, nx);
            s.jb = pressed ? 6 : Math.max(0, s.jb - 1); s.coy = s.ground ? 6 : Math.max(0, s.coy - 1);
            if (s.jb && s.coy) { s.vy = -ph.jump * (PW ? PW.jumpMul(s.power) : 1); s.jb = s.coy = 0; s.ground = false; s.air = 0; }
            else if (s.jb && PW && PW.on(s.power, 'double') && s.air < 1) { s.vy = -ph.jump * 0.9; s.jb = 0; s.air = 1; }
            s.vy = Math.min(ph.maxFall, s.vy + (s.vy < 0 && !jump ? ph.gravity * 2 : ph.gravity));
            let ny = s.y + s.vy; s.ground = false;
            if (s.vy >= 0) {
                for (const px of [s.x + 2, s.x + hw - 2]) {
                    const c = at(Math.floor(px / 16), Math.floor((ny + hh) / 16)), top = Math.floor((ny + hh) / 16) * 16;
                    if (solid(P.tileset, c) || (c === 2 && s.y + hh <= top)) { ny = top - hh; s.vy = 0; s.ground = true; break; }
                }
            } else if (solid(P.tileset, at(Math.floor((s.x + 2) / 16), Math.floor(ny / 16)))) { ny = Math.floor(ny / 16) * 16 + 16; s.vy = 0; }
            s.y = ny; if (s.ground) s.air = 0;
            if (at(Math.floor((s.x + hw / 2) / 16), Math.floor((s.y + hh) / 16)) === 3 || s.y > H * 16 + 32) s.dead = 1;
            for (const o of things) {
                const ox = o.x * 16, oy = o.y * 16, near = Math.abs(s.x + 5 - ox - 8) < 14 && Math.abs(s.y + 7 - oy - 8) < 16;
                if (!near) continue;
                if (o.type === 'coin') { o.got = true; s.coins += PW ? PW.coinMul(s.power) : 1; }
                else if (o.type === 'heart') { o.got = true; s.lives++; }
                else if (o.type === 'power') { o.got = true; const w = PW && PW.info(o.power); if (w) { if (w.instant) s.lives++; else s.power = PW.grant(s.power, w.id); } }
                else if (o.type === 'goal') s.win = 1;
            }
        };
        return {
            kind: '2d', s: s, level: L,
            step: step,
            solidAt: (px, py) => solid(P.tileset, at(Math.floor(px / 16), Math.floor(py / 16))),
            pick: (px, py) => {
                const wx = px + view.sx, wy = py + view.sy;
                for (let i = things.length - 1; i >= 0; i--) {
                    const o = things[i]; if (!o || o.got) continue;
                    const a = art && art[o.type], ow = (a && a.w) || 16, oh = (a && a.h) || 16, oy = o.type === 'goal' ? o.y * 16 - 16 : o.y * 16;
                    if (wx >= o.x * 16 && wx <= o.x * 16 + ow && wy >= oy && wy <= oy + (o.type === 'goal' ? oh + 16 : oh)) return { kind: 'obj', index: L.objects.indexOf(o), type: o.type, key: o.type, label: NAMES[o.type] || o.type };
                }
                const hw = (art && art.hero && art.hero.w) || 10, hh = (art && art.hero && art.hero.h) || 14;
                if (wx >= s.x && wx <= s.x + hw && wy >= s.y && wy <= s.y + hh) return { kind: 'hero', key: 'hero', label: 'player' };
                return null;
            },
            view: view,
            things: things,
            draw: (g, W2, H2) => {
                const sx = Math.max(0, Math.min(Math.max(0, W * 16 - W2), s.x - W2 / 2)), sy = Math.max(0, Math.min(Math.max(0, H * 16 - H2), s.y - H2 * .6));
                view.sx = sx; view.sy = sy;
                g.fillStyle = '#8fc4e8'; g.fillRect(0, 0, W2, H2);
                const TS = 16, pal = ['rgba(0,0,0,0)', '#5a4a3a', '#8a6a4a', '#d84a4a'];
                for (let ty = Math.floor(sy / TS); ty < Math.ceil((sy + H2) / TS); ty++) for (let tx = Math.floor(sx / TS); tx < Math.ceil((sx + W2) / TS); tx++) {
                    const t = at(tx, ty); if (!t) continue;
                    g.fillStyle = pal[t] || '#7a6a5a';
                    g.fillRect(Math.round(tx * TS - sx), Math.round(ty * TS - sy), TS, TS);
                }
                for (const o of things) {
                    if (o.got) continue;
                    if (o.type === 'power' && PW) { PW.draw(g, Math.round(o.x * 16 - sx + 2), Math.round(o.y * 16 - sy + 2), 12, o.power, s.frame); continue; }
                    const a = art && art[o.type];
                    if (a && a.im) { const w = a.w || 16, h = a.h || 16, oy = o.type === 'goal' ? -16 : 0; g.drawImage(a.im, 0, 0, w, h, Math.round(o.x * 16 - sx), Math.round(o.y * 16 + oy - sy), w, h); continue; }
                    g.fillStyle = o.type === 'coin' ? '#ffd24a' : o.type === 'goal' ? '#4ae87a' : o.type === 'walker' ? '#d84a4a' : o.type === 'hopper' ? '#d88a4a' : o.type === 'flyer' ? '#c84ad8' : '#8ad8ff';
                    g.fillRect(Math.round(o.x * 16 - sx + 3), Math.round(o.y * 16 - sy + 3), 10, 10);
                }
                const ha = art && art.hero;
                if (ha && ha.im) g.drawImage(ha.im, 0, 0, ha.w || 16, ha.h || 16, Math.round(s.x - sx), Math.round(s.y - sy), ha.w || 16, ha.h || 16);
                else { g.fillStyle = s.dead ? '#f88' : '#ffffff'; g.fillRect(Math.round(s.x - sx), Math.round(s.y - sy), 10, 14); }
                if (!ha || !ha.im) { g.fillStyle = '#222'; g.fillRect(Math.round(s.x - sx + (s.dir > 0 ? 6 : 1)), Math.round(s.y - sy + 4), 3, 3); }
                g.fillStyle = 'rgba(0,0,0,.45)'; g.fillRect(0, 0, W2, 12);
                g.fillStyle = '#fff'; g.font = 'bold 8px monospace'; g.textAlign = 'left';
                g.fillText('COINS ' + s.coins + '  LIVES ' + s.lives + (s.win ? '   CLEAR!' : ''), 4, 9);
                if (s.power && PW) { const w = PW.info(s.power.id); g.fillStyle = w ? w.colour : '#fff'; g.fillText((w ? w.name : s.power.id) + ' ' + PW.left(s.power) + 's', 4, 19); }
            }
        };
    }

    /* what this project actually contains, so the bench can say exactly what it will play instead of promising */
    const inventory = P => {
        const has = [];
        if (!P) return has;
        if (P.arcade && P.arcade.mode) has.push('an arcade game (' + P.arcade.mode + ')');
        if (P.fight) has.push('a fight ring');
        if (P.puzzle) has.push('a ' + (P.puzzle.mode === 'bracelet' ? 'friendship bracelet board' : 'match-3 board'));
        if (P.world && P.world.maps && P.world.maps.length) has.push('an RPG world of ' + P.world.maps.length + ' map(s)');
        if (P.level3d && (P.level3d.objs || []).length) has.push('a 3D map (' + P.level3d.objs.length + ' object(s))');
        if (P.levels && P.levels.length) has.push(P.levels.length + ' 2D level(s)');
        if (P.coloring && (P.coloring.pages || []).length) has.push((P.coloring.pages).length + ' colouring page(s)');
        if (P.bracelet) has.push('a bracelet shop');
        if (P.sigil) has.push('a music-maker song');
        if (P.godsim || P.cell) has.push('a Cosmos Keeper world');
        if (P.berea) has.push('a Berea campaign');
        if (P.timeline && P.timeline.length) has.push('a timeline of ' + P.timeline.length + ' step(s)');
        return has;
    };
    const PLAYS = ['arcade games (every mode, including the 3D sandbox, side 3D, RPG 3D, the frontier and the colouring book)', '2D platformer levels', 'the fight ring', 'match-3 and bracelet boards', 'RPG / world maps', 'the game timeline'];
    /* what would make an engine the bench cannot play show up here */
    const fixFor = P => {
        if (!P) return '';
        if (P.level3d && (P.level3d.objs || []).length) return 'Your 3D map is played through the Arcade tab: pick a 3D game mode there (sandbox3d, side3d, rpg3d, store3d, frontier3d) and it plays here on every console.';
        if (P.sigil) return 'The music maker is a song, not a level: it is played on the Rhythm / Music tab; the bench plays levels, rings, boards, worlds and timelines.';
        if (P.bracelet) return 'The bracelet shop is set up and previewed on its own tab; to play it on the bench, pick the bracelet/market arcade mode.';
        if (P.godsim || P.cell) return 'Cosmos Keeper is built on its own tab; the bench has no player for that engine yet.';
        if (P.berea) return 'Berea is an RPG campaign: choose a Berea mode on the Arcade tab and it plays here.';
        return 'Add a level, an arcade game, a world, a fight, a puzzle board or a timeline, and the bench plays it.';
    };

    /* A canvas stand-in for the engines that draw themselves (fight, puzzle, world): it forwards every 2D call to
       whichever context the bench is drawing into right now, so the engine can be stepped headless and then drawn
       to the tab's canvas (or to a test stub) without the engine knowing the difference. */
    const surface = (W, H) => {
        const cv = { width: W, height: H, _t: null, addEventListener() { }, removeEventListener() { }, getBoundingClientRect() { return { left: 0, top: 0, width: W, height: H }; } };
        cv.getContext = () => new Proxy({}, {
            get(_, k) {
                if (k === 'canvas') return cv;
                const t = cv._t;
                if (t && typeof t[k] === 'function') return t[k].bind(t);
                if (t && k in t) return t[k];
                if (k === 'measureText') return () => ({ width: 8 });
                if (k === 'createLinearGradient' || k === 'createRadialGradient') return () => ({ addColorStop() { } });
                if (k === 'getImageData') return (x, y, w, h) => ({ width: w, height: h, data: new Uint8ClampedArray(w * h * 4) });
                return typeof k === 'string' ? () => { } : undefined;
            },
            set(_, k, v) { if (cv._t) { try { cv._t[k] = v; } catch (e) { } } return true; }
        });
        return cv;
    };
    const clearKeys = k => { for (const x of Object.keys(k)) delete k[x]; };

    /* ---------------------------------------------------------------- open a bench for a console */
    C.open = (P, consoleId, o = {}) => {
        const con = C.get(consoleId) || C.CONSOLES[0], bench = { console: con, id: con.id, kind: 'none', P: P, frame: 0, keys: {}, errors: [], rom: null, capabilities: { boot: true, play: true, input: true, step: true, save: true, load: true, script: true, screenshot: true, handoff: !!Emu } };
        let game = null, surf = null;
        const seed = o.seed == null ? 7 : o.seed;
        if (P && P.arcade && P.arcade.mode && A && A.MODES[P.arcade.mode]) {
            const cfg = Object.assign({}, P.arcade.cfg || {});
            const cast = P.cast && P.cast.length ? P.cast : null;
            game = A.create(P.arcade.mode, cast && A.withCast && P.arcade.mode === 'military' ? A.withCast(cfg, cast) : cfg, { seed: seed });
            bench.kind = 'arcade';
            bench.engine = 'arcade / ' + P.arcade.mode;
        } else if (P && P.fight && Fg && Fg.play) {
            /* the fight ring plays itself: NRFight.play with manual stepping, input from the bench's key object */
            try {
                surf = surface(con.screen[0], con.screen[1]);
                const keys = {}, api = Fg.play(surf, P.fight, { manual: true, keys: keys, sprites: P.sprites || {}, images: {}, sound: () => { }, seed: seed });
                game = { s: api.state, api: api, keys: keys, level: null, step(k) { clearKeys(keys); Object.assign(keys, k || {}); api.step(1); }, draw(ctx) { surf._t = ctx; api.draw(); } };
                bench.kind = 'fight'; bench.surface = surf; bench.engine = 'fight ring (' + ((P.fight.fighters || []).map(f => f.name).join(' vs ') || 'two fighters') + ')';
            } catch (e) { bench.why = 'The fight engine could not start: ' + e.message; }
        } else if (P && P.puzzle && PZ && PZ.play) {
            try {
                surf = surface(con.screen[0], con.screen[1]);
                const cfg = Object.assign({}, (P.puzzle.match3 || P.puzzle) || {});
                if (P.puzzle.title != null) cfg.title = P.puzzle.title;
                const keys = {}, api = PZ.play(surf, 'match3', cfg, { manual: true, keys: keys, seed: seed });
                game = { s: api.state, api: api, keys: keys, level: null, step(k) { clearKeys(keys); Object.assign(keys, k || {}); api.step(1); }, draw(ctx) { surf._t = ctx; api.draw(); } };
                bench.kind = 'puzzle'; bench.surface = surf; bench.engine = 'match-3 board';
            } catch (e) { bench.why = 'The puzzle engine could not start: ' + e.message; }
        } else if (P && P.world && P.world.maps && P.world.maps.length && Wd && Wd.play) {
            try {
                surf = surface(con.screen[0], con.screen[1]);
                const keys = {}, api = Wd.play(surf, P, { manual: true, keys: keys, seed: seed, music: () => { }, onEvent: () => { } });
                game = { s: api.state, api: api, keys: keys, level: null, step(k) { clearKeys(keys); Object.assign(keys, k || {}); api.step(1); }, draw(ctx) { surf._t = ctx; api.draw(); } };
                bench.kind = 'world'; bench.surface = surf;
                bench.engine = 'world map "' + ((api.snapshot && api.snapshot().map) || '') + '"';
            } catch (e) { bench.why = 'The world engine could not start: ' + e.message; }
        } else {
            game = platformer(P, o.art);
            if (game) { bench.kind = '2d'; bench.engine = '2D platformer level ' + (o.level == null ? 1 : (o.level + 1)); }
            else if (P && P.timeline && P.timeline.length) {
                bench.kind = 'timeline'; bench.tl = TL();
                bench.engine = 'the game timeline (' + P.timeline.length + ' step' + (P.timeline.length === 1 ? '' : 's') + ')';
            }
        }
        bench.game = game;
        bench.pick = (px, py) => game && typeof game.pick === 'function' ? game.pick(px, py) : null;
        if (bench.kind === 'none') {
            bench.engine = 'nothing playable';
            bench.why = bench.why || 'This project has no engine with a player yet.';
            bench.errors.push(bench.why);
        }
        bench.boot = romBytes => {
            const lines = [], errors = [];
            lines.push('Console: ' + con.name + ' (' + con.screen[0] + 'x' + con.screen[1] + ', ' + con.fps + ' Hz)');
            lines.push('Engine: ' + (bench.engine || 'nothing playable') + (bench.kind === 'none' ? '' : ' - playable here at ' + con.screen[0] + 'x' + con.screen[1]));
            if (Fit && Fit.check) { try { const f = Fit.check(P, con.fit); lines.push('Fit: ' + (f.status || '?') + (f.lines && f.lines.length ? ' - ' + f.lines.slice(0, 3).join('; ') : '')); (f.fixes || []).slice(0, 2).forEach(x => lines.push('Fix: ' + x)); } catch (e) { lines.push('Fit check unavailable: ' + e.message); } }
            if (romBytes) {
                bench.rom = romBytes;
                if (Ver && Ver.rom) { try { const r = Ver.rom(romBytes instanceof Uint8Array ? romBytes : new Uint8Array(romBytes)); lines.push('ROM: ' + (r.platform || '?') + ' ' + (r.size || 0) + ' bytes - ' + (r.ok ? 'valid' : 'problems')); (r.errors || []).forEach(e => errors.push(e)); } catch (e) { errors.push('The ROM could not be checked: ' + e.message); } }
                else lines.push('ROM check is not loaded here.');
            } else lines.push('ROM: not supplied (the bench plays the project; export and boot a file to check the build itself).');
            if (bench.kind === 'none') errors.push(bench.errors[0]);
            return { ok: !errors.length, lines: lines, errors: errors, rom: bench.rom, kind: bench.kind };
        };
        bench.report = () => {
            const has = inventory(P);
            return {
                kind: bench.kind, engine: bench.engine || '', playable: bench.kind !== 'none',
                present: has, plays: PLAYS.slice(),
                why: bench.kind === 'none' ? (bench.why || 'This project has no engine with a player yet.') : '',
                fix: bench.kind === 'none' ? fixFor(P) : ''
            };
        };
        bench.step = k => {
            bench.keys = k || {}; bench.frame++;
            if (!game) return bench;
            if (bench.kind === 'arcade') { if (game.s.status === 'play') game.step(k || {}); }
            else if (bench.kind === 'timeline') { /* the whole game is played by playtest(); a frame is a frame here */ }
            else game.step(k || {});
            return bench;
        };
        bench.run = (frames, k) => { for (let i = 0; i < (frames == null ? 60 : frames); i++) bench.step(k || held(bench._script || [], i)); return bench; };
        bench.draw = ctx => {
            const W = con.screen[0], H = con.screen[1];
            if (ctx) { ctx.canvas && (ctx.canvas.width = W, ctx.canvas.height = H); }
            if (!game) { if (ctx) { ctx.fillStyle = '#111'; ctx.fillRect(0, 0, W, H); ctx.fillStyle = '#f88'; ctx.font = '9px monospace'; ctx.fillText(bench.errors[0] || 'No game', 6, 20); } return bench; }
            if (bench.kind === 'timeline') {
                if (ctx) {
                    ctx.fillStyle = '#101020'; ctx.fillRect(0, 0, W, H);
                    ctx.fillStyle = '#8ef'; ctx.font = 'bold 12px monospace';
                    ctx.fillText(con.name + ' - ' + String((P.meta && P.meta.title) || 'Timeline run').slice(0, 28), 8, 22);
                    ctx.fillStyle = '#cde'; ctx.font = '9px monospace';
                    (P.timeline || []).slice(0, Math.max(1, Math.floor((H - 40) / 12))).forEach((st, i) => ctx.fillText((i + 1) + '. ' + String(st.title || st.type || '').slice(0, 30), 8, 40 + i * 12));
                }
                return bench;
            }
            if (ctx) { ctx.fillStyle = '#000'; ctx.fillRect(0, 0, W, H); }
            try {
                if (bench.kind === 'arcade') {
                    /* the arcade engines draw 320x240; show the console screen as a centred crop */
                    if (!bench._scratch) bench._scratch = { width: 320, height: 240, _c: null };
                    let g2 = ctx;
                    if (ctx && ctx.getContext) { if (!bench._c2) { bench._c2 = ctx; } }
                    if (ctx) { ctx.save && ctx.save(); ctx.translate && ctx.translate((W - 320) / 2, (H - 240) / 2); game.draw(ctx); ctx.restore && ctx.restore(); }
                } else game.draw(ctx, W, H);
            } catch (e) { bench.errors.push('Draw failed: ' + e.message); }
            return bench;
        };
        bench.state = () => {
            if (bench.kind === 'fight') { const f = (game.s && game.s.f) || []; return { kind: 'fight', hp: f.map(x => Math.max(0, Math.round(x.hp))), over: game.s && game.s.over ? (game.s.over.how || 'over') : null, frame: bench.frame }; }
            if (bench.kind === 'puzzle') { const S = game.s; return { kind: 'puzzle', board: 'match3', score: S.score | 0, moves: S.moves, goal: S.goal, combo: S.combo, over: S.over ? S.over.text : null, frame: bench.frame }; }
            if (bench.kind === 'world') { let snap = null; try { snap = game.api.snapshot(); } catch (e) { } return { kind: 'world', map: snap && snap.map, x: snap && snap.x, y: snap && snap.y, hp: snap && snap.st && snap.st.hp, money: snap && snap.st && snap.st.money, frame: bench.frame }; }
            if (bench.kind === 'timeline') { const r = bench._tlrun; return { kind: 'timeline', steps: (P.timeline || []).length, finished: !!(r && r.state && r.state.finished), over: !!(r && r.state && r.state.over), frame: bench.frame }; }
            if (!game) return null;
            if (bench.kind === 'arcade') return { kind: 'arcade', mode: P.arcade.mode, status: game.s.status, score: game.s.score | 0, frame: bench.frame };
            if (bench.kind === 'timeline') { const r = bench._tlrun; return { kind: 'timeline', steps: (P.timeline || []).length, finished: !!(r && r.state && r.state.finished), over: !!(r && r.state && r.state.over), frame: bench.frame }; }
            return { kind: '2d', coins: game.s.coins, win: game.s.win > 0, dead: game.s.dead > 0, x: Math.round(game.s.x), y: Math.round(game.s.y), frame: bench.frame };
        };
        bench.rewindable = () => ['arcade', '2d', 'timeline'].includes(bench.kind);
        bench.save = () => !bench.rewindable() ? null : bench.kind === 'timeline' ? JSON.stringify({ kind: 'timeline', frame: bench.frame }) : game ? JSON.stringify({ kind: bench.kind, frame: bench.frame, s: bench.kind === 'arcade' ? JSON.parse(JSON.stringify(game.s)) : JSON.parse(JSON.stringify(game.s)), things: bench.kind === '2d' ? JSON.parse(JSON.stringify(game.level.objects)) : null }) : null;
        bench.load = txt => {
            if (!bench.rewindable() || !game || !txt) return false;
            const d = typeof txt === 'string' ? JSON.parse(txt) : txt;
            Object.keys(d.s || {}).forEach(k => { game.s[k] = d.s[k]; });
            if (d.things && game.level) game.level.objects = d.things;
            bench.frame = d.frame | 0;
            return true;
        };
        /* run a scripted test: the same input format the DS harness takes, but on the bench, so every console can do it */
        bench.runScript = opts => {
            const frames = clamp(opts && opts.frames || 600, 1, 60000), script = C.script((opts && opts.keys) || ''), shotsAt = new Set(String((opts && opts.shots) || '').split(',').map(x => +x).filter(x => x > 0));
            const shots = []; bench._script = script; bench.frame = 0;
            for (let f = 0; f < frames; f++) {
                bench.step(held(script, f));
                if (shotsAt.has(f)) shots.push({ frame: f, state: bench.state() });
            }
            bench._script = [];
            return { frames: frames, shots: shots, state: bench.state(), ok: !bench.errors.length };
        };
        /* auto-playtest: run right, jump at walls and gaps, and report whether the level can be finished.
           This is the "is this level completable?" check game editors are expected to have (no human needed). */
        bench.playtest = (opts = {}) => {
            if (bench.kind === 'timeline') {
                const T2 = TL(); if (!T2 || !T2.run) return { ok: false, why: 'The timeline runner is not loaded here.', frames: 0, goal: false };
                const bot = A && A.militaryBot ? ((st, g, f) => st.mode === 'military' && g ? A.militaryBot(g) : {}) : null;
                const r = T2.run(P, { frames: clamp(opts.frames || 3000, 60, 60000), bot: bot });
                bench._tlrun = r;
                const fin = !!(r.state && r.state.finished);
                return { ok: true, frames: (r.state && r.state.steps) || 0, goal: fin, maxX: 0, startX: 0, deaths: 0, steps: r.log, reached: fin ? 'goal' : (r.state && r.state.over) ? 'lost' : 'unfinished', why: fin ? 'Every timeline step was won.' : 'The timeline run stopped at step ' + (((r.state && r.state.steps) || 0) + 1) + '.' };
            }
            if (bench.kind !== '2d') return { ok: false, why: 'Auto-playtest drives 2D levels and timelines. This project plays as ' + (bench.engine || bench.kind) + ': drive it with console_run (held keys) and read console_state, or add 2D levels / a timeline to auto-test it.', frames: 0, goal: false };
            const g2 = game, s2 = g2.s, maxF = clamp(opts.frames || 3600, 60, 60000);
            let frames = 0, maxX = s2.x, deaths = 0, stall = 0, last = s2.x, wasDead = false;
            for (; frames < maxF; frames++) {
                if (s2.win) break;
                const k = { ArrowRight: true };
                if (s2.ground && (g2.solidAt(s2.x + 20, s2.y + 8) || !g2.solidAt(s2.x + 26, s2.y + 16))) k.z = true;
                bench.step(k);
                if (s2.dead && !wasDead) { deaths++; stall = 0; } wasDead = !!s2.dead;
                if (s2.x > maxX) maxX = s2.x;
                if (Math.abs(s2.x - last) < .01) { if (++stall > 900) break; } else { stall = 0; last = s2.x; }
            }
            const goal = s2.win > 0;
            return { ok: true, frames: frames, goal: goal, maxX: Math.round(maxX), startX: Math.round(game.level.objects.find(o => o.type === 'start') ? game.level.objects.find(o => o.type === 'start').x * 16 : 0), deaths: deaths, reached: goal ? 'goal' : stall > 900 ? 'stuck' : 'ran out of time', why: goal ? 'The goal was reached.' : stall > 900 ? 'The bot stopped making progress - the way on is probably blocked or needs a jump it cannot make.' : 'It kept moving but did not reach the goal in ' + frames + ' frames.' };
        };
        bench.screenshot = ctx => {
            bench.draw(ctx);
            try {
                if (!ctx || !ctx.getImageData || !ctx.canvas) return null;
                const d = ctx.getImageData(0, 0, ctx.canvas.width, ctx.canvas.height);
                return { w: d.width, h: d.height, data: d.data };
            } catch (e) { return null; }
        };
        bench.handOff = file => {
            if (!Emu) return { ok: false, msg: 'Handing a file to a hardware emulator needs the desktop program (or the command line); the built-in bench above still plays the game.' };
            if (!file) return { ok: false, msg: 'Export the game first, then hand the file to an installed emulator.' };
            try {
                const list = Emu.adapters().filter(a => a.available && a.platforms && a.platforms.includes(con.id));
                if (!list.length) return { ok: false, msg: 'No ' + con.name + ' emulator is installed. ' + ((Emu.installSteps && Emu.installSteps()) || []).join(' ') };
                const open = Emu.open(list[0].id);
                if (!open || !open.launch) return { ok: false, msg: list[0].name + ' is installed but cannot be started from here.' };
                const r = open.launch(file); return { ok: !!(r && r.ok !== false), msg: (r && r.msg) || 'Opened ' + file + ' in ' + list[0].name };
            } catch (e) { return { ok: false, msg: 'The emulator could not be started: ' + e.message }; }
        };
        return bench;
    };

    if (typeof module !== 'undefined') module.exports = C; else root.NRConsole = C;
})(typeof window !== 'undefined' ? window : globalThis);
