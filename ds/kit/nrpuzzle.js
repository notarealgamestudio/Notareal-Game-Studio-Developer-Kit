/* nrpuzzle.js - puzzle engines that run offline in any browser.
 * PZ.match3(cfg, opts)   swap neighbouring gems, clear lines of 3+, gravity, refills, combos, move limit and score goal.
 * The bracelet-arranging board was removed: it was a copy-the-pattern toy, not an editable game. */
(function (root) {
    'use strict';
    const PZ = {};
    const rng = seed => { let s = (seed >>> 0) || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };
    PZ.GEMS = ['#e84a4a', '#4a9be8', '#4ae87a', '#f5c542', '#b04ae8', '#f58a42'];

    /* ---------------- match 3 ---------------- */
    PZ.MATCH3 = { title: 'Match-3', w: 8, h: 8, colors: 5, moves: 20, goal: 1000 };
    PZ.match3 = (cfg = {}, o = {}) => {
        const C = Object.assign({}, PZ.MATCH3, cfg), r = rng(o.seed || 7), S = { w: C.w, h: C.h, grid: [], score: 0, moves: C.moves, goal: C.goal, over: null, combo: 0 };
        const rnd = () => Math.floor(r() * C.colors), at = (x, y) => x < 0 || y < 0 || x >= S.w || y >= S.h ? -1 : S.grid[y * S.w + x];
        for (let y = 0; y < S.h; y++) for (let x = 0; x < S.w; x++) { let c; do { c = rnd(); } while ((x >= 2 && at(x - 1, y) === c && at(x - 2, y) === c) || (y >= 2 && at(x, y - 1) === c && at(x, y - 2) === c)); S.grid[y * S.w + x] = c; }
        const find = () => { const m = new Set(); for (let y = 0; y < S.h; y++) for (let x = 0; x < S.w; x++) { const c = at(x, y); if (c < 0) continue; let n = 1; while (at(x + n, y) === c) n++; if (n >= 3) for (let k = 0; k < n; k++) m.add(y * S.w + x + k); n = 1; while (at(x, y + n) === c) n++; if (n >= 3) for (let k = 0; k < n; k++) m.add((y + k) * S.w + x); } return m; };
        const settle = () => { let chain = 0, total = 0; for (;;) { const m = find(); if (!m.size) break; chain++; total += m.size * 10 * chain; for (const i of m) S.grid[i] = -1;
                for (let x = 0; x < S.w; x++) { let w = S.h - 1; for (let y = S.h - 1; y >= 0; y--) if (S.grid[y * S.w + x] >= 0) { S.grid[w * S.w + x] = S.grid[y * S.w + x]; if (w !== y) S.grid[y * S.w + x] = -1; w--; } for (let y = w; y >= 0; y--) S.grid[y * S.w + x] = rnd(); } }
            S.combo = chain; return total; };
        const possible = () => { for (let y = 0; y < S.h; y++) for (let x = 0; x < S.w; x++) for (const [dx, dy] of [[1, 0], [0, 1]]) { const x2 = x + dx, y2 = y + dy; if (x2 >= S.w || y2 >= S.h) continue; const a = y * S.w + x, b = y2 * S.w + x2; [S.grid[a], S.grid[b]] = [S.grid[b], S.grid[a]]; const ok = find().size > 0; [S.grid[a], S.grid[b]] = [S.grid[b], S.grid[a]]; if (ok) return true; } return false; };
        const api = { state: S, cfg: C, at, possible,
            swap(x1, y1, x2, y2) { if (S.over) return 0; if (Math.abs(x1 - x2) + Math.abs(y1 - y2) !== 1 || at(x1, y1) < 0 || at(x2, y2) < 0) return 0; const a = y1 * S.w + x1, b = y2 * S.w + x2;
                [S.grid[a], S.grid[b]] = [S.grid[b], S.grid[a]]; if (!find().size) { [S.grid[a], S.grid[b]] = [S.grid[b], S.grid[a]]; return 0; }
                S.moves--; const pts = settle(); S.score += pts; let guard = 0; while (!possible() && guard++ < 20) for (let i = 0; i < S.grid.length; i++) S.grid[i] = rnd(), settle();
                if (S.score >= S.goal) S.over = { win: true, text: 'Goal reached!' }; else if (S.moves <= 0) S.over = { win: false, text: 'Out of moves' }; return pts; } };
        settle(); S.score = 0; return api;
    };

    /* ---------------- drawing + input (match-3) ---------------- */
    PZ.play = (cv, mode, cfg, opts = {}) => {
        const g = cv.getContext('2d'), W = cv.width, H = cv.height, keys = opts.keys || {}, pal = (cfg.palette && cfg.palette.length ? cfg.palette : PZ.GEMS);
        const G = PZ.match3(cfg, opts), S = G.state; let cx = 0, cy = 0, sel = null, msg = '', stopped = false, t = 0;
        const edge = k => { if (keys[k] && !edge['p' + k]) { edge['p' + k] = true; return true; } if (!keys[k]) edge['p' + k] = false; return false; };
        function update() {
            t++; const L = edge('ArrowLeft'), R = edge('ArrowRight'), U = edge('ArrowUp'), D = edge('ArrowDown'), A = edge('z'), B = edge('x');
            if (L) cx = Math.max(0, cx - 1); if (R) cx = Math.min(S.w - 1, cx + 1); if (U) cy = Math.max(0, cy - 1); if (D) cy = Math.min(S.h - 1, cy + 1);
            if (A) { if (!sel) sel = [cx, cy]; else { const p = G.swap(sel[0], sel[1], cx, cy); msg = p ? '+' + p + (S.combo > 1 ? ' combo x' + S.combo : '') : (Math.abs(sel[0] - cx) + Math.abs(sel[1] - cy) === 1 ? 'No match' : ''); sel = null; } }
            if (B) sel = null;
        }
        function draw() {
            g.fillStyle = '#10142a'; g.fillRect(0, 0, W, H); g.font = '10px monospace'; g.textAlign = 'left'; g.fillStyle = '#fff'; g.fillText((cfg.title || 'Match-3'), 6, 12);
            const cs = Math.floor(Math.min((H - 40) / S.h, (W - 140) / S.w)), ox = 8, oy = 22;
            for (let y = 0; y < S.h; y++) for (let x = 0; x < S.w; x++) {
                const c = G.at(x, y); g.fillStyle = '#1b2142'; g.fillRect(ox + x * cs, oy + y * cs, cs - 1, cs - 1);
                if (c >= 0) { g.fillStyle = pal[c % pal.length]; g.beginPath(); g.arc(ox + x * cs + cs / 2, oy + y * cs + cs / 2, cs / 2 - 3, 0, 7); g.fill(); g.fillStyle = 'rgba(255,255,255,.35)'; g.beginPath(); g.arc(ox + x * cs + cs / 2 - 3, oy + y * cs + cs / 2 - 3, 3, 0, 7); g.fill(); }
            }
            g.strokeStyle = '#fff'; g.lineWidth = 2; g.strokeRect(ox + cx * cs, oy + cy * cs, cs - 1, cs - 1);
            if (sel) { g.strokeStyle = '#ffe38a'; g.strokeRect(ox + sel[0] * cs + 2, oy + sel[1] * cs + 2, cs - 5, cs - 5); }
            const px = ox + S.w * cs + 12; g.fillStyle = '#fff'; g.fillText('Score ' + S.score, px, 36); g.fillText('Goal  ' + S.goal, px, 50); g.fillText('Moves ' + S.moves, px, 64); g.fillStyle = '#ffe38a'; g.fillText(msg, px, 90);
            if (S.over) { g.fillStyle = 'rgba(0,0,0,.7)'; g.fillRect(0, H / 2 - 22, W, 44); g.fillStyle = S.over.win ? '#9f9' : '#f99'; g.font = 'bold 16px monospace'; g.textAlign = 'center'; g.fillText(S.over.text, W / 2, H / 2 + 5); g.textAlign = 'left'; }
        }
        const api = { game: G, state: S, step(n = 1) { for (let i = 0; i < n; i++) update(); draw(); }, stop() { stopped = true; }, draw, cursor: () => ({ cx, cy }) };
        if (!opts.manual) { const loop = () => { if (stopped) return; update(); draw(); requestAnimationFrame(loop); }; requestAnimationFrame(loop); } else draw();
        return api;
    };
    if (typeof module !== 'undefined') module.exports = PZ; else root.NRPuzzle = PZ;
})(typeof self !== 'undefined' ? self : this);
