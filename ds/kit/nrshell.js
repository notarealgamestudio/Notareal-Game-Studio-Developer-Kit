/* nrshell.js - the game shell every game type gets, on every console.
 *
 * A pair of (game type x console) is only a game if it opens like one: a title, a menu with something to choose,
 * a story that says who you are and what you are doing, and an ending with credits. This module writes that shell
 * into the project and checks it, for all 430 pairs, without pretending a feature an engine cannot draw.
 *
 * Where it ends up:
 *   - P.meta.title / tagline, P.story {intro, goal, ending}, P.credits: read by every kit (engine kit text, title cards).
 *   - P.menu.items: the start menu, editable in the Story tab and shipped as data.
 *   - P.timeline: title -> story card -> the game -> credits. On the DS arcade engine the timeline IS the scene
 *     router (NR.buildDSScenes -> SCNS), so the title, story and credits cards really are screens in the ROM.
 *   - P.cutscenes: intro and ending for the engines that draw CUTS (DS/SNES/PC/2D mini).
 *
 *   NRShell.complete(P, engine) -> {filled[], problems[]}
 *   NRShell.audit(P)            -> {ok, missing[]}
 *   NRShell.set(P, path, value) -> true
 */
(function (root) {
    'use strict';
    const S = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';

    const MENU = [['Start', 'play'], ['Story', 'story'], ['How to play', 'help'], ['Credits', 'credits']];

    /* Story presets are deliberately engine-shaped: a puzzle game should not open like a platformer.
       Every string is original; the player can replace any of it in the Story tab or with NRShell.set. */
    const STORY = {
        side2d: {
            name: '2D platformer',
            intro: 'The morning train into {title} never arrived. You wake at the edge of the Sunken Kingdom with one map, one empty satchel and a trail of broken lanterns leading toward the old capital.',
            goal: 'Cross the kingdom\u2019s four regions, wake the lost beacons, and reach the capital before the tide floods the last road home.',
            ending: 'The final beacon burns again. The road home is open, the people of {title} are safe, and the sun finally reaches the valley. Thanks for playing.'
        },
        world: {
            name: 'World / RPG',
            intro: 'A sealed letter arrives with your name on it and a map drawn in a hand you thought you had buried. {title} is a land of small towns, old roads and promises that outlived the people who made them.',
            goal: 'Follow the map, earn the trust of each settlement, and decide who will hold the valley when the old order finally falls.',
            ending: 'The road ends where it began, but the valley is changed. Your choices are written into {title}\u2019s future, and the next traveller will hear your name. Thanks for playing.'
        },
        puzzle: {
            name: 'Puzzle',
            intro: 'Every night the same pattern appears in the window of {title}: a grid of lights, one missing piece, and a message that vanishes before you can read it twice.',
            goal: 'Clear the board, solve the pattern and uncover who has been sending the messages before the last light goes out.',
            ending: 'The final pattern clicks into place. The message is yours now, and the window is dark for the first time in years. Thanks for playing.'
        },
        fight: {
            name: 'Fighting',
            intro: 'The bell in the old arena has rung for a challenger nobody expected. {title} has one night, one ring and a crowd that remembers every mistake.',
            goal: 'Learn your opponent\u2019s rhythm, survive the rounds and claim the belt without losing the person you were before the fight.',
            ending: 'The arena falls quiet, then roars. You leave the belt on the mat and walk out with the only thing that mattered. Thanks for playing.'
        },
        music: {
            name: 'Music maker',
            intro: 'The Hollow has lost its sound. In {title}, every street is a stage and every empty speaker is waiting for a song that can wake the town.',
            goal: 'Build a set from the city\u2019s broken rhythms, chain the patterns into a song, and play it loud enough to bring the Hollow back.',
            ending: 'The last pattern loops into the night and the Hollow answers with a thousand small lights. The song is yours now. Thanks for playing.'
        },
        bracelet: {
            name: 'Bracelet / life sim',
            intro: 'You inherit a tiny bead shop in {title}, a box of mismatched threads and a note: \u201cMake something people keep.\u201d The town is full of people with stories they have not told yet.',
            goal: 'Build the shop, learn what each customer needs, and turn one small counter into the place everyone comes back to.',
            ending: 'The shop window glows late into the evening. Your bracelets are on wrists all over town, and the note finally makes sense. Thanks for playing.'
        },
        godsim: {
            name: 'God sim',
            intro: 'A single spark opens in the dark. In {title} you are the hand behind the first fire, the first sea, the first creature that looks up and wonders who made the sky.',
            goal: 'Guide life from the first cell to the final age, balancing growth, wonder and the survival of everything you have made.',
            ending: 'The universe you tended looks back at you. Whatever it becomes next, it carries your choices. Thanks for playing.'
        },
        race: {
            name: 'Racing',
            intro: 'The last open road in {title} is closing at sunrise. One race, one impossible route, and a starting grid full of people who have never lost it.',
            goal: 'Master every corner, use the road and the rivals, and cross the final line before the gates close for good.',
            ending: 'The engine cuts out at the finish. Behind you the road is empty, ahead the horizon is open. You made it. Thanks for playing.'
        },
        fps: {
            name: 'Shooter',
            intro: 'The radio goes dead at exactly 04:12. {title} is a city of locked doors, broken lights and a signal that should not be coming from inside the walls.',
            goal: 'Push through the occupied sectors, recover the source of the signal and get your squad out before the city is sealed.',
            ending: 'The signal dies, the doors open, and the city takes its first clean breath in years. Your squad walks out together. Thanks for playing.'
        },
        skate: {
            name: 'Skate / trick sports',
            intro: 'The city is rebuilding {title} one block at a time, and the only thing it has not paved over is the old skate park. Tonight it belongs to whoever can still land the line.',
            goal: 'Link grinds, grabs and manuals across the park, hit the session goal and put your name on the last wall before sunrise.',
            ending: 'The last trick lands clean. The park erupts, the sun comes up, and the city remembers why it kept the concrete. Thanks for playing.'
        },
        sandbox3d: {
            name: '3D platformer',
            intro: 'The stars above {title} are going out one by one. A strange king has built his castle over the old mountain, and every road to the sky now ends in lava.',
            goal: 'Collect the stars, cross the lava course, climb the wall-kick tower and take the mountain back from the King Walker.',
            ending: 'The last star returns to the sky. The mountain is quiet, the lava cools, and {title} has its horizon back. Thanks for playing.'
        },
        side3d: {
            name: '3D side-scroller',
            intro: 'The old coastal railway of {title} has one line left, a broken bridge and a signal that keeps moving just ahead of you. The city is waiting for the last train.',
            goal: 'Run the line from end to end, clear the gaps and reach the station before the storm takes the tracks.',
            ending: 'The last train pulls in under its own power. The station lights come on, one after another, all the way home. Thanks for playing.'
        },
        store3d: {
            name: 'Store / job sim',
            intro: 'The night shift at {title} starts with three customers, one broken register and a storeroom nobody has cleaned since the last manager vanished.',
            goal: 'Keep the shop open, learn the stock, handle every customer and survive until the morning handover.',
            ending: 'The sun rises on a clean counter and a full shelf. The next shift walks in, and for the first time the shop feels like it will make it. Thanks for playing.'
        },
        warfare3d: {
            name: 'Warfare',
            intro: 'The front has moved into {title} overnight. The streets are empty, the radio is compromised, and command needs one squad to hold the line until the convoy gets out.',
            goal: 'Take the strongpoints, protect the convoy and break the enemy\u2019s hold on the city before the last bridge is lost.',
            ending: 'The convoy clears the bridge. Behind it, the city is quiet, and the line holds long enough for morning. Thanks for playing.'
        },
        rpg3d: {
            name: '3D RPG',
            intro: 'The wasteland around {title} has one working settlement and one working lie: that the old world can be rebuilt exactly as it was. You arrive with a broken radio and a name someone still remembers.',
            goal: 'Scavenge, trade, take sides and find the truth buried under the settlement before the next raid arrives.',
            ending: 'The settlement\u2019s lights stay on through the night. The wasteland is still out there, but it is no longer the only story. Thanks for playing.'
        },
        life3d: {
            name: 'Life sim',
            intro: 'You arrive in {title} with a suitcase, a notebook of designs and a key to a shop that has been closed for three years. Everyone in town has an opinion about what you should do with it.',
            goal: 'Meet the town, build the business, design something people love and make the shop part of the town\u2019s life again.',
            ending: 'The shop is full, the town is louder, and the notebook is almost out of pages. You are not a visitor anymore. Thanks for playing.'
        },
        sports: {
            name: 'Sports',
            intro: 'The season in {title} comes down to one final match, one packed stand and a team that has spent all year learning how to play for each other.',
            goal: 'Read the other side, make the plays that matter and win the final without forgetting why the team started.',
            ending: 'The final whistle goes and the stand comes down around you. The trophy is small; the season was not. Thanks for playing.'
        },
        arcade: {
            name: 'Arcade',
            intro: 'One coin, one life and a high score that has stood in {title} for longer than anyone can remember. The machine is waiting.',
            goal: 'Clear every wave, keep the combo alive and put your initials above the oldest name on the board.',
            ending: 'The board blinks, accepts three new letters and goes quiet. Somebody else will be along to try. Thanks for playing.'
        },
        military: {
            name: 'Military shooter',
            intro: 'Command has lost contact with {title}. The compound is dark, the extraction window is closing, and the only people still answering the radio are the ones who were supposed to be captured.',
            goal: 'Clear the compound, recover the black file and reach extraction before the last window closes.',
            ending: 'The chopper lifts off with the file and the squad. Below, the compound goes dark, and the war finally has a full stop. Thanks for playing.'
        },
        paint: {
            name: 'Coloring book',
            intro: 'A blank page, a box of colours and a rainy afternoon in {title}. Every page in the book is a small world waiting for someone to decide what it looks like.',
            goal: 'Finish the pages, fill the world with colour and make the book yours from the first line to the last.',
            ending: 'The book closes on a page that did not exist before you opened it. Tomorrow there will be another blank page. Thanks for playing.'
        },
        default: {
            name: 'General',
            intro: '{title} opens on a small world with one problem and one person able to fix it.',
            goal: 'Get to the end of every level in {title}.',
            ending: 'The last flag is down and {title} is over. Thanks for playing.'
        }
    };
    const ALIAS = { platformer: 'side2d', platformer_3d: 'sandbox3d', sidescroller_3d: 'side3d', sidescroller: 'side2d',
        action_adventure: 'world', monster_rpg: 'world', jrpg: 'world', rpg_linear: 'world', open_world_2d: 'world', open_world_3d: 'world',
        farm_sim: 'world', survival_rpg: 'rpg3d', adventure_explore: 'world', puzzle_falling: 'puzzle', match3: 'puzzle',
        fighting: 'fight', wrestling: 'fight', brawler: 'fight', beat_em_up: 'fight', music_maker: 'music', crafting_sim: 'bracelet', god_sim: 'godsim',
        racing: 'race', kart_racing: 'race', shooter_fps: 'fps', shooter_tps: 'fps', military_shooter: 'military', rail_shooter: 'fps',
        shmup: 'arcade', breakout: 'arcade', rail: 'fps', maze: 'puzzle', memory: 'puzzle', falling: 'puzzle', sim: 'godsim', craft: 'bracelet',
        hoops: 'sports', basketball: 'sports', baseball: 'sports', combat: 'fight', trick_sports: 'skate', snowboarding: 'skate', bmx: 'skate', job_sim: 'store3d', coloring_book: 'paint',
        store3d: 'store3d', sandbox3d: 'sandbox3d', side3d: 'side3d', warfare3d: 'warfare3d', rpg3d: 'rpg3d', life3d: 'life3d' };
    const fill = (s, title) => String(s).replace(/\{title\}/g, title || 'this game');
    S.storyKey = (P, engine) => {
        P = P || {};
        const mode = P.arcade && P.arcade.mode;
        if (mode && STORY[mode]) return mode;
        if (mode && ALIAS[mode] && STORY[ALIAS[mode]]) return ALIAS[mode];
        if (engine && STORY[engine]) return engine;
        const g = P.genre && (STORY[P.genre] ? P.genre : ALIAS[P.genre]);
        return g && STORY[g] ? g : 'default';
    };
    S.storyFor = (P, engine) => { const id = S.storyKey(P, engine); return { id, name: STORY[id].name }; };
    S.presets = () => Object.keys(STORY).filter(id => id !== 'default').map(id => ({ id, name: STORY[id].name }));
    S.applyStory = (P, id) => {
        const key = STORY[id] ? id : S.storyKey(P);
        if (!P || !STORY[key]) return { ok: false, msg: 'There is no story preset called ' + id + '.' };
        const title = (P.meta && P.meta.title) || (P.arcade && P.arcade.cfg && P.arcade.cfg.title) || 'this game';
        const before = Object.assign({}, P.story || {}), d = S.defaults(title, P.genre, key, P);
        P.story = Object.assign({}, P.story || {}, d);
        if (P.menu) P.menu.about = d.goal;
        if (Array.isArray(P.cutscenes)) for (const c of P.cutscenes) if (c) {
            const when = c.when === 'ending' ? 'ending' : 'intro';
            if (c.shell || !c.text || c.text === before[when]) c.text = d[when];
        }
        if (Array.isArray(P.timeline)) for (const s of P.timeline) if (s && (s.type === 'cutscene' || s.kind === 'cutscene')) {
            if (!s.text || s.text === before.intro) { s.text = d.intro; if (Array.isArray(s.lines) && s.lines[0]) s.lines[0].text = d.intro; }
        }
        return { ok: true, key, name: STORY[key].name, story: P.story };
    };

    S.defaults = (title, genre, engine, P) => {
        const key = S.storyKey(Object.assign({ genre }, P || {}), engine);
        const d = STORY[key] || STORY.default;
        return { intro: fill(d.intro, title), goal: fill(d.goal, title), ending: fill(d.ending, title),
            credits: (title || 'This game') + ' was made with Notareal Game Studio. Design, art and music: you.' };
    };

    const blank = v => !v || !String(v).trim();

    /* write the shell into a project. Idempotent: what is already there is kept. */
    S.complete = (P, engine) => {
        if (!P) return { filled: [], problems: ['No project.'] };
        const filled = [], problems = [];
        const title = (P.meta && P.meta.title) || (P.arcade && P.arcade.cfg && P.arcade.cfg.title) || 'My Game';
        P.meta = P.meta || {}; if (blank(P.meta.title)) P.meta.title = title;
        if (blank(P.meta.tagline)) { P.meta.tagline = 'An original ' + (P.genre || 'game').replace(/_/g, ' ') + ' for ' + String(P.console || 'DS').toUpperCase(); filled.push('tagline'); }
        const d = S.defaults(title, P.genre, engine, P);
        P.story = Object.assign({}, d, P.story || {});
        for (const k of ['intro', 'goal', 'ending']) if (blank(P.story[k])) { P.story[k] = d[k]; filled.push('story ' + k); }
        if (blank(P.credits)) { P.credits = typeof P.story.credits === 'string' ? P.story.credits : d.credits; filled.push('credits'); }
        if (!P.menu || !Array.isArray(P.menu.items) || !P.menu.items.length) {
            P.menu = { title: title, items: MENU.map(([label, action]) => ({ label, action })), about: P.story.goal };
            filled.push('start menu');
        } else if (!P.menu.items.some(i => i && i.action === 'play')) {
            P.menu.items.unshift({ label: 'Start', action: 'play' }); filled.push('Start menu item');
        }
        /* the engines that draw cutscenes: a real intro and ending, not just fields */
        const CUT = ['side2d', 'mini', 'rpgmini', 'race', 'puzzle', 'fight'];
        if (CUT.includes(engine)) {
            P.cutscenes = Array.isArray(P.cutscenes) ? P.cutscenes : [];
            const who = (P.cast && P.cast[0] && P.cast[0].name) || '';
            if (!P.cutscenes.some(c => c && (c.when || 'intro') === 'intro' && !blank(c.text))) {
                P.cutscenes.unshift({ when: 'intro', level: 0, speaker: who, text: P.story.intro, duration: 300, shell: true }); filled.push('intro cutscene');
            }
            if (!P.cutscenes.some(c => c && c.when === 'ending' && !blank(c.text))) {
                P.cutscenes.push({ when: 'ending', level: 0, speaker: who, text: P.story.ending, duration: 300, shell: true }); filled.push('ending cutscene');
            }
            /* the character from the Characters tab speaks the intro, so editing the cast changes the story */
            const intro = P.cutscenes.find(c => c && (c.when || 'intro') === 'intro' && !blank(c.text));
            if (intro && blank(intro.speaker) && who) { intro.speaker = who; filled.push('cast speaker'); }
        }
        /* the timeline: title, the story, the game, the credits. The DS arcade engine turns this into SCNS screens. */
        const TL = isNode ? require('./nrtimeline.js') : root.NRTimeline;
        if (TL && TL.step) {
            P.timeline = Array.isArray(P.timeline) ? P.timeline : [];
            const kind = s => s && (s.type || s.kind);
            if (!P.timeline.some(s => kind(s) === 'title')) { P.timeline.unshift(TL.step('title', { title: 'Title screen', text: title })); filled.push('title step'); }
            if (!P.timeline.some(s => kind(s) === 'credits')) { P.timeline.push(TL.step('credits', { title: 'Credits', text: P.credits })); filled.push('credits step'); }
            if (!P.timeline.some(s => ['cutscene', 'dialogue'].includes(kind(s)))) {
                const at = P.timeline.findIndex(s => ['title', 'menu'].includes(kind(s))) + 1;
                P.timeline.splice(at, 0, TL.step('cutscene', { title: 'Story', text: P.story.intro, lines: [{ speaker: '', text: P.story.intro }] }));
                filled.push('story step');
            }
        }
        if (problems.length) return { filled, problems };
        return { filled, problems };
    };

    /* what a player would look for before calling it a game */
    S.audit = P => {
        const missing = [];
        if (!P) return { ok: false, missing: ['no project'] };
        if (blank(P.meta && P.meta.title)) missing.push('title');
        if (!P.story || blank(P.story.intro)) missing.push('story intro');
        if (!P.story || blank(P.story.goal)) missing.push('story goal');
        if (!P.story || blank(P.story.ending)) missing.push('story ending');
        if (blank(P.credits)) missing.push('credits');
        const it = (P.menu && P.menu.items) || [];
        if (it.length < 3) missing.push('a menu with at least three items');
        else if (!(it[0] && it[0].action === 'play')) missing.push('Start as the first menu item');
        const tl = P.timeline || [], kind = s => s && (s.type || s.kind);
        if (!tl.some(s => kind(s) === 'title')) missing.push('title on the timeline');
        if (!tl.some(s => kind(s) === 'credits')) missing.push('credits on the timeline');
        if (!tl.some(s => ['cutscene', 'dialogue'].includes(kind(s)))) missing.push('a story scene on the timeline');
        return { ok: missing.length === 0, missing };
    };

    /* edit one shell field by dotted path, the way the Story panel and the assistant do */
    S.set = (P, path, value) => {
        if (!P || !path) return false;
        const parts = String(path).split('.'), last = parts.pop();
        let o = P; for (const k of parts) { if (!o[k] || typeof o[k] !== 'object') o[k] = {}; o = o[k]; }
        o[last] = value;
        /* a story edit also reaches the cutscenes the shell wrote, so the ROM and the field agree */
        const intro = parts.join('.') === 'story' && last === 'intro', end = parts.join('.') === 'story' && last === 'ending';
        if ((intro || end) && Array.isArray(P.cutscenes)) for (const c of P.cutscenes) {
            if (c && c.shell && (c.when || 'intro') === (intro ? 'intro' : 'ending')) c.text = value;
        }
        return true;
    };

    S.MENU_ACTIONS = MENU.map(m => m[1]);
    if (typeof module !== 'undefined') module.exports = S; else root.NRShell = S;
})(typeof window !== 'undefined' ? window : globalThis);
