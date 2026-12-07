/* nrspore.js - the evolution-style campaign stages after CELL: CREATURE, TRIBE, CIVILIZATION and SPACE.
 *
 * The stage is plain project data: a world map of nodes, the creatures who live on it, and the
 * conversation options each one offers. The same rules run headlessly (tests and the editor) and
 * can later be read by a DS engine. The editor draws one DS top screen of 3D world/creature and one
 * 256x192 touch screen for the map and conversation choices.
 *
 *   const world = NRSpore.defaultStage('creature');
 *   const g = NRSpore.create(world, { seed: 7 });
 *   g.travel('grove'); g.talk(); g.choose('sing');
 *   g.s -> { mode, node, trust, allies, status, talk, ... }
 *
 * A conversation option is data, never code:
 *   { id, label, tone, trust, response, ally, unlock }
 */
(function (root) {
    'use strict';
    const C = {};
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const clone = v => JSON.parse(JSON.stringify(v));

    C.VERSION = 1;
    C.STAGES = [
        { id: 'creature', number: 2, name: 'CREATURE', short: 'Explore and befriend', theme: 'forest', body: 'quadruped', goalName: 'allies', goalOne: 'ally', about: 'Walk the wild map, meet other species and win them over with song, gifts and courage.' },
        { id: 'tribe', number: 3, name: 'TRIBE', short: 'Gather and bargain', theme: 'savanna', body: 'biped', goalName: 'allied tribes', goalOne: 'allied tribe', about: 'Trade, tell stories and bring neighbouring camps into your tribe.' },
        { id: 'civilization', number: 4, name: 'CIVILIZATION', short: 'Build and negotiate', theme: 'city', body: 'biped', goalName: 'pacts', goalOne: 'pact', about: 'Travel between settlements, share technology and sign pacts instead of wars.' },
        { id: 'space', number: 5, name: 'SPACE', short: 'Warp and contact', theme: 'space', body: 'biped', goalName: 'contacts', goalOne: 'contact', about: 'Cross the star map, hail new worlds and build a peaceful network of contacts.' }
    ];
    C.STAGE_IDS = C.STAGES.map(s => s.id);
    C.BODIES = ['biped', 'brute', 'quadruped', 'bird'];
    C.THEMES = {
        forest: { name: 'Forest', sky: [[92, 160, 220], [214, 238, 220]], ground: [78, 136, 72], ground2: [96, 158, 84], fog: [156, 196, 204], accent: [202, 184, 128] },
        savanna: { name: 'Savanna', sky: [[244, 176, 92], [255, 226, 154]], ground: [184, 150, 86], ground2: [202, 168, 96], fog: [244, 210, 150], accent: [150, 92, 54] },
        city: { name: 'City', sky: [[70, 110, 160], [194, 212, 224]], ground: [102, 106, 114], ground2: [122, 126, 134], fog: [180, 196, 208], accent: [206, 190, 120] },
        space: { name: 'Space', sky: [[8, 10, 30], [42, 32, 74]], ground: [54, 50, 78], ground2: [72, 66, 100], fog: [44, 38, 68], accent: [132, 214, 230] }
    };
    C.THEME_IDS = Object.keys(C.THEMES);

    C.KINDS = {
        creature: [['nest', 'Nest'], ['feeding', 'Feeding ground'], ['water', 'Water'], ['rival', 'Rival territory'], ['landmark', 'Landmark']],
        tribe: [['camp', 'Camp'], ['river', 'River'], ['hunt', 'Hunting ground'], ['rival', 'Rival camp'], ['sacred', 'Sacred place']],
        civilization: [['capital', 'Capital'], ['port', 'Port'], ['factory', 'Industry'], ['city', 'City-state'], ['wonder', 'Wonder']],
        space: [['homeworld', 'Homeworld'], ['moon', 'Moon'], ['colony', 'Colony'], ['gate', 'Warp gate'], ['alien', 'Alien world']]
    };
    C.kinds = stage => (C.KINDS[C.stageId(stage)] || C.KINDS.creature).map(k => ({ id: k[0], name: k[1] }));

    /* Every option is friendly, curious, generous, playful or hostile. Trust is the only currency:
       enough trust plus an ally option recruits that creature/tribe/world. */
    const OPTION_SETS = {
        creature: [
            { id: 'sing', label: 'Sing together', tone: 'friendly', trust: 12, response: 'They answer with a low hum. Their crest lifts, and they edge closer.' },
            { id: 'share', label: 'Share food', tone: 'generous', trust: 10, response: 'They eat, then push a berry back toward you. A good sign.' },
            { id: 'show', label: 'Show off', tone: 'playful', trust: 8, response: 'They hop twice, copy your pose and chirp with delight.' },
            { id: 'ally', label: 'Ask to travel together', tone: 'friendly', trust: 6, ally: true, response: 'They look at the horizon, then at you. They are ready to follow.' },
            { id: 'threaten', label: 'Threaten', tone: 'hostile', trust: -18, response: 'They bare their teeth and back away. The pack will remember this.' }
        ],
        tribe: [
            { id: 'greet', label: 'Greet the elders', tone: 'friendly', trust: 12, response: 'The elders touch their staffs to the ground. You are welcome at the fire.' },
            { id: 'food', label: 'Share the hunt', tone: 'generous', trust: 10, response: 'Meat is divided without a word. The camp nods at you.' },
            { id: 'story', label: 'Tell a story', tone: 'playful', trust: 8, response: 'The children gather round. Even the hunters stop to listen.' },
            { id: 'ally', label: 'Invite them to your camp', tone: 'friendly', trust: 6, ally: true, response: 'They look at their own fire, then at the road. They will come.' },
            { id: 'threaten', label: 'Threaten the camp', tone: 'hostile', trust: -18, response: 'Spears lift. The bargain is dead before it starts.' }
        ],
        civilization: [
            { id: 'trade', label: 'Open trade', tone: 'generous', trust: 12, response: 'A clerk unrolls a ledger. The first caravan is scheduled before sunset.' },
            { id: 'tech', label: 'Share technology', tone: 'curious', trust: 10, response: 'Engineers crowd the table. Their blueprints start to change.' },
            { id: 'pact', label: 'Propose a pact', tone: 'friendly', trust: 8, response: 'The minister reads every line twice, then signs with a careful hand.' },
            { id: 'ally', label: 'Sign a lasting alliance', tone: 'friendly', trust: 6, ally: true, response: 'Two seals press into the wax. The city answers your flag.' },
            { id: 'threaten', label: 'Demand tribute', tone: 'hostile', trust: -20, response: 'The room goes cold. Trade routes close before you reach the door.' }
        ],
        space: [
            { id: 'hail', label: 'Hail the world', tone: 'friendly', trust: 12, response: 'A voice answers in three languages, then in yours: "We hear you."' },
            { id: 'maps', label: 'Share star maps', tone: 'curious', trust: 10, response: 'Their charts bloom with routes you did not know existed.' },
            { id: 'tech', label: 'Offer a gift of tech', tone: 'generous', trust: 8, response: 'A small probe crosses the gap. Their reply is warm and cautious.' },
            { id: 'ally', label: 'Ask for a permanent contact', tone: 'friendly', trust: 6, ally: true, response: 'A channel stays open after the call ends. They will remember you.' },
            { id: 'threaten', label: 'Demand their submission', tone: 'hostile', trust: -20, response: 'The channel goes dark. Somewhere, a fleet changes course.' }
        ]
    };
    C.optionTemplates = stage => clone(OPTION_SETS[C.stageId(stage)] || OPTION_SETS.creature);

    function stageDef(id) { return C.STAGES.find(s => s.id === id) || C.STAGES[0]; }
    C.stageDef = stageDef;
    C.stageId = id => C.STAGES.some(s => s.id === id) ? id : 'creature';
    C.nextStage = id => { const i = C.STAGE_IDS.indexOf(C.stageId(id)); return i >= 0 && i < C.STAGE_IDS.length - 1 ? C.STAGE_IDS[i + 1] : null; };
    C.goalName = (stage, n) => n === 1 ? (stageDef(stage).goalOne || stageDef(stage).goalName) : stageDef(stage).goalName;

    function npc(stage, id, name, species, body, colour, node, extra) {
        const s = stageDef(stage), opts = C.optionTemplates(stage);
        return Object.assign({
            id, name, species, body: body || s.body, color: colour, node,
            greeting: 'A ' + species.toLowerCase() + ' watches you from beside the trail. Their pack is close, but curious.',
            trust: 18, allyAt: 40, options: opts
        }, extra || {});
    }
    function node(id, name, x, y, kind, links, extra) {
        return Object.assign({ id, name, x, y, kind, links, locked: false, desc: '' }, extra || {});
    }

    function defaultStage(id) {
        const stage = C.stageId(id), def = stageDef(stage);
        let nodes, npcs;
        if (stage === 'creature') {
            nodes = [
                node('nest', 'Moss Nest', 24, 70, 'nest', ['grove', 'water'], { desc: 'Warm mud, shed scales and the smell of your own pack.' }),
                node('grove', 'Singing Grove', 48, 42, 'feeding', ['nest', 'ridge'], { desc: 'Blue fruit and a hollow trunk that carries every note.' }),
                node('water', 'Still Water', 26, 32, 'water', ['nest', 'ridge'], { desc: 'A shallow pool full of tiny silver fish.' }),
                node('ridge', 'Bone Ridge', 76, 58, 'rival', ['grove', 'water', 'hollow'], { locked: true, desc: 'Old bones on the wind. Another pack calls this place home.' }),
                node('hollow', 'Ancient Hollow', 78, 22, 'landmark', ['ridge'], { desc: 'A ring of trees older than any song you know.' })
            ];
            npcs = [
                npc(stage, 'pella', 'Pella', 'Mossback', 'quadruped', '#7fbf72', 'nest', { greeting: 'Pella bumps her broad head against your shoulder. Home is safe. The trail is not.' }),
                npc(stage, 'reed', 'Reed', 'Longleg', 'bird', '#e0a04a', 'grove', { greeting: 'Reed watches from one leg. The grove is loud with insects and half-finished songs.' }),
                npc(stage, 'tama', 'Tama', 'Tidewalker', 'quadruped', '#64b8c8', 'water', { greeting: 'Tama circles the pool, snapping at silver fish and keeping one eye on you.' }),
                npc(stage, 'bramble', 'Bramble', 'Ridgehorn', 'brute', '#c87858', 'ridge', { greeting: 'Bramble lowers a horned head. Behind them, the ridge is full of watching eyes.' }),
                npc(stage, 'echo', 'Echo', 'Hollowwing', 'bird', '#9c84d8', 'hollow', { greeting: 'Echo hangs upside down in the hollow, wings folded like a dark cloak.' })
            ];
            npcs[1].options[0].unlock = 'ridge';
            npcs[1].options[0].response = 'Reed follows your song, then flaps toward the ridge. The old path is open.';
        } else if (stage === 'tribe') {
            nodes = [
                node('camp', 'Home Camp', 20, 68, 'camp', ['river', 'hunt'], { desc: 'Your fire, your people, and a rack of drying meat.' }),
                node('river', 'Reed River', 48, 48, 'river', ['camp', 'rival'], { desc: 'The water is low enough to cross, and full of fish.' }),
                node('hunt', 'Tall Grass', 24, 28, 'hunt', ['camp', 'rival'], { desc: 'Tracks in the grass. Something large passed this way.' }),
                node('rival', 'Rival Fires', 76, 58, 'rival', ['river', 'hunt', 'sacred'], { locked: true, desc: 'Another tribe has claimed the ridge. Their drums carry at night.' }),
                node('sacred', 'Cave of Hands', 78, 22, 'sacred', ['rival'], { desc: 'Painted handprints! The oldest story in the valley.' })
            ];
            npcs = [
                npc(stage, 'kala', 'Kala', 'Riverfolk', 'biped', '#d08c58', 'camp', { greeting: 'Kala looks up from the cooking fire. "You are late. The stew is still warm."' }),
                npc(stage, 'oro', 'Oro', 'Firekeeper', 'biped', '#d8b050', 'river', { greeting: 'Oro stands knee-deep in the river, spear raised, grinning at the water.' }),
                npc(stage, 'sena', 'Sena', 'Hunter', 'biped', '#78a860', 'hunt', { greeting: 'Sena crouches in the grass. "Quiet. The herd is close."' }),
                npc(stage, 'vesh', 'Vesh', 'Ridgefolk', 'brute', '#b06050', 'rival', { greeting: 'Vesh stands between you and the rival fires. "Say why you came."' }),
                npc(stage, 'nia', 'Nia', 'Cavekeeper', 'biped', '#9870c0', 'sacred', { greeting: 'Nia holds a lamp beside the painted hands. "The old ones are listening."' })
            ];
            npcs[1].options[0].unlock = 'rival';
            npcs[1].options[0].response = 'Oro points across the river with his spear. The path to the rival fires is open.';
        } else if (stage === 'civilization') {
            nodes = [
                node('capital', 'Capital', 20, 70, 'capital', ['port', 'factory'], { desc: 'Your council chamber, a busy square and a very long list of problems.' }),
                node('port', 'Tide Port', 45, 42, 'port', ['capital', 'city'], { desc: 'Cranes, salt wind and ships from three neighbours.' }),
                node('factory', 'Smokeworks', 24, 28, 'factory', ['capital', 'city'], { desc: 'Gears, steam and engineers arguing over a blueprint.' }),
                node('city', 'Glass City', 76, 58, 'city', ['port', 'factory', 'wonder'], { locked: true, desc: 'A city-state of glass towers and careful diplomats.' }),
                node('wonder', 'The Long Span', 78, 22, 'wonder', ['city'], { desc: 'A bridge across the whole valley, half finished.' })
            ];
            npcs = [
                npc(stage, 'vale', 'Minister Vale', 'Citizen', 'biped', '#7c98c8', 'capital', { greeting: 'Vale sets down a report. "The council will hear you. Briefly."' }),
                npc(stage, 'rook', 'Captain Rook', 'Citizen', 'biped', '#b07860', 'port', { greeting: 'Rook leans on the harbour rail. "Every ship here has a price. Most of them are honest."' }),
                npc(stage, 'ivo', 'Engineer Ivo', 'Citizen', 'biped', '#c8a050', 'factory', { greeting: 'Ivo shouts over the machinery. "Mind the steam! And the paperwork."' }),
                npc(stage, 'mara', 'Consul Mara', 'Citizen', 'biped', '#a078c0', 'city', { greeting: 'Mara meets you at the glass gate. "We have heard of your little alliance."' }),
                npc(stage, 'nix', 'Archivist Nix', 'Citizen', 'biped', '#70b0a8', 'wonder', { greeting: 'Nix looks down at the unfinished span. "Every bridge begins as a promise."' })
            ];
            npcs[1].options[0].unlock = 'city';
            npcs[1].options[0].response = 'Rook stamps a travel pass. The glass city will open its gate to you.';
        } else {
            nodes = [
                node('home', 'Homeworld', 20, 70, 'homeworld', ['moon', 'colony'], { desc: 'Blue oceans, familiar radio traffic and a launch pad waiting.' }),
                node('moon', 'Shard Moon', 44, 44, 'moon', ['home', 'gate'], { desc: 'A pale moon with a listening post and too many craters.' }),
                node('colony', 'Colony Verdant', 26, 28, 'colony', ['home', 'gate'], { desc: 'Domes under a green sky, and crops that should not grow here.' }),
                node('gate', 'Warp Gate', 74, 58, 'gate', ['moon', 'colony', 'alien'], { locked: true, desc: 'A ring of folded light. Something on the far side is answering.' }),
                node('alien', 'Aster Reach', 80, 24, 'alien', ['gate'], { desc: 'Three moons over a violet sea, and a city that is not human.' })
            ];
            npcs = [
                npc(stage, 'juno', 'Pilot Juno', 'Human', 'biped', '#78b8d8', 'home', { greeting: 'Juno runs a pre-flight check. "The sky is ready when you are."' }),
                npc(stage, 'vex', 'Curator Vex', 'Glimmer', 'bird', '#a888d8', 'moon', { greeting: 'Vex unfolds from a listening dish, feathers humming with static.' }),
                npc(stage, 'tal', 'Envoy Tal', 'Aster', 'biped', '#70d0b0', 'colony', { greeting: 'Tal offers a sealed packet of seeds. "A gift from a world that remembers flowers."' }),
                npc(stage, 'kesh', 'Warden Kesh', 'Cinder', 'brute', '#e08060', 'gate', { greeting: 'Kesh guards the ring with a weapon made of folded light. "State your orbit."' }),
                npc(stage, 'lume', 'Oracle Lume', 'Nebula', 'bird', '#c8a0e0', 'alien', { greeting: 'Lume speaks from inside a cloud of slow-moving lights. "We have been waiting."' })
            ];
            npcs[1].options[0].unlock = 'gate';
            npcs[1].options[0].response = 'Vex turns the listening dish toward the ring. The warp gate accepts your signal.';
        }
        return {
            type: 'spore-stage', v: C.VERSION, stage, name: def.name + ' STAGE', theme: def.theme,
            goal: 3, seed: 7, start: nodes[0].id, playerName: 'You', playerBody: def.body,
            playerColor: stage === 'space' ? '#78b8d8' : '#8fd878', playerModel: '',
            nodes, npcs
        };
    }
    C.defaultStage = defaultStage;

    C.defaultProject = () => {
        const p = { v: C.VERSION, stage: 'creature', stages: {} };
        for (const id of C.STAGE_IDS) p.stages[id] = defaultStage(id);
        return p;
    };
    C.project = p => {
        if (!p || typeof p !== 'object' || Array.isArray(p)) p = {};
        p.v = C.VERSION; p.stage = C.stageId(p.stage);
        p.stages = p.stages && typeof p.stages === 'object' && !Array.isArray(p.stages) ? p.stages : {};
        for (const id of C.STAGE_IDS) {
            if (!p.stages[id] || typeof p.stages[id] !== 'object') p.stages[id] = defaultStage(id);
            else { p.stages[id].stage = id; p.stages[id] = C.normalise(p.stages[id]); }
        }
        return p;
    };

    function normId(v, fallback) {
        const s = String(v == null ? '' : v).toLowerCase().replace(/[^a-z0-9_-]+/g, '_').replace(/^_+|_+$/g, '').slice(0, 28);
        return s || fallback;
    }
    C.normalise = cfg => {
        const stage = C.stageId(cfg && cfg.stage), def = stageDef(stage), fallback = defaultStage(stage), out = clone(cfg || {});
        out.type = 'spore-stage'; out.v = C.VERSION; out.stage = stage;
        out.name = String(out.name || def.name + ' STAGE').slice(0, 31);
        out.theme = C.THEMES[out.theme] ? out.theme : def.theme;
        out.goal = clamp(Math.round(+out.goal || def.goal), 1, 8);
        out.seed = clamp(Math.round(+out.seed || def.seed), 1, 9999);
        out.playerName = String(out.playerName || 'You').slice(0, 15);
        out.playerBody = C.BODIES.includes(out.playerBody) ? out.playerBody : def.body;
        out.playerColor = /^#[0-9a-f]{6}$/i.test(out.playerColor || '') ? out.playerColor : def.playerColor;
        out.playerModel = typeof out.playerModel === 'string' ? out.playerModel.slice(0, 40) : '';
        const src = Array.isArray(out.nodes) && out.nodes.length ? out.nodes : fallback.nodes;
        out.nodes = []; const seen = {};
        src.slice(0, 24).forEach((n, i) => {
            if (!n || typeof n !== 'object') return;
            let id = normId(n.id, 'place_' + (i + 1)); while (seen[id]) id += '_' + (i + 1); seen[id] = 1;
            out.nodes.push({
                id, name: String(n.name || 'New place').slice(0, 24),
                x: clamp(Math.round(+n.x || 50), 8, 92), y: clamp(Math.round(+n.y || 50), 12, 88),
                kind: (C.KINDS[stage].some(k => k[0] === n.kind) ? n.kind : C.KINDS[stage][0][0]),
                desc: String(n.desc || '').slice(0, 140),
                locked: !!n.locked, links: []
            });
        });
        if (!out.nodes.length) out.nodes = clone(fallback.nodes);
        if (out.nodes.length < 2) {
            const have = new Set(out.nodes.map(n => n.id));
            for (const f of fallback.nodes) { if (!have.has(f.id)) out.nodes.push(clone(f)); if (out.nodes.length >= 2) break; }
        }
        const byId = {}; out.nodes.forEach(n => byId[n.id] = n);
        const wanted = {};
        src.forEach((n, i) => {
            if (!n || typeof n !== 'object') return;
            const from = out.nodes[i] && out.nodes[i].id; if (!from) return;
            if (Array.isArray(n.links)) n.links.forEach(k => {
                const to = typeof k === 'string' ? k : (k && k.to); if (to && to !== from && byId[to]) wanted[from + '|' + to] = 1;
            });
        });
        /* a world map is two-way: every road can be walked back. Locked places stay locked, not disconnected. */
        Object.keys(wanted).forEach(k => {
            const [a, b] = k.split('|');
            if (byId[a] && byId[b]) { if (!byId[a].links.includes(b)) byId[a].links.push(b); if (!byId[b].links.includes(a)) byId[b].links.push(a); }
        });
        out.start = byId[out.start] ? out.start : out.nodes[0].id;
        out.nodes.forEach(n => { if (!n.links.length && out.nodes.length > 1) { const other = out.nodes.find(q => q.id !== n.id); if (other) { n.links.push(other.id); if (!other.links.includes(n.id)) other.links.push(n.id); } } });
        const srcNpc = Array.isArray(out.npcs) ? out.npcs : fallback.npcs, nseen = {};
        out.npcs = [];
        srcNpc.slice(0, 24).forEach((p, i) => {
            if (!p || typeof p !== 'object') return;
            let id = normId(p.id, 'friend_' + (i + 1)); while (nseen[id]) id += '_' + (i + 1); nseen[id] = 1;
            const opts = (Array.isArray(p.options) && p.options.length ? p.options : C.optionTemplates(stage)).slice(0, 8).map((o, k) => {
                if (!o || typeof o !== 'object') return null;
                return {
                    id: normId(o.id, 'option_' + (k + 1)), label: String(o.label || 'Talk').slice(0, 28),
                    tone: String(o.tone || 'friendly').slice(0, 12), trust: clamp(Math.round(+o.trust || 0), -50, 50),
                    response: String(o.response || 'They consider your words.').slice(0, 140),
                    ally: !!o.ally, unlock: byId[o.unlock] ? o.unlock : '', end: !!o.end
                };
            }).filter(Boolean);
            out.npcs.push({
                id, name: String(p.name || 'A neighbour').slice(0, 24), species: String(p.species || 'Creature').slice(0, 20),
                body: C.BODIES.includes(p.body) ? p.body : def.body, color: /^#[0-9a-f]{6}$/i.test(p.color || '') ? p.color : '#8fd878',
                node: byId[p.node] ? p.node : out.start, greeting: String(p.greeting || 'They watch you from a safe distance.').slice(0, 180),
                trust: clamp(Math.round(+p.trust || 0), -50, 90), allyAt: clamp(Math.round(+p.allyAt || 40), 10, 100),
                options: opts.length ? opts : C.optionTemplates(stage)
            });
        });
        if (!out.npcs.length) out.npcs = clone(fallback.npcs);
        return out;
    };

    C.validate = cfg => {
        const problems = [];
        if (!cfg || typeof cfg !== 'object' || Array.isArray(cfg)) return { ok: false, problems: ['a stage must be an object'], clean: null };
        if (!Array.isArray(cfg.nodes) || cfg.nodes.length < 2) problems.push('a stage needs at least two map places');
        if (!Array.isArray(cfg.npcs) || !cfg.npcs.length) problems.push('a stage needs at least one creature or contact');
        if (!cfg.start) problems.push('choose a starting place');
        if (cfg.nodes && !cfg.nodes.some(n => n && n.id === cfg.start)) problems.push('the starting place must be on the map');
        if (cfg.npcs && cfg.nodes) for (const p of cfg.npcs) if (!p || !cfg.nodes.some(n => n && n.id === p.node)) problems.push('a conversation is attached to a place that is not on the map');
        if (cfg.goal != null && +cfg.goal < 1) problems.push('the goal must be at least one ally');
        if (cfg.npcs && +cfg.goal > cfg.npcs.length) problems.push('the goal is higher than the number of people on the map');
        return { ok: problems.length === 0, problems, clean: problems.length ? null : C.normalise(cfg) };
    };

    C.create = (cfg, opt) => {
        const v = C.validate(cfg);
        const world = v.ok ? v.clean : C.normalise(C.defaultStage((cfg && cfg.stage) || 'creature'));
        const s = {
            t: 0, status: 'play', mode: 'map', node: world.start, talk: null,
            visited: { [world.start]: 1 }, unlocked: {}, allies: 0, relations: {},
            message: 'Tap a connected place on the touch screen.', travel: 0, last: ''
        };
        for (const n of world.nodes) if (!n.locked) s.unlocked[n.id] = 1;
        s.unlocked[world.start] = 1;
        for (const p of world.npcs) s.relations[p.id] = { trust: p.trust, met: false, ally: false };
        const nodeById = id => world.nodes.find(n => n.id === id);
        const npcById = id => world.npcs.find(p => p.id === id);
        const at = () => nodeById(s.node);
        const npcAt = (id) => { const n = id || s.node; return world.npcs.find(p => p.node === n) || null; };
        const setMessage = m => { s.message = m; s.last = m; s.lastT = 120; };
        const openTalk = (id) => {
            if (s.mode === 'talk') return { ok: false, why: 'Finish this conversation first.' };
            const p = id ? npcById(id) : npcAt();
            if (!p) return { ok: false, why: 'There is nobody here to talk to.' };
            if (p.node !== s.node) return { ok: false, why: 'They are not at this place.' };
            s.mode = 'talk'; s.talk = { npc: p.id, text: p.greeting, option: '', said: false };
            s.relations[p.id].met = true; return { ok: true, npc: p };
        };
        const choose = (id) => {
            if (s.mode !== 'talk' || !s.talk) return { ok: false, why: 'No conversation is open.' };
            const p = npcById(s.talk.npc), o = p && p.options.find(x => x.id === id);
            if (!o) return { ok: false, why: 'That option is not in this conversation.' };
            const rel = s.relations[p.id];
            rel.trust = clamp(rel.trust + o.trust, -50, 100); rel.met = true;
            if (o.unlock) s.unlocked[o.unlock] = 1;
            let extra = '';
            if (o.ally) {
                if (!rel.ally && rel.trust >= p.allyAt) {
                    rel.ally = true; s.allies++;
                    extra = '  (' + p.name + ' is now one of your ' + C.goalName(world.stage) + ': ' + s.allies + '/' + world.goal + '.)';
                    if (s.allies >= world.goal) { s.status = 'clear'; extra += '  STAGE CLEAR.'; }
                } else if (!rel.ally) extra = '  They are not ready yet. Build more trust first (' + rel.trust + '/' + p.allyAt + ').';
            }
            if (o.unlock) extra += '  A new road is open on the map.';
            s.talk.text = o.response + extra; s.talk.option = o.id; s.talk.said = true;
            setMessage(o.response);
            if (o.end) { s.mode = 'map'; s.talk = null; }
            return { ok: true, trust: rel.trust, ally: rel.ally, status: s.status };
        };
        return {
            world, s,
            node: at, npcAt,
            travel(id) {
                if (s.mode === 'talk') { s.mode = 'map'; s.talk = null; }
                const n = nodeById(id); if (!n) return { ok: false, why: 'No such place.' };
                if (n.id === s.node) return { ok: true, here: true, why: 'You are already here.' };
                if (!at().links.includes(n.id)) return { ok: false, why: 'There is no path from ' + at().name + ' to ' + n.name + '.' };
                if (n.locked && !s.unlocked[n.id]) return { ok: false, why: n.name + ' is closed until someone opens the way.' };
                s.node = n.id; s.visited[n.id] = 1; s.mode = 'map'; s.talk = null; s.travel = 18;
                setMessage('You travel to ' + n.name + '.'); return { ok: true, node: n.id, why: s.message };
            },
            talk(id) { return openTalk(id); },
            choose,
            leave() { if (s.mode !== 'talk') return false; s.mode = 'map'; s.talk = null; return true; },
            step() { if (s.lastT > 0) s.lastT--; if (s.travel > 0) s.travel--; s.t++; return s; },
            advance() {
                if (s.status !== 'clear') return { ok: false, why: 'Reach ' + world.goal + ' ' + C.goalName(world.stage, world.goal) + ' first.' };
                const next = C.nextStage(world.stage);
                if (!next) return { ok: false, done: true, why: 'The Evolution campaign is complete.' };
                return { ok: true, stage: next };
            },
            snapshot() { return { status: s.status, mode: s.mode, node: s.node, visited: s.visited, unlocked: s.unlocked, allies: s.allies, relations: s.relations, talk: s.talk, t: s.t }; }
        };
    };

    /* ---- the SPOR section the DS engine reads (engine/godsim/source/spore.c -> spore_unpack) ----
     * One section carries all four stages: a 16-byte header, then one blob per stage that starts with its
     * own length. Every string is a fixed, NUL-padded ASCII field, so the C side prints it with no allocator.
     * The caps and the record sizes are shared with spore.h; tests/test_spore_rom.js compiles the C and
     * compares the unpacked data with this packer, so the two layouts cannot drift apart. */
    C.LIMITS = {
        places: 16, contacts: 16, options: 8,
        placeName: 16, name: 16, species: 12, greeting: 96, label: 28, response: 96,
        stageName: 20, playerName: 16, section: 60000, block: 65536
    };
    C.SECTION = { id: 'SPOR', version: 1, header: 16, stages: 4, size: 'variable' };
    C.RECORD = { stage: 56, place: 28, contact: 136, option: 132 };
    /* The creature that walks out of Stage I uses the cleared cell's own look: its name, its palette colour
       and a body plan read from the parts it grew. Both sides run this mapping, and test_evolution_handoff
       compiles the C one and compares it with this one. */
    C.CELL_BODIES = { brute: ['jaw', 'toxin', 'shock', 'shell', 'spikes'], bird: ['antenna', 'eyespot'] };
    let CELL_PALETTE = null, CELL_MODES = null;
    try { if (typeof require === 'function') { const cell = require('./nrcell.js'); CELL_PALETTE = cell.PALETTE; CELL_MODES = cell.MODE_IDS; } } catch (e) { /* the page has NRCell instead */ }
    C.fromCell = (build, palette, mode) => {
        const b = build || {};
        const m = typeof mode === 'number' ? (CELL_MODES || ['cell', 'humanoid', 'nudibranch'])[mode] : mode;
        const parts = (Array.isArray(b.parts) ? b.parts : []).map(p => typeof p === 'string' ? p : p && p.id).filter(Boolean);
        const pal = palette || CELL_PALETTE || (root.NRCell && root.NRCell.PALETTE) || [];
        const rgb = ((pal[+b.color] || pal[0] || { rgb: [214, 232, 220] }).rgb || [214, 232, 220]);
        const hex = '#' + rgb.map(v => Math.max(0, Math.min(255, +v | 0)).toString(16).padStart(2, '0')).join('');
        const has = id => parts.includes(id);
        /* a Stage I HUMANOID run already grew a body: it walks out as a biped */
        const body = m === 'humanoid' ? 'biped' : C.CELL_BODIES.brute.some(has) ? 'brute' : C.CELL_BODIES.bird.some(has) ? 'bird' : 'quadruped';
        const name = String(b.name || 'YOU').slice(0, C.LIMITS.playerName - 1);
        return { name, color: hex, body, parts, mode: m || 'cell', signature: [name, +b.color || 0, +b.pattern || 0, parts.join('+'), m || 'cell'].join('|') };
    };

    function dstr(v, n) {
        const src = String(v == null ? '' : v).slice(0, Math.max(0, n - 1)), out = new Uint8Array(n);
        for (let i = 0; i < src.length; i++) { const c = src.charCodeAt(i); out[i] = c >= 32 && c < 127 ? c : 63; }
        return out;
    }
    function dhex(h) { const m = /^#([0-9a-f]{2})([0-9a-f]{2})([0-9a-f]{2})$/i.exec(h || ''); return m ? [parseInt(m[1], 16), parseInt(m[2], 16), parseInt(m[3], 16)] : [143, 216, 120]; }

    /* Everything the DS build cannot hold is a reason, never a silent trim. */
    C.dsProblems = project => {
        const p = C.project(project), L = C.LIMITS, out = [];
        for (const id of C.STAGE_IDS) {
            const c = p.stages[id], nm = stageDef(id).name, v = C.validate(c);
            if (!v.ok) { out.push(nm + ': ' + v.problems[0]); continue; }
            if (c.nodes.length > L.places) out.push(nm + ': ' + c.nodes.length + ' places; the DS map holds ' + L.places + '.');
            if (c.npcs.length > L.contacts) out.push(nm + ': ' + c.npcs.length + ' contacts; the DS holds ' + L.contacts + '.');
            if (c.name.length > L.stageName) out.push(nm + ': the stage name is longer than ' + L.stageName + ' characters.');
            if (c.playerName.length > L.playerName) out.push(nm + ': the starting creature name is longer than ' + L.playerName + ' characters.');
            for (const n of c.nodes) if (n.name.length > L.placeName) out.push(nm + ': place name "' + n.name + '" is longer than ' + L.placeName + ' characters.');
            for (const q of c.npcs) {
                if (q.name.length > L.name) out.push(nm + ': "' + q.name + '" is a name longer than ' + L.name + ' characters.');
                if (q.species.length > L.species) out.push(nm + ': "' + q.name + '" has a species longer than ' + L.species + ' characters.');
                if (q.greeting.length > L.greeting) out.push(nm + ': "' + q.name + '" has a greeting longer than ' + L.greeting + ' characters.');
                if (q.options.length > L.options) out.push(nm + ': "' + q.name + '" offers ' + q.options.length + ' replies; the DS shows ' + L.options + '.');
                for (const o of q.options) {
                    if (o.label.length > L.label) out.push(nm + ': the reply "' + o.label + '" is longer than ' + L.label + ' characters.');
                    if (o.response.length > L.response) out.push(nm + ': a reply from "' + q.name + '" runs longer than ' + L.response + ' characters.');
                }
            }
        }
        return out;
    };

    /* One stage blob: 40-byte header, 28 bytes per place, then per contact a 136-byte record and 132 per option. */
    C.packStage = (stage, project) => {
        const raw = project ? C.project(project).stages[stage] : stage;
        const c = C.normalise(raw), def = stageDef(c.stage), L = C.LIMITS, R = C.RECORD;
        const places = c.nodes.slice(0, L.places), contacts = c.npcs.slice(0, L.contacts), pi = {};
        places.forEach((n, i) => pi[n.id] = i);
        let size = R.stage + places.length * R.place;
        for (const q of contacts) size += R.contact + Math.min(q.options.length, L.options) * R.option;
        if (size > 65535) throw new Error('The ' + def.name + ' stage needs ' + size + ' bytes; one stage holds 65535.');
        const out = new Uint8Array(size), dv = new DataView(out.buffer);
        dv.setUint16(0, size, true);
        out[2] = def.number; out[3] = Math.max(0, C.THEME_IDS.indexOf(c.theme));
        out[4] = Math.max(0, C.BODIES.indexOf(c.playerBody));
        out[5] = c.goal; out[6] = places.length; out[7] = contacts.length;
        out[8] = pi[c.start] == null ? 0 : pi[c.start];
        const pc = dhex(c.playerColor); out[9] = pc[0]; out[10] = pc[1]; out[11] = pc[2];
        out.set(dstr(c.name, L.stageName), 16);
        out.set(dstr(c.playerName || 'You', L.playerName), 36);
        // the starting creature's colour and body plan, in the header's spare bytes, so a Stage II build
        // starts as the cell it evolved from even before the first save
        out[52] = parseInt(String(c.playerColor || '#8fd878').slice(1, 3), 16) || 0;
        out[53] = parseInt(String(c.playerColor || '#8fd878').slice(3, 5), 16) || 0;
        out[54] = parseInt(String(c.playerColor || '#8fd878').slice(5, 7), 16) || 0;
        out[55] = Math.max(0, C.BODIES.indexOf(c.playerBody));
        let at = R.stage;
        places.forEach(n => {
            out.set(dstr(n.name, L.placeName), at);
            out[at + 16] = n.x; out[at + 17] = n.y;
            out[at + 18] = Math.max(0, C.KINDS[c.stage].findIndex(k => k[0] === n.kind));
            out[at + 19] = n.locked ? 1 : 0;
            const links = n.links.filter(id => pi[id] != null && pi[id] !== pi[n.id]).slice(0, 4);
            out[at + 20] = links.length;
            links.forEach((id, k) => { out[at + 21 + k] = pi[id]; });
            at += R.place;
        });
        contacts.forEach(q => {
            out.set(dstr(q.name, L.name), at);
            out.set(dstr(q.species, L.species), at + 16);
            out[at + 28] = Math.max(0, C.BODIES.indexOf(q.body));
            out[at + 29] = pi[q.node] == null ? 0 : pi[q.node];
            out[at + 30] = q.trust; out[at + 31] = q.allyAt;
            const opts = q.options.slice(0, L.options);
            out[at + 32] = opts.length;
            const cc = dhex(q.color); out[at + 33] = cc[0]; out[at + 34] = cc[1]; out[at + 35] = cc[2];
            out.set(dstr(q.greeting, L.greeting), at + 40);
            at += R.contact;
            opts.forEach(o => {
                out.set(dstr(o.label, L.label), at);
                out[at + 28] = (o.trust + 256) & 255;
                out[at + 29] = (o.ally ? 1 : 0) | (o.end ? 2 : 0);
                out[at + 30] = o.unlock && pi[o.unlock] != null ? pi[o.unlock] : 255;
                out.set(dstr(o.response, L.response), at + 32);
                at += R.option;
            });
        });
        return out;
    };

    C.pack = project => {
        const p = C.project(project), bad = C.dsProblems(p);
        if (bad.length) throw new Error('The stage data does not fit the DS: ' + bad[0]);
        const blobs = C.STAGE_IDS.map(id => C.packStage(p.stages[id])), total = C.SECTION.header + blobs.reduce((a, b) => a + b.length, 0);
        if (total > C.LIMITS.section) throw new Error('The four stages need ' + total + ' bytes; the ROM data block holds ' + C.LIMITS.section + '. Shorten some text or use fewer contacts.');
        const out = new Uint8Array(total);
        out[0] = C.SECTION.version; out[1] = C.SECTION.stages;
        out[2] = C.LIMITS.places; out[3] = C.LIMITS.contacts; out[4] = C.LIMITS.options;
        out[5] = C.LIMITS.greeting; out[6] = C.LIMITS.response; out[7] = C.LIMITS.label;
        let at = C.SECTION.header; blobs.forEach(b => { out.set(b, at); at += b.length; });
        return out;
    };

    /* the DS build block: one SPOR section in an NRGDATA1 block, the same wrapper the CELL section uses */
    C.build = P => {
        const sec = C.pack(P && P.spore), hdr = 20 + 12, off = (hdr + 15) & ~15, total = (off + sec.length + 15) & ~15;
        const blk = new Uint8Array(total), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0);
        v.setUint32(12, blk.length, true); v.setUint32(16, 1, true);
        blk.set([...'SPOR'].map(c => c.charCodeAt(0)), 20);
        v.setUint32(24, off, true); v.setUint32(28, sec.length, true);
        blk.set(sec, off);
        const p = C.project(P && P.spore);
        return {
            block: blk, section: sec, warnings: [],
            stats: {
                stages: C.STAGE_IDS.length,
                places: C.STAGE_IDS.reduce((a, id) => a + p.stages[id].nodes.length, 0),
                contacts: C.STAGE_IDS.reduce((a, id) => a + p.stages[id].npcs.length, 0),
                bytes: sec.length
            }
        };
    };

    /* Put a cleared Stage I cell into the CREATURE stage's starting player. It writes only the three fields
       the player is drawn from (name, colour, body) and records what was carried, so a later edit of the
       cell can be carried again without touching the map, contacts or replies. */
    C.carryCell = (project, cell) => {
        const build = cell && cell.build ? cell.build : cell;
        const look = C.fromCell(build, cell && cell.palette, cell && cell.mode);
        const p = C.project(project), st = p.stages.creature;
        st.playerName = look.name; st.playerColor = look.color; st.playerBody = look.body;
        st.carriedFrom = look.signature;
        st.carried = { name: look.name, color: look.color, body: look.body };
        return look;
    };
    /* What the editor and the engine do on a cleared Stage I. Nothing happens unless the run was cleared. */
    C.carryFromProject = P => {
        const cell = P && P.cell;
        if (!cell || !cell.cleared || !cell.build) return null;
        const look = C.fromCell(cell.build, cell.palette, cell.mode), prev = P.spore && P.spore.stages && P.spore.stages.creature;
        if (prev && prev.carriedFrom === look.signature) return look;
        C.carryCell(P.spore = C.project(P.spore), cell);
        return look;
    };

    C.describe = () => ({
        stages: C.STAGES.map(s => ({ id: s.id, name: s.name, number: s.number, goalName: s.goalName })),
        themes: C.THEMES, bodies: C.BODIES
    });

    if (typeof module !== 'undefined') module.exports = C; else root.NRSpore = C;
})(typeof window !== 'undefined' ? window : globalThis);
