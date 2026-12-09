/* nrroles.js - Joy roles as tool sets (WP-4.6, docs/plans/10_JOY.md).
   A role limits which EDIT tools Joy may use and gives her working instructions. Reading is always allowed in every role,
   so a role never blinds her. No role set (the default) or "director" means no limit: Joy is not hampered unless the owner picks a role.
   The role lives on the open project (P.nr.role). */
(function (root) {
    'use strict';
    const R = {};
    const isNode = typeof module !== 'undefined' && module.exports;
    R.ROLES = {
        director: { name: 'Director', about: 'Runs the whole game: plans, picks templates, keeps the plan honest. No tool limits.', groups: null, allow: null, destructive: true,
            instructions: 'You are the Director. Look at project_memory and kit_plan_check first. Break the request into parts, hand art to Art, words to Story, levels and engines to Builder, music to Sound, and finish by asking QA to check. Never call a game finished while a check still fails.' },
        designer: { name: 'Designer', about: 'Game rules, balance, items, enemies, ranks, levels as design.', groups: ['studio'], destructive: false,
            allow: ['set_design', 'add_design_item', 'remove_design_item', 'design_weapon', 'design_armor', 'enemy_for_level', 'spell_cost', 'rank_ladder', 'balance_game', 'recipe_apply', 'set_race', 'set_arcade', 'snes_circuit', 'caps_set', 'caps_remix', 'caps_remix_level', 'project_set', 'project_add', 'berea_validate', 'berea_simulate', 'hollow_set', 'town_set', 'bracelet_set', 'getaway_set', 'cruise_set', 'game_shell_set', 'project_note_add', 'undo_last_change'],
            instructions: 'You are the Designer. Work on rules, numbers and content: weapons, armor, enemies, ranks, balance. Use game_knowledge and the ROM catalog for real reference values, balance_game before and after changes, and never touch art, engine files or the export.' },
        art: { name: 'Art', about: 'Pictures, sprites, tiles, textures and backgrounds.', groups: ['art', 'engine kit'], destructive: false,
            allow: ['paint_new', 'paint_text', 'paint_draw', 'paint_use', 'kit_set_sprite', 'kit_set_texture', 'kit_set_background', 'level3d_wall', 'project_note_add', 'undo_last_change'],
            instructions: 'You are Art. Make faces, bodies, tiles and textures that look real and detailed, not blocky. Run paint_check against the console profile before you use a picture and stay inside its palette and size limits.' },
        story: { name: 'Story', about: 'Dialogue, names, text, quests and game shell words.', groups: [], destructive: false,
            allow: ['kit_set_text', 'game_shell_set', 'hollow_set', 'town_set', 'bracelet_set', 'cruise_set', 'bmac_set', 'set_title', 'make_game', 'study_note_add', 'project_note_add', 'undo_last_change'],
            instructions: 'You are Story. Write dialogue and text that fits each character as recorded in the project. Never rename a game or change a title the owner set; ask if unsure. Keep lines inside the text-length limits of the console.' },
        builder: { name: 'Builder', about: 'Engines, levels, logic, timelines, export. Can replace and rebuild.', groups: ['studio', 'engine kit'], destructive: true,
            allow: null,
            instructions: 'You are Builder. Make the world, levels, characters, cars and weapons in the engine, wire the timeline and logic, then export_rom. Record every problem and fix for Joy with fix_record. Back up before anything that replaces work, and say plainly what the export could not include.' },
        sound: { name: 'Sound', about: 'Music and sound effects notes and cues.', groups: [], destructive: false,
            allow: ['project_set', 'project_add', 'project_note_add', 'set_design', 'undo_last_change'],
            instructions: 'You are Sound. Plan music cues and sound effects per scene within the console sound limits, and put them in the project. Say plainly that sound has not been heard on real hardware.' },
        qa: { name: 'QA', about: 'Checks only: runs tests, plays the ROM, reports. Changes nothing.', groups: [], destructive: false, allow: ['check_project', 'fit_check', 'emu_play', 'emu_press', 'emu_hold', 'emu_wait', 'emu_control', 'emu_test', 'emulator_play', 'emulator_matrix', 'level3d_rom_check', 'berea_quest_check', 'project_note_add'],
            instructions: 'You are QA. You change nothing. Run check_project, fit_check, rom_verify, emu_test and gameplay_test, report exactly what passed and failed, and say "not run on hardware" every time. Never say it works without a test that ran.' }
    };
    R.ids = () => Object.keys(R.ROLES);
    R.get = id => R.ROLES[String(id || '').toLowerCase()] || null;
    /* is this tool allowed in this role? cls is 'read'|'edit'|'destructive'|'external', group is the tool's group */
    R.allows = (role, id, cls, group) => {
        if (!role) return true; const r = R.get(role); if (!r) return true; if (cls === 'read') return true; if (id === 'role_set' || id === 'undo_last_change') return true;
        if (r.allow === null && r.groups === null) return true;
        if (cls === 'destructive' && !r.destructive) return false;
        if (cls === 'external' && role === 'qa') return /^(emu_|emulator_|gameplay_|rom_)/.test(id);
        if (r.allow && r.allow.includes(id)) return true;
        if (r.allow === null) return !r.groups || r.groups.includes(group);
        return false;
    };
    R.deny = (role, id) => { const r = R.get(role); return 'The ' + (r ? r.name : role) + ' role does not use ' + id + '. ' + (r ? r.about + ' ' : '') + 'Switch roles with role_set (or role_set director for no limits).'; };
    R.tools = (role, Tools) => Tools.list().filter(t => R.allows(role, t.id, t.class, t.group));
    R.prompt = role => { const r = R.get(role); return r ? 'ROLE: ' + r.name + '. ' + r.instructions : ''; };
    /* pick a role from a plain request when the owner has not chosen one. Used only as a suggestion; never switches by itself. */
    R.suggest = text => { const t = String(text || '').toLowerCase();
        if (/\b(test|check|verify|qa|does it work|run it|play ?test)\b/.test(t)) return 'qa';
        if (/\b(sprite|texture|tile|paint|draw|face|picture|background|pixel)\b/.test(t)) return 'art';
        if (/\b(dialogue|dialog|story|quest|name|write|text|lines|script)\b/.test(t)) return 'story';
        if (/\b(music|song|sound|sfx|beat)\b/.test(t)) return 'sound';
        if (/\b(balance|damage|weapon|armor|enemy|rank|stats|rules)\b/.test(t)) return 'designer';
        if (/\b(build|export|rom|engine|level|logic|timeline)\b/.test(t)) return 'builder';
        return 'director'; };
    if (isNode) module.exports = R; else root.NRRoles = R;
})(typeof window !== 'undefined' ? window : globalThis);
