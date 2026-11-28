/* nrselflearn.js - the studio's self-learning mode.
 *
 * It keeps working until it is told to stop: it scans ROMs on this computer, turns each measurement into a durable
 * fact (with its source and a confidence), and - only when the session is set to online - asks a research endpoint
 * for what it cannot measure locally. Offline mode never touches the network: no fetch, no endpoint, nothing.
 *
 *   const s = SL.open({ dir: '/path/to/store' });        // one JSON file: learning.json
 *   await SL.run(s, { roms: ['/games'], mode: 'offline', stopFile });   // until stopped / no work left
 *   SL.requestStop(s);  SL.status(s);  SL.facts(s);
 *
 * Modes:
 *   offline - scan only. When every ROM has been scanned the loop idles (it does not exit) until stopped.
 *   online  - scan, then ask s.research(question) for gaps. The function is injected by the caller (CLI --research
 *             URL, the desktop program, or a test), so this module itself never opens a socket.
 *
 * Honest limits: facts are what the scanner measured or what a research endpoint returned, nothing else. A fact
 * carries source + confidence so a later model can weigh it. No ROM bytes, code, art or text are stored. */
(function (root) {
    'use strict';
    const SL = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const node = n => require(n);
    SL.VERSION = 1;
    SL.ROM_EXT = /\.(nds|gba|gb|gbc|nes|sfc|smc|n64|z64|v64|iso|bin|cue|exe)$/i;
    const hash = str => { let h = 0x811c9dc5; for (let i = 0; i < str.length; i++) { h ^= str.charCodeAt(i); h = Math.imul(h, 0x01000193) >>> 0; } return ('00000000' + h.toString(16)).slice(-8); };
    const sleep = ms => new Promise(r => setTimeout(r, ms));
    const emptyStore = () => ({ version: SL.VERSION, facts: [], scans: [], sessions: [], seen: {} });
    const storeDir = opts => opts.dir || process.env.NRSTUDIO_STORE || (isNode ? node('path').join(node('os').homedir(), '.notareal') : null);

    SL.open = (opts = {}) => {
        const dir = storeDir(opts), path = dir ? node('path') : null;
        const s = { dir, file: dir ? path.join(dir, 'learning.json') : null, store: emptyStore(), mode: opts.mode === 'online' ? 'online' : 'offline', research: opts.research || null, stop: false, status: 'idle', steps: 0, log: [], startedAt: null, roms: opts.roms || [] };
        if (isNode && s.file) {
            try { node('fs').mkdirSync(dir, { recursive: true }); } catch (e) {}
            try { if (node('fs').existsSync(s.file)) { const j = JSON.parse(node('fs').readFileSync(s.file, 'utf8')); s.store = Object.assign(emptyStore(), j); s.store.seen = s.store.seen || {}; } } catch (e) { s.log.push('Could not read ' + s.file + ': ' + e.message); }
        }
        return s;
    };
    SL.save = s => {
        if (!isNode || !s.file) return { ok: false, msg: 'No store file (browser or no dir).' };
        try { const fs = node('fs'), tmp = s.file + '.tmp'; fs.writeFileSync(tmp, JSON.stringify(s.store)); fs.renameSync(tmp, s.file); return { ok: true, msg: s.store.facts.length + ' facts saved.' }; }
        catch (e) { return { ok: false, msg: e.message }; }
    };
    SL.facts = s => (s.store.facts || []).slice();
    SL.status = s => {
        const by = {}; (s.store.scans || []).forEach(x => by[x.platform] = (by[x.platform] || 0) + 1);
        const bySource = {}; (s.store.facts || []).forEach(f => bySource[f.source.split(':')[0]] = (bySource[f.source.split(':')[0]] || 0) + 1);
        return { mode: s.mode, status: s.status, steps: s.steps, stop: s.stop, facts: s.store.facts.length, scans: s.store.scans.length, platforms: by, sources: bySource, store: s.file, lastSession: (s.store.sessions || []).slice(-1)[0] || null };
    };
    /* one fact, deduped by topic+text, with where it came from */
    SL.lesson = (s, l) => {
        const id = hash((l.topic || '') + '|' + (l.fact || ''));
        if (!l.fact || s.store.seen[id]) return null;
        const f = { id, topic: String(l.topic || 'general').slice(0, 80), fact: String(l.fact).slice(0, 600), source: String(l.source || 'unknown').slice(0, 120), confidence: Math.max(0, Math.min(1, l.confidence == null ? 0.5 : +l.confidence)), mode: s.mode, at: new Date().toISOString() };
        s.store.seen[id] = 1; s.store.facts.push(f);
        if (s.store.facts.length > 20000) s.store.facts.shift();
        return f;
    };
    /* ---------------------------------------------------------------- scanning a ROM on this computer */
    SL.scan = (s, file) => {
        if (!isNode) return { ok: false, reason: 'Scanning needs the desktop program or the command line.' };
        const fs = node('fs'), path = node('path'), L = node('./nrlab.js');
        let st; try { st = fs.statSync(file); } catch (e) { return { ok: false, reason: 'Cannot read ' + file }; }
        if (st.size > 64 * 1024 * 1024) return { ok: false, reason: 'Larger than the 64 MB scan cap.' };
        const key = path.basename(file) + ':' + st.size + ':' + Math.round(st.mtimeMs || 0);
        if ((s.store.scans || []).some(x => x.key === key)) return { ok: true, cached: true, facts: 0 };
        let b; try { b = new Uint8Array(fs.readFileSync(file)); } catch (e) { return { ok: false, reason: 'Could not read the file: ' + e.message }; }
        const plat = L.detect(b);
        if (!plat || plat === 'unknown') { s.store.scans.push({ key, file: path.basename(file), platform: 'unknown', at: new Date().toISOString(), facts: 0 }); return { ok: false, reason: 'Not a ROM format this scanner knows (no header matched).' }; }
        let R; try { R = L.scan(b, path.basename(file)); } catch (e) { return { ok: false, reason: 'Scanner failed: ' + e.message }; }
        const name = (R.header && R.header.title) || path.basename(file), platName = R.platformName || plat, mb = (st.size / 1048576).toFixed(1);
        const made = [], add = (topic, fact, conf) => { const f = SL.lesson(s, { topic, fact, source: 'rom:' + path.basename(file), confidence: conf }); if (f) made.push(f); };
        add('game:' + plat, name + ' is a ' + platName + ' game of ' + mb + ' MB.', 0.95);
        (R.uses || []).forEach(u => { if (u && u.text) add((u.area || 'measurement').toLowerCase() + ':' + plat, u.text, 0.9); });
        if (Array.isArray(R.tech) && R.tech.length) add('engine:' + plat, name + ' uses ' + R.tech.join(', ') + '.', 0.8);
        if (R.code && R.code.functions) add('code:' + plat, name + ' has ' + R.code.functions + ' functions reachable from its entry point.', 0.85);
        s.store.scans.push({ key, file: path.basename(file), title: name, platform: plat, platformName: platName, size: st.size, facts: made.length, at: new Date().toISOString() });
        SL.save(s);
        return { ok: true, file: path.basename(file), platform: plat, platformName: platName, facts: made.length, lessons: made.map(f => f.fact) };
    };
    /* every ROM file under the given folders that has not been scanned yet */
    SL.pending = (s, dirs) => {
        if (!isNode) return [];
        const fs = node('fs'), path = node('path'), out = [];
        (dirs || s.roms || []).forEach(dir => {
            (function walk(d, depth) {
                if (out.length > 500 || depth > 6) return; let ents = []; try { ents = fs.readdirSync(d, { withFileTypes: true }); } catch (e) { return; }
                for (const e of ents) { const p = path.join(d, e.name); if (e.isDirectory()) walk(p, depth + 1); else if (SL.ROM_EXT.test(e.name)) { let st; try { st = fs.statSync(p); } catch (x) { continue; } const key = e.name + ':' + st.size + ':' + Math.round(st.mtimeMs || 0); if (!(s.store.scans || []).some(x => x.key === key)) out.push(p); } }
            })(dir, 0);
        });
        return out;
    };
    /* ---------------------------------------------------------------- online research, only when a function is injected */
    SL.question = s => {
        const seen = {}; (s.store.scans || []).forEach(x => seen[x.platform] = (seen[x.platform] || 0) + 1);
        const missing = ['nds', 'snes', 'gba', 'gbc', 'gb', 'nes', 'n64', 'psx'].filter(p => !seen[p]);
        if (missing.length) return 'What hardware limits and proven design conventions define ' + missing[0].toUpperCase() + ' games, and which of them change level and audio budgets?';
        const p = Object.keys(seen).sort((a, b) => seen[a] - seen[b])[0];
        return 'For ' + String(p).toUpperCase() + ' games, which level, audio and sprite budgets are typical in shipped titles, and what should a small project budget differently?';
    };
    SL.researchStep = async s => {
        if (s.mode !== 'online') return { did: 'idle', reason: 'offline mode: research is disabled' };
        if (typeof s.research !== 'function') return { did: 'idle', reason: 'online mode but no research endpoint was configured' };
        const q = SL.question(s), id = hash('q|' + q);
        if (s.store.seen[id]) return { did: 'idle', reason: 'this question was already asked' };
        s.store.seen[id] = 1;
        try {
            const a = await s.research(q);
            const text = typeof a === 'string' ? a : (a && (a.answer || a.text)) || '';
            const source = (a && a.source) || 'research';
            if (!text) return { did: 'idle', reason: 'the research endpoint returned nothing' };
            const f = SL.lesson(s, { topic: 'research:' + q.slice(0, 40), fact: text, source: 'research:' + source, confidence: 0.5 });
            return { did: 'research', question: q, fact: f ? f.fact : null };
        } catch (e) { return { did: 'error', reason: 'research failed: ' + e.message }; }
    };
    /* ---------------------------------------------------------------- the loop */
    SL.step = async (s, opts = {}) => {
        const pend = SL.pending(s, opts.roms || s.roms);
        if (pend.length) { s.status = 'scanning'; return Object.assign({ did: 'scan' }, SL.scan(s, pend[0])); }
        const r = await SL.researchStep(s);
        s.status = r.did === 'idle' ? 'idle' : 'running';
        return r;
    };
    SL.run = async (s, opts = {}) => {
        s.startedAt = new Date().toISOString(); s.stop = false; s.status = 'running';
        if (opts.mode) s.mode = opts.mode === 'online' ? 'online' : 'offline';
        if (opts.research !== undefined) s.research = opts.research;
        if (opts.roms) s.roms = opts.roms;
        const stopFile = opts.stopFile || null, fs = isNode ? node('fs') : null;
        const t0 = Date.now(); let steps = 0, last = null, idle = 0;
        while (!s.stop) {
            if (stopFile && fs && fs.existsSync(stopFile)) { s.status = 'stopped'; break; }
            if (opts.maxSteps && steps >= opts.maxSteps) { s.status = 'limit'; break; }
            if (opts.maxMs && Date.now() - t0 >= opts.maxMs) { s.status = 'limit'; break; }
            last = await SL.step(s, opts); steps++; s.steps++;
            if (last.did === 'idle') idle++; else idle = 0;
            if (opts.onStep) { try { opts.onStep(last, s); } catch (e) {} }
            SL.save(s);
            if (last.did === 'idle' && opts.stopWhenIdle) { s.status = 'idle'; break; }
            await sleep(last.did === 'idle' ? (opts.idleMs || 500) : (opts.intervalMs || 0));
        }
        if (s.stop) s.status = 'stopped';
        const session = { at: s.startedAt, endedAt: new Date().toISOString(), mode: s.mode, steps, status: s.status, facts: s.store.facts.length };
        s.store.sessions.push(session); SL.save(s);
        return { status: s.status, steps, facts: s.store.facts.length, session, last };
    };
    SL.requestStop = s => { s.stop = true; s.status = 'stopped'; return { ok: true, msg: 'Stop requested; the loop ends after the current step.' }; };
    SL.stopFileFor = (s, name) => isNode ? node('path').join(s.dir, name || '.learn-stop') : null;
    SL.requestStopFile = file => { if (!isNode) return { ok: false }; try { node('fs').mkdirSync(node('path').dirname(file), { recursive: true }); node('fs').writeFileSync(file, new Date().toISOString()); return { ok: true, msg: 'Stop file written: ' + file }; } catch (e) { return { ok: false, msg: e.message }; } };
    SL.clearStopFile = file => { if (isNode) { try { node('fs').unlinkSync(file); } catch (e) {} } return { ok: true }; };
    /* research over HTTP: the caller opts in by passing a URL; nothing is contacted otherwise */
    SL.httpResearch = (url, fetchFn) => {
        const f = fetchFn || (isNode ? globalThis.fetch : null);
        if (!/^https?:\/\//i.test(String(url || ''))) throw new Error('Research URL must be http(s).');
        if (typeof f !== 'function') throw new Error('No fetch available on this platform.');
        return async question => {
            const r = await f(url, { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify({ question }) });
            if (!r.ok) throw new Error('Research endpoint answered ' + r.status);
            const j = await r.json();
            return { answer: j.answer || j.text || '', source: j.source || url };
        };
    };
    if (isNode) module.exports = SL; else root.NRSelfLearn = SL;
})(typeof window !== 'undefined' ? window : globalThis);
