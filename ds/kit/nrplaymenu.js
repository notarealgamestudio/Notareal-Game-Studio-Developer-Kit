/* nrplaymenu.js - the screen a game opens on: title, main menu, story, controls, credits and pause.
 *
 * Every game type gets the same shell, but every word and menu row comes from the project:
 *   P.meta.title / P.meta.tagline, P.menu.items, P.story {intro, goal, ending}, P.credits.
 * It is drawn at the game's own resolution (320x240, 384x216, ...), with no DOM, so the studio play
 * windows and the tests can use the same code.
 *
 *   NRPlayMenu.items(P)                   -> the menu rows, always with a Start/play action first
 *   NRPlayMenu.create(P, opts)            -> a screen
 *   screen.step(keys)                     -> advance menus with arrows / Enter / Z / Space / Escape
 *   screen.draw(ctx)                      -> draw the current screen; returns false while the game is running
 *   screen.pointer(x, y)                  -> click the screen (same coordinates as draw)
 *   screen.move(x, y)                     -> hover a menu row
 *   screen.begin() / pause() / resume()   -> hand control to the game / open the pause menu
 *   screen.back() / toTitle()             -> leave a page / return to the title
 *   screen.scene                          -> 'title' | 'menu' | 'story' | 'help' | 'credits' | 'info' | 'pause' | 'loading' | 'game'
 *
 * P.menu.look picks the window: 'pokemon' (the default cream handheld window with a ▶ cursor, as the
 * monster games draw their start menu) or 'studio' (the dark gold window this shell used before).
 *
 * opts: { w, h, controls, hint, onPlay, onRestart, onQuit }
 *   onPlay may be async: the screen shows LOADING until screen.begin() is called.
 */
(function (root) {
    'use strict';
    const S = {};
    const GOLD = '#f0cf72', INK = '#f7f1dc', DIM = '#93a3c7', BLUE = '#79a9ff', RED = '#ef7b72';
    const DEFAULT_ITEMS = [
        { label: 'Start', action: 'play' },
        { label: 'Story', action: 'story' },
        { label: 'How to play', action: 'help' },
        { label: 'Credits', action: 'credits' }
    ];
    S.ACTIONS = ['play', 'mode', 'story', 'help', 'options', 'scores', 'levels', 'credits'];
    S.DEFAULT_ITEMS = DEFAULT_ITEMS.slice();
    const lib = () => (typeof require === 'function' && typeof module !== 'undefined') ? require('./nrgame.js') : (typeof NRGameMenus !== 'undefined' ? NRGameMenus : null);

    function actionOf(it) {
        if (!it) return 'info';
        if (it.action) return it.action;
        if (it.mode) return 'mode';
        const l = String(it.label || '').toLowerCase();
        if (/start|play|new game|continue/.test(l)) return 'play';
        if (/option|setting/.test(l)) return 'options';
        if (/score|record|leaderboard/.test(l)) return 'scores';
        if (/level select|stages/.test(l)) return 'levels';
        if (/story|journal/.test(l)) return 'story';
        if (/how|control|help/.test(l)) return 'help';
        if (/credit/.test(l)) return 'credits';
        return 'info';
    }
    S.items = P => {
        const M = lib();
        let raw = (P && P.menu && Array.isArray(P.menu.items) ? P.menu.items : []);
        /* A project with a menu keeps it. Only a project with no menu gets the family default; an old
           generic menu is still a real menu the player may have edited, so do not replace it here. */
        if (M && !raw.length) raw = M.menuItems(P);
        let list = raw
            .filter(i => i && String(i.label || '').trim())
            .map(i => {
                const row = { label: String(i.label).slice(0, 40), action: actionOf(i) };
                if (i.mode) row.mode = String(i.mode);
                if (i.desc) row.desc = String(i.desc);
                return row;
            });
        if (!list.length) list = DEFAULT_ITEMS.map(i => Object.assign({}, i));
        if (!list.some(i => i.action === 'play' || i.action === 'mode')) list.unshift({ label: 'Start', action: 'play' });
        return list;
    };

    const str = v => v == null ? '' : String(v);
    const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
    function wrap(text, chars) {
        const out = [], words = str(text).replace(/\s+/g, ' ').trim().split(' ');
        let line = '';
        for (const w of words) {
            if (!w) continue;
            if ((line + ' ' + w).trim().length > chars && line) { out.push(line); line = w; }
            else line = (line + ' ' + w).trim();
        }
        if (line) out.push(line);
        return out;
    }
    function fit(g, text, max, size) {
        let s = str(text), n = 0;
        while (s.length > 1 && g.measureText(s).width > max && n++ < 80) s = s.slice(0, -1);
        return s;
    }
    function font(g, size, bold) { g.font = (bold ? 'bold ' : '') + size + 'px "Courier New", monospace'; }
    function text(g, s, x, y, size, color, align) {
        font(g, size || 10, false); g.fillStyle = color || INK; g.textAlign = align || 'left';
        g.fillText(str(s), x, y);
    }
    function shadowText(g, s, x, y, size, color, align) {
        text(g, s, x + 2, y + 2, size, 'rgba(0,0,0,.65)', align);
        text(g, s, x, y, size, color, align);
    }
    function panel(g, x, y, w, h, alpha) {
        g.fillStyle = 'rgba(5,8,21,' + (alpha == null ? .9 : alpha) + ')';
        g.fillRect(x, y, w, h);
        g.strokeStyle = 'rgba(121,169,255,.55)'; g.lineWidth = 1;
        g.strokeRect(Math.round(x) + .5, Math.round(y) + .5, Math.round(w) - 1, Math.round(h) - 1);
        g.fillStyle = GOLD; g.fillRect(x, y, 2, h);
    }
    /* The handheld menu window: a cream box with a dark rounded frame and a bevelled inner line, the way the
       monster games draw their start menu. Rows are dark ink, and the chosen row wears a ▶ cursor. */
    function windowPath(g, x, y, w, h, r) {
        r = Math.max(0, Math.min(r, w / 2, h / 2));
        g.beginPath();
        g.moveTo(x + r, y);
        g.lineTo(x + w - r, y); g.quadraticCurveTo(x + w, y, x + w, y + r);
        g.lineTo(x + w, y + h - r); g.quadraticCurveTo(x + w, y + h, x + w - r, y + h);
        g.lineTo(x + r, y + h); g.quadraticCurveTo(x, y + h, x, y + h - r);
        g.lineTo(x, y + r); g.quadraticCurveTo(x, y, x + r, y);
        g.closePath();
    }
    function pocket(g, x, y, w, h) {
        x = Math.round(x); y = Math.round(y); w = Math.round(w); h = Math.round(h);
        const r = Math.max(2, Math.min(5, Math.round(w * .03)));
        g.save();
        g.fillStyle = 'rgba(3,5,14,.45)'; windowPath(g, x + 3, y + 4, w, h, r); g.fill();
        g.fillStyle = '#20222c'; windowPath(g, x, y, w, h, r); g.fill();
        g.fillStyle = '#f7f6e6'; windowPath(g, x + 3, y + 3, w - 6, h - 6, Math.max(1, r - 1)); g.fill();
        g.strokeStyle = '#d3cfae'; g.lineWidth = 1;
        windowPath(g, x + 6.5, y + 6.5, w - 13, h - 13, Math.max(1, r - 2)); g.stroke();
        g.fillStyle = 'rgba(255,255,255,.7)'; g.fillRect(x + 10, y + 4, Math.max(0, w - 20), 1);
        g.restore();
    }
    function arrow(g, x, y, size, color) {
        g.fillStyle = color || '#2b2c36';
        g.beginPath();
        g.moveTo(x, y - size * .62); g.lineTo(x + size, y); g.lineTo(x, y + size * .62);
        g.closePath(); g.fill();
    }

    S.create = (P, opts) => {
        opts = opts || {};
        const W = opts.w || 320, H = opts.h || 240;
        const M = lib();
        const look = (P && P.menu && P.menu.look === 'studio') ? 'studio' : 'pokemon';
        const st = {
            scene: 'title', sel: 0, t: 0, prev: {}, item: null, returnTo: '', message: '', mouse: -1, optSel: 0, page: 0, look,
            items: S.items(P), title: (opts.title || (P && P.meta && P.meta.title) || 'Untitled game'),
            tagline: (P && P.meta && P.meta.tagline) || '',
            options: M ? M.options(P) : { difficulty: 'normal' },
            paused: false
        };
        let gameStarted = false;

        const controls = (() => {
            if (Array.isArray(opts.controls)) return opts.controls.map(str).filter(Boolean);
            if (opts.controls) return str(opts.controls).split(/\s*[·\n]\s*/).filter(Boolean);
            return ['Arrows / WASD move', 'Z / Enter confirm', 'Esc opens this menu'];
        })();

        const storyPages = () => {
            const S = (P && P.story) || {}, ch = Array.isArray(S.chapters) ? S.chapters.filter(c => c && (c.text || c.title)) : [];
            const out = [{
                title: 'STORY',
                body: [S.intro || 'The story for this game is not written yet. Open the Story tab to write it.', '',
                    'YOUR JOB', S.goal || 'Play from the start to the end.']
            }];
            ch.forEach((c, i) => out.push({
                title: 'CHAPTER ' + (i + 1) + ' OF ' + ch.length,
                body: [c.title || '', c.speaker && c.speaker !== 'Narrator' ? c.speaker : '', c.text || '', c.objective ? 'YOUR JOB' : '', c.objective || ''].filter((x, n, a) => x !== '' || (n && a[n - 1] !== ''))
            }));
            if (S.ending) out.push({ title: 'ENDING', body: [S.ending] });
            return out;
        };
        const pages = {
            story: () => storyPages()[0],
            help: () => ({ title: 'HOW TO PLAY', body: controls.slice(0, 7).concat(['', 'YOUR JOB', (P && P.story && P.story.goal) || 'Reach the end of the game.']) }),
            credits: () => ({ title: 'CREDITS', body: wrap((P && P.credits) || 'Made with Notareal Game Studio.', 40).slice(0, 8) })
        };
        if (opts.help) pages.help().body = controls.slice();
        const infoPage = it => {
            if (it && actionOf(it) === 'scores') {
                const hs = M ? M.highScores(P) : [];
                return {
                    title: 'HIGH SCORES',
                    body: hs.length ? hs.map((h, i) => String(i + 1).padStart(2, ' ') + '.  ' + String(h.score).padStart(7, ' ') + '   ' + String(h.mode || '').toUpperCase()) : ['NO RUNS YET.', '', 'Choose Start or any mode, then play a run. The best score for this game is kept here.']
                };
            }
            if (it && actionOf(it) === 'levels') {
                const levels = (P && Array.isArray(P.levels) ? P.levels : []);
                return {
                    title: 'LEVELS',
                    body: levels.length ? levels.slice(0, 12).map((l, i) => (i + 1) + '. ' + ((l && l.name) || ('Level ' + (i + 1)))) : ['No levels yet. Draw the first one on the Level tab.']
                };
            }
            return { title: String((it && it.label) || 'MORE').toUpperCase(), body: wrap((P && P.menu && P.menu.about) || (P && P.story && P.story.goal) || 'Made with Notareal Game Studio.', 40) };
        };

        function go(scene) { st.scene = scene; st.t = 0; st.sel = 0; st.mouse = -1; st.page = 0; }
        function start(it) {
            st.item = it || st.items[st.sel] || null;
            if (typeof opts.onPlay === 'function') {
                go('loading');
                try {
                    const r = opts.onPlay(st.item);
                    if (r && typeof r.then === 'function') r.catch(e => { st.message = 'Could not start: ' + e.message; go('menu'); });
                } catch (e) { st.message = 'Could not start: ' + e.message; go('menu'); }
            } else { gameStarted = true; go('game'); }
        }
        function optionRows() {
            return [{ label: 'Difficulty', value: st.options.difficulty.toUpperCase() }, { label: 'How to play', value: 'Controls' }, { label: 'Back', value: '' }];
        }
        function changeDifficulty(dir) {
            const order = ['easy', 'normal', 'hard'];
            const i = order.indexOf(st.options.difficulty);
            st.options.difficulty = order[Math.max(0, Math.min(order.length - 1, (i < 0 ? 1 : i) + dir))];
            if (M) M.setOption(P, 'difficulty', st.options.difficulty);
        }
        function quit() {
            if (typeof opts.onQuit === 'function') { try { opts.onQuit(); } catch (e) { } }
            go('title');
        }
        function restart() {
            if (typeof opts.onRestart === 'function') { try { opts.onRestart(); } catch (e) { } go('game'); }
        }
        function choose(it) {
            const a = actionOf(it);
            if (a === 'play' || a === 'mode') return start(it);
            if (a === 'options') { st.item = it; st.optSel = 0; st.returnTo = 'menu'; return go('options'); }
            if (a === 'scores' || a === 'levels') { st.item = it; st.returnTo = 'menu'; return go('info'); }
            if (a === 'story' || a === 'help' || a === 'credits') { st.item = it; st.returnTo = 'menu'; return go(a); }
            st.item = it; st.returnTo = 'menu'; return go('info');
        }
        function pauseItems() {
            const list = [{ label: 'Resume', action: 'resume' }];
            if (typeof opts.onRestart === 'function') list.push({ label: 'Restart', action: 'restart' });
            list.push({ label: 'How to play', action: 'help' }, { label: 'Credits', action: 'credits' }, { label: 'Quit to title', action: 'quit' });
            return list;
        }
        function pauseChoose(it) {
            const a = actionOf(it);
            if (a === 'resume') return api.resume();
            if (a === 'restart') return restart();
            if (a === 'help' || a === 'credits') { st.item = it; st.returnTo = 'pause'; return go(a); }
            if (a === 'quit') return quit();
        }

        function backdrop(g, dim) {
            const grad = g.createLinearGradient(0, 0, 0, H);
            grad.addColorStop(0, '#05081a'); grad.addColorStop(.55, '#0b1230'); grad.addColorStop(1, '#19162c');
            g.fillStyle = grad; g.fillRect(0, 0, W, H);
            if (dim) { g.fillStyle = 'rgba(2,4,12,.35)'; g.fillRect(0, 0, W, H); }
            for (let i = 0; i < 46; i++) {
                const x = (i * 67 + 19) % W, y = (i * 41 + 11) % Math.max(1, H * .68), s = i % 7 === 0 ? 2 : 1;
                const a = .18 + .5 * Math.abs(Math.sin(st.t / 90 + i));
                g.fillStyle = 'rgba(220,230,255,' + a.toFixed(3) + ')'; g.fillRect(x, y, s, s);
            }
            g.fillStyle = 'rgba(7,10,24,.92)';
            g.beginPath(); g.moveTo(0, H); g.lineTo(0, H * .78);
            for (let x = 0; x <= W; x += Math.max(18, W / 12)) g.lineTo(x, H * .78 - ((x * 13) % 23));
            g.lineTo(W, H); g.closePath(); g.fill();
            g.fillStyle = 'rgba(15,20,44,.94)';
            g.beginPath(); g.moveTo(0, H); g.lineTo(0, H * .86);
            for (let x = 0; x <= W; x += Math.max(24, W / 9)) g.lineTo(x, H * .86 - ((x * 7) % 17));
            g.lineTo(W, H); g.closePath(); g.fill();
            g.fillStyle = 'rgba(255,255,255,.028)';
            for (let y = 0; y < H; y += 4) g.fillRect(0, y, W, 1);
        }

        function drawTitle(g) {
            backdrop(g, false);
            text(g, 'NOTAREAL GAME STUDIO', 12, 18, 8, BLUE);
            text(g, 'PRESENTS', W - 12, 18, 8, DIM, 'right');
            const t = st.title, size = t.length > 22 ? Math.max(17, Math.floor(W / (t.length * .72))) : Math.max(24, Math.floor(W / 10));
            const lines = wrap(t, Math.max(10, Math.floor(W / (size * .62)))).slice(0, 2);
            let y = H * .36 - (lines.length - 1) * size * .55;
            for (const line of lines) { shadowText(g, line, W / 2, y, size, GOLD, 'center'); y += size * 1.12; }
            if (st.tagline) {
                font(g, 9, false); const tag = fit(g, st.tagline, W - 50);
                text(g, tag, W / 2, y + 4, 9, INK, 'center');
            }
            g.fillStyle = 'rgba(240,207,114,.6)'; g.fillRect(W / 2 - 34, y + 16, 68, 1);
            if (Math.floor(st.t / 32) % 2 === 0) text(g, 'PRESS  START', W / 2, Math.min(H - 42, y + 42), 11, INK, 'center');
            text(g, 'ENTER / Z / SPACE  ·  CLICK', W / 2, H - 24, 8, DIM, 'center');
            const con = (P && P.console) ? String(P.console).toUpperCase() : 'PC';
            text(g, con + '  ·  ' + (st.items.length) + ' MENU OPTIONS', 12, H - 10, 7, DIM);
            text(g, 'v' + ((P && P.version) || '1.0'), W - 12, H - 10, 7, DIM, 'right');
        }

        function menuRect() {
            const w = Math.min(W - 36, Math.max(182, W * .62)), h = st.items.length * 17 + 42;
            return { x: (W - w) / 2, y: Math.max(48, (H - h) / 2 + 12), w, h };
        }
        function drawMenu(g) {
            backdrop(g, true);
            text(g, fit(g, st.title, W - 40), W / 2, 28, 13, GOLD, 'center');
            const r = menuRect();
            if (st.look === 'pokemon') pocket(g, r.x, r.y, r.w, r.h); else panel(g, r.x, r.y, r.w, r.h);
            st.items.forEach((it, i) => {
                const y = r.y + 27 + i * 17, on = i === (st.mouse >= 0 ? st.mouse : st.sel);
                if (st.look === 'pokemon') {
                    if (on) { g.fillStyle = '#e6e3c6'; g.fillRect(r.x + 8, y - 12, r.w - 16, 17); arrow(g, r.x + 13, y - 4, 7, '#2b2c36'); }
                    text(g, fit(g, it.label, r.w - 52), r.x + 26, y, 10, on ? '#1e1f28' : '#55565f');
                } else {
                    if (on) { g.fillStyle = 'rgba(240,207,114,.13)'; g.fillRect(r.x + 7, y - 11, r.w - 14, 15); text(g, '▶', r.x + 11, y, 10, GOLD); }
                    text(g, fit(g, it.label, r.w - 40), r.x + 25, y, 10, on ? INK : DIM);
                }
            });
            text(g, '↑ ↓  CHOOSE      ENTER  SELECT      ESC  BACK', W / 2, H - 22, 8, DIM, 'center');
            if (st.message) text(g, fit(g, st.message, W - 20), W / 2, H - 8, 8, RED, 'center');
        }

        function drawPage(g, page, heading) {
            backdrop(g, true);
            const x = 18, y = 30, w = W - 36, h = H - 62;
            panel(g, x, y, w, h);
            text(g, heading || page.title, W / 2, y + 21, 12, GOLD, 'center');
            let yy = y + 40;
            const max = Math.max(24, Math.floor((w - 20) / 5.2));
            for (const block of page.body || []) {
                if (yy > y + h - 24) break;
                if (!block) { yy += 6; continue; }
                if (block === 'YOUR JOB') { text(g, 'YOUR JOB', x + 12, yy + 2, 8, BLUE); yy += 13; continue; }
                for (const line of wrap(block, max)) {
                    if (yy > y + h - 22) break;
                    text(g, line, x + 12, yy, 9, INK); yy += 12;
                }
                yy += 3;
            }
            text(g, page.footer || 'ENTER / ESC  BACK', W / 2, H - 16, 8, DIM, 'center');
        }

        function drawOptions(g) {
            backdrop(g, true);
            const x = 18, y = 30, w = W - 36, h = H - 62;
            panel(g, x, y, w, h);
            text(g, 'OPTIONS', W / 2, y + 21, 12, GOLD, 'center');
            let yy = y + 44;
            optionRows().forEach((r, i) => {
                const on = i === st.optSel;
                if (on) { g.fillStyle = 'rgba(240,207,114,.13)'; g.fillRect(x + 7, yy - 11, w - 14, 16); text(g, '▶', x + 12, yy, 10, GOLD); }
                text(g, r.label.toUpperCase(), x + 28, yy, 9, on ? INK : DIM);
                if (r.value) text(g, (r.label === 'Difficulty' ? '◀ ' : '') + r.value + (r.label === 'Difficulty' ? ' ▶' : ''), x + w - 16, yy, 9, on ? GOLD : DIM, 'right');
                yy += 20;
            });
            yy += 2; text(g, 'CONTROLS', x + 12, yy, 8, BLUE); yy += 13;
            for (const c of controls.slice(0, 4)) { text(g, fit(g, c, w - 24), x + 12, yy, 8, INK); yy += 11; }
            text(g, '↑ ↓ CHOOSE   ◀ ▶ CHANGE   ENTER / ESC BACK', W / 2, H - 16, 8, DIM, 'center');
        }

        function drawPause(g) {
            g.fillStyle = 'rgba(2,4,12,.74)'; g.fillRect(0, 0, W, H);
            const list = pauseItems(), w = Math.min(W - 50, 190), h = list.length * 17 + 44;
            const r = { x: (W - w) / 2, y: (H - h) / 2, w, h };
            if (st.look === 'pokemon') pocket(g, r.x, r.y, r.w, r.h); else panel(g, r.x, r.y, r.w, r.h);
            text(g, 'PAUSED', W / 2, r.y + 20, 12, st.look === 'pokemon' ? '#3a3b46' : GOLD, 'center');
            list.forEach((it, i) => {
                const y = r.y + 40 + i * 17, on = i === (st.mouse >= 0 ? st.mouse : st.sel);
                if (st.look === 'pokemon') {
                    if (on) { g.fillStyle = '#e6e3c6'; g.fillRect(r.x + 8, y - 12, r.w - 16, 17); arrow(g, r.x + 13, y - 4, 7, '#2b2c36'); }
                    text(g, fit(g, it.label, r.w - 52), r.x + 26, y, 10, on ? '#1e1f28' : '#55565f');
                } else {
                    if (on) { g.fillStyle = 'rgba(240,207,114,.13)'; g.fillRect(r.x + 7, y - 11, r.w - 14, 15); text(g, '▶', r.x + 11, y, 10, GOLD); }
                    text(g, it.label, r.x + 25, y, 10, on ? INK : DIM);
                }
            });
            text(g, 'ESC  RESUME      ENTER  SELECT', W / 2, H - 10, 8, DIM, 'center');
        }

        function drawLoading(g) {
            backdrop(g, true);
            text(g, 'LOADING', W / 2, H / 2 - 8, 12, GOLD, 'center');
            const n = Math.floor(st.t / 8) % 4;
            text(g, '■'.repeat(n + 1), W / 2, H / 2 + 14, 10, BLUE, 'center');
        }

        const api = {
            get scene() { return st.scene; },
            get active() { return st.scene !== 'game'; },
            get started() { return gameStarted || st.scene === 'game'; },
            get state() { return st; },
            get size() { return { w: W, h: H }; },
            items: st.items,
            pauseItems: pauseItems,
            begin() { gameStarted = true; st.message = ''; go('game'); },
            pause() { if (st.scene === 'game') { st.paused = true; go('pause'); } },
            resume() { st.paused = false; go('game'); },
            toTitle() { gameStarted = false; go('title'); },
            back() {
                if (st.scene === 'pause') return api.resume();
                if (st.scene === 'options') return go('menu');
                if (st.scene === 'title' || st.scene === 'game' || st.scene === 'loading') return false;
                if (st.scene === 'menu') return go('title');
                return go(st.returnTo || 'menu');
            },
            step(keys) {
                keys = keys || {};
                if (st.scene === 'game' || st.scene === 'loading') { st.prev = Object.assign({}, keys); return; }
                st.t++;
                const down = (...n) => n.some(k => !!keys[k]);
                const edge = (...n) => n.some(k => !!keys[k] && !st.prev[k]);
                const confirm = edge('Enter', 'z', 'Z', ' ', 'Spacebar');
                const back = edge('Escape', 'x', 'X', 'Backspace');
                const up = edge('ArrowUp', 'w', 'W');
                const dn = edge('ArrowDown', 's', 'S');
                if (st.scene === 'title') {
                    if (confirm) go('menu');
                } else if (st.scene === 'options') {
                    const rows = optionRows();
                    if (up) { st.optSel = (st.optSel + rows.length - 1) % rows.length; }
                    if (dn) { st.optSel = (st.optSel + 1) % rows.length; }
                    if (edge('ArrowLeft', 'a', 'A')) changeDifficulty(-1);
                    if (edge('ArrowRight', 'd', 'D')) changeDifficulty(1);
                    if (confirm) {
                        if (st.optSel === 1) { st.returnTo = 'options'; go('help'); }
                        else if (st.optSel === 2) go('menu');
                    } else if (back) go('menu');
                } else if (st.scene === 'menu') {
                    if (up) { st.sel = (st.sel + st.items.length - 1) % st.items.length; st.mouse = -1; }
                    if (dn) { st.sel = (st.sel + 1) % st.items.length; st.mouse = -1; }
                    if (confirm) choose(st.items[st.sel]);
                    else if (back) go('title');
                } else if (st.scene === 'pause') {
                    const list = pauseItems();
                    if (up) { st.sel = (st.sel + list.length - 1) % list.length; st.mouse = -1; }
                    if (dn) { st.sel = (st.sel + 1) % list.length; st.mouse = -1; }
                    if (confirm) pauseChoose(list[st.sel]);
                    else if (back) api.resume();
                } else if (st.scene === 'story') {
                    const n = storyPages().length;
                    if (edge('ArrowRight', 'd', 'D', 'PageDown')) st.page = Math.min(n - 1, st.page + 1);
                    if (edge('ArrowLeft', 'a', 'A', 'PageUp')) st.page = Math.max(0, st.page - 1);
                    if (confirm && st.page < n - 1) st.page++;
                    else if (confirm || back) api.back();
                } else if (st.scene === 'help' || st.scene === 'credits' || st.scene === 'info') {
                    if (confirm || back) api.back();
                }
                st.prev = Object.assign({}, keys);
            },
            draw(g) {
                if (st.scene === 'game') return false;
                if (st.scene === 'title') drawTitle(g);
                else if (st.scene === 'menu') drawMenu(g);
                else if (st.scene === 'pause') drawPause(g);
                else if (st.scene === 'loading') drawLoading(g);
                else if (st.scene === 'options') drawOptions(g);
                else if (st.scene === 'info') drawPage(g, infoPage(st.item || { label: 'More' }));
                else if (st.scene === 'story') {
                    const list = storyPages(), page = list[Math.max(0, Math.min(list.length - 1, st.page))];
                    page.footer = '◀ ▶  PAGE ' + (st.page + 1) + '/' + list.length + '      ENTER NEXT      ESC BACK';
                    drawPage(g, page, page.title);
                }
                else drawPage(g, pages[st.scene] ? pages[st.scene]() : pages.story());
                return true;
            },
            pointer(x, y) {
                if (st.scene === 'title') { go('menu'); return true; }
                if (st.scene === 'menu') {
                    const r = menuRect();
                    if (x < r.x || x > r.x + r.w || y < r.y + 14 || y > r.y + r.h) return false;
                    const i = Math.floor((y - (r.y + 16)) / 17);
                    if (i >= 0 && i < st.items.length) { st.sel = i; st.mouse = -1; choose(st.items[i]); return true; }
                    return false;
                }
                if (st.scene === 'pause') {
                    const list = pauseItems(), w = Math.min(W - 50, 190), h = list.length * 17 + 44;
                    const rx = (W - w) / 2, ry = (H - h) / 2;
                    if (x < rx || x > rx + w || y < ry + 26 || y > ry + h) return false;
                    const i = Math.floor((y - (ry + 29)) / 17);
                    if (i >= 0 && i < list.length) { st.sel = i; pauseChoose(list[i]); return true; }
                    return false;
                }
                if (st.scene === 'options') {
                    const rows = optionRows(), x0 = 18, y0 = 30, w = W - 36;
                    const row = Math.floor((y - (y0 + 44)) / 20);
                    if (x >= x0 && x <= x0 + w && row >= 0 && row < rows.length) {
                        st.optSel = row;
                        if (row === 1) { st.returnTo = 'options'; go('help'); return true; }
                        if (row === 2) { go('menu'); return true; }
                        changeDifficulty(1); return true;
                    }
                    return false;
                }
                if (st.scene === 'story' || st.scene === 'help' || st.scene === 'credits' || st.scene === 'info') { api.back(); return true; }
                return false;
            },
            move(x, y) {
                if (st.scene === 'menu') {
                    const r = menuRect();
                    if (x >= r.x && x <= r.x + r.w && y >= r.y + 14 && y <= r.y + r.h) {
                        const i = Math.floor((y - (r.y + 16)) / 17);
                        st.mouse = i >= 0 && i < st.items.length ? i : -1; return;
                    }
                } else if (st.scene === 'pause') {
                    const list = pauseItems(), w = Math.min(W - 50, 190), h = list.length * 17 + 44, rx = (W - w) / 2, ry = (H - h) / 2;
                    if (x >= rx && x <= rx + w && y >= ry + 26 && y <= ry + h) {
                        const i = Math.floor((y - (ry + 29)) / 17);
                        st.mouse = i >= 0 && i < list.length ? i : -1; return;
                    }
                }
                st.mouse = -1;
            }
        };
        return api;
    };
    if (typeof module !== 'undefined') module.exports = S; else root.NRPlayMenu = S;
})(typeof window !== 'undefined' ? window : globalThis);
