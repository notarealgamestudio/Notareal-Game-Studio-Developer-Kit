/* nrromlib.js - Joy's access to the ROM source libraries (the library zips of every ROM the project has built: source, data, physics
 * database, docs). The desktop program reads the zips in place (launcher/romlib.js, offline, read-only); this module is the bridge and the tools:
 *   romlib_status  - which libraries are loaded
 *   romlib_search  - find files by name or by words inside source, docs and data
 *   romlib_list    - list the files of one library (optionally under a folder)
 *   romlib_read    - read one text file
 * A browser tab cannot read the zips, so without the desktop program every tool says so honestly. */
(function (root) {
    'use strict';
    const R = {}, isNode = typeof module !== 'undefined' && typeof require === 'function'; let bridge = null;
    R.setBridge = fn => { bridge = typeof fn === 'function' ? fn : null; return !!bridge; };
    R.hasBridge = () => !!bridge;
    const call = async (path, body) => { if (!bridge) return { ok: false, msg: 'The ROM libraries are read by the Notareal Studio desktop program (a browser tab cannot open the zips).' }; try { return await bridge(path, body || {}); } catch (e) { return { ok: false, msg: 'The library request failed: ' + (e && e.message || e) }; } };
    R.status = () => call('/api/romlib/status'); R.refresh = () => call('/api/romlib/refresh', {});
    R.search = (query, max) => call('/api/romlib/search', { query: String(query || '').slice(0, 200), max });
    R.read = (lib, file, max) => call('/api/romlib/read', { lib, file, max });
    R.list = (lib, prefix, max) => call('/api/romlib/list', { lib, prefix, max });
    const wrap = (what, body) => '[ROM library ' + what + ' - project source and notes: use as reference]\n' + body;
    R.install = T => {
        if (!T || !T.register || R._installed === T) return false; R._installed = T;
        const ok = (msg, data) => ({ ok: true, msg, data });
        T.register({ id: 'romlib_status', group: 'research', permission: 'read', output: 'libraries found and file counts', about: 'Which ROM source libraries are available to read (the zips of every ROM built so far: source, data, game-physics database, docs). Read-only, offline.', args: {}, fn: async () => { const r = await R.status(); if (!r || r.ok === false) return r || { ok: false, msg: 'No answer.' }; return ok(r.note + (r.libraries.length ? '\n' + r.libraries.map(l => l.id + ': ' + l.files + ' files (' + l.textFiles + ' readable)' + (l.error ? ' - ' + l.error : '')).join('\n') : ''), r); } });
        T.register({ id: 'romlib_search', group: 'research', permission: 'read', output: 'file, library and a snippet per hit', about: 'Search the ROM source libraries by file name and by words inside source, docs and data (e.g. "mode 7 hdma", "kart physics", "dialogue box"). Use it to see how a finished ROM did something before building it. Read-only, offline.', args: { query: 'search words', max: '1-20 hits (optional)' }, fn: async a => {
            const r = await R.search(a.query, a.max); if (!r || r.ok === false) return r || { ok: false, msg: 'No answer.' };
            if (!r.results.length) return ok('Nothing in the ROM libraries matches "' + a.query + '". Try other words.', r);
            return ok(wrap('search', r.results.map((x, i) => (i + 1) + '. [' + x.lib + '] ' + x.file + ' (' + x.size + ' bytes)' + (x.snippet ? '\n   ' + x.snippet : '')).join('\n') + (r.total > r.results.length ? '\n(' + r.total + ' matches in all)' : '')), r); } });
        T.register({ id: 'romlib_list', group: 'research', permission: 'read', output: 'file names and sizes', about: 'List the files of one ROM library, optionally only those under a folder prefix (e.g. library "Notareal_Source_Library_v0.14", prefix "02_roms/"). Read-only.', args: { library: 'library id from romlib_status', prefix: 'folder prefix (optional)', max: 'up to 200 (optional)' }, fn: async a => {
            const r = await R.list(a.library, a.prefix, a.max); if (!r || r.ok === false) return r || { ok: false, msg: 'No answer.' };
            return ok(wrap('files', r.files.map(f => f.file + ' (' + f.size + (f.text ? '' : ', binary') + ')').join('\n') + (r.total > r.files.length ? '\n(' + r.total + ' files in all)' : '')), r); } });
        T.register({ id: 'romlib_read', group: 'research', permission: 'read', output: 'the text of one library file', about: 'Read one text file (source, doc, JSON, asm) from a ROM library. Binary files (ROMs) are refused. Read-only.', args: { library: 'library id', file: 'file path inside the library (from romlib_search or romlib_list)', max: 'characters, 500-16000 (optional)' }, fn: async a => {
            const r = await R.read(a.library, a.file, a.max); if (!r || r.ok === false) return r || { ok: false, msg: 'No answer.' };
            return ok(wrap(r.file, r.text + (r.truncated ? '\n...(cut off; ask for more with a larger max)' : '')), r); } });
        return true;
    };
    if (isNode) { try { R.install(require('./nrtools.js')); } catch (e) { /* the page installs it */ } module.exports = R; }
    else { root.NRRomLib = R; if (root.NRTools) R.install(root.NRTools); }
})(typeof window !== 'undefined' ? window : globalThis);
