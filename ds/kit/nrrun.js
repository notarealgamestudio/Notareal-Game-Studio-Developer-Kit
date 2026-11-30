/* nrrun.js - a stage runner for the studio's canvas games.
 *
 * Every game already exposes a state with a status, a step and a draw. This puts a real session around it:
 * three-stage campaigns, endless survival, a time attack clock, practice restarts and a persistent high
 * score. The engine does not need to know about menus; the runner rebuilds it for each stage.
 *
 *   NRGameRun.make({ key, mode, stages, time, make(stage), step(game, keys), draw(game, ctx),
 *                    score(game), over(game), bonus(game, stage) })
 *     -> { s, state, step(keys), draw(ctx), restart(), stop(), pointer(x,y,down) }
 *
 * The returned state is what the shell and the tests read: { status, score, stage, stages, time, message }.
 * status: 'play' | 'stage' | 'win' | 'lose'
 */
(function (root) {
    'use strict';
    const R = {};
    const KEY = 'nrgame:scores:';
    const store = () => { try { return typeof localStorage !== 'undefined' ? localStorage : null; } catch (e) { return null; } };
    const clean = n => Math.max(0, Math.round(Number(n) || 0));

    R.scores = key => {
        const ls = store(); if (!ls) return [];
        try { const a = JSON.parse(ls.getItem(KEY + key) || '[]'); return Array.isArray(a) ? a.filter(x => x && x.score > 0).slice(0, 10) : []; }
        catch (e) { return []; }
    };
    R.best = key => { const a = R.scores(key); return a.length ? clean(a[0].score) : 0; };
    R.record = (key, score, meta) => {
        score = clean(score); if (!key || !score) return R.scores(key);
        const ls = store(); if (!ls) return [];
        const a = R.scores(key);
        a.push(Object.assign({ score, at: Date.now() }, meta || {}));
        a.sort((x, y) => y.score - x.score);
        try { ls.setItem(KEY + key, JSON.stringify(a.slice(0, 10))); } catch (e) { }
        return a.slice(0, 10);
    };
    R.clear = key => { const ls = store(); if (ls) { try { ls.removeItem(KEY + key); } catch (e) { } } };

    const stateOf = g => g && (g.s || g.state || (g.frame && g.frame.game && g.frame.game.s) || (g.game && g.game.state) || (g.game && g.game.s)) || {};
    const scoreOf = g => { const s = stateOf(g); return clean(s.score != null ? s.score : s.pts != null ? s.pts : s.points); };
    function overOf(g) {
        const s = stateOf(g);
        if (s.over && typeof s.over === 'object') return { win: !!s.over.win, text: s.over.text || '' };
        if (s.status === 'win' || s.status === 'won') return { win: true, text: s.msg || s.message || 'CLEAR' };
        if (s.status === 'lose' || s.status === 'lost' || s.status === 'over') return { win: false, text: s.msg || s.message || 'GAME OVER' };
        return null;
    }

    R.make = opts => {
        opts = opts || {};
        const key = opts.key || '';
        const mode = opts.mode || 'arcade';
        const stages = Math.max(1, opts.stages | 0 || 1);
        const startTime = Math.max(0, opts.time | 0 || 0);
        const safe = !!opts.safe || mode === 'practice';
        const s = {
            status: 'play', score: 0, stage: 1, stages, mode, time: startTime, message: '',
            best: R.best(key), stageScore: 0, practice: mode === 'practice'
        };
        let game = null, carry = 0, ended = false, frame = 0, retryWait = 0, confirmPrev = false, lastTime = -1;

        function load(stage) {
            s.stage = stage; s.stageScore = 0; s.message = ''; s.status = 'play'; retryWait = 0;
            game = opts.make(stage);
            if (!game) throw new Error('the game did not start');
            sync();
        }
        function sync() {
            const raw = game ? (opts.score ? clean(opts.score(game)) : scoreOf(game)) : 0;
            const bonus = game && opts.bonus ? clean(opts.bonus(game, s.stage)) : 0;
            s.stageScore = raw + bonus;
            s.score = carry + s.stageScore;
        }
        function finish(win, text) {
            if (ended) return;
            ended = true;
            s.status = win ? 'win' : 'lose';
            s.message = text || (win ? 'YOU WIN' : 'GAME OVER');
            s.best = Math.max(s.best, s.score);
            if (key && s.score > 0) { R.record(key, s.score, { mode, stage: s.stage }); s.best = R.best(key); }
            if (typeof opts.onFinish === 'function') { try { opts.onFinish(s); } catch (e) { } }
        }
        function advance() {
            carry = s.score;
            ended = false;
            load(s.stage + 1);
            s.best = Math.max(s.best, R.best(key), s.score);
        }
        function nextStage() {
            if (ended) return;
            const over = opts.over ? opts.over(game, s) : overOf(game);
            if (!over) return;
            sync();
            if (over.win) {
                if (mode === 'practice') return finish(true, 'PRACTICE CLEAR');
                if (s.stage < stages) {
                    s.status = 'stage';
                    s.message = 'STAGE ' + s.stage + ' CLEAR';
                    s.stageScore = s.stageScore;
                    return;
                }
                if (mode === 'endless' || mode === 'zen' || mode === 'survival' || mode === 'sandbox') {
                    s.status = 'stage';
                    s.message = 'STAGE ' + s.stage + ' CLEAR';
                    return;
                }
                return finish(true, 'YOU WIN');
            }
            if (safe) {
                retryWait = 70;
                s.message = mode === 'practice' ? 'PRACTICE — TRY AGAIN' : 'TRY AGAIN';
                return;
            }
            finish(false, over.text || 'GAME OVER');
        }

        function step(keys) {
            keys = keys || {};
            frame++;
            const confirm = !!(keys.Enter || keys.z || keys.Z || keys[' '] || keys.Spacebar);
            const confirmEdge = confirm && !confirmPrev;
            confirmPrev = confirm;
            if (s.status === 'stage') {
                if (confirmEdge) advance();
                return;
            }
            if (s.status === 'win' || s.status === 'lose') {
                if (confirmEdge && typeof opts.onAgain === 'function') opts.onAgain(s);
                return;
            }
            if (retryWait > 0) {
                retryWait--;
                if (retryWait === 0) { load(s.stage); }
                return;
            }
            if (startTime > 0 && !ended) {
                s.time = Math.max(0, s.time - 1 / 60);
                if (s.time <= 0) { sync(); finish(false, 'TIME UP'); return; }
            }
            if (opts.step) opts.step(game, keys); else if (game && game.step) game.step(keys);
            sync();
            nextStage();
        }

        function draw(ctx) {
            if (game && opts.draw) opts.draw(game, ctx); else if (game && game.draw) game.draw(ctx);
            const g = ctx;
            if (!g) return;
            const W = g.canvas && g.canvas.width || 320, H = g.canvas && g.canvas.height || 240;
            g.save();
            g.font = '8px "Courier New", monospace'; g.textAlign = 'left';
            const bits = ['STAGE ' + s.stage + '/' + stages];
            if (startTime > 0) bits.push('TIME ' + (Math.ceil(s.time) < 10 ? '0' : '') + Math.ceil(s.time));
            if (s.score > 0) bits.push('SCORE ' + s.score);
            g.fillStyle = 'rgba(0,0,0,.5)'; g.fillRect(3, H - 13, Math.min(W - 6, bits.join('  ').length * 5.2 + 6), 11);
            g.fillStyle = '#f7f1dc'; g.fillText(bits.join('  '), 6, H - 5);
            if (s.status === 'stage' || s.status === 'win' || s.status === 'lose') {
                g.fillStyle = 'rgba(2,4,12,.82)'; g.fillRect(0, H / 2 - 34, W, 68);
                g.textAlign = 'center';
                g.fillStyle = s.status === 'lose' ? '#ef7b72' : '#f0cf72'; g.font = 'bold 15px "Courier New", monospace';
                g.fillText(s.status === 'stage' ? s.message : s.status === 'win' ? 'YOU WIN' : (s.message || 'GAME OVER'), W / 2, H / 2 - 6);
                g.fillStyle = '#f7f1dc'; g.font = '9px "Courier New", monospace';
                g.fillText('SCORE ' + s.score + (s.best ? '   BEST ' + s.best : ''), W / 2, H / 2 + 10);
                g.fillStyle = '#93a3c7'; g.font = '8px "Courier New", monospace';
                g.fillText(s.status === 'stage' ? 'PRESS Z / ENTER FOR THE NEXT STAGE' : (safe ? 'PRESS Z / ENTER TO PLAY AGAIN' : 'ESC FOR THE MENU'), W / 2, H / 2 + 26);
                g.textAlign = 'left';
            } else if (retryWait > 0 && s.message) {
                g.fillStyle = 'rgba(2,4,12,.6)'; g.fillRect(0, H / 2 - 12, W, 24);
                g.textAlign = 'center'; g.fillStyle = '#f0cf72'; g.font = 'bold 11px "Courier New", monospace';
                g.fillText(s.message, W / 2, H / 2 + 4); g.textAlign = 'left';
            }
            g.restore();
        }

        const api = {
            s, state: s, get game() { return game; },
            get best() { return s.best; },
            step, draw,
            restart() { carry = 0; ended = false; s.score = 0; s.time = startTime; s.message = ''; load(1); },
            stop() { if (game && typeof game.stop === 'function') { try { game.stop(); } catch (e) { } } },
            pointer(x, y, down) { if (game && typeof game.pointer === 'function') { try { game.pointer(x, y, down); } catch (e) { } } }
        };
        load(1);
        s.best = Math.max(s.best, R.best(key));
        return api;
    };

    if (typeof module !== 'undefined') module.exports = R; else root.NRGameRun = R;
})(typeof window !== 'undefined' ? window : globalThis);
