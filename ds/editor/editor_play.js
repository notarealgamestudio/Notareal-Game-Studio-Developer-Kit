/* editor_play.js - the window every Play button opens.
 *
 * A game does not drop straight into gameplay: it opens on its title, then the project's own menu
 * (Start / Story / How to play / Credits), then the game. Escape pauses the game and returns to the
 * same shell. The screen is drawn by kit/nrplaymenu.js; this file only owns the browser window,
 * keyboard, pointer and the game loop.
 *
 *   openGameShell({ w, h, controls, hint, make, restart }) -> play window
 *   playArcadeGame(mode)                                  -> play any NRArcade mode in the studio
 */
async function openGameShell(cfg) {
    cfg = cfg || {};
    if (typeof NRPlayMenu === 'undefined') { notify('The game shell is not loaded.'); return; }
    const project = cfg.project || P, W = cfg.w || 320, H = cfg.h || 240;
    const cv = el('canvas', { width: W, height: H, class: 'pix play', tabindex: '0', style: 'width:min(100%,' + (W * 2) + 'px);height:auto;image-rendering:pixelated;background:#05081a;outline:none;display:block;margin:0 auto' });
    let game = null, stop = false, raf = 0, ready = false, chosen = null;
    const keys = {};
    let pointerN = 0;

    async function prepare(choice) {
        if (game || ready) return;
        ready = true;
        try { game = await cfg.make(cv, keys, choice || chosen || null); if (!game) throw new Error('the game did not start'); }
        catch (e) { ready = false; throw e; }
    }
    const shell = NRPlayMenu.create(project, {
        w: W, h: H, controls: cfg.controls, hint: cfg.hint,
        onPlay: async choice => {
            chosen = choice || chosen || null;
            /* a different menu row is a different run: do not keep the old game behind it */
            if (game && ((chosen && chosen.mode) || !(game.s && game.s.mode))) {
                if (typeof game.stop === 'function') { try { game.stop(); } catch (e) { } }
                game = null; ready = false;
            }
            await prepare(chosen); shell.begin();
        },
        onRestart: () => {
            if (cfg.restart) { try { const g = cfg.restart(chosen); if (g) game = g; return; } catch (e) { notify('Could not restart: ' + e.message); return; } }
            if (game && typeof game.restart === 'function') { game.restart(); return; }
            if (game && typeof game.stop === 'function') { try { game.stop(); } catch (e) { } }
            game = null; ready = false;
            /* some games need to load art again; start them as soon as they are ready */
            prepare(chosen).then(() => shell.begin()).catch(e => { notify('Could not restart: ' + e.message); shell.toTitle(); });
        },
        onQuit: () => {
            if (game && typeof game.stop === 'function') { try { game.stop(); } catch (e) { } }
            game = null; ready = false;
        }
    });
    const title = (project && project.meta && project.meta.title) || 'your game';
    const menuBtn = el('button', { class: 'alt mini', onclick: () => { if (shell.scene === 'game') shell.pause(); else if (shell.scene === 'pause') shell.resume(); else shell.back(); } }, '☰ Menu (Esc)');
    const hint = el('p', { class: 'hint' }, (cfg.hint || 'Choose a menu row, then play. Esc opens the pause menu while the game is running.') + ' The same shell, menu and story are written into the project and exported with the game.');
    const m = modal('▶ ' + title, el('div', {}, cv, el('div', { class: 'row wrap', style: 'margin:8px 0' }, menuBtn), hint), [['Close', () => { close(); return false; }, 'alt']]);
    const g = cv.getContext('2d'); g.imageSmoothingEnabled = false;

    function close() {
        if (stop) return;
        stop = true; cancelAnimationFrame(raf);
        window.removeEventListener('keydown', kd); window.removeEventListener('keyup', ku);
        if (game && typeof game.stop === 'function') { try { game.stop(); } catch (e) { } }
        if (m.isConnected) m.remove();
    }
    function kd(e) {
        if (e.key === 'Escape') {
            e.preventDefault();
            if (shell.scene === 'game') shell.pause();
            else if (shell.scene === 'pause') shell.resume();
            else shell.back();
            return;
        }
        keys[e.key] = true;
        keys[e.key.toLowerCase()] = true;
        if (window.NRArcade) NRArcade.device = 'kbd';   /* prompts follow the last device touched */
        if (e.key.indexOf('Arrow') === 0 || e.key === ' ') e.preventDefault();
    }
    function ku(e) { keys[e.key] = false; keys[e.key.toLowerCase()] = false; }
    function at(e) { const r = cv.getBoundingClientRect(); return { x: (e.clientX - r.left) * W / Math.max(1, r.width), y: (e.clientY - r.top) * H / Math.max(1, r.height) }; }
    cv.onpointerdown = e => {
        cv.focus(); const p = at(e);
        if (shell.active) { shell.pointer(p.x, p.y); return; }
        pointerN++;
        keys.ptr = { x: p.x, y: p.y, down: true, n: pointerN };
        if (game && typeof game.pointer === 'function') { try { game.pointer(p.x, p.y, true); } catch (e2) { } }
    };
    cv.onpointermove = e => {
        const p = at(e);
        if (shell.active) { shell.move(p.x, p.y); return; }
        if (keys.ptr) Object.assign(keys.ptr, p, { down: !!keys.ptr.down });
        if (game && typeof game.pointer === 'function' && keys.ptr) { try { game.pointer(p.x, p.y, !!keys.ptr.down); } catch (e2) { } }
    };
    cv.onpointerup = () => { if (keys.ptr) keys.ptr.down = false; };
    cv.onpointerleave = () => { if (keys.ptr) keys.ptr.down = false; };
    window.addEventListener('keydown', kd); window.addEventListener('keyup', ku);
    cv.focus();

    function loop() {
        if (stop) return;
        if (!cv.isConnected) { close(); return; }
        if (shell.scene === 'game' && game) {
            try { game.step(keys); game.draw(g); } catch (e) { stop = true; close(); notify('The game stopped: ' + e.message); return; }
        } else {
            /* a paused game stays on screen under the pause panel */
            if (shell.scene === 'pause' && game && game.draw) { try { game.draw(g); } catch (e) { } }
            shell.step(keys);
            shell.draw(g);
        }
        raf = requestAnimationFrame(loop);
    }
    loop();
    return m;
}

/* Some game types only exist as a built ROM. They still open on their title and menu; Start runs the
   action they can do here (usually opening the build window). No game type drops straight into code. */
function bootShellThen(opts, run) {
    opts = opts || {};
    const W = opts.w || 320, H = opts.h || 240;
    const cv = el('canvas', { width: W, height: H, class: 'pix play', tabindex: '0', style: 'width:min(100%,' + (W * 2) + 'px);height:auto;image-rendering:pixelated;background:#05081a;outline:none;display:block;margin:0 auto' });
    const keys = {}; let stop = false, raf = 0;
    const shell = NRPlayMenu.create(P, {
        w: W, h: H, controls: opts.controls, hint: opts.hint,
        onPlay: () => { close(); setTimeout(() => { try { run(); } catch (e) { notify(e.message); } }, 30); }
    });
    const title = (P && P.meta && P.meta.title) || 'your game';
    const m = modal('▶ ' + title, el('div', {}, cv, el('p', { class: 'hint' }, (opts.hint || 'This game opens on its title and menu. Start continues to the game build.') + ' The same title, menu and story are saved in this project.')), [['Close', () => { close(); return false; }, 'alt']]);
    const g = cv.getContext('2d'); g.imageSmoothingEnabled = false;
    function close() { if (stop) return; stop = true; cancelAnimationFrame(raf); window.removeEventListener('keydown', kd); window.removeEventListener('keyup', ku); if (m.isConnected) m.remove(); }
    function kd(e) { if (e.key === 'Escape') { e.preventDefault(); if (shell.scene === 'title') close(); else shell.back(); return; } keys[e.key] = true; keys[e.key.toLowerCase()] = true; if (e.key.indexOf('Arrow') === 0 || e.key === ' ') e.preventDefault(); }
    function ku(e) { keys[e.key] = false; keys[e.key.toLowerCase()] = false; }
    cv.onpointerdown = e => { cv.focus(); const r = cv.getBoundingClientRect(); shell.pointer((e.clientX - r.left) * W / Math.max(1, r.width), (e.clientY - r.top) * H / Math.max(1, r.height)); };
    cv.onpointermove = e => { const r = cv.getBoundingClientRect(); shell.move((e.clientX - r.left) * W / Math.max(1, r.width), (e.clientY - r.top) * H / Math.max(1, r.height)); };
    window.addEventListener('keydown', kd); window.addEventListener('keyup', ku); cv.focus();
    (function loop() { if (stop || !cv.isConnected) { close(); return; } shell.step(keys); shell.draw(g); raf = requestAnimationFrame(loop); })();
    return m;
}

/* Play any of the studio's arcade modes on the same title/menu/pause shell. This is what makes a
   shooter, sports game, god sim, store sim, 3D world or racing game testable inside the studio
   instead of only after a ROM build. */
function playArcadeGame(mode, project) {
    if (typeof NRView === 'undefined' || typeof NRArcade === 'undefined') return notify('The game engines are not loaded.');
    const Q = project || P;
    mode = mode || (Q && Q.arcade && Q.arcade.mode);
    if (!mode || !NRArcade.MODES[mode]) return notify('Pick a game type on the Minigames tab first.');
    const M = NRArcade.MODES[mode] || {};
    const G = (typeof NRGameMenus !== 'undefined') ? NRGameMenus : null;
    const fam = G ? G.family(Q) : 'arcade';
    const baseCfg = async () => {
        const cfg = Object.assign({}, (Q.arcade && Q.arcade.cfg) || {});
        if (mode === 'rpg3d' && Q.berea) cfg.berea = Q.berea;
        if ((mode === 'sandbox3d' || mode === 'side3d') && typeof level3dPayload === 'function') {
            try {
                const pl = await level3dPayload();
                if (pl.level3d && pl.level3d.objs && pl.level3d.objs.length) {
                    cfg.level3d = pl.level3d; cfg.facades = pl.facades || {}; cfg.cloth = pl.cloth || {};
                    cfg.faces = pl.faces || {}; cfg.posters = pl.posters || {};
                }
                if (pl.heroStyle) cfg.heroStyle = pl.heroStyle;
            } catch (e) { /* uploaded pictures are optional */ }
        }
        return cfg;
    };
    let made = 0;
    const build = async (cv, keys, choice) => {
        const cfg0 = await baseCfg();
        const session = G ? G.session(Q, choice || { mode: 'arcade' }) : { mode: 'arcade', kind: 'arcade', stages: 1 };
        const key = G ? G.scoreKey(Q, session.mode) : '';
        const make = stage => {
            const cfg = Object.assign({}, cfg0, G ? G.stageCfg(Q, fam, stage, session) : {});
            const frame = NRView.make(Q, { mode: mode, cfg: cfg, seed: (Date.now() + made++ * 7919) & 0xffff });
            return {
                frame: frame,
                step: k => { frame.game.step(k); },
                draw: ctx => { NRView.draw(frame, ctx); },
                stop: () => { },
                pointer: null
            };
        };
        if (typeof NRGameRun === 'undefined') return make(1);
        const run = NRGameRun.make({
            key: key, mode: session.kind, stages: session.stages, time: session.time || 0,
            safe: session.safe, make: make,
            step: (g, k) => g.step(k), draw: (g, ctx) => g.draw(ctx),
            score: g => { const s = (g.frame && g.frame.game && g.frame.game.s) || {}; return +(s.score || s.pts || 0); },
            bonus: (g, stage) => (session.kind === 'campaign' && stage > 1 ? (stage - 1) * 500 : 0)
        });
        window.__arcadeRun = run;
        return run;
    };
    return openGameShell({
        project: Q, w: 320, h: 240,
        controls: M.controls ? String(M.controls).split(/\s*[·\n]\s*/).filter(Boolean) : ['Arrows move', 'Z confirm / attack', 'X run / cancel', 'Esc pauses'],
        hint: (M.name || mode) + ' — drawn and played by the same engine the export uses.' + (M.controls ? ' ' + M.controls + '.' : '') + ' Choose a mode on the title menu: campaign, survival, time attack or practice.',
        make: build
    });
}
