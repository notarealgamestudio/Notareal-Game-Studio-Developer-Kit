/* nrcreativetools.js - the assistant tools for the parts of the studio that had no tool yet: the cutscene builder,
 * the built-in console bench, characters, per-level audio and a project-wide search. They change the open project
 * exactly like the tabs do; nothing here writes a second copy of the data.
 *
 *   NRCreative.ids()      -> ['cutscene_list', ...]
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const req = m => { try { return isNode ? require(m) : null; } catch (e) { return null; } };
    const C = {}, Tools = () => isNode ? req('./nrtools.js') : root.NRTools;
    const Scene = () => isNode ? req('./nrcutscene.js') : root.NRCutscene;
    const Con = () => isNode ? req('./nrconsole.js') : root.NRConsole;
    const PUB = [];
    const ok = (msg, data) => ({ ok: true, msg: msg, data: data }), no = msg => ({ ok: false, msg: msg });
    const dirty = c => c.hooks && c.hooks.markDirty && c.hooks.markDirty();
    const P = c => c.P ? c.P() : null;
    const def = (id, about, args, fn) => {
        C[id] = fn; PUB.push(id);
        const T = Tools(); if (T && T.register) T.register({ id: id, about: about, args: args, fn: fn, permission: 'workspace', output: 'a message and the data it changed', group: 'studio' });
    };

    /* ---------------------------------------------------------------- cutscene builder */
    def('cutscene_list', 'List the project’s cutscenes (world, characters, text, music, cue, where it plays) so you can edit one.', {}, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const S = Scene().scenes(p);
        return ok(S.length ? S.map((s, i) => (i + 1) + '. ' + (s.title || 'Scene') + ' [' + s.when + (s.when === 'level' ? ' ' + ((s.level | 0) + 1) : '') + '] in ' + s.world + ' - ' + (s.cast || []).join(', ') + ' - "' + String(s.text || '').slice(0, 40) + '"' + (s.music != null ? ' - song ' + (s.music + 1) : '') + (s.sfx ? ' - cue ' + s.sfx : '')).join('\n') : 'No cutscenes yet: use cutscene_add.', S);
    });
    def('cutscene_add', 'Add a cutscene. Pick a world id from cutscene_worlds (or leave it and the first world is used), characters by name, the line and an optional music track and sound cue. Then cutscene_apply puts the scenes into the timeline.', { title: 'scene title', text: 'what is said', speaker: 'who says it (a character name)', cast: 'comma separated character names in the shot', world: 'world id (optional)', when: 'intro|level|ending', level: 'for when=level: which world, 1 = first', music: 'music track number (1 = first)', sfx: 'sound cue name (coin, hurt, jump, goal...)' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const Sc = Scene(), worlds = Sc.worlds(p), cast = Sc.cast(p);
        const w = (a.world && worlds.find(x => x.id === a.world)) || worlds[0];
        if (!w) return no('This project has no world (level, map or engine) to stand a scene in yet.');
        const names = String(a.cast || '').split(',').map(x => x.trim()).filter(x => x && cast.some(k => k.name === x)).slice(0, 3);
        const s = Sc.scene(p, {
            title: String(a.title || 'Scene'), text: String(a.text || ''), speaker: a.speaker || names[0] || '', cast: names,
            world: w.id, engine: w.engine, when: /^(intro|level|ending)$/.test(String(a.when)) ? a.when : 'intro',
            level: Math.max(0, (+a.level || 1) - 1), music: a.music == null || a.music === '' ? null : Math.max(0, (+a.music || 1) - 1), sfx: a.sfx || ''
        });
        p.cutscenes = Sc.scenes(p); p.cutscenes.push(s); dirty(c);
        return ok('Added the cutscene "' + s.title + '" in ' + w.name + ' with ' + (s.cast.join(', ') || 'no characters') + '. Use cutscene_apply to put the scenes into the timeline.', { scene: s, worlds: worlds.length });
    });
    def('cutscene_set', 'Change one field of cutscene N (1 = first): title, text, speaker, cast, world, when, level, music, sfx, shot, transition, dur. cast is a comma separated list; music 0 clears it.', { index: 'scene number, 1 = first', field: 'title|text|speaker|cast|world|when|level|music|sfx|shot|transition|dur', value: 'new value' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const Sc = Scene(), list = Sc.scenes(p), i = Math.max(0, (+a.index || 1) - 1), s = list[i];
        if (!s) return no('There is no cutscene ' + a.index + ' (there are ' + list.length + ').');
        const f = String(a.field || ''), v = a.value;
        if (f === 'cast') s.cast = String(v || '').split(',').map(x => x.trim()).filter(Boolean).slice(0, 3);
        else if (f === 'world') { const w = Sc.worlds(p).find(x => x.id === v); if (!w) return no('No world "' + v + '". Worlds: ' + Sc.worlds(p).map(x => x.id).join(', ')); s.world = w.id; s.engine = w.engine; }
        else if (f === 'music') s.music = (v === '' || v == null || +v === 0) ? null : Math.max(0, +v - 1);
        else if (f === 'level') s.level = Math.max(0, (+v || 1) - 1);
        else if (f === 'dur') s.dur = Math.max(30, Math.round((+v || 5) * 60));
        else if (['title', 'text', 'speaker', 'when', 'sfx', 'shot', 'transition'].includes(f)) s[f] = String(v == null ? '' : v);
        else return no('Fields: title, text, speaker, cast, world, when, level, music, sfx, shot, transition, dur.');
        Sc.save(p, list); dirty(c);
        return ok('Cutscene ' + (i + 1) + ': ' + f + ' set.', { scene: s });
    });
    def('cutscene_apply', 'Put the project’s cutscenes into the Timeline in intro / before-each-world / ending order (it replaces only the scenes it made).', {}, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const tl = Scene().applyTimeline(p), n = tl.filter(s => (s.type === 'cutscene' || s.type === 'dialogue') && s.scene).length;
        if (c.hooks && c.hooks.markDirty) p.tlTouched = true;
        dirty(c);
        return ok(n + ' scene' + (n === 1 ? '' : 's') + ' in the timeline now.', { steps: n });
    });
    def('cutscene_worlds', 'List every world a cutscene can be set in (all engines) and every character that can stand in one.', {}, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const Sc = Scene(), W = Sc.worlds(p), K = Sc.cast(p);
        return ok(W.length + ' worlds and ' + K.length + ' characters.', { worlds: W.map(w => ({ id: w.id, name: w.name, engine: w.engine })), cast: K.map(x => x.name) });
    });

    /* ---------------------------------------------------------------- characters and audio */
    def('character_list', 'List the shared cast with the numbers the engines draw from (skin, hair, top, pants, role).', {}, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const K = (p.cast || []).map((x, i) => ({ i: i, name: x.name, role: x.role || '', skin: x.skin, hair: x.hair, top: x.top, pants: x.pants }));
        return ok(K.length ? K.map(x => (x.i + 1) + '. ' + x.name + (x.role ? ' (' + x.role + ')' : '') + ' skin ' + x.skin + ' hair ' + x.hair + ' top ' + x.top + ' pants ' + x.pants).join('\n') : 'No cast yet: use Templates or start an engine kit.', K);
    });
    def('character_set', 'Change a cast member: skin, hair, top, pants (0-7/0-9 as the editor shows them), name, role (hero|ally|boss|npc). The 2D hero sprite is not changed by this.', { name: 'current character name', field: 'skin|hair|top|pants|name|role', value: 'new value' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const m = (p.cast || []).find(x => x.name === a.name) || (p.cast || [])[(+a.name || 1) - 1];
        if (!m) return no('No character called "' + a.name + '". Cast: ' + (p.cast || []).map(x => x.name).join(', '));
        const f = String(a.field || ''), v = a.value;
        if (['skin', 'hair', 'top', 'pants', 'hairc', 'boots', 'eyes', 'beard'].includes(f)) m[f] = Math.max(0, Math.min(9, +v || 0));
        else if (f === 'name') m.name = String(v || '').slice(0, 15);
        else if (f === 'role') m.role = ['hero', 'ally', 'boss', 'npc'].includes(v) ? v : m.role;
        else return no('Fields: skin, hair, top, pants, name, role.');
        dirty(c);
        return ok(m.name + ': ' + f + ' = ' + m[f], { character: m });
    });
    def('audio_list', 'Show the audio of every level, map and cutscene: which song and which sound cue each one plays.', {}, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const L = Scene().levelAudio(p), S = Scene().scenes(p), songs = (p.songs || []).map((s, i) => (i + 1) + '. ' + (s.name || s.style || 'Song'));
        return ok([L.length + ' levels/maps, ' + S.length + ' cutscenes, ' + (p.songs || []).length + ' songs.',
            ...L.map(x => (x.kind === 'level' ? 'Level ' + (x.index + 1) : 'Map ' + x.name) + ': song ' + ((x.song | 0) + 1) + (x.sfx ? ', cue ' + x.sfx : '')),
            ...S.map((s, i) => 'Scene ' + (i + 1) + ' (' + (s.title || '') + '): ' + (s.music == null ? 'no music' : 'song ' + (s.music + 1)) + (s.sfx ? ', cue ' + s.sfx : ''))].join('\n'),
            { levels: L.map(x => ({ kind: x.kind, index: x.index, name: x.name, song: x.song, sfx: x.sfx })), songs: songs });
    });
    def('audio_set', 'Set the music or the sound cue of a level, a map or a cutscene. target is "level:1", "map:<id>" or "scene:2"; music is a track number (0 = no music), sfx is a cue name (empty = none).', { target: 'level:1 | map:id | scene:2', music: 'track number (0 = none)', sfx: 'cue name or empty' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const [kind, id] = String(a.target || '').split(':'), out = [];
        if (kind === 'level') {
            const L = (p.levels || [])[(+id || 1) - 1]; if (!L) return no('There is no level ' + id + '.');
            if (a.music != null) { L.song = Math.max(0, (+a.music || 0) - (a.music > 0 ? 1 : 0)); out.push('song ' + (L.song + 1)); }
            if (a.sfx != null) { L.sfx = String(a.sfx); out.push('cue ' + (L.sfx || 'none')); }
        } else if (kind === 'map') {
            const m = ((p.world && p.world.maps) || []).find(x => x.id === id); if (!m) return no('There is no map "' + id + '".');
            if (a.music != null) { m.song = Math.max(0, (+a.music || 0) - (a.music > 0 ? 1 : 0)); out.push('song ' + (m.song + 1)); }
            if (a.sfx != null) { m.sfx = String(a.sfx); out.push('cue ' + (m.sfx || 'none')); }
        } else if (kind === 'scene') {
            const S = Scene().scenes(p), s = S[(+id || 1) - 1]; if (!s) return no('There is no cutscene ' + id + '.');
            if (a.music != null) { s.music = (+a.music || 0) === 0 ? null : Math.max(0, +a.music - 1); out.push('music ' + (s.music == null ? 'none' : s.music + 1)); }
            if (a.sfx != null) { s.sfx = String(a.sfx); out.push('cue ' + (s.sfx || 'none')); }
            Scene().save(p, S);
        } else return no('Targets: level:1, map:<id>, scene:2.');
        dirty(c);
        return ok(String(a.target) + ': ' + out.join(', '));
    });

    /* ---------------------------------------------------------------- project search */
    def('project_search', 'Search the whole open project for a word or number (titles, text, characters, levels, designs, timeline) and get the path of every match, so you can find what to change.', { query: 'what to look for' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const q = String(a.query || '').toLowerCase(); if (!q) return no('Give a word to search for.');
        const hits = [];
        const walk = (v, path) => {
            if (hits.length > 60 || v == null) return;
            if (typeof v === 'string' || typeof v === 'number' || typeof v === 'boolean') { if (String(v).toLowerCase().includes(q)) hits.push({ path: path, value: String(v).slice(0, 80) }); return; }
            if (typeof v !== 'object') return;
            if (Array.isArray(v)) { v.slice(0, 400).forEach((x, i) => walk(x, path + '[' + i + ']')); return; }
            Object.keys(v).slice(0, 400).forEach(k => { if (k.toLowerCase().includes(q)) hits.push({ path: path + '.' + k, value: '(key)' }); walk(v[k], path ? path + '.' + k : k); });
        };
        walk(p, '');
        return ok(hits.length ? hits.length + ' match(es):\n' + hits.slice(0, 30).map(h => h.path + ' = ' + h.value).join('\n') : 'Nothing in the project matches "' + a.query + '".', hits);
    });

    def('project_replace', 'Replace a word everywhere in the open project (titles, text, characters, dialogue, menus, designs) in one step, and say how many places changed. Use project_search first to see them.', { query: 'the text to replace (case sensitive)', replacement: 'the new text' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const q = String(a.query == null ? '' : a.query), r = String(a.replacement == null ? '' : a.replacement);
        if (!q) return no('Give the text to replace.');
        let n = 0; const at = [];
        const walk = (v, path, key) => {
            if (v == null) return;
            if (typeof v === 'string') {
                if (v.includes(q)) { const nv = v.split(q).join(r); n++; if (at.length < 40) at.push(path); if (key) v = nv; return; }
                return;
            }
            if (Array.isArray(v)) { v.forEach((x, i) => { if (typeof x === 'string' && x.includes(q)) { v[i] = x.split(q).join(r); n++; if (at.length < 40) at.push(path + '[' + i + ']'); } else walk(x, path + '[' + i + ']', null); }); return; }
            if (typeof v !== 'object') return;
            Object.keys(v).forEach(k => {
                if (typeof v[k] === 'string') { if (v[k].includes(q)) { v[k] = v[k].split(q).join(r); n++; if (at.length < 40) at.push((path ? path + '.' : '') + k); } }
                else walk(v[k], (path ? path + '.' : '') + k, null);
            });
        };
        walk(p, '', null);
        if (!n) return no('"' + q + '" does not appear in the project.');
        dirty(c);
        return ok(n + ' place(s) changed from "' + q + '" to "' + r + '".', { changed: n, at: at });
    });
    /* ---------------------------------------------------------------- console bench */
    def('console_list', 'List every console with the console bench: screen size, the file it exports, the pad mapping and what the built-in bench can do (play, input, frame step, save states, scripted runs, hand-off to an installed emulator).', {}, () => {
        const K = Con(); if (!K) return no('The console bench is not loaded here.');
        const rows = K.list();
        return ok(rows.length + ' consoles:\n' + rows.map(c => c.id + ' - ' + c.name + ' (' + c.screen[0] + 'x' + c.screen[1] + ') ' + c.file + ' - ' + (c.playable ? 'bench ready' : 'bench unavailable')).join('\n'), rows);
    });
    def('console_boot', 'Boot-check the open game for a console in the built-in bench: engine, console fit and (when a built ROM is given) the ROM header, checksums and sections. Use it before claiming a build is good.', { console: 'ds|snes|gba|gb|gbc|nes|n64|psx|pc|xbox', rom: 'optional path to the built ROM (desktop) or base64 data' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const K = Con(); if (!K) return no('The console bench is not loaded here.');
        const b = K.open(p, String(a.console || p.console || 'pc'), { seed: 7 });
        let bytes = null;
        if (a.rom) {
            if (isNode && /^[\w./\\:-]+$/.test(String(a.rom)) && !/^[A-Za-z0-9+/=]{40,}$/.test(String(a.rom))) { try { bytes = require('fs').readFileSync(String(a.rom)); } catch (e) { return no('Could not read ' + a.rom + ': ' + e.message); } }
            else { try { bytes = new Uint8Array(Buffer.from(String(a.rom), 'base64')); } catch (e) { return no('That ROM data could not be read.'); } }
        }
        const r = b.boot(bytes);
        return r.ok ? ok(r.lines.join('\n'), r) : no('Boot problems: ' + r.errors.join(' ') + '\n' + r.lines.join('\n'));
    });
    def('console_run', 'Play the open game on the built-in console bench for N frames with scripted input and report the state (score, lives, win or lose, position). Input format: "0-120:RIGHT,200-260:Z". This is how you test gameplay on any console.', { console: 'console id', frames: 'frames to play (default 600)', keys: 'held keys, e.g. "0-120:RIGHT,200-300:Z"', level: 'optional level number' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const K = Con(); if (!K) return no('The console bench is not loaded here.');
        const b = K.open(p, String(a.console || p.console || 'pc'), { seed: 7 });
        const r = b.runScript({ frames: +a.frames || 600, keys: String(a.keys || '') });
        const st = r.state || {};
        return ok('Played ' + r.frames + ' frames on ' + b.console.name + ': ' + JSON.stringify(st), { state: st, frames: r.frames, errors: b.errors });
    });
    def('console_state', 'Save or load a bench state so a test can be paused and resumed: action "save" returns a JSON string, action "load" with that string puts the bench back. Use it to test a hard section from the same frame every time.', { console: 'console id', action: 'save|load', state: 'the JSON from save (for load)' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const K = Con(); if (!K) return no('The console bench is not loaded here.');
        const b = K.open(p, String(a.console || p.console || 'pc'), { seed: 7 });
        if (String(a.action || 'save') === 'save') { b.run(60, {}); return ok('Saved the bench state.', { state: b.save() }); }
        if (!a.state) return no('Give the state to load.');
        return b.load(String(a.state)) ? ok('Bench state loaded.') : no('That state could not be loaded.');
    });
    def('console_playtest', 'Auto-playtest the open game on the console bench: a built-in bot runs right, jumps at walls and gaps, and reports whether the level can be finished (goal reached / stuck / out of time), with deaths and how far it got. This is the "is this level completable?" check, on any console.', { console: 'console id', frames: 'frames to allow (default 3600)' }, (a, c) => {
        const p = P(c); if (!p) return no('No game open.');
        const K = Con(); if (!K) return no('The console bench is not loaded here.');
        const b = K.open(p, String(a.console || p.console || 'pc'), { seed: 7 });
        const r = b.playtest({ frames: +a.frames || 3600 });
        if (!r.ok) return no(r.why);
        return ok('Auto-playtest (' + b.console.name + '): ' + (r.goal ? 'the level can be finished' : 'NOT finished - ' + r.reached) + ' after ' + r.frames + ' frames, ' + r.deaths + ' death(s), reached x=' + r.maxX + ' (start ' + r.startX + '). ' + r.why, r);
    });
    def('console_handoff', 'Open an exported file in the emulator installed on this computer (hardware-accurate play). Says exactly what to install when there is none; the built-in bench still plays the game.', { console: 'console id', file: 'path to the exported file' }, (a, c) => {
        const K = Con(); if (!K) return no('The console bench is not loaded here.');
        const b = K.open(P(c) || {}, String(a.console || 'pc'));
        const r = b.handOff(a.file);
        return r.ok ? ok(r.msg) : no(r.msg);
    });

    C.ids = () => PUB.slice();
    if (typeof module !== 'undefined') module.exports = C; else root.NRCreative = C;
})(typeof window !== 'undefined' ? window : globalThis);
