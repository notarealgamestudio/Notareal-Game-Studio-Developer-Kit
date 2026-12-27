/* nrscope.js - what each engine's workspace shows. The studio used to list every tab (platformer level editor, character editor, RPG world...) for every game, so a
 * racing or farming project carried tools that did nothing for it. S.engine(P) names the engine a project is built on, S.tabs(P) is the set of game-type and asset tabs
 * that engine actually uses (null = unknown, show everything), and S.hasCharacters(P) says whether a character editor means anything for it. The Game / Timeline / Test
 * / Research groups are never filtered. tests/test_scope.js checks every template lands in a workspace that contains its own tab. */
(function (root) {
    'use strict';
    const S = {}, node = typeof module !== 'undefined' && typeof require !== 'undefined';
    const AUDIO = ['music', 'sound'];
    /* engine -> the Game types + Assets tabs it uses (the first entry is its main editor) */
    S.SETS = {
        richmond: ['richmond'], moonlight: ['moonlight'], getaway: ['getaway', 'sprite3d', ...AUDIO], dsgame: ['dsgame'], maker: ['maker'], godsim: ['godsim', 'evolution'], cruise: ['cruise', 'sprite3d'], bmac: ['bmac'], wrestling: ['wrestling', 'paint', ...AUDIO], fight: ['fight', 'paint', ...AUDIO],
        puzzle: ['puzzle', 'arcade', 'paint', ...AUDIO], sigil: ['sigil', ...AUDIO], bracelet: ['bracelet', 'arcade', 'level3d', 'chars', 'sprite3d', 'paint', ...AUDIO], friendship: ['bracelet'], color: ['color', 'arcade', 'paint'],
        berea: ['berea', 'arcade', 'world', 'chars', 'assets', 'paint', 'art', ...AUDIO], frontier: ['frontier', 'level3d', 'chars', 'sprite3d', 'paint', ...AUDIO], mhgb: ['mhgb'], mon: ['mon', 'paint', ...AUDIO],
        world: ['world', 'chars', 'assets', 'paint', 'art', 'gfx', ...AUDIO], arcade3d: ['arcade', 'level3d', 'chars', 'sprite3d', 'paint', 'assets', ...AUDIO], arcade2d: ['arcade', 'paint', 'assets', ...AUDIO], rhodesia: ['rhodesia', ...AUDIO],
        race2d: ['level', 'arcade', 'paint', 'assets', 'art', ...AUDIO], fps: ['level', 'paint', 'assets', ...AUDIO], side2d: ['level', 'chars', 'assets', 'paint', 'art', 'gfx', ...AUDIO]
    };
    const is3D = P => !!(P.level3d || /platformer_3d|open_world|sidescroller_3d|sandbox|shooter_tps|military|warfare|crafting|life3d|survival_rpg/.test(String(P.genre || ''))) && !(P.levels && P.levels.length && !P.level3d);
    S.engine = P => {
        if (!P) return null; const m = P.arcade && P.arcade.mode || '', g = String(P.genre || '');
        if (P.richmond64) return 'richmond'; if (P.moonlight) return 'moonlight'; if (P.getaway) return 'getaway'; if (P.dsgame) return 'dsgame'; if (P.maker) return 'maker'; if (P.mon) return 'mon'; if (P.godsim) return 'godsim'; if (P.race && P.race.n64) return 'cruise'; if (P.bmac) return 'bmac';
        if (P.coloring || m === 'coloring' || m === 'paint') return 'color'; if (P.sigil) return 'sigil'; if (P.wrestle || /wrestling/.test(g)) return 'wrestling'; if (P.fight) return 'fight';
        if (P.puzzle || m === 'money' || m === 'falling' || m === 'memory') return 'puzzle'; if (P.bracelet) return P.bracelet.engine === 'friendship' ? 'friendship' : 'bracelet'; if (P.berea) return 'berea'; if (m === 'frontier3d') return 'frontier';
        if (P.world && (P.world.maps || []).length) return 'world';
        if (P.rhodesia || m === 'rhodesia') return 'rhodesia';
        if (P.arcade) return is3D(P) ? 'arcade3d' : (m === 'race' || m === 'kartparty') ? 'race2d' : 'arcade2d';
        if (P.level3d) return 'arcade3d';
        if (P.miniMode === 'fps' || P.preset === 'fps') return 'fps';
        if ((P.race || P.miniMode === 'race') && (P.levels || []).length) return 'race2d';
        if ((P.levels || []).length) return 'side2d'; return null;
    };
    /* the 'level' tab is the platformer editor only for platformers: FPS mazes and race tracks are named for what they are */
    S.levelLabel = P => { const e = S.engine(P); return e === 'fps' ? '🔫 FPS mazes' : e === 'race2d' ? '🛣 Race tracks' : e === 'side2d' ? '🏃 Platformer' : null; };
    S.tabs = P => { const e = S.engine(P); return e && S.SETS[e] ? new Set(S.SETS[e]) : null; };
    S.hasCharacters = P => { const e = S.engine(P); return !e || ['world', 'arcade3d', 'side2d', 'bracelet', 'frontier', 'berea'].includes(e); };
    S.GROUPED = ['level', 'world', 'fight', 'wrestling', 'cruise', 'bmac', 'moonlight', 'getaway', 'richmond', 'dsgame', 'maker', 'arcade', 'color', 'puzzle', 'bracelet', 'sigil', 'godsim', 'evolution', 'frontier', 'berea', 'mhgb', 'assets', 'paint', 'sprite3d', 'level3d', 'chars', 'art', 'gfx', 'music', 'sound', 'mon', 'rhodesia'];
    S.show = (P, t) => { if (!S.GROUPED.includes(t)) return true; const s = S.tabs(P); return !s || s.has(t); };
    if (node) module.exports = S; else root.NRScope = S;
})(typeof window !== 'undefined' ? window : globalThis);
