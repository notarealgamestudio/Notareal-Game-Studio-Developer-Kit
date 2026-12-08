/* nrai.js (v1.1) - optional local AI helper. Works without any AI: heuristicPlan() turns a sentence into a plan with keywords.
 * With a local model (llama.cpp server or Ollama running on THIS computer) the plan, story lines and level fixes get smarter.
 * The AI only ever returns small JSON (words and numbers). The builder does the building, the checker proves levels work.
 * AI.plan(text, llm)  -> {title, genre, theme, levels, story, hero, source:'ai'|'keywords'}
 * AI.make(text, base, llm, onStep) -> {plan, template, project|config}   llm(prompt) -> Promise<string> (or null for no AI) */
(function (root) {
    'use strict';
    const AI = {}, Builder = typeof require === 'function' && typeof module !== 'undefined' ? require('./nrbuilder.js') : root.NRBuilder, Tpl = typeof require === 'function' && typeof module !== 'undefined' ? require('./nrtemplates.js') : root.NRTemplates,
        cut = (s, n) => { s = String(s || ''); return s.length > n ? s.slice(0, Math.max(0, n - 1)) + '…' : s; },
        Scans = () => (typeof require === 'function' && typeof module !== 'undefined') ? require('./nrscans.js') : root.NRScans,
        Timeline = () => (typeof require === 'function' && typeof module !== 'undefined') ? require('./nrtimeline.js') : root.NRTimeline,
        Knowledge = () => (typeof require === 'function' && typeof module !== 'undefined') ? require('./nrknowledge.js') : root.NRKnowledge;
    AI.safeJson = txt => { if (!txt) return null; const m = String(txt).replace(/```(?:json)?/g, '').match(/\{[\s\S]*\}/); if (!m) return null; try { return JSON.parse(m[0]); } catch (e) { try { return JSON.parse(m[0].replace(/,\s*([}\]])/g, '$1').replace(/'/g, '"')); } catch (x) { return null; } } };
    /* One entry per supported game type plus the common words people use for it. Specific entries come first:
     * "3D platformer" must not become the 2D platformer, and "puzzle platformer" must not become a falling-block puzzle. */
    const KEYS = [
        [/puzzle.?platform|platform.*puzzle/i, 'puzzle_platformer'],
        [/3d platform|platformer 3d|platform.*3d|mario 64|collect.?a.?thon 3d/i, 'platformer_3d'],
        [/2\.5d|3d side.?scroll|side.?scroll.*3d|sidescroll.*3d/i, 'sidescroller_3d'],
        [/kids|children|preschool|first game|easy for (a )?(child|kid)/i, 'kids_first'],
        [/convenience store|corner store|shopkeep|cashier|job sim|stock(ing)? shelves|quick ?mart|gas station|night shift|cook|chef|restaurant|waiter/i, 'job_sim'],
        [/skate.*bmx.*snowboard|skate,? bmx,? (and )?snowboard/i, 'trick_sports'],
        [/snowboard|snowboarding/i, 'snowboarding'],
        [/bmx|bicycle|bike|cycling/i, 'bmx'],
        [/skate|skateboard|tony hawk|\bthps?\b|kickflip|trick sports|extreme sports/i, 'trick_sports'],
        [/third.?person|tps|over.?the.?shoulder|cover shooter/i, 'shooter_tps'],
        [/zombie|call of duty|halo|military|soldier|war game|warfare|\bcod\b|special ops|bmac|goes to war|battle royale/i, 'military_shooter'],
        [/fallout|wasteland|post.?apoc|survival|berea|after the fall/i, 'survival_rpg'],
        [/pokemon|monster.?catch|catch.*monster|creature collect|monster collect|monster.?collect/i, 'monster_rpg'],
        [/bracelet|jewel|friendship|bead|craft shop|crafting/i, 'crafting_sim'],
        [/baseball|batting/i, 'baseball'],
        [/wrestl|\bring\b|ppv/i, 'wrestling'],
        [/fight|fighter|versus|vs\b|street fighter/i, 'fighting'],
        [/brawl|beat.?em|belt/i, 'beat_em_up'],
        [/vehicle combat|car combat|twisted metal|armed car|tank battle/i, 'vehicle_combat'],
        [/rail shooter|on.?rails|light gun|time crisis/i, 'rail_shooter'],
        [/fps|first.?person|doom|corridor/i, 'shooter_fps'],
        [/shmup|shoot.?em|space ship|spaceship|bullet hell|space shooter/i, 'shmup'],
        [/3d open adventure|open 3d adventure/i, 'adventure_explore'],
        [/3d open world|open world 3d|3d adventure|open adventure|the sims/i, 'open_world_3d'],
        [/gta|san andreas|open.?world|sandbox/i, 'open_world_2d'],
        [/3d rpg|linear rpg|story rpg/i, 'rpg_linear'],
        [/rpg|quest|monster|party|jrpg|dragon quest|final fantasy/i, 'jrpg'],
        [/farm|crop|harvest|stardew|gardening|animal crossing|pet|animal/i, 'farm_sim'],
        [/city|town builder|tycoon|build a town|tower defense|simcity|management/i, 'city_builder'],
        [/god game|villager|planet sim|god sim/i, 'god_sim'],
        [/adventure explore|explore.*world|open.*adventure|detective|mystery|fishing/i, 'adventure_explore'],
        [/zelda|action.?adventure|adventure|explore|dungeon|overworld|horror|stealth|metroidvania|roguelike/i, 'action_adventure'],
        [/memory|cards|pairs|card game/i, 'memory_puzzle'],
        [/puzzle|match|gem|block|tetris|columns/i, 'puzzle_falling'],
        [/mini.?game|party game|collection of games|board game|soccer|football|golf|tennis|hockey|sports collection/i, 'minigames'],
        [/maze chase|pac.?man|ghost.*maze|maze.*ghost/i, 'maze_chase'],
        [/breakout|arkanoid|paddle|brick/i, 'breakout'],
        [/basket|hoop|dunk|nba/i, 'basketball'],
        [/color|colour|paint|coloring|colouring/i, 'coloring_book'],
        [/music|song|beat maker|rhythm|dj/i, 'music_maker'],
        [/run|runner|endless runner/i, 'runner'],
        [/collect|coin|gather/i, 'collectathon2d'],
        [/platform|jump|mario|side.?scroll/i, 'platformer'],
        [/race|racing|\bcar\b|kart|driving|gran turismo/i, 'racing']
    ];
    const THEMES = ['forest', 'castle', 'space', 'cave', 'city', 'ice', 'fire', 'ocean', 'desert', 'factory'];
    AI.heuristicPlan = (text, o = {}) => {
        const t = String(text || ''); let genre = 'adventure_explore', matched = false; for (const [re, g] of KEYS) if (re.test(t)) { genre = g; matched = true; break; } if (/kart/i.test(t)) genre = 'kart_racing';
        /* Last resort: match a template's own name, so every supported type can be named directly. */
        if (!matched) { const low = t.toLowerCase(); for (const tpl of Tpl.all()) { if (!Tpl.ids().includes(tpl.id)) continue; const words = String(tpl.name || '').toLowerCase().replace(/[^a-z0-9]+/g, ' ').split(' ').filter(w => w.length >= 4 && !['game', 'with', 'from', 'that', 'your'].includes(w)); if (words.some(w => low.includes(w))) { genre = tpl.id; matched = true; break; } } }
        /* a vague request ("make a game from that ROM") can still pick the right template from the scanned game's own genre */
        if (!matched && o.scans) { try { const hint = Scans().genreHint(o.scans, o.records, text); if (hint && Tpl.ids().includes(hint)) genre = hint; } catch (e) {} }
        const theme = THEMES.find(x => new RegExp(x + (x === 'city' ? '|street|town' : x === 'space' ? '|star|galaxy|alien' : x === 'castle' ? '|haunted|ghost|knight' : x === 'fire' ? '|lava|volcano' : x === 'ocean' ? '|sea|water|pirate|island' : ''), 'i').test(t)) || 'forest';
        const n = +(t.match(/(\d+)\s*(levels?|stages?|worlds?)/i) || [])[1] || 3, quoted = (t.match(/["“]([^"”]{2,30})["”]/) || [])[1], words = t.replace(/[^a-z0-9 ]/gi, ' ').split(/\s+/).filter(w => w.length > 3 && !/^(make|made|game|games|with|that|about|where|have|levels?|stages?|please|want|like|called|from|this|into|using|based|style|scanned|scan|rom|whole|new|play|plays|player|version)$/i.test(w));
        const extra = words.find(w => !new RegExp(theme, 'i').test(w));
        const title = (quoted || ((theme[0].toUpperCase() + theme.slice(1)) + ' ' + (extra || String(genre).replace(/_/g, ' '))).replace(/\b\w/g, c => c.toUpperCase())).slice(0, 30);
        return { title, genre, theme, levels: Math.max(1, Math.min(12, n)), story: '', hero: '', source: 'keywords' };
    };
    AI.PLAN_PROMPT = (text, o = {}) => {
        const scan = o.scans ? (() => { try { return Scans().context(o.scans, text, { records: o.records, max: 1500 }); } catch (e) { return ''; } })() : '';
        const recs = o.records ? (() => { try { return Scans().recordContext(o.records, text, 900); } catch (e) { return ''; } })() : '';
        /* the model must see what each template can really build, not only its id */
        const tpls = Tpl.all().slice(0, 42).map(t => t.id + ': ' + String(t.name || '').replace(/\s+/g, ' ').slice(0, 34) + ' (' + (t.engine || '?') + ', ' + ((t.runs || []).slice(0, 2).join(' / ') || 'playable') + ')').join('; ');
        const con = o.console ? '\nTarget console: ' + o.console + '.' : '';
        const design = (() => { try { return Knowledge().gameContext(text, { max: 1200 }); } catch (e) { return ''; } })();
        return `You design complete, playable retro games from a short request. User request: "${String(text).slice(0, 400)}"` + con +
            `\nTemplates you can choose (use the id inside the genre field): ${cut(tpls, 2200)}` + (recs ? '\n' + recs : '') + (scan ? '\n' + scan + '\nUse the scanned numbers where they fit the chosen game type.' : '') + (design ? '\n' + design : '') +
            `\nAnswer with JSON only, no other words:\n{"title":"max 30 letters","genre":"one of: ${Tpl.ids().join(', ')}","theme":"one of: ${THEMES.join(', ')}","levels":3,"story":"one sentence, max 100 letters","hero":"short description"}`;
    };
    AI.plan = async (text, llm, o = {}) => {
        const fallback = AI.heuristicPlan(text, o); if (!llm) return fallback;
        try { const j = AI.safeJson(await llm(AI.PLAN_PROMPT(text, o), { maxTokens: 220 })); if (!j) return Object.assign(fallback, { note: 'AI answer was not usable; used keywords' });
            const ids = Tpl.ids(); return { title: String(j.title || fallback.title).slice(0, 30), genre: ids.includes(j.genre) ? j.genre : fallback.genre, theme: THEMES.includes(j.theme) ? j.theme : fallback.theme, levels: Math.max(1, Math.min(12, +j.levels || fallback.levels)), story: String(j.story || '').slice(0, 100), hero: String(j.hero || '').slice(0, 60), source: 'ai' };
        } catch (e) { return Object.assign(fallback, { note: 'AI not reachable: ' + e.message }); }
    };
    /* a generated game is not only mechanics: put its story into the timeline as real intro/ending cards. */
    const storySteps = (P, lines) => {
        const TL = Timeline(); if (!P || !Array.isArray(P.timeline) || !TL || !TL.step) return;
        P.cutscenes = (lines || []).filter(x => x && x.text).map(x => ({ when: x.when || 'intro', level: x.level | 0, speaker: x.speaker || 'Narrator', text: String(x.text).slice(0, 120) }));
        const add = s => { const at = s.type === 'credits' ? P.timeline.findIndex(x => x.type === 'credits') : P.timeline.findIndex(x => x.type === 'title'); P.timeline.splice(at < 0 ? P.timeline.length : at + (s.type === 'credits' ? 0 : 1), 0, s); };
        for (const c of P.cutscenes) { try { add(TL.step('cutscene', { title: c.when === 'ending' ? 'Ending' : 'Intro', speaker: c.speaker, text: c.text })); } catch (e) {} }
    };
    AI.make = async (text, base, llm, onStep, mo = {}) => {
        const say = m => { try { onStep && onStep(m); } catch (e) {} }; say('Planning...'); const plan = await AI.plan(text, llm, mo); say(`Plan (${plan.source}): ${plan.title}, ${plan.genre}, ${plan.theme}, ${plan.levels} levels`);
        const tpl = Tpl.get(plan.genre); say('Building from the ' + tpl.name + ' template...'); const out = Tpl.apply(tpl.id, base, { title: plan.title, theme: plan.theme, levels: plan.levels, story: plan.story, seed: Date.now() % 100000, console: mo.console });
        /* the scan library is a first-class build input: fit the measured numbers the game can actually receive */
        let scan = null;
        if (mo.scans && out.project) { try { const S = Scans(); if (S.counts(mo.scans, mo.records).games) { scan = S.apply(out.project, mo.scans, text + ' ' + plan.genre, { records: mo.records }); if (scan.applied.length) say('Used scanned numbers from ' + scan.sources.join(', ') + '.'); else if (scan.sources.length) say('Read scanned data from ' + scan.sources.join(', ') + '.'); } } catch (e) { say('Scanned data was not usable here.'); } }
        const lines = []; if (plan.story) lines.push({ when: 'intro', speaker: 'Narrator', text: plan.story });
        if (llm && out.project && plan.story) { try { const j = AI.safeJson(await llm(`Write 3 short cutscene lines (max 90 letters each) for the game "${plan.title}" (${plan.theme}). Story: ${plan.story}\nJSON only: {"intro":"...","middle":"...","ending":"..."}`, { maxTokens: 200 })); if (j) { if (j.intro) lines[0] = { when: 'intro', speaker: 'Narrator', text: String(j.intro).slice(0, 100) }; if (j.middle) lines.push({ when: 'level', level: 0, speaker: 'Guide', text: String(j.middle).slice(0, 100) }); if (j.ending) lines.push({ when: 'ending', speaker: 'Narrator', text: String(j.ending).slice(0, 100) }); say('Story lines written.'); } } catch (e) { say('Story lines skipped.'); } }
        if (out.project) storySteps(out.project, lines);
        say('Done.'); return Object.assign({ plan, template: tpl, scan }, out);
    };
    /* art tools: textures, ground tiles, backgrounds. With a local model it picks the tool and arguments; without one, keywords do. The maths draws the picture. */
    AI.art = async (text, llm) => { const X = typeof require === 'function' && typeof module !== 'undefined' ? require('./nrtex.js') : root.NRTex; let plan = X.fromPrompt(text), note = '';
        if (llm) { try { const j = AI.safeJson(await llm('Pick an art tool for: "' + String(text).slice(0, 200) + '"\nTools: ' + JSON.stringify(X.TOOLS) + '\nAnswer JSON only: {"tool":"texture|tileset|background","args":{...},"console":"optional"}', { maxTokens: 120 })); if (j && ['texture', 'tileset', 'background'].includes(j.tool) && j.args) { const ok = j.tool === 'background' ? X.backgrounds().includes(j.args.kind) : X.kinds().includes(j.args.kind); if (ok) plan = { tool: j.tool, args: Object.assign({}, plan.args, j.args), console: j.console || plan.console }; else note = 'model chose an unknown kind; used keywords'; } } catch (e) { note = 'AI not reachable'; } }
        return { plan, image: X.run(plan.tool, plan.args, plan.console), note }; };
    /* ask about a console problem: known fixes first (works offline); with a local model, the model gets the console facts and the matching fixes as context */
    AI.help = async (question, con, llm, extra) => {
        const K = typeof require === 'function' && typeof module !== 'undefined' ? require('./nrknowledge.js') : root.NRKnowledge, hits = K.lookup(question, con, extra).slice(0, 4), out = { fixes: hits.map(h => h.fix), answer: null };
        if (llm) { try { out.answer = await llm(K.context(con, question, extra) + 'Question from a game maker: ' + String(question).slice(0, 400) + '\nAnswer in 3 short plain sentences. Use the known fixes if they match; do not invent hardware facts.', { maxTokens: 220 }); } catch (e) { out.note = 'AI not reachable: ' + e.message; } }
        return out;
    };
    /* art director: the model picks which pictures the game needs and what each shows; NRArt draws them on this computer.
       Without a model the keyword router picks the same slots. */
    const Art = () => (typeof require === 'function' && typeof module !== 'undefined') ? require('./nrart.js') : root.NRArt;
    AI.artNeeds = text => Art().suggest(text);
    AI.ART_PROMPT = text => `You are an art director for a small retro game. The game or picture description: "${String(text).slice(0, 400)}"\nThe studio can make these pictures:\n${Art().guide()}\nChoose 3 to 8 pictures this game needs. Answer with JSON only, no other words:\n{"assets":[{"need":"one of: ${Art().IDS.join(', ')}","subject":"what it shows, max 40 letters"}]}`;
    AI.artPlan = async (text, llm) => {
        const X = Art(), fallback = X.suggest(text, 6).map(n => ({ need: n.id, subject: String(text || '').slice(0, 60) }));
        if (!llm) return { assets: fallback, source: 'keywords' };
        try {
            const j = AI.safeJson(await llm(AI.ART_PROMPT(text), { maxTokens: 280 }));
            const rows = (j && Array.isArray(j.assets) ? j.assets : []).filter(r => r && X.IDS.includes(r.need)).map(r => ({ need: r.need, subject: String(r.subject || text || '').slice(0, 60) })).slice(0, 10);
            return rows.length ? { assets: rows, source: 'ai' } : { assets: fallback, source: 'keywords', note: 'the answer did not name a picture the studio can make' };
        } catch (e) { return { assets: fallback, source: 'keywords', note: 'AI not reachable: ' + e.message }; }
    };
    AI.artKit = async (text, llm, o = {}) => {
        const X = Art(), plan = await AI.artPlan(text, llm);
        const items = plan.assets.map((r, i) => X.make(r.need, { text: r.subject || text, seed: (o.seed || 7) + i * 13 })).filter(r => r && (r.image || r.photo));
        return { plan: plan, items: items };
    };
    /* talk to a local server on this computer. kind: 'llama' (llama.cpp /v1/chat/completions) or 'ollama' (/api/chat). fetchFn lets the desktop program route it through its own server. */
    AI.client = (cfg = {}, fetchFn) => {
        const f = fetchFn || (typeof fetch !== 'undefined' ? fetch.bind(globalThis) : null), url = cfg.url || (cfg.kind === 'ollama' ? 'http://127.0.0.1:11434' : 'http://127.0.0.1:8080');
        if (!/^https?:\/\/(127\.0\.0\.1|localhost|\[::1\])(:\d+)?/.test(url)) throw new Error('The AI server must run on this computer (127.0.0.1).');
        return async (prompt, o = {}) => {
            const msgs = [{ role: 'user', content: prompt }];
            if (cfg.kind === 'ollama') { const r = await f(url + '/api/chat', { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify({ model: cfg.model || 'qwen2.5:7b', messages: msgs, stream: false, options: { temperature: .6, num_predict: o.maxTokens || 300 } }) }); const j = await r.json(); return j.message && j.message.content; }
            const r = await f(url + '/v1/chat/completions', { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify(Object.assign({ model: cfg.model || 'local', messages: msgs, temperature: .6, max_tokens: o.maxTokens || 300 }, o.grammar && cfg.kind !== 'ollama' ? { grammar: o.grammar } : {})) }); const j = await r.json(); return j.choices && j.choices[0] && j.choices[0].message.content;
        };
    };
    /* WP-4.5: model providers behind one interface. Every provider turns config into  llm(prompt, {maxTokens, grammar}) -> Promise<string>.
       'none' gives null, so every caller uses its keyword fallback and the studio works with no model and no network.
       Local providers only talk to 127.0.0.1. Cloud providers are opt-in: cfg.cloud must be true AND a key given, otherwise no request is made.
       The key is only ever sent in the request header to the provider's own https address; it is never put in a prompt, an error or a log. */
    const CLOUD_HOSTS = { openai: 'https://api.openai.com', anthropic: 'https://api.anthropic.com' };
    const httpsOk = (url, host) => String(url || '').replace(/\/+$/, '').indexOf(host) === 0;
    AI.providers = {
        none: { id: 'none', name: 'No model (keywords only)', local: true, network: false, make: () => null },
        llama: { id: 'llama', name: 'Local llama.cpp server', local: true, network: false, make: (cfg, f) => AI.client(Object.assign({}, cfg, { kind: 'llama' }), f) },
        ollama: { id: 'ollama', name: 'Local Ollama', local: true, network: false, make: (cfg, f) => AI.client(Object.assign({}, cfg, { kind: 'ollama' }), f) },
        openai: { id: 'openai', name: 'OpenAI-compatible cloud (opt-in)', local: false, network: true, make: (cfg, f) => {
            const fn = f || (typeof fetch !== 'undefined' ? fetch.bind(globalThis) : null), url = (cfg.url || CLOUD_HOSTS.openai).replace(/\/+$/, '');
            if (!httpsOk(url, 'https://')) throw new Error('A cloud provider must use an https address.');
            return async (prompt, o = {}) => { const r = await fn(url + '/v1/chat/completions', { method: 'POST', headers: { 'content-type': 'application/json', authorization: 'Bearer ' + cfg.apiKey }, body: JSON.stringify({ model: cfg.model || 'gpt-4o-mini', messages: [{ role: 'user', content: prompt }], temperature: .6, max_tokens: o.maxTokens || 300 }) }); if (r && r.ok === false) throw new Error('The cloud model answered with an error (' + r.status + ').'); const j = await r.json(); return j.choices && j.choices[0] && j.choices[0].message.content; }; } },
        anthropic: { id: 'anthropic', name: 'Claude API cloud (opt-in)', local: false, network: true, make: (cfg, f) => {
            const fn = f || (typeof fetch !== 'undefined' ? fetch.bind(globalThis) : null), url = (cfg.url || CLOUD_HOSTS.anthropic).replace(/\/+$/, '');
            if (!httpsOk(url, 'https://')) throw new Error('A cloud provider must use an https address.');
            return async (prompt, o = {}) => { const r = await fn(url + '/v1/messages', { method: 'POST', headers: { 'content-type': 'application/json', 'x-api-key': cfg.apiKey, 'anthropic-version': '2023-06-01' }, body: JSON.stringify({ model: cfg.model || 'claude-haiku-5-5', max_tokens: o.maxTokens || 300, messages: [{ role: 'user', content: prompt }] }) }); if (r && r.ok === false) throw new Error('The cloud model answered with an error (' + r.status + ').'); const j = await r.json(); return j.content && j.content[0] && j.content[0].text; }; } }
    };
    AI.providerList = () => Object.keys(AI.providers).map(k => { const p = AI.providers[k]; return { id: p.id, name: p.name, local: p.local, network: p.network }; });
    /* cfg: {provider, url, model, apiKey, cloud}. Returns {llm, provider, note}. llm is null when there is no usable model: callers then use keywords. Never throws. */
    AI.provider = (cfg = {}, fetchFn) => {
        const id = cfg.provider || (cfg.kind === 'ollama' || cfg.kind === 'llama' ? cfg.kind : 'none'), p = AI.providers[id];
        if (!p) return { llm: null, provider: 'none', note: 'Unknown model provider "' + id + '"; using keywords only.' };
        if (!p.local && !(cfg.cloud === true && cfg.apiKey)) return { llm: null, provider: 'none', note: p.name + ' is off until you switch cloud on and give a key; using keywords only.' };
        try { return { llm: p.make(cfg, fetchFn), provider: id, note: '' }; } catch (e) { return { llm: null, provider: 'none', note: String(e.message || e).replace(cfg.apiKey || '\u0000', '***') + ' Using keywords only.' }; }
    };
    /* wraps any llm so a dead server, a bad key or no network gives null-like failure the callers already handle, and the key never appears in the message */
    AI.safeLlm = (llm, cfg = {}) => llm ? async (prompt, o) => { try { return await llm(prompt, o); } catch (e) { throw new Error(String(e && e.message || e).split(cfg.apiKey || '\u0000').join('***')); } } : null;
    if (typeof module !== 'undefined') module.exports = AI; else root.NRAI = AI;
})(typeof window !== 'undefined' ? window : globalThis);
