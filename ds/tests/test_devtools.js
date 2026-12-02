/* Developer tools (nrdevtools.js) + workspace (nrworkspace.js) + platform (nrplatform.js) + engine registry (nrengines.js). */
const fs = require('fs'), os = require('os'), path = require('path');
const Dev = require('../kit/nrdevtools.js'), T = require('../kit/nrtools.js'), K = require('../kit/nrtasks.js');
const WS = require('../kit/nrworkspace.js'), P = require('../kit/nrplatform.js'), E = require('../kit/nrengines.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nrdevkit-'));
const dir = path.join(tmp, 'My_DS_Game');
const ctx = { ws: WS.open(dir) };
const repo = path.resolve(__dirname, '..');

/* registration: tools carry inputs, output and permission */
const reg = Dev.register(T);
t('every developer tool registers exactly once', reg.added.length === Dev.list().length && reg.skipped.length === 0);
t('registering twice adds nothing new', Dev.register(T).added.length === 0);
t('tools appear in the AI tool registry', Dev.list().every(x => T.has(x.id)));
t('every tool documents inputs, output and a permission', Dev.list().every(x => x.output && x.permission && typeof x.args === 'object'));
t('permissions reach the task manager', K.permission('file_write') === 'workspace' && K.permission('build_project') === 'command' && K.permission('file_delete') === 'destructive');

/* project creation */
let r = Dev.run('project_create', { dir, platform: 'nds', title: 'My DS Game', gamecode: 'MDSG' }, ctx);
t('project_create writes a buildable tree', r.ok && ctx.ws.exists('Makefile') && ctx.ws.exists('source/main.c') && ctx.ws.exists('project.json'));
t('title is baked into the Makefile and source', /GAME_TITLE\s*:=\s*My DS Game/.test(ctx.ws.read('Makefile')) && /My DS Game/.test(ctx.ws.read('source/main.c')));
t('Makefile refuses to build without DEVKITARM', /Please set DEVKITARM/.test(ctx.ws.read('Makefile')));
t('project.json is a real manifest', JSON.parse(ctx.ws.read('project.json')).gamecode === 'MDSG');
t('project_info reports no ROM yet', Dev.run('project_info', {}, ctx).data.roms.length === 0);
t('bad game code refused', !Dev.run('project_create', { dir: path.join(tmp, 'bad'), gamecode: 'ab' }, { ws: WS.open(path.join(tmp, 'bad')) }).ok);

/* files: inside the workspace only */
t('file_read', /NOTAREAL GAME STUDIO/.test(Dev.run('file_read', { path: 'source/main.c' }, ctx).data.text));
t('file_write', Dev.run('file_write', { path: 'source/player.c', text: 'int player_hp = 3;\n' }, ctx).ok && ctx.ws.exists('source/player.c'));
t('file_patch replaces exactly one occurrence', Dev.run('file_patch', { path: 'source/player.c', find: '3', replace: '5' }, ctx).ok && /5/.test(ctx.ws.read('source/player.c')));
t('file_patch refuses a missing string', !Dev.run('file_patch', { path: 'source/player.c', find: 'zzz', replace: 'y' }, ctx).ok);
t('file_patch refuses an ambiguous string', !Dev.run('file_patch', { path: 'source/main.c', find: 'iprintf', replace: 'printf' }, ctx).ok);
t('paths cannot escape the workspace', !Dev.run('file_write', { path: '../escaped.txt', text: 'x' }, ctx).ok && !fs.existsSync(path.join(tmp, 'escaped.txt')));
t('file_list shows the project', Dev.run('file_list', {}, ctx).data.some(f => f.path === 'source/main.c'));
t('source_create', Dev.run('source_create', { path: 'source/enemy.c', text: 'int enemy = 1;\n' }, ctx).ok);

/* destructive work needs approval through the task manager */
const task = K.create({ task: 'clean up a file', platform: 'nds', mode: 'autonomous' });
r = K.step(task, 'file_delete', { path: 'source/enemy.c' }, ctx);
t('delete is proposed, not run', r.awaiting && ctx.ws.exists('source/enemy.c'));
r = K.approve(task, r.proposal.id, ctx);
t('approved delete runs and keeps a backup', r.ok && !ctx.ws.exists('source/enemy.c') && fs.readdirSync(path.join(dir, '.devkit', 'backups')).length > 0);
t('guard blocks destructive tools outside a task', K.guard(K.create({ mode: 'autonomous' }))('file_delete').ok === false);

/* ROM inspection against the repository's own engine ROMs */
const roms = ['engine/side2d/nr_side2d.nds', 'engine/arcade/nr_arcade.nds', 'engine/wrestling/nr_wrestling.nds'];
roms.forEach(f => { const v = P.ds.validate(fs.readFileSync(path.join(repo, f))); t('real ROM validates: ' + f, v.ok && v.rom.headerCrc.ok && v.rom.logoCrc.ok); });
const good = path.join(repo, 'engine/side2d/nr_side2d.nds');
t('rom_inspect reads title/gamecode/ARM9', (() => { const d = Dev.run('rom_inspect', { path: good }).data; return d.title === 'HOMEBREW' && d.gameCode === '####' && d.arm9.offset === 0x4000; })());
const corrupt = path.join(tmp, 'corrupt.nds'); { const b = fs.readFileSync(good); b[0x100] ^= 0xFF; fs.writeFileSync(corrupt, b); }
t('a corrupted header fails validation', !Dev.run('rom_validate', { path: corrupt }).ok);
t('corruption names the header checksum', /CRC16/.test(Dev.run('rom_validate', { path: corrupt }).msg));

/* asset pipeline: PNG -> palette + 4bpp tiles + tilemap */
const PNG = require(path.join(__dirname, '..', 'tools', 'node_modules', 'pngjs')).PNG;
const png = new PNG({ width: 16, height: 16 });
for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) { const o = (y * 16 + x) * 4; const c = (x < 8 ? (y < 8 ? [255, 0, 0] : [0, 255, 0]) : (y < 8 ? [0, 0, 255] : [255, 255, 0])); png.data[o] = c[0]; png.data[o + 1] = c[1]; png.data[o + 2] = c[2]; png.data[o + 3] = 255; }
const pngPath = path.join(dir, 'art.png'); fs.writeFileSync(pngPath, PNG.sync.write(png));
r = Dev.run('asset_convert', { png: pngPath, out: 'quad' }, ctx);
t('PNG converts to DS tiles', r.ok && r.data.tileCount === 4 && r.data.palette.length <= 16);
t('converted files are written', ctx.ws.exists('assets/converted/quad.4bpp.bin') && ctx.ws.exists('assets/converted/quad.map.bin') && ctx.ws.exists('assets/converted/quad.json'));
t('an odd-sized image reports hardware limits', !P.ds.convertImage({ width: 10, height: 8, rgba: new Uint8Array(10 * 8 * 4) }).ok);
t('32 colours are reduced to 16 with a warning', (() => { const w = 32, h = 8, rgba = new Uint8Array(w * h * 4); for (let i = 0; i < w * h; i++) { rgba[i * 4] = i * 8; rgba[i * 4 + 1] = i * 3; rgba[i * 4 + 2] = i * 5; rgba[i * 4 + 3] = 255; } const c = P.ds.convertImage({ width: w, height: h, rgba }); return c.palette.length <= 16 && c.problems.some(p => /colours/.test(p)); })());

/* build + gameplay test report the truth about this machine */
const canBuild = P.capabilities().build;
r = Dev.run('build_project', { dir }, ctx);
t('build_project result matches the toolchain report', canBuild ? r.ok : (r.data.code === 'no-toolchain' && /devkitARM/.test(r.msg)));
t('a blocked build explains how to install the toolchain', canBuild || (r.data.steps || []).join(' ').includes('devkitPro'));
r = Dev.run('gameplay_test', { dir }, ctx);
t('gameplay_test reports per-stage results', r.data.stages[0].stage === 'build' && /Passed|FAIL|PASS/.test(r.data.report));
t('gameplay_test says which stage stopped it', canBuild ? true : /build/i.test(r.msg));

/* engine library */
const engines = E.list();
t('engine registry reads real engines', engines.length >= 15 && engines.every(m => m.engine_id && m.build_system));
t('manifests carry capabilities with their source', engines.every(m => m.capabilities.length && /docs/.test(m.capability_source)));
t('manifests record licence state honestly', engines.every(m => m.license && (m.license.file || /no licence file/.test(m.license.note))));
t('engine_search finds by capability', Dev.run('engine_search', { query: 'music' }).data.length >= 1);
t('engine_manifest', Dev.run('engine_manifest', { id: 'ds/arcade' }).ok);
t('engine_doc is markdown', /^# /.test(Dev.run('engine_doc', { id: 'ds/arcade' }).data.text));
const forkDest = path.join(tmp, 'forked_arcade');
r = Dev.run('engine_fork', { id: 'ds/arcade', dest: forkDest });
t('engine_fork copies sources and writes ENGINE.json', r.ok && fs.existsSync(path.join(forkDest, 'ENGINE.json')) && fs.existsSync(path.join(forkDest, 'Makefile')));
t('engine_fork leaves build output behind', !fs.readdirSync(forkDest).some(f => /\.(nds|elf|o)$/i.test(f)));

/* journal + doctor */
const log = Dev.run('dev_journal', {}, ctx).data;
t('the journal recorded the work', log.some(l => l.kind === 'project') && log.some(l => l.kind === 'file') && log.some(l => l.kind === 'asset'));
const doc = Dev.run('dev_doctor', {}, {}).data;
t('doctor reports every dependency', !!doc.capabilities && !!doc.detect && Array.isArray(doc.emulators) && doc.emulators.length >= 1);

{ /* engine_build: unknown engine and missing Makefile say so; a real engine reports its toolchain */
  const os = require('os'), path = require('path'), fs = require('fs'); let r = Dev.run('engine_build', { engine: 'nope/none' }, {});
  t('engine_build rejects an unknown engine', !r.ok && /engine_list/.test(r.msg));
  const d = fs.mkdtempSync(path.join(os.tmpdir(), 'nrb')); r = Dev.run('engine_build', { dir: d }, {});
  t('engine_build explains a folder with no Makefile', !r.ok && /No Makefile/.test(r.msg)); fs.rmSync(d, { recursive: true });
  t('engine_build is a command-permission tool', Dev.list().some(x => x.id === 'engine_build' && x.permission === 'command'));
}
console.log(ok + ' passed, ' + bad + ' failed');
fs.rmSync(tmp, { recursive: true, force: true });
process.exit(bad ? 1 : 0);
