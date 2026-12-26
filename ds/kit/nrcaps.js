/* nrcaps.js (v1.1) - the capability map: every lever a game has, and what values are actually allowed.
 * The list is built from the objects the exporters really read (NRArcade.DEFAULTS[mode], P.race, P.meta, P.songs,
 * P.puzzle, P.fight, P.bracelet, P.godsim, P.sigil, P.world), so a knob it reports exists, and a limit it reports is
 * one the kit enforces or the format can hold. Nothing here invents a setting: keys without a declared limit are
 * reported as "any", not given a made-up range.
 *
 *   C.list(P)                    -> [{key,label,group,type,value,default,domain}] (flat, current values)
 *   C.groups(P)                  -> the same, grouped: identity / gameplay / level / music
 *   C.set(P,key,value)           -> {ok,msg,key,from,to}  (refuses unknown keys and out-of-domain values)
 *   C.songs(P)                   -> [{i,name}] the tracks this project carries
 *   C.remix(P,{seed,strength})   -> {ok,changed:[{key,from,to}]} presentation + kit-safe gameplay, deterministic
 *   C.remixLevel(P,li,{seed,tries}) -> {ok,changed,check} moves things, then proves the level still finishes
 *   C.brief(P,{compact})         -> plain text for an AI prompt: engine, console, limits, every lever and its domain
 * Used by nrtools.js (caps_list / caps_brief / caps_set / caps_remix), devkit.js (`caps`) and the editor Identity tab.
 * What it does NOT decide: whether a value makes a good game. It only proves the value is legal for this build. */
(function (root) {
    'use strict';
    const C = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Arc = () => isNode ? require('./nrarcade.js') : root.NRArcade;
    const Kit = () => isNode ? require('./nrkit.js') : root.NRKit;
    const Col = () => isNode ? require('./nrcolor.js') : root.NRColor;
    const Fit = () => isNode ? require('./nrfit.js') : root.NRFit;
    const Tpl = () => isNode ? require('./nrtemplates.js') : root.NRTemplates;
    /* Domains are read from nrlimits.js - the same table set_race and the packers clamp with - so the map cannot drift. */
    const Lim = () => isNode ? require('./nrlimits.js') : root.NRLimits;
    const limits = () => { const L = Lim(); return { 'race.laps': L.RACE.laps, 'race.rivals': L.RACE.rivals, 'race.players': L.RACE.players, 'race.cc': L.RACE.cc, 'race.skill': L.RACE.skill, 'meta.lives': L.SIDE2D.lives, 'arcade.cfg.lives': L.LIVES }; };
    const SUFFIX = ['Deluxe', 'Remix', 'After Hours', 'Midnight Cut', 'Pocket Edition', 'Arcade Cut', 'Director\'s Cut', 'Turbo'];
    const rng = seed => { let s = (seed >>> 0) || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };
    const hex = /^#[0-9a-f]{6}$/i;
    const palette = () => (Col().PALETTE || []).slice();
    const getPath = (o, key) => { let c = o; for (const s of String(key).split('.')) { if (c == null) return undefined; c = c[s]; } return c; };
    const setPath = (o, key, v) => { const p = String(key).split('.'); let c = o; for (let i = 0; i < p.length - 1; i++) { if (c[p[i]] == null) c[p[i]] = {}; c = c[p[i]]; } const old = c[p[p.length - 1]]; c[p[p.length - 1]] = v; return old; };
    const typeOf = v => Array.isArray(v) ? 'list' : v === null ? 'null' : typeof v;
    const clone = o => JSON.parse(JSON.stringify(o));
    const knob = (key, label, group, value, def, domain) => ({ key, label, group, type: typeOf(value === undefined ? def : value), value, default: def, domain: domain || null });
    const num = (key, label, group, value, def, range) => knob(key, label, group, value, def, range ? { min: range[0], max: range[1] } : null);
    const str = (key, label, group, value, def, n) => knob(key, label, group, value, def, n ? { maxLen: n } : null);

    /* which engine object this project is built for, in the words the studio uses */
    C.engine = P => {
        if (!P) return 'none';
        if (P.bracelet) return 'bracelet';
        if (P.godsim) return 'godsim';
        if (P.moonlight) return 'moonlight';
        if (P.sigil) return 'music';
        if (P.fight) return 'fight';
        if (P.puzzle) return 'puzzle';
        if (P.arcade && P.arcade.mode) return 'arcade:' + P.arcade.mode;
        if (P.race) return 'race';
        if (P.world && P.world.maps && P.world.maps.length) return 'world';
        if (P.levels && P.levels.length) return 'side2d';
        return 'project';
    };
    C.songs = P => ((P && P.songs) || []).map((s, i) => ({ i, name: String((s && s.name) || 'Song ' + (i + 1)) }));
    const songDomain = P => { const n = C.songs(P).length; return n ? [0, n - 1] : null; };

    /* identity knobs exist for every project, whatever plays it */
    const identity = P => {
        const M = P.meta || (P.meta = {}), out = [];
        out.push(str('meta.title', 'Game title', 'identity', M.title, '', 30));
        out.push(str('meta.author', 'Author', 'identity', M.author, '', 30));
        out.push(str('meta.tagline', 'Tagline', 'identity', M.tagline, '', 60));
        out.push(knob('genre', 'Genre', 'identity', P.genre, '', null));
        out.push(knob('console', 'Console', 'identity', P.console, '', { enum: ['ds', 'snes', 'gba', 'gbc', 'gb', 'nes', 'psx', 'n64', 'pc', 'xbox'] }));
        out.push(knob('theme', 'Theme', 'identity', P.theme, '', null));
        if (P.arcade && P.arcade.cfg) out.push(str('arcade.cfg.title', 'Title on the game screen', 'identity', P.arcade.cfg.title, '', 30));
        return out;
    };
    /* story is a first-class identity lever too: the assistant and Identity tab can edit the same fields the Story tab does */
    const story = P => {
        const St = P.story || (P.story = {});
        return [str('story.intro', 'Story: who you are', 'identity', St.intro, '', 400),
            str('story.goal', 'Story: what you do', 'identity', St.goal, '', 300),
            str('story.ending', 'Story: ending', 'identity', St.ending, '', 300),
            str('credits', 'Credits', 'identity', P.credits, '', 300)];
    };
    /* gameplay knobs come straight from the defaults table the engine merges its config over */
    const gameplay = P => {
        const out = [], D = Arc().DEFAULTS || {};
        if (P.arcade && P.arcade.mode && D[P.arcade.mode]) {
            const def = D[P.arcade.mode];
            for (const k of Object.keys(def)) {
                if (k === 'design' || k === 'title') continue;
                const cur = P.arcade.cfg && k in P.arcade.cfg ? P.arcade.cfg[k] : def[k], isCol = /^color/.test(k), SK = P.arcade.mode === 'skate' ? Lim().SKATE : null, sk = SK && SK[k];
                const dom = isCol ? { palette: true } : sk ? { min: sk[0], max: sk[1] }
                    : (P.arcade.mode === 'skate' && k === 'spot') ? { enum: [0, 1, 2], labels: ['Plaza', 'Bowl', 'Street'] }
                    : limits()['arcade.cfg.' + k] ? { min: limits()['arcade.cfg.' + k][0], max: limits()['arcade.cfg.' + k][1] } : null;
                out.push(knob('arcade.cfg.' + k, k, 'gameplay', cur, def[k], dom));
            }
        }
        if (P.race) for (const k of ['laps', 'rivals', 'players', 'cc', 'skill']) {
            const d = limits()['race.' + k];
            out.push(knob('race.' + k, k, 'gameplay', P.race[k], k === 'laps' ? 3 : k === 'rivals' ? 3 : k === 'players' ? 1 : k === 'cc' ? 1 : 1, { min: d[0], max: d[1] }));
        }
        if (P.world && P.world.player) {
            const W = Lim().WORLD, pl = P.world.player;
            out.push(num('world.player.hp', 'Player HP', 'gameplay', pl.hp, 5, W.hp));
            out.push(num('world.player.attack', 'Player attack', 'gameplay', pl.attack, 1, W.attack));
            out.push(num('world.player.speed', 'Player speed', 'gameplay', pl.speed, 1.4, W.speed));
            (P.world.maps || []).forEach((m, i) => {
                out.push(num('world.maps.' + i + '.w', 'Map ' + (i + 1) + ' (' + (m.name || 'untitled') + ') width', 'level', m.w, 32, W.map));
                out.push(num('world.maps.' + i + '.h', 'Map ' + (i + 1) + ' height', 'level', m.h, 32, W.map));
            });
        }
        if (P.levels && P.levels.length) {
            out.push(num('meta.lives', 'Lives', 'gameplay', (P.meta || {}).lives, 3, Lim().SIDE2D.lives));
            (P.levels || []).forEach((L, i) => out.push(num('levels.' + i + '.w', 'Level ' + (i + 1) + ' (' + (L.name || 'untitled') + ') width', 'level', L.w, 96, Lim().SIDE2D.width)));
            const feels = Object.keys(Kit().PHYSICS || {});
            const themes = (() => { try { const S = isNode ? require('./nrside2d.js') : root.NRSide2D; return S && S.THEME_IDS ? S.THEME_IDS() : ['grass', 'cave', 'castle', 'ghost']; } catch (e) { return ['grass', 'cave', 'castle', 'ghost']; } })();
            out.push(knob('style.theme', 'Level theme', 'identity', (P.style || {}).theme, 'grass', { enum: themes }));
            if (feels.length) out.push(knob('style.feel', 'Movement feel', 'gameplay', (P.style || {}).feel, 'classic', { enum: feels }));
        }
        return out;
    };
    /* puzzle / fight / bracelet / god sim / sigil own their data blocks; these are the packers' real clamps */
    const puzzle = P => {
        const out = [], L = Lim().PUZZLE;
        if (!P.puzzle) return out;
        for (const mode of ['match3', 'bracelet']) {
            const S = P.puzzle[mode]; if (!S) continue;
            out.push(str('puzzle.' + mode + '.title', (mode === 'match3' ? 'Match-3' : 'Bracelet') + ' title', 'identity', S.title, '', L.titleLen));
            if (mode === 'match3') {
                out.push(num('puzzle.match3.w', 'Gems across', 'gameplay', S.w, 8, L.w));
                out.push(num('puzzle.match3.h', 'Gems down', 'gameplay', S.h, 8, L.h));
                out.push(num('puzzle.match3.colors', 'Gem colours', 'gameplay', S.colors, 5, L.colors));
                out.push(num('puzzle.match3.moves', 'Moves', 'gameplay', S.moves, 20, L.moves));
                out.push(num('puzzle.match3.goal', 'Score goal', 'gameplay', S.goal, 1000, L.goal));
            } else {
                out.push(num('puzzle.bracelet.threads', 'Threads per row', 'gameplay', S.threads, 6, L.threads));
                out.push(num('puzzle.bracelet.rows', 'Rows in the pattern', 'gameplay', S.rows, 10, L.rows));
                out.push(num('puzzle.bracelet.tries', 'Tries', 'gameplay', S.tries, 6, L.tries));
                out.push(knob('puzzle.bracelet.pattern', 'Pattern', 'gameplay', S.pattern, 'chevron', { enum: ['chevron', 'diagonal', 'candy', 'diamond'] }));
            }
        }
        return out;
    };
    const fight = P => {
        const out = [], L = Lim().FIGHT;
        if (!P.fight) return out;
        out.push(str('fight.title', 'Fight title', 'identity', P.fight.title, '', L.titleLen));
        (P.fight.fighters || []).forEach((f, i) => {
            out.push(str('fight.fighters.' + i + '.name', 'Fighter ' + (i + 1) + ' name', 'identity', f.name, '', L.nameLen));
            out.push(num('fight.fighters.' + i + '.hp', 'Fighter ' + (i + 1) + ' health', 'gameplay', f.hp, 100, L.hp));
            out.push(num('fight.fighters.' + i + '.power', 'Fighter ' + (i + 1) + ' power', 'gameplay', f.power, 1, L.power));
            out.push(num('fight.fighters.' + i + '.speed', 'Fighter ' + (i + 1) + ' speed', 'gameplay', f.speed, 1, L.speed));
        });
        return out;
    };
    const bracelet = P => {
        const L = Lim().BRACELET; if (!P.bracelet) return [];
        const cfg = P.bracelet.cfg || (P.bracelet.cfg = {});
        return [str('bracelet.cfg.title', 'Shop title', 'identity', cfg.title, '', L.titleLen),
            num('bracelet.cfg.startMoney', 'Starting money ($)', 'gameplay', cfg.startMoney, 60, L.money),
            num('bracelet.cfg.days', 'Days in the season', 'gameplay', cfg.days, 28, L.days)];
    };
    const godsim = P => {
        const L = Lim().GODSIM; if (!P.godsim) return [];
        const cfg = P.godsim.cfg || (P.godsim.cfg = {});
        return [str('godsim.cfg.title', 'Cosmos title', 'identity', cfg.title, '', L.titleLen),
            num('godsim.cfg.pace', 'Pace (lower = longer stages)', 'gameplay', cfg.pace, 25, L.pace),
            num('godsim.cfg.seed', 'World seed', 'gameplay', cfg.seed, 7, null)];
    };
    const moonlight = P => {
        const L = Lim().MOONLIGHT; if (!P.moonlight) return [];
        const m = P.moonlight, out = [num('moonlight.gold', 'Starting gold', 'gameplay', m.gold, 250, L.gold), num('moonlight.minutes', 'Frames per game minute (lower = shorter day)', 'gameplay', m.minutes, 42, L.minutes)];
        (m.items || []).forEach((it, i) => { out.push(str('moonlight.items.' + i + '.name', 'Item ' + (i + 1) + ' name', 'gameplay', it.name, '', 11), num('moonlight.items.' + i + '.sell', 'Item ' + (i + 1) + ' shipping price', 'gameplay', it.sell, 0, L.sell), num('moonlight.items.' + i + '.stack', 'Item ' + (i + 1) + ' stack size', 'gameplay', it.stack, 99, L.stack)); });
        (m.crops || []).forEach((c, i) => out.push(num('moonlight.crops.' + i + '.days', 'Crop ' + (i + 1) + ' days to grow', 'gameplay', c.days, 4, L.days), num('moonlight.crops.' + i + '.yield', 'Crop ' + (i + 1) + ' harvest count', 'gameplay', c.yield, 1, L.yield)));
        return out;
    };
    const sigil = P => {
        const S = P.sigil, L = Lim().SIGIL; if (!S) return [];
        const out = [str('sigil.name', 'Song name', 'music', S.name, 'NEW SONG', L.nameLen),
            num('sigil.bpm', 'Tempo (BPM)', 'music', S.bpm, 100, L.bpm),
            num('sigil.swing', 'Swing', 'music', S.swing, 0, L.swing),
            num('sigil.master', 'Master volume', 'music', S.master, 110, L.master),
            num('sigil.npat', 'Patterns', 'music', S.npat, 5, L.npat),
            num('sigil.chainlen', 'Song length (patterns)', 'music', S.chainlen, 1, L.chainlen),
            knob('sigil.kit', 'Drum kit', 'music', S.kit, 0, { enum: [0, 1, 2, 3], labels: ['Graveyard', 'Cassette', 'Northside', 'Club'] }),
            num('sigil.meloct', 'Melody octave', 'music', S.meloct, 4, L.meloct),
            num('sigil.bassnote', 'Bass root note', 'music', S.bassnote, 33, L.note)];
        (S.vol || []).forEach((v, i) => out.push(num('sigil.vol.' + i, 'Track ' + (i + 1) + ' volume', 'music', v, 100, L.vol)));
        (S.pitch || []).forEach((v, i) => out.push(num('sigil.pitch.' + i, 'Track ' + (i + 1) + ' pitch', 'music', v, 0, L.pitch)));
        return out;
    };
    const music = P => {
        const out = [], M = P.meta || {}, sd = songDomain(P);
        if (!C.songs(P).length) return out;
        out.push(knob('meta.titleSong', 'Title screen track', 'music', M.titleSong, 0, sd ? { min: sd[0], max: sd[1] } : null));
        out.push(knob('meta.clearSong', 'Victory track', 'music', M.clearSong, 0, sd ? { min: sd[0], max: sd[1] } : null));
        (P.levels || []).forEach((L, i) => out.push(knob('levels.' + i + '.song', 'Level ' + (i + 1) + ' (' + (L.name || 'untitled') + ') track', 'music', L.song, 0, sd ? { min: sd[0], max: sd[1] } : null)));
        return out;
    };
    C.list = P => !P ? [] : identity(P).concat(story(P), gameplay(P), puzzle(P), fight(P), bracelet(P), godsim(P), moonlight(P), sigil(P), music(P));
    C.groups = P => { const g = {}; C.list(P).forEach(k => (g[k.group] = g[k.group] || []).push(k)); return g; };
    C.find = (P, key) => C.list(P).find(k => k.key === key) || null;

    const inDomain = (dom, v) => {
        if (!dom) return null;
        if (dom.enum) return dom.enum.includes(v) ? null : 'one of: ' + dom.enum.join(', ');
        if (dom.palette) return typeof v === 'string' && hex.test(v) ? null : 'a #rrggbb colour';
        if (dom.maxLen != null && String(v).length > dom.maxLen) return 'at most ' + dom.maxLen + ' letters';
        if (dom.min != null) { const n = +v; if (!isFinite(n)) return 'a number'; if (n < dom.min || n > dom.max) return 'between ' + dom.min + ' and ' + dom.max; }
        return null;
    };
    const resizeMap = (L, w, h) => {
        const nw = w == null ? L.w : w, nh = h == null ? L.h : h, m = new Array(nw * nh).fill(0);
        for (let y = 0; y < Math.min(nh, L.h); y++) for (let x = 0; x < Math.min(nw, L.w); x++) m[y * nw + x] = L.map[y * L.w + x];
        L.map = m; L.w = nw; L.h = nh; L.objects = (L.objects || []).filter(o => o.x < nw && o.y < nh);
    };
    const resizeWorldMap = (m, w, h) => {
        const nw = w == null ? m.w : w, nh = h == null ? m.h : h;
        for (const layer of ['ground', 'over']) {
            const a = new Array(nw * nh).fill(0);
            for (let y = 0; y < Math.min(nh, m.h); y++) for (let x = 0; x < Math.min(nw, m.w); x++) a[y * nw + x] = (m[layer] || [])[y * m.w + x] || 0;
            m[layer] = a;
        }
        m.w = nw; m.h = nh; m.entities = (m.entities || []).filter(e => e.x < nw && e.y < nh);
    };
    /* set one lever, with the real domain check. Refusals change nothing. */
    C.set = (P, key, value) => {
        if (!P) return { ok: false, msg: 'No game open.' };
        const k = C.find(P, key);
        if (!k) return { ok: false, msg: 'This game has no \"' + key + '\". Changeable: ' + C.list(P).map(x => x.key).join(', ') };
        let v = value;
        if (k.type === 'null') return { ok: false, msg: key + ' is an optional slot the engine leaves empty (null); the map cannot set it yet.' };
        if (k.type === 'number') { v = +v; if (!isFinite(v)) return { ok: false, msg: key + ' is a number.' }; }
        else if (k.type === 'boolean') v = (v === true || v === 'true' || v === 1);
        else v = String(v);
        const bad = inDomain(k.domain, v);
        if (bad) return { ok: false, msg: key + ' must be ' + bad + '.' };
        const lv = /^levels\.(\d+)\.(w|h)$/.exec(key);
        if (lv) { resizeMap(P.levels[+lv[1]], lv[2] === 'w' ? v : null, lv[2] === 'h' ? v : null); return { ok: true, msg: key + ' = ' + v, key, from: null, to: v }; }
        const wm = /^world\.maps\.(\d+)\.(w|h)$/.exec(key);
        if (wm) { resizeWorldMap(P.world.maps[+wm[1]], wm[2] === 'w' ? v : null, wm[2] === 'h' ? v : null); return { ok: true, msg: key + ' = ' + v, key, from: null, to: v }; }
        const from = getPath(P, key);
        setPath(P, key, v);
        if (/^story\.(intro|goal|ending)$/.test(key)) { const Sh = isNode ? require('./nrshell.js') : root.NRShell; if (Sh && Sh.set) Sh.set(P, key, v); }
        if (key === 'meta.title') { [P.arcade && P.arcade.cfg, P.godsim && P.godsim.cfg, P.berea && P.berea.cfg, P.race].forEach(x => { if (x) x.title = v; }); }
        return { ok: true, msg: key + ' = ' + JSON.stringify(v) + ' (was ' + JSON.stringify(from) + ')', key, from, to: v };
    };

    /* seeded variation with a guarantee: presentation plus only the gameplay keys whose range the kit already enforces,
       so a remixed game is still the same game and still finishes. Same seed -> same result. */
    C.remix = (P, o = {}) => {
        if (!P) return { ok: false, msg: 'No game open.', changed: [] };
        const seed = (o.seed == null ? 1 : o.seed) >>> 0, r = rng(seed * 2654435761 + 7), changed = [];
        const trySet = (key, value) => { const res = C.set(P, key, value); if (res.ok) changed.push({ key, from: res.from, to: res.to }); return res.ok; };
        const M = P.meta || (P.meta = {}), suf = SUFFIX[Math.floor(r() * SUFFIX.length)], base = String(M.title || 'My Game').replace(/\s*[-:]\s*(Deluxe|Remix|After Hours|Midnight Cut|Pocket Edition|Arcade Cut|Director's Cut|Turbo)\s*$/i, '').slice(0, Math.max(1, 30 - suf.length - 1));
        trySet('meta.title', (base + ' ' + suf).slice(0, 30));
        const pal = palette(), cfg = P.arcade && P.arcade.cfg;
        if (pal.length >= 2 && cfg) {
            if ('color' in cfg) trySet('arcade.cfg.color', pal[Math.floor(r() * pal.length)]);
            if ('color2' in cfg) { let c2 = pal[Math.floor(r() * pal.length)]; if (cfg.color && c2.toLowerCase() === String(cfg.color).toLowerCase()) c2 = pal[(pal.indexOf(c2) + 1) % pal.length]; trySet('arcade.cfg.color2', c2); }
        }
        const songs = C.songs(P);
        if (songs.length > 1) {
            trySet('meta.titleSong', Math.floor(r() * songs.length));
            trySet('meta.clearSong', songs.length - 1);
            (P.levels || []).forEach((L, i) => trySet('levels.' + i + '.song', (i + 1) % (songs.length - 1 || 1)));
        }
        if (P.race) { const R = Lim().RACE, pick = (k, a, b) => Lim().clamp(a + Math.floor(r() * (b - a + 1)), R[k]);
            trySet('race.laps', pick('laps', 2, 5)); trySet('race.rivals', pick('rivals', 1, 3)); trySet('race.cc', pick('cc', 1, 3)); trySet('race.skill', pick('skill', 1, 3)); }
        if (cfg && 'lives' in cfg) trySet('arcade.cfg.lives', Lim().clamp(3 + Math.floor(r() * 5), Lim().LIVES));
        if (P.sigil) { const L = Lim().SIGIL;
            trySet('sigil.kit', Math.floor(r() * (L.kit[1] + 1)));
            trySet('sigil.bpm', L.bpm[0] + Math.floor(r() * 121));
            if (r() < 0.5) trySet('sigil.swing', Math.floor(r() * 9)); }
        if (P.puzzle && P.puzzle.match3) { const L = Lim().PUZZLE;
            trySet('puzzle.match3.colors', L.colors[0] + Math.floor(r() * (L.colors[1] - L.colors[0] + 1)));
            if (r() < 0.5) trySet('puzzle.match3.moves', L.moves[0] + Math.floor(r() * 30)); }
        if (P.bracelet) trySet('bracelet.cfg.days', 14 + Math.floor(r() * 43));
        if (P.godsim) trySet('godsim.cfg.pace', 15 + Math.floor(r() * 46));
        if (P.fight) (P.fight.fighters || []).forEach((f, i) => { if (r() < 0.5) trySet('fight.fighters.' + i + '.hp', 60 + Math.floor(r() * 61)); });
        return { ok: true, msg: 'Remixed with seed ' + seed + ': ' + changed.length + ' change' + (changed.length === 1 ? '' : 's') + '.', seed, changed };
    };

    /* seeded level remix with a capacity check: move things around, then let NRKit's exact player simulation prove the
       goal is still reachable. A level that fails the check is left exactly as it was. */
    C.remixLevel = (P, li, o = {}) => {
        if (!P || !P.levels || !P.levels[li]) return { ok: false, msg: 'No such level.', changed: [] };
        const seed = (o.seed == null ? 1 : o.seed) >>> 0, tries = Math.max(1, Math.min(40, o.tries || 12)), movable = ['coin', 'heart', 'walker', 'hopper', 'flyer', 'spring'];
        for (let attempt = 0; attempt < tries; attempt++) {
            const r = rng((seed + attempt * 7919) >>> 0), L = clone(P.levels[li]), used = new Set(), changed = [];
            const solid = (x, y) => { const t = L.map[y * L.w + x]; return t === 1 || t === 2; }, free = (x, y) => !L.map[y * L.w + x] && !L.objects.some(q => q.x === x && q.y === y);
            for (const ob of L.objects) {
                if (!movable.includes(ob.type) || r() > 0.7) continue;
                for (let k = 0; k < 60; k++) {
                    const x = 1 + Math.floor(r() * Math.max(1, L.w - 2)), y = 1 + Math.floor(r() * Math.max(1, L.h - 2)), key = x + ',' + y;
                    if (used.has(key) || !free(x, y)) continue;
                    if (ob.type !== 'flyer' && !solid(x, y + 1)) continue;
                    used.add(key); changed.push({ type: ob.type, from: [ob.x, ob.y], to: [x, y] }); ob.x = x; ob.y = y; break;
                }
            }
            if (!changed.length) continue;
            const probe = Object.assign({}, P, { levels: P.levels.map((x, i) => i === li ? L : x) });
            const check = Kit().checkLevel(probe, li);
            if (check.ok && check.reachable !== false) {
                P.levels[li] = L;
                return { ok: true, msg: 'Remixed level ' + (li + 1) + ': ' + changed.length + ' thing' + (changed.length === 1 ? '' : 's') + ' moved, still finishable.', seed, tries: attempt + 1, changed, check };
            }
        }
        const check = Kit().checkLevel(P, li);
        return { ok: false, msg: 'No playable rearrangement found in ' + tries + ' tries; the level was not changed.', seed, tries, changed: [], issues: check.issues || [], check };
    };

    /* the text an AI gets: what this game is, where it can go, every lever and its legal values */
    C.brief = (P, o = {}) => {
        if (!P) return 'No game is open.';
        const eng = C.engine(P), M = P.meta || {}, F = Fit().CONSOLES || {}, con = P.console || M.console, songs = C.songs(P), ks = C.list(P), compact = !!o.compact;
        const limits = F[con], known = !!(P.genre && Tpl().ids && Tpl().ids().includes(P.genre)), tpl = known ? Tpl().get(P.genre) : null, can = tpl ? Fit().consolesFor(tpl.id) : [];
        const line = k => k.key + ' (' + (k.domain ? (k.domain.enum ? 'one of ' + k.domain.enum.join('/') : k.domain.palette ? '#rrggbb from the 24-colour palette' : k.domain.min != null ? k.domain.min + '..' + k.domain.max : 'max ' + k.domain.maxLen + ' letters') : 'any') + ') = ' + JSON.stringify(k.value);
        const grp = C.groups(P);
        const head = 'Game: \"' + (M.title || 'untitled') + '\" by ' + (M.author || 'unknown') + ' - engine ' + eng + ', console ' + (con || 'not chosen') + (limits ? ' (' + limits.name + ', ROM ' + limits.romMB + ' MB, ' + limits.oam + ' sprites, ' + limits.ch + ' sound channels)' : '') + '.';
        const exp = (can.length ? 'Exports that exist today: ' + can.join(', ') + '.' : 'No template match for this genre, so export coverage is unknown.') +
            (can.length && con && !can.includes(con) ? ' NOTE: the project console field says ' + con + ', which this engine does not export to - set console to one of ' + can.join(', ') + ' before exporting.' : '');
        if (compact) return head + ' ' + exp + ' Changeable levers: ' + ks.length + ' (' + Object.keys(grp).map(g => g + ' ' + grp[g].length).join(', ') + '). Music: ' + songs.map(s => s.name).join(' | ') + '. Use caps_list for every key and its legal range.';
        return [head, exp,
            'Songs (' + songs.length + '): ' + (songs.map(s => s.i + '=' + s.name).join(' | ') || 'none - this game has no music data'),
            'Levers (' + ks.length + '), all legal values shown:',
            ...Object.keys(grp).map(g => '  ' + g + ':\n    ' + grp[g].map(line).join('\n    ')),
            'Rules: caps_set refuses a value outside its domain and changes nothing; keys marked \"any\" have no declared limit (that does not make every value a good one). caps_remix only changes presentation and the kit-enforced ranges, so it cannot break a level; caps_remix_level moves level things and keeps only rearrangements its playability check proves finishable.'
        ].join('\n');
    };
    if (isNode) module.exports = C; else root.NRCaps = C;
})(typeof window !== 'undefined' ? window : globalThis);
