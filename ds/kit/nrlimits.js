/* nrlimits.js - the one place the numbers the kit actually enforces live, so a UI, an AI tool and a test cannot disagree.
 * RACE ranges are the ones set_race clamps to; LIVES is the u8 the DS/SNES meta blocks hold.
 * Change a number here and the tool clamp, the capability-map domain and the tests move together. */
(function (root) {
    'use strict';
    const L = {};
    L.RACE = { laps: [1, 9], rivals: [0, 3], players: [1, 4], cc: [1, 3], skill: [1, 3] };
    L.LIVES = [0, 255];
    /* the platformer packer and the level editor agree on these (editor clamps width 16..512, names 23, lives 1..9) */
    L.SIDE2D = { lives: [1, 9], width: [16, 512], nameLen: 23 };
    /* what NR.buildDSPuzzle now clamps before writing the PZCF section */
    L.PUZZLE = { w: [4, 12], h: [4, 12], colors: [3, 6], moves: [1, 255], goal: [100, 65535], threads: [2, 8], rows: [1, 40], tries: [1, 20], palette: 6, titleLen: 31 };
    /* the clamp inside NR.buildDSFight (hp 20..400, power 0.5..2, speed 0.5..1.6) and its 32/16 byte strings */
    L.FIGHT = { hp: [20, 400], power: [0.5, 2], speed: [0.5, 1.6], titleLen: 31, nameLen: 15 };
    /* NRBracelet.build: u16 cents and a u8 day count */
    L.BRACELET = { money: [0, 655.35], days: [1, 255], titleLen: 31 };
    /* NRGodSim.stageData divides the stage goal by pace, so it must stay positive */
    /* NRMoonlight.fix clamps to these when it packs the MHDT block */
    L.MOONLIGHT = { gold: [0, 65535], minutes: [8, 255], sell: [0, 65535], stack: [1, 99], days: [1, 30], yield: [1, 9] };
    L.GODSIM = { pace: [1, 1000], titleLen: 31 };
    /* NRSigil.pack / unpack: 40..240 bpm, <=5 patterns, <=16 chained patterns, 4 kits, octave 2..5, 0..127 levels */
    L.SIGIL = { bpm: [40, 240], swing: [0, 100], master: [0, 127], npat: [1, 5], chainlen: [1, 16], kit: [0, 3], meloct: [2, 5], vol: [0, 127], pitch: [-24, 24], note: [0, 127], nameLen: 15 };
    /* NR.buildDSSkate clamps these before writing the SKCF section */
    L.SKATE = { seconds: [10, 300], goalScore: [0, 65535], maxSpeed: [1, 20], ollie: [1, 12], gravity: [0.05, 1] };
    /* NRWorld.compileDS clamps map dimensions to u8 */
    L.WORLD = { map: [1, 255], hp: [1, 255], attack: [1, 255], speed: [0.1, 255] };
    L.clamp = (v, range) => { const n = Math.round(+v || 0); return Math.max(range[0], Math.min(range[1], n)); };
    L.inRange = (v, range) => Number.isFinite(+v) && +v >= range[0] && +v <= range[1];
    if (typeof module !== 'undefined') module.exports = L; else root.NRLimits = L;
})(typeof window !== 'undefined' ? window : globalThis);
