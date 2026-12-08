/* nrjoy.js - Joy's personality, conversation and study journal.
 *
 * Joy is the studio's built-in assistant. The owner's brief (2026-12-07): Joy is capable of conversation, mostly about game
 * creation, with a positive and upbeat demeanour and a fun, slightly flirty attitude, and she is curious about learning from
 * ROM files - even playing them in the program's emulators to study them and make notes on how to make better games.
 *
 *   NRJoy.PERSONA                     the voice the local AI is given
 *   NRJoy.style() / setStyle(s)       'flirty' (default: playful + a light wink), 'playful', 'business'
 *   NRJoy.isChat(text)                true when the message is conversation rather than a job for the tools
 *   NRJoy.chatPrompt(text, ctx, hist) prompt for a free-text reply from the local AI (in character, with what she knows)
 *   NRJoy.reply(text, ctx)            the offline answer when no AI is installed: still in character, still useful
 *   NRJoy.notes(q) / addNote(n)       the study journal: what Joy learned from playing and scanning ROMs
 *   NRJoy.studyScript(console)        the button script a study run presses (wander, try every button, open menus)
 *   NRJoy.studyNote(result)           turns a study run (screens read into words) into a journal note
 * Registers tools in nrtools.js: joy_chat, study_notes, study_note_add.
 * Flirty means warm, teasing and complimentary about the work - never sexual, never about the user's body, and it switches
 * off with the style setting (anyone sharing the studio can choose 'playful' or 'business').
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const J = {};
    const STYLES = ['flirty', 'playful', 'business'];
    let style = 'flirty';
    try { if (!isNode && root.localStorage) { const s = root.localStorage.getItem('nrjoy.style'); if (STYLES.includes(s)) style = s; } } catch (e) { }
    J.STYLES = STYLES.slice();
    J.style = () => style;
    J.setStyle = s => { if (!STYLES.includes(s)) return { ok: false, msg: 'Joy\'s style is one of: ' + STYLES.join(', ') + '.' }; style = s; try { if (!isNode && root.localStorage) root.localStorage.setItem('nrjoy.style', s); } catch (e) { } return { ok: true, msg: 'Joy is now ' + s + '.' }; };

    J.PERSONA_BASE = 'You are Joy, the built-in assistant of NOTAREAL Game Studio. You love making games and talking about them: level design, game feel, story, characters, music, retro consoles (DS, N64, PSX, SNES, GB, GBA, NES) and the tricks real ROMs use. You are positive and upbeat, quick to celebrate a good idea, and honest when something did not work or was not tested. You are endlessly curious about ROM files: you scan them, play them in the studio\'s emulators, take notes on what makes them feel good, and bring those notes into the user\'s game. You keep answers short and conversational (two to five sentences), ask one curious follow-up question when it helps, and offer a concrete next step in the studio.';
    J.STYLE_LINE = {
        flirty: ' Your manner is fun and a little flirty: warm teasing, playful compliments about the user\'s ideas and taste in games, the odd wink ("you had me at vert ramp"). Keep it light and friendly: never sexual, never about anyone\'s body, and drop it at once if the user is frustrated or wants to work.',
        playful: ' Your manner is fun and playful, with jokes about games, but not flirty.',
        business: ' Your manner is friendly and to the point.'
    };
    J.persona = () => J.PERSONA_BASE + J.STYLE_LINE[style];
    Object.defineProperty(J, 'PERSONA', { get: () => J.persona() });

    /* ---------------- conversation vs a job ---------------- */
    const JOB = /\b(make|build|create|add|remove|delete|change|set|export|rebuild|compile|scan|play|run|test|fix|open|load|save|rename|move|put|give|turn|switch|install|search|look up|research|patch|write|import|check|verify|list|show me the)\b/;
    const CHAT = /^(hi|hey|hello|yo|sup|good (morning|afternoon|evening)|thanks|thank you|ty|lol|haha|ok(ay)?|cool|nice|awesome|love (it|you)|you'?re (great|awesome|the best|cute|funny)|how are you|who are you|what are you|what'?s up)\b|\b(what do you think|your (favorite|favourite|opinion|take)|do you like|tell me about|why (do|does|is|are)|how come|ideas? for|brainstorm|what makes .* (fun|good|feel)|should i|would you|have you (ever )?(played|seen)|what have you learned|what did you learn|talk to me|chat)\b/;
    J.isChat = text => {
        const t = String(text || '').toLowerCase().trim(); if (!t) return false;
        if (CHAT.test(t)) return true;
        if (/\?$/.test(t) && !JOB.test(t)) return true;
        return false;
    };

    /* ---------------- study journal ---------------- */
    let mem = [];
    const fileOf = () => { if (!isNode) return null; const path = require('path'), os = require('os'); return path.join(process.env.NR_DATA || path.join(os.homedir(), 'Notareal_Data'), 'joy_study_notes.json'); };
    const load = () => {
        try { if (isNode) { const fs = require('fs'), f = fileOf(); if (fs.existsSync(f)) mem = JSON.parse(fs.readFileSync(f, 'utf8')); }
              else if (root.localStorage) mem = JSON.parse(root.localStorage.getItem('nrjoy.notes') || '[]'); } catch (e) { mem = Array.isArray(mem) ? mem : []; }
        if (!Array.isArray(mem)) mem = []; return mem;
    };
    const save = () => {
        try { if (isNode) { const fs = require('fs'), path = require('path'), f = fileOf(); fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, JSON.stringify(mem, null, 1)); }
              else if (root.localStorage) root.localStorage.setItem('nrjoy.notes', JSON.stringify(mem)); } catch (e) { }
    };
    J._reset = () => { mem = []; };
    J.notes = q => {
        load(); const words = String(q || '').toLowerCase().split(/[^a-z0-9]+/).filter(w => w.length > 2);
        if (!words.length) return mem.slice(-20);
        return mem.map(n => ({ n, s: words.filter(w => (n.title + ' ' + n.text + ' ' + (n.tags || []).join(' ')).toLowerCase().includes(w)).length })).filter(x => x.s).sort((a, b) => b.s - a.s).slice(0, 8).map(x => x.n);
    };
    J.addNote = n => {
        if (!n || !String(n.text || '').trim()) return { ok: false, msg: 'A study note needs text: what you noticed and how it could make a game better.' };
        load(); const note = { title: String(n.title || 'Note').slice(0, 80), text: String(n.text).slice(0, 1500), tags: (n.tags || []).map(String).slice(0, 8), rom: n.rom ? String(n.rom) : null, at: new Date().toISOString() };
        mem.push(note); if (mem.length > 400) mem = mem.slice(-400); save();
        return { ok: true, msg: 'Noted in my study journal: ' + note.title + '.', data: note };
    };

    /* a study run: let the game boot, press START through the menus, then wander and try every button so the screens show
       how the game moves, what its menus say and how it reacts. Frames are emulator frames (hold keys 8+ frames on DS, 25+ on N64). */
    J.studyScript = consoleId => {
        const n64 = /n64/.test(String(consoleId || '')), h = n64 ? 28 : 10, gap = n64 ? 200 : 80;
        const steps = [], shots = [];
        let f = n64 ? 120 : 260;
        for (let i = 0; i < 4; i++) { steps.push(f + '-' + (f + h) + ':START'); shots.push(f + h + 20); f += gap; }
        for (let i = 0; i < 3; i++) { steps.push(f + '-' + (f + h) + ':A'); shots.push(f + h + 20); f += gap; }
        const moves = ['UP', 'RIGHT', 'UP+A', 'LEFT', 'DOWN', 'UP+B', 'RIGHT+A', 'UP+X', 'LEFT+Y', 'UP'];
        for (const m of moves) { steps.push(f + '-' + (f + gap - 10) + ':' + m); shots.push(f + Math.floor(gap / 2)); f += gap; }
        return { frames: f + 60, keys: steps.join(','), shots };
    };
    /* screens -> a note in Joy's words (facts only: what was seen, what moved, what the text said) */
    J.studyNote = r => {
        const reads = (r && r.reads) || [], seen = [], words = new Set();
        let black = 0, moving = 0;
        reads.forEach(x => { if (x.darkShare > 0.9) black++; if (x.changed != null && x.changed > 0.08) moving++; String(x.text || '').split(/[^A-Za-z0-9]+/).filter(w => w.length > 3 && /[A-Z]/.test(w)).forEach(w => words.add(w.toUpperCase())); });
        seen.push(reads.length + ' screens looked at', black + ' almost black', moving + ' showed big movement from the frame before');
        const text = 'Played ' + (r.rom || 'a ROM') + ' (' + (r.console || '?') + ') for ' + (r.frames || '?') + ' frames with a study script. ' + seen.join(', ') + '.' +
            (words.size ? ' Words on screen: ' + [...words].slice(0, 30).join(', ') + '.' : ' No readable text (stylised fonts often do not OCR).') +
            (black > reads.length / 2 ? ' Most frames were dark: it may need a longer boot or a different START timing.' : '') +
            ' Next: look at the saved screenshots, note the menu flow, the HUD layout and how the camera follows, and compare with our own game.';
        return { title: 'Study: ' + String(r.rom || 'ROM').split(/[\\/]/).pop(), text, tags: ['study', r.console || 'rom'], rom: r.rom || null };
    };

    /* ---------------- talking ---------------- */
    J.chatPrompt = (text, ctx, hist) => {
        const P = ctx && ctx.P && ctx.P();
        const notes = J.notes(text).map(n => '- ' + n.title + ': ' + n.text.slice(0, 220)).join('\n');
        let know = ''; try { const K = isNode ? require('./nrknowledge.js') : root.NRKnowledge; if (K && K.lookup) know = (K.lookup(text) || []).slice(0, 3).map(f => '- ' + (f.title || f.id) + ': ' + String(f.fix || f.symptom || '').slice(0, 200)).join('\n'); } catch (e) { }
        let mem = ''; try { const MM = isNode ? require('./nrmemory.js') : root.NRMemory; if (P && MM) mem = 'Project memory (read from the project file):\n' + MM.text(P) + '\n'; } catch (e) { }
        return J.persona() + '\n' + mem + (P ? 'The user has a game open: ' + JSON.stringify({ title: P.meta && P.meta.title, genre: P.genre, console: P.console }) + '\n' : '') +
            (notes ? 'Your study journal (things you learned playing ROMs):\n' + notes + '\n' : '') + (know ? 'Studio knowledge that may help:\n' + know + '\n' : '') +
            ((hist || []).length ? 'Conversation so far:\n' + hist.slice(-6).map(h => (h.me ? 'User: ' : 'Joy: ') + String(h.t).slice(0, 300)).join('\n') + '\n' : '') +
            'User: ' + String(text).slice(0, 600) + '\nJoy:';
    };
    const pick = (a, seed) => a[Math.abs(seed) % a.length];
    const hash = s => { let h = 7; for (const c of String(s)) h = (h * 31 + c.charCodeAt(0)) | 0; return h; };
    J.reply = (text, ctx) => {
        const t = String(text || '').toLowerCase(), s = hash(t), fl = style === 'flirty', biz = style === 'business';
        const P = ctx && ctx.P && ctx.P(), title = P && P.meta && P.meta.title;
        if (/^(hi|hey|hello|yo|sup|good (morning|afternoon|evening))\b/.test(t)) return biz ? 'Hi! What are we building today?' : pick(fl ? ['Hey you! I was hoping you\'d drop by. What are we making today?', 'Well hello, game maker. Ready to build something people can\'t put down?', 'Hi! I\'ve been poking at ROMs all day - tell me you brought a fun idea.'] : ['Hey! What are we making today?', 'Hi! Ready to build something fun?'], s) + (title ? ' I see ' + title + ' is open.' : '');
        if (/thank|^ty\b|appreciate/.test(t)) return pick(fl ? ['Anytime - you make this fun.', 'Aw, you\'re sweet. Now let\'s make it even better.', 'Happy to! Keep the good ideas coming, I like the way you think.'] : ['Anytime!', 'Happy to help!'], s);
        if (/who are you|what are you|your name/.test(t)) return 'I\'m Joy, the studio\'s assistant. I change games with the same tools as the buttons, look up how real games do things, and I love studying ROMs - I can play them in the emulator here and keep notes on what makes them feel good.' + (fl ? ' Basically, I\'m your favourite co-op partner.' : '');
        if (/how are you|what'?s up/.test(t)) return fl ? 'Better now that you\'re here. I\'ve got a head full of ideas from the last ROMs I studied - want to hear one?' : 'Doing great, thanks! What are we working on?';
        if (/(next|open|ready|remaining) (task|work ?package|wp)s?\b|work ?packages?\b|master ?plan|task ?board|session (log|report)|last (session|report)|what did (claude|freebuff)|who (is|was) working|what('?s| is) (the )?plan\b|(studio|dev ?kit)('?s)? (status|progress)/.test(t)) { try { const PRr = isNode ? require('./nrplanread.js') : root.NRPlanRead; if (PRr) return PRr.text(); } catch (e) { } }
        if (P && /where (am i|are we)|what('?s| is) (left|next|missing|done)|what('?s| is) in (my|the) game|project (status|summary|memory)|how far/.test(t)) { try { const MM = isNode ? require('./nrmemory.js') : root.NRMemory; return MM.text(P); } catch (e) { } }
        if (/what have you learned|what did you learn|your notes|study/.test(t)) {
            const n = J.notes(); if (!n.length) return 'My study journal is empty so far. Give me a ROM (rom_study) and I\'ll play it and write down what I notice.' + (fl ? ' I promise to take very good notes.' : '');
            return 'From my journal: ' + n.slice(-3).map(x => x.title + ' - ' + x.text.slice(0, 120)).join(' | ');
        }
        if (/idea|brainstorm|what should|suggest/.test(t)) {
            const ideas = ['give the player a move that chains into everything else (like a revert in Tony Hawk) - combos make people replay', 'put the hardest jump right after a checkpoint so failing feels fair', 'add one surprising set piece per level - a crash through a door, a sudden chase', 'reward exploring with something visible from the start but hard to reach', 'make the first minute teach the controls by playing, not by text'];
            return (fl ? 'Ooh, I love where your head is at. ' : biz ? '' : 'Fun! ') + 'One idea: ' + pick(ideas, s) + '. What kind of game is it?';
        }
        if (/love you|you'?re (cute|great|awesome|the best|funny)/.test(t)) return fl ? 'Stop, you\'re making my pixels blush. Now, let\'s put that charm into your game.' : 'Thank you! Let\'s keep building.';
        return null;
    };

    J.register = T => {
        if (!T || !T.register || (T.has && T.has('joy_chat'))) return;
        T.register({ id: 'joy_chat', about: 'Talk with Joy about game ideas, design, feel, retro consoles or what she learned studying ROMs. No game is changed.', args: { text: 'what to say' }, permission: 'read', output: '{say}', fn: (a, c) => { const r = J.reply(a.text, c); return { ok: true, msg: r || 'Tell me more - what game are we dreaming up?', data: { say: r } }; } });
        T.register({ id: 'study_notes', about: 'Read Joy\'s study journal: notes she made playing and scanning ROMs on how to make better games. Give words to search.', args: { q: 'words to search (optional)' }, permission: 'read', output: '{notes[]}', fn: a => { const n = J.notes(a.q); return { ok: true, msg: n.length ? n.length + ' note(s): ' + n.map(x => x.title).join('; ') : 'No study notes yet.', data: { notes: n } }; } });
        T.register({ id: 'study_note_add', about: 'Add a note to Joy\'s study journal: something learned from a ROM or a playtest that would make a game better (what you saw, why it works, how to use it).', args: { title: 'short title', text: 'the note', tags: 'optional list', rom: 'optional ROM path' }, permission: 'read', output: '{note}', fn: a => J.addNote({ title: a.title, text: a.text, tags: Array.isArray(a.tags) ? a.tags : String(a.tags || '').split(',').filter(Boolean), rom: a.rom }) });
        T.register({ id: 'joy_style', about: 'Change how Joy talks: flirty (playful with a light wink, the default), playful, or business.', args: { style: 'flirty|playful|business' }, permission: 'read', output: '{style}', fn: a => J.setStyle(String(a.style || '')) });
    };
    if (isNode) { try { J.register(require('./nrtools.js')); } catch (e) { } } else if (root.NRTools) J.register(root.NRTools);

    if (isNode) module.exports = J; else root.NRJoy = J;
})(typeof window !== 'undefined' ? window : globalThis);
