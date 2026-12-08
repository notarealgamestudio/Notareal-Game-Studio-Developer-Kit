/* nrplayertools.js - Joy's tools for the built-in emulator. The player lives in the editor page (ds/editor/editor_emu.js), which sets
 * root.NR_PLAYER = { play(src), cmd(type,args), analyze(dataUrl), close() }. In Node (tests, headless) there is no player and each tool says so. */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined', T = isNode ? require('./nrtools.js') : root.NRTools; if (!T) return;
    const ok = (msg, data) => ({ ok: true, msg, data }), no = msg => ({ ok: false, msg }), P = () => root.NR_PLAYER;
    const need = () => no('The built-in player is only available in the desktop program. Open the studio from the desktop program and try again.');
    T.register({ id: 'emu_play', permission: 'command', output: 'the game is running in the built-in player', about: 'Start a game in the studio built-in emulator (SNES, DS, GB/GBC, GBA, NES, N64, PlayStation, Mega Drive). source "last_build" plays the ROM the studio just built; "loaded" replays the ROM last opened in the player.', args: { source: 'last_build or loaded' },
        fn: async a => { const p = P(); if (!p) return need(); try { return ok(await p.play(a.source || 'last_build')); } catch (e) { return no(e.message); } } });
    T.register({ id: 'emu_press', permission: 'command', output: 'a button pressed', about: 'Press a button in the built-in player for a number of video frames (default 6). Buttons: up down left right a b x y l r start select (l2 r2 for N64 and PlayStation).', args: { button: 'button name', frames: 'how long to hold, default 6' },
        fn: async a => { const p = P(); if (!p) return need(); const r = await p.cmd('press', { btn: a.button, frames: +a.frames || 6 }); return r.ok ? ok('Pressed ' + a.button + '.') : no(r.msg); } });
    T.register({ id: 'emu_hold', permission: 'command', output: 'a button held or released', about: 'Hold a button down (on true, the default) or let it go (on false) in the built-in player. Button "all" lets go of everything.', args: { button: 'button name or all', on: 'true to hold, false to release' },
        fn: async a => { const p = P(); if (!p) return need(); const off = a.on === false || a.on === 'false'; const r = await p.cmd(a.button === 'all' ? 'release' : 'hold', { btn: a.button, on: !off }); return r.ok ? ok((off ? 'Released ' : 'Holding ') + a.button + '.') : no(r.msg); } });
    T.register({ id: 'emu_wait', permission: 'command', output: 'time passed in the game', about: 'Let the game run for a number of video frames (60 per second, at most 1800).', args: { frames: 'frames to wait, default 60' },
        fn: async a => { const p = P(); if (!p) return need(); const f = Math.min(1800, +a.frames || 60), r = await p.cmd('wait', { frames: f }); return r.ok ? ok('Waited ' + f + ' frames.') : no(r.msg); } });
    T.register({ id: 'emu_screenshot', permission: 'read', output: 'what is on screen', about: 'Take a screenshot of the built-in player and report how many colours it shows and how much of the picture changed since the last screenshot. A blank or one-colour picture means the game did not draw.', args: {},
        fn: async () => { const p = P(); if (!p) return need(); const r = await p.cmd('shot'); if (!r.ok) return no(r.msg); const a = await p.analyze(r.dataUrl); return ok('Screen: ' + a.colours + ' colours, brightness ' + a.brightness + '/255' + (a.changed == null ? '' : ', ' + Math.round(a.changed * 100) + '% of the picture changed since the last screenshot') + '.', { dataUrl: r.dataUrl, analysis: a }); } });
    T.register({ id: 'emu_control', permission: 'command', output: 'the player state changed', about: 'Pause, resume, reset (restart the game) or close the built-in player.', args: { action: 'pause, resume, reset or close' },
        fn: async a => { const p = P(); if (!p) return need(); if (a.action === 'close') { p.close(); return ok('Closed the player.'); } if (!['pause', 'resume', 'reset'].includes(a.action)) return no('Use pause, resume, reset or close.'); const r = await p.cmd(a.action); return r.ok ? ok('Done: ' + a.action + '.') : no(r.msg); } });
    /* emu_test: the whole "does it run" loop in one call with nothing to install: play, scripted input, screenshots, verdict.
       script = "start@60,a@120,right+a@200" (button[+button]@frame; held 8 frames). Reports per screenshot colours and % changed. */
    T.register({ id: 'emu_test', permission: 'command', output: 'a verdict on whether the game drew and responded to input', about: 'Play the last build (or the ROM already open) in the built-in player, press buttons on a script, take a screenshot after each step and say whether the game drew, changed and responded. script is "start@60,a@120,right+a@200": buttons joined by + then @ the frame to press at; on a Nintendo DS game "tap(128,96)@60" touches the bottom screen (x 0-255, y 0-191). Nothing to install.', args: { source: 'last_build or loaded', script: 'e.g. start@60,a@120', frames: 'total frames to run, default 600' },
        fn: async a => {
            const p = P(); if (!p) return need(); try { await p.play(a.source || 'last_build'); } catch (e) { return no(e.message); }
            const steps = String(a.script || (p.system && p.system() === 'n64' ? 'start@700,start@1000,a@1200' : 'start@60,a@180,start@300')).split(/,(?![^()]*\))/).map(x => x.trim()).filter(Boolean).map(x => { const m = x.split('@'), tp = /^tap\((\d+),\s*(\d+)\)$/.exec(m[0]); return tp ? { tap: [+tp[1], +tp[2]], btns: [], at: +m[1] || 0 } : { btns: m[0].split('+').filter(Boolean), at: +m[1] || 0 }; }).sort((u, v) => u.at - v.at);
            const total = Math.min(3600, +a.frames || (p.system && p.system() === 'n64' ? 1500 : 600)), out = []; let t = 0, firstDraw = null;
            const shot = async label => { const r = await p.cmd('shot'); if (!r.ok) return; const an = await p.analyze(r.dataUrl); out.push(Object.assign({ label, frame: t }, an)); };
            const boot = p.system && p.system() === 'n64' ? 600 : 30; /* N64 ROMs hold a long boot logo */
            await p.cmd('wait', { frames: boot }); t = boot; await shot('boot');
            for (const st of steps) {
                if (st.at > t) { await p.cmd('wait', { frames: Math.min(st.at, total) - t }); t = Math.min(st.at, total); }
                if (st.tap) await p.cmd('tap', { x: st.tap[0], y: st.tap[1], frames: 8 }); else { for (const b of st.btns) await p.cmd('hold', { btn: b, on: true }); await p.cmd('wait', { frames: 8 }); for (const b of st.btns) await p.cmd('hold', { btn: b, on: false }); } t += 8;
                await p.cmd('wait', { frames: 40 }); t += 40; await shot((st.tap ? 'tap(' + st.tap.join(',') + ')' : st.btns.join('+')) + '@' + st.at);
            }
            if (t < total) { await p.cmd('wait', { frames: total - t }); t = total; await shot('end'); }
            const drew = out.some(o => o.colours > 6), changed = out.some(o => o.changed != null && o.changed > 0.02), blank = out.every(o => o.colours <= 2);
            const verdict = blank ? 'FAIL: the screen stayed blank or one colour.' : !drew ? 'FAIL: almost nothing was drawn.' : !changed ? 'WARN: it drew, but the picture never changed (stuck, or waiting for input that was not sent).' : 'PASS: it drew and the picture changed.';
            return { ok: !blank && drew, msg: verdict + ' ' + out.map(o => o.label + ' -> ' + o.colours + ' colours' + (o.changed == null ? '' : ', ' + Math.round(o.changed * 100) + '% changed')).join('; ') + '.', data: { steps: out } };
        } });
})(typeof window !== 'undefined' ? window : globalThis);
