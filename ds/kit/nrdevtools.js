/* nrdevtools.js - the developer tool interface. These are the tools the AI (and the CLI, and you) use to work on a
 * project on disk. Every tool declares its inputs, its output shape and its permission level, and registers itself
 * in nrtools.js so the existing AI dock sees it next to the studio tools.
 *
 * Permission levels (enforced by nrtasks.js):
 *   read         nothing is changed
 *   workspace    changes files inside the project workspace only
 *   command      runs a program (make, python3); needs the toolchain to be installed
 *   destructive  deletes/overwrites something that cannot be rebuilt (always needs approval)
 *   release      produces something that leaves the computer (export_rom, .nds copies); always needs approval
 *
 *   NRDevTools.register()      -> {ok, added:[ids], skipped:[ids]}
 *   NRDevTools.list()          -> the same shapes nrtools.list() gives
 * ctx for every tool: { ws } where ws is an NRWorkspace (defaults to args.dir when a tool takes one)
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const D = {};
    const node = n => { if (!isNode) throw new Error('This tool needs the desktop program or the command line.'); return require(n); };
    const WS = dir => { const w = isNode ? require('./nrworkspace.js') : null; if (!w) throw new Error('Workspaces need node/desktop.'); return w.open(dir); };
    const P = () => isNode ? require('./nrplatform.js') : root.NRPlatform;
    const EMU = () => isNode ? require('./nremu.js') : root.NREmu;
    const ENG = () => isNode ? require('./nrengines.js') : root.NREngineIndex;
    const W3 = () => isNode ? require('./nrworld3d.js') : root.NRWorld3D;
    const ok = (msg, data) => ({ ok: true, msg, data });
    const no = (msg, data) => ({ ok: false, msg, data });
    const get = (ctx, args) => { try { return (ctx && ctx.ws) || WS(args && args.dir); } catch (e) { return null; } };
    /* every developer tool: id, about, args, output, permission */
    const TOOLS = [];
    const def = (id, about, args, output, permission, fn) => TOOLS.push({ id, about, args, output, permission, fn });

    /* ---------------- project management ---------------- */
    def('project_create', 'Create a new on-disk game project for a console. Nintendo DS builds a real devkitARM project; other consoles create a project folder pointing at the shipped engine.', { dir: 'folder to create (must be empty or new)', platform: 'nds|snes|gba|gbc|gb|nes|n64|psx', title: 'game title', gamecode: '4 letters (DS)' }, '{ok, msg, files[]}', 'workspace', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        if (a.platform && String(a.platform).toLowerCase() !== 'nds') {
            const p = P().get(a.platform); if (!p) return no('Unknown platform "' + a.platform + '". Platforms: ' + P().list().map(x => x.id).join(', '));
            ws.write('project.json', { format: 'notareal.project/1', platform: p.id, title: a.title || 'Notareal Game', note: p.note, createdAt: new Date().toISOString() });
            return ok('Created a ' + p.name + ' project record. ' + p.note + ' Build it by exporting from the studio engine for that console.');
        }
        return P().ds.createProject(ws, a);
    });
    def('project_info', 'Read the open project: project.json, files, and whether a ROM exists.', { dir: 'project folder' }, '{ok, project, rom, files}', 'read', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        let project = null; try { project = JSON.parse(ws.read('project.json')); } catch (e) {}
        const roms = ws.list('.', { depth: 1 }).filter(f => !f.dir && /\.(nds|sfc|gb|gba|z64|exe)$/i.test(f.path));
        return ok((project && project.title || 'project') + ' in ' + ws.root + (roms.length ? ' - ROM: ' + roms[0].path : ' - no ROM built yet'), { root: ws.root, project, roms: roms.map(r => r.path), files: ws.list('.', { depth: 2 }).length });
    });
    def('project_list', 'List project folders under a parent directory (a folder counts as a project when it has project.json or a Makefile).', { parent: 'folder that holds projects' }, '{ok, projects[]}', 'read', a => {
        const fs = node('fs'), path = node('path'); const parent = String(a.parent || '.');
        if (!fs.existsSync(parent)) return no('There is no folder ' + parent + '.');
        const out = fs.readdirSync(parent, { withFileTypes: true }).filter(e => e.isDirectory()).map(e => path.join(parent, e.name))
            .filter(d => fs.existsSync(path.join(d, 'project.json')) || fs.existsSync(path.join(d, 'Makefile')))
            .map(d => { let j = null; try { j = JSON.parse(fs.readFileSync(path.join(d, 'project.json'), 'utf8')); } catch (e) {} return { dir: d, title: j && j.title, platform: j && j.platform }; });
        return ok(out.length + ' project(s) under ' + parent, out);
    });

    /* ---------------- files ---------------- */
    def('file_list', 'List files in the project (never outside it).', { dir: 'project folder', path: 'subfolder (optional)', depth: '1-4' }, '{ok, files[{path,dir,size}]}', 'read', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); const files = ws.list(a.path || '.', { depth: Math.max(1, Math.min(4, +a.depth || 3)) });
        return ok(files.length + ' entries under ' + (a.path || '.') + '.', files);
    });
    def('file_read', 'Read a text file from the project.', { dir: 'project folder', path: 'file' }, '{ok, text, bytes}', 'read', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); if (!a.path) return no('file_read needs a path.');
        try { const t = ws.read(a.path); return ok(t.length + ' bytes from ' + a.path, { text: t, bytes: t.length }); } catch (e) { return no('Could not read ' + a.path + ': ' + e.message); }
    });
    def('file_write', 'Write a whole text file into the project (creates folders).', { dir: 'project folder', path: 'file', text: 'contents' }, '{ok, path, bytes}', 'workspace', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); if (!a.path) return no('file_write needs a path.');
        if (typeof a.text !== 'string') return no('file_write needs text.');
        try { ws.write(a.path, a.text); ws.log({ kind: 'file', path: a.path, bytes: a.text.length }); return ok('Wrote ' + a.path + ' (' + a.text.length + ' bytes).', { path: a.path, bytes: a.text.length }); } catch (e) { return no('Refused: ' + e.message); }
    });
    def('file_patch', 'Replace one exact piece of text in a file (fails if it is missing or appears more than once, so it cannot hit the wrong place).', { dir: 'project folder', path: 'file', find: 'exact text to replace', replace: 'new text' }, '{ok, path, replaced}', 'workspace', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); if (!a.path || !a.find) return no('file_patch needs path and find.');
        let t; try { t = ws.read(a.path); } catch (e) { return no('Could not read ' + a.path + '.'); }
        const n = t.split(a.find).length - 1; if (!n) return no('That text is not in ' + a.path + '. Nothing changed.'); if (n > 1) return no('That text appears ' + n + ' times in ' + a.path + '; make it more specific. Nothing changed.');
        ws.write(a.path, t.replace(a.find, a.replace == null ? '' : String(a.replace))); ws.log({ kind: 'patch', path: a.path });
        return ok('Patched ' + a.path + '.', { path: a.path, replaced: 1 });
    });
    def('file_delete', 'Delete a file or folder inside the project. Destructive: needs approval.', { dir: 'project folder', path: 'file or folder' }, '{ok, path}', 'destructive', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); if (!a.path) return no('file_delete needs a path.');
        try { ws.backup('before-delete'); ws.remove(a.path); ws.log({ kind: 'delete', path: a.path }); return ok('Deleted ' + a.path + ' (a backup was taken first).', { path: a.path }); } catch (e) { return no('Refused: ' + e.message); }
    });
    def('source_create', 'Create a source file in the project and register it in the build (source/ files are compiled automatically by the DS Makefile).', { dir: 'project folder', path: 'e.g. source/player.c', text: 'contents' }, '{ok, path}', 'workspace', (a, c) => {
        const r = TOOLS.find(t => t.id === 'file_write').fn(a, c); if (!r.ok) return r;
        return ok('Created ' + a.path + '. The DS Makefile compiles everything in source/ automatically.', r.data);
    });

    /* ---------------- ROM ---------------- */
    const romPath = (a, c) => {
        if (a.path) return a.path;
        const ws = get(c, a); if (!ws) return null;
        const r = ws.list('.', { depth: 1 }).find(f => !f.dir && /\.nds$/i.test(f.path)); return r ? require('path').join(ws.root, r.path) : null;
    };
    def('rom_inspect', 'Read a Nintendo DS ROM header: title, game code, ARM9/ARM7 layout, banner offset and both checksums.', { path: 'ROM path (optional: an .nds in the project)', dir: 'project folder' }, '{ok, rom{title,gameCode,arm9,arm7,headerCrc,logoCrc,...}}', 'read', (a, c) => {
        const p = romPath(a, c); if (!p) return no('No ROM given and none built in the project.');
        try { const r = P().ds.inspect(node('fs').readFileSync(p)); return r.ok ? ok(p + ': ' + r.msg, r.rom) : no(r.msg); } catch (e) { return no('Could not read ' + p + ': ' + e.message); }
    });
    const VFY = () => isNode ? require('./nrverify.js') : root.NRVerify;
    def('rom_verify', 'Check any exported build with the studio\'s own verifier: console signature, header/checksum, entry points and sizes, and every packed game-data section. Covers DS, N64, SNES, GBA, GB/GBC, NES and PlayStation images, so a file that will not boot can be diagnosed without an emulator or an outside ROM tool.', { path: 'ROM path (optional: a ROM in the project)', dir: 'project folder' }, '{ok, platform, size, info, sections[], errors[], warnings[]}', 'read', (a, c) => {
        let p = a.path;
        if (!p) { const ws = get(c, a); if (ws) { const hit = ws.list('.', { depth: 2 }).find(f => !f.dir && /\.(nds|z64|n64|v64|sfc|smc|gba|gb|gbc|nes|exe)$/i.test(f.path)); if (hit) p = node('path').join(ws.root, hit.path); } }
        if (!p) return no('No ROM given and none in the project folder.');
        const V = VFY(); if (!V) return no('The ROM verifier is not loaded here.');
        try {
            const r = V.rom(node('fs').readFileSync(p), { file: p });
            return { ok: r.ok, msg: V.brief(r) + (r.ok ? '' : ' ' + r.errors.join(' ')), data: r };
        } catch (e) { return no('Could not read ' + p + ': ' + e.message); }
    });
    def('rom_validate', 'Check a Nintendo DS ROM really is launchable: logo checksum, header checksum, ARM9/ARM7 bounds, game code, size.', { path: 'ROM path (optional)', dir: 'project folder' }, '{ok, problems[], warnings[], rom}', 'read', (a, c) => {
        const p = romPath(a, c); if (!p) return no('No ROM given and none built in the project.');
        try { const v = P().ds.validate(node('fs').readFileSync(p)); return { ok: v.ok, msg: v.ok ? 'Valid DS ROM (' + (v.warnings.length ? v.warnings.length + ' warning(s)' : 'no warnings') + ').' : 'Invalid: ' + v.problems.join(' '), data: v }; }
        catch (e) { return no('Could not read ' + p + ': ' + e.message); }
    });

    /* ---------------- assets ---------------- */
    def('asset_convert', 'Convert a PNG into DS graphics: 15-bit palette, 4bpp (or 8bpp) tiles and a tilemap, written next to the project. Reports hardware problems (size not a multiple of 8, too many colours, too many tiles).', { dir: 'project folder', png: 'path to a .png', out: 'output name without extension (default: the png name)', maxColors: '16 (default) or 256' }, '{ok, palette[], tileCount, bytes, problems[], files[]}', 'workspace', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); if (!a.png) return no('asset_convert needs png.');
        const fs = node('fs'), path = node('path'); let PNG; try { PNG = require(path.join(__dirname, '..', 'tools', 'node_modules', 'pngjs')); } catch (e) { try { PNG = require('pngjs'); } catch (e2) { return no('The pngjs decoder is not installed next to the kit (ds/tools: npm ci).'); } }
        if (!fs.existsSync(a.png)) return no('There is no file ' + a.png + '.');
        const png = PNG.PNG.sync.read(fs.readFileSync(a.png)), conv = P().ds.convertImage({ width: png.width, height: png.height, rgba: png.data }, { maxColors: +a.maxColors === 256 ? 256 : 16 });
        const base = String(a.out || path.basename(a.png).replace(/\.png$/i, ''));
        const files = [];
        files.push(ws.write('assets/converted/' + base + '.pal.bin', Buffer.from(new Uint16Array(conv.palette).buffer)));
        files.push(ws.write('assets/converted/' + base + '.' + conv.bpp + 'bpp.bin', Buffer.from(conv.tiles)));
        files.push(ws.write('assets/converted/' + base + '.map.bin', Buffer.from(new Uint16Array(conv.tilemap).buffer)));
        files.push(ws.write('assets/converted/' + base + '.json', { source: a.png, width: conv.width, height: conv.height, bpp: conv.bpp, paletteCount: conv.paletteCount, tileCount: conv.tileCount, bytes: conv.bytes, problems: conv.problems }));
        ws.log({ kind: 'asset', png: a.png, base, problems: conv.problems.length });
        return { ok: conv.ok, msg: 'Converted ' + a.png + ': ' + conv.tileCount + ' tiles, ' + conv.paletteCount + ' colours, ' + conv.bytes + ' bytes.' + (conv.problems.length ? ' ' + conv.problems.join(' ') : ''), data: { palette: conv.palette, tileCount: conv.tileCount, bytes: conv.bytes, bpp: conv.bpp, problems: conv.problems, files } };
    });
    def('asset_list', 'List the image/audio assets in the project and any converted DS binaries.', { dir: 'project folder' }, '{ok, assets[]}', 'read', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const all = ws.list('.', { depth: 4 }).filter(f => !f.dir && /\.(png|bmp|wav|it|xm|mod|bin|json)$/i.test(f.path));
        return ok(all.length + ' asset file(s).', all);
    });

    /* ---------------- build ---------------- */
    def('build_project', 'Build the project with its platform toolchain (Nintendo DS: make with devkitARM + libnds), then validate the ROM it produced. Returns the compiler log and the errors.', { dir: 'project folder', timeoutMs: 'limit (default 240000)', jobs: 'parallel jobs', force: 'yes to rebuild everything (make -B)' }, '{ok, code, rom, romInfo, log, errors[], problems[]}', 'command', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const r = P().ds.build(ws, { timeoutMs: +a.timeoutMs || 240000, jobs: +a.jobs || 4 });
        ws.log({ kind: 'build-tool', ok: r.ok, code: r.code });
        return { ok: r.ok, msg: r.msg, data: r };
    });

    /* ---------------- emulator ---------------- */
    def('emulator_list', 'List emulator adapters and exactly which operations each one supports (and which it does not).', {}, '{ok, adapters[{id,available,capabilities,why}]}', 'read', () => {
        const a = EMU().adapters(); return ok(a.map(x => x.id + ': ' + (x.available ? 'ready' : 'unavailable') + (x.available ? '' : ' (' + x.why + ')')).join('; '), a);
    });
    /* the frames a harness wrote, as data URLs, so the assistant's answer and the Console bench can both show the
       console's real picture without a second round trip */
    /* a one-line description of the frame so a model without vision still gets something to reason about */
    const frameNote = f => {
        try {
            const { PNG } = require(node('path').join(__dirname, '..', 'tools', 'node_modules', 'pngjs'));
            const p = PNG.sync.read(node('fs').readFileSync(f)), set = new Set();
            let n = 0, sum = 0;
            for (let i = 0; i < p.data.length; i += 16) { set.add(p.data[i] + ',' + p.data[i + 1] + ',' + p.data[i + 2]); sum += (p.data[i] + p.data[i + 1] + p.data[i + 2]) / 3; n++; }
            const bright = n ? sum / n : 0;
            return p.width + 'x' + p.height + ', ' + (set.size > 200 ? 'many' : set.size) + ' colours, ' + (bright < 40 ? 'mostly dark' : bright > 215 ? 'mostly bright' : 'mid brightness');
        } catch (e) { return null; }
    };
    const shotImages = (files, max) => (files || []).slice(0, max || 4).map(f => {
        try { const b = node('fs').readFileSync(f), m = /_(\d+)\.png$/.exec(f); return { file: f, frame: m ? +m[1] : 'last', bytes: b.length, note: frameNote(f), png: 'data:image/png;base64,' + b.toString('base64') }; }
        catch (e) { return { file: f, frame: null, error: e.message }; }
    });
    def('emulator_run', 'Play a built ROM on its console for N frames with scripted input and save screenshots: every console has a harness (DS: DeSmuME, SNES/GBA/GB/GBC/NES/N64/PSX: the libretro harness). Returns where the PNGs are and up to 4 of them inline so you can look at the frame. No pause or save states: it is a batch run.', { rom: 'path to the ROM (.nds .sfc .smc .gba .gb .gbc .nes .z64 .exe .iso)', console: 'optional, when the extension is ambiguous', frames: 'how many frames (default 600)', keys: 'holds, e.g. "120-125:START,300-360:RIGHT+B"', shots: 'frames to screenshot, e.g. "180,600"', outDir: 'folder for screenshots', maxImages: 'how many frames to return inline (default 4)' }, '{ok, console, adapter, screenshots[], images[], frames, log}', 'command', a => {
        const rom = String(a.rom || ''); if (!rom) return no('Give the path of the ROM to play.');
        const E = EMU(), plat = String(a.console || '').trim() || E.platformFor(rom);
        if (!plat) return no('That file type is not a console the studio knows: .nds .sfc .smc .gba .gb .gbc .nes .z64 .exe .iso');
        const ready = E.adapters().filter(x => x.batch && (x.platforms || [x.platform]).includes(plat) && x.available);
        if (!ready.length) return no('There is no emulator harness ready for ' + plat + ' on this computer. ' + E.setupSteps().join(' ') + ' Alternatively open the ROM in the studio\'s built-in player (no install) and run emu_test.', { steps: E.setupSteps(), matrix: E.matrix(), builtin: 'emu_play then emu_test' });
        const r = E.open(ready[0].id).runTest(rom, { frames: +a.frames || 600, keys: a.keys, shots: a.shots ? String(a.shots).split(',').map(Number).filter(n => !isNaN(n)) : [] }, a.outDir);
        const images = r.ok ? shotImages(r.screenshots, Math.max(1, Math.min(8, +a.maxImages || 4))) : [];
        return { ok: r.ok, msg: r.msg + (images.length ? ' ' + images.length + ' frame(s) returned inline.' : ''), data: Object.assign({}, r, { console: plat, adapter: ready[0].id, images }) };
    });
    /* screen_read: a text-only model cannot look at a PNG, so this turns a screenshot into words it can reason about:
       the text on it (tesseract OCR when installed), brightness, colour count, how much is near-black, and, given a
       second shot, how much of the picture changed. This is how Claude/Freebuff checked "logo shows", "OFF THE EDGE!"
       appears, "the menu moved" - Joy can now make the same checks on emulator_run screenshots. */
    const pngStats = f => {
        const { PNG } = require(node('path').join(__dirname, '..', 'tools', 'node_modules', 'pngjs'));
        const p = PNG.sync.read(node('fs').readFileSync(f)), set = new Map();
        let n = 0, sum = 0, dark = 0;
        for (let i = 0; i < p.data.length; i += 8) { const r = p.data[i], g = p.data[i + 1], b = p.data[i + 2], k = (r >> 4) + ',' + (g >> 4) + ',' + (b >> 4); set.set(k, (set.get(k) || 0) + 1); const v = (r + g + b) / 3; sum += v; if (v < 24) dark++; n++; }
        const top = [...set.entries()].sort((a, b) => b[1] - a[1]).slice(0, 4).map(([k, c]) => ({ rgb: k.split(',').map(x => +x * 16 + 8), share: +(c / n).toFixed(3) }));
        return { png: p, width: p.width, height: p.height, colours: set.size, brightness: Math.round(n ? sum / n : 0), darkShare: +(n ? dark / n : 0).toFixed(3), top };
    };
    const ocr = f => {
        const cp = node('child_process'), w = cp.spawnSync('which', ['tesseract']);
        if (w.status !== 0) return { text: null, note: 'tesseract is not installed, so no text was read' };
        const r = cp.spawnSync('tesseract', [f, 'stdout', '--psm', '6'], { encoding: 'utf8', timeout: 30000 });
        return { text: String(r.stdout || '').replace(/[^\x20-\x7e\n]/g, '').split('\n').map(x => x.trim()).filter(x => x.length > 1).join(' | ').slice(0, 1200) };
    };
    def('screen_read', 'Describe a screenshot in words so it can be checked without eyes: the text on it (OCR), brightness, how much is black, the main colours, and (with compare) how much changed from another shot. Use it after emulator_run to confirm a screen really shows what you expect (a logo, a menu, a message such as OFF THE EDGE!, a moving race) before telling the user it works. Give expect to test for words.', { file: 'PNG path', compare: 'optional second PNG to diff against', expect: 'optional words that should be on screen (comma separated)' }, '{ok, text, brightness, darkShare, colours, top[], changed?, found[], missing[]}', 'read', a => {
        const fs = node('fs'), f = String(a.file || ''); if (!f || !fs.existsSync(f)) return no('Give file: the path of a PNG (emulator_run returns them).');
        let st; try { st = pngStats(f); } catch (e) { return no('Could not read that PNG: ' + e.message); }
        const o = ocr(f), data = { file: f, width: st.width, height: st.height, brightness: st.brightness, darkShare: st.darkShare, colours: st.colours, top: st.top, text: o.text, ocrNote: o.note || null };
        if (a.compare) {
            try { const b = pngStats(String(a.compare)); if (b.width !== st.width || b.height !== st.height) data.changed = null; else { let d = 0, n = 0; for (let i = 0; i < st.png.data.length; i += 16) { if (Math.abs(st.png.data[i] - b.png.data[i]) + Math.abs(st.png.data[i + 1] - b.png.data[i + 1]) + Math.abs(st.png.data[i + 2] - b.png.data[i + 2]) > 48) d++; n++; } data.changed = +(d / n).toFixed(3); } }
            catch (e) { data.changed = null; }
        }
        const want = String(a.expect || '').split(',').map(x => x.trim()).filter(Boolean), txt = String(o.text || '').toUpperCase().replace(/\s+/g, ' ');
        data.found = want.filter(w => txt.includes(w.toUpperCase())); data.missing = want.filter(w => !txt.includes(w.toUpperCase()));
        const words = [st.width + 'x' + st.height, st.darkShare > 0.9 ? 'almost all black (nothing drawn?)' : st.brightness + ' brightness', st.colours + ' colour groups'];
        if (data.changed != null) words.push(Math.round(data.changed * 100) + '% of the picture changed');
        if (o.text) words.push('text: ' + o.text.slice(0, 200)); else if (o.note) words.push(o.note);
        if (want.length) words.push(data.missing.length ? 'MISSING: ' + data.missing.join(', ') : 'all expected words found');
        return { ok: !want.length || (!data.missing.length && o.text != null), msg: words.join('; ') + '.', data };
    });
    /* rom_freshness: the shipped template ROM an exporter patches must be newer than the engine source it was built from.
       Stale templates shipped skate fixes that were never in the ROM (2026-12-07); this catches that before anyone says "fixed". */
    def('rom_freshness', 'Check every engine (or one) for a stale template ROM: lists engines whose built .nds/.z64 is older than their C sources, so a fix in the source is not in the ROM the studio exports. Run it before saying a source fix reached the game; rebuild with engine_build and copy the new ROM over the template.', { engine: 'optional engine folder name (e.g. skate64)' }, '{ok, stale[{engine, rom, romTime, newestSource, sourceTime}], fresh[]}', 'read', a => {
        const fs = node('fs'), path = node('path'), E = path.join(__dirname, '..', 'engine');
        const walk = (d, ext, out) => { let l = []; try { l = fs.readdirSync(d, { withFileTypes: true }); } catch (e) { return out; } for (const x of l) { if (x.name === 'build' || x.name.startsWith('.')) continue; const p = path.join(d, x.name); if (x.isDirectory()) walk(p, ext, out); else if (ext.test(x.name)) out.push(p); } return out; };
        const names = fs.readdirSync(E).filter(n => (!a.engine || n === String(a.engine)) && fs.statSync(path.join(E, n)).isDirectory());
        const stale = [], fresh = [];
        for (const n of names) {
            const dir = path.join(E, n), roms = walk(dir, /\.(nds|z64)$/i, []), src = walk(dir, /\.(c|h|S|s)$/, []).filter(f => !/_default\.h$|store_art\.h$|_songs\.h$/.test(f));
            if (!roms.length || !src.length) continue;
            const newest = src.map(f => ({ f, t: fs.statSync(f).mtimeMs })).sort((x, y) => y.t - x.t)[0];
            for (const r of roms) { const t = fs.statSync(r).mtimeMs, row = { engine: n, rom: path.relative(E, r), romTime: new Date(t).toISOString(), newestSource: path.relative(E, newest.f), sourceTime: new Date(newest.t).toISOString() }; (t + 5000 < newest.t ? stale : fresh).push(row); }
        }
        return ok(stale.length ? stale.length + ' stale ROM(s): ' + stale.map(s => s.rom + ' (older than ' + s.newestSource + ')').join('; ') + '. File times can lie after a fresh clone: if unsure, rebuild with engine_build.' : 'No template ROM is older than its source (' + fresh.length + ' checked).', { stale, fresh });
    });
    /* rom_study: Joy's curiosity, as a tool. Play a ROM in the harness with a study script (boot, menus, wander, every
       button), read every screenshot into words, and keep what she saw as a note in her study journal (nrjoy.js). */
    def('rom_study', 'Study a ROM like a curious player: play it in the emulator harness with a study script (boot, open menus, wander, try every button), read every screenshot into words (text, darkness, movement) and save what was seen as a note in Joy\'s study journal. Use it to learn how real games present menus, HUDs, cameras and feel, then compare with the user\'s game.', { rom: 'path to the ROM', console: 'optional console id', outDir: 'optional folder for the screenshots' }, '{ok, note, reads[], screenshots[]}', 'command', a => {
        const rom = String(a.rom || ''); if (!rom) return no('Give the ROM to study (a path on this computer).');
        const JY = require('./nrjoy.js'), E = EMU(), plat = String(a.console || '').trim() || E.platformFor(rom), sc = JY.studyScript(plat);
        const outDir = a.outDir || node('path').join(node('os').tmpdir(), 'joy_study_' + Date.now());
        const run = D.run('emulator_run', { rom, console: plat, frames: sc.frames, keys: sc.keys, shots: sc.shots.join(','), outDir, maxImages: 1 });
        if (!run.ok) return no('I could not play it: ' + run.msg, run.data);
        const files = (run.data && run.data.screenshots) || [], reads = [];
        files.forEach((f, i) => { const r = D.run('screen_read', { file: f, compare: i ? files[i - 1] : undefined }); if (r.data) reads.push({ file: f, text: r.data.text, darkShare: r.data.darkShare, changed: r.data.changed, brightness: r.data.brightness }); });
        const note = JY.studyNote({ rom, console: plat, frames: sc.frames, reads });
        JY.addNote(note);
        return ok(note.text, { note, reads, screenshots: files });
    });
    def('emulator_check', 'Which console has a working emulator on this computer right now, with the harness and the launch-only players found for each, and what is missing.', {}, '{ok, consoles[{console, ready[], harness[], launch[]}], missing[], steps[]}', 'read', () => {
        const E = EMU(), m = E.matrix().filter(x => x.platform !== 'pc');
        const consoles = m.map(x => ({ console: x.platform, ready: x.ready, harness: x.adapters.filter(a => a.batch).map(a => a.id), launch: x.adapters.filter(a => !a.batch && a.available).map(a => a.id) }));
        const missing = consoles.filter(x => !x.ready.length).map(x => x.console);
        return ok(consoles.map(x => x.console + ': ' + (x.ready.length ? 'ready (' + x.ready.join(', ') + ')' : 'nothing installed')).join('; ') + (missing.length ? '. Provision the harness with emulator_setup.' : '.'), { consoles, missing, steps: E.setupSteps() });
    });
    def('emulator_setup', 'Build the headless emulator harness and download the core for every console (SNES, GBA, GB/GBC, NES, N64, PlayStation), or for one console. One time per computer; about 35 MB into ds/.emu-libs, nothing installed system-wide. Safe to run again.', { console: 'optional: snes|gba|gb|gbc|nes|n64|psx' }, '{ok, log, matrix}', 'command', a => {
        const path = node('path'), cp = node('child_process');
        const script = path.join(__dirname, '..', 'tools', 'emusetup.py');
        const args = [script].concat(a.console ? ['--platform', String(a.console)] : []);
        const r = cp.spawnSync(process.env.PYTHON || 'python3', args, { encoding: 'utf8', timeout: 300000, maxBuffer: 8 << 20 });
        const log = String((r.stdout || '') + (r.stderr || '')).slice(-4000);
        const m = EMU().matrix().filter(x => x.platform !== 'pc');
        return { ok: r.status === 0, msg: r.status === 0 ? 'Harness provisioned: ' + m.map(x => x.platform + (x.ready.length ? ' ✔' : ' ✖')).join(' ') : 'The setup failed: ' + (log.split('\n').filter(Boolean).pop() || 'exit ' + r.status), data: { log, matrix: m } };
    });
    def('emulator_play_file', 'Open an exported ROM in the player installed on this computer (a window, not a check) (DS, SNES, GBA, GB/GBC, NES, N64, PlayStation), working out the console from the file extension. The console comes from the file extension; when no emulator is installed it says exactly what to install instead of failing silently.', { rom: 'path to the exported ROM' }, '{ok, emulator, cmd, steps[]}', 'command', a => {
        const rom = String(a.rom || ''); if (!rom) return no('Give the path of the ROM to play.');
        const plat = EMU().platformFor(rom);
        if (!plat) return no('That file type is not a console the studio knows: .nds .sfc .gba .gb .gbc .nes .z64 .exe .iso');
        const E = EMU(), list = E.adapters().filter(x => (x.platforms || [x.platform]).includes(plat)), ready = list.filter(x => x.available);
        if (!ready.length) return no('No ' + plat + ' emulator is installed. ' + list.map(x => x.name + ': ' + (x.install || []).join(' ')).join('  '));
        const r = E.play(ready[0].id, rom);
        return { ok: !!r.ok, msg: r.msg, data: r };
    });
    def('gameplay_test', 'The whole loop in one call: build the project, check the ROM, play it in the emulator with scripted input, collect screenshots and report what worked. Stops at the first stage that is unavailable and says which.', { dir: 'project folder', frames: 'frames to play (default 900)', keys: 'input holds', shots: 'frames to screenshot' }, '{ok, stages[{stage,ok,msg}], rom, screenshots[], report}', 'command', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const stages = [], t = (stage, r) => { stages.push({ stage, ok: !!r.ok, msg: r.msg }); ws.log({ kind: 'stage', stage, ok: !!r.ok, msg: String(r.msg || '').slice(0, 300) }); return r; };
        const b = t('build', P().ds.build(ws, {}));
        const romAbs = b.data && b.data.rom ? node('path').join(ws.root, b.data.rom) : null;
        if (!b.ok) return { ok: false, msg: 'Stopped at build: ' + b.msg, data: { stages, report: D.report(stages) } };
        t('validate', P().ds.validate(ws.readBin(b.data.rom)));
        const emu = EMU().open('desmume'); const probe = EMU().probe('desmume');
        if (!probe.available) { stages.push({ stage: 'emulator', ok: false, msg: probe.why }); return { ok: false, msg: 'Built and validated the ROM, but the emulator is not available here: ' + probe.why, data: { stages, rom: b.data.rom, report: D.report(stages) } }; }
        const run = t('play', emu.runTest(romAbs, { frames: +a.frames || 900, keys: a.keys, shots: a.shots ? String(a.shots).split(',').map(Number) : [60, 300] }, node('path').join(ws.root, '.devkit', 'shots')));
        return { ok: !!(run.ok), msg: run.ok ? 'Built, validated, played ' + run.data.frames + ' frames and saved ' + run.data.screenshots.length + ' screenshot(s).' : 'The ROM built but the emulator run failed: ' + run.msg, data: { stages, rom: b.data.rom, screenshots: run.data && run.data.screenshots, report: D.report(stages) } };
    });

    /* ---------------- art doctrine: the techniques of the best games on each console ---------------- */
    const ART = () => isNode ? require('./nrartstyle.js') : (root.NRArtStyle || null);
    def('art_knowledge', 'Read the studio art doctrine: for each console, the techniques the best-looking games used (colour counts, ramps, dither, light, tile rules, character wrap sizes), the one-line description of what that console\'s bake does to a picture (technique), the character options it can draw (hairStyles, beards, eyeShapes, paints, costumes), and the games and sources behind every rule. This is the brief an image generator must follow; use art_prompt for the ready-made prompt and art_bake to see it.', { console: 'optional: gb|gbc|nes|snes|gba|ds|n64|psx|pc' }, '{ok, specs[], sources[]}', 'read', a => {
        const A = ART(); if (!A) return no('The art doctrine is not loaded.');
        const con = String(a.console || '').trim(), specs = con ? [A.spec(con)] : A.all();
        if (con && !A.spec(con)) return no('There is no art doctrine for "' + con + '". Consoles: ' + A.consoles().join(', '));
        return ok(specs.map(s => s.name + ': ' + s.colours + ' colours, ' + s.shades + ' shades a material, ' + s.dither + '; technique: ' + s.technique + '; look: ' + s.games.join(', ')).join('\n'), { specs, techniques: A.techniques(), sources: A.SOURCES });
    });
    def('art_prompt', 'The image-generation brief for one console and one subject, built from the studio art doctrine: colour count, ramps, dither, light, tile grid and the games it should feel like.', { console: 'gb|gbc|nes|snes|gba|ds|n64|psx|pc', subject: 'what the picture is, e.g. "a stone wall tile"' }, '{ok, prompt}', 'read', a => {
        const A = ART(); if (!A) return no('The art doctrine is not loaded.');
        const con = String(a.console || 'ds'); if (!A.spec(con)) return no('Consoles: ' + A.consoles().join(', '));
        return ok(A.prompt(con, String(a.subject || 'a game texture')));
    });
    def('art_bake', 'Make or convert art in one console’s technique: each console has its own pass (GB four shades plus outline, GBC per-tile palette, NES attribute blocks, SNES pre-rendered relief and banded skies, GBA a translucent second layer, DS toon bands, N64 filtered no-dither with coloured fog, PSX dither and affine warp, PC smooth). kind texture|tileset|prerender generates it (ground, wall and building tiles included); give path to bake an existing PNG instead. Returns the picture inline so you can look at it.', { console: 'gb|gbc|nes|snes|gba|ds|n64|psx|pc', kind: 'texture|tileset|prerender (default texture)', material: 'texture kind: grass, stone, brick, wood, metal, tile, snow, dirt, sand, cobble, concrete, asphalt, carpet, ice, lava, water, mud, leaves, fabric, rust; or a pre-render: orb, rock, crate, hero, tree', path: 'optional PNG to convert instead of generating', size: 'pixels (default 32; tileset 16)', seed: 'number' }, '{ok, image (data URL), width, height, spec}', 'read', a => {
        const A = ART(); if (!A) return no('The art doctrine is not loaded.');
        const con = String(a.console || 'ds'); if (!A.spec(con)) return no('Consoles: ' + A.consoles().join(', '));
        const kind = String(a.kind || 'texture'), mat = String(a.material || 'stone').toLowerCase(), size = +a.size || (kind === 'tileset' ? 16 : 32), seed = +a.seed || 7;
        let im;
        if (a.path) {
            try { const { PNG } = require(node('path').join(__dirname, '..', 'tools', 'node_modules', 'pngjs')); const p = PNG.sync.read(node('fs').readFileSync(String(a.path))); im = { w: p.width, h: p.height, data: p.data }; }
            catch (e) { return no('Could not read that PNG: ' + e.message); }
            im = A.bake(im, con);
        } else if (kind === 'tileset') im = A.tileset(mat, con, { size, seed });
        else if (kind === 'prerender') im = A.prerender(mat, con, { size, seed });
        else im = A.texture(mat, con, { size, seed });
        const url = A.dataURL(im);
        return ok(kind + ' ' + mat + ' for the ' + A.spec(con).name + ' (' + im.w + 'x' + im.h + ', ' + (im.ramps ? im.ramps.length + ' material ramps' : 'baked') + ')', { image: url, width: im.w, height: im.h, spec: A.spec(con), png: url });
    });
    def('char_wrap', 'Give 3D characters their face and body wrap, the way the wrestling engines do, on every 3D engine: attach both textures to each character in the open project (project.json) and save, or return them without a project. In a project each character uses its own look (hair, beard, eyes, paint, outfit, accent, scar, heel); the look options here draw one character without a project. A wrap the user uploaded is never replaced; a generated one is remade for the console it is exported to.', { dir: 'project folder', console: 'optional, default the project console', force: 'yes to replace wraps that already exist', name: 'character name, seeds the look', hair: '0-7 hair style', beard: '0 none, 1 stubble, 2 goatee, 3 full', eyes: '0-3 eye shape', paint: '0 none, 1 stripe, 2 cheeks', outfit: '0 singlet, 1 trunks, 2 shirt, 3 suit', accent: 'R,G,B emblem and trim colour', scar: 'yes', heel: 'yes', skin: 'R,G,B' }, '{ok, made[], console, images}', 'workspace', (a, c) => {
        const A = ART(); if (!A) return no('The art doctrine is not loaded.');
        const ws = get(c, a); let P = null;
        try { P = ws ? JSON.parse(ws.read('project.json')) : null; } catch (e) { P = null; }
        const con = String(a.console || (P && P.console) || 'ds');
        if (!A.spec(con)) return no('Consoles: ' + A.consoles().join(', '));
        const rgb = v => { const m = String(v || '').match(/\d+/g); return m && m.length >= 3 ? [+m[0], +m[1], +m[2]] : null; };
        const look = { name: String(a.name || 'Character'), hairStyle: Math.max(0, Math.min(7, +a.hair || 0)), beard: Math.max(0, Math.min(3, +a.beard || 0)), eyes: Math.max(0, Math.min(3, +a.eyes || 0)), paint: Math.max(0, Math.min(2, +a.paint || 0)), costume: Math.max(0, Math.min(3, +a.outfit || 0)), scar: String(a.scar) === 'yes', heel: String(a.heel) === 'yes' };
        if (rgb(a.accent)) look.accent = rgb(a.accent);
        if (rgb(a.skin)) look.skin = rgb(a.skin);
        const face = A.faceWrap(con, look), body = A.bodyWrap(con, look);
        if (!P) return ok('No project folder: here is ' + look.name + ' as a ' + A.spec(con).name + ' face and body wrap (' + A.hairStyles()[look.hairStyle] + ', ' + A.costumes()[look.costume] + ').', { console: con, made: [], look, face: A.dataURL(face), body: A.dataURL(body), spec: A.spec(con) });
        if (String(a.force) === 'yes' && P.sprite3d && Array.isArray(P.sprite3d.models)) P.sprite3d.models.forEach(m => { delete m.face; delete m.body; });
        const r = A.ensureChars(P, con);
        if (!r.ok) return no(r.why);
        try { ws.write('project.json', JSON.stringify(P, null, 2)); } catch (e) { return no('The wraps were made but could not be saved: ' + e.message); }
        const first = (P.sprite3d.models[0] || {});
        return ok('Face and body wrap on ' + r.made.length + ' of ' + r.total + ' 3D character(s) in ' + con + ' style, saved to project.json.', { console: con, made: r.made, images: { face: first.face && first.face.src, body: first.body && first.body.src }, spec: A.spec(con) });
    });

    /* ---------------- the AKI N64 wrestling doctrine ---------------- */
    def('wrestling_knowledge', 'What the AKI N64 wrestling games actually do, for designing, balancing or explaining the wrestling game: the damage formula (three sums and a clamp), the spirit meter, reversals, the pin rule, every move flag bit, the music and entrance-theme format, the Z64 cartridge header, and the arena/outfit look this engine can draw.', { topic: 'rules|moves|look|audio|cart|all (default all)', move: 'optional move id or name, for that move\'s AKI row' }, '{ok, topic, facts}', 'read', a => {
        const W = isNode ? require('./nrwrestling64.js') : root.NRWrestling64;
        if (!W || !W.AKI) return no('The wrestling doctrine is not loaded.');
        const topic = String(a.topic || 'all').toLowerCase(), A = W.AKI, out = {};
        if (topic === 'rules' || topic === 'all') out.rules = {
            hp: A.hp, hpFloor: A.hpFloor, condition: A.condition, special: A.special, level: A.level,
            damage: 'part1 (condition + 50) * base / 100; part2 (attack - defence) * base / 10; part3 (spirit attacker - spirit defender) / 20, only when base is not 0; sum the positive parts, special mode fixes condition at 50 and multiplies by 1.2; HP falls by the sum, maximum HP by a quarter of it (floored)',
            pin: { lead: A.pinLead, count: A.pinCount, note: 'in Revenge the first two pins only win with a 70-point spirit lead; three counts to a fall' },
            spirit: '0..100; a full meter is the only way into special mode and the finisher',
            slots: A.slots, costumes: A.costumes,
            example: W.akiDamage({ base: 35, cond: 50, atk: 3, def: 3, spiritA: 50, spiritD: 50 })
        };
        if (topic === 'moves' || topic === 'all') {
            const want = String(a.move || '').trim().toLowerCase();
            out.moves = W.MOVES.map(m => ({ id: m.id, name: m.name, slot: m.type, dmg: m.dmg, reversal: m.reversal, aki: m.aki, flags: W.moveFlags(m) }))
                .filter(m => !want || m.name.toLowerCase() === want || String(m.id) === want);
            out.flagBits = W.FLAGS;
            out.missing = out.moves.length ? 0 : 'no move with that name or id';
        }
        if (topic === 'look' || topic === 'all') out.look = {
            arenas: W.ARENAS, palette: 'the header stores 5 bits a channel (the engine masks with 31); the editor shows 8-bit hex and snaps',
            skin: W.SKIN, hair: W.HAIR, trunks: W.TRUNKS, boots: W.BOOTS,
            note: 'trunks and boots are index formulas in the engine, so each has only 32 colours; `top` is a bare-chest/singlet switch in the trunks colour, not a colour of its own'
        };
        if (topic === 'audio' || topic === 'all') out.audio = {
            outputRateHz: A.audio.rate, themeRateHz: A.audio.themeRate, bytesPerSecond: A.audio.themeBytesPerSec,
            tickHz: A.audio.tickHz, voices: A.audio.voices, rightDelayTicks: A.audio.rightDelayTicks, channelsPerSong: A.audio.channels,
            ticksPerFrame: bpm => W.ticksPerFrame(bpm),
            theme: sec => ({ seconds: sec, bytes: W.themeBytes(sec) }),
            facts: ['a song is a note list played 60 times a second with a short sample bank, not a recording',
                'the later four games play at 28,805.8 Hz and loop most songs forever',
                'an entrance theme is one long mono sample played two octaves down, so a quarter of the output rate: 7,200 Hz, 4,050 bytes a second',
                'No Mercy fits 27 songs and 39.6 minutes of music in 145,782 bytes of sequence data']
        };
        if (topic === 'cart' || topic === 'all') out.cart = { header: A.cart, games: A.games, check: 'W.checkCart(bytes) -> magic, productCode, revision, checksum1, checksum2, known' };
        if (!Object.keys(out).length) return no('Topics: rules, moves, look, audio, cart, all.');
        return ok('AKI N64 wrestling doctrine (' + topic + (out.moves ? ', ' + out.moves.length + ' move(s)' : '') + '): the damage formula is three sums and a clamp, a full spirit meter is the only way into special mode, and an entrance theme is one 7,200 Hz mono sample at 4,050 bytes a second.', out);
    });

    /* ---------------- inventory (DS rpg3d) ---------------- */
    const projectJson = ws => { try { return JSON.parse(ws.read('project.json')); } catch (e) { return null; } };
    const invMode = p => (p && p.arcade && p.arcade.mode) || 'rpg3d';
    const invRaw = p => p && p.arcade && p.arcade.cfg ? p.arcade.cfg.inventory : undefined;
    def('inventory_list', 'List the items a Nintendo DS game type can put in the starting inventory: id, name, effect (heal / rads / ammo / not usable) and amount.', { mode: 'game type (rpg3d)' }, '{ok, mode, items[{id,item,name,kind,amount}]}', 'read', a => {
        const mode = a.mode || 'rpg3d';
        if (mode !== 'rpg3d') return no('Only rpg3d has an inventory on the DS (got "' + mode + '").');
        const items = W3().inventoryTable(); return ok(items.length + ' items for ' + mode, { mode, items });
    });
    def('inventory_validate', 'Check a starting inventory without changing anything: unknown items, counts outside 1-255, the same item twice, more than 8 slots.', { slots: '[{ item, count }] (item = stim, radaway, radx, soda, bullets, shells, scrap, chip)' }, '{ok, problems[], slots[]}', 'read', a => {
        const v = W3().validateInventory(a.slots);
        return { ok: v.ok, msg: v.ok ? v.slots.length + ' valid slot(s)' : v.problems.join('; '), data: v };
    });
    def('inventory_inspect', 'Read the starting inventory a DS project packs into its rpg3d ROM (project.json -> arcade.cfg.inventory), resolved against the item table.', { dir: 'project folder' }, '{ok, mode, configured, slots[], problems[]}', 'read', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const p = projectJson(ws); if (!p) return no('There is no project.json in ' + ws.root + '.');
        const raw = invRaw(p), mode = invMode(p), v = W3().validateInventory(raw == null ? W3().inventoryDefault() : raw, mode);
        return { ok: v.ok, msg: v.slots.length + ' slot(s)' + (raw == null ? ' (defaults: the project has not set an inventory yet)' : '') + (v.problems.length ? ' - ' + v.problems.join('; ') : ''), data: { mode, configured: raw != null, slots: v.slots, problems: v.problems } };
    });
    def('inventory_edit', 'Set the starting inventory of a DS rpg3d project (project.json -> arcade.cfg.inventory). Invalid inventories are refused and the file is left alone; a backup is taken first.', { dir: 'project folder', slots: '[{ item, count }]' }, '{ok, before[], after[], problems[]}', 'workspace', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const p = projectJson(ws); if (!p) return no('There is no project.json in ' + ws.root + '.');
        const mode = invMode(p); if (mode !== 'rpg3d') return no('This project is ' + mode + '; only rpg3d has an inventory on the DS. Nothing changed.');
        const v = W3().validateInventory(a.slots, mode);
        if (!a.slots) return no('inventory_edit needs slots, e.g. [{ item: "stim", count: 2 }]. Nothing changed.');
        if (!v.ok) return no('Refused: ' + v.problems.join('; ') + '. Nothing changed.');
        const before = W3().validateInventory(invRaw(p) == null ? W3().inventoryDefault() : invRaw(p), mode).slots;
        ws.backup('before-inventory');
        p.arcade = p.arcade || {}; p.arcade.mode = mode; p.arcade.cfg = p.arcade.cfg || {};
        p.arcade.cfg.inventory = v.slots.map(s => ({ item: s.item, count: s.count }));
        ws.write('project.json', p);
        ws.log({ kind: 'inventory', before: before.map(s => s.item + ' x' + s.count), after: v.slots.map(s => s.item + ' x' + s.count) });
        return ok('Starting inventory set: ' + v.slots.map(s => s.name + ' x' + s.count).join(', ') + '. Rebuild to pack it into the ROM.', { before, after: v.slots, problems: [] });
    });

    /* ---------------- engine rules (ds/world3d customization) ---------------- */
    const rulesMode = p => (p && p.arcade && p.arcade.mode) || 'rpg3d';
    const rulesRaw = p => p && p.arcade && p.arcade.cfg ? p.arcade.cfg.rules : undefined;
    def('world3d_rules', 'List the ds/world3d engine-rule presets and the rules a DS 3D project uses now: enemy toughness, loot richness, day length, honor per kill and extra enemies. These are the knobs a user turns without touching C.', { dir: 'project folder' }, '{ok, presets{}, current{}, rules{}}', 'read', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const p = projectJson(ws); if (!p) return no('There is no project.json in ' + ws.root + '.');
        const mode = rulesMode(p);
        if (W3().ruleModes().indexOf(mode) < 0) return no('This project is ' + mode + '; engine rules exist for ' + W3().ruleModes().join(', ') + '.');
        const res = W3().resolveRules({ rules: rulesRaw(p) }, mode);
        return ok(mode + ': ' + res.rules.preset + ' (enemy scale ' + res.rules.enemyScale + '%, loot ' + res.rules.lootChance + '%, day ' + res.rules.dayLen + 's, honor ' + res.rules.honorStart + ' ' + (res.rules.honorStep >= 0 ? '+' : '') + res.rules.honorStep + '/kill, +' + res.rules.extraSpawns + ' enemies)', { presets: W3().PRESETS, current: rulesRaw(p) == null ? null : rulesRaw(p), rules: res.rules, problems: res.problems });
    });
    def('world3d_set_rules', 'Set the engine rules of a DS 3D project from a preset plus overrides (project.json -> arcade.cfg.rules). Invalid values are refused and the file is left alone; a backup is taken first.', { dir: 'project folder', preset: 'wasteland | frontier | mayhem', rules: 'optional overrides, e.g. { enemyScale: 150, extraSpawns: 6 }' }, '{ok, before{}, after{}, problems[]}', 'workspace', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const p = projectJson(ws); if (!p) return no('There is no project.json in ' + ws.root + '.');
        const mode = rulesMode(p);
        if (W3().ruleModes().indexOf(mode) < 0) return no('This project is ' + mode + '; engine rules exist for ' + W3().ruleModes().join(', ') + '. Nothing changed.');
        const over = a.rules && typeof a.rules === 'object' ? a.rules : {};
        if (!a.preset && !Object.keys(over).length) return no('world3d_set_rules needs a preset or rules. Nothing changed.');
        if (a.preset && !W3().PRESETS[a.preset]) return no('There is no preset "' + a.preset + '". Try ' + Object.keys(W3().PRESETS).join(', ') + '. Nothing changed.');
        const v = W3().resolveRules({ rules: Object.assign({}, over, a.preset ? { preset: a.preset } : {}) }, mode);
        if (!v.ok) return no('Refused: ' + v.problems.join('; ') + '. Nothing changed.');
        const before = W3().resolveRules({ rules: rulesRaw(p) }, mode).rules;
        ws.backup('before-rules');
        p.arcade.mode = mode; p.arcade.cfg = p.arcade.cfg || {}; p.arcade.cfg.rules = v.rules;
        ws.write('project.json', p);
        ws.log({ kind: 'rules', before, after: v.rules });
        return ok('Engine rules set: ' + v.rules.preset + ' (enemy scale ' + v.rules.enemyScale + '%, loot ' + v.rules.lootChance + '%, day ' + v.rules.dayLen + 's, honor ' + v.rules.honorStart + ' ' + v.rules.honorStep + '/kill, +' + v.rules.extraSpawns + ' enemies). Rebuild to pack it into the ROM.', { before, after: v.rules, problems: [] });
    });

    /* ---------------- ds/side2d style (16-bit platformer feel + block-theme platformer themes) ---------------- */
    const S2D = () => isNode ? require('./nrside2d.js') : root.NRSide2D;
    def('side2d_style', 'List the ds/side2d themes (block-theme editor style: grass / cave / castle / ghost) and movement feels (16-bit platformer style), and the style a platformer project uses now.', { dir: 'project folder' }, '{ok, themes[], feels[], current{}}', 'read', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const p = projectJson(ws); if (!p) return no('There is no project.json in ' + ws.root + '.');
        const cur = p.style || {}, feel = (p.meta && p.meta.physics && p.meta.physics.preset) || cur.feel || null;
        const KIT = isNode ? require('./nrkit.js') : root.NRKit;
        return ok('Themes: ' + S2D().THEME_IDS().join(', ') + '. Feels: ' + S2D().FEEL_IDS().join(', ') + '. This project: ' + (cur.theme || 'no theme') + ' / ' + (feel || 'default') + (p.meta && p.meta.lives != null ? ', ' + p.meta.lives + ' lives' : ''),
            { themes: S2D().describe(), feels: S2D().FEEL_IDS().map(k => ({ id: k, name: KIT.PHYSICS[k].name, source: KIT.PHYSICS[k].source })), current: { theme: cur.theme || null, feel, lives: p.meta ? p.meta.lives : null, backdrop: p.meta ? p.meta.backdrop || null : null } });
    });
    def('side2d_set_style', 'Set the look and feel of a ds/side2d platformer from a theme and/or movement feel (project.json -> meta). Invalid ids are refused and the file is left alone; a backup is taken first; rebuild to pack it.', { dir: 'project folder', theme: 'grass | cave | castle | ghost', feel: 'classic | floaty | skate | snappy', lives: '1-9' }, '{ok, before{}, after{}, problems[]}', 'workspace', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const p = projectJson(ws); if (!p) return no('There is no project.json in ' + ws.root + '.');
        const r = S2D().apply(p, { theme: a.theme, feel: a.feel, lives: a.lives });
        if (!r.ok) return no('Refused: ' + r.problems.join('; ') + '. Nothing changed.');
        ws.backup('before-style');
        ws.write('project.json', r.project);
        ws.log({ kind: 'style', style: r.project.style, lives: r.meta.lives });
        return ok('Style set: ' + (r.meta.theme || 'theme unchanged') + ' / ' + (r.meta.feel || 'feel unchanged') + ', ' + (r.meta.lives == null ? 'lives unchanged' : r.meta.lives + ' lives') + (r.meta.backdrop ? ', backdrop rgb(' + r.meta.backdrop.join(', ') + ')' : '') + '. Rebuild to pack it.',
            { before: { theme: (p.style || {}).theme || null, feel: (p.meta && p.meta.physics && p.meta.physics.preset) || null, lives: p.meta ? p.meta.lives : null }, after: r.meta, problems: r.warnings || [] });
    });

    /* ---------------- ds/arcade: the four-stage campaign campaign ---------------- */
    def('arcade_campaign', 'Show the four-stage campaign ds/arcade campaign: the four stages, each one\'s look and boss, the coloured carrier enemy that drops its exclusive power-up, and the difficulty ladder.', {}, '{ok, stages[], ladder[], powerups{}, common[]}', 'read', () => {
        const G = isNode ? require('./nrgradius.js') : root.NRArcade;
        const st = G.gradiusData(), lad = G.gradiusLadder();
        return ok('4 stages: ' + st.map(s => s.stage + ') ' + s.name + ' (' + s.theme + ') - ' + s.exclusive + ' only from the ' + s.carrier + ' [' + s.carrier_tint + ']').join('; ') + '. DS: packed as CMP4 (kit NR.shmupCampaign); engine/arcade/source/main.c reads it and pwr.c handles the drops.',
            { stages: st, ladder: lad, powerups: G.GRADIUS_POWERUPS, common: G.GRADIUS_COMMON,
              ds: { section: 'CMP4', packer: 'NR.shmupCampaign', engine: 'engine/arcade/source/main.c', rules: 'engine/arcade/source/pwr.c', status: 'source-only, not compiled here (no BlocksDS toolchain)', tests: ['ds/tests/test_arcade_c.c', 'ds/tests/test_campaign_ds.js'] } });
    });

    /* ---------------- engine library ---------------- */
    def('engine_list', 'List the game engines in the library with platform, build system and capabilities.', {}, '{ok, engines[]}', 'read', () => { const l = ENG().list(); return ok(l.length + ' engines: ' + l.map(m => m.engine_id).join(', '), l); });
    /* engine_build: rebuild any shipped engine from its source with the toolchain that engine documents. DS: BlocksDS; N64: libdragon;
       SNES: PVSnesLib. Nothing is downloaded or installed: when a toolchain is missing the tool says which and where it must be. */
    def('engine_build', 'Rebuild a shipped engine from its C/assembly source: DS with BlocksDS, Nintendo 64 with libdragon, SNES with PVSnesLib (it runs the engine\'s own Makefile). Give the engine id from engine_list (or a forked project folder via dir). Reports the compiler log, the ROM it made and its size. When the toolchain is not installed it says which one and the environment variable that points to it.', { engine: 'engine id from engine_list, e.g. ds/skate3d, n64/wrestling64, snes/kart', dir: 'optional: a forked folder containing the Makefile', target: 'optional make target (default all)', timeoutMs: 'limit (default 600000)', jobs: 'parallel jobs' }, '{ok, rom, size, log, toolchain, errors[]}', 'command', a => {
        const fs = node('fs'), path = node('path'), cp = node('child_process'), E = require('./nrengines.js'), R = path.resolve(__dirname, '..', '..');
        let dir = a.dir ? path.resolve(String(a.dir)) : null, m = null;
        if (!dir) { m = E.get(String(a.engine || '')); if (!m) return no('Give engine (an id from engine_list) or dir (a folder with a Makefile).'); dir = path.join(R, m.source_dir); }
        const cmakeDir = [dir, path.join(dir, 'psx')].find(d => fs.existsSync(path.join(d, 'CMakeLists.txt')) && /psn00bsdk/i.test(fs.readFileSync(path.join(d, 'CMakeLists.txt'), 'utf8')));
        if (cmakeDir && !fs.existsSync(path.join(dir, 'Makefile')) && !fs.existsSync(path.join(dir, 'n64', 'Makefile'))) {   /* PlayStation: CMake + Ninja + PSn00bSDK */
            const sdk = [process.env.PSN00BSDK_HOME, '/home/claude/tc/psx/PSn00bSDK/build/tree', '/opt/psn00bsdk'].filter(Boolean).find(g => fs.existsSync(path.join(g, 'lib', 'libpsn00b', 'cmake', 'sdk.cmake')));
            if (!sdk) return no('This engine builds with PSn00bSDK (PlayStation). Install it and set PSN00BSDK_HOME to its install tree (the folder holding lib/libpsn00b/cmake/sdk.cmake). Not found on this computer.');
            const bdir = path.join(cmakeDir, 'build'), pe = Object.assign({}, process.env, { PSN00BSDK_LIBS: path.join(sdk, 'lib', 'libpsn00b') }), t1 = Date.now();
            const tgt = ['mipsel-none-elf', 'mipsel-linux-gnu'].find(x => cp.spawnSync('which', [x + '-gcc']).status === 0);
            if (!tgt) return no('No MIPS cross compiler (mipsel-none-elf-gcc or mipsel-linux-gnu-gcc) is installed for PSn00bSDK.');
            const c1 = cp.spawnSync('cmake', ['-G', 'Ninja', '-S', cmakeDir, '-B', bdir, '-DCMAKE_TOOLCHAIN_FILE=' + path.join(sdk, 'lib', 'libpsn00b', 'cmake', 'sdk.cmake'), '-DPSN00BSDK_TC=/', '-DPSN00BSDK_TARGET=' + tgt], { env: pe, encoding: 'utf8', timeout: 300000, maxBuffer: 16 << 20 });
            if (c1.status !== 0) return no('CMake configure failed: ' + String((c1.stdout || '') + (c1.stderr || '')).trim().split('\n').slice(-3).join(' | '));
            const c2 = cp.spawnSync('ninja', ['-C', bdir], { env: pe, encoding: 'utf8', timeout: +a.timeoutMs || 600000, maxBuffer: 32 << 20 }), lg = String((c2.stdout || '') + (c2.stderr || ''));
            const exes = fs.readdirSync(bdir).filter(f => /\.exe$/i.test(f)).map(f => ({ file: path.join(bdir, f), size: fs.statSync(path.join(bdir, f)).size, m: fs.statSync(path.join(bdir, f)).mtimeMs })).filter(x => x.m >= t1 - 2000);
            const good = c2.status === 0 && exes.length > 0;
            return { ok: good, msg: good ? 'Built ' + path.relative(R, exes[0].file) + ' (' + exes[0].size + ' bytes) with PSn00bSDK (' + tgt + ').' : 'The PlayStation build failed: ' + (lg.split('\n').filter(l => /error|FAILED/i.test(l)).slice(0, 2).join(' | ') || lg.trim().split('\n').pop()), data: { rom: exes[0] && exes[0].file, size: exes[0] && exes[0].size, toolchain: ['PSn00bSDK ' + sdk, tgt], errors: lg.split('\n').filter(l => /error|FAILED/i.test(l)).slice(0, 12), log: lg.slice(-6000) } };
        }
        const cand = [dir, path.join(dir, 'n64'), path.join(dir, 'ds')].find(d => fs.existsSync(path.join(d, 'Makefile')));
        if (!cand) return no('No Makefile in ' + dir + (m && m.platform.includes('psx') ? '. PlayStation engines need a CMakeLists.txt that uses PSn00bSDK.' : '') + '.');
        const mk = fs.readFileSync(path.join(cand, 'Makefile'), 'utf8'), env = Object.assign({}, process.env), tc = [];
        const find = (envVar, guesses, probe) => { const hit = [process.env[envVar]].concat(guesses).filter(Boolean).find(g => fs.existsSync(path.join(g, probe))); if (hit) { env[envVar] = hit; tc.push(envVar + '=' + hit); } return hit; };
        if (/N64_INST/.test(mk)) { if (!find('N64_INST', ['/opt/libdragon', path.join(process.env.HOME || '', 'libdragon')], 'include/n64.mk')) return no('This engine builds with libdragon (Nintendo 64). Install it and set N64_INST to its folder (the one holding include/n64.mk). Not found on this computer.'); }
        else if (/PVSNESLIB_HOME/.test(mk)) { if (!find('PVSNESLIB_HOME', [path.join(R, '..', 'tc', 'snes', 'pvsneslib'), '/home/claude/tc/snes/pvsneslib', '/opt/pvsneslib'], 'devkitsnes/snes_rules')) return no('This engine builds with PVSnesLib (Super Nintendo). Install it and set PVSNESLIB_HOME to its folder (the one holding devkitsnes/snes_rules). Not found on this computer.'); }
        else if (/BLOCKSDS|rom_arm9/.test(mk) || (m && m.build_system === 'BlocksDS')) { if (!find('BLOCKSDS', ['/opt/blocksds/core'], 'sys')) return no('This engine builds with BlocksDS (Nintendo DS). Install it and set BLOCKSDS to its core folder (usually /opt/blocksds/core). Not found on this computer.'); }
        const a7 = mk.match(/^\s*ARM7ELF\s*:?=\s*(\S+)/m);   /* DS engines link a prebuilt ARM7 core: build it first when it is not there yet */
        if (a7) { const elf = path.resolve(cand, a7[1]); if (!fs.existsSync(elf)) { const r7 = cp.spawnSync('make', [], { cwd: path.dirname(elf), env, encoding: 'utf8', timeout: 300000, maxBuffer: 8 << 20 }); if (r7.status !== 0 || !fs.existsSync(elf)) return no('The ARM7 core ' + a7[1] + ' did not build: ' + (r7.error ? r7.error.message : String((r7.stdout || '') + (r7.stderr || '')).trim()).split('\n').slice(-3).join(' | ')); tc.push('arm7 core built'); } }
        const t0 = Date.now(), r = cp.spawnSync('make', [String(a.target || 'all'), '-j' + (+a.jobs || 4)].concat(String(a.force) === 'yes' ? ['-B'] : []), { cwd: cand, env, encoding: 'utf8', timeout: +a.timeoutMs || 600000, maxBuffer: 32 << 20 });
        const log = String((r.stdout || '') + (r.stderr || '')), errors = log.split('\n').filter(l => /error[: ]|ERROR:|Couldn't|undefined reference|No rule to make|No such file/i.test(l)).slice(0, 12);
        const roms = []; const rec = (d, depth) => { let l = []; try { l = fs.readdirSync(d, { withFileTypes: true }); } catch (e) { return; } for (const e of l) { const f = path.join(d, e.name); if (e.isDirectory()) { if (depth < 2 && !/^(\.git|node_modules)$/.test(e.name)) rec(f, depth + 1); } else if (/\.(nds|sfc|gb|gbc|gba|z64|exe)$/i.test(e.name)) { const st = fs.statSync(f); if (st.mtimeMs >= t0 - 2000) roms.push({ file: f, size: st.size }); } } };
        rec(cand, 0); roms.sort((x, y) => y.size - x.size);
        const ok2 = r.status === 0 && roms.length > 0 && !errors.some(e => /ERROR:|Couldn't|fatal error/.test(e));
        return { ok: ok2, msg: ok2 ? 'Built ' + path.relative(R, roms[0].file) + ' (' + roms[0].size + ' bytes) with ' + tc.join(' ') + '.' : r.status === 0 ? 'make finished but wrote no new ROM; check the target.' : 'The build failed (exit ' + r.status + '): ' + (errors[0] || log.trim().split('\n').pop() || 'no output'), data: { rom: roms[0] && roms[0].file, size: roms[0] && roms[0].size, toolchain: tc, errors, log: log.slice(-6000) } };
    });
    /* engine_patch / engine_ship / save_version / play_recipes: the end-to-end fix loop Claude and Freebuff use, as tools.
       Edits stay inside ds/engine/<id>/ and every edit keeps a .bak of the first original. */
    def('engine_patch', 'Replace exact text in one source file inside ds/engine/<engine>/ (C, headers, Makefile, data). old must occur exactly once. The first original is saved as <file>.nrbak. Then use engine_ship to rebuild and place the ROM.', { engine: 'engine folder name, e.g. skate64', file: 'path inside that engine folder, e.g. source/skate64.c', old: 'exact text to replace (must be unique)', new: 'replacement text' }, '{ok, file, backup}', 'command', a => {
        const fs = node('fs'), path = node('path'), E = path.resolve(__dirname, '..', 'engine'), dir = path.resolve(E, String(a.engine || ''));
        if (!a.engine || path.dirname(dir) !== E || !fs.existsSync(dir)) return no('Give engine as a folder name inside ds/engine (see engine_list).');
        const f = path.resolve(dir, String(a.file || ''));
        if (!f.startsWith(dir + path.sep) || /\.(nds|z64|gba|sfc|bin|elf)$/i.test(f)) return no('The file must be a source file inside ds/engine/' + a.engine + '.');
        if (!fs.existsSync(f)) return no('No such file: ' + a.file);
        const txt = fs.readFileSync(f, 'utf8'), old = String(a.old == null ? '' : a.old);
        if (!old) return no('old is empty.');
        const n = txt.split(old).length - 1;
        if (n !== 1) return no(n ? 'old appears ' + n + ' times; add surrounding text so it is unique.' : 'old text not found. Read the file first and copy the exact text.');
        if (!fs.existsSync(f + '.nrbak')) fs.writeFileSync(f + '.nrbak', txt);
        fs.writeFileSync(f, txt.replace(old, () => String(a.new == null ? '' : a.new)));
        return ok('Patched ' + path.relative(E, f) + ' (original kept as .nrbak). Rebuild with engine_ship.', { file: path.relative(E, f), backup: path.relative(E, f) + '.nrbak' });
    });
    def('engine_ship', 'Rebuild an engine (engine_build) and put the new ROM where the studio exporter reads its template: if the engine folder holds a ROM of the same name one level up (skate64: n64/nr_skate64_n64.z64 and nr_skate64_n64.z64), that copy is replaced. Then runs rom_freshness for the engine.', { engine: 'engine id from engine_list, or an engine folder name such as skate64 or store64', timeoutMs: 'build limit' }, '{ok, built, copied[], freshness}', 'command', a => {
        const fs = node('fs'), path = node('path'), folder = path.join(__dirname, '..', 'engine', String(a.engine || '').replace(/^.*\//, ''));
        const b = TOOLS.find(t => t.id === 'engine_build').fn(ENG().get(String(a.engine || '')) || !a.engine || !fs.existsSync(folder) ? { engine: a.engine, timeoutMs: a.timeoutMs, force: 'yes' } : { dir: folder, timeoutMs: a.timeoutMs, force: 'yes' });
        if (!b.ok) return b;
        const R = path.resolve(__dirname, '..', '..'), m = (b.msg.match(/Built (\S+)/) || [])[1];
        if (!m) return b;
        const built = path.join(R, m), up = path.join(path.dirname(path.dirname(built)), path.basename(built)), copied = [];
        if (path.basename(path.dirname(built)) !== 'engine' && fs.existsSync(up) && up !== built) { fs.copyFileSync(built, up); copied.push(path.relative(R, up)); }
        const fr = TOOLS.find(t => t.id === 'rom_freshness').fn({ engine: path.basename(String(a.engine || '').replace(/^.*\//, '')) });
        return ok(b.msg + (copied.length ? ' Copied to template ' + copied.join(', ') + '.' : '') + ' ' + fr.msg, { built: m, copied, freshness: fr.data });
    });
    def('save_version', 'Save a local git commit of the work so far (git add -A in the kit folder, then commit with your message). Pushing to the shared GitHub repo is not done here: tell the owner it is saved locally.', { message: 'commit message, one clear line' }, '{ok, commit}', 'command', a => {
        const cp = node('child_process'), path = node('path'), cwd = path.resolve(__dirname, '..'), msg = String(a.message || '').trim();
        if (!msg) return no('Give a commit message.');
        const r = x => cp.spawnSync('git', x, { cwd, encoding: 'utf8', timeout: 120000 });
        if (r(['rev-parse', '--git-dir']).status !== 0) return no('This folder is not a git repository, so there is nothing to save a version into.');
        r(['add', '-A', '--sparse', '.']);
        const c = r(['commit', '-m', msg]);
        if (c.status !== 0) return no(/nothing to commit/i.test(c.stdout + c.stderr) ? 'Nothing has changed since the last saved version.' : 'Commit failed: ' + String(c.stderr || c.stdout).trim().split('\n')[0]);
        const h = r(['rev-parse', '--short', 'HEAD']).stdout.trim();
        return ok('Saved version ' + h + ' locally. It has not been pushed to GitHub.', { commit: h });
    });
    def('play_recipes', 'Button scripts that reach real screens in each game (title, menu, race, mission), for emulator_run. Give a game id to get one; none lists all.', { game: 'optional recipe id, e.g. get_away_drivers' }, '{ok, recipes}', 'read', a => {
        const fs = node('fs'), path = node('path'); let J; try { J = JSON.parse(fs.readFileSync(path.join(__dirname, 'playrecipes.json'), 'utf8')); } catch (e) { return no('Recipe file missing.'); }
        if (a.game) { const r = J.recipes[String(a.game)]; return r ? ok(a.game + ': ' + r.keys + ' for ' + r.frames + ' frames reaches ' + r.reaches + '.', r) : no('No recipe "' + a.game + '". Known: ' + Object.keys(J.recipes).join(', ')); }
        return ok(Object.keys(J.recipes).length + ' recipes: ' + Object.keys(J.recipes).join(', '), J.recipes);
    });
    /* plan_search: the per-game polish plans (docs/plans/*.md) as retrievable facts, chunked by heading. */
    def('plan_search', 'Search the per-game plans and the owner\'s exact wishes (docs/plans/*.md and docs/PLAN_IMPROVEMENTS*.md), chunked by heading. Give words (a game, a defect, a feature) to get the matching sections; with no words it lists the plans. Use it before working on a game so you start from what the owner asked and what is known broken.', { query: 'words, e.g. "get away drivers respawn" or "roster"', plan: 'optional plan file prefix, e.g. 03 or 07_BMAC', limit: 'max sections (default 4)' }, '{ok, hits[{plan, heading, text}]}', 'read', a => {
        const fs = node('fs'), path = node('path'), D = path.join(__dirname, '..', 'docs'), PD = path.join(D, 'plans');
        let files = []; try { files = fs.readdirSync(PD).filter(f => /\.md$/.test(f)).map(f => path.join(PD, f)); } catch (e) { return no('docs/plans is missing.'); }
        try { files = files.concat(fs.readdirSync(D).filter(f => /^PLAN_IMPROVEMENTS.*\.md$/.test(f)).map(f => path.join(D, f))); } catch (e) { /* none */ }
        if (a.plan) files = files.filter(f => path.basename(f).toLowerCase().startsWith(String(a.plan).toLowerCase()));
        const q = String(a.query || '').toLowerCase().split(/\W+/).filter(w => w.length > 2);
        if (!q.length) return ok(files.length + ' plans: ' + files.map(f => path.basename(f)).join(', '), { plans: files.map(f => path.basename(f)) });
        const hits = [];
        for (const f of files) {
            const parts = fs.readFileSync(f, 'utf8').split(/^(?=#{1,3} )/m);
            for (const t of parts) {
                const head = (t.match(/^#{1,3} (.*)/) || [, ''])[1], low = (path.basename(f) + ' ' + t).toLowerCase();
                let sc = 0; for (const w of q) { if (low.includes(w)) sc += Math.min(4, low.split(w).length - 1) + (head.toLowerCase().includes(w) ? 2 : 0); }
                if (sc) hits.push({ sc: sc / q.length, plan: path.basename(f), heading: head, text: t.trim().slice(0, 3500) });
            }
        }
        hits.sort((x, y) => y.sc - x.sc);
        const out = hits.slice(0, Math.max(1, Math.min(8, +a.limit || 4))).map(h => ({ plan: h.plan, heading: h.heading, text: h.text }));
        return out.length ? ok(out.length + ' section(s): ' + out.map(h => h.plan + ' > ' + h.heading).join('; '), out) : no('No plan section mentions "' + a.query + '". Try other words or call with no query to list the plans.');
    });
    /* joy_tasks: a task list that survives between turns, so work longer than the 8-step tool loop can be resumed. */
    def('joy_tasks', 'Joy\'s persistent task list for big jobs (more than 8 steps). action add (text), start/done/skip (id), list, clear_done, clear. Saved on this computer (Notareal_Data/joy_tasks.json), so the next turn or the next day can resume. Read it first when asked to continue.', { action: 'add, start, done, skip, list, clear_done or clear', text: 'task text for add (several can be separated by | )', id: 'task number for start/done/skip', note: 'optional note stored with the task (what was checked, what is left)' }, '{ok, tasks[{id, text, status, note}], next}', 'workspace', a => {
        const fs = node('fs'), path = node('path'), os = node('os'), dir = process.env.NR_DATA || path.join(os.homedir(), 'Notareal_Data'), f = path.join(dir, 'joy_tasks.json');
        let T = { next: 1, tasks: [] }; try { T = JSON.parse(fs.readFileSync(f, 'utf8')); } catch (e) { /* new list */ }
        const act = String(a.action || 'list'), save = () => { fs.mkdirSync(dir, { recursive: true }); fs.writeFileSync(f, JSON.stringify(T, null, 1)); };
        const view = () => { const open = T.tasks.filter(x => x.status === 'todo' || x.status === 'doing'); return { tasks: T.tasks, next: (open.find(x => x.status === 'doing') || open[0] || null) }; };
        if (act === 'add') { const items = String(a.text || '').split('|').map(x => x.trim()).filter(Boolean); if (!items.length) return no('Give text for the task.'); for (const x of items) T.tasks.push({ id: T.next++, text: x.slice(0, 300), status: 'todo', note: '' }); save(); return ok('Added ' + items.length + ' task(s); ' + T.tasks.filter(x => x.status !== 'done' && x.status !== 'skipped').length + ' open.', view()); }
        if (['start', 'done', 'skip'].includes(act)) { const t = T.tasks.find(x => x.id === +a.id); if (!t) return no('No task ' + a.id + '. Call list.'); t.status = act === 'start' ? 'doing' : act === 'done' ? 'done' : 'skipped'; if (a.note) t.note = String(a.note).slice(0, 400); save(); return ok('Task ' + t.id + ' is ' + t.status + '.', view()); }
        if (act === 'clear_done') { T.tasks = T.tasks.filter(x => x.status !== 'done' && x.status !== 'skipped'); save(); return ok('Cleared finished tasks.', view()); }
        if (act === 'clear') { T = { next: 1, tasks: [] }; save(); return ok('Task list cleared.', view()); }
        if (act !== 'list') return no('action must be add, start, done, skip, list, clear_done or clear.');
        const v = view(); return ok(T.tasks.length ? T.tasks.filter(x => x.status === 'done').length + ' of ' + T.tasks.length + ' done' + (v.next ? '; next: ' + v.next.id + ' ' + v.next.text : '; nothing left') : 'The task list is empty.', v);
    });
    /* asset_generate: the Python generators Claude used to make art, music and faces, as one tool. Nothing here is hand-drawn:
       each script paints or synthesises from code and writes the header/WAVs the engine build reads. */
    const GENS = {
        store_art: { script: 'engine/store64/tools/gen_store_art.py', about: 'every texture and sprite of Convenience Store 64 (ground, facades, houses, props, people, cars, sky) into engine/store64/source/store_art.h; about a minute', args: 0 },
        store_music: { script: 'engine/store64/tools/gen_store_music.py', about: 'Convenience Store 64 songs and instrument WAVs (numpy synthesis)', args: 0 },
        cruise_music: { script: 'engine/cruise64/tools/gen_cruise_music.py', about: 'Get Away Drivers songs, car sounds and instrument WAVs into engine/cruise64/assets and source/cruise_songs.h', args: 0 },
        skate_faces: { script: 'tools/gen_skate_faces.py', about: 'skate engine 128x128 3D face wraps from the five face wrap PNGs (natural hairlines; Junior bald + black glasses, Paulie dark top with silver wings, Tony/Chris/Vito brown hair) plus 92x92 dialogue portraits cropped from the owner\'s cut scene photos in the repo root: args = optional folder holding the five wrap PNGs (default engine/skate3d/refs/faces)', args: 1 },
        title_logo: { script: 'tools/gen_title_logo.py', about: 'crop and key a title logo PNG into an RGB15 header: args = logo.png then out.h', args: 2 }
    };
    def('asset_generate', 'Run one of the studio\'s own art / music / face generators (Python, offline) to remake game assets from code. No id lists them. Rebuild the engine with engine_ship afterwards. Some write into the engine folder: this changes tracked files, so follow with save_version.', { id: 'generator id (store_art, store_music, cruise_music, skate_faces, title_logo)', args: 'extra arguments, separated by | (see the generator\'s about line)', timeoutMs: 'limit (default 600000)' }, '{ok, id, log}', 'command', a => {
        const fs = node('fs'), path = node('path'), cp = node('child_process'), R = path.resolve(__dirname, '..');
        if (!a.id) return ok(Object.keys(GENS).length + ' generators: ' + Object.keys(GENS).map(k => k + ' (' + GENS[k].about + ')').join('; '), { generators: GENS });
        const g = GENS[String(a.id)]; if (!g) return no('No generator "' + a.id + '". Known: ' + Object.keys(GENS).join(', '));
        const args = String(a.args || '').split('|').map(x => x.trim()).filter(Boolean);
        if (args.length < g.args) return no(a.id + ' needs ' + g.args + ' argument(s): ' + g.about);
        const script = path.join(R, g.script); if (!fs.existsSync(script)) return no('The generator script is missing: ' + g.script);
        const py = ['python3', 'python'].find(x => cp.spawnSync(x, ['-c', 'import numpy, PIL'], { encoding: 'utf8' }).status === 0);
        if (!py) return no('Python with numpy and Pillow is needed (pip install numpy pillow).');
        const r = cp.spawnSync(py, [script].concat(args.slice(0, Math.max(g.args, 0))), { cwd: path.dirname(script), encoding: 'utf8', timeout: +a.timeoutMs || 600000, maxBuffer: 32 << 20 });
        const log = String((r.stdout || '') + (r.stderr || '')).trim().split('\n').slice(-12).join('\n');
        return { ok: r.status === 0, msg: r.status === 0 ? a.id + ' finished. ' + (log.split('\n').pop() || '') : a.id + ' failed (exit ' + r.status + '): ' + (log.split('\n').pop() || ''), data: { id: a.id, log } };
    });
    /* emu_state: read game variables out of console RAM after a scripted run, by symbol name, so Joy checks the mode, position or
       score instead of guessing from pixels. N64 only (the libretro harness dumps RDRAM; symbols come from the engine's ELF). */
    def('emu_state', 'Play a Nintendo 64 ROM with scripted keys, then read game variables from RAM by symbol name (e.g. the engine\'s state struct S) so you can check game mode, stage, speed or position without reading pixels. Needs the ROM\'s build ELF (build/<name>.elf from engine_build) and libdragon\'s nm. Fields are 32-bit: int, uint or float, in struct order. DS ROMs are not supported yet: use emulator_run and screen_read.', { rom: 'path to the .z64', symbol: 'variable name in the ELF, e.g. S', fields: 'struct fields in order as name:type, e.g. mode:int,sel:int,car:int,color:int,stage:int', frames: 'frames to run (default 600)', keys: 'scripted holds, e.g. "100-130:START"', elf: 'optional path to the ELF if it is not next to the ROM in build/' }, '{ok, symbol, address, values{}}', 'command', a => {
        const fs = node('fs'), path = node('path'), cp = node('child_process'), R = path.resolve(__dirname, '..');
        const rom = path.resolve(String(a.rom || '')); if (!a.rom || !fs.existsSync(rom)) return no('Give rom: the path of a .z64 file.');
        if (!/\.z64$/i.test(rom)) return no('emu_state reads Nintendo 64 RAM only; for other consoles use emulator_run and screen_read.');
        const fields = String(a.fields || '').split(',').map(x => x.trim()).filter(Boolean).map(x => { const [n, t] = x.split(':'); return { n: n.trim(), t: (t || 'int').trim() }; });
        if (!a.symbol || !fields.length) return no('Give symbol and fields (name:type, types int, uint or float).');
        if (fields.some(f => !/^[A-Za-z_]\w*$/.test(f.n) || !['int', 'uint', 'float'].includes(f.t))) return no('Fields must be name:int, name:uint or name:float.');
        const base = path.basename(rom).replace(/\.z64$/i, ''), dir = path.dirname(rom);
        const elf = a.elf ? path.resolve(String(a.elf)) : [path.join(dir, 'build', base + '.elf'), path.join(dir, 'n64', 'build', base + '.elf'), path.join(dir, '..', 'build', base + '.elf')].find(f => fs.existsSync(f));
        if (!elf || !fs.existsSync(elf)) return no('No build ELF found for ' + base + '. Build the engine with engine_build first (it leaves build/' + base + '.elf), or give elf.');
        const nm = [process.env.N64_INST && path.join(process.env.N64_INST, 'bin', 'mips64-elf-nm'), '/opt/libdragon/bin/mips64-elf-nm'].filter(Boolean).find(f => fs.existsSync(f));
        if (!nm) return no('libdragon\'s mips64-elf-nm was not found (set N64_INST).');
        const sy = cp.spawnSync(nm, [elf], { encoding: 'utf8', maxBuffer: 32 << 20 }), line = String(sy.stdout || '').split('\n').map(l => l.trim().split(/\s+/)).find(p => p.length === 3 && p[2] === String(a.symbol));
        if (!line) return no('Symbol "' + a.symbol + '" is not in ' + path.basename(elf) + ' (static variables can be optimised away).');
        const addr = parseInt(line[0], 16), off = (addr - 0x80000000) >>> 0, tmp = path.join(require('os').tmpdir(), 'nr_ram_' + process.pid + '.bin');
        const py = ['python3', 'python'].find(x => cp.spawnSync(x, ['-V']).status === 0), run = path.join(R, 'tools', 'emurun.py');
        const r = cp.spawnSync(py, [run, rom, path.join(require('os').tmpdir(), 'nr_state_' + process.pid), String(+a.frames || 600), '--keys', String(a.keys || ''), '--ram', tmp], { encoding: 'utf8', timeout: 900000, maxBuffer: 16 << 20 });
        if (r.status !== 0 || !fs.existsSync(tmp)) return no('The emulator run failed: ' + String(r.stderr || r.stdout).trim().split('\n').pop());
        const ram = fs.readFileSync(tmp); fs.rmSync(tmp, { force: true });
        for (const f of fs.readdirSync(require('os').tmpdir()).filter(x => x.startsWith('nr_state_' + process.pid))) fs.rmSync(path.join(require('os').tmpdir(), f), { force: true });
        if (off + fields.length * 4 > ram.length) return no('That address is outside RDRAM.');
        const values = {}; fields.forEach((f, i) => { const o = off + i * 4; values[f.n] = f.t === 'float' ? +ram.readFloatLE(o).toFixed(4) : f.t === 'uint' ? ram.readUInt32LE(o) : ram.readInt32LE(o); });
        return ok(a.symbol + ' at 0x' + addr.toString(16) + ' after ' + (+a.frames || 600) + ' frames: ' + fields.map(f => f.n + '=' + values[f.n]).join(', ') + '.', { symbol: a.symbol, address: addr, values });
    });
    def('engine_manifest', 'Show one engine manifest (capabilities, sources, ROM, licence, tests).', { id: 'engine id, e.g. ds/arcade' }, '{ok, manifest}', 'read', a => { const m = ENG().get(a.id); return m ? ok(m.engine_id + ': ' + m.name, m) : no('No engine "' + a.id + '". Known: ' + ENG().list().map(x => x.engine_id).join(', ')); });
    def('engine_search', 'Find engines by capability, platform or name.', { query: 'words, e.g. "3d", "music", "nds"' }, '{ok, engines[]}', 'read', a => { const l = ENG().search(a.query); return ok(l.length + ' engine(s) match "' + a.query + '"', l.map(m => ({ id: m.engine_id, name: m.name, caps: m.capabilities }))); });
    def('engine_fork', 'Copy an engine\'s sources into a new project folder (build output and ROMs are skipped) and write ENGINE.json.', { id: 'engine id', dest: 'empty destination folder' }, '{ok, dir, files}', 'workspace', a => { const r = ENG().fork(a.id, a.dest); return { ok: r.ok, msg: r.msg, data: r }; });
    def('engine_doc', 'Markdown documentation for one engine.', { id: 'engine id' }, '{ok, text}', 'read', a => { const t = ENG().doc(a.id); return t ? ok(t, { text: t }) : no('No engine "' + a.id + '".'); });

    /* ---------------- workspace management / logs / recovery ---------------- */
    def('workspace_backup', 'Copy the project sources into a timestamped backup inside .devkit/backups.', { dir: 'project folder', label: 'what it is for' }, '{ok, path, files}', 'workspace', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); const r = ws.backup(a.label || 'manual');
        return ok('Backed up to ' + r.path, { path: r.path });
    });
    def('workspace_restore', 'Restore a backup made by workspace_backup. Destructive: needs approval.', { dir: 'project folder', path: 'backup folder' }, '{ok, msg}', 'destructive', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); const r = ws.restore(a.path); return { ok: r.ok, msg: r.msg, data: r };
    });
    def('dev_journal', 'Read the project development log (what the AI and the tools did, newest last).', { dir: 'project folder', n: 'how many entries (default 20)' }, '{ok, entries[]}', 'read', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.'); const l = ws.logs(Math.max(1, Math.min(200, +a.n || 20)));
        return ok(l.length + ' journal entries', l);
    });
    def('dev_doctor', 'Check this computer for everything the AI needs: devkitARM, ndstool, make, python emulator bindings, engine toolchains. Says exactly what is missing.', {}, '{ok, platform, emulator, engines[]}', 'read', () => {
        const cap = P().capabilities(), det = P().detect(), emus = EMU().adapters(), eng = ENG().verify(), V = VFY();
        return ok('build ' + (cap.build ? 'ready' : 'BLOCKED') + ', emulator ' + (emus.some(e => e.available) ? 'ready' : 'none installed (the desktop program has a built-in player: emu_play, emu_test)') + ', ROM check built in (' + (V ? V.PLATFORMS.join(', ') : 'unavailable') + '), engines ' + eng.engines, { capabilities: cap, detect: det, emulators: emus, engines: eng, verify: { builtin: !!V, platforms: V ? V.PLATFORMS : [], note: 'rom_verify checks a build from its own bytes; no emulator is needed for that part.' }, install: { ds: P().ds.installSteps(), emulator: EMU().installSteps() } });
    });

    D.TOOLS = TOOLS;
    D.list = () => TOOLS.map(t => ({ id: t.id, about: t.about, args: t.args, output: t.output, permission: t.permission }));
    /* In the desktop editor the tools run in the program's Node process through /api/dev. The editor sets this
       bridge once it has a server to talk to; without it (a web page or no desktop) each tool says so instead of
       pretending it ran. */
    D.bridge = null;
    D.setBridge = fn => { D.bridge = typeof fn === 'function' ? fn : null; return !!D.bridge; };
    D.run = (id, args, ctx) => { const t = TOOLS.find(x => x.id === id); if (!t) return no('There is no developer tool called ' + id + '.');
        if (!isNode && !D.bridge) return no('This tool needs the Notareal Studio desktop program (a browser tab has no file system).');
        if (!isNode && D.bridge) { try { return Promise.resolve(D.bridge(id, args || {})).then(r => r && typeof r === 'object' ? r : no('The desktop program sent an unreadable answer for ' + id + '.'), e => no('The desktop program could not run ' + id + ': ' + (e && e.message || e))); } catch (e) { return no('The desktop program could not run ' + id + ': ' + e.message); } }
        try { return t.fn(args || {}, ctx || {}); } catch (e) { return no(e.message.indexOf('needs node') >= 0 || e.message.indexOf('desktop') >= 0 ? 'This tool needs the desktop program or the command line (' + id + ').' : id + ' failed: ' + e.message); } };
    D.register = (tools, into) => {
        const reg = into || (isNode ? require('./nrtools.js') : root.NRTools); const added = [], skipped = [];
        for (const t of TOOLS) { const r = reg.register({ id: t.id, about: t.about, args: t.args, output: t.output, permission: t.permission, group: 'developer', fn: (a, c) => D.run(t.id, a, c) }); (r.ok ? added : skipped).push(t.id); }
        return { ok: true, added, skipped, total: reg.list().length };
    };
    /* the plan's test-report layout for the stage list gameplay_test builds */
    D.report = stages => ['Stage            Result  Detail', '---------------- ------- ---------------------------------------------']
        .concat(stages.map(s => (s.stage + '                ').slice(0, 16) + ' ' + (s.ok ? 'PASS  ' : 'FAIL  ') + ' ' + String(s.msg || '')).join('\n')).join('\n');
    if (isNode) module.exports = D; else { root.NRDevTools = D; if (root.NRTools) D.register(); }
})(typeof window !== 'undefined' ? window : globalThis);
