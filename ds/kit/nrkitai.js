/* nrkitai.js - the engine-kit and game-plan tools for the assistant.
 *
 * These are the same operations the Engine kits tab exposes (open a starter, edit its text, swap a sprite / tile sheet /
 * background, complete the plan, rebuild its timeline, prerender a screen), registered in nrtools.js so the AI can call
 * exactly what the buttons can. Nothing here writes a parallel copy of the data: every tool changes the open project.
 *
 *   NRKitAI.ids()          -> the tool ids this module adds
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Kit = () => isNode ? require('./nrenginekit.js') : root.NREngineKit;
    const Plan = () => isNode ? require('./nrplan.js') : root.NRPlan;
    const Tl = () => isNode ? require('./nrtimeline.js') : root.NRTimeline;
    const Tools = () => isNode ? require('./nrtools.js') : root.NRTools;
    const A = {};
    const ok = (msg, data) => ({ ok: true, msg, data }), no = msg => ({ ok: false, msg });
    const dirty = c => c.hooks && c.hooks.markDirty && c.hooks.markDirty();
    const lib = () => { const L = isNode ? require('../library/library.json') : root.LIB; return L || {}; };
    const assetId = (cat, id) => {
        /* 'grass' -> lib:tiles/grass.png, 'sky_city_day' -> lib:assetpack/sky/city_day.png */
        const L = lib();
        const arr = cat === 'tileset' ? L.tilesets : cat === 'background' ? L.backgrounds : ((L.assetpack || {})[cat] || []);
        const e = (arr || []).find(x => x.id === id || x.name === id); return e ? 'lib:' + e.png : null;
    };
    const PUB = [];
    const def = (id, about, args, fn, permission) => { A[id] = fn; PUB.push(id);
        const T = Tools(); if (T && T.register) T.register({ id, about, args, fn, permission: permission || 'workspace', output: 'a message and the data it changed', group: 'engine kit' }); };

    def('list_engine_kits', 'List every engine the studio carries with its starter: id, console, what it makes, the file it exports and what can be edited in it. Use open_engine_kit with one of these ids.', {}, () => {
        const K = Kit(); const rows = K.list().map(k => k.id + ' (' + k.console + '): ' + k.name + ' - ' + k.makes);
        return ok(K.list().length + ' engine kits:\n' + rows.join('\n'), K.list());
    }, 'read');
    def('open_engine_kit', 'Open the finished starter game for an engine (replaces the open game). Every starter already has a title screen, its own gameplay, credits, music, sounds and (on the DS) a banner and bottom screen. Example ids: ds_side2d, snes_kart, ds_wrestling, n64_wrestling64, ds_sigil, ds_world3d, mini_gb, pc.', { id: 'engine kit id (see list_engine_kits)', title: 'game title (optional)', seed: 'number (optional)' }, (a, c) => {
        const K = Kit(); if (!K.get(String(a.id))) return no('There is no engine kit called "' + a.id + '". Ids: ' + K.ids().join(', '));
        const P = K.start(String(a.id), { title: a.title, seed: +a.seed || 7 });
        if (c.hooks && c.hooks.setProject) c.hooks.setProject(P); else if (c.setProject) c.setProject(P);
        dirty(c);
        return ok('Opened the ' + K.get(String(a.id)).name + ' starter called "' + P.meta.title + '" (' + (P.levels || []).length + ' levels, ' + (P.timeline || []).length + ' timeline steps).', { engine: a.id, title: P.meta.title });
    });
    def('kit_texts', 'List every string the player will read in the open game, with the path that owns it (title, level names, cutscenes, dialogue, Moonlight Holler lines). Pass the path to kit_set_text.', {}, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const t = Kit().texts(P);
        return ok(t.length + ' strings:\n' + t.slice(0, 40).map(x => x.path.join('.') + ' = ' + JSON.stringify(x.value).slice(0, 60)).join('\n') + (t.length > 40 ? '\n(and ' + (t.length - 40) + ' more)' : ''), t);
    }, 'read');
    def('kit_set_text', 'Change one string of the open game by the path kit_texts gave you (e.g. "meta.title", "levels.0.name", "cutscenes.0.text", "mh.dialog.daisy.0.0").', { path: 'dotted path from kit_texts', value: 'new text' }, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const path = String(a.path || '').replace(/\[(\d+)\]/g, '.$1').split('.').filter(x => x !== '');
        const K = Kit(), found = K.texts(P).find(t => t.path.join('.') === path.join('.'));
        if (!found) return no('There is no string at "' + a.path + '". Use kit_texts to see them.');
        const old = found.value; K.setText(P, found.path, a.value); dirty(c);
        return ok('"' + old.slice(0, 40) + '" is now "' + String(a.value).slice(0, 40) + '".', { path: found.path, old, value: a.value });
    });
    def('kit_sprites', 'List the sprites of the open game with what each one does and its size/animation, so you can swap one with kit_set_sprite.', {}, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const s = Kit().spriteRoles(P);
        return ok(s.map(x => x.key + ' (' + x.label + '): ' + x.w + 'x' + x.h + ', ' + x.frames + ' frames').join('\n'), s);
    }, 'read');
    def('kit_set_sprite', 'Give a sprite slot of the open game a different image: either a library sprite id (see list in the Characters / Animal library) or any image already used in the project (its ref, e.g. "lib:sprites/hero_kid.png"). The slot name comes from kit_sprites.', { key: 'sprite slot (hero, walker, coin...)', sprite: 'library sprite id', ref: 'or an image ref (lib:...)' }, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); if (!P.sprites || !P.sprites[String(a.key)]) return no('This game has no sprite called "' + a.key + '". Slots: ' + Object.keys(P.sprites || {}).join(', '));
        const L = lib(), e = (L.sprites || []).find(x => x.id === a.sprite || x.name === a.sprite), ref = a.ref || (e ? 'lib:' + e.png : null);
        if (!ref) return no('Give a library sprite id or an image ref.');
        P.sprites[String(a.key)] = Object.assign({}, P.sprites[String(a.key)], e ? { image: ref, w: e.w, h: e.h, frames: e.frames } : { image: ref });
        dirty(c); return ok('Sprite "' + a.key + '" now uses ' + ref + '.', { key: a.key, ref });
    });
    def('kit_textures', 'List the textures of the open game (tile sheet for 2D, sky / ground / wall for 3D) with their size and colour depth, so you can set one with kit_set_texture.', {}, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.');
        return ok(Kit().textures(P).map(t => t.slot + ' (' + t.label + '): ' + t.w + 'x' + t.h + ', ' + t.bpp + 'bpp, ' + (t.present ? 'set' : 'not set')).join('\n'), Kit().textures(P));
    }, 'read');
    def('kit_set_texture', 'Set a texture of the open game: a library tile sheet id (tileset), or a library land/sky id for the 3D slots (assets.sky, assets.land, assets.wall).', { slot: 'tileset | assets.sky | assets.land | assets.wall', id: 'library id, e.g. grass, city, sky_city_day' }, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const slot = String(a.slot), ref = assetId(slot === 'tileset' ? 'tileset' : slot.split('.')[1] === 'wall' ? 'land' : slot.split('.')[1], String(a.id));
        if (!ref) return no('The library has nothing called "' + a.id + '" for ' + slot + '. Use kit_textures to see the slots and the Asset library tab for the ids.');
        if (slot === 'tileset') { P.tileset = Object.assign({}, P.tileset, { image: ref }); }
        else { P.assets = P.assets || {}; P.assets[slot.split('.')[1]] = ref; }
        dirty(c); return ok(slot + ' is now ' + ref + '.', { slot, ref });
    });
    def('kit_backgrounds', 'List the backgrounds of the open game (the 2D backdrop and the 3D skyline) so you can set one with kit_set_background.', {}, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.');
        return ok(Kit().backgrounds(P).map(b => b.slot + ': ' + (b.ref || 'none') + ' (' + b.w + 'x' + b.h + ')').join('\n'), Kit().backgrounds(P));
    }, 'read');
    def('kit_set_background', 'Set the 2D backdrop of the open game from the library (e.g. hills, city, space) or the 3D skyline (slot "assets.sky", e.g. sky_city_day).', { slot: 'background | assets.sky', id: 'library id' }, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const slot = String(a.slot || 'background'), ref = assetId(slot === 'background' ? 'background' : 'sky', String(a.id));
        if (!ref) return no('The library has no art called "' + a.id + '" for ' + slot + '. Use kit_backgrounds / the Asset library tab.');
        if (slot === 'background') P.background = ref; else { P.assets = P.assets || {}; P.assets.sky = ref; }
        dirty(c); return ok(slot + ' is now ' + ref + '.', { slot, ref });
    });
    def('kit_plan_check', 'Check the open game against the full game plan for its engine (title screen, gameplay, credits, music, sounds, DS banner and bottom screen, cast, art, editors, timeline validity, prerender) plus that engine\'s own capabilities. Says done / partial / missing per item.', {}, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const K = Kit(), kit = K.get(P.kit && P.kit.engine) || K.get(a.engine || '');
        if (!kit) return no('This game was not started from an engine kit, so its engine is unknown. Open one with open_engine_kit.');
        const r = Plan().audit(P, kit), line = i => (i.status === 'done' ? 'OK ' : i.status === 'partial' ? 'PART ' : i.status === 'na' ? '- ' : 'MISSING ') + i.label + (i.note ? ' (' + i.note + ')' : '');
        const head = r.missing ? no('Missing: ' + r.items.filter(i => i.status === 'missing').map(i => i.label).join('; '))
            : ok(`${r.done} done, ${r.partial} partial, ${r.missing} missing, ${r.na} not on this console.`);
        return Object.assign(head, { data: r, detail: r.items.map(line).concat(r.caps.map(line)).join('\n') });
    }, 'read');
    def('kit_plan_complete', 'Fill in whatever the game plan is missing for the open game (title step, credits, DS banner and bottom-screen buttons, shared cast, library art, and the engine\'s own content: cutscenes, skate park, minigame design, kart track, fighting ring).', {}, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const K = Kit(), kit = K.get(P.kit && P.kit.engine);
        if (!kit) return no('Open an engine kit first (open_engine_kit).');
        const r = Plan().complete(P, kit); dirty(c);
        return ok(r.filled.length ? 'Added: ' + r.filled.join(', ') + '.' + (r.problems.length ? ' ' + r.problems.join(' ') : '') : 'The plan was already complete.' + (r.problems.length ? ' ' + r.problems.join(' ') : ''), r);
    });
    def('kit_timeline_rebuild', 'Rebuild the open game\'s timeline for its engine from what the game now contains (levels, maps, the arcade mode, the music project), keeping the engine\'s own steps. Use after adding or removing levels.', {}, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const K = Kit(), kit = K.get(P.kit && P.kit.engine);
        P.timeline = Tl().forProject(P, kit ? kit.engine : undefined); dirty(c);
        return ok('Timeline rebuilt: ' + P.timeline.length + ' steps (' + P.timeline.map(s => s.type).join(', ') + ').', { steps: P.timeline.length });
    });
    def('kit_prerender', 'Render the open game\'s opening screen at the engine\'s own resolution and return it as a PNG (base64) plus the title card. Works without a browser; the same renderer the tests use.', { kind: 'screen | card | sheet (default screen)' }, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const K = Kit(), kind = String(a.kind || 'screen');
        const r = kind === 'card' ? K.card(P) : kind === 'sheet' ? K.sheet(P) : K.prerender(P);
        const b64 = fromBytes(r.png);
        return ok(`Prerendered the ${kind} at ${r.w}x${r.h} (${Math.round(r.png.length / 1024)} KB PNG).`, { w: r.w, h: r.h, kind, pngBase64: b64, dataUrl: 'data:image/png;base64,' + b64 });
    }, 'read');

    const Mem = () => isNode ? require('./nrmemory.js') : root.NRMemory;
    def('project_memory', 'Read the structured summary of the open game: engine, console, what it contains, 3D models, the checklist (done / next / blocked), known issues and the notes kept in the project. Read it before planning work.', {}, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); const m = Mem().summarize(P); return ok(Mem().text(P), m);
    }, 'read');
    const PR = () => isNode ? require('./nrplanread.js') : root.NRPlanRead;
    def('plan_status', 'Read the shared work plan the agents and the owner use: how many work packages are done, what is in progress, the next ready work package and what it is done when, what needs the owner, and the last session report. Use it to say what is next for the studio itself (not for the open game; that is project_memory).', {}, (a, c) => {
        const R = PR(), s = R && R.summary(); if (!s) return no('The shared plan is not available here (docs/plan/tasks.json and docs/SESSION_LOG.md were not found).'); return ok(R.text(), { counts: s.counts, next: s.next && s.next.id, doing: s.doing.map(t => t.id), ready: s.ready.map(t => t.id), owner: s.owner.map(t => t.id), lastReport: s.last && s.last.title });
    }, 'read');
    const RL = () => isNode ? require('./nrroles.js') : root.NRRoles;
    def('role_list', 'List Joy roles (Director, Designer, Art, Story, Builder, Sound, QA): what each is for and which tools it may use. Reading is allowed in every role; only changes are limited.', {}, (a, c) => {
        const R = RL(), P = c.P(), cur = (P && P.nr && P.nr.role) || 'none'; return ok('Roles: ' + R.ids().map(i => R.ROLES[i].name + ' - ' + R.ROLES[i].about).join(' | ') + '. Current: ' + cur + '.', { current: cur, roles: R.ids() });
    }, 'read');
    def('role_set', 'Work in a role so only that role\'s tools can change the game (director or none = no limits). Roles: director, designer, art, story, builder, sound, qa.', { role: 'role id, or none' }, (a, c) => {
        const R = RL(), P = c.P(); if (!P) return no('No game open.'); const id = String(a.role || 'none').toLowerCase();
        if (id === 'none') { if (P.nr) delete P.nr.role; return ok('No role: all tools are available.'); }
        const r = R.get(id); if (!r) return no('There is no role called ' + id + '. Roles: ' + R.ids().join(', ') + '.');
        P.nr = P.nr || { schema: 1 }; P.nr.role = id; return ok('Now working as ' + r.name + '. ' + r.instructions);
    }, 'workspace');
    const IN = () => isNode ? require('./nrinspire.js') : root.NRInspire;
    def('inspiration_check', 'Hold a character to the owner\'s own look while borrowing ideas from an inspiration. Give inspiredBy, borrow (ideas to borrow: premise, personality, moveset, mood...), and the owner\'s look: name, palette (hex list), face, emblem, tail, ears; plus the reference\'s refPalette/refTail/refEars/refEmblem/refName if known. Reports what is still too close or missing. Never invents the name or look for the owner.', { inspiredBy: 'who or what inspired it', borrow: 'list of ideas borrowed', name: 'owner\'s name for the character', palette: 'hex colours', face: 'face description', emblem: 'emblem', tail: 'tail shape', ears: 'ear shape', refPalette: 'hex colours of the inspiration', refTail: 'inspiration tail', refEars: 'inspiration ears', refEmblem: 'inspiration emblem', refName: 'inspiration name' }, (a, c) => {
        const I = IN(), d = I.make(a), r = I.check(d); return ok(I.text(d), { ok: r.ok, problems: r.problems, score: r.score });
    }, 'read');
    def('project_note_add', 'Keep a short note in the project (a decision, a rule, something to remember). The person can read and remove notes in the studio.', { text: 'the note, up to 300 characters' }, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); try { const n = Mem().addNote(P, a.text); dirty(c); return ok('Noted (' + n + ' in this project).'); } catch (e) { return no(e.message); }
    });
    def('project_note_remove', 'Remove one of the project notes by its number (1 is the first).', { number: 'note number, starting at 1' }, (a, c) => {
        const P = c.P(); if (!P) return no('No game open.'); try { const r = Mem().removeNote(P, (+a.number || 0) - 1); dirty(c); return ok('Removed the note: ' + r.text); } catch (e) { return no(e.message); }
    });

    def('undo_last_change', 'Put the project back to how it was before the last broad or destructive change (up to 5 are kept while the studio is open). Say what is being undone first.', {}, (a, c) => Tools().undo(c));
    function fromBytes(u8) { if (isNode) return Buffer.from(u8).toString('base64'); let s = ''; for (let i = 0; i < u8.length; i += 0x8000) s += String.fromCharCode.apply(null, u8.subarray(i, i + 0x8000)); return btoa(s); }
    A.ids = () => PUB.slice();
    if (typeof module !== 'undefined') module.exports = A; else root.NRKitAI = A;
})(typeof window !== 'undefined' ? window : globalThis);
