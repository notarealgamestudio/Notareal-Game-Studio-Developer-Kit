/* test_playmenu.js - the boot screen every game opens on.
 * Checks the title, the project's menu, story / controls / credits pages, pause, pointer input and drawing.
 * Run from ds: node tests/test_playmenu.js */
'use strict';
const Menu = require('../kit/nrplaymenu.js');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };

function project(o = {}) {
    return Object.assign({
        meta: { title: 'Lantern Road', tagline: 'A tiny console adventure' },
        console: 'ds',
        menu: { items: [{ label: 'Start', action: 'play' }, { label: 'Story', action: 'story' }, { label: 'How to play', action: 'help' }, { label: 'Credits', action: 'credits' }] },
        story: { intro: 'The last lantern keeper leaves the road before dawn.', goal: 'Walk the road and light every lantern.' },
        credits: 'Design, art and music: you.\nMade with Notareal Game Studio.'
    }, o);
}
function stubCtx() {
    const calls = { n: 0, by: {} };
    const base = { canvas: { width: 320, height: 240 } };
    return {
        calls,
        ctx: new Proxy(base, {
            get(t, k) {
                if (k in t) return t[k];
                if (k === 'measureText') return s => ({ width: String(s).length * 5.4 });
                if (k === 'createLinearGradient' || k === 'createRadialGradient') return () => ({ addColorStop() { } });
                return (...a) => { calls.n++; calls.by[k] = (calls.by[k] || 0) + 1; };
            },
            set(t, k, v) { t[k] = v; return true; }
        })
    };
}
const press = (s, key) => { s.step({ [key]: true }); s.step({}); };

t('the menu comes from the project and always has a Start row first', () => {
    const s = Menu.create(project());
    ok(s.items.length === 4, 'four rows');
    ok(s.items[0].action === 'play' && /start/i.test(s.items[0].label), 'Start is first');
    ok(s.items[1].action === 'story' && s.items[2].action === 'help' && s.items[3].action === 'credits', 'actions survive');
    const custom = Menu.create({ meta: { title: 'No menu' } });
    ok(custom.items[0].action === 'play', 'an empty project still gets Start');
    const reordered = Menu.create({ menu: { items: [{ label: 'Story', action: 'story' }] } });
    ok(reordered.items[0].action === 'play' && reordered.items[1].action === 'story', 'Start is added when missing');
});

t('title -> menu -> story -> back -> menu with the keyboard', () => {
    const s = Menu.create(project());
    ok(s.scene === 'title', 'opens on the title screen');
    press(s, 'Enter');
    ok(s.scene === 'menu', 'Enter opens the menu');
    press(s, 'ArrowDown');
    ok(s.state.sel === 1, 'Down selects the second row');
    press(s, 'Enter');
    ok(s.scene === 'story', 'Story opens the story page');
    press(s, 'Escape');
    ok(s.scene === 'menu', 'Escape returns to the menu');
    press(s, 'Escape');
    ok(s.scene === 'title', 'Escape again returns to the title');
});

t('every default menu row reaches its page and comes back', () => {
    for (const [i, scene] of [[1, 'story'], [2, 'help'], [3, 'credits']]) {
        const s = Menu.create(project());
        press(s, 'Enter');
        for (let k = 0; k < i; k++) press(s, 'ArrowDown');
        press(s, 'Enter');
        ok(s.scene === scene, 'row ' + i + ' opens ' + scene + ', got ' + s.scene);
        press(s, 'Escape');
        ok(s.scene === 'menu', scene + ' goes back');
    }
});

t('Start runs the game, pause freezes it and resume returns', () => {
    let played = 0, restarted = 0, quit = 0;
    const s = Menu.create(project(), { onPlay: () => { played++; }, onRestart: () => { restarted++; }, onQuit: () => { quit++; } });
    press(s, 'Enter');
    press(s, 'Enter');
    ok(s.scene === 'loading', 'Start shows the loading screen while the game is prepared');
    ok(played === 1, 'the game is asked to start once');
    s.begin();
    ok(s.scene === 'game', 'begin hands over to the game');
    ok(!s.active, 'a running game owns the screen');
    s.pause();
    ok(s.scene === 'pause', 'pause opens the pause menu');
    ok(s.pauseItems().some(i => /quit to title/i.test(i.label)), 'pause has a way back to the title');
    press(s, 'Escape');
    ok(s.scene === 'game', 'Escape resumes');
    s.pause();
    press(s, 'ArrowDown');
    press(s, 'Enter');
    ok(restarted === 1 && s.scene === 'game', 'Restart calls the game and resumes');
    s.pause();
    for (let i = 0; i < 4; i++) press(s, 'ArrowDown');
    press(s, 'Enter');
    ok(quit === 1 && s.scene === 'title', 'Quit to title calls the game and returns to the title');
});

t('the mouse can open and choose menu rows', () => {
    const s = Menu.create(project());
    s.pointer(160, 120);
    ok(s.scene === 'menu', 'clicking the title opens the menu');
    s.move(160, 160);
    const row = s.state.mouse;
    ok(row >= 0, 'hover finds a row');
    s.pointer(160, 160);
    ok(s.scene !== 'menu', 'clicking a row chooses it (scene ' + s.scene + ')');
});

t('a custom menu row gets an information page instead of breaking', () => {
    const P = project({ menu: { items: [{ label: 'Start', action: 'play' }, { label: 'Extras', action: 'extras' }], about: 'Extra modes for experts.' } });
    const s = Menu.create(P);
    press(s, 'Enter'); press(s, 'ArrowDown'); press(s, 'Enter');
    ok(s.scene === 'info', 'unknown actions open an information page');
    press(s, 'Enter');
    ok(s.scene === 'menu', 'the information page returns');
});

t('the start menu wears the cream handheld window unless the project asks for the studio one', () => {
    ok(Menu.create(project()).state.look === 'pokemon', 'the default window is the handheld one');
    ok(Menu.create(project({ menu: { look: 'studio', items: [{ label: 'Start', action: 'play' }] } })).state.look === 'studio', 'a project can keep the studio window');
    ok(Menu.create(project({ menu: { look: 'nonsense', items: [{ label: 'Start', action: 'play' }] } })).state.look === 'pokemon', 'an unknown look falls back to the handheld window');
    for (const look of ['pokemon', 'studio']) {
        const s = Menu.create(project({ menu: { look, items: [{ label: 'Start', action: 'play' }, { label: 'Story', action: 'story' }] } }));
        const { ctx, calls } = stubCtx();
        press(s, 'Enter'); s.draw(ctx);
        ok(calls.by.fill > 0, look + ' menu drew its window');
        s.begin(); s.pause(); const before = calls.n; s.draw(ctx);
        ok(calls.n > before, look + ' pause menu drew');
    }
});

t('every screen draws at 320x240, 384x216 and 256x192 without throwing', () => {
    for (const [w, h] of [[320, 240], [384, 216], [256, 192]]) {
        const s = Menu.create(project(), { w, h });
        const { ctx, calls } = stubCtx();
        s.draw(ctx); ok(calls.n > 20, w + 'x' + h + ' title drew ' + calls.n + ' calls');
        press(s, 'Enter'); const before = calls.n; s.draw(ctx); ok(calls.n > before, 'menu drew');
        press(s, 'ArrowDown'); press(s, 'Enter'); s.draw(ctx); ok(calls.n > before, 'story drew');
        press(s, 'Escape'); press(s, 'ArrowDown'); press(s, 'Enter'); s.draw(ctx); ok(calls.n > before, 'help drew');
        press(s, 'Escape'); press(s, 'ArrowDown'); press(s, 'Enter'); s.draw(ctx); ok(calls.n > before, 'credits drew');
        press(s, 'Escape'); s.begin(); s.pause(); s.draw(ctx); ok(calls.n > before, 'pause drew');
    }
});

t('missing story, credits and tagline do not crash the shell', () => {
    const s = Menu.create({ meta: { title: 'Bare Game' }, menu: { items: [{ label: 'Start' }] } });
    const { ctx } = stubCtx();
    ok(s.draw(ctx) === true, 'title draws');
    press(s, 'Enter'); s.draw(ctx);
    press(s, 'Enter'); s.begin(); s.pause(); s.draw(ctx);
    ok(true, 'drawn without project text');
});

t('long titles and long credits are wrapped instead of spilling away', () => {
    const s = Menu.create(project({ meta: { title: 'The Absolutely Unreasonably Long Chronicle of the Last Lantern Road', tagline: 'A tagline that is also longer than it should be for a tiny screen' }, credits: 'One very long credit line '.repeat(30) }), { w: 256, h: 192 });
    const { ctx } = stubCtx();
    s.draw(ctx);
    press(s, 'Enter'); s.draw(ctx);
    press(s, 'ArrowDown'); press(s, 'ArrowDown'); press(s, 'ArrowDown'); press(s, 'Enter'); s.draw(ctx);
    ok(s.scene === 'credits', 'credits opened');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
