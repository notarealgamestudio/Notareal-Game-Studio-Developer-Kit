/* nrbuild.js - the studio's shared build/export layer.
 *
 * Godot's export workflow is: an export preset per target, build settings, a preflight check, a build log and a
 * one-click export. The studio already knows how to pack a game into every engine; this module is the one place
 * that describes the presets and checks them before bytes are made. It is deliberately free of the DOM and of the
 * console exporters, so the editor, the assistant and the tests all read the same rules.
 *
 *   NRBuild.kits()                       -> every engine target (from NREngineKit) plus carried extras
 *   NRBuild.kit(id)                      -> one target
 *   NRBuild.romId(id)                    -> engine ROM id (mini_gbc uses the mini_gb ROM)
 *   NRBuild.recommended(P)               -> the engine that best fits the open project
 *   NRBuild.compatibility(P, kit)        -> {ok, reason}
 *   NRBuild.defaults(P)                  -> {active, presets:[...]}
 *   NRBuild.normalize(P)                 -> creates/repairs P.build and returns it
 *   NRBuild.preset(P, kit, id?)          -> a new export preset
 *   NRBuild.titleFor(P, preset)          -> preset title or project title
 *   NRBuild.output(P, preset, actual?)   -> output file name
 *   NRBuild.validate(P, preset, env)     -> {ok, errors, warnings, checks, output, kit}
 *   NRBuild.apply(P, preset)             -> the temporary project the exporter should see
 *   NRBuild.log(P, entry)                -> append to the project's build log
 *
 * env (optional): { engines:[...], hasEngine(id), desktop, verify }
 */
(function (root) {
    'use strict';
    const B = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Kit = () => {
        try { return root.NREngineKit || (isNode ? require('./nrenginekit.js') : null); } catch (e) { return null; }
    };
    const EXT = { ds: 'nds', snes: 'sfc', gb: 'gb', gbc: 'gbc', nes: 'nes', gba: 'gba', n64: 'z64', psx: 'bin', pc: 'html' };
    const CONSOLE_NAME = { ds: 'Nintendo DS', snes: 'Super Nintendo', gb: 'Game Boy', gbc: 'Game Boy Color', nes: 'NES', gba: 'Game Boy Advance', n64: 'Nintendo 64', psx: 'PlayStation', pc: 'PC / Xbox' };
    B.EXT = EXT;
    B.CONSOLE_NAME = CONSOLE_NAME;
    B.VERSION = 1;
    /* engines the ROM table carries that the starter list does not name */
    B.EXTRA_KITS = [
        { id: 'psx_wrestling64', name: 'Wrestling (PlayStation)', console: 'psx', genre: 'wrestling', engine: 'fight', makes: 'wrestling disc (.bin + .cue)', screen: [320, 240], ext: 'bin', note: 'The N64 match core as a PlayStation disc image.' }
    ];
    const slug = s => String(s == null ? '' : s).replace(/[^A-Za-z0-9]+/g, '_').replace(/^_+|_+$/g, '').toLowerCase() || 'game';
    const clone = o => JSON.parse(JSON.stringify(o));
    const has = (o, k) => Object.prototype.hasOwnProperty.call(o || {}, k);

    B.romId = id => id === 'mini_gbc' ? 'mini_gb' : id;
    B.kits = () => {
        const K = Kit(), out = [];
        if (K && Array.isArray(K.KITS)) for (const k of K.KITS) out.push(Object.assign({}, k, { ext: k.ext || EXT[k.console] || 'rom' }));
        for (const k of B.EXTRA_KITS) if (!out.some(x => x.id === k.id)) out.push(Object.assign({}, k));
        return out;
    };
    B.kit = id => B.kits().find(k => k.id === id || B.romId(k.id) === id) || null;
    B.kitForEngine = id => B.kits().find(k => k.id === id || B.romId(k.id) === id) || null;
    B.forConsole = c => B.kits().filter(k => k.console === c);

    /* ------------------------------------------------------------------ what the open project is */
    B.summary = P => {
        if (!P) return 'no project';
        if (P.sigil || (P.kit && P.kit.engine === 'ds_sigil')) return 'a music maker';
        if (P.bracelet) return 'a bracelet shop sim';
        if (P.godsim) return 'a god sim';
        if (P.wrestle || /wrestling/i.test(String(P.genre || ''))) return 'a wrestling game';
        if (P.fight) return 'a fighting game';
        if (P.puzzle) return 'a puzzle game';
        if (P.arcade && P.arcade.mode) return 'a ' + String(P.arcade.mode).replace(/_/g, ' ') + ' game';
        if (P.world && Array.isArray(P.world.maps) && P.world.maps.length) return 'a world / RPG game';
        if (P.levels && P.levels.length) return 'a 2D platformer';
        if (P.mon) return 'a monster-collection RPG';
        if (P.mh) return 'a farm / life sim';
        return String(P.genre || 'a game').replace(/_/g, ' ');
    };
    B.recommended = P => {
        if (!P) return 'pc';
        if (P.mon) return P.console === 'gbc' ? 'gbc_mon' : P.console === 'gba' ? 'gba_mon' : P.console === 'n64' ? 'n64_mon' : P.console === 'psx' ? 'psx_mon' : 'nds_mon';
        if (P.sigil || (P.kit && P.kit.engine === 'ds_sigil')) return 'ds_sigil';
        if (P.bracelet) return 'ds_bracelet';
        if (P.godsim) return 'ds_godsim';
        if (P.mh || String(P.genre) === 'farm_sim') return 'gb_moonlight';
        const wrestling = !!(P.wrestle || /wrestling/i.test(String(P.genre || '')));
        if (wrestling) return P.console === 'n64' ? 'n64_wrestling64' : P.console === 'psx' ? 'psx_wrestling64' : 'ds_wrestling';
        if (P.fight) return 'ds_fight';
        if (P.puzzle) return 'ds_puzzle';
        if (P.arcade && P.arcade.mode) {
            const mode = P.arcade.mode;
            if (mode === 'skate') return P.console === 'n64' ? 'n64_skate3d' : 'ds_skate3d';
            if (mode === 'basketball') return 'snes_basket';
            if (mode === 'kart' || mode === 'race') return P.console === 'snes' ? 'snes_kart' : 'ds_arcade';
            let w3 = false;
            try { w3 = !!(root.NRWorld3D && root.NRWorld3D.MODES && root.NRWorld3D.MODES[mode] !== undefined); } catch (e) { w3 = false; }
            if (w3) return P.console === 'n64' ? 'n64_world3d' : P.console === 'psx' ? 'psx_world3d' : 'ds_world3d';
            return 'ds_arcade';
        }
        if (P.levels && P.levels.length) {
            if (P.console === 'snes') return 'snes_side2d';
            if (P.console === 'gb') return 'mini_gb';
            if (P.console === 'gbc') return 'mini_gbc';
            if (P.console === 'nes') return 'mini_nes';
            if (P.console === 'gba') return 'mini_gba';
            if (P.console === 'n64') return 'mini_n64';
            if (P.console === 'psx') return 'mini_psx';
            if (P.console === 'pc' || P.console === 'xbox') return 'pc';
            return 'ds_side2d';
        }
        if (P.world && Array.isArray(P.world.maps) && P.world.maps.length) return 'ds_side2d';
        return 'pc';
    };
    B.pcSupported = P => {
        if (!P) return false;
        if (P.mh) return false;
        if (P.sigil || (P.kit && P.kit.engine === 'ds_sigil')) return true;   /* WAV export */
        if ((Array.isArray(P.levels) && P.levels.length) || (P.world && Array.isArray(P.world.maps) && P.world.maps.length) || (P.arcade && P.arcade.mode) || P.wrestle || /wrestling/i.test(String(P.genre || ''))) return true;
        if (P.bracelet && (P.level3d || P.arcade)) return true;          /* the 3D town / arcade page */
        return false;
    };
    B.compatibility = (P, kit) => {
        if (!kit) return { ok: false, reason: 'There is no export template for that engine.' };
        const rec = B.recommended(P), rk = B.kit(rec);
        if (kit.console === 'pc') return B.pcSupported(P) ? { ok: true, reason: '' } : { ok: false, reason: B.summary(P) + ' has no PC package; build it for its console engine.' };
        if (kit.id === rec) return { ok: true, reason: '' };
        /* the same side-scroller content builds through any of its ports: DS, SNES, GB, GBC, NES, GBA, N64, PSX */
        if (rk && rk.engine === 'side2d' && kit.engine === 'side2d') return { ok: true, reason: 'A ' + CONSOLE_NAME[kit.console] + ' build of the same side-scroller.' };
        if (rk && rk.engine === 'side2d' && /^mini_/.test(kit.id)) return { ok: true, reason: 'A ' + CONSOLE_NAME[kit.console] + ' build of the same side-scroller.' };
        /* the same wrestling project builds through the DS, N64 and PlayStation match cores */
        if (rk && rk.genre === 'wrestling' && kit.genre === 'wrestling') return { ok: true, reason: 'A ' + CONSOLE_NAME[kit.console] + ' build of the same wrestling game.' };
        /* the same skate park builds through the DS and N64 trick-sports engines */
        if (rk && rk.genre === 'trick_sports' && kit.genre === 'trick_sports') return { ok: true, reason: 'A ' + CONSOLE_NAME[kit.console] + ' build of the same skate game.' };
        /* the same collection builds through all five monster-RPG engines */
        if (rk && rk.engine === 'monrpg' && kit.engine === 'monrpg') return { ok: true, reason: 'The same 151 species, towns, roads, gates and story on ' + CONSOLE_NAME[kit.console] + '.' };
        return { ok: false, reason: 'The open game is ' + B.summary(P) + '; this template builds ' + kit.makes + '.' };
    };

    /* ------------------------------------------------------------------ presets */
    B.preset = (P, kit, opts) => {
        opts = opts || {};
        const k = typeof kit === 'string' ? B.kit(kit) : kit;
        if (!k) throw new Error('No export template for that engine.');
        return {
            id: opts.id || ('bp_' + k.id.replace(/[^a-z0-9]+/gi, '_') + (opts.n ? '_' + opts.n : '')),
            name: opts.name || k.name,
            engine: k.id,
            console: k.console,
            mode: opts.mode || 'release',
            title: opts.title || '',
            output: opts.output || '',
            validate: opts.validate !== false,
            saveProject: !!opts.saveProject,
            createdAt: opts.createdAt || new Date().toISOString()
        };
    };
    B.defaults = P => {
        const rec = B.kit(B.recommended(P)), list = [];
        if (rec) list.push(B.preset(P, rec, { id: 'bp_' + rec.id, name: rec.name + ' (release)' }));
        if ((!rec || rec.console !== 'pc') && B.pcSupported(P)) list.push(B.preset(P, 'pc', { id: 'bp_pc', name: 'PC / Xbox page' }));
        if (!list.length) list.push(B.preset(P, 'pc', { id: 'bp_pc', name: 'PC / Xbox page' }));
        return { active: list[0].id, presets: list };
    };
    B.normalize = P => {
        if (!P) return null;
        P.build = (P.build && typeof P.build === 'object' && !Array.isArray(P.build)) ? P.build : {};
        const b = P.build;
        if (!Array.isArray(b.presets) || !b.presets.length) Object.assign(b, B.defaults(P));
        b.presets = b.presets.filter(p => p && p.id && p.engine).map(p => {
            const kit = B.kit(p.engine) || B.EXTRA_KITS.find(k => k.id === p.engine);
            return {
                id: String(p.id), name: String(p.name || (kit && kit.name) || p.engine).slice(0, 80),
                engine: String(p.engine), console: String(p.console || (kit && kit.console) || 'pc'),
                mode: p.mode === 'test' ? 'test' : 'release', title: String(p.title || ''),
                output: String(p.output || ''), validate: p.validate !== false, saveProject: !!p.saveProject,
                createdAt: p.createdAt || new Date().toISOString()
            };
        });
        if (!b.presets.some(p => p.id === b.active)) b.active = b.presets[0].id;
        b.log = Array.isArray(b.log) ? b.log.slice(-60) : [];
        b.settings = Object.assign({ keepDownloads: true, openAfterBuild: false }, b.settings || {});
        return b;
    };
    B.uniqueId = (P, base) => {
        const ids = new Set(((P && P.build && P.build.presets) || []).map(p => p.id)); let id = base, n = 2;
        while (ids.has(id)) id = base + '_' + (n++);
        return id;
    };
    B.titleFor = (P, preset) => String((preset && preset.title) || (P && P.meta && P.meta.title) || '').trim();
    B.slug = slug;
    B.pcExtension = P => {
        if (!P) return 'html';
        if (P.sigil) return 'wav';
        if (P.wrestle || /wrestling/i.test(String(P.genre || ''))) return 'zip';
        if (P.levels || P.world) return 'zip';
        return 'html';
    };
    B.output = (P, preset, actualName) => {
        const kit = B.kit(preset.engine) || {};
        if (preset.output) {
            const clean = String(preset.output).replace(/[\/\\:*?"<>|]+/g, '_').trim();
            if (clean) return /\.[A-Za-z0-9]{2,5}$/.test(clean) ? clean : clean + '.' + (kit.ext || 'bin');
        }
        const ext = actualName ? (String(actualName).split('.').pop() || kit.ext || 'bin') : (preset.console === 'pc' ? B.pcExtension(P) : (kit.ext || 'bin'));
        return slug(B.titleFor(P, preset)) + (preset.mode === 'test' ? '_test' : '') + '.' + ext;
    };
    B.outputBase = (P, preset, actualName) => B.output(P, preset, actualName).replace(/\.[A-Za-z0-9]{2,5}$/, '');

    /* ------------------------------------------------------------------ the project the exporter sees */
    B.apply = (P, preset) => {
        const title = B.titleFor(P, preset);
        P.console = preset.console === 'xbox' ? 'pc' : preset.console;
        if (!P.meta) P.meta = {};
        if (title) P.meta.title = title;
        if (P.arcade) { P.arcade.cfg = P.arcade.cfg || {}; if (title) P.arcade.cfg.title = title; }
        if (P.fight) P.fight.title = title;
        if (P.puzzle && P.puzzle.match3) P.puzzle.match3.title = title;
        if (P.bracelet) { P.bracelet.cfg = P.bracelet.cfg || {}; if (title) P.bracelet.cfg.title = title; }
        if (P.godsim) { P.godsim.cfg = P.godsim.cfg || {}; if (title) P.godsim.cfg.title = title; }
        if (P.wrestle && P.wrestle.n64) P.wrestle.n64.title = title;
        if (P.sigil) P.sigil.name = title;
        return P;
    };

    /* ------------------------------------------------------------------ preflight */
    const CHECK = (id, label, status, detail) => ({ id, label, status, detail: detail || '' });
    B.validate = (P, preset, env) => {
        env = env || {};
        const checks = [], add = (id, label, status, detail) => { checks.push(CHECK(id, label, status, detail)); };
        const kit = B.kit(preset.engine);
        let output = '';
        if (!P) {
            add('project', 'Open project', 'fail', 'There is no project open.');
            return { ok: false, errors: ['There is no project open.'], warnings: [], checks, output, kit };
        }
        if (!kit) add('engine', 'Export template', 'fail', 'No engine called ' + preset.engine + '. Choose an export template.');
        else {
            add('engine', 'Export template', 'pass', kit.name + ' (' + (CONSOLE_NAME[kit.console] || kit.console) + ')');
            if (kit.console === 'pc') add('carried', 'Export target', 'pass', 'PC / Xbox page: no console ROM needed.');
            else if (env.hasEngine) {
                const present = !!env.hasEngine(B.romId(kit.id));
                add('carried', 'Engine ROM carried', present ? 'pass' : 'fail', present ? 'The studio has this engine and will patch game data into it.' : 'The ' + kit.name + ' engine ROM is not in this copy. Install it on the Engines tab or add an engine pack.');
            } else add('carried', 'Engine ROM carried', 'warn', 'Could not read the engine table yet; the build will say if the ROM is missing.');
            const comp = B.compatibility(P, kit);
            add('compatible', 'Template fits this game', comp.ok ? 'pass' : 'fail', comp.ok ? (comp.reason || B.summary(P) + ' fits this template.') : comp.reason);
        }
        const title = B.titleFor(P, preset);
        if (!title) add('title', 'Game title', 'fail', 'Give the game a title: it names the output and the console menu.');
        else if (title.length > 48) add('title', 'Game title', 'warn', 'The title is ' + title.length + ' characters; console menus truncate long names.');
        else add('title', 'Game title', 'pass', title);
        output = B.output(P, preset);
        if (!output || /^\./.test(output)) add('output', 'Output file', 'fail', 'The output name is empty.');
        else add('output', 'Output file', 'pass', output);
        if (preset.mode === 'test') add('mode', 'Build mode', 'warn', 'Test build: the output gets _test and warnings do not stop the build. Switch to Release for a cart-ready file.');
        else add('mode', 'Build mode', 'pass', 'Release build.');
        add('verify', 'Post-build check', preset.validate === false ? 'warn' : 'pass', preset.validate === false ? 'Verification is off for this preset.' : 'The file will be checked for its console header and packed game sections after the build.');
        if (P.levels && Array.isArray(P.levels)) add('content', 'Game content', P.levels.length ? 'pass' : 'warn', P.levels.length + ' level(s) in the project.');
        else if (P.world && Array.isArray(P.world.maps)) add('content', 'Game content', P.world.maps.length ? 'pass' : 'warn', P.world.maps.length + ' map(s) in the project.');
        else if (P.wrestle) {
            const roster = (P.cast || []).filter(c => !c.games || c.games.wrestling !== false).length || (P.wrestle.roster || []).length;
            if (roster < 2) add('content', 'Game content', 'fail', 'Wrestling needs at least 2 wrestlers in the cast or the wrestling roster.');
            else add('content', 'Game content', 'pass', roster + ' wrestler(s) in the project.');
        }
        else if (P.arcade || P.fight || P.puzzle || P.sigil || P.bracelet || P.godsim || P.mh) add('content', 'Game content', 'pass', B.summary(P) + ' data is in the project.');
        else add('content', 'Game content', 'warn', 'This project has no levels, maps or game data yet; the build will make a bare starter.');
        const errors = checks.filter(c => c.status === 'fail').map(c => c.detail || c.label);
        const warnings = checks.filter(c => c.status === 'warn').map(c => c.detail || c.label);
        return { ok: errors.length === 0, errors, warnings, checks, output, kit };
    };

    B.log = (P, entry) => {
        if (!P) return null;
        B.normalize(P);
        const row = Object.assign({ at: new Date().toISOString() }, entry || {});
        P.build.log = P.build.log.concat([row]).slice(-60);
        return row;
    };
    B.latest = P => (P && P.build && P.build.log && P.build.log.length) ? P.build.log[P.build.log.length - 1] : null;
    B.clearLog = P => { if (P && P.build) P.build.log = []; };

    if (typeof module !== 'undefined') module.exports = B; else root.NRBuild = B;
})(typeof window !== 'undefined' ? window : globalThis);
