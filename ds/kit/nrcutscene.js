/* nrcutscene.js - the cutscene builder shared by every engine.
 *
 * One scene picks a WORLD (a platformer level, an RPG map, an arcade/sport/sim engine, the fight ring, the puzzle
 * board, the rhythm set, the bracelet shop, the god sim, the western town...), the CHARACTERS standing in it, the TEXT
 * they say and the AUDIO that plays (a music track plus a sound cue). NRCutscene.frame draws the composed shot, so
 * the editor can show exactly what the scene looks like before it is played or exported.
 *
 *   C.worlds(P)              -> every world this project can build a scene in (all engines, not just the active one)
 *   C.cast(P)                -> the characters that can stand in a scene (shared cast, hero, fighters)
 *   C.music(P) / C.sfx()     -> the tracks and cues a scene can use
 *   C.scene(P, o) / C.norm(s)-> a new scene / a scene with every field filled in
 *   C.frame(P, scene, g, o)  -> draw the shot into a 2D context (w x h, default 320x240); o.t animates the typing
 *   C.toStep(P, scene)       -> the Timeline step that plays the scene (type 'cutscene', scene attached)
 *   C.applyTimeline(P)       -> (re)build the timeline's cutscene steps from P.cutscenes, in intro / before-level / ending order
 *   C.fromStep(step)         -> a scene made from an older cutscene step, so old projects are editable
 *   C.levelAudio(P)          -> the music/sound cue each level or map plays (levels[].song, maps[].song)
 *
 * No DOM: the caller passes a 2D context, which is what lets the tests check every engine without a browser.
 */
(function (root) {
    'use strict';
    const C = {}, node = typeof require === 'function' && typeof module !== 'undefined';
    const req = m => { try { return node ? require(m) : null; } catch (e) { return null; } };
    const A = node ? req('./nrarcade.js') : root.NRArcade, K = node ? req('./nrkit.js') : root.NRKit;
    let uid = 1; C.newId = () => 'c' + (uid++) + Math.floor(Math.random() * 1e4).toString(36);

    C.SHOTS = { wide: 'Wide shot', medium: 'Medium shot', close: 'Close-up', over: 'Over the shoulder' };
    C.WHENS = { intro: 'Before the game starts', level: 'Before a world / level', ending: 'At the end' };

    /* ---- colours: the same number the Characters tab stores, turned into a pixel colour here ---- */
    const SKIN = ['#f2d3b8', '#e0b48c', '#c99a76', '#a9754f', '#8a5a3a', '#6b4226', '#4a2e1c', '#2f1d12'];
    const HAIR = ['#1b1410', '#3a2a1c', '#6a4a2a', '#b08a4a', '#d8c08a', '#8a2a2a', '#4a5a8a', '#cccccc'];
    const TOPS = ['#3c78d8', '#d84a4a', '#4ad86a', '#d8c84a', '#8a4ad8', '#4ad8d8', '#d8844a', '#eeeeee', '#33333f', '#7a5ad8'];
    const PANTS = ['#2b3350', '#4a3a2a', '#2a4a3a', '#5a2a3a', '#333333', '#6a6a7a', '#8a6a4a', '#1a1a2a', '#4a5a7a', '#7a4a6a'];
    const TINT = { level: ['#8fc4e8', '#6aa860'], world: ['#9ed0a8', '#4a8a58'], arcade: ['#2a2a44', '#4a4a66'], level3d: ['#7a86a8', '#575f7a'], fight: ['#8a4a4a', '#5a3030'], puzzle: ['#3a5a7a', '#2a3a52'], sigil: ['#3a2a5a', '#241a3a'], bracelet: ['#c8a878', '#8a6a4a'], godsim: ['#12122a', '#221a3a'], berea: ['#8a8a5a', '#4a4a2a'], frontier: ['#e0b878', '#a87a48'], mhgb: ['#a8c878', '#5a7a3a'] };
    const ENGINE_NAME = { level: 'Platformer level', world: 'Open world', arcade: 'Arcade engine', level3d: '3D map', fight: 'Fight ring', puzzle: 'Puzzle board', sigil: 'Rhythm set', bracelet: 'Bracelet shop', godsim: 'God sim', berea: 'Berea wasteland', frontier: 'Western town', mhgb: 'Farm & life sim (GBC)' };
    C.ENGINE_NAME = ENGINE_NAME;

    const num = (v, list) => list[Math.max(0, Math.min(list.length - 1, v | 0))];
    C.look = (c, i) => {
        c = c || {};
        return { skin: num(c.skin, SKIN), hair: num(c.hair, HAIR), top: num(c.top == null ? i : c.top, TOPS), pants: num(c.pants == null ? i : c.pants, PANTS) };
    };

    /* ---- every world in the project, whichever engine it belongs to ---- */
    C.worlds = P => {
        P = P || {}; const out = [];
        (P.levels || []).forEach((L, i) => out.push({ id: 'level:' + i, engine: 'level', name: L.name || 'Level ' + (i + 1), note: 'Platformer level ' + (i + 1), level: i, w: L.w, h: L.h, song: L.song }));
        ((P.world && P.world.maps) || []).forEach(m => out.push({ id: 'map:' + m.id, engine: 'world', name: m.name || 'Map', note: 'Open-world map', map: m.id, w: m.w, h: m.h, song: m.song }));
        if (P.arcade && P.arcade.mode) out.push({
            id: 'arcade:' + P.arcade.mode, engine: P.arcade.mode === 'frontier3d' ? 'frontier' : 'arcade',
            name: (P.arcade.cfg && P.arcade.cfg.title) || ((A && A.MODES && A.MODES[P.arcade.mode] && A.MODES[P.arcade.mode].name) || P.arcade.mode),
            note: 'Arcade engine: ' + P.arcade.mode, mode: P.arcade.mode
        });
        if (P.level3d) out.push({ id: 'level3d', engine: 'level3d', name: (P.level3d.name || (P.meta && P.meta.title) || 'Your 3D map'), note: '3D level builder map' });
        if (P.fight) out.push({ id: 'fight', engine: 'fight', name: P.fight.title || 'The ring', note: 'Fighting / wrestling ring' });
        if (P.puzzle) out.push({ id: 'puzzle:' + (P.puzzle.mode || 'match3'), engine: P.puzzle.mode === 'bracelet' ? 'bracelet' : 'puzzle', name: P.puzzle.title || (P.puzzle.mode === 'bracelet' ? 'Bracelet board' : 'Puzzle board'), note: 'Puzzle engine' });
        if (P.sigil) out.push({ id: 'sigil', engine: 'sigil', name: (P.sigil.title || 'The stage'), note: 'Rhythm / music set' });
        if (P.bracelet) out.push({ id: 'bracelet', engine: 'bracelet', name: (P.bracelet.title || 'The shop'), note: 'Bracelet shop' });
        if (P.godsim) out.push({ id: 'godsim', engine: 'godsim', name: (P.godsim.title || 'The cosmos'), note: 'God sim' });
        if (P.berea) out.push({ id: 'berea', engine: 'berea', name: (P.berea.title || 'The wasteland'), note: 'Berea map' });
        if (P.mhgb) out.push({ id: 'mhgb', engine: 'mhgb', name: (P.mhgb.title || 'The farm'), note: 'Moonlight Holler farm' });
        return out;
    };
    C.worldOf = (P, id) => C.worlds(P).find(w => w.id === id) || null;

    /* ---- the characters who can stand in a scene ---- */
    C.cast = P => {
        P = P || {}; const out = [], seen = new Set();
        (P.cast || []).forEach((c, i) => { const name = c.name || 'Character ' + (i + 1); if (seen.has(name)) return; seen.add(name); out.push({ id: 'cast:' + i, name: name, kind: 'cast', c: c }); });
        ((P.fight && P.fight.fighters) || []).forEach((f, i) => { if (!f || !f.name || seen.has(f.name)) return; seen.add(f.name); out.push({ id: 'fighter:' + i, name: f.name, kind: 'fighter', c: f }); });
        if (!out.length) out.push({ id: 'hero', name: (P.sprites && P.sprites.hero && P.cast && P.cast[0] && P.cast[0].name) || 'Hero', kind: 'hero', c: (P.cast || [])[0] });
        return out;
    };
    C.castOf = (P, name) => C.cast(P).find(c => c.name === name) || null;

    /* ---- audio a scene can use ---- */
    C.music = P => ((P && P.songs) || []).map((s, i) => ({ i: i, name: s.name || s.style || 'Song ' + (i + 1) }));
    C.sfx = () => ((K && K.SFX_ORDER) || ['jump', 'coin', 'stomp', 'hurt', 'goal', 'spring', '1up']).slice();

    /* ---- scenes ---- */
    C.defaults = () => ({ id: C.newId(), title: '', engine: 'level', world: '', cast: [], speaker: '', text: '', lines: [], music: null, sfx: '', dur: 300, shot: 'wide', transition: 'cut', when: 'intro', level: 0 });
    C.scene = (P, o) => {
        const w = C.worlds(P)[0], cast = C.cast(P), base = C.defaults();
        base.engine = w ? w.engine : 'level'; base.world = w ? w.id : '';
        base.cast = cast.slice(0, 2).map(c => c.name); base.speaker = cast[0] ? cast[0].name : '';
        return Object.assign(base, o || {});
    };
    C.norm = s => Object.assign(C.defaults(), s || {});
    C.scenes = P => {
        const w = C.worlds(P)[0];
        return ((P && P.cutscenes) || []).map(s => { const n = C.norm(s); if (!n.world && w) { n.world = w.id; n.engine = w.engine; } return n; });
    };
    C.save = (P, list) => { P.cutscenes = list.map(C.norm); return P.cutscenes; };

    /* ---- drawing one shot ---- */
    const wrap = (t, n) => { const words = String(t || '').split(/\s+/), out = []; let l = ''; for (const w of words) { if (!w) continue; if ((l + ' ' + w).length > n) { out.push(l); l = w; } else l = l ? l + ' ' + w : w; } if (l) out.push(l); return out; };
    const hash = s => { let h = 2166136261; for (let i = 0; i < String(s).length; i++) { h ^= String(s).charCodeAt(i); h = Math.imul(h, 16777619); } return (h >>> 0); };
    const txt = (g, t, x, y, c, size, align) => { if (t == null) return; g.fillStyle = c || '#fff'; g.font = 'bold ' + (size || 10) + 'px monospace'; g.textAlign = align || 'left'; g.fillText(String(t), x, y); };

    C.frame = (P, scene, g, o) => {
        o = o || {}; const s = C.norm(scene), W = o.w || 320, H = o.h || 240, t = o.t || 0;
        const w = C.worldOf(P, s.world) || { name: s.world || 'Your world', engine: s.engine, note: '' };
        const tint = TINT[s.engine] || TINT.level, hz = Math.round(H * .62);
        /* sky */
        if (g.createLinearGradient) { const gr = g.createLinearGradient(0, 0, 0, hz); gr.addColorStop(0, tint[0]); gr.addColorStop(1, '#d8e8f8'); g.fillStyle = gr; } else g.fillStyle = tint[0];
        g.fillRect(0, 0, W, hz);
        /* skyline: deterministic shapes from the world, so every world has its own look */
        const seed = hash(w.id || w.name || 'w' + s.engine);
        for (let i = 0; i < 9; i++) {
            const bw = Math.round(W * (.05 + ((seed >> (i * 3)) & 7) / 60)), bh = Math.round(H * (.06 + ((seed >> (i * 2 + 11)) & 15) / 55));
            const bx = Math.round((i / 9) * W + ((seed >> i) & 7) - 4);
            g.fillStyle = i % 2 ? tint[1] : '#5a6a7a'; g.fillRect(bx, hz - bh, bw, bh);
            g.fillStyle = 'rgba(255,255,255,.18)'; for (let wy = hz - bh + 4; wy < hz - 4; wy += 6) g.fillRect(bx + 3, wy, Math.max(2, bw - 6), 2);
        }
        /* ground */
        g.fillStyle = tint[1]; g.fillRect(0, hz, W, H - hz);
        g.fillStyle = 'rgba(0,0,0,.18)'; g.fillRect(0, hz, W, 3);
        /* labels: which engine and which world this shot is in */
        g.fillStyle = 'rgba(0,0,0,.42)'; g.fillRect(0, 0, W, 16);
        txt(g, (ENGINE_NAME[s.engine] || s.engine).toUpperCase() + '  ·  ' + String(w.name || '').slice(0, 22), 5, 11, '#fff', 8);
        /* characters, spaced by the shot */
        const names = (s.cast || []).slice(0, 3), shot = s.shot || 'wide', scale = shot === 'close' ? 1.5 : shot === 'medium' ? 1.1 : shot === 'over' ? 1.15 : .82;
        const baseY = hz + 6, fh = Math.round(H * .30 * scale);
        names.forEach((nm, i) => {
            const c = C.castOf(P, nm) || { name: nm, c: {} }, lk = C.look(c.c, i);
            const x = shot === 'over' ? (i === 0 ? W * .18 : W * .72) : W * (names.length === 1 ? .5 : (i + 1) / (names.length + 1));
            const y = baseY, head = Math.max(7, Math.round(fh * .17)), bodyH = Math.round(fh * .42), legH = Math.round(fh * .34);
            g.fillStyle = 'rgba(0,0,0,.22)'; g.fillRect(x - fh * .16, y - 2, fh * .32, 3);
            g.fillStyle = lk.pants; g.fillRect(x - fh * .10, y - legH, Math.max(2, fh * .085), legH); g.fillRect(x + fh * .02, y - legH, Math.max(2, fh * .085), legH);
            g.fillStyle = lk.top; g.fillRect(x - fh * .13, y - legH - bodyH, Math.max(4, fh * .26), bodyH);
            g.fillStyle = lk.skin; g.fillRect(x - fh * .11, y - legH - bodyH * .25, Math.max(2, fh * .06), bodyH * .5);   /* near arm */
            g.fillStyle = lk.skin; if (g.beginPath) { g.beginPath(); g.arc(x, y - legH - bodyH - head * .55, head, 0, Math.PI * 2); g.fill(); } else g.fillRect(x - head, y - legH - bodyH - head * 2, head * 2, head * 2);
            g.fillStyle = lk.hair; g.fillRect(x - head, y - legH - bodyH - head * 1.55, head * 2, Math.max(2, head * .55));
            txt(g, String(nm).slice(0, 14), x, y + 11, '#fff', 7, 'center');
        });
        /* audio badges */
        const mus = s.music == null ? '' : (C.music(P)[s.music] || {}).name;
        const audio = [mus ? '♪ ' + mus : '', s.sfx ? '♪ ' + s.sfx : ''].filter(Boolean).join('   ');
        if (audio) { const wid = Math.min(W - 10, audio.length * 5.2 + 8); g.fillStyle = 'rgba(0,0,0,.42)'; g.fillRect(W - wid - 5, H - Math.round(H * .32) - 16, wid, 13); txt(g, audio, W - 9, H - Math.round(H * .32) - 6, '#ffe9a8', 7, 'right'); }
        /* the line being said: a one-line scene is a cutscene, several lines are a dialogue */
        const all = (s.lines || []).filter(l => l && (l.text || l.speaker)).length ? s.lines.filter(l => l && (l.text || l.speaker)) : [{ speaker: s.speaker, text: s.text }];
        const li = Math.max(0, Math.min(all.length - 1, o.line | 0)), ln = all[li] || { speaker: '', text: '' };
        /* text box */
        const boxH = Math.round(H * .30), by = H - boxH;
        g.fillStyle = 'rgba(10,14,30,.88)'; g.fillRect(6, by + 4, W - 12, boxH - 10);
        g.strokeStyle = '#7ad'; if (g.lineWidth != null) g.lineWidth = 1; if (g.strokeRect) g.strokeRect(6, by + 4, W - 12, boxH - 10);
        txt(g, ln.speaker || s.speaker || s.title || 'Narrator', 14, by + Math.max(15, Math.round(boxH * .26)), '#ffd070', 9);
        const body = ln.text || '';
        const shown = o.t == null ? body : body.slice(0, Math.min(body.length, Math.floor(t / 1.6)));
        wrap(shown, 42).slice(0, 4).forEach((l, i) => txt(g, l, 14, by + Math.max(26, Math.round(boxH * .26)) + 12 + i * 11, '#fff', 8));
        if (all.length > 1) txt(g, (li + 1) + '/' + all.length, W - 14, by + Math.max(14, Math.round(boxH * .24)), '#9cf', 7, 'right');
        if (o.t != null && shown.length >= body.length && ((Math.floor(t / 20)) & 1)) txt(g, 'Z', W - 14, by + boxH - 8, '#9cf', 8, 'right');
        return { w: W, h: H, world: w, engine: s.engine, line: li, lines: wrap(shown, 42), text: shown, speaker: ln.speaker || s.speaker || '' };
    };

    /* ---- timeline bridge ---- */
    C.toStep = (P, scene) => {
        const s = C.norm(scene), title = s.title || (s.when === 'intro' ? 'Intro' : s.when === 'ending' ? 'Ending' : 'Cutscene');
        const lines = (s.lines || []).filter(l => l && (l.text || l.speaker));
        return { id: s.id, type: lines.length > 1 ? 'dialogue' : 'cutscene', title: title, text: s.text || (lines[0] && lines[0].text) || '', speaker: s.speaker || (lines[0] && lines[0].speaker) || '', mode: '', cfg: {}, level: s.level | 0, map: '', onWin: 'next', onLose: 'next', needs: '', sets: '', reward: 0, music: s.music, transition: s.transition === 'cut' ? '' : s.transition, dur: s.dur || 0, lines: lines.length > 1 ? lines.map(l => ({ speaker: l.speaker || '', text: l.text || '' })) : [], choices: [], triggers: [], when: s.when, scene: s };
    };
    C.fromStep = (step, P) => {
        const s = C.norm({ title: step.title, text: step.text, speaker: step.speaker, music: step.music, dur: step.dur, transition: step.transition || 'cut' });
        if (step.scene) return C.norm(step.scene);
        const w = C.worlds(P)[0]; if (w) { s.world = w.id; s.engine = w.engine; }
        s.cast = [step.speaker].filter(Boolean); return s;
    };
    /* put the scenes into the timeline in order: intro scenes first, each "before world n" scene in front of the nth
       playable step, the ending scenes last. Cutscene steps made by this builder are replaced, every other step stays. */
    C.applyTimeline = P => {
        const scenes = C.save(P, C.scenes(P)), tl = (P.timeline = Array.isArray(P.timeline) ? P.timeline : []);
        const base = tl.filter(s => !(s.type === 'cutscene' && s.scene)), out = [];
        const play = s => ['level', 'race', 'fps', 'rpg', 'world', 'arcade', 'fight', 'puzzle', 'sigil', 'bracelet', 'godsim'].includes(s.type);
        scenes.filter(x => x.when === 'intro').forEach(x => out.push(C.toStep(P, x)));
        let n = 0;
        base.forEach(s => {
            if (play(s)) { scenes.filter(x => x.when === 'level' && (x.level | 0) === n).forEach(x => out.push(C.toStep(P, x))); n++; }
            out.push(s);
        });
        scenes.filter(x => x.when === 'level' && (x.level | 0) >= n).forEach(x => out.push(C.toStep(P, x)));
        scenes.filter(x => x.when === 'ending').forEach(x => out.push(C.toStep(P, x)));
        P.timeline = out; return out;
    };

    /* ---- the audio each world plays (level.song, map.song) ---- */
    C.levelAudio = P => {
        const out = [];
        (P.levels || []).forEach((L, i) => out.push({ kind: 'level', index: i, name: L.name || 'Level ' + (i + 1), song: L.song, sfx: L.sfx || '', set: v => { L.song = v; } }));
        ((P.world && P.world.maps) || []).forEach(m => out.push({ kind: 'map', index: m.id, name: m.name || 'Map', song: m.song, sfx: m.sfx || '', set: v => { m.song = v; } }));
        return out;
    };

    if (typeof module !== 'undefined') module.exports = C; else root.NRCutscene = C;
})(typeof window !== 'undefined' ? window : globalThis);
