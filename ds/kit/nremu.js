/* nremu.js - the emulator adapter layer. One interface, one honest capability report per emulator.
 *
 *   NREmu.adapters()                  -> what could drive an emulator on this computer
 *   NREmu.capabilities('desmume')     -> exactly which operations work, and which do not
 *   const emu = NREmu.open('desmume') -> adapter (launch / runTest / screenshot / ...)
 *
 * The DS adapter drives the kit's existing headless DeSmuME harness (tools/dsrun.py), which is a BATCH
 * runner: it plays a scripted input for N frames and saves screenshots. DeSmuME exposes no pause/resume,
 * save-state or step-frame API through that harness, so those calls return {ok:false, code:'unsupported'}
 * instead of pretending. A live interactive adapter (melonDS, or DeSmuME with a save-state path) can be
 * added behind the same interface.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const E = {};
    const node = n => { if (!isNode) throw new Error('Emulators need the desktop program or the command line.'); return require(n); };
    E.INTERFACE = ['launch', 'reset', 'pause', 'resume', 'stop', 'sendInput', 'captureScreenshot', 'saveState', 'loadState', 'getStatus', 'runTest'];
    const ADAPTERS = [
        {
            id: 'desmume', name: 'DeSmuME (headless harness)', platform: 'nds', batch: true,
            capabilities: { launch: true, input: true, screenshot: true, saveState: false, loadState: false, reset: false, pause: false, resume: false, getStatus: true, runTest: true },
            note: 'tools/dsrun.py: scripted frames, button holds, stylus taps and screenshots. No live stepping, no save states, no pause.'
        },
        {
            id: 'melonds', name: 'melonDS (not integrated)', platform: 'nds', batch: false,
            capabilities: { launch: false, input: false, screenshot: false, saveState: false, loadState: false, reset: false, pause: false, resume: false, getStatus: false, runTest: false },
            note: 'No public automated-control interface is wired here yet, so the adapter reports every capability as unavailable.'
        }
    ];
    /* ---------------------------------------------------------------- installed emulator commands
     * These adapters launch a real emulator binary with a ROM. They do NOT claim scripted input or screenshots:
     * only the DS harness has that, so the flags say so and the tests enforce it. RetroArch needs a core file,
     * which is looked up per platform; without one it reports exactly that. */
    const CLI = (id, name, platforms, bins, args, install, note) => ({
        id, name, platform: platforms[0], platforms, batch: false, cli: { bins, args },
        capabilities: { launch: true, input: false, screenshot: false, saveState: false, loadState: false, reset: false, pause: false, resume: false, getStatus: true, runTest: false },
        install, note
    });
    const CLI_ADAPTERS = [
        CLI('snes9x', 'Snes9x', ['snes'], ['snes9x'], rom => [rom],
            ['Install Snes9x (Ubuntu/Debian: sudo apt install snes9x-gtk, or the official Snes9x build).'],
            'Opens a .sfc. Launch only: no scripted input, no screenshots through this adapter.'),
        CLI('mgba', 'mGBA', ['gba', 'gb', 'gbc'], ['mgba', 'mgba-sdl'], rom => [rom],
            ['Install mGBA (Ubuntu/Debian: sudo apt install mgba-sdl, or the official mGBA build).'],
            'Opens .gba/.gb/.gbc. Launch only.'),
        CLI('sameboy', 'SameBoy', ['gb', 'gbc'], ['sameboy'], rom => [rom],
            ['Install SameBoy (or use mGBA).'],
            'Accurate Game Boy / Game Boy Color emulator. Launch only.'),
        CLI('mesen', 'Mesen', ['nes'], ['mesen', 'Mesen'], rom => [rom],
            ['Install Mesen (or FCEUX).'],
            'Opens a .nes. Launch only.'),
        CLI('fceux', 'FCEUX', ['nes'], ['fceux'], rom => [rom],
            ['Install FCEUX (Ubuntu/Debian: sudo apt install fceux).'],
            'Opens a .nes. Launch only.'),
        CLI('mupen64plus', 'Mupen64Plus', ['n64'], ['mupen64plus', 'mupen64plus-ui-console'], rom => [rom],
            ['Install Mupen64Plus (Ubuntu/Debian: sudo apt install mupen64plus-ui-console).'],
            'Opens a .z64/.n64. Launch only; the N64 ROM check in this repo is build+strings, not this adapter.'),
        CLI('mednafen', 'Mednafen', ['snes', 'gba', 'gb', 'gbc', 'nes', 'psx'], ['mednafen'], rom => ['-sound', '0', rom],
            ['Install Mednafen (Ubuntu/Debian: sudo apt install mednafen).'],
            'One binary for many consoles; picks the system from the ROM. Launch only.'),
        CLI('duckstation', 'DuckStation', ['psx'], ['duckstation-qt', 'duckstation'], rom => ['-batch', rom],
            ['Install DuckStation (or Mednafen).'],
            'Opens a PlayStation image. Launch only.'),
        CLI('retroarch', 'RetroArch (libretro cores)', ['snes', 'gba', 'gb', 'gbc', 'nes', 'n64', 'psx', 'nds'], ['retroarch'],
            (rom, core) => ['-L', core, rom],
            ['Install RetroArch and the core for the console (snes9x, mgba, gambatte, mesen, mupen64plus_next, swanstation, melonds).',
             'Ubuntu/Debian: sudo apt install retroarch libretro-snes9x libretro-mgba libretro-gambatte libretro-mesen libretro-mupen64plus libretro-swanstation.'],
            'Covers every console in one player when the core is present; without a core it reports which one is missing. Launch only.'),
        CLI('browser', 'PC export (browser, not an emulator)', ['pc'], ['xdg-open', 'open'], rom => [rom],
            ['No emulator needed: the PC target is one HTML file. A browser is the player.'],
            'Not emulation: opens the exported .html in the default browser.')
    ];
    CLI_ADAPTERS.forEach(a => { a.cli.cores = a.id === 'retroarch' ? { snes: 'snes9x', gba: 'mgba', gb: 'gambatte', gbc: 'gambatte', nes: 'mesen', n64: 'mupen64plus_next', psx: 'swanstation', nds: 'melonds' } : null; });
    /* ---------------------------------------------------------------- the libretro harness: every console
     * One headless frontend (n64/armrig_fe.c) plus one libretro core per console gives every console the same
     * contract as the DS harness: scripted button holds, N frames, screenshots at the console's real resolution.
     * The cores and the frontend live in ds/.emu-libs (tools/emusetup.py), so nothing is installed on the computer
     * and no GPU, X server or display is needed. This is what lets a person (Console bench) and the assistant
     * (emulator_run) look at the same frame of the same console. */
    const LR_CORES = { snes: 'snes9x_libretro.so', gba: 'mgba_libretro.so', gb: 'gambatte_libretro.so', gbc: 'gambatte_libretro.so', nes: 'fceumm_libretro.so', n64: 'parallel_n64_libretro.so', psx: 'mednafen_psx_libretro.so' };
    const LR_NAMES = { snes: 'Snes9x', gba: 'mGBA', gb: 'Gambatte', gbc: 'Gambatte', nes: 'FCEUmm', n64: 'ParaLLEl N64', psx: 'Beetle PSX' };
    E.LR_PLATFORMS = Object.keys(LR_CORES);
    E.lrCore = plat => LR_CORES[plat] || null;
    const LR_DEFS = E.LR_PLATFORMS.map(p => ({
        id: 'lr_' + p, name: LR_NAMES[p] + ' (headless harness)', platform: p, platforms: [p], batch: true, harness: 'lr', core: LR_CORES[p],
        capabilities: { launch: true, input: true, screenshot: true, saveState: false, loadState: false, reset: false, pause: false, resume: false, getStatus: true, runTest: true },
        note: 'tools/emurun.py with the ' + LR_NAMES[p] + ' core: scripted frames, button holds and screenshots. No live stepping, no save states.'
    }));
    E.CORES = true;
    const ALL = () => ADAPTERS.concat(LR_DEFS, CLI_ADAPTERS);
    E.setupSteps = () => [
        'The all-console harness needs Python 3 with Pillow and a C compiler: the frontend is built from n64/armrig_fe.c and the cores are downloaded into ds/.emu-libs, so nothing is installed system-wide.',
        'Ubuntu/Debian: sudo apt install build-essential python3-pil',
        'Provision every console: python3 tools/emusetup.py   (one console: --platform snes)',
        'Check what is ready: python3 tools/emusetup.py --check',
        'Run one: python3 tools/emurun.py game.gba /tmp/shot 600 --shots 120,300 --keys "20-30:START"'
    ];
    E.probeLR = (def, opts) => {
        if (opts.probe) return opts.probe;
        if (!isNode) return { available: false, why: 'Needs node/desktop.' };
        const fs = node('fs'), path = node('path');
        const root = opts.lrRoot || path.join(__dirname, '..', '.emu-libs');
        const fe = path.join(root, 'bin', 'emu_fe'), core = path.join(root, 'cores', def.core);
        const harness = path.join(__dirname, '..', 'tools', 'emurun.py');
        const python = opts.python || process.env.NR_EMU_PYTHON || 'python3';
        const missing = [];
        if (!fs.existsSync(fe)) missing.push('the frontend');
        if (!fs.existsSync(core)) missing.push('the ' + LR_NAMES[def.platform] + ' core');
        if (missing.length) return { available: false, why: 'The ' + def.platform + ' harness is not provisioned on this computer: ' + missing.join(' and ') + ' is missing.', steps: E.setupSteps(), core: null };
        return { available: true, why: 'ok', python, harness, core, fe };
    };
    const which = () => (isNode && process.platform === 'win32' ? 'where' : 'which');
    const findBin = bins => {
        if (!isNode) return null;
        const cp = node('child_process');
        for (const b of bins) { try { const p = String(cp.execFileSync(which(), [b], { encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] })).trim().split('\n')[0]; if (p) return p; } catch (e) {} }
        return null;
    };
    /* DeSmuME's shared libraries (libglib, libGL...) are vendored in ds/.desmume-libs on a machine that does not
     * have them installed; put that folder on the loader path for the harness only, nothing system-wide. */
    const DESMUME_LIBS = () => {
        if (!isNode) return null;
        const fs = node('fs'), path = node('path');
        const d = path.join(__dirname, '..', '.desmume-libs', 'usr', 'lib', 'x86_64-linux-gnu');
        return fs.existsSync(d) ? d : null;
    };
    const withLibs = env => { const d = DESMUME_LIBS(); if (d) env.LD_LIBRARY_PATH = env.LD_LIBRARY_PATH ? d + ':' + env.LD_LIBRARY_PATH : d; return env; };
    const CORE_DIRS = () => { const os = node('os'), path = node('path'), h = os.homedir(); return ['/usr/lib/libretro', '/usr/lib/x86_64-linux-gnu/libretro', '/usr/local/lib/libretro', path.join(h, '.config', 'retroarch', 'cores'), '/Applications/RetroArch.app/Contents/Resources/cores']; };
    const findCore = name => {
        if (!isNode) return null;
        const fs = node('fs'), path = node('path');
        for (const d of CORE_DIRS()) { for (const ext of ['.so', '.dll', '.dylib']) { const p = path.join(d, name + '_libretro' + ext); try { if (fs.existsSync(p)) return p; } catch (e) {} } }
        return null;
    };
    E.adapters = opts => ALL().map(a => {
        const probe = E.probe(a.id, opts);
        return { id: a.id, name: a.name, platform: a.platform, platforms: a.platforms || [a.platform], batch: a.batch, launch: !!a.cli, available: probe.available, why: probe.why, capabilities: Object.assign({}, a.capabilities), note: a.note, install: a.install || null };
    });
    E.all = opts => E.adapters(opts);
    E.capabilities = id => { const a = E.adapters().find(x => x.id === id); return a ? a.capabilities : null; };
    /* real probe: python3 + the desmume module that dsrun.py imports. opts lets a test inject a fake. */
    E.probe = (id, opts) => {
        opts = opts || {};
        const lr = LR_DEFS.find(a => a.id === id);
        if (lr) return E.probeLR(lr, opts);
        const cli = CLI_ADAPTERS.find(a => a.id === id);
        if (cli) {
            if (opts.probe) return opts.probe;
            const fs0 = isNode ? node('fs') : null;
            /* NR_MEDNAFEN / NR_SNES9X / ... point the adapter at a binary outside PATH (a venv, an extracted .deb). */
            const envBin = isNode ? process.env['NR_' + id.toUpperCase().replace(/-/g, '_')] : null;
            const want = opts.binFor ? opts.binFor(id) : (opts.bin || envBin);
            const bin = want ? (fs0 && fs0.existsSync(want) ? want : findBin([want])) : findBin(cli.cli.bins);
            if (!bin) return { available: false, why: cli.name + ' is not installed on this computer.', bin: null, steps: cli.install };
            if (cli.cli.cores) {
                const plat = opts.platform || cli.platform, want = cli.cli.cores[plat], core = opts.core || (want ? findCore(want) : null);
                if (!core) return { available: false, why: 'RetroArch is installed, but no ' + (want || 'matching') + '_libretro core was found.', bin, steps: cli.install, core: null };
                return { available: true, why: 'ok', bin, core };
            }
            return { available: true, why: 'ok', bin };
        }
        if (id !== 'desmume') return { available: false, why: 'No automated-control interface wired yet.' };
        if (opts.probe) return opts.probe;
        if (opts.desmume !== undefined) return { available: !!opts.desmume, why: opts.desmume ? 'injected' : 'injected as unavailable', python: opts.python || 'python3', harness: opts.harness || null };
        if (!isNode) return { available: false, why: 'Needs node/desktop.' };
        const fs = node('fs'), path = node('path'), cp = node('child_process');
        const harness = path.join(__dirname, '..', 'tools', 'dsrun.py');
        if (!fs.existsSync(harness)) return { available: false, why: 'tools/dsrun.py is missing.' };
        const det = (() => { try { return require('./nrplatform.js').detect(); } catch (e) { return {}; } })();
        /* A venv with py-desmume is the normal setup; NR_DESMUME_PYTHON points the adapter at it without changing PATH. */
        const py = opts.python || process.env.NR_DESMUME_PYTHON || det.python;
        if (!py) return { available: false, why: 'python3 was not found (set NR_DESMUME_PYTHON to a venv that has py-desmume).' };
        /* Not just `import desmume`: a machine can have the bindings and still fail to start the core
         * (no SDL video device, missing libglib/libGL). Creating one emulator is the real check. */
        const code = [
            'import os',
            'os.environ.setdefault("SDL_VIDEODRIVER", "dummy")',
            'os.environ.setdefault("SDL_AUDIODRIVER", "dummy")',
            'from desmume.emulator import DeSmuME',
            'DeSmuME()',
            'print("nr-emu-ok")'
        ].join('\n');
        try {
            const r = cp.spawnSync(py, ['-c', code], { encoding: 'utf8', timeout: 30000, env: withLibs(Object.assign({}, process.env, { SDL_VIDEODRIVER: 'dummy', SDL_AUDIODRIVER: 'dummy' })) });
            const log = String((r.stdout || '') + (r.stderr || ''));
            if (r.status === 0 && /nr-emu-ok/.test(log)) return { available: true, why: 'ok', python: py, harness };
            if (/No module named|ModuleNotFoundError/.test(log)) return { available: false, why: 'The Python DeSmuME bindings are not installed for ' + py + ' (pip install py-desmume pillow, or use DeSmuME on a desktop).', python: py, harness, log: log.slice(-600) };
            if (/Failed to init DeSmuME|No available video device|libglib|libGL\.so/.test(log)) return { available: false, why: 'DeSmuME cannot start on this machine: ' + (/Failed to init DeSmuME/.test(log) ? 'it failed to initialise (SDL video, libglib or libGL)' : log.split('\n').filter(Boolean)[0]), python: py, harness, log: log.slice(-600) };
            return { available: false, why: 'DeSmuME did not start: ' + (log.split('\n').filter(Boolean).pop() || 'exit ' + r.status), python: py, harness, log: log.slice(-600) };
        } catch (e) { return { available: false, why: 'Could not run python3: ' + e.message }; }
    };
    E.installSteps = () => [
        'Every console has a harness; the DS one is DeSmuME (below), the others are libretro cores (E.setupSteps()).',
        'DeSmuME automation needs Python 3, the py-desmume bindings and Pillow on this computer.',
        'Ubuntu/Debian: sudo apt install python3-venv && python3 -m venv .venv && .venv/bin/pip install py-desmume pillow',
        '  (on Ubuntu 23.04+ a system-wide pip install needs --break-system-packages; a venv is cleaner)',
        'The harness is tools/dsrun.py and starts DeSmuME headless with SDL\'s dummy drivers; try it by hand:  python3 tools/dsrun.py game.nds /tmp/shot 600 --keys "120-125:START" --shots 300',
        'Screenshots land next to the output prefix, so the AI (or you) can look at the frame.'
    ];
    /* one adapter instance. Everything it cannot do says so; nothing silently no-ops. */
    E.open = (id, opts) => {
        opts = opts || {};
        const def = ALL().find(a => a.id === id);
        if (!def) return null;
        const st = { id, status: 'idle', rom: null, last: null, available: true };
        if (def.harness === 'lr') return E.openLR(def, opts);
        if (def.cli) return {
            id, name: def.name, batch: false, capabilities: () => Object.assign({}, def.capabilities), status: () => Object.assign({}, st), getStatus: () => Object.assign({}, st),
            launch: rom => { const r = E.play(id, rom, opts); st.status = r.ok ? 'running' : 'idle'; st.rom = rom; return r; },
            stop: () => { st.status = 'idle'; return { ok: true, msg: 'The ' + def.name + ' window is separate; close it to stop.' }; },
            reset: () => ({ ok: false, code: 'unsupported', msg: def.name + ' has no scripted reset through this adapter.' }),
            pause: () => ({ ok: false, code: 'unsupported', msg: 'No pause through this adapter.' }), resume: () => ({ ok: false, code: 'unsupported', msg: 'No resume through this adapter.' }),
            sendInput: () => ({ ok: false, code: 'unsupported', msg: 'No scripted input through this adapter.' }), captureScreenshot: () => ({ ok: false, code: 'unsupported', msg: 'No screenshot through this adapter.' }),
            saveState: () => ({ ok: false, code: 'unsupported', msg: 'No save states through this adapter.' }), loadState: () => ({ ok: false, code: 'unsupported', msg: 'No load states through this adapter.' }),
            runTest: () => ({ ok: false, code: 'unsupported', msg: def.name + ' cannot run a scripted test; use launch() and look at the window, or the DeSmuME adapter for DS.' })
        };
        const unsupported = what => ({ ok: false, code: 'unsupported', msg: def.name + ' cannot ' + what + ' through this adapter. Read capabilities() first and design the test around runTest().' });
        const api = {
            id, name: def.name, batch: def.batch, capabilities: () => Object.assign({}, def.capabilities), status: () => Object.assign({}, st),
            getStatus: () => Object.assign({}, st),
            launch: rom => {
                if (!rom) return { ok: false, msg: 'launch() needs a ROM path.' };
                if (!E.probe(id, opts).available) return { ok: false, code: 'unavailable', msg: E.probe(id, opts).why, steps: E.installSteps() };
                st.rom = rom; st.status = 'ready'; return { ok: true, msg: 'Ready (batch mode): ' + def.name + ' on ' + rom + '. Use runTest().' };
            },
            reset: () => unsupported('reset'), pause: () => unsupported('pause'), resume: () => unsupported('resume'),
            stop: () => { st.status = 'idle'; return { ok: true, msg: 'Stopped.' }; },
            sendInput: () => unsupported('send one live input'),
            captureScreenshot: () => unsupported('capture a live screenshot'),
            saveState: () => unsupported('save a state'), loadState: () => unsupported('load a state'),
            /* the one operation this adapter really performs */
            runTest: (romPath, script, outDir) => {
                script = script || {};
                if (!isNode) return { ok: false, msg: 'Needs node/desktop.' };
                const probe = E.probe(id, opts);
                if (!probe.available) return { ok: false, code: 'unavailable', msg: probe.why, steps: E.installSteps() };
                const cp = node('child_process'), path = node('path'), fs = node('fs');
                const spawn = opts.spawn || ((cmd, args, o) => cp.spawnSync(cmd, args, o));
                const frames = Math.max(1, Math.min(60000, +script.frames || 600));
                const prefix = path.join(outDir || path.dirname(romPath), 'shot');
                fs.mkdirSync(path.dirname(prefix), { recursive: true });
                const args = [probe.harness, romPath, prefix, String(frames)];
                if (script.shots && script.shots.length) args.push('--shots', script.shots.join(','));
                if (script.keys) args.push('--keys', script.keys);
                if (script.taps) args.push('--taps', script.taps);
                const r = spawn(probe.python || 'python3', args, { encoding: 'utf8', timeout: opts.timeoutMs || 180000, maxBuffer: 8 << 20, env: withLibs(Object.assign({}, process.env)) });
                const shots = fs.readdirSync(path.dirname(prefix)).filter(f => new RegExp('^' + path.basename(prefix) + '_.*\\.png$').test(f)).map(f => path.join(path.dirname(prefix), f)).sort();
                st.status = 'idle'; st.last = { frames, shots: shots.length, code: r.status };
                return {
                    ok: r.status === 0 && shots.length > 0, code: r.status === 0 ? 'ok' : 'failed',
                    msg: r.status === 0 ? 'Played ' + frames + ' frames; ' + shots.length + ' screenshot(s).' : 'The emulator run failed (exit ' + r.status + ').',
                    screenshots: shots, log: String((r.stdout || '') + (r.stderr || '')).slice(-4000), frames
                };
            }
        };
        return api;
    };
    /* one libretro-harness adapter: the same interface and the same honesty as the DS harness */
    E.openLR = (def, opts) => {
        opts = opts || {};
        const st = { id: def.id, status: 'idle', rom: null, last: null, platform: def.platform };
        const unsupported = what => ({ ok: false, code: 'unsupported', msg: def.name + ' cannot ' + what + ' through this adapter. It is a batch harness: read capabilities() and design the check around runTest().' });
        return {
            id: def.id, name: def.name, batch: true, platform: def.platform,
            capabilities: () => Object.assign({}, def.capabilities), status: () => Object.assign({}, st), getStatus: () => Object.assign({}, st),
            launch: rom => {
                if (!rom) return { ok: false, msg: 'launch() needs a ROM path.' };
                const probe = E.probe(def.id, opts);
                if (!probe.available) return { ok: false, code: 'unavailable', msg: probe.why, steps: probe.steps || E.setupSteps() };
                st.rom = rom; st.status = 'ready';
                return { ok: true, msg: 'Ready (batch mode): ' + def.name + ' on ' + rom + '. Use runTest().' };
            },
            reset: () => unsupported('reset'), pause: () => unsupported('pause'), resume: () => unsupported('resume'),
            stop: () => { st.status = 'idle'; return { ok: true, msg: 'Stopped.' }; },
            sendInput: () => unsupported('send one live input'), captureScreenshot: () => unsupported('capture a live screenshot'),
            saveState: () => unsupported('save a state'), loadState: () => unsupported('load a state'),
            runTest: (romPath, script, outDir) => {
                script = script || {};
                if (!isNode) return { ok: false, msg: 'Needs node/desktop.' };
                const probe = E.probe(def.id, opts);
                if (!probe.available) return { ok: false, code: 'unavailable', msg: probe.why, steps: probe.steps || E.setupSteps() };
                const cp = node('child_process'), path = node('path'), fs = node('fs');
                const spawn = opts.spawn || ((cmd, args, o) => cp.spawnSync(cmd, args, o));
                const frames = Math.max(1, Math.min(60000, +script.frames || 600));
                const prefix = path.join(outDir || path.dirname(romPath), 'shot');
                fs.mkdirSync(path.dirname(prefix), { recursive: true });
                const args = [probe.harness, romPath, prefix, String(frames), '--platform', def.platform];
                if (script.shots && script.shots.length) args.push('--shots', script.shots.join(','));
                if (script.keys) args.push('--keys', script.keys);
                const r = spawn(probe.python || 'python3', args, { encoding: 'utf8', timeout: opts.timeoutMs || 300000, maxBuffer: 8 << 20 });
                const shots = fs.readdirSync(path.dirname(prefix)).filter(f => new RegExp('^' + path.basename(prefix) + '_.*\\.png$').test(f)).map(f => path.join(path.dirname(prefix), f)).sort();
                st.status = 'idle'; st.last = { frames, shots: shots.length, code: r.status };
                return {
                    ok: r.status === 0 && shots.length > 0, code: r.status === 0 ? 'ok' : 'failed', platform: def.platform,
                    msg: r.status === 0 ? 'Played ' + frames + ' ' + def.platform + ' frames; ' + shots.length + ' screenshot(s).' : 'The ' + def.platform + ' run failed (exit ' + r.status + ').',
                    screenshots: shots, log: String((r.stdout || '') + (r.stderr || '')).slice(-4000), frames
                };
            }
        };
    };
    /* launch a ROM in the right installed emulator. wait:true runs it synchronously (tests, short sessions). */
    E.play = (id, rom, opts) => {
        opts = opts || {};
        const a = ALL().find(x => x.id === id);
        if (!a) return { ok: false, code: 'unknown', msg: 'No emulator adapter called ' + id + '. Adapters: ' + ALL().map(x => x.id).join(', ') };
        if (!a.cli) return { ok: false, code: 'unsupported', msg: a.name + ' does not launch a command; use open("' + id + '").runTest(...).' };
        if (!rom) return { ok: false, code: 'bad-rom', msg: 'play() needs a ROM path.' };
        const p = E.probe(id, opts);
        if (!p.available) return { ok: false, code: 'unavailable', msg: p.why, steps: a.install || [] };
        const fs1 = isNode ? node('fs') : null;
        if (fs1 && !fs1.existsSync(p.bin)) return { ok: false, code: 'unavailable', msg: p.bin + ' does not exist.', steps: a.install || [] };
        const args = a.cli.args(rom, p.core);
        const cmd = [p.bin].concat(args).join(' ');
        if (opts.wait) {
            const cp = node('child_process');
            const r = (opts.spawnSync || cp.spawnSync)(p.bin, args, { encoding: 'utf8', timeout: opts.timeoutMs || 60000 });
            return { ok: r.status === 0, code: r.status === 0 ? 'ok' : 'failed', msg: (r.status === 0 ? 'Ran ' : 'Exited ' + r.status + ': ') + a.name, cmd, log: String((r.stdout || '') + (r.stderr || '')).slice(-2000) };
        }
        const cp = node('child_process');
        const child = cp.spawn(p.bin, args, { detached: true, stdio: 'ignore' });
        child.on('error', () => {});
        child.unref();
        return { ok: true, msg: 'Launched ' + a.name + '.', pid: child.pid, cmd };
    };
    /* Start a CLI emulator with a ROM and prove it stayed alive for a short window. This is a boot smoke test, not a
       frame check: CLI emulators expose no screenshot API here, so nothing is claimed about what was rendered.
       opts: { ms (default 2500), extraArgs (e.g. ['-video.driver','softfb']), bin } */
    E.smoke = (id, rom, opts = {}) => {
        const a = ALL().find(x => x.id === id);
        if (!a || !a.cli) return { ok: false, code: 'unknown', msg: 'No CLI emulator adapter called ' + id + '.' };
        if (!rom) return { ok: false, code: 'bad-rom', msg: 'smoke() needs a ROM path.' };
        if (!isNode) return { ok: false, code: 'unsupported', msg: 'Needs node/desktop.' };
        const p = E.probe(id, opts);
        if (!p.available) return { ok: false, code: 'unavailable', msg: p.why, steps: a.install || [] };
        const fs = node('fs'); if (!fs.existsSync(rom)) return { ok: false, code: 'bad-rom', msg: 'No such ROM: ' + rom };
        const args = a.cli.args(rom, p.core).concat(opts.extraArgs || []), ms = Math.max(300, Math.min(20000, opts.ms || 2500));
        const r = node('child_process').spawnSync(p.bin, args, { encoding: 'utf8', timeout: ms, killSignal: 'SIGTERM', input: '', maxBuffer: 4 << 20 });
        const ran = !!(r.error && r.error.code === 'ETIMEDOUT'), log = String((r.stdout || '') + (r.stderr || '')).slice(-4000), cmd = [p.bin].concat(args).join(' ');
        return { ok: ran, code: ran ? 'ran' : 'exited', msg: ran ? a.name + ' stayed running for ' + ms + ' ms with the ROM loaded.' : 'Exited before the ' + ms + ' ms window (code ' + r.status + ').', cmd, ms, log };
    };
    /* every console the studio exports to, and which adapters can open it here */
    E.PLATFORMS = ['nds', 'snes', 'gba', 'gbc', 'gb', 'nes', 'n64', 'psx', 'pc'];
    E.matrix = opts => E.PLATFORMS.map(p => {
        const list = E.adapters(opts).filter(a => (a.platforms || [a.platform]).includes(p));
        return { platform: p, ready: list.filter(a => a.available).map(a => a.id), adapters: list };
    });
    /* which console a file belongs to, from its extension: the launcher, the developer tools and the tests all use this */
    E.EXT = { nds: 'nds', sfc: 'snes', smc: 'snes', gba: 'gba', gb: 'gb', gbc: 'gbc', nes: 'nes', z64: 'n64', n64: 'n64', v64: 'n64', exe: 'psx', iso: 'psx', chd: 'psx' };
    E.platformFor = f => E.EXT[String(f || '').split('.').pop().toLowerCase()] || null;
    E.install = id => { const a = ALL().find(x => x.id === id); return a ? (a.install || []) : []; };
    if (typeof module !== 'undefined') module.exports = E; else root.NREmu = E;
})(typeof window !== 'undefined' ? window : globalThis);
