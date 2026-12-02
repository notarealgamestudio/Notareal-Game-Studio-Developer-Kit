/* ------------------------------------------------------------------ built-in emulator
 * Plays a ROM inside the studio (desktop program: EmulatorJS + WebAssembly cores served from /emu/). The user gets a window with the game; Joy gets
 * tools to start it, press buttons, wait, take screenshots and see whether the picture changed. SNES, DS, GBA, GB/GBC, NES, N64, PlayStation, Mega Drive.
 * Needs the desktop program (it serves the player files); the plain HTML file cannot, and says so. */
const BEMU = { frame: null, bg: null, ready: false, started: false, waiters: {}, seq: 0, name: '', system: '', last: null, loaded: null };
const BEMU_SYS = { nds: 'nds', sfc: 'snes', smc: 'snes', gb: 'gb', gbc: 'gbc', nes: 'nes', gba: 'gba', z64: 'n64', n64: 'n64', v64: 'n64', exe: 'psx', md: 'genesis', gen: 'genesis' };
function emuAvailable() { return /^https?:$/.test(location.protocol) && location.hostname !== 'file'; }
window.addEventListener('message', ev => {
    const m = ev.data; if (!m || !m.nrEmu || !BEMU.frame || ev.source !== BEMU.frame.contentWindow) return;
    if (m.type === 'ready') { BEMU.ready = true; if (BEMU.onReady) BEMU.onReady(); }
    else if (m.type === 'started') { BEMU.started = true; if (BEMU.onStart) BEMU.onStart(m); }
    else if (m.type === 'error') { if (BEMU.onError) BEMU.onError(m.msg); }
    else if (m.type === 'reply' && BEMU.waiters[m.id]) { BEMU.waiters[m.id](m); delete BEMU.waiters[m.id]; }
});
function emuClose() { if (BEMU.bg) BEMU.bg.remove(); BEMU.bg = null; BEMU.frame = null; BEMU.ready = false; BEMU.started = false; BEMU.waiters = {}; }
function emuOpen(bytes, name, system, options) {
    return new Promise((resolve, reject) => {
        if (!emuAvailable()) return reject(new Error('The built-in player needs the desktop program (it serves the emulator files). Open the studio from the desktop program, not the saved HTML file.'));
        system = system || BEMU_SYS[String(name).split('.').pop().toLowerCase()]; if (!system) return reject(new Error('Unknown ROM type: ' + name));
        emuClose(); BEMU.name = name; BEMU.system = system; BEMU.loaded = bytes;
        const frame = el('iframe', { src: '/emu/player.html', style: 'width:100%;height:100%;border:0;background:#000', allow: 'autoplay; gamepad', 'data-emu-frame': '1' });
        const box = el('div', { class: 'modal', style: 'width:min(96vw,980px);height:min(88vh,760px);display:flex;flex-direction:column' },
            el('div', { class: 'row', style: 'justify-content:space-between' }, el('h2', { style: 'margin:0' }, '▶ ' + name), el('div', { class: 'row' },
                el('button', { class: 'alt', 'data-emu-reset': '1', onclick: () => emuCmd('reset') }, 'Restart'), el('button', { class: 'alt', 'data-emu-pause': '1', onclick: () => emuCmd('pause') }, 'Pause'), el('button', { class: 'alt', onclick: () => emuCmd('resume') }, 'Resume'), el('button', { class: 'alt', 'data-emu-close': '1', onclick: emuClose }, 'Close'))),
            el('div', { style: 'flex:1;min-height:0;margin-top:8px' }, frame));
        BEMU.bg = el('div', { class: 'modalbg' }); BEMU.bg.append(box); document.body.append(BEMU.bg); BEMU.frame = frame;
        const t = setTimeout(() => reject(new Error('The player did not start in 45 seconds.')), 45000);
        BEMU.onError = m => { clearTimeout(t); reject(new Error(m)); };
        BEMU.onStart = () => { clearTimeout(t); resolve({ ok: true }); };
        BEMU.onReady = () => { const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes); const copy = b.slice().buffer; frame.contentWindow.postMessage({ nrEmuCmd: 1, type: 'load', system, name, options: (options && options.options) || options || BEMU.options || {}, core: options && options.core, bytes: copy }, '*', [copy]); };
    });
}
function emuCmd(type, args) {
    return new Promise(res => {
        if (!BEMU.frame || !BEMU.ready) return res({ ok: false, msg: 'No game is open in the built-in player. Start one first.' });
        const id = ++BEMU.seq; BEMU.waiters[id] = res; BEMU.frame.contentWindow.postMessage(Object.assign({ nrEmuCmd: 1, type, id }, args || {}), '*');
        setTimeout(() => { if (BEMU.waiters[id]) { delete BEMU.waiters[id]; res({ ok: false, msg: 'The player did not answer.' }); } }, 20000);
    });
}
/* what a screenshot shows, so Joy can tell "something drew" and "something changed" without eyes */
async function emuAnalyze(dataUrl) {
    const im = await new Promise((r, j) => { const i = new Image(); i.onload = () => r(i); i.onerror = j; i.src = dataUrl; });
    const c = document.createElement('canvas'); c.width = 64; c.height = 48; const g = c.getContext('2d'); g.drawImage(im, 0, 0, 64, 48); const d = g.getImageData(0, 0, 64, 48).data, cols = new Set(); let sum = 0;
    for (let i = 0; i < d.length; i += 4) { cols.add((d[i] >> 4) << 8 | (d[i + 1] >> 4) << 4 | d[i + 2] >> 4); sum += d[i] + d[i + 1] + d[i + 2]; }
    let diff = null; if (BEMU.last && BEMU.last.length === d.length) { let n = 0; for (let i = 0; i < d.length; i += 4) if (Math.abs(d[i] - BEMU.last[i]) + Math.abs(d[i + 1] - BEMU.last[i + 1]) + Math.abs(d[i + 2] - BEMU.last[i + 2]) > 40) n++; diff = n / (d.length / 4); }
    BEMU.last = Uint8ClampedArray.from(d); return { colours: cols.size, brightness: Math.round(sum / (d.length / 4 * 3)), changed: diff };
}
async function emuPlayBuild() {
    if (!lastBuild) { notify('Build the game first with Export.'); return; }
    try { await emuOpen(lastBuild.bytes, lastBuild.name, lastBuild.platform === 'psx' ? 'psx' : lastBuild.platform); } catch (e) { notify(e.message); }
}
function emuPanel() {
    const box = el('div', { class: 'pane', 'data-emu-panel': '1' }), info = el('p', { class: 'hint' });
    box.append(el('h3', {}, '🎮 Built-in emulator'), el('p', { class: 'hint' }, 'Play any ROM here: Super Nintendo, DS, Game Boy / Color, GBA, NES, Nintendo 64, PlayStation (.exe), Mega Drive. Joy can use the same player to start a game, press buttons and look at the screen.'), info);
    const file = el('input', { type: 'file', accept: '.nds,.sfc,.smc,.gb,.gbc,.nes,.gba,.z64,.n64,.v64,.exe,.md,.gen', style: 'display:none', 'data-emu-file': '1', onchange: async e => { const f = e.target.files[0]; if (!f) return; try { await emuOpen(new Uint8Array(await f.arrayBuffer()), f.name); } catch (err) { info.textContent = err.message; } } });
    box.append(file, el('div', { class: 'row wrap' }, el('button', { class: 'go', 'data-emu-open': '1', onclick: () => file.click() }, '▶ Open a ROM and play'), el('button', { class: 'alt', onclick: emuPlayBuild }, '▶ Play the last build')));
    if (!emuAvailable()) info.textContent = 'This copy of the studio is running as a plain file, which cannot serve the emulator. Open it from the desktop program to use the built-in player.';
    return box;
}
/* Joy's tools are defined in kit/nrplayertools.js; this is the page-side player they drive */
window.NR_PLAYER = {
    play: async src => { if (src === 'loaded' && BEMU.loaded) await emuOpen(BEMU.loaded, BEMU.name, BEMU.system); else if (typeof lastBuild !== 'undefined' && lastBuild) await emuOpen(lastBuild.bytes, lastBuild.name, lastBuild.platform); else throw new Error('There is no build yet. Export the game first, then try again.'); return 'Running ' + BEMU.name + ' (' + BEMU.system + ').'; },
    cmd: emuCmd, analyze: emuAnalyze, close: emuClose, system: () => BEMU.system
};
