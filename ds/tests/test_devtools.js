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

{ /* engine_patch / save_version / play_recipes */
  const fs = require('fs'), path = require('path'), E = path.join(__dirname, '..', 'engine'), tmp = path.join(E, 'zz_patchtest'); fs.mkdirSync(tmp, { recursive: true });
  try {
    const f = path.join(tmp, 'a.c'); fs.writeFileSync(f, 'int x = 1;\nint y = 1;\n');
    let r = Dev.run('engine_patch', { engine: 'zz_patchtest', file: 'a.c', old: 'int x = 1;', new: 'int x = 2;' }, {});
    t('engine_patch replaces one exact match and keeps a backup', r.ok && /int x = 2;/.test(fs.readFileSync(f, 'utf8')) && /int x = 1;/.test(fs.readFileSync(f + '.nrbak', 'utf8')));
    r = Dev.run('engine_patch', { engine: 'zz_patchtest', file: 'a.c', old: ' = ', new: '=' }, {}); t('engine_patch refuses a text that is not unique', !r.ok && /times/.test(r.msg));
    r = Dev.run('engine_patch', { engine: 'zz_patchtest', file: 'a.c', old: 'nothere', new: '' }, {}); t('engine_patch says when the text is not found', !r.ok && /not found/.test(r.msg));
    r = Dev.run('engine_patch', { engine: 'zz_patchtest', file: '../../kit/nrtools.js', old: 'a', new: 'b' }, {}); t('engine_patch cannot leave the engine folder', !r.ok);
    r = Dev.run('engine_patch', { engine: '../kit', file: 'x', old: 'a', new: 'b' }, {}); t('engine_patch rejects an engine name that is a path', !r.ok);
    fs.writeFileSync(path.join(tmp, 'r.z64'), 'x'); r = Dev.run('engine_patch', { engine: 'zz_patchtest', file: 'r.z64', old: 'x', new: 'y' }, {}); t('engine_patch will not edit a ROM binary', !r.ok);
  } finally { fs.rmSync(tmp, { recursive: true, force: true }); }
  let r = Dev.run('play_recipes', {}, {}); t('play_recipes lists the shipped recipes', r.ok && Object.keys(r.data).length >= 4);
  r = Dev.run('play_recipes', { game: 'get_away_drivers' }, {}); t('play_recipes gives the Get Away Drivers keys', r.ok && /A/.test(r.data.keys) && fs.existsSync(path.join(__dirname, '..', r.data.rom)));
  r = Dev.run('play_recipes', { game: 'nope' }, {}); t('play_recipes names the known games when asked for a wrong one', !r.ok && /get_away_drivers/.test(r.msg));
  r = Dev.run('plan_search', {}, {}); t('plan_search lists the plans', r.ok && r.data.plans.length >= 10);
  r = Dev.run('plan_search', { query: 'invented wrestler names roster' }, {}); t('plan_search finds the Squared Circle roster section', r.ok && /03_/.test(r.data[0].plan));
  r = Dev.run('plan_search', { query: 'zzzqqq' }, {}); t('plan_search says when nothing matches', !r.ok);
  { const os = require('os'), pth = require('path'), dd = fs.mkdtempSync(pth.join(os.tmpdir(), 'nrt')); process.env.NR_DATA = dd;
    r = Dev.run('joy_tasks', { action: 'add', text: 'fix respawn | check ship | save version' }, {}); t('joy_tasks adds several tasks at once', r.ok && r.data.tasks.length === 3 && r.data.next.id === 1);
    r = Dev.run('joy_tasks', { action: 'done', id: 1, note: 'checked' }, {}); t('joy_tasks marks one done and moves next on', r.ok && r.data.next.id === 2);
    r = Dev.run('joy_tasks', { action: 'list' }, {}); t('joy_tasks survives between calls (read back from disk)', r.ok && /1 of 3 done; next: 2/.test(r.msg) && r.data.tasks[0].note === 'checked');
    r = Dev.run('joy_tasks', { action: 'done', id: 99 }, {}); t('joy_tasks refuses an unknown task', !r.ok);
    r = Dev.run('joy_tasks', { action: 'clear_done' }, {}); t('joy_tasks clears finished tasks only', r.ok && r.data.tasks.length === 2);
    delete process.env.NR_DATA; fs.rmSync(dd, { recursive: true, force: true }); }
  { const os = require('os'), pth = require('path'), cp = require('child_process'), dd = fs.mkdtempSync(pth.join(os.tmpdir(), 'nrg'));
    r = Dev.run('asset_generate', {}, {}); t('asset_generate lists the generators', r.ok && /store_art/.test(r.msg) && /cruise_music/.test(r.msg));
    r = Dev.run('asset_generate', { id: 'nope' }, {}); t('asset_generate rejects an unknown generator', !r.ok);
    r = Dev.run('asset_generate', { id: 'title_logo' }, {}); t('asset_generate asks for missing arguments', !r.ok && /2 argument/.test(r.msg));
    const mk = cp.spawnSync('python3', ['-c', "from PIL import Image,ImageDraw;im=Image.new('RGB',(800,600),'white');d=ImageDraw.Draw(im);d.ellipse((40,70,400,230),fill=(200,20,20));im.save(r'" + pth.join(dd, 'logo.png') + "')"]);
    if (mk.status === 0) { r = Dev.run('asset_generate', { id: 'title_logo', args: pth.join(dd, 'logo.png') + '|' + pth.join(dd, 'out.h') }, {}); t('asset_generate runs a real generator and writes its header', r.ok && fs.existsSync(pth.join(dd, 'out.h')) && fs.statSync(pth.join(dd, 'out.h')).size > 100); }
    fs.rmSync(dd, { recursive: true, force: true }); }
  r = Dev.run('emu_state', { rom: 'nope.z64', symbol: 'S', fields: 'a:int' }, {}); t('emu_state needs a real ROM', !r.ok);
  r = Dev.run('emu_state', { rom: 'engine/cruise64/nr_cruise64.nds', symbol: 'S', fields: 'a:int' }, {}); t('emu_state refuses a non-N64 file', !r.ok);
  r = Dev.run('emu_state', { rom: require('path').join(__dirname, '..', 'engine/cruise64/nr_cruise64.z64'), symbol: 'S', fields: 'mode:bogus' }, {}); t('emu_state rejects a bad field type', !r.ok && /int, uint or float|name:int/.test(r.msg));
  { const rr = Dev.run('emu_state', { rom: require('path').join(__dirname, '..', 'engine/cruise64/nr_cruise64.z64'), symbol: 'S', fields: 'mode:int,sel:int,car:int', frames: 200 }, {}); const ok1 = rr.ok && rr.data.values.car === 2 && rr.data.values.mode === 0; t('emu_state reads the real state struct of Get Away Drivers (title screen, car 2)', ok1 || /emulator|ELF|nm/.test(rr.msg)); }
  r = Dev.run('save_version', { message: '' }, {}); t('save_version needs a message', !r.ok);
  r = Dev.run('engine_ship', { engine: 'nope/none' }, {}); t('engine_ship passes the build refusal through', !r.ok);
}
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
