/* nr2dpowers.js - the 2D platformer's power-ups, shared by the editor, its Test play screen and the console bench.
 *
 * A power-up is a level object `{ type: 'power', power: 'speed', x, y }`. The eight powers are the same set the 3D
 * sandbox uses, with 2D-appropriate effects. The DS side2d engine reads object type 9 + the power index (types
 * 9-16), so a level packs its power-up choice in the existing object type byte. The prebuilt SNES engine has no
 * source in this repository and still reads only the original nine types; the studio preview, Test play and
 * console bench play powers on every platform.
 *
 *   NR2DPowers.LIST                       -> [{id, name, colour, glyph, secs, instant, about}]
 *   NR2DPowers.info(id)                   -> entry or null
 *   NR2DPowers.grant(active, id)          -> new active {id, t} (or the same one for an instant power)
 *   NR2DPowers.tick(active)               -> active, decremented; null when it runs out
 *   NR2DPowers.on(active, id)             -> true while that power is active
 *   NR2DPowers.left(active)               -> whole seconds left
 *   NR2DPowers.speedMul/jumpMul/coinMul   -> the numbers the player code uses
 *   NR2DPowers.draw(ctx, x, y, size, id, frame)
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const P = {};

    P.LIST = [
        { id: 'speed', name: 'Speed boost', colour: '#ff8c2b', glyph: '»', secs: 12, about: 'Run 60% faster for 12 seconds.' },
        { id: 'jump', name: 'High jump', colour: '#34d399', glyph: '↑', secs: 12, about: 'Jump 30% higher for 12 seconds.' },
        { id: 'shield', name: 'Shield', colour: '#60a5fa', glyph: '◆', secs: 15, about: 'Enemies cannot hurt you for 15 seconds.' },
        { id: 'magnet', name: 'Coin magnet', colour: '#f472b6', glyph: '◎', secs: 12, about: 'Coins fly to you for 12 seconds.' },
        { id: 'double', name: 'Double jump', colour: '#a78bfa', glyph: '⇈', secs: 15, about: 'One extra jump in the air for 15 seconds.' },
        { id: 'coins2', name: 'Double coins', colour: '#fbbf24', glyph: '×2', secs: 15, about: 'Every coin counts twice for 15 seconds.' },
        { id: 'freeze', name: 'Freeze enemies', colour: '#67e8f9', glyph: '❄', secs: 8, about: 'Enemies stop moving for 8 seconds.' },
        { id: 'life', name: 'Extra life', colour: '#ef4444', glyph: '♥', secs: 0, instant: true, about: 'One extra life, right now.' }
    ];
    P.IDS = P.LIST.map(w => w.id);
    P.info = id => P.LIST.find(w => w.id === id) || null;

    /* one active power at a time, like the 3D sandbox: a new pickup replaces the old timer */
    P.grant = (active, id) => {
        const w = P.info(id);
        if (!w || w.instant) return active || null;
        return { id: w.id, t: w.secs * 60 };
    };
    P.tick = active => {
        if (!active) return null;
        active.t--;
        return active.t > 0 ? active : null;
    };
    P.on = (active, id) => !!(active && active.id === id);
    P.left = active => active ? Math.max(1, Math.ceil(active.t / 60)) : 0;

    P.speedMul = active => P.on(active, 'speed') ? 1.6 : 1;
    P.jumpMul = active => P.on(active, 'jump') ? 1.3 : 1;
    P.coinMul = active => P.on(active, 'coins2') ? 2 : 1;

    P.draw = (g, x, y, size, id, frame) => {
        const w = P.info(id) || P.LIST[0], s = size / 2, pulse = 1 + Math.sin((frame || 0) * 0.12) * 0.06;
        g.save();
        g.translate(x + s, y + s);
        g.scale(pulse, pulse);
        g.fillStyle = w.colour;
        g.strokeStyle = 'rgba(255,255,255,.9)';
        g.lineWidth = Math.max(1, size / 14);
        g.beginPath();
        g.moveTo(0, -s); g.lineTo(s, 0); g.lineTo(0, s); g.lineTo(-s, 0); g.closePath();
        g.fill(); g.stroke();
        g.fillStyle = '#14141c';
        g.font = 'bold ' + Math.max(7, Math.round(size * 0.38)) + 'px monospace';
        g.textAlign = 'center'; g.textBaseline = 'middle';
        g.fillText(w.glyph, 0, size * 0.04);
        g.restore();
    };

    if (typeof module !== 'undefined' && module.exports) module.exports = P;
    else root.NR2DPowers = P;
})(typeof window !== 'undefined' ? window : globalThis);
