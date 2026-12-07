/* Joy's personality, conversation routing and study journal (kit/nrjoy.js) */
process.env.NR_DATA = require('fs').mkdtempSync(require('path').join(require('os').tmpdir(), 'joyt'));
const J = require('../kit/nrjoy.js'), T = require('../kit/nrtools.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
t('persona is upbeat and curious about ROMs', /upbeat/.test(J.PERSONA) && /ROM/.test(J.PERSONA));
t('default style is flirty and stays non-sexual', J.style() === 'flirty' && /never sexual/.test(J.PERSONA));
t('style switches', J.setStyle('playful').ok && !/little flirty/.test(J.PERSONA) && J.setStyle('flirty').ok && !J.setStyle('naughty').ok);
['hi joy', 'thanks!', 'who are you', 'what do you think makes a skate game fun?', 'any ideas for my racing game?', 'have you played cruisn world?'].forEach(m => t('chat: ' + m, J.isChat(m)));
['make a kart racer', 'export the rom', 'add an enemy to level 2', 'rebuild skate64', 'can you fix the vert ramp?'].forEach(m => t('job: ' + m, !J.isChat(m)));
t('greeting answers in character', /mak|build|idea/i.test(J.reply('hey')));
t('ideas give a concrete idea and a question', /idea/i.test(J.reply('give me an idea')) && /\?$/.test(J.reply('give me an idea')));
t('business style drops the flirting', (J.setStyle('business'), !/blush/.test(J.reply('you are cute'))) && J.setStyle('flirty').ok);
J._reset();
t('empty journal says so', /empty/.test(J.reply('what have you learned?')));
t('a note needs text', !J.addNote({ title: 'x' }).ok);
t('a note is kept', J.addNote({ title: 'THPS revert', text: 'Revert chains a vert landing into a manual, keeping the combo alive.', tags: ['skate'] }).ok);
t('notes are searchable', J.notes('revert combo').length === 1 && J.notes('kart').length === 0);
J._reset(); t('notes persist on disk', J.notes('revert').length === 1);
const sc = J.studyScript('n64'); t('study script presses START, wanders, takes shots', /START/.test(sc.keys) && /UP\+A/.test(sc.keys) && sc.shots.length >= 15 && sc.frames > sc.shots[sc.shots.length - 1]);
const n = J.studyNote({ rom: '/x/game.z64', console: 'n64', frames: 999, reads: [{ darkShare: 0.95 }, { darkShare: 0.1, changed: 0.3, text: 'PRESS START | OPTIONS' }] });
t('study note records what was seen', /2 screens/.test(n.text) && /PRESS/.test(n.text) && n.title === 'Study: game.z64');
t('tools registered', ['joy_chat', 'study_notes', 'study_note_add', 'joy_style'].every(id => T.has(id)));
(async () => {
    const r = await T.agent('hello joy', { P: () => null }, null);
    t('agent answers chat without tools', r.chat && r.steps.length === 0 && r.say.length > 5);
    const r2 = await T.agent('what do you think of my game?', { P: () => null }, async p => (/You are Joy/.test(p) ? 'Joy: I love it! What is the hook?' : '{}'));
    t('agent uses the local AI for chat, in persona', r2.chat && r2.source === 'ai' && r2.say === 'I love it! What is the hook?');
    console.log('joy persona: ' + ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
})();
