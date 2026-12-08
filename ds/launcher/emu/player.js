/* Built-in player: EmulatorJS (GPL-3.0, libretro cores compiled to WebAssembly) running inside the studio, offline, from /emu/data.
 * The studio page posts {type:'load', system, name, bytes}; this page replies with {type:'ready'|'started'|'error'|'shot'|'state'}.
 * Commands: press {btn, frames}, hold {btn, on}, shot, pause, resume, reset, fast {on}, frame. Buttons use libretro numbering by name. */
(function () {
    'use strict';
    const CORES = { snes: 'snes9x', nds: 'desmume', ds: 'desmume', gba: 'mgba', gb: 'mgba', gbc: 'mgba', nes: 'fceumm', n64: 'mupen64plus_next', psx: 'pcsx_rearmed', genesis: 'genesis_plus_gx' };
    const BTN = { b: 0, y: 1, select: 2, start: 3, up: 4, down: 5, left: 6, right: 7, a: 8, x: 9, l: 10, r: 11, l2: 12, r2: 13, l3: 14, r3: 15 };
    let started = false;
    const say = (m) => parent.postMessage(Object.assign({ nrEmu: 1 }, m), '*');
    const em = () => window.EJS_emulator && window.EJS_emulator.gameManager ? window.EJS_emulator : null;
    function load(m) {
        if (started) return say({ type: 'error', msg: 'already loaded' });
        const core = (m.core && /^[a-z0-9_]+$/.test(m.core)) ? m.core : CORES[m.system]; if (!core) return say({ type: 'error', msg: 'no built-in player for ' + m.system });
        started = true;
        const ext = { snes: 'sfc', nds: 'nds', ds: 'nds', gba: 'gba', gb: 'gb', gbc: 'gbc', nes: 'nes', n64: 'z64', psx: 'exe', genesis: 'md' }[m.system];
        const url = URL.createObjectURL(new Blob([m.bytes]));
        Object.assign(window, { EJS_player: '#game', EJS_core: core, EJS_gameUrl: url, EJS_gameName: (m.name || 'game').replace(/\.[^.]+$/, '') + '.' + ext, EJS_pathtodata: '/emu/data/', EJS_DEBUG_XX: true, EJS_startOnLoaded: true, EJS_defaultOptions: Object.assign(/desmume/.test(core) ? { desmume_pointer_type: 'touch' } : {}, m.options || {}),
            EJS_color: '#7a5af8', EJS_language: 'en-US', EJS_threads: false, EJS_disableDatabases: true, EJS_volume: 0.5, EJS_Buttons: { settings: true, saveState: false, loadState: false, screenshot: false, cacheManager: false, netplay: false, quickSave: false, quickLoad: false, contextMenuButton: false },
            EJS_onGameStart: () => say({ type: 'started', core }), EJS_ready: () => { } });
        const s = document.createElement('script'); s.src = '/emu/data/loader.js'; s.onerror = () => say({ type: 'error', msg: 'could not load the player files' }); document.body.appendChild(s);
    }
    const sleep = ms => new Promise(r => setTimeout(r, ms));
    async function cmd(m) {
        const e = em(); if (!e) return say({ type: 'reply', id: m.id, ok: false, msg: 'the game has not started yet' });
        const gm = e.gameManager; let out = { ok: true };
        /* count emulated frames, not wall time: a slow machine runs fewer than 60 a second, and a tap shorter than two game frames is never seen */
        const frames = async n => { const f0 = gm.getFrameNum(); if (typeof f0 !== 'number') return sleep(n * 17); const t0 = Date.now(); while (gm.getFrameNum() - f0 < n && Date.now() - t0 < 20000) await sleep(8); };
        try {
            if (m.type === 'press') { const i = BTN[String(m.btn).toLowerCase()]; if (i == null) throw new Error('unknown button ' + m.btn); gm.simulateInput(0, i, 1); await frames(Math.max(1, (m.frames || 6))); gm.simulateInput(0, i, 0); }
            else if (m.type === 'tap') { /* touch the DS bottom screen at (x 0..255, y 0..191) for some frames: the page's mouse events are what the core reads as the stylus */
                const cv = document.querySelector('canvas'); if (!cv) throw new Error('no screen to touch'); const r = cv.getBoundingClientRect(), k = Math.min(r.width / 256, r.height / 384), gw = 256 * k, gh = 384 * k, cx = r.left + (r.width - gw) / 2 + (m.x / 256) * gw, cy = r.top + (r.height - gh) / 2 + gh / 2 + (m.y / 192) * (gh / 2), o = { bubbles: true, cancelable: true, clientX: cx, clientY: cy, button: 0, buttons: 1, view: window };
                cv.dispatchEvent(new MouseEvent('mousemove', o)); await frames(2); cv.dispatchEvent(new MouseEvent('mousedown', o)); await frames(Math.max(3, (m.frames || 8))); const u = Object.assign({}, o, { buttons: 0 }); cv.dispatchEvent(new MouseEvent('mouseup', u)); document.dispatchEvent(new MouseEvent('mouseup', u)); window.dispatchEvent(new MouseEvent('mouseup', u)); cv.dispatchEvent(new MouseEvent('mousemove', u)); await frames(3); }
            else if (m.type === 'hold') { const i = BTN[String(m.btn).toLowerCase()]; if (i == null) throw new Error('unknown button ' + m.btn); gm.simulateInput(0, i, m.on === false ? 0 : 1); }
            else if (m.type === 'release') { for (const i of Object.values(BTN)) gm.simulateInput(0, i, 0); }
            else if (m.type === 'wait') await frames(m.frames || 60);
            else if (m.type === 'shot') { const b = await gm.screenshot(); const blob = new Blob([b], { type: 'image/png' }); out.dataUrl = await new Promise(r => { const f = new FileReader(); f.onload = () => r(f.result); f.readAsDataURL(blob); }); }
            else if (m.type === 'pause') gm.toggleMainLoop(false);
            else if (m.type === 'resume') gm.toggleMainLoop(true);
            else if (m.type === 'reset') gm.restart();
            else if (m.type === 'fast') gm.toggleFastForward(m.on === false ? 0 : 1);
            else if (m.type === 'frame') out.frame = gm.getFrameNum();
            else if (m.type === 'savestate') { out.state = Array.from(gm.getState()); }
            else out = { ok: false, msg: 'unknown command ' + m.type };
        } catch (err) { out = { ok: false, msg: String(err && err.message || err) }; }
        say(Object.assign({ type: 'reply', id: m.id }, out));
    }
    window.addEventListener('message', ev => { const m = ev.data; if (!m || m.nrEmuCmd !== 1) return; if (m.type === 'load') load(m); else cmd(m); });
    say({ type: 'ready' });
})();
