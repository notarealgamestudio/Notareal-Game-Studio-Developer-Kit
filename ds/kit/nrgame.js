/* nrgame.js - what belongs on the menu of each kind of game, and what each choice does.
 *
 * A menu is not four labels copied onto every project. The first row starts the game; the rows under it
 * are the modes that kind of game usually has. Every mode is a real session:
 *   arcade     one run
 *   campaign   three stages, each one harder
 *   endless    keep clearing stages until you lose
 *   timeattack a clock, then the run ends
 *   practice   no game over; the stage restarts
 *   zen        no game over, no clock
 *
 *   NRGameMenus.family(P)                 -> 'shooter' | 'platformer' | 'rpg' | ...
 *   NRGameMenus.defaultMenu(P, engine)    -> menu rows for that family
 *   NRGameMenus.modes(P)                  -> the mode choices in that menu
 *   NRGameMenus.session(P, choice)        -> { kind, stages, time, difficulty, ... }
 *   NRGameMenus.stageCfg(P, family, stage, session) -> per-stage engine config
 *   NRGameMenus.options(P) / setOption(P, key, value)
 *   NRGameMenus.scoreKey(P, mode) / highScores(P)
 *
 * It is browser-safe and has no DOM. The play menu, the shell writer and the tests share it.
 */
(function (root) {
    'use strict';
    const G = {};
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const slug = s => String(s == null ? '' : s).toLowerCase().replace(/[^a-z0-9]+/g, '_').replace(/^_|_$/g, '') || 'game';

    const FAMILY_NAME = {
        shooter: 'Shoot-em-up', platformer: '2D platformer', rpg: 'World / RPG', fight: 'Fighting',
        puzzle: 'Puzzle', race: 'Racing', sports: 'Sports', sim: 'Town / life sim',
        coloring: 'Coloring book', music: 'Music maker', action3d: '3D action', arcade: 'Arcade'
    };
    G.FAMILY_NAME = FAMILY_NAME;

    const ARCADE_FAMILY = {
        shmup: 'shooter', gradius: 'shooter', breakout: 'arcade', brawler: 'fight', maze: 'arcade', memory: 'puzzle',
        falling: 'puzzle', money: 'puzzle', race: 'race', fps: 'shooter', hoops: 'sports', rail: 'shooter',
        military: 'shooter', baseball: 'sports', basketball: 'sports', paint: 'coloring',
        sim: 'sim', godsim: 'sim', craft: 'sim', store: 'sim', park: 'sim', skate: 'sports',
        combat: 'race', sandbox3d: 'action3d', side3d: 'action3d', rpg3d: 'rpg',
        kartparty: 'race', drive: 'race'
    };
    G.ARCADE_FAMILY = ARCADE_FAMILY;

    function family(P, engine) {
        P = P || {};
        const a = P.arcade && P.arcade.mode;
        if (a) return ARCADE_FAMILY[a] || 'arcade';
        if (P.fight) return 'fight';
        if (P.puzzle) return 'puzzle';
        if (P.coloring) return 'coloring';
        if (P.sigil && String(P.genre || '') === 'music_maker') return 'music';
        if (P.miniMode === 'race' || P.race) return 'race';
        if (P.level3d && Array.isArray(P.level3d.objs) && P.level3d.objs.length) return 'action3d';
        if (P.world && Array.isArray(P.world.maps) && P.world.maps.length) return 'rpg';
        const g = String(P.genre || '').toLowerCase(), e = String(engine || (P.kit && P.kit.engine) || '').toLowerCase();
        if (/music/.test(g) || e === 'sigil') return 'music';
        if (/fight|wrestl/.test(g) || e === 'fight') return 'fight';
        if (/puzzle|match|block|memory/.test(g) || e === 'puzzle') return 'puzzle';
        if (/color|colour|paint/.test(g) || e === 'coloring') return 'coloring';
        if (/racing|kart|drive/.test(g) || e === 'race') return 'race';
        if (/basket|baseball|sport|skate|hoop/.test(g)) return 'sports';
        if (/sim|builder|farm|shop|craft|life/.test(g)) return 'sim';
        if (/shoot|shmup|fps|military|rail/.test(g)) return 'shooter';
        if (/rpg|world|adventure|quest|jrpg|survival/.test(g) || e === 'world' || e === 'rpgmini') return 'rpg';
        if (P.levels || e === 'side2d' || e === 'mini') return 'platformer';
        return 'arcade';
    }
    G.family = family;

    /* Each row: label, action, mode. The first row always starts the game (action 'play') so the shell
       audit, keyboard users and the title screen all agree on where the game begins. */
    const PROFILES = {
        platformer: [
            { label: 'Start', action: 'play', mode: 'campaign', desc: 'Play the levels in order.' },
            { label: 'Story', action: 'story' },
            { label: 'How to play', action: 'help' },
            { label: 'Options', action: 'options' },
            { label: 'Credits', action: 'credits' }
        ],
        rpg: [
            { label: 'Continue', action: 'play', mode: 'campaign', desc: 'Return to the road with your party.' },
            { label: 'New game', action: 'mode', mode: 'newgame', desc: 'Start the story again from the first town.' },
            { label: 'Journal', action: 'story' },
            { label: 'Options', action: 'options' },
            { label: 'Credits', action: 'credits' }
        ],
        fight: [
            { label: 'Start', action: 'play', mode: 'arcade', desc: 'Fight through the card.' },
            { label: 'Training', action: 'mode', mode: 'practice', desc: 'No count-out. Learn the moves.' },
            { label: 'Story', action: 'story' },
            { label: 'High scores', action: 'scores' },
            { label: 'Options', action: 'options' }
        ],
        shooter: [
            { label: 'Start', action: 'play', mode: 'campaign', desc: 'Three stages, one life bar.' },
            { label: 'Survival', action: 'mode', mode: 'survival', desc: 'Endless waves. How long can you last?' },
            { label: 'Time attack', action: 'mode', mode: 'timeattack', desc: 'Seventy-five seconds. Score as much as you can.' },
            { label: 'High scores', action: 'scores' },
            { label: 'Options', action: 'options' }
        ],
        puzzle: [
            { label: 'Start', action: 'play', mode: 'arcade', desc: 'One board, one goal.' },
            { label: 'Endless', action: 'mode', mode: 'endless', desc: 'Clear boards until you run out of moves.' },
            { label: 'Time attack', action: 'mode', mode: 'timeattack', desc: 'Beat the clock, not the move limit.' },
            { label: 'High scores', action: 'scores' },
            { label: 'Options', action: 'options' }
        ],
        race: [
            { label: 'Start', action: 'play', mode: 'arcade', desc: 'A quick race from the grid.' },
            { label: 'Time trial', action: 'mode', mode: 'timeattack', desc: 'No rivals. One clean lap against the clock.' },
            { label: 'Championship', action: 'mode', mode: 'championship', desc: 'Three races. Every finish counts.' },
            { label: 'Options', action: 'options' },
            { label: 'Credits', action: 'credits' }
        ],
        sports: [
            { label: 'Start', action: 'play', mode: 'arcade', desc: 'One exhibition match.' },
            { label: 'Tournament', action: 'mode', mode: 'tournament', desc: 'Three matches. Win the bracket.' },
            { label: 'Practice', action: 'mode', mode: 'practice', desc: 'No clock, no score. Learn the controls.' },
            { label: 'Options', action: 'options' },
            { label: 'Credits', action: 'credits' }
        ],
        sim: [
            { label: 'Start', action: 'play', mode: 'campaign', desc: 'Open the town and meet the first goal.' },
            { label: 'Sandbox', action: 'mode', mode: 'sandbox', desc: 'Build without a fail state.' },
            { label: 'Story', action: 'story' },
            { label: 'Options', action: 'options' },
            { label: 'Credits', action: 'credits' }
        ],
        coloring: [
            { label: 'Start', action: 'play', mode: 'arcade', desc: 'Open the first picture.' },
            { label: 'Free paint', action: 'mode', mode: 'sandbox', desc: 'Paint with no goal.' },
            { label: 'Story', action: 'story' },
            { label: 'Options', action: 'options' },
            { label: 'Credits', action: 'credits' }
        ],
        music: [
            { label: 'Start', action: 'play', mode: 'arcade', desc: 'Play the song from the top.' },
            { label: 'Jukebox', action: 'story', desc: 'Read the track list and the story.' },
            { label: 'How to play', action: 'help' },
            { label: 'Options', action: 'options' },
            { label: 'Credits', action: 'credits' }
        ],
        action3d: [
            { label: 'Start', action: 'play', mode: 'campaign', desc: 'Explore, fight and finish the route.' },
            { label: 'Time trial', action: 'mode', mode: 'timeattack', desc: 'The same world, a clock and no second chances.' },
            { label: 'Story', action: 'story' },
            { label: 'Options', action: 'options' },
            { label: 'Credits', action: 'credits' }
        ],
        arcade: [
            { label: 'Start', action: 'play', mode: 'arcade', desc: 'One run. Beat the score.' },
            { label: 'Endless', action: 'mode', mode: 'endless', desc: 'Keep going until the game wins.' },
            { label: 'Story', action: 'story' },
            { label: 'High scores', action: 'scores' },
            { label: 'Options', action: 'options' }
        ]
    };
    G.PROFILES = PROFILES;

    function cloneRows(rows) { return rows.map(r => Object.assign({}, r)); }
    G.defaultMenu = (P, engine) => cloneRows(PROFILES[family(P, engine)] || PROFILES.arcade);

    /* The rows for a project: its own menu when it has one, otherwise the family profile.
       A project saved before this module existed has the old four generic rows; upgrade only that exact set. */
    function isOldGeneric(items) {
        if (!Array.isArray(items) || items.length !== 4) return false;
        const acts = items.map(i => i && i.action).join(',');
        return acts === 'play,story,help,credits' && items.every((i, n) => /^(start|story|how to play|credits)$/i.test(String(i.label || '').trim()) && (n !== 0 || /start/i.test(i.label)));
    }
    G.isOldGeneric = isOldGeneric;
    G.menuItems = P => {
        const items = P && P.menu && P.menu.items;
        if (!Array.isArray(items) || !items.length || isOldGeneric(items)) return G.defaultMenu(P);
        return items.map(i => Object.assign({}, i, { label: String(i.label || '').slice(0, 40) }));
    };
    G.modes = P => G.menuItems(P).filter(i => i && i.mode).map(i => ({ id: i.mode, label: i.label, desc: i.desc || '', action: i.action || 'mode' }));

    const SESSION = {
        arcade: { kind: 'arcade', stages: 1 },
        newgame: { kind: 'arcade', stages: 1 },
        campaign: { kind: 'campaign', stages: 3 },
        championship: { kind: 'campaign', stages: 3 },
        tournament: { kind: 'campaign', stages: 3 },
        season: { kind: 'campaign', stages: 3 },
        mission: { kind: 'campaign', stages: 3 },
        career: { kind: 'campaign', stages: 3 },
        challenge: { kind: 'campaign', stages: 3, hard: true },
        hard: { kind: 'campaign', stages: 3, hard: true },
        bossrush: { kind: 'campaign', stages: 3, boss: true },
        survival: { kind: 'endless', stages: 1 },
        endless: { kind: 'endless', stages: 1 },
        zen: { kind: 'endless', stages: 1, safe: true },
        sandbox: { kind: 'endless', stages: 1, safe: true },
        practice: { kind: 'practice', stages: 1 },
        timeattack: { kind: 'timeattack', stages: 1, time: 75 },
        timed: { kind: 'timeattack', stages: 1, time: 75 },
        sprint: { kind: 'timeattack', stages: 1, time: 90 }
    };
    G.SESSION = SESSION;

    function stored(P, key, fallback) {
        try {
            if (typeof localStorage !== 'undefined') {
                const raw = localStorage.getItem('nrgame:' + slug(P && P.meta && P.meta.title) + ':' + key);
                if (raw != null) return raw;
            }
        } catch (e) { }
        return fallback;
    }
    function store(P, key, value) {
        try { if (typeof localStorage !== 'undefined') localStorage.setItem('nrgame:' + slug(P && P.meta && P.meta.title) + ':' + key, String(value)); } catch (e) { }
    }
    G.options = P => {
        const o = Object.assign({}, (P && P.menu && P.menu.options) || {});
        o.difficulty = String(stored(P, 'difficulty', o.difficulty || 'normal')).toLowerCase();
        if (!['easy', 'normal', 'hard'].includes(o.difficulty)) o.difficulty = 'normal';
        return o;
    };
    G.setOption = (P, key, value) => {
        if (!P) return;
        P.menu = P.menu || {};
        P.menu.options = P.menu.options || {};
        P.menu.options[key] = value;
        store(P, key, value);
        if (typeof P !== 'object') return;
        try { if (typeof window !== 'undefined' && typeof window.dirty !== 'undefined') window.dirty = true; } catch (e) { }
    };

    G.session = (P, choice) => {
        choice = choice || {};
        const id = String(choice.mode || (choice.action === 'mode' ? choice.mode : '') || 'arcade');
        const base = Object.assign({ mode: id }, SESSION[id] || SESSION.arcade);
        const difficulty = G.options(P).difficulty;
        base.difficulty = difficulty;
        base.label = choice.label || (choice.mode ? String(choice.mode) : 'Start');
        if (difficulty === 'easy') { base.stages = Math.max(1, base.stages - (base.kind === 'campaign' ? 1 : 0)); base.time = (base.time || 75) + 20; }
        if (difficulty === 'hard') { base.time = Math.max(35, (base.time || 75) - 10); }
        if (base.kind === 'practice') base.time = 0;
        base.scale = difficulty === 'easy' ? .8 : difficulty === 'hard' ? 1.25 : 1;
        return base;
    };

    /* Per-stage config. These are the knobs the arcade engines already read; unknown keys are ignored by
       engines that do not use them, so every mode still runs in every game. */
    G.stageCfg = (P, fam, stage, session) => {
        stage = Math.max(1, stage | 0 || 1);
        session = session || G.session(P);
        const n = stage - 1, sc = session.scale || 1, hard = session.hard || session.difficulty === 'hard';
        const cfg = { stage: stage, difficulty: hard ? 'hard' : session.difficulty || 'normal', session: session.kind };
        if (session.kind === 'practice') { cfg.lives = 99; cfg.practice = true; }
        if (session.kind === 'timeattack') cfg.timeLimit = Math.max(30, (session.time || 75));
        switch (fam) {
            case 'shooter':
                cfg.waves = Math.max(3, Math.round((6 + n * 2) * sc));
                cfg.enemyHp = Math.max(1, Math.round((1 + Math.floor(n / 2)) * sc));
                cfg.boss = 1 + (session.boss ? n : 0);
                cfg.lives = session.kind === 'practice' ? 99 : Math.max(1, 3 - (hard ? 1 : 0));
                break;
            case 'fight':
                cfg.waves = Math.max(2, Math.round((4 + n * 2) * sc));
                cfg.enemyHp = Math.max(1, Math.round((3 + n) * sc));
                cfg.lives = session.kind === 'practice' ? 99 : Math.max(1, 3 - (hard ? 1 : 0));
                break;
            case 'puzzle':
                cfg.goal = Math.max(500, Math.round((1000 + n * 750) * sc));
                cfg.moves = session.kind === 'timeattack' ? 99 : Math.max(12, Math.round((20 + n * 3) / (hard ? 1.25 : 1)));
                if (cfg.pairs) cfg.pairs = Math.min(16, 6 + n * 2);
                if (cfg.tries) cfg.tries = Math.max(10, Math.round((20 + n * 4) / (hard ? 1.2 : 1)));
                if (cfg.startSpeed) cfg.startSpeed = Math.max(8, Math.round((30 + n * 7) / (hard ? 1.2 : 1)));
                if (cfg.goalLines) cfg.goalLines = Math.max(10, Math.round(20 + n * 8));
                break;
            case 'race':
                cfg.laps = Math.max(1, Math.min(9, Math.round((2 + n) / (session.kind === 'timeattack' ? 2 : 1))));
                cfg.laneCars = session.kind === 'timeattack' ? 0 : Math.max(3, Math.round((10 + n * 3) * sc));
                cfg.rivals = session.kind === 'timeattack' ? 0 : Math.max(1, Math.round((2 + n) * sc));
                cfg.rivalPct = Math.round((72 + n * 7) * sc);
                cfg.timeLimit = session.kind === 'practice' ? 999 : Math.max(60, Math.round((90 + n * 15) / (hard ? 1.1 : 1)));
                break;
            case 'sports':
                cfg.innings = Math.max(1, Math.round((3 + n) / sc));
                cfg.seconds = session.kind === 'practice' ? 999 : Math.max(30, Math.round((60 + n * 15) / sc));
                cfg.goal = Math.max(5, Math.round((12 + n * 4) * sc));
                cfg.cpuSkill = Math.round((1.2 + n * .15) * sc * 10) / 10;
                break;
            case 'sim':
                cfg.goalPop = Math.max(40, Math.round((120 + n * 60) * sc));
                cfg.cash = Math.max(200, Math.round(600 / sc));
                cfg.goalCash = Math.max(300, Math.round((1200 + n * 500) * sc));
                cfg.seconds = session.kind === 'timeattack' ? session.time : 0;
                break;
            case 'coloring':
                cfg.goal = 0;
                break;
            case 'action3d':
                cfg.waves = Math.max(2, Math.round((4 + n * 2) * sc));
                cfg.health = Math.max(40, Math.round(100 / sc));
                break;
            default:
                cfg.waves = Math.max(2, Math.round((4 + n * 2) * sc));
                cfg.lives = session.kind === 'practice' ? 99 : Math.max(1, 3 - (hard ? 1 : 0));
        }
        return cfg;
    };

    G.scoreKey = (P, mode) => slug((P && P.meta && P.meta.title) || 'game') + ':' + (mode || 'arcade');
    G.scoreKeys = P => {
        const keys = G.menuItems(P).filter(i => i.mode).map(i => G.scoreKey(P, i.mode));
        keys.push(G.scoreKey(P, 'arcade'));
        return Array.from(new Set(keys));
    };
    G.highScores = P => {
        const R = isNode ? require('./nrrun.js') : root.NRGameRun;
        if (!R || !R.scores) return [];
        const all = [];
        for (const k of G.scoreKeys(P)) for (const s of R.scores(k)) all.push(Object.assign({ key: k }, s));
        return all.sort((a, b) => (b.score | 0) - (a.score | 0)).slice(0, 5);
    };

    if (typeof module !== 'undefined') module.exports = G; else root.NRGameMenus = G;
})(typeof window !== 'undefined' ? window : globalThis);
