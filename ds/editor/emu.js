/* editor_emu.js - the Console bench tab: a built-in player for EVERY console the studio targets, with the same pad,
   frame stepping, save states, screenshots, scripted test runs and ROM boot check. The assistant drives the same bench
   through console_* tools, so a person and the AI see the same game on the same console.
   A pixel-exact hardware run still comes from the emulator installed on the computer: the button at the bottom hands
   the exported file to it and says what to install when there is none. */
const EMU = { con: null, bench: null, project: null, timer: 0, keys: {}, frames: 0, state: '', script: '0-120:RIGHT,140-200:Z', report: [], art: {} };

/* Draw the sprites the project really uses in the bench, and keep one mutable cache so an edit made from a click
   appears on the next frame without restarting the level. */
async function emuLoadArt() {
    const out = EMU.art || (EMU.art = {}), keys = ['hero', 'coin', 'walker', 'hopper', 'flyer', 'spring', 'heart', 'check', 'goal'];
    for (const k of keys) {
        const s = P && P.sprites && P.sprites[k]; if (!s) continue;
        try { out[k] = { im: await loadImage(s.image), w: s.w, h: s.h }; } catch (e) { delete out[k]; }
    }
    return out;
}
function emuEditHit(hit) {
    if (!hit) return;
    if (hit.kind === 'hero') return gameObjectEditor('start');
    if (hit.type === 'power') { notify('Power-ups are chosen from the ⚡ Power-ups palette on the Level tab; their shape is drawn by the engine.'); return; }
    gameObjectEditor(hit.type);
}

function emuStop() { if (EMU.timer) { cancelAnimationFrame(EMU.timer); EMU.timer = 0; } }
function emuKick() {
    const K = (typeof NRConsole === 'undefined') ? null : NRConsole; if (!K || !P) return;
    emuStop();
    const con = EMU.con || (P.console || 'pc');
    EMU.bench = K.open(EMU.project || P, con, { seed: 7, art: EMU.art });
    const cv = document.getElementById('emuCanvas'); if (!cv) return;
    const g = cv.getContext('2d'); g.imageSmoothingEnabled = false;
    let last = performance.now(), acc = 0;
    const loop = t => {
        if (!document.getElementById('emuCanvas')) { EMU.timer = 0; return; }
        acc += Math.min(100, t - last); last = t;
        const stepMs = 1000 / ((EMU.bench.console && EMU.bench.console.fps) || 60);
        let guard = 0;
        while (acc >= stepMs && guard++ < 4) { acc -= stepMs; EMU.bench.step(EMU.keys); EMU.frames++; }
        EMU.bench.draw(g);
        const lab = document.getElementById('emuFrames'); if (lab) lab.textContent = EMU.frames + ' frames · ' + (EMU.bench.kind === 'arcade' ? ('score ' + ((EMU.bench.game && EMU.bench.game.s.score) | 0)) : EMU.bench.kind === '2d' ? ('coins ' + (EMU.bench.game && EMU.bench.game.s.coins) + (EMU.bench.game && EMU.bench.game.s.win ? ' · CLEAR' : '')) : 'no engine');
        EMU.timer = requestAnimationFrame(loop);
    };
    EMU.timer = requestAnimationFrame(loop);
}
function emuTab(main) {
    const K = (typeof NRConsole === 'undefined') ? null : NRConsole;
    if (!K) { main.append(el('p', { class: 'hint' }, 'The console bench is not loaded in this build.')); return; }
    const Q = EMU.project || P;
    Q.console = Q.console || 'ds';
    if (!EMU.con) EMU.con = Q.console;
    const list = K.list(), con = K.get(EMU.con) || list[0]; EMU.con = con.id;
    const box = el('div', { class: 'pane' });
    const repText = r => r.playable
        ? 'This project plays as ' + r.engine + ' here, on all ' + K.list().length + ' consoles.'
        : 'This project has ' + (r.present.length ? r.present.join(', ') : 'no game data yet') + ' — the bench cannot play this one: ' + r.why + ' ' + r.fix + ' The bench plays: ' + r.plays.join('; ') + '.';
    const intro = el('p', { class: 'hint' }, 'This project: reading the bench…');
    emuLoadArt();
    box.append(el('h2', {}, '🕹 Console bench: every console, built in'),
        el('p', { class: 'hint' }, 'The bench runs this project on that console’s real screen with the console pad, frame stepping, screenshots, scripted input and a boot check of the built ROM. It is engine-level playback, not a CPU emulator: “Real emulator” at the bottom plays the built ROM on the console itself and shows you its frames.'),
        intro);
    if (EMU.project) box.append(el('div', { class: 'row wrap' }, el('p', { class: 'hint' }, 'Bench preview: ' + ((Q.meta && Q.meta.title) || 'another game') + '. It is not saved into this project.'), el('button', { class: 'alt mini', onclick: () => { EMU.project = null; EMU.bench = null; EMU.frames = 0; renderAll(); } }, 'Back to this project')));

    /* console chips */
    const chips = el('div', { class: 'row wrap' });
    list.forEach(c => chips.append(el('button', { class: 'mini ' + (c.id === con.id ? '' : 'alt'), title: c.name + ' · ' + c.screen[0] + 'x' + c.screen[1] + ' · .' + c.file, onclick: () => { EMU.con = c.id; EMU.bench = null; EMU.frames = 0; renderAll(); } }, c.name + ' ' + c.screen[0] + '×' + c.screen[1])));
    box.append(chips);

    /* screen + pad */
    const cv = el('canvas', { id: 'emuCanvas', width: con.screen[0], height: con.screen[1], class: 'pix', tabindex: '0', style: 'width:min(100%,' + (con.screen[0] * 2) + 'px);image-rendering:pixelated;background:#000;border:1px solid #3d3460;border-radius:8px' });
    const frames = el('small', { class: 'hint', id: 'emuFrames' }, '0 frames');
    const report = el('div', { class: 'hint' });
    box.append(el('div', { class: 'split' }, el('div', {}, cv, frames, el('p', { class: 'hint' }, 'Keys: arrows = pad, Z = A (jump / fire), X = B (run / back), C = START. Click the player or any object in the picture to change its sprite. Click empty ground first if you only want the keys.')), report));

    /* key handling while this tab is on screen */
    const onScreen = () => !!document.getElementById('emuCanvas');
    const kd = e => { if (!onScreen()) return; if (['ArrowLeft', 'ArrowRight', 'ArrowUp', 'ArrowDown', ' '].includes(e.key)) e.preventDefault(); EMU.keys[e.key] = true; EMU.keys[e.key.toLowerCase()] = true; };
    const ku = e => { if (!onScreen()) return; EMU.keys[e.key] = false; EMU.keys[e.key.toLowerCase()] = false; };
    window.onkeydown = kd; window.onkeyup = ku;

    if (!EMU.bench || EMU.bench.id !== con.id) { EMU.bench = K.open(Q, con.id, { seed: 7, art: EMU.art }); EMU.frames = 0; }
    if (EMU.bench.kind === '2d') { cv.title = 'Click the player or any object in the picture to change its sprite'; cv.style.cursor = 'pointer'; }
    const boot = EMU.bench.boot();
    EMU.report = boot.lines;
    intro.textContent = repText(EMU.bench.report());
    const render = () => { report.innerHTML = ''; report.append(el('b', {}, 'Boot check: ' + (boot.ok ? '✔ ready' : '✖ ' + boot.errors.join(' '))), ...EMU.report.map(l => el('div', {}, l))); };
    render();

    const btn = (label, fn, cls) => el('button', { class: cls || 'alt', onclick: fn }, label);
    const saveIn = el('input', { value: EMU.state || '', placeholder: 'save a state, then paste it back to load', style: 'flex:1;min-width:220px' });
    box.append(el('h3', {}, 'Controls'),
        el('div', { class: 'row wrap' },
            btn('⟲ Reset', () => { EMU.bench = K.open(P, con.id, { seed: 7, art: EMU.art }); EMU.frames = 0; emuKick(); }, 'go'),
            btn('⏸ Pause / ▶ Play', () => { if (EMU.timer) emuStop(); else emuKick(); }),
            btn('⏭ 1 frame', () => { emuStop(); EMU.bench.step(EMU.keys); EMU.bench.draw(cv.getContext('2d')); }),
            btn('⏩ 60 frames', () => { emuStop(); EMU.bench.run(60, EMU.keys); EMU.bench.draw(cv.getContext('2d')); }),
            btn('💾 Save state', () => { if (!EMU.bench.rewindable()) return notify('This engine keeps its state inside itself: pause and step frames instead of saving a state.'); EMU.state = EMU.bench.save() || ''; saveIn.value = EMU.state; notify('State saved: ' + Math.round(EMU.state.length / 1024) + ' KB. It is in the box below for loading.'); }),
            btn('📂 Load state', () => { if (!EMU.bench.rewindable()) return notify('This engine keeps its state inside itself, so it cannot be rewound here.'); if (!EMU.bench.load(saveIn.value)) return notify('Paste a saved state first.'); EMU.bench.draw(cv.getContext('2d')); notify('State loaded.'); }),
            btn('🤖 Auto-playtest', () => {
                const r = EMU.bench.playtest({ frames: 3600 });
                notify(r.ok ? ('Auto-playtest: ' + (r.goal ? 'the level can be finished' : 'NOT finished - ' + r.reached) + ' after ' + r.frames + ' frames, ' + r.deaths + ' death(s), reached x=' + r.maxX + '.') : r.why);
                EMU.bench.draw(cv.getContext('2d'));
            }),
            btn('📸 Screenshot', () => {
                const g = cv.getContext('2d'); EMU.bench.draw(g);
                try { const a = el('a', { href: cv.toDataURL('image/png'), download: (P.meta.title || 'game').replace(/\W+/g, '_') + '_' + con.id + '.png' }); a.click(); } catch (e) { notify('The screenshot could not be saved here.'); }
            })),
        el('div', { class: 'row wrap' }, el('label', { style: 'flex:1' }, 'State ', saveIn)));

    /* scripted run: the same input script the DS harness takes, on every console */
    const scriptIn = el('input', { value: EMU.script, style: 'flex:1;min-width:240px', oninput: e => EMU.script = e.target.value });
    const framesIn = el('input', { type: 'number', min: 1, max: 60000, value: 600, style: 'width:80px' });
    const shotsIn = el('input', { value: '60,300,600', style: 'width:120px' });
    const out = el('div', { class: 'hint' });
    box.append(el('h3', {}, 'Scripted test run (what the assistant does)'),
        el('p', { class: 'hint' }, 'Hold keys for a range of frames: "0-120:RIGHT,140-200:Z" (also LEFT, DOWN, UP, X, C). Shots are the frames to capture.'),
        el('div', { class: 'row wrap' }, el('label', { style: 'flex:1' }, 'Keys ', scriptIn), el('label', {}, 'Frames ', framesIn), el('label', {}, 'Shots ', shotsIn),
            btn('▶ Run script', () => {
                const r = EMU.bench.runScript({ frames: +framesIn.value || 600, keys: scriptIn.value, shots: shotsIn.value });
                out.innerHTML = ''; out.append(el('b', {}, (r.ok ? '✔' : '✖') + ' ' + r.frames + ' frames · ' + JSON.stringify(r.state)));
                r.shots.forEach(s => out.append(el('div', {}, 'shot at frame ' + s.frame + ': ' + JSON.stringify(s.state))));
                EMU.bench.draw(cv.getContext('2d'));
            }, 'go')), out);

    /* real emulator: the built ROM on the console's own emulator, the same harness the assistant calls */
    const HW = EMU.hw || (EMU.hw = { rom: '', frames: 600, keys: '', shots: '120,300' });
    const file = el('input', { type: 'text', value: HW.rom, placeholder: 'a built ROM on this computer, e.g. …/nr_arcade.nds', style: 'flex:1;min-width:260px' });
    const hwFrames = el('input', { type: 'number', min: 1, max: 60000, value: HW.frames, style: 'width:90px' });
    const hwKeys = el('input', { value: HW.keys, placeholder: 'empty, or e.g. 20-30:START,60-200:RIGHT', style: 'flex:1;min-width:200px' });
    const hwShots = el('input', { value: HW.shots, placeholder: '120,300', style: 'width:120px' });
    const gallery = el('div', { class: 'row wrap' });
    const hwOut = el('div', { class: 'hint' }, 'The console comes from the file extension (.nds .sfc .smc .gba .gb .gbc .nes .z64 .exe .iso).');
    const hwRun = async () => {
        const rom = String(file.value || '').trim();
        HW.rom = rom; HW.frames = +hwFrames.value || 600; HW.keys = hwKeys.value || ''; HW.shots = hwShots.value || '';
        if (!rom) return notify('Type the path of a built ROM first (the Console bench does not need one: it plays the project’s own data).');
        if (typeof DESK === 'undefined' || !DESK.ok) return notify('The real emulator runs in the Notareal Studio desktop program. In a browser tab the bench above still plays the game, but the console itself needs the program.');
        hwOut.textContent = 'Running ' + rom + ' on its console for ' + HW.frames + ' frames…';
        try {
            const r = await deskCall('/api/dev', { tool: 'emulator_run', args: { rom: rom, frames: HW.frames, keys: HW.keys, shots: HW.shots } });
            gallery.innerHTML = '';
            const imgs = (r && r.data && r.data.images) || [];
            imgs.forEach(im => { if (!im.png) return; gallery.append(el('div', {}, el('img', { src: im.png, style: 'width:min(100%,620px);image-rendering:pixelated;border:1px solid #3d3460;border-radius:6px' }), el('small', { class: 'hint' }, (r.data.console || '') + ' frame ' + (im.frame == null ? '?' : im.frame)))); });
            hwOut.textContent = (r && r.msg) || 'The desktop program sent no answer.';
        } catch (e) { hwOut.textContent = 'The real emulator could not run: ' + e.message; }
    };
    box.append(el('h3', {}, 'Real emulator: the console’s own pixels'),
        el('p', { class: 'hint' }, 'Play a built ROM on the console itself, headless, for a set number of frames with a scripted pad, and look at the frames it draws. Every console the studio exports to has one: DS (DeSmuME), SNES, GBA, GB/GBC, NES, N64 and PlayStation. The assistant runs the same harness with the same arguments, so what you see here is what it checks.'),
        el('div', { class: 'row wrap' }, el('label', { style: 'flex:1' }, 'ROM ', file), el('label', {}, 'Frames ', hwFrames), el('label', {}, 'Shots ', hwShots)),
        el('div', { class: 'row wrap' }, el('label', { style: 'flex:1' }, 'Keys ', hwKeys), btn('▶ Run in the real emulator', hwRun, 'go'), btn('🔧 Set up the harness', async () => {
            if (typeof DESK === 'undefined' || !DESK.ok) return notify('The harness is set up in the desktop program.');
            hwOut.textContent = 'Downloading the cores and building the frontend…';
            try { const r = await deskCall('/api/dev', { tool: 'emulator_setup', args: {} }); hwOut.textContent = r.msg || ''; notify(r.ok ? 'Emulator harness ready.' : 'The setup failed: see the line below.'); } catch (e) { hwOut.textContent = 'The setup could not run: ' + e.message; }
        }, 'alt'), btn('🖥 Open in the installed player', () => {
            const r = EMU.bench.handOff(String(file.value || '').trim());
            notify(r.msg);
        }, 'alt')),
        gallery, hwOut);

    /* capability table: what works here for this console, honestly */
    const caps = Object.assign({}, EMU.bench.capabilities, { save: EMU.bench.capabilities.save && EMU.bench.rewindable() }), rows = [['Boot check (fit + ROM bytes)', caps.boot], ['Play the game', caps.play], ['Pad input', caps.input], ['Frame step', caps.step], ['Save / load state', caps.save], ['Scripted runs', caps.script], ['Screenshots', caps.screenshot], ['Hand-off to an installed player', caps.handoff], ['Real emulator run (desktop)', typeof DESK !== 'undefined' && DESK.ok]];
    box.append(el('h3', {}, 'What this console’s bench can do'),
        el('div', { class: 'row wrap' }, ...rows.map(([n, v]) => el('span', { class: 'tech', style: 'padding:3px 7px;margin:2px' }, (v ? '✔ ' : '✖ ') + n))));
    box.append(el('p', { class: 'hint' }, 'The console the game is set to is ' + String(P.console || '?').toUpperCase() + '. Changing the console on the Game settings tab changes which file the export writes; the bench plays the same project on any of them so you can compare.'));

    main.append(box);
    EMU.bench.draw(cv.getContext('2d'));
    cv.onclick = e => {
        const r = cv.getBoundingClientRect(), x = (e.clientX - r.left) * cv.width / Math.max(1, r.width), y = (e.clientY - r.top) * cv.height / Math.max(1, r.height);
        cv.focus();
        const hit = EMU.bench.pick ? EMU.bench.pick(x, y) : null;
        if (hit) emuEditHit(hit);
    };
    emuLoadArt().then(() => { if (EMU.bench) EMU.bench.draw(cv.getContext('2d')); });
    setTimeout(() => { if (!EMU.timer) emuKick(); }, 0);
}
