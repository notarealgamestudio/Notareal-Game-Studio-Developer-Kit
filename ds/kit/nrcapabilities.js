/* nrcapabilities.js - the program's own index of what it can do, and the proof that both a person and the assistant can
 * reach each of those things.
 *
 * Every entry says: this capability, this is where the user finds it (tab + the function that draws it), and this is the
 * assistant tool that does the same thing. NRCap.audit() checks both sides for real: the editor source must contain that
 * function and the tab must exist in the page, and the tool registry (nrtools.js, including the developer tools) must
 * hold the tool. Anything without a side is reported instead of being hidden.
 *
 *   NRCap.ALL()      -> every capability {id, label, tab, fn, ai:[toolIds], where}
 *   NRCap.audit()    -> {ok, rows:[{id, label, tab, ui, ai, aiTools}], uiMissing:[], aiMissing:[]}
 */
(function (root) {
    'use strict';
    const C = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Tools = () => isNode ? require('./nrtools.js') : root.NRTools;
    const KitAI = () => isNode ? require('./nrkitai.js') : root.NRKitAI;
    const Dev = () => isNode ? require('./nrdevtools.js') : root.NRDevTools;

    /* the studio: one row per thing a person can do, with the assistant tool that does the same */
    const CORE = [
        { id: 'templates', label: 'Start from one of the game templates', tab: 'templates', fn: 'templatesTab', ai: ['use_template', 'list_templates'] },
        { id: 'builder', label: 'Make me a game (console, kind, art style, hero, music)', tab: 'builder', fn: 'builderTab', ai: ['use_template'] },
        { id: 'kit', label: 'Open a finished starter for any engine', tab: 'kit', fn: 'kitTab', ai: ['list_engine_kits', 'open_engine_kit'] },
        { id: 'plan', label: 'The full game plan for the engine (check and complete it)', tab: 'kit', fn: 'kitTab', ai: ['kit_plan_check', 'kit_plan_complete'] },
        { id: 'prerender', label: 'Prerender the screen, title card and sprite sheet', tab: 'kit', fn: 'kitTab', ai: ['kit_prerender'] },
        { id: 'text', label: 'Edit every string the player reads', tab: 'kit', fn: 'kitTab', ai: ['kit_texts', 'kit_set_text'] },
        { id: 'sprites', label: 'Edit the sprites (pixels or a library sheet)', tab: 'chars', fn: 'charsTab', ai: ['kit_sprites', 'kit_set_sprite'] },
        { id: 'wraps', label: '3D characters: face and body wrap for every 3D engine', tab: 'sprite3d', fn: 'sprite3dTab', ai: ['char_wrap', 'art_bake'] },
        { id: 'textures', label: 'Choose the tile sheet / sky / ground / wall textures', tab: 'assets', fn: 'assetsTab', ai: ['kit_textures', 'kit_set_texture'] },
        { id: 'backgrounds', label: 'Choose the backdrop and the skyline', tab: 'assets', fn: 'assetsTab', ai: ['kit_backgrounds', 'kit_set_background'] },
        { id: 'levels', label: 'Paint levels (platformer / runner)', tab: 'level', fn: 'levelTab', ai: ['project_set', 'check_project'] },
        { id: 'world', label: 'Build the world, maps, people and doors', tab: 'world', fn: 'worldTab', ai: ['project_set', 'project_add'] },
        { id: 'level3d', label: '3D level / content builder (buildings, props, parks, stores)', tab: 'level3d', fn: 'level3dTab', ai: ['project_set', 'get_design', 'set_design', 'level3d_data', 'level3d_wall', 'level3d_rom_check'] },
        { id: 'scenes', label: 'Cutscene builder: world, characters, text and audio for every engine', tab: 'scenes', fn: 'scenesTab', ai: ['cutscene_list', 'cutscene_add', 'cutscene_set', 'cutscene_apply', 'cutscene_worlds'] },
        { id: 'emu', label: 'Console bench: a built-in player for every console (pad, frame step, save states, screenshots, scripted runs, boot check) and a real emulator run of the built ROM on every console (screenshots on screen, harness setup)', tab: 'emu', fn: 'emuTab', ai: ['console_list', 'console_boot', 'console_run', 'console_state', 'console_playtest', 'console_handoff', 'emulator_run', 'emulator_check', 'emulator_setup', 'emulator_play_file', 'screen_read', 'rom_freshness', 'rom_study', 'joy_chat', 'study_notes', 'study_note_add', 'joy_style'] },
        { id: 'timeline', label: 'The timeline: order, branches, dialogue, music', tab: 'timeline', fn: 'timelineTab', ai: ['timeline_show', 'kit_timeline_rebuild', 'project_set'] },
        { id: 'story', label: 'Cutscenes and the DS banner', tab: 'story', fn: 'storyTab', ai: ['project_set', 'kit_plan_complete', 'game_shell', 'game_shell_set'] },
        { id: 'fight', label: 'Fighters, moves and the ring', tab: 'fight', fn: 'fightTab', ai: ['project_set', 'wrestling_knowledge'] },
        { id: 'puzzle', label: 'Puzzle mode, board and colours', tab: 'puzzle', fn: 'puzzleTab', ai: ['project_set'] },
        { id: 'paint', label: 'Paint studio: sprites, tiles, backgrounds, textures and skins that obey each console\'s colour, size and texture-memory rules', tab: 'paint', fn: 'paintTab', ai: ['paint_profiles', 'paint_list', 'paint_new', 'paint_text', 'paint_draw', 'paint_check', 'paint_use'] },
        { id: 'tilebrowse', label: 'ROM tile browser: open any ROM, view its art as tiles in 7 console formats, find likely art, send to the Paint studio', tab: 'paint', fn: 'tileBrowserPanel', ai: ['tiles_formats', 'tiles_scan'] },
        { id: 'builtin-emulator', label: 'Built-in emulator: play any ROM (SNES, DS, GB/GBC, GBA, NES, N64, PlayStation, Mega Drive) inside the studio; Joy can start it, press buttons, wait and read the screen', tab: 'lab', fn: 'emuPanel', ai: ['emu_play', 'emu_press', 'emu_hold', 'emu_wait', 'emu_screenshot', 'emu_control', 'emu_test'] },
        { id: 'romlibrary', label: 'ROM source libraries: search and read the source, data and physics database of every ROM built so far', tab: 'lab', fn: 'romLibraryPanel', ai: ['romlib_status', 'romlib_search', 'romlib_list', 'romlib_read'] },
        { id: 'research', label: 'Joy\'s web research: switch it on, search, read and keep notes with the game (off by default, only search words leave the computer)', tab: 'lab', fn: 'researchPanel', ai: ['web_status', 'web_search', 'web_read', 'research_save', 'research_list', 'research_delete'] },
        { id: 'joyneeds', label: 'What Joy needs: every kind of assistant work with the program, model, switch or permission level it needs, and what is missing on this computer', tab: 'lab', fn: 'joyNeedsPanel', ai: ['joy_needs'] },
        { id: 'cruise', label: 'Cruise 64: cars, stages, the race story and the N64 ROM export', tab: 'cruise', fn: 'cruiseTab', ai: ['cruise_content', 'cruise_set', 'cruise_build'] },
        { id: 'bmac', label: 'Bmac Goes to War (N64): guns, enemy kinds, mission enemy counts and the N64 ROM export', tab: 'bmac', fn: 'bmacTab', ai: ['bmac_content', 'bmac_set', 'bmac_build'] },
        { id: 'snescircuit', label: 'SNES kart circuit designer (draw the real Mode 7 track)', tab: 'level3d', fn: 'snesCircuitPanel', ai: ['snes_circuit'] },
        { id: 'arcade', label: 'Minigames and their content designers', tab: 'arcade', fn: 'arcadeTab', ai: ['set_arcade', 'get_design', 'set_design', 'add_design_item', 'remove_design_item'] },
        { id: 'war_loadout', label: '3D warfare: weapon rack and the two-weapon loadout', tab: 'arcade', fn: 'arcadeTab', ai: ['project_get', 'project_set'] },
        { id: 'war_edit', label: '3D warfare: characters from the cast, weapons, enemies, squads and colours', tab: 'arcade', fn: 'arcadeTab', ai: ['project_get', 'project_set'] },
        { id: 'sigil', label: 'Sigil Studio + North Memphis 3D world: areas, rivals, sigils, rack', tab: 'sigil', fn: 'sigilTab', ai: ['project_set', 'hollow_content', 'hollow_set', 'hollow_world'] },
        { id: 'bracelet', label: 'Friendship Town 3D world + bead bench: districts, people, shops, events', tab: 'bracelet', fn: 'braceletTab', ai: ['project_set', 'bracelet_data', 'bracelet_set', 'town_content', 'town_set', 'town_world'] },
        { id: 'godsim', label: 'Cosmos Keeper: stages, upgrades, traits', tab: 'godsim', fn: 'godsimTab', ai: ['project_set'] },
        { id: 'berea', label: 'Berea wasteland RPG: campaign, settlement, quests', tab: 'berea', fn: 'bereaTab', ai: ['berea_validate', 'berea_simulate', 'berea_apply_real', 'berea_build', 'berea_quest_check'] },
        { id: 'frontier', label: 'Frontier western shooter', tab: 'frontier', fn: 'frontierTab', ai: ['project_set'] },
        { id: 'mhgb', label: 'Moonlight Holler dialogue', tab: 'mhgb', fn: 'mhgbTab', ai: ['kit_texts', 'kit_set_text'] },
        { id: 'getaway', label: 'Getaway Valley: the open-world town where the car, wrestling, skate, shooting, job and farm loops pay into one goal', tab: 'getaway', fn: 'getawayTab', ai: ['getaway_data', 'getaway_set'] },
        { id: 'chars', label: 'The shared cast (characters)', tab: 'chars', fn: 'charsTab', ai: ['project_set', 'kit_set_sprite', 'character_list', 'character_set'] },
        { id: 'art', label: 'Art: image converter, sprite sheets, and the per-console art doctrine (textures, ground/wall/building tiles, pre-rendered art)', tab: 'art', fn: 'artTab', ai: ['kit_set_sprite', 'asset_convert', 'art_knowledge', 'art_prompt', 'art_bake'] },
        { id: 'gfx', label: 'Graphics: upgrade art, make 3D textures', tab: 'gfx', fn: 'gfxTab', ai: ['recipe_apply', 'asset_convert'] },
        { id: 'music', label: 'Music: songs and the sequencer', tab: 'music', fn: 'musicTab', ai: ['project_set', 'audio_list', 'audio_set'] },
        { id: 'sound', label: 'Sounds: effects', tab: 'sound', fn: 'soundTab', ai: ['project_set'] },
        { id: 'touch', label: 'DS bottom screen buttons', tab: 'touch', fn: 'touchTab', ai: ['project_set', 'kit_plan_complete'] },
        { id: 'settings', label: 'Game settings: console, title, physics', tab: 'settings', fn: 'settingsTab', ai: ['set_title', 'set_console', 'set_race', 'project_set'] },
        { id: 'navigation', label: 'Move around the studio (open any tab)', tab: null, fn: 'navGroups', ai: ['open_tab', 'list_tabs'] },
        { id: 'makegame', label: 'Make a whole game from one sentence', tab: 'builder', fn: 'builderTab', ai: ['make_game'] },
        { id: 'identity', label: 'Studio identity (author, credits)', tab: 'identity', fn: 'identityTab', ai: ['project_set'] },
        { id: 'recipes', label: 'Recipes from the research lab', tab: 'recipes', fn: 'recipesTab', ai: ['recipe_list', 'recipe_apply'] },
        { id: 'fit', label: 'Console fit and balance', tab: 'fit', fn: 'fitTab', ai: ['fit_check', 'balance_game'] },
        { id: 'color', label: 'Coloring book pages', tab: 'color', fn: 'colorTab', ai: ['project_set'] },
        { id: 'engines', label: 'The engines the program carries (export, replace, add)', tab: 'engines', fn: 'enginesTab', ai: ['engine_list', 'engine_manifest', 'engine_search', 'engine_fork', 'engine_doc', 'dev_tools', 'dev_tool'] },
        { id: 'fix', label: 'Check the game and fix problems', tab: 'fix', fn: 'fixTab', ai: ['check_project', 'rom_verify', 'rom_validate'] },
        { id: 'export', label: 'Export the ROM / PC package', tab: null, fn: 'exportRom', ai: ['export_rom', 'build_project'] },
        { id: 'enginebuild', label: 'Rebuild any engine from source: DS (BlocksDS), Nintendo 64 (libdragon), SNES (PVSnesLib), reporting the log and the ROM', tab: 'lab', fn: 'romLibraryPanel', ai: ['engine_build', 'engine_list', 'engine_fork'] },
        { id: 'play', label: 'Play: the 2D platformer and the Sigil song on the studio canvas; every built ROM starts in an emulator installed on the computer', tab: null, fn: 'testPlay', ai: ['editor_play', 'gameplay_test', 'emulator_run', 'emulator_play', 'emulator_play_file', 'emulator_matrix', 'emulator_list'] },
        { id: 'save', label: 'Save / open / new project', tab: null, fn: 'saveFile', ai: ['editor_save', 'editor_open', 'editor_new', 'project_create', 'project_info', 'file_read', 'file_write'] },
        { id: 'caps', label: 'Console capability checks and level remixing', tab: 'fit', fn: 'fitTab', ai: ['caps_list', 'caps_brief', 'caps_set', 'caps_remix', 'caps_remix_level', 'caps_set'] },
        { id: 'fixes', label: 'The fix register: every problem this program had and what fixed it', tab: 'fix', fn: 'fixTab', ai: ['fix_list', 'fix_about', 'fix_record'] },
        { id: 'coverage', label: 'Coverage: every game type on every console', tab: 'fix', fn: 'fixTab', ai: ['cover_report'] },
        { id: 'learn', label: 'What the assistant has learned from your scans', tab: 'lab', fn: 'labTab', ai: ['learn_status', 'learn_scan'] },
        { id: 'lab', label: 'Research lab: scan a ROM and learn from it', tab: 'lab', fn: 'labTab', ai: ['how_to_scan', 'library_search', 'scan_summary', 'scan_search', 'scan_table', 'scan_apply', 'scan_set'] },
        { id: 'tech', label: 'Technique library and real-game numbers', tab: 'tech', fn: 'techTab', ai: ['library_search', 'genre_advice', 'design_weapon', 'design_armor', 'enemy_for_level', 'spell_cost', 'rank_ladder'] },
        { id: 'knowledge', label: 'The design library: game types, themes and the studio work record', tab: 'tech', fn: 'techTab', ai: ['game_knowledge'] },
        { id: 'project', label: 'Read and change any part of the open project', tab: null, fn: 'renderAll', ai: ['project_summary', 'project_get', 'project_set', 'project_add', 'project_remove', 'project_search', 'project_replace'] },
        { id: 'devtools', label: 'Developer tools (files, build, emulator, inventory, engines)', tab: 'engines', fn: 'devToolsPanel', ai: ['dev_doctor'] }
    ];

    C.ALL = () => {
        const rows = CORE.map(x => Object.assign({ where: x.tab || 'any screen' }, x));
        /* the assistant tools added for the engine kits */
        const KA = KitAI();
        if (KA && KA.ids) for (const id of KA.ids()) if (!rows.some(r => (r.ai || []).includes(id))) rows.push({ id: 'ai:' + id, label: 'Assistant tool ' + id, tab: 'kit', fn: 'kitTab', ai: [id], where: 'Engine kits tab (same operation)' });
        /* every developer tool, reachable from the Developer tools panel and from the assistant */
        const D = Dev();
        if (D && D.list) for (const t of D.list()) rows.push({ id: 'dev:' + t.id, label: t.about || t.id, tab: 'engines', fn: 'devToolsPanel', ai: [t.id], where: 'Engines tab > Developer tools', permission: t.permission });
        return rows;
    };

    const sources = () => {
        if (!isNode) return null;
        const fs = require('fs'), path = require('path'), dir = path.join(__dirname, '..', 'editor');
        return fs.readdirSync(dir).filter(f => f.endsWith('.js')).map(f => fs.readFileSync(path.join(dir, f), 'utf8')).join('\n') + fs.readFileSync(path.join(dir, 'editor.html'), 'utf8');
    };
    const fnExists = (src, fn) => new RegExp('(function\\s+' + fn + '\\s*\\(|' + fn + '\\s*:\\s*' + fn + ')').test(src);
    const tabExists = (src, tab) => !tab || new RegExp('data-tab="' + tab + '"').test(src);

    C.audit = () => {
        /* the assistant side must include the developer tools, which register themselves only in the page */
        const T = Tools(), D = Dev();
        if (D && D.register && T) D.register(T);
        const src = sources(), rows = C.ALL().map(r => {
            const ui = src ? (fnExists(src, r.fn) && tabExists(src, r.tab)) : true;
            const tools = (r.ai || []).filter(id => (T && T.has ? T.has(id) : true));
            return { id: r.id, label: r.label, tab: r.tab, where: r.where, ui, ai: tools.length > 0, aiTools: tools, aiDeclared: r.ai || [] };
        });
        return { ok: rows.every(r => r.ui && r.ai), rows, uiMissing: rows.filter(r => !r.ui).map(r => r.id), aiMissing: rows.filter(r => !r.ai).map(r => r.id) };
    };
    /* every tool the assistant has must be reachable by a person too: the reverse of the audit above */
    C.orphanTools = () => {
        const T = Tools(), D = Dev(); if (D && D.register && T) D.register(T);
        const rows = C.ALL(), declared = new Set(rows.flatMap(r => r.ai || []));
        const ids = T && T.list ? T.list().map(t => t.id) : [];
        return ids.filter(id => !declared.has(id));
    };

    /* ---------- what Joy NEEDS, one row per kind of work ----------
     * A tool can need the desktop program, the opt-in web switch, the local AI, or a permission level that makes Joy
     * ask the user first. Those requirements used to show up one tool at a time, inside each refusal, so Joy could
     * only fail. Each row lists the tools it uses, so its permission level is READ from the real tool registry
     * (nrtools.js) instead of being written a second time here. The Research Lab card (joyNeedsPanel) and the
     * joy_needs tool read the same rows. */
    const NEEDS = {
        desktop: { label: 'the desktop program',
            why: 'A browser tab cannot read or write files, start another program, or fetch a web page.',
            fix: 'open the Notareal Studio desktop program (the Windows download) instead of the page in a browser.' },
        model: { label: 'the local AI installed', optional: true,
            why: 'Without the AI Joy runs in keyword mode: every tool still works, but it plans from a short phrase list and writes no new sentences.',
            fix: 'press "Install the AI" in the assistant dock once (about 2 GB, one time).' },
        web: { label: 'web research switched on',
            why: 'Web research is off by default so the studio stays offline and nothing about your game leaves the computer.',
            fix: 'press 🌐 Research in the assistant dock, or the switch in the Research Lab (it also needs the desktop program).' }
    };
    const PERM_ORDER = ['read', 'workspace', 'network', 'command', 'destructive', 'release'];
    const PERM_LABEL = p => p === 'release' ? 'your approval first (release)' : p === 'destructive' ? 'a plain "yes" first (destructive)'
        : p === 'command' ? 'runs a program on this computer (command)' : p === 'network' ? 'goes online (network)'
            : p === 'workspace' ? 'changes the game (workspace)' : p === 'read' ? 'reads only (read)' : 'no tool';
    C.JOY_NEEDS = NEEDS;
    C.JOY = [
        { id: 'game', label: 'Read and change the open game', what: 'Text, sprites, levels, world, content, rules, music and the project format.',
            tools: ['project_summary', 'project_get', 'project_set', 'project_add', 'project_remove', 'set_design', 'set_race', 'set_arcade', 'caps_set', 'kit_set_text', 'kit_set_sprite'], needs: [] },
        { id: 'plan', label: 'Plan a game and write its words', what: 'Turn one sentence into a game plan, story lines, cutscenes and level ideas.',
            tools: ['make_game'], needs: ['model'] },
        { id: 'fix', label: 'Answer a console problem', what: 'Look up a problem already solved in this project and explain the fix in plain words.',
            tools: ['fix_list', 'fix_about', 'game_knowledge', 'caps_brief'], needs: [] },
        { id: 'web', label: 'Look things up online', what: 'Search the web, read a page and keep the useful part as a note with the game.',
            tools: ['web_status', 'web_search', 'web_read', 'research_save', 'research_list', 'research_delete'], needs: ['desktop', 'web'],
            via: "the desktop program's built-in browser (pages are loaded there, so a site that builds its text with JavaScript still reads; a plain fetch is the fallback)" },
        { id: 'files', label: 'Work on project folders', what: 'List, read, write, patch and back up files, and create a project on disk.',
            tools: ['project_create', 'file_list', 'file_read', 'file_write', 'file_patch', 'workspace_backup'], needs: ['desktop'] },
        { id: 'build', label: 'Rebuild an engine from source', what: 'Compile a DS, Nintendo 64 or SNES engine and report the log and the ROM.',
            tools: ['engine_build', 'engine_patch', 'engine_ship', 'save_version', 'play_recipes', 'plan_search', 'joy_tasks', 'asset_generate', 'emu_state', 'build_project', 'rom_freshness'], needs: ['desktop'], also: 'the console toolchain installed on that computer (BlocksDS, libdragon or PVSnesLib)' },
        { id: 'romcheck', label: 'Check a ROM from its own bytes', what: 'Read the header, sections and checksums and say whether the build is valid; no emulator needed.',
            tools: ['rom_verify', 'rom_validate', 'rom_inspect'], needs: [] },
        { id: 'player', label: 'Play a built ROM here and look at it', what: 'Start the studio player, press buttons, wait, run a scripted test and take a screenshot.',
            tools: ['emu_play', 'emu_press', 'emu_hold', 'emu_wait', 'emu_screenshot', 'emu_control', 'emu_test', 'screen_read'], needs: ['desktop'] },
        { id: 'emulator', label: 'Run a ROM in a real emulator', what: 'Launch the emulator installed on this computer and bring back the screen and the log.',
            tools: ['emulator_run', 'emulator_play_file', 'emulator_check', 'emulator_setup', 'emulator_list'], needs: ['desktop'] },
        { id: 'romlib', label: 'Search the ROM source libraries', what: 'Search and read the source, data and physics database of the ROMs built so far.',
            tools: ['romlib_status', 'romlib_search', 'romlib_list', 'romlib_read'], needs: ['desktop'], also: 'the library zips in Notareal_Data/library, or library/rom_libraries beside the program' },
        { id: 'scan', label: 'Learn from a ROM you own', what: 'Scan a ROM into measured facts and use those numbers in the game.',
            tools: ['learn_scan', 'scan_apply', 'scan_summary', 'how_to_scan'], needs: ['desktop'] },
        { id: 'export', label: 'Export the game', what: 'Write the ROM or the PC package, ready to play.',
            tools: ['export_rom', 'build_project'], needs: [] },
        { id: 'talk', label: 'Talk about game ideas', what: 'Chat about design, feel, story, retro consoles and what Joy learned; change how she talks (flirty, playful, business).',
            tools: ['joy_chat', 'joy_style'], needs: [], via: null },
        { id: 'study', label: 'Study ROMs and keep notes', what: 'Play a ROM in the emulator with a study script, read every screen into words and keep notes on how to make better games.',
            tools: ['rom_study', 'study_notes', 'study_note_add'], needs: ['desktop'] },
        { id: 'remove', label: 'Delete or overwrite files', what: 'Delete a file, restore a backup over the project.',
            tools: ['file_delete', 'workspace_restore'], needs: ['desktop'] }
    ];

    /* env: {desktop, model, web}. true = there, false = known to be missing, null/absent = not checked here. */
    C.joyNeeds = env => {
        const e = Object.assign({ desktop: null, model: null, web: null }, env || {});
        const T = Tools(), D = Dev();
        if (D && D.register && T) D.register(T);
        const rows = C.JOY.map(r => {
            const tools = (r.tools || []).filter(id => !T || !T.has || T.has(id));
            const levels = tools.map(id => { const t = T && T.list ? T.list().find(x => x.id === id) : null; return t && t.permission; }).filter(Boolean);
            const permission = levels.slice().sort((a, b) => PERM_ORDER.indexOf(b) - PERM_ORDER.indexOf(a))[0] || null;
            const needs = (r.needs || []).map(key => {
                if (!NEEDS[key]) throw new Error('Unknown need "' + key + '" for ' + r.id);
                return { key, label: NEEDS[key].label, why: NEEDS[key].why, fix: NEEDS[key].fix, optional: !!NEEDS[key].optional, have: e[key] === true };
            });
            const blocked = needs.filter(n => !n.optional && !n.have), degraded = needs.filter(n => n.optional && !n.have);
            return { id: r.id, label: r.label, what: r.what, tools, permission, permissionLabel: PERM_LABEL(permission),
                asks: permission === 'release' ? 'your approval before it leaves the computer' : permission === 'destructive' ? 'a plain "yes" before it deletes or overwrites anything' : null,
                needs, blocked, degraded, ready: blocked.length === 0, also: r.also || null, via: r.via || null };
        });
        return { env: { desktop: e.desktop, model: e.model, web: e.web }, ok: rows.every(r => r.ready), rows,
            ready: rows.filter(r => r.ready), blocked: rows.filter(r => !r.ready) };
    };
    const word = v => v === true ? 'yes' : v === false ? 'no' : 'not checked here';
    C.joyNeedsText = env => {
        const r = C.joyNeeds(env);
        const lines = r.rows.map(x => {
            let s = (x.ready ? 'READY ' : 'MISSING ') + x.label + ' (' + x.permissionLabel + ')';
            if (!x.ready) s += ': needs ' + x.blocked.map(b => b.label).join(' and ') + '. ' + x.blocked.map(b => b.why).join(' ') + ' To get it: ' + x.blocked.map(b => b.fix).join(' ');
            if (x.via) s += ' It reads pages in ' + x.via + '.';
            if (x.degraded.length) s += ' Works now in keyword mode; for better plans: ' + x.degraded.map(b => b.fix).join(' ');
            if (x.asks) s += ' It asks for ' + x.asks + '.';
            if (x.also) s += ' It also needs ' + x.also + '.';
            return s;
        });
        return 'Joy on this machine: desktop program ' + word(r.env.desktop) + ', local AI ' + word(r.env.model) + ', web research ' + word(r.env.web) + '. '
            + r.ready.length + ' of ' + r.rows.length + ' kinds of work are ready; ' + r.blocked.length + ' are missing something.\n' + lines.join('\n');
    };
    /* the one line for a refused tool: what THAT work needs, or that it is ready and the refusal is something else.
     * The dock logs this after a failed step and the joy_needs tool returns it for a tool id, so both say the same. */
    C.joyMissingText = (toolId, env) => {
        const r = C.joyNeeds(env || C.joyEnv()), id = String(toolId || '');
        const row = r.rows.find(x => x.tools.includes(id));
        if (row) {
            if (row.blocked.length) return row.label + ' needs ' + row.blocked.map(b => b.label).join(' and ') + '. ' + row.blocked.map(b => b.why).join(' ') + ' To get it: ' + row.blocked.map(b => b.fix).join(' ');
            if (row.asks) return row.label + ' is ready here (' + row.permissionLabel + ') and asks for ' + row.asks + (row.via ? '. It reads pages in ' + row.via : '') + '.';
            return row.label + ' is ready here (' + row.permissionLabel + ')' + (row.via ? ', reading pages in ' + row.via : '') + ', so the refusal is not a missing program, switch, AI or permission: read the tool\'s own message.';
        }
        const need = {}; r.blocked.forEach(x => x.blocked.forEach(n => { need[n.key] = n; }));
        const list = Object.keys(need).map(k => need[k]);
        return list.length ? 'That tool is not on the checklist. What is missing here: ' + list.map(n => n.label + ' (to get it: ' + n.fix + ')').join('; ') + '.'
            : 'That tool is not on the checklist, and nothing it would need is missing here: read the tool\'s own message.';
    };
    /* what this build can see without asking: a page cannot check the model or the web switch by itself */
    C.joyEnv = () => {
        const e = { desktop: null, model: null, web: null };
        try { if (typeof DESK !== 'undefined' && DESK) e.desktop = !!DESK.ok; } catch (x) { /* no desktop */ }
        return e;
    };

    /* Joy can read the same checklist, so "I cannot do that" becomes "that needs the desktop program, here is how" */
    try {
        const T = Tools();
        if (T && T.register && !T.has('joy_needs')) T.register({
            id: 'joy_needs', group: 'studio', permission: 'read',
            about: 'What every kind of work needs here and what is missing: the desktop program, the local AI, web research switched on, and the permission level (which work asks you first). Read it before saying something cannot be done; it says what is missing and how the user gets it. Pass the failed tool\'s id to get just that one line.',
            args: { tool: 'optional tool id that just refused, for its own line', desktop: 'true/false (optional; otherwise checked here)', model: 'true/false (optional)', web: 'true/false (optional)' },
            output: 'one line per kind of work, ready or missing, with the reason and the fix',
            fn: async a => {
                const env = C.joyEnv();
                if (typeof NRWeb !== 'undefined' && NRWeb && NRWeb.status) { try { const w = await NRWeb.status(); if (w && w.ok !== false) env.web = !!w.enabled; } catch (e) { /* no bridge */ } }
                if (typeof deskCall === 'function' && env.desktop) { try { const s = await deskCall('/api/ai/status'); if (s && s.ok !== false) env.model = !!s.ready; } catch (e) { /* no server */ } }
                for (const k of ['desktop', 'model', 'web']) if (a && a[k] != null) env[k] = a[k] === true || a[k] === 'true' || a[k] === 1;
                if (a && a.tool) return { ok: true, msg: C.joyMissingText(String(a.tool), env), data: C.joyNeeds(env) };
                return { ok: true, msg: C.joyNeedsText(env), data: C.joyNeeds(env) };
            }
        });
    } catch (e) { /* the page without the tool registry still has C.joyNeeds */ }

    if (typeof module !== 'undefined') module.exports = C; else root.NRCapabilities = C;
})(typeof window !== 'undefined' ? window : globalThis);
