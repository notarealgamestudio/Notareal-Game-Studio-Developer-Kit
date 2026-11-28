/* nrworkspace.js - the project workspace the AI is allowed to touch. One folder per project, and NOTHING outside it:
 * every path is resolved inside the root and refused if it tries to escape. Node only (the desktop program and the CLI).
 *   const ws = NRWorkspace.open('/path/to/My_DS_Game')
 *   ws.write('source/main.c', code)   ws.read('project.json')   ws.list('source')
 *   ws.backup('before-build')         ws.log({kind:'build', msg:'ok'})   ws.logs(20)
 *   ws.snapshot()                     -> a hash of every file, to prove what changed
 * Backups and the journal live in <root>/.devkit so a project folder stays self-contained.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const W = {};
    const SKIP = /^(\.devkit|\.git|node_modules|build|dist|output)$/;
    if (!isNode) {
        const no = () => { throw new Error('A project workspace needs the desktop program or the command line (no file system in a browser tab).'); };
        W.open = no; W.available = () => false; if (typeof module !== 'undefined') module.exports = W; else root.NRWorkspace = W; return;
    }
    const fs = require('fs'), path = require('path'), crypto = require('crypto');
    W.available = () => true;
    const rel = p => String(p == null ? '' : p).replace(/\\/g, '/').replace(/^\/+/, '');
    W.open = (dir, opts) => {
        const abs = path.resolve(String(dir || '.'));
        fs.mkdirSync(abs, { recursive: true });
        const dev = path.join(abs, '.devkit');
        const ws = { root: abs, backups: [], version: 1 };
        const inside = p => { const r = path.resolve(abs, p); const d = path.relative(abs, r); if (d.startsWith('..') || path.isAbsolute(d)) throw new Error('Refused: "' + p + '" is outside the project workspace.'); return r; };
        ws.resolve = inside;
        ws.exists = p => { try { return fs.existsSync(inside(p)); } catch (e) { return false; } };
        ws.mkdir = p => { const r = inside(p); fs.mkdirSync(r, { recursive: true }); return rel(p); };
        ws.read = p => fs.readFileSync(inside(p), 'utf8');
        ws.readBin = p => fs.readFileSync(inside(p));
        ws.write = (p, data) => {
            const r = inside(p); fs.mkdirSync(path.dirname(r), { recursive: true });
            if (typeof data === 'string' || Buffer.isBuffer(data)) fs.writeFileSync(r, data);
            else fs.writeFileSync(r, JSON.stringify(data, null, 2));
            return rel(p);
        };
        ws.append = (p, text) => { const r = inside(p); fs.mkdirSync(path.dirname(r), { recursive: true }); fs.appendFileSync(r, text); return rel(p); };
        ws.remove = p => { const r = inside(p); if (r === abs) throw new Error('Refused: cannot remove the workspace itself.'); fs.rmSync(r, { recursive: true, force: true }); return rel(p); };
        ws.stat = p => { const s = fs.statSync(inside(p)); return { size: s.size, dir: s.isDirectory(), modified: s.mtime.toISOString() }; };
        ws.list = (p, o) => {
            o = o || {}; const dir = inside(p || '.'), out = [];
            const walk = (d, depth) => {
                for (const e of fs.readdirSync(d, { withFileTypes: true }).sort((a, b) => a.name.localeCompare(b.name))) {
                    if (e.name === '.devkit' || e.name === '.git') continue;
                    const full = path.join(d, e.name), r = path.relative(abs, full).replace(/\\/g, '/');
                    if (e.isDirectory()) { out.push({ path: r, dir: true }); if (depth > 1) walk(full, depth - 1); }
                    else out.push({ path: r, dir: false, size: fs.statSync(full).size });
                    if (out.length > (o.limit || 400)) return;
                }
            };
            walk(dir, o.depth || 3); return out;
        };
        /* every file outside .devkit, as {rel: sha1} - the cheap way to prove what a step changed */
        ws.snapshot = () => {
            const h = {};
            const walk = d => { for (const e of fs.readdirSync(d, { withFileTypes: true })) {
                if (SKIP.test(e.name)) continue; const full = path.join(d, e.name);
                if (e.isDirectory()) walk(full); else h[path.relative(abs, full).replace(/\\/g, '/')] = crypto.createHash('sha1').update(fs.readFileSync(full)).digest('hex').slice(0, 12);
            } };
            walk(abs); return h;
        };
        ws.changedSince = before => { const now = ws.snapshot(), out = [];
            for (const k of Object.keys(now)) if (before[k] !== now[k]) out.push({ path: k, change: before[k] ? 'modified' : 'added' });
            for (const k of Object.keys(before)) if (!(k in now)) out.push({ path: k, change: 'deleted' });
            return out; };
        /* a backup is a real copy of the sources (no build output), kept under .devkit/backups/<stamp>-<label> */
        ws.backup = label => {
            const stamp = new Date().toISOString().replace(/[:.]/g, '-');
            const dest = path.join(dev, 'backups', stamp + '-' + String(label || 'step').replace(/[^a-z0-9_-]/gi, '_'));
            fs.mkdirSync(dest, { recursive: true });
            const copy = (d, to) => { for (const e of fs.readdirSync(d, { withFileTypes: true })) {
                if (SKIP.test(e.name)) continue; const from = path.join(d, e.name), target = path.join(to, e.name);
                if (e.isDirectory()) { fs.mkdirSync(target, { recursive: true }); copy(from, target); } else fs.copyFileSync(from, target);
            } };
            copy(abs, dest); ws.backups.push(dest);
            ws.log({ kind: 'backup', label: label || 'step', path: path.relative(abs, dest).replace(/\\/g, '/') });
            return { ok: true, path: dest, files: Object.keys(ws.snapshot() || {}).length };
        };
        ws.restore = backupPath => {
            const src = path.resolve(String(backupPath));
            if (path.relative(dev, src).startsWith('..')) return { ok: false, msg: 'That is not one of this project\'s backups.' };
            if (!fs.existsSync(src)) return { ok: false, msg: 'That backup does not exist.' };
            ws.log({ kind: 'restore', from: path.relative(abs, src) });
            const copy = (d, to) => { for (const e of fs.readdirSync(d, { withFileTypes: true })) { const from = path.join(d, e.name), target = path.join(to, e.name);
                if (e.isDirectory()) { fs.mkdirSync(target, { recursive: true }); copy(from, target); } else fs.copyFileSync(from, target); } };
            copy(src, abs); return { ok: true, msg: 'Restored ' + path.basename(src) };
        };
        /* the development log: one JSON line per event, appended, never rewritten */
        ws.log = entry => {
            fs.mkdirSync(dev, { recursive: true });
            const line = Object.assign({ at: new Date().toISOString() }, entry || {});
            fs.appendFileSync(path.join(dev, 'journal.jsonl'), JSON.stringify(line) + '\n'); return line;
        };
        ws.logs = (n, filter) => {
            const f = path.join(dev, 'journal.jsonl'); if (!fs.existsSync(f)) return [];
            const rows = fs.readFileSync(f, 'utf8').split('\n').filter(Boolean).map(l => { try { return JSON.parse(l); } catch (e) { return null; } }).filter(Boolean);
            const rows2 = filter ? rows.filter(r => !filter.kind || r.kind === filter.kind) : rows;
            return n ? rows2.slice(-n) : rows2;
        };
        fs.mkdirSync(dev, { recursive: true });
        return ws;
    };
    if (typeof module !== 'undefined') module.exports = W; else root.NRWorkspace = W;
})(typeof window !== 'undefined' ? window : globalThis);
