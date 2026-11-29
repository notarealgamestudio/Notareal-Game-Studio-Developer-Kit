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
    def('build_project', 'Build the project with its platform toolchain (Nintendo DS: make with devkitARM + libnds), then validate the ROM it produced. Returns the compiler log and the errors.', { dir: 'project folder', timeoutMs: 'limit (default 240000)', jobs: 'parallel jobs' }, '{ok, code, rom, romInfo, log, errors[], problems[]}', 'command', (a, c) => {
        const ws = get(c, a); if (!ws) return no('No project folder.');
        const r = P().ds.build(ws, { timeoutMs: +a.timeoutMs || 240000, jobs: +a.jobs || 4 });
        ws.log({ kind: 'build-tool', ok: r.ok, code: r.code });
        return { ok: r.ok, msg: r.msg, data: r };
    });

    /* ---------------- emulator ---------------- */
    def('emulator_list', 'List emulator adapters and exactly which operations each one supports (and which it does not).', {}, '{ok, adapters[{id,available,capabilities,why}]}', 'read', () => {
        const a = EMU().adapters(); return ok(a.map(x => x.id + ': ' + (x.available ? 'ready' : 'unavailable') + (x.available ? '' : ' (' + x.why + ')')).join('; '), a);
    });
    def('emulator_run', 'Play a DS ROM in the emulator for N frames with scripted input and save screenshots. This is the only emulator operation the DS adapter supports today (no pause, no save states).', { rom: 'path to .nds', frames: 'how many frames (default 600)', keys: 'holds, e.g. "120-125:START,300-360:RIGHT+B"', shots: 'frames to screenshot, e.g. "180,600"', outDir: 'folder for screenshots' }, '{ok, screenshots[], log, frames}', 'command', a => {
        const emu = EMU().open('desmume'); const r = emu.runTest(String(a.rom || ''), { frames: +a.frames || 600, keys: a.keys, shots: a.shots ? String(a.shots).split(',').map(Number) : [] }, a.outDir);
        return { ok: r.ok, msg: r.msg, data: r };
    });
    def('emulator_play_file', 'Open an exported ROM in the emulator installed on this computer (DS, SNES, GBA, GB/GBC, NES, N64, PlayStation), working out the console from the file extension. The console comes from the file extension; when no emulator is installed it says exactly what to install instead of failing silently.', { rom: 'path to the exported ROM' }, '{ok, emulator, cmd, steps[]}', 'command', a => {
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
        return ok('build ' + (cap.build ? 'ready' : 'BLOCKED') + ', emulator ' + (emus.some(e => e.available) ? 'ready' : 'BLOCKED') + ', ROM check built in (' + (V ? V.PLATFORMS.join(', ') : 'unavailable') + '), engines ' + eng.engines, { capabilities: cap, detect: det, emulators: emus, engines: eng, verify: { builtin: !!V, platforms: V ? V.PLATFORMS : [], note: 'rom_verify checks a build from its own bytes; no emulator is needed for that part.' }, install: { ds: P().ds.installSteps(), emulator: EMU().installSteps() } });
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
