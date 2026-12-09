/* Whole-project assistant tools (nrtools.js) and the desktop /api/dev bridge (launcher/server.js).
 * The bridge tests start the real server and speak HTTP, so path confinement and destructive refusals
 * are checked where the editor actually calls them, not only in the tool functions. */
const fs = require('fs'), os = require('os'), path = require('path'), net = require('net'), { spawn } = require('child_process');
const T = require('../kit/nrtools.js');
let ok = 0, bad = 0;
const t = (name, cond) => { if (cond) ok++; else { bad++; console.log('FAIL', name); } };

/* ---------- project_summary / get / set / add / remove ---------- */
const P = {
    meta: { title: 'Boo Hall', story: { intro: 'The door creaks.' } },
    levels: [{ name: 'Hall', width: 10, rows: [] }],
    timeline: [{ type: 'title', label: 'Opening' }],
    coloring: { pages: [{ title: 'Page 1' }] },
    sigil: { tempo: 6 },
    settings: { sound: true }
};
let dirty = 0;
const ctx = { P: () => P, hooks: { markDirty: () => dirty++ } };
const ids = ['project_summary', 'project_get', 'project_set', 'project_add', 'project_remove'];
t('the whole-project tools are registered', ids.every(id => T.has(id)));
t('the whole-project tools are documented', ids.every(id => { const x = T.list().find(y => y.id === id); return x && x.about && x.args && (x.permission === 'read' || x.permission === 'workspace'); }));

let r = T.run('project_summary', {}, ctx);
t('summary lists every top-level part', r.ok && /meta: object/.test(r.msg) && /levels: list\[1\]/.test(r.msg) && /timeline: list\[1\]/.test(r.msg));
t('summary returns the project itself as data', r.data === P);

r = T.run('project_get', { path: 'levels[0].name' }, ctx);
t('get reads a dotted/bracket path', r.ok && r.data === 'Hall' && /"Hall"/.test(r.msg));
r = T.run('project_get', { path: 'meta.story.intro' }, ctx);
t('get reads a nested value', r.ok && r.data === 'The door creaks.');
r = T.run('project_get', {}, ctx);
t('get with no path returns the whole project', r.ok && r.data === P);
t('reads do not mark the project dirty', dirty === 0);
r = T.run('project_get', { path: 'meta.nope' }, ctx);
t('get refuses an unknown path', !r.ok && /project_summary/.test(r.msg));
r = T.run('project_get', { path: 'constructor' }, ctx);
t('get refuses prototype traversal', !r.ok);

r = T.run('project_set', { path: 'meta.title', value: 'Boo Hall 2' }, ctx);
t('set changes a string', r.ok && P.meta.title === 'Boo Hall 2' && dirty === 1);
r = T.run('project_set', { path: 'sigil.tempo', value: '8' }, ctx);
t('set keeps a number a number', r.ok && P.sigil.tempo === 8);
r = T.run('project_set', { path: 'settings.sound', value: 'false' }, ctx);
t('set keeps a boolean a boolean', r.ok && P.settings.sound === false);
r = T.run('project_set', { path: 'meta.story', value: '{"intro":"A new room.","mood":"dark"}' }, ctx);
t('set parses JSON for an object path', r.ok && P.meta.story.intro === 'A new room.' && P.meta.story.mood === 'dark');
r = T.run('project_set', { path: 'sigil.tempo', value: 'not a number' }, ctx);
t('set refuses a non-number for a number path', !r.ok && P.sigil.tempo === 8);
r = T.run('project_set', { path: 'meta.story', value: '{bad json' }, ctx);
t('set refuses invalid JSON for an object path', !r.ok && P.meta.story.intro === 'A new room.');
r = T.run('project_set', { path: 'meta.missing', value: 1 }, ctx);
t('set refuses an unknown path', !r.ok && /project_summary/.test(r.msg));
r = T.run('project_set', { path: '__proto__.polluted', value: 1 }, ctx);
t('set refuses prototype pollution', !r.ok && ({}).polluted === undefined);

const before = P.timeline[0];
r = T.run('project_add', { path: 'timeline' }, ctx);
t('add copies the last row when no value is given', r.ok && P.timeline.length === 2 && P.timeline[1] !== before && P.timeline[1].type === 'title');
r = T.run('project_add', { path: 'timeline', value: '{"type":"boss","label":"Boss"}' }, ctx);
t('add parses JSON for the new row', r.ok && P.timeline.length === 3 && P.timeline[2].type === 'boss');
r = T.run('project_add', { path: 'meta' }, ctx);
t('add refuses a non-list', !r.ok && /not a list/.test(r.msg));
r = T.run('project_add', { path: 'meta.missing' }, ctx);
t('add refuses a missing path', !r.ok);
r = T.run('project_add', { path: '__proto__', value: '{}' }, ctx);
t('add refuses prototype traversal', !r.ok);

r = T.run('project_remove', { path: 'timeline', index: 1 }, ctx);
t('remove takes the requested row', r.ok && P.timeline.length === 2 && r.data.type === 'title');
r = T.run('project_remove', { path: 'meta' }, ctx);
t('remove refuses a non-list', !r.ok && /not a list/.test(r.msg));
r = T.run('project_remove', { path: 'missing' }, ctx);
t('remove refuses a missing path', !r.ok);
P.timeline = [];
r = T.run('project_remove', { path: 'timeline', index: 0 }, ctx);
t('remove refuses an empty list', !r.ok && /already empty/.test(r.msg));

r = T.run('project_summary', {}, { P: () => null });
t('summary says when no game is open', !r.ok && /No game open/.test(r.msg));
r = T.run('project_set', { path: 'meta.title', value: 'x' }, { P: () => null });
t('set says when no game is open', !r.ok && /No game open/.test(r.msg));

t('keyword route sends project summaries', T.route('what parts can I edit').some(x => x.tool === 'project_summary'));
t('keyword route sends dotted project sets', T.route('set meta.title to Boo Hall').some(x => x.tool === 'project_set' && x.args.path === 'meta.title'));

/* ---------- desktop /api/dev bridge ---------- */
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nrbridge-'));
const data = path.join(tmp, 'Notareal_Data'), devRoot = path.join(data, 'projects'), outside = path.join(tmp, 'outside');
fs.mkdirSync(outside, { recursive: true });
const repo = path.resolve(__dirname, '..'), serverPath = path.join(repo, 'launcher', 'server.js');
const freePort = () => new Promise(resolve => {
    const s = net.createServer();
    s.listen(0, '127.0.0.1', () => { const p = s.address().port; s.close(() => resolve(p)); });
});

let child = null, base = '', logs = '';
async function waitForServer(url) {
    for (let i = 0; i < 70; i++) {
        try { const res = await fetch(url, { headers: { 'X-Notareal': '1' } }); if (res.ok) return; } catch (e) {}
        await new Promise(resolve => setTimeout(resolve, 100));
    }
    throw new Error('server did not answer' + (logs ? ': ' + logs.slice(-800) : ''));
}
async function call(tool, args, headers = {}) {
    const res = await fetch(base + '/api/dev', { method: 'POST', headers: { 'Content-Type': 'application/json', 'X-Notareal': '1', ...headers }, body: JSON.stringify({ tool, args }) });
    let body = null;
    try { body = await res.json(); } catch (e) {}
    return { status: res.status, body };
}

(async () => {
    try {
        const port = await freePort();
        base = 'http://127.0.0.1:' + port;
        child = spawn(process.execPath, [serverPath], {
            env: { ...process.env, NR_HOME: tmp, NR_DATA: data, NR_DEV_ROOT: devRoot, NR_PORT: String(port), NR_NO_BROWSER: '1' },
            stdio: ['ignore', 'pipe', 'pipe']
        });
        child.stdout.on('data', d => { logs += d.toString(); });
        child.stderr.on('data', d => { logs += d.toString(); });
        await waitForServer(base + '/api/dev/tools');

        let res = await fetch(base + '/api/dev/tools');
        t('bridge tools need the X-Notareal header', res.status === 403);
        res = await fetch(base + '/api/dev/tools', { headers: { 'X-Notareal': '1' } });
        const tools = await res.json();
        t('bridge lists all developer tools', res.status === 200 && tools.tools.length === require('../kit/nrdevtools.js').list().length);
        t('bridge reports the confined projects root', tools.root === path.resolve(devRoot));

        let x = await call('project_create', { dir: 'demo', platform: 'snes', title: 'Bridge Demo' });
        t('bridge creates a project inside the projects root', x.status === 200 && x.body && x.body.ok && fs.existsSync(path.join(devRoot, 'demo', 'project.json')));
        x = await call('file_list', { dir: 'demo' });
        t('bridge lists that project', x.status === 200 && x.body.ok && x.body.data.some(f => f.path === 'project.json'));
        x = await call('file_write', { dir: 'demo', path: 'source/bridge.txt', text: 'hello\n' });
        t('bridge writes a file inside the project', x.status === 200 && x.body.ok && fs.existsSync(path.join(devRoot, 'demo', 'source', 'bridge.txt')));

        x = await call('file_write', { dir: 'demo', path: '../../../escaped-rel.txt', text: 'x' });
        t('bridge refuses a relative path that escapes', x.status === 200 && !x.body.ok && !fs.existsSync(path.join(tmp, 'escaped-rel.txt')));
        const escapedAbs = path.join(tmp, 'escaped-abs.txt');
        x = await call('file_write', { dir: 'demo', path: escapedAbs, text: 'x' });
        t('bridge refuses an absolute path outside the root', x.status === 200 && !x.body.ok && !fs.existsSync(escapedAbs));
        x = await call('file_list', { dir: outside });
        t('bridge refuses a project folder outside the root', x.status === 200 && !x.body.ok && /outside the projects folder/.test(x.body.msg));
        x = await call('engine_fork', { id: 'ds/arcade', dest: path.join(tmp, 'evil-engine') });
        t('bridge refuses an engine fork outside the root', x.status === 200 && !x.body.ok && !fs.existsSync(path.join(tmp, 'evil-engine')));

        x = await call('file_delete', { dir: 'demo', path: 'source/bridge.txt' });
        t('bridge refuses a destructive tool without confirmation', x.status === 200 && !x.body.ok && /confirm/.test(x.body.msg) && fs.existsSync(path.join(devRoot, 'demo', 'source', 'bridge.txt')));
        x = await call('file_delete', { dir: 'demo', path: 'source/bridge.txt', confirm: 'yes' });
        t('bridge allows a destructive tool after confirmation', x.status === 200 && x.body.ok && !fs.existsSync(path.join(devRoot, 'demo', 'source', 'bridge.txt')));

        x = await call('no_such_tool', {});
        t('bridge reports an unknown tool', x.status === 404 && !x.body.ok);
    } catch (e) {
        bad++;
        console.log('FAIL bridge did not complete:', e.message);
    } finally {
        if (child) { try { child.kill('SIGKILL'); } catch (e) {} }
        fs.rmSync(tmp, { recursive: true, force: true });
        console.log(ok + ' passed, ' + bad + ' failed');
        process.exit(bad ? 1 : 0);
    }
})();
{const r=T.route('make the jump higher');t('route: jump higher',r.some(x=>x.tool==='project_set'&&x.args.path==='meta.physics.jump'&&x.args.value==='x1.25'));
const r2=T.route('make gravity lower');t('route: gravity lower',r2.some(x=>x.args.path==='meta.physics.gravity'&&x.args.value==='x0.8'));
t('route: scouts not physics',!T.route('make the scouts tougher').some(x=>/physics/.test((x.args||{}).path||'')));}
