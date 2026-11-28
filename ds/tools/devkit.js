#!/usr/bin/env node
/* devkit - the command line for the developer tools (the same code path the AI uses through nrtools.js).
 *
 *   node ds/tools/devkit.js doctor
 *   node ds/tools/devkit.js new ../My_DS_Game --title "My DS Game" --gamecode MDSG
 *   node ds/tools/devkit.js build ../My_DS_Game
 *   node ds/tools/devkit.js test  ../My_DS_Game --frames 900 --keys "120-125:START" --shots 60,300
 *   node ds/tools/devkit.js inspect ../My_DS_Game/*.nds
 *   node ds/tools/devkit.js convert ../My_DS_Game --png art/hero.png
 *   node ds/tools/devkit.js engines            (--id ds/arcade, --search music)
 *   node ds/tools/devkit.js fork ds/arcade ../My_Arcade
 *   node ds/tools/devkit.js emu                (capability report)
 *   node ds/tools/devkit.js tools              (every tool, its inputs, output and permission)
 *   node ds/tools/devkit.js journal ../My_DS_Game
 * Add --json to any command for machine-readable output.
 */
'use strict';
const path = require('path'), KIT = path.join(__dirname, '..', 'kit');
const Dev = require(path.join(KIT, 'nrdevtools.js')), Tools = require(path.join(KIT, 'nrtools.js'));
const Platform = require(path.join(KIT, 'nrplatform.js')), E = require(path.join(KIT, 'nrengines.js'));
const argv = process.argv.slice(2), cmd = argv[0];
const flags = {}, pos = [];
for (let i = 1; i < argv.length; i++) {
    const a = argv[i];
    if (a.startsWith('--')) { const k = a.slice(2), n = argv[i + 1]; if (n && !n.startsWith('--')) { flags[k] = n; i++; } else flags[k] = true; }
    else pos.push(a);
}
const asJson = !!flags.json;
Dev.register(Tools);
const say = (r, extra) => {
    if (asJson) { console.log(JSON.stringify({ ok: r.ok, msg: r.msg, data: r.data, ...(extra || {}) }, null, 2)); return; }
    console.log((r.ok ? 'OK   ' : 'FAIL ') + r.msg);
    const d = r.data || {};
    if (d.problems && d.problems.length) d.problems.forEach(p => console.log('  problem: ' + p));
    if (d.warnings && d.warnings.length) d.warnings.forEach(w => console.log('  warning: ' + w));
    if (d.errors && d.errors.length) d.errors.slice(0, 8).forEach(e => console.log('  error:   ' + e));
    if (d.log && !r.ok) console.log(String(d.log).split('\n').slice(-25).map(l => '  | ' + l).join('\n'));
    if (d.report) console.log(d.report);
    if (d.steps && !r.ok) d.steps.forEach(s => console.log('  ' + (s.ok ? '+' : '-') + ' ' + (s.msg || '')));
};
const usage = () => console.log(`devkit - Notareal developer tools

  doctor                          what is installed and what is missing
  new <dir> [--title T] [--gamecode ABCD] [--platform nds]
  info <dir>                      project.json, files, ROM
  build <dir> [--jobs 4]          make + ROM validation
  test <dir> [--frames 900] [--keys "120-125:START"] [--shots 60,300]
  inspect [rom]                   DS header (default: the ROM in <dir>)
  validate [rom]
  convert <dir> --png <file> [--max-colors 16]
  engines [--id X | --search words]
  fork <engine id> <dest>
  emu                             emulator adapters and their real capabilities
  tools                           every tool with inputs, output and permission
  caps [--template id] [--console c] [--title T] [--remix seed]
                                  every lever a game has and its legal values (--json for machines)
  learn --roms DIR[,DIR] [--store DIR] [--online] [--research URL]
        [--minutes N] [--max N] [--stop] [--status]
                                  self-learning mode: scan ROMs into facts until stopped
  journal <dir> [--n 20]

  --json for machine-readable output.
  Building needs devkitARM + libnds (see docs/DS_DEVELOPMENT.md). Playing needs the DeSmuME
  Python bindings. Both report exactly what is missing instead of failing silently.`);

const run = (id, args, dir) => {
    const ctx = dir ? { ws: require(path.join(KIT, 'nrworkspace.js')).open(dir) } : {};
    return Dev.run(id, args, ctx);
};
(async () => {
    if (!cmd || cmd === 'help' || flags.help) return usage();
    if (cmd === 'doctor') return say(run('dev_doctor', {}));
    if (cmd === 'tools') {
        if (asJson) return console.log(JSON.stringify(Dev.list(), null, 2));
        console.log('id'.padEnd(20) + 'perm'.padEnd(13) + 'inputs / output');
        Dev.list().forEach(t => console.log(t.id.padEnd(20) + t.permission.padEnd(13) + Object.keys(t.args).join(', ')));
        return;
    }
    if (cmd === 'new') {
        const dir = pos[0]; if (!dir) return usage();
        return say(run('project_create', { dir, platform: flags.platform || 'nds', title: flags.title, gamecode: flags.gamecode }, dir));
    }
    if (cmd === 'info') return say(run('project_info', {}, pos[0]));
    if (cmd === 'build') {
        const r = run('build_project', { dir: pos[0], jobs: flags.jobs, timeoutMs: flags.timeout }, pos[0]);
        say(r); return process.exitCode = r.ok ? 0 : 1;
    }
    if (cmd === 'test') {
        const r = run('gameplay_test', { dir: pos[0], frames: flags.frames, keys: flags.keys, shots: flags.shots }, pos[0]);
        say(r); return process.exitCode = r.ok ? 0 : 1;
    }
    if (cmd === 'inspect') return say(run('rom_inspect', { path: pos[0], dir: flags.dir }, null));
    if (cmd === 'validate') return say(run('rom_validate', { path: pos[0], dir: flags.dir }, null));
    if (cmd === 'convert') return say(run('asset_convert', { dir: pos[0], png: flags.png, out: flags.out, maxColors: flags['max-colors'] }, pos[0]));
    if (cmd === 'engines') {
        if (flags.id) return say(run('engine_manifest', { id: flags.id }));
        if (flags.search) return say(run('engine_search', { query: flags.search }));
        const l = E.list();
        if (asJson) return console.log(JSON.stringify(l, null, 2));
        console.log('engine'.padEnd(17) + 'platform'.padEnd(20) + 'build'.padEnd(10) + 'src   rom  caps');
        l.forEach(m => console.log(m.engine_id.padEnd(17) + m.platform.padEnd(20) + m.build_system.padEnd(10) + String(m.source_files).padEnd(6) + (m.rom ? 'yes' : 'no ').padEnd(5) + m.capabilities.slice(0, 4).join(', ')));
        return;
    }
    if (cmd === 'fork') return say(run('engine_fork', { id: pos[0], dest: pos[1] }));
    if (cmd === 'emu') {
        const a = require(path.join(KIT, 'nremu.js')).adapters();
        if (asJson) return console.log(JSON.stringify(a, null, 2));
        a.forEach(x => {
            console.log((x.available ? 'READY ' : 'NO    ') + x.id + ' - ' + x.name);
            console.log('       ' + Object.entries(x.capabilities).map(([k, v]) => k + (v ? '=yes' : '=no')).join(' '));
            if (!x.available) console.log('       why: ' + x.why);
        });
        return;
    }
    if (cmd === 'caps') {
        const fs = require('fs'), Caps = require(path.join(KIT, 'nrcaps.js')), Tp = require(path.join(KIT, 'nrtemplates.js'));
        const b = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'examples', 'lakewood_run.json'), 'utf8'));
        const t = Tp.apply(flags.template || 'platformer', b, { title: flags.title, console: flags.console, seed: +flags.seed || 7 }), P = t.project;
        if (flags.remix) { const r = Caps.remix(P, { seed: +flags.remix }); if (!asJson) console.log(r.msg); }
        if (asJson) return console.log(JSON.stringify({ ok: true, engine: Caps.engine(P), title: (P.meta || {}).title, knobs: Caps.list(P), changed: flags.remix ? Caps.list(P).filter(k => k.value !== k.default).map(k => k.key) : [] }, null, 2));
        console.log(Caps.brief(P));
        return;
    }
    if (cmd === 'learn') {
        const SL = require(path.join(KIT, 'nrselflearn.js'));
        const store = flags.store ? path.resolve(flags.store) : path.join(process.cwd(), '.devkit');
        const s = SL.open({ dir: store, mode: flags.online ? 'online' : 'offline' });
        if (flags.status) { const st = SL.status(s); if (asJson) return console.log(JSON.stringify(st, null, 2)); console.log(`mode ${st.mode} · status ${st.status} · ${st.facts} facts from ${st.scans} ROMs`); console.log('platforms: ' + JSON.stringify(st.platforms)); console.log('sources: ' + JSON.stringify(st.sources)); if (st.lastSession) console.log('last session: ' + JSON.stringify(st.lastSession)); return; }
        const stopFile = flags['stop-file'] ? path.resolve(flags['stop-file']) : SL.stopFileFor(s);
        if (flags.stop) { const r = SL.requestStopFile(stopFile); console.log(r.ok ? 'Stop requested: ' + stopFile : r.msg); return; }
        const roms = String(flags.roms || '').split(',').filter(Boolean).map(x => path.resolve(x));
        const online = !!flags.online, research = online && flags.research ? SL.httpResearch(flags.research) : undefined;
        if (online && !research) console.log('online mode: no --research URL, so research steps will report "no research endpoint".');
        SL.clearStopFile(stopFile);
        const minutes = flags.minutes != null ? +flags.minutes : 0;
        console.log(`Self-learning ${online ? 'ONLINE' : 'OFFLINE'} · store ${store} · ROMs ${roms.join(', ') || '(none)'}`);
        console.log(`Runs until stopped: press Ctrl+C, or from another terminal: node ds/tools/devkit.js learn --store ${store} --stop`);
        const r = await SL.run(s, { roms, mode: online ? 'online' : 'offline', research, stopFile, maxMs: minutes > 0 ? minutes * 60000 : 0, maxSteps: flags.max != null ? +flags.max : 0, stopWhenIdle: !!flags['stop-when-idle'],
            onStep: x => {
                if (x.did === 'scan') console.log(`  scan ${x.file} -> ${x.facts || 0} facts` + (x.ok ? ' (' + (x.platformName || '') + ')' : ' (' + (x.reason || 'skipped') + ')'));
                else if (x.did === 'research') console.log('  research -> ' + String(x.fact || '').slice(0, 110));
                else if (s.steps % 20 === 0) console.log('  idle: ' + (x.reason || 'nothing to do right now'));
            } });
        console.log(`Stopped (${r.status}) after ${r.steps} steps · ${r.facts} facts in ${s.file}`);
        return;
    }
    if (cmd === 'journal') return say(run('dev_journal', { dir: pos[0], n: flags.n }, pos[0]));
    usage();
})();
