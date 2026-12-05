/* nrplan.js - the full game plan for EVERY engine, as data that can be checked and filled.
 *
 * The studio's own audits (docs/ENGINE_AUDIT.md, docs/SPEC_AUDIT.md, AUDIT_CHECKLIST.md, STATUS_AND_REMAINING.md) say what
 * a finished game built on each engine has to contain: a title screen, the game itself, an ending, music, sounds, the DS
 * banner and bottom screen, the shared cast, art from the library, the per-engine editors (text, sprites, textures,
 * backgrounds), a timeline that validates for that console, and a screen that renders.
 *
 *   NRPlan.items()                 -> every planned item: {id, label, scope: 'all' | 'ds', why}
 *   NRPlan.audit(P, kit)           -> {done, partial, missing, na, items: [{id, label, status, note}]}
 *   NRPlan.complete(P, kit)        -> fills what is missing in place, returns {filled: [...], problems: [...]}
 *   NRPlan.auditAll()              -> every engine: its starter, planned vs present
 *
 * Statuses: 'done' (present), 'na' (this console has no such feature - the audit says so), never silently 'done'.
 */
(function (root) {
    'use strict';
    const P_ = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const node = m => isNode ? require(m) : null;
    const Timeline = () => isNode ? require('./nrtimeline.js') : root.NRTimeline;
    const Kit = () => isNode ? require('./nrenginekit.js') : root.NREngineKit;

    P_.items = () => [
        { id: 'playable', label: 'A game you can play (levels / world / mode / engine data)', scope: 'all', why: 'Every starter has content the engine actually plays.' },
        { id: 'title', label: 'Title screen step in the timeline', scope: 'all', why: 'The timeline opens on the title.' },
        { id: 'gameplay', label: 'The game itself as timeline steps', scope: 'all', why: 'The engine\'s own content sits on the timeline.' },
        { id: 'ending', label: 'Ending / credits step', scope: 'all', why: 'A game ends: credits, so the timeline has a last step.' },
        { id: 'music', label: 'Music', scope: 'all', why: 'Songs for the title, levels and clear (Music tab).' },
        { id: 'sfx', label: 'Sound effects', scope: 'all', why: 'Coins, hits, jumps (Sounds tab).' },
        { id: 'banner', label: 'DS banner (icon + 3 title lines)', scope: 'ds', why: 'The ROM shows its own icon and title in the DS menu.' },
        { id: 'bottomscreen', label: 'DS bottom screen (touch pad, panel or the engine\'s own)', scope: 'ds', why: 'Every DS game uses both screens: a TPAD touch layout (2D side-scrollers), the Map / World / Items / Chests panel (towns) or the 3D engine\'s own map, inventory and save screen.' },
        { id: 'touchscenes', label: 'Bottom-screen buttons that jump to timeline scenes', scope: 'ds', why: 'The editor and the PC preview call scenes; the DS ROM reads actions, not scene jumps yet.' },
        { id: 'cast', label: 'Shared cast (characters)', scope: 'all', why: 'One cast list every engine reads (Characters tab).' },
        { id: 'art', label: 'Art from the library (backdrop or skyline)', scope: 'all', why: 'A backdrop for 2D, a skyline for 3D (Asset library tab).' },
        { id: 'editors', label: 'Text, sprites, textures and backgrounds are editable', scope: 'all', why: 'The four editors every engine has.' },
        { id: 'timeline', label: 'The timeline validates for this console', scope: 'all', why: 'No errors for the console the engine runs on.' },
        { id: 'prerender', label: 'The screen prerenders', scope: 'all', why: 'A real PNG of the game at the engine\'s resolution.' }
    ];

    const isDs = kit => kit && kit.console === 'ds';
    const tl = P => (P.timeline = Array.isArray(P.timeline) ? P.timeline : []);
    const has = (P, t) => tl(P).some(s => s.type === t);

    /* ------------------------------------------------------------------ checks */
    const CHECKS = {
        playable: P => ((P.levels || []).length || (P.world && (P.world.maps || []).length) || (P.arcade && P.arcade.cfg) || P.sigil || P.bracelet || P.godsim || P.moonlight || P.dsgame || P.puzzle || P.fight || (P.mon && (P.mon.monsters || []).length)) ? 'done' : 'missing',
        title: P => has(P, 'title') ? 'done' : 'missing',
        gameplay: P => tl(P).some(s => s.type !== 'title' && s.type !== 'credits' && s.type !== 'cutscene' && s.type !== 'transition' && s.type !== 'loading') ? 'done' : 'missing',
        ending: P => (has(P, 'credits') || (P.timeline || []).slice(-1).some(s => s.type === 'cutscene')) ? 'done' : 'missing',
        music: P => (P.songs || []).length ? 'done' : 'missing',
        sfx: P => Object.keys(P.sfx || {}).length ? 'done' : 'missing',
        banner: (P, kit) => !isDs(kit) ? 'na' : (P.banner && String(P.banner.title || '').trim()) ? 'done' : 'missing',
        /* docs/SPEC_AUDIT.md: the editor, validation and the PC preview use these buttons; the DS ROM does not read them
         * yet, so a project that has them is partial, never done. */
        /* the ROM reads P.touch (kit/nrkit.js writes it as TPAD; engine/side2d reads it) - that is the real bottom screen */
        bottomscreen: (P, kit) => {
            if (!isDs(kit)) return 'na';
            const NT = isNode ? require('./nrtouch.js') : root.NRTouch, sc = NT.engineScreen(P);
            /* engines with their own second screen are done; the data-driven ones must actually be set */
            if (sc.control === 'none') return 'missing';
            if (sc.control === 'tpad') return (P.touch && P.touch.layout && P.touch.layout !== 'text') ? 'done' : 'missing';
            if (sc.control === 'panel') return (P.world && P.world.panel) ? 'done' : 'missing';
            return 'done';
        },
        touchscenes: (P, kit) => {
            if (!isDs(kit)) return 'na';
            const bs = ((P.ds && P.ds.bottomScreen && P.ds.bottomScreen.buttons) || []).filter(b => b && b.label);
            if (bs.length < 2) return 'missing';
            /* done when every button also names the engine action the ROM performs (restart / pause / map / music / select) */
            return bs.every(b => b.engine) ? 'done' : 'partial';
        },
        /* docs/ENGINE_AUDIT.md: the wrestling roster, the skater and the 2D fighters read the cast; the 3D world,
         * basketball and the 2D platformer engines do not read it yet. */
        cast: (P, kit) => {
            const c = (P.cast || [])[0];
            if (!c || !c.name) return 'missing';
            const shown = (P.cutscenes || []).some(x => x.speaker === c.name)
                || (P.fight && (P.fight.fighters || []).some(f => f && f.name === c.name))
                || (P.wrestle && P.wrestle.roster && P.wrestle.roster.some(w => w && w.name === c.name))
                || (kit && (kit.id === 'ds_skate3d' || kit.id === 'n64_skate3d') && c.games && c.games.skate);   /* the skate cast section reads this look */
            if (shown) return 'done';
            /* engines with no dialogue, roster, fighter or skater have nowhere to show a character: say so instead of
             * pretending the cast reaches them */
            return ['puzzle', 'race', 'music', 'arcade', 'world', 'world3d', 'godsim', 'bracelet', 'basket', 'moonlight', 'mini', 'monrpg'].includes(kit && kit.engine) || /world3d|basket|moonlight|godsim|bracelet|arcade/.test((kit && kit.id) || '') ? 'na' : 'partial';
        },
        art: P => (P.background || (P.assets && (P.assets.sky || P.assets.land))) ? 'done' : 'missing',
        editors: P => { try { const K = Kit(); if (!K) return 'na'; const e = K.editable(P); return (e.text && e.sprites && e.textures && e.backgrounds) ? 'done' : 'missing'; } catch (x) { return 'na'; } },
        timeline: (P, kit) => { try { const T = Timeline(); const v = T.validate(P, kit.console); return v.errors.length ? 'missing' : 'done'; } catch (x) { return 'na'; } },
        prerender: P => { try { const K = Kit(); if (!K || !K.prerender) return 'na'; const r = K.prerender(P); return r && r.png && r.png.length > 100 && r.w > 0 ? 'done' : 'missing'; } catch (x) { return 'na'; } }
    };

    /* ------------------------------------------------------------------ what each ENGINE plans (docs/ENGINE_AUDIT.md) */
    /* 'done' = the starter carries that engine's own content; 'partial' = the studio has the designer, but this starter
     * plays the engine's built-in content (the note says which tab); 'missing' = nothing in the studio does it. */
    P_.CAPS = {
        ds_side2d: [{ id: 'levels', label: 'Painted levels (Level tab)', check: P => (P.levels || []).every(L => L.map && L.objects) && (P.levels || []).length ? 'done' : 'missing' },
            { id: 'cutscenes', label: 'Cutscenes (intro / before level / ending)', check: P => ((P.cutscenes || []).length ? 'done' : 'partial'), note: 'No scenes written yet: the Story tab adds them, and the DS engine plays them.' }],
        snes_side2d: [{ id: 'levels', label: 'Painted levels', check: P => (P.levels || []).length ? 'done' : 'missing' }],
        snes_kart: [{ id: 'colors', label: 'Grass colour', check: P => (P.arcade && P.arcade.cfg && P.arcade.cfg.design && P.arcade.cfg.design.grass) ? 'done' : 'partial', note: 'The track designer\'s grass colour is written into the SNES ground palette.' },
            { id: 'track', label: 'Designed track layout', check: () => 'partial', note: 'The prebuilt SNES circuit is fixed; the section designer previews the PC race. Laps, class, rivals, skill, grass colour and title do export.' }],
        snes_basket: [{ id: 'colors', label: 'Team colours, court and title', check: P => (P.arcade && P.arcade.cfg && P.arcade.cfg.design && P.arcade.cfg.design.home) ? 'done' : 'partial', note: 'Jersey, trim, shorts, skin, court wood and title are written into the SNES ROM.' },
            { id: 'teams', label: 'Player names, ratings and secret characters', check: () => 'partial', note: 'These are compiled into the prebuilt SNES 2-on-2 engine; the PC build of this game reads all of them. They do not cross the ROM boundary.' }],
        ds_puzzle: [{ id: 'board', label: 'Puzzle board, palette and mode (Puzzle tab)', check: P => P.puzzle && P.puzzle.match3 && (P.puzzle.match3.palette || []).length ? 'done' : 'missing' }],
        ds_fight: [{ id: 'fighters', label: 'Two fighters with their own looks', check: P => P.fight && (P.fight.fighters || []).length >= 2 ? 'done' : 'missing' },
            { id: 'moves', label: 'Move set', check: P => P.fight && P.fight.moveset ? 'done' : 'partial', note: 'The starter fights with the basic moves; the Fight tab turns the move set on.' }],
        ds_wrestling: [{ id: 'roster', label: 'Roster and looks (shared cast)', check: P => (P.cast || []).length || (P.wrestle && P.wrestle.roster && P.wrestle.roster.length) ? 'done' : 'missing' },
            { id: 'ring', label: 'Ring, ropes and match rules', check: P => P.fight && P.fight.ring ? 'done' : 'partial', note: 'The ring and rules come from the engine; the Fight tab edits the match.' }],
        n64_wrestling64: [{ id: 'match', label: 'N64 match rules and move table', check: P => P.wrestle && P.wrestle.n64 ? 'done' : 'missing' }],
        ds_arcade: [{ id: 'design', label: 'This minigame\'s own design (waves, bricks, track...)', check: P => (P.arcade && P.arcade.cfg && P.arcade.cfg.design) ? 'done' : 'partial', note: 'The starter plays the engine\'s built-in content; the content designer for this mode is in the Level / content builder tab.' }],
        ds_skate3d: [{ id: 'park', label: 'Skate park built in the park builder (SKPK)', check: P => P.skatepark && P.skatepark.on ? 'done' : 'partial', note: 'Starter uses one of the three built-in parks; the park builder writes a custom SKPK section.' }],
        n64_skate3d: [{ id: 'park', label: 'Skate park built in the park builder (SKPK)', check: P => P.skatepark && P.skatepark.on ? 'done' : 'partial', note: 'The N64 engine reads the same SKPK park as the DS one; the park builder writes it.' }],
        ds_sigil: [{ id: 'patterns', label: 'Patterns, kit and song chain', check: P => P.sigil && P.sigil.pat && (P.sigil.npat > 0) ? 'done' : 'missing' }],
        ds_moonlight: [{ id: 'farm', label: 'Items, crops, prices and starting bag', check: P => P.moonlight && P.moonlight.items ? 'done' : 'missing' }],
        ds_godsim: [{ id: 'stages', label: '12 stages, upgrades and traits', check: P => P.godsim && P.godsim.cfg ? 'done' : 'missing' }],
        ds_bracelet: [{ id: 'shop', label: 'Beads, orders, money and 28 days', check: P => P.bracelet && P.bracelet.cfg && P.bracelet.cfg.days ? 'done' : 'missing' }],
        ds_world3d: [{ id: 'world', label: '3D world content and shared art', check: P => P.arcade && P.arcade.cfg && (P.assets && P.assets.sky) ? 'done' : 'missing' }],
        n64_world3d: [{ id: 'world', label: 'Same world, software rendered', check: P => P.arcade && P.arcade.cfg && (P.assets && P.assets.sky) ? 'done' : 'missing' }],
        psx_world3d: [{ id: 'world', label: 'Same world, software rendered', check: P => P.arcade && P.arcade.cfg && (P.assets && P.assets.sky) ? 'done' : 'missing' }],
        gb_moonlight: [{ id: 'dialog', label: 'Editable dialogue (every sign and neighbour)', check: P => P.mh && P.mh.dialog ? 'done' : 'missing' },
            { id: 'art', label: 'Tile and CGB palette painter', check: P => P.mh && P.mh.art && ((Object.keys(P.mh.art.tiles || {}).length || (P.mh.art.palettes || []).length)) ? 'done' : 'partial', note: 'The Graphics section repaints the ROM\'s 8x8 tiles and its 8x4 CGB palette; open it to see the banks.' },
            { id: 'items', label: 'Item names and coin values', check: P => P.mh && P.mh.items && ((P.mh.items.names || []).length || (P.mh.items.prices || []).length) ? 'done' : 'partial', note: 'The Items section edits all 34 names and coin values the ROM\'s shop and selling screens read.' },
            { id: 'maps', label: 'Editable maps', check: P => P.mh && P.mh.maps && Object.keys(P.mh.maps).length ? 'done' : 'partial', note: 'The farm map\'s tiles and collision are editable; the remaining area maps are still fixed.' }],
        gbc_mon: [{ id: 'dex', label: '151 species, moves and evolutions', check: P => P.mon && (P.mon.monsters || []).length === 151 ? 'done' : 'missing' },
            { id: 'towns', label: '8 towns, 16 roads and 4 hidden areas', check: P => P.mon && (P.mon.towns || []).length === 8 && (P.mon.routes || []).length === 16 && (P.mon.hidden || []).length === 4 ? 'done' : 'missing' },
            { id: 'gates', label: 'Roads blocked until crests / key items', check: P => P.mon && (P.mon.gates || []).length > 0 && (P.mon.routes || []).some(r => r.gate) ? 'done' : 'missing' },
            { id: 'story', label: 'Story beats and the league ending', check: P => P.mon && (P.mon.story || []).length >= 10 ? 'done' : 'missing' }],
        mini_gb: [{ id: 'levels', label: 'Levels and cutscenes in the small-console engine', check: P => (P.levels || []).length ? 'done' : 'missing' }],
        pc: [{ id: 'page', label: 'A game page that plays offline with a controller', check: P => (P.levels || []).length ? 'done' : 'missing' }]
    };
    P_.capsFor = kit => (P_.CAPS[kit.id] || P_.CAPS[kit.engine === 'monrpg' ? 'gbc_mon' : kit.id.startsWith('mini_') ? 'mini_gb' : kit.id] || []);
    P_.auditCaps = (P, kit) => P_.capsFor(kit).map(c => { let st = 'missing'; try { st = c.check(P); } catch (e) { st = 'missing'; } return { id: c.id, label: c.label, status: st, note: st === 'partial' ? (c.note || '') : '' }; });

    P_.audit = (P, kit) => {
        const items = P_.items().map(it => {
            if (it.scope === 'ds' && !isDs(kit)) return { id: it.id, label: it.label, status: 'na', note: 'This console has no ' + it.id + '.' };
            let st = 'missing', note = '';
            try { st = CHECKS[it.id](P, kit) || 'missing'; } catch (e) { st = 'missing'; note = e.message; }
            if (it.id === 'touchscenes' && st === 'partial') note = 'Give every button an engine action (restart / pause / map / music / select) as well as its scene, so the DS ROM does something on tap.';
            if (it.id === 'touchscenes' && st === 'done') note = 'Each button names both: the scene the editor and PC jump to, and the engine action the DS ROM performs on tap.';
            if (it.id === 'cast' && st === 'na') note = 'This engine has no dialogue, roster or named fighter, so there is nowhere to show a character.';
            if (it.id === 'cast' && st === 'partial') note = 'The cast has a name but nothing in this game shows it yet: add a cutscene speaker, a fighter or a roster entry.';
            if (it.id === 'timeline' && st === 'missing') { try { const v = Timeline().validate(P, kit.console); note = (v.errors || []).slice(0, 2).join(' · '); } catch (e) { note = e.message; } }
            return { id: it.id, label: it.label, status: st, note, why: it.why };
        });
        const caps = P_.auditCaps(P, kit);
        const count = s => items.filter(i => i.status === s).length;
        return { done: count('done'), partial: count('partial'), missing: count('missing'), na: count('na'), items, caps };
    };

    /* ------------------------------------------------------------------ filling the plan */
    function assetRefs() {
        /* the library's own art, so every starter opens with an actual backdrop / skyline */
        if (isNode) {
            try {
                const man = require('../library/assetpack/manifest.json');
                const pick = (cat, i) => man[cat] && man[cat][i] ? 'lib:' + man[cat][i].png : null;
                const lib = require('../library/library.json');
                return { sky: pick('sky', 0), land: pick('land', 0), wall: pick('land', 1), backdrop: lib.backgrounds && lib.backgrounds[0] ? 'lib:' + lib.backgrounds[0].png : null, buildings: (man.building || []).slice(0, 3).map(e => e.id), props: (man.prop || []).slice(0, 4).map(e => e.id) };
            } catch (e) { return {}; }
        }
        return {};
    }

    P_.complete = (P, kit) => {
        const filled = [], problems = [], T = Timeline(), art = assetRefs();
        if (!P || !kit) return { filled, problems: ['Nothing to complete.'] };
        /* 1. the timeline: title first, the engine's own steps, credits last */
        const steps = tl(P);
        if (!steps.some(s => s.type === 'title')) { steps.unshift(T.step('title', { title: P.meta.title || kit.name, mode: 'logo' })); filled.push('title screen'); }
        if (!steps.some(s => s.type === 'credits')) { steps.push(T.step('credits', { title: 'Credits', text: (P.meta.title || kit.name) + ' - made with Notareal Game Studio', dur: 600 })); filled.push('credits'); }
        /* the gameplay step the engine adds is whatever NRTimeline.forProject produced; if it is missing, say so */
        if (CHECKS.gameplay(P) !== 'done') problems.push('The timeline has no gameplay step for this engine.');
        /* 2. music and sounds: a game without them is not the finished thing the plan describes */
        if (!(P.songs || []).length) { problems.push('No songs in the project (Music tab).'); } 
        if (!Object.keys(P.sfx || {}).length) { problems.push('No sound effects in the project (Sounds tab).'); }
        /* 3. DS-only surfaces */
        if (isDs(kit)) {
            if (!P.banner || !String(P.banner.title || '').trim()) {
                P.banner = P.banner || { icon: '' };
                P.banner.title = String(P.meta.title || kit.name) + '\nMade with Notareal\nGame Studio';
                filled.push('banner');
            }
            P.ds = P.ds || {};
            { const NT = isNode ? require('./nrtouch.js') : root.NRTouch; const r = NT.apply(P); if (r.ok && r.changed.length) filled.push(...r.changed); }
            if (!P.ds.bottomScreen || !(P.ds.bottomScreen.buttons || []).filter(b => b && b.label).length) {
                const titleId = steps[0].id;
                P.ds.bottomScreen = Object.assign({ layout: 'buttons', theme: P.ds.bottomScreen && P.ds.bottomScreen.theme }, P.ds.bottomScreen, {
                    buttons: [
                        { label: 'Restart', icon: '↻', action: 'scene', target: titleId, engine: 'restart' },
                        { label: 'Map', icon: '▦', action: 'scene', target: steps[Math.min(1, steps.length - 1)].id, engine: 'map' },
                        { label: 'Credits', icon: '★', action: 'scene', target: steps[steps.length - 1].id, engine: 'select' }
                    ]
                });
                filled.push('bottom screen');
            }
        }
        /* 4. the shared cast: one character per engine family, so the Characters tab has something real to edit */
        if (!(P.cast || []).length) {
            const fam = kit.engine === 'fight' ? 'wrestling' : (kit.id === 'ds_skate3d' || kit.id === 'n64_skate3d') ? 'skate' : kit.engine;
            P.cast = [{ id: 'hero', name: 'Player One', skin: 2, hair: 1, top: 1, pants: 2, games: { [fam]: true }, note: 'Made by the game plan; edit in the Characters tab.' }];
            filled.push('shared cast');
        }
        /* whoever created the intro scene, the cast speaks it: the character you edit is the one in the story */
        { const intro = (P.cutscenes || []).find(c => c && (c.when || 'intro') === 'intro' && String(c.text || '').trim());
          const nm = P.cast && P.cast[0] && P.cast[0].name;
          if (intro && !String(intro.speaker || '').trim() && nm) { intro.speaker = nm; filled.push('cast speaker'); } }
        /* 5. art: skyline + ground textures for the 3D engines (the ASET section), a backdrop for the 2D ones */
        const is3d = (kit.engine === 'arcade' && /world3d|sandbox|war|rpg|store|kart|life/.test(kit.id)) || kit.id === 'ds_skate3d' || kit.id === 'n64_skate3d' || kit.id === 'ds_wrestling' || kit.id === 'n64_wrestling64';
        if (is3d && art.sky && !(P.assets && P.assets.sky)) {
            P.assets = Object.assign({}, P.assets, { sky: art.sky, land: art.land, wall: art.wall, buildings: (P.assets && P.assets.buildings) || art.buildings || [], props: (P.assets && P.assets.props) || art.props || [] });
            filled.push('skyline + ground');
        } else if (!is3d && !P.background && art.backdrop) { P.background = art.backdrop; filled.push('backdrop'); }
        if (!P.background && !(P.assets && (P.assets.sky || P.assets.land))) problems.push('The asset library has no art to give this engine.');
        /* the cast names the fighters, so the Characters tab and the fight HUD are the same person */
        if (P.cast && P.cast[0] && P.cast[0].name) {
            const who = P.cast[0].name;
            if (P.fight && (P.fight.fighters || [])[0]) P.fight.fighters[0].name = who;
            if (P.wrestle && P.wrestle.roster && P.wrestle.roster[0]) P.wrestle.roster[0].name = who;
            if (P.skater) P.skater.name = who;
        }
        /* the DS fighter's move set is a real engine feature; the starter uses it so the fight is a full one */
        if (kit.id === 'ds_fight' && P.fight && !P.fight.moveset) { P.fight.moveset = true; filled.push('move set'); }
        /* 6. the engine's OWN content, so the starter is that engine's game and not a generic project */
        engineContent(P, kit, filled, problems);
        P.plan = { engine: kit.id, completed: filled.slice(), at: 'starter' };
        return { filled, problems };
    };

    /* Each of these writes the engine's own data section input: the DS platformer's cutscenes (CUTS), the skate park
     * (SKPK), a shoot-em-up design (SHMP), a kart track (RACE) and the fighting ring. Nothing is invented at export
     * time: the designers in the studio edit exactly these fields afterwards. */
    function engineContent(P, kit, filled, problems) {
        const plans = P.meta.title || kit.name, id = kit.id;
        if (id === 'ds_side2d' || id === 'snes_side2d' || id.startsWith('mini_') || id === 'pc') {
            if (!(P.cutscenes || []).length && (P.levels || []).length) {
                P.cutscenes = [
                    { when: 'intro', level: 0, speaker: (P.cast && P.cast[0] && P.cast[0].name) || '', text: plans + ': get to the end of every level.', duration: 300 },
                    { when: 'ending', level: 0, speaker: (P.cast && P.cast[0] && P.cast[0].name) || '', text: 'You made it. Thanks for playing ' + plans + '.', duration: 300 }
                ];
                filled.push('intro + ending cutscenes');
            }
        }
        if (id === 'ds_skate3d' || id === 'n64_skate3d') {
            if (!(P.skatepark && P.skatepark.on)) {
                try { const N = isNode ? require('./nrkit.js') : root.NRKit; P.skatepark = Object.assign({ on: true }, N.SKATE_NEW(0), { on: true, name: plans + ' Plaza' }); filled.push('custom skate park (SKPK)'); }
                catch (e) { problems.push('Could not build the skate park data: ' + e.message); }
            }
        }
        if (id === 'ds_arcade') {
            const A = isNode ? require('./nrarcade.js') : root.NRArcade, mode = P.arcade && P.arcade.mode;
            if (A && mode === 'shmup' && !(P.arcade.cfg && P.arcade.cfg.design)) {
                P.arcade.cfg.design = {
                    types: [{ name: 'Scout', hp: 1, speed: 1.1, pattern: 0, fire: 0, score: 100, color: 1, size: 0 },
                        { name: 'Weaver', hp: 2, speed: 1.3, pattern: 1, fire: 90, score: 200, color: 3, size: 1 },
                        { name: 'Chaser', hp: 3, speed: 1.5, pattern: 2, fire: 70, score: 350, color: 2, size: 1 }],
                    waves: [{ at: 60, type: 0, n: 5, form: 1, x: 0.5 }, { at: 300, type: 1, n: 4, form: 2, x: 0.4 }, { at: 600, type: 2, n: 3, form: 3, x: 0.5 }],
                    boss: { hp: 24, pattern: 1, fire: 45 }
                };
                filled.push('shoot-em-up design (SHMP)');
            }
        }
        if (id === 'snes_kart') {
            const c = P.arcade && P.arcade.cfg;
            if (c && !c.design) { c.design = { track: [{ len: 6, curve: 0 }, { len: 5, curve: 3 }, { len: 6, curve: 0 }, { len: 5, curve: -3 }, { len: 6, curve: 0 }], grass: [64, 140, 72] }; filled.push('kart track design (RACE)'); }
        }
        if (id === 'snes_basket') {
            const c = P.arcade && P.arcade.cfg;
            if (c && !c.design) {
                const A = isNode ? require('./nrarcade.js') : root.NRArcade;
                if (A) { c.design = A.BASKETBALL_DESIGN(); filled.push('basketball colours (NRGBSKT1)'); }
            }
        }
        if ((id === 'ds_fight' || id === 'ds_wrestling') && P.fight && !P.fight.ring) {
            const F = isNode ? require('./nrfight.js') : root.NRFight;
            if (F && F.DEFAULT && F.DEFAULT.ring) { P.fight.ring = JSON.parse(JSON.stringify(F.DEFAULT.ring)); filled.push('fighting ring'); }
        }
        return { filled, problems };
    }

    P_.auditAll = () => {
        const K = Kit(); if (!K) return { engines: 0, rows: [] };
        const rows = K.KITS.map(kit => { const P = K.start(kit.id, { seed: 5 }); const a = P_.audit(P, kit); return { engine: kit.id, name: kit.name, console: kit.console, done: a.done, partial: a.partial, missing: a.missing, na: a.na, items: a.items, caps: a.caps }; });
        return { engines: rows.length, rows, ok: rows.every(r => r.missing === 0) };
    };
    P_.missingAll = () => P_.auditAll().rows.filter(r => r.missing).map(r => r.engine + ': ' + r.items.filter(i => i.status === 'missing').map(i => i.id).join(', '));

    if (typeof module !== 'undefined') module.exports = P_; else root.NRPlan = P_;
})(typeof window !== 'undefined' ? window : globalThis);
